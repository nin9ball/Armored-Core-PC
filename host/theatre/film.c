#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "host/theatre/film.h"

#ifdef _WIN32
#define film_seek64 _fseeki64
#define film_tell64 _ftelli64
#else
#define film_seek64 fseeko
#define film_tell64 ftello
#endif

/* ---- layout ---- */

int Film_Init(Film *f, const FilmRegion *regions, int nregions, uint64_t limit_bytes) {
    int i;

    memset(f, 0, sizeof(*f));
    if (nregions < 1 || nregions > FILM_MAX_REGIONS) {
        return 0;
    }
    f->nregions = nregions;
    for (i = 0; i < nregions; i++) {
        if (regions[i].size == 0 || regions[i].size % FILM_PAGE != 0) {
            return 0;
        }
        f->region[i] = regions[i];
        f->first_page[i] = f->npages;
        f->npages += (unsigned)(regions[i].size / FILM_PAGE);
    }
    f->first_page[nregions] = f->npages;
    f->size = (size_t)f->npages * FILM_PAGE;
    f->limit = limit_bytes;
    f->mask = calloc(f->size / 128u, sizeof(uint32_t));
    f->page_mask = calloc(f->npages, 1);
    f->base = malloc(f->size);
    f->prev = malloc(f->size);
    /* A page packs to at most its words plus two varints for every other word. */
    f->scratch = malloc((size_t)f->npages * (FILM_PAGE * 2u + 16u) + 16u);
    if (!f->mask || !f->page_mask || !f->base || !f->prev || !f->scratch) {
        Film_Free(f);
        return 0;
    }
    return 1;
}

void Film_Clear(Film *f) {
    uint32_t i;

    Film_EndRead(f);
    for (i = f->first; i < f->n; i++) {
        free(f->t[i].delta);
    }
    for (i = f->chunk0; i < f->nchunks; i++) {
        free(f->audio[i]);
    }
    free(f->t);
    free(f->audio);
    f->t = NULL;
    f->audio = NULL;
    f->n = f->cap = f->first = f->dropped = 0;
    f->nchunks = f->chunk0 = 0;
    f->audio_n = f->bytes = 0;
    f->open = 0;
}

void Film_Free(Film *f) {
    Film_Clear(f);
    free(f->mask);
    free(f->page_mask);
    free(f->base);
    free(f->prev);
    free(f->scratch);
    memset(f, 0, sizeof(*f));
}

static int region_of(const Film *f, unsigned page) {
    int r = 0;
    while (page >= f->first_page[r + 1]) {
        r++;
    }
    return r;
}

static const uint8_t *live_page(const Film *f, unsigned page) {
    int r = region_of(f, page);
    return f->region[r].p + (size_t)(page - f->first_page[r]) * FILM_PAGE;
}

/* ---- mask ---- */

static int mask_bit(const Film *f, size_t word) {
    return (int)((f->mask[word >> 5] >> (word & 31u)) & 1u);
}

void Film_MaskBegin(Film *f) {
    memset(f->mask, 0, f->size / 128u * sizeof(uint32_t));
}

void Film_MaskRange(Film *f, int region, size_t from, size_t to) {
    size_t base, w, end;

    if (region < 0 || region >= f->nregions || from >= to) {
        return;
    }
    if (to > f->region[region].size) {
        to = f->region[region].size;
    }
    base = (size_t)f->first_page[region] * FILM_PAGE;
    end = (base + to + 3u) / 4u;
    for (w = (base + from) / 4u; w < end; w++) {
        f->mask[w >> 5] |= 1u << (w & 31u);
    }
}

void Film_MaskEnd(Film *f) {
    unsigned p, i;

    for (p = 0; p < f->npages; p++) {
        const uint32_t *m = f->mask + (size_t)p * (FILM_WORDS / 32u);
        unsigned zero = 0, full = 0;
        for (i = 0; i < FILM_WORDS / 32u; i++) {
            zero += m[i] == 0u;
            full += m[i] == 0xFFFFFFFFu;
        }
        f->page_mask[p] = zero == FILM_WORDS / 32u ? 0 : full == FILM_WORDS / 32u ? 2 : 1;
    }
}

