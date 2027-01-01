#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Tile and Error (m735), four heroes against Bowser on a bigger board.
 *
 * The board has 5 by 5 tiles (MP7: 4 by 4); it is MP7's own stage 1.25 times as large, and the camera moves back with
 * it. Everybody turns the tiles near his ground pound, up to four where four corners meet. Bowser is a big body who walks
 * a little slower than the heroes: A = jump, A in the air = belly flop on the tiles under him, B = punch. Punches and
 * kicks only stun him for a moment. More tiles at the end of MP7's 30 seconds wins: Bowser starts with 13, the heroes
 * with 12. With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m735_recomp.c):
 *  the game's block m735_s6 + 20: hero i at 52 + 52 i (+0 MGPLAYER, +4 place, +16 seat, +24 team, +48 has won), +264 the
 *   number of winners, +361 somebody has won, +892 + 4 team the tiles of a team (the two numbers on the screen);
 *  the stage m735_s6 + 52: +32 the stage, +36 the sky, +40 to +48 the three models the heroes walk on;
 *  m735_s5 + 0xAE8 the 16 places the heroes walk to at the start, + 0xBC0 the four places they come from.
 *  A tile's own motion (120 frames) turns it from one side to the other; the reverse bit turns it back.
 * Hooks in m735_recomp.c: m735_BowserStage and m735_BowserSetup (24C0), m735_BowserTile (ADC0), m735_BowserFlips (B2AC),
 * m735_BowserMain and m735_BowserStop (25F0), m735_BowserResult (29D4), m735_BowserPads (17BCC: the computer's pad). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define STAGE 1.25f
#define SIDE 5
#define TILES (SIDE * SIDE)
#define MIDZ -162.0f
#define STEP 176.75f     /* from a tile to the next one, in x and in z (the board stands on its corner) */
#define REACH 180.0f     /* MP7's: a tile's middle this near to a ground pound turns */
#define SCALE 1.3f
#define SPEED 11.5f      /* a hero runs 12.9 */
#define BODY 115.0f
#define SHOCK 25         /* frames a hero's punch stuns him */
#define SHOCKSAFE 150
#define EDGE 800.0f
#define GAME_FRAMES 1800

#define HEROES 0
#define BOWSER 1

static s32 m735State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m735Game;
static s16 m735Mdl[TILES];
static HuVecF m735Pos[TILES];
static s8 m735Side[TILES]; /* whose colour is up */
static s32 m735Play;
static s32 m735T;
static s32 m735Safe;
static s32 m735Goal[SIDE]; /* the computer's corners: four heroes, Bowser */
static s32 m735Bump[4];

s32 m735_BowserOn(void)
{
    if (m735State == 0) {
        m735State = BowserModeMp7Take(735) ? 1 : -1;
    }
    return m735State > 0;
}

/* 24C0, after the stage was made */
void m735_BowserStage(u32 s5, u32 s6)
{
    u32 stage = U32AT(s6, 52);
    HuVecF *pos;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (i != 1 && U32AT(stage, 32 + i * 4)) {
            /* the camera is a part of model 0 and moves back with it */
            Hu3DModelScaleSet(S16AT(U32AT(stage, 32 + i * 4), 0), STAGE, STAGE, STAGE);
            Hu3DModelPosSet(S16AT(U32AT(stage, 32 + i * 4), 0), 0.0f, 0.0f, MIDZ * (1.0f - STAGE));
        }
    }
    (void)pos;
    for (i = 0; i < 20; i++) {
        uint32_t pa_ = i < 16 ? (s5 + 0xAE8u + (uint32_t)i * 12u) : (s5 + 0xBC0u + (uint32_t)(i - 16) * 12u);
        F32AT(pa_, 0) = F32AT(pa_, 0) * STAGE;
        F32AT(pa_, 8) = MIDZ + (F32AT(pa_, 8) - MIDZ) * STAGE;
    }
}

