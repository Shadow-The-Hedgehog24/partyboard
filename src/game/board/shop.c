#include "game/board/era_rules.h"
#include "types.h"
#include "game/board/windmill.h"
#include "game/board/shop.h"
#include "game/audio.h"
#include "game/board/audio.h"
#include "game/board/com.h"
#include "game/board/com_path.h"
#include "game/board/item.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/board/item3.h"
#include "game/board/item2.h"
#include "game/board/itemdx.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/tutorial.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/disp.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"

#include "dolphin.h"
#include "ext_math.h"

#include "game/hsfex.h"

void
BoardPlayerMoveBetween(s32 player, s32 from, s32 to); /* player.h hides it from MWCC */

typedef struct {
    struct {
        u8 unk00_field0 : 1;
        u8 unk00_field1 : 4;
    };
    u8 unk01;
    s8 unk02;
    s8 unk03;
    s8 unk04;
    s8 item_id;
    s16 unk06;
} ShopWinWork;

typedef struct {
    struct {
        u8 unk00_field0 : 1;
        u8 unk00_field1 : 3;
    };
    char unk01[1];
    s16 unk02;
    u16 unk04;
} ItemGiveWork;

typedef struct {
    struct {
        u8 unk00_field0 : 1;
        u8 unk00_field1 : 2;
    };
    u8 unk01;
    s8 unk02;
    s8 unk03;
    u8 unk04;
    u8 unk05;
    s16 unk06;
} ItemChoiceWork;

static void
ExecShop(void);
static void
DestroyShop(void);
static void
PopupShop(void);
static void
CloseShop(void);
static void
CreateShopWin(void);
static void
UpdateShopWin(omObjData* arg0);
static void
SetShopWinItem(ShopWinWork* arg0, omObjData* arg1);
static void
PauseShopWin(void);
static void
StartItemGive(void);
static void
ExecItemGive(omObjData* arg0);
static void
MoveItemGive(omObjData* arg0, ItemGiveWork* arg1);
static void
ShrinkItemGive(omObjData* arg0, ItemGiveWork* arg1);
static void
WaitItemGive(omObjData* arg0, ItemGiveWork* arg1);
static void
GetShopItems(s32 arg0);
static void
GetDefaultShopItems(s32 arg0);
static void
SortShopItems(void);
static void
DecideComEnter(s32 arg0);
static void
DecideComBuy(s32 arg0);
static s32
GetComItemChoice(s32 arg0);
static void
WaitItemChoice(void);
static void
CreateShopItemChoice(s32 arg0, s32 arg1);
static s32
GetShopItemChoice(void);
static s32
GetShopItemWinChoice(void);
static void
MoveShopItemChoice(omObjData* arg0, ItemChoiceWork* arg1);
static void
UpdateShopItemChoice(omObjData* arg0);
static void
GetShopItemChoiceInput(ItemChoiceWork* arg0, omObjData* arg1, u32* arg2);

static s32 activeItemTbl[7]; /* Mario Party 4 Deluxe sells seven (itemdx.c ItemDxShopStock) */
static s32 choiceEnableTbl[8];
/* Mario Party 4 Deluxe items (itemdx.h): seven items (#257) in the list like the hut's, the shop's window shows the
   turning item and its line; Quit is index shopQuit (5 for the lists of five, 7 for Deluxe's seven) */
static s8 dxShopF;
static s8 shopRemoteF;
static s32 shopQuit = 5;

static s16 shopMdlIdx[2][1];
static s16* shopMdlPtr;
/* Grand Canal (v17z93): the shop is 800 wide and 600 high when it is open, and the only floor of
   that size on Mario Party 7's board is its two plazas in the south. A shop there is drawn at the
   size written in its model node (0.8 for the north one). The host hangs on the shop, so he takes
   the size with it; the camera's height and distance go with it too. 1 on every other board. */
static float shopScale[2] = { 1.0f, 1.0f };
static float shopScaleCurr = 1.0f;
static s8 shopPlayer;
static s16 angleVal;
static s32 comF;
static omObjData* itemChoiceObj;
static omObjData* itemGiveObj;
static omObjData* shopWinObj;
static Process* shopProc;

static s16 itemMdl = -1;
static s8 itemChoice = -1;

static BoardModelParam shopMdlParam[1] = { { 0x00070094, { 0, 1, 0, 0, 0 }, -1 } };

static s16 hostMdl = -1;
static s16 shopMot[3] = { -1, -1, -1 };

/* v17z171: a Mario Party 7 board's own orb shop building instead of Mario Party 4's (Kyle 2026-12-02:
   the MP7 boards match MP7 one to one). The board's create function sets it; BoardShopKill clears it.
   file: the building, its motion 0 opens it; mot: the keeper's idle, after-shopping and greeting
   motions (shopMotTbl's order); hostOfs: where the keeper stands inside, in the building's own space.
   The building stands on the shop's model node as it is, at the node's height and size. */
static s32 shopCustomFile = -1;
static s32 shopCustomMot[3];
static Vec shopCustomHostOfs;

void
BoardShopCustomSet(s32 file, s32* mot, Vec* hostOfs)
{
    s32 i;

    shopCustomFile = file;
    for (i = 0; i < 3; i++) {
        shopCustomMot[i] = mot[i];
    }
    shopCustomHostOfs = *hostOfs;
}

/* the keeper inside the open building, turned the way the building faces */
static void
ShopCustomHostPlace(s16 mdl)
{
    Vec pos;
    Vec rot;
    float s;
    float c;

    BoardModelPosGet(mdl, &pos);
    BoardModelRotGet(mdl, &rot);
    s = sind(rot.y);
    c = cosd(rot.y);
    BoardModelPosSet(BoardShopHostGet(), pos.x + shopCustomHostOfs.x * c + shopCustomHostOfs.z * s, pos.y + shopCustomHostOfs.y, pos.z - shopCustomHostOfs.x * s + shopCustomHostOfs.z * c);
    BoardModelRotSet(BoardShopHostGet(), 0.0f, rot.y, 0.0f);
}
static s8 itemCurChoice = -1;

/* ---- Mario Party 7 Orb Hut (Kyle 2026-12-11: Items MP7 turns every shop into an Orb Hut) ----------
   MP7 shopevent.c, step for step: last-turn and coin checks (5 coins), "Visit the Orb shop?", the keeper's
   welcome, three orbs drawn for this buyer (orb.c OrbHutStockGet) at prices by rank, "You got the X Orb...",
   and with three orbs held "Throw one away?". The shop building, keeper, camera, coin payment and the
   flight of the bought orb to the player are MP4's own (MP4 has no Orb Hut scene). Choosing: MP4's
   choice window (one row per orb with its price, then Quit) instead of MP7's shelf, with the orb's
   shell turning in MP4's item window below and its description beside it. */
static s8 orbHutF;
static s8 item3F; /* Kyle 2026-12-16: Items MP3 = Toad's Trading Post / Baby Bowser's Joint inside (item3shop.c) */
static s32 orbHutStock[ORB_SHOP_STOCK];
static s32 orbHutNum;
static s32 orbHutWinOrb = ORB_NONE;
static char orbHutText[512];
static char orbHutDesc[256];

#define ORB_HUT_SHELL_SCALE 1.0f /* the orb shell in the item window; MP4 items are drawn at 0.25 */

/* v17z247 (Kyle 12-11, shop screenshot): the keeper's portrait (window x 16..92, y 0..84) covered the first
   three text rows, the turning orb shell in the item window covered the start of its description, and the
   hut's own lines closed by themselves the moment they were typed out. MP4's own message data indents
   text beside a portrait or an item and ends every line with 0xFF (wait for A; BoardWinStartComKeySet
   counts the 0xFFs to press A for a CPU). The hut's strings are built here, so they get the same:
   ORB_HUT_TABS window tabs (24 each, code 0x0C) at the start of every row, one more before a choice
   (0x0F) so the pointing hand sits right of the portrait, and a closing 0xFF on lines that wait for A. */
#define ORB_HUT_TABS 4
static char orbHutWinBuf[2][640];
static char orbHutListBuf[640];
static char orbHutDescBuf[320];

static void
OrbHutIndentCopy(char* dst, s32 size, const char* src, s32 tabs, BOOL waitA)
{
    s32 n = 0;
    s32 i;
    BOOL lineStart = TRUE;
    u8 c;

    for (; *src != 0 && n < size - ORB_HUT_TABS - 4; src++) {
        c = (u8)*src;
        if (lineStart && tabs > 0) {
            for (i = 0; i < tabs; i++) {
                dst[n++] = 0x0C;
            }
            if (c == 0x0F) {
                dst[n++] = 0x0C;
            }
            lineStart = FALSE;
        }
        dst[n++] = (char)c;
        if (c == 0x1E || c == 0x1F || c == 0x1C || c == 0x0E) {
            /* a two-byte code: its argument is never a line break */
            src++;
            if (*src == 0) {
                break;
            }
            dst[n++] = *src;
        }
        else if (c == 0x0A) {
            lineStart = TRUE;
        }
    }
    if (waitA) {
        dst[n++] = (char)0xFF;
    }
    dst[n] = 0;
}

/* a line for a window: indented when the keeper's portrait is shown, waiting for A when 'waitA' */
static char*
OrbHutWinText(const char* text, s32 portrait, BOOL waitA)
{
    static s32 which;

    which ^= 1;
    OrbHutIndentCopy(orbHutWinBuf[which], sizeof(orbHutWinBuf[0]), text, (portrait != -1) ? ORB_HUT_TABS : 0, waitA);
    return orbHutWinBuf[which];
}

static void
OrbHutSay(char* text, s32 portrait)
{
    text = OrbHutWinText(text, portrait, TRUE);
    BoardWinCreate(2, (uintptr_t)text, portrait);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep(); /* let the old window's destructor run before the next one opens */
}

