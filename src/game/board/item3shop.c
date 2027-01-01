#include "game/board/era_rules.h"
/* Mario Party 3 shops: Toad's Trading Post and Baby Bowser's Joint (Kyle 2026-12-16), see item3.h.
 *
 * Ported from MP3 w06 (Waluigi's Island, fully decompiled) func_8010C9EC, step for step:
 *   host: GwSystem.forceShopHost 0 -> Toad 66 %, else Baby Bowser (MBRandCheck100(0x42))
 *   checks in MP3's order: last turn (0x3B03/0x3D03), three items (0x3B02/0x3D02), under 5 coins (0x3B01/0x3D01)
 *   greeting with Yes / No / View Map (0x3B00/0x3D00); No -> 0x3B04/0x3D04
 *   the list: row = D_8011C778[shop][turn tier][rank] of D_8011C790 (items under id 6 always on, the rest
 *   greyed when too dear), then "Item Descriptions" and "Back"
 *   paying (MBCoinChangeCreate), the bought item's icon rising at the screen centre with sound 0x19,
 *   the Item Bag filling every empty slot with D_8011C7F0 weighted draws (each one shown with 0x15A)
 * CPU (func_8011B188 / func_8011B4EC): the character's 16-item priority list with its chance list, only items
 * it can pay for with 20 coins to spare, Magic Lamp and Boo Bell (with 50 to spare) first.
 *
 * Under MP4's shop building (shop.c, MP4 boards and MP7 ports) the MP3 part starts when the host has come out:
 * Item3ShopInBuildingExec. The Cellular Shopper and the MP3 boards (Chilly Waters thread) call Item3ShopExec,
 * which shows MP3's own host model when the board gave one (Item3ShopHostSet), else windows only, as MP3
 * does for the Cellular Shopper. */
#include "game/board/item3.h"
#include "game/board/mp3board.h"
#include "game/board/item2.h"
#include "game/board/item5.h"
#include "game/audio.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "dolphin/os.h"
#include "ext_math.h"

void OrbTextCat(char *dst, s32 size, const char *src);
void OrbTextNumCat(char *dst, s32 size, s32 value);

/* w06 D_8011C778: list row by [shop][tier][rank] */
static const s8 item3ShopRow[2][3][4] = {
    { { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 3, 4, 4 } },
    { { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 3, 4, 4 } },
};

/* w06 D_8011C790 */
static const s8 item3ShopList[2][5][7] = {
    {
        { 0, 1, 4, 5, 10, 14, 19 },
        { 0, 1, 4, 5, 10, 12, 19 },
        { 0, 1, 4, 5, 10, 19, -1 },
        { 0, 1, 4, 8, 10, 12, 19 },
        { 0, 1, 8, 10, 12, 14, 19 },
    },
    {
        { 1, 2, 3, 6, 13, 11, 19 },
        { 1, 2, 3, 6, 9, 13, 19 },
        { 1, 2, 3, 7, 13, 19, -1 },
        { 1, 3, 6, 7, 9, 13, 19 },
        { 1, 3, 6, 7, 9, 11, 19 },
    },
};

/* MP3 messages by shop: greeting, no coins, three items, last turn, said no */
static const u16 item3ShopMes[2][5] = {
    { 0x3B00, 0x3B01, 0x3B02, 0x3B03, 0x3B04 },
    { 0x3D00, 0x3D01, 0x3D02, 0x3D03, 0x3D04 },
};
#define SHOP_MES_GREET 0
#define SHOP_MES_NO_COINS 1
#define SHOP_MES_FULL 2
#define SHOP_MES_LAST_TURN 3
#define SHOP_MES_SAID_NO 4

