#include <SDL3/SDL.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <ctype.h>
#include <direct.h>
#define ac_getcwd _getcwd
#else
#include <unistd.h>
#define ac_getcwd getcwd
#endif

#include "backend/pgxp.h"
#include "backend/psxgpu.h"
#include "backend/psxgpu_hd.h"
#include "host/achievements.h"
#include "host/audio.h"
#include "host/card.h"
#include "host/config.h"
#include "host/host.h"
#include "host/input.h"
#ifdef AC_HAVE_INSTALLER
#include "host/installer.h"
#endif
#include "host/music.h"
#include "host/overlay.h"
#include "host/theatre/skin.h"
#include "host/theatre/theatre.h"
#include "host/pacer.h"
#include "host/save.h"
#include "host/sio_lan.h"
#include "psyq/gte_core.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libsnd.h"
#include "psyq/ps1mem.h"
#include "psyq/psyq_vblank.h"

/* AC1 game entry point and overlay native-state reset hooks. */
extern void func_80011F28(void);
extern void Ac1_ResetFdat201State(void);
extern void Ac1_ResetFdat202State(void);
extern void Ac1_ResetFdat203State(void);
extern void Ac1_ResetFdat204State(void);

/* Standard PS1 soft-reset chord in Host_PadRawButtons(0) bit order:
 * L1 (0x0400) + L2 (0x0100) + R1 (0x0800) + R2 (0x0200) + Start (0x0008) + Select (0x0001). */
#define AC_SOFT_RESET_MASK 0x0F09u

static jmp_buf g_soft_reset_jmp;
static int g_soft_reset_jmp_valid;
static int g_soft_reset_latched;
static int g_soft_reset_skip_startup;

/* Dummy MMIO backing buffers for PS1 SIO and interrupt controller registers (kept in low BSS/data < 2 GB).
 * Offset 0x04 is SioPort.stat: bit 7 set means no link cable is attached, so VS mode picks split-screen
 * instead of spinning in the link handshake. */
static uint8_t g_sio_mmio[16] = { 0, 0, 0, 0, 0x80 };
static uint32_t g_sio_word_mmio;
static uint32_t g_irq_mmio[2];

#define MAX_SHOTS 32

static int g_no_window;
static int g_force_movies;
static int g_fast;
static int g_portable;
static char g_exe_dir[1024];
static int g_exe_dir_ready;
static FILE *g_log_fp;
static char g_log_path[1200];
static char g_log_cli_path[1200];
static char g_startup_disc_source[1200];
static int g_startup_direct_disc;
static int g_startup_nfiles;
static int g_startup_ready;
static int g_startup_logged;
static unsigned long long g_max_vblanks;
static unsigned long long g_vblank_count;
static Uint64 g_clock_t0;
static const char *g_shot_dir;
static unsigned long long g_shot_at[MAX_SHOTS];
static int g_shot_count;

static SDL_Window *g_window;
static SDL_Renderer *g_renderer;
static SDL_Texture *g_texture;
static int g_tex_w, g_tex_h;
static uint32_t *g_frame_buf;
static size_t g_frame_cap;

static SDL_GPUDevice *g_gpu_dev;
static void *g_gpu_pic;
static int g_gpu_pic_w, g_gpu_pic_h;
static SDL_Texture *g_gpu_wrap;
static SDL_Texture *g_ovl_tex;
static uint32_t g_ovl_buf[640 * 480];
static SDL_Texture *g_theatre_tex; /* theatre mode's layer: a pixel for each texel of its pieces */
static uint32_t *g_theatre_buf;
static int g_theatre_w, g_theatre_h;
static int g_renderer_cli; /* 0 = auto/config, 1 = force soft, 2 = force gpu */

static int ensure_frame_buf(size_t words) {
    uint32_t *next;
    if (words <= g_frame_cap && g_frame_buf) {
        return 1;
    }
    next = (uint32_t *)realloc(g_frame_buf, words * sizeof(uint32_t));
    if (!next) {
        return 0;
    }
    g_frame_buf = next;
    g_frame_cap = words;
    return 1;
}

static int file_exists(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static int dir_exists_host(const char *path) {
    SDL_PathInfo info;
    return path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

static void normalize_slashes(char *path) {
    char *p;
    for (p = path; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
}

static int is_abs_path(const char *p) {
    if (!p || !p[0]) {
        return 0;
    }
    if (p[0] == '/') {
        return 1;
    }
#ifdef _WIN32
    if (p[0] == '\\' && p[1] == '\\') {
        return 1;
    }
    if (isalpha((unsigned char)p[0]) && p[1] == ':') {
        return 1;
    }
#endif
    return 0;
}

static void init_exe_dir(const char *argv0) {
    char abs[1024];
    char clean[1024];
    char *slash;
    const char *src;
    size_t out = 0;

    if (!argv0 || !argv0[0]) {
        return;
    }
    if (!strchr(argv0, '/') && !strchr(argv0, '\\')) {
        char cwd[1024];
        char cand[1200];
        if (!ac_getcwd(cwd, sizeof(cwd))) {
            return;
        }
        normalize_slashes(cwd);
        snprintf(cand, sizeof(cand), "%s/%s", cwd, argv0);
        if (file_exists(cand)) {
            size_t len = strlen(cwd);
            if (len > 0 && cwd[len - 1] != '/') {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s/", cwd);
            } else {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", cwd);
            }
            g_exe_dir_ready = 1;
        }
        return;
    }
    if (is_abs_path(argv0)) {
        snprintf(abs, sizeof(abs), "%s", argv0);
    } else {
        char cwd[1024];
        if (!ac_getcwd(cwd, sizeof(cwd))) {
            return;
        }
        snprintf(abs, sizeof(abs), "%s/%s", cwd, argv0);
    }
    normalize_slashes(abs);
    slash = strrchr(abs, '/');
    if (!slash) {
        return;
    }
    slash[1] = '\0';

    src = abs;
    while (*src && out + 1 < sizeof(clean)) {
        if (src[0] == '/' && src[1] == '.' && src[2] == '/') {
            src += 2;
            continue;
        }
        if (src[0] == '/' && src[1] == '/' && out > 0) {
            src += 1;
            continue;
        }
        clean[out++] = *src++;
    }
    clean[out] = '\0';
    if (out > 0 && clean[out - 1] != '/' && out + 1 < sizeof(clean)) {
        clean[out++] = '/';
        clean[out] = '\0';
    }
    if (dir_exists_host(clean)) {
        snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", clean);
        g_exe_dir_ready = 1;
    }
}

static AcPacer g_pacer;

void Host_ResetVBlankClock(void) {
    AcPacer_Invalidate(&g_pacer);
    g_clock_t0 = SDL_GetTicksNS() - g_vblank_count * AC_VBLANK_PERIOD_NS;
}

const char *Host_ExeDir(void) {
    if (!g_exe_dir_ready) {
#ifndef _WIN32
        char exe[1024];
        ssize_t len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
        if (len > 0) {
            char *slash;
            exe[len] = '\0';
            slash = strrchr(exe, '/');
            if (slash) {
                slash[1] = '\0';
                snprintf(g_exe_dir, sizeof(g_exe_dir), "%s", exe);
            }
        }
#endif
        if (!g_exe_dir[0]) {
            const char *base = SDL_GetBasePath();
            if (base && base[0]) {
                size_t n = strlen(base);
                if (n >= sizeof(g_exe_dir) - 2) {
                    n = sizeof(g_exe_dir) - 2;
                }
                memcpy(g_exe_dir, base, n);
                g_exe_dir[n] = '\0';
                normalize_slashes(g_exe_dir);
                if (n > 0 && g_exe_dir[n - 1] != '/') {
                    g_exe_dir[n++] = '/';
                }
                g_exe_dir[n] = '\0';
            } else {
                snprintf(g_exe_dir, sizeof(g_exe_dir), "./");
            }
        }
        g_exe_dir_ready = 1;
    }
    return g_exe_dir;
}

const char *Host_DataDir(void) {
    return g_portable ? Host_ExeDir() : Host_CardGetDir();
}

int Host_IsPortable(void) {
    return g_portable;
}

void Host_SetPortable(int on) {
    char marker[1200];
    snprintf(marker, sizeof(marker), "%sportable.txt", Host_ExeDir());
    if (on) {
        char saves[1200];
        char settings[1200];
        FILE *fp = fopen(marker, "w");
        if (fp) {
            fprintf(fp, "Armored Core PC portable mode\n");
            fclose(fp);
        }
        g_portable = 1;
        snprintf(saves, sizeof(saves), "%ssaves/", Host_ExeDir());
        SDL_CreateDirectory(saves);
        Host_CardSetDir(saves);
        snprintf(settings, sizeof(settings), "%ssettings.ini", Host_ExeDir());
        if (file_exists(settings)) {
            Host_ConfigLoad();
            Host_ConfigApply();
            if (Host_ConfigNeedsWrite()) {
                Host_ConfigSave();
            }
        } else {
            Host_ConfigSave();
        }
        Host_SaveRefresh();
    } else {
        remove(marker);
        g_portable = 0;
        Host_CardResetDir();
        Host_ConfigSave();
        Host_SaveRefresh();
    }
}

int Host_IsHeadless(void) {
    return g_no_window;
}

void Host_PresentRgb32(const uint32_t *pixels, int w, int h) {
    int rw = 0, rh = 0;
    float target_ar, win_ar;
    SDL_FRect dst;

    if (g_no_window || !g_renderer || !pixels || w <= 0 || h <= 0) {
        return;
    }
    if (!g_texture || g_tex_w != w || g_tex_h != h) {
        if (g_texture) {
            SDL_DestroyTexture(g_texture);
        }
        g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888,
                                      SDL_TEXTUREACCESS_STREAMING, w, h);
        g_tex_w = w;
        g_tex_h = h;
    }
    if (!g_texture) {
        return;
    }
    target_ar = (float)w / (float)h;
    SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    if (rw > 0 && rh > 0) {
        win_ar = (float)rw / (float)rh;
        if (win_ar > target_ar) {
            dst.h = (float)rh;
            dst.w = dst.h * target_ar;
            dst.x = ((float)rw - dst.w) * 0.5f;
            dst.y = 0.0f;
        } else {
            dst.w = (float)rw;
            dst.h = dst.w / target_ar;
            dst.x = 0.0f;
            dst.y = ((float)rh - dst.h) * 0.5f;
        }
    } else {
        dst.x = 0.0f;
        dst.y = 0.0f;
        dst.w = (float)w;
        dst.h = (float)h;
    }
    SDL_UpdateTexture(g_texture, NULL, pixels, w * 4);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    SDL_RenderTexture(g_renderer, g_texture, NULL, &dst);
    SDL_RenderPresent(g_renderer);
}

int Host_PollCutsceneSkip(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            Host_Quit("window closed");
        }
        if (ev.type == SDL_EVENT_KEY_DOWN) {
            SDL_Scancode sc = ev.key.scancode;
            if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_RETURN ||
                sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE) {
                return 1;
            }
        }
        if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            SDL_GamepadButton btn = (SDL_GamepadButton)ev.gbutton.button;
            if (btn == SDL_GAMEPAD_BUTTON_SOUTH || btn == SDL_GAMEPAD_BUTTON_EAST ||
                btn == SDL_GAMEPAD_BUTTON_START || btn == SDL_GAMEPAD_BUTTON_GUIDE) {
                return 1;
            }
        }
    }
    return 0;
}

