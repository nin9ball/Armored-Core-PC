/* The emblem tools' history (host/emblem/emblem_history.c, docs/EMBLEM_TOOLS.md): snapshots of the emblem's picture and
 * palette, one a step, kept in the port's memory. The container is plain C on its own (tests/emblem_history_test.c). */
#ifndef HOST_EMBLEM_HISTORY_H
#define HOST_EMBLEM_HISTORY_H

#include <stdint.h>

#define EMB_IMAGE_BYTES 0x800   /* 64 x 64, 4 bits a pixel */

typedef struct EmbSnap {
    uint8_t image[EMB_IMAGE_BYTES];
    uint8_t rgb[16][3];         /* the palette's 16 entries, 8 bits a channel as D_8017E5D8 holds them */
} EmbSnap;

typedef struct EmbHistory {
    EmbSnap **s;                /* the steps, oldest first */
    int n, cur, cap;            /* steps kept, the one shown, room */
    int max;                    /* the most kept: the oldest go past it (0: no limit) */
} EmbHistory;

void emh_reset(EmbHistory *h, const EmbSnap *base);   /* one step: base */
void emh_push(EmbHistory *h, const EmbSnap *s);       /* a step after the current one; the steps redo had are gone */
const EmbSnap *emh_undo(EmbHistory *h);               /* back a step: the step now current, NULL at the first */
const EmbSnap *emh_redo(EmbHistory *h);               /* forward a step: the step now current, NULL at the last */
const EmbSnap *emh_top(const EmbHistory *h);          /* the current step (NULL before a reset) */
int emh_same(const EmbSnap *a, const EmbSnap *b);
void emh_free(EmbHistory *h);

#endif /* HOST_EMBLEM_HISTORY_H */
