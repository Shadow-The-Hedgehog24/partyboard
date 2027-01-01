#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): StratosFEAR! (m732), Bowser calls from his perch in the sky, four heroes
 * on the platform.
 *
 * MP7's calls stay ("Move up", "Move down") and so do its Bullet Bills. Kyle's new call is "Fireball" (A): he tips
 * his head up and spits three fireballs up off the screen; they come down again over the heroes at random spots, so the
 * heroes dodge from side to side. Each spot glows on the platform for one second before its ball lands; a hero who is hit
 * is out. The next volley can be called when the last one is down. The game takes MP7's 30 seconds: Bowser wins when
 * all four are out, else all four heroes win. With no controller synced to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). MP7's object for the solo is made with a character nobody plays and
 * is never shown (Bowser rides in its place), and the hero himself is made as a fourth object like the team's three.
 *
 * Read from the recompiled code (m732_recomp.c):
 *  a team member's object: +16 place, +52 in, +53 turned to the camera or gone, +56 seat, +64 model, +100 MGPLAYER;
 *  the solo's object: +20 its model, +60 place (0, 580, 0);
 *  the platform m732_s6 + 40: +16 place, y -400 to 500.
 * Hooks in m732_recomp.c: m732_BowserSeat, m732_BowserSolo and m732_BowserHero (4A7C), m732_BowserRide (C364),
 * m732_BowserHit (F24: like a Bullet Bill from the side), m732_BowserPads (13784: the computer's pad), m732_BowserMain
 * (56C4), m732_BowserOut (57D4, 5854), m732_BowserWords (9F14), m732_BowserCall (A3FC), m732_BowserEnd (CB40). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"
#include "../m757Dll/bowser_mic.h"

/* tuning (Kyle can change these after playtesting) */
#define BALLS 3
#define SPIT 34       /* the first ball leaves his mouth */
#define SPIT_GAP 12
#define GLOW 60       /* a spot glows this long before its ball lands */
#define FIRST 96      /* the first spot starts to glow */
#define GAP 22        /* and the next */
#define FALL 38       /* frames a ball takes from above the screen */
#define VOLLEY 260    /* from one call to the next */
#define SKY 1050.0f
#define HALF 400.0f   /* the spots are inside this */
#define APART 190.0f
#define REACH 80.0f   /* a hero this near to the spot is hit */
#define SCALE 0.8f

static s32 m732State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m732Hero[4]; /* 0 = the fourth, 1 to 3 as MP7 has them */
static u32 m732Solo;
static s32 m732Play;
static s32 m732T;
static s32 m732Volley = -1; /* frames since he called, -1 = ready */
static f32 m732X[BALLS];
static f32 m732Floor = 0.0f; /* the platform's top over its own place */
static f32 m732FloorNow;
static f32 m732PlatY;
static HuVecF m732Mouth;

extern void m732_BowserMicWords(void);

s32 m732_BowserOn(void)
{
    if (m732State == 0) {
        m732State = BowserModeMp7Take(732) ? 1 : -1;
        if (m732State > 0) {
            bsInit();
        }
    }
    return m732State > 0;
}

void m732_BowserSeat(s32 step)
{
    bmSeat(step);
}

s32 m732_BowserFourth(void)
{
    return bs.seat;
}

void m732_BowserWords(void)
{
    m732_BowserMicWords();
}

/* when ball i lands */
static s32 m732Land(s32 i)
{
    return FIRST + i * GAP + GLOW;
}

/* where ball i is in the air; FALSE = not in the air */
static s32 m732Ball(s32 i, f32 *x, f32 *y)
{
    s32 t = m732Volley - SPIT - i * SPIT_GAP;
    f32 r;

    if (t < 0) {
        return 0;
    }
    if (t < 30) {
        r = t / 30.0f;
        *x = m732Mouth.x + (i - 1) * 90.0f * r;
        *y = m732Mouth.y + (SKY - m732Mouth.y) * r;
        return 1;
    }
    t = m732Volley - (m732Land(i) - FALL);
    if (t < 0 || t > FALL) {
        return 0;
    }
    r = (f32)t / FALL;
    *x = m732X[i];
    *y = SKY + (m732FloorNow + 30.0f - SKY) * r;
    return 1;
}

static void m732Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, t;
    f32 x, y, r;

    if (!m732Play || m732Volley < 0) {
        return;
    }
    for (i = 0; i < BALLS; i++) {
        t = m732Volley - m732Land(i);
        bdBegin(mtx, 0);
        if (t >= -GLOW && t <= 0) {
            r = 1.0f + t / (f32)GLOW;
            bdColor(255, 60, 0, 110 + (s32)(50.0f * (f32)sin(m732T * 0.5)));
            bdDisc(m732X[i], m732FloorNow + 4.0f, 0.0f, 40.0f + 45.0f * r, 0.0f);
        }
        bdBegin(mtx, 1);
        if (t > 0 && t < 26) {
            bdFlames(m732X[i], m732FloorNow, 0.0f, 70.0f, 120.0f * (1.0f - t / 26.0f), m732T + i * 13);
        }
        if (m732Ball(i, &x, &y)) {
            bdFireball(mtx, x, y, 0.0f, 42.0f, m732T + i * 7);
        }
    }
}

