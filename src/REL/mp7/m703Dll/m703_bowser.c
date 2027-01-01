#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Track & Yield (m703) with Bowser on the treadmills.
 *
 * The four heroes run against the treadmills and jump the hurdles as in Mario Party 7. Kyle's design:
 *  - Bowser runs on them too. Stick left / right makes him hop to the next lane: the lane he picked flashes for a
 *    second first, and he has to wait 3 seconds before the next one. The treadmill carries him along while he
 *    hops, so a late hop ends in the pit;
 *  - he only shoves: a hero he bumps into or lands on is pushed toward the pit, and the pit is what puts a hero out;
 *  - the heroes can hop lanes too, with L and R (once a second);
 *  - Bowser in the pit jumps back out and lands near the top.
 * 30 seconds as in MP7. A hero who still runs then wins, and MP7's end at one hero left becomes none left.
 * Four lanes: the treadmills are one model with rails, so the six lanes of the plan are not possible with it.
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m703_recomp.c), s6 = m703_s6:
 *  MGPLAYER at s6 +0xC28 + 4 i; W = *( *(s6 +0xC3C + 4 i) + 92): +12 pad, +36 out, +100 computer, +104 its level;
 *  s6 +3100 the treadmills run, s6 +3108 (f32) their speed, 4 to 9 (100 / 60 units a frame each), s6 +12 how many
 *  are out. Lanes at x -300 -100 100 300, z -900 (top) to 0 (the pit's edge). Hurdles always fill all four lanes.
 * Hooks in m703_recomp.c: m703_BowserMain after MP7 moved the players (m703_f1_3C74), m703_BowserOver where MP7
 * ends the game with 3 out (m703_f1_6DC4). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

#define HERO(s6, i) (PpcEraPlayerToNative(U32AT(s6, 0xC28 + (i) * 4)))
#define WORK(s6, i) U32AT(U32AT(s6, 0xC3C + (i) * 4), 92)
#define LANEX(n) ((n) * 200.0f - 300.0f)

/* tuning (Kyle can change these after playtesting) */
#define M703_SCALE 0.72f
#define M703_SPEED 18.0f     /* his legs; the treadmill takes 6.7 to 15 of it */
#define M703_WARN 60         /* the lane flashes: 1 second */
#define M703_HOP 34          /* frames in the air */
#define M703_COOL 180        /* 3 seconds between two hops */
#define M703_HERO_HOP 24
#define M703_HERO_COOL 60
#define M703_TOP -860.0f
#define M703_SHOVE 9.0f
#define M703_PIT 100         /* frames in the pit */

#define ST_RUN 0
#define ST_HOP 1
#define ST_FALL 2
#define ST_BACK 3

static s32 m703State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m703Made;
static s32 m703Lane;
static s32 m703To;    /* the lane he hops to, -1 none */
static s32 m703Warn;
static s32 m703Cool;
static s32 m703St;
static s32 m703T;
static s32 m703HeroHop[4]; /* frames into a hop, 0 none */
static s32 m703HeroCool[4];
static s32 m703HeroTo[4];
static f32 m703HeroX[4];
static s32 m703HeroShove[4];
static s32 m703ComT;
static s32 m703Alive;
static s32 m703LogT;

static s32 m703BowserOn(void)
{
    if (m703State == 0) {
        m703State = BowserModeMp7Take(703) ? 1 : -1;
    }
    return m703State > 0;
}

/* m703_f1_6DC4: how many must be out for the end (MP7: 3) */
u32 m703_BowserOver(u32 out)
{
    if (!m703BowserOn()) {
        return out;
    }
    return (s32)out >= 4 ? 3 : 0;
}

static s32 m703LaneOf(f32 x)
{
    s32 n = (s32)((x + 400.0f) / 200.0f);

    return n < 0 ? 0 : (n > 3 ? 3 : n);
}

/* the lane he picked flashes under the spot he will land on */
static void m703DrawFunc(HU3DMODEL *model, Mtx mtx)
{
    f32 k;

    if (m703Warn <= 0 || m703To < 0 || MgSeqModeGet() != 5) {
        return;
    }
    k = m703Warn & 8 ? 1.0f : 0.55f;
    bdBegin(mtx, 0);
    bdColor(255, 40, 20, (s32)(150 * k));
    bdRect(LANEX(m703To), 4.0f, bb.pos.z + 60.0f, 92.0f, 130.0f, 0.0f);
    bdColor(255, 210, 40, (s32)(230 * k));
    bdRing(LANEX(m703To), 7.0f, bb.pos.z + 60.0f, 62.0f, 78.0f);
}

static void m703HeroStart(u32 s6, s32 i, s32 dir)
{
    MGPLAYER *hero = HERO(s6, i);
    s32 to = m703LaneOf(hero->actor->pos.x) + dir;

    if (to < 0 || to > 3) {
        return;
    }
    m703HeroTo[i] = to;
    m703HeroX[i] = hero->actor->pos.x;
    m703HeroHop[i] = 1;
    MgPlayerModeSet(hero, MGPLAYER_MODE_JUMP);
}

static void m703Heroes(u32 s6, f32 belt, s32 landed)
{
    s32 i, pad, dir, lane, out = 0;
    f32 dx, dz, t;
    HuVecF pos;

    m703Alive = 0;
    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);
        u32 w = WORK(s6, i);

        if (S32AT(w, 36) != 0) {
            out |= 1 << i;
            continue;
        }
        m703Alive |= 1 << i;
        pos = hero->actor->pos;
        if (pos.z > 0.0f || pos.y < -40.0f) {
            m703HeroHop[i] = 0;
            continue; /* on his way down */
        }
        if (m703HeroCool[i] > 0) {
            m703HeroCool[i]--;
        }
        if (m703HeroHop[i] > 0) {
            t = m703HeroHop[i] / (f32)M703_HERO_HOP;
            pos.x = m703HeroX[i] + (LANEX(m703HeroTo[i]) - m703HeroX[i]) * t;
            pos.y = 150.0f * 4.0f * t * (1.0f - t);
            MgActorPosSetRaw(hero->actor, &pos);
            if (++m703HeroHop[i] > M703_HERO_HOP) {
                m703HeroHop[i] = 0;
                m703HeroCool[i] = M703_HERO_COOL;
            }
            continue;
        }
        dir = 0;
        lane = m703LaneOf(pos.x);
        if (S32AT(w, 100) != 0) {
            /* the computer steps out of the lane that flashes */
            if (m703To == lane && m703Warn == 14 && frandmod(4) < S32AT(w, 104)) {
                dir = lane == 0 ? 1 : (lane == 3 ? -1 : (frandmod(2) ? 1 : -1));
            }
        }
        else {
            pad = HuPadBtnDown[S32AT(w, 12)];
            dir = (pad & PAD_TRIGGER_L) ? -1 : ((pad & PAD_TRIGGER_R) ? 1 : 0);
        }
        if (dir != 0 && m703HeroCool[i] == 0 && pos.y < 30.0f) {
            m703HeroStart(s6, i, dir);
            continue;
        }
        /* Bowser shoves */
        if (m703St >= ST_FALL || bb.pos.y > 70.0f) {
            continue;
        }
        dx = pos.x - bb.pos.x;
        dz = pos.z - bb.pos.z;
        if (landed && dx < 130.0f && dx > -130.0f && dz < 190.0f && dz > -150.0f && pos.y < 80.0f) {
            MgPlayerStunSet(hero, MGPLAYER_STUN_HIT, 0.0f, 40);
            m703HeroShove[i] = 24;
            OSReport("m703 bowser: landed on player %d\n", i);
        }
        if (m703HeroShove[i] > 0) {
            m703HeroShove[i]--;
            pos.z += M703_SHOVE;
            MgActorPosSetRaw(hero->actor, &pos);
        }
        else if (dx < 100.0f && dx > -100.0f && dz < 115.0f && dz > -100.0f && pos.y < 150.0f) {
            pos.z += dz > -40.0f ? M703_SHOVE + belt * 0.3f : -M703_SHOVE;
            MgActorPosSetRaw(hero->actor, &pos);
        }
    }
    boOut(out);
}

