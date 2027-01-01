#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Think Tank (m725), Bowser against four small tanks.
 *
 * Kyle's design:
 *  - a fourth hole on the heroes' side, so all four heroes drive a small tank (3 hits each);
 *  - a big Bowser without a tank starts where MP7's big tank does. He turns and walks slower than the tanks and spits
 *    where he faces, the controls are a tank's: stick = turn and go, A = fire. He takes 15 hits;
 *  - his fireball is bigger than a shell. It burns down the barrel stacks and flies on.
 * The rest is MP7's: 30 seconds, out of hits = out. Bowser wins when all four tanks are gone, the heroes win when he is
 * out of hits or when one of them is left at the end. With no controller synced to the app the computer plays Bowser.
 *
 * MP7's solo player (group 0) is one of the heroes, he is made as the fourth tank. MP7's big tank is still there for
 * its rules, but its models are hidden and Bowser's body stands in its place. The
 * driver in it is a character nobody plays, so that his moves do not run on a hero's body.
 *
 * Read from the recompiled code (m725_recomp.c), s6 = its work: +400 the players' list;
 *  a player: +0 the next one, +9 he won, +12 his controller (-1 computer), +16 where he faces, +24 place, +96 seat,
 *  +100 0 = big tank 1 = small tank, +104 character, +108 which one, +112 hits left, +128 the driver's model,
 *  +140 he blinks, +144 he is out, +192 the big tank (+2 to +10 its models), +200 frames until he can fire;
 *  a shell: +24 place, +52 where it flies, +68 its model.
 * Hooks in m725_recomp.c: 1EF0 (who is made), 9B04 (his driver, spots), 104B8 (the controller), ABB4 and AA50 (his
 * body), 474 (his fireball), A448 (who wins). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

/* tuning (Kyle can change these after playtesting) */
#define HITS 15
#define SIZE 1.6f
#define COOL 36             /* frames between two fireballs */
#define SPOT_X 1010.0f      /* the fourth hole */
#define SPOT_Z 0.0f
#define FIRE_WIDE 75.0f     /* how much wider than a shell he hits, to each side */
#define FIRES 6

static s32 m725State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m725S6;
static u32 m725Solo;
static s32 m725Char;
static s32 m725T;
static s32 m725Out;
static s32 m725Fired;
static s32 m725End;
static HuVecF m725Side;
static struct {
    u32 shot;
    s32 t;
    HuVecF pos;
} m725Fire[FIRES];

s32 m725_BowserOn(void)
{
    s32 i, j;

    if (m725State == 0) {
        m725State = BowserModeMp7Take(725) ? 1 : -1;
        if (m725State > 0) {
            bsInit();
            for (i = 0; i < 8; i++) {
                for (j = 0; j < 4 && GWPlayerCfg[j].character != i; j++) {
                }
                if (j == 4) {
                    break;
                }
            }
            m725Char = i;
        }
    }
    return m725State > 0;
}

/* 9B04: the driver of the big tank */
s32 m725_BowserChar(s32 small, s32 character)
{
    return m725_BowserOn() && !small ? m725Char : character;
}

/* 9B04: where a player's hits are shown */
f32 m725_BowserBoxX(s32 no)
{
    return no * 192.0f;
}

/* 9B04: the fourth tank's hole */
void m725_BowserSpot(u32 player)
{
    if (S32AT(player, 108) == 3) {
        F32AT(player, 24) = SPOT_X;
        F32AT(player, 32) = SPOT_Z;
    }
}

