#include "version.h"
/* Bowser Mode (QA4): who plays Bowser in an MP5, MP6 or MP7 duel, decided every frame.
 *
 * The three party games decide once, when a duel starts, whether a seat is a player's or a COM's. Bowser's seat
 * (player 1) always starts as a COM's with a port of its own (BowserModeDuelSeat, bowser_work.c), so the game's own
 * COM is set up and ready. From then on the game's "this seat is a COM" value follows the controller: off while one
 * is synced, back to the game's own value the frame it drops, off again when it returns.
 *
 * Included at the end of a duel's mNNN_recomp.c, whose memory it needs (LWZ/STW and so on come from its header).
 * mNNN_DuelTick runs once a frame from the port library's own process (mp5gw.c, mp6gw.c, mp7extra.c). */
#ifndef GAME_BOWSER_DUEL_H
#define GAME_BOWSER_DUEL_H

SHARED_SYM extern void (*bowserDuelTick)(s32 human);

static s32 bowserDuelCom;     /* the COM value the game gave Bowser's seat, 0 = not set up yet */
static s32 bowserDuelWritten; /* what the seat's value was left at */

/* One value of 1, 2 or 4 bytes: 0 = a player, else a COM. A 0 that was not written here is the game's own (it takes
 * the seats over when the duel is decided): left alone. Returns 1 while the value is followed. */
static s32 BowserDuelFlag(u32 addr, s32 size, s32 human)
{
    s32 now = (size == 1) ? (s32)LBZ(addr) : (size == 2) ? (s32)LHA(addr) : (s32)LWZ(addr);
    s32 want;

    if (now != 0) {
        bowserDuelCom = now;
    }
    else if (bowserDuelCom == 0 || bowserDuelWritten != 0) {
        return 0;
    }
    want = human ? 0 : bowserDuelCom;
    if (want != now) {
        if (size == 1) {
            STB(addr, want);
        }
        else if (size == 2) {
            STH(addr, want);
        }
        else {
            STW(addr, want);
        }
    }
    bowserDuelWritten = want;
    return 1;
}

#endif
