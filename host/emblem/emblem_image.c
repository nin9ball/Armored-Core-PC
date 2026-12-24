/* The emblem tools' pictures and folders (emblem_host.h). Threads, the open dialog and the folders are SDL's; a picture
 * is decoded by Windows' imaging component there (WIC: PNG, JPEG, BMP, GIF, TIFF, ICO, JPEG XR and whatever codecs are
 * installed, such as WebP, HEIF and AVIF; turned upright by its EXIF orientation), elsewhere by SDL. Large pictures are
 * scaled down as they are read, to at most 2048 pixels a side.
 *
 * The dialog's picture and a dropped one are decoded on a thread of their own and handed over through one slot
 * (Emblem_ImageTake). The picture browser's go through Emblem_ImageRequest: the latest request wins, so scrolling past
 * pictures reads only the one the cursor stops on. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <wincodec.h>
#endif

#include "host/config.h"
#include "host/emblem/emblem_host.h"

#define MAX_SIDE 2048
#define MAX_PATH_U8 1024

static SDL_Mutex *lock;                 /* made on the game's thread, before any other thread is */
static SDL_AtomicInt busy;              /* the dialog is open or a decode runs */
static EmblemImage ready;               /* decoded, not yet taken */
static int ready_set, ready_dropped;
static Uint64 ready_time;

static int init_lock(void) {
    if (!lock)
        lock = SDL_CreateMutex();
    return lock != NULL;
}

void Emblem_ImageFree(EmblemImage *im) {
    if (im) {
        free(im->rgba);
        im->rgba = NULL;
        im->w = im->h = 0;
    }
}

static void base_name(const char *path, char *out, size_t size) {
    const char *b = path, *s;
    for (s = path; *s; s++)
        if (Emblem_IsSep(*s))
            b = s + 1;
    snprintf(out, size, "%s", b);
}

/* ---- decoding ------------------------------------------------------------------------------------------------------ */
#ifdef _WIN32
/* wincodec.h's, spelled out so that no import library for them is needed */
static const GUID clsid_factory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
static const GUID iid_factory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
static const GUID fmt_rgba = {0xf5c7ad2d, 0x6a8d, 0x43dd, {0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9}};

/* the EXIF orientation (1-8), 1 when there is none */
static int orientation(IWICBitmapFrameDecode *fr) {
    static const wchar_t *const names[] = {L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}", L"/xmp/tiff:Orientation"};
    IWICMetadataQueryReader *q = NULL;
    int o = 1;
    size_t i;
    if (FAILED(IWICBitmapFrameDecode_GetMetadataQueryReader(fr, &q)) || !q)
        return 1;
    for (i = 0; i < sizeof names / sizeof names[0] && o == 1; i++) {
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(IWICMetadataQueryReader_GetMetadataByName(q, names[i], &v))) {
            if (v.vt == VT_UI2)
                o = v.uiVal;
            else if (v.vt == VT_UI4)
                o = (int)v.ulVal;
            else if (v.vt == VT_LPSTR && v.pszVal)
                o = atoi(v.pszVal);
            else if (v.vt == VT_LPWSTR && v.pwszVal)
                o = _wtoi(v.pwszVal);
        }
        PropVariantClear(&v);
    }
    IWICMetadataQueryReader_Release(q);
    return o >= 1 && o <= 8 ? o : 1;
}

