#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Monty's Revenge (m749), the hammer moles are Bowser and two Koopa Kids.
 *
 * The heroes play as in MP7: they look out of the holes (A) for as long as they dare. The first mole is Bowser: he walks
 * between the holes with the stick, slower than the moles, and A swings his hammer; whom he hits is out, also a hero
 * who still lies stunned. The other two moles are Koopa Kids with the moles' own play: their hits only stun. The heroes'
 * times above ground count together: a minute before the 30 seconds are over beats Bowser. With no controller synced to
 * the app the computer plays him.
 *
 * Read from the recompiled code (m749_recomp.c):
 *  the world m749_s6 + 0: +16 the winners' seats, +32 how many, +36 the four heroes, +76 the three moles, +92 how many
 *   holes, +96 their places (12 bytes each);
 *  a hero: +44 seat, +52 place, +96 his frames above ground, +112 he lies stunned, +116 his hole, +120 0 down, 1 up, 2 on
 *   his way down, 3 hit; m749_f1_DC58 hits him;
 *  a mole: +16 model, +32 number, +36 place, +48 turn, +64 his hammer, +96 1 walks, 2 swings;
 *  m749_s6 + 36 the times on the screen: +48 the four times.
 * Hooks in m749_recomp.c: m749_BowserStart, m749_BowserStop and m749_BowserJingle (5450), m749_BowserDone (57A8),
 * m749_BowserMole and m749_BowserHit (9F28), m749_BowserOut (DE4C), m749_BowserResult (57FC). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#define KID_MAX 2
#include "../m757Dll/bowser_kid.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 1.0f
#define SPEED 6.0f      /* a mole 8.3 */
#define NEED 3600       /* the heroes' frames above ground together: 60 seconds */
#define GAME_FRAMES 1800
#define HOLE 95.0f      /* how near to a hole he can stand */
#define AHEAD 125.0f    /* where his hammer comes down */
#define REACH 110.0f
#define SWING_HIT 16
#define SWING_END 40
#define SWING_COOL 25
#define EDGE_X 580.0f
#define EDGE_BACK -330.0f
#define EDGE_FRONT 560.0f

extern u8 m749_GwPlayer7[];

static s32 m749State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m749S6;
static s32 m749Made;
static s32 m749Play;
static s32 m749T;
static s32 m749Swing;    /* frame of a swing, 0 = none */
static s32 m749Cool;
static s32 m749Lost[4];
static s32 m749Checked;  /* heroes this swing has been held against */
static u32 m749Last;
static s32 m749Won;
static s32 m749Wait;
static s16 m749Hammer[3];
static s32 m749KidSwing[2];

s32 m749_BowserOn(void)
{
    if (m749State == 0) {
        m749State = BowserModeMp7Take(749) ? 1 : -1;
    }
    return m749State > 0;
}

static u32 m749World(void)
{
    return U32AT(m749S6, 0);
}

static u32 m749Hero(s32 i)
{
    return U32AT(m749World(), 36 + i * 4);
}

static s32 m749Frames(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += S32AT(m749Hero(i), 96);
    }
    return n;
}

static s32 m749Alive(void)
{
    s32 i, mask = 0;

    for (i = 0; i < 4; i++) {
        if (!m749Lost[i]) {
            mask |= 1 << i;
        }
    }
    return mask;
}

static void m749Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 full;

    if (!m749Play) {
        return;
    }
    full = m749Frames() / (f32)NEED;
    bdBegin(mtx, 0);
    bdBar(mtx, 0.0f, 260.0f, -430.0f, 620.0f, 40.0f, full, 60, 220, 70);
}

