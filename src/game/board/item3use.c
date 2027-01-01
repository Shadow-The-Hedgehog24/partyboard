/* Mario Party 3 items: the item menu and what each item does (Kyle 2026-12-16), see item3.h.
 *
 * Ported from MP3 shared_board F5E80.c (MBItemSel, MBItem*Exec) and the Waluigi's Island item hooks (w06
 * 39AD50.c, MBItemHookSet list): the order of checks, which statuses an item lifts and the MP3 lines it says.
 * The scenes run on MP4's board (MP4 camera, windows and player motions); MP3's own models for the genie,
 * Jeanie, Boo and the chests come with data/mp3item.bin.
 *
 * Statuses (item3.h, GWPlayer.unk_2E[0]): Poison Mushroom = MP3 dice mode 3 (roll 1-3, roll.c), Reverse
 * Mushroom = MP3 rev & 0x80 (the next move goes backwards, Item3ReverseMoveExec). Both are put on an opponent
 * and lifted by the Mushroom, Golden Mushroom, Warp Block and Magic Lamp, with MP3's lines (0x3A27-0x3A2C,
 * 0x3A11-0x3A13, 0x3A19-0x3A1B). */
#include "game/board/item3.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/bowser.h"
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

void OrbTextCat(char *dst, s32 size, const char *src);

#ifndef ITEM3_DUEL_ON
#define ITEM3_DUEL_ON 0 /* the Dueling Glove needs MP3's duel minigames (mp3 minigame port) */
#endif

static char item3MenuText[384];
static char item3PickText[256];

/* the board REL of an MP3 board may run its own scene for an item (Chilly Waters thread) */
static Item3BoardHook item3BoardHook;

void Item3BoardHookSet(Item3BoardHook hook)
{
    item3BoardHook = hook;
}

static void Item3Say(u32 mes)
{
    BoardWinCreate(2, mes, Item3WinPortrait(mes));
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static void Item3SayIns(u32 mes, u32 ins0, u32 ins1)
{
    BoardWinCreate(2, mes, Item3WinPortrait(mes));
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

static void Item3RemoveSlot(s32 player, s32 slot)
{
    BoardPlayerItemRemove(player, slot);
}

static s32 Item3SlotOf(s32 player, s32 id)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(id)) {
            return i;
        }
    }
    return -1;
}

static s32 Item3HeldCount(s32 player)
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

/* ---- statuses ---------------------------------------------------------------------------------- */

BOOL Item3ReverseIs(s32 player)
{
    return Item3On() && (Item3StatGet(player) & ITEM3_STAT_REVERSE);
}

/* the status lines of MBItemKinokoExec / SKinokoExec / WarpBlockExec / MajinLampExec:
   lines[0] both lifted, [1] curse lifted, [2] reversal lifted */
static void Item3StatusLift(s32 player, const u16 *lines)
{
    u8 stat = Item3StatGet(player);

    if ((stat & ITEM3_STAT_POISON) && (stat & ITEM3_STAT_REVERSE)) {
        Item3StatClear(player, ITEM3_STAT_POISON | ITEM3_STAT_REVERSE);
        Item3Say(Item3MesGet(lines[0]));
        return;
    }
    if (stat & ITEM3_STAT_POISON) {
        Item3StatClear(player, ITEM3_STAT_POISON);
        Item3Say(Item3MesGet(lines[1]));
    }
    if (stat & ITEM3_STAT_REVERSE) {
        Item3StatClear(player, ITEM3_STAT_REVERSE);
        Item3Say(Item3MesGet(lines[2]));
    }
}

static const u16 item3LiftMushroom[3] = { 0x3A2B, 0x3A27, 0x3A29 };
static const u16 item3LiftGolden[3] = { 0x3A2C, 0x3A28, 0x3A2A };
static const u16 item3LiftWarp[3] = { 0x3A13, 0x3A11, 0x3A12 };
static const u16 item3LiftLamp[3] = { 0x3A1B, 0x3A19, 0x3A1A };

/* ---- picking a player -------------------------------------------------------------------------- */

/* CPU: the opponent in the lead (MP3 picks by rank), for the chests the one with the most items */
static s32 Item3ComTarget(s32 player, BOOL wantItems)
{
    s32 best = -1;
    s32 bestScore = -1;
    s32 score;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == player) {
            continue;
        }
        if (wantItems) {
            score = Item3HeldCount(i) * 100 + (3 - BoardPlayerRankCalc(i));
        }
        else {
            score = (3 - BoardPlayerRankCalc(i)) * 1000 + BoardPlayerCoinsGet(i);
        }
        if (score > bestScore) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

