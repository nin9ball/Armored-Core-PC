/* The emblem tools' mirror drawing (docs/EMBLEM_TOOLS.md): R3 (the keyboard's [keys] r3, M) steps it through off,
 * left-right (about the picture's vertical middle, between pixels 31 and 32), top-bottom (its horizontal middle) and
 * four ways.
 *
 * It works where the tools plot, so every tool has it (fdat201.c's "emblem tools: mirror"):
 *   - func_8006C408, which every shape and the fill plot through, and func_8006C324, the pen's plot, tell
 *     port_emblem_mirror_plot each pixel they set: its mirror images are set to the same palette entry;
 *   - the fill (func_8006F220) is not mirrored pixel by pixel, which would paint inside the region it is still
 *     finding: its plots are left alone, and at its end it runs again from each mirrored seed (each run a fill of the
 *     region found there, as the game fills: nothing when that region already has the colour);
 *   - the shapes' previews and the cursor's dot in FULL VIEW (func_8007053C) are drawn mirrored by the port, from
 *     host memory, with the axis and a ghost of the cursor at its mirror images.
 * SCROLL moves the whole picture and is not mirrored. */
#include <string.h>

#include "host/emblem/emblem_int.h"
#include "host/emblem/emblem_mirror.h"

static int mode;                /* 0 off, 1 left-right, 2 top-bottom, 3 four ways */
static int fill_depth, refilling;
static int nbrush;

/* the mirror images of (x, y) under `m`: 0 to 3 points (a pure function: tests/emblem_mirror_test.c) */
int emm_points(int m, int x, int y, int *mx, int *my) {
    int n = 0;
    if (m & 1)
        mx[n] = 63 - x, my[n] = y, n++;
    if (m & 2)
        mx[n] = x, my[n] = 63 - y, n++;
    if (m == 3)
        mx[n] = 63 - x, my[n] = 63 - y, n++;
    return n;
}

static int active(void) { return mode != 0 && emb_setting(EMB_MIRROR); }

/* (x, y) was plotted in `colour`: its mirror images too, unless inside a fill (tests/emblem_mirror_test.c) */
void emm_plot(uint8_t *image, int colour, int x, int y) {
    int mx[3], my[3], n, i;
    if (!active() || fill_depth > 0)
        return;
    n = emm_points(mode, x, y, mx, my);
    for (i = 0; i < n; i++)
        emb_set_pixel(image, mx[i], my[i], colour);
}

void port_emblem_mirror_reset(void) {   /* a soft reset can leave a fill half done */
    fill_depth = refilling = 0;
    nbrush = 0;
}

void port_emblem_mirror_plot(unsigned int image, int colour, int x, int y) {
    if (active() && Emblem_MemValid(image, 0x800))
        emm_plot(PSX_PTR(image), colour, x, y);
}

int port_emblem_mirror_fill(int when, int x, int y, short *mx, short *my) {
    int px[3], py[3], n, i;
    if (when == 0) {
        fill_depth++;
        return 0;
    }
    if (when == 2) {
        refilling = 0;
        return 0;
    }
    if (fill_depth > 0)
        fill_depth--;
    if (fill_depth > 0 || refilling || !active())
        return 0;
    n = emm_points(mode, x, y, px, py);
    for (i = 0; i < n; i++)
        mx[i] = (short)px[i], my[i] = (short)py[i];
    refilling = n > 0;
    return n;
}

/* ---- the previews, drawn mirrored -------------------------------------------------------------------------- */
#define MAX_BRUSH 4096
static struct { int16_t x, y; uint8_t r, g, b, zoom; } brush[MAX_BRUSH];

void port_emblem_mirror_brush(int x, int y, const void *colour, int zoom) {
    const uint8_t *c = colour;
    int mx[3], my[3], n, i;
    if (!active() || !c)
        return;
    n = emm_points(mode, x, y, mx, my);
    for (i = 0; i < n && nbrush < MAX_BRUSH; i++, nbrush++) {
        brush[nbrush].x = (int16_t)mx[i];
        brush[nbrush].y = (int16_t)my[i];
        brush[nbrush].r = c[0], brush[nbrush].g = c[1], brush[nbrush].b = c[2];
        brush[nbrush].zoom = (uint8_t)(zoom != 0);
    }
}

