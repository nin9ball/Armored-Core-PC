/* The emblem tools' image conversion: an image to an emblem, for the image import. host/emblem/emblem_convert.h
 * says what each part does; it is the browser editor's (its impFrame,
 * impSample, impProcess, kmeans), step for step, in C. Nothing here reads the game's memory, a file or the screen. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "host/emblem/emblem_convert.h"

#define CLAMP(v, a, b) ((v) < (a) ? (a) : (v) > (b) ? (b) : (v))

const uint8_t emb_default_palette[16][3] = {
    {0, 0, 0}, {31, 0, 0}, {31, 15, 0}, {31, 31, 0}, {15, 31, 0}, {0, 31, 0}, {0, 31, 15}, {0, 31, 31},
    {0, 15, 31}, {0, 0, 31}, {15, 0, 31}, {31, 0, 31}, {31, 0, 15}, {0, 0, 0}, {15, 15, 15}, {31, 31, 31},
};

void emb_import_defaults(EmbImportOpts *o) {
    memset(o, 0, sizeof *o);
    o->fit = EMB_FIT_FILL;
    o->pal = EMB_PAL_NEW;
    o->colors = 15;
    o->dither = EMB_DITHER_NONE;
    o->damt = 60;
    o->bg = EMB_BG_KEEP;
    o->tol = 12;
    o->alpha = 128;
}

/* ---- the source and its levels ----------------------------------------------------------------------------------- */

int emb_src_init(EmbSrc *s, const uint8_t *rgba, int w, int h) {
    int L, i, j;
    memset(s, 0, sizeof *s);
    if (!rgba || w <= 0 || h <= 0 || (size_t)w * h > (size_t)1 << 26)
        return -1;
    s->w = s->lw[0] = w;
    s->h = s->lh[0] = h;
    s->lvl[0] = malloc((size_t)w * h * 4);
    if (!s->lvl[0])
        return -1;
    for (i = 0; i < w * h; i++) {   /* premultiplied, so a level's average keeps no colour of what is clear */
        const uint8_t *p = rgba + (size_t)i * 4;
        uint8_t *q = s->lvl[0] + (size_t)i * 4;
        q[0] = (uint8_t)((p[0] * p[3] + 127) / 255);
        q[1] = (uint8_t)((p[1] * p[3] + 127) / 255);
        q[2] = (uint8_t)((p[2] * p[3] + 127) / 255);
        q[3] = p[3];
    }
    s->levels = 1;
    for (L = 1; L < EMB_SRC_LEVELS && (s->lw[L - 1] > 1 || s->lh[L - 1] > 1); L++) {
        int pw = s->lw[L - 1], ph = s->lh[L - 1], nw = (pw + 1) / 2, nh = (ph + 1) / 2;
        const uint8_t *src = s->lvl[L - 1];
        uint8_t *dst = malloc((size_t)nw * nh * 4);
        if (!dst)
            break;
        for (j = 0; j < nh; j++)
            for (i = 0; i < nw; i++) {
                int x0 = 2 * i, y0 = 2 * j, x1 = x0 + 1 < pw ? x0 + 1 : x0, y1 = y0 + 1 < ph ? y0 + 1 : y0, c;
                for (c = 0; c < 4; c++)
                    dst[((size_t)j * nw + i) * 4 + c] =
                        (uint8_t)((src[((size_t)y0 * pw + x0) * 4 + c] + src[((size_t)y0 * pw + x1) * 4 + c] +
                                   src[((size_t)y1 * pw + x0) * 4 + c] + src[((size_t)y1 * pw + x1) * 4 + c] + 2) / 4);
            }
        s->lvl[L] = dst;
        s->lw[L] = nw;
        s->lh[L] = nh;
        s->levels = L + 1;
    }
    return 0;
}

void emb_src_free(EmbSrc *s) {
    int L;
    for (L = 0; L < EMB_SRC_LEVELS; L++)
        free(s->lvl[L]);
    memset(s, 0, sizeof *s);
}

void emb_framing_reset(const EmbSrc *s, EmbFraming *f) {
    f->zoom = 1;
    f->cx = s->w / 2.0;
    f->cy = s->h / 2.0;
}

void emb_frame_size(const EmbSrc *s, const EmbFraming *f, int fit, double *sw, double *sh) {
    double z = f->zoom > 0 ? f->zoom : 1;
    if (fit == EMB_FIT_STRETCH) {
        *sw = s->w / z;
        *sh = s->h / z;
    } else {
        double m = fit == EMB_FIT_FILL ? (s->w < s->h ? s->w : s->h) : (s->w > s->h ? s->w : s->h);
        *sw = *sh = m / z;
    }
}

