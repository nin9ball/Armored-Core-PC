/* The emblem tools' image conversion (host/emblem/emblem_convert.c, docs/EMBLEM_TOOLS.md): an image to a 64 x 64 emblem
 * of fifteen colours and clear, for the image import. Pure: no game memory, no files, no drawing, so
 * tests/emblem_convert_test.c runs it alone.
 *
 * The conversion is the standalone browser editor's (its "image import"):
 * the source framed (fill, whole or stretch, moved and zoomed), sampled 8 x 8 a cell (smooth) or once (pixel), the
 * background keyed out before the box filter, brightness / contrast / saturation / sharpen, a palette (k-means in OKLab
 * from a fixed seed, the editor's current palette, or the game's default), then each pixel to its nearest colour in OKLab,
 * with Floyd-Steinberg error diffusion or a 4 x 4 Bayer pattern. */
#ifndef HOST_EMBLEM_CONVERT_H
#define HOST_EMBLEM_CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define EMB_W 64
#define EMB_N (EMB_W * EMB_W)

/* ---- an image to an emblem --------------------------------------------------------------------------------------- */

/* the source: premultiplied RGBA levels, each half the one before (level 0 the image itself), for smooth sampling */
#define EMB_SRC_LEVELS 14
typedef struct EmbSrc {
    int w, h, levels;
    int lw[EMB_SRC_LEVELS], lh[EMB_SRC_LEVELS];
    uint8_t *lvl[EMB_SRC_LEVELS];
} EmbSrc;
int emb_src_init(EmbSrc *s, const uint8_t *rgba, int w, int h);   /* 0 on success (rgba: straight RGBA rows) */
void emb_src_free(EmbSrc *s);

/* the frame: the source point at its middle and the zoom (1: the fit's own size) */
typedef struct EmbFraming { double zoom, cx, cy; } EmbFraming;
enum { EMB_FIT_FILL, EMB_FIT_WHOLE, EMB_FIT_STRETCH };
void emb_framing_reset(const EmbSrc *s, EmbFraming *f);
void emb_frame_size(const EmbSrc *s, const EmbFraming *f, int fit, double *sw, double *sh);   /* source pixels across */
/* the framed source at size x size, straight RGBA (clear outside the source) */
void emb_frame(const EmbSrc *s, const EmbFraming *f, int fit, int smooth, int size, uint8_t *out);

enum { EMB_PAL_NEW, EMB_PAL_CURRENT, EMB_PAL_DEFAULT };
enum { EMB_DITHER_NONE, EMB_DITHER_DIFFUSE, EMB_DITHER_PATTERN };
enum { EMB_BG_KEEP, EMB_BG_EDGES, EMB_BG_ALL };
typedef struct EmbImportOpts {
    int fit;                  /* EMB_FIT_* */
    int pixel;                /* scaling: 0 smooth, 1 pixel (nearest) */
    int pal;                  /* EMB_PAL_* */
    int colors;               /* 1-15 (a new palette's) */
    int dither, damt;         /* EMB_DITHER_*, its amount 0-100 */
    int bg, tol;              /* EMB_BG_*, the key's tolerance 0-100 */
    int alpha;                /* 1-255: less opaque is clear */
    int bri, con, sat;        /* -100..100 */
    int sharp;                /* 0-100 */
} EmbImportOpts;
void emb_import_defaults(EmbImportOpts *o);   /* fill, smooth, new, 15, no dither (60), keep (12), 128, 0, 0, 0, 0 */

/* the result: indices (0 clear) and sixteen 5-bit colours (entry 0 unused) */
typedef struct EmbResult {
    uint8_t pix[EMB_N];
    uint8_t pal[16][3];
    int colors;               /* distinct entries the picture uses */
    int has_clear;
    int key[3], key_set;      /* the background key used (picked, or the top-left sample) */
} EmbResult;
/* key: a picked background colour (8-bit RGB) or NULL (automatic); cur: the editor's palette (5-bit) */
void emb_convert(const EmbSrc *s, const EmbFraming *f, const EmbImportOpts *o, const int *key, const uint8_t cur[16][3],
                 EmbResult *r);
extern const uint8_t emb_default_palette[16][3];   /* the game's sixteen paint colours (0 clear, 13 black) */

#endif /* HOST_EMBLEM_CONVERT_H */
