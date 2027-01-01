/* Mario Party 4 Deluxe items: what each item does (Kyle 2026-12-16), see include/game/board/itemdx.h.
 *
 * Read from Deluxe's ItemProcess hook #084 (mp4dx-port/b3-027-084-use-and-duel.md), the CPU target hook #129
 * (b3-129-120-184-183-030.md) and the item hooks #060 #096 #131 #133 (b3-small-hooks.md):
 *   - Mega / Super Mini / Super Mega Mushroom, Mushroom, Golden Mushroom, Plus Block add Dice Blocks (status +0)
 *     and cancel the statuses that fight them (ItemDxStatusClear); the roll rules are in roll.c / itemdx.c
 *   - Barter Box and Gaddbrush run MP4's Swap Card, Super Warp Pipe its Warp Pipe and Plunder Chest its Item Bag
 *     (item.c ItemProcess: ItemDxRunAs), with the target chosen here; Swap Card and Warp Pipe pick a random rival
 *     with no roulette (#060)
 *   - the others run here, on MP4's own board scenes: Bowser (BoardBowserExec), the Hidden Block (BoardBlockExec),
 *     Reversal of Fortune (BoardFortuneExec), the shop (BoardShopRemoteExec), the warp (BoardWarpDxExec)
 * The Warp Block goes through the Warp Pipe scene for one player (DxPipeTo), as in Deluxe. */
#include "game/board/itemdx.h"
#include "game/audio.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/objsub.h"
#include "game/board/audio.h"
#include "game/board/bowser.h"
#include "game/board/com.h"
#include "game/board/fortune.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/shop.h"
#include "game/board/space.h"
#include "game/board/window.h"
#include "game/board/view.h"
#include "game/board/model.h"
#include "game/chrman.h"
#include "game/wipe.h"
#include "ext_math.h"
#include "dolphin/os.h"

void BoardWarpDxExec(s32 player, s32 space); /* warp.c */
void BoardItemBagItemSet(s16 *items);       /* item.c */
s32 BoardBlockExec(s32 player);             /* block.c */

#define ITEMDX_FX_STATUS 303 /* the hit sound of a status item (PlayerFX 303) */

static s8 dxUser = -1;
static s8 dxUseId = -1;
static s8 dxPlunderOn;
static s8 dxPlunderTarget = -1;
static s8 dxPlunderSlot = -1;

/* ---- helpers ----------------------------------------------------------------------------------- */

static void DxSay(u32 mes, s32 portrait)
{
    BoardWinCreate(2, mes, portrait);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static BOOL DxHolds(s32 player, s32 id)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (ITEMDX_OF_ITEM(GWPlayer[player].items[i]) == id) {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 DxHeld(s32 player)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] != -1) {
            n++;
        }
    }
    return n;
}

static s32 DxRandomRival(s32 player, BOOL needItems)
{
    s32 list[4];
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player && (!needItems || DxHeld(i) > 0)) {
            list[n++] = i;
        }
    }
    if (n == 0) {
        if (needItems) {
            return DxRandomRival(player, FALSE);
        }
        return (player + 1) & 3;
    }
    return list[BoardRandMod(n)];
}

static void DxStatusHit(s32 player)
{
    PlayerFXPlay(player, ITEMDX_FX_STATUS);
    omVibrate(player, 12, 4, 2);
}

/* ---- #129: the CPU's target ---------------------------------------------------------------------- */

static BOOL DxBarterTest(s32 p, s32 test)
{
    s32 a = ITEMDX_OF_ITEM(GWPlayer[p].items[0]);
    s32 b = ITEMDX_OF_ITEM(GWPlayer[p].items[1]);
    s32 c = ITEMDX_OF_ITEM(GWPlayer[p].items[2]);

    switch (test) {
        case 0:
            return DxHolds(p, ITEMDX_LAMP);
        case 1:
            return DxHolds(p, ITEMDX_LIGHT) && ItemDxRankGet(p) == 0;
        case 2:
            return DxHolds(p, ITEMDX_BLOCK_CARD) || DxHolds(p, ITEMDX_BARTER_BOX) || DxHolds(p, ITEMDX_SUPER_PIPE)
                || DxHolds(p, ITEMDX_CHANCE_CHARM);
        case 3:
            return DxHolds(p, ITEMDX_BAG);
        case 4:
            return DxHolds(p, ITEMDX_BOOBALL);
        case 5:
            return DxHolds(p, ITEMDX_GOLDEN_MUSHROOM) || DxHolds(p, ITEMDX_LIGHT);
        case 6:
            return DxHolds(p, ITEMDX_SWAP) || DxHolds(p, ITEMDX_PLUNDER_CHEST) || DxHolds(p, ITEMDX_REVERSE);
        case 7:
            return a == ITEMDX_REVERSE || a == ITEMDX_WACKY_WATCH || b == ITEMDX_REVERSE || c == ITEMDX_REVERSE
                || c == ITEMDX_WACKY_WATCH || DxHolds(p, ITEMDX_MEGA_SUPER);
    }
    return FALSE;
}

