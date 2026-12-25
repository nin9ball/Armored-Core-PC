#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/disc_fs.h"
#include "host/host.h"
#include "host/theatre/skin.h"

/* The pieces, decoded once into one atlas (0xAARRGGBB, 0 = transparent):
 *   (0, 0)     GG\MS\MENU_TIM.T entry 0: the menus' 8 x 16 and 8 x 8 fonts
 *   (256, 0)   entry 1: the menus' grey boxes, the orange bar, the triangles
 *   (0, 256)   entry 1: the pad's button icons
 *   (256, 256) GG\COM\RTIM.T entry 100, bit 1: the continue screen (CONTINUE?, Cross yes / Circle no)
 *   (256, 328) the same sheet's bit 0: the mission HUD's font and button marks */
#define ATLAS 512
#define CONT_U 256
#define CONT_V 256
#define HUD_U 256
#define HUD_V 328

#define GREEN  0x39D639u /* the mission HUD's */
#define WHITE  0xFFFFFFu
#define BOX    0, 80, 128, 24, 5  /* a menu item's box: u v w h, the border kept when stretched */
#define BAR    4, 50, 152, 25, 3  /* the selected item's orange bar */

static uint32_t *g_atlas;

/* ---- the disc files ---- */

static unsigned rd16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static uint32_t rd32(const uint8_t *p) { return rd16(p) | (uint32_t)rd16(p + 2) << 16; }

/* Entry i of a .T archive (a count, then offsets in sectors). */
static uint8_t *read_entry(const char *path, unsigned i, uint32_t *len) {
    uint8_t body[2336], *out;
    const uint8_t *data = body + 8; /* after the sector's subheader */
    int lba, size;
    unsigned a, b, s;

    if (Host_PakFind(path, &lba, &size) < 0 || Host_PakSector(lba, body) < 0 || i >= rd16(data) || i > 1000) {
        return NULL;
    }
    a = rd16(data + 2 + 2 * i);
    b = rd16(data + 4 + 2 * i);
    if (b <= a || b - a > 512 || (uint64_t)b * 2048u > (uint64_t)size + 2047u || !(out = malloc((size_t)(b - a) * 2048u))) {
        return NULL;
    }
    for (s = a; s < b; s++) {
        if (Host_PakSector(lba + (int)s, body) < 0) {
            free(out);
            return NULL;
        }
        memcpy(out + (size_t)(s - a) * 2048u, data, 2048);
    }
    *len = (b - a) * 2048u;
    return out;
}

/* The 4-bit picture an entry loads at VRAM (vx, vy): its texels, and its first palette. */
static const uint8_t *find_tim(const uint8_t *e, uint32_t len, unsigned vx, unsigned vy, const uint8_t **clut,
                               unsigned *w, unsigned *h) {
    uint32_t p = 0, n;

    while (p + 20 <= len && rd32(e + p) == 0x10) {
        uint32_t flag = rd32(e + p + 4);
        p += 8;
        *clut = NULL;
        if (flag & 8) {
            n = rd32(e + p);
            if (n < 12 || n > len - p) {
                return NULL;
            }
            *clut = n >= 44 ? e + p + 12 : NULL;
            p += n;
        }
        if (p + 12 > len || (n = rd32(e + p)) < 12 || n > len - p) {
            return NULL;
        }
        *w = rd16(e + p + 8);
        *h = rd16(e + p + 10);
        if (rd16(e + p + 4) == vx && rd16(e + p + 6) == vy && (flag & 7) == 0 && (size_t)*w * *h * 2u + 12u <= n) {
            return e + p + 12;
        }
        p += n;
    }
    return NULL;
}

static unsigned texel(const uint8_t *px, unsigned w, unsigned x, unsigned y) {
    return px[((size_t)y * w + x / 4) * 2 + (x / 2) % 2] >> (4 * (x % 2)) & 15;
}

