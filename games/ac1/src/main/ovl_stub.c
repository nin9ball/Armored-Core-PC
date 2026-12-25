#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "host/achievements.h"
#include "host/card.h"
#include "host/host.h"
#include "host/sio_lan.h"
#include "main.h"
#include "render.h"
#include "ac1_pgxp_vtx.h"
#include "psyq/libapi.h"
#include "psyq/ps1mem.h"

/* 1 KB PS1 Scratchpad RAM (0x1F800000..0x1F8003FF) backed by low BSS. */
u8 Ac1_Scratchpad[0x400] __attribute__((aligned(16)));
Ac1PgxpVtx g_ac1_vtx_pgxp[AC1_PGXP_VTX_MAX];
Ac1PgxpVtx g_ac1_div_pgxp[AC1_PGXP_DIV_MAX];
s8 g_ac1_div_zbias;

_Static_assert(sizeof(Elem80015D80) == 12, "Elem80015D80 must match PS1 size (12)");
_Static_assert(sizeof(Elem80015D80) == sizeof(Elem80015D80b), "Elem80015D80 layout mismatch");
_Static_assert(sizeof(Elem8004C840) == 8, "Elem8004C840 must match PS1 size (8)");
_Static_assert(sizeof(Elem80015580) == 0x28, "Elem80015580 must match PS1 size (0x28)");
_Static_assert(sizeof(CdQueue) == 8, "CdQueue must match PS1 size (8)");

/* PsyQ libc wrappers called by AC1 main and overlays. */
void *func_8002A480(void *dst, const void *src, unsigned int n) {
    return memcpy(dst, src, n);
}

void *func_8002A490(void *dst, int val, unsigned int n) {
    return memset(dst, val, n);
}

char *func_8002A470(char *dst, char *src) {
    return strcpy(dst, src);
}

/* Virtual memory-card / SIO open(): sio: goes to host/sio_lan.c, bu00:/bu10: go to host/card.c. */
int psyq_open(const char *path, int flags) {
    if (path && strncmp(path, "sio:", 4) == 0) {
        return Host_SioOpen(path, flags);
    }
    return Host_CardOpen(path, flags);
}

/* PS1 BIOS A0:2F rand() / A0:30 srand() (15-bit LCG, range 0..0x7FFF). */
static u32 g_psx_rand_seed = 1u;

void psyq_srand(unsigned int seed) {
    g_psx_rand_seed = (u32)seed;
}

unsigned int psyq_rand_get_seed(void) {
    return g_psx_rand_seed;
}

void psyq_rand_set_seed(unsigned int seed) {
    g_psx_rand_seed = (u32)seed;
}

int psyq_rand(void) {
    g_psx_rand_seed = g_psx_rand_seed * 1103515245u + 12345u;
    return (int)((g_psx_rand_seed >> 16) & 0x7FFFu);
}

/* BIOS A0:30 srand(). */
void func_8002A4B0(u32 seed) {
    psyq_srand(seed);
}

/* BIOS B0:09 CloseEvent() — calling TestEvent here leaked all event slots and froze the Save/Load menu. */
s32 func_80029AD0(s32 ev) {
    return CloseEvent(ev);
}

s32 func_80029B70(s32 fd, u8 *buf, s32 len) {
    if (Host_SioIsFd(fd)) {
        return Host_SioRead(fd, buf, len);
    }
    return Host_CardRead(fd, buf, len);
}

s32 func_80029B80(s32 fd, const u8 *buf, s32 len) {
    if (Host_SioIsFd(fd)) {
        return Host_SioWrite(fd, buf, len);
    }
    return Host_CardWrite(fd, buf, len);
}

void func_80029B90(s32 fd) {
    if (Host_SioIsFd(fd)) {
        Host_SioClose(fd);
        return;
    }
    Host_CardClose(fd);
}

s32 func_80029BA0(char *dev) {
    return Host_CardFormat(dev);
}

void *func_80029BB0(char *name, void *dir) {
    return Host_CardFirstFile(name, dir);
}

