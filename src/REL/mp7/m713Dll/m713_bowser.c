#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Take Me Ohm (m713) with Bowser in the arena.
 *
 * The four heroes jump over the sparks as in Mario Party 7. Kyle's design:
 *  - Bowser walks among them, slower than every hero. A = jump, A in the air = belly flop;
 *  - the sparks don't put him out: a spark stuns him for a second, and the third one turns him into Electro
 *    Bowser for 5 seconds: who touches him then is out;
 *  - a belly flop as Electro Bowser ends it early and sends an electric ring outward, that must be jumped;
 *  - as himself his belly flop staggers the heroes close to it, and bumping into one staggers that one a bit.
 * A hero who still stands when the time is up wins. Bowser wins when all four are out (MP7 stops at the last
 * one). With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m713_recomp.c), s6 = m713_s6:
 *  players at s6 +240 + 4 i: +16 what hit them (a spark sets one of 0x3F0, m713_f1_3448 then puts them out),
 *   +100 MGPLAYER, +116 out; sparks (5) at s6 +256 + 4 i: +108 the look, its +1152 the spark: +104 on, +20 one
 *   end (x y z), +32 the other end. A hero whose feet are above the spark's y is safe.
 * Hooks in m713_recomp.c, in the game's controller (m713_f1_1B00): m713_BowserMain every frame after MP7's own
 * hit check, m713_BowserOver in m713_f1_2754 (MP7: over when 3 are out). */
#include "../m757Dll/bowser_body.h"

#define PLAYER(s6, i) U32AT(s6, 240 + (i) * 4)
#define HERO(s6, i) (PpcEraPlayerToNative(U32AT(PLAYER(s6, i), 100)))
#define HEROOUT(s6, i) (U8AT(PLAYER(s6, i), 116) != 0)
#define HEROHIT(s6, i) (U16AT(PLAYER(s6, i), 16) |= 0x10)

/* tuning (Kyle can change these after playtesting) */
#define M713_SCALE 0.8f
#define M713_SPEED 8.5f
#define M713_SPARK_R 60.0f     /* how wide he is for the sparks */
#define M713_STUN 60           /* a spark: 1 second */
#define M713_SAFE 60           /* no new spark this long after the stun */
#define M713_SHOCKS 3
#define M713_ELECTRO 300       /* 5 seconds */
#define M713_ELECTRO_R 125.0f
#define M713_RING_SPEED 13.0f
#define M713_RING_MAX 900.0f
#define M713_FLOP_R 230.0f
#define M713_BODY 95.0f
#define M713_EDGE 420.0f

static s32 m713State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m713Made;
static s32 m713Shocks;
static s32 m713Safe;
static s32 m713Electro;
static s32 m713Bump[4];
static s32 m713ComT;
static s32 m713End;
static s32 m713LogT;

static s32 m713BowserOn(void)
{
    if (m713State == 0) {
        m713State = BowserModeMp7Take(713) ? 1 : -1;
    }
    return m713State > 0;
}

/* m713_f1_2754: how many must be out for the end (MP7: 3) */
u32 m713_BowserOver(u32 out)
{
    return (m713BowserOn() && (s32)out < 4) ? 0 : out;
}

/* distance from Bowser to the line of a spark, on the ground */
static f32 m713SparkDist(u32 spark)
{
    f32 ax = F32AT(spark, 20), az = F32AT(spark, 28);
    f32 dx = F32AT(spark, 32) - ax, dz = F32AT(spark, 40) - az;
    f32 len = dx * dx + dz * dz;
    f32 t = 0.0f;

    if (len > 0.01f) {
        t = ((bb.pos.x - ax) * dx + (bb.pos.z - az) * dz) / len;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    }
    return bbDist(ax + dx * t - bb.pos.x, az + dz * t - bb.pos.z);
}

static void m713Sparks(u32 s6)
{
    s32 i;
    u32 obj, spark;

    if (m713Safe > 0) {
        m713Safe--;
        return;
    }
    if (m713Electro > 0) {
        return;
    }
    for (i = 0; i < 5; i++) {
        obj = U32AT(s6, 256 + i * 4);
        obj = obj ? U32AT(obj, 108) : 0;
        spark = obj ? U32AT(obj, 1152) : 0;
        if (spark == 0 || U8AT(spark, 104) != 1 || bb.pos.y > F32AT(spark, 24) || m713SparkDist(spark) > M713_SPARK_R) {
            continue;
        }
        m713Shocks++;
        OSReport("m713 bowser: shock %d\n", m713Shocks);
        if (m713Shocks >= M713_SHOCKS) {
            m713Shocks = 0;
            m713Electro = M713_ELECTRO;
            bb.bolts = 1;
            if (bb.step == BBS_WALK) {
                bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 40.0f, 1.0f);
            }
        }
        else {
            bbStun(M713_STUN);
            m713Safe = M713_STUN + M713_SAFE;
        }
        return;
    }
}

