#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Revolving Fire (m520).
 *
 * Bowser stands on the flame machine in the middle, all four heroes run on a bigger island:
 *  - Four flames instead of three cut the island into quarters, and every hero starts in his own.
 *  - L / R turn the machine to the left / right, as fast as in Mario Party 5.
 *  - A = jump, A again in the air = ground pound: the lava wave rolls over the island (it needs 8 seconds, as in
 *    Mario Party 5) and everybody has to jump.
 *  - 30 seconds. He wins when all four are burned or in the lava.
 *
 * Read from the recompiled code (m520_recomp.c), w = the game's memory: w + 0x1A0 the sequence's mode, + 0 the frame
 *  in it, the machine: + 0x5C8 how far it is pressed down (-50 at rest), + 0x5D0 the angle, + 0x5D4 the turning
 *  speed, + 0x5DC / 0x5E0 the pound's two clocks (1 starts them), + 0x5E4 and + 0x6D4 the last 60 angles and speeds
 *  (the computer's heroes look at them), + 0x7C4 where in them, + 0xC the wanted speed, + 0x10 a sound's pause;
 *  + 0x1D0 eight sounds of 20 bytes to play. A player: 84 bytes, +0 his number (0 = the lone one), +4 port,
 *  +12 character, +16 pad, +28 2 = alive, 3 = out.
 *  In Bowser Mode everybody is on the team's side. The game's two lists of players moved to new space at the end
 *  of its memory: the four heroes are number 1 to 4, and number 0 is a made-up one (m520Fake) that nobody draws. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M520_SCALE 0.7f
#define M520_ISLAND 1.15f    /* how much bigger the island is */
#define M520_ZOOM 450.0f     /* and how much farther the camera */
#define M520_JUMP 15.0f
#define M520_FALL 0.7f
#define M520_SLAM -34.0f
#define M520_HANG 8          /* frames he stops in the air before the pound */

#define M520_A 0x7D0         /* the game's actors */
#define M520_B 0x7E8         /* the game's objects */

extern BOOL MgActorColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, void *out);
SHARED_SYM extern f32 CZoom[];
SHARED_SYM extern Vec Center;
extern s16 GwPlayerConf[];   /* 5 numbers each: character, pad, level, side, computer */

static u32 m520W;
static u32 m520FakePpc;
static u32 m520DataPpc;
static u32 m520NonePpc;
static f32 m520Rim;
static f32 m520Top;
static f32 m520VelY;
static s32 m520Air;          /* 0 stands, 1 jumps, 2 pounds */
static s32 m520Hang;
static s32 m520Out;
static s32 m520ComT;
static s32 m520ComDir;
static s32 m520Won;
static s32 m520Time;

s32 m520_BowserOn(void)
{
    return bpOn(520);
}

/* before the game makes its players */
void m520_BowserMake(u32 w)
{
    s32 i;

    if (!bpOn(520)) {
        return;
    }
    m520W = w;
    PpcBufAddr(&m520FakePpc, 128u);
    PpcBufAddr(&m520DataPpc, 96u);
    PpcBufAddr(&m520NonePpc, 32u);
    U32AT(m520FakePpc, 64) = m520NonePpc;
    U32AT(m520FakePpc, 72) = m520NonePpc;
    U32AT(m520FakePpc, 92) = m520DataPpc;
    S32AT(m520DataPpc, 4) = 0;
    S32AT(m520DataPpc, 16) = -1;
    S32AT(m520DataPpc, 28) = 2;
    U32AT(w, M520_B) = m520FakePpc;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* the machine and the island are there */
void m520_BowserStage(u32 obj)
{
    u32 mdlAddr;
    HuVecF a, b;
    u32 poly[16];

    if (!bpOn(520)) {
        return;
    }
    mdlAddr = U32AT(obj, 64);
    Hu3DModelScaleSet(S16AT(mdlAddr, 0), M520_ISLAND, 1.0f, M520_ISLAND);
    Hu3DModelScaleSet(S16AT(mdlAddr, 10), M520_ISLAND, 1.0f, M520_ISLAND);
    a.x = a.z = b.x = b.z = 0.0f;
    a.y = 900.0f;
    b.y = -500.0f;
    m520Top = 520.0f;
    if (MgActorColMapPolyGet(&a, &b, 0xFFFF, poly)) {
        m520Top = (((const float *)poly)[1]);
        OSReport("m520 bowser: the machine is %d high\n", (s32)m520Top);
    }
    pbCreate(M520_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 1);
        Hu3DModelShadowSet(pb.mdl);
    }
    pb.pos.y = m520Top;
    pbPut();
}