/* MP3's player picker: the three other players by name (then View Map); -1 = backed out */
/* a ported MP3 board's own CPU item rules (its MBComItemDecideHookSet function and the targets it picks),
   set in the board's create and cleared in its destroy; NULL = the rules below */
s32 (*item3ComUseHook)(s32 player) = NULL;            /* slot, -1 none, -2 = the rules below */
s32 (*item3ComTargetHook)(s32 player, s32 id) = NULL; /* target, -1 = the rules below */

s32 Item3ComTargetPick(s32 player, s32 id)
{
    if (item3ComTargetHook != NULL) {
        s32 t = item3ComTargetHook(player, id);

        if (t >= 0 && t < 4 && t != player) {
            return t;
        }
    }
    return Item3ComTarget(player, id == ITEM3_PLUNDER_CHEST || id == ITEM3_BARTER_BOX);
}

static s32 Item3PlayerPick(s32 player, s32 id, u32 header)
{
    s32 others[3];
    s32 n = 0;
    s32 choice;
    s32 com = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != player) {
            others[n++] = i;
        }
    }
    while (1) {
        item3PickText[0] = 0;
        #ifdef TARGET_PC
    OrbTextCat(item3PickText, sizeof(item3PickText), (const char *)PpcResolvePtrOrHost(header));
#else
    OrbTextCat(item3PickText, sizeof(item3PickText), (const char *)header);
#endif
        OrbTextCat(item3PickText, sizeof(item3PickText), "\n\x0F\x1F\x01\n\x0F\x1F\x02\n\x0F\x1F\x03\n\x0FView Map");
        if (GWPlayer[player].com) {
            s32 t = Item3ComTargetPick(player, id);

            for (i = 0; i < n; i++) {
                if (others[i] == t) {
                    com = i;
                }
            }
        }
        BoardWinCreateChoice(2, (uintptr_t)item3PickText, -1, com);
        for (i = 0; i < n; i++) {
            BoardWinInsertMesSet(BoardPlayerGetCharMess(others[i]), i);
        }
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == n) {
            BoardViewMapExec(player);
            continue;
        }
        if (choice < 0 || choice > n) {
            return -1;
        }
        return others[choice];
    }
}

/* ---- the items --------------------------------------------------------------------------------- */

/* MBItemKinokoExec / MBItemSKinokoExec: lift curse and reversal, then 2 (3) Dice Blocks (roll.c) */
static BOOL Item3MushroomUse(s32 player, s32 id)
{
    Item3SePlay(ITEM3_SE_USE);
    Item3StatusLift(player, (id == ITEM3_GOLDEN_MUSHROOM) ? item3LiftGolden : item3LiftMushroom);
    omVibrate(player, 12, 4, 2);
    HuPrcSleep(15);
    return TRUE;
}

/* MBItemNKinokoExec (hook 0xA) / MBItemRKinokoExec (hook 0xB): on an opponent; with both on one player
   MP3 says "Incredible!" (0x3A05 / 0x3A09) */
static BOOL Item3PoisonReverseUse(s32 player, s32 id)
{
    s32 target = Item3PlayerPick(player, id, PPC_INTERN_MES_PTR("Who will you use it on?"));

    if (target < 0) {
        return FALSE;
    }
    if (id == ITEM3_POISON_MUSHROOM) {
        Item3StatSet(target, ITEM3_STAT_POISON);
        Item3SayIns((Item3StatGet(target) & ITEM3_STAT_REVERSE) ? Item3MesGet(0x3A09) : Item3MesGet(0x3A06), 0, 0);
    }
    else {
        Item3StatSet(target, ITEM3_STAT_REVERSE);
        Item3SayIns((Item3StatGet(target) & ITEM3_STAT_POISON) ? Item3MesGet(0x3A05) : Item3MesGet(0x3A02), 0, 0);
    }
    return TRUE;
}

