#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Scaldin' Cauldron (m561). It plays like Hide and Go BOOM!.
 *
 *  - The heroes have 10 seconds to jump into a cauldron (B, A, X, as in Mario Party 5). For the last 3 seconds the
 *    camera looks at the floor, so Bowser does not see where they go.
 *  - Then Bowser walks in and picks: TAP a cauldron's button = he burns it. HOLD the button until his move starts =
 *    a fake: he only acts as if. Two fakes at most. He burns 2 of the 3 cauldrons.
 *  - He wins when at most one hero is left.
 *  - The app never shows where a hero hides. With no controller Mario Party 5's own Bowser plays.
 *
 * Read from the recompiled code (m561_recomp.c), s6 = m561_s6:
 *  +0xC8 list of the four hero objects, data at +92: +36 state (2 can pick, 7 sits in his cauldron), +124 cauldron,
 *   +132 burnt, +144 frames a computer waits; +0xC4 -> Bowser's object, data at +92: +32 turn, +48 state (8 wait,
 *   6 turn to the cauldron, 9 and 10 fakes, 11 fire, 12 done, 13 / 14 happy / sad), +52 its time, +76 cauldron he
 *   turns to, +80 the one before, +84 how many burnt; +0x10 + 4 i cauldron i is burnt; +0 heroes left at the end;
 *  +0x7C / +0x70 / +0x64 camera, its up and its target.
 * Hooks in m561_recomp.c: m561_BowserSecs (f1_2514, the timer), m561_BowserPre / m561_BowserPost (f1_38EC, Bowser's
 * object, start and end), m561_BowserEnd (f1_298C). */
#include "game/bowser_port.h"

/* tuning (Kyle can change these after playtesting) */
#define M561_HIDE 600      /* 10 seconds to hide */
#define M561_LOOKDOWN 180  /* the camera looks away for the last 3 */
#define M561_FAKES 2
#define M561_WAIT 480      /* he picks by himself after 8 seconds */

static s32 m561Time;   /* frames of hiding so far */
static f32 m561Look;   /* 0 the game's camera .. 1 the floor */
static s32 m561Fakes;
static s32 m561Wait;
static s32 m561Pot = -1;
static s32 m561Held;   /* the pick's button is still down */
static s32 m561Before; /* Bowser's state before the game's own code ran */

static u32 m561Data(u32 s6)
{
    return U32AT(U32AT(U32AT(s6, 0xC4), 0), 92);
}

static u32 m561Hero(u32 s6, s32 i)
{
    return U32AT(U32AT(U32AT(s6, 0xC8), i * 4), 92);
}

/* m561_f1_2514 at the start of play: the time to hide */
u32 m561_BowserSecs(u32 s6, u32 frames)
{
    s32 i;

    if (!bpOn(561)) {
        return frames;
    }
    for (i = 0; i < 4; i++) {
        /* the computer heroes jump while the camera looks away, some a little earlier */
        S32AT(m561Hero(s6, i), 144) = M561_HIDE - M561_LOOKDOWN - 40 + (s32)frandmod(180);
    }
    m561Time = 0;
    return M561_HIDE;
}

static const u16 m561Btn[3] = { PAD_BUTTON_B, PAD_BUTTON_A, PAD_BUTTON_X };

void m561_BowserPre(u32 s6)
{
    u32 d = m561Data(s6);
    s32 i, pot = -1;

    if (!bpOn(561)) {
        return;
    }
    bpPad();
    if (m561Pot >= 0 && !(bp.btn & m561Btn[m561Pot])) {
        m561Held = 0;
    }
    m561Before = S32AT(d, 48);
    if (bp.com || m561Before != 8) {
        return;
    }
    /* the pick: the game's own 30 frames of waiting last until he chose */
    for (i = 0; i < 3; i++) {
        if ((bp.down & m561Btn[i]) && S32AT(s6, 0x10 + i * 4) == 0) {
            pot = i;
        }
    }
    if (pot >= 0) {
        m561Held = 1;
    }
    else if (++m561Wait >= M561_WAIT) {
        do {
            pot = (s32)frandmod(3);
        } while (S32AT(s6, 0x10 + pot * 4) != 0);
        m561Held = 0;
    }
    if (pot < 0) {
        S32AT(d, 52) = 0;
        return;
    }
    m561Wait = 0;
    m561Pot = pot;
    S32AT(d, 76) = pot;
    S32AT(d, 52) = 31; /* the wait is over: he turns to it */
    OSReport("m561 bowser: cauldron %d\n", pot);
}

void m561_BowserPost(u32 s6)
{
    u32 d = m561Data(s6);
    s32 now = S32AT(d, 48), i, left = 0;
    HuVecF aim;

    if (!bpOn(561)) {
        return;
    }
    if (!bp.com && m561Before == 6 && now != 6) {
        /* he has turned to it: button still down = only a fake */
        if (m561Held && m561Fakes < M561_FAKES) {
            now = m561Fakes == 0 ? 9 : 10;
            m561Fakes++;
        }
        else {
            now = 11;
        }
        S32AT(d, 48) = now;
        OSReport("m561 bowser: %s\n", now == 11 ? "fire" : "fake");
    }
    /* the camera looks at the floor in front of it for the last seconds of hiding */
    if (MgSeqModeGet() == BP_SEQ_MAIN && now < 2) {
        m561Time++;
        m561Look += m561Time >= M561_HIDE - M561_LOOKDOWN ? 0.05f : -0.05f;
    }
    else {
        m561Look -= 0.05f;
    }
    m561Look = bpClamp(m561Look, 0.0f, 1.0f);
    if (MgSeqModeGet() == BP_SEQ_MAIN && (now < 2 || m561Look > 0.0f || now == 2)) {
        f32 k = m561Look * m561Look * (3.0f - 2.0f * m561Look);
        f32 len = bpDist(F32AT(s6, 0x64) - F32AT(s6, 0x7C), F32AT(s6, 0x6C) - F32AT(s6, 0x84));

        aim.x = F32AT(s6, 0x64);
        aim.y = F32AT(s6, 0x68) - k * len * 6.0f;
        aim.z = F32AT(s6, 0x6C);
        { HuVecF cp_ = VECAT(s6, 0x7C), cu_ = VECAT(s6, 0x70); Hu3DCameraPosSetV(1, &cp_, &cu_, &aim); }
    }
    for (i = 0; i < 4; i++) {
        left += S32AT(m561Hero(s6, i), 132) == 0;
    }
    BowserModeLiveInfo(0, now < 2 ? 0 : (now == 8 ? 1 : (now == 7 || now >= 12 ? 3 : 2)));
    BowserModeLiveInfo(1, S32AT(s6, 0x10) | (S32AT(s6, 0x14) << 1) | (S32AT(s6, 0x18) << 2));
    BowserModeLiveInfo(2, M561_FAKES - m561Fakes);
    BowserModeLiveInfo(3, now < 2 ? (m561Time < M561_HIDE ? (M561_HIDE - m561Time + 59) / 60 : 0) : left);
}

/* m561_f1_298C, the end: two or more heroes left = Bowser is sad */
void m561_BowserEnd(u32 s6)
{
    if (bpOn(561) && S32AT(s6, 0) >= 2 && S32AT(m561Data(s6), 48) == 13) {
        S32AT(m561Data(s6), 48) = 14;
    }
}

#ifdef __cplusplus
}
#endif
