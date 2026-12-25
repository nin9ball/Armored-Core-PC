#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/theatre/camera.h"
#include "host/theatre/film.h"

/* Headless theatre film test suite: recording, seeking, the mask, the memory cap and film files on made-up
 * memory. The bytes every tick had are kept aside and every read is compared with them. */

static int g_checks, g_fails;

static void check(int ok, const char *what) {
    g_checks++;
    if (!ok) {
        g_fails++;
        printf("FAIL: %s\n", what);
    }
}

static uint32_t g_seed = 12345;
static uint32_t rnd(void) {
    g_seed = g_seed * 1103515245u + 12345u;
    return (g_seed >> 8) & 0xFFFFFFu;
}

#define PAGES_A 24
#define PAGES_B 8
#define SIZE_A  (PAGES_A * FILM_PAGE)
#define SIZE_B  (PAGES_B * FILM_PAGE)
#define SIZE    (SIZE_A + SIZE_B)
#define TICKS   160
#define SOUND   735

static uint32_t g_a32[SIZE_A / 4], g_b32[SIZE_B / 4];
#define g_a ((uint8_t *)g_a32)
#define g_b ((uint8_t *)g_b32)
static uint8_t g_kept[TICKS][SIZE];
static int g_changed;

static void on_changed(void *ctx, int region, size_t offset) {
    (void)ctx;
    (void)offset;
    check(region == 1, "only pages of paged regions are announced");
    g_changed++;
}

/* A tick of a made-up game: scattered words, a run, now and then a whole page. */
static void step(int tick) {
    int i, n = (int)(rnd() % 60u);
    for (i = 0; i < n; i++) {
        g_a[rnd() % SIZE_A] = (uint8_t)rnd();
    }
    for (i = 0; i < 40; i++) {
        g_a[3 * FILM_PAGE + 4000 + i] = (uint8_t)(tick + i); /* over a page's end */
    }
    if (tick % 16 == 5) {
        for (i = 0; i < (int)FILM_PAGE; i++) {
            g_a[7 * FILM_PAGE + i] = (uint8_t)rnd();
        }
    }
    if (tick % 3 == 0) {
        g_b[rnd() % SIZE_B] ^= (uint8_t)(1u + rnd() % 255u);
    }
    g_a[SIZE_A - 1] = (uint8_t)tick;
}

static void make(Film *f, uint64_t limit, int ticks) {
    FilmRegion r[2] = { { g_a, SIZE_A }, { g_b, SIZE_B } };
    int16_t pcm[SOUND * 2];
    int i, k;

    memset(g_a, 0, SIZE_A);
    memset(g_b, 0, SIZE_B);
    check(Film_Init(f, r, 2, limit), "init");
    Film_MaskBegin(f);
    Film_MaskRange(f, 0, 10 * FILM_PAGE + 100, 12 * FILM_PAGE + 200); /* part, whole and part of a page */
    Film_MaskRange(f, 1, 2 * FILM_PAGE + 640, 2 * FILM_PAGE + 1280);
    Film_MaskEnd(f);
    for (i = 0; i < ticks; i++) {
        FilmTick info;
        memset(&info, 0, sizeof(info));
        info.cam[0] = (int16_t)i;
        info.cam[6] = (int16_t)-i;
        info.cockpit = (uint8_t)(i & 1);
        info.vblank = (uint32_t)i * 3u;
        step(i);
        memcpy(g_kept[i], g_a, SIZE_A);
        memcpy(g_kept[i] + SIZE_A, g_b, SIZE_B);
        check(Film_Record(f, &info), "record");
        for (k = 0; k < SOUND * 2; k++) {
            pcm[k] = (int16_t)(i * SOUND + k);
        }
        Film_RecordAudio(f, pcm, SOUND);
    }
}

/* The working vector against the bytes kept: equal outside the mask. */
static int same(const Film *f, uint32_t tick) {
    size_t b;
    for (b = 0; b < SIZE; b++) {
        int region = b >= SIZE_A;
        size_t off = region ? b - SIZE_A : b;
        if (!Film_Masked(f, region, off) && Film_Vector(f, region)[off] != g_kept[tick][b]) {
            printf("  tick %u differs at byte %u\n", tick, (unsigned)b);
            return 0;
        }
    }
    return 1;
}

