/* Mario Party 6's game work (MP6 decomp include/game/gamework.h, same layouts) for the MP6 minigames.
 * Translated MP6 code reads and writes these by offset, so they are MP6's own structs, kept in the REL
 * (lib/mp6gw.c). Mp6GameStart fills them from MP4's GWPlayerCfg/GWPlayer/GWSystem when a game starts (MP6 character
 * numbers, see mp6/mp6char.h); Mp6OvlReturnEx pays the minigame coins (GwPlayer[].mgCoin) back to MP4. MP4's own
 * structs keep their MP4 names (GWPlayerCfg, GWPlayer, GWSystem). */
#ifndef MP6_GW_H
#define MP6_GW_H

#include "dolphin.h"
#include "game/gamework.h"

#define GW_DECA_SCORE_MAX 10
#define GW_RENSHO_MG_MAX 100
#define GW_BOARD_WORK_SIZE 32
#define GW_PLAYER_GRAPH_SIZE 52
#define GW_MGNO_NONE 0xFFFF
#define GW_PLAYER_COM_DIF_MAX 4
#define GW_RECORD_MAX 8
#define GW_BOARD_MAX 11
#define GW_CHARA_MAX 14 /* mp6char.h: players only get 0-10 */
#define GW_MG_TIME_DAY 0
#define GW_MG_TIME_NIGHT 1

typedef struct GwPlayerConf_s {
    s16 charNo; //0x00
    s16 padNo; //0x02
    s16 comDif; //0x04
    s16 grpNo; //0x06
    s16 type; //0x08
} GW_PLAYER_CONF; //size=0x0A

typedef struct GwPlayer_s {
    u16 comDif : 2; //0x00 Bit 7
    u16 comF : 1; //0x00 Bit 5
    u16 charNo : 4; //0x00 Bit 1-4
    u16 autoSize : 2; //0x01 Bit 7 and 0x00 Bit 0
    u16 deadF : 1; //0x01 Bit 6
    u16 diceMode : 6; //0x01 Bits  0-5
    u16 team : 1; //0x02 Bit 7
    u16 skipEventF : 1;  //0x02 Bit 6
    u16 circuitOrder : 2;  //0x02 Bits 4-5
    s8 handicap; //0x03
    s8 padNo; //0x04
    s8 capsule[3]; //0x05-0x07
    u16 statusColor : 3; //0x08 Bits 5-7
    u16 moveF : 1; //0x08 Bit 4
    u16 jumpF : 1; //0x08 Bit 3
    u16 dispLightF : 1; //0x08 Bit 2
    u16 orderNo : 2; //0x08 Bits 0-1
    u16 diceNum : 2; //0x09 Bits 6-7
    u16 rank : 2; //0x09 Bits 4-5
    u16 koopaSuit : 1; //0x09 Bit 3
    u16 teamBackup : 1; //0x09 Bit 2
    s8 moveNum; //0x0A
    s16 masuId; //0x0C
    s16 masuIdPrev; //0x0E
    s16 masuIdNext; //0x10
    s16 capsuleUse; //0x12
    s8 plusMasuNum; //0x14
    s8 minusMasuNum; //0x15
    s8 capsuleMasuNum; //0x16
    s8 hatenaMasuNum; //0x17
    s8 koopaMasuNum;  //0x18
    s8 miracleMasuNum;  //0x19
    s8 kettouMasuNum;  //0x1A
    s8 donkeyMasuNum;  //0x1B
    s16 coin; //0x1C
    s16 coinTotalMg; //0x1E
    s16 coinTotal; //0x20
    s16 coinMax; //0x22
    s16 coinBattle; //0x24
    s16 mgCoin; //0x26
    s16 mgCoinBonus; //0x28
    s32 mgScore; //0x2C
    s16 star; //0x30
    s16 starMax; //0x32
    s16 capsuleUseNum; //0x34
    s16 starGraph[GW_PLAYER_GRAPH_SIZE]; //0x36
    s16 coinGraph[GW_PLAYER_GRAPH_SIZE]; //0x9E
} GW_PLAYER;

typedef struct GwDecaScore_s {
    s8 charNo; //0x00
    u16 mgScore[10]; //0x02
    u16 finalScore; //0x16
} GW_DECA_SCORE; //size=0x18

