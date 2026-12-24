/* The garage's emblem editor tools (docs/EMBLEM_TOOLS.md): undo and redo, mirror drawing, a colour pick, panning, a
 * grid, the disc's other emblems as sample pages and an image import, added to the game's own paint screen (FDAT_201) on
 * inputs the game never reads (the stick clicks, the right stick, Ctrl+Z / Ctrl+Y / Ctrl+O, a file dropped on the
 * window) and on the picker's R1 past its last page. The hooks in games/ac1/src/fdat201/fdat201.c call these; with
 * [Garage] emblem_tools=0 each returns at once and writes nothing, so the editor is the game's own byte for byte. The
 * hooks read the game's memory; only the tools' actions (an undo, a pick, a mirrored stroke) write it, as the player
 * asks.
 *
 * This header is included by FDAT_201's staged C: plain C types only. host/emblem/emblem_*.c share the rest through
 * emblem_int.h. */
#ifndef HOST_EMBLEM_H
#define HOST_EMBLEM_H

/* the core ("emblem tools: core" in fdat201.c) */
/* func_80068A20's end: the editor opened on an emblem (its task, the palette D_8017E5D8, the sound bank D_801A2318) */
void port_emblem_open(void *editor, void *palette, void *vab);
/* func_80068C08 (the paint step: the canvas has the pad), at its start and its end; pad is D_801A2568 */
void port_emblem_paint_pre(void *editor, unsigned int pad);
void port_emblem_paint_post(void *editor, unsigned int pad);
/* func_8006C554's end, the canvas drawn: the editor, the address of the ordering-table entry the list reaches after
 * the canvas's (its depth 8), and where HUD frame 1's (0, 0) lands in that list (its rectangle less its offset) */
void port_emblem_canvas(void *editor, unsigned int next_entry, int x0, int y0);

/* the extra sample pages ("emblem tools: samples" in fdat201.c, host/emblem/emblem_samples.c): the picker's
 * R1 / L1 step through pages 0-1 (MENU_TIM.T entries 8 and 9, the game's), then Saved emblems (the player's saved ones,
 * sixteen a page), the ranking's Ravens and the From Software emblem the game never shows (entry 10), and the mission
 * opponents' emblems found only in RTIM.T. The editor is func_8006A3EC's task: its page at 0xCA, its grid's column,
 * scroll and row at 0xC6, 0xC5 and 0xC7, the prompt's answer at 0xC4 (2 asking, 0 yes, 1 no). */
int port_emblem_sample_last(void);          /* the last page: 1 with the tools or the pages off (the game's own) */
int port_emblem_sample_load(int page);      /* 1: the port put the page in VRAM; 0: the game loads entry page + 8 */
int port_emblem_sample_open(void *editor);  /* the picker opening: a page to load again (VRAM holds another), or -1 */
void port_emblem_sample_tick(void *editor); /* after the picker's step: its arrows, a short page's cursor, the hint */
int port_emblem_sample_scroll_max(void *editor);   /* the grid's last scroll (0xC5) on this page: 2, the game's, when full */
/* func_8006ABA4, a sample loaded into the editor's picture (its CLUT line in `pal`, which the game then copies into the
 * editor's palette): on an added page, the texels of an entry the console showed clear (0x0000) become clear; from My
 * emblems the colours as saved */
void port_emblem_sample_loaded(void *editor, unsigned short *pal);
/* Square in the picker: 1 when the cell is one of Saved emblems (the game's yes/no then asks to delete it), else 0 */
int port_emblem_sample_delete_ask(void *editor);
/* func_8006ABA4's start, the delete's answer: yes deletes it and answers the game's step "no" (back to the picker);
 * a page to load again (the page shown, which may move back), or -1 */
int port_emblem_sample_answered(void *editor);

/* the emblem menu's added rows ("emblem tools: menu" in fdat201.c, host/emblem/emblem_import.c): the menu
 * (func_80068FBC) is ZOOM UNDO CLEAR SAMPLE, then IMPORT and SAVE (each while its tool is on), then APPLY CANCEL; with
 * neither, the game's six rows */
int port_emblem_menu_open(void);            /* the menu's window opening: its rows latched, its height */
int port_emblem_menu_rows(void);            /* its rows, as it opened: 6 to 8 */
int port_emblem_menu_h(void);               /* its window's height, as it opened (its closes): rows x step */
int port_emblem_menu_step(void);            /* a row's height: 0x18, the game's; 0x15 with eight (the seven's height) */
int port_emblem_menu_extra(int k);          /* the added row k's kind: 0 IMPORT, 1 SAVE */
int port_emblem_menu_case(int row);         /* the game's case for a row (IMPORT's is 6, SAVE's 7) */
void port_emblem_menu_import(void *editor); /* IMPORT chosen: the picture browser opens at the next paint step */
void port_emblem_menu_save(void *editor);   /* SAVE chosen: the emblem as it is goes to Saved emblems */

/* host/emblem/emblem_host.c: pad 1's buttons each blank, kept from the game while the image import has them (and until
 * they are released) */
unsigned short port_emblem_game_pad(unsigned short mask);

/* a soft reset (host/emblem/emblem_host.c): nothing of the editor that was open is kept */
void port_emblem_reset(void);

#endif /* HOST_EMBLEM_H */