void *func_80029BC0(void *dir) {
    return Host_CardNextFile(dir);
}

/* _card_info: report card present & ready (event spec 4 -> func_80068828 returns 0). */
void func_80016EE8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 4);
}

/* _card_load: report card present & ready (event spec 4 -> func_80068828 returns 0). */
void func_80016EF8(s32 chan) {
    (void)chan;
    DeliverEvent(0xF4000001ul, 4);
}

/* Forward declarations for compiled mission overlays (fdat000 and fdat140 are in main.h). */
void Ac1_RelocateFdat002(void);
void Ac1_RelocateFdat004(void);
void Ac1_RelocateFdat006(void);
void Ac1_RelocateFdat008(void);
void Ac1_RelocateFdat010(void);
void Ac1_RelocateFdat012(void);
void Ac1_RelocateFdat014(void);
void Ac1_RelocateFdat016(void);
void Ac1_RelocateFdat018(void);
void Ac1_RelocateFdat020(void);
void Ac1_RelocateFdat022(void);
void Ac1_RelocateFdat024(void);
void Ac1_RelocateFdat026(void);
void Ac1_RelocateFdat028(void);
void Ac1_RelocateFdat030(void);
void Ac1_RelocateFdat034(void);
void Ac1_RelocateFdat036(void);
void Ac1_RelocateFdat038(void);
void Ac1_RelocateFdat040(void);
void Ac1_RelocateFdat042(void);
void Ac1_RelocateFdat044(void);
void Ac1_RelocateFdat046(void);
void Ac1_RelocateFdat048(void);
void Ac1_RelocateFdat050(void);
void Ac1_RelocateFdat052(void);
void Ac1_RelocateFdat054(void);
void Ac1_RelocateFdat056(void);
void Ac1_RelocateFdat060(void);
void Ac1_RelocateFdat062(void);
void Ac1_RelocateFdat064(void);
void Ac1_RelocateFdat066(void);
void Ac1_RelocateFdat068(void);
void Ac1_RelocateFdat070(void);
void Ac1_RelocateFdat072(void);
void Ac1_RelocateFdat074(void);
void Ac1_RelocateFdat076(void);
void Ac1_RelocateFdat080(void);
void Ac1_RelocateFdat082(void);
void Ac1_RelocateFdat084(void);
void Ac1_RelocateFdat086(void);
void Ac1_RelocateFdat088(void);
void Ac1_RelocateFdat090(void);
void Ac1_RelocateFdat092(void);
void Ac1_RelocateFdat094(void);
void Ac1_RelocateFdat096(void);
void Ac1_RelocateFdat098(void);
void Ac1_RelocateFdat120(void);

/* Forward declarations for compiled Link VS (LAN) overlays. */
void Ac1_RelocateFdat203(void);
void Ac1_RelocateFdat180(void);
void Ac1_RelocateFdat182(void);
void Ac1_RelocateFdat184(void);
void Ac1_RelocateFdat186(void);
void Ac1_RelocateFdat188(void);
s32 f203_func_8004BF94(void);

/* Forward declarations for compiled VS overlays. */
void Ac1_RelocateFdat204(void);
void Ac1_RelocateFdat160(void);
void Ac1_RelocateFdat162(void);
void Ac1_RelocateFdat164(void);
void Ac1_RelocateFdat166(void);
s32 func_8004BF3C(void);

typedef struct {
    u8 mission_id;
    void (*relocate)(void);
} Ac1MissionEntry;

