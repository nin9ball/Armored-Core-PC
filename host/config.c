#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend/pgxp.h"
#include "backend/psxgpu_hd.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/host.h"
#include "host/input.h"
#include "host/music.h"
#include "host/sio_lan.h"
#include "psyq/gte_core.h"

static AcConfig g_cfg;
static int g_cfg_init;
static int g_needs_write;

enum {
    CFG_KEY_PORTABLE = 0,
    CFG_KEY_AUTOSAVE,
    CFG_KEY_DISC_IMAGE,
    CFG_KEY_GPU_RENDERER,
    CFG_KEY_SCALE,
    CFG_KEY_SCALE_FILTER,
    CFG_KEY_WIDE,
    CFG_KEY_PGXP,
    CFG_KEY_PGXP_TEX,
    CFG_KEY_PGXP_ZBUF,
    CFG_KEY_SHARPEN,
    CFG_KEY_SCANLINES,
    CFG_KEY_FRAMERATE,
    CFG_KEY_FULLSCREEN,
    CFG_KEY_VSYNC,
    CFG_KEY_SKIP_STARTUP_FMVS,
    CFG_KEY_SKIP_STARTUP_ALL,
    CFG_KEY_SKIP_FMVS,
    CFG_KEY_CUSTOM_CUTSCENES,
    CFG_KEY_CUTSCENES_DIR,
    CFG_KEY_CAMERA_STEP,
    CFG_KEY_DEADZONE_PCT,
    CFG_KEY_ANALOG_CURVE,
    CFG_KEY_MASTER_VOLUME,
    CFG_KEY_CUSTOM_MUSIC,
    CFG_KEY_MUSIC_VOLUME,
    CFG_KEY_MUSIC_SHUFFLE,
    CFG_KEY_MUSIC_LOOP,
    CFG_KEY_MUSIC_DIR,
    CFG_KEY_CHEATS_ENABLED,
    CFG_KEY_CHEAT_CREDITS,
    CFG_KEY_CHEAT_ARMOR,
    CFG_KEY_CHEAT_ENERGY,
    CFG_KEY_CHEAT_AMMO,
    CFG_KEY_CHEAT_PARTS,
    CFG_KEY_CHEAT_PLUS,
    CFG_KEY_CHEAT_TIME,
    CFG_KEY_CHEAT_WEAK,
    CFG_KEY_LAN_PORT,
    CFG_KEY_LAN_HOST_IP,
    CFG_KEY_EMBLEM_TOOLS,
    CFG_KEY_EMBLEM_UNDO,
    CFG_KEY_EMBLEM_MIRROR,
    CFG_KEY_EMBLEM_PICK,
    CFG_KEY_EMBLEM_PAN,
    CFG_KEY_EMBLEM_GRID,
    CFG_KEY_EMBLEM_HINT,
    CFG_KEY_EMBLEM_SAMPLES,
    CFG_KEY_EMBLEM_IMPORT,
    CFG_KEY_EMBLEM_LIBRARY,
    CFG_KEY_EMBLEM_FOLDER,
    CFG_KEY_DIAG_LOG,
    CFG_KEY_DIAG_INPUT,
    CFG_KEY_DIAG_COLLISION,
    CFG_KEY_COUNT
};

#define CFG_ALL_KEYS_MASK ((1ULL << CFG_KEY_COUNT) - 1ULL)

static void set_cheat_bit(AcConfig *c, unsigned int bit, int on) {
    if (on) {
        c->cheat_flags |= bit;
    } else {
        c->cheat_flags &= ~bit;
    }
}