/* ADC0: tile i, 16 of MP7's and nine more of the same model; mdl points to the model's number */
void m735_BowserTile(s32 i, u32 mdl)
{
    s32 row = i / SIDE, col = i % SIDE;

    m735Mdl[i] = mdl ? S16AT(mdl, 0) : -1;
    if (m735Mdl[i] < 0) {
        return;
    }
    m735Side[i] = ((row + col) & 1) ? HEROES : BOWSER;
    m735Pos[i].x = (col - row) * STEP;
    m735Pos[i].y = i > 0 && m735Mdl[0] >= 0 ? m735Pos[0].y : Hu3DData[m735Mdl[i]].pos.y;
    m735Pos[i].z = MIDZ + (row + col - (SIDE - 1)) * STEP;
    Hu3DModelPosSet(m735Mdl[i], m735Pos[i].x, m735Pos[i].y, m735Pos[i].z);
    if (i >= 16) {
        /* as MP7 makes its own */
        Hu3DModelShadowMapSet(m735Mdl[i]);
        Hu3DMotionShiftStartEndSet(m735Mdl[i], 0.0f, 120.0f);
        Hu3DMotionSpeedSet(m735Mdl[i], 3.0f);
        Hu3DModelAttrSet(m735Mdl[i], HU3D_MOTATTR_PAUSE);
        Hu3DModelLayerSet(m735Mdl[i], 1);
    }
    Hu3DMotionTimeSet(m735Mdl[i], m735Side[i] == BOWSER ? 120.0f : 0.0f);
}

static void m735Count(void)
{
    s32 i, n = 0;

    for (i = 0; i < TILES; i++) {
        n += m735Side[i] == HEROES;
    }
    S32AT(m735Game, 892) = n;
    S32AT(m735Game, 896) = TILES - n;
}

/* 24C0, when everything is made */
void m735_BowserSetup(u32 s6)
{
    s32 i;

    m735Game = U32AT(s6, 20);
    for (i = 0; i < 4; i++) {
        S32AT(m735Game, 52 + i * 52 + 24) = HEROES;
        m735Goal[i] = -1;
    }
    m735Goal[4] = -1;
    bbCreate(SCALE, SPEED, BB_CAN_JUMP | BB_CAN_PUNCH);
    bb.pos.x = 0.0f;
    bb.pos.y = 0.0f;
    bb.pos.z = MIDZ + STEP;
    bbPut();
    m735Count();
}