/* a hammer over somebody's right hand; swing 0 = up, 1 = down on the ground in front of him */
static void m749HammerPut(s32 n, f32 x, f32 y, f32 z, f32 rot, f32 swing, f32 side, f32 scale)
{
    f32 a = rot * 3.14159265f / 180.0f;

    if (m749Hammer[n] < 0) {
        return;
    }
    x += (f32)(sin(a) * (20.0f + 40.0f * swing) - cos(a) * side);
    z += (f32)(cos(a) * (20.0f + 40.0f * swing) + sin(a) * side);
    Hu3DModelPosSet(m749Hammer[n], x, y, z);
    Hu3DModelRotSet(m749Hammer[n], -25.0f + 115.0f * swing, rot, 0.0f);
    Hu3DModelScaleSet(m749Hammer[n], scale, scale, scale);
}

static void m749Make(void)
{
    s32 i;
    u32 mole;

    m749Made = 1;
    bbCreate(SCALE, SPEED, 0);
    kidCreate(2, 1.0f);
    for (i = 0; i < 3; i++) {
        mole = U32AT(m749World(), 76 + i * 4);
        m749Hammer[i] = S16AT(mole, 64);
        Hu3DModelHookReset(S16AT(mole, 16));
        Hu3DModelAttrReset(m749Hammer[i], HU3D_ATTR_DISPOFF);
        Hu3DModelLayerSet(m749Hammer[i], 2);
        if (i > 0) {
            kidShow(i - 1, 1);
        }
    }
    bdCreate(m749Draw, 5, 1);
    OSReport("m749 bowser: made, computer %d\n", bb.com);
}

/* F790: the clock starts */
void m749_BowserStart(void)
{
    if (!m749_BowserOn()) {
        return;
    }
    m749Play = 1;
    m749T = 0;
    m749Wait = 60;
    bbStepSet(BBS_WALK);
}

/* 57A8: TRUE = the game is over before its time */
s32 m749_BowserDone(void)
{
    if (m749State <= 0 || !m749Play) {
        return FALSE;
    }
    return m749Frames() >= NEED || m749Alive() == 0;
}