int Host_ConfigNeedsWrite(void) {
    return g_needs_write;
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void Host_ConfigDefaults(AcConfig *c) {
    if (!c) {
        return;
    }
    memset(c, 0, sizeof(*c));
    c->autosave = 0;
    c->gpu_renderer = 1;
    c->scale = 1;
    c->scale_filter = 0;
    c->wide = 0;
    c->pgxp = 1;
    c->pgxp_tex = 1;
    c->pgxp_zbuf = 1;
    c->sharpen = 0;
    c->scanlines = 0;
    c->framerate = AC_FPS_60;
    c->fullscreen = 0;
    c->vsync = 1;
    c->skip_startup_fmvs = 0;
    c->skip_startup_all = 0;
    c->skip_fmvs = 0;
    c->custom_cutscenes = 0;

    c->camera_step = 0;
    c->deadzone_pct = 10;
    c->analog_curve = 1;

    c->master_volume = 100;
    c->custom_music = 0;
    c->music_volume = 50;
    c->music_shuffle = 0;
    c->music_loop = 1;

    c->cheats_enabled = 0;
    c->cheat_flags = 0;

    c->lan_port = HOST_SIO_DEFAULT_PORT;
    snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "127.0.0.1");

    c->emblem_tools = 1;
    c->emblem_undo = 1;
    c->emblem_mirror = 1;
    c->emblem_pick = 1;
    c->emblem_pan = 1;
    c->emblem_grid = 0;
    c->emblem_hint = 1;
    c->emblem_samples = 1;
    c->emblem_import = 1;
    c->emblem_library = 1;

    c->diag_log = 0;
    c->diag_input = 0;
    c->diag_collision = 0;
}

AcConfig *Host_Config(void) {
    if (!g_cfg_init) {
        Host_ConfigDefaults(&g_cfg);
        g_cfg_init = 1;
    }
    return &g_cfg;
}

static void config_path(char *out, size_t out_sz) {
    const char *dir = Host_DataDir();
    snprintf(out, out_sz, "%ssettings.ini", dir ? dir : "");
}

static void trim_line(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[--n] = '\0';
    }
}

