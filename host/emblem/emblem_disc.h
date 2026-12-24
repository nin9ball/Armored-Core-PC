/* The emblem tools' disc emblems (host/emblem/emblem_disc.c, docs/EMBLEM_TOOLS.md): the emblems of the disc's archives read
 * from their bytes, as the game would load them, for the extra sample pages. Pure: no game memory, no files, so
 * tests/emblem_disc_test.c runs it alone. */
#ifndef HOST_EMBLEM_DISC_H
#define HOST_EMBLEM_DISC_H

#include <stddef.h>
#include <stdint.h>

/* one emblem as the game keeps it in VRAM: a CLUT line (BGR555) and 64 x 64 4-bit texels (16 halfwords a row) */
typedef struct EmbCell { uint16_t pal[16]; uint16_t img[1024]; } EmbCell;
/* entry i of a ".T" archive (u16 count, u16 sector[count + 1], 0x800-byte sectors): 0 on success */
int emb_t_entry(const uint8_t *t, size_t n, int i, const uint8_t **p, size_t *len);
/* a sheet of sixteen (MENU_TIM.T entries 8-10: a 256 x 256 4-bit TIM at (960, 0) and sixteen CLUT lines at (336, 240)),
 * read as the game loads it: the number of cells with a palette */
int emb_sheet_cells(const uint8_t *entry, size_t len, EmbCell cells[16]);
/* the mission opponents' emblems in RTIM.T (TIMs for (560, 384, 16, 64), CLUT at (256, 511)), each picture once and
 * none of `skip` (n of them): how many, at most `max` */
int emb_scan_opponents(const uint8_t *rtim, size_t n, const EmbCell *skip, int nskip, EmbCell *out, int max);
/* a disc emblem as the editor takes it (entry 0 clear, 1-15 colours): texels of an entry whose colour is 0x0000 (clear on
 * the console, so the picture showed through there) become 0; a colour 0 that is a real colour (one mission emblem's is)
 * takes such an entry's place when there is one (the two swapped), else an entry the picture does not use, else the two
 * closest colours share one. 0 unchanged, 1 changed, 2 colours merged */
int emb_fold_colour0(EmbCell *c);
/* the same for an editor picture loaded from a sheet (64 x 64, 4 bits, even x low) and its CLUT line: texels of entries
 * 1-15 whose colour is 0x0000 become 0. The number of texels changed */
int emb_clear_transparent(uint8_t *image, const uint16_t pal[16]);

#endif /* HOST_EMBLEM_DISC_H */