static s32
OrbHutAsk(char* text, s32 portrait, s32 comYes)
{
    text = OrbHutWinText(text, portrait, FALSE);
    BoardWinCreateChoice(2, (uintptr_t)text, portrait, 0);
    if (GWPlayer[shopPlayer].com) {
        if (comYes) {
            BoardComKeySetLeft();
        }
        else {
            BoardComKeySetRight();
        }
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return BoardWinChoiceGet() == 0;
}

/* the item window's choice while the orb list is open: 0..orbHutNum-1 an orb, 5 Quit, -1 none */
static s32
OrbHutWinChoice(void)
{
    s32 choice = BoardWinChoiceNowGet();

    if (choice < 0) {
        return -1;
    }
    return (choice < orbHutNum) ? choice : shopQuit;
}

static void
OrbHutWinItemSet(ShopWinWork* work, OMOBJ* obj)
{
    Vec dir;
    s32 orb = orbHutStock[work->unk02];

    if (orb == orbHutWinOrb) {
        return;
    }
    if (itemMdl != -1) {
        BoardModelKill(itemMdl);
        itemMdl = -1;
    }
    itemMdl = BoardModelCreate(OrbDataNum(OrbShellFile(orb)), NULL, 0);
    BoardModelLayerSet(itemMdl, 6);
    orbHutDesc[0] = 0;
    OrbTextCat(orbHutDesc, sizeof(orbHutDesc), OrbDescGet(orb));
    /* text right of the turning shell (drawn at window x 48, about 66 wide) like MP4's item names */
    OrbHutIndentCopy(orbHutDescBuf, sizeof(orbHutDescBuf), orbHutDesc, ORB_HUT_TABS, FALSE);
    HuWinMesSet(work->unk06, (uintptr_t)orbHutDescBuf);
    work->unk04 = 0;
    work->unk00_field1 = 0xF;
    orbHutWinOrb = orb;
    BoardCameraDirGet(&dir);
    obj->rot.y = BoardDAngleCalc(atan2d(-dir.x, -dir.z));
    OSf32tos16(&obj->rot.y, &angleVal);
}

/* CPU: the orb it wants most among those it can pay for, ORB_HUT_STOCK = none (Quit) */
static s32
OrbHutComChoice(void)
{
    s32 coins = BoardPlayerCoinsGet(shopPlayer);
    s32 best = -1;
    s32 bestValue = 0;
    s32 value;
    s32 i;

    for (i = 0; i < orbHutNum; i++) {
        if (OrbPriceGet(shopPlayer, orbHutStock[i]) > coins) {
            continue;
        }
        value = OrbComValue(shopPlayer, orbHutStock[i]);
        if (OrbFind(shopPlayer, orbHutStock[i]) != -1) {
            value /= 2;
        }
        value += BoardRandMod(5 + 5 * (3 - GWPlayer[shopPlayer].diff));
        if (value > bestValue) {
            bestValue = value;
            best = i;
        }
    }
    return (best < 0) ? orbHutNum : best;
}

/* the held orb a CPU would give up for 'orb': the slot of its least wanted orb, -1 = keep them all */
static s32
OrbHutComThrowSlot(s32 orb)
{
    s32 slot = -1;
    s32 low = OrbComValue(shopPlayer, orb);
    s32 value;
    s32 i;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(shopPlayer, i) == ORB_NONE) {
            continue;
        }
        value = OrbComValue(shopPlayer, OrbGetSlot(shopPlayer, i));
        if (value < low) {
            low = value;
            slot = i;
        }
    }
    return slot;
}

/* Which held orb to throw away: one row per held orb (a Bowser Suit stays), then "Keep them".
   The slot, or -1. */
static s32
OrbHutThrowPick(s32 orb)
{
    s32 slots[ORB_HOLD_MAX];
    s32 num = 0;
    s32 comSlot;
    s32 choice;
    s32 i;

    orbHutText[0] = 0;
    OrbTextCat(orbHutText, sizeof(orbHutText), "Which Orb do you want to throw away?");
    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(shopPlayer, i) == ORB_NONE) {
            continue;
        }
        slots[num++] = i;
        OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0F");
        OrbTextCat(orbHutText, sizeof(orbHutText), OrbNameGet(OrbGetSlot(shopPlayer, i)));
        OrbTextCat(orbHutText, sizeof(orbHutText), " Orb");
    }
    if (num == 0) {
        return -1;
    }
    OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0FKeep them");
    choice = num;
    if (GWPlayer[shopPlayer].com) {
        comSlot = OrbHutComThrowSlot(orb);
        for (i = 0; i < num; i++) {
            if (slots[i] == comSlot) {
                choice = i;
            }
        }
    }
    BoardWinCreateChoice(2, (uintptr_t)orbHutText, -1, GWPlayer[shopPlayer].com ? choice : 0);
    if (GWPlayer[shopPlayer].com) {
        BoardComKeySetUp(); /* the cursor already sits on its pick: only A */
    }
    BoardWinWait();
    BoardWinKill();
    choice = BoardWinChoiceGet();
    if (choice < 0 || choice >= num) {
        return -1;
    }
    return slots[choice];
}

/* ---- Item Style (v17z330, Kyle 2026-12-16) ----------------------------------------------------
   Settings page 2 picks the items (orbHutF: orbs are sold) and, apart from them, how they are sold
   (shopHutStyleF, GWItemStyleGet): Shop = the shop's list of five (Mario Party 4), Orb Hut = pick one of
   three drawn for this buyer (Mario Party 7). Orbs in a Shop: five orbs drawn like the hut's, cheapest first.
   Mario Party 4 items in an Orb Hut: three of the five Mario Party 4's shop drew for this buyer, in a list
   like the hut's (name and price per row, then Quit). The keeper's lines go with the items. */
static s8 shopHutStyleF;
static s8 itemHutF; /* Mario Party 4 items, Orb Hut style */

static s32
ShopHutStyleGet(void)
{
    s32 style = GWItemStyleGet();

    if (style == GW_ITEM_STYLE_ORBHUT) {
        return TRUE;
    }
    if (style == GW_ITEM_STYLE_SHOP) {
        return FALSE;
    }
    return OrbItemsOn(); /* no Capsule Machine yet: the style the items came with */
}

static const char* itemHutName[14] = {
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
static s8 itemPriceTbl[] = {
    5,
    5,
    15,
    15,
    10,
    10,
    15,
    15,
    15,
    15,
    0,
    25,
    30,
    30,
    0,
    0
};

static s32
ShopItemPrice(s32 item)
{
    if (dxShopF) {
        return ItemDxPriceGet(ITEMDX_OF_ITEM(item));
    }
    return itemPriceTbl[item];
}

static const char*
ShopItemName(s32 item)
{
    if (dxShopF) {
        return ItemDxNameGet(ITEMDX_OF_ITEM(item));
    }
    return itemHutName[item];
}

/* #257: Deluxe's seven, in its order (the Mushroom or Golden Mushroom, the Skeleton Key, then by weight) */
static void
ShopDxStockGet(s32 player)
{
    s8 list[7];
    s32 i;

    orbHutNum = ItemDxShopStock(player, list);
    for (i = 0; i < 7; i++) {
        activeItemTbl[i] = (i < orbHutNum && list[i] >= 0) ? ITEMDX_ITEM(list[i]) : -1;
    }
}

/* three of the shop's five, kept in the shop's order (the rest -1) */
static void
ItemHutStockPick(void)
{
    s32 keep[5] = { 0, 0, 0, 0, 0 };
    s32 have = 0;
    s32 num = 0;
    s32 n;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (activeItemTbl[i] >= 0) {
            have++;
        }
    }
    while (num < ORB_HUT_STOCK && num < have) {
        n = BoardRandMod(5);
        if (activeItemTbl[n] >= 0 && !keep[n]) {
            keep[n] = 1;
            num++;
        }
    }
    for (n = i = 0; i < 5; i++) {
        if (keep[i]) {
            activeItemTbl[n++] = activeItemTbl[i];
        }
    }
    for (; n < 5; n++) {
        activeItemTbl[n] = -1;
    }
    orbHutNum = num;
}

/* CPU: the item it wants most among those it can pay for and does not hold, orbHutNum = Quit */
static s32
ItemHutComChoice(void)
{
    s32 coins = BoardPlayerCoinsGet(shopPlayer);
    s32 best = orbHutNum;
    s32 bestValue = 0;
    s32 value;
    s32 i;

    for (i = 0; i < orbHutNum; i++) {
        if (ShopItemPrice(activeItemTbl[i]) > coins || BoardPlayerItemFind(shopPlayer, activeItemTbl[i]) != -1) {
            continue;
        }
        value = BoardComItemWeightGet(shopPlayer, activeItemTbl[i]);
        if (dxShopF) {
            value = ItemDxComBuyWeight(shopPlayer, ITEMDX_OF_ITEM(activeItemTbl[i]), value); /* #120 */
        }
        if (value > bestValue) {
            bestValue = value;
            best = i;
        }
    }
    if (best == orbHutNum) {
        comF = 1;
    }
    return best;
}

/* the hut-style list of Mario Party 4 items: the row picked (0..orbHutNum-1) or 5 for Quit */
static s32
ItemHutChoose(s32 portrait)
{
    s32 coins = BoardPlayerCoinsGet(shopPlayer);
    s32 comChoice;
    s32 choice;
    s32 price;
    s32 i;

    orbHutText[0] = 0;
    OrbTextCat(orbHutText, sizeof(orbHutText), "Which item do you want?");
    for (i = 0; i < orbHutNum; i++) {
        OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0F");
        OrbTextCat(orbHutText, sizeof(orbHutText), ShopItemName(activeItemTbl[i]));
        OrbTextCat(orbHutText, sizeof(orbHutText), "  ");
        price = ShopItemPrice(activeItemTbl[i]);
        OrbTextNumCat(orbHutText, sizeof(orbHutText), price);
        OrbTextCat(orbHutText, sizeof(orbHutText), (price == 1) ? " coin" : " coins");
    }
    OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0FQuit");
    comChoice = GWPlayer[shopPlayer].com ? ItemHutComChoice() : 0;
    CreateShopWin();
    OrbHutIndentCopy(orbHutListBuf, sizeof(orbHutListBuf), orbHutText, (portrait != -1) ? ORB_HUT_TABS : 0, FALSE);
    BoardWinCreateChoice(1, (uintptr_t)orbHutListBuf, portrait, comChoice);
    BoardWinPriSet(1000);
    for (i = 0; i < orbHutNum; i++) {
        if (ShopItemPrice(activeItemTbl[i]) > coins) {
            BoardWinChoiceDisable(i);
        }
    }
    if (GWPlayer[shopPlayer].com) {
        BoardComKeySetUp(); /* the cursor already sits on its pick: only A */
    }
    BoardWinWait();
    choice = BoardWinChoiceGet();
    BoardWinKill();
    PauseShopWin();
    HuPrcSleep(15);
    return (choice >= 0 && choice < orbHutNum) ? choice : shopQuit;
}

/* Mario Party 4 Deluxe's Cellular Shopper (itemdxuse.c, #084 item 18): the shop's list where the player stands, no
   building; the bought item goes straight into the player's slots */
