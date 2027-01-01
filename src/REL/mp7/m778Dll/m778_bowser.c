#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Grin and Bar It (m778), an 8-player game of MP7.
 *
 * Four heroes stand under the long bar and jump over it when it comes round, as in Mario Party 7 (the other four
 * places stay empty). Kyle's design: Bowser turns the bar himself by rotating his Control Stick.
 *  - faster on the stick = a faster bar, turning the other way round = the bar slows down, stops and comes back;
 *  - the bar is heavy: it takes a moment to follow him, and that is what the heroes can read;
 *  - its slowest and its fastest speed go up over the 45 seconds. Letting go of the stick leaves it at the slowest;
 *  - every hero who still stands when the time is up wins. Bowser wins when all four are out.
 * Heroes jump with L, R or A. With no controller synced to the app the computer turns the bar.
 *
 * Read from the recompiled code (m778_recomp.c), s6 = m778_s6:
 *  s6 +256 the bar's object, +264 +268 the two who hold it, +272 + 4 i the players, +316 the winner, +320 how many
 *   are out, +16 teams;  an object's work is at its +92.
 *  bar work: +0 +2 the models (the second one carries the points it hits with), +4 turning, +8 frames a turn takes,
 *   +420 + 4 seat: how far round it is seen from that place (0 = above, 180 = under the feet, falling before that);
 *  player work: +16 port, +20 his button, +24 model, +46 place, +200 computer, +232 the computer jumps at this
 *   angle, +236 and holds the button this long, +240 out.
 * Hooks in m778_recomp.c: m778_BowserMain (m778_f1_36C, every frame until the end), m778_BowserGhost (m778_f1_1584),
 * m778_BowserBar / m778_BowserBarEnd (m778_f1_3BD0), m778_BowserLineup / m778_BowserWin (m778_f1_954).
 * The board gives the heroes the seats 0, 2, 5 and 7 of Mp7PlayerConf8 (BowserMp7Conf8Set). */
#include "../m757Dll/bowser_body.h"
#include "mp7/mgtimer.h"
#include "mp7/mp7deluxe.h"

#define M778_SEATS 8
#define PLAYER(s6, i) U32AT(U32AT(s6, 272 + (i) * 4), 92)

/* tuning (Kyle can change these after playtesting): degrees a frame */
#define M778_TIME 2700      /* 45 seconds */
#define M778_LOW0 3.0f
#define M778_LOW1 5.0f
#define M778_HIGH0 6.5f
#define M778_HIGH1 12.5f
#define M778_PULL 0.13f     /* how fast the bar follows him, a frame */

static const s8 m778Seat[4] = { 0, 2, 5, 7 };
static s32 m778State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m778Made;
static s32 m778Time;
static s32 m778Over;
static f32 m778Angle;     /* 0..360: the bar's motion */
static f32 m778Speed;
static f32 m778Rate;      /* how fast he turns the stick */
static f32 m778Last;
static s32 m778Held;
static f32 m778Dir;
static f32 m778ComWant;
static s32 m778ComT;
static f32 m778Err[4];
static f32 m778Seen[4];
static MGTIMER *m778Timer;
static s32 m778LogT;

static s32 m778BowserOn(void)
{
    if (m778State == 0) {
        m778State = BowserModeMp7Take(778) ? 1 : -1;
    }
    return m778State > 0;
}

static s32 m778SeatHero(s32 seat)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m778Seat[i] == seat) {
            return i;
        }
    }
    return -1;
}

/* m778_f1_1584 (a player before the game starts): TRUE = an empty place */
s32 m778_BowserGhost(u32 obj)
{
    u32 work = U32AT(obj, 92);

    if (!m778BowserOn()) {
        return 0;
    }
    if (m778SeatHero(S32AT(work, 0)) >= 0) {
        U32AT(work, 20) = 0x4000 | 0x2000 | PAD_BUTTON_A;
        return 0;
    }
    U32AT(work, 240) = 1;
    U32AT(work, 244) = 0;
    Hu3DModelAttrSet(S16AT(work, 24), HU3D_ATTR_DISPOFF);
    return 1;
}

static f32 m778Mix(f32 a, f32 b)
{
    f32 t = m778Time / (f32)M778_TIME;

    return a + (b - a) * (t > 1.0f ? 1.0f : t);
}