/* MP3 CPU shop wishes, by MP3 character (D_8011E004 / D_8011E0A4) */
static const u8 item3ComWish[8][16] = {
    { 14, 10, 0, 3, 2, 4, 19, 11, 5, 6, 12, 13, 9, 7, 8, 1 },
    { 14, 1, 11, 10, 19, 12, 0, 6, 9, 3, 13, 4, 8, 7, 2, 5 },
    { 14, 11, 6, 9, 12, 7, 3, 13, 2, 4, 10, 19, 0, 8, 5, 1 },
    { 14, 5, 9, 10, 11, 7, 19, 12, 0, 6, 3, 13, 4, 8, 2, 1 },
    { 14, 8, 13, 11, 10, 19, 6, 7, 12, 0, 9, 3, 4, 2, 5, 1 },
    { 14, 3, 11, 10, 19, 12, 0, 6, 9, 13, 4, 8, 7, 2, 5, 1 },
    { 14, 2, 9, 3, 6, 7, 8, 5, 4, 19, 11, 13, 10, 12, 0, 1 },
    { 14, 4, 19, 9, 11, 10, 3, 12, 7, 0, 1, 6, 13, 8, 2, 5 },
};
static const s8 item3ComWishPct[8][16] = {
    { 90, 70, 60, 30, 20, 20, 20, 20, 10, 10, 10, 10, 10, 10, 10, 10 },
    { 80, 50, 20, 20, 20, 10, 20, 10, 10, 10, 20, 10, 10, 10, 10, 0 },
    { 80, 30, 50, 30, 30, 20, 20, 20, 20, 20, 30, 20, 30, 10, 10, 10 },
    { 90, 50, 20, 30, 20, 10, 20, 10, 30, 10, 10, 10, 10, 10, 10, 10 },
    { 90, 50, 30, 30, 30, 20, 20, 20, 10, 30, 10, 10, 10, 10, 10, 10 },
    { 90, 50, 30, 60, 20, 20, 30, 20, 10, 10, 10, 10, 10, 10, 10, 10 },
    { 70, 40, 40, 40, 30, 20, 30, 30, 20, 40, 40, 30, 40, 10, 40, 10 },
    { 80, 50, 60, 20, 20, 30, 20, 30, 10, 30, 20, 10, 10, 10, 10, 10 },
};

static s16 item3HostMdl[2] = { -1, -1 };
static s8 item3ShopList_[8];
static s32 item3ShopNum;
static char item3ListText[768];
static char item3DescListText[512];

/* ---- helpers ----------------------------------------------------------------------------------- */

/* MP3 MBRandCheck100(pct) */
static BOOL Item3Chance(s32 pct)
{
    return (s32)BoardRandMod(100) < pct;
}

/* MP3 character number for the CPU tables (MP3: Mario Luigi Peach Yoshi Wario DK Waluigi Daisy;
   MP4: Mario Luigi Peach Yoshi Wario DK Daisy Waluigi). Guests use Mario's list. */
static s32 Item3ComChar(s32 player)
{
    s32 c = GWPlayer[player].character;

    if (c == 6) {
        return 7;
    }
    if (c == 7) {
        return 6;
    }
    return (c >= 0 && c < 6) ? c : 0;
}

/* MP3's shop windows carry the host's portrait (MP3 dlgWin 3 Toad / 5 Baby Bowser), from data/mp3item.bin */
static s32 Item3ShopPortrait(s32 shop)
{
    if (!Item3FileHas(ITEM3_FILE_PORTRAIT)) {
        return (shop == ITEM3_SHOP_BABY_BOWSER) ? -1 : 0; /* no MP3 faces: MP4's Toad */
    }
    return (shop == ITEM3_SHOP_BABY_BOWSER) ? ITEM3_PORTRAIT_BABY_BOWSER : ITEM3_PORTRAIT_TOAD;
}

