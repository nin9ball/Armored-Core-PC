#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "backend/psxgpu.h"
#include "backend/psxgpu_hd.h"
#include "host/audio.h"
#include "host/config.h"
#include "host/host.h"
#include "host/input.h"
#include "host/interp.h"
#include "host/overlay.h"
#include "host/shot.h"
#include "host/sio_lan.h"
#include "host/theatre/camera.h"
#include "host/theatre/clip.h"
#include "host/theatre/film.h"
#include "host/theatre/theatre.h"
#include "psyq/gte_core.h"
#include "psyq/ps1mem.h"

extern uint8_t Ac1_Scratchpad[0x400];
unsigned int psyq_rand_get_seed(void);
void psyq_rand_set_seed(unsigned int seed);
void Psyq_HeapReady(void);

#define TICK_HZ (1.0e9 / 45448885.0) /* host/pacer.c */
#define ONE     4096
#define FPS     60.0

enum {
    BTN_SELECT = 1 << 0, BTN_L3 = 1 << 1, BTN_START = 1 << 3, BTN_UP = 1 << 4, BTN_RIGHT = 1 << 5, BTN_DOWN = 1 << 6,
    BTN_LEFT = 1 << 7, BTN_L2 = 1 << 8, BTN_R2 = 1 << 9, BTN_L1 = 1 << 10, BTN_R1 = 1 << 11, BTN_TRIANGLE = 1 << 12,
    BTN_CIRCLE = 1 << 13, BTN_CROSS = 1 << 14, BTN_SQUARE = 1 << 15
};

/* ---- the recorded memory ---- */

enum { REG_RAM, REG_HEAP, REG_VRAM, REG_MISC, REG_COUNT };
#define REG_RAW ((1u << REG_RAM) | (1u << REG_HEAP) | (1u << REG_MISC))

/* What the scene update reads outside RAM and VRAM: the scratchpad, the GTE, the random number seed. */
static union {
    uint8_t b[FILM_PAGE];
    uint32_t w[FILM_WORDS];
    struct {
        uint8_t scratch[0x400];
        uint8_t gte[GTE_STATE_MAX];
        uint32_t seed;
    } s;
} g_misc;

static void misc_read(void) {
    memset(&g_misc, 0, sizeof(g_misc));
    memcpy(g_misc.s.scratch, Ac1_Scratchpad, sizeof(g_misc.s.scratch));
    Gte_StateSave(g_misc.s.gte);
    g_misc.s.seed = psyq_rand_get_seed();
}

static void misc_write(void) {
    memcpy(Ac1_Scratchpad, g_misc.s.scratch, sizeof(g_misc.s.scratch));
    Gte_StateLoad(g_misc.s.gte);
    psyq_rand_set_seed(g_misc.s.seed);
}

static Film g_live;          /* the mission being played, or the last one */
static Film g_saved;         /* one read from a file */
static uint32_t g_mission;   /* g_live's */
static char g_live_file[64]; /* where g_live was saved */
static uint32_t g_mask_sig[8];
static const Film *g_mask_of;

static int film_ready(Film *f, uint64_t limit) {
    FilmRegion r[REG_COUNT] = {
        { Ps1_Ram, PS1_RAM_SIZE },
        { Ps1_Heap, PS1_HEAP_SIZE },
        { (uint8_t *)PsxGpu_Vram, sizeof(PsxGpu_Vram) },
        { g_misc.b, sizeof(g_misc) },
    };
    if (f->npages) {
        f->limit = limit;
        return 1;
    }
    return Film_Init(f, r, REG_COUNT, limit);
}

static void mask_native(Film *f, uintptr_t from, uintptr_t to) {
    if (from >= (uintptr_t)Ps1_Ram && to <= (uintptr_t)Ps1_Ram + PS1_RAM_SIZE && from < to) {
        Film_MaskRange(f, REG_RAM, from - (uintptr_t)Ps1_Ram, to - (uintptr_t)Ps1_Ram);
    } else if (from >= (uintptr_t)Ps1_Heap && to <= (uintptr_t)Ps1_Heap + PS1_HEAP_SIZE && from < to) {
        Film_MaskRange(f, REG_HEAP, from - (uintptr_t)Ps1_Heap, to - (uintptr_t)Ps1_Heap);
    }
}

/* Left out: both draw buffers' ordering tables and packets, and their frames in VRAM. */
static void mask_update(Film *f) {
    uint32_t sig[8];
    int i, y;

    for (i = 0; i < 2; i++) {
        uintptr_t ot, p0, p1;
        int16_t clip[4];
        Ac1_TheatreEngine.buffer(i, &ot, &p0, &p1, clip);
        sig[i * 4] = (uint32_t)ot;
        sig[i * 4 + 1] = (uint32_t)p0;
        sig[i * 4 + 2] = (uint32_t)p1;
        sig[i * 4 + 3] = (uint32_t)(uint16_t)clip[0] | (uint32_t)(uint16_t)clip[1] << 16;
    }
    if (g_mask_of == f && memcmp(sig, g_mask_sig, sizeof(sig)) == 0) {
        return;
    }
    memcpy(g_mask_sig, sig, sizeof(sig));
    g_mask_of = f;
    Film_MaskBegin(f);
    for (i = 0; i < 2; i++) {
        uintptr_t ot, p0, p1;
        int16_t c[4];
        Ac1_TheatreEngine.buffer(i, &ot, &p0, &p1, c);
        mask_native(f, ot, ot + 0x2000 * 4);
        mask_native(f, p0, p1);
        if (c[0] >= 0 && c[1] >= 0 && c[2] > 0 && c[3] > 0 && c[0] + c[2] <= PSXGPU_VRAM_W &&
            c[1] + c[3] <= PSXGPU_VRAM_H) {
            for (y = c[1]; y < c[1] + c[3]; y++) {
                size_t row = (size_t)y * PSXGPU_VRAM_W * 2u;
                Film_MaskRange(f, REG_VRAM, row + (size_t)c[0] * 2u, row + (size_t)(c[0] + c[2]) * 2u);
            }
        }
    }
    Film_MaskEnd(f);
}

/* ---- test options ---- */

static struct {
    int record;                  /* --theatre: record whatever the settings say */
    unsigned long long at;       /* --theatre-at TICK: open a session as that tick starts */
    int end;                     /* --theatre-end: the mission's end question, headless too */
    const char *hash;            /* --theatre-hash FILE: a hash of the state at every tick */
    int check;                   /* --theatre-check: rebuild every tick and compare with its hash */
    const char *load;            /* --theatre-load FILE: the session shows this film */
    unsigned long long from;     /* --theatre-from VBLANK: opens it there, whatever the game is doing */
    unsigned long long shot[32]; /* --theatre-shot PICTURE */
    int nshot;
    char shot_dir[1024];
} g_opt;

