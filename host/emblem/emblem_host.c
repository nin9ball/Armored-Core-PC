/* The emblem tools' side of the host (emblem_host.h): the port-only inputs, the pad kept from the game while the image
 * import has it, files and the disc.
 *
 * The inputs are read once a VBlank, in the pad filter psyq/libapi.c calls as it refreshes the game's pad buffer, so a
 * scripted --press of L3, R3, RLeft or RRight reaches the tools as a controller's does. The Ctrl chords come from SDL's
 * key events; they count only while the canvas has the pad (Emblem_ArmChords, at each paint step), and Ctrl then keeps
 * the keyboard's pad keys from the game: Z is Cross here, so an undo would else paint. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "host/disc_fs.h"
#include "host/emblem/emblem.h"
#include "host/emblem/emblem_host.h"
#include "host/input.h"
#include "psyq/gpu_insert.h"
#include "psyq/libapi.h"
#include "psyq/ps1mem.h"

#define KEEP 4                  /* blanks an event waits to be taken, and the chords stay armed */
#define QUEUE 32

static struct { unsigned long long blank; int kind; } queue[QUEUE];
static int nqueue;
static struct {
    unsigned held, armed;       /* the stick clicks held at the last blank; pressed alone (a tap on release) */
    int dir, rep;               /* the right stick's flick (-1, 0, 1) and the blanks to its next repeat */
    int rx, ry;
    unsigned long long chords_until;
    int keys_latched;           /* a chord's keys are still down */
} in;

static void event(int kind) {
    if (nqueue == QUEUE) {
        memmove(queue, queue + 1, sizeof queue[0] * (QUEUE - 1));
        nqueue--;
    }
    queue[nqueue].blank = Host_VBlankCount();
    queue[nqueue].kind = kind;
    nqueue++;
}

static int armed(void) { return Host_VBlankCount() < in.chords_until; }

static int stick127(int v) {    /* Host_PadStickAxes gives -4096..4096 */
    v = v * 127 / 4096;
    return v < -127 ? -127 : v > 127 ? 127 : v;
}

static void read_inputs(unsigned ext) {
    const unsigned both = PADX_L3 | PADX_R3;
    unsigned held = ext & both, up;
    int ax, ay, d;
    if (!Host_IsHeadless()) {
        const bool *keys = SDL_GetKeyboardState(NULL);
        if (keys && keys[EMBLEM_KEY_L3])
            held |= PADX_L3;
        if (keys && keys[EMBLEM_KEY_R3])
            held |= PADX_R3;
    }
    up = in.held & ~held;
    if (up & in.armed & PADX_L3)
        event(PADX_EV_L3);
    if (up & in.armed & PADX_R3)
        event(PADX_EV_R3);
    in.armed &= ~up;
    if (held == both)           /* both held: neither is a tap */
        in.armed = 0;
    else
        in.armed |= held & ~in.held;
    in.held = held;
    /* the right stick: a flick aside, held past 80 of 127 and further aside than up or down */
    Host_PadStickAxes(0, 1, &in.rx, &in.ry);
    in.rx = stick127(in.rx);
    in.ry = stick127(in.ry);
    ax = abs(in.rx);
    ay = abs(in.ry);
    d = ax >= 80 && ax > ay ? (in.rx < 0 ? -1 : 1) : ax >= 48 && ax > ay ? in.dir : 0;
    if (d != 0 && d != in.dir) {
        event(d < 0 ? PADX_EV_FLICK_LEFT : PADX_EV_FLICK_RIGHT);
        in.rep = 24;
    } else if (d != 0 && --in.rep <= 0) {
        event(d < 0 ? PADX_EV_FLICK_LEFT : PADX_EV_FLICK_RIGHT);
        in.rep = 6;
    }
    in.dir = d;
}

/* psyq/libapi.c, each blank: pad `port`'s buttons in reply order in, what the game gets of them out */
static unsigned short pad_filter(int port, unsigned short held) {
    unsigned short raw, mask;
    if (port != 0)
        return held;
    raw = Host_PadRawButtons(0);
    read_inputs((unsigned)((raw << 8 | raw >> 8) & 0xFFFF));
    mask = port_emblem_game_pad((unsigned short)(held << 8 | held >> 8));
    return (unsigned short)(mask << 8 | mask >> 8);
}

void Emblem_TakeEvents(int counts[PADX_EV_COUNT]) {
    unsigned long long now = Host_VBlankCount();
    int i;
    memset(counts, 0, sizeof(int) * PADX_EV_COUNT);
    for (i = 0; i < nqueue; i++)
        if (now - queue[i].blank <= KEEP)
            counts[queue[i].kind]++;
    nqueue = 0;
}

void Emblem_RightStick(int *x, int *y) {
    *x = in.rx;
    *y = in.ry;
}

