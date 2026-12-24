/* The emblem tools' pan (docs/EMBLEM_TOOLS.md): at 4x and 8x the canvas shows part of the picture, from the view task's
 * offset (0x9C's 0x7C, 0x7E: even, up to 0x20 at 4x, 0x30 at 8x), which the game itself moves by 2 a tick while Cross is
 * held on an edge strip (func_8006D6E8). The right stick held up or down moves it the same way, 2 picture pixels a tick;
 * left and right stay the game's edge strips (the stick's sideways flicks are undo and redo). The cursor stays where it
 * is on the screen, over another pixel, as with the game's own scrolling. */
#include <stdlib.h>

#include "host/emblem/emblem_int.h"

void port_emblem_pan_pre(EmbTick *t) {
    int max, v;
    if (!emb_setting(EMB_PAN) || (t->cell != 4 && t->cell != 8))
        return;
    if (abs(t->sy) < 64 || abs(t->sy) <= abs(t->sx))
        return;
    max = t->cell == 4 ? 0x20 : 0x30;
    v = t->view[1] + (t->sy < 0 ? -2 : 2);
    t->view[1] = (int16_t)(v < 0 ? 0 : v > max ? max : v);
}
