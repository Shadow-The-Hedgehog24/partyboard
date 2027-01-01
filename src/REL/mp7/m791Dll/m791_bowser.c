#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Shock Absorbers (m791), "Bowser says".
 *
 * Four heroes stand at their machines (the other four places stay empty) and Bowser is in the middle. Kyle's
 * design, taking turns:
 *  - Bowser enters an order of left / up / right with his Control Stick or +Control Pad. An arrow over him shows each one;
 *  - right after his last one the shock comes by itself: duck, as in Mario Party 7;
 *  - then the heroes repeat the order, one a beat. Wrong or too late = shocked, out;
 *  - the first round has 5, every round has one more and is faster. A hero who gets through 10 rounds wins, and
 *    Bowser wins when all four are out.
 * Bowser has a second or so for each one, then it is entered for him. With no controller synced to the app the
 * computer enters the order.
 *
 * Read from the recompiled code (m791_recomp.c), s6 = m791_s6: s6 +8 + 4 i the players, s6 +40 + 4 i their
 * machines, work at +92 of both.
 *  player: +1 move (1 down, 2 up, 3 right, 4 left), +2 flags (0x40 out, 0x10 has had his go), +4 group, +6 port,
 *   +8 character, +10 plays with the C stick, +12 computer, +16 +18 +20 models, +26 the winner's move, +52 number,
 *   +60 +68 his stick (x, z);
 *  machine: +8 flags: left 1 (hit 2, missed 4), up 0x40000 (0x80000, 0x100000), right 0x200 (0x400, 0x800), +12 ..
 *   +20 models, +72 its speed;
 *  the game's own work (8180): +0 step, +1 the signal (0 left, 1 up, 2 right, 3 shock, 4 shock over), +2 the winners'
 *   place, +20 1 = nobody won, +24 / +28 time and length of this signal.
 * Hooks in m791_recomp.c: m791_BowserMain (8180, every frame of play), m791_BowserSignal (8ED8, the next signal),
 * m791_BowserAct (1858 18B0 1908: a hero moved), m791_BowserCom (A5C, the computer's stick), m791_BowserOver (8344).
 * The board gives the heroes the seats 0, 3, 4 and 7 of Mp7PlayerConf8 (the outer places). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

#define PLAYER(s6, i) U32AT(U32AT(s6, 8 + (i) * 4), 92)
#define MACHINE(s6, i) U32AT(U32AT(s6, 40 + (i) * 4), 92)
#define OUT 0x40
#define BUSY 0x10

/* tuning (Kyle can change these after playtesting) */
#define M791_FIRST 5
#define M791_ROUNDS 10
#define M791_MAX (M791_FIRST + M791_ROUNDS)
#define M791_THINK 75        /* Bowser's time for one, a frame less every round */
#define M791_BEAT 66         /* the heroes' time for one ... */
#define M791_BEAT_LESS 3     /* ... and this much less every round */
#define M791_TURN 50         /* a breath before the heroes' first one */

#define STEP_SHOW 0
#define STEP_SHOCK 1
#define STEP_SHOCKOFF 2
#define STEP_REPEAT 3

static const s8 m791Seat[4] = { 0, 3, 4, 7 };
static const u32 m791Bit[3] = { 0x1, 0x40000, 0x200 };      /* left, up, right */
static const u32 m791Miss[3] = { 0x4, 0x100000, 0x800 };
static s32 m791State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m791S6;
static s32 m791Made;
static s32 m791Step;
static s32 m791Round;   /* 0 .. 9 */
static s32 m791Num;     /* how many this round has */
static s32 m791Got;     /* Bowser has entered this many */
static s32 m791At;      /* the heroes are at this one */
static s8 m791Order[M791_MAX];
static s32 m791Wait;
static s32 m791Neutral;
static s32 m791Beat;    /* the heroes' beat is running */
static s32 m791Done[4]; /* moved on this beat */
static s32 m791ComT[4];
static s32 m791ComDir[4];
static s32 m791Arrow;   /* frames the arrow stays */
static s32 m791ArrowDir;
static s32 m791Won;     /* 1 the heroes, 2 Bowser */

static s32 m791BowserOn(void)
{
    if (m791State == 0) {
        m791State = BowserModeMp7Take(791) ? 1 : -1;
    }
    return m791State > 0;
}

static s32 m791Hero(s32 seat)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m791Seat[i] == seat) {
            return i;
        }
    }
    return -1;
}

static void m791Tri(f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 z)
{
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 3);
    GXPosition3f32(x0, y0, z);
    GXPosition3f32(x1, y1, z);
    GXPosition3f32(x2, y2, z);
    GXEnd();
}

