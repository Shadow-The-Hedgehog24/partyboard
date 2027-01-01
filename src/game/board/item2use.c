/* Mario Party 2 items: using the one item held, and Boo (Kyle 2026-12-16), see item2.h.
 *
 * Ported from MP2 (USA): the item functions in main D_800CC010 (ROM 0xCCC10) and the board hooks they call
 * (Western Land, ovl 0x3E: D_800DF718 table), with MP2's lines:
 *   Mushroom / Golden Mushroom: 2 / 3 Dice Blocks (roll.c through Item3UseDiceNum)
 *   Skeleton Key: only at a Keyed Gate (0x1DF), the gate asks itself (item3gate.c, MP2 0x13-0x15)
 *   Plunder Chest: a random rival who holds an item (0x1E2; nobody: 0x1E3)
 *   Bowser Bomb: "You cannot use a Bowser Bomb here." (0x1E4): it only works in Bowser Land
 *   Warp Block: a random rival, switch places (0x1E5)
 *   Boo Bell: Boo comes to you (Item2BooExec)
 *   Bowser Suit: 0x1E6, then MP4's suit (20 coins from every player passed, the same as MP2's)
 *   Magic Lamp: the Mushroom Genie (0x1E9, 0x1EA) flies you to the Star
 * Boo (hook 0, func_8010BA48 with the mash func_8010AB7C): 0x6B5 Steal Coins (5) / Steal a Star (50) / Decline /
 * View Map; under 5 coins 0x6B6; 0x6B8 whom; Star 0x6B9; coins: the victim is warned (0x6BA) and mashes A,
 * Boo gets the turn's amount (D_8011.. {1-5 15, 6-15 25, 16-25 27, 26-35 30, 36-45 32, 46-50 35}) minus the mash
 * table, all the victim's coins when that is more (0x6BF), else the line of the band it falls in (0x6BB-0x6BE). */
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/bowser_mode.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "dolphin/os.h"
#include "ext_math.h"
#include "string.h"

void OrbTextNumCat(char *dst, s32 size, s32 value);

/* ---- Boo's tables (ROM 0x2A765C.. in Western Land, the same in every MP2 board overlay) ---- */
static const u8 boo2TurnCoins[6][3] = { { 1, 5, 15 }, { 6, 15, 25 }, { 16, 25, 27 }, { 26, 35, 30 }, { 36, 45, 32 }, { 46, 50, 35 } };
static const u8 boo2MashCut[14][3] = { { 0, 0, 0 }, { 1, 10, 1 }, { 11, 11, 4 }, { 12, 20, 2 }, { 21, 21, 4 }, { 22, 30, 3 },
    { 31, 40, 4 }, { 41, 44, 5 }, { 45, 46, 2 }, { 51, 56, 6 }, { 57, 61, 5 }, { 62, 70, 7 }, { 71, 71, 8 }, { 72, 255, 9 } };
/* {turn from, turn to, coins from, coins to, line} */
static const u8 boo2LineTbl[24][5] = {
    { 1, 5, 6, 9, 0 }, { 1, 5, 10, 12, 1 }, { 1, 5, 13, 14, 2 }, { 1, 5, 15, 15, 3 },
    { 6, 15, 16, 19, 0 }, { 6, 15, 20, 22, 1 }, { 6, 15, 23, 24, 2 }, { 6, 15, 25, 25, 3 },
    { 16, 25, 18, 21, 0 }, { 16, 25, 22, 24, 1 }, { 16, 25, 25, 26, 2 }, { 16, 25, 27, 27, 3 },
    { 26, 35, 21, 24, 0 }, { 26, 35, 25, 27, 1 }, { 26, 35, 28, 29, 2 }, { 26, 35, 30, 30, 3 },
    { 36, 45, 23, 26, 0 }, { 36, 45, 27, 29, 1 }, { 36, 45, 30, 31, 2 }, { 36, 45, 32, 32, 3 },
    { 46, 50, 26, 29, 0 }, { 46, 50, 30, 32, 1 }, { 46, 50, 33, 34, 2 }, { 46, 50, 35, 35, 3 },
};
/* how often a CPU victim presses A: after a press it waits until its count (10 down) is below this */
static const u8 boo2ComPress[4] = { 7, 8, 10, 10 };

