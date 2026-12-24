/* The garage's emblem tools: the core (host/emblem/emblem.h, emblem_int.h, docs/EMBLEM_TOOLS.md).
 *
 * FDAT_201's emblem paint screen is a task (func_80068A20 makes it) whose step function changes with its mode: the
 * paint step func_80068C08 while the canvas has the pad, the menu, the zoom box, the sample picker, the colour editor
 * and the yes/no prompts otherwise. Every mode's step ends in func_8006BA08, which uploads the picture and its palette
 * from RAM to VRAM and draws the canvas (func_8006C554) and the palette. Four hooks (fdat201.c's "emblem
 * tools: core") bring the core in:
 *   - port_emblem_open at the task's making: the history starts over on the emblem it opened with;
 *   - port_emblem_paint_pre / _post around the paint step: the port-only inputs of the tick (host/emblem/emblem_host.c's
 *     Emblem_TakeEvents) go to the tools, which act before the game's step, so its own drawing shows the result;
 *   - port_emblem_canvas after the canvas is drawn: the tools' drawing (grid, mirror axis, hint line) is put into the
 *     list just after the canvas's ordering-table entry (psyq/libgpu.c's Psyq_GpuInsertBefore), from host memory, so
 *     the panel, the cursor and every window the game draws later cover it as they cover the canvas.
 * With [Garage] emblem_tools=0 every hook returns before reading anything.
 *
 * The tools themselves are one file each (emblem_history.c, emblem_mirror.c, emblem_pick.c, emblem_pan.c,
 * emblem_grid.c, emblem_hint.c, emblem_samples.c, emblem_import.c, emblem_library.c), and each reads its own setting.
 * The image import draws once more, at the end of the canvas's list (Psyq_GpuInsertEnd), over every window the game
 * draws, and holds pad 1 while it is open
 * (port_emblem_game_pad).
 * The editor's fields are read at their offsets in FDAT_201's Obj80068A20 (fdat201.h):
 * 0x84 the cell size, 0x86 the palette entry, 0x88 the picture, 0x8C the tool, 0x98 the cursor task (its 0x7E, 0x80:
 * x, y), 0x9C the view task (its 0x7C, 0x7E: the picture's pixel at the canvas's corner). */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/config.h"
#include "host/emblem/emblem_host.h"
#include "host/emblem/emblem.h"
#include "host/emblem/emblem_int.h"
#include "psyq/gpu_insert.h"
#include "psyq/libsnd.h"

/* ---- settings -------------------------------------------------------------------------------------------------- */
int emb_setting(int which) {
    const AcConfig *c = Host_Config();
    const int v[EMB_SETTINGS] = {
        [EMB_TOOLS] = c->emblem_tools, [EMB_UNDO] = c->emblem_undo, [EMB_MIRROR] = c->emblem_mirror,
        [EMB_PICK] = c->emblem_pick, [EMB_PAN] = c->emblem_pan, [EMB_GRID] = c->emblem_grid,
        [EMB_HINT] = c->emblem_hint, [EMB_SAMPLES] = c->emblem_samples, [EMB_IMPORT] = c->emblem_import,
        [EMB_LIBRARY] = c->emblem_library,
    };
    if (which < 0 || which >= EMB_SETTINGS || !c->emblem_tools)
        return 0;
    return v[which] != 0;
}

/* ---- the editor ------------------------------------------------------------------------------------------------ */
static struct {
    uint8_t *ed;              /* the editor task it opened with */
    uint8_t *palette;         /* D_8017E5D8 */
    int16_t *vab;             /* D_801A2318: the editor's sound bank */
    int was_on;               /* the tools were on at the last paint tick (off since: the history starts over) */
    int focus;                /* the paint step ran since the last canvas */
    EmbTick shown;            /* the editor as the last canvas drew it */
    int shown_focus, x0, y0;  /* ... whether the canvas had the pad, where frame 1's (0, 0) is in its list */
    int logged;
    int modal;                /* a tool has the whole screen (the image import) */
    unsigned canvases;        /* canvases drawn (the hint's banner lasts while it is set at each) */
} core;