static void m725Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;

    if (m725Solo == 0) {
        return;
    }
    bdBegin(mtx, 0);
    if (!m725End) {
        /* the hole, like the three in the floor */
        bdColor(70, 74, 86, 255);
        bdDisc(SPOT_X, 1.5f, SPOT_Z, 178.0f, 0.0f);
        bdColor(12, 12, 16, 255);
        bdDisc(SPOT_X, 2.5f, SPOT_Z, 158.0f, 0.0f);
    }
    if (m725End || U8AT(m725Solo, 144)) {
        return;
    }
    bdBar(mtx, bb.pos.x, bb.pos.y + 480.0f, bb.pos.z, 240.0f, 26.0f, S32AT(m725Solo, 112) / (f32)HITS, 255, 90, 40);
    bdBegin(mtx, 1);
    for (i = 0; i < FIRES; i++) {
        if (m725Fire[i].shot != 0 && m725T - m725Fire[i].t < 2) {
            bdFireball(mtx, m725Fire[i].pos.x, m725Fire[i].pos.y, m725Fire[i].pos.z, 95.0f, m725T + i * 3);
        }
    }
}

static void m725Hide(void)
{
    u32 tank = U32AT(m725Solo, 192);
    s32 i;

    U8AT(tank, 1) = 1;
    for (i = 2; i <= 10; i += 2) {
        Hu3DModelAttrSet(S16AT(tank, i), HU3D_ATTR_DISPOFF);
    }
    Hu3DModelAttrSet(S16AT(m725Solo, 128), HU3D_ATTR_DISPOFF);
}

/* 1EF0, after all are made */
void m725_BowserSetup(u32 s6, u32 solo)
{
    m725S6 = s6;
    m725Solo = solo;
    S32AT(solo, 12) = -1;
    S32AT(solo, 112) = HITS;
    bbCreate(SIZE, 0.0f, 0);
    bbStepSet(BBS_OFF);
    Hu3DModelCameraSet(bb.mdl, 1);
    bdCreate(m725Draw, 3, 1);
    m725Hide();
    OSReport("m725 bowser: hero %d has the fourth tank\n", bs.seat);
}

s32 m725_BowserIs(u32 player)
{
    return m725_BowserOn() && player == m725Solo;
}

/* 474: a shell of the big tank is his fireball */
void m725_BowserFire(u32 shot)
{
    s32 i, old = 0;

    Hu3DModelAttrSet(S16AT(shot, 68), HU3D_ATTR_DISPOFF);
    for (i = 0; i < FIRES; i++) {
        if (m725Fire[i].shot == shot && m725T - m725Fire[i].t < 3) {
            old = i;
            break;
        }
        if (m725Fire[i].t < m725Fire[old].t) {
            old = i;
        }
    }
    m725Fire[old].shot = shot;
    m725Fire[old].t = m725T;
    m725Fire[old].pos.x = F32AT(shot, 24);
    m725Fire[old].pos.y = F32AT(shot, 28);
    m725Fire[old].pos.z = F32AT(shot, 32);
}

/* 474: the edges of the fireball */
u32 m725_BowserSide(u32 shot, s32 right)
{
    f32 a = F32AT(shot, 52) * 0.017453293f, w = right ? FIRE_WIDE : -FIRE_WIDE;

    m725Side.x = F32AT(shot, 24) + (f32)cos(a) * w;
    m725Side.y = F32AT(shot, 28);
    m725Side.z = F32AT(shot, 32) - (f32)sin(a) * w;
    { static u32 s_; return PpcSyncVec(&s_, &m725Side); }
}

/* the computer: the nearest tank, he keeps some way off */
static void m725Com(void)
{
    u32 p, best = 0;
    f32 d, dist = 100000.0f, want;

    for (p = U32AT(m725S6, 400); p != m725S6 + 400; p = U32AT(p, 0)) {
        if (S32AT(p, 100) != 0 && U8AT(p, 144) == 0) {
            d = bbDist(F32AT(p, 24) - bb.pos.x, F32AT(p, 32) - bb.pos.z);
            if (d < dist) {
                dist = d;
                best = p;
            }
        }
    }
    if (best == 0) {
        return;
    }
    bbComGo(F32AT(best, 24), F32AT(best, 32), 0.0f);
    want = bbAngle(bb.sx, bb.sz);
    if (dist < 700.0f) {
        bb.sx *= 0.2f;
        bb.sz *= 0.2f;
    }
    d = bbDiff(want, bb.rot);
    if (d < 9.0f && d > -9.0f && frandmod(28) == 0) {
        bb.btn = PAD_BUTTON_A;
    }
}

