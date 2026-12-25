#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/host.h"
#include "host/input.h"
#include "host/theatre/theatre.h"

/* Multi-controller SDL3 input modeled on khdays-libntr's sim_Input.cpp:
 * - Track all connected SDL_Gamepads plus unmapped fallback SDL_Joysticks.
 * - Deduplicate by instance ID so a mapped gamepad never double-reports as a raw joystick.
 * - Handle hotplug events AND prune detached handles every frame.
 * - By default (single-player), OR all connected devices + keyboard into Port 0 so idle or
 *   virtual secondary controllers never steal or cancel Player 1 input.
 * - With --split-pads (2P VS mode), slot 0 + keyboard drive Port 0 and slot 1 drives Port 1. */

#define AC_MAX_CONTROLLERS     16
#define AC_MAX_PRESSES         64
#define AC_ANALOG_DEADZONE     5242
#define AC_AXIAL_DEADZONE      3600
#define AC_ANALOG_OUTER        30500
#define AC_MENU_STICK_DEADZONE 16384
#define AC_TRIGGER_ON          8192

/* PS1 digital pad button bit order (active high here; psyq/libapi.c inverts to active low). */
#define PS1_BTN_SELECT   (1u << 0)
#define PS1_BTN_L3       (1u << 1)
#define PS1_BTN_R3       (1u << 2)
#define PS1_BTN_START    (1u << 3)
#define PS1_BTN_UP       (1u << 4)
#define PS1_BTN_RIGHT    (1u << 5)
#define PS1_BTN_DOWN     (1u << 6)
#define PS1_BTN_LEFT     (1u << 7)
#define PS1_BTN_L2       (1u << 8)
#define PS1_BTN_R2       (1u << 9)
#define PS1_BTN_L1       (1u << 10)
#define PS1_BTN_R1       (1u << 11)
#define PS1_BTN_TRIANGLE (1u << 12)
#define PS1_BTN_CIRCLE   (1u << 13)
#define PS1_BTN_CROSS    (1u << 14)
#define PS1_BTN_SQUARE   (1u << 15)

typedef struct {
    SDL_Gamepad *pad;
    SDL_JoystickID id;
} GamepadSlot;

typedef struct {
    SDL_Joystick *joy;
    SDL_JoystickID id;
} JoystickSlot;

static GamepadSlot g_gamepads[AC_MAX_CONTROLLERS];
static int g_gamepad_count;
static JoystickSlot g_joysticks[AC_MAX_CONTROLLERS];
static int g_joystick_count;
static int g_split_pads;
static unsigned short g_pad_raw_buttons[2];
static unsigned short g_pad_buttons[2];
static int g_pad_stick_x[2][2];
static int g_pad_stick_y[2][2];
static unsigned int g_pad_stick_bind[2][2];
static unsigned int g_pad_lstick[2];
static unsigned int g_pad_rstick[2];
static int g_deadzone_pct = 10;
static int g_analog_curve = 1;
static int g_log_state_changes;
static unsigned short g_prev_log_raw;
static unsigned int g_prev_log_ls_mask;
static unsigned int g_prev_log_rs_mask;
static unsigned int g_prev_log_trig_bits;

void Host_InputResetLogBudget(void) {
    g_log_state_changes = 0;
    g_prev_log_raw = 0;
    g_prev_log_ls_mask = 0;
    g_prev_log_rs_mask = 0;
    g_prev_log_trig_bits = 0;
}

void Host_InputSetDeadzonePct(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 50) pct = 50;
    g_deadzone_pct = pct;
}

void Host_InputSetAnalogCurve(int blended) {
    g_analog_curve = blended ? 1 : 0;
}

static int current_deadzone(void) {
    int dz = (g_deadzone_pct * 32767) / 100;
    if (dz < 0) dz = 0;
    if (dz > AC_ANALOG_OUTER - 1000) dz = AC_ANALOG_OUTER - 1000;
    return dz;
}

typedef struct {
    unsigned long long start_vb;
    unsigned long long end_vb;
    unsigned int mask;
    int pct;
    int theatre; /* counted in pictures of a theatre session */
} ScriptedPress;

static ScriptedPress g_presses[AC_MAX_PRESSES];
static int g_press_count;