void
BoardShopRemoteExec(s32 player)
{
    s32 portrait = BoardWinPortraitGet();
    s32 choice;
    s32 item;
    s32 price;
    s32 i;

    shopPlayer = player;
    orbHutF = 0;
    item3F = 0;
    dxShopF = ItemDxOn();
    itemHutF = 1;
    shopRemoteF = 1;
    shopQuit = dxShopF ? 7 : 5;
    if (dxShopF) {
        ShopDxStockGet(player);
    }
    else {
        GetShopItems(player);
        SortShopItems();
        ItemHutStockPick();
    }
    BoardStatusShowSetForce(player);
    BoardStatusShowSet(player, 1);
    choice = (orbHutNum > 0) ? ItemHutChoose(portrait) : shopQuit;
    if (choice >= 0 && choice < orbHutNum && activeItemTbl[choice] != -1) {
        item = activeItemTbl[choice];
        price = ShopItemPrice(item);
        for (i = 0; i < price; i++) {
            BoardPlayerCoinsAdd(player, -1);
            HuAudFXPlay(0xE);
            HuPrcSleep((price >= 20) ? 3 : 6);
        }
        HuAudFXPlay(0xF);
        BoardPlayerItemAdd(player, item);
        BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(5);
        BoardPlayerMotionEndWait(player);
        BoardPlayerIdleSet(player);
    }
    HuPrcSleep(2);
    if (itemMdl != -1) {
        BoardModelKill(itemMdl);
        itemMdl = -1;
    }
    BoardStatusShowSet(player, 0);
    itemHutF = 0;
    dxShopF = 0;
    shopRemoteF = 0;
    shopQuit = 5;
}

/* a bought item's model that the shop window never showed: start its flight over the player's head */
static void
ShopGiveFromHead(void)
{
    Vec pos;

    BoardPlayerPosGet(shopPlayer, &pos);
    BoardModelPosSet(itemMdl, pos.x, pos.y + 250.0f, pos.z);
}

static s8 orbHutQuietF; /* Kyle 12-18: on an MP3 board's stand (BoardShopMp3Buy): MP3's host has greeted already */

/* the purchase part of an Orb Hut, after the keeper's greeting; returns when the player leaves */
static void
OrbHutBuy(s32 portrait)
{
    s32 coins;
    s32 choice;
    s32 price;
    s32 orb;
    s32 throwSlot;
    s32 thrown;
    s32 delay;
    s32 comChoice;
    s32 i;
    float rotY;

    if (!orbHutQuietF) {
        OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_WELCOME, ORB_NONE, ORB_NONE), portrait);
    }
    if (shopHutStyleF) {
        orbHutNum = OrbHutStockGet(shopPlayer, orbHutStock);
    }
    else {
        orbHutNum = OrbShopStockGet(shopPlayer, orbHutStock, ORB_SHOP_STOCK); /* v17z330: Item Style Shop */
    }
    if (orbHutNum <= 0) {
        OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_SOLD_OUT, ORB_NONE, ORB_NONE), portrait);
        return;
    }
    coins = BoardPlayerCoinsGet(shopPlayer);
    orbHutText[0] = 0;
    OrbTextCat(orbHutText, sizeof(orbHutText), "Which Orb do you want?");
    for (i = 0; i < orbHutNum; i++) {
        OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0F");
        OrbTextCat(orbHutText, sizeof(orbHutText), OrbNameGet(orbHutStock[i]));
        OrbTextCat(orbHutText, sizeof(orbHutText), " Orb  ");
        price = OrbPriceGet(shopPlayer, orbHutStock[i]);
        OrbTextNumCat(orbHutText, sizeof(orbHutText), price);
        OrbTextCat(orbHutText, sizeof(orbHutText), (price == 1) ? " coin" : " coins");
    }
    OrbTextCat(orbHutText, sizeof(orbHutText), "\n\x0FQuit");
    comChoice = GWPlayer[shopPlayer].com ? OrbHutComChoice() : 0;
    orbHutWinOrb = ORB_NONE;
    itemChoice = -1;
    CreateShopWin();
    OrbHutIndentCopy(orbHutListBuf, sizeof(orbHutListBuf), orbHutText, (portrait != -1) ? ORB_HUT_TABS : 0, FALSE);
    BoardWinCreateChoice(1, (uintptr_t)orbHutListBuf, portrait, comChoice);
    BoardWinPriSet(1000);
    for (i = 0; i < orbHutNum; i++) {
        if (OrbPriceGet(shopPlayer, orbHutStock[i]) > coins) {
            BoardWinChoiceDisable(i);
        }
    }
    /* B leaves, as in MP7's hut (MP4's shop sets attribute 0x10, which turns B off) */
    if (GWPlayer[shopPlayer].com) {
        BoardComKeySetUp(); /* the cursor already sits on its pick: only A */
    }
    BoardWinWait();
    choice = BoardWinChoiceGet();
    BoardWinKill();
    PauseShopWin();
    HuPrcSleep(15);
    if (choice < 0 || choice >= orbHutNum) {
        OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_THANKS, ORB_NONE, ORB_NONE), portrait);
        return;
    }
    orb = orbHutStock[choice];
    price = OrbPriceGet(shopPlayer, orb);
    throwSlot = -1;
    if (BoardPlayerItemCount(shopPlayer) >= ORB_HOLD_MAX) {
        if (!OrbHutAsk(OrbHutLineGet(ORB_HUT_LINE_FULL, ORB_NONE, ORB_NONE), portrait, GWPlayer[shopPlayer].com && OrbHutComThrowSlot(orb) != -1)) {
            OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_THANKS, ORB_NONE, ORB_NONE), portrait);
            return;
        }
        throwSlot = OrbHutThrowPick(orb);
        if (throwSlot < 0) {
            OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_THANKS, ORB_NONE, ORB_NONE), portrait);
            return;
        }
    }
    while (!BoardStatusStopCheck(shopPlayer)) {
        HuPrcVSleep();
    }
    /* pay like MP4's shop, then the orb flies over to the player */
    delay = (price >= 20) ? 3 : 6;
    if (!orbHutQuietF) {
        rotY = BoardDAngleCalc(180.0f + BoardPlayerRotYGet(shopPlayer)); /* out of MP4's building (MP3's stand: stays) */
        BoardPlayerMotBlendSet(shopPlayer, rotY, 0xF);
    }
    for (i = 0; i < price; i++) {
        BoardPlayerCoinsAdd(shopPlayer, -1);
        HuAudFXPlay(0xE);
        HuPrcSleep(delay);
    }
    HuAudFXPlay(0xF);
    if (itemMdl == -1 || orbHutWinOrb != orb) {
        if (itemMdl != -1) {
            BoardModelKill(itemMdl);
        }
        itemMdl = BoardModelCreate(OrbDataNum(OrbShellFile(orb)), NULL, 0);
        BoardModelLayerSet(itemMdl, 6);
        orbHutWinOrb = orb;
        ShopGiveFromHead(); /* never shown in the window: from over the player's head, not the board's origin */
    }
    BoardModelVisibilitySet(itemMdl, 1);
    StartItemGive();
    while (!orbHutQuietF && !BoardPlayerMotBlendCheck(shopPlayer)) {
        HuPrcVSleep();
    }
    while (itemGiveObj) {
        HuPrcVSleep();
    }
    thrown = ORB_NONE;
    if (throwSlot >= 0) {
        thrown = OrbRemoveSlot(shopPlayer, throwSlot);
    }
    OrbAdd(shopPlayer, orb);
    BoardPlayerMotionShiftSet(shopPlayer, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(5);
    BoardPlayerMotionEndWait(shopPlayer);
    if (thrown != ORB_NONE) {
        OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_SWAPPED, thrown, orb), -1);
    }
    else {
        OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_GOT, orb, ORB_NONE), -1);
    }
    OrbHutSay(OrbHutLineGet(ORB_HUT_LINE_THANKS, ORB_NONE, ORB_NONE), portrait);
    HuPrcSleep(15);
}

/* Kyle 12-18 (chose "MP3 shopkeeper, rule's items"): an MP3 board's shop space under another game's items.
   MP3's stand, host, checks and Yes/No/View Map stay (item3shop.c Item3ShopRun); this is the rule's list and
   buy, at that game's prices, with no MP4 building: the orbs' hut list (three, or five under Item Style Shop;
   a full hand asks to throw one away), MP4's items (three, or all five under Item Style Shop), Deluxe's
   seven. The coins go and the bought item flies over to the player like MP4's shop. FALSE: backed out of an
   item list (MP3 asks its greeting again); TRUE: done. */
BOOL
BoardShopMp3Full(s32 player)
{
    if (OrbItemsOn()) {
        return FALSE; /* MP7 asks about a full hand after the pick */
    }
    return BoardPlayerItemCount(player) >= 3;
}

BOOL
BoardShopMp3Buy(s32 player, s32 portrait)
{
    BOOL done = TRUE;
    s32 item;
    s32 price;
    s32 delay;
    s32 i;

    shopPlayer = player;
    comF = 0;
    itemCurChoice = -1;
    item3F = 0;
    shopRemoteF = 0;
    orbHutF = OrbItemsOn();
    shopHutStyleF = ShopHutStyleGet();
    dxShopF = !orbHutF && ItemDxOn();
    itemHutF = !orbHutF;
    shopQuit = dxShopF ? 7 : 5;
    OSReport("shop: mp3 stand, items %d, style %d (%s)\n", GWItemsGet(), GWItemStyleGet(), orbHutF ? "orbs" : dxShopF       ? "deluxe"
                                                                                                            : shopHutStyleF ? "hut"
                                                                                                                            : "shop");
    BoardStatusShowSetForce(player);
    BoardStatusShowSet(player, 1);
    if (orbHutF) {
        orbHutQuietF = 1;
        OrbHutBuy(portrait);
        orbHutQuietF = 0;
    }
    else {
        if (dxShopF) {
            ShopDxStockGet(player);
        }
        else {
            GetShopItems(player);
            SortShopItems();
            if (shopHutStyleF) {
                ItemHutStockPick();
            }
            else {
                for (orbHutNum = 0; orbHutNum < 5 && activeItemTbl[orbHutNum] >= 0; orbHutNum++) {
                }
            }
        }
        itemCurChoice = (orbHutNum > 0) ? ItemHutChoose(portrait) : shopQuit;
        if (itemCurChoice < 0 || itemCurChoice >= orbHutNum || activeItemTbl[itemCurChoice] < 0) {
            itemCurChoice = -1;
            done = FALSE;
        }
        else {
            item = activeItemTbl[itemCurChoice];
            price = ShopItemPrice(item);
            while (!BoardStatusStopCheck(player)) {
                HuPrcVSleep();
            }
            delay = (price >= 20) ? 3 : 6;
            for (i = 0; i < price; i++) {
                BoardPlayerCoinsAdd(player, -1);
                HuAudFXPlay(0xE);
                HuPrcSleep(delay);
            }
            HuAudFXPlay(0xF);
            if (itemMdl == -1) {
                itemMdl = BoardModelCreate(BoardItemModelGet(item), NULL, 0);
                BoardModelLayerSet(itemMdl, 6);
                ShopGiveFromHead();
            }
            BoardModelVisibilitySet(itemMdl, 1);
            StartItemGive();
            while (itemGiveObj) {
                HuPrcVSleep();
            }
            if (item != 0xD) {
                BoardPlayerItemAdd(player, item); /* the Item Bag opens in the flight (MoveItemGive) */
            }
            BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            HuPrcSleep(5);
            BoardPlayerMotionEndWait(player);
            BoardPlayerIdleSet(player);
            HuPrcSleep(15);
        }
    }
    PauseShopWin();
    if (itemMdl != -1) {
        BoardModelKill(itemMdl);
        itemMdl = -1;
    }
    BoardStatusShowSet(player, 0);
    orbHutF = 0;
    itemHutF = 0;
    dxShopF = 0;
    shopQuit = 5;
    orbHutWinOrb = ORB_NONE;
    itemCurChoice = -1;
    return done;
}