/* the picture turned upright: EXIF orientation o (2 mirrored, 3 turned half, 4 flipped, 5-8 their transposes) */
static uint8_t *upright(uint8_t *p, int *w, int *h, int o) {
    int W = *w, H = *h, nw = o >= 5 ? H : W, nh = o >= 5 ? W : H, x, y;
    uint8_t *q;
    if (o == 1)
        return p;
    q = malloc((size_t)W * H * 4);
    if (!q)
        return p;
    for (y = 0; y < nh; y++)
        for (x = 0; x < nw; x++) {
            int sx, sy;
            switch (o) {
            case 2: sx = W - 1 - x; sy = y; break;
            case 3: sx = W - 1 - x; sy = H - 1 - y; break;
            case 4: sx = x; sy = H - 1 - y; break;
            case 5: sx = y; sy = x; break;                     /* transposed */
            case 6: sx = y; sy = H - 1 - x; break;             /* turned right to be upright */
            case 7: sx = W - 1 - y; sy = H - 1 - x; break;     /* transversed */
            default: sx = W - 1 - y; sy = x; break;            /* 8: turned left to be upright */
            }
            memcpy(q + ((size_t)y * nw + x) * 4, p + ((size_t)sy * W + sx) * 4, 4);
        }
    free(p);
    *w = nw;
    *h = nh;
    return q;
}

static int decode(const char *utf8, EmblemImage *out, int max_side, int quiet) {
    wchar_t path[MAX_PATH * 2];
    IWICImagingFactory *f = NULL;
    IWICBitmapDecoder *dec = NULL;
    IWICBitmapFrameDecode *fr = NULL;
    IWICBitmapScaler *sc = NULL;
    IWICFormatConverter *cv = NULL;
    IWICBitmapSource *src;
    UINT w = 0, h = 0;
    int o, ok = -1, nw, nh, scaled = 0;
    HRESULT co, hr;
    memset(out, 0, sizeof *out);
    base_name(utf8, out->name, sizeof out->name);
    if (!MultiByteToWideChar(CP_UTF8, 0, utf8, -1, path, MAX_PATH * 2))
        return -1;
    co = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    hr = CoCreateInstance(&clsid_factory, NULL, CLSCTX_INPROC_SERVER, &iid_factory, (void **)&f);
    if (FAILED(hr)) {
        Host_Log("image: no imaging component (0x%08lX)\n", (unsigned long)hr);
        goto out;
    }
    hr = IWICImagingFactory_CreateDecoderFromFilename(f, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec);
    if (FAILED(hr)) {
        Host_Log("image: %s: not an image Windows can read (0x%08lX)\n", out->name, (unsigned long)hr);
        goto out;
    }
    if (FAILED(IWICBitmapDecoder_GetFrame(dec, 0, &fr)) || FAILED(IWICBitmapFrameDecode_GetSize(fr, &w, &h)) || !w || !h) {
        Host_Log("image: %s: no picture in it\n", out->name);
        goto out;
    }
    o = orientation(fr);
    src = (IWICBitmapSource *)fr;
    nw = (int)w;
    nh = (int)h;
    if ((int)w > max_side || (int)h > max_side) {   /* large photos: scaled down first (the import frames 512 samples) */
        double k = (double)max_side / (w > h ? w : h);
        nw = (int)(w * k + 0.5);
        nh = (int)(h * k + 0.5);
        if (nw < 1)
            nw = 1;
        if (nh < 1)
            nh = 1;
        if (SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(f, &sc)) &&
            SUCCEEDED(IWICBitmapScaler_Initialize(sc, src, (UINT)nw, (UINT)nh, WICBitmapInterpolationModeFant)))
            src = (IWICBitmapSource *)sc, scaled = 1;
        else {
            nw = (int)w;
            nh = (int)h;
        }
    }
    if (FAILED(IWICImagingFactory_CreateFormatConverter(f, &cv)) ||
        FAILED(IWICFormatConverter_Initialize(cv, src, &fmt_rgba, WICBitmapDitherTypeNone, NULL, 0.0,
                                              WICBitmapPaletteTypeCustom))) {
        Host_Log("image: %s: cannot convert it to RGBA\n", out->name);
        goto out;
    }
    out->rgba = malloc((size_t)nw * nh * 4);
    if (!out->rgba || FAILED(IWICFormatConverter_CopyPixels(cv, NULL, (UINT)nw * 4, (UINT)nw * nh * 4, out->rgba))) {
        Host_Log("image: %s: reading its pixels failed\n", out->name);
        free(out->rgba);
        out->rgba = NULL;
        goto out;
    }
    out->rgba = upright(out->rgba, &nw, &nh, o);
    out->w = nw;
    out->src_w = o >= 5 ? (int)h : (int)w;
    out->src_h = o >= 5 ? (int)w : (int)h;
    out->h = nh;
    if (!quiet)
        Host_Log("image: %s: %ux%u%s%s\n", out->name, w, h, o != 1 ? ", turned upright (EXIF)" : "",
                 scaled ? ", scaled down" : "");
    ok = 0;
