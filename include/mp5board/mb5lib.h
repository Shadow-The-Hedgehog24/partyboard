#ifndef _MP5BOARD_MB5LIB_H
#define _MP5BOARD_MB5LIB_H
/* MP5 port: Mario Party 5 library names MP4 lacks or spells differently (filled in as the boards need them) */
#include "dolphin.h"
#include "version.h"
#include "game/hsfman.h"
#include <stdlib.h>
#include "ext_math.h"
#include "game/hsfex.h"
#ifndef HuSin
#define HuSin(x) sinf((float)(M_PI * (x) / 180.0))
#define HuCos(x) cosf((float)(M_PI * (x) / 180.0))
#define HuTan(x) tanf((float)(M_PI * (x) / 180.0))
#define HuAtan(y, x) ((float)(180.0 * (atan2((y), (x)) / M_PI)))
#endif
#ifndef HuSquare
#define HuSquare(x) ((x) * (x))
#endif
#ifndef HuMag2Point2D
#define HuMag2Point2D(x, y) (HuSquare(x) + HuSquare(y))
#define HuMag2Point3D(x, y, z) (HuSquare(x) + HuSquare(y) + HuSquare(z))
#endif
#ifndef HuMagPoint2D
#define HuMagPoint2D(x, y) sqrtf(HuMag2Point2D((x), (y)))
#define HuMagPoint3D(x, y, z) sqrtf(HuMag2Point3D((x), (y), (z)))
#endif
#ifndef HuMagXZVecF
#define HuMagXZVecF(v) VECMagXZ(v)
#endif
BOOL MBCapsuleStatusFocusCheck(int playerNo);
void MBCircuitCarInit(void);
BOOL MBCircuitCarMoveExec(int playerNo);
BOOL MBCircuitGoalCheck(int playerNo);
void MBCircuitKettouExec(int playerNo);
int MBCircuitKettouSaiExec(int playerNo);
void MBCircuitKupaExec(int playerNo);
void MBMasuEffClear(void);
void MBMgCallDispSet(BOOL killF);
void MBMgCallExec(void);
BOOL MBMotionShapeTimeSet(s16 modelId, float time);

#define CHARNO_NONE -1
/* MP5 charman.h character numbers (Mb5CharNo gives a player's: MP4's characters and the guests mapped) */
#undef CHARNO_MAX
#define CHARNO_MARIO 0
#define CHARNO_LUIGI 1
#define CHARNO_PEACH 2
#define CHARNO_YOSHI 3
#define CHARNO_WARIO 4
#define CHARNO_DAISY 5
#define CHARNO_WALUIGI 6
#define CHARNO_KINOPIO 7
#define CHARNO_TERESA 8
#define CHARNO_MINIKOOPA 9
#define CHARNO_MINIKOOPAR 10
#define CHARNO_MINIKOOPAG 11
#define CHARNO_MINIKOOPAB 12
#define CHARNO_MAX 13
s32 Mb5CharNo(s32 playerNo);
#include "game/object.h"
#include "game/process.h"
typedef HUPROCESS OMOBJMAN;
#define omAddObj(objman, prio, mdlcnt, mtncnt, func) omAddObjEx((objman), (prio), (mdlcnt), (mtncnt), -1, (func))
#include "game/window.h"
#include "game/wipe.h"
#include "mp5board/msm_se.h"
#include "mp5board/msm_grp.h"

/* MP5's board object manager and main process are MP4's */
#define mbObjMan boardObjMan
#define mbMainProcess boardMainProc
SHARED_SYM extern HUPROCESS *boardObjMan;
SHARED_SYM extern HUPROCESS *boardMainProc;

