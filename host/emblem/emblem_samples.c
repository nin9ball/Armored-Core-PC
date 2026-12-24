/* The emblem tools' extra sample pages (docs/EMBLEM_TOOLS.md, [Garage] emblem_samples, emblem_library). The game's
 * SAMPLE picker (FDAT_201's func_8006A3EC) shows two sheets of sixteen, switched with R1 and L1: its page (the editor's
 * 0xCA, counted from 0 here, from 1 on screen) is MENU_TIM.T entry page + 8, loaded to VRAM at (960, 0) with its sixteen
 * CLUT lines at (336, 240). After the game's two pages come, each put in VRAM here as a sheet of its own:
 *   - Saved emblems (emblem_library.c, [Garage] emblem_library): the player's saved emblems, sixteen a page, newest first.
 *     Cross loads one as the game loads a sample (its "Load the sample?" first), with the colours as saved; Square asks
 *     the game's yes/no to delete it (port_emblem_sample_delete_ask, port_emblem_sample_answered). Only these pages
 *     delete: the disc's emblems never;
 *   - the Ravens ([Garage] emblem_samples): MENU_TIM.T entry 10, the ranking's fifteen Ravens and the sixteenth emblem
 *     of that sheet, "From Software", which nothing in the game shows;
 *   - the mission emblems: the opponents' emblems found only in RTIM.T (two pictures: the other four the opponents carry
 *     are the ranking sheet's bit for bit).
 * Clear as the console shows it: a CLUT colour of 0x0000 is clear on the console. Four Ravens and both mission emblems
 * use one among entries 1-15, where the game's load (func_8006ABA4, entries 1-15) would give opaque black; loaded from
 * their pages those texels become clear (port_emblem_sample_loaded). The mermaid's colour 0 is a real colour where an
 * emblem's 0 is clear: it swaps places with her clear entry as the page is built (emb_fold_colour0). A saved emblem's
 * black is black: its page shows it as 0x0421 (0x0000 would be clear in the picker's sprites) and the load takes the
 * colours as saved.
 * On black: the game's samples are pictures on solid grounds, these have clear ones, through which the menu under the
 * picker's window would show. On the added pages the CLUT lines' entry 0 in VRAM is an opaque black (0x0421, as the
 * game's samples use), so the cells are drawn on black and a last page's empty cells are black squares; the load reads
 * entries 1-15, and the editor's own CLUT is rebuilt from RAM at each step, so nothing of that reaches the emblem.
 * The picker's arrows show for the pages there are; on a page of fewer than sixteen the cursor stays on its emblems (the
 * grid scrolls no further than its rows: port_emblem_sample_scroll_max), and the hint line names the page while the
 * picker has the pad. With the pages off (or the tools) the hooks keep the game's two pages; the one exception is an
 * added page still in VRAM when the picker opens on another (the editor opened again starts on page 0): the picker's
 * page is loaded again, by the game's own call where it is the game's. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/emblem/emblem.h"
#include "host/emblem/emblem_disc.h"
#include "host/emblem/emblem_int.h"
#include "host/emblem/emblem_host.h"

typedef struct { int16_t x, y, w, h; } EmbRect;   /* libgpu's RECT */
int LoadImage(EmbRect *r, uint32_t *p);
int DrawSync(int mode);

#define FIRST_ADDED 2   /* the first page after the game's two */

enum { PG_GAME, PG_MINE, PG_RAVENS, PG_MISSION, PG_NONE };

static struct {
    int tried, n;               /* read once: the mission emblems (n of them) */
    EmbCell cells[16];
    int ravens;                 /* the ranking's sheet was read */
    EmbCell rav[16];
    int kinds[2], nkinds;       /* the disc's added pages, in order: PG_RAVENS, PG_MISSION */
} disc;
static int vram_page = -1;      /* the page last loaded to the sheet by a picker hook (-1: none yet, the game's own) */
static unsigned vram_gen;       /* Saved emblems as that page showed them */
static struct { int i; char file[128]; } pending = {-1, ""};   /* Saved emblems' delete being asked */

void port_emblem_samples_reset(void) {
    vram_page = -1;
    pending.i = -1;
}

static int samples_on(void) { return emb_setting(EMB_SAMPLES); }
static int mine_on(void) { return emb_setting(EMB_LIBRARY); }
static int pages_on(void) { return samples_on() || mine_on(); }
static int mine_pages(void) { return mine_on() ? (emb_library_count() + 15) / 16 : 0; }