static void m791ArrowShape(f32 x, f32 y, f32 z, f32 s, s32 dir)
{
    f32 k = dir == 0 ? -1.0f : 1.0f;

    if (dir == 1) {
        m791Tri(x - s, y, x + s, y, x, y + s, z);
        m791Tri(x - s * 0.45f, y, x + s * 0.45f, y, x - s * 0.45f, y - s, z);
        m791Tri(x + s * 0.45f, y, x + s * 0.45f, y - s, x - s * 0.45f, y - s, z);
    }
    else {
        m791Tri(x, y - s, x, y + s, x + s * k, y, z);
        m791Tri(x, y - s * 0.45f, x, y + s * 0.45f, x - s * k, y - s * 0.45f, z);
        m791Tri(x, y + s * 0.45f, x - s * k, y + s * 0.45f, x - s * k, y - s * 0.45f, z);
    }
}

/* the arrow over Bowser and one dot for each of this round's moves */
static void m791Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 x, y, s;
    s32 i, full;

    if (m791Made == 0 || m791Won || MgSeqModeGet() != 5) {
        return;
    }
    bdBegin(mtx, 0);
    if (m791Arrow > 0 && (m791Step == STEP_SHOW || m791Step == STEP_SHOCK)) {
        s = 70.0f + (m791Arrow > 18 ? (m791Arrow - 18) * 3.0f : 0.0f);
        bdColor(40, 0, 0, 255);
        m791ArrowShape(bb.pos.x, bb.pos.y + 400.0f, 150.0f, s + 16.0f, m791ArrowDir);
        bdColor(255, m791ArrowDir == 1 ? 210 : 120, m791ArrowDir == 2 ? 90 : 0, 255);
        m791ArrowShape(bb.pos.x, bb.pos.y + 400.0f, 151.0f, s, m791ArrowDir);
    }
    full = m791Step == STEP_REPEAT ? m791At + (m791Beat ? 1 : 0) : m791Got;
    for (i = 0; i < m791Num; i++) {
        x = bb.pos.x + (i - (m791Num - 1) * 0.5f) * 24.0f;
        y = bb.pos.y - 40.0f;
        s = m791Step == STEP_REPEAT && m791Beat && i == m791At ? 12.0f : 8.0f;
        if (i >= full) {
            bdColor(60, 60, 70, 220);
        }
        else if (m791Step == STEP_REPEAT) {
            bdColor(70, 230, 90, 255);
        }
        else {
            bdColor(255, 140, 20, 255);
        }
        m791Tri(x - s, y - s, x + s, y - s, x + s, y + s, 150.0f);
        m791Tri(x - s, y - s, x + s, y + s, x - s, y + s, 150.0f);
    }
}

static void m791Hide(s16 mdl)
{
    if (mdl >= 0) {
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    }
}

static void m791Setup(u32 s6)
{
    s32 i, k;

    m791Made = 1;
    m791Num = M791_FIRST;
    m791Wait = 60;
    bbCreate(1.2f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bb.pos.x = 0.0f;
    bb.pos.y = 130.0f;
    bb.pos.z = 0.0f;
    bbPut();
    bdCreate(m791Draw, 6, 1);
    for (i = 0; i < 8; i++) {
        u32 player = PLAYER(s6, i);
        u32 machine = MACHINE(s6, i);

        if (m791Hero(i) >= 0) {
            S16AT(player, 10) = 0; /* everybody has a controller: the Control Stick */
            continue;
        }
        U16AT(player, 2) |= OUT | BUSY;
        for (k = 16; k <= 20; k += 2) {
            m791Hide(S16AT(player, k));
        }
        for (k = 12; k <= 20; k += 2) {
            m791Hide(S16AT(machine, k));
        }
    }
}

static s32 m791Alive(void)
{
    s32 i, alive = 0;

    for (i = 0; i < 4; i++) {
        if ((U16AT(PLAYER(m791S6, m791Seat[i]), 2) & OUT) == 0) {
            alive |= 1 << i;
        }
    }
    return alive;
}

static void m791Enter(s32 dir)
{
    m791Order[m791Got++] = (s8)dir;
    m791ArrowDir = dir;
    m791Arrow = 26;
    m791Wait = M791_THINK - m791Round;
    m791Neutral = 0;
    Mp7HuAudFXPlay(2023);
    bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 14.0f, 2.2f);
    bb.rot = dir == 0 ? -40.0f : (dir == 2 ? 40.0f : 0.0f);
}