static int put_sheet(const uint8_t *e, uint32_t len, unsigned vx, int ax, int ay) {
    const uint8_t *clut, *px;
    unsigned w, h, x, y;

    if (!e || !(px = find_tim(e, len, vx, 0, &clut, &w, &h)) || !clut) {
        return 0;
    }
    for (y = 0; y < h && y < 256; y++) {
        for (x = 0; x < w * 4 && x < 256; x++) {
            unsigned c = rd16(clut + texel(px, w, x, y) * 2);
            uint32_t r = (c & 31) * 255 / 31, g = (c >> 5 & 31) * 255 / 31, b = (c >> 10 & 31) * 255 / 31;
            g_atlas[((size_t)ay + y) * ATLAS + (size_t)ax + x] = c ? 0xFF000000u | r << 16 | g << 8 | b : 0;
        }
    }
    return 1;
}

/* The HUD's sheet holds four one-bit pictures, one in each bit of a texel. */
static int put_hud(const uint8_t *e, uint32_t len) {
    const uint8_t *clut, *px;
    unsigned w, h, x, y;

    if (!e || !(px = find_tim(e, len, 896, 256, &clut, &w, &h)) || w != 64 || h < 112) {
        return 0;
    }
    for (y = 0; y < 112; y++) {
        for (x = 0; x < 256; x++) {
            unsigned v = texel(px, w, x, y);
            if (y < 72) {
                g_atlas[(size_t)(CONT_V + y) * ATLAS + CONT_U + x] = v & 2 ? 0xFFFFFFFFu : 0;
            }
            g_atlas[(size_t)(HUD_V + y) * ATLAS + HUD_U + x] = v & 1 ? 0xFFFFFFFFu : 0;
        }
    }
    return 1;
}

static int load(void) {
    uint32_t n0 = 0, n1 = 0, n2 = 0;
    uint8_t *e0, *e1, *e2;

    if (g_atlas) {
        return 1;
    }
    g_atlas = calloc((size_t)ATLAS * ATLAS, sizeof(*g_atlas));
    if (!g_atlas) {
        return 0;
    }
    e0 = read_entry("\\GG\\MS\\MENU_TIM.T;1", 0, &n0);
    e1 = read_entry("\\GG\\MS\\MENU_TIM.T;1", 1, &n1);
    e2 = read_entry("\\GG\\COM\\RTIM.T;1", 100, &n2);
    if (!put_sheet(e0, n0, 448, 0, 0) || !put_sheet(e1, n1, 512, 256, 0) || !put_sheet(e1, n1, 640, 0, 256) ||
        !put_hud(e2, n2)) {
        Host_Log("[theatre] the interface's pictures were not found on the disc\n");
    }
    free(e0);
    free(e1);
    free(e2);
    return 1;
}

/* ---- painting ---- */

static uint32_t *P;
static int W, H, K, layer;

static void put(int x, int y, uint32_t rgb, unsigned a) {
    uint32_t *d = &P[(size_t)y * (size_t)W + (size_t)x], o = *d, out = 0;
    unsigned da = layer ? o >> 24 : 255, ra = a * 255 + da * (255 - a); /* of 255 * 255 */
    int s;

    if (ra == 0) {
        return;
    }
    for (s = 0; s < 24; s += 8) {
        out |= (((rgb >> s & 255) * a * 255 + (o >> s & 255) * da * (255 - a) + ra / 2) / ra) << s;
    }
    *d = out | (layer ? (ra + 127) / 255 << 24 : 0);
}

static void rect(int x0, int y0, int x1, int y1, uint32_t rgb, unsigned a) {
    int x, y;

    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > W ? W : x1;
    y1 = y1 > H ? H : y1;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            put(x, y, rgb, a);
        }
    }
}