void Host_ApplyWindowConfig(void) {
    AcConfig *c = Host_Config();
    if (g_window) {
        SDL_SetWindowFullscreen(g_window, c->fullscreen != 0);
    }
    if (g_renderer) {
        SDL_SetRenderVSync(g_renderer, c->vsync ? 1 : 0);
    }
}

int Host_CameraDistanceStep(void) {
    if (Host_SioIsEnabled()) {
        return 0;
    }
    return Host_Config()->camera_step;
}

static void host_log_open_in_dir(const char *dir, const char *name) {
    char cand[1200];
    size_t len;
    if (!dir || !dir[0] || g_log_fp) {
        return;
    }
    len = strlen(dir);
    if (dir[len - 1] == '/' || dir[len - 1] == '\\') {
        snprintf(cand, sizeof(cand), "%s%s", dir, name);
    } else {
        snprintf(cand, sizeof(cand), "%s/%s", dir, name);
    }
    g_log_fp = fopen(cand, "w");
    if (g_log_fp) {
        setvbuf(g_log_fp, NULL, _IOLBF, 0);
        snprintf(g_log_path, sizeof(g_log_path), "%s", cand);
    }
}

static void host_log_open(const char *explicit_path, int no_window) {
    if (g_log_fp) {
        return;
    }
    if (explicit_path && explicit_path[0]) {
        g_log_fp = fopen(explicit_path, "w");
        if (g_log_fp) {
            setvbuf(g_log_fp, NULL, _IOLBF, 0);
            snprintf(g_log_path, sizeof(g_log_path), "%s", explicit_path);
        }
        return;
    }
    if (no_window) {
        return;
    }
    host_log_open_in_dir(Host_ExeDir(), "ac1.log");
    if (!g_log_fp) {
        host_log_open_in_dir(Host_DataDir(), "ac1.log");
    }
}

static void host_log_close(void) {
    if (g_log_fp) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}

void Host_Log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    fflush(stdout);
    if (g_log_fp) {
        va_list ap2;
        va_start(ap2, fmt);
        vfprintf(g_log_fp, fmt, ap2);
        va_end(ap2);
        fflush(g_log_fp);
    }
}

const char *Host_LogPath(void) {
    return g_log_path;
}

int Host_DiagInput(void) {
    return Host_Config()->diag_input != 0;
}

int Host_DiagCollision(void) {
    return Host_Config()->diag_collision != 0;
}

static void host_log_env_if_set(const char *name) {
    const char *val = getenv(name);
    if (val) {
        Host_Log("[host] env %s=%.200s\n", name, val);
    }
}

static void host_log_startup_info(const char *disc_source, int direct_disc_mode, int nfiles) {
    const AcConfig *c = Host_Config();
    int sdl_ver = SDL_GetVersion();
#ifdef _WIN32
    const char *plat = "win64";
#else
    const char *plat = "linux64";
#endif
    Host_Log("[host] startup: platform=%s sdl_compiled=%d.%d.%d sdl_runtime=%d.%d.%d\n",
             plat,
             SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION,
             SDL_VERSIONNUM_MAJOR(sdl_ver),
             SDL_VERSIONNUM_MINOR(sdl_ver),
             SDL_VERSIONNUM_MICRO(sdl_ver));
    Host_Log("[host] dirs: exe=%s data=%s saves=%s portable=%d log=%s\n",
             Host_ExeDir(), Host_DataDir(), Host_CardGetDir(), g_portable,
             g_log_path[0] ? g_log_path : "(none)");
    Host_Log("[host] arena: Ps1_Ram=%p Ps1_Heap=%p heap_end=%p\n",
             (void *)Ps1_Ram, (void *)Ps1_Heap,
             (void *)(Ps1_Heap + PS1_HEAP_SIZE));
    Host_Log("[host] disc: mode=%s source=%s files=%d\n",
             direct_disc_mode ? "direct" : "extracted",
             disc_source ? disc_source : "(none)", nfiles);
    Host_Log("[host] cfg: fps=%d vsync=%d scale=%d filter=%d wide=%d pgxp=%d pgxp_tex=%d pgxp_zbuf=%d deadzone=%d analog_curve=%d diag_log=%d diag_input=%d diag_collision=%d\n",
             c->framerate, c->vsync, c->scale, c->scale_filter, c->wide,
             c->pgxp, c->pgxp_tex, c->pgxp_zbuf, c->deadzone_pct, c->analog_curve,
             c->diag_log, c->diag_input, c->diag_collision);
    host_log_env_if_set("SteamAppId");
    host_log_env_if_set("SteamGameId");
    host_log_env_if_set("SteamEnv");
    host_log_env_if_set("SteamOverlayGameId");
    host_log_env_if_set("SDL_GAMECONTROLLERCONFIG");
    host_log_env_if_set("SDL_GAMECONTROLLER_IGNORE_DEVICES");
    host_log_env_if_set("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT");
    host_log_env_if_set("SDL_JOYSTICK_HIDAPI");
    host_log_env_if_set("SDL_JOYSTICK_HIDAPI_STEAMDECK");
    host_log_env_if_set("SDL_JOYSTICK_RAWINPUT");
    host_log_env_if_set("SDL_JOYSTICK_GAMEINPUT");
    host_log_env_if_set("SDL_XINPUT_ENABLED");
}

void Host_LogSyncConfig(void) {
    const AcConfig *c = Host_Config();
    int want = (g_log_cli_path[0] != '\0') ||
               (!g_no_window && (c->diag_log || c->diag_input || c->diag_collision));
    if (want && !g_log_fp) {
        host_log_open(g_log_cli_path[0] ? g_log_cli_path : NULL, g_no_window);
        if (g_log_fp && g_startup_ready && !g_startup_logged) {
            host_log_startup_info(g_startup_disc_source[0] ? g_startup_disc_source : NULL,
                                  g_startup_direct_disc, g_startup_nfiles);
            g_startup_logged = 1;
            Host_InputResetLogBudget();
        }
    } else if (!want && g_log_fp) {
        host_log_close();
        g_log_path[0] = '\0';
        g_startup_logged = 0;
    }
}

