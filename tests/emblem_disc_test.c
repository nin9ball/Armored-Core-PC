/* The emblem tools' disc emblems (host/emblem/emblem_disc.c): a ".T" entry, a sheet of sixteen, the mission emblems' scan,
 * colour 0 folded and clear entries cleared, from synthetic archive bytes (no game data). Prints "N passed, M failed". */
#include <stdio.h>
#include <string.h>

#include "host/emblem/emblem_disc.h"

static int passed, failed;
#define CHECK(c) do { if (c) passed++; else { failed++; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xFFFF); put16(p + 2, v >> 16); }

static void test_disc(void) {
    static uint8_t t[0x800 * 8], rt[4 * 2112 + 64];
    static EmbCell cells[16], out[4];
    EmbCell c;
    const uint8_t *p;
    size_t len, o;
    int i, n;
    /* a .T archive of two entries: sectors 1-2 and 2-4 */
    put16(t, 2);
    put16(t + 2, 1);
    put16(t + 4, 2);
    put16(t + 6, 4);
    CHECK(emb_t_entry(t, sizeof t, 1, &p, &len) == 0 && p == t + 0x1000 && len == 0x1000);
    CHECK(emb_t_entry(t, sizeof t, 2, &p, &len) != 0);
    /* a sheet: one TIM with a CLUT block of 16 x 16 at (336, 240) and an image block of 64 x 256 at (960, 0) */
    {
        static uint8_t e[8 + 12 + 512 + 12 + 32768];
        put32(e, 0x10);
        put32(e + 4, 8);
        put32(e + 8, 12 + 512);
        put16(e + 12, 336), put16(e + 14, 240), put16(e + 16, 16), put16(e + 18, 16);
        for (i = 0; i < 256; i++)
            put16(e + 20 + i * 2, i < 32 ? 0x1234 + i : 0);   /* lines 0 and 1 */
        o = 20 + 512;
        put32(e + o, 12 + 32768);
        put16(e + o + 4, 960), put16(e + o + 6, 0), put16(e + o + 8, 64), put16(e + o + 10, 256);
        for (i = 0; i < 64 * 256; i++)
            put16(e + o + 12 + i * 2, (unsigned)(i & 0xFFFF));
        n = emb_sheet_cells(e, sizeof e, cells);
        CHECK(n == 2);
        CHECK(cells[1].pal[0] == 0x1234 + 16);
        CHECK(cells[1].img[0] == 16);                       /* cell 1: x 16 of the sheet's first row */
        CHECK(cells[4].img[0] == (64 * 64) % 65536);        /* cell 4: row 64 */
    }
    /* the mission emblems' scan: two TIMs, one a copy, one on the skip list */
    for (i = 0; i < 3; i++) {
        uint8_t *q = rt + 16 + i * 2112;
        int j;
        put32(q, 0x10), put32(q + 4, 8), put32(q + 8, 44);
        put16(q + 12, 256), put16(q + 14, 511), put16(q + 16, 16), put16(q + 18, 1);
        for (j = 0; j < 16; j++)
            put16(q + 20 + j * 2, (unsigned)(j ? 0x100 * (i == 2 ? 2 : 1) + j : 0));
        put32(q + 52, 2060);
        put16(q + 56, 560), put16(q + 58, 384), put16(q + 60, 16), put16(q + 62, 64);
        for (j = 0; j < 1024; j++)
            put16(q + 64 + j * 2, 0x1111);
    }
    memset(&c, 0, sizeof c);
    for (i = 1; i < 16; i++)
        c.pal[i] = (uint16_t)(0x200 + i);
    for (i = 0; i < 1024; i++)
        c.img[i] = 0x1111;
    n = emb_scan_opponents(rt, sizeof rt, &c, 1, out, 4);
    CHECK(n == 1);                                          /* 0 and 1 the same picture, 2 skipped */
    CHECK(out[0].pal[1] == 0x101);
    /* colour 0 folded: a free entry takes it */
    memset(&c, 0, sizeof c);
    c.pal[0] = 0x24A6;
    c.pal[1] = 0x7FFF;
    for (i = 0; i < 1024; i++)
        c.img[i] = 0x1010;                                  /* texels 0, 1, 0, 1 */
    CHECK(emb_fold_colour0(&c) == 1);
    CHECK(c.pal[0] == 0 && c.pal[2] == 0x24A6 && c.img[0] == 0x1212);
    /* a clear entry used (0x0000: the picture showed through): colour 0 takes its place, its texels clear */
    memset(&c, 0, sizeof c);
    c.pal[0] = 0x24A6;
    c.pal[1] = 0x7FFF;
    for (i = 0; i < 1024; i++)
        c.img[i] = 0x3310;                                  /* texels 0, 1, 3, 3 */
    CHECK(emb_fold_colour0(&c) == 1);
    CHECK(c.pal[0] == 0 && c.pal[3] == 0x24A6 && c.img[0] == 0x0013);
    /* a clear entry used, colour 0 clear already: its texels clear */
    memset(&c, 0, sizeof c);
    c.pal[1] = 0x7FFF;
    for (i = 0; i < 1024; i++)
        c.img[i] = 0x0510;
    CHECK(emb_fold_colour0(&c) == 1 && c.img[0] == 0x0010);
    CHECK(emb_fold_colour0(&c) == 0);
    {   /* the editor's picture loaded from a sheet: the same */
        static uint8_t im[0x800];
        uint16_t pal[16] = {0, 0x7FFF, 0, 0x1234};
        memset(im, 0x21, sizeof im);                        /* texels 1, 2 */
        CHECK(emb_clear_transparent(im, pal) == 2048 && im[0] == 0x01);
    }
    /* all sixteen in use: the two closest share one */
    memset(&c, 0, sizeof c);
    c.pal[0] = 0x7C00;
    for (i = 1; i < 16; i++)
        c.pal[i] = (uint16_t)(i * 2);                       /* 1 and 2 closest of all (2 and 4) */
    c.pal[1] = 2, c.pal[2] = 3;
    for (i = 0; i < 1024; i++)
        c.img[i] = (uint16_t)((i * 4) % 16 | ((i * 4 + 1) % 16) << 4 | ((i * 4 + 2) % 16) << 8 | ((i * 4 + 3) % 16) << 12);
    CHECK(emb_fold_colour0(&c) == 2);
    CHECK(c.pal[0] == 0 && c.pal[2] == 0x7C00);
    CHECK((c.img[0] & 15) == 2);                             /* the 0 texel is now entry 2 */
    CHECK((c.img[0] >> 8 & 15) == 1);                        /* the old 2 texel shares entry 1 */
}

int main(void) {
    test_disc();
    printf("%d passed, %d failed\n", passed, failed);
    return failed != 0;
}
