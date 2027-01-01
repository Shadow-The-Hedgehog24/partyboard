#ifndef _MB5_BOARD_MGCALL_H
#define _MB5_BOARD_MGCALL_H

#include "mp5board/board/main.h"

void MBCircuitExec(BOOL turnIntrF);
void MBCircuitReset(void);
void MBCircuitMgEndExec(int playerNo);
BOOL MBCircuitCarMoveExec(int playerNo);
int MBCircuitKettouSaiExec(int playerNo);
void MBCircuitCarInit(void);
int MBCircuitGoalDistGet(void);
BOOL MBCircuitGoalCheck(int playerNo);

#endif