void Host_Quit(const char *why) {
    Host_Log("[host] quitting: %s (vblanks=%llu)\n", why ? why : "exit", g_vblank_count);
    if (Host_ConfigNeedsWrite()) {
        Host_ConfigSave();
    }
    Host_InputShutdown();
    Host_SioShutdown();
    Host_MusicShutdown();
    Host_AudioClose();
    Host_PakClose();
    if (g_gpu_wrap) {
        SDL_DestroyTexture(g_gpu_wrap);
        g_gpu_wrap = NULL;
    }
    if (g_theatre_tex) {
        SDL_DestroyTexture(g_theatre_tex);
        g_theatre_tex = NULL;
    }
    if (g_ovl_tex) {
        SDL_DestroyTexture(g_ovl_tex);
        g_ovl_tex = NULL;
    }
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
        g_texture = NULL;
    }
    if (g_gpu_pic) {
        PsxHw_Release(g_gpu_pic);
        g_gpu_pic = NULL;
    }
    if (g_gpu_dev) {
        PsxHd_SetGpu(0);
        PsxHw_Shutdown();
    }
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = NULL;
    }
    if (g_gpu_dev) {
        SDL_DestroyGPUDevice(g_gpu_dev);
        g_gpu_dev = NULL;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = NULL;
    }
    free(g_frame_buf);
    g_frame_buf = NULL;
    g_frame_cap = 0;
    host_log_close();
    SDL_Quit();
    exit(0);
}

void Host_DisplayOn(void) {
    static int first = 1;
    if (first) {
        first = 0;
        printf("[host] display enabled (vblank=%llu)\n", g_vblank_count);
        fflush(stdout);
    }
}

unsigned long long Host_VBlankCount(void) {
    return g_vblank_count;
}

int Host_MoviesOn(void) {
    if (g_force_movies) {
        return 1;
    }
    if (g_no_window || Host_Config()->skip_fmvs) {
        return 0;
    }
    return 1;
}

int Host_SkipStartupFmvs(void) {
    return Host_Config()->skip_startup_fmvs != 0;
}

int Host_SkipStartupAll(void) {
    return Host_Config()->skip_startup_all != 0;
}

int Host_SoftResetConsumeSkipStartup(void) {
    int v = g_soft_reset_skip_startup;
    g_soft_reset_skip_startup = 0;
    return v;
}

static void host_check_soft_reset(void) {
    unsigned short raw = Host_PadRawButtons(0);
    if ((raw & AC_SOFT_RESET_MASK) == AC_SOFT_RESET_MASK) {
        if (!g_soft_reset_latched && g_soft_reset_jmp_valid) {
            g_soft_reset_latched = 1;
            longjmp(g_soft_reset_jmp, 1);
        }
    } else {
        g_soft_reset_latched = 0;
    }
}

int Host_CardLoad(int port, unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 0;
}

int Host_CardStore(int port, const unsigned char *buf, int size) {
    (void)port; (void)buf; (void)size;
    return 1;
}

static void pump_events(void) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            Host_Quit("window closed");
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE && Theatre_Active()) {
            if (!ev.key.repeat) {
                Theatre_Escape();
            }
            continue;
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.scancode == SDL_SCANCODE_ESCAPE) {
            Host_OverlayToggle();
            continue;
        }
        if (Host_OverlayIsOpen()) {
            switch (ev.type) {
            case SDL_EVENT_GAMEPAD_ADDED:
            case SDL_EVENT_GAMEPAD_REMOVED:
            case SDL_EVENT_GAMEPAD_REMAPPED:
            case SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED:
            case SDL_EVENT_JOYSTICK_ADDED:
            case SDL_EVENT_JOYSTICK_REMOVED:
                Host_InputHandleEvent(&ev);
                break;
            default:
                break;
            }
            Host_OverlayHandleEvent(&ev);
            continue;
        }
        Host_InputHandleEvent(&ev);
    }
    if (!Host_OverlayIsOpen()) {
        Host_InputPoll(g_no_window);
        if (!Theatre_Active()) {
            host_check_soft_reset();
        }
    }
}

static void compute_dst_rect(int w, int h, int wide_mode, SDL_FRect *dst) {
    int rw = 0, rh = 0;
    float target_ar = (wide_mode == PSXHD_ASPECT_16_9) ? (16.0f / 9.0f)
                    : (wide_mode == PSXHD_ASPECT_16_10) ? (16.0f / 10.0f)
                    : (4.0f / 3.0f);

    SDL_GetRenderOutputSize(g_renderer, &rw, &rh);
    if (rw > 0 && rh > 0) {
        float win_ar = (float)rw / (float)rh;
        if (win_ar > target_ar) {
            dst->h = (float)rh;
            dst->w = dst->h * target_ar;
            dst->x = ((float)rw - dst->w) * 0.5f;
            dst->y = 0.0f;
        } else {
            dst->w = (float)rw;
            dst->h = dst->w / target_ar;
            dst->x = 0.0f;
            dst->y = ((float)rh - dst->h) * 0.5f;
        }
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->w = (float)w;
        dst->h = (float)h;
    }
}