/* a ground pound at x, z turns the tiles there */
static s32 m735Flip(f32 x, f32 z)
{
    s32 i, n = 0;

    for (i = 0; i < TILES; i++) {
        if (m735Mdl[i] < 0 || bbDist(m735Pos[i].x - x, m735Pos[i].z - z) >= REACH) {
            continue;
        }
        Hu3DModelAttrSet(m735Mdl[i], HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(m735Mdl[i], HU3D_MOTATTR_PAUSE);
        if (m735Side[i] == BOWSER) {
            Hu3DModelAttrSet(m735Mdl[i], HU3D_MOTATTR_REV);
        }
        else {
            Hu3DModelAttrReset(m735Mdl[i], HU3D_MOTATTR_REV);
        }
        m735Side[i] ^= 1;
        n++;
    }
    if (n > 0) {
        Mp7HuAudFXPlay(1544);
        m735Count();
    }
    return n;
}

/* B2AC, instead of MP7's own look at the ground pounds */
void m735_BowserFlips(u32 s6)
{
    s32 i;
    u32 hero;

    if (!m735Game) {
        return;
    }
    for (i = 0; i < 4; i++) {
        hero = m735Game + 52 + i * 52;
        if (U32AT(hero, 0) && (MgPlayerColAttrCheck(PpcEraPlayerToNative(U32AT(hero, 0)), 512) & 0xFFFF)) {
            m735Flip(F32AT(hero, 4), F32AT(hero, 12));
        }
    }
}

/* ---- the computer: a corner where four tiles meet, 0 to 15 ---- */

static void m735Corner(s32 no, f32 *x, f32 *z)
{
    *x = (no % 4 - no / 4) * STEP;
    *z = MIDZ + (no % 4 + no / 4 - 3) * STEP;
}

/* how many tiles side wins there */
static s32 m735Gain(s32 no, s32 side)
{
    s32 row = no / 4, col = no % 4, i, n = 0;

    for (i = 0; i < 4; i++) {
        n += m735Side[(row + (i >> 1)) * SIDE + col + (i & 1)] == side ? -1 : 1;
    }
    return n;
}

static s32 m735GoalFind(s32 who, f32 x, f32 z)
{
    s32 i, k, best = -1;
    f32 tx, tz, v, most = -10000.0f;

    for (i = 0; i < 16; i++) {
        for (k = 0; k < 4 && (who == 4 || k == who || m735Goal[k] != i); k++) {
        }
        if (k < 4) {
            continue;
        }
        m735Corner(i, &tx, &tz);
        v = m735Gain(i, who == 4 ? BOWSER : HEROES) * 260.0f - bbDist(tx - x, tz - z) + frandmod(160);
        if (v > most) {
            most = v;
            best = i;
        }
    }
    return best;
}

/* 17BCC: the computer's own pad comes by here */
void m735_BowserPads(u32 player, s32 *x, s32 *y, s32 *down)
{
    MGPLAYER *hero = PpcEraPlayerToNative(player);
    HuVecF *pos = &hero->actor->pos;
    f32 tx, tz, dx, dz, d;
    s32 i;

    if (!m735Play) {
        return;
    }
    for (i = 0; i < 4 && U32AT(m735Game, 52 + i * 52) != player; i++) {
    }
    *x = *y = *down = 0;
    if (i == 4) {
        return;
    }
    if (pos->y > 25.0f || pos->y < -25.0f) {
        /* up in the air: down again on the tiles */
        if (pos->y > 95.0f && ((m735T + i) & 3) == 0 && hero->mode != MGPLAYER_MODE_HIPDROP) {
            *down = PAD_BUTTON_A;
            m735Bump[i] = 30 + frandmod(40); /* a breath afterwards */
            m735Goal[i] = -1;
        }
        return;
    }
    if (m735Bump[i] > 0) {
        m735Bump[i]--;
        return;
    }
    if (m735Goal[i] < 0 || m735Gain(m735Goal[i], HEROES) <= 0) {
        m735Goal[i] = m735GoalFind(i, pos->x, pos->z);
        m735Bump[i] = 8;
        return;
    }
    m735Corner(m735Goal[i], &tx, &tz);
    dx = tx - pos->x;
    dz = tz - pos->z;
    d = bbDist(dx, dz);
    if (d > 45.0f) {
        *x = (s32)(dx / d * 60.0f);
        *y = (s32)(-dz / d * 60.0f);
    }
    else if (((m735T + i) & 3) == 0) {
        *down = PAD_BUTTON_A;
    }
}

static void m735Com(void)
{
    f32 x, z;

    if (bb.step == BBS_WALK) {
        if (m735Goal[4] < 0 || m735Gain(m735Goal[4], BOWSER) <= 0) {
            m735Goal[4] = m735GoalFind(4, bb.pos.x, bb.pos.z);
        }
        m735Corner(m735Goal[4], &x, &z);
        if (bbComGo(x, z, 30.0f) <= 30.0f && frandmod(10) == 0) {
            bb.btn = PAD_BUTTON_A;
        }
    }
    else if (bb.step == BBS_JUMP && bb.velY < 4.0f && bb.pos.y > 90.0f) {
        bb.btn = PAD_BUTTON_A;
        m735Goal[4] = -1;
    }
}

/* 25F0, every frame of the game */
void m735_BowserMain(u32 s6)
{
    MGPLAYER *hero;
    s32 i, ev;
    f32 dx, dz, d, u, v;

    m735Play = 1;
    m735T++;
    bbPadRead();
    if (bb.com) {
        m735Com();
    }
    if (m735Safe > 0) {
        m735Safe--;
    }
    ev = bbPlay(0.0f, 1);
    u = bb.pos.x + (bb.pos.z - MIDZ);
    v = bb.pos.x - (bb.pos.z - MIDZ);
    u = u > EDGE ? EDGE : (u < -EDGE ? -EDGE : u);
    v = v > EDGE ? EDGE : (v < -EDGE ? -EDGE : v);
    bb.pos.x = (u + v) * 0.5f;
    bb.pos.z = MIDZ + (u - v) * 0.5f;
    if (ev & BBE_FLOP) {
        i = m735Flip(bb.pos.x, bb.pos.z);
        HuAudFXPlay(1455);
        OSReport("m735 bowser: flop turned %d, heroes %d Bowser %d\n", i, S32AT(m735Game, 892), S32AT(m735Game, 896));
    }
    for (i = 0; i < 4; i++) {
        hero = PpcEraPlayerToNative(U32AT(m735Game, 52 + i * 52));
        if (hero == NULL || hero->actor->pos.y < -60.0f) {
            continue;
        }
        dx = hero->actor->pos.x - bb.pos.x;
        dz = hero->actor->pos.z - bb.pos.z;
        d = bbDist(dx, dz);
        if ((ev & BBE_FLOP) && d < 190.0f && hero->actor->pos.y < 40.0f) {
            MgPlayerStunSet(hero, MGPLAYER_STUN_HIT, bbAngle(dx, dz), 45);
        }
        else if ((ev & BBE_PUNCH) && !(bb.punchHit & (1 << i))
            && bbFistHits(hero->actor->pos.x, hero->actor->pos.y, hero->actor->pos.z, 230.0f)) {
            bb.punchHit |= 1 << i;
            MgPlayerStunSet(hero, MGPLAYER_STUN_HIT, bbAngle(dx, dz), 60);
            Mp7HuAudFXPlay(1430);
        }
        if (bbHeroTouch(hero, BODY, 7.0f) && m735Safe == 0 && (bb.step == BBS_WALK || bb.step == BBS_PUNCH)) {
            bbStun(SHOCK);
            m735Safe = SHOCKSAFE;
        }
    }
    bbPut();
    BowserModeLiveInfo(0, S32AT(m735Game, 896));
    BowserModeLiveInfo(1, S32AT(m735Game, 892));
    BowserModeLiveInfo(2, m735T < GAME_FRAMES ? (GAME_FRAMES - m735T + 59) / 60 : 0);
    BowserModeLiveInfo(3, bb.step == BBS_STUN ? 1 : (bb.step == BBS_JUMP ? 2 : 0));
    if (m735T % 120 == 0) {
        OSReport("m735 bowser: at %d %d step %d, heroes %d Bowser %d\n", (s32)bb.pos.x, (s32)bb.pos.z, bb.step,
            S32AT(m735Game, 892), S32AT(m735Game, 896));
    }
}

void m735_BowserStop(void)
{
    m735Play = 0;
    bbStepSet(BBS_OFF);
    bb.pos.y = 0.0f;
    bbPut();
    bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

/* 29D4: TRUE = the heroes have won (all four), else nobody has (= Bowser has) */
s32 m735_BowserResult(u32 game)
{
    s32 i, won = S32AT(game, 892) > S32AT(game, 896);

    for (i = 0; i < 4; i++) {
        U8AT(game, 100 + i * 52) = (u8)won;
    }
    U8AT(game, 361) = (u8)won;
    S32AT(game, 264) = 2; /* MP7 plays the winners' music for two */
    bbMotSet(won ? BBM_HIT : BBM_LAUGH, won ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    return won;
}

#ifdef __cplusplus
}
#endif
