#ifndef HOST_SHOT_H
#define HOST_SHOT_H

#include <stdint.h>

void Host_SaveShot(const char *dir, const char *tag);
int Host_WritePng(const char *path, const uint8_t *rgb, int w, int h); /* 0 = written */

#endif /* HOST_SHOT_H */