/* The atlas's (u, v, uw, vh) over (x, y, w, h), coloured by rgb. */
static void blit(int x, int y, int w, int h, int u, int v, int uw, int vh, int flip, uint32_t rgb, unsigned a) {
    int i, j;

    for (j = 0; j < h; j++) {
        if (y + j < 0 || y + j >= H) {
            continue;
        }
        for (i = 0; i < w; i++) {
            int tu = i * uw / w;
            uint32_t t = g_atlas[(size_t)(v + j * vh / h) * ATLAS + (size_t)(u + (flip ? uw - 1 - tu : tu))], c;
            if (!(t >> 24) || x + i < 0 || x + i >= W) {
                continue;
            }
            c = (t >> 16 & 255) * (rgb >> 16 & 255) / 255 << 16 | (t >> 8 & 255) * (rgb >> 8 & 255) / 255 << 8 |
                (t & 255) * (rgb & 255) / 255;
            put(x + i, y + j, c, a);
        }
    }
}

/* A piece of the menus' sheet stretched with its border b kept (nine parts). */
static void nine(int x, int y, int w, int h, int u, int v, int uw, int vh, int b) {
    int col[4] = { x, x + b * K, x + w - b * K, x + w }, row[4] = { y, y + b * K, y + h - b * K, y + h };
    int cu[4] = { u, u + b, u + uw - b, u + uw }, cv[4] = { v, v + b, v + vh - b, v + vh };
    int i, j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 3; i++) {
            blit(col[i], row[j], col[i + 1] - col[i], row[j + 1] - row[j], 256 + cu[i], cv[j], cu[i + 1] - cu[i],
                 cv[j + 1] - cv[j], 0, WHITE, 255);
        }
    }
}

static void menu_box(int x, int y, int w, int h) {
    rect(x + 2 * K, y + 2 * K, x + w - 2 * K, y + h - 2 * K, 0, 225);
    nine(x, y, w, h, BOX);
}

static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

/* The menus' 8 x 16 font, in capitals. */
static void menu_text(int x, int y, const char *s) {
    for (; *s; s++, x += 8 * K) {
        int c = up((unsigned char)*s) - 32;
        if (c > 0 && c < 96) {
            blit(x, y, 8 * K, 16 * K, (c & 31) * 8, (c >> 5) * 16, 8, 16, 0, WHITE, 255);
        }
    }
}

/* A character's cell in the HUD's font: row 0 the digits and signs, row 1 the capitals. \1 to \5 are its marks:
 * right, left, up, down, a square. */
static int hud_cell(int c, int *col, int *row) {
    static const char signs[] = "0123456789+-*/.,?!#%()_|:;<>";
    static const int marks[] = { 0, 29, 30, 31, 32, 28 };
    const char *p;

    *row = 0;
    if (c >= 'A' && c <= 'Z') {
        *col = c - 'A';
        *row = 1;
    } else if (c >= 1 && c <= 5) {
        *col = marks[c];
    } else if (c && (p = strchr(signs, c)) != NULL) {
        *col = (int)(p - signs);
    } else {
        return 0;
    }
    return 1;
}

static int hud_width(const char *s, int k) { return (int)strlen(s) * 6 * k; }

static int hud_text(int x, int y, const char *s, int k, uint32_t rgb, unsigned a) {
    int col, row;

    for (; *s; s++, x += 6 * k) {
        if (hud_cell(up((unsigned char)*s), &col, &row)) {
            blit(x, y, 6 * k, 8 * k, HUD_U + col * 6, HUD_V + row * 8, 6, 8, 0, rgb, a);
        }
    }
    return x;
}

/* A line with buttons in braces, as the game's own "YES:(Cross)": {X} {O} {T} {S} as the HUD's marks (menu: as the
 * menus' icons), {UD} {LR} as arrows. Returns the width; draws when `draw`. */