/* MBItemShopPhoneExec (hook 0xE): "Which shop will you call?" Toad's / Baby Bowser's / View Map */
static BOOL Item3ShopperUse(s32 player)
{
    s32 choice;

    while (1) {
        BoardWinCreateChoice(2, Item3MesGet(0x3A01), Item3WinPortrait(Item3MesGet(0x3A01)), GWPlayer[player].com ? (s32)!Item3Chance100(66) : 0);
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == 2) {
            BoardViewMapExec(player);
            continue;
        }
        if (choice < 0) {
            return FALSE;
        }
        break;
    }
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_PHONE); /* func_801123A8: the phone rings, then the host answers */
    HuPrcSleep(60);
    Item3ShopExec(player, (choice == 0) ? ITEM3_SHOP_TOAD : ITEM3_SHOP_BABY_BOWSER, TRUE);
    return TRUE;
}

/* swap two players' places: the screen fades, both change spaces (MP3 MBItemWarpBlockSwap) */
static void Item3PlaceSwap(s32 a, s32 b)
{
    Vec posA;
    Vec posB;
    s16 spaceA = GWPlayer[a].space_curr;
    s16 spaceB = GWPlayer[b].space_curr;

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
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* MBItemWarpBlockExec + hook 2: lift statuses, a random opponent, switch places (0x3A10) */
static BOOL Item3WarpUse(s32 player)
{
    s32 target;

    Item3StatusLift(player, item3LiftWarp);
    do {
        target = (s32)BoardRandMod(4);
    } while (target == player);
    Item3PlaceSwap(player, target);
    Item3SayIns(Item3MesGet(0x3A10), BoardPlayerGetCharMess(player), BoardPlayerGetCharMess(target));
    return TRUE;
}

/* hook 3: one random item of the opponent picked (0x3A0D; 0x3A0F the opponent has none, 0x3A0E nobody has) */
static BOOL Item3PlunderUse(s32 player, s32 slotUsed)
{
    s32 target;
    s32 n;
    s32 i;
    s32 slot;
    s32 item;
    s32 empty;

    /* func_80118FF0: the chest opens */
    Item3SePlay(ITEM3_SE_CHEST);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_CHEST2);
    for (n = 0, i = 0; i < 4; i++) {
        if (i != player) {
            n += Item3HeldCount(i);
        }
    }
    if (n == 0) {
        Item3Say(Item3MesGet(0x3A0E));
        return TRUE;
    }
    target = Item3PlayerPick(player, ITEM3_PLUNDER_CHEST, PPC_INTERN_MES_PTR("Whose item will you take?"));
    if (target < 0) {
        return FALSE;
    }
    n = Item3HeldCount(target);
    if (n == 0) {
        Item3SayIns(Item3MesGet(0x3A0F), BoardPlayerGetCharMess(target), 0);
        return TRUE;
    }
    slot = (s32)BoardRandMod(n);
    item = BoardPlayerItemRemove(target, slot);
    (void)slotUsed;
    empty = Item3FindEmpty(player);
    if (empty >= 0) {
        GWPlayer[player].items[empty] = (s8)item; /* the chest's own slot is free by now */
    }
    BoardItemStatusKill(player);
    Item3SayIns(Item3MesGet(0x3A0D), BoardPlayerGetCharMess(target), BoardPlayerGetCharMess(player));
    return TRUE;
}

/* hook 0x13 Barter Box: all items traded with the opponent picked (0x3A2D; 0x3A2E neither has any) */
static BOOL Item3BarterUse(s32 player)
{
    s32 target;
    s8 tmp[3];
    s32 i;

    /* func_80114C74: the box opens, the items fly over and back, the box closes */
    Item3SePlay(ITEM3_SE_CHEST);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_CHEST2);
    target = Item3PlayerPick(player, ITEM3_BARTER_BOX, PPC_INTERN_MES_PTR("Whose items will you trade for?"));
    if (target < 0) {
        return FALSE;
    }
    if (Item3HeldCount(player) == 0 && Item3HeldCount(target) == 0) {
        Item3SayIns(Item3MesGet(0x3A2E), BoardPlayerGetCharMess(player), BoardPlayerGetCharMess(target));
        return TRUE;
    }
    Item3SePlay(ITEM3_SE_BARTER_GO);
    HuPrcSleep(10);
    Item3SePlay(ITEM3_SE_BARTER_SWAP);
    HuPrcSleep(60);
    Item3SePlay(ITEM3_SE_BARTER_BACK);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_CHEST2);
    HuPrcSleep(20);
    Item3SePlay(ITEM3_SE_BARTER_END);
    for (i = 0; i < 3; i++) {
        tmp[i] = GWPlayer[player].items[i];
        GWPlayer[player].items[i] = GWPlayer[target].items[i];
        GWPlayer[target].items[i] = tmp[i];
    }
    BoardItemStatusKill(player);
    BoardItemStatusKill(target);
    Item3SayIns(Item3MesGet(0x3A2D), BoardPlayerGetCharMess(player), BoardPlayerGetCharMess(target));
    return TRUE;
}

