#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Sphere Factor (m742), four heroes with one ball against Bowser with his.
 *
 * MP7's course is there twice: camera 1 (left) shows team 0's, camera 2 (right) team 1's, and nothing of one touches the
 * other. All four heroes are team 0 here; Bowser is a fifth player of the game's own kind and alone on team 1, so
 * the course, the holes and the obstacles work for him as for a hero (MP7's object walks, unseen, and Bowser's model
 * goes with it). One hero at the ball pushes with a quarter of his speed, two with half of it (MP7), four with all of
 * it; Bowser always pushes like two. The first ball at the end of the course wins, nobody can get in the other's way.
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m742_recomp.c):
 *  a player's block (object +92): +60 radius, +100 his radius on the ground, +696 team, +704 place, +708 he has a
 *   controller, +716 place, +728 speed, +744 where he looks, +760 and +764 the stick (degrees, 0 to 1), +792 computer,
 *   +852 his partner, +904 not 0 while he pushes, +1016 seat; m742_s6 + 0x644 the four blocks;
 *  m742_s6 + 0xDA8 the 128 things of the course: block +1016 what it is (+8 = 2: a ball), +1020 the ball's team;
 *  m742_s6 + 892 the team that has won, + 912 not 0 when everybody stands at the end of the course;
 *  m742_s5 + 0x1E8 the start places, + 0x228 the winners' and + 0x258 the losers' places at the end.
 * Hooks in m742_recomp.c: m742_BowserOn (630: no record), m742_BowserTeams and m742_BowserMake (6D00), m742_BowserSeat
 * (7224), m742_BowserPad and m742_BowserSteer (7A34), m742_BowserPush (8BBC). */
#include "../m757Dll/bowser_body.h"
#include "game/chrman.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 1.0f
#define RADIUS 72.0f     /* a hero 60 */
#define PUSH_ONE 0.25f   /* MP7's: of a hero's speed */
#define PUSH_BOWSER 0.5f /* like two heroes */
#define START_Z 2800.0f
#define GOAL_Z -5400.0f
#define PLACE_Z -5050.0f

#define TEAM_BOWSER 1

SHARED_SYM extern HuVecF CRotM[16];

static s32 m742State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m742Game;  /* m742_s6 */
static u32 m742Obj;   /* Bowser's player object */
static u32 m742V;     /* its block, when it is made */
static s16 m742Char;
static HuVecF m742Way;
static HuVecF m742Ball;
static s32 m742T;
static s32 m742End;

s32 m742_BowserOn(void)
{
    if (m742State == 0) {
        m742State = BowserModeMp7Take(742) ? 1 : -1;
    }
    return m742State > 0;
}

/* a team's ball; FALSE: not made yet */
static s32 m742BallGet(s32 team, HuVecF *pos)
{
    s32 i;
    u32 obj, w;

    for (i = 0; i < 128; i++) {
        obj = U32AT(m742Game, 0xDA8 + i * 4);
        if (obj == 0) {
            continue;
        }
        w = U32AT(obj, 92);
        if (S32AT(U32AT(w, 1016), 8) == 2 && S32AT(w, 1020) == team) {
            pos->x = F32AT(w, 716);
            pos->y = F32AT(w, 720);
            pos->z = F32AT(w, 724);
            return TRUE;
        }
    }
    return FALSE;
}

/* 6D00: every hero is on team 0, with a place of his own */
void m742_BowserTeams(u32 s5, u32 s6, u32 teams)
{
    s32 i;

    m742Game = s6;
    for (i = 0; i < 4; i++) {
        S32AT(teams, i * 4) = 0;
        F32AT(s5, 0x1E8 + i * 12) = -330.0f + 220.0f * i;
        F32AT(s5, 0x228 + i * 12) = -330.0f + 220.0f * i;
        F32AT(s5, 0x258 + i * 12) = -330.0f + 220.0f * i;
    }
}

static s32 m742Way100(s32 team)
{
    HuVecF pos;
    s32 way;

    if (!m742BallGet(team, &pos)) {
        return 0;
    }
    way = (s32)((START_Z - pos.z) * 100.0f / (START_Z - GOAL_Z));
    return way < 0 ? 0 : (way > 100 ? 100 : way);
}

