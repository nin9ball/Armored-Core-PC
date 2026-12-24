/* The image import's picture browser (docs/EMBLEM_TOOLS.md, [Garage] emblem_import): the emblem menu's IMPORT row opens
 * it, a list of folders and pictures driven by the pad, in the paint screen's style. It reaches the Desktop and the
 * Downloads folder only (the user's choice) and what is in them: it opens on those two, or in the folder inside them a
 * picture was last chosen from ([Garage] emblem_folder); ".." goes up a folder, and from either one's top back to the
 * two (AC_EMBLEM_BROWSE_DIR, in scripted runs, is a third such top it opens in). The picture under the cursor is shown
 * once the cursor rests on it (read on a thread of its own, so scrolling stays smooth); choosing one reads it whole and
 * hands it to the import screen (host/emblem/emblem_import.c), whose Circle comes back here.
 *
 * Up / Down move (with the menus' repeat), L1 / R1 a page, Cross opens a folder or chooses a picture, Triangle goes up a
 * folder, Circle closes the browser. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "host/config.h"
#include "host/emblem/emblem_host.h"
#include "host/emblem/emblem_import.h"
#include "host/emblem/emblem_int.h"

#define MAX_ENTRIES 4000
#define LIST_X 16
#define LIST_Y 60
#define LIST_ROWS 14
#define ROW_H 12
#define NAME_CHARS 26
#define PREVIEW 104
#define PREVIEW_X 204
#define PREVIEW_Y 48
#define REST_TICKS 3        /* the cursor rests this long before its picture is read */
#define PATH_MAX_U8 600

enum { PREV_NONE, PREV_READING, PREV_SHOWN, PREV_FAILED };

static struct {
    char dir[PATH_MAX_U8];          /* the folder shown; "" the places (the Desktop and Downloads) */
    EmblemDirEntry *ent;              /* the list (in a folder, ".." first) */
    char (*place)[PATH_MAX_U8];     /* the places' folders */
    char script_top[PATH_MAX_U8];   /* AC_EMBLEM_BROWSE_DIR: a top of its own */
    int n, sel, top, rest;
    int prev_state, prev_ticket, prev_for;
    EmblemImage prev;
    int loading, load_ticket;
    char msg[40];
    int msg_ticks;
} br;

static void say(const char *m) {
    snprintf(br.msg, sizeof br.msg, "%s", m);
    br.msg_ticks = 60;
}

static void join(char *out, const char *dir, const char *name) {
    size_t n = strlen(dir);
    snprintf(out, PATH_MAX_U8, "%s%s%s", dir, n && !Emblem_IsSep(dir[n - 1]) ? EMBLEM_SEP : "", name);
}

static void drop_preview(void) {
    Emblem_ImageFree(&br.prev);
    br.prev_state = PREV_NONE;
    br.prev_ticket = 0;
    br.prev_for = -1;
}

/* the places: the Desktop and the Downloads folder (Emblem_KnownFolder's 1 and 2), those that exist */
static void list_places(void) {
    static const struct { int known; const char *name; } places[] = {{1, "DESKTOP"}, {2, "DOWNLOADS"}};
    size_t i;
    br.n = 0;
    for (i = 0; i < sizeof places / sizeof places[0]; i++)
        if (Emblem_KnownFolder(places[i].known, br.place[br.n], PATH_MAX_U8) == 0) {
            snprintf(br.ent[br.n].name, sizeof br.ent[br.n].name, "%s", places[i].name);
            br.ent[br.n].dir = 1;
            br.n++;
        }
}

/* `dir` without its trailing slashes */
static size_t trimmed(const char *dir) {
    size_t n = strlen(dir);
    while (n > 0 && Emblem_IsSep(dir[n - 1]))
        n--;
    return n;
}

/* the top `dir` is in or is (0 the Desktop, 1 Downloads, 2 the scripted one), or -1: the browser goes nowhere else */
static int top_of(const char *dir, int *is_top) {
    char tops[3][PATH_MAX_U8];
    int t;
    tops[0][0] = tops[1][0] = 0;
    Emblem_KnownFolder(1, tops[0], PATH_MAX_U8);
    Emblem_KnownFolder(2, tops[1], PATH_MAX_U8);
    snprintf(tops[2], PATH_MAX_U8, "%s", br.script_top);
    for (t = 0; t < 3; t++) {
        size_t n = trimmed(tops[t]), m = trimmed(dir);
        if (!n || m < n || Emblem_PathNCmp(dir, tops[t], n) != 0)
            continue;
        if (m == n || Emblem_IsSep(dir[n])) {
            if (is_top)
                *is_top = m == n;
            return t;
        }
    }
    return -1;
}