/* 5450: after the last frame */
void m749_BowserStop(void)
{
    if (m749State <= 0) {
        return;
    }
    m749Won = m749Frames() >= NEED;
    m749Play = 0;
    bbStepSet(BBS_OFF);
    bbMotSet(m749Won ? BBM_HIT : BBM_IDLE, m749Won ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    OSReport("m749 bowser: end, %d frames together, heroes left %x\n", m749Frames(), m749Alive());
}

/* DE4C: he stays under the ground */
s32 m749_BowserOut(u32 hero)
{
    return m749State > 0 && m749Play && m749Lost[S32AT(hero, 44)];
}

/* the computer: to the hero who has been up near him */
static void m749Com(void)
{
    s32 i, best = -1;
    u32 hero;
    f32 dx, dz, d, near = 100000.0f;

    if (m749Wait > 0) {
        m749Wait--;
        return;
    }
    for (i = 0; i < 4; i++) {
        hero = m749Hero(i);
        if (m749Lost[i] || S32AT(hero, 120) == 0) {
            continue;
        }
        d = bbDist(F32AT(hero, 52) - bb.pos.x, F32AT(hero, 60) - bb.pos.z);
        if (d < near) {
            near = d;
            best = i;
        }
    }
    if (best < 0) {
        return;
    }
    hero = m749Hero(best);
    dx = F32AT(hero, 52) - bb.pos.x;
    dz = F32AT(hero, 60) - bb.pos.z;
    if (near > 150.0f) {
        bbComGo(F32AT(hero, 52), F32AT(hero, 60), 10.0f);
    }
    else if (fabs(bbDiff(bbAngle(dx, dz), bb.rot)) > 20.0f) {
        bb.sx = dx / near * 0.1f;
        bb.sz = dz / near * 0.1f;
    }
    else if (m749Cool == 0) {
        bb.btn |= PAD_BUTTON_A;
        m749Wait = 20 + frandmod(50);
    }
}

/* not over a hole, not off the field */
static void m749Keep(void)
{
    s32 i, n = S32AT(m749World(), 92);
    uint32_t hole;
    f32 dx, dz, d;

    for (i = 0; i < n; i++) {
        hole = U32AT(m749World(), 96) + (uint32_t)i * 12u;
        dx = bb.pos.x - F32AT(hole, 0);
        dz = bb.pos.z - F32AT(hole, 8);
        d = bbDist(dx, dz);
        if (d < HOLE && d > 0.5f) {
            bb.pos.x = F32AT(hole, 0) + dx / d * HOLE;
            bb.pos.z = F32AT(hole, 8) + dz / d * HOLE;
        }
    }
    if (bb.pos.x > EDGE_X) {
        bb.pos.x = EDGE_X;
    }
    if (bb.pos.x < -EDGE_X) {
        bb.pos.x = -EDGE_X;
    }
    if (bb.pos.z > EDGE_FRONT) {
        bb.pos.z = EDGE_FRONT;
    }
    if (bb.pos.z < EDGE_BACK) {
        bb.pos.z = EDGE_BACK;
    }
}

static f32 m749Down(s32 t)
{
    if (t <= 0) {
        return 0.0f;
    }
    if (t < 10) {
        return -0.35f * (t / 10.0f);
    }
    if (t < SWING_HIT) {
        return -0.35f + 1.35f * ((t - 10) / (f32)(SWING_HIT - 10));
    }
    if (t < 26) {
        return 1.0f;
    }
    return 1.0f - (t - 26) / (f32)(SWING_END - 26);
}

static void m749BowserPlay(u32 mole)
{
    bbPadRead();
    if (bb.com) {
        m749Com();
    }
    if (m749Cool > 0) {
        m749Cool--;
    }
    if (m749Swing > 0) {
        if (++m749Swing >= SWING_END) {
            m749Swing = 0;
            m749Cool = SWING_COOL;
            bbStepSet(BBS_WALK);
        }
    }
    else if ((bb.btn & PAD_BUTTON_A) && m749Cool == 0) {
        m749Swing = 1;
        m749Checked = 0;
        bbStepSet(BBS_OFF);
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 2.0f, 1.2f);
        Mp7HuAudFXPlay(1650);
    }
    if (m749Swing == 0) {
        bbPlay(0.0f, 1);
    }
    m749Keep();
    F32AT(mole, 36) = bb.pos.x;
    F32AT(mole, 40) = 0.0f;
    F32AT(mole, 44) = bb.pos.z;
    F32AT(mole, 52) = bb.rot;
    m749T++;
    BowserModeLiveInfo(0, m749Frames() / 60);
    BowserModeLiveInfo(1, m749Alive());
    BowserModeLiveInfo(2, m749T < GAME_FRAMES ? (GAME_FRAMES - m749T + 59) / 60 : 0);
    BowserModeLiveInfo(3, m749Swing > 0 || m749Cool > 0);
    if (m749T % 120 == 0) {
        OSReport("m749 bowser: at %d %d, heroes %d of %d frames, left %x\n", (s32)bb.pos.x, (s32)bb.pos.z, m749Frames(), NEED,
            m749Alive());
    }
}

