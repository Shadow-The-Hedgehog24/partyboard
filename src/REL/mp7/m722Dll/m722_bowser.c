#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Spray Anything (m722), Bowser on the platform, four cannons around it.
 *
 * Kyle's design, "keep him back": the heroes sit at their cannons and Bowser wants to smash them.
 *  - stick: he walks; A at the edge near a cannon: he smashes it and that hero is out;
 *  - every water ball shoves him the way it flies, harder when that cannon is close, and stops a smash that has only
 *    started. It also fills the bar over his head: full = half speed;
 *  - B: he breathes fire up at the sky for 2 seconds. That dries him, and water does nothing to him, but he stands
 *    still. 8 seconds until the next time.
 * Bowser wins when all four cannons are gone, the heroes win when one is left after 45 seconds. With no controller
 * synced to the app the computer plays Bowser.
 *
 * MP7's solo player (group 0) is one of the heroes: MP7's solo object is not made (a stand-in block has its place), he
 * gets a cannon in his own colour instead, across from the middle one. The team's code goes through lists of any
 * length, so it takes the fourth cannon as it is.
 *
 * Read from the recompiled code (m722_recomp.c), s6 = its work: +32 seconds so far, +36 the game runs, +40 the seats
 *  (solo first), +56 the platform (+76 its plane, it tilts), +60 the players (+4 model), +76 the solo, +80 the three
 *  cannons, +272 how far out they are (485);
 *  a cannon: +16 place, +68 when it can shoot again, +72 where it slides, +84 stunned until, +88 it shoots, +116 the
 *  player, +148 +152 +156 its models; a ball of water: +28 it is gone, +32 place, +44 how far it flies in a frame.
 * Hooks in m722_recomp.c: A80 (who is made), 1328 (time, end, winners), 3BA8 (water on Bowser), CD84 (a smashed
 * cannon does nothing), 1220 (every frame). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

/* tuning (Kyle can change these after playtesting) */
#define GAME_SECONDS 45
#define WALK 4.4f
#define EDGE 285.0f
#define REACH 250.0f        /* from him to the cannon */
#define SMASH_HIT 22        /* frames until his fist comes down */
#define SMASH_LONG 50
#define SHOVE_NEAR 21.0f
#define SHOVE_FAR 11.0f
#define WET 0.15f           /* of the bar, for one ball */
#define DRY_LONG 120
#define DRY_COOL 480

static s32 m722State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m722S6;
static s16 m722Id[3];
static u32 m722Four;       /* the fourth cannon */
static u32 m722Solo[64];   /* stands in for MP7's solo object */
static f32 m722Wet;
static s32 m722Dry;        /* > 0 breathing fire, < 0 frames until he can again */
static s32 m722Smash;
static s32 m722Aim;
static s32 m722Out[4];     /* frames since the cannon was smashed */
static HuVecF m722OutPos[4];
static s32 m722Seat[4];
static s32 m722T;
static s32 m722Tries;

s32 m722_BowserOn(void)
{
    if (m722State == 0) {
        m722State = BowserModeMp7Take(722) ? 1 : -1;
        if (m722State > 0) {
            bsInit();
        }
    }
    return m722State > 0;
}

s32 m722_BowserTime(void)
{
    return m722_BowserOn() ? GAME_SECONDS : 30;
}

static u32 m722IdPpc;
static u32 m722SoloPpc;
u32 m722_BowserId(s32 i)
{
    { uint32_t a_ = PpcBufAddr(&m722IdPpc, 16u); m722Id[i] = -1; S16AT(a_, i * 2) = -1; return a_ + (uint32_t)i * 2u; }
}

u32 m722_BowserIdAt(s32 i)
{
    PpcBufAddr(&m722IdPpc, 16u); S16AT(m722IdPpc, i * 2) = m722Id[i]; return m722IdPpc + (uint32_t)i * 2u;
}

u32 m722_BowserGun(s32 i)
{
    return i == 3 ? m722Four : U32AT(m722S6, 80 + i * 4);
}

s32 m722_BowserSeat(s32 i)
{
    return m722Seat[i];
}