static FILE *g_hash_fp;
static uint64_t *g_hashes; /* per tick of g_live, with --theatre-check */
static uint32_t g_nhashes, g_hash_cap;
static uint32_t g_tick; /* ticks of this mission */
static double g_rec_ms, g_rec_max;

int Theatre_Option(const char *name, const char *value, const char *shot_dir) {
    if (strcmp(name, "--theatre") == 0) {
        g_opt.record = 1;
        return 1;
    }
    if (strcmp(name, "--theatre-end") == 0) {
        g_opt.end = 1;
        return 1;
    }
    if (strcmp(name, "--theatre-check") == 0) {
        g_opt.check = 1;
        return 1;
    }
    if (strncmp(name, "--theatre-", 10) != 0 || !value) {
        return 0;
    }
    if (strcmp(name, "--theatre-at") == 0) {
        g_opt.at = strtoull(value, NULL, 10);
        return g_opt.at > 0 ? 2 : -1;
    }
    if (strcmp(name, "--theatre-from") == 0) {
        g_opt.from = strtoull(value, NULL, 10);
        return g_opt.from > 0 ? 2 : -1;
    }
    if (strcmp(name, "--theatre-hash") == 0) {
        g_opt.hash = value;
        return 2;
    }
    if (strcmp(name, "--theatre-load") == 0) {
        g_opt.load = value;
        return 2;
    }
    if (strcmp(name, "--theatre-press") == 0) {
        return Host_InputAddPress(value, 1) == 0 ? 2 : -1;
    }
    if (strcmp(name, "--theatre-shot") == 0) {
        if (g_opt.nshot >= (int)(sizeof(g_opt.shot) / sizeof(g_opt.shot[0]))) {
            return -1;
        }
        g_opt.shot[g_opt.nshot++] = strtoull(value, NULL, 10);
        snprintf(g_opt.shot_dir, sizeof(g_opt.shot_dir), "%s", shot_dir ? shot_dir : ".");
        return 2;
    }
    return 0;
}

/* ---- recording ---- */

static int g_active;
static int g_in_mission;

static void session(Film *f, int ask);
static void check_film(void);

static int recording_on(void) {
    return g_opt.record || Host_Config()->theatre_record;
}

void Theatre_MissionBegin(void) {
    if (g_active) {
        return;
    }
    g_in_mission = 1;
    g_tick = 0;
    g_nhashes = 0;
    g_rec_ms = g_rec_max = 0;
    if (g_live.npages) {
        Film_Clear(&g_live);
    }
    g_live_file[0] = 0;
    g_mask_of = NULL;
}

void Theatre_Tick(const int16_t cam[8], int cockpit) {
    FilmTick info;
    int record = recording_on();
    Uint64 t0;
    double ms;

    if (g_active || !g_in_mission) {
        return;
    }
    if (g_opt.at && g_tick == g_opt.at) {
        char msg[128];
        g_opt.at = 0;
        if (g_opt.load) {
            Theatre_LoadFilm(g_opt.load, NULL, msg, sizeof(msg));
        } else if (g_live.n > 0) {
            session(&g_live, 0);
        }
    }
    g_tick++;
    if (!record && !g_opt.hash) {
        g_live.open = 0; /* switched off in the middle: what there is stays */
        return;
    }
    t0 = SDL_GetTicksNS();
    if (!film_ready(&g_live, (uint64_t)Host_Config()->theatre_memory_mb << 20)) {
        return;
    }
    mask_update(&g_live);
    misc_read();
    if (g_opt.hash || g_opt.check) {
        uint64_t h = Film_HashLive(&g_live);
        if (g_opt.hash && !g_hash_fp) {
            g_hash_fp = fopen(g_opt.hash, "w");
        }
        if (g_hash_fp) {
            fprintf(g_hash_fp, "%u %016llx\n", g_tick, (unsigned long long)h);
            fflush(g_hash_fp);
        }
        if (g_opt.check && record) {
            if (g_nhashes == g_hash_cap) {
                g_hash_cap = g_hash_cap ? g_hash_cap * 2 : 4096;
                g_hashes = realloc(g_hashes, g_hash_cap * sizeof(*g_hashes));
            }
            if (g_hashes) {
                g_hashes[g_nhashes++] = h;
            }
        }
    }
    if (!record || (g_live.n > 0 && !g_live.open)) {
        return;
    }
    memset(&info, 0, sizeof(info));
    memcpy(info.cam, cam, sizeof(info.cam));
    info.cockpit = cockpit != 0;
    info.vblank = (uint32_t)Host_VBlankCount();
    if (!Film_Record(&g_live, &info)) {
        Host_Log("[theatre] out of memory: the film ends at tick %u\n", g_live.n);
    }
    g_mission = (uint32_t)Ac1_TheatreEngine.mission();
    ms = (double)(SDL_GetTicksNS() - t0) / 1e6;
    g_rec_ms += ms;
    if (ms > g_rec_max) {
        g_rec_max = ms;
    }
}

void Theatre_Audio(const int16_t *stereo, int frames) {
    if (!g_active && g_in_mission && g_live.open) {
        Film_RecordAudio(&g_live, stereo, frames);
    }
}

void Theatre_MissionEnd(void) {
    uint32_t ticks = g_live.n - g_live.first;

    if (g_active || !g_in_mission) {
        return;
    }
    if (g_live.n > 0) {
        Host_Log("[theatre] film of mission %u: %u ticks (%.1f s), %.1f MB, %.2f ms a tick (at most %.2f)\n",
                 (unsigned)g_mission, ticks, ticks / TICK_HZ, (double)g_live.bytes / 1048576.0,
                 g_rec_ms / g_live.n, g_rec_max);
    }
    g_live.open = 0;
    g_in_mission = 0;
    if (g_opt.check) {
        check_film();
    }
    if (ticks >= 2 * TICK_HZ && recording_on() &&
        (Host_IsHeadless() ? g_opt.end : Host_Config()->theatre_ask)) {
        session(&g_live, 1);
        Host_TheatreLeft();
    }
}

void Theatre_SoftReset(void) {
    g_live.open = 0;
    g_in_mission = 0;
}

/* Every tick rebuilt: forward, backward and at random, against the hash taken as it was recorded. */
static void check_film(void) {
    uint32_t i, bad = 0, seed = 1, done = 0;
    Film *f = &g_live;

    if (f->n == 0 || g_nhashes != f->n || !Film_BeginRead(f)) {
        Host_Log("[theatre] check: nothing to check\n");
        return;
    }
    for (i = f->first; i < f->n; i++, done++) {
        Film_Seek(f, i);
        bad += Film_HashSeek(f) != g_hashes[i];
    }
    for (i = f->n; i-- > f->first; done++) {
        Film_Seek(f, i);
        bad += Film_HashSeek(f) != g_hashes[i];
    }
    for (i = 0; i < 200; i++, done++) {
        uint32_t k;
        seed = seed * 1103515245u + 12345u;
        k = f->first + (seed >> 8) % (f->n - f->first);
        Film_Seek(f, k);
        bad += Film_HashSeek(f) != g_hashes[k];
    }
    Film_EndRead(f);
    Host_Log("[theatre] check: %u ticks rebuilt, %u wrong\n", done, bad);
}

