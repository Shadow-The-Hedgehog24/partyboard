/* MP3 port: the MP3 engine pieces behind include/mp3/mp3game.h (GwPlayer, MP3 data numbers, model
 * attributes, the minigame player library's globals, the overlay end). */
#include "mp3/mp3game.h"
#undef Hu3DModelLink

Mp3GwPlayer GwPlayer[4];
omObjData *D_800EC598_minigame[4];
s16 D_800EC280_minigame;
s16 D_800EC1B8_minigame;
s16 D_800EBE28_minigame;
char D_800D5218_main[256];
u8 D_800CD280_main;
s32 D_800A178C_main[32][6]; /* MP3 character table (dirs): only passed on, MP4 characters go up to the guests */

static s32 mp3GameKind;
static s32 mp3GameEnded;
static s32 mp3GameDir;
static const s32 *mp3GameNums;
static s32 mp3GameNumCnt;

void Mp3GameSetup(s32 kind, s32 dataDir, const s32 *mp3Nums, s32 n)
{
    s32 i;

    Mp3GameStart();
    mp3GameEnded = FALSE;
    mp3GameKind = kind;
    mp3GameDir = dataDir;
    mp3GameNums = mp3Nums;
    mp3GameNumCnt = n;
    for (i = 0; i < 4; i++) {
        D_800EC598_minigame[i] = NULL;
        GwPlayer[i].group = GWPlayerCfg[i].group;
        GwPlayer[i].chr = GWPlayerCfg[i].character;
        GwPlayer[i].pad = GWPlayerCfg[i].pad_idx;
        GwPlayer[i].stat = GWPlayerCfg[i].iscom ? PLAYER_IS_CPU : 0;
        GwPlayer[i].cpu_difficulty = GWPlayerCfg[i].diff;
        GwPlayer[i].bonusCoin = 0;
        GwPlayer[i].coin = GWPlayer[i].coins;
    }
    D_800EC280_minigame = D_800EC1B8_minigame = D_800EBE28_minigame = 0;
}

s32 Mp3ModelDataNum(s32 mp3Num)
{
    s32 i;

    for (i = 0; i < mp3GameNumCnt; i++) {
        if (mp3GameNums[i] == mp3Num) {
            return DATA_MAKE_NUM(mp3GameDir, i);
        }
    }
    OSReport("mp3: no MP4 file for MP3 data %x\n", mp3Num);
    return DATA_MAKE_NUM(mp3GameDir, 0);
}

s16 Mp3ModelLoad(s32 mp3Num)
{
    return Mp3ModelCreate(Mp3ModelDataNum(mp3Num));
}

s16 Mp3ModelLink(s16 mdlId)
{
    s16 link = Hu3DModelLink(mdlId);

    Mp3ModelLightSet(link);
    return link;
}

/* MP3 func_8001C258(model, mask, value): bit 4 of the attribute word hides the model */
void Mp3ModelAttrSet(s16 mdlId, s32 mask, s32 val)
{
    if (mdlId < 0 || !(mask & 4)) {
        return;
    }
    Mp3ModelDispSet(mdlId, !(val & 4));
}

s16 Mp3CharFXChr(s32 mp3Fx, s32 mp4Chr)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].character == mp4Chr) {
            Mp3CharFX(i, mp3Fx);
            return 0;
        }
    }
    return 0;
}

void Mp3OutView(omObjData *obj)
{
}

void Mp3OutViewMulti(omObjData *obj)
{
}

/* MP3 omOvlReturnEx(1): the prize coins the game wrote to GwPlayer[].bonusCoin go to the players; a duel
   is won by the one player with a prize (both or none = draw) */
void Mp3OvlReturnEx(void)
{
    s32 i, winner = -1, winners = 0;

    if (mp3GameEnded) { /* MP3 code asks every frame until the overlay is gone */
        return;
    }
    mp3GameEnded = TRUE;
    for (i = 0; i < 4; i++) {
        if (GwPlayer[i].bonusCoin > 0) {
            Mp3BonusCoinAdd(i, GwPlayer[i].bonusCoin);
            winner = i;
            winners++;
        }
    }
    if (mp3GameKind == MP3_KIND_DUEL) {
        Mp3DuelResultSet(winners == 1 ? winner : -1);
    }
    Mp3OvlReturn();
}