out:
    if (cv)
        IWICFormatConverter_Release(cv);
    if (sc)
        IWICBitmapScaler_Release(sc);
    if (fr)
        IWICBitmapFrameDecode_Release(fr);
    if (dec)
        IWICBitmapDecoder_Release(dec);
    if (f)
        IWICImagingFactory_Release(f);
    if (SUCCEEDED(co))
        CoUninitialize();
    return ok;
}

#else
/* w x h straight RGBA averaged down to nw x nh, each pixel the mean of the box it covers, weighted by alpha */
static uint8_t *shrink(const uint8_t *s, int w, int h, int nw, int nh) {
    uint8_t *q = malloc((size_t)nw * nh * 4);
    int x, y, i, j, k;
    if (!q)
        return NULL;
    for (y = 0; y < nh; y++) {
        int y0 = (int)((int64_t)y * h / nh), y1 = (int)((int64_t)(y + 1) * h / nh);
        if (y1 <= y0)
            y1 = y0 + 1;
        for (x = 0; x < nw; x++) {
            int x0 = (int)((int64_t)x * w / nw), x1 = (int)((int64_t)(x + 1) * w / nw);
            uint64_t c[3] = {0, 0, 0}, a = 0, n;
            uint8_t *o = q + ((size_t)y * nw + x) * 4;
            if (x1 <= x0)
                x1 = x0 + 1;
            for (j = y0; j < y1; j++)
                for (i = x0; i < x1; i++) {
                    const uint8_t *p = s + ((size_t)j * w + i) * 4;
                    for (k = 0; k < 3; k++)
                        c[k] += (uint64_t)p[k] * p[3];
                    a += p[3];
                }
            n = (uint64_t)(y1 - y0) * (uint64_t)(x1 - x0);
            for (k = 0; k < 3; k++)
                o[k] = (uint8_t)(a ? (c[k] + a / 2) / a : 0);
            o[3] = (uint8_t)((a + n / 2) / n);
        }
    }
    return q;
}

static int decode(const char *path, EmblemImage *out, int max_side, int quiet) {
    SDL_Surface *s, *c;
    int w, h, nw, nh, y;
    uint8_t *p;
    memset(out, 0, sizeof *out);
    base_name(path, out->name, sizeof out->name);
#if SDL_VERSION_ATLEAST(3, 4, 0)
    s = SDL_LoadSurface(path);
#else
    s = SDL_LoadBMP(path);
#endif
    if (!s) {
        Host_Log("image: %s: %s\n", out->name, SDL_GetError());
        return -1;
    }
    c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    if (!c || c->w <= 0 || c->h <= 0 || !(p = malloc((size_t)c->w * c->h * 4))) {
        SDL_DestroySurface(c);
        return -1;
    }
    w = nw = c->w;
    h = nh = c->h;
    for (y = 0; y < h; y++)
        memcpy(p + (size_t)y * w * 4, (const uint8_t *)c->pixels + (size_t)y * c->pitch, (size_t)w * 4);
    SDL_DestroySurface(c);
    if (w > max_side || h > max_side) {
        double k = (double)max_side / (w > h ? w : h);
        uint8_t *q;
        nw = (int)(w * k + 0.5) < 1 ? 1 : (int)(w * k + 0.5);
        nh = (int)(h * k + 0.5) < 1 ? 1 : (int)(h * k + 0.5);
        q = shrink(p, w, h, nw, nh);
        free(p);
        if (!q)
            return -1;
        p = q;
    }
    out->rgba = p;
    out->w = nw;
    out->h = nh;
    out->src_w = w;
    out->src_h = h;
    if (!quiet)
        Host_Log("image: %s: %dx%d%s\n", out->name, w, h, nw != w ? ", scaled down" : "");
    return 0;
}
#endif

