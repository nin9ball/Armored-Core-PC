/* The image import's two screens (host/emblem/emblem_import.c, host/emblem/emblem_browse.c; docs/EMBLEM_TOOLS.md): what the
 * picture browser shares with the import screen it opens. Both are one tool, in one modal window drawn at the end of
 * the canvas's list. */
#ifndef HOST_EMBLEM_IMPORT_H
#define HOST_EMBLEM_IMPORT_H

#include <stdint.h>

#include "host/emblem/emblem_host.h"

/* drawing in the paint screen's style (emblem_import.c) */
void emb_imp_hud_win(int x, int y, int w, int h);   /* a HUD window: the subtractive backing and the frame pieces */
void emb_imp_pad_glyph(int x, int y, int n);        /* 4 circle, 5 cross, 6 triangle, 7 square */
void emb_imp_picture(int x, int y, const uint8_t *rgba, int w, int h);   /* straight RGBA, a tile a run of pixels */
/* the garage menus' own pieces (MENU_TIM's frame sheet, in VRAM at (512, 0) in the garage; docs/UI_STYLE.md §7):
 * the orange bar that lights the selected item, over (x, y, w, h); the orange triangles a list that goes on shows */
void emb_imp_bar(int x, int y, int w, int h);
void emb_imp_tri(int x, int y, int down);
#define EMB_IMP_TRI_W 15
#define EMB_IMP_TRI_H 13
#define EMB_IMP_TEXT 0x808080u
#define EMB_IMP_DIM 0x404040u
#define EMB_IMP_SUB 0xD8D8D8u

/* the picture browser (emblem_browse.c) */
enum { BROWSE_STAY, BROWSE_CHOSEN, BROWSE_CLOSE };
void emb_browse_open(void);
/* a tick: the buttons held, pressed since the last tick, and the directions with their repeats; BROWSE_CHOSEN with the
 * chosen picture in *chosen (read whole, at most 2048 a side) */
int emb_browse_tick(unsigned short held, unsigned short pressed, unsigned short act, EmblemImage *chosen);
void emb_browse_draw(int keyboard);
void emb_browse_close(void);

#endif /* HOST_EMBLEM_IMPORT_H */
