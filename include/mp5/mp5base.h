/* Mario Party 5 minigame port: Mario Party 4 engine headers plus the MP5 names and types the MP5
 * minigame library (src/REL/mp5/lib, MP5 decomp src/game/mg/ and src/game/gamemes.c) needs.
 * Everything MP5-only lives in the REL; nothing here needs main.dol changes.
 * Game code includes mp5/mp5compat.h, which includes this. */
#ifndef MP5_BASE_H
#define MP5_BASE_H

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
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "mp5/datadir5.h"
#include "mp5/messdir5.h"

/* ---- MP5 math helpers (MP5 humath.h; MP4 has some of them commented out) ---- */
#ifndef HuSetVecF
#define HuSetVecF(vec, _x, _y, _z) \
    do { (vec)->x = (_x); (vec)->y = (_y); (vec)->z = (_z); } while (0)
#endif
#ifndef HuSubVecF
#define HuSubVecF(dst, src1, src2) VECSubtract(src1, src2, dst)
#endif
#ifndef HuAddVecF
#define HuAddVecF(dst, src1, src2) VECAdd(src1, src2, dst)
#endif
#ifndef HuSin
#define HuSin(x) sinf(M_PI * (x) / 180.0)
#define HuCos(x) cosf(M_PI * (x) / 180.0)
#define HuTan(x) tanf(M_PI * (x) / 180.0)
#define HuAtan(y, x) (180.0 * (atan2((y), (x)) / M_PI))
#endif
#ifndef HuSquare
#define HuSquare(x) ((x) * (x))
#endif
#ifndef HuMag2Point2D
#define HuMag2Point2D(x, y) (HuSquare(x) + HuSquare(y))
#define HuMag2Point3D(x, y, z) (HuSquare(x) + HuSquare(y) + HuSquare(z))
#endif
#ifndef HuMagPoint2D
#define HuMagPoint2D(x, y) sqrtf(HuMag2Point2D(x, y))
#define HuMagPoint3D(x, y, z) sqrtf(HuMag2Point3D(x, y, z))
#endif
#ifndef MTXMultVec
#define MTXMultVec PSMTXMultVec
#endif
#ifndef FILENUM
#define FILENUM(dataNum) ((dataNum) & 0xFFFF)
#endif
#ifndef DATADIR_GET
#define DATADIR_GET(dataNum) ((u32)(dataNum) >> 16)
#endif

/* ---- MP5 engine names on MP4 ---- */
#ifndef CHARNO_NONE
#define CHARNO_NONE -1
#endif
void Mp5OvlReturn(s16 level);          /* lib/mp5gw.c: MP5 coins to MP4, then omOvlReturnEx */
void Mp5OvlReturnEx(s16 level, s16 changeHis);
void Mp5GameSysInit(HUPROCESS *objman);
void Mp5GameStart(s32 mgNo);
#ifndef MP5_NO_REDIRECT
#define omOvlReturn(level) Mp5OvlReturn(level)
#define omOvlReturnEx Mp5OvlReturnEx
#define omGameSysInit Mp5GameSysInit
#endif
#ifndef omAddObj
#define omAddObj(objman, prio, mdlcnt, mtncnt, func) omAddObjEx((objman), (prio), (mdlcnt), (mtncnt), -1, (func))
#endif
#ifndef omDelObj
#define omDelObj omDelObjEx
#endif
#define HuSprDispOn(gid, mid) HuSprAttrReset((gid), (mid), HUSPR_ATTR_DISPOFF)
#define HuSprDispOff(gid, mid) HuSprAttrSet((gid), (mid), HUSPR_ATTR_DISPOFF)
typedef HUPROCESS OMOBJMAN;
#ifndef HEAP_DATA
#define HEAP_DATA HEAP_HEAP
#endif
/* MP5 flag numbers (MP5 flag.h). MP5 code checks them through Mp5FlagCheck/Set/Clear (lib/mp5gw.c):
 * practice = MP4's practice flag (1, 12), every other MP5 flag is MP5-only state kept in the REL */