/* the angle between two heroes at the start, times their number */
u32 m520_BowserStep(u32 no)
{
    return bpOn(520) ? no * 90 - 15 : no * 120;
}

/* outside of this they fall */
u32 m520_BowserRim(u32 tbl)
{
    if (!bpOn(520)) {
        return tbl;
    }
    m520Rim = 700.0f * M520_ISLAND;
    { static u32 s_; return PpcSyncF32Array(&s_, &m520Rim, 1u); }
}

static u32 m520Player(s32 i)
{
    return U32AT(U32AT(m520W, M520_B + 4 + i * 4), 92);
}

/* the third hero's state for the game's "are they all out": alive while the fourth one is */
u32 m520_BowserLast(u32 state)
{
    return bpOn(520) && S32AT(m520Player(3), 28) != 3 ? 2 : state;
}

/* the fourth hero in the winners' picture */
u32 m520_BowserFourth(void)
{
    return bpOn(520) ? S32AT(m520Player(3), 12) : -1;
}

static void m520Se(s32 no)
{
    u32 p = m520W + 0x1D0 + no * 20;

    if (S32AT(p, 0) < 3) {
        F32AT(p, 4 + S32AT(p, 0) * 4) = 0.0f;
        S32AT(p, 0) += 1;
    }
}

/* the computer: turn towards the nearest hero, change now and then, pound when it is ready */
static f32 m520Com(s32 *jump)
{
    s32 i, k;
    f32 d, best = 999.0f, dir = 0.0f;
    u32 obj;

    if (--m520ComT <= 0) {
        m520ComT = 50 + frandmod(90);
        for (i = 0; i < 4; i++) {
            if (S32AT(m520Player(i), 28) != 2) {
                continue;
            }
            obj = U32AT(m520W, M520_B + 4 + i * 4);
            for (k = 0; k < 4; k++) {
                d = bpDiff(bpAngle(F32AT(obj, 24), F32AT(obj, 32)), F32AT(m520W, 0x5D0) + k * 90.0f);
                if ((d < 0.0f ? -d : d) < best) {
                    best = d < 0.0f ? -d : d;
                    dir = d < 0.0f ? -1.0f : 1.0f;
                }
            }
        }
        m520ComDir = frandmod(4) == 0 ? -(s32)dir : (s32)dir;
    }
    *jump = 0;
    if (S32AT(m520W, 0x5E0) == 0 && ((m520Air == 0 && frandmod(70) == 0) || (m520Air == 1 && m520VelY < 3.0f))) {
        *jump = 1;
    }
    return (f32)m520ComDir;
}

/* the machine turns: the game's own rule */
static void m520Turn(f32 want)
{
    u32 w = m520W, obj = U32AT(w, 0x1B4);
    u32 mdlT = U32AT(obj, 64);
    f32 spd = F32AT(w, 0x5D4), old = spd, step;
    s32 n;

    step = (want < 0.0f ? -want : want) < (spd < 0.0f ? -spd : spd) ? 1.0f / 15.0f : 1.5f / 15.0f;
    if (spd < want) {
        spd = spd + step > want ? want : spd + step;
    }
    else if (spd > want) {
        spd = spd - step < want ? want : spd - step;
    }
    F32AT(w, 0x5D4) = spd;
    n = S32AT(w, 0x7C4);
    F32AT(w, 0x5C8 + 28 + n * 4) = F32AT(w, 0x5D0);
    F32AT(w, 0x5C8 + 268 + n * 4) = spd;
    S32AT(w, 0x7C4) = (n + 1) % 60;
    F32AT(w, 0x5D0) = bpDiff(F32AT(w, 0x5D0) + spd, 0.0f);
    Hu3DModelRotSet(S16AT(mdlT, 12), 0.0f, F32AT(w, 0x5D0), 0.0f);
    Hu3DModelRotSet(S16AT(mdlT, 16), 0.0f, F32AT(w, 0x5D0), 0.0f);
    Hu3DMotionTimeSet(S16AT(mdlT, 14), 20.0f + 20.0f * spd);
    if (S32AT(w, 0x10) == 0) {
        if ((want < 0.0f && old >= 0.0f) || (want > 0.0f && old <= 0.0f)) {
            m520Se(7);
            S32AT(w, 0x10) = 6;
        }
    }
    else {
        S32AT(w, 0x10) -= 1;
    }
    F32AT(w, 0xC) = want;
}

