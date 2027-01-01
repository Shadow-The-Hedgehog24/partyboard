#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Pyramid Scheme (m744), two hero pairs with a basket each against Bowser.
 *
 * The heroes play MP7's game: pairs 1 + 2 and 3 + 4 carry a basket and catch the falling coins and bags. Bowser is bigger
 * and slower and catches coins with himself. When a pair is close in front of him, A grabs its basket: the pair stands
 * for a second and a half while he takes five coins out; three seconds until the next grab. All that the heroes have
 * together at the end against his count: more than Bowser wins. The left number is the heroes', the right one his.
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m744_recomp.c), g = m744_s6 + 4:
 *  g + 96 + 512 n basket n: +4 and +8 its players, +20 place, +44 coins, +452 five circles of it (12 bytes each);
 *  a player: +12 he can move; g + 1412 + 12 n a number on the screen: +4 the basket it shows, +8 what it shows now;
 *  g + 1120 and g + 1136 the coins and the bags: +8 the first one in use; a link has +8 the next, +16 the thing: +4 place,
 *   +110 its state (0 falls, 1 lies, 3 caught), +116 how near, +120 the basket, +124 gone, +128 its worth.
 * Hooks in m744_recomp.c: m744_BowserSetup (1C0), m744_BowserMain (71C), m744_BowserCaught (2674), m744_BowserStop (87C),
 * m744_BowserPlace (938), m744_BowserResult (F98). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 1.1f
#define SPEED 5.0f      /* a hero 6.4 */
#define FLOOR 400.0f    /* how far from the middle he walks (the baskets 450) */
#define BODY 85.0f
#define REACH 145.0f    /* he catches what is this near */
#define HIGH 230.0f
#define GRAB_COINS 5
#define GRAB_FRAMES 90
#define GRAB_COOL 180
#define GRAB_NEAR 270.0f
#define GRAB_WIDE 75.0f

typedef struct {
    f32 x, y, z;
    s32 t; /* 0 = none */
} GRABCOIN;

extern u8 m744_GwPlayer7[];

static s32 m744State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m744G;
static s32 m744Coins;    /* Bowser's */
static s32 m744Cool;     /* frames until he can grab again */
static s32 m744Grab;     /* frames left of a grab */
static s32 m744Took;
static s32 m744Pair;     /* whose basket; -1 none near */
static s32 m744T;
static s32 m744Wait;     /* the computer: frames until it thinks of grabbing */
static s32 m744Play;
static u32 m744NumPpc; /* what the two numbers read, in the form of a basket */
static GRABCOIN m744Fly[GRAB_COINS];

s32 m744_BowserOn(void)
{
    if (m744State == 0) {
        m744State = BowserModeMp7Take(744) ? 1 : -1;
    }
    return m744State > 0;
}

static u32 m744Basket(s32 n)
{
    return m744G + 96 + n * 512;
}

static s32 m744Heroes(void)
{
    return S16AT(m744Basket(0), 44) + S16AT(m744Basket(1), 44);
}

static void m744Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 p;

    if (!m744Play) {
        return;
    }
    bdBegin(mtx, 0);
    if (m744Pair >= 0) {
        /* this basket is in his reach */
        i = (m744T & 15) < 8;
        bdColor(255, i ? 60 : 160, 20, 210);
        bdRing(F32AT(m744Basket(m744Pair), 20), 4.0f, F32AT(m744Basket(m744Pair), 28), 150.0f, 172.0f);
    }
    for (i = 0; i < GRAB_COINS; i++) {
        if (m744Fly[i].t > 0) {
            p = m744Fly[i].t / 20.0f;
            bdColor(255, 215, 40, 255);
            bdBall(mtx, bb.pos.x + (m744Fly[i].x - bb.pos.x) * p, 130.0f + 160.0f * bdSin((s32)(p * 16.0f), 32),
                bb.pos.z + (m744Fly[i].z - bb.pos.z) * p, 22.0f);
        }
    }
}

/* 1C0, when the baskets are made */
void m744_BowserSetup(u32 g, u32 man)
{
    s32 i;

    if (!m744_BowserOn()) {
        return;
    }
    m744G = g;
    m744Pair = -1;
    m744Wait = 200;
    for (i = 0; i < 2; i++) {
        U32AT(g, 1412 + i * 12 + 4) = (PpcBufAddr(&m744NumPpc, 96u) + (uint32_t)i * 48u);
    }
    bbCreate(SCALE, SPEED, 0);
    bb.pos.x = 0.0f;
    bb.pos.y = 0.0f;
    bb.pos.z = -300.0f;
    bb.rot = 0.0f;
    bbStepSet(BBS_WALK);
    bbPut();
    bdCreate(m744Draw, 5, 1);
}