static unsigned int parse_button_name(const char *name) {
    if (SDL_strcasecmp(name, "Start") == 0)    return PS1_BTN_START;
    if (SDL_strcasecmp(name, "Select") == 0)   return PS1_BTN_SELECT;
    if (SDL_strcasecmp(name, "Cross") == 0)    return PS1_BTN_CROSS;
    if (SDL_strcasecmp(name, "Circle") == 0)   return PS1_BTN_CIRCLE;
    if (SDL_strcasecmp(name, "Square") == 0)   return PS1_BTN_SQUARE;
    if (SDL_strcasecmp(name, "Triangle") == 0) return PS1_BTN_TRIANGLE;
    if (SDL_strcasecmp(name, "Up") == 0)       return PS1_BTN_UP;
    if (SDL_strcasecmp(name, "Down") == 0)     return PS1_BTN_DOWN;
    if (SDL_strcasecmp(name, "Left") == 0)     return PS1_BTN_LEFT;
    if (SDL_strcasecmp(name, "Right") == 0)    return PS1_BTN_RIGHT;
    if (SDL_strcasecmp(name, "L1") == 0)       return PS1_BTN_L1;
    if (SDL_strcasecmp(name, "R1") == 0)       return PS1_BTN_R1;
    if (SDL_strcasecmp(name, "L2") == 0)       return PS1_BTN_L2;
    if (SDL_strcasecmp(name, "R2") == 0)       return PS1_BTN_R2;
    if (SDL_strcasecmp(name, "L3") == 0)       return PS1_BTN_L3;
    if (SDL_strcasecmp(name, "R3") == 0)       return PS1_BTN_R3;
    if (SDL_strcasecmp(name, "RUp") == 0)      return AC_KEY_RS_UP;
    if (SDL_strcasecmp(name, "RDown") == 0)    return AC_KEY_RS_DOWN;
    if (SDL_strcasecmp(name, "RLeft") == 0)    return AC_KEY_RS_LEFT;
    if (SDL_strcasecmp(name, "RRight") == 0)   return AC_KEY_RS_RIGHT;
    if (SDL_strcasecmp(name, "LUp") == 0)      return AC_KEY_LS_UP;
    if (SDL_strcasecmp(name, "LDown") == 0)    return AC_KEY_LS_DOWN;
    if (SDL_strcasecmp(name, "LLeft") == 0)    return AC_KEY_LS_LEFT;
    if (SDL_strcasecmp(name, "LRight") == 0)   return AC_KEY_LS_RIGHT;
    return 0;
}

int Host_InputAddPress(const char *spec, int theatre) {
    char btn[32];
    char *at;
    unsigned long long vb = 0, len = 0;
    unsigned int mask;
    int pct = 100;

    if (!spec || g_press_count >= AC_MAX_PRESSES) {
        return -1;
    }
    if (sscanf(spec, "%llu:%31[^:]:%llu", &vb, btn, &len) != 3 || len == 0) {
        return -1;
    }
    at = strchr(btn, '@');
    if (at) {
        *at = '\0';
        pct = atoi(at + 1);
        if (pct < 1) pct = 1;
        if (pct > 100) pct = 100;
    }
    mask = parse_button_name(btn);
    if (!mask) {
        return -1;
    }
    g_presses[g_press_count].start_vb = vb;
    g_presses[g_press_count].end_vb = vb + len;
    g_presses[g_press_count].mask = mask;
    g_presses[g_press_count].pct = pct;
    g_presses[g_press_count].theatre = theatre;
    g_press_count++;
    return 0;
}

unsigned long long Host_InputTheatrePressEnd(void) {
    unsigned long long end = 0;
    int i;
    for (i = 0; i < g_press_count; i++) {
        if (g_presses[i].theatre && g_presses[i].end_vb > end) {
            end = g_presses[i].end_vb;
        }
    }
    return end;
}

static unsigned short poll_scripted(unsigned long long vb) {
    unsigned short btns = 0;
    int i;
    for (i = 0; i < g_press_count; i++) {
        if (g_presses[i].theatre == Theatre_Active() && vb >= g_presses[i].start_vb && vb < g_presses[i].end_vb) {
            btns |= (unsigned short)(g_presses[i].mask & 0xFFFFu);
        }
    }
    return btns;
}

static void rescale_stick_2d(int raw_x, int raw_y, int *out_x, int *out_y) {
    double r = sqrt((double)raw_x * (double)raw_x + (double)raw_y * (double)raw_y);
    int dz = current_deadzone();
    int axial_dz = (dz * 7) / 10;
    double norm, ar;
    int scaled, ax, ay, sx, sy;

    if (r <= (double)dz) {
        *out_x = 0;
        *out_y = 0;
        return;
    }
    norm = (r - (double)dz) / (double)(AC_ANALOG_OUTER - dz);
    if (norm > 1.0) {
        norm = 1.0;
    }
    if (g_analog_curve) {
        norm = norm * (1.0 + norm) * 0.5;
    }
    scaled = (int)(norm * 4096.0 + 0.5);
    ax = (abs(raw_x) < axial_dz) ? 0 : raw_x;
    ay = (abs(raw_y) < axial_dz) ? 0 : raw_y;
    if (ax == 0 && ay == 0) {
        ax = raw_x;
        ay = raw_y;
    }
    ar = sqrt((double)ax * (double)ax + (double)ay * (double)ay);
    if (ar <= 0.0) {
        *out_x = 0;
        *out_y = 0;
        return;
    }
    sx = (int)lround(((double)ax / ar) * (double)scaled);
    sy = (int)lround(((double)ay / ar) * (double)scaled);
    if (sx > 4096) sx = 4096;
    if (sx < -4096) sx = -4096;
    if (sy > 4096) sy = 4096;
    if (sy < -4096) sy = -4096;
    *out_x = sx;
    *out_y = sy;
}