static void Item3Say(u32 mes, s32 portrait)
{
    BoardWinCreate(2, mes, portrait);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* the stock for this player now: MP3's row, without the items this board cannot use */
static s32 Item3ShopStockGet(s32 shop, s32 player)
{
    s32 row = item3ShopRow[shop][Item3TurnTierGet()][Item3RankGet(player)];
    s32 n = 0;
    s32 i;
    s32 id;

    for (i = 0; i < 7; i++) {
        id = item3ShopList[shop][row][i];
        if (id < 0 || (id != ITEM3_ITEM_BAG && !Item3Sellable(id))) {
            continue;
        }
        item3ShopList_[n++] = (s8)id;
    }
    item3ShopNum = n;
    return n;
}

/* "What item can I get for you today?" (0x3B05.. / "What'll it be?" 0x3D05..) built from the stock, in MP3's
   layout: name, then coin x price, then Item Descriptions and Back */
static void Item3ListTextMake(s32 shop, s32 tabs)
{
    s32 i;
    s32 t;

    item3ListText[0] = 0;
    for (t = 0; t < tabs; t++) {
        OrbTextCat(item3ListText, sizeof(item3ListText), "\x0C");
    }
    OrbTextCat(item3ListText, sizeof(item3ListText),
        (shop == ITEM3_SHOP_TOAD) ? "What item can I get for you today?" : "What'll it be?");
    for (i = 0; i < item3ShopNum; i++) {
        OrbTextCat(item3ListText, sizeof(item3ListText), "\n");
        for (t = 0; t < tabs + 2; t++) {
            OrbTextCat(item3ListText, sizeof(item3ListText), "\x0C");
        }
        OrbTextCat(item3ListText, sizeof(item3ListText), "\x0F");
        OrbTextCat(item3ListText, sizeof(item3ListText), Item3NameGet(item3ShopList_[i]));
        OrbTextCat(item3ListText, sizeof(item3ListText), "  " M3G_COIN_PRICE);
        if (Item3PriceGet(item3ShopList_[i]) < 10) {
            OrbTextCat(item3ListText, sizeof(item3ListText), " ");
        }
        OrbTextNumCat(item3ListText, sizeof(item3ListText), Item3PriceGet(item3ShopList_[i]));
    }
    OrbTextCat(item3ListText, sizeof(item3ListText), "\n");
    for (t = 0; t < tabs + 2; t++) {
        OrbTextCat(item3ListText, sizeof(item3ListText), "\x0C");
    }
    OrbTextCat(item3ListText, sizeof(item3ListText), "\x0FItem Descriptions\n");
    for (t = 0; t < tabs + 2; t++) {
        OrbTextCat(item3ListText, sizeof(item3ListText), "\x0C");
    }
    OrbTextCat(item3ListText, sizeof(item3ListText), "\x0F" "Back");
}

/* ---- CPU --------------------------------------------------------------------------------------- */

static s32 Item3StockIndex(s32 id)
{
    s32 i;

    for (i = 0; i < item3ShopNum; i++) {
        if (item3ShopList_[i] == id) {
            return i;
        }
    }
    return -1;
}

/* func_8011B4EC: Yes (0) / No (1) to the greeting. MP3's tree for Waluigi's Island: buy with 25 coins or more
   (leaf 0x0C96A846), else the low-coin leaf (0x0B54233C); on MP4's boards the star-position branches of the
   tree have nothing to look at, so the coin test decides. */
static s32 Item3ComTreeLeaf(u32 leaf, s32 player)
{
    s32 pct;

    switch (GWPlayer[player].diff) {
        case 0:
            pct = leaf & 0x7F;
            break;
        case 1:
            pct = (leaf >> 7) & 0x7F;
            break;
        case 2:
            pct = (leaf >> 14) & 0x7F;
            break;
        default:
            pct = (leaf >> 21) & 0x7F;
            break;
    }
    if (Item3Chance(pct)) {
        return (leaf >> 28) & 1;
    }
    return ((leaf >> 28) ^ 1) & 1;
}

/* a ported MP3 board's own shop trees (func_8011B188 / func_8011B4EC: D_8011E0C4 / E0CC / E0D4 [shop]):
   kind 0 = go in (0 yes), 1 = buy the Skeleton Key (0 yes), 2 = second look at the list (0 yes); -1 = as below */
s32 (*item3ComShopTreeHook)(s32 player, s32 kind) = NULL;

static s32 Item3ComShopTree(s32 player, s32 kind)
{
    return (item3ComShopTreeHook != NULL) ? item3ComShopTreeHook(player, kind) : -1;
}

static s32 Item3ComEnter(s32 player)
{
    s32 tree = Item3ComShopTree(player, 0);
    u32 leaf;

    if (tree >= 0) {
        return tree;
    }
    leaf = (BoardPlayerCoinsGet(player) >= 25) ? 0x0C96A846 : 0x0B54233C;
    return Item3ComTreeLeaf(leaf, player);
}

/* func_8011B188: the list index to buy, item3ShopNum + 1 = Back */
s32 Item3ComShopPick(s32 player, const s8 *list, s32 count)
{
    s32 chr = Item3ComChar(player);
    s32 coins = BoardPlayerCoinsGet(player);
    s32 found = -1;
    BOOL shopperOk = TRUE;
    s32 i;
    s32 id;

    (void)list;
    (void)count;
    for (i = 0; i < 16; i++) {
        id = item3ComWish[chr][i];
        found = Item3StockIndex(id);
        if (found == -1) {
            continue;
        }
        if (Item3PriceGet(id) + 20 > coins) {
            continue;
        }
        if (Item3Chance(item3ComWishPct[chr][i])) {
            break;
        }
    }
    if (i == 16) {
        found = -1;
    }
    if (found != -1) {
        if (Item3StockIndex(ITEM3_MAGIC_LAMP) == found) {
            return found;
        }
        if (Item3StockIndex(ITEM3_BOO_BELL) == found && Item3PriceGet(ITEM3_BOO_BELL) + 50 <= coins) {
            return found;
        }
        if (Item3StockIndex(ITEM3_CELLULAR_SHOPPER) == found && Item3Count(player, ITEM3_CELLULAR_SHOPPER) > 0) {
            found = -1;
            shopperOk = FALSE;
        }
    }
    if (Item3ComShopTree(player, 1) == 0 && coins >= Item3PriceGet(ITEM3_SKELETON_KEY)
        && Item3StockIndex(ITEM3_SKELETON_KEY) != -1) {
        return Item3StockIndex(ITEM3_SKELETON_KEY);
    }
    if (found != -1) {
        return found;
    }
    /* the second pass (tree D_8011DE00: star position; MP4 boards: always) */
    for (i = (Item3ComShopTree(player, 2) > 0) ? 16 : 0; i < 16; i++) {
        id = item3ComWish[chr][i];
        if (id == ITEM3_CELLULAR_SHOPPER && !shopperOk) {
            continue;
        }
        found = Item3StockIndex(id);
        if (found == -1 || Item3PriceGet(id) > coins) {
            continue;
        }
        if (Item3Chance(item3ComWishPct[chr][i])) {
            return found;
        }
    }
    found = Item3StockIndex(ITEM3_MUSHROOM);
    if (found != -1) {
        return found;
    }
    return item3ShopNum + 1;
}

/* ---- the bought item's icon -------------------------------------------------------------------- */

/* MP3 draws it at (160, 90) of its 320x240 screen: MP4 576x480 */
#define ITEM3_ICON_X 288.0f
#define ITEM3_ICON_Y 180.0f

static s16 Item3IconCreate(s32 bank, s16 *grpOut, s16 prio)
{
    void *data;
    ANIMDATA *anim;
    s16 sprite;
    s16 grp;

    *grpOut = -1;
    if (!Item3FileHas(ITEM3_FILE_ICONS)) {
        return -1;
    }
    data = HuDataSelHeapReadNum(Item3DataNum(ITEM3_FILE_ICONS), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) {
        return -1;
    }
    anim = HuSprAnimRead(data);
    sprite = HuSprCreate(anim, prio, (s16)bank);
    grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp, 0, sprite);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_NOANIM);
    HuSprPosSet(grp, 0, ITEM3_ICON_X, ITEM3_ICON_Y);
    HuSprScaleSet(grp, 0, 2.0f, 2.0f);
    HuSprTPLvlSet(grp, 0, 0.0f);
    *grpOut = grp;
    return sprite;
}