static s8 defaultItemTbl[5] = {
    0x05,
    0x07,
    0x02,
    0x03,
    0x00
};

static s32 hostMessTbl[] = {
    MAKE_MESSID(0x0F, 0x04),
    MAKE_MESSID(0x0F, 0x07),
    MAKE_MESSID(0x0F, 0x0A),
    MAKE_MESSID(0x0F, 0x0D),
    MAKE_MESSID(0x0F, 0x10),
    MAKE_MESSID(0x0F, 0x13),
    MAKE_MESSID(0x0F, 0x04),
    MAKE_MESSID(0x0F, 0x24),
    MAKE_MESSID(0x0F, 0x24)
};

static s32 shopMotTbl[9][3] = {
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x01), DATA_MAKE_NUM(DATADIR_BGUEST, 0x03), DATA_MAKE_NUM(DATADIR_BGUEST, 0x04) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x09), DATA_MAKE_NUM(DATADIR_BGUEST, 0x0B), DATA_MAKE_NUM(DATADIR_BGUEST, 0x0C) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x0E), DATA_MAKE_NUM(DATADIR_BGUEST, 0x10), DATA_MAKE_NUM(DATADIR_BGUEST, 0x11) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x18), DATA_MAKE_NUM(DATADIR_BGUEST, 0x1A), DATA_MAKE_NUM(DATADIR_BGUEST, 0x1B) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x1D), DATA_MAKE_NUM(DATADIR_BGUEST, 0x1F), DATA_MAKE_NUM(DATADIR_BGUEST, 0x20) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x22), DATA_MAKE_NUM(DATADIR_BGUEST, 0x24), DATA_MAKE_NUM(DATADIR_BGUEST, 0x25) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x09), DATA_MAKE_NUM(DATADIR_BGUEST, 0x0B), DATA_MAKE_NUM(DATADIR_BGUEST, 0x0C) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x2A), DATA_MAKE_NUM(DATADIR_BGUEST, 0x2C), DATA_MAKE_NUM(DATADIR_BGUEST, 0x2D) },
    { DATA_MAKE_NUM(DATADIR_BGUEST, 0x2A), DATA_MAKE_NUM(DATADIR_BGUEST, 0x2C), DATA_MAKE_NUM(DATADIR_BGUEST, 0x2D) }
};

void
BoardShopHostSet(s16 arg0)
{
    hostMdl = arg0;
}

s16
BoardShopHostGet(void)
{
    return hostMdl;
}

void
BoardShopInit(void)
{
    BoardModelParam* var_r29;
    Vec sp1C;
    Vec sp10;
    Vec scale;
    s32 j;
    s32 i;
    s32 sp8[2] = { 0x00080000, 0x00100000 };

    /* v17z379: Mario Party 3 boards run their own shops, gates and hosts (mp3*.c); their space data is MP3's, so
     * MP4 shop flags there are not shops (v17z378 crashed creating an MP4 shop model on Creepy Cavern) */
    if (GWBoardCustomIsPic()) { /* MP1 boards thread 12-20: Mario Party 1 boards too */
        for (i = 0; i < 2; i++) {
            shopMdlIdx[i][0] = -1;
            shopScale[i] = 1.0f;
        }
        return;
    }
    for (i = 0; i < 2; i++) {
        scale.x = scale.y = scale.z = 1.0f;
        if (BoardSpaceLinkTransformGet(sp8[i], &sp1C, &sp10, &scale) == -1) {
            shopMdlIdx[i][0] = -1; /* v17z378: no shop space (Mario Party 3 boards run their own shops) */
            shopScale[i] = 1.0f;
            continue;
        }
        sp1C.y -= 5.0f;
        shopScale[i] = 1.0f;
        if (GWBoardCustomIsPort() && scale.x > 0.0f) {
            shopScale[i] = scale.x;
        }
        if (shopCustomFile != -1) {
            sp1C.y += 5.0f;
            shopMdlIdx[i][0] = BoardModelCreate(shopCustomFile, NULL, 0);
            BoardModelMotionStart(shopMdlIdx[i][0], 0, 0);
            BoardModelMotionSpeedSet(shopMdlIdx[i][0], 0.0f);
            BoardModelMotionTimeSet(shopMdlIdx[i][0], 0.0f);
            BoardModelPosSetV(shopMdlIdx[i][0], &sp1C);
            BoardModelRotSetV(shopMdlIdx[i][0], &sp10);
            if (shopScale[i] != 1.0f) {
                BoardModelScaleSet(shopMdlIdx[i][0], shopScale[i], shopScale[i], shopScale[i]);
            }
            BoardModelVisibilitySet(shopMdlIdx[i][0], 1);
            continue;
        }
        for (j = 0; j < 1; j++) {
            var_r29 = &shopMdlParam[j];
            shopMdlIdx[i][j] = BoardModelCreateParam(var_r29, &sp1C, &sp10);
            if (shopScale[i] != 1.0f) {
                BoardModelScaleSet(shopMdlIdx[i][j], shopScale[i], shopScale[i], shopScale[i]);
            }
        }
    }
    BoardModelVisibilitySet(hostMdl, 0);
    Item3GateBoardInit(); /* MP3 items on MP4's boards: Skeleton Key gates where the pipes were */
}

void
BoardShopKill(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 1; j++) {
            if (shopMdlIdx[i][j] != -1) {
                BoardModelKill(shopMdlIdx[i][j]);
                shopMdlIdx[i][j] = -1;
            }
        }
    }
    shopCustomFile = -1;
    Item3GateBoardKill();
}

void
BoardShopExec(s32 player, s32 space)
{
    if (BoardPlayerSizeGet(GWSystem.player_curr) == 2) {
        return;
    }
    if (Orb6ShopExec(player, space)) { /* v17z316: MP6's own Orb Hut (MP6 items rule, MP6 board) */
        return;
    }
    shopPlayer = player;
    BoardRollDispSet(0);
    shopProc = HuPrcChildCreate(ExecShop, 0x2003, 0x3800, 0, boardMainProc);
    HuPrcDestructorSet2(shopProc, DestroyShop);
    while (shopProc) {
        HuPrcVSleep();
    }
    BoardRollDispSet(1);
}