static void draw_scanlines(const SDL_FRect *dst, int scanlines) {
    static const Uint8 k_alpha[4] = { 0, 40, 80, 120 };
    int sl;
    float step, y;

    if (scanlines <= 0) {
        return;
    }
    sl = scanlines < 3 ? scanlines : 3;
    step = floorf(dst->h / 240.0f);
    if (step < 2.0f) {
        step = 2.0f;
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, k_alpha[sl]);
    for (y = floorf(dst->y) + 1.0f; y < dst->y + dst->h; y += step) {
        SDL_FRect line = { dst->x, y, dst->w, 1.0f };
        SDL_RenderFillRect(g_renderer, &line);
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
}

static void apply_texture_scale_mode(SDL_Texture *tex, int scale_filter) {
    SDL_ScaleMode mode = SDL_SCALEMODE_NEAREST;
    if (scale_filter == 1) {
        mode = SDL_SCALEMODE_PIXELART;
    } else if (scale_filter == 2) {
        mode = SDL_SCALEMODE_LINEAR;
    }
    if (!SDL_SetTextureScaleMode(tex, mode)) {
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
    }
}

/* Theatre mode's interface over the picture: drawn a pixel a texel and shown a whole number of times larger. */
static void draw_theatre_layer(const SDL_FRect *dst) {
    static TheatreView shown;
    int k = TheatreSkin_Scale((int)dst->h);
    int w = (int)dst->w / k, h = (int)dst->h / k;
    SDL_FRect r = { dst->x, dst->y, (float)(w * k), (float)(h * k) };

    if (w < 1 || h < 1) {
        return;
    }
    if (!g_theatre_tex || g_theatre_w != w || g_theatre_h != h) {
        if (g_theatre_tex) {
            SDL_DestroyTexture(g_theatre_tex);
        }
        free(g_theatre_buf);
        g_theatre_buf = malloc((size_t)w * (size_t)h * sizeof(*g_theatre_buf));
        g_theatre_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        g_theatre_w = w;
        g_theatre_h = h;
        memset(&shown, 0, sizeof(shown));
        if (g_theatre_tex) {
            SDL_SetTextureBlendMode(g_theatre_tex, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(g_theatre_tex, SDL_SCALEMODE_NEAREST);
        }
    }
    if (g_theatre_tex && g_theatre_buf) {
        if (memcmp(&shown, Theatre_View(), sizeof(shown)) != 0) {
            shown = *Theatre_View();
            memset(g_theatre_buf, 0, (size_t)w * (size_t)h * sizeof(*g_theatre_buf));
            TheatreSkin_Render(g_theatre_buf, w, h, &shown, 1);
            SDL_UpdateTexture(g_theatre_tex, NULL, g_theatre_buf, w * 4);
        }
        SDL_RenderTexture(g_renderer, g_theatre_tex, NULL, &r);
    }
}

static void present_frame(void) {
    AcConfig *c = Host_Config();
    int w = 0, h = 0, ok = 0, wide_mode = PSXHD_ASPECT_4_3;

    if (g_no_window) {
        if (PsxHd_Gpu()) {
            void *tex = NULL;
            int tw = 0, th = 0, sx = 0, sy = 0, sw = 0, sh = 0;
            PsxGpu_DisplayTexture(&tex, &tw, &th, &sx, &sy, &sw, &sh);
        }
        return;
    }
    if (!g_renderer) {
        return;
    }
    if (PsxHd_Gpu()) {
        void *tex = NULL;
        int tw = 0, th = 0, sx = 0, sy = 0, sw = 0, sh = 0;
        if (PsxGpu_DisplayTexture(&tex, &tw, &th, &sx, &sy, &sw, &sh) && tex && sw > 0 && sh > 0) {
            if (!g_gpu_pic || !g_gpu_wrap || g_gpu_pic_w != sw || g_gpu_pic_h != sh) {
                SDL_PropertiesID props;
                if (g_gpu_wrap) {
                    SDL_DestroyTexture(g_gpu_wrap);
                    g_gpu_wrap = NULL;
                }
                if (g_gpu_pic) {
                    PsxHw_Release(g_gpu_pic);
                    g_gpu_pic = NULL;
                }
                g_gpu_pic = PsxHw_Create(sw, sh);
                g_gpu_pic_w = sw;
                g_gpu_pic_h = sh;
                if (g_gpu_pic) {
                    props = SDL_CreateProperties();
                    SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, g_gpu_pic);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_ABGR8888);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_TARGET);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, sw);
                    SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, sh);
                    g_gpu_wrap = SDL_CreateTextureWithProperties(g_renderer, props);
                    SDL_DestroyProperties(props);
                    if (g_gpu_wrap) {
                        SDL_SetTextureBlendMode(g_gpu_wrap, SDL_BLENDMODE_NONE);
                        apply_texture_scale_mode(g_gpu_wrap, c->scale_filter);
                    }
                }
            }
            if (g_gpu_pic && g_gpu_wrap) {
                SDL_FRect dst;
                if (PsxHd_SharpenActive()) {
                    PsxHw_Sharpen(tex, sx, sy, sw, sh, g_gpu_pic, PsxHd_SharpenActive());
                } else {
                    PsxHw_Copy(tex, sx, sy, sw, sh, g_gpu_pic);
                }
                wide_mode = (PsxHd_LastMargin() > 0) ? PsxHd_Wide() : PSXHD_ASPECT_4_3;
                compute_dst_rect(sw, sh, wide_mode, &dst);
                SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
                SDL_RenderClear(g_renderer);
                apply_texture_scale_mode(g_gpu_wrap, c->scale_filter);
                SDL_RenderTexture(g_renderer, g_gpu_wrap, NULL, &dst);
                draw_scanlines(&dst, c->scanlines);
                if (Theatre_View() != NULL) {
                    draw_theatre_layer(&dst);
                } else if (Host_OverlayIsVisible()) {
                    if (!g_ovl_tex) {
                        g_ovl_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                      SDL_TEXTUREACCESS_STREAMING, 640, 480);
                        if (g_ovl_tex) {
                            SDL_SetTextureBlendMode(g_ovl_tex, SDL_BLENDMODE_BLEND);
                            SDL_SetTextureScaleMode(g_ovl_tex, SDL_SCALEMODE_NEAREST);
                        }
                    }
                    if (g_ovl_tex) {
                        memset(g_ovl_buf, 0, sizeof(g_ovl_buf));
                        Host_OverlayRenderArgb(g_ovl_buf, 640, 480);
                        SDL_UpdateTexture(g_ovl_tex, NULL, g_ovl_buf, 640 * 4);
                        SDL_RenderTexture(g_renderer, g_ovl_tex, NULL, &dst);
                    }
                }
                SDL_RenderPresent(g_renderer);
                return;
            }
        }
    }
    if (PsxHd_On() && PsxGpu_ReadDisplayHd(NULL, &w, &h) && w > 0 && h > 0) {
        if (ensure_frame_buf((size_t)w * (size_t)h) &&
            PsxGpu_ReadDisplayHd(g_frame_buf, &w, &h) && w > 0 && h > 0) {
            ok = 1;
            wide_mode = (PsxHd_LastMargin() > 0) ? PsxHd_Wide() : PSXHD_ASPECT_4_3;
        }
    }
    if (!ok) {
        if (ensure_frame_buf(640u * 480u) &&
            PsxGpu_ReadDisplay(g_frame_buf, &w, &h) && w > 0 && h > 0) {
            ok = 1;
            wide_mode = PSXHD_ASPECT_4_3;
        }
    }
    if (ok) {
        SDL_FRect dst;
        const uint32_t *large = TheatreSkin_Enlarge(g_frame_buf, &w, &h);

        if (large && ensure_frame_buf((size_t)w * (size_t)h)) {
            memcpy(g_frame_buf, large, (size_t)w * (size_t)h * sizeof(*g_frame_buf));
        }
        if (!g_texture || g_tex_w != w || g_tex_h != h) {
            if (g_texture) {
                SDL_DestroyTexture(g_texture);
            }
            g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_XRGB8888,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
            g_tex_w = w;
            g_tex_h = h;
        }
        compute_dst_rect(w, h, wide_mode, &dst);
        if (g_texture) {
            apply_texture_scale_mode(g_texture, c->scale_filter);
            Host_OverlayComposite(g_frame_buf, w, h);
            SDL_UpdateTexture(g_texture, NULL, g_frame_buf, w * 4);
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderClear(g_renderer);
            SDL_RenderTexture(g_renderer, g_texture, NULL, &dst);
            draw_scanlines(&dst, c->scanlines);
            SDL_RenderPresent(g_renderer);
        }
    } else {
        SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
        SDL_RenderClear(g_renderer);
        SDL_RenderPresent(g_renderer);
    }
}

static float host_display_hz(void) {
    if (g_window) {
        SDL_DisplayID did = SDL_GetDisplayForWindow(g_window);
        if (did != 0) {
            const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(did);
            if (dm) {
                if (dm->refresh_rate_numerator > 0 && dm->refresh_rate_denominator > 0) {
                    return (float)dm->refresh_rate_numerator / (float)dm->refresh_rate_denominator;
                }
                if (dm->refresh_rate > 1.0f) {
                    return dm->refresh_rate;
                }
            }
        }
    }
    return 60.0f;
}

void Host_TheatrePump(void) {
    pump_events();
}

void Host_TheatrePresent(int paced) {
    static Uint64 next; /* when the next picture is due */
    static int ticks;
    float hz = host_display_hz();
    float fps = 60.0f;
    Uint64 now, step, early;

    if (g_no_window || !paced) {
        present_frame();
        if (paced) {
            Host_OverlayTick();
        }
        return;
    }
    if (Host_Config()->framerate == AC_FPS_30) {
        fps = 30.0f;
    } else if (Host_Config()->framerate == AC_FPS_120) {
        fps = 120.0f;
    } else if (Host_Config()->framerate == AC_FPS_UNLOCKED) {
        fps = hz;
    }
    /* The overlay's toasts count vblanks. */
    ticks += 60;
    while (ticks >= (int)fps) {
        ticks -= (int)fps;
        Host_OverlayTick();
    }
    step = (Uint64)(1.0e9f / fps);
    if (Host_Config()->vsync == 0 || hz > fps * 1.05f) { /* else the display paces it */
        /* The wait comes before the present, which itself waits for the display's next refresh. A picture that
         * is late keeps its place in the schedule, so the next ones catch up; more than one late starts anew. */
        now = SDL_GetTicksNS();
        early = Host_Config()->vsync != 0 ? (Uint64)(0.5e9f / hz) : 0;
        if (now > next + step || next > now + 100000000ULL) {
            next = now;
        }
        if (next > now + early) {
            SDL_DelayPrecise(next - early - now);
        }
        next += step;
    }
    present_frame();
}

void Host_TheatreLeft(void) {
    AcPacer_Invalidate(&g_pacer);
    Host_ResetVBlankClock();
}

static void host_vblank_tick_core(void) {
    g_vblank_count++;
    Host_OverlayTick();
    Host_SioPoll(0);
    Psyq_VBlank();
    Host_AudioFeed();
}

static void host_vblank_post(void) {
    int i;
    if (g_shot_dir && g_shot_count > 0) {
        for (i = 0; i < g_shot_count; i++) {
            if (g_shot_at[i] == g_vblank_count) {
                char tag[64];
                snprintf(tag, sizeof(tag), "shot_%04llu", g_vblank_count);
                Host_SaveShot(g_shot_dir, tag);
            }
        }
    }
    if (g_max_vblanks > 0 && g_vblank_count >= g_max_vblanks) {
        Host_Quit("reached --vblanks");
    }
}