#define MSM_SENO_NONE -1
/* MP5 window.h */
#ifndef HUWIN_INSERTMES_MAX
#define HUWIN_INSERTMES_MAX 16
#endif
#ifndef HUWIN_CHOICE_MAX
#define HUWIN_CHOICE_MAX 16
#endif
typedef s16 HUWINID;
#define HUWIN_SPEAKER_NONE -1
/* MP5 window.h speakers and attributes (MP5 numbers: mp5engine.c maps them for MP4's windows) */
#ifndef HUWIN_ATTR_NONE
#define HUWIN_ATTR_NONE 0
#endif
#ifndef HUWIN_ATTR_OUTLINE
#define HUWIN_ATTR_OUTLINE (1 << 0)
#endif
#ifndef HUWIN_ATTR_KEYWAIT_CLEAR
#define HUWIN_ATTR_KEYWAIT_CLEAR (1 << 1)
#endif
#ifndef HUWIN_ATTR_KEYWAIT_MESS
#define HUWIN_ATTR_KEYWAIT_MESS (1 << 2)
#endif
#ifndef HUWIN_ATTR_DISPOFF
#define HUWIN_ATTR_DISPOFF (1 << 3)
#endif
#ifndef HUWIN_ATTR_NOCANCEL
#define HUWIN_ATTR_NOCANCEL (1 << 4)
#endif
#ifndef HUWIN_ATTR_TEXTDISABLE
#define HUWIN_ATTR_TEXTDISABLE (1 << 5)
#endif
#ifndef HUWIN_ATTR_CHOICEON
#define HUWIN_ATTR_CHOICEON (1 << 6)
#endif
#ifndef HUWIN_ATTR_SETCOLOR
#define HUWIN_ATTR_SETCOLOR (1 << 7)
#endif
#ifndef HUWIN_ATTR_NOCR
#define HUWIN_ATTR_NOCR (1 << 8)
#endif
#ifndef HUWIN_ATTR_WHITESPACE
#define HUWIN_ATTR_WHITESPACE (1 << 9)
#endif
#ifndef HUWIN_ATTR_SKIP_KEYWAIT
#define HUWIN_ATTR_SKIP_KEYWAIT (1 << 10)
#endif
#ifndef HUWIN_ATTR_ALIGN_CENTER
#define HUWIN_ATTR_ALIGN_CENTER (1 << 11)
#endif
#ifndef HUWIN_ATTR_ALIGN_RIGHT
#define HUWIN_ATTR_ALIGN_RIGHT (1 << 12)
#endif
#ifndef HUWIN_ATTR_CHOICE
#define HUWIN_ATTR_CHOICE (1 << 13)
#endif
#ifndef HUWIN_SPEAKER_CHORL
#define HUWIN_SPEAKER_CHORL 0
#endif
#ifndef HUWIN_SPEAKER_NERL
#define HUWIN_SPEAKER_NERL 1
#endif
#ifndef HUWIN_SPEAKER_TERL
#define HUWIN_SPEAKER_TERL 2
#endif
#ifndef HUWIN_SPEAKER_NIRL
#define HUWIN_SPEAKER_NIRL 3
#endif
#ifndef HUWIN_SPEAKER_HARL
#define HUWIN_SPEAKER_HARL 4
#endif
#ifndef HUWIN_SPEAKER_MARL
#define HUWIN_SPEAKER_MARL 5
#endif
#ifndef HUWIN_SPEAKER_DARL
#define HUWIN_SPEAKER_DARL 6
#endif
#ifndef HUWIN_SPEAKER_KOOPA
#define HUWIN_SPEAKER_KOOPA 7
#endif
#ifndef HUWIN_SPEAKER_KURIBO
#define HUWIN_SPEAKER_KURIBO 8
#endif
#ifndef HUWIN_SPEAKER_HEYHO
#define HUWIN_SPEAKER_HEYHO 9
#endif
#ifndef HUWIN_SPEAKER_NOKO2
#define HUWIN_SPEAKER_NOKO2 10
#endif
#ifndef HUWIN_SPEAKER_JUGEM
#define HUWIN_SPEAKER_JUGEM 11
#endif
#ifndef HUWIN_SPEAKER_WAN2
#define HUWIN_SPEAKER_WAN2 12
#endif
#ifndef HUWIN_SPEAKER_UKKI
#define HUWIN_SPEAKER_UKKI 13
#endif
#ifndef HUWIN_SPEAKER_PATA2
#define HUWIN_SPEAKER_PATA2 14
#endif
#ifndef HUWIN_SPEAKER_HANACHAN
#define HUWIN_SPEAKER_HANACHAN 15
#endif
#ifndef HUWIN_SPEAKER_HANACHAN2
#define HUWIN_SPEAKER_HANACHAN2 16
#endif
#ifndef HUWIN_SPEAKER_KAMEKKU
#define HUWIN_SPEAKER_KAMEKKU 17
#endif
#ifndef HUWIN_SPEAKER_KOKAMEKKU
#define HUWIN_SPEAKER_KOKAMEKKU 18
#endif
#ifndef HUWIN_SPEAKER_CHORO
#define HUWIN_SPEAKER_CHORO 19
#endif
#ifndef HUWIN_SPEAKER_CAPMACHINE
#define HUWIN_SPEAKER_CAPMACHINE 20
#endif
#ifndef HUWIN_SPEAKER_PUKU2
#define HUWIN_SPEAKER_PUKU2 21
#endif
#ifndef HUWIN_SPEAKER_BATTAN
#define HUWIN_SPEAKER_BATTAN 22
#endif
#ifndef HUWIN_SPEAKER_DOSSUN
#define HUWIN_SPEAKER_DOSSUN 23
#endif
/* MP5 wipe.h */
#ifndef WIPE_TYPE_CROSSCOPY
#define WIPE_TYPE_CROSSCOPY WIPE_TYPE_CROSS
#endif