static void
ExecShop(void)
{
    Vec sp38;
    Vec sp2C;
    Vec sp20;
    Vec sp14;
    Vec sp8;
    float var_f30;
    float temp_f31;
    s16 temp_r25;
    s16 temp_r28;
    u32 var_r30;
    s32 var_r29;
    s32 temp_r27;
    s32 temp_r26;
    s32 temp_r24;
    s32 var_r23;
    s32 i;

    itemCurChoice = -1;
    temp_r27 = GWBoardGet();
    temp_r26 = BoardWinPortraitGet();
    comF = 0;
    temp_r28 = GWPlayer[shopPlayer].space_curr;
    if (BoardSpaceFlagGet(0, temp_r28) & 0x80000) {
        shopMdlPtr = shopMdlIdx[0];
        shopScaleCurr = shopScale[0];
    }
    else {
        shopMdlPtr = shopMdlIdx[1];
        shopScaleCurr = shopScale[1];
    }
    BoardPlayerIdleSet(shopPlayer);
    if (GWRulesGet() == 5 && !Item5On()) {
        BoardEraMp5FreeItemGive(shopPlayer);
        HuPrcEnd();
    }
    if (Item1On()) {
        HuPrcEnd(); /* Kyle 2026-12-16: Items Mario Party 1 = no items, the shops stay shut (walked past) */
    }
    if (Item5On() && GWItemStyleGet() == GW_ITEM_STYLE_CAPSULE) {
        /* MP5 capsules, Item Style Capsule Machine: the shop is a Capsule Machine, a free capsule for whoever
           passes (capmachine.c MBCapMachineExec, item5.c) */
        Item5MachineExec(shopPlayer, shopMdlPtr[0], shopScaleCurr);
        HuPrcEnd();
    }
    orbHutF = OrbItemsOn();
    item3F = !orbHutF && (Item3On() || Item2On()); /* MP3 / MP2 items: that game's own shop, whatever the Item Style */
    shopHutStyleF = ShopHutStyleGet();
    itemHutF = !orbHutF && !item3F && shopHutStyleF;
    dxShopF = !orbHutF && !item3F && ItemDxOn();
    if (dxShopF) {
        itemHutF = 1; /* Deluxe: the list of seven */
    }
    shopQuit = dxShopF ? 7 : 5;
    OSReport("shop: items %d, style %d (%s)\n", GWItemsGet(), GWItemStyleGet(), item3F ? "mp3" : shopHutStyleF ? "hut"
                                                                                                               : "shop");
    if (orbHutF) {
        /* MP7 order: the last turn first, then the 5 coins; three orbs held is asked about after the pick */
        {
            const char *hutLine = NULL;
            if (GWSystem.turn == GWSystem.max_turn) {
                hutLine = OrbHutLineGet(ORB_HUT_LINE_LAST_TURN, ORB_NONE, ORB_NONE);
            }
            else if (BoardPlayerCoinsGet(shopPlayer) < ORB_HUT_MIN_COINS) {
                hutLine = OrbHutLineGet(ORB_HUT_LINE_NO_COINS, ORB_NONE, ORB_NONE);
            }
            if (hutLine != NULL) {
                BoardWinCreate(2, (uintptr_t)OrbHutWinText((char *)hutLine, temp_r26, TRUE), temp_r26);
                BoardWinWait();
                BoardWinKill();
                return;
            }
        }
        if (0) {
            BoardWinCreate(2, 0, temp_r26);
            BoardWinWait();
            BoardWinKill();
            HuPrcEnd();
        }
    }
    var_r30 = 0;
    if (orbHutF || item3F) {
        /* MP3 asks nothing before its host comes out; its own checks follow (Item3ShopInBuildingExec) */
    }
    else if (BoardPlayerCoinsGet(shopPlayer) < 5) {
        var_r30 = MAKE_MESSID(15, 3);
    }
    if (!orbHutF && !item3F && BoardPlayerItemCount(shopPlayer) == 3) {
        var_r30 = MAKE_MESSID(15, 2);
    }
    if (!orbHutF && !item3F && GWSystem.turn == GWSystem.max_turn) {
        var_r30 = MAKE_MESSID(15, 1);
    }
    if (var_r30 != 0) {
        BoardWinCreate(0, var_r30, -1);
        BoardWinWait();
        BoardWinKill();
        HuPrcEnd();
    }
    /* v17z214: on the boards with a Mario Party 7 shop building, the steps up to the open shop go to the Dolphin log,
       so a stop there names its step */
    if (shopCustomFile != -1) {
        OSReport("shop: player %d com %d space %d, asking\n", shopPlayer, GWPlayer[shopPlayer].com, temp_r28);
    }
    if (!item3F) {
        if (orbHutF) {
            BoardWinCreateChoice(0, (uintptr_t)OrbHutLineGet(ORB_HUT_LINE_ASK, ORB_NONE, ORB_NONE), -1, 0);
        }
        else {
            BoardWinCreateChoice(0, MAKE_MESSID(15, 0), -1, 0);
        }
        DecideComEnter(shopPlayer);
        if (shopCustomFile != -1) {
            OSReport("shop: question up, waiting for the answer\n");
        }
        BoardWinWait();
        if (BoardWinChoiceGet() != 0) {
            HuPrcEnd();
        }
        BoardWinKill();
    }
    BoardAudSeqPause(0, 1, 1000);
    BoardStatusShowSetAll(0);
    temp_r25 = BoardSpaceLinkFlagSearch(0, temp_r28, 0x02000000);
    BoardSpacePosGet(0, temp_r28, &sp38);
    BoardSpacePosGet(0, temp_r25, &sp2C);
    VECSubtract(&sp2C, &sp38, &sp20);
    VECNormalize(&sp20, &sp20);
    temp_f31 = atan2d(-sp20.x, -sp20.z);
    sp14.x = -10.0f;
    sp14.y = temp_f31;
    sp14.z = 0.0f;
    sp8.x = 0.0f;
    sp8.y = 170.0f * shopScaleCurr;
    sp8.z = 0.0f;
    BoardCameraMotionStartEx(shopMdlPtr[0], &sp14, &sp8, 1360.0f * shopScaleCurr, -1.0f, 27);
    HuAudFXPlay(0x330);
    HuAudFXPlay(0x32D);
    if (shopCustomFile != -1) {
        OSReport("shop: going in, entry space %d, opening the building\n", temp_r25);
    }
    PopupShop();
    if (shopCustomFile != -1) {
        OSReport("shop: building open\n");
    }
    BoardModelMotionShiftSet(BoardShopHostGet(), shopMot[2], 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(4);
    BoardPlayerRotSet(shopPlayer, 0.0f, temp_f31, 0.0f);
    BoardPlayerMoveBetween(shopPlayer, temp_r28, temp_r25);
    BoardPlayerIdleSet(shopPlayer);
    BoardMusStart(1, 3, 0x7F, 0);
    while (!BoardModelMotionEndCheck(BoardShopHostGet())) {
        HuPrcVSleep();
    }
    BoardModelMotionStart(BoardShopHostGet(), shopMot[0], 0x40000001);
    BoardStatusShowSetForce(shopPlayer);
    BoardStatusShowSet(shopPlayer, 1);
    if (item3F) {
        if (Item2On()) {
            Item2ShopInBuildingExec(shopPlayer, temp_r26); /* MP2: Koopa's Item Shop (item2shop.c) */
        }
        else {
            Item3ShopInBuildingExec(shopPlayer, temp_r26);
        }
    }
    else if (orbHutF) {
        OrbHutBuy(temp_r26);
    }
    else {
        if (dxShopF) {
            ShopDxStockGet(shopPlayer);
        }
        else {
            GetShopItems(shopPlayer);
            SortShopItems();
            if (itemHutF) {
                ItemHutStockPick(); /* v17z330: Item Style Orb Hut, three of them */
            }
        }
    }
    while (!orbHutF && !item3F) {
        BoardWinCreateChoice(1, hostMessTbl[temp_r27], temp_r26, 0);
        BoardWinAttrSet(0x10);
        DecideComBuy(shopPlayer);
        BoardWinWait();
        var_r29 = BoardWinChoiceGet();
        if (var_r29 == 1) {
            BoardWinCreate(2, hostMessTbl[temp_r27] + 1, temp_r26);
            BoardWinWait();
            BoardWinKill();
            break;
        }
        if (var_r29 != 0) {
            BoardViewMapExec(shopPlayer);
            continue;
        }
        if (itemHutF) {
            itemCurChoice = ItemHutChoose(temp_r26);
        }
        else {
            CreateShopWin();
            BoardWinCreate(1, hostMessTbl[temp_r27] + 2, temp_r26);
            BoardWinPriSet(1000);
            for (i = 0; i < 5; i++) {
                var_r30 = MAKE_MESSID(15, activeItemTbl[i]);
                var_r30 += 0x16;
                BoardWinInsertMesSet(var_r30, i);
                var_r29 = itemPriceTbl[activeItemTbl[i]];
                if (var_r29 > BoardPlayerCoinsGet(shopPlayer)) {
                    BoardWinChoiceDisable(i);
                    choiceEnableTbl[i] = 0;
                }
                else {
                    choiceEnableTbl[i] = 1;
                }
            }
            choiceEnableTbl[5] = 1;
            BoardWinSpeedSet(0);
            BoardWinPause();
            BoardWinAttrSet(0x10);
            HuPrcSleep(0xF);
            var_r29 = GetComItemChoice(shopPlayer);
            CreateShopItemChoice(shopPlayer, var_r29);
            WaitItemChoice();
            itemCurChoice = GetShopItemChoice();
            BoardWinKill();
            HuPrcSleep(0xF);
        }
        if (itemCurChoice == -1 || itemCurChoice == shopQuit || itemCurChoice == 0x7F) {
            PauseShopWin();
        }
        else {
            PauseShopWin();
            while (!BoardStatusStopCheck(shopPlayer)) {
                HuPrcVSleep();
            }
            if (itemCurChoice == shopQuit) {
                BoardWinCreate(2, hostMessTbl[temp_r27] + 1, temp_r26);
                BoardWinWait();
                BoardWinKill();
                break;
            }
            temp_r24 = ShopItemPrice(activeItemTbl[itemCurChoice]);
            if (temp_r24 >= 20) {
                var_r23 = 3;
            }
            else {
                var_r23 = 6;
            }
            var_f30 = BoardDAngleCalc(180.0f + BoardPlayerRotYGet(shopPlayer));
            BoardPlayerMotBlendSet(shopPlayer, var_f30, 0xF);
            for (i = 0; i < temp_r24; i++) {
                BoardPlayerCoinsAdd(shopPlayer, -1);
                HuAudFXPlay(0xE);
                HuPrcSleep(var_r23);
            }
            HuAudFXPlay(0xF);
            if (itemMdl == -1) {
                itemMdl = BoardModelCreate(BoardItemModelGet(activeItemTbl[itemCurChoice]), NULL, 0);
                BoardModelLayerSet(itemMdl, 6);
                ShopGiveFromHead();
                BoardModelVisibilitySet(itemMdl, 1);
            }
            StartItemGive();
            while (!BoardPlayerMotBlendCheck(shopPlayer)) {
                HuPrcVSleep();
            }
            while (itemGiveObj) {
                HuPrcVSleep();
            }
            if (activeItemTbl[itemCurChoice] != 0xD) {
                BoardPlayerItemAdd(shopPlayer, activeItemTbl[itemCurChoice]);
            }
            BoardPlayerMotionShiftSet(shopPlayer, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            HuPrcSleep(5);
            BoardPlayerMotionEndWait(shopPlayer);
            HuPrcSleep(15);
            break;
        }
    }
    BoardAudSeqFadeOut(1, 1000);
    BoardModelVisibilitySet(itemMdl, 0);
    BoardModelMotionShiftSet(BoardShopHostGet(), shopMot[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    BoardStatusShowSet(shopPlayer, 0);
    BoardCameraTargetPlayerSet(shopPlayer);
    BoardCameraMotionWait();
    BoardCameraViewSet(1);
    BoardPlayerRotSet(shopPlayer, 0.0f, temp_f31, 0.0f);
    BoardPlayerMoveBetween(shopPlayer, temp_r25, temp_r28);
    BoardPlayerIdleSet(shopPlayer);
    BoardStatusShowSetAll(1);
    BoardCameraMotionWait();
    BoardAudSeqPause(0, 0, 1000);
    CloseShop();
    HuPrcEnd();
}

static void
DestroyShop(void)
{
    s16 temp_r30;
    s32 i;

    for (i = 0; i < 2; i++) {
        BoardModelHookReset(shopMdlIdx[0][i]);
    }
    temp_r30 = BoardShopHostGet();
    for (i = 0; i < 3; i++) {
        if (shopMot[i] != -1) {
            BoardModelMotionKill(temp_r30, shopMot[i]);
            shopMot[i] = -1;
        }
    }
    PauseShopWin();
    if (itemMdl != -1) {
        BoardModelKill(itemMdl);
        itemMdl = -1;
    }
    orbHutF = 0;
    itemHutF = 0;
    item3F = 0;
    dxShopF = 0;
    shopRemoteF = 0;
    shopQuit = 5;
    orbHutWinOrb = ORB_NONE;
    shopProc = NULL;
}

/* v17z187: MP4's shop plays its door sounds at frames 14 and 28 of its opening motion; a custom building's motion can be
   shorter (Pyramid Park's MP7 shop opens in 20 frames), so the waits for 28 never ended and the shop hung.
   Put the sound points at the same share of the building's own length (MP4's 28 of about 40), never past its end. */
static float
ShopDoorTime(float t)
{
    float max;

    if (shopCustomFile == -1) {
        return t;
    }
    max = BoardModelMotionMaxTimeGet(shopMdlPtr[0]);
    if (max <= 0.0f) {
        return 0.0f;
    }
    return t * max / 40.0f;
}

static void
PopupShop(void)
{
    s32 i;

    if (shopCustomFile != -1) {
        ShopCustomHostPlace(shopMdlPtr[0]);
    }
    else {
        for (i = 0; i < 2; i++) {
            BoardModelHookSet(shopMdlIdx[i][0], "shop_noko", BoardShopHostGet());
        }
    }
    for (i = 0; i < 3; i++) {
        shopMot[i] = BoardModelMotionCreate(BoardShopHostGet(), (shopCustomFile != -1) ? shopCustomMot[i] : shopMotTbl[GWBoardGet()][i]);
    }
    BoardModelMotionStart(BoardShopHostGet(), shopMot[0], 0x40000001);
    BoardModelVisibilitySet(BoardShopHostGet(), 1);
    BoardModelMotionStart(BoardShopHostGet(), 1, 0x40000001);
    BoardModelMotionStart(shopMdlPtr[0], 0, 0);
    BoardModelMotionSpeedSet(shopMdlPtr[0], 1.0f);
    omVibrate(shopPlayer, 0xC, 6, 6);
    HuAudFXPlay(0x32D);
    HuAudFXPlay(0x344);
    while (BoardModelMotionTimeGet(shopMdlPtr[0]) < ShopDoorTime(14.0f) && !BoardModelMotionEndCheck(shopMdlPtr[0])) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x32E);
    while (BoardModelMotionTimeGet(shopMdlPtr[0]) < ShopDoorTime(28.0f) && !BoardModelMotionEndCheck(shopMdlPtr[0])) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x32F);
    while (!BoardModelMotionEndCheck(shopMdlPtr[0])) {
        HuPrcVSleep();
    }
}

static void
CloseShop(void)
{
    BoardModelMotionStart(shopMdlPtr[0], 0, 0x40000004);
    while (BoardModelMotionTimeGet(shopMdlPtr[0]) > ShopDoorTime(28.0f) && !BoardModelMotionEndCheck(shopMdlPtr[0])) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x32F);
    while (BoardModelMotionEndCheck(shopMdlPtr[0]) == 0) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x32E);
    BoardModelAttrReset(shopMdlPtr[0], 0x40000004);
    BoardModelMotionSpeedSet(shopMdlPtr[0], 0.0f);
    BoardModelVisibilitySet(BoardShopHostGet(), 0);
}

