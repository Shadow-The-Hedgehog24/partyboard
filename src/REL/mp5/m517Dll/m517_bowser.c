#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Flatiator (m517).
 *
 * There is no ball: Bowser himself runs and slides through the garden and flattens the heroes. He moves exactly like
 * Mario Party 5's ball (the left stick speeds him up, he slides on and bounces off the fence), because the ball is still
 * there, only nobody sees it.
 *  - Four heroes. They still trip over the Monty Moles, and a Monty Mole he runs over is gone.
 *  - He has to be fast to flatten somebody, slowly he only pushes, as in Mario Party 5.
 *  - He wins when all four are flat within 45 seconds.
 *
 * Read from the recompiled code (m517_recomp.c, C++, .bss = s6): the ball (192 bytes): +84 place, +112 speed, +124 how far
 *  it went this frame, +160 the stick, +184 model. A player: +0 next one, +12 flat, +28 number, +44 he has the ball,
 *  +48 place. s6 +0xA08 the players' list, +0x10 the garden (+24 where the ball's player is, the Monty Moles look at it).
 *  The scene: +872 everybody is flat, +873 the game runs. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M517_SCALE 1.1f
#define M517_PUSH 1.0f   /* how much the stick speeds him up, 1 = Mario Party 5's ball */
#define M517_SPACE 200.0f /* between the heroes at the start */
#define M517_FAST 6.67f  /* from this speed on he flattens (the game's own number) */

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

static u32 m517S6;
static u32 m517Ball;
static s32 m517Out;
static s32 m517Over; /* 1 the round is over, 2 he has shown it */
static s32 m517Win;

s32 m517_BowserOn(void)
{
    return bpOn(517);
}

/* before the players are made: nobody has the ball */
void m517_BowserSides(u32 s6)
{
    s32 i;

    if (!bpOn(517)) {
        return;
    }
    m517S6 = s6;
    m517Ball = 0;
    m517Out = m517Over = m517Win = 0;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* four heroes in a row instead of three */
void m517_BowserSpot(u32 player, s32 ofs)
{
    if (bpOn(517)) {
        F32AT(player, ofs) = (S32AT(player, 28) - 1.5f) * M517_SPACE;
    }
}

/* the ball is made, nobody sees it */
void m517_BowserMake(u32 ball)
{
    if (!bpOn(517) || ball == 0) {
        return;
    }
    m517Ball = ball;
    F32AT(ball, 84) = F32AT(ball, 100) = 0.0f;
    F32AT(ball, 88) = F32AT(ball, 104) = 100.0f;
    F32AT(ball, 92) = F32AT(ball, 108) = -300.0f;
    Hu3DModelAttrSet(S16AT(ball, 184), HU3D_ATTR_DISPOFF);
    pbCreate(M517_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 3);
        Hu3DModelShadowSet(pb.mdl);
    }
}

/* the computer's heroes look where the ball is and where it goes */
void m517_BowserSee(u32 pad)
{
    f32 v;

    if (!bpOn(517) || m517Ball == 0) {
        return;
    }
    F32AT(pad, 32) = F32AT(m517Ball, 84);
    F32AT(pad, 36) = 0.0f;
    F32AT(pad, 40) = F32AT(m517Ball, 92);
    v = bpDist(F32AT(m517Ball, 112), F32AT(m517Ball, 120)) / 11.666667f;
    F32AT(pad, 56) = v;
    if (v > 0.05f) {
        F32AT(pad, 44) = F32AT(m517Ball, 124);
        F32AT(pad, 48) = F32AT(m517Ball, 128);
        F32AT(pad, 52) = F32AT(m517Ball, 132);
    }
}

/* the round is over: time is up or all four are flat */
void m517_BowserEnd(void)
{
    if (bpOn(517) && m517Over == 0) {
        m517Over = 1;
        m517Win = m517Out == 15;
    }
}

