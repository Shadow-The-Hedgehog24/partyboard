#include "game/board/era_rules.h"
/* Mario Party 3 Boo (Boo Bell, and MP3 boards' Boo spaces through Mp3BooStealExec), see item3.h.
 *
 * Ported from w06 (Waluigi's Island) func_8010F20C (the Boo event) with func_8010E250 (stealing coins) and
 * func_8010DDE4 (stealing a Star):
 *   under 5 coins 0x6201; nobody with coins or Stars 0x6202
 *   0x6200: Steal Coins (5) / Steal Stars (50, needs 50 coins and someone with a Star) / Steal Nothing (0x6203)
 *           / View Map
 *   0x5C02: who (the other three; "Your Choice" lets Boo pick: by rank, D_8011C964 50/80/100)
 *   coins: Boo's line (0x6207 + rand 6, or 0x620D when Boo picked), the victim is warned (0x620E) and mashes
 *          A for 120 frames; Boo gets the amount for the turn (D_8011C91C) minus the mash table (D_8011C930),
 *          all the victim's coins if that is more (0x6214), else 0x6210 + how far below (D_8011C95C)
 *   Star: (0x6206 when Boo picked) one Star, "I got a star!" (0x6205)
 *   A Boo Repellent held by the victim is used up and Boo gets nothing (func_80113B68). */
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/bowser_mode.h"
#include "game/board/mp3board.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/gamework_data.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/objsub.h"
#include "dolphin/os.h"

void OrbTextNumCat(char *dst, s32 size, s32 value);

static const u8 booTurnCoins[6][3] = { { 1, 5, 15 }, { 6, 15, 25 }, { 16, 25, 27 }, { 26, 35, 30 }, { 36, 45, 32 }, { 46, 50, 35 } };
static const u8 booMashCut[15][3] = { { 0, 0, 0 }, { 1, 10, 1 }, { 11, 11, 4 }, { 12, 14, 2 }, { 15, 15, 4 }, { 16, 23, 3 },
    { 24, 33, 4 }, { 34, 37, 5 }, { 38, 39, 2 }, { 40, 49, 6 }, { 50, 54, 5 }, { 55, 63, 7 }, { 64, 64, 8 }, { 65, 255, 9 },
    { 255, 255, 9 } };
static const u8 booDiffTbl[4] = { 9, 7, 4, 1 };
static const s32 booComRankTbl[3] = { 50, 80, 100 };

static char booNumText[8];

static void BooSay(s32 mes, u32 ins)
{
    BoardWinCreate(2, Item3MesGet(mes), Item3WinPortrait(Item3MesGet(mes)));
    if (ins != 0) {
        BoardWinInsertMesSet(ins, 0);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static s32 BooChoice(u32 text, s32 player, s32 com, const BOOL *enable, s32 num)
{
    s32 i;

    BoardWinCreateChoice(2, text, Item3WinPortrait(text), com);
    for (i = 0; i < num; i++) {
        if (!enable[i]) {
            BoardWinChoiceDisable(i);
        }
    }
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return BoardWinChoiceGet();
}

static BOOL BooRepellentUse(s32 target)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[target].items[i] == ITEM3_ITEM(ITEM3_BOO_REPELLENT)) {
            BoardPlayerItemRemove(target, i);
            omVibrate(target, 12, 6, 6);
            HuPrcSleep(60);
            return TRUE;
        }
    }
    return FALSE;
}

