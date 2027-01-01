/* Mario Party 6 minigame port: Mario Party 4 engine headers plus what the hand-written part of the MP6
 * minigame library (src/REL/mp6/lib/mp6*.c) shares. The rest of the library (m6_*.c: MP6's own mgtimer, mgscore,
 * seqman, colman, actman, mggamemes, gamemes, mgdata) and the games are MP6's code translated to C by
 * tools/mp6mg; they do not include this header, they call the same functions by name through mp6recomp.h.
 * Everything MP6-only lives in each game's REL; nothing here needs main.dol changes. */
#ifndef MP6_BASE_H
#define MP6_BASE_H

#include "dolphin.h"
#include "version.h"
#include "math.h"
#include "string.h"
#include "stdarg.h"
#include "ext_math.h"
#include "game/humath.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/hsfload.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "mp6/datadir6.h"

#ifndef HuSin
#define HuSin(x) sinf(M_PI * (x) / 180.0)
#define HuCos(x) cosf(M_PI * (x) / 180.0)
#endif
#ifndef FILENUM
#define FILENUM(dataNum) ((dataNum) & 0xFFFF)
#endif
#ifndef HEAP_DATA
#define HEAP_DATA HEAP_HEAP
#endif
#ifndef HU3D_MODELID_NONE
#define HU3D_MODELID_NONE -1
#endif

#define MP6_FLAG_MG_PRACTICE FLAG_ID_MAKE(1, 15) /* MP6's practice flag = MP4's (1, 12), lib/mp6gw.c */

/* lib/mp6gw.c */
void Mp6GameStart(s32 mgNo);           /* m6NN_rt.c, before the game's own setup */
void Mp6OvlReturnEx(s16 level, s16 changeHis);
void Mp6GameSysInit(HUPROCESS *objman);
s32 Mp6FlagCheck(u32 flag);
s32 Mp6GameNoGet(void);
SHARED_SYM extern u32 GlobalCounter;

/* lib/mp6data.c */
u32 Mp6DataNum(u32 dataNum);           /* MP6 data number -> MP4 data number of the same file, -1 none */
void *Mp6DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap);
char *Mp6MesPtrGet(u32 mess);
void Mp6MesReset(void);

/* lib/mp6engine.c */
void Mp6CallOnStack(void (*func)(void), void *stackTop);
HUPROCESS *Mp6PrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra, HUPROCESS *parent);
s32 Mp6MotionEndCheck(HU3DMODELID modelId);
void Mp6EngineReset(void);             /* Mp6GameStart */
void Mp6TimingHookExec(void);          /* every frame, after the game's processes */
void Mp6PadUpdate(void);               /* every frame, before the game's processes */
void Hu3DMotionTimingHookSet(HU3DMODELID modelId, void (*timingHook)(HU3DMODELID, HU3DMOTID, BOOL));

/* lib/mp6snd.c */
int Mp6HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);

#endif