/* ---- VRAM to the renderer ---- */

static uint8_t g_row[PSXGPU_VRAM_H];

static void vram_changed(void *ctx, int region, size_t offset) {
    size_t y = offset / (PSXGPU_VRAM_W * 2u);
    (void)ctx;
    if (region == REG_VRAM) {
        g_row[y] = g_row[y + 1] = 1; /* a page is two rows */
    }
}

/* Tells the HD renderer which rows changed: in bands of rows masked alike, the parts outside the mask of f (its
 * frames would lose their HD picture). */
static void vram_send(const Film *f) {
    int y = 0, y1, x, x1;

    while (y < PSXGPU_VRAM_H) {
        const uint32_t *row = f ? f->mask + ((size_t)f->first_page[REG_VRAM] * FILM_PAGE + (size_t)y * 2048u) / 128u : NULL;
        if (!g_row[y]) {
            y++;
            continue;
        }
        for (y1 = y + 1; y1 < PSXGPU_VRAM_H && g_row[y1] &&
                         (!f || memcmp(row, row + (size_t)(y1 - y) * 16u, 64) == 0); y1++) {
        }
        for (x = 0; x < PSXGPU_VRAM_W;) {
            while (x < PSXGPU_VRAM_W && f && Film_Masked(f, REG_VRAM, (size_t)y * 2048u + (size_t)x * 2u)) {
                x += 2;
            }
            x1 = x;
            while (x < PSXGPU_VRAM_W && !(f && Film_Masked(f, REG_VRAM, (size_t)y * 2048u + (size_t)x * 2u))) {
                x += 2;
            }
            if (x > x1 && PsxHd_On()) {
                PsxHd_Refresh(x1, y, x - x1, y1 - y);
            }
        }
        memset(g_row + y, 0, (size_t)(y1 - y));
        y = y1;
    }
}

/* ---- the game's own state while a session runs ---- */

static uint8_t *g_kept;
static uint8_t g_kept_gpu[PSXGPU_STATE_MAX];
#define KEPT_SIZE ((size_t)PS1_RAM_SIZE + PS1_HEAP_SIZE + sizeof(PsxGpu_Vram) + sizeof(g_misc))

static int state_keep(void) {
    uint8_t *p;

    if (!g_kept && !(g_kept = malloc(KEPT_SIZE))) {
        return 0;
    }
    Psyq_HeapReady();
    PsxHd_Sync();
    misc_read();
    p = g_kept;
    memcpy(p, Ps1_Ram, PS1_RAM_SIZE);
    memcpy(p += PS1_RAM_SIZE, Ps1_Heap, PS1_HEAP_SIZE);
    memcpy(p += PS1_HEAP_SIZE, PsxGpu_Vram, sizeof(PsxGpu_Vram));
    memcpy(p + sizeof(PsxGpu_Vram), &g_misc, sizeof(g_misc));
    PsxGpu_StateSave(g_kept_gpu);
    return 1;
}

static void state_restore(void) {
    const uint8_t *p = g_kept;
    int y;

    PsxHd_Sync();
    memcpy(Ps1_Ram, p, PS1_RAM_SIZE);
    memcpy(Ps1_Heap, p += PS1_RAM_SIZE, PS1_HEAP_SIZE);
    p += PS1_HEAP_SIZE;
    for (y = 0; y < PSXGPU_VRAM_H; y++) {
        const uint8_t *src = p + (size_t)y * sizeof(PsxGpu_Vram[0]);
        if (memcmp(PsxGpu_Vram[y], src, sizeof(PsxGpu_Vram[0])) != 0) {
            memcpy(PsxGpu_Vram[y], src, sizeof(PsxGpu_Vram[0]));
            g_row[y] = 1;
        }
    }
    memcpy(&g_misc, p + sizeof(PsxGpu_Vram), sizeof(g_misc));
    misc_write();
    PsxGpu_StateLoad(g_kept_gpu);
    vram_send(NULL);
}

/* ---- a picture ---- */

static Film *F;                 /* the film being watched */
static TheatreCam g_cam;
static TheatreCamFollow g_follow;
static TheatreActor g_prev[THEATRE_ACTORS], g_cur[THEATRE_ACTORS];
static uint32_t g_cap_tick;     /* the tick g_prev and g_cur end at */
static int g_num;               /* the picture's place between them, of ONE */
static double g_eye[3], g_at[3]; /* the last picture's camera */
static int32_t g_area;
static int g_show_hud;

static void load_tick(void) {
    PsxHd_Sync();
    Film_Load(F, REG_RAW, vram_changed, NULL);
    misc_write();
    vram_send(F);
}

static int same_actor(int i) {
    const TheatreActor *a = &g_prev[i], *b = &g_cur[i];
    return b->key && a->key == b->key && a->model == b->model &&
           !Ac1Interp_JumpTooFar(a->pos, b->pos, AC1_INTERP_CUT_ACTOR);
}

/* Where a machine stands in the picture; 0 when its slot is empty. */
static int actor_pos(int i, double out[3]) {
    int k;

    if (i < 0 || i >= THEATRE_ACTORS || !g_cur[i].key) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        out[k] = g_cur[i].pos[k];
        if (same_actor(i)) {
            out[k] = g_prev[i].pos[k] + (out[k] - g_prev[i].pos[k]) * g_num / ONE;
        }
    }
    return 1;
}

static void recorded_camera(uint32_t n, double eye[3], double at[3]) {
    const FilmTick *b = &F->t[n], *a = n > F->first ? &F->t[n - 1] : b;
    int i;

    if (a->cockpit != b->cockpit || Ac1Interp_JumpTooFar(a->cam, b->cam, AC1_INTERP_CUT_CAM)) {
        a = b;
    }
    for (i = 0; i < 3; i++) {
        eye[i] = a->cam[i] + (double)(b->cam[i] - a->cam[i]) * g_num / ONE;
        at[i] = a->cam[4 + i] + (double)(b->cam[4 + i] - a->cam[4 + i]) * g_num / ONE;
    }
}

/* The orbit stays above the floor under its machine and on the near side of the map's walls. */
static int orbit_walls(double dt, double eye[3], const double at[3]) {
    const TheatreActor *a = &g_cur[g_cam.target];
    int from[3], to[3], i, hit;
    double d = 0;

    if (a->key && a->ground != 0x7FFF && eye[1] > a->ground - 60) {
        eye[1] = a->ground - 60;
    }
    for (i = 0; i < 3; i++) {
        from[i] = (int)floor(TheatreCam_Clamp(at[i], -32000, 32000) + 0.5);
        to[i] = (int)floor(TheatreCam_Clamp(eye[i], -32000, 32000) + 0.5);
    }
    hit = Ac1_TheatreEngine.cast(from, to);
    for (i = 0; i < 3; i++) {
        d += (to[i] - at[i]) * (to[i] - at[i]);
    }
    TheatreCam_Walls(&g_follow, hit ? sqrt(d) : -1, dt, eye, at);
    return 1;
}