static void
CreateShopWin(void)
{
    Vec sp8;
    omObjData* var_r31;
    ShopWinWork* var_r30;

    var_r31 = omAddObjEx(boardObjMan, 0x109, 0, 0, -1, UpdateShopWin);
    var_r30 = OM_GET_WORK_PTR(var_r31, ShopWinWork);
    var_r30->unk00_field0 = 0;
    var_r30->unk06 = -1;
    var_r30->unk00_field1 = 0xF;
    var_r30->item_id = -1;
    var_r30->unk02 = -1;
    var_r30->unk03 = -1;
    var_r30->unk01 = 0xC;
    var_r30->unk04 = 0;
    shopWinObj = var_r31;
    var_r30->unk06 = HuWinCreate(36.0f, HU_DISP_HEIGHT - 136, 0x1F8, 0x60, 0);
    HuWinMesSpeedSet(var_r30->unk06, 0);
    HuWinDrawNoSet(var_r30->unk06, 0x40);
    HuWinExAnimIn(var_r30->unk06);
    sp8.x = 84.0f;
    sp8.y = HU_DISP_HEIGHT - 88;
    sp8.z = 400.0f;
    var_r31->scale.x = var_r31->scale.y = var_r31->scale.z = 0.25f;
    Hu3D2Dto3D(&sp8, 1, &sp8);
    var_r31->trans.x = sp8.x;
    var_r31->trans.y = sp8.y;
    var_r31->trans.z = sp8.z;
    var_r31->scale.x = var_r31->scale.y = var_r31->scale.z = 1.0f;
}

static void
UpdateShopWin(omObjData* arg0)
{
    Vec spC;
    float var_f29;
    float var_f28;
    ShopWinWork* temp_r28;
    Mtx sp48;
    Mtx sp18;

    temp_r28 = OM_GET_WORK_PTR(arg0, ShopWinWork);
    if (temp_r28->unk00_field0 != 0 || BoardIsKill()) {
        if (temp_r28->unk06 != -1) {
            HuWinKill(temp_r28->unk06);
        }
        shopWinObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), arg0);
        return;
    }
    if (temp_r28->unk01 != 0) {
        temp_r28->unk01--;
        return;
    }
    temp_r28->unk02 = GetShopItemWinChoice();
    if (temp_r28->unk02 != -1) {
        if (temp_r28->unk04 == 90 && temp_r28->unk03 != temp_r28->unk02) {
            if (temp_r28->unk02 == shopQuit) {
                HuWinDispOff(temp_r28->unk06);
                if (temp_r28->unk00_field0 == 0) {
                    BoardModelVisibilitySet(itemMdl, 0);
                }
            }
            else {
                HuWinDispOn(temp_r28->unk06);
                SetShopWinItem(temp_r28, arg0);
                BoardModelVisibilitySet(itemMdl, 1);
                temp_r28->unk04 = 0;
            }
            temp_r28->unk03 = temp_r28->unk02;
        }
        if (itemChoice == 0x7F) {
            BoardModelVisibilitySet(itemMdl, 0);
            HuWinDispOff(temp_r28->unk06);
        }
        var_f29 = 0.0f;
        if (temp_r28->unk04 < 90) {
            temp_r28->unk04 += 15;
            if (temp_r28->unk04 > 90) {
                temp_r28->unk04 = 90;
            }
            OSs8tof32(&temp_r28->unk04, &var_f28);
            arg0->scale.x = arg0->scale.y = arg0->scale.z = 0.25 * sind(var_f28);
        }
        if (temp_r28->item_id == 5) {
            var_f29 = -12.5f;
        }
        arg0->rot.y = BoardDAngleCalc(arg0->rot.y + 2.0f);
        BoardCameraRotGet(&spC);
        MTXRotRad(sp48, 'y', MTXDegToRad(arg0->rot.y));
        MTXRotRad(sp18, 'x', MTXDegToRad(spC.x + 10.0f));
        MTXConcat(sp18, sp48, sp48);
        BoardModelMtxSet(itemMdl, &sp48);
        BoardModelRotSet(itemMdl, 0.0f, 0.0f, 0.0f);
        BoardModelPosSet(itemMdl, arg0->trans.x, arg0->trans.y + var_f29, arg0->trans.z);
        if (orbHutF) {
            BoardModelScaleSet(itemMdl, arg0->scale.x * ORB_HUT_SHELL_SCALE, arg0->scale.y * ORB_HUT_SHELL_SCALE, arg0->scale.z * ORB_HUT_SHELL_SCALE);
        }
        else {
            BoardModelScaleSet(itemMdl, arg0->scale.x, arg0->scale.y, arg0->scale.z);
        }
        OSf32tos16(&arg0->rot.y, &angleVal);
    }
}

static void
SetShopWinItem(ShopWinWork* arg0, omObjData* arg1)
{
    Vec spC;
    s32 var_r26;
    s8 temp_r28;

    if (orbHutF) {
        OrbHutWinItemSet(arg0, arg1);
        return;
    }
    temp_r28 = activeItemTbl[arg0->unk02];
    if (arg0->item_id != temp_r28) {
        if (itemMdl != -1) {
            BoardModelKill(itemMdl);
            itemMdl = -1;
        }
        var_r26 = BoardItemModelGet(temp_r28);
        itemMdl = BoardModelCreate(var_r26, NULL, 0);
        BoardModelLayerSet(itemMdl, 6);
        HuWinMesSet(arg0->unk06, BoardItemNameGet(temp_r28));
        arg0->unk04 = 0;
        arg0->item_id = temp_r28;
        arg0->unk00_field1 = temp_r28 & 0xF;
        if (temp_r28 == 4) {
            BoardModelMotionStart(itemMdl, 0, 0x40000001);
            BoardModelMotionSpeedSet(itemMdl, 0.033333335f);
        }
        BoardCameraDirGet(&spC);
        arg1->rot.y = BoardDAngleCalc(atan2d(-spC.x, -spC.z));
        OSf32tos16(&arg1->rot.y, &angleVal);
    }
}

static void
PauseShopWin(void)
{
    if (shopWinObj) {
        OM_GET_WORK_PTR(shopWinObj, ShopWinWork)->unk00_field0 = 1;
        shopWinObj = NULL;
    }
}

void
StartItemGive(void)
{
    Vec sp14;
    Vec sp8;
    omObjData* temp_r30;
    ItemGiveWork* temp_r29;
    Mtx sp20;

    temp_r30 = omAddObjEx(boardObjMan, 0x109, 0, 0, -1, ExecItemGive);
    itemGiveObj = temp_r30;
    temp_r29 = OM_GET_WORK_PTR(temp_r30, ItemGiveWork);
    temp_r29->unk00_field0 = 0;
    temp_r29->unk00_field1 = 0;
    temp_r29->unk04 = 0;
    temp_r29->unk02 = 0;
    BoardModelMotionStart(itemMdl, 0, 0);
    BoardModelMotionSpeedSet(itemMdl, 0.0f);
    BoardModelPosGet(itemMdl, &sp14);
    MTXIdentity(sp20);
    BoardModelMtxSet(itemMdl, &sp20);
    OSs16tof32(&angleVal, &temp_r30->scale.z);
    temp_r30->scale.z = -temp_r30->scale.z / 40.0f;
    temp_r30->scale.x = 0.25f;
    temp_r30->scale.y = 0.015f;
    BoardPlayerPosGet(shopPlayer, &sp8);
    temp_r30->trans.x = sp14.x;
    temp_r30->trans.y = sp14.y;
    temp_r30->trans.z = sp14.z;
    temp_r30->rot.y = sp8.y + 250.0f;
    temp_r30->rot.x = (sp8.x - sp14.x) / 50.0f;
    temp_r30->rot.z = (sp8.z - sp14.z) / 50.0f;
    itemGiveObj = temp_r30;
}

static void
ExecItemGive(omObjData* arg0)
{
    ItemGiveWork* temp_r29;
    float var_f30;

    temp_r29 = OM_GET_WORK_PTR(arg0, ItemGiveWork);
    if (temp_r29->unk00_field0 != 0 || BoardIsKill()) {
        itemGiveObj = NULL;
        BoardModelVisibilitySet(itemMdl, 0);
        omDelObjEx(HuPrcCurrentGet(), arg0);
        return;
    }
    if (temp_r29->unk04 != 0) {
        temp_r29->unk04--;
        return;
    }
    switch (temp_r29->unk00_field1) {
        case 0:
            MoveItemGive(arg0, temp_r29);
            break;
        case 1:
            ShrinkItemGive(arg0, temp_r29);
            break;
        case 2:
            WaitItemGive(arg0, temp_r29);
            break;
    }
    OSs16tof32(&angleVal, &var_f30);
    BoardModelPosSet(itemMdl, arg0->trans.x, arg0->trans.y, arg0->trans.z);
    if (orbHutF) {
        BoardModelScaleSet(itemMdl, arg0->scale.x * ORB_HUT_SHELL_SCALE, arg0->scale.x * ORB_HUT_SHELL_SCALE, arg0->scale.x * ORB_HUT_SHELL_SCALE);
    }
    else {
        BoardModelScaleSet(itemMdl, arg0->scale.x, arg0->scale.x, arg0->scale.x);
    }
    BoardModelRotYSet(itemMdl, var_f30);
}