static void m742_BowserMain(OMOBJ *obj)
{
    s32 i, n = 0;
    s16 mdl;
    f32 speed;

    if (m742V == 0) {
        return;
    }
    mdl = S16AT(U32AT(m742Obj, 64), 0);
    Hu3DModelDispOff(mdl);
    if (S32AT(m742Game, 912) != 0) {
        /* everybody is at the end of the course: he stands in the middle of his picture */
        F32AT(m742V, 716) = 0.0f;
        F32AT(m742V, 720) = RADIUS;
        F32AT(m742V, 724) = PLACE_Z;
        F32AT(m742V, 728) = F32AT(m742V, 732) = F32AT(m742V, 736) = 0.0f;
        F32AT(m742V, 744) = 0.0f;
        if (!m742End) {
            m742End = 1;
            i = S32AT(m742Game, 892) == TEAM_BOWSER;
            bbMotSet(i ? BBM_LAUGH : BBM_HIT, i ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE, 0.0f, 1.0f);
        }
    }
    else {
        speed = bbDist(F32AT(m742V, 728), F32AT(m742V, 736));
        if (speed > 0.6f) {
            bbMotSet(BBM_WALK, HU3D_MOTATTR_LOOP, 0.0f, 1.2f);
            Hu3DMotionSpeedSet(bb.mdl, speed > 9.0f ? 1.8f : 0.5f + speed * 0.145f);
        }
        else {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    bb.pos.x = F32AT(m742V, 716);
    bb.pos.y = F32AT(m742V, 720) - F32AT(m742V, 60);
    bb.pos.z = F32AT(m742V, 724);
    bb.rot = F32AT(m742V, 744);
    bbPut();
    /* only in his own picture, and there only when MP7 would draw his player */
    Hu3DModelCameraSet(bb.mdl, Hu3DData[mdl].cameraBit);
    for (i = 0; i < 4; i++) {
        u32 hobj = U32AT(m742Game, 0x654 + i * 4);
        if (hobj) {
            s16 hmdl = S16AT(U32AT(hobj, 64), 0);
            if (hmdl >= 0 && hmdl != mdl) {
                Hu3DModelDispOn(hmdl);
            }
        }
        if (U32AT(m742Game, 0x644 + i * 4) && S32AT(U32AT(m742Game, 0x644 + i * 4), 904) > 0) {
            n++;
        }
    }
    BowserModeLiveInfo(0, m742Way100(TEAM_BOWSER));
    BowserModeLiveInfo(1, m742Way100(0));
    BowserModeLiveInfo(2, n);
    BowserModeLiveInfo(3, S32AT(m742V, 904) > 0);
    if (++m742T % 120 == 0) {
        OSReport("m742 bowser: at %d %d %d, way %d, heroes %d with %d at the ball\n", (s32)bb.pos.x, (s32)bb.pos.y,
            (s32)bb.pos.z, m742Way100(TEAM_BOWSER), m742Way100(0), n);
    }
}

/* 6D00, after the heroes: one more object of the game's players */
void m742_BowserMake(u32 man, u32 obj)
{
    m742Obj = obj;
    m742V = 0;
    m742End = 0;
    S32AT(obj, 76) = 0; /* a seat to read from; m742_BowserSeat puts a character nobody plays there meanwhile */
    S32AT(obj, 80) = TEAM_BOWSER;
    S32AT(obj, 84) = 0;
    bbCreate(SCALE, 0.0f, 0);
    bbStepSet(BBS_OFF);
    omAddObjEx(PpcProcToNative(man), 30, 0, 0, -1, m742_BowserMain);
}

/* 7224: a player's object sets itself up; made = 0 before, 1 after */
void m742_BowserSeat(u32 obj, s32 made)
{
    s32 i, j;
    u32 v, a, b;

    if (!m742_BowserOn()) {
        return;
    }
    if (obj != m742Obj) {
        if (made) {
            /* partners for the computer: 0 with 1, 2 with 3 */
            for (i = 0; i < 4; i += 2) {
                a = U32AT(m742Game, 0x644 + i * 4);
                b = U32AT(m742Game, 0x644 + i * 4 + 4);
                if (a && b) {
                    U32AT(a, 852) = b;
                    U32AT(b, 852) = a;
                }
            }
        }
        return;
    }
    if (!made) {
        s32 pick = -1;
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 4 && GWPlayerCfg[j].character != i; j++) {
            }
            if (j == 4) {
                if (pick < 0) {
                    pick = i;
                }
                if (CharGuestGet((s16)i) == CHAR_GUEST_NONE) {
                    pick = i;
                    break;
                }
            }
        }
        if (pick < 0) {
            pick = 0;
        }
        m742Char = GWPlayerCfg[0].character;
        GWPlayerCfg[0].character = (s16)pick;
        return;
    }
    GWPlayerCfg[0].character = m742Char;
    v = U32AT(obj, 92);
    for (i = 0; i < 4; i++) {
        if (U32AT(m742Game, 0x644 + i * 4) == v) {
            U32AT(m742Game, 0x644 + i * 4) = 0; /* the four are the heroes' */
        }
    }
    S32AT(v, 708) = 0;
    S32AT(v, 792) = 0;
    U32AT(v, 852) = v; /* he is his own partner: at the ball he pushes like two */
    F32AT(v, 60) = RADIUS;
    F32AT(v, 100) = RADIUS;
    F32AT(v, 716) = 0.0f;
    F32AT(v, 720) = RADIUS;
    F32AT(v, 724) = START_Z;
    F32AT(v, 744) = 180.0f;
    F32AT(v, 896) = 1.0f;
    for (i = 0; i < 3; i++) {
        F32AT(v, 48 + i * 4) = F32AT(v, 860 + i * 4) = F32AT(v, 280 + i * 4) = F32AT(v, 872 + i * 4)
            = F32AT(v, 512 + i * 4) = F32AT(v, 716 + i * 4);
    }
    m742V = v;
    OSReport("m742 bowser: made, computer %d\n", bb.com);
}

