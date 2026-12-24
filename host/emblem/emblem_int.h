/* The emblem tools' parts (docs/EMBLEM_TOOLS.md): what host/emblem/emblem_tools.c, the core, shares with each tool's own
 * file (emblem_history.c, emblem_mirror.c, emblem_pick.c, emblem_pan.c, emblem_grid.c, emblem_hint.c).
 *
 * The core calls each tool through the functions at the end; each reads its own setting. */
#ifndef HOST_EMBLEM_INT_H
#define HOST_EMBLEM_INT_H

#include <stdint.h>

#include "host/emblem/emblem_host.h"

/* the editor as the core read it this tick (FDAT_201's Obj80068A20 and its two sub-tasks) */
typedef struct EmbTick {
    uint8_t *ed;              /* the editor task */
    uint8_t *image;           /* its picture: 64 x 64, 4 bits a pixel, even x in the low nibble; 0x800 bytes */
    uint8_t *palette;         /* D_8017E5D8: 16 x {r, g, b, 0x60}, 8 bits a channel (the top 5 used); 0 is clear */
    uint8_t *colour;          /* the selected palette entry (0x86) */
    uint8_t *tool;            /* 0x8C: 0 pen, 1 line, 2 box, 3 box/fill, 4 circle, 5 paint, 6 scroll */
    int16_t *view;            /* the picture's pixel at the canvas's top left: view[0] x, view[1] y (0x9C's 0x7C) */
    int cell;                 /* screen pixels a picture pixel: 2, 4 or 8 (0x84) */
    int cx, cy;               /* the cursor's screen position (0x98's 0x7E, 0x80) */
    int on;                   /* the cursor is on the canvas */
    int px, py;               /* the picture's pixel under it (when on) */
    unsigned pad;             /* the game's pad this tick (D_801A2568: held and not latched) */
    int ev[PADX_EV_COUNT];    /* this tick's port-only events (emblem_host.h) */
    int sx, sy;               /* the right stick, -128..127 */
    int keyboard;             /* no controller in slot 1: the keyboard's keys are named */
} EmbTick;

/* what a tool draws over a frame: called inside the list's walk, just after the canvas */
typedef struct EmbDraw {
    const EmbTick *t;         /* the editor as this frame drew it (no events) */
    int focus;                /* the canvas had the pad this frame */
} EmbDraw;

/* settings ([Garage] in settings.ini, host/config.h); each tool reads its own */
enum { EMB_TOOLS, EMB_UNDO, EMB_MIRROR, EMB_PICK, EMB_PAN, EMB_GRID, EMB_HINT, EMB_SAMPLES, EMB_IMPORT, EMB_LIBRARY,
       EMB_SETTINGS };
int emb_setting(int which);   /* EMB_TOOLS's value; another's only while EMB_TOOLS is on (else 0) */

/* the game's own interface sounds (SsUtKeyOn with the editor's sound bank): 0 back, 1 move, 2 confirm, 6 open */
void emb_sound(int key);

/* a picture's pixel; and the editor's picture and palette written back (the game draws them from these each tick) */
int emb_pixel(const uint8_t *image, int x, int y);
void emb_set_pixel(uint8_t *image, int x, int y, int c);

/* the hint line's parts, each tool's own, in slot order; NULL clears one (what the pad and the keyboard press) */
enum { EMB_HINT_UNDO, EMB_HINT_MIRROR, EMB_HINT_PICK, EMB_HINT_PARTS };
void emb_hint_part(int part, const char *keys, const char *action, int lit);
typedef struct { const char *keys, *action; int lit; } EmbHintPart;
const EmbHintPart *emb_hint_parts(void);
/* a [keys] setting's key, as shown (upper case) */
const char *emb_key_name(const char *key, char *buf, int size);
/* a line the hint shows instead of the parts while it is set again at each frame (the sample picker's page), with a
 * second button and action after it (emb_hint_banner_more, after emb_hint_banner); a notice: the same for that many
 * canvases (Saved emblems' SAVE) */