/* level L at (x, y) in level-0 pixels, bilinear (edges repeated), premultiplied */
static void bilinear(const EmbSrc *s, int L, double x, double y, double out[4]) {
    int w = s->lw[L], h = s->lh[L], x0, y0, x1, y1, c;
    double fx, fy;
    const uint8_t *p = s->lvl[L];
    x = x * w / s->w - 0.5;
    y = y * h / s->h - 0.5;
    x0 = (int)floor(x);
    y0 = (int)floor(y);
    fx = x - x0;
    fy = y - y0;
    x1 = CLAMP(x0 + 1, 0, w - 1);
    y1 = CLAMP(y0 + 1, 0, h - 1);
    x0 = CLAMP(x0, 0, w - 1);
    y0 = CLAMP(y0, 0, h - 1);
    for (c = 0; c < 4; c++) {
        double a = p[((size_t)y0 * w + x0) * 4 + c], b = p[((size_t)y0 * w + x1) * 4 + c];
        double d = p[((size_t)y1 * w + x0) * 4 + c], e = p[((size_t)y1 * w + x1) * 4 + c];
        out[c] = (a + (b - a) * fx) * (1 - fy) + (d + (e - d) * fx) * fy;
    }
}

void emb_frame(const EmbSrc *s, const EmbFraming *f, int fit, int smooth, int size, uint8_t *out) {
    double sw, sh, step_x, step_y, x0, y0, lod = 0;
    int i, j, L0 = 0;
    emb_frame_size(s, f, fit, &sw, &sh);
    step_x = sw / size;
    step_y = sh / size;
    x0 = f->cx - sw / 2;
    y0 = f->cy - sh / 2;
    if (smooth) {   /* the level whose texels are the size of an output pixel, and the next, mixed */
        double fp = step_x > step_y ? step_x : step_y;
        lod = fp > 1 ? log2(fp) : 0;
        if (lod > s->levels - 1)
            lod = s->levels - 1;
        L0 = (int)floor(lod);
        lod -= L0;
    }
    for (j = 0; j < size; j++)
        for (i = 0; i < size; i++) {
            double x = x0 + (i + 0.5) * step_x, y = y0 + (j + 0.5) * step_y, v[4], v2[4];
            uint8_t *o = out + ((size_t)j * size + i) * 4;
            int c;
            if (x < 0 || y < 0 || x >= s->w || y >= s->h) {
                o[0] = o[1] = o[2] = o[3] = 0;
                continue;
            }
            if (!smooth) {
                const uint8_t *p = s->lvl[0] + ((size_t)(int)y * s->w + (int)x) * 4;
                for (c = 0; c < 4; c++)
                    v[c] = p[c];
            } else {
                bilinear(s, L0, x, y, v);
                if (lod > 0 && L0 + 1 < s->levels) {
                    bilinear(s, L0 + 1, x, y, v2);
                    for (c = 0; c < 4; c++)
                        v[c] += (v2[c] - v[c]) * lod;
                }
            }
            if (v[3] < 0.5) {
                o[0] = o[1] = o[2] = o[3] = 0;
                continue;
            }
            for (c = 0; c < 3; c++)
                o[c] = (uint8_t)CLAMP((int)(v[c] * 255 / v[3] + 0.5), 0, 255);
            o[3] = (uint8_t)CLAMP((int)(v[3] + 0.5), 0, 255);
        }
}

/* ---- colour ------------------------------------------------------------------------------------------------------ */

static float lin_tab[256];
static int lin_ready;

static void lin_init(void) {
    int i;
    for (i = 0; i < 256; i++) {
        double c = i / 255.0;
        lin_tab[i] = (float)(c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4));
    }
    lin_ready = 1;
}

static int round_byte(double v) { return CLAMP((int)floor(v + 0.5), 0, 255); }

static void oklab(double r, double g, double b, float out[3]) {
    double l, m, s;
    r = lin_tab[round_byte(r)];
    g = lin_tab[round_byte(g)];
    b = lin_tab[round_byte(b)];
    l = cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    m = cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    s = cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    out[0] = (float)(0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s);
    out[1] = (float)(1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s);
    out[2] = (float)(0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s);
}

