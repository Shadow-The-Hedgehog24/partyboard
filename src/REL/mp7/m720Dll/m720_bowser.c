#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Number Crunchers (m720), Bowser calls the Thwomps, four heroes below.
 *
 * MP7's calls stay (1, 2, 3, Square, Circle on the mic library's buttons). Kyle's design for Bowser:
 *  - he stands at the end of the middle row; Z (L or R on the app's pad) = he rears back for 1.5 s while the middle
 *    row glows red and smokes, then his fire runs along the row: whoever is on it is out. The row burns for 10
 *    seconds and cannot be crossed, so the heroes are split in two; the next fire can come 12 seconds after the
 *    row went out;
 *  - the game takes 35 seconds. Bowser wins when all four are out, else all four heroes win. With no controller
 *    synced to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). MP7's object for the solo is made with a character nobody plays and
 * is never shown (Bowser stands there), and the hero himself is made as a fourth object like the team's three.
 *
 * Read from the recompiled code (m720_recomp.c):
 *  a team member's object: +16 place, +52 in, +53 done falling, +68 seat, +76 model, +100 MGPLAYER;
 *  the solo's object: +20 its model, +60 place (680, 100, 0);
 *  the manager m720_s6 + 20 knows the first three of the team; +228 + 4 i a pillar's Thwomp, 0 rests, else it warns,
 *   falls or rises. Pillars 0 to 8: x -350, 0, 350 for each of z -350, 0, 350.
 * Hooks in m720_recomp.c: m720_BowserSeat, m720_BowserSolo and m720_BowserHero (6240), m720_BowserMain (6FA0),
 * m720_BowserOut (6FA0, 7100, 7170), m720_BowserLaugh (E9F8), m720_BowserBurn (EDC, 1448), m720_BowserPads (15854:
 * the computer's pad), the time (6D54, 6FA0). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"
#include "../m757Dll/bowser_mic.h"

/* tuning (Kyle can change these after playtesting) */
#define GAME_TIME 35.0f
#define WARN 90       /* he rears back */
#define BURN 600
#define COOL 720      /* after the fire is out */
#define ROW_HALF 125.0f
#define PILLAR 350.0f

#define FIRE_NO 0
#define FIRE_WARN 1
#define FIRE_BURN 2

static s32 m720State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m720Hero[4]; /* 0 = the fourth, 1 to 3 as MP7 has them */
static u32 m720Solo;
static s32 m720Fire;
static s32 m720FireT;
static s32 m720Cool;
static s32 m720Play;
static s32 m720T;
static s32 m720Goal = -1; /* the fourth's pillar when the computer plays him */
static s32 m720Rest;

s32 m720_BowserOn(void)
{
    if (m720State == 0) {
        m720State = BowserModeMp7Take(720) ? 1 : -1;
        if (m720State > 0) {
            bsInit();
        }
    }
    return m720State > 0;
}

/* 6240, before MP7 makes an object: see bmSeat */
void m720_BowserSeat(s32 step)
{
    bmSeat(step);
}

s32 m720_BowserFourth(void)
{
    return bs.seat;
}

static void m720Hide(void)
{
    if (m720Solo) {
        Hu3DModelAttrSet(S16AT(m720Solo, 20), HU3D_ATTR_DISPOFF);
    }
}

static void m720Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k;
    f32 t, x;

    if (!m720Play || m720Fire == FIRE_NO) {
        return;
    }
    bdBegin(mtx, 0);
    if (m720Fire == FIRE_WARN) {
        for (i = 0; i < 3; i++) {
            x = (i - 1) * PILLAR;
            bdColor(255, 40, 0, 70 + (s32)(60.0f * (f32)sin(m720T * 0.4)) + m720FireT / 2);
            bdRect(x, 3.0f, 0.0f, 100.0f, 100.0f, 0.0f);
            for (k = 0; k < 4; k++) {
                t = ((m720T * 2 + k * 30 + i * 11) % 120) / 120.0f;
                bdColor(70, 60, 60, (s32)(130.0f * (1.0f - t)));
                bdBall(mtx, x + 60.0f * (f32)sin(k * 2.1 + i), 10.0f + t * 170.0f, 50.0f * (f32)cos(k * 1.7), 18.0f + t * 26.0f);
            }
        }
        return;
    }
    bdColor(40, 12, 5, 150);
    bdRect(0.0f, 2.0f, 0.0f, PILLAR + 100.0f, 100.0f, 0.0f);
    bdBegin(mtx, 1);
    /* the fire runs along the row, then it burns down at the end */
    t = m720FireT < 24 ? m720FireT / 24.0f : 1.0f;
    k = BURN - m720FireT;
    for (i = 0; i < 7; i++) {
        x = 450.0f - i * 150.0f;
        if (i <= t * 7.0f) {
            bdFlames(x, 0.0f, 0.0f, 95.0f, (k < 60 ? 0.3f + k / 85.0f : 1.0f) * 130.0f, m720T + i * 13);
        }
    }
    if (m720FireT < 70) {
        /* out of his mouth, down to the row */
        for (i = 0; i < 6; i++) {
            t = ((m720T * 4 + i * 20) % 120) / 120.0f;
            bdFireball(mtx, bb.pos.x - 75.0f - t * 130.0f, bb.pos.y + 185.0f - t * 215.0f, 0.0f, 24.0f + t * 34.0f, m720T + i);
        }
    }
}