void emb_hint_banner(const char *keys, const char *action);
void emb_hint_banner_more(const char *keys, const char *action);
void emb_hint_notice(const char *keys, const char *action, int canvases);
int emb_hint_banner_get(const char **keys, const char **action);
int emb_hint_banner_more_get(const char **keys, const char **action);
/* the editor's palette (D_8017E5D8: 16 x {r, g, b, 0x60}, the top 5 bits used), NULL before the editor opened */
uint8_t *emb_palette(void);

/* Saved emblems (emblem_library.c, [Garage] emblem_library): the player's own emblems as PNG files in a folder (emblems/
 * in the data folder, or AC_EMBLEM_LIBRARY), newest first */
typedef struct EmbLibItem { char file[128]; uint8_t image[0x800]; uint8_t pal[16][3]; } EmbLibItem;
int emb_library_scan(void);                 /* the folder read again: how many */
int emb_library_count(void);                /* as last read (read once first) */
const EmbLibItem *emb_library_item(int i);
unsigned emb_library_gen(void);             /* changes whenever the list does */
int emb_library_delete(int i);              /* the file to EMBLEM_TRASH_NAME: 0 once it is gone */
/* a tool that has the whole screen (the image import): the other tools and the hint line stand aside */
void emb_set_modal(int on);
int emb_modal(void);

/* drawing, in the 320 x 240 frame's own coordinates; blend -1 opaque, else the GPU's 0 (half and half), 1 (add),
 * 2 (subtract) or 3 (add a quarter); colours 0xBBGGRR as the GPU takes them (0x80 a channel is the texture's own) */
void emb_tile(int x, int y, int w, int h, uint32_t bgr, int blend);
void emb_text(int x, int y, const char *s, uint32_t bgr);   /* the game's 8 x 16 font (MENU_TIM's sheet at 448, 0) */
#define EMB_GLYPH_W 8
#define EMB_GLYPH_H 16
/* a 4-bit textured sprite from the texture page at (tpx, 0) with its CLUT at (clx, cly): abr 0 opaque, else the page's
 * blend for the texels whose STP bit is set (1 add, 2 subtract), as the game's sprites; bgr 0x808080 the texture's own */
void emb_sprite(int x, int y, int w, int h, int u, int v, int tpx, int clx, int cly, uint32_t bgr, int abr);
/* the sheet's three fonts: 16 (8 x 16), 8 (8 x 8, from v 0x30) and 6 (6 x 8, from v 0x48); upper case for the small */
void emb_text_font(int x, int y, const char *s, int font, uint32_t bgr);
void emb_texture_window_off(void);   /* GP0 E2 0: a list's texture window ends before the tools draw */

/* the canvas on screen (frame-local): the picture's pixel (x, y) is drawn at EMB_CANVAS_X + (x - view x) * cell */
#define EMB_CANVAS_X 0xAC
#define EMB_CANVAS_Y 0x24
#define EMB_CANVAS_SIZE 0x80
#define EMB_FULLVIEW_X 0x28   /* the FULL VIEW picture, one screen pixel a picture pixel */
#define EMB_FULLVIEW_Y 0x30

/* what the core calls, each defined in its tool's file */
void port_emblem_history_open(const EmbTick *t);   /* the editor opened on an emblem */
void port_emblem_history_pre(EmbTick *t);          /* each paint tick, before the game's step */
void port_emblem_history_post(EmbTick *t);         /* ... and after it */
void port_emblem_mirror_pre(EmbTick *t);
void port_emblem_mirror_draw(const EmbDraw *d);
void port_emblem_pick_pre(EmbTick *t);
void port_emblem_pan_pre(EmbTick *t);
void port_emblem_grid_draw(const EmbDraw *d);
void port_emblem_hint_draw(const EmbDraw *d);
void port_emblem_mirror_reset(void);               /* a soft reset: each tool lets go of what it holds */
void port_emblem_samples_reset(void);
void port_emblem_import_reset(void);
int port_emblem_import_pre(EmbTick *t);            /* nonzero: the import has the editor this tick (no other tool acts) */
void port_emblem_import_top(const EmbDraw *d);     /* drawn at the end of the list, over everything */
unsigned short port_emblem_import_game_pad(unsigned short mask);   /* each blank: what of pad 1 the game gets */

#endif /* HOST_EMBLEM_INT_H */