int Emblem_ImageLoad(const char *path, EmblemImage *out) {
    memset(out, 0, sizeof *out);
    return path ? decode(path, out, MAX_SIDE, 0) : -1;
}

/* ---- the open dialog and dropped files ----------------------------------------------------------------------------- */
typedef struct Job { int dropped; char path[MAX_PATH_U8]; } Job;

static int SDLCALL decode_thread(void *arg) {
    Job *j = arg;
    EmblemImage im;
    if (decode(j->path, &im, MAX_SIDE, 0) == 0) {
        SDL_LockMutex(lock);
        Emblem_ImageFree(&ready);
        ready = im;
        ready_set = 1;
        ready_dropped = j->dropped;
        ready_time = SDL_GetTicks();
        SDL_UnlockMutex(lock);
    }
    free(j);
    SDL_SetAtomicInt(&busy, 0);
    return 0;
}

/* busy is set already; the thread (or a failure to start one) clears it */
static void start_decode(const char *path, int dropped) {
    Job *j = malloc(sizeof *j);
    SDL_Thread *t = NULL;
    if (j && strlen(path) < sizeof j->path) {
        j->dropped = dropped;
        snprintf(j->path, sizeof j->path, "%s", path);
        t = SDL_CreateThread(decode_thread, "emblem image", j);
    }
    if (t) {
        SDL_DetachThread(t);
    } else {
        free(j);
        SDL_SetAtomicInt(&busy, 0);
    }
}

static void SDLCALL dialog_done(void *user, const char *const *files, int filter) {   /* on whichever thread SDL has */
    (void)user, (void)filter;
    if (files && files[0]) {
        start_decode(files[0], 0);
        return;
    }
    Host_Log("image: %s\n", files ? "the open dialog was closed without a file" : SDL_GetError());
    SDL_SetAtomicInt(&busy, 0);
}

int Emblem_ImageDialog(void) {
    static const SDL_DialogFileFilter filters[] = {
#ifdef _WIN32
        {"Images", "png;jpg;jpeg;jfif;bmp;gif;tif;tiff;webp;heic;heif;avif;jxr;wdp;ico"},
#else
        {"Images", "png;bmp;jpg;jpeg"},
#endif
        {"All files", "*"},
    };
    if (Host_IsHeadless() || !init_lock() || !SDL_CompareAndSwapAtomicInt(&busy, 0, 1))
        return -1;
    SDL_ShowOpenFileDialog(dialog_done, NULL, SDL_GetKeyboardFocus(), filters, 2, NULL, false);
    return 0;
}

int Emblem_ImageBusy(void) { return SDL_GetAtomicInt(&busy) != 0; }

int Emblem_ImageTake(EmblemImage *out, int *dropped) {
    int got = 0;
    if (!init_lock())
        return 0;
    SDL_LockMutex(lock);
    if (ready_set && ready_dropped && SDL_GetTicks() - ready_time > 3000) {
        Host_Log("image: %s was dropped where nothing took it: let go\n", ready.name);
        Emblem_ImageFree(&ready);
        ready_set = 0;
    }
    if (ready_set) {
        *out = ready;
        if (dropped)
            *dropped = ready_dropped;
        memset(&ready, 0, sizeof ready);
        ready_set = 0;
        got = 1;
    }
    SDL_UnlockMutex(lock);
    return got;
}

