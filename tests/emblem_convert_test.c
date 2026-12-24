/* The emblem tools' image conversion (host/emblem/emblem_convert.c): an image to an emblem, the image import's framing,
 * key, tone, palettes and dithers. Synthetic pictures only, no game data. Prints "N passed, M failed". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/emblem/emblem_convert.h"

static int passed, failed;
#define CHECK(c) do { if (c) passed++; else { failed++; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static uint8_t *image(int w, int h, void (*fill)(int x, int y, uint8_t *p)) {
    uint8_t *im = malloc((size_t)w * h * 4);
    int x, y;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            fill(x, y, im + ((size_t)y * w + x) * 4);
    return im;
}

static void quads(int x, int y, uint8_t *p) {   /* four flat colours, 64 x 64 */
    static const uint8_t c[4][3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}};
    int k = (x >= 32) + 2 * (y >= 32);
    memcpy(p, c[k], 3);
    p[3] = 255;
}

static void gradient(int x, int y, uint8_t *p) {   /* a photo-like gradient, 300 x 200 */
    p[0] = (uint8_t)(x * 255 / 299);
    p[1] = (uint8_t)(y * 255 / 199);
    p[2] = (uint8_t)(128 + (x - y) / 4);
    p[3] = 255;
}

static void on_white(int x, int y, uint8_t *p) {   /* a dark disc on a white ground, 128 x 128 */
    int dx = x - 64, dy = y - 64;
    if (dx * dx + dy * dy < 40 * 40)
        p[0] = 20, p[1] = 40, p[2] = 160;
    else
        p[0] = p[1] = p[2] = 255;
    p[3] = 255;
}

static void half_alpha(int x, int y, uint8_t *p) {   /* left half opaque grey, right half clear, 64 x 64 */
    (void)y;
    p[0] = p[1] = p[2] = 128;
    p[3] = x < 32 ? 255 : 0;
}

static int count_colours(const EmbResult *r) {
    int used[16] = {0}, i, n = 0;
    for (i = 0; i < EMB_N; i++)
        used[r->pix[i]] = 1;
    for (i = 1; i < 16; i++)
        n += used[i];
    return n;
}

static void test_exact(void) {   /* a 64 x 64 picture, pixel scaling: each quadrant one colour, exact */
    uint8_t *im = image(64, 64, quads), cur[16][3];
    EmbSrc s;
    EmbFraming f;
    EmbImportOpts o;
    EmbResult r;
    int q;
    memcpy(cur, emb_default_palette, sizeof cur);
    CHECK(emb_src_init(&s, im, 64, 64) == 0);
    emb_framing_reset(&s, &f);
    emb_import_defaults(&o);
    o.pixel = 1;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &r);
    CHECK(r.colors == 4);
    CHECK(!r.has_clear);
    for (q = 0; q < 4; q++) {
        int x = (q & 1) * 32 + 5, y = (q >> 1) * 32 + 5, c = r.pix[x + y * 64];
        CHECK(c >= 1 && c <= 15);
        CHECK(r.pix[x + 20 + (y + 20) * 64] == c);
    }
    /* red is 31, 0, 0 in five bits, white 31, 31, 31, darkest first */
    CHECK(r.pal[r.pix[5 + 5 * 64]][0] == 31 && r.pal[r.pix[5 + 5 * 64]][1] == 0);
    CHECK(r.pal[r.pix[40 + 40 * 64]][0] == 31 && r.pal[r.pix[40 + 40 * 64]][1] == 31 && r.pal[r.pix[40 + 40 * 64]][2] == 31);
    emb_src_free(&s);
    free(im);
}

