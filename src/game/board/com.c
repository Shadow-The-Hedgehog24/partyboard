#include "game/board/itemdx.h"
#include "game/board/com.h"
#include "game/board/mp6hook.h"
#include "game/board/orb.h"
#include "game/board/item3.h"
#include "game/board/item2.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/board/com_path.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/tutorial.h"
#include "game/board/window.h"
#include "game/board/boo.h"
#include "game/chrman.h"
#include "game/board/com_char.h"

#include "ext_math.h"

#include "game/board/boo_house.h"

typedef BOOL (*UseCheckFunc)(s32 player, s32 item);

static void ExecComKeyLeft(void);
static void ExecComKeyRight(void);
static void ExecComKeyUp(void);
static void ExecComKeyDown(void);
static void ExecComKey(s32 player, s32 move, s32 vertical);
static s32 ChooseUseItem(s32 player);
static BOOL CheckMiniUse(s32 player, s32 item);
static BOOL CheckMegaUse(s32 player, s32 item);
static BOOL CheckSparkUse(s32 player, s32 item);
static BOOL CheckBoardChangeUse(s32 player, s32 item);
static BOOL CheckSwapUse(s32 player, s32 item);
static BOOL CheckBooUse(s32 player, s32 item);
static BOOL CheckLampUse(s32 player, s32 item);

static s8 itemUse = -1;

/* Rows 0-7: MP4's own lists, by character number. Rows 8-15 (COM_CHAR_*, com_char.h; Kyle 2026-12-11):
 * the new characters, each their own list (none copies a hero's). BoardComCharGet picks the row, so a
 * guest playing under a borrowed hero number still gets their own. */
static s8 comItemPreferTbl[COM_CHAR_MAX][SHOP_ITEMS_END] = {
    {   //Mario
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Luigi
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_CHOMP_CALL
    },   
    {   //Peach
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MEGA_HAMMER
    },   
    {   //Yoshi
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SPARKY_STICKER
    },    
    {   //Wario
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_SPARKY_STICKER
    },   
    {   //DK
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SPARKY_STICKER
    },   
    {   //Daisy
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM
    },   
    {   //Waluigi
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM
    },
    {   //Toad: Super Mini Mushroom
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Toadette: Chomp Call
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Boo: Boo's Crystal Ball, the only one who ranks it above the Magic Lamp
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Birdo: Mega Mushroom
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Dry Bones: Mini-Mega Hammer
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM
    },
    {   //Koopa Kid: Sparky Sticker
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM
    },
    {   //Bowser: Super Mega Mushroom
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM
    },
    {   //Lancelot (hold Z on Bowser): Warp Pipe; his own list, not Bowser's (Kyle 2026-12-11)
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_BOWSER_SUIT
    },
    {   //Pangoro (hold Z on Dry Bones): Bowser Suit; a brawler who likes to throw his weight around
        BOARD_ITEM_BOWSER_SUIT,
        BOARD_ITEM_MINI_MEGA_HAMMER,
        BOARD_ITEM_MEGA_MUSHROOM,
        BOARD_ITEM_SUPER_MEGA_MUSHROOM,
        BOARD_ITEM_MAGIC_LAMP,
        BOARD_ITEM_CHOMP_CALL,
        BOARD_ITEM_SPARKY_STICKER,
        BOARD_ITEM_SWAP_CARD,
        BOARD_ITEM_BOOS_CRYSTAL_BALL,
        BOARD_ITEM_WARP_PIPE,
        BOARD_ITEM_SUPER_MINI_MUSHROOM,
        BOARD_ITEM_MINI_MUSHROOM
    }
};

/* the favourite of rows 8-15 (rows 0-7 keep MP4's own character checks below) */
static const s8 comCharFavItem[COM_CHAR_MAX - CHARNO_MAX] = {
    BOARD_ITEM_SUPER_MINI_MUSHROOM, /* Toad */
    BOARD_ITEM_CHOMP_CALL, /* Toadette */
    BOARD_ITEM_BOOS_CRYSTAL_BALL, /* Boo (top of his list; the Crystal Ball check has no chance roll) */
    BOARD_ITEM_MEGA_MUSHROOM, /* Birdo */
    BOARD_ITEM_MINI_MEGA_HAMMER, /* Dry Bones */
    BOARD_ITEM_SPARKY_STICKER, /* Koopa Kid */
    BOARD_ITEM_SUPER_MEGA_MUSHROOM, /* Bowser */
    BOARD_ITEM_WARP_PIPE, /* Lancelot */
    BOARD_ITEM_BOWSER_SUIT /* Pangoro */
};

