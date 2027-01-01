#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Helipopper (m748, battle), Bowser puts his own balloons in the sky.
 *
 * The heroes fly and pop balloons as in MP7, but together: they need NEED points before the time is over. Bowser has no
 * picture of the game. The app shows him the whole field from above, live, with the heroes and the balloons. The stick
 * moves his crosshair there, A puts a Bowser balloon at it: it blows up for a second, and whoever pops it loses three
 * points. At most three of them at a time, one every three seconds. The heroes see them glow red with a -3 on them. The
 * number over the small radar in the middle is what the heroes have together. With no controller synced to the app the
 * computer puts the balloons.
 *
 * The app reads the field from memory: the four status bytes (mg_info0-3) are the address of m748Map.
 *
 * Read from the recompiled code (m748_recomp.c, C++): m748_s6
 *  +0xC the balloons, a ring: +0 the next, +20 it can be popped, +24 place, +52 its kind (0 = 1 point, 1 = 3 points,
 *   2 = ours), +56 its number; +0x38 their maker, with the five models at +660; the field is 16000 around the middle,
 *   balloons are 2000 high, a hero pops what is nearer than 600;
 *  +0x408 the heroes, a ring: +0 the next, +20 the player, +40 where he looks, +88 place, +144 points; +0x494 how far
 *   the game is (2 = it runs).
 * Hooks in m748_recomp.c: m748_BowserMain + m748_BowserMade (3A68), m748_BowserPop (B7D8), the computer's heroes do not
 * aim at ours (61C, 728), m748_BowserRadar (8510), m748_BowserPoints (97F8), m748_BowserResult (1190). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define NEED 20
#define TAKE 3
#define DROPS 3
#define COOL 180
#define GROW 60
#define FIELD 15000.0f
#define SPEED 165.0f    /* the crosshair */
#define HIGH 2000.0f
#define SECONDS 45
#define MAPBALLS 44

typedef struct {
    s16 x, z;
    u8 kind; /* 0 one point, 1 three points, 2 Bowser's, 3 Bowser's that still blows up */
    u8 on;
} MAPBALL;

/* what the app reads; keep it as it is or change bridge.py too */
typedef struct {
    u32 magic;   /* 'HPOP' */
    s16 x, z;    /* the crosshair */
    u8 cool;     /* tenths of a second until the next balloon */
    u8 out;      /* Bowser balloons in the sky */
    u8 total;    /* the heroes' points */
    u8 time;     /* seconds left */
    struct {
        s16 x, z;
        s16 angle; /* 0-359, 0 = down */
        s16 points;
    } hero[4];
    u8 num;
    u8 run;
    u8 pad[2];
    MAPBALL ball[MAPBALLS];
} MAP;

extern u8 m748_GwPlayer7[];

static s32 m748State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m748S6;
static MAP m748Map ATTRIBUTE_ALIGN(32);
static f32 m748X, m748Z;
static s32 m748Cool;
static s32 m748T;
static s32 m748No[DROPS];   /* the number of each Bowser balloon, 0 = none */
static s32 m748Age[DROPS];
static u32 m748Obj[DROPS];  /* valid for this frame */
static s32 m748Next;
static s32 m748Wait;        /* the computer */
static HuVecF m748Spot;

s32 m748_BowserOn(void)
{
    if (m748State == 0) {
        m748State = BowserModeMp7Take(748) ? 1 : -1;
    }
    return m748State > 0;
}

static u32 m748Hero(s32 no)
{
    u32 head = m748S6 + 0x408;
    u32 p;

    for (p = U32AT(head, 0); p && p != head; p = U32AT(p, 0)) {
        if (S32AT(p, 20) == no) {
            return p;
        }
    }
    return 0;
}

static s32 m748Total(void)
{
    s32 i, n = 0;
    u32 p;

    for (i = 0; i < 4; i++) {
        p = m748Hero(i);
        if (p) {
            n += S32AT(p, 144);
        }
    }
    return n;
}

