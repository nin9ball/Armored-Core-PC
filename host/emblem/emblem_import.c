/* The emblem tools' image import (docs/EMBLEM_TOOLS.md, [Garage] emblem_import): a photo or any picture made into the
 * emblem, with its framing, palette, dithering and tone adjusted on a screen of its own, as in the browser editor
 * (its "image import"), drawn in the paint screen's style from the game's
 * own window frames, fonts and pad glyphs.
 *
 * It opens from the emblem menu's IMPORT row (a seventh row the hooks add to the game's menu: "emblem tools: menu" in
 * fdat201.c), on the picture browser (host/emblem/emblem_browse.c), whose chosen picture comes here and to which
 * Circle goes back. While the canvas has the pad, Ctrl+O (Windows' open dialog, on a thread of its own) or a picture
 * file dropped onto the window opens the import screen at once (host/emblem/emblem_image.c decodes either), as does
 * AC_EMBLEM_IMPORT_AT=blank:path in a scripted run.
 * While it is open it has pad 1 (port_emblem_game_pad keeps the buttons from the game, and keeps those still held when it
 * closes until they are let go), the game's step runs on with nothing pressed, and the other tools stand aside. Its
 * window is drawn at the end of the canvas's list, over everything, with the panels dimmed as the game's menu dims them.
 *
 * Controls, as the browser editor's: Up / Down choose a row, Left / Right change its value, Cross uses it (FRAME moves
 * the picture with the d-pad and zooms with L1 / R1; KEY COLOR aims at the source and picks the background colour);
 * Square applies, Circle cancels. Applying writes the picture and the palette into the editor's own, as an undo does,
 * so the game's next step shows it and the history takes it as one step. The conversion is host/emblem/emblem_convert.c. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/emblem/emblem_host.h"
#include "host/emblem/emblem.h"
#include "host/emblem/emblem_convert.h"
#include "host/emblem/emblem_import.h"
#include "host/emblem/emblem_int.h"

/* the window, the browser editor's: the source at (16, 48), the result at (168, 48), the rows from (168, 132) */
#define WX 8
#define WY 40
#define WW 308
#define WH 196
#define SRC_X 16
#define SRC_Y 48
#define RES_X 168
#define RES_Y 48
#define VISIBLE_ROWS 8

#define DIRS (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)
#define TEXT_BGR 0x808080u
#define DIM_BGR 0x404040u
#define SUB_BGR 0xD8D8D8u      /* the windows' backing: 27 subtracted, as func_8005F5E8's */

enum { PH_CLOSED, PH_OPENING, PH_SHOWN, PH_CLOSING };
enum { SCR_IMPORT, SCR_BROWSE };   /* what the window shows */
enum { MODE_ROWS, MODE_FRAME, MODE_KEY };
enum { ROW_FRAME, ROW_FIT, ROW_SCALE, ROW_PAL, ROW_COLORS, ROW_DITHER, ROW_DAMT, ROW_BG, ROW_KEY, ROW_TOL, ROW_ALPHA,
       ROW_BRI, ROW_CON, ROW_SAT, ROW_SHARP, ROW_RESET, ROW_APPLY, ROW_CANCEL, ROWS };
static const char *const row_label[ROWS] = {
    "FRAME", "FIT", "SCALING", "PALETTE", "COLORS", "DITHER", "DITHER AMT", "BACKGROUND", "KEY COLOR", "TOLERANCE",
    "ALPHA CUT", "BRIGHTNESS", "CONTRAST", "SATURATION", "SHARPEN", "RESET", "APPLY", "CANCEL",
};

static struct {
    int phase, screen, mode, sel, top, px, py;
    int from_browser;               /* the import screen's picture came from the browser: Circle goes back to it */
    int browse_due;                 /* the menu's IMPORT: the browser opens at the next paint step */
    int menu_rows;                  /* the emblem menu's rows, as it opened (6; 7 or 8 with IMPORT and SAVE) */
    int menu_extra[2];              /* its added rows' kinds, as it opened: 0 IMPORT, 1 SAVE (-1 none) */
    int cur[4];                     /* the window's outline while it opens or closes */
    int apply;                      /* closing: the picture becomes the emblem */
    EmbSrc src;
    char name[96];
    EmbFraming fr;
    EmbImportOpts o;
    int key[3], key_picked;
    uint8_t cur_pal[16][3];         /* the editor's palette (5 bits) as the import opened */
    EmbResult res;
    uint8_t frame[128 * 128 * 4];   /* the framed source as the window shows it */
    int dirty;
    unsigned short held, pressed;   /* pad 1, as the blanks gave it: held now (open or not), pressed since the last tick
                                       (while open: a button held as it opens is not a press) */
    unsigned short latched;         /* held as it closed: kept from the game until let go */
    unsigned short rep_dirs;
    int rep_n;
    uint32_t last_tick;
    int keyboard;
} imp;