/* the disc's emblems: the sample and ranking sheets (MENU_TIM.T 8-10), and RTIM.T scanned for the mission emblems, those
 * on the sheets left out */
static void find_disc(void) {
    uint8_t *menu = NULL, *rtim = NULL;
    uint32_t nmenu = 0, nrtim = 0;
    EmbCell known[48];
    int e, nk = 0, i, folded = 0;
    if (disc.tried)
        return;
    disc.tried = 1;
    if (Emblem_CdReadFile("\\GG\\MS\\MENU_TIM.T;1", &menu, &nmenu) == 0) {
        for (e = 8; e <= 10; e++) {
            const uint8_t *p;
            size_t len;
            if (emb_t_entry(menu, nmenu, e, &p, &len) == 0) {
                emb_sheet_cells(p, len, known + nk);
                nk += 16;
                if (e == 10) {
                    memcpy(disc.rav, known + nk - 16, sizeof disc.rav);
                    disc.ravens = 1;
                }
            }
        }
    }
    if (Emblem_CdReadFile("\\GG\\COM\\RTIM.T;1", &rtim, &nrtim) == 0)
        disc.n = emb_scan_opponents(rtim, nrtim, known, nk, disc.cells, 16);
    for (i = 0; i < disc.n; i++)
        folded += emb_fold_colour0(&disc.cells[i]) != 0;
    if (disc.ravens)
        disc.kinds[disc.nkinds++] = PG_RAVENS;
    if (disc.n)
        disc.kinds[disc.nkinds++] = PG_MISSION;
    Emblem_Log("emblem: samples: %d mission emblems not on the sample or ranking sheets (RTIM.T %s, %u bytes; %d folded "
             "to fifteen colours and clear)", disc.n, rtim ? "read" : "not found", nrtim, folded);
    free(menu);
    free(rtim);
}

/* what a page holds: its kind, and for an added page its first emblem and how many (sixteen on a full page) */
static int page_of(int page, int *first, int *count) {
    int k = page - FIRST_ADDED, m = mine_pages();
    *first = 0;
    *count = 16;
    if (page < FIRST_ADDED)
        return PG_GAME;
    if (k < m) {
        *first = 16 * k;
        *count = emb_library_count() - *first < 16 ? emb_library_count() - *first : 16;
        return PG_MINE;
    }
    k -= m;
    if (samples_on()) {
        find_disc();
        if (k < disc.nkinds) {
            if (disc.kinds[k] == PG_MISSION)
                *count = disc.n;
            return disc.kinds[k];
        }
    }
    *count = 0;
    return PG_NONE;
}

int port_emblem_sample_last(void) {
    if (!pages_on())
        return 1;
    if (samples_on())
        find_disc();
    return FIRST_ADDED - 1 + mine_pages() + (samples_on() ? disc.nkinds : 0);
}

/* a saved emblem as a sheet's cell: its colours to BGR555 (black shown as 0x0421, which the picker's sprites draw) */
static void mine_cell(const EmbLibItem *it, EmbCell *c) {
    int i;
    for (i = 0; i < 16; i++) {
        uint16_t v = (uint16_t)(it->pal[i][0] | it->pal[i][1] << 5 | it->pal[i][2] << 10);
        c->pal[i] = v ? v : 0x0421;
    }
    memcpy(c->img, it->image, sizeof c->img);   /* the editor's bytes are the sheet's texels: even x low, 16 halfwords a row */
}

int port_emblem_sample_load(int page) {
    static uint16_t sheet[256][64], clut[16][16];
    EmbRect rs = {960, 0, 64, 256}, rc = {336, 240, 16, 16};
    int k, y, kind, first, count;
    vram_page = page;
    vram_gen = emb_library_gen();
    if (page < FIRST_ADDED || !pages_on())
        return 0;   /* the game's own call: MENU_TIM.T entry page + 8 */
    kind = page_of(page, &first, &count);
    memset(sheet, 0, sizeof sheet);
    memset(clut, 0, sizeof clut);
    for (k = 0; k < count && k < 16; k++) {
        EmbCell mine;
        const EmbCell *c = &mine;
        if (kind == PG_MINE)
            mine_cell(emb_library_item(first + k), &mine);
        else
            c = kind == PG_RAVENS ? &disc.rav[k] : &disc.cells[k];
        memcpy(clut[k], c->pal, sizeof clut[k]);
        for (y = 0; y < 64; y++)
            memcpy(&sheet[64 * (k >> 2) + y][16 * (k & 3)], c->img + y * 16, 32);
    }
    for (k = 0; k < 16; k++)
        clut[k][0] = 0x0421;   /* on black, and the empty cells black squares */
    LoadImage(&rc, (uint32_t *)clut);
    LoadImage(&rs, (uint32_t *)sheet);
    DrawSync(0);
    if (kind == PG_MINE)
        Emblem_Log("emblem: samples: page %d, Saved emblems %d-%d of %d", page + 1, first + 1, first + count,
                 emb_library_count());
    else if (kind == PG_RAVENS)
        Emblem_Log("emblem: samples: page %d, the Ravens", page + 1);
    else
        Emblem_Log("emblem: samples: page %d, the mission emblems (%d)", page + 1, count);
    return 1;
}