/* 6240, after the solo's object was made */
void m720_BowserSolo(u32 solo)
{
    m720Solo = solo;
    m720_BowserSeat(0);
    bmPut(0, 0, 0);
    bbCreate(1.1f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bb.pos.x = 690.0f;
    bb.pos.y = 100.0f;
    bb.pos.z = 0.0f;
    bb.rot = -90.0f;
    bbPut();
    Hu3DModelLayerSet(bb.mdl, 4);
    bdCreate(m720Draw, 5, 1);
    m720Hide();
    m720Cool = 240; /* not right at the start */
}

/* 6240, after a hero's object was made */
void m720_BowserHero(s32 i, u32 obj)
{
    HuVecF pos;

    m720Hero[i] = obj;
    if (i == 0) {
        m720_BowserSeat(0);
        if (obj) {
            /* MP7's three start in a triangle; the far pillar in the middle is free */
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = -PILLAR;
            VECAT(obj, 16) = pos;
            Hu3DModelPosSetV(S16AT(obj, 76), &pos);
            MgActorPosSet((PpcEraPlayerToNative(U32AT(obj, 100)))->actor, &pos);
        }
        OSReport("m720 bowser: hero %d is the fourth, the solo is character %d\n", bs.seat, S32AT(m720Solo, 52));
    }
}

static s32 m720In(s32 i)
{
    return m720Hero[i] != 0 && U8AT(m720Hero[i], 52) != 0;
}

/* what the counting loops get: 0 = all four are done falling, 1 = how many are out (3 = all of them, which is
 * MP7's "the solo has won") */
s32 m720_BowserOut(s32 kind)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += m720In(i);
        if (kind == 0 && !m720In(i) && m720Hero[i] && !U8AT(m720Hero[i], 53)) {
            return 0;
        }
    }
    if (kind == 0) {
        m720Play = 0;
        bmPut(0, 0, 0);
        return 1;
    }
    return n == 0 ? 3 : (n >= 3 ? 0 : 3 - n);
}

/* ---- the pads of the computer's heroes ---- */

static s32 m720Hot(void)
{
    return m720Play && m720Fire != FIRE_NO;
}

static s32 m720Thwomp(u32 s6, s32 pillar)
{
    return S32AT(U32AT(s6, 20), 228 + pillar * 4);
}

/* the computer's own pad comes by here: off the burning row, and not onto it; TRUE = x, y and down are ours */
s32 m720_BowserPads(u32 player, s32 *x, s32 *y, s32 *down)
{
    HuVecF *pos = &(PpcEraPlayerToNative(player))->actor->pos;
    f32 z = pos->z < 0.0f ? -pos->z : pos->z;

    if (!m720Hot()) {
        return 0;
    }
    if (z < 215.0f) {
        *y = pos->z < 0.0f ? 60 : -60;
        *x = 0;
        *down = (z > 60.0f && z < 110.0f && pos->y < 5.0f && (m720T & 3) == 0) ? PAD_BUTTON_A : 0;
        return 1;
    }
    if ((pos->z < 0.0f && *y < -15) || (pos->z > 0.0f && *y > 15)) {
        *y = 0;
        *down = 0;
        return 1;
    }
    return 0;
}

static void m720FourCom(u32 s6)
{
    static const s8 side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    MGPLAYER *hero = PpcEraPlayerToNative(U32AT(m720Hero[0], 100));
    HuVecF *pos = &hero->actor->pos;
    s32 at, col, row, i, k, x, y, down = 0, num = 0;
    s32 can[4];
    f32 dx, dz, d;

    col = pos->x < -PILLAR * 0.5f ? 0 : (pos->x > PILLAR * 0.5f ? 2 : 1);
    row = pos->z < -PILLAR * 0.5f ? 0 : (pos->z > PILLAR * 0.5f ? 2 : 1);
    at = row * 3 + col;
    if (m720Rest > 0) {
        m720Rest--;
    }
    if (m720Goal < 0) {
        m720Goal = at;
    }
    if (at == m720Goal && (m720Thwomp(s6, at) != 0 || (m720Rest == 0 && frandmod(120) == 0) || (row == 1 && m720Hot()))) {
        for (k = 0; k < 4; k++) {
            if (col + side[k][0] < 0 || col + side[k][0] > 2 || row + side[k][1] < 0 || row + side[k][1] > 2) {
                continue;
            }
            i = at + side[k][0] + side[k][1] * 3;
            if (m720Thwomp(s6, i) == 0 && !(i / 3 == 1 && m720Hot())) {
                can[num++] = i;
            }
        }
        if (num > 0) {
            m720Goal = can[frandmod(num)];
            m720Rest = 60;
        }
    }
    dx = (m720Goal % 3 - 1) * PILLAR - pos->x;
    dz = (m720Goal / 3 - 1) * PILLAR - pos->z;
    d = bbDist(dx, dz);
    if (d > 35.0f) {
        x = (s32)(dx / d * 60.0f);
        y = (s32)(-dz / d * 60.0f);
        /* the jump over the gap */
        if (d > 210.0f && d < 270.0f && pos->y < 5.0f && (m720T & 3) == 0) {
            down = PAD_BUTTON_A;
        }
    }
    else {
        x = y = 0;
    }
    m720_BowserPads(PpcEraPlayerFromNative(hero), &x, &y, &down);
    MgPlayerPadSet(hero, x, y, down, down ? down : (pos->y > 5.0f ? PAD_BUTTON_A : 0));
}

