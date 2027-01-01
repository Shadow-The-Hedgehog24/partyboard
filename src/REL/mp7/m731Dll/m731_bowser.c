#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Be My Chum! (m731), Bowser calls the sea creatures, four heroes swim.
 *
 * MP7's calls stay: Lakitu (A), Cheep Cheep (B), Blooper (X), Sushi (Y). Kyle's design for Bowser: the call that did
 * nothing in MP7 is "Koopa Kids" (L or R) now: three Kids fly over and each drops a Bob-omb into the water. It sinks,
 * flashes red and blows up; whoever is in the blast is out. It takes as long as the other calls until the next one.
 * Bowser wins when all four are out, else all four heroes win. With no controller synced to the app the computer plays
 * Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). His object up there is made with a character nobody plays and is
 * never shown (Bowser stands in its place), and the hero is made by MP7's own code as a fourth of the team.
 *
 * Read from the recompiled code (m731_recomp.c); the water is x -800 to 800, y 0 to 840, z 0:
 *  the solo's object (97E4): +28 place, +40 model, +42 the bubble with the word, +52 a call runs;
 *  a hero's (ABDC, a list from m731_s6 + 328 on): +0 the next, +20 seat, +32 pad (-1 computer), +90 out, +92 what
 *   the computer does (3 = goes to +100 +104), +128 place, +140 the place before;
 *  B71C(place, radius) = everybody in this circle is out; m731_s6 + 232 the mic: +24 the word.
 * Hooks in m731_recomp.c: m731_BowserSeat, m731_BowserSolo and m731_BowserHero (2430), m731_BowserMain and
 * m731_BowserBlast (2850), m731_BowserCall and m731_BowserKids (A234), m731_BowserEnd (9E40), one more to count (B254,
 * B2D8), the words (8680). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"
#include "../m757Dll/bowser_mic.h"
#include "../m757Dll/bowser_kid.h"

/* tuning (Kyle can change these after playtesting) */
#define KID_SPEED 15.0f
#define KID_Y 960.0f
#define SINK 5.0f
#define FLASH 75
#define BLAST 145.0f    /* round, to the hero's middle (MP7 adds his 35) */

typedef struct {
    s32 on;       /* 1 sinks and lies, 2 blows up */
    s32 time;
    f32 x, y, deep;
} M731BOMB;

static s32 m731State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m731Solo;
static u32 m731S6;
static s32 m731Play;
static s32 m731T;
static s32 m731Way;   /* the Kids fly to the right (1) or left (-1) */
static f32 m731Drop[3];
static M731BOMB m731Bomb[3];
static s32 m731Blast; /* the next bomb B71C is asked about */
static s32 m731Last = 255;

extern void m731_BowserWords(void);

s32 m731_BowserOn(void)
{
    if (m731State == 0) {
        m731State = BowserModeMp7Take(731) ? 1 : -1;
        if (m731State > 0) {
            bsInit();
        }
    }
    return m731State > 0;
}

/* 2430: MP7 makes the solo next (1) or did (0) */
void m731_BowserSeat(s32 on)
{
    if (m731_BowserOn()) {
        if (on) {
            m731_BowserWords();
            bmPut(0, 0, 0);
        }
        bmSeat(on);
    }
}

u32 m731_BowserFourth(void)
{
    return bs.seat;
}