/* the computer hops at the closest hero in a lane next to it, and keeps a hero below him */
static void m703ComPlay(u32 s6)
{
    s32 i, lane, best = -1;
    f32 d, bestD = 100000.0f;

    bb.sz = bb.pos.z > -420.0f ? -1.0f : -0.55f;
    if (m703ComT > 0) {
        m703ComT--;
    }
    for (i = 0; i < 4; i++) {
        if (S32AT(WORK(s6, i), 36) != 0) {
            continue;
        }
        lane = m703LaneOf(HERO(s6, i)->actor->pos.x);
        d = HERO(s6, i)->actor->pos.z - bb.pos.z;
        d = d < 0.0f ? -d : d;
        d += (lane > m703Lane ? lane - m703Lane : m703Lane - lane) * 200.0f;
        if (lane != m703Lane && d < bestD) {
            bestD = d;
            best = i;
        }
        else if (lane == m703Lane) {
            d = HERO(s6, i)->actor->pos.z - bb.pos.z;
            bb.sz = d > 0.0f ? 0.1f : -1.0f; /* slides down onto him */
        }
    }
    if (bb.pos.z > -130.0f) {
        bb.sz = -1.0f;
    }
    if (best >= 0 && m703ComT == 0 && m703Cool == 0 && bb.pos.z < -330.0f) {
        bb.sx = HERO(s6, best)->actor->pos.x > bb.pos.x ? 1.0f : -1.0f;
        m703ComT = 60 + frandmod(120);
    }
}