static void test_photo(void) {   /* a gradient: k-means to the count asked, dithers differ, a fixed seed repeats */
    uint8_t *im = image(300, 200, gradient), cur[16][3];
    EmbSrc s;
    EmbFraming f;
    EmbImportOpts o;
    static EmbResult a, b, c, d, e;
    memcpy(cur, emb_default_palette, sizeof cur);
    CHECK(emb_src_init(&s, im, 300, 200) == 0);
    CHECK(s.levels > 1);
    emb_framing_reset(&s, &f);
    emb_import_defaults(&o);
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &a);
    CHECK(a.colors >= 12 && a.colors <= 15);
    CHECK(count_colours(&a) == a.colors);
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &b);
    CHECK(memcmp(&a, &b, sizeof a) == 0);   /* the same every time */
    o.colors = 4;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &c);
    CHECK(c.colors <= 4 && c.colors >= 2);
    o.dither = EMB_DITHER_DIFFUSE;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &d);
    CHECK(memcmp(d.pix, c.pix, EMB_N) != 0);
    CHECK(memcmp(d.pal, c.pal, sizeof d.pal) == 0);   /* the dither moves pixels, not the palette */
    o.dither = EMB_DITHER_PATTERN;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(memcmp(e.pix, c.pix, EMB_N) != 0 && memcmp(e.pix, d.pix, EMB_N) != 0);
    o.damt = 0;                                       /* no amount: as undithered */
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(memcmp(e.pix, c.pix, EMB_N) == 0);
    /* the current palette is kept as it is; the default one is the game's */
    o.dither = EMB_DITHER_NONE;
    o.pal = EMB_PAL_CURRENT;
    cur[3][0] = 7;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(memcmp(e.pal, cur, sizeof cur) == 0);
    o.pal = EMB_PAL_DEFAULT;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(memcmp(e.pal[1], emb_default_palette[1], 15 * 3) == 0);
    /* zoomed in, the frame shows less of it: fewer colours of the gradient */
    o.pal = EMB_PAL_NEW;
    f.zoom = 8;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(!e.has_clear);
    /* WHOLE fits the long side: a 300 x 200 picture leaves clear bands above and below */
    emb_framing_reset(&s, &f);
    o.fit = EMB_FIT_WHOLE;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &e);
    CHECK(e.has_clear && e.pix[32] == 0 && e.pix[32 + 32 * 64] != 0);
    emb_src_free(&s);
    free(im);
}

static void test_key(void) {   /* a disc on white: EDGES keys the white out, KEEP keeps it, the key is the corner's */
    uint8_t *im = image(128, 128, on_white), cur[16][3];
    EmbSrc s;
    EmbFraming f;
    EmbImportOpts o;
    static EmbResult r;
    int pick[3] = {255, 255, 255};
    memcpy(cur, emb_default_palette, sizeof cur);
    CHECK(emb_src_init(&s, im, 128, 128) == 0);
    emb_framing_reset(&s, &f);
    emb_import_defaults(&o);
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &r);
    CHECK(!r.has_clear && r.key_set && r.key[0] == 255);
    o.bg = EMB_BG_EDGES;
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &r);
    CHECK(r.has_clear && r.pix[0] == 0 && r.pix[32 + 32 * 64] != 0);
    o.bg = EMB_BG_ALL;
    emb_convert(&s, &f, &o, pick, (const uint8_t(*)[3])cur, &r);
    CHECK(r.has_clear && r.pix[63 + 63 * 64] == 0 && r.colors >= 1);
    emb_src_free(&s);
    free(im);
    /* alpha: the clear half stays clear */
    im = image(64, 64, half_alpha);
    CHECK(emb_src_init(&s, im, 64, 64) == 0);
    emb_framing_reset(&s, &f);
    emb_import_defaults(&o);
    emb_convert(&s, &f, &o, NULL, (const uint8_t(*)[3])cur, &r);
    CHECK(r.has_clear && r.pix[10 + 10 * 64] != 0 && r.pix[50 + 10 * 64] == 0);
    emb_src_free(&s);
    free(im);
}

int main(void) {
    test_exact();
    test_photo();
    test_key();
    printf("%d passed, %d failed\n", passed, failed);
    return failed != 0;
}