int Host_ConfigLoad(void) {
    AcConfig *c = Host_Config();
    char path[1200];
    char line[1024];
    FILE *fp;
    uint64_t seen = 0;
    int legacy_smooth = -1;
    int legacy_lock30 = -1;

    Host_ConfigDefaults(c);
    config_path(path, sizeof(path));
    fp = fopen(path, "r");
    if (!fp) {
        g_needs_write = 1;
        return 0;
    }
    while (fgets(line, sizeof(line), fp)) {
        char *eq;
        char *key;
        char *val;

        trim_line(line);
        if (!line[0] || line[0] == '#' || line[0] == ';' || line[0] == '[') {
            continue;
        }
        eq = strchr(line, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        key = line;
        val = eq + 1;
        while (*key == ' ' || *key == '\t') key++;
        trim_line(key);
        while (*val == ' ' || *val == '\t') val++;

        if (strcmp(key, "portable") == 0) {
            seen |= 1ULL << CFG_KEY_PORTABLE;
        } else if (strcmp(key, "autosave") == 0) {
            c->autosave = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_AUTOSAVE;
        } else if (strcmp(key, "disc_image") == 0) {
            snprintf(c->disc_image, sizeof(c->disc_image), "%s", val);
            seen |= 1ULL << CFG_KEY_DISC_IMAGE;
        } else if (strcmp(key, "gpu_renderer") == 0) {
            c->gpu_renderer = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_GPU_RENDERER;
        } else if (strcmp(key, "scale") == 0) {
            c->scale = clamp_int(atoi(val), 1, 8);
            seen |= 1ULL << CFG_KEY_SCALE;
        } else if (strcmp(key, "scale_filter") == 0) {
            c->scale_filter = clamp_int(atoi(val), 0, 2);
            seen |= 1ULL << CFG_KEY_SCALE_FILTER;
        } else if (strcmp(key, "wide") == 0) {
            c->wide = clamp_int(atoi(val), 0, 2);
            seen |= 1ULL << CFG_KEY_WIDE;
        } else if (strcmp(key, "pgxp") == 0) {
            c->pgxp = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_PGXP;
        } else if (strcmp(key, "pgxp_tex") == 0) {
            c->pgxp_tex = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_PGXP_TEX;
        } else if (strcmp(key, "pgxp_zbuf") == 0) {
            c->pgxp_zbuf = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_PGXP_ZBUF;
        } else if (strcmp(key, "sharpen") == 0) {
            c->sharpen = clamp_int(atoi(val), 0, 100);
            seen |= 1ULL << CFG_KEY_SHARPEN;
        } else if (strcmp(key, "scanlines") == 0) {
            c->scanlines = clamp_int(atoi(val), 0, 3);
            seen |= 1ULL << CFG_KEY_SCANLINES;
        } else if (strcmp(key, "framerate") == 0) {
            c->framerate = clamp_int(atoi(val), 0, AC_FPS_COUNT - 1);
            seen |= 1ULL << CFG_KEY_FRAMERATE;
        } else if (strcmp(key, "smooth_60fps") == 0) {
            legacy_smooth = atoi(val) != 0;
        } else if (strcmp(key, "lock_30fps") == 0) {
            legacy_lock30 = atoi(val) != 0;
        } else if (strcmp(key, "fullscreen") == 0) {
            c->fullscreen = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_FULLSCREEN;
        } else if (strcmp(key, "vsync") == 0) {
            c->vsync = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_VSYNC;
        } else if (strcmp(key, "skip_startup_fmvs") == 0) {
            c->skip_startup_fmvs = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_SKIP_STARTUP_FMVS;
        } else if (strcmp(key, "skip_startup_all") == 0) {
            c->skip_startup_all = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_SKIP_STARTUP_ALL;
        } else if (strcmp(key, "skip_fmvs") == 0) {
            c->skip_fmvs = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_SKIP_FMVS;
        } else if (strcmp(key, "custom_cutscenes") == 0) {
            c->custom_cutscenes = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_CUSTOM_CUTSCENES;
        } else if (strcmp(key, "cutscenes_dir") == 0) {
            snprintf(c->cutscenes_dir, sizeof(c->cutscenes_dir), "%s", val);
            seen |= 1ULL << CFG_KEY_CUTSCENES_DIR;
        } else if (strcmp(key, "camera_step") == 0) {
            c->camera_step = clamp_int(atoi(val), 0, 4);
            seen |= 1ULL << CFG_KEY_CAMERA_STEP;
        } else if (strcmp(key, "deadzone_pct") == 0) {
            c->deadzone_pct = clamp_int(atoi(val), 0, 50);
            seen |= 1ULL << CFG_KEY_DEADZONE_PCT;
        } else if (strcmp(key, "analog_curve") == 0) {
            c->analog_curve = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_ANALOG_CURVE;
        } else if (strcmp(key, "master_volume") == 0) {
            c->master_volume = clamp_int(atoi(val), 0, 100);
            seen |= 1ULL << CFG_KEY_MASTER_VOLUME;
        } else if (strcmp(key, "custom_music") == 0) {
            c->custom_music = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_CUSTOM_MUSIC;
        } else if (strcmp(key, "music_volume") == 0) {
            c->music_volume = clamp_int(atoi(val), 0, 100);
            seen |= 1ULL << CFG_KEY_MUSIC_VOLUME;
        } else if (strcmp(key, "music_shuffle") == 0) {
            c->music_shuffle = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_MUSIC_SHUFFLE;
        } else if (strcmp(key, "music_loop") == 0) {
            c->music_loop = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_MUSIC_LOOP;
        } else if (strcmp(key, "music_dir") == 0) {
            snprintf(c->music_dir, sizeof(c->music_dir), "%s", val);
            seen |= 1ULL << CFG_KEY_MUSIC_DIR;
        } else if (strcmp(key, "cheats_enabled") == 0) {
            c->cheats_enabled = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_CHEATS_ENABLED;
        } else if (strcmp(key, "cheat_flags") == 0) {
            c->cheat_flags = (unsigned int)strtoul(val, NULL, 0);
        } else if (strcmp(key, "cheat_max_credits") == 0) {
            set_cheat_bit(c, AC_CHEAT_CREDITS, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_CREDITS;
        } else if (strcmp(key, "cheat_infinite_ap") == 0) {
            set_cheat_bit(c, AC_CHEAT_ARMOR, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_ARMOR;
        } else if (strcmp(key, "cheat_infinite_energy") == 0) {
            set_cheat_bit(c, AC_CHEAT_ENERGY, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_ENERGY;
        } else if (strcmp(key, "cheat_infinite_ammo") == 0) {
            set_cheat_bit(c, AC_CHEAT_AMMO, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_AMMO;
        } else if (strcmp(key, "cheat_unlock_all_parts") == 0) {
            set_cheat_bit(c, AC_CHEAT_PARTS, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_PARTS;
        } else if (strcmp(key, "cheat_human_plus") == 0) {
            set_cheat_bit(c, AC_CHEAT_PLUS, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_PLUS;
        } else if (strcmp(key, "cheat_unlimited_time") == 0) {
            set_cheat_bit(c, AC_CHEAT_TIME, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_TIME;
        } else if (strcmp(key, "cheat_weak_enemies") == 0) {
            set_cheat_bit(c, AC_CHEAT_WEAK, atoi(val) != 0);
            seen |= 1ULL << CFG_KEY_CHEAT_WEAK;
        } else if (strcmp(key, "lan_port") == 0) {
            int p = atoi(val);
            c->lan_port = (p > 0 && p <= 65535) ? p : HOST_SIO_DEFAULT_PORT;
            seen |= 1ULL << CFG_KEY_LAN_PORT;
        } else if (strcmp(key, "lan_host_ip") == 0) {
            snprintf(c->lan_host_ip, sizeof(c->lan_host_ip), "%s", val[0] ? val : "127.0.0.1");
            seen |= 1ULL << CFG_KEY_LAN_HOST_IP;
        } else if (strcmp(key, "emblem_tools") == 0) {
            c->emblem_tools = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_TOOLS;
        } else if (strcmp(key, "emblem_undo") == 0) {
            c->emblem_undo = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_UNDO;
        } else if (strcmp(key, "emblem_mirror") == 0) {
            c->emblem_mirror = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_MIRROR;
        } else if (strcmp(key, "emblem_pick") == 0) {
            c->emblem_pick = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_PICK;
        } else if (strcmp(key, "emblem_pan") == 0) {
            c->emblem_pan = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_PAN;
        } else if (strcmp(key, "emblem_grid") == 0) {
            c->emblem_grid = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_GRID;
        } else if (strcmp(key, "emblem_hint") == 0) {
            c->emblem_hint = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_HINT;
        } else if (strcmp(key, "emblem_samples") == 0) {
            c->emblem_samples = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_SAMPLES;
        } else if (strcmp(key, "emblem_import") == 0) {
            c->emblem_import = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_IMPORT;
        } else if (strcmp(key, "emblem_library") == 0) {
            c->emblem_library = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_EMBLEM_LIBRARY;
        } else if (strcmp(key, "emblem_folder") == 0) {
            snprintf(c->emblem_folder, sizeof(c->emblem_folder), "%s", val);
            seen |= 1ULL << CFG_KEY_EMBLEM_FOLDER;
        } else if (strcmp(key, "diag_log") == 0) {
            c->diag_log = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_DIAG_LOG;
        } else if (strcmp(key, "diag_input") == 0) {
            c->diag_input = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_DIAG_INPUT;
        } else if (strcmp(key, "diag_collision") == 0) {
            c->diag_collision = clamp_int(atoi(val), 0, 1);
            seen |= 1ULL << CFG_KEY_DIAG_COLLISION;
        }
    }
    fclose(fp);
    if (!(seen & (1ULL << CFG_KEY_FRAMERATE))) {
        if (legacy_smooth == 1) {
            c->framerate = AC_FPS_60;
        } else if (legacy_smooth == 0) {
            c->framerate = (legacy_lock30 == 1) ? AC_FPS_30 : AC_FPS_ORIGINAL;
        }
    }
    g_needs_write = ((seen & CFG_ALL_KEYS_MASK) != CFG_ALL_KEYS_MASK);
    printf("[config] loaded %s (scale=%d wide=%d pgxp=%d cam=%d dz=%d)\n",
           path, c->scale, c->wide, c->pgxp, c->camera_step, c->deadzone_pct);
    fflush(stdout);
    return 1;
}

int Host_ConfigSave(void) {
    AcConfig *c = Host_Config();
    char path[1200];
    FILE *fp;

    config_path(path, sizeof(path));
    fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }
    fprintf(fp, "# Armored Core PC settings\n");
    fprintf(fp, "\n[System]\n");
    fprintf(fp, "# Store settings, achievements, and saves next to the binary\n");
    fprintf(fp, "portable=%d\n", Host_IsPortable() ? 1 : 0);
    fprintf(fp, "# Autosave active save slot when returning to the Nest from submenus or missions (0/1)\n");
    fprintf(fp, "autosave=%d\n", c->autosave ? 1 : 0);
    fprintf(fp, "# Optional direct disc image (.chd, .cue, or .bin) to read instead of extracted assets/ac1/\n");
    fprintf(fp, "disc_image=%s\n", c->disc_image);

    fprintf(fp, "\n[Display]\n");
    fprintf(fp, "# GPU-accelerated Vulkan HD renderer for 2x+ or 16:9 (1 = Vulkan GPU, 0 = Software CPU)\n");
    fprintf(fp, "gpu_renderer=%d\n", c->gpu_renderer ? 1 : 0);
    fprintf(fp, "# Resolution scale (1, 2, 3, 4, 6, 8)\n");
    fprintf(fp, "scale=%d\n", clamp_int(c->scale, 1, 8));
    fprintf(fp, "# Output scaling filter: 0 = Nearest, 1 = Pixel Art, 2 = Linear\n");
    fprintf(fp, "scale_filter=%d\n", clamp_int(c->scale_filter, 0, 2));
    fprintf(fp, "# Aspect ratio: 0 = 4:3, 1 = 16:9, 2 = 16:10\n");
    fprintf(fp, "wide=%d\n", clamp_int(c->wide, 0, 2));
    fprintf(fp, "# PGXP geometry precision (0/1)\n");
    fprintf(fp, "pgxp=%d\n", c->pgxp ? 1 : 0);
    fprintf(fp, "# Perspective-correct 3D textures to fix PS1 texture warping (0/1)\n");
    fprintf(fp, "pgxp_tex=%d\n", c->pgxp_tex ? 1 : 0);
    fprintf(fp, "# Reversed-Z depth buffer for opaque 3D polygons to fix overlap flicker (0/1)\n");
    fprintf(fp, "pgxp_zbuf=%d\n", c->pgxp_zbuf ? 1 : 0);
    fprintf(fp, "# Sharpening (0..100)\n");
    fprintf(fp, "sharpen=%d\n", clamp_int(c->sharpen, 0, 100));
    fprintf(fp, "# Scanlines: 0 = Off, 1 = Light, 2 = Medium, 3 = Strong\n");
    fprintf(fp, "scanlines=%d\n", clamp_int(c->scanlines, 0, 3));
    fprintf(fp, "# Frame rate: 0 = Original, 1 = 30 FPS, 2 = 60 FPS, 3 = 120 FPS, 4 = Unlocked\n");
    fprintf(fp, "framerate=%d\n", clamp_int(c->framerate, 0, AC_FPS_COUNT - 1));
    fprintf(fp, "# Fullscreen window (0/1)\n");
    fprintf(fp, "fullscreen=%d\n", c->fullscreen ? 1 : 0);
    fprintf(fp, "# VSync (0/1)\n");
    fprintf(fp, "vsync=%d\n", c->vsync ? 1 : 0);
    fprintf(fp, "# Skip startup intro FMVs only; title screen idle and ending FMVs still play (0/1)\n");
    fprintf(fp, "skip_startup_fmvs=%d\n", c->skip_startup_fmvs ? 1 : 0);
    fprintf(fp, "# Skip Agetec splash, startup FMVs, and Push Start screen straight to main menu (0/1)\n");
    fprintf(fp, "skip_startup_all=%d\n", c->skip_startup_all ? 1 : 0);
    fprintf(fp, "# Skip FMVs (0/1)\n");
    fprintf(fp, "skip_fmvs=%d\n", c->skip_fmvs ? 1 : 0);
    fprintf(fp, "# Load replacement cutscenes from cutscenes_dir or companion cutscenes/ (0/1)\n");
    fprintf(fp, "custom_cutscenes=%d\n", c->custom_cutscenes ? 1 : 0);
    fprintf(fp, "# Optional override folder for custom cutscenes (empty = companion cutscenes/)\n");
    fprintf(fp, "cutscenes_dir=%s\n", c->cutscenes_dir);
    fprintf(fp, "# Chase camera distance step: 0 = 100%%, 1 = 125%%, 2 = 150%%, 3 = 175%%, 4 = 200%%\n");
    fprintf(fp, "camera_step=%d\n", clamp_int(c->camera_step, 0, 4));

    fprintf(fp, "\n[Controls]\n");
    fprintf(fp, "# Stick deadzone percent (0..50)\n");
    fprintf(fp, "deadzone_pct=%d\n", clamp_int(c->deadzone_pct, 0, 50));
    fprintf(fp, "# Analog response curve: 0 = Linear, 1 = Blended quadratic\n");
    fprintf(fp, "analog_curve=%d\n", c->analog_curve ? 1 : 0);

    fprintf(fp, "\n[Audio]\n");
    fprintf(fp, "# Master volume (0..100)\n");
    fprintf(fp, "master_volume=%d\n", clamp_int(c->master_volume, 0, 100));
    fprintf(fp, "# Load replacement music from music_dir or companion music/ (0/1)\n");
    fprintf(fp, "custom_music=%d\n", c->custom_music ? 1 : 0);
    fprintf(fp, "# Custom music volume (0..100)\n");
    fprintf(fp, "music_volume=%d\n", clamp_int(c->music_volume, 0, 100));
    fprintf(fp, "# Shuffle multi-track music pools (0/1)\n");
    fprintf(fp, "music_shuffle=%d\n", c->music_shuffle ? 1 : 0);
    fprintf(fp, "# Loop custom music tracks (0/1)\n");
    fprintf(fp, "music_loop=%d\n", c->music_loop ? 1 : 0);
    fprintf(fp, "# Optional override folder for custom music (empty = companion music/)\n");
    fprintf(fp, "music_dir=%s\n", c->music_dir);

    fprintf(fp, "\n[Cheats]\n");
    fprintf(fp, "# Single-player cheats master toggle, disabled in VS/LAN (0/1)\n");
    fprintf(fp, "cheats_enabled=%d\n", c->cheats_enabled ? 1 : 0);
    fprintf(fp, "cheat_max_credits=%d\n", (c->cheat_flags & AC_CHEAT_CREDITS) ? 1 : 0);
    fprintf(fp, "cheat_infinite_ap=%d\n", (c->cheat_flags & AC_CHEAT_ARMOR) ? 1 : 0);
    fprintf(fp, "cheat_infinite_energy=%d\n", (c->cheat_flags & AC_CHEAT_ENERGY) ? 1 : 0);
    fprintf(fp, "cheat_infinite_ammo=%d\n", (c->cheat_flags & AC_CHEAT_AMMO) ? 1 : 0);
    fprintf(fp, "cheat_unlock_all_parts=%d\n", (c->cheat_flags & AC_CHEAT_PARTS) ? 1 : 0);
    fprintf(fp, "cheat_human_plus=%d\n", (c->cheat_flags & AC_CHEAT_PLUS) ? 1 : 0);
    fprintf(fp, "cheat_unlimited_time=%d\n", (c->cheat_flags & AC_CHEAT_TIME) ? 1 : 0);
    fprintf(fp, "cheat_weak_enemies=%d\n", (c->cheat_flags & AC_CHEAT_WEAK) ? 1 : 0);

    fprintf(fp, "\n[LinkVS]\n");
    fprintf(fp, "# Default TCP port for LAN VS (1..65535)\n");
    fprintf(fp, "lan_port=%d\n", (c->lan_port > 0 && c->lan_port <= 65535) ? c->lan_port : HOST_SIO_DEFAULT_PORT);
    fprintf(fp, "# Default host IP address for joining LAN VS\n");
    fprintf(fp, "lan_host_ip=%s\n", c->lan_host_ip[0] ? c->lan_host_ip : "127.0.0.1");

    fprintf(fp, "\n[Garage]\n");
    fprintf(fp, "# Garage emblem editor tools, all of those below; 0 = the original editor (0/1)\n");
    fprintf(fp, "emblem_tools=%d\n", c->emblem_tools ? 1 : 0);
    fprintf(fp, "# Undo and redo: right stick left / right, Ctrl+Z / Ctrl+Y (0/1)\n");
    fprintf(fp, "emblem_undo=%d\n", c->emblem_undo ? 1 : 0);
    fprintf(fp, "# Mirror drawing: R3 or M (0/1)\n");
    fprintf(fp, "emblem_mirror=%d\n", c->emblem_mirror ? 1 : 0);
    fprintf(fp, "# Pick the color under the cursor: L3 or N (0/1)\n");
    fprintf(fp, "emblem_pick=%d\n", c->emblem_pick ? 1 : 0);
    fprintf(fp, "# Pan the zoomed canvas: right stick up / down (0/1)\n");
    fprintf(fp, "emblem_pan=%d\n", c->emblem_pan ? 1 : 0);
    fprintf(fp, "# Pixel grid at 4x and 8x zoom (0/1)\n");
    fprintf(fp, "emblem_grid=%d\n", c->emblem_grid ? 1 : 0);
    fprintf(fp, "# Name the added buttons under the canvas (0/1)\n");
    fprintf(fp, "emblem_hint=%d\n", c->emblem_hint ? 1 : 0);
    fprintf(fp, "# Extra sample pages: the Ravens and the mission emblems (0/1)\n");
    fprintf(fp, "emblem_samples=%d\n", c->emblem_samples ? 1 : 0);
    fprintf(fp, "# IMPORT in the emblem menu, Ctrl+O and dropped files: a picture as the emblem (0/1)\n");
    fprintf(fp, "emblem_import=%d\n", c->emblem_import ? 1 : 0);
    fprintf(fp, "# SAVE in the emblem menu and Saved emblems in the sample picker, kept in emblems/ (0/1)\n");
    fprintf(fp, "emblem_library=%d\n", c->emblem_library ? 1 : 0);
    fprintf(fp, "# The folder the picture browser opens in, inside the Desktop or Downloads (empty = those two)\n");
    fprintf(fp, "emblem_folder=%s\n", c->emblem_folder);

    fprintf(fp, "\n[Diagnostics]\n");
    fprintf(fp, "# Write diagnostic log file ac1.log next to the binary or data dir (0/1)\n");
    fprintf(fp, "diag_log=%d\n", c->diag_log ? 1 : 0);
    fprintf(fp, "# Log controller mappings, keymaps, and pad state transitions (0/1)\n");
    fprintf(fp, "diag_input=%d\n", c->diag_input ? 1 : 0);
    fprintf(fp, "# Log mission collision grid, spawns, and collision sweeps (0/1)\n");
    fprintf(fp, "diag_collision=%d\n", c->diag_collision ? 1 : 0);

    fclose(fp);
    g_needs_write = 0;
    return 0;
}

void Host_ConfigApply(void) {
    AcConfig *c = Host_Config();
    PsxHd_SetGpu(c->gpu_renderer);
    PsxHd_SetScale(c->scale);
    PsxHd_SetWide(c->wide);
    PsxHd_SetPgxp(c->pgxp);
    PsxHd_SetPgxpTex(c->pgxp_tex);
    PsxHd_SetPgxpZbuf(c->pgxp_zbuf);
    Gte_PreciseHook = ((c->pgxp || c->pgxp_tex || c->pgxp_zbuf) && PsxHd_On()) ? Pgxp_Record : NULL;
    PsxHd_SetSharpen(c->sharpen);
    Host_InputSetDeadzonePct(c->deadzone_pct);
    Host_InputSetAnalogCurve(c->analog_curve);
    Host_AudioSetMasterVolume(c->master_volume);
    Host_MusicSetDir(c->music_dir);
    Host_MusicRefresh();
    Host_ApplyWindowConfig();
    Host_LogSyncConfig();
}