/* MP5 sounds (mp5board/msm_se.h ids) play from the MP5 board's own bank (audio.c HuAudMp5FXPlay) */
s32 HuAudMp5FXPlay(s32 mp5Id);
s32 HuAudMp5FXEmiterPlay(s32 mp5Id, Vec *pos);
/* MP5 data numbers (mp5board/datadir_enum.h dirs) -> this game's (mp5engine.c Mb5DataNum): the board's own w0N
   file k -> W6_FILE(k), MP5 board.bin / guide.bin / ... -> data/mp5rt.bin; -1 if there is no copy */
s32 Mb5DataNum(s32 mp5DataNum);
void Mb5SndGrpSetSet(s32 mp5GrpSet);
#ifndef MB5_ENGINE /* mp5engine.c itself calls the MP4 ones */
#define HuAudFXPlay(seId) HuAudMp5FXPlay(seId)
#define HuAudFXEmiterPlay(seId, pos) HuAudMp5FXEmiterPlay((seId), (pos))
#define HuDataReadNum(dataNum, num) HuDataReadNum(Mb5DataNum(dataNum), (num))
#define HuDataSelHeapReadNum(dataNum, num, heap) HuDataSelHeapReadNum(Mb5DataNum(dataNum), (num), (heap))
#define HuDataDirClose(dataNum) Mb5DataDirClose(dataNum)
#define HuAudSndGrpSetSet(grpSet) Mb5SndGrpSetSet(grpSet)
#endif
void Mb5DataDirClose(s32 mp5DataNum);
/* MP5 sprite.h */
#define HuSprAnimDataRead(dataNum) HuSprAnimReadFile(dataNum)
SHARED_SYM extern u32 GlobalCounter;
/* MP5 draw hooks take Mtx *, MP4 passes Mtx: the same pointer */
#define Hu3DHookFuncCreate(func) Hu3DHookFuncCreate((HU3DMODELHOOK)(func))

/* MP5 gamework.h / msm.h / object.h / window.h / wipe.h names MP4 lacks */
#ifndef GW_TYPE_MAN
#define GW_TYPE_MAN 0
#define GW_TYPE_COM 1
#define GW_DIF_EASY 0
#define GW_DIF_NORMAL 1
#define GW_DIF_HARD 2
#define GW_DIF_VERYHARD 3
#endif
#ifndef MSM_STREAMNO_NONE
#define MSM_STREAMNO_NONE -1
#endif
#define OM_STAT_SPRPAUSE 0 /* MP4 sprites have no pause bit */
#define MESSNUM_PTR(ptr) PPC_MES_PTR(ptr)
#define WipeCheckEnd() WipeStatGet()
#define WIPEWORK WipeState
/* MP5 layer: a DK spot (MP5 masuDonkeyTbl), kept on the MASU row when its type changes (MASU flag bit 27, unused by MP5) */
#define MB5_MASU_DONKEYSPOT (1U << 27)
#define WIPE_MODE_DUMMY 0
#define WIPE_MODE_END 3
#define GWPLAYER PlayerState
#define GWPlayerGet(playerNo) (&GWPlayer[playerNo])
/* MP5 hu3d motion extras (mp5engine.c): RESET_LOCK keeps a looping motion's start; timing hook = a sound at the
   model's "NOW" object key */
