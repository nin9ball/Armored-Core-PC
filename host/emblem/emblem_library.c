/* The emblem tools' library, Saved emblems (docs/EMBLEM_TOOLS.md, [Garage] emblem_library): the player's own emblems,
 * imported or painted, kept as PNG files (host/emblem/emblem_png.c: 64 x 64, sixteen colours, entry 0 clear, read back
 * exactly) in a folder of their own: emblems/ in the data folder (where settings.ini is), or AC_EMBLEM_LIBRARY. The
 * emblem menu's SAVE writes the emblem as it is there (port_emblem_menu_save); the sample picker shows them as pages
 * after the game's two, newest first (emblem_samples.c), where Square deletes one, after the game's own yes/no, to
 * the Recycle Bin (elsewhere than on Windows into emblems/deleted/). Only the files in that folder are listed or
 * deleted: nothing of the disc's.
 * A PNG another program saved again (compressed) is read as a picture: 64 x 64 with at most fifteen colours and clear,
 * else it is left out (the log says so). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL3/SDL.h>

#include "host/emblem/emblem_host.h"
#include "host/emblem/emblem.h"
#include "host/emblem/emblem_int.h"
#include "host/emblem/emblem_png.h"

#define LIB_MAX 512
#define NOTICE 150      /* canvases the hint line's notice stays */

static struct { int read, n; EmbLibItem *items; unsigned gen; } lib;

static const char *lib_dir(void) {
    static char dir[1200];
    const char *e = getenv("AC_EMBLEM_LIBRARY");
    snprintf(dir, sizeof dir, "%s%s", e && *e ? e : Host_DataDir(), e && *e ? "" : "emblems");
    return dir;
}

static void join(char *out, size_t size, const char *name) { snprintf(out, size, "%s" EMBLEM_SEP "%s", lib_dir(), name); }

static int is_png(const char *name) {
    size_t n = strlen(name);
    return n > 4 && SDL_strcasecmp(name + n - 4, ".png") == 0;
}

/* a file of the folder as an emblem: 0, or -1 when it is not one */
static int load(const char *name, EmbLibItem *it) {
    char path[1400];
    uint8_t *data = NULL;
    size_t n = 0;
    int r = -1;
    join(path, sizeof path, name);
    if (Emblem_FileRead(path, &data, &n) == 0)
        r = emb_png_decode(data, n, it->image, it->pal);
    free(data);
    if (r == -2) {                     /* saved again by another program: read as a picture */
        EmblemImage im;
        memset(&im, 0, sizeof im);
        r = -1;
        if (Emblem_ImageLoad(path, &im) == 0) {
            if (im.w == 64 && im.h == 64 && im.src_w == 64 && im.src_h == 64)
                r = emb_png_from_rgba(im.rgba, it->image, it->pal);
            Emblem_ImageFree(&im);
        }
    }
    snprintf(it->file, sizeof it->file, "%s", name);
    return r;
}

int emb_library_scan(void) {
    EmblemDirEntry *ents = malloc((LIB_MAX + 64) * sizeof *ents);
    EmbLibItem *items = malloc(LIB_MAX * sizeof *items);
    int k, m = 0, skipped = 0, changed;
    lib.read = 1;
    if (!ents || !items) {
        free(ents);
        free(items);
        return lib.n;
    }
    k = Emblem_DirList(lib_dir(), ents, LIB_MAX + 64);
    while (--k >= 0 && m < LIB_MAX) {  /* by name, last first: the saved files' names are their times, so newest first */
        if (ents[k].dir || !is_png(ents[k].name))
            continue;
        if (load(ents[k].name, &items[m]) == 0)
            m++;
        else if (skipped++ < 4)
            Emblem_Log("emblem: library: %s is not an emblem (64 x 64, at most fifteen colours and clear): left out",
                     ents[k].name);
    }
    free(ents);
    changed = m != lib.n || (m && memcmp(items, lib.items, (size_t)m * sizeof *items) != 0);
    free(lib.items);
    lib.items = items;
    lib.n = m;
    if (changed) {
        lib.gen++;
        Emblem_Log("emblem: library: %d in %s", m, lib_dir());
    }
    return m;
}

