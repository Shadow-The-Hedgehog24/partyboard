#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Heat Stroke (m522).
 *
 * Bowser hangs from the balloons next to the stack of discs over the sun and punches the discs away under the heroes,
 * who have to jump in time. There is no hammer: he uses the punch he has on the board.
 *  - A punches the top disc away (the hit comes 25 frames after the button, as Mario Party 5's hammer swing).
 *    B only winds up and stops, so nobody knows if the punch comes. He can press A during a wind-up.
 *  - Four heroes, the discs are a little wider for them (M522_WIDE). The Lava Bubbles come as always.
 *  - He wins when all four are down within the 30 seconds. If not, his balloons pop and he drops into the sun.
 *
 * Read from the recompiled code (m522_recomp.c, C++, .bss = s6): s6 +0x18 the stage: +28 what is seen of the discs,
 *  +32 / +36 what the heroes stand on (each points to a model number), +56 discs left, +64 above 0 while a disc still
 *  flies away. s6 +0xA54 heroes left, +0xA64 the players' list: +0 next one, +24 number, +32 side, +40 the computer's
 *  strength, +68 (byte) out, +140 how long a computer's hero holds the jump button. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M522_SCALE 1.1f
#define M522_WIDE 1.1f     /* the discs, 1 = Mario Party 5's */
#define M522_RING 210.0f   /* how far from the middle the heroes start */
#define M522_X (-590.0f)   /* where he hangs */
#define M522_LUNGE 90.0f   /* how far he swings to the disc for the punch */
#define M522_LOW 190.0f    /* his feet are so far under the game's own place, so that the fist meets the disc */
#define M522_HIT 25        /* frames from the button to the hit */
#define M522_PUNCH 66      /* frames until he may punch again */
#define M522_FAKE 16       /* a wind-up stops here */
#define M522_FAKE_ALL 36
#define M522_BALLOON 1.6f

#define M522_FILE_BALLOON 0x50000A /* the game's own file numbers */
#define M522_FILE_POP 0x50000B

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */
extern s32 Mp5HuAudFXPlay(s32 seId);
extern void *Mp5DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap);

static const s32 m522ComJump[4] = { 6, 9, 14, 25 };  /* a computer's hero jumps, percent per frame of the last ten */
static const s32 m522ComFake[4] = { 35, 25, 15, 8 }; /* and falls for a wind-up, percent */

static HuVecF m522Place[4];
static HuVecF m522HitPos;
static u32 m522S6;
static s16 m522Balloon;
static s16 m522Pop;
static s32 m522Act; /* 0 nothing, 1 punch, 2 wind-up only */
static s32 m522Time;
static s32 m522Wait;
static s32 m522Out;
static s32 m522Run;
static s32 m522Over; /* 1 the round is over, 2 the result shows, 3 he has shown it */
static s32 m522Win;
static s32 m522Fall;
static f32 m522Y;
static f32 m522Up;

#define M522_STAGE U32AT(m522S6, 0x18)

/* before the players are made: all four are heroes */
void m522_BowserSides(u32 s6)
{
    s32 i, m;
    void *data;
    u32 mdl;

    if (!bpOn(522)) {
        return;
    }
    m522S6 = s6;
    m522Act = m522Time = m522Out = m522Run = m522Over = m522Win = m522Fall = 0;
    m522Wait = 60;
    m522Up = 0.0f;
    m522Balloon = m522Pop = -1;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
        m522Place[i].x = M522_RING * (f32)sin((45.0 + i * 90.0) * M_PI / 180.0);
        m522Place[i].y = 2500.0f + i * 300.0f;
        m522Place[i].z = M522_RING * (f32)cos((45.0 + i * 90.0) * M_PI / 180.0);
    }
    for (m = 28; m <= 36; m += 4) {
        mdl = U32AT(M522_STAGE, m);
        if (mdl != 0) {
            Hu3DModelScaleSet(S16AT(mdl, 0), M522_WIDE, 1.0f, M522_WIDE);
        }
    }
    pbCreate(M522_SCALE, 0, 1);
    data = Mp5DataSelHeapReadNum(M522_FILE_BALLOON, HU_MEMNUM_OVL, HEAP_MODEL);
    if (data != NULL) {
        m522Balloon = Hu3DModelCreate(data);
    }
    if (m522Balloon >= 0) {
        data = Mp5DataSelHeapReadNum(M522_FILE_POP, HU_MEMNUM_OVL, HEAP_MODEL);
        m522Pop = data == NULL ? -1 : Hu3DJointMotion(m522Balloon, data);
        Hu3DModelAttrSet(m522Balloon, HU3D_MOTATTR_LOOP);
        Hu3DModelScaleSet(m522Balloon, M522_BALLOON, M522_BALLOON, M522_BALLOON);
        Hu3DModelCameraSet(m522Balloon, 1);
        Hu3DModelLayerSet(m522Balloon, 5);
    }
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 5);
    }
    m522Y = 1600.0f;
}