/* the computer's Bowser runs to where the nearest hero will be */
static void m517Com(void)
{
    u32 head = U32AT(m517S6, 0xA08), p;
    f32 x = 0.0f, z = 0.0f, d, best = 100000.0f, dx, dz;

    for (p = U32AT(head, 0); p != head; p = U32AT(p, 0)) {
        if (U8AT(p, 12)) {
            continue;
        }
        dx = F32AT(p, 48) - F32AT(m517Ball, 84);
        dz = F32AT(p, 56) - F32AT(m517Ball, 92);
        d = bpDist(dx, dz);
        if (d < best) {
            best = d;
            x = dx + F32AT(p, 100) * 12.0f - F32AT(m517Ball, 112) * 14.0f;
            z = dz + F32AT(p, 108) * 12.0f - F32AT(m517Ball, 120) * 14.0f;
        }
    }
    d = bpDist(x, z);
    if (best < 99999.0f && d > 1.0f) {
        bp.sx = x / d * 0.75f;
        bp.sz = z / d * 0.75f;
    }
}

/* every frame, before the ball moves. scene = the game's scene object */
void m517_BowserFrame(u32 scene)
{
    u32 head, p, garden;
    f32 v, d;
    s32 run, out = 0;

    if (!bpOn(517) || m517Ball == 0) {
        return;
    }
    bpPad();
    run = U8AT(scene, 873) != 0 && m517Over == 0;
    head = U32AT(m517S6, 0xA08);
    for (p = U32AT(head, 0); p != head; p = U32AT(p, 0)) {
        if (U8AT(p, 12)) {
            out |= 1 << S32AT(p, 28);
        }
    }
    if (run) {
        if (out & ~m517Out) {
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
        for (head = 0; head < 4; head++) {
            if ((out & ~m517Out) & (1 << head)) {
                BowserModeHeroOut(head);
            }
        }
        m517Out = out;
        if (bp.com) {
            m517Com();
        }
        d = bpDist(bp.sx, bp.sz);
        if (d > 1.0f) {
            bp.sx /= d;
            bp.sz /= d;
        }
        F32AT(m517Ball, 160) = bp.sx * M517_PUSH;
        F32AT(m517Ball, 164) = 0.0f;
        F32AT(m517Ball, 168) = bp.sz * M517_PUSH;
    }
    else {
        F32AT(m517Ball, 160) = F32AT(m517Ball, 164) = F32AT(m517Ball, 168) = 0.0f;
        F32AT(m517Ball, 112) *= 0.9f;
        F32AT(m517Ball, 120) *= 0.9f;
    }
    /* the Monty Moles look at the garden's own copy of his place */
    garden = U32AT(m517S6, 0x10);
    if (garden != 0) {
        F32AT(garden, 24) = F32AT(m517Ball, 84);
        F32AT(garden, 28) = 0.0f;
        F32AT(garden, 32) = F32AT(m517Ball, 92);
    }
    v = bpDist(F32AT(m517Ball, 112), F32AT(m517Ball, 120));
    pb.pos.x = F32AT(m517Ball, 84);
    pb.pos.y = F32AT(m517Ball, 88) - 100.0f;
    pb.pos.z = F32AT(m517Ball, 92);
    if (m517Over == 1) {
        m517Over = 2;
        pbAct(m517Win ? BPM_LAUGH : BPM_HIT, 110, 0.0f, 1.0f);
        HuAudFXPlay(m517Win ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
    }
    if (m517Over == 0) {
        if (v > 0.6f) {
            /* he looks where he wants to go; without the stick, where he slides */
            d = bpDist(bp.sx, bp.sz) > 0.2f ? bpAngle(bp.sx, bp.sz) : bpAngle(F32AT(m517Ball, 112), F32AT(m517Ball, 120));
            pb.rot += bpClamp(bpDiff(d, pb.rot), -12.0f, 12.0f);
            pbMotSet(BPM_WALK, 1, 0.0f, 1.0f);
            if (pb.mdl >= 0) {
                Hu3DMotionSpeedSet(pb.mdl, 0.7f + v * 0.13f);
            }
        }
        else {
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
    else {
        pb.rot += bpClamp(bpDiff(0.0f, pb.rot), -8.0f, 8.0f);
    }
    pbPut();
    BowserModeLiveInfo(0, 15 & ~m517Out);
    BowserModeLiveInfo(1, (s32)(bpClamp(v / 11.67f, 0.0f, 1.0f) * 255.0f));
    BowserModeLiveInfo(2, v >= M517_FAST);
    BowserModeLiveInfo(3, m517Over == 0);
}

#ifdef __cplusplus
}
#endif