static void test_pack(void) {
    static uint32_t a[FILM_WORDS], b[FILM_WORDS];
    static uint8_t out[FILM_PAGE * 2 + 16];
    int i;

    check(Film_PackPage(out, a, b) - out == 2, "an equal page packs to one run");
    for (i = 0; i < (int)FILM_WORDS; i += 2) {
        a[i] = 1; /* the worst case: every other word */
    }
    check((size_t)(Film_PackPage(out, a, b) - out) <= FILM_PAGE * 2u, "the worst page fits its room");
    for (i = 0; i < (int)FILM_WORDS; i++) {
        a[i] = 0xFFFFFFFFu;
    }
    check((size_t)(Film_PackPage(out, a, b) - out) <= FILM_PAGE + 8u, "a whole page packs to itself");
}

static void test_seek(void) {
    Film f;
    uint32_t i;

    make(&f, 1u << 30, TICKS);
    check(f.n == TICKS && f.first == 0, "every tick kept under the cap");
    check(Film_BeginRead(&f), "begin read");
    for (i = 0; i < TICKS; i++) {
        Film_Seek(&f, i);
        check(same(&f, i), "forward");
    }
    for (i = TICKS; i-- > 0;) {
        Film_Seek(&f, i);
        check(same(&f, i), "backward");
    }
    for (i = 0; i < 200; i++) {
        uint32_t n = rnd() % TICKS;
        Film_Seek(&f, n);
        check(same(&f, n), "jump");
    }
    Film_Seek(&f, 100000);
    check(f.w_at == TICKS - 1, "past the end is the last tick");
    check(f.t[7].cam[0] == 7 && f.t[7].cam[6] == -7 && f.t[7].cockpit == 1 && f.t[7].vblank == 21, "tick info");
    Film_Free(&f);
}

static void test_load(void) {
    Film f;
    uint8_t keep[640];
    size_t b;
    int ok = 1;

    make(&f, 1u << 30, 40);
    Film_BeginRead(&f);
    Film_Seek(&f, 20);
    memset(g_a, 0xEE, SIZE_A);
    memset(g_b + 2 * FILM_PAGE + 640, 0x5A, 640);
    memcpy(keep, g_b + 2 * FILM_PAGE + 640, 640);
    g_changed = 0;
    Film_Load(&f, 1u, on_changed, NULL);
    check(memcmp(g_a + 5 * FILM_PAGE, g_kept[20] + 5 * FILM_PAGE, FILM_PAGE) == 0, "a raw region is loaded");
    for (b = 0; b < SIZE_B; b++) {
        ok = ok && (Film_Masked(&f, 1, b) || g_b[b] == g_kept[20][SIZE_A + b]);
    }
    check(ok, "a paged region is loaded");
    check(memcmp(keep, g_b + 2 * FILM_PAGE + 640, 640) == 0, "masked bytes stay");
    check(g_changed > 0, "changed pages are announced");
    g_changed = 0;
    Film_Load(&f, 1u, on_changed, NULL);
    check(g_changed == 0, "nothing is announced twice");
    check(Film_HashLive(&f) == Film_HashSeek(&f), "live and film hashes agree after a load");
    g_a[0] ^= 1;
    check(Film_HashLive(&f) != Film_HashSeek(&f), "a flipped bit changes the hash");
    g_a[0] ^= 1;
    g_a[11 * FILM_PAGE + 8] ^= 1;
    check(Film_HashLive(&f) == Film_HashSeek(&f), "a masked bit does not");
    Film_Free(&f);
}

static void test_audio(void) {
    Film f;
    int16_t out[8];

    make(&f, 1u << 30, TICKS);
    Film_ReadAudio(&f, 5 * SOUND + 3, out, 2);
    check(out[0] == (int16_t)(5 * SOUND + 6) && out[3] == (int16_t)(5 * SOUND + 9), "sound reads back");
    Film_ReadAudio(&f, -1, out, 2);
    check(out[0] == 0 && out[1] == 0 && out[3] == 1, "silence before the start");
    Film_ReadAudio(&f, (int64_t)f.audio_n - 1, out, 2);
    check(out[2] == 0 && out[3] == 0, "silence after the end");
    check(Film_AudioAt(&f, 10.0, 22.0) == 10.0 * SOUND, "sound position at a tick");
    check(Film_AudioAt(&f, 10.5, 22.0) == 10.5 * SOUND, "sound position between ticks");
    Film_Free(&f);
}