static struct { int parsed, done; uint32_t at; char path[512]; } script;   /* AC_EMBLEM_IMPORT_AT */

/* ---- the conversion ----------------------------------------------------------------------------------------------- */
static void process(void) {
    emb_convert(&imp.src, &imp.fr, &imp.o, imp.key_picked ? imp.key : NULL, (const uint8_t(*)[3])imp.cur_pal, &imp.res);
    emb_frame(&imp.src, &imp.fr, imp.o.fit, !imp.o.pixel, 128, imp.frame);
}

/* the window opening from a line across the middle, as the game's windows (func_8005BA2C) */
static void open_window(int screen) {
    imp.screen = screen;
    imp.phase = PH_OPENING;
    imp.cur[0] = WX + WH / 2;
    imp.cur[1] = WY + WH / 2;
    imp.cur[2] = WW - WH;
    imp.cur[3] = 0;
    imp.pressed = 0;
    imp.rep_dirs = 0;
    imp.rep_n = 0;
    emb_set_modal(1);
    emb_sound(6);
}

/* the import screen on a picture (taken: freed here) */
static int start_import(EmblemImage *im, const uint8_t *palette) {
    int i, exact = im->w == EMB_W && im->h == EMB_W;
    emb_src_free(&imp.src);
    if (emb_src_init(&imp.src, im->rgba, im->w, im->h)) {
        Emblem_Log("emblem: import: %s could not be taken (%dx%d)", im->name, im->w, im->h);
        Emblem_ImageFree(im);
        emb_sound(0);
        return -1;
    }
    snprintf(imp.name, sizeof imp.name, "%s", im->name);
    Emblem_ImageFree(im);
    emb_import_defaults(&imp.o);
    if (exact)                      /* a 64 x 64 picture is taken pixel for pixel */
        imp.o.pixel = 1;
    imp.key_picked = 0;
    imp.mode = MODE_ROWS;
    imp.sel = imp.top = 0;
    imp.px = imp.py = 64;
    imp.apply = 0;
    emb_framing_reset(&imp.src, &imp.fr);
    for (i = 0; i < 16; i++) {
        imp.cur_pal[i][0] = (uint8_t)(palette[i * 4] >> 3);
        imp.cur_pal[i][1] = (uint8_t)(palette[i * 4 + 1] >> 3);
        imp.cur_pal[i][2] = (uint8_t)(palette[i * 4 + 2] >> 3);
    }
    process();
    imp.screen = SCR_IMPORT;
    Emblem_Log("emblem: import: %s (%dx%d): %d colours%s", imp.name, imp.src.w, imp.src.h, imp.res.colors,
             imp.res.has_clear ? " and clear" : "");
    return 0;
}

/* Ctrl+O, a drop, AC_EMBLEM_IMPORT_AT: the import screen in a window of its own */
static void open_with(EmblemImage *im, const EmbTick *t) {
    imp.from_browser = 0;
    if (start_import(im, t->palette) == 0)
        open_window(SCR_IMPORT);
}

static void close_window(int apply) {
    imp.apply = apply;
    imp.mode = MODE_ROWS;
    imp.phase = PH_CLOSING;
    imp.cur[0] = WX;
    imp.cur[1] = WY;
    imp.cur[2] = WW;
    imp.cur[3] = WH;
    emb_sound(apply ? 2 : 0);
}

static void closed(void) {
    imp.phase = PH_CLOSED;
    imp.latched = imp.held;         /* what is still held stays from the game until let go */
    emb_src_free(&imp.src);
    emb_browse_close();
    emb_set_modal(0);
}

/* the import screen's cancel: back to the browser it came from, else the window closes */
static void cancel_import(void) {
    if (imp.from_browser) {
        imp.screen = SCR_BROWSE;
        imp.mode = MODE_ROWS;
        emb_src_free(&imp.src);
        emb_sound(0);
        Emblem_Log("emblem: import: back to the picture browser");
    } else {
        close_window(0);
    }
}

/* the result into the editor's own picture and palette (D_8017E5D8: r, g, b, 0x60, 8 bits a channel) */
static void write_result(EmbTick *t) {
    int x, y, i;
    for (y = 0; y < EMB_W; y++)
        for (x = 0; x < EMB_W; x++)
            emb_set_pixel(t->image, x, y, imp.res.pix[x + y * EMB_W]);
    for (i = 1; i < 16; i++) {
        t->palette[i * 4] = (uint8_t)(imp.res.pal[i][0] << 3);
        t->palette[i * 4 + 1] = (uint8_t)(imp.res.pal[i][1] << 3);
        t->palette[i * 4 + 2] = (uint8_t)(imp.res.pal[i][2] << 3);
    }
    Emblem_Log("emblem: import: applied %s: %d colours%s", imp.name, imp.res.colors, imp.res.has_clear ? " and clear" : "");
}

