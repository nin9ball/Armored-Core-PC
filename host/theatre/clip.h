#ifndef HOST_THEATRE_CLIP_H
#define HOST_THEATRE_CLIP_H

#include <stdint.h>

/* Writes an MP4 through an ffmpeg program: pictures go to it as they are drawn, the sound from a WAV file. */

#define CLIP_FPS  60
#define CLIP_RATE 44100

typedef struct Clip Clip;

/* 1 when the program answers to -version. */
int Clip_Available(const char *ffmpeg);
/* The sound (stereo, 44100 Hz) is written first; NULL when it cannot start. */
Clip *Clip_Open(const char *ffmpeg, const char *path, int w, int h, const int16_t *pcm, int64_t frames);
int Clip_Picture(Clip *c, const uint32_t *xrgb);
/* Waits for the program to finish; 1 when the file is whole. A failed or cancelled clip is removed. */
int Clip_Close(Clip *c, int cancel);

#endif /* HOST_THEATRE_CLIP_H */
