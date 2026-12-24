/* The emblem tools' hint line (docs/EMBLEM_TOOLS.md, [Garage] emblem_hint): the added buttons, named in the frame's
 * bottom strip (y 216-240, only wallpaper in the game's screen), in the game's 8 x 16 font over a band darkened as its
 * windows darken what is under them. Each tool names its own part (emb_hint_part): the controller's buttons, or the
 * keyboard's keys when no controller is in slot 1. The buttons are in the title's orange, the actions in grey; a part
 * that is on is white, and the mirror's is followed by its axes as a small icon (a square with the axis, or both, as the
 * canvas shows them). All of it dimmer while a menu, a prompt or the colour editor has the pad. While the sample picker
 * is open the line names its page instead (emblem_samples.c); the image import hides it (it shows its own). */
#include <string.h>

#include "host/emblem/emblem_int.h"

#define HINT_Y 220
#define KEY_BGR 0x184C80u      /* orange: the font's own colour is 0x80 a channel */
#define TEXT_BGR 0x686868u
#define LIT_BGR 0x808080u
#define ICON_BGR 0x3098F8u     /* the same orange, as a plain colour */
#define BAND_BGR 0xB0B0B0u     /* subtracted */

static uint32_t dim(uint32_t c, int focus) { return focus ? c : (c >> 1) & 0x7F7F7F; }

/* the mirror's axes in an 8 x 16 cell: a 9 x 9 square with its middle line(s) */
static void axes_icon(int x, int y, int axes, uint32_t bgr) {
    emb_tile(x, y + 3, 9, 1, bgr, -1);
    emb_tile(x, y + 11, 9, 1, bgr, -1);
    emb_tile(x, y + 4, 1, 7, bgr, -1);
    emb_tile(x + 8, y + 4, 1, 7, bgr, -1);
    if (axes & 1)
        emb_tile(x + 4, y + 4, 1, 7, bgr, -1);
    if (axes & 2)
        emb_tile(x + 1, y + 7, 7, 1, bgr, -1);
}

void port_emblem_hint_draw(const EmbDraw *d) {
    const EmbHintPart *p = emb_hint_parts();
    const char *bk, *ba, *mk, *ma;
    int i, len = 0, parts = 0, gap, x, w, more;
    if (!emb_setting(EMB_HINT) || emb_modal())   /* the image import shows its own */
        return;
    if (emb_hint_banner_get(&bk, &ba)) {         /* the sample picker's page, lit: the picker has the pad */
        more = emb_hint_banner_more_get(&mk, &ma);   /* and a second button: Saved emblems' delete */
        len = (int)(strlen(bk) + 1 + strlen(ba)) + (more ? (int)(2 + strlen(mk) + 1 + strlen(ma)) : 0);
        w = len * EMB_GLYPH_W;
        x = w < 320 ? (320 - w) / 2 : 0;
        emb_tile(x - 4, HINT_Y - 2, w + 8, EMB_GLYPH_H + 4, BAND_BGR, 2);
        emb_text(x, HINT_Y, bk, KEY_BGR);
        x += (int)(strlen(bk) + 1) * EMB_GLYPH_W;
        emb_text(x, HINT_Y, ba, LIT_BGR);
        if (more) {
            x += (int)(strlen(ba) + 2) * EMB_GLYPH_W;
            emb_text(x, HINT_Y, mk, KEY_BGR);
            emb_text(x + (int)(strlen(mk) + 1) * EMB_GLYPH_W, HINT_Y, ma, LIT_BGR);
        }
        return;
    }
    for (i = 0; i < EMB_HINT_PARTS; i++)
        if (p[i].keys) {
            len += (int)(strlen(p[i].keys) + 1 + strlen(p[i].action)) + (i == EMB_HINT_MIRROR && p[i].lit ? 2 : 0);
            parts++;
        }
    if (!parts)
        return;
    gap = len + 2 * (parts - 1) <= 36 ? 2 : 1;   /* two spaces between the parts while they fit, else one */
    len += gap * (parts - 1);
    w = len * EMB_GLYPH_W;
    x = w < 320 ? (320 - w) / 2 : 0;
    emb_tile(x - 4, HINT_Y - 2, w + 8, EMB_GLYPH_H + 4, BAND_BGR, 2);
    for (i = 0; i < EMB_HINT_PARTS; i++) {
        if (!p[i].keys)
            continue;
        emb_text(x, HINT_Y, p[i].keys, dim(KEY_BGR, d->focus));
        x += (int)(strlen(p[i].keys) + 1) * EMB_GLYPH_W;
        emb_text(x, HINT_Y, p[i].action, dim(p[i].lit ? LIT_BGR : TEXT_BGR, d->focus));
        x += (int)strlen(p[i].action) * EMB_GLYPH_W;
        if (i == EMB_HINT_MIRROR && p[i].lit) {
            axes_icon(x + EMB_GLYPH_W, HINT_Y, p[i].lit, dim(ICON_BGR, d->focus));
            x += 2 * EMB_GLYPH_W;
        }
        x += gap * EMB_GLYPH_W;
    }
}