/* func_8010C814: the bag pulses when an item jumps out of it */
static void Item3BagPulse(s16 grp)
{
    float angle;

    Item3SePlay(ITEM3_SE_BAG);
    for (angle = 0.0f; angle < 180.0f; angle += 20.0f) {
        HuSprScaleSet(grp, 0, 2.0f * (sind(angle) * 1.5f + 1.0f), 2.0f * (1.0f - sind(angle) * 0.5f));
        HuPrcVSleep();
    }
    for (; angle < 360.0f; angle += 20.0f) {
        HuSprScaleSet(grp, 0, 2.0f * (sind(angle) * 0.5f + 1.0f), 2.0f * (1.0f - sind(angle) * 0.25f));
        HuPrcVSleep();
    }
    HuSprScaleSet(grp, 0, 2.0f, 2.0f);
}

/* the Item Bag: one weighted draw per empty slot, each shown rising out of the bag; a human presses A for
   each (MP3 help window 0x15), a CPU waits 30 frames */
static void Item3BagOpen(s32 player, s32 shop, s16 bagGrp)
{
    s16 grp2;
    s16 sprite2;
    s32 item;
    s32 i;
    s32 timer;
    float y;
    float scale;

    while (Item3FindEmpty(player) != -1) {
        item = Item3BagDraw(shop, player);
        timer = 30;
        while (1) {
            if (GWPlayer[player].com) {
                if (--timer < 0) {
                    break;
                }
            }
            else if (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) {
                break;
            }
            HuPrcVSleep();
        }
        BoardPlayerMotionStart(player, 2, 0);
        HuPrcSleep(5);
        if (bagGrp != -1) {
            Item3BagPulse(bagGrp);
        }
        BoardPlayerIdleSet(player);
        sprite2 = Item3IconCreate(item, &grp2, 0x0B);
        y = ITEM3_ICON_Y;
        scale = 0.0f;
        for (i = 0; i < 10; i++) {
            if (grp2 != -1) {
                HuSprPosSet(grp2, 0, ITEM3_ICON_X, y);
                HuSprTPLvlSet(grp2, 0, i * 25 / 255.0f);
                HuSprScaleSet(grp2, 0, 2.0f * scale, 2.0f * scale);
            }
            HuPrcVSleep();
            y -= 6.0f; /* MP3: 3 of 240 lines a frame */
            scale += 0.1f;
        }
        if (grp2 != -1) {
            HuSprScaleSet(grp2, 0, 2.0f, 2.0f);
            HuSprTPLvlSet(grp2, 0, 1.0f);
        }
        HuPrcSleep(10);
        GWPlayer[player].items[Item3FindEmpty(player)] = ITEM3_ITEM(item);
        if (grp2 != -1) {
            HuSprGrpKill(grp2);
        }
    }
}