static char boo2NumText[8];

static void Item2Say(u32 mes, s32 portrait, u32 ins0, u32 ins1)
{
    BoardWinCreate(2, mes, portrait);
    if (ins0 != 0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1 != 0) {
        BoardWinInsertMesSet(ins1, 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

#define BOO2_FACE() Item2WinPortrait(ITEM2_PORTRAIT_BOO)

static s32 Boo2Turn(void)
{
    s32 turn = GWSystem.turn;

    return (turn > 50) ? 50 : turn;
}


/* ---- Boo on the board: MP4's own Boo model (bguest 18, motions as boo.c's Boo: 1 float, 2 grab, 3 away,
 *      5 laugh), so he matches MP4's art (Kyle 2026-12-16: "Boo bell should use boo models") ---- */
static s32 boo2MotTbl[] = {
    DATA_MAKE_NUM(DATADIR_BGUEST, 19),
    DATA_MAKE_NUM(DATADIR_BGUEST, 20),
    DATA_MAKE_NUM(DATADIR_BGUEST, 21),
    DATA_MAKE_NUM(DATADIR_BGUEST, 22),
    DATA_MAKE_NUM(DATADIR_BGUEST, 23),
    -1
};
static s16 boo2Mdl = -1;
static Vec boo2At;

/* beside the player, up by his head, towards the camera */
static void Boo2SpotGet(s32 player, Vec *spot)
{
    BoardPlayerPosGet(player, spot);
    spot->x += 110.0f;
    spot->y += 130.0f;
    spot->z += 60.0f;
}

static void Boo2FacePlayer(s32 player)
{
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    BoardModelRotYSet(boo2Mdl, atan2d(pos.x - boo2At.x, pos.z - boo2At.z));
}

/* Boo glides from boo2At to dst while fading from alpha a0 to a1 */
static void Boo2Glide(Vec *dst, s32 frames, float a0, float a1)
{
    Vec from = boo2At;
    float t;
    float e;
    s32 i;

    for (i = 1; i <= frames; i++) {
        t = (float)i / frames;
        e = sind(90.0f * t);
        boo2At.x = from.x + (dst->x - from.x) * e;
        boo2At.y = from.y + (dst->y - from.y) * e;
        boo2At.z = from.z + (dst->z - from.z) * e;
        BoardModelPosSetV(boo2Mdl, &boo2At);
        BoardModelAlphaSet(boo2Mdl, (u8)(a0 + (a1 - a0) * t));
        HuPrcVSleep();
    }
}

/* Boo comes out of nowhere beside a player (laughing) */
static void Boo2Appear(s32 player)
{
    Vec spot;
    Vec from;

    Boo2SpotGet(player, &spot);
    if (boo2Mdl < 0) {
        boo2Mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BGUEST, 18), boo2MotTbl, 0);
        BoardModelLayerSet(boo2Mdl, 0);
    }
    from = spot;
    from.y += 120.0f;
    boo2At = from;
    BoardModelPosSetV(boo2Mdl, &boo2At);
    BoardModelAlphaSet(boo2Mdl, 0);
    BoardModelVisibilitySet(boo2Mdl, 1);
    BoardModelRotYSet(boo2Mdl, 0.0f);
    BoardModelMotionShiftSet(boo2Mdl, 5, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    if (Item2On()) {
        Item2SePlay(ITEM2_SE_BOO); /* MP3's bell plays MP3's own laugh (item3boo.c) */
    }
    Boo2Glide(&spot, 30, 0.0f, 255.0f);
    BoardModelMotionShiftSet(boo2Mdl, 1, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    Boo2FacePlayer(player);
}

/* Boo fades away upwards */
static void Boo2Vanish(void)
{
    Vec to;

    if (boo2Mdl < 0) {
        return;
    }
    to = boo2At;
    to.y += 120.0f;
    BoardModelMotionShiftSet(boo2Mdl, 3, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    if (Item2On()) {
        Item2SePlay(ITEM2_SE_BOO_AWAY);
    }
    Boo2Glide(&to, 24, 255.0f, 0.0f);
    BoardModelVisibilitySet(boo2Mdl, 0);
}

static void Boo2Kill(void)
{
    if (boo2Mdl >= 0) {
        BoardModelKill(boo2Mdl);
        boo2Mdl = -1;
    }
}

/* Boo swoops at a player (grab motion), the player flinches */
static void Boo2Grab(s32 target)
{
    Boo2FacePlayer(target);
    BoardModelMotionShiftSet(boo2Mdl, 2, 0.0f, 6.0f, HU3D_MOTATTR_NONE);
    if (Item2On()) {
        Item2SePlay(ITEM2_SE_BOO_GRAB);
    }
    omVibrate(target, 12, 6, 6);
    HuPrcSleep(30);
    BoardModelMotionShiftSet(boo2Mdl, 1, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
}

/* Boo goes over to the victim: he leaves the user, the camera moves, he comes out by the victim */
static void Boo2GoTo(s32 target)
{
    Boo2Vanish();
    BoardCameraTargetPlayerSet(target);
    BoardCameraMotionWait();
    Boo2Appear(target);
}

/* the same Boo for MP3's Boo Bell (item3boo.c) */
static s32 boo2CamPlayer = -1;

void Item2BooMdlAppear(s32 player)
{
    boo2CamPlayer = player;
    Boo2Appear(player);
}

void Item2BooMdlGoTo(s32 target)
{
    if (boo2Mdl >= 0) {
        Boo2GoTo(target);
    }
}

void Item2BooMdlGrab(s32 target)
{
    if (boo2Mdl >= 0) {
        Boo2Grab(target);
    }
}

/* Boo leaves; the camera comes back to the user when he went over to someone */
void Item2BooMdlLeave(void)
{
    if (boo2Mdl < 0) {
        return;
    }
    Boo2Vanish();
    Boo2Kill();
    if (boo2CamPlayer >= 0) {
        BoardCameraTargetPlayerSet(boo2CamPlayer);
        BoardCameraMotionWait();
    }
    boo2CamPlayer = -1;
}

/* func_8010AB7C: the victim mashes A to keep Boo off; returns the presses */
static s32 Boo2Mash(s32 target)
{
    s32 presses = 0;
    s32 wait = 0;
    s32 i;
    s32 diff = GWPlayer[target].diff;
    BOOL press;

    if (diff < 0 || diff > 3) {
        diff = 1;
    }
    for (i = 0; i < 150; i++) {
        press = FALSE;
        if (wait > 0) {
            wait--;
        }
        if (GWPlayer[target].com) {
            press = (wait < boo2ComPress[diff]);
        }
        else if (HuPadBtnDown[GWPlayer[target].port] & PAD_BUTTON_A) {
            press = TRUE;
        }
        if (press) {
            presses++;
            wait = 10;
            HuAudFXPlay(0x0E);
            omVibrate(target, 12, 2, 0);
        }
        HuPrcVSleep();
    }
    return presses;
}

static s32 Boo2CoinsGet(s32 presses)
{
    s32 turn = Boo2Turn();
    s32 base = 0;
    s32 cut = 1; /* presses 47-50 fall between MP2's rows: its loop runs off the table and reads 1 */
    s32 i;

    for (i = 0; i < 6; i++) {
        if (turn >= boo2TurnCoins[i][0] && turn <= boo2TurnCoins[i][1]) {
            base = boo2TurnCoins[i][2];
            break;
        }
    }
    for (i = 0; i < 14; i++) {
        if (presses >= boo2MashCut[i][0] && presses <= boo2MashCut[i][1]) {
            cut = boo2MashCut[i][2];
            break;
        }
    }
    base -= cut;
    return (base < 0) ? 0 : base;
}

/* MP2 boards thread 12-21: Horror Land's Big Boo (ovl 0x43 func_8010A9B0) takes coins from every other player at
   once: they all mash for 150 frames, each loses Boo2CoinsGet(presses) (at most what they have). out[i] = coins
   player i loses; returns the total */
s32 Item2BooMashAll(s32 player, s32 *out)
{
    s32 presses[4], wait[4];
    s32 i, k, diff, total = 0;
    BOOL press;

    for (k = 0; k < 4; k++) {
        presses[k] = wait[k] = out[k] = 0;
    }
    for (i = 0; i < 150; i++) {
        for (k = 0; k < 4; k++) {
            if (k == player || BoardPlayerCoinsGet(k) <= 0) {
                continue;
            }
            press = FALSE;
            if (wait[k] > 0) {
                wait[k]--;
            }
            diff = GWPlayer[k].diff;
            if (diff < 0 || diff > 3) {
                diff = 1;
            }
            if (GWPlayer[k].com) {
                press = (wait[k] < boo2ComPress[diff]);
            }
            else if (HuPadBtnDown[GWPlayer[k].port] & PAD_BUTTON_A) {
                press = TRUE;
            }
            if (press) {
                presses[k]++;
                wait[k] = 10;
                HuAudFXPlay(0x0E);
                omVibrate(k, 12, 2, 0);
            }
        }
        HuPrcVSleep();
    }
    for (k = 0; k < 4; k++) {
        if (k == player || BoardPlayerCoinsGet(k) <= 0) {
            continue;
        }
        out[k] = Boo2CoinsGet(presses[k]);
        if (out[k] > BoardPlayerCoinsGet(k)) {
            out[k] = BoardPlayerCoinsGet(k);
        }
        total += out[k];
    }
    return total;
}

static u32 Boo2LineGet(s32 coins)
{
    s32 turn = Boo2Turn();
    s32 i;

    for (i = 0; i < 24; i++) {
        if (turn >= boo2LineTbl[i][0] && turn <= boo2LineTbl[i][1] && coins >= boo2LineTbl[i][2] && coins <= boo2LineTbl[i][3]) {
            return Item2MesGet(0x6BB + boo2LineTbl[i][4]);
        }
    }
    return Item2MesGet(0x6BB);
}

/* CPU: a Star when it can (50 coins), else coins; the victim with the most of it */
static s32 Boo2ComTarget(s32 player, BOOL star)
{
    s32 best = -1;
    s32 bestValue = -1;
    s32 value;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == player) {
            continue;
        }
        value = star ? GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i) : BoardPlayerCoinsGet(i);
        if (value > bestValue) {
            bestValue = value;
            best = i;
        }
    }
    return best;
}

s32 Item2BooExec(s32 player, BOOL bell)
{
    BOOL enable[4];
    s32 others[3];
    s32 n;
    s32 menu;
    s32 choice;
    s32 target;
    s32 amount;
    s32 presses;
    s32 com;
    s32 i;

    (void)bell;
    Boo2Appear(player);
    if (BoardPlayerCoinsGet(player) < 5) {
        Item2Say(Item2MesGet(0x6B6), BOO2_FACE(), 0, 0);
        Boo2Vanish();
        Boo2Kill();
        return 0;
    }
    for (n = 0, i = 0; i < 4; i++) {
        if (i != player) {
            others[n++] = i;
        }
    }
    while (1) {
        enable[0] = enable[1] = FALSE;
        for (i = 0; i < 3; i++) {
            if (BoardPlayerCoinsGet(others[i]) > 0) {
                enable[0] = TRUE;
            }
            if (GWStarsGet(others[i]) > 0) {
                enable[1] = TRUE;
            }
        }
        if (BowserModeBooVault() > 0) {
            enable[1] = TRUE; /* Bowser Mode: the Stars in his vault */
        }
        enable[1] = enable[1] && BoardPlayerCoinsGet(player) >= 50 && GWStarsGet(player) < 99;
        com = enable[1] ? 1 : enable[0] ? 0 : 2;
        BoardWinCreateChoice(2, Item2MesGet(0x6B5), BOO2_FACE(), GWPlayer[player].com ? com : 0);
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
            Item2Say(Item2MesGet(0x6B7), BOO2_FACE(), 0, 0);
            Boo2Vanish();
            Boo2Kill();
            return 0;
        }
        if (menu == 1 && BowserModeBooVault() > 0) {
            choice = 0; /* Bowser Mode (v17z90's rule): out of Bowser's vault, so nobody has to be picked */
            break;
        }
        /* 0x6B8: steal from whom (the three rivals, View Map) */
        while (1) {
            com = 0;
            target = Boo2ComTarget(player, menu == 1);
            for (i = 0; i < 3; i++) {
                enable[i] = (menu == 0) ? BoardPlayerCoinsGet(others[i]) > 0 : GWStarsGet(others[i]) > 0;
                if (others[i] == target) {
                    com = i;
                }
            }
            BoardWinCreateChoice(2, Item2MesGet(0x6B8), BOO2_FACE(), GWPlayer[player].com ? com : 0);
            for (i = 0; i < 3; i++) {
                BoardWinInsertMesSet(BoardPlayerGetCharMess(others[i]), i);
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
            if (choice == 3) {
                BoardViewMapExec(player);
                continue;
            }
            break;
        }
        if (choice < 0 || choice > 2) {
            continue; /* B: back to Boo's question */
        }
        break;
    }
    target = others[choice];
    amount = (menu == 0) ? 5 : 50;
    for (i = 0; i < amount; i++) {
        BoardPlayerCoinsAdd(player, -1);
        HuAudFXPlay(0xE);
        HuPrcSleep((amount >= 20) ? 1 : 3);
    }
    HuAudFXPlay(0xF);
    HuPrcSleep(30);
    if (menu == 1) {
        if (BowserModeBooVault() > 0) {
            BowserModeBooVaultSteal(player);
        }
        else {
            Boo2GoTo(target);
            Boo2Grab(target);
            BoardPlayerStarsAdd(target, -1);
        }
        Boo2GoTo(player);
        BoardPlayerStarsAdd(player, 1);
        Item2Say(Item2MesGet(0x6B9), BOO2_FACE(), 0, 0);
        Boo2Vanish();
        Boo2Kill();
        return 1;
    }
    Boo2GoTo(target);
    Item2SePlay(ITEM2_SE_BOO_MASH);
    Item2Say(Item2MesGet(0x6BA), -1, BoardPlayerGetCharMess(target), 0);
    presses = Boo2Mash(target);
    amount = Boo2CoinsGet(presses);
    Boo2Grab(target);
    boo2NumText[0] = 0;
    if (amount >= BoardPlayerCoinsGet(target)) {
        amount = BoardPlayerCoinsGet(target);
        OrbTextNumCat(boo2NumText, sizeof(boo2NumText), amount);
        Item2Say(Item2MesGet(0x6BF), BOO2_FACE(), PPC_MES_PTR(boo2NumText), 0);
    }
    else {
        OrbTextNumCat(boo2NumText, sizeof(boo2NumText), amount);
        Item2Say(Boo2LineGet(amount), BOO2_FACE(), PPC_MES_PTR(boo2NumText), 0);
    }
    for (i = 0; i < amount; i++) {
        BoardPlayerCoinsAdd(target, -1);
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(7);
        HuPrcSleep(3);
    }
    HuAudFXPlay(0xF);
    Boo2Vanish();
    Boo2Kill();
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(45);
    BoardPlayerIdleSet(player);
    return amount;
}

/* ---- the items -------------------------------------------------------------------------------- */

static s32 Item2HeldCount(s32 player)
{
    return (GWPlayer[player].items[0] != -1) ? 1 : 0;
}

/* swap two players' places: the screen fades, both change spaces */
static void Item2PlaceSwap(s32 a, s32 b)
{
    Vec posA;
    Vec posB;
    s16 spaceA = GWPlayer[a].space_curr;
    s16 spaceB = GWPlayer[b].space_curr;

    Item2SePlay(ITEM2_SE_WARP);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, spaceA, &posA);
    BoardSpacePosGet(0, spaceB, &posB);
    GWPlayer[a].space_curr = spaceB;
    GWPlayer[b].space_curr = spaceA;
    GWPlayer[a].space_prev = -1;
    GWPlayer[b].space_prev = -1;
    BoardPlayerPosSetV(a, &posB);
    BoardPlayerPosSetV(b, &posA);
    BoardCameraTargetPlayerSet(a);
    BoardCameraMotionWait();
    Item2SePlay(ITEM2_SE_WARP);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* D_800CC010[2]: a random rival who holds an item; you can't choose (0x1FD) */
static BOOL Item2PlunderUse(s32 player)
{
    s32 cand[3];
    s32 n = 0;
    s32 target;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && Item2HeldCount(i) > 0) {
            cand[n++] = i;
        }
    }
    if (n == 0) {
        Item2Say(Item2MesGet(0x1E3), -1, 0, 0);
        return TRUE;
    }
    target = cand[BoardRandMod(n)];
    Item2SePlay(ITEM2_SE_PLUNDER);
    HuPrcSleep(30);
    GWPlayer[player].items[0] = (s8)BoardPlayerItemRemove(target, 0);
    BoardItemStatusKill(player);
    Item2SePlay(ITEM2_SE_ITEM_GET);
    Item2Say(Item2MesGet(0x1E2), -1, BoardPlayerGetCharMess(target), BoardPlayerGetCharMess(player));
    return TRUE;
}

