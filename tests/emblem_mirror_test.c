/* The emblem tools' mirror (host/emblem/emblem_mirror.c): the mirror images of a pixel in each mode, a plot's mirrored
 * pixels on a picture, and the fill's guard (no mirrored plots inside a fill; one run again from each mirrored seed,
 * none from inside those runs). The core's helpers are stubbed. Prints "N passed, M failed". */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "host/emblem/emblem_int.h"
#include "host/emblem/emblem_mirror.h"

static int passed, failed;
#define CHECK(c) do { if (c) passed++; else { failed++; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

int emm_points(int m, int x, int y, int *mx, int *my);
void emm_plot(uint8_t *image, int colour, int x, int y);

/* the core's side, stubbed */
int emb_setting(int which) { (void)which; return 1; }
void emb_sound(int key) { (void)key; }
void emb_hint_part(int part, const char *keys, const char *action, int lit) { (void)part, (void)keys, (void)action, (void)lit; }
const char *emb_key_name(const char *key, char *buf, int size) { (void)key; snprintf(buf, size, "M"); return buf; }
void emb_tile(int x, int y, int w, int h, uint32_t bgr, int blend) { (void)x, (void)y, (void)w, (void)h, (void)bgr, (void)blend; }
void Emblem_Log(const char *fmt, ...) { (void)fmt; }
int Emblem_MemValid(uint32_t addr, uint32_t size) { (void)addr, (void)size; return 0; }
int emb_pixel(const uint8_t *image, int x, int y) {
    if ((unsigned)x >= 64 || (unsigned)y >= 64)
        return 0;
    return x & 1 ? image[x / 2 + y * 32] >> 4 : image[x / 2 + y * 32] & 0xF;
}
void emb_set_pixel(uint8_t *image, int x, int y, int c) {
    uint8_t *p;
    if ((unsigned)x >= 64 || (unsigned)y >= 64)
        return;
    p = image + x / 2 + y * 32;
    *p = (uint8_t)(x & 1 ? (*p & 0x0F) | (c & 0xF) << 4 : (*p & 0xF0) | (c & 0xF));
}

static void step_mode(void) {   /* an R3 tap */
    EmbTick t;
    memset(&t, 0, sizeof t);
    t.ev[PADX_EV_R3] = 1;
    port_emblem_mirror_pre(&t);
}

static int count(const uint8_t *img) {
    int x, y, n = 0;
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++)
            n += emb_pixel(img, x, y) != 0;
    return n;
}

int main(void) {
    int mx[3], my[3], n;
    uint8_t img[0x800];
    short sx[3], sy[3];
    /* the points */
    CHECK(emm_points(0, 5, 9, mx, my) == 0);
    n = emm_points(1, 5, 9, mx, my);
    CHECK(n == 1 && mx[0] == 58 && my[0] == 9);
    n = emm_points(2, 5, 9, mx, my);
    CHECK(n == 1 && mx[0] == 5 && my[0] == 54);
    n = emm_points(3, 5, 9, mx, my);
    CHECK(n == 3 && mx[0] == 58 && my[0] == 9 && mx[1] == 5 && my[1] == 54 && mx[2] == 58 && my[2] == 54);
    n = emm_points(1, 31, 0, mx, my);   /* the two pixels astride the axis mirror each other */
    CHECK(n == 1 && mx[0] == 32);
    n = emm_points(3, 0, 63, mx, my);
    CHECK(n == 3 && mx[0] == 63 && my[1] == 0 && mx[2] == 63 && my[2] == 0);
    n = emm_points(1, -1, 3, mx, my);   /* off the picture stays off it */
    CHECK(n == 1 && mx[0] == 64);
    /* plots: off, then each mode */
    memset(img, 0, sizeof img);
    emm_plot(img, 3, 10, 20);
    CHECK(count(img) == 0);
    step_mode();   /* left-right */
    emm_plot(img, 3, 10, 20);
    CHECK(count(img) == 1 && emb_pixel(img, 53, 20) == 3);
    step_mode();   /* top-bottom */
    memset(img, 0, sizeof img);
    emm_plot(img, 5, 10, 20);
    CHECK(count(img) == 1 && emb_pixel(img, 10, 43) == 5);
    step_mode();   /* four ways */
    memset(img, 0, sizeof img);
    emm_plot(img, 7, 10, 20);
    CHECK(count(img) == 3 && emb_pixel(img, 53, 20) == 7 && emb_pixel(img, 10, 43) == 7 && emb_pixel(img, 53, 43) == 7);
    emm_plot(img, 7, 70, 20);           /* off the picture: nothing */
    CHECK(count(img) == 3);
    /* the fill: no mirrored plots inside; at its end the mirrored seeds; none from inside those runs */
    memset(img, 0, sizeof img);
    CHECK(port_emblem_mirror_fill(0, 0, 0, 0, 0) == 0);
    emm_plot(img, 7, 10, 20);
    CHECK(count(img) == 0);
    n = port_emblem_mirror_fill(1, 10, 20, sx, sy);
    CHECK(n == 3 && sx[0] == 53 && sy[0] == 20 && sx[1] == 10 && sy[1] == 43 && sx[2] == 53 && sy[2] == 43);
    CHECK(port_emblem_mirror_fill(0, 0, 0, 0, 0) == 0);   /* a run from a mirrored seed */
    emm_plot(img, 7, 53, 20);
    CHECK(count(img) == 0);
    CHECK(port_emblem_mirror_fill(1, 53, 20, sx, sy) == 0);
    CHECK(port_emblem_mirror_fill(2, 0, 0, 0, 0) == 0);
    emm_plot(img, 7, 10, 20);           /* after the fill: mirrored again */
    CHECK(count(img) == 3);
    step_mode();   /* off */
    CHECK(port_emblem_mirror_fill(0, 0, 0, 0, 0) == 0 && port_emblem_mirror_fill(1, 10, 20, sx, sy) == 0);
    printf("emblem_mirror_test: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