/* the folder `dir` ("" the places) listed, the cursor on `select` (a name) if it is there */
static int go(const char *dir, const char *select) {
    int n, i;
    if (!dir[0]) {
        br.dir[0] = 0;
        list_places();
    } else {
        n = Emblem_DirList(dir, br.ent + 1, MAX_ENTRIES - 1);
        if (n < 0)
            return -1;
        snprintf(br.dir, sizeof br.dir, "%s", dir);
        snprintf(br.ent[0].name, sizeof br.ent[0].name, "..");
        br.ent[0].dir = 1;
        br.n = n + 1;
    }
    br.sel = br.top = 0;
    if (select)
        for (i = 0; i < br.n; i++)
            if (SDL_strcasecmp(br.ent[i].name, select) == 0) {
                br.sel = i;
                break;
            }
    br.rest = 0;
    drop_preview();
    return 0;
}

/* up a folder; from the Desktop's or Downloads' top back to the two, that one selected */
static void up(void) {
    static const char *const names[] = {"DESKTOP", "DOWNLOADS", NULL};
    char parent[PATH_MAX_U8], from[PATH_MAX_U8];
    char *slash;
    int is_top = 0, t;
    if (!br.dir[0])
        return;
    t = top_of(br.dir, &is_top);
    if (t < 0 || is_top) {
        go("", t >= 0 ? names[t] : NULL);
        return;
    }
    snprintf(parent, sizeof parent, "%.*s", (int)trimmed(br.dir), br.dir);
    for (slash = parent + strlen(parent); slash > parent && !Emblem_IsSep(*slash); slash--)
        ;
    if (!Emblem_IsSep(*slash))
        slash = NULL;
    if (!slash) {
        go("", NULL);
        return;
    }
    snprintf(from, sizeof from, "%s", slash + 1);
    *slash = 0;
    if (go(parent, from) != 0)
        go("", NULL);
}

void emb_browse_open(void) {
    char start[PATH_MAX_U8];
    const char *env = getenv("AC_EMBLEM_BROWSE_DIR");
    if (!br.ent) {
        br.ent = calloc(MAX_ENTRIES, sizeof *br.ent);
        br.place = calloc(32, sizeof *br.place);
    }
    br.loading = 0;
    br.msg_ticks = 0;
    br.prev_for = -1;
    if (!br.ent || !br.place)
        return;
    start[0] = 0;
    snprintf(br.script_top, sizeof br.script_top, "%s", env ? env : "");
    if (env && *env)
        snprintf(start, sizeof start, "%s", env);
    else
        snprintf(start, sizeof start, "%s", Host_Config()->emblem_folder);
    if (!start[0] || top_of(start, NULL) < 0 || go(start, NULL) != 0)   /* only inside the Desktop or Downloads */
        go("", NULL);
    Emblem_Log("emblem: import: the picture browser, in %s", br.dir[0] ? br.dir : "the places");
}

void emb_browse_close(void) {
    drop_preview();
    br.loading = 0;
}

static int is_up(int i) { return br.dir[0] && i == 0; }

static void path_of(int i, char *out) {
    if (!br.dir[0])
        snprintf(out, PATH_MAX_U8, "%s", br.place[i]);
    else
        join(out, br.dir, br.ent[i].name);
}