/* 9F28: every mole, every frame. TRUE = it is Bowser and he has moved himself */
s32 m749_BowserMole(u32 mole, u32 s6)
{
    s32 n = S32AT(mole, 32);
    s32 k = n - 1;
    s32 play;
    f32 dx, dz;

    if (!m749_BowserOn()) {
        return FALSE;
    }
    m749S6 = s6;
    if (!m749Made) {
        if (U32AT(m749World(), 76) == 0 || U32AT(m749World(), 80) == 0 || U32AT(m749World(), 84) == 0) {
            return FALSE;
        }
        m749Make();
    }
    Hu3DModelAttrSet(S16AT(mole, 16), HU3D_ATTR_DISPOFF);
    if (n == 0) {
        play = m749Play;
        if (play) {
            m749BowserPlay(mole);
        }
        else {
            /* MP7 walks him in and out */
            dx = F32AT(mole, 36) - bb.pos.x;
            dz = F32AT(mole, 44) - bb.pos.z;
            bb.pos = VECAT(mole, 36);
            bb.rot = F32AT(mole, 52);
            if (!m749Won) {
                bbMotSet(bbDist(dx, dz) > 1.0f ? BBM_WALK : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.3f);
            }
        }
        if (m749Won) {
            bbShow(0);
            Hu3DModelAttrSet(m749Hammer[0], HU3D_ATTR_DISPOFF);
            for (k = 0; k < 2; k++) {
                kidShow(k, 0);
                Hu3DModelAttrSet(m749Hammer[k + 1], HU3D_ATTR_DISPOFF);
            }
        }
        bbPut();
        m749HammerPut(0, bb.pos.x, bb.pos.y + 130.0f - 60.0f * m749Down(m749Swing), bb.pos.z, bb.rot, m749Down(m749Swing), 70.0f, 1.5f);
        return play;
    }
    /* a Koopa Kid where the mole is; he hops when it walks and swings when it swings */
    dx = F32AT(mole, 36) - kid[k].pos.x;
    dz = F32AT(mole, 44) - kid[k].pos.z;
    kid[k].pos = VECAT(mole, 36);
    kid[k].rot = F32AT(mole, 52);
    if (bbDist(dx, dz) > 1.0f || kid[k].hop > 0.0f) {
        kid[k].hop += 0.07f;
        if (kid[k].hop >= 1.0f) {
            kid[k].hop = 0.0f;
        }
    }
    if (S32AT(mole, 96) == 2) {
        if (m749KidSwing[k] < SWING_END - 1) {
            m749KidSwing[k]++;
        }
    }
    else {
        m749KidSwing[k] = 0;
    }
    kidPut(k);
    /* the mole's hammer comes down in frame 23 */
    m749HammerPut(n, kid[k].pos.x, kid[k].pos.y + 85.0f - 45.0f * m749Down(m749KidSwing[k] - 7), kid[k].pos.z, kid[k].rot,
        m749Down(m749KidSwing[k] - 7), 40.0f, 1.0f);
    return FALSE;
}

/* 9F28: the next hero under his hammer, for the game's own hit; 0 = no more */
u32 m749_BowserHit(void)
{
    s32 i, seat;
    u32 hero;
    f32 a, x, z;

    if (m749Last) {
        /* the one before: the game has taken the hit */
        seat = S32AT(m749Last, 44);
        if (S32AT(m749Last, 120) == 3 && !m749Lost[seat]) {
            m749Lost[seat] = 1;
            boOut(1 << seat);
            OSReport("m749 bowser: hero %d is out\n", seat);
        }
        m749Last = 0;
    }
    if (m749Swing < SWING_HIT || m749Swing > SWING_HIT + 3) {
        return 0;
    }
    a = bb.rot * 3.14159265f / 180.0f;
    x = bb.pos.x + (f32)sin(a) * AHEAD;
    z = bb.pos.z + (f32)cos(a) * AHEAD;
    for (i = 0; i < 4; i++) {
        hero = m749Hero(i);
        if ((m749Checked & (1 << i)) || m749Lost[i] || S32AT(hero, 120) == 0) {
            continue;
        }
        if (bbDist(F32AT(hero, 52) - x, F32AT(hero, 60) - z) < REACH) {
            m749Checked |= 1 << i;
            m749Last = hero;
            return hero; /* one who lies stunned is not hit twice by the game, but he is out now too */
        }
    }
    return 0;
}

/* 57FC: who has won: all four, or nobody (= Bowser has). TRUE = n is a winner */
s32 m749_BowserResult(s32 n)
{
    if (n == 0) {
        s32 i;

        for (i = 0; i < 4; i++) {
            S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = m749Won ? 10 : 0;
        }
        if (m749Won && S32AT(U32AT(m749S6, 36), 48) == 0) {
            S32AT(U32AT(m749S6, 36), 48) = 1; /* four winners count for MP7 only with a time */
        }
        if (!m749Won) {
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    return m749Won;
}

/* 5450: the tune of the end */
s32 m749_BowserJingle(s32 tune)
{
    if (m749State <= 0) {
        return tune;
    }
    return m749Won ? 104 : 105;
}

#ifdef __cplusplus
}
#endif
