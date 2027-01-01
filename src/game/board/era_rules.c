#include "game/board/era_rules.h"
#include "game/board/battle.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/ui.h"
#include "game/board/window.h"
#include "game/board/orb.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/item5.h"
#include "game/board/itemdx.h"
#include "game/bowser_mode.h"
#include "game/audio.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/objsub.h"
#include "game/process.h"
#include "game/wipe.h"
#include <stdio.h>
#include <string.h>

extern HUPROCESS *battleProc;
extern void DestroyBattle(void);
extern void Mp7MgLaunch(s32 row);
extern BOOL Mp7MgUsable(s32 row);
extern s32 Mp7MgFilterGet(void);
extern BOOL BoardItemFull(s32 player);
extern s8 gloveResume;

static s8 soloDuelPlayer = -1;
static s8 soloDuelSwapped = 0;
static s8 soloDuelSwapPending = 0;
static s8 gameGuyPlayer = -1;
static s8 gameGuyCaller = -1;
static s8 gameGuyFromBoo = 0;
static s16 gameGuyBet = 0;
static s8 itemMgPlayer = -1;
static char eraWinBuf[160];

static const char * const mp4ItemNames[14] = {
    "Mini Mushroom",
    "Mega Mushroom",
    "Super Mini Mushroom",
    "Super Mega Mushroom",
    "Mini-Mega Hammer",
    "Warp Pipe",
    "Swap Card",
    "Sparky Sticker",
    "Gaddlight",
    "Chomp Call",
    "Bowser Suit",
    "Crystal Ball",
    "Magic Lamp",
    "Item Bag"
};

static const s8 mp4FreeItemPool[12] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12
};