int emb_browse_tick(unsigned short held, unsigned short pressed, unsigned short act, EmblemImage *chosen) {
    char path[PATH_MAX_U8];
    int old = br.sel, r;
    (void)held;
    if (!br.ent || !br.place)
        return BROWSE_CLOSE;
    if (br.msg_ticks > 0)
        br.msg_ticks--;
    if (br.loading) {               /* the chosen picture, being read whole */
        r = Emblem_ImageRequested(br.load_ticket, chosen);
        if (r == 1) {
            const char *env = getenv("AC_EMBLEM_BROWSE_DIR");
            br.loading = 0;
            if (br.dir[0] && !(env && *env))   /* remembered for next time (a scripted run's folder is not) */
                {
                snprintf(Host_Config()->emblem_folder, sizeof Host_Config()->emblem_folder, "%s", br.dir);
                Host_ConfigSave();
            }
            return BROWSE_CHOSEN;
        }
        if (r < 0) {
            br.loading = 0;
            say("CANNOT READ THIS PICTURE");
            emb_sound(0);
        } else if (pressed & PAD_CIRCLE) {
            br.loading = 0;
            emb_sound(0);
        }
        return BROWSE_STAY;
    }
    if (br.n) {
        if (act & PAD_UP)
            br.sel = (br.sel + br.n - 1) % br.n;
        else if (act & PAD_DOWN)
            br.sel = (br.sel + 1) % br.n;
        else if (pressed & PAD_L1)
            br.sel = br.sel > LIST_ROWS ? br.sel - LIST_ROWS : 0;
        else if (pressed & PAD_R1)
            br.sel = br.sel + LIST_ROWS < br.n ? br.sel + LIST_ROWS : br.n - 1;
        if (br.sel != old)
            emb_sound(1);
    }
    if (pressed & PAD_CIRCLE)
        return BROWSE_CLOSE;
    if (pressed & PAD_TRIANGLE) {
        if (br.dir[0]) {
            up();
            emb_sound(1);
        } else {
            emb_sound(0);
        }
    } else if ((pressed & PAD_CROSS) && br.n) {
        if (is_up(br.sel)) {
            up();
            emb_sound(2);
        } else if (br.ent[br.sel].dir) {
            path_of(br.sel, path);
            if (go(path, NULL) == 0) {
                emb_sound(2);
            } else {
                say("CANNOT OPEN THIS FOLDER");
                emb_sound(0);
            }
        } else {
            path_of(br.sel, path);
            if (br.prev_state != PREV_SHOWN)
                drop_preview();     /* its request gives way to this one: asked for again if this is cancelled */
            br.load_ticket = Emblem_ImageRequest(path, 2048);
            br.loading = br.load_ticket != 0;
            emb_sound(2);
            Emblem_Log("emblem: import: chosen in the browser: %s", path);
            return BROWSE_STAY;     /* no preview asked for on this tick: it would replace the request */
        }
    }
    if (br.sel < br.top)
        br.top = br.sel;
    else if (br.sel >= br.top + LIST_ROWS)
        br.top = br.sel - (LIST_ROWS - 1);
    /* the picture under the cursor, once it rests there */
    if (br.sel != br.prev_for) {
        if (br.prev_state != PREV_NONE)
            drop_preview();
        br.rest = 0;
        br.prev_for = br.sel;
    } else if (br.n && !br.ent[br.sel].dir && br.prev_state == PREV_NONE && ++br.rest >= REST_TICKS) {
        path_of(br.sel, path);
        br.prev_ticket = Emblem_ImageRequest(path, PREVIEW);
        br.prev_state = br.prev_ticket ? PREV_READING : PREV_FAILED;
    }
    if (br.prev_state == PREV_READING) {
        r = Emblem_ImageRequested(br.prev_ticket, &br.prev);
        if (r == 1)
            br.prev_state = PREV_SHOWN;
        else if (r < 0)
            br.prev_state = PREV_FAILED;
    }
    return BROWSE_STAY;
}

/* a name as the game's font can show it: ASCII, the rest '?', at most `chars`, a long one cut with '~' */
static void shown_name(const char *in, char *out, int chars, int left) {
    char a[256];
    int n = 0, len;
    const unsigned char *s;
    for (s = (const unsigned char *)in; *s && n < (int)sizeof a - 1; s++) {
        if (*s >= 0x80) {           /* a UTF-8 sequence: one '?' */
            while ((s[1] & 0xC0) == 0x80)
                s++;
            a[n++] = '?';
        } else {
            a[n++] = (char)*s;
        }
    }
    a[n] = 0;
    len = n;
    for (n = 0; n < len; n++)       /* the game's font has a triangle where '\' is */
        if (a[n] == '\\')
            a[n] = '/';
    if (len <= chars)
        snprintf(out, (size_t)chars + 1, "%s", a);
    else if (left)                  /* a path: its end matters */
        snprintf(out, (size_t)chars + 1, "~%s", a + len - (chars - 1));
    else
        snprintf(out, (size_t)chars + 1, "%.*s~", chars - 1, a);
}

static const char *button(const char *pad, const char *key, int keyboard, char *buf, int size) {
    return keyboard ? emb_key_name(key, buf, size) : pad;
}

/* text centred in the preview window, broken at spaces into lines of at most 16 characters (the 6 x 8 font) */
static void preview_text(const char *s, uint32_t c) {
    char lines[3][20];
    int n = 0, len, i;
    while (*s && n < 3) {
        len = (int)strlen(s);
        if (len > 16) {
            for (len = 16; len > 0 && s[len] != ' '; len--)
                ;
            if (len == 0)
                len = 16;
        }
        snprintf(lines[n++], sizeof lines[0], "%.*s", len, s);
        s += len;
        while (*s == ' ')
            s++;
    }
    for (i = 0; i < n; i++)
        emb_text_font(PREVIEW_X + (PREVIEW - (int)strlen(lines[i]) * 6) / 2, PREVIEW_Y + 48 - 5 * (n - 1) + 10 * i,
                      lines[i], 6, c);
}