/* ---- item descriptions (MBItemDescExec) --------------------------------------------------------- */

static void Item3DescExec(s32 player, s32 shop, s32 portrait)
{
    s32 choice = 0;
    s32 i;

    if (GWPlayer[player].com) {
        return;
    }
    while (1) {
        item3DescListText[0] = 0;
        OrbTextCat(item3DescListText, sizeof(item3DescListText), "Which item would you like to know about?");
        for (i = 0; i < item3ShopNum; i++) {
            OrbTextCat(item3DescListText, sizeof(item3DescListText), "\n\x0C\x0C\x0F");
            OrbTextCat(item3DescListText, sizeof(item3DescListText), Item3NameGet(item3ShopList_[i]));
        }
        OrbTextCat(item3DescListText, sizeof(item3DescListText), "\n\x0C\x0C\x0F" "Back");
        BoardWinCreateChoice(1, (uintptr_t)item3DescListText, -1, choice);
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice < 0 || choice >= item3ShopNum) {
            return;
        }
        Item3Say(PPC_MES_PTR(Item3DescText(item3ShopList_[choice])), Item3WinPortrait(PPC_MES_PTR(Item3DescText(item3ShopList_[choice]))));
    }
    (void)shop;
    (void)portrait;
}

/* ---- the shop ---------------------------------------------------------------------------------- */

/* the MP3 shop once its host stands there: checks, greeting, list, purchase. */
/* Kyle 12-18: no room for one more of the rule's items (MP3 items: an empty slot; orbs ask after the pick) */
static BOOL Item3ShopFull(s32 player)
{
    return Item3On() ? (Item3FindEmpty(player) == -1) : BoardShopMp3Full(player);
}