/* D_800CC010[5]: switch places with a random rival; you can't choose whom (0x200) */
static BOOL Item2WarpUse(s32 player)
{
    s32 target;

    do {
        target = (s32)BoardRandMod(4);
    } while (target == player);
    Item2PlaceSwap(player, target);
    Item2Say(Item2MesGet(0x1E5), -1, BoardPlayerGetCharMess(player), BoardPlayerGetCharMess(target));
    return TRUE;
}

/* D_800CC010[9] + hook 1: the Mushroom Genie (0x1E9, 0x1EA) flies you to the Star (MP2: to Toad) */
static BOOL Item2LampUse(s32 player)
{
    s32 star;
    Vec pos;

    Item2SePlay(ITEM2_SE_GENIE);
    Item2Say(Item2MesGet(0x1E9), -1, 0, 0);
    Item2Say(Item2MesGet(0x1EA), -1, 0, 0);
    star = BoardSpaceStarGetCurr();
    if (star <= 0) {
        return TRUE;
    }
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, star, &pos);
    GWPlayer[player].space_prev = -1;
    GWPlayer[player].space_curr = star;
    BoardPlayerPosSetV(player, &pos);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    BoardStarExec(player, star);
    return TRUE;
}

/* ui.c ItemUseProc: MP2 has one item, so choosing Item uses it (no list). TRUE: used inside (*used = it;
   roll.c reads the dice from it). FALSE with *used = 10: MP4's Bowser Suit runs. FALSE with -1: nothing. */