int Film_Masked(const Film *f, int region, size_t byte) {
    return mask_bit(f, ((size_t)f->first_page[region] * FILM_PAGE + byte) / 4u);
}

/* The live page with its masked words taken from `old`; `tmp` holds it when that needs a copy. */
static const uint8_t *live_unmasked(const Film *f, unsigned p, const uint8_t *old, uint32_t *tmp) {
    const uint8_t *src = live_page(f, p);
    size_t w0 = (size_t)p * FILM_WORDS;
    unsigned i;

    if (f->page_mask[p] == 2) {
        return old;
    }
    if (f->page_mask[p] == 0) {
        return src;
    }
    memcpy(tmp, src, FILM_PAGE);
    for (i = 0; i < FILM_WORDS; i++) {
        if (mask_bit(f, w0 + i)) {
            memcpy(&tmp[i], old + i * 4u, 4);
        }
    }
    return (const uint8_t *)tmp;
}

/* ---- packing ---- */

static uint8_t *put_var(uint8_t *o, uint32_t v) {
    while (v >= 0x80u) {
        *o++ = (uint8_t)(v | 0x80u);
        v >>= 7;
    }
    *o++ = (uint8_t)v;
    return o;
}

/* Bounds-checked: a film file is outside data. Returns NULL at the end of the buffer. */
static const uint8_t *get_var(const uint8_t *i, const uint8_t *end, uint32_t *v) {
    uint32_t r = 0;
    int s = 0;

    for (;;) {
        uint8_t b;
        if (i >= end || s > 28) {
            return NULL;
        }
        b = *i++;
        r |= (uint32_t)(b & 0x7Fu) << s;
        if (!(b & 0x80u)) {
            break;
        }
        s += 7;
    }
    *v = r;
    return i;
}

/* One page's a ^ b as runs: equal words, then literal words, until the page is full. */
uint8_t *Film_PackPage(uint8_t *o, const uint32_t *a, const uint32_t *b) {
    unsigned i = 0;

    while (i < FILM_WORDS) {
        unsigned same = 0, diff = 0, k;
        while (i + same < FILM_WORDS && a[i + same] == b[i + same]) {
            same++;
        }
        o = put_var(o, same);
        i += same;
        if (i == FILM_WORDS) {
            break;
        }
        while (i + diff < FILM_WORDS && a[i + diff] != b[i + diff]) {
            diff++;
        }
        o = put_var(o, diff);
        for (k = 0; k < diff; k++, o += 4) {
            uint32_t x = a[i + k] ^ b[i + k];
            memcpy(o, &x, 4);
        }
        i += diff;
    }
    return o;
}

/* Applies a delta to a vector (vec NULL: only checks it). touched may be NULL. Returns 0 for a bad delta. */
static int apply_delta(uint8_t *vec, unsigned npages, const uint8_t *d, uint32_t len, uint8_t *touched) {
    const uint8_t *end = d + len;
    uint32_t gap;
    uint64_t next = 0; /* one past the last page */

    for (;;) {
        uint32_t *w;
        unsigned i = 0;

        d = get_var(d, end, &gap);
        if (!d) {
            return 0;
        }
        if (gap == 0) {
            return d == end;
        }
        next += gap;
        if (next > npages) {
            return 0;
        }
        if (touched) {
            touched[next - 1] = 1;
        }
        w = vec ? (uint32_t *)(vec + (size_t)(next - 1) * FILM_PAGE) : NULL;
        while (i < FILM_WORDS) {
            uint32_t same, diff, k;
            d = get_var(d, end, &same);
            if (!d || same > FILM_WORDS - i) {
                return 0;
            }
            i += same;
            if (i == FILM_WORDS) {
                break;
            }
            d = get_var(d, end, &diff);
            if (!d || diff == 0 || diff > FILM_WORDS - i || (size_t)(end - d) < (size_t)diff * 4u) {
                return 0;
            }
            if (w) {
                for (k = 0; k < diff; k++) {
                    uint32_t x;
                    memcpy(&x, d + (size_t)k * 4u, 4);
                    w[i + k] ^= x;
                }
            }
            d += (size_t)diff * 4u;
            i += diff;
        }
    }
}