/* func_8010E250: the victim mashes A; how many coins Boo gets (-1: all of them) */
static s32 BooCoinMash(s32 target)
{
    s32 attempts = 0;
    s32 state = 0;
    s32 base;
    s32 i;
    BOOL press;

    BooSay(0x620E, BoardPlayerGetCharMess(target));
    for (i = 0; i < 120; i++) {
        if (state >= 2) {
            state--;
        }
        press = FALSE;
        if (GWPlayer[target].com) {
            if (state == 0) {
                press = TRUE;
            }
            else {
                switch (GWPlayer[target].diff) {
                    case 0:
                        press = (6 - (s32)BoardRandMod(3)) >= state;
                        break;
                    case 1:
                        press = (7 - (s32)BoardRandMod(3)) >= state;
                        break;
                    case 2:
                        press = (8 - (s32)BoardRandMod(3)) >= state;
                        break;
                    default:
                        press = (9 - (s32)BoardRandMod(2)) >= state;
                        break;
                }
            }
        }
        else if (HuPadBtnDown[GWPlayer[target].port] & PAD_BUTTON_A) {
            press = TRUE;
        }
        if (press) {
            attempts++;
            state = 10;
            HuAudFXPlay(0x0E);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 5; i++) {
        if (GWSystem.turn >= booTurnCoins[i][0] && GWSystem.turn <= booTurnCoins[i][1]) {
            break;
        }
    }
    base = booTurnCoins[i][2];
    for (i = 0; i < 14; i++) {
        if (attempts >= booMashCut[i][0] && attempts <= booMashCut[i][1]) {
            break;
        }
    }
    base -= booMashCut[i][2];
    if (base >= BoardPlayerCoinsGet(target)) {
        return -1;
    }
    return base;
}

/* "Your Choice": Boo picks by rank (D_8011C964) among those who have what he steals */
static s32 BooComPick(s32 player, BOOL star)
{
    s32 ranked[3];
    s32 n = 0;
    s32 r;
    s32 j;
    s32 i;

    for (r = 0; r < 4; r++) {
        for (j = 0; j < 4; j++) {
            if (j != player && BoardPlayerRankCalc(j) == r && n < 3) {
                ranked[n++] = j;
            }
        }
    }
    r = (s32)BoardRandMod(100);
    for (i = 0; i < 2; i++) {
        if (r < booComRankTbl[i]) {
            break;
        }
    }
    for (; i >= 0; i--) {
        if (star ? GWStarsGet(ranked[i]) > 0 : BoardPlayerCoinsGet(ranked[i]) > 0) {
            return ranked[i];
        }
    }
    for (i = 0; i < n; i++) {
        if (star ? GWStarsGet(ranked[i]) > 0 : BoardPlayerCoinsGet(ranked[i]) > 0) {
            return ranked[i];
        }
    }
    return ranked[0];
}

static s32 Item3BooStealRun(s32 player, BOOL bell)
{
    BOOL enable[6];
    BOOL anyCoins = FALSE;
    BOOL anyStars = FALSE;
    s32 menu;
    s32 choice;
    s32 target;
    s32 amount;
    s32 diff;
    s32 i;
    s32 j;
    s32 com;
    BOOL booPicked;
    static s32 others[4];

    (void)bell;
    Mp3PlayerStop(player); /* Kyle 12-17: he kept running at an MP3 board's Boo (func_8010F20C: MBPlayerMotionSet(-1, -1, 2)) */
    Item3SePlay(ITEM3_SE_BOO_LAUGH); /* func_8010F20C: Boo is here */
    if (BoardPlayerCoinsGet(player) < 5) {
        BooSay(0x6201, 0);
        return 0;
    }
    while (1) {
        anyCoins = FALSE;
        anyStars = BowserModeBooVault() > 0; /* Bowser Mode: the Stars in his vault */
        for (i = 0; i < 4; i++) {
            if (i == player) {
                continue;
            }
            if (BoardPlayerCoinsGet(i) > 0) {
                anyCoins = TRUE;
            }
            if (GWStarsGet(i) > 0) {
                anyStars = TRUE;
            }
        }
        if (!anyCoins && !anyStars) {
            BooSay(0x6202, 0);
            return 0;
        }
        enable[0] = anyCoins;
        enable[1] = anyStars && BoardPlayerCoinsGet(player) >= 50 && GWStarsGet(player) < 99;
        enable[2] = TRUE;
        enable[3] = TRUE;
        com = 0;
        if (GWPlayer[player].com) {
            com = (enable[1] && BoardRandMod(100) < 80) ? 1 : (enable[0] ? 0 : 2);
        }
        BoardWinCreateChoice(2, Item3MesGet(0x6200), Item3WinPortrait(Item3MesGet(0x6200)), com);
        BoardWinInsertMesSet((uintptr_t)"", 0);
        BoardWinInsertMesSet((uintptr_t)"", 1);
        for (i = 0; i < 2; i++) {
            if (!enable[i]) {
                BoardWinChoiceDisable(i);
            }
        }
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        menu = BoardWinChoiceGet();
        if (menu == 3) {
            BoardViewMapExec(player);
            continue;
        }
        if (menu != 0 && menu != 1) {
            BooSay(0x6203, 0);
            return 0;
        }
        if (menu == 1 && BowserModeBooVault() > 0) {
            choice = 4; /* Bowser Mode (v17z90's rule): out of Bowser's vault, so nobody has to be picked */
            break;
        }
        /* 0x5C02: who */
        while (1) {
            for (i = 0; i < 4; i++) {
                others[i] = i;
                enable[i] = (i != player) && (menu == 0 ? BoardPlayerCoinsGet(i) > 0 : GWStarsGet(i) > 0);
            }
            enable[4] = TRUE;
            enable[5] = TRUE;
            com = 4;
            BoardWinCreateChoice(2, Item3MesGet(0x5C02), Item3WinPortrait(Item3MesGet(0x5C02)), GWPlayer[player].com ? com : 0);
            for (i = 0; i < 4; i++) {
                BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
                if (!enable[i]) {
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
            if (choice == 5) {
                BoardViewMapExec(player);
                continue;
            }
            break;
        }
        if (choice < 0) {
            continue; /* B: back to the first question */
        }
        break;
    }
    booPicked = (choice == 4);
    target = booPicked ? BooComPick(player, menu == 1) : choice;
    (void)j;
    (void)diff;
    /* pay Boo */
    amount = (menu == 0) ? 5 : 50;
    for (i = 0; i < amount; i++) {
        BoardPlayerCoinsAdd(player, -1);
        HuAudFXPlay(0xE);
        HuPrcSleep((amount >= 20) ? 1 : 3);
    }
    HuAudFXPlay(0xF);
    HuPrcSleep(30);
    if (menu == 1 && BowserModeBooVault() > 0) {
        BowserModeBooVaultSteal(player);
        Item2BooMdlGoTo(player);
        Item3SePlay(ITEM3_SE_BOO_STAR);
        BoardPlayerStarsAdd(player, 1);
        Item3SePlay(ITEM3_SE_BOO_LAUGH);
        BooSay(0x6205, 0);
        return 1;
    }
    if (menu == 1) {
        if (booPicked) {
            BooSay(0x6206, 0);
        }
        BoardEraBooCheck(player, target);
    Item2BooMdlGoTo(target);
        Item3SePlay(ITEM3_SE_BOO_STAR); /* func_8010E250 */
        HuPrcSleep(30);
        if (BooRepellentUse(target)) {
            return 0;
        }
        Item3SePlay(ITEM3_SE_BOO_STAR);
        Item2BooMdlGrab(target);
        BoardPlayerStarsAdd(target, -1);
        BoardPlayerStarsAdd(player, 1);
        Item3SePlay(ITEM3_SE_BOO_LAUGH);
        BooSay(0x6205, 0);
        return 1;
    }
    BooSay(booPicked ? 0x620D : 0x6207 + (s32)BoardRandMod(6), 0);
    Item2BooMdlGoTo(target);
    Item3SePlay(ITEM3_SE_BOO_COINS); /* func_8010DDE4 */
    HuPrcSleep(30);
    if (BooRepellentUse(target)) {
        return 0;
    }
    amount = BooCoinMash(target);
    Item2BooMdlGrab(target);
    booNumText[0] = 0;
    if (amount < 0) {
        amount = BoardPlayerCoinsGet(target);
        OrbTextNumCat(booNumText, sizeof(booNumText), amount);
        BooSay(0x6214, (uintptr_t)booNumText);
    }
    else {
        s32 cut;

        for (i = 0; i < 5; i++) {
            if (GWSystem.turn >= booTurnCoins[i][0] && GWSystem.turn <= booTurnCoins[i][1]) {
                break;
            }
        }
        cut = booTurnCoins[i][2] - amount;
        for (i = 0; i < 4; i++) {
            if (cut >= booDiffTbl[i]) {
                break;
            }
        }
        OrbTextNumCat(booNumText, sizeof(booNumText), amount);
        BooSay(0x6210 + i, (uintptr_t)booNumText);
    }
    for (i = 0; i < amount; i++) {
        BoardPlayerCoinsAdd(target, -1);
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(7);
        HuPrcSleep(3);
    }
    HuAudFXPlay(0xF);
    Item3SePlay(ITEM3_SE_BOO_LAUGH);
    BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(45);
    BoardPlayerIdleSet(player);
    return amount;
}

/* the Boo Bell brings MP4's Boo model (item2use.c); a Boo space's own Boo is the board's */
s32 Item3BooStealExec(s32 player, BOOL bell)
{
    s32 result;

    if (bell) {
        Item2BooMdlAppear(player);
    }
    result = Item3BooStealRun(player, bell);
    Item2BooMdlLeave();
    return result;
}
