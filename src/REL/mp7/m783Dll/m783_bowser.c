#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Rope a Dope (m783), an 8-player game of MP7.
 *
 * Pairs tied together by a rope run a narrow course. Kyle's design: Bowser is roped to a Koopa Kid and his player
 * drives both (left stick Bowser, right stick the Kid); the two pairs of heroes have the left side of the picture,
 * Bowser's pair the middle of the right side, and the fourth course is gone. The heroes win only if BOTH pairs reach
 * the goal before Bowser's.
 * With no controller synced to the app the computer drives Bowser's pair as MP7 does.
 *
 * Read from the recompiled code (m783_recomp.c): the players' list at m783_s6 + 252 (two per pair, in seat order);
 *  player: +0 seat, +60 place in the pair, +64 port, +72 what the ground check found (2 = the goal), +76 last
 *   checkpoint, +80 x y z, +164 rope;  m783_s6 + 256 the pair that won (-1 none yet), + 100 the winners' object
 *   (seats from +4 on, -1 = no more);  the course: m783_s6 + 56, its number of points +64, the points +68, two per
 *   checkpoint. Bit n of a camera = the view of pair n.
 * Hooks in m783_recomp.c: m783_BowserStart (6088), m783_BowserStick (6DE8, a player's stick), m783_BowserGoal (80DC, who
 * is at the goal), m783_BowserView (12428, a view's corners), m783_BowserResult (21750, the winners).
 * The board gives the heroes the seats 0-3 of Mp7PlayerConf8, Bowser seat 4 and his Kid seat 5. */
#include "../m757Dll/bowser_body.h"
#include "mp7/mp7deluxe.h"

#define PLAYER(s6, i) U32AT(U32AT(s6, 252), (i) * 4)
#define ON_GOAL 2
#define OFF_GOAL 0xBF80
#define VILLAINS 2 /* Bowser's pair */

static s32 m783State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m783Com;   /* the computer drives Bowser's pair */
static s32 m783Home;  /* bit = pair of heroes at the goal */
static s32 m783Zoom;  /* the winners' view grows */
static s32 m783LogT;
static f32 m783SplitX = 320.0f;

static s32 m783BowserOn(void)
{
    if (m783State == 0) {
        m783State = BowserModeMp7Take(783) ? 1 : -1;
        m783Com = !BowserModePadSynced();
    }
    return m783State > 0;
}

/* before the players are made: who gets a controller */
void m783_BowserStart(void)
{
    s32 i;

    if (!m783BowserOn()) {
        return;
    }
    for (i = 4; i < 8; i++) {
        Mp7PlayerConf8[i].iscom = (i < 6 && m783Com) ? 1 : 0;
    }
}

static f32 m783Axis(s32 v)
{
    if (v < 12 && v > -12) {
        return 0.0f;
    }
    return v / 72.0f;
}

/* a player's stick, 1 = full, z toward the picture's front */
void m783_BowserStick(u32 p, u32 stick)
{
    s32 seat = S32AT(p, 0);
    s32 pad;

    if (!m783BowserOn()) {
        return;
    }
    if (seat >= 6) { /* nobody runs the fourth course */
        F32AT(stick, 0) = 0.0f;
        F32AT(stick, 8) = 0.0f;
        return;
    }
    if (Mp7PlayerConf8[seat].iscom) {
        return;
    }
    if (seat < 4) { /* each hero has a controller of his own here */
        pad = Mp7PlayerConf8[seat].pad_idx;
        F32AT(stick, 0) = m783Axis(HuPadStkX[pad]);
        F32AT(stick, 8) = -m783Axis(HuPadStkY[pad]);
        return;
    }
    BowserModePadUpdate();
    if (seat == 4) {
        F32AT(stick, 0) = m783Axis(bowserPadStkX);
        F32AT(stick, 8) = -m783Axis(bowserPadStkY);
    }
    else {
        F32AT(stick, 0) = m783Axis(bowserPadSubX);
        F32AT(stick, 8) = -m783Axis(bowserPadSubY);
    }
}

static s32 m783AtGoal(u32 s6, s32 pair)
{
    u32 a = U32AT(PLAYER(s6, pair * 2), 72);
    u32 b = U32AT(PLAYER(s6, pair * 2 + 1), 72);

    return (a & ON_GOAL) && !(a & OFF_GOAL) && (b & ON_GOAL) && !(b & OFF_GOAL);
}

static void m783GoalSet(u32 s6, s32 pair, s32 on)
{
    s32 i;
    u32 p;

    for (i = 0; i < 2; i++) {
        p = PLAYER(s6, pair * 2 + i);
        if (on) {
            U32AT(p, 72) = (U32AT(p, 72) | ON_GOAL) & ~OFF_GOAL;
        }
        else {
            U32AT(p, 72) &= ~ON_GOAL;
        }
    }
}

/* how much of the course a pair has behind it, 0 to 100 */
static s32 m783Way(u32 s6, s32 pair)
{
    u32 course = U32AT(s6, 56);
    s32 n, way;
    f32 z0, z1, z;

    if (course == 0 || (n = S32AT(course, 64)) < 4) {
        return 0;
    }
    z0 = F32AT(U32AT(course, 68), 8);
    z1 = F32AT(U32AT(course, 68), (n - 2) * 12 + 8);
    if (z0 - z1 < 1.0f && z1 - z0 < 1.0f) {
        return 0;
    }
    z = (F32AT(PLAYER(s6, pair * 2), 88) + F32AT(PLAYER(s6, pair * 2 + 1), 88)) * 0.5f;
    way = (s32)(100.0f * (z - z0) / (z1 - z0));
    return way < 0 ? 0 : (way > 100 ? 100 : way);
}

/* every frame, before MP7 looks who is at the goal: one pair of heroes alone has not won yet */
void m783_BowserGoal(u32 s6)
{
    s32 i;

    if (!m783BowserOn() || S32AT(s6, 256) >= 0) {
        return;
    }
    m783GoalSet(s6, 3, 0);
    if (MgSeqModeGet() == 5) {
        for (i = 0; i < 2; i++) {
            if (!(m783Home & (1 << i)) && m783AtGoal(s6, i)) {
                m783Home |= 1 << i;
                OSReport("m783 bowser: pair %d of the heroes is home\n", i);
            }
        }
        for (i = 0; i < 3; i++) {
            BowserModeLiveInfo(i, i < 2 && (m783Home & (1 << i)) ? 100 : m783Way(s6, i));
        }
        BowserModeLiveInfo(3, m783Home);
        if (++m783LogT >= 120) {
            m783LogT = 0;
            OSReport("m783 bowser: way %d %d, Bowser %d, home %d\n", m783Way(s6, 0), m783Way(s6, 1), m783Way(s6, 2), m783Home);
        }
    }
    /* Bowser's pair first: it has won, whatever the heroes did */
    if (m783AtGoal(s6, VILLAINS)) {
        m783GoalSet(s6, 0, 0);
        m783GoalSet(s6, 1, 0);
        return;
    }
    m783GoalSet(s6, 0, 0);
    m783GoalSet(s6, 1, 0);
    if (m783Home == 3) {
        /* the later pair is the one shown */
        m783GoalSet(s6, m783Way(s6, 0) < m783Way(s6, 1) ? 0 : 1, 1);
    }
}

/* the corners of a view (left, top, right, bottom) MP7 is about to set. After somebody won, MP7 moves the cross
 * between the views until the winners' view fills the picture */
void m783_BowserView(u32 s6, s32 bit, s32 *v)
{
    static const s16 view[3][4] = { { 0, 0, 320, 240 }, { 0, 240, 320, 480 }, { 320, 120, 640, 360 } };
    static const s16 full[4] = { 0, 0, 640, 480 };
    s32 i, pair, won;
    f32 t;

    if (!m783BowserOn()) {
        return;
    }
    for (pair = 0; pair < 4 && bit != (1 << pair); pair++) {
    }
    if (pair >= 4) {
        return;
    }
    won = U32AT(s6, 252) ? S32AT(s6, 256) : -1;
    if (pair == 0 && won >= 0 && m783Zoom == 0 && v[2] != 320) {
        m783Zoom = 1;
    }
    if (pair == 0) {
        m783SplitX = v[2];
    }
    if (pair == 3 || (m783Zoom && pair != won)) {
        v[0] = v[1] = v[2] = v[3] = 0;
        return;
    }
    t = 0.0f;
    if (m783Zoom) {
        t = (m783SplitX - 320.0f) / 320.0f;
        t = t < 0.0f ? -t : t;
        t = t > 1.0f ? 1.0f : t;
    }
    for (i = 0; i < 4; i++) {
        v[i] = view[pair][i] + (s32)(t * (full[i] - view[pair][i]));
    }
}

/* the winners' seats, in place of the one pair MP7 wrote down */
void m783_BowserResult(u32 s6)
{
    u32 w = U32AT(s6, 100);
    s32 i, won;

    if (!m783BowserOn() || (won = S32AT(s6, 256)) < 0 || S32AT(w, 4) < 0) {
        return;
    }
    for (i = 0; i < 8; i++) {
        S32AT(w, 4 + i * 4) = -1;
    }
    if (won == VILLAINS) {
        S32AT(w, 4) = 4;
        return;
    }
    for (i = 0; i < 4; i++) {
        S32AT(w, 4 + i * 4) = i;
        Mp7CoinWinAdd(i, 10);
    }
}

#ifdef __cplusplus
}
#endif
