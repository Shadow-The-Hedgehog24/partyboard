#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Bob-ombic Plague (m789), an 8-player game of MP7.
 *
 * A ring of eight: the four heroes, and between them Bowser and three Koopa Kids. The bomb goes round as in
 * Mario Party 7 and takes its holder and both neighbours with it: eight, five, two, one. Kyle's design:
 *  - nobody is safe from a blast, Bowser neither;
 *  - Bowser's player passes the bomb for whichever villain holds it, so he can keep it on a Koopa Kid until it
 *    blows and give him up for two heroes;
 *  - the last side standing wins, all four of it.
 * With no controller synced to the app the computer plays the villains as MP7 does.
 *
 * Read from the recompiled code (m789_recomp.c), s6 = m789_s6:
 *  s6 +4 teams (the game ends when the last two are of one team), +8 who holds the bomb, +76 the round (0 eight, 1
 *   five, 2 two), +80 its step, +88 how many are left, +564 + 4 i the players, work at +92;
 *  player work: +0 number, +8 character, +12 team, +16 port, +20 his button, +60 x y z, +144 place in the ring,
 *   +220 out, +224 computer, +232 / +234 frames a computer has held the bomb / holds it, +240 holds the bomb.
 * Hooks in m789_recomp.c: m789_BowserPlace (2DB4, a player's place in the ring), m789_BowserInput (33C8, a player's
 * frame), m789_BowserLineup / m789_BowserWin (16E8, the winners).
 * The board gives the heroes the seats 0, 2, 4, 6 of Mp7PlayerConf8, the villains the ones after them. */
#include "../m757Dll/bowser_body.h"
#include "mp7/mp7deluxe.h"

#define PLAYER(s6, i) U32AT(U32AT(s6, 564 + (i) * 4), 92)
#define VILLAIN(i) ((i) & 1)

static s32 m789State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m789Com;   /* the computer plays the villains */
static s32 m789Won;   /* the winners: 0 heroes, 1 villains */
static s32 m789LogT;

static s32 m789BowserOn(void)
{
    if (m789State == 0) {
        m789State = BowserModeMp7Take(789) ? 1 : -1;
        m789Com = !BowserModePadSynced();
    }
    return m789State > 0;
}

/* a player's place in the ring: heroes and villains take turns, seat by seat */
s32 m789_BowserPlace(u32 s6, u32 work, s32 place)
{
    s32 no = S32AT(work, 0);

    if (!m789BowserOn()) {
        return place;
    }
    S32AT(s6, 4) = 1;
    S32AT(work, 12) = VILLAIN(no);
    if (VILLAIN(no)) {
        S32AT(work, 224) = 1;
    }
    return no;
}

/* the start of a player's frame */
void m789_BowserInput(u32 s6, u32 work)
{
    s32 no = S32AT(work, 0);
    s32 i, alive = 0, out = 0;
    u32 holder;

    if (!m789BowserOn()) {
        return;
    }
    if (!VILLAIN(no)) {
        S32AT(work, 20) = MgSeqModeGet() == 5 ? (0x4000 | 0x2000 | PAD_BUTTON_A) : 0x4000;
    }
    if (no == 0 && MgSeqModeGet() == 5) {
        if (!m789Com) {
            BowserModePadUpdate();
        }
        for (i = 0; i < 8; i++) {
            if (S32AT(PLAYER(s6, i), 220) == 0) {
                alive |= 1 << i;
            }
            else if (!VILLAIN(i)) {
                out |= 1 << (i >> 1);
            }
        }
        holder = U32AT(s6, 8);
        i = holder ? S32AT(holder, 0) : 15;
        BowserModeLiveInfo(0, i);
        boOut(out);
        BowserModeLiveInfo(1, alive);
        BowserModeLiveInfo(2, S32AT(s6, 76) + 1);
        BowserModeLiveInfo(3, i < 8 && VILLAIN(i) && S32AT(holder, 240) ? 1 : 0);
        if (++m789LogT >= 120) {
            m789LogT = 0;
            OSReport("m789 bowser: round %d step %d holder %d alive %x\n", S32AT(s6, 76), S32AT(s6, 80), i, alive);
        }
    }
    if (VILLAIN(no) && !m789Com && S32AT(work, 240) != 0) {
        /* the computer's way of passing it on, at Bowser's word: held for +234 frames */
        S16AT(work, 232) = 0;
        S16AT(work, 234) = (bowserPadBtnDown & PAD_BUTTON_A) ? 0 : 30000;
    }
}

/* the winners' picture: who is left decides the side, and the whole side is on the podium */
void m789_BowserLineup(u32 s6)
{
    s32 i, k;
    u32 work;

    if (!m789BowserOn()) {
        return;
    }
    m789Won = 1; /* nobody left at all: Bowser's round */
    for (i = 0; i < 8; i++) {
        if (S32AT(PLAYER(s6, i), 220) == 0) {
            m789Won = VILLAIN(i);
            break;
        }
    }
    OSReport("m789 bowser: %s win\n", m789Won ? "the villains" : "the heroes");
    for (i = 0; i < 8; i++) {
        work = PLAYER(s6, i);
        k = i >> 1;
        if (VILLAIN(i) == m789Won) {
            S32AT(work, 220) = 0;
            F32AT(work, 60) = (k * 2 - 3) * 80.0f;
            F32AT(work, 64) = 0.0f;
            F32AT(work, 68) = 0.0f;
        }
        else {
            S32AT(work, 220) = 1;
            F32AT(work, 60) = (k * 2 - 3) * 130.0f;
            F32AT(work, 64) = 60.0f;
            F32AT(work, 68) = -630.0f;
        }
        if (!VILLAIN(i) && !m789Won) {
            Mp7CoinWinAdd(k, 10);
        }
    }
}

/* the winners' names: the heroes, or Bowser alone (0 = not Bowser Mode) */
s32 m789_BowserWin(u32 s6)
{
    extern u16 m789_WinSet(s16 c1, s16 c2, s16 c3, s16 c4);

    if (!m789BowserOn()) {
        return 0;
    }
    if (m789Won) {
        m789_WinSet((s16)S32AT(PLAYER(s6, 1), 8), -1, -1, -1);
    }
    else {
        m789_WinSet((s16)S32AT(PLAYER(s6, 0), 8), (s16)S32AT(PLAYER(s6, 2), 8), (s16)S32AT(PLAYER(s6, 4), 8),
            (s16)S32AT(PLAYER(s6, 6), 8));
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
