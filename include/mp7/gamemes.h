/* MP7 port (SHARED): MP7's GMes banner API (START / FINISH / WINNER / DRAW / RECORD and the
 * countdown timer) drawn with Mario Party 4's own MGSeq art, so ported games look like MP4.
 * mesNo numbering is MP7's GMesTbl (checked in Kyle's main.dol). */
#ifndef MP7_GAMEMES_H
#define MP7_GAMEMES_H

#include "mp7/mp7base.h"
#include <stdarg.h>

typedef s16 GAMEMESID;

#define GAMEMES_ID_NONE -1
#define GAMEMES_MAX 8

#define GAMEMES_MES_NULL 0
#define GAMEMES_MES_TIMER 1
#define GAMEMES_MES_MG 2
#define GAMEMES_MES_MG_2VS2 3
#define GAMEMES_MES_MG_WINNER 4
#define GAMEMES_MES_MG_1VS3 5
#define GAMEMES_MES_MG_BATTLE 6
#define GAMEMES_MES_MG_4P 7
#define GAMEMES_MES_MG_KUPA 8
#define GAMEMES_MES_MG_LAST 9
#define GAMEMES_MES_MG_KETTOU 10
#define GAMEMES_MES_MG_SD 11
#define GAMEMES_MES_MG_DONKEY 12
#define GAMEMES_MES_MG_DRAW 13
#define GAMEMES_MES_MG_RECORD 14

#define GAMEMES_STAT_NONE 0
#define GAMEMES_STAT_EXIST (1 << 0)
#define GAMEMES_STAT_TIMEEND (1 << 2)
#define GAMEMES_STAT_KILL (1 << 3)
#define GAMEMES_STAT_FXPLAY (1 << 4)

#define GAMEMES_DISP_NONE 0
#define GAMEMES_DISP_UPDATE 1
#define GAMEMES_DISP_SET 2
#define GAMEMES_DISP_HIDE 3

#define GAMEMES_MG_TYPE_START 0
#define GAMEMES_MG_TYPE_FINISH 1
#define GAMEMES_MG_TYPE_DRAW 2
#define GAMEMES_MG_TYPE_WIN 3
#define GAMEMES_MG_TYPE_LOSE 4
#define GAMEMES_MG_TYPE_CHAMPION 5

#define GAMEMES_MG_WINNER_NONE -1

#define GMesTimerCreate(time) GMesCreate(GAMEMES_MES_TIMER, (int)(time), -1, -1)
#define GMesTimerPosCreate(time, x, y) GMesCreate(GAMEMES_MES_TIMER, (int)(time), (int)(x), (int)(y))
#define GMesTimerValueSet(id, value) GMesDispSet(id, GAMEMES_DISP_UPDATE, (int)(value))
#define GMesTimerEnd(id) GMesDispSet(id, GAMEMES_DISP_SET, -1)
#define GMesMgStartCreate() GMesCreate(GAMEMES_MES_MG, GAMEMES_MG_TYPE_START)
#define GMesMgFinishCreate() GMesCreate(GAMEMES_MES_MG, GAMEMES_MG_TYPE_FINISH)
#define GMesMgDrawCreate() GMesCreate(GAMEMES_MES_MG, GAMEMES_MG_TYPE_DRAW)
#define GMesFXPlayCheck(id) (GMesStatGet(id) & GAMEMES_STAT_FXPLAY)
#define GMesMgStartTypeCreate(type) GMesCreate(type, GAMEMES_MG_TYPE_START)
#define GMesMgFinishTypeCreate(type) GMesCreate(type, GAMEMES_MG_TYPE_FINISH)
#define GMesMgWinnerCreate(c1, c2, c3, c4) GMesCreate(GAMEMES_MES_MG_WINNER, GAMEMES_MG_TYPE_WIN, c1, c2, c3, c4)
#define GMesMgWinnerDrawCreate() GMesCreate(GAMEMES_MES_MG_WINNER, GAMEMES_MG_TYPE_DRAW)
#define GMesRecordCreate(val) GMesCreate(GAMEMES_MES_MG_RECORD, val)

/* MP5 spellings used by the ported seqman/timer */
#define GameMesCreate GMesCreate
#define GameMesStatGet GMesStatGet
#define GameMesPosSet GMesPosSet
#define GameMesDispSet GMesDispSet
#define GameMesKill GMesKill
#define GameMesTimerCreate GMesTimerCreate
#define GameMesTimerValueSet GMesTimerValueSet
#define GameMesTimerEnd GMesTimerEnd
#define GameMesMgStartCreate GMesMgStartCreate
#define GameMesMgFinishCreate GMesMgFinishCreate
#define GameMesMgDrawCreate GMesMgDrawCreate
#define GameMesMgWinnerCreate GMesMgWinnerCreate
#define GameMesRecordCreate GMesRecordCreate

GAMEMESID GMesCreate(s16 mesNo, ...);
u8 GMesStatGet(GAMEMESID id);
void GMesPosSet(GAMEMESID id, float posX, float posY);
void GMesDispSet(GAMEMESID id, s16 mode, s16 value);
void GMesKill(GAMEMESID id);
void GMesClose(void);
BOOL GMesKillCheck(void);
void GMesPauseEnable(BOOL enable);

/* MP7 MgScoreBox (MP5 MgScoreWin): a dark translucent box behind a score */
HUSPRGRPID MgScoreBoxCreate(s16 sizeX, s16 sizeY);
HUSPRGRPID MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo); /* MP7 order */
HUSPRGRPID MgScoreBoxCreateRound(s16 sizeX, s16 sizeY, s16 round);
HUSPRGRPID MgScoreBoxCreateCharMulti(s16 sizeX, s16 sizeY, s16 num, u8 *charNo);
void MgScoreBoxCharColorSet(HUSPRGRPID gid, s16 team);
void MgScoreBoxKill(HUSPRGRPID gid);
void MgScoreBoxColorSet(HUSPRGRPID gid, u8 r, u8 g, u8 b);
void MgScoreBoxTPLvlSet(HUSPRGRPID gid, float tpLvl);
void MgScoreBoxPosSet(HUSPRGRPID gid, float posX, float posY);
void MgScoreBoxDispSet(HUSPRGRPID gid, BOOL disp);
#define MgScoreWinCreate MgScoreBoxCreate
#define MgScoreWinColorSet MgScoreBoxColorSet
#define MgScoreWinTPLvlSet MgScoreBoxTPLvlSet
#define MgScoreWinPosSet MgScoreBoxPosSet
#define MgScoreWinDispSet MgScoreBoxDispSet

#endif