static int to5(double v) {
    v = CLAMP(v, 0.0, 1.0);
    v = v <= 0.0031308 ? 12.92 * v : 1.055 * pow(v, 1 / 2.4) - 0.055;
    return CLAMP((int)floor(v * 31 + 0.5), 0, 31);
}

static void oklab_to_rgb5(double L, double a, double b, uint8_t out[3]) {
    double l = L + 0.3963377774 * a + 0.2158037573 * b, m = L - 0.1055613458 * a - 0.0638541728 * b,
           s = L - 0.0894841775 * a - 1.2914855480 * b;
    l = l * l * l;
    m = m * m * m;
    s = s * s * s;
    out[0] = (uint8_t)to5(4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s);
    out[1] = (uint8_t)to5(-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s);
    out[2] = (uint8_t)to5(-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s);
}

static int c8(int v) { return v << 3 | v >> 2; }   /* 5 bits to 8 */

/* mulberry32, as the browser editor's (a fixed seed: a given image always converts the same) */
static double mulberry(uint32_t *a) {
    uint32_t t;
    *a += 0x6D2B79F5u;
    t = (*a ^ *a >> 15) * (1u | *a);
    t = (t + (t ^ t >> 7) * (61u | t)) ^ t;
    return (double)(t ^ t >> 14) / 4294967296.0;
}

/* k-means in OKLab over n points (k-means++ start) */
static void kmeans(const float *pts, int n, int k, float *cen) {
    uint32_t seed = 94182;
    float *d2 = malloc(sizeof(float) * n);
    uint8_t *asg = calloc(n, 1);
    double acc[15 * 4];
    int c, i, it, pick;
    if (!d2 || !asg) {
        free(d2);
        free(asg);
        for (c = 0; c < k; c++)
            memcpy(cen + c * 3, pts, sizeof(float) * 3);
        return;
    }
    for (i = 0; i < n; i++)
        d2[i] = INFINITY;
    pick = (int)floor(mulberry(&seed) * n);
    for (c = 0; c < k; c++) {
        double sum = 0, r;
        memcpy(cen + c * 3, pts + pick * 3, sizeof(float) * 3);
        for (i = 0; i < n; i++) {
            float a = pts[i * 3] - cen[c * 3], b = pts[i * 3 + 1] - cen[c * 3 + 1], e = pts[i * 3 + 2] - cen[c * 3 + 2];
            float d = a * a + b * b + e * e;
            if (d < d2[i])
                d2[i] = d;
            sum += d2[i];
        }
        r = mulberry(&seed) * sum;
        pick = n - 1;
        for (i = 0; i < n; i++) {
            r -= d2[i];
            if (r <= 0) {
                pick = i;
                break;
            }
        }
    }
    for (it = 0; it < 24; it++) {
        int far = 0, moved = 0;
        float far_d = -1;
        memset(acc, 0, sizeof acc);
        for (i = 0; i < n; i++) {
            int best = 0;
            float bd = INFINITY;
            for (c = 0; c < k; c++) {
                float a = pts[i * 3] - cen[c * 3], b = pts[i * 3 + 1] - cen[c * 3 + 1], e = pts[i * 3 + 2] - cen[c * 3 + 2];
                float d = a * a + b * b + e * e;
                if (d < bd) {
                    bd = d;
                    best = c;
                }
            }
            if (asg[i] != best) {
                asg[i] = (uint8_t)best;
                moved = 1;
            }
            if (bd > far_d) {
                far_d = bd;
                far = i;
            }
            acc[best * 4] += pts[i * 3];
            acc[best * 4 + 1] += pts[i * 3 + 1];
            acc[best * 4 + 2] += pts[i * 3 + 2];
            acc[best * 4 + 3] += 1;
        }
        for (c = 0; c < k; c++) {
            double w = acc[c * 4 + 3];
            if (w > 0) {
                cen[c * 3] = (float)(acc[c * 4] / w);
                cen[c * 3 + 1] = (float)(acc[c * 4 + 1] / w);
                cen[c * 3 + 2] = (float)(acc[c * 4 + 2] / w);
            } else {
                memcpy(cen + c * 3, pts + far * 3, sizeof(float) * 3);
                moved = 1;
            }
        }
        if (!moved && it > 0)
            break;
    }
    free(d2);
    free(asg);
}

/* ---- an image to an emblem --------------------------------------------------------------------------------------- */

