#ifndef HOST_THEATRE_THEATRE_H
#define HOST_THEATRE_THEATRE_H

#include <stddef.h>
#include <stdint.h>

/* Theatre mode: every single-player mission can be recorded and watched again from any angle.
 *
 * Recording: the mission engine calls Theatre_Tick as each tick's scene update starts, and the host's mixer
 * calls Theatre_Audio; host/theatre/film.c keeps them. Watching: Theatre_Watch holds the game, puts recorded
 * ticks into its memory, has the engine draw them, and puts the game's own state back at the end. */

#define THEATRE_ACTORS 16

typedef struct TheatreActor {
    uint32_t key;        /* 0: the slot is empty */
    int16_t pos[3];
    int16_t model;
    int16_t ground;      /* height of the floor under it, 0x7FFF: none */
} TheatreActor;

typedef struct TheatreDraw {
    const int16_t *cam;  /* eye and look-at point in place of the recorded camera, or NULL */
    double zoom;         /* 1 = the game's own field of view */
    int num, den;        /* between the last two ticks captured */
    int clean;           /* without the HUD and messages */
    int show_player;     /* the parts a cockpit view hides are drawn */
    int32_t area;        /* the map area the camera was last in, or -1: the recorded one */
    int32_t area_found;  /* out: the area the picture was drawn from */
} TheatreDraw;

/* What a mission engine offers (fdat202.c: Ac1_TheatreEngine). */
typedef struct TheatreEngine {
    void (*begin)(void);   /* a session starts: keep drawing state that is outside the recorded memory */
    void (*end)(void);
    /* The memory holds a tick: takes its poses. `prev`: as the tick before the one drawn next. */
    void (*capture)(const int16_t cam[8], uint32_t tick, int prev);
    void (*draw)(TheatreDraw *d);
    void (*actors)(TheatreActor out[THEATRE_ACTORS]);
    /* A line against the map: 1 and `to` moved to the hit. May write the game's memory. */
    int (*cast)(const int from[3], int to[3]);
    /* The two draw buffers: ordering table and packet area in native addresses, and the clip in VRAM. */
    void (*buffer)(int i, uintptr_t *ot, uintptr_t *pk0, uintptr_t *pk1, int16_t clip[4]);
    int (*mission)(void);
} TheatreEngine;

extern const TheatreEngine Ac1_TheatreEngine;

/* ---- the engine's hooks ---- */
void Theatre_MissionBegin(void);
void Theatre_Tick(const int16_t cam[8], int cockpit);
void Theatre_MissionEnd(void); /* the mission's loop is over; may offer the replay */
void Theatre_Audio(const int16_t *stereo, int frames);

/* ---- the host's side ---- */
int Theatre_CanWatch(void);          /* there is a film to watch, in memory or saved */
void Theatre_Request(void);          /* list them when the game is held next */
int Theatre_RunRequest(void);        /* called where the host holds the game; 1 when a session ran */
int Theatre_Active(void);            /* a session runs */
unsigned long long Theatre_Picture(void); /* pictures of it so far (the clock of --theatre-press) */
void Theatre_Escape(void);           /* the Escape key, during a session */
int Theatre_LoadFilm(const char *path, uint32_t *mission, char *msg, size_t msg_size); /* reads and shows it */
void Theatre_SoftReset(void);        /* the game starts over: the recording ends */

/* Command line options for tests (host.c lists them). Returns how many arguments were taken, 0 when `name` is not
 * one, -1 for a bad value. value may be NULL. */
int Theatre_Option(const char *name, const char *value, const char *shot_dir);

/* The bar drawn over the picture (host/overlay.c). */
typedef struct TheatreView {
    int visible;
    int bar;
    double pos, len;       /* seconds */
    int state;             /* 0 paused, 1 forward, -1 back */
    char speed[12];
    char camera[48];
    char time[32];
    char keys[480];        /* every control, items three spaces apart, buttons as {X} {O} {T} {S} {UD} {LR} */
    char keys_main[128];   /* the few main ones */
    int more;              /* list them all */
    int recording;         /* a clip is being recorded */
    double span0;          /* where it started, seconds */
    int blink;             /* the REC mark's */
    char toast[64];        /* a passing message */
    int toast_alpha;       /* 0..255 */
    char title[40];        /* a question's or the list's window */
    char line[64];
    char choices[80];
    char list[8][48];
    int list_n, list_sel;
    int list_more;         /* bit 0: more above, bit 1: below */
    double progress;       /* 0..1, < 0: none */
} TheatreView;
const TheatreView *Theatre_View(void);

#endif /* HOST_THEATRE_THEATRE_H */
