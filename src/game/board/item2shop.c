/* Mario Party 2's Item Shop inside MP4's shop building (Kyle 2026-12-16), see item2.h.
 *
 * Ported from MP2 (USA) Western Land (ovl 0x3E) func_80109B30 (the shop) with func_801118D8 (CPU: shop or not)
 * and func_8011155C (CPU: which item), the same code in every MP2 board overlay:
 *   last turn 0x1F9; an item held 0x1F0 (one item at a time); under 10 coins 0x1EF
 *   0x1EE: Buy an Item / Nothing (0x1F1) / View the Map
 *   "Which Item would you like?" (0x1F2-0x1F8): the list for the turn's phase and the player's rank (item2.c),
 *   each with its price, then Item Explanations and Back; an item dearer than the coins held can't be chosen
 *   the bought item's picture fades in at (160, 90) of MP2's screen while the coins go
 * The Koopa's face from data/mp2item.bin; MP4's own Item Shop host stands in the building. */
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/sprite.h"
#include "ext_math.h"
#include "dolphin/os.h"

void OrbTextCat(char *dst, s32 size, const char *src);
void OrbTextNumCat(char *dst, s32 size, s32 value);

/* func_8011155C wish lists D_80113510 (item order) and D_80113570 (chance %) per MP2 character
   (Mario Luigi Peach Yoshi Wario DK); 9 entries each */
static const s8 item2ComWish[6][9] = {
    { 9, 6, 0, 7, 4, 8, 2, 5, 1 },
    { 9, 1, 6, 7, 4, 8, 0, 2, 5 },
    { 9, 7, 2, 6, 4, 8, 0, 5, 1 },
    { 9, 5, 7, 6, 4, 8, 0, 2, 1 },
    { 9, 4, 8, 7, 6, 0, 2, 5, 1 },
    { 9, 7, 6, 4, 8, 0, 2, 5, 1 },
};
static const u8 item2ComWishPct[6][9] = {
    { 100, 70, 60, 0, 50, 0, 30, 30, 10 },
    { 100, 70, 60, 0, 50, 0, 20, 30, 30 },
    { 100, 70, 60, 60, 50, 0, 20, 30, 10 },
    { 100, 70, 60, 60, 50, 0, 20, 30, 10 },
    { 100, 70, 60, 0, 60, 20, 30, 30, 10 },
    { 100, 70, 60, 50, 0, 20, 30, 30, 10 },
};

static s8 item2Stock[8];
static s32 item2StockNum;
static char item2ListText[640];
static char item2DescListText[384];

static BOOL Item2Chance(s32 pct)
{
    return (s32)BoardRandMod(100) < pct;
}