/* Slow Block: the steps to the next space of type 4..8 along the first links, at most 4 (the roll is this + 1) */
static s32 DxSlowSteps(s32 player)
{
    s32 space = GWPlayer[player].space_curr;
    s32 n;
    s32 type;
    BoardSpace *s;

    for (n = 0; n < 4; n++) {
        s = BoardSpaceGet(0, space);
        if (s == NULL || s->link_cnt == 0) {
            break;
        }
        space = s->link[0];
        type = BoardSpaceTypeGet(0, space) & 0xFF;
        if (type >= 4 && type <= 8) {
            break;
        }
    }
    return n;
}

s32 ItemDxComTarget(s32 player, s32 id)
{
    s32 test;
    s32 p;

    switch (id) {
        case ITEMDX_BOWSER_PHONE:
            return (BoardPlayerCoinsGet(player) == 0) ? player : DxRandomRival(player, FALSE);
        case ITEMDX_MINUS_BLOCK:
        case ITEMDX_POISON:
            return DxRandomRival(player, FALSE);
        case ITEMDX_SPEED_BLOCK:
        case ITEMDX_REVERSE:
            return player;
        case ITEMDX_SLOW_BLOCK:
            return DxSlowSteps(player);
        case ITEMDX_SUPER_PIPE:
            p = ItemDxTarget();
            return (p >= 0 && p < 4 && p != player) ? p : DxRandomRival(player, FALSE);
        case ITEMDX_BARTER_BOX:
        case ITEMDX_PLUNDER_CHEST:
            for (test = 0; test < 8; test++) {
                for (p = 0; p < 4; p++) {
                    if (p != player && DxBarterTest(p, test)) {
                        return p;
                    }
                }
            }
            return (player != 3) ? 3 : 2;
        case ITEMDX_FLY_GUY:
            return DxRandomRival(player, FALSE);
    }
    return -1;
}

/* ---- the pickers (Deluxe's ItemGetTarget with its own lines 55:122 / 55:123) ---------------------- */

/* "Who will you use this on?": the four players; others = only a rival can be picked */
static s32 DxPickPlayer(s32 player, s32 id, BOOL others)
{
    s32 com = 0;
    s32 choice;
    s32 i;

    if (GWPlayer[player].com) {
        com = ItemDxComTarget(player, id);
        if (com < 0 || com > 3 || (others && com == player)) {
            com = DxRandomRival(player, FALSE);
        }
    }
    else if (others && player == 0) {
        com = 1;
    }
    BoardWinCreateChoice(2, MAKE_MESSID(55, 122), -1, com);
    for (i = 0; i < 4; i++) {
        BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
    }
    if (others) {
        BoardWinChoiceDisable(player);
    }
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    choice = BoardWinChoiceGet();
    if (choice < 0 || choice > 3 || (others && choice == player)) {
        choice = (GWPlayer[player].com) ? com : DxRandomRival(player, FALSE);
    }
    return choice;
}

