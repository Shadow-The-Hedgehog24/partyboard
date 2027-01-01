#ifndef _MP5BOARD_MB5GW_H
#define _MP5BOARD_MB5GW_H
/* MP5 port: Mario Party 5's game work names for the ported MP5 board code. The board files use MP4's GWPlayer /
   GWSystem directly (tools/mp5/gwfields.py renames MP5's GwPlayer[n].masuId etc.); this header gives the MP5
   header copies (mp5board/board/) the types and constants they name. */
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/flag.h"

#define GW_PLAYER_MAX 4
#define GW_STAT_LEN 5

/* MP5 GwPlayer fields MP4's PlayerState has no room for (gwfields.py writes Mb5PlayerX(p)->field). Kept by the MP5
   layer (mp5engine.c) for the board's life: they reset when the board program reloads (after a minigame). */
typedef struct {
    s8 saiMode;
    s8 orderNo;
    s8 capsuleUse;
    s8 dispLightF;
    s8 donkeyMasuNum;
    s8 capsuleMasuNum;
    s8 deadF;
    s8 storySkipEventF;
    s16 mgCoinBonus;
    s16 coinTotalMg;
} MB5PLAYERX;
MB5PLAYERX *Mb5PlayerX(s32 playerNo);

/* MP5 GwSystem fields MP4's GWSystem has no room for (gwfields.py: Mb5SystemX()->field), same lifetime */
typedef struct {
    s8 playerMode;
    s8 last;
    s16 bankCoin;
    s16 saiMasuId;
    s16 starTotal;
    u8 mgEvent;
    s16 mgNo;
    s8 masuCapsule[256];
    s16 subGameNo;
    s8 storyDif;
    u32 mbSaveWork[8];
    s8 boardNo;
    s8 last5Effect; /* MP5 values; MP4 runs its own last 5 (GWSystem.last5_effect), this stays 0 = none */
} MB5SYSTEMX;
MB5SYSTEMX *Mb5SystemX(void);
#endif
