/* The emblem tools' emblem PNG (host/emblem/emblem_png.c): an emblem written and read back exactly, the bytes a PNG reader
 * checks (signature, chunk CRCs, zlib's Adler-32), filters, an 8-bit index PNG, a compressed one handed on, refusals, and
 * a picture's colours taken in order. Synthetic pictures only. Prints "N passed, M failed". */
#include <stdio.h>
#include <string.h>

#include "host/emblem/emblem_png.h"

static int passed, failed;
#define CHECK(c) do { if (c) passed++; else { failed++; printf("FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static uint32_t crc(const uint8_t *p, size_t n) {   /* bit by bit, independent of the codec's table */
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    int k;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8; k++)
            c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    }
    return c ^ 0xFFFFFFFFu;
}

/* a PNG of chunks: the signature, then (type, data) pairs, each with its CRC */
static size_t build(uint8_t *out, const char *const *types, const uint8_t *const *data, const uint32_t *len, int n) {
    size_t p = 8;
    int i;
    memcpy(out, "\x89PNG\r\n\x1a\n", 8);
    for (i = 0; i < n; i++) {
        uint32_t c;
        out[p] = (uint8_t)(len[i] >> 24), out[p + 1] = (uint8_t)(len[i] >> 16), out[p + 2] = (uint8_t)(len[i] >> 8);
        out[p + 3] = (uint8_t)len[i];
        memcpy(out + p + 4, types[i], 4);
        memcpy(out + p + 8, data[i], len[i]);
        c = crc(out + p + 4, 4 + (size_t)len[i]);
        out[p + 8 + len[i]] = (uint8_t)(c >> 24), out[p + 9 + len[i]] = (uint8_t)(c >> 16);
        out[p + 10 + len[i]] = (uint8_t)(c >> 8), out[p + 11 + len[i]] = (uint8_t)c;
        p += 12 + len[i];
    }
    return p;
}