static void Item2ShopSay(u32 mes, s32 portrait)
{
    BoardWinCreate(2, mes, portrait);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* MP2 has six characters: Daisy takes Peach's list, Waluigi Wario's, guests Mario's */
static s32 Item2ComChar(s32 player)
{
    s32 c = GWPlayer[player].character;

    if (c == 6) {
        return 2;
    }
    if (c == 7) {
        return 4;
    }
    return (c >= 0 && c < 6) ? c : 0;
}

/* func_801118D8: Buy an Item (0) or Nothing (1). The tree's MP2-board branches (Keyed Gates ahead, Bowser
   Land) have nothing to look at on MP4's boards: 30 coins or more buys 100 % (easy 70 %), else 90 % (60 %). */
static s32 Item2ComEnter(s32 player)
{
    s32 pct;

    if (BoardPlayerCoinsGet(player) >= 30) {
        pct = (GWPlayer[player].diff == 0) ? 70 : 100;
    }
    else {
        pct = (GWPlayer[player].diff == 0) ? 60 : 90;
    }
    return Item2Chance(pct) ? 0 : 1;
}

static s32 Item2StockIndex(s32 id)
{
    s32 i;

    for (i = 0; i < item2StockNum; i++) {
        if (item2Stock[i] == id) {
            return i;
        }
    }
    return -1;
}

/* func_8011155C: the list index to buy; the first wish in stock that leaves 20 coins and passes its chance,
   else the Mushroom */
static s32 Item2ComPick(s32 player)
{
    s32 chr = Item2ComChar(player);
    s32 coins = BoardPlayerCoinsGet(player);
    s32 found;
    s32 id;
    s32 i;

    for (i = 0; i < 9; i++) {
        id = item2ComWish[chr][i];
        found = Item2StockIndex(id);
        if (found == -1 || Item2PriceGet(id) + 20 > coins) {
            continue;
        }
        if (Item2Chance(item2ComWishPct[chr][i])) {
            return found;
        }
    }
    found = Item2StockIndex(ITEM2_MUSHROOM);
    return (found != -1) ? found : 0;
}

static void Item2ListTextMake(s32 tabs)
{
    s32 i;
    s32 t;

    item2ListText[0] = 0;
    for (t = 0; t < tabs; t++) {
        OrbTextCat(item2ListText, sizeof(item2ListText), "\x0C");
    }
    OrbTextCat(item2ListText, sizeof(item2ListText), "Which Item would you like?");
    for (i = 0; i < item2StockNum; i++) {
        OrbTextCat(item2ListText, sizeof(item2ListText), "\n");
        for (t = 0; t < tabs + 2; t++) {
            OrbTextCat(item2ListText, sizeof(item2ListText), "\x0C");
        }
        OrbTextCat(item2ListText, sizeof(item2ListText), "\x0F\x1E\x06");
        OrbTextCat(item2ListText, sizeof(item2ListText), Item2NameGet(item2Stock[i]));
        OrbTextCat(item2ListText, sizeof(item2ListText), "\x1E\x08  " M3G_COIN_PRICE " ");
        OrbTextNumCat(item2ListText, sizeof(item2ListText), Item2PriceGet(item2Stock[i]));
    }
    OrbTextCat(item2ListText, sizeof(item2ListText), "\n");
    for (t = 0; t < tabs + 2; t++) {
        OrbTextCat(item2ListText, sizeof(item2ListText), "\x0C");
    }
    OrbTextCat(item2ListText, sizeof(item2ListText), "\x0FItem Explanations\n");
    for (t = 0; t < tabs + 2; t++) {
        OrbTextCat(item2ListText, sizeof(item2ListText), "\x0C");
    }
    OrbTextCat(item2ListText, sizeof(item2ListText), "\x0F" "Back");
}

/* Item Explanations: the stock's descriptions (MP2 0x1FA..), each beside its picture */
static void Item2DescExec(s32 player)
{
    s32 choice = 0;
    s32 i;

    if (GWPlayer[player].com) {
        return;
    }
    while (1) {
        item2DescListText[0] = 0;
        OrbTextCat(item2DescListText, sizeof(item2DescListText), "Which Item would you like to know about?");
        for (i = 0; i < item2StockNum; i++) {
            OrbTextCat(item2DescListText, sizeof(item2DescListText), "\n\x0C\x0C\x0F");
            OrbTextCat(item2DescListText, sizeof(item2DescListText), Item2NameGet(item2Stock[i]));
        }
        OrbTextCat(item2DescListText, sizeof(item2DescListText), "\n\x0C\x0C\x0F" "Back");
        BoardWinCreateChoice(1, (uintptr_t)item2DescListText, -1, choice);
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice < 0 || choice >= item2StockNum) {
            return;
        }
        Item2ShopSay(PPC_MES_PTR(Item2DescText(item2Stock[choice])), Item2WinPortrait(ITEM2_PORTRAIT_ITEM(item2Stock[choice])));
    }
}

