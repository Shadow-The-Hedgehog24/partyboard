/* Deluxe Cruise: Mario Party 7's 8-player mode in Mario Party 4 (own ticket on the mode select).
 * Main.dol state shared by the Deluxe Cruise menu (dcruisedll) and the twelve MP7 8-player
 * games (src/REL/mp7/m7NNDll, recompiled). Only Deluxe Cruise touches any of this: party,
 * story, minigame mode and the board never read it. */
#ifndef MP7DELUXE_H
#define MP7DELUXE_H

#include "dolphin.h"
#include "version.h"
#include "game/gamework_data.h"

#define MP7DX_PLAYERS 8
#define MP7DX_TEAMS 4

#define MP7DX_MODE_FREE 0 /* Deluxe Free Play */
#define MP7DX_MODE_ICE 1  /* 8-Player Ice Battle */

#define MP7DX_FORMAT_ROYALE 0   /* every player for themselves, Battle Royale games */
#define MP7DX_FORMAT_TEAM 1     /* 4 teams, Team Battle games */
#define MP7DX_FORMAT_COMBINED 2 /* 4 teams, individual and team games take turns */

typedef struct {
    u8 active;     /* Deluxe Cruise is running (menu or one of its games) */
    u8 mode;       /* MP7DX_MODE_* */
    u8 format;     /* MP7DX_FORMAT_* (Ice Battle) */
    u8 winsNeeded; /* 3 or 5 */
    u8 gameDone;   /* the last game ended and filled won[] */
    u8 round;      /* Ice Battle: games played so far */
    u8 setupDone;  /* teams and characters are set */
    u8 unk07;
    s16 game;      /* last game, list index (0-11) */
    s16 cursor;    /* Free Play cursor */
    u8 won[MP7DX_PLAYERS];  /* 1 = won the last game */
    u8 wins[MP7DX_PLAYERS]; /* Ice Battle wins per player (Battle Royale) */
    u8 teamWins[MP7DX_TEAMS]; /* Ice Battle wins per team (Team, Combined) */
    u8 played[12];  /* Ice Battle: played already (no repeats until all are used) */
} MP7DELUXEWORK;

/* MP7's GwPlayerConf[8]: same 10-byte layout as MP4's PlayerConfig (character, pad_idx, diff,
 * group, iscom). Player 2n and 2n+1 share controller n (group n): the lower one plays with
 * L + Control Stick, the higher one with R + C Stick (the games decide this themselves). */
SHARED_SYM extern PlayerConfig Mp7PlayerConf8[MP7DX_PLAYERS];
SHARED_SYM extern MP7DELUXEWORK Mp7DeluxeWork;

void Mp7DeluxeGameStart(void);                  /* a game starts: clears won[] */
void Mp7DeluxeWinRecord(s16 *charNo, s32 num);  /* winners by character number */
s32 Mp7DeluxeOvlNo(s32 ovl);                     /* 7NN of an 8-player game overlay, or -1 */
void Mp7DeluxeGameEnd(void);                    /* a game ends (before omOvlReturnEx) */

#endif
