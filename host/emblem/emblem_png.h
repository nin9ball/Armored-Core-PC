/* The emblem tools' emblem as a PNG file (host/emblem/emblem_png.c, docs/EMBLEM_TOOLS.md "Saved emblems"): the editor's
 * picture (64 x 64, 4 bits a pixel, even x in the low nibble: 0x800 bytes) and its sixteen colours (5 bits a channel,
 * 0-31, as the editor keeps them) as an indexed PNG with entry 0 clear, which any picture viewer shows and which reads
 * back exactly. Pure: no files, so tests/emblem_png_test.c runs it alone. */
#ifndef HOST_EMBLEM_PNG_H
#define HOST_EMBLEM_PNG_H

#include <stddef.h>
#include <stdint.h>

#define EMB_PNG_MAX 2400   /* an encoded emblem's bytes, at most (stored deflate: about 2270) */

/* the bytes written to out (at most `max`), 0 when it is too small */
size_t emb_png_encode(const uint8_t image[0x800], const uint8_t pal[16][3], uint8_t *out, size_t max);
/* an emblem PNG read back: 64 x 64, indexed (4 or 8 bits, indices below 16), not interlaced, its zlib stream in stored
 * blocks (as emb_png_encode writes it). 0 on success; -1 not such a PNG; -2 compressed (another program saved it:
 * read it as a picture and emb_png_from_rgba) */
int emb_png_decode(const uint8_t *png, size_t n, uint8_t image[0x800], uint8_t pal[16][3]);
/* a 64 x 64 RGBA picture as an emblem: alpha below 128 clear (entry 0), the colours (to 5 bits) in the order they first
 * appear, top to bottom. -1 with more than fifteen */
int emb_png_from_rgba(const uint8_t *rgba, uint8_t image[0x800], uint8_t pal[16][3]);
/* two emblems the same as the editor shows them: the picture, and the colours of entries 1-15 */
int emb_png_same(const uint8_t a_image[0x800], const uint8_t a_pal[16][3], const uint8_t b_image[0x800],
                 const uint8_t b_pal[16][3]);

#endif /* HOST_EMBLEM_PNG_H */