/* C364, every frame, after MP7 has moved the solo */
void m732_BowserRide(void)
{
    if (m732Solo && S16AT(m732Solo, 20) >= 0) {
        bmRide(S16AT(m732Solo, 20));
        bb.pos = VECAT(m732Solo, 60);
    }
}

/* 4A7C, after the solo's object was made */
void m732_BowserSolo(u32 solo)
{
    m732Solo = solo;
    m732_BowserSeat(0);
    bmPut(0, 0, 0);
    bbCreate(SCALE, 0.0f, 0);
    bbStepSet(BBS_OFF);
    if (bb.mdl >= 0) {
        Hu3DModelLayerSet(bb.mdl, 4);
    }
    bdCreate(m732Draw, 5, 1);
    m732_BowserRide();
}

/* 4A7C, after a hero's object was made: the four stand side by side */
void m732_BowserHero(s32 i, u32 obj)
{
    static const f32 place[4] = { 330.0f, -330.0f, -110.0f, 110.0f };
    HuVecF pos;

    m732Hero[i] = obj;
    if (obj) {
        pos = VECAT(obj, 16);
        pos.x = place[i];
        VECAT(obj, 16) = pos;
        VECAT(obj, 28) = pos;
        Hu3DModelPosSetV(S16AT(obj, 64), &pos);
        MgActorPosSet((PpcEraPlayerToNative(U32AT(obj, 100)))->actor, &pos);
    }
    if (i == 0) {
        OSReport("m732 bowser: hero %d is the fourth\n", bs.seat);
    }
}

static s32 m732In(s32 i)
{
    return m732Hero[i] != 0 && U8AT(m732Hero[i], 52) != 0;
}

/* what the counting loops get: 0 = all four are gone or face the camera, 1 = how many are out (3 = all of them, which
 * is MP7's "the solo has won") */
s32 m732_BowserOut(s32 kind)
{
    s32 i, n = 0;

    if (kind == 0) {
        m732Play = 0;
        bmPut(0, 0, 0);
    }
    for (i = 0; i < 4; i++) {
        n += m732In(i);
        if (kind == 0 && m732Hero[i] && !U8AT(m732Hero[i], 53)) {
            return 0;
        }
    }
    if (kind == 0) {
        return 1;
    }
    return n == 0 ? 3 : (n >= 3 ? 0 : 3 - n);
}

/* the computer's own stick comes by here: away from a glowing spot */
s32 m732_BowserPads(u32 player, s32 x)
{
    HuVecF *pos = &(PpcEraPlayerToNative(player))->actor->pos;
    s32 i, t, best = -1;
    f32 d, near = REACH + 45.0f;

    if (!m732Play || m732Volley < 0) {
        return x;
    }
    for (i = 0; i < BALLS; i++) {
        t = m732Volley - m732Land(i);
        d = pos->x - m732X[i];
        d = d < 0.0f ? -d : d;
        /* he needs a moment to see it */
        if (t > -GLOW + 14 && t <= 2 && d < near) {
            near = d;
            best = i;
        }
    }
    if (best < 0) {
        return x;
    }
    if (pos->x > HALF - 20.0f) {
        return -60;
    }
    if (pos->x < -HALF + 20.0f) {
        return 60;
    }
    return pos->x >= m732X[best] ? 60 : -60;
}

static void m732Spit(void)
{
    s32 i, k, n;

    m732Volley = 0;
    for (i = 0; i < BALLS; i++) {
        for (n = 0; n < 40; n++) {
            m732X[i] = frandmod((s32)(HALF * 2.0f)) - HALF;
            for (k = 0; k < i; k++) {
                if (m732X[i] - m732X[k] < APART && m732X[k] - m732X[i] < APART) {
                    break;
                }
            }
            if (k == i) {
                break;
            }
        }
    }
    bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 40.0f, 0.4f);
    Mp7HuAudFXPlay(1430);
}

