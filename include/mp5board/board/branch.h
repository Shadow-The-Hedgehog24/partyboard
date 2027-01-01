#ifndef _MB5_BOARD_BRANCH_H
#define _MB5_BOARD_BRANCH_H

#include "mp5board/board/main.h"
#include "mp5board/board/masu.h"

void MBBranchInit(void);
BOOL MBBranchExec(int playerNo, s16 *masuId);
BOOL MBBranchExecDebug(int playerNo, s16 *masuId);
void MBBranchFlagSet(u32 flag);
void MBBranchFlagReset(u32 flag);
void MBBranchFlagInit(void);
u32 MBBranchFlagGet(void);

#endif