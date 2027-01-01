/* Mario Party 1 (N64) compatibility layer on top of shared n64lib.
 *
 * Handles both launch modes transparently:
 *  1. MP1 Board Mini-Game Space / Bowser Space launch (mp1MgState.active != 0):
 *     records signed coin deltas in mp1MgState.coins[0..3] and sets mp1MgState.done = 1
 *     so mp1boards.c Mp1MgReturn pays/deducts coins and displays Bowser's dialog.
 *  2. Party roulette / Free Play launch (mp1MgState.active == 0):
 *     awards positive prize coins via GWPlayerCoinWinAdd (N64BonusCoinAdd).
 */
#include "n64mg/mp1game.h"

Mp1GwPlayer Mp1GwPlayerTbl[4];

static s32 mp1GameKind;
static s32 mp1GameEnded;

void Mp1GameSetup(s32 kind, s32 dataDir, const s32 *mp1Nums, s32 count)
{
    s32 i;

    N64GameStart(N64_GAME_MP1);
    N64DataSetup(dataDir, mp1Nums, count);
    mp1GameKind = kind;
    mp1GameEnded = FALSE;
    for (i = 0; i < 4; i++) {
        Mp1GwPlayerTbl[i].group = GWPlayerCfg[i].group;
        Mp1GwPlayerTbl[i].chr = GWPlayerCfg[i].character;
        Mp1GwPlayerTbl[i].pad = GWPlayerCfg[i].pad_idx;
        Mp1GwPlayerTbl[i].stat = GWPlayerCfg[i].iscom ? PLAYER_IS_CPU : 0;
        Mp1GwPlayerTbl[i].cpu_difficulty = GWPlayerCfg[i].diff;
        Mp1GwPlayerTbl[i].bonusCoin = 0;
        Mp1GwPlayerTbl[i].coin = GWPlayer[i].coins;
        Mp1GwPlayerTbl[i].coinDelta = 0;
    }
}

s32 Mp1IsBoardSpaceLaunch(void)
{
    return (mp1MgState.active != 0 && !_CheckFlag(FLAG_ID_MAKE(1, 12)));
}

s32 Mp1SpacePlayerGet(void)
{
    if (mp1MgState.active && mp1MgState.player >= 0 && mp1MgState.player < 4) {
        return mp1MgState.player;
    }
    return 0;
}

void Mp1CoinDeltaSet(s32 player, s32 delta)
{
    if (player < 0 || player >= 4) {
        return;
    }
    Mp1GwPlayerTbl[player].coinDelta = (s16)delta;
    if (delta > 0) {
        Mp1GwPlayerTbl[player].bonusCoin = (s16)delta;
    }
}

void Mp1CoinDeltaAdd(s32 player, s32 delta)
{
    if (player < 0 || player >= 4) {
        return;
    }
    Mp1GwPlayerTbl[player].coinDelta = (s16)(Mp1GwPlayerTbl[player].coinDelta + delta);
    if (delta > 0) {
        Mp1GwPlayerTbl[player].bonusCoin = (s16)(Mp1GwPlayerTbl[player].bonusCoin + delta);
    }
}

void Mp1OutView(omObjData *obj)
{
    (void)obj;
}

void Mp1OutViewMulti(omObjData *obj)
{
    (void)obj;
}

void Mp1OvlReturnEx(void)
{
    s32 i;

    if (mp1GameEnded) {
        return;
    }
    mp1GameEnded = TRUE;

    if (mp1MgState.active && !_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        /* Launched from MP1 board Mini-Game Space or Bowser Space */
        for (i = 0; i < 4; i++) {
            s16 delta = Mp1GwPlayerTbl[i].coinDelta;
            if (delta == 0 && Mp1GwPlayerTbl[i].bonusCoin != 0) {
                delta = Mp1GwPlayerTbl[i].bonusCoin;
            }
            mp1MgState.coins[i] = delta;
        }
        mp1MgState.done = 1;
    } else {
        /* Launched from Party roulette / Free Play */
        for (i = 0; i < 4; i++) {
            s32 prize = Mp1GwPlayerTbl[i].bonusCoin;
            if (prize <= 0 && Mp1GwPlayerTbl[i].coinDelta > 0) {
                prize = Mp1GwPlayerTbl[i].coinDelta;
            }
            if (prize > 0) {
                N64BonusCoinAdd(i, prize);
            }
        }
    }
    (void)mp1GameKind;
    N64OvlReturn();
}