static void
MoveItemGive(omObjData* arg0, ItemGiveWork* arg1)
{
    Vec sp1C;
    Vec sp10;
    float temp_f27;
    float var_f26;

    if (arg1->unk02 >= 50.0f) {
        arg1->unk02 = 0;
        if (!orbHutF && activeItemTbl[itemCurChoice] == 0xD) { /* an orb has no item bag (itemCurChoice is -1 then) */
            arg1->unk00_field1 = 2;
            BoardMakeRandomItem();
            BoardItemStart(GWSystem.player_curr, 0xD);
        }
        else {
            arg1->unk00_field1 = 1;
            arg1->unk04 = 0xF;
            BoardPlayerPosGet(shopPlayer, &sp1C);
            if (BoardPlayerSizeGet(shopPlayer) == 1) {
                arg0->rot.x = (sp1C.y + 30.0f - arg0->trans.y) / 22.5f;
            }
            else {
                arg0->rot.x = (sp1C.y + 70.0f - arg0->trans.y) / 22.5f;
            }
            arg0->trans.y = arg0->rot.y;
            arg0->scale.x = 1.0f;
        }
        return;
    }
    OSs16tof32(&arg1->unk02, &temp_f27);
    arg0->trans.y += 12.0f;
    if (arg1->unk02 >= 40.0f) {
        BoardPlayerPosGet(shopPlayer, &sp1C);
        arg0->scale.x = 1.0f;
        arg0->trans.x = sp1C.x;
        arg0->trans.z = sp1C.z;
        temp_f27 = 40.0f - (50.0f - temp_f27);
        temp_f27 = -0.08166667f * temp_f27 * temp_f27;
        arg0->trans.y += temp_f27;
        BoardCameraDirGet(&sp10);
        var_f26 = BoardDAngleCalc(atan2d(-sp10.x, -sp10.z));
        OSf32tos16(&var_f26, &angleVal);
    }
    else {
        arg0->scale.x += arg0->scale.y;
        arg0->trans.x += arg0->rot.x;
        arg0->trans.z += arg0->rot.z;
        OSs16tof32(&angleVal, &var_f26);
        var_f26 += arg0->scale.z;
        OSf32tos16(&var_f26, &angleVal);
    }
    if (arg0->trans.y < arg0->rot.y) {
        arg0->trans.y = arg0->rot.y;
    }
    arg1->unk02++;
}

static void
ShrinkItemGive(omObjData* arg0, ItemGiveWork* arg1)
{
    float var_f30;

    if (arg1->unk02 == 0) {
        HuAudFXPlay(0x30D);
    }
    if (arg1->unk02 >= 90) {
        arg1->unk00_field0 = 1;
        BoardModelVisibilitySet(itemMdl, 0);
        return;
    }
    OSs16tof32(&arg1->unk02, &var_f30);
    if (BoardPlayerSizeGet(shopPlayer) != 1) {
        var_f30 *= 1.5f;
    }
    if (var_f30 > 90.0f) {
        var_f30 = 90.0f;
    }
    arg0->scale.x = cosd(var_f30);
    arg0->trans.y += arg0->rot.x;
    angleVal += 8;
    if (angleVal > 360) {
        angleVal -= 360;
    }
    arg1->unk02 += 4;
}

static void
WaitItemGive(omObjData* arg0, ItemGiveWork* arg1)
{
    if (arg1->unk02 > 20) {
        BoardModelVisibilitySet(itemMdl, 0);
    }
    else {
        arg1->unk02++;
    }
    if (BoardItemDoneCheck()) {
        arg1->unk00_field0 = 1;
    }
}

static s8 itemPrioTbl[2][5][14] = { { { 0x14, 0x14, 0x0F, 0x0F, 0x05, 0x07, 0x05, 0x05, 0x00, 0x05, 0x00, 0x03, 0x00, 0x00 },
                                      { 0x0F, 0x0F, 0x0D, 0x0A, 0x0A, 0x0A, 0x0A, 0x05, 0x00, 0x07, 0x00, 0x05, 0x00, 0x00 },
                                      { 0x07, 0x07, 0x0E, 0x0C, 0x0A, 0x0A, 0x0A, 0x08, 0x05, 0x09, 0x00, 0x08, 0x00, 0x00 },
                                      { 0x0A, 0x0A, 0x0D, 0x0C, 0x0A, 0x0A, 0x07, 0x0A, 0x05, 0x05, 0x00, 0x08, 0x00, 0x00 },
                                      { 0x07, 0x07, 0x0D, 0x0A, 0x0D, 0x07, 0x0A, 0x0A, 0x07, 0x08, 0x00, 0x08, 0x00, 0x00 } },
                                    { { 0x0F, 0x0F, 0x12, 0x0F, 0x05, 0x05, 0x05, 0x05, 0x00, 0x05, 0x00, 0x02, 0x05, 0x05 },
                                      { 0x0F, 0x0F, 0x0D, 0x0A, 0x07, 0x0A, 0x07, 0x03, 0x00, 0x07, 0x00, 0x00, 0x05, 0x08 },
                                      { 0x05, 0x04, 0x0D, 0x0C, 0x0A, 0x05, 0x0A, 0x08, 0x05, 0x05, 0x00, 0x05, 0x08, 0x0A },
                                      { 0x07, 0x04, 0x0D, 0x0C, 0x08, 0x08, 0x07, 0x0A, 0x05, 0x05, 0x00, 0x05, 0x08, 0x08 },
                                      { 0x03, 0x02, 0x0D, 0x0A, 0x0D, 0x03, 0x08, 0x08, 0x07, 0x07, 0x00, 0x08, 0x08, 0x0A } } };

static s8 rankItemGroupTbl[2][4][3] = { { { 0x00, 0x01, 0x03 }, { 0x00, 0x02, 0x04 }, { 0x00, 0x02, 0x04 }, { 0x00, 0x02, 0x04 } },
                                        { { 0x00, 0x01, 0x03 }, { 0x00, 0x02, 0x04 }, { 0x00, 0x02, 0x04 }, { 0x00, 0x02, 0x04 } } };

static float cursorPosTbl[6][2] = { { 190.0f, 182.0f }, { 190.0f, 208.0f }, { 190.0f, 234.0f }, { 190.0f, 260.0f }, { 190.0f, 286.0f }, { 190.0f, 312.0f } };

static void
GetShopItems(s32 arg0)
{
    s32 temp_r25;
    s32 temp_r20;
    s32 temp_r19;
    s32 temp_r18;
    s32 var_r24;
    s32 var_r23;
    s32 temp_r22;
    s32 var_r27;
    s32 var_r26;
    s32 var_r28;
    s32 var_r29;
    s32 var_r30;

    temp_r22 = (GWSystem.max_turn > 0) ? (s32)(3.0f * ((float)GWSystem.turn / GWSystem.max_turn)) : 0;
    if (temp_r22 < 0) {
        temp_r22 = 0;
    }
    else if (temp_r22 > 2) {
        temp_r22 = 2;
    }
    if (BoardPlayerCoinsGet(arg0) < 30) {
        var_r27 = 0;
    }
    else {
        var_r27 = 1;
    }
    temp_r19 = rankItemGroupTbl[var_r27][(GWPlayer[arg0].rank >= 0 && GWPlayer[arg0].rank < 4) ? GWPlayer[arg0].rank : 0][temp_r22];
    activeItemTbl[0] = activeItemTbl[1] = activeItemTbl[2] = activeItemTbl[3] = activeItemTbl[4] = -1;
    temp_r20 = BoardPlayerCoinsGet(shopPlayer);
    if (GWBoardGet() == BOARD_ID_EXTRA1 || GWBoardGet() == BOARD_ID_EXTRA2) {
        GetDefaultShopItems(arg0);
        return;
    }
    var_r23 = 0;
    var_r29 = 0;
    while (var_r29 < 5) {
        temp_r18 = BoardRandMod(100);
        var_r26 = 0;
        for (var_r30 = 13; var_r30 >= 0; var_r30--) {
            temp_r25 = itemPrioTbl[var_r27][temp_r19][var_r30];
            if (temp_r25 != 0) {
                var_r26 += temp_r25;
                if (temp_r18 <= var_r26) {
                    var_r24 = 0;
                    for (var_r28 = 0; var_r28 < var_r29; var_r28++) {
                        if (var_r30 == activeItemTbl[var_r28]) {
                            var_r24 = 1;
                            break;
                        }
                    }
                    /* Windmillville, Mario Party 7 style: no Star on the board to warp to or move */
                    if ((WindmillMp7Style() || GWBoardStarHiddenCheck()) && (var_r30 == BOARD_ITEM_MAGIC_LAMP || var_r30 == BOARD_ITEM_CHOMP_CALL)) { /* v17z126: Pyramid Park MP7 style too */
                        var_r24 = 1;
                    }
                    if (var_r24 == 0 && (temp_r20 >= itemPriceTbl[var_r30] || var_r23 != 0)) {
                        var_r23 = 1;
                        activeItemTbl[var_r29] = var_r30;
                        break;
                    }
                }
            }
        }
        if (activeItemTbl[var_r29] != -1) {
            var_r29++;
        }
    }
}

static void
GetDefaultShopItems(s32 _unused)
{
    s32 rand;
    s32 slot;
    s32 table;

    rand = BoardRandMod(100);
    if (rand > 90) {
        table = 3;
    }
    else if (rand > 40) {
        table = BoardRandMod(2) + 1;
    }
    else {
        table = 0;
    }
    for (slot = 0; slot < ARRAY_COUNT(activeItemTbl); slot++) {
        activeItemTbl[slot] = defaultItemTbl[table];
    }
}

static void
SortShopItems(void)
{
    s32 sp8[5];
    s32 var_r29;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        sp8[i] = itemPriceTbl[activeItemTbl[i]];
    }
    for (i = 0; i < 4; i++) {
        for (j = 4; j >= i + 1; j--) {
            if (sp8[j] < sp8[j - 1]) {
                var_r29 = activeItemTbl[j];
                activeItemTbl[j] = activeItemTbl[j - 1];
                activeItemTbl[j - 1] = var_r29;
                var_r29 = sp8[j];
                sp8[j] = sp8[j - 1];
                sp8[j - 1] = var_r29;
            }
        }
    }
}