void Emblem_ImageDrop(const char *path) {
    if (!Host_Config()->emblem_tools || !Host_Config()->emblem_import || !init_lock())
        return;
    if (!SDL_CompareAndSwapAtomicInt(&busy, 0, 1)) {
        Host_Log("image: a file was dropped while another image is still being read: ignored\n");
        return;
    }
    start_decode(path, 1);
}

/* ---- folders ------------------------------------------------------------------------------------------------------- */
static int is_picture(const char *name) {
    static const char *const ext[] = {"png", "bmp", "jpg", "jpeg",
#ifdef _WIN32
                                      "jfif", "gif", "tif", "tiff", "webp", "heic", "heif", "avif", "jxr", "wdp", "ico",
#endif
    };
    const char *dot = strrchr(name, '.');
    size_t i;
    for (i = 0; dot && i < sizeof ext / sizeof ext[0]; i++)
        if (SDL_strcasecmp(dot + 1, ext[i]) == 0)
            return 1;
    return 0;
}

static int is_hidden(const char *path, const char *name) {
#ifdef _WIN32
    wchar_t w[MAX_PATH * 2];
    DWORD a;
    (void)name;
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH * 2))
        return 1;
    a = GetFileAttributesW(w);
    return a == INVALID_FILE_ATTRIBUTES || (a & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0;
#else
    (void)path;
    return name[0] == '.';
#endif
}

typedef struct Listing { EmblemDirEntry *out; int n, max; } Listing;

static SDL_EnumerationResult SDLCALL list_one(void *user, const char *dir, const char *name) {
    Listing *l = user;
    char path[MAX_PATH_U8];
    SDL_PathInfo info;
    if (l->n == l->max)
        return SDL_ENUM_SUCCESS;
    if (strlen(name) >= sizeof l->out[0].name || strlen(dir) + strlen(name) >= sizeof path)
        return SDL_ENUM_CONTINUE;                    /* too long for the list */
    snprintf(path, sizeof path, "%s%s", dir, name);
    if (!SDL_GetPathInfo(path, &info) || is_hidden(path, name))
        return SDL_ENUM_CONTINUE;
    if (info.type != SDL_PATHTYPE_DIRECTORY && (info.type != SDL_PATHTYPE_FILE || !is_picture(name)))
        return SDL_ENUM_CONTINUE;
    snprintf(l->out[l->n].name, sizeof l->out[0].name, "%s", name);
    l->out[l->n].dir = info.type == SDL_PATHTYPE_DIRECTORY;
    l->n++;
    return SDL_ENUM_CONTINUE;
}

static int by_kind_and_name(const void *a, const void *b) {
    const EmblemDirEntry *x = a, *y = b;
    int r;
    if (x->dir != y->dir)
        return y->dir - x->dir;                      /* folders first */
    r = SDL_strcasecmp(x->name, y->name);
    return r ? r : strcmp(x->name, y->name);
}

int Emblem_DirList(const char *dir, EmblemDirEntry *out, int max) {
    Listing l = {out, 0, max};
    if (!dir || !SDL_EnumerateDirectory(dir, list_one, &l))
        return -1;
    qsort(out, (size_t)l.n, sizeof *out, by_kind_and_name);
    return l.n;
}

int Emblem_KnownFolder(int which, char *out, int size) {
    static const SDL_Folder ids[] = {SDL_FOLDER_PICTURES, SDL_FOLDER_DESKTOP, SDL_FOLDER_DOWNLOADS, SDL_FOLDER_DOCUMENTS};
    const char *p;
    if (which < 0 || which >= (int)(sizeof ids / sizeof ids[0]) || !(p = SDL_GetUserFolder(ids[which])))
        return -1;
    if (strlen(p) >= (size_t)size)
        return -1;
    snprintf(out, (size_t)size, "%s", p);
    return 0;
}