s32 m722_BowserAlive(void)
{
    return !m722Out[0] || !m722Out[1] || !m722Out[2] || !m722Out[3];
}

s32 m722_BowserOver(void)
{
    return m722_BowserOn() && !m722_BowserAlive();
}

static f32 m722Floor(f32 x, f32 z)
{
    u32 plane = U32AT(m722S6, 56) + 76;

    if (F32AT(plane, 4) < 0.1f) {
        return 0.0f;
    }
    return -(F32AT(plane, 0) * x + F32AT(plane, 8) * z + F32AT(plane, 12)) / F32AT(plane, 4);
}

static void m722Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, t;
    f32 y;

    if (m722S6 == 0) {
        return;
    }
    bdBegin(mtx, 0);
    if (U8AT(m722S6, 36)) {
        bdBar(mtx, bb.pos.x, bb.pos.y + 330.0f, bb.pos.z, 170.0f, 20.0f, m722Wet, 40, 140, 255);
        if (m722Aim >= 0) {
            u32 gun = m722_BowserGun(m722Aim);

            bdColor(255, 70, 20, (m722T & 8) ? 220 : 110);
            bdRing(F32AT(gun, 16), F32AT(gun, 20) + 4.0f, F32AT(gun, 24), 95.0f, 112.0f);
        }
    }
    bdBegin(mtx, 1);
    if (m722Dry > 0) {
        for (i = 0; i < 9; i++) {
            t = (m722T * 14 + i * 47) % 420;
            y = bb.pos.y + 215.0f + t;
            bdFireball(mtx, bb.pos.x + (f32)sin(m722T * 0.3 + i * 2.1) * t * 0.12f, y, bb.pos.z + (f32)cos(m722T * 0.26 + i * 1.7) * t * 0.12f,
                16.0f + t * 0.09f, m722T + i);
        }
    }
    for (i = 0; i < 4; i++) {
        if (m722Out[i] > 0 && m722Out[i] < 30) {
            bdColor(255, 190, 80, 220 - m722Out[i] * 7);
            bdBall(mtx, m722OutPos[i].x, m722OutPos[i].y + 60.0f, m722OutPos[i].z, 40.0f + m722Out[i] * 7.0f);
            bdRing(m722OutPos[i].x, m722OutPos[i].y + 8.0f, m722OutPos[i].z, 60.0f + m722Out[i] * 9.0f, 90.0f + m722Out[i] * 9.0f);
        }
    }
}

/* A80, after MP7 made its three cannons and we made the fourth */
void m722_BowserSetup(u32 s6, u32 player, u32 gun)
{
    s32 i;

    m722S6 = s6;
    m722Four = gun;
    U32AT(s6, 60) = player;
    U32AT(s6, 76) = PpcBufAddr(&m722SoloPpc, sizeof(m722Solo));
    memset(PpcMemPtr(m722SoloPpc, sizeof(m722Solo)), 0, sizeof(m722Solo));
    F32AT(gun, 16) = F32AT(gun, 56) = 0.0f;
    F32AT(gun, 20) = F32AT(gun, 60) = 0.0f;
    F32AT(gun, 24) = F32AT(gun, 64) = F32AT(s6, 272);
    for (i = 0; i < 4; i++) {
        m722Seat[i] = S32AT(s6, 40 + ((i + 1) & 3) * 4);
    }
    bbCreate(1.0f, WALK, 0);
    Hu3DModelCameraSet(bb.mdl, 6);
    bdCreate(m722Draw, 2, 4);
    m722Aim = -1;
    OSReport("m722 bowser: hero %d has the fourth cannon\n", m722Seat[3]);
}

/* CD84: TRUE = smashed, MP7 leaves it alone */
s32 m722_BowserGone(u32 gun)
{
    s32 i;

    if (!m722_BowserOn() || m722S6 == 0) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (m722Out[i] && m722_BowserGun(i) == gun) {
            U8AT(gun, 88) = 0;
            F32AT(gun, 72) = 0.0f;
            return 1;
        }
    }
    return 0;
}

