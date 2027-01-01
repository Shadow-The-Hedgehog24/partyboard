#ifndef _MB5_BOARD_OPENING_H
#define _MB5_BOARD_OPENING_H

#include "mp5board/board/main.h"

void MBOpeningProcExec(void);
void MBOpeningExec(void);

void MBOpeningViewSet(HuVecF *rot, HuVecF *pos, float zoom);
float MBOpeningViewZoomGet(void);
void MBOpeningViewRotGet(HuVecF *rot);
void MBOpeningViewFocusGet(HuVecF *focus);

#endif