static void host_fire_vblanks(int n) {
    int i;
    for (i = 0; i < n; i++) {
        host_vblank_tick_core();
        host_vblank_post();
    }
}

void Host_CombatTickWait(void) {
    uint64_t sleep_ns = 0;
    int vbs;

    vbs = AcPacer_CombatTickWaitBegin(&g_pacer, SDL_GetTicksNS(), g_fast, &sleep_ns);
    if (g_fast) {
        host_fire_vblanks(vbs);
        pump_events();
        present_frame();
        return;
    }
    if (sleep_ns > 0) {
        SDL_DelayPrecise(sleep_ns);
    }
    vbs = AcPacer_DrainVBlanks(&g_pacer, g_pacer.tick_end_ns);
    host_fire_vblanks(vbs);
    pump_events();
    present_frame();

    if (!g_no_window && Host_OverlayIsOpen()) {
        while (!g_no_window && Host_OverlayIsOpen()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Theatre_RunRequest();
        Host_ResetVBlankClock();
    }
}

void Host_SubframeBegin(int fps_mode) {
    AcPacer_SubframeBegin(&g_pacer, fps_mode, g_fast, Host_Config()->vsync != 0,
                          host_display_hz(), SDL_GetTicksNS());
}

int Host_SubframeNext(int *out_num, int *out_den) {
    return AcPacer_SubframeNext(&g_pacer, SDL_GetTicksNS(), out_num, out_den);
}

void Host_SubframeSync(void) {
    uint64_t pre_sleep_ns;
    uint64_t post_sleep_ns;
    int vbs = 0;

    pre_sleep_ns = AcPacer_SubframePreSleepNs(&g_pacer, SDL_GetTicksNS());
    if (pre_sleep_ns > 0) {
        SDL_DelayPrecise(pre_sleep_ns);
    }
    pump_events();
    present_frame();
    post_sleep_ns = AcPacer_SubframeAfterPresent(&g_pacer, SDL_GetTicksNS(), &vbs);
    if (post_sleep_ns > 0) {
        SDL_DelayPrecise(post_sleep_ns);
        AcPacer_SubframeRecordPresent(&g_pacer, SDL_GetTicksNS());
        vbs = AcPacer_DrainVBlanks(&g_pacer, SDL_GetTicksNS());
    }
    host_fire_vblanks(vbs);

    if (!g_no_window && Host_OverlayIsOpen()) {
        while (!g_no_window && Host_OverlayIsOpen()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Theatre_RunRequest();
        Host_ResetVBlankClock();
        g_pacer.tick_end_ns = SDL_GetTicksNS();
        g_pacer.sub_count = g_pacer.max_subs;
    }
}

void Host_SubframeFinish(void) {
    int vbs = AcPacer_SubframeFinish(&g_pacer, SDL_GetTicksNS());
    host_fire_vblanks(vbs);
}

void Host_VBlank(void) {
    int use_vsync_60 = 0;

    if (g_pacer.clock_valid) {
        AcPacer_Invalidate(&g_pacer);
        Host_ResetVBlankClock();
    }
    if (!g_fast) {
        float disp_hz = host_display_hz();
        use_vsync_60 = (!g_no_window && g_renderer && Host_Config()->vsync != 0 &&
                        disp_hz >= 58.5f && disp_hz <= 61.5f);
        if (!use_vsync_60) {
            Uint64 target = g_clock_t0 + (g_vblank_count + 1ULL) * AC_VBLANK_PERIOD_NS;
            Uint64 now = SDL_GetTicksNS();
            if (now > target + 2ULL * AC_VBLANK_PERIOD_NS) {
                Host_ResetVBlankClock();
            } else if (target > now) {
                SDL_DelayPrecise(target - now);
            }
        }
    }
    host_vblank_tick_core();
    pump_events();
    if (use_vsync_60) {
        Uint64 target = g_clock_t0 + g_vblank_count * AC_VBLANK_PERIOD_NS;
        Uint64 now;
        present_frame();
        now = SDL_GetTicksNS();
        if (now + 500000ULL < target) {
            SDL_DelayPrecise(target - now);
        } else if (now > target + 2ULL * AC_VBLANK_PERIOD_NS) {
            Host_ResetVBlankClock();
        } else if (now >= target) {
            g_clock_t0 = now - g_vblank_count * AC_VBLANK_PERIOD_NS;
        }
    } else {
        present_frame();
    }

    if (!g_no_window && Host_OverlayIsOpen()) {
        while (!g_no_window && Host_OverlayIsOpen()) {
            pump_events();
            Host_SioPoll(0);
            present_frame();
            SDL_DelayPrecise(AC_VBLANK_PERIOD_NS);
        }
        Host_ResetVBlankClock();
    }
    if (Theatre_RunRequest()) {
        Host_ResetVBlankClock();
    }

    host_vblank_post();
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int load_boot_exe(void) {
    static const char *const candidates[] = { "\\SLUS_013.23;1", "\\SCUS_941.82;1" };
    const char *found_name = NULL;
    int lba = 0, file_size = 0;
    int nsecs, s;
    size_t i;
    uint8_t *buf;
    uint8_t sec_body[2336];
    uint32_t taddr, tsize;
    uint32_t *ram_words;
    uint32_t off;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        if (Host_PakFind(candidates[i], &lba, &file_size) >= 0) {
            found_name = candidates[i];
            break;
        }
    }
    if (!found_name) {
        fprintf(stderr, "[host] could not find SCUS_941.82 or SLUS_013.23 on disc\n");
        return -1;
    }
    if (file_size < 0x800) {
        fprintf(stderr, "[host] invalid boot EXE size %d for %s\n", file_size, found_name);
        return -1;
    }
    nsecs = (file_size + 2047) / 2048;
    buf = (uint8_t *)malloc((size_t)nsecs * 2048u);
    if (!buf) {
        return -1;
    }
    for (s = 0; s < nsecs; s++) {
        if (Host_PakSector(lba + s, sec_body) < 0) {
            fprintf(stderr, "[host] failed reading boot EXE %s sector %d (LBA %d)\n", found_name, s, lba + s);
            free(buf);
            return -1;
        }
        memcpy(buf + (size_t)s * 2048u, sec_body + 8, 2048u);
    }
    if (memcmp(buf, "PS-X EXE", 8) != 0) {
        fprintf(stderr, "[host] %s is not a PS-X EXE\n", found_name);
        free(buf);
        return -1;
    }
    taddr = read_le32(buf + 0x18);
    tsize = read_le32(buf + 0x1C);
    if (taddr < 0x80010000u || (taddr & 0x1FFFFFu) + tsize > PS1_RAM_SIZE) {
        fprintf(stderr, "[host] invalid EXE text range 0x%08X..+0x%X\n", taddr, tsize);
        free(buf);
        return -1;
    }
    memset(Ps1_Ram, 0, PS1_RAM_SIZE);
    memcpy(Ps1_Ram + (taddr & 0x1FFFFFu), buf + 0x800, tsize);
    free(buf);

    /* Ensure the low-window assumption holds so 32-bit pointer relocations and 24-bit OT links stay exact. */
    if ((uintptr_t)Ps1_Ram >= 0x80000000ULL || (uintptr_t)Ps1_Heap >= 0x80000000ULL ||
        (uintptr_t)g_sio_mmio >= 0x80000000ULL || (uintptr_t)&g_sio_word_mmio >= 0x80000000ULL ||
        (uintptr_t)g_irq_mmio >= 0x80000000ULL) {
        fprintf(stderr, "[host] FATAL: Ps1_Ram=%p / Ps1_Heap=%p or MMIO dummy is above 2 GB\n",
                (void *)Ps1_Ram, (void *)Ps1_Heap);
        return -1;
    }
    {
        uintptr_t ot_win = (uintptr_t)Ps1_Ram & ~(uintptr_t)0xFFFFFFULL;
        if ((((uintptr_t)Ps1_Ram + PS1_RAM_SIZE - 1u) & ~(uintptr_t)0xFFFFFFULL) != ot_win ||
            ((uintptr_t)Ps1_Heap & ~(uintptr_t)0xFFFFFFULL) != ot_win ||
            (((uintptr_t)Ps1_Heap + PS1_HEAP_SIZE - 1u) & ~(uintptr_t)0xFFFFFFULL) != ot_win) {
            fprintf(stderr, "[host] FATAL: Ps1_Ram=%p and Ps1_Heap=%p do not share one 16 MB OT window\n",
                    (void *)Ps1_Ram, (void *)Ps1_Heap);
            return -1;
        }
    }

    /* Relocate known PS1 RAM pointer words inside main's .rodata / .sdata.
     * D_800112C8 holds the overlay load address (0x8004ADA0), and D_80039BD4/BD8/BEC point to MMIO. */
    ram_words = (uint32_t *)Ps1_Ram;
    off = (0x800112C8u & 0x1FFFFFu) / 4u;
    ram_words[off] = (uint32_t)(uintptr_t)PS1_RAM(ram_words[off]);
    ram_words[(0x80039BD4u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_sio_mmio;
    ram_words[(0x80039BD8u & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)&g_sio_word_mmio;
    ram_words[(0x80039BECu & 0x1FFFFFu) / 4u] = (uint32_t)(uintptr_t)g_irq_mmio;

    Host_Log("[host] loaded %s -> Ps1_Ram+0x%X (size=0x%X, Ps1_Ram=%p)\n",
             found_name, taddr & 0x1FFFFFu, tsize, (void *)Ps1_Ram);
    return 0;
}

int main(int argc, char **argv) {
    const char *assets_dir = "assets/ac1";
    const char *exe_dir;
    char exe_assets[1200];
    char exe_assets_idx[1240];
    char default_assets_idx[1200];
    char portable_marker[1200];
    char exe_settings[1200];
    char exe_saves[1200];
    int has_save_dir = 0;
    int force_portable = 0;
    int assets_explicit = 0;
    const char *log_path_cli = NULL;
    const char *disc_image_cli = NULL;
    int open_installer = 0;
    const char *install_image = NULL;
    const char *verify_image = NULL;
    const char *extract_chd_image = NULL;
    const char *installer_out = NULL;
    char chosen_path[1200];
    int direct_disc_mode = 0;
    const char *disc_source = NULL;
    AcConfig *cfg;
    int split_pads = 0;
    int i, nfiles;

    /* Verify Ps1_Ram and Ps1_Heap stay below 2 GB in a single 16 MB OT link window. */
    {
        uintptr_t ram_addr = (uintptr_t)Ps1_Ram;
        uintptr_t heap_end = (uintptr_t)Ps1_Heap + PS1_HEAP_SIZE;
        if (ram_addr >= 0x80000000ULL || heap_end > 0x80000000ULL ||
            (ram_addr & ~(uintptr_t)0xFFFFFFu) != ((heap_end - 1u) & ~(uintptr_t)0xFFFFFFu)) {
            fprintf(stderr,
                    "[host] invalid PS1 arena layout: Ps1_Ram=%p Ps1_Heap=%p heap_end=0x%llX "
                    "(must be < 2 GB in one 16 MB window)\n",
                    (void *)Ps1_Ram, (void *)Ps1_Heap, (unsigned long long)heap_end);
            return 1;
        }
    }

    init_exe_dir(argc > 0 ? argv[0] : NULL);
    exe_dir = Host_ExeDir();

    /* First pass: pick up --save-dir, --portable, and --no-window before loading settings.ini. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) {
            Host_CardSetDir(argv[++i]);
            has_save_dir = 1;
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            log_path_cli = argv[++i];
            snprintf(g_log_cli_path, sizeof(g_log_cli_path), "%s", log_path_cli);
        } else if (strcmp(argv[i], "--portable") == 0) {
            force_portable = 1;
        } else if (strcmp(argv[i], "--no-window") == 0) {
            g_no_window = 1;
        } else if (strcmp(argv[i], "--renderer") == 0 && i + 1 < argc) {
            const char *r = argv[++i];
            if (strcmp(r, "gpu") == 0) {
                g_renderer_cli = 2;
            } else if (strcmp(r, "soft") == 0) {
                g_renderer_cli = 1;
            }
        }
    }
    snprintf(portable_marker, sizeof(portable_marker), "%sportable.txt", exe_dir);
    snprintf(exe_settings, sizeof(exe_settings), "%ssettings.ini", exe_dir);
    snprintf(exe_saves, sizeof(exe_saves), "%ssaves", exe_dir);
    if (force_portable || file_exists(portable_marker) ||
        (!has_save_dir && (file_exists(exe_settings) || dir_exists_host(exe_saves)))) {
        g_portable = 1;
        if (!has_save_dir) {
            char portable_saves[1200];
            snprintf(portable_saves, sizeof(portable_saves), "%ssaves/", exe_dir);
            SDL_CreateDirectory(portable_saves);
            Host_CardSetDir(portable_saves);
        }
        printf("[host] portable mode enabled (data=%s, saves=%s)\n", Host_DataDir(), Host_CardGetDir());
        fflush(stdout);
    }
    Host_ConfigLoad();
    if (!g_no_window && Host_ConfigNeedsWrite()) {
        Host_ConfigSave();
    }
    cfg = Host_Config();

#ifdef AC_HAVE_INSTALLER
    {
        static const HostPakImageOps img_ops = {
            ac_disc_open,
            ac_disc_close,
            ac_disc_file_count,
            ac_disc_get_file,
            ac_disc_read_sector
        };
        Host_PakRegisterImageOps(&img_ops);
    }
#endif

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            assets_dir = argv[++i];
            assets_explicit = 1;
        } else if (strcmp(argv[i], "--disc") == 0 && i + 1 < argc) {
            disc_image_cli = argv[++i];
        } else if (strcmp(argv[i], "--installer") == 0) {
            open_installer = 1;
        } else if (strcmp(argv[i], "--install") == 0 && i + 1 < argc) {
            install_image = argv[++i];
        } else if (strcmp(argv[i], "--verify-disc") == 0 && i + 1 < argc) {
            verify_image = argv[++i];
        } else if (strcmp(argv[i], "--extract-cd") == 0 && i + 1 < argc) {
            extract_chd_image = argv[++i];
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            installer_out = argv[++i];
        } else if (strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) {
            Host_CardSetDir(argv[++i]);
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            ++i; /* handled in first pass */
        } else if (strcmp(argv[i], "--diag") == 0) {
            cfg->diag_log = 1;
            cfg->diag_input = 1;
            cfg->diag_collision = 1;
        } else if (strcmp(argv[i], "--diag-log") == 0) {
            cfg->diag_log = 1;
        } else if (strcmp(argv[i], "--diag-input") == 0) {
            cfg->diag_input = 1;
        } else if (strcmp(argv[i], "--diag-collision") == 0) {
            cfg->diag_collision = 1;
        } else if (strcmp(argv[i], "--portable") == 0) {
            /* handled in first pass */
        } else if (strcmp(argv[i], "--music-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->music_dir, sizeof(cfg->music_dir), "%s", argv[++i]);
            cfg->custom_music = 1;
        } else if (strcmp(argv[i], "--custom-music") == 0) {
            cfg->custom_music = 1;
        } else if (strcmp(argv[i], "--cutscenes-dir") == 0 && i + 1 < argc) {
            snprintf(cfg->cutscenes_dir, sizeof(cfg->cutscenes_dir), "%s", argv[++i]);
            cfg->custom_cutscenes = 1;
        } else if (strcmp(argv[i], "--custom-cutscenes") == 0) {
            cfg->custom_cutscenes = 1;
        } else if (strcmp(argv[i], "--no-window") == 0) {
            g_no_window = 1;
        } else if (strcmp(argv[i], "--renderer") == 0 && i + 1 < argc) {
            const char *r = argv[++i];
            if (strcmp(r, "gpu") == 0) {
                g_renderer_cli = 2;
                cfg->gpu_renderer = 1;
            } else if (strcmp(r, "soft") == 0) {
                g_renderer_cli = 1;
                cfg->gpu_renderer = 0;
            } else {
                fprintf(stderr, "[host] invalid --renderer value (expected gpu or soft): %s\n", r);
                return 1;
            }
        } else if (strcmp(argv[i], "--movies") == 0) {
            g_force_movies = 1;
        } else if (strcmp(argv[i], "--skip-startup-movies") == 0) {
            cfg->skip_startup_fmvs = 1;
        } else if (strcmp(argv[i], "--skip-startup-all") == 0) {
            cfg->skip_startup_all = 1;
        } else if (strcmp(argv[i], "--skip-movies") == 0) {
            cfg->skip_fmvs = 1;
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            int s = atoi(argv[++i]);
            cfg->scale = s < 1 ? 1 : (s > 8 ? 8 : s);
        } else if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc) {
            const char *f = argv[++i];
            if (strcmp(f, "nearest") == 0 || strcmp(f, "0") == 0) {
                cfg->scale_filter = 0;
            } else if (strcmp(f, "pixelart") == 0 || strcmp(f, "1") == 0) {
                cfg->scale_filter = 1;
            } else if (strcmp(f, "linear") == 0 || strcmp(f, "2") == 0) {
                cfg->scale_filter = 2;
            } else {
                fprintf(stderr, "[host] invalid --filter value (expected nearest, pixelart, or linear): %s\n", f);
                return 1;
            }
        } else if (strcmp(argv[i], "--wide") == 0) {
            cfg->wide = PSXHD_ASPECT_16_9;
        } else if (strcmp(argv[i], "--no-wide") == 0) {
            cfg->wide = PSXHD_ASPECT_4_3;
        } else if (strcmp(argv[i], "--aspect") == 0 && i + 1 < argc) {
            const char *a = argv[++i];
            if (strcmp(a, "4:3") == 0 || strcmp(a, "0") == 0) {
                cfg->wide = PSXHD_ASPECT_4_3;
            } else if (strcmp(a, "16:9") == 0 || strcmp(a, "1") == 0) {
                cfg->wide = PSXHD_ASPECT_16_9;
            } else if (strcmp(a, "16:10") == 0 || strcmp(a, "2") == 0) {
                cfg->wide = PSXHD_ASPECT_16_10;
            } else {
                fprintf(stderr, "[host] invalid --aspect value (expected 4:3, 16:10, or 16:9): %s\n", a);
                return 1;
            }
        } else if (strcmp(argv[i], "--pgxp") == 0) {
            cfg->pgxp = 1;
        } else if (strcmp(argv[i], "--no-pgxp") == 0) {
            cfg->pgxp = 0;
        } else if (strcmp(argv[i], "--pgxp-tex") == 0) {
            cfg->pgxp_tex = 1;
        } else if (strcmp(argv[i], "--no-pgxp-tex") == 0) {
            cfg->pgxp_tex = 0;
        } else if (strcmp(argv[i], "--pgxp-zbuf") == 0) {
            cfg->pgxp_zbuf = 1;
        } else if (strcmp(argv[i], "--no-pgxp-zbuf") == 0) {
            cfg->pgxp_zbuf = 0;
        } else if (strcmp(argv[i], "--sharpen") == 0 && i + 1 < argc) {
            int sh = atoi(argv[++i]);
            cfg->sharpen = sh < 0 ? 0 : (sh > 100 ? 100 : sh);
        } else if (strcmp(argv[i], "--scanlines") == 0 && i + 1 < argc) {
            int sl = atoi(argv[++i]);
            cfg->scanlines = sl < 0 ? 0 : (sl > 3 ? 3 : sl);
        } else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) {
            const char *fv = argv[++i];
            if (strcmp(fv, "original") == 0 || strcmp(fv, "0") == 0) {
                cfg->framerate = AC_FPS_ORIGINAL;
            } else if (strcmp(fv, "30") == 0 || strcmp(fv, "1") == 0) {
                cfg->framerate = AC_FPS_30;
            } else if (strcmp(fv, "60") == 0 || strcmp(fv, "2") == 0) {
                cfg->framerate = AC_FPS_60;
            } else if (strcmp(fv, "120") == 0 || strcmp(fv, "3") == 0) {
                cfg->framerate = AC_FPS_120;
            } else if (strcmp(fv, "unlocked") == 0 || strcmp(fv, "4") == 0) {
                cfg->framerate = AC_FPS_UNLOCKED;
            } else {
                fprintf(stderr, "[host] invalid --fps value (expected original, 30, 60, 120, or unlocked): %s\n", fv);
                return 1;
            }
        } else if (strcmp(argv[i], "--lock-30fps") == 0) {
            cfg->framerate = AC_FPS_30;
        } else if (strcmp(argv[i], "--smooth-60") == 0) {
            cfg->framerate = AC_FPS_60;
        } else if (strcmp(argv[i], "--no-smooth-60") == 0) {
            cfg->framerate = AC_FPS_ORIGINAL;
        } else if (strcmp(argv[i], "--camera-dist") == 0 && i + 1 < argc) {
            int v = atoi(argv[++i]);
            if (v <= 4 && v >= 0) cfg->camera_step = v;
            else if (v <= 112) cfg->camera_step = 0;
            else if (v <= 137) cfg->camera_step = 1;
            else if (v <= 162) cfg->camera_step = 2;
            else if (v <= 187) cfg->camera_step = 3;
            else cfg->camera_step = 4;
        } else if (strcmp(argv[i], "--deadzone") == 0 && i + 1 < argc) {
            int dz = atoi(argv[++i]);
            cfg->deadzone_pct = dz < 0 ? 0 : (dz > 50 ? 50 : dz);
        } else if (strcmp(argv[i], "--volume") == 0 && i + 1 < argc) {
            int vol = atoi(argv[++i]);
            cfg->master_volume = vol < 0 ? 0 : (vol > 100 ? 100 : vol);
        } else if (strcmp(argv[i], "--press") == 0 && i + 1 < argc) {
            if (Host_InputAddPress(argv[++i], 0) != 0) {
                fprintf(stderr, "[host] invalid --press spec (expected VBLANK:BTN:LEN): %s\n", argv[i]);
                return 1;
            }
        } else if (strncmp(argv[i], "--theatre", 9) == 0) {
            int taken = Theatre_Option(argv[i], i + 1 < argc ? argv[i + 1] : NULL, g_shot_dir);
            if (taken <= 0) {
                fprintf(stderr, "[host] unknown theatre option or bad value: %s\n", argv[i]);
                return 1;
            }
            i += taken - 1;
        } else if (strcmp(argv[i], "--fast") == 0) {
            g_fast = 1;
        } else if (strcmp(argv[i], "--split-pads") == 0) {
            split_pads = 1;
        } else if (strcmp(argv[i], "--lan-host") == 0) {
            int port = HOST_SIO_DEFAULT_PORT;
            if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9') {
                port = atoi(argv[++i]);
            }
            if (Host_SioConfigureHost(port) != 0) {
                return 1;
            }
        } else if (strcmp(argv[i], "--lan-join") == 0 && i + 1 < argc) {
            if (Host_SioConfigureJoin(argv[++i]) != 0) {
                return 1;
            }
        } else if (strcmp(argv[i], "--vblanks") == 0 && i + 1 < argc) {
            g_max_vblanks = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--shot-dir") == 0 && i + 1 < argc) {
            g_shot_dir = argv[++i];
        } else if (strcmp(argv[i], "--shot-at") == 0 && i + 1 < argc && g_shot_count < MAX_SHOTS) {
            g_shot_at[g_shot_count++] = strtoull(argv[++i], NULL, 10);
        } else {
            fprintf(stderr, "Usage: %s [--assets DIR] [--disc IMAGE] [--installer] [--install DISC] [--verify-disc DISC] [--extract-cd CHD] [--out PATH] [--save-dir DIR] [--log PATH] [--diag] [--diag-log] [--diag-input] [--diag-collision] [--portable] [--no-window] [--renderer gpu|soft] [--movies] [--skip-startup-movies] [--skip-startup-all] [--skip-movies] [--scale 1..8] [--filter nearest|pixelart|linear] [--wide|--no-wide] [--aspect 4:3|16:10|16:9] [--pgxp|--no-pgxp] [--pgxp-tex|--no-pgxp-tex] [--pgxp-zbuf|--no-pgxp-zbuf] [--sharpen 0..100] [--scanlines 0..3] [--fps original|30|60|120|unlocked] [--lock-30fps] [--smooth-60|--no-smooth-60] [--camera-dist 100..200] [--deadzone 0..50] [--volume 0..100] [--custom-music] [--music-dir DIR] [--custom-cutscenes] [--cutscenes-dir DIR] [--press V:BTN:L] [--fast] [--split-pads] [--lan-host [PORT]] [--lan-join HOST[:PORT]] [--vblanks N] [--shot-dir DIR] [--shot-at N] [--theatre] [--theatre-load FILE] [--theatre-from V] [--theatre-at TICK] [--theatre-press N:BTN:L] [--theatre-shot N] [--theatre-end] [--theatre-check] [--theatre-hash FILE]\n", argv[0]);
            host_log_close();
            return 1;
        }
    }

    Host_LogSyncConfig();

    snprintf(exe_assets, sizeof(exe_assets), "%sassets/ac1", exe_dir);
    if (!assets_explicit) {
        snprintf(default_assets_idx, sizeof(default_assets_idx), "%s/disc_index.txt", assets_dir);
        snprintf(exe_assets_idx, sizeof(exe_assets_idx), "%s/disc_index.txt", exe_assets);
        if (file_exists(exe_assets_idx)) {
            assets_dir = exe_assets;
        } else if (!file_exists(default_assets_idx)) {
            assets_dir = exe_assets;
        }
    }

    if (install_image || verify_image || extract_chd_image) {
#ifdef AC_HAVE_INSTALLER
        if (install_image) {
            return ac_installer_extract_cli(install_image, installer_out ? installer_out : assets_dir, 0);
        }
        if (verify_image) {
            return ac_installer_extract_cli(verify_image, NULL, 1);
        }
        return ac_installer_extract_chd_cli(extract_chd_image, installer_out ? installer_out : (assets_explicit ? assets_dir : NULL));
#else
        fprintf(stderr, "[host] built without embedded installer (reconfigure with -DAC_EMBED_INSTALLER=ON)\n");
        return 1;
#endif
    }

    if (open_installer) {
#ifdef AC_HAVE_INSTALLER
        int irc;
        chosen_path[0] = '\0';
        irc = ac_installer_run_gui(installer_out ? installer_out : assets_dir, 0, chosen_path, sizeof(chosen_path));
        if (irc == AC_INSTALLER_LAUNCH_DIR) {
            if (chosen_path[0]) {
                assets_dir = chosen_path;
            }
            cfg->disc_image[0] = '\0';
            if (!g_no_window) {
                Host_ConfigSave();
            }
            direct_disc_mode = 0;
        } else if (irc == AC_INSTALLER_LAUNCH_DISC && chosen_path[0]) {
            snprintf(cfg->disc_image, sizeof(cfg->disc_image), "%s", chosen_path);
            if (!g_no_window) {
                Host_ConfigSave();
            }
            disc_image_cli = cfg->disc_image;
            direct_disc_mode = 1;
        } else if (irc == AC_INSTALLER_CANCELLED) {
            return 0;
        } else {
            return 1;
        }
#else
        fprintf(stderr, "[host] built without embedded installer (reconfigure with -DAC_EMBED_INSTALLER=ON)\n");
        return 1;
#endif
    }

    Host_CardImportMcds();

    if (g_shot_dir) {
        SDL_CreateDirectory(g_shot_dir);
    }

    nfiles = -1;
    if (disc_image_cli) {
        nfiles = Host_PakOpenImage(disc_image_cli);
        if (nfiles <= 0) {
            fprintf(stderr, "[host] failed to open disc image %s\n", disc_image_cli);
            return 1;
        }
        direct_disc_mode = 1;
        disc_source = disc_image_cli;
    } else if (assets_explicit) {
        nfiles = Host_PakOpenDir(assets_dir);
        disc_source = assets_dir;
    } else {
        nfiles = Host_PakOpenDir(assets_dir);
        if (nfiles > 0) {
            disc_source = assets_dir;
        } else if (cfg->disc_image[0]) {
            nfiles = Host_PakOpenImage(cfg->disc_image);
            if (nfiles > 0) {
                direct_disc_mode = 1;
                disc_source = cfg->disc_image;
            } else {
                fprintf(stderr, "[host] saved disc_image unavailable (%s); opening setup\n", cfg->disc_image);
            }
        }
    }

#ifdef AC_HAVE_INSTALLER
    if (nfiles <= 0 && !g_no_window && !assets_explicit) {
        int irc;
        chosen_path[0] = '\0';
        irc = ac_installer_run_gui(exe_assets, 1, chosen_path, sizeof(chosen_path));
        if (irc == AC_INSTALLER_LAUNCH_DIR) {
            if (chosen_path[0]) {
                assets_dir = chosen_path;
            }
            cfg->disc_image[0] = '\0';
            Host_ConfigSave();
            nfiles = Host_PakOpenDir(assets_dir);
            direct_disc_mode = 0;
            disc_source = assets_dir;
        } else if (irc == AC_INSTALLER_LAUNCH_DISC && chosen_path[0]) {
            snprintf(cfg->disc_image, sizeof(cfg->disc_image), "%s", chosen_path);
            Host_ConfigSave();
            nfiles = Host_PakOpenImage(cfg->disc_image);
            direct_disc_mode = 1;
            disc_source = cfg->disc_image;
        } else if (irc == AC_INSTALLER_CANCELLED) {
            return 0;
        } else {
            return 1;
        }
    }
#endif
    if (nfiles <= 0) {
        fprintf(stderr, "[host] failed to open extracted disc at %s (run without --no-window for first-time setup, or pass --install <disc> / --disc <image>)\n", assets_dir);
        host_log_close();
        return 1;
    }
    Host_Log("[host] opened %s%s (%d files)\n",
             direct_disc_mode ? "disc image " : "",
             disc_source ? disc_source : assets_dir,
             nfiles);

    if (load_boot_exe() != 0) {
        host_log_close();
        return 1;
    }

    if (g_no_window) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, g_renderer_cli == 2 ? "offscreen" : "dummy");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
            host_log_close();
            return 1;
        }
        if (g_renderer_cli == 2) {
            g_gpu_dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
            if (g_gpu_dev && !PsxHw_Init(g_gpu_dev)) {
                SDL_DestroyGPUDevice(g_gpu_dev);
                g_gpu_dev = NULL;
            }
            if (!g_gpu_dev) {
                Host_Log("[host] GPU renderer unavailable (%s), software HD output\n", SDL_GetError());
            }
        }
    } else {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK)) {
            fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
            host_log_close();
            return 1;
        }
    }
    Host_AudioOpen(g_no_window);
    if (!g_no_window) {
        g_window = SDL_CreateWindow("Armored Core PC", 960, 720, SDL_WINDOW_RESIZABLE);
        if (g_window) {
            if (g_renderer_cli != 1) {
                g_gpu_dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
                if (!g_gpu_dev) {
                    Host_Log("[host] GPU renderer unavailable (%s), software HD output\n", SDL_GetError());
                } else if (!PsxHw_Init(g_gpu_dev)) {
                    SDL_DestroyGPUDevice(g_gpu_dev);
                    g_gpu_dev = NULL;
                } else {
                    g_renderer = SDL_CreateGPURenderer(g_gpu_dev, g_window);
                    if (!g_renderer) {
                        Host_Log("[host] SDL_CreateGPURenderer failed (%s), falling back to software\n", SDL_GetError());
                        PsxHw_Shutdown();
                        SDL_DestroyGPUDevice(g_gpu_dev);
                        g_gpu_dev = NULL;
                    }
                }
            }
            if (!g_renderer) {
                g_renderer = SDL_CreateRenderer(g_window, NULL);
            }
            Host_Log("[host] renderer: %s (gpu=%s, disp_hz=%.2f)\n",
                     g_renderer && SDL_GetRendererName(g_renderer) ? SDL_GetRendererName(g_renderer) : "none",
                     g_gpu_dev && SDL_GetGPUDeviceDriver(g_gpu_dev) ? SDL_GetGPUDeviceDriver(g_gpu_dev) : "software",
                     host_display_hz());
        }
        Host_InputInit(split_pads);
    }
    snprintf(g_startup_disc_source, sizeof(g_startup_disc_source), "%s", disc_source ? disc_source : "");
    g_startup_direct_disc = direct_disc_mode;
    g_startup_nfiles = nfiles;
    g_startup_ready = 1;
    if (g_log_fp) {
        host_log_startup_info(disc_source, direct_disc_mode, nfiles);
        g_startup_logged = 1;
    }

    PsxHd_SetThreads(0);
    Host_ConfigApply();
    Host_AchLoad();
    Host_MusicInit();

    g_clock_t0 = SDL_GetTicksNS();
    g_soft_reset_jmp_valid = 1;
    if (setjmp(g_soft_reset_jmp) != 0) {
        Host_Log("[host] soft reset (vblanks=%llu)\n", g_vblank_count);
        Theatre_SoftReset();
        VSyncCallback(NULL);
        SsEnd();
        Host_MusicOnXaStop();
        Host_MusicOnNestStop();
        Host_AudioClear();
        Psyq_CdReset();
        Psyq_ApiReset();
        Pgxp_SetNoZbuf(0);
        Host_SaveClearActiveRun();
        Host_AchClearSlot();
        Ac1_ResetFdat201State();
        Ac1_ResetFdat202State();
        Ac1_ResetFdat203State();
        Ac1_ResetFdat204State();
        AcPacer_Invalidate(&g_pacer);
        Host_ResetVBlankClock();
        if (load_boot_exe() != 0) {
            Host_Quit("soft reset boot reload failed");
        }
        g_soft_reset_skip_startup = 1;
    }
    Host_Log("[host] entering Armored Core main (func_80011F28)...\n");
    func_80011F28();
    g_soft_reset_jmp_valid = 0;
    Host_Quit("main returned");
    return 0;
}