static void test_cap(void) {
    Film f;
    uint32_t i;
    uint64_t cap = (uint64_t)FILM_AUDIO_CHUNK * 4u + 60000u;

    make(&f, cap, TICKS);
    check(f.first > 0 && f.dropped == f.first, "the cap drops the oldest ticks");
    check(f.bytes <= cap, "the cap holds");
    Film_BeginRead(&f);
    for (i = f.first; i < f.n; i++) {
        Film_Seek(&f, i);
        check(same(&f, i), "ticks after a drop");
    }
    Film_Seek(&f, 0);
    check(f.w_at == f.first && same(&f, f.first), "before the oldest is the oldest");
    Film_Free(&f);
}

static long file_size(const char *path) {
    FILE *fp = fopen(path, "rb");
    long n;
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    n = ftell(fp);
    fclose(fp);
    return n;
}

/* data's first `len` bytes to a file, byte `flip` changed (-1: none) */
static void put_file(const char *path, uint8_t *data, long len, long flip) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return;
    if (flip >= 0) data[flip] ^= 0x55;
    fwrite(data, 1, (size_t)len, fp);
    if (flip >= 0) data[flip] ^= 0x55;
    fclose(fp);
}

static void test_file(void) {
    static const char tag[FILM_TAG_LEN] = "build A", other[FILM_TAG_LEN] = "build B";
    const char *path = "theatre_test.acfilm", *bad = "theatre_test_bad.acfilm";
    FilmRegion r[2] = { { g_a, SIZE_A }, { g_b, SIZE_B } };
    Film f, g;
    char msg[128];
    uint32_t i, mission = 0;
    int16_t x[4], y[4];
    long size;
    uint8_t *data;
    FILE *fp;

    make(&f, (uint64_t)FILM_AUDIO_CHUNK * 4u + 60000u, TICKS); /* one that has dropped ticks */
    check(Film_Write(&f, path, tag, 7, msg, sizeof(msg)), "write a film");
    check(Film_Init(&g, r, 2, 1u << 30), "init for reading");
    check(!Film_Read(&g, path, other, &mission, msg, sizeof(msg)), "another build's film is refused");
    check(Film_Read(&g, path, tag, &mission, msg, sizeof(msg)), "read it back");
    check(mission == 7 && g.n == f.n - f.first && g.first == 0, "its mission and length");
    Film_BeginRead(&g);
    for (i = 0; i < g.n; i++) {
        Film_Seek(&g, i);
        check(same(&g, i + f.first), "a read film's ticks");
        check(g.t[i].cam[0] == f.t[i + f.first].cam[0], "a read film's cameras");
    }
    Film_ReadAudio(&f, (int64_t)f.t[f.first + 5].audio, x, 2);
    Film_ReadAudio(&g, (int64_t)g.t[5].audio, y, 2);
    check(memcmp(x, y, sizeof(x)) == 0, "a read film's sound");
    Film_EndRead(&g);

    size = file_size(path);
    data = malloc((size_t)size);
    fp = fopen(path, "rb");
    check(data && fp && fread(data, 1, (size_t)size, fp) == (size_t)size, "read the file's bytes");
    if (fp) fclose(fp);
    put_file(bad, data, size / 2, -1);
    check(!Film_Read(&g, bad, tag, NULL, msg, sizeof(msg)), "a film cut short is refused");
    check(g.n == f.n - f.first, "a refused file leaves the film in memory alone");
    put_file(bad, data, size, 0);
    check(!Film_Read(&g, bad, tag, NULL, msg, sizeof(msg)), "a file that is no film is refused");
    check(!Film_Read(&g, "no_such_film", tag, NULL, msg, sizeof(msg)), "a missing film is refused");
    for (i = 0; i < 150; i++) { /* damaged anywhere: refused or read, never past its buffers */
        put_file(bad, data, size, (long)(rnd() % (uint32_t)(size < 120000 ? size : 120000)));
        if (Film_Read(&g, bad, tag, NULL, msg, sizeof(msg)) && Film_BeginRead(&g)) {
            Film_Seek(&g, g.n - 1);
            Film_EndRead(&g);
        }
    }
    check(1, "damaged films do not crash");
    free(data);
    Film_Free(&g);
    Film_Free(&f);
    remove(path);
    remove(bad);
}