static void m731Draw(HU3DMODEL *model, Mtx mtx)
{
    M731BOMB *b;
    s32 i, red;
    f32 t;

    for (i = 0; i < 3; i++) {
        b = &m731Bomb[i];
        if (b->on == 1) {
            red = b->time < FLASH && (b->time & (b->time < 30 ? 4 : 8));
            bdBegin(mtx, 0);
            if (b->time < FLASH) {
                bdColor(255, 40, 20, red ? 90 : 35);
                bdBall(mtx, b->x, b->y, 0.0f, BLAST);
            }
            /* feet, body, shine, fuse */
            bdColor(250, 170, 40, 255);
            bdBall(mtx, b->x - 20.0f, b->y - 40.0f, 10.0f, 16.0f);
            bdBall(mtx, b->x + 20.0f, b->y - 40.0f, 10.0f, 16.0f);
            bdColor(red ? 255 : 25, red ? 40 : 25, red ? 25 : 45, 255);
            bdBall(mtx, b->x, b->y, 12.0f, 46.0f);
            bdColor(255, 255, 255, 235);
            bdBall(mtx, b->x - 15.0f, b->y + 6.0f, 20.0f, 10.0f);
            bdBall(mtx, b->x + 15.0f, b->y + 6.0f, 20.0f, 10.0f);
            bdColor(20, 20, 30, 255);
            bdBall(mtx, b->x - 14.0f, b->y + 5.0f, 24.0f, 4.0f);
            bdBall(mtx, b->x + 14.0f, b->y + 5.0f, 24.0f, 4.0f);
            bdBegin(mtx, 1);
            bdFireball(mtx, b->x, b->y + 62.0f, 14.0f, 11.0f, m731T);
        }
        else if (b->on == 2) {
            t = b->time / 26.0f;
            bdBegin(mtx, 1);
            bdColor(255, 120, 30, (s32)(220.0f * (1.0f - t)));
            bdBall(mtx, b->x, b->y, 14.0f, BLAST * (0.4f + 0.7f * t));
            bdColor(255, 240, 170, (s32)(255.0f * (1.0f - t)));
            bdBall(mtx, b->x, b->y, 16.0f, BLAST * (0.25f + 0.45f * t));
        }
    }
    for (i = 0; i < 3; i++) {
        if (kid[i].on && kid[i].mdl < 0) {
            /* no model on this disc */
            bdBegin(mtx, 0);
            bdColor(90, 200, 90, 255);
            bdBall(mtx, kid[i].pos.x, kid[i].pos.y + 40.0f, 0.0f, 45.0f);
        }
    }
}

static void m731Hide(void)
{
    if (m731Solo) {
        Hu3DModelAttrSet(S16AT(m731Solo, 40), HU3D_ATTR_DISPOFF);
    }
}

void m731_BowserSolo(u32 solo)
{
    s32 i;

    m731_BowserSeat(0);
    if (!m731_BowserOn()) {
        return;
    }
    m731Solo = solo;
    bbCreate(1.0f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bb.pos = VECAT(solo, 28);
    bb.rot = 0.0f;
    bbPut();
    Hu3DModelLayerSet(bb.mdl, Hu3DData[S16AT(solo, 40)].layerNo);
    kidCreate(3, 1.0f);
    for (i = 0; i < 3; i++) {
        if (kid[i].mdl >= 0) {
            Hu3DModelLayerSet(kid[i].mdl, 4);
        }
    }
    bdCreate(m731Draw, 5, 1);
    m731Hide();
}

/* 2430, the fourth hero is made: between the three */
void m731_BowserHero(u32 hero)
{
    if (hero) {
        F32AT(hero, 128) = F32AT(hero, 140) = 0.0f;
        F32AT(hero, 132) = F32AT(hero, 144) = 600.0f;
        F32AT(hero, 136) = F32AT(hero, 148) = 0.0f;
        { HuVecF hv_ = VECAT(hero, 128); Hu3DModelPosSetV(S16AT(hero, 88), &hv_); }
    }
    OSReport("m731 bowser: hero %d is the fourth\n", bs.seat);
}

/* A234: a call, -1 = none */
s32 m731_BowserCall(s32 call, u32 s6)
{
    u32 mic = U32AT(s6, 232);

    if (mic) {
        U32AT(mic, 24) = (u32)-1;
    }
    if (call < 0) {
        return call;
    }
    if (bb.com && frandmod(5) == 0) {
        call = 4;
    }
    m731Last = call;
    bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.2f);
    return call;
}

/* A234, the fifth call */
void m731_BowserKids(void)
{
    s32 i;

    m731Way = frandmod(2) ? 1 : -1;
    for (i = 0; i < 3; i++) {
        kid[i].pos.x = -m731Way * (1050.0f + i * 260.0f);
        kid[i].pos.y = KID_Y + i * 18.0f;
        kid[i].pos.z = 0.0f;
        kid[i].rot = m731Way * 65.0f;
        kid[i].hop = i * 0.3f;
        kid[i].work = 0;
        kidShow(i, 1);
        /* one third of the water each */
        m731Drop[i] = m731Way * ((1 - i) * 480.0f + frandmod(360) - 180.0f);
    }
    Mp7HuAudFXPlay(1430);
}

