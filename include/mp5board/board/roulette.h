#ifndef _MB5_BOARD_ROULETTE_H
#define _MB5_BOARD_ROULETTE_H

#include "mp5board/board/main.h"

BOOL MBRouletteCreate(int playerNo, int maxPlayer);
BOOL MBRouletteKaneCreate(int playerNo);
BOOL MBRouletteCheck(void);
void MBRouletteWait(void);
int MBRouletteResultGet(void);
void MBRouletteMaxSpeedSet(float speed);
void MBRouletteComValueSet(s16 value);

#endif