static void m520Jump(s32 press)
{
    f32 floor = m520Top + F32AT(m520W, 0x5C8) + 50.0f;

    if (m520Air == 0) {
        pb.pos.y = floor;
        if (press) {
            m520Air = 1;
            m520VelY = M520_JUMP;
        }
        return;
    }
    if (m520Air == 1 && press) {
        m520Air = 2;
        m520Hang = M520_HANG;
        pbAct(BPM_PUNCH, 50, 18.0f, 1.0f);
    }
    if (m520Air == 2) {
        if (m520Hang > 0) {
            m520Hang--;
            return;
        }
        m520VelY = M520_SLAM;
    }
    else {
        m520VelY -= M520_FALL;
    }
    pb.pos.y += m520VelY;
    if (pb.pos.y > floor || m520VelY > 0.0f) {
        return;
    }
    pb.pos.y = floor;
    if (m520Air == 2 && S32AT(m520W, 0x5DC) == 0) {
        S32AT(m520W, 0x5DC) = 1;
        if (S32AT(m520W, 0x5E0) == 0) {
            S32AT(m520W, 0x5E0) = 1;
            m520Se(5);
        }
    }
    m520Air = 0;
    m520VelY = 0.0f;
}

/* once a frame, at the end of the machine's own work */
void m520_BowserFrame(void)
{
    s32 i, mode, frame, press = 0, live = 0;
    u32 w = m520W, pl;
    f32 want = 0.0f, k;

    if (!bpOn(520) || w == 0) {
        return;
    }
    mode = S32AT(w, 0x1A0);
    frame = S32AT(w, 0);
    m520Time++;
    bpPad();
    if (mode == 2) {
        press = frame == 68 || frame == 78;
        for (i = 0; i < 4; i++) {
            pl = U32AT(U32AT(w, M520_B + 4 + i * 4), 64);
            if (frame <= 68) {
                Hu3DModelAttrSet(S16AT(pl, 0), HU3D_ATTR_DISPOFF);
            }
            else if (frame <= 72) {
                Hu3DModelAttrReset(S16AT(pl, 0), HU3D_ATTR_DISPOFF);
            }
        }
    }
    if ((mode == 2 && frame >= 130) || mode == 3) {
        k = (CZoom[0] - 1425.0f) / (4575.0f - 1425.0f);
        CZoom[0] += M520_ZOOM * bpClamp(k, 0.0f, 1.0f);
    }
    if (mode == 5) {
        if (bp.com) {
            want = m520Com(&press);
        }
        else {
            want = (f32)(((bp.btn & PAD_TRIGGER_R) != 0) - ((bp.btn & PAD_TRIGGER_L) != 0));
            press = (bp.down & PAD_BUTTON_A) != 0;
        }
    }
    if (m520Air != 0) {
        want = 0.0f; /* the machine only turns under his feet, as in Mario Party 5 */
    }
    m520Turn(want);
    m520Jump(press);
    for (i = 0; i < 4; i++) {
        pl = m520Player(i);
        if (S32AT(pl, 28) != 3) {
            live |= 1 << i;
        }
        else if (!(m520Out & (1 << i))) {
            m520Out |= 1 << i;
            BowserModeHeroOut(i);
            if (m520Air == 0) {
                pbAct(BPM_LAUGH, 60, 0.0f, 1.0f);
            }
        }
    }
    if (live == 0 && mode >= 6 && !m520Won && m520Air == 0) {
        m520Won = 1;
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        pb.once = 0;
    }
    if (mode == 8 && live == 0) {
        CZoom[0] += 60.0f; /* the lone player's close-up is made for a hero */
        Center.y += 6.0f;
    }
    pbPut();
    i = S32AT(w, 0x5E0);
    BowserModeLiveInfo(0, live);
    BowserModeLiveInfo(1, i <= 0 ? 100 : bpClamp(i / 4.8f, 0.0f, 99.0f));
    k = F32AT(w, 0x5D0);
    while (k < 0.0f) {
        k += 90.0f;
    }
    while (k >= 90.0f) {
        k -= 90.0f;
    }
    BowserModeLiveInfo(2, (s32)k);
    BowserModeLiveInfo(3, F32AT(w, 0x5D4) < -0.3f ? 1 : (F32AT(w, 0x5D4) > 0.3f ? 2 : 0));
}

#ifdef __cplusplus
}
#endif