/* ---- recording ---- */

/* The tick after the oldest is folded into the base. */
static void drop_oldest(Film *f) {
    FilmTick *t = &f->t[f->first + 1];

    apply_delta(f->base, f->npages, t->delta, t->len, NULL);
    f->bytes -= t->len;
    free(t->delta);
    t->delta = NULL;
    t->len = 0;
    f->first++;
    f->dropped++;
    while (f->chunk0 + 1 < f->nchunks && (uint64_t)(f->chunk0 + 1) * FILM_AUDIO_CHUNK <= f->t[f->first].audio) {
        free(f->audio[f->chunk0]);
        f->audio[f->chunk0] = NULL;
        f->bytes -= (uint64_t)FILM_AUDIO_CHUNK * 4u;
        f->chunk0++;
    }
}

static int grow_ticks(Film *f, uint32_t want) {
    uint32_t cap = f->cap ? f->cap : 4096;
    FilmTick *nt;

    if (want <= f->cap) {
        return 1;
    }
    while (cap < want) {
        cap *= 2;
    }
    nt = realloc(f->t, sizeof(*nt) * cap);
    if (!nt) {
        return 0;
    }
    f->t = nt;
    f->cap = cap;
    return 1;
}

int Film_Record(Film *f, const FilmTick *info) {
    uint32_t tmp[FILM_WORDS];
    FilmTick *t;
    unsigned p;

    if (f->n > 0 && !f->open) {
        return 0;
    }
    if (!grow_ticks(f, f->n + 1)) {
        f->open = 0;
        return 0;
    }
    t = &f->t[f->n];
    memset(t, 0, sizeof(*t));
    if (f->n == 0) {
        for (p = 0; p < f->npages; p++) {
            memcpy(f->prev + (size_t)p * FILM_PAGE, live_page(f, p), FILM_PAGE);
        }
        memcpy(f->base, f->prev, f->size);
        f->open = 1;
    } else {
        uint8_t *o = f->scratch;
        unsigned next = 0; /* one past the last page written */

        for (p = 0; p < f->npages; p++) {
            uint8_t *old = f->prev + (size_t)p * FILM_PAGE;
            const uint8_t *src = live_unmasked(f, p, old, tmp);
            if (src == old || memcmp(src, old, FILM_PAGE) == 0) {
                continue;
            }
            o = put_var(o, p + 1u - next);
            next = p + 1u;
            o = Film_PackPage(o, (const uint32_t *)src, (const uint32_t *)old);
            memcpy(old, src, FILM_PAGE);
        }
        o = put_var(o, 0);
        t->len = (uint32_t)(o - f->scratch);
        t->delta = malloc(t->len);
        if (!t->delta) {
            f->open = 0;
            return 0;
        }
        memcpy(t->delta, f->scratch, t->len);
        f->bytes += t->len;
    }
    t->vblank = info->vblank;
    t->audio = f->audio_n;
    memcpy(t->cam, info->cam, sizeof(t->cam));
    t->cockpit = info->cockpit;
    f->n++;
    while (f->bytes > f->limit && f->n - f->first > 2) {
        drop_oldest(f);
    }
    return 1;
}

static int add_chunk(Film *f) {
    int16_t **na = realloc(f->audio, sizeof(*na) * (f->nchunks + 1));

    if (!na) {
        return 0;
    }
    f->audio = na;
    na[f->nchunks] = malloc((size_t)FILM_AUDIO_CHUNK * 4u);
    if (!na[f->nchunks]) {
        return 0;
    }
    f->nchunks++;
    f->bytes += (uint64_t)FILM_AUDIO_CHUNK * 4u;
    return 1;
}