static void Item3ShopRun(s32 player, s32 shop, s32 portrait)
{
    s32 choice;
    s32 sel;
    s32 id;
    s32 price;
    s32 i;
    s32 com;
    s32 empty;
    s16 grp;
    s16 sprite;

    if (GWSystem.turn == GWSystem.max_turn) {
        Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_LAST_TURN]), portrait);
        return;
    }
    if (Item3ShopFull(player)) {
        Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_FULL]), portrait);
        return;
    }
    if (BoardPlayerCoinsGet(player) < 5) {
        Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_NO_COINS]), portrait);
        return;
    }
    while (1) {
        /* itemSelect: Yes / No / View Map */
        com = GWPlayer[player].com ? Item3ComEnter(player) : 0;
        BoardWinCreateChoice(2, Item3MesGet(item3ShopMes[shop][SHOP_MES_GREET]), portrait, com);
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
            Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_SAID_NO]), portrait);
            return;
        }
        if (!Item3On()) {
            /* Kyle 12-18 (MP3 shopkeeper, rule's items): the picked rule's list, prices and buy (shop.c);
               backing out of the list asks the greeting again, like MP3's Back */
            if (BoardShopMp3Buy(player, portrait)) {
                return;
            }
            if (GWPlayer[player].com) {
                Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_SAID_NO]), portrait); /* a CPU that wants none leaves */
                return;
            }
            continue;
        }
        /* restart: the list */
        while (1) {
            Item3ShopStockGet(shop, player);
            Item3ListTextMake(shop, (portrait != -1) ? 4 : 0);
            com = GWPlayer[player].com ? Item3ComShopPick(player, item3ShopList_, item3ShopNum) : 0;
            BoardWinCreateChoice(1, (uintptr_t)item3ListText, portrait, com);
            for (i = 0; i < item3ShopNum; i++) {
                if (item3ShopList_[i] >= 6 && Item3PriceGet(item3ShopList_[i]) > BoardPlayerCoinsGet(player)) {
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
            if (sel == item3ShopNum) {
                Item3DescExec(player, shop, portrait);
                continue;
            }
            break;
        }
        if (sel < 0 || sel > item3ShopNum) {
            if (GWPlayer[player].com) {
                Item3Say(Item3MesGet(item3ShopMes[shop][SHOP_MES_SAID_NO]), portrait);
                return;
            }
            continue; /* Back / B: to the greeting */
        }
        break;
    }
    id = item3ShopList_[sel];
    price = Item3PriceGet(id);
    /* MBCoinChangeCreate: the coins go at once, with MP4's coin count-down sound */
    for (i = 0; i < price; i++) {
        BoardPlayerCoinsAdd(player, -1);
        HuAudFXPlay(0xE);
        HuPrcSleep((price >= 20) ? 1 : 2);
    }
    HuAudFXPlay(0xF);
    HuPrcSleep(30 - ((price >= 20) ? price : price * 2) > 0 ? 30 - ((price >= 20) ? price : price * 2) : 1);
    if (id != ITEM3_ITEM_BAG) {
        empty = Item3FindEmpty(player);
        if (empty >= 0) {
            GWPlayer[player].items[empty] = ITEM3_ITEM(id);
        }
        sprite = Item3IconCreate(id, &grp, 0x0A);
    }
    else {
        sprite = Item3IconCreate((shop == ITEM3_SHOP_TOAD) ? ITEM3_ICON_BAG_TOAD : ITEM3_ICON_BAG_BOWSER, &grp, 0x0A);
    }
    Item3SePlay(ITEM3_SE_GOT);
    for (i = 0; i < 10; i++) {
        if (grp != -1) {
            HuSprTPLvlSet(grp, 0, i * 25 / 255.0f);
        }
        HuPrcVSleep();
    }
    if (grp != -1) {
        HuSprTPLvlSet(grp, 0, 1.0f);
    }
    if (id == ITEM3_ITEM_BAG) {
        Item3BagOpen(player, shop, grp);
    }
    HuPrcSleep(5);
    BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: the joy pose */
    HuPrcSleep(5);
    HuPrcSleep(20);
    BoardPlayerMotionEndWait(player);
    BoardPlayerIdleSet(player);
    HuPrcSleep(10);
    if (grp != -1) {
        HuSprGrpKill(grp);
    }
    (void)sprite;
}

/* shop.c: under MP4's (or an MP7 port's) shop building, once its host has come out */
void Item3ShopInBuildingExec(s32 player, s32 portrait)
{
    s32 shop = Item3ShopHostPick();

    (void)portrait;
    Item3ShopRun(player, shop, Item3ShopPortrait(shop));
}

/* MP3 GwSystem.forceShopHost 0: Toad 66 % */
s32 Item3ShopHostPick(void)
{
    return Item3Chance(0x42) ? ITEM3_SHOP_TOAD : ITEM3_SHOP_BABY_BOWSER;
}

void Item3ShopHostSet(s32 shop, s16 mdlId)
{
    if (shop == ITEM3_SHOP_TOAD || shop == ITEM3_SHOP_BABY_BOWSER) {
        item3HostMdl[shop] = mdlId;
    }
}

