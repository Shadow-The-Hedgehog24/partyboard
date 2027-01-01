#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Defuse or Lose (m526), four heroes against Bowser on one screen.
 *
 * One King Bob-omb, three fuses. The heroes pound the sparks out as in Mario Party 5, for 60 seconds.
 *  - Bowser walks around the arena with the left stick.
 *  - A breathes fire at the nearest spark in reach: it runs faster for a while (a spark that is out burns again), and
 *    heroes who stand by it or in the fire are knocked back and stunned. Never the same fuse twice in a row, and then
 *    he has to wait about 4 seconds.
 *  - He wins when one spark reaches the King Bob-omb. The heroes win when time runs out.
 *
 * Read from the recompiled code (m526_recomp.c, .bss = s6): the game has two halves, everything is there twice.
 *  +0x08 how far down the lowest spark is (z, the King is at 0), +0x10 per half 1 = fine, 0 = exploded, +0x30 the speed of
 *  the sparks, +0x230 two players for each half, +0x240 the cameras, +0x248 three fuses for each half, +0x268 the game
 *  (+0 step: 3 = it runs). A player: +0 step (1 plays, 2 pounds, 6 blown away), +8 place, +36 where he looks, +44 way,
 *  +60 1 = the computer, +64 seat, +68 half, +72 number, +80 model, +116 1 = in the air, +120 1 = his controller
 *  counts, +124 how long in the air, +76 character. A fuse: +0 step (0 waits, 1 out, 2 burns), +20 model, +36 the
 *  spark's place, +48 its speed, 1 = normal.
 * We put all four on the left half and never show the right one. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/process.h"

/* tuning (Kyle can change these after playtesting) */
#define M526_TIME 3600       /* 60 seconds */
#define M526_RUN 1320        /* frames a spark needs for the whole fuse when nobody touches it */
#define M526_SCALE 0.95f
#define M526_WALK 6.5f       /* a hero: up to 10 */
#define M526_COM_WALK 5.0f
#define M526_WIDE 62.0f      /* half of him */
#define M526_COOL 260        /* frames between two fires (4.3 s) */
#define M526_FIRE 48         /* he stands still for it */
#define M526_FIRE_AT 14      /* and then it works */
#define M526_REACH 430.0f    /* the spark may be so far away */
#define M526_LONG 330.0f     /* how far the fire goes for the heroes */
#define M526_CAMP 190.0f     /* heroes so near to the spark are hit too */
#define M526_BOOST 2.6f      /* how much faster the spark runs */
#define M526_BOOST_TIME 160
#define M526_STUN 75
#define M526_SAFE 100        /* after it nothing can stun him for so long */
#define M526_KNOCK 13.0f

typedef struct MgTimer_s MGTIMER;
extern MGTIMER *MgTimerCreate(int type);
extern void MgTimerParamSet(MGTIMER *timer, int maxTime, int endTime, int recordTime);
extern void MgTimerPosSet(MGTIMER *timer, float posX, float posY);
extern void MgTimerModeOnSet(MGTIMER *timer, int offType);
extern void MgTimerModeOffSet(MGTIMER *timer);
extern void MgTimerDispOn(MGTIMER *timer);
extern void MgTimerDispOff(MGTIMER *timer);
extern u8 GwPlayer[]; /* 264 bytes each */

static u32 m526S6;
static s32 m526T;
static s32 m526Left;         /* frames left */
static s32 m526Won;          /* 1 = Bowser */
static s32 m526Over;
static s32 m526Cool;
static s32 m526Fire;         /* > 0: he breathes fire */
static s32 m526Aim = -1;
static s32 m526Last = -1;    /* the fuse of his last fire */
static s32 m526Boost[3];
static s32 m526Stun[4];      /* > SAFE: stunned, > 0: safe */
static f32 m526KnockX[4], m526KnockZ[4];
static s32 m526Hit[4];       /* he was in the air: the stun waits */
static f32 m526Speed;
static MGTIMER *m526Timer;

#define M526_P(i) U32AT(m526S6, 0x230 + (i) * 4)
#define M526_F(i) U32AT(m526S6, 0x248 + (i) * 4)

s32 m526_BowserOn(void)
{
    return bpOn(526);
}

s32 m526_BowserWon(void)
{
    return bpOn(526) && m526Won;
}

/* where his mouth is */
static void m526Mouth(f32 *x, f32 *y, f32 *z, f32 *s, f32 *c)
{
    *s = (f32)sin(pb.rot * 0.0174533);
    *c = (f32)cos(pb.rot * 0.0174533);
    *x = pb.pos.x + 78.0f * M526_SCALE * *s;
    *y = pb.pos.y + 172.0f * M526_SCALE;
    *z = pb.pos.z + 78.0f * M526_SCALE * *c;
}