/* ---- R3 --------------------------------------------------------------------------------------------------- */
void port_emblem_mirror_pre(EmbTick *t) {
    char k[16];
    int taps = t->ev[PADX_EV_R3];
    if (!emb_setting(EMB_MIRROR)) {
        emb_hint_part(EMB_HINT_MIRROR, NULL, NULL, 0);
        return;
    }
    if (taps > 0) {
        mode = (mode + taps) & 3;
        emb_sound(mode ? 2 : 0);
        Emblem_Log("emblem: mirror %s", mode == 0 ? "off" : mode == 1 ? "left-right" : mode == 2 ? "top-bottom" : "four ways");
    }
    /* lit: the axes, which the hint line draws as a small icon after the word */
    emb_hint_part(EMB_HINT_MIRROR, t->keyboard ? emb_key_name("r3", k, sizeof k) : "R3", "MIRROR", mode);
}

/* ---- drawing: the axes, the mirrored previews and cursors -------------------------------------------------- */
#define AXIS_BGR 0x2098F8u      /* the GARAGE title's orange, half over the picture */
#define GHOST_BGR 0xFFFFFFu

static void cell_box(int x, int y, int s, uint32_t bgr, int blend) {
    emb_tile(x - 1, y - 1, s + 2, 1, bgr, blend);
    emb_tile(x - 1, y + s, s + 2, 1, bgr, blend);
    emb_tile(x - 1, y, 1, s, bgr, blend);
    emb_tile(x + s, y, 1, s, bgr, blend);
}

void port_emblem_mirror_draw(const EmbDraw *d) {
    const EmbTick *t = d->t;
    int c = t->cell, n = c ? EMB_CANVAS_SIZE / c : 0, vx = t->view[0], vy = t->view[1], i, k, mx[3], my[3];
    if (!active() || !c) {
        nbrush = 0;
        return;
    }
    /* the axes on the canvas (two pixels astride the picture's middle) and ticks beside FULL VIEW */
    if (mode & 1) {
        int sx = EMB_CANVAS_X + (32 - vx) * c;
        if (sx > EMB_CANVAS_X && sx < EMB_CANVAS_X + EMB_CANVAS_SIZE)
            emb_tile(sx - 1, EMB_CANVAS_Y, 2, EMB_CANVAS_SIZE, AXIS_BGR, 0);
        emb_tile(EMB_FULLVIEW_X + 31, EMB_FULLVIEW_Y - 3, 2, 2, AXIS_BGR, -1);
        emb_tile(EMB_FULLVIEW_X + 31, EMB_FULLVIEW_Y + 65, 2, 2, AXIS_BGR, -1);
    }
    if (mode & 2) {
        int sy = EMB_CANVAS_Y + (32 - vy) * c;
        if (sy > EMB_CANVAS_Y && sy < EMB_CANVAS_Y + EMB_CANVAS_SIZE)
            emb_tile(EMB_CANVAS_X, sy - 1, EMB_CANVAS_SIZE, 2, AXIS_BGR, 0);
        emb_tile(EMB_FULLVIEW_X - 3, EMB_FULLVIEW_Y + 31, 2, 2, AXIS_BGR, -1);
        emb_tile(EMB_FULLVIEW_X + 65, EMB_FULLVIEW_Y + 31, 2, 2, AXIS_BGR, -1);
    }
    /* the previews' mirror images: FULL VIEW's dot, the canvas's cell */
    for (i = 0; i < nbrush; i++) {
        uint32_t bgr = (uint32_t)brush[i].b << 16 | (uint32_t)brush[i].g << 8 | brush[i].r;
        int x = brush[i].x, y = brush[i].y;
        if ((unsigned)x >= 64 || (unsigned)y >= 64)
            continue;
        emb_tile(EMB_FULLVIEW_X + x, EMB_FULLVIEW_Y + y, 1, 1, bgr, -1);
        if (brush[i].zoom && x >= vx && y >= vy && x < vx + n && y < vy + n)
            emb_tile(EMB_CANVAS_X + (x - vx) * c, EMB_CANVAS_Y + (y - vy) * c, c, c, bgr, -1);
    }
    nbrush = 0;
    /* the cursor's mirror images on the canvas, as ghosts: where the pen paints too */
    if (t->on && d->focus) {
        k = emm_points(mode, t->px, t->py, mx, my);
        for (i = 0; i < k; i++)
            if (mx[i] >= vx && my[i] >= vy && mx[i] < vx + n && my[i] < vy + n)
                cell_box(EMB_CANVAS_X + (mx[i] - vx) * c, EMB_CANVAS_Y + (my[i] - vy) * c, c, GHOST_BGR, 0);
    }
}