static int read_editor(uint8_t *ed, EmbTick *t) {
    uint32_t cur, view, img;
    memset(t, 0, sizeof *t);
    if (!ed || !Emblem_MemValid(PSX_ADDR(ed), 0xA0))
        return 0;
    cur = *(uint32_t *)(ed + 0x98);
    view = *(uint32_t *)(ed + 0x9C);
    img = *(uint32_t *)(ed + 0x88);
    if (!Emblem_MemValid(cur, 0x84) || !Emblem_MemValid(view, 0x80) || !Emblem_MemValid(img, 0x800) || !core.palette)
        return 0;
    t->ed = ed;
    t->image = PSX_PTR(img);
    t->palette = core.palette;
    t->colour = ed + 0x86;
    t->tool = ed + 0x8C;
    t->view = (int16_t *)((uint8_t *)PSX_PTR(view) + 0x7C);
    t->cell = ed[0x84];
    t->cx = *(int16_t *)((uint8_t *)PSX_PTR(cur) + 0x7E);
    t->cy = *(int16_t *)((uint8_t *)PSX_PTR(cur) + 0x80);
    t->on = (unsigned)(t->cx - EMB_CANVAS_X) < EMB_CANVAS_SIZE && (unsigned)(t->cy - EMB_CANVAS_Y) < EMB_CANVAS_SIZE;
    if (t->cell == 2 || t->cell == 4 || t->cell == 8) {
        t->px = t->view[0] + (t->cx - EMB_CANVAS_X) / t->cell;
        t->py = t->view[1] + (t->cy - EMB_CANVAS_Y) / t->cell;
    } else {
        t->on = 0;
    }
    return 1;
}

void port_emblem_open(void *editor, void *palette, void *vab) {
    EmbTick t;
    core.ed = editor;         /* kept with the tools off too: switched on in the editor, they take it from here */
    core.palette = palette;
    core.vab = vab;
    core.logged = 0;
    if (!emb_setting(EMB_TOOLS)) {
        core.was_on = 0;
        return;
    }
    if (!read_editor(editor, &t))
        return;
    Emblem_Log("emblem: the editor opened (task 0x%08X, picture 0x%08X)", PSX_ADDR(editor), PSX_ADDR(t.image));
    port_emblem_history_open(&t);
    core.was_on = 1;
}

void port_emblem_paint_pre(void *editor, unsigned int pad) {
    EmbTick t;
    if (!emb_setting(EMB_TOOLS)) {
        core.was_on = 0;
        return;
    }
    if (editor != core.ed || !read_editor(editor, &t))
        return;
    t.pad = pad;
    Emblem_TakeEvents(t.ev);
    Emblem_RightStick(&t.sx, &t.sy);
    Emblem_ArmChords();
    t.keyboard = !Emblem_ControllerConnected();
    if (!core.was_on) {   /* switched on in the editor: what it shows now is where the history starts */
        port_emblem_history_open(&t);
        core.was_on = 1;
    }
    core.focus = 1;
    if (port_emblem_import_pre(&t))   /* the image import has the editor: no other tool acts on this tick's inputs */
        return;
    port_emblem_history_pre(&t);
    port_emblem_mirror_pre(&t);
    port_emblem_pick_pre(&t);
    port_emblem_pan_pre(&t);
}

void port_emblem_paint_post(void *editor, unsigned int pad) {
    EmbTick t;
    if (!emb_setting(EMB_TOOLS) || editor != core.ed || !read_editor(editor, &t))
        return;
    t.pad = pad;
    port_emblem_history_post(&t);
}

/* ---- drawing: GP0 packets in host memory, handed to the GPU inside the list's walk ------------------------------ */
#define MAX_WORDS 131072                        /* the image import's two pictures are a tile a pixel */
static uint32_t words[MAX_WORDS];
static int nwords;
static uint32_t cur_e1;
#define FONT_TPAGE 7u                           /* 4-bit texels from x 448, y 0 */
#define FONT_CLUT ((224u << 6) | (368u >> 4))   /* the font's CLUT at (368, 224) */

static int room(int n) { return nwords + n <= MAX_WORDS; }

static void e1p(uint32_t page, int blend) {
    uint32_t w = 0xE1000000u | (uint32_t)(blend & 3) << 5 | (page & 15);
    if (w != cur_e1 && room(1)) {
        words[nwords++] = w;
        cur_e1 = w;
    }
}

static void e1(int blend) { e1p(FONT_TPAGE, blend); }

void emb_texture_window_off(void) {
    if (room(1))
        words[nwords++] = 0xE2000000u;
}