#define FLAG_MGINST_ON FLAG_ID_MAKE(0, 11)
#define FLAG_BOARD_TUTORIAL FLAG_ID_MAKE(1, 14)
#define FLAG_MG_PRACTICE FLAG_ID_MAKE(1, 15)
#define FLAG_MG_CIRCUIT FLAG_ID_MAKE(1, 16)
#define FLAG_INST_MGMODE FLAG_ID_MAKE(3, 1)
#define FLAG_INST_DECA FLAG_ID_MAKE(3, 2)
#define FLAG_INST_NOHISCHG FLAG_ID_MAKE(3, 3)
#define FLAG_MG_PAUSE_OFF_MP5 FLAG_ID_MAKE(1, 11)
s32 Mp5FlagCheck(u32 flag);
void Mp5FlagSet(u32 flag);
void Mp5FlagClear(u32 flag);
#ifndef MP5_NO_REDIRECT
#define _CheckFlag Mp5FlagCheck
#define _SetFlag Mp5FlagSet
#define _ClearFlag Mp5FlagClear
#endif
SHARED_SYM extern u32 GlobalCounter;

/* ---- MP5 process / window / wipe names ---- */
#define HU_PRC_STAT_PAUSE 0x1
#define HU_PRC_STAT_UPAUSE 0x2
#define HU_PRC_STAT_PAUSE_ON PROCESS_STAT_PAUSE_EN
#define HU_PRC_STAT_UPAUSE_ON PROCESS_STAT_UPAUSE_EN
#ifndef HUWIN_NONE
#define HUWIN_NONE -1
#endif
/* MP5 wipe types; Mp5WipeCreate (lib/mp5engine.c) plays them with MP4's fades */
#define MP5_WIPE_TYPE_MASK 0x7F
#define WIPE_TYPE_FBKEEP 0x80
#define WIPE_TYPE_CROSSCOPY (WIPE_TYPE_CROSS | WIPE_TYPE_FBKEEP)
#define WIPE_TYPE_DISSOLVEIN 2
#define WIPE_TYPE_DISSOLVEOUT 3
#define WIPE_TYPE_DISSOLVEINBLUR (WIPE_TYPE_DISSOLVEIN | WIPE_TYPE_FBKEEP)
#define WIPE_TYPE_DISSOLVEOUTBLUR (WIPE_TYPE_DISSOLVEIN | WIPE_TYPE_FBKEEP)
#define WIPE_TYPE_VIEWSHIFT 4
#define WIPE_TYPE_PREVTYPE 5
#define WIPE_TYPE_WHITEFADE 6
#define WIPE_TYPE_STAR 7
#define WIPE_TYPE_WAVE 8
#define WIPE_TYPE_KOOPA 9
#define WIPE_MODE_DUMMY 0
#define WIPE_MODE_END 3
void Mp5WipeCreate(s16 mode, s16 type, s16 maxTime);
#ifndef MP5_NO_REDIRECT
#define WipeCreate Mp5WipeCreate
#endif

/* ---- MP5 overlays the library asks about that the port does not have ---- */
#define DLL_sd00dll (-2)
#define DLL_m433dll_mp5 (-3)
s16 HuSysVWaitGet(s16 prev); /* MP5 main.c: frames per game frame (MP4 runs at 1) */
#define HuSprAnimDataRead(dataNum) HuSprAnimRead(HuDataSelHeapReadNum((dataNum), HU_MEMNUM_OVL, HEAP_MODEL))

#include "mp5/msm_se5.h"
#include "mp5/msm_stream5.h"

/* MP5 data numbers (mp5/datadir5.h) -> MP4 data numbers: the game's own m5NN folder, other ported
 * MP5 games, the shared MP5 archives (mgconst, gamemes, effect, instpic, mgshare) and the MP5
 * character folders (their models are the player's MP4 character). MP4 numbers pass unchanged.
 * lib/mp5data.c. Never hand an MP5 data number to MP4 unmapped: it loads an unrelated file. */
u32 Mp5DataNum(u32 dataNum);


/* ---- MP5 window names (MP4 window.c has the same attribute bits) ---- */
#define HUWIN_SPEAKER_NONE -1
#define HUWIN_ATTR_ALIGN_CENTER 0x800
#ifndef MSM_SE_NONE
#define MSM_SE_NONE -1
#endif
/* MP5 message (dir << 16 | number) -> its text out of data/mp5mes.bin (DATADIR_MP5MES, file = MP5
 * messdata_eng.bin dir, MP5's four-space line starts already dropped by tools/mp5mg/make_m5data.py).
 * The text stays loaded until the game ends, so a window may keep the pointer. lib/mp5mes.c */
char *Mp5MesPtrGet(u32 mess);
#define HuWinMesPtrGet(mess) Mp5MesPtrGet(mess)

#endif