/* Whose likes a player's CPU follows (COM_CHAR_*). A guest plays under a hero's character number (the
 * lowest one nobody uses, chrman.c), so GWPlayer.character alone would hand them that hero's list and
 * favourite. */
s32 BoardComCharGet(s32 player)
{
    s32 character = GWPlayer[player].character;
    s16 guest;

    if (character < 0 || character >= CHARNO_MAX) {
        return 0;
    }
    guest = CharGuestGet(character);
    if (guest < 0 || guest >= CHAR_GUEST_MAX) {
        return character;
    }
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsLancelot(character)) {
        return COM_CHAR_LANCELOT;
    }
    if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(character)) {
        return COM_CHAR_PANGORO;
    }
    return COM_CHAR_TOAD + guest;
}

/* TRUE when the item is a new character's favourite and their CPU is on Easy or Normal */
static BOOL ComFavItemCheck(s32 player, s32 item)
{
    s32 row = BoardComCharGet(player);
    s32 diff = GWPlayer[player].diff;

    if (row < CHARNO_MAX || (diff != 0 && diff != 1)) {
        return FALSE;
    }
    return comCharFavItem[row - CHARNO_MAX] == item;
}

static UseCheckFunc comItemUseCheckFuncTbl[] = {
    CheckMiniUse,
    CheckMegaUse,
    CheckMiniUse,
    CheckMegaUse,
    CheckBoardChangeUse,
    CheckBoardChangeUse,
    CheckSwapUse,
    CheckSparkUse,
    NULL,
    CheckBoardChangeUse,
    NULL,
    CheckBooUse,
    CheckLampUse,
    NULL
};

static Vec comJunctionDirTbl[] = {
    {   0.0f,   0.0f, -72.0f },
    {  90.0f,  72.0f,   0.0f },
    { 180.0f,   0.0f,  72.0f },
    { 270.0f, -72.0f,   0.0f }
};

static void ExecComKeyLeft(void) {
    ExecComKey(GWSystem.player_curr, 0, 1);
}

void BoardComKeySetLeft(void) {
    BoardWinComKeyFuncSet(ExecComKeyLeft);
}

static void ExecComKeyRight(void) {
    ExecComKey(GWSystem.player_curr, 1, 1);
}

void BoardComKeySetRight(void) {
    BoardWinComKeyFuncSet(ExecComKeyRight);
}

static void ExecComKeyUp(void) {
    ExecComKey(GWSystem.player_curr, 0, 0);
}

void BoardComKeySetUp(void) {
    BoardWinComKeyFuncSet(ExecComKeyUp);
}

static void ExecComKeyDown(void) {
    ExecComKey(GWSystem.player_curr, 1, 0);
}

void BoardComKeySetDown(void) {
    BoardWinComKeyFuncSet(ExecComKeyDown);
}

static void ExecComKey(s32 player, s32 move, s32 vertical) {
    s32 comkey[4];
    s32 port;
    s16 delay;
    s32 dpad;

    comkey[0] = comkey[1] = comkey[2] = comkey[3] = 0;
    port = GWPlayer[player].port;
    delay = GWMessDelayGet();
    if (vertical == 0) {
        dpad = PAD_BUTTON_DOWN;
    } else {
        dpad = PAD_BUTTON_RIGHT;
    }
    if (move == 1) {
        comkey[port] = dpad;
        HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
    }
    comkey[port] = 0x100;
    HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
}

s8 BoardComPreferItemGet(s32 player, s8 *items, s8 num_items) {
    s32 character;
    s32 weight;
    s32 item;
    s32 prefer;
    s32 i;
    s32 j;

    character = BoardComCharGet(player);
    prefer = -1;
    weight = 100;
    for (i = 0; i < num_items; i++) {
        item = items[i];
        for (j = 0; j < SHOP_ITEMS_END; j++) {
            if (item == comItemPreferTbl[character][j]) {
                if (j < weight && (BoardPlayerItemFind(player, item) == -1 || item == BOARD_ITEM_MAGIC_LAMP || item == BOARD_ITEM_BOOS_CRYSTAL_BALL)) {
                    weight = j;
                    prefer = i;
                }
                break;
            }
        }
    }
    if (weight == 100) {
        return -1;
    }
    return prefer;
}

s8 BoardComPreferItemCheck(s32 player, s8 item1, s8 item2, s8 item3) {
    s8 items[3];
    s8 prefer;

    items[0] = item1;
    items[1] = item2;
    items[2] = item3;
    prefer = BoardComPreferItemGet(player, items, 3);
    return prefer;
}

