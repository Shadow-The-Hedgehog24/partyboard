#ifndef _BOARD_MP6HOOK_H
#define _BOARD_MP6HOOK_H
#include "version.h"

/* v17z316: Mario Party 6 board hooks that a ported MP6 board (w01Dll) sets in its create and clears in its
   destroy, as MP6's own board code does (board/branch.c, board/scroll.c, board/capsule.c). NULL = MP4 as is. */
#include "dolphin.h"

/* com.c BoardComJunctionInputGet (MP6 mbBranchComStarHookSet): the space a computer player takes from the
   junction it stands on, or -1 for Mario Party 4's own choice. The hook makes the whole choice (MP6's hook
   has its own random roll), so MP4's random wander roll is skipped when it answers. */
SHARED_SYM extern s16 (*boardComBranchHook)(s32 player, s16 space);

/* view.c map view (MP6 mbMapHookSet): called with 1 when the scrolled view opens, with
   2 when the whole-board view opens (v17z427, the one like MP6's map), and with 0 when either closes */
SHARED_SYM extern void (*boardMapHook)(s32 on);

/* Super Mario Party boards (12-23, game/board/smpboard.h); NULL = MP4 as is */
SHARED_SYM extern s32 (*boardStarPriceHook)(void);        /* star.c: coins for one Star */
SHARED_SYM extern uintptr_t (*boardStarMesHook)(s32 line);      /* star.c: text of line 0-8 (starMesTbl1 + n), 9 = after the Star
                                                  is handed over, 10 = on the way to the first Star; 0 = MP4's own */
SHARED_SYM extern s32 (*boardStarAskHook)(s32 player);    /* star.c: the question in place of MP4's: 0 = sold, else no */
SHARED_SYM extern s32 (*boardStarNextHook)(void);         /* space.c BoardSpaceStarGetNext: the next star slot */
SHARED_SYM extern void (*boardMoveStartHook)(s32 player); /* player.c BoardPlayerTurnMoveExec, before the first step */
SHARED_SYM extern void (*boardLastTurnsHook)(void);       /* main.c: the board's own scene in place of the last five turns' */
SHARED_SYM extern s32 boardBlockPrize;                    /* block.c: the hidden block's coins, below 0 = a Star, 0 = MP4's own draw */
SHARED_SYM extern char *boardBlockText;                   /* block.c: the line about it (with boardBlockPrize) */
SHARED_SYM extern s32 (*boardMusSwapHook)(BOOL stream, s32 no); /* audio.c: a song of the board's own (stream number, 0 = none)
                                                  for sequence or stream no of MP4's */
void BoardBattleStart(void);                   /* battle.c: off to a Battle minigame; the coins are in coins_battle */

/* orbuse.c OrbThrowExec (MP6 mbCapThrowHookSet): called with 1 before an orb is thrown and 0 after */
SHARED_SYM extern void (*orbThrowHook)(s32 on);

#endif