/* Draws playhead p (ticks). dt: the time since the last picture, speed: the playhead's. */
static void picture(double p, double dt, double speed) {
    TheatreDraw d;
    double eye[3], at[3], root[3];
    int16_t cam[8];
    uint32_t n;

    p = TheatreCam_Clamp(p, F->first, F->n - 1);
    n = (uint32_t)ceil(p);
    g_num = n > F->first ? (int)floor((p - (n - 1)) * ONE + 0.5) : ONE;
    if (n != g_cap_tick) {
        /* The tick before, for everything that moves between the two. At the film's start it is the tick itself. */
        uint32_t before = n > F->first ? n - 1 : n;
        Film_Seek(F, before);
        load_tick();
        Ac1_TheatreEngine.actors(g_prev);
        Ac1_TheatreEngine.capture(F->t[before].cam, before, 1);
        Film_Seek(F, n);
        g_cap_tick = n;
    }
    load_tick();
    Ac1_TheatreEngine.actors(g_cur);

    if (g_cam.mode == THEATRE_CAM_ORBIT) {
        TheatreCam_Orbit(&g_cam, &g_follow, actor_pos(g_cam.target, root) ? root : NULL, dt, speed, eye, at);
        orbit_walls(dt, eye, at);
        load_tick(); /* the cast writes to the game's memory */
    } else if (g_cam.mode == THEATRE_CAM_FREE) {
        TheatreCam_Free(&g_cam, eye, at);
    } else {
        recorded_camera(n, eye, at);
    }
    memcpy(g_eye, eye, sizeof(g_eye));
    memcpy(g_at, at, sizeof(g_at));

    memset(&d, 0, sizeof(d));
    d.num = g_num;
    d.den = ONE;
    d.zoom = 1;
    d.area = -1;
    d.clean = !g_show_hud;
    if (g_cam.mode != THEATRE_CAM_PLAYER) {
        TheatreCam_ToGame(eye, at, cam);
        d.cam = cam;
        d.zoom = g_cam.zoom;
        d.clean = 1;
        d.show_player = F->t[n].cockpit;
        d.area = g_area;
    }
    Ac1_TheatreEngine.capture(F->t[n].cam, n, 0);
    Ac1_TheatreEngine.draw(&d);
    g_area = d.area_found;
}

/* ---- files ---- */

static const char *folder(const char *name) {
    static char path[1100];
    snprintf(path, sizeof(path), "%s/%s", Host_DataDir(), name);
    SDL_CreateDirectory(path);
    return path;
}

static void stamp(char *out, size_t size) {
    time_t now = time(NULL);
    strftime(out, size, "%Y%m%d_%H%M%S", localtime(&now));
}

/* Which program wrote a film: its state holds pointers to that program's functions and data. */
static const char *build_tag(void) {
    static char tag[FILM_TAG_LEN];
    char path[1200] = "/proc/self/exe";
    uint64_t h = 0xCBF29CE484222325ULL;
    uint8_t *data;
    size_t size = 0, i;

    if (tag[0]) {
        return tag;
    }
#ifdef _WIN32
    GetModuleFileNameA(NULL, path, sizeof(path));
#endif
    data = SDL_LoadFile(path, &size);
    if (!data) {
        return NULL;
    }
    for (i = 0; i < size; i++) {
        h = (h ^ data[i]) * 0x100000001B3ULL;
    }
    SDL_free(data);
    snprintf(tag, sizeof(tag), "ac1-%016llx", (unsigned long long)h);
    return tag;
}

static TheatreView g_view;
static unsigned g_toast_left; /* pictures */

static void toast(const char *title, const char *desc) {
    snprintf(g_view.toast, sizeof(g_view.toast), "%s%s%s", title, desc[0] ? ": " : "", desc);
    g_toast_left = 150;
    Host_Log("[theatre] %s: %s\n", title, desc);
}

static int film_save(void) {
    char name[64], path[1200], msg[128];
    const char *tag = build_tag();

    stamp(name, sizeof(name));
    snprintf(name + strlen(name), sizeof(name) - strlen(name), "_m%02u.acfilm", (unsigned)g_mission);
    snprintf(path, sizeof(path), "%s/%s", folder("films"), name);
    if (!tag || !Film_Write(&g_live, path, tag, g_mission, msg, sizeof(msg))) {
        toast("Film not saved", tag ? msg : "No build tag");
        return 0;
    }
    snprintf(g_live_file, sizeof(g_live_file), "%s", name);
    snprintf(msg, sizeof(msg), "%.19s", name); /* without the extension: a toast is 22 characters */
    toast("Film saved", msg);
    return 1;
}

int Theatre_LoadFilm(const char *path, uint32_t *mission, char *msg, size_t msg_size) {
    const char *tag = build_tag();

    if (!tag || !film_ready(&g_saved, UINT64_MAX)) {
        snprintf(msg, msg_size, "Not enough memory");
        return 0;
    }
    if (!Film_Read(&g_saved, path, tag, mission, msg, msg_size)) {
        Host_Log("[theatre] %s: %s\n", path, msg);
        return 0;
    }
    session(&g_saved, 0);
    Film_Clear(&g_saved);
    return 1;
}

/* The display's picture without the overlay, 0x00RRGGBB; NULL when there is none. Freed by the next call. */
static uint32_t *grab(int *w, int *h) {
    static uint32_t *buf;
    static size_t cap;
    size_t need;

    if (!(PsxHd_On() && PsxGpu_ReadDisplayHd(NULL, w, h))) {
        *w = 640;
        *h = 480;
    }
    need = (size_t)*w * (size_t)*h;
    if (need > cap) {
        free(buf);
        buf = malloc(need * sizeof(*buf));
        cap = buf ? need : 0;
    }
    if (!buf) {
        return NULL;
    }
    if (PsxHd_On() && PsxGpu_ReadDisplayHd(buf, w, h)) {
        return buf;
    }
    return PsxGpu_ReadDisplay(buf, w, h) ? buf : NULL;
}

static void photo(void) {
    char name[64], path[1200];
    int w, h, i, n = 0, ok = 0;
    uint32_t *px = grab(&w, &h);
    uint8_t *rgb = px ? malloc((size_t)w * (size_t)h * 3u) : NULL;

    stamp(name, sizeof(name));
    do {
        snprintf(path, sizeof(path), "%s/%s_%d.png", folder("photos"), name, ++n);
    } while (n < 100 && SDL_GetPathInfo(path, NULL));
    if (rgb) {
        for (i = 0; i < w * h; i++) {
            rgb[i * 3] = (uint8_t)(px[i] >> 16);
            rgb[i * 3 + 1] = (uint8_t)(px[i] >> 8);
            rgb[i * 3 + 2] = (uint8_t)px[i];
        }
        ok = Host_WritePng(path, rgb, w, h) == 0;
        free(rgb);
    }
    toast(ok ? "Photo saved" : "Photo not saved", strrchr(path, '/') + 1);
}