/* MP2 draws the bought item at (160, 90) of 320x240: MP4 576x480 */
static s16 Item2IconCreate(s32 id)
{
    void *data;
    ANIMDATA *anim;
    s16 sprite;
    s16 grp;

    if (!Item2FileHas(ITEM2_FILE_ICONS)) {
        return -1;
    }
    data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W10, ITEM2_FILE_ICONS), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) {
        return -1;
    }
    anim = HuSprAnimRead(data);
    sprite = HuSprCreate(anim, 0x0A, (s16)id);
    grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp, 0, sprite);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_NOANIM);
    HuSprPosSet(grp, 0, 288.0f, 180.0f);
    HuSprScaleSet(grp, 0, 1.8f, 1.8f);
    HuSprTPLvlSet(grp, 0, 0.0f);
    return grp;
}

static void Item2ShopRun(s32 player, s32 portrait)
{
    s32 choice;
    s32 sel;
    s32 id;
    s32 price;
    s32 com;
    s32 i;
    s16 grp;

    Item2SePlay(ITEM2_SE_SHOP_HOST); /* func_80109B30: the shopkeeper comes out before any line */
    if (GWSystem.turn == GWSystem.max_turn) {
        Item2ShopSay(Item2MesGet(0x1F9), portrait);
        return;
    }
    if (BoardItemFull(player)) {
        Item2ShopSay(Item2MesGet(0x1F0), portrait);
        return;
    }
    if (BoardPlayerCoinsGet(player) < 10) {
        Item2ShopSay(Item2MesGet(0x1EF), portrait);
        return;
    }
    while (1) {
        com = GWPlayer[player].com ? Item2ComEnter(player) : 0;
        BoardWinCreateChoice(2, Item2MesGet(0x1EE), portrait, com);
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
        if (choice != 0) {
            Item2ShopSay(Item2MesGet(0x1F1), portrait);
            return;
        }
        while (1) {
            item2StockNum = Item2StockGet(player, item2Stock);
            Item2ListTextMake((portrait != -1) ? 4 : 0);
            com = GWPlayer[player].com ? Item2ComPick(player) : 0;
            BoardWinCreateChoice(1, (uintptr_t)item2ListText, portrait, com);
            for (i = 0; i < item2StockNum; i++) {
                if (Item2PriceGet(item2Stock[i]) > BoardPlayerCoinsGet(player)) {
                    BoardWinChoiceDisable(i);
                }
            }
            if (GWPlayer[player].com) {
                BoardComKeySetUp();
            }
            BoardWinWait();
            BoardWinKill();
            HuPrcVSleep();
            sel = BoardWinChoiceGet();
            if (sel == item2StockNum) {
                Item2DescExec(player);
                continue;
            }
            break;
        }
        if (sel < 0 || sel > item2StockNum) {
            continue; /* Back / B: to the greeting */
        }
        break;
    }
    id = item2Stock[sel];
    price = Item2PriceGet(id);
    GWPlayer[player].items[0] = ITEM2_ITEM(id);
    BoardItemStatusKill(player);
    grp = Item2IconCreate(id);
    Item2SePlay(ITEM2_SE_BUY);
    for (i = 0; i < price; i++) {
        BoardPlayerCoinsAdd(player, -1);
        HuAudFXPlay(0xE);
        if (grp != -1 && i < 10) {
            HuSprTPLvlSet(grp, 0, (i + 1) / 10.0f);
        }
        HuPrcSleep(2);
    }
    if (grp != -1) {
        HuSprTPLvlSet(grp, 0, 1.0f);
    }
    HuAudFXPlay(0xF);
    BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* the joy pose */
    HuPrcSleep(25);
    BoardPlayerMotionEndWait(player);
    BoardPlayerIdleSet(player);
    HuPrcSleep(10);
    if (grp != -1) {
        HuSprGrpKill(grp);
    }
}

/* shop.c: under MP4's shop building, once its host has come out */
void Item2ShopInBuildingExec(s32 player, s32 portrait)
{
    s32 face = Item2WinPortrait(ITEM2_PORTRAIT_KOOPA);

    Item2ShopRun(player, (face != -1) ? face : portrait);
}

/* Kyle 12-18: an MP3 board's shop space under MP2 items: MP3's host (its stand and face), MP2's stock and prices */
void Item2ShopFaceExec(s32 player, s32 portrait)
{
    Item2ShopRun(player, portrait);
}