static void m526Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k;
    f32 x, y, z, s, c, f, a;
    u32 p;

    if (!m526S6 || m526Over || U32AT(U32AT(m526S6, 0x268), 0) != 3) {
        return;
    }
    bdBegin(mtx, 0);
    /* which spark he would get, and how soon */
    if (m526Aim >= 0 && m526Fire == 0) {
        p = M526_F(m526Aim);
        if (m526Cool == 0) {
            bdColor(255, 70, 20, (m526T & 8) ? 230 : 130);
        }
        else {
            bdColor(150, 150, 160, 120);
        }
        bdRing(F32AT(p, 36), 6.0f, F32AT(p, 44), 62.0f, 76.0f);
    }
    if (m526Cool > 0) {
        bdBar(mtx, pb.pos.x, 280.0f * M526_SCALE, pb.pos.z, 120.0f, 14.0f, 1.0f - m526Cool / (f32)M526_COOL, 255, 140, 30);
    }
    bdBegin(mtx, 1);
    for (i = 0; i < 4; i++) {
        p = M526_P(i);
        if (m526Stun[i] > M526_SAFE) {
            bdColor(255, 235, 90, 230);
            for (k = 0; k < 5; k++) {
                a = m526T * 0.12f + k * 1.2566f;
                bdBall(mtx, F32AT(p, 8) + 48.0f * (f32)sin(a), F32AT(p, 12) + 165.0f, F32AT(p, 16) + 48.0f * (f32)cos(a), 9.0f);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (m526Boost[i] > 0) {
            p = M526_F(i);
            bdFireball(mtx, F32AT(p, 36), F32AT(p, 40) + 12.0f, F32AT(p, 44), 34.0f, m526T);
        }
    }
    if (m526Fire > 6) {
        m526Mouth(&x, &y, &z, &s, &c);
        for (i = 0; i < 11; i++) {
            f = (f32)((m526T * 3 + i * 10) % 110) / 110.0f;
            if (f * 24.0f > m526Fire - 6) {
                continue; /* it is not out that far yet */
            }
            a = f * M526_LONG;
            bdFireball(mtx, x + a * s + 14.0f * f * (f32)sin(i * 2.1), y - (y - 34.0f) * f, z + a * c + 14.0f * f * (f32)cos(i * 1.7),
                20.0f + 46.0f * f, m526T + i * 3);
        }
    }
}

/* the nearest spark that he may take now */
static s32 m526AimGet(f32 reach)
{
    s32 i, best = -1;
    f32 d;

    for (i = 0; i < 3; i++) {
        if (i == m526Last) {
            continue;
        }
        d = bpDist(F32AT(M526_F(i), 36) - pb.pos.x, F32AT(M526_F(i), 44) - pb.pos.z);
        if (d < reach) {
            reach = d;
            best = i;
        }
    }
    return best;
}

static void m526Knock(s32 i, f32 x, f32 z)
{
    f32 d = bpDist(x, z);

    if (d < 1.0f) {
        x = 0.0f;
        z = d = 1.0f;
    }
    m526KnockX[i] = x / d * M526_KNOCK;
    m526KnockZ[i] = z / d * M526_KNOCK;
    m526Stun[i] = M526_SAFE + M526_STUN;
    m526Hit[i] = 1;
}

/* the fire is out */
static void m526Burn(void)
{
    s32 i;
    u32 p, f = 0;
    f32 x, z, s = (f32)sin(pb.rot * 0.0174533), c = (f32)cos(pb.rot * 0.0174533), ahead, side;

    if (m526Aim >= 0) {
        f = M526_F(m526Aim);
        m526Boost[m526Aim] = M526_BOOST_TIME;
        m526Last = m526Aim;
        if (S32AT(f, 0) == 1) {
            S32AT(f, 12) = 0;
            S32AT(f, 0) = 2;
        }
    }
    for (i = 0; i < 4; i++) {
        p = M526_P(i);
        if (m526Stun[i] > 0) {
            continue;
        }
        x = F32AT(p, 8) - pb.pos.x;
        z = F32AT(p, 16) - pb.pos.z;
        ahead = x * s + z * c;
        side = x * c - z * s;
        side = side < 0.0f ? -side : side;
        if (ahead > 0.0f && ahead < M526_LONG + 40.0f && side < 45.0f + ahead * 0.22f) {
            m526Knock(i, x, z);
        }
        else if (f && bpDist(F32AT(p, 8) - F32AT(f, 36), F32AT(p, 16) - F32AT(f, 44)) < M526_CAMP) {
            m526Knock(i, F32AT(p, 8) - F32AT(f, 36), F32AT(p, 16) - F32AT(f, 44));
        }
    }
}

static void m526Heroes(void)
{
    s32 i;
    u32 p;
    f32 x, z, d;

    for (i = 0; i < 4; i++) {
        p = M526_P(i);
        if (m526Stun[i] > 0) {
            m526Stun[i]--;
        }
        if (m526Hit[i] && S32AT(p, 0) == 1 && S32AT(p, 116) == 0) {
            /* a small hop back */
            m526Hit[i] = 0;
            S32AT(p, 116) = 1;
            S32AT(p, 112) = 0;
            F32AT(p, 124) = 16.0f;
        }
        S32AT(p, 120) = m526Stun[i] > M526_SAFE ? 0 : 1;
        if (S32AT(p, 0) == 1) {
            F32AT(p, 8) += m526KnockX[i];
            F32AT(p, 16) += m526KnockZ[i];
            m526KnockX[i] *= 0.9f;
            m526KnockZ[i] *= 0.9f;
            /* he is big: nobody stands in him */
            x = F32AT(p, 8) - pb.pos.x;
            z = F32AT(p, 16) - pb.pos.z;
            d = bpDist(x, z);
            if (d < M526_WIDE + 42.0f && d > 1.0f && F32AT(p, 12) < 150.0f) {
                F32AT(p, 8) = pb.pos.x + x / d * (M526_WIDE + 42.0f);
                F32AT(p, 16) = pb.pos.z + z / d * (M526_WIDE + 42.0f);
            }
        }
    }
}

/* the computer: the spark that is the farthest along of the two he may take */
static s32 m526Com(f32 *sx, f32 *sz)
{
    s32 i, best = -1;
    f32 x, z, d;

    for (i = 0; i < 3; i++) {
        if (i != m526Last && (best < 0 || F32AT(M526_F(i), 44) < F32AT(M526_F(best), 44))) {
            best = i;
        }
    }
    x = F32AT(M526_F(best), 36) * 0.5f - pb.pos.x;
    z = F32AT(M526_F(best), 44) - 230.0f - pb.pos.z;
    d = bpDist(x, z);
    *sx = *sz = 0.0f;
    if (d > 45.0f) {
        *sx = x / d;
        *sz = z / d;
    }
    return m526Cool == 0 && m526Aim == best && frandmod(35) == 0;
}

static void m526Bowser(void)
{
    f32 sx = bp.sx, sz = bp.sz, d, speed = M526_WALK;
    s32 fire = (bp.down & PAD_BUTTON_A) != 0;

    if (m526Cool > 0) {
        m526Cool--;
    }
    if (m526Fire > 0) {
        m526Fire++;
        if (m526Aim >= 0 && m526Fire < M526_FIRE_AT) {
            d = bpAngle(F32AT(M526_F(m526Aim), 36) - pb.pos.x, F32AT(M526_F(m526Aim), 44) - pb.pos.z);
            pb.rot += bpClamp(bpDiff(d, pb.rot), -16.0f, 16.0f);
        }
        if (m526Fire == M526_FIRE_AT) {
            m526Burn();
        }
        if (m526Fire > M526_FIRE) {
            m526Fire = 0;
        }
        return;
    }
    m526Aim = m526AimGet(M526_REACH);
    if (bp.com) {
        fire = m526Com(&sx, &sz);
        speed = M526_COM_WALK;
    }
    if (fire && m526Cool == 0) {
        m526Fire = 1;
        m526Cool = M526_COOL;
        pbAct(BPM_LAUGH, M526_FIRE, 6.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_ROAR);
        return;
    }
    d = bpDist(sx, sz);
    if (d < 0.05f) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        return;
    }
    pb.rot += bpClamp(bpDiff(bpAngle(sx, sz), pb.rot), -12.0f, 12.0f);
    speed *= d > 1.0f ? 1.0f / d : 1.0f;
    pb.pos.x = bpClamp(pb.pos.x + sx * speed, -270.0f + M526_WIDE, 270.0f - M526_WIDE);
    pb.pos.z += sz * speed;
    pbMotSet(BPM_WALK, 1, 0.0f, 1.5f);
}

