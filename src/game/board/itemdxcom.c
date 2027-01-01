/* Mario Party 4 Deluxe items: what a CPU does with them (Kyle 2026-12-16), see include/game/board/itemdx.h.
 *
 * Read from Deluxe's CPU hooks (mp4dx-port/b3-085-cpu-item-chooser.md, b3-129-120-184-183-030.md, b3-small-hooks.md):
 *   #085 ChooseUseItem: which check decides whether a held item is used now (com.c ItemDxComUseCheck)
 *   #120 GetComItemChoice: the shop weights (shop.c ItemHutComChoice)
 *   #253 ExecItemPick: which slot a CPU takes (com.c BoardComUseItemSlotGet)
 * Deluxe's "GEN" check (0x80071CBC) was not decoded: here it always says yes. The original's board-table slips
 * for the Reverse Mushroom (w04 19, w05 4/67, w06 61/12) are kept as they are. */
#include "game/board/itemdx.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/space.h"


/* #085 item 35 (Reverse Mushroom), per board: groups { star space (0 = any), count, spaces... }, -1 ends.
   0 = GEN when the CPU stands on one of them; else LAMP when the Star is on that space and the CPU on one. */
static const s16 dxRevW01[] = { 0, 8, 122, 72, 66, 67, 68, 69, 70, 71, 70, 8, 71, 36, 37, 38, 39, 40, 41, 42, 44, 6, 43, 35, 36, 37, 38, 39, 74, 1, 75, 112, 8, 113, 114, 121, 73, 74, 75, 76, 77, 62, 3, 63, 64, 65, 91, 8, 92, 93, 94, 95, 96, 97, 98, 99, 81, 5, 80, 86, 83, 87, 88, -1 };
static const s16 dxRevW02[] = { 0, 10, 94, 9, 10, 11, 14, 15, 16, 17, 18, 19, 80, 3, 81, 82, 83, 91, 10, 87, 88, 89, 90, 62, 63, 64, 65, 66, 67, 75, 8, 76, 77, 78, 79, 80, 81, 82, 83, 51, 9, 52, 53, 54, 56, 57, 58, 59, 60, 61, 59, 6, 60, 61, 39, 40, 41, 42, 36, 3, 33, 34, 35, 27, 3, 36, 37, 38, -1 };
static const s16 dxRevW03[] = { 0, 6, 135, 121, 122, 123, 124, 125, 53, 9, 61, 134, 54, 55, 56, 57, 58, 59, 60, 81, 5, 90, 89, 78, 79, 80, 87, 7, 39, 40, 41, 42, 43, 85, 86, 70, 7, 71, 72, 73, 74, 75, 76, 77, 118, 3, 117, 116, 120, 95, 7, 136, 75, 76, 77, 92, 93, 94, 109, 6, 103, 104, 105, 106, 107, 108, 128, 6, 127, 122, 123, 124, 125, 135, -1 };
static const s16 dxRevW04[] = { 0, 8, 79, 1, 2, 3, 4, 5, 6, 7, 73, 5, 30, 34, 35, 71, 72, 65, 4, 64, 76, 77, 78, 56, 5, 57, 58, 60, 21, 22, 39, 6, 40, 52, 53, 54, 55, 56, 10, 5, 11, 41, 42, 43, 44, 49, 9, 50, 51, 52, 53, 54, 55, 56, 57, 58, 19, 0, 32, 4, 31, 27, 34, 35, -1 };
static const s16 dxRevW05[] = { 0, 6, 39, 40, 81, 82, 83, 84, 56, 7, 1, 2, 3, 57, 58, 59, 60, 11, 6, 9, 10, 62, 63, 64, 65, 41, 1, 40, 31, 7, 32, 33, 85, 86, 87, 88, 89, 80, 10, 96, 41, 42, 43, 44, 50, 51, 52, 53, 54, 72, 8, 23, 24, 25, 26, 27, 28, 73, 74, 4, 1, 62, 67, 0, -1 };
static const s16 dxRevW06[] = { 0, 8, 69, 70, 71, 72, 73, 74, 75, 76, 68, 6, 66, 67, 3, 4, 5, 6, 96, 8, 88, 89, 90, 91, 92, 93, 94, 95, 78, 1, 77, 39, 7, 97, 31, 32, 33, 34, 35, 36, 42, 2, 40, 41, 47, 9, 48, 49, 50, 51, 52, 53, 54, 55, 56, 61, 1, 62, 12, 0, -1 };
static const s16 *dxRevTbl[6] = { dxRevW01, dxRevW02, dxRevW03, dxRevW04, dxRevW05, dxRevW06 };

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