/* a bar that faces the camera: from x0, y0 to x1, y1 beside the place */
static void m748Bar(Mtx mtx, HuVecF *pos, f32 x0, f32 y0, f32 x1, f32 y1)
{
    s32 i;
    f32 a, b;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (i = 0; i < 4; i++) {
        a = (i == 0 || i == 3) ? x0 : x1;
        b = i < 2 ? y1 : y0;
        GXPosition3f32(pos->x + mtx[0][0] * a + mtx[1][0] * b, pos->y + mtx[0][1] * a + mtx[1][1] * b,
            pos->z + mtx[0][2] * a + mtx[1][2] * b);
    }
    GXEnd();
}

static void m748Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 k;
    HuVecF p;

    for (i = 0; i < DROPS; i++) {
        if (m748No[i] == 0 || m748Obj[i] == 0) {
            continue;
        }
        k = m748Age[i] < GROW ? 0.2f + 0.8f * m748Age[i] / GROW : 1.0f;
        p = VECAT(m748Obj[i], 24);
        bdBegin(mtx, 1);
        bdColor(255, 30, 0, 90 + (s32)(40.0f * (f32)sin(m748T * 0.15)));
        bdBall(mtx, p.x, p.y, p.z, 620.0f * k);
        bdColor(255, 60, 0, 110);
        bdBall(mtx, p.x, p.y, p.z, 430.0f * k);
        bdBegin(mtx, 0);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        p.y += 620.0f * k;
        bdColor(255, 235, 60, 255);
        m748Bar(mtx, &p, -190.0f * k, -22.0f * k, -40.0f * k, 22.0f * k); /* - */
        m748Bar(mtx, &p, 20.0f * k, 116.0f * k, 180.0f * k, 160.0f * k);  /* 3 */
        m748Bar(mtx, &p, 20.0f * k, -22.0f * k, 180.0f * k, 22.0f * k);
        m748Bar(mtx, &p, 20.0f * k, -160.0f * k, 180.0f * k, -116.0f * k);
        m748Bar(mtx, &p, 136.0f * k, -160.0f * k, 180.0f * k, 160.0f * k);
    }
}

static void m748Flat(f32 x0, f32 y0, f32 x1, f32 y1)
{
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x0, y0, 0.0f);
    GXPosition3f32(x1, y0, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXPosition3f32(x0, y1, 0.0f);
    GXEnd();
}