int main(void) {
    static uint8_t img[0x800], back[0x800], png[4096], z[8192], rgba[64 * 64 * 4];
    uint8_t pal[16][3], bpal[16][3];
    size_t n, p;
    int i, x, y, ok;
    /* an emblem: every index, odd and even x different, the colours 0-31 */
    for (i = 0; i < 0x800; i++)
        img[i] = (uint8_t)(i * 7 + (i >> 5));
    for (i = 0; i < 16; i++)
        pal[i][0] = (uint8_t)(i * 2), pal[i][1] = (uint8_t)(31 - i), pal[i][2] = (uint8_t)(i * 5 % 32);
    n = emb_png_encode(img, (const uint8_t(*)[3])pal, png, sizeof png);
    CHECK(n > 2000 && n <= EMB_PNG_MAX);
    CHECK(emb_png_encode(img, (const uint8_t(*)[3])pal, png, 100) == 0);
    n = emb_png_encode(img, (const uint8_t(*)[3])pal, png, sizeof png);
    CHECK(memcmp(png, "\x89PNG\r\n\x1a\n", 8) == 0);
    for (p = 8, ok = 1; p + 12 <= n; p += 12 + rd32(png + p))   /* every chunk's CRC as a reader checks it */
        ok &= crc(png + p + 4, 4 + rd32(png + p)) == rd32(png + p + 8 + rd32(png + p));
    CHECK(ok && p == n);
    CHECK(memcmp(png + 12, "IHDR", 4) == 0 && rd32(png + 16) == 64 && rd32(png + 20) == 64 && png[24] == 4 && png[25] == 3);
    {   /* the zlib stream's Adler-32 over the rows */
        const uint8_t *d = png + 8 + 25 + 60 + 28 + 8;   /* IDAT's data */
        uint32_t a = 1, b = 0, len = rd32(d - 8);
        for (i = 7; i < (int)len - 4; i++)
            a = (a + d[i]) % 65521, b = (b + a) % 65521;
        CHECK(memcmp(d - 4, "IDAT", 4) == 0 && rd32(d + len - 4) == (b << 16 | a));
        CHECK(d[8] == (uint8_t)((img[0] & 15) << 4 | img[0] >> 4));   /* the leftmost pixel in the high nibble */
    }
    memset(back, 0, sizeof back);
    memset(bpal, 0, sizeof bpal);
    CHECK(emb_png_decode(png, n, back, bpal) == 0);
    CHECK(memcmp(back, img, sizeof img) == 0);
    CHECK(memcmp(bpal, pal, sizeof pal) == 0);
    CHECK(emb_png_same(img, (const uint8_t(*)[3])pal, back, (const uint8_t(*)[3])bpal));
    bpal[0][0] ^= 1;                                     /* entry 0 is clear: its colour does not count */
    CHECK(emb_png_same(img, (const uint8_t(*)[3])pal, back, (const uint8_t(*)[3])bpal));
    bpal[5][2] ^= 1;
    CHECK(!emb_png_same(img, (const uint8_t(*)[3])pal, back, (const uint8_t(*)[3])bpal));
    /* refusals: damaged signature, a truncated file, a compressed stream handed on */
    png[1] = 'Q';
    CHECK(emb_png_decode(png, n, back, bpal) == -1);
    png[1] = 'P';
    CHECK(emb_png_decode(png, 200, back, bpal) == -1);
    png[8 + 25 + 60 + 28 + 8 + 2] = 3;                   /* the block's type: fixed Huffman */
    CHECK(emb_png_decode(png, n, back, bpal) == -2);
    {   /* an 8-bit index PNG, rows filtered Sub, Up, Average and Paeth in turn, two stored blocks */
        static uint8_t raw[65 * 64], want[0x800];
        uint8_t ihdr[13] = {0, 0, 0, 64, 0, 0, 0, 64, 8, 3, 0, 0, 0}, plte[48];
        const char *types[4] = {"IHDR", "PLTE", "IDAT", "IEND"};
        const uint8_t *data[4];
        uint32_t len[4];
        uint32_t a = 1, b = 0;
        size_t zn, half = 65 * 32;
        for (i = 0; i < 48; i++)
            plte[i] = (uint8_t)(i * 5);
        memset(want, 0, sizeof want);
        for (y = 0; y < 64; y++) {
            int f = y % 5;
            raw[y * 65] = (uint8_t)f;
            for (x = 0; x < 64; x++) {
                int v = (x * 3 + y) % 16;
                int left = x ? ((x - 1) * 3 + y) % 16 : 0, up = y ? (x * 3 + y - 1) % 16 : 0;
                int ul = x && y ? ((x - 1) * 3 + y - 1) % 16 : 0, pr;
                pr = f == 1 ? left : f == 2 ? up : f == 3 ? (left + up) / 2 : 0;
                if (f == 4) {
                    int pp = left + up - ul, pa = pp > left ? pp - left : left - pp, pb = pp > up ? pp - up : up - pp;
                    int pc = pp > ul ? pp - ul : ul - pp;
                    pr = pa <= pb && pa <= pc ? left : pb <= pc ? up : ul;
                }
                raw[y * 65 + 1 + x] = (uint8_t)(v - pr);
                want[y * 32 + x / 2] |= (uint8_t)(x & 1 ? v << 4 : v);
            }
        }
        z[0] = 0x78, z[1] = 0x01;
        z[2] = 0, z[3] = (uint8_t)half, z[4] = (uint8_t)(half >> 8), z[5] = (uint8_t)~z[3], z[6] = (uint8_t)~z[4];
        memcpy(z + 7, raw, half);
        zn = 7 + half;
        z[zn] = 1, z[zn + 1] = (uint8_t)half, z[zn + 2] = (uint8_t)(half >> 8), z[zn + 3] = (uint8_t)~z[zn + 1];
        z[zn + 4] = (uint8_t)~z[zn + 2];
        memcpy(z + zn + 5, raw + half, half);
        zn += 5 + half;
        for (i = 0; i < 65 * 64; i++)
            a = (a + raw[i]) % 65521, b = (b + a) % 65521;
        z[zn] = (uint8_t)(b >> 8), z[zn + 1] = (uint8_t)b, z[zn + 2] = (uint8_t)(a >> 8), z[zn + 3] = (uint8_t)a;
        zn += 4;
        data[0] = ihdr, len[0] = 13;
        data[1] = plte, len[1] = 48;
        data[2] = z, len[2] = (uint32_t)zn;
        data[3] = (const uint8_t *)"", len[3] = 0;
        n = build(png, types, data, len, 4);
        memset(back, 0, sizeof back);
        CHECK(emb_png_decode(png, n, back, bpal) == 0);
        CHECK(memcmp(back, want, sizeof want) == 0);
        CHECK(bpal[1][0] == 15 >> 3 && bpal[15][2] == (uint8_t)(47 * 5 >> 3));   /* PLTE byte 3 * i + c: 5 a byte */
        ihdr[3] = 32;                                    /* not 64 x 64 */
        n = build(png, types, data, len, 4);
        CHECK(emb_png_decode(png, n, back, bpal) == -1);
    }
    /* a picture's colours: clear below alpha 128, first seen first, sixteen too many */
    memset(rgba, 0, sizeof rgba);
    for (i = 0; i < 64 * 64; i++) {
        rgba[4 * i] = (uint8_t)(i % 3 * 80), rgba[4 * i + 3] = (uint8_t)(i % 2 ? 255 : 100);
    }
    CHECK(emb_png_from_rgba(rgba, back, bpal) == 0);
    CHECK((back[0] & 15) == 0 && back[0] >> 4 == 1 && bpal[1][0] == 80 >> 3);   /* pixel 1: (80, 0, 0), the first */
    CHECK(bpal[2][0] == 0 && bpal[3][0] == 160 >> 3);                           /* then (0, 0, 0), then (160, 0, 0) */
    for (i = 0; i < 64 * 64; i++)
        rgba[4 * i] = (uint8_t)(i % 16 * 8), rgba[4 * i + 1] = (uint8_t)(i % 16 ? 0 : 8), rgba[4 * i + 3] = 255;
    CHECK(emb_png_from_rgba(rgba, back, bpal) == -1);
    printf("%d passed, %d failed\n", passed, failed);
    return failed != 0;
}