/* ---- the Dueling Glove (MP2 ovl 0x44 func_80106050): pick a rival and a wager, then a duel minigame (a
 *      ported MP7 / MP3 duel: MP2's own duels are not ported); the turn goes on after it (board/battle.c) ---- */
static const s32 glove2Wager[6] = { 1, 5, 10, 20, 30, 50 };  /* D_80108D00 */
static const s32 glove2Turn[4] = { 11, 21, 36, 46 };         /* D_80108D18: a step more each time the turn passes one */
static char glove2Text[320];
static s8 glove2Pot;

static void Glove2Cat(const char *src)
{
    s32 n = strlen(glove2Text);

    while (*src && n < (s32)sizeof(glove2Text) - 1) {
        glove2Text[n++] = (*src == ' ') ? 0x10 : *src;
        src++;
    }
    glove2Text[n] = 0;
}

static s32 Glove2Pick(s32 player)
{
    Vec pos[3];
    s32 who[3];
    s32 com = 0;
    s32 best = -1;
    s32 n = 0;
    s32 i;
    s32 pick;

    glove2Text[0] = 0;
    Glove2Cat("\x0BPick your enemy\xC2\xFF");
    Item2Say(PPC_MES_PTR(glove2Text), -1, 0, 0);
    for (i = 0; i < 4; i++) {
        if (i == player) {
            continue;
        }
        BoardStatusPosGet(i, &pos[n]);
        pos[n].z = 0.0f;
        if (BoardPlayerCoinsGet(i) > best) { /* a CPU picks the rival with the most Coins */
            best = BoardPlayerCoinsGet(i);
            com = n;
        }
        who[n++] = i;
    }
    BoardPickerCreate(player, 3, pos, GWPlayer[player].com ? com : -1);
    BoardPickerBackFlagSet(0);
    while (!BoardPickerDoneCheck()) {
        HuPrcVSleep();
    }
    pick = BoardPickerChoiceGet();
    return who[(pick >= 0 && pick < 3) ? pick : 0];
}