static const Ac1MissionEntry k_mission_overlays[] = {
    { 0x00, Ac1_RelocateFdat000 },
    { 0x01, Ac1_RelocateFdat002 },
    { 0x02, Ac1_RelocateFdat004 },
    { 0x03, Ac1_RelocateFdat006 },
    { 0x04, Ac1_RelocateFdat008 },
    { 0x05, Ac1_RelocateFdat010 },
    { 0x06, Ac1_RelocateFdat012 },
    { 0x07, Ac1_RelocateFdat014 },
    { 0x08, Ac1_RelocateFdat016 },
    { 0x09, Ac1_RelocateFdat018 },
    { 0x0A, Ac1_RelocateFdat020 },
    { 0x0B, Ac1_RelocateFdat022 },
    { 0x0C, Ac1_RelocateFdat024 },
    { 0x0D, Ac1_RelocateFdat026 },
    { 0x0E, Ac1_RelocateFdat028 },
    { 0x0F, Ac1_RelocateFdat030 },
    { 0x11, Ac1_RelocateFdat034 },
    { 0x12, Ac1_RelocateFdat036 },
    { 0x13, Ac1_RelocateFdat038 },
    { 0x14, Ac1_RelocateFdat040 },
    { 0x15, Ac1_RelocateFdat042 },
    { 0x16, Ac1_RelocateFdat044 },
    { 0x17, Ac1_RelocateFdat046 },
    { 0x18, Ac1_RelocateFdat048 },
    { 0x19, Ac1_RelocateFdat050 },
    { 0x1A, Ac1_RelocateFdat052 },
    { 0x1B, Ac1_RelocateFdat054 },
    { 0x1C, Ac1_RelocateFdat056 },
    { 0x1E, Ac1_RelocateFdat060 },
    { 0x1F, Ac1_RelocateFdat062 },
    { 0x20, Ac1_RelocateFdat064 },
    { 0x21, Ac1_RelocateFdat066 },
    { 0x22, Ac1_RelocateFdat068 },
    { 0x23, Ac1_RelocateFdat070 },
    { 0x24, Ac1_RelocateFdat072 },
    { 0x25, Ac1_RelocateFdat074 },
    { 0x26, Ac1_RelocateFdat076 },
    { 0x28, Ac1_RelocateFdat080 },
    { 0x29, Ac1_RelocateFdat082 },
    { 0x2A, Ac1_RelocateFdat084 },
    { 0x2B, Ac1_RelocateFdat086 },
    { 0x2C, Ac1_RelocateFdat088 },
    { 0x2D, Ac1_RelocateFdat090 },
    { 0x2E, Ac1_RelocateFdat092 },
    { 0x2F, Ac1_RelocateFdat094 },
    { 0x30, Ac1_RelocateFdat096 },
    { 0x31, Ac1_RelocateFdat098 },
    { 0x3C, Ac1_RelocateFdat120 },
    { 0x46, Ac1_RelocateFdat140 },
};

static const Ac1MissionEntry *ac1_find_mission_overlay(u8 mission_id) {
    size_t i;
    for (i = 0; i < sizeof(k_mission_overlays) / sizeof(k_mission_overlays[0]); i++) {
        if (k_mission_overlays[i].mission_id == mission_id) {
            return &k_mission_overlays[i];
        }
    }
    return NULL;
}

/* Mission overlay relocations for all 49 compiled mission scripts. */
void Ac1_RelocateMission(u8 mission_id) {
    const Ac1MissionEntry *entry = ac1_find_mission_overlay(mission_id);
    if (entry != NULL) {
        entry->relocate();
    } else {
        Host_Log("[ac1] WARNING: mission overlay 0x%02X not yet compiled\n", (unsigned)mission_id);
    }
}

/* Link VS arena overlay relocations (FDAT_180..FDAT_188). */
void Ac1_RelocateLinkStage(u8 stage_id) {
    switch (stage_id) {
    case 0x5A:
        Ac1_RelocateFdat180();
        break;
    case 0x5B:
        Ac1_RelocateFdat182();
        break;
    case 0x5C:
        Ac1_RelocateFdat184();
        break;
    case 0x5D:
        Ac1_RelocateFdat186();
        break;
    case 0x5E:
        Ac1_RelocateFdat188();
        break;
    default:
        printf("[ac1] WARNING: link VS stage overlay 0x%02X not yet compiled\n", (unsigned)stage_id);
        fflush(stdout);
        break;
    }
}