static unsigned int stick_bind_from_raw(int raw_x, int raw_y, int stick) {
    unsigned int m = 0;
    if (stick == 0) {
        if (raw_y < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_UP;
        if (raw_y >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_DOWN;
        if (raw_x < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_LEFT;
        if (raw_x >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_LS_RIGHT;
    } else {
        if (raw_y < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_UP;
        if (raw_y >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_DOWN;
        if (raw_x < -AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_LEFT;
        if (raw_x >  AC_MENU_STICK_DEADZONE) m |= AC_KEY_RS_RIGHT;
    }
    return m;
}

static unsigned int stick_mask_from_axes(int sx, int sy, int stick) {
    unsigned int m = 0;
    if (stick == 0) {
        if (sy < 0) m |= AC_KEY_LS_UP;
        if (sy > 0) m |= AC_KEY_LS_DOWN;
        if (sx < 0) m |= AC_KEY_LS_LEFT;
        if (sx > 0) m |= AC_KEY_LS_RIGHT;
    } else {
        if (sy < 0) m |= AC_KEY_RS_UP;
        if (sy > 0) m |= AC_KEY_RS_DOWN;
        if (sx < 0) m |= AC_KEY_RS_LEFT;
        if (sx > 0) m |= AC_KEY_RS_RIGHT;
    }
    return m;
}

static void merge_stick_sample(int *best_x, int *best_y, unsigned int *bind_mask,
                               int raw_x, int raw_y, int stick) {
    int sx, sy;
    long long cur_mag, new_mag;

    *bind_mask |= stick_bind_from_raw(raw_x, raw_y, stick);
    rescale_stick_2d(raw_x, raw_y, &sx, &sy);
    cur_mag = (long long)(*best_x) * (long long)(*best_x) + (long long)(*best_y) * (long long)(*best_y);
    new_mag = (long long)sx * (long long)sx + (long long)sy * (long long)sy;
    if (new_mag > cur_mag) {
        *best_x = sx;
        *best_y = sy;
    }
}

static void poll_scripted_stick(unsigned long long vb, int stick,
                                int *out_x, int *out_y, unsigned int *out_bind) {
    int raw_x = 0, raw_y = 0;
    unsigned int bind = 0;
    int i;

    for (i = 0; i < g_press_count; i++) {
        unsigned int m = g_presses[i].mask;
        int pct, raw_mag;
        if (g_presses[i].theatre != Theatre_Active() || vb < g_presses[i].start_vb || vb >= g_presses[i].end_vb) {
            continue;
        }
        pct = g_presses[i].pct;
        {
            int dz = current_deadzone();
            raw_mag = dz + ((AC_ANALOG_OUTER - dz) * pct) / 100;
        }
        if (stick == 0 && (m & AC_KEY_LS_MASK)) {
            if (m & AC_KEY_LS_UP)    raw_y -= raw_mag;
            if (m & AC_KEY_LS_DOWN)  raw_y += raw_mag;
            if (m & AC_KEY_LS_LEFT)  raw_x -= raw_mag;
            if (m & AC_KEY_LS_RIGHT) raw_x += raw_mag;
            if (pct >= 50) bind |= (m & AC_KEY_LS_MASK);
        } else if (stick == 1 && (m & AC_KEY_RS_MASK)) {
            if (m & AC_KEY_RS_UP)    raw_y -= raw_mag;
            if (m & AC_KEY_RS_DOWN)  raw_y += raw_mag;
            if (m & AC_KEY_RS_LEFT)  raw_x -= raw_mag;
            if (m & AC_KEY_RS_RIGHT) raw_x += raw_mag;
            if (pct >= 50) bind |= (m & AC_KEY_RS_MASK);
        }
    }
    if (raw_x > 32767) raw_x = 32767;
    if (raw_x < -32767) raw_x = -32767;
    if (raw_y > 32767) raw_y = 32767;
    if (raw_y < -32767) raw_y = -32767;
    rescale_stick_2d(raw_x, raw_y, out_x, out_y);
    *out_bind = bind | stick_bind_from_raw(raw_x, raw_y, stick);
}

static int find_gamepad_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_gamepad_count; i++) {
        if (g_gamepads[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int find_joystick_index(SDL_JoystickID id) {
    int i;
    for (i = 0; i < g_joystick_count; i++) {
        if (g_joysticks[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void close_joystick_at(int idx, int log_removal) {
    SDL_JoystickID id = g_joysticks[idx].id;
    int i;
    if (g_joysticks[idx].joy) {
        SDL_CloseJoystick(g_joysticks[idx].joy);
    }
    for (i = idx; i + 1 < g_joystick_count; i++) {
        g_joysticks[i] = g_joysticks[i + 1];
    }
    g_joystick_count--;
    if (log_removal) {
        Host_Log("[input] joystick removed (id=%u, remaining=%d)\n", (unsigned)id, g_joystick_count);
    }
}

static void close_gamepad_at(int idx, int log_removal) {
    SDL_JoystickID id = g_gamepads[idx].id;
    int i;
    if (g_gamepads[idx].pad) {
        SDL_CloseGamepad(g_gamepads[idx].pad);
    }
    for (i = idx; i + 1 < g_gamepad_count; i++) {
        g_gamepads[i] = g_gamepads[i + 1];
    }
    g_gamepad_count--;
    if (log_removal) {
        Host_Log("[input] gamepad removed (id=%u, remaining=%d)\n", (unsigned)id, g_gamepad_count);
    }
}

static void close_joystick_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_joystick_index(id);
    if (idx >= 0) {
        close_joystick_at(idx, log_removal);
    }
}

static void close_gamepad_by_id(SDL_JoystickID id, int log_removal) {
    int idx = find_gamepad_index(id);
    if (idx >= 0) {
        close_gamepad_at(idx, log_removal);
    }
}

static void open_device_by_id(SDL_JoystickID id) {
    char guid_str[40];
    SDL_GUID guid;

    if (id == 0) {
        return;
    }
    guid = SDL_GetJoystickGUIDForID(id);
    SDL_GUIDToString(guid, guid_str, sizeof(guid_str));
    if (SDL_IsGamepad(id)) {
        SDL_Gamepad *pad;
        SDL_Joystick *joy;
        char *mapping;
        if (find_gamepad_index(id) >= 0) {
            return;
        }
        if (g_gamepad_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        pad = SDL_OpenGamepad(id);
        if (!pad) {
            Host_Log("[input] gamepad open failed (id=%u, guid=%s): %s\n",
                     (unsigned)id, guid_str, SDL_GetError());
            return;
        }
        /* Upgrade/deduplicate if this device was previously opened as a raw joystick. */
        close_joystick_by_id(id, 0);
        g_gamepads[g_gamepad_count].pad = pad;
        g_gamepads[g_gamepad_count].id = id;
        g_gamepad_count++;
        joy = SDL_GetGamepadJoystick(pad);
        if (Host_DiagInput()) {
            mapping = SDL_GetGamepadMapping(pad);
            Host_Log("[input] gamepad added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s type=%d steam=0x%llX axes=%d btns=%d hats=%d mapping=\"%s\"\n",
                     (unsigned)id, g_gamepad_count,
                     SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "Unknown",
                     (unsigned)SDL_GetGamepadVendor(pad),
                     (unsigned)SDL_GetGamepadProduct(pad),
                     guid_str,
                     (int)SDL_GetGamepadType(pad),
                     (unsigned long long)SDL_GetGamepadSteamHandle(pad),
                     joy ? SDL_GetNumJoystickAxes(joy) : -1,
                     joy ? SDL_GetNumJoystickButtons(joy) : -1,
                     joy ? SDL_GetNumJoystickHats(joy) : -1,
                     mapping ? mapping : "");
            if (mapping) {
                SDL_free(mapping);
            }
        } else {
            Host_Log("[input] gamepad added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s type=%d steam=0x%llX axes=%d btns=%d hats=%d\n",
                     (unsigned)id, g_gamepad_count,
                     SDL_GetGamepadName(pad) ? SDL_GetGamepadName(pad) : "Unknown",
                     (unsigned)SDL_GetGamepadVendor(pad),
                     (unsigned)SDL_GetGamepadProduct(pad),
                     guid_str,
                     (int)SDL_GetGamepadType(pad),
                     (unsigned long long)SDL_GetGamepadSteamHandle(pad),
                     joy ? SDL_GetNumJoystickAxes(joy) : -1,
                     joy ? SDL_GetNumJoystickButtons(joy) : -1,
                     joy ? SDL_GetNumJoystickHats(joy) : -1);
        }
    } else {
        SDL_Joystick *joy;
        if (find_gamepad_index(id) >= 0 || find_joystick_index(id) >= 0) {
            return;
        }
        if (g_joystick_count >= AC_MAX_CONTROLLERS) {
            return;
        }
        joy = SDL_OpenJoystick(id);
        if (!joy) {
            Host_Log("[input] joystick open failed (id=%u, guid=%s): %s\n",
                     (unsigned)id, guid_str, SDL_GetError());
            return;
        }
        g_joysticks[g_joystick_count].joy = joy;
        g_joysticks[g_joystick_count].id = id;
        g_joystick_count++;
        Host_Log("[input] joystick added (id=%u, total=%d): name=\"%s\" vid=0x%04X pid=0x%04X guid=%s is_gamepad=0 axes=%d btns=%d hats=%d\n",
                 (unsigned)id, g_joystick_count,
                 SDL_GetJoystickName(joy) ? SDL_GetJoystickName(joy) : "Unknown",
                 (unsigned)SDL_GetJoystickVendor(joy),
                 (unsigned)SDL_GetJoystickProduct(joy),
                 guid_str,
                 SDL_GetNumJoystickAxes(joy),
                 SDL_GetNumJoystickButtons(joy),
                 SDL_GetNumJoystickHats(joy));
    }
}

void Host_InputInit(int split_pads) {
    int count = 0;
    int i;
    SDL_JoystickID *ids;

    g_split_pads = split_pads ? 1 : 0;
    Host_InputResetLogBudget();
    g_pad_raw_buttons[0] = 0;
    g_pad_raw_buttons[1] = 0;
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    memset(g_pad_stick_x, 0, sizeof(g_pad_stick_x));
    memset(g_pad_stick_y, 0, sizeof(g_pad_stick_y));
    memset(g_pad_stick_bind, 0, sizeof(g_pad_stick_bind));
    g_pad_lstick[0] = 0;
    g_pad_lstick[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;

    ids = SDL_GetJoysticks(&count);
    Host_Log("[input] init: split_pads=%d initial_joysticks=%d\n", g_split_pads, count);
    if (ids) {
        for (i = 0; i < count; i++) {
            open_device_by_id(ids[i]);
        }
        SDL_free(ids);
    }
}

void Host_InputShutdown(void) {
    while (g_gamepad_count > 0) {
        close_gamepad_at(g_gamepad_count - 1, 0);
    }
    while (g_joystick_count > 0) {
        close_joystick_at(g_joystick_count - 1, 0);
    }
    g_pad_raw_buttons[0] = 0;
    g_pad_raw_buttons[1] = 0;
    g_pad_buttons[0] = 0;
    g_pad_buttons[1] = 0;
    memset(g_pad_stick_x, 0, sizeof(g_pad_stick_x));
    memset(g_pad_stick_y, 0, sizeof(g_pad_stick_y));
    memset(g_pad_stick_bind, 0, sizeof(g_pad_stick_bind));
    g_pad_lstick[0] = 0;
    g_pad_lstick[1] = 0;
    g_pad_rstick[0] = 0;
    g_pad_rstick[1] = 0;
}

void Host_InputHandleEvent(const SDL_Event *ev) {
    if (!ev) {
        return;
    }
    switch (ev->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        open_device_by_id(ev->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        close_gamepad_by_id(ev->gdevice.which, 1);
        break;
    case SDL_EVENT_GAMEPAD_REMAPPED:
    case SDL_EVENT_GAMEPAD_STEAM_HANDLE_UPDATED: {
        SDL_JoystickID id = ev->gdevice.which;
        int gp_idx = find_gamepad_index(id);
        int is_gp = SDL_IsGamepad(id) ? 1 : 0;
        const char *name = "Unknown";
        unsigned long long steam_h = 0;
        if (gp_idx >= 0) {
            SDL_Gamepad *pad = g_gamepads[gp_idx].pad;
            if (SDL_GetGamepadName(pad)) {
                name = SDL_GetGamepadName(pad);
            }
            steam_h = (unsigned long long)SDL_GetGamepadSteamHandle(pad);
        }
        Host_Log("[input] gamepad %s (id=%u, is_gamepad=%d, steam=0x%llX): \"%s\"\n",
                 ev->type == SDL_EVENT_GAMEPAD_REMAPPED ? "remapped" : "steam_handle_updated",
                 (unsigned)id, is_gp, steam_h, name);
        if (gp_idx < 0 && is_gp) {
            open_device_by_id(id);
        }
        break;
    }
    case SDL_EVENT_JOYSTICK_ADDED:
        open_device_by_id(ev->jdevice.which);
        break;
    case SDL_EVENT_JOYSTICK_REMOVED:
        close_joystick_by_id(ev->jdevice.which, 1);
        break;
    default:
        break;
    }
}

static unsigned short poll_keyboard(void) {
    unsigned short btns = 0;
    const bool *keys = SDL_GetKeyboardState(NULL);
    if (!keys) {
        return 0;
    }
    if (keys[SDL_SCANCODE_RETURN])    btns |= PS1_BTN_START;
    if (keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_BACKSPACE]) btns |= PS1_BTN_SELECT;
    if (keys[SDL_SCANCODE_UP])        btns |= PS1_BTN_UP;
    if (keys[SDL_SCANCODE_RIGHT])     btns |= PS1_BTN_RIGHT;
    if (keys[SDL_SCANCODE_DOWN])      btns |= PS1_BTN_DOWN;
    if (keys[SDL_SCANCODE_LEFT])      btns |= PS1_BTN_LEFT;
    if (keys[SDL_SCANCODE_Z])         btns |= PS1_BTN_CROSS;
    if (keys[SDL_SCANCODE_X])         btns |= PS1_BTN_CIRCLE;
    if (keys[SDL_SCANCODE_A])         btns |= PS1_BTN_SQUARE;
    if (keys[SDL_SCANCODE_S])         btns |= PS1_BTN_TRIANGLE;
    if (keys[SDL_SCANCODE_Q])         btns |= PS1_BTN_L1;
    if (keys[SDL_SCANCODE_E])         btns |= PS1_BTN_R1;
    if (keys[SDL_SCANCODE_1] || keys[SDL_SCANCODE_TAB])    btns |= PS1_BTN_L2;
    if (keys[SDL_SCANCODE_3] || keys[SDL_SCANCODE_LSHIFT]) btns |= PS1_BTN_R2;
    return btns;
}

static void poll_keyboard_rstick(int *out_x, int *out_y, unsigned int *out_bind) {
    const bool *keys = SDL_GetKeyboardState(NULL);
    int kx = 0, ky = 0;
    unsigned int bind = 0;

    if (!keys) {
        return;
    }
    if (keys[SDL_SCANCODE_I]) { ky = -4096; bind |= AC_KEY_RS_UP; }
    if (keys[SDL_SCANCODE_K]) { ky =  4096; bind |= AC_KEY_RS_DOWN; }
    if (keys[SDL_SCANCODE_J]) { kx = -4096; bind |= AC_KEY_RS_LEFT; }
    if (keys[SDL_SCANCODE_L]) { kx =  4096; bind |= AC_KEY_RS_RIGHT; }
    if (kx != 0) *out_x = kx;
    if (ky != 0) *out_y = ky;
    *out_bind |= bind;
}

/* A replay's cameras fly and zoom with the left stick, which the game's keyboard controls have no keys for. */
static unsigned short poll_keyboard_theatre(int *out_x, int *out_y) {
    const bool *keys = SDL_GetKeyboardState(NULL);

    if (!keys || !Theatre_Active()) {
        return 0;
    }
    if (keys[SDL_SCANCODE_T]) *out_y = -4096;
    if (keys[SDL_SCANCODE_G]) *out_y = 4096;
    if (keys[SDL_SCANCODE_F]) *out_x = -4096;
    if (keys[SDL_SCANCODE_H]) *out_x = 4096;
    return keys[SDL_SCANCODE_C] ? PS1_BTN_L3 : 0;
}

static unsigned short poll_gamepad(SDL_Gamepad *pad) {
    unsigned short btns = 0;
    Sint16 lt, rt;

    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH))          btns |= PS1_BTN_CROSS;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))           btns |= PS1_BTN_CIRCLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST))           btns |= PS1_BTN_SQUARE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH))          btns |= PS1_BTN_TRIANGLE;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER))  btns |= PS1_BTN_L1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) btns |= PS1_BTN_R1;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START))          btns |= PS1_BTN_START;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK))           btns |= PS1_BTN_SELECT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_STICK))     btns |= PS1_BTN_L3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))    btns |= PS1_BTN_R3;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP))        btns |= PS1_BTN_UP;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT))     btns |= PS1_BTN_RIGHT;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN))      btns |= PS1_BTN_DOWN;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT))      btns |= PS1_BTN_LEFT;

    lt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    rt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    if (lt > AC_TRIGGER_ON) btns |= PS1_BTN_L2;
    if (rt > AC_TRIGGER_ON) btns |= PS1_BTN_R2;

    return btns;
}