/* 104B8: his stick and button; TRUE = he fires */
s32 m725_BowserInput(u32 stick)
{
    f32 d;

    bbPadRead();
    if (bb.com) {
        m725Com();
    }
    d = bbDist(bb.sx, bb.sz);
    if (d > 1.0f) {
        bb.sx /= d;
        bb.sz /= d;
    }
    F32AT(stick, 0) = bb.sx;
    F32AT(stick, 4) = 0.0f;
    F32AT(stick, 8) = bb.sz;
    m725Fired = (bb.btn & PAD_BUTTON_A) && S32AT(m725Solo, 200) <= 1;
    return m725Fired;
}

/* ABB4, once a frame */
void m725_BowserPut(void)
{
    u32 p;
    s32 alive = 0, out = 0, blink = S32AT(m725Solo, 140);

    m725T++;
    m725Hide();
    if (m725Fired && S32AT(m725Solo, 200) > 1) {
        S32AT(m725Solo, 200) = COOL;
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.6f);
        bb.time = 1;
    }
    m725Fired = 0;
    if (U8AT(m725Solo, 144)) {
        if (!m725Out) {
            m725Out = 1;
            bbShow(1);
            bbMotSet(BBM_HIT, HU3D_MOTATTR_NONE, 0.0f, 1.0f);
            omVibrate(bs.seat, 12, 6, 6);
        }
        else if (++m725Out > 90) {
            bbShow((m725Out & 2) && m725Out < 130);
        }
    }
    else {
        bb.pos.x = F32AT(m725Solo, 24);
        bb.pos.y = F32AT(m725Solo, 28);
        bb.pos.z = F32AT(m725Solo, 32);
        bb.rot = F32AT(m725Solo, 16);
        bbShow(!(blink & 2));
        if (bb.time > 0 && ++bb.time > 22) {
            bb.time = 0;
        }
        if (bb.time == 0) {
            bbMotSet(bbDist(bb.sx, bb.sz) > 0.05f ? BBM_WALK : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.2f);
        }
    }
    bbPut();
    for (p = U32AT(m725S6, 400); p != m725S6 + 400; p = U32AT(p, 0)) {
        if (S32AT(p, 100) != 0 && S32AT(p, 112) > 0) {
            alive |= 1 << S32AT(p, 96);
        }
        else if (S32AT(p, 100) != 0) {
            out |= 1 << S32AT(p, 96);
        }
    }
    BowserModeLiveInfo(0, S32AT(m725Solo, 112));
    BowserModeLiveInfo(1, (S32AT(m725Solo, 200) * 100) / COOL);
    boOut(out);
    BowserModeLiveInfo(2, alive);
    BowserModeLiveInfo(3, blink > 0);
    if (m725T % 120 == 0) {
        OSReport("m725 bowser: hits %d, at %d %d, heroes %x\n", S32AT(m725Solo, 112), (s32)bb.pos.x, (s32)bb.pos.z, alive);
    }
}

/* A448: 1 = the heroes win (or nobody), 0 = Bowser */
s32 m725_BowserHeroes(void)
{
    u32 p;

    m725End = 1;
    for (p = U32AT(m725S6, 400); p != m725S6 + 400; p = U32AT(p, 0)) {
        if (S32AT(p, 100) != 0 && S32AT(p, 112) > 0) {
            return 1;
        }
    }
    U8AT(m725Solo, 9) = S32AT(m725Solo, 112) > 0;
    return S32AT(m725Solo, 112) <= 0;
}

/* AA50, the picture at the end: all five in a row */
void m725_BowserPose(void)
{
    m725T++;
    m725Hide();
    bb.pos.x = -560.0f;
    bb.pos.y = 0.0f;
    bb.pos.z = -200.0f;
    bb.rot = 0.0f;
    bbShow(1);
    bbMotSet(U8AT(m725Solo, 9) ? BBM_LAUGH : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    bbPut();
}

f32 m725_BowserPoseX(s32 no)
{
    return no * 270.0f - 225.0f;
}

#ifdef __cplusplus
}
#endif