/* VS arena overlay relocations (FDAT_168 is identical to FDAT_166). */
void Ac1_RelocateVsStage(u8 stage_id) {
    switch (stage_id) {
    case 0x50:
        Ac1_RelocateFdat160();
        break;
    case 0x51:
        Ac1_RelocateFdat162();
        break;
    case 0x52:
        Ac1_RelocateFdat164();
        break;
    case 0x53:
    case 0x54:
        Ac1_RelocateFdat166();
        break;
    default:
        printf("[ac1] WARNING: VS stage overlay 0x%02X not yet compiled\n", (unsigned)stage_id);
        fflush(stdout);
        break;
    }
}

/* Virtual carrier translation so analog stick bindings work without altering retail action bit tests. */
static u32 s_keymap_src[2][12];
static u16 s_keymap_carrier[2][12];
static u16 s_keymap_alt_strafe[2][2];
static u8 s_keymap_has_ls[2];
static u8 s_keymap_has_rs[2];
static u8 s_keymap_init[2];
static u32 s_last_logged_keymap[12];
static u8 s_keymap_logged;

static u16 ac1_alt_code_to_bit(u32 code) {
    static const u16 k_alt_bits[12] = {
        0x1000u, 0x4000u, 0x8000u, 0x2000u,
        0x0004u, 0x0008u, 0x0001u, 0x0002u,
        0x0020u, 0x0040u, 0x0010u, 0x0080u,
    };
    if (code >= 1u && code <= 12u) {
        return k_alt_bits[code - 1u];
    }
    return 0;
}

static u16 ac1_phys_buttons(int player) {
    u16 raw = Host_PadRawButtons(player);
    return (u16)((raw << 8) | (raw >> 8));
}

static s32 ac1_isqrt(u32 n) {
    u32 x = n;
    u32 c = 0;
    u32 d = 1u << 30;

    while (d > x) {
        d >>= 2;
    }
    while (d != 0) {
        if (x >= c + d) {
            x -= c + d;
            c = (c >> 1) + d;
        } else {
            c >>= 1;
        }
        d >>= 2;
    }
    return (s32)c;
}

void Ac1_ApplyKeymap(int player, const u32 src[12], u16 dst[12]) {
    static const u8 k_cfg_for_slot[12] = { 0, 1, 2, 3, 10, 9, 11, 8, 4, 6, 5, 7 };
    static const u16 k_pool[14] = {
        0x0200u, 0x0400u, 0x0001u, 0x0002u, 0x0004u, 0x0008u, 0x0010u,
        0x0020u, 0x0040u, 0x0080u, 0x1000u, 0x2000u, 0x4000u, 0x8000u,
    };
    u16 used = 0;
    u8 has_ls = 0;
    u8 has_rs = 0;
    int i;

    if (player != 0 && player != 1) {
        return;
    }
    for (i = 0; i < 12; i++) {
        u32 pri = src[i] & AC_KEY_PRI_MASK;
        s_keymap_src[player][i] = pri;
        s_keymap_carrier[player][i] = 0;
        if (pri & 0xFFFFu) {
            u16 bit = (u16)(pri & 0xFFFFu);
            s_keymap_carrier[player][i] = bit;
            used |= bit;
        }
    }
    for (i = 0; i < 12; i++) {
        u32 pri = s_keymap_src[player][i];
        if (pri & AC_KEY_ANALOG_MASK) {
            int k;
            if (pri & AC_KEY_LS_MASK) {
                has_ls = 1;
            }
            if (pri & AC_KEY_RS_MASK) {
                has_rs = 1;
            }
            for (k = 0; k < 14; k++) {
                if (!(used & k_pool[k])) {
                    s_keymap_carrier[player][i] = k_pool[k];
                    used |= k_pool[k];
                    break;
                }
            }
        }
    }
    s_keymap_alt_strafe[player][0] = ac1_alt_code_to_bit((src[4] & AC_KEY_ALT_MASK) >> AC_KEY_ALT_SHIFT);
    s_keymap_alt_strafe[player][1] = ac1_alt_code_to_bit((src[5] & AC_KEY_ALT_MASK) >> AC_KEY_ALT_SHIFT);
    for (i = 0; i < 12; i++) {
        dst[i] = s_keymap_carrier[player][k_cfg_for_slot[i]];
    }
    s_keymap_has_ls[player] = has_ls;
    s_keymap_has_rs[player] = has_rs;
    s_keymap_init[player] = 1;
    if (player == 0 && Host_DiagInput() && (!s_keymap_logged || memcmp(s_last_logged_keymap, s_keymap_src[0], sizeof(s_last_logged_keymap)) != 0)) {
        memcpy(s_last_logged_keymap, s_keymap_src[0], sizeof(s_last_logged_keymap));
        s_keymap_logged = 1;
        Host_Log("[ac1] keymap p0 has_ls=%u has_rs=%u src=%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X carrier=%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X,%04X\n",
                 (unsigned)has_ls, (unsigned)has_rs,
                 s_keymap_src[0][0], s_keymap_src[0][1], s_keymap_src[0][2], s_keymap_src[0][3],
                 s_keymap_src[0][4], s_keymap_src[0][5], s_keymap_src[0][6], s_keymap_src[0][7],
                 s_keymap_src[0][8], s_keymap_src[0][9], s_keymap_src[0][10], s_keymap_src[0][11],
                 s_keymap_carrier[0][0], s_keymap_carrier[0][1], s_keymap_carrier[0][2], s_keymap_carrier[0][3],
                 s_keymap_carrier[0][4], s_keymap_carrier[0][5], s_keymap_carrier[0][6], s_keymap_carrier[0][7],
                 s_keymap_carrier[0][8], s_keymap_carrier[0][9], s_keymap_carrier[0][10], s_keymap_carrier[0][11]);
    }
}