static unsigned short poll_joystick(SDL_Joystick *joy) {
    static const unsigned short btn_map[12] = {
        PS1_BTN_CROSS, PS1_BTN_CIRCLE, PS1_BTN_SQUARE, PS1_BTN_TRIANGLE,
        PS1_BTN_L1, PS1_BTN_R1, PS1_BTN_L2, PS1_BTN_R2,
        PS1_BTN_SELECT, PS1_BTN_START, PS1_BTN_L3, PS1_BTN_R3,
    };
    unsigned short btns = 0;
    int nbtns, i;

    if (SDL_GetNumJoystickHats(joy) > 0) {
        Uint8 hat = SDL_GetJoystickHat(joy, 0);
        if (hat & SDL_HAT_UP)    btns |= PS1_BTN_UP;
        if (hat & SDL_HAT_RIGHT) btns |= PS1_BTN_RIGHT;
        if (hat & SDL_HAT_DOWN)  btns |= PS1_BTN_DOWN;
        if (hat & SDL_HAT_LEFT)  btns |= PS1_BTN_LEFT;
    }
    nbtns = SDL_GetNumJoystickButtons(joy);
    if (nbtns > 12) {
        nbtns = 12;
    }
    for (i = 0; i < nbtns; i++) {
        if (SDL_GetJoystickButton(joy, i)) {
            btns |= btn_map[i];
        }
    }
    if (SDL_GetNumJoystickAxes(joy) >= 6) {
        if (SDL_GetJoystickAxis(joy, 4) > AC_TRIGGER_ON) btns |= PS1_BTN_L2;
        if (SDL_GetJoystickAxis(joy, 5) > AC_TRIGGER_ON) btns |= PS1_BTN_R2;
    }
    return btns;
}

