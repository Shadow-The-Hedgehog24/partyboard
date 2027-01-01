#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Deck Hands (m750, battle), Bowser is the dealer.
 *
 * Before each of the three rounds he picks one card of the deck: it becomes a Bowser card (-3 in round one, -5 in
 * round two; in round three -10, and one more -10 goes into the deck). Then he has ten seconds to put the cards in any
 * order. He sees all of them face up in the app. The game shows a shuffle that has nothing to do with his moves, and
 * the cards lie face down as always. The heroes draw one card each per round, as in MP7. They win when one of them
 * has 20 or more at the end. With no controller synced to the app the computer deals.
 *
 * Read from the recompiled code (m750_recomp.c): m750_s6 +8 the game g, +28 the Shy Guy, +32 the deck d, +40 the scores;
 *  g: +30 the round (0-2), +32 four scores (s16), +48 whose turn in this round (0-3), +54 four winner flags;
 *  d: +36 the angle it is dealt at, +120 how many cards are left, +124 the picked one, +128 its worth,
 *   +28 what it does (4 = shows the drawn card, +30 the step, +80 its frames), +1748 the cards in their order;
 *  a card (124 bytes, 13 of them from d + 136): +0 model, +2 in the deck, +4 its number 0-12 (worth one more),
 *   +6 its spot in the order, +8 place, +68 how it is turned.
 * Hooks in m750_recomp.c: m750_BowserSetup (7D8), m750_BowserDeal + m750_BowserMain (FD4), m750_BowserValue (DC38). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 0.9f
#define PICK_FRAMES 480   /* to pick the card, then the highest one goes */
#define ORDER_FRAMES 600  /* to shuffle */
#define NEED 20           /* one hero with this much = the heroes win */
#define RADIUS 180.0f     /* how far from the dealer the deck lies */
#define TABLE 49.0f
#define CARDS 13

extern u8 m750_GwPlayer7[];

static s32 m750State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m750G;
static u32 m750D;
static u32 m750S5;
static u32 m750S6;
static s32 m750Round;      /* rounds dealt */
static s32 m750Step;       /* 0 not dealing, 1 picks the card, 2 orders the cards, 3 the deck comes together */
static s32 m750T;
static s32 m750Cur;
static s32 m750Hold;
static s32 m750Rep;        /* frames until the stick counts again */
static s32 m750New;        /* the worth of the card that comes in now */
static HuVecF m750Point[4]; /* the drawn Bowser card */
static s32 m750Show;
static s8 m750Worth[CARDS]; /* by card number; 0 = the card's own */

static const s32 m750Add[3] = { -3, -5, -10 };

s32 m750_BowserOn(void)
{
    if (m750State == 0) {
        m750State = BowserModeMp7Take(750) ? 1 : -1;
    }
    return m750State > 0;
}

static u32 m750Card(s32 i)
{
    return U32AT(m750D, 1748 + i * 4);
}

static s32 m750CardWorth(u32 card)
{
    s32 no = S16AT(card, 4);

    return m750Worth[no] ? m750Worth[no] : no + 1;
}

/* a rectangle on a card, u and v run from 0 to 1 */
static void m750Part(HuVecF *c, f32 u0, f32 v0, f32 u1, f32 v1)
{
    s32 i;
    f32 u, v;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (i = 0; i < 4; i++) {
        u = (i == 0 || i == 3) ? u0 : u1;
        v = i < 2 ? v0 : v1;
        GXPosition3f32(c[0].x + (c[1].x - c[0].x) * u + (c[2].x - c[0].x) * v,
            c[0].y + (c[1].y - c[0].y) * u + (c[2].y - c[0].y) * v,
            c[0].z + (c[1].z - c[0].z) * u + (c[2].z - c[0].z) * v);
    }
    GXEnd();
}