int Emblem_FileTrash(const char *path) {
#ifdef _WIN32
    wchar_t w[MAX_PATH * 2], full[MAX_PATH * 2 + 2];
    SHFILEOPSTRUCTW op;
    DWORD n;
    if (!path || !MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH * 2))
        return -1;
    n = GetFullPathNameW(w, MAX_PATH * 2, full, NULL);   /* the Recycle Bin wants a full path (else it deletes) */
    if (!n || n >= MAX_PATH * 2 || GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES)
        return -1;
    full[n + 1] = 0;                                      /* the list's second terminator */
    memset(&op, 0, sizeof op);
    op.wFunc = FO_DELETE;
    op.pFrom = full;
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted &&
           GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES ? 0 : -1;
#else
    char dir[MAX_PATH_U8], to[MAX_PATH_U8 + 160], name[128];
    int n, i;
    if (!path || strlen(path) >= sizeof dir)
        return -1;
    base_name(path, name, sizeof name);
    n = (int)(strlen(path) - strlen(name));
    snprintf(dir, sizeof dir, "%.*sdeleted", n, path);
    if (!SDL_CreateDirectory(dir))
        return -1;
    for (i = 0; i < 1000; i++) {                      /* never over one deleted before (a rename replaces) */
        if (i)
            snprintf(to, sizeof to, "%s/%d-%s", dir, i, name);
        else
            snprintf(to, sizeof to, "%s/%s", dir, name);
        if (!SDL_GetPathInfo(to, NULL))
            return SDL_RenamePath(path, to) ? 0 : -1;
    }
    return -1;
#endif
}

/* ---- the picture browser's requests -------------------------------------------------------------------------------- */
static struct {
    int next, want, taken, running;                  /* tickets: the last asked for, the last the thread took */
    char path[MAX_PATH_U8];
    int max_side;
    EmblemImage result;
    int result_ticket, result_ok;
} rq;

static int SDLCALL request_thread(void *arg) {
    (void)arg;
    for (;;) {
        char path[MAX_PATH_U8];
        int ticket, max_side, ok;
        EmblemImage im;
        SDL_LockMutex(lock);
        if (rq.want == rq.taken) {                   /* nothing newer: the thread ends */
            rq.running = 0;
            SDL_UnlockMutex(lock);
            return 0;
        }
        ticket = rq.taken = rq.want;
        memcpy(path, rq.path, sizeof path);
        max_side = rq.max_side;
        SDL_UnlockMutex(lock);
        ok = decode(path, &im, max_side, 1) == 0;
        SDL_LockMutex(lock);
        Emblem_ImageFree(&rq.result);
        if (ok)
            rq.result = im;
        rq.result_ticket = ticket;
        rq.result_ok = ok;
        SDL_UnlockMutex(lock);
    }
}

int Emblem_ImageRequest(const char *path, int max_side) {
    int ticket;
    if (!path || strlen(path) >= sizeof rq.path || !init_lock())
        return 0;
    SDL_LockMutex(lock);
    ticket = rq.want = ++rq.next;
    snprintf(rq.path, sizeof rq.path, "%s", path);
    rq.max_side = max_side > 0 ? max_side : MAX_SIDE;
    if (!rq.running) {
        SDL_Thread *t = SDL_CreateThread(request_thread, "emblem preview", NULL);
        rq.running = t != NULL;
        SDL_DetachThread(t);
        if (!t) {
            rq.taken = ticket;
            ticket = 0;
        }
    }
    SDL_UnlockMutex(lock);
    return ticket;
}

int Emblem_ImageRequested(int ticket, EmblemImage *out) {
    int r = 0;
    if (!ticket || !init_lock())
        return -1;
    SDL_LockMutex(lock);
    if (rq.result_ticket == ticket) {
        r = rq.result_ok ? 1 : -1;
        if (r == 1) {
            *out = rq.result;
            memset(&rq.result, 0, sizeof rq.result);
        }
        rq.result_ticket = 0;
    } else if (rq.want != ticket || (!rq.running && rq.taken == ticket)) {
        r = -1;                                      /* a later request replaced it, or its result is gone */
    }
    SDL_UnlockMutex(lock);
    return r;
}