static unsigned short menu_dpad_from_lstick(unsigned int ls_bind) {
    unsigned short btns = 0;
    if (ls_bind & AC_KEY_LS_UP)    btns |= PS1_BTN_UP;
    if (ls_bind & AC_KEY_LS_DOWN)  btns |= PS1_BTN_DOWN;
    if (ls_bind & AC_KEY_LS_LEFT)  btns |= PS1_BTN_LEFT;
    if (ls_bind & AC_KEY_LS_RIGHT) btns |= PS1_BTN_RIGHT;
    return btns;
}

void Host_InputPoll(int no_window) {
    unsigned short raw[2] = { 0, 0 };
    unsigned short kb_btns = 0;
    unsigned short pad_btns = 0;
    int raw_axes[6] = { 0, 0, 0, 0, 0, 0 };
    unsigned int trig_bits = 0;
    int sx[2][2] = { { 0, 0 }, { 0, 0 } };
    int sy[2][2] = { { 0, 0 }, { 0, 0 } };
    unsigned int bind[2][2] = { { 0, 0 }, { 0, 0 } };
    unsigned long long vb = Theatre_Active() ? Theatre_Picture() : Host_VBlankCount();
    int slot_idx = 0;
    int i, p, s;

    if (no_window) {
        raw[0] = poll_scripted(vb);
        poll_scripted_stick(vb, 0, &sx[0][0], &sy[0][0], &bind[0][0]);
        poll_scripted_stick(vb, 1, &sx[0][1], &sy[0][1], &bind[0][1]);
    } else {
        /* Prune any detached controllers defensively in addition to hotplug events. */
        for (i = g_gamepad_count - 1; i >= 0; i--) {
            if (!SDL_GamepadConnected(g_gamepads[i].pad)) {
                close_gamepad_at(i, 1);
            }
        }
        for (i = g_joystick_count - 1; i >= 0; i--) {
            if (!SDL_JoystickConnected(g_joysticks[i].joy)) {
                close_joystick_at(i, 1);
            }
        }

        kb_btns = poll_keyboard();
        raw[0] |= kb_btns;
        raw[0] |= poll_scripted(vb);
        poll_scripted_stick(vb, 0, &sx[0][0], &sy[0][0], &bind[0][0]);
        poll_scripted_stick(vb, 1, &sx[0][1], &sy[0][1], &bind[0][1]);

        for (i = 0; i < g_gamepad_count; i++) {
            SDL_Gamepad *pad = g_gamepads[i].pad;
            int lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
            int ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
            int rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
            int ry = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY);
            int lt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
            int rt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
            int target = (!g_split_pads || slot_idx == 0) ? 0 : ((slot_idx == 1) ? 1 : -1);
            if (i == 0) {
                raw_axes[0] = lx;
                raw_axes[1] = ly;
                raw_axes[2] = rx;
                raw_axes[3] = ry;
                raw_axes[4] = lt;
                raw_axes[5] = rt;
                if (lt > AC_TRIGGER_ON) trig_bits |= 1u;
                if (rt > AC_TRIGGER_ON) trig_bits |= 2u;
            }
            if (target >= 0) {
                unsigned short gp_btns = poll_gamepad(pad);
                if (target == 0) {
                    pad_btns |= gp_btns;
                }
                raw[target] |= gp_btns;
                merge_stick_sample(&sx[target][0], &sy[target][0], &bind[target][0], lx, ly, 0);
                merge_stick_sample(&sx[target][1], &sy[target][1], &bind[target][1], rx, ry, 1);
            }
            slot_idx++;
        }
        for (i = 0; i < g_joystick_count; i++) {
            SDL_Joystick *joy = g_joysticks[i].joy;
            int target = (!g_split_pads || slot_idx == 0) ? 0 : ((slot_idx == 1) ? 1 : -1);
            if (target >= 0) {
                unsigned short joy_btns = poll_joystick(joy);
                if (target == 0) {
                    pad_btns |= joy_btns;
                }
                raw[target] |= joy_btns;
                if (SDL_GetNumJoystickAxes(joy) >= 2) {
                    merge_stick_sample(&sx[target][0], &sy[target][0], &bind[target][0],
                                       SDL_GetJoystickAxis(joy, 0),
                                       SDL_GetJoystickAxis(joy, 1), 0);
                }
                if (SDL_GetNumJoystickAxes(joy) >= 4) {
                    merge_stick_sample(&sx[target][1], &sy[target][1], &bind[target][1],
                                       SDL_GetJoystickAxis(joy, 2),
                                       SDL_GetJoystickAxis(joy, 3), 1);
                }
            }
            slot_idx++;
        }

        poll_keyboard_rstick(&sx[0][1], &sy[0][1], &bind[0][1]);
        raw[0] |= poll_keyboard_theatre(&sx[0][0], &sy[0][0]);
    }

    for (p = 0; p < 2; p++) {
        g_pad_raw_buttons[p] = raw[p];
        g_pad_buttons[p] = (unsigned short)(raw[p] | menu_dpad_from_lstick(bind[p][0]));
        for (s = 0; s < 2; s++) {
            g_pad_stick_x[p][s] = sx[p][s];
            g_pad_stick_y[p][s] = sy[p][s];
            g_pad_stick_bind[p][s] = bind[p][s];
        }
        g_pad_lstick[p] = stick_mask_from_axes(sx[p][0], sy[p][0], 0);
        g_pad_rstick[p] = stick_mask_from_axes(sx[p][1], sy[p][1], 1);
    }
    if (!no_window && Host_DiagInput() && g_log_state_changes < 120 &&
        (raw[0] != g_prev_log_raw ||
         g_pad_lstick[0] != g_prev_log_ls_mask ||
         g_pad_rstick[0] != g_prev_log_rs_mask ||
         trig_bits != g_prev_log_trig_bits)) {
        g_prev_log_raw = raw[0];
        g_prev_log_ls_mask = g_pad_lstick[0];
        g_prev_log_rs_mask = g_pad_rstick[0];
        g_prev_log_trig_bits = trig_bits;
        g_log_state_changes++;
        Host_Log("[input] state vb=%llu kb=0x%04X pad=0x%04X raw=0x%04X btns=0x%04X ls=(%d,%d) rs=(%d,%d) raw_axes=(%d,%d,%d,%d,%d,%d) pads=%d joys=%d\n",
                 (unsigned long long)vb, kb_btns, pad_btns, raw[0], g_pad_buttons[0],
                 sx[0][0], sy[0][0], sx[0][1], sy[0][1],
                 raw_axes[0], raw_axes[1], raw_axes[2], raw_axes[3], raw_axes[4], raw_axes[5],
                 g_gamepad_count, g_joystick_count);
    }
}