u16 Ac1_TranslatePad(int player, u16 raw_btns) {
    u16 raw_phys, phys;
    u32 ls, rs;
    u16 out;
    int i;

    if ((player != 0 && player != 1) || !s_keymap_init[player]) {
        return raw_btns;
    }
    if (raw_btns & 0x0800u) {
        return raw_btns;
    }
    raw_phys = ac1_phys_buttons(player);
    phys = raw_phys;
    ls = Host_PadLeftStick(player);
    rs = Host_PadRightStick(player);
    if (!s_keymap_has_ls[player]) {
        if (ls & AC_KEY_LS_UP)    phys |= 0x1000u;
        if (ls & AC_KEY_LS_RIGHT) phys |= 0x2000u;
        if (ls & AC_KEY_LS_DOWN)  phys |= 0x4000u;
        if (ls & AC_KEY_LS_LEFT)  phys |= 0x8000u;
    }
    out = (u16)(phys & 0x0900u);
    for (i = 0; i < 12; i++) {
        u32 bind = s_keymap_src[player][i];
        if ((bind & 0xFFFFu) && (phys & (u16)bind)) {
            out |= s_keymap_carrier[player][i];
        } else if ((bind & AC_KEY_LS_MASK) && (ls & bind)) {
            out |= s_keymap_carrier[player][i];
        } else if ((bind & AC_KEY_RS_MASK) && (rs & bind)) {
            out |= s_keymap_carrier[player][i];
        }
    }
    if (s_keymap_alt_strafe[player][0] && (raw_phys & s_keymap_alt_strafe[player][0])) {
        out |= s_keymap_carrier[player][4];
    }
    if (s_keymap_alt_strafe[player][1] && (raw_phys & s_keymap_alt_strafe[player][1])) {
        out |= s_keymap_carrier[player][5];
    }
    return out;
}

