#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Easy Pickings (m728), Bowser digs against four heroes.
 *
 * Two mines side by side, Bowser alone in the left one and all four heroes in the right one. Kyle's design:
 *  - Bowser breaks rocks with his fist, one punch each;
 *  - the dark rocks nobody can break in Mario Party 7: three punches of Bowser's break one, gold worth 5 inside
 *    (only in his mine, the heroes' picks still bounce off theirs);
 *  - Z (or L / R): two Koopa Kids run into the heroes' mine for 5 seconds and dig for Bowser, 12 seconds
 *    between two calls. A hero who hits a Kid with his pick gets everything the Kid dug up; what the Kids carry
 *    home counts for Bowser.
 * More points at the end win, as in Mario Party 7. With no controller synced to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0): he is hidden until the start and then plays as the fourth of
 * the team; Bowser is a body of our own (bowser_body.h) that breaks MP7's rocks by the game's own rules.
 *
 * Read from the recompiled code (m728_recomp.c), s6 = m728_s6:
 *  players *(s6 + 0x18 + 4 i): +0 MGPLAYER, +4 x y z, +32 won, +34 number, +36 place (0 solo, 1-3), +38 side (0 left,
 *   1 right), +40 character, +52 2 = swinging, +54 frames of it (18 = the pick lands);
 *  the mine *(s6 + 68): +0 rocks, +2 dark rocks, +4 rocks left per side, +8 gold left, +12 points per side, +16 rocks and
 *   +20 dark rocks, 60 bytes each: +0 there (per side), +4 collision, +8 x y z, +20 turn, +32 model, +36 floor, +40
 *   bursting, +44 its gem, +52 hits, +56 0 empty 1 gem 2 gold (3 points); +24 the burst, +26 + 2 n the gems, +56 time;
 *  s6 + 18 who won (0 left, 1 right, 2 nobody), + 72 .. 84 a mine's borders, + 88 half a rock; s5 + 0x414 the scores.
 * Hooks in m728_recomp.c: m728_BowserMain (37F4, every frame), m728_BowserIntro (4C44), m728_BowserTeam (689C, a
 * player's frame), m728_BowserLineup (7A78), m728_BowserWin (9EC). */
#include "../m757Dll/bowser_body.h"
#define KID_MAX 2
#include "../m757Dll/bowser_kid.h"
#include "mp7/mgscore.h"

#define SCALE 0.8f
#define BODY 72.0f        /* half of him, against the rocks */
#define DARK_HITS 3
#define DARK_GOLD 5
#define KIDS_STAY 300
#define KIDS_COOL 720
#define KID_DIG 60        /* a Kid's work on one rock */
#define KID_SPEED 9.0f

#define MINE(s6) U32AT(s6, 68)
#define PLAYER(s6, i) U32AT(s6, 0x18 + (i) * 4)
#define ROCK(g, i) (U32AT(g, 16) + (i) * 60)
#define DARK(g, i) (U32AT(g, 20) + (i) * 60)
#define ACT(p) ((PpcEraPlayerToNative(U32AT(p, 0)))->actor)

extern u8 m728_GwPlayer7[];

static s32 m728State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m728Made;
static s32 m728Four = -1;    /* MP7's solo player, the heroes' fourth */
static s32 m728Joined;
static s32 m728DarkHit[8];
static s16 m728DarkGem[8];
static s32 m728DarkT[8];
static s32 m728Hit;          /* this punch has hit something */
static s32 m728KidsT;        /* frames the Kids stay */
static s32 m728KidsCool;
static s32 m728ComT;
static s32 m728LogT;
static u32 m728S5;

static s32 m728BowserOn(void)
{
    if (m728State == 0) {
        m728State = BowserModeMp7Take(728) ? 1 : -1;
    }
    return m728State > 0;
}

static void m728Score(u32 g, s32 side, s32 points)
{
    U16AT(g, 12 + side * 2) = S16AT(g, 12 + side * 2) + points;
    if (U32AT(m728S5, 0x414 + side * 4)) {
        MgScoreValueIntSet(PpcEraScoreToNative(U32AT(m728S5, 0x414 + side * 4)), S16AT(g, 12 + side * 2));
    }
}

/* a model that plays once where the rock was */
static s16 m728Once(s16 from, u32 rock, s32 side)
{
    s16 mdl = Hu3DModelLink(from);

    Hu3DModelPosSet(mdl, F32AT(rock, 8), F32AT(rock, 12), F32AT(rock, 16));
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelCameraSet(mdl, side + 1);
    return mdl;
}

/* a rock breaks as under a pick. keep = whoever breaks it carries the gem: the points, no gem shown */
static s32 m728Break(u32 g, u32 rock, s32 side, s32 keep)
{
    s32 kind = U16AT(rock, 56 + side * 2);
    s32 points = kind == 2 ? 3 : kind;

    U16AT(rock, 52 + side * 2) = 3;
    S16AT(rock, 40 + side * 2) = m728Once(S16AT(g, 24), rock, side);
    if (keep) {
        if (kind == 2) {
            S16AT(g, 8 + side * 2) -= 1;
        }
        U16AT(rock, 56 + side * 2) = 0;
    }
    else if (kind > 0) {
        S16AT(rock, 44 + side * 2) = m728Once(S16AT(g, 26 + (kind - 1) * 2), rock, side);
    }
    MgActorColMapMaskSet(S16AT(rock, 4 + side * 2), 0);
    Hu3DModelAttrSet(S16AT(rock, 32 + side * 2), HU3D_ATTR_DISPOFF);
    U16AT(rock, side * 2) = 0;
    Mp7HuAudFXPlay(1489);
    return points;
}

/* Bowser among the rocks of his mine */
static void m728Solid(u32 s6, u32 g)
{
    s32 i, n, k;
    u32 rock;
    f32 dx, dz, r = BODY + F32AT(s6, 88) - 10.0f;

    for (k = 0; k < 2; k++) {
        n = k ? S16AT(g, 2) : S16AT(g, 0);
        for (i = 0; i < n; i++) {
            rock = k ? DARK(g, i) : ROCK(g, i);
            if (k ? (i < 8 && m728DarkHit[i] >= DARK_HITS) : U16AT(rock, 0) == 0) {
                continue;
            }
            dx = bb.pos.x - F32AT(rock, 8);
            dz = bb.pos.z - F32AT(rock, 16);
            if (dx >= r || dx <= -r || dz >= r || dz <= -r) {
                continue;
            }
            if ((dx < 0.0f ? -dx : dx) > (dz < 0.0f ? -dz : dz)) {
                bb.pos.x = F32AT(rock, 8) + (dx < 0.0f ? -r : r);
            }
            else {
                bb.pos.z = F32AT(rock, 16) + (dz < 0.0f ? -r : r);
            }
        }
    }
    bb.pos.x = bb.pos.x < F32AT(s6, 84) ? F32AT(s6, 84) : (bb.pos.x > F32AT(s6, 80) ? F32AT(s6, 80) : bb.pos.x);
    bb.pos.z = bb.pos.z < F32AT(s6, 76) ? F32AT(s6, 76) : (bb.pos.z > F32AT(s6, 72) ? F32AT(s6, 72) : bb.pos.z);
}

/* the rock his fist meets */
static void m728Punch(u32 s6, u32 g)
{
    s32 i, k, n;
    f32 x = bb.pos.x + (f32)sin(bb.rot * 0.0174533f) * (BODY + 70.0f);
    f32 z = bb.pos.z + (f32)cos(bb.rot * 0.0174533f) * (BODY + 70.0f);
    f32 d, near = F32AT(s6, 88) + 45.0f;
    u32 rock, best = 0;
    s32 dark = -1;
    HuVecF pos, rot;

    for (k = 0; k < 2; k++) {
        n = k ? S16AT(g, 2) : S16AT(g, 0);
        for (i = 0; i < n; i++) {
            rock = k ? DARK(g, i) : ROCK(g, i);
            if (k ? (i >= 8 || m728DarkHit[i] >= DARK_HITS) : U16AT(rock, 0) == 0) {
                continue;
            }
            d = bbDist(F32AT(rock, 8) - x, F32AT(rock, 16) - z);
            if (d < near) {
                near = d;
                best = rock;
                dark = k ? i : -1;
            }
        }
    }
    if (best == 0) {
        return;
    }
    m728Hit = 1;
    if (dark < 0) {
        m728Break(g, best, 0, 0);
        return;
    }
    pos.x = F32AT(best, 8);
    pos.y = F32AT(best, 12) + 90.0f;
    pos.z = F32AT(best, 16);
    rot.x = rot.z = 0.0f;
    rot.y = 180.0f + bb.rot;
    CharEffectHitCreate(1, &pos, &rot);
    if (++m728DarkHit[dark] < DARK_HITS) {
        f32 s = 1.0f - 0.12f * m728DarkHit[dark];

        Mp7HuAudFXPlay(1491);
        Hu3DModelScaleSet(S16AT(best, 32), s, s, s);
        return;
    }
    MgActorColMapMaskSet(S16AT(best, 4), 0);
    Hu3DModelAttrSet(S16AT(best, 32), HU3D_ATTR_DISPOFF);
    Mp7HuAudFXPlay(1489);
    Mp7HuAudFXPlay(1493);
    m728DarkGem[dark] = m728Once(S16AT(g, 28), best, 0);
    m728DarkT[dark] = 90;
    m728Score(g, 0, DARK_GOLD);
    OSReport("m728 bowser: dark rock %d, gold\n", dark);
}

/* the computer's Bowser: the nearest rock, gold a little sooner */
static void m728Com(u32 g)
{
    s32 i;
    f32 d, near = 100000.0f, x = 0.0f, z = 0.0f;
    u32 rock;

    for (i = 0; i < S16AT(g, 0); i++) {
        rock = ROCK(g, i);
        if (U16AT(rock, 0) == 0) {
            continue;
        }
        d = bbDist(F32AT(rock, 8) - bb.pos.x, F32AT(rock, 16) - bb.pos.z) - (U16AT(rock, 56) == 2 ? 150.0f : 0.0f);
        if (d < near) {
            near = d;
            x = F32AT(rock, 8);
            z = F32AT(rock, 16);
        }
    }
    if (near >= 100000.0f) {
        return;
    }
    if (bbDist(x - bb.pos.x, z - bb.pos.z) > BODY + 100.0f) {
        bbComGo(x, z, 20.0f);
        bb.sx *= 0.7f;
        bb.sz *= 0.7f;
        m728ComT = 0;
    }
    else {
        bb.rot += bbDiff(bbAngle(x - bb.pos.x, z - bb.pos.z), bb.rot) * 0.4f;
        if (++m728ComT > 24) {
            m728ComT = 0;
            bb.btn |= PAD_BUTTON_B;
        }
    }
    if (m728KidsCool == 0 && frandmod(240) == 0) {
        bb.btn |= PAD_TRIGGER_Z;
    }
}

static void m728KidsRun(u32 g)
{
    s32 i, k, taken, n;
    u32 rock;
    f32 d, near;

    if (m728KidsCool > 0) {
        m728KidsCool--;
    }
    if (m728KidsCool == 0 && (bb.btn & (PAD_TRIGGER_Z | PAD_TRIGGER_L | PAD_TRIGGER_R))) {
        m728KidsCool = KIDS_COOL;
        m728KidsT = KIDS_STAY;
        for (i = 0; i < 2; i++) {
            kid[i].pos.x = i ? 260.0f : -260.0f;
            kid[i].pos.y = 0.0f;
            kid[i].pos.z = 1050.0f;
            kid[i].rot = 180.0f;
            kid[i].time = kid[i].work = 0;
            kid[i].target = -1;
            kidShow(i, 1);
        }
        HuAudFXPlay(1469);
        OSReport("m728 bowser: Koopa Kids in\n");
    }
    if (m728KidsT > 0) {
        m728KidsT--;
    }
    for (i = 0; i < 2; i++) {
        if (!kid[i].on) {
            continue;
        }
        if (kid[i].time > 0) { /* hit: he spins and is gone */
            kid[i].time--;
            kid[i].rot += 40.0f;
            kid[i].pos.y += 14.0f;
            if (kid[i].time == 0) {
                kidShow(i, 0);
            }
        }
        else if (m728KidsT == 0) {
            if (kidGo(i, kid[i].pos.x, 1100.0f, KID_SPEED * 1.6f, 20.0f)) {
                kidShow(i, 0);
                if (kid[i].work > 0) {
                    m728Score(g, 0, kid[i].work);
                }
            }
        }
        else {
            if (kid[i].target < 0 || U16AT(ROCK(g, kid[i].target), 2) == 0) {
                kid[i].target = -1;
                kid[i].hop = 0.0f;
                near = 100000.0f;
                for (n = 0; n < S16AT(g, 0); n++) {
                    rock = ROCK(g, n);
                    taken = U16AT(rock, 2) == 0;
                    for (k = 0; k < 2; k++) {
                        taken |= k != i && kid[k].on && kid[k].target == n;
                    }
                    d = bbDist(F32AT(rock, 8) - kid[i].pos.x, F32AT(rock, 16) - kid[i].pos.z);
                    if (!taken && d < near) {
                        near = d;
                        kid[i].target = n;
                    }
                }
                m728DarkT[6 + i] = 0;
            }
            if (kid[i].target >= 0) {
                rock = ROCK(g, kid[i].target);
                if (kidGo(i, F32AT(rock, 8), F32AT(rock, 16), KID_SPEED, 130.0f)) {
                    /* he digs, hopping on the spot */
                    kid[i].hop += kid[i].hop == 0.0f ? 0.07f : 0.0f;
                    if (++m728DarkT[6 + i] >= KID_DIG) {
                        m728DarkT[6 + i] = 0;
                        kid[i].work += m728Break(g, rock, 1, 1);
                    }
                }
            }
        }
        kidPut(i);
    }
}

/* the mine's object, every frame before its own work */
void m728_BowserMain(u32 s5, u32 s6)
{
    s32 i, ev, mode;
    u32 g = MINE(s6);

    if (!m728BowserOn()) {
        return;
    }
    m728S5 = s5;
    if (!m728Made) {
        m728Made = 1;
        for (i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].group == 0) {
                m728Four = i;
                break;
            }
        }
        for (i = 0; i < 8; i++) {
            m728DarkGem[i] = -1;
        }
        bbCreate(SCALE, 9.5f, BB_CAN_PUNCH);
        bbStepSet(BBS_OFF);
        bbShow(0);
        if (bb.mdl >= 0) {
            Hu3DModelCameraSet(bb.mdl, 1);
        }
        kidCreate(2, 0.8f);
        for (i = 0; i < 2; i++) {
            if (kid[i].mdl >= 0) {
                Hu3DModelCameraSet(kid[i].mdl, 2);
            }
        }
    }
    for (i = 0; i < 6; i++) {
        if (m728DarkT[i] > 0 && --m728DarkT[i] == 0 && m728DarkGem[i] >= 0) {
            Hu3DModelKill(m728DarkGem[i]);
            m728DarkGem[i] = -1;
        }
    }
    mode = MgSeqModeGet();
    if (mode != 5) {
        if (mode == 6 && bb.step != BBS_OFF) {
            bbStepSet(BBS_OFF);
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            for (i = 0; i < 2; i++) { /* what they carry still counts */
                if (kid[i].on && kid[i].time == 0 && kid[i].work > 0) {
                    m728Score(g, 0, kid[i].work);
                }
                kidShow(i, 0);
            }
        }
        return;
    }
    if (bb.step == BBS_OFF) {
        bbStepSet(BBS_WALK);
    }
    bbPadRead();
    if (!bb.com) {
        /* A punches too */
        if (bb.btn & PAD_BUTTON_A) {
            bb.btn |= PAD_BUTTON_B;
        }
    }
    else {
        m728Com(g);
    }
    if (bb.punchCool > 4) {
        bb.punchCool = 4;
    }
    ev = bbPlay(0.0f, 1);
    if (ev & BBE_SWING) {
        m728Hit = 0;
    }
    if ((ev & BBE_PUNCH) && !m728Hit) {
        m728Punch(s6, g);
    }
    m728Solid(s6, g);
    bbPut();
    m728KidsRun(g);
    BowserModeLiveInfo(0, S16AT(g, 12));
    BowserModeLiveInfo(1, S16AT(g, 14));
    BowserModeLiveInfo(2, (m728KidsCool + 59) / 60);
    BowserModeLiveInfo(3, m728KidsT > 0);
    if (++m728LogT >= 120) {
        m728LogT = 0;
        OSReport("m728 bowser: %d %d at %d %d\n", S16AT(g, 12), S16AT(g, 14), (s32)bb.pos.x, (s32)bb.pos.z);
    }
}