static s32 DxHoldCount(s32 player, s32 id)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (ITEMDX_OF_ITEM(GWPlayer[player].items[i]) == id) {
            n++;
        }
    }
    return n;
}

static BOOL DxOtherHoldsAny(s32 player, const s8 *ids, s32 n)
{
    s32 p;
    s32 i;

    for (p = 0; p < 4; p++) {
        if (p == player) {
            continue;
        }
        for (i = 0; i < n; i++) {
            if (DxHolds(p, ids[i])) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static s32 DxClass(s32 player)
{
    return GWPlayer[player].character & 0xF;
}

/* @1224: Warp Pipe, Warp Block, Magic Lamp, Mystery Sphere */
static s32 DxCheck1224(s32 player, s32 id)
{
    s32 coins = BoardPlayerCoinsGet(player);

    if ((id == ITEMDX_LAMP || id == ITEMDX_MYSTERY) && coins < 20) {
        return ITEMDX_COM_LAMP;
    }
    return (coins >= 20) ? ITEMDX_COM_GEN : ITEMDX_COM_NO;
}

/* @ec4: Plunder Chest (and the Swap Card / Barter Box / Gaddbrush fall-through) */
static s32 DxCheckEC4(s32 player)
{
    static const s8 want[] = { 3, 6, 8, 11, 12, 13, 16, 17, 19, 20, 21, 22, 23, 35 };

    ItemDxPlunderCom() = 1;
    if (DxOtherHoldsAny(player, want, sizeof(want))) {
        return ITEMDX_COM_MINI;
    }
    ItemDxPlunderCom() = 0;
    return ITEMDX_COM_NO;
}

static s32 DxCheckShopper(s32 player)
{
    return (BoardPlayerCoinsGet(player) >= 30 && GWSystem.max_turn != 24) ? ITEMDX_COM_GEN : ITEMDX_COM_NO;
}

static s32 DxCheckBoo(s32 player)
{
    return (BoardPlayerCoinsGet(player) >= 50 || GWSystem.turn == GWSystem.max_turn) ? ITEMDX_COM_BOO : ITEMDX_COM_NO;
}

static s32 DxCheckReverse(s32 player)
{
    s32 board = GWBoardGet();
    s32 space = GWPlayer[player].space_curr;
    s32 star = BoardSpaceStarGetCurr();
    const s16 *t;
    s32 key;
    s32 n;
    s32 i;

    if (GWBoardCustomGet() != GW_BOARD_CUSTOM_NONE || board < 0 || board >= 6) {
        return ITEMDX_COM_NO;
    }
    for (t = dxRevTbl[board]; *t != -1; t += 2 + n) {
        key = t[0];
        n = t[1];
        if (key != 0 && key != star) {
            continue;
        }
        for (i = 0; i < n; i++) {
            if (t[2 + i] == space) {
                return (key == 0) ? ITEMDX_COM_GEN : ITEMDX_COM_LAMP;
            }
        }
    }
    return ITEMDX_COM_NO;
}

/* any player 1..10 spaces ahead (space numbers, as Deluxe counts) */
static BOOL DxAnyAhead(s32 player)
{
    s32 me = GWPlayer[player].space_curr;
    s32 d;
    s32 p;

    for (p = 0; p < 4; p++) {
        d = GWPlayer[p].space_curr - me;
        if (d >= 1 && d <= 10) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 ItemDxComUseCheck(s32 player, s32 id)
{
    static const s8 own74[] = { 13, 12, 11, 16, 17, 20 };
    static const s8 keep8[] = { 25, 35, 19, 6, 34, 22, 21 };
    static const s8 thief[] = { 19, 23 };
    s32 coins = BoardPlayerCoinsGet(player);
    s32 cls = DxClass(player);
    s32 rank = ItemDxRankGet(player);
    s32 star;
    s32 d;
    s32 i;
    s32 p;

    switch (id) {
        case ITEMDX_PIPE:
        case ITEMDX_WARP_BLOCK:
            return DxCheck1224(player, id);
        case ITEMDX_MEGA:
        case ITEMDX_MEGA_SUPER:
            return ITEMDX_COM_GEN; /* @1204: Deluxe's Sparky Sticker hook (#006) is in, so not the LAMP check */
        case ITEMDX_SWAP:
        case ITEMDX_BARTER_BOX:
        case ITEMDX_GADDBRUSH:
            for (i = 0; i < (s32)sizeof(own74); i++) {
                if (DxHolds(player, own74[i])) {
                    return ITEMDX_COM_NO;
                }
            }
            return DxCheckEC4(player);
        case ITEMDX_SUIT:
            if (cls != 4 && DxHoldCount(player, ITEMDX_SUIT) + DxHoldCount(player, ITEMDX_LIGHT) == 3) {
                return ITEMDX_COM_GEN;
            }
            return DxAnyAhead(player) ? ITEMDX_COM_GEN : ITEMDX_COM_NO;
        case ITEMDX_BOOBALL:
        case ITEMDX_LAMP:
        case ITEMDX_MYSTERY:
            if (GWPlayer[player].items[1] == -1 && DxOtherHoldsAny(player, thief, sizeof(thief))) {
                return ITEMDX_COM_MINI;
            }
            if (id == ITEMDX_BOOBALL) {
                return DxCheckBoo(player);
            }
            return DxCheck1224(player, id);
        case ITEMDX_LIGHT:
            if (cls != 1) {
                d = DxHoldCount(player, ITEMDX_LIGHT);
                if (d == 2) {
                    for (i = 0; i < (s32)sizeof(keep8); i++) {
                        if (DxHolds(player, keep8[i])) {
                            return ITEMDX_COM_MINI;
                        }
                    }
                    return ITEMDX_COM_NO;
                }
                return (d == 1) ? ITEMDX_COM_NO : ITEMDX_COM_MINI;
            }
            return ITEMDX_COM_KEEP;
        case ITEMDX_HAMMER:
            return (cls == 4) ? ITEMDX_COM_MINI : ITEMDX_COM_KEEP;
        case ITEMDX_BAG:
        case ITEMDX_BLOCK_CARD:
            return ITEMDX_COM_MINI;
        case ITEMDX_BOWSER_PHONE:
            if (coins == 0) {
                return ITEMDX_COM_MINI;
            }
            return (coins <= 15) ? ITEMDX_COM_NO : ITEMDX_COM_BOO;
        case ITEMDX_MUSHROOM:
        case ITEMDX_GOLDEN_MUSHROOM:
        case ITEMDX_SPEED_BLOCK:
            return ITEMDX_COM_LAMP;
        case ITEMDX_CELL_SHOPPER:
            return DxCheckShopper(player);
        case ITEMDX_SUPER_PIPE:
            star = BoardSpaceStarGetCurr();
            d = star - GWPlayer[player].space_curr;
            if (d <= 10 && d <= 0) {
                for (p = 0; p < 4; p++) {
                    if (p == player) {
                        continue;
                    }
                    d = star - GWPlayer[p].space_curr;
                    if (d >= 1 && d <= 10) {
                        ItemDxTarget() = p;
                        return ITEMDX_COM_MINI;
                    }
                }
            }
            return ITEMDX_COM_NO;
        case ITEMDX_CHANCE_CHARM:
            return (rank != 0) ? ITEMDX_COM_MINI : ITEMDX_COM_NO;
        case ITEMDX_WACKY_WATCH:
            if (rank == 0) {
                return ((s32)GWSystem.max_turn - (s32)GWSystem.turn >= 6) ? ITEMDX_COM_GEN : ITEMDX_COM_NO;
            }
            return (GWSystem.turn == GWSystem.max_turn) ? ITEMDX_COM_GEN : ITEMDX_COM_NO;
        case ITEMDX_PLUNDER_CHEST:
            return DxCheckEC4(player);
        case ITEMDX_KEY:
            return (DxHoldCount(player, ITEMDX_KEY) >= 2) ? ITEMDX_COM_MINI : ITEMDX_COM_NO;
        case ITEMDX_FLY_GUY:
        case ITEMDX_SLOW_BLOCK:
            return ITEMDX_COM_GEN;
        case ITEMDX_SWORDS:
            return DxCheckBoo(player);
        case ITEMDX_DOUBLE_STAR:
            return ITEMDX_COM_NO;
        case ITEMDX_DOUBLE_DIP:
            return (GWPlayer[player].items[2] == -1) ? ITEMDX_COM_NO : DxCheckShopper(player);
        case ITEMDX_REVERSE:
            return DxCheckReverse(player);
    }
    if (id >= 0 && id < ITEMDX_MP4_MAX) {
        return ITEMDX_COM_KEEP;
    }
    return ITEMDX_COM_NO;
}

/* #120: a CPU's wish for a shop item (weight from BoardComItemWeightGet, -1 = never) */
s32 ItemDxComBuyWeight(s32 player, s32 id, s32 weight)
{
    static const s8 lampThief[] = { 12, 11 };
    static const s8 thief[] = { 19, 23 };
    static const s16 keyStars[] = { 118, 70, 112, 19, 96, 47 };
    s32 coins = BoardPlayerCoinsGet(player);
    s32 cls = DxClass(player);
    s32 star;
    s32 p;
    s32 i;

    if (coins < 50 && (id == ITEMDX_BARTER_BOX || id == ITEMDX_SUPER_PIPE || id == ITEMDX_CHANCE_CHARM || id == ITEMDX_DOUBLE_STAR)) {
        return -1;
    }
    if (coins < 140 && id == ITEMDX_WACKY_WATCH) {
        return -1;
    }
    switch (id) {
        case ITEMDX_PLUNDER_CHEST:
            if (DxOtherHoldsAny(player, lampThief, sizeof(lampThief))) {
                return 59;
            }
            for (p = 0; p < 4; p++) {
                if (p != player && DxHolds(p, ITEMDX_LIGHT) && ItemDxRankGet(p) == 0) {
                    return 59;
                }
            }
            break;
        case ITEMDX_LAMP:
            if (GWPlayer[player].items[0] != -1 && DxOtherHoldsAny(player, thief, sizeof(thief))) {
                return -1;
            }
            return 60;
        case ITEMDX_LIGHT:
            if (DxHolds(player, ITEMDX_LIGHT) && cls != 1) {
                return -1;
            }
            break;
        case ITEMDX_KEY:
            if (DxHolds(player, ITEMDX_KEY)) {
                return -1;
            }
            star = BoardSpaceStarGetCurr();
            for (i = 0; i < 6; i++) {
                if (keyStars[i] == star) {
                    return 53;
                }
            }
            break;
        case ITEMDX_SWAP:
            if (DxHolds(player, ITEMDX_SWAP) || DxHolds(player, ITEMDX_LIGHT) || DxHolds(player, ITEMDX_LAMP)) {
                return -1;
            }
            break;
        case ITEMDX_BAG:
            if (cls == 4) {
                return -1;
            }
            if (GWPlayer[player].items[0] == -1) {
                return 48;
            }
            if (coins > 77 && cls == 5 && GWPlayer[player].items[1] == -1) {
                return 48;
            }
            break;
        case ITEMDX_BOOBALL:
            if (coins >= 65) {
                if (DxOtherHoldsAny(player, thief, sizeof(thief))) {
                    return -1;
                }
                return (cls == 7) ? 70 : 54;
            }
            break;
    }
    return weight;
}

/* #253: the slot a CPU picks in the item menu */
s32 ItemDxComSlotPick(s32 player, s32 slot)
{
    static const s8 order[] = { ITEMDX_PLUNDER_CHEST, ITEMDX_BARTER_BOX, ITEMDX_GADDBRUSH, ITEMDX_SWAP };
    s32 i;
    s32 j;

    if (GWPlayer[player].items[2] != -1) {
        for (i = 0; i < 3; i++) {
            if (ITEMDX_OF_ITEM(GWPlayer[player].items[i]) == ITEMDX_DOUBLE_DIP) {
                return i;
            }
        }
    }
    if (DxHolds(player, ITEMDX_LAMP)) {
        return slot;
    }
    if (ItemDxPlunderCom() == 1) {
        for (j = 0; j < 4; j++) {
            for (i = 0; i < 3; i++) {
                if (ITEMDX_OF_ITEM(GWPlayer[player].items[i]) == order[j]) {
                    return i;
                }
            }
        }
    }
    return slot;
}
