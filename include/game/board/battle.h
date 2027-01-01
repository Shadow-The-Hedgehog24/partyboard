#ifndef _BOARD_BATTLE_H
#define _BOARD_BATTLE_H
#include "version.h"

#include "dolphin/types.h"

void BoardBattleExec(s32 player, s32 space);
/* MP1 boards (w01Dll mp1boards.c): back on the board after an MP1 game (flag 1,4); TRUE = handled */
SHARED_SYM extern s32 (*boardMgReturnHook)(s32 player);

/* MP5 boards (w01Dll mp5eng_core.c): lasting MP5 board state (0x400 bytes, the board program is reloaded after a
   minigame) and the capsule scenes' minigames. kind 1 VS, 2 DK, 3 Bowser, 4 duel (rival = the other player). */
void *Mp5KeepWorkGet(void);
s32 Mp5MgRow(s32 type);
void Mp5MgLaunch(s32 kind, s32 player, s32 rival, s32 idx);
s32 Mp5MgTake(s32 player, s16 *result);

#endif