/* a sample the background key takes: less opaque than the cut, or within the tolerance of the key */
static int near_key(const uint8_t *p, int alpha, int kr, int kg, int kb, double lim) {
    double dr = p[0] - kr, dg = p[1] - kg, db = p[2] - kb;
    return p[3] < alpha || dr * dr + dg * dg + db * db <= lim;
}

/* the framed source at 64 x 64 as float RGBA (impSample): smooth scaling averages an 8 x 8 supersample a cell, the
 * background key cut there first (and grown by one sample) so an edge cell keeps no fringe of it; pixel scaling keys
 * the 64 x 64 samples themselves */
static int sample(const EmbSrc *s, const EmbFraming *f, const EmbImportOpts *o, const int *key, float *out, EmbResult *r) {
    int K = o->pixel ? 1 : 8, n = EMB_W * K, T = n * n, i, x, y, have_key = 0, kr = 0, kg = 0, kb = 0;
    uint8_t *d = malloc((size_t)T * 4), *cut = NULL;
    if (!d)
        return -1;
    emb_frame(s, f, o->fit, K > 1, n, d);
    if (key) {
        have_key = 1;
        kr = key[0];
        kg = key[1];
        kb = key[2];
    } else if (d[3] >= o->alpha) {   /* automatic: the top left sample, when it is opaque */
        have_key = 1;
        kr = d[0];
        kg = d[1];
        kb = d[2];
    }
    r->key_set = have_key;
    r->key[0] = kr;
    r->key[1] = kg;
    r->key[2] = kb;
    if (o->bg != EMB_BG_KEEP && have_key && (cut = calloc(T, 1)) != NULL) {
        double lim = (o->tol * 2.2) * (o->tol * 2.2) + 1;
#define NEAR(i) near_key(d + (size_t)(i) * 4, o->alpha, kr, kg, kb, lim)
        if (o->bg == EMB_BG_ALL) {
            for (i = 0; i < T; i++)
                if (NEAR(i))
                    cut[i] = 1;
        } else {   /* EDGES: what is near the key and joined to the frame's edge */
            int *st = malloc(sizeof(int) * T), sp = 0;
            if (st) {
#define PUSH(j) do { int j_ = (j); if (!cut[j_] && NEAR(j_)) { cut[j_] = 1; st[sp++] = j_; } } while (0)
                for (i = 0; i < n; i++) {
                    PUSH(i);
                    PUSH(T - n + i);
                    PUSH(i * n);
                    PUSH(i * n + n - 1);
                }
                while (sp) {
                    int j = st[--sp], jx = j % n;
                    if (jx > 0)
                        PUSH(j - 1);
                    if (jx < n - 1)
                        PUSH(j + 1);
                    if (j >= n)
                        PUSH(j - n);
                    if (j < T - n)
                        PUSH(j + n);
                }
#undef PUSH
                free(st);
            }
        }
#undef NEAR
        for (i = 0; i < T; i++) {
            if (!cut[i])
                continue;
            d[i * 4 + 3] = 0;
            if (K > 1) {
                int ix = i % n;
                if (ix > 0 && !cut[i - 1])
                    d[(i - 1) * 4 + 3] = 0;
                if (ix < n - 1 && !cut[i + 1])
                    d[(i + 1) * 4 + 3] = 0;
                if (i >= n && !cut[i - n])
                    d[(i - n) * 4 + 3] = 0;
                if (i < T - n && !cut[i + n])
                    d[(i + n) * 4 + 3] = 0;
            }
        }
        free(cut);
    }
    for (y = 0; y < EMB_W; y++)
        for (x = 0; x < EMB_W; x++) {
            double sr = 0, sg = 0, sb = 0, sa = 0;
            int jj, ii;
            float *q = out + (x + y * EMB_W) * 4;
            for (jj = 0; jj < K; jj++)
                for (ii = 0; ii < K; ii++) {
                    const uint8_t *p = d + (((size_t)(y * K + jj) * n) + x * K + ii) * 4;
                    double al = p[3];
                    sr += p[0] * al;
                    sg += p[1] * al;
                    sb += p[2] * al;
                    sa += al;
                }
            q[0] = q[1] = q[2] = 0;
            if (sa > 0) {
                q[0] = (float)(sr / sa);
                q[1] = (float)(sg / sa);
                q[2] = (float)(sb / sa);
            }
            q[3] = (float)(sa / (K * K));
        }
    free(d);
    return 0;
}

static int five(float v) { return (int)floor(v / 255 * 31 + 0.5); }   /* 8 bits to 5, rounded */

