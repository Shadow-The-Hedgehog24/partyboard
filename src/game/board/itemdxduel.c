/* Mario Party 4 Deluxe items: the Dueling Swords (Kyle 2026-12-16), see include/game/board/itemdx.h.
 *
 * Read from Deluxe's hooks #027 (the challenge and the bets), #034 (the duel game) and #030 (the payout)
 * (mp4dx-port/b3-027-084-use-and-duel.md, b3-129-120-184-183-030.md), with Deluxe's lines 55:132-138 / 154-156:
 *   - who can be challenged: not the user, not the teammate, someone with a coin, or with a Star when the user has
 *     a Star or 50 coins
 *   - coins (10, 20, half, all of the smaller purse) or Stars (a Star each, or 50 coins against a Star)
 *   - the duel is one of MP4's Story duels m445-m449 (mg 44-48), never one of the last five again (#034); the
 *     duelists play as players 1 and 2 (battle.c Mp7DuelCfgSwap); the board comes back through battle.c
 *     Mp7GloveReturnExec, which calls ItemDxDuelResult
 * A main.dol unit: the bets in its statics live through the duel. */
#include "game/board/itemdx.h"
#include "game/audio.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/board/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "dolphin/os.h"
#include "stdio.h"

void Mp7GloveDuelStart(s32 player, s32 rival, s32 idx); /* battle.c */

#define DX_DUEL_FIRST 44 /* mgInfoTbl rows of m445..m449 */
#define DX_DUEL_NUM 5

static s16 dxBetCoins[2];
static s8 dxBetStars[2];
static s8 dxDuelHist[DX_DUEL_NUM] = { -1, -1, -1, -1, -1 };

static void DxSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static BOOL DxDuelPickable(s32 player, s32 p)
{
    if (p == player) {
        return FALSE;
    }
    if (GWTeamGet() && p == BoardPlayerSameTeamFind(player)) {
        return FALSE;
    }
    if (BoardPlayerCoinsGet(player) >= 1 && BoardPlayerCoinsGet(p) >= 1) {
        return TRUE;
    }
    return GWStarsGet(p) >= 1 && (GWStarsGet(player) >= 1 || BoardPlayerCoinsGet(player) >= 50);
}

/* #034: one of the five duels, not one of the last five picked (so all five come round in turn) */
static s32 DxDuelGame(void)
{
    s32 free[DX_DUEL_NUM];
    s32 n = 0;
    s32 g;
    s32 i;

    for (g = 0; g < DX_DUEL_NUM; g++) {
        for (i = 0; i < DX_DUEL_NUM; i++) {
            if (dxDuelHist[i] == g) {
                break;
            }
        }
        if (i == DX_DUEL_NUM) {
            free[n++] = g;
        }
    }
    if (n == 0) {
        for (i = 0; i < DX_DUEL_NUM; i++) {
            dxDuelHist[i] = -1;
        }
        for (g = 0; g < DX_DUEL_NUM; g++) {
            free[n++] = g;
        }
    }
    g = free[BoardRandMod(n)];
    for (i = DX_DUEL_NUM - 1; i > 0; i--) {
        dxDuelHist[i] = dxDuelHist[i - 1];
    }
    dxDuelHist[0] = g;
    return DX_DUEL_FIRST + g;
}

static s32 DxChoice(s32 player, u32 mes, s32 com, const s8 *disable, s32 n)
{
    s32 choice;
    s32 i;

    BoardWinCreateChoice(2, mes, -1, com);
    for (i = 0; i < n; i++) {
        if (disable[i]) {
            BoardWinChoiceDisable(i);
        }
    }
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    choice = BoardWinChoiceGet();
    if (choice < 0 || choice >= n || disable[choice]) {
        choice = com;
    }
    return choice;
}