static void m744Catch(u32 pool)
{
    u32 link, item;
    f32 d;

    for (link = U32AT(m744G, pool + 8); link; link = U32AT(link, 8)) {
        item = U32AT(link, 16);
        if (S32AT(item, 124) || S16AT(item, 110) > 1 || F32AT(item, 8) > HIGH) {
            continue;
        }
        d = bbDist(F32AT(item, 4) - bb.pos.x, F32AT(item, 12) - bb.pos.z);
        if (d < REACH) {
            m744Coins += S16AT(item, 128);
            S16AT(item, 110) = 3;
            S32AT(item, 120) = 2;
            F32AT(item, 116) = 100000.0f;
            S32AT(item, 124) = 1;
            Mp7HuAudFXPlay(6);
            { HuVecF iv_ = VECAT(item, 4); CharEffectCoinGlowCreate(1, &iv_); }
        }
    }
}

/* 2674: a coin that is gone: TRUE = Bowser has it, it is no basket's */
s32 m744_BowserCaught(u32 item)
{
    return m744State > 0 && S16AT(item, 110) == 3 && S32AT(item, 120) == 2;
}

static void m744PairHold(s32 n, s32 free)
{
    S16AT(U32AT(m744Basket(n), 4), 12) = (s16)free;
    S16AT(U32AT(m744Basket(n), 8), 12) = (s16)free;
}

/* the pair in front of him, or -1 */
static s32 m744PairNear(void)
{
    s32 i, best = -1;
    f32 dx, dz, d, bestD = GRAB_NEAR;

    for (i = 0; i < 2; i++) {
        dx = F32AT(m744Basket(i), 20) - bb.pos.x;
        dz = F32AT(m744Basket(i), 28) - bb.pos.z;
        d = bbDist(dx, dz);
        if (d < bestD && fabs(bbDiff(bbAngle(dx, dz), bb.rot)) < GRAB_WIDE && S16AT(m744Basket(i), 44) > 0) {
            best = i;
            bestD = d;
        }
    }
    return best;
}

static void m744Com(void)
{
    static const s32 pools[2] = { 1120, 1136 };
    u32 link, item;
    s32 i;
    f32 d, best = 1000000.0f, x = 0.0f, z = 0.0f;

    for (i = 0; i < 2; i++) {
        for (link = U32AT(m744G, pools[i] + 8); link; link = U32AT(link, 8)) {
            item = U32AT(link, 16);
            if (S16AT(item, 110) > 1) {
                continue;
            }
            d = bbDist(F32AT(item, 4) - bb.pos.x, F32AT(item, 12) - bb.pos.z);
            if (S16AT(item, 128) > 1) {
                d *= 0.6f;
            }
            if (d < best) {
                best = d;
                x = F32AT(item, 4);
                z = F32AT(item, 12);
            }
        }
    }
    if (best < 1000000.0f) {
        bbComGo(x, z, 40.0f);
    }
    if (m744Wait > 0) {
        m744Wait--;
    }
    else if (m744Pair >= 0) {
        bb.btn |= PAD_BUTTON_A;
        m744Wait = 120 + frandmod(300);
    }
}

/* one step out of the way of the baskets, and inside the round floor */
static void m744Keep(void)
{
    s32 i, k;
    f32 dx, dz, d;

    for (i = 0; i < 2; i++) {
        for (k = 0; k < 5; k++) {
            dx = bb.pos.x - F32AT(m744Basket(i), 452 + k * 12);
            dz = bb.pos.z - F32AT(m744Basket(i), 460 + k * 12);
            d = bbDist(dx, dz);
            if (d < BODY + 60.0f && d > 1.0f) {
                bb.pos.x += dx / d * (BODY + 60.0f - d) * 0.5f;
                bb.pos.z += dz / d * (BODY + 60.0f - d) * 0.5f;
            }
        }
    }
    d = bbDist(bb.pos.x, bb.pos.z);
    if (d > FLOOR) {
        bb.pos.x *= FLOOR / d;
        bb.pos.z *= FLOOR / d;
    }
}

