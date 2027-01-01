#ifndef _MB5_BOARD_MGCALL_H
#define _MB5_BOARD_MGCALL_H

#include "mp5board/board/main.h"

void MBMgCallInit(void);
void MBMgCallExec(void);
void MBMgCallDispSet(BOOL killF);

void MBMgCallKettouExec(void);
void MBMgCallDonkeyExec(void);
void MBMgCallKupaExec(void);
void MBMgCallVsExec(void);

void MBMgCallDataClose(void);
void MBMgCallTutorialExec(void);

#endif