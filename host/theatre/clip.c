#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/theatre/clip.h"

struct Clip {
    SDL_Process *proc;
    SDL_IOStream *in;
    char path[1200];
    char wav[1220];
    size_t bytes; /* one picture */
    int failed;
};

static SDL_Process *start(const char *const *args, int pipe_in) {
    SDL_PropertiesID p = SDL_CreateProperties();
    SDL_Process *proc;

    SDL_SetPointerProperty(p, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetNumberProperty(p, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER,
                          pipe_in ? SDL_PROCESS_STDIO_APP : SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(p, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(p, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    proc = SDL_CreateProcessWithProperties(p);
    SDL_DestroyProperties(p);
    return proc;
}

int Clip_Available(const char *ffmpeg) {
    const char *args[] = { ffmpeg, "-version", NULL };
    SDL_Process *p = start(args, 0);
    int code = -1;

    if (!p) {
        return 0;
    }
    SDL_WaitProcess(p, true, &code);
    SDL_DestroyProcess(p);
    return code == 0;
}

static int write_wav(const char *path, const int16_t *pcm, int64_t frames) {
    uint32_t bytes = (uint32_t)(frames * 4);
    uint32_t h[11] = { 0x46464952u, 36u + bytes, 0x45564157u, 0x20746D66u, 16u, 0x00020001u,
                       CLIP_RATE, CLIP_RATE * 4u, 0x00100004u, 0x61746164u, bytes };
    FILE *fp = fopen(path, "wb");
    int ok;

    if (!fp) {
        return 0;
    }
    ok = fwrite(h, sizeof(h), 1, fp) == 1 && fwrite(pcm, 4, (size_t)frames, fp) == (size_t)frames;
    return (fclose(fp) == 0) && ok;
}

Clip *Clip_Open(const char *ffmpeg, const char *path, int w, int h, const int16_t *pcm, int64_t frames) {
    Clip *c = calloc(1, sizeof(*c));
    char size[32], fps[16], scale[64];
    int k = (1080 + h - 1) / h; /* small pictures are made whole times larger, to 1080 lines or more */
    const char *args[] = { ffmpeg, "-y", "-loglevel", "error", "-f", "rawvideo", "-pixel_format", "bgr0",
                           "-video_size", size, "-framerate", fps, "-i", "pipe:0", "-i", c ? c->wav : "",
                           "-vf", scale, "-c:v", "libx264", "-preset", "veryfast", "-crf", "16",
                           "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-shortest",
                           "-movflags", "+faststart", c ? c->path : "", NULL };

    if (!c || w < 2 || h < 2) {
        free(c);
        return NULL;
    }
    snprintf(c->path, sizeof(c->path), "%s", path);
    snprintf(c->wav, sizeof(c->wav), "%s.wav", path);
    snprintf(size, sizeof(size), "%dx%d", w, h);
    snprintf(fps, sizeof(fps), "%d", CLIP_FPS);
    snprintf(scale, sizeof(scale), "scale=trunc(iw*%d/2)*2:trunc(ih*%d/2)*2:flags=neighbor", k, k);
    c->bytes = (size_t)w * (size_t)h * 4u;
    if (write_wav(c->wav, pcm, frames)) {
        c->proc = start(args, 1);
        c->in = c->proc ? SDL_GetProcessInput(c->proc) : NULL;
    }
    if (!c->in) {
        c->failed = 1;
        Clip_Close(c, 1);
        return NULL;
    }
    return c;
}

int Clip_Picture(Clip *c, const uint32_t *xrgb) {
    size_t done = 0;

    while (!c->failed && done < c->bytes) {
        size_t n = SDL_WriteIO(c->in, (const uint8_t *)xrgb + done, c->bytes - done);
        done += n;
        if (n == 0) {
            if (SDL_GetIOStatus(c->in) != SDL_IO_STATUS_NOT_READY || SDL_WaitProcess(c->proc, false, NULL)) {
                c->failed = 1;
            } else {
                SDL_Delay(1); /* the pipe is full */
            }
        }
    }
    return !c->failed;
}

int Clip_Close(Clip *c, int cancel) {
    int code = -1, ok;

    if (c->in) {
        SDL_CloseIO(c->in);
    }
    if (c->proc) {
        if (cancel) {
            SDL_KillProcess(c->proc, true);
        }
        SDL_WaitProcess(c->proc, true, &code);
        SDL_DestroyProcess(c->proc);
    }
    ok = !cancel && !c->failed && code == 0;
    remove(c->wav);
    if (!ok) {
        remove(c->path);
    }
    free(c);
    return ok;
}