static void m748Digit(s32 n, f32 x, f32 y)
{
    static const u8 bars[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    s32 b = bars[n];

    if (b & 1) {
        m748Flat(x, y, x + 10.0f, y + 3.0f);
    }
    if (b & 2) {
        m748Flat(x + 7.0f, y, x + 10.0f, y + 9.5f);
    }
    if (b & 4) {
        m748Flat(x + 7.0f, y + 9.5f, x + 10.0f, y + 19.0f);
    }
    if (b & 8) {
        m748Flat(x, y + 16.0f, x + 10.0f, y + 19.0f);
    }
    if (b & 0x10) {
        m748Flat(x, y + 9.5f, x + 3.0f, y + 19.0f);
    }
    if (b & 0x20) {
        m748Flat(x, y, x + 3.0f, y + 9.5f);
    }
    if (b & 0x40) {
        m748Flat(x, y + 8.0f, x + 10.0f, y + 11.0f);
    }
}

/* 8510, after the radar (a circle of 40 around 288, 240): what the heroes have of what they need */
void m748_BowserRadar(s32 alpha)
{
    Mtx mtx;
    s32 n;

    if (m748State <= 0 || alpha <= 0) {
        return;
    }
    n = m748Total();
    n = n > 99 ? 99 : n;
    PSMTXIdentity(mtx);
    bdBegin(mtx, 0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    bdColor(20, 20, 40, alpha * 200 / 255);
    m748Flat(252.0f, 168.0f, 324.0f, 195.0f);
    if (n >= NEED) {
        bdColor(110, 255, 110, alpha);
    }
    else {
        bdColor(255, 255, 255, alpha);
    }
    m748Digit(n / 10, 257.0f, 172.0f);
    m748Digit(n % 10, 270.0f, 172.0f);
    m748Flat(284.5f, 180.0f, 291.5f, 183.0f);
    bdColor(255, 215, 60, alpha);
    m748Digit(NEED / 10, 296.0f, 172.0f);
    m748Digit(NEED % 10, 309.0f, 172.0f);
}

static void m748MapFill(s32 run)
{
    u32 head = m748S6 + 0xC;
    u32 p;
    s32 i, n = 0;
    MAPBALL *b;

    for (p = U32AT(head, 0); p && p != head && n < MAPBALLS; p = U32AT(p, 0)) {
        b = &m748Map.ball[n];
        b->x = (s16)F32AT(p, 24);
        b->z = (s16)F32AT(p, 32);
        b->kind = (u8)S32AT(p, 52);
        b->on = U8AT(p, 20);
        if (b->kind == 2 && !b->on) {
            for (i = 0; i < DROPS; i++) {
                if (m748No[i] == S32AT(p, 56) && m748Age[i] < GROW) {
                    b->kind = 3;
                    b->on = 1;
                }
            }
        }
        if (b->on) {
            n++;
        }
    }
    m748Map.num = (u8)n;
    m748Map.run = (u8)run;
    for (i = 0; i < 4; i++) {
        p = m748Hero(i);
        if (p) {
            m748Map.hero[i].x = (s16)F32AT(p, 88);
            m748Map.hero[i].z = (s16)F32AT(p, 96);
            m748Map.hero[i].angle = (s16)(((s32)F32AT(p, 40) % 360 + 360) % 360);
            m748Map.hero[i].points = (s16)S32AT(p, 144);
        }
    }
    m748Map.x = (s16)m748X;
    m748Map.z = (s16)m748Z;
    m748Map.cool = (u8)((m748Cool + 5) / 6);
    for (i = n = 0; i < DROPS; i++) {
        n += m748No[i] != 0;
    }
    m748Map.out = (u8)n;
    n = m748Total();
    m748Map.total = (u8)(n > 255 ? 255 : n);
    n = SECONDS - m748T / 60;
    m748Map.time = (u8)(n < 0 ? 0 : n);
    { static u32 m748MapPpc; s32 bi_; uint32_t a_ = PpcBufAddr(&m748MapPpc, sizeof(m748Map));
      PpcStw(a_ + 0u, 0x48504F50u); PpcSth(a_ + 4u, (uint16_t)m748Map.x); PpcSth(a_ + 6u, (uint16_t)m748Map.z);
      PpcStb(a_ + 8u, m748Map.cool); PpcStb(a_ + 9u, m748Map.out); PpcStb(a_ + 10u, m748Map.total); PpcStb(a_ + 11u, m748Map.time);
      for (bi_ = 0; bi_ < 4; bi_++) { PpcSth(a_ + 12u + (uint32_t)bi_ * 8u, (uint16_t)m748Map.hero[bi_].x); PpcSth(a_ + 14u + (uint32_t)bi_ * 8u, (uint16_t)m748Map.hero[bi_].z); PpcSth(a_ + 16u + (uint32_t)bi_ * 8u, (uint16_t)m748Map.hero[bi_].angle); PpcSth(a_ + 18u + (uint32_t)bi_ * 8u, (uint16_t)m748Map.hero[bi_].points); }
      PpcStb(a_ + 44u, m748Map.num); PpcStb(a_ + 45u, m748Map.run);
      for (bi_ = 0; bi_ < MAPBALLS; bi_++) { PpcSth(a_ + 48u + (uint32_t)bi_ * 6u, (uint16_t)m748Map.ball[bi_].x); PpcSth(a_ + 50u + (uint32_t)bi_ * 6u, (uint16_t)m748Map.ball[bi_].z); PpcStb(a_ + 52u + (uint32_t)bi_ * 6u, m748Map.ball[bi_].kind); PpcStb(a_ + 53u + (uint32_t)bi_ * 6u, m748Map.ball[bi_].on); }
      p = a_; }
    for (i = 0; i < 4; i++) {
        BowserModeLiveInfo(i, (p >> (24 - i * 8)) & 0xFF);
    }
}

/* 3A68, every frame: the place of a new Bowser balloon, or 0 */
u32 m748_BowserMain(u32 s6)
{
    u32 head, p, made = 0;
    s32 i, run, free = -1;
    f32 d;

    if (!m748_BowserOn()) {
        return 0;
    }
    if (m748S6 == 0) {
        m748S6 = s6;
        m748Next = 100;
        m748Wait = 240;
        bb.com = !BowserModePadSynced();
        bdCreate(m748Draw, 5, 15);
        OSReport("helipopper: %s\n", bb.com ? "the computer plays Bowser" : "Bowser plays");
    }
    run = S32AT(s6, 0x494) == 2;
    bbPadRead();
    if (m748Cool > 0) {
        m748Cool--;
    }
    /* his balloons: still there? */
    head = s6 + 0xC;
    for (i = 0; i < DROPS; i++) {
        m748Obj[i] = 0;
        if (m748No[i] == 0) {
            free = i;
            continue;
        }
        for (p = U32AT(head, 0); p && p != head; p = U32AT(p, 0)) {
            if (S32AT(p, 56) == m748No[i] && S32AT(p, 52) == 2) {
                m748Obj[i] = p;
                break;
            }
        }
        m748Age[i]++;
        if (m748Obj[i] == 0 || (m748Age[i] > GROW && U8AT(m748Obj[i], 20) == 0)) {
            m748No[i] = 0; /* popped */
            m748Obj[i] = 0;
        }
        else if (m748Age[i] == GROW) {
            U8AT(m748Obj[i], 20) = 1;
        }
    }
    if (run) {
        m748T++;
        if (bb.com) {
            if (m748Wait > 0) {
                m748Wait--;
            }
            p = m748Hero(m748T / 200 % 4);
            if (p) {
                /* some way in front of a hero */
                d = F32AT(p, 40) * 0.01745329f;
                bb.sx = F32AT(p, 88) + 4000.0f * (f32)sin(d) - m748X;
                bb.sz = F32AT(p, 96) + 4000.0f * (f32)cos(d) - m748Z;
                d = bbDist(bb.sx, bb.sz);
                if (d > 300.0f) {
                    bb.sx /= d;
                    bb.sz /= d;
                }
                else {
                    bb.sx = bb.sz = 0.0f;
                    if (m748Wait == 0) {
                        bb.btn = PAD_BUTTON_A;
                        m748Wait = 240 + frandmod(180);
                    }
                }
            }
        }
        d = bbDist(bb.sx, bb.sz);
        d = d > 1.0f ? SPEED / d : SPEED;
        m748X += bb.sx * d;
        m748Z += bb.sz * d;
        d = bbDist(m748X, m748Z);
        if (d > FIELD) {
            m748X *= FIELD / d;
            m748Z *= FIELD / d;
        }
        if ((bb.btn & PAD_BUTTON_A) && m748Cool == 0 && free >= 0) {
            m748Spot.x = m748X;
            m748Spot.y = HIGH;
            m748Spot.z = m748Z;
            m748No[free] = ++m748Next;
            m748Age[free] = 0;
            m748Cool = COOL;
            { static u32 s_; made = PpcSyncVec(&s_, &m748Spot); }
        }
        if (m748T % 120 == 1) {
            OSReport("helipopper: total %d time %d balloons %d cross %d %d\n", m748Total(), m748T / 60, m748Map.num, (s32)m748X,
                (s32)m748Z);
        }
    }
    m748MapFill(run);
    return made;
}

/* 3A68: the number of the new balloon, and it cannot be popped yet */
s32 m748_BowserNumber(void)
{
    return m748Next;
}

void m748_BowserMade(u32 obj)
{
    if (obj) {
        U8AT(obj, 20) = 0;
        Mp7HuAudFXPlay(28);
    }
}

/* B7D8: TRUE = this hero popped one of Bowser's */
s32 m748_BowserPop(u32 hero, s32 kind)
{
    if (m748State <= 0 || kind != 2) {
        return 0;
    }
    S32AT(hero, 144) = S32AT(hero, 144) > TAKE ? S32AT(hero, 144) - TAKE : 0;
    return 1;
}

/* 97F8: MP7 ranks the four by this: all the same, and none at all when Bowser won */
s32 m748_BowserPoints(s32 points)
{
    if (m748State <= 0) {
        return points;
    }
    return m748Total() >= NEED ? NEED : 0;
}

/* 1190, after 97F8 */
void m748_BowserResult(void)
{
    s32 i, win;

    if (m748State <= 0) {
        return;
    }
    win = m748Total() >= NEED;
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = win ? 10 : 0;
    }
    OSReport("helipopper: %s, %d points\n", win ? "the heroes win" : "Bowser wins", m748Total());
}

#ifdef __cplusplus
}
#endif