/* ---- the rows ----------------------------------------------------------------------------------------------------- */
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

static int row_off(int r) {
    return (r == ROW_COLORS && imp.o.pal != EMB_PAL_NEW) || (r == ROW_DAMT && imp.o.dither == EMB_DITHER_NONE) ||
           (r == ROW_TOL && imp.o.bg == EMB_BG_KEEP);
}

static void row_value(int r, char *out, int size) {
    static const char *const fit[] = {"FILL", "WHOLE", "STRETCH"}, *const pal[] = {"NEW", "CURRENT", "DEFAULT"};
    static const char *const dither[] = {"NONE", "DIFFUSE", "PATTERN"}, *const bg[] = {"KEEP", "EDGES", "ALL"};
    const EmbImportOpts *o = &imp.o;
    *out = 0;
    switch (r) {
    case ROW_FRAME:
        if (imp.mode == MODE_FRAME)
            snprintf(out, size, "MOVING");
        else
            snprintf(out, size, "%d%%", (int)floor(imp.fr.zoom * 100 + 0.5));
        break;
    case ROW_FIT: snprintf(out, size, "%s", fit[clampi(o->fit, 0, 2)]); break;
    case ROW_SCALE: snprintf(out, size, "%s", o->pixel ? "PIXEL" : "SMOOTH"); break;
    case ROW_PAL: snprintf(out, size, "%s", pal[clampi(o->pal, 0, 2)]); break;
    case ROW_COLORS: snprintf(out, size, "%d", o->colors); break;
    case ROW_DITHER: snprintf(out, size, "%s", dither[clampi(o->dither, 0, 2)]); break;
    case ROW_DAMT: snprintf(out, size, "%d", o->damt); break;
    case ROW_BG: snprintf(out, size, "%s", bg[clampi(o->bg, 0, 2)]); break;
    case ROW_KEY: snprintf(out, size, "%s", imp.mode == MODE_KEY ? "PICKING" : imp.key_picked ? "PICKED" : "AUTO"); break;
    case ROW_TOL: snprintf(out, size, "%d", o->tol); break;
    case ROW_ALPHA: snprintf(out, size, "%d", o->alpha); break;
    case ROW_BRI: snprintf(out, size, "%d", o->bri); break;
    case ROW_CON: snprintf(out, size, "%d", o->con); break;
    case ROW_SAT: snprintf(out, size, "%d", o->sat); break;
    case ROW_SHARP: snprintf(out, size, "%d", o->sharp); break;
    }
}

/* a row's value a step up (d 1) or down (-1): 1 if it changed */
static int row_step(int r, int d) {
    EmbImportOpts *o = &imp.o;
    int *v = NULL, lo = 0, hi = 0, st = 1, cyc = 0, old;
    switch (r) {
    case ROW_FIT: v = &o->fit; cyc = 3; break;
    case ROW_SCALE: v = &o->pixel; cyc = 2; break;
    case ROW_PAL: v = &o->pal; cyc = 3; break;
    case ROW_COLORS: v = &o->colors; lo = 1; hi = 15; break;
    case ROW_DITHER: v = &o->dither; cyc = 3; break;
    case ROW_DAMT: v = &o->damt; lo = 0; hi = 100; st = 10; break;
    case ROW_BG: v = &o->bg; cyc = 3; break;
    case ROW_TOL: v = &o->tol; lo = 0; hi = 100; st = 4; break;
    case ROW_ALPHA: v = &o->alpha; lo = 1; hi = 255; st = 16; break;
    case ROW_BRI: v = &o->bri; lo = -100; hi = 100; st = 10; break;
    case ROW_CON: v = &o->con; lo = -100; hi = 100; st = 10; break;
    case ROW_SAT: v = &o->sat; lo = -100; hi = 100; st = 10; break;
    case ROW_SHARP: v = &o->sharp; lo = 0; hi = 100; st = 10; break;
    default: return 0;
    }
    old = *v;
    *v = cyc ? (*v + d + cyc) % cyc : clampi(*v + d * st, lo, hi);
    if (r == ROW_FIT && *v != old)
        emb_framing_reset(&imp.src, &imp.fr);
    if (*v != old)
        imp.dirty = 1;
    return *v != old;
}