void Emblem_ArmChords(void) { in.chords_until = Host_VBlankCount() + KEEP; }

int Emblem_ControllerConnected(void) { return Host_InputControllerCount() > 0; }

int Host_EmblemHandleEvent(const SDL_Event *ev) {
    if (ev->type == SDL_EVENT_DROP_FILE) {
        if (ev->drop.data)
            Emblem_ImageDrop(ev->drop.data);
        return 1;
    }
    if (ev->type != SDL_EVENT_KEY_DOWN || !(ev->key.mod & SDL_KMOD_CTRL) || !armed())
        return 0;
    switch (ev->key.scancode) {
    case SDL_SCANCODE_Z:
        event(ev->key.mod & SDL_KMOD_SHIFT ? PADX_EV_REDO : PADX_EV_UNDO);
        break;
    case SDL_SCANCODE_Y:
        event(PADX_EV_REDO);
        break;
    case SDL_SCANCODE_O:
        if (!ev->key.repeat)
            event(PADX_EV_OPEN);
        break;
    default:
        return 0;
    }
    in.keys_latched = 1;
    return 1;
}

int Host_EmblemHoldsKeyboard(const bool *keys) {
    if (armed() && (keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL])) {
        in.keys_latched = 1;
        return 1;
    }
    if (in.keys_latched && !keys[SDL_SCANCODE_Z] && !keys[SDL_SCANCODE_Y] && !keys[SDL_SCANCODE_O])
        in.keys_latched = 0;    /* else Ctrl let go first would leave Z pressing Cross */
    return in.keys_latched;
}

void Host_EmblemInit(void) { Psyq_PadFilter = pad_filter; }

void Host_EmblemReset(void) {
    Psyq_GpuInsertBefore(0, NULL);
    Psyq_GpuInsertEnd(NULL);
    port_emblem_reset();
    memset(&in, 0, sizeof in);
    nqueue = 0;
}

void Emblem_Log(const char *fmt, ...) {
    char line[1600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    Host_Log("%s\n", line);
}

/* ---- the game's memory --------------------------------------------------------------------------------------------- */
static int within(uint32_t addr, uint32_t size, const void *base, uint32_t len) {
    uint32_t b = PSX_ADDR(base);
    return addr >= b && size <= len && addr - b <= len - size;
}

int Emblem_MemValid(uint32_t addr, uint32_t size) {
    return within(addr, size, Ps1_Ram, PS1_RAM_SIZE) || within(addr, size, Ps1_Heap, PS1_HEAP_SIZE) ||
           within(addr, size, Ps1_Scratchpad, PS1_SCRATCHPAD_SIZE);
}

/* ---- files --------------------------------------------------------------------------------------------------------- */
#define MAX_READ (1u << 20)

int Emblem_IsSep(int c) {
#ifdef _WIN32
    return c == '\\' || c == '/';
#else
    return c == '/';            /* a file's name may hold a backslash */
#endif
}

int Emblem_PathNCmp(const char *a, const char *b, size_t n) {
#ifdef _WIN32
    return SDL_strncasecmp(a, b, n);
#else
    return strncmp(a, b, n);
#endif
}

int Emblem_FileRead(const char *path, uint8_t **data, size_t *n) {
    SDL_PathInfo info;
    void *p;
    *data = NULL;
    *n = 0;
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE || info.size == 0 || info.size > MAX_READ)
        return -1;
    p = SDL_LoadFile(path, n);
    if (!p)
        return -1;
    *data = malloc(*n ? *n : 1);
    if (*data)
        memcpy(*data, p, *n);
    SDL_free(p);
    return *data ? 0 : -1;
}

int Emblem_FileWrite(const char *path, const void *data, size_t n) {
    if (SDL_SaveFile(path, data, n))
        return 0;
    SDL_RemovePath(path);       /* a disk that filled up leaves no half a file */
    return -1;
}

int Emblem_FileExists(const char *path) { return SDL_GetPathInfo(path, NULL); }

int Emblem_MakeDir(const char *dir) { return SDL_CreateDirectory(dir) ? 0 : -1; }

int Emblem_CdReadFile(const char *path, uint8_t **data, uint32_t *size) {
    unsigned char body[2336];
    int lba = 0, len = 0, s, n;
    uint8_t *p;
    *data = NULL;
    *size = 0;
    if (Host_PakFind(path, &lba, &len) < 0 || len <= 0)
        return -1;
    n = (len + 2047) / 2048;
    p = malloc((size_t)n * 2048);
    if (!p)
        return -1;
    for (s = 0; s < n; s++) {
        if (Host_PakSector(lba + s, body) < 0) {
            free(p);
            return -1;
        }
        memcpy(p + (size_t)s * 2048, body + 8, 2048);
    }
    *data = p;
    *size = (uint32_t)len;
    return 0;
}