s32 BoardComItemWeightGet(s32 player, s32 item) {
    s32 weight;
    s32 i;

    for (i = 0; i < SHOP_ITEMS_END; i++) {
        if (item == comItemPreferTbl[BoardComCharGet(player)][i]) {
            break;
        }
    }
    weight = 12-1-i;
    return weight;
}

s32 BoardComUseItemSlotGet(s32 player) {
    s32 slot;
    s32 item;

    if (!GWPlayer[player].com) {
        return -1;
    }
    item = -1;
    if (itemUse != -1) {
        item = itemUse;
    }
    if (boardTutorialUseItem >= 0 && boardTutorialUseItem <= 13) {
        item = boardTutorialUseItem;
        boardTutorialUseItem = -1;
    }
    if (item != -1) {
        slot = BoardPlayerItemFind(player, item);
    } else {
        slot = -1;
    }
    if (ItemDxOn()) {
        slot = ItemDxComSlotPick(player, slot); /* Deluxe #253 */
    }
    return slot;
}

s32 BoardComUseItemSet(s32 player, s32 item) {
    if (item == -1) {
        itemUse = -1;
        return 1;
    }
    if (BoardPlayerItemFind(player, item) != -1) {
        itemUse = item;
        return 1;
    }
    return 0;
}

BOOL BoardComUseItemCheck(s32 player) {
    s32 count;

    count = BoardPlayerItemCount(player);
    if (count <= 0) {
        return FALSE;
    }
    if (ChooseUseItem(player) != -1) {
        return TRUE;
    }
    return FALSE;
}

/* Mario Party 4 Deluxe's generic check (0x80071CBC, not decoded): use it */
static BOOL CheckDxGenUse(s32 player, s32 item) {
    (void)player;
    (void)item;
    return TRUE;
}

static s32 ChooseUseItem(s32 player) {
    s32 dxUse;
    s32 i;
    s32 j;
    s32 useItem;
    s32 weight;
    s32 item;
    s32 character;
    UseCheckFunc func;
    s8 result;

    useItem = -1;
    dxUse = -1;
    character = BoardComCharGet(player);
    weight = 100;
    for (i = 0; i < 3; i++) {
        item = GWPlayer[player].items[i];
        if (item == -1 || ORB_ITEM_IS_ORB(item) || ITEM3_ITEM_IS(item)) {
            continue; /* orbs: OrbComUseGet below; MP3 items: item3com.c (Item3SelectExec decides for a CPU) */
        }
        if (ItemDxOn()) {
            /* Mario Party 4 Deluxe (itemdxcom.c, #085): its own choice of check for every item */
            switch (ItemDxComUseCheck(player, ITEMDX_OF_ITEM(item))) {
                case ITEMDX_COM_NO:
                    func = NULL;
                    break;
                case ITEMDX_COM_MINI:
                    func = CheckMiniUse;
                    break;
                case ITEMDX_COM_GEN:
                    func = CheckDxGenUse;
                    break;
                case ITEMDX_COM_BOO:
                    func = CheckBooUse;
                    break;
                case ITEMDX_COM_LAMP:
                    func = CheckLampUse;
                    break;
                default:
                    func = (item >= 0 && item < 14) ? comItemUseCheckFuncTbl[item] : NULL;
                    break;
            }
        } else {
            func = (item >= 0 && item < 14) ? comItemUseCheckFuncTbl[item] : NULL;
        }
        if (!func) {
            continue;
        }
        result = func(player, item);
        if (result && ItemDxOn() && ITEMDX_NEW_IS(item)) {
            if (dxUse == -1) {
                dxUse = item; /* Deluxe's new items come after MP4's own list */
            }
            continue;
        }
        if (result) {
            for (j = 0; j < SHOP_ITEMS_END; j++) {
                if (item == comItemPreferTbl[character][j]) {
                    if (j < weight) {
                        weight = j;
                    }
                    break;
                }
            }
        }
    }
    if (weight == 100 && dxUse != -1) {
        itemUse = dxUse;
        return dxUse;
    }
    if (weight == 100) {
        useItem = OrbItemsOn() ? OrbComUseGet(player) : -1;
        if (Item2On()) {
            useItem = Item2ComUseGet(player); /* MP2 items (item2use.c) */
        } else if (Item3On()) {
            /* MP3 items: the menu asks Item3ComUseSlot again and may still keep the item (item3use.c) */
            s32 slot = Item3ComUseSlot(player);

            useItem = (slot >= 0) ? GWPlayer[player].items[slot] : -1;
        }
        if (useItem != -1) {
            itemUse = useItem;
        }
        return useItem;
    }
    useItem = comItemPreferTbl[character][weight];
    if (useItem == -1) {
        itemUse = -1;
    } else if (BoardPlayerItemFind(player, useItem) != -1) {
        itemUse = useItem;
    }
    return useItem;
}

