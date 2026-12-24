/* The emblem tools' undo and redo (docs/EMBLEM_TOOLS.md, host/emblem/emblem_history.h).
 *
 * The game keeps one undo picture, in VRAM (func_8006F55C copies the picture's VRAM copy to (922, 64) before a shape, a
 * fill, CLEAR or a change to the pen; the menu's UNDO, func_8006F590, copies it back). This keeps every step instead,
 * in the port's memory: a snapshot of the picture (0x800 bytes) and the sixteen palette colours a step.
 *
 * A step is whatever changed the emblem between two moments when the canvas has the pad and nothing is half done: after
 * the paint step (port_emblem_history_post), a picture or palette that differs from the current step becomes the next
 * one, unless the pen is still down (tool 0 with Cross held: the whole stroke is one step) or the scroll tool is still
 * moving (tool 6 with a direction held). So a shape, a fill, a scroll, CLEAR, a sample, the colour editor's changes (seen
 * when it gives the pad back), the game's own UNDO and the tools' own changes each make one step, without a hook in
 * each of them.
 *
 * Undo (a right-stick flick left, Ctrl+Z) and redo (right, Ctrl+Y) act before the game's step, writing the step's
 * picture and palette back into the editor's own buffers: func_8006BA08, which ends the step, uploads both to VRAM and
 * draws the canvas, the palette and FULL VIEW from them, as after any change of the game's. An unfinished change (the pen
 * still down) is undone first. The history starts over when the editor opens on an emblem. */
#include <stdlib.h>
#include <string.h>

#include "host/emblem/emblem_history.h"
#include "host/emblem/emblem_int.h"

/* ---- the container ------------------------------------------------------------------------------------------- */
void emh_free(EmbHistory *h) {
    int i;
    for (i = 0; i < h->n; i++)
        free(h->s[i]);
    free(h->s);
    h->s = NULL;
    h->n = h->cur = h->cap = 0;
}

static int append(EmbHistory *h, const EmbSnap *s) {
    EmbSnap *c;
    if (h->n == h->cap) {
        int cap = h->cap ? h->cap * 2 : 64;
        EmbSnap **ns = realloc(h->s, sizeof *ns * (size_t)cap);
        if (!ns)
            return 0;
        h->s = ns;
        h->cap = cap;
    }
    c = malloc(sizeof *c);
    if (!c)
        return 0;
    *c = *s;
    h->s[h->n++] = c;
    return 1;
}

void emh_reset(EmbHistory *h, const EmbSnap *base) {
    int i;
    for (i = 0; i < h->n; i++)
        free(h->s[i]);
    h->n = h->cur = 0;
    append(h, base);
}

void emh_push(EmbHistory *h, const EmbSnap *s) {
    while (h->n > h->cur + 1)              /* what redo had is gone */
        free(h->s[--h->n]);
    if (!append(h, s))
        return;
    h->cur = h->n - 1;
    if (h->max > 0 && h->n > h->max) {     /* the oldest step goes */
        free(h->s[0]);
        memmove(h->s, h->s + 1, sizeof h->s[0] * (size_t)(h->n - 1));
        h->n--;
        h->cur--;
    }
}

const EmbSnap *emh_undo(EmbHistory *h) {
    if (h->n == 0 || h->cur == 0)
        return NULL;
    return h->s[--h->cur];
}

const EmbSnap *emh_redo(EmbHistory *h) {
    if (h->cur + 1 >= h->n)
        return NULL;
    return h->s[++h->cur];
}

const EmbSnap *emh_top(const EmbHistory *h) { return h->n ? h->s[h->cur] : NULL; }

int emh_same(const EmbSnap *a, const EmbSnap *b) { return a && b && memcmp(a, b, sizeof *a) == 0; }

/* ---- the editor ---------------------------------------------------------------------------------------------- */
static EmbHistory hist = {NULL, 0, 0, 0, 50000};   /* 50000 steps: about 100 MB */
static int last_on;                                 /* the history was on at the last tick (off since: start over) */

static void snap(const EmbTick *t, EmbSnap *s) {
    int i;
    memcpy(s->image, t->image, EMB_IMAGE_BYTES);
    for (i = 0; i < 16; i++)
        memcpy(s->rgb[i], t->palette + i * 4, 3);
}

static void put(EmbTick *t, const EmbSnap *s) {
    int i;
    memcpy(t->image, s->image, EMB_IMAGE_BYTES);
    for (i = 0; i < 16; i++)
        memcpy(t->palette + i * 4, s->rgb[i], 3);
}

void port_emblem_history_open(const EmbTick *t) {
    EmbSnap s;
    snap(t, &s);
    emh_reset(&hist, &s);
    last_on = emb_setting(EMB_UNDO);
}

void port_emblem_history_pre(EmbTick *t) {
    int undo = t->ev[PADX_EV_FLICK_LEFT] + t->ev[PADX_EV_UNDO], redo = t->ev[PADX_EV_FLICK_RIGHT] + t->ev[PADX_EV_REDO];
    int moved = 0;
    EmbSnap cur;
    const EmbSnap *s;
    if (!emb_setting(EMB_UNDO)) {
        last_on = 0;
        emb_hint_part(EMB_HINT_UNDO, NULL, NULL, 0);
        return;
    }
    emb_hint_part(EMB_HINT_UNDO, t->keyboard ? "CTRL+Z/Y" : "R-STICK", "UNDO/REDO", 0);
    if (!last_on) {                        /* switched on: the emblem as it is now is the first step */
        port_emblem_history_open(t);
        last_on = 1;
    }
    if (!undo && !redo)
        return;
    snap(t, &cur);
    while (undo-- > 0) {
        if (!emh_same(&cur, emh_top(&hist)))
            s = emh_top(&hist);            /* an unfinished change (the pen still down) goes first */
        else if (!(s = emh_undo(&hist)))
            break;
        put(t, s);
        cur = *s;
        moved++;
    }
    while (redo-- > 0) {
        if (!emh_same(&cur, emh_top(&hist)) || !(s = emh_redo(&hist)))
            break;
        put(t, s);
        cur = *s;
        moved++;
    }
    emb_sound(moved ? 1 : 0);              /* the game's cursor tick; its back sound when there was nothing to do */
    Emblem_Log("emblem: %s, at step %d of %d", moved ? "undo/redo" : "nothing to undo or redo", hist.cur + 1, hist.n);
}

void port_emblem_history_post(EmbTick *t) {
    EmbSnap cur;
    if (!emb_setting(EMB_UNDO) || !last_on || !emh_top(&hist))
        return;
    if ((*t->tool == 0 && (t->pad & 0x40)) || (*t->tool == 6 && (t->pad & 0xF000)))
        return;                            /* the pen still down, the scroll still moving: one step when it ends */
    snap(t, &cur);
    if (!emh_same(&cur, emh_top(&hist)))
        emh_push(&hist, &cur);
}