static void m731KidRun(s32 i)
{
    M731BOMB *b = &m731Bomb[i];

    if (!kid[i].on) {
        return;
    }
    kid[i].pos.x += m731Way * KID_SPEED;
    kid[i].hop += 0.035f;
    if (kid[i].hop >= 1.0f) {
        kid[i].hop -= 1.0f;
    }
    kidPut(i);
    if (!kid[i].work && (kid[i].pos.x - m731Drop[i]) * m731Way >= 0.0f) {
        kid[i].work = 1;
        b->on = 1;
        b->x = kid[i].pos.x;
        b->y = kid[i].pos.y - 20.0f;
        b->deep = 120.0f + frandmod(520);
        b->time = (s32)((b->y - b->deep) / SINK) + FLASH / 2;
        b->time = b->time < FLASH + 20 ? FLASH + 20 : b->time;
        HuAudFXPlay(1469);
    }
    if (kid[i].pos.x * m731Way > 1150.0f) {
        kidShow(i, 0);
    }
}

/* the computer's heroes swim out of a blast to come */
static void m731Fear(u32 hero)
{
    s32 i;
    f32 dx, dy, d;

    for (i = 0; i < 3; i++) {
        dx = F32AT(hero, 128) - m731Bomb[i].x;
        dy = F32AT(hero, 132) - m731Bomb[i].y;
        d = bbDist(dx, dy);
        if (m731Bomb[i].on == 1 && m731Bomb[i].time < FLASH + 40 && d < BLAST + 90.0f) {
            if (d < 1.0f) {
                dx = d = 1.0f;
            }
            dx = m731Bomb[i].x + dx / d * (BLAST + 180.0f);
            dy = m731Bomb[i].y + dy / d * (BLAST + 180.0f);
            F32AT(hero, 100) = dx < -760.0f ? m731Bomb[i].x + BLAST + 180.0f : (dx > 760.0f ? m731Bomb[i].x - BLAST - 180.0f : dx);
            F32AT(hero, 104) = dy < 30.0f ? 30.0f : (dy > 810.0f ? 810.0f : dy);
            S32AT(hero, 92) = 3;
        }
    }
}

/* 2850, every frame of the game */
void m731_BowserMain(u32 s6)
{
    s32 i, k = 0, n = 0;
    u32 hero;

    m731S6 = s6;
    m731Play = 1;
    m731T++;
    m731Blast = 0;
    m731Hide();
    bbPadRead();
    bmPlay();
    if (bb.motNow == BBM_PUNCH && Hu3DMotionTimeGet(bb.mdl) > 56.0f) {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    for (i = 0; i < 3; i++) {
        m731KidRun(i);
        if (m731Bomb[i].on == 1) {
            if (m731Bomb[i].y > m731Bomb[i].deep) {
                m731Bomb[i].y -= SINK;
            }
            if (--m731Bomb[i].time <= 0) {
                m731Bomb[i].on = 2;
                Mp7HuAudFXPlay(1491);
            }
            n++;
        }
        else if (m731Bomb[i].on == 2 && ++m731Bomb[i].time >= 26) {
            m731Bomb[i].on = 0;
        }
    }
    for (hero = U32AT(s6, 328), i = 0; hero != s6 + 0x148 && i < 4; hero = U32AT(hero, 0), i++) {
        if (!U8AT(hero, 90)) {
            k |= 1 << U32AT(hero, 20);
            if (S32AT(hero, 32) < 0) {
                m731Fear(hero);
            }
        }
        else {
            boOut(1 << U32AT(hero, 20));
        }
    }
    BowserModeLiveInfo(0, U8AT(m731Solo, 52) ? 1 : 0);
    BowserModeLiveInfo(1, k);
    BowserModeLiveInfo(2, m731Last);
    BowserModeLiveInfo(3, n);
    if (m731T % 120 == 0) {
        OSReport("m731 bowser: in %x, call %d %d, bombs %d\n", k, U8AT(m731Solo, 52), m731Last, n);
    }
}

/* 2850: the next bomb that blows up right now, for B71C; 0 = no more */
u32 m731_BowserBlast(void)
{
    static HuVecF pos;

    while (m731Blast < 3) {
        M731BOMB *b = &m731Bomb[m731Blast++];

        if (b->on == 2 && b->time < 9) {
            pos.x = b->x;
            pos.y = b->y;
            pos.z = 0.0f;
            { static u32 s_; return PpcSyncVec(&s_, &pos); }
        }
    }
    return 0;
}

/* 9E40, the picture at the end */
void m731_BowserEnd(s32 won)
{
    s32 i;

    if (!m731_BowserOn()) {
        return;
    }
    m731Play = 0;
    bmPut(0, 0, 0);
    for (i = 0; i < 3; i++) {
        m731Bomb[i].on = 0;
        kidShow(i, 0);
    }
    bbMotSet(won ? BBM_LAUGH : BBM_HIT, won ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE, 0.0f, 1.0f);
}

#ifdef __cplusplus
}
#endif