void Film_RecordAudio(Film *f, const int16_t *stereo, int frames) {
    if (!f->open) {
        return;
    }
    while (frames > 0) {
        uint32_t c = (uint32_t)(f->audio_n / FILM_AUDIO_CHUNK);
        uint32_t at = (uint32_t)(f->audio_n % FILM_AUDIO_CHUNK);
        int n = (int)(FILM_AUDIO_CHUNK - at);

        if (c >= f->nchunks && !add_chunk(f)) {
            return;
        }
        if (n > frames) {
            n = frames;
        }
        memcpy(f->audio[c] + (size_t)at * 2u, stereo, (size_t)n * 4u);
        f->audio_n += (uint64_t)n;
        stereo += (size_t)n * 2u;
        frames -= n;
    }
}

/* ---- reading ---- */

int Film_BeginRead(Film *f) {
    if (f->n == 0) {
        return 0;
    }
    if (!f->w) {
        f->w = malloc(f->size);
    }
    if (!f->touched) {
        f->touched = malloc(f->npages);
    }
    f->w_valid = 0;
    if (!f->w || !f->touched) {
        Film_EndRead(f);
        return 0;
    }
    Film_Seek(f, f->first);
    return 1;
}

void Film_EndRead(Film *f) {
    free(f->w);
    free(f->touched);
    f->w = NULL;
    f->touched = NULL;
    f->w_valid = 0;
}

void Film_Seek(Film *f, uint32_t n) {
    if (n < f->first) {
        n = f->first;
    }
    if (n >= f->n) {
        n = f->n - 1;
    }
    /* From the oldest tick when that is the shorter walk. */
    if (!f->w_valid || (f->w_at > n && f->w_at - n > n - f->first)) {
        memcpy(f->w, f->base, f->size);
        memset(f->touched, 1, f->npages);
        f->w_at = f->first;
        f->w_valid = 1;
    }
    while (f->w_at < n) {
        f->w_at++;
        apply_delta(f->w, f->npages, f->t[f->w_at].delta, f->t[f->w_at].len, f->touched);
    }
    while (f->w_at > n) {
        apply_delta(f->w, f->npages, f->t[f->w_at].delta, f->t[f->w_at].len, f->touched);
        f->w_at--;
    }
}

const uint8_t *Film_Vector(const Film *f, int region) {
    return f->w + (size_t)f->first_page[region] * FILM_PAGE;
}

void Film_Load(Film *f, unsigned raw_regions, void (*changed)(void *ctx, int region, size_t offset), void *ctx) {
    int r;

    for (r = 0; r < f->nregions; r++) {
        unsigned p;
        if (raw_regions & (1u << r)) {
            memcpy(f->region[r].p, Film_Vector(f, r), f->region[r].size);
            continue;
        }
        for (p = f->first_page[r]; p < f->first_page[r + 1]; p++) {
            size_t off = (size_t)(p - f->first_page[r]) * FILM_PAGE;
            uint8_t *dst = f->region[r].p + off;
            const uint8_t *src = f->w + (size_t)p * FILM_PAGE;
            unsigned i;

            if (!f->touched[p]) {
                continue;
            }
            f->touched[p] = 0;
            if (f->page_mask[p] == 2 || memcmp(dst, src, FILM_PAGE) == 0) {
                continue;
            }
            if (f->page_mask[p] == 0) {
                memcpy(dst, src, FILM_PAGE);
            } else {
                for (i = 0; i < FILM_WORDS; i++) {
                    if (!mask_bit(f, (size_t)p * FILM_WORDS + i)) {
                        memcpy(dst + i * 4u, src + i * 4u, 4);
                    }
                }
            }
            if (changed) {
                changed(ctx, r, off);
            }
        }
    }
}