/* how fast he wants the bar, with its sign */
static f32 m778Want(void)
{
    f32 low = m778Mix(M778_LOW0, M778_LOW1), high = m778Mix(M778_HIGH0, M778_HIGH1);
    f32 a, mag;

    if (bb.com) {
        if (--m778ComT <= 0) {
            m778ComT = 80 + frandmod(140);
            m778ComWant = frandmod(100) * 0.01f;
            if (frandmod(100) < 35) {
                m778Dir = -m778Dir;
            }
        }
        return m778Dir * (low + (high - low) * m778ComWant);
    }
    bbPadRead();
    a = 0.0f;
    if (bbDist(bb.sx, bb.sz) > 0.55f) {
        a = bbAngle(bb.sx, -bb.sz);
        m778Rate += ((m778Held ? bbDiff(a, m778Last) : 0.0f) - m778Rate) * 0.12f;
        m778Last = a;
        m778Held = 1;
    }
    else {
        m778Held = 0;
        m778Rate *= 0.93f;
    }
    if (m778Rate > 1.5f) {
        m778Dir = 1.0f;
    }
    else if (m778Rate < -1.5f) {
        m778Dir = -1.0f;
    }
    mag = (m778Rate < 0.0f ? -m778Rate : m778Rate) * 0.85f;
    mag = mag < low ? low : (mag > high ? high : mag);
    return m778Dir * mag;
}

static void m778ModelTurn(s16 mdl)
{
    f32 max;

    if (mdl < 0) {
        return;
    }
    max = Hu3DMotionMaxTimeGet(mdl);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DMotionTimeSet(mdl, (max - 0.05f) * m778Angle / 360.0f);
}

/* m778_f1_3BD0 (the bar, every frame), before MP7's own turning */
void m778_BowserBar(u32 s6, u32 bar)
{
    f32 want, abs;

    if (!m778BowserOn() || MgSeqModeGet() != 5) {
        return;
    }
    if (m778Over) {
        return;
    }
    if (m778Time == 0) {
        f32 max = Hu3DMotionMaxTimeGet(S16AT(bar, 0));

        m778Angle = max > 0.0f ? 360.0f * Hu3DMotionTimeGet(S16AT(bar, 0)) / max : 0.0f;
        m778Speed = M778_LOW0;
        m778Dir = 1.0f;
        m778ComT = 180;
    }
    m778Time++;
    want = m778Want();
    if (m778Speed < want - M778_PULL) {
        m778Speed += M778_PULL;
    }
    else if (m778Speed > want + M778_PULL) {
        m778Speed -= M778_PULL;
    }
    else {
        m778Speed = want;
    }
    m778Angle += m778Speed;
    while (m778Angle >= 360.0f) {
        m778Angle -= 360.0f;
    }
    while (m778Angle < 0.0f) {
        m778Angle += 360.0f;
    }
    m778ModelTurn(S16AT(bar, 0));
    m778ModelTurn(S16AT(bar, 2));
    m778ModelTurn(S16AT(U32AT(U32AT(s6, 264), 92), 0));
    m778ModelTurn(S16AT(U32AT(U32AT(s6, 268), 92), 0));
    abs = m778Speed < 0.0f ? -m778Speed : m778Speed;
    S16AT(bar, 8) = (s16)(360.0f / (abs < 3.0f ? 3.0f : abs)); /* how hard it throws those it hits */
}

/* m778_f1_3BD0, after the angles are known: the computer's heroes read them for a bar that comes round one way */
void m778_BowserBarEnd(u32 s6, u32 bar)
{
    s32 i;
    f32 a, abs, lead;
    u32 work;

    if (!m778BowserOn() || MgSeqModeGet() != 5) {
        return;
    }
    if (m778Speed < 0.0f) {
        for (i = 0; i < M778_SEATS; i++) {
            F32AT(bar, 420 + i * 4) = 360.0f - F32AT(bar, 420 + i * 4);
        }
    }
    abs = m778Speed < 0.0f ? -m778Speed : m778Speed;
    for (i = 0; i < 4; i++) {
        work = PLAYER(s6, m778Seat[i]);
        a = F32AT(bar, 420 + S16AT(work, 46) * 4);
        if (a < m778Seen[i] - 90.0f) {
            s32 diff = S32AT(work, 204);

            diff = diff < 0 ? 0 : (diff > 3 ? 3 : diff);
            m778Err[i] = (frandmod(200) - 100) * 0.01f * (4.5f - diff); /* frames too early or too late */
        }
        m778Seen[i] = a;
        lead = 180.0f - abs * (9.5f + m778Err[i]);
        F32AT(work, 232) = lead < 20.0f ? 20.0f : lead;
        lead = 30.0f / (abs < 3.0f ? 3.0f : abs);
        F32AT(work, 236) = lead < 4.0f ? 4.0f : lead;
    }
}

