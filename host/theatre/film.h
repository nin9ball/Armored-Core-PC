#ifndef HOST_THEATRE_FILM_H
#define HOST_THEATRE_FILM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Theatre mode's film: the state every game tick's scene update started from, for a whole mission.
 *
 * The state is a vector of 4 KB pages over a few memory regions (PS1 RAM, the low heap, VRAM, a page of
 * registers). A film keeps the vector at its oldest tick and, for each later tick, what changed since the tick
 * before: the changed pages' XOR as runs of equal and of literal words. XOR works both ways, so a reader walks
 * to any tick, forward or backward. Words the scene update rebuilds before reading (ordering tables, packets,
 * the frame areas of VRAM) are masked out. The film also keeps each tick's camera and the sound that was mixed.
 *
 * Nothing here knows the game or SDL (tests/theatre_test.c runs it on made-up memory). */

#define FILM_PAGE          4096u
#define FILM_WORDS         (FILM_PAGE / 4u)
#define FILM_MAX_REGIONS   4
#define FILM_AUDIO_RATE    44100
#define FILM_AUDIO_CHUNK   (FILM_AUDIO_RATE * 4) /* frames per chunk: four seconds */

typedef struct FilmRegion {
    uint8_t *p;   /* live memory */
    size_t size;  /* a multiple of FILM_PAGE */
} FilmRegion;

typedef struct FilmTick {
    uint8_t *delta;   /* from the tick before (NULL for the oldest tick kept) */
    uint32_t len;
    uint32_t vblank;
    uint64_t audio;   /* sound frames recorded before this tick */
    int16_t cam[8];   /* eye (x y z pad), look-at point (x y z pad) */
    uint8_t cockpit;
} FilmTick;

typedef struct Film {
    /* layout */
    int nregions;
    FilmRegion region[FILM_MAX_REGIONS];
    unsigned first_page[FILM_MAX_REGIONS + 1];
    unsigned npages;
    size_t size;
    uint32_t *mask;      /* one bit per word: set = left out */
    uint8_t *page_mask;  /* 0 nothing of the page is masked, 1 some, 2 all */

    /* recording */
    int open;
    uint8_t *base;       /* the vector at tick `first` */
    uint8_t *prev;       /* the vector at the last tick */
    uint8_t *scratch;    /* a delta being packed */
    FilmTick *t;
    uint32_t n, cap, first; /* ticks recorded (absolute numbers), array size, oldest tick kept */
    uint32_t dropped;
    int16_t **audio;
    uint32_t nchunks, chunk0;
    uint64_t audio_n;
    uint64_t bytes, limit;  /* deltas and sound held, and the cap */

    /* reading */
    uint8_t *w;          /* the vector at tick w_at */
    uint8_t *touched;    /* pages changed since the last Film_Load */
    uint32_t w_at;
    int w_valid;
} Film;

/* Sets the layout. Returns 0 when memory runs out. */
int Film_Init(Film *f, const FilmRegion *regions, int nregions, uint64_t limit_bytes);
void Film_Free(Film *f);
void Film_Clear(Film *f); /* forgets the ticks and sound, keeps the layout and buffers */

/* The mask: clear, add byte ranges of a region, finish. May change between ticks. */
void Film_MaskBegin(Film *f);
void Film_MaskRange(Film *f, int region, size_t from, size_t to);
void Film_MaskEnd(Film *f);
int Film_Masked(const Film *f, int region, size_t byte);

/* Adds the live memory as the next tick. `info` gives cam, cockpit and vblank. Returns 0 when memory ran out
 * (the film is closed then and stays readable up to the tick before). */
int Film_Record(Film *f, const FilmTick *info);
void Film_RecordAudio(Film *f, const int16_t *stereo, int frames);

/* Reading. Film_Seek moves the working vector; Film_Load copies it into the live memory. `raw` regions are
 * copied whole; others only where pages changed and outside the mask, and `changed` (may be NULL) hears of
 * each such page. */
int Film_BeginRead(Film *f);
void Film_EndRead(Film *f);
void Film_Seek(Film *f, uint32_t n);
void Film_Load(Film *f, unsigned raw_regions, void (*changed)(void *ctx, int region, size_t offset), void *ctx);
const uint8_t *Film_Vector(const Film *f, int region);

/* n frames of sound from frame `at` (silence outside the film), and the sound frame at a playhead in ticks. */
void Film_ReadAudio(const Film *f, int64_t at, int16_t *out, int n);
double Film_AudioAt(const Film *f, double playhead, double tick_hz);

/* Hash of a vector outside the mask (tests, checks): the live memory's, or the working vector's. */
uint64_t Film_HashLive(const Film *f);
uint64_t Film_HashSeek(const Film *f);

/* Whole-film storage. `tag` names the build that wrote it; a file with another tag or layout is refused.
 * Returns 1, or 0 with a reason in msg. Film_Read needs an f that was Film_Init'ed with the same layout. */
#define FILM_TAG_LEN 32
int Film_Write(Film *f, const char *path, const char tag[FILM_TAG_LEN], uint32_t mission, char *msg, size_t msg_size);
int Film_Read(Film *f, const char *path, const char tag[FILM_TAG_LEN], uint32_t *mission, char *msg, size_t msg_size);

/* Exposed for the unit test. */
uint8_t *Film_PackPage(uint8_t *out, const uint32_t *a, const uint32_t *b);

#endif /* HOST_THEATRE_FILM_H */