s32 Ac1_ActionStrength(int player, int slot, u16 active_btns) {
    u32 bind;
    int ax = 0, ay = 0;
    s32 val = 0;

    if ((player != 0 && player != 1) || slot < 0 || slot >= 12 || !s_keymap_init[player]) {
        return 0;
    }
    if (!(active_btns & s_keymap_carrier[player][slot])) {
        return 0;
    }
    if (slot == 4 && s_keymap_alt_strafe[player][0] &&
        (ac1_phys_buttons(player) & s_keymap_alt_strafe[player][0])) {
        return 4096;
    }
    if (slot == 5 && s_keymap_alt_strafe[player][1] &&
        (ac1_phys_buttons(player) & s_keymap_alt_strafe[player][1])) {
        return 4096;
    }
    bind = s_keymap_src[player][slot];
    if (bind & AC_KEY_LS_MASK) {
        Host_PadStickAxes(player, 0, &ax, &ay);
        if (bind == AC_KEY_LS_UP)         val = -ay;
        else if (bind == AC_KEY_LS_DOWN)  val = ay;
        else if (bind == AC_KEY_LS_LEFT)  val = -ax;
        else if (bind == AC_KEY_LS_RIGHT) val = ax;
        return (val > 0) ? val : 0;
    }
    if (bind & AC_KEY_RS_MASK) {
        Host_PadStickAxes(player, 1, &ax, &ay);
        if (bind == AC_KEY_RS_UP)         val = -ay;
        else if (bind == AC_KEY_RS_DOWN)  val = ay;
        else if (bind == AC_KEY_RS_LEFT)  val = -ax;
        else if (bind == AC_KEY_RS_RIGHT) val = ax;
        return (val > 0) ? val : 0;
    }
    if (!s_keymap_has_ls[player] && (bind & 0xF000u)) {
        if (ac1_phys_buttons(player) & (u16)bind) {
            return 4096;
        }
        Host_PadStickAxes(player, 0, &ax, &ay);
        if (bind == 0x1000u)      val = -ay;
        else if (bind == 0x4000u) val = ay;
        else if (bind == 0x8000u) val = -ax;
        else if (bind == 0x2000u) val = ax;
        return (val > 0) ? val : 0;
    }
    return 4096;
}

s32 Ac1_ActionAxis(int player, int pos_slot, int neg_slot, u16 active_btns) {
    s32 v = Ac1_ActionStrength(player, pos_slot, active_btns)
          - Ac1_ActionStrength(player, neg_slot, active_btns);
    if (v > 4096) v = 4096;
    if (v < -4096) v = -4096;
    return v;
}

s32 Ac1_MoveVector(int player, u16 active_btns, s32 *out_fwd, s32 *out_left, int *out_analog) {
    static const int k_move_slots[4] = { 0, 1, 4, 5 };
    s32 fwd = Ac1_ActionAxis(player, 0, 1, active_btns);
    s32 left = Ac1_ActionAxis(player, 4, 5, active_btns);
    u32 mag_sq = (u32)(fwd * fwd + left * left);
    s32 mag = ac1_isqrt(mag_sq);
    int is_analog = 0;
    u16 phys = 0;
    int i;

    if (player == 0 || player == 1) {
        phys = ac1_phys_buttons(player);
        for (i = 0; i < 4; i++) {
            int s = k_move_slots[i];
            u32 bind = s_keymap_src[player][s];
            if (!(active_btns & s_keymap_carrier[player][s])) {
                continue;
            }
            if (s == 4 && s_keymap_alt_strafe[player][0] && (phys & s_keymap_alt_strafe[player][0])) {
                continue;
            }
            if (s == 5 && s_keymap_alt_strafe[player][1] && (phys & s_keymap_alt_strafe[player][1])) {
                continue;
            }
            if (bind & AC_KEY_ANALOG_MASK) {
                is_analog = 1;
                break;
            }
            if (!s_keymap_has_ls[player] && (bind & 0xF000u) && !(phys & (u16)bind)) {
                is_analog = 1;
                break;
            }
        }
    }
    if (mag > 4096) {
        fwd = (fwd * 4096) / mag;
        left = (left * 4096) / mag;
        mag = 4096;
    }
    if (out_fwd) *out_fwd = fwd;
    if (out_left) *out_left = left;
    if (out_analog) *out_analog = is_analog;
    return mag;
}