static s32 Glove2Wager(s32 player, s32 rival)
{
    char num[12];
    s32 cap = BoardPlayerCoinsGet(player);
    s32 n = 1;
    s32 choice;
    s32 i;

    if (BoardPlayerCoinsGet(rival) < cap) {
        cap = BoardPlayerCoinsGet(rival);
    }
    for (i = 0; i < 4 && GWSystem.turn >= glove2Turn[i]; i++) {
        n++;
    }
    n++;
    while (n > 1 && glove2Wager[n - 1] > cap) {
        n--;
    }
    while (1) {
        glove2Text[0] = 0;
        Glove2Cat("\x0B" "Choose the number of Coins\x0Ayou will duel for\x85");
        for (i = 0; i < n; i++) {
            Glove2Cat("\x0A\x0C\x0C\x0C\x0C\x0F" "Play for ");
            num[0] = 0;
            OrbTextNumCat(num, sizeof(num), (glove2Wager[i] < cap) ? glove2Wager[i] : cap);
            Glove2Cat(num);
            Glove2Cat((glove2Wager[i] == 1 || cap == 1) ? " Coin" : " Coins");
        }
        BoardWinCreateChoice(2, (uintptr_t)glove2Text, -1, n - 1);
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice >= 0 && choice < n) {
            return (glove2Wager[choice] < cap) ? glove2Wager[choice] : cap;
        }
    }
}

