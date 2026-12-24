/* The emblem tools' grid (docs/EMBLEM_TOOLS.md, [Garage] emblem_grid, off by default): at 4x and 8x a line along each
 * cell's left and top edge, half grey over the picture (lighter on dark pixels, darker on light ones); where the
 * picture's pixel is a multiple of 8 the line is half steel blue instead, so every 8 pixels stand out (and apart from the
 * mirror's orange axis). Drawn just above the canvas, under the cursor, the previews and every window, from host memory. */
#include "host/emblem/emblem_int.h"

#define GRID_BGR 0x808080u
#define GRID8_BGR 0xF08040u    /* steel blue: r 0x40, g 0x80, b 0xF0 */

void port_emblem_grid_draw(const EmbDraw *d) {
    const EmbTick *t = d->t;
    int c = t->cell, n, i;
    if (!emb_setting(EMB_GRID) || (c != 4 && c != 8))
        return;
    n = EMB_CANVAS_SIZE / c;
    for (i = 1; i < n; i++) {
        uint32_t col_x = (t->view[0] + i) % 8 == 0 ? GRID8_BGR : GRID_BGR;
        uint32_t row_y = (t->view[1] + i) % 8 == 0 ? GRID8_BGR : GRID_BGR;
        emb_tile(EMB_CANVAS_X + i * c, EMB_CANVAS_Y, 1, EMB_CANVAS_SIZE, col_x, 0);
        emb_tile(EMB_CANVAS_X, EMB_CANVAS_Y + i * c, EMB_CANVAS_SIZE, 1, row_y, 0);
    }
}