/* ---- the bar ---- */

static int g_all_keys;

const TheatreView *Theatre_View(void) {
    return g_view.visible ? &g_view : NULL;
}

static const char *const k_speed_name[] = { "1/8x", "1/4x", "1/2x", "1x", "2x", "4x" };
static const double k_speed[] = { 0.125, 0.25, 0.5, 1, 2, 4 };

static void fmt_time(double s, char *out, size_t size) {
    int tenths = (int)(s * 10 + 0.5);
    snprintf(out, size, "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
}

static void fill_view(double p, int playing, double speed, int speed_i, int bar) {
    TheatreView *v = &g_view;
    char a[16], b[16];
    const char *more;

    v->visible = 1;
    v->bar = bar;
    v->pos = floor((p - F->first) / TICK_HZ * 20) / 20; /* the layer is redrawn when the view changes */
    v->len = (F->n - 1 - F->first) / TICK_HZ;
    v->state = !playing ? 0 : speed < 0 ? -1 : 1;
    if (fabs(speed) > 4 || speed < 0) {
        snprintf(v->speed, sizeof(v->speed), "%dx", (int)fabs(speed));
    } else {
        snprintf(v->speed, sizeof(v->speed), "%s", k_speed_name[speed_i]);
    }
    if (g_cam.mode == THEATRE_CAM_PLAYER) {
        snprintf(v->camera, sizeof(v->camera), "%s", g_show_hud ? "player view" : "player view (no HUD)");
    } else if (g_cam.mode == THEATRE_CAM_FREE) {
        snprintf(v->camera, sizeof(v->camera), "free camera");
    } else if (g_cam.target == 0) {
        snprintf(v->camera, sizeof(v->camera), "orbit: your AC");
    } else {
        snprintf(v->camera, sizeof(v->camera), "orbit: machine %d", g_cam.target);
    }
    if (g_cam.mode != THEATRE_CAM_PLAYER && fabs(g_cam.zoom - 1) > 0.005) {
        size_t n = strlen(v->camera);
        snprintf(v->camera + n, sizeof(v->camera) - n, "   zoom %.1fx", g_cam.zoom);
    }
    fmt_time(v->pos, a, sizeof(a));
    fmt_time(v->len, b, sizeof(b));
    snprintf(v->time, sizeof(v->time), "%s / %s", a, b);
    /* Written as the game writes its own questions: the word, then its button. */
    more = g_cam.mode == THEATRE_CAM_ORBIT ? "orbit:R stick   distance:L stick   height:L1/R1   zoom:L1+R1+R stick   machine:{LR}   "
         : g_cam.mode == THEATRE_CAM_FREE  ? "fly:L stick   look:R stick   down/up:L1/R1   zoom:L1+R1+R stick   machine:{LR}   "
                                           : "orbit a machine:{LR}   ";
    snprintf(v->keys, sizeof(v->keys), "play/pause:{X}   rewind/forward:L2/R2   speed:{UD}   %scamera:{T}   photo:{S}   "
             "clip:select   %s:start   leave:{O}", more, g_cam.mode == THEATRE_CAM_PLAYER ? "bar/HUD" : "bar");
    snprintf(v->keys_main, sizeof(v->keys_main), "play/pause:{X}   camera:{T}   photo:{S}   leave:{O}   %s:L3",
             g_all_keys ? "fewer" : "all controls");
    v->more = g_all_keys;
}

/* The passing message fades; the REC mark blinks. */
static void view_tick(void) {
    if (g_toast_left > 0) {
        g_toast_left--;
    }
    g_view.toast_alpha = g_toast_left > 30 ? 255 : (int)g_toast_left * 255 / 30;
    g_view.blink = SDL_GetTicks() % 1000 < 650;
}

static void window(const char *title, const char *line, const char *choices) {
    snprintf(g_view.title, sizeof(g_view.title), "%s", title);
    snprintf(g_view.line, sizeof(g_view.line), "%s", line);
    snprintf(g_view.choices, sizeof(g_view.choices), "%s", choices);
}

/* ---- clips: what was watched between two presses of Select, drawn again at 60 pictures a second ---- */

typedef struct TrackPoint {
    double wall, p;
    TheatreCam cam;
    int hud;
} TrackPoint;

static TrackPoint *g_track;
static int g_ntrack, g_track_cap;
static int g_leave; /* the window was closed or Escape pressed while a clip was written */

static void track_add(double wall, double p) {
    TrackPoint *t;

    if (g_ntrack == g_track_cap) {
        int cap = g_track_cap ? g_track_cap * 2 : 1024;
        t = realloc(g_track, sizeof(*t) * (size_t)cap);
        if (!t) {
            return;
        }
        g_track = t;
        g_track_cap = cap;
    }
    t = &g_track[g_ntrack++];
    t->wall = wall;
    t->p = p;
    t->cam = g_cam;
    t->hud = g_show_hud;
}

/* The playhead at wall time w; *i is the point to search from, moved forward. */
static double track_at(double w, int *i, TheatreCam *cam, int *hud) {
    const TrackPoint *a, *b;
    double f;

    while (*i + 1 < g_ntrack && g_track[*i + 1].wall <= w) {
        (*i)++;
    }
    a = &g_track[*i];
    b = *i + 1 < g_ntrack ? a + 1 : a;
    f = b->wall > a->wall ? TheatreCam_Clamp((w - a->wall) / (b->wall - a->wall), 0, 1) : 0;
    if (cam) {
        TheatreCam_Mix(&a->cam, &b->cam, f, cam);
        *hud = a->hud;
    }
    return a->p + (b->p - a->p) * f;
}

#define CLIP_BLOCK (CLIP_RATE / CLIP_FPS)

/* The film's sound where the track runs at normal speed, silence elsewhere. */
static int16_t *clip_sound(int frames) {
    int16_t *pcm = calloc((size_t)frames * CLIP_BLOCK, 4);
    double w0 = g_track[0].wall, cur = -1;
    int k, i = 0;

    for (k = 0; pcm && k < frames; k++) {
        int j = i;
        double p = track_at(w0 + (double)k / CLIP_FPS, &i, NULL, NULL);
        double q = track_at(w0 + (double)(k + 1) / CLIP_FPS, &j, NULL, NULL);
        double speed = (q - p) * CLIP_FPS / TICK_HZ;
        if (speed < 0.9 || speed > 1.1) {
            cur = -1;
            continue;
        }
        if (cur < 0 || fabs(cur - Film_AudioAt(F, p, TICK_HZ)) > CLIP_RATE * 0.08) {
            cur = floor(Film_AudioAt(F, p, TICK_HZ));
        }
        Film_ReadAudio(F, (int64_t)cur, pcm + (size_t)k * CLIP_BLOCK * 2u, CLIP_BLOCK);
        cur += CLIP_BLOCK;
    }
    return pcm;
}

static void clip_write(void) {
    const char *ffmpeg = Host_Config()->theatre_ffmpeg[0] ? Host_Config()->theatre_ffmpeg : "ffmpeg";
    TheatreCam keep = g_cam;
    int keep_hud = g_show_hud, frames, k, i = 0, cw = 0, ch = 0, ok = 1;
    char name[64], path[1200];
    int16_t *pcm;
    Clip *clip = NULL;

    frames = g_ntrack < 2 ? 0 : (int)((g_track[g_ntrack - 1].wall - g_track[0].wall) * CLIP_FPS);
    if (frames < CLIP_FPS / 2) {
        toast("No clip", "It was too short");
        return;
    }
    if (!Clip_Available(ffmpeg)) {
        toast("No clip", "ffmpeg was not found");
        return;
    }
    stamp(name, sizeof(name));
    snprintf(path, sizeof(path), "%s/%s.mp4", folder("clips"), name);
    pcm = clip_sound(frames);
    TheatreCam_FollowReset(&g_follow);
    for (k = 0; pcm && k < frames && ok && !g_leave; k++) {
        double p = track_at(g_track[0].wall + (double)k / CLIP_FPS, &i, &g_cam, &g_show_hud);
        int j = i, w = 0, h = 0;
        double q = track_at(g_track[0].wall + (double)(k + 1) / CLIP_FPS, &j, NULL, NULL);
        uint32_t *px;
        picture(p, 1.0 / CLIP_FPS, fabs(q - p) * CLIP_FPS / TICK_HZ);
        px = grab(&w, &h);
        if (!clip) {
            cw = w;
            ch = h;
            clip = px ? Clip_Open(ffmpeg, path, w, h, pcm, (int64_t)frames * CLIP_BLOCK) : NULL;
        }
        ok = clip && px && w == cw && h == ch && Clip_Picture(clip, px);
        if (k % 6 == 0) {
            window("clip", "writing the clip", "cancel:{O}");
            g_view.progress = (double)k / frames;
            g_view.bar = 0;
            Host_TheatrePump();
            if (Host_PadRawButtons(0) & BTN_CIRCLE) {
                g_leave = 1;
            }
            Host_TheatrePresent(0);
        }
    }
    window("", "", "");
    g_view.progress = -1;
    ok = ok && pcm;
    if (clip) {
        ok = Clip_Close(clip, !ok || g_leave) && ok && !g_leave;
    }
    free(pcm);
    toast(ok ? "Clip saved" : g_leave ? "Clip cancelled" : "Clip not written", ok ? strrchr(path, '/') + 1 : "");
    g_leave = 0;
    g_cam = keep;
    g_show_hud = keep_hud;
    TheatreCam_FollowReset(&g_follow);
}

/* ---- the session ---- */

static unsigned long long g_picture;
static Uint64 g_draw_ns, g_show_ns; /* this session's time in picture() and in presenting */
static double g_resume_p; /* where g_live's last session left */
static uint32_t g_resume_n;

int Theatre_Active(void) {
    return g_active;
}

unsigned long long Theatre_Picture(void) {
    return g_picture;
}

void Theatre_Escape(void) {
    g_leave = 1;
}

static double axis(int v) {
    double x = TheatreCam_Clamp(v / 4096.0, -1, 1);
    return x < 0 ? -pow(-x, 1.6) : pow(x, 1.6);
}

static int next_target(int from, int dir) {
    int i, k = from;
    for (i = 0; i < THEATRE_ACTORS; i++) {
        k = (k + dir + THEATRE_ACTORS) % THEATRE_ACTORS;
        if (g_cur[k].key) {
            return k;
        }
    }
    return from;
}

static void start_orbit(int target) {
    double root[3];
    if (actor_pos(target, root)) {
        TheatreCam_OrbitFrom(&g_cam, &g_follow, target, root, g_eye);
    }
}

/* The sound at normal speed: kept a little ahead in the device's queue, started again when it drifts. */
static void play_sound(double p, int on) {
    static double cur;
    static int playing;
    int16_t pcm[CLIP_BLOCK * 2];
    double want;
    int queued = Host_AudioQueued();

    if (queued < 0) {
        return;
    }
    if (!on) {
        if (playing) {
            Host_AudioClear();
        }
        playing = 0;
        return;
    }
    want = Film_AudioAt(F, p, TICK_HZ);
    if (!playing || fabs(cur - queued - want) > CLIP_RATE * 0.1) {
        Host_AudioClear();
        cur = floor(want);
        queued = 0;
        playing = 1;
    }
    while (queued < CLIP_RATE * 7 / 100) {
        Film_ReadAudio(F, (int64_t)cur, pcm, CLIP_BLOCK);
        Host_AudioPushPcm(pcm, CLIP_BLOCK);
        cur += CLIP_BLOCK;
        queued += CLIP_BLOCK;
    }
}

enum { Q_NONE, Q_EXIT, Q_WATCH, Q_KEEP };

/* The button that left must not reach the game too: it gets the pad back when nothing is held (or after 3 s). */
static void wait_release(void) {
    Uint64 until = SDL_GetTicks() + 3000;

    while (!Host_IsHeadless() && Host_PadRawButtons(0) != 0 && SDL_GetTicks() < until) {
        Host_TheatrePresent(1);
        Host_TheatrePump();
    }
}

/* ask: the session opens at the film's end, circling the player's AC, and offers the replay. */
static void session(Film *f, int ask) {
    double p, dt = 1.0 / FPS, wall = 0, hold = 0, step_at = 0, zoom_to = 1, rec_from = 0, speed_now = 0;
    int playing = 1, was_playing = 0, speed_i = 3, bar = 1, i, q = ask ? Q_WATCH : Q_NONE, recording = 0;
    int unsaved = f == &g_live && !g_live_file[0];
    unsigned prev = 0xFFFF, hush = 0xFFFF; /* buttons held as it opens do nothing until let go */
    unsigned long long last = Host_IsHeadless() ? Host_InputTheatrePressEnd() : 0;
    Uint64 t0;

    if (!Film_BeginRead(f)) {
        return;
    }
    if (!state_keep()) {
        Film_EndRead(f);
        return;
    }
    for (i = 0; i < g_opt.nshot; i++) {
        if (Host_IsHeadless() && g_opt.shot[i] >= last) {
            last = g_opt.shot[i] + 1;
        }
    }
    F = f;
    g_active = 1;
    g_picture = 0;
    g_draw_ns = g_show_ns = 0;
    g_leave = 0;
    g_cap_tick = UINT32_MAX;
    g_area = 0;
    g_show_hud = 1;
    g_ntrack = 0;
    TheatreCam_Reset(&g_cam);
    TheatreCam_FollowReset(&g_follow);
    memset(&g_view, 0, sizeof(g_view));
    g_view.progress = -1;
    g_toast_left = 0;
    Ac1_TheatreEngine.begin();
    Host_AudioClear();
    p = f == &g_live && g_resume_n == f->n && g_resume_p > f->first && g_resume_p < f->n - 2 ? g_resume_p : f->first;
    if (ask) {
        p = f->n - 1;
        playing = 0;
        picture(p, 0, 0);
        start_orbit(0);
        g_cam.pitch = -0.3;
        g_cam.dist = 1400;
    }
    Host_Log("[theatre] watching %u ticks (%.1f s)\n", f->n - f->first, (f->n - f->first) / TICK_HZ);
    t0 = SDL_GetTicksNS();

    for (;;) {
        unsigned pad, pressed;
        int lx, ly, rx, ry, chord;
        double sx, sy, sl, su, dir = 0;
        int take_photo = 0;
        Uint64 now;

        Host_TheatrePump();
        if (Host_IsHeadless() && g_picture > last) {
            break;
        }
        pad = Host_PadRawButtons(0);
        Host_PadStickAxes(0, 0, &lx, &ly);
        Host_PadStickAxes(0, 1, &rx, &ry);
        hush &= pad;
        pad &= ~hush;
        pressed = pad & ~prev;
        prev = pad;
        if (g_leave) {
            g_leave = 0;
            pressed |= BTN_CIRCLE;
        }

        if (q == Q_WATCH) {
            if (pressed & BTN_CROSS) {
                q = Q_NONE;
                p = f->first;
                playing = 1;
                g_cam.mode = THEATRE_CAM_PLAYER;
            } else if ((pressed & BTN_SQUARE) && unsaved) {
                unsaved = !film_save();
            } else if (pressed & BTN_CIRCLE) {
                if (!unsaved) {
                    break;
                }
                q = Q_KEEP;
            } else {
                g_cam.yaw += 0.22 * dt;
            }
            pad = pressed = 0;
        } else if (q == Q_KEEP) {
            if (pressed & BTN_CROSS) {
                film_save();
                break;
            }
            if (pressed & BTN_CIRCLE) {
                break;
            }
            if (pressed & BTN_TRIANGLE) {
                q = Q_WATCH;
            }
            pad = pressed = 0;
        } else if (q == Q_EXIT) {
            if (pressed & BTN_CROSS) {
                break;
            }
            if ((pressed & BTN_SQUARE) && unsaved) {
                film_save();
                break;
            }
            if (pressed & BTN_CIRCLE) {
                q = Q_NONE;
                playing = was_playing;
            }
            pad = pressed = 0;
        } else if (pressed & BTN_CIRCLE) {
            q = Q_EXIT;
            was_playing = playing;
            playing = 0;
            pad = pressed = 0;
        }
        if (q != Q_NONE) {
            lx = ly = rx = ry = 0;
        }

        /* time */
        if (pressed & BTN_CROSS) {
            if (!playing && p >= f->n - 1) {
                p = f->first; /* again from the start */
            }
            playing = !playing;
        }
        if ((pressed & BTN_UP) && speed_i < 5) speed_i++;
        if ((pressed & BTN_DOWN) && speed_i > 0) speed_i--;
        if (pad & (BTN_L2 | BTN_R2)) {
            int way = (pad & BTN_R2) ? 1 : -1;
            hold = (pressed & (BTN_L2 | BTN_R2)) ? 0 : hold + dt;
            if (playing) {
                dir = way * (hold > 1.5 ? 16 : hold > 0.6 ? 8 : 4);
            } else if (hold == 0 || (hold > 0.35 && (step_at -= dt) <= 0)) {
                p = way > 0 ? floor(p) + 1 : ceil(p) - 1; /* paused: a tick a press, repeating */
                step_at = 1.0 / 15;
            }
        } else if (playing) {
            dir = k_speed[speed_i];
        }
        p += dir * TICK_HZ * dt;
        speed_now = fabs(dir);
        if (p >= f->n - 1) {
            p = f->n - 1;
            if (dir > 0 && !(pad & BTN_R2)) {
                playing = 0;
            }
        }
        if (p < f->first) {
            p = f->first;
        }

        /* camera */
        sx = axis(lx);
        sy = axis(ly);
        sl = axis(rx);
        su = axis(ry);
        chord = (pad & (BTN_L1 | BTN_R1)) == (BTN_L1 | BTN_R1);
        if (chord) {
            zoom_to = TheatreCam_Clamp(zoom_to * exp(-su * 1.3 * dt), THEATRE_ZOOM_MIN, THEATRE_ZOOM_MAX);
            if (pressed & BTN_TRIANGLE) {
                zoom_to = 1;
                pressed &= ~(unsigned)BTN_TRIANGLE;
            }
            sl = su = 0;
        } else if (fabs(zoom_to - 1) < 0.03) {
            zoom_to = 1;
        }
        g_cam.zoom = fabs(log(zoom_to / g_cam.zoom)) < 1e-3
                         ? zoom_to : g_cam.zoom * exp(log(zoom_to / g_cam.zoom) * (1 - exp(-dt / 0.1)));
        if (pressed & BTN_TRIANGLE) {
            if (g_cam.mode == THEATRE_CAM_PLAYER) {
                start_orbit(g_cur[g_cam.target].key ? g_cam.target : 0);
            } else if (g_cam.mode == THEATRE_CAM_ORBIT) {
                TheatreCam_FreeFrom(&g_cam, g_eye, g_at);
            } else {
                g_cam.mode = THEATRE_CAM_PLAYER;
            }
        }
        if (pressed & (BTN_LEFT | BTN_RIGHT)) {
            int way = (pressed & BTN_RIGHT) ? 1 : -1;
            start_orbit(g_cam.mode == THEATRE_CAM_PLAYER && way > 0 ? 0 : next_target(g_cam.target, way));
        }
        TheatreCam_Move(&g_cam, sx, sy, sl, su, !chord && (pad & BTN_L1), !chord && (pad & BTN_R1), dt);

        /* the rest */
        if (pressed & BTN_L3) {
            g_all_keys = !g_all_keys;
        }
        if (pressed & BTN_START) {
            if (g_cam.mode == THEATRE_CAM_PLAYER && bar && g_show_hud) {
                g_show_hud = 0; /* bar and HUD, the bar alone, the picture alone */
            } else if (bar) {
                bar = 0;
            } else {
                bar = g_show_hud = 1;
            }
        }
        if (pressed & BTN_SELECT) {
            if (!recording) {
                recording = 1;
                g_ntrack = 0;
                rec_from = wall;
            } else {
                recording = 0;
                track_add(wall - rec_from, p);
                play_sound(p, 0);
                clip_write();
                t0 = SDL_GetTicksNS();
            }
        }
        if (recording) {
            track_add(wall - rec_from, p);
        }
        take_photo = (pressed & BTN_SQUARE) != 0;

        now = SDL_GetTicksNS();
        picture(p, dt, speed_now);
        g_draw_ns += SDL_GetTicksNS() - now;
        if (take_photo) {
            photo();
        }
        play_sound(p, playing && dir == 1);

        fill_view(p, playing, playing ? dir : 0, speed_i, bar && q != Q_WATCH && q != Q_KEEP);
        g_view.recording = recording;
        g_view.span0 = recording && g_ntrack ? (g_track[0].p - f->first) / TICK_HZ : 0;
        view_tick();
        if (q == Q_WATCH) {
            char len[16], line[64];
            fmt_time((f->n - 1 - f->first) / TICK_HZ, len, sizeof(len));
            snprintf(line, sizeof(line), "%s recorded%s", len, unsaved ? "" : ", saved");
            window("watch replay?", line, unsaved ? "save:{S}" : "");
        } else if (q == Q_KEEP) {
            window("save replay?", "kept only until the next mission", "back:{T}");
        } else if (q == Q_EXIT) {
            window("exit theatre?", unsaved ? "not saved: kept until the next mission" : "",
                   unsaved ? "save and exit:{S}" : "");
        } else {
            window("", "", "");
        }
        for (i = 0; i < g_opt.nshot; i++) {
            if (g_opt.shot[i] == g_picture) {
                char tag[48];
                snprintf(tag, sizeof(tag), "theatre_%04llu", g_picture);
                Host_SaveShot(g_opt.shot_dir, tag);
            }
        }
        now = SDL_GetTicksNS();
        Host_TheatrePresent(1);
        g_show_ns += SDL_GetTicksNS() - now;
        g_picture++;
        if (Host_IsHeadless()) {
            dt = 1.0 / FPS;
        } else {
            now = SDL_GetTicksNS();
            dt = TheatreCam_Clamp((double)(now - t0) / 1e9, 0, 0.1);
            t0 = now;
        }
        wall += dt;
    }

    wait_release();
    if (f == &g_live) {
        g_resume_p = p;
        g_resume_n = f->n;
    }
    if (g_toast_left > 90) { /* said as it closed (a film saved): the host's own notice shows it */
        char *colon = strchr(g_view.toast, ':');
        if (colon) {
            *colon = 0;
        }
        Host_OverlayToast(g_view.toast, colon ? colon + 2 : "");
    }
    g_view.visible = 0;
    Host_AudioClear();
    Ac1_TheatreEngine.end();
    Film_EndRead(f);
    state_restore();
    g_active = 0;
    F = NULL;
    Host_Log("[theatre] left after %llu pictures in %.1f s (%.2f ms to draw one, %.2f to show it)\n", g_picture, wall,
             (double)g_draw_ns / 1e6 / (double)(g_picture ? g_picture : 1),
             (double)g_show_ns / 1e6 / (double)(g_picture ? g_picture : 1));
}

/* ---- the list of films, from the host's exit window ---- */

static int g_requested;

static char **films(int *n) {
    *n = 0;
    return SDL_GlobDirectory(folder("films"), "*.acfilm", 0, n);
}

int Theatre_CanWatch(void) {
    static Uint64 looked;
    static int saved;

    if (g_active || Host_SioIsConnected()) { /* the other side of a LAN match cannot wait */
        return 0;
    }
    if (g_live.n >= 2) {
        return 1;
    }
    if (looked == 0 || SDL_GetTicks() - looked > 1000) {
        char **list = films(&saved);
        SDL_free(list);
        looked = SDL_GetTicks();
    }
    return saved > 0;
}

void Theatre_Request(void) {
    g_requested = 1;
}

/* Newest first: the names start with the date. */
static int SDLCALL by_name(const void *a, const void *b) {
    return strcmp(*(char *const *)b, *(char *const *)a);
}

int Theatre_RunRequest(void) {
    char **list, path[1200], msg[128];
    int n, total, sel = 0, top = 0, live = g_live.n >= 2, i, pick = -1;
    unsigned prev = 0xFFFF;

    if (g_opt.from && g_opt.load && !g_active && Host_VBlankCount() >= g_opt.from) {
        g_opt.from = 0;
        Theatre_LoadFilm(g_opt.load, NULL, msg, sizeof(msg));
        return 1;
    }
    if (!g_requested || g_active) {
        return 0;
    }
    g_requested = 0;
    list = films(&n);
    if (list) {
        SDL_qsort(list, (size_t)n, sizeof(*list), by_name);
    }
    total = n + live;
    g_active = 1; /* the list has the pad and Escape */
    g_leave = 0;
    Host_AudioClear();
    memset(&g_view, 0, sizeof(g_view));
    while (total > 0 && pick < 0) {
        unsigned pad, pressed;
        Host_TheatrePump();
        pad = Host_PadButtons(0);
        pressed = pad & ~prev;
        prev = pad;
        if (g_leave || (pressed & BTN_CIRCLE)) {
            break;
        }
        if (pressed & BTN_CROSS) pick = sel;
        if (pressed & BTN_DOWN) sel = (sel + 1) % total;
        if (pressed & BTN_UP) sel = (sel + total - 1) % total;
        if (sel < top) top = sel;
        if (sel > top + 7) top = sel - 7;
        g_view.visible = 1;
        g_view.progress = -1;
        g_view.list_n = total - top < 8 ? total - top : 8;
        g_view.list_sel = sel - top;
        for (i = 0; i < g_view.list_n; i++) {
            char *row = g_view.list[i];
            int k = top + i - live;
            if (k < 0) {
                fmt_time((g_live.n - 1 - g_live.first) / TICK_HZ, msg, sizeof(msg));
                snprintf(row, sizeof(g_view.list[0]), "LAST MISSION  %.16s", msg);
            } else if (strlen(list[k]) >= 19) { /* yyyymmdd_hhmmss_mNN */
                snprintf(row, sizeof(g_view.list[0]), "%.4s-%.2s-%.2s %.2s:%.2s  MISSION %.2s", list[k], list[k] + 4,
                         list[k] + 6, list[k] + 9, list[k] + 11, list[k] + 17);
            } else {
                snprintf(row, sizeof(g_view.list[0]), "%.40s", list[k]);
            }
        }
        window("replays", "", "watch:{X}  back:{O}");
        g_view.list_more = (top > 0) | (top + g_view.list_n < total) << 1;
        Host_TheatrePresent(1);
    }
    g_view.visible = 0;
    if (pick < 0) {
        wait_release();
    }
    g_leave = 0;
    g_active = 0;
    if (pick >= 0 && pick < live) {
        session(&g_live, 0);
    } else if (pick >= 0) {
        snprintf(path, sizeof(path), "%s/%s", folder("films"), list[pick - live]);
        if (!Theatre_LoadFilm(path, NULL, msg, sizeof(msg))) {
            Host_OverlayToast("Film not opened", msg);
        }
    }
    SDL_free(list);
    return 1;
}