static void m744GrabRun(void)
{
    u32 basket = m744Basket(m744Pair);
    GRABCOIN *coin;
    s32 t = GRAB_FRAMES - m744Grab;

    bb.rot += bbDiff(bbAngle(F32AT(basket, 20) - bb.pos.x, F32AT(basket, 28) - bb.pos.z), bb.rot) * 0.3f;
    if (t >= 24 && (t - 24) % 11 == 0 && m744Took < GRAB_COINS) {
        coin = &m744Fly[m744Took];
        m744Took++;
        if (S16AT(basket, 44) > 0) {
            S16AT(basket, 44)--;
            m744Coins++;
            coin->x = F32AT(basket, 20);
            coin->z = F32AT(basket, 28);
            coin->t = 20;
            Mp7HuAudFXPlay(7);
        }
    }
    if (--m744Grab == 0) {
        m744PairHold(m744Pair, 1);
        m744Pair = -1;
        m744Cool = GRAB_COOL;
        bbStepSet(BBS_WALK);
    }
}

/* 71C: every frame of the game */
void m744_BowserMain(void)
{
    s32 i, info = 0;

    if (m744State <= 0) {
        return;
    }
    m744Play = 1;
    m744T++;
    bbPadRead();
    for (i = 0; i < GRAB_COINS; i++) {
        if (m744Fly[i].t > 0) {
            m744Fly[i].t--;
        }
    }
    if (m744Grab > 0) {
        m744GrabRun();
        info = 2;
    }
    else {
        if (m744Cool > 0) {
            m744Cool--;
        }
        m744Pair = m744Cool == 0 ? m744PairNear() : -1;
        if (bb.com) {
            m744Com();
        }
        if (m744Pair >= 0) {
            info = 1;
            if (bb.btn & PAD_BUTTON_A) {
                m744Grab = GRAB_FRAMES;
                m744Took = 0;
                m744PairHold(m744Pair, 0);
                bbStepSet(BBS_OFF);
                bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 6.0f, 0.45f);
                Mp7HuAudFXPlay(1430);
                OSReport("m744 bowser: grabs from pair %d (%d coins)\n", m744Pair, S16AT(m744Basket(m744Pair), 44));
            }
        }
        bbPlay(0.0f, 1);
        m744Keep();
    }
    m744Catch(1120);
    m744Catch(1136);
    bbPut();
    S16AT(PpcBufAddr(&m744NumPpc, 96u), 44) = (s16)m744Heroes();
    S16AT((PpcBufAddr(&m744NumPpc, 96u) + 48u), 44) = (s16)m744Coins;
    for (i = 0; i < 2; i++) {
        if (S16AT(m744G, 1412 + i * 12 + 8) > S16AT((PpcBufAddr(&m744NumPpc, 96u) + (uint32_t)i * 48u), 44)) {
            S16AT(m744G, 1412 + i * 12 + 8) = S16AT((PpcBufAddr(&m744NumPpc, 96u) + (uint32_t)i * 48u), 44); /* the numbers only count up */
        }
    }
    BowserModeLiveInfo(0, m744Coins);
    BowserModeLiveInfo(1, m744Heroes());
    BowserModeLiveInfo(2, (m744Cool + 59) / 60);
    BowserModeLiveInfo(3, info);
    if (m744T % 120 == 0) {
        OSReport("m744 bowser: at %d %d, Bowser %d, heroes %d + %d\n", (s32)bb.pos.x, (s32)bb.pos.z, m744Coins,
            S16AT(m744Basket(0), 44), S16AT(m744Basket(1), 44));
    }
}

/* 87C: time is up */
void m744_BowserStop(void)
{
    if (m744State <= 0) {
        return;
    }
    m744Play = 0;
    bbStepSet(BBS_OFF);
    bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

/* 938: behind the white wipe everybody goes to his place for the end */
void m744_BowserPlace(void)
{
    if (m744State <= 0) {
        return;
    }
    bb.pos.x = 0.0f;
    bb.pos.z = -330.0f;
    bb.rot = 0.0f;
    bbPut();
}

/* F98: MP7 makes everybody cheer who has a coin and shows his coins; all four win, or nobody (= Bowser has) */
void m744_BowserResult(void)
{
    s32 i, won;

    if (m744State <= 0) {
        return;
    }
    won = m744Heroes() > m744Coins;
    OSReport("m744 bowser: end, heroes %d, Bowser %d\n", m744Heroes(), m744Coins);
    for (i = 0; i < 2; i++) {
        if (!won) {
            S16AT(m744Basket(i), 44) = 0;
        }
        else if (S16AT(m744Basket(i), 44) == 0) {
            S16AT(m744Basket(i), 44) = 1;
        }
    }
    if (won) {
        for (i = 0; i < 4; i++) {
            S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = 10;
        }
    }
    bbMotSet(won ? BBM_HIT : BBM_LAUGH, won ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

#ifdef __cplusplus
}
#endif
