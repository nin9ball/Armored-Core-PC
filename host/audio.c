#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "backend/psxspu.h"
#include "host/audio.h"
#include "host/music.h"
#include "host/theatre/theatre.h"
#include "psyq/psyq_vblank.h"

#define AUDIO_RATE  44100
#define FRAME_BYTES 4 /* s16 stereo */
#define QUEUE_BYTES (4 * (AUDIO_RATE * 1001 / 60000 + 1) * FRAME_BYTES)

static SDL_AudioStream *g_stream;
static int16_t g_mixbuf[1024 * 2];
static FILE *g_wav;
static uint32_t g_wav_bytes;
static int g_wav_checked;
static int g_master_vol = 100;
static int g_chime_pos = -1;
static const int k_chime_len = (AUDIO_RATE * 24) / 100; /* 240 ms */

void Host_AudioSetMasterVolume(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    g_master_vol = pct;
}

void Host_AudioPlayChime(void) {
    g_chime_pos = 0;
}

static void wav_header(void) {
    uint32_t h[11];
    h[0] = 0x46464952u; /* RIFF */
    h[1] = 36u + g_wav_bytes;
    h[2] = 0x45564157u; /* WAVE */
    h[3] = 0x20746D66u; /* fmt  */
    h[4] = 16u;
    h[5] = 0x00020001u; /* PCM, 2 channels */
    h[6] = AUDIO_RATE;
    h[7] = AUDIO_RATE * FRAME_BYTES;
    h[8] = 0x00100004u; /* block align 4, 16-bit */
    h[9] = 0x61746164u; /* data */
    h[10] = g_wav_bytes;
    fseek(g_wav, 0, SEEK_SET);
    fwrite(h, 4, 11, g_wav);
    fseek(g_wav, 0, SEEK_END);
}

static void render_spu_clocked(int16_t *out, int frames) {
    int done = 0;
    while (done < frames) {
        int to_tick = Snd_SamplesUntilSeqTick();
        int chunk = frames - done;
        if (chunk > to_tick) {
            chunk = to_tick;
        }
        PsxSpu_Render(out + done * 2, chunk);
        Snd_StepSamples(chunk);
        done += chunk;
    }
}

static void render(int frames) {
    render_spu_clocked(g_mixbuf, frames);
    Host_MusicMix(g_mixbuf, frames);
    if (g_chime_pos >= 0) {
        int i;
        for (i = 0; i < frames && g_chime_pos < k_chime_len; i++, g_chime_pos++) {
            int split = (AUDIO_RATE * 9) / 100;
            double freq = (g_chime_pos < split) ? 880.0 : 1320.0;
            int local = (g_chime_pos < split) ? g_chime_pos : (g_chime_pos - split);
            int seg_len = (g_chime_pos < split) ? split : (k_chime_len - split);
            double env = (local < 220) ? ((double)local / 220.0) : (1.0 - (double)(local - 220) / (double)(seg_len - 220));
            int32_t s = (int32_t)(sin(2.0 * 3.141592653589793 * freq * (double)g_chime_pos / (double)AUDIO_RATE) * 4200.0 * env);
            s = (s * g_master_vol) / 100;
            int32_t l = (int32_t)g_mixbuf[i * 2 + 0] + s;
            int32_t r = (int32_t)g_mixbuf[i * 2 + 1] + s;
            if (l > 32767) l = 32767;
            if (l < -32768) l = -32768;
            if (r > 32767) r = 32767;
            if (r < -32768) r = -32768;
            g_mixbuf[i * 2 + 0] = (int16_t)l;
            g_mixbuf[i * 2 + 1] = (int16_t)r;
        }
        if (g_chime_pos >= k_chime_len) {
            g_chime_pos = -1;
        }
    }
    Theatre_Audio(g_mixbuf, frames);
    if (!g_wav_checked) {
        const char *path = getenv("AC_WAV");
        g_wav_checked = 1;
        if (path && path[0] && (g_wav = fopen(path, "wb")) != NULL) {
            wav_header();
            printf("[audio] writing %s\n", path);
            fflush(stdout);
        }
    }
    if (g_wav) {
        fwrite(g_mixbuf, FRAME_BYTES, (size_t)frames, g_wav);
        g_wav_bytes += (uint32_t)(frames * FRAME_BYTES);
    }
}

void Host_AudioOpen(int no_window) {
    SDL_AudioSpec spec;

    if (no_window) {
        return;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        printf("[audio] no audio: %s\n", SDL_GetError());
        fflush(stdout);
        return;
    }
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = AUDIO_RATE;
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!g_stream) {
        printf("[audio] no audio device: %s\n", SDL_GetError());
        fflush(stdout);
        return;
    }
    Host_AudioFeed();
    SDL_ResumeAudioStreamDevice(g_stream);
    printf("[audio] driver %s, device \"%s\", 44100 Hz stereo s16\n",
           SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "unknown",
           SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(g_stream))
               ? SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(g_stream))
               : "default");
    fflush(stdout);
}

void Host_AudioFeed(void) {
    int queued;

    if (!g_stream) {
        /* Headless / no audio device: keep SPU/XA advancing at ~59.94 Hz (735.735 frames/vblank). */
        static int frac;
        int n = 735;
        frac += 735;
        if (frac >= 1000) {
            frac -= 1000;
            n++;
        }
        render(n);
        return;
    }
    queued = SDL_GetAudioStreamQueued(g_stream);
    while (queued >= 0 && queued < QUEUE_BYTES) {
        int n = QUEUE_BYTES - queued;
        if (n > (int)sizeof(g_mixbuf)) {
            n = (int)sizeof(g_mixbuf);
        }
        n &= ~(FRAME_BYTES - 1);
        if (n <= 0) {
            break;
        }
        render(n / FRAME_BYTES);
        SDL_PutAudioStreamData(g_stream, g_mixbuf, n);
        queued += n;
    }
}

void Host_AudioClose(void) {
    if (g_wav) {
        wav_header();
        fclose(g_wav);
        g_wav = NULL;
    }
    if (g_stream) {
        SDL_DestroyAudioStream(g_stream);
        g_stream = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

int Host_AudioQueued(void) {
    int n = g_stream ? SDL_GetAudioStreamQueued(g_stream) : -1;
    return n < 0 ? -1 : n / FRAME_BYTES;
}

void Host_AudioClear(void) {
    if (g_stream) {
        SDL_ClearAudioStream(g_stream);
    }
}

void Host_AudioPushPcm(const int16_t *stereo, int frames) {
    int offset = 0;
    if (!g_stream || !stereo || frames <= 0) {
        return;
    }
    while (offset < frames) {
        int chunk = frames - offset;
        int vol = g_master_vol;
        if (chunk > 1024) {
            chunk = 1024;
        }
        if (vol < 100) {
            int i;
            int samples = chunk * 2;
            const int16_t *src = stereo + (size_t)offset * 2u;
            for (i = 0; i < samples; i++) {
                g_mixbuf[i] = (int16_t)(((int)src[i] * vol) / 100);
            }
            SDL_PutAudioStreamData(g_stream, g_mixbuf, chunk * FRAME_BYTES);
        } else {
            SDL_PutAudioStreamData(g_stream, stereo + (size_t)offset * 2u, chunk * FRAME_BYTES);
        }
        offset += chunk;
    }
}