/* 6FA0, every frame of the game; time = MP7's seconds */
s32 m720_BowserMain(u32 s6)
{
    s32 i, k, go = 0;
    f32 z;

    m720Play = 1;
    m720T++;
    m720Hide();
    bbPadRead();
    bmPlay();
    if (m720Fire == FIRE_NO) {
        if (m720Cool > 0) {
            m720Cool--;
        }
        else if (!bb.com) {
            go = (bb.btn & (PAD_TRIGGER_Z | PAD_TRIGGER_L | PAD_TRIGGER_R)) != 0;
        }
        else {
            for (i = k = 0; i < 4; i++) {
                if (m720In(i)) {
                    z = F32AT(m720Hero[i], 24);
                    k += z < 140.0f && z > -140.0f;
                }
            }
            go = k > 0 ? frandmod(k > 1 ? 20 : 80) == 0 : frandmod(500) == 0;
        }
        if (go) {
            m720Fire = FIRE_WARN;
            m720FireT = 0;
            bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 40.0f, 0.36f);
            Mp7HuAudFXPlay(1430);
        }
    }
    else {
        m720FireT++;
        if (m720Fire == FIRE_WARN && m720FireT >= WARN) {
            m720Fire = FIRE_BURN;
            m720FireT = 0;
            bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 0.6f);
            HuAudFXPlay(1455);
        }
        else if (m720Fire == FIRE_BURN) {
            if (m720FireT == 72) {
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
            if (m720FireT >= BURN) {
                m720Fire = FIRE_NO;
                m720Cool = COOL;
            }
        }
    }
    if (m720In(0) && bs.com) {
        m720FourCom(s6);
    }
    for (i = k = 0; i < 4; i++) {
        /* the seat's bit, not the object's */
        k |= m720In(i) ? 1 << U32AT(m720Hero[i], 68) : 0;
    }
    BowserModeLiveInfo(0, m720Fire == FIRE_WARN ? 200 : (m720Fire == FIRE_BURN ? 100 + (BURN - m720FireT + 59) / 60 : (m720Cool + 59) / 60));
    boOut(~k);
    BowserModeLiveInfo(1, k);
    BowserModeLiveInfo(2, F32AT(s6, 68) >= GAME_TIME ? 0 : (s32)(GAME_TIME - F32AT(s6, 68)));
    for (i = k = 0; i < 9; i++) {
        k += m720Thwomp(s6, i) != 0;
    }
    BowserModeLiveInfo(3, k);
    if (m720T % 120 == 0) {
        OSReport("m720 bowser: fire %d %d, in %d%d%d%d, fourth at %d %d %d\n", m720Fire, m720FireT, m720In(0), m720In(1), m720In(2),
            m720In(3), (s32)F32AT(m720Hero[0], 16), (s32)F32AT(m720Hero[0], 20), (s32)F32AT(m720Hero[0], 24));
    }
    return m720_BowserOut(1) == 3;
}

/* EDC and 1448: this hero is on the burning row */
s32 m720_BowserBurn(u32 obj)
{
    HuVecF *pos;

    if (!m720_BowserOn() || !m720Play || m720Fire != FIRE_BURN) {
        return 0;
    }
    pos = &(PpcEraPlayerToNative(U32AT(obj, 100)))->actor->pos;
    /* the flames need a moment to run from his end of the row to the other */
    if (pos->z > ROW_HALF || pos->z < -ROW_HALF || pos->y > 260.0f || pos->x < 520.0f - m720FireT * 45.0f) {
        return 0;
    }
    OSReport("m720 bowser: seat %d burnt\n", S32AT(obj, 68));
    return 1;
}

/* E9F8: all four are out */
void m720_BowserLaugh(void)
{
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

#ifdef __cplusplus
}
#endif