/* Slow Block: the roll 1-5 */
static s32 DxPickRoll(s32 player)
{
    s32 com = GWPlayer[player].com ? ItemDxComTarget(player, ITEMDX_SLOW_BLOCK) : 0;
    s32 choice;

    BoardWinCreateChoice(2, MAKE_MESSID(55, 123), -1, com);
    if (GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    choice = BoardWinChoiceGet();
    if (choice < 0 || choice > 4) {
        choice = com;
    }
    return choice + 1;
}

/* ---- item.c ItemProcess --------------------------------------------------------------------------- */

static void ItemDxUseProc(void)
{
    ItemDxUseExec(dxUser, dxUseId);
    HuPrcEnd();
}

/* #084 start: returns the scene to run, NULL = MP4's own (item.c then runs ItemDxRunAs(item)) */
void (*ItemDxProcessStart(s32 player, s32 item))(void)
{
    s32 id = ITEMDX_OF_ITEM(item);
    s32 target;
    s32 slot;
    s32 n;
    s16 bag[3];

    if (ItemDxSt(player, ITEMDX_ST_DIP) > 0) {
        ItemDxSt(player, ITEMDX_ST_DIP)--;
    }
    dxUser = player;
    dxUseId = id;
    dxPlunderOn = 0;
    switch (id) {
        case ITEMDX_MEGA:
        case ITEMDX_MINI_SUPER:
            ItemDxSt(player, ITEMDX_ST_DICE) += 1;
            ItemDxStatusClear(player);
            return NULL;
        case ITEMDX_MEGA_SUPER:
            ItemDxSt(player, ITEMDX_ST_DICE) += 2;
            ItemDxStatusClear(player);
            return NULL;
        case ITEMDX_BARTER_BOX:
        case ITEMDX_SUPER_PIPE:
            ItemDxTarget() = DxPickPlayer(player, id, TRUE);
            return NULL;
        case ITEMDX_PLUNDER_CHEST:
            target = DxPickPlayer(player, id, TRUE);
            ItemDxTarget() = target;
            bag[0] = bag[1] = bag[2] = -1;
            n = DxHeld(target);
            dxPlunderTarget = target;
            dxPlunderSlot = -1;
            if (n > 0) {
                slot = BoardRandMod(n);
                dxPlunderSlot = slot;
                bag[0] = GWPlayer[target].items[slot];
            }
            dxPlunderOn = 1;
            BoardItemBagItemSet(bag);
            return NULL;
        case ITEMDX_GADDBRUSH:
        case ITEMDX_DOUBLE_STAR:
            return NULL;
    }
    if (id >= ITEMDX_MP4_MAX && id < ITEMDX_MAX) {
        return ItemDxUseProc;
    }
    return NULL;
}

/* the MP4 item scene a Deluxe item runs (item.c itemFuncTbl index) */
s32 ItemDxRunAs(s32 item)
{
    switch (ITEMDX_OF_ITEM(item)) {
        case ITEMDX_BARTER_BOX:
        case ITEMDX_GADDBRUSH:
            return ITEMDX_SWAP;
        case ITEMDX_SUPER_PIPE:
            return ITEMDX_PIPE;
        case ITEMDX_PLUNDER_CHEST:
            return ITEMDX_BAG;
        case ITEMDX_DOUBLE_STAR:
            return ITEMDX_LIGHT;
    }
    return (item >= 0 && item < ITEMDX_MP4_MAX) ? item : ITEMDX_BAG;
}

/* #060: the Swap Card / Warp Pipe roulette is gone: a random rival (Gaddbrush: one holding items), Barter Box and
   Super Warp Pipe the one picked */
s32 ItemDxWheelTarget(s32 player)
{
    s32 t;

    switch (dxUseId) {
        case ITEMDX_BARTER_BOX:
        case ITEMDX_SUPER_PIPE:
            t = ItemDxTarget();
            if (t >= 0 && t < 4 && t != player) {
                return t;
            }
            break;
        case ITEMDX_GADDBRUSH:
            return DxRandomRival(player, TRUE);
    }
    return DxRandomRival(player, FALSE);
}

/* #133 Gaddbrush: the user's items go, the rival's are painted over (a Gaddbrush, Wacky Watch or Barter Box copied
   becomes a Mushroom); TRUE = done, item.c skips the Swap Card trade */
BOOL ItemDxSwapExchange(s32 player, s32 target)
{
    s8 copy[3];
    s32 id;
    s32 i;

    if (dxUseId != ITEMDX_GADDBRUSH) {
        return FALSE;
    }
    for (i = 0; i < 3; i++) {
        copy[i] = GWPlayer[target].items[i];
    }
    for (i = 0; i < 3; i++) {
        BoardPlayerItemRemove(player, 0);
    }
    for (i = 0; i < 3; i++) {
        if (copy[i] == -1) {
            continue;
        }
        id = ITEMDX_OF_ITEM(copy[i]);
        if (id == ITEMDX_GADDBRUSH || id == ITEMDX_WACKY_WATCH || id == ITEMDX_BARTER_BOX) {
            id = ITEMDX_MUSHROOM;
        }
        BoardPlayerItemAdd(player, (id >= 0) ? ITEMDX_ITEM(id) : copy[i]);
    }
    return TRUE;
}

/* #096: an Item Bag's item (GWPlayer.items[] value) */
s32 ItemDxBagRandom(void)
{
    return ITEMDX_ITEM(ItemDxBagItemGet(TRUE));
}

/* #131: the Plunder Chest takes one item (none if the rival has none) */
s32 ItemDxBagCount(s32 player, s32 count)
{
    (void)player;
    if (dxPlunderOn) {
        return (dxPlunderSlot >= 0) ? 1 : 0;
    }
    return count;
}

void ItemDxBagGive(s32 player, s32 item)
{
    (void)player;
    (void)item;
    if (dxPlunderOn && dxPlunderSlot >= 0) {
        BoardPlayerItemRemove(dxPlunderTarget, dxPlunderSlot);
        dxPlunderOn = 0;
    }
}

/* ---- the new items ------------------------------------------------------------------------------- */

static void DxPhone(s32 player)
{
    s32 target = DxPickPlayer(player, ITEMDX_BOWSER_PHONE, FALSE);

    BoardCameraBackup();
    BoardCameraTargetPlayerSet(target);
    BoardCameraMotionWait();
    BoardBowserExec(target, GWPlayer[target].space_curr);
    BoardCameraRestore();
    BoardCameraTargetPlayerSet(player);
    BoardCameraViewSet(2);
    BoardCameraMotionWait();
}

/* Wacky Watch: five turns are left after this one, the last-five music, line 55:121 */
static void DxWatch(s32 player)
{
    (void)player;
    if ((s32)GWSystem.turn < (s32)GWSystem.max_turn - 5) {
        GWSystem.turn = GWSystem.max_turn - 5;
    }
    BoardMusStart(0, 10, 0x7F, 0);
    DxSay(MAKE_MESSID(55, 121), -1);
}

/* the Skeleton Key from the menu (55:128): keep it (the key comes back and the item use is given back, 55:129)
   or not (55:130) */
static void DxKey(s32 player)
{
    s32 choice;

    BoardWinCreateChoice(2, MAKE_MESSID(55, 128), -1, 0);
    if (GWPlayer[player].com) {
        BoardComKeySetLeft();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    choice = BoardWinChoiceGet();
    if (choice == 0) {
        BoardPlayerItemAdd(player, ITEMDX_ITEM(ITEMDX_KEY));
        ItemDxSt(player, ITEMDX_ST_DIP) += 1;
        DxSay(MAKE_MESSID(55, 129), -1);
    }
    else {
        DxSay(MAKE_MESSID(55, 130), -1);
    }
}

/* #183/#184: the Skeleton Key lets a player of normal size into a Mini-Pipe (55:124, asked at the junction beside
   it) or an item minigame (55:126, asked on its space). A CPU says yes, except beside Bowser's Gnarly Party's pipe
   at space 102 while the Star is at 96. Once used it holds for the rest of the turn (ItemDxTurnStart clears it). */
BOOL ItemDxKeyAsk(s32 player, BOOL junction)
{
    s32 slot;
    s32 choice;

    if (!ItemDxOn()) {
        return FALSE;
    }
    if (ItemDxPipeOpen(player)) {
        return TRUE;
    }
    for (slot = 0; slot < 3; slot++) {
        if (GWPlayer[player].items[slot] == ITEMDX_ITEM(ITEMDX_KEY)) {
            break;
        }
    }
    if (slot >= 3) {
        return FALSE;
    }
    BoardPlayerIdleSet(player);
    while (1) {
        BoardWinCreateChoice(2, MAKE_MESSID(55, junction ? 124 : 126), -1, 0);
        if (GWPlayer[player].com) {
            if (junction && GWBoardGet() == BOARD_ID_MAIN6 && GWPlayer[player].space_curr == 102 && BoardSpaceStarGetCurr() == 96) {
                BoardComKeySetDown();
            }
            else {
                BoardComKeySetLeft();
            }
        }
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        HuPrcVSleep();
        if (!junction || choice != 2) {
            break;
        }
        BoardViewOverheadExec(player);
    }
    if (choice != 0) {
        DxSay(MAKE_MESSID(55, 129), -1);
        return FALSE;
    }
    ItemDxSt(player, ITEMDX_ST_KEY) = 1;
    DxSay(MAKE_MESSID(55, junction ? 125 : 127), -1);
    BoardPlayerItemRemove(player, slot);
    return TRUE;
}

BOOL ItemDxPipeOpen(s32 player)
{
    return ItemDxOn() && ItemDxSt(player, ITEMDX_ST_KEY) == 1;
}

void ItemDxJunctionKey(s32 player)
{
    BoardSpace *space;
    s32 i;

    if (!ItemDxOn() || BoardPlayerSizeGet(player) != 0 || GWPlayer[player].bowser_suit) {
        return; /* a mini player walks in anyway, a mega one or the Bowser Suit doesn't fit */
    }
    space = BoardSpaceGet(0, GWPlayer[player].space_curr);
    if (space == NULL) {
        return;
    }
    for (i = 0; i < space->link_cnt; i++) {
        if (BoardSpaceFlagGet(0, space->link[i]) & 0x20000000) {
            ItemDxKeyAsk(player, TRUE);
            return;
        }
    }
}

BOOL ItemDxMgSpaceKey(s32 player, s32 space)
{
    static const s16 mgSpace[6] = { 5, 113, 19, 99, 94, 101 }; /* #183's own list, MP4's six boards */
    s32 board = GWBoardGet() - BOARD_ID_MAIN1;

    if (!ItemDxOn() || BoardPlayerSizeGet(player) != 0) {
        return FALSE;
    }
    if (!GWBoardCustomGet() && board >= 0 && board < 6 && space != mgSpace[board]) {
        return FALSE;
    }
    return ItemDxKeyAsk(player, FALSE);
}

/* item.c ExecItemPipe for one player (the Warp Block, #084 id 26 + ExecItemPipe's hooks): a pipe grows under the
   player, they sink into it, and come out of a pipe at 'space'. Heights, times and sounds are ExecItemPipe's. */
static void DxPipeTo(s32 player, s32 space)
{
    BOOL dkF = GWPlayer[player].character == 5; /* Donkey Kong doesn't fit the pipe: he shrinks on the way in */
    s16 pipe;
    float size = 1.0f;
    float speed;
    float t;
    float top;
    Vec scale;
    Vec pos;
    Vec to;
    Vec step;
    s32 arrived;
    s32 i;

    HuAudFXPlay(0x350);
    pipe = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 114), NULL, 0); /* the Warp Pipe item */
    BoardModelLayerSet(pipe, 2);
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &pos);
    BoardModelPosSetV(pipe, &pos);
    scale.x = scale.z = 2.0f;
    scale.y = 0.0f;
    BoardModelScaleSetV(pipe, &scale);
    BoardPlayerPosGet(player, &pos);
    HuAudFXPlay(0x318);
    for (i = 0; i < 60; i++) {
        scale.y += 2.0f / 60.0f;
        BoardModelScaleSetV(pipe, &scale);
        pos.y += 200.0f / 60.0f;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    HuAudFXPlay(0x35A);
    omVibrate(player, 12, 4, 2);
    top = pos.y;
    for (speed = 5.0f; top - pos.y < 300.0f; speed *= 1.08f) {
        pos.y -= speed;
        BoardPlayerPosSetV(player, &pos);
        if (dkF) {
            size = (size > 0.7f) ? size - 0.05f : 0.65f;
            BoardPlayerScaleSet(player, size, size, size);
        }
        HuPrcVSleep();
    }
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    BoardCameraMoveSet(0);
    GWPlayer[player].space_curr = space;
    BoardPlayerMoveAwayStartCurr(space, 1);
    BoardPlayerPosGet(player, &to); /* the player's own spot on the new space */
    BoardSpacePosGet(0, space, &pos);
    BoardModelPosSetV(pipe, &pos);
    pos.y -= 100.0f; /* 200 up on the pipe, 300 down inside it */
    BoardPlayerPosSetV(player, &pos);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
    BoardPlayerMotionStart(player, 4, 0);
    BoardPlayerVoiceEnableSet(player, 4, 0);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    VECSubtract(&to, &pos, &step);
    VECScale(&step, &step, 0.03f);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    PlayerFXPlay(player, 0x122);
    for (t = 0.0f, arrived = 0; arrived < 3; t += 1.0f) {
        arrived = 0;
        if (dkF && t >= 5.0f) {
            size = (size < 0.95f) ? size + 0.05f : 1.0f;
            BoardPlayerScaleSet(player, size, size, size);
        }
        pos.y += 19.0f - t * t / 60.0f;
        if (fabs(pos.x - to.x) <= fabs(step.x)) {
            pos.x = to.x;
            arrived++;
        }
        else {
            pos.x += step.x;
        }
        if (fabs(pos.z - to.z) <= fabs(step.z)) {
            pos.z = to.z;
            arrived++;
        }
        else {
            pos.z += step.z;
        }
        if (pos.y < to.y && 19.0f - t * t / 60.0f < 0.0f) {
            pos.y = to.y;
            arrived++;
        }
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    if (dkF) {
        BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
    }
    CharEffectLayerSet(2);
    BoardPlayerIdleSet(player);
    for (i = 0; i < 45; i++) {
        scale.y -= 2.0f / 45.0f;
        BoardModelScaleSetV(pipe, &scale);
        HuPrcVSleep();
    }
    BoardModelKill(pipe);
    BoardPlayerVoiceEnableSet(player, 4, 1);
}

/* Warp Block: a random space 1..103 that is a space */
static void DxWarpBlock(s32 player)
{
    s32 count = BoardSpaceCountGet(0);
    s32 space;
    s32 tries;

    if (count > 103) {
        count = 103;
    }
    for (tries = 0; tries < 1000; tries++) {
        space = BoardRandMod(count) + 1;
        if (BoardSpaceTypeGet(0, space) > 0 && space != GWPlayer[player].space_curr) {
            break;
        }
    }
    ItemDxWarpSpaceHi() = space >> 8;
    ItemDxWarpSpaceLo() = space & 0xFF;
    DxPipeTo(player, space);
}

/* Fly Guy: the one picked is carried to the user's space */
static void DxFlyGuy(s32 player)
{
    s32 target = DxPickPlayer(player, ITEMDX_FLY_GUY, TRUE);

    BoardCameraBackup();
    if (GWPlayer[target].space_curr != GWPlayer[player].space_curr) {
        BoardWarpDxExec(target, GWPlayer[player].space_curr);
    }
    BoardCameraRestore();
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

BOOL ItemDxUseExec(s32 player, s32 id)
{
    s32 target;
    s32 i;

    switch (id) {
        case ITEMDX_BOWSER_PHONE:
            DxPhone(player);
            break;
        case ITEMDX_MUSHROOM:
            ItemDxSt(player, ITEMDX_ST_DICE) += 1;
            ItemDxStatusClear(player);
            break;
        case ITEMDX_GOLDEN_MUSHROOM:
            ItemDxSt(player, ITEMDX_ST_DICE) += 2;
            ItemDxStatusClear(player);
            break;
        case ITEMDX_BLOCK_CARD:
            BoardBlockExec(player);
            break;
        case ITEMDX_CELL_SHOPPER:
            BoardShopRemoteExec(player);
            break;
        case ITEMDX_CHANCE_CHARM:
            BoardFortuneExec(player, GWPlayer[player].space_curr);
            break;
        case ITEMDX_WACKY_WATCH:
            DxWatch(player);
            break;
        case ITEMDX_KEY:
            DxKey(player);
            break;
        case ITEMDX_WARP_BLOCK:
            DxWarpBlock(player);
            break;
        case ITEMDX_FLY_GUY:
            DxFlyGuy(player);
            break;
        case ITEMDX_PLUS_BLOCK:
            ItemDxSt(player, ITEMDX_ST_DICE) += 1;
            ItemDxSt(player, ITEMDX_ST_PLUS) = 1;
            ItemDxStatusClear(player);
            break;
        case ITEMDX_MINUS_BLOCK:
            target = DxPickPlayer(player, id, FALSE);
            ItemDxSt(target, ITEMDX_ST_MINUS) = 1;
            DxStatusHit(target);
            break;
        case ITEMDX_SPEED_BLOCK:
            target = DxPickPlayer(player, id, FALSE);
            ItemDxSt(target, ITEMDX_ST_SPEED) = (target == player) ? 2 : 1;
            ItemDxSt(target, ITEMDX_ST_POISON) = 0;
            if (target == player) {
                ItemDxSt(player, ITEMDX_ST_MINUS) = 0;
                if (ItemDxSt(player, ITEMDX_ST_REVERSE) != 2) {
                    ItemDxSt(player, ITEMDX_ST_REVERSE) = 0;
                }
            }
            DxStatusHit(target);
            break;
        case ITEMDX_SLOW_BLOCK:
            ItemDxSt(player, ITEMDX_ST_SLOW) = DxPickRoll(player);
            ItemDxStatusClear(player);
            break;
        case ITEMDX_POISON:
            target = DxPickPlayer(player, id, FALSE);
            ItemDxSt(target, ITEMDX_ST_POISON) = 1;
            ItemDxSt(target, ITEMDX_ST_SPEED) = 0;
            DxStatusHit(target);
            break;
        case ITEMDX_POISON_BUNCH:
            for (i = 0; i < 4; i++) {
                if (i != player) {
                    ItemDxSt(i, ITEMDX_ST_POISON) = 1;
                    ItemDxSt(i, ITEMDX_ST_SPEED) = 0;
                    DxStatusHit(i);
                    HuPrcSleep(10);
                }
            }
            break;
        case ITEMDX_DOUBLE_DIP:
            ItemDxSt(player, ITEMDX_ST_DIP) += 2;
            break;
        case ITEMDX_REVERSE:
            target = DxPickPlayer(player, id, FALSE);
            ItemDxSt(target, ITEMDX_ST_REVERSE) = (target == player) ? 2 : 1;
            DxStatusHit(target);
            break;
        case ITEMDX_MYSTERY:
            /* turned into its item when picked (ui.c, #040); a sphere that still gets here is used as one */
            return ItemDxUseExec(player, ItemDxMysteryGet());
        case ITEMDX_SWORDS:
            ItemDxSwordsExec(player);
            break;
        default:
            return FALSE;
    }
    return TRUE;
}

/* ---- Reverse Mushroom (#158): the move goes backwards -------------------------------------------- */

BOOL ItemDxReverseIs(s32 player)
{
    return ItemDxOn() && ItemDxSt(player, ITEMDX_ST_REVERSE) >= 1;
}

#define DX_REV_CLEAR -1

static s32 DxRevSet(s16 *links, s32 a, s32 b)
{
    links[0] = a;
    if (b > 0) {
        links[1] = b;
        return 2;
    }
    return 1;
}

static BOOL DxIn(s32 v, const u8 *set, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++) {
        if (set[i] == v) {
            return TRUE;
        }
    }
    return FALSE;
}

/* the spaces one step back from 'space' (Deluxe's per-board list first, then every space whose first link is this
   one, at most three); DX_REV_CLEAR = the reverse ends here and the move goes on forwards */
s32 ItemDxReverseLinks(s32 player, s16 *links)
{
    static const u8 w06b20[] = { 96, 224, 64, 192 };
    static const u8 w06b65[] = { 32, 160, 0, 128 };
    static const u8 w06b84[] = { 160, 224, 128, 192 };
    static const u8 w06b122[] = { 32, 96, 0, 64 };
    s32 space = GWPlayer[player].space_curr;
    s32 b = GWSystem.board_data[0];
    s32 count;
    s32 n;
    s32 i;
    s32 j;
    BoardSpace *s;

    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_NONE) {
        switch (GWBoardGet()) {
        case 0:
            switch (space) {
                case 34: return DxRevSet(links, 124, 0);
                case 46: case 51: return DxRevSet(links, 123, 0);
                case 107: case 82: return DxRevSet(links, 105, 0);
                case 105: return DxRevSet(links, 104, 0);
                case 52: return DxRevSet(links, 53, 0);
                case 108: case 128: return DX_REV_CLEAR;
                case 121: return DxRevSet(links, 114, 0);
            }
            break;
        case 1:
            switch (space) {
                case 9: return DxRevSet(links, 94, 0);
                case 79: return DxRevSet(links, 78, 0);
                case 87: return DxRevSet(links, 88, 0);
                case 120: case 107: case 111: case 122: return DX_REV_CLEAR;
                case 25: return DxRevSet(links, 26, 0);
            }
            break;
        case 2:
            switch (space) {
                case 33: return DxRevSet(links, 34, 0);
                case 67: case 112: return DX_REV_CLEAR;
                case 78: return DxRevSet(links, 77, 79);
                case 84: return DxRevSet(links, 45, 0);
                case 65: return DxRevSet(links, 64, 0);
                case 61: return DxRevSet(links, 12, 0);
                case 134: return (b != 0) ? DX_REV_CLEAR : DxRevSet(links, 12, 0);
                case 75: return (b != 0) ? DxRevSet(links, 74, 0) : DxRevSet(links, 74, 9);
            }
            break;
        case 3:
            switch (space) {
                case 1: return DxRevSet(links, 2, 0);
                case 77: return DxRevSet(links, 76, 0);
                case 92: case 18: return DX_REV_CLEAR;
                case 70: return (b == 1) ? DX_REV_CLEAR : DxRevSet(links, 25, 0);
                case 38: return (b == 1) ? DX_REV_CLEAR : DxRevSet(links, 88, 0);
                case 33: return (b == 1) ? DX_REV_CLEAR : DxRevSet(links, 82, 0);
                case 8: return DxRevSet(links, 7, 0);
                case 17: return DxRevSet(links, 37, 0);
                case 26: return DxRevSet(links, 25, 0);
                case 20: return DxRevSet(links, 19, 0);
                case 19: return DxRevSet(links, 100, 0);
                case 100: return DxRevSet(links, 18, 0);
            }
            break;
        case 4:
            switch (space) {
                case 1: return DxRevSet(links, 60, 0);
                case 52: case 45: return DxRevSet(links, 80, 0);
                case 46: case 34: return DX_REV_CLEAR;
                case 101: case 102: return DxRevSet(links, 74, 0);
                case 76: case 69: return DxRevSet(links, 68, 0);
            }
            break;
        case 5:
            switch (space) {
                case 3: return DxRevSet(links, 66, 0);
                case 85: case 45: case 2: return DX_REV_CLEAR;
                case 12: return DxRevSet(links, 100, 0);
                case 100: return DxRevSet(links, 11, 0);
                case 23: return DxRevSet(links, 22, 0);
                case 20: return DxIn(b, w06b20, 4) ? DX_REV_CLEAR : DxRevSet(links, 16, 0);
                case 65: return DxIn(b, w06b65, 4) ? DX_REV_CLEAR : DxRevSet(links, 16, 0);
                case 84: return DxIn(b, w06b84, 4) ? DX_REV_CLEAR : DxRevSet(links, 41, 0);
                case 122: return DxIn(b, w06b122, 4) ? DX_REV_CLEAR : DxRevSet(links, 41, 0);
            }
            break;
        }
    }
    count = BoardSpaceCountGet(0);
    n = 0;
    if (GWBoardCustomGet() != GW_BOARD_CUSTOM_NONE) {
        for (i = 1; i <= count && n < 3; i++) {
            s = BoardSpaceGet(0, i);
            if (s == NULL || (s->flag & 0x26000000)) {
                continue;
            }
            for (j = 0; j < s->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
                if (s->link[j] == space) {
                    links[n++] = i;
                    break;
                }
            }
        }
    }
    else {
        for (i = 1; i <= count && n < 3; i++) {
            s = BoardSpaceGet(0, i);
            if (s != NULL && s->link_cnt != 0 && s->link[0] == space) {
                links[n++] = i;
            }
        }
    }
    return n;
}