static void EraEncodeAndShowWin(const char *ascii)
{
    char *p;
    strncpy(eraWinBuf, ascii, sizeof(eraWinBuf) - 2);
    eraWinBuf[sizeof(eraWinBuf) - 2] = '\0';
    for (p = eraWinBuf; *p != '\0'; p++) {
        switch (*p) {
            case ' ':  *p = (char)0x10; break;
            case '!':  *p = (char)0xC2; break;
            case '?':  *p = (char)0xC3; break;
            case '\'': *p = (char)0x5C; break;
            case '.':  *p = (char)0x85; break;
            case ',':  *p = (char)0x82; break;
            case '-':  *p = (char)0x3D; break;
            default: break;
        }
    }
    {
        size_t len = strlen(eraWinBuf);
        if (len == 0 || (u8)eraWinBuf[len - 1] != 0xFF) {
            eraWinBuf[len] = (char)0xFF;
            eraWinBuf[len + 1] = '\0';
        }
    }
    BoardWinCreate(2, (uintptr_t)eraWinBuf, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

void BoardEraSoloDuelQueue(s32 player)
{
    soloDuelPlayer = (s8)player;
    soloDuelSwapPending = (player > 0 && player < 4) ? 1 : 0;
}

void BoardSoloDuelCfgSwap(void)
{
    PlayerConfig tmp;
    if (!soloDuelSwapPending && (soloDuelPlayer <= 0 || soloDuelPlayer >= 4)) {
        return;
    }
    soloDuelSwapPending = 0;
    if (soloDuelPlayer <= 0 || soloDuelPlayer >= 4) {
        return;
    }
    tmp = GWPlayerCfg[0];
    GWPlayerCfg[0] = GWPlayerCfg[soloDuelPlayer];
    GWPlayerCfg[soloDuelPlayer] = tmp;
    soloDuelSwapped ^= 1;
}

void BoardSoloDuelCfgRestore(void)
{
    PlayerConfig tmp;
    if (!soloDuelSwapped || soloDuelPlayer <= 0 || soloDuelPlayer >= 4) {
        return;
    }
    tmp = GWPlayerCfg[0];
    GWPlayerCfg[0] = GWPlayerCfg[soloDuelPlayer];
    GWPlayerCfg[soloDuelPlayer] = tmp;
    soloDuelSwapped = 0;
}

s32 BoardEraGameGuyBetGet(void)
{
    return (gameGuyPlayer >= 0) ? gameGuyBet : 0;
}

static void SafeNameCopy(char *dst, s32 dstSize, const char *src)
{
    s32 i;
    if (!dst || dstSize <= 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    for (i = 0; i < dstSize - 1 && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

static s32 EraGiveRulePrizeItem(s32 player, s32 preferredIdx, char *outName, s32 outSize)
{
    if (Item1On() || BoardItemFull(player)) {
        BoardPlayerCoinsAdd(player, 10);
        SafeNameCopy(outName, outSize, "10 Coins");
        return 2;
    }
    if (Item5On()) {
        s32 orb = Item5ForPlayer(player);
        if (orb < 0 || orb == 34) {
            orb = 0;
        }
        OrbAdd(player, orb);
        SafeNameCopy(outName, outSize, OrbNameGet(orb));
        return 1;
    }
    if (OrbItemsOn()) {
        s32 stock[8];
        s32 n = OrbHutStockGet(player, stock);
        s32 orb = (n > 0) ? stock[BoardRandMod(n)] : 0;
        OrbAdd(player, orb);
        SafeNameCopy(outName, outSize, OrbNameGet(orb));
        return 1;
    }
    if (Item3On()) {
        s32 slot = Item3FindEmpty(player);
        s32 it = 0;
        if (slot < 0) {
            BoardPlayerCoinsAdd(player, 10);
            SafeNameCopy(outName, outSize, "10 Coins");
            return 2;
        }
        if (preferredIdx >= 0 && preferredIdx < 19 && Item3Sellable(preferredIdx)) {
            it = preferredIdx;
        } else {
            s32 pool[19];
            s32 n = 0, k;
            for (k = 0; k < 19; k++) {
                if (Item3Sellable(k)) {
                    pool[n++] = k;
                }
            }
            it = (n > 0) ? pool[BoardRandMod(n)] : 0;
        }
        GWPlayer[player].items[slot] = (s8)(it + 32);
        SafeNameCopy(outName, outSize, Item3NameGet(it));
        return 1;
    }
    if (Item2On()) {
        s8 stock[8];
        s32 n = Item2StockGet(player, stock);
        s32 it = (n > 0) ? stock[BoardRandMod(n)] : 0;
        GWPlayer[player].items[0] = (s8)(it + 52);
        SafeNameCopy(outName, outSize, Item2NameGet(it));
        return 1;
    }
    if (ItemDxOn()) {
        s32 it = ItemDxSpaceItemGet(player);
        s32 addId;
        if (it < 0 || it == 13 || it >= 36) {
            it = 15;
        }
        addId = (it < 32) ? it : (it + 73);
        BoardPlayerItemAdd(player, addId);
        SafeNameCopy(outName, outSize, ItemDxNameGet(it));
        return 1;
    }
    {
        s32 it = mp4FreeItemPool[BoardRandMod(12)];
        BoardPlayerItemAdd(player, it);
        SafeNameCopy(outName, outSize, (it >= 0 && it < 14) ? mp4ItemNames[it] : "Item");
        return 1;
    }
}

void BoardEraMp5FreeItemGive(s32 player)
{
    char itemName[48];
    char msg[128];

    if (Item1On()) {
        return;
    }
    if (GWSystem.turn >= GWSystem.max_turn) {
        EraEncodeAndShowWin("It's the last turn,\nso the dispenser is closed.");
        return;
    }
    if (BoardItemFull(player)) {
        EraEncodeAndShowWin("Your item slots are full.");
        return;
    }
    EraGiveRulePrizeItem(player, -1, itemName, sizeof(itemName));
    HuAudFXPlay(25);
    BoardPlayerMotionShiftSet(player, 12, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    snprintf(msg, sizeof(msg), "You got a %s!", itemName);
    EraEncodeAndShowWin(msg);
    BoardPlayerMotionEndWait(player);
    BoardPlayerIdleSet(player);
}

static s32 PickItemMinigameRow(void)
{
    s16 mp3Rows[8];
    s16 mp2Rows[8];
    s32 n3 = 0, n2 = 0;
    s32 filter = Mp7MgFilterGet();
    s32 r, rules;

    for (r = 0; r < 482; r++) {
        s32 o3 = Mp3MgOvlNo(mgInfoTbl[r].ovl);
        s32 o2 = Mp2MgOvlNo(mgInfoTbl[r].ovl);
        if (o3 >= 360 && o3 <= 364 && Mp7MgUsable(r) && n3 < 8) {
            mp3Rows[n3++] = (s16)r;
        }
        if (o2 >= 201 && o2 <= 206 && Mp7MgUsable(r) && n2 < 8) {
            mp2Rows[n2++] = (s16)r;
        }
    }
    if (filter == 5 && n2 > 0) {
        return mp2Rows[BoardRandMod(n2)];
    }
    if (filter == 3 && n3 > 0) {
        return mp3Rows[BoardRandMod(n3)];
    }
    rules = GWRulesGet();
    if (rules == 0) {
        rules = 4;
    }
    if (rules == 2 && !BowserModeIsActive() && !_CheckFlag(FLAG_ID_MAKE(1, 11)) && n2 > 0) {
        return mp2Rows[BoardRandMod(n2)];
    }
    if (n3 > 0) {
        return mp3Rows[BoardRandMod(n3)];
    }
    if (n2 > 0) {
        return mp2Rows[BoardRandMod(n2)];
    }
    return -1;
}

static s32 PickGameGuyMinigameRow(void)
{
    s16 ggRows[4];
    s32 n = 0, r;

    for (r = 0; r < 482 && n < 4; r++) {
        s32 o3 = Mp3MgOvlNo(mgInfoTbl[r].ovl);
        if (o3 >= 366 && o3 <= 369 && Mp7MgUsable(r)) {
            ggRows[n++] = (s16)r;
        }
    }
    return (n > 0) ? ggRows[BoardRandMod(n)] : -1;
}

static void GameGuyLaunchProc(void)
{
    s32 player = gameGuyPlayer;
    s32 row = PickGameGuyMinigameRow();
    char msg[128];

    if (row < 0 || player < 0) {
        gameGuyCaller = -1;
        gameGuyPlayer = -1;
        HuPrcEnd();
        return;
    }
    gameGuyBet = (s16)BoardPlayerCoinsGet(player);
    HuAudFXPlay(79);
    if (gameGuyBet <= 0) {
        gameGuyBet = 10;
        BoardPlayerCoinsAdd(player, 10);
        EraEncodeAndShowWin("It's Game Guy!\nNo coins? Have 10 coins on me!");
    } else {
        snprintf(msg, sizeof(msg), "It's Game Guy!\nAll %d of your coins are on the line!", gameGuyBet);
        EraEncodeAndShowWin(msg);
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayer[0].coins_mg = 0;
    }
    BoardEraSoloDuelQueue(player);
    Mp7MgLaunch(row);
    HuPrcEnd();
}

static void GameGuyReturnProc(void)
{
    s32 player = gameGuyPlayer;
    s32 bet = gameGuyBet;
    s32 mult;
    char msg[128];

    BoardSoloDuelCfgRestore();
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(20);

    mult = GWPlayer[0].coins_mg;
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayer[0].coins_mg = 0;
    }
    if (player >= 0 && player < 4) {
        if (mult > 0) {
            s32 targetCoins = bet * mult;
            s32 gain;
            s32 steps, i;
            if (targetCoins > 999) {
                targetCoins = 999;
            }
            gain = targetCoins - BoardPlayerCoinsGet(player);
            if (gain < 0) {
                gain = 0;
            }
            steps = (gain > 100) ? 100 : gain;
            for (i = 0; i < steps; i++) {
                BoardPlayerCoinsAdd(player, 1);
                HuAudFXPlay(14);
                HuPrcSleep((gain > 30) ? 1 : 3);
            }
            HuAudFXPlay(15);
            if (gain > 100) {
                BoardPlayerCoinsAdd(player, gain - 100);
            }
            snprintf(msg, sizeof(msg), "You beat Game Guy x%d!\nYour coins are now %d!", mult, BoardPlayerCoinsGet(player));
            EraEncodeAndShowWin(msg);
        } else {
            s32 have = BoardPlayerCoinsGet(player);
            if (have > 0) {
                BoardPlayerCoinsAdd(player, -have);
            }
            HuAudFXPlay(17);
            EraEncodeAndShowWin("Bad luck.\nGame Guy took all your coins!");
        }
    }
    if (gameGuyFromBoo) {
        gloveResume = 1;
    }
    gameGuyPlayer = -1;
    gameGuyCaller = -1;
    gameGuyFromBoo = 0;
    gameGuyBet = 0;
    soloDuelPlayer = -1;
    HuPrcEnd();
}

static void ItemMgLaunchProc(void)
{
    s32 player = itemMgPlayer;
    s32 row = PickItemMinigameRow();

    if (row < 0 || player < 0) {
        itemMgPlayer = -1;
        HuPrcEnd();
        return;
    }
    if (GWSystem.turn >= GWSystem.max_turn) {
        EraEncodeAndShowWin("It's the last turn,\nso there's no Item Minigame.");
        itemMgPlayer = -1;
        HuPrcEnd();
        return;
    }
    if (!Item1On() && BoardItemFull(player)) {
        EraEncodeAndShowWin("Your item slots are full.");
        itemMgPlayer = -1;
        HuPrcEnd();
        return;
    }
    HuAudFXPlay(79);
    EraEncodeAndShowWin("Item Minigame!\nWin to earn a prize!");
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayer[0].coins_mg = 0;
    }
    BoardEraSoloDuelQueue(player);
    Mp7MgLaunch(row);
    HuPrcEnd();
}

static void ItemMgReturnProc(void)
{
    s32 player = itemMgPlayer;
    s32 prizeCode;
    char itemName[48];
    char msg[128];

    BoardSoloDuelCfgRestore();
    BoardStatusItemSet(1);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 28));
    HuPrcSleep(20);

    prizeCode = GWPlayer[0].coins_mg;
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayer[0].coins_mg = 0;
    }
    if (player >= 0 && player < 4) {
        if (prizeCode > 0) {
            EraGiveRulePrizeItem(player, prizeCode - 1, itemName, sizeof(itemName));
            HuAudFXPlay(25);
            BoardPlayerMotionShiftSet(player, 12, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            snprintf(msg, sizeof(msg), "You won!\nYou got a %s!", itemName);
            EraEncodeAndShowWin(msg);
            BoardPlayerMotionEndWait(player);
            BoardPlayerIdleSet(player);
        } else {
            HuAudFXPlay(17);
            EraEncodeAndShowWin("Too bad.\nYou didn't get an item.");
        }
    }
    itemMgPlayer = -1;
    soloDuelPlayer = -1;
    HuPrcEnd();
}

BOOL BoardEraResumeCheck(void)
{
    if (gameGuyPlayer >= 0) {
        battleProc = HuPrcChildCreate(GameGuyReturnProc, 0x2004, 14336, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc != NULL) {
            HuPrcVSleep();
        }
        return TRUE;
    }
    if (itemMgPlayer >= 0) {
        battleProc = HuPrcChildCreate(ItemMgReturnProc, 0x2004, 14336, 0, boardMainProc);
        HuPrcDestructorSet2(battleProc, DestroyBattle);
        while (battleProc != NULL) {
            HuPrcVSleep();
        }
        return TRUE;
    }
    return FALSE;
}

s32 BoardEraItemOrGameGuyExec(s32 player)
{
    if (BowserModeIsActive() || _CheckFlag(FLAG_ID_MAKE(1, 11))) {
        return 0;
    }
    if (PickGameGuyMinigameRow() < 0) {
        return 0;
    }
    gameGuyPlayer = (s8)player;
    gameGuyCaller = (s8)player;
    gameGuyFromBoo = 0;
    battleProc = HuPrcChildCreate(GameGuyLaunchProc, 0x2004, 14336, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc != NULL) {
        HuPrcVSleep();
    }
    return 1;
}

void BoardEraBooCheck(s32 player, s32 target)
{
    if (BowserModeIsActive() || _CheckFlag(FLAG_ID_MAKE(1, 11))) {
        return;
    }
    if (PickGameGuyMinigameRow() < 0) {
        return;
    }
    gameGuyPlayer = (s8)target;
    gameGuyCaller = (s8)player;
    gameGuyFromBoo = 1;
    battleProc = HuPrcChildCreate(GameGuyLaunchProc, 0x2004, 14336, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc != NULL) {
        HuPrcVSleep();
    }
}

s32 BoardEraMushroomCheck(s32 player)
{
    s32 rules = GWRulesGet();
    if (rules == 0) {
        rules = 4;
    }
    if ((rules != 2 && rules != 3) || BowserModeIsActive() || _CheckFlag(FLAG_ID_MAKE(1, 11))) {
        return 0;
    }
    if (PickItemMinigameRow() < 0) {
        return 0;
    }
    itemMgPlayer = (s8)player;
    battleProc = HuPrcChildCreate(ItemMgLaunchProc, 0x2004, 14336, 0, boardMainProc);
    HuPrcDestructorSet2(battleProc, DestroyBattle);
    while (battleProc != NULL) {
        HuPrcVSleep();
    }
    return 1;
}
