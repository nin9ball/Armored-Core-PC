/* The emblem tools' disc emblems: archive entries, sheets of sixteen, the mission emblems' scan and the colours the
 * editor takes (host/emblem/emblem_disc.h), for the extra sample pages. Nothing here reads the game's memory, a
 * file or the screen. */
#include <string.h>

#include "host/emblem/emblem_disc.h"

#define EMB_N (64 * 64)

static unsigned rd16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

int emb_t_entry(const uint8_t *t, size_t n, int i, const uint8_t **p, size_t *len) {
    unsigned count, a, b;
    if (!t || n < 4)
        return -1;
    count = rd16(t);
    if (i < 0 || (unsigned)i >= count || (size_t)(4 + 2 * i + 2) > n)
        return -1;
    a = rd16(t + 2 + 2 * i);
    b = rd16(t + 4 + 2 * i);
    if (b < a || (size_t)b * 0x800 > n)
        return -1;
    *p = t + (size_t)a * 0x800;
    *len = (size_t)(b - a) * 0x800;
    return 0;
}

int emb_sheet_cells(const uint8_t *e, size_t len, EmbCell cells[16]) {
    static uint16_t sheet[256][64], clut[16][16];
    size_t p = 0;
    int k, y, count = 0;
    memset(sheet, 0, sizeof sheet);
    memset(clut, 0, sizeof clut);
    while (p + 20 <= len && rd32(e + p) == 0x10) {   /* func_80050944: each TIM's CLUT and image where it says */
        uint32_t flag = rd32(e + p + 4);
        int part;
        p += 8;
        for (part = flag & 8 ? 0 : 1; part < 2; part++) {
            uint32_t blen = p + 12 <= len ? rd32(e + p) : 0;
            unsigned bx, by, bw, bh, i, j;
            if (blen < 12 || p + blen > len)
                goto done;
            bx = rd16(e + p + 4);
            by = rd16(e + p + 6);
            bw = rd16(e + p + 8);
            bh = rd16(e + p + 10);
            if ((size_t)bw * bh * 2 + 12 > blen)
                goto done;
            for (j = 0; j < bh; j++)
                for (i = 0; i < bw; i++) {
                    unsigned x = bx + i, yy = by + j, v = rd16(e + p + 12 + ((size_t)j * bw + i) * 2);
                    if (x >= 960 && x < 1024 && yy < 256)
                        sheet[yy][x - 960] = (uint16_t)v;
                    else if (x >= 336 && x < 352 && yy >= 240 && yy < 256)
                        clut[yy - 240][x - 336] = (uint16_t)v;
                }
            p += blen;
        }
    }
done:
    for (k = 0; k < 16; k++) {
        memcpy(cells[k].pal, clut[k], sizeof cells[k].pal);
        for (y = 0; y < 64; y++)
            memcpy(cells[k].img + y * 16, &sheet[64 * (k >> 2) + y][16 * (k & 3)], 32);
        for (y = 0; y < 16 && !cells[k].pal[y]; y++)
            ;
        count += y < 16;
    }
    return count;
}

#define OPP_BYTES 2112
int emb_scan_opponents(const uint8_t *b, size_t n, const EmbCell *skip, int nskip, EmbCell *out, int max) {
    size_t p;
    int count = 0, i;
    for (p = 0; p + OPP_BYTES <= n && count < max; p += 4) {
        EmbCell c;
        if (rd32(b + p) != 0x10 || rd32(b + p + 4) != 8 || rd32(b + p + 8) != 44 || rd32(b + p + 52) != 2060)
            continue;
        if (rd16(b + p + 56) != 560 || rd16(b + p + 58) != 384 || rd16(b + p + 60) != 16 || rd16(b + p + 62) != 64)
            continue;
        for (i = 0; i < 16; i++)
            c.pal[i] = (uint16_t)rd16(b + p + 20 + i * 2);
        for (i = 0; i < 1024; i++)
            c.img[i] = (uint16_t)rd16(b + p + 64 + i * 2);
        for (i = 0; i < nskip && memcmp(&skip[i], &c, sizeof c) != 0; i++)
            ;
        if (i == nskip) {
            for (i = 0; i < count && memcmp(&out[i], &c, sizeof c) != 0; i++)
                ;
            if (i == count)
                out[count++] = c;
        }
        p += OPP_BYTES - 4;
    }
    return count;
}

int emb_fold_colour0(EmbCell *c) {
    uint8_t pix[EMB_N], usedc[16] = {0}, to[16];
    uint16_t c0 = c->pal[0];
    int n, j, t, merged = 0, changed = 0;
    for (n = 0; n < EMB_N; n++) {
        pix[n] = (uint8_t)(c->img[n >> 2] >> ((n & 3) * 4) & 15);
        usedc[pix[n]] = 1;
    }
    for (t = 0; t < 16; t++)
        to[t] = (uint8_t)t;
    for (t = 1; t < 16; t++)          /* clear on the console: clear here */
        if (usedc[t] && c->pal[t] == 0) {
            to[t] = 0;
            changed = 1;
        }
    if (!c0 || !usedc[0]) {
        c->pal[0] = 0;
        goto out;
    }
    for (j = 1; j < 16 && !(usedc[j] && c->pal[j] == 0); j++)
        ;
    if (j < 16) {                     /* colour 0 takes a clear entry's place: the two swapped */
        to[0] = (uint8_t)j;
        c->pal[j] = (uint16_t)(c0 & 0x7FFF ? c0 : 0x8000);
        c->pal[0] = 0;
        changed = 1;
        goto out;
    }
    for (j = 1; j < 16 && usedc[j]; j++)
        ;
    if (j == 16) {   /* all sixteen in use: the two closest colours share one */
        int x, y, keep = 1, best = 1 << 30;
        for (x = 1; x < 16; x++)
            for (y = x + 1; y < 16; y++) {
                int dr = (c->pal[x] & 31) - (c->pal[y] & 31), dg = (c->pal[x] >> 5 & 31) - (c->pal[y] >> 5 & 31);
                int db = (c->pal[x] >> 10 & 31) - (c->pal[y] >> 10 & 31), d = dr * dr + dg * dg + db * db;
                if (d < best) {
                    best = d;
                    keep = x;
                    j = y;
                }
            }
        to[j] = (uint8_t)keep;
        merged = 1;
    }
    to[0] = (uint8_t)j;
    c->pal[j] = (uint16_t)(c0 & 0x7FFF ? c0 : 0x8000);   /* black stays opaque */
    c->pal[0] = 0;
    changed = 1;
out:
    if (!changed)
        return 0;
    for (n = 0; n < EMB_N; n++)
        pix[n] = to[pix[n]];
    for (n = 0; n < 1024; n++)
        c->img[n] = (uint16_t)(pix[n * 4] | pix[n * 4 + 1] << 4 | pix[n * 4 + 2] << 8 | pix[n * 4 + 3] << 12);
    return merged ? 2 : 1;
}

int emb_clear_transparent(uint8_t *image, const uint16_t pal[16]) {
    int x, y, n = 0;
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            uint8_t *p = image + x / 2 + y * 32;
            int v = x & 1 ? *p >> 4 : *p & 15;
            if (v && pal[v] == 0) {
                *p = (uint8_t)(x & 1 ? *p & 0x0F : *p & 0xF0);
                n++;
            }
        }
    return n;
}