void emb_sprite(int x, int y, int w, int h, int u, int v, int tpx, int clx, int cly, uint32_t bgr, int abr) {
    if (w <= 0 || h <= 0)
        return;
    e1p((uint32_t)(tpx >> 6), abr > 0 ? abr : 0);
    if (!room(4))
        return;
    words[nwords++] = (abr > 0 ? 0x66000000u : 0x64000000u) | (bgr & 0xFFFFFF);
    words[nwords++] = (uint32_t)((y + core.y0) & 0xFFFF) << 16 | (uint32_t)((x + core.x0) & 0xFFFF);
    words[nwords++] = ((uint32_t)cly << 6 | (uint32_t)clx >> 4) << 16 | (uint32_t)(v & 0xFF) << 8 | (uint32_t)(u & 0xFF);
    words[nwords++] = (uint32_t)(h & 0xFFFF) << 16 | (uint32_t)(w & 0xFFFF);
}

void emb_text_font(int x, int y, const char *s, int font, uint32_t bgr) {
    int adv = font == 6 ? 6 : 8;
    for (; *s; s++, x += adv) {
        int k = toupper((unsigned char)*s) - 0x20;
        if (font == 6 && *s == ':')   /* the 6 x 8 font's colon looks like a semicolon */
            k = '-' - 0x20;
        if (k > 94)
            k = '?' - 0x20;
        if (k <= 0)
            continue;
        if (font == 16)
            emb_sprite(x, y, 8, 16, (k & 31) * 8, (k >> 5) * 16, 448, 368, 224, bgr, 0);
        else
            emb_sprite(x, y, adv, 8, (k & 31) * 8, (font == 6 ? 0x48 : 0x30) + (k >> 5) * 8, 448, 368, 224, bgr, 0);
    }
}

void emb_tile(int x, int y, int w, int h, uint32_t bgr, int blend) {
    if (w <= 0 || h <= 0)
        return;
    if (blend >= 0)
        e1(blend);
    if (!room(3))
        return;
    x += core.x0;
    y += core.y0;
    words[nwords++] = (blend >= 0 ? 0x62000000u : 0x60000000u) | (bgr & 0xFFFFFF);
    words[nwords++] = (uint32_t)(y & 0xFFFF) << 16 | (uint32_t)(x & 0xFFFF);
    words[nwords++] = (uint32_t)(h & 0xFFFF) << 16 | (uint32_t)(w & 0xFFFF);
}

void emb_text(int x, int y, const char *s, uint32_t bgr) {
    for (; *s; s++, x += EMB_GLYPH_W) {
        int k = toupper((unsigned char)*s) - 0x20;
        if (k <= 0 || k > 94)
            continue;
        e1(0);
        if (!room(4))
            return;
        words[nwords++] = 0x64000000u | (bgr & 0xFFFFFF);
        words[nwords++] = (uint32_t)((y + core.y0) & 0xFFFF) << 16 | (uint32_t)((x + core.x0) & 0xFFFF);
        words[nwords++] = FONT_CLUT << 16 | (uint32_t)((k >> 5) * EMB_GLYPH_H) << 8 | (uint32_t)((k & 31) * EMB_GLYPH_W);
        words[nwords++] = (uint32_t)EMB_GLYPH_H << 16 | EMB_GLYPH_W;
    }
}

static void draw(void) {
    EmbDraw d;
    d.t = &core.shown;
    d.focus = core.shown_focus;
    nwords = 0;
    cur_e1 = 0;
    emb_texture_window_off();   /* the hint line's font: the list may have one set */
    port_emblem_grid_draw(&d);
    port_emblem_mirror_draw(&d);
    port_emblem_hint_draw(&d);
    if (nwords > 1)
        Psyq_GpuDrawPrims(words, nwords);
}

/* the image import, over everything the list draws */
static void draw_top(void) {
    EmbDraw d;
    d.t = &core.shown;
    d.focus = core.shown_focus;
    nwords = 0;
    cur_e1 = 0;
    emb_texture_window_off();
    port_emblem_import_top(&d);
    if (nwords > 1)
        Psyq_GpuDrawPrims(words, nwords);
}

void port_emblem_canvas(void *editor, unsigned int next_entry, int x0, int y0) {
    if (!emb_setting(EMB_TOOLS) || editor != core.ed || !read_editor(editor, &core.shown))
        return;
    core.canvases++;
    core.shown_focus = core.focus;
    core.focus = 0;
    core.x0 = x0;
    core.y0 = y0;
    if (!core.logged && getenv("AC_EMBLEM_LOG")) {
        Emblem_Log("emblem: canvas: frame 1 at (%d, %d) in its list, drawn before the entry at 0x%08X; cell %d, view "
                 "(%d, %d), cursor (%d, %d)", x0, y0, next_entry, core.shown.cell, core.shown.view[0],
                 core.shown.view[1], core.shown.cx, core.shown.cy);
        core.logged = 1;
    }
    Psyq_GpuInsertBefore(next_entry, draw);
    Psyq_GpuInsertEnd(draw_top);
}