void Film_ReadAudio(const Film *f, int64_t at, int16_t *out, int n) {
    int i;

    for (i = 0; i < n; i++, at++) {
        uint64_t c = at < 0 ? 0 : (uint64_t)at / FILM_AUDIO_CHUNK;
        if (at < 0 || (uint64_t)at >= f->audio_n || c < f->chunk0 || c >= f->nchunks) {
            out[i * 2] = out[i * 2 + 1] = 0;
            continue;
        }
        memcpy(out + i * 2, f->audio[c] + (size_t)((uint64_t)at % FILM_AUDIO_CHUNK) * 2u, 4);
    }
}

double Film_AudioAt(const Film *f, double p, double tick_hz) {
    uint32_t a;
    double frac;

    if (f->n == 0) {
        return 0;
    }
    if (p <= f->first) {
        return (double)f->t[f->first].audio;
    }
    if (p >= f->n - 1) {
        return (double)f->t[f->n - 1].audio + (p - (f->n - 1)) * FILM_AUDIO_RATE / tick_hz;
    }
    a = (uint32_t)floor(p);
    frac = p - a;
    return (double)f->t[a].audio + frac * (double)(f->t[a + 1].audio - f->t[a].audio);
}

/* ---- hashes ---- */

static uint64_t hash_page(const Film *f, unsigned p, const uint8_t *src, uint64_t h) {
    size_t w0 = (size_t)p * FILM_WORDS;
    unsigned i;

    if (f->page_mask[p] == 2) {
        return h;
    }
    for (i = 0; i < FILM_WORDS; i++) {
        uint32_t v;
        if (f->page_mask[p] && mask_bit(f, w0 + i)) {
            continue;
        }
        memcpy(&v, src + i * 4u, 4);
        h = (h ^ v) * 0x100000001B3ULL;
        h ^= h >> 29;
    }
    return h;
}

uint64_t Film_HashLive(const Film *f) {
    uint64_t h = 0xCBF29CE484222325ULL;
    unsigned p;
    for (p = 0; p < f->npages; p++) {
        h = hash_page(f, p, live_page(f, p), h);
    }
    return h;
}

uint64_t Film_HashSeek(const Film *f) {
    uint64_t h = 0xCBF29CE484222325ULL;
    unsigned p;
    for (p = 0; p < f->npages; p++) {
        h = hash_page(f, p, f->w + (size_t)p * FILM_PAGE, h);
    }
    return h;
}

/* ---- files ---- */

#define FILM_MAGIC "ACFILM1"

typedef struct FilmFileHeader {
    char magic[8];
    char tag[FILM_TAG_LEN];
    uint32_t nregions;
    uint32_t mission;
    uint64_t addr[FILM_MAX_REGIONS]; /* the state holds native pointers into these */
    uint64_t size[FILM_MAX_REGIONS];
    uint64_t nticks;
    uint64_t audio_frames;
    uint64_t payload;                /* bytes after the header */
} FilmFileHeader;

typedef struct FilmFileTick {
    uint64_t audio;
    uint32_t len;
    uint32_t vblank;
    int16_t cam[8];
    uint32_t cockpit;
    uint32_t pad;
} FilmFileTick;

static int fail(char *msg, size_t size, const char *why) {
    if (msg && size > 0) {
        snprintf(msg, size, "%s", why);
    }
    return 0;
}

/* The whole base vector against zero, so that its empty pages take no room. */
static uint32_t pack_vector(Film *f, const uint8_t *vec) {
    static const uint32_t zero[FILM_WORDS];
    uint8_t *o = f->scratch;
    unsigned p, next = 0;

    for (p = 0; p < f->npages; p++) {
        const uint8_t *src = vec + (size_t)p * FILM_PAGE;
        if (memcmp(src, zero, FILM_PAGE) == 0) {
            continue;
        }
        o = put_var(o, p + 1u - next);
        next = p + 1u;
        o = Film_PackPage(o, (const uint32_t *)src, zero);
    }
    o = put_var(o, 0);
    return (uint32_t)(o - f->scratch);
}