/* Bowser's turn */
static void m791Show(u32 work)
{
    s32 dir = -1, i;

    for (i = 0; i < 4; i++) {
        U16AT(PLAYER(m791S6, m791Seat[i]), 2) |= BUSY; /* only watching */
    }
    F32AT(work, 24) = 0.0f;
    if (m791Got >= m791Num) {
        if (m791Arrow == 0) {
            F32AT(work, 24) = 100000.0f; /* on to the shock */
            F32AT(work, 28) = 1.0f;
        }
        return;
    }
    if (m791Wait > 0) {
        m791Wait--;
    }
    if (bb.com) {
        if (m791Wait < 40 + m791Round && m791Arrow == 0) {
            dir = frandmod(3);
        }
    }
    else {
        BowserModePadUpdate();
        if (bowserPadStkX < 25 && bowserPadStkX > -25 && bowserPadStkY < 25) {
            m791Neutral = 1;
        }
        if (bowserPadBtnDown & PAD_BUTTON_LEFT) {
            dir = 0;
        }
        else if (bowserPadBtnDown & PAD_BUTTON_UP) {
            dir = 1;
        }
        else if (bowserPadBtnDown & PAD_BUTTON_RIGHT) {
            dir = 2;
        }
        else if (m791Neutral) {
            if (bowserPadStkY > 45 && bowserPadStkY > bowserPadStkX && bowserPadStkY > -bowserPadStkX) {
                dir = 1;
            }
            else if (bowserPadStkX > 45) {
                dir = 2;
            }
            else if (bowserPadStkX < -45) {
                dir = 0;
            }
        }
        if (dir < 0 && m791Wait == 0) {
            dir = frandmod(3);
        }
    }
    if (dir >= 0 && m791Arrow <= 12) { /* one arrow at a time, or nobody could follow */
        m791Enter(dir);
    }
}

/* m791_f1_8180, every frame of play before MP7's own step */
void m791_BowserMain(u32 s6, u32 work)
{
    s32 i, alive;

    if (!m791BowserOn()) {
        return;
    }
    m791S6 = s6;
    if (!m791Made) {
        m791Setup(s6);
    }
    if (m791Arrow > 0) {
        m791Arrow--;
    }
    if (m791Step == STEP_SHOW && S8AT(work, 0) == 1) {
        m791Show(work);
    }
    if (m791Step == STEP_REPEAT && m791Beat && S8AT(work, 0) == 1 && F32AT(work, 24) > F32AT(work, 28)) {
        m791Beat = 0;
        for (i = 0; i < 4; i++) {
            u32 machine = MACHINE(s6, m791Seat[i]);

            if (!m791Done[i] && (U16AT(PLAYER(s6, m791Seat[i]), 2) & OUT) == 0) {
                U32AT(machine, 8) |= m791Bit[m791Order[m791At]] | m791Miss[m791Order[m791At]];
                OSReport("m791 bowser: hero %d too late\n", i);
            }
        }
        m791At++;
    }
    alive = m791Alive();
    boOut(~alive);
    BowserModeLiveInfo(0, m791Round + 1);
    BowserModeLiveInfo(1, m791Step == STEP_SHOW ? m791Got : m791At);
    BowserModeLiveInfo(2, alive);
    BowserModeLiveInfo(3, m791Step | (m791Num << 4));
    bbPut();
    if (m791Step != STEP_SHOW && bb.motNow == BBM_PUNCH && Hu3DMotionEndCheck(bb.mdl)) {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        bb.rot = 0.0f;
    }
}