/* every frame of the game: 1 = it is over */
s32 m526_BowserPlay(void)
{
    s32 i;
    u32 f;

    if (!bpOn(526)) {
        return 0;
    }
    if (m526Speed == 0.0f) {
        m526Speed = Hu3DMotionMaxTimeGet(S16AT(M526_F(0), 20)) / M526_RUN;
        OSReport("m526 bowser: spark speed %f (Mario Party 5: %f)\n", m526Speed, F32AT(m526S6, 0x30));
        m526Timer = MgTimerCreate(0);
        if (m526Timer != NULL) {
            MgTimerParamSet(m526Timer, M526_TIME, 0, 0);
            MgTimerPosSet(m526Timer, 288.0f, 418.0f);
            MgTimerModeOnSet(m526Timer, 1);
            MgTimerDispOn(m526Timer);
        }
    }
    F32AT(m526S6, 0x30) = m526Speed;
    for (i = 0; i < 3; i++) {
        f = M526_F(i);
        if (m526Boost[i] > 0) {
            m526Boost[i]--;
        }
        F32AT(f, 48) = m526Boost[i] > 0 ? M526_BOOST : 1.0f;
        Hu3DMotionSpeedSet(S16AT(f, 20), F32AT(f, 48) * m526Speed);
    }
    m526Bowser();
    m526Heroes();
    /* between the King and the place where the camera ends */
    pb.pos.z = bpClamp(pb.pos.z, 130.0f + M526_WIDE, F32AT(m526S6, 8) + 240.0f);
    BowserModeLiveInfo(0, (M526_COOL - m526Cool) * 100 / M526_COOL);
    BowserModeLiveInfo(1, m526Aim >= 0 ? 1 << m526Aim : 0);
    BowserModeLiveInfo(2, m526Last);
    BowserModeLiveInfo(3, m526Left / 60);
    if (--m526Left <= 0) {
        U32AT(m526S6, 0x14) = 0; /* the King of the right half: nobody sees it */
        return 1;
    }
    return 0;
}