void ItemDxSwordsExec(s32 player)
{
    s8 off[4];
    s32 list[4];
    s32 n = 0;
    s32 rival;
    s32 cap;
    s32 com;
    s32 choice;
    s32 half;
    s32 i;
    s32 k;

    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    for (i = 0; i < 4; i++) {
        off[i] = !DxDuelPickable(player, i);
        if (!off[i]) {
            list[n++] = i;
        }
    }
    if (n == 0) {
        HuAudFXPlay(56);
        DxSay(MAKE_MESSID(55, 156));
        return;
    }
    BoardMusStart(0, 4, 0x7F, 0);
    HuAudFXPlay(54);
    DxSay(MAKE_MESSID(55, 132));
    /* the rival: 55:154 with the four names; a CPU takes one at random */
    if (n == 1) {
        rival = list[0];
    }
    else {
        com = list[BoardRandMod(n)];
        BoardWinCreateChoice(2, MAKE_MESSID(55, 154), -1, com);
        for (i = 0; i < 4; i++) {
            BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
        }
        for (i = 0; i < 4; i++) {
            if (off[i]) {
                BoardWinChoiceDisable(i);
            }
        }
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        rival = BoardWinChoiceGet();
        if (rival < 0 || rival > 3 || off[rival]) {
            rival = com;
        }
    }
    cap = BoardPlayerCoinsGet(player);
    if (BoardPlayerCoinsGet(rival) < cap) {
        cap = BoardPlayerCoinsGet(rival);
    }
    dxBetCoins[0] = dxBetCoins[1] = 0;
    dxBetStars[0] = dxBetStars[1] = 0;
    /* coins or Stars (55:134) */
    off[0] = (BoardPlayerCoinsGet(player) == 0 || BoardPlayerCoinsGet(rival) == 0);
    off[1] = !(GWStarsGet(rival) >= 1 && (GWStarsGet(player) >= 1 || BoardPlayerCoinsGet(player) >= 50));
    choice = DxChoice(player, MAKE_MESSID(55, 134), off[1] ? 0 : 1, off, 2);
    if (choice == 0) {
        /* 55:155: 10, 20, half, all (a CPU bets half) */
        half = cap / 2;
        if (half < 1) {
            half = 1;
        }
        off[0] = (cap < 10);
        off[1] = (cap < 20);
        off[2] = 0;
        off[3] = 0;
        BoardWinCreateChoice(2, MAKE_MESSID(55, 155), -1, 2);
        {
            static char capText[8];
            static char halfText[8];

            sprintf(capText, "%d", cap);
            sprintf(halfText, "%d", half);
            BoardWinInsertMesSet((uintptr_t)halfText, 2); /* 55:155: "<half> Coins (Half bet)", "<all> Coins (Full bet)" */
            BoardWinInsertMesSet((uintptr_t)capText, 3);
        }
        for (i = 0; i < 2; i++) {
            if (off[i]) {
                BoardWinChoiceDisable(i);
            }
        }
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        k = BoardWinChoiceGet();
        if (k < 0 || k > 3 || off[k]) {
            k = 2;
        }
        dxBetCoins[0] = dxBetCoins[1] = (k == 0) ? 10 : (k == 1) ? 20 : (k == 2) ? half : cap;
    }
    else {
        /* 55:135: a Star each, or 50 coins against the rival's Star */
        off[0] = (GWStarsGet(player) < 1);
        off[1] = (BoardPlayerCoinsGet(player) < 50);
        k = DxChoice(player, MAKE_MESSID(55, 135), off[0] ? 1 : 0, off, 2);
        if (k == 0) {
            dxBetStars[0] = dxBetStars[1] = 1;
        }
        else {
            dxBetCoins[0] = 50;
            dxBetStars[1] = 1;
        }
    }
    /* the pot */
    for (i = 0; i < 2; i++) {
        s32 who = (i == 0) ? player : rival;

        for (k = 0; k < dxBetCoins[i]; k++) {
            BoardPlayerCoinsAdd(who, -1);
            HuAudFXPlay(0xE);
            HuPrcSleep((dxBetCoins[i] >= 20) ? 1 : 3);
        }
        if (dxBetStars[i] > 0) {
            BoardPlayerStarsAdd(who, -dxBetStars[i]);
            HuAudFXPlay(8);
        }
    }
    HuAudFXPlay(0xF);
    HuAudFXPlay(55);
    DxSay(MAKE_MESSID(55, 136));
    Mp7GloveDuelStart(player, rival, DxDuelGame());
    while (1) {
        HuPrcVSleep(); /* the board is being left for the duel */
    }
}

/* #030: back on the board. A draw gives the bets back (55:138), else the winner takes the pot (55:137). */
void ItemDxDuelResult(s32 player, s32 rival, s32 winner)
{
    s32 stars = dxBetStars[0] + dxBetStars[1];
    s32 i;
    s32 k;

    if (winner < 0) {
        HuAudFXPlay(56);
        DxSay(MAKE_MESSID(55, 138));
        for (i = 0; i < 2; i++) {
            s32 who = (i == 0) ? player : rival;

            for (k = 0; k < dxBetCoins[i]; k++) {
                BoardPlayerCoinsAdd(who, 1);
                HuAudFXPlay(7);
                HuPrcSleep(2);
            }
            if (dxBetStars[i] > 0) {
                BoardPlayerStarsAdd(who, dxBetStars[i]);
                HuAudFXPlay(8);
            }
        }
    }
    else {
        HuAudFXPlay(54);
        BoardWinCreate(2, MAKE_MESSID(55, 137), -1);
        BoardWinInsertMesSet(BoardPlayerGetCharMess(winner), 0);
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        for (k = 0; k < dxBetCoins[0] + dxBetCoins[1]; k++) {
            BoardPlayerCoinsAdd(winner, 1);
            HuAudFXPlay(7);
            HuPrcSleep(2);
        }
        if (stars > 0) {
            BoardPlayerStarsAdd(winner, stars);
            HuAudFXPlay(8);
        }
    }
    dxBetCoins[0] = dxBetCoins[1] = 0;
    dxBetStars[0] = dxBetStars[1] = 0;
    if (GWPlayer[player].com) {
        HuPrcSleep(60);
    }
}