/* hook 0xF Bowser Phone: 0x3A0A asks who is calling (the four players, "Who do you think?", View Map);
   Bowser comes to the one named (0x3A0B), or to the caller (0x3A0C, "Who do you think?") */
static BOOL Item3PhoneUse(s32 player)
{
    s32 choice;
    s32 target;
    s32 i;

    /* func_80112668: the phone rings, Bowser answers */
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_PHONE);
    HuPrcSleep(60);
    Item3SePlay(ITEM3_SE_BOWSER_CALL);
    while (1) {
        BoardWinCreateChoice(2, Item3MesGet(0x3A0A), Item3WinPortrait(Item3MesGet(0x3A0A)), GWPlayer[player].com ? 0 : 0);
        for (i = 0; i < 4; i++) {
            BoardWinInsertMesSet(BoardPlayerGetCharMess(i), i);
        }
        if (GWPlayer[player].com) {
            target = Item3ComTarget(player, FALSE);
            BoardWinKill();
            choice = target;
            break;
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == 5) {
            BoardViewMapExec(player);
            continue;
        }
        if (choice < 0) {
            return FALSE;
        }
        break;
    }
    Item3SePlay(ITEM3_SE_BOWSER_LAUGH);
    if (choice == 4 || choice == player) {
        target = player;
        Item3Say(Item3MesGet(0x3A0C));
    }
    else {
        target = choice;
        Item3SayIns(Item3MesGet(0x3A0B), BoardPlayerGetCharMess(target), 0);
    }
    if (item3BoardHook != NULL && item3BoardHook(ITEM3_HOOK_BOWSER, player, target)) {
        return TRUE; /* an MP3 board's own Bowser event (Mp3BowserEventExec) */
    }
    BoardCameraTargetPlayerSet(target);
    BoardCameraMotionWait();
    BoardBowserExec(target, GWPlayer[target].space_curr); /* MP4's boards: the board's Bowser event */
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    return TRUE;
}

/* hook 0x10 Lucky Lamp: Jeanie (0x3A2F, 0x3A30) sends the Star to a new spot */
static BOOL Item3LuckyLampUse(s32 player)
{
    Item3SePlay(ITEM3_SE_GENIE_IN);
    HuPrcSleep(30);
    Item3Say(Item3MesGet(0x3A2F));
    if (item3BoardHook != NULL && item3BoardHook(ITEM3_HOOK_LUCKY_LAMP, player, -1)) {
        return TRUE;
    }
    Item3SePlay(ITEM3_SE_GENIE_GO);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_STAR_GO);
    HuPrcSleep(30);
    Item3Say(Item3MesGet(0x3A30));
    Item3SePlay(ITEM3_SE_STAR_SET);
    BoardSpaceStarSetIndex(BoardSpaceStarGetRandom(GWSystem.star_pos));
    BoardStarShowNext(player);
    return TRUE;
}

/* MBItemMajinLampExec + hook 1: lift statuses, the genie (0x3A17, 0x3A18) carries you to the Star */
static BOOL Item3MagicLampUse(s32 player)
{
    s32 star;
    Vec pos;

    Item3StatusLift(player, item3LiftLamp);
    Item3SePlay(ITEM3_SE_GENIE_IN);
    HuPrcSleep(30);
    Item3Say(Item3MesGet(0x3A17));
    Item3Say(Item3MesGet(0x3A18));
    if (item3BoardHook != NULL && item3BoardHook(ITEM3_HOOK_MAGIC_LAMP, player, -1)) {
        return TRUE;
    }
    star = BoardSpaceStarGetCurr();
    if (star <= 0) {
        Item3Say(Item3MesGet(0x3A1C)); /* no Star on this board: "Too bad! Nothing happened!" */
        return TRUE;
    }
    Item3SePlay(ITEM3_SE_GENIE_GO);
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

/* hook 0x15 Wacky Watch: five turns remain after this one (0x3A23); once per game */
static BOOL Item3WatchUse(s32 player)
{
    (void)player;
    /* func_80116F10: used, two ticks, the hands spin, the alarm rings, the turn count drops */
    Item3SePlay(ITEM3_SE_USE);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_WATCH_TICK);
    HuPrcSleep(20);
    Item3SePlay(ITEM3_SE_WATCH_TICK);
    HuPrcSleep(20);
    Item3SePlay(ITEM3_SE_WATCH_SPIN);
    HuPrcSleep(30);
    Item3SePlay(ITEM3_SE_WATCH_RING);
    HuPrcSleep(60);
    Item3SePlay(ITEM3_SE_STAR_GO);
    if (GWSystem.max_turn > GWSystem.turn + 5) {
        GWSystem.max_turn = GWSystem.turn + 5;
    }
    Item3WatchUsedSet();
    Item3Say(Item3MesGet(0x3A23));
    return TRUE;
}