static BOOL CheckMiniUse(s32 player, s32 item) {
    s32 space;
    s32 star_dist_pipe;
    s32 star_dist_no_pipe;
    s32 diff;
    s32 character;
    s32 force_use_mini;
    s32 max_dist;
    s32 chance;

    force_use_mini = 0;
    space = GWPlayer[player].space_curr;
    diff = GWPlayer[player].diff;
    character = BoardComCharGet(player);
    switch (diff) {
        case 0:
            chance = 50;
            break;
        case 1:
            chance = 25;
            break;
        case 2:
            chance = 5;
            break;
        case 3:
            chance = 0;
            break;
    }
    if (((diff == 0 || diff == 1) && character == 1) || ComFavItemCheck(player, item)) {
        chance = 7;
    }
    if (GWBoardGet() != BOARD_ID_EXTRA1 && GWBoardGet() != BOARD_ID_EXTRA2) {
        star_dist_pipe = BoardComPathShortcutLenGet(space, 8, 0);
        star_dist_no_pipe = BoardComPathShortcutLenGet(space, 8, 1);
    } else {
        star_dist_pipe = 999;
        star_dist_no_pipe = BoardComPathBestGetFlag(space, 0x10000000, 10);
        if ((GWBoardGet() == BOARD_ID_EXTRA2 || GWBoardGet() == BOARD_ID_EXTRA1) && BoardRandMod(100) < 60) {
            force_use_mini = 1;
        }
    }
    switch (GWPlayer[player].diff) {
        case 0:
            max_dist = 5;
            break;
        case 1:
            max_dist = 7;
            break;
        case 2:
            max_dist = 9;
            break;
        case 3:
            max_dist = 10;
            break;
    }
    if ((star_dist_no_pipe < max_dist || star_dist_pipe < max_dist || force_use_mini != 0) && BoardRandMod(100) >= chance) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CheckMegaUse(s32 player, s32 item) {
    s32 short_len;
    s32 character;
    s32 space;
    s32 diff;
    s16 path_len;
    s16 max_len;
    s16 space_search;
    s16 space_other;
    s16 i;

    diff = GWPlayer[player].diff;
    character = BoardComCharGet(player);
    switch (diff) {
        case 0:
            max_len = 5;
            break;
        case 1:
            max_len = 7;
            break;
        case 2:
            max_len = 9;
            break;
        case 3:
            max_len = 10;
            break;
    }
    if (((diff == 0 || diff == 1) && character == 0) || ((diff == 0 || diff == 1) && character == 5) || ComFavItemCheck(player, item)) {
        max_len = 8;
    }
    if (GWBoardGet() != BOARD_ID_EXTRA1 || BoardRandMod(100) >= 60) {
        space = GWPlayer[player].space_curr;
        short_len = BoardComPathShortcutLenGet(space, 8, 0);
        space_search = GWPlayer[player].space_curr;
        for (i = 0; i < 4; i++) {
            if (i != player) {
                space_other = GWPlayer[i].space_curr;
                path_len = BoardComPathLenGet(space_search, space_other);
                if (path_len < max_len + 20 && path_len > 0 && GWTeamGet() && i == BoardPlayerSameTeamFind(player)) {
                    return FALSE;
                }
            }
        }
        if (GWBoardGet() != BOARD_ID_EXTRA1 && GWBoardGet() != BOARD_ID_EXTRA2 && short_len < 10 && short_len > 0) {
            return FALSE;
        }
    }
    if (BoardPlayerItemFind(player, item) != -1) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CheckSparkUse(s32 player, s32 item) {
    s32 length;
    s32 diff;
    s32 space_other;
    s32 space;
    s32 character;
    s32 i;
    s32 chance;

    space = GWPlayer[player].space_curr;
    diff = GWPlayer[player].diff;
    character = BoardComCharGet(player);
    switch (diff) {
        case 0:
            chance = 50;
            break;
        case 1:
            chance = 25;
            break;
        case 2:
            chance = 5;
            break;
        case 3:
            chance = 0;
            break;
    }
    if (((diff == 0 || diff == 1) && character == 7) || ComFavItemCheck(player, item)) {
        chance = 7;
    }
    for (i = 0; i < 4; i++) {
        if (i != player) {
            space_other = GWPlayer[i].space_curr;
            length = BoardComPathLenGet(space_other, space);
            if (length > 0 && length <= 15 && BoardPlayerItemFind(player, item) != -1 && BoardRandMod(0x64) >= chance) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static BOOL CheckBoardChangeUse(s32 player, s32 item) {
    s32 diff;
    s32 character;
    s32 mini_len;
    s32 non_mini_len;
    s32 search_space;
    s32 space;
    s32 length_min;
    s32 length;
    s32 chance;
    s32 i;

    diff = GWPlayer[player].diff;
    character = BoardComCharGet(player);
    switch (diff) {
        case 0:
            chance = 0x32;
            break;
        case 1:
            chance = 0x19;
            break;
        case 2:
            chance = 5;
            break;
        case 3:
            chance = 0;
            break;
    }
    if ((((item == 4 && character == 4) || (item == 5 && (character == 6 || character == 3))) && (diff == 0 || diff == 1))
        || ComFavItemCheck(player, item)) {
        chance = 7;
    }
    length_min = 999;
    for (i = 0; i < 4; i++) {
        if (player == i) {
            continue;
        }
        search_space = GWPlayer[i].space_curr;
        if (!GWTeamGet() || i != BoardPlayerSameTeamFind(player)) {
            space = GWPlayer[i].space_curr;
            if (GWBoardGet() == BOARD_ID_EXTRA1) {
                if (BoardComPathBestGetFlag(search_space, 0x10000000, 10) != -1) {
                    length = 10;
                } else {
                    length = 0;
                }
            } else if (GWBoardGet() == BOARD_ID_EXTRA2) {
                if (BoardComPathBestGetFlag(search_space, 0x200000, 10) != -1 || BoardComPathBestGetFlag(search_space, 0x400000, 10) != -1) {
                    length = 10;
                } else {
                    length = 0;
                }
            } else {
                length = BoardComPathShortcutLenGet(space, 8, 0);
            }
            if (length != 0 && length < length_min) {
                length_min = length;
            }
        }
    }
    if ((length_min > 0xF && length_min != 999) || (GWTeamGet() && i == BoardPlayerSameTeamFind(player))) {
        return FALSE;
    }
    space = GWPlayer[player].space_curr;
    mini_len = BoardComPathShortcutLenGet(space, 8, 0);
    non_mini_len = BoardComPathShortcutLenGet(space, 8, 1);
    if (BoardPlayerItemFind(player, item) != -1 && BoardRandMod(0x64) >= chance) {
        if ((mini_len == 0 || non_mini_len == 0) && length_min == 999) {
            return TRUE;
        }
        if (mini_len > length_min || non_mini_len > length_min) {
            return TRUE;
        }
        if (mini_len > 10 || non_mini_len > 10) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL CheckSwapUse(s32 player, s32 item) {
    s32 diff;
    s32 team_player;
    s32 character;
    s32 item_count;
    s32 chance;
    s32 i;

    diff = GWPlayer[player].diff;
    character = BoardComCharGet(player);
    switch (diff) {
        case 0:
            chance = 0x32;
            break;
        case 1:
            chance = 0x19;
            break;
        case 2:
            chance = 5;
            break;
        case 3:
            chance = 0;
            break;
    }
    if (((diff == 0 || diff == 1) && character == 2) || ComFavItemCheck(player, item)) {
        chance = 7;
    }
    for (item_count = i = 0; i < 4; i++) {
        if (i != player) {
            item_count += BoardPlayerItemCount(i);
        }
    }
    if (item_count == 0) {
        return FALSE;
    }
    if (GWTeamGet()) {
        team_player = BoardPlayerSameTeamFind(player);
        for (item_count = i = 0; i < 4; i++) {
            if (team_player != i && i != player) {
                item_count += BoardPlayerItemCount(i);
            }
        }
        if (item_count == 0) {
            return FALSE;
        }
    }
    if (BoardPlayerItemFind(player, item) != -1 && BoardRandMod(0x64) >= chance) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CheckBooUse(s32 player, s32 item) {
    if (BoardPlayerCoinsGet(player) < 5) {
        return FALSE;
    }
    if (BoardBooComUseCheck(player) == 0) {
        return FALSE;
    }
    if (BoardPlayerItemFind(player, item) == -1) {
        return FALSE;
    }
    return TRUE;
}

static BOOL CheckLampUse(s32 player, s32 item) {
    if ((BoardPlayerCoinsGet(player) >= 0x14 || GWSystem.last5_effect == 4) && BoardPlayerItemFind(player, item) != -1) {
        return TRUE;
    }
    return FALSE;
}

/* v17z316: MP6 board hook (include/game/board/mp6hook.h) */
s16 (*boardComBranchHook)(s32 player, s16 space) = NULL;

s32 BoardComJunctionInputGet(s32 item, Vec *input, s32 num_dirs, float *dirs) {
    Vec pos_next;
    Vec pos_junction;
    Vec dir;
    float dist_min;
    float dist;
    float angle;
    s32 chance_random;
    s32 best_dir;
    s32 board;
    s32 path_unknown;
    s32 choose_path;
    s32 dir_random;
    s32 i;
    s16 space_next;
    s16 space;
    s16 roll;

    board = GWBoardGet();
    path_unknown = 0;
    space = GWPlayer[item].space_curr;
    space_next = -1;
    roll = GWPlayer[item].roll;
    switch (GWPlayer[item].diff) {
        case 3:
            chance_random = 0;
            break;
        case 2:
            chance_random = 0;
            break;
        case 1:
            chance_random = 10;
            break;
        default:
        case 0:
            chance_random = 0x1E;
            break;
    }
    /* v17z316: an MP6 board's mbBranchComStarHook makes the whole choice (mp6hook.h) */
    if (boardComBranchHook != NULL && GWBoardCustomIsPort()) {
        space_next = boardComBranchHook(item, space);
    }
    if (space_next != -1 || BoardRandMod(0x64) >= chance_random) {
        choose_path = 1;
    } else {
        choose_path = 0;
    }
    if (choose_path != 0) {
        if (space_next != -1) {
        } else if (board >= 0 && board <= 5) {
            space_next = BoardComPathBestGet(space);
        } else if (board == 7) {
            space_next = BoardComPathBestGetFlag(space, 0x10000000, 10);
        }
        if (space_next == -1) {
            path_unknown = 1;
        } else {
            BoardSpacePosGet(0, space, &pos_junction);
            BoardSpacePosGet(0, space_next, &pos_next);
            VECSubtract(&pos_next, &pos_junction, &dir);
            angle = BoardDAngleCalc(90.0 - atan2d(dir.z, dir.x));
            if (angle < 0.0f) {
                angle += 360.0f;
            }
            if (angle > 360.0f) {
                angle -= 360.0f;
            }
        }
    }
#ifdef NON_MATCHING
    else {
        angle = 0.0f;
    }
#endif
    if (path_unknown != 0) {
        dir_random = BoardRandMod(num_dirs);
        angle = dirs[dir_random];
    }
    /* v17z287 (Kyle: computer players refuse some paths on the Mario Party 7 boards and never leave the start
     * island on Enchanted Inferno): below, the stick is pushed only straight up, down, left or right, and the
     * junction turns its arrow only to one within 30 degrees of the stick (CheckArrowRot in player.c). Mario
     * Party 4's own forks point that way; most Mario Party 7 forks point diagonally (45, 135, 225, 315), so the
     * arrow never turned and the computer always took the fork's first link (Inferno: 11 of 13 forks, both ways
     * off the start island among them). On a ported board the stick now points straight at the chosen space.
     * 350 is the highest angle that still reaches an arrow at 360 (CheckArrowRot reads above 350 as 0).
     * The "wander" roll of Easy/Normal computers (choose_path 0) left angle at 0 = always the downward link;
     * here it is a random link, as the code meant. */
    if (GWBoardCustomIsPort()) {
        if (choose_path == 0 && num_dirs > 0) {
            angle = dirs[BoardRandMod(num_dirs)];
        }
        if (angle > 350.0f) {
            angle = 350.0f;
        }
        input->x = 72.0 * sind(angle);
        input->z = -72.0 * cosd(angle);
        input->y = 0.0f;
        return 0;
    }
    dist_min = 999.0f;
    for (best_dir = i = 0; i < 4; i++) {
        dist = (comJunctionDirTbl[i].x - angle < 0.0f)
            ? -(comJunctionDirTbl[i].x - angle)
            : (comJunctionDirTbl[i].x - angle);
        if (dist < dist_min) {
            best_dir = i;
            dist_min = dist;
        }
    }
    input->x = comJunctionDirTbl[best_dir].y;
    input->z = comJunctionDirTbl[best_dir].z;
    input->y = 0.0f;
    return 0;
}

s32 BoardComFarPlayerFind(void) {
    s32 len;
    s32 max_len;
    s32 far_player;
    s32 space;
    s32 i;

    if (_CheckFlag(FLAG_ID_MAKE(1, 11)) != 0) {
        return -1;
    }
    far_player = -1;
    max_len = -1;
    for (i = 0; i < 4; i++) {
        space = GWPlayer[i].space_curr;
        len = BoardComPathShortcutLenGet(space, 8, 0);
        if (len > 0 && len > max_len) {
            max_len = len;
            far_player = i;
        }
    }
    return far_player;
}

/* ---- CPU orb likes (Items: MP7) -------------------------------------------------------------------
 * Mario Party 7 has these itself: CapsuleComSelData in capsule.c (0x80273E40, USA), read by
 * MBCapsuleSelectComResultGet when a CPU picks an orb to use, buy or keep. One row per orb: a weight per
 * MP7 character (0-70, the base score of that orb for them) and a condition byte (0x20 plain; 0x2A:
 * MP7 first checks the path, CapsuleComPathCheck; 0x61/0x62: raised to 80/50 when a Star or rival
 * fits). MP7 numbers its 12 characters 0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi 7 Toad
 * 8 Boo 9 Toadette 10 Birdo 11 Dry Bones (GwPlayer byte 0 bits 1-4). The columns below are in
 * COM_CHAR order; the twelve MP7 characters keep MP7's values 1 to 1 (Egg row as in MP7: Peach 10,
 * Toadette 5, Yoshi and Birdo 0). Donkey Kong, Koopa Kid, Bowser and Lancelot are not in MP7: their
 * columns are new (Kyle 2026-12-11), as is Pangoro's (2026-12-13, wears Dry Bones's place so keeps his Magic orb), as are the rows of the new character orbs 0x24-0x27.
 * The MP7 rules that use the weight are the orb code's to port (orb.c / orbuse.c). */
typedef struct {
    s8 orb;
    s8 weight[COM_CHAR_MAX];
    u8 cond[COM_CHAR_MAX];
} ComOrbPrefer;

static const ComOrbPrefer comOrbPreferTbl[] = {
    /*                    Mar Lui Pea Yos War  DK Dai Wal Toa Tdt Boo Bir DBn  KK Bow Lan Pan */
    { 0x00, /* Mushroom */
        { 70, 50, 30, 50, 10, 50, 30, 30, 30, 50, 10, 50, 30, 10, 30, 50, 50 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x01, /* Super 'Shroom */
        { 50, 50, 10, 30, 30, 70, 30, 10, 30, 30, 30, 30, 70, 30, 50, 70, 70 },
        { 0x2A, 0x2A, 0x2A, 0x2A, 0x20, 0x2A, 0x2A, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x20 } },
    { 0x02, /* Slow 'Shroom */
        { 30,  5, 10, 10, 10, 10,  5, 10,  5,  5, 30,  5, 30, 50, 10, 30, 10 },
        { 0x61, 0x62, 0x62, 0x62, 0x20, 0x20, 0x61, 0x20, 0x61, 0x61, 0x20, 0x61, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x03, /* Metal Mushroom */
        {  0,  0,  0,  0,  0,  0,  0, 30,  0,  0,  0,  0, 30,  0, 30, 50, 30 },
        { 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x2A, 0x20, 0x2A, 0x2A, 0x2A, 0x2A, 0x20, 0x2A, 0x20, 0x20, 0x20 } },
    { 0x04, /* Flutter */
        { 30, 30, 30, 50, 70, 30, 30, 70, 10, 10, 70, 30, 30, 10, 50, 70, 10 },
        { 0x20, 0x61, 0x62, 0x20, 0x20, 0x20, 0x20, 0x20, 0x62, 0x62, 0x20, 0x20, 0x61, 0x20, 0x20, 0x20, 0x20 } },
    { 0x05, /* Cannon */
        { 30, 30, 10, 50, 10, 70, 30, 10, 10, 10, 50, 50, 50, 30, 50, 10, 50 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x07, /* Lakitu */
        { 70, 10, 30, 30, 70, 30, 30, 70, 10,  0, 50, 30, 50, 50, 70, 10, 30 },
        { 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x2A, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x06, /* Snack */
        { 30, 50, 30, 50, 30, 50, 30, 10,  0,  0, 10, 10, 70, 10, 30, 10, 70 },
        { 0x20, 0x2A, 0x2A, 0x2A, 0x20, 0x20, 0x2A, 0x20, 0x2A, 0x2A, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0A, /* Hammer Bro */
        { 50, 30, 50, 30, 10, 50, 10, 70, 30, 50, 10, 30, 10, 30, 70, 30, 70 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0B, /* Piranha Plant */
        { 30, 50, 70, 30, 30, 30, 50, 50, 50, 50, 30, 30, 30, 50, 30, 10, 30 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0C, /* Spear Guy */
        { 10, 50, 50, 10, 30, 10, 30, 50, 70, 50, 50, 10, 50, 70, 30, 50, 50 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0D, /* Kamek */
        { 30, 30, 10, 10, 10, 10, 70, 10, 10, 10, 30, 70, 30, 30, 50, 30, 10 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0E, /* Toady */
        { 50, 10, 10, 10, 10, 10, 70, 10, 10, 10, 30, 70, 30, 10, 10, 30, 10 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x0F, /* Mr. Blizzard */
        { 30, 30, 30, 10, 10, 30, 50, 30, 10, 30, 70, 50, 70, 50, 70, 10, 30 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x10, /* Bandit */
        { 30, 30, 50, 30, 70, 50, 10, 50, 30, 50, 70, 10, 50, 70, 50, 10, 50 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x11, /* Pink Boo */
        { 30, 10, 30, 30, 50, 10, 30, 50, 10, 10, 70, 50, 50, 50, 30, 10, 10 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x14, /* Spiny */
        { 30, 50, 50, 10, 50, 30, 50, 10, 30, 50, 10, 10, 10, 70, 50, 10, 50 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x15, /* Zap */
        { 10, 10, 70, 10, 70, 10, 10, 30, 30, 70, 10, 10, 10, 50, 30, 30, 30 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x16, /* Tweester */
        { 30, 10, 30, 50, 50, 30, 30, 10, 10, 10, 50, 30, 70, 30, 10, 10, 30 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x17, /* Thwomp */
        { 10, 10, 10, 50, 70, 70, 30, 10, 10, 10, 70, 50, 70, 30, 70, 30, 70 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x18, /* Warp Pipe */
        { 50, 30, 30, 30, 50, 10, 10, 50, 10, 10, 70, 50, 30, 30, 10, 50, 10 },
        { 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x19, /* Bob-omb */
        { 30, 50, 10, 50, 50, 30, 10, 50, 50, 50, 10, 30, 10, 70, 50, 10, 70 },
        { 0x20, 0x62, 0x20, 0x20, 0x61, 0x20, 0x20, 0x20, 0x62, 0x62, 0x61, 0x20, 0x61, 0x20, 0x20, 0x20, 0x61 } },
    { 0x1E, /* Fireball */
        { 30, 10,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 },
        { 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x1F, /* Flower */
        {  0,  0, 50,  0,  0,  0, 30,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x20, /* Egg */
        {  0,  0, 10,  0,  0,  0,  0,  0,  0,  5,  0,  0,  0,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x21, /* Vacuum */
        {  0,  0,  0,  0, 30,  0,  0, 30,  0,  0,  0,  0,  0,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x22, /* Magic (Pangoro has Circle Throw instead since 2026-12-14) */
        {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 10,  0, 50,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x20, 0x2A, 0x20, 0x20, 0x20, 0x2A } },
    { 0x23, /* Triple Shroom */
        {  0,  0,  0,  0,  0,  0,  0,  0, 10, 30,  0,  0,  0,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x2A, 0x2A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x24, /* Banana Bushel (DK) */
        {  0,  0,  0,  0,  0, 50,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x25, /* Koopa Kid crew (Koopa Kid) */
        {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 50,  0,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x26, /* Fire Breath (Bowser) */
        {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 70,  0,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x27, /* Arondight (Lancelot) */
        {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 70,  0 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
    { 0x1A, /* Circle Throw (Pangoro, 2026-12-14): orbuse.c OrbComResultGet drops it to 0 with no rival ahead */
        {  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, 70 },
        { 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20 } },
};

static const ComOrbPrefer *ComOrbPreferFind(s32 orb)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(comOrbPreferTbl) / sizeof(comOrbPreferTbl[0])); i++) {
        if (comOrbPreferTbl[i].orb == orb) {
            return &comOrbPreferTbl[i];
        }
    }
    return NULL;
}

/* MP7's weight for this orb (MP7 orb number, 0x00-0x27) and this player's character, -1 = not in the
   table (the Koopa Kid orb 0x28, which MP7's CPUs never pick this way) */
s32 BoardComOrbWeightGet(s32 player, s32 orb)
{
    const ComOrbPrefer *row = ComOrbPreferFind(orb);

    if (row == NULL) {
        return -1;
    }
    return row->weight[BoardComCharGet(player)];
}

/* MP7's condition byte for this orb and character (0x20 plain, 0x2A path check, 0x61/0x62), 0 = none */
s32 BoardComOrbCondGet(s32 player, s32 orb)
{
    const ComOrbPrefer *row = ComOrbPreferFind(orb);

    if (row == NULL) {
        return 0;
    }
    return row->cond[BoardComCharGet(player)];
}