/* m778_f1_36C, every frame until the game is over */
void m778_BowserMain(u32 s6)
{
    s32 i, mode, alive = 0;
    f32 abs;

    if (!m778BowserOn()) {
        return;
    }
    if (!m778Made) {
        m778Made = 1;
        bbCreate(1.5f, 0.0f, 0);
        bbStepSet(BBS_OFF);
        bb.pos.x = 0.0f;
        bb.pos.y = -120.0f;
        bb.pos.z = -620.0f;
        bbPut();
        U32AT(s6, 16) = 0; /* no teams */
        U32AT(s6, 320) = 4; /* the empty places */
    }
    mode = MgSeqModeGet();
    if (mode != 5) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (S32AT(PLAYER(s6, m778Seat[i]), 240) == 0) {
            alive |= 1 << i;
        }
    }
    boOut(~alive);
    if (m778Timer == NULL && m778Time > 0) {
        m778Timer = MgTimerCreate(0);
        MgTimerParamSet(m778Timer, M778_TIME, 0, 0);
        MgTimerPosSet(m778Timer, 288, 418);
        MgTimerModeOnSet(m778Timer, 1);
    }
    if (!m778Over && m778Time > 0 && (alive == 0 || m778Time >= M778_TIME)) {
        m778Over = 1;
        OSReport("m778 bowser: over, alive %x after %d\n", alive, m778Time);
        U32AT(s6, 320) = alive ? 7 : 8;
        U32AT(U32AT(U32AT(s6, 256), 92), 4) = 0;
        Hu3DModelAttrSet(S16AT(U32AT(U32AT(s6, 256), 92), 0), HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(S16AT(U32AT(U32AT(s6, 256), 92), 2), HU3D_MOTATTR_PAUSE);
        MgTimerModeOffSet(m778Timer);
        for (i = 0; i < 4; i++) {
            if (alive & (1 << i)) {
                Mp7CoinWinAdd(i, 10);
            }
        }
        bbMotSet(alive ? BBM_HIT : BBM_LAUGH, alive ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    if (m778Over) {
        return;
    }
    abs = m778Speed < 0.0f ? -m778Speed : m778Speed;
    BowserModeLiveInfo(0, (M778_TIME - m778Time + 59) / 60);
    BowserModeLiveInfo(1, (s32)(abs * 8.0f));
    BowserModeLiveInfo(2, alive);
    BowserModeLiveInfo(3, m778Speed < 0.0f ? 1 : 0);
    if (++m778LogT >= 120) {
        m778LogT = 0;
        OSReport("m778 bowser: speed %d/100 want dir %d alive %x\n", (s32)(m778Speed * 100.0f), (s32)m778Dir, alive);
    }
}

/* m778_f1_954 at the lineup: the winners side by side, MP7 puts one in the middle */
void m778_BowserLineup(u32 s6)
{
    s32 i, n = 0, k = 0;
    u32 work;

    if (!m778BowserOn()) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (S32AT(PLAYER(s6, m778Seat[i]), 240) == 0) {
            n++;
        }
    }
    for (i = 0; i < 4; i++) {
        work = PLAYER(s6, m778Seat[i]);
        if (S32AT(work, 240) == 0) {
            Hu3DModelPosSet(S16AT(work, 24), (k * 2 - (n - 1)) * 85.0f, 0.0f, 0.0f);
            k++;
        }
        else {
            Hu3DModelPosSet(S16AT(work, 24), (i * 2 - 3) * 150.0f, -120.0f, 240.0f);
        }
    }
    bb.pos.y = -120.0f;
    bbPut();
}

/* m778_f1_954: the winners' names (0 = not Bowser Mode) */
s32 m778_BowserWin(u32 s6)
{
    extern u16 m778_WinSet(s16 c1, s16 c2, s16 c3, s16 c4);
    s16 won[4];
    s32 i, n = 0;

    if (!m778BowserOn()) {
        return 0;
    }
    won[0] = won[1] = won[2] = won[3] = -1;
    for (i = 0; i < 4; i++) {
        if (S32AT(PLAYER(s6, m778Seat[i]), 240) == 0) {
            won[n++] = (s16)S32AT(PLAYER(s6, m778Seat[i]), 8);
        }
    }
    m778_WinSet(won[0], won[1], won[2], won[3]);
    return 1;
}

#ifdef __cplusplus
}
#endif