static void m703Play(u32 s6)
{
    f32 belt = S32AT(s6, 3100) ? F32AT(s6, 3108) * 100.0f / 60.0f : 0.0f;
    f32 t;
    s32 landed = 0, step;

    bbPadRead();
    if (bb.com) {
        m703ComPlay(s6);
    }
    if (m703Cool > 0) {
        m703Cool--;
    }
    m703T++;
    switch (m703St) {
        case ST_RUN:
            bb.pos.z += belt + bb.sz * M703_SPEED;
            bb.pos.x += (LANEX(m703Lane) - bb.pos.x) * 0.3f;
            if (bb.pos.z < M703_TOP) {
                bb.pos.z = M703_TOP;
            }
            if (m703Warn > 0) {
                if (--m703Warn == 0) {
                    m703St = ST_HOP;
                    m703T = 0;
                    bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
                }
            }
            else if (m703Cool == 0 && (bb.sx > 0.6f || bb.sx < -0.6f)) {
                step = m703Lane + (bb.sx > 0.0f ? 1 : -1);
                if (step >= 0 && step <= 3) {
                    m703To = step;
                    m703Warn = M703_WARN;
                }
            }
            if (m703St == ST_RUN) {
                bbMotSet(BBM_WALK, HU3D_MOTATTR_LOOP, 0.0f, 2.2f);
            }
            break;
        case ST_HOP:
            t = m703T / (f32)M703_HOP;
            bb.pos.z += belt * 0.8f; /* the treadmill goes on under him */
            bb.pos.x = LANEX(m703Lane) + (LANEX(m703To) - LANEX(m703Lane)) * t;
            bb.pos.y = 190.0f * 4.0f * t * (1.0f - t);
            if (m703T >= M703_HOP) {
                m703Lane = m703To;
                m703To = -1;
                m703Cool = M703_COOL;
                m703St = ST_RUN;
                bb.pos.y = 0.0f;
                landed = bb.pos.z < 0.0f;
            }
            break;
        case ST_FALL:
            bb.velY -= 1.5f;
            bb.pos.y += bb.velY;
            bb.pos.z += 3.0f;
            if (m703T >= M703_PIT) {
                m703St = ST_BACK;
                m703T = 0;
            }
            break;
        case ST_BACK:
            /* up out of the pit and down near the top */
            t = m703T / 50.0f;
            bb.pos.z = 120.0f + (-700.0f - 120.0f) * t;
            bb.pos.y = -900.0f * (1.0f - t) * (1.0f - t) + 620.0f * 4.0f * t * (1.0f - t) * (t > 0.2f ? 1.0f : t * 5.0f);
            if (m703T >= 50) {
                m703St = ST_RUN;
                m703Cool = 60;
                bb.pos.y = 0.0f;
                landed = 1;
            }
            break;
    }
    if (m703St == ST_RUN && bb.pos.z > 20.0f) {
        m703St = ST_FALL;
        m703T = 0;
        m703Warn = 0;
        m703To = -1;
        bb.velY = 6.0f;
        bbMotSet(BBM_HIT, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        OSReport("m703 bowser: into the pit\n");
    }
    bb.rot = 180.0f;
    m703Heroes(s6, belt, landed);
    BowserModeLiveInfo(0, (m703Cool + 59) / 60);
    BowserModeLiveInfo(1, m703Alive);
    BowserModeLiveInfo(2, m703Lane | (m703To < 0 ? 0xF0 : m703To << 4));
    BowserModeLiveInfo(3, (m703Warn > 0 ? 1 : 0) | (m703St >= ST_FALL ? 2 : 0));
    if (++m703LogT >= 120) {
        m703LogT = 0;
        OSReport("m703 bowser: lane %d z %d state %d belt %d alive %x\n", m703Lane, (s32)bb.pos.z, m703St, (s32)belt, m703Alive);
    }
}

/* m703_f1_3C74, once a frame, after MP7 moved the players */
void m703_BowserMain(u32 s6)
{
    s32 i, mode;

    if (!m703BowserOn()) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (U32AT(s6, 0xC3C + i * 4) == 0 || HERO(s6, i) == NULL) {
            return;
        }
    }
    if (!m703Made) {
        m703Made = 1;
        m703To = -1;
        m703Lane = 1 + frandmod(2);
        m703ComT = 120;
        m703Cool = 90;
        bbCreate(M703_SCALE, M703_SPEED, 0);
        bdCreate(m703DrawFunc, 2, 1);
        bb.pos.x = LANEX(m703Lane);
        bb.pos.z = -760.0f;
        bb.rot = 180.0f;
    }
    if (bb.mdl < 0) {
        return;
    }
    mode = MgSeqModeGet();
    if (mode == 5) {
        m703Play(s6);
    }
    else if (mode < 5) {
        if (S32AT(s6, 3100)) {
            bbMotSet(BBM_WALK, HU3D_MOTATTR_LOOP, 0.0f, 1.3f);
        }
    }
    else {
        bbMotSet(m703Alive ? BBM_IDLE : BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        if (bb.pos.y != 0.0f || bb.pos.z > 0.0f || (mode == 7 && S32AT(s6, 0) != 0)) {
            bbShow(0); /* MP7 lines the winners up */
        }
    }
    bbPut();
}

#ifdef __cplusplus
}
#endif