/* Skeleton Key / Koopa Kard / Boo Repellent from the menu: MP3 hooks 0x11/0x12 ask whether to throw it away
   (0x4100: Yes / No / View Map; 0x4101 gone, 0x4102 kept) */
static BOOL Item3ThrowAwayAsk(s32 player, s32 slot)
{
    s32 choice;

    while (1) {
        BoardWinCreateChoice(2, Item3MesGet(0x4100), Item3WinPortrait(Item3MesGet(0x4100)), 1);
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == 2) {
            BoardViewMapExec(player);
            continue;
        }
        break;
    }
    if (choice == 0) {
        Item3RemoveSlot(player, slot);
        Item3SePlay(ITEM3_SE_USE);
        Item3Say(Item3MesGet(0x4101));
        return TRUE;
    }
    Item3Say(Item3MesGet(0x4102));
    return FALSE;
}

/* MBItemFunctions: use the item in 'slot'. Returns TRUE when it was used (the slot is emptied). */
BOOL Item3UseExec(s32 player, s32 slot)
{
    s32 item = GWPlayer[player].items[slot];
    s32 id = ITEM3_OF_ITEM(item);
    BOOL used;
    s32 empty;

    if (id < 0) {
        return FALSE;
    }
    switch (id) {
        case ITEM3_SKELETON_KEY:
        case ITEM3_KOOPA_KARD:
        case ITEM3_BOO_REPELLENT:
            Item3ThrowAwayAsk(player, slot);
            return FALSE; /* nothing used: the turn goes on to the Dice Block */
    }
    /* the item leaves its slot first, as in MP3 (itemNo[sel] = ITEM_NONE before most hooks) */
    Item3RemoveSlot(player, slot);
    switch (id) {
        case ITEM3_MUSHROOM:
        case ITEM3_GOLDEN_MUSHROOM:
            used = Item3MushroomUse(player, id);
            break;
        case ITEM3_POISON_MUSHROOM:
        case ITEM3_REVERSE_MUSHROOM:
            used = Item3PoisonReverseUse(player, id);
            break;
        case ITEM3_CELLULAR_SHOPPER:
            used = Item3ShopperUse(player);
            break;
        case ITEM3_WARP_BLOCK:
            used = Item3WarpUse(player);
            break;
        case ITEM3_PLUNDER_CHEST:
            used = Item3PlunderUse(player, slot);
            break;
        case ITEM3_BOWSER_PHONE:
            used = Item3PhoneUse(player);
            break;
        case ITEM3_LUCKY_LAMP:
            used = Item3LuckyLampUse(player);
            break;
        case ITEM3_BOO_BELL:
            Item3BooStealExec(player, TRUE);
            used = TRUE;
            break;
        case ITEM3_MAGIC_LAMP:
            used = Item3MagicLampUse(player);
            break;
        case ITEM3_BARTER_BOX:
            used = Item3BarterUse(player);
            break;
        case ITEM3_WACKY_WATCH:
            used = Item3WatchUse(player);
            break;
        default:
            used = FALSE;
            break;
    }
    if (!used) {
        empty = Item3FindEmpty(player);
        if (empty >= 0) {
            GWPlayer[player].items[empty] = (s8)item; /* backed out: the item is kept */
        }
        BoardItemStatusKill(player);
    }
    return used;
}

/* ---- the item menu (MBItemSel) ------------------------------------------------------------------ */