int port_emblem_sample_open(void *editor) {
    uint8_t *ed = editor;
    int page, last;
    if (!pages_on() || !ed || !Emblem_MemValid(PSX_ADDR(ed), 0xCC))
        return -1;
    if (mine_on())
        emb_library_scan();         /* files saved, deleted or added since */
    page = ed[0xCA];
    last = port_emblem_sample_last();
    if (page > last) {              /* fewer of Saved emblems than when the picker was last open */
        page = last;
        ed[0xCA] = (uint8_t)page;
    }
    if (vram_page < FIRST_ADDED && page < FIRST_ADDED)
        return -1;                  /* the sheet in VRAM is one of the game's pages: as the game left it */
    if (page == vram_page && (page < FIRST_ADDED || vram_gen == emb_library_gen()))
        return -1;
    Emblem_Log("emblem: samples: the picker opens on page %d where VRAM holds %s page %d: loaded again", page + 1,
             page == vram_page ? "an older" : "", vram_page + 1);
    return page;
}

/* the grid's cell under the cursor: its column (0xC6), its scroll (0xC5, rows) and the row on screen (0xC7, 0 or 1) */
static int cursor_index(const uint8_t *ed) { return (int8_t)ed[0xC6] + ed[0xC5] * 4 + (int8_t)ed[0xC7] * 4; }

/* the rows the grid may scroll on this page: 2 on a full page (four rows, two shown), fewer on a short one */
static int scroll_max(int count) {
    int rows = (count + 3) / 4;
    return rows > 2 ? rows - 2 : 0;
}

int port_emblem_sample_scroll_max(void *editor) {
    uint8_t *ed = editor;
    int first, count;
    if (!pages_on() || !ed || !Emblem_MemValid(PSX_ADDR(ed), 0xCC))
        return 2;   /* the game's own */
    page_of(ed[0xCA], &first, &count);
    return count >= 16 ? 2 : scroll_max(count);
}

static uint8_t *part(uint8_t *ed, int off) {
    uint32_t a = *(uint32_t *)(ed + off);
    return Emblem_MemValid(a, 4) ? (uint8_t *)PSX_PTR(a) : NULL;
}

static void show(uint8_t *ed, int off, int on) {
    uint8_t *p = part(ed, off);
    if (p)
        p[2] = (uint8_t)on;
}

void port_emblem_sample_loaded(void *editor, unsigned short *pal) {
    uint8_t *ed = editor;
    uint32_t img;
    int n, i, first, count, kind;
    if (!pages_on() || !ed || !pal || !Emblem_MemValid(PSX_ADDR(ed), 0xCC) || ed[0xCA] < FIRST_ADDED)
        return;   /* the game's own pages load as the game loads them */
    kind = page_of(ed[0xCA], &first, &count);
    if (kind == PG_MINE) {          /* the colours as saved (the game copies entries 1-15 from `pal` after this) */
        const EmbLibItem *it = cursor_index(ed) < count ? emb_library_item(first + cursor_index(ed)) : NULL;
        if (it) {
            for (i = 1; i < 16; i++)
                pal[i] = (unsigned short)(it->pal[i][0] | it->pal[i][1] << 5 | it->pal[i][2] << 10);
            Emblem_Log("emblem: samples: %s loaded from Saved emblems", it->file);
        }
        return;
    }
    img = *(uint32_t *)(ed + 0x88);
    if (!Emblem_MemValid(img, 0x800))
        return;
    n = emb_clear_transparent((uint8_t *)PSX_PTR(img), pal);
    if (n)
        Emblem_Log("emblem: samples: %d pixels of colours the console shows clear made clear", n);
}