static int keys_line(int x, int y, const char *s, int menu, int draw) {
    static const char names[] = "OXTS";
    int x0 = x;

    while (*s) {
        const char *p;
        char ch[2] = { 0, 0 };
        if (s[0] == '{' && s[1] && s[2] == '}' && (p = strchr(names, s[1])) != NULL) {
            int i = (int)(p - names);
            if (menu) {
                if (draw) {
                    blit(x, y, 16 * K, 16 * K, (4 + i) * 16, 256 + 112, 16, 16, 0, WHITE, 255);
                }
                x += 17 * K;
            } else {
                if (draw) {
                    blit(x, y - 3 * K, 14 * K, 14 * K, HUD_U + 74 + i * 16, HUD_V + 97, 14, 14, 0, GREEN, 255);
                }
                x += 15 * K;
            }
            s += 3;
            continue;
        }
        if (strncmp(s, "{UD}", 4) == 0 || strncmp(s, "{LR}", 4) == 0) {
            if (draw) {
                hud_text(x, y, s[1] == 'U' ? "\3\4" : "\2\1", K, GREEN, 255);
            }
            x += 12 * K;
            s += 4;
            continue;
        }
        ch[0] = *s++;
        if (draw && menu) {
            menu_text(x, y, ch);
        } else if (draw) {
            hud_text(x, y, ch, K, GREEN, 255);
        }
        x += (menu ? 8 : 6) * K;
    }
    return x - x0;
}

static void frame(int x0, int y0, int x1, int y1, unsigned a) {
    rect(x0, y0, x1, y0 + K, GREEN, a);
    rect(x0, y1 - K, x1, y1, GREEN, a);
    rect(x0, y0 + K, x0 + K, y1 - K, GREEN, a);
    rect(x1 - K, y0 + K, x1, y1 - K, GREEN, a);
}

/* ---- the parts ---- */

#define MAX_ITEMS 24

static void draw_bar(const TheatreView *v) {
    char items[MAX_ITEMS][64], s[64];
    int margin = 8 * K, pad = 8 * K, bw = 420 * K, main_w = keys_line(0, 0, v->keys_main, 0, 0);
    int n = 0, colw = 0, cols = 1, rows = 0, more_h = 0, bh, x0, x1, y, x, i, state_w, time_w, cam_w;
    double len = v->len > 0 ? v->len : 1;

    if (bw < main_w + 2 * pad) bw = main_w + 2 * pad;
    if (bw > W - 2 * margin) bw = W - 2 * margin;
    if (v->more) { /* every control, in columns of one width */
        const char *p = v->keys;
        while (*p && n < MAX_ITEMS) {
            const char *e = strstr(p, "   ");
            size_t l = e ? (size_t)(e - p) : strlen(p);
            int w;
            snprintf(items[n], sizeof(items[n]), "%.*s", (int)l, p);
            w = keys_line(0, 0, items[n++], 0, 0);
            if (w > colw) colw = w;
            p += l;
            while (*p == ' ') p++;
        }
        colw += 12 * K;
        cols = (bw - 2 * pad + 12 * K) / colw;
        if (cols < 1) cols = 1;
        if (cols > n) cols = n;
        rows = cols ? (n + cols - 1) / cols : 0;
        more_h = rows * 14 * K + 8 * K;
    }
    bh = 52 * K + more_h;
    y = H - bh - 6 * K;
    x0 = (W - bw) / 2;
    x1 = x0 + bw;
    rect(x0, y, x1, y + bh, 0, 200);
    frame(x0, y, x1, y + bh, 255);

    /* the timeline, the part played filled, the HUD's arrow over it */
    x0 += pad;
    x1 -= pad;
    y += 12 * K;
    frame(x0, y, x1, y + 4 * K, 255);
    x = x0 + (int)((x1 - x0) * (v->pos / len));
    rect(x0, y, x, y + 4 * K, GREEN, 255);
    if (v->recording) {
        int a = x0 + (int)((x1 - x0) * (v->span0 / len));
        rect(a < x ? a : x, y - 2 * K, (a < x ? x : a) + K, y - K, WHITE, 220);
    }
    hud_text(x - 3 * K, y - 8 * K, "\4", K, GREEN, 255);

    /* the state and speed, the camera, the time */
    y += 9 * K;
    snprintf(s, sizeof(s), "%s %s", v->state == 0 ? "||" : v->state > 0 ? "\1" : "\2\2", v->speed);
    hud_text(x0, y, s, K, GREEN, 255);
    state_w = hud_width(s, K);
    time_w = hud_width(v->time, K);
    hud_text(x1 - time_w, y, v->time, K, GREEN, 255);
    cam_w = hud_width(v->camera, K);
    x = (W - cam_w) / 2;
    if (x < x0 + state_w + 6 * K) x = x0 + state_w + 6 * K;
    hud_text(x, y, v->camera, K, GREEN, 255);

    y += 14 * K;
    if (more_h) {
        x = (W - cols * colw + 12 * K) / 2;
        for (i = 0; i < n; i++) {
            keys_line(x + i % cols * colw, y + i / cols * 14 * K, items[i], 0, 1);
        }
        y += rows * 14 * K + 2 * K;
        rect(x0, y, x1, y + K, GREEN, 120);
        y += 6 * K;
    }
    keys_line((W - main_w) / 2, y, v->keys_main, 0, 1);
}