static void row_use(int r) {
    switch (r) {
    case ROW_FRAME:
        imp.mode = MODE_FRAME;
        emb_sound(2);
        break;
    case ROW_KEY:
        imp.mode = MODE_KEY;
        emb_sound(2);
        break;
    case ROW_RESET:
        emb_import_defaults(&imp.o);
        imp.key_picked = 0;
        emb_framing_reset(&imp.src, &imp.fr);
        imp.dirty = 1;
        emb_sound(2);
        break;
    case ROW_APPLY:
        close_window(1);
        break;
    case ROW_CANCEL:
        cancel_import();
        break;
    default:
        emb_sound(row_step(r, 1) ? 1 : 0);
        break;
    }
}

static void pick_key(void) {
    const uint8_t *q = imp.frame + ((size_t)clampi(imp.py, 0, 127) * 128 + clampi(imp.px, 0, 127)) * 4;
    imp.key[0] = q[0];
    imp.key[1] = q[1];
    imp.key[2] = q[2];
    imp.key_picked = 1;
    if (imp.o.bg == EMB_BG_KEEP)
        imp.o.bg = EMB_BG_EDGES;
    imp.mode = MODE_ROWS;
    imp.dirty = 1;
    emb_sound(2);
    Emblem_Log("emblem: import: the background key (%d, %d, %d) from the source at (%d, %d)", q[0], q[1], q[2], imp.px,
             imp.py);
}

/* ---- each tick ---------------------------------------------------------------------------------------------------- */
/* presses, and a held direction again after 6 ticks and then every 3, as the game's menus repeat */
static unsigned short with_repeats(unsigned short held, unsigned short pressed) {
    unsigned short dirs = held & DIRS;
    if (dirs && dirs == imp.rep_dirs) {
        if (++imp.rep_n >= 6 && (imp.rep_n - 6) % 3 == 0)
            pressed |= dirs;
    } else {
        imp.rep_dirs = dirs;
        imp.rep_n = 0;
    }
    return pressed;
}

static void animate(void) {
    int *c = imp.cur;
    if (imp.phase == PH_OPENING) {   /* twelve pixels a side a tick */
        int x0 = c[0] - 12 > WX ? c[0] - 12 : WX, y0 = c[1] - 12 > WY ? c[1] - 12 : WY;
        int x1 = c[0] + c[2] + 12 < WX + WW ? c[0] + c[2] + 12 : WX + WW;
        int y1 = c[1] + c[3] + 12 < WY + WH ? c[1] + c[3] + 12 : WY + WH;
        c[0] = x0;
        c[1] = y0;
        c[2] = x1 - x0;
        c[3] = y1 - y0;
        if (x0 == WX && y0 == WY && x1 == WX + WW && y1 == WY + WH)
            imp.phase = PH_SHOWN;
    } else {
        c[0] += 12;
        c[1] += 12;
        c[2] -= 24;
        c[3] -= 24;
    }
}

static void tick(EmbTick *t) {
    unsigned short pressed = imp.pressed, held = imp.held, act;
    int dx, dy;
    imp.pressed = 0;
    imp.keyboard = t->keyboard;
    if (imp.phase == PH_OPENING) {
        animate();
        return;
    }
    if (imp.phase == PH_CLOSING) {
        animate();
        if (imp.cur[2] <= 0 || imp.cur[3] <= 0) {
            if (imp.apply)
                write_result(t);
            else
                Emblem_Log("emblem: import: cancelled");
            closed();
        }
        return;
    }
    act = with_repeats(held, pressed);
    if (imp.screen == SCR_BROWSE) {
        EmblemImage im;
        int r = emb_browse_tick(held, pressed, act, &im);
        if (r == BROWSE_CHOSEN) {
            imp.from_browser = 1;
            start_import(&im, t->palette);
        } else if (r == BROWSE_CLOSE) {
            close_window(0);
        }
        return;
    }
    dx = (held & PAD_RIGHT ? 1 : 0) - (held & PAD_LEFT ? 1 : 0);
    dy = (held & PAD_DOWN ? 1 : 0) - (held & PAD_UP ? 1 : 0);
    if (imp.mode == MODE_KEY) {
        imp.px = clampi(imp.px + 2 * dx, 0, 127);
        imp.py = clampi(imp.py + 2 * dy, 0, 127);
        if (pressed & PAD_CROSS)
            pick_key();
        else if (pressed & PAD_CIRCLE) {
            imp.mode = MODE_ROWS;
            emb_sound(0);
        }
    } else if (imp.mode == MODE_FRAME) {
        double sw, sh;
        emb_frame_size(&imp.src, &imp.fr, imp.o.fit, &sw, &sh);
        if (dx || dy) {             /* an emblem pixel a tick */
            imp.fr.cx += dx * sw / EMB_W;
            imp.fr.cy += dy * sh / EMB_W;
            imp.dirty = 1;
        }
        if (held & PAD_R1) {
            imp.fr.zoom = imp.fr.zoom * 1.05 > 32 ? 32 : imp.fr.zoom * 1.05;
            imp.dirty = 1;
        } else if (held & PAD_L1) {
            imp.fr.zoom = imp.fr.zoom / 1.05 < 0.2 ? 0.2 : imp.fr.zoom / 1.05;
            imp.dirty = 1;
        }
        if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
            imp.mode = MODE_ROWS;
            emb_sound(2);
        }
    } else {
        if (act & PAD_UP) {
            imp.sel = (imp.sel + ROWS - 1) % ROWS;
            emb_sound(1);
        } else if (act & PAD_DOWN) {
            imp.sel = (imp.sel + 1) % ROWS;
            emb_sound(1);
        }
        if (act & PAD_RIGHT) {
            if (row_step(imp.sel, 1))
                emb_sound(1);
        } else if (act & PAD_LEFT) {
            if (row_step(imp.sel, -1))
                emb_sound(1);
        }
        if (pressed & PAD_CROSS)
            row_use(imp.sel);
        else if (pressed & PAD_SQUARE)
            close_window(1);
        else if (pressed & PAD_CIRCLE)
            cancel_import();
        if (imp.sel < imp.top)
            imp.top = imp.sel;
        else if (imp.sel >= imp.top + VISIBLE_ROWS)
            imp.top = imp.sel - (VISIBLE_ROWS - 1);
    }
    if (imp.dirty && imp.phase == PH_SHOWN) {
        imp.dirty = 0;
        process();
    }
}

