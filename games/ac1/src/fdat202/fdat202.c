#include "common.h"
#include "fdat202.h"
#include "psyq_gte.h"
#include "gte.h"
#include "render.h"
#ifdef AC_NATIVE
#include <stdarg.h>
#include "host/achievements.h"
#include "host/cheats.h"
#include "host/config.h"
#include "host/host.h"
#include "host/interp.h"
#include "host/theatre/theatre.h"
#include "psyq/ps1mem.h"
#include "backend/psxgpu_hd.h"
#include "ac1_pgxp_vtx.h"
static inline s32 fdat202_wide_margin(void) {
    return PsxHd_Margin(320);
}
static int g_fdat202_subframe;
static int g_fdat202_flush_sfx = 1;
static int g_fdat202_end_tick = 1;
static int g_fdat202_vsync_mode = 0;
static int g_fdat202_compass_preupdated;
static TheatreDraw *g_fdat202_theatre; /* theatre mode is drawing a recorded tick */
static int s_coll_log_count;
static s16 s_actor_spawn_y[16];
static u8 s_actor_spawn_seen[16];
static int s_pad_log_count;
static u16 s_prev_pad_raw;
static u16 s_prev_pad_tr;
#endif

#ifdef AC_NATIVE
extern u8 Ac1_Scratchpad[0x400];
void Ac1_RelocateMission(u8 mission_id);
void func_8004C730(void);
void func_8004CF7C(SVECTOR *cam);
void func_8004F508(void);
void func_800523DC(void);
void func_80053848(s32 arg0, s32 *arg1);
void func_80056958(void);
void func_80056A54(void);
void func_80056AD0(u8 *src);
void func_80056C6C(s32 x, s32 y, s32 arg2, s32 arg3, s32 mode, s32 w, s32 h);
void func_80057360(void);
void func_80057994(u16 arg0, Obj80053908 *arg1);
void func_80057F74(s32 n);
void func_8005B1D0(TmdObj *obj, s32 palette, s32 otOfs);
void func_8005E7D8(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *col, s32 z, s32 abr);
void func_80062090(s32 view);
void func_80062BD8(CamPose *cam);
void func_800639D8(DrawPart *p);
void func_80063BE8(TmdObj *obj, s32 palette, s32 otOfs);
void func_80064628(long *opz, long sxy0, long sxy1, long sxy2);
void func_8006464C(SVECTOR *v0, CVECTOR *rgb);
void func_8006466C(long p);
void func_80064684(u16 idx, s32 otOfs);
void func_80064C3C(u16 arg0, s32 arg1, s32 arg2, u16 arg3, s32 arg4);
void func_800659EC(ModelInst *model, ModelInfo *info, s32 otOfs, s32 lights, u16 mask, s32 extra, s32 base);
s32 func_800674B0(VolObj *obj, s32 n);
s32 func_80067AB4(SVECTOR *p, s32 rxz, s32 ry);
void func_80067EBC(u16 idx);
void func_80068D18(u16 idx, s32 palette);
void func_80069F04(DivEntry *e);
void func_8006A7EC(DivEntry *e);
void func_8006B0BC(DivEntry *e);
void func_8006BC30(DivEntry *e);
void func_8006D9DC(void);
void func_8006DA78(void);
void func_8006DD00(Sub8004DE88 *arg0, s32 arg1);
void func_8006F028(long sxy0, long sxy1, long sxy2, long *opz);
void func_8006F300(s32 code, BoxObj *o);
void func_8006F3E0(Obj8006F234 *arg0);
void func_8006F83C(BoxObj *q, SVECTOR *box, SVECTOR *dir);
void func_8006FA30(Sub8004DE88 *arg0, Sub8004DE88 *arg1, s32 arg2);
void func_8006FB14(Obj8006FB14 *arg0);
s32 func_8006FB6C(u32 *bits, ...);
u32 func_80070A58(Obj80070A00 *g, s32 *a, SVECTOR *box);
void func_80071E14(u8 *data, u32 size);
void func_80073104(void);
void func_800731E8(u16 *arg0);
void func_8007334C(s32 *arg0);
void func_800736AC(void);
void func_800739AC(u32 *src);
void func_80073AD8(BlockSlot *slot, s32 *src, s32 i);
void func_80073B74(u16 *src);
void func_80073BC8(void);
void func_800796F4(void);
void func_8007EAE8(Actor *a);
void func_80080D20(Obj8007618C *arg0);
void func_80082BC4(Obj8007618C *arg0);
void func_80082C58(void);
void func_80083038(s16 *out);
void func_800835A0(void);
Obj80085394 *func_80085A14(s32 arg0, uptr arg1, SVECTOR *arg2, s32 arg3, Vec2s *arg4, s32 arg5);
Obj80085394 *func_80085E98(s32 arg0, Vec3s *pos, SVECTOR *arg2, SVECTOR *dir, s32 speed, s32 arg5, s32 arg6, CVECTOR *col, s32 arg8, s32 arg9, s32 arg10, s32 *arg11, s32 *arg12, s32 jitter, s32 snd);
Obj80085394 *func_800860EC(s32 arg0, Vec3s *pos, Sub8004DE88 *arg2, SVECTOR *dir, s32 speed, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 *arg10, s32 *arg11, s32 jitter, s32 snd);
Obj80085394 *func_800862E8(uptr arg0, Vec3s *pos, uptr arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind, s32 arg7, void *target);
Obj80085394 *func_80086448(s32 arg0, Vec3s *pos, Sub8004DE88 *arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind, s32 life);
Obj80086854 *func_80086854(s32 arg0, Obj800895B0 *arg1, s32 *arg2);
void func_800869F0(s32 arg0, SVECTOR *pos, s32 spread, s32 n, s32 *spec);
Obj80085394 *func_80086AD8(s32 arg0, uptr arg1, s32 arg2, s32 row, s32 scale);
Obj80085394 *func_80086BC4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
Obj80085394 *func_80086F20(s32 arg0, uptr arg1, s32 arg2, s32 angle, s32 rate, SVECTOR *vel, SVECTOR *acc, CVECTOR *col, CVECTOR *dcol);
void func_8008792C(void);
Obj80085394 *func_80087DEC(uptr arg0, Sub8004DE88 *at, uptr arg2, Vec3s *pos, s32 kind, s32 arg5, SVECTOR *rot);
Obj80085394 *func_8008840C(s32 arg0, Sub8004DE88 *at, SVECTOR *dir, Vec3s *pos, s32 arg4, s32 kind);
Obj80085394 *func_800889B4(s32 arg0, Sub8004DE88 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind);
Obj80085394 *func_8008915C(s32 arg0, Sub8004DE88 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind, s32 arg6, SVECTOR *arg7);
Obj80085394 *func_80089DE4(uptr pos, SVECTOR *v);
void func_80089F7C(Obj8007618C *arg0, s32 arg1, ...);
void func_8008A344(void);
s32 func_8008A5CC(SVECTOR *pos, SVECTOR *rot);
void func_8008A778(s16 arg0, s16 arg1, s8 arg2);
void func_8008AB68(void);
void func_8008AF2C(void);
void func_8008D8DC(void);
#endif

s32 func_8004C1BC(void) {
    if (func_80016278(D_8008D91C) >= 300) {
        D_8008D920 = 1;
        return 0;
    }
    return 1;
}

void func_8004C200(void) {
    D_8008D920 = 0;
    func_800309A8(4, 0, func_8004C1BC);
}

void func_8004C234(void) {
    func_800309A8(4, 0, NULL);
}

/* Waits on two status bytes of the drive (D_8004A28C), for at most 300 ticks of the timer. */
s32 func_8004C25C(void) {
    volatile u8 *st;
    volatile u8 *q;

    D_8008D91C = func_8001628C();
    st = D_8004A28C;
    if (*st != 'R') {
        q = st + 7;
        do {
            if (*q == 'C') {
                return 1;
            }
            if (func_80016278(D_8008D91C) >= 300) {
                D_8008D920 = 1;
                return 0;
            }
        } while (q[-7] != 'R');
    }
    return 1;
}

void func_8004C318(s32 arg0) {
    D_8019F524 = arg0;
    if (D_8019F528 == 0) {
        D_8019F528 = 100;
    }
}

/* The mission: sets everything up, then runs frames until the fade that ends it runs out. A dead player, or a clear after the
   grace period, starts the fade. Returns 1 when the mission counts as won for the first time (unit 0x30 becomes 0x31).
   The `(u8)D_80048610 & 0x100` tests are always false and leave no code: each is a label that lasts until combine has
   folded the test (nonzero bits) and jump2 drops it. The first keeps the volume's address in its own register (combine
   and update_equiv_regs would put it straight into vol); the second puts the copy ahead of the handler's load in sched1;
   the third keeps loop.c's hoisted 1 out of the SsSetMVol block, so hold's addiu fills the lbu's delay as in retail. */
s32 func_8004C340(void) {
    SVECTOR cam[2];
    s32 ret;
    u8 *vol;
    u8 *t;
    void (* __ptr32 *p)(void);
    u16 *fade;
    u16 *hold;
    s32 n;

    ret = 0;
#ifdef AC_NATIVE
    Theatre_MissionBegin();
#endif
    SsSetMVol(0, 0);
    DrawSync(0);
    func_80015538(D_801BCB40, 0, 0x2000);
    InitHeap2(D_801BCB40, 0x8000);
    SsUtAllKeyOff(0);
    func_80057360();
    func_8006DA78();
    func_80073BC8();
    func_80016E64();
    func_8004F508();
    func_800835A0();
    func_8008A344();
    func_800523DC();
    func_80082C58();
    func_8008D8DC();
    do {
        t = &D_80041BBB;
        if ((u8)D_80048610 & 0x100) {
            D_80048610 = 0;
        }
        p = (void (* __ptr32 *)(void))D_8019F51C;
        vol = t;
        if ((u8)D_80048610 & 0x100) {
            D_80048610 = 0;
        }
        p[1]();
        func_80056C6C(0x200, 0x140, 0, 1, 1, 0x40, 0x40);
    } while (0);
    func_8002A4B0(1);
    func_8004C730();
    fade = &((MissionState *)&D_8019F518)->fade;
    hold = fade + 2;
    SsSetMVol(*vol, *vol);
    if ((u8)D_80048610 & 0x100) {
        D_80048610 = 0;
    }
    func_80012298();
#ifdef AC_NATIVE
    {
        s32 init_ammo = 0;
        s32 slot;
        for (slot = 0; slot < 3; slot++) {
            u32 a = 0x4128Au + 60u * (u32)slot;
            u16 cap = (u16)Ps1_Ram[a - 2u] | ((u16)Ps1_Ram[a - 1u] << 8);
            u16 cur = (u16)Ps1_Ram[a] | ((u16)Ps1_Ram[a + 1u] << 8);
            if (cap > 0 && cap <= 2000u && cur <= cap) {
                init_ammo += cur;
            }
        }
#endif
    while (1) {
#ifdef AC_NATIVE
        Host_CheatsTickMission();
#endif
        *(u16 *)gPlayer.unk10 &= 0xFFF8;
        func_8008AB68();
        func_80073104();
        func_800736AC();
        func_800796F4();
        func_8008792C();
        if (*fade != 0) {
            if (*fade < 0x14) {
                *vol -= 6;
                if (*vol > 0x80) {
                    *vol = 0;
                }
                SsSetMVol(*vol, *vol);
            }
            n = *fade;
            *fade = n - 1;
            if (n == 1) {
                break;
            }
        } else {
            if (fade[1] >= 0x10 && fade[2] >= 2) {
                fade[2]--;
            }
            if (*hold == 1) {
                func_800529F0(0, 0, (u8)D_801D0B44);
                func_8004C318((u16)D_801D0B46);
            } else if ((*(u16 *)gPlayer.unk10 & 7) == 1) {
                func_800529F0(0, 0, 0x69);
                func_8004C318(0x101);
            } else if (D_801A26F8 == 0) {
                u8 k = ((u8 *)hold)[-0x14];

                if (k == 0x46) {
                    func_800529F0(0, 0, 0x91);
                } else if (k != 0 && k != 0x15 && k != 0x16 && k != 0x31) {
                    func_800529F0(0, 0, 0x79);
                }
                func_8004C318(0x200);
            }
        }
        func_80083038(cam);
        func_80062BD8(cam);
        func_8004CF7C(cam);
        {
            u16 *tp = &((MissionState *)&D_8019F518)->time;

            if (*tp < 0x4000) {
                (*tp)++;
            }
        }
    }
#ifdef AC_NATIVE
    Theatre_MissionEnd();
#endif
    if (gCdSyncCb != 0) {
        CdSyncCallback(gCdSyncCb);
    }
    SsSetMVol(0, 0);
    func_8004DB18(0xFFFF);
    func_80016D64();
    func_80016DA8();
    DrawSync(0);
    VSync(0);
    func_8008AF2C();
    if (D_8019F524 & 0x100) {
        D_80048610 = 1;
    } else if (D_8019F524 & 0x200) {
        D_80048610 = 2;
    } else {
        D_80048610 = 0;
        if (gPlayer.unk258 == 0x30) {
            gPlayer.unk258 = 0x31;
            ret = 1;
        }
    }
#ifdef AC_NATIVE
        if (ret == 1) {
            s32 end_ammo = 0;
            s32 slot;
            for (slot = 0; slot < 3; slot++) {
                u32 a = 0x4128Au + 60u * (u32)slot;
                u16 cap = (u16)Ps1_Ram[a - 2u] | ((u16)Ps1_Ram[a - 1u] << 8);
                u16 cur = (u16)Ps1_Ram[a] | ((u16)Ps1_Ram[a + 1u] << 8);
                if (cap > 0 && cap <= 2000u && cur <= cap) {
                    end_ammo += cur;
                }
            }
            Host_AchOnMissionWin((int)Ps1_Ram[0x411F8u],
                                 ((Actor *)D_801A26B8)->hp,
                                 ((Actor *)D_801A26B8)->unk162,
                                 (init_ammo > end_ammo) ? (init_ammo - end_ammo) : 0);
        }
    }
#endif
    return ret;
}

void func_8004C730(void) {
    s32 ff;
    s32 f0;

    ff = 0xFF;
    D_80041BCE = ff;
    D_80041BCD = ff;
    D_80041BCC = ff;
    D_80041BCB = ff;
    D_80041BCA = ff;
    D_80041BC9 = ff;
    f0 = 0xF0;
    D_80041BC8 = ff;
    D_80041BA0 = 0;
    D_80041BC2 = f0;
    D_80041BBB = D_80041BB8;
    D_80041BBD = D_80041BBA;
}

void func_8004C7A8(s32 arg0, u32 *arg1, u8 *arg2) {
    Elem8004C7A8 *vab;
    s16 id;

    vab = &D_80041BD0[arg0];
    id = SsVabOpenHead(arg1, -1);
    vab->unk0 = id;
    if (id != -1) {
        vab->unk4 = arg1;
        while (SsVabTransBodyPartly(arg2, 0x800, vab->unk0) != vab->unk0) {
            SsVabTransCompleted(1);
            arg2 += 0x800;
        }
        SsVabTransCompleted(1);
    }
}

/* Opens a list of sound banks: n headers (each a size, then the data) followed by n bodies (a
   size, the bank's slot, then the data). Returns where the bodies start. */
s32 *func_8004C854(s32 *arg0) {
    s32 n = *arg0;
    s32 *hdr;
    s32 *body;
    s32 *end;
    s32 i;

    if (n == 0) {
        return arg0;
    }
    hdr = ++arg0;
    end = arg0;
    i = n;
    while (--i != -1) {
        end = (s32 *)((u8 *)end + (*end + 4));
    }
    body = end;
    i = n;
    while (--i != -1) {
        s32 *h = hdr + 1;
        s32 *b = body + 1;

        hdr = (s32 *)((u8 *)hdr + (*hdr + 4));
        body = (s32 *)((u8 *)body + (*body + 4));
        func_8004C7A8(*b, (u32 *)h, (u8 *)(b + 1));
    }
    return end;
}

void func_8004C91C(s32 arg0) {
    s16 id;

    id = D_80041BD0[arg0].unk0;
    if (id != -1) {
        SsVabClose(id);
    }
}

void func_8004C958(void) {
    SsSetMVol(0, 0);
    func_80016DA8();
    SsEnd();
}

/*
 * Plays a sound at a world position (FDAT_202): distance from the listener (D_80041B90, its yaw in
 * D_80041B9A) attenuates the volume, the velocity's closing speed shifts the pitch, and the bearing
 * pans it. Returns 0 when it is out of range or too quiet to play.
 */
s32 func_8004C98C(s32 id, s32 prog, SVECTOR *pos, SVECTOR *vel, s32 vol, s32 range, s32 falloff,
                  s32 pitch, s32 doppler) {
    VECTOR *d = SND_D;
    VECTOR *sq = SND_SQ;
    s32 dist;
    s32 v;
    s32 ang;
    s32 l;
    s32 r;

    id &= 0xFFF;
    d->vx = (pos->vx - D_80041B90.vx) >> 1;
    d->vy = (pos->vy - D_80041B90.vy) >> 1;
    d->vz = (pos->vz - D_80041B90.vz) >> 1;
    gte_ldlvl(d);
    gte_sqr0();
    gte_stlvnl(sq);
    dist = SquareRoot0(sq->vx + sq->vy + sq->vz);
    if (dist != 0) {
        pitch -= (((d->vx * vel->vx + d->vy * vel->vy + d->vz * vel->vz) / dist) * doppler) >> 12;
    }
    dist *= 2;
    if (dist >= range) {
        return 0;
    }
    dist = ((falloff - dist) << 7) / falloff;
    v = (dist * vol) >> 7;
    if (v < 10) {
        return 0;
    }
    if (v >= 128) {
        v = 127;
    }
    ang = (0x400 - ratan2(d->vx, d->vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang >>= 1;
    v = v * 64 + v * 8 + v * 4 + v; /* 77 * v, spelled as retail's shift-adds */
    l = (v * rsin(ang)) >> 18;
    if (l >= 128) {
        l = 127;
    }
    r = (v * rcos(ang)) >> 18;
    if (r >= 128) {
        r = 127;
    }
    func_8004D178(id, prog, l, r, pitch);
    return 1;
}

/* func_8004C98C without the doppler shift; a sound needs at least volume 30. */
s32 func_8004CC30(s32 id, u8 *prog, Sub8004DE88 *pos, s32 vol, s32 range, s32 falloff, s32 pitch) {
    VECTOR *d = SND_D;
    VECTOR *sq = SND_SQ;
    s32 dist;
    s32 d2;
    s32 v;
    s32 ang;
    s32 l;
    s32 r;

    id &= 0xFFF;
    d->vx = (pos->unk0 - D_80041B90.vx) >> 1;
    d->vy = (pos->unk2 - D_80041B90.vy) >> 1;
    d->vz = (pos->unk4 - D_80041B90.vz) >> 1;
    gte_ldlvl(d);
    gte_sqr0();
    gte_stlvnl(sq);
    dist = SquareRoot0(sq->vx + sq->vy + sq->vz);
    d2 = dist * 2;
    if (d2 >= range) {
        return 0;
    }
    d2 = ((falloff - d2) << 7) / falloff;
    v = (d2 * vol) >> 7;
    if (v < 30) {
        return 0;
    }
    if (v >= 128) {
        v = 127;
    }
    ang = (0x400 - ratan2(d->vx, d->vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang >>= 1;
    v = v * 64 + v * 8 + v * 4 + v; /* 77 * v, spelled as retail's shift-adds */
    l = (v * rsin(ang)) >> 18;
    if (l >= 128) {
        l = 127;
    }
    r = (v * rcos(ang)) >> 18;
    if (r >= 128) {
        r = 127;
    }
    func_8004D178(id, (s32)prog, l, r, pitch);
    return 1;
}

void func_8004CE44(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3) {
    func_8004CC30(arg0, NULL, arg1, (s16)arg2, 0x1F40, 0x2710, arg3);
}

/* Frees the sound slots whose voice has stopped (its key status is 0) and that are not held. */
void func_8004CE88(void) {
    u8 *status = (u8 *)Ac1_Scratchpad;
    SndSlot *p;
    s32 i;

    SpuGetAllKeysStatus((char *)Ac1_Scratchpad);
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; p++, i--) {
        if (p->voice != -1 && p->unk0 == 0 && status[p->voice] == 0) {
            p->voice = -1;
        }
    }
}

void func_8004CF0C(Elem8004CF0C *arg0) {
    s32 unused[2];
    s16 id;

    id = D_80041BD0[D_80042086[arg0->unk6].unk0].unk0;
    if (id != -1 && id != 0xFE) {
        arg0->unk0 = 0;
        SsUtKeyOffV(arg0->unk2);
    }
}

/* Sets the sound listener from the camera: at cam[0], its angles those of cam[0] looking at cam[1]. */
void func_8004CF7C(SVECTOR *cam) {
    D_80041B90 = cam[0];
    func_80014B74(&cam[0], &cam[1], &(&D_80041B90)[1]);
}

void func_8004CFC8(s32 arg0, s32 arg1) {
    func_8004D178(arg0, 0, arg1, arg1, 0);
}

void func_8004CFF4(s32 arg0, s32 arg1) {
    func_8004D178(arg0, 0, arg1, arg1, 0);
}

void func_8004D020(s32 arg0, s32 arg1, s32 arg2) {
    func_8004D178(arg0, arg1, arg2, arg2, 0);
}

/* A sound slot for sound id: a free one, else the one already playing it (stopped), else the
   unheld one of lowest priority below the sound's. The louder of l and r goes into best and is
   then lost to best = 0, so the tie on sub never fires. NULL when none. */
SndSlot *func_8004D044(s32 id, s32 l, s32 r) {
    SndSlot *p;
    SndSlot *q;
    s32 i;
    s32 prio;
    s32 best;

    p = (SndSlot *)D_80041DE0;
    for (i = 0; i < 23; i++, p++) {
        if (p->voice == -1) {
            return p;
        }
    }
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; i--, p++) {
        if (p->id == id) {
            func_8004CF0C((void *)p);
            return p;
        }
    }
    prio = D_8004208E[id].prio;
    best = l;
    if (l < r) {
        best = r;
    }
    best = 0;
    q = NULL;
    p = (SndSlot *)D_80041DE0;
    for (i = 0x16; i != -1; p++, i--) {
        if (p->unk0 == 0) {
            if (p->prio < prio) {
                prio = p->prio;
                q = p;
            } else if (p->prio == prio && p->sub < best) {
                best = p->sub;
                q = p;
            }
        }
    }
    if (q == NULL) {
        return NULL;
    }
    func_8004CF0C((void *)q);
    return q;
}
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
/* Plays sound id at volumes l / r and pitch (in 16ths of a note). A nonzero key names the sound's
   slot: a slot already playing that key gets the new volumes and pitch instead of a new voice. */
void func_8004D178(s32 id, s32 key, s32 l, s32 r, s32 pitch) {
    SndDef *def;
    Elem8004C7A8 *bank;
    s32 note;
    s32 fine;
    SndSlot *p;
    s32 n;
    s32 i;

    if (id == 0xFF) {
        return;
    }
    def = &SND_DEF[id & 0xFF];
    if (def->vab == -1) {
        return;
    }
    bank = &D_80041BD0[def->vab];
    if (bank->unk0 == -1 || bank->unk0 == 0xFE) {
        return;
    }
    pitch += def->note << 4;
    note = pitch >> 4;
    if (note < 0) {
        note = 0;
    } else if (note >= 0x80) {
        note = 0x7F;
    }
    fine = (pitch & 0xF) * 8;
    if (key != 0) {
        p = (SndSlot *)D_80041DE0;
        for (n = 0x16; n != -1; n--, p++) {
            if (p->voice != -1 && (p->unk0 & ~0x8000) == key) {
                goto found;
            }
        }
        p = func_8004D044(id, l, r);
        if (p == NULL) {
            return;
        }
        p->unk0 = key | 0x8000;
    } else {
        p = func_8004D044(id, l, r);
        if (p == NULL) {
            return;
        }
        p->unk0 = 0;
    }
    i = p - (SndSlot *)D_80041DE0;
    p->voice = SsUtKeyOnV(i, bank->unk0, def->prog, def->tone, note, fine, l, r);
    if (i == p->voice) {
        goto keyed;
    }
    p->voice = -1;
    return;
found:
    SsUtSetVVol(p->voice, l, r);
    SsUtChangePitch(p->voice, bank->unk0, def->prog, p->unk4[0], p->unk4[1], note, fine);
    p->unk0 |= 0x8000;
    goto prio;
keyed:
    n = l;
    if (l < r) {
        n = r;
    }
    p->sub = n;
    p->unk4[0] = note;
    p->unk4[1] = fine;
    p->id = id;
prio:
    p->prio = (def->prio * (l + r)) >> 8;
}

/* Keys voice 23 on with the note from pitch (offset by 0x3C0, in sixteenths) and the given volumes. */
void func_8004D424(s32 tone, s32 l, s32 r, s32 pitch, s32 vab) {
    s32 note;

    pitch += 0x3C0;
    note = pitch >> 4;
    if (note < 0) {
        note = 0;
    } else if (note >= 0x80) {
        note = 0x7F;
    }
    SsUtKeyOnV(0x17, D_80041BD0[vab].unk0, (tone >> 4) + 4, tone & 0xF, note, (pitch & 0xF) * 8, l, r);
}

void func_8004D4C8(void) {
    Elem8004CF0C *p;
    s32 i;
    u16 flags;

    p = D_80041DE0;
    for (i = 0x16; i != -1; i--, p++) {
        if (p->unk2 != -1) {
            flags = p->unk0;
            if (flags != 0) {
                if (!(flags & 0x8000)) {
                    func_8004CF0C(p);
                } else {
                    p->unk0 = flags & 0x7FFF;
                }
            }
        }
    }
    func_8004CE88();
}

/* Queues a sound request: an entry for the same id and unk2 is updated if the new a + b is
   larger, else a free entry takes it; nothing when all four are taken. */
void func_8004D558(s32 id, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    SndReq *p;
    s32 i;
    s32 n = arg2 + arg3;

    p = D_80042A86;
    i = 4;
    do {
        if (p->id == id && p->unk2 == arg1) {
            if (p->unk4 + p->unk5 < n) {
                goto set;
            }
            return;
        }
        p++;
    } while (--i != 0);
    p = D_80042A86;
    i = 4;
    do {
        if (p->id == -1) {
            p->id = id;
            p->unk2 = arg1;
            goto set;
        }
        p++;
    } while (--i != 0);
    return;
set:
    p->unk4 = arg2;
    p->unk5 = arg3;
    p->unk6 = arg4;
}

/* Plays sound id + 0x6E (func_8004D558) from a box min..max: at volume vol inside it; outside,
   fading over range by the distance off its farthest side and panned towards its centre, less
   so near it. A wobble of 1 shakes the pitch with the tick count. key 0xFF is none, else it
   names the request (+0x4000). */
void func_8004D610(SVECTOR *min, SVECTOR *max, s32 range, s32 id, s32 key, s32 vol, s32 pitch, s32 wobble) {
    s32 d[6]; /* from min, then from max */
    s32 *pd;
    s32 *pe;
    s32 m;
    s32 v;
    s32 w;
    s32 i;
    s32 l;
    s32 r;
    s32 ang;
    s32 *tick;

    if (key == 0xFF) {
        key = 0;
    } else {
        key += 0x4000;
    }
    d[0] = D_80041B90.vx - min->vx;
    d[1] = D_80041B90.vy - min->vy;
    d[2] = D_80041B90.vz - min->vz;
    d[3] = D_80041B90.vx - max->vx;
    d[4] = D_80041B90.vy - max->vy;
    d[5] = D_80041B90.vz - max->vz;
    if (d[0] < 0 || d[1] < 0 || d[2] < 0 || d[3] > 0 || d[4] > 0 || d[5] > 0) {
        goto outside;
    }
    l = vol;
    r = l;
play:
    if (wobble == 1) {
        tick = &D_801A5DC4;
        pitch += rsin((*tick & 0x7F) << 5) >> 6;
        pitch += rsin(*(u8 *)tick << 4) >> 7;
    }
    func_8004D558(id + 0x6E, key, l, r, pitch);
    return;
outside:
    if (d[0] < -range || d[1] < -range || d[2] < -range || range < d[3] || range < d[4] || range < d[5]) {
        return;
    }
    m = 0;
    pd = d;
    pe = &d[3];
    for (i = 3; i != 0; i--) {
        v = *pd++;
        w = *pe++;
        if (v < 0) {
            w = -v;
        } else if (w <= 0) {
            continue;
        }
        if (m < w) {
            m = w;
        }
    }
    vol = ((range - m) * vol) / range;
    if (vol < 10) {
        return;
    }
    ang = (0x400 - ratan2(((min->vx + max->vx) >> 1) - D_80041B90.vx,
                          ((min->vz + max->vz) >> 1) - D_80041B90.vz) - D_80041B9A) & 0xFFF;
    if (ang >= 0x800) {
        ang = 0x1000 - ang;
    }
    ang = (((ang >> 1) - 0x200) * m) / range + 0x200;
    l = (vol * rsin(ang)) >> 12;
    r = (vol * rcos(ang)) >> 12;
    goto play;
}

void func_8004D948(s16 arg0) {
    SsSetSerialVol(0, arg0, arg0);
}

void func_8004D974(void) {
    u16 *p;

    p = &D_80041BBE;
    if (*p != 0xFFFF && D_80041BC2 == 0 && D_80041BC4 - func_8001628C() < 0) {
        if (!(D_80041BC1 & 1)) {
            func_8004DB18(*p);
            return;
        }
        D_80041BC2 = 0xF0;
        func_8004D948(0);
    }
}

/* The CD read callback: on the second completion, the old callback goes back, the read mode is
   restored, the volume set and the next song's end time taken from its length table. */
void func_8004DA1C(u8 status) {
    if (status == 2) {
        ++D_80041BC2;
        if (D_80041BC2 == 0) {
            u16 idx;
            u16 *len;

            CdSyncCallback(D_8008D924);
            D_8008D924 = NULL;
            while (CdRead2(0xC8) == 0) {
            }
            func_8004D948(D_80041BBD);
            idx = D_80041BBE;
            len = D_80031764[idx >> 4];
            idx &= 0xF;
            D_80041BC4 = func_8001628C() + (len[idx] & 0xFFF) * 6;
        }
    }
}

/* Starts XA track arg0 (file arg0 >> 4, channel arg0 & 15, from D_80031764[]): once the CD is idle,
   the filter, location and a seek (func_8004DA1C as the sync callback); 0xFFFF stops it. */
void func_8004DB18(s32 arg0) {
    u8 filter[4];
    u16 *row;
    s32 chan;
    s32 file;
    u8 vol;

    gCdState.track = arg0;
    gCdState.flags = 0;
    if (arg0 == 0xFFFF) {
        gCdState.playing = 0;
        return;
    }
    while (gCdState.status == 0xFF) {
    }
    file = arg0 >> 4;
    chan = arg0 & 0xF;
    row = D_80031764[file];
    if ((s16)row[chan] & 0x8000) {
        gCdState.flags |= 1;
    }
    filter[0] = 1;
    filter[1] = chan;
    gCdState.status = 0xFF;
    func_8004D948(0);
    while (CdControl(0xD, filter, 0) == 0) {
    }
    while (CdControl(2, (u8 *)&row[16], 0) == 0) {
    }
    if (D_8008D924 == NULL) {
        D_8008D924 = CdSyncCallback(func_8004DA1C);
    }
#ifdef AC_NATIVE
    if (row[chan] & 0x2000) {
        vol = 0x7F;
    } else {
        vol = D_80041BBA;
    }
    D_80041BBD = vol;
    gCdState.playing = 1;
    while (CdControl(0x16, (u8 *)&row[16], 0) == 0) {
    }
#else
    while (CdControl(0x16, (u8 *)&row[16], 0) == 0) {
    }
    if (row[chan] & 0x2000) {
        vol = 0x7F;
    } else {
        vol = D_80041BBA;
    }
    D_80041BBD = vol;
    gCdState.playing = 1;
#endif
}

void func_8004DCBC(void) {
    if (D_80041BC0 == 0) {
        func_8004D948(0);
        return;
    }
    func_8004D974();
}

/* Each frame: when the room (D_801AD668) changes to one with other reverb bits (flags bits 18-23,
   a row of D_80041EC6), sets that reverb (its type only when it differs), keeping it in
   D_80041BC8; then plays the pending sound requests (D_80042A86[4], func_8004D178) and clears
   them. */
void func_8004DCF8(void) {
    RoomInfo *room;
    Reverb *r;
    SndReq *p;
    s32 i;
    s32 type;

    func_8004DCBC();
    room = (RoomInfo *)D_801AD668;
    if (room != (RoomInfo *)D_80041BA0) {
        if (D_80041BA0 != 0) {
            goto check;
        }
    set:
            r = &D_80041EC6[(room->flags >> 18) & 0x3F];
            type = r->type;
            if ((u8)D_80041BC8 != type) {
                SsUtSetReverbType(type);
                func_800228E4();
            }
            SsUtSetReverbDepth(r->depth[0], r->depth[1]);
            SsUtSetReverbFeedback(r->feedback);
            SsUtSetReverbDelay(r->delay);
            SsSetRVol(r->vol[0], r->vol[1]);
            *(Reverb *)&D_80041BC8 = *r;
        goto done;
    check:
        if ((room->flags & 0xFC0000) != (((RoomInfo *)D_80041BA0)->flags & 0xFC0000)) {
            goto set;
        }
    done:
        D_80041BA0 = (s32)room;
    }
    p = D_80042A86;
    i = 4;
    do {
        if (p->id != -1) {
            func_8004D178(p->id, p->unk2, p->unk4, p->unk5, p->unk6);
        }
        p->id = -1;
        p++;
    } while (--i != 0);
}

void func_8004DE88(Sub8007618C *arg0, Sub8004DE88 *arg1) {
    arg1->unk0 = arg0->unk20.unk0;
    arg1->unk2 = arg0->unk28.unk0;
    arg1->unk4 = arg0->unk30.unk0;
}

void func_8004DEAC(Sub8007618C *arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3) {
    u8 temp = arg1;

    arg0->unk2 = temp;
    arg0->unk3 = temp;
    func_800131D0(&arg0->unk20, temp, arg2->unk0);
    func_800131D0(&arg0->unk28, arg0->unk3, arg2->unk2);
    func_800131D0(&arg0->unk30, arg0->unk3, arg2->unk4);
    func_800131D0(&arg0->unk38, arg0->unk3, arg3->unk0);
    func_800131D0(&arg0->unk40, arg0->unk3, arg3->unk2);
    func_800131D0(&arg0->unk48, arg0->unk3, arg3->unk4);
}

void func_8004DF54(Sub8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2) {
    arg0->unk3 = arg0->unk2;
    func_800131D0(&arg0->unk20, arg0->unk3, arg1->unk0);
    func_800131D0(&arg0->unk28, arg0->unk3, arg1->unk2);
    func_800131D0(&arg0->unk30, arg0->unk3, arg1->unk4);
    func_800131D0(&arg0->unk38, arg0->unk3, arg2->unk0);
    func_800131D0(&arg0->unk40, arg0->unk3, arg2->unk2);
    func_800131D0(&arg0->unk48, arg0->unk3, arg2->unk4);
}

/* Starts the channel's first three oscillators toward v over n frames. */
void func_8004DFF8(MotionCh *m, s32 n, SVECTOR *v) {
    m->unk3 = m->unk2 = n;
    func_800131D0((Sub8004EFB8 *)&m->osc[0], n, v->vx);
    func_800131D0((Sub8004EFB8 *)&m->osc[1], n, v->vy);
    func_800131D0((Sub8004EFB8 *)&m->osc[2], n, v->vz);
}

/* The number of steps of v that cover a box w wide and h tall (per axis |size / v|, 0xFFFF along a
   zero component; the least, at most max), with out = v times it; with none (a step already too
   big), out = v with each such axis set to +-its size, and 1. */
s32 func_8004E06C(SVECTOR *v, SVECTOR *out, s32 w, s32 h, s32 max) {
    s32 nx;
    s32 nz;
    s32 ny;
    s32 n;

    if (v->vx == 0) {
        nx = 0xFFFF;
    } else {
        nx = w / v->vx;
        if (nx < 0) {
            nx = -nx;
        }
    }
    nz = 0xFFFF;
    if (v->vz != 0) {
        nz = w / v->vz;
        if (nz < 0) {
            nz = -nz;
        }
    }
    ny = 0xFFFF;
    if (v->vy != 0) {
        ny = h / v->vy;
        if (ny < 0) {
            ny = -ny;
        }
    }
    if (nx < nz) {
        n = nx;
    } else {
        n = nz;
    }
    if (ny < n) {
        n = ny;
    }
    if (n == 0) {
        *out = *v;
        if (nx == 0) {
            if (out->vx > 0) {
                out->vx = w;
            } else if (out->vx < 0) {
                out->vx = -w;
            } else {
                out->vx = 0;
            }
        }
        if (nz == 0) {
            if (out->vz > 0) {
                out->vz = w;
            } else if (out->vz < 0) {
                out->vz = -w;
            } else {
                out->vz = 0;
            }
        }
        if (ny == 0) {
            if (out->vy > 0) {
                out->vy = h;
            } else if (out->vy < 0) {
                out->vy = -h;
            } else {
                out->vy = 0;
            }
        }
        n = 1;
    } else {
        if (max < n) {
            n = max;
        }
        out->vx = v->vx * n;
        out->vy = v->vy * n;
        out->vz = v->vz * n;
    }
    return n;
}

/* A motion channel's root step for this frame, by its mode's key list (the marks after its
   MotionMarks header; bit 15 of their count: a second track follows them, one Vec3s a key): the
   offset to the next key in the play direction, or the part of it this frame covers when it falls
   between keys, held within the channel's limits (unk6 * 4 across, unk8 * 2 up; the frames are
   scaled with it). It is turned by rot (y mirrored) into out at a quarter; the second track's
   step goes to out2 and the second track's base is reset from base. Returns the frames it spans,
   at least 1. */
s32 func_8004E22C(Sub8007618C *arg0, Sub8004DE88 *rot, Sub8004DE88 *base, Sub8004DE88 *out, Sub8004DE88 *out2) {
    SVECTOR d;
    SVECTOR d2;
    SVECTOR r;
    MATRIX mat;
    SVECTOR save;
    MotionClip *c;
    u16 *p;
    MotionMark *k;
    MotionMark *kp;
    Vec3s *tr;
    Vec3s *q;
    s32 n;
    s32 two;
    s32 t;
    s32 i;
    s32 prev;
    s32 lim;
    s32 limy;
    s32 clamped;
    s32 l0;

    c = ((MotionCh *)arg0)->clip;
    p = (u16 *)((u8 *)c + (c->anims[((MotionCh *)arg0)->mode] + 0xC));
    n = p[3];
    k = (MotionMark *)(p + 4);
    two = n & 0x8000;
    n &= 0x7FFF;
    tr = (Vec3s *)(k + n);
    if (((MotionCh *)arg0)->val >= 0) {
        if (((MotionCh *)arg0)->frame == 0) {
            d.vx = k->x;
            d.vy = k->y;
            d.vz = k->z;
            if (two) {
                *rot = *base;
                d2.vx = tr->x;
                d2.vy = tr->y;
                d2.vz = tr->z;
            }
            t = k->frame;
            goto turn;
        }
    } else if (((MotionCh *)arg0)->frame == 0) {
        d.vx = k[n - 1].x;
        d.vy = k[n - 1].y;
        d.vz = k[n - 1].z;
        if (two) {
            *rot = *base;
            q = tr + n - 1;
            d2.vx = q->x;
            d2.vy = q->y;
            d2.vz = q->z;
        }
        kp = (MotionMark *)tr - 2;
        goto delta;
    } else if (k->frame >= ((MotionCh *)arg0)->frame) {
        d.vx = -k->x;
        d.vy = -k->y;
        d.vz = -k->z;
        if (two) {
            d2.vx = -tr->x;
            d2.vy = -tr->y;
            d2.vz = -tr->z;
        }
        t = -k->frame;
        goto turn;
    }
    kp = k;
    for (i = 0; i < n; kp++, i++) {
        if (kp->frame >= ((MotionCh *)arg0)->frame) {
            if (((MotionCh *)arg0)->frame == kp->frame) {
                t = ((MotionCh *)arg0)->frame;
                d.vx = kp->x;
                d.vy = kp->y;
                d.vz = kp->z;
                if (two) {
                    q = &tr[i];
                    d2.vx = q->x;
                    d2.vy = q->y;
                    d2.vz = q->z;
                }
                goto next;
            }
            if (i >= n - 1) {
                kp--;
            }
            t = ((MotionCh *)arg0)->frame;
            prev = kp->frame;
            d.vx = kp->x;
            d.vy = kp->y;
            d.vz = kp->z;
            if (two) {
                q = &tr[i];
                d2.vx = q->x;
                d2.vy = q->y;
                d2.vz = q->z;
            }
            if (((MotionCh *)arg0)->val >= 0) {
                kp++;
            } else {
                kp--;
            }
            t = kp->frame - t;
            prev = kp->frame - prev;
            d.vx = kp->x - d.vx;
            d.vy = kp->y - d.vy;
            d.vz = kp->z - d.vz;
            d.vx = d.vx * t / prev;
            d.vy = d.vy * t / prev;
            d.vz = d.vz * t / prev;
            if (two) {
                q = &tr[i];
                d2.vx = q->x - d2.vx;
                d2.vy = q->y - d2.vy;
                d2.vz = q->z - d2.vz;
                d2.vx = d2.vx * t / prev;
                d2.vy = d2.vy * t / prev;
                d2.vz = d2.vz * t / prev;
            }
            save = d;
            lim = ((MotionCh *)arg0)->unk6 * 4;
            limy = ((MotionCh *)arg0)->unk8 * 2;
            clamped = 0;
            if (d.vx > lim) {
                d.vx = lim;
                clamped = 1;
            } else if (d.vx < -lim) {
                d.vx = -lim;
                clamped = 1;
            }
            if (d.vz > lim) {
                d.vz = lim;
                clamped = 1;
            } else if (d.vz < -lim) {
                d.vz = -lim;
                clamped = 1;
            }
            if (d.vy > limy) {
                d.vy = limy;
                clamped = 1;
            } else if (d.vy < -limy) {
                d.vy = -limy;
                clamped = 1;
            }
            if (clamped) {
                l0 = SquareRoot0(save.vx * save.vx + save.vy * save.vy + save.vz * save.vz);
                t = t * SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) / l0;
            }
            goto turn;
        }
    }
next:
    if (((MotionCh *)arg0)->val >= 0) {
        kp++;
    } else {
        kp--;
    }
delta:
    d.vx = kp->x - d.vx;
    d.vy = kp->y - d.vy;
    d.vz = kp->z - d.vz;
    if (two) {
        q = &tr[i];
        d2.vx = q->x - d2.vx;
        d2.vy = q->y - d2.vy;
        d2.vz = q->z - d2.vz;
    }
    t = kp->frame - t;
turn:
    r.vx = rot->unk0;
    r.vy = 0x800 - rot->unk2;
    r.vz = rot->unk4;
    RotMatrixYXZ(&r, &mat);
    ApplyMatrixSV(&mat, &d, (SVECTOR *)out);
    out->unk0 >>= 2;
    out->unk2 >>= 2;
    out->unk4 >>= 2;
    *(SVECTOR *)out2 = d2;
    if (t == 0) {
        t = 1;
    }
    return t;
}

/* Sets the motion channel's mode, step and aux like func_8004EA98, and restarts it: a new mode
   also takes its unk6 / unk8 from the clip; the frame starts at 0, or at the end for a negative
   step; the key list is cleared. */
void func_8004E98C(Sub8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u16 *p;

    if (((MotionCh *)arg0)->mode != arg1) {
        p = (u16 *)((u8 *)((MotionCh *)arg0)->clip + (((MotionCh *)arg0)->clip->anims[arg1] + 0xC));
        ((MotionCh *)arg0)->unk6 = p[0] >> 2;
        ((MotionCh *)arg0)->unk8 = p[1] >> 2;
        ((MotionCh *)arg0)->aux = arg3;
    set:
        ((MotionCh *)arg0)->mode = arg1;
        ((MotionCh *)arg0)->val = arg2;
        if (arg2 >= 0) {
            ((MotionCh *)arg0)->frame = 0;
        } else {
            ((MotionCh *)arg0)->frame = ((MotionAnim *)(((MotionCh *)arg0)->clip->anims[((MotionCh *)arg0)->mode] + (s32)((MotionCh *)arg0)->clip))->nframes - 1;
        }
        ((MotionCh *)arg0)->key = 0;
        ((MotionCh *)arg0)->nkeys = 0;
        return;
    }
    if (((MotionCh *)arg0)->val != arg2) {
        goto set;
    }
}

/* Gives the motion channel a key list of n keys (0xFF: one key, held) and starts at the first. */
void func_8004EA3C(Sub8007618C *arg0, s32 arg1, s32 arg2) {
    MotionKey *dst = ((MotionCh *)arg0)->keys;
    MotionKey *src = (MotionKey *)arg2;

    ((MotionCh *)arg0)->nkeys = arg1;
    ((MotionCh *)arg0)->key = 0;
    if (arg1 == 0xFF) {
        arg1 = 1;
    }
    while (--arg1 != -1) {
        *dst++ = *src++;
    }
}

/*
 * Sets the motion channel's mode and value; a new mode also takes aux. Nothing to do when both are
 * unchanged. (Upstream's prototype names Sub8007618C, so the fields are reached through MotionCh.)
 */
void func_8004EA98(Sub8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (((MotionCh *)arg0)->mode != arg1) {
        ((MotionCh *)arg0)->aux = arg3;
    set:
        ((MotionCh *)arg0)->mode = arg1;
        ((MotionCh *)arg0)->val = arg2;
        return;
    }
    if (((MotionCh *)arg0)->val != arg2) {
        goto set;
    }
}

s32 func_8004EAD0(Sub8007618C *arg0) {
    return arg0->unkA == 0;
}

/* Whether the channel is past the mode's first mark in its direction of play (the first in the
   second half going forward, the first not past the end going back): the frame lies between that
   mark and the one before it. */
s32 func_8004EADC(Sub8007618C *arg0) {
    MotionClip *c = ((MotionCh *)arg0)->clip;
    u16 *p = (u16 *)((u8 *)c + (c->anims[((MotionCh *)arg0)->mode] + 0xC));
    MotionMarks *h = (MotionMarks *)(p + 2);
    s32 n = h->nframes;
    s32 half = (n + 1) >> 1;
    s32 nmarks = h->nmarks;
    s32 f;
    MotionMark *k;
    s32 prev;
    s32 i;

    if (((MotionCh *)arg0)->val > 0) {
        k = h->marks;
        prev = 0;
        for (i = 0; i < nmarks; i++, k++) {
            f = k->frame;
            if (f >= half) {
                return ((MotionCh *)arg0)->frame >= prev && f >= ((MotionCh *)arg0)->frame;
            }
            prev = f;
        }
    } else if (((MotionCh *)arg0)->val < 0) {
        k = h->marks + nmarks - 1;
        prev = n;
        for (i = 0; i < nmarks; i++, k--) {
            f = k->frame;
            if (f <= n) {
                return prev >= ((MotionCh *)arg0)->frame && f <= ((MotionCh *)arg0)->frame;
            }
            prev = f;
        }
    }
    return 0;
}

/* Whether a motion channel has reached the end of its clip in its play direction. */
s32 func_8004EBF8(MotionCh *m) {
    s32 a;

    if (m->val > 0) {
        a = m->clip->anims[m->mode];
        a += (s32)m->clip;
        return m->frame >= ((MotionAnim *)a)->nframes - 1;
    } else {
        return m->frame <= 0;
    }
}

/* Steps the motion channel's frame, wrapping it into [0, the clip's frame count). */
void func_8004EC4C(Sub8007618C *arg0) {
    Sub8004ECA8 *tbl = arg0->unk1C;
    s32 len = ((Elem8004ECA8 *)(tbl->unkC[arg0->unk0] + (s32)tbl))->unk10;

    arg0->unkA += arg0->unkC;
    if (arg0->unkA >= len) {
        arg0->unkA -= len;
    } else if (arg0->unkA < 0) {
        arg0->unkA += len;
    }
}

void func_8004ECA8(Sub8007618C *arg0) {
    s16 step;
    s16 cur;
    s16 cur2;
    Sub8004ECA8 *tbl;

    step = arg0->unkC;
    if (step > 0) {
        tbl = arg0->unk1C;
        cur = arg0->unkA;
        if (cur < ((Elem8004ECA8 *)(tbl->unkC[arg0->unk0] + (s32)tbl))->unk10 - 1) {
            arg0->unkA = cur + step;
        }
    } else {
        cur2 = arg0->unkA;
        if (cur2 > 0) {
            arg0->unkA = cur2 + step;
        }
    }
}

s32 func_8004ED1C(Sub8007618C *arg0) {
    Sub8004ECA8 *tbl;

    if (arg0->unkC > 0) {
        tbl = arg0->unk1C;
        return ((Elem8004ECA8 *)(tbl->unkC[arg0->unk0] + (s32)tbl))->unk10 - 1;
    }
    return 0;
}

/* Advances the channel's clip by a frame; at its end marks the channel done (unk1 = 0xFF) and returns 1. */
s32 func_8004ED5C(Sub8007618C *arg0) {
#define M ((MotionCh *)arg0)
    s32 n;
    s32 t;

    t = ++M->time;
    n = *(u16 *)((u8 *)M->clip + M->clip->lenOff);
    n += M->unk1;
    if ((s16)t >= n) {
        M->unk1 = 0xFF;
        return 1;
    }
    return 0;
#undef M
}

void func_8004EDAC(Sub8007618C *arg0, Sub8004DE88 *arg1) {
    MotionCh *m = (MotionCh *)arg0;
    MotionKey *k;
    s32 v;

    if (m->nkeys == 0) {
        return;
    }
    k = &m->keys[m->key];
    if (m->nkeys == 0xFF) {
        if (k->unk3 < 0x40) {
            u8 *b;

            func_8004CC30(k->unk1, (u8 *)((k->unk0 << 8) + (s32)(b = D_801A5DC0->unk1000)), arg1, k->unk2, 0x1F40, 0x2710, k->unk3);
        } else {
            u8 *b;

            v = k->unk3 - 0x40;
            func_8004CC30(k->unk1, (u8 *)((k->unk0 << 8) + (s32)(b = D_801A5DC0->unk1000)), arg1, k->unk2, v * 250, (v * 625) >> 1, 0);
        }
        return;
    }
    if (m->frame == k->unk0) {
        if (k->unk3 < 0x40) {
            func_8004CE44(k->unk1, arg1, k->unk2, k->unk3);
        } else {
            v = k->unk3 - 0x40;
            func_8004CC30(k->unk1, NULL, arg1, k->unk2, v * 250, (v * 625) >> 1, 0);
        }
        if (++m->key >= m->nkeys) {
            m->key = 0;
        }
    }
}

/* Ticks the oscillator: base + a while its timer is positive; when it runs out, base + b and the
   timer reloads by arg2. (Upstream's prototype said s16 / u8; retail neither extends nor masks.) */
s32 func_8004EF74(Sub8004EFB8 *arg0, s32 arg1, s32 arg2) {
    Osc *o = (Osc *)arg0;
    s32 r;

    o->timer -= o->step;
    if ((s16)o->timer <= 0) {
        o->timer += arg2;
        r = arg1 + o->b;
    } else {
        r = arg1 + o->a;
    }
    return r;
}

s32 func_8004EFB8(Sub8007618C *arg0, Sub8004DE88 *arg1) {
    arg1->unk0 = func_8004EF74(&arg0->unk20, arg1->unk0, arg0->unk3);
    arg1->unk2 = func_8004EF74(&arg0->unk28, arg1->unk2, arg0->unk3);
    arg1->unk4 = func_8004EF74(&arg0->unk30, arg1->unk4, arg0->unk3);
#ifdef AC_NATIVE
    return 0;
#endif
}

s32 func_8004F024(Sub8007618C *arg0, Sub8004DE88 *arg1) {
    u8 n;

    func_8004EDAC(arg0, arg1);
    func_8004EC4C(arg0);
    func_8004EFB8(arg0, arg1);
    n = arg0->unk2 - 1;
    arg0->unk2 = n;
    return n & 0xFF;
}

s32 func_8004F080(Sub8007618C *arg0, Sub8004DE88 *arg1) {
    u8 n;

    func_8004ECA8(arg0);
    func_8004EFB8(arg0, arg1);
    n = arg0->unk2 - 1;
    arg0->unk2 = n;
    return n & 0xFF;
}

s32 func_8004F0D4(Sub8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2) {
    func_8004EC4C(arg0);
    arg1->unk0 = func_8004EF74(&arg0->unk20, arg1->unk0, arg0->unk3);
    arg1->unk2 = func_8004EF74(&arg0->unk28, arg1->unk2, arg0->unk3);
    arg1->unk4 = func_8004EF74(&arg0->unk30, arg1->unk4, arg0->unk3);
    arg2->unk0 = func_8004EF74(&arg0->unk38, arg2->unk0, arg0->unk3);
    arg2->unk2 = func_8004EF74(&arg0->unk40, arg2->unk2, arg0->unk3);
    arg2->unk4 = func_8004EF74(&arg0->unk48, arg2->unk4, arg0->unk3);
    return --arg0->unk2;
}

void func_8004F1A0(void) {
}

/* Loads the player's model into slot's model (0x80 up): its file, named from the build's number at 0x27B
   ("P0\PA00.T": over 20, tens, units), then each part it wears (0x27D-0x284, 0xFF: none), into the
   heap at D_8019F520. Parts of the fourth kind 8-15 leave out the sixth. */
void func_8004F1A8(s32 slot) {
    s32 saved;
    s32 model;
    s32 base;

    D_8008D929[0] = gPlayer.unk27B / 20 + '0';
    D_8008D929[4] = gPlayer.unk27B / 10 + '0';
    D_8008D929[5] = gPlayer.unk27B % 10 + '0';
    saved = D_8004A394;
    func_80016678(0, &D_8008D929[-1]);
    func_800165E4(0, 1, (u32 *)*D_8019F520);
    func_80073AD8((BlockSlot *)&D_8019F538[slot], (s32 *)*D_8019F520, slot);
    model = slot + 0x80;
    *D_8019F520 += func_8005360C(*D_8019F520, 0, 0, model);
    base = slot * 16;
    if (gPlayer.unk27D[0] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[0] + 2, model, base + 0xE0);
    }
    if (gPlayer.unk27D[1] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[1] + 0xA, model, base + 0xE1);
    }
    if (gPlayer.unk27D[2] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[2] + 0x2C, model, base + 0xE2);
    }
    if (gPlayer.unk27D[3] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[3] + 0x58, model, base + 0xE3);
    }
    if (gPlayer.unk27D[4] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[4] + 0x3C, model, base + 0xE4);
    }
    if (!(gPlayer.unk27D[3] >= 8 && gPlayer.unk27D[3] < 0x10) && gPlayer.unk27D[5] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[5] + 0x46, model, base + 0xE5);
    }
    if (gPlayer.unk27D[6] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[6] + 0x6C, model, base + 0xE6);
    }
    if (gPlayer.unk27D[7] != 0xFF) {
        *D_8019F520 += func_800537FC(*D_8019F520, 0, gPlayer.unk27D[7] + 0x8E, model, base + 0xE7);
    }
    *(s32 *)((u8 *)D_801A5F34[model] + D_801A5F34[model]->unk8 + 4) |= 1;
    D_8004A394 = saved;
}

/* Loads a mission: the arena's file, split by size-prefixed blocks into the map's tables, lights, models and motions (one
   of three sets by the mission's difficulty, unk27C), then the player's build and actor. */
void func_8004F508(void) {
    s32 *q;
    s32 *p;
    u8 *r;
    u8 *m;
    s32 *b;
    u32 n;
    u8 * __ptr32 *h;
    u8 *a;

    q = (s32 *)D_800B17C8;
    D_8019F51C = (Sub80078CFC *)D_801C4B40;
    D_8019F52E.vx = 0x80;
    D_8019F528 = 0;
    D_8019F52A = 0;
    D_8019F524 = 0;
    D_8019F52E.vy = 0;
    D_8019F52E.vz = 0x40;
    gHeapTop = (u8 *)q;
    D_8019F518 = gPlayer.unk258;
    func_800165E4(1, 0x64, q);
    func_80011FD8(q);
    func_800165E4(1, D_8019F518, q);
    func_80011FD8(q);
    p = (s32 *)gHeapTop;
    func_800165E4(2, 0xC8, p);
    func_80053848(0x28, p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    gHeapTop = (u8 *)(p + 1);
    r = (u8 *)(p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_8004C7A8(0, (u32 *)r, (u8 *)(p + 1));
    gHeapTop = (u8 *)p;
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80015508(D_80041EC6, p + 1, (u32)*p >> 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    switch (D_8004121C) {
    case 0:
        func_800154D8((u8 *)&D_801ED850, (u8 *)(p + 1), (u32)*p >> 2);
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        break;
    case 1:
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800154D8((u8 *)&D_801ED850, (u8 *)(p + 1), (u32)*p >> 2);
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        break;
    case 2:
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
        func_800154D8((u8 *)&D_801ED850, (u8 *)(p + 1), (u32)*p >> 2);
        p = (s32 *)((u8 *)p + (*p + 4));
        break;
    }
    func_800154D8((u8 *)D_800B1248, (u8 *)(p + 1), (u32)*p >> 2);
    func_80056958();
    func_80056A54();
    m = &D_8019F518;
    func_800165E4(2, *m * 2, D_801C4B40);
#ifdef AC_NATIVE
    Ac1_RelocateMission(*m);
#endif
    p = (s32 *)gHeapTop;
    func_800165E4(2, (*m * 2) | 1, p);
    func_80053848(0x104, p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80053848(0x80, p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80053848(0xA0, p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80057994(0, (void *)(p + 1));
    p = (s32 *)((u8 *)p + (*p + 4));
    D_801D0B64 = p + 1;
    p = (s32 *)((u8 *)p + (*p + 4));
    gHeapTop = (u8 *)func_8004C854(p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_800154D8((u8 *)D_80091228, (u8 *)(p + 1), (u32)*p >> 2);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_8006D9DC();
    func_80071E14((u8 *)(p + 1), *p);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_8007334C(p + 1);
    p = (s32 *)((u8 *)p + (*p + 4));
    func_800731E8((u16 *)(p + 1));
#ifdef AC_NATIVE
    {
        s_coll_log_count = 0;
        memset(s_actor_spawn_y, 0, sizeof(s_actor_spawn_y));
        memset(s_actor_spawn_seen, 0, sizeof(s_actor_spawn_seen));
        s_pad_log_count = 0;
        s_prev_pad_raw = 0;
        s_prev_pad_tr = 0;
        if (Host_DiagCollision()) {
            s32 grid_nz[3] = { 0, 0, 0 };
            s32 ax, wi, logged = 0;
            for (ax = 0; ax < 3; ax++) {
                const u32 *row = (const u32 *)D_801EA790[ax];
                for (wi = 0; wi < 0x400; wi++) {
                    if (row[wi] != 0) {
                        grid_nz[ax]++;
                    }
                }
            }
            Host_Log("[coll] mission=0x%02X diff=%d areas=%d mask_words=%d wshift=%d map_objs=%d grid_nz=(%d,%d,%d) ram=%p scratch=%p D_80091228=%p D_801D0B68=%p\n",
                     (unsigned)D_8019F518, (int)D_8004121C, (int)D_801E8B6C, (int)D_801E8B70,
                     (int)D_801A5DC8, (int)(s16)D_8019F508,
                     grid_nz[0], grid_nz[1], grid_nz[2],
                     (void *)Ps1_Ram, (void *)Ac1_Scratchpad,
                     (void *)D_80091228, (void *)D_801D0B68);
            for (wi = 0; wi < (s32)D_801E8B6C && logged < 4; wi++) {
                const Area *ar = &((const Area *)D_801D0B68)[wi];
                if (ar->unk6 != -1 && ar->tmd != -1) {
                    const CollMesh *cm = &((const CollMesh *)D_80091228)[ar->tmd];
                    u32 npolys = cm->polys ? *(const u16 *)cm->polys : 0u;
                    Host_Log("[coll] area[%d] tmd=%d flags=0x%X org=(%d,%d,%d) rot=%d box=(%d,%d,%d)..(%d,%d,%d) verts=%p polys=%p npolys=%u\n",
                             wi, (int)ar->tmd, (unsigned)ar->flags,
                             (int)ar->unk10, (int)ar->unk12, (int)ar->unk14, (int)ar->unk16,
                             (int)ar->unk18, (int)ar->unk1A, (int)ar->unk1C,
                             (int)ar->unk20, (int)ar->unk22, (int)ar->unk24,
                             (void *)cm->verts, (void *)cm->polys, (unsigned)npolys);
                    logged++;
                }
            }
        }
        if (Host_DiagInput()) {
            Host_Log("[ac1] gPlayer keymap=290:%04X,292:%04X,294:%04X,296:%04X,298:%04X,29A:%04X,29C:%04X,29E:%04X,2A0:%04X,2A2:%04X,2A4:%04X,2A6:%04X lock=0x%X\n",
                     (unsigned)gPlayer.unk290, (unsigned)gPlayer.unk292,
                     (unsigned)gPlayer.unk294, (unsigned)gPlayer.unk296,
                     (unsigned)gPlayer.unk298, (unsigned)gPlayer.unk29A,
                     (unsigned)gPlayer.unk29C, (unsigned)gPlayer.unk29E,
                     (unsigned)gPlayer.unk2A0, (unsigned)gPlayer.unk2A2,
                     (unsigned)gPlayer.unk2A4, (unsigned)gPlayer.unk2A6,
                     (unsigned)D_8019F524);
        }
    }
#endif
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80056AD0((u8 *)(p + 1));
    p = (s32 *)((u8 *)p + (*p + 4));
    func_800739AC((void *)(p + 1));
    p = (s32 *)((u8 *)p + (*p + 4));
    func_80073B74((u16 *)(p + 1));
    p = (s32 *)((u8 *)p + (*p + 4));
    switch (D_8004121C) {
    case 2:
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
    case 1:
        p = (s32 *)((u8 *)p + (*p + 4));
        p = (s32 *)((u8 *)p + (*p + 4));
    case 0:
        b = p + 1;
        n = *p;
        break;
    }
    p = (s32 *)((u8 *)p + (*p + 4));
    n >>= 2;
    if (*p != 0) {
        h = (u8 * __ptr32 *)&gHeapTop;
        func_800154D8(*h, (u8 *)b, n);
        func_8004C7A8(2, (u32 *)*h, (u8 *)(p + 1));
        *h += n << 2;
    }
    ((void (* __ptr32 *)(void))D_8019F51C)[5]();
    D_8019F52C = 0;
    func_8004F1A8(0);
    a = (u8 *)D_801A26B8;
    func_80078B14((Obj80078CFC *)a, a - 0x2C00);
    func_8007EAE8((Actor *)a);
}

/* The part of a segment inside a circle (radius squared r2), in the plane: solved along the longer\n   axis as a line through its slope m (6.6 fixed point), the crossings clamped to the segment's ends.\n   The ends go to ox0, oz0, ox1, oz1; 0 when the line misses the circle or the segment is a point. */
s32 func_8004FA44(s32 x0, s32 z0, s32 x1, s32 z1, s32 r2, s32 *ox0, s32 *oz0, s32 *ox1, s32 *oz1) {
    s32 dx;
    s32 dz;
    s32 adx;
    s32 adz;
    s32 m;
    s32 c;
    s32 a2;
    s32 b2;
    s32 d;
    s32 s;
    s32 t;
    s32 rx0;
    s32 rz0;
    s32 rx1;
    s32 rz1;

    dx = x1 - x0;
    adx = abs(dx);
    dz = z1 - z0;
    adz = abs(dz);
    if (adz < adx) {
    xmajor:
        m = (dz << 6) / dx;
        c = ((-m * x0) >> 6) + z0;
        a2 = m * m + 0x1000;
        b2 = (m * c) << 1;
        t = c * c - r2;
        d = (b2 >> 6) * (b2 >> 6) - (a2 >> 4) * (t >> 6);
        if (d < 0) {
            return 0;
        }
        s = SquareRoot0(d) << 6;
        rx0 = ((-b2 + s) << 5) / a2;
        rx1 = ((-b2 - s) << 5) / a2;
        if (dx < 0) {
            t = x0;
            x0 = x1;
            x1 = t;
            t = z0;
            z0 = z1;
            z1 = t;
        }
        if (rx0 < x0) {
            rx0 = x0;
            rz0 = z0;
        } else if (x1 < rx0) {
            rx0 = x1;
            rz0 = z1;
        } else {
            rz0 = ((m * rx0) >> 6) + c;
        }
        if (rx1 < x0) {
            rx1 = x0;
            rz1 = z0;
        } else if (x1 < rx1) {
            rx1 = x1;
            rz1 = z1;
        } else {
            rz1 = ((m * rx1) >> 6) + c;
        }
    } else if (adx < adz) {
        m = (dx << 6) / dz;
        c = ((-m * z0) >> 6) + x0;
        a2 = m * m + 0x1000;
        b2 = (m * c) << 1;
        t = c * c - r2;
        d = (b2 >> 6) * (b2 >> 6) - (a2 >> 4) * (t >> 6);
        if (d < 0) {
            return 0;
        }
        s = SquareRoot0(d) << 6;
        rz0 = ((-b2 + s) << 5) / a2;
        rz1 = ((-b2 - s) << 5) / a2;
        if (dz < 0) {
            t = z0;
            z0 = z1;
            z1 = t;
            t = x0;
            x0 = x1;
            x1 = t;
        }
        if (rz0 < z0) {
            rx0 = x0;
            rz0 = z0;
        } else if (z1 < rz0) {
            rx0 = x1;
            rz0 = z1;
        } else {
            rx0 = ((m * rz0) >> 6) + c;
        }
        if (rz1 < z0) {
            rx1 = x0;
            rz1 = z0;
        } else if (z1 < rz1) {
            rx1 = x1;
            rz1 = z1;
        } else {
            rx1 = ((m * rz1) >> 6) + c;
        }
    } else {
        if (dx != 0) {
            goto xmajor;
        }
        return 0;
    }
    *ox0 = rx0;
    *oz0 = rz0;
    *ox1 = rx1;
    *oz1 = rz1;
    return 1;
}

/* func_800501DC with the given extra arguments on every live third projectile, except those fired by
   the player. */
void func_8004FD9C(s32 a, s32 b) {
    s32 m = (s32)D_801A26B8 & 0x7FFFFFFF;
    EffHead *e = (EffHead *)D_801AEB3C;
    s32 i = 0x100;

    do {
        if (e->pos.pad == 0 && e->tick == func_80084314 && e->life > 0 && (e->unk8 & 0x7FFFFFFF) != m) {
            func_800501DC(e, &D_8008D934, &D_8008D934, &D_8008D934, a, b);
        }
        e = (EffHead *)((Elem800835A0 *)e + 1);
    } while (--i != 0);
}

void func_8004FEAC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s16 *arg4) {
    u16 *div = &D_80041210;

    arg4[0] = (((-arg1 * arg2 - arg0 * arg3) >> 0xC) * 0x17) / *div;
    arg4[1] = (((arg1 * arg3 - arg0 * arg2) >> 0xC) * 0x17) / *div;
}

/* Draws the radar segment (x0, z0)-(x1, z1), clipped to its circle (radius squared 0x1E4, by
   func_8004FA44), as a LINE_F2 in *col around the radar's centre (0x11A, 0x50), at depth 10.
   Retail sets the length and code twice. */
void func_8004FF48(s32 x0, s32 z0, s32 x1, s32 z1, s32 *col) {
    LineF2 *p;

    if (func_8004FA44(x0, z0, x1, z1, 0x1E4, &x0, &z0, &x1, &z1) != 0) {
        p = (LineF2 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)p + sizeof(LineF2);
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        *(u32 *)&p->r0 = *col;
        p->x0 = x0 + 0x11A;
        p->y0 = z0 + 0x50;
        p->x1 = x1 + 0x11A;
        p->y1 = z1 + 0x50;
        setlen(p, 3);
        setcode(p, 0x40);
        setlen(p, 3);
        setcode(p, 0x40);
        addPrim(gRenderGlobal.ot + 10, p);
    }
}

/* Draws a box on the radar: its corners relative to the player, turned by the radar's angle, joined in *col. */
void func_80050088(SVECTOR *box, s32 *col, s32 sn, s32 cs) {
    SVECTOR c[4];
    s32 x0;
    s32 z0;
    s32 x1;
    s32 z1;

    x0 = D_801A26C0 - box[0].vx;
    x1 = D_801A26C0 - box[1].vx;
    z0 = D_801A26C4 - box[0].vz;
    z1 = D_801A26C4 - box[1].vz;
    func_8004FEAC(x0, z0, sn, cs, &c[0].vx);
    func_8004FEAC(x1, z0, sn, cs, &c[1].vx);
    func_8004FEAC(x1, z1, sn, cs, &c[2].vx);
    func_8004FEAC(x0, z1, sn, cs, &c[3].vx);
    func_8004FF48(c[0].vx, c[0].vy, c[1].vx, c[1].vy, col);
    func_8004FF48(c[1].vx, c[1].vy, c[2].vx, c[2].vy, col);
    func_8004FF48(c[2].vx, c[2].vy, c[3].vx, c[3].vy, col);
    func_8004FF48(c[3].vx, c[3].vy, c[0].vx, c[0].vy, col);
}

/* A radar dot for a thing within the radar's range: a small triangle (LINE_F3) in the colour between base and up or
   down by how far above or below the player it is, pointing that way. */
void func_800501DC(SVECTOR *pos, u8 *up, u8 *base, u8 *down, s32 sn, s32 cs) {
    s32 dx;
    s32 dz;
    s32 y;
    LineF3 *p;
    s32 unused[2];

    dx = D_801A26C0 - pos->vx;
    if (dx > D_80041210 || dx < -D_80041210) {
        return;
    }
    dz = D_801A26C4 - pos->vz;
    if (dz > D_80041210 || dz < -D_80041210) {
        return;
    }
    if (dx * dx + dz * dz > D_800411A4) {
        return;
    }
    p = (LineF3 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)p + sizeof(LineF3);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    y = D_801A26C2 - pos->vy;
    func_8004FEAC(dx, dz, sn, cs, &p->x0);
    if (y >= 0) {
        if (y > 0x1000) {
            y = 0x1000;
        }
        LoadAverageCol(base, up, 0x1000 - y, y, &p->r0);
        p->x0 += 0x11A;
        p->y0 += 0x4F;
        p->x1 = p->x0 - 1;
        p->y1 = p->y0 + 1;
        p->x2 = p->x0 + 1;
        p->y2 = p->y0 + 1;
    } else {
        y = -y;
        if (y > 0x1000) {
            y = 0x1000;
        }
        LoadAverageCol(base, down, 0x1000 - y, y, &p->r0);
        p->x0 += 0x11A;
        p->y0 += 0x51;
        p->x1 = p->x0 - 1;
        p->y1 = p->y0 - 1;
        p->x2 = p->x0 + 1;
        p->y2 = p->y0 - 1;
    }
    setlen(p, 5);
    setcode(p, 0x48);
    p->pad = 0x55555555;
    addPrim(gRenderGlobal.ot + 10, p);
}

INCLUDE_RODATA("asm/USA/fdat202/nonmatchings/fdat202", D_8004ADA0);

/* The status display, each part from its own frame of the mission's opening: the energy bar and its warnings, hit points, the
   mission timer, the flashes of what hit the player, the lock warning, low hit points, overheating, the radar with every actor on
   it, the weapon rows and the compass. */
void func_80050468(void) {
    char hp[16];
    char tb[16];
    char buf[16];
    Sub8007BA2C pts[5];
    s32 e;
    s32 t;
    s32 low;
    s32 k;
    s32 sn;
    s32 cs;
    s32 w;

    low = 0;
    if (((MissionState *)&D_8019F518)->time >= 6) {
        func_80060B54(&D_8008D980, &D_8008D974, 0, D_8008DA1C, 0xA, 0);
        func_80051150(8, 0x26, 0xA, 0x38, 0, "ENERGY");
        e = 157 - gPlayer.unk1E * 157 / gPlayer.unk264;
        t = 157 - gPlayer.unk26A * 157 / gPlayer.unk264;
        if (e != 0) {
            func_8005E7D8(8, 0x2F, 0xF, e + 0x2F, (CVECTOR *)&D_8008D984, 0xA, 2);
        }
        if (e != 157) {
            if (gPlayer.unk20 & 1) {
                func_8005E7D8(8, e + 0x2F, 0xF, 0xCC, (CVECTOR *)&D_8008DA1C[10], 0xA, -1);
            } else {
                if (e < t) {
                    s32 u = t + 0x2F;

                    func_8005E7D8(8, e + 0x2F, 0xF, u, (CVECTOR *)&D_8008DA1C[9], 0xA, -1);
                    func_8005E7D8(8, u, 0xF, 0xCC, (CVECTOR *)&D_8008DA1C[10], 0xA, -1);
#ifdef AC_NATIVE
                    if (!g_fdat202_subframe) {
                        gPlayer.unk246 = 0;
                    }
#else
                    gPlayer.unk246 = 0;
#endif
                } else {
#ifdef AC_NATIVE
                    if (!g_fdat202_subframe && gPlayer.unk248 < e) {
                        gPlayer.unk246 -= e - t;
                        if (gPlayer.unk246 <= 0) {
                            func_8004CFC8(0x29, 0x64);
                            gPlayer.unk246 = (157 - t) * 2;
                        }
                    }
#else
                    if (gPlayer.unk248 < e) {
                        gPlayer.unk246 -= e - t;
                        if (gPlayer.unk246 <= 0) {
                            func_8004CFC8(0x29, 0x64);
                            gPlayer.unk246 = (157 - t) * 2;
                        }
                    }
#endif
                    func_8005E7D8(8, e + 0x2F, 0xF, 0xCC, (CVECTOR *)&D_8008DA1C[10], 0xA, -1);
                }
#ifdef AC_NATIVE
                if (!g_fdat202_subframe) {
                    gPlayer.unk248 = e;
                }
#else
                gPlayer.unk248 = e;
#endif
            }
        }
    }
    if (((MissionState *)&D_8019F518)->time >= 0xB) {
        s32 h = ((Actor *)D_801A26B8)->hp;

        if (h * 10 <= ((Actor *)D_801A26B8)->unk162) {
            low = 1;
        }
        w = (h + 3) >> 2;
        func_80012670((u8 *)hp, w, 4);
        func_80051150(0x20, 0x16, 0xA, 0xDC, low, hp);
    }
    if (((MissionState *)&D_8019F518)->time >= 0x10 && ((MissionState *)&D_8019F518)->hold != 0) {
        s32 v;
        s32 m;

        func_80051150(0xEE, 0x10, 0xA, 0x38, 0, "MISSION TIMER");
        v = ((MissionState *)&D_8019F518)->hold * 100 / 22;
        m = v / 6000;
        func_80012670((u8 *)tb, m, 2);
        func_80012670((u8 *)tb + 3, v - m * 6000, 4);
        tb[8] = 0;
        tb[7] = tb[6];
        tb[6] = tb[5];
        tb[5] = 0;
        tb[2] = 'A';
        func_80051150(0xE0, 0x18, 0xA, 0xDC, 0, tb);
        func_80051150(0x128, 0x28, 0xA, 0x80, 0, tb + 6);
    }
    {
        s16 *f = &gPlayer.unk24E;

        if (*f != 0) {
            if ((*f >> 2) & 3) {
                func_80060B54(&D_8008D994, &D_8008D988, 0, D_8008DA1C, 0xA, 2);
            }
#ifdef AC_NATIVE
            if (!g_fdat202_subframe) {
                (*f)--;
            }
#else
            (*f)--;
#endif
        }
    }
    {
        s16 *f = &gPlayer.unk250;

        if (*f != 0) {
            if ((*f >> 2) & 3) {
                func_80060B54(&D_8008D9A4, &D_8008D998, 0, &D_8008DA1C[1], 0xA, 2);
            }
#ifdef AC_NATIVE
            if (!g_fdat202_subframe) {
                (*f)--;
            }
#else
            (*f)--;
#endif
        }
    }
    {
        u16 *w = (u16 *)gPlayer.unk10;

        if ((*w & 3) == 1) {
            s16 *b = &gPlayer.unk24A;

            if (*b >= gPlayer.unk24C) {
                func_80060B54(&D_8008D9B4, &D_8008D9A8, 0, &D_8008DA1C[1], 0xA, 2);
            }
#ifdef AC_NATIVE
            if (!g_fdat202_subframe && --gPlayer.unk24A == -1) {
#else
            if (--gPlayer.unk24A == -1) {
#endif
                s32 x;
                s32 z;
                s32 d;
                s32 m;

                func_8004CFC8(8, 0x5A);
                {
                    s32 q = gPlayer.unk226[2].vx;

                    x = ((Actor *)D_801A26B8)->unk8.vx;
                    m = q - x;
                    if (m < 0) {
                        m = x - q;
                    }
                    q = gPlayer.unk226[2].vz;
                    z = ((Actor *)D_801A26B8)->unk8.vz;
                    d = q - z;
                    if (d < 0) {
                        d = z - q;
                    }
                    if (d < m) {
                        m = d;
                    }
                    q = gPlayer.unk226[3].vx;
                    d = q - x;
                    if (d < 0) {
                        d = x - q;
                    }
                    if (d < m) {
                        m = d;
                    }
                    q = gPlayer.unk226[3].vz;
                    d = q - z;
                    if (d < 0) {
                        d = z - q;
                    }
                    if (d < m) {
                        m = d;
                    }
                }
                m >>= 8;
                if (m < 3) {
                    m = 3;
                }
                b[0] = m;
                b++;
                *b = (m >> 1) - (m >> 3);
            }
        } else {
#ifdef AC_NATIVE
            if (!g_fdat202_subframe) {
                gPlayer.unk24C = 0;
                gPlayer.unk24A = 0;
            }
#else
            gPlayer.unk24C = 0;
            gPlayer.unk24A = 0;
#endif
        }
    }
    if (low) {
        k = gRenderGlobal.frame & 7;
        if (k == 0) {
#ifdef AC_NATIVE
            if (!g_fdat202_subframe) {
                func_8004CFC8(9, 0x5A);
            }
#else
            func_8004CFC8(9, 0x5A);
#endif
        }
        if (k < 5) {
            func_80060B54(&D_8008D9C4, &D_8008D9B8, 0, &D_8008DA1C[1], 0xA, 2);
        }
    }
    if (gPlayer.unk20 & 1) {
        k = (gRenderGlobal.frame + 3) & 7;
        if (k < 5) {
            func_80060B54(&D_8008D9D4, &D_8008D9C8, 0, &D_8008DA1C[1], 0xA, 2);
            if (k == 0) {
#ifdef AC_NATIVE
                if (!g_fdat202_subframe) {
                    func_8004CFC8(0x28, 0x5A);
                }
#else
                func_8004CFC8(0x28, 0x5A);
#endif
            }
        }
    }
    if (((MissionState *)&D_8019F518)->time >= 0x15) {
        u16 *lk;

        sn = rsin(((Actor *)D_801A26B8)->unk10.vy);
        cs = rcos(((Actor *)D_801A26B8)->unk10.vy);
        lk = &gPlayer.unk270;
        if (*lk != 0) {
            s32 h = 80000 / *lk;
            s32 x0 = 0x11A - h;
            s32 y0 = 0x4F - h;
            s32 x1 = h + 0x11B;
            s32 y1 = h + 0x4F;
            Actor *a;
            s32 i;

            pts[0].unk0 = x0;
            pts[0].unk2 = y0;
            pts[1].unk0 = x1;
            pts[1].unk2 = y0;
            pts[2].unk0 = x1;
            pts[2].unk2 = y1;
            pts[3].unk0 = x0;
            pts[3].unk2 = y1;
            pts[4] = pts[0];
            func_800610A4(pts, D_8008D9EC, 4, 3, 0);
            func_80060B54(&D_8008D9D8, &D_8008D938[gPlayer.unk277[2]], 0, &D_8008D9DC, 0xF, 2);
            a = (Actor *)D_801A26B8 + 1;
            for (i = 0xF; i != 0; i--) {
                if (a->rec != NULL && !(a->unk38 & 0x12)) {
                    func_800501DC(&a->unk8, D_8008D9E0, D_8008D9E4, D_8008D9E8, sn, cs);
                }
                a++;
            }
            if (gPlayer.unk277[0] & 1) {
                func_8004FD9C(sn, cs);
            }
            if (*(u16 *)gPlayer.unk10 & 1) {
                func_80050088(&gPlayer.unk226[0], D_8008D9F0, sn, cs);
                func_80050088(&gPlayer.unk226[2], D_8008D9F4, sn, cs);
            }
        } else {
            func_80060B54(&D_8008D9D8, &D_8008D968, 0, &D_8008D9DC, 0xF, 2);
            if (*(u16 *)gPlayer.unk10 & 1) {
                *lk = 5000;
                func_80050088(&gPlayer.unk226[0], D_8008D9F8, sn, cs);
                func_80050088(&gPlayer.unk226[2], D_8008D9FC, sn, cs);
                *lk = 0;
            }
        }
    }
    if (((MissionState *)&D_8019F518)->time >= 0x1A) {
        u8 *c = &gPlayer.unk2D8;

        if (*c != 0) {
            PlayerRow *r = &gPlayer.rows[gPlayer.unk19];
            s32 col;
            s32 y;
            s32 n;
            s32 j;

            col = 8;
            if (r->unk10 == 0) {
                col = 1;
            }
            func_80051150(0xD6, 0x70, 0xA, 0x80, col, (char *)r->unk20 + 0xA);
            w = func_800125D0(buf, r->unk10);
            y = 0x82;
            buf[w] = '/';
            buf[w + 1] = 0;
            func_80051150((4 - w) * 6 + 0x100, 0x78, 0xA, 0x80, col, buf);
            {
                s32 v = 4 - func_800125D0(buf, r->unkE);

                r++;
                func_80051150(v * 6 + 0x11E, 0x78, 0xA, 0x80, col, buf);
            }
            j = gPlayer.unk19 + 1;
            n = *c;
            n--;
            for (; n > 0; n--) {
                if (j >= *c) {
                    r = (PlayerRow *)(c + 2);
                    j = 0;
                }
                col = r->unk10 == 0;
                func_80051150(0xE2, y, 0xA, 0x38, col, (char *)r->unk20 + 0xA);
                {
                    s32 u = func_800125D0(buf, r->unk10) * 4;

                    r++;
                    func_80051150(0x136 - u, y, 0xA, 0x38, col, buf);
                }
                y += 8;
                j++;
            }
        }
    }
    if (((MissionState *)&D_8019F518)->time >= 0x1F) {
        u8 *c;
        s32 d;

        func_8005E7D8(0x60, 0x10, 0xE0, 0x1E, (CVECTOR *)&D_8008DA00, 0xA, 2);
#ifdef AC_NATIVE
        if (!g_fdat202_subframe && !g_fdat202_compass_preupdated) {
            D_800908D0 = func_800132CC(D_800908D0, ((Actor *)D_801A26B8)->unk10.vy, 0x20);
        }
#else
        D_800908D0 = func_800132CC(D_800908D0, ((Actor *)D_801A26B8)->unk10.vy, 0x20);
#endif
        c = &D_8008DA04.u;
        d = ((0x400 - D_800908D0) & 0xFFF) >> 4;
        *c = d;
        if (d < 0x81) {
            D_8008DA04.w = 0x7F;
            func_80060B54(&D_8008DA10, (SprTex *)(c - 4), 0, D_8008DA1C, 0xA, 0);
        } else {
            SprTex *s = (SprTex *)(c - 4);
            s32 *rgb = D_8008DA1C;

            D_8008DA04.w = ~d;
            func_80060B54(&D_8008DA10, s, 0, rgb, 0xA, 0);
            *c = 0;
            D_8008DA14.vx = D_8008DA04.w + 0x60;
            D_8008DA04.w = d & 0x7F;
            func_80060B54(&D_8008DA14, s, 0, rgb, 0xA, 0);
        }
    } else {
#ifdef AC_NATIVE
        if (!g_fdat202_subframe && !g_fdat202_compass_preupdated) {
            D_800908D0 = ((Actor *)D_801A26B8)->unk10.vy;
        }
#else
        D_800908D0 = ((Actor *)D_801A26B8)->unk10.vy;
#endif
    }
}

void func_80051148(void) {
}

/* Draws str at (x, y) in the HUD font (glyphs from D_8008ED68 from row font, each a POLY_FT4 at depth
   in colour col of D_8008DA1C); a backslash and a digit switch the colour, a space advances by
   the font's space glyph. Returns the width drawn. */
s32 func_80051150(s32 x, s32 y, s32 depth, s32 font, s32 col, char *str) {
    s32 *rgb;
    s32 w;
    u8 c;
    s32 g;
    POLY_FT4 *p;
    SprTex *e;

    w = 0;
    rgb = &D_8008DA1C[col];
    while ((c = *str++) != 0) {
        if (c == '\\') {
            c = *str++;
            if (c >= '0' && c <= '9') {
                rgb = &D_8008DA1C[c - '0'];
            }
        } else if (c >= '!' && c <= 0x7F) {
            g = D_8008DA3C[c];
            if (g != -1) {
                p = (POLY_FT4 *)D_801A5F24[0]->unk8;
                D_801A5F24[0]->unk8 = (s32)p + sizeof(POLY_FT4);
                if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
                    return w;
                }
                g += font;
                e = &D_8008ED68[g];
                *(u32 *)&p->r0 = *rgb;
                p->clut = e->clut;
                p->tpage = e->tpage;
                p->x0 = x;
                p->y0 = y;
                p->x1 = x + e->w;
                p->y1 = y;
                p->x2 = x;
                p->y2 = y + e->h;
                p->x3 = x + e->w;
                p->y3 = y + e->h;
                p->u0 = e->u;
                p->v0 = e->v;
                p->u1 = e->u + e->w;
                p->v1 = e->v;
                p->u2 = e->u;
                p->v2 = e->v + e->h;
                p->u3 = e->u + e->w;
                p->v3 = e->v + e->h;
                setlen(p, 9);
                setcode(p, 0x2C);
                addPrim(gRenderGlobal.ot + depth, p);
                x += e->w + 1;
                w += e->w + 1;
            }
        } else if (c == ' ') {
            x += D_8008ED68[font + 10].w + 1;
            w += D_8008ED68[font + 10].w + 1;
        }
    }
    return w;
}

/* Draws a list of n sprites at (arg0, arg1) plus each one's offset. */
void func_800513EC(s32 arg0, s32 arg1, s32 arg2, Elem80051CDC *arg3) {
    SVECTOR p;
    SprItem *e = (SprItem *)arg3;
    s32 i = arg2;

    while (--i != -1) {
        p.vx = e->dx + arg0;
        p.vy = e->dy + arg1;
        func_80060B54(&p, &D_8008ED68[e->tex], e->flip, &D_8008DA1C[e->col], 16, 2);
        e++;
    }
}

void func_800514C0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, ...) {
    Sub8007BA2C pts[16];
    Sub8007BA2C *p;
#ifdef AC_NATIVE
    va_list ap;
#else
    s32 *ap;
#endif
    s32 *color;
    s32 n;

#ifdef AC_NATIVE
    va_start(ap, arg3);
    p = pts;
    color = &D_8008DA1C[arg0];
    for (n = arg3; n != -1; n--) {
        p->unk0 = arg1 + va_arg(ap, s32);
        p->unk2 = arg2 + va_arg(ap, s32);
        p++;
    }
    va_end(ap);
#else
    ap = &arg3;
    p = pts;
    color = &D_8008DA1C[arg0];
    for (n = arg3; n != -1; n--) {
        p->unk0 = arg1 + *++ap;
        p->unk2 = arg2 + *++ap;
        p++;
    }
#endif
    func_800610A4(pts, color, arg3, 16, 1);
}

void func_8005154C(SVECTOR *v0, long *sxy) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
}

/* The cockpit's sight. A square bracket a fixed way ahead of the actor, squeezed by two waves; and, when it has a
   target, a beam of three flickering dashes along the line toward it. */
void func_8005156C(PlayerRow *r, Marker *t) {
    SVECTOR ang;
    SVECTOR rel;
    SVECTOR pts[8];
    Sub8005218C scr[9];
    MATRIX m;
    SVECTOR dir;
    SVECTOR rot;
    Actor *a;
    s32 c;
    s32 d;
    s32 i;

    a = (Actor *)D_801A26B8;
    if (r->unkA[2] != 0) {
        rel.vx = a->unk8.vx - gRenderGlobal.view.t[0];
        rel.vy = a->unk8.vy - gRenderGlobal.view.t[1];
        rel.vz = a->unk8.vz - gRenderGlobal.view.t[2];
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)m.t);
        ang.vy = -a->unk10.vy;
        ang.vx = -gPlayer.unk220;
        ang.vz = 0;
        RotMatrixYXZ(&ang, &m);
        MulMatrix2(&gRenderGlobal.view, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        if (r->unkA[2] & 1) {
            c = rsin(r->unk1E) * 4;
            d = rsin(r->unk1C) * 4;
            pts[0].vx = pts[5].vx = -c + 0x200;
            pts[1].vx = pts[4].vx = c - 0x200;
            pts[2].vx = pts[3].vx = c;
            pts[6].vx = pts[7].vx = -c;
            pts[0].vy = pts[1].vy = -d;
            pts[2].vy = pts[7].vy = -d + 0x200;
            pts[3].vy = pts[6].vy = d - 0x200;
            pts[4].vy = pts[5].vy = d;
            pts[0].vz = pts[1].vz = pts[2].vz = pts[3].vz = pts[4].vz = pts[5].vz = pts[6].vz = pts[7].vz = 0x4000;
            func_8005154C(&pts[0], (long *)&scr[0]);
            func_8005154C(&pts[1], (long *)&scr[1]);
            func_8005154C(&pts[2], (long *)&scr[2]);
            func_8005154C(&pts[3], (long *)&scr[3]);
            func_8005154C(&pts[4], (long *)&scr[4]);
            func_8005154C(&pts[5], (long *)&scr[5]);
            func_8005154C(&pts[6], (long *)&scr[6]);
            func_8005154C(&pts[7], (long *)&scr[7]);
            scr[8] = scr[0];
            func_800610A4(scr, D_8008DA44, 8, 0x10, -1);
        }
        if ((r->unkA[2] & 2) && t != NULL) {
            i = (D_80198804 & 3) + 1;
            if (t->target != NULL) {
                ang.vy = -a->unk10.vy;
                ang.vx = 0;
                RotMatrixYXZ(&ang, &m);
                MulMatrix2(&gRenderGlobal.view, &m);
                SetRotMatrix(&m);
                rot.vy = t->rel.vy;
                rot.vx = -t->rel.vx - gPlayer.unk220;
                func_80014774(&rot, &dir);
            } else {
                dir.vx = dir.vy = 0;
                dir.vz = 0x1000;
            }
            pts[0].vx = pts[1].vx = (dir.vx * i) >> 2;
            pts[0].vy = pts[1].vy = (dir.vy * i) >> 2;
            pts[0].vz = pts[1].vz = ((dir.vz * i) >> 2) + 0x400;
            pts[0].vx -= 0x96;
            pts[1].vx += 0x96;
            dir.vx >>= 1;
            dir.vy >>= 1;
            dir.vz >>= 1;
            for (i = 0; i < 3; i++) {
                func_8005154C(&pts[0], (long *)&scr[0]);
                func_8005154C(&pts[1], (long *)&scr[1]);
                func_800610A4(scr, D_8008DA4C, 1, 0x10, 1);
                pts[0].vx += dir.vx;
                pts[0].vy += dir.vy;
                pts[0].vz += dir.vz;
                pts[1].vx += dir.vx;
                pts[1].vy += dir.vy;
                pts[1].vz += dir.vz;
            }
            while (--i != 0) {
            }
        }
    }
}

/* Draws the marker frame func_800519F8 draws: the four sprites eight before
   upstream's D_8008DB0C list (the same list), all in colour col. */
void func_800519B0(s32 x, s32 y, s32 col) {
    D_8008DB0C[-8].unk8 = D_8008DB0C[-7].unk8 = D_8008DB0C[-6].unk8 = D_8008DB0C[-5].unk8 = col;
    func_800513EC(x, y, 4, &D_8008DB0C[-8]);
}

/* func_80051D04's marker with its labels above it (func_800519B0's frame), and with bit 2 of pos.pad
   a second number (unk26) to its left, its leader line by that label's width. */
void func_800519F8(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat202_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat202_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if (x >= -0xBC - wide_m && x <= 0xBC + wide_m && y >= -0x86 && y <= 0x86) {
#else
    if (x >= -0xBC && x <= 0xBC && y >= -0x86 && y <= 0x86) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_800519B0(x, y, 0xC);
            func_80051150(x + 0xE, y - 0xF, 0x10, 0x38, 0, D_8004ADC0);
            func_800514C0(0xE, x, y, 2, 8, -6, 0xE, -0xA, 0x1E, -0xA);
        } else {
            char buf[0x10];
            s32 k;

            func_800519B0(x, y, 0xB);
            func_800125D0(buf, m->val);
            func_800514C0(0xD, x, y, 2, 8, -6, 0xE, -0xA,
                          func_80051150(x + 0xF, y - 0xF, 0x10, 0x38, 0, buf) + 0xE, -0xA);
            if (m->pos.pad & 4) {
                k = func_800125D0(buf, m->unk26) * 4 + 0xD;
                func_800514C0(0xD, x, y, 2, -8, 6, -0xE, 0xA,
                              -0xE - func_80051150(x - k, y + 5, 0x10, 0x38, 0, buf), 0xA);
            }
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

/* Draws the marker frame func_80051D04 draws: the four sprites just before
   upstream's D_8008DB0C list (the same list), all in colour col. */
void func_80051C94(s32 x, s32 y, s32 col) {
    D_8008DB0C[-4].unk8 = D_8008DB0C[-3].unk8 = D_8008DB0C[-2].unk8 = D_8008DB0C[-1].unk8 = col;
    func_800513EC(x, y, 4, &D_8008DB0C[-4]);
}

void func_80051CDC(s32 arg0, s32 arg1, s32 arg2) {
    func_800513EC(arg0, arg1, arg2 * 2, D_8008DB0C);
}

/* Draws a HUD target marker: its position projected (RotTrans, 320 / z), the marker eased toward it
   by quarters, and if on screen a frame there (func_80051C94) with a leader line (func_800514C0)
   to its label: "LOCK" and func_80051CDC's sprites with bit 3 of pos.pad, else its number. */
void func_80051D04(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat202_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat202_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if (x >= -0xBC - wide_m && x <= 0xBC + wide_m && y >= -0x86 && y <= 0x86) {
#else
    if (x >= -0xBC && x <= 0xBC && y >= -0x86 && y <= 0x86) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_80051C94(x, y, 0xC);
            func_80051150(x + 0x16, y + 7, 0x10, 0x38, 0, D_8004ADC0);
            func_800514C0(0xE, x, y, 2, 0x10, 4, 0x16, 0xC, 0x26, 0xC);
            func_80051CDC(x, y, m->unk26);
        } else {
            char buf[0x10];

            func_80051C94(x, y, 0xB);
            func_800125D0(buf, m->val);
            func_800514C0(0xD, x, y, 2, 0x10, 4, 0x16, 0xC,
                          func_80051150(x + 0x17, y + 7, 0x10, 0x38, 0, buf) + 0x16, 0xC);
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

/* Draws the sight at the player's aim point when there is one in front of the camera, on screen. */
void func_80051F28(s32 *a) {
    SVECTOR unused;
    VECTOR v;
    s32 flag[2];
    Vec2s pos;
    s16 *p;
    s32 x;
    s32 y;

#ifdef AC_NATIVE
    if (a == NULL || *a == 0) {
        return;
    }
#else
    if (*a == 0) {
        return;
    }
#endif
    p = &D_80040FCE;
    if (*p == 0) {
        return;
    }
    RotTrans((SVECTOR *)(p + 1), &v, flag);
    if (v.vz <= 0) {
        return;
    }
    x = (v.vx * 320) / v.vz;
    y = (v.vy * 320) / v.vz;
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if ((u32)(x + 0xA8 + wide_m) < (u32)(0x151 + 2 * wide_m) && (u32)(y + 0x80) < 0x101) {
            pos.x = x + 0x98;
            pos.y = y + 0x70;
            func_80060B54(&pos, &D_8008EFFC, 0, &D_8008DA20, 0x10, 2);
        }
    }
#else
    if ((u32)(x + 0xA8) < 0x151 && (u32)(y + 0x80) < 0x101) {
        pos.x = x + 0x98;
        pos.y = y + 0x70;
        func_80060B54(&pos, &D_8008EFFC, 0, &D_8008DA20, 0x10, 2);
    }
#endif
}

void func_80052010(s32 arg0, s32 arg1, s32 arg2) {
    D_8008DB0C[12].unk8 = D_8008DB0C[13].unk8 = arg2;
    func_800513EC(arg0, arg1, 2, &D_8008DB0C[12]);
}

/* func_80051D04's marker with its label centred above it over a short bar (func_80052010's frame), and
   with bit 2 of pos.pad a second number below it. The two label offsets are separate variables: as
   one, it would not be local to its block, and retail keeps it in a0. */
void func_80052048(Marker *m) {
    VECTOR out;
    s32 flag;
    s32 x;
    s32 y;
    s32 d;

    if (m->target == NULL) {
        return;
    }
    RotTrans(&m->pos, &out, &flag);
    if (out.vz <= 0) {
        return;
    }
    x = (out.vx * 320) / out.vz;
    y = (out.vy * 320) / out.vz;
    d = (x - m->x) >> 2;
#ifdef AC_NATIVE
    if (g_fdat202_subframe) {
        if (d != 0) {
            x = m->x + d;
        }
    } else if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (g_fdat202_subframe) {
        if (d != 0) {
            y = m->y + d;
        }
    } else if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#else
    if (d == 0) {
        m->x = x;
    } else {
        m->x += d;
        x = m->x;
    }
    d = (y - m->y) >> 2;
    if (d == 0) {
        m->y = y;
    } else {
        m->y += d;
        y = m->y;
    }
#endif
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if (x >= -0xB5 - wide_m && x <= 0xB5 + wide_m && y >= -0x88 && y <= 0x88) {
#else
    if (x >= -0xB5 && x <= 0xB5 && y >= -0x88 && y <= 0x88) {
#endif
        x += 0xA0;
        y += 0x78;
        if (m->pos.pad & 8) {
            func_80052010(x, y, 0xC);
            func_80051150(x - 8, y - 0x12, 0x10, 0x38, 0, D_8004ADC0);
            func_800514C0(0xE, x, y, 1, -8, -0xD, 8, -0xD);
            func_800514C0(0xE, x, y, 1, 0, -0xA, 0, -0xC);
        } else {
            char buf[0x10];
            s32 w;
            s32 k;
            s32 j;

            func_80052010(x, y, 0xB);
            w = (func_800125D0(buf, m->val) * 4) >> 1;
            k = w - 1;
            func_80051150(x - k, y - 0x12, 0x10, 0x38, 0, buf);
            func_800514C0(0xD, x, y, 1, -w, -0xD, w, -0xD);
            func_800514C0(0xD, x, y, 1, 0, -0xA, 0, -0xC);
            if (m->pos.pad & 4) {
                w = (func_800125D0(buf, m->unk26) * 4) >> 1;
                j = w - 1;
                func_80051150(x - j, y + 0xE, 0x10, 0x38, 0, buf);
                func_800514C0(0xD, x, y, 1, -w, 0xD, w, 0xD);
                func_800514C0(0xD, x, y, 1, 0, 0xA, 0, 0xC);
            }
        }
#ifdef AC_NATIVE
        }
    }
#else
    }
#endif
}

s32 func_80052338(void) {
    return D_801ED844->unk10 == 0;
}

/* Reads a decimal number at *pp, leaving *pp on the first other character. */
s32 func_80052350(u8 **pp) {
    u8 *s;
    s32 c;
    s32 n;

    s = *pp;
    c = *s;
    n = 0;
    while ((u32)(c - '0') < 10) {
        s++;
        n = c + n * 10 - '0';
        c = *s;
    }
    *pp = s;
    return n;
}

void func_8005239C(s16 arg0) {
    D_801ED848 = arg0;
    D_801ED84A = 0;
    D_801ED84C = 0;
}

Elem80052338 *func_800523BC(Elem80052338 *arg0) {
    arg0++;
    if (arg0 == D_801ED840) {
        arg0 -= 8;
    }
    return arg0;
}

/* Relocates the table pointer at D_801ED850, clears the eight records below D_801ED840 and points
   both record pointers at the first. */
void func_800523DC(void) {
    s32 i;
    Elem80052338 *p;
    s32 *t;

    i = 8;
    t = &D_801ED850;
    *t += (s32)t;
    p = (Elem80052338 *)((u8 *)t - 0xB0);
    do {
        p->unk10 = 0;
        i--;
        p++;
    } while (i != 0);
    *(Elem80052338 * __ptr32 *)D_801ED840 = D_801ED844 = D_801ED840 - 8;
    func_8005239C(0);
}

/* Clears the message ring of everything below priority x->unkD: entries from the current one on are dropped, the
   ones left close up behind the first free slot, and the current one moves to the next live entry. The new current
   entry is stored before func_8005239C, and a dead closing test on it after the call (z = *pc; if (z < 0) ...; z = 0)
   gives the store a successor, so sched1 puts it after the a0 move (jump2 deletes the test after scheduling). */
void func_80052440(Elem80052338 *x) {
    s32 any = 0;
    s32 z;

    {
        Elem80052338 *q = gMsgQ.cur;

        while (q->unk10 != 0) {
            if (q->unkD < x->unkD) {
                q->unk10 = 0;
                any = 1;
            }
            q = func_800523BC(q);
            if (q == gMsgQ.cur) {
                break;
            }
        }
    }
    if (any != 0) {
        Elem80052338 *e;
        s32 gap = 0;

        e = func_800523BC(gMsgQ.cur);
        if (e != gMsgQ.cur) {
            do {
                if (e->unk10 != 0) {
                    if (gap != 0) {
                        Elem80052338 *p = func_800523BC(gMsgQ.cur);

                        if (p != e) {
                            while (1) {
                                if (p->unk10 == 0) {
                                    *p = *e;
                                    e->unk10 = 0;
                                    break;
                                }
                                p = func_800523BC(p);
                                if (p == e) {
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    gap = 1;
                }
            next:
                e = func_800523BC(e);
            } while (e != gMsgQ.cur);
        }
    }
    if (gMsgQ.cur->unk10 == 0) {
        Elem80052338 *e = func_800523BC(gMsgQ.cur);
        Elem80052338 * __ptr32 *pc = &gMsgQ.cur;

        do {
            if (e->unk10 != 0) {
                *pc = e;
                func_8005239C(0);
                z = (s32)*pc;
                if (z < 0) {
                    z = 0;
                }
                z = 0;
                e += z;
                goto t;
                do {
                    e = func_800523BC(e);
                    if (e == *pc) {
                        return;
                    }
                t:;
                } while (e->unk10 != 0);
                pc[-1] = e;
                return;
            }
            e = func_800523BC(e);
        } while (e != gMsgQ.cur);
    }
}

/* Queues a message window: none while the next record is busy, while a queued one has the same tag or
   a higher priority; with priority -1 it replaces the current one at once. */
void func_80052650(s32 x, s32 y, s32 dx, s32 dy, s32 w, s32 h, s32 a, s32 b, s32 c, s32 prio, s32 tag) {
    Elem80052338 *e;

    if (prio != -1) {
        Elem80052338 *p;
        s32 i;

        e = *(Elem80052338 * __ptr32 *)D_801ED840;
        if (e->unk10 != 0) {
            return;
        }
        p = D_801ED840 - 8;
        for (i = 8; i != 0; i--, p++) {
            if (p->unk10 != 0) {
                if (p->unk10 == tag || prio < p->unkD) {
                    return;
                }
            }
        }
    } else {
        e = D_801ED844;
    }
    e->unk4 = x + dx;
    e->unk6 = y + dy;
    e->unk8 = w + x;
    e->unkA = h + y;
    e->unk0 = x;
    e->unk2 = y;
    e->unkE = a;
    e->unkF = b;
    e->unkC = c;
    e->unk10 = tag;
    if (prio != -1) {
        e->unkD = prio;
        *(Elem80052338 * __ptr32 *)D_801ED840 = func_800523BC(e);
        if (e->unkD != 0) {
            func_80052440(e);
        }
    } else {
        func_8005239C(0);
    }
}

INCLUDE_RODATA("asm/USA/fdat202/nonmatchings/fdat202", D_8004ADC0);

/* Queues a message: its leading commands (M lines, L x y, W w h, C priority, P tag; / alone ends it) set the box, which
   the text is then measured to centre in (func_80052650): half a cell per ASCII character, a full cell per two-byte one. */
void func_8005277C(s32 a, s32 b, u8 *str) {
    s32 x = 0x32;
    s32 y = 0xB4;
    s32 w = 0xDC;
    s32 h = 0x14;
    s32 prio = 0;
    s32 f = 1;
    s32 n;
    s32 mw;
    s32 th;
    s32 cur;
    u8 *p;
    u8 c;

    for (;;) {
        c = *str++;
        switch (c) {
        case '/':
            return;
        case 'M':
        case 'm':
            n = (func_80052350(&str) - 1) * 12;
            y = 0xB4 - n;
            h = n + 0x14;
            continue;
        case 'L':
        case 'l':
            x = func_80052350(&str);
            str++;
            y = func_80052350(&str);
            continue;
        case 'W':
        case 'w':
            w = func_80052350(&str);
            str++;
            h = func_80052350(&str);
            continue;
        case 'C':
        case 'c':
            prio = func_80052350(&str);
            continue;
        case 'P':
        case 'p':
            b = func_80052350(&str);
            continue;
        default:
            str--;
            goto text;
        }
    }
text:
    mw = 0;
    th = 0xC;
    cur = 0;
    p = str;
    while ((c = *p++) != 0) {
        if (c < 0x80) {
            switch (c) {
            case '\n':
                th += 0xC;
                if (mw < cur) {
                    mw = cur;
                }
                cur = 0;
                break;
            case ' ':
                cur += 6;
                break;
            case 'F':
            case 'f':
                goto end;
            }
        } else if (c < 0xF0) {
            cur += 6;
        } else {
            p++;
            cur += 0xC;
        }
    }
end:
    if (mw < cur) {
        mw = cur;
    }
    func_80052650(x, y, w, h, (w - mw) >> 1, (h - th) >> 1, prio, f, a, b, (s32)str);
}

JTBL_PAD();

/* func_8005277C with the arg2-th entry of the offset table at D_801ED850, made absolute. */
void func_800529F0(s32 arg0, s32 arg1, s32 arg2) {
    func_8005277C(arg0, arg1, ((u16 *)D_801ED850)[arg2] + (s32)&D_801ED850);
}

/* Shows message id and waits for the answer: button 0x40 returns 1, 0x20 returns 0, each with its
   sound; then for the button's release and the message's end. */
s32 func_80052A2C(s32 id) {
    s32 s;
    s32 old;

    func_8005277C(7, 0x64, ((u16 *)D_801ED850)[id] + (s32)&D_801ED850);
    s = func_80016A84(1);
    for (;;) {
        func_80062BD8(NULL);
        old = s;
        s = func_80016A84(1);
        if (old == 0) {
            if (s & 0x40) {
                func_8004CFC8(0x37, 0x64);
                s = 1;
                break;
            }
            if (s & 0x20) {
                func_8004CFC8(0x36, 0x64);
                s = 0;
                break;
            }
        }
    }
    while (func_80016A84(1) != 0) {
        func_80062BD8(NULL);
    }
    *((u8 *)D_801ED844 + 0xC) &= 0xFE;
    do {
        func_80062BD8(NULL);
    } while (func_80052338() == 0);
    return s;
}

/* Draws n characters of a message: a line break, the \C colour, \W wait, \F next message, \K sign, sounds \T and \H (on the last
   character only); codes from 0x80 are glyphs, half width up to 0xEF, else a full-width pair. Returns 1 at its end, -1 when a
   wait runs out the count, 0 when the count is drawn. */
s32 func_80052B28(MsgText *m, s32 n) {
    u8 *s[1];
    s32 x;
    s32 y;
    s32 col;
    u32 *ot;
    POLY_FT4 *p;
    u8 *q;
    u8 d;
    s32 c;

    x = m->x;
    y = m->y;
    q = 0;
    s[0] = m->str;
    ot = D_801A5F28 + 13;
    col = m->col;
top:
    while (n > 0) {
        q = s[0];
        d = *q;
        s[0] = q + 1;
        c = d;
        if (d == 0) {
            return 1;
        }
        if (d < 0x80) {
            switch (d) {
            case '\n':
                x = m->x;
                y += 12;
                break;
            case 'C':
            case 'c':
                col = func_80052350(s);
                break;
            case 'W':
            case 'w':
                n -= func_80052350(s);
                if (n > 0) {
                    goto top;
                }
                return -1;
            case 'F':
            case 'f':
                func_8005277C(m->unkC, -1, s[0]);
                return 0;
            case 'K':
            case 'k': {
                Sub8008DB98 pos;
                s32 k;

                pos.x = x;
                pos.y = y;
                k = func_80052350(s);
                func_80060B54(&pos, &D_8008DB98[k], 0, &D_801ED854[col], 0xD, 0);
            }
            case ' ':
                x += 6;
                break;
            case 'T':
            case 't':
                if (n == 1) {
                    func_8004D424(func_80052350(s), 0x78, 0x78, 0, 1);
                }
                break;
            case 'H':
            case 'h':
                if (n == 1) {
                    func_8004D424(func_80052350(s) + 0x40, 0x78, 0x78, 0, 2);
                }
                break;
            }
        } else {
            n--;
            if (D_80039D10 != 0 || (m->unkC & 4)) {
                p = (POLY_FT4 *)D_801A5F24[0]->unk8;
                D_801A5F24[0]->unk8 = (s32)p + sizeof(POLY_FT4);
                if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
                    break;
                }
                *(s32 *)&p->r0 = D_801ED854[col];
                p->tpage = 0x1D;
                if (d < 0xF0) {
                    s32 r;

                    p->x0 = p->x2 = x;
                    p->y0 = p->y1 = y;
                    p->x1 = p->x3 = x + 5;
                    p->y2 = p->y3 = y + 12;
                    c -= 0x80;
                    p->clut = 0x7D10;
                    r = c / 42;
                    x += 6;
                    {
                        s32 u = (c - r * 42) * 6;
                        s32 v = r * 12;
                        s32 w = u + 5;

                        p->u0 = u;
                        p->v0 = v;
                        p->u1 = w;
                        p->v1 = v;
                        v += 12;
                        p->u2 = u;
                        p->v2 = v;
                        p->u3 = w;
                        p->v3 = v;
                    }
                } else {
                    s32 r;

                    p->x0 = p->x2 = x;
                    p->y0 = p->y1 = y;
                    p->x1 = p->x3 = x + 11;
                    p->y2 = p->y3 = y + 12;
                    s[0] = q + 2;
                    c = ((d & 0xF) << 7) + q[1] - 2;
                    x += 12;
                    {
                        s32 k = c / 420;

                        p->clut = (k << 6) + 0x7D10;
                        c -= k * 420;
                    }
                    r = c / 21;
                    {
                        s32 u = (c - r * 21) * 12;
                        s32 v = r * 12;
                        s32 w = u + 1;

                        u += 12;
                        p->u0 = w;
                        p->v0 = v;
                        p->u1 = u;
                        p->v1 = v;
                        v += 12;
                        p->u2 = w;
                        p->v2 = v;
                        p->u3 = u;
                        p->v3 = v;
                    }
                }
                setlen(p, 9);
                setcode(p, 0x2C);
                addPrim(ot, p);
            }
        }
    }
    return 0;
}

void func_80052F90(Obj80052F90 *arg0, Sub80052F90 *arg1) {
    if (D_80039D10 != 0 || (arg0->unkC & 4)) {
        arg1->unk4 = D_801ED854[arg0->unkE];
        arg1->unk8 = arg1->unk10 = arg0->unk0;
        arg1->unkA = arg1->unkE = arg0->unk2;
        arg1->unkC = arg1->unk14 = arg0->unk4;
        arg1->unk12 = arg1->unk16 = arg0->unk6;
    }
}

void func_80053020(Obj80052F90 *arg0, Sub80052F90 *arg1, s32 arg2) {
    s32 cx;
    s32 cy;
    s32 s;
    s32 c;
    s32 t;

    if (D_80039D10 != 0 || (arg0->unkC & 4)) {
        cx = (arg0->unk0 + arg0->unk4) >> 1;
        cy = (arg0->unk2 + arg0->unk6) >> 1;
        s = rsin(arg2);
        c = rcos(arg2);
        arg1->unk8 = arg1->unk10 = cx + (((arg0->unk0 - cx) * s) >> 12);
        c = 0x1000 - c;
        arg1->unkC = arg1->unk14 = cx + (((arg0->unk4 - cx) * s) >> 12);
        t = (c * c) >> 12;
        arg1->unkA = arg1->unkE = cy + (((arg0->unk2 - cy) * t) >> 12);
        arg1->unk12 = arg1->unk16 = cy + (((arg0->unk6 - cy) * t) >> 12);
        LoadAverageCol(D_8008DBC8, (u8 *)&D_801ED854[arg0->unkE], 0x1000 - s, s, (u8 *)&arg1->unk4);
    }
}

/* The message box's frame: opens it (running the text's lead-in, music and voice codes), types it out one character a frame, holds
   it, closes it and moves to the next; then its background and draw mode at the front of the ordering table. */
void func_80053190(void) {
    u8 *s;
    u8 *t;
    Elem80052338 *m;
    Sub80052F90 *prim;
    DR_MODE *d;
    u32 *ot;
    s32 r;

    m = D_801ED844;
    if (m->unk10 != 0) {
        if (D_80039D10 != 0 || (m->unkC & 4)) {
            prim = (Sub80052F90 *)D_801A5F24[0]->unk8;
        }
        D_801A5F24[0]->unk8 += 0x18;
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        switch ((u16)D_801ED848) {
        case 0:
#ifdef AC_NATIVE
            if (g_fdat202_subframe) {
                func_80053020((Obj80052F90 *)m, prim, (u16)D_801ED84C);
                break;
            }
#endif
            if (*(u16 *)&D_801ED84C == 0) {
                s = m->unk10;
                for (;;) {
                    switch (*s++) {
                    case 'X':
                    case 'x':
                        func_8004DB18(func_80052350(&s) + 0x30);
                        continue;
                    case 'V':
                    case 'v':
                        r = func_80052350(&s);
                        {
                            s32 v = (D_8004121C << 6) + 0x90;

                            func_8004DB18(r + v);
                        }
                        continue;
                    case 'B':
                    case 'b':
                    case 'N':
                    case 'n':
                        func_80052350(&s);
                        continue;
                    }
                    break;
                }
            }
            {
                u16 *c = (u16 *)&D_801ED84C;

                *c += 0x100;
                func_80053020((Obj80052F90 *)m, prim, *c);
                if (*c >= 0x400) {
                    func_8005239C(1);
                }
            }
            break;
        case 1:
            func_80052F90((Obj80052F90 *)m, prim);
            r = func_80052B28((MsgText *)m, (u16)D_801ED84C);
#ifdef AC_NATIVE
            if (g_fdat202_subframe) {
                break;
            }
#endif
            if (r != 0 && r == 1) {
                if (!(m->unkC & 1)) {
                    if (!(m->unkC & 2)) {
                        func_8005239C(2);
                    } else {
                        func_8005239C(3);
                    }
                }
            } else {
                u16 *c = (u16 *)&D_801ED84C;

                *c += 1;
            }
            break;
        case 2:
            func_80052F90((Obj80052F90 *)m, prim);
            func_80052B28((MsgText *)m, 0x10000);
#ifdef AC_NATIVE
            if (!g_fdat202_subframe && (u16)D_801ED84C++ >= 0x3C) {
#else
            if ((u16)D_801ED84C++ >= 0x3C) {
#endif
                if (*(volatile u8 *)&D_80041BC2 != 0 || !(D_80041BC1 & 1)) {
                    func_8005239C(3);
                }
            }
            break;
        case 3:
#ifdef AC_NATIVE
            if (g_fdat202_subframe) {
                func_80053020((Obj80052F90 *)m, prim, 0x400 - (u16)D_801ED84C);
                break;
            }
#endif
            D_801ED84C += 0x100;
            func_80053020((Obj80052F90 *)m, prim, 0x400 - (u16)D_801ED84C);
            if ((u16)D_801ED84C >= 0x400) {
                t = m->unk10;
                if (*t == 'B' || *t == 'b') {
                    t++;
                    func_8004DB18(func_80052350(&t));
                }
                m->unk10 = 0;
                D_801ED844 = func_800523BC(m);
                func_8005239C(0);
            }
            break;
        }
        if (D_80039D10 != 0 || (m->unkC & 4)) {
            setlen(prim, 5);
            setcode(prim, 0x2A);
            ot = D_801A5F28;
            addPrim(ot + 14, prim);
            d = (DR_MODE *)D_801A5F24[0]->unk8;
            D_801A5F24[0]->unk8 = (s32)d + sizeof(DR_MODE);
            if ((u32)D_801A5F24[0]->unk8 <= (u32)D_801A5F24[0]->unk4) {
                SetDrawMode(d, 0, 0, 0, NULL);
                addPrim(ot + 14, d);
            }
        }
    }
}

s32 func_8005360C(Obj80053908 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    u16 x;
    u16 y;
    s32 ret;

    x = arg1;
    y = arg2;
    D_801A5F34[arg3] = arg0;
    ret = func_80015D80(x, y);
    func_800165E4(x, y, arg0);
    func_800574D8((Obj80053908 *)((u8 *)arg0 + arg0->unk8));
    return ret;
}

/* (fork) Copies model arg1's TMD objects into model arg0, row by row (the source's object count
   over its first word): each object goes to the slot its index (0x16) in the first row names, at
   the row's base in the destination (advanced by the destination's first word). The copies are
   marked (0x8000) and tagged with the source slot; the sources are marked 0x2000. */
void func_80053688(s32 arg0, s32 arg1) {
    u8 *src;
    u8 *dst;
    u32 nrows;
    u32 n;
    s32 base;
    TmdObj *s;
    TmdObj *col;
    TmdObj *d;

    src = (u8 *)D_801A5F34[arg1] + D_801A5F34[arg1]->unk8;
    nrows = ((u32 *)src)[2] / ((u32 *)src)[0];
    dst = (u8 *)D_801A5F34[arg0] + D_801A5F34[arg0]->unk8;
    base = 0;
    s = (TmdObj *)(src + 0xC);
    while (nrows-- != 0) {
        col = (TmdObj *)(src + 0xC);
        n = ((u32 *)src)[0];
        while (n-- != 0) {
            d = (TmdObj *)(dst + 0xC) + col->pad16 + base;
            col++;
            func_800154D8((u8 *)d, (u8 *)s, 7);
            s->unkE |= 0x2000;
            d->unkE |= 0x8000;
            d->pad16 = arg1;
            s++;
        }
        base += ((u32 *)dst)[0];
    }
}

s32 func_800537FC(Obj80053908 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 ret;

    ret = func_8005360C(arg0, arg1, arg2, arg4);
    func_80053688(arg3, arg4);
    return ret;
}

/* Registers a list of TMD blocks from table slot arg0 on (each block: its size, then the TMD at
   the offset in its third word; blocks of 4 bytes or less are skipped). */
void func_80053848(s32 arg0, s32 *arg1) {
    u16 idx = arg0;
    u16 n = *arg1++;

    while (n-- != 0) {
        u32 size = *arg1;

        if (size >= 5) {
            s32 tmd;

            D_801A5F2C[idx + 2] = (s32)arg1;
            tmd = (s32)arg1 + arg1[2];
            D_801A5F2C[1] = tmd;
            func_800574D8((Obj80053908 *)tmd);
        }
        arg1 = (s32 *)((u8 *)arg1 + size);
        idx++;
    }
}

void func_80053908(u16 arg0, Obj80053908 *arg1) {
    D_801A5F34[arg0] = arg1;
    arg1 = (Obj80053908 *)((s32)arg1 + arg1->unk8);
    D_801A5F30 = arg1;
    func_800574D8(arg1);
}

/* Builds the parts' hierarchy from a rest pose: a count and that many commands, a part index in the
   high byte and an op in the low nibble: 2 sets the part's TMD object, 3 its parent (0xFFFF none),
   8 detaches it (sub-op 0: object -2, no parent, flags bits 0-1 clear) or empties it (1). */
void func_80053950(void *pose, AnimPart *parts) {
    u16 *s = pose;
    s32 n = *s++;

    while (--n != -1) {
        s32 cmd = *s++;
        s32 i = cmd >> 8;
        s32 sub = (cmd >> 4) & 0xF;
        AnimPart *p = &parts[i];

        cmd &= 0xF;

        switch (cmd) {
        case 2:
            p->obj = *s++;
            break;
        case 3: {
            s32 v = *s++;

            if (v != 0xFFFF) {
                p->parent = &parts[v];
            }
            break;
        }
        case 8:
            switch (sub) {
            case 0:
                p->obj = -2;
                p->parent = NULL;
                p->flags &= ~3;
                break;
            case 1:
                p->obj = -1;
                p->flags = 0;
                break;
            }
            break;
        }
    }
}

/* Applies the keyframe commands of frames from..to of an animation stream to the parts' poses:
   each frame is a count and that many commands, a part index in the high byte; bit 0 adds to the
   pose (else it is set). Bits 2-3, 4-5 and 6-7 give the rotation, scale (4.12, multiplied when
   added) and translation: 1 three halfwords, 2 three signed bytes (padded to 4), 3 the identity
   (when set). A part whose flags meet mask skips its data. Returns the stream after them. */
u16 *func_80053A54(u16 *stream, AnimPart *parts, s32 from, s32 to, s32 mask) {
    s32 n;
    s32 cmd;
    s32 k;
    AnimPart *p;

    for (; from <= to; from++) {
        n = *stream++;
        while (--n != -1) {
            cmd = *stream++;
            p = &parts[cmd >> 8];
            if (cmd & 1) {
                if (p->flags & mask) {
                    goto skip;
                }
                k = cmd & 0xC;
                if (k != 0) {
                    if (k == 4) {
                        p->brot[0] += *stream++;
                        p->brot[1] += *stream++;
                        p->brot[2] += *stream++;
                    } else if (k == 8) {
                        p->brot[0] += ((s8 *)stream)[0];
                        p->brot[1] += ((s8 *)stream)[1];
                        p->brot[2] += ((s8 *)stream)[2];
                        stream += 2;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0x30;
                if (k != 0) {
                    if (k == 0x10) {
                        p->bscale[0] = (p->bscale[0] * *stream++) >> 12;
                        p->bscale[1] = (p->bscale[1] * *stream++) >> 12;
                        p->bscale[2] = (p->bscale[2] * *stream++) >> 12;
                    } else if (k == 0x20) {
                        p->bscale[0] = (p->bscale[0] * ((s8 *)stream)[0]) >> 12;
                        p->bscale[1] = (p->bscale[1] * ((s8 *)stream)[1]) >> 12;
                        p->bscale[2] = (p->bscale[2] * ((s8 *)stream)[2]) >> 12;
                        stream += 2;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0xC0;
                if (k != 0) {
                    if (k == 0x40) {
                        p->btrans[0] += *stream++;
                        p->btrans[1] += *stream++;
                        p->btrans[2] += *stream++;
                    } else if (k == 0x80) {
                        p->btrans[0] += ((s8 *)stream)[0];
                        p->btrans[1] += ((s8 *)stream)[1];
                        p->btrans[2] += ((s8 *)stream)[2];
                        stream += 2;
                    }
                }
            } else {
                if (p->flags & mask) {
                    goto skip;
                }
                k = cmd & 0xC;
                if (k != 0) {
                    if (k == 4) {
                        p->brot[0] = *stream++;
                        p->brot[1] = *stream++;
                        p->brot[2] = *stream++;
                    } else if (k == 8) {
                        p->brot[0] = ((s8 *)stream)[0];
                        p->brot[1] = ((s8 *)stream)[1];
                        p->brot[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0xC) {
                        p->brot[0] = p->brot[1] = p->brot[2] = 0;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0x30;
                if (k != 0) {
                    if (k == 0x10) {
                        p->bscale[0] = *stream++;
                        p->bscale[1] = *stream++;
                        p->bscale[2] = *stream++;
                    } else if (k == 0x20) {
                        p->bscale[0] = ((s8 *)stream)[0];
                        p->bscale[1] = ((s8 *)stream)[1];
                        p->bscale[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0x30) {
                        p->bscale[0] = p->bscale[1] = p->bscale[2] = 0x1000;
                    }
                    p->flags |= 1;
                }
                k = cmd & 0xC0;
                if (k != 0) {
                    if (k == 0x40) {
                        p->btrans[0] = *stream++;
                        p->btrans[1] = *stream++;
                        p->btrans[2] = *stream++;
                    } else if (k == 0x80) {
                        p->btrans[0] = ((s8 *)stream)[0];
                        p->btrans[1] = ((s8 *)stream)[1];
                        p->btrans[2] = ((s8 *)stream)[2];
                        stream += 2;
                    } else if (k == 0xC0) {
                        p->btrans[0] = p->btrans[1] = p->btrans[2] = 0;
                    }
                }
            }
            continue;
        skip:
            k = cmd & 0xC;
            if (k != 0) {
                if (k == 4) {
                    stream += 3;
                } else if (k == 8) {
                    stream += 2;
                }
            }
            k = cmd & 0x30;
            if (k != 0) {
                if (k == 0x10) {
                    stream += 3;
                } else if (k == 0x20) {
                    stream += 2;
                }
            }
            k = cmd & 0xC0;
            if (k != 0) {
                if (k == 0x40) {
                    stream += 3;
                } else if (k == 0x80) {
                    stream += 2;
                }
            }
        }
    }
    return stream;
}

void func_80053FAC(u16 *p, AnimPart *parts, s32 blend, s32 mask) {
    AnimPart *part;
    s32 e;
    s32 t;
    AnimScratch *sp;

    sp = (AnimScratch *)Ac1_Scratchpad;
    gte_lddp(blend);
    for (sp->n = *p++ - 1; sp->n != -1; sp->n--) {
        e = *p++;
        part = &parts[e >> 8];
        if ((e & 1) && !(part->flags & mask)) {
            t = e & 0xC;
            if (t != 0) {
                if (t == 4) {
                    sp->d[0] = *p++;
                    sp->d[1] = *p++;
                    sp->d[2] = *p++;
                pos:
                    gte_ldsv(sp->d);
                    gte_gpf12();
                    gte_stsv(sp->d);
                    part->rot[0] += sp->d[0];
                    part->rot[1] += sp->d[1];
                    part->rot[2] += sp->d[2];
                } else if (t == 8) {
                    sp->d[0] = (s8)((u8 *)p)[0];
                    sp->d[1] = (s8)((u8 *)p)[1];
                    sp->d[2] = (s8)((u8 *)p)[2];
                    p += 2;
                    goto pos;
                }
                part->flags |= 1;
            }
            t = e & 0x30;
            if (t != 0) {
                if (t == 0x10) {
                    part->scale[0] = (part->scale[0] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                    part->scale[1] = (part->scale[1] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                    part->scale[2] = (part->scale[2] * (((((s16)*p++ - 0x1000) * blend) + 0x1000) >> 12)) >> 12;
                } else if (t == 0x20) {
                    part->scale[0] = (part->scale[0] * (((((s8 *)p)[0] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    part->scale[1] = (part->scale[1] * (((((s8 *)p)[1] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    part->scale[2] = (part->scale[2] * (((((s8 *)p)[2] - 0x1000) * blend + 0x1000) >> 12)) >> 12;
                    p += 2;
                }
                part->flags |= 1;
            }
            t = e & 0xC0;
            if (t != 0) {
                if (t == 0x40) {
                    sp->d[0] = *p++;
                    sp->d[1] = *p++;
                    sp->d[2] = *p++;
                rot:
                    gte_ldsv(sp->d);
                    gte_gpf12();
                    gte_stsv(sp->d);
                    part->trans[0] += sp->d[0];
                    part->trans[1] += sp->d[1];
                    part->trans[2] += sp->d[2];
                } else if (t == 0x80) {
                    sp->d[0] = (s8)((u8 *)p)[0];
                    sp->d[1] = (s8)((u8 *)p)[1];
                    sp->d[2] = (s8)((u8 *)p)[2];
                    p += 2;
                    goto rot;
                }
            }
        } else {
            t = e & 0xC;
            if (t != 0) {
                if (t == 4) {
                    p += 3;
                } else if (t == 8) {
                    p += 2;
                }
            }
            t = e & 0x30;
            if (t != 0) {
                if (t == 0x10) {
                    p += 3;
                } else if (t == 0x20) {
                    p += 2;
                }
            }
            t = e & 0xC0;
            if (t != 0) {
                if (t == 0x40) {
                    p += 3;
                } else if (t == 0x80) {
                    p += 2;
                }
            }
        }
    }
}

void func_800543F0(Elem8005460C *arg0) {
    AnimPart *p = (AnimPart *)arg0;
    AnimPart *parent;

    if (!(p->flags & 2)) {
        return;
    }
    parent = p->parent;
    if (parent == NULL) {
        p->world.t[0] = (s16)p->trans[0];
        p->world.t[1] = (s16)p->trans[1];
        p->world.t[2] = (s16)p->trans[2];
        {
            u32 *s;
            u32 *d;
            s32 i;
            s = (u32 *)p->m;
            d = (u32 *)&p->world;
            for (i = 5; i != 0; i--) {
                *d++ = *s++;
            }
        }
    } else {
        func_800543F0((Elem8005460C *)parent);
        gte_SetRotMatrix(&parent->world);
        gte_SetTransMatrix(&parent->world);
        gte_ldv0(p->trans);
        gte_rtv0tr();
        gte_stlvnl(p->world.t);
        if (p->flags & 0x20) {
            {
                u32 *s;
                u32 *d;
                s32 i;
                s = (u32 *)p->m;
                d = (u32 *)&p->world;
                for (i = 5; i != 0; i--) {
                    *d++ = *s++;
                }
            }
        } else {
            gte_ldclmv(&p->m[0][0]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][0]);
            gte_ldclmv(&p->m[0][1]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][1]);
            gte_ldclmv(&p->m[0][2]);
            gte_rtir();
            gte_stclmv(&p->world.m[0][2]);
        }
    }
    p->flags &= ~2;
}

void func_8005460C(Elem8005460C *arg0, s32 arg1) {
    s32 i;
    Elem8005460C *p;
    s32 unused[2];

    p = arg0;
    i = arg1 - 1;
    if (arg1 != 0) {
        do {
            func_800543F0(p);
            i--;
            p++;
        } while (i != -1);
    }
}

/* Finds the animation segment that time falls in: its index - 1 and how far into it, 4.12
   (both 0 past the end). anim[1] counts the segment lengths that follow. */
void func_80054660(s16 *anim, s32 time, s32 *frame, s32 *arg3) {
    u8 unused[1]; /* retail keeps an 8-byte frame it never touches */
    s32 n;
    s32 sum;
    s32 i;

    anim++;
    n = *anim++;
    sum = 0;
    for (i = 0; i < n; i++) {
        s32 len = *anim++;

        sum += len;
        if (time < sum) {
            *frame = i - 1;
            *arg3 = (((time - (sum - len)) << 12) + 0x800) / len;
            return;
        }
    }
    *frame = 0;
    *arg3 = 0;
}

s32 func_800546E0(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 d1;
    s32 d2;

    arg3 += arg0;
    d1 = (arg3 - arg1) & 0xFFF;
    if (((arg2 - arg1) & 0xFFF) < d1) {
        if (d1 > 0x800) {
            d1 = 0x1000 - d1;
        }
        d2 = (arg3 - arg2) & 0xFFF;
        if (d2 > 0x800) {
            d2 = 0x1000 - d2;
        }
        if (d1 < d2) {
            return arg1 - arg0;
        }
        return arg2 - arg0;
    }
    return d1 + arg1 - arg0;
}

ModelInst *func_80054750(ModelInst * __ptr32 *slot, s32 idx, s32 anim, s32 time, s32 blendStep, s32 ovl,
                         s32 ovlTime, SVECTOR *aim) {
    SVECTOR ang;
    s32 frame;
    s32 x;
    s32 oframe;
    s32 ox;
    ModelInst *inst;
    ModelInfo *model;
    AnimPart *p;
    AnimChain *c;
    AnimChain *e;
    s16 *a;
    u16 *o;
    s32 n;
    s32 changed;
    s32 ovlChanged;
    s32 f;
    s32 g;

    ovlChanged = 0;
    inst = *slot;
    changed = 0;
    if (inst != NULL && inst->state == 2) {
        return inst;
    }
    model = (ModelInfo *)D_801A5F34[idx];
    if (inst == NULL) {
        inst = (ModelInst *)func_800559D0();
        if (inst == NULL) {
            return NULL;
        }
    init:
        inst->model = idx;
        inst->slot = slot;
        {
            AnimPart *t;

            while ((t = inst->parts = func_8001606C(D_800A1228, model->nparts * sizeof(AnimPart), &inst->parts, 0)) == NULL) {
                func_800558F4();
            }
            p = t;
        }
        func_80015538(p, 0, model->nparts * (sizeof(AnimPart) / 4));
        {
            s32 i = model->nparts;
            while (--i != -1) {
                p->flags = 0;
                p++;
            }
        }
        func_80053950((u8 *)model + model->init, inst->parts);
        *slot = inst;
        if (aim->pad != -1) {
            c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[aim->pad]);
            ang = *aim;
            n = c->n;
            e = c + 1;
            ang.vx = func_800546E0(c->a[0], c->lo[0], c->hi[0], aim->vx);
            ang.vy = func_800546E0(c->a[1], c->lo[1], c->hi[1], aim->vy);
            ang.vz = func_800546E0(c->a[2], c->lo[2], c->hi[2], aim->vz);
            while (--n != -1) {
                /* tested through t, used through its copy q: the copy is what gives retail's registers */
                AnimPart *t = &inst->parts[e->n];
                AnimPart *q;

                if (!(t->flags & 0x40)) {
                    q = t;
                    if ((g = ang.vx) < 0) {
                        f = e->lo[0];
                    } else {
                        f = e->hi[0];
                    }
                    q->smooth[0] = q->rot[0] = e->a[0] + ((g * f) >> 12);
                    if ((g = ang.vy) < 0) {
                        f = e->lo[1];
                    } else {
                        f = e->hi[1];
                    }
                    q->smooth[1] = q->rot[1] = e->a[1] + ((g * f) >> 12);
                    if ((g = ang.vz) < 0) {
                        f = e->lo[2];
                    } else {
                        f = e->hi[2];
                    }
                    q->smooth[2] = q->rot[2] = e->a[2] + ((g * f) >> 12);
                }
                e++;
            }
        }
        inst->chain = aim->pad;
        inst->info = NULL;
    } else if (inst->model != idx) {
        func_800558A8((Obj800558A8 *)inst);
        inst->anim = 0xFF;
        changed = 1;
        goto init;
    } else {
        if (inst->chain != aim->pad) {
            if (inst->chain != -1) {
                AnimChain *c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[inst->chain]);
                p = &inst->parts[c[1].n];
                n = c->n;
                e = c + 1;
                if (p->parent != NULL) {
                    func_800144FC(&p->parent->world, &ang);
                    p->smooth[0] = p->rot[0] -= ang.vx;
                    p->smooth[1] = p->rot[1] -= ang.vy;
                    p->smooth[2] = p->rot[2] -= ang.vz;
                } else {
                    p->smooth[0] = p->rot[0];
                    p->smooth[1] = p->rot[1];
                    p->smooth[2] = p->rot[2];
                }
                while (--n != -1) {
                    p = &inst->parts[e->n];
                    e++;
                    p->flags = (p->flags & ~0x38) | 4;
                }
                inst->chain = -1;
                changed = 1;
            }
            if (aim->pad != -1) {
                AnimChain *c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[aim->pad]);

                e = c + 1;
                n = c->n;
                p = &inst->parts[e->n];
                func_800144FC(&p->world, (SVECTOR *)p->rot);
                for (;;) {
                    p->smooth[0] = p->rot[0];
                    p->smooth[1] = p->rot[1];
                    p->smooth[2] = p->rot[2];
                    if (--n == 0) {
                        break;
                    }
                    e++;
                    p = &inst->parts[e->n];
                }
            }
            inst->chain = aim->pad;
        }
        if (inst->ovl != ovl) {
            if (inst->ovl != 0xFF) {
                u16 *l = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[inst->ovl]);
                s32 i = *l++;

                while (--i != -1) {
                    AnimPart *q = &inst->parts[*l++];

                    q->flags = (q->flags & ~0x48) | 4;
                }
                changed = 1;
            }
            if (ovl != 0xFF) {
                u16 *l = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[ovl]);
                s32 i = *l++;

                while (--i != -1) {
                    AnimPart *q = &inst->parts[*l++];

                    q->flags = (q->flags & ~4) | 0x48;
                    q->brot[0] = q->smooth[0] = q->rot[0];
                    q->brot[1] = q->smooth[1] = q->rot[1];
                    q->brot[2] = q->smooth[2] = q->rot[2];
                }
            } else {
                inst->ovl = 0xFF;
            }
            inst->ovl = ovl;
            ovlChanged = 1;
        }
        if (inst->anim != anim) {
            inst->blendStep = 0;
            if (blendStep != 0) {
                AnimPart *q = inst->parts;
                s32 i = model->nparts;

                while (--i != -1) {
                    if (!(q->flags & 0x50)) {
                        q->flags = (q->flags | 0x80) & ~0xC;
                        q->smooth[0] = q->rot[0];
                        q->smooth[1] = q->rot[1];
                        q->smooth[2] = q->rot[2];
                        q->tsnap[0] = q->trans[0];
                        q->tsnap[1] = q->trans[1];
                        q->tsnap[2] = q->trans[2];
                    }
                    q++;
                }
                inst->blendStep = blendStep;
                inst->blend = 0x1000;
            }
        }
    }
    {
        s32 *tbl = (s32 *)((u8 *)model + model->anims);

        a = (s16 *)((u8 *)tbl + tbl[anim]);
    }
    func_80054660(a, time, &frame, &x);
    a += a[1] + 2;
    if (changed || inst->anim != anim || frame < inst->frame || inst->info != model) {
        AnimPart *q = inst->parts;
        s32 i = model->nparts;

        while (--i != -1) {
            q->flags &= ~3;
            q++;
        }
        inst->stream = (u16 *)a;
        inst->stream = func_80053A54(inst->stream, inst->parts, 0, frame, 8);
    } else if (inst->frame < frame) {
        inst->stream = func_80053A54(inst->stream, inst->parts, inst->frame + 1, frame, 8);
    }
    inst->anim = anim;
    inst->frame = frame;
    inst->unk8 = x;
    if (inst->ovl != 0xFF) {
        o = (u16 *)((u8 *)model + ((s32 *)((u8 *)model + model->ovls))[inst->ovl]);
        o += *o + 1;
        func_80054660(o, ovlTime, &oframe, &ox);
        o += o[1] + 2;
        if (ovlChanged || oframe < inst->ovlFrame || inst->info != model) {
            inst->ovlStream = o;
            inst->ovlStream = func_80053A54(inst->ovlStream, inst->parts, 0, oframe, 0);
        } else if (inst->ovlFrame < oframe) {
            inst->ovlStream = func_80053A54(inst->ovlStream, inst->parts, inst->ovlFrame + 1, oframe, 0);
        }
        inst->ovlFrame = oframe;
    }
    {
        AnimPart *q = inst->parts;
        s32 i = model->nparts;

        while (--i != -1) {
            *(s32 *)&q->trans[0] = *(s32 *)&q->btrans[0];
            *(s32 *)&q->trans[2] = *(s32 *)&q->btrans[2];
            *(s32 *)&q->rot[1] = *(s32 *)&q->brot[1];
            *(s32 *)&q->scale[0] = *(s32 *)&q->bscale[0];
            q->scale[2] = q->bscale[2];
            q++;
        }
    }
    func_80053FAC(inst->stream, inst->parts, x, 8);
    if (inst->chain != -1) {
        SVECTOR pang;

        c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[inst->chain]);
        ang = *aim;
        n = c->n;
        e = c + 1;
        if (inst->parts[e->n].parent != NULL) {
            func_800144FC(&inst->parts[e->n].parent->world, &pang);
            ang.vx = func_800546E0(c->a[0], c->lo[0] + pang.vx, c->hi[0] + pang.vx, aim->vx);
            ang.vy = func_800546E0(c->a[1], c->lo[1] + pang.vy, c->hi[1] + pang.vy, aim->vy);
            ang.vz = func_800546E0(c->a[2], c->lo[2] + pang.vz, c->hi[2] + pang.vz, aim->vz);
        } else {
            ang.vx = func_800546E0(c->a[0], c->lo[0], c->hi[0], aim->vx);
            ang.vy = func_800546E0(c->a[1], c->lo[1], c->hi[1], aim->vy);
            ang.vz = func_800546E0(c->a[2], c->lo[2], c->hi[2], aim->vz);
        }
        inst->parts[e->n].flags |= 0x20;
        while (--n != -1) {
            AnimPart *q = &inst->parts[e->n];

            if (!(q->flags & 0x40)) {
                q->flags |= 0x1C;
                if ((g = ang.vx) < 0) {
                    f = e->lo[0];
                } else {
                    f = e->hi[0];
                }
                q->rot[0] = e->a[0] + ((g * f) >> 12);
                if ((g = ang.vy) < 0) {
                    f = e->lo[1];
                } else {
                    f = e->hi[1];
                }
                q->rot[1] = e->a[1] + ((g * f) >> 12);
                if ((g = ang.vz) < 0) {
                    f = e->lo[2];
                } else {
                    f = e->hi[2];
                }
                q->rot[2] = e->a[2] + ((g * f) >> 12);
            }
            e++;
        }
    }
    if (inst->ovl != 0xFF) {
        func_80053FAC(inst->ovlStream, inst->parts, ox, 0);
    }
    if (inst->blendStep != 0) {
        s32 b;

        if ((b = inst->blend -= inst->blendStep) <= 0) {
            AnimPart *q;
            s32 i;

            inst->blendStep = 0;
            q = inst->parts;
            i = model->nparts;
            while (--i != -1) {
                if (q->flags & 0x80) {
                    q->flags = (q->flags & ~0x80) | 1;
                }
                q++;
            }
        } else {
            SVECTOR *sv = (SVECTOR *)Ac1_Scratchpad;
            AnimPart *q;
            s32 i;

            q = inst->parts;
            gte_lddp(b);
            i = model->nparts;
            while (--i != -1) {
                if (q->flags & 0x80) {
                    sv->vx = q->tsnap[0] - q->trans[0];
                    sv->vy = q->tsnap[1] - q->trans[1];
                    sv->vz = q->tsnap[2] - q->trans[2];
                    if (sv->vx != 0 || sv->vy != 0 || sv->vz != 0) {
                        gte_ldsv(sv);
                        gte_gpf12();
                        gte_stsv(sv);
                        q->trans[0] += sv->vx;
                        q->trans[1] += sv->vy;
                        q->trans[2] += sv->vz;
                    }
                    sv->vx = q->smooth[0] - q->rot[0];
                    sv->vy = q->smooth[1] - q->rot[1];
                    sv->vz = q->smooth[2] - q->rot[2];
                    if (sv->vx != 0 || sv->vy != 0 || sv->vz != 0) {
                        gte_ldsv(sv);
                        gte_gpf12();
                        gte_stsv(sv);
                        q->rot[0] += sv->vx;
                        q->rot[1] += sv->vy;
                        q->rot[2] += sv->vz;
                        q->flags |= 1;
                    }
                }
                q++;
            }
        }
    }
    {
    AnimPart *q = inst->parts;
    s32 i = model->nparts;

    while (--i != -1) {
        if (q->obj != -1) {
            if (q->flags & 4) {
                q->flags &= ~4;
                {
                    s32 d = (s16)q->rot[0] - q->smooth[0];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[0] = q->rot[0];
                    } else {
                        q->smooth[0] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[0] = q->smooth[0];
                }
                {
                    s32 d = (s16)q->rot[1] - q->smooth[1];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[1] = q->rot[1];
                    } else {
                        q->smooth[1] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[1] = q->smooth[1];
                }
                {
                    s32 d = (s16)q->rot[2] - q->smooth[2];

                    if (d >= -0x40 && d <= 0x40) {
                        q->smooth[2] = q->rot[2];
                    } else {
                        q->smooth[2] += d >> 3;
                        q->flags |= 4;
                    }
                    q->rot[2] = q->smooth[2];
                }
                goto mat;
            }
            if (q->flags & 1) {
            mat:
                RotMatrix((SVECTOR *)q->rot, (MATRIX *)q->m);
                if (q->scale[0] != 0x1000) {
                    q->m[0][0] = (q->m[0][0] * q->scale[0]) >> 12;
                    q->m[1][0] = (q->m[1][0] * q->scale[0]) >> 12;
                    q->m[2][0] = (q->m[2][0] * q->scale[0]) >> 12;
                }
                if (q->scale[1] != 0x1000) {
                    q->m[0][1] = (q->m[0][1] * q->scale[1]) >> 12;
                    q->m[1][1] = (q->m[1][1] * q->scale[1]) >> 12;
                    q->m[2][1] = (q->m[2][1] * q->scale[1]) >> 12;
                }
                if (q->scale[2] != 0x1000) {
                    q->m[0][2] = (q->m[0][2] * q->scale[2]) >> 12;
                    q->m[1][2] = (q->m[1][2] * q->scale[2]) >> 12;
                    q->m[2][2] = (q->m[2][2] * q->scale[2]) >> 12;
                }
                q->flags &= ~1;
            }
            q->flags |= 2;
        }
        q++;
    }
    }
    func_8005460C((Elem8005460C *)inst->parts, model->nparts);
    inst->state = 2;
    inst->info = model;
    return inst;
}

void func_8005583C(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_801A6548;
    i = 0x20;
    do {
        p->unk0 = 0;
        p->unk20 = NULL;
        p++;
    } while (--i);
}

void func_8005586C(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_801A6548;
    i = 0x20;
    do {
        if (p->unk0 != 0) {
            p->unk0 = 1;
        }
        p++;
    } while (--i != 0);
}

void func_800558A8(Obj800558A8 *arg0) {
    arg0->unk0 = 0;
    *arg0->unk24 = 0;
    if (arg0->unk20 != NULL) {
        func_80016114(arg0->unk20);
        arg0->unk20 = NULL;
    }
}

void func_800558F4(void) {
    Obj800558A8 *p;
    s16 i;

    p = D_801A6548;
    i = 0x1F;
    do {
        if (p->unk0 != 0) {
            func_800558A8(p);
        }
        i--;
        p++;
    } while (i != -1);
}

void func_80055964(void) {
    Obj800558A8 *p;
    u16 i;

    p = D_801A6548;
    i = 0x20;
    do {
        if (p->unk0 == 1) {
            func_800558A8(p);
        }
        p++;
    } while (--i != 0);
}

/* A free model instance (of 32): reset to no animation, no overlay and no chain. NULL when none. */
Obj800558A8 *func_800559D0(void) {
    ModelInst *p = (ModelInst *)D_801A6548;
    u16 i = 0x20;

    do {
        if (p->state == 0) {
            p->anim = 0xFF;
            p->chain = -1;
            p->ovl = 0xFF;
            return (Obj800558A8 *)p;
        }
        p++;
    } while (--i != 0);
    return NULL;
}

/*
 * Puts n of a model's marker points (the TMD object's point table, picked by idx[]) into world space
 * at out: under a quarter-scale yaw rotation at pos, and, with an instance, under the given part's
 * world matrix too. Returns 1.
 */
s32 func_80055A24(s32 arg0, s32 arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3, uptr arg4, s32 arg5,
                  s32 arg6, s32 arg7, s32 *arg8) {
    VECTOR t;
    MATRIX m;
    VECTOR o;
    u8 *model;
    u8 *pts;
    s32 k;

    model = (u8 *)D_801A5F34[arg1];
    pts = (u8 *)((TmdObj *)(model + ((s32 *)model)[2] + (arg6 * 32 + 0xC) - arg6 * 4))->scale;
    if (arg0 != 0) {
        AnimPart *p = ((ModelInst *)arg0)->parts + arg5;

        func_80013AFC(0x800 - arg3->unk2, &m);
        m.m[0][0] >>= 2;
        m.m[0][2] >>= 2;
        m.m[1][1] >>= 2;
        m.m[2][0] >>= 2;
        m.m[2][2] >>= 2;
        m.t[0] = arg2->unk0;
        m.t[1] = arg2->unk2;
        m.t[2] = arg2->unk4;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        gte_ldlv0(p->world.t);
        gte_rtv0tr();
        gte_stlvnl(&t);
        gte_ldclmv(&p->world.m[0][0]);
        gte_rtir();
        gte_stclmv(&m.m[0][0]);
        gte_ldclmv(&p->world.m[0][1]);
        gte_rtir();
        gte_stclmv(&m.m[0][1]);
        gte_ldclmv(&p->world.m[0][2]);
        gte_rtir();
        gte_stclmv(&m.m[0][2]);
        SetRotMatrix(&m);
        SetTransMatrix((MATRIX *)((u8 *)&t - 0x14));
        k = 1;
    } else {
        func_80013AFC(0x800 - arg3->unk2, &m);
        m.m[0][0] >>= 2;
        m.m[0][2] >>= 2;
        m.m[1][1] >>= 2;
        m.m[2][0] >>= 2;
        m.m[2][2] >>= 2;
        m.t[0] = arg2->unk0;
        m.t[1] = arg2->unk2;
        m.t[2] = arg2->unk4;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        k = 2;
    }
    for (arg7--; arg7 != -1; arg7--) {
        SVECTOR *v = (SVECTOR *)(pts + (*arg8++ << 4) + (k << 3));

        gte_ldv0(v);
        gte_rtv0tr();
        gte_stlvnl(&o);
        ((SVECTOR *)arg4)->vx = o.vx;
        ((SVECTOR *)arg4)->vy = o.vy;
        ((SVECTOR *)arg4)->vz = o.vz;
        arg4 += sizeof(SVECTOR);
    }
    return 1;
}

/* Shows the model's hidden parts again (a hidden part's object index is pushed down by 0x1000). */
void func_80055DB8(ModelInst *inst) {
    u8 unused[0x1];
    s32 n;
    AnimPart *p;

    if (inst != NULL && inst->info != NULL) {
        n = inst->info->nparts;
        p = inst->parts;
        while (--n != -1) {
            if (p->obj < -0x7FF) {
                p->obj += 0x1000;
            }
            p++;
        }
    }
}

void func_80055E20(Obj80055E20 *arg0, u8 *arg1) {
    u32 idx;
    s16 v;
    Elem8005460C *e;

    if (arg0 != NULL) {
        idx = *arg1++;
        if (idx != 0xFF) {
            do {
                e = &arg0->unk20[idx];
                v = e->unk12;
                if (v >= 0) {
                    e->unk12 = v - 0x1000;
                }
                idx = *arg1++;
            } while (idx != 0xFF);
        }
    }
}

void func_80055E84(SVECTOR *v0, SVECTOR *v1) {
    gte_ldv0(v0);
    gte_rtv0tr();
    gte_stsv(v1);
}

/* Transforms three of the model's vertices (offsets a-c, doubled) into o->quad and puts their
   average (x * 0x5555 >> 16) in out. */
void func_80055EB8(Obj800563DC *o, SVECTOR *out, s32 a, s32 b, s32 c) {
    func_80055E84((SVECTOR *)(o->vtx + (a >> 1)), &o->quad[0]);
    func_80055E84((SVECTOR *)(o->vtx + (b >> 1)), &o->quad[1]);
    func_80055E84((SVECTOR *)(o->vtx + (c >> 1)), &o->quad[2]);
    out->vx = ((o->quad[0].vx + o->quad[1].vx + o->quad[2].vx) * 0x5555) >> 16;
    out->vy = ((o->quad[0].vy + o->quad[1].vy + o->quad[2].vy) * 0x5555) >> 16;
    out->vz = ((o->quad[0].vz + o->quad[1].vz + o->quad[2].vz) * 0x5555) >> 16;
}

/* Transforms four of the model's vertices (offsets a-d, doubled) into o->quad and puts their
   average in out. */
void func_80055FD8(Obj800563DC *o, SVECTOR *out, s32 a, s32 b, s32 c, s32 d) {
    func_80055E84((SVECTOR *)(o->vtx + (a >> 1)), &o->quad[0]);
    func_80055E84((SVECTOR *)(o->vtx + (b >> 1)), &o->quad[1]);
    func_80055E84((SVECTOR *)(o->vtx + (c >> 1)), &o->quad[2]);
    func_80055E84((SVECTOR *)(o->vtx + (d >> 1)), &o->quad[3]);
    out->vx = (o->quad[0].vx + o->quad[1].vx + o->quad[2].vx + o->quad[3].vx) >> 2;
    out->vy = (o->quad[0].vy + o->quad[1].vy + o->quad[2].vy + o->quad[3].vy) >> 2;
    out->vz = (o->quad[0].vz + o->quad[1].vz + o->quad[2].vz + o->quad[3].vz) >> 2;
}

/* (fork) Hands TMD object i's primitive packets to the part records whose start time is the
   packet's number (counted over the objects in sp->unk84): each takes the packet, the centre of
   its vertices (func_80055EB8 / func_80055FD8) and its texture words; a packet that is not a
   textured lit polygon clears the record's time. Several records can take one packet. */
void func_800560F4(s32 i) {
    Obj800563DC *sp = (Obj800563DC *)Ac1_Scratchpad;
    PartTime *e;
    TmdObj *t;
    u32 *p;
    s32 n;

    e = (PartTime *)sp->unk88;
    t = (TmdObj *)sp->unk54 + i;
    sp->vtx = (u8 *)t->vert;
    n = t->nprim;
    p = t->prim;
    while (--n != -1) {
    again:
        sp->hdr.word = *p;
        if (e->t == sp->unk84) {
            e->prim = p;
            switch (sp->hdr.b.mode & 0xBC) {
            case 0x24: {
                PktFT3 *k = (PktFT3 *)(p + 1);

                func_80055EB8(sp, &e->centre, k->v[0], k->v[1], k->v[2]);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->tri = 1;
                break;
            }
            case 0x2C: {
                PktFT4 *k = (PktFT4 *)(p + 1);

                func_80055FD8(sp, &e->centre, k->v[0], k->v[1], k->v[2], k->v[3]);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->uv3 = k->uv3;
                e->tri = 0;
                break;
            }
            case 0x34: {
                PktGT3 *k = (PktGT3 *)(p + 1);

                func_80055EB8(sp, &e->centre, k->nv[0].v, k->nv[1].v, k->nv[2].v);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->tri = 1;
                break;
            }
            case 0x3C: {
                PktGT4 *k = (PktGT4 *)(p + 1);

                func_80055FD8(sp, &e->centre, k->nv[0].v, k->nv[1].v, k->nv[2].v, k->nv[3].v);
                e->uv0 = k->uv0;
                e->uv1 = k->uv1;
                e->uv2 = k->uv2;
                e->uv3 = k->uv3;
                e->tri = 0;
                break;
            }
            default:
                e->t = -1;
                break;
            }
            e++;
            goto again;
        }
        p += sp->hdr.b.ilen + 1;
        sp->unk84++;
    }
    sp->unk88 = (uptr)e;
}

/* Spreads the parts' start times over n frames: n / count apart with a random part of a step when
   there are fewer parts than frames, else a Bresenham-style share; -1 ends the list. */
void func_80056304(Obj800563DC *obj, s32 n) {
    s32 cnt = obj->unk80;
    PartTime *e = (PartTime *)obj->unk88;
    s32 err = cnt >> 1;
    s32 acc;

    if (cnt < n) {
        s32 step = n / cnt;

        acc = 0;
        while (--cnt != -1) {
            e->t = acc + func_80014D78(step);
            acc += step;
            e++;
        }
    } else {
        acc = 0;
        while (--cnt != -1) {
            e->t = acc;
            err -= n;
            if (err <= 0) {
                acc++;
                err += obj->unk80;
            }
            e++;
        }
    }
    e->t = -1;
}

void func_800563DC(Obj800563DC *obj, s32 n) {
    Elem800563DC *e;
    s32 sum = 0;
    s32 i;

    obj->unk54 += 0xC;
    e = (Elem800563DC *)obj->unk54;
    for (i = n - 1; i != 0; i--) {
        sum += e->unk14;
        e++;
    }
    func_80056304(obj, sum);
    gte_SetRotMatrix(obj);
    gte_SetTransMatrix(obj);
    for (i = 0; i < n; i++) {
        func_800560F4(i);
    }
}

/*
 * Prepares a model's points for func_800560F4, one TMD object at a time: under a quarter-scale yaw
 * matrix at pos, and with an instance, each part's world matrix composed in. Object indices below
 * -0x800 wrap by 0x1000; other negative ones mean the part has no object. Returns 0 when the model
 * slot is empty.
 */
s32 func_800564AC(ModelInst *inst, s32 slot, Sub8004DE88 *pos, Sub8004DE88 *rot, s32 arg4, uptr arg5) {
    Obj800563DC *sp = (Obj800563DC *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 o;
    s32 sum;

    sp->model = (u8 *)D_801A5F34[slot];
    if (sp->model == NULL) {
        return 0;
    }
    sp->unk80 = arg4;
    sp->unk88 = arg5;
    sp->unk84 = 0;
    if (sp->model[5] != 0) {
        func_80013AFC(0x800 - rot->unk2, &sp->m);
        sp->m.m[0][0] >>= 2;
        sp->m.m[0][2] >>= 2;
        sp->m.m[1][1] >>= 2;
        sp->m.m[2][0] >>= 2;
        sp->m.m[2][2] >>= 2;
        sp->m.t[0] = pos->unk0;
        sp->m.t[1] = pos->unk2;
        sp->m.t[2] = pos->unk4;
        sp->unk54 = sp->model + ((s32 *)sp->model)[2];
        if (inst == NULL) {
            func_800563DC(sp, *(s32 *)sp->unk54);
            return 1;
        }
        sp->unk54 += 0xC;
        sum = 0;
        p = inst->parts;
        n = sp->model[5];
        while (--n != -1) {
            o = p->obj;
            if (o >= 0) {
            add:
                {
                    TmdObj *t = (TmdObj *)sp->unk54 + o;

                    sum += t->nprim;
                }
            } else if (o < -0x800) {
                o += 0x1000;
                goto add;
            }
            p++;
        }
        func_80056304(sp, sum);
        p = inst->parts;
        n = sp->model[5];
        while (--n != -1) {
            o = p->obj;
            if (o >= 0) {
            draw:
                gte_SetRotMatrix(&sp->m);
                gte_SetTransMatrix(&sp->m);
                gte_ldlv0(p->world.t);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                gte_ldclmv(&p->world.m[0][0]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][0]);
                gte_ldclmv(&p->world.m[0][1]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][1]);
                gte_ldclmv(&p->world.m[0][2]);
                gte_rtir();
                gte_stclmv(&sp->r.m[0][2]);
                gte_SetRotMatrix(&sp->r);
                gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
                func_800560F4(o);
            } else if (o < -0x800) {
                o += 0x1000;
                goto draw;
            }
            p++;
        }
        return 1;
    }
    func_80013AFC(0x800 - rot->unk2, &sp->m);
    sp->m.m[0][0] >>= 2;
    sp->m.m[0][2] >>= 2;
    sp->m.m[1][1] >>= 2;
    sp->m.m[2][0] >>= 2;
    sp->m.m[2][2] >>= 2;
    sp->m.t[0] = pos->unk0;
    sp->m.t[1] = pos->unk2;
    sp->m.t[2] = pos->unk4;
    sp->unk54 = sp->model + ((s32 *)sp->model)[2];
    func_800563DC(sp, 1);
    return 1;
}

/* Fills the 32 slots of D_801AC964 from the D_800B1248 templates. */
void func_80056958(void) {
    Tmpl80056958 *s = D_800B1248;
    Slot80056958 *d = (Slot80056958 *)D_801AC964;
    s32 i = 0x1F;

    do {
        d->r = s->r;
        d->m = s->m;
        d->d = s->d;
        d->e = s->e;
        s++;
        d++;
        i--;
    } while (i != -1);
}

void func_80056A54(void) {
    Elem80056A54 *p;
    s32 i;

    p = D_801AC964;
    i = 0x1F;
    do {
        func_800135E8(&p->unk0, &p->unk14, 1);
        func_800135E8(&p->unk0, &p->unk28, 2);
        func_800135E8(&p->unk0, &p->unk3C, 3);
        i--;
        p++;
    } while (i != -1);
}

/* Unpacks 256 14-byte records into D_801AD82C. */
void func_80056AD0(u8 *src) {
    Elem80056AD0 *d = D_801AD82C;
    s32 i = 0x100;
    u8 *p = src;

    do {
        d->unk0 = *(SVECTOR *)p;
        p += 8;
        d->unk8 = *(u16 *)p;
        p += 2;
        d->unkA = *p++;
        d->unkB = *p++;
        d->unkC = *p;
        p += 2;
        d->unkD = 0;
        d++;
    } while (--i != 0);
}

/* Adds a light to the render global's list when there is room and its area is marked: r 0 is a\n   point light of the given strength, none when that is 0. Retail reads col and strength from their\n   stack slots where it uses them, as for parameters whose address is taken. */
void func_80056B54(s32 owner, Obj80085580 *pos, s32 r, s32 area, s32 flags, u8 *col, s32 strength) {
    VolLight *l;

    (void)&col;
    (void)&strength;
    if (gRenderGlobal.nvlight >= 16) {
        return;
    }
    if (!(((u32 *)gRenderGlobal.unkFrame)[area >> 5] & (1 << (area & 0x1F)))) {
        return;
    }
    l = gRenderGlobal.vlnext;
    if (r == 0) {
        if ((l->radius = strength) == 0) {
            return;
        }
    }
    l->owner = (void *)owner;
    *(SVECTOR *)&l->x = *(SVECTOR *)pos;
    l->unkA = r;
    l->flags = flags;
    l->col = *(CVECTOR *)col;
    gRenderGlobal.vlnext++;
    gRenderGlobal.nvlight++;
}

/* The first free slot (unk0 == 0xFF) of the eight at D_801AC8A4, or NULL. */
Elem80057134 *func_80056C30(void) {
    Elem80057134 *p = D_801AC8A4;
    s32 i = 8;

    do {
        if ((u8)p->unk0 == 0xFF) {
            return p;
        }
        p++;
    } while (--i);
    return NULL;
}

void func_80056C6C(s32 x, s32 y, s32 arg2, s32 arg3, s32 mode, s32 w, s32 h) {
    CapSlot *s = (CapSlot *)func_80056C30();

    (void)&mode; /* retail keeps mode, w and h in their stack slots */
    (void)&w;
    (void)&h;
    if (s == NULL) {
        return;
    }
    s->mode = mode;
    s->unkC = 0;
    s->unk1 = arg2;
    s->unk3 = arg3;
    s->unk2 = 0;
    s->rect.x = x;
    s->rect.y = y;
    switch (mode) {
    case 1:
        s->rect.w = w >> 2;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    case 2:
        s->rect.w = w;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    case 3:
        s->rect.w = w >> 1;
        s->rect.h = h;
        s->buf = func_80016190(s->rect.w * s->rect.h * 4);
        s->buf2 = func_80016190(s->rect.w * s->rect.h * 4);
        break;
    }
    StoreImage(&s->rect, s->buf);
    DrawSync(0);
}

/* Animates the VRAM capture slots (func_80056C6C): each time a slot's timer runs out (reloaded
   from unk1), mode 1 scrolls its rectangle down by unk3 (wrapping), mode 2 slides it sideways
   and back, mode 3 waves its rows sideways from buf into buf2. */
void func_80056DD4(void) {
    CapSlot *s;
    s32 i;
    VramRect r;
    u32 *img;
    s32 step;
    s32 ph;
    s32 n;
    s32 rows;
    u8 *src;
    u8 *dst;
    u8 *p;
    u8 *q;
    s32 k;

    s = (CapSlot *)D_801AC8A4;
    for (i = 7; i != -1; s++, i--) {
        if (s->unk2 == 0) {
            s->unk2 = s->unk1;
            switch (s->mode) {
            case 1:
                s->unkC += (s8)s->unk3;
                if (s->unkC >= s->rect.h) {
                    s->unkC -= s->rect.h;
                }
                r.x = s->rect.x;
                r.y = s->rect.y + s->unkC;
                r.w = s->rect.w;
                r.h = s->rect.h - s->unkC;
                LoadImage(&r, s->buf);
                if (s->unkC != 0) {
                    img = s->buf + ((r.w * r.h) >> 1);
                    r.y = s->rect.y;
                    r.h = s->unkC;
                    LoadImage(&r, img);
                }
                break;
            case 2:
                r.x = s->rect.x + s->unkC;
                r.y = s->rect.y;
                r.w = s->rect.w - s->unkC;
                r.h = s->rect.h;
                LoadImage(&r, s->buf);
                if (s->unkC != 0) {
                    img = s->buf + (r.w >> 1);
                    r.x = s->rect.x;
                    r.w = s->unkC;
                    LoadImage(&r, img);
                }
                if ((s8)s->unk3 > 0) {
                    if (s->unkC >= s->rect.w) {
                        s->unk3 = -(s8)s->unk3;
                    }
                } else if (s->unkC == 0) {
                    s->unk3 = -(s8)s->unk3;
                }
                s->unkC += (s8)s->unk3;
                break;
            case 3:
                s->unkC += (s8)s->unk3;
                ph = s->unkC;
                r.y = s->rect.y;
                r.x = s->rect.x;
                r.w = s->rect.w;
                r.h = 1;
                n = r.w * 2;
                src = (u8 *)s->buf;
                dst = (u8 *)s->buf2;
                rows = s->rect.h;
                do {
                    p = src + (rsin(ph) >> 10) + 4;
                    q = dst;
                    k = n;
                    do {
                        *q++ = *p++;
                    } while (--k != 0);
                    ph += 0x20;
                    src += s->rect.w * 2;
                    dst += s->rect.w * 2;
                    r.y++;
                } while (--rows != 0);
                LoadImage(&s->rect, s->buf2);
                break;
            }
        } else {
            s->unk2--;
        }
    }
}

void func_80057134(void) {
    s32 i;
    Elem80057134 *p;
    s32 ff;

    i = 8;
    p = D_801AC8A4;
    ff = 0xFF;
    do {
        p->unk0 = ff;
        i--;
        p++;
    } while (i != 0);
}

void func_8005715C(void) {
    Obj8005715C *db;
    Elem8005715C *e;

    db = (Obj8005715C *)&D_801A5E18;
    db->unk0 = db->unk0 == 0;
    e = &((Obj8005715C *)&D_801A5E18)->unk4[db->unk0];
    D_801A5F1C[0] = e;
    D_801A5F24[0] = &e->unk74;
    D_801A5F28 = e->unk0;
    ClearOTagR(D_801A5F28, 0x2000);
    D_801A5F24[0]->unk8 = D_801A5F24[0]->unk0;
    D_801AC818[0] = 0;
    D_801AC814[0] = 0;
#ifdef AC_NATIVE
    if (g_fdat202_flush_sfx) {
        func_8004DCF8();
    }
#else
    func_8004DCF8();
#endif
}

/* Ends a frame: waits for the GPU and the counter, shows the buffers and draws the ordering table. */
void func_800571F0(void) {
    DrawSync(0);
#ifdef AC_NATIVE
    if (g_fdat202_theatre != NULL) {
        /* Drawn at once and shown from the buffer just drawn; theatre mode presents and waits itself. */
        Obj8005715C *db = (Obj8005715C *)&D_801A5E18;
        PutDrawEnv((u8 *)D_801A5F1C[0] + 4);
        DrawOTag(gRenderGlobal.ot + 0x1FFF);
        PutDispEnv((u8 *)&db->unk4[db->unk0 == 0] + 0x60);
        return;
    }
    if (g_fdat202_end_tick) {
        func_8004D4C8();
    }
    if (g_fdat202_vsync_mode < 0) {
        Host_SubframeSync();
    } else {
        Host_CombatTickWait();
    }
#else
    func_8004D4C8();
    while (func_800162A0(D_801AC810) < 0x2CB) {
    }
#endif
    PutDispEnv((u8 *)D_801A5F1C[0] + 0x60);
    PutDrawEnv((u8 *)D_801A5F1C[0] + 4);
    DrawOTag(gRenderGlobal.ot + 0x1FFF);
    D_801AC810 = GetRCnt(0xF2000001);
#ifdef AC_NATIVE
    if (g_fdat202_end_tick) {
        func_80057288();
    }
#else
    func_80057288();
#endif
}

/* Empties the light list: the next free light is the first. */
void func_80057288(void) {
    gRenderGlobal.vlnext = gRenderGlobal.vlight;
    gRenderGlobal.nvlight = 0;
}

/* Sets up the two draw buffers: packet areas of 0x1C000 bytes, 0x1E000 apart, in D_8014C7C8 (also
   D_801A5F20), their ordering tables, and dithering and background clearing in both draw
   environments; then func_8001604C on D_800A1228 (0x10000 bytes). Retail sets its two sizes
   before the base, as written. */
void func_800572A8(void) {
    u8 *p;
    s32 size;
    s32 step;

    size = 0x1C000;
    step = 0x1E000;
    p = D_8014C7C8;
    D_801A5F20 = p;
    D_801A5E90 = p;
    D_801A5E94 = p + size;
    p += step;
    D_801A5F10 = p;
    D_801A5F14 = p + size;
    D_801A5E1C = D_801887C8;
    D_801A5E9C = D_801907C8;
    D_801A5EB6 = 1;
    D_801A5E36 = 1;
    D_801A5EB8 = 1;
    D_801A5E38 = 1;
    func_8001604C(D_800A1228, 0x10000);
}

void func_80057360(void) {
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x140);
    SetDefDrawEnv(D_801A5E20[0].unk0, 0, 0, 0x140, 0xF0);
    SetDefDispEnv(D_801A5E20[0].unk5C, 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(D_801A5E20[1].unk0, 0, 0xF0, 0x140, 0xF0);
    SetDefDispEnv(D_801A5E20[1].unk5C, 0, 0, 0x140, 0xF0);
    D_801A5E39 = 0;
    D_801A5E3A = 0;
    D_801A5E3B = 0;
    D_801A5EB9 = 0;
    D_801A5EBA = 0;
    D_801A5EBB = 0;
    func_800572A8();
    SetGeomScreen(0x140);
    SetFarColor(0, 0, 0);
    D_801A5E18 = -1;
    func_8005583C();
    func_80057134();
    D_801AD668 = 0;
    D_801AC8A3 = 0;
    D_801AC8A2 = 0;
    D_801AC8A1 = 0;
    D_801AC8A0 = 0;
    D_801AC81C = 0;
    D_801AC810 = 0;
    func_800154D8(D_80090A28, D_8008DCA0, 0x200);
    func_80057288();
    D_801AC80C = 1;
}

/* Relocates a TMD: its objects' offsets become pointers, and each primitive's vertex and normal
   indices become byte offsets (x16 and x8), found by its mode. */
void func_800574D8(Obj80053908 *arg0) {
    u8 *tmd = (u8 *)arg0;
    TmdObj *o;
    s32 n;
    u32 *p;
    s32 cnt;
    u16 *h;
    u32 w;
    s32 t0;
    s32 t1;
    s32 t2;
    s32 t3;
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches */

    n = *(s32 *)(tmd + 8);
    o = (TmdObj *)(tmd + 0xC);
    while (--n != -1) {
        if (o->unkE & 0x8000) {
            o->pad16 = 0xFFFF;
        } else {
            t0 = *(s32 *)&o->vert + 0xC;
            *(s32 *)&o->vert = t0 + (s32)tmd;
            t1 = *(s32 *)&o->normal + 0xC;
            *(s32 *)&o->normal = t1 + (s32)tmd;
            t2 = *(s32 *)&o->prim + 0xC;
            *(s32 *)&o->prim = t2 + (s32)tmd;
            t3 = o->scale + 0xC;
            o->scale = t3 + (s32)tmd;
            if (!(o->unkE & 0x4000)) {
                cnt = o->nprim + (o->unkE & 0x1FF);
                p = o->prim;
                while (--cnt != -1) {
                    h = (u16 *)(p + 1);
                    w = *p;
                    p = (u32 *)((u8 *)h + ((u8 *)p)[1] * 4);
                    switch ((s32)(w >> 24) & 0xBC) {
                    case 0x20:
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        h[2] <<= 3;
                        break;
                    case 0x30:
                        h[3] <<= 4;
                        h[5] <<= 4;
                        h[7] <<= 4;
                        h[2] <<= 3;
                        h[4] <<= 3;
                        h[6] <<= 3;
                        break;
                    case 0x24:
                        h[7] <<= 4;
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[6] <<= 3;
                        break;
                    case 0x34:
                        h[7] <<= 4;
                        h[9] <<= 4;
                        h[11] <<= 4;
                        h[6] <<= 3;
                        h[8] <<= 3;
                        h[10] <<= 3;
                        break;
                    case 0x28:
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        h[6] <<= 4;
                        h[2] <<= 3;
                        break;
                    case 0x38:
                        h[3] <<= 4;
                        h[5] <<= 4;
                        h[7] <<= 4;
                        h[9] <<= 4;
                        h[2] <<= 3;
                        h[4] <<= 3;
                        h[6] <<= 3;
                        h[8] <<= 3;
                        break;
                    case 0x2C:
                        h[9] <<= 4;
                        h[10] <<= 4;
                        h[11] <<= 4;
                        h[12] <<= 4;
                        h[8] <<= 3;
                        break;
                    case 0x3C:
                        h[9] <<= 4;
                        h[11] <<= 4;
                        h[13] <<= 4;
                        h[15] <<= 4;
                        h[8] <<= 3;
                        h[10] <<= 3;
                        h[12] <<= 3;
                        h[14] <<= 3;
                        break;
                    case 0xA0:
                        h[2] <<= 4;
                        h[3] <<= 4;
                        h[4] <<= 4;
                        break;
                    case 0xB0:
                        h[6] <<= 4;
                        h[7] <<= 4;
                        h[8] <<= 4;
                        break;
                    case 0xA4:
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[10] <<= 4;
                        break;
                    case 0xB4:
                        h[12] <<= 4;
                        h[13] <<= 4;
                        h[14] <<= 4;
                        break;
                    case 0xA8:
                        h[2] <<= 4;
                        h[3] <<= 4;
                        h[4] <<= 4;
                        h[5] <<= 4;
                        break;
                    case 0xB8:
                        h[8] <<= 4;
                        h[9] <<= 4;
                        h[10] <<= 4;
                        h[11] <<= 4;
                        break;
                    case 0xAC:
                        h[10] <<= 4;
                        h[11] <<= 4;
                        h[12] <<= 4;
                        h[13] <<= 4;
                        break;
                    case 0xBC:
                        h[16] <<= 4;
                        h[17] <<= 4;
                        h[18] <<= 4;
                        h[19] <<= 4;
                        break;
                    }
                }
            }
        }
        o++;
    }
}

void func_80057994(u16 arg0, Obj80053908 *arg1) {
    s32 *t = &D_801A5F2C[1];

    D_801A5F2C[arg0] = (s32)arg1;
    *t = (s32)arg1;
    func_800574D8(arg1);
}

void func_800579D4(u16 arg0) {
    s32 unused[2];

    D_801A5F30 = D_801A5F2C[arg0];
}

/* Draws a TMD object's flat quads (mode 0x28) as dark-grey POLY_F4s: the planar shadow's body. */
void func_80057A00(TmdObj *obj, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 10;
    sp->near = 0;
    sp->obj = obj;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80057F74(obj->nvert);
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        if ((sp->hdr.b.mode & 0xFC) == 0x28) {
            PktF4N *k = (PktF4N *)pkt;

            prim = sp->prim;
            sp->prim += sizeof(POLY_F4);
            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            *(u32 *)&((POLY_F4 *)prim)->x0 = v0->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x1 = v1->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x2 = v2->sxy;
            *(u32 *)&((POLY_F4 *)prim)->x3 = v3->sxy;
            *(u32 *)&((POLY_F4 *)prim)->r0 = *(u32 *)&sp->col;
            ((POLY_F4 *)prim)->code = sp->hdr.b.mode;
            setlen(prim, 5);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (otz >= 0) {
                addPrim(sp->ot + otz, prim);
                AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

/*
 * Draws a model's planar shadow when the TMD's flag bit 0 is set: every part with a TMD object is
 * flattened onto y = 0 (its world rotation's middle row and its height zeroed), put under the
 * base matrix D_800B1228 as func_80058B04 does, and drawn by func_80057A00.
 */
void func_80057C44(ModelInst *model, ModelInfo *info, s32 arg2) {
    ModelScratch *sp = (ModelScratch *)Ac1_Scratchpad;
    AnimPart *p;
    TmdObj *obj;
    s32 n;
    s32 base;
    s32 idx;
    s32 *hdr;

    hdr = (s32 *)gRenderGlobal.tmd;
    n = info->nparts;
    p = model->parts;
    if (!(hdr[1] & 1)) {
        return;
    }
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800B1228;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    n--;
    sp->F.m[1][0] = sp->F.m[1][1] = sp->F.m[1][2] = 0;
    sp->v.vy = 0;
    sp->S.t[0] = D_800B1228.t[0];
    sp->S.t[1] = D_800B1228.t[1];
    sp->S.t[2] = D_800B1228.t[2];
    base = hdr[0];
    for (; n != -1; n--, p++) {
        if (p->obj >= 0) {
            idx = p->obj + base;
            obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
            if (obj->nprim != 0) {
                gte_SetRotMatrix(&sp->S);
                gte_SetTransMatrix(&sp->S);
                sp->v.vx = p->world.t[0];
                sp->v.vz = p->world.t[2];
                gte_ldlv0(&sp->v);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                sp->F.m[0][0] = p->world.m[0][0];
                sp->F.m[0][1] = p->world.m[0][1];
                sp->F.m[0][2] = p->world.m[0][2];
                sp->F.m[2][0] = p->world.m[2][0];
                sp->F.m[2][1] = p->world.m[2][1];
                sp->F.m[2][2] = p->world.m[2][2];
                gte_ldclmv(&sp->F.m[0][0]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][0]);
                gte_ldclmv(&sp->F.m[0][1]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][1]);
                gte_ldclmv(&sp->F.m[0][2]);
                gte_rtir();
                gte_stclmv(&sp->R.m[0][2]);
                gte_SetRotMatrix(&sp->R);
                gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
                gRenderGlobal.vtxSrc = obj->vert;
                func_80057A00(obj, arg2);
            }
        }
    }
}

void func_80057F74(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;

    if (gRenderGlobal.depthCue != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            p->p = 0;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
}

void func_80058028(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8005804C(u16 idx, s32 otOfs, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    gte_ldrgb(&sp->col);
    sp->near = 0;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    if (extra != 0) {
        func_80057F74(sp->obj->nvert + sp->obj->nextra);
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        func_80057F74(sp->obj->nvert);
        sp->nprim = sp->obj->nprim;
    }
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            gte_lddp(v0->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

/*
 * Draws every part of a model that has a TMD object: the part's world matrix goes under the base
 * matrix D_800B1228 (rotation multiplied inline), then func_8005804C draws it, or func_80059198
 * when a vertex-colour mask is given. extra selects the parts (by object index bit) that also draw
 * their extra vertices.
 */
void func_80058B04(ModelInst *model, ModelInfo *info, s32 otOfs, u16 mask, s32 extra, s32 base) {
    ModelScratch *sp = (ModelScratch *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 idx;

    p = model->parts;
    n = info->nparts;
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800B1228;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->S.t[0] = D_800B1228.t[0];
    sp->S.t[1] = D_800B1228.t[1];
    sp->S.t[2] = D_800B1228.t[2];
    for (n--; n != -1; p++, n--) {
        if (p->obj >= 0) {
            gte_SetRotMatrix(&sp->S);
            gte_SetTransMatrix(&sp->S);
            gte_ldlv0(p->world.t);
            gte_rtv0tr();
            gte_stlvnl(&sp->t);
            gte_ldclmv(&p->world.m[0][0]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][0]);
            gte_ldclmv(&p->world.m[0][1]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][1]);
            gte_ldclmv(&p->world.m[0][2]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][2]);
            gte_SetRotMatrix(&sp->R);
            gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
            idx = p->obj + base;
            gRenderGlobal.vtxSrc = ((TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4))->vert;
            if (mask == 0) {
                func_8005804C(idx, otOfs, (1 << p->obj) & extra);
            } else {
                func_80059198(idx, otOfs, mask, (1 << p->obj) & extra);
            }
        }
    }
}

/*
 * Projects a mesh's vertices with depth cue and gives each a colour by its flag bits (v->pad & mask):
 * one nibble selects a ramp entry added to grey 0x40; mask 0xFFFF sums all four nibbles' ramps,
 * clamped to 255. Unflagged vertices take o->col. The extra vertices are projected without colour.
 */
void func_80058E04(ColorObj *o, u16 mask, s32 extra) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    s32 n = o->mesh->nvert;
    CVECTOR *ramp;
    CVECTOR *e;
    s32 shift;
    s32 f;
    s32 k;
    s8 nib;
    s32 r;
    s32 g;
    s32 b;
    u32 c;

    if (mask == 0xF) {
        ramp = D_80090928;
        shift = 0;
    single:
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                e = &ramp[f >> shift];
                c = *(u32 *)e + 0x404040;
            } else {
                c = *(u32 *)&o->col;
            }
            *(u32 *)&p->col = c;
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else if (mask == 0xF0) {
        ramp = D_80090968;
        shift = 4;
        goto single;
    } else if (mask == 0xF00) {
        ramp = D_800909A8;
        shift = 8;
        goto single;
    } else if (mask == 0xF000) {
        ramp = D_800909E8;
        shift = 12;
        goto single;
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                k = 4;
                b = 0x40;
                g = 0x40;
                r = 0x40;
                ramp = D_80090928;
                for (; k != 0; k--) {
                    nib = f & 0xF;
                    f >>= 4;
                    if (nib != 0) {
                        e = &ramp[nib];
                        r += e->r;
                        g += e->g;
                        b += e->b;
                    }
                    ramp += 0x10;
                }
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->col;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
    if (gRenderGlobal.depthCue == 0) {
        p = gRenderGlobal.vtx;
        n = o->mesh->nvert;
        do {
            p->p = 0;
            p++;
        } while (--n);
    }
    if (extra != 0) {
        n = o->mesh->nextra;
        while (--n != -1) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p++;
        }
    }
}

void func_800590C4(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_800590E8(SVECTOR *v, CVECTOR *rgb, long p) {
    gte_ldsv(v);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_dpcl();
}

void func_8005911C(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80059140(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, CVECTOR *rgb, long p) {
    gte_ldv3(v0, v1, v2);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncdt();
}

void func_80059178(SVECTOR *v) {
    gte_stsv(v);
}

void func_80059198(u16 idx, s32 otOfs, u16 mask, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->near = 0;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_80058E04((ColorObj *)sp, mask, extra);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    if (extra != 0) {
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        sp->nprim = sp->obj->nprim;
    }
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x25: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            func_80059178(&sp->lit);
            func_800590E8(&sp->lit, &v0->col, v0->p);
            gte_strgb(&GT3P->r0);
            func_800590E8(&sp->lit, &v1->col, v1->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            gte_strgb(&GT3P->r1);
            func_800590E8(&sp->lit, &v2->col, v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            func_80059178(&sp->lit);
            func_800590E8(&sp->lit, &v0->col, v0->p);
            gte_strgb(&GT4P->r0);
            func_800590E8(&sp->lit, &v1->col, v1->p);
            gte_strgb(&GT4P->r1);
            func_800590E8(&sp->lit, &v2->col, v2->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            gte_strgb(&GT4P->r2);
            func_800590E8(&sp->lit, &v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x35: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8005911C((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_8005911C((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            gte_strgb(&GT3P->r1);
            func_8005911C((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x3D: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8005911C((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_8005911C((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_8005911C((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            gte_strgb(&GT4P->r2);
            func_8005911C((SVECTOR *)(sp->normal + k->nv[3].n), &v3->col, v3->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8005911C((SVECTOR *)(sp->normal + k->n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8005911C((SVECTOR *)(sp->normal + k->n), &sp->col, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80059140((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_800590C4(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_80059140((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->col, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            func_8005911C((SVECTOR *)(sp->normal + k->nv[3].n), &sp->col, v0->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_8005A330(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

/*
 * Projects n source vertices into the render global's vtx[] with clip codes, one vertex ahead:
 * vertex i + 1 goes through rtps while vertex i's results are copied out of the scratchpad.
 */
void func_8005A364(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    RenderScratchE *sp = (RenderScratchE *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat202_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_8005A330(v, &sp->sxy.w, &sp->dq, &sp->sz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    while (--n != 0) {
        gte_ldv0(v);
        gte_rtps();
#ifdef AC_NATIVE
        ac1_pgxp_capture_last(&next_pv);
        AC1_PGXP_PUT(p, cur_pv);
        cur_pv = next_pv;
#endif
        p->p = sp->dq;
        p->sz = sp->sz;
        p->sxy = sp->sxy.w;
#ifdef AC_NATIVE
        if (sp->sxy.h.x < -wide_m) {
            p->clip = 1;
        } else if (sp->sxy.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if (sp->sxy.h.x < 0) {
            p->clip = 1;
        } else if (sp->sxy.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if (sp->sxy.h.y < 0) {
            p->clip |= 4;
        } else if (sp->sxy.h.y > 240) {
            p->clip |= 8;
        }
        v++;
        p++;
        gte_stsxy(&sp->sxy.w);
        gte_stdp(&sp->dq);
        gte_stszotz(&sp->sz);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    p->p = sp->dq;
    p->sz = sp->sz;
    p->sxy = sp->sxy.w;
#ifdef AC_NATIVE
    if (sp->sxy.h.x < -wide_m) {
        p->clip = 1;
    } else if (sp->sxy.h.x > 320 + wide_m) {
        p->clip = 2;
    } else {
        p->clip = 0;
    }
#else
    if (sp->sxy.h.x < 0) {
        p->clip = 1;
    } else if (sp->sxy.h.x > 320) {
        p->clip = 2;
    } else {
        p->clip = 0;
    }
#endif
    if (sp->sxy.h.y < 0) {
        p->clip |= 4;
    } else if (sp->sxy.h.y > 240) {
        p->clip |= 8;
    }
}

void func_8005A57C(u16 idx, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    DrawBuf *db;
    RenderScratchE *sp = (RenderScratchE *)Ac1_Scratchpad;

    sp->col.r = sp->col.g = sp->col.b = 0x40;
    gte_ldrgb(&sp->col);
    sp->shift3 = 23;
    sp->shift4 = 11;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_8005A364(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    db = (DrawBuf *)D_801A5F24[0];
    sp->prim = (u8 *)db->unk8;
    sp->primEnd = db->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            goto quad;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
        tri:
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_ncct();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            goto tri;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            func_80058028(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_ncct();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            gte_nccs();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            gte_strgb(&GT4P->r3);
        quad:
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip) break;
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            *(u32 *)&FT3P->r0 = k->rgb;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            goto tri;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            if (v0->sz == 0 || v1->sz == 0 || v2->sz == 0 || v3->sz == 0) break;
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            *(u32 *)&FT4P->r0 = k->rgb;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            goto quad;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_8005AF90(DrawPart *p) {
    Material *cur;
    void *e;

    cur = NULL;
    for (; p->mtx != -1; p++) {
        if (cur != p->mat) {
            cur = p->mat;
            SetColorMatrix((MATRIX *)cur->color);
            SetBackColor(cur->back[0], cur->back[1], cur->back[2]);
            if (cur->fog != 0) {
                u32 f = cur->fog * 2;
                SetFogNearFar(f >> 5, f >> 3, 160);
            }
            gRenderGlobal.depthCue = cur->fog;
        }
        gte_SetLightMatrix(&cur->light[p->mtx]);
        gte_SetRotMatrix(&gRenderGlobal.mats[p->mtx]);
        gte_SetTransMatrix((MATRIX *)((u8 *)p - 0x14));
#ifdef AC_NATIVE
        {
            Area *ta = (Area *)p->model;
            VECTOR trel = { (ta->unk10 - gRenderGlobal.view.t[0]) << 2,
                            (ta->unk12 - gRenderGlobal.view.t[1]) << 2,
                            (ta->unk14 - gRenderGlobal.view.t[2]) << 2 };
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + p->mtx], &trel, 0.125);
        }
#endif
        e = gRenderGlobal.modelTable[p->model->unk1E];
        func_8005B1D0((u8 *)e + ((s32 *)e)[2] + 0xC, p->model->unk30 >> 28, 120);
#ifdef AC_NATIVE
        Gte_ClearPreciseTransform();
#endif
    }
}

void func_8005B124(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    if (gRenderGlobal.depthCue != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
            p->p = 0;
            p++;
        } while (--n);
    }
}

void func_8005B1D0(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    PktFT3 *t;
    PktFT4 *q;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_8005B124(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_80090A28 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x2C: {
            POLY_FT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            func_8005BDE0((SVECTOR *)(sp->normal + q->n), &sp->col, v0->p);
            prim = (POLY_FT4 *)sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode;
            break;
        }
        case 0x24: {
            POLY_FT3 *prim;

            t = (PktFT3 *)pkt;
            v0 = (ProjVtx *)(vbase + t->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + t->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + t->v[2]);
            if (v2->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            func_8005BDE0((SVECTOR *)(sp->normal + t->n), &sp->col, v0->p);
            prim = (POLY_FT3 *)sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->u0 = t->uv0;
            *(u32 *)&prim->u1 = t->uv1;
            *(u16 *)&prim->u2 = t->uv2;
            setlen(prim, 7);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode;
            break;
        }
        case 0x2D: {
            POLY_GT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = (POLY_GT4 *)sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&prim->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            gte_strgb(&prim->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            gte_strgb(&prim->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            prim->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r3);
            break;
        }
        case 0x25: {
            POLY_GT3 *prim;

            t = (PktFT3 *)pkt;
            v0 = (ProjVtx *)(vbase + t->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + t->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + t->v[2]);
            if (v2->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = (POLY_GT3 *)sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&prim->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            gte_strgb(&prim->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&prim->u0 = t->uv0;
            *(u32 *)&prim->u1 = t->uv1;
            *(u16 *)&prim->u2 = t->uv2;
            setlen(prim, 9);
            prim->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r2);
            break;
        }
        case 0x6C: {
            POLY_FT4 *prim;

            q = (PktFT4 *)pkt;
            v0 = (ProjVtx *)(vbase + q->v[0]);
            if (v0->sz == 0) break;
            func_8005BDE0((SVECTOR *)(sp->normal + q->n), &sp->col, v0->p);
            prim = (POLY_FT4 *)sp->prim;
            sp->prim += sizeof(POLY_FT4);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + q->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + q->v[3]);
            if (v3->sz == 0) break;
            *(u32 *)&prim->x0 = v0->sxy;
            *(u32 *)&prim->x1 = v1->sxy;
            *(u32 *)&prim->x2 = v2->sxy;
            *(u32 *)&prim->x3 = v3->sxy;
            *(u32 *)&prim->u0 = q->uv0;
            *(u32 *)&prim->u1 = q->uv1;
            *(u16 *)&prim->u2 = q->uv2;
            *(u16 *)&prim->u3 = q->uv3;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&prim->r0);
            prim->code = sp->hdr.b.mode & 0xBF;
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_8005BDBC(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8005BDE0(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8005BE04(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8005BE20(u16 idx, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    s32 otz;
    RenderScratchB *sp = (RenderScratchB *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_8005B124(sp->obj->vert, sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vert = gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x2C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v3->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                func_8005BDE0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &sp->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_FT4);
                *(u32 *)&FT4P->x0 = v0->sxy;
                *(u32 *)&FT4P->x1 = v1->sxy;
                *(u32 *)&FT4P->x2 = v2->sxy;
                *(u32 *)&FT4P->x3 = v3->sxy;
                *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
                *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
                *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
                *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
                setlen(prim, 9);
                gte_strgb(&FT4P->r0);
                FT4P->code = sp->hdr.b.mode & 0xFE;
            } else {
            quad_gt:
                func_8005BDE0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &v0->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_GT4);
                gte_strgb(&GT4P->r0);
                func_8005BE04(&v1->col, v1->p);
                *(u32 *)&GT4P->x0 = v0->sxy;
                *(u32 *)&GT4P->x1 = v1->sxy;
                *(u32 *)&GT4P->x2 = v2->sxy;
                *(u32 *)&GT4P->x3 = v3->sxy;
                gte_strgb(&GT4P->r1);
                func_8005BE04(&v2->col, v2->p);
                *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
                *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
                *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
                *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
                gte_strgb(&GT4P->r2);
                func_8005BE04(&v3->col, v3->p);
                setlen(prim, 12);
                GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
                gte_strgb(&GT4P->r3);
            }
        quad_otz:
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        case 0x24:
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            func_8005BDBC(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (sp->opz < 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd) == 0) {
                func_8005BDE0((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &sp->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_FT3);
                *(u32 *)&FT3P->x0 = v0->sxy;
                *(u32 *)&FT3P->x1 = v1->sxy;
                *(u32 *)&FT3P->x2 = v2->sxy;
                *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
                *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
                *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
                setlen(prim, 7);
                gte_strgb(&FT3P->r0);
                FT3P->code = sp->hdr.b.mode & 0xFE;
            } else {
                func_8005BDE0((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &v0->col, v0->p);
                prim = sp->prim;
                sp->prim += sizeof(POLY_GT3);
                gte_strgb(&GT3P->r0);
                func_8005BE04(&v1->col, v1->p);
                *(u32 *)&GT3P->x0 = v0->sxy;
                *(u32 *)&GT3P->x1 = v1->sxy;
                *(u32 *)&GT3P->x2 = v2->sxy;
                gte_strgb(&GT3P->r1);
                func_8005BE04(&v2->col, v2->p);
                *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
                *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
                *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
                setlen(prim, 9);
                GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
                gte_strgb(&GT3P->r2);
            }
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            if (otz < 0) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        case 0x6C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            if (v0->sz == 0) break;
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            if (v1->sz == 0) break;
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            if (v2->sz == 0) break;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v3->sz == 0) break;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) != 0) {
            goto quad_gt;
            }
            func_8005BDE0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &sp->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBE;
            goto quad_otz;
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

s32 func_8005C630(SVECTOR *v) {
    u16 *sp = (u16 *)Ac1_Scratchpad;
    s32 clip;
#ifdef AC_NATIVE
    s32 *sz;
#else
    long *sz;
#endif

    gte_ldv0(v);
    gte_rtps();
#ifdef AC_NATIVE
    gte_stsxy((s32 *)(Ac1_Scratchpad + 0x50));
    sz = (s32 *)(Ac1_Scratchpad + 0x54);
#else
    gte_stsxy((long *)(Ac1_Scratchpad + 0x50));
    sz = (long *)(Ac1_Scratchpad + 0x54);
#endif
    gte_stszotz(sz);
    clip = 0;
    if (*sz == 0) {
#ifdef AC_NATIVE
        gte_stlvnl((s32 *)(Ac1_Scratchpad + 0x40));
#else
        gte_stlvnl((long *)(Ac1_Scratchpad + 0x40));
#endif
        if (*(s32 *)(Ac1_Scratchpad + 0x48) < -0x2800) {
            return -1;
        }
        clip = 0x10;
    }

#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if ((s16)sp[0x28] < -wide_m) {
            clip |= 1;
        } else if ((s16)sp[0x28] >= 320 + wide_m) {
            clip |= 2;
        }
    }
#else
    if ((s16)sp[0x28] < 0) {
        clip |= 1;
    } else if ((s16)sp[0x28] >= 320) {
        clip |= 2;
    }
#endif

    if ((s16)sp[0x29] < 0) {
        clip |= 4;
    } else if ((s16)sp[0x29] >= 240) {
        clip |= 8;
    }
    return clip;
}

/* (fork) Whether the box from a to b may be on screen: its eight corners, built in the scratchpad,
   are projected (func_8005C630) and their outcodes ANDed; it is off screen once they all share
   one, and rejected when a corner is too far behind the camera (-1). */
s32 func_8005C710(SVECTOR *a, SVECTOR *b) {
    SVECTOR *v = (SVECTOR *)Ac1_Scratchpad;
    s32 r;
    s32 all;
    s16 t;

    t = a->vz;
    v[3].vz = t;
    v[2].vz = t;
    v[1].vz = t;
    v[0].vz = t;
    t = a->vx;
    v[0].vx = t;
    v[4].vx = t;
    t = a->vy;
    v[0].vy = t;
    v[4].vy = t;
    if ((r = func_8005C630(&v[0])) < 0) {
        return 0;
    }
    all = r;
    if (all == 0) {
        return 1;
    }
    t = b->vx;
    v[1].vx = t;
    v[5].vx = t;
    t = b->vy;
    v[1].vy = t;
    v[5].vy = t;
    if ((r = func_8005C630(&v[1])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = a->vx;
    v[2].vx = t;
    v[6].vx = t;
    t = b->vy;
    v[2].vy = t;
    v[6].vy = t;
    if ((r = func_8005C630(&v[2])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = b->vx;
    v[3].vx = t;
    v[7].vx = t;
    t = a->vy;
    v[3].vy = t;
    v[7].vy = t;
    if ((r = func_8005C630(&v[3])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    t = b->vz;
    v[7].vz = t;
    v[6].vz = t;
    v[5].vz = t;
    v[4].vz = t;
    if ((r = func_8005C630(&v[4])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C630(&v[5])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C630(&v[6])) < 0) {
        return 0;
    }
    all &= r;
    if (all == 0) {
        return 1;
    }
    if ((r = func_8005C630(&v[7])) < 0) {
        return 0;
    }
    all &= r;
    return all == 0;
}

/* FDAT_203's func_8005C2F4: an area the camera can see, drawn at once or listed near or far. */
void func_8005C904(Area *a, s32 flag, DrawPart **pA, DrawPart **pB, SVECTOR *cam) {
    VECTOR out;
    VECTOR rel;
    Material *mat;
    s32 m;
    s32 lod;
    s32 lights;
    s32 d;
    SVECTOR * __ptr32 *o;
    s32 n;
    s32 k;
    u16 u;

    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    if (func_8005C710((SVECTOR *)&a->unk18, (SVECTOR *)&a->unk20) != 0) {
        a->unk34 |= 0x1000000;
        mat = &gRenderGlobal.areas[*(u8 *)&a->flags];
        m = -a->unk16 & 3;
        rel.vx = (a->unk10 - cam->vx) << 2;
        rel.vy = (a->unk12 - cam->vy) << 2;
        rel.vz = (a->unk14 - cam->vz) << 2;
        if (flag == 0 && (a->flags & 0x2000)) {
            d = (a->unk34 >> 8) & 0xFFF0;
            if (!(a->unk18 - d < cam->vx && cam->vx < a->unk20 + d && a->unk1A - d < cam->vy && cam->vy < a->unk22 + d
                  && a->unk1C - d < cam->vz && cam->vz < a->unk24 + d)) {
                flag = 1;
            }
        }
        n = a->tmd + 0x104;
        gRenderGlobal.tmd = (u8 *)D_801A5F34[n] + ((s32 *)D_801A5F34[n])[2];
        lod = flag;
        if (((u32 *)gRenderGlobal.tmd)[2] < 2) {
            lod = 0;
        }
        o = (SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + lod * 8 - lod;
        gRenderGlobal.vtxSrc = o[0];
        lights = func_800674B0((VolObj *)a, *(u16 *)&o[1]);
                if (flag == 0 && a->unk18 - 0x514 < cam->vx && cam->vx < a->unk20 + 0x514 && a->unk1A - 0x514 < cam->vy
            && cam->vy < a->unk22 + 0x514 && a->unk1C - 0x514 < cam->vz && cam->vz < a->unk24 + 0x514) {
            SetColorMatrix((MATRIX *)mat->color);
            SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
            SetLightMatrix(&mat->light[m]);
            ApplyMatrixLV(&gRenderGlobal.mats[4], &rel, &out);
            SetRotMatrix(&gRenderGlobal.mats[4 + m]);
            SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 1.0);
#endif
            PGXP_SET_ZSCALE(4.0f);
            if (lights != 0) {
                func_80067EBC((u16)lod);
            } else {
                func_80068D18((u16)lod, a->flags >> 28);
            }
#ifdef AC_NATIVE
            Gte_ClearPreciseTransform();
#endif
            PGXP_SET_ZSCALE(0.5f);
            return;
        }
        ApplyMatrixLV(&gRenderGlobal.mats[0], &rel, &out);
        if (flag == 0) {
            if (lights != 0) {
                SetColorMatrix((MATRIX *)mat->color);
                SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
                SetLightMatrix(&mat->light[m]);
                if (mat->fog != 0) {
                    u32 f = mat->fog * 2;

                    SetFogNearFar(f >> 5, f >> 3, 160);
                }
                gRenderGlobal.depthCue = mat->fog;
                SetRotMatrix(&gRenderGlobal.mats[m]);
                SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
                ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 0.125);
#endif
                func_8005BE20((u16)lod, 0x78);
#ifdef AC_NATIVE
                Gte_ClearPreciseTransform();
#endif
            } else {
                DrawPart *p = *pA;

                p->t[0] = out.vx;
                p->t[1] = out.vy;
                p->t[2] = out.vz;
                p->mtx = m;
                p->mat = mat;
                p->model = (PartModel *)a;
                *pA = p + 1;
            }
            /* dead closing test: keeps cam (and an unset u16) live to here, so cam conflicts with the mats[0]
               address and takes s6; jump2 deletes it after allocation, and u's stack slot is the frame's gap */
            k = (s32)cam;
            if ((s32)cam != u) {
                k = 0;
            }
            k = 0;
        } else {
            if (lights != 0) {
                SetColorMatrix((MATRIX *)mat->color);
                SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
                SetLightMatrix(&mat->light[m]);
                SetRotMatrix(&gRenderGlobal.mats[m]);
                if (mat->fog != 0) {
                    u32 f = mat->fog * 2;

                    SetFogNearFar(f >> 5, f >> 3, 160);
                }
                gRenderGlobal.depthCue = mat->fog;
                SetTransMatrix((MATRIX *)((u8 *)&out - 0x14));
#ifdef AC_NATIVE
                ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + m], &rel, 0.125);
#endif
                func_80064684((u16)lod, 0x78);
#ifdef AC_NATIVE
                Gte_ClearPreciseTransform();
#endif
            } else {
                DrawPart *p = *pB;

                p->t[0] = out.vx;
                p->t[1] = out.vy;
                p->t[2] = out.vz;
                p->mtx = m;
                if (lod != 0) {
                    p->objOfs = 0x28;
                } else {
                    p->objOfs = 0xC;
                }
                p->mat = mat;
                p->model = (PartModel *)a;
                *pB = ++p;
            }
        }
    }
}

/* Draws what the camera's area sees: the area's parts (func_8005C904) into two draw lists on the stack,
   then each linked area's that is near enough (flag 0x1000: half the distance squared, >> 18, under
   unk34's low 12 bits) and not behind a door marked 0x100, with the areas seen in the two bitsets;
   the lists go to func_8005AF90 and func_800639D8. */
void func_8005CE3C(void) {
    SVECTOR cam;
    u8 unused[0x20];
    DrawPart listA[129];
    DrawPart listB[193];
    DrawPart *pA;
    DrawPart *pB;
    Area *a;
    s32 n;
    u16 *links;
    u16 *extra;
    s32 l;
    s32 f;

    pA = listA;
    pB = listB;
    a = (Area *)gRenderGlobal.area;
    if (a == NULL) {
        return;
    }
    cam.vx = gRenderGlobal.view.t[0];
    cam.vy = gRenderGlobal.view.t[1];
    cam.vz = gRenderGlobal.view.t[2];
    D_801987CC = -1;
    D_801987C8 = 2;
    PGXP_SET_ZSCALE(0.5f);
    func_8005C904(a, 0, &pA, &pB, &cam);
    l = a - (Area *)D_801D0B68;
    ((u32 *)gRenderGlobal.unkFrame)[l >> 5] = gRenderGlobal.visible[l >> 5] = 1 << (l & 0x1F);
    n = a->nlinks;
    links = a->links;
    extra = links + n - 1;
    while (--n != -1) {
        l = *links++;
        a = (Area *)&D_801D0B68[l & 0x1FF];
        if (a->flags & 0x1000) {
            VSCRATCH->vx = (cam.vx - a->unk10) >> 1;
            VSCRATCH->vy = (cam.vy - a->unk12) >> 1;
            VSCRATCH->vz = (cam.vz - a->unk14) >> 1;
            Square0(VSCRATCH, VSCRATCH);
            if ((VSCRATCH->vx + VSCRATCH->vy + VSCRATCH->vz) >> 18 >= (s32)(a->unk34 & 0xFFF)) {
                continue;
            }
        }
        ((u32 *)gRenderGlobal.unkFrame)[(l & 0x1FF) >> 5] |= 1 << (l & 0x1F);
        if ((l & 0x3800) && (((Area *)&D_801D0B68[extra[(l & 0x3800) >> 11]])->flags & 0x100)) {
            continue;
        }
        gRenderGlobal.visible[(l & 0x1FF) >> 5] |= 1 << (l & 0x1F);
        f = l & 0x4000;
        func_8005C904(a, f != 0, &pA, &pB, &cam);
    }
    pA->mtx = pB->mtx = -1;
    func_8005AF90(listA);
    func_800639D8(listB);
    PGXP_SET_ZSCALE(1.0f);
}

void func_8005D0F0(ColorRampSrc *src) {
    s32 flags = src->flags;
    CVECTOR *col = src->col;
    CVECTOR *dst = D_80090928;
    s32 i, j, t;

    for (i = 4; i != 0; i--) {
        if (flags & 0xF) {
            dst++;
            for (t = 0, j = 15; j != 0; j--) {
                gte_lddp(0x1000 - t);
                gte_ldcv(col);
                gte_gpf12();
                gte_stcv(dst);
                dst++;
                t += 6 + (t >> 1);
            }
        } else {
            dst += 16;
        }
        flags >>= 4;
        col++;
    }
}

/* Draws a part of a model at a world position in an area's light. A part with bit 7 draws under the view's own
   rotations (full, or halved within 0x1000); otherwise its rotation under the view's, as in func_8005D8B4. A model with
   skinning goes through func_80054750 and then the walks over the whole model, others straight to their part. Returns
   the scale it used. */
s32 func_8005D19C(u16 tmd, SVECTOR *pos, SVECTOR *rot, ModelInst * __ptr32 *model, s32 part, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                  ColorRampSrc *ramp, s32 mask, s32 area, s32 a13, s32 a14, s32 rxz, s32 ry) {
    SVECTOR rel;
    SVECTOR ang;
    MATRIX unused;
    VECTOR unused2;
    MATRIX m;
    s32 d;
    u8 *t;
    Material *mat;
    s32 ret;
    s32 lights;

    d = a13;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a14;
    }
    mat = &gRenderGlobal.areas[D_801D0B98[area].area];
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800B1228.t);
    if (part & 0x80) {
        part &= 0x7F;
        SetLightMatrix(mat);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            s32 *src = (s32 *)&gRenderGlobal.mats[8];
            s32 *dst = (s32 *)&D_800B1228;
            s32 i;

            for (i = 5; i != 0; i--) {
                *dst++ = *src++;
            }
            D_801987CC = 1;
            ret = 1;
            D_800B1228.t[0] <<= 1;
            D_800B1228.t[1] <<= 1;
            D_800B1228.t[2] <<= 1;
        } else {
            s32 *src = (s32 *)&gRenderGlobal.mats[9];
            s32 *dst = (s32 *)&D_800B1228;
            s16 *h;
            s32 i;
            s32 j;

            for (i = 5; i != 0; i--) {
                *dst++ = *src++;
            }
            h = D_800B1228.m[0];
            for (j = 9; j != 0; j--) {
                *h >>= 1;
                h++;
            }
            D_801987CC = 2;
            ret = 2;
            D_800B1228.t[0] <<= 2;
            D_800B1228.t[1] <<= 2;
            D_800B1228.t[2] <<= 2;
        }
    } else {
        if (ramp->flags != 0) {
            func_8005D0F0(ramp);
        }
        ang.vx = rot->vx;
        ang.vz = rot->vz;
        ang.vy = 0x800 - rot->vy;
        RotMatrixYXZ(&ang, &D_800B1228);
        MulMatrix0((MATRIX *)mat, &D_800B1228, &m);
        SetLightMatrix(&m);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            if (mat->fog != 0) {
                u32 f = mat->fog * 2;

                SetFogNearFar(f >> 4, f >> 2, 160);
            }
            gRenderGlobal.depthCue = mat->fog;
            MulMatrix2(&gRenderGlobal.viewQ, &D_800B1228);
            ret = 1;
            D_801987CC = 0;
        } else {
            if (mat->fog != 0) {
                u32 f = mat->fog * 2;

                SetFogNearFar(f >> 2, f, 160);
            }
            gRenderGlobal.depthCue = mat->fog;
            MulMatrix2(&gRenderGlobal.view, &D_800B1228);
            ret = 1;
            D_801987CC = 2;
            D_800B1228.t[0] <<= 2;
            D_800B1228.t[1] <<= 2;
            D_800B1228.t[2] <<= 2;
        }
    }
    PGXP_SET_ZSCALE_SHIFT(D_801987CC);
    if (t[5] != 0) {
        lights = func_80067AB4(pos, rxz, ry);
        if (func_80054750(model, tmd, part, a5, a6, a7, a8, a9) != 0) {
            if (lights == 0) {
                func_80058B04(*model, (ModelInfo *)t, d, ramp->flags, mask, 0);
            } else {
                func_800659EC(*model, (ModelInfo *)t, d, lights, ramp->flags, mask, 0);
            }
        }
    } else {
        lights = func_80067AB4(pos, rxz, ry);
        SetRotMatrix(&D_800B1228);
        SetTransMatrix(&D_800B1228);
        gRenderGlobal.vtxSrc = *((SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + part * 8 - part);
        if (lights == 0) {
            if (ramp->flags == 0) {
                func_8005804C((u16)part, d, mask & (1 << part));
            } else {
                func_80059198((u16)part, d, ramp->flags, mask & (1 << part));
            }
        } else {
            func_80064C3C((u16)part, d, lights, ramp->flags, mask & (1 << part));
        }
    }
    PGXP_SET_ZSCALE(1.0f);
    return ret;
}

/* Draws object idx of the current TMD unlit in one colour: its unlit textured packets (modes 0xA4, 0xAC)
   and its extra ones, on already projected vertices, with no back-face test. */
void func_8005D76C(s32 idx, CVECTOR *col, s32 otOfs) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchC *sp = (RenderScratchC *)Ac1_Scratchpad;

    sp->col = *col;
    sp->near = 0;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_80057F74(sp->obj->nvert + sp->obj->nextra);
    sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0xA4: {
            PktUT3 *k = (PktUT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = *(u32 *)&sp->col;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktUT4 *k = (PktUT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = *(u32 *)&sp->col;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

/* Draws a model's part at a world position: its rotation under the view's, the depth by which side of the
   camera's height it is on, its vertices from the TMD's object table. */
void func_8005DB10(s32 tmd, s32 part, SVECTOR *pos, SVECTOR *rot, s32 a4, s32 a5, s32 a6, s32 a7) {
    SVECTOR rel;
    SVECTOR ang;
    MATRIX m;
    VECTOR v;
    s32 d;
    u8 *t;

    d = a6;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a7;
    }
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800B1228.t);
    ang.vx = rot->vx;
    ang.vz = rot->vz;
    ang.vy = 0x800 - rot->vy;
    RotMatrixYXZ(&ang, &D_800B1228);
    func_8001462C(&D_800B1228, a4);
    MulMatrix2(&gRenderGlobal.viewQ, &D_800B1228);
    D_801987CC = 0;
    PGXP_SET_ZSCALE(1.0f);
    SetRotMatrix(&D_800B1228);
    SetTransMatrix(&D_800B1228);
    gRenderGlobal.vtxSrc = *((SVECTOR * __ptr32 *)gRenderGlobal.tmd + 3 + part * 8 - part);
    func_8005D76C(part, a5, d);
}

/* Sets up the matrices for a model drawn at a world position, or (flag) only a new position under the old rotation:
   the rotation under the view's, at a quarter scale when the object is within 0x1000 of the camera, the scale's
   shift kept in D_801987CC; then draws it (a4) with the depth by which side of the camera's height it is on. */
void func_8005DC7C(s8 flag, u16 tmd, SVECTOR *pos, SVECTOR *rot, s32 a4, s32 a5, s32 a6) {
    SVECTOR rel;
    SVECTOR ang;
    VECTOR unused;
    s32 d;
    u8 *t;

    d = a5;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a6;
    }
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    if (flag == 0) {
        gRenderGlobal.tmd = t + ((s32 *)t)[2];
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800B1228.t);
        ang.vx = rot->vx;
        ang.vz = rot->vz;
        ang.vy = 0x800 - rot->vy;
        RotMatrixYXZ(&ang, &D_800B1228);
        if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
            || rel.vz < -0x1000) {
            MulMatrix2(&gRenderGlobal.viewQ, &D_800B1228);
            D_801987CC = 0;
        } else {
            MulMatrix2(&gRenderGlobal.view, &D_800B1228);
            D_801987CC = 2;
            D_800B1228.t[0] <<= 2;
            D_800B1228.t[1] <<= 2;
            D_800B1228.t[2] <<= 2;
        }
    } else {
        ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800B1228.t);
        D_800B1228.t[0] <<= D_801987CC;
        D_800B1228.t[1] <<= D_801987CC;
        D_800B1228.t[2] <<= D_801987CC;
    }
    if (a4 != 0) {
        PGXP_SET_ZSCALE_SHIFT(D_801987CC);
        PGXP_SET_NO_ZBUF(1);
        func_80057C44(a4, t, d);
        PGXP_SET_NO_ZBUF(0);
        PGXP_SET_ZSCALE(1.0f);
    }
}

/* Draws a model at a world position in an area's light: the area's colours and lights, a colour ramp if it has one,
   the rotation under the view's (at a quarter scale when within 0x1000 of the camera, the fog pushed in to match), the
   depth by which side of the camera's height it is on, and either the plain walk or, with lights near, the lit one. */
void func_8005DEC4(u16 tmd, SVECTOR *pos, SVECTOR *rot, ModelInst *model, ColorRampSrc *ramp, s32 extra, s32 area, s32 a7, s32 a8,
                   s32 rxz, s32 ry) {
    SVECTOR rel;
    SVECTOR ang;
    VECTOR unused;
    MATRIX m;
    s32 d;
    u8 *t;
    Material *mat;
    s32 base;
    s32 lights;

    d = a7;
    rel.vx = pos->vx - gRenderGlobal.view.t[0];
    rel.vy = pos->vy - gRenderGlobal.view.t[1];
    rel.vz = pos->vz - gRenderGlobal.view.t[2];
    if (rel.vy <= 0) {
        d = a8;
    }
    mat = &gRenderGlobal.areas[D_801D0B98[area].area];
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    ApplyMatrix(&gRenderGlobal.view, &rel, (VECTOR *)D_800B1228.t);
    if (ramp->flags != 0) {
        func_8005D0F0(ramp);
    }
    ang.vx = rot->vx;
    ang.vz = rot->vz;
    ang.vy = 0x800 - rot->vy;
    RotMatrixYXZ(&ang, &D_800B1228);
    MulMatrix0((MATRIX *)mat, &D_800B1228, &m);
    SetLightMatrix(&m);
    if (rel.vx > 0x1000 || rel.vy > 0x1000 || rel.vz > 0x1000 || rel.vx < -0x1000 || rel.vy < -0x1000
        || rel.vz < -0x1000) {
        if (mat->fog != 0) {
            u32 f = mat->fog * 2;

            SetFogNearFar(f >> 4, f >> 2, 160);
        }
        gRenderGlobal.depthCue = mat->fog;
        MulMatrix2(&gRenderGlobal.viewQ, &D_800B1228);
        D_801987CC = 0;
        if (((s32 *)gRenderGlobal.tmd)[1] & 2) {
            if (((s32 *)gRenderGlobal.tmd)[1] & 1) {
                base = ((s32 *)gRenderGlobal.tmd)[0] * 2;
            } else {
                base = ((s32 *)gRenderGlobal.tmd)[0];
            }
        } else {
            base = 0;
        }
    } else {
        if (mat->fog != 0) {
            u32 f = mat->fog * 2;

            SetFogNearFar(f >> 2, f, 160);
        }
        gRenderGlobal.depthCue = mat->fog;
        MulMatrix2(&gRenderGlobal.view, &D_800B1228);
        base = 0;
        D_801987CC = 2;
        D_800B1228.t[0] <<= 2;
        D_800B1228.t[1] <<= 2;
        D_800B1228.t[2] <<= 2;
    }
    lights = func_80067AB4(pos, rxz, ry);
    PGXP_SET_ZSCALE_SHIFT(D_801987CC);
    if (lights == 0) {
        func_80058B04(model, (ModelInfo *)t, d, ramp->flags, extra, base);
    } else {
        func_800659EC(model, (ModelInfo *)t, d, lights, ramp->flags, extra, base);
    }
    PGXP_SET_ZSCALE(1.0f);
}

/* Sets up the lighting and matrices for a model drawn at the view's rotation and 0x1F4 ahead (rot, then
   the view), and draws TMD object 0 of tmd with depth 0x1F00. */
void func_8005E22C(u16 tmd, SVECTOR *rot, Material *mat) {
    MATRIX m;
    u8 *t;

    func_80013BE8(rot, &m);
    MulMatrix2(&gRenderGlobal.view, &m);
    SetRotMatrix(&m);
    m.t[0] = 0;
    m.t[1] = 0x1F4;
    m.t[2] = 0;
    SetTransMatrix(&m);
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    SetLightMatrix(mat);
    t = ((u8 * __ptr32 *)gRenderGlobal.unkC)[tmd];
    gRenderGlobal.tmd = t + ((s32 *)t)[2];
    gRenderGlobal.vtxSrc = ((SVECTOR * __ptr32 *)gRenderGlobal.tmd)[3];
    func_8005A57C(0, 0x1F00);
}

void func_8005E300(u16 tmd, SVECTOR *pos, Material *mat) {
    MATRIX rm;
    VECTOR v;
    s32 flag[3];
    u16 *s;
    s16 *d;
    s32 i;

    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    RotTrans(pos, &v, flag);
    v.vx >>= 2;
    v.vy >>= 2;
    v.vz >>= 2;
    SetTransMatrix((MATRIX *)((u8 *)&v - 0x14));
    s = (u16 *)gRenderGlobal.view.m[0];
    d = rm.m[0];
    i = 9;
    do {
        *d++ = *s++ * 2;
    } while (--i != 0);
    SetRotMatrix(&rm);
    SetColorMatrix((MATRIX *)mat->color);
    SetBackColor(mat->back[0], mat->back[1], mat->back[2]);
    SetLightMatrix(mat);
    gRenderGlobal.tmd = (u8 *)D_801A5F34[tmd] + ((s32 *)D_801A5F34[tmd])[2];
    gRenderGlobal.vtxSrc = ((SVECTOR * __ptr32 *)gRenderGlobal.tmd)[3];
    func_8005A57C(0, 0x1E00);
}

/* Draws a map object's red mark: when its area is drawn, it is within its range ahead of the camera and, for a
   directional one, faces the camera (func_800148E4); a sprite at its projected point, if that is on screen. */
void func_8005E434(MapObj *o) {
    VECTOR out;
    Vec2s p;
    s32 flag;
    s16 k = o->rot.pad;

    if (!(gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F)))) {
        return;
    }
    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    RotTrans(&o->pos, &out, &flag);
    if (out.vz > 0 && out.vz < o->unk22[2]) {
        struct {
            u16 clut;
            u16 tpage;
            u8 u;
            u8 v;
            u8 w;
            u8 h;
            u8 rgb[4];
        } tex = {0x7D10, 0x3E, 0xD0, 0x70, 0x28, 0x10, {0, 0x80, 0, 0}};

        if (o->unk22[3] != 0
            && func_800148E4(0x800 - o->rot.vy, ratan2(o->pos.vx - gRenderGlobal.view.t[0], o->pos.vz - gRenderGlobal.view.t[2]),
                             (s16)o->unk22[3]) == 0) {
            return;
        }
        p.x = (out.vx * 320) / out.vz;
        p.y = (out.vy * 320) / out.vz;
#ifdef AC_NATIVE
        {
            const s32 wide_m = fdat202_wide_margin();
            if (p.x >= -0xA0 - wide_m && p.x <= 0xA0 + wide_m && (u16)(p.y + 0x78) < 0xF1) {
                p.x += 0xA0;
                p.y += 0x78;
                func_80060B54(&p, (SprTex *)&tex, 0, (s32 *)tex.rgb, 0x10, 2);
            }
        }
#else
        if ((u16)(p.x + 0xA0) < 0x141 && (u16)(p.y + 0x78) < 0xF1) {
            p.x += 0xA0;
            p.y += 0x78;
            func_80060B54(&p, (SprTex *)&tex, 0, (s32 *)tex.rgb, 0x10, 2);
        }
#endif
    }
}

/* Draws a gouraud rectangle (x0, y0)-(x1, y1) with corner colours c0..c3 (a POLY_G4 into the packet
   buffer) at depth z of the ordering table; unless abr is -1, semi-transparent, with a draw mode for
   that blend (as func_8005E7D8 does for a flat one). */
void func_8005E604(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *c0, CVECTOR *c1, CVECTOR *c2, CVECTOR *c3, s32 z,
                   s32 abr) {
    POLY_G4 *p;
    DR_MODE *dm;
    u32 *ot;

    p = (POLY_G4 *)D_801A5F24[0]->unk8;
    ot = gRenderGlobal.ot + z;
    D_801A5F24[0]->unk8 = (s32)p + sizeof(POLY_G4);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)c0;
    *(u32 *)&p->r1 = *(u32 *)c1;
    *(u32 *)&p->r2 = *(u32 *)c2;
    *(u32 *)&p->r3 = *(u32 *)c3;
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setlen(p, 8);
    setcode(p, 0x38);
    if (abr != -1) {
        setcode(p, 0x3A);
    }
    addPrim(ot, p);
    if (abr == -1) {
        return;
    }
    dm = (DR_MODE *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)dm + sizeof(DR_MODE);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    SetDrawMode(dm, 0, 0, (abr & 3) << 5, NULL);
    addPrim(ot, dm);
}

/* Draws a flat rectangle (x0, y0)-(x1, y1) in col (a POLY_F4 into the packet buffer) at depth z of
   the ordering table; unless abr is -1, semi-transparent, with a draw mode for that blend. */
void func_8005E7D8(s32 x0, s32 y0, s32 x1, s32 y1, CVECTOR *col, s32 z, s32 abr) {
    POLY_F4 *p;
    DR_MODE *dm;
    u32 *ot;

    p = (POLY_F4 *)D_801A5F24[0]->unk8;
    ot = gRenderGlobal.ot + z;
    D_801A5F24[0]->unk8 = (s32)p + sizeof(POLY_F4);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)col;
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setlen(p, 5);
    setcode(p, 0x28);
    if (abr != -1) {
        setcode(p, 0x2A);
    }
    addPrim(ot, p);
    if (abr == -1) {
        return;
    }
    dm = (DR_MODE *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)dm + sizeof(DR_MODE);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    SetDrawMode(dm, 0, 0, (abr & 3) << 5, NULL);
    addPrim(ot, dm);
}

/* Reads three bytes (r, g, b) from a byte stream into c; returns the stream after them. */
u8 *func_8005E97C(u8 *s, CVECTOR *c) {
    c->r = *s++;
    c->g = *s++;
    c->b = *s++;
    return s;
}

/* Draws a w x h textured sprite at pos (a POLY_FT4 into the packet buffer: the texture rectangle t,
   colour col, code flags | 0x2C) at depth z of the ordering table. */
void func_8005E9A8(s16 *pos, SprTex *t, CVECTOR *col, s32 z, s32 flags, s32 w, s32 h) {
    POLY_FT4 *p;
    u32 *ot;

    ot = gRenderGlobal.ot + z;
    p = (POLY_FT4 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)p + sizeof(POLY_FT4);
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    *(u32 *)&p->r0 = *(u32 *)col;
    p->clut = t->clut;
    p->tpage = t->tpage;
    p->x0 = pos[0];
    p->y0 = pos[1];
    p->x1 = pos[0] + w;
    p->y1 = pos[1];
    p->x2 = pos[0];
    p->y2 = pos[1] + h;
    p->x3 = pos[0] + w;
    p->y3 = pos[1] + h;
    p->u0 = t->u;
    p->v0 = t->v;
    p->u1 = t->u + t->w;
    p->v1 = t->v;
    p->u2 = t->u;
    p->v2 = t->v + t->h;
    p->u3 = t->u + t->w;
    p->v3 = t->v + t->h;
    setlen(p, 9);
    setcode(p, flags | 0x2C);
    addPrim(ot, p);
}

/* Paints the sky behind everything: a horizon line from the camera's matrix (D_8008E4EC turned; arg0 >> 9
   lower), the sky above it (flags 1: flat from c0 then a c0-c1 gradient), the ground below (flags 4, c2),
   and with flags 2 a strip of cloud sprites (0x20 or, with flags 8, 0x40 high) that scrolls with the
   camera's heading. c0-c2 are read from colors. */
void func_8005EB50(s32 arg0, u8 flags, u8 *colors) {
    VECTOR out;
    CVECTOR c0;
    CVECTOR c1;
    CVECTOR c2;
    s16 pos[2];
    s32 y;
    s32 horizon;
    s32 h;
    SprTex *t;
    s32 g;
    u8 *row;
    s32 frac;
    s32 ang;
    s32 k;
    s16 *p;
    CVECTOR *col;

    colors = func_8005E97C(colors, &c0);
    colors = func_8005E97C(colors, &c1);
    func_8005E97C(colors, &c2);
    ApplyMatrix(&gRenderGlobal.mats[9], &D_8008E4EC, &out);
    arg0 >>= 9;
    if (out.vz < 0x400) {
        y = -0x100;
        if (out.vy > 0) {
            y = 0x100;
        }
    } else {
        y = (out.vy * 320) / out.vz;
    }
    k = y + 0x7A;
    horizon = k + arg0;
    y = horizon;
    if (flags & 2) {
        if (flags & 8) {
            h = 0x40;
            t = &D_8008E500;
            y = horizon - 0x3F;
        } else {
            h = 0x20;
            t = &D_8008E4F4;
        }
    }
    g = y - 0x180;
#ifdef AC_NATIVE
    {
        const s32 wide_m = fdat202_wide_margin();
        if (g > 0 && (flags & 1)) {
            if (g >= 0x200) {
                g = 0x1FF;
            }
            func_8005E7D8(-wide_m, 0, 0x140 + wide_m, g, &c0, 0x1FFF, -1);
        }
        if (horizon > 0) {
            if (horizon - h < 0xF0 && (flags & 2)) {
                pos[1] = horizon - h;
                ang = ratan2(gRenderGlobal.cam.ang.vx - gRenderGlobal.cam.pos.vx,
                             gRenderGlobal.cam.ang.vz - gRenderGlobal.cam.pos.vz) >> 1;
                if (wide_m > 0) {
                    s32 ang_start = (ang - wide_m) & 0x1FF;
                    s32 idx = ang_start >> 7;
                    s32 u = ang_start & 0x7F;
                    s32 rem = 0x140 + 2 * wide_m;
                    pos[0] = (s16)(-wide_m);
                    p = pos;
                    col = &D_8008E50C;
                    while (rem > 0) {
                        s32 sw = 0x80 - u;
                        if (sw > rem) {
                            sw = rem;
                        }
                        t->u = (u8)u;
                        t->w = (u8)sw;
                        t->v = D_8008E510[idx & 3];
                        func_8005E9A8(p, t, col, 0x1FFF, 0, sw, h);
                        pos[0] += (s16)sw;
                        rem -= sw;
                        u = 0;
                        idx++;
                    }
                } else {
                    frac = ang & 0x1FF;
                    row = &D_8008E510[frac >> 7];
                    frac = ang & 0x7F;
                    pos[0] = 0;
                    t->u = frac;
                    t->w = -0x80 - frac;
                    t->v = *row++;
                    p = pos;
                    col = &D_8008E50C;
                    func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                    pos[0] += t->w;
                    t->u = 0;
                    t->w = 0x80;
                    t->v = *row;
                    func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                    pos[0] += 0x80;
                    row++;
                    if (frac < 0x40) {
                        t->w = frac + 0x40;
                        t->v = *row;
                        func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                    } else {
                        t->v = *row++;
                        func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                        pos[0] += 0x80;
                        t->w = frac - 0x40;
                        t->v = *row;
                        func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                    }
                }
            }
            if (g < 0xF0 && (flags & 1)) {
                if (g < 0) {
                    g = 0;
                }
                func_8005E604(-wide_m, g, 0x140 + wide_m, y, &c0, &c0, &c1, &c1, 0x1FFF, -1);
            }
        }
        if (horizon < 0xF0 && (flags & 4)) {
            if (horizon < 0) {
                horizon = 0;
            }
            func_8005E7D8(-wide_m, horizon, 0x140 + wide_m, 0xF0, &c2, 0x1FFF, -1);
        }
    }
#else
    if (g > 0 && (flags & 1)) {
        if (g >= 0x200) {
            g = 0x1FF;
        }
        func_8005E7D8(0, 0, 0x140, g, &c0, 0x1FFF, -1);
    }
    if (horizon > 0) {
        if (horizon - h < 0xF0 && (flags & 2)) {
            pos[1] = horizon - h;
            ang = ratan2(gRenderGlobal.cam.ang.vx - gRenderGlobal.cam.pos.vx,
                         gRenderGlobal.cam.ang.vz - gRenderGlobal.cam.pos.vz) >> 1;
            frac = ang & 0x1FF;
            row = &D_8008E510[frac >> 7];
            frac = ang & 0x7F;
            pos[0] = 0;
            t->u = frac;
            t->w = -0x80 - frac;
            t->v = *row++;
            p = pos;
            col = &D_8008E50C;
            func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
            pos[0] += t->w;
            t->u = 0;
            t->w = 0x80;
            t->v = *row;
            func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
            pos[0] += 0x80;
            row++;
            if (frac < 0x40) {
                t->w = frac + 0x40;
                t->v = *row;
                func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
            } else {
                t->v = *row++;
                func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
                pos[0] += 0x80;
                t->w = frac - 0x40;
                t->v = *row;
                func_8005E9A8(p, t, col, 0x1FFF, 0, t->w, h);
            }
        }
        if (g < 0xF0 && (flags & 1)) {
            if (g < 0) {
                g = 0;
            }
            func_8005E604(0, g, 0x140, y, &c0, &c0, &c1, &c1, 0x1FFF, -1);
        }
    }
    if (horizon < 0xF0 && (flags & 4)) {
        if (horizon < 0) {
            horizon = 0;
        }
        func_8005E7D8(0, horizon, 0x140, 0xF0, &c2, 0x1FFF, -1);
    }
#endif
}

/*
 * Draws one segment of a 3D line as a semi-transparent LINE_F2 with its own DR_MODE. Endpoint a was
 * projected by the previous segment; b is projected here (sp->reuse = 0) or restored from the node
 * (sp->reuse = 1, the second half of a split). A segment with an endpoint nearer than z 0x141 is
 * halved, up to sp->depth times; at the last level it is dropped when an end is nearer than 0x10.
 */
void func_8005EF38(LineNode *n) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    LineNode *c;
    u8 *prim;
    s32 otz;

    if (sp->reuse == 0) {
        n->sxy = sp->sxyB;
        n->sz = sp->szB;
        gte_ldv0(&n->b);
        gte_rtps();
        gte_stsxy(&sp->sxyB);
        gte_stszotz(&sp->szB);
    } else {
        sp->sxyA = sp->sxyB;
        sp->szA = sp->szB;
        {
            s32 a = n->sxy;
            s32 b = n->sz;

            sp->sxyB = a;
            sp->szB = b;
        }
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        if (sp->depth == 0) {
            if (sp->szA >= 0x10 && sp->szB >= 0x10) {
                goto draw;
            }
            return;
        }
        sp->depth--;
        c = n + 1;
        c->a = n->a;
        c->b.vx = (n->a.vx + n->b.vx) >> 1;
        c->b.vy = (n->a.vy + n->b.vy) >> 1;
        c->b.vz = (n->a.vz + n->b.vz) >> 1;
        sp->reuse = 0;
        func_8005EF38(c);
        c->a = c->b;
        c->b = n->b;
        sp->reuse = 1;
        func_8005EF38(c);
        sp->depth++;
        return;
    }
draw:
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(LINE_F2));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    ((LINE_F2 *)prim)->xy0 = sp->sxyA;
    ((LINE_F2 *)prim)->xy1 = sp->sxyB;
    *(u32 *)&((LINE_F2 *)prim)->r0 = sp->rgb;
    setlen(prim, 3);
    ((LINE_F2 *)prim)->code = 0x42;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
    {
        u8 *dm;

        dm = (u8 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)(dm + sizeof(DR_MODE));
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        SetDrawMode((DR_MODE *)dm, 0, 1, sp->tpage, NULL);
        if (otz >= 0) {
            addPrim(sp->ot + otz, dm);
        }
    }
}

/*
 * Draws a thin 3D line from a to b (both already projected into the scratchpad by the caller):
 * through func_8005EF38 split in two levels when an end is near, else as one LINE_F2 + DR_MODE.
 */
void func_8005F2CC(SVECTOR *a, SVECTOR *b, SprTex *tex, u32 *rgb) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 otz;

    if (sp->szA < 0x141 || sp->szB < 0x141) {
        sp->depth = 2;
        sp->rgb = *rgb;
        sp->node[0].a = *a;
        sp->node[0].b.vx = (a->vx + b->vx) >> 1;
        sp->node[0].b.vy = (a->vy + b->vy) >> 1;
        sp->node[0].b.vz = (a->vz + b->vz) >> 1;
        sp->tpage = tex->tpage;
        sp->reuse = 0;
        func_8005EF38(&sp->node[0]);
        sp->node[0].a = sp->node[0].b;
        sp->node[0].b = *b;
        sp->reuse = 1;
        func_8005EF38(&sp->node[0]);
        return;
    }
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(LINE_F2));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    ((LINE_F2 *)prim)->xy0 = sp->sxyA;
    ((LINE_F2 *)prim)->xy1 = sp->sxyB;
    *(u32 *)&((LINE_F2 *)prim)->r0 = *rgb;
    setlen(prim, 3);
    ((LINE_F2 *)prim)->code = 0x42;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
    {
        u8 *dm;

        dm = (u8 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)(dm + sizeof(DR_MODE));
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        SetDrawMode((DR_MODE *)dm, 0, 1, tex->tpage, NULL);
        if (otz >= 0) {
            addPrim(sp->ot + otz, dm);
        }
    }
}

/*
 * func_8005EF38 for beams: each segment becomes a semi-transparent FT4 (code 0x2E) of half-width
 * sp->width * 80 / z across the screen-space direction, continuing from the previous segment's far
 * corners (sp->prev). The texture's v runs along the beam from the nodes' ca / cb. One side of the
 * width is pulled in by a pixel (q = p - sign(p)) so neighbouring halves don't overlap.
 */
void func_8005F5DC(LineNode *n) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    LineNode *c;
    u8 *prim;
    s32 dx;
    s32 dy;
    s32 len;
    s32 px;
    s32 py;
    s32 qx;
    s32 qy;
    s32 rx;
    s32 ry;
    s32 sx;
    s32 sy;
    s32 otz;

    if (sp->reuse == 0) {
        n->sxy = sp->sxyB;
        n->sz = sp->szB;
        gte_ldv0(&n->b);
        gte_rtps();
        gte_stsxy(&sp->sxyB);
        gte_stszotz(&sp->szB);
    } else {
        sp->sxyA = sp->sxyB;
        sp->szA = sp->szB;
        {
            s32 a = n->sxy;
            s32 b = n->sz;

            sp->sxyB = a;
            sp->szB = b;
        }
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        if (sp->depth == 0) {
            if (sp->szA >= 0x10 && sp->szB >= 0x10) {
                goto draw;
            }
            return;
        }
        sp->depth--;
        c = n + 1;
        c->a = n->a;
        c->b.vx = (n->a.vx + n->b.vx) >> 1;
        c->b.vy = (n->a.vy + n->b.vy) >> 1;
        c->ca = n->ca;
        c->b.vz = (n->a.vz + n->b.vz) >> 1;
        c->cb = (n->ca + n->cb) >> 1;
        sp->reuse = 0;
        func_8005F5DC(c);
        c->a = c->b;
        c->b = n->b;
        c->ca = c->cb;
        c->cb = n->cb;
        sp->reuse = 1;
        func_8005F5DC(c);
        sp->depth++;
        return;
    }
draw:
    dx = (s16)LINE_X(sp->sxyB) - (s16)LINE_X(sp->sxyA);
    dy = (s16)LINE_Y(sp->sxyB) - (s16)LINE_Y(sp->sxyA);
    len = SquareRoot0(dx * dx + dy * dy);
    if (len == 0) {
        len = 1;
    }
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    if (sp->prev == NULL) {
        px = (dx * (((s16)sp->width * 80) / sp->szA)) / len;
        py = (dy * (((s16)sp->width * 80) / sp->szA)) / len;
        if (px > 0) {
            qx = px - 1;
        } else {
            qx = px;
            if (qx < 0) {
                qx++;
            }
        }
        if (py <= 0) {
            if (py < 0) {
                qy = py + 1;
            } else {
                qy = py;
            }
        } else {
            qy = py - 1;
        }
        FT4P->x0 = LINE_X(sp->sxyA) - qy;
        FT4P->y0 = LINE_Y(sp->sxyA) + px;
        FT4P->x1 = LINE_X(sp->sxyA) + py;
        FT4P->y1 = LINE_Y(sp->sxyA) - qx;
    } else {
        *(u32 *)&FT4P->x0 = *(u32 *)&((POLY_FT4 *)sp->prev)->x2;
        *(u32 *)&FT4P->x1 = *(u32 *)&((POLY_FT4 *)sp->prev)->x3;
    }
    rx = (dx * (((s16)sp->width * 80) / sp->szB)) / len;
    ry = (dy * (((s16)sp->width * 80) / sp->szB)) / len;
    sp->prev = prim;
    if (rx <= 0) {
        if (rx < 0) {
            sx = rx + 1;
        } else {
            sx = rx;
        }
    } else {
        sx = rx - 1;
    }
    if (ry <= 0) {
        if (ry < 0) {
            sy = ry + 1;
        } else {
            sy = ry;
        }
    } else {
        sy = ry - 1;
    }
    FT4P->x2 = LINE_X(sp->sxyB) - sy;
    FT4P->y2 = LINE_Y(sp->sxyB) + rx;
    FT4P->x3 = LINE_X(sp->sxyB) + ry;
    FT4P->y3 = LINE_Y(sp->sxyB) - sx;
    *(u32 *)&FT4P->r0 = sp->rgb;
    FT4P->clut = sp->clut;
    FT4P->tpage = sp->tpage;
    FT4P->u0 = FT4P->u2 = sp->u0;
    FT4P->u1 = FT4P->u3 = sp->u1;
    FT4P->v0 = FT4P->v1 = n->ca;
    FT4P->v2 = FT4P->v3 = n->cb;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
}

/*
 * Draws a textured beam from a to b, width at z = 80 given by width (0 also draws func_8005F2CC's
 * thin line). Near beams go through func_8005F5DC split in two levels (texture v runs down the
 * rectangle's height); far ones are one quad, at least a pixel wide. Sorted at OT depth 100 when
 * above the camera, else 120.
 */
void func_8005FB90(SVECTOR *a, SVECTOR *b, SprTex *tex, u32 *rgb, s32 width) {
    LineScratch *sp = (LineScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 dx;
    s32 dy;
    s32 len;
    s32 px;
    s32 py;
    s32 qx;
    s32 qy;
    s32 rx;
    s32 ry;
    s32 sx;
    s32 sy;
    s32 otz;

    if (gRenderGlobal.view.t[1] >= ((a->vy + b->vy) >> 1)) {
        sp->ot = gRenderGlobal.ot + 120;
    } else {
        sp->ot = gRenderGlobal.ot + 100;
    }
    gte_ldv0(a);
    gte_rtps();
    gte_stsxy(&sp->sxyA);
    gte_stszotz(&sp->szA);
    gte_ldv0(b);
    gte_rtps();
    gte_stsxy(&sp->sxyB);
    gte_stszotz(&sp->szB);
    if (sp->szA == 0 && sp->szB == 0) {
        return;
    }
    if (width == 0) {
        func_8005F2CC(a, b, tex, rgb);
    }
    if (sp->szA < 0x141 || sp->szB < 0x141) {
        sp->prev = NULL;
        sp->depth = 2;
        sp->width = width;
        sp->clut = tex->clut;
        sp->tpage = tex->tpage;
        sp->u0 = tex->u;
        sp->u1 = tex->u + tex->w;
        sp->node[0].ca = tex->v;
        sp->node[0].cb = tex->v + (tex->h >> 1);
        sp->rgb = *rgb;
        sp->node[0].a = *a;
        sp->node[0].b.vx = (a->vx + b->vx) >> 1;
        sp->node[0].b.vy = (a->vy + b->vy) >> 1;
        sp->node[0].b.vz = (a->vz + b->vz) >> 1;
        sp->reuse = 0;
        func_8005F5DC(&sp->node[0]);
        sp->node[0].ca = sp->node[0].cb;
        sp->node[0].cb = tex->v + tex->h;
        sp->node[0].a = sp->node[0].b;
        sp->node[0].b = *b;
        sp->reuse = 1;
        func_8005F5DC(&sp->node[0]);
        return;
    }
    dx = (s16)LINE_X(sp->sxyB) - (s16)LINE_X(sp->sxyA);
    dy = (s16)LINE_Y(sp->sxyB) - (s16)LINE_Y(sp->sxyA);
    len = SquareRoot0(dx * dx + dy * dy);
    if (len == 0) {
        len = 1;
    }
    px = (dx * ((width * 80) / sp->szA)) / len;
    py = (dy * ((width * 80) / sp->szA)) / len;
    if (px == 0 && py == 0) {
        if (ABS(dx) > ABS(dy)) {
            if (dx >= 0) {
                px = 1;
            } else {
                px = -1;
            }
        } else {
            if (dy >= 0) {
                py = 1;
            } else {
                py = -1;
            }
        }
    }
    if (px > 0) {
        qx = px - 1;
    } else {
        qx = px;
        if (qx < 0) {
            qx++;
        }
    }
    if (py <= 0) {
        if (py < 0) {
            qy = py + 1;
        } else {
            qy = py;
        }
    } else {
        qy = py - 1;
    }
    rx = (dx * ((width * 80) / sp->szB)) / len;
    ry = (dy * ((width * 80) / sp->szB)) / len;
    if (rx == 0 && ry == 0) {
        if (ABS(dx) > ABS(dy)) {
            if (dx >= 0) {
                rx = 1;
            } else {
                rx = -1;
            }
        } else {
            if (dy >= 0) {
                ry = 1;
            } else {
                ry = -1;
            }
        }
    }
    if (rx > 0) {
        sx = rx - 1;
    } else {
        sx = rx;
        if (sx < 0) {
            sx++;
        }
    }
    if (ry <= 0) {
        if (ry < 0) {
            sy = ry + 1;
        } else {
            sy = ry;
        }
    } else {
        sy = ry - 1;
    }
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    FT4P->x0 = LINE_X(sp->sxyA) - qy;
    FT4P->y0 = LINE_Y(sp->sxyA) + px;
    FT4P->x1 = LINE_X(sp->sxyA) + py;
    FT4P->y1 = LINE_Y(sp->sxyA) - qx;
    FT4P->x2 = LINE_X(sp->sxyB) - sy;
    FT4P->y2 = LINE_Y(sp->sxyB) + rx;
    FT4P->x3 = LINE_X(sp->sxyB) + ry;
    FT4P->y3 = LINE_Y(sp->sxyB) - sx;
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = (sp->szA + sp->szB) >> 2;
    if (otz >= 0) {
        addPrim(sp->ot + otz, prim);
    }
}

/*
 * Draws a screen-facing textured quad (code 0x2E, semi-transparent) centred on pos. Its half-size
 * is size * 80 / z; bit 0x800 of size halves the height.
 */
void func_8006023C(SVECTOR *pos, SprTex *tex, u32 *rgb, u32 size, s32 otOfs) {
    QuadScratch *sp = (QuadScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 w;
    s32 h;
    s32 otz;

    sp->ot = gRenderGlobal.ot + otOfs;
    gte_ldv0(pos);
    gte_rtps();
    gte_stsxy(&sp->sx);
    gte_stszotz(&sp->sz);
    if (sp->sz == 0) {
        return;
    }
    if (size & 0x800) {
        w = (s32)((size & 0x7FF) * 80) / sp->sz;
        h = w >> 1;
    } else {
        h = (s32)(size * 80) / sp->sz;
        w = h;
    }
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    FT4P->x0 = sp->sx - w;
    FT4P->y0 = sp->sy - h;
    FT4P->x1 = sp->sx + w;
    FT4P->y1 = sp->sy - h;
    FT4P->x2 = sp->sx - w;
    FT4P->y2 = sp->sy + h;
    FT4P->x3 = sp->sx + w;
    FT4P->y3 = sp->sy + h;
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    setlen(prim, 9);
    FT4P->code = 0x2E;
    otz = sp->sz >> 1;
    if (otz < 0) {
        return;
    }
    addPrim(sp->ot + otz, prim);
}

/*
 * Draws a camera-facing textured quad (code 0x2E) standing on pos: 2w wide and h tall, with its
 * bottom edge at pos, built in camera space under the mats[8] rotation.
 */
void func_800604B8(SVECTOR *pos, SprTex *tex, s32 w, s32 h, s32 otOfs) {
    BoardScratch *sp = (BoardScratch *)Ac1_Scratchpad;
    u8 *prim;
    s32 otz;

    sp->ot = gRenderGlobal.ot + otOfs;
    RotTrans(pos, &sp->t, &sp->flag);
    SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
    SetRotMatrix(&gRenderGlobal.mats[8]);
    prim = (u8 *)D_801A5F24[0]->unk8;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    sp->c[0].vx = sp->c[2].vx = -w;
    sp->c[1].vx = sp->c[3].vx = w;
    sp->c[0].vy = sp->c[1].vy = -h;
    sp->c[0].vz = sp->c[1].vz = sp->c[2].vz = sp->c[3].vz = 0;
    sp->c[2].vy = sp->c[3].vy = 0;
    gte_ldv3(&sp->c[0], &sp->c[1], &sp->c[2]);
    gte_rtpt();
    FT4P->u0 = tex->u;
    FT4P->v0 = tex->v;
    FT4P->u1 = tex->u + tex->w;
    FT4P->v1 = tex->v;
    FT4P->u2 = tex->u;
    FT4P->v2 = tex->v + tex->h;
    FT4P->u3 = tex->u + tex->w;
    FT4P->v3 = tex->v + tex->h;
    gte_stszotz(&otz);
    if (otz != 0) {
        gte_stsxy3(&FT4P->x0, &FT4P->x1, &FT4P->x2);
        gte_ldv0(&sp->c[3]);
        gte_rtps();
        *(u32 *)&FT4P->r0 = tex->rgb;
        FT4P->clut = tex->clut;
        FT4P->tpage = tex->tpage;
        gte_stsxy(&FT4P->x3);
        setlen(prim, 9);
        FT4P->code = 0x2E;
        otz >>= 1;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    } else {
        D_801A5F24[0]->unk8 -= sizeof(POLY_FT4);
    }
}

s32 func_800607C4(SVECTOR *v0, s32 *sxy) {
    s32 otz;

    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stszotz(&otz);
    return otz;
}

/*
 * Draws a flat textured square (or, with tex->tri set, a triangle) of half-size s at pos, turned by
 * rot under the camera's view matrix, in mid-grey at OT depth 100 + z / 2.
 */
void func_80060800(SVECTOR *pos, SVECTOR *rot, FaceTex *tex, s32 s) {
    FaceScratch *sp = (FaceScratch *)Ac1_Scratchpad;
    s32 otz;

    sp->ot = gRenderGlobal.ot + 100;
    gte_ldv0(pos);
    gte_rtv0tr();
    gte_stlvnl(sp->m.t);
    RotMatrixYXZ(rot, &sp->m);
    MulMatrix2(&gRenderGlobal.view, &sp->m);
    SetRotMatrix(&sp->m);
    SetTransMatrix(&sp->m);
    if (tex->tri == 0) {
        u8 *prim;

        prim = (u8 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        *(u32 *)&FT4P->u0 = tex->uv0;
        *(u32 *)&FT4P->u1 = tex->uv1;
        *(u16 *)&FT4P->u2 = tex->uv2;
        *(u16 *)&FT4P->u3 = tex->uv3;
        *(u32 *)&FT4P->r0 = 0x808080;
        sp->v.vz = 0;
        sp->v.vx = sp->v.vy = -s;
        otz = func_800607C4(&sp->v, (s32 *)&FT4P->x0) >> 1;
        sp->v.vx = s;
        func_800607C4(&sp->v, (s32 *)&FT4P->x1);
        sp->v.vy = s;
        func_800607C4(&sp->v, (s32 *)&FT4P->x3);
        sp->v.vx = -s;
        func_800607C4(&sp->v, (s32 *)&FT4P->x2);
        setlen(prim, 9);
        FT4P->code = 0x2C;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    } else {
        u8 *prim;

        prim = (u8 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT3));
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        *(u32 *)&FT3P->u0 = tex->uv0;
        *(u32 *)&FT3P->u1 = tex->uv1;
        *(u16 *)&FT3P->u2 = tex->uv2;
        *(u32 *)&FT3P->r0 = 0x808080;
        sp->v.vz = 0;
        sp->v.vx = 0;
        sp->v.vy = -s;
        otz = func_800607C4(&sp->v, (s32 *)&FT3P->x0) >> 1;
        sp->v.vx = -s;
        sp->v.vy = s;
        func_800607C4(&sp->v, (s32 *)&FT3P->x1);
        sp->v.vx = s;
        func_800607C4(&sp->v, (s32 *)&FT3P->x2);
        setlen(prim, 7);
        FT3P->code = 0x24;
        if (otz >= 0) {
            addPrim(sp->ot + otz, prim);
        }
    }
}

/* A sprite frame as a screen-space quad at pos: flip turns or mirrors its corners' UVs (0-3), rgb
   and arg5 set the colour and code, and it goes into the ordering table at depth. */
void func_80060B54(void *pos, SprTex *tex, s32 flip, s32 *rgb, s32 depth, s32 arg5) {
    Vec2s *p = (Vec2s *)pos;
    u8 *prim;
    u32 *ot;

    prim = (u8 *)D_801A5F24[0]->unk8;
    ot = gRenderGlobal.ot + depth;
    D_801A5F24[0]->unk8 = (s32)(prim + sizeof(POLY_FT4));
    if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
        return;
    }
    *(u32 *)&FT4P->r0 = *rgb;
    FT4P->clut = tex->clut;
    FT4P->tpage = tex->tpage;
    switch (flip) {
    case 0:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->w;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->h;
        FT4P->x3 = p->x + tex->w;
        FT4P->y3 = p->y + tex->h;
        FT4P->u0 = tex->u;
        FT4P->v0 = tex->v;
        FT4P->u1 = tex->u + tex->w;
        FT4P->v1 = tex->v;
        FT4P->u2 = tex->u;
        FT4P->v2 = tex->v + tex->h;
        FT4P->u3 = tex->u + tex->w;
        FT4P->v3 = tex->v + tex->h;
        break;
    case 1:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->h;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->w;
        FT4P->x3 = p->x + tex->h;
        FT4P->y3 = p->y + tex->w;
        FT4P->u2 = tex->u - 1;
        FT4P->v2 = tex->v;
        FT4P->u0 = tex->u + tex->w - 1;
        FT4P->v0 = tex->v;
        FT4P->u3 = tex->u - 1;
        FT4P->v3 = tex->v + tex->h;
        FT4P->u1 = tex->u + tex->w - 1;
        FT4P->v1 = tex->v + tex->h;
        break;
    case 2:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->w;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->h;
        FT4P->x3 = p->x + tex->w;
        FT4P->y3 = p->y + tex->h;
        FT4P->u3 = tex->u - 1;
        FT4P->v3 = tex->v - 1;
        FT4P->u2 = tex->u + tex->w - 1;
        FT4P->v2 = tex->v - 1;
        FT4P->u1 = tex->u - 1;
        FT4P->v1 = tex->v + tex->h - 1;
        FT4P->u0 = tex->u + tex->w - 1;
        FT4P->v0 = tex->v + tex->h - 1;
        break;
    case 3:
        FT4P->x0 = p->x;
        FT4P->y0 = p->y;
        FT4P->x1 = p->x + tex->h;
        FT4P->y1 = p->y;
        FT4P->x2 = p->x;
        FT4P->y2 = p->y + tex->w;
        FT4P->x3 = p->x + tex->h;
        FT4P->y3 = p->y + tex->w;
        FT4P->u1 = tex->u;
        FT4P->v1 = tex->v - 1;
        FT4P->u3 = tex->u + tex->w;
        FT4P->v3 = tex->v - 1;
        FT4P->u0 = tex->u;
        FT4P->v0 = tex->v + tex->h - 1;
        FT4P->u2 = tex->u + tex->w;
        FT4P->v2 = tex->v + tex->h - 1;
        break;
    }
    setlen(prim, 9);
    FT4P->code = arg5 | 0x2C;
    addPrim(ot, prim);
}

/* (fork) Draws a polyline through n points (packed x/y words) in colour col into the packet buffer
   at depth z of the ordering table: a LINE_F3 over each two segments, a LINE_F2 for an odd last
   one, semi-transparent with a draw mode for blend abr unless it is -1. */
void func_800610A4(Sub8007BA2C *pts, s32 *col, s32 n, s32 z, s32 abr) {
    LINE_F3 *p;
    LINE_F2 *q;
    DR_MODE *dm;
    u32 *ot;
    s32 semi;
    s32 i;

    ot = gRenderGlobal.ot + z;
    semi = (abr != -1) << 1;
    i = n >> 1;
    while (--i != -1) {
        p = (LINE_F3 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)p + sizeof(LINE_F3);
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        *(s32 *)&p->r0 = *col;
        p->xy0 = *(s32 *)&pts[0];
        p->xy1 = *(s32 *)&pts[1];
        p->xy2 = *(s32 *)&pts[2];
        pts += 2;
        setlen(p, 5);
        setcode(p, 0x48 | semi);
        p->pad = 0x55555555;
        addPrim(ot, p);
    }
    if (n & 1) {
        q = (LINE_F2 *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)q + sizeof(LINE_F2);
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        *(s32 *)&q->r0 = *col;
        q->xy0 = *(s32 *)&pts[0];
        q->xy1 = *(s32 *)&pts[1];
        setlen(q, 3);
        setcode(q, 0x40 | semi);
        addPrim(ot, q);
    }
    if (abr != -1) {
        dm = (DR_MODE *)D_801A5F24[0]->unk8;
        D_801A5F24[0]->unk8 = (s32)dm + sizeof(DR_MODE);
        if ((u32)D_801A5F24[0]->unk8 > (u32)D_801A5F24[0]->unk4) {
            return;
        }
        SetDrawMode(dm, 0, 0, (abr & 3) << 5, NULL);
        addPrim(ot, dm);
    }
}

void func_8006131C(void) {
    SVECTOR rel;
    s32 range;
    s32 i;
    Actor *a;
    WorldObj *o;
    EffDraw *e;
    s32 k;
    s32 seen;
    s16 n;
    s32 x;
    u16 f;

    if (D_801AD668 != 0) {
        range = 0xFFFF;
        if (((Area *)gRenderGlobal.area)->flags & 0x4000) {
            range = (((Area *)gRenderGlobal.area)->unk34 & 0xFFF) << 4;
        }
        a = (Actor *)D_801A26B8;
        if (a->rec != NULL) {
            f = a->unk32;
            if (!(f & 0x8001)) {
                if (f & 0x4000) {
                    if (a->model != NULL) {
                        *(s16 *)a->model = 2;
                        goto player;
                    }
                }
                func_80054750((ModelInst * __ptr32 *)&a->model, a->unk8.pad + 0x80, a->motion.mode, a->motion.frame, a->motion.aux, a->motion.unk1,
                              (s16)a->motion.time, &a->motion.unk12);
            player:
                k = a->unk10.pad;
                if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    if (func_80061F44(range, &a->unk8, a->motion.unk6, a->motion.unk8) != 0) {
                        func_8005DEC4(a->unk8.pad + 0x80, &a->unk8, &a->unk10, a->model, (ColorRampSrc *)&a->unk148, a->unk15C, k, 100, 120,
                                      a->motion.unk6, a->motion.unk8);
                        seen = 1;
                    }
                }
                n = a->unk30;
                if (n != -1 && (gRenderGlobal.visible[n >> 5] & (1 << (n & 0x1F)))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    rel.vy = a->unk2C;
                    rel.vx = a->unk8.vx;
                    rel.vz = a->unk8.vz;
                    if (func_80061F44(range, &rel, a->motion.unk6, (u32)a->motion.unk8 >> 2) != 0) {
                        func_8005DC7C(seen, a->unk8.pad + 0x80, &rel, &a->unk10, (s32)a->model, 100, 120);
                    }
                }
            } else if (f & 0x4000) {
                if (a->model != NULL) {
                    *(s16 *)a->model = 2;
                }
            }
        }
        a = (Actor *)D_801A2828;
        for (i = 0xF; i != 0; i--) {
            if (a->rec != NULL) {
                f = a->unk32;
                if (!(f & 0x8001)) {
                    k = a->unk10.pad;
                    seen = 0;
                    if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                        SetRotMatrix(&gRenderGlobal.view);
                        SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                        if (func_80061F44((a->unk32 & 2) ? range << 1 : range, &a->unk8, a->motion.unk6, a->motion.unk8) != 0) {
                            if (a->unk32 & 0x4000) {
                                if (a->model != NULL) {
                                    *(s16 *)a->model = 2;
                                    goto draw1;
                                }
                            }
                            if (func_80054750((ModelInst * __ptr32 *)&a->model, a->unk8.pad + 0x80, a->motion.mode, a->motion.frame, a->motion.aux, a->motion.unk1,
                                              (s16)a->motion.time, &a->motion.unk12) != 0) {
                            draw1:
                                func_8005DEC4(a->unk8.pad + 0x80, &a->unk8, &a->unk10, a->model, (ColorRampSrc *)&a->unk148, a->unk15C, k, 100, 120,
                                              a->motion.unk6, a->motion.unk8);
                                seen = 1;
                            }
                        }
                    }
                    n = a->unk30;
                    if (n != -1 && (gRenderGlobal.visible[n >> 5] & (1 << (n & 0x1F)))) {
                        if (!seen) {
                            if (a->unk32 & 0x4000) {
                                if (a->model != NULL) {
                                    *(s16 *)a->model = 2;
                                    goto shadow;
                                }
                            }
                            if (func_80054750((ModelInst * __ptr32 *)&a->model, a->unk8.pad + 0x80, a->motion.mode, a->motion.frame, a->motion.aux, a->motion.unk1,
                                              (s16)a->motion.time, &a->motion.unk12) == 0) {
                                goto nexta;
                            }
                        }
                    shadow:
                        SetRotMatrix(&gRenderGlobal.view);
                        SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                        rel.vy = a->unk2C;
                        rel.vx = a->unk8.vx;
                        rel.vz = a->unk8.vz;
                        if (func_80061F44(range, &rel, a->motion.unk6, (u32)a->motion.unk8 >> 2) != 0) {
                            func_8005DC7C(seen, a->unk8.pad + 0x80, &rel, &a->unk10, (s32)a->model, 100, 120);
                        }
                    }
                } else if (f & 0x4000) {
                    if (a->model != NULL) {
                        *(s16 *)a->model = 2;
                    }
                }
            }
        nexta:
            a++;
        }
        o = (WorldObj *)D_80198B08;
        for (i = 0x200; i != 0; i--) {
            x = o->pos.pad;
            if (x == -1) {
                goto next;
            }
            if (!(o->flags & 0x8000)) {
                if (o->flags & 1) {
                    if (D_801AC80C != 0 && (s16)D_80198808[x].unk6 == 0xF4) {
                        func_8005E434((MapObj *)o);
                        goto next;
                    }
                    if (gRenderGlobal.view.t[0] >= o->pos.vx + (o->box[0] << 8)
                        && o->pos.vx + (o->box[3] << 8) >= gRenderGlobal.view.t[0]
                        && gRenderGlobal.view.t[1] >= o->pos.vy + (o->box[1] << 8)
                        && o->pos.vy + (o->box[4] << 8) >= gRenderGlobal.view.t[1]
                        && gRenderGlobal.view.t[2] >= o->pos.vz + (o->box[2] << 8)
                        && o->pos.vz + (o->box[5] << 8) >= gRenderGlobal.view.t[2]) {
                        if (o->flags & 2) {
                            func_8005EB50(o->pos.vy - gRenderGlobal.view.t[1], o->unk28, o->unk29);
                        } else if (o->flags & 8) {
                            func_8005E300(o->pos.pad + 0xA0, &o->pos, &gRenderGlobal.areas[D_801D0B98[o->rot.pad].area]);
                        } else if (o->flags & 0x20) {
                            k = o->rot.pad;
                            goto draw;
                        } else {
                            func_8005E22C(o->pos.pad + 0xA0, &o->rot, &gRenderGlobal.areas[D_801D0B98[o->rot.pad].area]);
                        }
                    }
                } else {
                    k = o->rot.pad;
                    if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                        SetRotMatrix(&gRenderGlobal.view);
                        SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                        if (func_80061F44(range, &o->pos, 500, 500) != 0) {
                        draw:
                            func_8005D19C(o->pos.pad + 0xA0, &o->pos, &o->rot, (ModelInst * __ptr32 *)&o->model, o->part, o->unk1A, 0, 0xFF, 0, D_80039C70,
                                          (ColorRampSrc *)D_8008E4D8, 0, k, o->dz + 100, o->dz + 120, 0, 0);
                        }
                    }
                }
            }
        next:
            o++;
        }
        func_80062090(range);
        range <<= 1;
        e = (EffDraw *)D_801AEB3C;
        for (i = 0x100; i != 0; i--) {
            if (e->pos.pad == 0) {
                k = e->area;
                if (gRenderGlobal.visible[k >> 5] & (1 << (k & 0x1F))) {
                    SetRotMatrix(&gRenderGlobal.view);
                    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
                    switch (e->kind) {
                    case 0:
                        if (func_80061F44(range, &e->pos, 500, 500) != 0) {
                            func_8005D19C(e->unkC0, &e->pos, (SVECTOR *)&e->unkB8, (ModelInst * __ptr32 *)e->unkDC, e->unkC2, e->unkC4, 0, 0xFF, 0, D_80039C70,
                                          (ColorRampSrc *)e->unkC8, e->unkC6, k, 100, 120, 0, 0);
                        }
                        break;
                    case 1:
                        if (!(func_8005C630(&e->pos) & func_8005C630((SVECTOR *)&e->unkB8))) {
                            func_8005FB90(&e->pos, (SVECTOR *)&e->unkB8, &D_8008ED68[(u16)e->unkC4], (u32 *)&e->unkC0, (s16)e->unkC6);
                        }
                        break;
                    case 2:
                        if (func_80061F44(range, &e->pos, e->unkBA, e->unkBA) != 0) {
                            func_8006023C(&e->pos, &D_8008ED68[e->unkB8], &D_8008ED68[e->unkB8].rgb, e->unkBA, e->unkBC);
                        }
                        break;
                    case 3:
                        if (func_80061F44(range, &e->pos, e->unkCE, e->unkCE) != 0) {
                            func_80060800(&e->pos, (SVECTOR *)&e->unkC6, (FaceTex *)&e->unkB8, e->unkCE);
                        }
                        break;
                    case 4:
                        if (func_80061F44(range, &e->pos, 500, 500) != 0) {
                            func_8005DB10(e->unkB8, (u16)e->unkBA, &e->pos, (SVECTOR *)&e->unkBC, (s32)&e->unkC4, (s32)e->unkCC, 100, 120);
                        }
                        break;
                    case 5:
                        if (func_80061F44(range, &e->pos, e->unkBA, e->unkBC) != 0) {
                            func_800604B8(&e->pos, &D_8008ED68[e->unkB8], e->unkBA, e->unkBC, e->unkBE);
                        }
                        break;
                    case 6:
                        if (func_80061F44(range, &e->pos, e->unkBE, e->unkBE) != 0) {
                            func_8006023C(&e->pos, &D_8008ED68[(u16)e->unkBC], (u32 *)&e->unkB8, e->unkBE, (s16)e->unkC0);
                        }
                        break;
                    }
                }
            }
            e++;
        }
    }
}

s32 func_80061F00(s32 arg0, s32 arg1) {
    s32 flags;
#ifdef AC_NATIVE
    const s32 wide_m = fdat202_wide_margin();

    flags = 1;
    if (arg0 >= -0xA0 - wide_m) {
        flags = (arg0 >= 0xA0 + wide_m) * 2;
    }
#else
    flags = 1;
    if (arg0 >= -0xA0) {
        flags = (arg0 >= 0xA0) * 2;
    }
#endif
    if (arg1 < -0x78) {
        flags |= 4;
    } else if (arg1 >= 0x78) {
        flags |= 8;
    }
    return flags;
}

/*
 * Is a sphere of radius w (and height h above it) at pos on screen? Transforms pos by the current
 * rotation and translation, rejects it behind the camera or beyond far, then tests the four corners
 * of its projected box: off-screen only when all four are off the same side.
 */
s32 func_80061F44(s32 far, SVECTOR *pos, s32 w, s32 h) {
    VECTOR *t = (VECTOR *)(Ac1_Scratchpad + 0x300);
    s32 k;
    s32 x;
    s32 y;
    s32 sw;
    s32 sh;
    s32 out;

    gte_ldv0(pos);
    gte_rtv0tr();
    gte_stlvnl(t);
    t->vz += w;
    if (t->vz > 0 && far >= t->vz) {
        k = 0x1400000 / t->vz;
        x = (t->vx * k) >> 16;
        y = (t->vy * k) >> 16;
        sw = (w * k) >> 16;
        sh = (h * k) >> 16;
        out = func_80061F00(x - sw, y);
        out &= func_80061F00(x + sw, y);
        out &= func_80061F00(x - sw, y - sh);
        out &= func_80061F00(x + sw, y - sh);
        return out == 0;
    }
    return 0;
}

void func_80062090(s32 view) {
    SprEntry *e;
    SprFrame *f;
    Material *area;
    u8 *prim;
    s32 last;
    s32 otz;
    s32 id;
    SprScratch *sp = (SprScratch *)Ac1_Scratchpad;

    last = -1;
    sp->ot = gRenderGlobal.ot;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&gRenderGlobal.mats[8];
        d = (u32 *)&sp->local;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&gRenderGlobal.view;
        d = (u32 *)&sp->view;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->unit.vx = 0x1000;
    sp->unit.vy = sp->unit.vz = 0;
    sp->view.t[0] = gRenderGlobal.viewTrans.vx;
    sp->view.t[1] = gRenderGlobal.viewTrans.vy;
    sp->view.t[2] = gRenderGlobal.viewTrans.vz;
    sp->count = 256;
    sp->cam.vx = gRenderGlobal.view.t[0];
    sp->cam.vy = gRenderGlobal.view.t[1];
    sp->cam.vz = gRenderGlobal.view.t[2];
    e = gRenderGlobal.spr;
    do {
        if (e->type == -1) goto next;
        id = (s16)e->id;
        if (!(gRenderGlobal.visible[id >> 5] & (1 << (id & 0x1F)))) goto next;
        gte_SetRotMatrix(&sp->view);
        gte_SetTransMatrix(&sp->view);
        if (func_80061F44(view, (SVECTOR *)e, 500, 500) == 0) goto next;
        if (D_801D0B98[(s16)e->id].area != last) {
            last = D_801D0B98[(s16)e->id].area;
            area = &gRenderGlobal.areas[last];
            SetBackColor(area->back[0], area->back[1], area->back[2]);
            sp->fog = area->fog;
            if (sp->fog != 0) {
                u32 fg = sp->fog * 2;
                SetFogNearFar(fg >> 4, fg >> 2, 160);
            }
        }
        sp->rel.vx = e->x - sp->cam.vx;
        sp->rel.vy = e->y - sp->cam.vy;
        sp->rel.vz = e->z - sp->cam.vz;
        gte_ldv0(&sp->rel);
        gte_rtv0();
        gte_stlvnl(sp->local.t);
        gte_SetRotMatrix(&sp->local);
        gte_SetTransMatrix(&sp->local);
        prim = sp->prim;
        sp->prim += sizeof(POLY_FT4);
        f = D_8008DC90[e->type] + e->base + e->frame;
        gte_ldv3(&f->v[0], &f->v[1], &f->v[2]);
        gte_rtpt();
        *(u32 *)&FT4P->u0 = f->uv0;
        *(u32 *)&FT4P->u1 = f->uv1;
        gte_stsxy3(&FT4P->x0, &FT4P->x1, &FT4P->x2);
        gte_stszotz(&otz);
        if (otz != 0) {
            if (sp->fog == 0) {
                sp->dq = 0;
            } else {
                gte_stdp(&sp->dq);
            }
            gte_ldv0(&f->v[3]);
            gte_rtps();
            *(u16 *)&FT4P->u2 = f->uv2;
            *(u16 *)&FT4P->u3 = f->uv3;
            setlen(prim, 9);
            gte_stsxy(&FT4P->x3);
            gte_ldv0(&sp->unit);
            gte_ldrgb(&f->col);
            gte_lddp(sp->dq);
            gte_ncds();
            gte_strgb(&FT4P->r0);
            otz >>= 1;
            if (sp->rel.vy <= 0) {
                otz += 120;
            } else {
                otz += 100;
            }
            addPrim(sp->ot + otz, prim);
#ifdef AC_NATIVE
            if (!g_fdat202_subframe && e->period != 0 && gRenderGlobal.frame % e->period == 0) {
                if (++e->frame >= e->nframes) {
                    e->frame = 0;
                }
            }
#else
            if (e->period != 0 && gRenderGlobal.frame % e->period == 0) {
                if (++e->frame >= e->nframes) {
                    e->frame = 0;
                }
            }
#endif
        } else {
            sp->prim -= sizeof(POLY_FT4);
        }
    next:
        e++;
    } while (--sp->count);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

/* The HUD's frame: the screen's fade, the status mark and the radar, then what the player's current weapon row
   draws: the markers and their locks, every marker and the sight, or the blade's mark. */
void func_8006260C(void) {
    PlayerRow *r;
    Marker *m;
    s32 i;

    if (*((u8 *)gRenderGlobal.visible + 0x43) != 0) {
#ifdef AC_NATIVE
        const s32 wide_m = fdat202_wide_margin();
        func_8005E7D8(-wide_m, 0, 0x140 + wide_m, 0xF0, (CVECTOR *)((u8 *)gRenderGlobal.visible + 0x40), 1,
                      *((u8 *)gRenderGlobal.visible + 0x43));
#else
        func_8005E7D8(0, 0, 0x140, 0xF0, (CVECTOR *)((u8 *)gRenderGlobal.visible + 0x40), 1,
                      *((u8 *)gRenderGlobal.visible + 0x43));
#endif
    }
    func_80051148();
    if (D_801AC80C == 0) {
        return;
    }
    func_80050468();
    if (gPlayer.unk2D8 == 0 || ((Actor *)D_801A26B8)->unk3C == 0x20) {
        return;
    }
    SetRotMatrix(&gRenderGlobal.view);
    SetTransMatrix((MATRIX *)((u8 *)&gRenderGlobal.viewTrans - 0x14));
    r = &gPlayer.rows[gPlayer.unk18];
    switch (r->unk0[0]) {
    case 0:
        if (!(r->unkA[2] & 4)) {
            func_800519F8(gPlayer.marks);
        }
        break;
    case 1:
        i = 8;
        m = gPlayer.marks;
        do {
            func_80051D04(m);
            m++;
        } while (--i != 0);
        func_80051F28((s32 *)gPlayer.unk80);
        func_8005156C(r, 0);
        return;
    case 2:
        if (((Actor *)D_801A26B8)->unk3C != 0x22) {
            if (gPlayer.unk27A != 1 && gPlayer.unk27A != 3
                && (gPlayer.unk27A != 2 || ((Actor *)D_801A26B8)->unk3D == 0xC0)) {
                return;
            }
        }
        m = gPlayer.marks;
        func_80052048(m);
        func_8005156C(r, gPlayer.marks);
        return;
    default:
        return;
    }
    func_8005156C(r, gPlayer.marks);
}

/* Copies n colours of palette p from the source palettes (D_8008DCA0) back into the live ones. */
void func_8006280C(s32 arg0, s32 arg1, s32 arg2) {
    CVECTOR *dst = (CVECTOR *)&D_80090A28[arg0 * 128] + arg1;
    CVECTOR *src = (CVECTOR *)&D_8008DCA0[arg0 * 128] + arg1;

    do {
        *dst++ = *src++;
    } while (--arg2 != 0);
}

void func_80062860(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    u8 *src;
    u8 *dst;
    s32 v;

    dst = &D_80090A28[arg0 * 128] + arg1 * 4;
    src = &D_8008DCA0[arg0 * 128] + arg1 * 4;
    do {
        v = ((src[0] * arg3) >> 12) + 64;
        if (v >= 256) {
            v = 255;
        }
        dst[0] = v;
        v = ((src[1] * arg3) >> 12) + 64;
        if (v >= 256) {
            v = 255;
        }
        dst[1] = v;
        v = ((src[2] * arg3) >> 12) + 64;
        if (v >= 256) {
            v = 255;
        }
        dst[2] = v;
        dst += 4;
        src += 4;
    } while (--arg2 != 0);
}

void func_80062934(void) {
    func_80062860(0, 1, 8, (rsin(D_801AC81C << 9) + 0x1400) >> 1);
}

/* The area's lamps: a's flags mark which of the four the current TMD (loaded for a->tmd) lists are lit;\n   each is turned by a's rotation, placed about a's position and added to the render global's list. */
void func_80062974(Area *a, s32 arg1) {
    AreaLamp *e;
    SVECTOR p;
    u8 unused[8]; /* retail's frame has 8 more bytes it never touches */
    s32 n;
    s32 bits;
    s32 turns;
    s32 i;

    if (!(a->flags & 0xF000000)) {
        return;
    }
    bits = a->flags >> 24;
    turns = a->unk16;
    n = a->tmd + 0x104;
    gRenderGlobal.tmd = (u8 *)D_801A5F34[n] + ((s32 *)D_801A5F34[n])[2];
    e = ((AreaLamp * __ptr32 *)gRenderGlobal.tmd)[9];
    bits &= 0xF;
    for (i = 4; i != 0; e++, i--) {
        if (bits & 1) {
            func_8001380C(&e->pos, &p, turns);
            p.vx = a->unk10 + (p.vx >> 2);
            p.vy = a->unk12 + (p.vy >> 2);
            p.vz = a->unk14 + (p.vz >> 2);
            func_80056B54((s32)a, (Obj80085580 *)&p, e->kind & 0xFF, arg1, (e->kind & 0x8000) ? 0xFFFF : -2,
                          D_8008E4A0[((u8 *)&a->flags)[3] >> 4][e->col], e->pos.pad >> 2);
        }
        bits >>= 1;
    }
}

/* The area lamps of the camera's room and of each area it links to whose bit is set in the visibility\n   mask 0xE08 bytes below the room pointer (func_80062974). */
void func_80062B04(void) {
    s32 *room = &D_801AD668;
    Area *a = *(Area * __ptr32 *)room;
    u16 *link;
    s32 n;
    s32 k;
    s32 x;

    if (a == NULL) {
        return;
    }
    func_80062974(a, a - (Area *)D_801D0B68);
    n = a->nlinks;
    link = a->links;
    while (--n != -1) {
        x = *link++;
        k = x & 0x1FF;
        if (((u32 *)((u8 *)&D_801AD668 - 0xE08))[k >> 5] & (1 << (x & 0x1F))) {
            func_80062974((Area *)D_801D0B68 + k, k);
        }
    }
}

#ifdef AC_NATIVE
static Ac1InterpState g_fdat202_interp;

static void fdat202_get_part(void *parts, int idx, Ac1InterpPartPtrs *out) {
    AnimPart *p = &((AnimPart *)parts)[idx];
    out->trans = p->trans;
    out->rot = p->rot;
    out->scale = p->scale;
    out->m = &p->m[0][0];
    out->world_m = &p->world.m[0][0];
    out->world_t = p->world.t;
    out->flags = &p->flags;
}

static void fdat202_compose_parts(void *parts, int nparts) {
    func_8005460C((Elem8005460C *)parts, nparts);
}

static void fdat202_build_interp_desc(Ac1InterpDesc *d) {
    Actor *a;
    WorldObj *wo;
    EffDraw *ef;
    ModelInst *insts;
    s32 i;

    d->cam_count = 1;
    d->cams[0].pos = &gRenderGlobal.cam.pos.vx;
    d->cams[0].ang = &gRenderGlobal.cam.ang.vx;
    d->cams[0].sight_pitch = &gPlayer.unk220;

    d->actor_count = 16;
    a = (Actor *)D_801A26B8;
    for (i = 0; i < 16; i++, a++) {
        d->actors[i].key = a->rec;
        d->actors[i].pos = &a->unk8.vx;
        d->actors[i].rot = &a->unk10.vx;
        d->actors[i].shadow_y = &a->unk2C;
        d->actors[i].tmd = a->unk8.pad;
    }

    d->inst_count = AC1_INTERP_MAX_INSTS;
    d->get_part = fdat202_get_part;
    d->compose_fn = fdat202_compose_parts;
    insts = (ModelInst *)D_801A6548;
    for (i = 0; i < AC1_INTERP_MAX_INSTS; i++) {
        ModelInst *inst = &insts[i];
        d->insts[i].slot = inst->slot;
        d->insts[i].model = inst->model;
        d->insts[i].parts = inst->parts;
        if (inst->state != 0 && inst->info != NULL && inst->parts != NULL) {
            d->insts[i].valid = 1;
            d->insts[i].nparts = inst->info->nparts;
        } else {
            d->insts[i].valid = 0;
            d->insts[i].nparts = 0;
        }
    }

    d->wobj_count = 0x200;
    wo = (WorldObj *)D_80198B08;
    for (i = 0; i < 0x200; i++, wo++) {
        d->wobjs[i].active = (wo->pos.pad != -1 && !(wo->flags & 0x8000));
        d->wobjs[i].tmd = wo->pos.pad;
        d->wobjs[i].pos = &wo->pos.vx;
        d->wobjs[i].rot = &wo->rot.vx;
    }

    d->eff_count = 0x100;
    ef = (EffDraw *)D_801AEB3C;
    for (i = 0; i < 0x100; i++, ef++) {
        d->effs[i].active = (ef->pos.pad == 0);
        d->effs[i].kind = ef->kind;
        d->effs[i].pos = &ef->pos.vx;
        d->effs[i].vec = NULL;
        d->effs[i].has_vec = 0;
        d->effs[i].vec_is_angle = 0;
        if (ef->kind == 0) {
            d->effs[i].vec = (int16_t *)&ef->unkB8;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 1;
        } else if (ef->kind == 1) {
            d->effs[i].vec = (int16_t *)&ef->unkB8;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 0;
        } else if (ef->kind == 4) {
            d->effs[i].vec = (int16_t *)&ef->unkBC;
            d->effs[i].has_vec = 1;
            d->effs[i].vec_is_angle = 1;
        }
    }

    d->spr_count = 256;
    for (i = 0; i < 256; i++) {
        d->sprs[i].type = gRenderGlobal.spr[i].type;
        d->sprs[i].id = gRenderGlobal.spr[i].id;
        d->sprs[i].pos = &gRenderGlobal.spr[i].x;
    }

    d->mark_count = 8;
    for (i = 0; i < 8; i++) {
        d->marks[i].target = gPlayer.marks[i].target;
        d->marks[i].pos = &gPlayer.marks[i].pos.vx;
    }

    d->compass = &D_800908D0;
}
#endif

/*
 * The per-frame scene update: takes the camera pose from cam (NULL = keep it), builds the view
 * matrix and the scaled copies the renderers use (mats[8] = mats[9] / 4, viewQ = view / 4,
 * mats[0] = view / 8, mats[1..3] and mats[5..7] derived by func_800135E8, mats[4] = view), the view
 * translation and the camera's area, then puts every light into camera space with its box, clears
 * the visibility bitsets and runs the object updates. Advances the frame counter.
 */
#ifdef AC_NATIVE
/* Theatre mode's picture without the HUD. The HUD and message box still run, since the models are drawn from
 * state they set; what they linked into the ordering table is unlinked again by giving those packets length 0,
 * which the GPU skips as it skips the table's own words. */
static u32 g_fdat202_ot_before[0x2000];

static void fdat202_theatre_hud_begin(void) {
    memcpy(g_fdat202_ot_before, D_801A5F28, sizeof(g_fdat202_ot_before));
}

static void fdat202_theatre_hud_end(void) {
    s32 k;

    for (k = 0; k < 0x2000; k++) {
        u32 head = D_801A5F28[k] & 0xFFFFFF;
        u32 old = g_fdat202_ot_before[k] & 0xFFFFFF;
        s32 guard = 0x4000;

        while (head != old && head != 0xFFFFFF && --guard != 0) {
            u32 *pk = (u32 *)PS1_LINK_PTR(head);
            head = *pk & 0xFFFFFF;
            *pk = head;
        }
    }
}

/* The actors' poses for this tick (func_8006131C finds them done). */
static void fdat202_pose_actors(void) {
    Actor *a = (Actor *)D_801A26B8;
    s32 i;

    for (i = 0; i < 16; i++, a++) {
        if (a->rec != NULL && a->model != NULL && !(a->unk32 & 0x8001)) {
            if (a->unk32 & 0x4000) {
                *(s16 *)a->model = 2;
            } else {
                func_80054750((ModelInst * __ptr32 *)&a->model, a->unk8.pad + 0x80,
                              a->motion.mode, a->motion.frame, a->motion.aux, a->motion.unk1,
                              (s16)a->motion.time, &a->motion.unk12);
            }
        }
    }
}

static void fdat202_update_compass(void) {
    if (((MissionState *)&D_8019F518)->time >= 0x1F) {
        D_800908D0 = func_800132CC(D_800908D0, ((Actor *)D_801A26B8)->unk10.vy, 0x20);
    } else {
        D_800908D0 = ((Actor *)D_801A26B8)->unk10.vy;
    }
}

static void fdat202_draw_pass(void) {
    CamScratch *sp = (CamScratch *)(Ac1_Scratchpad + 0x200);
    VolLight *l;
    s32 n;

    func_80013F5C(&gRenderGlobal.cam.pos, &gRenderGlobal.cam.ang, &gRenderGlobal.mats[9], sp->unk10,
                  &gRenderGlobal.view);
    {
        s16 *s = &gRenderGlobal.mats[9].m[0][0];
        s16 *d = &gRenderGlobal.mats[8].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.viewQ.m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.mats[0].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 3;
        } while (--i);
    }
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[0], (Sub80056A54 *)&gRenderGlobal.mats[1], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[1], (Sub80056A54 *)&gRenderGlobal.mats[2], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[2], (Sub80056A54 *)&gRenderGlobal.mats[3], 1);
    gRenderGlobal.mats[4] = gRenderGlobal.view;
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[4], (Sub80056A54 *)&gRenderGlobal.mats[5], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[5], (Sub80056A54 *)&gRenderGlobal.mats[6], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[6], (Sub80056A54 *)&gRenderGlobal.mats[7], 1);
    func_80062934();
    sp->p.vx = gRenderGlobal.view.t[0] = gRenderGlobal.cam.pos.vx;
    sp->p.vy = gRenderGlobal.view.t[1] = gRenderGlobal.cam.pos.vy;
    sp->p.vz = gRenderGlobal.view.t[2] = gRenderGlobal.cam.pos.vz;
    sp->n.vx = -sp->p.vx;
    sp->n.vy = -sp->p.vy;
    sp->n.vz = -sp->p.vz;
    ApplyMatrix(&gRenderGlobal.view, &sp->n, &gRenderGlobal.viewTrans);
    if (g_fdat202_theatre != NULL && g_fdat202_theatre->area != -1) {
        gRenderGlobal.area = g_fdat202_theatre->area;
    }
    gRenderGlobal.area = func_8006E380(gRenderGlobal.area, &sp->p);
    if (g_fdat202_theatre != NULL) {
        g_fdat202_theatre->area_found = gRenderGlobal.area;
    }
    func_80062B04();
    SetTransMatrix(&D_800315B4);
    l = gRenderGlobal.vlight;
    n = gRenderGlobal.nvlight;
    while (--n != -1) {
        sp->n.vx = l->x - sp->p.vx;
        sp->n.vy = l->y - sp->p.vy;
        sp->n.vz = l->z - sp->p.vz;
        gte_ldv0(&sp->n);
        gte_rtv0tr();
        gte_stsv(&l->cpos);
        l->min.vx = l->cpos.vx - l->radius;
        l->max.vx = l->cpos.vx + l->radius;
        l->min.vy = l->cpos.vy - l->radius;
        l->max.vy = l->cpos.vy + l->radius;
        l->min.vz = l->cpos.vz - l->radius;
        l->max.vz = l->cpos.vz + l->radius;
        l++;
    }
    func_80015538(gRenderGlobal.unkFrame, 0, 0x10);
    func_80015538(gRenderGlobal.visible, 0, 0x10);
    func_8005715C();
    if (g_fdat202_theatre != NULL && g_fdat202_theatre->clean) {
        fdat202_theatre_hud_begin();
    }
    func_8006260C();
    func_80053190();
    if (g_fdat202_theatre != NULL && g_fdat202_theatre->clean) {
        fdat202_theatre_hud_end();
    }
    if (g_fdat202_theatre != NULL && g_fdat202_theatre->show_player) {
        func_80055DB8(((Actor *)D_801A26B8)->model);
    }
    func_8005CE3C();
    func_8006131C();
    if (!g_fdat202_subframe) {
        func_80056DD4();
    }
    func_800571F0();
}

void func_80062BD8(CamPose *cam) {
    Theatre_Tick(cam != NULL ? &cam->pos.vx : &gRenderGlobal.cam.pos.vx,
                 (*(s32 *)gPlayer.unk254 & 0x10000) != 0);
    if (!Host_InterpIsEnabled() || cam == NULL) {
        Ac1Interp_Reset(&g_fdat202_interp);
        g_fdat202_compass_preupdated = 0;
        g_fdat202_subframe = 0;
        g_fdat202_flush_sfx = 1;
        g_fdat202_end_tick = 1;
        g_fdat202_vsync_mode = 0;
        if (cam != NULL) {
            gRenderGlobal.cam = *cam;
        }
        func_8005586C();
        fdat202_draw_pass();
        func_80055964();
        gRenderGlobal.frame++;
        return;
    }

    {
        Ac1InterpDesc desc;
        s32 base_nvlight;
        VolLight *base_vlnext;

        gRenderGlobal.cam = *cam;
        func_8005586C();
        fdat202_pose_actors();

        base_nvlight = gRenderGlobal.nvlight;
        base_vlnext = gRenderGlobal.vlnext;

        fdat202_update_compass();
        g_fdat202_compass_preupdated = 1;

        fdat202_build_interp_desc(&desc);
        Ac1Interp_Capture(&g_fdat202_interp, &desc, (uint32_t)gRenderGlobal.frame);

        if (!g_fdat202_interp.can_interp) {
            g_fdat202_subframe = 0;
            g_fdat202_flush_sfx = 1;
            g_fdat202_end_tick = 1;
            g_fdat202_vsync_mode = 0;
            fdat202_draw_pass();
        } else {
            int fps_mode = Host_InterpMode();
            int num = 0, den = 1, first = 1;
            Host_SubframeBegin(fps_mode);
            while (Host_SubframeNext(&num, &den)) {
                Ac1Interp_Apply(&g_fdat202_interp, &desc, num, den);
                gRenderGlobal.nvlight = base_nvlight;
                gRenderGlobal.vlnext = base_vlnext;
                g_fdat202_subframe = first ? 0 : 1;
                g_fdat202_flush_sfx = first;
                g_fdat202_end_tick = 0;
                g_fdat202_vsync_mode = -1;
                fdat202_draw_pass();
                first = 0;
            }
            Host_SubframeFinish();

            Ac1Interp_Restore(&g_fdat202_interp, &desc);
            if (first) {
                func_8004DCF8();
                func_80056DD4();
            }
            func_8004D4C8();
            func_80057288();

            g_fdat202_vsync_mode = 0;
            g_fdat202_flush_sfx = 1;
            g_fdat202_end_tick = 1;
            g_fdat202_subframe = 0;
        }

        g_fdat202_compass_preupdated = 0;
        func_80055964();
        Ac1Interp_Commit(&g_fdat202_interp, (uint32_t)gRenderGlobal.frame);
        gRenderGlobal.frame++;
    }
}

/* ---- theatre mode (host/theatre/theatre.h) ---- */

static Ac1InterpState g_fdat202_theatre_interp;
static int g_fdat202_theatre_kept[5];

static void fdat202_theatre_begin(void) {
    g_fdat202_theatre_kept[0] = g_fdat202_subframe;
    g_fdat202_theatre_kept[1] = g_fdat202_flush_sfx;
    g_fdat202_theatre_kept[2] = g_fdat202_end_tick;
    g_fdat202_theatre_kept[3] = g_fdat202_vsync_mode;
    g_fdat202_theatre_kept[4] = g_fdat202_compass_preupdated;
    Ac1Interp_Reset(&g_fdat202_theatre_interp);
}

static void fdat202_theatre_end(void) {
    g_fdat202_subframe = g_fdat202_theatre_kept[0];
    g_fdat202_flush_sfx = g_fdat202_theatre_kept[1];
    g_fdat202_end_tick = g_fdat202_theatre_kept[2];
    g_fdat202_vsync_mode = g_fdat202_theatre_kept[3];
    g_fdat202_compass_preupdated = g_fdat202_theatre_kept[4];
}

/* As func_80062BD8 up to its first picture: the tick's poses are in memory and captured. A recorded picture is
 * drawn as a later subframe of its tick, so nothing that happens once per tick (sounds, timers) happens. */
static void fdat202_theatre_capture(const int16_t cam[8], uint32_t tick, int prev) {
    Ac1InterpDesc desc;

    g_fdat202_subframe = 1;
    g_fdat202_flush_sfx = 0;
    g_fdat202_end_tick = 0;
    g_fdat202_compass_preupdated = 1;
    memcpy(&gRenderGlobal.cam, cam, sizeof(gRenderGlobal.cam));
    func_8005586C();
    fdat202_pose_actors();
    fdat202_update_compass();
    fdat202_build_interp_desc(&desc);
    if (prev) {
        Ac1Interp_Reset(&g_fdat202_theatre_interp);
    }
    Ac1Interp_Capture(&g_fdat202_theatre_interp, &desc, tick);
    if (prev) {
        Ac1Interp_Commit(&g_fdat202_theatre_interp, tick);
    }
}

static void fdat202_theatre_draw(TheatreDraw *d) {
    if (g_fdat202_theatre_interp.can_interp) {
        Ac1InterpDesc desc;
        fdat202_build_interp_desc(&desc);
        Ac1Interp_Apply(&g_fdat202_theatre_interp, &desc, d->num, d->den);
    }
    if (d->cam != NULL) {
        memcpy(&gRenderGlobal.cam, d->cam, sizeof(gRenderGlobal.cam));
    }
    if (d->zoom != 1.0) {
        SetGeomScreen((s32)(0x140 * d->zoom + 0.5));
    }
    g_fdat202_theatre = d;
    fdat202_draw_pass();
    g_fdat202_theatre = NULL;
}

static void fdat202_theatre_actors(TheatreActor out[THEATRE_ACTORS]) {
    Actor *a = (Actor *)D_801A26B8;
    s32 i;

    for (i = 0; i < THEATRE_ACTORS; i++, a++) {
        out[i].key = (i != 0 && (a->unk32 & 0x8001)) ? 0 : (u32)(uintptr_t)a->rec;
        out[i].pos[0] = a->unk8.vx;
        out[i].pos[1] = a->unk8.vy;
        out[i].pos[2] = a->unk8.vz;
        out[i].model = a->unk8.pad;
        out[i].ground = a->unk30 != -1 ? a->unk2C : 0x7FFF;
    }
}

/* The chase camera's line against the map (func_80083038). */
static int fdat202_theatre_cast(const int from[3], int to[3]) {
    s32 seg[6];
    SVECTOR hit;

    seg[0] = from[0];
    seg[1] = from[1];
    seg[2] = from[2];
    seg[3] = to[0];
    seg[4] = to[1];
    seg[5] = to[2];
    if (func_800705D8(seg, (void *)&hit, 7) == NULL) {
        return 0;
    }
    to[0] = hit.vx;
    to[1] = hit.vy;
    to[2] = hit.vz;
    return 1;
}

static void fdat202_theatre_buffer(int i, uintptr_t *ot, uintptr_t *pk0, uintptr_t *pk1, int16_t clip[4]) {
    Elem8005715C *e = &((Obj8005715C *)&D_801A5E18)->unk4[i];

    *ot = (uintptr_t)e->unk0;
    *pk0 = (u32)e->unk74.unk0;
    *pk1 = (u32)e->unk74.unk4;
    memcpy(clip, (u8 *)e + 4, 4 * sizeof(clip[0]));
}

static int fdat202_theatre_mission(void) {
    return (u8)D_8019F518;
}

const TheatreEngine Ac1_TheatreEngine = {
    fdat202_theatre_begin,  fdat202_theatre_end,  fdat202_theatre_capture, fdat202_theatre_draw,
    fdat202_theatre_actors, fdat202_theatre_cast, fdat202_theatre_buffer,  fdat202_theatre_mission,
};
#else
void func_80062BD8(CamPose *cam) {
    CamScratch *sp = (CamScratch *)(Ac1_Scratchpad + 0x200);
    VolLight *l;
    s32 n;

    if (cam != NULL) {
        gRenderGlobal.cam = *cam;
    }
    func_80013F5C(&gRenderGlobal.cam.pos, &gRenderGlobal.cam.ang, &gRenderGlobal.mats[9], sp->unk10,
                  &gRenderGlobal.view);
    {
        s16 *s = &gRenderGlobal.mats[9].m[0][0];
        s16 *d = &gRenderGlobal.mats[8].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.viewQ.m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 2;
        } while (--i);
    }
    {
        s16 *s = &gRenderGlobal.view.m[0][0];
        s16 *d = &gRenderGlobal.mats[0].m[0][0];
        s32 i = 9;

        do {
            *d++ = *s++ >> 3;
        } while (--i);
    }
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[0], (Sub80056A54 *)&gRenderGlobal.mats[1], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[1], (Sub80056A54 *)&gRenderGlobal.mats[2], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[2], (Sub80056A54 *)&gRenderGlobal.mats[3], 1);
    gRenderGlobal.mats[4] = gRenderGlobal.view;
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[4], (Sub80056A54 *)&gRenderGlobal.mats[5], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[5], (Sub80056A54 *)&gRenderGlobal.mats[6], 1);
    func_800135E8((Sub80056A54 *)&gRenderGlobal.mats[6], (Sub80056A54 *)&gRenderGlobal.mats[7], 1);
    func_80062934();
    sp->p.vx = gRenderGlobal.view.t[0] = gRenderGlobal.cam.pos.vx;
    sp->p.vy = gRenderGlobal.view.t[1] = gRenderGlobal.cam.pos.vy;
    sp->p.vz = gRenderGlobal.view.t[2] = gRenderGlobal.cam.pos.vz;
    sp->n.vx = -sp->p.vx;
    sp->n.vy = -sp->p.vy;
    sp->n.vz = -sp->p.vz;
    ApplyMatrix(&gRenderGlobal.view, &sp->n, &gRenderGlobal.viewTrans);
    gRenderGlobal.area = func_8006E380(gRenderGlobal.area, &sp->p);
    func_80062B04();
    SetTransMatrix(&D_800315B4);
    l = gRenderGlobal.vlight;
    n = gRenderGlobal.nvlight;
    while (--n != -1) {
        sp->n.vx = l->x - sp->p.vx;
        sp->n.vy = l->y - sp->p.vy;
        sp->n.vz = l->z - sp->p.vz;
        gte_ldv0(&sp->n);
        gte_rtv0tr();
        gte_stsv(&l->cpos);
        l->min.vx = l->cpos.vx - l->radius;
        l->max.vx = l->cpos.vx + l->radius;
        l->min.vy = l->cpos.vy - l->radius;
        l->max.vy = l->cpos.vy + l->radius;
        l->min.vz = l->cpos.vz - l->radius;
        l->max.vz = l->cpos.vz + l->radius;
        l++;
    }
    func_80015538(gRenderGlobal.unkFrame, 0, 0x10);
    func_80015538(gRenderGlobal.visible, 0, 0x10);
    func_8005715C();
    func_8005586C();
    func_8006260C();
    func_80053190();
    func_8005CE3C();
    func_8006131C();
    func_80056DD4();
    func_800571F0();
    func_80055964();
    gRenderGlobal.frame++;
}
#endif

void func_80062FFC(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        gte_stsxy(&p->sxy);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_80063048(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006306C(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006308C(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80062FFC(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_80090A28 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80063048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006306C((SVECTOR *)(sp->normal + t->n), &sp->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = t->uv0;
            *(u32 *)&FT3P->u1 = t->uv1;
            *(u16 *)&FT3P->u2 = t->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            FT3P->code = (sp->hdr.b.mode & 2) | 0x24;
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80063048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006306C((SVECTOR *)(sp->normal + q->n), &sp->col);
        ft4:
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            FT4P->code = (sp->hdr.b.mode & 2) | 0x2C;
            break;
        }
        case 0x25: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80063048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80063048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            v3 = (ProjVtx *)(vbase + q->v[3]);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = q->uv0;
            *(u32 *)&GT4P->u1 = q->uv1;
            *(u16 *)&GT4P->u2 = q->uv2;
            *(u16 *)&GT4P->u3 = q->uv3;
            gte_strgb(&GT4P->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            func_8006306C((SVECTOR *)(sp->normal + q->n), &sp->col);
            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto ft4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_800639D8(DrawPart *p) {
    Material *cur;
    void *e;
    TmdObj *obj;

    cur = NULL;
    for (; p->mtx != -1; p++) {
        if (cur != p->mat) {
            cur = p->mat;
            SetColorMatrix((MATRIX *)cur->color);
            SetBackColor(cur->back[0], cur->back[1], cur->back[2]);
            {
                u32 f = cur->fog * 2;
                SetFogNearFar(f >> 5, f >> 3, 160);
            }
        }
        gte_SetLightMatrix(&cur->light[p->mtx]);
        gte_SetRotMatrix(&gRenderGlobal.mats[p->mtx]);
        gte_SetTransMatrix((MATRIX *)((u8 *)p - 0x14));
#ifdef AC_NATIVE
        {
            Area *ta = (Area *)p->model;
            VECTOR trel = { (ta->unk10 - gRenderGlobal.view.t[0]) << 2,
                            (ta->unk12 - gRenderGlobal.view.t[1]) << 2,
                            (ta->unk14 - gRenderGlobal.view.t[2]) << 2 };
            ac1_set_terrain_precise_transform(&gRenderGlobal.view, &gRenderGlobal.mats[4 + p->mtx], &trel, 0.125);
        }
#endif
        e = gRenderGlobal.modelTable[p->model->unk1E];
        obj = (TmdObj *)((u8 *)e + ((s32 *)e)[2] + p->objOfs);
        if (cur->fog == 0) {
            func_8006308C(obj, p->model->unk30 >> 28, 120);
        } else {
            func_80063BE8(obj, p->model->unk30 >> 28, 120);
        }
#ifdef AC_NATIVE
        Gte_ClearPreciseTransform();
#endif
    }
}

void func_80063B94(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        gte_stsxy(&p->sxy);
        gte_stdp(&p->p);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_80063BE8(TmdObj *obj, s32 palette, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    RenderScratch *sp = (RenderScratch *)Ac1_Scratchpad;

    sp->nprim = obj->nprim;
    if (obj->nprim == 0) {
        return;
    }
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80063B94(obj->vert, obj->nvert);
    sp->vert = obj->vert;
    sp->normal = obj->normal;
    sp->clut = D_80090A28 + palette * 128;
    pkt = obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006464C((SVECTOR *)(sp->normal + t->n), &sp->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&sp->lit);
            gte_ldrgb(&sp->lit);
            func_8006466C(v0->p);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_8006466C(v1->p);
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            gte_strgb(&GT3P->r1);
            func_8006466C(v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_8006464C((SVECTOR *)(sp->normal + q->n), &sp->col);
        ft4:
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            gte_strgb(&sp->lit);
            gte_ldrgb(&sp->lit);
            func_8006466C(v0->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r0);
            func_8006466C(v1->p);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r1);
            func_8006466C(v2->p);
            setlen(prim, 12);
            gte_strgb(&GT4P->r2);
            func_8006466C(v3->p);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x25: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + t->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (t->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + q->n);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[0] >> 1)))->pad);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[1] >> 1)))->pad);
            gte_lddp(v1->p);
            gte_ncds();
            v3 = (ProjVtx *)(vbase + q->v[3]);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[2] >> 1)))->pad);
            gte_lddp(v2->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = q->uv0;
            *(u32 *)&GT4P->u1 = q->uv1;
            *(u16 *)&GT4P->u2 = q->uv2;
            *(u16 *)&GT4P->u3 = q->uv3;
            gte_strgb(&GT4P->r2);
            gte_ldrgb(sp->clut + ((SVECTOR *)((u8 *)sp->vert + (q->v[3] >> 1)))->pad);
            gte_lddp(v3->p);
            gte_ncds();
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            func_8006464C((SVECTOR *)(sp->normal + q->n), &sp->col);
            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto ft4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_800645E8(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_8006460C(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80064628(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006464C(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006466C(long p) {
    gte_lddp(p);
    gte_dpcs();
}

void func_80064684(u16 idx, s32 otOfs) {
    u32 *pkt;
    u8 *vbase;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    s32 otz;
    RenderScratchB *sp = (RenderScratchB *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->col.r = sp->col.g = sp->col.b = 0x40;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    if (gRenderGlobal.depthCue == 0) {
        func_80064BE8(sp->obj->vert, sp->obj->nvert);
    } else {
        func_80063B94(sp->obj->vert, sp->obj->nvert);
    }
    sp->normal = sp->obj->normal;
    sp->vert = gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *t = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + t->v[0]);
            v1 = (ProjVtx *)(vbase + t->v[1]);
            v2 = (ProjVtx *)(vbase + t->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800645E8((SVECTOR *)(sp->normal + t->n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_8006460C(&v1->col, v1->p);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_8006460C(&v2->col, v2->p);
            *(u32 *)&GT3P->u0 = t->uv0;
            *(u32 *)&GT3P->u1 = t->uv1;
            *(u16 *)&GT3P->u2 = t->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->ot + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            func_80064628(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800645E8((SVECTOR *)(sp->normal + q->n), &v0->col, v0->p);
        gt4:
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_8006460C(&v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_8006460C(&v2->col, v2->p);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_8006460C(&v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->ot + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x6C: {
            PktFT4 *q = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + q->v[0]);
            func_800645E8((SVECTOR *)(sp->normal + q->n), &v0->col, v0->p);
            v1 = (ProjVtx *)(vbase + q->v[1]);
            v2 = (ProjVtx *)(vbase + q->v[2]);
            goto gt4;
        }
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_80064BE8(SVECTOR *v, s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;

    do {
        gte_ldv0(v);
        gte_rtps();
        AC1_PGXP_STORE(p);
        v++;
        p->p = 0;
        gte_stsxy(&p->sxy);
        gte_stszotz(&p->sz);
        p++;
    } while (--n);
}

void func_80064C3C(u16 arg0, s32 arg1, s32 arg2, u16 arg3, s32 arg4) {
    func_800658B8(arg2);
    if (arg3 == 0) {
        func_80064DC8(arg0, arg1, arg4);
    } else {
        func_8006611C(arg0, arg1, arg3, arg4);
    }
}

/* Projects n source vertices into vtx[], storing the depth cue when gRenderGlobal.depthCue is set. */
void func_80064CB8(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjVtx *q;

    do {
        if (gRenderGlobal.depthCue != 0) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
        } else {
            q = p;
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            q->p = 0;
            gte_stsxy(&p->sxy);
            gte_stszotz(&p->sz);
        }
        do {
            p++;
        } while (0);
    } while (--n);
}

void func_80064D64(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_80064D88(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_80064DAC(CVECTOR *rgb, long p) {
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

/*
 * func_8005804C for point-lit models: the lights (func_800672CC) leave the lit base colour at
 * scratch 0xE0, loaded once; projection through func_80064CB8. Retail counts the primitives twice.
 */
void func_80064DC8(u16 idx, s32 otOfs, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchL *sp = (RenderScratchL *)Ac1_Scratchpad;

    sp->near = 0;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_800672CC();
    gte_ldrgb(&sp->acc);
    if (extra != 0) {
        func_80064CB8(sp->obj->nvert + sp->obj->nextra);
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        func_80064CB8(sp->obj->nvert);
        sp->nprim = sp->obj->nprim;
    }
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    if (extra != 0) {
        sp->nprim += sp->obj->unkE & 0x1FF;
    }
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80064D64(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80064D64(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_lddp(v0->p);
            gte_ncds();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80064D64(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80064D64(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv3(sp->normal + k->nv[0].n, sp->normal + k->nv[1].n, sp->normal + k->nv[2].n);
            gte_lddp(v0->p);
            gte_ncdt();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            gte_ldv0(sp->normal + k->nv[3].n);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            gte_lddp(v0->p);
            gte_ncds();
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

/* Copies the volume lights in mask (bit i: gRenderGlobal.vlight[i]) into the light scratchpad,
   scaled up by D_801987CC, until four are there. */
void func_800658B8(u32 mask) {
    LightScratch *sc = (LightScratch *)Ac1_Scratchpad;
    PointLight *sl = sc->light;
    VolLight *l = gRenderGlobal.vlight;
    s32 i = gRenderGlobal.nvlight;

    sc->nlights = 0;
    while (--i != -1) {
        if (mask & 1) {
            sl->x = l->cpos.vx << D_801987CC;
            sl->y = l->cpos.vy << D_801987CC;
            sl->z = l->cpos.vz << D_801987CC;
            sl->min.vx = l->min.vx << D_801987CC;
            sl->max.vx = l->max.vx << D_801987CC;
            sl->min.vy = l->min.vy << D_801987CC;
            sl->max.vy = l->max.vy << D_801987CC;
            sl->min.vz = l->min.vz << D_801987CC;
            sl->max.vz = l->max.vz << D_801987CC;
            *(u32 *)&sl->col = *(u32 *)&l->col;
            sl->radius = l->radius << D_801987CC;
            sl++;
            if (++sc->nlights >= 4) {
                return;
            }
        }
        mask >>= 1;
        l++;
    }
}

/*
 * func_80058B04 for point-lit models: sets the lights up with func_800658B8, then draws each part
 * under D_800B1228 with func_80064DC8, or func_8006611C when a vertex-colour mask is given.
 */
void func_800659EC(ModelInst *model, ModelInfo *info, s32 otOfs, s32 lights, u16 mask, s32 extra,
                   s32 base) {
    ModelScratchL *sp = (ModelScratchL *)Ac1_Scratchpad;
    AnimPart *p;
    s32 n;
    s32 idx;

    p = model->parts;
    n = info->nparts;
    func_800658B8(lights);
    {
        u32 *s;
        u32 *d;
        s32 i;
        s = (u32 *)&D_800B1228;
        d = (u32 *)&sp->S;
        for (i = 5; i != 0; i--) {
            *d++ = *s++;
        }
    }
    sp->S.t[0] = D_800B1228.t[0];
    sp->S.t[1] = D_800B1228.t[1];
    sp->S.t[2] = D_800B1228.t[2];
    for (n--; n != -1; p++, n--) {
        if (p->obj >= 0) {
            gte_SetRotMatrix(&sp->S);
            gte_SetTransMatrix(&sp->S);
            gte_ldlv0(p->world.t);
            gte_rtv0tr();
            gte_stlvnl(&sp->t);
            gte_ldclmv(&p->world.m[0][0]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][0]);
            gte_ldclmv(&p->world.m[0][1]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][1]);
            gte_ldclmv(&p->world.m[0][2]);
            gte_rtir();
            gte_stclmv(&sp->R.m[0][2]);
            gte_SetRotMatrix(&sp->R);
            gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
            idx = p->obj + base;
            gRenderGlobal.vtxSrc = ((TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4))->vert;
            if (mask == 0) {
                func_80064DC8(idx, otOfs, (1 << p->obj) & extra);
            } else {
                func_8006611C(idx, otOfs, mask, (1 << p->obj) & extra);
            }
        }
    }
}

/*
 * func_80058E04 for the point-lit renderer: projects the vertices with depth cue and colours the
 * flagged ones by adding the flag's ramp entry to the lit base colour (o->colL), clamped to 255.
 */
void func_80065CF8(ColorObj *o, u16 mask, s32 extra) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    s32 n = o->mesh->nvert;
    CVECTOR *ramp;
    CVECTOR *e;
    s32 shift;
    s32 f;
    s32 k;
    s32 nib;
    s32 r;
    s32 g;
    s32 b;

    if (mask == 0xF) {
        ramp = D_80090928;
        shift = 0;
    single:
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                e = &ramp[f >> shift];
                r = o->colL.r + e->r;
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                g = o->colL.g + e->g;
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                b = o->colL.b + e->b;
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->colL;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    } else if (mask == 0xF0) {
        ramp = D_80090968;
        shift = 4;
        goto single;
    } else if (mask == 0xF00) {
        ramp = D_800909A8;
        shift = 8;
        goto single;
    } else if (mask == 0xF000) {
        ramp = D_800909E8;
        shift = 12;
        goto single;
    } else {
        do {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            f = v->pad & mask;
            if (f != 0) {
                ramp = D_80090928;
                r = o->colL.r;
                g = o->colL.g;
                b = o->colL.b;
                for (k = 4; k != 0; k--) {
                    nib = f & 0xF;
                    f >>= 4;
                    if (nib != 0) {
                        e = &ramp[nib];
                        r += e->r;
                        g += e->g;
                        b += e->b;
                    }
                    ramp += 0x10;
                }
                if (r >= 0x100) {
                    p->col.r = 0xFF;
                } else {
                    p->col.r = r;
                }
                if (g >= 0x100) {
                    p->col.g = 0xFF;
                } else {
                    p->col.g = g;
                }
                if (b >= 0x100) {
                    p->col.b = 0xFF;
                } else {
                    p->col.b = b;
                }
            } else {
                p->col = o->colL;
            }
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        } while (--n);
    }
    if (gRenderGlobal.depthCue == 0) {
        p = gRenderGlobal.vtx;
        n = o->mesh->nvert;
        do {
            p->p = 0;
            p++;
        } while (--n);
    }
    if (extra != 0) {
        n = o->mesh->nextra;
        while (--n != -1) {
            gte_ldv0(v);
            gte_rtps();
            AC1_PGXP_STORE(p);
            v++;
            gte_stsxy(&p->sxy);
            gte_stdp(&p->p);
            gte_stszotz(&p->sz);
            p++;
        }
    }
}

void func_80066048(long *opz, long sxy0, long sxy1, long sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006606C(SVECTOR *v, CVECTOR *rgb, long p) {
    gte_ldsv(v);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_dpcl();
}

void func_800660A0(SVECTOR *v0, CVECTOR *rgb, long p) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncds();
}

void func_800660C4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, CVECTOR *rgb, long p) {
    gte_ldv3(v0, v1, v2);
    gte_ldrgb(rgb);
    gte_lddp(p);
    gte_ncdt();
}

void func_800660FC(SVECTOR *v) {
    gte_stsv(v);
}

void func_8006611C(u16 idx, s32 otOfs, u16 mask, s32 extra) {
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    s32 otz;
    u8 *prim;
    u8 *vbase;
    RenderScratchL *sp = (RenderScratchL *)Ac1_Scratchpad;

    sp->near = 0;
    sp->shift3 = D_801987CC + 15;
    sp->shift4 = D_801987CC + 3;
    sp->ot = gRenderGlobal.ot + otOfs;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nvert == 0) {
        return;
    }
    func_800672CC();
    func_80065CF8((ColorObj *)sp, mask, extra);
    sp->normal = sp->obj->normal;
    pkt = sp->obj->prim;
    if (extra != 0) {
        sp->nprim = sp->obj->nprim + (sp->obj->unkE & 0x1FF);
    } else {
        sp->nprim = sp->obj->nprim;
    }
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    if ((u32)sp->primEnd < (u32)(sp->prim + sp->nprim * 4 + sp->nprim * 16 + sp->nprim * 32)) {
        return;
    }
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x25: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            func_800660FC(&sp->lit2);
            func_8006606C(&sp->lit2, &v0->col, v0->p);
            gte_strgb(&GT3P->r0);
            func_8006606C(&sp->lit2, &v1->col, v1->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            gte_strgb(&GT3P->r1);
            func_8006606C(&sp->lit2, &v2->col, v2->p);
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x2D: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            gte_ldv0(sp->normal + k->n);
            gte_ncs();
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            func_800660FC(&sp->lit2);
            func_8006606C(&sp->lit2, &v0->col, v0->p);
            gte_strgb(&GT4P->r0);
            func_8006606C(&sp->lit2, &v1->col, v1->p);
            gte_strgb(&GT4P->r1);
            func_8006606C(&sp->lit2, &v2->col, v2->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            gte_strgb(&GT4P->r2);
            func_8006606C(&sp->lit2, &v3->col, v3->p);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x35: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660A0((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r0);
            func_800660A0((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            /* retail stores corner 1's colour into r0 as well */
            gte_strgb(&GT3P->r0);
            gte_strgb(&GT3P->r1);
            func_800660A0((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            GT3P->code = sp->hdr.b.mode & 0xFE;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&GT3P->r2);
            break;
        }
        case 0x3D: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660A0((SVECTOR *)(sp->normal + k->nv[0].n), &v0->col, v0->p);
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_800660A0((SVECTOR *)(sp->normal + k->nv[1].n), &v1->col, v1->p);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_800660A0((SVECTOR *)(sp->normal + k->nv[2].n), &v2->col, v2->p);
            gte_strgb(&GT4P->r2);
            func_800660A0((SVECTOR *)(sp->normal + k->nv[3].n), &v3->col, v3->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode & 0xFE;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0x24: {
            PktFT3 *k = (PktFT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660A0((SVECTOR *)(sp->normal + k->n), &sp->acc, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x2C: {
            PktFT4 *k = (PktFT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660A0((SVECTOR *)(sp->normal + k->n), &sp->acc, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->v[3]);
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            break;
        }
        case 0x34: {
            PktGT3 *k = (PktGT3 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660C4((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->acc, v0->p);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            *(u32 *)&GT3P->u0 = k->uv0;
            *(u32 *)&GT3P->u1 = k->uv1;
            *(u16 *)&GT3P->u2 = k->uv2;
            setlen(prim, 9);
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            gte_strgb3(&GT3P->r0, &GT3P->r1, &GT3P->r2);
            GT3P->code = sp->hdr.b.mode;
            break;
        }
        case 0x3C: {
            PktGT4 *k = (PktGT4 *)pkt;

            v0 = (ProjVtx *)(vbase + k->nv[0].v);
            v1 = (ProjVtx *)(vbase + k->nv[1].v);
            v2 = (ProjVtx *)(vbase + k->nv[2].v);
            func_80066048(&sp->opz, v0->sxy, v1->sxy, v2->sxy);
            if (AC1_PGXP_NCLIP(v0, v1, v2, sp->opz) <= 0) break;
            func_800660C4((SVECTOR *)(sp->normal + k->nv[0].n), (SVECTOR *)(sp->normal + k->nv[1].n),
                          (SVECTOR *)(sp->normal + k->nv[2].n), &sp->acc, v0->p);
            prim = sp->prim;
            v3 = (ProjVtx *)(vbase + k->nv[3].v);
            sp->prim += sizeof(POLY_GT4);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb3(&GT4P->r0, &GT4P->r1, &GT4P->r2);
            /* retail lights the fourth corner with corner 0's depth-cue value */
            func_800660A0((SVECTOR *)(sp->normal + k->nv[3].n), &sp->acc, v0->p);
            *(u32 *)&GT4P->u0 = k->uv0;
            *(u32 *)&GT4P->u1 = k->uv1;
            *(u16 *)&GT4P->u2 = k->uv2;
            *(u16 *)&GT4P->u3 = k->uv3;
            setlen(prim, 12);
            GT4P->code = sp->hdr.b.mode;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            gte_strgb(&GT4P->r3);
            break;
        }
        case 0xA4: {
            PktF3U *k = (PktF3U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->r0 = k->rgb;
            *(u32 *)&FT3P->u0 = k->uv0;
            *(u32 *)&FT3P->u1 = k->uv1;
            *(u16 *)&FT3P->u2 = k->uv2;
            setlen(prim, 7);
            FT3P->code = sp->hdr.b.mode & 0x7F;
            otz = ((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift3;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG3(sp->ot + otz, prim, v0, v1, v2);
            break;
        }
        case 0xAC: {
            PktF4U *k = (PktF4U *)pkt;

            v0 = (ProjVtx *)(vbase + k->v[0]);
            v1 = (ProjVtx *)(vbase + k->v[1]);
            v2 = (ProjVtx *)(vbase + k->v[2]);
            v3 = (ProjVtx *)(vbase + k->v[3]);
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->r0 = k->rgb;
            *(u32 *)&FT4P->u0 = k->uv0;
            *(u32 *)&FT4P->u1 = k->uv1;
            *(u16 *)&FT4P->u2 = k->uv2;
            *(u16 *)&FT4P->u3 = k->uv3;
            setlen(prim, 9);
            FT4P->code = sp->hdr.b.mode & 0x7F;
            otz = (v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4;
            if (sp->near >= otz) break;
            addPrim(sp->ot + otz, prim);
            AC1_PGXP_TAG4(sp->ot + otz, prim, v0, v1, v2, v3);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_800672A4(SVECTOR *v0, VECTOR *v1) {
    gte_ldv0(v0);
    gte_rtv0tr();
    gte_stlvnl(v1);
}

void func_800672CC(void) {
    PointLight *l;
    s32 n;
    s32 sum;
    s32 lzc;
    s32 shift;
    s32 idx;
    LightScratch *sp = (LightScratch *)Ac1_Scratchpad;

    func_800672A4(sp->obj->pos, &sp->pos);
    *(u32 *)&sp->acc = 0x404040;
    n = sp->nlights;
    l = sp->light;
    do {
        sp->d.vx = sp->pos.vx - l->x;
        sp->d.vy = sp->pos.vy - l->y;
        sp->d.vz = sp->pos.vz - l->z;
        gte_ldlvl(&sp->d);
        gte_sqr0();
        gte_stlvnl(&sp->sq);
        sum = sp->sq.vx + sp->sq.vy + sp->sq.vz;
        gte_ldlzc(sum);
        gte_nop();
        gte_stlzc(&lzc);
        lzc &= ~1;
        idx = lzc - 24;
        shift = (31 - lzc) >> 1;
        if (idx <= 0) {
            idx = sum >> (24 - lzc);
        } else {
            idx = sum << idx;
        }
        sum = D_80031564[idx] << shift;
        sum = sum / l->radius;
        if (sum > 0x1000) {
            sum = 0x1000;
        }
        gte_lddp(0x1000 - sum);
        gte_ldcv(&l->col);
        gte_gpf12();
        gte_lddp(sum);
        gte_ldcv(&sp->acc);
        gte_gpl12();
        gte_stcv(&sp->acc);
        l++;
    } while (--n);
}

/*
 * Tints obj's n vertices with every light whose cube (radius) overlaps obj's bounding box: on the
 * first such light the vertex colours are reset from obj's palette and the object's yaw loaded;
 * each light then brings vertices inside its cube toward its colour, by 1 - distance / radius.
 * Returns 1 if any light touched the object.
 */
s32 func_800674B0(VolObj *obj, s32 n) {
    SVECTOR lo;
    SVECTOR hi;
    s32 lzc;
    SVECTOR *v;
    ProjVtx *p;
    s32 i;
    s32 sum;
    s32 shift;
    s32 idx;
    VolScratch *sp = (VolScratch *)Ac1_Scratchpad;

    sp->hit = 0;
    sp->count = gRenderGlobal.nvlight;
    if (sp->count != 0) {
        sp->l = gRenderGlobal.vlight;
        sp->box = obj->box;
        do {
            if ((sp->l->flags & 1) && sp->l->owner != obj && sp->l->unkA == 0 &&
                sp->box.min.vx < sp->l->x + sp->l->radius && sp->box.max.vx > sp->l->x - sp->l->radius &&
                sp->box.min.vy < sp->l->y + sp->l->radius && sp->box.max.vy > sp->l->y - sp->l->radius &&
                sp->box.min.vz < sp->l->z + sp->l->radius && sp->box.max.vz > sp->l->z - sp->l->radius) {
                if (sp->hit == 0) {
                    sp->coltab = D_80090A28 + (obj->flags >> 28) * 128;
                    sp->pos = obj->pos;
                    p = gRenderGlobal.vtx;
                    v = gRenderGlobal.vtxSrc;
                    i = n;
                    do {
                        *(u32 *)&p->col = *(u32 *)(sp->coltab + v->pad);
                        if (v->pad != 0) {
                            p->col.cd = 1;
                        }
                        p++;
                        v++;
                    } while (--i);
                    func_80013AFC(sp->pos.pad << 10, &sp->m);
                    SetRotMatrix(&sp->m);
                    sp->m.t[0] = sp->m.t[1] = sp->m.t[2] = 0;
                    SetTransMatrix(&sp->m);
                }
                sp->rel.vx = (sp->l->x - sp->pos.vx) << 2;
                sp->rel.vy = (sp->l->y - sp->pos.vy) << 2;
                sp->rel.vz = (sp->l->z - sp->pos.vz) << 2;
                gte_ldv0(&sp->rel);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                lo.vx = sp->t.vx - (sp->l->radius << 2);
                hi.vx = sp->t.vx + (sp->l->radius << 2);
                lo.vy = sp->t.vy - (sp->l->radius << 2);
                hi.vy = sp->t.vy + (sp->l->radius << 2);
                lo.vz = sp->t.vz - (sp->l->radius << 2);
                hi.vz = sp->t.vz + (sp->l->radius << 2);
                sp->vtx = gRenderGlobal.vtx;
                v = gRenderGlobal.vtxSrc;
                sp->n = n;
                do {
                    if (v->vx > lo.vx && v->vx < hi.vx && v->vy > lo.vy && v->vy < hi.vy &&
                        v->vz > lo.vz && v->vz < hi.vz) {
                        sp->d.vx = v->vx - sp->t.vx;
                        sp->d.vy = v->vy - sp->t.vy;
                        sp->d.vz = v->vz - sp->t.vz;
                        gte_ldlvl(&sp->d);
                        gte_sqr0();
                        gte_stlvnl(&sp->sq);
                        sum = sp->sq.vx + sp->sq.vy + sp->sq.vz;
                        gte_ldlzc(sum);
                        gte_nop();
                        gte_stlzc(&lzc);
                        lzc &= ~1;
                        idx = lzc - 24;
                        shift = (31 - lzc) >> 1;
                        if (idx <= 0) {
                            idx = sum >> (24 - lzc);
                        } else {
                            idx = sum << idx;
                        }
                        sum = D_80031564[idx] << shift;
                        sum = (sum >> 2) / sp->l->radius;
                        if (sum > 0x1000) {
                            sum = 0x1000;
                        }
                        gte_lddp(0x1000 - sum);
                        gte_ldcv(&sp->l->col);
                        gte_gpf12();
                        gte_lddp(sum);
                        gte_ldcv(&sp->vtx->col);
                        gte_gpl12();
                        gte_stcv(&sp->vtx->col);
                        sp->vtx->col.cd = 1;
                    }
                    v++;
                    sp->vtx++;
                } while (--sp->n);
                sp->hit = 1;
            }
            sp->l++;
        } while (--sp->count);
    }
    return sp->hit;
}

/* Which volume lights reach the box about p (rxz across, ry up): bit i for gRenderGlobal.vlight[i]
   when the light is on and its cube overlaps. */
s32 func_80067AB4(SVECTOR *p, s32 rxz, s32 ry) {
    u8 unused[1]; /* retail keeps an 8-byte frame it never touches */
    s32 n = gRenderGlobal.nvlight;
    s32 bits = 0;
    VolLight *l = &gRenderGlobal.vlight[n];
    s32 i = n;

    while (--i != -1) {
        l--;
        bits <<= 1;
        if (l->unkA == 0 && p->vx - rxz <= l->x + l->radius && p->vx + rxz >= l->x - l->radius &&
            p->vy - ry <= l->y + l->radius && p->vy >= l->y - l->radius &&
            p->vz - rxz <= l->z + l->radius && p->vz + rxz >= l->z - l->radius) {
            bits |= 1;
        }
    }
    return bits;
}

void func_80067BAC(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

/*
 * Projects the mesh's n vertices with the classification pipelined behind the GTE: while vertex
 * i is being projected, vertex i-1's results (left in the scratchpad) are classified into its
 * ProjVtx: depth class by sz (0 = far, 1 = mid, 2 = near; sz 0 = behind, clip 0x1F) and screen
 * clip bits against 320 x 240. Each classification is a do-while(0) block left with break, as
 * retail's allocation and block layout show.
 */
void func_80067BE0(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjScratch *sc = (ProjScratch *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat202_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_80067BAC(v, &sc->s.sxy, &sc->p, &sc->otz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    if (--n != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
#ifdef AC_NATIVE
            ac1_pgxp_capture_last(&next_pv);
            AC1_PGXP_PUT(p, cur_pv);
            cur_pv = next_pv;
#endif
            do {
                p->sz = sc->otz;
                if (sc->otz < 1000) {
                    if (sc->otz < 80) {
                        p->zcls = 2;
                        if (sc->otz == 0) {
                            p->clip = 0x1F;
                            break;
                        }
                    } else {
                        p->zcls = 1;
                    }
                } else {
                    p->zcls = 0;
                }
                p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
                if ((s16)sc->s.h.x < -wide_m) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320 + wide_m) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#else
                if ((s16)sc->s.h.x < 0) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#endif
                if ((s16)sc->s.h.y < 0) {
                    p->clip |= 4;
                } else if ((s16)sc->s.h.y > 240) {
                    p->clip |= 8;
                }
            } while (0);
            v++;
            p++;
            gte_stsxy(&sc->s.sxy);
            gte_stszotz(&sc->otz);
        } while (--n);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    do {
        p->sz = sc->otz;
        if (sc->otz < 1000) {
            if (sc->otz < 80) {
                p->zcls = 2;
                if (sc->otz == 0) {
                    p->clip = 0x1F;
                    break;
                }
            } else {
                p->zcls = 1;
            }
        } else {
            p->zcls = 0;
        }
        p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
        if ((s16)sc->s.h.x < -wide_m) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if ((s16)sc->s.h.x < 0) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if ((s16)sc->s.h.y >= 0) {
            if ((s16)sc->s.h.y > 240) {
                p->clip |= 8;
            }
        } else {
            p->clip |= 4;
        }
    } while (0);
}

s32 func_80067E54(s32 sxy0, s32 sxy1, s32 sxy2) {
    s32 opz;

    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(&opz);
    return opz;
}

void func_80067E84(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80067EA4(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

/*
 * The subdividing coloured-vertex renderer: func_80068D18 for meshes whose vertices may carry a
 * colour (ProjVtx.col.cd set). A face is drawn flat-lit, or Gouraud from its corners' colours when
 * any has one; near faces queue for the FT / GT subdividers the same way.
 */
void func_80067EBC(u16 idx) {
#ifdef AC_NATIVE
    static DivEntry q0[0x100];
    static DivEntry q1[0x100];
    static DivEntry q2[0x100];
    static DivEntry q3[0x100];
#else
    DivEntry q0[0x100];
    DivEntry q1[0x100];
    DivEntry q2[0x100];
    DivEntry q3[0x100];
#endif
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    u8 *vbase;
    u32 z;
    s32 n;
    s32 otz;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    if (sp->obj->nprim == 0) {
        return;
    }
    sp->nprim = sp->obj->nprim;
    sp->r2 = sp->g2 = sp->b2 = 0x40;
    sp->q[0] = q0;
    sp->q[1] = q1;
    sp->q[2] = q2;
    sp->q[3] = q3;
    sp->shift = D_801987C8 + 15;
    sp->shift4 = D_801987C8 + 3;
    sp->otbase = gRenderGlobal.ot + 120;
    vbase = (u8 *)gRenderGlobal.vtx;
    func_80067BE0(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vsrc = (u8 *)gRenderGlobal.vtxSrc;
    pkt = sp->obj->prim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    do {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFC) {
        case 0x24:
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto near3;
        ft3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80067E54(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd) goto gt3;
            gte_ldv0(sp->normal + ((PktFT3 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        gt3:
            func_80067E84((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), &v0->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_80067EA4(&v1->col);
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_80067EA4(&v2->col);
            *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            gte_strgb(&GT3P->r2);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        near3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80067E54(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft3;
            }
            if ((v0->col.cd | v1->col.cd | v2->col.cd) == 0) {
                DIV_QUEUE(1, n);
            } else {
                DIV_QUEUE(3, n);
            }
            break;
        case 0x2C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near4;
        ft4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80067E54(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) goto gt4;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        gt4:
            func_80067E84((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), &v0->col);
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80067EA4(&v1->col);
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80067EA4(&v2->col);
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_80067EA4(&v3->col);
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            gte_strgb(&GT4P->r3);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80067E54(v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft4;
            }
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                DIV_QUEUE(0, n);
            } else {
                DIV_QUEUE(2, n);
            }
            break;
        case 0x6C:
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near6c;
        ft4b:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) goto gt4;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBF;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near6c:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4b;
#endif
                n = sp->hdr.b.flag & 7;
            } else {
                n = sp->hdr.b.flag >> 3;
            }
            if (n == 0) goto ft4b;
            if ((v0->col.cd | v1->col.cd | v2->col.cd | v3->col.cd) == 0) {
                DIV_QUEUE(0, n);
            } else {
                DIV_QUEUE(2, n);
            }
            break;
        }
        pkt += sp->hdr.b.ilen;
    } while (--sp->nprim);
    sp->shift -= 14;
    sp->q[1]->pkt = NULL;
    func_80069F04(q1);
    sp->q[0]->pkt = NULL;
    func_8006A7EC(q0);
    sp->q[3]->pkt = NULL;
    func_8006C580(q3);
    sp->q[2]->pkt = NULL;
    func_8006D0C0(q2);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_80068A10(SVECTOR *v0, s32 *sxy, s32 *p, s32 *otz) {
    gte_ldv0(v0);
    gte_rtps();
    gte_stsxy(sxy);
    gte_stdp(p);
    gte_stszotz(otz);
}

void func_80068A44(s32 n) {
    ProjVtx *p = gRenderGlobal.vtx;
    SVECTOR *v = gRenderGlobal.vtxSrc;
    ProjScratch *sc = (ProjScratch *)Ac1_Scratchpad;
#ifdef AC_NATIVE
    const s32 wide_m = fdat202_wide_margin();
    Ac1PgxpVtx cur_pv, next_pv;
#endif

    func_80068A10(v, &sc->s.sxy, &sc->p, &sc->otz);
#ifdef AC_NATIVE
    ac1_pgxp_capture_last(&cur_pv);
#endif
    v++;
    if (--n != 0) {
        do {
            gte_ldv0(v);
            gte_rtps();
#ifdef AC_NATIVE
            ac1_pgxp_capture_last(&next_pv);
            AC1_PGXP_PUT(p, cur_pv);
            cur_pv = next_pv;
#endif
            do {
                p->sz = sc->otz;
                if (sc->otz < 1000) {
                    if (sc->otz < 80) {
                        p->zcls = 2;
                        if (sc->otz == 0) {
                            p->clip = 0x1F;
                            break;
                        }
                    } else {
                        p->zcls = 1;
                    }
                } else {
                    p->zcls = 0;
                }
                p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
                if ((s16)sc->s.h.x < -wide_m) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320 + wide_m) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#else
                if ((s16)sc->s.h.x < 0) {
                    p->clip = 1;
                } else if ((s16)sc->s.h.x > 320) {
                    p->clip = 2;
                } else {
                    p->clip = 0;
                }
#endif
                if ((s16)sc->s.h.y < 0) {
                    p->clip |= 4;
                } else if ((s16)sc->s.h.y > 240) {
                    p->clip |= 8;
                }
            } while (0);
            v++;
            p++;
            gte_stsxy(&sc->s.sxy);
            gte_stszotz(&sc->otz);
        } while (--n);
    }
#ifdef AC_NATIVE
    AC1_PGXP_PUT(p, cur_pv);
#endif
    do {
        p->sz = sc->otz;
        if (sc->otz < 1000) {
            if (sc->otz < 80) {
                p->zcls = 2;
                if (sc->otz == 0) {
                    p->clip = 0x1F;
                    break;
                }
            } else {
                p->zcls = 1;
            }
        } else {
            p->zcls = 0;
        }
        p->sxy = sc->s.sxy;
#ifdef AC_NATIVE
        if ((s16)sc->s.h.x < -wide_m) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320 + wide_m) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#else
        if ((s16)sc->s.h.x < 0) {
            p->clip = 1;
        } else if ((s16)sc->s.h.x > 320) {
            p->clip = 2;
        } else {
            p->clip = 0;
        }
#endif
        if ((s16)sc->s.h.y >= 0) {
            if ((s16)sc->s.h.y > 240) {
                p->clip |= 8;
            }
        } else {
            p->clip |= 4;
        }
    } while (0);
}

s32 func_80068CB8(s32 *opz, s32 sxy0, s32 sxy1, s32 sxy2) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
    return *opz;
}

void func_80068CE0(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_80068D00(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

/*
 * The subdividing palette renderer: batch 12's modes with clip codes. A face with every corner
 * off one screen edge is dropped; one wholly in front of the near limit is drawn here. A face with
 * a corner beyond it (zcls 1) or crossing it (zcls 2+) is queued with its split depth (flag & 7,
 * or flag >> 3) for the subdividers: FT3 and GT3 through func_80069F04 / func_8006B0BC, FT4 and
 * GT4 through func_8006A7EC / func_8006BC30.
 */
void func_80068D18(u16 idx, s32 palette) {
#ifdef AC_NATIVE
    static DivEntry q0[0x100];
    static DivEntry q1[0x100];
    static DivEntry q2[0x100];
    static DivEntry q3[0x100];
#else
    DivEntry q0[0x100];
    DivEntry q1[0x100];
    DivEntry q2[0x100];
    DivEntry q3[0x100];
#endif
    u32 *pkt;
    ProjVtx *v0;
    ProjVtx *v1;
    ProjVtx *v2;
    ProjVtx *v3;
    u8 *prim;
    u8 *vbase;
    u32 z;
    s32 n;
    s32 otz;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->r2 = sp->g2 = sp->b2 = 0x40;
    sp->q[0] = q0;
    sp->q[1] = q1;
    sp->q[2] = q2;
    sp->q[3] = q3;
    sp->shift = D_801987C8 + 15;
    sp->shift4 = D_801987C8 + 3;
    sp->otbase = gRenderGlobal.ot + 120;
    vbase = (u8 *)gRenderGlobal.vtx;
    sp->obj = (TmdObj *)(gRenderGlobal.tmd + (idx * 32 + 0xC) - idx * 4);
    func_80068A44(sp->obj->nvert);
    sp->normal = sp->obj->normal;
    sp->vsrc = (u8 *)gRenderGlobal.vtxSrc;
    sp->coltab = D_80090A28 + palette * 128;
    pkt = sp->obj->prim;
    sp->nprim = sp->obj->nprim;
    sp->prim = (u8 *)D_801A5F24[0]->unk8;
    sp->primEnd = D_801A5F24[0]->unk4;
    while (sp->nprim-- != 0) {
        sp->hdr.word = *pkt++;
        switch (sp->hdr.b.mode & 0xFD) {
        case 0x24: {
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto near3;
        ft3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            gte_ldv0(sp->normal + ((PktFT3 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT3);
            *(u32 *)&FT3P->x0 = v0->sxy;
            *(u32 *)&FT3P->x1 = v1->sxy;
            *(u32 *)&FT3P->x2 = v2->sxy;
            *(u32 *)&FT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&FT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&FT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 7);
            gte_strgb(&FT3P->r0);
            FT3P->code = sp->hdr.b.mode;
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        near3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft3;
            }
            DIV_QUEUE(1, n);
            break;
        }
        case 0x2C: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near4;
        ft4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto ft4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto ft4;
            }
            DIV_QUEUE(0, n);
            break;
        }
        case 0x25: {
            v0 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT3 *)pkt)->v[2]);
            if (v0->clip & v1->clip & v2->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls;
            if (z != 0) goto neargt3;
        gt3:
            if ((v0->clip | v1->clip | v2->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            func_80068CE0((SVECTOR *)(sp->normal + ((PktFT3 *)pkt)->n), DIV_PALCOL(((PktFT3 *)pkt)->v[0]));
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT3);
            gte_strgb(&GT3P->r0);
            func_80068D00(DIV_PALCOL(((PktFT3 *)pkt)->v[1]));
            *(u32 *)&GT3P->x0 = v0->sxy;
            *(u32 *)&GT3P->x1 = v1->sxy;
            *(u32 *)&GT3P->x2 = v2->sxy;
            gte_strgb(&GT3P->r1);
            func_80068D00(DIV_PALCOL(((PktFT3 *)pkt)->v[2]));
            *(u32 *)&GT3P->u0 = ((PktFT3 *)pkt)->uv0;
            *(u32 *)&GT3P->u1 = ((PktFT3 *)pkt)->uv1;
            *(u16 *)&GT3P->u2 = ((PktFT3 *)pkt)->uv2;
            setlen(prim, 9);
            GT3P->code = (sp->hdr.b.mode & 2) | 0x34;
            gte_strgb(&GT3P->r2);
            otz = (((v0->sz + v1->sz + v2->sz) * 0x1555) >> sp->shift) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG3_ZB(sp->otbase + otz, prim, v0, v1, v2, (s8)sp->hdr.b.zbias);
            break;
        neargt3:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto gt3;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto gt3;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto gt3;
            }
            DIV_QUEUE(3, n);
            break;
        }
        case 0x2D: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto neargt4;
        gt4:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            func_80068CE0((SVECTOR *)(sp->normal + ((PktFT4 *)pkt)->n), DIV_PALCOL(((PktFT4 *)pkt)->v[0]));
            prim = sp->prim;
            sp->prim += sizeof(POLY_GT4);
            gte_strgb(&GT4P->r0);
            func_80068D00(DIV_PALCOL(((PktFT4 *)pkt)->v[1]));
            *(u32 *)&GT4P->x0 = v0->sxy;
            *(u32 *)&GT4P->x1 = v1->sxy;
            *(u32 *)&GT4P->x2 = v2->sxy;
            *(u32 *)&GT4P->x3 = v3->sxy;
            gte_strgb(&GT4P->r1);
            func_80068D00(DIV_PALCOL(((PktFT4 *)pkt)->v[2]));
            *(u32 *)&GT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&GT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&GT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&GT4P->u3 = ((PktFT4 *)pkt)->uv3;
            gte_strgb(&GT4P->r2);
            func_80068D00(DIV_PALCOL(((PktFT4 *)pkt)->v[3]));
            setlen(prim, 12);
            GT4P->code = (sp->hdr.b.mode & 2) | 0x3C;
            gte_strgb(&GT4P->r3);
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        neargt4:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto gt4;
#endif
                n = sp->hdr.b.flag & 7;
                if (n == 0) goto gt4;
                if (AC1_PGXP_NCLIP(v0, v1, v2, func_80068CB8(&sp->opz, v0->sxy, v1->sxy, v2->sxy)) <= 0) break;
            } else {
                n = sp->hdr.b.flag >> 3;
                if (n == 0) goto gt4;
            }
            DIV_QUEUE(2, n);
            break;
        }
        case 0x6C: {
            v0 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[0]);
            v1 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[1]);
            v2 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[2]);
            v3 = (ProjVtx *)(vbase + ((PktFT4 *)pkt)->v[3]);
            if (v0->clip & v1->clip & v2->clip & v3->clip) break;
            z = v0->zcls | v1->zcls | v2->zcls | v3->zcls;
            if (z != 0) goto near6c;
        ft4b:
            if ((v0->clip | v1->clip | v2->clip | v3->clip) == 0x1F) break;
            gte_ldv0(sp->normal + ((PktFT4 *)pkt)->n);
            gte_ldrgb(&sp->r2);
            gte_nccs();
            prim = sp->prim;
            sp->prim += sizeof(POLY_FT4);
            *(u32 *)&FT4P->x0 = v0->sxy;
            *(u32 *)&FT4P->x1 = v1->sxy;
            *(u32 *)&FT4P->x2 = v2->sxy;
            *(u32 *)&FT4P->x3 = v3->sxy;
            *(u32 *)&FT4P->u0 = ((PktFT4 *)pkt)->uv0;
            *(u32 *)&FT4P->u1 = ((PktFT4 *)pkt)->uv1;
            *(u16 *)&FT4P->u2 = ((PktFT4 *)pkt)->uv2;
            *(u16 *)&FT4P->u3 = ((PktFT4 *)pkt)->uv3;
            setlen(prim, 9);
            gte_strgb(&FT4P->r0);
            FT4P->code = sp->hdr.b.mode & 0xBF;
            otz = ((v0->sz + v1->sz + v2->sz + v3->sz) >> sp->shift4) + (s8)sp->hdr.b.zbias * 4;
            addPrim(sp->otbase + otz, prim);
            AC1_PGXP_TAG4_ZB(sp->otbase + otz, prim, v0, v1, v2, v3, (s8)sp->hdr.b.zbias);
            break;
        near6c:
            if (z < 2) {
#ifdef AC_NATIVE
                if (PsxHd_PgxpTex()) goto ft4b;
#endif
                n = sp->hdr.b.flag & 7;
            } else {
                n = sp->hdr.b.flag >> 3;
            }
            if (n == 0) goto ft4b;
            DIV_QUEUE(0, n);
            break;
        }
        }
        pkt += sp->hdr.b.ilen;
    }
    sp->shift -= 14;
    sp->q[1]->pkt = NULL;
    func_80069F04(q1);
    sp->q[0]->pkt = NULL;
    func_8006A7EC(q0);
    sp->q[3]->pkt = NULL;
    func_8006B0BC(q3);
    sp->q[2]->pkt = NULL;
    func_8006BC30(q2);
    D_801A5F24[0]->unk8 = (s32)sp->prim;
}

void func_80069A5C(DivTri *t, s32 depth) {
    POLY_FT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_FT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_FT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&DSCRATCH->r;
        setlen(prim, 7);
        prim->code = DSCRATCH->code2;
        addPrim(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_80069A5C(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_80069A5C(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_80069A5C(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_80069A5C(child, depth);
}

void func_80069F04(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        gte_ldv0(sp->normal + pkt->n);
        gte_ldrgb(&sp->r2);
        gte_nccs();
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->r);
        sp->code2 = (e->mode & 2) | 0x24;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_80069A5C(&sp->root, e->depth);
    }
}

void func_8006A13C(DivQuad *t, s32 depth) {
    POLY_FT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_FT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_FT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&DSCRATCH->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code2;
        addPrim(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID_FLAT(t->mid[0], t->v[0], t->v[1]);
    DIV_MID_FLAT(t->mid[1], t->v[0], t->v[2]);
    DIV_MID_FLAT(t->mid[2], t->v[3], t->v[1]);
    DIV_MID_FLAT(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_8006A13C(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_8006A13C(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_8006A13C(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_8006A13C(child, depth);
}

void func_8006A7EC(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        p3 = (ProjVtx *)(vbase + pkt->v[3]);
        gte_ldv0(sp->normal + pkt->n);
        gte_ldrgb(&sp->r2);
        gte_nccs();
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->r);
        sp->code2 = (e->mode & 2) | 0x2C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_8006A13C(&sp->root, e->depth);
    }
}

void func_8006AA90(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006AAB0(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006AAC8(DivTri *t, s32 depth) {
    POLY_GT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_GT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code;
        addPrim(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].r = (t->v[0]->r + t->v[1]->r) >> 1;
    t->mid[0].g = (t->v[0]->g + t->v[1]->g) >> 1;
    t->mid[0].b = (t->v[0]->b + t->v[1]->b) >> 1;
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].r = (t->v[1]->r + t->v[2]->r) >> 1;
    t->mid[1].g = (t->v[1]->g + t->v[2]->g) >> 1;
    t->mid[1].b = (t->v[1]->b + t->v[2]->b) >> 1;
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].r = (t->v[2]->r + t->v[0]->r) >> 1;
    t->mid[2].g = (t->v[2]->g + t->v[0]->g) >> 1;
    t->mid[2].b = (t->v[2]->b + t->v[0]->b) >> 1;
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_8006AAC8(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_8006AAC8(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_8006AAC8(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_8006AAC8(child, depth);
}

void func_8006B0BC(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    u32 o0;
    u32 o1;
    u32 o2;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        o0 = pkt->v[0];
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (o0 >> 1));
        p0 = (ProjVtx *)(vbase + o0);
        func_8006AA90((SVECTOR *)(sp->normal + pkt->n), (CVECTOR *)(sp->coltab + (s16)sp->rv[0].pad));
        o1 = pkt->v[1];
        o2 = pkt->v[2];
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (o1 >> 1));
        p1 = (ProjVtx *)(vbase + o1);
        p2 = (ProjVtx *)(vbase + o2);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        gte_strgb(&sp->rv[0].r);
        func_8006AAB0((CVECTOR *)(sp->coltab + (s16)sp->rv[1].pad));
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        gte_strgb(&sp->rv[1].r);
        func_8006AAB0((CVECTOR *)(sp->coltab + (s16)sp->rv[2].pad));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[2].r);
        sp->code = (e->mode & 2) | 0x34;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_8006AAC8(&sp->root, e->depth);
    }
}

void func_8006B34C(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006B36C(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006B384(DivQuad *t, s32 depth) {
    POLY_GT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_GT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        *(u32 *)&prim->r3 = *(u32 *)&t->v[3]->r;
        setlen(prim, 12);
        prim->code = DSCRATCH->code;
        addPrim(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID(t->mid[0], t->v[0], t->v[1]);
    DIV_MID(t->mid[1], t->v[0], t->v[2]);
    DIV_MID(t->mid[2], t->v[3], t->v[1]);
    DIV_MID(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].r = (t->mid[0].r + t->mid[3].r) >> 1;
    t->mid[4].g = (t->mid[0].g + t->mid[3].g) >> 1;
    t->mid[4].b = (t->mid[0].b + t->mid[3].b) >> 1;
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_8006B384(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_8006B384(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_8006B384(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_8006B384(child, depth);
}

void func_8006BC30(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    u32 o0;
    u32 o1;
    u32 o2;
    u32 o3;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        o0 = pkt->v[0];
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (o0 >> 1));
        p0 = (ProjVtx *)(vbase + o0);
        func_8006B34C((SVECTOR *)(sp->normal + pkt->n), (CVECTOR *)(sp->coltab + (s16)sp->rv[0].pad));
        o1 = pkt->v[1];
        o2 = pkt->v[2];
        o3 = pkt->v[3];
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (o1 >> 1));
        p1 = (ProjVtx *)(vbase + o1);
        p2 = (ProjVtx *)(vbase + o2);
        p3 = (ProjVtx *)(vbase + o3);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        gte_strgb(&sp->rv[0].r);
        func_8006B36C((CVECTOR *)(sp->coltab + (s16)sp->rv[1].pad));
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        gte_strgb(&sp->rv[1].r);
        func_8006B36C((CVECTOR *)(sp->coltab + (s16)sp->rv[2].pad));
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        gte_strgb(&sp->rv[2].r);
        func_8006B36C((CVECTOR *)(sp->coltab + (s16)sp->rv[3].pad));
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[3].r);
        sp->code = (e->mode & 2) | 0x3C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_8006B384(&sp->root, e->depth);
    }
}

void func_8006BF54(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006BF74(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006BF8C(DivTri *t, s32 depth) {
    POLY_GT3 *prim;
    DivTri *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40) {
            return;
        }
        prim = (POLY_GT3 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT3);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        setlen(prim, 9);
        prim->code = DSCRATCH->code;
        addPrim(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim);
        AC1_DIV_TAG3(DSCRATCH->ot + (t->v[0]->sz >> DSCRATCH->shift), prim, t->v[0], t->v[1], t->v[2]);
        return;
    }
    t->mid[0].x = (t->v[0]->x + t->v[1]->x) >> 1;
    t->mid[0].y = (t->v[0]->y + t->v[1]->y) >> 1;
    t->mid[0].z = (t->v[0]->z + t->v[1]->z) >> 1;
    gte_ldv0(&t->mid[0]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[0]);
    t->mid[0].r = (t->v[0]->r + t->v[1]->r) >> 1;
    t->mid[0].g = (t->v[0]->g + t->v[1]->g) >> 1;
    t->mid[0].b = (t->v[0]->b + t->v[1]->b) >> 1;
    t->mid[0].u = (t->v[0]->u + t->v[1]->u) >> 1;
    t->mid[0].v = (t->v[0]->v + t->v[1]->v) >> 1;
    gte_stsxy(&t->mid[0].sxy);
    gte_stszotz(&t->mid[0].sz);
    t->mid[1].x = (t->v[1]->x + t->v[2]->x) >> 1;
    t->mid[1].y = (t->v[1]->y + t->v[2]->y) >> 1;
    t->mid[1].z = (t->v[1]->z + t->v[2]->z) >> 1;
    gte_ldv0(&t->mid[1]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[1]);
    t->mid[1].r = (t->v[1]->r + t->v[2]->r) >> 1;
    t->mid[1].g = (t->v[1]->g + t->v[2]->g) >> 1;
    t->mid[1].b = (t->v[1]->b + t->v[2]->b) >> 1;
    t->mid[1].u = (t->v[1]->u + t->v[2]->u) >> 1;
    t->mid[1].v = (t->v[1]->v + t->v[2]->v) >> 1;
    gte_stsxy(&t->mid[1].sxy);
    gte_stszotz(&t->mid[1].sz);
    t->mid[2].x = (t->v[2]->x + t->v[0]->x) >> 1;
    t->mid[2].y = (t->v[2]->y + t->v[0]->y) >> 1;
    t->mid[2].z = (t->v[2]->z + t->v[0]->z) >> 1;
    gte_ldv0(&t->mid[2]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[2]);
    t->mid[2].r = (t->v[2]->r + t->v[0]->r) >> 1;
    t->mid[2].g = (t->v[2]->g + t->v[0]->g) >> 1;
    t->mid[2].b = (t->v[2]->b + t->v[0]->b) >> 1;
    t->mid[2].u = (t->v[2]->u + t->v[0]->u) >> 1;
    t->mid[2].v = (t->v[2]->v + t->v[0]->v) >> 1;
    gte_stsxy(&t->mid[2].sxy);
    gte_stszotz(&t->mid[2].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[2];
    child->v[2] = t->v[0];
    func_8006BF8C(child, depth);
    child->v[2] = &t->mid[1];
    child->v[1] = t->v[1];
    func_8006BF8C(child, depth);
    child->v[1] = &t->mid[2];
    child->v[0] = t->v[2];
    func_8006BF8C(child, depth);
    child->v[0] = &t->mid[2];
    child->v[1] = &t->mid[0];
    func_8006BF8C(child, depth);
}

void func_8006C580(DivEntry *e) {
    PktFT3 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    u8 *vbase;
    DivScratch *sp = (DivScratch *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        func_8006BF54((SVECTOR *)(sp->normal + pkt->n), &p0->col);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        gte_strgb(&sp->rv[0].r);
        func_8006BF74(&p1->col);
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        gte_strgb(&sp->rv[1].r);
        func_8006BF74(&p2->col);
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[2].r);
        sp->code = (e->mode & 2) | 0x34;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        func_8006BF8C(&sp->root, e->depth);
    }
}

void func_8006C7DC(SVECTOR *v0, CVECTOR *rgb) {
    gte_ldv0(v0);
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006C7FC(CVECTOR *rgb) {
    gte_ldrgb(rgb);
    gte_nccs();
}

void func_8006C814(DivQuad *t, s32 depth) {
    POLY_GT4 *prim;
    DivQuad *child;

    if ((t->v[0]->sz | t->v[1]->sz | t->v[2]->sz | t->v[3]->sz) == 0) {
        return;
    }
    if (depth == 0) {
        if (t->v[0]->sz < 40 || t->v[1]->sz < 40 || t->v[2]->sz < 40 || t->v[3]->sz < 40) {
            return;
        }
        prim = (POLY_GT4 *)DSCRATCH->prim;
        DSCRATCH->prim += sizeof(POLY_GT4);
        *(u32 *)&prim->x0 = t->v[0]->sxy;
        *(u32 *)&prim->x1 = t->v[1]->sxy;
        *(u32 *)&prim->x2 = t->v[2]->sxy;
        *(u32 *)&prim->x3 = t->v[3]->sxy;
        *(u32 *)&prim->u0 = *(u16 *)&t->v[0]->u | DSCRATCH->clut.w;
        *(u32 *)&prim->u1 = *(u16 *)&t->v[1]->u | DSCRATCH->tpage.w;
        *(u16 *)&prim->u2 = *(u16 *)&t->v[2]->u;
        *(u16 *)&prim->u3 = *(u16 *)&t->v[3]->u;
        *(u32 *)&prim->r0 = *(u32 *)&t->v[0]->r;
        *(u32 *)&prim->r1 = *(u32 *)&t->v[1]->r;
        *(u32 *)&prim->r2 = *(u32 *)&t->v[2]->r;
        *(u32 *)&prim->r3 = *(u32 *)&t->v[3]->r;
        setlen(prim, 12);
        prim->code = DSCRATCH->code;
        addPrim(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                prim);
        AC1_DIV_TAG4(DSCRATCH->ot + ((t->v[0]->sz + t->v[1]->sz + t->v[2]->sz + t->v[3]->sz) >> DSCRATCH->shift4),
                     prim, t->v[0], t->v[1], t->v[2], t->v[3]);
        return;
    }
    DIV_MID(t->mid[0], t->v[0], t->v[1]);
    DIV_MID(t->mid[1], t->v[0], t->v[2]);
    DIV_MID(t->mid[2], t->v[3], t->v[1]);
    DIV_MID(t->mid[3], t->v[3], t->v[2]);
    t->mid[4].x = (t->mid[0].x + t->mid[3].x) >> 1;
    t->mid[4].y = (t->mid[0].y + t->mid[3].y) >> 1;
    t->mid[4].z = (t->mid[0].z + t->mid[3].z) >> 1;
    gte_ldv0(&t->mid[4]);
    gte_rtps();
    AC1_DIV_STORE(&t->mid[4]);
    t->mid[4].r = (t->mid[0].r + t->mid[3].r) >> 1;
    t->mid[4].g = (t->mid[0].g + t->mid[3].g) >> 1;
    t->mid[4].b = (t->mid[0].b + t->mid[3].b) >> 1;
    t->mid[4].u = (t->mid[0].u + t->mid[3].u) >> 1;
    t->mid[4].v = (t->mid[0].v + t->mid[3].v) >> 1;
    gte_stsxy(&t->mid[4].sxy);
    gte_stszotz(&t->mid[4].sz);
    depth--;
    child = t + 1;
    child->v[0] = &t->mid[0];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[0];
    child->v[3] = &t->mid[1];
    func_8006C814(child, depth);
    child->v[1] = t->v[1];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[2];
    func_8006C814(child, depth);
    child->v[0] = &t->mid[3];
    child->v[1] = &t->mid[4];
    child->v[2] = t->v[3];
    func_8006C814(child, depth);
    child->v[1] = t->v[2];
    child->v[2] = &t->mid[4];
    child->v[3] = &t->mid[1];
    func_8006C814(child, depth);
}

void func_8006D0C0(DivEntry *e) {
    PktFT4 *pkt;
    ProjVtx *p0;
    ProjVtx *p1;
    ProjVtx *p2;
    ProjVtx *p3;
    u8 *vbase;
    DivScratchQ *sp = (DivScratchQ *)Ac1_Scratchpad;

    sp->root.v[0] = &sp->rv[0];
    sp->root.v[1] = &sp->rv[1];
    sp->root.v[2] = &sp->rv[2];
    sp->root.v[3] = &sp->rv[3];
    sp->tpage.h[0] = 0;
    sp->clut.h[0] = 0;
    vbase = (u8 *)gRenderGlobal.vtx;
    for (; e->pkt != NULL; e++) {
        pkt = (PktFT4 *)e->pkt;
        p0 = (ProjVtx *)(vbase + pkt->v[0]);
        func_8006C7DC((SVECTOR *)(sp->normal + pkt->n), &p0->col);
        p1 = (ProjVtx *)(vbase + pkt->v[1]);
        p2 = (ProjVtx *)(vbase + pkt->v[2]);
        p3 = (ProjVtx *)(vbase + pkt->v[3]);
        sp->rv[0].sxy = p0->sxy;
        sp->rv[1].sxy = p1->sxy;
        sp->rv[2].sxy = p2->sxy;
        sp->rv[3].sxy = p3->sxy;
        gte_strgb(&sp->rv[0].r);
        func_8006C7FC(&p1->col);
        sp->rv[0].sz = p0->sz;
        sp->rv[1].sz = p1->sz;
        sp->rv[2].sz = p2->sz;
        sp->rv[3].sz = p3->sz;
        *(SVECTOR *)&sp->rv[0] = *(SVECTOR *)(sp->vsrc + (pkt->v[0] >> 1));
        *(SVECTOR *)&sp->rv[1] = *(SVECTOR *)(sp->vsrc + (pkt->v[1] >> 1));
        gte_strgb(&sp->rv[1].r);
        func_8006C7FC(&p2->col);
        *(SVECTOR *)&sp->rv[2] = *(SVECTOR *)(sp->vsrc + (pkt->v[2] >> 1));
        *(SVECTOR *)&sp->rv[3] = *(SVECTOR *)(sp->vsrc + (pkt->v[3] >> 1));
        *(u32 *)&sp->rv[0].u = pkt->uv0;
        *(u32 *)&sp->rv[1].u = pkt->uv1;
        gte_strgb(&sp->rv[2].r);
        func_8006C7FC(&p3->col);
        *(u32 *)&sp->rv[2].u = *(u32 *)&pkt->uv2;
        *(u32 *)&sp->rv[3].u = *(u32 *)&pkt->uv3;
        sp->clut.h[1] = ((u16 *)pkt)[1];
        sp->tpage.h[1] = ((u16 *)pkt)[3];
        gte_strgb(&sp->rv[3].r);
        sp->code = (e->mode & 2) | 0x3C;
        sp->ot = sp->otbase + e->zbias * 4;
        AC1_DIV_SET_ZBIAS(e->zbias);
        AC1_DIV_COPY(&sp->rv[0], p0);
        AC1_DIV_COPY(&sp->rv[1], p1);
        AC1_DIV_COPY(&sp->rv[2], p2);
        AC1_DIV_COPY(&sp->rv[3], p3);
        func_8006C814(&sp->root, e->depth);
    }
}

/* Resets an area: func_8006DD00 first, then its triples to 0x7FFF, no handler, and its flags.
   (Retail keeps each new value of unk34 in one temporary.) */
void func_8006D39C(Area *a) {
    u32 t;

    func_8006DD00(a, a - (Area *)D_801D0B68);
    a->unk6 = -1;
    a->unk10 = a->unk12 = a->unk14 = a->unk0 = a->unk2 = a->unk4 = a->unk8 = a->unkA = a->unkC =
        a->unk18 = a->unk1A = a->unk1C = a->unk20 = a->unk22 = a->unk24 = 0x7FFF;
    a->ops = NULL;
    t = a->unk34 & ~0x01000000;
    a->unk34 = t;
    a->flags = (a->flags & ~0x10000) | 0x1000;
    t = a->unk34 & ~0xFFF;
    a->unk34 = t;
}

/* Whether every neighbour of the area is free (has no handler). */
s32 func_8006D45C(Area *a) {
    s32 n = a->nlinks;
    u16 *p = a->links;

    while (--n != -1) {
        a = &((Area *)D_801D0B68)[*p++];
        if (a->ops != NULL) {
            return 0;
        }
    }
    return 1;
}

/* The tracked object on side mask with the lowest d.vy, or NULL. */
Target *func_8006D4BC(s32 mask) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801E8B74;
    Target *r = NULL;

    while (t->obj != NULL) {
        if ((t->obj->flags & 7) & mask) {
            if (t->d.vy < best) {
                best = t->d.vy;
                r = t;
            }
        }
        t++;
    }
    return r;
}

s32 func_8006D534(uptr arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3) {
    s32 ret;

    ret = func_80073598(arg0, arg1, arg2, arg3);
    if (ret == 0) {
        ret = func_80074728(arg0, arg1, arg2, arg3);
        if (ret == 0) {
            return 0;
        }
    }
    do {
        arg3->unk6 = 1;
    } while (0);
    return ret;
}

#ifdef AC_NATIVE
void *func_8006D5BC(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3) {
    void *r = (void *)(uptr)func_800733D8(arg0, arg1, arg2, arg3, 0);
    if (r == NULL) {
        r = func_80074620(arg0, arg1, arg2, arg3, 0);
    }
    return r;
}
#else
s32 func_8006D5BC(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3) { /* (fork) s32: retail's callers use its last call's result */
    if (func_800733D8(arg0, arg1, arg2, arg3, 0) == 0) {
        func_80074620(arg0, arg1, arg2, arg3, 0);
    }
}
#endif

/* (fork) The next object func_8006D8F8's walk takes, with its score in *score: first the actors
   (but D_8009091C and empty slots), tested at their middle; then a list of positions; then the
   areas in use and flagged 0x20000, at their centre. An object is taken when func_800126D8 scores it
   at least D_8009090C. NULL once all three are done. */
void *func_8006D628(s32 *score) {
    SVECTOR c;
    SVECTOR *p;
    s32 r;

    for (; D_800908F8 != 0; D_800908EC++, D_800908F8--) {
        if (D_8009091C != D_800908EC && D_800908EC->rec != NULL) {
            c.vx = D_800908EC->unk8.vx;
            c.vy = D_800908EC->unk8.vy - (D_800908EC->motion.unk8 >> 1);
            c.vz = D_800908EC->unk8.vz;
            r = func_800126D8(&D_80090914, D_80090908, D_80090910, &c);
            if (r >= 0 && r >= D_8009090C) {
                *score = r;
                D_800908F8--;
                return D_800908EC++;
            }
        }
    }
    for (; D_800908FC != 0; D_800908FC--) {
        p = *D_800908F0++;
        r = func_800126D8(&D_80090914, D_80090908, D_80090910, p);
        if (r >= 0 && r >= D_8009090C) {
            *score = r;
            D_800908FC--;
            return p;
        }
    }
    for (; D_80090900 != 0; D_800908F4++, D_80090900--) {
        if (D_800908F4->unk6 != -1 && (D_800908F4->flags & 0x20000)) {
            r = func_800126D8(&D_80090914, D_80090908, D_80090910, (SVECTOR *)&D_800908F4->unk10);
            if (r >= 0 && r >= D_8009090C) {
                *score = r;
                D_80090900--;
                return D_800908F4++;
            }
        }
    }
    return NULL;
}

/* Sets up func_8006D628's walk around from (leaving out skip): the 16 actors, the listed positions
   (D_8019F308[D_8019F508]) and the 0x200 areas, taken within half of r (and of r2) squared; returns
   its first object. */
void *func_8006D8F8(Actor *skip, SVECTOR *from, s32 r, s32 r2, s32 *score) {
    D_8009091C = skip;
    D_80090914 = *from;
    D_80090908 = r2;
    D_800908EC = (Actor *)D_801A26B8;
    D_800908F8 = 16;
    D_800908F0 = (SVECTOR * __ptr32 *)D_8019F308;
    D_800908F4 = (Area *)D_801D0B68;
    D_80090904 = r;
    D_80090900 = 0x200;
    D_800908FC = (s16)D_8019F508;
    D_8009090C = (r >> 1) * (r >> 1);
    D_80090910 = (r2 >> 1) * (r2 >> 1);
    return func_8006D628(score);
}

void func_8006D9DC(void) {
    s32 i = 0x400;
    RelPair *p = D_80091228;

    do {
        i--;
        p->a += (u32)D_80091228;
        p->b += (u32)D_80091228;
        p++;
    } while (i != 0);
}

void func_8006DA20(void) {
    func_80015538(D_801EA790[0], 0, 0x400);
    func_80015538(D_801EA790[1], 0, 0x400);
    do { } while (0);
    func_80015538(D_801EA790[2], 0, 0x400);
}

void func_8006DA78(void) {
    func_8006DA20();
}

/* The nearest tracked object off side mask (|dx| + |dy| + |dz| less 64 per size step); then
   func_8006FA30 on it. NULL when none. */
Target *func_8006DA98(s32 mask) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801E8B74;
    Target *r = NULL;
    s32 d;

    while (t->obj != NULL) {
        if (!((t->obj->flags & 7) & mask)) {
            d = abs(t->d.vx) + abs(t->d.vy) + abs(t->d.vz) - (t->obj->unk12 & 7) * 64;
            if (d < best) {
                best = d;
                r = t;
            }
        }
        t++;
    }
    if (r != NULL) {
        func_8006FA30((void *)&r->d, (void *)&r->unk14, ((Area *)r->unk4)->unk16);
    }
    return r;
}

/* Sets bit `bit` in rows first..last of a bit matrix with 0x40-byte rows. */
void func_8006DB90(u32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 n = arg2 - arg1;
    u32 *p = arg0 + arg1 * 16 + ((u32)arg3 >> 5);
    u32 bit = 1 << (arg3 & 0x1F);

    while (n-- >= 0) {
        *p |= bit;
        p += 16;
    }
}

void func_8006DBE4(u32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 n;
    u32 mask;

    n = arg2 - arg1;
    arg0 = arg0 + arg1 * 16 + ((u32)arg3 >> 5);
    mask = ~(1 << (arg3 & 0x1F));
    while (n-- >= 0) {
        *arg0 &= mask;
        arg0 += 16;
    }
}

void func_8006DC3C(Sub8004DE88 *arg0, s32 arg1) {
    func_8006DB90(D_801EA790[0], (arg0[0].unk0 >> 10) + 0x20, (arg0[1].unk0 >> 10) + 0x20, arg1);
    func_8006DB90(D_801EA790[1], (arg0[0].unk2 >> 10) + 0x20, (arg0[1].unk2 >> 10) + 0x20, arg1);
    func_8006DB90(D_801EA790[2], (arg0[0].unk4 >> 10) + 0x20, (arg0[1].unk4 >> 10) + 0x20, arg1);
}

void func_8006DD00(Sub8004DE88 *arg0, s32 arg1) {
    func_8006DBE4(D_801EA790[0], (arg0[0].unk0 >> 10) + 0x20, (arg0[1].unk0 >> 10) + 0x20, arg1);
    func_8006DBE4(D_801EA790[1], (arg0[0].unk2 >> 10) + 0x20, (arg0[1].unk2 >> 10) + 0x20, arg1);
    func_8006DBE4(D_801EA790[2], (arg0[0].unk4 >> 10) + 0x20, (arg0[1].unk4 >> 10) + 0x20, arg1);
}

void func_8006DDC4(Sub8004DE88 *arg0, u32 *arg1) {
    u32 *x;
    u32 *y;
    u32 *z;
    s32 i;

    i = D_801E8B70;
    x = &D_801EAF90[0][(arg0->unk0 >> 10) * 16];
    y = &D_801EAF90[1][(arg0->unk2 >> 10) * 16];
    z = &D_801EAF90[2][(arg0->unk4 >> 10) * 16];
    do {
        *arg1++ = *x++ & *y++ & *z++;
    } while (--i != 0);
}

/* ORs the mask rows from height y0 to y1 (1024 units a row) into out. */
void func_8006DE54(u32 *map, s16 y0, s16 y1, u32 *out) {
    MaskScratch *sc = MSCRATCH;
    u32 *d;
    s32 n;
    s32 rows;

    map += (y0 >> 10) * 16 + 0x200;
    d = out;
    n = sc->w;
    do {
        *d++ = *map++;
    } while (--n != 0);
    rows = (y1 >> 10) - (y0 >> 10);
    map += sc->stride;
    while (rows-- > 0) {
        d = out;
        n = sc->w;
        do {
            *d++ |= *map++;
        } while (--n != 0);
        map += sc->stride;
    }
}

/* The mask of areas a box touches: the x, y and z row masks of the map (from D_801E8B70) over
   the box's range on each axis, ANDed together into sc->z. */
void func_8006DEF4(SVECTOR *box, MaskScratch *sc) {
    s32 *g = &D_801E8B70;
    u32 *x;
    u32 *y;
    u32 *z;
    s32 n;

    sc->w = *g;
    sc->stride = 16 - *g;
    func_8006DE54((u32 *)((u8 *)g + 0x1C20), box[0].vx, box[1].vx, sc->x);
    func_8006DE54((u32 *)((u8 *)g + 0x2C20), box[0].vy, box[1].vy, sc->y);
    func_8006DE54((u32 *)((u8 *)g + 0x3C20), box[0].vz, box[1].vz, sc->z);
    x = sc->x;
    y = sc->y;
    z = sc->z;
    n = *g;
    do {
        *z &= *x++ & *y++;
        z++;
    } while (--n != 0);
}

/* ORs one map cell's mask (its x, y and z row masks ANDed) into sc->z; nothing outside 64^3. */
void func_8006DFCC(MaskScratch *sc, u32 x, u32 y, u32 z) {
    u32 *px;
    u32 *py;
    u32 *pz;
    u32 *s;
    u32 *d;
    u32 *dx;
    s32 n;

    if (x < 64 && y < 64 && z < 64) {
        px = &D_801EA790[0][x * 16];
        py = &D_801EA790[1][y * 16];
        pz = &D_801EA790[2][z * 16];
        s = px;
        d = sc->x;
        dx = d;
        n = sc->w;
        do {
            *d++ = *s++;
        } while (--n != 0);
        s = py;
        d = dx;
        n = sc->w;
        do {
            *d++ &= *s++;
        } while (--n != 0);
        s = pz;
        d = dx;
        n = sc->w;
        do {
            *d++ &= *s++;
        } while (--n != 0);
        s = dx;
        d = sc->z;
        n = sc->w;
        do {
            *d++ |= *s++;
        } while (--n != 0);
    }
}

/* Marks the map cells along a segment (seg[0..2] to seg[3..5], 1024 units a cell) into sc->z: a
   3D Bresenham walk that marks each cell and its neighbours one step along each axis. */
void func_8006E0C0(s32 *seg, MaskScratch *sc) {
    u32 *p;
    s32 n;
    s32 x;
    s32 y;
    s32 z;
    s32 d;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 i;
    s32 sx;
    s32 sy;
    s32 sz;
    s32 m;
    s32 ex;
    s32 ey;
    s32 ez;

    n = D_801E8B70;
    sc->w = n;
    p = sc->z;
    do {
        *p++ = 0;
    } while (--n != 0);
    x = (seg[0] >> 10) + 0x20;
    d = (seg[3] >> 10) - (seg[0] >> 10);
    if (d > 0) {
        dx = d;
        sx = 1;
    } else {
        dx = -d;
        sx = -1;
    }
    y = (seg[1] >> 10) + 0x20;
    d = (seg[4] >> 10) - (seg[1] >> 10);
    if (d > 0) {
        dy = d;
        sy = 1;
    } else {
        dy = -d;
        sy = -1;
    }
    z = (seg[2] >> 10) + 0x20;
    d = (seg[5] >> 10) - (seg[2] >> 10);
    if (d > 0) {
        dz = d;
        sz = 1;
    } else {
        dz = -d;
        sz = -1;
    }
    m = dx;
    if (m < dy) {
        m = dy;
    }
    if (m < dz) {
        m = dz;
    }
    ez = m >> 1;
    ey = ez;
    ex = ez;
    i = m;
    for (;;) {
        func_8006DFCC(sc, x, y, z);
        if (sx != 0) {
            func_8006DFCC(sc, x + sx, y, z);
        }
        if (sy != 0) {
            func_8006DFCC(sc, x, y + sy, z);
        }
        if (sz != 0) {
            func_8006DFCC(sc, x, y, z + sz);
        }
        if (i-- <= 0) {
            break;
        }
        ex -= dx;
        if (ex <= 0) {
            x += sx;
            ex += m;
        }
        ey -= dy;
        if (ey <= 0) {
            y += sy;
            ey += m;
        }
        ez -= dz;
        if (ez <= 0) {
            z += sz;
            ez += m;
        }
    }
}

void func_8006E308(u32 *arg0, s32 arg1) {
    arg0[arg1 >> 5] |= 1 << (arg1 & 0x1F);
}

void func_8006E330(u32 *arg0, s32 arg1) {
    arg0[arg1 >> 5] &= ~(1 << (arg1 & 0x1F));
}

/* Bit i of the bit array bits. */
s32 func_8006E35C(u32 *bits, s32 i) {
    return bits[i >> 5] & (1 << (i & 0x1F));
}

/* The area a position is in: among those whose box holds it (func_8006FB6C's cells, none disabled by\n   bit 9), area itself or the nearest of its links (bit 14 ranks below); with no area, the first such.\n   Else the nearest centre, among area's links when given, else among all. Retail reuses its\n   variables between the sections, which is why i, k and link hold other values below. */
s32 func_8006E380(s32 area, SVECTOR *pos) {
    Area *ar;
    Area *best;
    s32 bestScore;
    s32 bestd2;
    s32 d;
    s32 dy;
    s32 dz;
    s32 i;
    s32 k;
    s32 score;
    u16 *link;
    u16 *next;

    func_8006DDC4(pos, MSCRATCH);
    i = func_8006FB6C((u32 *)MSCRATCH, D_801E8B70);
    best = NULL;
    bestScore = 0x10000;
    for (; i != -1; i = func_8006FB6C(NULL)) {
        ar = &((Area *)D_801D0B68)[i];
        if (ar->flags & 0x200) {
            continue;
        }
        if (pos->vx < ar->unk0 || ar->unk8 < pos->vx || pos->vy < ar->unk2 || ar->unkA < pos->vy
            || pos->vz < ar->unk4 || ar->unkC < pos->vz) {
            continue;
        }
        if (area == 0) {
            return (s32)ar;
        }
        if (!(ar->flags & 0x4000)) {
            score = 0;
            if (ar == (Area *)area) {
                return (s32)ar;
            }
        } else {
            score = 0x400;
        }
        link = ((Area *)area)->links;
        for (k = 1; k <= ((Area *)area)->nlinks; k++) {
            if ((*link & 0x1FF) == i) {
                score += k;
                goto found;
            }
            link++;
        }
        score = 0x4000;
    found:
        if (score < bestScore) {
            bestScore = score;
            best = ar;
        }
    }
    if (best != NULL) {
        return (s32)best;
    }
    if (area != 0) {
        ar = (Area *)area;
        bestd2 = 0x7FFFFFFF;
        k = ar->nlinks;
        next = ar->links;
        do {
            if (!(ar->flags & 0x200)) {
                i = ar->unk10 - pos->vx;
                if (i < 0) {
                    i = -i;
                }
                dy = ar->unk12 - pos->vy;
                if (dy < 0) {
                    dy = -dy;
                }
                dz = ar->unk14 - pos->vz;
                if (dz < 0) {
                    dz = -dz;
                }
                d = i + dy + dz;
                if (d < bestd2) {
                    best = ar;
                    bestd2 = d;
                }
            }
            ar = &((Area *)D_801D0B68)[*next++ & 0x1FF];
        } while (--k != -1);
        return (s32)best;
    }
    k = D_801E8B6C;
    link = (u16 *)0x7FFFFFFF;
    ar = (Area *)D_801D0B68;
    do {
        if (ar->unk6 != -1 && !(ar->flags & 0x200)) {
            i = ar->unk10 - pos->vx;
            if (i < 0) {
                i = -i;
            }
            dy = ar->unk12 - pos->vy;
            if (dy < 0) {
                dy = -dy;
            }
            dz = ar->unk14 - pos->vz;
            if (dz < 0) {
                dz = -dz;
            }
            d = i + dy + dz;
            if (d < (s32)link) {
                best = ar;
                link = (u16 *)d;
            }
        }
        ar++;
    } while (--k != 0);
    return (s32)best;
}

/* The area the position is in, by index (-1: none), searching from area arg0 (-1: anywhere).
   (Upstream's prototype said s16; retail neither extends the argument nor the result.) */
s32 func_8006E6B4(s32 arg0, Obj800895B0 *arg1) {
    Elem800730DC *r;

    if (arg0 == -1) {
        r = (Elem800730DC *)func_8006E380(0, (SVECTOR *)arg1);
    } else {
        r = (Elem800730DC *)func_8006E380((s32)&D_801D0B68[arg0], (SVECTOR *)arg1);
    }
    if (r == NULL) {
        return -1;
    }
    return r - D_801D0B68;
}

/* Sets the bits of the area and its neighbours in the area mask. K&R: upstream's matched
   func_8006E780 calls it with only the mask (a1 passes through). */
void func_8006E718(mask, a)
    s32 *mask;
    Area *a;
{
    s32 i;
    u16 *p;
    s32 n;

    if (a != NULL) {
        i = a - (Area *)D_801D0B68;
        p = a->links;
        n = a->nlinks;
        do {
            mask[i >> 5] |= 1 << (i & 0x1F);
            i = *p++ & 0x1FF;
        } while (--n != -1);
    }
}

#ifdef AC_NATIVE
void func_8006E780(s32 *arg0, Area *arg1) {
    s32 *p;
    s32 i;

    p = arg0;
    i = 0x10;
    do {
        *p = 0;
        i--;
        p++;
    } while (i != 0);
    func_8006E718(arg0, arg1);
}
#else
void func_8006E780(s32 *arg0) {
    s32 *p;
    s32 i;

    p = arg0;
    i = 0x10;
    do {
        *p = 0;
        i--;
        p++;
    } while (i != 0);
    func_8006E718(arg0);
}
#endif

void func_8006E7B8(s32 *arg0) {
    s32 i;

    i = 0x10;
    do {
        *arg0 = 0;
        i--;
        arg0++;
    } while (i != 0);
}

/* Marks an area and its links in the visibility mask; a link with bit 15 marks that area's links too. */
void func_8006E7D4(u32 *mask, Area *a) {
    u16 *link;
    s32 i;
    s32 n;

    if (a == NULL) {
        return;
    }
    i = a - (Area *)D_801D0B68;
    mask[i >> 5] |= 1 << (i & 0x1F);
    n = a->nlinks;
    link = a->links;
    while (--n != -1) {
        i = *link++;
        if (i & 0x8000) {
            func_8006E718(mask, (Area *)D_801D0B68 + (i & 0x1FF));
        } else {
            i &= 0x1FF;
            mask[i >> 5] |= 1 << (i & 0x1F);
        }
    }
}

/* (fork) One point (a, b) of the box query against the polygon func_8006EB10 set up, across the
   axis it solves the plane on: the plane's coordinate there must be within the box's range on that
   axis and, for a polygon of type 1, the point inside all its edges (func_8006F028; three or four).
   Returns 1, or 2 when the normal's component on the axis is positive; 0 for a miss. */
s32 func_8006E8D4(BoxObj *q, s32 a, s32 b) {
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches, as func_80071244 does */
    s32 y;
    s32 p;
    s32 r;

    y = -(q->unkFE * a + q->unk100 * b + q->poly.d) / q->unkFC;
    p = b & 0xFFFF;
    p |= a << 16;
    if (q->unkFC > 0) {
        goto facing;
    }
    if (y < q->unk102 || q->unk104 < y) {
        return 0;
    }
    r = 1;
edges:
    if (q->poly.i0_0 != 1) {
        return r;
    }
    func_8006F028(*(s32 *)q->pt[0], *(s32 *)q->pt[1], p, &q->side[0]);
    func_8006F028(*(s32 *)q->pt[2], *(s32 *)q->pt[0], p, &q->side[1]);
    if (q->poly.v3 == 0xFFF) {
        func_8006F028(*(s32 *)q->pt[1], *(s32 *)q->pt[2], p, &q->side[2]);
        if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0)
            || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0)) {
            return r;
        }
    } else {
        func_8006F028(*(s32 *)q->pt[1], *(s32 *)q->pt[3], p, &q->side[2]);
        func_8006F028(*(s32 *)q->pt[3], *(s32 *)q->pt[2], p, &q->side[3]);
        if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0 && q->side[3] >= 0)
            || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0 && q->side[3] <= 0)) {
            return r;
        }
    }
    return 0;
facing:
    if (y < q->unk102 || q->unk104 < y) {
        return 0;
    }
    r = 2;
    goto edges;
}

/* (fork) The box query against the polygon itself: one facing away from dir (when it is set,
   func_8006F04C) is a miss (0). Otherwise the polygon's kind (hdr bits 2-3) picks the axis its
   plane is solved on; its vertices across that axis, the plane (that axis's normal component first)
   and the box's range on it go to func_8006E8D4 with the box's four corners across it. Returns the
   first corner's result that meets the polygon, plus 4 per corner and 0x10 per kind; -1 for none.
   Case 0 holds the test the other kinds jump to, as retail lays it out. */
s32 func_8006EB10(SVECTOR *base, BoxObj *q) {
    u16 a0;
    u16 a1;
    u16 b0;
    u16 b1;
    s32 kind;
    s32 r;

    if (q->dir != NULL) {
        func_8006F04C((Sub8006F234 *)q->unk58, (s16 *)&q->poly + 1, &q->unkD0);
        if (q->unkD0 < 0) {
            return 0;
        }
    }
    switch ((s32)((q->poly.hdr >> 2) & 3)) {
    case 0:
        q->pt[0][0] = q->v[0]->vz;
        q->pt[0][1] = q->v[0]->vy;
        q->pt[1][0] = q->v[1]->vz;
        q->pt[1][1] = q->v[1]->vy;
        q->pt[2][0] = q->v[2]->vz;
        q->pt[2][1] = q->v[2]->vy;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vz;
            q->pt[3][1] = q->v[3]->vy;
        }
        a0 = q->lo.vy;
        a1 = q->hi.vy;
        b0 = q->lo.vz;
        b1 = q->hi.vz;
        kind = 0;
        q->unkFC = ((s16 *)&q->poly)[1];
        q->unkFE = q->poly.unk4;
        q->unk100 = q->poly.unk6;
        q->unk102 = q->lo.vx;
        q->unk104 = q->hi.vx;
    test:
        if ((r = func_8006E8D4(q, (s16)a0, (s16)b0)) != 0) {
            return r + kind;
        }
        if ((r = func_8006E8D4(q, (s16)a1, (s16)b0)) != 0) {
            return r + kind + 4;
        }
        if ((r = func_8006E8D4(q, (s16)a0, (s16)b1)) != 0) {
            return r + kind + 8;
        }
        if ((r = func_8006E8D4(q, (s16)a1, (s16)b1)) != 0) {
            return r + kind + 0xC;
        }
        return -1;
    case 1:
        q->pt[0][0] = q->v[0]->vz;
        q->pt[0][1] = q->v[0]->vx;
        q->pt[1][0] = q->v[1]->vz;
        q->pt[1][1] = q->v[1]->vx;
        q->pt[2][0] = q->v[2]->vz;
        q->pt[2][1] = q->v[2]->vx;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vz;
            q->pt[3][1] = q->v[3]->vx;
        }
        a0 = q->lo.vx;
        a1 = q->hi.vx;
        b0 = q->lo.vz;
        b1 = q->hi.vz;
        kind = 0x10;
        q->unkFC = q->poly.unk4;
        q->unkFE = ((s16 *)&q->poly)[1];
        q->unk100 = q->poly.unk6;
        q->unk102 = q->lo.vy;
        q->unk104 = q->hi.vy;
        goto test;
    case 2:
        q->pt[0][0] = q->v[0]->vy;
        q->pt[0][1] = q->v[0]->vx;
        q->pt[1][0] = q->v[1]->vy;
        q->pt[1][1] = q->v[1]->vx;
        q->pt[2][0] = q->v[2]->vy;
        q->pt[2][1] = q->v[2]->vx;
        if (q->poly.v3 != 0xFFF) {
            q->pt[3][0] = q->v[3]->vy;
            q->pt[3][1] = q->v[3]->vx;
        }
        a0 = q->lo.vx;
        a1 = q->hi.vx;
        b0 = q->lo.vy;
        b1 = q->hi.vy;
        kind = 0x20;
        q->unkFC = q->poly.unk6;
        q->unkFE = ((s16 *)&q->poly)[1];
        q->unk100 = q->poly.unk4;
        q->unk102 = q->lo.vz;
        q->unk104 = q->hi.vz;
        goto test;
    default:
        return -1;
    }
}

/* Tests the box query against the polygon just copied in (func_8006F08C): its vertices from the
   mesh, the box against their extent on each axis (func_8006EFFC), then the polygon itself
   (func_8006EB10). Its result, or 0 (also for -1). */
s32 func_8006EE8C(BoxObj *q) {
    SVECTOR *base = q->mesh->verts;
    s32 r;

    q->v[0] = &base[q->poly.v0];
    q->v[1] = &base[q->poly.v1];
    q->v[2] = &base[q->poly.v2];
    if (q->poly.hdr & 1) {
        q->v[3] = &base[q->poly.v3];
    }
    if (func_8006EFFC(q->lo.vx, q->hi.vx, q->v[(q->poly.hdr >> 4) & 3]->vx, q->v[(q->poly.hdr >> 10) & 3]->vx) != 0
        && func_8006EFFC(q->lo.vy, q->hi.vy, q->v[(q->poly.hdr >> 6) & 3]->vy, q->v[(q->poly.hdr >> 12) & 3]->vy) != 0
        && func_8006EFFC(q->lo.vz, q->hi.vz, q->v[(q->poly.hdr >> 8) & 3]->vz, q->v[(q->poly.hdr >> 14) & 3]->vz) != 0) {
        r = func_8006EB10(base, q);
        if (r != 0) {
            if (r != -1) {
                return r;
            }
        }
    }
    return 0;
}

s32 func_8006EFFC(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg0 < arg2) {
        return !(arg1 < arg2);
    }
    if (arg2 < arg0) {
        return !(arg3 < arg0);
    }
    return 1;
}

void func_8006F028(long sxy0, long sxy1, long sxy2, long *opz) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

void func_8006F04C(Sub8006F234 *arg0, s16 *arg1, s32 *arg2) {
    gte_ldsvrtrow0(arg0);
    gte_ldsv(arg1);
    gte_rtir_sf0();
    gte_stlvnl0(arg2);
}

/* Tests the box query against its polygon list, group by group (groups bit 0 = the current group of
   nper polygons): each polygon it hits (func_8006EE8C) is settled by mode (0: func_8006F300 with the
   hit's code, 1: func_8006F3E0; both record unk50) and appended to the hit records at out. */
void func_8006F08C(BoxObj *q) {
    s32 r;

    do {
        if (q->groups & 1) {
            q->gend = q->cur + q->nper;
            if (q->end < q->gend) {
                q->gend = q->end;
            }
            do {
                q->poly = *q->cur;
                r = func_8006EE8C(q);
                if (r != 0) {
                    if (q->mode == 0) {
                        func_8006F300(r, q);
                    copy:
                        q->out->unkC = q->unk50;
                    rec:
                        q->out->area = q->area;
                        q->out->poly = q->cur;
                        q->out->mesh = q->mesh;
                        q->out++;
                    } else if (q->mode == 1) {
                        func_8006F3E0((Obj8006F234 *)q);
                        goto copy;
                    } else {
                        goto rec;
                    }
                }
                q->cur++;
            } while (q->cur < q->gend);
        } else {
            q->cur += q->nper;
        }
        q->groups >>= 1;
    } while (q->cur < q->end);
}

void func_8006F234(Obj8006F234 *arg0) {
    s32 temp;

    func_8006F04C(&arg0->unkE4, arg0->unk9E, &arg0->unkD0);
    temp = (-(arg0->unkD0 + arg0->unkA4) >> 10) - 0x10;
    arg0->unk50 = (u32)(arg0->unk9E[0] * temp) >> 14;
    arg0->unk52 = (u32)(arg0->unk9E[1] * temp) >> 14;
    arg0->unk54 = (u32)(arg0->unk9E[2] * temp) >> 14;
    if (arg0->unk60 != 0) {
        arg0->unk50 += arg0->unk58;
        arg0->unk52 += arg0->unk5A;
        arg0->unk54 += arg0->unk5C;
    }
}

/* Picks one of the box's eight corners by a code (three axis orders of 1 + x + 4y + 8z style
   bits) into o->corner and runs func_8006F234 on it; nothing for other codes. */
void func_8006F300(s32 code, BoxObj *o) {
    switch (code) {
    case 1:
    case 17:
    case 33:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->lo.vz;
        func_8006F234((void *)o);
        break;
    case 2:
    case 21:
    case 37:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->lo.vz;
        func_8006F234((void *)o);
        break;
    case 5:
    case 18:
    case 41:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->lo.vz;
        func_8006F234((void *)o);
        break;
    case 6:
    case 22:
    case 45:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->lo.vz;
        func_8006F234((void *)o);
        break;
    case 9:
    case 25:
    case 34:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->hi.vz;
        func_8006F234((void *)o);
        break;
    case 10:
    case 29:
    case 38:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->lo.vy;
        o->corner.vz = o->hi.vz;
        func_8006F234((void *)o);
        break;
    case 13:
    case 26:
    case 42:
        o->corner.vx = o->lo.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->hi.vz;
        func_8006F234((void *)o);
        break;
    case 14:
    case 30:
    case 46:
        o->corner.vx = o->hi.vx;
        o->corner.vy = o->hi.vy;
        o->corner.vz = o->hi.vz;
        func_8006F234((void *)o);
        break;
    default:
        return;
    }
}

void func_8006F3E0(Obj8006F234 *arg0) {

    if (arg0->unk60 == 0) {
        arg0->unk50 = 0;
        arg0->unk52 = 0;
        arg0->unk54 = 0;
        return;
    }
    func_8006F04C((Sub8006F234 *)&arg0->unk58, arg0->unk9E, &arg0->unkD0);
    arg0->unkD0 >>= 12;
    /* retail loads the address of unkD0, not its value, into IR0 */
    gte_lddp(&arg0->unkD0);
    gte_ldsv(arg0->unk9E);
    gte_gpf12();
    gte_stsv(&arg0->unk50);
    arg0->unk50 = arg0->unk58 - arg0->unk50 * 2;
    arg0->unk52 = arg0->unk5A - arg0->unk52 * 2;
    arg0->unk54 = arg0->unk5C - arg0->unk54 * 2;
}

/* (fork) The box query (box[0] to box[1], with mode, and dir when it is given) against every area
   its mask selects (func_8006DEF4, func_8006FB6C), each as func_800722B4 tests one: met on all
   three axes, taken into its frame and its polygon groups that meet the box tested, the hits laid
   over the tracked-object list (D_801E8B74[], ended by a NULL poly). Returns whether there were any. */
s32 func_8006F4D8(SVECTOR *box, SVECTOR *dir, s32 mode) {
    BoxObj *q = (BoxObj *)Ac1_Scratchpad;

    func_8006DEF4(box, MSCRATCH);
    q->out = (BoxHit *)D_801E8B74;
    q->mode = mode;
    q->meshes = (CollMesh *)D_80091228;
    q->areaIdx = func_8006FB6C((u32 *)MSCRATCH, D_801E8B70);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801D0B68[q->areaIdx];
        if (func_8006EFFC(box[0].vx, box[1].vx, q->area->unk18, q->area->unk20) != 0
            && func_8006EFFC(box[0].vy, box[1].vy, q->area->unk1A, q->area->unk22) != 0
            && func_8006EFFC(box[0].vz, box[1].vz, q->area->unk1C, q->area->unk24) != 0) {
            if (dir == NULL) {
                q->dir = NULL;
            } else {
                q->dir = (SVECTOR *)q->unk58;
            }
            func_8006F83C(q, box, dir);
            q->mesh = &q->meshes[q->area->tmd];
            q->polys = q->mesh->polys;
            q->groups = func_8006F7A0((s32 *)(q->polys + 4), q->lo.vx - q->alo.vx, q->hi.vx - q->alo.vx,
                                      q->ahi.vx - q->alo.vx);
            q->groups &= func_8006F7A0((s32 *)(q->polys + 0x24), q->lo.vy - q->alo.vy,
                                       q->hi.vy - q->alo.vy, q->ahi.vy - q->alo.vy);
            q->groups &= func_8006F7A0((s32 *)(q->polys + 0x44), q->lo.vz - q->alo.vz,
                                       q->hi.vz - q->alo.vz, q->ahi.vz - q->alo.vz);
            if (q->groups != 0) {
                q->cur = (CollPoly *)(q->polys + 0x64);
                q->end = q->cur + *(u16 *)q->polys;
                q->nper = (*(u16 *)q->polys >> 5) + 1;
                func_8006F08C(q);
            }
        }
        q->areaIdx = func_8006FB6C(NULL);
    }
    q->out->poly = NULL;
    return q->out != (BoxHit *)D_801E8B74;
}

s32 func_8006F7A0(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;
    s32 n;

    if (arg1 < 0) {
        arg1 = 0;
    } else if (arg1 == arg3) {
        arg1--;
    }
    if (arg2 >= arg3) {
        arg2 = arg3 - 1;
    }
    if (arg3 == 0) {
        return *arg0;
    }
    arg1 = (arg1 * 8) / arg3;
    arg2 = (arg2 * 8) / arg3;
    arg0 += arg1;
    result = *arg0++;
    n = arg2 - arg1;
    while (n-- > 0) {
        result |= *arg0++;
    }
    return result;
}

/* func_80071904 for the box query: the box (box[0], box[1]) and the area's own box into the area's
   frame, x 4 and turned by its quarter turns (func_8006FA30, sorted by func_8006FB14); dir, if
   given, turned into q->dir. */
void func_8006F83C(BoxObj *q, SVECTOR *box, SVECTOR *dir) {
    s32 turns = -q->area->unk16 & 3;

    q->corner.vx = (box[0].vx - q->area->unk10) << 2;
    q->corner.vy = (box[0].vy - q->area->unk12) << 2;
    q->corner.vz = (box[0].vz - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->corner, (Sub8004DE88 *)&q->lo, turns);
    q->corner.vx = (box[1].vx - q->area->unk10) << 2;
    q->corner.vy = (box[1].vy - q->area->unk12) << 2;
    q->corner.vz = (box[1].vz - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->corner, (Sub8004DE88 *)&q->hi, turns);
    func_8006FB14((Obj8006FB14 *)&q->lo);
    q->corner.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->corner.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->corner.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->corner, (Sub8004DE88 *)&q->alo, turns);
    q->corner.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->corner.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->corner.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->corner, (Sub8004DE88 *)&q->ahi, turns);
    func_8006FB14((Obj8006FB14 *)&q->alo);
    if (dir != NULL) {
        func_8006FA30((Sub8004DE88 *)dir, (Sub8004DE88 *)q->dir, turns);
    }
}

void func_8006FA30(Sub8004DE88 *arg0, Sub8004DE88 *arg1, s32 arg2) {
    switch (arg2) {
    case 0:
        arg1->unk0 = arg0->unk0;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = arg0->unk4;
        break;
    case 1:
        arg1->unk0 = -arg0->unk4;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = arg0->unk0;
        break;
    case 2:
        arg1->unk0 = -arg0->unk0;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = -arg0->unk4;
        break;
    case 3:
        arg1->unk0 = arg0->unk4;
        arg1->unk2 = arg0->unk2;
        arg1->unk4 = -arg0->unk0;
        break;
    }
}

void func_8006FB14(Obj8006FB14 *arg0) {
    s16 t;

    if (arg0->unk0 > arg0->unk8) {
        t = arg0->unk0;
        arg0->unk0 = arg0->unk8;
        arg0->unk8 = t;
    }
    if (arg0->unk4 > arg0->unkC) {
        t = arg0->unk4;
        arg0->unk4 = arg0->unkC;
        arg0->unkC = t;
    }
}

/* The set bits of a mask, one per call, strtok-style: (mask, words) starts over, NULL continues
   after the last bit returned; -1 when there are no more. */
s32 func_8006FB6C(u32 *bits, ...) {
    if (bits != NULL) {
        D_800908E0 = 0;
        D_800908D8 = bits;
#ifdef AC_NATIVE
        {
            va_list ap;
            va_start(ap, bits);
            D_800908E4 = va_arg(ap, s32);
            va_end(ap);
        }
#else
        D_800908E4 = ((s32 *)&bits)[1];
#endif
    } else {
        goto next;
    }
    do {
        D_800908DC = *D_800908D8++;
        if (D_800908DC != 0) {
            D_800908E8 = 32;
            while (1) {
                if (D_800908DC & 1) {
                    return D_800908E0;
                }
            next:
                D_800908DC >>= 1;
                D_800908E8--;
                D_800908E0++;
                if (D_800908E8 == 0) {
                    break;
                }
            }
        } else {
            D_800908E0 += 32;
        }
    } while (--D_800908E4 != 0);
    return -1;
}

/* Turns a vector by rot quarter turns about y. */
void func_8006FC88(VECTOR *in, VECTOR *out, s32 rot) {
    switch (rot) {
    case 0:
        out->vx = in->vx;
        out->vy = in->vy;
        out->vz = in->vz;
        break;
    case 1:
        out->vx = -in->vz;
        out->vy = in->vy;
        out->vz = in->vx;
        break;
    case 2:
        out->vx = -in->vx;
        out->vy = in->vy;
        out->vz = -in->vz;
        break;
    case 3:
        out->vx = in->vz;
        out->vy = in->vy;
        out->vz = -in->vx;
        break;
    }
}

/* func_80071904 for the segment query: its two ends (seg[0..2], seg[3..5]) and the area's own box
   into the area's frame, x 4 and turned by its quarter turns (func_8006FC88, func_8006FA30; the box
   sorted by func_8006FB14). */
void func_8006FD6C(SegQuery *q, s32 *seg) {
    s32 turns = -q->area->unk16 & 3;

    q->tmp.vx = (seg[0] - q->area->unk10) << 2;
    q->tmp.vy = (seg[1] - q->area->unk12) << 2;
    q->tmp.vz = (seg[2] - q->area->unk14) << 2;
    func_8006FC88(&q->tmp, (VECTOR *)q->a, turns);
    q->tmp.vx = (seg[3] - q->area->unk10) << 2;
    q->tmp.vy = (seg[4] - q->area->unk12) << 2;
    q->tmp.vz = (seg[5] - q->area->unk14) << 2;
    func_8006FC88(&q->tmp, (VECTOR *)q->b, turns);
    q->tmp2.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->tmp2, (Sub8004DE88 *)&q->alo, turns);
    q->tmp2.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->tmp2, (Sub8004DE88 *)&q->ahi, turns);
    func_8006FB14((Obj8006FB14 *)&q->alo);
}

void func_8006FF34(s32 arg0, s32 arg1, s32 arg2, s32 *arg3) {
    gte_ldsxy3(arg0, arg1, arg2);
    gte_nclip();
    gte_stopz(arg3);
}

s32 func_8006FF58(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 a;
    s32 b;
    s32 c;
    s32 ret;

    func_8006FF34(arg1, arg2, arg0, &a);
    func_8006FF34(arg2, arg3, arg0, &b);
    func_8006FF34(arg3, arg1, arg0, &c);
    ret = 0;
    if ((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0)) {
        ret = 1;
    }
    return ret;
}

s32 func_8007003C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 ret;

    func_8006FF34(arg1, arg2, arg0, &a);
    func_8006FF34(arg2, arg4, arg0, &b);
    func_8006FF34(arg4, arg3, arg0, &c);
    func_8006FF34(arg3, arg1, arg0, &d);
    ret = 0;
    if ((a >= 0 && b >= 0 && c >= 0 && d >= 0) || (a <= 0 && b <= 0 && c <= 0 && d <= 0)) {
        ret = 1;
    }
    return ret;
}

/* Segment-against-collision-polygon test: intersects the segment (seg[0..2] origin, seg[3..5] direction) with the
   polygon's plane, stores the hit in out and fails when it lies outside the segment, then packs the hit and the
   polygon's vertices into 2D points on the plane the normal's axis picks (hdr bits 2-3) and runs the triangle test
   (func_8006FF58) or, with a fourth vertex, the quad test (func_8007003C). The dead compares (k = ...; k = 0;) only
   shape register allocation: retail's p, a, b, c, d are live from entry (s0 for seg[3]; s1 is reload's spill
   register), the masks' lui stays dead in a0, and q, the nz product, lives to the dead test before hy. */
s32 func_80070168(SVECTOR *verts, CollPoly *poly, s32 *seg, SVECTOR *out) {
    s32 nx;
    s32 ny;
    s32 nz;
    s32 den;
    s32 t;
    s32 q;
    s32 hx;
    s32 hy;
    s32 hz;
    s32 p;
    s32 a;
    s32 b;
    s32 c;
    SVECTOR *v;
    s32 d;
    u32 msk0;
    u32 msk1;
    u32 msk2;
    s32 k;
    u32 e;

    nx = ((s16 *)poly)[1];
    ny = poly->unk4;
    nz = poly->unk6;
    den = nx * seg[3] + ny * seg[4] + nz * seg[5];
    if (den == 0) {
        return 0;
    }
    den >>= 12;
    if (den == 0) {
        den = 1;
    }
    q = nz * seg[2];
    t = -(nx * seg[0] + ny * seg[1] + q + poly->d) >> 12;
    hx = (seg[3] * t) / den + seg[0];
    out->vx = hx;
    if (seg[3] > 0) {
        e = hx - seg[0];
        if ((u32)seg[3] < e) {
            return 0;
        }
    } else {
        e = seg[0] - hx;
        if ((u32)-seg[3] < e) {
            return 0;
        }
    }
    k = q;
    if (q < 0) {
        k = 0;
    }
    k = 0;
    hy = (seg[4] * t) / den + seg[1];
    out->vy = hy;
    k = hy;
    if (hy < 0) {
        k = 0;
    }
    k = 0;
    if (seg[4] > 0) {
        e = hy - seg[1];
        if ((u32)seg[4] < e) {
            return 0;
        }
    } else {
        e = seg[1] - hy;
        if ((u32)-seg[4] < e) {
            return 0;
        }
    }
    hz = (seg[5] * t) / den + seg[2];
    out->vz = hz;
    if (seg[5] > 0) {
        e = hz - seg[2];
        if ((u32)seg[5] < e) {
            return 0;
        }
    } else {
        e = seg[2] - hz;
        if ((u32)-seg[5] < e) {
            return 0;
        }
    }
    switch ((s32)((poly->hdr >> 2) & 3)) {
    case 0:
        p = hz & 0xFFFF;
        p |= hy << 16;
        v = &verts[poly->v0];
        a = (u16)v->vz;
        a |= (u16)v->vy << 16;
        v = &verts[poly->v1];
        b = (u16)v->vz;
        b |= (u16)v->vy << 16;
        v = &verts[poly->v2];
        c = (u16)v->vz;
        c |= (u16)v->vy << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk0 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006FF58(p, a, b, c);
        }
        k = c;
        if (c < msk0) {
            k = msk0;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vz;
        d |= (u16)v->vy << 16;
        return func_8007003C(p, a, b, c, d);
    case 1:
        p = hz & 0xFFFF;
        p |= hx << 16;
        v = &verts[poly->v0];
        a = (u16)v->vz;
        a |= (u16)v->vx << 16;
        v = &verts[poly->v1];
        b = (u16)v->vz;
        b |= (u16)v->vx << 16;
        v = &verts[poly->v2];
        c = (u16)v->vz;
        c |= (u16)v->vx << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk1 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006FF58(p, a, b, c);
        }
        k = c;
        if (c < msk1) {
            k = msk1;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vz;
        d |= (u16)v->vx << 16;
        return func_8007003C(p, a, b, c, d);
    case 2:
        p = hy & 0xFFFF;
        p |= hx << 16;
        v = &verts[poly->v0];
        a = (u16)v->vy;
        a |= (u16)v->vx << 16;
        v = &verts[poly->v1];
        b = (u16)v->vy;
        b |= (u16)v->vx << 16;
        v = &verts[poly->v2];
        c = (u16)v->vy;
        c |= (u16)v->vx << 16;
        if ((u8)(u32)v & 0x100) {
            v = 0;
        }
        msk2 = 0xFFFF0000;
        if (poly->v3 == 0xFFF) {
            return func_8006FF58(p, a, b, c);
        }
        k = c;
        if (c < msk2) {
            k = msk2;
        }
        k = 0;
        v = &verts[poly->v3];
        d = (u16)v->vy;
        d |= (u16)v->vx << 16;
        return func_8007003C(p, a, b, c, d);
    default:
        k = p;
        if (p < a) {
            k = a;
        }
        k = 0;
        k = b;
        if (b < c) {
            k = c;
        }
        k = 0;
        k = d;
        if (d < p) {
            k = p;
        }
        k = 0;
        k = p;
        if (p < c) {
            k = c;
        }
        k = 0;
        k = a;
        if (a < b) {
            k = b;
        }
        k = 0;
        k = p;
        if (p < b) {
            k = b;
        }
        k = 0;
        k = a;
        if (a < c) {
            k = c;
        }
        k = 0;
        k = a;
        if (a < 0) {
            k = 0;
        }
        k = 0;
        k = p;
        if (p < 0) {
            k = 0;
        }
        k = 0;
        return k;
    }
    return 0;
}

/* (fork) What lies on the segment seg[0..2] to seg[3..5]: the map polygon nearest its start among
   the areas it crosses (func_8006E0C0, func_8006FB6C), each taken into the area's frame
   (func_8006FD6C) and its polygon groups that the segment meets tested (func_80070168), skipping
   polygons whose side bits meet mask. The hit point goes to out and the hit to D_801E8B74 (poly,
   area), which is returned; NULL when nothing is hit. */
void *func_800705D8(s32 *seg, Sub8004DE88 *out, s32 mask) {
    SegQuery *q = (SegQuery *)Ac1_Scratchpad;
    s32 d;

    func_8006E0C0(seg, MSCRATCH);
    q->dist = 0x7FFFFFFF;
    q->bpoly = NULL;
    q->meshes = (CollMesh *)D_80091228;
    q->areaIdx = func_8006FB6C((u32 *)MSCRATCH, D_801E8B70);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801D0B68[q->areaIdx];
        func_8006FD6C(q, seg);
        q->mesh = &q->meshes[q->area->tmd];
        q->polys = q->mesh->polys;
        if (*(u16 *)q->polys < 0x10) {
            q->b[0] -= q->a[0];
            q->b[1] -= q->a[1];
            q->b[2] -= q->a[2];
            q->cur = (CollPoly *)(q->polys + 0x64);
            q->end = q->gend = q->cur + *(u16 *)q->polys;
            goto walk;
        }
        q->groups = func_80070A58(q->polys, q->a, &q->alo);
        if (q->groups != 0) {
            q->b[0] -= q->a[0];
            q->b[1] -= q->a[1];
            q->b[2] -= q->a[2];
            q->cur = (CollPoly *)(q->polys + 0x64);
            q->end = q->cur + *(u16 *)q->polys;
            q->nper = (*(u16 *)q->polys >> 5) + 1;
            do {
                if (q->groups & 1) {
                    q->gend = q->cur + q->nper;
                    if (q->end < q->gend) {
                        q->gend = q->end;
                    }
                walk:
                    do {
                        if ((((u16 *)q->cur)[7] & 7 & mask) == 0
                            && func_80070168(q->mesh->verts, q->cur, q->a, &q->hit) != 0) {
                            d = (q->a[0] >= q->hit.vx ? q->a[0] - q->hit.vx : q->hit.vx - q->a[0])
                                + (q->a[1] >= q->hit.vy ? q->a[1] - q->hit.vy : q->hit.vy - q->a[1])
                                + (q->a[2] >= q->hit.vz ? q->a[2] - q->hit.vz : q->hit.vz - q->a[2]);
                            if (d < q->dist) {
                                q->dist = d;
                                q->best = q->hit;
                                q->barea = q->area;
                                q->bpoly = q->cur;
                                q->bmesh = q->mesh;
                            }
                        }
                        q->cur++;
                    } while (q->cur < q->gend);
                } else {
                    q->cur += q->nper;
                }
                q->groups >>= 1;
            } while (q->cur < q->end);
        }
        q->areaIdx = func_8006FB6C(NULL);
    }
    if (q->bpoly != NULL) {
        func_8006FA30((Sub8004DE88 *)&q->best, (Sub8004DE88 *)&q->hit, q->barea->unk16);
        out->unk0 = q->barea->unk10 + (q->hit.vx >> 2);
        out->unk2 = q->barea->unk12 + (q->hit.vy >> 2);
        out->unk4 = q->barea->unk14 + (q->hit.vz >> 2);
        ((BoxHit *)D_801E8B74)->poly = q->bpoly;
        ((BoxHit *)D_801E8B74)->area = q->barea;
        return D_801E8B74;
    }
    return NULL;
}

s32 func_80070A00(Obj80070A00 *arg0, u32 arg1, u32 arg2, u32 arg3) {
    if (arg1 < 8 && arg2 < 8 && arg3 < 8) {
        return arg0->unk4[arg1] & arg0->unk24[arg2] & arg0->unk44[arg3];
    }
    return 0;
}

/* The polygon groups a segment meets: its ends (a[0..2], a[3..5]) in eighths of the area's box
   (box[0] to box[1]), clipped to the 8x8x8 grid along its longest axis and walked cell by cell
   as func_8006E0C0 does, ORing each cell's and its neighbours' masks (func_80070A00). */
u32 func_80070A58(Obj80070A00 *g, s32 *a, SVECTOR *box) {
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 z0;
    s32 z1;
    s32 w;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 adx;
    s32 ady;
    s32 adz;
    s32 ex;
    s32 ey;
    s32 ez;
    s32 sx;
    s32 sy;
    s32 sz;
    s32 m;
    s32 axis;
    s32 n;
    s32 k;
    u32 mask;

    x0 = a[0] - box[0].vx;
    x1 = a[3] - box[0].vx;
    w = box[1].vx - box[0].vx;
    if (w == 0) {
        x1 = 0;
        x0 = 0;
    } else {
        x0 = (x0 * 8) / w;
        x1 = (x1 * 8) / w;
    }
    y0 = a[1] - box[0].vy;
    y1 = a[4] - box[0].vy;
    w = box[1].vy - box[0].vy;
    if (w == 0) {
        y1 = 0;
        y0 = 0;
    } else {
        y0 = (y0 * 8) / w;
        y1 = (y1 * 8) / w;
    }
    z0 = a[2] - box[0].vz;
    z1 = a[5] - box[0].vz;
    w = box[1].vz - box[0].vz;
    if (w == 0) {
        z1 = 0;
        z0 = 0;
    } else {
        z0 = (z0 * 8) / w;
        z1 = (z1 * 8) / w;
    }
    dx = x1 - x0;
    if (dx > 0) {
        adx = dx;
        sx = 1;
    } else {
        adx = -dx;
        sx = -1;
    }
    dy = y1 - y0;
    if (dy > 0) {
        ady = dy;
        sy = 1;
    } else {
        ady = -dy;
        sy = -1;
    }
    dz = z1 - z0;
    if (dz > 0) {
        adz = dz;
        sz = 1;
    } else {
        adz = -dz;
        sz = -1;
    }
    m = adx;
    axis = 0;
    if (m < ady) {
        m = ady;
        axis = 1;
    }
    if (m < adz) {
        m = adz;
        axis = 2;
    }
    ez = m >> 1;
    ey = ez;
    ex = ez;
    n = m;
    if (m > 0) {
        switch (axis) {
        case 0:
            if (x0 < 0) {
                k = -x0;
                x0 = 0;
            clip0:
                y0 += (dy * k) / m;
                z0 += (dz * k) / m;
                n -= k;
            } else if (x0 >= 8) {
                k = x0 - 7;
                x0 = 7;
                goto clip0;
            }
            if (x1 < 0) {
                n += x1;
            } else if (x1 >= 8) {
                n = 7 - x1 + n;
            }
            break;
        case 1:
            if (y0 < 0) {
                k = -y0;
                y0 = 0;
            clip1:
                x0 += (dx * k) / m;
                z0 += (dz * k) / m;
                n -= k;
            } else if (y0 >= 8) {
                k = y0 - 7;
                y0 = 7;
                goto clip1;
            }
            if (y1 < 0) {
                n += y1;
            } else if (y1 >= 8) {
                n = 7 - y1 + n;
            }
            break;
        case 2:
            if (z0 < 0) {
                k = -z0;
                z0 = 0;
            clip2:
                x0 += (dx * k) / m;
                y0 += (dy * k) / m;
                n -= k;
            } else if (z0 >= 8) {
                k = z0 - 7;
                z0 = 7;
                goto clip2;
            }
            if (z1 < 0) {
                n += z1;
            } else if (z1 >= 8) {
                n = 7 - z1 + n;
            }
            break;
        }
    }
    mask = 0;
    for (;;) {
        mask |= func_80070A00(g, x0, y0, z0);
        mask |= func_80070A00(g, x0 + sx, y0, z0);
        mask |= func_80070A00(g, x0, y0 + sy, z0);
        mask |= func_80070A00(g, x0, y0, z0 + sz);
        if (n-- <= 0) {
            break;
        }
        ex -= adx;
        if (ex <= 0) {
            x0 += sx;
            ex += m;
        }
        ey -= ady;
        if (ey <= 0) {
            y0 += sy;
            ey += m;
        }
        ez -= adz;
        if (ez <= 0) {
            z0 += sz;
            ez += m;
        }
    }
    return mask;
}

/* After func_8006F4D8: the nearest target off side mask (func_8006DA98), its unk14 copied to out
   if given; with arg3 == -1, the first tracked object off the side. NULL when none. */
Target *func_80070F30(uptr arg0, uptr arg1, SVECTOR *out, s32 arg3, s32 mask) {
    Target *t;
    Target *p;

    func_8006F4D8(arg0, arg1, arg3);
    if (arg3 != -1) {
        t = func_8006DA98(mask);
        if (t == NULL) {
            return NULL;
        }
        if (out != NULL) {
            *out = t->unk14;
        }
        return t;
    } else {
        for (p = D_801E8B74; p->obj != NULL; p++) {
            if (!((p->obj->flags & 7) & mask)) {
                return p;
            }
        }
    }
    return NULL;
}

/* The nearest target off side mask for a box w wide and h tall standing on c (func_80070F30); with
   dir, swept along dir * 4, the hit point (a quarter of the target's unk14, rounded away from zero)
   goes to out. */
Target *func_80071014(SVECTOR *c, s32 w, s32 h, SVECTOR *dir, SVECTOR *out, s32 arg5, s32 mask) {
    SVECTOR box[2];
    SVECTOR v;
    SVECTOR hit;
    Target *t;

    box[0].vx = c->vx - w;
    box[1].vx = c->vx + w;
    box[0].vz = c->vz - w;
    box[1].vz = c->vz + w;
    box[0].vy = c->vy - h;
    box[1].vy = c->vy;
    if (dir != NULL) {
        v.vx = dir->vx << 2;
        v.vy = dir->vy << 2;
        v.vz = dir->vz << 2;
        t = func_80070F30((uptr)box, (uptr)&v, &hit, arg5, mask);
        out->vx = hit.vx >= 0 ? (u32)(hit.vx + 3) >> 2 : -((-hit.vx + 3) >> 2);
        out->vy = hit.vy >= 0 ? (u32)(hit.vy + 3) >> 2 : -((-hit.vy + 3) >> 2);
        out->vz = hit.vz >= 0 ? (u32)(hit.vz + 3) >> 2 : -((-hit.vz + 3) >> 2);
    } else {
        t = func_80070F30((uptr)box, 0, NULL, arg5, mask);
    }
    return t;
}

void func_80071188(Obj80071188 *arg0, s16 *arg1, s16 *arg2) {
    s32 base;
    Elem80071188 *e;

    base = *arg0->unk8;
    e = (Elem80071188 *)((arg0->unk0->unkC[(arg0->unk0->unk0 >> 6) & 3] & 0x7FF8) + base);
    *arg1 = arg0->unk4->unk12 + ((s16)e->unk2 >> 2);
    e = (Elem80071188 *)((arg0->unk0->unkC[(arg0->unk0->unk0 >> 12) & 3] & 0x7FF8) + base);
    *arg2 = arg0->unk4->unk12 + ((s16)e->unk2 >> 2);
}

void func_80071220(long sxy0, long sxy1, long sxy2, long *opz) {
    gte_ldsxy3(sxy0, sxy1, sxy2);
    gte_nclip();
    gte_stopz(opz);
}

/* One corner (x, z) of the query box against the polygon: its plane's height there, if within the box's
   y range and (for a polygon of type 1) inside all its edges (func_80071220), is recorded at out with
   the polygon, its area and mesh. */
void func_80071244(Obj80071610 *arg0, s32 x, s32 z) {
    u8 unused[8]; /* retail keeps an 8-byte frame it never touches */
    CollQuery *q = (CollQuery *)arg0;
    s32 y;
    s32 p;

    y = -(q->unk10E * x + q->unk110 * z + q->poly.d) / q->unk10C;
    p = z & 0xFFFF;
    p |= x << 16;
    if (y < q->unk112 || q->unk114 < y) {
        return;
    }
    if (q->poly.i0_0 == 1) {
        func_80071220(*(s32 *)q->corner[0], *(s32 *)q->corner[1], p, &q->side[0]);
        func_80071220(*(s32 *)q->corner[2], *(s32 *)q->corner[0], p, &q->side[1]);
        if (q->poly.v3 == 0xFFF) {
            func_80071220(*(s32 *)q->corner[1], *(s32 *)q->corner[2], p, &q->side[2]);
            if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0)
                || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0)) {
                goto record;
            }
            return;
        } else {
            func_80071220(*(s32 *)q->corner[1], *(s32 *)q->corner[3], p, &q->side[2]);
            func_80071220(*(s32 *)q->corner[3], *(s32 *)q->corner[2], p, &q->side[3]);
            if ((q->side[0] >= 0 && q->side[1] >= 0 && q->side[2] >= 0 && q->side[3] >= 0)
                || (q->side[0] <= 0 && q->side[1] <= 0 && q->side[2] <= 0 && q->side[3] <= 0)) {
                goto record;
            }
            return;
        }
    }
record:
    q->out->unkC.vy = q->area->unk12 + (y >> 2);
    q->out->unkC.vx = x;
    q->out->unkC.vz = z;
    q->out->area = q->area;
    q->out->poly = q->cur;
    q->out->mesh = q->mesh;
    q->out++;
}

/* Sets up the polygon's corners (z, x of each vertex; the fourth if it has one) and its facing,
   then tests the query box's four corners against it (func_80071244). */
void func_800714C4(Sub8004DE88 *arg0, Obj80071610 *arg1) {
    CollQuery *q = (CollQuery *)arg1;
    s32 x0;
    s32 z0;
    s32 x1;
    s32 z1;

    q->corner[0][0] = q->v[0]->vz;
    q->corner[0][1] = q->v[0]->vx;
    q->corner[1][0] = q->v[1]->vz;
    q->corner[1][1] = q->v[1]->vx;
    q->corner[2][0] = q->v[2]->vz;
    q->corner[2][1] = q->v[2]->vx;
    if (q->poly.v3 != 0xFFF) {
        q->corner[3][0] = q->v[3]->vz;
        q->corner[3][1] = q->v[3]->vx;
    }
    q->unk10C = q->poly.unk4;
    q->unk10E = q->poly.hdr >> 16;
    q->unk110 = q->poly.unk6;
    q->unk112 = q->lo[1];
    q->unk114 = q->hi[1];
    x0 = q->lo[0];
    z0 = q->lo[2];
    x1 = q->hi[0];
    z1 = q->hi[2];
    func_80071244(arg1, (s16)x0, (s16)z0);
    func_80071244(arg1, (s16)x1, (s16)z0);
    func_80071244(arg1, (s16)x0, (s16)z1);
    func_80071244(arg1, (s16)x1, (s16)z1);
}

void func_80071610(Obj80071610 *arg0) {
    Sub8004DE88 *base;

    base = arg0->unk94->unk0;
    arg0->unkC0[0] = &base[arg0->unkA8_3];
    arg0->unkC0[1] = &base[arg0->unkA8_19];
    arg0->unkC0[2] = &base[arg0->unkAC_3];
    if (arg0->unk9C & 1) {
        arg0->unkC0[3] = &base[arg0->unkAC_19];
    }
    if (func_8006EFFC(arg0->unk5C, arg0->unk68, arg0->unkC0[(arg0->unk9C >> 4) & 3]->unk0, arg0->unkC0[(arg0->unk9C >> 10) & 3]->unk0) != 0
        && func_8006EFFC(arg0->unk60, arg0->unk6C, arg0->unkC0[(arg0->unk9C >> 6) & 3]->unk2, arg0->unkC0[(arg0->unk9C >> 12) & 3]->unk2) != 0
        && func_8006EFFC(arg0->unk64, arg0->unk70, arg0->unkC0[(arg0->unk9C >> 8) & 3]->unk4, arg0->unkC0[(arg0->unk9C >> 14) & 3]->unk4) != 0) {
        func_800714C4(base, arg0);
    }
}

/* Tests the query against its polygon list, group by group (groups bit 0 = the current group of
   nper polygons): each polygon facing dir is copied in and tested (func_80071610). */
void func_80071768(Obj80071610 *arg0) {
    CollQuery *q = (CollQuery *)arg0;

    do {
        if (q->groups & 1) {
            q->gend = q->cur + q->nper;
            if (q->end < q->gend) {
                q->gend = q->end;
            }
            do {
                if ((q->dir <= 0 || q->cur->unk4 > 0) && (q->dir >= 0 || q->cur->unk4 < 0)) {
                    q->poly = *q->cur;
                    func_80071610((Obj80071610 *)q);
                }
                q->cur++;
            } while (q->cur < q->gend);
        } else {
            q->cur += q->nper;
        }
        q->groups >>= 1;
    } while (q->cur < q->end);
}

void func_800718B4(Obj800718B4 *arg0) {
    s32 a;
    s32 b;

    a = arg0->unk0;
    b = arg0->unkC;
    if (b < a) {
        arg0->unk0 = b;
        arg0->unkC = (s16)a;
    }
    a = arg0->unk8;
    b = arg0->unk14;
    if (b < a) {
        arg0->unk8 = b;
        arg0->unk14 = (s16)a;
    }
}

/* Takes the query box (box[0], box[1]) into the area's frame, x 4 and turned by its quarter turns
   (func_8006FC88, then sorted by func_800718B4), and the area's own box likewise (func_8006FA30,
   func_8006FB14). */
void func_80071904(CollQuery *q, SVECTOR *box) {
    s32 turns = -q->area->unk16 & 3;

    q->tmp.vx = (box[0].vx - q->area->unk10) << 2;
    q->tmp.vy = (box[0].vy - q->area->unk12) << 2;
    q->tmp.vz = (box[0].vz - q->area->unk14) << 2;
    func_8006FC88(&q->tmp, (VECTOR *)q->lo, turns);
    q->tmp.vx = (box[1].vx - q->area->unk10) << 2;
    q->tmp.vy = (box[1].vy - q->area->unk12) << 2;
    q->tmp.vz = (box[1].vz - q->area->unk14) << 2;
    func_8006FC88(&q->tmp, (VECTOR *)q->hi, turns);
    func_800718B4((Obj800718B4 *)q->lo);
    q->tmp2.vx = (q->area->unk18 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk1A - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk1C - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->tmp2, (Sub8004DE88 *)&q->alo, turns);
    q->tmp2.vx = (q->area->unk20 - q->area->unk10) << 2;
    q->tmp2.vy = (q->area->unk22 - q->area->unk12) << 2;
    q->tmp2.vz = (q->area->unk24 - q->area->unk14) << 2;
    func_8006FA30((Sub8004DE88 *)&q->tmp2, (Sub8004DE88 *)&q->ahi, turns);
    func_8006FB14((Obj8006FB14 *)&q->alo);
}

/* Runs the polygon query for box arg0 (facing arg1) against the areas its mask selects (func_8006DEF4,
   func_8006FB6C): each area whose box it meets (func_8006EFFC per axis) taken into its frame
   (func_80071904), and its polygon groups that meet the box on all three axes (func_8006F7A0) walked
   (func_80071768), the hits recorded over the tracked-object list (D_801E8B74[], ended by a NULL
   obj). Whether there were any. */
s32 func_80071ADC(uptr arg0, s32 arg1) {
    CollQuery *q = CSCRATCH;

    func_8006DEF4((SVECTOR *)arg0, MSCRATCH);
    q->out = (struct BoxHit *)D_801E8B74;
    q->dir = arg1;
    q->meshes = (CollMesh *)D_80091228;
    q->areaIdx = func_8006FB6C((u32 *)MSCRATCH, D_801E8B70);
    while (q->areaIdx != -1) {
        q->area = (Area *)&D_801D0B68[q->areaIdx];
        if (func_8006EFFC(((SVECTOR *)arg0)[0].vx, ((SVECTOR *)arg0)[1].vx, q->area->unk18, q->area->unk20) != 0
            && func_8006EFFC(((SVECTOR *)arg0)[0].vy, ((SVECTOR *)arg0)[1].vy, q->area->unk1A, q->area->unk22) != 0
            && func_8006EFFC(((SVECTOR *)arg0)[0].vz, ((SVECTOR *)arg0)[1].vz, q->area->unk1C, q->area->unk24) != 0) {
            func_80071904(q, (SVECTOR *)arg0);
            q->mesh = &q->meshes[q->area->tmd];
            q->polys = q->mesh->polys;
            q->groups = func_8006F7A0((s32 *)(q->polys + 4), q->lo[0] - q->alo.vx,
                                             q->hi[0] - q->alo.vx, q->ahi.vx - q->alo.vx);
            q->groups &= func_8006F7A0((s32 *)(q->polys + 0x24), q->lo[1] - q->alo.vy,
                                              q->hi[1] - q->alo.vy, q->ahi.vy - q->alo.vy);
            q->groups &= func_8006F7A0((s32 *)(q->polys + 0x44), q->lo[2] - q->alo.vz,
                                              q->hi[2] - q->alo.vz, q->ahi.vz - q->alo.vz);
            if (q->groups != 0) {
                q->cur = (CollPoly *)(q->polys + 0x64);
                q->end = q->cur + *(u16 *)q->polys;
                q->nper = (*(u16 *)q->polys >> 5) + 1;
                func_80071768((Obj80071610 *)q);
            }
        }
        q->areaIdx = func_8006FB6C(NULL);
    }
    q->out->poly = NULL;
    return q->out != (struct BoxHit *)D_801E8B74;
}

/* The tracked object not on side mask with the lowest d.vy, or NULL. (Upstream's prototype
   returns Elem80071DC4; the entries are Targets.) */
Elem80071DC4 *func_80071D4C(s32 mask) {
    s32 best = 0x7FFFFFFF;
    Target *t = D_801E8B74;
    Target *r = NULL;

    while (t->obj != NULL) {
        if (!((t->obj->flags & 7) & mask)) {
            if (t->d.vy < best) {
                best = t->d.vy;
                r = t;
            }
        }
        t++;
    }
    return (Elem80071DC4 *)r;
}

Elem80071DC4 *func_80071DC4(uptr arg0, s32 arg1) {
    Elem80071DC4 *p;
    Elem80071DC4 *q;

    if (func_80071ADC(arg0, 1) != 0) {
        p = func_80071D4C(arg1);
        q = p;
        return q != NULL ? p : NULL;
    }
    return NULL;
}

/* Loads the map's 0x200 areas (D_801D0B68[]) from data: 52-byte records, spread backwards in
   place to 64 bytes after the rest of the data (their lists) is moved to D_801D8B68. Each area then
   takes its lists from there and registers its box (func_8006DC3C); one without a box (unk6 or tmd
   -1) is unused. D_801E8B6C ends as the count of areas; then each kind's handler runs. */
void func_80071E14(u8 *data, u32 size) {
    u32 *s;
    u32 *d;
    u32 *row;
    s32 n;
    s32 i;
    s32 j;
    Area *a;
    u8 *p;
    u8 *q;
    u16 *heap;
    u32 flags;
    u32 w;
    s32 c0;
    s32 c1;

    D_801E8B6C = 0;
    func_8006DA20();
    p = data;
    size = (size + 3) & ~3;
    n = (size - 0x6800) >> 2;
    q = p + 0x6800;
    s = (u32 *)q + n;
    d = D_801D8B68 + n;
    while (--n != -1) {
        *--d = *--s;
    }
    data = p + 0x6800;
    row = D_801D8B68;
    n = 0x200;
    do {
        data -= 0x34;
        row -= 16;
        s = (u32 *)(data + 0x34);
        d = row + 13;
        j = 13;
        do {
            *--d = *--s;
        } while (--j != 0);
    } while (--n != 0);
    a = (Area *)D_801D0B68;
    p = (u8 *)a;
    heap = (u16 *)D_801D8B68;
    for (i = 0; i < 0x200; a++, i++) {
        p += 0x28;
        flags = *(u32 *)p;
        p += 4;
        w = *(u32 *)p;
        p += 4;
        c0 = *p;
        p += 1;
        c1 = *p;
        p += 0xF;
        a->flags = flags;
        a->unk34 = w;
        if (a->flags & 0x8000) {
            a->unk34 = (w & ~0xFFF) | (((w & 0xFFF) * (w & 0xFFF)) >> 12);
        }
        a->unk3C = c0;
        a->kind = c1;
        if (a->unk6 != -1 && a->tmd != -1) {
            a->links = heap;
            heap += a->nlinks + a->unkE;
            a->unk16 = ((u16)a->unk16 >> 10) & 3;
            if (c0 == 0) {
                a->unk38 = NULL;
            } else {
                a->unk38 = heap;
                heap += c0;
            }
            func_8006DC3C((a->flags & 0x200) ? (Sub8004DE88 *)&a->unk18 : (Sub8004DE88 *)a, i);
            D_801E8B6C = i + 1;
            a->ops = NULL;
        } else {
            a->unk6 = -1;
            a->ops = NULL;
            a->links = NULL;
        }
    }
    D_801E8B70 = (D_801E8B6C + 31) / 32;
    D_801E8B68 = (void *)(((u32)heap + 3) & ~3);
    a = (Area *)D_801D0B68;
    for (i = 0x200; i != 0; a++, i--) {
        if (a->unk6 != -1) {
            if (a->kind != 0xFF) {
                ((MapOps *)D_8019F51C)->area[a->kind](a);
            }
            if (a->flags & 0x200) {
                a->unk0 = a->unk18;
                a->unk2 = a->unk1A;
                a->unk4 = a->unk1C;
                a->unk8 = a->unk20;
                a->unkA = a->unk22;
                a->unkC = a->unk24;
            }
        }
    }
}

/* Takes a task block of size bytes plus its 16-byte header from the bump allocator at D_801E8B68. */
Task *func_80072120(s32 size) {
    u8 unused[0x90]; /* retail keeps a 0x90-byte frame it never touches */
    void * __ptr32 *pp = &D_801E8B68;
    Task *t = *pp;

    *pp = (u8 *)t + ((size + 0x13) & ~3);
    t->func = NULL;
    t->unk4 = NULL;
    t->pos = D_80039C78;
    return t;
}

void func_80072180(Obj80072180 *arg0) {
    Obj80072180 *parent = arg0->unk2C;

    arg0->unk10.unk0 += parent->unk8.unk0;
    arg0->unk10.unk2 += parent->unk8.unk2;
    arg0->unk10.unk4 += parent->unk8.unk4;
    arg0->unk0.unk0 += parent->unk8.unk0;
    arg0->unk0.unk2 += parent->unk8.unk2;
    arg0->unk0.unk4 += parent->unk8.unk4;
    arg0->unk8.unk0 += parent->unk8.unk0;
    arg0->unk8.unk2 += parent->unk8.unk2;
    arg0->unk8.unk4 += parent->unk8.unk4;
    arg0->unk18.unk0 += parent->unk8.unk0;
    arg0->unk18.unk2 += parent->unk8.unk2;
    arg0->unk18.unk4 += parent->unk8.unk4;
    arg0->unk20.unk0 += parent->unk8.unk0;
    arg0->unk20.unk2 += parent->unk8.unk2;
    arg0->unk20.unk4 += parent->unk8.unk4;
}

/* (fork) The box query (box[0] to box[1], with mode, and dir when it is given) against one area:
   if the box meets the area's bounds on all three axes (func_8006EFFC), it is taken into the area's
   frame (func_8006F83C) and the area's polygon groups that meet it on all three axes are tested
   (func_8006F08C), the hits laid over the tracked-object list (D_801E8B74[], ended by a NULL poly).
   Returns whether there were any. */
s32 func_800722B4(Area *area, SVECTOR *box, SVECTOR *dir, s32 mode) {
    BoxObj *q = (BoxObj *)Ac1_Scratchpad;

    if (func_8006EFFC(box[0].vx, box[1].vx, area->unk18, area->unk20) == 0) {
        return 0;
    }
    if (func_8006EFFC(box[0].vy, box[1].vy, area->unk1A, area->unk22) == 0) {
        return 0;
    }
    if (func_8006EFFC(box[0].vz, box[1].vz, area->unk1C, area->unk24) == 0) {
        return 0;
    }
    q->out = (BoxHit *)D_801E8B74;
    q->mode = mode;
    q->meshes = (CollMesh *)D_80091228;
    q->area = area;
    if (dir == NULL) {
        q->dir = NULL;
    } else {
        q->dir = (SVECTOR *)q->unk58;
    }
    func_8006F83C(q, box, dir);
    q->mesh = &q->meshes[q->area->tmd];
    q->polys = q->mesh->polys;
    q->groups = func_8006F7A0((s32 *)(q->polys + 4), q->lo.vx - q->alo.vx, q->hi.vx - q->alo.vx,
                              q->ahi.vx - q->alo.vx);
    q->groups &= func_8006F7A0((s32 *)(q->polys + 0x24), q->lo.vy - q->alo.vy, q->hi.vy - q->alo.vy,
                               q->ahi.vy - q->alo.vy);
    q->groups &= func_8006F7A0((s32 *)(q->polys + 0x44), q->lo.vz - q->alo.vz, q->hi.vz - q->alo.vz,
                               q->ahi.vz - q->alo.vz);
    if (q->groups != 0) {
        q->cur = (CollPoly *)(q->polys + 0x64);
        q->end = q->cur + *(u16 *)q->polys;
        q->nper = (*(u16 *)q->polys >> 5) + 1;
        func_8006F08C(q);
    }
    q->out->poly = NULL;
    return q->out != (BoxHit *)D_801E8B74;
}

/* Moves a lift (an area with a velocity in its handler block): each actor its box touches, before or
   after the move, is pushed along with it (func_800749A0); then its corners and box move and it is
   linked back in. */
void func_80072548(Area *a) {
    SVECTOR pos0;
    SVECTOR pos1;
    SBox box0;
    SBox box1;
    SBox box;
    SVECTOR d;
    SVECTOR v;
    AreaOps *m;
    s32 idx;
    Actor *t;
    s32 i;

    idx = a - (Area *)D_801D0B68;
    m = a->ops;
    func_8006DD00((void *)a, idx);
    pos0 = *(SVECTOR *)&a->unk10;
    pos1 = pos0;
    pos1.vx += m->vel.vx;
    pos1.vy += m->vel.vy;
    pos1.vz += m->vel.vz;
    box0 = *(SBox *)&a->unk18;
    box1 = box0;
    box1.lo.vx += m->vel.vx;
    box1.hi.vx += m->vel.vx;
    box1.lo.vy += m->vel.vy;
    box1.hi.vy += m->vel.vy;
    box1.lo.vz += m->vel.vz;
    box1.hi.vz += m->vel.vz;
    t = (Actor *)D_801A26B8;
    i = 0x10;
    do {
        if (t->rec != NULL && t->width != 0 && !(t->rec->flags & 4)) {
            box.lo.vx = t->unk8.vx - t->width;
            box.hi.vx = t->unk8.vx + t->width;
            box.lo.vz = t->unk8.vz - t->width;
            box.hi.vz = t->unk8.vz + t->width;
            box.lo.vy = t->unk8.vy - t->height;
            box.hi.vy = t->unk8.vy + 0x18;
            *(SVECTOR *)&a->unk10 = pos0;
            *(SBox *)&a->unk18 = box0;
            if (func_800722B4(a, &box.lo, NULL, 0) != 0) {
            hit:
                v = m->vel;
                func_800749A0((void *)t, (void *)&t->unk8, (Sub8004DE88 *)&d, (Sub8004DE88 *)&v);
                t->unk8.vx = d.vx;
                t->unk8.vy = d.vy;
                t->unk8.vz = d.vz;
            } else {
                *(SVECTOR *)&a->unk10 = pos1;
                *(SBox *)&a->unk18 = box1;
                if (func_800722B4(a, &box.lo, NULL, 0) != 0) {
                    goto hit;
                }
            }
        }
        t++;
    } while (--i != 0);
    *(SVECTOR *)&a->unk10 = pos1;
    *(SBox *)&a->unk18 = box1;
    a->unk0 += m->vel.vx;
    a->unk2 += m->vel.vy;
    a->unk4 += m->vel.vz;
    a->unk8 += m->vel.vx;
    a->unkA += m->vel.vy;
    a->unkC += m->vel.vz;
    func_8006DC3C((void *)a, idx);
}

/* Moves a lift that can be stopped (func_800718CC's sibling): each actor its box touches is pushed
   along (func_800749A0) and recorded; one it can't carry at least half the way, or that moves against
   the lift, puts the lift back and the call returns 0. Otherwise the actors take their new positions,
   its corners and box move, and it returns 1. */
s32 func_80072A00(Area *a) {
    SVECTOR pos0;
    SVECTOR pos1;
    SBox box0;
    SBox box1;
    struct {
        Actor *t;
        Vec3s pos;
    } rec[0x10], *r;
    SBox box;
    SVECTOR d;
    SVECTOR v;
    AreaOps *m;
    Actor *t;
    Actor *q;
    s32 i;
    s32 k;
    s32 ax;
    u16 up;
    s32 ay;
    s32 idx;
    s32 ret;
    s16 o;

    idx = a - (Area *)D_801D0B68;
    m = a->ops;
    func_8006DD00((void *)a, idx);
    pos0 = *(SVECTOR *)&a->unk10;
    pos1 = pos0;
    pos1.vx += m->vel.vx;
    pos1.vy += m->vel.vy;
    pos1.vz += m->vel.vz;
    box0 = *(SBox *)&a->unk18;
    box1 = box0;
    box1.lo.vx += m->vel.vx;
    box1.hi.vx += m->vel.vx;
    box1.lo.vy += m->vel.vy;
    box1.hi.vy += m->vel.vy;
    box1.lo.vz += m->vel.vz;
    box1.hi.vz += m->vel.vz;
    ret = 1;
    o = 0;
    ax = abs(m->vel.vx);
    ay = abs(m->vel.vy);
    if (m->vel.vy >= -0xF) {
        up = m->vel.vy + 0x10;
    } else {
        up = 0x10;
        o = (m->vel.vy >> 1) - 8;
    }
    r = rec;
    t = (Actor *)D_801A26B8;
    i = 0x10;
    do {
        if (t->rec != NULL && t->width != 0 && !(t->rec->flags & 4)) {
            box.lo.vx = t->unk8.vx - t->width;
            box.hi.vx = t->unk8.vx + t->width;
            box.lo.vz = t->unk8.vz - t->width;
            box.hi.vz = t->unk8.vz + t->width;
            box.lo.vy = t->unk8.vy - t->height - 0x32;
            box.hi.vy = t->unk8.vy + o;
            *(SVECTOR *)&a->unk10 = pos1;
            *(SBox *)&a->unk18 = box1;
            if (func_800722B4(a, &box.lo, NULL, 0) != 0) {
                v = m->vel;
                t->height += 0x32;
                k = func_800749A0((void *)t, (void *)&t->unk8, (Sub8004DE88 *)&r->pos, (Sub8004DE88 *)&v);
                t->height -= 0x32;
                if (k != 0) {
                    if (abs(v.vx) * 2 < ax || abs(v.vy) * 2 < ay || abs(v.vz) * 2 < ax) {
                    revert:
                        ret = 0;
                        *(SVECTOR *)&a->unk10 = pos0;
                        *(SBox *)&a->unk18 = box0;
                        goto end;
                    }
                    if (m->vel.vy > 0 && v.vy < 0) {
                        goto revert;
                    }
                    if (m->vel.vy < 0 && v.vy > 0) {
                        goto revert;
                    }
                }
                r->t = t;
                r++;
            } else {
                *(SVECTOR *)&a->unk10 = pos0;
                *(SBox *)&a->unk18 = box0;
                box.hi.vy += up;
                if (func_800722B4(a, &box.lo, NULL, 0) != 0) {
                    v = m->vel;
                    func_800749A0((void *)t, (void *)&t->unk8, (Sub8004DE88 *)&r->pos, (Sub8004DE88 *)&v);
                    r->t = t;
                    r++;
                }
            }
        }
        t++;
    } while (--i != 0);
    r->t = NULL;
    r = rec;
    while (r->t != NULL) {
        q = r->t;
        q->unk8.vx = r->pos.x;
        q->unk8.vy = r->pos.y;
        q->unk8.vz = r->pos.z;
        r++;
    }
    *(SVECTOR *)&a->unk10 = pos1;
    *(SBox *)&a->unk18 = box1;
    a->unk0 += m->vel.vx;
    a->unk2 += m->vel.vy;
    a->unk4 += m->vel.vz;
    a->unk8 += m->vel.vx;
    a->unkA += m->vel.vy;
    a->unkC += m->vel.vz;
end:
    func_8006DC3C((void *)a, idx);
    return ret;
}

void func_800730DC(void) {
    Elem800730DC *p;
    s32 i;

    p = D_801D0B68;
    i = D_801E8B6C;
    do {
        p->unk2C = NULL;
        i--;
        p++;
    } while (i != 0);
}

void func_80073104(void) {
    Elem800730DC *p;
    s32 i;

    i = D_801E8B6C;
    p = D_801D0B68;
    do {
        if (p->unk2C != NULL && p->unk2C->unk0 != NULL) {
            p->unk2C->unk0(p);
        }
        i--;
        p++;
    } while (i != 0);
}

void func_80073170(void) {
    Obj80073170 *obj;
    Elem800736AC *p;
    Elem800736AC * __ptr32 *list;
    u16 *count;
    s32 i;

    obj = (Obj80073170 *)D_80198B08;
    p = obj->unk0;
    list = obj->unk6800;
    i = 0x200;
    D_8019F508 = 0;
    do {
        if (p->unk6 != -1 && !(p->unk1C & 0x4000)) {
            count = &((Obj80073170 *)D_80198B08)->unk6A00;
            (*count)++;
            *list++ = p;
        }
        p++;
    } while (--i != 0);
}

/* Loads the 0x200 map objects (D_80198B08[]) from 32-byte records (position, rotation, eight words),
   each with its kind's row (D_80198808[]) and init handler (D_8019F51C from 0xA0); without a kind
   (-1), unk1C is 0xC000. Then func_80073170. */
void func_800731E8(u16 *arg0) {
    MapObj *o;
    u16 *src;
    s32 i;
    s32 j;
    u16 *d;
    Elem8007334C *k;
    void (*fn)();

    o = (MapObj *)D_80198B08;
    i = 0x200;
    src = arg0;
    do {
        o->pos = *(SVECTOR *)src;
        src += 4;
        o->rot = *(SVECTOR *)src;
        src += 4;
        d = o->unk22;
        j = 8;
        do {
            *d++ = *src++;
        } while (--j != 0);
        o->unk18 = 0;
        o->unk19 = 0;
        o->unk1A = 0;
        o->unk10 = 0;
        o->unk14 = 0;
        if (o->pos.pad != -1) {
            k = &D_80198808[o->pos.pad];
            o->unk1C = k->unk0;
            o->unk1E = k->unk2;
            o->unk20 = k->unk4;
            fn = ((MapOps *)D_8019F51C)->init[o->pos.pad];
            if (fn != NULL) {
                fn(o);
            }
        } else {
            o->unk1C = 0xC000;
        }
        o++;
    } while (--i != 0);
    func_80073170();
}

/* Fills D_80198808 from a counted list of 12-halfword records. */
void func_8007334C(s32 *arg0) {
    Elem8007334C *e = D_80198808;
    s32 n = *arg0++;
    u16 *p = (u16 *)arg0;

    while (--n != -1) {
        u16 *q;
        s32 i;

        e->unk0 = *p++;
        i = 8;
        q = e->unk8;
        e->unk2 = *p++;
        e->unk4 = *p++;
        e->unk6 = *p++;
        do {
            *q++ = *p++;
        } while (--i != 0);
        e++;
    }
}

/* The first active map object (D_8019F308[], skipping arg0) whose box meets the arg2-wide, arg3-tall
   one at arg1 (func_80012794); with an output arg4, the last such, a solid one (unk1C bit 13)
   putting arg1 and arg4 back as they were. */
/* The first active map object (D_8019F308[], skipping arg0) whose box meets the arg2-wide, arg3-tall\n   one at arg1 (func_80012794); with an output arg4, the last such, a solid one (unk1C bit 13)\n   putting arg1 and arg4 back as they were. */
s32 func_800733D8(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4) {
    MapObj * __ptr32 *list;
    MapObj *p;
    MapObj *best;
    SVECTOR pos;
    SVECTOR out;
    s32 i;

    best = NULL;
    list = (MapObj * __ptr32 *)D_8019F308;
    pos = *(SVECTOR *)arg1;
    i = (s16)D_8019F508;
    if (arg4 != 0) {
        out = *(SVECTOR *)arg4;
    }
    while (--i != -1) {
        p = *list++;
        if ((s32)p == (s32)arg0) {
            continue;
        }
        if (func_80012794(arg1, arg2, arg3, arg4, (Sub8004DE88 *)p, p->unk1E, p->unk20) == 0) {
            continue;
        }
        if (arg4 == 0) {
            return (s32)p;
        }
        if (p->unk1C & 0x2000) {
            *(SVECTOR *)arg1 = pos;
            *(SVECTOR *)arg4 = out;
        } else {
            pos = *(SVECTOR *)arg1;
            out = *(SVECTOR *)arg4;
        }
        best = p;
    }
    return (s32)best;
}

s32 func_80073598(s32 arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3) {
    Obj80073598 * __ptr32 *list;
    Obj80073598 *p;
    s32 i;

    list = D_8019F308;
    i = (s16)D_8019F508;
    for (i--; i != -1; i--) {
        p = *list++;
        if ((s32)p != arg0 && func_80012E5C(arg1, arg2, arg3, &p->unk0, p->unk1E, p->unk20) != 0) {
            return (s32)p;
        }
    }
    return 0;
}

/* Takes a block of size bytes plus an 8-byte header (cleared) from the bump allocator at D_801E8B68. */
u32 *func_80073674(s32 size) {
    u8 unused[0x28]; /* retail keeps a 0x28-byte frame it never touches */
    void * __ptr32 *pp = &D_801E8B68;
    u32 *p = *pp;

    *pp = (u8 *)p + ((size + 0xB) & ~3);
    p[0] = 0;
    p[1] = 0;
    return p;
}

void func_800736AC(void) {
    Elem800736AC *p;
    s32 i;

    i = 0x200;
    p = D_80198B08;
    do {
        if (p->unk14 != NULL && p->unk14->unk0 != NULL) {
            p->unk14->unk0(p);
        }
        i--;
        p++;
    } while (i != 0);
}

/* Picks a unit's target: the nearest actor of another side within range (the player not while bit 10 of
   D_8019F524 is set), counting a second attacker on the same target against it. Sets the unit's link and returns
   four times the distance, or -1. */
s32 func_80073714(Actor *a, s32 range) {
    Actor *u = (Actor *)D_801A26B8;
    Actor *best = NULL;
    Actor *v;
    s32 i = 0x10;
    s32 bestDist = 0x2710;
    s32 bestScore = 0x7FFFFFFF;
    s32 side = a->unk36 & 7;
    s32 d;
    s32 dx;
    s32 dz;
    s32 n;
    s32 k;
    s32 j;
    s32 score;
    s32 ret;

    range >>= 2;
    do {
        if (u->rec != NULL && (u->unk36 & 7) != side && (u != (Actor *)D_801A26B8 || !(D_8019F524 & 0x400))) {
            dx = (u->unk8.vx - a->unk8.vx) >> 1;
            dz = (u->unk8.vz - a->unk8.vz) >> 1;
            d = SquareRoot0(dx * dx + dz * dz);
            if (d < range) {
                n = 0;
                k = 1;
                j = 0x10;
                v = (Actor *)D_801A26B8;
                do {
                    if (v->rec != NULL && (v->unk36 & 7) == side) {
                        n++;
                        if (v != a && v->link == u) {
                            k++;
                        }
                    }
                    v++;
                } while (--j != 0);
                if (n >= 2) {
                    score = (d * k) / n;
                } else {
                    score = d;
                }
                if (score < bestScore) {
                    bestScore = score;
                    bestDist = d;
                    best = u;
                }
            }
        }
        u++;
    } while (--i != 0);
    a->link = best;
    ret = -1;
    if (best != NULL) {
        ret = bestDist << 2;
    }
    return ret;
}

u16 func_80073904(void) {
    return func_8001628C();
}

s32 func_80073924(s32 arg0) {
    return (func_8001628C() & 0xFFFF) - (arg0 & 0xFFFF);
}

/* Clears every actor's handlers (think and the four after it). */
void func_80073958(void) {
    Actor *a = (Actor *)D_801A2828;
    s32 i = 15;

    do {
        a->think = NULL;
        a->unk50 = NULL;
        a->unk54 = NULL;
        a->unk58 = NULL;
        a->unk5C = NULL;
        a++;
    } while (--i != 0);
}

void func_8007398C(s32 arg0) {
    D_801A5DCC = arg0;
}

void func_8007399C(s32 arg0) {
    D_801A5DD0 = arg0;
}

/* Unpacks a list of size-prefixed records: nine words to each slot of D_8019F564, and any data beyond
   them to the load area (func_8002A480), the slot taking its start and its first two halves / 4. */
void func_800739AC(u32 *src) {
    typedef struct Slot {
        u16 unk0;
        u16 unk2;
        s32 unk4[9];
        s32 unk28;
    } Slot;
    Slot *e = (Slot *)D_8019F564;
    u16 i = *src++;
    s32 *cur;
    u8 *d;
    s32 n;
    s32 m;

    if (i-- != 0) {
        cur = (s32 *)(D_8019F564 + 0x6854);
        do {
            d = (u8 *)(src + 1);
            n = *src;
            src = (u32 *)((u8 *)src + (n + 4));
            m = n - 0x24;
            func_800154D8((u8 *)e->unk4, d, 9);
            if (m != 0) {
                func_8002A480(D_801A5DB8, d + 0x24, m);
                e->unk28 = *cur;
                e->unk0 = *(u16 *)(d + 0x28) >> 2;
                e->unk2 = *(u16 *)(d + 0x2A) >> 2;
                *cur += ((n - 0x21) >> 2) << 2;
            } else {
                e->unk28 = 0;
                e->unk0 = 0;
                e->unk2 = 0;
            }
            e++;
        } while (i-- != 0);
    }
}

/* Copies a size-prefixed data block onto the engine's block heap and points the slot at it. */
void func_80073AD8(BlockSlot *slot, s32 *src, s32 i) {
    s32 n = *src;
    EngGlobals *g;

    func_8002A480(D_801A5DB8, src + 1, n);
    g = (EngGlobals *)&D_801A5DB8;
    slot->data = (u16 *)g->heap;
    slot->unk0 = slot->data[2] >> 2;
    slot->unk2 = slot->data[3] >> 2;
    slot->unk4 = i;
    g->heap += (n + 3) >> 2;
}

/* Fills the 0x100 records of D_8019FAB8 from src, 20 halfwords each: unk0 cleared, unk2 a copy of
   the twelfth. */
void func_80073B74(u16 *src) {
    Elem80073B74 *r = D_8019FAB8;
    s32 i = 0x100;

    do {
        u16 *d;
        s32 j;

        r->unk0 = 0;
        d = r->unk4;
        j = 20;
        do {
            *d++ = *src++;
        } while (--j != 0);
        r->unk2 = r->unk4[11];
        r++;
    } while (--i != 0);
}

void func_80073BC8(void) {
    func_80015538(D_801A26B8, 0, 0x5C0);
    D_801A5DB8 = D_801A26B8;
    D_801A5DB8 = D_801A5DB8 + 0x5C0;
    D_801A5DC4 = 0;
    func_8007398C(0);
    D_801A5DC8 = 0;
    func_8007399C(0);
}

/* Whether an actor can be marked from pos: it is alive, of another side, seen this frame, not hidden by mask (half the
   time when it is), and within range. Fills out with it, its distance, its centre and its angles off the view (rotX, rotY),
   bit 1 of pos.pad when those are within the limits. */
s32 func_80073C2C(Actor *a, SVECTOR *pos, s16 rotY, s16 rotX, u16 mask, s32 side, s32 range, s16 lox, s16 hix, s16 loy, s16 hiy,
                  Marker *out) {
    SVECTOR ang;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d2;
    s16 k;

    if (a == NULL || a->rec == NULL || (a->unk36 & 7) == (side & 7)) {
        return 0;
    }
    k = a->unk10.pad;
    if (!(D_801A5DD8[k >> 5] & (1 << (k & 0x1F)))) {
        return 0;
    }
    if ((a->unk38 & mask) && rand() < 0x4000) {
        return 0;
    }
    out->pos.vx = a->unk8.vx;
    out->pos.vz = a->unk8.vz;
    out->pos.vy = a->unk8.vy - (a->motion.unk8 >> 1);
    dx = out->pos.vx - pos->vx;
    dy = out->pos.vy - pos->vy;
    dz = out->pos.vz - pos->vz;
    if (dx > range || dx < -range || dy > range || dy < -range || dz > range || dz < -range) {
        return 0;
    }
    d2 = dx * dx + dz * dz;
    if (d2 <= range * range) {
        out->target = a;
        out->val = SquareRoot0(d2 + dy * dy);
        out->pos.pad = 1;
        func_80014AE4(dx, dy, dz, &ang);
        ang.vx = (ang.vx - rotX) & 0xFFF;
        if (ang.vx >= 0x800) {
            ang.vx -= 0x1000;
        }
        if (ang.vx >= lox && ang.vx <= hix) {
            ang.vy = (ang.vy - rotY) & 0xFFF;
            if (ang.vy >= 0x800) {
                ang.vy -= 0x1000;
            }
            if (ang.vy >= loy && ang.vy <= hiy) {
                out->pos.pad |= 2;
            }
        }
        out->rel = ang;
        return 1;
    }
    return 0;
}

/* Fills markers with the actors of other sides around pos (none of mask's bits or 0x10 in their unk38,
   in the box and within range across): each one's target, distance, centre and angles off the view
   (rotX, rotY), bit 1 of pos.pad when those are within the limits. Returns how many. */
s32 func_80073F38(SVECTOR *pos, s16 rotY, s16 rotX, u16 mask, s32 side, s32 range, s16 lox, s16 hix, s16 loy, s16 hiy,
                  Marker *out) {
    SVECTOR ang;
    Actor *a;
    s32 i;
    s32 count;
    s32 r2;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 d2;

    a = (Actor *)D_801A26B8;
    i = 0x10;
    count = 0;
    mask |= 0x10;
    side &= 7;
    r2 = range * range;
    do {
        if (a->rec != NULL && (a->unk36 & 7) != side && !(a->unk38 & mask)) {
            s16 k = a->unk10.pad;

            if (D_801A5DD8[k >> 5] & (1 << (k & 0x1F))) {
                out->pos.vx = a->unk8.vx;
                out->pos.vz = a->unk8.vz;
                out->pos.vy = a->unk8.vy - (a->motion.unk8 >> 1);
                dx = out->pos.vx - pos->vx;
                dy = out->pos.vy - pos->vy;
                dz = out->pos.vz - pos->vz;
                if (dx <= range && dx >= -range && dy <= range && dy >= -range && dz <= range && dz >= -range) {
                    d2 = dx * dx + dz * dz;
                    if (d2 <= r2) {
                        out->target = a;
                        out->val = SquareRoot0(d2 + dy * dy);
                        out->pos.pad = 1;
                        func_80014AE4(dx, dy, dz, &ang);
                        ang.vx = (ang.vx - rotX) & 0xFFF;
                        if (ang.vx >= 0x800) {
                            ang.vx -= 0x1000;
                        }
                        if (ang.vx >= lox && ang.vx <= hix) {
                            ang.vy = (ang.vy - rotY) & 0xFFF;
                            if (ang.vy >= 0x800) {
                                ang.vy -= 0x1000;
                            }
                            if (ang.vy >= loy && ang.vy <= hiy) {
                                out->pos.pad |= 2;
                            }
                        }
                        out->rel = ang;
                        out++;
                        count++;
                    }
                }
            }
        }
        a++;
    } while (--i != 0);
    return count;
}

/* Where thing is: an actor's position (its unk8), a map object itself, else NULL. */
void *func_80074280(void *thing) {
    if ((s32 *)thing >= D_801A26B8 && (s32 *)thing <= &D_801A26B8[0x564]) {
        return (u8 *)thing + 8;
    }
    if ((Elem800736AC *)thing >= D_80198B08 && (Elem800736AC *)thing <= &D_80198B08[0x1FF]) {
        return thing;
    }
    return NULL;
}

/* A target's aim point into out: an occupied actor slot's position, raised by half its motion's
   unk8, or a map object's position; 0 when target is neither. */
s32 func_800742DC(void *target, SVECTOR *out) {
    if ((s32 *)target >= D_801A26B8 && (s32 *)target <= &D_801A26B8[0x564]) {
        if (((Actor *)target)->rec == NULL) {
            return 0;
        }
        *out = ((Actor *)target)->unk8;
        out->vy -= ((Actor *)target)->motion.unk8 >> 1;
        return 1;
    }
    if ((Elem800736AC *)target >= D_80198B08 && (Elem800736AC *)target <= &D_80198B08[0x1FF]) {
        *out = *(SVECTOR *)target;
        return 1;
    }
    return 0;
}

/* Ranks two contacts for func_80015440: by 16 * (2|dx| + 4|dy| + dist / 64), a quarter of that
   when flagged and half for the one whose obj is c; empty contacts go last. */
s32 func_800743A0(void *arg0, void *arg1, void *c) {
    Contact *a = arg0;
    Contact *b = arg1;
    s32 va;
    s32 vb;

    if (b->obj == NULL) {
        return -(a->obj != NULL);
    }
    if (a->obj == NULL) {
        return 1;
    }
    vb = (abs(b->dx) * 2 + abs(b->dy) * 4 + (b->dist >> 6)) << 4;
    if (b->flags & 2) {
        vb >>= 2;
    }
    if (b->obj == c) {
        vb >>= 1;
    }
    va = (abs(a->dx) * 2 + abs(a->dy) * 4 + (a->dist >> 6)) << 4;
    if (a->flags & 2) {
        va >>= 2;
    }
    if (a->obj == c) {
        va >>= 1;
    }
    return va - vb;
}

/* Ranks two contacts like func_800743A0, against the current target c: a contact with c's obj
   counts three quarters, and wins outright while c is still close (dist != 0). */
s32 func_8007449C(Contact *a, Contact *b, Contact *c) {
    s32 va;
    s32 vb;

    if (b->obj == NULL) {
        return -(a->obj != NULL);
    }
    if (a->obj == NULL) {
        return 1;
    }
    vb = (abs(b->dx) * 2 + abs(b->dy) * 4 + (b->dist >> 8)) << 4;
    if (b->flags & 2) {
        vb >>= 2;
    }
    if (b->obj == c->obj) {
        if (c->dist != 0) {
            return 1;
        }
        vb -= vb >> 2;
    }
    va = (abs(a->dx) * 2 + abs(a->dy) * 4 + (a->dist >> 6)) << 4;
    if (a->flags & 2) {
        va >>= 2;
    }
    if (a->obj == c->obj) {
        if (c->dist != 0) {
            return -1;
        }
        va -= va >> 2;
    }
    return va - vb;
}

#ifdef AC_NATIVE
s32 func_800745D0(Obj8007618C *arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, ...) {
    va_list ap;
    s32 idx[16];
    s32 i;
    va_start(ap, arg4);
    for (i = 0; i < arg4 && i < 16; i++) {
        idx[i] = va_arg(ap, s32);
    }
    va_end(ap);
    return func_80055A24(arg0->unk60, arg0->unk8.unk6 + 0x80, &arg0->unk8, &arg0->unk10, arg1, arg2, arg3, arg4, idx);
}
#else
void func_800745D0(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, volatile s32 arg4, s32 arg5) {
    func_80055A24(arg0->unk60, arg0->unk8.unk6 + 0x80, &arg0->unk8, &arg0->unk10, arg1, arg2, arg3, arg4, &arg5);
}
#endif

Elem80074728 *func_80074620(Elem80074728 *arg0, uptr arg1, s32 arg2, s32 arg3, uptr arg4) {
    Elem80074728 *p;
    Elem80074728 *q;
    Elem80074728 *found;
    s32 i;

    p = (Elem80074728 *)D_801A26B8;
    found = NULL;
    i = 0x10;
    q = p;
    do {
        if (arg0 != p && p->unk0 != 0 && !(q->unk32 & 4)
            && func_80012794(arg1, arg2, arg3, arg4, &p->unk8, q->unk6A, q->unk6C) != 0) {
            found = q;
            if (arg4 == 0) {
                return p;
            }
        }
        q++;
        p++;
    } while (--i != 0);
    return found;
}

s32 func_80074728(s32 arg0, uptr arg1, uptr arg2, Sub8004DE88 *arg3) {
    Elem80074728 *p;
    s32 i;

    p = (Elem80074728 *)D_801A26B8;
    for (i = 0x10; i != 0; i--) {
        if (p->unk0 != 0 && (s32)p != arg0 && !(p->unk32 & 4)
            && func_80012E5C(arg1, arg2, arg3, &p->unk8, p->unk6A, p->unk6C) != 0) {
            return (s32)p;
        }
        p++;
    }
    return 0;
}

/* func_80071014 for an actor: the nearest target off its side for a box its width (shifted down by
   D_801A5DC8) and height standing on pos; with dir, swept along dir * 4, and a hit point (a quarter
   of the target's unk14, rounded away from zero) goes back into dir. */
Target *func_80074800(Actor *a, SVECTOR *pos, SVECTOR *dir, s32 arg3) {
    SVECTOR box[2];
    SVECTOR v;
    SVECTOR hit;
    Target *t;
#ifdef AC_NATIVE
    SVECTOR in_dir = { 0, 0, 0, 0 };
    if (dir != NULL) {
        in_dir = *dir;
    }
#endif

    box[0].vx = pos->vx - (a->width >> D_801A5DC8);
    box[1].vx = pos->vx + (a->width >> D_801A5DC8);
    box[0].vz = pos->vz - (a->width >> D_801A5DC8);
    box[1].vz = pos->vz + (a->width >> D_801A5DC8);
    box[0].vy = pos->vy - a->height;
    box[1].vy = pos->vy;
    if (dir != NULL) {
        v.vx = dir->vx << 2;
        v.vy = dir->vy << 2;
        v.vz = dir->vz << 2;
        t = func_80070F30((uptr)box, (uptr)&v, &hit, arg3, a->side);
        if (t != NULL) {
            dir->vx = hit.vx >= 0 ? (u32)(hit.vx + 3) >> 2 : -((-hit.vx + 3) >> 2);
            dir->vy = hit.vy >= 0 ? (u32)(hit.vy + 3) >> 2 : -((-hit.vy + 3) >> 2);
            dir->vz = hit.vz >= 0 ? (u32)(hit.vz + 3) >> 2 : -((-hit.vz + 3) >> 2);
        }
    } else {
        t = func_80070F30((uptr)box, 0, NULL, arg3, a->side);
    }
#ifdef AC_NATIVE
    if (Host_DiagCollision() && s_coll_log_count < 40) {
        s32 slot = (s32)(a - (Actor *)D_801A26B8);
        int miss_down = (dir != NULL && in_dir.vy > 0 && t == NULL);
        int fell_far = (slot >= 0 && slot < 16 && s_actor_spawn_seen[slot] &&
                        ((s32)pos->vy - (s32)s_actor_spawn_y[slot] > 150));
        if (s_coll_log_count < 8 || miss_down || fell_far) {
            Host_Log("[coll] 74800 #%d slot=%d pos=(%d,%d,%d) box=(%d,%d,%d)..(%d,%d,%d) in=(%d,%d,%d) out=(%d,%d,%d) arg3=%d side=%u w=%u h=%u wsh=%d hit=%d\n",
                     s_coll_log_count, slot,
                     (int)pos->vx, (int)pos->vy, (int)pos->vz,
                     (int)box[0].vx, (int)box[0].vy, (int)box[0].vz,
                     (int)box[1].vx, (int)box[1].vy, (int)box[1].vz,
                     (int)in_dir.vx, (int)in_dir.vy, (int)in_dir.vz,
                     dir ? (int)dir->vx : 0, dir ? (int)dir->vy : 0, dir ? (int)dir->vz : 0,
                     (int)arg3, (unsigned)a->side, (unsigned)a->width, (unsigned)a->height,
                     (int)D_801A5DC8, t != NULL ? 1 : 0);
            if (t != NULL) {
                s32 t_area = t->unk4 ? (s32)((const Area *)t->unk4 - (const Area *)D_801D0B68) : -1;
                unsigned pflags = t->obj ? (unsigned)t->obj->flags : 0u;
                Host_Log("[coll] hit_detail t_area=%d t_d=(%d,%d,%d) t_u14=(%d,%d,%d) poly_flags=0x%X\n",
                         t_area,
                         (int)t->d.vx, (int)t->d.vy, (int)t->d.vz,
                         (int)t->unk14.vx, (int)t->unk14.vy, (int)t->unk14.vz,
                         pflags);
            } else if (miss_down) {
                const BoxObj *q = (const BoxObj *)Ac1_Scratchpad;
                const MaskScratch *ms = MSCRATCH;
                Host_Log("[coll] miss_detail mscratch_z0=0x%08X mscratch_w=%d last_area=%p last_tmd=%d groups=0x%08X lo=(%d,%d,%d) hi=(%d,%d,%d) alo=(%d,%d,%d) ahi=(%d,%d,%d) poly_hdr=0x%08X poly_n=(%d,%d,%d) poly_d=%d unkD0=%d side=(%d,%d,%d,%d)\n",
                         ms->z[0], (int)ms->w,
                         (void *)q->area, q->area ? (int)q->area->tmd : -1,
                         (unsigned)q->groups,
                         (int)q->lo.vx, (int)q->lo.vy, (int)q->lo.vz,
                         (int)q->hi.vx, (int)q->hi.vy, (int)q->hi.vz,
                         (int)q->alo.vx, (int)q->alo.vy, (int)q->alo.vz,
                         (int)q->ahi.vx, (int)q->ahi.vy, (int)q->ahi.vz,
                         (unsigned)q->poly.hdr,
                         (int)((s16)(q->poly.hdr >> 16)), (int)q->poly.unk4, (int)q->poly.unk6,
                         (int)q->poly.d, (int)q->unkD0,
                         (int)q->side[0], (int)q->side[1], (int)q->side[2], (int)q->side[3]);
            }
            s_coll_log_count++;
        }
    }
#endif
    return t;
}

/* (fork) func_80074CA0 for a step that is dropped whole: the same tries (targets, the ground with
   a solid map object's handler offered D_8008E518, other obstacles), and after six tries the actor
   stays at pos with no step. */
s32 func_800749A0(Obj8007618C *arg0, Sub8004DE88 *arg1, Sub8004DE88 *arg2, Sub8004DE88 *arg3) {
    Sub8004DE88 d;
    Sub8004DE88 probe;
    s32 res = 0;
    s32 n = 6;
    Target *t;
    MapObj *m;
    s32 r;
    Sub8004DE88 *pp = &probe;
    s32 *hit = &D_801A5DD0;

    do {
        d = *arg3;
        arg2->unk0 = arg1->unk0 + d.unk0;
        arg2->unk2 = arg1->unk2 + d.unk2;
        arg2->unk4 = arg1->unk4 + d.unk4;
        t = func_80074800((Actor *)arg0, (SVECTOR *)arg2, (SVECTOR *)arg3, 0);
        if (t == NULL) {
            probe.unk0 = arg1->unk0 + arg3->unk0;
            probe.unk2 = arg1->unk2 + arg3->unk2;
            probe.unk4 = arg1->unk4 + arg3->unk4;
            m = (MapObj *)func_800733D8(NULL, (uptr)pp, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8,
                                        (uptr)arg3);
            if (m != NULL) {
                if (m->unk1C & 0x2000) {
                    if (m->unk14 != NULL && ((AreaOps *)m->unk14)->offer != NULL) {
                        ((AreaOps *)m->unk14)->offer(m, D_8008E518, arg3, pp, D_8008E51A);
                    }
                } else {
                    res = (s32)m;
                }
            }
            r = (s32)func_80074620((Elem80074728 *)arg0, (uptr)&probe, ((Actor *)arg0)->motion.unk6,
                                   ((Actor *)arg0)->motion.unk8, (uptr)arg3);
            if (r != 0) {
                res = r;
            }
            if (m == NULL && r == 0) {
                return res;
            }
            if (D_801A5DCC == 1) {
                *(SVECTOR *)arg3 = D_80039C78;
                return res;
            }
            if (d.unk0 == arg3->unk0 && d.unk2 == arg3->unk2 && d.unk4 == arg3->unk4) {
                break;
            }
        } else {
            res = (s32)t;
            if (hit[0] != 0 && (u32)((((TargetObjK *)t->obj)->kind & 7) - 2) < 2) {
                hit[1] = (s32)t;
                if (((Actor *)arg0)->unk54 != NULL) {
                    ((Actor *)arg0)->unk54(arg0, 7);
                }
            }
        }
    } while (--n != 0);
    arg3->unk4 = 0;
    arg3->unk2 = 0;
    arg3->unk0 = 0;
    arg2->unk0 = arg1->unk0;
    arg2->unk2 = arg1->unk2;
    arg2->unk4 = arg1->unk4;
    return res;
}

s32 func_80074CA0(Actor *a, SVECTOR *pos, SVECTOR *out, SVECTOR *step) {
    SVECTOR d;
    SVECTOR probe;
    s32 res = 0;
    s32 n = 6;
    Target *t;
    MapObj *m;
    s32 r;
    SVECTOR *pp = &probe;
    s32 *hit = &D_801A5DD0;

    do {
        d = *step;
        out->vx = pos->vx + d.vx;
        out->vy = pos->vy + d.vy;
        out->vz = pos->vz + d.vz;
        t = func_80074800(a, out, step, 0);
        if (t == NULL) {
            probe.vx = pos->vx + step->vx;
            probe.vy = pos->vy + step->vy;
            probe.vz = pos->vz + step->vz;
            m = (MapObj *)func_800733D8(NULL, (uptr)pp, a->motion.unk6, a->motion.unk8, (uptr)step);
            if (m != NULL) {
                if (m->unk1C & 0x2000) {
                    if (m->unk14 != NULL && ((AreaOps *)m->unk14)->offer != NULL) {
                        ((AreaOps *)m->unk14)->offer(m, D_8008E520, step, pp, D_8008E522);
                    }
                } else {
                    res = (s32)m;
                }
            }
            r = (s32)func_80074620((Elem80074728 *)a, (uptr)&probe, a->motion.unk6, a->motion.unk8, (uptr)step);
            if (r != 0) {
                res = r;
            }
            if (m == NULL && r == 0) {
                return res;
            }
            if (D_801A5DCC == 1) {
                *step = D_80039C78;
                return res;
            }
            if (d.vx == step->vx && d.vy == step->vy && d.vz == step->vz) {
                break;
            }
        } else {
            res = (s32)t;
            if (hit[0] != 0 && (u32)((((TargetObjK *)t->obj)->kind & 7) - 2) < 2) {
                hit[1] = (s32)t;
                if (a->unk54 != NULL) {
                    a->unk54(a, 7);
                }
            }
        }
    } while (--n != 0);
    step->vz = 0;
    step->vx = 0;
    out->vx = pos->vx;
    out->vy = pos->vy + step->vy;
    out->vz = pos->vz;
    return res;
}

/* The first hit along the actor's way: func_80074800, then func_80074620 and func_800733D8 with
   its motion channel's unk6 / unk8; 0 when none. */
s32 func_80074FA4(Elem80074728 *arg0, uptr arg1) {
    s32 r;

    r = (s32)func_80074800((Actor *)arg0, (SVECTOR *)arg1, NULL, -1);
    if (r != 0) {
        return r;
    }
    r = (s32)func_80074620(arg0, arg1, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8, 0);
    if (r != 0) {
        return r;
    }
    r = func_800733D8(NULL, arg1, ((Actor *)arg0)->motion.unk6, ((Actor *)arg0)->motion.unk8, 0);
    if (r != 0) {
        return r;
    }
    return 0;
}

/* The lowest target in a box around the actor: its unk6 wide (halved while D_801A5DC8 is set),
   from its height above its feet to range below; a target above the actor's feet is clamped to
   them. */
Target *func_80075030(Actor *a, s32 range) {
    SVECTOR box[2];
    Target *r;

    box[0].vx = a->unk8.vx - (a->motion.unk6 >> D_801A5DC8);
    box[1].vx = a->unk8.vx + (a->motion.unk6 >> D_801A5DC8);
    box[0].vz = a->unk8.vz - (a->motion.unk6 >> D_801A5DC8);
    box[1].vz = a->unk8.vz + (a->motion.unk6 >> D_801A5DC8);
    box[0].vy = a->unk8.vy - a->height;
    box[1].vy = a->unk8.vy + range;
    r = (Target *)func_80071DC4((uptr)box, a->side);
    if (r != NULL) {
        if (r->d.vy < a->unk8.vy) {
            r->d.vy = a->unk8.vy;
        }
    }
    return r;
}

/* Lifts arg1 by half its level length and moves the actor along it (func_800749A0); coming down short
   (x or z under half of what was asked), it retries along the level part and reports the result to
   unk54 with code 5. */
void func_80075108(Obj8007618C *arg0, Sub8004DE88 *arg1) {
    Sub8004DE88 want;
    Sub8004DE88 hit;
    s32 r;

    arg1->unk2 += SquareRoot0(arg1->unk0 * arg1->unk0 + arg1->unk4 * arg1->unk4) >> 1;
    want = *arg1;
    func_800749A0(arg0, &arg0->unk8, &hit, arg1);
    if (arg1->unk2 <= 0) {
        if (abs(arg1->unk0) < abs(want.unk0) >> 1 || abs(arg1->unk4) < abs(want.unk4) >> 1) {
            *arg1 = want;
            arg1->unk2 = 0;
            r = func_800749A0(arg0, &arg0->unk8, &hit, arg1);
            if (arg0->unk54 != NULL) {
                arg0->unk54(arg0, 5, r);
            }
        }
    }
}

extern u8 D_80041214;
extern u8 D_80041215;

s32 func_80075280(Obj80075280 *p) {
    s32 v = p->val;

    switch (p->flags & 0x30) {
    case 0x10:
        v = (v * D_80041214) >> 6;
        break;
    case 0x20:
        v = (v * D_80041215) >> 6;
        break;
    }
    return (v * 2) / 3;
}

/* The damage a hit of this kind does to a non-player actor: kind 0x20 is scaled by the actor's
   armour nibble (bits 8-11 of arg0, signed: (8 - k) / 8, plus one). */
s32 func_800752F4(u16 arg0, Obj80075280 *arg1) {
    s32 r = arg1->val;

    if ((arg1->flags & 0x30) == 0x20) {
        s32 k;

        if (r == 0) {
            return 0;
        }
        k = (arg0 & 0xF00) >> 8;
        if (k >= 8) {
            k -= 16;
        }
        r = ((r * (8 - k)) >> 3) + 1;
    }
    return r;
}

void func_80075350(Obj8007618C *arg0, Obj80075280 *arg1, uptr arg2, uptr arg3) {
    s32 sub;
    s32 rem;

    if (arg0 == (Obj8007618C *)D_801A26B8) {
        sub = func_80075280(arg1) * 2;
    } else {
        sub = func_800752F4(arg0->unk0->unk14, arg1);
    }
    rem = arg0->unk160 - sub;
    if (rem < 0) {
        arg0->unk160 = 0;
    } else {
        arg0->unk160 = rem;
    }
    if (arg0->unk5C != NULL) {
        arg0->unk5C(arg0, arg1, arg2, arg3, sub);
    }
}

void func_80075418(Obj8007618C *arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 val;

    val = arg0->unk40;
    if (val == 0xFF) {
        val = arg3;
    }
    if (*arg1 & 8) {
        arg2 >>= 3;
    }
    if (arg2 != 0) {
        if (arg4 == -1) {
            if (arg3 < 0x100) {
                val -= (((arg2 * (0x100 - arg3)) >> 8) + 7) >> 3;
            }
        } else {
            val -= (arg2 * 16) / ((arg0->unk162 * arg4) >> 8);
        }
    }
    if (val <= 0) {
        arg0->unk40 = 0;
    } else if (val >= 0xFE) {
        arg0->unk40 = 0xFE;
    } else {
        arg0->unk40 = val;
    }
}

/* (fork) An actor's burst as it is destroyed, by spec s: at the end of its countdown (unk40 = 0) a
   burst at its middle (a growth effect if the spec has one, sparks, a settle mark and a sound) and,
   when its feet are within reach of the ground level (unk2E), debris there; it returns 1. Before
   that, every other frame a small spark somewhere on its body (with a sound every fourth); it counts
   down and returns 0. */
s32 func_800754D0(Actor *a, BurstSpec *s) {
    SVECTOR v;
    SVECTOR w;

    if (a->unk40 == 0) {
        v.vx = a->unk8.vx;
        v.vy = a->unk8.vy - (a->motion.unk8 >> 1);
        v.vz = a->unk8.vz;
        if (s->growScale != 0) {
            func_80086AD8(0, (uptr)&v, s->growArg, s->growRow, s->growScale);
        }
        func_800869F0(0, &v, a->motion.unk6 << 1, s->n, &s->spark.spec);
        func_800873F8((s32)a, (Sub8004DE88 *)&v, s->settle[0], s->settle[1], s->settle[2], 0);
        func_8004CC30(s->snd, NULL, (Sub8004DE88 *)&v, s->sndArg, 0x4E20, 0x4650, s->sndPan);
        if (a->unk2E <= a->unk8.vy && a->unk8.vy - a->height <= a->unk2E) {
            v.vy = a->unk2E;
            func_80086DDC(0, &v, a->motion.unk6, s->n, 0x28, s->spark.b.size, s->spark.b.size << 2,
                          s->spark.b.size >> 1, s->spark.b.size << 1, 0x40);
        }
        return 1;
    }
    if (!(a->unk40 & 1)) {
        w.vx = a->unk8.vx + func_80014D78(a->motion.unk6 << 1) - a->motion.unk6;
        w.vz = a->unk8.vz + func_80014D78(a->motion.unk6 << 1) - a->motion.unk6;
        w.vy = a->unk8.vy - func_80014D78(a->motion.unk8);
        func_80086854(0, (void *)&w, &s->spark2);
        func_800873F8((s32)a, (Sub8004DE88 *)&w, s->settle2[0], s->settle2[1], s->settle2[2], 1);
        if (!(a->unk40 & 3)) {
            func_8004CC30(s->snd2, NULL, (Sub8004DE88 *)&w, s->snd2Arg, 0x3E80, 0x4650, s->snd2Pan);
        }
    }
    a->unk40--;
    return 0;
}

s32 func_80075750(Obj80075750 *arg0, s32 arg1) {
    s32 v;

    v = (arg1 * 50) / arg0->unk164;
    if (v <= 0) {
        v = 1;
    } else if (v >= 0x1F) {
        v = 0x1E;
    }
    return v;
}

s32 func_80075798(Actor *a, u8 *spec, SVECTOR *dir, SVECTOR *target, s32 speed, SVECTOR *out) {
    SVECTOR n2;
    SVECTOR d;
    SVECTOR n1;
    s32 s;
    s32 ang;
    s32 ret;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 lim;
    s32 limy;

    s = ((speed << 3) * spec[4]) >> 12;
    d.vx = a->unk8.vx - target->vx;
    d.vy = 0;
    d.vz = a->unk8.vz - target->vz;
    VectorNormalSS(&d, &n1);
    VectorNormalSS(dir, &n2);
    n2.vz += n1.vz >> 4;
    n2.vx += n1.vx >> 4;
    ang = ratan2(n2.vz, n2.vx);
    ret = 0x800 - (a->unk10.vy - ang);
    n2.vx = (n2.vx * s) >> 13;
    n2.vy = (n2.vy * s) >> 12;
    n2.vz = (n2.vz * s) >> 13;
    lim = a->width;
    dx = n2.vx + a->unk8.vx - a->prev.vx;
    if (dx > 0) {
        if (dx > lim) {
            dx = lim;
        }
    } else if (dx < -lim) {
        dx = -lim;
    }
    dz = n2.vz + a->unk8.vz - a->prev.vz;
    if (dz > 0) {
        if (dz > lim) {
            dz = lim;
        }
    } else if (dz < -lim) {
        dz = -lim;
    }
    dy = n2.vy + a->unk8.vy - a->prev.vy;
    limy = a->height >> 1;
    if (dy > 0) {
        if (dy > limy) {
            dy = limy;
        }
    } else {
        limy = -limy;
        if (dy < limy) {
            dy = limy;
        }
    }
    out->vx = dx;
    out->vy = dy;
    out->vz = dz;
    return ret;
}

void func_800759A4(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 0;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_800759DC(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 1;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80075A18(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 2;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80075A54(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 3;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80075A90(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 4;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80075ACC(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 5;
    o->goalLink = o->link;
    o->goalPos = *pos;
}

void func_80075B08(Actor *o, s32 mode, SVECTOR *pos) {
    o->mode = mode;
    o->goal = 6;
    o->goalPos = *pos;
}

void func_80075B3C(Obj8007618C *arg0) {
    s32 unused[2];

    if (arg0->unkCC.unk0 > 0) {
        if (arg0->unkCC.unk0 > 0x100) {
            arg0->unkCC.unk0 -= 0x100;
        } else {
            arg0->unkCC.unk0 = 0;
        }
    } else if (arg0->unkCC.unk0 < -0x100) {
        arg0->unkCC.unk0 += 0x100;
    } else {
        arg0->unkCC.unk0 = 0;
    }
    if (arg0->unkCC.unk4 > 0) {
        if (arg0->unkCC.unk4 > 0x100) {
            arg0->unkCC.unk4 -= 0x100;
        } else {
            arg0->unkCC.unk4 = 0;
        }
    } else if (arg0->unkCC.unk4 < -0x100) {
        arg0->unkCC.unk4 += 0x100;
    } else {
        arg0->unkCC.unk4 = 0;
    }
}

/* (fork) The vector from the actor to what it aims at (see aim; func_80075EB4 is its heading): for
   aims 0-3 its aim actor's position plus aimPos, as is, reversed, or turned a quarter or three
   quarters (func_8001380C); for 4 and 5 that point, or its reverse, across, with aimPos's height
   (clamped to 16 bits); for 6 aimPos itself the same way. Zero when the aim actor is gone. */
void func_80075BC0(Actor *a, SVECTOR *out) {
    SVECTOR d;
    Actor *t;
    s32 y;

    if (a->aim < 4) {
        t = a->aimLink;
        if (t != NULL && t->rec != NULL) {
            d.vx = t->unk8.vx + a->aimPos.vx - a->unk8.vx;
            d.vy = t->unk8.vy + a->aimPos.vy - a->unk8.vy;
            d.vz = t->unk8.vz + a->aimPos.vz - a->unk8.vz;
            switch (a->aim) {
            case 0:
                *out = d;
                return;
            case 1:
                out->vx = -d.vx;
                out->vy = -d.vy;
                out->vz = -d.vz;
                return;
            case 2:
                func_8001380C(&d, out, 1);
                return;
            case 3:
                func_8001380C(&d, out, 3);
                return;
            }
        }
    } else if (a->aim < 6) {
        switch (a->aim) {
        case 4:
            t = a->aimLink;
            if (t != NULL && t->rec != NULL) {
                out->vx = t->unk8.vx + a->aimPos.vx - a->unk8.vx;
                out->vz = t->unk8.vz + a->aimPos.vz - a->unk8.vz;
                y = a->aimPos.vy - a->unk8.vy;
                if (y > 0x7FFF) {
                    out->vy = 0x7FFF;
                } else if (y < -0x8000) {
                    out->vy = -0x8000;
                } else {
                    out->vy = y;
                }
                return;
            }
            break;
        case 5:
            t = a->aimLink;
            if (t != NULL && t->rec != NULL) {
                out->vx = a->unk8.vx - (t->unk8.vx + a->aimPos.vx);
                out->vz = a->unk8.vz - (t->unk8.vz + a->aimPos.vz);
                y = a->aimPos.vy - a->unk8.vy;
                if (y > 0x7FFF) {
                    out->vy = 0x7FFF;
                } else if (y < -0x8000) {
                    out->vy = -0x8000;
                } else {
                    out->vy = y;
                }
                return;
            }
            break;
        }
    } else if (a->aim == 6) {
        out->vx = a->aimPos.vx - a->unk8.vx;
        out->vz = a->aimPos.vz - a->unk8.vz;
        y = a->aimPos.vy - a->unk8.vy;
        if (y > 0x7FFF) {
            out->vy = 0x7FFF;
        } else if (y < -0x8000) {
            out->vy = -0x8000;
        } else {
            out->vy = y;
        }
        return;
    }
    *out = D_80039C78;
}

/* The heading the actor wants (see aim); nothing is returned when its aim actor is gone. */
s32 func_80075EB4(Actor *a) {
    s32 r;

    if (a->aim < 6) {
        Actor *t = a->aimLink;

        if (t == NULL || t->rec == NULL) {
#ifdef AC_NATIVE
            return 0;
#else
            return;
#endif
        }
        r = -ratan2(t->unk8.vx + a->aimPos.vx - a->unk8.vx, t->unk8.vz + a->aimPos.vz - a->unk8.vz);
        switch (a->aim) {
        case 1:
        case 5:
            r += 0x800;
            break;
        case 2:
            r += 0x400;
            break;
        case 3:
            r += 0xC00;
            break;
        }
    } else if (a->aim == 6) {
        r = -ratan2(a->aimPos.vx - a->unk8.vx, a->aimPos.vz - a->unk8.vz);
    }
    return r;
}

/* Runs func_80075EB4 on the actor and turns its heading by the result; returns that result. */
s32 func_80075FC0(Obj8007618C *arg0) {
    Actor *a = (Actor *)arg0;
    s32 r = func_80075EB4(arg0);

    a->unk10.vy = func_800132CC(a->unk10.vy, (s16)r, a->def->unk8);
    return r;
}

void func_80076014(Obj8007618C *arg0) {
    func_8004EC4C(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80076078(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_800760DC(Obj8007618C *arg0) {
    func_80075FC0(arg0);
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80076134(Obj8007618C *arg0) {
    if (func_8004F0D4(&arg0->unk64, &arg0->unk8, &arg0->unk10) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_8007618C(Obj8007618C *arg0) {
    func_80075FC0(arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_800761E4(Obj8007618C *arg0) {
    func_80075FC0(arg0);
    func_80075B3C(arg0);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80076244(Obj8007618C *arg0) {
    func_80075FC0(arg0);
    func_8004EC4C(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_800762AC(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 > 0x40) {
        arg0->unkCC.unk0 = 0x40;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_80076350(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk0 < -0x40) {
        arg0->unkCC.unk0 = -0x40;
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_800763F4(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
    if (arg0->unkCC.unk2 >= 0) {
        if (arg0->unkCC.unk0 > arg0->unkCC.unk4) {
            arg0->unkCC.unk0 = arg0->unkCC.unk4;
        }
    } else {
        if (arg0->unkCC.unk0 < arg0->unkCC.unk4) {
            arg0->unkCC.unk0 = arg0->unkCC.unk4;
        }
    }
    arg0->unk10.unk2 += arg0->unkCC.unk0;
}

void func_800764C4(Obj8007618C *arg0) {
    func_80075FC0(arg0);

    if (arg0->unkCC.unk6 == 0) {
        arg0->unk36 &= 0xFFEF;
    } else {
        arg0->unkCC.unk6--;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80076548(Obj8007618C *arg0, s32 arg1, s32 arg2) {
    arg0->unk3D = arg1;
    arg0->unk4C = arg2;
    arg0->unkDC = arg0->unkEC;
}

void func_80076578(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    arg0->unk64.unk30.unk0 = 0;
    arg0->unk64.unk28.unk0 = 0;
    arg0->unk64.unk20.unk0 = 0;
    func_80076548(arg0, 0, arg3);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0);
    arg0->unk64.unk2 = 2;
}

void func_800765E8(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    arg0->unk64.unk30.unk0 = 0;
    arg0->unk64.unk28.unk0 = 0;
    arg0->unk64.unk20.unk0 = 0;
    func_80076548(arg0, 1, arg3);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0);
    arg0->unk64.unk2 = 2;
}

/* Motion mode 0x200 with a velocity (0, arg4, arg5) in unkCC. */
void func_80076658(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    func_80076548(arg0, arg3, arg6);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0x200);
    ((Actor *)arg0)->unkCC[0] = 0;
    ((Actor *)arg0)->unkCC[1] = arg4;
    ((Actor *)arg0)->unkCC[2] = arg5;
    arg0->unk64.unk2 = 2;
}

void func_800766E0(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;
    s32 temp;

    if (arg0->unk3D != 0x10) {
        arg0->unk1C = 0;
        arg0->unk1A = 0;
        arg0->unk18 = 0;
    }
    func_80076548(arg0, 0x10, arg6);
    if (arg3 != 0) {
        func_8004EA98(&arg0->unk64, arg1, arg2, 0);
    } else {
        func_8004E98C(&arg0->unk64, arg1, arg2, 0);
        func_8004EA3C(&arg0->unk64, arg4, arg5);
    }
    temp = func_8004E22C(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20);
#ifdef AC_NATIVE
    if (arg0 == (Obj8007618C *)D_801A26B8 && arg1 >= 1 && arg1 <= 0x13) {
        s32 fwd = 0, left = 0, mag;
        int is_analog = 0;
        mag = Ac1_MoveVector(0, (u16)gPlayer.unk8, &fwd, &left, &is_analog);
        if (is_analog && mag > 0) {
            s32 len = SquareRoot0(sp18.unk0 * sp18.unk0 + sp18.unk4 * sp18.unk4);
            if (len > 0) {
                s32 scaled_len = (len * mag + 2048) >> 12;
                SVECTOR dir;
                if (scaled_len == 0) {
                    scaled_len = 1;
                }
                func_80014728(arg0->unk10.unk2 + ratan2(left, fwd), (void *)&dir);
                sp18.unk0 = (s16)((dir.vx * scaled_len) >> 12);
                sp18.unk4 = (s16)((dir.vz * scaled_len) >> 12);
            }
        }
    }
#endif
    func_80075108(arg0, &sp18);
    func_8004DEAC(&arg0->unk64, temp, &sp18, &sp20);
}

/* (fork) Enters motion mode 0x10 (func_80076548; a fresh entry clears unk18) with clip arg1: through
   func_8004EA98 when arg3 is set, else func_8004E98C and func_8004EA3C (arg4, arg5). It then steps
   along the clip's motion (func_8004E22C), lifted by half its horizontal length (func_800749A0). A
   level landing step (|vy| <= 2) is taken only if the box ahead of it (as in func_80076F60) meets a
   target on its side, and then the actor's tick hears of it (unk54, event 5) only when the step lost
   half of either horizontal part; otherwise it stops (D_80039C78) and its tick hears of it too. */
void func_800767D8(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    SVECTOR v;
    SVECTOR x;
    SVECTOR w;
    SVECTOR u;
    SVECTOR box[2];
    s32 n;
    s32 r;

    if (a->unk3D != 0x10) {
        a->unk18.vx = a->unk18.vy = a->unk18.vz = 0;
    }
    func_80076548((void *)a, 0x10, arg6);
    if (arg3 != 0) {
        func_8004EA98((Sub8007618C *)&a->motion, arg1, arg2, 0);
    } else {
        func_8004E98C((Sub8007618C *)&a->motion, arg1, arg2, 0);
        func_8004EA3C((Sub8007618C *)&a->motion, arg4, arg5);
    }
    n = func_8004E22C((Sub8007618C *)&a->motion, (void *)&a->unk10, (void *)&a->unk10, (void *)&v, (void *)&w);
    x = v;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&v);
    if ((u16)(v.vy + 2) < 5) {
        func_80014338(&v, a->motion.unk6, &box[0]);
        box[1].vx = box[0].vx += a->unk8.vx;
        box[0].vy += a->unk8.vy;
        box[1].vy = box[0].vy + 0x40;
        box[0].vy -= a->motion.unk8;
        box[1].vz = box[0].vz += a->unk8.vz;
        if (func_80071DC4((uptr)box, a->side) != 0) {
            func_8004DEAC((Sub8007618C *)&a->motion, n, (void *)&v, (void *)&w);
            if (ABS(v.vx) < ABS(x.vx) >> 1 || ABS(v.vz) < ABS(x.vz) >> 1) {
                goto tick;
            }
            return;
        }
    }
    func_8004DEAC((Sub8007618C *)&a->motion, n, (Sub8004DE88 *)&D_80039C78, (void *)&w);
tick:
    if (a->unk54 != NULL) {
        a->unk54(a, 5, r);
    }
}

void func_80076A84(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;
    Sub8004DE88 sp28;
    s32 temp;
    s32 result;

    if (arg0->unk3D != 0x10) {
        arg0->unk1C = 0;
        arg0->unk1A = 0;
        arg0->unk18 = 0;
    }
    func_80076548(arg0, 0x10, arg5);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0);
    func_8004EA3C(&arg0->unk64, arg3, arg4);
    temp = func_8004E22C(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20);
    result = func_800749A0(arg0, &arg0->unk8, &sp28, &sp18);
    func_8004DEAC(&arg0->unk64, temp, &sp18, &sp20);
    if (result != 0) {
        if (arg0->unk54 != NULL) {
            arg0->unk54(arg0, 5, result);
        }
    }
}

void func_80076B94(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    Sub8004DE88 sp18;
    Sub8004DE88 sp20;

    if (arg0->unk3D != 0x10) {
        arg0->unk1C = 0;
        arg0->unk1A = 0;
        arg0->unk18 = 0;
    }
    func_80076548(arg0, 0x10, arg3);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0);
    func_8004DEAC(&arg0->unk64, func_8004E22C(&arg0->unk64, &arg0->unk10, &arg0->unk10, &sp18, &sp20), &sp18, &sp20);
}

/* Enters motion mode 0x11 (like upstream's func_800766E0 for 0x10): unk18 takes unk10 if the
   actor was in another mode, then the channel is set and run once. */
void func_80076C48(Actor *a, s32 mode, s32 step, s32 arg3) {
    SVECTOR v0;
    SVECTOR v1;
    s32 r;

    if (a->unk3D != 0x11) {
        a->unk18 = a->unk10;
    }
    func_80076548((void *)a, 0x11, arg3);
    func_8004E98C((void *)&a->motion, mode, step, 0);
    r = func_8004E22C((void *)&a->motion, (void *)&a->unk18, (void *)&a->unk10, (void *)&v0, (void *)&v1);
    func_80075108((void *)a, (void *)&v0);
    func_8004DEAC((void *)&a->motion, r, (void *)&v0, (void *)&v1);
}

void func_80076D20(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3) {
    if (arg0->unk3D != 0x12) {
        func_8004DE88(&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 6;
        arg0->unkCC.unk4 <<= 6;
    }
    if ((u16)(arg0->unkCC.unk0 + 1) < 3) {
        arg0->unkCC.unk0 = 0;
    } else {
        arg0->unkCC.unk0 -= arg0->unkCC.unk0 >> 1;
    }
    if ((u16)(arg0->unkCC.unk4 + 1) < 3) {
        arg0->unkCC.unk4 = 0;
    } else {
        arg0->unkCC.unk4 -= arg0->unkCC.unk4 >> 1;
    }
    func_80076548(arg0, 0x13, arg3);
    func_8004E98C(&arg0->unk64, arg1, arg2, 0);
}

/* Enters motion mode 0x13 through func_80076D20, launching like func_8007A218; when func_800749A0
   reports a hit the velocity becomes the launch vector over its length. */
void func_80076E20(Actor *a, s32 arg1, s32 arg2, s32 arg3) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    func_80076D20((void *)a, arg1, arg2, arg3);
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        a->unkCC[0] = (w.vx << 6) / r;
        a->unkCC[1] = (w.vy << 6) / r;
        a->unkCC[2] = (w.vz << 6) / r;
    }
    func_8004DFF8(&a->motion, r, &w);
}

/* Enters a motion through func_80076D20, launching like func_80076E20; a level landing step
   (|vy| <= 2) is taken only if the box ahead of it, its width out (func_80014338) and from its height
   to 64 below its feet, meets a target on its side (func_80071DC4): the velocity is then the launch
   vector over its length; otherwise it stops (D_80039C78) and motion 2 runs. */
void func_80076F60(Actor *a, s32 arg1, s32 arg2, s32 arg3) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    SVECTOR box[2];
    s32 r;

    func_80076D20((void *)a, arg1, arg2, arg3);
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w);
    if ((u16)(w.vy + 2) < 5) {
        func_80014338(&w, a->motion.unk6, &box[0]);
        box[1].vx = box[0].vx += a->unk8.vx;
        box[0].vy += a->unk8.vy;
        box[1].vy = box[0].vy + 0x40;
        box[0].vy -= a->motion.unk8;
        box[1].vz = box[0].vz += a->unk8.vz;
        if (func_80071DC4((uptr)box, a->side) != 0) {
            a->unkCC[0] = (w.vx << 6) / r;
            a->unkCC[1] = (w.vy << 6) / r;
            a->unkCC[2] = (w.vz << 6) / r;
            func_8004DFF8(&a->motion, r, &w);
            return;
        }
    }
    *(SVECTOR *)a->unkCC = D_80039C78;
    func_8004DFF8(&a->motion, 2, &D_80039C78);
}

/* Enters motion mode 0x12 (func_80076548; a fresh entry stops the actor: D_80039C78), with clip
   arg1 (func_8004E98C) or, for -1, just its value, then launches along vel like func_80076E20:
   when func_800749A0 reports a hit, vel becomes the launch vector over its length. */
void func_80077170(Actor *a, s32 arg1, s32 arg2, SVECTOR *vel, s32 arg4) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    if (a->unk3D != 0x12) {
        *(SVECTOR *)a->unkCC = D_80039C78;
    }
    func_80076548((void *)a, 0x12, arg4);
    if (arg1 != -1) {
        func_8004E98C((Sub8007618C *)&a->motion, arg1, arg2, 0);
    } else {
        a->motion.val = arg2;
    }
    v.vx = vel->vx >> 6;
    v.vy = vel->vy >> 6;
    v.vz = vel->vz >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        vel->vx = (w.vx << 6) / r;
        vel->vy = (w.vy << 6) / r;
        vel->vz = (w.vz << 6) / r;
    }
    func_8004DFF8(&a->motion, r, &w);
}

/* (fork) Enters motion mode 0xB0 with tick arg5 (func_80076548) and clip arg1 (func_8004E98C) or,
   for -1, just its value, then launches along vel like func_80077170 but lower (lifted by a quarter
   of its horizontal length, three quarters of the actor's size): a first hit along the way
   (func_80074800) takes the launch vector, levelled when it would rise; when func_800749A0 reports
   a hit, vel's vertical part, and each horizontal one the hit changed by 7 or more, become the
   launch vector over its length. */
void func_8007732C(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)()) {
    SVECTOR v;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_80076548(arg0, 0xB0, (s32)arg5);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    v.vx = arg4->unk0 >> 6;
    v.vz = arg4->unk4 >> 6;
    v.vy = SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 2;
    r = func_8004E06C(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    p.vx = ((Actor *)arg0)->unk8.vx + w.vx;
    p.vy = ((Actor *)arg0)->unk8.vy + w.vy;
    p.vz = ((Actor *)arg0)->unk8.vz + w.vz;
    if (func_80074800((Actor *)arg0, &p, &v, 0) != NULL) {
        if (v.vy <= 0) {
            w.vy = 0;
        }
        v = w;
    }
    if (func_800749A0(arg0, &arg0->unk8, (Sub8004DE88 *)&u, (Sub8004DE88 *)&w) != 0) {
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        arg4->unk2 = (w.vy << 6) / r;
    }
    func_8004DFF8(&((Actor *)arg0)->motion, r, &w);
}

/* (fork) Enters motion mode 0xC0 (a fall) with tick arg5 and clip arg1 or, for -1, just its value,
   and launches along vel like func_8007732C (a vertical drop below 0xC81 counts as a scan, setting
   D_801A5DC8 for the time). When its step meets something (func_80074CA0) and the fall was nearly
   stopped, a footing just above it (func_80074FA4) lands it: motion 0x60, or 0x61 from 0x1181 on,
   and its tick hears event 4. Each horizontal part of vel the hit changed by 7 or more, and a fall
   it slowed, become the launch vector over its length. */
void func_800775B8(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4, void (*arg5)()) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_80076548(arg0, 0xC0, (s32)arg5);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    if (arg4->unk0 == 0 && arg4->unk4 == 0 && (u16)arg4->unk2 < 0xC81) {
        D_801A5DC8 = 1;
    }
    v.vx = arg4->unk0 >> 6;
    v.vy = arg4->unk2 >> 6;
    v.vz = arg4->unk4 >> 6;
    r = func_8004E06C(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    if (func_80074CA0(arg0, &arg0->unk8, &u, &w) != 0) {
        if (ABS(w.vy) < (ABS(arg4->unk2) >> 7) + (ABS(arg4->unk2) >> 8)) {
            p.vx = arg0->unk8.unk0;
            p.vz = arg0->unk8.unk4;
            p.vy = arg0->unk8.unk2 + 0x32;
            if (func_80074FA4((Elem80074728 *)arg0, (uptr)&p) != 0) {
                if (arg4->unk2 >= 0x1181) {
                    arg0->unk3C = 0x61;
                } else {
                    arg0->unk3C = 0x60;
                }
                arg0->unk36 |= 0x10;
                if (((Actor *)arg0)->unk54 != NULL) {
                    ((Actor *)arg0)->unk54(arg0, 4);
                }
            }
        }
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        if (v.vy < 0 && v.vy < w.vy) {
            arg4->unk2 = (w.vy << 6) / r;
        }
    }
    D_801A5DC8 = 0;
    func_8004DFF8(&((Actor *)arg0)->motion, r, &w);
}

void func_800778B8(Obj8007618C *arg0, s32 arg1, s32 arg2, Sub8004DE88 *arg3, s32 arg4, void (*arg5)()) {
    func_800775B8(arg0, arg1, 0, arg2, arg3, arg5);
    if (arg4 >= 0) {
        ((Actor *)arg0)->timer = arg4;
    }
}

void func_8007790C(Actor *a, s32 mode, s32 arg2, s32 arg3, SVECTOR *vel, s32 t, s32 arg6) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 len;
    s32 n;
    s32 c;
    s32 r;
    s32 f;

    *(SVECTOR *)a->unkCC = *vel;
    a->unkCC[1] = 0;
    n = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
    if (n != 0) {
        len = n;
        f = n < 0x80;
        n -= 0x80;
        if (f) {
            n = 0;
        }
        a->unkCC[0] = a->unkCC[0] * n / len;
        a->unkCC[2] = a->unkCC[2] * n / len;
        n = 0;
    }
    func_80076548((void *)a, 0x80, arg6);
    func_8004E98C((void *)&a->motion, mode, arg2, arg3);
    if (t != -1) {
        c = func_8004ED1C((void *)&a->motion);
        if (c < t) {
            t = c;
        }
        a->timer = t;
    }
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    if (func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w) != 0) {
        a->unkCC[0] = (w.vx << 6) / r;
        a->unkCC[1] = (w.vy << 6) / r;
        a->unkCC[2] = (w.vz << 6) / r;
    }
    func_8004DFF8(&a->motion, r, &w);
}

/* Fires a scripted volley of n shots, each from one ShotSpec s (a table's row): the variable
   arguments give each shot's part indices and, for the 0x800 kind, its offsets and target. It aims along
   its part or, with flag 0x8000 or no model, along the motion's angles, then fires by the spec's
   family and kind. rec is the shot's hit record, from arg1 to arg3.
   Retail's own bug: `if (snd != 0xFF) snd = s->snd;` reads snd before anything has set it, so the first shot of a
   volley tests whatever was in its register, as retail does. */
void func_80077B78(Actor *a, s32 arg1, s32 arg2, s32 arg3, ShotSpec *s, s32 n, ...) {
    SVECTOR seg[2];
    SVECTOR unused; /* retail keeps these bytes and never touches them */
    SVECTOR d;
    SVECTOR r;
    struct {
        u8 unk0;
        s16 unk2;
        u8 unk4;
    } rec;
#ifdef AC_NATIVE
    va_list ap;
#else
    s32 *p;
#endif
#ifdef AC_NATIVE
    s32 snd = 0;
#else
    s32 snd;
#endif
    s32 x;
    s32 y;
    s32 k;

    {
        s16 j = a->unk10.pad;

        if (!(D_801A5DD8[j >> 5] & (1 << (j & 0x1F)))) {
            return;
        }
    }
#ifdef AC_NATIVE
    va_start(ap, n);
#else
    p = &n;
#endif
    rec.unk0 = arg1;
    rec.unk2 = arg2;
    rec.unk4 = arg3;
    while (--n != -1) {
        if ((s->flags & 0x8000) || a->model == NULL) {
            goto straight;
        }
#ifdef AC_NATIVE
        x = va_arg(ap, s32);
        y = va_arg(ap, s32);
#else
        x = *++p;
        y = *++p;
#endif
#ifdef AC_NATIVE
        if (func_800745D0((Obj8007618C *)a, (uptr)seg, s->flags & 0xFF, s->unk2, 2, x, y) == 0) {
#else
        if (((s32 (*)())func_800745D0)(a, seg, s->flags & 0xFF, s->unk2, 2, x, y) == 0) {
#endif
            goto next;
        }
        d.vx = seg[1].vx - seg[0].vx;
        d.vy = seg[1].vy - seg[0].vy;
        d.vz = seg[1].vz - seg[0].vz;
    shoot:
        switch (s->flags & 0x7000) {
        case 0:
            if (snd != 0xFF) {
                snd = s->snd;
            }
            switch (s->flags & 0xF00) {
            case 0:
                func_80085E98((s32)a, (Vec3s *)&rec, seg, &d, s->speed, s->unk6, s->unkC, (CVECTOR *)s->col, s->unk8,
                              s->unkA, s->unkE, &s->unk18, &s->unk1C, 0, snd);
                break;
            case 0x100:
                func_800860EC((s32)a, (Vec3s *)&rec, (void *)seg, &d, s->speed, s->unk6, s->unkC, s->unk8,
                              s->unkA, s->unkE, &s->unk18, &s->unk1C, 0, snd);
                break;
            case 0x800:
                func_80014AE4(d.vx, d.vy, d.vz, &r);
#ifdef AC_NATIVE
                r.vx += va_arg(ap, s32);
                r.vy += va_arg(ap, s32);
                func_800862E8((uptr)a, (Vec3s *)&rec, (uptr)seg, &r, &d, s->unkC, s->unkA, s->unkE, va_arg(ap, void *));
#else
                r.vx += *++p;
                r.vy += *++p;
                func_800862E8((s32)a, (Vec3s *)&rec, (s32)seg, &r, &d, s->unkC, s->unkA, s->unkE, *++p);
#endif
                break;
            case 0x900:
                func_80087DEC((uptr)a, (void *)seg, (uptr)&d, (Vec3s *)&rec, s->unkA, 0x34, NULL);
                break;
            case 0xA00:
                func_80014AE4(d.vx, d.vy, d.vz, &r);
                func_80014338(&d, s->speed, &d);
                func_80086448((s32)a, (Vec3s *)&rec, (void *)seg, &r, &d, s->unkC, s->unkA, s->unkE);
                break;
            }
            snd = 0xFF;
            break;
        case 0x2000:
            func_800889B4((s32)a, (void *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8);
            break;
        case 0x4000:
            func_80014AE4(d.vx, d.vy, d.vz, &r);
            func_8008915C((s32)a, (void *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8, 0, &r);
            break;
        case 0x6000:
            func_8008840C((s32)a, (void *)seg, &d, (Vec3s *)&rec, s->unk6, (s->flags & 0xF00) >> 8);
            break;
        case 0x7000:
            k = (s16)(s->unk6 / 600);
            VectorNormalSS(&d, &seg[1]);
            seg[1].vx = (seg[1].vx * 75) >> 9;
            seg[1].vy = (seg[1].vy * 75) >> 9;
            seg[1].vz = (seg[1].vz * 75) >> 9;
            func_80014AE4(d.vx, d.vy, d.vz, &r);
            func_80086448((s32)a, (Vec3s *)&rec, (void *)seg, &r, &seg[1], 0x31, 0, k);
            break;
        }
        goto next;
    straight:
#ifdef AC_NATIVE
        x = va_arg(ap, s32);
        (void)va_arg(ap, s32);
#else
        x = *++p;
        p++;
#endif
#ifdef AC_NATIVE
        if (func_800745D0((Obj8007618C *)a, (uptr)seg, s->flags & 0xFF, s->unk2, 1, x) != 0) {
#else
        if (((s32 (*)())func_800745D0)(a, seg, s->flags & 0xFF, s->unk2, 1, x) != 0) {
#endif
            r.vx = -a->motion.unk12.vx;
            if (a->motion.unk12.vz != 0) {
                r.vy = a->unk10.vy - a->motion.unk12.vz;
            } else {
                r.vy = a->unk10.vy - a->motion.unk12.vy;
            }
            func_80014774(&r, &d);
            goto shoot;
        }
    next:
    }
#ifdef AC_NATIVE
    va_end(ap);
#endif
}

/* What lies on the line between the two actors' centres (func_800705D8, mask 7), or NULL. */
Elem800781E8 *func_8007816C(Obj8007618C *arg0, Obj8007618C *arg1, Sub8004DE88 *arg2) {
    s32 seg[8];

    seg[0] = ((Actor *)arg0)->unk8.vx;
    seg[2] = ((Actor *)arg0)->unk8.vz;
    seg[1] = ((Actor *)arg0)->unk8.vy - (((Actor *)arg0)->height >> 1);
    seg[3] = ((Actor *)arg1)->unk8.vx;
    seg[5] = ((Actor *)arg1)->unk8.vz;
    seg[4] = ((Actor *)arg1)->unk8.vy - (((Actor *)arg1)->height >> 1);
    return (Elem800781E8 *)func_800705D8(seg, arg2, 7);
}

s32 func_800781E8(Obj8007618C *arg0) {
    Sub8004DE88 sp10;
    Elem800781E8 *ret;

    if (arg0->unk48 == NULL) {
        return 0;
    }
    if (arg0->unk48->unk0 == NULL) {
        return 0;
    }
    ret = func_8007816C(arg0, arg0->unk48, &sp10);
    if (ret == NULL) {
        return 1;
    }
    return ret->unk4->unk6 == 0x30;
}

/* Debris from the point the actor's model gives (func_800745D0), at the height in unk2E. */
void func_80078250(Actor *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, u8 *arg7) {
    SVECTOR v;

    if (a->model == NULL) {
        return;
    }
#ifdef AC_NATIVE
    if (func_800745D0((Obj8007618C *)a, (uptr)&v, arg1, arg2, 1, arg3) == 0) {
#else
    if (((s32 (*)())func_800745D0)(a, &v, arg1, arg2, 1, arg3) == 0) {
#endif
        return;
    }
    v.vy = a->unk2E;
    func_80086C9C(0, (void *)&v, 0x28, arg4, arg5, arg4 >> 2, arg5 >> 2, -arg4 >> 5, -arg5 >> 3, arg5 >> 2,
                  arg6, arg7);
}

/* One time in four, a spark near where the actor's model puts the point (func_800745D0, which
   upstream declares void but which returns its callee's hit flag). */
void func_8007832C(Obj8007618C *arg0, s32 arg1, s32 arg2) {
    SVECTOR v;
    Spark *obj;

#ifdef AC_NATIVE
    if (rand() < 0x2000 && func_800745D0((Obj8007618C *)arg0, (uptr)&v, arg1, arg2, 1, 0) != 0) {
#else
    if (rand() < 0x2000 && ((s32 (*)())func_800745D0)(arg0, &v, arg1, arg2, 1, 0) != 0) {
#endif
        v.vx += (rand() & 0x1F) - 0x10;
        v.vz += (rand() & 0x1F) - 0x10;
        obj = (Spark *)func_80086854(0, (void *)&v, &D_8008E528);
        obj->unkB8 = (rand() & 1) + 0x20;
    }
}

void func_800783F8(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4) {
    Sub8004DE88 pos;

    pos.unk0 = arg0->unk8.unk0;
    pos.unk4 = arg0->unk8.unk4;
    pos.unk2 = arg0->unk2E;
    func_80086C9C(0, &pos, 0x28, arg1, arg2, arg1 >> 2, arg2 >> 2, -arg1 >> 5, -arg2 >> 3, arg2 >> 2, arg3, arg4);
}

/* Spawns effect 0x28 at a position taken from the actor. */
void func_8007847C(Obj8007618C *a, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7) {
    Sub8004DE88 pos;

    pos.unk0 = a->unk8.unk0;
    pos.unk4 = a->unk8.unk4;
    pos.unk2 = a->unk2E;
    func_80086DDC(0, &pos, arg1, arg2, 0x28, arg3, arg4, arg5, arg6, arg7);
}

/* Starts effect 0x42 when the actor's clock has crossed its mark in this step. */
void func_800784F8(Obj8007618C *a, s32 step, s32 arg2, s32 arg3) {
    s32 t = a->unk8.unk2;
    s32 m = a->unk2E;

    if (t + step >= m && m >= t - (u16)a->unk2A) {
        if (t < m) {
            arg3 -= m - t;
        }
        func_800783F8(a, arg2, arg3 + func_80014D78(arg3 >> 2), 0x42, (u8 *)D_801A5DC0 + 0x1F00);
    }
}

/* Refreshes what the actor knows of its targets (func_80075030 within 0x1000, and side 1). */
void func_80078598(Actor *a) {
    Target *t;

    D_801A5DC8 = 1;
    t = func_80075030(a, 0x1000);
    if (t != NULL) {
        a->unk2C = t->d.vy;
        a->unk30 = (Area *)t->unk4 - (Area *)D_801D0B68;
    } else {
        a->unk2C = 0x7FFF;
        a->unk30 = -1;
    }
    t = (Target *)func_8006D4BC(1);
    if (t != NULL) {
        a->unk2E = t->d.vy;
    } else {
        a->unk2E = 0x7FFF;
    }
    D_801A5DC8 = 0;
}

/* The pause: if the player pressed start, it clears their flags, draws "pause" on the shown buffer, silences the music and
   stops the CD, then waits for start to be let go, pressed and let go again. Select with start asks whether to quit. On
   leaving, the CD resumes, the song's clock moves on by the time paused and the volume returns. */
void func_8007863C(void) {
    POLY_FT4 poly;
    POLY_FT4 *p;
    Elem8005715C *e;
    s32 start;
    volatile u8 *c;
    s32 *s;

    p = &poly;
    if (gPlayer.unk8 & 0x800) {
        ((Word32 *)gPlayer.unk254)->v &= 0xFFFEFFFF;
        ((BitFlag0 *)&D_801987D8)->b0 = 0;
        DrawSync(0);
        e = ((Obj8005715C *)&D_801A5E18)->unk4;
        if (D_801A5E18 == 0) {
            e++;
        }
        ((u8 *)e)[0x1C] = 0;
        PutDrawEnv((u8 *)e + 4);
        ((u8 *)e)[0x1C] = 1;
        poly.r0 = 0x0;
        poly.g0 = 0xFA;
        poly.b0 = 0x0;
        poly.clut = 0x7D10;
        poly.tpage = 0x1E;
        poly.x0 = 0x79;
        poly.y0 = 0x65;
        poly.x1 = 0xC7;
        poly.y1 = 0x65;
        poly.x2 = 0x79;
        poly.y2 = 0x8B;
        poly.x3 = 0xC7;
        poly.y3 = 0x8B;
        poly.u0 = 0x31;
        poly.v0 = 0xC9;
        poly.u1 = 0x7F;
        poly.v1 = 0xC9;
        poly.u2 = 0x31;
        poly.v2 = 0xEF;
        poly.u3 = 0x7F;
        poly.v3 = 0xEF;
        setlen(&poly, 9);
        poly.code = 0x2E;
        DrawPrim(p);
        DrawSync(0);
        SsSetMVol(0, 0);
        c = &D_80041BC2;
        while (*c == 0xFF) {
        }
        if (D_80041BBE != 0xFFFF) {
            start = func_8001628C();
            while (CdControl(9, 0, 0) == 0) {
            }
        }
        while (1) {
            VSync(2);
            func_80079524();
            if (!(gPlayer.unk8 & 0x800)) {
                break;
            }
            if (gPlayer.unk8 == 0x890) {
                ((Word32 *)gPlayer.unk254)->v |= 0x10000;
            }
            if (gPlayer.unk8 == 0x860) {
                ((BitFlag0 *)&D_801987D8)->b0 = 1;
            }
        }
        while (1) {
            VSync(2);
            func_80079524();
            if (gPlayer.unk8 == 0x100) {
                SsSetMVol(D_80041BBB, D_80041BBB);
                if (func_80052A2C(0x63) == 1) {
                    D_8019F52C = 0;
                    func_8004C318(0x100);
                }
                break;
            }
            if (gPlayer.unk8 & 0x800) {
                do {
                    VSync(2);
                    func_80079524();
                } while (gPlayer.unk8 & 0x800);
                break;
            }
        }
        if (D_80041BBE != 0xFFFF) {
            while (CdRead2(0xC8) == 0) {
            }
            s = &D_80041BC4;
            *s += func_8001628C() - start;
        }
        SsSetMVol(D_80041BBB, D_80041BBB);
        gPlayer.unk8 = 0;
    }
}

/* One frame of an actor: think (then the area it is in), unk58, and prev keeps where it was. */
void func_80078970(Obj8007618C *arg0, s32 arg1) {
    Actor *a = (Actor *)arg0;
    SVECTOR saved = a->unk8;

    ((EngGlobals *)&D_801A5DB8)->cur = a;
    ((EngGlobals *)&D_801A5DB8)->curArg = (void *)arg1;
    if (a->think != NULL) {
        a->think(a);
        a->unk10.pad = func_8006E6B4(a->unk10.pad, (Obj800895B0 *)&a->unk8);
    }
    if (a->unk58 != NULL) {
        a->unk58(a);
    }
    a->prev = saved;
}

Obj80078CFC *func_80078A2C(Sub80075350 *arg0) {
    Obj80078CFC *p;
    Obj80078CFC *q;
    s32 i;
    s32 j;

    p = D_801A2828;
    i = 0xF;
    do {
        i--;
        if (p->unk0 == NULL) {
            return p;
        }
        p++;
    } while (i != 0);
    if (arg0->unk14 & 0x8000) {
        q = D_801A2828;
        j = 0xF;
        do {
            if (q->unk0 != NULL && !(q->unk0->unk14 & 0x8000)) {
                func_80078D78((s32)q, (s32)q->unk0);
                return q;
            }
            j--;
            q++;
        } while (j != 0);
    }
    return NULL;
}

/* The actor (of the 16 from D_801A26B8) whose first word is key, or 0. */
s32 func_80078ADC(key)
s32 key;
{
    s32 *p = (s32 *)D_801A26B8;
    s32 i = 16;

    do {
        if (*p == key) {
            return (s32)p;
        }
        p += 0x5C;
    } while (--i != 0);
    return 0;
}

/* Sets up an actor slot from its spawn record: the record marked live (1) with the slot's index, the
   kind's ActorDef (D_8019F538, whose actors follow at 0x3180, so retail finds them from it),
   size, clip, hit points, position and angles from the record, and everything else cleared. */
void func_80078B14(Obj80078CFC *arg0, u8 *arg1) {
    Actor *a = (Actor *)arg0;
    SpawnRec *rec = (SpawnRec *)arg1;
    ActorDef *def;

    def = &D_8019F538[rec->def];
    rec->state = 1;
    rec->unk1 = a - (Actor *)((u8 *)D_8019F538 + 0x3180);
    a->rec = rec;
    a->def = def;
    a->side = 3;
    a->unk38 = 0;
    a->unk162 = a->unk164 = rec->unk1A;
    a->hp = rec->hp;
    a->width = a->motion.unk6 = def->width;
    a->height = a->motion.unk8 = def->height;
    a->unk18.pad = def->unk4;
    a->motion.clip = def->clip;
    a->unk32 = (rec->flags >> 4) & 2;
    a->unk8.vx = rec->x;
    a->unk8.vy = rec->y - 1;
    a->unk8.vz = rec->z;
    a->unk8.pad = rec->def;
    a->unkFC = rec->unk22;
    a->unk10 = rec->rot;
    a->unk2E = 0x7FFF;
    a->link = NULL;
    a->motion.mode = 0;
    a->motion.frame = 0;
    a->motion.unk1 = 0xFF;
    a->motion.unk4[0] = 4;
    a->unk2C = a->unk8.vy;
    a->unk30 = a->unk10.pad;
    a->motion.unk12 = D_80039C78;
    a->motion.unk12.pad = -1;
    a->motion.aux = 0;
    a->model = NULL;
    a->unk148 = 0;
    a->unk15C = 0;
    a->unk3E = 0;
    a->unk3F = 0;
    a->unk40 = 0xFF;
    a->unk3D = 0;
    a->unk3C = 0;
    a->mode = 0;
    a->think = NULL;
    a->unk50 = NULL;
    a->unk54 = NULL;
    a->unk58 = NULL;
    a->unk5C = NULL;
#ifdef AC_NATIVE
    if (Host_DiagCollision()) {
        s32 slot = (s32)(a - (Actor *)D_801A26B8);
        if (slot >= 0 && slot < 16) {
            s_actor_spawn_y[slot] = a->unk8.vy;
            s_actor_spawn_seen[slot] = 1;
        }
        Host_Log("[coll] spawn slot=%d def=%d pos=(%d,%d,%d) w=%u h=%u side=%u\n",
                 slot, (int)rec->def,
                 (int)a->unk8.vx, (int)a->unk8.vy, (int)a->unk8.vz,
                 (unsigned)a->width, (unsigned)a->height, (unsigned)a->side);
    }
#endif
}

void func_80078CFC(u8 *arg0) {
    Obj80078CFC *obj;

    if (arg0 >= D_8019FB68) {
        obj = func_80078A2C((Sub80075350 *)arg0);
        if (obj != NULL) {
            func_80078B14(obj, arg0);
            D_8019F51C->unk20[obj->unkE](obj);
        }
    }
}

/* Retires an actor: its record keeps its hit points, position and angles (unless flagged not
   to), its model is freed and the slot is cleared. */
void func_80078D78(s32 arg0, s32 arg1) {
    Actor *a = (Actor *)arg0;
    SpawnRec *r = (SpawnRec *)arg1;

    r->state = 0;
    if (!(r->flags & 0x10)) {
        r->hp = a->hp;
        r->x = a->unk8.vx;
        r->y = a->unk8.vy;
        r->z = a->unk8.vz;
        r->rot = a->unk10;
    }
    if (a->model != NULL) {
        func_800558A8(a->model);
    }
    a->rec = NULL;
}

/* Removes an actor: its record's unk1A / 200 is added to D_80048614 if it counts, its kind's
   remove handler runs, and the record is marked removed unless it keeps nothing. */
void func_80078E1C(Actor *a) {
    SpawnRec *r = a->rec;

    if (a->unk36 & 2) {
        s32 *p = &D_80048614;

        *p += (u16)(r->unk1A / 200);
    }
    ((ActorOps *)D_8019F51C)->remove(a);
    func_80078D78((s32)a, (s32)r);
    if (!(r->flags & 0x10)) {
        r->state = 3;
    }
}

void func_80078EC8(s32 arg0) {
    s32 temp;

#ifdef AC_NATIVE
    temp = func_80078ADC(arg0);
#else
    temp = func_80078ADC();
#endif
    if (temp != 0) {
        func_80078D78(temp, arg0);
    }
}

/* Spawns a record when it comes into view: a map-object record when its area is drawn or it is inside that
   object's box, any other when its area is drawn. */
void func_80078F00(u32 *mask, SpawnRec *r) {
    MapObj *o;
    s8 *b;
    s16 k;

    if (r->def == -1 || r->state != 0 || (r->flags & 0x40)) {
        return;
    }
    if (r->flags & 1) {
        o = &((MapObj *)D_80198B08)[*(u16 *)r->unk16];
        b = (s8 *)o->unk22;
        k = r->rot.pad;
        if (!(mask[k >> 5] & (1 << (k & 0x1F)))) {
            if (r->x < o->pos.vx + (b[0] << 8) || o->pos.vx + (b[3] << 8) < r->x
                || r->y < o->pos.vy + (b[1] << 8) || o->pos.vy + (b[4] << 8) < r->y
                || r->z < o->pos.vz + (b[2] << 8) || o->pos.vz + (b[5] << 8) < r->z) {
                return;
            }
        }
    } else {
        k = r->rot.pad;
        if (!(mask[k >> 5] & (1 << (k & 0x1F)))) {
            return;
        }
    }
    func_80078CFC((u8 *)r);
}

/* Removes a unit when it goes out of view: a map-object unit when its area isn't drawn and it has left that
   object's box, any other (without bit 7) when its area isn't drawn. */
void func_8007909C(u32 *mask, Actor *a) {
    SpawnRec *r = a->rec;
    MapObj *o;
    s8 *b;
    s16 k;

    if (r->flags & 3) {
        o = &((MapObj *)D_80198B08)[*(u16 *)r->unk16];
        b = (s8 *)o->unk22;
        k = a->unk10.pad;
        if (mask[k >> 5] & (1 << (k & 0x1F))) {
            return;
        }
        if (a->unk8.vx < o->pos.vx + (b[0] << 8) || o->pos.vx + (b[3] << 8) < a->unk8.vx
            || a->unk8.vy < o->pos.vy + (b[1] << 8) || o->pos.vy + (b[4] << 8) < a->unk8.vy
            || a->unk8.vz < o->pos.vz + (b[2] << 8) || o->pos.vz + (b[5] << 8) < a->unk8.vz) {
            func_80078D78((s32)a, (s32)a->rec);
        }
    } else if (!(r->flags & 0x80)) {
        k = a->unk10.pad;
        if (!(mask[k >> 5] & (1 << (k & 0x1F)))) {
            func_80078D78((s32)a, (s32)r);
        }
    }
}

/* Rebuilds the visibility mask from the camera's room and the map's room, then runs every sixteenth entry of
   the object table and the unit whose turn it is, both by the frame count. */
void func_8007922C(void) {
    s32 i;
    u8 *p;
    u8 *u;

    func_8006E7B8((s32 *)((u8 *)D_801A26B8 + 0x3720));
    if (D_801A26CE != -1) {
        func_8006E7D4((u32 *)((u8 *)D_801A26B8 + 0x3720), &((Area *)D_801D0B68)[D_801A26CE]);
    }
    if (D_801987D8 & 1) {
        func_8006E7D4((u32 *)((u8 *)D_801A26B8 + 0x3720), (Area *)D_801AD668);
    }
    i = (D_801A5DC4 & 0xF) + 4;
    p = (u8 *)D_801A26B8 - 0x2C00 + i * 0x2C;
    for (; i < 0x100; i += 0x10) {
        func_80078F00((u8 *)D_801A26B8 + 0x3720, p);
        p += 0x2C0;
    }
    u = (u8 *)D_801A26B8 + *(s32 *)((u8 *)D_801A26B8 + 0x370C) % 16 * 0x170;
    if (u != (u8 *)D_801A26B8 && *(s32 *)u != 0) {
        func_8007909C((u8 *)D_801A26B8 + 0x3720, u);
    }
}

/* The player's turn input: a change in the turn buttons (0x2A2 / 0x2A6) clears the lockout; with both
   held the turn stops and is locked out for 10 frames; one of them builds the acceleration by 8 (to
   0x30 either way), neither lets it fall back by 0x10; the rate adds it, within 0x300. The player
   global is read at every use, so it is loaded again after each store, as retail does. */
void func_80079370(void) {
    if ((gPlayer.unk8 & (gPlayer.unk2A6 | gPlayer.unk2A2))
        != (gPlayer.unkC & (gPlayer.unk2A6 | gPlayer.unk2A2))) {
        gPlayer.unk224 = 0;
    }
    if (gPlayer.unk224 == 0) {
        if ((gPlayer.unk8 & (gPlayer.unk2A6 | gPlayer.unk2A2))
            == (gPlayer.unk2A6 | gPlayer.unk2A2)) {
            gPlayer.unk222 = 0;
            gPlayer.unk220 = 0;
            gPlayer.unk224 = 10;
        } else {
#ifdef AC_NATIVE
            s32 pitch = Ac1_ActionAxis(0, 7, 6, (u16)gPlayer.unk8);
            s32 target = (pitch * 0x30) / 4096;
            if (pitch > 0 && target == 0) {
                target = 1;
            } else if (pitch < 0 && target == 0) {
                target = -1;
            }
            if (target > 0) {
                if (gPlayer.unk222 < target) {
                    gPlayer.unk222 += 8;
                    if (gPlayer.unk222 > target) {
                        gPlayer.unk222 = target;
                    }
                } else if (gPlayer.unk222 > target) {
                    gPlayer.unk222 -= 0x10;
                    if (gPlayer.unk222 < target) {
                        gPlayer.unk222 = target;
                    }
                }
            } else if (target < 0) {
                if (gPlayer.unk222 > target) {
                    gPlayer.unk222 -= 8;
                    if (gPlayer.unk222 < target) {
                        gPlayer.unk222 = target;
                    }
                } else if (gPlayer.unk222 < target) {
                    gPlayer.unk222 += 0x10;
                    if (gPlayer.unk222 > target) {
                        gPlayer.unk222 = target;
                    }
                }
            } else if (gPlayer.unk222 > 0) {
                gPlayer.unk222 -= 0x10;
                if (gPlayer.unk222 < 0) {
                    gPlayer.unk222 = 0;
                }
            } else if (gPlayer.unk222 < 0) {
                gPlayer.unk222 += 0x10;
                if (gPlayer.unk222 > 0) {
                    gPlayer.unk222 = 0;
                }
            }
#else
            if (gPlayer.unk2A6 & gPlayer.unk8) {
                gPlayer.unk222 += 8;
                if (gPlayer.unk222 > 0x30) {
                    gPlayer.unk222 = 0x30;
                }
            } else if (gPlayer.unk2A2 & gPlayer.unk8) {
                gPlayer.unk222 -= 8;
                if (gPlayer.unk222 < -0x30) {
                    gPlayer.unk222 = -0x30;
                }
            } else if (gPlayer.unk222 > 0) {
                gPlayer.unk222 -= 0x10;
                if (gPlayer.unk222 < 0) {
                    gPlayer.unk222 = 0;
                }
            } else if (gPlayer.unk222 < 0) {
                gPlayer.unk222 += 0x10;
                if (gPlayer.unk222 > 0) {
                    gPlayer.unk222 = 0;
                }
            }
#endif
            gPlayer.unk220 += gPlayer.unk222;
            if (gPlayer.unk220 > 0x300) {
                gPlayer.unk220 = 0x300;
                gPlayer.unk222 = 0;
            } else if (gPlayer.unk220 < -0x300) {
                gPlayer.unk220 = -0x300;
                gPlayer.unk222 = 0;
            }
        }
    } else {
        gPlayer.unk224--;
    }
}

/* Reads the player's pad for the frame: the last frame's pad moves to unk4, the new one to unk0, and the buttons
   held (unk8, last frame's in unkC) follow the pad while the player is alive and nothing (D_8019F524 & 0x400)
   holds the controls. */
void func_80079524(void) {
    gPlayer.unk4 = gPlayer.unk0;
    gPlayer.unk0 = func_80016A84(1);
    gPlayer.unkC = gPlayer.unk8;
    if (!(D_8019F524 & 0x400) && gPlayer.unk272 != 0) {
#ifdef AC_NATIVE
        gPlayer.unk8 = Ac1_TranslatePad(0, (u16)gPlayer.unk0);
#else
        gPlayer.unk8 = gPlayer.unk0;
#endif
    } else {
        gPlayer.unk8 = 0;
    }
#ifdef AC_NATIVE
    if (Host_DiagInput() && s_pad_log_count < 40 &&
        ((u16)gPlayer.unk0 != s_prev_pad_raw || (u16)gPlayer.unk8 != s_prev_pad_tr)) {
        const Actor *pa = (const Actor *)D_801A26B8;
        s_prev_pad_raw = (u16)gPlayer.unk0;
        s_prev_pad_tr = (u16)gPlayer.unk8;
        Host_Log("[ac1] pad #%d raw=0x%04X tr=0x%04X mode=%u u3C=0x%X u3D=0x%X mmode=%d munk2=%u pos=(%d,%d,%d) lock=0x%X\n",
                 s_pad_log_count,
                 (unsigned)(u16)gPlayer.unk0, (unsigned)(u16)gPlayer.unk8,
                 (unsigned)pa->mode, (unsigned)pa->unk3C, (unsigned)pa->unk3D,
                 (int)pa->motion.mode, (unsigned)pa->motion.unk2,
                 (int)pa->unk8.vx, (int)pa->unk8.vy, (int)pa->unk8.vz,
                 (unsigned)D_8019F524);
        s_pad_log_count++;
    }
#endif
}

/* The mission's frame: the visibility, the pad, the pause on Start's press, the units' turns (the player
   every frame and one other in sixteen by the frame count), then every unit's step. */
void func_8007959C(void) {
    Actor *p;
    s32 i;

    func_8007922C();
    func_80079524();
    func_8007863C();
    if ((D_80040FA8 & 0x100) && !(D_80040FAC & 0x100) && !(D_8019F524 & 0x1400)) {
        func_8008D69C();
    }
    func_80079370();
    p = (Actor *)D_801A26B8;
    if (p->unk54 != NULL) {
        p->unk54(p, 0);
    }
    p = (Actor *)D_801A26B8 + D_801A5DC4 % 16;
    if (p != (Actor *)D_801A26B8 && p->rec != NULL && p->unk54 != NULL) {
        p->unk54(p, 0);
    }
    p = (Actor *)D_801A26B8;
    for (i = 0; i < 0x10; i++) {
        if (p->rec != NULL) {
            func_80078970(p, i);
        }
        p++;
    }
}

void func_800796F4(void) {
    s32 *p = &D_801A5DC4;

    func_8007959C();
    (*p)++;
}

void func_80079728(void) {
    func_80082CAC(D_80041228[0], D_8004122A, D_8004122C, D_8004122C * D_8004122C, D_8004122E, D_8004124C, D_8004124D, (s32)&D_80041228[0x1C]);
}

void func_80079798(Obj8007618C *arg0, s32 arg1, s32 arg2) {
    s16 cur;
    u16 val;

#ifdef AC_NATIVE
    {
        s32 yaw = Ac1_ActionAxis(0, 2, 3, (u16)D_80040FA8);
        s32 target = (yaw * arg2) / 4096;
        if (yaw > 0 && target == 0) {
            target = 1;
        } else if (yaw < 0 && target == 0) {
            target = -1;
        }
        cur = arg0->unk1A;
        if (cur < target) {
            s32 next = cur + arg1;
            arg0->unk1A = (s16)((next > target) ? target : next);
        } else if (cur > target) {
            s32 next = cur - arg1;
            arg0->unk1A = (s16)((next < target) ? target : next);
        }
        (void)val;
    }
#else
    if (D_80040FA8 & D_80041234) {
        val = arg0->unk1A + arg1;
    } else if (D_80040FA8 & D_80041236) {
        val = arg0->unk1A - arg1;
    } else {
        cur = arg0->unk1A;
        if (cur > 0) {
            if (arg1 < cur) {
                arg0->unk1A = cur - arg1;
            } else {
                arg0->unk1A = 0;
            }
            goto clamp;
        }
        if (cur >= -arg1) {
            arg0->unk1A = 0;
            goto clamp;
        }
        val = cur + arg1;
    }
    arg0->unk1A = val;
clamp:
#endif
    if (arg0->unk1A > arg2) {
        arg0->unk1A = arg2;
    }
    if (arg0->unk1A < -arg2) {
        arg0->unk1A = -arg2;
    }
    arg0->unk10.unk0 += arg0->unk18;
    arg0->unk10.unk2 += arg0->unk1A;
}

void func_80079888(Obj8007618C *arg0) {
    func_8004EDAC(&arg0->unk64, &arg0->unk8);
    func_8004EC4C(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80079904(Obj8007618C *arg0) {
    func_8004EDAC(&arg0->unk64, &arg0->unk8);
    func_8004ECA8(&arg0->unk64);
    if (--arg0->unk64.unk2 == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

/* A jumping unit's step: the turn, then at the top of its rise the motion's own effects by its frame. */
void func_80079980(Obj8007618C *arg0) {
    func_80079798(arg0, D_800411B4, D_800411B6);
    if (arg0->unk2E <= arg0->unk8.unk2 && arg0->unk8.unk2 - arg0->unk2A <= arg0->unk2E) {
        if (arg0->unk64.unk0 == 0x16) {
            if (arg0->unk64.unkA == 6) {
                func_8007847C(arg0, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        } else {
            if (arg0->unk64.unkA == ((u8 *)D_80040FEC)[4] + 1) {
                func_80078250(arg0, D_80041250, D_80041251, 0, 0x50, 0xC8, 0x41, 0);
            } else if (arg0->unk64.unkA == ((u8 *)D_80040FEC)[0] + 1) {
                func_80078250(arg0, D_80041252, D_80041253, 0, 0x50, 0xC8, 0x41, 0);
            }
        }
    }
    if (func_8004F024(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_80079AF8(Obj8007618C *arg0) {
    s32 unused[2];
    s16 x;
    s16 z;

    x = arg0->unkCC.unk0;
    if (x > 0) {
        if (D_80041201 < x) {
            arg0->unkCC.unk0 = x - D_80041201;
        } else {
            arg0->unkCC.unk0 = 0;
        }
    } else if (x < -D_80041201) {
        arg0->unkCC.unk0 = x + D_80041201;
    } else {
        arg0->unkCC.unk0 = 0;
    }
    z = arg0->unkCC.unk4;
    if (z > 0) {
        if (D_80041201 < z) {
            arg0->unkCC.unk4 = z - D_80041201;
        } else {
            arg0->unkCC.unk4 = 0;
        }
    } else if (z < -D_80041201) {
        arg0->unkCC.unk4 = z + D_80041201;
    } else {
        arg0->unkCC.unk4 = 0;
    }
}

void func_80079BB4(Obj8007618C *arg0) {
    if (func_8004F0D4(&arg0->unk64, &arg0->unk8, &arg0->unk10) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_80079C0C(Obj8007618C *arg0) {
    func_80079798(arg0, D_800411B4, D_800411B6);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_80079C74(Obj8007618C *arg0) {
    func_80079798(arg0, D_800411B4, D_800411B6);
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_80079CDC(Obj8007618C *arg0) {
    s16 *y;

    if (--arg0->unk64.unk2 == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
    arg0->unkCC.unk0 += arg0->unkCC.unk2;
#ifdef AC_NATIVE
    {
        s32 str = Ac1_ActionStrength(0, 2, (u16)D_80040FA8);
        s32 max_v = (D_800411B6 * str) / 4096;
        if (str > 0 && max_v == 0) {
            max_v = 1;
        }
        if (arg0->unkCC.unk0 > max_v) {
            arg0->unkCC.unk0 = (s16)max_v;
        }
    }
#else
    if (arg0->unkCC.unk0 > D_800411B6) {
        arg0->unkCC.unk0 = D_800411B6;
    }
#endif
    y = &arg0->unk10.unk2;
    *y += arg0->unkCC.unk0;
    func_8004CC30(D_80040FEC->unk11, D_801A5DC0->unk1200, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
}

void func_80079DB0(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    func_80079CDC(arg0);
}

/* A falling effect's step: its handler when its timer runs out, then the fall (held to the maximum
   speed), and its sound follows it. */
void func_80079DE4(Obj8007618C *a) {
    if (--*((u8 *)a + 0x66) == 0 && a->unk50 != NULL) {
        a->unk50(a, a->unk41);
    }
    a->unkCC.unk0 += a->unkCC.unk2;
#ifdef AC_NATIVE
    {
        s32 str = Ac1_ActionStrength(0, 3, (u16)D_80040FA8);
        s32 lim = ((u16 *)&D_80040FB8)[0xFF];
        s32 min_v = -((lim * str) / 4096);
        if (str > 0 && min_v == 0) {
            min_v = -1;
        }
        if (a->unkCC.unk0 < min_v) {
            a->unkCC.unk0 = (s16)min_v;
        }
    }
#else
    if (a->unkCC.unk0 < -((u16 *)&D_80040FB8)[0xFF]) {
        a->unkCC.unk0 = -((u16 *)&D_80040FB8)[0xFF];
    }
#endif
    *(s16 *)((u8 *)a + 0x12) += a->unkCC.unk0;
    func_8004CC30(D_80040FEC->unk11, (u8 *)D_801A5DC0 + 0x1200, &a->unk8, 0x28, 0x1F40, 0x2710, 0);
}

void func_80079EC0(Obj8007618C *arg0) {
    func_8004ECA8(&arg0->unk64);
    func_80079DE4(arg0);
}

/* A falling unit's step: the turn, its engine sound while a turn key is down, the fall's two speeds
   decaying by an eighth, and the end callback when its path ends. */
void func_80079EF4(Obj8007618C *arg0) {
    u16 x;
    u16 z;
    s32 t;

    func_80079798(arg0, D_800411B8, D_800411BA);
    if (D_80040FA8 & (D_80041234 | D_80041236)) {
        func_8004CC30(D_80040FEC->unk11, D_801A5DC0->unk1200, &arg0->unk8, 0x28, 0x1F40, 0x2710, 0);
    }
    x = arg0->unkCC.unk0;
    t = (s16)x;
    if (t < 0) {
        t = -t;
    }
    arg0->unkCC.unk2 = 0;
    if (t < 0x201) {
        arg0->unkCC.unk0 = 0;
    } else {
        arg0->unkCC.unk0 = x - ((s16)x >> 3);
    }
    z = arg0->unkCC.unk4;
    t = (s16)z;
    if (t < 0) {
        t = -t;
    }
    if (t < 0x201) {
        arg0->unkCC.unk4 = 0;
    } else {
        arg0->unkCC.unk4 = z - ((s16)z >> 3);
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0 && arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

void func_8007A02C(Obj8007618C *arg0) {
    arg0->unk148 &= 0xFFF0;
    arg0->unk15C &= ~D_8004125E;
}

void func_8007A058(Obj8007618C *arg0) {
    u16 *bits;
    s32 flags;

    bits = &arg0->unk148;
    flags = arg0->unk15C;
    *bits |= 0xF;
    if (flags & D_8004125E) {
        arg0->unk15C = flags & ~D_8004125E;
        arg0->unk14A = 60;
        arg0->unk14B = 40;
        arg0->unk14C = 20;
    } else {
        arg0->unk15C = flags | D_8004125E;
        arg0->unk14A = 180;
        arg0->unk14B = 160;
        arg0->unk14C = 140;
    }
}

void func_8007A0C4(Obj8007618C *arg0) {
    arg0->unk15C ^= 1 << D_8004124B;
}

void func_8007A0E4(Obj8007618C *arg0) {
    arg0->unk15C &= ~(1 << D_8004124B);
}

void func_8007A108(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C |= 1 << arg1->unk3;
}

void func_8007A124(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk3;
}

void func_8007A140(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk3);
}

void func_8007A160(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C ^= 1 << arg1->unk6;
}

void func_8007A17C(Obj8007618C *arg0, Obj8007A108 *arg1) {
    arg0->unk15C &= ~(1 << arg1->unk6);
}

void func_8007A19C(Obj8007618C *arg0) {
    if (!(arg0->unk148 & 0xF)) {
        func_8004CE44(1, &arg0->unk8, 0x50, -0x50);
        return;
    }
    func_8004CC30(0xB, D_801A5DC0->unk1000, &arg0->unk8, 0x50, 0x1F40, 0x2710, -0x30);
}

/* Enters motion mode 0x12 (mode -1: keep the mode, step 1): a launch from the actor's velocity
   (unkCC / 64, lifted by half its horizontal length) through func_8004E06C. */
void func_8007A218(Actor *a, s32 mode, s32 arg2) {
    SVECTOR v;
    SVECTOR w;
    SVECTOR u;
    s32 r;

    func_80076548((void *)a, 0x12, arg2);
    if (mode != -1) {
        func_8004E98C((void *)&a->motion, mode, 1, 0);
    } else {
        a->motion.val = 1;
    }
    v.vx = a->unkCC[0] >> 6;
    v.vy = a->unkCC[1] >> 6;
    v.vz = a->unkCC[2] >> 6;
    v.vy += SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, a->width >> 1, a->height >> 1, a->motion.unk4[0]);
    func_800749A0((void *)a, (void *)&a->unk8, (void *)&u, (void *)&w);
    func_8004DFF8(&a->motion, r, &w);
}

/* A shot's hits along seg (seg[0] to seg[1]): on the ground (func_8006D534) and on a tracked object
   (func_800705D8), each settled with arg2 (func_800835E8); the ground hit, and an object with flags
   bit 17, also mark it (func_800873F8, with the ground's result) and spark (func_800869F0). */
void func_8007A334(s32 owner, SVECTOR *seg, s16 *arg2) {
    SVECTOR d;
    SVECTOR hit;
    s32 v[6];
    s32 spec[1];
    s32 g;
    Target *t;
    Area *o;
    s32 k;

    k = 10;
    spec[0] = 0xFA581C4A;
    d.vx = seg[1].vx - seg[0].vx;
    d.vy = seg[1].vy - seg[0].vy;
    d.vz = seg[1].vz - seg[0].vz;
    g = func_8006D534((uptr)owner, (uptr)seg, (uptr)&d, (Sub8004DE88 *)&hit);
    if (g != 0) {
        func_800835E8(owner, g, arg2, &d.vx, (Sub8004DE88 *)&hit);
        func_800873F8(g, (Sub8004DE88 *)&hit, 0x14, 0x14, k, 1);
        func_800869F0(0, &hit, 0x1F4, 6, spec);
    }
    v[0] = seg[0].vx;
    v[1] = seg[0].vy;
    v[2] = seg[0].vz;
    v[3] = seg[1].vx;
    v[4] = seg[1].vy;
    v[5] = seg[1].vz;
    t = func_800705D8(v, (Sub8004DE88 *)&hit, 7);
    if (t == NULL) {
        return;
    }
    o = t->unk4;
    if (o->flags & 0x20000) {
        func_800873F8(g, (Sub8004DE88 *)&hit, 0x14, 0x14, k, 1);
        func_800869F0(0, &hit, 0x1F4, 6, spec);
    }
    func_800835E8(owner, (s32)o, arg2, &d.vx, (Sub8004DE88 *)&hit);
}

/* A blade's sweep: the segment it holds now, split at the midpoint with last frame's, tested in two steps. */
void func_8007A4F4(Obj8007618C *arg0, s16 *arg1) {
    SVECTOR box[2];
    SVECTOR mid[2];

#ifdef AC_NATIVE
    if (func_800745D0((Obj8007618C *)arg0, (uptr)box, D_8004124A, D_8004124B, 2, 0, 1) != 0) {
#else
    if (((s32 (*)())func_800745D0)(arg0, box, D_8004124A, D_8004124B, 2, 0, 1) != 0) {
#endif
        mid[0].vx = (D_80040FD8 + box[0].vx) >> 1;
        mid[0].vy = (D_80040FDA + box[0].vy) >> 1;
        mid[0].vz = (D_80040FDC + box[0].vz) >> 1;
        mid[1].vx = (D_80040FE0 + box[1].vx) >> 1;
        mid[1].vy = (D_80040FE2 + box[1].vy) >> 1;
        mid[1].vz = (D_80040FE4 + box[1].vz) >> 1;
        func_8007A334((s32)arg0, mid, arg1);
        func_8007A334((s32)arg0, box, arg1);
        *(SVECTOR *)&D_80040FD8 = box[0];
        *(SVECTOR *)&D_80040FE0 = box[1];
    }
}

/* The player actor's blade swing from a stand: it turns to the locked target, sweeps on motion
   frames 7 to 11 (the segment starts on frame 6), and with the fire button, if its build allows,
   the blade throws a wave (func_8008915C) by the blade's kind (unk285): one, one bigger, three fanned
   or one heavy. It stops dead from frame 12 and bleeds off speed from 7 unless the button 0x290 is held. */
void func_8007A654(Actor *a) {
    SVECTOR dir[3];
    Actor *t;
    s32 ang;
    s32 i;

    t = (Actor *)gPlayer.marks[0].target;
    if (t != NULL) {
        a->unk10.vy = func_800132CC(a->unk10.vy, (s16)-ratan2(t->unk8.vx - a->unk8.vx, t->unk8.vz - a->unk8.vz),
                                    (s16)gPlayer.unk216);
    }
    if (a->motion.frame == 0) {
        gPlayer.unk48 = 1;
    }
    if (a->motion.frame >= 3 && a->motion.frame < 0xC) {
        func_8007A19C((void *)a);
        func_8007A058((u8 *)a);
    } else {
        func_8007A02C((void *)a);
    }
    if ((u16)a->motion.frame < 0x15) {
        if (a->motion.frame == 8) {
            func_8004CE44(0xF, (void *)&a->unk8, 0x78, 0);
        }
        func_8007A0C4(a);
    } else {
        func_8007A0E4(a);
    }
    if (a->motion.frame >= 7 && a->motion.frame < 0xC) {
        func_8007A4F4(a, (s16 *)&gPlayer.blade);
        if (gPlayer.unk257 != 0 && gPlayer.unk48 == 1 && (gPlayer.unk8 & gPlayer.unk29A)) {
            ang = a->unk10.vy;
            func_80014728(ang - 0x80, &dir[0]);
            func_80014728(ang, &dir[1]);
            func_80014728(ang + 0x80, &dir[2]);
            switch (gPlayer.unk285) {
            case 0: {
                Vec3s c = {7, 0x400, 0x10};
                func_8008915C(a, gPlayer.seg, &dir[1], &c, 0xE10, 7, 0x31, &a->unk10);
                break;
            }
            case 1: {
                Vec3s c = {7, 0x700, 0x10};
                func_8008915C(a, gPlayer.seg, &dir[1], &c, 0xE10, 7, 0x31, &a->unk10);
                break;
            }
            case 2: {
                Vec3s c = {7, 0x400, 0x10};
                for (i = 2; i != -1; i--) {
                    func_8008915C(a, gPlayer.seg, &dir[i], &c, 0xE10, 7, 0x31, &a->unk10);
                }
                break;
            }
            case 3: {
                Vec3s c = {7, 0x1400, 0x20};
                func_8008915C(a, gPlayer.seg, &dir[1], &c, 0x2710, 6, 0x31, &a->unk10);
                break;
            }
            }
        }
    } else if (a->motion.frame == 6) {
#ifdef AC_NATIVE
        func_800745D0((Obj8007618C *)a, (uptr)gPlayer.seg, gPlayer.unk2AA, gPlayer.unk2AB, 2, 0, 1);
#else
        ((s32 (*)())func_800745D0)(a, gPlayer.seg, gPlayer.unk2AA, gPlayer.unk2AB, 2, 0, 1);
#endif
    } else if (a->motion.frame >= 0xC && a->mode != 0) {
        a->motion.unk2 = 1;
        a->unk36 &= ~0x10;
        func_8007A0E4(a);
    }
    if (a->motion.frame >= 0xC) {
        *(SVECTOR *)a->unkCC = D_80039C78;
    } else if (a->motion.frame >= 7 && !(gPlayer.unk8 & gPlayer.unk290)) {
        func_800143B8(a->unkCC, 0x500, 0x1E00, a->unkCC);
    }
    if (func_8004F080((void *)&a->motion, (void *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
    if (gPlayer.unk8 & gPlayer.unk29A) {
        gPlayer.unk48 = 0;
    }
}

/* A blade's sweep at full reach: the segment it holds doubled in length and levelled at the middle of the unit's
   height, split at the midpoint with last frame's, tested in two steps. */
void func_8007AB04(Obj8007618C *arg0, s16 *arg1) {
    SVECTOR box[2];
    SVECTOR mid[2];

#ifdef AC_NATIVE
    if (func_800745D0((Obj8007618C *)arg0, (uptr)box, D_8004124A, D_8004124B, 2, 0, 1) != 0) {
#else
    if (((s32 (*)())func_800745D0)(arg0, box, D_8004124A, D_8004124B, 2, 0, 1) != 0) {
#endif
        box[0].vy = box[1].vy = arg0->unk8.unk2 - (arg0->unk2A >> 1);
        box[1].vx = box[0].vx + ((box[1].vx - box[0].vx) << 1);
        box[1].vz = box[0].vz + ((box[1].vz - box[0].vz) << 1);
        mid[0].vx = (D_80040FD8 + box[0].vx) >> 1;
        mid[0].vy = (D_80040FDA + box[0].vy) >> 1;
        mid[0].vz = (D_80040FDC + box[0].vz) >> 1;
        mid[1].vx = (D_80040FE0 + box[1].vx) >> 1;
        mid[1].vy = (D_80040FE2 + box[1].vy) >> 1;
        mid[1].vz = (D_80040FE4 + box[1].vz) >> 1;
        func_8007A334((s32)arg0, mid, arg1);
        func_8007A334((s32)arg0, box, arg1);
        *(SVECTOR *)&D_80040FD8 = box[0];
        *(SVECTOR *)&D_80040FE0 = box[1];
    }
}

/* The player actor's lock-on dash (motion 0x2F's step): with a marked target (gPlayer.marks[0]) it leads it
   (func_80015258) and keeps the lead as the marker's position, turns toward it (ratan2, func_800132CC at four times
   unk216) and steers its velocity to a point short of it by both actors' widths, within unk20E either way; height
   within 0x100 is taken as is, a deep drop thrusts like the boost (four times unk208, func_8007A19C), a rise falls by
   0x100 to 0x2580. Without a target, the boost button thrusts by unk208. Frames 0-10 of the motion toggle bit unk24B
   (sound 0xF at 5), frames 6-7 sweep the blade (func_8007AB04) and frame 5 sets the swept segment; then the motion's
   end calls the state callback. */
void func_8007ACC0(Actor *a) {
    SVECTOR v;
    SVECTOR p;
    SVECTOR t;
    SVECTOR d;
    SVECTOR o;
    Vec3s b;
    Actor *m;
    s32 h;
    s32 w;
    s32 k;

    m = gPlayer.marks[0].target;
    func_800784F8((void *)a, 0x190, 0xA0, 0x1F4);
    if (m != NULL) {
        p.vx = a->unk8.vx;
        p.vy = a->unk8.vy - (a->height >> 1);
        p.vz = a->unk8.vz;
        t.vx = m->unk8.vx;
        t.vy = m->unk8.vy - (m->height >> 1);
        t.vz = m->unk8.vz;
        d.vx = t.vx - gPlayer.marks[0].pos.vx;
        d.vy = t.vy - gPlayer.marks[0].pos.vy;
        d.vz = t.vz - gPlayer.marks[0].pos.vz;
        func_80015258(&p, NULL, gPlayer.unk20E >> 6, &t, &d, &o, NULL, 5);
        gPlayer.marks[0].pos = t;
        h = -ratan2(o.vx - a->unk8.vx, o.vz - a->unk8.vz);
        a->unk10.vy = func_800132CC(a->unk10.vy, (s16)h, (s16)(gPlayer.unk216 << 2));
        func_80014728(h, &v);
        w = a->width + m->width;
        w += w >> 2;
        o.vx -= (v.vx * w) >> 12;
        o.vz -= (v.vz * w) >> 12;
        {
            s32 e = (o.vx - p.vx) << 6;

            if (e > gPlayer.unk20E) {
                a->unkCC[0] = gPlayer.unk20E;
            } else if (e < -gPlayer.unk20E) {
                a->unkCC[0] = -gPlayer.unk20E;
            } else {
                a->unkCC[0] = e;
            }
        }
        {
            s32 e = (o.vz - p.vz) << 6;

            if (e > gPlayer.unk20E) {
                a->unkCC[2] = gPlayer.unk20E;
            } else if (e < -gPlayer.unk20E) {
                a->unkCC[2] = -gPlayer.unk20E;
            } else {
                a->unkCC[2] = e;
            }
        }
        {
            s32 e = (o.vy - p.vy) << 6;

            if (e > 0x100) {
                goto fall;
            }
            if (e < (-gPlayer.unk208 << 2)) {
                a->unkCC[1] -= gPlayer.unk208 << 2;
                goto boost;
            } else {
                a->unkCC[1] = e;
            }
        }
    } else if ((gPlayer.unk8 & gPlayer.unk29A) && !(gPlayer.unk20 & 1)) {
        a->unkCC[1] -= gPlayer.unk208;
    boost:
        func_8007A19C((void *)a);
        func_8007A058((u8 *)a);
    } else {
    fall:
        a->unkCC[1] += 0x100;
        if (a->unkCC[1] > 0x2580) {
            a->unkCC[1] = 0x2580;
        }
        func_8007A02C((void *)a);
    }
    if (a->unkCC[1] < -gPlayer.unk20A) {
        a->unkCC[1] = -gPlayer.unk20A;
    }
    if ((u16)a->motion.frame < 11) {
        if (a->motion.frame == 5) {
            func_8004CE44(0xF, (void *)&a->unk8, 0x78, 0);
        }
        func_8007A0C4((void *)a);
    } else {
        func_8007A0E4((void *)a);
    }
    if ((u16)(a->motion.frame - 6) < 2) {
        b = gPlayer.blade;
        b.y <<= 2;
        func_8007AB04((void *)a, (s16 *)&b);
    } else if (a->motion.frame == 5) {
#ifdef AC_NATIVE
        func_800745D0((Obj8007618C *)a, (uptr)gPlayer.seg, gPlayer.unk2AA, gPlayer.unk2AB, 2, 0, 1);
#else
        ((s32 (*)())func_800745D0)(a, gPlayer.seg, gPlayer.unk2AA, gPlayer.unk2AB, 2, 0, 1);
#endif
        gPlayer.seg[0].vy = gPlayer.seg[1].vy = a->unk8.vy - (a->height >> 1);
    }
    if (func_8004F080((void *)&a->motion, (void *)&a->unk8) == 0 && a->unk50 != NULL) {
        a->unk50(a, a->mode);
    }
}

/* The player actor skating: turned by its rates, burning its charge (func_8007A19C) unless unk20 bit 0,
   with thrust effects from both pairs of parts (near side 1's nearest target) or func_8007832C from
   them; the walk's eight directions (0x30-0x37), and 0x38 slows it by 0x210. */
void func_8007B160(Actor *a) {
    SVECTOR v;
    s32 d;
    s32 e;
    s32 k;

    if (a->unk3C != 0x20) {
        a->unk36 &= ~0x10;
    }
    func_80079798((void *)a, gPlayer.unk214, gPlayer.unk216);
    if (!(gPlayer.unk20 & 1)) {
        func_8007A19C((void *)a);
        func_8007A058((u8 *)a);
    } else {
        func_8007A02C((void *)a);
    }
    if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
        func_80078250(a, gPlayer.parts[0][0], gPlayer.parts[0][1], 0, 0xA0, (rand() & 0x7F) + 0x12C, 0x42,
                      (u8 *)((u8 *)D_801A5DC0 + 0x1F00));
        func_80078250(a, gPlayer.parts[1][0], gPlayer.parts[1][1], 0, 0xA0, (rand() & 0x7F) + 0x12C, -1, NULL);
    } else {
        func_8007832C(a, gPlayer.parts[0][0], gPlayer.parts[0][1]);
        func_8007832C(a, gPlayer.parts[1][0], gPlayer.parts[1][1]);
    }
    switch (a->unk3C) {
    case 0x30:
#ifdef AC_NATIVE
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = Ac1_MoveVector(0, (u16)gPlayer.unk8, &fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (gPlayer.unk210 * mag) / 4096;
                s32 target_max = (gPlayer.unk212 * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - gPlayer.unk210;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 0x30:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * gPlayer.unk210) >> 12;
            a->unkCC[2] += (v.vz * gPlayer.unk210) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (gPlayer.unk212 < d) {
                a->unkCC[0] = (a->unkCC[0] * gPlayer.unk212) / d;
                a->unkCC[2] = (a->unkCC[2] * gPlayer.unk212) / d;
            }
            break;
        case 0x31: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 0x32: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 0x35: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 0x36: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 0x37: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 0x33: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 0x34: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * gPlayer.unk210) >> 12;
        a->unkCC[2] += (v.vz * gPlayer.unk210) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (gPlayer.unk212 < d) {
            a->unkCC[0] = (a->unkCC[0] * gPlayer.unk212) / d;
            a->unkCC[2] = (a->unkCC[2] * gPlayer.unk212) / d;
        }
        break;
    case 0x31:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 0x32:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 0x35:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 0x36:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 0x37:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 0x33:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 0x34:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    case 0x38:
        e = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        k = e - gPlayer.unk210;
        if (k <= 0) {
            a->unkCC[2] = 0;
            a->unkCC[0] = 0;
        } else {
            a->unkCC[0] = (a->unkCC[0] * k) / e;
            a->unkCC[2] = (a->unkCC[2] * k) / e;
        }
        break;
    }
    if (func_8004F080((void *)&a->motion, (void *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

JTBL_PAD();

/* The player actor boosting: unk3C 0x81 holds it (unk36 bit 4) for its timer; the boost button (unless
   unk20 bit 0) thrusts it up by 0x208 to at most 0x20A, spending what func_8007A19C does; otherwise it
   falls by 0x100 to 0x2580. The move directions are the walk's (func_8007F9D8), at rates 0x20C / 0x20E. */
void func_8007B548(Actor *a) {
    SVECTOR v;
    s32 d;

    func_800784F8((void *)a, 0x190, 0xA0, 0x1F4);
    if (a->unk3C == 0x81) {
        if (a->timer != 0) {
            a->timer--;
            goto fall;
        }
        a->unk36 &= ~0x10;
    }
    func_80079798((void *)a, gPlayer.unk214, gPlayer.unk216);
    if ((gPlayer.unk8 & gPlayer.unk29A) && !(gPlayer.unk20 & 1)) {
        a->unkCC[1] -= gPlayer.unk208;
        func_8007A19C((void *)a);
        func_8007A058((u8 *)a);
    } else {
    fall:
        a->unkCC[1] += 0x100;
        if (a->unkCC[1] > 0x2580) {
            a->unkCC[1] = 0x2580;
        }
        func_8007A02C((void *)a);
    }
    if (a->unkCC[1] < -gPlayer.unk20A) {
        a->unkCC[1] = -gPlayer.unk20A;
    }
    switch (a->unk3C) {
    case 0x41:
#ifdef AC_NATIVE
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = Ac1_MoveVector(0, (u16)gPlayer.unk8, &fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (gPlayer.unk20C * mag) / 4096;
                s32 target_max = (gPlayer.unk20E * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - gPlayer.unk20C;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 0x41:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * gPlayer.unk20C) >> 12;
            a->unkCC[2] += (v.vz * gPlayer.unk20C) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (gPlayer.unk20E < d) {
                a->unkCC[0] = (a->unkCC[0] * gPlayer.unk20E) / d;
                a->unkCC[2] = (a->unkCC[2] * gPlayer.unk20E) / d;
            }
            break;
        case 0x42: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 0x43: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 0x44: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 0x45: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 0x46: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 0x47: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 0x48: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * gPlayer.unk20C) >> 12;
        a->unkCC[2] += (v.vz * gPlayer.unk20C) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (gPlayer.unk20E < d) {
            a->unkCC[0] = (a->unkCC[0] * gPlayer.unk20E) / d;
            a->unkCC[2] = (a->unkCC[2] * gPlayer.unk20E) / d;
        }
        break;
    case 0x42:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 0x43:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 0x44:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 0x45:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 0x46:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 0x47:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 0x48:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    default:
        func_800143B8((Sub8004DE88 *)a->unkCC, gPlayer.unk20C >> 2, gPlayer.unk20E, (Sub8004DE88 *)a->unkCC);
        break;
    }
    if (func_8004F080((void *)&a->motion, (void *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

void func_8007B868(Obj8007618C *arg0) {
    if (arg0->unkCC.unk6 == 0) {
        arg0->unk36 &= 0xFFEF;
    } else {
        arg0->unkCC.unk6--;
    }
    if (func_8004F080(&arg0->unk64, &arg0->unk8) == 0) {
        if (arg0->unk50 != NULL) {
            arg0->unk50(arg0, arg0->unk41);
        }
    }
}

void func_8007B8E8(Obj8007618C *arg0, s32 arg1) {
    if (arg0->unk3D != 0xB0) {
        func_8004DE88(&arg0->unk64, &arg0->unkCC);
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 <<= 7;
        arg0->unkCC.unk4 <<= 7;
    }
    arg0->unk15C &= D_8004125E;
    func_800775B8(arg0, arg1, 1, 0x200, &arg0->unkCC, func_8007B548);
    arg0->unk3C = 0x41;
    arg0->unk41 = 0x41;
}

void func_8007B994(Obj8007618C *arg0, s32 arg1, s8 arg2) {
    Sub8004DE88 *rect;
    s32 val;

    rect = &arg0->unkCC;
    func_8004DE88(&arg0->unk64, rect);
    arg0->unkCC.unk0 <<= 6;
    arg0->unkCC.unk4 <<= 6;
    func_8007732C(arg0, arg1, 1, 0x200, rect, func_8007B160);
    val = arg2;
    arg0->unk3C = val;
    arg0->unk41 = arg2;
}

void func_8007BA2C(void) {
    Elem8007BA2C *p;
    s32 i;

    p = D_80041024;
    i = 8;
    do {
        p->unk0 = 0;
        p->unkC.unk2 = 0;
        p->unkC.unk0 = 0;
        p++;
    } while (--i != 0);
    D_80041020 = 0;
    D_80040FC4 = 0;
    D_80040FCE = 0;
    D_80040FCC = 0;
    D_80040FCA = 0;
    D_80040FC8 = D_800411C0;
}

/* A held gun's sight: the targets near where it points (func_80073F38) rank for the player's first
   marker (func_800743A0), which keeps its target if still in reach and otherwise starts over. In its
   angles (w->unk1C, unk1E) the lock counts up by the target's speed and leads it (func_80015258), with
   a sound as it lands (bit 3 of pos.pad); the aim's angles go to the actor's motion. */
void func_8007BA98(Actor *a, WeaponSpec *w, s32 arg2, s32 arg3, s32 arg4) {
    Marker buf[0x10];
    SVECTOR c;
    Marker *m;
    Marker *best;
    SVECTOR *pos;
    SVECTOR *lead;
    u16 old;
    s32 n;
    s32 k;
    u16 u;
    s32 t;
    s32 d;

    gPlayer.unk80 = m = gPlayer.marks;
    old = m->pos.pad;
#ifdef AC_NATIVE
    if (func_800745D0((Obj8007618C *)a, (uptr)&c, w->parts[0], w->parts[1], 1, 0) != 0) {
#else
    if (((s32 (*)())func_800745D0)(a, &c, w->parts[0], w->parts[1], 1, 0) != 0) {
#endif
        n = func_80073F38(&c, a->unk10.vy, gPlayer.unk220, arg4, a->unk36, w->unk14, -w->unk18, w->unk18, -w->unk1A,
                          w->unk1A, buf);
        if (n != 0) {
            best = func_80015440(buf, n, 0x30, func_800743A0, m->target);
            if (m->target == best->target) {
                best->vel.vx = best->pos.vx - m->pos.vx;
                best->vel.vy = best->pos.vy - m->pos.vy;
                best->vel.vz = best->pos.vz - m->pos.vz;
                m->pos.vx = best->pos.vx;
                m->pos.vy = best->pos.vy;
                m->pos.vz = best->pos.vz;
                m->rel.vx = best->rel.vx;
                m->rel.vy = best->rel.vy;
                m->rel.vz = best->rel.vz;
                *(SVECTOR *)m->unk20 = m->pos;
                lead = (SVECTOR *)m->unk20;
                m->pos.pad = best->pos.pad;
                m->val = best->val;
                pos = &m->pos;
                if (m->rel.pad < 0x4000) {
                    m->rel.pad++;
                }
                if ((m->pos.pad & 2) && best->rel.vx >= -w->unk1C && best->rel.vx <= w->unk1C
                    && best->rel.vy >= -w->unk1E && best->rel.vy <= w->unk1E) {
                    m->pos.pad |= 4;
                    d = SquareRoot0(best->vel.vx * best->vel.vx + best->vel.vy * best->vel.vy
                                    + best->vel.vz * best->vel.vz);
                    t = (d * w->unk20) >> 8;
                    t = (t * m->val) >> 15;
                    m->unk26 = t - m->unk8;
                    if (m->unk26 <= 0) {
                        m->unk8 = t + 0x20;
                        k = m->unkA >> 2;
                        if (k > 8) {
                            k = 8;
                        }
                        func_80015258(&c, &a->unk10, arg2, pos, &best->vel, lead, &m->rel, k);
                        m->rel.vx -= gPlayer.unk220;
                        m->unk26 = t - m->unkA;
                        if (m->unkA < 0x4000) {
                            m->unkA++;
                        }
                        if (m->unkA >= t) {
                            m->pos.pad |= 8;
                            if (!(old & 8)) {
                                func_8004CFF4(0x2A, 0x64);
                            }
                            goto done;
                        }
                    } else {
                        m->unk26 += t;
                        if (m->unk8 < 0x4000) {
                            m->unk8++;
                        }
                        m->unkA = 0;
                    }
                } else {
                    m->unkA = 0;
                    m->unk8 = 0;
                }
                if (!(D_801A5DC4 & 1)) {
                    func_8004CFF4(0x2E, 0x64);
                }
            } else {
                *m = *best;
                m->vel = D_80039C78;
                *(SVECTOR *)m->unk20 = m->pos;
                m->y = 0;
                m->x = 0;
                m->unkA = 0;
                m->unk8 = 0;
                m->rel.pad = 0;
                m->pos.pad &= ~8;
            }
        done:
            if (m->pos.pad & 2) {
                if (arg3 != 0) {
                    a->motion.unk12.vx = m->rel.vx + gPlayer.unk220;
                    a->motion.unk12.vy = -m->rel.vy;
                    a->motion.unk12.vz = 0;
                } else {
                    a->motion.unk12.vx = m->rel.vx + gPlayer.unk220;
                    a->motion.unk12.vz = -m->rel.vy;
                    a->motion.unk12.vy = 0;
                }
                return;
            }
        }
    }
    a->motion.unk12.vx = gPlayer.unk220;
    a->motion.unk12.vy = a->motion.unk12.vz = 0;
    m->target = NULL;
}

/* A missile launcher's sight: the markers follow the targets near where it points (func_80073F38),
   dropping those outside its angles and giving the first new one to every free marker; a jammed target
   (unk38 bit 3) can shake off a lock at random. While it has locks to spare the best marker (func_8007449C)
   draws the sight (aim) toward it, and when they meet its count runs up to a lock, with a sound. */
void func_8007C02C(Actor *a, WeaponSpec *w, WeaponRow *t) {
    Marker buf[0x10];
    SVECTOR c;
    SVECTOR unused; /* retail keeps these bytes and never touches them */
    s32 key[2];
    SVECTOR ang;
    SVECTOR dir;
    Marker *m;
    Marker *p;
    s32 n;
    s32 i;
    s32 j;
    s32 total;
    s32 turn;
    s32 d;

#ifdef AC_NATIVE
    if (func_800745D0((Obj8007618C *)a, (uptr)&c, w->parts[0], w->parts[1], 1, 0) != 0
#else
    if (((s32 (*)())func_800745D0)(a, &c, w->parts[0], w->parts[1], 1, 0) != 0
#endif
        && (n = func_80073F38(&c, a->unk10.vy, gPlayer.unk220, gPlayer.unk286, a->unk36, w->unk14, -w->unk1C, w->unk1C,
                              -w->unk1E, w->unk1E, buf)) != 0) {
        for (m = gPlayer.marks, i = 8; i != 0; i--) {
            if (m->target != NULL) {
                if (m->rel.vy < -w->unk1A || m->rel.vy > w->unk1A || m->rel.vx < -w->unk18 || m->rel.vx > w->unk18) {
                    m->target = NULL;
                }
            }
            m++;
        }
        for (m = gPlayer.marks, i = 8; i != 0; i--) {
            if (m->target != NULL) {
                p = buf;
                j = n;
                do {
                    if (m->target == p->target) {
                        m->val = p->val;
                        m->pos.vx = p->pos.vx;
                        m->pos.vy = p->pos.vy;
                        m->pos.vz = p->pos.vz;
                        m->rel.vx = p->rel.vx;
                        m->rel.vy = p->rel.vy;
                        m->rel.vz = p->rel.vz;
                        m->pos.pad = (m->pos.pad & ~3) | (p->pos.pad & 3);
                        p->target = NULL;
                        goto next;
                    }
                    p++;
                } while (--j != 0);
                m->target = NULL;
            }
        next:
            m++;
        }
        p = buf;
        j = n;
        do {
            if (p->target != NULL && (p->pos.pad & 2)) {
                for (m = gPlayer.marks, i = 8; i != 0; i--) {
                    if (m->target == NULL) {
                        m->target = p->target;
                        m->val = p->val;
                        m->pos = p->pos;
                        m->rel = p->rel;
                        m->y = 0;
                        m->x = 0;
                        m->unk26 = 0;
                        m->unkA = 0;
                        m->unk8 = 0;
                    }
                    m++;
                }
                break;
            }
            p++;
        } while (--j != 0);
        total = 0;
        for (p = gPlayer.marks, i = 8; i != 0; i--) {
            if (p->target != NULL) {
                if (rand() < 0xCCD && (s32 *)p->target >= D_801A26B8 && (s32 *)p->target <= &D_801A26B8[0x564]
                    && (((Actor *)p->target)->unk38 & 8)) {
                    p->unk26 = 0;
                    p->pos.pad &= ~0x18;
                }
                if (p->pos.pad & 8) {
                    total += p->unk26;
                }
            }
            p++;
        }
        if (total >= w->unk22 || total >= w->ammo) {
            gPlayer.aim.pad = 0;
            gPlayer.unk22 = 0;
            return;
        }
        gPlayer.unk22 = w->unk22 - total;
#ifdef AC_NATIVE
        key[0] = gPlayer.unk80 != NULL ? (s32)gPlayer.unk80->target : 0;
        key[1] = (s32)gPlayer.unk24;
        p = func_80015440(gPlayer.marks, 8, 0x30, func_8007449C, key);
        if (gPlayer.unk80 == NULL || gPlayer.unk80->target != p->target) {
            gPlayer.unk24 = NULL;
        }
#else
        key[0] = (s32)gPlayer.unk80->target;
        key[1] = (s32)gPlayer.unk24;
        p = func_80015440(gPlayer.marks, 8, 0x30, func_8007449C, key);
        if (gPlayer.unk80->target != p->target) {
            gPlayer.unk24 = NULL;
        }
#endif
        gPlayer.unk80 = p;
        if (p->target != NULL && (p->pos.pad & 2) && p->unk26 < 6) {
            turn = (w->unk20 * 3) >> 4;
            gPlayer.aim.vx = func_800132CC(gPlayer.aim.vx, p->rel.vx, turn);
            gPlayer.aim.vy = func_800132CC(gPlayer.aim.vy, p->rel.vy, turn);
            ang.vx = -gPlayer.unk220 - gPlayer.aim.vx;
            ang.vy = a->unk10.vy + gPlayer.aim.vy;
            func_80014774(&ang, &dir);
            d = SquareRoot0((p->pos.vx - c.vx) * (p->pos.vx - c.vx) + (p->pos.vy - c.vy) * (p->pos.vy - c.vy)
                            + (p->pos.vz - c.vz) * (p->pos.vz - c.vz));
            gPlayer.aimAt.vx = c.vx + ((d * dir.vx) >> 12);
            gPlayer.aimAt.vy = c.vy + ((d * dir.vy) >> 12);
            gPlayer.aimAt.vz = c.vz + ((d * dir.vz) >> 12);
            gPlayer.aim.pad = 1;
            if ((*(s32 *)&gPlayer.aim & 0x0FFF0FFF) == (*(s32 *)&p->rel & 0x0FFF0FFF)) {
                if (p->unk8 > w->unk9) {
                    p->pos.pad |= 0x18;
                    if (p->unk26 < 6) {
                        p->unk26++;
                        func_8004CFF4(gPlayer.unk22 == 1 ? 0x2C : 0x2B, 0x64);
                    }
                    gPlayer.aim.vx = gPlayer.unk220;
                    gPlayer.aim.vy = gPlayer.aim.vz = gPlayer.aim.pad = 0;
                    p->unk8 = 0;
                } else {
                    *(s16 *)((u8 *)p + 8) = p->unk8 + 1;
                    if (!(D_801A5DC4 & 3)) {
                        func_8004CFF4(0x2F, 0x64);
                    }
                }
            }
        } else {
            gPlayer.aim.pad = 0;
        }
    } else {
        func_8007BA2C();
        gPlayer.unk22 = w->unk22;
    }
}

/* Takes a weapon's cost from the ammunition counter when it has one (flag 0x20): 0 when it cannot pay. */
s32 func_8007C730(u8 *w) {
    u16 n;
    u16 c;

    if (w[0x24] & 0x20) {
        if (*(u16 *)((u8 *)&D_80040FB8 + 8) & 1) {
            return 0;
        }
        n = *(u16 *)((u8 *)&D_80040FB8 + 6);
        c = *(u16 *)(w + 0x12);
        if (n < c) {
            return 0;
        }
        *(u16 *)((u8 *)&D_80040FB8 + 6) = n - c;
    }
    return 1;
}

void func_8007C790(Obj8007618C *arg0) {
    arg0->unk15C &= D_8004125E;
    func_8004ED5C(&arg0->unk64);
}

/* A gun's step (weapon spec w; its row picks the shot's table and speed): it aims (func_8007BA98),
   clears its parts' flash bits, and when its motion has run out and its wait is over fires a volley of
   1, 2 or 4 with the fire buttons (0x29C), alternating its pairs of parts, each shot along the sight's
   angles once locked and otherwise along the part. Then it recoils (unkB) and waits. */
void func_8007C7C8(Actor *a, WeaponSpec *w) {
    SVECTOR seg[2];
    SVECTOR unused;
    SVECTOR ang;
    SVECTOR r;
    Marker *P;
    GunKind *t;
    s32 n;
    s32 row;
    s32 idx;
    s32 speed;
#ifdef AC_NATIVE
    s32 snd = 0;
#else
    s32 snd;
#endif
    s32 p0;
    s32 p1;
    s32 m;

    n = 1;
    row = w->row;
    switch (w->unk9 & 3) {
    case 1:
        n = 2;
        break;
    case 2:
        n = 4;
        break;
    }
    idx = row >= 0x14;
    if (row >= 0x28) {
        idx = 2;
    }
    if (row >= 0x3C) {
        idx = 3;
    }
    switch (idx) {
    case 0:
        t = &D_8008E530[row];
        speed = t->speed;
        break;
    case 1:
        speed = D_8008FC48[row - 0x14].speed;
        break;
    case 2:
        speed = D_8008FEE8[row - 0x28].speed;
        break;
    case 3:
        speed = D_8008FB58[row - 0x3C].speed;
        break;
    }
    if (!(w->flags & 4)) {
        func_8007BA98(a, w, speed, w->unk9 & 8, gPlayer.unk286);
    } else {
        a->motion.unk12.vx = gPlayer.unk220;
        a->motion.unk12.vy = a->motion.unk12.vz = 0;
        gPlayer.marks[0].target = NULL;
    }
    a->motion.unk12.pad = (s8)w->unkA;
    a->unk148 &= 0xFF0F;
    a->unk15C &= ~((1 << w->parts[1]) | (1 << w->parts[3]));
    if (a->motion.unk1 == 0xFF) {
        if (a->unk3F == 0) {
            if ((gPlayer.unk8 & gPlayer.unk29C) && w->ammo != 0) {
                snd = 0;
                while (--n != -1) {
                    if (func_8007C730((Charge8007B27C *)w) == 0) {
                        return;
                    }
                    if (!(n & 1)) {
                        p0 = w->parts[0];
                        p1 = w->parts[1];
                    } else {
                        p0 = w->parts[2];
                        p1 = w->parts[3];
                    }
                    a->unk15C |= 1 << p1;
                    P = gPlayer.marks;
                    m = n & 2;
                    if ((w->unk9 & 4) || (P->target != NULL && (P->pos.pad & 8))) {
#ifdef AC_NATIVE
                        if (func_800745D0((Obj8007618C *)a, (uptr)seg, p0, p1, 1, m) == 0) {
#else
                        if (((s32 (*)())func_800745D0)(a, seg, p0, p1, 1, m) == 0) {
#endif
                            goto next;
                        }
                        ang.vx = -gPlayer.unk220 - P->rel.vx;
                        ang.vy = a->unk10.vy + P->rel.vy;
                        func_80014774(&ang, &seg[1]);
                    } else {
#ifdef AC_NATIVE
                        if (func_800745D0((Obj8007618C *)a, (uptr)seg, p0, p1, 2, m, m + 1) == 0) {
#else
                        if (((s32 (*)())func_800745D0)(a, seg, p0, p1, 2, m, m + 1) == 0) {
#endif
                            goto next;
                        }
                        seg[1].vx -= seg[0].vx;
                        seg[1].vy -= seg[0].vy;
                        seg[1].vz -= seg[0].vz;
                    }
                    if (row >= 0x46) {
                        func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &ang);
                        func_80087DEC((uptr)a, (void *)seg, (uptr)&seg[1], &w->unk24, row - 0x46, 0x34, &ang);
                    } else if (row >= 0x3C) {
                        func_8008840C((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, row - 0x3C);
                    } else if (row >= 0x28) {
                        func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                        func_8008915C((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, row - 0x28, 0x31, &r);
                    } else if (row >= 0x14) {
                        func_800889B4((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, row - 0x14);
                    } else {
                        if (snd != 0xFF) {
                            snd = t->snd;
                        }
                        func_80085E98((s32)a, &w->unk24, seg, &seg[1], t->speed, w->unk16, t->unk10, &t->col, t->unkC,
                                      t->unkE, 0, &t->unk0, &t->unk4, t->jitter, snd);
                        snd = 0xFF;
                    }
                    func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 1, a);
                next:
                    if (--w->ammo == 0) {
                        break;
                    }
                }
                a->motion.unk1 = w->unkB;
                a->motion.time = 0;
                a->unk3F = w->wait;
                a->unk148 |= 0xF0;
                a->flash[0] = 0xB4;
                a->flash[1] = 0xA0;
                a->flash[2] = 0x8C;
            }
        } else {
            a->unk3F--;
        }
    }
}

/* Fires up to n missiles from the parts arg4 / arg5 of a at the first locked marker, while the ammo
   lasts: each along the barrel (func_800745D0's segment) plus a quarter of the marker's lead and a
   random spread, carrying the actor's speed; the shot goes to the player's unk24 if the marker is
   its most-locked. Returns the marker, or NULL with none or no barrel. */
Marker *func_8007CD74(Actor *a, WeaponSpec *w, WeaponRow *t, s32 n, s32 arg4, s32 arg5) {
    SVECTOR seg[2];
    SVECTOR d;
    SVECTOR r;
    SVECTOR ang;
    SVECTOR dir;
    SVECTOR pos;
    Marker *m;
    s32 i;
    s32 first;
    Obj80085500 *shot;

    first = 1;
    if (n == 0) {
        return NULL;
    }
    i = 8;
    m = gPlayer.marks;
    for (; i != 0; i--) {
        if (m->target != NULL && (m->pos.pad & 8) && m->unk26 != 0) {
            goto found;
        }
        m++;
    }
    return NULL;
found:
    while (--n != -1) {
        if (w->ammo != 0) {
            w->ammo--;
#ifdef AC_NATIVE
            if (func_800745D0((Obj8007618C *)a, (uptr)seg, arg4, arg5, 2, n * 2, n * 2 + 1) != 0) {
#else
            if (((s32 (*)())func_800745D0)(a, seg, arg4, arg5, 2, n * 2, n * 2 + 1) != 0) {
#endif
                func_80014AE4(seg[1].vx - seg[0].vx, seg[1].vy - seg[0].vy, seg[1].vz - seg[0].vz, &r);
                d.vx = a->unk8.vx - a->prev.vx;
                d.vy = (a->unk8.vy - a->prev.vy) >> 2;
                d.vz = a->unk8.vz - a->prev.vz;
                ang.vx = (t->spreadX >> 1) - (r.vx + (m->rel.vx >> 2) + func_80014D78(t->spreadX));
                ang.vy = r.vy + (m->rel.vy >> 2) + func_80014D78(t->spreadY) - (t->spreadY >> 1);
                ang.vz = 0;
                if (w->row == 6) {
                    ang.vx += 0xC0;
                }
                func_80014774(&ang, &dir);
                func_80014338(&dir, 0x64, &pos);
                pos.vx += d.vx;
                pos.vy += d.vy;
                pos.vz += d.vz;
                ang.pad = first;
                ang.vx = -ang.vx;
                shot = func_800862E8((uptr)a, &w->unk24, (uptr)seg, &ang, &pos, 0x30, t->kind, t->unk1, m->target);
                first = 0;
                if (gPlayer.unk80 == m) {
                    gPlayer.unk24 = (EffHead *)shot;
                }
            } else {
                return NULL;
            }
        }
    }
    return m;
}

/* A missile launcher's step (weapon spec w, its row of D_8008E610): idle, it aims (func_8007C02C)
   and, with the fire buttons (the player's 0x29C) or a lock-without-button weapon, takes the
   markers' locks (four frames each; the most-locked marker kept at 0x80); while firing, every
   fourth frame it fires from both of its pairs (func_8007CD74) and spends a lock on the marker
   hit; then it waits w[0x23] frames. */
void func_8007D068(Actor *a, WeaponSpec *w) {
    WeaponRow *t;
    Marker *m;
    Marker *r;
    Marker *best;
    s32 max;
    s32 i;

    t = &D_8008E610[w->row];
    a->motion.unk12 = D_80039C78;
    a->motion.unk12.pad = (s8)w->unkA;
    if (a->unk3F == 0) {
        if (a->unk3E == 0) {
            if (gPlayer.unk24 != NULL && gPlayer.unk24->pos.pad == -1) {
                gPlayer.unk24 = NULL;
            }
            func_8007C02C(a, w, t);
            best = NULL;
            if ((gPlayer.unk8 & gPlayer.unk29C) || (gPlayer.unk22 == 0 && (w->flags & 0x80))) {
                max = 0;
                for (i = 8, m = gPlayer.marks; i != 0; i--) {
                    if (m->target != NULL && (m->pos.pad & 8)) {
                        if (max < m->unk26) {
                            best = m;
                            max = m->unk26;
                        }
                        a->unk3E += m->unk26;
                    }
                    m++;
                }
                if (a->unk3E != 0) {
                    gPlayer.unk24 = NULL;
                    gPlayer.unk80 = best;
                    a->unk3E *= 4;
                }
            }
        } else {
            if ((a->unk3E & 3) == 0) {
                r = func_8007CD74(a, w, t, t->n[0], w->parts[0], w->parts[1]);
                func_8007CD74(a, w, t, t->n[1], w->parts[2], w->parts[3]);
                if (r != NULL) {
                    func_80089F7C((s32)gPlayer.marks[0].target, 2, a);
                    if (--r->unk26 == 0) {
                        r->pos.pad &= ~8;
                    }
                }
            }
            if (--a->unk3E == 0) {
                a->unk3F = w->wait;
            }
        }
    } else {
        a->unk3F--;
    }
}

/* A shoulder cannon's step. Unless the build stands to fire (unk27A), the player kneels first (motion
   unk1A, set from unkA once the fire button is pressed). Then, its chain aimed, it sights (func_8007BA98)
   and fires by its row: it spends a round, kicks the actor back by its recoil, and starts the wait. */
void func_8007D2F8(Actor *a, WeaponSpec *w) {
    SVECTOR seg[2];
    SVECTOR r;
    SVECTOR lead;
    CannonRow *t;
    ModelInst *inst;
    ModelInfo *model;
    AnimChain *c;
    AnimPart *part;
    s32 recoil;
    s32 kicked;
    s32 life;

    t = &D_8008E658[w->row];
    a->motion.unk12.pad = -1;
    func_8007A140((Obj8007618C *)a, (Obj8007A108 *)w);
    if (gPlayer.unk27A != 1 && gPlayer.unk27A != 3 && a->unk3D == 0xC0) {
        func_8007BA2C();
        a->motion.unk12.vx = a->motion.unk12.vy = a->motion.unk12.vz = 0;
        if (gPlayer.unk27A == 2) {
            a->motion.unk12.pad = (s8)w->unkA;
        }
    } else if (gPlayer.unk27A != 0
               || (a->unk3C == 0x22 && a->motion.mode == gPlayer.unk1A
                   && func_8004EBF8((void *)&a->motion) != 0)) {
        a->motion.unk12.pad = (s8)w->unkA;
        func_8007A140((Obj8007618C *)a, (Obj8007A108 *)w);
        inst = a->model;
        if (inst != NULL && inst->chain == (s8)w->unkA) {
            model = D_801A6134[a->unk8.pad];
            c = (AnimChain *)((u8 *)model + ((s32 *)((u8 *)model + model->chains))[(s8)w->unkA]);
            part = &inst->parts[c[3].n];
            if (!(part->flags & 4)) {
                func_8007BA98(a, w, t->speed, 1, gPlayer.unk286);
                if ((a->motion.mode == gPlayer.unk1A && func_8004EBF8((void *)&a->motion) != 0)
                    || gPlayer.unk27A != 0) {
                    if (a->motion.unk1 == 0xFF && a->unk3F == 0 && w->ammo != 0
                        && ((t->trigger == 0 && (gPlayer.unk8 & gPlayer.unk29C) && !(gPlayer.unkC & gPlayer.unk29C))
                            || (t->trigger == 1 && (gPlayer.unk8 & gPlayer.unk29C)))
                        && func_8007C730((Charge8007B27C *)w) != 0) {
                        w->ammo--;
#ifdef AC_NATIVE
                        if (func_800745D0((Obj8007618C *)a, (uptr)seg, w->parts[0], w->parts[1], 2, 0, 1) != 0) {
#else
                        if (((s32 (*)())func_800745D0)(a, seg, w->parts[0], w->parts[1], 2, 0, 1) != 0) {
#endif
                            seg[1].vx -= seg[0].vx;
                            seg[1].vy -= seg[0].vy;
                            seg[1].vz -= seg[0].vz;
                            VectorNormalSS(&seg[1], &seg[1]);
                            if (gPlayer.unk27A == 3 && a->unk3D == 0x10) {
                                kicked = 0;
                            } else {
                                recoil = (gPlayer.unk21C * t->recoil) >> 8;
                                kicked = 1;
                                if (recoil != 0) {
                                    a->unkCC[0] -= (seg[1].vx * recoil) >> 6;
                                    a->unkCC[1] -= (seg[1].vy * recoil) >> 6;
                                    a->unkCC[2] -= (seg[1].vz * recoil) >> 6;
                                    if (a->unk3D == 2 || a->unk3D == 3) {
                                        func_80081088((void *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
                                    }
                                }
                            }
                            switch (w->row) {
                            case 0:
                                func_80085E98((s32)a, &w->unk24, seg, &seg[1], t->speed, w->unk16, 7, &D_8008EC24, 0x14,
                                              3, 0x78, &D_8008EC28, &D_8008EC2C, 0, 4);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 1, a);
                                break;
                            case 1:
                                func_800889B4((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, 6);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 1, a);
                                break;
                            case 2:
                                func_800889B4((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, 7);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 3, a);
                                break;
                            case 3:
                                seg[1].vx = (seg[1].vx * 75) >> 9;
                                seg[1].vy = (seg[1].vy * 75) >> 9;
                                seg[1].vz = (seg[1].vz * 75) >> 9;
                                if (gPlayer.marks[0].target != NULL) {
                                    life = func_80015258(seg, NULL, 0x258, &gPlayer.marks[0].pos, &gPlayer.marks[0].vel,
                                                         &lead, NULL, 8);
                                } else {
                                    life = (s16)(w->unk16 / 600);
                                }
                                func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                                func_80086448((s32)a, &w->unk24, (void *)seg, &r, &seg[1], 0x31, 0, life);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 3, a);
                                break;
                            case 4:
                                func_800889B4((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, 5);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 1, a);
                                break;
                            case 5:
                                func_8008840C((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, 1);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 3, a);
                                break;
                            case 6:
                                func_80014AE4(seg[1].vx, seg[1].vy, seg[1].vz, &r);
                                func_8008915C((s32)a, (void *)seg, &seg[1], &w->unk24, w->unk16, 3, 0x31, &r);
                                func_80089F7C((Obj8007618C *)gPlayer.marks[0].target, 3, a);
                                break;
                            default:
                                goto shot;
                            }
                            if (kicked != 0 && a->unk50 != NULL) {
                                a->unk50(a, a->mode);
                            }
                            func_8007A108((Obj8007618C *)a, (Obj8007A108 *)w);
                        }
                    shot:
                        a->motion.unk1 = w->unkB;
                        a->motion.time = 0;
                        a->unk3F = w->wait;
                    }
                }
                if (a->unk3F == 0 && gPlayer.unk27A == 0
                    && (gPlayer.unk8 & (gPlayer.unk29A | gPlayer.unk290 | gPlayer.unk292 | gPlayer.unk2A0 | gPlayer.unk2A4))) {
                    a->unk3C = 0x23;
                    a->unk36 |= 0x10;
                }
            }
        }
    } else if (a->unk3C != 0x22) {
        gPlayer.marks[0].target = NULL;
        if ((gPlayer.unk8 & gPlayer.unk29C) && !(gPlayer.unkC & gPlayer.unk29C) && a->unk3D != 0xC0 && a->unk3D != 0xB0) {
            gPlayer.unk1A = w->unkA + 0x2A;
            a->unk18.vx = a->unk18.vy = a->unk18.vz = 0;
            a->unk3C = 0x22;
            a->unk36 |= 0x10;
        }
    }
    if (a->unk3F != 0) {
        if (a->unk3F >= 0x14) {
            func_8007A160((Obj8007618C *)a, (Obj8007A108 *)w);
        } else {
            func_8007A17C((Obj8007618C *)a, (Obj8007A108 *)w);
        }
        if (a->motion.unk1 == 0xFF) {
            a->unk3F--;
        }
    }
}

/* The player's actor is hit. Shielded, its charge pays; otherwise the
   hit sets the flash and damages it unless dying. A hit with force pushes it: while turning it just takes the new
   velocity, otherwise a stagger from the side it came from (a heavy one in the air or when thrown up), its velocity added. */
void func_8007DB98(Actor *a, u8 *hit, SVECTOR *dir, SVECTOR *target, s32 dmg) {
    SVECTOR v;
    s32 m;
    s32 k;

    if (D_8019F524 & 0x400) {
        if (a->hp != 0) {
            a->hp += dmg;
        }
    } else {
        gPlayer.unk250 = 0x28;
        if (a->hp == 0 && a->unk40 != 0xFE) {
            func_80075418(a, hit, dmg, 0x28, 0x100);
        }
    }
    if (hit[4] != 0) {
        a->unk148 = 0;
        a->unk15C = 0;
        k = func_80075798(a, hit, dir, target, 0xCCC, &v);
        v.vx <<= 6;
        v.vy <<= 6;
        v.vz <<= 6;
        if (a->unk3C == 0x22) {
            *(SVECTOR *)a->unkCC = v;
            func_80077170(a, gPlayer.unk1A, 1, (SVECTOR *)a->unkCC, func_80079EF4);
        } else {
            k = ((k - 0x200) & 0xFFF) >> 10;
            if (a->unk3D == 0xC0 || v.vy < -0x1D) {
                switch (k) {
                case 0:
                    m = 0x29;
                    break;
                case 1:
                    m = 0x2B;
                    break;
                case 2:
                    m = 0x2A;
                    break;
                case 3:
                    m = 0x2C;
                    break;
                }
                a->unk3C = 0x81;
                a->unk36 |= 0x10;
                a->unkCC[0] += v.vx;
                a->unkCC[1] += v.vy >> 1;
                a->unkCC[2] += v.vz;
                func_800778B8((void *)a, m, 0x400, (Sub8004DE88 *)a->unkCC, func_80075750((void *)a, hit[4]),
                              func_8007B548);
            } else {
                switch (k) {
                case 0:
                    m = 0x25;
                    break;
                case 1:
                    m = 0x27;
                    break;
                case 2:
                    m = 0x26;
                    break;
                case 3:
                    m = 0x28;
                    break;
                }
                a->unk3C = 0x80;
                a->motion.mode = 0xFF;
                a->unk36 |= 0x10;
                v.vx = a->unkCC[0] + v.vx;
                v.vy = a->unkCC[1] + v.vy;
                v.vz = a->unkCC[2] + v.vz;
                func_8007790C(a, m, 1, 0x400, &v, func_80075750((void *)a, hit[4]), func_8007B868);
            }
        }
    }
}

void func_8007DF08(void) {
    Elem8007DF08 *e;

    e = &D_80040FB8.unk2C2[D_80040FB8.unk0];
    D_800411B8 = ((u32)(e->unk7 * 5) >> 5) + 1;
    D_800411BA = ((e->unk8 * 15) >> 5) + 1;
    D_800411BC = ((e->unk9 * 75) >> 5) + 1;
}

/* The player actor's step, each frame: dying, it burns (func_800754D0). Alive, its interceptor may
   shoot down the nearest missile in its view; its charge burns while boosting and recovers otherwise;
   the change button cycles its weapons; its weapon steps by kind (gun, launcher, cannon); and the blade
   button aims at the nearest target and starts the lunge (motion 0x20, or 0x21 in the air). */
/* The player actor's step, each frame: dying, it burns (func_800754D0). Alive, its interceptor may
   shoot down the nearest missile in its view; its charge burns while boosting and recovers otherwise;
   the change button cycles its weapons; its weapon steps by kind (gun, launcher, cannon); and the blade
   button aims at the nearest target and starts the lunge (motion 0x20, or 0x21 in the air). */
/* The player actor's step, each frame: dying, it burns (func_800754D0). Alive, its interceptor may
   shoot down the nearest missile in its view; its charge burns while boosting and recovers otherwise;
   the change button cycles its weapons; its weapon steps by kind (gun, launcher, cannon); and the blade
   button aims at the nearest target and starts the lunge (motion 0x20, or 0x21 in the air). */
/* The player actor's step, each frame: dying, it burns (func_800754D0). Alive, its interceptor may
   shoot down the nearest missile in its view; its charge burns while boosting and recovers otherwise;
   the change button cycles its weapons; its weapon steps by kind (gun, launcher, cannon); and the blade
   button aims at the nearest target and starts the lunge (motion 0x20, or 0x21 in the air). */
static const CVECTOR D_8004B554 = {0xFA, 0x32, 0, 0};

void func_8007DF98(a) Actor *a; {
    union {
        u8 parts[0x60];
        struct {
            SVECTOR pos;
            SVECTOR c;
            SVECTOR ang;
            SVECTOR r;
            SVECTOR out;
        } v;
    } u;
    Marker buf[0x10];
    Elem8008223C *o;
    s32 d;
    WeaponSpec *row;
    s32 rate;
    s32 use;
    s32 k;

    func_80078598(a);
    if (a->unk40 != 0xFF) {
        *(s32 *)gPlayer.unk254 &= 0xFFFEFFFF;
        a->unk148 = 0;
        a->unk15C = 0;
        if (func_800564AC(a->model, a->unk8.pad + 0x80, (Sub8004DE88 *)&a->unk8, (Sub8004DE88 *)&a->unk10, 2, (uptr)u.parts) != 0) {
            o = (void *)u.parts;
            for (d = 2; d != 0; d--) {
                ((Obj80085500 *)func_80086F20(0, (uptr)((u8 *)o + 4), 0x29, 0x14, (rand() & 1) + 3, &D_8008EC54, &D_8019F52E,
                                              &D_8008EC5C, &D_8008EC60))->unk12 = 0x50;
                o = (void *)((u8 *)o + 0x20);
            }
        }
        if (a->unk40 != 0xFE && func_800754D0(a, &D_8008EC30) != 0) {
            a->unk40 = 0xFE;
        }
    } else {
        if (!(D_8019F524 & 0x400)) {
            if ((rand() & 0x7F) < gPlayer.unk262 || (a->unk110 & 1)) {
                Elem8008223C *hit;
                s32 min;
                s32 k0;
                s32 k1;
                s16 t0;
                s16 t1;

                hit = NULL;
                min = 0x7FFFFFFF;
#ifdef AC_NATIVE
                if (func_800745D0((Obj8007618C *)a, (uptr)&u.v.pos, gPlayer.unk2A8, gPlayer.unk2A9, 1, 0) != 0) {
#else
                if (((s32 (*)())func_800745D0)(a, &u.v.pos, gPlayer.unk2A8, gPlayer.unk2A9, 1, 0) != 0) {
#endif
                    SVECTOR *q;
                    s32 lim;
                    s32 i;
                    s32 dx;
                    s32 dy;
                    s32 dz;
                    s32 t;

                    q = (SVECTOR *)D_801AEB3C;
                    i = 0x100;
                    lim = gPlayer.unk263 << 3;
                    o = (void *)q;
                    do {
                        if (o->unk6 == 0 && ((EffHead *)o)->tick == func_80084314 && ((EffHead *)o)->life > 0
                            && (((EffHead *)o)->unk8 & 0x7FFFFFFF) != ((s32)a & 0x7FFFFFFF)) {
                            dx = q->vx - u.v.pos.vx;
                            dy = ((EffHead *)o)->pos.vy - u.v.pos.vy;
                            dz = ((EffHead *)o)->pos.vz - u.v.pos.vz;
                            if (dx >= -5000 && dx <= 5000 && dy >= -5000 && dy <= 5000 && dz >= -5000 && dz <= 5000) {
                                d = dx * dx + dz * dz;
                                if (d <= 25000000 && d < min) {
                                    func_80014AE4(dx, dy, dz, &u.v.r);
                                    t = (u.v.r.vx - gPlayer.unk220) & 0xFFF;
                                    if (t >= 0x800) {
                                        t -= 0x1000;
                                    }
                                    if (t >= -lim && t <= lim) {
                                        t = (u.v.r.vy - a->unk10.vy) & 0xFFF;
                                        if (t >= 0x800) {
                                            t -= 0x1000;
                                        }
                                        if (t >= -lim && t <= lim) {
                                            min = d;
                                            u.v.ang = u.v.r;
                                            hit = o;
                                        }
                                    }
                                }
                            }
                        }
                        o++;
                        q = (SVECTOR *)((u8 *)q + 0xE0);
                    } while (--i != 0);
                }
                if (hit != NULL) {
                    *(CVECTOR *)&u.v.r = D_8004B554;
                    if (a->unk110 == 0) {
                        a->unk110 = 0xF;
                    }
                    if (rand() < 0x800) {
                        ((Obj80085500 *)func_80085A14(0, (uptr)&u.v.pos, (SVECTOR *)hit, 4, (Vec2s *)&u.v.r, 0xA))->unk12 = 0;
                        hit->unk12 = 0;
                    } else {
                        k0 = rand() & 0x1F;
                        t0 = u.v.ang.vx + 0x10;
                        u.v.ang.vx = k0 - t0;
                        k1 = rand() & 0x1F;
                        t1 = u.v.ang.vy - 0x10;
                        u.v.ang.vy = t1 + k1;
                        func_80014774(&u.v.ang, &u.v.out);
                        u.v.out.vx = u.v.pos.vx + ((u.v.out.vx * 625) >> 9);
                        u.v.out.vy = u.v.pos.vy + ((u.v.out.vy * 625) >> 9);
                        u.v.out.vz = u.v.pos.vz + ((u.v.out.vz * 625) >> 9);
                        ((Obj80085500 *)func_80085A14(0, (uptr)&u.v.pos, &u.v.out, 4, (Vec2s *)&u.v.r, 0xA))->unk12 = 0;
                    }
                }
                a->unk110--;
            }
        }
        use = gPlayer.unk266;
        switch (a->unk3D) {
        case 0:
        case 1:
            rate = gPlayer.unk268;
            break;
        default:
            if (gPlayer.unk27A == 0 || gPlayer.unk27A == 3) {
                if (a->unk3D == 0x10 || a->unk3D == 0xB0) {
                    rate = gPlayer.unk26C;
                } else {
                    rate = gPlayer.unk268;
                }
            } else {
                switch (a->unk3D) {
                default:
                    rate = gPlayer.unk268;
                    break;
                case 0xB0:
                    if (a->unkCC[0] != 0 || a->unkCC[2] != 0) {
                        rate = gPlayer.unk26C;
                        break;
                    }
                case 0x10:
                    rate = gPlayer.unk268;
                    break;
                }
            }
            break;
        }
        if (gPlayer.unk20 & 1) {
            rate >>= 1;
        } else {
            if (gPlayer.unk1E < gPlayer.unk26A) {
                rate >>= 2;
                use >>= 2;
            }
            if ((gPlayer.unk8 & gPlayer.unk29A) && a->unk3C != 0x81 && (a->unk3D == 0xC0 || a->unk3D == 0xB0)) {
                if (a->unk3D == 0xB0) {
                    use >>= 1;
                }
                if (use < gPlayer.unk1E) {
                    gPlayer.unk1E -= use;
                } else {
                    gPlayer.unk1E = 0;
                    gPlayer.unk20 |= 1;
                }
                goto weapons;
            }
        }
        if (gPlayer.unk1E < gPlayer.unk264) {
            gPlayer.unk1E += rate;
        } else {
            gPlayer.unk1E = gPlayer.unk264;
            gPlayer.unk20 &= ~1;
        }
    weapons:
        if (gPlayer.unk2D8 != 0 && (gPlayer.unk8 & gPlayer.unk298) && !(gPlayer.unkC & gPlayer.unk298)) {
            k = gPlayer.unk2D8;
        next:
            gPlayer.unk19++;
            if (gPlayer.unk19 >= gPlayer.unk2D8) {
                gPlayer.unk19 = 0;
            }
            if (((WeaponSpec *)&gPlayer.rows[gPlayer.unk19])->ammo == 0 && --k != 0) {
                goto next;
            }
            func_8004CFF4(0x2D, 0x64);
            func_8007BA2C();
        }
        if (a->unk3F == 0 && gPlayer.unk18 != gPlayer.unk19) {
            gPlayer.unk18 = gPlayer.unk19;
            a->unk15C &= gPlayer.unk2BE;
            if (a->unk3C == 0x22 && gPlayer.unk27A == 0) {
                a->unk3C = 0x23;
                a->unk36 |= 0x10;
            }
            func_8007DF08();
            func_8007BA2C();
        }
        if (a->motion.unk1 != 0xFF) {
            func_8007C790((void *)a);
        }
        a->motion.unk12.pad = -1;
        if (a->unk3C != 0x20 && a->unk3C != 0x21) {
            if (gPlayer.unk2D8 != 0) {
                if (D_8019F524 & 0x400) {
                    goto clear;
                }
                row = (WeaponSpec *)&gPlayer.rows[gPlayer.unk18];
                switch (row->unk0) {
                case 0:
                    func_8007C7C8(a, row);
                    break;
                case 1:
                    func_8007D068(a, row);
                    break;
                case 2:
                    func_8007D2F8(a, row);
                    break;
                }
            } else if (D_8019F524 & 0x400) {
            clear:
                a->unk148 = 0;
                a->unk15C = 0;
                if (a->unk3C == 0x22 && gPlayer.unk27A == 0) {
                    a->unk3C = 0x23;
                    a->unk36 |= 0x10;
                }
            }
            if ((gPlayer.unk8 & gPlayer.unk29E) && !(gPlayer.unkC & gPlayer.unk29E)
                && func_8008A5CC(&a->unk8, &a->unk10) == 0 && (u16)gPlayer.blade.y != 0 && !(gPlayer.unk20 & 1)
                && !(a->unk36 & 0x10) && gPlayer.unk1E > gPlayer.unk26E) {
                Marker *best;
                s32 n;

                gPlayer.unk1E -= gPlayer.unk26E;
                u.v.c.vx = a->unk8.vx;
                u.v.c.vz = a->unk8.vz;
                u.v.c.vy = a->unk8.vy - (a->motion.unk8 >> 1);
                n = func_80073F38(&u.v.c, a->unk10.vy, gPlayer.unk220, 0, a->unk36, 0xBB8, -0x200, 0x200, -0x200, 0x200, buf);
                func_8007BA2C();
                gPlayer.marks[0].target = NULL;
                if (n != 0) {
                    best = func_80015440(buf, n, 0x30, func_800743A0, 0);
                    if ((best->pos.pad & 2) && (s32 *)best->target >= D_801A26B8
                        && (s32 *)best->target <= &D_801A26B8[0x564]) {
                        gPlayer.marks[0].target = best->target;
                        gPlayer.marks[0].pos = best->pos;
                    }
                }
                if (a->unk3D == 0xC0) {
                    a->unk3C = 0x21;
                    a->unk36 |= 0x10;
                } else {
                    a->unk3C = 0x20;
                    a->unk36 |= 0x10;
                }
            }
        }
    }
}

/* Sets up the player's actor: its rates from the build's bytes at 0x259-0x261 (heavier builds, class 6 and
   up, get half and double of three of them), its rows' unk10 from unkE, its hit points, side and
   first motion (func_80080D20, or func_80082BC4 for unk27A 1 and 2), and its model. */
void func_8007EAE8(Actor *a) {
    s32 n;
    PlayerRow *r;

    gPlayer.unk18 = gPlayer.unk19 = 0;
    func_8007DF08();
    func_80079728();
    gPlayer.unk1E = gPlayer.unk264;
    gPlayer.unk20 = 0;
    gPlayer.unk208 = gPlayer.unk259 * 2;
    gPlayer.unk20A = gPlayer.unk25A * 200;
    gPlayer.unk20C = gPlayer.unk25B * 14;
    gPlayer.unk20E = gPlayer.unk25C * 140;
    gPlayer.unk210 = gPlayer.unk25D * 14;
    gPlayer.unk212 = gPlayer.unk25E * 140;
    gPlayer.unk214 = (u32)(gPlayer.unk25F * 5) >> 4;
    gPlayer.unk216 = (gPlayer.unk260 * 15) >> 4;
    gPlayer.unk204 = gPlayer.unk270 * gPlayer.unk270;
    gPlayer.unk21E = gPlayer.unk261 * 4;
    gPlayer.unk4C = D_8008E684[gPlayer.unk27B];
    if (gPlayer.unk257 >= 6) {
        gPlayer.unk266 >>= 1;
        gPlayer.unk268 <<= 1;
        gPlayer.unk26C <<= 1;
        if (gPlayer.unk268 > gPlayer.unk266) {
            gPlayer.unk268 = gPlayer.unk266;
        }
        if (gPlayer.unk266 < gPlayer.unk26C) {
            gPlayer.unk26C = gPlayer.unk266;
        }
    }
    r = gPlayer.rows;
    n = gPlayer.unk2D8;
    while (--n != -1) {
        r->unk10 = r->unkE;
        r++;
    }
    gPlayer.unk18 = 0;
    func_8007BA2C();
    a->side = 7;
    a->unk36 = 1;
    a->hp = a->unk162 = gPlayer.unk272;
    a->unk164 = (u32)(gPlayer.unk276 * 25) >> 2;
    a->unk38 = gPlayer.unk286 & 0xFFFC;
    gPlayer.unk286 &= 0xFFF7;
    a->motion.unk4[0] = 2;
    a->unk110 = 0;
    switch (gPlayer.unk27A) {
    case 0:
    case 3:
        if (gPlayer.unk257 >= 4) {
            gPlayer.unk27A = 3;
        }
        func_80080D20(a);
        break;
    case 1:
    case 2:
        func_80082BC4(a);
        break;
    }
}

/* Moves an actor's motion on: modes 2 / 4 / 6, 9, 12 and 15 / 17 / 19 enter 7, 10, 13 and 20 (through
   func_80076E20 with func_80079C0C, aux 0x200), which re-enter themselves unless func_8004EBF8 says
   otherwise; mode 21 starts mode 0 and clears unkCC[0..1]. Always 1. */
s32 func_8007EE44(Actor *a) {
    switch (a->motion.mode) {
    case 2:
    case 4:
    case 6:
        func_80076E20(a, 7, 1, (s32)func_80079C0C);
        a->motion.aux = 0x200;
        return 1;
    case 7:
        if (func_8004EBF8(&a->motion) != 0) {
            return 1;
        }
        func_80076E20(a, 7, 1, (s32)func_80079C0C);
        return 1;
    case 15:
    case 17:
    case 19:
        func_80076E20(a, 20, 1, (s32)func_80079C0C);
        a->motion.aux = 0x200;
        return 1;
    case 20:
        if (func_8004EBF8(&a->motion) != 0) {
            return 1;
        }
        func_80076E20(a, 20, 1, (s32)func_80079C0C);
        return 1;
    case 9:
        func_80076E20(a, 10, 1, (s32)func_80079C0C);
        a->motion.aux = 0x200;
        return 1;
    case 10:
        if (func_8004EBF8(&a->motion) != 0) {
            return 1;
        }
        func_80076E20(a, 10, 1, (s32)func_80079C0C);
        return 1;
    case 12:
        func_80076E20(a, 13, 1, (s32)func_80079C0C);
        a->motion.aux = 0x200;
        return 1;
    case 13:
        if (func_8004EBF8(&a->motion) != 0) {
            return 1;
        }
        func_80076E20(a, 13, 1, (s32)func_80079C0C);
        return 1;
    case 21:
        func_8004E98C((Sub8007618C *)&a->motion, 0, 1, 0x200);
        a->motion.unk2 = 4;
        a->unkCC[1] = 0;
        a->unkCC[0] = 0;
        return 1;
    }
    return 1;
}

/* The player actor's motion selector on legs (a richer func_8008001C): mode is the next motion its handler
   picked, or, while unk36 bit 4 holds one, its current unk3C. With nothing under it, it falls (0x4B), and a
   walking motion turns into its airborne twin; pressing the boost button turns it into a skate (0x30-0x37).
   Then each mode starts its motion: 1-8 the walk's directions, stepping through their paired frames (one
   from the other leg at the swap, func_8004EAD0); 0 stands; 9, 0xA turn; 0x30-0x38 skate or coast; 0x20, 0x21 the
   blade; 0x22, 0x23 kneel; 0x40-0x4B the air; 0x60, 0x61 the landings. */
void func_8007EF94(Actor *a, s32 mode) {
    SVECTOR v;
    s32 orig;
    s32 k;
    s32 t;

    orig = mode;
    if (a->unk36 & 0x10) {
        mode = a->unk3C;
    }
    if (a->motion.mode == 0x16) {
        if (func_8004EAD0((void *)&a->motion) != 0) {
            func_8004DE88((void *)&a->motion, (Sub8004DE88 *)a->unkCC);
            a->unkCC[0] <<= 6;
            a->unkCC[1] <<= 6;
            a->unkCC[2] <<= 6;
            goto air;
        }
    } else if (a->unk3D != 0xC0 && mode != 0x60 && mode != 0x61) {
        if (a->mode != 0x40 || a->unk3D != 0xB0) {
            if (a->unk2C - a->unk8.vy < 0x32) {
                goto boost;
            }
            {
                s32 *p;

                p = &D_801A5DC8;
                v.vx = a->unk8.vx;
                v.vy = a->unk8.vy + 0x32;
                v.vz = a->unk8.vz;
                *p = 1;
                k = func_80074FA4((void *)a, (uptr)&v);
                *p = 0;
            }
            if (k != 0) {
                goto boost;
            }
            mode = 0x4B;
            a->unkCC[1] = 0x100;
            a->unkCC[2] = 0;
            a->unkCC[0] = 0;
            a->unk3C = 0x4B;
            a->mode = 0x4B;
            a->unk36 &= ~0x10;
        }
        a->unk15C = 0;
        a->unk148 = 0;
        gPlayer.unk20 &= ~2;
        switch (a->motion.mode) {
        case 0x1:
        case 0x2:
        case 0x30:
            func_8007B8E8((void *)a, 0x1A);
            return;
        case 0x3:
        case 0x4:
        case 0x34:
            func_8007B8E8((void *)a, 0x20);
            return;
        case 0x5:
        case 0x6:
        case 0x35:
            func_8007B8E8((void *)a, 0x21);
            return;
        case 0xE:
        case 0xF:
        case 0x31:
            func_8007B8E8((void *)a, 0x1B);
            return;
        case 0x10:
        case 0x11:
        case 0x36:
            func_8007B8E8((void *)a, 0x22);
            return;
        case 0x12:
        case 0x13:
        case 0x37:
            func_8007B8E8((void *)a, 0x23);
            return;
        case 0x8:
        case 0x9:
        case 0x32:
            func_8007B8E8((void *)a, 0x1C);
            return;
        case 0xB:
        case 0xC:
        case 0x33:
            func_8007B8E8((void *)a, 0x1D);
            return;
        case 0x15:
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk3D == 2) {
                func_800775B8((void *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
                k = 0x49;
            } else {
                func_800775B8((void *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
                k = 0x4A;
            }
            a->unk3C = k;
            a->mode = k;
            return;
        case 0x2D:
        case 0x2E: {
            Actor *b = a;

            b->unk36 &= ~0x10;
            func_8007B8E8((void *)b, 0x18);
            return;
        }
        }
        JTBL_PAD();
    boost:
        if ((gPlayer.unk8 & gPlayer.unk29A) && a->unk3D != 0xB0 && gPlayer.unk210 != 0
            && !(*(s32 *)&gPlayer.unk20 & 3)) {
            gPlayer.unk12 = 5;
            switch (a->motion.mode) {
            case 0x1:
            case 0x2:
                func_8007B994(a, 0x30, 0x30);
                return;
            case 0x3:
            case 0x4:
                func_8007B994(a, 0x34, 0x31);
                return;
            case 0x5:
            case 0x6:
                func_8007B994(a, 0x35, 0x32);
                return;
            case 0xE:
            case 0xF:
                func_8007B994(a, 0x31, 0x35);
                return;
            case 0x10:
            case 0x11:
                func_8007B994(a, 0x36, 0x36);
                return;
            case 0x12:
            case 0x13:
                func_8007B994(a, 0x37, 0x37);
                return;
            case 0x8:
            case 0x9:
                func_8007B994(a, 0x32, 0x33);
                return;
            case 0xB:
            case 0xC:
                func_8007B994(a, 0x33, 0x34);
                return;
            }
            JTBL_PAD();
        }
    }
    switch (mode) {
    case 1:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x2, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x1:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x2, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x1, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0x3:
        case 0x5:
            func_800766E0((void *)a, 0x1, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x1, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 2:
        JTBL_PAD();
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x4, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x3:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x4, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x3, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0x1:
        case 0x5:
            func_800766E0((void *)a, 0x3, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x3, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 3:
        JTBL_PAD();
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x6, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x5:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x6, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x5, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0x1:
        case 0x3:
            func_800766E0((void *)a, 0x5, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x5, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 6:
        JTBL_PAD();
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0xF, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0xE:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0xF, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0xE, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0x10:
        case 0x12:
            func_800766E0((void *)a, 0xE, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0xE, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 7:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x11, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x10:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x11, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x10, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0xE:
        case 0x12:
            func_800766E0((void *)a, 0x10, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x10, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 8:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x13, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x12:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x13, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x12, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        case 0xE:
        case 0x10:
            func_800766E0((void *)a, 0x12, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x12, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 4:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0x9, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0x8:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0x9, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0x8, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0x8, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 5:
        switch (a->motion.mode) {
        case 0x2:
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_800766E0((void *)a, 0xC, 1, 1, 0, 0, (s32)func_80079980);
            a->motion.aux = 0x200;
            break;
        case 0xB:
            if (func_8004EAD0((void *)&a->motion) != 0) {
                func_800766E0((void *)a, 0xC, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            } else {
                func_800766E0((void *)a, 0xB, 1, 0, 0, 0, (s32)func_80079980);
            }
            break;
        default:
            if (func_8007EE44((void *)a) != 0) {
                func_800766E0((void *)a, 0xB, 1, 0, 0, 0, (s32)func_80079980);
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0:
        if (func_8007EE44((void *)a) != 0) {
            func_80076578((void *)a, 0, 1, (s32)func_80079888);
            a->motion.aux = 0x200;
        }
        break;
    case 9:
        if (a->unk3D != 3) {
            if (a->motion.mode == 0x15) {
                func_80076548((void *)a, 2, (s32)func_80079DB0);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007EE44((void *)a) == 0) {
                break;
            }
        }
        func_80076658((void *)a, 0x15, 1, 2, gPlayer.unk214, gPlayer.unk216, (s32)func_80079DB0);
        break;
    case 0xA:
        if (a->unk3D != 2) {
            if (a->motion.mode == 0x15) {
                func_80076548((void *)a, 3, (s32)func_80079EC0);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_8007EE44((void *)a) == 0) {
                break;
            }
        }
        func_80076658((void *)a, 0x15, 1, 3, -gPlayer.unk214, -gPlayer.unk216, (s32)func_80079EC0);
        break;
    case 0x40:
        if (a->unk3D != 0xC0) {
            if (func_8007EE44((void *)a) == 0) {
                break;
            }
            if (a->motion.mode == 0x38) {
                func_80076A84((void *)a, 0x16, 1, 0xFF, (s32)((u8 *)gPlayer.unk4C + 0xC), (s32)func_80079980);
                a->motion.aux = 0x400;
            } else {
                func_80076A84((void *)a, 0x16, 1, 0xFF, (s32)((u8 *)gPlayer.unk4C + 0xC), (s32)func_80079980);
            }
            break;
        }
    air:
        func_800775B8((void *)a, 0x19, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x41:
        func_800775B8((void *)a, 0x1A, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x42:
        func_800775B8((void *)a, 0x20, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x43:
        func_800775B8((void *)a, 0x21, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x44:
        func_800775B8((void *)a, 0x1B, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x45:
        func_800775B8((void *)a, 0x22, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x46:
        func_800775B8((void *)a, 0x23, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x47:
        func_800775B8((void *)a, 0x1C, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x48:
        func_800775B8((void *)a, 0x1D, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x49:
        func_800775B8((void *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x4A:
        func_800775B8((void *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x4B:
        func_800775B8((void *)a, 0x18, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x60:
        func_8007A02C((void *)a);
        if (a->motion.mode != 0x17) {
            a->unk15C = 0;
            a->unk148 = 0;
            func_8004CE44(0xE, (void *)&a->unk8, 0x3C, 0);
        }
        switch (orig) {
        case 1:
            func_800766E0((void *)a, 2, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 2:
            func_800766E0((void *)a, 4, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 3:
            func_800766E0((void *)a, 6, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 6:
            func_800766E0((void *)a, 0xF, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 7:
            func_800766E0((void *)a, 0x11, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 8:
            func_800766E0((void *)a, 0x13, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 4:
            func_800766E0((void *)a, 9, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 5:
            func_800766E0((void *)a, 0xC, 1, 0, 2, (s32)gPlayer.unk4C, (s32)func_80079980);
            mode = orig;
            a->motion.aux = 0x200;
            a->unk36 &= ~0x10;
            break;
        case 9:
            func_80076658((void *)a, 0x15, 1, 2, gPlayer.unk214, gPlayer.unk216, (s32)func_80079DB0);
            mode = orig;
            a->unk36 &= ~0x10;
            break;
        case 0xA:
            func_80076658((void *)a, 0x15, 1, 3, -gPlayer.unk214, -gPlayer.unk216, (s32)func_80079EC0);
            mode = orig;
            a->unk36 &= ~0x10;
            break;
        default:
            if (a->motion.mode == 0x17) {
                if (func_8004EBF8((void *)&a->motion) != 0) {
                    a->unk36 &= ~0x10;
                    func_80076578((void *)a, 0, 1, (s32)func_80079888);
                    a->motion.aux = 0x200;
                } else {
                    func_800765E8((void *)a, 0x17, 1, (s32)func_80079904);
                    a->motion.aux = 0x200;
                }
            } else {
                func_800765E8((void *)a, 0x17, 1, (s32)func_80079904);
                *(SVECTOR *)a->unkCC = D_80039C78;
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0x61:
        if (a->motion.mode == 0x24) {
            if (func_8004EBF8((void *)&a->motion) != 0) {
                a->unk36 &= ~0x10;
                func_80076578((void *)a, 0, 1, (s32)func_80079888);
            } else {
                func_800765E8((void *)a, 0x24, 1, (s32)func_80079904);
            }
        } else {
            a->unk15C = 0;
            a->unk148 = 0;
            func_800765E8((void *)a, 0x24, 1, (s32)func_80079904);
            func_8004EA3C((void *)&a->motion, 1, (s32)((u8 *)gPlayer.unk4C + 8));
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
                func_8007847C((void *)a, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        }
        break;
    case 0x30:
        func_8007732C((void *)a, 0x30, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x31:
        func_8007732C((void *)a, 0x34, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x32:
        func_8007732C((void *)a, 0x35, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x35:
        func_8007732C((void *)a, 0x31, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x36:
        func_8007732C((void *)a, 0x36, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x37:
        func_8007732C((void *)a, 0x37, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x33:
        func_8007732C((void *)a, 0x32, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x34:
        func_8007732C((void *)a, 0x33, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
        break;
    case 0x38:
        if (abs(a->unkCC[0]) >= 0x15 || abs(a->unkCC[2]) >= 0x15) {
            k = -ratan2(a->unkCC[0], a->unkCC[2]);
            t = k - a->unk10.vy;
            k = t + 0x100;
            k >>= 9;
            switch (k & 7) {
            case 0:
                func_8007732C((void *)a, 0x31, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 1:
                func_8007732C((void *)a, 0x37, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 2:
                func_8007732C((void *)a, 0x33, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 3:
                func_8007732C((void *)a, 0x35, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 4:
                func_8007732C((void *)a, 0x30, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 5:
                func_8007732C((void *)a, 0x34, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 6:
                func_8007732C((void *)a, 0x32, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            case 7:
                func_8007732C((void *)a, 0x36, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B160);
                break;
            }
        } else {
            func_80076578((void *)a, 0, 1, (s32)func_80079888);
            func_8007A02C((void *)a);
            a->motion.aux = 0x200;
        }
        break;
    case 0x20:
        if (a->motion.mode == 0x38 && func_8004EBF8((void *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007BA2C();
        }
        func_8007398C(1);
        if (a->motion.mode != 0x38 || a->motion.frame < 7) {
            func_800766E0((void *)a, 0x38, 1, 0, 0, 0, (s32)func_8007A654);
        } else {
            if (a->motion.frame == 7) {
                func_80014728(a->unk10.vy, a->unkCC);
            }
            func_8007A218(a, 0x38, func_8007A654);
        }
        func_8007398C(0);
        a->motion.aux = 0x400;
        break;
    case 0x21:
        if (a->motion.mode == 0x2F && func_8004EBF8((void *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007BA2C();
        }
        func_800775B8((void *)a, 0x2F, 1, 0x400, (Sub8004DE88 *)a->unkCC, func_8007ACC0);
        break;
    case 0x22:
        if (a->motion.mode != 0x2D && a->motion.mode != 0x2E) {
            *(SVECTOR *)a->unkCC = D_80039C78;
        }
        func_80077170(a, gPlayer.unk1A, 1, a->unkCC, func_80079EF4);
        break;
    case 0x23:
        if (a->motion.val < 0) {
            if (func_8004EBF8((void *)&a->motion) != 0) {
                a->unk36 &= ~0x10;
            }
            func_80077170(a, gPlayer.unk1A, -1, a->unkCC, func_80079EF4);
        } else {
            func_80077170(a, gPlayer.unk1A, 1, a->unkCC, func_80079EF4);
            a->motion.val = -1;
            a->motion.unk6 = a->width;
            a->motion.unk8 = a->height;
        }
        break;
    case 0x80:
        func_8007790C(a, a->motion.mode, 1, 0x400, a->unkCC, -1, func_8007B868);
        break;
    case 0x81:
        func_800778B8((void *)a, a->motion.mode, 0x400, (Sub8004DE88 *)a->unkCC, -1, func_8007B548);
        break;
    }
    if (!(a->unk36 & 0x10)) {
        a->unk3C = mode;
    }
}

/* The player actor's message handler with its boost (a sibling of func_80080FE4): on message 0 it
   picks the next motion from the direction buttons. Boosting (0xB0) it counts unk12 down while the
   button is held (0x30-0x37 reset it to 5; at 0 it coasts, 0x38), and up from -6 once let go; pressed
   again, it takes off (0x40). In the air (0xC0) it picks 0x41-0x4B; on foot 1-0xA, or takes off. */
s32 func_8008080C(Actor *a, s32 msg, ...) {
    if (msg == 0) {
        if (!(gPlayer.unk8 & gPlayer.unk29A)) {
            D_80040FC0 &= ~2;
        }
        if (a->motion.mode == 0x16) {
            return 0;
        }
        {
            if (a->unk3D == 0xB0) {
                if (gPlayer.unk12 >= 0) {
                    if ((gPlayer.unk8 & gPlayer.unk29A) && !(gPlayer.unk20 & 1)) {
                        if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A0)) == (gPlayer.unk290 | gPlayer.unk2A0)) {
                            a->mode = 0x31;
                        set:
                            gPlayer.unk12 = 5;
                            return 0;
                        }
                        if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A4)) == (gPlayer.unk290 | gPlayer.unk2A4)) {
                            a->mode = 0x32;
                            goto set;
                        }
                        if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A0)) == (gPlayer.unk292 | gPlayer.unk2A0)) {
                            a->mode = 0x36;
                            goto set;
                        }
                        if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A4)) == (gPlayer.unk292 | gPlayer.unk2A4)) {
                            a->mode = 0x37;
                            goto set;
                        }
                        if (gPlayer.unk8 & gPlayer.unk290) {
                            a->mode = 0x30;
                            goto set;
                        }
                        if (gPlayer.unk8 & gPlayer.unk292) {
                            a->mode = 0x35;
                            goto set;
                        }
                        if (gPlayer.unk8 & gPlayer.unk2A0) {
                            a->mode = 0x33;
                            goto set;
                        }
                        if (gPlayer.unk8 & gPlayer.unk2A4) {
                            a->mode = 0x34;
                            goto set;
                        }
                        if (gPlayer.unk12 == 0) {
                            gPlayer.unk20 |= 2;
                            a->mode = 0x38;
                            return 0;
                        }
                        gPlayer.unk12--;
                    } else {
                        gPlayer.unk12 = -6;
                    }
                } else if ((gPlayer.unk8 & gPlayer.unk29A) && !(gPlayer.unk20 & 1)) {
                    a->unkCC[1] = -gPlayer.unk20A / 4;
                    a->mode = 0x40;
                    gPlayer.unk12 = 0;
                    return 0;
                } else if (gPlayer.unk12 == -1) {
                    a->mode = 0x38;
                } else {
                    gPlayer.unk12++;
                }
            } else if (a->unk3D == 0xC0) {
                if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A0)) == (gPlayer.unk290 | gPlayer.unk2A0)) {
                    a->mode = 0x42;
                } else if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A4)) == (gPlayer.unk290 | gPlayer.unk2A4)) {
                    a->mode = 0x43;
                } else if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A0)) == (gPlayer.unk292 | gPlayer.unk2A0)) {
                    a->mode = 0x45;
                } else if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A4)) == (gPlayer.unk292 | gPlayer.unk2A4)) {
                    a->mode = 0x46;
                } else if (gPlayer.unk8 & gPlayer.unk290) {
                    a->mode = 0x41;
                } else if (gPlayer.unk8 & gPlayer.unk292) {
                    a->mode = 0x44;
                } else if (gPlayer.unk8 & gPlayer.unk2A0) {
                    a->mode = 0x47;
                } else if (gPlayer.unk8 & gPlayer.unk2A4) {
                    a->mode = 0x48;
                } else if (gPlayer.unk8 & gPlayer.unk294) {
                    a->mode = 0x49;
                } else if (gPlayer.unk8 & gPlayer.unk296) {
                    a->mode = 0x4A;
                } else if (gPlayer.unk8 & gPlayer.unk29A) {
                fire:
                    a->mode = 0x40;
                } else {
                    a->mode = 0x4B;
                }
            } else {
                if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A0)) == (gPlayer.unk290 | gPlayer.unk2A0)) {
                    a->mode = 2;
                } else if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A4)) == (gPlayer.unk290 | gPlayer.unk2A4)) {
                    a->mode = 3;
                } else if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A0)) == (gPlayer.unk292 | gPlayer.unk2A0)) {
                    a->mode = 7;
                } else if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A4)) == (gPlayer.unk292 | gPlayer.unk2A4)) {
                    a->mode = 8;
                } else if (gPlayer.unk8 & gPlayer.unk290) {
                    a->mode = 1;
                } else if (gPlayer.unk8 & gPlayer.unk292) {
                    a->mode = 6;
                } else if (gPlayer.unk8 & gPlayer.unk2A0) {
                    a->mode = 4;
                } else if (gPlayer.unk8 & gPlayer.unk2A4) {
                    a->mode = 5;
                } else if (gPlayer.unk8 & gPlayer.unk294) {
                    a->mode = 9;
                } else if (gPlayer.unk8 & gPlayer.unk296) {
                    a->mode = 0xA;
                } else if (a->unk3C != 0x60 && !(gPlayer.unk20 & 2) && (gPlayer.unk8 & gPlayer.unk29A)) {
                    goto fire;
                } else {
                    gPlayer.unk12 = 0;
                    a->mode = 0;
                    return 0;
                }
            }
        }
    }
    return 0;
}

#ifdef AC_NATIVE
void func_80080D00(Actor *a) {
    func_8007DF98(a);
}
#else
void func_80080D00(void) {
    func_8007DF98();
}
#endif

void func_80080D20(Obj8007618C *arg0) {
    arg0->unk50 = func_8007EF94;
    arg0->unk54 = func_8008080C;
    arg0->unk5C = func_8007DB98;
    arg0->unk58 = func_80080D00;
    if (arg0->unk54 != NULL) {
        ((void (*)())arg0->unk54)(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* The player actor walking: turned by its rates, it accelerates along its heading plus the angle of
   its direction (unk3C, 1-8; 0x210, up to the speed 0x212) or slows without one (func_800143B8); its
   unk10E eases with the speed, and while moving, with side 1's nearest target within its height, it
   fires a thrust effect from a pair of parts. Retail's cases share one call and tail (the goto). */
void func_80080DA0(Actor *a) {
    SVECTOR v;
    s32 d;
    u8 *t;

    func_80079798((void *)a, gPlayer.unk214, gPlayer.unk216);
    switch (a->unk3C) {
    case 1:
#ifdef AC_NATIVE
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        {
            s32 fwd = 0, left = 0, mag;
            int is_analog = 0;
            mag = Ac1_MoveVector(0, (u16)gPlayer.unk8, &fwd, &left, &is_analog);
            if (is_analog && mag > 0) {
                s32 eff_accel = (gPlayer.unk210 * mag) / 4096;
                s32 target_max = (gPlayer.unk212 * mag) / 4096;
                if (eff_accel == 0) eff_accel = 1;
                if (target_max == 0) target_max = 1;
                func_80014728(a->unk10.vy + ratan2(left, fwd), &v);
                a->unkCC[0] += (v.vx * eff_accel) >> 12;
                a->unkCC[2] += (v.vz * eff_accel) >> 12;
                d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
                if (d > target_max) {
                    s32 cap = d - gPlayer.unk210;
                    if (cap < target_max) cap = target_max;
                    a->unkCC[0] = (a->unkCC[0] * cap) / d;
                    a->unkCC[2] = (a->unkCC[2] * cap) / d;
                    d = cap;
                }
                break;
            }
        }
        switch (a->unk3C) {
        case 1:
            func_80014728(a->unk10.vy, &v);
        accel:
            a->unkCC[0] += (v.vx * gPlayer.unk210) >> 12;
            a->unkCC[2] += (v.vz * gPlayer.unk210) >> 12;
            d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
            if (gPlayer.unk212 < d) {
                a->unkCC[0] = (a->unkCC[0] * gPlayer.unk212) / d;
                a->unkCC[2] = (a->unkCC[2] * gPlayer.unk212) / d;
            }
            break;
        case 2: func_80014728(a->unk10.vy + 0x200, &v); goto accel;
        case 3: func_80014728(a->unk10.vy - 0x200, &v); goto accel;
        case 6: func_80014728(a->unk10.vy + 0x800, &v); goto accel;
        case 7: func_80014728(a->unk10.vy + 0x600, &v); goto accel;
        case 8: func_80014728(a->unk10.vy + 0xA00, &v); goto accel;
        case 4: func_80014728(a->unk10.vy + 0x400, &v); goto accel;
        case 5: func_80014728(a->unk10.vy - 0x400, &v); goto accel;
        }
        break;
#else
        func_80014728(a->unk10.vy, &v);
    accel:
        a->unkCC[0] += (v.vx * gPlayer.unk210) >> 12;
        a->unkCC[2] += (v.vz * gPlayer.unk210) >> 12;
        d = SquareRoot0(a->unkCC[0] * a->unkCC[0] + a->unkCC[2] * a->unkCC[2]);
        if (gPlayer.unk212 < d) {
            a->unkCC[0] = (a->unkCC[0] * gPlayer.unk212) / d;
            a->unkCC[2] = (a->unkCC[2] * gPlayer.unk212) / d;
        }
        break;
    case 2:
        func_80014728(a->unk10.vy + 0x200, &v);
        goto accel;
    case 3:
        func_80014728(a->unk10.vy - 0x200, &v);
        goto accel;
    case 6:
        func_80014728(a->unk10.vy + 0x800, &v);
        goto accel;
    case 7:
        func_80014728(a->unk10.vy + 0x600, &v);
        goto accel;
    case 8:
        func_80014728(a->unk10.vy + 0xA00, &v);
        goto accel;
    case 4:
        func_80014728(a->unk10.vy + 0x400, &v);
        goto accel;
    case 5:
        func_80014728(a->unk10.vy - 0x400, &v);
        goto accel;
#endif
    default:
        d = func_800143B8((Sub8004DE88 *)a->unkCC, gPlayer.unk210, gPlayer.unk212, (Sub8004DE88 *)a->unkCC);
        break;
    }
    a->unk10E = func_80013390(a->unk10E, d, 0x200);
    if (d != 0 && a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height && gPlayer.nparts != 0) {
        t = gPlayer.parts[D_801A5DC4 % gPlayer.nparts];
        func_80078250(a, t[0], t[1], 0, 0x8C, (rand() & 0x7F) + 0xFA, 0x42, (u8 *)((u8 *)D_801A5DC0 + 0x1F00));
    }
    if (func_8004F080((void *)&a->motion, (void *)&a->unk8) == 0) {
        if (a->unk50 != NULL) {
            a->unk50(a, a->mode);
        }
    }
}

/* (fork) func_8007732C with tick func_80080DA0 and the launch lifted by half its horizontal length:
   motion mode 0xB0 with clip arg1 or, for -1, just its value; a first hit along the way
   (func_80074800) takes the launch vector, levelled when it would rise; when func_800749A0 reports
   a hit, vel's vertical part, and each horizontal one the hit changed by 7 or more, become the
   launch vector over its length. */
void func_80081088(Obj8007618C *arg0, s32 arg1, s32 arg2, s32 arg3, Sub8004DE88 *arg4) {
    SVECTOR v;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    SVECTOR u;
    SVECTOR p;
    s32 r;

    func_80076548(arg0, 0xB0, (s32)func_80080DA0);
    if (arg1 != -1) {
        func_8004E98C(&arg0->unk64, arg1, arg2, arg3);
    } else {
        ((Actor *)arg0)->motion.val = arg2;
    }
    v.vx = arg4->unk0 >> 6;
    v.vz = arg4->unk4 >> 6;
    v.vy = SquareRoot0(v.vx * v.vx + v.vz * v.vz) >> 1;
    r = func_8004E06C(&v, &w, ((Actor *)arg0)->width - (((Actor *)arg0)->width >> 2),
                      ((Actor *)arg0)->height - (((Actor *)arg0)->height >> 2), ((Actor *)arg0)->motion.unk4[0]);
    v = w;
    p.vx = ((Actor *)arg0)->unk8.vx + w.vx;
    p.vy = ((Actor *)arg0)->unk8.vy + w.vy;
    p.vz = ((Actor *)arg0)->unk8.vz + w.vz;
    if (func_80074800((Actor *)arg0, &p, &v, 0) != NULL) {
        if (v.vy <= 0) {
            w.vy = 0;
        }
        v = w;
    }
    if (func_800749A0(arg0, &arg0->unk8, (Sub8004DE88 *)&u, (Sub8004DE88 *)&w) != 0) {
        if (ABS(v.vx - w.vx) >= 7) {
            arg4->unk0 = (w.vx << 6) / r;
        }
        if (ABS(v.vz - w.vz) >= 7) {
            arg4->unk4 = (w.vz << 6) / r;
        }
        arg4->unk2 = (w.vy << 6) / r;
    }
    func_8004DFF8(&((Actor *)arg0)->motion, r, &w);
}

s32 func_80081318(Obj8007618C *arg0) {
    switch (arg0->unk64.unk0) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 9:
    case 12:
    case 15:
    case 17:
    case 19:
        if (arg0->unkCC.unk0 != 0 || arg0->unkCC.unk4 != 0) {
            func_80081088(arg0, 0, 0, 0x100, &arg0->unkCC);
            return 0;
        }
        break;
    case 21:
        func_8004E98C(&arg0->unk64, 0, 1, 0x200);
        arg0->unk64.unk2 = 4;
        arg0->unkCC.unk2 = 0;
        arg0->unkCC.unk0 = 0;
        return 1;
    }
    return 1;
}

/* The player actor's motion selector (its unk50): mode is the next motion its handler picked, or, while
   unk36 bit 4 holds one, its current unk3C. Off the ground with nothing under it, it falls (0x4B), and a
   walking motion turns into its airborne twin. Then each mode starts its motion: 1-8 the walk's
   directions, 9 and 0xA the turns, 0x20 and 0x21 the blade, 0x40-0x4B the air, 0x60 and 0x61 the landings,
   each from where the current motion allows (func_80081318). */
void func_800813D8(Actor *a, s32 mode) {
    SVECTOR v;
    s32 k;

    if (a->unk36 & 0x10) {
        mode = a->unk3C;
    }
    if (a->motion.mode == 0x16) {
        if (func_8004EAD0((void *)&a->motion) != 0) {
            func_8004DE88((void *)&a->motion, (Sub8004DE88 *)a->unkCC);
            a->unkCC[0] <<= 6;
            a->unkCC[1] <<= 6;
            a->unkCC[2] <<= 6;
            goto air;
        }
    } else if (a->unk3D != 0xC0 && mode != 0x60 && mode != 0x61) {
        if (a->mode != 0x40) {
            if (a->unk2C - a->unk8.vy >= 0x32) {
                v.vx = a->unk8.vx;
                v.vy = a->unk8.vy + 0x32;
                v.vz = a->unk8.vz;
                if (a->unk3D != 0xB0 || (a->unkCC[0] == 0 && a->unkCC[2] == 0)) {
                    D_801A5DC8 = 1;
                }
                k = func_80074FA4((void *)a, (uptr)&v);
                D_801A5DC8 = 0;
                if (k != 0) {
                    goto modes;
                }
                mode = 0x4B;
                a->unkCC[1] = 0x100;
                a->unkCC[2] = 0;
                a->unkCC[0] = 0;
                a->unk3C = 0x4B;
                a->mode = 0x4B;
                a->unk36 &= ~0x10;
            } else {
                goto modes;
            }
        }
        a->unk148 = 0;
        a->unk15C = 0;
        gPlayer.unk20 &= ~2;
        switch (a->motion.mode) {
        case 0:
            break;
        case 2:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x1A);
            return;
        case 4:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x20);
            return;
        case 6:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x21);
            return;
        case 0xF:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x1B);
            return;
        case 0x11:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x22);
            return;
        case 0x13:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x23);
            return;
        case 9:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x1C);
            return;
        case 0xC:
            a->unkCC[1] = 0;
            func_8007B8E8((void *)a, 0x1D);
            return;
        case 0x15:
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk3D == 2) {
                func_800775B8((void *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
                k = 0x49;
            } else {
                func_800775B8((void *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
                k = 0x4A;
            }
            a->unk3C = k;
            a->mode = k;
            return;
        }
    }
modes:
    switch (mode) {
    case 1:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 2:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 3:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 6:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 7:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 8:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 4:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 5:
        switch (a->motion.mode) {
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        default:
            if (func_80081318((void *)a) != 0) {
                func_80081088((void *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            }
            break;
        }
        break;
    case 0:
        switch (a->motion.mode) {
        default:
            if (func_80081318((void *)a) == 0) {
                break;
            }
        case 0:
        case 2:
        case 4:
        case 6:
        case 9:
        case 0xC:
        case 0xF:
        case 0x11:
        case 0x13:
            func_80081088((void *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            break;
        }
        break;
    case 9:
        if (a->unk3D != 3) {
            if (a->motion.mode == 0x15) {
                func_80076548((void *)a, 2, (s32)func_80079DB0);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_80081318((void *)a) == 0) {
                break;
            }
        }
        func_80076658((void *)a, 0x15, 1, 2, gPlayer.unk214, gPlayer.unk216, (s32)func_80079DB0);
        break;
    case 0xA:
        if (a->unk3D != 2) {
            if (a->motion.mode == 0x15) {
                func_80076548((void *)a, 3, (s32)func_80079EC0);
                a->motion.val = 1;
                a->motion.unk2 = 1;
                break;
            }
            if (func_80081318((void *)a) == 0) {
                break;
            }
        }
        func_80076658((void *)a, 0x15, 1, 3, -gPlayer.unk214, -gPlayer.unk216, (s32)func_80079EC0);
        break;
    case 0x40:
        if (a->unk3D != 0xC0) {
            if (gPlayer.unk27A == 1) {
                a->unkCC[1] = 0;
            } else {
                if (func_80081318((void *)a) == 0) {
                    break;
                }
                if (a->motion.mode == 0x38) {
                    func_80076A84((void *)a, 0x16, 1, 0xFF, (s32)((u8 *)gPlayer.unk4C + 0xC), (s32)func_80079980);
                    a->motion.aux = 0x400;
                } else {
                    func_80076A84((void *)a, 0x16, 1, 0xFF, (s32)((u8 *)gPlayer.unk4C + 0xC), (s32)func_80079980);
                }
                break;
            }
        }
    air:
        func_800775B8((void *)a, 0x19, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x41:
        func_800775B8((void *)a, 0x1A, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x42:
        func_800775B8((void *)a, 0x20, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x43:
        func_800775B8((void *)a, 0x21, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x44:
        func_800775B8((void *)a, 0x1B, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x45:
        func_800775B8((void *)a, 0x22, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x46:
        func_800775B8((void *)a, 0x23, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x47:
        func_800775B8((void *)a, 0x1C, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x48:
        func_800775B8((void *)a, 0x1D, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x49:
        func_800775B8((void *)a, 0x1E, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x4A:
        func_800775B8((void *)a, 0x1F, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x4B:
        func_800775B8((void *)a, 0x18, 1, 0x200, (Sub8004DE88 *)a->unkCC, func_8007B548);
        break;
    case 0x60:
        func_8007A02C((void *)a);
        if (a->motion.mode != 0x17) {
            a->unk15C = 0;
            a->unk148 = 0;
            func_8004CE44(0xE, (void *)&a->unk8, 0x3C, 0);
        }
        switch (a->motion.mode) {
        case 0x18:
        case 0x19:
            func_80081088((void *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 0;
            a->unk36 &= ~0x10;
            break;
        case 0x1A:
            func_80081088((void *)a, 2, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 1;
            a->unk36 &= ~0x10;
            break;
        case 0x20:
            func_80081088((void *)a, 4, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 2;
            a->unk36 &= ~0x10;
            break;
        case 0x21:
            func_80081088((void *)a, 6, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 3;
            a->unk36 &= ~0x10;
            break;
        case 0x1B:
            func_80081088((void *)a, 0xF, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 6;
            a->unk36 &= ~0x10;
            break;
        case 0x22:
            func_80081088((void *)a, 0x11, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 7;
            a->unk36 &= ~0x10;
            break;
        case 0x23:
            func_80081088((void *)a, 0x13, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 8;
            a->unk36 &= ~0x10;
            break;
        case 0x1C:
            func_80081088((void *)a, 9, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 4;
            a->unk36 &= ~0x10;
            break;
        case 0x1D:
            func_80081088((void *)a, 0xC, 0, 0x100, (Sub8004DE88 *)a->unkCC);
            mode = 5;
            a->unk36 &= ~0x10;
            break;
        case 0x1E:
            func_80076658((void *)a, 0x15, 1, 2, gPlayer.unk214, gPlayer.unk216, (s32)func_80079DB0);
            mode = 9;
            a->unk36 &= ~0x10;
            break;
        case 0x1F:
            func_80076658((void *)a, 0x15, 1, 3, -gPlayer.unk214, -gPlayer.unk216, (s32)func_80079EC0);
            mode = 0xA;
            a->unk36 &= ~0x10;
            break;
        default:
            if (a->motion.mode == 0x17) {
                if (func_8004EBF8((void *)&a->motion) != 0) {
                    a->unk36 &= ~0x10;
                    func_80081088((void *)a, 0, 0, 0x100, (Sub8004DE88 *)a->unkCC);
                    a->motion.aux = 0x200;
                } else {
                    func_800765E8((void *)a, 0x17, 1, (s32)func_80079904);
                    a->motion.aux = 0x200;
                }
            } else {
                func_800765E8((void *)a, 0x17, 1, (s32)func_80079904);
                *(SVECTOR *)a->unkCC = D_80039C78;
                a->motion.aux = 0x200;
            }
            break;
        }
        break;
    case 0x61:
        func_8007A02C((void *)a);
        if (a->motion.mode == 0x24) {
            if (func_8004EBF8((void *)&a->motion) != 0) {
                mode = 0;
                a->unk36 &= ~0x10;
                func_80081088((void *)a, 0, 0, 0x200, (Sub8004DE88 *)a->unkCC);
            } else {
                func_800765E8((void *)a, 0x24, 1, (s32)func_80079904);
                a->motion.aux = 0x200;
            }
        } else {
            a->unk15C = 0;
            a->unk148 = 0;
            func_800765E8((void *)a, 0x24, 1, (s32)func_80079904);
            a->motion.aux = 0x200;
            func_8004EA3C((void *)&a->motion, 1, (s32)((u8 *)gPlayer.unk4C + 8));
            *(SVECTOR *)a->unkCC = D_80039C78;
            if (a->unk2E <= a->unk8.vy && a->unk2E >= a->unk8.vy - a->height) {
                func_8007847C((void *)a, 0x64, 5, 0x12C, 0x2BC, 0x64, 0x12C, 0x40);
            }
        }
        break;
    case 0x20:
        if (a->motion.mode == 0x38 && func_8004EBF8((void *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007BA2C();
        }
        func_800766E0((void *)a, 0x38, 1, 0, 0, 0, (s32)func_8007A654);
        a->motion.aux = 0x400;
        break;
    case 0x21:
        if (a->motion.mode == 0x2F && func_8004EBF8((void *)&a->motion) != 0) {
            a->unk36 &= ~0x10;
            func_8007BA2C();
        }
        func_800775B8((void *)a, 0x2F, 1, 0x400, (Sub8004DE88 *)a->unkCC, func_8007ACC0);
        break;
    case 0x80:
        func_8007790C(a, a->motion.mode, 1, 0x400, a->unkCC, -1, func_8007B868);
        break;
    case 0x81:
        func_800778B8((void *)a, a->motion.mode, 0x400, (Sub8004DE88 *)a->unkCC, -1, func_8007B548);
        break;
    }
    if (!(a->unk36 & 0x10)) {
        a->unk3C = mode;
    }
}

/* The player actor's message handler (its unk54): on message 0 it picks its next motion from the
   direction buttons, alone or in pairs, in the 0x40 range when unk3D is 0xC0; else motion 0x40 goes
   first, unless it is held over. Each case has its own return: retail's store and return tail
   are cross-jumped from them. */
s32 func_8008238C(Actor *a, s32 msg, ...) {
    if (msg == 4 && gPlayer.unk27A == 1) {
        a->unk3C = 0x60;
    }
    if (msg != 0) {
        return 0;
    }
    if (!(gPlayer.unk8 & gPlayer.unk29A)) {
        gPlayer.unk20 &= ~2;
    }
    if (a->motion.mode == 0x16) {
        return 0;
    }
    if (a->unk3D == 0xC0) {
        if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A0)) == (gPlayer.unk290 | gPlayer.unk2A0)) {
            a->mode = 0x42;
            return 0;
        }
        if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A4)) == (gPlayer.unk290 | gPlayer.unk2A4)) {
            a->mode = 0x43;
            return 0;
        }
        if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A0)) == (gPlayer.unk292 | gPlayer.unk2A0)) {
            a->mode = 0x45;
            return 0;
        }
        if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A4)) == (gPlayer.unk292 | gPlayer.unk2A4)) {
            a->mode = 0x46;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk290) {
            a->mode = 0x41;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk292) {
            a->mode = 0x44;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk2A0) {
            a->mode = 0x47;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk2A4) {
            a->mode = 0x48;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk294) {
            a->mode = 0x49;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk296) {
            a->mode = 0x4A;
            return 0;
        }
        if (gPlayer.unk8 & gPlayer.unk29A) {
            a->mode = 0x40;
            return 0;
        }
        a->mode = 0x4B;
        return 0;
    }
    if (a->unk3C != 0x60 && !(gPlayer.unk20 & 2) && (!(gPlayer.unk20 & 1) || gPlayer.unk27A != 1)
        && (gPlayer.unk8 & gPlayer.unk29A)) {
        a->mode = 0x40;
        return 0;
    }
    if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A0)) == (gPlayer.unk290 | gPlayer.unk2A0)) {
        a->mode = 2;
        return 0;
    }
    if ((gPlayer.unk8 & (gPlayer.unk290 | gPlayer.unk2A4)) == (gPlayer.unk290 | gPlayer.unk2A4)) {
        a->mode = 3;
        return 0;
    }
    if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A0)) == (gPlayer.unk292 | gPlayer.unk2A0)) {
        a->mode = 7;
        return 0;
    }
    if ((gPlayer.unk8 & (gPlayer.unk292 | gPlayer.unk2A4)) == (gPlayer.unk292 | gPlayer.unk2A4)) {
        a->mode = 8;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk290) {
        a->mode = 1;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk292) {
        a->mode = 6;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk2A0) {
        a->mode = 4;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk2A4) {
        a->mode = 5;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk294) {
        a->mode = 9;
        return 0;
    }
    if (gPlayer.unk8 & gPlayer.unk296) {
        a->mode = 0xA;
        return 0;
    }
    gPlayer.unk12 = 0;
    a->mode = 0;
    return 0;
}

/* The height of what lies under the point off (turned by the actor's heading) from the actor,
   on a line from its centre to 200 below its feet; 0x7FFF when nothing does. */
s32 func_80082654(Actor *a, SVECTOR *off) {
    SVECTOR d;
    SVECTOR seg[2];
    Target *r;

    func_800138F0(off, &d, a->unk10.vy);
    seg[0].vx = seg[1].vx = a->unk8.vx + d.vx;
    seg[0].vz = seg[1].vz = a->unk8.vz + d.vz;
    seg[0].vy = a->unk8.vy - (a->height >> 1);
    seg[1].vy = a->unk8.vy + 200;
    r = (Target *)func_80071DC4((uptr)seg, a->side);
    if (r != NULL) {
        return r->d.vy;
    }
    return 0x7FFF;
}

/* The player's ground lean, each frame on foot: after its engine note (pitched by unk10E, which
   decays) it finds the ground under four points around its feet (D_8008EC68 ...), drops the highest,
   and eases the leaning part's rotation to the normal of the other three (limited to 0x78 of rise). */
void func_800826FC(Actor *a) {
    SVECTOR n;
    SVECTOR p[3];
    AnimPart *part;
    s32 max;
    s32 i;
    s32 min;
    s16 m;

#ifdef AC_NATIVE
    func_8007DF98(a);
#else
    func_8007DF98();
#endif
    func_8004CC30(((u8 *)gPlayer.unk4C)[1], (u8 *)D_801A5DC0 + 0x1300, (void *)&a->unk8, (a->unk10E >> 7) + 0x32,
                  0x1F40, 0x2710, a->unk10E >> 7);
    a->unk10E -= 0x100;
    if (a->unk10E < 0) {
        a->unk10E = 0;
    }
    if (a->model != NULL) {
        part = &((ModelInst *)a->model)->parts[gPlayer.unk2AE];
        D_8008EC68.vy = func_80082654(a, &D_8008EC68);
        D_8008EC70.vy = func_80082654(a, &D_8008EC70);
        D_8008EC78.vy = func_80082654(a, &D_8008EC78);
        D_8008EC80.vy = func_80082654(a, &D_8008EC80);
        if (D_8008EC68.vy > D_8008EC70.vy) {
            max = D_8008EC68.vy;
            i = 0;
        } else {
            max = D_8008EC70.vy;
            i = 1;
        }
        if (max < D_8008EC78.vy) {
            max = D_8008EC78.vy;
            i = 2;
        }
        if (max < D_8008EC80.vy) {
            i = 3;
        }
        if (max == 0x7FFF) {
            n.vx = n.vz = 0;
            n.vy = a->unk108.y;
        } else {
            switch (i) {
            case 0:
                p[0] = D_8008EC70;
                p[1] = D_8008EC78;
                p[2] = D_8008EC80;
                break;
            case 1:
                p[0] = D_8008EC68;
                p[1] = D_8008EC78;
                p[2] = D_8008EC80;
                break;
            case 2:
                p[0] = D_8008EC68;
                p[1] = D_8008EC80;
                p[2] = D_8008EC70;
                break;
            case 3:
                p[0] = D_8008EC68;
                p[1] = D_8008EC78;
                p[2] = D_8008EC70;
                break;
            }
            if (p[0].vy < p[1].vy) {
                min = p[0].vy;
            } else {
                min = p[1].vy;
            }
            if (p[2].vy < min) {
                min = p[2].vy;
            }
            p[0].vy -= min;
            if (p[0].vy > 0x78) {
                p[0].vy = 0x78;
            }
            p[1].vy -= min;
            if (p[1].vy > 0x78) {
                p[1].vy = 0x78;
            }
            p[2].vy -= min;
            if (p[2].vy > 0x78) {
                p[2].vy = 0x78;
            }
            func_8001467C(&p[0], &p[1], &p[2], &n);
            n.vy = -n.vy;
            m = abs(n.vx) + abs(n.vz);
            if (n.vy < m) {
                n.vy = m;
            }
        }
        a->unk108.x = func_80013390(a->unk108.x, n.vx, 0x20);
        a->unk108.y = func_80013390(a->unk108.y, n.vy, 0x20);
        a->unk108.z = func_80013390(a->unk108.z, n.vz, 0x20);
        func_80013CC0(&a->unk108, part->m);
        part->flags = 0x3A;
    }
}

void func_80082BC4(Obj8007618C *arg0) {
    arg0->unk50 = func_800813D8;
    arg0->unk54 = func_8008238C;
    arg0->unk5C = func_8007DB98;
    arg0->unk58 = func_800826FC;
    arg0->unk108 = arg0->unk10C = 0;
    arg0->unk10A = 500;
    arg0->unk10E = 0;
    if (arg0->unk54 != NULL) {
        ((void (*)())arg0->unk54)(arg0, 0);
    }
    if (arg0->unk50 != NULL) {
        arg0->unk50(arg0, arg0->unk41);
    }
}

/* Resets the block at D_801987D0: no target (0xFF), counters cleared, its position zeroed. */
void func_80082C58(void) {
    *(u8 *)((u8 *)&D_801987D0 + 0) = 0xFF;
    *(s16 *)((u8 *)&D_801987D0 + 8) = 0;
    *(s32 *)((u8 *)&D_801987D0 + 0x18) = 0;
    *(SVECTOR *)((u8 *)&D_801987D0 + 0x2C) = D_80039C78;
}

void func_80082CAC(u16 arg0, u16 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7) {
    D_801987DA = arg0;
    D_801987DC = arg1;
    D_801987E0 = arg2;
    D_801987E4 = arg3;
    D_801987DE = arg4;
    D_801987D1 = arg5;
    D_801987D2 = arg6;
    D_801987D4 = arg7;
}

/* Eases the camera's look offset: toward three quarters of the marker's angles when the launcher is on and
   tracking, half when the marker is in view, otherwise toward rest. */
void func_80082D04(void) {
    Marker *m;
    SVECTOR v;

    m = (Marker *)D_80041020;
    if ((D_800411F4 & 0x20000) && D_80040FC4 != 0) {
        if (m != NULL && m->target != NULL) {
            v.vx = m->rel.vx - (m->rel.vx >> 2);
            v.vy = m->rel.vy - (m->rel.vy >> 2);
            ((Vec2s *)&D_801987FC)->x = func_800132CC(((Vec2s *)&D_801987FC)->x, v.vx, 0x40);
            ((Vec2s *)&D_801987FC)->y = func_800132CC(((Vec2s *)&D_801987FC)->y, v.vy, 0x40);
            return;
        }
        v = D_80039C78;
    } else if (m != NULL && m->target != NULL && (m->pos.pad & 2)) {
        v.vx = m->rel.vx >> 1;
        v.vy = m->rel.vy >> 1;
    } else {
        v = D_80039C78;
    }
    ((Vec2s *)&D_801987FC)->x = func_800132CC(((Vec2s *)&D_801987FC)->x, v.vx, 0x14);
    ((Vec2s *)&D_801987FC)->y = func_800132CC(((Vec2s *)&D_801987FC)->y, v.vy, 0x14);
}

/* The camera's ray: seg (two s32 points, for func_800705D8) runs from pos along rot turned by the
   camera's offset (D_801987FC; pitch wrapped and held within 0x320), half of the distance
   D_801987DA, its end lowered by D_801987DC; dir takes the full vector. func_80082D04 updates
   the offset first unless bit 0x2000 of D_8019F524 is set. The stores to seg go through byte
   offsets: retail orders them against the loads of the globals, which seg[i] (an in-struct
   store to GCC) would not be. */
void func_80082E7C(SVECTOR *pos, SVECTOR *rot, s32 *seg, SVECTOR *dir) {
    SVECTOR v;
    SVECTOR r;

    *(s32 *)((u8 *)seg + 0) = pos->vx;
    *(s32 *)((u8 *)seg + 4) = pos->vy;
    *(s32 *)((u8 *)seg + 8) = pos->vz;
    if (!(D_8019F524 & 0x2000)) {
        func_80082D04();
    }
    r.vx = rot->vx + D_801987FC;
    r.vy = rot->vy + D_801987FE - 0x800;
    if (r.vx >= 0x800) {
        r.vx -= 0x1000;
    }
    if (r.vx > 0x320) {
        r.vx = 0x320;
    }
    if (r.vx < -0x320) {
        r.vx = -0x320;
    }
    func_80014774(&r, &v);
#ifdef AC_NATIVE
    {
        static const u16 k_cam_dists[5] = { 650, 813, 975, 1138, 1300 };
        u16 cam_dist = (u16)D_801987DA;
        int step = Host_CameraDistanceStep();
        if (cam_dist == 650 && step > 0 && step <= 4) {
            cam_dist = k_cam_dists[step];
        }
        v.vx = (v.vx * cam_dist) >> 12;
        v.vy = (v.vy * cam_dist) >> 12;
        v.vz = (v.vz * cam_dist) >> 12;
    }
#else
    v.vx = (v.vx * (u16)D_801987DA) >> 12;
    v.vy = (v.vy * (u16)D_801987DA) >> 12;
    v.vz = (v.vz * (u16)D_801987DA) >> 12;
#endif
    *(s32 *)((u8 *)seg + 0xC) = seg[0] + (v.vx >> 1);
    *(s32 *)((u8 *)seg + 0x14) = seg[2] + (v.vz >> 1);
    *(s32 *)((u8 *)seg + 0x10) = seg[1] + (v.vy >> 1) - D_801987DC;
    *dir = v;
}

/* The chase camera, each frame. In the cockpit (the player's bit 16) it sits at the head's joint looking along the view.
   Otherwise it casts from behind the actor, walks its box out of walls, and eases toward that from where it was, unless
   it has just changed mode (D_801987D0) or is held (bit 0 of D_801987D8). The result goes to out and is kept. */
void func_80083038(s16 *out) {
    SVECTOR a;
    SVECTOR v;
    SVECTOR b;
    SVECTOR ang;
    s32 seg[6];
    SVECTOR box[2];
    SVECTOR hit;
    SVECTOR r;
    s32 n;

    a.vx = ((Actor *)D_801A26B8)->unk8.vx;
    a.vz = ((Actor *)D_801A26B8)->unk8.vz;
    a.vy = ((Actor *)D_801A26B8)->unk8.vy - ((Actor *)D_801A26B8)->motion.unk8
           + ((u16)((Actor *)D_801A26B8)->motion.unk8 >> 3);
    func_80055DB8(((Actor *)D_801A26B8)->model);
    if (*(s32 *)gPlayer.unk254 & 0x10000) {
        func_80055E20((Obj80055E20 *)((Actor *)D_801A26B8)->model, (u8 *)D_801987D4);
        func_800745D0((void *)D_801A26B8, (uptr)&b, (u8)D_801987D1, (u8)D_801987D2, 1, 0);
        func_80082D04();
        r.vx = gPlayer.unk220 + D_801987FC;
        r.vy = ((Actor *)D_801A26B8)->unk10.vy + D_801987FE - 0x800;
        if (r.vx >= 0x800) {
            r.vx -= 0x1000;
        }
        if (r.vx > 0x190) {
            r.vx = 0x190;
        }
        if (r.vx < -0x190) {
            r.vx = -0x190;
        }
        func_80014774(&r, &v);
        D_801987D0 = 1;
        v.vx = b.vx - (v.vx >> 4);
        v.vy = b.vy - (v.vy >> 4);
        v.vz = b.vz - (v.vz >> 4);
    } else {
        ang.vx = gPlayer.unk220;
        ang.vy = ((Actor *)D_801A26B8)->unk10.vy;
        func_80082E7C(&a, &ang, seg, &v);
        if (func_800705D8(seg, (void *)&hit, 7) != NULL) {
            seg[3] = hit.vx;
            seg[4] = hit.vy;
            seg[5] = hit.vz;
        }
        n = 6;
        v.vx = a.vx - (v.vx >> 3);
        v.vy = a.vy - (v.vy >> 3);
        v.vz = a.vz - (v.vz >> 3);
        do {
            box[0].vx = seg[3] - 0x3C;
            box[0].vy = seg[4] - 0x64;
            box[0].vz = seg[5] - 0x3C;
            box[1].vx = seg[3] + 0x3C;
            box[1].vy = seg[4] + 0x64;
            box[1].vz = seg[5] + 0x3C;
            if (func_80070F30((uptr)box, 0, &hit, 0, 7) == NULL) {
                break;
            }
            n--;
            seg[3] += hit.vx >> 2;
            seg[4] += hit.vy >> 2;
            seg[5] += hit.vz >> 2;
        } while (n != 0);
        b.vx = seg[3];
        b.vy = seg[4];
        b.vz = seg[5];
        if (D_801987D8 & 1) {
            b.vx = D_801987EC;
            b.vy = D_801987EE;
            b.vz = D_801987F0;
            if (D_801987D0 == 0) {
                goto ease;
            }
        clear:
            D_801987D0 = 0;
            goto walk;
        }
        if (D_801987D0 != 0) {
            goto clear;
        }
        b.vx = D_801987EC + ((b.vx - D_801987EC) >> (u16)D_801987DE);
        b.vy = D_801987EE + ((b.vy - D_801987EE) >> (u16)D_801987DE);
        b.vz = D_801987F0 + ((b.vz - D_801987F0) >> (u16)D_801987DE);
    ease:
        v.vx = D_801987F4 + ((v.vx - D_801987F4) >> 1);
        v.vy = D_801987F6 + ((v.vy - D_801987F6) >> 1);
        v.vz = D_801987F8 + ((v.vz - D_801987F8) >> 1);
    walk:
        n = 6;
        do {
            box[0].vx = b.vx - 0x3C;
            box[0].vy = b.vy - 0x3C;
            box[0].vz = b.vz - 0x3C;
            box[1].vx = b.vx + 0x3C;
            box[1].vy = b.vy + 0x3C;
            box[1].vz = b.vz + 0x3C;
            if (func_80070F30((uptr)box, 0, &hit, 0, 7) == NULL) {
                break;
            }
            n--;
            b.vx += hit.vx >> 2;
            b.vy += hit.vy >> 2;
            b.vz += hit.vz >> 2;
        } while (n != 0);
    }
    *(s16 *)((u8 *)out + 0) = D_801987EC = b.vx;
    *(s16 *)((u8 *)out + 2) = D_801987EE = b.vy;
    *(s16 *)((u8 *)out + 4) = D_801987F0 = b.vz;
    *(s16 *)((u8 *)out + 8) = D_801987F4 = v.vx;
    *(s16 *)((u8 *)out + 10) = D_801987F6 = v.vy;
    *(s16 *)((u8 *)out + 12) = D_801987F8 = v.vz;
    D_80198804++;
}

void func_800835A0(void) {
    Elem800835A0 *p;
    s32 i;

    p = D_801AEB3C;
    i = 0x100;
    D_8008EF4A = D_800906CC[D_8019F518];
    do {
        p->unk6 = -1;
        p++;
    } while (--i != 0);
}

/* Delivers a hit to whatever it landed on, by the address's range: a unit (the player's own shot
   only arms the other unit's alarm), a map object's handler, an area's handler. */
void func_800835E8(s32 arg0, s32 arg1, s16 *arg2, s16 *arg3, Sub8004DE88 *arg4) {
    Sub80073104 *v;

    if ((u8 *)arg1 >= (u8 *)D_801A26B8 && (u8 *)arg1 <= (u8 *)D_801A26B8 + 0x1590) {
        if ((u8 *)arg1 != (u8 *)D_801A26B8 && (arg0 & 0x7FFFFFFF) == ((s32)D_801A26B8 & 0x7FFFFFFF)) {
            D_800411EE = 0x28;
        }
        func_80075350((Obj8007618C *)arg1, (Obj80075280 *)arg2, (uptr)arg3, (uptr)arg4);
    } else if ((u8 *)arg1 >= (u8 *)D_80198B08 && (u8 *)arg1 <= (u8 *)&D_80198B08[0x1FF]) {
        v = ((Elem800736AC *)arg1)->unk14;
        if (v != NULL && v->unk4 != NULL) {
            v->unk4(arg1, arg2, arg3, arg4, (u16)arg2[1]);
        }
    } else if ((u8 *)arg1 >= (u8 *)D_801D0B68 && (u8 *)arg1 <= (u8 *)&D_801D0B68[D_801E8B6C - 1]) {
        v = ((Elem800730DC *)arg1)->unk2C;
        if (v != NULL && v->unk4 != NULL) {
            v->unk4(arg1, 0x8000, 0, arg2, arg3, arg4);
        }
    }
}

/* A blast's damage at a shot's position: for each target the walk finds (func_8006D8F8, leaving out
   the owner, radii arg1 / arg2), at most once per actor (bits of arg7, which is returned): sparks
   from the word at arg6 (func_800873F8), then a hit of arg4's damage scaled by 1 - distance / arg3
   (func_800835E8) and func_80086854 with arg5 at its aim point. */
s32 func_80083738(Obj80085580 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4, u8 *arg5, u8 *arg6, s32 arg7) {
    SVECTOR aim;
    SVECTOR d;
    Hit hit;
    s32 score;
    void *t;
    s32 bit;
    s32 k;
    u32 w;

    t = func_8006D8F8((Actor *)((EffHead *)arg0)->unk8, (SVECTOR *)arg0, arg1, arg2, &score);
    hit.flags = arg4[0];
    while (t != NULL) {
        if ((Actor *)t >= (Actor *)D_801A26B8 && (Actor *)t <= &((Actor *)D_801A26B8)[15]) {
            bit = 1 << ((Actor *)t - (Actor *)D_801A26B8);
            if (arg7 & bit) {
                goto next;
            }
            arg7 |= bit;
        }
        func_800742DC(t, &aim);
        d.vx = aim.vx - ((EffHead *)arg0)->pos.vx;
        d.vy = aim.vy - ((EffHead *)arg0)->pos.vy;
        d.vz = aim.vz - ((EffHead *)arg0)->pos.vz;
        k = 0x1000 - (SquareRoot0(score) << 12) / arg3;
        hit.val = (*(u16 *)(arg4 + 2) * k) >> 12;
        hit.unk4 = (arg4[4] * k) >> 12;
        w = *(u32 *)arg6;
        func_800873F8((s32)t, (Sub8004DE88 *)&aim, w & 0x3FF, (w >> 10) & 0xFF, (w >> 18) & 0x1F, 1);
        func_800835E8(((EffHead *)arg0)->unk8, (s32)t, (s16 *)&hit, &d.vx, (Sub8004DE88 *)&aim);
        func_80086854(0, (Obj800895B0 *)&aim, (s32 *)arg5);
    next:
        t = func_8006D628(&score);
    }
    return arg7;
}

void func_80083928(Obj80083928 *arg0) {
    u8 count;

    count = arg0->unk21;
    if ((count % arg0->unk1E) == 0) {
        func_80087798(arg0->unk8, arg0, arg0->unk18, arg0->unk1F, count == arg0->unk20);
    }
    arg0->unk21++;
}

/* Starts an effect that fires n times, every `every` frames, from pos; the first firing is now. */
void func_8008399C(EObj8008399C *o, Vec3s *pos, s32 n, s32 kind, s32 every, s32 last) {
    o->unk6 = 1;
    o->pos = *pos;
    o->kind = kind;
    o->count = 0;
    o->tick = func_80083928;
    o->every = every;
    o->last = last;
    o->life = (n - 1) * every + 1;
    func_80083928((void *)o);
}

/* The kind-1 velocity projectile's tick (func_80085E98): func_80083D38's flight and burst while
   vel.pad (its phase) is under 0x100, then it jumps to unk28 and restarts its life at unk1E less the
   phase; past 0x100, unkB8 drifts by vel as the phase runs down. In flight unkB8 drifts only once the
   phase is spent. */
void func_80083A10(EObj80083A10 *o) {
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->vel.pad >= 0x100) {
        goto slow;
    }
    if (o->h.life < 2) {
        if (o->unk2E == 0) {
            goto end;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&d, (Sub8004DE88 *)&o->unk28);
        if (g != 0) {
            goto hit;
        }
    burst:
        if (o->unk2E != 0) {
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80086C9C(0, (Sub8004DE88 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            } else {
                func_80086854(0, (Obj800895B0 *)&o->unk28, &o->unk30);
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
            func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_800835E8(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        }
    end:
        o->h.life = o->unk1E - o->vel.pad;
        o->vel.pad = o->h.life + 0x100;
        goto slow;
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->vel, (Sub8004DE88 *)&o->unk28);
    if (g != 0) {
    hit:
        func_800873F8(g, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        goto burst;
    }
    if (o->vel.pad == 0) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
    } else {
        o->vel.pad--;
    }
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    return;
slow:
    if (o->vel.pad > 0x100) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
        o->vel.pad--;
    }
}

/* The velocity projectile's tick (func_800860EC): in flight it moves by vel, leaving a trail
   (func_80086BC4), until it hits the ground (func_8006D534); in its last tick it tests the rest of
   the way to unk28. A hit settles it (func_800873F8, func_800835E8); then it bursts by unk2E (2:
   debris sized by its spec, else sparks) at unk28, settled on its target unk38, and ends. */
void func_80083D38(EObj80083D38 *o) {
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->h.life < 2) {
        if (o->unk2E == 0) {
            goto end;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&d, (Sub8004DE88 *)&o->unk28);
        if (g != 0) {
            goto hit;
        }
    burst:
        if (o->unk2E != 0) {
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80086C9C(0, (Sub8004DE88 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            } else {
                func_80086854(0, (Obj800895B0 *)&o->unk28, &o->unk30);
            }
            func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_800835E8(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        }
    end:
        o->h.life = 0;
        return;
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->vel, (Sub8004DE88 *)&o->unk28);
    if (g != 0) {
    hit:
        func_800873F8(g, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        goto burst;
    }
    func_80086BC4(0, (s32)o, o->unkB8, o->unkBA, o->unkBA >> 8, o->unk1E, o->unkBA >> 3);
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
}

/* (fork) A homing projectile's step: its pull this tick (func_80014338 turns dir by n; none when
   n is 0) is kept in dir and added to its velocity, which is capped at max; it then moves, and what
   lies on the way is a tracked object (func_800705D8: its record's unk4) or the ground
   (func_8006D534's result); in the open it takes its area afresh (func_8006E6B4) and gives 0. */
s32 func_80083FA0(EffHead *o, s32 n, s32 max, SVECTOR *vel, SVECTOR *dir, Sub8004DE88 *hit) {
    SVECTOR old;
    SVECTOR acc;
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    s32 seg[6];
    s32 len;
    Target *t;
    s32 g;

    if (n == 0) {
        acc = D_80039C78;
    } else {
        func_80014338(dir, n, &acc);
    }
    *dir = acc;
    vel->vx += acc.vx;
    vel->vy += acc.vy;
    vel->vz += acc.vz;
    len = func_80014988(vel->vx, vel->vy, vel->vz);
    if (max < len) {
        vel->vx = vel->vx * max / len;
        vel->vy = vel->vy * max / len;
        vel->vz = vel->vz * max / len;
    }
    old = o->pos;
    o->pos.vx += vel->vx;
    o->pos.vy += vel->vy;
    o->pos.vz += vel->vz;
    seg[0] = old.vx;
    seg[1] = old.vy;
    seg[2] = old.vz;
    seg[3] = o->pos.vx;
    seg[4] = o->pos.vy;
    seg[5] = o->pos.vz;
    t = func_800705D8(seg, hit, 6);
    if (t != NULL) {
        return (s32)t->unk4;
    }
    g = func_8006D534(o->unk8, (uptr)&old, (uptr)vel, hit);
    if (g == 0) {
        o->area = func_8006E6B4(o->area, (Obj800895B0 *)o);
        return 0;
    }
    return g;
}

/* A trail's next segment: reverses vel, starts from the last segment's position (plus its velocity
   when o is below it in memory) and spawns the segment, which becomes o->last with the colour's life. */
void func_800841F8(TrailEff *o, TrailSpec *p, SVECTOR *out, uptr arg3, SVECTOR *vel) {
    TrailEff *last;
    SVECTOR *lv;

    vel->vx = -vel->vx;
    vel->vy = -vel->vy;
    vel->vz = -vel->vz;
    last = o->last;
    if (last == NULL) {
        lv = vel;
    } else {
        lv = &last->vel;
        *out = last->h.pos;
        if (o < last) {
            out->vx += last->vel.vx;
            out->vy += last->vel.vy;
            out->vz += last->vel.vz;
        }
    }
    o->last = func_800866F0(0, o, out, p->unk4, p->unk6, &p->col, &p->col2, vel, lv, o->h.area);
    o->last->h.life = p->col.cd;
}

/* The third projectile's tick (func_800862E8): it climbs until its homing starts (unk3A) and after
   its kind's last homing tick; in between it turns towards where its target will be
   (func_80015258) and keeps its engine's sound, wandering when it has no target or lost it. Kind
   3 splits into four at six ticks in. A hit is settled and bursts (debris on a tracked object
   that takes it, sparks, a blast for kinds 2-7); the trailing kinds trail and glow. */
void func_80084314(EObj80084314 *o) {
    HomingKind *k = &D_8009019C[o->kind];
    SVECTOR old;
    SVECTOR tp;
    SVECTOR ang;
    SVECTOR v;
    SVECTOR hit;
    SVECTOR d;
    SVECTOR dd;
    SVECTOR r;
    SVECTOR lead;
    s32 trail;
    s32 i;
    s32 n;
    void *t;
    s32 *tick;

    if (o->unk38 == 10) {
        o->h.unk8 &= 0x7FFFFFFF;
    }
    if (o->unk38 >= k->unk0) {
        o->rot.vx = func_800132CC(o->rot.vx, 0x400, 0x10);
        goto rise;
    }
    if (o->unk38 < o->unk3A) {
    rise:
        o->dir.vy += 8;
        if (o->dir.vy > k->unkE) {
            o->dir.vy = k->unkE;
        }
        trail = 0;
        goto move;
    }
    if (o->unk38 == o->unk3A) {
        if (o->rot.pad != 0) {
            func_8004CE44(2, (Sub8004DE88 *)o, 0x6E, 0);
        }
    } else {
        func_8004C98C(0xC, ((Elem800835A0 *)o - D_801AEB3C) + 0x2000, (SVECTOR *)o, &o->dir, 0x3C, 0xFA0, 0x10CC,
                      0, 0x1F4);
    }
    if (o->unk38 == o->unk3A + 6 && o->kind == 3) {
        for (i = 3; i != -1; i--) {
            r = o->rot;
            if (i < 2) {
                r.vy = (r.vy + 0x1C0) % 0x1000;
            } else {
                r.vy = (r.vy - 0x1C0) % 0x1000;
            }
            if (i & 1) {
                r.vx = (r.vx - 0x200) % 0x1000;
            }
            d = o->dir;
            ((EObj80084314 *)func_800862E8(o->h.unk8, &o->pos, (s32)o, &r, &d, 0x30, 0, 1, o->target))->rot.pad = 0;
        }
        o->h.life = 0;
        return;
    }
    trail = k->trail;
    if (func_800742DC(o->target, &tp) != 0 && !(o->unk3E & 2)) {
        dd.vx = tp.vx - o->aim.vx;
        dd.vy = tp.vy - o->aim.vy;
        dd.vz = tp.vz - o->aim.vz;
        o->aim = tp;
        func_80015258(o, NULL, k->unkE, &tp, &dd, &lead, NULL, k->unk14);
        lead.vx -= o->h.pos.vx;
        lead.vy -= o->h.pos.vy;
        lead.vz -= o->h.pos.vz;
        func_80014AE4(lead.vx, lead.vy, lead.vz, &ang);
        if (func_800148E4(o->rot.vx, ang.vx, k->cone) != 0 && func_800148E4(o->rot.vy, ang.vy, k->cone) != 0) {
            o->unk3E |= 1;
        } else if (o->unk3E & 1) {
            o->unk3E |= 2;
        }
    } else {
        ang.vx = o->rot.vx;
        ang.vy = o->rot.vy;
        if (rand() < 0xCCD) {
            ang.vx += (rand() & 0x3F) - 0x20;
            ang.vy += (rand() & 0x3F) - 0x20;
        }
    }
    o->rot.vx = func_800132CC(o->rot.vx, ang.vx, k->turn);
    o->rot.vy = func_800132CC(o->rot.vy, ang.vy, k->turn);
    ang.vx = -o->rot.vx;
    ang.vy = o->rot.vy;
    func_80014774(&ang, &v);
move:
    old = o->h.pos;
    t = (void *)func_80083FA0(&o->h, trail, k->unkE, &o->dir, &v, (Sub8004DE88 *)&hit);
    if (t != NULL) {
        func_800873F8((s32)t, (Sub8004DE88 *)&hit, k->unk24 & 0x3FF, ((u32)k->unk24 >> 10) & 0xFF,
                      ((u32)k->unk24 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, (s32)t, &o->pos.x, &o->dir.vx, (Sub8004DE88 *)&hit);
        if ((Target *)t >= D_801E8B74 && (Target *)t <= &D_801E8B74[255] && (((Target *)t)->obj->flags & 1)) {
            n = ((u32)k->spark >> 17) & 0x3FF;
            func_80086DDC(0, &hit, n >> 2, k->unk16, 0x28, n >> 2, (n >> 2) << 2, (n >> 2) >> 1, (n >> 2) << 1, 0x40);
        }
        func_80086854(0, &hit, &k->spark);
        if (o->kind >= 2 && o->kind < 8) {
            *(ShotRec *)&r = *(ShotRec *)&o->pos;
            ((ShotRec *)&r)->unk2 >>= 3;
            ((ShotRec *)&r)->unk4 >>= 2;
            func_80087798(0, (Obj80083928 *)&hit, (s16 *)&r, 5, 1);
        }
        if (trail != 0) {
            func_800841F8(o, k, &old, &hit, &v);
        }
        o->h.life = 0;
    } else {
        if (o->h.life == 0) {
            func_80086854(0, o, &k->spark);
            o->h.life = 0;
        }
        if (trail != 0) {
            o->blink = o->blink == 0;
            func_8008589C(0, (Obj80085580 *)o, k->unk8, k->unkA, 0, o->h.area)->unk12 = 0;
            tick = &D_801A5DC4;
            if (*tick & 1) {
                func_800841F8(o, k, &old, o, &v);
            }
            if ((*tick & 7) == 0) {
#ifdef AC_NATIVE
                func_80089F7C(o->target, 1, o->h.unk8);
#else
                func_80089F7C(o->target, 1, o->h.unk8 | 0x80000000);
#endif
            }
        } else {
            o->blink = 0;
        }
    }
    o->unk38++;
}

/* Splits a move into steps of at most h across (half the larger of |x|, |z|) and vert up: out is
   the step and out->pad how many. */
void func_80084A98(SVECTOR *v, s32 h, s32 vert, SVECTOR *out) {
    s32 x;
    s32 y;
    s32 z;
    s32 n;
    s32 m;

    x = abs(v->vx);
    y = abs(v->vy);
    z = abs(v->vz);
    if (x < z) {
        x = z;
    }
    n = (x >> 1) / h;
    m = y / vert;
    if (n < m) {
        n = m;
    }
    n++;
    out->pad = n;
    out->vx = v->vx / n;
    out->vy = v->vy / n;
    out->vz = v->vz / n;
}

/* A projectile's step-by-step march: its box (2w wide, h tall) and centre advance by step, up to
   step->pad times; at a map hit (func_80070F30: -1) or one against an actor (func_8006D5BC) it is
   put there and the hit returned. Otherwise it moves by move and 0 is returned. */
s32 func_80084B58(EffHead *o, SVECTOR *move, SVECTOR *step, s32 w, s32 h) {
    SVECTOR box[2];
    SVECTOR c;
    s32 n;
    s32 r;

    box[0].vx = o->pos.vx - w;
    box[0].vz = o->pos.vz - w;
    box[0].vy = o->pos.vy - (h >> 1);
    box[1].vx = o->pos.vx + w;
    box[1].vz = o->pos.vz + w;
    box[1].vy = o->pos.vy + (h >> 1);
    c = o->pos;
    c.vy += h >> 1;
    n = step->pad;
    do {
        box[0].vx += step->vx;
        box[1].vx += step->vx;
        c.vx += step->vx;
        box[0].vy += step->vy;
        box[1].vy += step->vy;
        c.vy += step->vy;
        box[0].vz += step->vz;
        box[1].vz += step->vz;
        c.vz += step->vz;
        if (func_80070F30((uptr)box, (uptr)step, NULL, -1, 6) != 0) {
            r = -1;
            goto hit;
        }
#ifdef AC_NATIVE
        r = (s32)(uptr)func_8006D5BC((Elem80074728 *)o->unk8, (uptr)&c, w, h);
#else
        r = func_8006D5BC((Elem80074728 *)o->unk8, (uptr)&c, w, h);
#endif
        if (r != 0) {
        hit:
            o->pos = c;
            o->pos.vy -= h >> 1;
            return r;
        }
    } while (--n != 0);
    o->pos.vx += move->vx;
    o->pos.vy += move->vy;
    o->pos.vz += move->vz;
    o->area = func_8006E6B4(o->area, (Obj800895B0 *)o);
    return 0;
}

/* A projectile's tick: it blinks and moves (func_80084B58); on a hit or when its life runs out it
   sounds and becomes a burst (func_8008399C), else it is drawn and leaves a puff. */
void func_80084DAC(EObj80084DAC *o) {
    u8 unused[0x28]; /* retail keeps a 0x28-byte frame it never touches */
    ShotKind *k;

    o->blink = o->blink == 0;
    k = &D_80090354[o->kind];
    if (func_80084B58(&o->h, &o->unk1E, &o->unk26, k->unk0, k->unk2) != 0) {
    hit:
        func_8004CC30(7, NULL, (void *)o, 0x7F, 0x2EE0, 0x36B0, 0);
        o->h.unk8 &= 0x7FFFFFFF;
        func_8008399C((void *)o, &o->pos, k->unk6, k->unk7, k->unk8, 0);
        return;
    }
    if (o->h.life == 0) {
        goto hit;
    }
    func_80056B54(0, (void *)o, 0, o->h.area, 0xFFFF, k->unk9, k->unk4);
    ((EffHead *)func_8008589C(0, (void *)o, 0x23, 0x1F4, 0, o->h.area))->life = 0;
}

/* (fork) The second projectile's tick (func_80086598): unkBC turns by 0x80; at the end of its life
   after a hit (unk26.pad) it bursts. Otherwise it tests the way ahead (func_8006D534): a hit is
   settled (func_800873F8 twice, func_800835E8) and leaves a blast (func_80087798) with a weaker copy
   of its record, then the burst: a spark at it and four more within 500, each smaller. In the open
   it moves by dir and takes its area afresh, trailing two growths (func_8008589C) or, every fourth
   tick, a spark (D_80090794). */
void func_80084EE0(EObj80084EE0 *o) {
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR w;
    ShotRec t;
    s32 spec;
    s32 g;
    s32 n;
    s32 r;

    o->unkBC += 0x80;
    if (o->h.life == 0 && o->unk26.pad != 0) {
        goto burst;
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->dir, (Sub8004DE88 *)&o->unk26);
    if (g != 0) {
        func_800873F8(g, (Sub8004DE88 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->dir.vx, (Sub8004DE88 *)&o->unk26);
        func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        t = *(ShotRec *)&o->pos;
        t.unk2 >>= 3;
        t.unk4 >>= 2;
        func_80087798(0, (Obj80083928 *)&o->unk26, (s16 *)&t, 5, 1);
    burst:
        spec = o->unk30;
        func_80086854(0, (Obj800895B0 *)o, &spec);
        spec |= 0xF8001C00;
        n = 4;
        do {
            w.vx = o->h.pos.vx + func_80014D78(1000) - 500;
            w.vy = o->h.pos.vy + func_80014D78(1000) - 500;
            r = func_80014D78(1000);
            spec = (spec & ~0x1E000) | ((n * 2 & 0xF) << 13);
            w.vz = o->h.pos.vz + r - 500;
            func_80086854(0, (Obj800895B0 *)&w, &spec);
        } while (--n != 0);
        o->h.life = 0;
        return;
    }
    o->h.pos.vx += o->dir.vx;
    o->h.pos.vy += o->dir.vy;
    o->h.pos.vz += o->dir.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    if (o->unkBE != 0) {
        func_8008589C(0, (Obj80085580 *)o, 0x24, 0xB4, 100, o->h.area)->unk12 = 0;
        func_8008589C(0, (Obj80085580 *)o, 0x24, 0xDC, 100, o->h.area)->unk12 = 0;
    } else if (!(o->h.life & 3)) {
        func_80086854(0, (Obj800895B0 *)o, &D_80090794);
    }
}

void func_800851A8(Obj800851A8 *arg0) {
    arg0->unk0 += arg0->unk1C;
    arg0->unk2 += arg0->unk1E;
    arg0->unk4 += arg0->unk20;
    arg0->unkB8 += arg0->unk24;
    arg0->unkBA += arg0->unk26;
    arg0->unkBC += arg0->unk28;
    arg0->unkC0 += arg0->unk18;
    arg0->unkC1 += arg0->unk19;
    arg0->unkC2 += arg0->unk1A;
}

/* A spark's tick: after its delay, draws it (unless its colour is 7) at its kind's size for this
   frame, then steps the frame and its size. */
void func_8008523C(Spark *s) {
    SparkKind *k;

    if (s->delay == 0) {
        s->h.pos.pad = 0;
        k = (SparkKind *)&D_80090164[s->kind];
        if (s->col != 7) {
            func_80056B54(0, (void *)s, 0, s->h.area, D_8008FB48[s->col].cd, (u8 *)&D_8008FB48[s->col],
                          (k->sizes[s->frame] * s->unkBA) >> 10);
        }
        s->frame += s->step;
        s->unkB8 += s->step;
    } else {
        s->delay--;
    }
}

/* Grows an effect: its drawn size is size * scale, the growth accelerates by its row's accel, and
   the effect ends when the size runs out. */
void func_80085328(EObj80085328 *o) {
    o->unkBA = (o->scale * o->size) >> 12;
    o->size += o->grow;
    if (o->size <= 0) {
        o->life = 0;
    } else {
        o->grow += D_800906C4[o->row].accel;
    }
}

void func_80085394(Obj80085394 *arg0) {
    arg0->unkBA += arg0->unk18;
    arg0->unk18 += arg0->unk1A;
    if ((s16)arg0->unkBA <= arg0->unk1C) {
        arg0->unk12 = 0;
    }
}

/* The debris tick (func_80086C9C): unkBC grows by unk1A and unkBA by unk18, which in turn change by
   unk1E and unk1C; the piece dies when unkBC falls below unk20 or unkBA runs out. */
/* The debris tick (func_80086C9C): unkBC grows by unk1A and unkBA by unk18, which in turn change by
   unk1E and unk1C; the piece dies when unkBC falls below unk20 or unkBA runs out. */
void func_800853D4(EObj80086C9C *o) {
    o->unkBC += o->unk1A;
    if (o->unkBC < o->unk20) {
    kill:
        o->h.life = 0;
        return;
    }
    o->unkBA += o->unk18;
    if (o->unkBA <= 0) {
        goto kill;
    }
    o->unk1A += o->unk1E;
    o->unk18 += o->unk1C;
}

void func_80085454(Obj80087A24 *arg0) {
    arg0->unkBE += arg0->unk1E;
    arg0->unkB8 += arg0->unk28;
    arg0->unkB9 += arg0->unk29;
    arg0->unkBA += arg0->unk2A;
    arg0->unk0 += arg0->unk18 >> 8;
    arg0->unk2 += arg0->unk1A >> 8;
    arg0->unk4 += arg0->unk1C >> 8;
    arg0->unk18 += arg0->unk20;
    arg0->unk1A += arg0->unk22;
    arg0->unk1C += arg0->unk24;
}

void func_80085510(Obj80085510 *arg0) {
    arg0->unk0 += arg0->unk18;
    arg0->unk2 += arg0->unk1A;
    arg0->unk4 += arg0->unk1C;
    arg0->unkC6 += arg0->unk20;
    arg0->unkC8 += arg0->unk22;
    arg0->unkCA += arg0->unk24;
    arg0->unk1A += 6;
}

void func_80085580(Obj80085580 *arg0) {
    u8 col[4];
    Elem80085580 *e;
    s32 t;
    s32 old;
    u16 pos;

    arg0->unkC4 += arg0->unk24;
    arg0->unkC6 += arg0->unk24;
    arg0->unkC8 += arg0->unk24;
    e = &D_80090364[arg0->unk2D];
    arg0->unkCC += e->unk26;
    arg0->unkCD += e->unk27;
    pos = arg0->unkC4;
    arg0->unkCE += e->unk28;
    arg0->unk24 += e->unk6;
    old = arg0->unk2A << 16;
    arg0->unk2A = pos;
    if (arg0->unk18 != 0) {
        arg0->unk20 = func_80083738(arg0, old >> 18, (s16)pos >> 2, (s16)e->unk8 >> 2,
                                    &arg0->unk18, e->unkC, e->unk10, arg0->unk20);
    }
    if (arg0->unk26 > 0) {
        if (e->unk1D != 0xFF) {
            t = (arg0->unk12 << 12) / arg0->unk2C;
            LoadAverageCol(e->unk1A, e->unk1E, t, 0x1000 - t, col);
            func_80056B54(0, arg0, 0, arg0->unkE, 0xFFFF, col, arg0->unk26);
        }
        arg0->unk26 += arg0->unk28;
        arg0->unk28 += e->unk18;
        func_8008589C(0, arg0, e->unk2C, arg0->unk26 >> 1, 0, arg0->unkE)->unk12 = 0;
    }
}

/* Sets up an effect object's head: owner, position and the area it is in (arg3, or looked up). */
void func_80085764(Obj80085394 *arg0, s32 arg1, uptr arg2, s32 arg3) {
    EffHead *o = (EffHead *)arg0;

    o->unk8 = arg1;
    o->pos = *(SVECTOR *)arg2;
    o->pos.pad = 0;
    o->unkC = -1;
    o->unk11 = 0xFF;
    o->kind = 0;
    o->life = -1;
    o->tick = NULL;
    if (arg3 == -1) {
        o->area = func_8006E6B4(-1, (Obj800895B0 *)o);
    } else {
        o->area = arg3;
    }
}

void func_800857EC(EObj800857EC *o, s32 a, s32 b, SVECTOR *v) {
    o->unk10 = 0;
    o->unkDC = 0;
    o->unkB8 = *v;
    o->unkC0 = a;
    o->unkC2 = b;
    o->unkC4 = o->unkC6 = o->unkC8 = 0;
}

/* Makes the effect a kind-4 one: a value, two vectors and a colour. */
void func_8008582C(EObj8008582C *o, s32 a, SVECTOR *p, SVECTOR *q, CVECTOR *c) {
    o->kind = 4;
    o->unkB8 = a;
    o->unkBA = 0;
    o->unkBC = *p;
    o->unkC4 = *q;
    o->unkCC = *c;
}

Sub80085580 *func_8008589C(s32 arg0, Obj80085580 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    Obj80085394 *obj;

    obj = func_80089ECC(0);
    if (obj == &D_8008EC88) {
        return (Sub80085580 *)obj;
    }
    func_80085764(obj, arg0, (uptr)arg1, arg5);
    obj->unk10 = 2;
    obj->unkB8 = arg2;
    obj->unkBA = arg3;
    obj->unkBC = arg4;
    obj->unk14 = NULL;
    return (Sub80085580 *)obj;
}

/* Spawns a kind-6 effect (no tick); D_8008EC88 if the pool is full. */
Obj80085394 *func_80085948(s32 arg0, uptr arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, CVECTOR *arg6) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg1, arg5);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = arg2;
    ((EObj80085948 *)obj)->unkBE = arg3;
    ((EObj80085948 *)obj)->unkC0 = arg4;
    ((EObj80085948 *)obj)->col = *arg6;
    obj->unk14 = NULL;
    return obj;
}

/* Spawns a kind-1 effect (no tick) with a vector, a pair and two values; D_8008EC88 if the pool
   is full. */
Obj80085394 *func_80085A14(s32 arg0, uptr arg1, SVECTOR *arg2, s32 arg3, Vec2s *arg4, s32 arg5) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg1, -1);
    obj->unk10 = 1;
    ((EObj80085A14 *)obj)->unkB8 = *arg2;
    ((EObj80085A14 *)obj)->unkC0 = *arg4;
    ((EObj80085A14 *)obj)->unkC4 = arg3;
    ((EObj80085A14 *)obj)->unkC6 = arg5;
    obj->unk14 = NULL;
    return obj;
}

s32 func_80085AFC(void *o, SVECTOR *dir, SVECTOR *a, s32 b, s32 c, SVECTOR *out) {
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    s32 seg[6];
    s32 len;
    s32 n;
    s32 hx;
    s32 hy;
    s32 hz;
    s32 m;
    s32 ax;
    s32 k;
    s32 num;
    s32 den;
    Target *t;

    len = SquareRoot0(dir->vx * dir->vx + dir->vy * dir->vy + dir->vz * dir->vz);
    if (len == 0) {
        ((EffHead *)o)->life = 0;
#ifdef AC_NATIVE
        return 0;
#else
        return;
#endif
    }
    n = c / len + 1;
    seg[0] = ((EffHead *)o)->pos.vx;
    seg[1] = ((EffHead *)o)->pos.vy;
    seg[2] = ((EffHead *)o)->pos.vz;
    if (b != 0) {
        seg[0] -= (a->vx * b) >> 12;
        seg[1] -= (a->vy * b) >> 12;
        seg[2] -= (a->vz * b) >> 12;
    }
    if (c >= 0x3A99) {
        hx = dir->vx * n;
        hy = dir->vy * n;
        hz = dir->vz * n;
        seg[3] = ((EffHead *)o)->pos.vx + (hx >> 1);
        seg[4] = ((EffHead *)o)->pos.vy + (hy >> 1);
        seg[5] = ((EffHead *)o)->pos.vz + (hz >> 1);
        t = func_800705D8(seg, (Sub8004DE88 *)out, 6);
        if (t != NULL) {
            goto hit;
        }
        seg[0] = seg[3];
        seg[1] = seg[4];
        seg[2] = seg[5];
        seg[3] = ((EffHead *)o)->pos.vx + hx;
        seg[4] = ((EffHead *)o)->pos.vy + hy;
        seg[5] = ((EffHead *)o)->pos.vz + hz;
        t = func_800705D8(seg, (Sub8004DE88 *)out, 6);
        if (t != NULL) {
            goto hit;
        }
        goto miss;
    } else {
        seg[3] = ((EffHead *)o)->pos.vx + dir->vx * n;
        seg[4] = ((EffHead *)o)->pos.vy + dir->vy * n;
        seg[5] = ((EffHead *)o)->pos.vz + dir->vz * n;
        t = func_800705D8(seg, (Sub8004DE88 *)out, 6);
        if (t == NULL) {
            goto miss;
        }
    }
hit:
    if ((t->obj->flags & 1) == 0) {
        out->pad = 1;
    } else {
        out->pad = 2;
    }
    if (dir->vx < 0) {
        k = -dir->vx;
    } else {
        k = dir->vx;
    }
    m = k;
    ax = 0;
    if (dir->vy >= 0) {
        k = dir->vy;
    } else {
        k = -dir->vy;
    }
    if (m < k) {
        m = k;
        ax = 1;
    }
    if (dir->vz < 0) {
        k = -dir->vz;
    } else {
        k = dir->vz;
    }
    if (m < k) {
        num = out->vz - ((EffHead *)o)->pos.vz;
        den = dir->vz;
    div:
        ((EffHead *)o)->life = num / den;
        if (((EffHead *)o)->life < 0) {
            ((EffHead *)o)->life = 0;
        }
    } else if (ax != 0) {
        num = out->vy - ((EffHead *)o)->pos.vy;
        den = dir->vy;
        goto div;
    } else {
        num = out->vx - ((EffHead *)o)->pos.vx;
        den = dir->vx;
        goto div;
    }
    return (s32)t->unk4;
miss:
    out->pad = 0;
    ((EffHead *)o)->life = n;
    return 0;
}

/* Fires a kind-1 projectile along dir (normalised, jittered by up to jitter, times speed >> 12;
   ticked by func_80083A10, which runs once at once) from pos, with sound snd (func_8004CE44); arg9
   0 marks it (pos.pad = 1). D_8008EC88 if the pool is full. */
Obj80085394 *func_80085E98(s32 arg0, Vec3s *pos, SVECTOR *arg2, SVECTOR *dir, s32 speed, s32 arg5,
                           s32 arg6, CVECTOR *col, s32 arg8, s32 arg9, s32 arg10, s32 *arg11, s32 *arg12,
                           s32 jitter, s32 snd) {
    Obj80085394 *obj = func_80089ECC(1);
    SVECTOR v;
    s32 half;

    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, (uptr)arg2, -1);
        obj->unk10 = 1;
        ((EObj80083A10 *)obj)->unkB8 = *arg2;
        ((EObj80083A10 *)obj)->col = *col;
        ((EObj80083A10 *)obj)->unkC4 = arg6;
        ((EObj80083A10 *)obj)->unkC6 = arg8;
        VectorNormalSS(dir, &v);
        if (jitter != 0) {
            half = jitter >> 1;
            v.vx += (rand() & jitter) - half;
            v.vy += (rand() & jitter) - half;
            v.vz += (rand() & jitter) - half;
        }
        ((EObj80083A10 *)obj)->vel.vx = (v.vx * speed) >> 12;
        ((EObj80083A10 *)obj)->vel.vy = (v.vy * speed) >> 12;
        ((EObj80083A10 *)obj)->vel.vz = (v.vz * speed) >> 12;
        ((EObj80083A10 *)obj)->pos = *pos;
        ((EObj80083A10 *)obj)->unk30 = *arg11;
        ((EObj80083A10 *)obj)->unk34 = *arg12;
        ((EObj80083A10 *)obj)->unk1E = ((EObj80083A10 *)obj)->vel.pad = arg9;
        ((EObj80083A10 *)obj)->unk2E = 0;
        if (arg9 == 0) {
            ((EObj80083A10 *)obj)->h.pos.pad = 1;
        }
        obj->unk14 = func_80083A10;
        ((EObj80083A10 *)obj)->unk38 = func_80085AFC(obj, &((EObj80083A10 *)obj)->vel, &v, arg10, arg5,
                                                     (SVECTOR *)&((EObj80083A10 *)obj)->unk28);
        func_80083A10(obj);
        func_8004CE44(snd, (Sub8004DE88 *)arg2, 0x5A, 0);
    }
    return obj;
}

/* Fires a projectile along dir (normalised, jittered by up to jitter, times speed >> 12; ticked by
   func_80083D38, which runs once at once) from pos, with sound snd (func_8004CE44); D_8008EC88 if
   the pool is full. */
Obj80085394 *func_800860EC(s32 arg0, Vec3s *pos, Sub8004DE88 *arg2, SVECTOR *dir, s32 speed, s32 arg5,
                           s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 *arg10, s32 *arg11, s32 jitter,
                           s32 snd) {
    Obj80085394 *obj = func_80089ECC(1);
    SVECTOR v;
    s32 half;

    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, (uptr)arg2, -1);
        obj->unk10 = 2;
        ((EObj80083D38 *)obj)->unkB8 = arg6;
        ((EObj80083D38 *)obj)->unkBA = arg7;
        ((EObj80083D38 *)obj)->unkBC = 100;
        VectorNormalSS(dir, &v);
        if (jitter != 0) {
            half = jitter >> 1;
            v.vx += (rand() & jitter) - half;
            v.vy += (rand() & jitter) - half;
            v.vz += (rand() & jitter) - half;
        }
        ((EObj80083D38 *)obj)->vel.vx = (v.vx * speed) >> 12;
        ((EObj80083D38 *)obj)->vel.vy = (v.vy * speed) >> 12;
        ((EObj80083D38 *)obj)->vel.vz = (v.vz * speed) >> 12;
        ((EObj80083D38 *)obj)->pos = *pos;
        ((EObj80083D38 *)obj)->unk30 = *arg10;
        ((EObj80083D38 *)obj)->unk34 = *arg11;
        ((EObj80083D38 *)obj)->unk1E = arg8;
        ((EObj80083D38 *)obj)->unk2E = 0;
        obj->unk14 = func_80083D38;
        ((EObj80083D38 *)obj)->unk38 = func_80085AFC(obj, &((EObj80083D38 *)obj)->vel, &v, arg9, arg5,
                                                     (SVECTOR *)&((EObj80083D38 *)obj)->unk28);
        func_80083D38(obj);
        func_8004CE44(snd, arg2, 0x5A, 0);
    }
    return obj;
}

/* Fires the third projectile of kind `kind` (ticked by func_80084314) from pos along dir after
   target, aimed at its aim point, for its kind's life; D_8008EC88 if the pool is full. */
Obj80085394 *func_800862E8(uptr arg0, Vec3s *pos, uptr arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5, s32 kind,
                           s32 arg7, void *target) {
    Obj80085394 *obj = func_80089ECC(1);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg2, -1);
    func_800857EC((EObj800857EC *)obj, arg5, 0, arg3);
    ((EObj80084314 *)obj)->dir = *dir;
    ((EObj80084314 *)obj)->pos = *pos;
    ((EObj80084314 *)obj)->kind = kind;
    ((EObj80084314 *)obj)->target = target;
    ((EObj80084314 *)obj)->unk30 = 0;
    ((EObj80084314 *)obj)->unk38 = 0;
    ((EObj80084314 *)obj)->unk3A = arg7;
    ((EObj80084314 *)obj)->unk3E = 0;
    func_800742DC(target, &((EObj80084314 *)obj)->aim);
    ((EObj80084314 *)obj)->blink = rand() & 1;
    ((EObj80084314 *)obj)->h.life = D_8009019C[kind].life;
    obj->unk14 = func_80084314;
    return obj;
}

/* Fires a projectile of kind `kind` (ticked by func_80084DAC) from pos along dir, for life ticks,
   stepping by its kind's row of D_80090354; D_8008EC88 if the pool is full. */
Obj80085394 *func_80086448(s32 arg0, Vec3s *pos, Sub8004DE88 *arg2, SVECTOR *arg3, SVECTOR *dir, s32 arg5,
                           s32 kind, s32 life) {
    Obj80085394 *obj = func_80089ECC(1);
    ShotKind *k;

    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, (uptr)arg2, -1);
        func_800857EC((EObj800857EC *)obj, arg5, 0, arg3);
        ((EObj80084DAC *)obj)->unk1E = *dir;
        ((EObj80084DAC *)obj)->pos = *pos;
        ((EObj80084DAC *)obj)->kind = kind;
        ((EObj80084DAC *)obj)->h.life = life;
        ((EObj80084DAC *)obj)->blink = rand() & 1;
        k = &D_80090354[kind];
        func_80084A98(dir, k->unk0, k->unk2, &((EObj80084DAC *)obj)->unk26);
        obj->unk14 = func_80084DAC;
        func_8004CE44(0, arg2, 0x78, 0);
    }
    return obj;
}

/* Fires the second projectile (ticked by func_80084EE0) from pos along dir; D_8008EC88 if the
   pool is full. */
Obj80085394 *func_80086598(s32 arg0, Vec3s *pos, s32 *arg2, s32 *arg3, s32 arg4, SVECTOR *arg5, SVECTOR *dir,
                           s32 arg7, s32 arg8) {
    Obj80085394 *obj = func_80089ECC(1);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg4, -1);
    func_800857EC((EObj800857EC *)obj, arg7, 0, arg5);
    ((EObj80084EE0 *)obj)->blink = rand() & 1;
    ((EObj80084EE0 *)obj)->unkBE = arg7 != 0x37;
    ((EObj80084EE0 *)obj)->pos = *pos;
    ((EObj80084EE0 *)obj)->unk30 = *arg2;
    ((EObj80084EE0 *)obj)->unk34 = *arg3;
    ((EObj80084EE0 *)obj)->dir.pad = 0;
    ((EObj80084EE0 *)obj)->dir = *dir;
    ((EObj80084EE0 *)obj)->unk38 = func_80085AFC(obj, &((EObj80084EE0 *)obj)->dir, 0, 0, arg8,
                                                 &((EObj80084EE0 *)obj)->unk26);
    obj->unk14 = func_80084EE0;
    return obj;
}

/* Spawns a trail segment (ticked by func_800851A8) with its colours, velocity and arg8; D_8008EC88 if
   the pool is full. */
void *func_800866F0(s32 arg0, void *arg1, SVECTOR *arg2, s32 arg3, s32 arg4, CVECTOR *arg5,
                    CVECTOR *arg6, SVECTOR *arg7, SVECTOR *arg8, s32 arg9) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, (uptr)arg1, arg9);
    obj->unk10 = 1;
    ((TrailSeg *)obj)->unkB8 = *arg2;
    ((TrailSeg *)obj)->unkC4 = arg3;
    ((TrailSeg *)obj)->unkC6 = arg4;
    ((TrailSeg *)obj)->col2 = *arg5;
    ((TrailSeg *)obj)->col = *arg6;
    ((TrailSeg *)obj)->vel = *arg7;
    ((TrailSeg *)obj)->unk24 = *arg8;
    obj->unk14 = func_800851A8;
    return obj;
}

Obj80086854 *func_80086854(s32 arg0, Obj800895B0 *arg1, s32 *arg2) {
    Obj80086854 *obj;
    Elem80086854 *e;
    Sub80086854 *kind;
    s32 n;

    if ((*arg2 & 7) == 7 || (obj = (Obj80086854 *)func_80089ECC(0)) == (Obj80086854 *)&D_8008EC88) {
        return (Obj80086854 *)&D_8008EC88;
    }
    if ((*arg2 & 0xF8000000) != 0xF8000000) {
        e = &D_80090128[(u32)*arg2 >> 27];
        func_8004CE44(e->unk0, (Sub8004DE88 *)arg1, e->unk4, e->unk6);
    }
    kind = &D_80090164[*arg2 & 7];
    func_80085764((Obj80085394 *)obj, arg0, (uptr)arg1, -1);
    obj->unk10 = 2;
    obj->unkB8 = kind->unk0;
    obj->unk18 = *arg2 & 7;
    obj->unkBA = ((u32)*arg2 >> 17) & 0x3FF;
    obj->unkBC = 100;
    obj->unk1B = ((u32)*arg2 >> 10) & 7;
    obj->unk19 = ((u32)*arg2 >> 3) & 3;
    n = ((u32)*arg2 >> 13) & 0xF;
    obj->unk1C = n;
    obj->unk12 = (((u32)*arg2 >> 5) & 0x1F) + n - 1;
    if (obj->unk1C != 0) {
        obj->unk6 = 1;
    }
    obj->unk14 = func_8008523C;
    obj->unk1A = 0;
    return obj;
}

/* A spark at pos, then n more within spread of it (with the spec's no-sound and size bits set). */
void func_800869F0(s32 arg0, SVECTOR *pos, s32 spread, s32 n, s32 *spec) {
    SVECTOR v;
    s32 spec2;
    s32 d = spread * 2;

    if (n == 0) {
        return;
    }
    func_80086854(arg0, (void *)pos, spec);
    if (n > 0) {
        spec2 = *spec | 0xF8001C00;
        do {
            v.vx = pos->vx + func_80014D78(d) - spread;
            v.vy = pos->vy + func_80014D78(d) - spread;
            v.vz = pos->vz + func_80014D78(d) - spread;
            func_80086854(arg0, (void *)&v, &spec2);
        } while (--n != 0);
    }
}

/* Spawns a growth effect from row of the growth table (ticked by func_80085328, which runs once
   now); D_8008EC88 if the pool is full. */
Obj80085394 *func_80086AD8(s32 arg0, uptr arg1, s32 arg2, s32 row, s32 scale) {
    Obj80085394 *obj = func_80089ECC(0);
    EffGrow *g;

    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, arg1, -1);
        obj->unk10 = 2;
        g = &D_800906C4[row];
        ((EObj80085328 *)obj)->unkB8 = arg2;
        ((EObj80085328 *)obj)->unkBA = 0;
        ((EObj80085328 *)obj)->unkBC = 0;
        ((EObj80085328 *)obj)->unk18 = 0;
        ((EObj80085328 *)obj)->scale = scale;
        ((EObj80085328 *)obj)->row = row;
        ((EObj80085328 *)obj)->size = g->size;
        ((EObj80085328 *)obj)->grow = g->grow;
        ((EObj80085328 *)obj)->life = g->life;
        ((EObj80085328 *)obj)->tick = func_80085328;
        func_80085328((void *)obj);
    }
    return obj;
}

Obj80085394 *func_80086BC4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    Obj80085394 *obj;

    obj = func_80089ECC(0);
    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, arg1, -1);
        obj->unk10 = 2;
        obj->unkB8 = arg2;
        obj->unkBA = arg3;
        obj->unkBC = 0;
        obj->unk1C = arg6;
        obj->unk18 = arg4;
        obj->unk1A = arg5;
        obj->unk14 = func_80085394;
        func_80085394(obj);
    }
    return obj;
}

/* Spawns a kind-5 debris effect (ticked by func_800853D4), with sound arg10 (-1: none) loudest for
   small pieces; D_8008EC88 if the pool is full. */
Obj80085394 *func_80086C9C(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7,
                           s32 arg8, s32 arg9, s32 arg10, u8 *arg11) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, (uptr)arg1, -1);
    if (arg10 != -1) {
        func_8004CC30(arg10, arg11, arg1, (arg6 >> 3) + 0x32, 0x14D5, 0x1A0A, 0x10 - (arg6 >> 3));
    }
    obj->unk10 = 5;
    ((EObj80086C9C *)obj)->unkB8 = arg2;
    ((EObj80086C9C *)obj)->unkBA = arg3;
    ((EObj80086C9C *)obj)->unkBC = arg4;
    ((EObj80086C9C *)obj)->unkBE = 100;
    ((EObj80086C9C *)obj)->unk18 = arg5;
    ((EObj80086C9C *)obj)->unk1A = arg6;
    ((EObj80086C9C *)obj)->unk1C = arg7;
    ((EObj80086C9C *)obj)->unk1E = arg8;
    ((EObj80086C9C *)obj)->unk20 = arg9;
    obj->unk14 = func_800853D4;
    return obj;
}

/* Throws n pieces of debris (func_80086C9C) within spread of pos, each with random size and spin;
   only the first plays sound snd. */
void func_80086DDC(s32 arg0, SVECTOR *pos, s32 spread, s32 n, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8,
                   s32 snd) {
    SVECTOR v;
    s32 d;
    s32 a;
    s32 b;

    v.vy = pos->vy;
    d = spread * 2;
    while (--n != -1) {
        v.vx = pos->vx + func_80014D78(d) - spread;
        v.vz = pos->vz + func_80014D78(d) - spread;
        a = arg5 + func_80014D78(arg7);
        b = arg6 + func_80014D78(arg8);
        func_80086C9C(arg0, (void *)&v, arg4, a, b, a >> 3, b >> 2, -a >> 6, -(b / ((rand() & 7) + 0x1B)), b >> 2,
                      snd, NULL);
        snd = -1;
    }
}

/* Spawns a kind-6 drifting particle (ticked by func_80085454) turning at rate from angle, with
   its velocity, acceleration, colour and colour step; D_8008EC88 if the pool is full. */
Obj80085394 *func_80086F20(s32 arg0, uptr arg1, s32 arg2, s32 angle, s32 rate, SVECTOR *vel, SVECTOR *acc,
                           CVECTOR *col, CVECTOR *dcol) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg1, -1);
    obj->unk10 = 6;
    ((EObj80085454 *)obj)->unkBC = arg2;
    ((EObj80085454 *)obj)->angle = angle;
    ((EObj80085454 *)obj)->unkC0 = 100;
    ((EObj80085454 *)obj)->col = *col;
    ((EObj80085454 *)obj)->vel = *vel;
    ((EObj80085454 *)obj)->vel.pad = rate;
    ((EObj80085454 *)obj)->acc = *acc;
    ((EObj80085454 *)obj)->dcol = *dcol;
    obj->unk14 = func_80085454;
    return obj;
}

/* Spawns a kind-3 falling piece (ticked by func_80085510) at rot, with its velocity and spin;
   D_8008EC88 if the pool is full. */
Obj80085394 *func_80087070(s32 arg0, uptr arg1, SVECTOR *rot, Blk14 *arg3, SVECTOR *vel, SVECTOR *spin, s32 arg6,
                           s32 arg7) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, arg1, arg7);
    obj->unk10 = 3;
    ((EObj80085510 *)obj)->unkB8 = *arg3;
    ((EObj80085510 *)obj)->rot = *rot;
    ((EObj80085510 *)obj)->unkCE = arg6;
    ((EObj80085510 *)obj)->vel = *vel;
    ((EObj80085510 *)obj)->spin = *spin;
    obj->unk14 = func_80085510;
    return obj;
}

s32 func_800871CC(s32 arg0) {
    return ((rand() * arg0) >> 15) - (arg0 >> 1);
}

/* Jitters a colour: each channel becomes the average plus func_800871CC of the channels' range. */
void func_80087208(u8 *r, u8 *g, u8 *b) {
    s32 cr = *r;
    s32 cg = *g;
    s32 cb = *b;
    s32 avg = (cr + cg + cb) / 3;
    s32 hi;
    s32 lo;

    if (cg < cr) {
        hi = cr;
        lo = cg;
    } else {
        hi = cg;
        lo = cr;
    }
    if (hi < cb) {
        hi = cb;
    }
    if (cb < lo) {
        lo = cb;
    }
    hi -= lo;
    *r = func_800871CC(hi) + avg;
    *g = func_800871CC(hi) + avg;
    *b = func_800871CC(hi) + avg;
}

/* Jitters a colour with its fourth channel: each becomes the average plus func_800871CC of the
   channels' range. */
void func_800872EC(u8 *r, u8 *g, u8 *b, u8 *a) {
    s32 cr = *r;
    s32 cg = *g;
    s32 cb = *b;
    s32 ca = *a;
    s32 avg = (cr + cg + cb + ca) >> 2;
    s32 hi;
    s32 lo;

    if (cg >= cr) {
        hi = cg;
        lo = cr;
    } else {
        hi = cr;
        lo = cg;
    }
    if (hi < cb) {
        hi = cb;
    }
    if (hi < ca) {
        hi = ca;
    }
    if (cb < lo) {
        lo = cb;
    }
    if (ca < lo) {
        lo = ca;
    }
    hi -= lo;
    *r = func_800871CC(hi) + avg;
    *g = func_800871CC(hi) + avg;
    *b = func_800871CC(hi) + avg;
    *a = func_800871CC(hi) + avg;
}

/* Throws up to arg4 shards off what was hit: an actor's model, a map object's, or an area's (flag
   0x20000, with their texture words scattered): func_800564AC picks the triangles, each flies off
   (func_80087070, kind arg2) from arg1, or from where it was unless arg5, spinning at random, for
   about arg3 frames. */
void func_800873F8(s32 arg0, Sub8004DE88 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    PartTime buf[0x41];
    u8 unused[8]; /* retail keeps 8 bytes here it never touches */
    SVECTOR ang;
    SVECTOR vel;
    SVECTOR spin;
    SVECTOR rot;
    PartTime *e;
    s32 i;
    s32 area;
    Obj80085500 *obj;

    if (arg4 > 0x40) {
        arg4 = 0x40;
    }
    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (!(((Actor *)arg0)->unk32 & 1)
            && func_800564AC(((Actor *)arg0)->model, ((Actor *)arg0)->unk8.pad + 0x80, (Sub8004DE88 *)&((Actor *)arg0)->unk8,
                             (Sub8004DE88 *)&((Actor *)arg0)->unk10, arg4, (uptr)buf) != 0) {
        spawn:
            area = func_8006E6B4(-1, (void *)arg1);
            e = buf;
            i = arg4;
            while (--i != -1) {
                if (e->t != -1) {
                    vel.vx = func_80014DAC(0x32);
                    vel.vy = func_80014DAC(0x32) - 0x23;
                    vel.vz = func_80014DAC(0x32);
                    spin.vx = func_80014DAC(0x80);
                    spin.vy = func_80014DAC(0x80);
                    spin.vz = func_80014DAC(0x80);
                    ang.vx = rand() & 0xFFF;
                    ang.vy = rand() & 0xFFF;
                    ang.vz = rand() & 0xFFF;
                    if (arg5 == 0) {
                        arg1 = (void *)&e->centre;
                    }
                    obj = func_80087070(arg0, (uptr)arg1, &ang, (Blk14 *)&e->uv0, &vel, &spin, arg2, area);
                    ((EffHead *)obj)->life = func_80014DAC(arg3 >> 2) + arg3;
                }
                e++;
            }
        }
        return;
    }
    if ((MapObj *)arg0 >= (MapObj *)D_80198B08 && (MapObj *)arg0 <= &((MapObj *)D_80198B08)[0x1FF]) {
        if (func_800564AC((ModelInst *)((MapObj *)arg0)->unk10, ((MapObj *)arg0)->pos.pad + 0xA0,
                          (Sub8004DE88 *)&((MapObj *)arg0)->pos, (Sub8004DE88 *)&((MapObj *)arg0)->rot, arg4, (uptr)buf) != 0) {
            goto spawn;
        }
        return;
    }
    if ((Area *)arg0 >= (Area *)D_801D0B68 && (Area *)arg0 <= &((Area *)D_801D0B68)[D_801E8B6C - 1]
        && (((Area *)arg0)->flags & 0x20000)) {
        rot.vz = 0;
        rot.vx = 0;
        rot.vy = ((Area *)arg0)->unk16 << 10;
        if (func_800564AC(NULL, ((Area *)arg0)->tmd + 0x104, (Sub8004DE88 *)&((Area *)arg0)->unk10,
                          (Sub8004DE88 *)&rot, arg4, (uptr)buf) != 0) {
            e = buf;
            i = arg4;
            while (--i != -1) {
                if (e->t != -1) {
                    if (e->tri == 0) {
                        func_800872EC((u8 *)&e->uv0, (u8 *)&e->uv1, (u8 *)&e->uv2, (u8 *)&e->uv3);
                        func_800872EC((u8 *)&e->uv0 + 1, (u8 *)&e->uv1 + 1, (u8 *)&e->uv2 + 1, (u8 *)&e->uv3 + 1);
                    } else {
                        func_80087208((u8 *)&e->uv0, (u8 *)&e->uv1, (u8 *)&e->uv2);
                        func_80087208((u8 *)&e->uv0 + 1, (u8 *)&e->uv1 + 1, (u8 *)&e->uv2 + 1);
                    }
                }
                e++;
            }
            goto spawn;
        }
    }
}

/* Spawns an expanding blast of kind arg3 (ticked by func_80085580) with random turns, starting
   from its kind's size and colour, at arg2 (copied when arg4) or with none; D_8008EC88 if the pool is
   full. */
Obj80085394 *func_80087798(s32 arg0, Obj80083928 *arg1, s16 *arg2, s32 arg3, s32 arg4) {
    Obj80085394 *obj = func_80089ECC(1);
    BlastKind *k;

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, (uptr)arg1, -1);
    obj->unk10 = 4;
    k = (BlastKind *)&D_80090364[arg3];
    ((EObj80085580 *)obj)->unkB8 = k->unk0;
    if (k->unk0 == 0xFF) {
        ((EObj80085580 *)obj)->h.pos.pad = 1;
    }
    ((EObj80085580 *)obj)->unkBA = 0;
    ((EObj80085580 *)obj)->rot[0] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->rot[1] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->rot[2] = rand() & 0xFFF;
    ((EObj80085580 *)obj)->size[0] = ((EObj80085580 *)obj)->size[1] = ((EObj80085580 *)obj)->size[2] = k->size;
    ((EObj80085580 *)obj)->col = k->col;
    if (arg4 != 0) {
        ((EObj80085580 *)obj)->at.pos = *(Vec3s *)arg2;
        ((EObj80085580 *)obj)->unk26 = k->unk14;
        ((EObj80085580 *)obj)->unk28 = k->unk16;
    } else {
        ((EObj80085580 *)obj)->at.given = 0;
        ((EObj80085580 *)obj)->unk28 = 0;
        ((EObj80085580 *)obj)->unk26 = 0;
    }
    ((EObj80085580 *)obj)->unk20 = 0;
    ((EObj80085580 *)obj)->kind = arg3;
    ((EObj80085580 *)obj)->grow = k->grow;
    ((EObj80085580 *)obj)->unk2A = 0;
    ((EObj80085580 *)obj)->life = ((EObj80085580 *)obj)->h.life = k->life;
    obj->unk14 = func_80085580;
    return obj;
}

/* Ticks every live effect, then counts down their lives (an effect whose life reaches -1 frees its
   slot) and latches each slot's state into unkC for the next frame. */
void func_8008792C(void) {
    Elem800835A0 *p;
    s32 i;

    p = D_801AEB3C;
    i = 0x100;
    do {
        if (p->unk6 >= 0 && ((EffHead *)p)->unkC >= 0 && ((EffHead *)p)->tick != NULL) {
            ((EffHead *)p)->tick(p);
        }
        p++;
    } while (--i != 0);
    p = D_801AEB3C;
    i = 0x100;
    do {
        if (((EffHead *)p)->unkC >= 0 && p->unk6 >= 0 && ((EffHead *)p)->life != -1) {
            if (--((EffHead *)p)->life == -1) {
                p->unk6 = -1;
            }
        }
        ((EffHead *)p)->unkC = p->unk6;
        p++;
    } while (--i != 0);
}

void func_80087A24(Obj80087A24 *arg0) {
    arg0->unkBE += arg0->unk1E;
    arg0->unkB8 -= arg0->unk28;
    arg0->unkB9 -= arg0->unk29;
    arg0->unkBA -= arg0->unk2A;
}

/* Spawns a kind-6 particle (ticked by func_80087A24) turning at rate from angle, for life ticks,
   with its colour and colour step, jittered by up to jitter on each axis; D_8008EC88 if the pool
   is full. */
Obj80085394 *func_80087A68(s32 arg0, s32 arg1, s32 angle, s32 rate, s32 life, CVECTOR *col, CVECTOR *dcol,
                           s32 jitter) {
    Obj80085394 *obj = func_80089ECC(0);
    s32 half;

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, arg0, -1);
    obj->unk10 = 6;
    ((EObj80085454 *)obj)->unkBC = arg1;
    ((EObj80085454 *)obj)->angle = angle;
    ((EObj80085454 *)obj)->unkC0 = 100;
    ((EObj80085454 *)obj)->col = *col;
    if (jitter != 0) {
        half = jitter >> 1;
        ((EObj80085454 *)obj)->h.pos.vx += (rand() & jitter) - half;
        ((EObj80085454 *)obj)->h.pos.vy += (rand() & jitter) - half;
        ((EObj80085454 *)obj)->h.pos.vz += (rand() & jitter) - half;
    }
    ((EObj80085454 *)obj)->dcol = *dcol;
    ((EObj80085454 *)obj)->vel.pad = rate;
    ((EObj80085454 *)obj)->h.life = life;
    obj->unk14 = func_80087A24;
    return obj;
}

/* The falling piece's tick: on the ground (func_8006D534) or else falling and hitting a tracked
   object on the way (func_800705D8), it settles there (func_800873F8, func_800835E8) and ends with
   debris on a solid object (func_80086C9C) or sparks otherwise (func_80086854). */
void func_80087BC8(EObj80087BC8 *o) {
    SVECTOR old;
    s32 seg[6];
    s32 hit;
    Target *t;

    hit = func_8006D534(o->h.unk8, (uptr)o, (uptr)o->vel, (Sub8004DE88 *)&o->hit);
    if (hit == 0) {
        old = o->h.pos;
        o->vel[1] += 8;
        if (o->vel[1] > 500) {
            o->vel[1] = 500;
        }
        o->h.pos.vx += o->vel[0];
        o->h.pos.vy += o->vel[1];
        o->h.pos.vz += o->vel[2];
        o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
        seg[0] = old.vx;
        seg[1] = old.vy;
        seg[2] = old.vz;
        seg[3] = o->h.pos.vx;
        seg[4] = o->h.pos.vy;
        seg[5] = o->h.pos.vz;
        t = func_800705D8(seg, (Sub8004DE88 *)&o->hit, 6);
        if (t == NULL) {
            return;
        }
        if (t->obj->flags & 1) {
            o->hit.pad = 2;
        } else {
            o->hit.pad = 1;
        }
        hit = (s32)t->unk4;
    }
    func_800873F8(hit, (Sub8004DE88 *)&o->hit, o->settle & 0x3FF, (o->settle >> 10) & 0xFF, (o->settle >> 18) & 0x1F, 1);
    func_800835E8(o->h.unk8, hit, o->unk18, o->vel, (Sub8004DE88 *)&o->hit);
    if (o->hit.pad == 2) {
        func_80086C9C(0, (Sub8004DE88 *)&o->hit, 0x28, 0xC0, 0x300, 0xC, 0x30, -1, -0x18, 0x30, 0x41, NULL);
    }
    if (o->hit.pad == 1) {
        func_80086854(0, (Obj800895B0 *)&o->hit, &o->spark);
    }
    o->h.life = 0;
}

Obj80085394 *func_80087DEC(uptr arg0, Sub8004DE88 *at, uptr arg2, Vec3s *pos, s32 kind, s32 arg5, SVECTOR *rot) {
    Actor *a = (Actor *)arg0;
    SVECTOR v;
    SVECTOR d;
    SVECTOR u;
    SVECTOR r;
    PieceKind *k;
    Obj80085394 *obj;
    s32 n;

    d = a->unk10;
    d.vx = 0x100 - d.vx;
    k = &D_8008FC18[kind];
    n = k->count;
    while (--n != -1) {
        obj = func_80089ECC(1);
        if (obj == &D_8008EC88) {
            return obj;
        }
        func_80085764(obj, arg0, (uptr)at, -1);
        r = *rot;
        r.vx = 0;
        obj->unk10 = 2;
        ((EObj80087BC8 *)obj)->unkB8 = 0x11A;
        ((EObj80087BC8 *)obj)->unkBA = 0x38;
        ((EObj80087BC8 *)obj)->unkBC = 100;
        *(Vec3s *)((EObj80087BC8 *)obj)->unk18 = *pos;
        ((EObj80087BC8 *)obj)->spark = k->spark;
        ((EObj80087BC8 *)obj)->settle = k->settle;
        obj->unk14 = func_80087BC8;
        r = d;
        r.vx += rand() & 0x1FF;
        r.vy = (r.vy + (k->turn + ((k->spread >> 1) - (rand() & k->spread)))) & 0xFFF;
        func_80014774(&r, &u);
        VectorNormalSS(&u, &v);
        ((EObj80087BC8 *)obj)->vel[0] = ((v.vx * k->speed) >> 12) + ((a->unk8.vx - a->prev.vx) >> 2);
        ((EObj80087BC8 *)obj)->vel[1] = ((v.vy * k->speed) >> 12) + ((a->unk8.vy - a->prev.vy) >> 2);
        ((EObj80087BC8 *)obj)->vel[2] = ((v.vz * k->speed) >> 12) + ((a->unk8.vz - a->prev.vz) >> 2);
        ((EObj80087BC8 *)obj)->hit.pad = 0;
        obj->unk12 = k->life;
    }
    func_8004CE44(k->snd, at, 0x5A, 0);
    return obj;
}

/* (fork) The tick of a projectile fired by kind (func_8008840C): in flight it moves by vel until it
   hits the ground (func_8006D534), and once its countdown (vel.pad) is past the point it was fired
   at (unkB8) moves with it; kind 0x22 trails a light (func_80056B54). In its last tick a clear way
   to unk26 bursts it there at once; otherwise a hit is settled (func_800873F8, func_800835E8) and it
   bursts by unk26.pad (2: debris sized by its spark spec; 1: a blast for kind 0x22, else sparks),
   is put at unk26 and settled on its target unk38. */
void func_800880BC(EObj800880BC *o) {
    SVECTOR d;
    ShotRec t;
    s32 g;
    s32 n;

    if (o->h.life == 0) {
        if (o->unk26.pad == 0) {
            goto move;
        }
        d.vx = o->unk26.vx - o->h.pos.vx;
        d.vy = o->unk26.vy - o->h.pos.vy;
        d.vz = o->unk26.vz - o->h.pos.vz;
        if (func_8006D534(o->h.unk8, (uptr)o, (uptr)&d, (Sub8004DE88 *)&o->unk26) == 0) {
        burst:
            if (o->unk26.pad == 0) {
                goto move;
            }
            if (o->unk26.pad == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80086C9C(0, (Sub8004DE88 *)&o->unk26, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk26.pad == 1) {
                if (o->unkC4 == 0x22) {
                    t = *(ShotRec *)&o->pos;
                    t.unk2 >>= 3;
                    t.unk4 >>= 2;
                    func_80087798(0, (Obj80083928 *)&o->unk26, (s16 *)&t, 0xB, 1);
                } else {
                    func_80086854(0, (Obj800895B0 *)&o->unk26, &o->unk30);
                }
            }
            o->h.pos = o->unk26;
            o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
            func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_800835E8(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk26);
            goto move;
        }
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->vel, (Sub8004DE88 *)&o->unk26);
    if (g != 0) {
        func_800873F8(g, (Sub8004DE88 *)&o->unk26, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk26);
        goto burst;
    }
move:
    if (o->vel.pad-- < 0) {
        o->unkB8.vx += o->vel.vx;
        o->unkB8.vy += o->vel.vy;
        o->unkB8.vz += o->vel.vz;
    }
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    if (o->unkC4 == 0x22) {
        func_80056B54(0, (Obj80085580 *)o, 0, 0x258, 0xFFFF, (u8 *)D_8008FB48, 500);
    }
}

/* (fork) Fires a projectile of kind `kind` (D_8008FB58[], ticked by func_800880BC) from pos along
   dir (normalised, jittered by its kind's spread, times its speed >> 12) at the point at, with its
   kind's sound (func_8004CE44); D_8008EC88 if the pool is full. */
Obj80085394 *func_8008840C(s32 arg0, Sub8004DE88 *at, SVECTOR *dir, Vec3s *pos, s32 arg4, s32 kind) {
    Obj80085394 *obj = func_80089ECC(1);
    BoltKind *k;
    SVECTOR v;

    if (obj != &D_8008EC88) {
        func_80085764(obj, arg0, (uptr)at, -1);
        ((EObj800880BC *)obj)->pos = *pos;
        k = &D_8008FB58[kind];
        ((EObj800880BC *)obj)->unk30 = k->unk10;
        ((EObj800880BC *)obj)->unk34 = k->unk14;
        obj->unk14 = func_800880BC;
        obj->unk10 = 1;
        ((EObj800880BC *)obj)->unkB8 = *(SVECTOR *)at;
        ((EObj800880BC *)obj)->col = k->col;
        ((EObj800880BC *)obj)->unkC4 = k->unk6;
        ((EObj800880BC *)obj)->unkC6 = k->unk4;
        VectorNormalSS(dir, &v);
        if (k->spread != 0) {
            v.vx += (rand() & k->spread) - (k->spread >> 1);
            v.vy += (rand() & k->spread) - (k->spread >> 1);
            v.vz += (rand() & k->spread) - (k->spread >> 1);
        }
        ((EObj800880BC *)obj)->vel.vx = (v.vx * k->speed) >> 12;
        ((EObj800880BC *)obj)->vel.vy = (v.vy * k->speed) >> 12;
        ((EObj800880BC *)obj)->vel.vz = (v.vz * k->speed) >> 12;
        ((EObj800880BC *)obj)->unk26.pad = 0;
        ((EObj800880BC *)obj)->unk38 = func_80085AFC(obj, &((EObj800880BC *)obj)->vel, &v, k->unk8, arg4,
                                                     &((EObj800880BC *)obj)->unk26);
        ((EObj800880BC *)obj)->vel.pad = 2;
        func_8004CE44(k->snd, at, 0x7F, 0);
    }
    return obj;
}

/* (fork) The tick of a volley's shot (func_800889B4), as func_800880BC is for its own: in its last
   tick a clear way to unk28 bursts it at once; a hit is settled and it bursts by unk2E (2: debris
   sized by its spark spec; 1: a spark, or its kind's n of them within its spread), is put at unk28
   and settled on its target unk38, and ends. Each tick it moves by vel, with its kind's effect when
   it has one, and its kind may count unkB8 up and turn unkBA. */
void func_80088664(EObj80088664 *o) {
    VolleyKind *k = &D_8008FC48[o->kind];
    SVECTOR d;
    s32 g;
    s32 n;

    if (o->h.life == 0) {
        if (o->unk2E == 0) {
            goto move;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        if (func_8006D534(o->h.unk8, (uptr)o, (uptr)&d, (Sub8004DE88 *)&o->unk28) == 0) {
        burst:
            if (o->unk2E == 0) {
                goto move;
            }
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80086C9C(0, (Sub8004DE88 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk2E == 1) {
                if (k->n == 1) {
                    func_80086854(0, (Obj800895B0 *)&o->unk28, &o->unk30);
                } else {
                    func_800869F0(0, (SVECTOR *)&o->unk28, k->nspread, k->n, &o->unk30);
                }
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
            func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_800835E8(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
            o->h.life = 0;
            goto move;
        }
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->vel, (Sub8004DE88 *)&o->unk28);
    if (g != 0) {
        func_800873F8(g, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        goto burst;
    }
move:
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    if (k->fx != 0) {
        func_80085948(0, (s32)o, D_8008FEC8[k->fxRow][0], D_8008FEC8[k->fxRow][1], 100, o->h.area, &k->col)
            ->unk12 = 0;
    }
    if (k->unk10 != 0) {
        o->unkB8++;
    }
    if (k->unk12 != 0) {
        o->unkBA += k->unk12;
    }
}

/* (fork) Fires a volley of kind `kind` (D_8008FC48[]: its count of shots at once, ticked by
   func_80088664) from pos along dir: each shot normalised, jittered by its kind's spread and times
   its speed >> 12, living range / speed ticks, with an effect of its kind's size and colour
   (func_80085948) when its kind has one; then its kind's sound. D_8008EC88 if the pool runs out (it
   falls off the end otherwise, as func_8008915C does). */
Obj80085394 *func_800889B4(s32 arg0, Sub8004DE88 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind) {
    VolleyKind *k = &D_8008FC48[kind];
#ifdef AC_NATIVE
    Obj80085394 *obj = NULL;
#else
    Obj80085394 *obj;
#endif
    SVECTOR v;
    s32 i;

    for (i = 0; i < (s32)k->count; i++) {
        obj = func_80089ECC(1);
        if (obj == &D_8008EC88) {
            return obj;
        }
        func_80085764(obj, arg0, (uptr)arg1, -1);
        ((EObj80088664 *)obj)->kind = kind;
        ((EObj80088664 *)obj)->pos = *pos;
        ((EObj80088664 *)obj)->unk30 = k->unk20;
        ((EObj80088664 *)obj)->unk34 = k->unk24;
        ((EObj80088664 *)obj)->vel.pad = range / k->speed;
        obj->unk14 = func_80088664;
        obj->unk10 = 2;
        ((EObj80088664 *)obj)->unkB8 = k->unk6;
        ((EObj80088664 *)obj)->unkBA = k->unk4;
        ((EObj80088664 *)obj)->unkBC = 100;
        VectorNormalSS(dir, &v);
        if (k->spread > 0) {
            v.vx += (rand() & k->spread) - (k->spread >> 1);
            v.vy += (rand() & k->spread) - (k->spread >> 1);
            v.vz += (rand() & k->spread) - (k->spread >> 1);
        }
        ((EObj80088664 *)obj)->vel.vx = (v.vx * k->speed) >> 12;
        ((EObj80088664 *)obj)->vel.vy = (v.vy * k->speed) >> 12;
        ((EObj80088664 *)obj)->vel.vz = (v.vz * k->speed) >> 12;
        ((EObj80088664 *)obj)->unk2E = 0;
        ((EObj80088664 *)obj)->unk38 = func_80085AFC(obj, &((EObj80088664 *)obj)->vel, &v, k->unk8, range,
                                                     (SVECTOR *)&((EObj80088664 *)obj)->unk28);
        if (k->fx != 0) {
            func_80085948(0, (s32)obj, D_8008FEC8[k->fxRow][0], D_8008FEC8[k->fxRow][1], 100,
                          ((EObj80088664 *)obj)->h.area, &k->col)->unk12 = 0;
        }
    }
    func_8004CE44(k->snd, arg1, 100, 0);
#ifdef AC_NATIVE
    return obj;
#endif
}

/* The missile's tick (func_8008915C), as func_80088664 ticks a volley's shot: kinds below 6
   blink, 6 and 7 fade. A hit is settled and bursts by the hit's kind (debris, or a blast or a
   flash, a spray of sparks for kind 6, and the kind's burst of shots); then it moves, with its
   kind's light and a trail. */
void func_80088C80(EObj80088C80 *o) {
    s32 kind = o->kind;
    MissileKind *k = &D_8008FEE8[kind];
    SVECTOR d;
    CVECTOR c0;
    CVECTOR c1;
    ShotRec t;
    SVECTOR v;
    s32 g;
    s32 n;
    s32 m;
    s32 i;
    s32 fx;

    if (kind < 6) {
        o->blink = o->blink == 0;
    }
    if (kind == 6) {
        o->col.r -= 4;
        o->col.g -= 4;
        o->col.b -= 4;
    }
    if (kind == 7) {
        o->col.r -= 12;
        o->col.g -= 12;
        o->col.b -= 12;
    }
    if (o->h.life == 0) {
        if (o->unk2E == 0) {
            goto move;
        }
        d.vx = o->unk28.x - o->h.pos.vx;
        d.vy = o->unk28.y - o->h.pos.vy;
        d.vz = o->unk28.z - o->h.pos.vz;
        if (func_8006D534(o->h.unk8, (uptr)o, (uptr)&d, (Sub8004DE88 *)&o->unk28) == 0) {
        burst:
            if (o->unk2E == 0) {
                goto move;
            }
            if (o->unk2E == 2) {
                n = ((u32)o->unk30 >> 17) & 0x3FF;
                func_80086C9C(0, (Sub8004DE88 *)&o->unk28, 0x28, n, n << 2, n >> 4, n >> 2, -n >> 8, -n >> 3,
                              n >> 2, 0x41, NULL);
            }
            if (o->unk2E == 1) {
                if (k->blast != 0) {
                    m = 5;
                    t = *(ShotRec *)&o->pos;
                    if (kind == 6) {
                        m = 0x11;
                    }
                    t.unk2 >>= 3;
                    t.unk4 >>= 2;
                    func_80087798(0, (Obj80083928 *)&o->unk28, (s16 *)&t, m, 1);
                } else if (k->flash != 0) {
                    func_8008589C(0, (Obj80085580 *)&o->unk28, 0x23, k->flash << 6, 0, o->h.area)->unk12 =
                        (((u32)o->unk30 >> 5) & 0x1F) - 2;
                }
                if (kind == 6) {
                    i = 15;
                    do {
                        v.vx = ((rand() << 6) >> 15) - 0x20;
                        v.vy = ((rand() * 40) >> 15) - 0x28;
                        v.vz = ((rand() << 6) >> 15) - 0x20;
                        func_80089DE4((uptr)&o->unk28, &v);
                    } while (--i != -1);
                }
                func_800869F0(0, (SVECTOR *)&o->unk28, k->nspread, k->n, &o->unk30);
            }
            o->h.pos = *(SVECTOR *)&o->unk28;
            o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
            func_800873F8(o->unk38, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                          ((u32)o->unk34 >> 18) & 0x1F, 1);
            func_800835E8(o->h.unk8, o->unk38, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
            o->h.life = 0;
            goto move;
        }
    }
    g = func_8006D534(o->h.unk8, (uptr)o, (uptr)&o->vel, (Sub8004DE88 *)&o->unk28);
    if (g != 0) {
        func_800873F8(g, (Sub8004DE88 *)&o->unk28, o->unk34 & 0x3FF, ((u32)o->unk34 >> 10) & 0xFF,
                      ((u32)o->unk34 >> 18) & 0x1F, 1);
        func_800835E8(o->h.unk8, g, &o->pos.x, &o->vel.vx, (Sub8004DE88 *)&o->unk28);
        goto burst;
    }
move:
    o->h.pos.vx += o->vel.vx;
    o->h.pos.vy += o->vel.vy;
    o->h.pos.vz += o->vel.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    if (k->light != 0) {
        func_80056B54(0, (void *)o, 0, o->h.area, 0xFFFF, k->lcol, k->light);
    }
    fx = kind == 6 ? 0x127 : 0x125;
    c0.r = c0.g = c0.b = 0x48;
    c1.r = c1.g = c1.b = 8;
    func_80087A68((s32)o, fx, k->angle, k->rate, k->life, &c0, &c1, k->jitter);
}

/* Fires a missile of kind `kind` (D_8008FEE8[]; ticked by func_80088C80) from pos along dir at its
   kind's speed, living range / speed ticks, with its kind's sound; kinds 6 and up are drawn as a grey
   cube of their size. D_8008EC88 if the pool is full (it falls off the end otherwise, as
   func_80089484 does). */
Obj80085394 *func_8008915C(s32 arg0, Sub8004DE88 *arg1, SVECTOR *dir, Vec3s *pos, s32 range, s32 kind,
                           s32 arg6, SVECTOR *arg7) {
    MissileKind *k = &D_8008FEE8[kind];
    Obj80085394 *obj = func_80089ECC(1);
    SVECTOR v;
    SVECTOR size;

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, arg0, (uptr)arg1, -1);
    if (kind < 6) {
        func_800857EC((EObj800857EC *)obj, k->unk6, 0, arg7);
        ((EObj80088C80 *)obj)->blink = rand() & 1;
    } else {
        CVECTOR col = {0x80, 0x80, 0x80};

        size.vx = size.vy = size.vz = k->size;
        func_8008582C((EObj8008582C *)obj, k->unk6, arg7, &size, &col);
        ((EObj80088C80 *)obj)->h.unk11 = 1;
    }
    ((EObj80088C80 *)obj)->kind = kind;
    ((EObj80088C80 *)obj)->pos = *pos;
    ((EObj80088C80 *)obj)->vel.pad = range / k->speed;
    obj->unk14 = func_80088C80;
    ((EObj80088C80 *)obj)->unk30 = k->unk1C;
    ((EObj80088C80 *)obj)->unk34 = k->unk20;
    VectorNormalSS(dir, &v);
    ((EObj80088C80 *)obj)->vel.vx = (v.vx * k->speed) >> 12;
    ((EObj80088C80 *)obj)->vel.vy = (v.vy * k->speed) >> 12;
    ((EObj80088C80 *)obj)->vel.vz = (v.vz * k->speed) >> 12;
    ((EObj80088C80 *)obj)->unk2E = 0;
    ((EObj80088C80 *)obj)->unk38 = func_80085AFC(obj, &((EObj80088C80 *)obj)->vel, &v, 0, range,
                                                 (SVECTOR *)&((EObj80088C80 *)obj)->unk28);
    func_8004CE44(k->snd, arg1, 100, 0);
#ifdef AC_NATIVE
    return obj;
#endif
}

/* The puff's tick (func_80089484): it lives unk24.pad ticks, drifts by unk24 (rising at random),
   grows (unkBC, unkBE by unk1A, unk1C) and fades by unk1E. */
void func_8008938C(EObj80085948 *o) {
    if (--o->unk24.pad == 0) {
        o->h.life = 0;
    }
    o->h.pos.vx += o->unk24.vx;
    o->h.pos.vy += o->unk24.vy - ((rand() * 48) >> 15);
    o->h.pos.vz += o->unk24.vz;
    o->h.area = func_8006E6B4(o->h.area, (Obj800895B0 *)o);
    o->unkBC += o->unk1A;
    o->unkBE += o->unk1C;
    if (o->unk1E != 0) {
        o->col.r -= o->unk1E;
        o->col.g -= o->unk1E;
        o->col.b -= o->unk1E;
    }
}

/* Spawns a grey kind-6 puff at arg0 with vector arg1 (ticked by func_8008938C, which keeps the
   arguments to spawn again); when the pool is full the dummy is returned, else nothing. */
Obj80085394 *func_80089484(Obj800895B0 *arg0, s16 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    CVECTOR col = { 0x80, 0x80, 0x80, 0 };
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, (uptr)arg0, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBE = arg3 * 3;
    ((EObj80085948 *)obj)->unkBC = arg4;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = col;
    ((EObj80085948 *)obj)->unk24 = *(SVECTOR *)arg1;
    ((EObj80085948 *)obj)->unk24.pad = 12;
    ((EObj80085948 *)obj)->unk1A = arg2;
    ((EObj80085948 *)obj)->unk1C = arg3;
    ((EObj80085948 *)obj)->unk1E = arg5;
    obj->unk14 = func_8008938C;
#ifdef AC_NATIVE
    return obj;
#endif
}

void func_800895B0(Obj800895B0 *arg0) {
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
    func_80089484(arg0, arg0->unk24, arg0->unk1A, arg0->unk1C, arg0->unk1E, arg0->unk20);
}

/* Spawns a repeating puff source at pos (ticked by func_800895B0, which runs func_80089484 with
   the kept arguments); kinds 1 and 3 set those up and play sound 0x34. */
Obj80085394 *func_80089628(s32 pos, SVECTOR *v, s32 pad, s32 kind) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj != &D_8008EC88) {
        func_80085764(obj, 0, pos, -1);
        ((EffHead *)obj)->pos.pad = 1;
        ((EObj80085948 *)obj)->unk24 = *v;
        obj->unk14 = func_800895B0;
        ((EObj80085948 *)obj)->unk24.pad = pad;
        switch (kind) {
        case 1:
            ((EObj80085948 *)obj)->unk1C = 20;
            ((EObj80085948 *)obj)->unk1A = 1;
            ((EObj80085948 *)obj)->unk1E = 8;
            ((EObj80085948 *)obj)->unk20 = 0;
            func_8004CE44(0x34, (void *)pos, 0x78, 0);
            break;
        case 3:
            ((EObj80085948 *)obj)->unk1C = 14;
            ((EObj80085948 *)obj)->unk1E = 0x126;
            ((EObj80085948 *)obj)->unk1A = 0;
            ((EObj80085948 *)obj)->unk20 = 10;
            func_8004CE44(0x34, (void *)pos, 0x50, 0);
            break;
        }
    }
    return obj;
}

void func_80089758(Obj800895B0 *arg0) {
    s32 hit;
    u32 flags;
    u32 flags2;
    s16 *vel;
    Sub8004DE88 *pos;

    if (arg0->unk12 < 2) {
        arg0->unk12 = 0;
        return;
    }
    vel = &arg0->unk1E;
    pos = (Sub8004DE88 *)&arg0->unk24[1];
    hit = func_8006D534(arg0->unk8, (uptr)arg0, (uptr)vel, pos);
    if (hit != 0) {
        flags = arg0->unk34;
        func_800873F8(hit, pos, flags & 0x3FF, (flags >> 10) & 0xFF, (flags >> 18) & 0x1F, 1);
        func_800835E8(arg0->unk8, hit, &arg0->unk18, vel, pos);
        flags2 = arg0->unk34;
        func_800873F8(arg0->unk38, pos, flags2 & 0x3FF, (flags2 >> 10) & 0xFF, (flags2 >> 18) & 0x1F, 1);
        func_80086854(0, arg0, &arg0->unk30);
        arg0->unk12 = 0;
        return;
    }
    arg0->unk0[0] += arg0->unk1E;
    arg0->unk0[1] += arg0->unk20;
    arg0->unk0[2] += arg0->unk22;
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
}

/* Spawns a flying effect (ticked by func_80089758; it may take a stealable slot); one in 16 is
   large (rand() >> 10 is 30 or 31) and also sounds. */
Obj80085394 *func_800898A4(Vec3s *p, s32 *a, s32 *b, uptr pos, SVECTOR *v, SVECTOR *w, s32 life) {
    Obj80085394 *obj = func_80089ECC(1);
    s32 big;

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, pos, -1);
    big = (rand() >> 10) >= 30;
    func_800857EC((void *)obj, big + 0x39, 0, w);
    if (big) {
        func_8004CE44(0x33, (void *)pos, 0x5A, 0x12C);
    }
    ((EObj800898A4 *)obj)->unk18 = *p;
    ((EObj800898A4 *)obj)->unk30 = *a;
    ((EObj800898A4 *)obj)->unk34 = *b;
    ((EObj800898A4 *)obj)->unk1E = *v;
    ((EffHead *)obj)->life = life;
    obj->unk14 = func_80089758;
    return obj;
}

void func_800899E8(Obj800895B0 *arg0) {
    arg0->unk0[0] += arg0->unk24[0];
    arg0->unk0[1] += arg0->unk24[1];
    arg0->unk0[2] += arg0->unk24[2];
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
    arg0->unkB8.unk0 = ((0xC0 - arg0->unk2A) & 3) + 0x11C;
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

/* Spawns a kind-2 effect at pos with vector v (ticked by func_800899E8); D_8008EC88 if the pool
   is full. */
Obj80085394 *func_80089A80(s32 pos, SVECTOR *v) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, pos, -1);
    obj->unk10 = 2;
    obj->unkB8 = 0x11C;
    obj->unkBA = 0x100;
    obj->unkBC = 100;
    obj->unk14 = func_800899E8;
    ((EObj80089A80 *)obj)->unk24 = *v;
    ((EObj80089A80 *)obj)->unk24.pad = 4;
    return obj;
}

void func_80089B44(Obj800895B0 *arg0) {
    if (arg0->unk2A < 15) {
        arg0->unkB8.unk0_u8[0] -= 8;
        arg0->unkB8.unk0_u8[1] -= 8;
        arg0->unkB8.unk0_u8[2] -= 8;
    } else if (arg0->unkB8.unk0_u8[0] < 0x70) {
        arg0->unkB8.unk0_u8[0] += 8;
        arg0->unkB8.unk0_u8[1] += 8;
        arg0->unkB8.unk0_u8[2] += 8;
    }
    arg0->unk0[0] += arg0->unk24[0];
    arg0->unk0[1] += arg0->unk24[1];
    arg0->unk0[2] += arg0->unk24[2];
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

/* Spawns a kind-6 effect at pos with vector v (its pad from arg2), black, ticked by func_80089B44;
   D_8008EC88 if the pool is full. */
Obj80085394 *func_80089C30(s32 pos, SVECTOR *v, s32 pad) {
    Obj80085394 *obj = func_80089ECC(0);
    CVECTOR col = { 0, 0, 0, 0 };

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, pos, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = (rand() & 1) + 0x118;
    ((EObj80085948 *)obj)->unkBE = 0xB00;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = col;
    obj->unk14 = func_80089B44;
    ((EObj80085948 *)obj)->unk24 = *v;
    ((EObj80085948 *)obj)->unk24.pad = pad;
    return obj;
}

void func_80089D34(Obj800895B0 *arg0) {
    arg0->unk0[0] += arg0->unk24[0];
    arg0->unk0[1] += arg0->unk24[1];
    arg0->unk0[2] += arg0->unk24[2];
    arg0->unkE = func_8006E6B4(arg0->unkE, arg0);
    arg0->unkBE += 2;
    arg0->unkB8.unk0_u8[0] -= 2;
    arg0->unkB8.unk0_u8[1] -= 4;
    arg0->unkB8.unk0_u8[2] -= 4;
    if (--arg0->unk2A == 0) {
        arg0->unk12 = 0;
    }
}

/* Spawns a kind-6 effect at pos with vector v and the D_80090798 colour (ticked by func_80089D34);
   D_8008EC88 if the pool is full. */
Obj80085394 *func_80089DE4(uptr pos, SVECTOR *v) {
    Obj80085394 *obj = func_80089ECC(0);

    if (obj == &D_8008EC88) {
        return obj;
    }
    func_80085764(obj, 0, pos, -1);
    obj->unk10 = 6;
    ((EObj80085948 *)obj)->unkBC = 0x11B;
    ((EObj80085948 *)obj)->unkBE = 0x50;
    ((EObj80085948 *)obj)->unkC0 = 100;
    ((EObj80085948 *)obj)->col = D_80090798;
    ((EffHead *)obj)->unk11 = 1;
    obj->unk14 = func_80089D34;
    ((EObj80085948 *)obj)->unk24 = *v;
    ((EObj80085948 *)obj)->unk24.pad = 20;
    return obj;
}

/* Takes a free effect from the pool; with arg0 == 1 and none free, one running a stealable tick
   (func_80085510, func_80085454, func_8008938C, func_80089B44). D_8008EC88 when none. */
Obj80085394 *func_80089ECC(s32 arg0) {
    Elem800835A0 *p;
    s32 i;

    p = D_801AEB3C;
    i = 0x100;
    do {
        if (p->unk6 == -1) {
            return (Obj80085394 *)p;
        }
        p++;
    } while (--i != 0);
    if (arg0 == 1) {
        p = D_801AEB3C;
        i = 0x100;
        do {
            void (*t)() = ((EffHead *)p)->tick;

            if (t == func_80085510 || t == func_80085454 || t == func_8008938C || t == func_80089B44) {
                return (Obj80085394 *)p;
            }
            p++;
        } while (--i != 0);
    }
    return &D_8008EC88;
}

/* Sends an actor a message with one extra argument through its handler (arg0 must be an actor). */
void func_80089F7C(Obj8007618C *arg0, s32 arg1, ...) {
#ifdef AC_NATIVE
    va_list ap;
    uptr a2;

    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (arg0->unk54 != NULL) {
            va_start(ap, arg1);
            a2 = va_arg(ap, uptr);
            va_end(ap);
            ((void (*)(Obj8007618C *, s32, uptr))arg0->unk54)(arg0, arg1, a2);
        }
    }
#else
    s32 *ap = &arg1;

    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (arg0->unk54 != NULL) {
            ((void (*)())arg0->unk54)(arg0, arg1, ap[1]);
        }
    }
#endif
}

/* Sends an actor a message with two extra arguments through its handler (arg0 must be an actor). */
void func_80089FE0(Obj8007618C *arg0, s32 arg1, ...) {
#ifdef AC_NATIVE
    va_list ap;
    uptr a2, a3;

    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (arg0->unk54 != NULL) {
            va_start(ap, arg1);
            a2 = va_arg(ap, uptr);
            a3 = va_arg(ap, uptr);
            va_end(ap);
            ((void (*)(Obj8007618C *, s32, uptr, uptr))arg0->unk54)(arg0, arg1, a2, a3);
        }
    }
#else
    s32 *ap = &arg1;

    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (arg0->unk54 != NULL) {
            ((void (*)())arg0->unk54)(arg0, arg1, ap[1], ap[2]);
        }
    }
#endif
}

void func_8008A048(s32 arg0) {
    if (D_8019F528 == 0 && arg0 != 0) {
        func_800529F0(0, 0, arg0);
    }
}

void func_8008A080(s32 arg0) {
    if (arg0 != 0) {
        D_80031A94[arg0]++;
    }
}

/* A mission event's command: hides or runs areas, the messages, the music and the end, by cmd. Returns 1, or what
   the mission's handler returns. */
s32 func_8008A0B0(u8 cmd, u8 a, u16 b, u8 c, u8 d) {
    s32 k;
    s32 w;
    Area *e;
    Sub80073104 *t;

    switch (cmd) {
    case 1:
        func_8008A048(c);
        while (a--) {
            ((u8 *)D_801D0B68[b].unk38)[6] = 0;
            b++;
        }
        break;
    case 2:
        func_8008C2FC(a);
        return 1;
    case 3:
        func_8008A048(a);
        return 1;
    case 4:
        k = 0x100;
        func_8008A048(a);
        switch (d) {
        case 1:
            k = 0x200;
            break;
        case 2:
            k = 0x80;
            break;
        }
        w = b * 0x16;
        func_8008A778(w, k, c);
        D_8019F52C = w;
        return 1;
    case 5:
        if (D_8019F528 == 0) {
            func_8008A048(a);
            func_8008A080(b);
            func_8004C318(0x80);
        }
        return 1;
    case 6:
        if (D_8019F528 == 0) {
            func_8008A048(a);
            func_8008A080(b);
            func_8004C318(0x100);
        }
        return 1;
    case 7:
        func_8008A048(a);
        func_8008A080(b);
        return 1;
    case 8:
        if (func_80052A2C(0x63) == 1) {
            func_8004C318(0x100);
        }
        return 1;
    case 9:
        return ((s32 (* __ptr32 *)())D_8019F51C)[2](b);
    case 10:
        func_8008A048(c);
        while (a--) {
            e = &((Area *)D_801D0B68)[b];
            t = e->ops;
            if (t != NULL && t->unk4 != NULL) {
                t->unk4(e, d + 0x8200, 0);
            }
            b++;
        }
        break;
    }
    return 1;
}

/* Resets the mission clock (D_801D0B40 = now, D_801D0B42 = 1200 frames) and closes the task heap. */
void func_8008A344(void) {
    void * __ptr32 *pp = &D_801E8B68;
    u32 top;

    D_801D0B40 = func_80073904();
    D_801D0B42 = 1200;
    D_801D0B50 = 0xFF;
    top = (u32)*pp;
    *pp = NULL;
    D_80048614 = 0;
    D_801D0B58 = (top + 3) & ~3;
}

void func_8008A3B0(Obj8007618C *arg0, s32 arg1) {
    Elem800730DC *elem;

    if ((s32 *)arg0 >= D_801A26B8 && (s32 *)arg0 <= &D_801A26B8[0x564]) {
        if (arg0->unk54 != NULL) {
            ((void (*)())arg0->unk54)(arg0, arg1);
        }
    } else {
        elem = (Elem800730DC *)arg0;
        if (elem >= D_801D0B68 && elem <= &D_801D0B68[D_801E8B6C - 1]) {
            if (elem->unk2C != NULL && elem->unk2C->unk4 != NULL) {
                elem->unk2C->unk4(elem, arg1, 0);
            }
        }
    }
}

/* Offers each tracked object to its area's handler (ops->offer(area, arg0, t)); after one takes an
   object, the rest of that area's run is skipped. Kinds 2 and 3 are offered only when they face dir
   (turned by the area's quarter turns) within 30 degrees. Returns the handlers' results OR-ed. */
s32 func_8008A464(s32 arg0, SVECTOR *dir) {
    s32 any = 0;
    Target *t = D_801E8B74;
    Area *last = NULL;
    Area *a;
    TargetFace *o;
    SVECTOR v;
    s32 took;

    for (; t->obj != NULL; t++) {
        a = t->unk4;
        if (a != last) {
            took = 0;
        }
        if (took == 0) {
            o = (TargetFace *)t->obj;
            if ((o->kind & 7) == 2 || (o->kind & 7) == 3) {
                func_8001380C(dir, &v, -a->unk16 & 3);
                if (o->nx * v.vx + o->nz * v.vz <= 0xDDAFFF) {
                    continue;
                }
            }
            if (a->ops != NULL && ((AreaOps *)a->ops)->offer != NULL) {
                took = ((AreaOps *)a->ops)->offer(a, arg0, t);
            } else {
                took = 0;
            }
            any |= took;
            last = a;
        }
    }
    return any;
}

/* Tries to hit what is in front of a point (the blade's reach): a unit, else a map object, else whatever a ray
   along the heading meets. Returns the handler's result. */
s32 func_8008A5CC(SVECTOR *pos, SVECTOR *rot) {
    SVECTOR v;
    SVECTOR dir;
    SVECTOR hit;
    SVECTOR d2;
    Actor *a;
    MapObj *o;
    Sub80073104 *t;

    func_80014728(rot->vy, &dir);
    v.vx = pos->vx + ((dir.vx * 125) >> 11);
    v.vz = pos->vz + ((dir.vz * 125) >> 11);
    v.vy = pos->vy;
    a = (Actor *)func_80074620((Elem80074728 *)D_801A26B8, (uptr)&v, 0xC8, 0x23F, 0);
    if (a != NULL) {
        if (a->unk54 != NULL) {
            return ((s32 (*)())a->unk54)(a, 0x8100);
        }
        return 0;
    }
    o = (MapObj *)func_800733D8(NULL, (uptr)&v, 0xC8, 0x23F, 0);
    if (o != NULL) {
        t = (Sub80073104 *)o->unk14;
        if (t != NULL && t->unk4 != NULL) {
            return ((s32 (*)())t->unk4)(o, 0, 0, 0, 0);
        }
        return 0;
    }
    d2 = dir;
    dir.vx >>= 5;
    dir.vz >>= 5;
    func_80071014(&v, 0xC8, 0x23F, &dir, &hit, -1, 7);
    return func_8008A464(0x8100, &d2);
}

void func_8008A778(s16 arg0, s16 arg1, s8 arg2) {
    D_8019F52C = arg0;
    D_801D0B46 = arg1;
    D_801D0B44 = arg2;
}

void func_8008A798(s32 arg0) {
    s8 v;

    if (arg0 < 0x15) {
        if (arg0 == 0x14) {
            D_801AC8A3 = 0;
            return;
        }
        D_801AC8A3 = 2;
        v = (((0x14 - arg0) << 8) - 0xA) / 20;
        D_801AC8A2 = v;
        D_801AC8A1 = v;
        D_801AC8A0 = v;
    }
}

/* The opening count: holds input (0x2400) and clears the target until frame 0x24, then lets go; cues
   the first message on frame 0 and sound 0x23 on frame 0x16. */
void func_8008A80C(void) {
    s32 n = D_8009079C;

    if (n >= 0x25) {
        return;
    }
    if (n == 0x24) {
        s32 *f = &D_8019F524;

        D_8019F52A = 0;
        D_801AC80C = 1;
        *f &= ~0x2400;
    } else {
        s32 *f = &D_8019F524;

        D_801987FC = 0;
        D_801987FE = 0;
        D_801AC80C = 0;
        D_8019F52A = 0xFFFF;
        *f |= 0x2400;
        if (n == 0) {
            func_800529F0(0, 0, 0x65);
        }
        if (D_8009079C == 0x16) {
            func_8004D178(0x23, 0, 0x50, 0x50, 0);
        }
    }
    D_8009079C++;
}

/* The mission clock's last minute: below a minute the clock runs with flag 0x1000 and cues sounds at
   20 and 5; at a minute it clears the flag and starts the track, or takes another tick while it can't. */
void func_8008A8F8(void) {
    u16 *t = &D_8019F52A;

    if (*t == 0x3C) {
        D_8019F524 &= ~0x1000;
        if (D_80039C5D != 0xFF && func_80052338() != 0) {
            func_8004DB18(D_80039C5D);
        } else {
            u16 *q = &D_8019F52A;

            (*q)--;
        }
    } else {
        D_8019F524 |= 0x1000;
        if (*t == 0x14) {
            func_8004D178(0x26, 0, 0x50, 0x50, 0);
        }
        if (*t == 5) {
            func_8004D178(0x27, 0, 0x64, 0x64, 0);
        }
    }
}

void func_8008A9FC(void) {
    u8 full;
    s8 level;

    if (D_8019F528 < 0x16) {
        D_801AC8A3 = 2;
        if (D_8019F528 < 3) {
            full = 0xFF;
            D_801AC8A2 = full;
            D_801AC8A1 = full;
            D_801AC8A0 = full;
            return;
        }
        level = ((0x16 - D_8019F528) << 8) / 20;
        D_801AC8A2 = level;
        D_801AC8A1 = level;
        D_801AC8A0 = level;
    }
}

/* Ends the mission's camera: flag 0x10000 off, input held (0x400), the look turned back to centre;
   state 0x18 moves on once the drive is idle. */
/* Ends the mission's camera: flag 0x10000 off, input held (0x400), the look turned back to centre;
   state 0x18 moves on once the drive is idle. */
void func_8008AA90(void) {
    u32 m = ~0x10000;
    u32 *a = &D_800411F4;
    u32 *b = (u32 *)&D_8019F524;
    s16 r;

    D_801AC80C = 0;
    *a &= m;
    *b |= 0x400;
    r = func_800132CC((s16)D_800411C0, 0, 8);
    D_800411C0 = r;
    if (r > 0x800) {
        D_800411C0 = r - 0x1000;
    }
    D_800411C2 = 0;
    if (D_8019F528 == 0x18 && func_80052338() == 0) {
        D_8019F528++;
    }
    func_8008A9FC();
}

/* One frame of the current handler, then the timers that follow it. */
void func_8008AB68(void) {
    (*(void (* __ptr32 *)())D_8019F51C)();
    if (D_8019F52A < 0x3D) {
        func_8008A8F8();
    }
    if (D_8019F528 != 0) {
        func_8008AA90();
    }
}

void func_8008ABD4(s8 arg0) {
    D_80090922 = arg0;
    D_80090921 = arg0;
    D_80090920 = arg0;
}

/* Draws the two halves of the full-screen picture. */
void func_8008ABF4(void) {
    Vec2s pos[2] = {{0, 0}, {0xFF, 0}};
    struct {
        u16 clut;
        u16 tpage;
        u8 u;
        u8 v;
        u8 w;
        u8 h;
        u8 rgb[4];
    } tex[2] = {{0x7800, 0x85, 0, 0, 0xFF, 0xF0}, {0x7800, 0x87, 0, 0, 0x40, 0xF0}};

    func_80060B54(&pos[0], (SprTex *)&tex[0], 0, (s32 *)&D_80090920, 0, 0);
    func_80060B54(&pos[1], (SprTex *)&tex[1], 0, (s32 *)&D_80090920, 0, 0);
}

/* Writes n's decimal digits to s as glyph numbers (10 is the minus sign), without leading zeros and
   ending in 0; returns how many it wrote. */
s32 func_8008ACE4(u8 *s, s32 n) {
    s32 div = 1000000000;
    s32 len = 0;
    s32 on = 0;
    s32 i;
    s32 d;

    if (n < 0) {
        *s++ = 10;
        len = 1;
        n = -n;
    }
    for (i = 0; i < 10; i++) {
        d = n / div;
        n = n % div;
        if (d != 0 || on != 0 || i == 9) {
            *s++ = d;
            len++;
            on = 1;
        }
        div /= 10;
    }
    *s = 0;
    return len;
}

/* Draws n digit by digit (func_8008ACE4 writes the digits), right-aligned in nine places of 8 pixels from x, at y. */
void func_8008AD80(s32 x, s32 y, s32 n) {
    Vec2s pos;
    u8 buf[12];
    u8 *p;
    Vec2s *q;
    SprTex *t;
    s32 i;

    i = func_8008ACE4(buf, n);
    p = buf;
    x += (9 - i) * 8;
    if (i > 0) {
        t = D_800907A0;
        q = &pos;
        do {
            pos.x = x;
            x += 8;
            i--;
            pos.y = y;
            func_80060B54(q, (SprTex *)(*p++ * sizeof(SprTex) + (u32)t), 0, (s32 *)&D_80090920, 0, 0);
            q = &pos;
        } while (i > 0);
    }
}

void func_8008AE44(Obj8008AE44 *arg0) {
    if (arg0->unk1C[0] != 0) {
        func_8008AD80(0xCA, 0x38, arg0->unk0[0]);
    }
    if (arg0->unk1C[1] != 0) {
        func_8008AD80(0xCA, 0x48, arg0->unk0[1]);
    }
    if (arg0->unk1C[2] != 0) {
        func_8008AD80(0xCA, 0x60, arg0->unk0[2]);
    }
    if (arg0->unk1C[3] != 0) {
        func_8008AD80(0xCA, 0x70, arg0->unk0[3]);
    }
    if (arg0->unk1C[4] != 0) {
        func_8008AD80(0xCA, 0x80, arg0->unk0[4]);
    }
    if (arg0->unk1C[5] != 0) {
        func_8008AD80(0xCA, 0x98, arg0->unk0[5]);
    }
    if (arg0->unk1C[6] != 0) {
        func_8008AD80(0xCA, 0xC0, arg0->unk0[6]);
    }
}

/* The mission's pay: the reward (unless failed), what the mission's own routine adds, less the ammunition used and
   the repairs; the balance moves by it, within limits, and the sheet fades in, reveals its lines over time and waits for
   a button. The training missions and the failed story ones show nothing. */
void func_8008AF2C(void) {
    Obj8008AE44 r;
    s32 t;
    s32 i;
    s32 prev;
    s32 pad;

    if (D_8019F518 != 0x46) {
        if (D_8019F518 == 0) {
            D_80039CA4 = D_8004860C;
        } else {
            r.unk0[1] = 0;
            r.unk0[4] = 0;
            ((void (*)())((void * __ptr32 *)D_8019F51C)[3])(&r.unk0[1], &r.unk0[4]);
            if (D_8019F524 & 0x80) {
                r.unk0[0] = D_8004860C;
            } else {
                r.unk0[1] = 0;
                r.unk0[0] = 0;
            }
            if (D_8019F518 != 0x30 && D_8019F518 != 0x31) {
                if ((D_8019F518 != 0x2F && D_8019F518 != 0x15 && D_8019F518 != 0x16) || !(D_8019F524 & 0x200)) {
                    PlayerRow *w = gPlayer.rows;
                    s32 n = gPlayer.unk2D8;

                    r.unk0[2] = 0;
                    while (--n != -1) {
                        if (w->unk20[4] & 0x10) {
                            r.unk0[2] -= (w->unkE - w->unk10) * *(u16 *)w->unk12;
                        }
                        w++;
                    }
                    r.unk0[3] = -((gPlayer.unk272 - ((Actor *)D_801A26B8)->hp) * (D_80048608 / 100) / 8000);
                    r.unk0[5] = r.unk0[0] + r.unk0[1] + r.unk0[2] + r.unk0[3] + r.unk0[4];
                    D_80039CA4 += r.unk0[5];
                    if (D_80039CA4 > 99999999) {
                        D_80039CA4 = 99999999;
                    } else if (D_80039CA4 < -999999) {
                        D_80039CA4 = -999999;
                    }
                    r.unk0[6] = D_80039CA4;
                    r.unk1C[6] = 0;
                    r.unk1C[5] = 0;
                    r.unk1C[4] = 0;
                    r.unk1C[3] = 0;
                    r.unk1C[2] = 0;
                    r.unk1C[1] = 0;
                    r.unk1C[0] = 0;
                    func_800165E4(1, 0x67, D_800B17C8);
                    func_80011FD8(D_800B17C8);
                    for (i = 0; i < 0x80; i += 0xC) {
                        func_8005715C();
                        ((void (*)())func_8008ABD4)(i);
                        func_8008ABF4();
                        func_800571F0();
                    }
                    ((void (*)())func_8008ABD4)(0x80);
                    pad = func_80016A84(1);
                    t = 0;
                    while (1) {
                        func_8005715C();
                        func_8008AE44(&r);
                        func_8008ABF4();
                        func_800571F0();
                        if (t == 0) {
                            r.unk1C[0] = 1;
                        } else if (t == 5) {
                            r.unk1C[1] = 1;
                        } else if (t == 10) {
                            r.unk1C[2] = 1;
                        } else if (t == 15) {
                            r.unk1C[3] = 1;
                        } else if (t == 20) {
                            r.unk1C[4] = 1;
                        } else if (t == 30) {
                            r.unk1C[5] = 1;
                        } else if (t == 45) {
                            r.unk1C[6] = 1;
                        }
                        prev = pad;
                        pad = func_80016A84(1);
                        if (t >= 0x2E && prev == 0 && (pad & 0x9F0)) {
                            break;
                        }
                        t++;
                    }
                    i = 0x80;
                    do {
                        func_8005715C();
                        ((void (*)())func_8008ABD4)(i);
                        func_8008AE44(&r);
                        func_8008ABF4();
                        i -= 0xC;
                        func_800571F0();
                    } while (i >= 0);
                    ((void (*)())func_8008ABD4)(0);
                    func_8005715C();
                    func_8008ABF4();
                    func_800571F0();
                    func_8005715C();
                    func_8008ABF4();
                    func_800571F0();
                }
            }
        }
    }
}

void func_8008B320(Obj8008B320 *arg0) {
    s32 sp18[2];
    s32 sp20[2];
    Sub8008B320 *sub;

    sub = arg0->unk4;
    func_8004DEAC(sub->unk64, func_8004E22C(sub->unk64, sub->unk10, sub->unk10, sp18, sp20), sp18, sp20);
}

/* One tick of a scripted sequence: each track reads opcodes up to its next wait (setting the flags of what to run while it waits),
   then steps its work area between keys, runs the actor's motion, sounds and shots, and writes the result to its actor. */
void func_8008B380(void) {
    SVECTOR prev;
    SVECTOR t0;
    SVECTOR t1;
    SVECTOR d;
    u8 *base;
    SeqTrack *tr;
    s32 n;
    s32 fl;
    SeqWork *st;
    u16 *pc;
    u16 op;
    s32 f;
    s32 el;
    s32 p0;
    s32 p1;

    n = gSeq.ntracks;
    tr = gSeq.first;
    base = gSeq.data;
    {
        while (--n != -1) {
            if (tr->unk10 != 0xFFFF) {
                st = (SeqWork *)tr->buf;
                if (tr->unk10 == 0) {
                    pc = (u16 *)tr->pos;
                    tr->unk8 = 0;
                    for (;;) {
                        op = *pc++;
                        if (op < 0x20) {
                            tr->unk8 |= 1 << op;
                        }
                        switch (op) {
                        case 0:
                            st->from = st->pos;
                            st->from.pad = (u8 *)pc - base;
                            pc += 3;
                            continue;
                        case 2:
                            st->rfrom = st->rot;
                            st->rfrom.pad = (u8 *)pc - base;
                            pc += 3;
                            continue;
                        case 8:
                        case 9:
                            {
                                s32 a = *pc++;
                                s32 b = *pc++;
                                s32 c = *pc++;

                                func_8004E98C((Sub8007618C *)&((Actor *)tr->unk4)->motion, a, b, c);
                            }
                            continue;
                        case 0xA:
                            {
                                Actor *a = (Actor *)tr->unk4;

                                st->unk20 = (u8 *)pc - base;
                                pc++;
                                {
                                    u16 t = *pc++;

                                    a->motion.time = 0;
                                    a->motion.unk1 = t;
                                }
                                a->motion.unk12.pad = *pc++;
                                a->motion.unk12.vx = *pc++;
                                a->motion.unk12.vy = *pc++;
                                a->motion.unk12.vz = *pc++;
                                a->unk15C = 0;
                            }
                            continue;
                        case 0xB:
                            func_8008B320((Obj8008B320 *)tr);
                            continue;
                        case 0xE:
                            st->unk24 = (u8 *)pc - base;
                            pc += 7;
                            continue;
                        case 0xF:
                            st->unk26 = (u8 *)pc - base;
                            pc += *pc * 2 + 1;
                            continue;
                        case 0x1000:
                            tr->unk4 = (s32)(gSeq.first + *pc++);
                            continue;
                        case 0x1001:
                            st->pos.vx = *pc++;
                            if ((u16)st->pos.vx == 0x8000) {
                                st->pos = gMapObj[*pc].pos;
                                pc += 2;
                            } else {
                                st->pos.vy = *pc++;
                                st->pos.vz = *pc++;
                            }
                            continue;
                        case 0x1002:
                            st->rot.vx = *pc++;
                            if ((u16)st->pos.vx == 0x8000) {
                                st->pos = gMapObj[*pc].rot;
                                pc += 2;
                            } else {
                                st->rot.vy = *pc++;
                                st->rot.vz = *pc++;
                            }
                            continue;
                        case 0x1003:
                            {
                                s32 k = *pc++;

                                if (((Elem80073B74 *)D_8019FAB8)[k].unk0 != 1) {
                                    func_80078CFC((u8 *)&((Elem80073B74 *)D_8019FAB8)[k]);
                                }
                                el = (s32)D_801A26B8 + k;
                                ((Elem80073B74 *)D_8019FAB8)[k].unk4[8] &= ~0x40;
                                tr->unk4 = (s32)&((Actor *)D_801A26B8)[((Elem80073B74 *)D_8019FAB8)[k].unk1];
                                st->pos = ((Actor *)tr->unk4)->unk8;
                                st->rot = ((Actor *)tr->unk4)->unk10;
                            }
                            continue;
                        case 0x100C:
                            {
                                s32 k = *pc++;

                                ((Elem80073B74 *)D_8019FAB8)[k].unk4[8] |= 0x40;
                                if (((Elem80073B74 *)D_8019FAB8)[k].unk0 == 1) {
                                    func_80078D78((s32)&((Actor *)D_801A26B8)[((Elem80073B74 *)D_8019FAB8)[k].unk1], (s32)&((Elem80073B74 *)D_8019FAB8)[k]);
                                }
                            }
                            continue;
                        case 0x1004:
                            func_800529F0(0, 0, *pc++);
                            continue;
                        case 0x1005:
                            {
                                Actor *a = (Actor *)D_801A26B8;
                                s32 i;

                                for (i = 0x10; i != 0; i--) {
                                    if (a->rec != NULL) {
                                        a->unk32 |= 0x8000;
                                    }
                                    a++;
                                }
                            }
                            continue;
                        case 0x1006:
                            {
                                u16 *o = (u16 *)&st->rot.vy;
                                EffDraw *e = (EffDraw *)D_801AEB3C;
                                s32 i;

                                st->rot.vx |= 1;
                                for (i = 0x100; i != 0; i--) {
                                    *o = e->pos.pad;
                                    o++;
                                    if (e->pos.pad >= 0) {
                                        e->pos.pad = -2;
                                    }
                                    e++;
                                }
                            }
                            continue;
                        case 0x1007:
                            func_8004DB18(*pc++);
                            continue;
                        case 0x1008:
                            {
                                s32 i = *pc++;
                                s32 k = *pc++;
                                s32 v = *pc++;

                                while (--i != -1) {
                                    ((u8 *)D_801D0B68[k].unk38)[6] = v;
                                    k++;
                                }
                            }
                            continue;
                        case 0x1009:
                            {
                                s32 i = *pc++;
                                s32 k = *pc++;
                                s32 v = *pc++;

                                while (--i != -1) {
                                    Elem800730DC *ar = &D_801D0B68[k];

                                    if (ar->unk2C != NULL && ar->unk2C->unk4 != NULL) {
                                        ar->unk2C->unk4(ar, v + 0x8200, 0);
                                    }
                                    k++;
                                }
                            }
                            continue;
                        case 0x100A:
                            func_8004C318(*pc++);
                            continue;
                        case 0x100B:
                            {
                                s32 k = *pc++;

                                gMapObj[k].unk1C = *pc++;
                                func_80073170();
                            }
                            continue;
                        case 0xFFF0:
                            tr->unk10 = tr->unkE = *pc++;
                            tr->pos = (u8 *)pc;
                            goto run;
                        case 0xFFFF:
                            tr->unk10 = 0xFFFF;
                            if (tr->type == 1 && (st->rot.vx & 1)) {
                                u16 *o = (u16 *)&st->rot.vy;
                                EffDraw *e;
                                s32 i;

                                st->rot.vx |= 1;
                                e = (EffDraw *)D_801AEB3C;
                                for (i = 0x100; i != 0; i--) {
                                    e->pos.pad = *o++;
                                    e++;
                                }
                            }
                            goto next;
                        default:
                            continue;
                        }
                    }
                }
            run:
                f = tr->unk8;
                prev = st->pos;
                el = tr->unkE - tr->unk10;
                p0 = (el << 12) / tr->unkE;
                p1 = 0x1000 - p0;
                if (f & 1) {
                    u16 *k = (u16 *)(base + st->from.pad);

                    if (k[0] == 0x8000) {
                        LoadAverageShort12(&gMapObj[(s16)k[1]].pos, &st->from, p0, p1, &st->pos);
                    } else {
                        t0.vx = k[0];
                        t0.vy = k[1];
                        t0.vz = k[2];
                        LoadAverageShort12(&t0, &st->from, p0, p1, &st->pos);
                    }
                }
                if (f & 4) {
                    u16 *k = (u16 *)(base + st->rfrom.pad);

                    if (k[0] == 0x8000) {
                        LoadAverageShort12(&gMapObj[(s16)k[1]].rot, &st->rfrom, p0, p1, &st->rot);
                    } else {
                        t1.vx = k[0];
                        t1.vy = k[1];
                        t1.vz = k[2];
                        LoadAverageShort12(&t1, &st->rfrom, p0, p1, &st->rot);
                    }
                }
                if (f & 0x100) {
                    func_8004EC4C((Sub8007618C *)&((Actor *)tr->unk4)->motion);
                }
                if (f & 0x200) {
                    func_8004ECA8((Sub8007618C *)&((Actor *)tr->unk4)->motion);
                }
                if (f & 0x400) {
                    Actor *a = (Actor *)tr->unk4;

                    if (a->motion.unk1 != 0xFF) {
                        func_8004ED5C((Sub8007618C *)&a->motion);
                    }
                    a->unk15C ^= *(u16 *)(base + st->unk20);
                }
                if (f & 0x800) {
                    Actor *a = (Actor *)tr->unk4;

                    if (func_8004F024((Sub8007618C *)&a->motion, (Sub8004DE88 *)&a->unk8) == 0) {
                        func_8008B320((Obj8008B320 *)tr);
                    }
                    st->pos.vx = a->unk8.vx;
                    st->pos.vy = a->unk8.vy;
                    st->pos.vz = a->unk8.vz;
                }
                if (f & 0x4000) {
                    u16 *k;
                    s32 x;
                    s32 y;

                    k = (u16 *)(base + st->unk24);
                    d.vx = st->pos.vx - prev.vx;
                    d.vy = st->pos.vy - prev.vy;
                    d.vz = st->pos.vz - prev.vz;
                    x = k[4];
                    y = k[5];
                    if (k[6] == 0) {
                        func_8004C98C(k[0], n + 0x5000, (SVECTOR *)st, &d, k[1], k[2], k[3], (s16)x, (s16)y);
                    } else if (el % k[6] == 0) {
                        func_8004C98C(k[0], 0, (SVECTOR *)st, &d, k[1], k[2], k[3], (s16)x, (s16)y);
                    }
                }
                if (f & 0x8000) {
                    Actor *a;
                    u16 *k;
                    s32 i;
                    s32 first;

                    fl = 0;
                    a = (Actor *)tr->unk4;
                    k = (u16 *)(base + st->unk26);
                    first = 1;
                    if (a->unk2E <= a->unk8.vy) {
                        { s32 h = a->unk8.vy - a->height; fl = h <= a->unk2E; }
                    }
                    i = *k++;
                    while (--i != -1) {
                        if (fl) {
                            if (first) {
                                func_80078250(a, k[0], k[1], 0, 0xA0, (rand() & 0x7F) + 300, 0x42, n + 0x5100);
                            } else {
                                func_80078250(a, k[0], k[1], 0, 0xA0, (rand() & 0x7F) + 300, -1, NULL);
                            }
                        } else {
                            func_8007832C((Obj8007618C *)a, k[0], k[1]);
                        }
                        first = 0;
                        k += 2;
                    }
                }
                if (f & 0x10000) {
                    func_8008792C();
                }
                if (f & 0x20000) {
                    func_800736AC();
                }
                if (f & 0x40000) {
                    func_80073104();
                }
                if (f & 0x80000) {
                    *(s32 *)((u8 *)&D_8019F524 + 0) |= 0x400;
                    func_800796F4();
                }
                if (tr->type == 2) {
                    Actor *a = (Actor *)tr->unk4;

                    if (a != NULL) {
                        a->unk8.vx = st->pos.vx;
                        a->unk8.vy = st->pos.vy;
                        a->unk8.vz = st->pos.vz;
                        a->unk10.vx = st->rot.vx;
                        a->unk10.vy = st->rot.vy;
                        a->unk10.vz = st->rot.vz;
                        a->unk10.pad = func_8006E6B4(a->unk10.pad, (Obj800895B0 *)&a->unk8);
                        func_80078598(a);
                    }
                }
                tr->unk10--;
            }
        next:
            tr++;
        }
    }
}

/* Takes n bytes, rounded up to a word, from the allocator at D_801D0B5C; returns where they start. */
s32 func_8008C154(s32 n) {
    s32 *p = &D_801D0B5C;
    s32 r = *p;

    *p = r + ((n + 3) & ~3);
    return r;
}

/* Opens song id: its header's track count and tempo, each track's stream from the header's offsets, and each
   track's work area by its type. Returns the header's first word. */
s32 func_8008C178(s32 id) {
    u8 unused[0x218];
    u16 *hdr;
    u16 *links;
    SeqTrack *t;
    SeqTrack *q;
    s32 i;
    u16 *p;
    void *w;

    gSeq.id = id;
    q = gSeq.tracks;
    hdr = (u16 *)(gSeq.data + ((u16 *)gSeq.data)[id]);
    gSeq.ntracks = hdr[1];
    i = gSeq.ntracks;
    t = q;
    gSeq.tempo = hdr[2];
    gSeq.next = t;
    gSeq.first = t;
    links = hdr + 3;
    while (--i != -1) {
        gSeq.next++;
        p = (u16 *)(gSeq.data + *links++);
        t->pos = (u8 *)(p + 1);
        t->type = *p;
        t->unk4 = 0;
        t->unk10 = 0;
        t++;
    }
    i = gSeq.ntracks;
    t = gSeq.first;
    while (--i != -1) {
        switch (t->type) {
        case 0:
            t->buf = (void *)func_8008C154(0x10);
            break;
        case 1:
            w = (void *)func_8008C154(0x212);
            t->buf = w;
            *(u16 *)((u8 *)w + 0x10) = 0;
            break;
        case 2:
            t->buf = (void *)func_8008C154(0x28);
            break;
        }
        t++;
    }
    return hdr[0];
}

/* Plays a scripted sequence to the end (flags' low byte: which; bit 8: a callback in the next argument each frame; bit 10:
   wait for the message to finish; bit 9: leave the camera where it ended). Everyone holds still; the sequence's first track
   aims the camera from its own position at the position of its target, raised by half a held actor's height. */
void func_8008C2FC(s32 flags, ...) {
    CamPose save;
    SVECTOR cam[2];
    Actor *a;
    Actor *end;
    s32 oldFlags;
    s32 oldC80C;
    s32 oldArea;
    u16 *tempo;
    s32 n;
    Actor *h;
    s32 x;
    SVECTOR *pc;

    *(void * __ptr32 *)gSeq.unk4 = NULL;
    if (flags & 0x100) {
#ifdef AC_NATIVE
        va_list ap;
        va_start(ap, flags);
        *(void * __ptr32 *)gSeq.unk4 = va_arg(ap, void *);
        va_end(ap);
#else
        *(s32 *)gSeq.unk4 = (&flags)[1];
#endif
    }
    switch (func_8008C178(flags & 0xFF)) {
    case 0:
        {
            u16 *tm = &((Actor *)D_801A26B8)->unk148;

            *tm = 0;
        }
        ((Actor *)D_801A26B8)->unk15C = 0;
        oldFlags = D_8019F524;
        h = (Actor *)D_801A26B8;
        for (n = 0x10; n != 0; n--) {
            if (h->rec != NULL) {
                h->unk32 |= 0x4000;
            }
            h++;
        }
        save = gRenderGlobal.cam;
        a = (Actor *)D_801A26B8;
        end = (Actor *)&D_801A26B8[0x564];
        pc = cam;
        {
            s32 *pv = &D_801AC80C;

            oldC80C = *pv;
            *pv = 0;
        }
        oldArea = D_801AD668;
        tempo = &gSeq.tempo;
        D_801AD668 = 0;
        do {
            func_8008B380();
            if (*(void * __ptr32 *)gSeq.unk4 != NULL) {
                (*(void (* __ptr32 *)())gSeq.unk4)();
            }
            if (gSeq.first->type == 1 && gSeq.first->unk4 != 0) {
                SeqTrack *t = (SeqTrack *)gSeq.first->unk4;
                Actor *tg;
                SVECTOR *p = gSeq.first->buf;
                SVECTOR *q = t->buf;

                cam[0] = *p;
                cam[1] = *q;
                tg = (Actor *)t->unk4;
                if (tg >= a && tg <= end) {
                    cam[1].vy -= (u32)*(u16 *)((u8 *)tg + 0x2A) >> 1;
                }
                func_80055DB8(((Actor *)D_801A26B8)->model);
                func_80062BD8(pc);
                func_8004CF7C(pc);
            } else {
                func_80062BD8(NULL);
            }
            x = *tempo;
            *tempo = x - 1;
        } while (x != 0);
        if (flags & 0x400) {
            while (func_80052338() == 0) {
                func_80062BD8(NULL);
            }
        }
        h = (Actor *)D_801A26B8;
        for (n = 0x10; n != 0; n--) {
            if (h->rec != NULL) {
                h->unk32 &= 0x3FFF;
            }
            h++;
        }
        {
            ModelInst * __ptr32 *k = &((Actor *)D_801A26B8)->model;

            if (D_8019F528 == 0) {
                D_801AC80C = oldC80C;
            }
            if (*(s32 *)gPlayer.unk254 & 0x10000) {
                func_80055E20((Obj80055E20 *)*k, (u8 *)D_801987D4);
            }
        }
        D_8019F524 = (D_8019F524 & ~0x400) | (oldFlags & 0x400);
        if (!(flags & 0x200)) {
            gRenderGlobal.cam = save;
            D_801AD668 = oldArea;
            if (oldArea != 0) {
                func_80062BD8((SVECTOR *)&save);
                func_8004CF7C((SVECTOR *)&save);
            }
        }
        break;
    case 1:
        func_8008B380();
        break;
    }
}

/* Loads the matrices at the scratchpad's start and sets the position at 0x128 from v, at a quarter
   and relative to the camera's at 0x120. */
void func_8008C6FC(SVECTOR *v) {
    SVECTOR *s;

    SetRotMatrix((MATRIX *)MSCRATCH);
    SetTransMatrix((MATRIX *)MSCRATCH);
    s = (SVECTOR *)(Ac1_Scratchpad + 0x128);
    *s = *v;
    s->vx = (s->vx >> 2) - ((SVECTOR *)(Ac1_Scratchpad + 0x120))->vx;
    s->vy = (s->vy >> 2) - ((SVECTOR *)(Ac1_Scratchpad + 0x120))->vy;
    s->vz = (s->vz >> 2) - ((SVECTOR *)(Ac1_Scratchpad + 0x120))->vz;
}

void func_8008C7BC(SVECTOR *v, ScrVtx *s, s32 n) {
#ifdef AC_NATIVE
    const s32 wide_m = fdat202_wide_margin();
#endif
    do {
        gte_ldv0(v);
        gte_rtps();
        v++;
        gte_stsxy(&s->x);
        gte_stszotz(&s->z);
        if (s->z == 0) {
            s->clip = 0xFF;
        } else {
#ifdef AC_NATIVE
            if (s->x < -wide_m) {
                s->clip = 1;
            } else if (s->x >= 320 + wide_m) {
                s->clip = 2;
            } else {
                s->clip = 0;
            }
#else
            if (s->x < 0) {
                s->clip = 1;
            } else if (s->x >= 320) {
                s->clip = 2;
            } else {
                s->clip = 0;
            }
#endif
            if (s->y < 0) {
                s->clip |= 4;
            } else if (s->y >= 240) {
                s->clip |= 8;
            }
        }
        s++;
    } while (--n);
}

/* Draws a labelled box: the box at p, and str at its offset corner, between packets in the scratchpad. */
void func_8008C890(s16 *p, char *str, s32 col, s32 depth) {
    p[2] = p[0] + 0x10;
    p[3] = p[1] - 0x10;
    D_801A5F24[0]->unk8 = (s32)PSCRATCH->next;
    func_800610A4((Sub8007BA2C *)p, &D_8008DA1C[col], 1, depth, 0);
    func_80051150(p[2], p[3] - 3, depth, 0x80, col, str);
    PSCRATCH->next = (u32 *)D_801A5F24[0]->unk8;
}

/* Adds a gouraud triangle from a scratchpad packet to the scratchpad's ordering table at depth. */
void func_8008C95C(s32 *xy, s32 *rgb, s32 depth) {
    u32 *p = PSCRATCH->next;

    PSCRATCH->next = p + 7;
    p[2] = xy[0];
    p[4] = xy[2];
    p[6] = xy[4];
    p[1] = rgb[0];
    p[3] = rgb[1];
    p[5] = rgb[2];
    setlen(p, 6);
    addPrim(PSCRATCH->ot + depth, p);
}

/* A target mark: projects the mark's three corners rotated by the angle, draws them as a triangle
   when any is in front and none clipped, then the label at the fourth point. */
void func_8008CA14(SVECTOR *v, s32 angle, char *str) {
    ScrMark *sp;
    u16 a;
    u16 b;
    u16 c;

    func_8008C6FC(v);
    RotTrans((SVECTOR *)(Ac1_Scratchpad + 0x128), (VECTOR *)(Ac1_Scratchpad + 0x130), (long *)(Ac1_Scratchpad + 0x168));
    func_80013AFC(-angle, (MATRIX *)(Ac1_Scratchpad + 0x148));
    MulRotMatrix((MATRIX *)(Ac1_Scratchpad + 0x148));
    SetRotMatrix((MATRIX *)(Ac1_Scratchpad + 0x148));
    SetTransMatrix((MATRIX *)(Ac1_Scratchpad + 0x11C));
    func_8008C7BC(D_80090824, (ScrVtx *)(Ac1_Scratchpad + 0x170), 3);
    sp = (ScrMark *)Ac1_Scratchpad;
    a = sp->v[0].clip;
    b = sp->v[1].clip;
    c = sp->v[2].clip;
    if ((s16)(a | b | c) != 0xFF && (a & b & c) == 0) {
        func_8008C95C((s32 *)sp->v, D_80090844, 0x10);
    }
    if (str != NULL) {
        func_8008C7BC(D_8009083C, sp->v, 1);
        if ((s16)sp->v[0].clip != 0xFF) {
            func_8008C890((s16 *)sp->v, str, 7, 8);
        }
    }
}

/* Labels the map objects of kind 0xFE whose area is drawn, on screen. */
void func_8008CB5C(void) {
    typedef struct Scr {
        u8 unk0[0x128];
        SVECTOR pos;
        u8 unk130[0x40];
        ScrVtx scr;
    } Scr;
    Scr *s = (Scr *)Ac1_Scratchpad;
    MapObj *o = (MapObj *)D_80198B08;
    s32 i = 0x200;
    s32 k;
    MarkerObj *a;
    char buf[18];

    do {
        k = o->pos.pad;
        if (k != -1 && (s16)D_80198808[k].unk6 == 0xFE) {
            a = (MarkerObj *)D_801D0B68 + o->rot.pad;
            if ((a->flags30 & 0x10000) || (a->flags34 & 0x1000000)) {
                func_8008C6FC(&o->pos);
                func_8008C7BC(&s->pos, &s->scr, 1);
                if ((s16)s->scr.clip != 0xFF) {
                    func_80015508(buf, o->unk22, 8);
                    *(s16 *)(buf + 0x10) = 0;
                    func_8008C890((s16 *)&s->scr, buf, 7, 8);
                }
            }
        }
        o++;
    } while (--i != 0);
}

/*
 * Draws the marker models: for every object with a marker (flags30 bit 16 or flags34 bit 24), its
 * TMD object from the marker TMD at its position (/ 4, less sp->base) under sp->m, rotated and lit by
 * the matrices for its yaw quadrant. Vertices are projected with func_8008C7BC's clip codes; flat
 * F3 / F4 packets (modes 0x20 / 0x28) are lit by their normal and sorted by mean depth.
 */
void func_8008CC88(void) {
    MarkScratch *sp = (MarkScratch *)Ac1_Scratchpad;
    MarkerObj *o;
    TmdObj *obj;
    s32 k;
    u8 *p;
    ScrVtx *v0;
    ScrVtx *v1;
    ScrVtx *v2;
    ScrVtx *v3;
    s32 n;

    sp->objs = (u8 *)D_801A5F2C[0] + 0xC;
    n = D_801E8B6C;
    o = (MarkerObj *)D_801D0B68;
    do {
        if (o->unk6 != -1 && ((o->flags30 & 0x10000) || (o->flags34 & 0x1000000))) {
            k = o->obj;
            obj = (TmdObj *)(sp->objs + k * 32 - k * 4);
            if (obj->nvert != 0) {
                gte_SetRotMatrix(&sp->m);
                gte_SetTransMatrix(&sp->m);
                sp->pos = o->pos;
                sp->pos.vx = (sp->pos.vx >> 2) - sp->base.vx;
                sp->pos.vy = (sp->pos.vy >> 2) - sp->base.vy;
                sp->pos.vz = (sp->pos.vz >> 2) - sp->base.vz;
                gte_ldv0(&sp->pos);
                gte_rtv0tr();
                gte_stlvnl(&sp->t);
                {
                    s32 k = -sp->pos.pad & 3;

                    gte_SetRotMatrix(&sp->rot[k]);
                    gte_SetLightMatrix(&sp->light[k]);
                }
                gte_SetTransMatrix((MATRIX *)((u8 *)&sp->t - 0x14));
                {
                    ScrVtx *s = sp->v;
                    SVECTOR *v;
                    s32 i;

                    k = o->obj;
                    obj = (TmdObj *)(sp->objs + k * 32 - k * 4);
                    v = obj->vert;
                    i = obj->nvert;
                    do {
                        gte_ldv0(v);
                        gte_rtps();
                        v++;
                        gte_stsxy(&s->x);
                        gte_stszotz(&s->z);
                        if (s->z == 0) {
                            s->clip = 0xFF;
                        } else {
#ifdef AC_NATIVE
                            const s32 wide_m = fdat202_wide_margin();
                            if (s->x < -wide_m) {
                                s->clip = 1;
                            } else if (s->x >= 320 + wide_m) {
                                s->clip = 2;
                            } else {
                                s->clip = 0;
                            }
#else
                            if (s->x < 0) {
                                s->clip = 1;
                            } else if (s->x >= 320) {
                                s->clip = 2;
                            } else {
                                s->clip = 0;
                            }
#endif
                            if (s->y < 0) {
                                s->clip |= 4;
                            } else if (s->y >= 240) {
                                s->clip |= 8;
                            }
                        }
                        s++;
                    } while (--i);
                }
                {
                    u32 *pkt = obj->prim;
                    s32 i = obj->nprim;
                    s32 z;

                    sp->normal = obj->normal;
                    do {
                        sp->hdr.word = *pkt++;
                        switch (sp->hdr.b.mode & 0xFC) {
                        case 0x28: {
                            v0 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[3] >> 1));
                            v1 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[4] >> 1));
                            v2 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[5] >> 1));
                            v3 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[6] >> 1));

                            if ((s16)(v0->clip | v1->clip | v2->clip | v3->clip) == 0xFF) {
                                break;
                            }
                            if (v0->clip & v1->clip & v2->clip & v3->clip) {
                                break;
                            }
                            p = sp->prim;
                            sp->prim += sizeof(POLY_F4);
                            *(s32 *)&((POLY_F4 *)p)->x0 = *(s32 *)&v0->x;
                            *(s32 *)&((POLY_F4 *)p)->x1 = *(s32 *)&v1->x;
                            *(s32 *)&((POLY_F4 *)p)->x2 = *(s32 *)&v2->x;
                            *(s32 *)&((POLY_F4 *)p)->x3 = *(s32 *)&v3->x;
                            gte_ldv0(sp->normal + ((u16 *)pkt)[2]);
                            gte_ldrgb(pkt);
                            gte_nccs();
                            gte_strgb(&((POLY_F4 *)p)->r0);
                            setlen(p, 5);
                            z = (v0->z + v1->z + v2->z + v3->z) >> 2;
                            addPrim(sp->ot + z, p);
                            break;
                        }
                        case 0x20: {
                            v0 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[3] >> 1));
                            v1 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[4] >> 1));
                            v2 = (ScrVtx *)((u8 *)sp->v + (((u16 *)pkt)[5] >> 1));

                            if ((s16)(v0->clip | v1->clip | v2->clip) == 0xFF) {
                                break;
                            }
                            if (v0->clip & v1->clip & v2->clip) {
                                break;
                            }
                            p = sp->prim;
                            sp->prim += sizeof(POLY_F3);
                            *(s32 *)&((POLY_F4 *)p)->x0 = *(s32 *)&v0->x;
                            *(s32 *)&((POLY_F4 *)p)->x1 = *(s32 *)&v1->x;
                            *(s32 *)&((POLY_F4 *)p)->x2 = *(s32 *)&v2->x;
                            gte_ldv0(sp->normal + ((u16 *)pkt)[2]);
                            gte_ldrgb(pkt);
                            gte_nccs();
                            gte_strgb(&((POLY_F4 *)p)->r0);
                            setlen(p, 4);
                            z = (v0->z + v1->z + v2->z) / 3;
                            addPrim(sp->ot + z, p);
                            break;
                        }
                        }
                        pkt += sp->hdr.b.ilen;
                    } while (--i);
                }
            }
        }
        o++;
    } while (--n);
}

/* The pulsing warning sign: a colour between two by a sine, drawn into the scratchpad's packets; the
   second half only while flag 1 is off. */
void func_8008D288(void) {
    PktScratch *s = PSCRATCH;
    u8 col[4];
    s32 c;

    if (D_80090850 < 0x400) {
        D_80090850 += 0x200;
    } else {
        D_80090850 += 0x40;
    }
    D_80090850 &= 0x7FF;
    c = rsin(D_80090850);
    LoadAverageCol(D_80090874, D_80090878, 0x1000 - c, c, col);
    D_801A5F24[0]->unk8 = (s32)s->next;
    func_80060B54(&D_8009086C, &D_80090854, 0, (s32 *)col, 0, 2);
    if (!(D_80041218 & 1)) {
        func_80060B54(&D_80090870, &D_80090860, 0, (s32 *)col, 0, 2);
    }
    s->next = (u32 *)D_801A5F24[0]->unk8;
}

/* The pause viewer's picture: the lights, the sky, then the player's model under the offsets' matrix, its mark, and
   the place's name, over the scratchpad's packet state. */
void func_8008D3B0(void) {
    SVECTOR pos;
    ScrView *sp = (ScrView *)Ac1_Scratchpad;
    s16 *src;
    s16 *dst;
    s32 i;

    func_8005715C();
    SetColorMatrix(&D_8009089C);
    SetBackColor(0x80, 0x80, 0x80);
    sp->a = D_8009087C;
    func_800135E8(&sp->a, &sp->b, 1);
    func_800135E8(&sp->b, &sp->c, 1);
    func_800135E8(&sp->c, &sp->d, 1);
    sp->v = *(SVECTOR *)&D_801A26C0;
    sp->v.vx >>= 2;
    sp->v.vy >>= 2;
    sp->v.vz >>= 2;
    func_80013BE8((SVECTOR *)&gViewAdj.a, &sp->m0);
    sp->m0.t[0] = gViewAdj.x;
    sp->m0.t[1] = gViewAdj.y;
    sp->m0.t[2] = gViewAdj.z;
    src = sp->m0.m[0];
    dst = sp->m1.m[0];
    i = 9;
    do {
        *dst++ = *src++ >> 4;
    } while (--i != 0);
    func_800135E8(&sp->m1, &sp->m2, 1);
    func_800135E8(&sp->m2, &sp->m3, 1);
    func_800135E8(&sp->m3, &sp->m4, 1);
    sp->next = (u32 *)D_801A5F24[0]->unk8;
    sp->ot = gRenderGlobal.ot;
    pos = *(SVECTOR *)&D_801A26C0;
    pos.vy -= ((Actor *)D_801A26B8)->height >> 1;
    func_8008CA14(&pos, ((Actor *)D_801A26B8)->unk10.vy, "#Location Now");
    func_8008D288();
    if (!(D_80041218 & 2)) {
        func_8008CB5C();
    }
    func_8008CC88();
    D_801A5F24[0]->unk8 = (s32)sp->next;
    func_800571F0();
}

s32 func_8008D668(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 val;

    val = arg0 + arg1;
    if (arg1 >= 0) {
        if (arg3 < val) {
            val = arg3;
        }
    } else if (val < arg2) {
        val = arg2;
    }
    return val;
}

/* The pause's model viewer: until Start is pressed again the pad turns and moves the view (D_801ED790), each press
   with a click, over func_8008D3B0's picture. */
void func_8008D69C(void) {
    s32 i;
    MarkerObj *m;
    u32 *f;
    s32 prev;
    s32 cur;

    DrawSync(0);
    if (D_80041218 & 1) {
        i = D_801E8B6C;
        m = (MarkerObj *)D_801D0B68;
        do {
            m->flags34 &= ~0x1000000;
            m++;
        } while (--i != 0);
    }
    func_80062BD8(NULL);
    func_8004CFC8(0x1E, 0x40);
    gViewAdj.x = gViewAdj.y = 0;
    cur = D_80040FA8;
    while (1) {
        prev = cur;
        cur = func_80016A84(1);
        if ((cur & 0x100) && !(prev & 0x100)) {
            break;
        }
        if (cur & 0x8000) {
            gViewAdj.b -= 0x40;
        } else if (cur & 0x2000) {
            gViewAdj.b += 0x40;
        }
        if (cur & 0x1000) {
            gViewAdj.a = func_8008D668(gViewAdj.a, -0x40, -0x200, 0x400);
        } else if (cur & 0x4000) {
            gViewAdj.a = func_8008D668(gViewAdj.a, 0x40, -0x200, 0x400);
        }
        if (cur & 0x80) {
            gViewAdj.x = func_8008D668(gViewAdj.x, -0xC8, -0x2710, 0x2710);
        } else if (cur & 0x20) {
            gViewAdj.x = func_8008D668(gViewAdj.x, 0xC8, -0x2710, 0x2710);
        }
        if (cur & 0x10) {
            gViewAdj.y = func_8008D668(gViewAdj.y, -0xC8, -0x2710, 0x2710);
        } else if (cur & 0x40) {
            gViewAdj.y = func_8008D668(gViewAdj.y, 0xC8, -0x2710, 0x2710);
        }
        if (cur & 8) {
            gViewAdj.z = func_8008D668(gViewAdj.z, -0x190, 0x3E8, 0x3A98);
        } else if (cur & 4) {
            gViewAdj.z = func_8008D668(gViewAdj.z, 0x190, 0x3E8, 0x3A98);
        }
        if (cur & 0xF0FC) {
            func_8004D020(0x20, 0x7F00, 0x40);
        }
        func_8008D3B0();
        if (D_80090850 == 0x400) {
            func_8004CFC8(0x1F, 0x28);
        }
    }
    DrawSync(0);
    func_8004CFC8(0x1E, 0x40);
}

void func_8008D8DC(void) {
    D_801ED794 = 0xFA0;
    D_801ED792 = 0;
    D_801ED790 = 0;
    D_801ED798 = 0x200;
    D_801ED79C = 0;
    D_801ED79A = 0;
}

#ifdef AC_NATIVE
void Ac1_ResetFdat202State(void) {
    g_fdat202_subframe = 0;
    g_fdat202_flush_sfx = 1;
    g_fdat202_end_tick = 1;
    g_fdat202_vsync_mode = 0;
    g_fdat202_compass_preupdated = 0;
    s_coll_log_count = 0;
    memset(s_actor_spawn_y, 0, sizeof(s_actor_spawn_y));
    memset(s_actor_spawn_seen, 0, sizeof(s_actor_spawn_seen));
    s_pad_log_count = 0;
    s_prev_pad_raw = 0;
    s_prev_pad_tr = 0;
    Ac1Interp_Reset(&g_fdat202_interp);
}
#endif