/* MP3 boards (their own shop spaces) and the Cellular Shopper. shop < 0: pick like MP3 (66 % Toad). */
void Item3ShopExec(s32 player, s32 shop, BOOL phone)
{
    s16 mdl;
    float s;
    float t;

    s16 stand = -1;

    if (Item1On()) {
        return; /* MP1: no items, no shops */
    }
    if (!phone && GWRulesGet() == 5 && !Item5On()) {
        Mp3PlayerStop(player);
        BoardEraMp5FreeItemGive(player);
        return;
    }
    if (shop < 0) {
        shop = Item3ShopHostPick();
    }
    if (Item5On() && !phone && GWItemStyleGet() == GW_ITEM_STYLE_CAPSULE) {
        /* Item Style Capsule Machine: a free capsule (shop.c does the same). The machine stands where the shop
           stand would, so no stand and no host */
        Mp3PlayerStop(player);
        Item5MachineExec(player, -1, 1.0f);
        HuPrcSleep(10);
        return;
    }
    mdl = phone ? -1 : item3HostMdl[shop];
    if (!phone && mdl == -1) {
        /* Kyle 12-17: on an MP3 board the player stops and MP3's shop stand springs up (mp3board.c) */
        stand = Mp3StandUp(player, (shop == ITEM3_SHOP_TOAD) ? MP3_STAND_TOAD : MP3_STAND_BABY_BOWSER);
        if (stand != -1) {
            if (shop != ITEM3_SHOP_TOAD) {
                Item3SePlay(ITEM3_SE_BOWSER_HI);
            }
            else if (BoardPlayerCoinsGet(player) < 5 || Item3ShopFull(player) || GWSystem.turn == GWSystem.max_turn) {
                Item3SePlay(ITEM3_SE_TOAD_SORRY);
            }
            else {
                Item3SePlay(ITEM3_SE_TOAD_HI);
            }
        }
    }
    if (mdl != -1) {
        /* the host springs up out of the ground (w06: scale y by sin, 11.25 degrees a frame) */
        Item3SePlay(ITEM3_SE_HOST_IN);
        BoardModelVisibilitySet(mdl, 1);
        for (t = 0.0f; t < 90.0f; t += 11.25f) {
            s = sind(t) / sind(50.0f);
            BoardModelScaleSet(mdl, 0.8f + 0.2f * s, s, 0.8f + 0.2f * s);
            HuPrcVSleep();
        }
        for (; t > 50.0f; t -= 11.25f) {
            s = sind(t) / sind(50.0f);
            BoardModelScaleSet(mdl, 0.8f + 0.2f * s, s, 0.8f + 0.2f * s);
            HuPrcVSleep();
        }
        BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        if (shop != ITEM3_SHOP_TOAD) {
            Item3SePlay(ITEM3_SE_BOWSER_HI);
        }
        else if (BoardPlayerCoinsGet(player) < 5 || Item3ShopFull(player) || GWSystem.turn == GWSystem.max_turn) {
            Item3SePlay(ITEM3_SE_TOAD_SORRY);
        }
        else {
            Item3SePlay(ITEM3_SE_TOAD_HI);
        }
    }
    if (Item2On()) {
        Item2ShopFaceExec(player,
            Item2WinPortrait((shop == ITEM3_SHOP_BABY_BOWSER) ? ITEM2_PORTRAIT_BABY_BOWSER : ITEM2_PORTRAIT_KOOPA)); /* MP2's stock and prices, MP3's host */
    } else if (Item5On() && GWItemStyleGet() == GW_ITEM_STYLE_CAPSULE) {
        Item5MachineExec(player, -1, 1.0f); /* over the phone */
    } else {
        Item3ShopRun(player, shop, Item3ShopPortrait(shop));
    }
    if (mdl != -1) {
        Item3SePlay(ITEM3_SE_HOST_OUT);
        for (t = 50.0f; t < 90.0f; t += 11.25f) {
            s = sind(t) / sind(50.0f);
            BoardModelScaleSet(mdl, 0.8f + 0.2f * s, s, 0.8f + 0.2f * s);
            HuPrcVSleep();
        }
        for (t = 90.0f; t > 0.0f; t -= 11.25f) {
            s = sind(t) / sind(50.0f);
            BoardModelScaleSet(mdl, 0.8f + 0.2f * s, s, 0.8f + 0.2f * s);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(mdl, 0);
    }
    Mp3StandDown(stand);
    HuPrcSleep(10);
}