static void read_script(void) {
    const char *e = getenv("AC_EMBLEM_IMPORT_AT"), *colon;
    script.parsed = 1;
    if (!e || !(colon = strchr(e, ':')))
        return;
    script.at = (uint32_t)strtoul(e, NULL, 10);
    snprintf(script.path, sizeof script.path, "%s", colon + 1);
    Emblem_Log("emblem: import: AC_EMBLEM_IMPORT_AT opens %s at blank %u (or the first paint step after it)", script.path,
             script.at);
}

void port_emblem_import_reset(void) {
    if (imp.phase != PH_CLOSED)
        closed();
    imp.browse_due = 0;
    imp.latched = 0;
}

int port_emblem_import_pre(EmbTick *t) {
    EmblemImage im;
    int dropped = 0;
    imp.last_tick = (uint32_t)Host_VBlankCount();
    if (!emb_setting(EMB_IMPORT)) {
        if (imp.phase != PH_CLOSED) {
            Emblem_Log("emblem: import: switched off while open: closed");
            closed();
        }
        return 0;
    }
    if (imp.phase != PH_CLOSED) {
        tick(t);
        return 1;
    }
    if (!script.parsed)
        read_script();
    if (imp.browse_due) {           /* the menu's IMPORT row */
        imp.browse_due = 0;
        imp.from_browser = 1;
        emb_browse_open();
        open_window(SCR_BROWSE);
        return 1;
    }
    if (t->ev[PADX_EV_OPEN]) {      /* Ctrl+O: the open dialog, the game running on behind it */
        if (Emblem_ImageDialog() == 0) {
            Emblem_Log("emblem: import: the open dialog (Ctrl+O)");
            emb_sound(6);
        } else {
            Emblem_Log("emblem: import: Ctrl+O: no open dialog (%s)", Emblem_ImageBusy() ? "one is open already" :
                     "no window");
            emb_sound(0);
        }
    }
    if (script.path[0] && !script.done && (uint32_t)Host_VBlankCount() >= script.at) {
        script.done = 1;
        if (Emblem_ImageLoad(script.path, &im) == 0)
            open_with(&im, t);
        else
            Emblem_Log("emblem: import: AC_EMBLEM_IMPORT_AT: %s could not be read", script.path);
    } else if (Emblem_ImageTake(&im, &dropped)) {
        Emblem_Log("emblem: import: %s from %s", im.name, dropped ? "a drop onto the window" : "the open dialog");
        open_with(&im, t);
    }
    return imp.phase != PH_CLOSED;
}

/* ---- the emblem menu's added rows ("emblem tools: menu" in fdat201.c) ----------------------------------- */
/* ZOOM UNDO CLEAR SAMPLE, then IMPORT (the import on) and SAVE (Saved emblems on: emblem_library.c), then APPLY CANCEL.
 * The rows are latched as the menu opens (its window's height and the rows' step, kept till it closes). */
int port_emblem_menu_open(void) {
    imp.menu_extra[0] = imp.menu_extra[1] = -1;
    imp.menu_rows = 6;
    if (emb_setting(EMB_IMPORT))
        imp.menu_extra[imp.menu_rows++ - 6] = 0;
    if (emb_setting(EMB_LIBRARY))
        imp.menu_extra[imp.menu_rows++ - 6] = 1;
    return port_emblem_menu_h();
}