/* 7A34: TRUE = this player is Bowser and has his stick; for the computer the hook then asks the game for the next spot of
 * the way (m742_BowserBall, m742_BowserWay) and calls m742_BowserSteer */
s32 m742_BowserPad(u32 v)
{
    f32 mag;

    if (m742State <= 0 || v != m742V) {
        return FALSE;
    }
    bbPadRead();
    mag = bbDist(bb.sx, bb.sz);
    if (mag > 0.05f) {
        F32AT(v, 760) = bbAngle(bb.sx, bb.sz) + CRotM[0].y;
        while (F32AT(v, 760) >= 360.0f) {
            F32AT(v, 760) -= 360.0f;
        }
        F32AT(v, 764) = mag > 1.0f ? 1.0f : mag;
    }
    return TRUE;
}

s32 m742_BowserCom(void)
{
    return bb.com && m742BallGet(TEAM_BOWSER, &m742Ball);
}

u32 m742_BowserBall(void)
{
    { static u32 s_; return PpcSyncVec(&s_, &m742Ball); }
}

u32 m742_BowserWay(void)
{
    { static u32 s_; return PpcSyncVec(&s_, &m742Way); }
}

/* the computer: behind the ball, then through its middle toward the next spot */
void m742_BowserSteer(u32 v)
{
    f32 toBall = bbAngle(m742Ball.x - F32AT(v, 716), m742Ball.z - F32AT(v, 724));
    f32 want = bbAngle(m742Way.x - m742Ball.x, m742Way.z - m742Ball.z);
    f32 off = bbDiff(toBall, want) * 1.3f;
    f32 dist = bbDist(m742Ball.x - F32AT(v, 716), m742Ball.z - F32AT(v, 724));

    if (dist > 420.0f) {
        off = 0.0f;
    }
    if (off > 105.0f) {
        off = 105.0f;
    }
    if (off < -105.0f) {
        off = -105.0f;
    }
    toBall += off;
    while (toBall < 0.0f) {
        toBall += 360.0f;
    }
    while (toBall >= 360.0f) {
        toBall -= 360.0f;
    }
    F32AT(v, 760) = toBall;
    F32AT(v, 764) = 0.9f;
}

/* 8BBC: how much of his speed is left to a player at the ball */
f32 m742_BowserPush(u32 v)
{
    s32 i, n = 0;
    u32 hero;

    if (v == m742V) {
        return PUSH_BOWSER;
    }
    for (i = 0; i < 4; i++) {
        hero = U32AT(m742Game, 0x644 + i * 4);
        if (hero && (hero == v || S32AT(hero, 904) > 0)) {
            n++;
        }
    }
    return PUSH_ONE * n;
}

#ifdef __cplusplus
}
#endif