static int near_to(double a, double b, double eps) {
    return fabs(a - b) <= eps;
}

static void test_camera(void) {
    TheatreCam c, a, b;
    TheatreCamFollow f;
    double root[3] = { 1000, -200, 5000 }, eye[3] = { 1000, -900, 4000 }, e[3], at[3], d;
    double far_eye[3] = { 20000, -4000, -9000 };
    int16_t cam[8];
    int i, outside = 0;

    TheatreCam_Reset(&c);
    TheatreCam_FollowReset(&f);
    TheatreCam_OrbitFrom(&c, &f, 0, root, eye);
    TheatreCam_Orbit(&c, &f, root, 0, 1, e, at);
    check(near_to(e[0], eye[0], 1) && near_to(e[1], eye[1], 1) && near_to(e[2], eye[2], 1),
          "an orbit starts where the chase camera was");
    check(near_to(at[1], root[1] - c.lift, 1e-6), "an orbit looks above the root");
    TheatreCam_Reset(&c);
    TheatreCam_OrbitFrom(&c, &f, 0, root, far_eye);
    check(c.dist < 1500, "an orbit from a distant shot starts close");

    for (i = 0; i < 2000; i++) {
        TheatreCam_Move(&c, 1, 1, 1, -1, 0, 1, 1.0 / 60);
    }
    check(c.pitch <= 1.35 && c.dist <= 12000 && c.lift <= 3000, "an orbit's limits");

    TheatreCam_FollowReset(&f);
    TheatreCam_Reset(&c);
    c.mode = THEATRE_CAM_ORBIT;
    TheatreCam_Orbit(&c, &f, root, 0, 1, e, at);
    TheatreCam_Walls(&f, 700, 1.0 / 60, e, at);
    d = sqrt((e[0] - at[0]) * (e[0] - at[0]) + (e[1] - at[1]) * (e[1] - at[1]) + (e[2] - at[2]) * (e[2] - at[2]));
    check(near_to(d, 600, 1e-6), "a wall keeps the camera 100 in front of it");
    TheatreCam_Orbit(&c, &f, NULL, 1.0 / 60, 1, e, at);
    check(near_to(at[0], root[0], 1e-6), "a machine that is gone leaves the camera where it was");

    TheatreCam_FreeFrom(&c, eye, root);
    TheatreCam_Free(&c, e, at);
    TheatreCam_ToGame(e, at, cam);
    check(cam[0] == 1000 && cam[1] == -900 && cam[2] == 4000 && cam[3] == 0 && cam[7] == 0, "the eye in game units");
    check(near_to(atan2(cam[5] - cam[1], cam[6] - cam[2]), atan2(700, 1000), 2e-4), "the direction survives rounding");
    for (i = 0; i < 3000; i++) {
        TheatreCam_Move(&c, 1, -1, 0.3, 0.1, 1, 0, 1.0 / 10);
        TheatreCam_Free(&c, e, at);
        TheatreCam_ToGame(e, at, cam);
        outside += abs(cam[0]) > 32000 || abs(cam[1]) > 32000 || abs(cam[2]) > 32000;
    }
    check(!outside, "a free camera stays inside the world");

    TheatreCam_Reset(&a);
    a.mode = THEATRE_CAM_ORBIT;
    b = a;
    a.yaw = 3.1;
    b.yaw = -3.1;
    b.zoom = 4;
    TheatreCam_Mix(&a, &b, 0.5, &c);
    check(near_to(fabs(c.yaw), 3.14159265, 1e-6) && near_to(c.zoom, 2, 1e-9), "halfway between two cameras");
}

int main(void) {
    test_camera();
    test_pack();
    test_seek();
    test_load();
    test_audio();
    test_cap();
    test_file();
    printf("theatre_test: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails != 0;
}