int port_emblem_menu_rows(void) { return imp.menu_rows >= 6 && imp.menu_rows <= 8 ? imp.menu_rows : 6; }

/* a row every 0x18, the game's; eight a row every 0x15, so that they take the seven's height (0xA8): the game leaves the
 * menu open under the SAMPLE picker, and an eighth row at 0x18 would show above the picker or over the hint line under
 * it. The rows' backings are 0x12 high: three pixels apart still */
int port_emblem_menu_step(void) { return port_emblem_menu_rows() == 8 ? 0x15 : 0x18; }

int port_emblem_menu_h(void) { return port_emblem_menu_rows() * port_emblem_menu_step(); }

int port_emblem_menu_extra(int k) { return k >= 0 && k < 2 && imp.menu_extra[k] > 0 ? 1 : 0; }

int port_emblem_menu_case(int row) {   /* IMPORT is case 6, SAVE case 7; APPLY and CANCEL keep 4 and 5 */
    int n = port_emblem_menu_rows() - 6;
    if (row < 4)
        return row;
    if (row < 4 + n)
        return 6 + port_emblem_menu_extra(row - 4);
    return row - n;
}

void port_emblem_menu_import(void *editor) {
    (void)editor;
    imp.browse_due = 1;
    Emblem_Log("emblem: import: the menu's IMPORT");
}

unsigned short port_emblem_import_game_pad(unsigned short mask) {
    unsigned short before = imp.held;
    imp.held = mask;                /* kept closed too, so a button held as it opens is no press */
    if (imp.phase != PH_CLOSED) {
        if ((uint32_t)Host_VBlankCount() - imp.last_tick > 30) {   /* the paint step stopped ticking it (the tools off, say) */
            Emblem_Log("emblem: import: the editor no longer ticks it: closed");
            closed();
        } else {
            imp.pressed |= (unsigned short)(mask & ~before);
            return 0;
        }
    }
    if (imp.latched) {
        imp.latched &= mask;
        return (unsigned short)(mask & ~imp.latched);
    }
    return mask;
}