int Film_Write(Film *f, const char *path, const char tag[FILM_TAG_LEN], uint32_t mission, char *msg, size_t msg_size) {
    FilmFileHeader h;
    char tmp[1100];
    uint64_t audio0, at;
    uint32_t len, mask_bytes = (uint32_t)(f->size / 32u), i;
    int64_t end;
    FILE *fp;
    int ok = 1, r;

    if (f->n == 0) {
        return fail(msg, msg_size, "There is no film to save");
    }
    if (snprintf(tmp, sizeof(tmp), "%s.part", path) >= (int)sizeof(tmp)) {
        return fail(msg, msg_size, "The film's path is too long");
    }
    fp = fopen(tmp, "wb");
    if (!fp) {
        return fail(msg, msg_size, "The film's file could not be made");
    }
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, FILM_MAGIC, sizeof(FILM_MAGIC));
    memcpy(h.tag, tag, FILM_TAG_LEN);
    h.nregions = (uint32_t)f->nregions;
    h.mission = mission;
    for (r = 0; r < f->nregions; r++) {
        h.addr[r] = (uint64_t)(uintptr_t)f->region[r].p;
        h.size[r] = f->region[r].size;
    }
    h.nticks = f->n - f->first;
    audio0 = f->t[f->first].audio;
    h.audio_frames = f->audio_n - audio0;
    len = pack_vector(f, f->base);
    ok = ok && fwrite(&h, sizeof(h), 1, fp) == 1;
    ok = ok && fwrite(f->mask, 1, mask_bytes, fp) == mask_bytes;
    ok = ok && fwrite(&len, 4, 1, fp) == 1;
    ok = ok && fwrite(f->scratch, 1, len, fp) == len;
    for (i = f->first; ok && i < f->n; i++) {
        FilmFileTick ft;
        memset(&ft, 0, sizeof(ft));
        ft.audio = f->t[i].audio - audio0;
        ft.len = f->t[i].len;
        ft.vblank = f->t[i].vblank;
        memcpy(ft.cam, f->t[i].cam, sizeof(ft.cam));
        ft.cockpit = f->t[i].cockpit;
        ok = fwrite(&ft, sizeof(ft), 1, fp) == 1;
        ok = ok && (ft.len == 0 || fwrite(f->t[i].delta, 1, ft.len, fp) == ft.len);
    }
    for (at = audio0; ok && at < f->audio_n;) {
        uint32_t c = (uint32_t)(at / FILM_AUDIO_CHUNK), o = (uint32_t)(at % FILM_AUDIO_CHUNK);
        uint64_t n = FILM_AUDIO_CHUNK - o;
        if (n > f->audio_n - at) {
            n = f->audio_n - at;
        }
        ok = fwrite(f->audio[c] + (size_t)o * 2u, 4, (size_t)n, fp) == (size_t)n;
        at += n;
    }
    /* The size goes in last: a file cut short is refused. */
    end = ok ? (int64_t)film_tell64(fp) : -1;
    h.payload = end > 0 ? (uint64_t)end - sizeof(h) : 0;
    ok = ok && end > 0 && film_seek64(fp, 0, SEEK_SET) == 0 && fwrite(&h, sizeof(h), 1, fp) == 1;
    ok = (fclose(fp) == 0) && ok;
    if (ok) {
        remove(path);
        ok = rename(tmp, path) == 0;
    }
    if (!ok) {
        remove(tmp);
        return fail(msg, msg_size, "The film could not be written (disk full?)");
    }
    return 1;
}

