#ifndef _BOARD_ERA_RULES_H
#define _BOARD_ERA_RULES_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void BoardSoloDuelCfgSwap(void);
void BoardSoloDuelCfgRestore(void);
void BoardEraSoloDuelQueue(s32 player);
void BoardEraMp5FreeItemGive(s32 player);
s32 BoardEraItemOrGameGuyExec(s32 player);
void BoardEraBooCheck(s32 player, s32 target);
s32 BoardEraMushroomCheck(s32 player);
s32 BoardEraGameGuyBetGet(void);
BOOL BoardEraResumeCheck(void);

#ifdef __cplusplus
}
#endif

#endif
