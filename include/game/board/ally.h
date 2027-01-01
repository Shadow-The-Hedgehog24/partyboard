#ifndef _BOARD_ALLY_H
#define _BOARD_ALLY_H

#include "dolphin/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void BoardAllyReset(void);
s32 BoardJamboreeBuddyHas(s32 player);
s32 BoardAllyCountGet(s32 player);
void BoardAllyInit(void);
void BoardAllyRollAdd(s32 player);
void BoardJamboreeBuddySecondStar(s32 player, s32 space);

#ifdef __cplusplus
}
#endif

#endif