/* 3BA8, every ball of water in the air; TRUE = it hit him */
s32 m722_BowserWater(u32 ball)
{
    f32 dx = F32AT(ball, 32) - bb.pos.x, dy = F32AT(ball, 36) - bb.pos.y, dz = F32AT(ball, 40) - bb.pos.z;
    f32 vx = F32AT(ball, 44), vz = F32AT(ball, 52), v = bbDist(vx, vz), push;
    s32 i;

    if (U8AT(ball, 28) || dy < -40.0f || dy > 275.0f || bbDist(dx, dz) > 115.0f) {
        return 0;
    }
    if (m722Dry > 0) {
        return 1;
    }
    /* how far the nearest cannon behind it is */
    push = 800.0f;
    for (i = 0; i < 4; i++) {
        u32 gun = m722_BowserGun(i);
        f32 d = bbDist(F32AT(gun, 16) - bb.pos.x, F32AT(gun, 24) - bb.pos.z);

        if (!m722Out[i] && d < push && (F32AT(gun, 16) - bb.pos.x) * vx + (F32AT(gun, 24) - bb.pos.z) * vz < 0.0f) {
            push = d;
        }
    }
    push = (push - 200.0f) / 600.0f;
    push = push < 0.0f ? 0.0f : (push > 1.0f ? 1.0f : push);
    push = SHOVE_NEAR + (SHOVE_FAR - SHOVE_NEAR) * push;
    if (v > 0.1f) {
        bb.shoveX = vx / v * push;
        bb.shoveZ = vz / v * push;
    }
    m722Wet = m722Wet + WET > 1.0f ? 1.0f : m722Wet + WET;
    if (m722Smash > 0 && m722Smash < SMASH_HIT) {
        m722Smash = 0;
        bbStepSet(BBS_WALK);
    }
    return 1;
}