static double lum(const uint8_t c[3]) { return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]; }

void emb_convert(const EmbSrc *s, const EmbFraming *f, const EmbImportOpts *o, const int *key, const uint8_t cur[16][3],
                 EmbResult *r) {
    static const int bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    float *src = malloc(sizeof(float) * EMB_N * 4), *rgb = malloc(sizeof(float) * EMB_N * 3);
    float *work = malloc(sizeof(float) * EMB_N * 3), pl[15][3];
    uint8_t clear[EMB_N], cols[15][3], p8[15][3], used[16];
    int i, x, y, c, ncols = 0, nopaque = 0, k;
    double cf, sat, bri, amt;
    memset(r, 0, sizeof *r);
    memcpy(r->pal, cur, sizeof r->pal);
    if (!lin_ready)
        lin_init();
    if (!src || !rgb || !work || sample(s, f, o, key, src, r)) {
        free(src);
        free(rgb);
        free(work);
        return;
    }
    for (i = 0; i < EMB_N; i++)
        clear[i] = src[i * 4 + 3] < o->alpha;
    /* tone */
    cf = ((100 + o->con) / 100.0) * ((100 + o->con) / 100.0);
    sat = (100 + o->sat) / 100.0;
    bri = o->bri * 1.27;
    for (i = 0; i < EMB_N; i++) {
        double rr = (src[i * 4] - 128) * cf + 128 + bri, gg = (src[i * 4 + 1] - 128) * cf + 128 + bri;
        double bb = (src[i * 4 + 2] - 128) * cf + 128 + bri, l = 0.299 * rr + 0.587 * gg + 0.114 * bb;
        rgb[i * 3] = (float)CLAMP(l + (rr - l) * sat, 0.0, 255.0);
        rgb[i * 3 + 1] = (float)CLAMP(l + (gg - l) * sat, 0.0, 255.0);
        rgb[i * 3 + 2] = (float)CLAMP(l + (bb - l) * sat, 0.0, 255.0);
    }
    if (o->sharp) {
        double a = o->sharp / 100.0 * 1.5;
        memcpy(work, rgb, sizeof(float) * EMB_N * 3);
        for (y = 0; y < EMB_W; y++)
            for (x = 0; x < EMB_W; x++) {
                int ii = x + y * EMB_W, jy, jx;
                if (clear[ii])
                    continue;
                for (c = 0; c < 3; c++) {
                    double sum = 0;
                    int cnt = 0;
                    for (jy = -1; jy <= 1; jy++)
                        for (jx = -1; jx <= 1; jx++) {
                            int xx = x + jx, yy = y + jy;
                            if (xx < 0 || yy < 0 || xx >= EMB_W || yy >= EMB_W || clear[xx + yy * EMB_W])
                                continue;
                            sum += work[(xx + yy * EMB_W) * 3 + c];
                            cnt++;
                        }
                    rgb[ii * 3 + c] = (float)CLAMP(work[ii * 3 + c] + a * (work[ii * 3 + c] - sum / cnt), 0.0, 255.0);
                }
            }
    }
    for (i = 0; i < EMB_N; i++)
        nopaque += !clear[i];
    /* the palette: colours for entries 1.. */
    if (o->pal == EMB_PAL_CURRENT) {
        for (c = 0; c < 15; c++)
            memcpy(cols[c], cur[c + 1], 3);
        ncols = 15;
    } else if (o->pal == EMB_PAL_DEFAULT) {
        for (c = 0; c < 15; c++)
            memcpy(cols[c], emb_default_palette[c + 1], 3);
        ncols = 15;
        for (c = 1; c < 16; c++)
            memcpy(r->pal[c], emb_default_palette[c], 3);
    } else if (nopaque) {
        int want = CLAMP(o->colors, 1, 15), nuniq = 0;
        uint16_t uniq[16];
        for (i = 0; i < EMB_N && nuniq <= want; i++) {   /* few enough colours: those, in order of appearance */
            uint16_t kq;
            int j;
            if (clear[i])
                continue;
            kq = (uint16_t)(five(rgb[i * 3]) << 10 | five(rgb[i * 3 + 1]) << 5 | five(rgb[i * 3 + 2]));
            for (j = 0; j < nuniq && uniq[j] != kq; j++)
                ;
            if (j == nuniq)
                uniq[nuniq++] = kq;
        }
        if (nuniq <= want) {
            for (c = 0; c < nuniq; c++) {
                cols[c][0] = (uint8_t)(uniq[c] >> 10);
                cols[c][1] = (uint8_t)(uniq[c] >> 5 & 31);
                cols[c][2] = (uint8_t)(uniq[c] & 31);
            }
            ncols = nuniq;
        } else {
            float *pts = malloc(sizeof(float) * 3 * nopaque), cen[15 * 3];
            if (pts) {
                for (i = 0, k = 0; i < EMB_N; i++)
                    if (!clear[i])
                        oklab(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2], pts + 3 * k++);
                kmeans(pts, nopaque, want, cen);
                for (c = 0; c < want; c++) {
                    uint8_t v[3];
                    int j;
                    oklab_to_rgb5(cen[c * 3], cen[c * 3 + 1], cen[c * 3 + 2], v);
                    for (j = 0; j < ncols && memcmp(cols[j], v, 3) != 0; j++)
                        ;
                    if (j == ncols)
                        memcpy(cols[ncols++], v, 3);
                }
                free(pts);
            }
        }
        for (i = 1; i < ncols; i++) {   /* darkest first (a stable insertion sort, as the browser's sort) */
            uint8_t t[3];
            int j = i;
            memcpy(t, cols[i], 3);
            while (j > 0 && lum(cols[j - 1]) > lum(t)) {
                memcpy(cols[j], cols[j - 1], 3);
                j--;
            }
            memcpy(cols[j], t, 3);
        }
        for (c = 0; c < ncols; c++)
            memcpy(r->pal[c + 1], cols[c], 3);
    }
    /* each pixel to its nearest colour, dithered */
    for (c = 0; c < ncols; c++) {
        p8[c][0] = (uint8_t)c8(cols[c][0]);
        p8[c][1] = (uint8_t)c8(cols[c][1]);
        p8[c][2] = (uint8_t)c8(cols[c][2]);
        oklab(p8[c][0], p8[c][1], p8[c][2], pl[c]);
    }
    memcpy(work, rgb, sizeof(float) * EMB_N * 3);
    amt = o->damt / 100.0;
    if (ncols)
        for (y = 0; y < EMB_W; y++)
            for (x = 0; x < EMB_W; x++) {
                int ii = x + y * EMB_W, best = 0;
                double rr = work[ii * 3], gg = work[ii * 3 + 1], bb = work[ii * 3 + 2];
                float t[3], bd = INFINITY;
                if (clear[ii])
                    continue;
                if (o->dither == EMB_DITHER_PATTERN) {
                    double dd = (bayer[(x & 3) + (y & 3) * 4] - 7.5) / 16 * 72 * amt;
                    rr += dd;
                    gg += dd;
                    bb += dd;
                }
                rr = CLAMP(rr, 0.0, 255.0);
                gg = CLAMP(gg, 0.0, 255.0);
                bb = CLAMP(bb, 0.0, 255.0);
                oklab(rr, gg, bb, t);
                for (c = 0; c < ncols; c++) {
                    float a = t[0] - pl[c][0], b = t[1] - pl[c][1], e = t[2] - pl[c][2], d = a * a + b * b + e * e;
                    if (d < bd) {
                        bd = d;
                        best = c;
                    }
                }
                r->pix[ii] = (uint8_t)(best + 1);
                if (o->dither == EMB_DITHER_DIFFUSE) {
                    double er = (rr - p8[best][0]) * amt, eg = (gg - p8[best][1]) * amt, eb = (bb - p8[best][2]) * amt;
#define SPREAD(j, w) do { int j_ = (j); work[j_ * 3] += (float)(er * (w)); work[j_ * 3 + 1] += (float)(eg * (w)); \
                          work[j_ * 3 + 2] += (float)(eb * (w)); } while (0)
                    if (x < EMB_W - 1)
                        SPREAD(ii + 1, 7.0 / 16);
                    if (y < EMB_W - 1) {
                        if (x > 0)
                            SPREAD(ii + EMB_W - 1, 3.0 / 16);
                        SPREAD(ii + EMB_W, 5.0 / 16);
                        if (x < EMB_W - 1)
                            SPREAD(ii + EMB_W + 1, 1.0 / 16);
                    }
#undef SPREAD
                }
            }
    memset(used, 0, sizeof used);
    for (i = 0; i < EMB_N; i++)
        used[r->pix[i]] = 1;
    for (c = 1; c < 16; c++)
        r->colors += used[c];
    r->has_clear = nopaque < EMB_N;
    free(src);
    free(rgb);
    free(work);
}