unsigned short port_emblem_game_pad(unsigned short mask) { return port_emblem_import_game_pad(mask); }

void emb_set_modal(int on) { core.modal = on; }
int emb_modal(void) { return core.modal; }

static struct { char keys[24], action[40], keys2[16], action2[16]; unsigned at, life; int set; } banner;

void emb_hint_banner(const char *keys, const char *action) {
    snprintf(banner.keys, sizeof banner.keys, "%s", keys ? keys : "");
    snprintf(banner.action, sizeof banner.action, "%s", action ? action : "");
    banner.keys2[0] = banner.action2[0] = 0;
    banner.at = core.canvases;
    banner.life = 6;   /* (the picker's scroll steps between) */
    banner.set = 1;
}

void emb_hint_banner_more(const char *keys, const char *action) {
    snprintf(banner.keys2, sizeof banner.keys2, "%s", keys ? keys : "");
    snprintf(banner.action2, sizeof banner.action2, "%s", action ? action : "");
}

void emb_hint_notice(const char *keys, const char *action, int canvases) {
    emb_hint_banner(keys, action);
    banner.life = (unsigned)canvases;
}

int emb_hint_banner_get(const char **keys, const char **action) {
    if (!banner.set || core.canvases - banner.at > banner.life)
        return 0;
    *keys = banner.keys;
    *action = banner.action;
    return 1;
}

int emb_hint_banner_more_get(const char **keys, const char **action) {
    *keys = banner.keys2;
    *action = banner.action2;
    return banner.keys2[0] != 0;
}

uint8_t *emb_palette(void) { return core.palette; }

/* ---- shared helpers -------------------------------------------------------------------------------------------- */
void emb_sound(int key) {
    if (core.vab)
        SsUtKeyOn(*core.vab, 0, (short)key, 0x3C, 0, 0x7F, 0x7F);
}

int emb_pixel(const uint8_t *image, int x, int y) {
    if ((unsigned)x >= 64 || (unsigned)y >= 64)
        return 0;
    return x & 1 ? image[x / 2 + y * 32] >> 4 : image[x / 2 + y * 32] & 0xF;
}

void emb_set_pixel(uint8_t *image, int x, int y, int c) {
    uint8_t *p;
    if ((unsigned)x >= 64 || (unsigned)y >= 64)
        return;
    p = image + x / 2 + y * 32;
    *p = (uint8_t)(x & 1 ? (*p & 0x0F) | (c & 0xF) << 4 : (*p & 0xF0) | (c & 0xF));
}

static struct { char keys[24], action[24]; int lit, set; } hint[EMB_HINT_PARTS];
static EmbHintPart hint_out[EMB_HINT_PARTS];

void emb_hint_part(int part, const char *keys, const char *action, int lit) {
    if (part < 0 || part >= EMB_HINT_PARTS)
        return;
    hint[part].set = keys != NULL;
    snprintf(hint[part].keys, sizeof hint[part].keys, "%s", keys ? keys : "");
    snprintf(hint[part].action, sizeof hint[part].action, "%s", action ? action : "");
    hint[part].lit = lit;
}

const EmbHintPart *emb_hint_parts(void) {
    int i;
    for (i = 0; i < EMB_HINT_PARTS; i++) {
        hint_out[i].keys = hint[i].set ? hint[i].keys : NULL;
        hint_out[i].action = hint[i].action;
        hint_out[i].lit = hint[i].lit;
    }
    return hint_out;
}

const char *emb_key_name(const char *key, char *buf, int size) {
    static const char *const names[][2] = {   /* host/input.c's keyboard, and emblem_host.c's keys for the stick clicks */
        {"cross", "Z"}, {"circle", "X"}, {"square", "A"}, {"triangle", "S"}, {"l1", "Q"}, {"r1", "E"},
        {"l3", EMBLEM_KEY_L3_NAME}, {"r3", EMBLEM_KEY_R3_NAME},
    };
    size_t i;
    snprintf(buf, (size_t)size, "?");
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(key, names[i][0]) == 0)
            snprintf(buf, (size_t)size, "%s", names[i][1]);
    return buf;
}

void port_emblem_reset(void) {
    port_emblem_import_reset();
    port_emblem_mirror_reset();
    port_emblem_samples_reset();
    memset(&core, 0, sizeof core);
    memset(&banner, 0, sizeof banner);
    memset(hint, 0, sizeof hint);
    nwords = 0;
}