/* A question as the game's continue screen: the HUD's font at the size of CONTINUE?, that screen's own Cross yes /
 * Circle no line, then a note and the other keys. */
static void draw_question(const TheatreView *v) {
    int big = 3 * K, tw = hud_width(v->title, big), lw = 147 * K, nw = hud_width(v->line, K);
    int kw = v->choices[0] ? keys_line(0, 0, v->choices, 0, 0) : 0, w = tw > lw ? tw : lw, h, x, y, dx, dy;

    if (nw > w) w = nw;
    if (kw > w) w = kw;
    h = 78 * K + (nw ? 17 * K : 0) + (kw ? 20 * K : 0);
    x = (W - w) / 2 - 10 * K;
    y = H * 2 / 5 - 32 * K;
    if (y + h > H - 4 * K) y = H - 4 * K - h;
    rect(x, y, x + w + 20 * K, y + h, 0, 200);
    frame(x, y, x + w + 20 * K, y + h, 255);
    y += 8 * K;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            hud_text((W - tw) / 2 + dx * K, y + dy * K, v->title, big, 0x002000u, 255);
        }
    }
    hud_text((W - tw) / 2, y, v->title, big, GREEN, 255);
    y += 30 * K;
    rect((W - lw) / 2 - K, y + 3 * K, (W + lw) / 2 + K, y + 33 * K, 0, 110);
    blit((W - lw) / 2, y, lw, 32 * K, CONT_U, CONT_V + 39, 147, 32, 0, GREEN, 255);
    y += 38 * K;
    if (nw) {
        hud_text((W - nw) / 2, y, v->line, K, GREEN, 255);
        y += 17 * K;
    }
    if (kw) {
        keys_line((W - kw) / 2, y + 3 * K, v->choices, 0, 1);
    }
}

/* The films, as the garage's menus: a title in its box, the rows in another, the selected one in the orange bar. */
static void draw_list(const TheatreView *v) {
    int w = 0, tw = (int)strlen(v->title) * 8 * K, kw = keys_line(0, 0, v->choices, 1, 0), x, y, h, i;

    for (i = 0; i < v->list_n; i++) {
        int l = (int)strlen(v->list[i]) * 8 * K;
        if (l > w) w = l;
    }
    if (kw > w) w = kw;
    w += 28 * K;
    h = v->list_n * 20 * K + 10 * K;
    x = (W - w) / 2;
    y = (H - h - 54 * K) / 2;
    menu_box(x, y, tw + 28 * K, 24 * K);
    menu_text(x + 14 * K, y + 4 * K, v->title);
    y += 28 * K;
    menu_box(x, y, w, h);
    for (i = 0; i < v->list_n; i++) {
        int ry = y + 5 * K + i * 20 * K;
        if (i == v->list_sel) {
            nine(x + 5 * K, ry, w - 10 * K, 20 * K, BAR);
        }
        menu_text(x + 14 * K, ry + 2 * K, v->list[i]);
    }
    if (v->list_more & 1) blit(x + w + 4 * K, y, 15 * K, 13 * K, 256 + 201, 26, 15, 13, 0, WHITE, 255);
    if (v->list_more & 2) blit(x + w + 4 * K, y + h - 13 * K, 15 * K, 13 * K, 256 + 225, 25, 15, 13, 0, WHITE, 255);
    y += h + 5 * K;
    rect(x, y - K, x + w, y + 18 * K, 0, 180);
    keys_line(x + (w - kw) / 2, y, v->choices, 1, 1);
}

