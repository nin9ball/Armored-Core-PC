/* The emblem tools' emblem PNG (host/emblem/emblem_png.h): written as an indexed 4-bit PNG (PLTE of sixteen, tRNS
 * with entry 0 clear) whose zlib stream is one stored block, so it needs no compressor and reads back without an
 * inflater; a PNG another program saved again (compressed) is read as a picture instead (emb_png_from_rgba). */
#include <string.h>

#include "host/emblem/emblem_png.h"

#define W 64
#define ROW (1 + W / 2)   /* a 4-bit row and its filter byte */

static uint32_t crc_table[256];

static uint32_t crc(uint32_t c, const uint8_t *p, size_t n) {
    size_t i;
    if (!crc_table[1]) {
        uint32_t k, j;
        for (k = 0; k < 256; k++) {
            uint32_t v = k;
            for (j = 0; j < 8; j++)
                v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            crc_table[k] = v;
        }
    }
    c ^= 0xFFFFFFFFu;
    for (i = 0; i < n; i++)
        c = crc_table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v; }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int c8(int v) { return v << 3 | v >> 2; }   /* 5 bits to 8, as a viewer shows them; >> 3 gives them back */

static size_t put_chunk(uint8_t *out, const char *type, const uint8_t *data, uint32_t len) {
    be32(out, len);
    memcpy(out + 4, type, 4);
    if (len)
        memcpy(out + 8, data, len);
    be32(out + 8 + len, crc(0, out + 4, 4 + (size_t)len));
    return 12 + (size_t)len;
}

size_t emb_png_encode(const uint8_t image[0x800], const uint8_t pal[16][3], uint8_t *out, size_t max) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    uint8_t ihdr[13] = {0, 0, 0, W, 0, 0, 0, W, 4, 3, 0, 0, 0}, plte[48], trns[16], z[2 + 5 + ROW * W + 4];
    uint32_t a = 1, b = 0;
    size_t n = 0, i;
    int x, y;
    if (max < EMB_PNG_MAX)
        return 0;
    for (i = 0; i < 16; i++) {
        plte[3 * i] = (uint8_t)c8(pal[i][0] & 31);
        plte[3 * i + 1] = (uint8_t)c8(pal[i][1] & 31);
        plte[3 * i + 2] = (uint8_t)c8(pal[i][2] & 31);
        trns[i] = i ? 255 : 0;
    }
    z[0] = 0x78, z[1] = 0x01;                          /* zlib: deflate, a 32 KB window, no preset dictionary */
    z[2] = 1;                                          /* the last block, stored */
    z[3] = (uint8_t)(ROW * W), z[4] = (uint8_t)((ROW * W) >> 8);
    z[5] = (uint8_t)~z[3], z[6] = (uint8_t)~z[4];
    for (y = 0; y < W; y++) {
        uint8_t *r = z + 7 + y * ROW;
        r[0] = 0;                                      /* no filter */
        for (x = 0; x < W / 2; x++) {                  /* the editor's even x is the low nibble, PNG's the high */
            uint8_t v = image[y * 32 + x];
            r[1 + x] = (uint8_t)((v & 15) << 4 | v >> 4);
        }
    }
    for (i = 7; i < 7 + ROW * W; i++) {
        a = (a + z[i]) % 65521;
        b = (b + a) % 65521;
    }
    be32(z + 7 + ROW * W, b << 16 | a);
    memcpy(out, sig, 8);
    n = 8;
    n += put_chunk(out + n, "IHDR", ihdr, 13);
    n += put_chunk(out + n, "PLTE", plte, 48);
    n += put_chunk(out + n, "tRNS", trns, 16);
    n += put_chunk(out + n, "IDAT", z, (uint32_t)sizeof z);
    n += put_chunk(out + n, "IEND", NULL, 0);
    return n;
}

