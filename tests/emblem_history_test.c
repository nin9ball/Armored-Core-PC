/* The emblem tools' history (host/emblem/emblem_history.c): the container, and the editor's side against a picture and
 * palette in this test's memory (the core's helpers stubbed). Prints "N passed, M failed". */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "host/emblem/emblem_history.h"
#include "host/emblem/emblem_int.h"

static int passed, failed;
#define CHECK(c) do { if (c) passed++; else { failed++; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

/* the core's side, stubbed */
static int undo_on = 1, sounds[8];
int emb_setting(int which) { return which == EMB_UNDO ? undo_on : 1; }
void emb_sound(int key) { sounds[key & 7]++; }
void emb_hint_part(int part, const char *keys, const char *action, int lit) { (void)part, (void)keys, (void)action, (void)lit; }
void Emblem_Log(const char *fmt, ...) { (void)fmt; }

static EmbSnap mk(int v) {
    EmbSnap s;
    memset(&s, v, sizeof s);
    return s;
}

static void container(void) {
    EmbHistory h = {NULL, 0, 0, 0, 0};
    EmbSnap b = mk(0), a = mk(1), c = mk(2), d = mk(3);
    const EmbSnap *s;
    int i;
    emh_reset(&h, &b);
    CHECK(emh_same(emh_top(&h), &b));
    CHECK(emh_undo(&h) == NULL);
    CHECK(emh_redo(&h) == NULL);
    emh_push(&h, &a);
    emh_push(&h, &c);
    CHECK(h.n == 3 && h.cur == 2);
    s = emh_undo(&h);
    CHECK(emh_same(s, &a));
    s = emh_undo(&h);
    CHECK(emh_same(s, &b));
    CHECK(emh_undo(&h) == NULL && h.cur == 0);
    CHECK(emh_same(emh_redo(&h), &a));
    CHECK(emh_same(emh_redo(&h), &c));
    CHECK(emh_redo(&h) == NULL);
    /* a new step after an undo: what redo had is gone */
    emh_undo(&h);
    emh_push(&h, &d);
    CHECK(h.n == 3 && emh_same(emh_top(&h), &d));
    CHECK(emh_redo(&h) == NULL);
    CHECK(emh_same(emh_undo(&h), &a));
    CHECK(emh_same(emh_undo(&h), &b));
    /* a limit: the oldest go */
    h.max = 3;
    emh_reset(&h, &b);
    for (i = 1; i <= 5; i++) {
        EmbSnap x = mk(10 + i);
        emh_push(&h, &x);
    }
    CHECK(h.n == 3 && h.cur == 2);
    {
        EmbSnap x13 = mk(13), x15 = mk(15);
        CHECK(emh_same(emh_top(&h), &x15));
        emh_undo(&h);
        CHECK(emh_same(emh_undo(&h), &x13));
        CHECK(emh_undo(&h) == NULL);
    }
    CHECK(!emh_same(&a, &b) && emh_same(&a, &a) && !emh_same(NULL, &a));
    emh_free(&h);
    CHECK(h.n == 0 && emh_top(&h) == NULL);
}

/* the editor's side: an EmbTick over this test's picture and palette */
static uint8_t image[EMB_IMAGE_BYTES], palette[64], tool, colour;
static EmbTick tick(unsigned pad, int undo, int redo) {
    EmbTick t;
    memset(&t, 0, sizeof t);
    t.image = image;
    t.palette = palette;
    t.tool = &tool;
    t.colour = &colour;
    t.pad = pad;
    t.ev[PADX_EV_FLICK_LEFT] = undo;
    t.ev[PADX_EV_REDO] = redo;
    return t;
}

static void editor(void) {
    EmbTick t;
    memset(image, 0, sizeof image);
    memset(palette, 0x60, sizeof palette);
    tool = 0;
    t = tick(0, 0, 0);
    port_emblem_history_open(&t);
    /* a pen stroke: one step when Cross is let go */
    image[0] = 0x11;
    t = tick(0x40, 0, 0);
    port_emblem_history_pre(&t);
    port_emblem_history_post(&t);
    image[1] = 0x11;
    port_emblem_history_post(&t);
    t = tick(0, 0, 0);
    port_emblem_history_post(&t);
    /* a colour edit: a second step */
    palette[4] = 0xF8;
    port_emblem_history_post(&t);
    /* undo twice: the stroke's picture, then the empty one */
    t = tick(0, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(palette[4] == 0x60 && image[0] == 0x11 && image[1] == 0x11);
    port_emblem_history_pre(&t);
    CHECK(image[0] == 0 && image[1] == 0);
    sounds[0] = 0;
    port_emblem_history_pre(&t);   /* nothing left: the back sound */
    CHECK(sounds[0] == 1 && image[0] == 0);
    /* redo both */
    t = tick(0, 0, 2);
    port_emblem_history_pre(&t);
    CHECK(image[0] == 0x11 && palette[4] == 0xF8);
    /* an unfinished change (pen still down) is what an undo takes first */
    image[5] = 0x22;
    t = tick(0x40, 0, 0);
    port_emblem_history_post(&t);
    t = tick(0x40, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(image[5] == 0 && image[0] == 0x11 && palette[4] == 0xF8);
    /* the scroll tool moving: no step until the direction is let go */
    tool = 6;
    image[7] = 0x33;
    t = tick(0x2000, 0, 0);
    port_emblem_history_post(&t);
    t = tick(0, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(image[7] == 0);           /* never a step: the undo took it back */
    image[7] = 0x33;
    t = tick(0, 0, 0);
    port_emblem_history_post(&t);
    t = tick(0, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(image[7] == 0 && image[0] == 0x11);
    /* switched off: no undo; on again: the history starts from what is shown */
    undo_on = 0;
    t = tick(0, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(image[0] == 0x11);
    undo_on = 1;
    t = tick(0, 1, 0);
    port_emblem_history_pre(&t);
    CHECK(image[0] == 0x11);        /* the first step is now: nothing before it */
}

int main(void) {
    container();
    editor();
    printf("emblem_history_test: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