/* player.c, instead of BoardPlayerTurnMoveExec: the steps go back along ItemDxReverseLinks; where the way back
   ends (or Deluxe's list says so) the rest of the roll is walked forwards */
BOOL ItemDxReverseMoveExec(s32 player)
{
    s16 links[3];
    s32 n;
    s32 next;
    s32 type;
    s32 choice;

    ItemDxSt(player, ITEMDX_ST_REVERSE) = 0;
    BoardCameraViewSet(1);
    BoardCameraMotionWait();
    while (GWPlayer[player].roll > 0) {
        n = ItemDxReverseLinks(player, links);
        if (n <= 0) {
            BoardRollUpdateSet(player);
            return FALSE; /* forwards from here: player.c runs BoardPlayerTurnMoveExec with the steps left */
        }
        choice = 0;
        if (n > 1) {
            if (GWPlayer[player].com) {
                choice = (s32)BoardRandMod(n);
            }
            else {
                BoardWinCreateChoice(2, (uintptr_t)((n == 2) ? "Which way?\n\x0FThis way\n\x0FThat way"
                                                       : "Which way?\n\x0FThis way\n\x0FThat way\n\x0FThe other way"), -1, 0);
                BoardWinWait();
                BoardWinKill();
                choice = BoardWinChoiceGet();
                if (choice < 0 || choice >= n) {
                    choice = 0;
                }
            }
        }
        next = links[choice];
        GWPlayer[player].space_prev = GWPlayer[player].space_curr;
        BoardPlayerMoveTo(player, next);
        GWPlayer[player].space_curr = next;
        if (BoardSpaceWalkExec(player, next) != 0) {
            continue;
        }
        type = BoardSpaceTypeGet(0, next);
        if (type == 0 || type == 8 || type == 10) {
            continue;
        }
        HuAudFXPlay(0x301);
        GWPlayer[player].roll--;
        BoardRollUpdateSet(player);
    }
    BoardRollUpdateSet(player);
    BoardPlayerIdleSet(player);
    BoardSpaceLandExec(player, GWPlayer[player].space_curr);
    BoardCameraViewSet(2);
    BoardCameraMotionWait();
    return TRUE;
}

/* ---- Double Star Card at the Star space (#038, line 55:152) -------------------------------------- */

void ItemDxDoubleStarAsk(s32 player)
{
    s32 i;

    ItemDxDoubleStar() = 0;
    if (!ItemDxOn() || !DxHolds(player, ITEMDX_DOUBLE_STAR)) {
        return;
    }
    /* 55:152 "Oh, you have a Double Star Card! I'll take it and give you two Stars instead of one!" (no choice) */
    BoardWinCreate(2, MAKE_MESSID(55, 152), BoardWinPortraitGetStar());
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    for (i = 0; i < 3; i++) {
        if (ITEMDX_OF_ITEM(GWPlayer[player].items[i]) == ITEMDX_DOUBLE_STAR) {
            BoardPlayerItemRemove(player, i);
            break;
        }
    }
    ItemDxDoubleStar() = 1;
}

BOOL ItemDxDoubleStarTake(s32 player)
{
    (void)player;
    if (ItemDxOn() && ItemDxDoubleStar()) {
        ItemDxDoubleStar() = 0;
        return TRUE;
    }
    return FALSE;
}