typedef struct GwSystem_s {
    //Board Game Type
    u8 partyF : 1; //0x00 Bit 7
    u8 tagF : 1; //0x00 Bit 6
    u8 storyComDif; //0x01
    //Board Menu Config
    u16 bonusStarF : 1; //0x02 Bit 7
    u16 mgInstDispF : 1; //0x02 Bit 6
    u16 mgComDispF : 1; //0x02 Bit 5
    u16 mgPack : 3; //0x02 Bits 2-4
    u16 messSpeed : 2; //0x02 Bits 0-1
    u16 saveMode : 2; //0x03 Bits 6-7
    u8 turnNo; //0x04
    u8 turnMax; //0x05
    u8 starFlag; //0x06
    u8 starTotal; //0x07
    u8 starPos : 3; //0x08 Bits 5-7
    u8 boardNo : 5; //0x08 Bits 0-4
    s8 last5Effect; //0x09
    s8 turnPlayerNo; //0x0A
    u8 storyCharBit; //0x0B
    s8 storyChar; //0x0C
    s16 hiddenBlockMasuId; //0x0E
    //Time Values
    u8 nextTime : 1; //0x10 Bit 7
    u8 curTime : 1; //0x10 Bit 6
    u8 timeTurn; //0x11
    u8 timeTurnMax; //0x12
    u32 boardWork[GW_BOARD_WORK_SIZE/4]; //0x14
    u8 comKeyDelay; //0x34
    u8 mgEvent : 4; //0x35 Bits 4-7
    s8 playerMode; //0x36
    u16 mgNo; //0x38
    s16 subGameNo; //0x3A
    u16 bankCoin; //0x3C
    s16 masuCapsule[256]; //0x3E
    u8 flag[8][16]; //0x23E
} GW_SYSTEM; //Size=0x2C0

typedef struct GwCommon_s {
    char magic[4]; //0x00
    u16 unk4;
    //General Options
    u8 languageNo : 3; //0x06 Bits 5-7
    u8 outputMode : 2; //0x06 Bits 3-4
    u8 vibrateF : 1; //0x06 Bit 2
    u8 mic : 2; //0x06 Bits 0-1
    OSTime time; //0x08
    char name[17]; //0x10
    u32 mgUnlock[4]; //0x24
    u32 record[GW_RECORD_MAX]; //0x34
    u16 charPlayNum[GW_BOARD_MAX][GW_CHARA_MAX]; //0x54
    u16 boardPlayNum[GW_BOARD_MAX]; //0x188
    u16 boardMaxStar[GW_BOARD_MAX][GW_CHARA_MAX]; //0x19E
    u16 boardMaxCoin[GW_BOARD_MAX][GW_CHARA_MAX]; //0x2D2
    u8 singleMgWinNum[GW_PLAYER_COM_DIF_MAX]; //0x406
    u8 singleBoardPlayNum[3]; //0x40A
    u64 singleBoardFlag[3]; //0x410
    //General Flags
    u8 saveEnableF : 1; //0x428 Bit 7
    u8 map7Unlock : 1; //0x428 Bit 6
    u8 veryHardUnlock : 1; //0x428 Bit 4
    u8 m562VeryHardUnlock : 1; //0x428 Bit 4
    u8 : 1;
    u8 unkFlag4 : 1; //0x428 Bit 2
    u8 viewOpening : 1; //0x428 Bit 1
    u8 viewEnding : 1; //0x428 Bit 0
    //Pause Config
    u8 partyMgInstDispF : 1; //0x429 Bit 7
    u8 partyMgComDispF : 1; //0x429 Bit 6
    u8 partyMgPack : 3; //0x429 Bits 3-5
    u8 partyMessSpeed : 2; //0x429 Bits 1-2
    u8 partySaveMode : 2; //0x42A Bits 6-7
    u8 storyMgInstDispF : 1; //0x42A Bit 5
    u8 storyMgComDispF : 1; //0x42A Bit 4
    u8 storyMgPack : 3; //0x42A Bits 1-3
    u8 storyMessSpeed : 2; //0x42B Bits 6-7
    u8 storySaveMode : 2; //0x42B Bits 4-5
    //Game Config
    u8 confTurnNum : 7; //0x42C Bits 1-7
    u8 confBonusStar : 1; //0x42C Bit 0
    u8 confTag : 1; //0x42D Bit 7
    u8 confSingleDiff : 2; //0x42D Bits 5-6
    s8 lastBoard; //0x42E
    GW_DECA_SCORE decaScore[GW_DECA_SCORE_MAX]; //0x430
    u16 decaMgRecord[10]; //0x520
    u8 renshoMgRecordNum; //0x534
    u8 renshoMgRecord[GW_RENSHO_MG_MAX]; //0x535
    u16 bankStar; //0x59A
    u16 bankStarAward; //0x59C
    u32 bankFlag[2]; //0x5A0
    u32 miracleBookFlag[2]; //0x5A8
    u32 mikeActRecord[3]; //0x5B0
    u8 unk5BC;
    u32 singlePrizeFlag[2]; //0x5C0
    u8 unk5C8[8];
} GW_COMMON; //size=0x5D0

extern GW_COMMON GwCommon;
extern GW_SYSTEM GwSystem;
extern GW_PLAYER GwPlayer[GW_PLAYER_MAX];
extern GW_PLAYER_CONF GwPlayerConf[GW_PLAYER_MAX];
extern s16 GwMgTime; /* GW_MG_TIME_*: the time of day the game plays at */

#endif