/* ---- drawing ------------------------------------------------------------------------------------------------------ */
static uint32_t bgr8(int r, int g, int b) { return (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r; }
static int c8(int v) { return v << 3 | v >> 2; }

static void outline(int x, int y, int w, int h) {   /* func_80064874's: white, one pixel inside the rectangle */
    if (w <= 0 || h <= 0)
        return;
    emb_tile(x + 1, y + 1, w - 1, 1, 0xF8F8F8, -1);
    emb_tile(x + 1, y + h - 1, w - 1, 1, 0xF8F8F8, -1);
    emb_tile(x + 1, y + 1, 1, h - 1, 0xF8F8F8, -1);
    emb_tile(x + w - 1, y + 1, 1, h - 1, 0xF8F8F8, -1);
}

/* a HUD window (func_8005F5E8, func_8006035C): the subtractive backing, offset (4, 3), and the eight-piece frame from the
 * page at (320, 0), its edges the 8 x 8 piece repeated */
void emb_imp_hud_win(int x, int y, int w, int h) {
    int R = x + w, B = y + h, i;
    emb_tile(x + 4, y + 3, w, h, SUB_BGR, 2);
#define PIECE(px, py, pw, ph, u, v) emb_sprite(px, py, pw, ph, u, v, 320, 368, 224, 0x909090, 0)
    for (i = x + 8; i < R - 8; i += 8) {
        int pw = R - 8 - i < 8 ? R - 8 - i : 8;
        PIECE(i, y, pw, 8, 0xC8, 0xC0);
        PIECE(i, B - 8, pw, 8, 0xC8, 0xD8);
    }
    for (i = y + 8; i < B - 8; i += 8) {
        int ph = B - 8 - i < 8 ? B - 8 - i : 8;
        PIECE(x, i, 8, ph, 0xC0, 0xC8);
        PIECE(R - 8, i, 8, ph, 0xD8, 0xC8);
    }
    PIECE(x, y, 8, 8, 0xC0, 0xC0);
    PIECE(R - 8, y, 8, 8, 0xD8, 0xC0);
    PIECE(x, B - 8, 8, 8, 0xC0, 0xD8);
    PIECE(R - 8, B - 8, 8, 8, 0xD8, 0xD8);
#undef PIECE
}

/* the pad's glyphs on the page at (640, 0), 16 x 16 at v 112: up, right, down, left, circle, cross, triangle, square */
void emb_imp_pad_glyph(int x, int y, int n) { emb_sprite(x, y, 16, 16, 16 * n, 112, 640, 368, 224, 0x808080, 2); }

/* A piece of the menus' frame sheet (MENU_TIM.T entry 1, in VRAM at (512, 0) with its CLUT at (368, 224) while the
 * garage is up: the emblem menu's own boxes and bars come from it) over (x, y, w, h): its border b texels kept, its
 * middle repeated (a sprite does not stretch), as the garage's menus draw a bar wider or narrower than the sheet's. */
static void sheet_nine(int x, int y, int w, int h, int u, int v, int uw, int vh, int b) {
    int mu = uw - 2 * b, mv = vh - 2 * b, cx[64], cw[64], cu[64], ry[64], rh[64], rv[64], nc = 0, nr = 0, i, j, p;
    if (w < 2 * b || h < 2 * b || mu <= 0 || mv <= 0)
        return;
    cx[nc] = x, cw[nc] = b, cu[nc++] = u;
    for (p = x + b; p < x + w - b && nc < 63; p += mu)
        cx[nc] = p, cw[nc] = x + w - b - p < mu ? x + w - b - p : mu, cu[nc++] = u + b;
    cx[nc] = x + w - b, cw[nc] = b, cu[nc++] = u + uw - b;
    ry[nr] = y, rh[nr] = b, rv[nr++] = v;
    for (p = y + b; p < y + h - b && nr < 63; p += mv)
        ry[nr] = p, rh[nr] = y + h - b - p < mv ? y + h - b - p : mv, rv[nr++] = v + b;
    ry[nr] = y + h - b, rh[nr] = b, rv[nr++] = v + vh - b;
    for (j = 0; j < nr; j++)
        for (i = 0; i < nc; i++)
            emb_sprite(cx[i], ry[j], cw[i], rh[j], cu[i], rv[j], 512, 368, 224, 0x808080, 0);
}

/* the orange bar (152 x 25 at (4, 50): a dark rim, a darker line, the orange) */
void emb_imp_bar(int x, int y, int w, int h) { sheet_nine(x, y, w, h, 4, 50, 152, 25, 3); }

/* the orange triangles (15 x 13): up at (201, 26), down at (225, 25) */
void emb_imp_tri(int x, int y, int down) {
    emb_sprite(x, y, EMB_IMP_TRI_W, EMB_IMP_TRI_H, down ? 225 : 201, down ? 25 : 26, 512, 368, 224, 0x808080, 0);
}

void emb_imp_picture(int x0, int y0, const uint8_t *rgba, int w, int h) {
    int x, y;
    for (y = 0; y < h; y++)
        for (x = 0; x < w;) {
            const uint8_t *p = rgba + ((size_t)y * w + x) * 4;
            int run = 1;
            if (p[3] < 128) {
                x++;
                continue;
            }
            while (x + run < w && p[run * 4 + 3] >= 128 && memcmp(p, p + run * 4, 3) == 0)
                run++;
            emb_tile(x0 + x, y0 + y, run, 1, bgr8(p[0], p[1], p[2]), -1);
            x += run;
        }
}

static void draw_source(void) { emb_imp_picture(SRC_X, SRC_Y, imp.frame, 128, 128); }

static void draw_result(void) {   /* lit as the canvas is (colour matrix 4: 16-30 a step brighter) */
    uint32_t lit[16];
    int i, x, y;
    for (i = 0; i < 16; i++) {
        int r = imp.res.pal[i][0], g = imp.res.pal[i][1], b = imp.res.pal[i][2];
        r = r + (r >> 4) > 31 ? 31 : r + (r >> 4);
        g = g + (g >> 4) > 31 ? 31 : g + (g >> 4);
        b = b + (b >> 4) > 31 ? 31 : b + (b >> 4);
        lit[i] = bgr8(c8(r), c8(g), c8(b));
    }
    for (y = 0; y < EMB_W; y++)
        for (x = 0; x < EMB_W;) {
            int v = imp.res.pix[x + y * EMB_W], run = 1;
            if (!v) {
                x++;
                continue;
            }
            while (x + run < EMB_W && imp.res.pix[x + run + y * EMB_W] == v)
                run++;
            emb_tile(RES_X + x, RES_Y + y, run, 1, lit[v], -1);
            x += run;
        }
}

/* a button's name as the hints show it: a controller's, or the keyboard's key for it ([keys]) */
static const char *button(const char *pad_name, const char *key, char *buf, int size) {
    return imp.keyboard ? emb_key_name(key, buf, size) : pad_name;
}

/* the four lines under the source: what the buttons do in the mode the screen is in */
static void draw_hints(void) {
    char l[4][40], a[16], b[16], two[40];
    const char *dirs = imp.keyboard ? "ARROWS" : "D-PAD";
    int k;
    memset(l, 0, sizeof l);
    if (imp.mode == MODE_FRAME) {
        snprintf(l[0], sizeof l[0], "%-9sMOVE", dirs);
        snprintf(two, sizeof two, "%s, %s", button("L1", "l1", a, sizeof a), button("R1", "r1", b, sizeof b));
        snprintf(l[1], sizeof l[1], "%-9sZOOM", two);
        snprintf(two, sizeof two, "%s OR %s", button("X", "cross", a, sizeof a), button("O", "circle", b, sizeof b));
        snprintf(l[2], sizeof l[2], "%-9sDONE", two);
    } else if (imp.mode == MODE_KEY) {
        snprintf(l[0], sizeof l[0], "%-9sAIM", dirs);
        snprintf(l[1], sizeof l[1], "%-9sPICK", button("X", "cross", a, sizeof a));
        snprintf(l[2], sizeof l[2], "%-9sBACK", button("O", "circle", a, sizeof a));
    } else {
        snprintf(l[0], sizeof l[0], "%-13sOPTION", "UP, DOWN");
        snprintf(l[1], sizeof l[1], "%-13sVALUE", "LEFT, RIGHT");
        snprintf(l[2], sizeof l[2], "%-13sUSE", button("X", "cross", a, sizeof a));
        snprintf(l[3], sizeof l[3], "%s APPLY %s CANCEL", button("SQUARE", "square", a, sizeof a),
                 button("O", "circle", b, sizeof b));
    }
    for (k = 0; k < 4; k++)   /* (inside the window's frame) */
        emb_text_font(16, 194 + 9 * k, l[k], 6, TEXT_BGR);
}

void port_emblem_import_top(const EmbDraw *d) {
    char line[48], v[16], k1[16];
    int k;
    (void)d;
    if (imp.phase == PH_CLOSED)
        return;
    emb_tile(160, 26, 150, 188, SUB_BGR, 2);   /* the panels dimmed, as under the game's menu */
    emb_tile(31, 42, 80, 108, SUB_BGR, 2);
    if (imp.phase != PH_SHOWN) {
        outline(imp.cur[0], imp.cur[1], imp.cur[2], imp.cur[3]);
        return;
    }
    if (imp.screen == SCR_BROWSE) {
        emb_browse_draw(imp.keyboard);
        return;
    }
    /* the source, framed */
    emb_imp_hud_win(8, 40, 144, 144);
    draw_source();
    if (imp.mode == MODE_FRAME)
        outline(SRC_X - 2, SRC_Y - 2, 131, 131);
    if (imp.mode == MODE_KEY)
        emb_sprite(SRC_X + imp.px, SRC_Y + imp.py, 8, 8, 200, 136, 576, 368, 229, 0x808080, 2);
    /* the result, and what it is in a window of its own */
    emb_imp_hud_win(160, 40, 80, 80);
    draw_result();
    emb_imp_hud_win(242, 40, 74, 80);
    snprintf(line, sizeof line, "%d COLOR%s", imp.res.colors, imp.res.colors == 1 ? "" : "S");
    emb_text_font(250, 49, line, 6, TEXT_BGR);
    if (imp.res.has_clear)
        emb_text_font(250, 59, "+ CLEAR", 6, TEXT_BGR);
    if (imp.keyboard) {
        snprintf(line, sizeof line, "%s APPLY", emb_key_name("square", k1, sizeof k1));
        emb_text_font(250, 86, line, 6, TEXT_BGR);
        snprintf(line, sizeof line, "%s CANCEL", emb_key_name("circle", k1, sizeof k1));
        emb_text_font(250, 100, line, 6, TEXT_BGR);
    } else {
        emb_imp_pad_glyph(249, 79, 7);
        emb_text_font(267, 83, "APPLY", 6, TEXT_BGR);
        emb_imp_pad_glyph(249, 95, 4);
        emb_text_font(267, 99, "CANCEL", 6, TEXT_BGR);
    }
    /* the rows: the selected one lit by the garage menus' orange bar */
    emb_imp_hud_win(160, 124, 152, 112);
    for (k = 0; k < VISIBLE_ROWS && imp.top + k < ROWS; k++) {
        int i = imp.top + k, y = 133 + 12 * k;
        uint32_t c = row_off(i) ? DIM_BGR : TEXT_BGR;
        if (i == imp.sel)
            emb_imp_bar(166, y - 3, 140, 14);
        emb_text_font(170, y, row_label[i], 8, c);
        row_value(i, v, sizeof v);
        emb_text_font(302 - (int)strlen(v) * 8, y, v, 8, c);
    }
    if (imp.top > 0)
        emb_imp_tri(287, 118, 0);
    if (imp.top + VISIBLE_ROWS < ROWS)
        emb_imp_tri(287, 226, 1);
    /* what the buttons do now, framed */
    emb_imp_hud_win(8, 186, 144, 50);
    draw_hints();
}
