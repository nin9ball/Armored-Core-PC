#ifndef HOST_THEATRE_SKIN_H
#define HOST_THEATRE_SKIN_H

#include <stdint.h>

#include "host/theatre/theatre.h"

/* Draws theatre mode's bar, questions and list with the game's own interface pieces, read from its disc files. */

/* How many pixels a texel of them takes in a picture h pixels high (1 at 480, 3 at 1440). */
int TheatreSkin_Scale(int h);
/* argb: px is a transparent layer (alpha in the top byte), else the picture itself. */
void TheatreSkin_Render(uint32_t *px, int w, int h, const TheatreView *v, int argb);
/* A 240-line picture twice as large, so the pieces fit; NULL when it is large enough or nothing is shown. */
uint32_t *TheatreSkin_Enlarge(const uint32_t *px, int *w, int *h);

#endif /* HOST_THEATRE_SKIN_H */