static void
DecideComEnter(s32 player)
{
    s32 space;
    s32 path_1;
    s32 path_2;
    s32 roll;
    u32 skip_chance;

    if (!GWPlayer[player].com) {
        return;
    }
    roll = GWPlayer[player].roll;
    switch (GWPlayer[player].diff) {
        case 0: // Easy
            skip_chance = 40;
            break;
        case 1: // Medium
            skip_chance = 20;
            break;
        case 2: // Hard
            skip_chance = 4;
            break;
        case 3: // Expert
            skip_chance = 0;
            break;
    }
    if (GWBoardGet() == BOARD_ID_EXTRA1 || GWBoardGet() == BOARD_ID_EXTRA2) {
        if (BoardPlayerCoinsGet(player) < 15) {
            BoardComKeySetRight(); // ie select NO
            return;
        }
    }
    else {
        space = GWPlayer[player].space_curr;
        path_1 = BoardComPathShortcutLenGet(space, 8, 0);
        path_2 = BoardComPathShortcutLenGet(space, 8, 1);
        if ((path_1 != 0 || path_2 != 0) && (BoardPlayerCoinsGet(player) >= 17 || (path_2 >= roll && path_1 >= roll)) && BoardPlayerCoinsGet(player) < 40 && ((path_1 < 20 && path_1 > 0) || (path_2 < 10 && path_2 > 0)) && BoardRandMod(100) > skip_chance) {
            BoardComKeySetRight();
            return;
        }
    }
    BoardComKeySetLeft();
}

static void
DecideComBuy(s32 arg0)
{
    if (!GWPlayer[arg0].com) {
        return;
    }
    if (comF != 0) {
        BoardComKeySetDown();
    }
    else {
        BoardComKeySetUp();
    }
}

// Return the index of the computer player's most desired item in the shop.
// If called for a non-computer player, returns 0
// If all items cannot be purchased (either because they cannot afford it, or because they already own it) then returns 5.
static s32
GetComItemChoice(s32 player)
{
    s16 _space;
    s32 num_coins;
    s32 choice = 0;
    s8 i_most_desired;
    s8 max_desire;
    s8 desire_for_item;
    s32 i;

    if (!GWPlayer[player].com) {
        return 0;
    }
    _space = GWPlayer[player].space_curr;
    num_coins = BoardPlayerCoinsGet(player);
    for (max_desire = i = 0; i < 5; i++) {
        if (num_coins >= itemPriceTbl[activeItemTbl[i]]) {
            desire_for_item = BoardComItemWeightGet(player, activeItemTbl[i]);
        }
        else {
            desire_for_item = 0;
        }
        if (BoardPlayerItemFind(player, activeItemTbl[i]) != -1) { // If the player has the item already
            desire_for_item = 0;
        }
        if (desire_for_item > max_desire) {
            max_desire = desire_for_item;
            i_most_desired = i;
        }
    }
    if (max_desire == 0) {
        comF = 1;
        choice = 5;
    }
    else {
        choice = i_most_desired;
    }
    return choice;
}

static void
WaitItemChoice(void)
{
    while (itemChoiceObj) {
        HuPrcVSleep();
    }
}

static void
CreateShopItemChoice(s32 arg0, s32 arg1)
{
    omObjData* temp_r30;
    ItemChoiceWork* var_r31;
    s16 spC;
#if VERSION_PAL
    s16 i;
    for (i = 0; i < 6; i++) {
        cursorPosTbl[i][0] = 190;
    }
#endif
    temp_r30 = omAddObjEx(boardObjMan, 0x7E01, 0, 0, -1, UpdateShopItemChoice);
    itemChoiceObj = temp_r30;
    itemChoice = -1;
    var_r31 = OM_GET_WORK_PTR(temp_r30, ItemChoiceWork);
    var_r31->unk00_field0 = 0;
    var_r31->unk00_field1 = arg0;
    var_r31->unk01 = 0xA;
    var_r31->unk05 = 0;
    var_r31->unk02 = 0;
    var_r31->unk03 = arg1;
    var_r31->unk06 = HuSprGrpCreate(1);
#if VERSION_PAL
    if (GWLanguageGet() != 0) {
        s16 winId = BoardWinIDGet();
        if (winId != -1) {
            WindowData* winP = &winData[winId];
            for (i = 0; i < 6; i++) {
                cursorPosTbl[i][0] = winP->pos_x + 96;
            }
        }
        else {
            for (i = 0; i < 6; i++) {
                cursorPosTbl[i][0] = 166;
            }
        }
    }
    temp_r30->trans.x = cursorPosTbl[0][0];
    temp_r30->trans.y = cursorPosTbl[0][1];
#else
    temp_r30->trans.x = cursorPosTbl[0][0];
    temp_r30->trans.y = cursorPosTbl[0][1];
    if (GWLanguageGet() != 0) {
        temp_r30->trans.x -= 24.0f;
    }
#endif
    if (GWPlayer[arg0].com) {
        var_r31->unk01 = GWMessDelayGet();
    }
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x55), 0x3DE, NULL, &spC);
    HuSprGrpMemberSet(var_r31->unk06, 0, spC);
    HuSprAttrSet(var_r31->unk06, 0, 8);
    HuSprPosSet(var_r31->unk06, 0, temp_r30->trans.x, temp_r30->trans.y);
}

static s32
GetShopItemChoice(void)
{
    return itemChoice;
}

static s32
GetShopItemWinChoice(void)
{
    ItemChoiceWork* var_r31;

    if (orbHutF || itemHutF) {
        return OrbHutWinChoice(); /* v17z330: the hut-style list of Mario Party 4 items too */
    }
    if (!itemChoiceObj) {
        return -1;
    }
    var_r31 = OM_GET_WORK_PTR(itemChoiceObj, ItemChoiceWork);
    return var_r31->unk02;
}

static void
MoveShopItemChoice(omObjData* arg0, ItemChoiceWork* arg1)
{
    u32 sp8;
    s32 temp_r28;
    s32 temp_r29;

    temp_r28 = arg1->unk02;
    arg0->trans.x = cursorPosTbl[arg1->unk02][0];
    arg0->trans.y = cursorPosTbl[arg1->unk02][1];
#if VERSION_NTSC
    if (GWLanguageGet() != 0) {
        arg0->trans.x -= 24.0f;
    }
#endif
    if (GWPlayer[arg1->unk00_field1].com) {
        GetShopItemChoiceInput(arg1, arg0, &sp8);
    }
    else {
        temp_r29 = GWPlayer[arg1->unk00_field1].port;
        sp8 = HuPadDStkRep[temp_r29] | HuPadBtnDown[temp_r29];
    }
    if (sp8 == 0x100) {
        if (choiceEnableTbl[arg1->unk02] == 0) {
            HuAudFXPlay(4);
            return;
        }
        if (arg1->unk02 != 5) {
            itemChoice = arg1->unk02;
        }
        HuAudFXPlay(2);
        if (GWPlayer[arg1->unk00_field1].com) {
            arg1->unk05 = 0x32;
        }
        else {
            arg1->unk05 = 5;
        }
        return;
    }
    if (sp8 == 0x200) {
        itemChoice = 0x7F;
        arg1->unk05 = 5;
        HuAudFXPlay(3);
    }
    if (sp8 == 4) {
        arg1->unk02++;
    }
    if (sp8 == 8) {
        arg1->unk02--;
    }
    if (arg1->unk02 < 0) {
        arg1->unk02 = 0;
    }
    if (arg1->unk02 >= 6) {
        arg1->unk02 = 5;
    }
    if (arg1->unk02 != temp_r28) {
        HuAudFXPlay(0);
        arg1->unk04 = 4;
    }
}

static void
UpdateShopItemChoice(omObjData* arg0)
{
    ItemChoiceWork* temp_r31;

    temp_r31 = OM_GET_WORK_PTR(arg0, ItemChoiceWork);
    if (temp_r31->unk00_field0 != 0 || BoardIsKill()) {
        HuSprGrpKill(temp_r31->unk06);
        itemChoiceObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), arg0);
        return;
    }
    if (temp_r31->unk05 != 0) {
        temp_r31->unk05--;
        if (temp_r31->unk05 == 0) {
            temp_r31->unk00_field0 = 1;
        }
    }
    else if (temp_r31->unk01 != 0) {
        temp_r31->unk01--;
    }
    else if (temp_r31->unk04 != 0) {
        temp_r31->unk04--;
    }
    else {
        MoveShopItemChoice(arg0, temp_r31);
    }
    HuSprPosSet(temp_r31->unk06, 0, arg0->trans.x, arg0->trans.y);
}

static void
GetShopItemChoiceInput(ItemChoiceWork* arg0, omObjData* arg1, u32* arg2)
{
    if (arg0->unk02 == arg0->unk03) {
        *arg2 = 0x100;
    }
    else {
        *arg2 = 4;
    }
}

void
BoardShopTutorialExec(s32 arg0)
{
    Vec sp48;
    Vec sp3C;
    Vec sp30;
    Vec sp24;
    Vec sp18;
    s32 sp14;
    s32 sp10;
    s16 sp8;
    float temp_f31;
    s16 temp_r27;
    s32 i;

    sp14 = GWBoardGet();
    sp10 = BoardWinPortraitGet();
    if (BoardSpaceFlagGet(0, arg0) & 0x80000) {
        shopMdlPtr = shopMdlIdx[0];
    }
    else {
        shopMdlPtr = shopMdlIdx[1];
    }
    temp_r27 = BoardSpaceLinkFlagSearch(0, arg0, 0x02000000);
    BoardSpacePosGet(0, arg0, &sp48);
    BoardSpacePosGet(0, temp_r27, &sp3C);
    VECSubtract(&sp3C, &sp48, &sp30);
    VECNormalize(&sp30, &sp30);
    temp_f31 = atan2d(-sp30.x, -sp30.z);
    sp24.x = -10.0f;
    sp24.y = temp_f31;
    sp24.z = 0.0f;
    sp18.x = 0.0f;
    sp18.y = 170.0f;
    sp18.z = 0.0f;
    BoardCameraMotionStartEx(shopMdlPtr[0], &sp24, &sp18, 1360.0f, -1.0f, 21);
    HuAudFXPlay(0x330);
    HuAudFXPlay(0x32D);
    PopupShop();
    BoardModelMotionShiftSet(BoardShopHostGet(), shopMot[2], 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(4);
    while (!BoardModelMotionEndCheck(BoardShopHostGet())) {
        HuPrcVSleep();
    }
    BoardModelMotionStart(BoardShopHostGet(), shopMot[0], 0x40000001);
    BoardTutorialHookExec(0x1C, 0);
    BoardModelMotionShiftSet(BoardShopHostGet(), shopMot[1], 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(30);
    CloseShop();
    for (i = 0; i < 2; i++) {
        BoardModelHookReset(shopMdlIdx[0][i]);
    }
    sp8 = BoardShopHostGet();
    for (i = 0; i < 3; i++) {
        if (shopMot[i] != -1) {
            BoardModelMotionKill(sp8, shopMot[i]);
            shopMot[i] = -1;
        }
    }
    PauseShopWin();
    if (itemMdl != -1) {
        BoardModelKill(itemMdl);
        itemMdl = -1;
    }
}
