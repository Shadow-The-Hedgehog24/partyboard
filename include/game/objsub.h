#ifndef _GAME_OBJSUB_H
#define _GAME_OBJSUB_H

#include "dolphin.h"
#include "game/process.h"
#include "game/gamework_data.h"
#include "version.h"

typedef struct mg_info {
    u16 ovl;
    u8 type;
    u8 flag;
    u8 record_idx;
    u32 name_mess;
    u32 data_dir;
    u32 inst_pic[3];
    u32 mg_pic[3];
    u32 inst_mess[4];
} MgInfo;

s32 omMgIndexGet(s16 overlay);
s32 Mp7MgIsMic(s32 idx); /* MP7 port: 1 for an MP7 mic game row (Mic Spaces only, never the roulette) */
s32 Mp7MgIndex(s32 no); /* MP7 port: mgInfoTbl index of MP7 minigame 7NN, or -1 */
s32 Mp7MgUsable(s32 idx); /* MP7 port: 0 for an MP7 row whose REL is not on the disc */
#define MP7MG_FILTER_MP4 0
#define MP7MG_FILTER_MP7 1
#define MP7MG_FILTER_ALL 2
#define MP7MG_FILTER_MP3 3 /* MP3 port: MP3 games only */
#define MP7MG_FILTER_MP1 4 /* MP1 port: MP1 games only */
#define MP7MG_FILTER_MP2 5 /* MP2 port: MP2 games only */
#define MP7MG_FILTER_MP5 6 /* MP5 port: MP5 games only */
#define MP7MG_FILTER_MP6 7 /* MP6 port: MP6 games only */
s32 Mp7MgFilterGet(void); /* MP7 port: minigame filter of the game settings screen */
void Mp7MgFilterSet(s32 filter);
s32 Mp3MgIs(s32 idx); /* MP3 port: 1 for an MP3 row (include/mp3/mp3mg_list.h) */
s32 Mp3MgOvlNo(s32 ovl); /* MP3 port: 3NN of an MP3 minigame overlay, or -1 */
s32 Mp2MgIs(s32 idx); /* MP2 port: 1 for an MP2 row (include/mp2/mp2mg_list.h) */
s32 Mp2MgOvlNo(s32 ovl); /* MP2 port: 2NN of an MP2 minigame overlay, or -1 */
s32 Mp1MgIs(s32 idx); /* MP1 port: 1 for an MP1 row (include/mp1/mp1mg_list.h) */
s32 Mp1MgOvlNo(s32 ovl); /* MP1 port: 1NN of an MP1 minigame overlay, or -1 */
s32 Mp5MgIs(s32 idx); /* MP5 port: 1 for an MP5 row (include/mp5/mp5mg_list.h) */
s32 Mp5MgOvlNo(s32 ovl); /* MP5 port: 5NN of an MP5 minigame overlay, or -1 */
s32 Mp6MgIs(s32 idx); /* MP6 port: 1 for an MP6 row (include/mp6/mp6mg_list.h) */
s32 Mp6MgOvlNo(s32 ovl); /* MP6 port: 6NN of an MP6 minigame overlay, or -1 */
s32 Mp10MgOvlNo(s32 ovl); /* MP10 port: 10NN of an MP10 minigame overlay, or -1 */
s32 MpPortGameOf(s32 idx); /* game number (1, 2, 3, 4, 5, 6, 7) for mgInfoTbl row idx, or 0 */
s32 MpPortHasUsableGame(s32 game); /* TRUE if at least 1 usable game from that era is on disc */
s32 Mp7MgAllowed(s32 idx, s32 type);
s32 Mp7MgOvlNo(s32 ovl); /* MP7 port: 7NN of an MP7 minigame overlay, or -1 */ /* MP7 port: installed and allowed by the filter */
s32 Mp1RulesOn(void); /* board/battle.c: TRUE when playing under MP1 rules */
s32 Mp2RulesOn(void); /* board/battle.c: TRUE when playing under MP2 rules */
s32 Mp3RulesOn(void); /* board/battle.c: TRUE when playing under MP3 rules */
s32 Mp7BattleRoll(void); /* MP7 port (board/battle.c): mgInfoTbl index of an MP7 battle that
                            replaces this turn's minigame, or -1 */
void Mp7DuelResultSet(s32 player); /* MP7 port (board/battle.c): duel winner, -1 = draw */
void Mp7BowserResultSet(u8 *gwPlayer7); /* MP7 port (board/battle.c): a Bowser game's MP7 GwPlayer copy (+0x32 = 10 for a player who beat it) */
void Mp7DkResultSet(u8 *gwPlayer7); /* MP7 port (board/battle.c): a DK game's MP7 GwPlayer copy (+0x32 = bananas, or 10 for a solo win) */
s32 Mp7DuelResultGet(void);
void omGameSysInit(HUPROCESS *objman);
void omVibrate(s16 player_cfg_index, s16 duration, s16 off, s16 on);


SHARED_SYM extern s16 mgTypeCurr;
SHARED_SYM extern s16 mgBattleStar[4];
SHARED_SYM extern s16 mgBattleStarMax;
SHARED_SYM extern u8 lbl_801D3E94;
SHARED_SYM extern u32 mgRecordExtra;
SHARED_SYM extern s32 mgQuitExtraF;
SHARED_SYM extern s32 mgPracticeEnableF;
SHARED_SYM extern s32 mgInstExitEnableF;
SHARED_SYM extern u8 mgBoardHostEnableF;

SHARED_SYM extern s16 mgTicTacToeGrid[3][3];
SHARED_SYM extern u8 mgIndexList[256];
SHARED_SYM extern GameStat mgGameStatBackup;

SHARED_SYM extern MgInfo mgInfoTbl[];

/* records of the MP5, MP6 and MP7 minigames (objsub.c), kept in the save file by saveload.c */
#define MG_RECORD_SAVE_SIZE 0x160
void MgRecordReset(void);
BOOL MgRecordChangedGet(void); /* TRUE: a new record waits for the next save */
void MgRecordSaveWrite(u8 *buf);
void MgRecordSaveRead(const u8 *buf);
u32 Mp5MgRecordGet(s32 recordNo);
void Mp5MgRecordSet(s32 recordNo, u32 value);
u32 Mp6MgRecordGet(s32 recordNo);
void Mp6MgRecordSet(s32 recordNo, u32 value);
u32 Mp7MgRecordGet(s32 recordNo);
void Mp7MgRecordSet(s32 recordNo, u32 value);

#endif