static void m713ComPlay(u32 s6)
{
    s32 i, who = -1;
    f32 d, best = 100000.0f;

    for (i = 0; i < 4; i++) {
        if (HEROOUT(s6, i)) {
            continue;
        }
        d = bbDist(HERO(s6, i)->actor->pos.x - bb.pos.x, HERO(s6, i)->actor->pos.z - bb.pos.z);
        if (d < best) {
            best = d;
            who = i;
        }
    }
    if (who < 0) {
        return;
    }
    bbComGo(HERO(s6, who)->actor->pos.x, HERO(s6, who)->actor->pos.z, 60.0f);
    if (bb.step == BBS_JUMP) {
        if (m713ComT == -1 && bb.velY < 2.0f) {
            bb.btn |= PAD_BUTTON_A;
            m713ComT = 90 + frandmod(90);
        }
    }
    else if (m713ComT > 0) {
        m713ComT--;
    }
    else if (best < 260.0f && (m713Electro == 0 || m713Electro < 120)) {
        bb.btn |= PAD_BUTTON_A;
        m713ComT = -1;
    }
}

static void m713Heroes(u32 s6, s32 ev)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        MGPLAYER *hero = HERO(s6, i);
        f32 dx, dz, dist;

        if (HEROOUT(s6, i)) {
            continue;
        }
        dx = hero->actor->pos.x - bb.pos.x;
        dz = hero->actor->pos.z - bb.pos.z;
        dist = bbDist(dx, dz);
        if (m713Bump[i] > 0) {
            m713Bump[i]--;
        }
        if (m713Electro > 0 && dist < M713_ELECTRO_R && hero->actor->pos.y < bb.pos.y + 190.0f
            && hero->actor->pos.y > bb.pos.y - 120.0f) {
            HEROHIT(s6, i);
            OSReport("m713 bowser: player %d touched Electro Bowser\n", i);
            continue;
        }
        if (bb.ring > 0.0f && hero->actor->pos.y < 40.0f) {
            f32 r = bbDist(hero->actor->pos.x - bb.ringPos.x, hero->actor->pos.z - bb.ringPos.z);
            if (r < bb.ring && r > bb.ring - M713_RING_SPEED * 2.0f) {
                HEROHIT(s6, i);
                OSReport("m713 bowser: the ring got player %d\n", i);
                continue;
            }
        }
        if ((ev & BBE_FLOP) && dist < M713_FLOP_R && hero->actor->pos.y < 40.0f) {
            MgPlayerStunSet(hero, MGPLAYER_STUN_HIT, bbAngle(dx, dz), 60);
            m713Bump[i] = 60;
        }
        if (dist < M713_BODY && m713Bump[i] == 0 && bb.step == BBS_WALK && bbDist(bb.sx, bb.sz) > 0.3f
            && hero->actor->pos.y < 100.0f) {
            MgPlayerStunSet(hero, MGPLAYER_STUN_HIT, bbAngle(dx, dz), 25);
            m713Bump[i] = 90;
        }
        bbHeroTouch(hero, M713_BODY, 0.0f);
    }
}

/* m713_f1_1B00, once a frame */
void m713_BowserMain(u32 s6)
{
    s32 mode, i, ev, alive = 0;

    if (!m713BowserOn()) {
        return;
    }
    if (!m713Made) {
        m713Made = 1;
        if (bbCreate(M713_SCALE, M713_SPEED, BB_CAN_JUMP)) {
            bbBoltCreate();
        }
        m713ComT = 120;
    }
    if (bb.mdl < 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (PLAYER(s6, i) == 0) {
            return;
        }
        if (!HEROOUT(s6, i)) {
            alive |= 1 << i;
        }
    }
    mode = MgSeqModeGet();
    if (mode == 5) {
        bbPadRead();
        if (bb.com) {
            m713ComPlay(s6);
        }
        ev = bbPlay(0.0f, 1);
        if (bb.pos.x < -M713_EDGE) bb.pos.x = -M713_EDGE;
        if (bb.pos.x > M713_EDGE) bb.pos.x = M713_EDGE;
        if (bb.pos.z < -M713_EDGE) bb.pos.z = -M713_EDGE;
        if (bb.pos.z > M713_EDGE) bb.pos.z = M713_EDGE;
        m713Sparks(s6);
        if (m713Electro > 0) {
            m713Electro--;
            if (ev & BBE_FLOP) {
                m713Electro = 0;
                bb.ring = 100.0f;
                bb.ringPos = bb.pos;
                m713Safe = M713_SAFE;
            }
            if (m713Electro == 0) {
                bb.bolts = 0;
            }
        }
        m713Heroes(s6, ev);
        if (bb.ring > 0.0f) {
            bb.ring += M713_RING_SPEED;
            if (bb.ring > M713_RING_MAX) {
                bb.ring = 0.0f;
            }
        }
        BowserModeLiveInfo(0, m713Shocks);
        BowserModeLiveInfo(1, (m713Electro + 59) / 60);
        boOut(~alive);
        BowserModeLiveInfo(2, alive);
        BowserModeLiveInfo(3, (bb.step == BBS_STUN ? 1 : 0) | (bb.step == BBS_WALK ? 2 : 0));
        if (++m713LogT >= 120) {
            m713LogT = 0;
            OSReport("m713 bowser: pos %d %d %d shocks %d electro %d alive %x\n", (s32)bb.pos.x, (s32)bb.pos.y, (s32)bb.pos.z,
                m713Shocks, m713Electro, alive);
        }
    }
    else if (mode > 5 && m713End == 0) {
        m713End = 1;
        bb.bolts = 0;
        bb.ring = 0.0f;
        bb.pos.y = 0.0f;
        if (alive == 0) {
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        else {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    else if (mode == 7 && alive != 0) {
        bbShow(0); /* MP7 lines up the winners in the middle */
    }
    bbPut();
}

#ifdef __cplusplus
}
#endif
