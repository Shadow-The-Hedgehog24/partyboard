#ifndef _MB5_BOARD_COM_H
#define _MB5_BOARD_COM_H

#include "mp5board/mb5gw.h"

void MBComChoiceSetLeft(void);
void MBComChoiceSetRight(void);
void MBComChoiceSetUp(void);
void MBComChoiceSetDown(void);
int MBComMasuPathNoGet(int playerNo, int linkNum, s16 *linkTbl);

#endif