static void m722KnockOut(s32 i)
{
    u32 gun = m722_BowserGun(i);

    m722Out[i] = 1;
    boOut(1 << m722Seat[i]);
    m722OutPos[i].x = F32AT(gun, 16);
    m722OutPos[i].y = F32AT(gun, 20);
    m722OutPos[i].z = F32AT(gun, 24);
    Hu3DModelAttrSet(S16AT(U32AT(gun, 148), 0), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(S16AT(U32AT(gun, 152), 0), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(S16AT(U32AT(gun, 156), 0), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(S16AT(U32AT(gun, 116), 4), HU3D_ATTR_DISPOFF);
    F32AT(gun, 20) = -5000.0f; /* the others' water goes through */
    omVibrate((s16)m722Seat[i], 24, 12, 0);
    HuAudFXPlay(1469);
    OSReport("m722 bowser: the cannon of hero %d is gone\n", m722Seat[i]);
}

/* the cannon he can reach, -1 = none */
static s32 m722Near(f32 reach)
{
    s32 i, best = -1;
    f32 d;

    for (i = 0; i < 4; i++) {
        u32 gun = m722_BowserGun(i);

        d = bbDist(F32AT(gun, 16) - bb.pos.x, F32AT(gun, 24) - bb.pos.z);
        if (!m722Out[i] && d < reach) {
            reach = d;
            best = i;
        }
    }
    return best;
}

static void m722Com(void)
{
    s32 n = m722Near(5000.0f);

    if (n < 0) {
        return;
    }
    if (m722Tries > 150) {
        /* that one keeps him away: the next */
        do {
            n = frandmod(4);
        } while (m722Out[n]);
        if (m722Tries > 330) {
            m722Tries = 0;
        }
        n = m722Out[(m722T / 180) & 3] ? n : ((m722T / 180) & 3);
    }
    m722Tries++;
    bbComGo(F32AT(m722_BowserGun(n), 16), F32AT(m722_BowserGun(n), 24), 60.0f);
    if (m722Aim >= 0 && frandmod(12) == 0) {
        bb.btn = PAD_BUTTON_A;
        m722Tries = 0;
    }
    if (m722Wet > 0.75f && m722Aim < 0 && frandmod(30) == 0) {
        bb.btn = PAD_BUTTON_B;
    }
}

/* 1220, every frame */
void m722_BowserMain(void)
{
    s32 i, k;
    f32 d;
    u32 plane;

    if (!m722_BowserOn() || m722S6 == 0) {
        return;
    }
    m722T++;
    for (i = 0; i < 4; i++) {
        m722Out[i] += m722Out[i] > 0;
    }
    bbPadRead();
    if (U8AT(m722S6, 36) == 0) {
        bb.sx = bb.sz = 0.0f;
        bb.btn = 0;
        m722Smash = 0;
        m722Dry = 0;
        if (m722T > 600 && bb.step != BBS_OFF && !m722_BowserAlive()) {
            bbStepSet(BBS_OFF);
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    else if (bb.com) {
        m722Com();
    }
    bb.speed = WALK * (1.0f - 0.5f * m722Wet);
    if (m722Dry < 0) {
        m722Dry++;
    }
    else if (m722Dry > 0) {
        m722Wet -= 1.0f / DRY_LONG;
        m722Wet = m722Wet < 0.0f ? 0.0f : m722Wet;
        bb.sx = bb.sz = 0.0f;
        bb.btn = 0;
        if (--m722Dry == 0) {
            m722Dry = -DRY_COOL;
            bbStepSet(BBS_WALK);
        }
    }
    m722Aim = m722Smash ? -1 : m722Near(REACH);
    if (m722Smash > 0) {
        m722Smash++;
        bb.sx = bb.sz = 0.0f;
        if (m722Smash == SMASH_HIT) {
            i = m722Near(REACH + 30.0f);
            if (i >= 0) {
                m722KnockOut(i);
            }
        }
        if (m722Smash >= SMASH_LONG) {
            m722Smash = 0;
            bbStepSet(BBS_WALK);
        }
    }
    else if (m722Dry <= 0 && (bb.btn & PAD_BUTTON_A) && m722Aim >= 0) {
        m722Smash = 1;
        bb.rot = bbAngle(F32AT(m722_BowserGun(m722Aim), 16) - bb.pos.x, F32AT(m722_BowserGun(m722Aim), 24) - bb.pos.z);
        bbStepSet(BBS_PUNCH);
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 6.0f, 1.0f);
    }
    else if (m722Dry == 0 && (bb.btn & PAD_BUTTON_B)) {
        m722Dry = DRY_LONG;
        bb.shoveX = bb.shoveZ = 0.0f;
        bbStepSet(BBS_PUNCH);
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        Mp7HuAudFXPlay(1443);
    }
    if (bb.step == BBS_PUNCH) {
        bb.time = 1; /* these two end here, not in bbPlay */
    }
    plane = U32AT(m722S6, 56) + 76;
    if (m722Dry <= 0 && U8AT(m722S6, 36)) {
        bb.pos.x += F32AT(plane, 0) * 6.0f;
        bb.pos.z += F32AT(plane, 8) * 6.0f;
    }
    d = bbDist(bb.pos.x, bb.pos.z);
    if (d > EDGE) {
        bb.pos.x *= EDGE / d;
        bb.pos.z *= EDGE / d;
    }
    bb.pos.y = m722Floor(bb.pos.x, bb.pos.z);
    bbPlay(bb.pos.y, 1);
    d = bbDist(bb.pos.x, bb.pos.z);
    if (d > EDGE) {
        bb.pos.x *= EDGE / d;
        bb.pos.z *= EDGE / d;
    }
    bb.pos.y = m722Floor(bb.pos.x, bb.pos.z);
    bbPut();
    for (i = k = 0; i < 4; i++) {
        k |= m722Out[i] ? 0 : 1 << m722Seat[i];
    }
    BowserModeLiveInfo(0, (s32)(m722Wet * 100.0f));
    BowserModeLiveInfo(1, m722Dry > 0 ? 100 : (59 - m722Dry) / 60);
    BowserModeLiveInfo(2, k);
    BowserModeLiveInfo(3, m722Aim >= 0);
    if (m722T % 120 == 0) {
        OSReport("m722 bowser: at %d %d, wet %d, in %x\n", (s32)bb.pos.x, (s32)bb.pos.z, (s32)(m722Wet * 100.0f), k);
    }
}

#ifdef __cplusplus
}
#endif