/* A3FC: a word was called; TRUE = it was not one of MP7's */
s32 m732_BowserCall(s32 item)
{
    if (item != 2) {
        return 0;
    }
    if (m732Play && !bb.com && m732Volley < 0) {
        m732Spit();
    }
    return 1;
}

/* 56C4, every frame of the game */
s32 m732_BowserMain(u32 s6)
{
    s32 i, k, stand = 0;
    f32 d, low = 0.0f;
    MGACTOR *actor;

    m732Play = 1;
    m732T++;
    bbPadRead();
    bmPlay();
    m732Mouth.x = bb.pos.x;
    m732Mouth.y = bb.pos.y + 200.0f * SCALE;
    m732Mouth.z = 0.0f;
    m732PlatY = F32AT(U32AT(s6, 40), 20);
    /* the top of the platform is where the lowest hero stands on it */
    for (i = 0; i < 4; i++) {
        if (m732In(i)) {
            actor = (PpcEraPlayerToNative(U32AT(m732Hero[i], 100)))->actor;
            d = actor->pos.y - m732PlatY;
            if (d > -60.0f && d < 160.0f && (stand == 0 || d < low)) {
                low = d;
                stand = 1;
            }
        }
    }
    if (stand && (m732T < 3 || low < m732Floor + 6.0f)) {
        m732Floor = low;
    }
    m732FloorNow = m732PlatY + m732Floor;
    if (m732Volley >= 0) {
        m732Volley++;
        for (i = 0; i < BALLS; i++) {
            if (m732Volley == SPIT + i * SPIT_GAP) {
                HuAudFXPlay(1455);
            }
            if (m732Volley == m732Land(i)) {
                Mp7HuAudFXPlay(1529);
            }
        }
        if (m732Volley == SPIT + BALLS * SPIT_GAP + 16) {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        if (m732Volley >= VOLLEY) {
            m732Volley = -1;
        }
    }
    else if (bb.com && m732T > 180 && frandmod(150) == 0) {
        m732Spit();
    }
    for (i = k = 0; i < 4; i++) {
        /* the seat's bit, not the object's */
        k |= m732In(i) ? 1 << U32AT(m732Hero[i], 56) : 0;
    }
    BowserModeLiveInfo(0, m732Volley < 0 ? 0 : (VOLLEY - m732Volley + 59) / 60);
    boOut(~k);
    BowserModeLiveInfo(1, k);
    BowserModeLiveInfo(2, (s32)((m732PlatY + 400.0f) / 9.0f) < 0 ? 0 : (s32)((m732PlatY + 400.0f) / 9.0f));
    BowserModeLiveInfo(3, m732Volley >= 0 && m732Volley < m732Land(BALLS - 1));
    if (m732T % 120 == 0) {
        OSReport("m732 bowser: volley %d, platform %d floor %d, in %d%d%d%d, fourth at %d %d\n", m732Volley, (s32)m732PlatY,
            (s32)m732Floor, m732In(0), m732In(1), m732In(2), m732In(3), m732Hero[0] ? (s32)F32AT(m732Hero[0], 16) : 0,
            m732Hero[0] ? (s32)F32AT(m732Hero[0], 20) : 0);
    }
    return m732_BowserOut(1) == 3;
}

/* F24: a ball hits this hero */
s32 m732_BowserHit(u32 obj)
{
    HuVecF *pos;
    f32 x, y, d;
    s32 i, t;

    if (!m732_BowserOn() || !m732Play || m732Volley < 0) {
        return 0;
    }
    pos = &(PpcEraPlayerToNative(U32AT(obj, 100)))->actor->pos;
    for (i = 0; i < BALLS; i++) {
        t = m732Volley - m732Land(i);
        if (t < -FALL || t > 6) {
            continue;
        }
        d = pos->x - m732X[i];
        d = d < 0.0f ? -d : d;
        if (t >= 0) {
            /* it bursts on the platform */
            if (d > REACH || pos->y > m732FloorNow + 100.0f) {
                continue;
            }
        }
        else if (!m732Ball(i, &x, &y) || d > REACH - 15.0f || y > pos->y + 170.0f || y < pos->y - 30.0f) {
            continue;
        }
        OSReport("m732 bowser: seat %d hit by ball %d\n", S32AT(obj, 56), i);
        return 1;
    }
    return 0;
}

/* CB40: MP7's solo wins or loses; no winner's seat for Bowser (nobody has won = he has) */
s32 m732_BowserEnd(s32 won)
{
    bbMotSet(won ? BBM_LAUGH : BBM_HIT, won ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE, 0.0f, 1.0f);
    return 1;
}

#ifdef __cplusplus
}
#endif