static void draw_progress(const TheatreView *v) {
    int w = 280 * K, h = 40 * K, x = (W - w) / 2, y = (H - h) / 2, fw = w - 12 * K;

    rect(x, y, x + w, y + h, 0, 200);
    frame(x, y, x + w, y + h, 255);
    hud_text(x + 6 * K, y + 6 * K, v->line, K, GREEN, 255);
    frame(x + 6 * K, y + 18 * K, x + 6 * K + fw, y + 24 * K, 255);
    rect(x + 6 * K, y + 18 * K, x + 6 * K + (int)(fw * (v->progress > 1 ? 1 : v->progress)), y + 24 * K, GREEN, 255);
    keys_line(x + 6 * K, y + 30 * K, v->choices, 0, 1);
}

int TheatreSkin_Scale(int h) {
    int k = (h + 235) / 470;
    return k < 1 ? 1 : k;
}

uint32_t *TheatreSkin_Enlarge(const uint32_t *px, int *w, int *h) {
    static uint32_t *buf;
    static size_t cap;
    size_t need = (size_t)*w * (size_t)*h * 4u;
    int x, y, w2 = *w * 2;

    if (!Theatre_View() || *h >= 400) {
        return NULL;
    }
    if (need > cap) {
        free(buf);
        buf = malloc(need * sizeof(*buf));
        cap = buf ? need : 0;
    }
    if (!buf) {
        return NULL;
    }
    for (y = 0; y < *h; y++) {
        uint32_t *d = buf + (size_t)y * 2u * (size_t)w2;
        for (x = 0; x < *w; x++) {
            d[x * 2] = d[x * 2 + 1] = px[(size_t)y * (size_t)*w + (size_t)x];
        }
        memcpy(d + w2, d, (size_t)w2 * sizeof(*d));
    }
    *w = w2;
    *h *= 2;
    return buf;
}

void TheatreSkin_Render(uint32_t *px, int w, int h, const TheatreView *v, int argb) {
    if (!load()) {
        return;
    }
    P = px;
    W = w;
    H = h;
    K = TheatreSkin_Scale(h);
    layer = argb;
    if (v->bar) {
        draw_bar(v);
    }
    if (v->recording && v->blink) {
        int rw = hud_width("\5REC", 2 * K);
        hud_text(W - 8 * K - rw, 8 * K, "\5REC", 2 * K, 0xFF3030u, 255);
    }
    if (v->toast[0] && v->toast_alpha > 0) {
        int tw = hud_width(v->toast, K) + 8 * K, x = (W - tw) / 2;
        unsigned a = (unsigned)v->toast_alpha;
        rect(x, 8 * K, x + tw, 22 * K, 0, 170 * a / 255);
        frame(x, 8 * K, x + tw, 22 * K, a);
        hud_text(x + 4 * K, 11 * K, v->toast, K, GREEN, a);
    }
    if (v->progress >= 0) {
        draw_progress(v);
    } else if (v->list_n > 0) {
        draw_list(v);
    } else if (v->title[0]) {
        draw_question(v);
    }
}