int Host_PadConnected(int port) {
    if (port == 0) {
        return 1;
    }
    if (port == 1 && g_split_pads && (g_gamepad_count + g_joystick_count) >= 2) {
        return 1;
    }
    return 0;
}

unsigned short Host_PadButtons(int port) {
    if (port == 0 || port == 1) {
        return g_pad_buttons[port];
    }
    return 0;
}

unsigned short Host_PadRawButtons(int port) {
    if (port == 0 || port == 1) {
        return g_pad_raw_buttons[port];
    }
    return 0;
}

unsigned int Host_PadLeftStick(int port) {
    if (port == 0 || port == 1) {
        return g_pad_lstick[port];
    }
    return 0;
}

unsigned int Host_PadRightStick(int port) {
    if (port == 0 || port == 1) {
        return g_pad_rstick[port];
    }
    return 0;
}

unsigned int Host_PadStickBindMask(int port, int stick) {
    if ((port == 0 || port == 1) && (stick == 0 || stick == 1)) {
        return g_pad_stick_bind[port][stick];
    }
    return 0;
}

void Host_PadStickAxes(int port, int stick, int *out_x, int *out_y) {
    if (!out_x || !out_y) {
        return;
    }
    if ((port == 0 || port == 1) && (stick == 0 || stick == 1)) {
        *out_x = g_pad_stick_x[port][stick];
        *out_y = g_pad_stick_y[port][stick];
    } else {
        *out_x = 0;
        *out_y = 0;
    }
}