#define HU3D_ATTR_MOT_RESET_LOCK (1 << 0)
typedef void (*HU3DTIMINGHOOK)(s16 modelId, s16 motId, BOOL lagF);
void Mb5MotionAttrSet(s16 motId, u16 attr);
void Mb5MotionAttrReset(s16 motId, u16 attr);
void Mb5MotionTimingHookSet(s16 modelId, HU3DTIMINGHOOK hook);
#define Hu3DMotionAttrSet(motId, attr) Mb5MotionAttrSet((motId), (attr))
#define Hu3DMotionAttrReset(motId, attr) Mb5MotionAttrReset((motId), (attr))
#define Hu3DMotionTimingHookSet(modelId, hook) Mb5MotionTimingHookSet((modelId), (hook))
/* MP5 gamework.h inlines on MP4's GWSystem / GWPlayer */
#define GWPartyFGet() (GWSystem.party ? TRUE : FALSE)
#define GWTeamFGet() (GWSystem.team ? TRUE : FALSE)
#define GWBonusStarFGet() (GWSystem.bonus_star ? TRUE : FALSE)
#define GWMgComFGet() (GWSystem.show_com_mg ? TRUE : FALSE)
#define GWComKeyDelayGet() ((s32)GWSystem.mess_delay)
#define GWMgCoinGet(playerNo) ((s16)GWPlayer[playerNo].coin_collect) /* MP5 mgCoin = coins picked up in the game */
#define GWMgCoinSet(playerNo, coin) (GWPlayer[playerNo].coin_collect = (coin))
#define GWMgCoinBonusGet(playerNo) (Mb5PlayerX(playerNo)->mgCoinBonus)
#define GWMgCoinBonusSet(playerNo, coin) (Mb5PlayerX(playerNo)->mgCoinBonus = (coin))
#define GWMgCoinBonusAdd(playerNo, value) GWMgCoinBonusSet((playerNo), GWMgCoinBonusGet(playerNo) + (value))
#define GWMgCoinAdd(playerNo, value) GWMgCoinSet((playerNo), GWMgCoinGet(playerNo) + (value))
/* MP5 sprite.h: per-member display on / off */
#define HuSprDispOn(grpId, memberNo) HuSprAttrReset((grpId), (memberNo), HUSPR_ATTR_DISPOFF)
#define HuSprDispOff(grpId, memberNo) HuSprAttrSet((grpId), (memberNo), HUSPR_ATTR_DISPOFF)
/* MP5 object.h / wipe.h names */
#define omDelObj(objMan, obj) omDelObjEx((objMan), (obj))
static inline void WipeWait(void)
{
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}
/* MP5 charman.h voice/sound numbers: per-character index n, played with the player's own MP4 voice set
   (Mb5PlayerFXPlay maps MP5 index -> MP4 0x1xx id; guests keep their voices) */
#define MB5_CHARVOICE 0x4000
#define MB5_CHARSE 0x5000
#define CHARVOICEID(no) (MB5_CHARVOICE + (no))
#define CHARSEID(no) (MB5_CHARSE + (no))
s32 Mb5PlayerFXPlay(s32 playerNo, s32 seId);
/* MP5 hu3d.h: model from an MP5 data number (mapped like MBModelCreate) */
s16 Mb5Hu3DModelCreateData(s32 dataNum);
#define Hu3DModelCreateData(dataNum) Mb5Hu3DModelCreateData(dataNum)
/* MP5 scroll.h (prototype left commented out in the decomp) */
void MBScrollExec(int playerNo);
/* MP5 charman.h / data.h number macros */
#ifndef FILENUM
#define FILENUM(dataNum) ((dataNum) & 0xFFFF)
#endif
#define CHAR_MOTNO(dataNum) FILENUM(dataNum)
#define CHARMOT_DATANUM(dataNum, charName) (DATANUM(DATA_##charName##mot, FILENUM(dataNum)))
#define CHAR_DATANUM(dataNum, charName) (DATANUM(DATA_##charName, FILENUM(dataNum)))
#include "mp5board/mb5flag.h"
#include "mp5board/datanum/charmot.h"
char *HuWinMesPtrGet(u32 messNum); /* MP5 window.c: a message's text (mp5eng_future.c) */

char *Mb5StrCat(char *dst, const char *src); /* MP4's string.h strcat takes 3 args (mp5eng_future.c) */

#endif
