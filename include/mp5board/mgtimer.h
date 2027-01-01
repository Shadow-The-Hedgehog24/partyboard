#ifndef _MP5BOARD_MGTIMER_H
#define _MP5BOARD_MGTIMER_H
/* MP5 port: MP5 game/mg/timer.h (the countdown a board event shows), on MP4's own minigame timer (MGSeq timer):
   mp5eng_future.c. Only what the MP5 boards call. */
#include "dolphin.h"
#include "game/process.h"

#define MGTIMER_MODE_OFF 0
#define MGTIMER_MODE_ON 1
#define MGTIMER_TYPE_NORMAL 0
#define MGTIMER_TYPE_RECORD 1
#define MGTIMER_TYPE_SCORE 2
#define MGTIMER_TYPE_WIDESCORE 3
#define MGTIMER_OFFTYPE_NORMAL 0
#define MGTIMER_OFFTYPE_FADEOUT 1
#define MGTIMER_OFFTYPE_FLASH 2

typedef struct MgTimer_s {
    s32 mode;
    s32 type;
    s32 offType;
    s32 maxTime;
    s32 endTime;
    s32 speed;
    s32 time;
    s16 seqId;
    s16 shownSec;
    float posX;
    float posY;
    HUPROCESS *proc;
} MGTIMER;

MGTIMER *MgTimerCreate(int type);
void MgTimerKill(MGTIMER *timer);
int MgTimerModeGet(MGTIMER *timer);
void MgTimerParamSet(MGTIMER *timer, int maxTime, int endTime, int recordTime);
int MgTimerValueGet(MGTIMER *timer);
void MgTimerPosSet(MGTIMER *timer, float posX, float posY);
void MgTimerModeOnSet(MGTIMER *timer, int offType);
void MgTimerModeOffSet(MGTIMER *timer);
BOOL MgTimerDoneCheck(MGTIMER *timer);
#endif