int emb_library_count(void) {
    if (!lib.read)
        emb_library_scan();
    return lib.n;
}

const EmbLibItem *emb_library_item(int i) { return i >= 0 && i < lib.n ? &lib.items[i] : NULL; }

unsigned emb_library_gen(void) { return lib.gen; }

int emb_library_delete(int i) {
    char path[1400], name[128];
    int r;
    if (i < 0 || i >= lib.n)
        return -1;
    snprintf(name, sizeof name, "%s", lib.items[i].file);
    join(path, sizeof path, name);
    r = Emblem_FileTrash(path);
    Emblem_Log("emblem: library: %s %s", name, r == 0 ? "sent to " EMBLEM_TRASH_NAME : "could not be deleted");
    emb_library_scan();
    return r == 0 ? 0 : -1;
}

/* the emblem as it is into the folder: 0 saved (its name in `name`), 1 there already, -1 not written, -2 full */
static int save(const uint8_t *image, const uint8_t pal[16][3], char *name, size_t size) {
    static uint8_t png[EMB_PNG_MAX];
    char path[1400], stamp[32];
    time_t now = time(NULL);
    const struct tm *tm;
    size_t n;
    int i, suffix;
    emb_library_scan();
    for (i = 0; i < lib.n; i++)
        if (emb_png_same(image, pal, lib.items[i].image, (const uint8_t(*)[3])lib.items[i].pal)) {
            snprintf(name, size, "%s", lib.items[i].file);
            return 1;
        }
    if (lib.n >= LIB_MAX)
        return -2;
    Emblem_MakeDir(lib_dir());
    tm = localtime(&now);
    if (!tm)
        return -1;
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", tm);
    for (suffix = 0; suffix < 26; suffix++) {      /* a second save in the same second: b, c, ... (after it by name) */
        char letter[2] = {(char)('a' + suffix), 0};
        snprintf(name, size, "emblem-%s%s.png", stamp, suffix ? letter : "");
        join(path, sizeof path, name);
        if (!Emblem_FileExists(path))
            break;
    }
    n = emb_png_encode(image, pal, png, sizeof png);
    if (!n || suffix == 26 || Emblem_FileWrite(path, png, n) != 0)
        return -1;
    emb_library_scan();
    return 0;
}

void port_emblem_menu_save(void *editor) {
    uint8_t *ed = editor, *p = emb_palette(), pal[16][3];
    uint32_t img;
    char name[128] = "";
    int i, r;
    if (!emb_setting(EMB_LIBRARY) || !ed || !p || !Emblem_MemValid(PSX_ADDR(ed), 0xA0))
        return;
    img = *(uint32_t *)(ed + 0x88);
    if (!Emblem_MemValid(img, 0x800))
        return;
    for (i = 0; i < 16; i++) {                     /* the editor's colours, 8 bits a channel with the top 5 used */
        pal[i][0] = (uint8_t)(p[4 * i] >> 3);
        pal[i][1] = (uint8_t)(p[4 * i + 1] >> 3);
        pal[i][2] = (uint8_t)(p[4 * i + 2] >> 3);
    }
    r = save((const uint8_t *)PSX_PTR(img), (const uint8_t(*)[3])pal, name, sizeof name);
    if (r == 0) {
        emb_hint_notice("SAVED", "TO SAMPLE PAGE 3", NOTICE);   /* newest first: the first of the saved pages */
        Emblem_Log("emblem: library: saved %s" EMBLEM_SEP "%s (%d in the library)", lib_dir(), name, lib.n);
    } else {
        emb_sound(0);
        emb_hint_notice("SAVE", r == 1 ? "ALREADY SAVED" : r == -2 ? "FULL (512 SAVED)" : "FAILED",
                        NOTICE);
        Emblem_Log("emblem: library: %s", r == 1 ? "the emblem is there already" : r == -2 ? "full (512): not saved" :
                 "could not write the file: not saved");
        if (r == 1)
            Emblem_Log("emblem: library: (as %s)", name);
    }
}