/* one digit made of seven bars, in the box u, v, w wide, h high */
static void m750Digit(HuVecF *c, s32 n, f32 u, f32 v, f32 w, f32 h)
{
    static const u8 bars[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    s32 b = bars[n];
    f32 t = 0.075f, m = v + h * 0.5f;

    if (b & 1) {
        m750Part(c, u, v, u + w, v + t);
    }
    if (b & 2) {
        m750Part(c, u + w - t, v, u + w, m);
    }
    if (b & 4) {
        m750Part(c, u + w - t, m, u + w, v + h);
    }
    if (b & 8) {
        m750Part(c, u, v + h - t, u + w, v + h);
    }
    if (b & 0x10) {
        m750Part(c, u, m, u + t, v + h);
    }
    if (b & 0x20) {
        m750Part(c, u, v, u + t, m);
    }
    if (b & 0x40) {
        m750Part(c, u, m - t * 0.5f, u + w, m + t * 0.5f);
    }
}

/* a Bowser card: c = its corners top left, top right, bottom left */
static void m750Face(HuVecF *c, s32 worth)
{
    s32 n = -worth;

    bdColor(20, 10, 10, 255);
    m750Part(c, 0.0f, 0.0f, 1.0f, 1.0f);
    bdColor(200, 30, 20, 255);
    m750Part(c, 0.05f, 0.035f, 0.95f, 0.965f);
    bdColor(255, 225, 60, 255);
    m750Part(c, n >= 10 ? 0.12f : 0.18f, 0.47f, n >= 10 ? 0.28f : 0.40f, 0.53f);
    if (n >= 10) {
        m750Digit(c, n / 10, 0.22f, 0.27f, 0.22f, 0.46f);
        m750Digit(c, n % 10, 0.54f, 0.27f, 0.32f, 0.46f);
    }
    else {
        m750Digit(c, n, 0.48f, 0.27f, 0.34f, 0.46f);
    }
}

/* where the four corners of the drawn card are, when it is a Bowser card and its face is to be seen */
static void m750Drawn(void)
{
    u32 card;
    s32 i, no, turn;

    m750Show = 0;
    if (S16AT(m750D, 28) != 4 || S32AT(m750D, 124) >= S32AT(m750D, 120)) {
        return;
    }
    card = m750Card(S32AT(m750D, 124));
    no = S16AT(card, 4);
    turn = (S32AT(m750D, 80) * 6) % 360; /* it turns by 6 degrees a frame, 90 frames */
    if (!m750Worth[no] || (S16AT(m750D, 30) == 0 && !(turn > 90 && turn < 270))) {
        return;
    }
    for (i = 0; i < 4; i++) {
        Hu3DModelObjPosGet(S16AT(card, 0), (char *)PpcMemPtr(U32AT(m750S5, 0x5A4 + (no * 4 + i) * 4), 1u), &m750Point[i]);
    }
    m750Show = m750Worth[no];
}

static void m750Draw(HU3DMODEL *model, Mtx mtx)
{
    HuVecF p[4], c[3], tmp;
    f32 vx[4], vy[4], t, x, y, z, k;
    s32 i, j;

    bdBegin(mtx, 0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    if (m750Step == 1 || (m750Step == 2 && m750T < 40)) {
        /* the card that comes in, over the deck */
        x = -RADIUS * (f32)sin(F32AT(m750D, 36) * 0.01745329);
        z = -RADIUS * (f32)cos(F32AT(m750D, 36) * 0.01745329);
        k = m750Step == 1 ? 1.0f : 1.0f - m750T / 40.0f;
        y = TABLE + 10.0f + 75.0f * k;
        k = 0.3f + 0.7f * k;
        for (i = 0; i < 3; i++) {
            vx[0] = (i == 1 ? 21.0f : -21.0f) * k;
            vy[0] = (i == 2 ? -30.0f : 30.0f) * k;
            c[i].x = x + mtx[0][0] * vx[0] + mtx[1][0] * vy[0];
            c[i].y = y + mtx[0][1] * vx[0] + mtx[1][1] * vy[0];
            c[i].z = z + mtx[0][2] * vx[0] + mtx[1][2] * vy[0];
        }
        m750Face(c, m750New);
    }
    if (m750Show == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p[i] = m750Point[i];
        vx[i] = mtx[0][0] * p[i].x + mtx[0][1] * p[i].y + mtx[0][2] * p[i].z;
        vy[i] = mtx[1][0] * p[i].x + mtx[1][1] * p[i].y + mtx[1][2] * p[i].z;
    }
    for (i = 0; i < 3; i++) { /* the two high ones first */
        for (j = i + 1; j < 4; j++) {
            if (vy[j] > vy[i]) {
                t = vy[i];
                vy[i] = vy[j];
                vy[j] = t;
                t = vx[i];
                vx[i] = vx[j];
                vx[j] = t;
                tmp = p[i];
                p[i] = p[j];
                p[j] = tmp;
            }
        }
    }
    i = vx[0] <= vx[1] ? 0 : 1;
    c[0] = p[i];
    c[1] = p[1 - i];
    c[2] = p[vx[2] <= vx[3] ? 2 : 3];
    m750Face(c, m750Show);
}

/* 7D8, at the end */
void m750_BowserSetup(u32 g, u32 s5, u32 s6)
{
    s32 i;

    if (!m750_BowserOn()) {
        return;
    }
    m750G = g;
    m750S5 = s5;
    m750S6 = s6;
    m750D = U32AT(s6, 32);
    m750Round = m750Step = m750Show = 0;
    for (i = 0; i < CARDS; i++) {
        m750Worth[i] = 0;
    }
    bbCreate(SCALE, 0.0f, 0);
    bb.rot = 180.0f;
    bbPut();
    bdCreate(m750Draw, 5, 1);
}

/* the app: every card, two in a byte (1-13, 0 = -3, 14 = -5, 15 = -10), through the bytes for live controls */
static void m750Info(void)
{
    s32 i, n, w, best = 0, num = S32AT(m750D, 120);

    for (i = 0; i < 7; i++) {
        bowserModeWork.mg_plan[i] = 0;
    }
    for (i = 0; i < num && i < CARDS; i++) {
        w = m750CardWorth(m750Card(i));
        n = w > 0 ? w : (w == -3 ? 0 : (w == -5 ? 14 : 15));
        bowserModeWork.mg_plan[i >> 1] |= n << ((i & 1) * 4);
    }
    for (i = 0; i < 4; i++) {
        if (S16AT(m750G, 32 + i * 2) > best) {
            best = S16AT(m750G, 32 + i * 2);
        }
    }
    BowserModeLiveInfo(0, (m750Cur & 15) | (m750Step == 1 ? 0x10 : (m750Step == 2 ? (m750Hold ? 0x30 : 0x20) : 0)));
    BowserModeLiveInfo(1, m750Step == 1 ? (PICK_FRAMES - m750T + 59) / 60 : (m750Step == 2 ? (ORDER_FRAMES - m750T + 59) / 60 : 0));
    BowserModeLiveInfo(2, num | (m750Round << 4));
    BowserModeLiveInfo(3, best);
}

static void m750Swap(s32 a, s32 b)
{
    u32 card = m750Card(a);

    U32AT(m750D, 1748 + a * 4) = m750Card(b);
    U32AT(m750D, 1748 + b * 4) = card;
    S16AT(m750Card(a), 6) = (s16)a;
    S16AT(m750Card(b), 6) = (s16)b;
}

/* card m750Cur becomes the Bowser card */
static void m750Replace(void)
{
    s32 i, n;
    u32 card;

    m750Worth[S16AT(m750Card(m750Cur), 4)] = (s8)m750New;
    if (m750Round == 2) {
        /* the second -10: one of the cards that are gone comes back as it */
        for (i = 0; i < CARDS; i++) {
            card = m750D + 136 + i * 124;
            if (U8AT(card, 2) == 0) {
                n = S32AT(m750D, 120);
                U8AT(card, 2) = 1;
                m750Worth[S16AT(card, 4)] = (s8)m750New;
                U32AT(m750D, 1748 + n * 4) = card;
                S16AT(card, 6) = (s16)n;
                S32AT(m750D, 120) = n + 1;
                Hu3DModelAttrReset(S16AT(card, 0), HU3D_ATTR_DISPOFF);
                Hu3DModelTPLvlSet(S16AT(card, 0), 1.0f);
                Hu3DModelScaleSet(S16AT(card, 0), 1.0f, 1.0f, 1.0f);
                break;
            }
        }
    }
    Mp7HuAudFXPlay(28);
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 0.0f, 1.0f);
    m750Step = 2;
    m750T = 0;
    m750Hold = 0;
}

/* -1, 0, 1: the stick to the side, once per push and again while it is held */
static s32 m750Side(void)
{
    s32 dir = bb.sx > 0.5f ? 1 : (bb.sx < -0.5f ? -1 : 0);

    if (dir == 0) {
        m750Rep = 0;
        return 0;
    }
    if (m750Rep > 0) {
        m750Rep--;
        return 0;
    }
    m750Rep = 9;
    return dir;
}

/* what the heroes see: all cards go round in two rings that cross; at the end (k = 0) they are one deck */
static void m750Shuffle(f32 k)
{
    s32 i, num = S32AT(m750D, 120);
    f32 a, s, c, side, out;
    u32 card;

    s = (f32)sin(F32AT(m750D, 36) * 0.01745329);
    c = (f32)cos(F32AT(m750D, 36) * 0.01745329);
    for (i = 0; i < num; i++) {
        card = m750Card(i);
        a = i * 6.2831853f / num + bb.time * ((i & 1) ? 0.11f : -0.13f);
        side = k * ((i & 1) ? 32.0f : -32.0f) + k * 42.0f * (f32)cos(a);
        out = -RADIUS + k * 26.0f * (f32)sin(a);
        F32AT(card, 8) = s * out + c * side;
        F32AT(card, 12) = TABLE + i * (1.0f + k * 0.8f);
        F32AT(card, 16) = c * out - s * side;
        U8AT(card, 3) = 0;
    }
}

/* FD4, before the first hero of a round gets the deck: TRUE = Bowser is still at it */
s32 m750_BowserDeal(void)
{
    s32 i, dir, num;
    f32 k;

    if (m750State <= 0 || S16AT(m750G, 48) != 0 || m750Round > S16AT(m750G, 30) || m750Round > 2) {
        return 0;
    }
    num = S32AT(m750D, 120);
    if (m750Step == 0) {
        m750Step = 1;
        m750T = m750Cur = m750Hold = m750Rep = bb.time = 0;
        m750New = m750Add[m750Round];
        return 1;
    }
    m750T++;
    bb.time++;
    k = (m750Step == 1 && m750T < 30) ? m750T / 30.0f : 1.0f;
    if (m750Step == 3) {
        k = 1.0f - m750T / 30.0f;
        if (m750T >= 30) {
            m750Shuffle(0.0f);
            m750Step = 0;
            m750Round++;
            return 0;
        }
    }
    m750Shuffle(k);
    dir = m750Side();
    if (m750Step == 1) {
        if (dir && m750Cur + dir >= 0 && m750Cur + dir < num) {
            m750Cur += dir;
        }
        if (bb.com ? m750T >= 90 : m750T >= PICK_FRAMES) {
            for (i = 0; i < num; i++) {
                if (m750CardWorth(m750Card(i)) > m750CardWorth(m750Card(m750Cur))) {
                    m750Cur = i;
                }
            }
            m750Replace();
        }
        else if ((bb.btn & PAD_BUTTON_A) && m750T > 15) {
            m750Replace();
        }
    }
    else if (m750Step == 2) {
        if (bb.com) {
            if (m750T % 8 == 0) {
                m750Swap(frandmod(num), frandmod(num));
            }
        }
        else {
            m750Hold = (bowserPadBtn & PAD_BUTTON_A) && m750T > 15;
            if (dir && m750Cur + dir >= 0 && m750Cur + dir < num) {
                if (m750Hold) {
                    m750Swap(m750Cur, m750Cur + dir);
                }
                m750Cur += dir;
            }
        }
        if (m750T >= (bb.com ? 240 : ORDER_FRAMES)) {
            m750Step = 3;
            m750T = 0;
            m750Hold = 0;
        }
    }
    return 1;
}

/* FD4, every frame */
void m750_BowserMain(void)
{
    static s32 log;
    u32 guy;

    if (m750State <= 0) {
        return;
    }
    guy = U32AT(m750S6, 28);
    if (guy) {
        Hu3DModelAttrSet(S16AT(guy, 28), HU3D_ATTR_DISPOFF);
    }
    bbPadRead();
    bb.rot += bbDiff(F32AT(m750D, 36) + 180.0f, bb.rot) * 0.1f;
    if (bb.motNow == BBM_LAUGH && Hu3DMotionEndCheck(bb.mdl)) {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    bbPut();
    m750Drawn();
    m750Info();
    if (log++ % 120 == 0) {
        OSReport("deck hands: round %d step %d t %d cards %d scores %d %d %d %d\n", m750Round, m750Step, m750T, S32AT(m750D, 120),
            S16AT(m750G, 32), S16AT(m750G, 34), S16AT(m750G, 36), S16AT(m750G, 38));
    }
}

/* DC38: what the drawn card is worth */
s32 m750_BowserValue(u32 card, s32 worth)
{
    if (m750State <= 0) {
        return worth;
    }
    if (m750Worth[S16AT(card, 4)] < 0) {
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 0.0f, 1.0f);
    }
    return m750CardWorth(card);
}

/* FD4: the number under a hero has no minus sign */
s32 m750_BowserNumber(s32 score)
{
    return (m750State > 0 && score < 0) ? 0 : score;
}

/* FD4, after MP7 ranked the four */
void m750_BowserResult(void)
{
    s32 i, win = 0;

    if (m750State <= 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (S16AT(m750G, 32 + i * 2) >= NEED) {
            win = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = win ? 10 : 0;
        U8AT(m750G, 54 + i) = (u8)win;
    }
    bbMotSet(win ? BBM_HIT : BBM_LAUGH, win ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    OSReport("deck hands: %s win, scores %d %d %d %d\n", win ? "the heroes" : "Bowser", S16AT(m750G, 32), S16AT(m750G, 34),
        S16AT(m750G, 36), S16AT(m750G, 38));
}

#ifdef __cplusplus
}
#endif