/* a player's frame before the start: Bowser stands where MP7 has its solo player */
void m728_BowserIntro(u32 p)
{
    s16 mdl;

    if (!m728BowserOn() || S16AT(p, 34) != m728Four || !m728Made) {
        return;
    }
    mdl = ACT(p)->mdlId;
    bbShow(1);
    Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    bb.pos.x = ACT(p)->pos.x;
    bb.pos.y = ACT(p)->pos.y;
    bb.pos.z = ACT(p)->pos.z;
    bb.rot = ACT(p)->rotY;
    if (S32AT(p, 48) >= 300 && S32AT(p, 48) < 400) {
        bbMotSet(BBM_WALK, HU3D_MOTATTR_LOOP, 0.0f, 1.5f);
    }
    else {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    bbPut();
}

/* a player's frame in the game */
void m728_BowserTeam(u32 s6, u32 p)
{
    s32 i;
    f32 x, z, r;
    HuVecF pos;
    MGACTOR *actor = ACT(p);

    if (!m728BowserOn()) {
        return;
    }
    if (S16AT(p, 34) == m728Four && !m728Joined) {
        /* over to the heroes' mine */
        m728Joined = 1;
        S16AT(p, 36) = 2;
        S16AT(p, 38) = 1;
        pos.x = 150.0f;
        pos.y = 10.0f;
        pos.z = 620.0f;
        MgActorPosSet(actor, &pos);
        F32AT(p, 4) = pos.x;
        F32AT(p, 8) = 0.0f;
        F32AT(p, 12) = pos.z;
        MgActorColMaskSet(actor, 2);
        Hu3DModelCameraSet(actor->mdlId, 2);
        Hu3DModelAttrReset(actor->mdlId, HU3D_ATTR_DISPOFF);
        OSReport("m728 bowser: hero %d is the fourth of the team\n", m728Four);
    }
    /* his pick on a Kid */
    if (S16AT(p, 38) != 1 || S16AT(p, 52) != 2 || S16AT(p, 54) != 18) {
        return;
    }
    r = actor->rotY * 0.0174533f;
    x = actor->pos.x + (f32)sin(r) * 80.0f;
    z = actor->pos.z + (f32)cos(r) * 80.0f;
    for (i = 0; i < 2; i++) {
        if (kid[i].on && kid[i].time == 0 && bbDist(kid[i].pos.x - x, kid[i].pos.z - z) < 110.0f) {
            kid[i].time = 30;
            Mp7HuAudFXPlay(1490);
            if (kid[i].work > 0) {
                Mp7HuAudFXPlay(1492);
                m728Score(MINE(s6), 1, kid[i].work);
            }
            OSReport("m728 bowser: Kid %d hit, %d points back\n", i, kid[i].work);
            kid[i].work = 0;
        }
    }
}

/* the winners' picture: the fourth has the place MP7 gives the solo player, Bowser stands there if he won */
void m728_BowserLineup(u32 s5, u32 s6, u32 p)
{
    HuVecF pos;

    if (!m728BowserOn() || S16AT(p, 34) != m728Four) {
        return;
    }
    S16AT(p, 36) = 0;
    if (S32AT(p, 48) != 59) {
        return;
    }
    if (S16AT(s6, 18) != 0) {
        bbShow(0);
        return;
    }
    Hu3DModelObjPosGet(S16AT(U32AT(U32AT(MINE(s6), 52), 64), 2), (char *)PpcMemPtr(U32AT(s5, 0x584), 1u), &pos);
    bb.pos = pos;
    bb.rot = 0.0f;
    bbShow(1);
    bbPut();
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

/* the names: all four heroes, or nobody's (Bowser and a tie). MP7 already wrote down who gets the coins */
s32 m728_BowserWin(u32 s6)
{
    if (!m728BowserOn()) {
        return 0;
    }
    if (S16AT(s6, 18) == 1) {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
    }
    else {
        MgSeqDrawSet();
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