/* the item: FALSE = not used (no Coins / no duel), else the board is left for the duel and this never returns */
static BOOL Item2GloveUse(s32 player)
{
    s32 rival;
    s32 wager;
    s32 idx = Mp7GloveDuelRow();
    s32 i;

    if (idx < 0) {
        return FALSE;
    }
    if (BoardPlayerCoinsGet(player) <= 0) {
        Item2Say(Item2MesGet(0x210), -1, 0, 0);
        return FALSE;
    }
    BoardPlayerItemRemove(player, 0);
    Item2SePlay(ITEM2_SE_ITEM_USE);
    HuPrcSleep(20);
    rival = Glove2Pick(player);
    if (BoardPlayerCoinsGet(rival) <= 0) {
        Item2Say(Item2MesGet(0x211), -1, 0, 0);
        return TRUE; /* MP2: the glove is spent, the turn goes on */
    }
    wager = Glove2Wager(player, rival);
    Item2Say(Item2MesGet(0x214), -1, 0, 0);
    for (i = 0; i < wager; i++) { /* both players put the wager in the pot */
        BoardPlayerCoinsAdd(player, -1);
        BoardPlayerCoinsAdd(rival, -1);
        HuAudFXPlay(0xE);
        HuPrcSleep((wager >= 20) ? 1 : 3);
    }
    HuAudFXPlay(0xF);
    glove2Pot = (s8)wager;
    HuAudFXPlay(0x34A);
    omVibrate(player, 12, 6, 6);
    Item2Say(Item2MesGet(0x20F), -1, 0, 0);
    Mp7GloveDuelStart(player, rival, idx);
    while (1) {
        HuPrcVSleep(); /* the board is being killed for the minigame */
    }
    return TRUE;
}