static int paeth(int a, int b, int c) {
    int p = a + b - c, pa = p > a ? p - a : a - p, pb = p > b ? p - b : b - p, pc = p > c ? p - c : c - p;
    return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

int emb_png_decode(const uint8_t *png, size_t n, uint8_t image[0x800], uint8_t pal[16][3]) {
    static uint8_t z[0x8000], raw[(1 + W) * W];
    size_t p = 8, zn = 0, rn = 0, q;
    int depth = 0, have_plte = 0, y, x, stride;
    if (!png || n < 8 || memcmp(png, "\x89PNG\r\n\x1a\n", 8) != 0)
        return -1;
    memset(pal, 0, 48);
    while (p + 12 <= n) {
        uint32_t len = rd32(png + p);
        const uint8_t *t = png + p + 4, *d = png + p + 8;
        if (len > n - p - 12)
            return -1;
        if (memcmp(t, "IHDR", 4) == 0) {
            if (len < 13 || rd32(d) != W || rd32(d + 4) != W || d[9] != 3 || d[12] != 0 || (d[8] != 4 && d[8] != 8))
                return -1;
            depth = d[8];
        } else if (memcmp(t, "PLTE", 4) == 0) {
            uint32_t i;
            if (len % 3 || len / 3 > 256)
                return -1;
            for (i = 0; i < len / 3 && i < 16; i++) {
                pal[i][0] = (uint8_t)(d[3 * i] >> 3);
                pal[i][1] = (uint8_t)(d[3 * i + 1] >> 3);
                pal[i][2] = (uint8_t)(d[3 * i + 2] >> 3);
            }
            have_plte = 1;
        } else if (memcmp(t, "IDAT", 4) == 0) {
            if (zn + len > sizeof z)
                return -1;
            memcpy(z + zn, d, len);
            zn += len;
        } else if (memcmp(t, "IEND", 4) == 0) {
            break;
        }
        p += 12 + (size_t)len;
    }
    if (!depth || !have_plte || zn < 2 || (z[0] & 15) != 8 || ((z[0] << 8 | z[1]) % 31) != 0 || (z[1] & 0x20))
        return -1;
    stride = depth == 4 ? W / 2 : W;
    for (q = 2;;) {                                    /* the zlib stream's blocks: stored ones only */
        int last, type;
        unsigned len, nlen;
        if (q + 5 > zn)
            return -1;
        last = z[q] & 1;
        type = z[q] >> 1 & 3;
        if (type != 0)
            return -2;
        len = z[q + 1] | z[q + 2] << 8;
        nlen = z[q + 3] | z[q + 4] << 8;
        if ((len ^ nlen) != 0xFFFF || q + 5 + len > zn || rn + len > (size_t)(1 + stride) * W)
            return -1;
        memcpy(raw + rn, z + q + 5, len);
        rn += len;
        q += 5 + len;
        if (last)
            break;
    }
    if (rn != (size_t)(1 + stride) * W)
        return -1;
    for (y = 0; y < W; y++) {                          /* the filters, a byte to the left (bit depths below 8 too) */
        uint8_t *r = raw + y * (1 + stride) + 1, *u = y ? r - (1 + stride) : NULL;
        int f = r[-1];
        if (f > 4)
            return -1;
        for (x = 0; x < stride; x++) {
            int a = x ? r[x - 1] : 0, b = u ? u[x] : 0, c = x && u ? u[x - 1] : 0;
            r[x] = (uint8_t)(r[x] + (f == 1 ? a : f == 2 ? b : f == 3 ? (a + b) / 2 : f == 4 ? paeth(a, b, c) : 0));
        }
    }
    for (y = 0; y < W; y++) {
        const uint8_t *r = raw + y * (1 + stride) + 1;
        for (x = 0; x < W; x++) {
            int v = depth == 4 ? (x & 1 ? r[x / 2] & 15 : r[x / 2] >> 4) : r[x];
            uint8_t *o = image + y * 32 + x / 2;
            if (v > 15)
                return -1;
            *o = (uint8_t)(x & 1 ? (*o & 0x0F) | v << 4 : (*o & 0xF0) | v);
        }
    }
    return 0;
}

int emb_png_from_rgba(const uint8_t *rgba, uint8_t image[0x800], uint8_t pal[16][3]) {
    int n = 1, i, k;
    memset(pal, 0, 48);
    memset(image, 0, 0x800);
    for (i = 0; i < W * W; i++) {
        const uint8_t *s = rgba + 4 * i;
        uint8_t c[3] = {(uint8_t)(s[0] >> 3), (uint8_t)(s[1] >> 3), (uint8_t)(s[2] >> 3)};
        if (s[3] < 128)
            continue;
        for (k = 1; k < n && memcmp(pal[k], c, 3) != 0; k++)
            ;
        if (k == n) {
            if (n == 16)
                return -1;
            memcpy(pal[n++], c, 3);
        }
        image[(i / W) * 32 + (i % W) / 2] |= (uint8_t)(i & 1 ? k << 4 : k);
    }
    return 0;
}

int emb_png_same(const uint8_t a_image[0x800], const uint8_t a_pal[16][3], const uint8_t b_image[0x800],
                 const uint8_t b_pal[16][3]) {
    return memcmp(a_image, b_image, 0x800) == 0 && memcmp(a_pal[1], b_pal[1], 45) == 0;
}