/* m791_f1_8ED8, the next signal: -1 MP7's own, 3 the shock, 4 the shock is over, 5 none from MP7 */
s32 m791_BowserSignal(u32 work)
{
    s32 i, k, len;

    if (!m791BowserOn() || m791S6 == 0) {
        return -1;
    }
    F32AT(work, 24) = 0.0f;
    if (m791Step == STEP_SHOW && m791Got >= m791Num) {
        m791Step = STEP_SHOCK;
        return 3;
    }
    if (m791Step == STEP_SHOCK) {
        m791Step = STEP_SHOCKOFF;
        return 4;
    }
    if (m791Step == STEP_SHOCKOFF) {
        m791Step = STEP_REPEAT;
        m791At = 0;
        m791Beat = 0;
        F32AT(work, 28) = (f32)M791_TURN;
        S8AT(work, 1) = -1;
        return 5;
    }
    if (m791Step == STEP_REPEAT && m791At >= m791Num) {
        m791Round++;
        if (m791Round >= M791_ROUNDS) {
            m791Won = 1;
        }
        else {
            m791Step = STEP_SHOW;
            m791Got = 0;
            m791Num = M791_FIRST + m791Round;
            m791Wait = M791_THINK;
            m791Neutral = 0;
        }
    }
    S8AT(work, 1) = -1;
    if (m791Step == STEP_SHOW || m791Won) {
        F32AT(work, 28) = 100000.0f;
        return 5;
    }
    /* the heroes' next beat: nothing shows which one it is */
    m791Beat = 1;
    len = M791_BEAT - m791Round * M791_BEAT_LESS;
    F32AT(work, 28) = (f32)len;
    for (i = 0; i < 4; i++) {
        u32 player = PLAYER(m791S6, m791Seat[i]);

        m791Done[i] = 0;
        F32AT(MACHINE(m791S6, m791Seat[i]), 72) = 1.0f + 0.07f * m791Round;
        m791ComT[i] = 6 + frandmod(len > 30 ? len - 24 : 6);
        m791ComDir[i] = m791Order[m791At];
        k = S16AT(player, 14);
        k = k < 0 ? 0 : (k > 3 ? 3 : k);
        if (frandmod(1000) < 45 - k * 12 + m791Num * 2 - 10) {
            m791ComDir[i] = (m791Order[m791At] + 1 + frandmod(2)) % 3;
        }
    }
    return 5;
}

/* a hero moved (left 0, up 1, right 2), just before MP7 looks if that machine wanted it */
void m791_BowserAct(u32 machine, s32 dir)
{
    s32 i, want;

    if (!m791BowserOn() || m791Step != STEP_REPEAT || !m791Beat) {
        return;
    }
    i = m791Hero(S8AT(machine, 0));
    if (i < 0 || m791Done[i]) {
        return;
    }
    m791Done[i] = 1;
    want = m791Order[m791At];
    if (dir == want) {
        U32AT(machine, 8) |= m791Bit[want];
    }
    else {
        U32AT(machine, 8) |= m791Bit[want] | m791Miss[want];
        OSReport("m791 bowser: hero %d went %d, not %d\n", i, dir, want);
    }
}

/* m791_f1_A5C: the computer's stick for this frame */
void m791_BowserCom(u32 work, u32 player)
{
    s32 i;

    if (!m791BowserOn() || S16AT(player, 12) == 0 || m791Step == STEP_SHOCK || m791Step == STEP_SHOCKOFF) {
        return;
    }
    i = m791Hero(S32AT(player, 52));
    F32AT(player, 60) = F32AT(player, 68) = 0.0f;
    if (i < 0 || m791Step != STEP_REPEAT || !m791Beat || m791Done[i] || F32AT(work, 24) < m791ComT[i]) {
        return;
    }
    if (m791ComDir[i] == 1) {
        F32AT(player, 68) = -1.0f;
    }
    else {
        F32AT(player, 60) = m791ComDir[i] == 0 ? -1.0f : 1.0f;
    }
}

/* m791_f1_8344, is it over: 0 MP7 decides, 1 not yet, 2 yes */
s32 m791_BowserOver(u32 s6, u32 work)
{
    extern u16 m791_8PWinSet(s16 c1, s16 c2, s16 c3, s16 c4, s16 c5, s16 c6, s16 c7, s16 c8);
    s16 won[4];
    s32 i, n = 0, alive;

    if (!m791BowserOn() || !m791Made) {
        return 0;
    }
    alive = m791Alive();
    if (alive != 0 && !m791Won) {
        return 1;
    }
    won[0] = won[1] = won[2] = won[3] = -1;
    for (i = 0; i < 4; i++) {
        if (alive & (1 << i)) {
            u32 player = PLAYER(s6, m791Seat[i]);

            won[n++] = S16AT(player, 8);
            Mp7CoinWinAdd(i, 10);
            CharMotionShiftSet(S16AT(player, 8), S16AT(player, 26), 0.0f, 4.0f, 0);
        }
    }
    m791Won = alive ? 1 : 2;
    U32AT(work, 20) |= 1; /* no single winner to walk up to */
    S8AT(work, 2) = -1;
    m791_8PWinSet(won[0], won[1], won[2], won[3], -1, -1, -1, -1);
    bbMotSet(alive ? BBM_HIT : BBM_LAUGH, alive ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    bb.rot = 0.0f;
    bbPut();
    OSReport("m791 bowser: over in round %d, alive %x\n", m791Round + 1, alive);
    return 2;
}

#ifdef __cplusplus
}
#endif