/* board/battle.c, back on the board: the pot goes to the winner (0x215), a draw gives it back (0x216) */
void Item2GloveDuelResult(s32 player, s32 rival, s32 winner)
{
    char num[12];
    s32 wager = glove2Pot;
    s32 i;

    glove2Pot = 0;
    num[0] = 0;
    OrbTextNumCat(num, sizeof(num), wager);
    if (winner < 0) {
        BoardWinCreate(2, Item2MesGet(0x216), -1);
        BoardWinInsertMesSet((uintptr_t)num, 0);
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        for (i = 0; i < wager; i++) {
            BoardPlayerCoinsAdd(player, 1);
            BoardPlayerCoinsAdd(rival, 1);
            HuAudFXPlay(7);
            HuPrcSleep((wager >= 20) ? 1 : 3);
        }
        return;
    }
    BoardWinCreate(2, Item2MesGet(0x215), -1);
    BoardWinInsertMesSet(BoardPlayerGetCharMess(winner), 0);
    BoardWinInsertMesSet((uintptr_t)num, 1);
    BoardWinInsertMesSet(BoardPlayerGetCharMess(winner), 2);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    for (i = 0; i < wager * 2; i++) {
        BoardPlayerCoinsAdd(winner, 1);
        HuAudFXPlay(7);
        HuPrcSleep((wager >= 10) ? 1 : 3);
    }
    HuAudFXPlay(0xF);
}