/* can this item be chosen from the menu now (Dueling Glove / Lucky Charm need ports not done yet) */
static BOOL Item3MenuUsable(s32 id)
{
    switch (id) {
        case ITEM3_DUELING_GLOVE:
            return ITEM3_DUEL_ON;
        case ITEM3_LUCKY_CHARM:
            return FALSE;
        case ITEM3_WACKY_WATCH:
            return GWSystem.max_turn > GWSystem.turn + 5;
    }
    return TRUE;
}

/* ui.c ItemUseProc. TRUE: an item was used inside (*used = it, roll.c reads the dice from it).
   FALSE with *used = the MP4 Bowser Suit (10): MP4's own suit flow runs (MP3's suit: transform for one turn,
   20 coins from every player passed, the same as MP4's). FALSE with *used = -1: nothing. */
BOOL Item3SelectExec(s32 player, s32 *used)
{
    s32 slots[3];
    s32 n = 0;
    s32 choice;
    s32 com;
    s32 i;
    s32 id;

    *used = -1;
    while (1) {
        item3MenuText[0] = 0;
        OrbTextCat(item3MenuText, sizeof(item3MenuText), "Which item will you use?");
        for (n = 0, i = 0; i < 3; i++) {
            id = ITEM3_OF_ITEM(GWPlayer[player].items[i]);
            if (id < 0) {
                continue;
            }
            slots[n++] = i;
            OrbTextCat(item3MenuText, sizeof(item3MenuText), "\n\x0C\x0F");
            OrbTextCat(item3MenuText, sizeof(item3MenuText), Item3NameGet(id));
        }
        if (n == 0) {
            Item3SayIns(Item3MesGet(0x3A00), BoardPlayerGetCharMess(player), 0);
            return FALSE;
        }
        OrbTextCat(item3MenuText, sizeof(item3MenuText), "\n\x0C\x0FItem Descriptions\n\x0C\x0F" "Back");
        com = n + 1;
        if (GWPlayer[player].com) {
            s32 want = Item3ComUseSlot(player);

            for (i = 0; i < n; i++) {
                if (slots[i] == want) {
                    com = i;
                }
            }
        }
        BoardWinCreateChoice(2, (uintptr_t)item3MenuText, -1, com);
        for (i = 0; i < n; i++) {
            if (!Item3MenuUsable(ITEM3_OF_ITEM(GWPlayer[player].items[slots[i]]))) {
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
        if (choice == n) {
            /* MBItemDescExec: the description of each item held */
            for (i = 0; i < n; i++) {
                BoardWinCreate(2, (uintptr_t)Item3DescText(ITEM3_OF_ITEM(GWPlayer[player].items[slots[i]])), Item3WinPortrait((uintptr_t)Item3DescText(ITEM3_OF_ITEM(GWPlayer[player].items[slots[i]]))));
                BoardWinWait();
                BoardWinKill();
                HuPrcVSleep();
            }
            continue;
        }
        if (choice < 0 || choice > n) {
            return FALSE;
        }
        break;
    }
    id = ITEM3_OF_ITEM(GWPlayer[player].items[slots[choice]]);
    if (id == ITEM3_BOWSER_SUIT) {
        BoardPlayerItemRemove(player, slots[choice]);
        Item3Say(Item3MesGet(0x3A14));
        *used = 10; /* BOARD_ITEM_BOWSER_SUIT: MP4's suit */
        return FALSE;
    }
    if (!Item3UseExec(player, slots[choice])) {
        return FALSE;
    }
    *used = ITEM3_ITEM(id);
    return TRUE;
}

/* ---- CPU (MBComItemDecideHookSet / item3com) ---------------------------------------------------- */

/* the slot a CPU uses before rolling, -1 none: MP3's CPU uses a Magic Lamp, a Golden Mushroom or Mushroom
   when it is poisoned or reversed, else by the item's worth (D_80100FA8 per difficulty) */
static const u8 item3ComUseTbl[ITEM3_MAX] = { 3, 1, 2, 4, 3, 2, 4, 2, 3, 5, 5, 6, 3, 3, 7, 4, 6, 6, 6 };

s32 Item3ComUseSlot(s32 player)
{
    s32 i;
    s32 id;
    s32 best = -1;
    s32 bestValue = 0;
    s32 value;

    if (item3ComUseHook != NULL) {
        best = item3ComUseHook(player);
        if (best >= -1) {
            if (best >= 0 && (best > 2 || ITEM3_OF_ITEM(GWPlayer[player].items[best]) < 0
                              || !Item3MenuUsable(ITEM3_OF_ITEM(GWPlayer[player].items[best])))) {
                return -1;
            }
            return best;
        }
        best = -1;
    }
    for (i = 0; i < 3; i++) {
        id = ITEM3_OF_ITEM(GWPlayer[player].items[i]);
        if (id < 0 || !Item3MenuUsable(id)) {
            continue;
        }
        switch (id) {
            case ITEM3_SKELETON_KEY:
            case ITEM3_KOOPA_KARD:
            case ITEM3_BOO_REPELLENT:
                continue;
            case ITEM3_MAGIC_LAMP:
                return i;
            case ITEM3_MUSHROOM:
            case ITEM3_GOLDEN_MUSHROOM:
                if (Item3StatGet(player) & (ITEM3_STAT_POISON | ITEM3_STAT_REVERSE)) {
                    return i;
                }
                break;
            case ITEM3_CELLULAR_SHOPPER:
                if (BoardPlayerCoinsGet(player) < 20 || Item3FindEmpty(player) == -1) {
                    continue;
                }
                break;
            case ITEM3_BOO_BELL:
                if (BoardPlayerCoinsGet(player) < 5) {
                    continue;
                }
                break;
        }
        value = item3ComUseTbl[id] * 10 + (s32)BoardRandMod(20);
        if (value > bestValue) {
            bestValue = value;
            best = i;
        }
    }
    /* MP3 CPUs keep most items for later; a third of the time they wait */
    if (best >= 0 && BoardRandMod(3) == 0) {
        return -1;
    }
    return best;
}

/* ---- Reverse Mushroom: the move backwards -------------------------------------------------------
   MP3 rev & 0x80: the walk follows the links the other way. MP4's spaces only link forwards, so the way
   back is found by looking for the spaces that link to the current one. */
static s32 Item3PrevSpaces(s32 space, s16 *out)
{
    s32 n = 0;
    s32 count = BoardSpaceCountGet(0);
    s32 i;
    s32 j;
    BoardSpace *s;

    for (i = 1; i <= count && n < 4; i++) {
        s = BoardSpaceGet(0, i);
        if (s == NULL) {
            continue;
        }
        if (s->flag & 0x26000000) {
            continue; /* pipes, entries, hosts */
        }
        for (j = 0; j < s->link_cnt; j++) {
            if (s->link[j] == space) {
                out[n++] = i;
                break;
            }
        }
    }
    return n;
}

void Item3ReverseMoveExec(s32 player)
{
    s16 prev[4];
    s32 n;
    s32 next;
    s32 type;
    s32 choice;
    s32 i;

    Item3Say(Item3MesGet(0x3A03));
    Item3StatClear(player, ITEM3_STAT_REVERSE);
    BoardCameraViewSet(1);
    BoardCameraMotionWait();
    while (GWPlayer[player].roll > 0) {
        n = Item3PrevSpaces(GWPlayer[player].space_curr, prev);
        if (n == 0) {
            break;
        }
        choice = 0;
        if (n > 1) {
            if (GWPlayer[player].com) {
                choice = (s32)BoardRandMod(n);
            }
            else {
                /* a fork on the way back: choose like at a junction, by direction (MP4 has no arrows backwards) */
                item3PickText[0] = 0;
                OrbTextCat(item3PickText, sizeof(item3PickText), "Which way?");
                for (i = 0; i < n; i++) {
                    OrbTextCat(item3PickText, sizeof(item3PickText), (i == 0) ? "\n\x0FThis way" : "\n\x0FThat way");
                }
                BoardWinCreateChoice(2, (uintptr_t)item3PickText, -1, 0);
                BoardWinWait();
                BoardWinKill();
                choice = BoardWinChoiceGet();
                if (choice < 0 || choice >= n) {
                    choice = 0;
                }
            }
        }
        next = prev[choice];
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
    }
    BoardRollUpdateSet(player);
    BoardPlayerIdleSet(player);
    BoardSpaceLandExec(player, GWPlayer[player].space_curr);
    BoardCameraViewSet(2);
    BoardCameraMotionWait();
}

/* Item3Chance100 for the files without the shop's helper */
BOOL Item3Chance100(s32 pct)
{
    return (s32)BoardRandMod(100) < pct;
}