int port_emblem_sample_delete_ask(void *editor) {
    uint8_t *ed = editor;
    const EmbLibItem *it;
    int first, count, index;
    if (!mine_on() || !ed || !Emblem_MemValid(PSX_ADDR(ed), 0xCC) || page_of(ed[0xCA], &first, &count) != PG_MINE)
        return 0;                   /* Square does nothing elsewhere, as in the game */
    index = cursor_index(ed);
    if (index >= count || !(it = emb_library_item(first + index)))
        return 0;
    pending.i = first + index;
    snprintf(pending.file, sizeof pending.file, "%s", it->file);
    Emblem_Log("emblem: library: asks to delete %s", it->file);
    return 1;
}

int port_emblem_sample_answered(void *editor) {
    uint8_t *ed = editor;
    const EmbLibItem *it;
    int page, m;
    if (pending.i < 0 || !ed || !Emblem_MemValid(PSX_ADDR(ed), 0xCC) || ed[0xC4] == 2)
        return -1;                  /* no delete asked, or the yes/no still open */
    if (ed[0xC4] != 0) {
        Emblem_Log("emblem: library: kept %s", pending.file);
        pending.i = -1;
        return -1;
    }
    it = emb_library_item(pending.i);
    if (it && strcmp(it->file, pending.file) == 0)
        emb_library_delete(pending.i);
    pending.i = -1;
    ed[0xC4] = 1;                   /* the game's step then goes back to the picker, as after a "no" */
    page = ed[0xCA];                /* one of Saved emblems' pages: if it went with the emblem, the last one left, or the
                                       game's second page when none are */
    m = mine_pages();
    if (page - FIRST_ADDED >= m)
        page = m ? FIRST_ADDED + m - 1 : FIRST_ADDED - 1;
    ed[0xCA] = (uint8_t)page;
    return page;
}

void port_emblem_sample_tick(void *editor) {
    static const char *const names[2] = {"SAMPLES 1", "SAMPLES 2"};
    uint8_t *ed = editor;
    int page, last, index, kind, first, count;
    char keys[24], action[40], k2[16];
    if (!pages_on() || !ed || !Emblem_MemValid(PSX_ADDR(ed), 0xCC))
        return;
    last = port_emblem_sample_last();
    page = ed[0xCA];
    if (page > last)
        return;
    show(ed, 0xB4, page > 0);       /* the grid's arrows: L1 back on the left, R1 on on the right */
    show(ed, 0xB0, page > 0);
    show(ed, 0xB8, page < last);
    show(ed, 0xAC, page < last);
    kind = page_of(page, &first, &count);
    if (count < 16 && count > 0) {  /* a short page: the cursor stays on its emblems, the grid within its rows */
        int rows = (count + 3) / 4, smax = scroll_max(count), at;
        if (ed[0xC5] > smax) {
            ed[0xC5] = (uint8_t)smax;
            *(uint16_t *)(ed + 0xC8) = (uint16_t)(smax * 0x44);
        }
        if (rows == 1)
            ed[0xC7] = 0;
        at = (ed[0xC5] + (int8_t)ed[0xC7]) * 4;
        if ((int8_t)ed[0xC6] > count - 1 - at)
            ed[0xC6] = (uint8_t)(count - 1 - at);
        show(ed, 0xBC, ed[0xC5] > 0);
        show(ed, 0xC0, ed[0xC5] < smax);
    }
    index = cursor_index(ed);
    if (Emblem_ControllerConnected()) {
        snprintf(keys, sizeof keys, "L1 R1");
        snprintf(k2, sizeof k2, "SQUARE");
    } else {   /* the keyboard's keys for them */
        char a[8], b[8];
        snprintf(keys, sizeof keys, "%s %s", emb_key_name("l1", a, sizeof a), emb_key_name("r1", b, sizeof b));
        emb_key_name("square", k2, sizeof k2);
    }
    if (kind == PG_MINE)
        snprintf(action, sizeof action, "PAGE %d/%d SAVED", page + 1, last + 1);
    else if (kind == PG_RAVENS)
        snprintf(action, sizeof action, "PAGE %d/%d %s", page + 1, last + 1, index == 15 ? "FROM SOFTWARE" : "RAVENS");
    else if (kind == PG_MISSION)
        snprintf(action, sizeof action, "PAGE %d/%d MISSION EMBLEMS", page + 1, last + 1);
    else
        snprintf(action, sizeof action, "PAGE %d/%d %s", page + 1, last + 1, names[page < 2 ? page : 1]);
    emb_hint_banner(keys, action);
    if (kind == PG_MINE && index < count)   /* and the delete */
        emb_hint_banner_more(k2, "DELETE");
}
