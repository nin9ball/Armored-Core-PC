/* The emblem tools' mirror (docs/EMBLEM_TOOLS.md, host/emblem/emblem_mirror.c): the hooks that
 * games/ac1/src/fdat201/fdat201.c calls, where the paint tools plot. Included by the unit's staged C: plain C types only. */
#ifndef HOST_EMBLEM_MIRROR_H
#define HOST_EMBLEM_MIRROR_H

/* func_8006C408 or func_8006C324 plotted (x, y) of the picture at PlayStation address `image` in palette entry
 * `colour`: its mirror images are plotted too (not inside a fill) */
void port_emblem_mirror_plot(unsigned int image, int colour, int x, int y);
/* func_8006F220 (the paint fill): `when` 0 at its start (no mirrored plots inside a fill); 1 at its end, which returns
 * how many mirrored seeds of (x, y) the fill must run again from (mx, my; none inside such a run); 2 after those runs */
int port_emblem_mirror_fill(int when, int x, int y, short *mx, short *my);
/* func_8007053C drew a preview cell (x, y) in `colour` (a CVECTOR): in FULL VIEW, and on the canvas when zoom */
void port_emblem_mirror_brush(int x, int y, const void *colour, int zoom);

#endif /* HOST_EMBLEM_MIRROR_H */
