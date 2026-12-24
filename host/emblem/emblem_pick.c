/* The emblem tools' colour pick (docs/EMBLEM_TOOLS.md): an L3 tap (the keyboard's [keys] l3, I) with the cursor on the
 * canvas makes the palette entry of the pixel under it the paint colour (the editor's 0x86, which the game's L2 and R2
 * step). A clear pixel (entry 0) leaves the colour as it is, with the game's back sound: L3 picks colours. (The game's
 * own Triangle, func_8006D6E8, picks entry 0 too, which paints clear.) */
#include "host/emblem/emblem_int.h"

void port_emblem_pick_pre(EmbTick *t) {
    char k[16];
    int c;
    if (!emb_setting(EMB_PICK)) {
        emb_hint_part(EMB_HINT_PICK, NULL, NULL, 0);
        return;
    }
    emb_hint_part(EMB_HINT_PICK, t->keyboard ? emb_key_name("l3", k, sizeof k) : "L3", "PICK", 0);
    if (t->ev[PADX_EV_L3] <= 0)
        return;
    c = t->on ? emb_pixel(t->image, t->px, t->py) : 0;
    if (c == 0) {   /* off the canvas, or clear */
        emb_sound(0);
        Emblem_Log("emblem: pick: %s, the colour stays %d", t->on ? "a clear pixel" : "off the canvas", *t->colour);
        return;
    }
    *t->colour = (uint8_t)c;
    emb_sound(2);
    Emblem_Log("emblem: pick: colour %d from (%d, %d)", c, t->px, t->py);
}
