/* Mario Party 3's Duel Mode in Mario Party 4 (Kyle 12-20: "if the game guy boards are a separate mode in mp3
 * maybe we can add a new card to the main screen like the 8 player mode?"). Its own ticket on the mode select
 * (modeseldll), its own program (dll/mp3dueldll.rel, src/REL/mp3/duelDll) and data (data/mp3duel.bin).
 *
 * This is the part that lives in main.dol: the duel's whole state, so the duel program can leave for a
 * minigame (instdll -> the game -> resultdll -> back) and come back where it was. Only Duel Mode reads it.
 * Names follow Mario Party 3's own (GW_PLAYER of the duel: star = heart pieces, partners front/back, the chain
 * position clink/cidx, next nlink/nidx, the one after nnlink/nnidx, back blink/bidx, rev). */
#ifndef MP3DUEL_H
#define MP3DUEL_H

#include "dolphin.h"
#include "version.h"

#define MP3DUEL_BOARDS 6
#define MP3DUEL_OWN_MAX 19   /* MP3 GwSystem keeps at most 19 owned Basic Spaces (func_800EA788) */
#define MP3DUEL_PARTNERS 12  /* Koopa .. Baby Bowser (PartnersBaseStats) */
#define MP3DUEL_HEARTS 5     /* heart pieces at the start (mbTurnOnF debug sets 5) */

#define MP3DUEL_PHASE_NONE 0     /* no duel */
#define MP3DUEL_PHASE_SETUP 1    /* setup menu */
#define MP3DUEL_PHASE_OPENING 2  /* board loaded, opening not played yet */
#define MP3DUEL_PHASE_TURN 3     /* playing turns */
#define MP3DUEL_PHASE_MG 4       /* away for a minigame: come back to MP3DUELWORK.mgKind */
#define MP3DUEL_PHASE_END 5      /* game over: results */

#define MP3DUEL_MG_SPACE 0   /* Mini-Game Space: the winner gets 10 coins */
#define MP3DUEL_MG_BONUS 1   /* Belltop bonus Mini-Game: the winner gets mgCoins */
#define MP3DUEL_MG_BATTLE 2  /* (unused) */

/* landing counts for the results (MP3 duelresult 2804-2809) */
#define MP3DUEL_LAND_BASIC 0
#define MP3DUEL_LAND_HAPPEN 1
#define MP3DUEL_LAND_MG 2
#define MP3DUEL_LAND_POWER 3
#define MP3DUEL_LAND_GAMEGUY 4
#define MP3DUEL_LAND_BACK 5
#define MP3DUEL_LAND_NUM 6

typedef struct {
    s8 id[2];      /* 0 front, 1 back: partner 0-11, -1 none (frontID / backID) */
    s8 hp[2];
    s8 power[2];
    s8 cost[2];
    s8 up[2];      /* poweredUp: 1 normal, 2 powered up (frontPoweredUp / backPoweredUp) */
} MP3DUELPARTNERS;

typedef struct {
    s16 character;  /* MP4 character number (GWPlayerCfg) */
    s8 com;
    s8 diff;        /* COM skill 0-3 */
    s8 pad;         /* controller */
    s8 mp3chr;      /* MP3 character order (owned space icon 11 + mp3chr) */
    s8 star;        /* heart pieces (stamina) */
    s8 rev;         /* bit 0 walking backward, 2 turned, 4 facing back (MP3 rev; the Back Space sets 7) */
    s16 coin;
    s16 gameCoin;   /* Game Guy bet */
    s16 bonusCoin;  /* Game Guy multiplier */
    s8 clink, cidx;   /* where the player stands: chain, index */
    s8 nlink, nidx;   /* the next space */
    s8 nnlink, nnidx; /* the one after (-1: chain order) */
    s8 blink, bidx;   /* the space the player came from */
    s8 turnFlag;      /* MP3 GwPlayer.turn: player has had a turn */
    s8 roulette;      /* partner roulettes so far (MP3 GwSystem.unk5B: every third is the Lucky Roulette) */
    MP3DUELPARTNERS p;
    s16 mgCoin;       /* coins won in Mini-Games (2802) */
    s16 maxCoin;      /* most coins held at once (2803) */
    s16 land[MP3DUEL_LAND_NUM];
} MP3DUELPLAYER;

typedef struct {
    s8 phase;        /* MP3DUEL_PHASE_* */
    s8 board;        /* 0 Gate Guy, 1 Arrowhead, 2 Pipesqueak, 3 Blowhard, 4 Mr. Mover, 5 Backtrack */
    s8 lite;         /* 1: Lite Mode, 20 turns; 0: Full Mode, no limit */
    s8 easy;         /* Mini-Games: 0 ALL, 1 EASY */
    s8 turn;         /* current turn (1..) */
    s8 maxTurn;      /* 20 or -1 */
    s8 cur;          /* whose turn: 0 (blue corner, first) or 1 */
    s8 mgKind;       /* MP3DUEL_MG_* while away for a minigame */
    s16 mgIdx;       /* mgInfoTbl row of the minigame being played */
    s16 mgCoins;     /* what the bonus Mini-Game pays */
    s8 mgWinner;     /* 0/1, -1 draw: set when the minigame ends */
    s8 resume;       /* where the turn goes on after the minigame (duelDll main.c DUEL_RESUME_*) */
    s8 walkLeft;     /* steps left when the Belltop's game interrupted the walk */
    s8 rouletteNo;   /* partner roulettes so far (Lucky Roulette every third) */
    s16 bell;        /* Belltop counter (MP3 GwSystem.bank_coins, 5 -> 0) */
    s16 halfWord[10];/* MP3 GwSystem.boardData.halfWordBytes: CPU trees read these (board state / landing counts) */
    s8 ownSpace[MP3DUEL_OWN_MAX]; /* owned Basic Spaces (MP3 GwSystem.unk17): space index */
    s8 ownBy[MP3DUEL_OWN_MAX];    /* owner + 1, 0 = free slot (MP3 GwSystem.unk2A) */
    u8 flag[16];     /* MP3 board flags (GWBoardFlagSet): 0x11 Piranha die, 0x12/0x13 combo, board's own */
    s8 boardVar[32]; /* the board's own state (gates open, arrows, conveyor directions...) */
    MP3DUELPLAYER player[2];
} MP3DUELWORK;

SHARED_SYM extern MP3DUELWORK Mp3DuelWork;

/* mgInfoTbl row for a Mini-Game Space (Kyle 12-20: MP3's duel games plus the MP4 / MP7 duel games the
   Minigames setting allows), -1 if none is installed. easy: MP3's EASY setting (MP3 games only easy ones;
   every MP4 / MP7 game counts). */
s32 Mp3DuelMgPick(BOOL easy);
/* after a minigame: 0 / 1 = the duelist who won, -1 = draw (MP3 / MP7 games report Mp7DuelResultSet,
   MP4's Story duels coin_win 10) */
s32 Mp3DuelMgWinnerGet(s32 mgIdx);

#endif
