#ifndef HOST_CONFIG_H
#define HOST_CONFIG_H

#define AC_CHEAT_CREDITS (1u << 0)
#define AC_CHEAT_ARMOR   (1u << 1)
#define AC_CHEAT_ENERGY  (1u << 2)
#define AC_CHEAT_AMMO    (1u << 3)
#define AC_CHEAT_PARTS   (1u << 4)
#define AC_CHEAT_PLUS    (1u << 5)
#define AC_CHEAT_TIME    (1u << 6)
#define AC_CHEAT_WEAK    (1u << 7)

enum {
    AC_FPS_ORIGINAL = 0,
    AC_FPS_30       = 1,
    AC_FPS_60       = 2,
    AC_FPS_120      = 3,
    AC_FPS_UNLOCKED = 4,
    AC_FPS_COUNT    = 5
};

typedef struct {
    /* System */
    int autosave;      /* 0/1: autosave active slot on return to Nest (default 0) */
    char disc_image[1024]; /* optional direct .chd/.cue/.bin disc image path */

    /* Display */
    int gpu_renderer;  /* 0 = Software CPU, 1 = Vulkan GPU when available (default 1) */
    int scale;         /* 1..8 (default 1) */
    int scale_filter;  /* 0 = Nearest, 1 = Pixel Art, 2 = Linear (default 0) */
    int wide;          /* 0 = 4:3, 1 = 16:9, 2 = 16:10 (default 0) */
    int pgxp;          /* 0/1 (default 1) */
    int pgxp_tex;      /* 0/1: perspective-correct textures (default 1) */
    int pgxp_zbuf;     /* 0/1: reversed-Z depth buffer for opaque 3D polygons (default 1) */
    int sharpen;       /* 0..100 (default 0) */
    int scanlines;     /* 0..3: Off/Light/Medium/Strong (default 0) */
    int framerate;     /* AC_FPS_*: 0=Original, 1=30, 2=60, 3=120, 4=Unlocked (default 2) */
    int fullscreen;    /* 0/1 (default 0) */
    int vsync;         /* 0/1 (default 1) */
    int skip_startup_fmvs; /* 0/1 (default 0) */
    int skip_startup_all;  /* 0/1 (default 0) */
    int skip_fmvs;         /* 0/1 (default 0) */
    int custom_cutscenes;  /* 0/1 (default 0) */
    char cutscenes_dir[512]; /* empty = companion <exe_dir>/cutscenes/ or <save_dir>/cutscenes/ */

    /* Camera & Input */
    int camera_step;   /* 0..4 -> 100/125/150/175/200% (default 0) */
    int deadzone_pct;  /* 0..50 (default 10) */
    int analog_curve;  /* 0 = Linear, 1 = Blended quadratic (default 1) */

    /* Audio & Music */
    int master_volume; /* 0..100 (default 100) */
    int custom_music;  /* 0/1 (default 0) */
    int music_volume;  /* 0..100 (default 100) */
    int music_shuffle; /* 0/1 (default 0) */
    int music_loop;    /* 0/1 (default 1) */
    char music_dir[512]; /* empty = default <save_dir>/music/ */

    /* Single-player cheats (disabled in VS/LAN) */
    int cheats_enabled;
    unsigned int cheat_flags;

    /* Link VS defaults */
    int lan_port;
    char lan_host_ip[64];

    /* Garage: the emblem editor tools (docs/EMBLEM_TOOLS.md), each 0/1 (default 1, the grid 0) */
    int emblem_tools;
    int emblem_undo;
    int emblem_mirror;
    int emblem_pick;
    int emblem_pan;
    int emblem_grid;
    int emblem_hint;
    int emblem_samples;
    int emblem_import;
    int emblem_library;
    char emblem_folder[600]; /* the picture browser's last folder (empty = Desktop and Downloads) */

    /* Diagnostics */
    int diag_log;       /* 0/1: write ac1.log file (default 0) */
    int diag_input;     /* 0/1: log controller/keymap/pad state diagnostics (default 0) */
    int diag_collision; /* 0/1: log mission collision grid, spawns, and sweeps (default 0) */
} AcConfig;

AcConfig *Host_Config(void);
void Host_ConfigDefaults(AcConfig *c);
int Host_ConfigLoad(void);
int Host_ConfigSave(void);
int Host_ConfigNeedsWrite(void);
void Host_ConfigApply(void);

#endif /* HOST_CONFIG_H */
