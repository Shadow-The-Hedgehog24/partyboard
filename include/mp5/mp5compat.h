/* Mario Party 5 minigame port: include this first in MP5 library and hand-written MP5 game files
 * (src/REL/mp5/). It gives MP5's minigame library under MP5's names (MgActor/MgPlayer, Col*,
 * MgSeq*, MgTimer*, MgScore*, GameMes*, MgScoreWin*), MP5's game work (GwPlayerConf, GwPlayer,
 * GwSystem with MP5 layouts and MP5 character numbers) and MP5's engine names on Mario Party 4.
 * Recompiled game code (m5NN_recomp.c) does not include it: it calls the same functions by name. */
#ifndef MP5_COMPAT_H
#define MP5_COMPAT_H

#include "mp5/mp5base.h"
#include "mp5/mp5gw.h"
#include "mp5/mp5char.h"
#include "mp5/mp5engine.h"
#include "mp5/datanum/charmot.h"
#include "mp5/datanum/mgconst.h"
#include "mp5/datanum/gamemes.h"
#include "mp5/gamemes.h"
#include "mp5/mg/colman.h"
#include "mp5/mg/actman.h"
#include "mp5/mg/timer.h"
#include "mp5/mg/score.h"
#include "mp5/mg/seqman.h"
#include "mp5/mgdata.h"

/* MP5 engine calls with MP5 meanings (camera defaults, motion end, sounds) */
#ifndef MP5_NO_REDIRECT
#define Hu3DCameraCreate Mp5CameraCreate
#define Hu3DMotionEndCheck Mp5MotionEndCheck
#define Hu3DMotionKill Mp5MotionKill
#define Hu3DMotionSet Mp5MotionSet
#define WipeCreate Mp5WipeCreate
#define WipeCheckEnd Mp5WipeCheckEnd
#define WipeCheck Mp5WipeCheck
#define HuAudFXPlay Mp5HuAudFXPlay
#define HuAudFXPlayVol Mp5HuAudFXPlayVol
#define HuAudFXPlayVolPan Mp5HuAudFXPlayVolPan
#define HuAudBGMPlay Mp5HuAudBGMPlay
#define HuAudSeqPlay Mp5HuAudSeqPlay
#define HuAudSStreamPlay Mp5HuAudSStreamPlay
#define HuAudJinglePlay Mp5HuAudJinglePlay
#define HuDataSelHeapReadNum Mp5DataSelHeapReadNum
#define HuDataReadNum Mp5DataReadNum
#define HuDataReadNumHeapShortForce Mp5DataReadNumHeapShortForce
#define HuDataDirClose Mp5DataDirClose
#define HuDataDirReadAsync Mp5DataDirReadAsync
#define HuDataDirReadNumAsync Mp5DataDirReadNumAsync
#define espEntry Mp5EspEntry
#define HuAR_ARAMtoMRAMFileRead Mp5ARAMtoMRAMFileRead
#define HuWinMesSet Mp5WinMesSet
#define HuWinInsertMesSet Mp5WinInsertMesSet
#define HuWinMesMaxSizeBetGet Mp5WinMesMaxSizeBetGet
#define HuPadBtn Mp7PadBtn         /* main.dol pad.c: buttons with MP5/MP7 trigger clicks, CPU buttons */
#define HuPadBtnDown Mp7PadBtnDown
#endif
void *Mp5DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap); /* MP5 numbers, one file read */
void *Mp5DataReadNum(s32 dataNum, s32 memNum);
void *Mp5DataReadNumHeapShortForce(s32 dataNum, s32 memNum, HeapID heap);
void Mp5DataDirClose(s32 dataNum);
s32 Mp5DataDirReadAsync(s32 dataNum);
s32 Mp5DataDirReadNumAsync(s32 dataNum, s32 num);
s16 Mp5EspEntry(unsigned int dataNum, s16 prio, s16 bank);
void Mp5CharBoardIconApply(HU3DMODELID mdlId, s16 charNo);
void *Mp5ARAMtoMRAMFileRead(unsigned int dataNum, u32 memNum, HeapID heap);
void Mp5WinMesSet(HUWINID winId, u32 mess); /* MP5 message numbers (mp5data.c) */
void Mp5WinInsertMesSet(HUWINID winId, u32 mess, s16 insertNo);
void Mp5WinMesMaxSizeBetGet(HuVec2f *maxSize, u32 messStart, u32 messEnd);
void Mp5MesReset(void);
void Mp5CallOnStack(void (*func)(void), void *stackTop);
SHARED_SYM extern u16 Mp7PadBtn[4];
SHARED_SYM extern u16 Mp7PadBtnDown[4];

#endif