void Ac1_SwapKeymaps(void) {
    int i;
    u8 tmp;

    for (i = 0; i < 12; i++) {
        u32 ts = s_keymap_src[0][i];
        u16 tc = s_keymap_carrier[0][i];
        s_keymap_src[0][i] = s_keymap_src[1][i];
        s_keymap_src[1][i] = ts;
        s_keymap_carrier[0][i] = s_keymap_carrier[1][i];
        s_keymap_carrier[1][i] = tc;
    }
    for (i = 0; i < 2; i++) {
        u16 ta = s_keymap_alt_strafe[0][i];
        s_keymap_alt_strafe[0][i] = s_keymap_alt_strafe[1][i];
        s_keymap_alt_strafe[1][i] = ta;
    }
    tmp = s_keymap_has_ls[0];
    s_keymap_has_ls[0] = s_keymap_has_ls[1];
    s_keymap_has_ls[1] = tmp;
    tmp = s_keymap_has_rs[0];
    s_keymap_has_rs[0] = s_keymap_has_rs[1];
    s_keymap_has_rs[1] = tmp;
    tmp = s_keymap_init[0];
    s_keymap_init[0] = s_keymap_init[1];
    s_keymap_init[1] = tmp;
}

void Ac1_ApplyControlPreset(int analog) {
    static const u32 k_analog_preset[12] = {
        AC_KEY_LS_UP, AC_KEY_LS_DOWN, AC_KEY_RS_LEFT, AC_KEY_RS_RIGHT,
        AC_KEY_LS_LEFT, AC_KEY_LS_RIGHT, AC_KEY_RS_UP, AC_KEY_RS_DOWN,
        0x0001u, 0x0004u, 0x0008u, 0x0002u,
    };
    static const u32 k_orig_preset[12] = {
        0x1000u, 0x4000u, 0x8000u, 0x2000u,
        0x0004u, 0x0008u, 0x0001u, 0x0002u,
        0x0020u, 0x0040u, 0x0010u, 0x0080u,
    };
    u32 *cfg_ram = (u32 *)PS1_RAM(0x48630u);
    u16 *bind_ram = (u16 *)PS1_RAM(0x41230u);
    memcpy(cfg_ram, analog ? k_analog_preset : k_orig_preset, sizeof(k_analog_preset));
    Ac1_ApplyKeymap(0, cfg_ram, bind_ram);
}

/* Mode overlays: FDAT_202 (mode 0) missions; FDAT_203 (mode 1) LAN link VS; FDAT_204 (mode 2) split-screen VS. */
s32 Ac1_RunModeOverlay(s32 mode) {
    u8 mission_id = D_800411F8;
    if (mode == 0 && ac1_find_mission_overlay(mission_id) != NULL) {
        Host_InputResetLogBudget();
        Host_Log("[ac1] launching FDAT_202 (mission 0x%02X, Ac1_Scratchpad=%p)\n",
                 (unsigned)mission_id, (void *)Ac1_Scratchpad);
        Ac1_RelocateFdat202();
        return func_8004C340();
    }
    if (mode == 1 && mission_id >= 0x5A && mission_id <= 0x5E) {
        Host_AchOnVsStart();
        Host_InputResetLogBudget();
        Host_Log("[ac1] launching FDAT_203 (link VS stage 0x%02X, Ac1_Scratchpad=%p)\n",
                 (unsigned)mission_id, (void *)Ac1_Scratchpad);
        Ac1_RelocateFdat203();
        return f203_func_8004BF94();
    }
    if (mode == 2 && mission_id >= 0x50 && mission_id <= 0x54) {
        Host_AchOnVsStart();
        Host_InputResetLogBudget();
        Host_Log("[ac1] launching FDAT_204 (split-screen VS stage 0x%02X, Ac1_Scratchpad=%p)\n",
                 (unsigned)mission_id, (void *)Ac1_Scratchpad);
        Ac1_RelocateFdat204();
        return func_8004BF3C();
    }
    Host_Log("[ac1] mode overlay %d (mission 0x%02X) not yet compiled; returning to menu\n",
             mode, (unsigned)mission_id);
    return 0;
}
