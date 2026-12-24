/* What the emblem tools (docs/EMBLEM_TOOLS.md) need of the host: inputs the game never sees, files and pictures, the
 * disc, and checks on the game's 32-bit addresses. emblem_host.c and emblem_image.c implement it over SDL3. */
#ifndef HOST_EMBLEM_HOST_H
#define HOST_EMBLEM_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "host/host.h"

/* ---- the game's memory: the PS1 arena is linked below 2 GB (psyq/ps1mem.h), so an address is its own pointer -------- */
#define PSX_PTR(addr) ((void *)(uintptr_t)(uint32_t)(addr))
#define PSX_ADDR(ptr) ((uint32_t)(uintptr_t)(ptr))
int Emblem_MemValid(uint32_t addr, uint32_t size);   /* inside Ps1_Ram, Ps1_Heap or the scratchpad */

void Emblem_Log(const char *fmt, ...);               /* a line of the diagnostic log (the newline added) */

/* ---- inputs ------------------------------------------------------------------------------------------------------- */
/* pad 1 as FDAT_201 tests it (PadRead's order: the reply's two bytes swapped) */
#define PAD_L2       0x0001
#define PAD_R2       0x0002
#define PAD_L1       0x0004
#define PAD_R1       0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE   0x0020
#define PAD_CROSS    0x0040
#define PAD_SQUARE   0x0080
#define PAD_SELECT   0x0100
#define PAD_START    0x0800
#define PAD_UP       0x1000
#define PAD_RIGHT    0x2000
#define PAD_DOWN     0x4000
#define PAD_LEFT     0x8000
#define PADX_L3      0x0200
#define PADX_R3      0x0400

/* the stick clicks' keys: I, J, K and L are the keyboard's right stick (host/input.c) */
#define EMBLEM_KEY_L3 SDL_SCANCODE_N
#define EMBLEM_KEY_R3 SDL_SCANCODE_M
#define EMBLEM_KEY_L3_NAME "N"
#define EMBLEM_KEY_R3_NAME "M"

/* Events of the inputs the paint screen does not use: a tap of a stick click (pressed and released alone), the right
 * stick flicked aside (repeated while held), Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z) and Ctrl+O. */
enum { PADX_EV_L3, PADX_EV_R3, PADX_EV_FLICK_LEFT, PADX_EV_FLICK_RIGHT, PADX_EV_UNDO, PADX_EV_REDO, PADX_EV_OPEN,
       PADX_EV_COUNT };
void Emblem_TakeEvents(int counts[PADX_EV_COUNT]);   /* those of the last 4 blanks not taken yet, and drops them */
void Emblem_RightStick(int *x, int *y);              /* -127..127 */
void Emblem_ArmChords(void);                         /* the Ctrl chords count for the next 4 blanks (each paint step) */
int Emblem_ControllerConnected(void);                /* else the keyboard's keys are named */

/* host/host.c and host/input.c */
union SDL_Event;
void Host_EmblemInit(void);                          /* takes the pad filter (psyq/libapi.c) */
void Host_EmblemReset(void);                         /* a soft reset */
int Host_EmblemHandleEvent(const union SDL_Event *ev);   /* a chord or a dropped file: 1 if it was taken */
int Host_EmblemHoldsKeyboard(const bool *keys);      /* Ctrl is held on the canvas: the keyboard's pad keys are not the game's */

/* ---- files (UTF-8 paths) ------------------------------------------------------------------------------------------- */
#ifdef _WIN32
#define EMBLEM_SEP "\\"
#define EMBLEM_TRASH_NAME "the Recycle Bin"
#else
#define EMBLEM_SEP "/"
#define EMBLEM_TRASH_NAME "its deleted/ folder"
#endif
int Emblem_IsSep(int c);
int Emblem_PathNCmp(const char *a, const char *b, size_t n);   /* case aside on Windows */
int Emblem_FileRead(const char *path, uint8_t **data, size_t *n);   /* at most 1 MB, free()d by the caller: 0 */
int Emblem_FileWrite(const char *path, const void *data, size_t n);
int Emblem_FileExists(const char *path);
int Emblem_MakeDir(const char *dir);
/* a file to the Recycle Bin; elsewhere into a folder "deleted" beside it. 0 once it is gone from its folder */
int Emblem_FileTrash(const char *path);
/* a whole file of the game's disc ("\\GG\\MS\\MENU_TIM.T;1"), free()d by the caller: 0 */
int Emblem_CdReadFile(const char *path, uint8_t **data, uint32_t *size);

/* the folders and pictures in a folder (hidden ones left out; folders first, each group by name): how many, or -1 */
typedef struct EmblemDirEntry { char name[128]; int dir; } EmblemDirEntry;
int Emblem_DirList(const char *dir, EmblemDirEntry *out, int max);
int Emblem_KnownFolder(int which, char *out, int size);   /* 0 Pictures, 1 Desktop, 2 Downloads, 3 Documents: 0 if found */

/* ---- pictures ------------------------------------------------------------------------------------------------------ */
/* Read by Windows' imaging component there (PNG, JPEG, BMP, GIF, TIFF and the installed codecs, upright by their EXIF
 * orientation), elsewhere by SDL (PNG and BMP, and JPEG where the SDL it is built with reads it). */
typedef struct EmblemImage {
    int w, h;                 /* as read: at most the size asked for */
    uint8_t *rgba;            /* straight 8-bit RGBA rows */
    char name[96];            /* the file's name */
    int src_w, src_h;         /* the picture's own size */
} EmblemImage;
int Emblem_ImageLoad(const char *path, EmblemImage *out);   /* now, at most 2048 a side: 0 on success */
void Emblem_ImageFree(EmblemImage *im);
int Emblem_ImageDialog(void);                        /* the open dialog, the game running on behind it: 0 if it opens */
int Emblem_ImageBusy(void);                          /* the dialog is open or a picture is being read */
/* a picture the dialog or a drop brought: 1 and *out; one dropped and not taken within 3 seconds is let go */
int Emblem_ImageTake(EmblemImage *out, int *dropped);
void Emblem_ImageDrop(const char *path);             /* a file dropped onto the window, read on a thread of its own */
/* a picture read on a thread of its own, the latest request first: a ticket (0: none); then 1 and *out once it is read,
 * 0 while it is not, -1 if it cannot be or a later request replaced it */
int Emblem_ImageRequest(const char *path, int max_side);
int Emblem_ImageRequested(int ticket, EmblemImage *out);

#endif /* HOST_EMBLEM_HOST_H */