static int read_ticks(Film *f, FILE *fp, const FilmFileHeader *h, uint64_t left) {
    uint64_t i, prev_audio = 0;

    for (i = 0; i < h->nticks; i++) {
        FilmFileTick ft;
        FilmTick *t = &f->t[i];

        if (left < sizeof(ft) || fread(&ft, sizeof(ft), 1, fp) != 1) {
            return 0;
        }
        left -= sizeof(ft);
        if (ft.len > left || (i == 0) != (ft.len == 0) || ft.audio < prev_audio || ft.audio > h->audio_frames) {
            return 0;
        }
        prev_audio = ft.audio;
        memset(t, 0, sizeof(*t));
        f->n = (uint32_t)i + 1;
        t->audio = ft.audio;
        t->vblank = ft.vblank;
        memcpy(t->cam, ft.cam, sizeof(t->cam));
        t->cockpit = ft.cockpit != 0;
        if (ft.len > 0) {
            t->delta = malloc(ft.len);
            if (!t->delta || fread(t->delta, 1, ft.len, fp) != ft.len ||
                !apply_delta(NULL, f->npages, t->delta, ft.len, NULL)) {
                return 0;
            }
            t->len = ft.len;
            f->bytes += ft.len;
            left -= ft.len;
        }
    }
    return left == h->audio_frames * 4u;
}

int Film_Read(Film *f, const char *path, const char tag[FILM_TAG_LEN], uint32_t *mission, char *msg, size_t msg_size) {
    FilmFileHeader h;
    uint32_t len = 0, mask_bytes = (uint32_t)(f->size / 32u);
    uint64_t left, got;
    int64_t size;
    FILE *fp = fopen(path, "rb");
    int r, ok;

    if (!fp) {
        return fail(msg, msg_size, "The film could not be opened");
    }
    ok = film_seek64(fp, 0, SEEK_END) == 0 && (size = (int64_t)film_tell64(fp)) >= (int64_t)sizeof(h) &&
         film_seek64(fp, 0, SEEK_SET) == 0 && fread(&h, sizeof(h), 1, fp) == 1;
    if (!ok || memcmp(h.magic, FILM_MAGIC, sizeof(FILM_MAGIC)) != 0) {
        fclose(fp);
        return fail(msg, msg_size, "Not a film");
    }
    ok = h.nregions == (uint32_t)f->nregions && memcmp(h.tag, tag, FILM_TAG_LEN) == 0;
    for (r = 0; ok && r < f->nregions; r++) {
        ok = h.addr[r] == (uint64_t)(uintptr_t)f->region[r].p && h.size[r] == f->region[r].size;
    }
    if (!ok) {
        fclose(fp);
        return fail(msg, msg_size, "The film was made by another version of the game");
    }
    if (h.payload != (uint64_t)size - sizeof(h) || h.nticks == 0 || h.nticks > 10000000u ||
        h.audio_frames > h.payload / 4u || h.payload < (uint64_t)mask_bytes + 4u) {
        fclose(fp);
        return fail(msg, msg_size, "The film is damaged");
    }
    Film_Clear(f);
    left = h.payload - mask_bytes - 4u;
    ok = fread(f->mask, 1, mask_bytes, fp) == mask_bytes && fread(&len, 4, 1, fp) == 1 && len <= left &&
         len <= (size_t)f->npages * (FILM_PAGE * 2u + 16u) + 16u && fread(f->scratch, 1, len, fp) == len;
    if (ok) {
        left -= len;
        memset(f->base, 0, f->size);
        ok = apply_delta(f->base, f->npages, f->scratch, len, NULL);
        Film_MaskEnd(f);
    }
    ok = ok && grow_ticks(f, (uint32_t)h.nticks) && read_ticks(f, fp, &h, left);
    for (got = 0; ok && got < h.audio_frames;) {
        uint64_t n = h.audio_frames - got;
        if (n > FILM_AUDIO_CHUNK) {
            n = FILM_AUDIO_CHUNK;
        }
        ok = add_chunk(f) && fread(f->audio[f->nchunks - 1], 4, (size_t)n, fp) == (size_t)n;
        got += n;
    }
    f->audio_n = got;
    fclose(fp);
    if (!ok) {
        Film_Clear(f);
        return fail(msg, msg_size, "The film is damaged");
    }
    if (mission) {
        *mission = h.mission;
    }
    return 1;
}