void emb_browse_draw(int keyboard) {
    char line[64], name[64], k[16];
    int i, y;
    if (!br.ent || !br.place)
        return;
    /* the list, the selected row lit by the garage menus' orange bar, the menus' triangles where it goes on */
    emb_imp_hud_win(8, 40, 180, 196);
    shown_name(br.dir[0] ? br.dir : "DESKTOP, DOWNLOADS", line, 18, 1);   /* (the 8 x 8 font: its colon is one) */
    emb_text_font(16, 48, line, 8, EMB_IMP_DIM);
    for (i = 0; i < LIST_ROWS && br.top + i < br.n; i++) {
        int e = br.top + i;
        uint32_t c = is_up(e) && e != br.sel ? EMB_IMP_DIM : EMB_IMP_TEXT;
        y = LIST_Y + i * ROW_H;
        if (e == br.sel)
            emb_imp_bar(15, y - 3, 166, 13);
        if (is_up(e)) {
            snprintf(name, sizeof name, ".. (UP)");
        } else {
            shown_name(br.ent[e].name, name, br.ent[e].dir ? NAME_CHARS - 1 : NAME_CHARS, 0);
            if (br.ent[e].dir && br.dir[0])
                strcat(name, "/");
        }
        emb_text_font(LIST_X + 4, y, name, 6, c);
    }
    if (br.n <= 1 && br.dir[0])
        emb_text_font(LIST_X + 4, LIST_Y + ROW_H, "NO PICTURES HERE", 6, EMB_IMP_DIM);
    if (br.top > 0)
        emb_imp_tri(162, 34, 0);
    if (br.top + LIST_ROWS < br.n)
        emb_imp_tri(162, 227, 1);
    /* the picture under the cursor (or a message) */
    emb_imp_hud_win(196, 40, 120, 120);
    if (br.msg_ticks > 0) {
        preview_text(br.msg, EMB_IMP_TEXT);
    } else if (br.loading) {
        preview_text("READING...", EMB_IMP_TEXT);
    } else if (br.prev_state == PREV_SHOWN && br.prev.rgba) {
        emb_imp_picture(PREVIEW_X + (PREVIEW - br.prev.w) / 2, PREVIEW_Y + (PREVIEW - br.prev.h) / 2, br.prev.rgba,
                        br.prev.w, br.prev.h);
    } else if (br.n && br.ent[br.sel].dir) {
        preview_text("FOLDER", EMB_IMP_DIM);
    } else if (br.prev_state == PREV_READING) {
        preview_text("READING...", EMB_IMP_DIM);
    } else if (br.prev_state == PREV_FAILED) {
        preview_text("CANNOT READ IT", EMB_IMP_DIM);
    }
    /* what it is, and the buttons, in a window of their own */
    emb_imp_hud_win(196, 164, 120, 72);
    if (br.prev_state == PREV_SHOWN && br.msg_ticks <= 0) {
        snprintf(line, sizeof line, "%d X %d", br.prev.src_w, br.prev.src_h);
        emb_text_font(206, 175, line, 6, EMB_IMP_TEXT);
    }
    if (keyboard) {
        snprintf(line, sizeof line, "%-6sOPEN", button("X", "cross", 1, k, sizeof k));
        emb_text_font(206, 188, line, 6, EMB_IMP_TEXT);
        snprintf(line, sizeof line, "%-6sUP", button("^", "triangle", 1, k, sizeof k));
        emb_text_font(206, 198, line, 6, EMB_IMP_TEXT);
        snprintf(line, sizeof line, "%-6sCLOSE", button("O", "circle", 1, k, sizeof k));
        emb_text_font(206, 208, line, 6, EMB_IMP_TEXT);
    } else {
        emb_imp_pad_glyph(204, 184, 5);
        emb_text_font(222, 188, "OPEN", 6, EMB_IMP_TEXT);
        emb_imp_pad_glyph(254, 184, 6);
        emb_text_font(272, 188, "UP", 6, EMB_IMP_TEXT);
        emb_imp_pad_glyph(204, 200, 4);
        emb_text_font(222, 204, "CLOSE", 6, EMB_IMP_TEXT);
    }
    snprintf(line, sizeof line, "%s %s PAGE", button("L1", "l1", keyboard, k, sizeof k),
             keyboard ? emb_key_name("r1", name, sizeof name) : "R1");
    emb_text_font(206, 219, line, 6, EMB_IMP_TEXT);
}