/* where a hero starts; spot = the game's own table for three */
u32 m522_BowserSpot(s32 no, u32 spot)
{
    { static u32 s_[4]; return bpOn(522) ? PpcSyncVec(&s_[no & 3], &m522Place[no & 3]) : spot; }
}

/* a hero this far to the right is gone with the disc */
f32 m522_BowserEdge(f32 x)
{
    return bpOn(522) ? x * M522_WIDE : x;
}

void m522_BowserRun(s32 on)
{
    if (!bpOn(522)) {
        return;
    }
    m522Run = on;
    if (!on && m522Over == 0) {
        m522Over = 1;
        m522Win = S32AT(m522S6, 0xA54) <= 0;
        if (m522Act != 0) {
            m522Act = 0;
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
}

void m522_BowserResult(void)
{
    if (bpOn(522) && m522Over == 1) {
        m522Over = 2;
    }
}

/* does this hero of the computer jump now? old = what the game thinks (it looks for the solo player, there is none) */
u32 m522_BowserDodge(u32 player, u32 old)
{
    s32 lv;

    if (!bpOn(522)) {
        return old;
    }
    lv = S32AT(player, 40);
    lv = lv < 0 ? 0 : lv > 3 ? 3 : lv;
    if (m522Act == 1 && m522Time >= M522_HIT - 10 && m522Time <= M522_HIT) {
        return (s32)frandmod(100) < m522ComJump[lv];
    }
    if (m522Act == 2 && m522Time == M522_FAKE - 1) {
        return (s32)frandmod(100) < m522ComFake[lv];
    }
    return 0;
}

/* the computer's Bowser: a wind-up now and then, a punch otherwise */
static void m522Com(s32 ready)
{
    if (m522Act == 2 && m522Time == M522_FAKE - 4 && frandmod(100) < 25) {
        bp.down |= PAD_BUTTON_A;
    }
    if (m522Act != 0 || !ready) {
        return;
    }
    if (m522Wait > 0) {
        m522Wait--;
        return;
    }
    bp.down |= frandmod(100) < 65 ? PAD_BUTTON_A : PAD_BUTTON_B;
    m522Wait = 15 + frandmod(60);
}

static void m522Pose(void)
{
    f32 lunge = 0.0f, t;

    if (m522Act == 1) {
        if (m522Time < M522_HIT) {
            t = m522Time / (f32)M522_HIT;
            /* back first, then forward to the disc */
            lunge = t < 0.5f ? -30.0f * (f32)sin(t * 2.0 * M_PI) * 0.8f : (t - 0.5f) * 2.0f;
            lunge = t < 0.5f ? lunge : lunge * lunge * M522_LUNGE;
        }
        else {
            t = (m522Time - M522_HIT) / (f32)(M522_PUNCH - M522_HIT);
            lunge = M522_LUNGE * (1.0f - bpClamp(t * 1.4f, 0.0f, 1.0f));
        }
    }
    else if (m522Act == 2) {
        lunge = -24.0f * (f32)sin(bpClamp(m522Time / (f32)M522_FAKE_ALL, 0.0f, 1.0f) * M_PI);
    }
    pb.pos.x = M522_X + lunge;
    pb.pos.y = m522Y - M522_LOW + 9.0f * (f32)sin(pb.time * 0.052);
    pb.pos.z = 0.0f;
}

static void m522BalloonPut(void)
{
    if (m522Balloon < 0) {
        return;
    }
    Hu3DModelPosSet(m522Balloon, pb.pos.x - 10.0f, pb.pos.y + 225.0f * M522_SCALE, pb.pos.z);
    Hu3DModelRotSet(m522Balloon, 0.0f, pb.rot, (pb.pos.x - M522_X) * -0.12f);
}

/* every frame, after the players moved. 1 = he hits the top disc now */
u32 m522_BowserFrame(void)
{
    u32 head, p, hit = 0;
    s32 i, out = 0, discs, ready;
    f32 y;

    if (!bpOn(522) || m522S6 == 0) {
        return 0;
    }
    bpPad();
    head = m522S6 + 0xA64;
    for (p = U32AT(head, 0); p != head; p = U32AT(p, 0)) {
        if (U8AT(p, 68)) {
            out |= 1 << (S32AT(p, 24) & 3);
        }
    }
    discs = S32AT(M522_STAGE, 56);
    ready = m522Run && discs > 0 && F32AT(M522_STAGE, 64) <= 0.0f;
    if (m522Run) {
        for (i = 0; i < 4; i++) {
            if ((out & ~m522Out) & (1 << i)) {
                BowserModeHeroOut(i);
            }
        }
        if (bp.com) {
            m522Com(ready);
        }
        if ((bp.down & PAD_BUTTON_A) && ready && (m522Act == 0 || (m522Act == 2 && m522Time <= M522_FAKE))) {
            if (m522Act == 0) {
                m522Time = 0;
                pbAct(BPM_PUNCH, M522_PUNCH, 0.0f, 1.1f);
                Mp5HuAudFXPlay(1850);
            }
            else {
                pb.once = M522_PUNCH - m522Time;
            }
            m522Act = 1; /* out of a wind-up the punch simply goes on */
        }
        else if ((bp.down & PAD_BUTTON_B) && ready && m522Act == 0) {
            m522Act = 2;
            m522Time = 0;
            pbAct(BPM_PUNCH, M522_FAKE_ALL, 0.0f, 1.1f);
            Mp5HuAudFXPlay(1850);
        }
    }
    m522Out = out;
    if (m522Act != 0) {
        m522Time++;
        if (m522Act == 2 && m522Time == M522_FAKE + 1) {
            pb.once = 0;
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f); /* he lets the arm down again */
        }
        if (m522Act == 1 && m522Time == M522_HIT && ready) {
            hit = 1;
            m522HitPos.x = -400.0f * M522_WIDE;
            m522HitPos.y = (discs * 2 + 1) * 100.0f;
            m522HitPos.z = 0.0f;
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
        if (m522Time >= (m522Act == 1 ? M522_PUNCH : M522_FAKE_ALL)) {
            m522Act = 0;
        }
    }
    /* he sinks with the stack */
    if (m522Act != 1 || m522Time > M522_HIT + 5) {
        y = (discs * 2 + 1) * 100.0f - 100.0f;
        y = y < 200.0f ? 200.0f : y;
        m522Y += bpClamp((y - m522Y) * 0.12f, -9.0f, 9.0f);
    }
    if (m522Over == 2) {
        m522Over = 3;
        m522Fall = 0;
        if (m522Win) {
            pbAct(BPM_LAUGH, 110, 0.0f, 1.0f);
            HuAudFXPlay(BOWSER_SE_LAUGH);
        }
        else {
            pbAct(BPM_HIT, 400, 0.0f, 0.7f);
            HuAudFXPlay(BOWSER_SE_UPSET);
            Mp5HuAudFXPlay(1864);
            if (m522Balloon >= 0) {
                Hu3DModelAttrReset(m522Balloon, HU3D_MOTATTR_LOOP);
                if (m522Pop >= 0) {
                    Hu3DMotionSet(m522Balloon, m522Pop);
                }
            }
        }
    }
    if (m522Over == 3 && !m522Win) {
        /* the balloons are gone: a short look, then down into the sun */
        m522Fall++;
        if (m522Fall == 45 && m522Balloon >= 0) {
            Hu3DModelAttrSet(m522Balloon, HU3D_ATTR_DISPOFF);
        }
        if (m522Fall > 20 && pb.pos.y > -1500.0f) {
            m522Up -= 0.45f;
            pb.pos.y += m522Up;
            pb.rot += 7.0f;
            if (pb.pos.y <= -1500.0f) {
                pbShow(0);
            }
        }
    }
    else {
        m522Pose();
        pb.rot += bpClamp(bpDiff(m522Over ? 30.0f : 90.0f, pb.rot), -6.0f, 6.0f);
        m522BalloonPut();
    }
    pbPut();
    BowserModeLiveInfo(0, 15 & ~m522Out);
    BowserModeLiveInfo(1, discs < 0 ? 0 : discs);
    BowserModeLiveInfo(2, ready && m522Act == 0);
    BowserModeLiveInfo(3, m522Act);
    return hit;
}

u32 m522_BowserHitPos(void)
{
    { static u32 s_; return PpcSyncVec(&s_, &m522HitPos); }
}

#ifdef __cplusplus
}
#endif