/* the game stops: who won? */
void m526_BowserStop(void)
{
    s32 i;

    if (!bpOn(526)) {
        return;
    }
    m526Over = 1;
    m526Won = U32AT(m526S6, 0x10) == 0;
    for (i = 0; i < 3; i++) {
        m526Boost[i] = 0;
    }
    if (m526Timer != NULL) {
        MgTimerModeOffSet(m526Timer);
        MgTimerDispOff(m526Timer);
    }
    m526Fire = 0;
    HuAudFXPlay(m526Won ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
    if (m526Won) {
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
    }
    else {
        pbAct(BPM_HIT, 60, 0.0f, 1.0f);
    }
}

/* the end: he won = the way of a draw, but without its message */
void m526_BowserEnd(void)
{
    s32 i;

    if (!bpOn(526)) {
        return;
    }
    if (m526Won) {
        U32AT(m526S6, 0x10) = 0;
        U32AT(m526S6, 0x14) = 0;
        return;
    }
    for (i = 0; i < 4; i++) {
        (*(s16 *)((u8 *)GwPlayer + (i * 264 + 42))) = 10;
    }
    pbShow(0);
}

/* the winners' picture: a place for the third and the fourth */
void m526_BowserPose(s32 i, u32 at, u32 pos)
{
    VECAT(at, 0) = VECAT(pos, 0);
    F32AT(at, 0) = i == 2 ? -270.0f : 270.0f;
    F32AT(at, 8) -= 20.0f;
}

u32 m526_BowserChar(s32 i)
{
    return bpOn(526) ? U32AT(M526_P(i), 76) : (u32)-1;
}

u32 m526_BowserMan(s32 i)
{
    return M526_P(i);
}

static void m526Loop(void)
{
    while (1) {
        m526T++;
        bpPad();
        pbPut();
        HuPrcVSleep();
    }
}

/* everything is made: all four to the left half */
void m526_BowserMake(u32 s6, u32 s4)
{
    s32 i;
    u32 p;

    if (!bpOn(526)) {
        return;
    }
    m526S6 = s6;
    m526Left = M526_TIME;
    for (i = 0; i < 4; i++) {
        p = M526_P(i);
        S32AT(p, 68) = 0;
        S32AT(p, 72) = i;
        Hu3DModelCameraSet(S16AT(p, 80), S16AT(s4, 0x290));
    }
    pbCreate(M526_SCALE, 0, S16AT(s4, 0x290));
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
    }
    pb.pos.x = 0.0f;
    pb.pos.y = 0.0f;
    pb.pos.z = 1500.0f;
    pb.rot = 0.0f;
    bdCreate(m526Draw, 5, S16AT(s4, 0x290));
    HuPrcChildCreate(m526Loop, 90, 0x2000, 0, HuPrcCurrentGet());
}

/* 770, the places at the start */
void m526_BowserPlace(void)
{
    static const f32 x[4] = { -70.0f, 70.0f, -205.0f, 205.0f };
    s32 i;
    u32 p;

    if (!bpOn(526)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p = M526_P(i);
        F32AT(p, 8) = x[i];
        F32AT(p, 12) = 0.0f;
        F32AT(p, 16) = 2100.0f;
        Hu3DModelPosSet(S16AT(p, 80), x[i], 0.0f, 2100.0f);
    }
}

#ifdef __cplusplus
}
#endif