BOOL Item2SelectExec(s32 player, s32 *used)
{
    s32 item = GWPlayer[player].items[0];
    s32 id = ITEM2_OF_ITEM(item);
    BOOL done;

    *used = -1;
    if (id < 0) {
        return FALSE;
    }
    switch (id) {
        case ITEM2_SKELETON_KEY:
            Item2Say(Item2MesGet(0x1DF), Item2WinPortrait(ITEM2_PORTRAIT_GATE), 0, 0);
            return FALSE;
        case ITEM2_BOWSER_BOMB:
            Item2Say(Item2MesGet(0x1E4), -1, 0, 0);
            return FALSE;
        case ITEM2_DUELING_GLOVE:
            if (!Item2GloveUse(player)) {
                return FALSE;
            }
            BoardItemStatusKill(player);
            return FALSE; /* the rival had no Coins: the glove is spent, nothing else happens */
        case ITEM2_BOWSER_SUIT:
            BoardPlayerItemRemove(player, 0);
            Item2SePlay(ITEM2_SE_ITEM_USE);
            HuPrcSleep(20);
            Item2SePlay(ITEM2_SE_SUIT);
            Item2Say(Item2MesGet(0x1E6), -1, 0, 0);
            *used = 10; /* BOARD_ITEM_BOWSER_SUIT: MP4's suit, MP2's rule */
            return FALSE;
    }
    BoardPlayerItemRemove(player, 0);
    Item2SePlay(ITEM2_SE_ITEM_USE); /* func_8010CFCC: the item pops up over the user */
    HuPrcSleep(20);
    switch (id) {
        case ITEM2_MUSHROOM:
        case ITEM2_GOLDEN_MUSHROOM:
            omVibrate(player, 12, 4, 2);
            HuPrcSleep(15);
            done = TRUE;
            break;
        case ITEM2_PLUNDER_CHEST:
            done = Item2PlunderUse(player);
            break;
        case ITEM2_WARP_BLOCK:
            done = Item2WarpUse(player);
            break;
        case ITEM2_BOO_BELL:
            BoardCameraTargetPlayerSet(player);
            BoardCameraMotionWait();
            Item2BooExec(player, TRUE);
            done = TRUE;
            break;
        case ITEM2_MAGIC_LAMP:
            done = Item2LampUse(player);
            break;
        default:
            done = FALSE;
            break;
    }
    if (!done) {
        GWPlayer[player].items[0] = (s8)item;
        BoardItemStatusKill(player);
        return FALSE;
    }
    *used = item;
    return TRUE;
}

/* com.c ChooseUseItem: does a CPU use its MP2 item before rolling (-1: no). MP2's CPUs use the dice items and
   the lamp at once, the chest when a rival holds something, the bell with coins to pay Boo, the suit always,
   and keep the Warp Block half the time. */
s32 Item2ComUseGet(s32 player)
{
    s32 item = GWPlayer[player].items[0];
    s32 i;

    switch (ITEM2_OF_ITEM(item)) {
        case ITEM2_MUSHROOM:
        case ITEM2_GOLDEN_MUSHROOM:
        case ITEM2_BOWSER_SUIT:
            return item;
        case ITEM2_MAGIC_LAMP:
            return (BoardSpaceStarGetCurr() > 0 && BoardPlayerCoinsGet(player) >= 20) ? item : -1;
        case ITEM2_PLUNDER_CHEST:
            for (i = 0; i < 4; i++) {
                if (i != player && Item2HeldCount(i) > 0) {
                    return item;
                }
            }
            return -1;
        case ITEM2_BOO_BELL:
            return (BoardPlayerCoinsGet(player) >= 5) ? item : -1;
        case ITEM2_WARP_BLOCK:
            return BoardRandMod(2) ? item : -1;
        case ITEM2_DUELING_GLOVE:
            if (BoardPlayerCoinsGet(player) < 10 || !Mp7GloveDuelExists()) {
                return -1;
            }
            for (i = 0; i < 4; i++) {
                if (i != player && BoardPlayerCoinsGet(i) >= 10) {
                    return item;
                }
            }
            return -1;
    }
    return -1;
}
