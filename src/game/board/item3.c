/* Mario Party 3 items for Mario Party 4 (Kyle 2026-12-16), see include/game/board/item3.h.
 *
 * Read from Mario Party 3 (USA) and its decomp (github mariopartyrd/marioparty3), not guessed:
 *   item3Price     <- D_80100F94 (shared_board, ROM 0x114BB4): u8 price per item, 255 = never sold
 *   item3DescMes   <- D_801010F8: description message per item (dir 0x3E)
 *   shop tables    <- w06 (Waluigi's Island) D_8011C778 / D_8011C790 / D_8011C7D8 / D_8011C7F0 / D_8011C854;
 *                     the same bytes sit in all six MP3 board overlays (checked in the ROM)
 *   item3TierTbl   <- D_80101DE8 (BoardGetTurnTier)
 *   item3RareTbl   <- D_80101E70 (Hidden Block items)
 *   texts          <- the English message bank (ROM 0x121CAA0), converted to MP4's board font by
 *                     mp3-port/items/tools/mk_item3_mes.py into include/game/board/item3_mes.inc
 *
 * A new main.dol unit (like orb.c): its statics are main.dol globals, so they survive every overlay change.
 * What must survive a save lives in GWPlayer.unk_2E[0] (item3.h) and GWSystem.unk_6A (below). */
#include "game/board/item3.h"
#include "game/board/item2.h"
#include "game/board/orb.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/chrman.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/data.h"
#include "game/memory.h"
#include "dolphin/os.h"

/* GWSystem.unk_6A[0x00]: MP3 GwSystem.wackyWatchUsedState. With MP3 items the orbs are off, so the orb-space
   table (unk_6A[0x00..0x57], cleared by OrbMasuReset at every new game) is free; byte 0 is the Wacky Watch. */
#define GWItem3WatchUsed (GWSystem.unk_6A[0x00])

typedef struct {
    u16 id;
    const char *text;
} ITEM3MES;

static const ITEM3MES item3MesTbl[] = {
#include "game/board/item3_mes.inc" /* MWCC does not search this file's own folder */
};

static const char *item3Name[ITEM3_MAX + 1] = {
    "Mushroom", "Skeleton Key", "Poison Mushroom", "Reverse Mushroom", "Cellular Shopper", "Warp Block",
    "Plunder Chest", "Bowser Phone", "Dueling Glove", "Lucky Lamp", "Golden Mushroom", "Boo Bell",
    "Boo Repellent", "Bowser Suit", "Magic Lamp", "Koopa Kard", "Barter Box", "Lucky Charm", "Wacky Watch",
    "Item Bag"
};

/* D_80100F94 */
static const u8 item3Price[ITEM3_MAX + 1] = { 5, 5, 5, 5, 5, 5, 10, 10, 10, 10, 10, 15, 10, 10, 20, 255, 255, 255, 255, 30 };

/* D_801010F8 (the bag's is 0x3E0F) */
static const u16 item3DescMes[ITEM3_MAX + 1] = { 0x3E00, 0x3E01, 0x3E02, 0x3E03, 0x3E04, 0x3E05, 0x3E06, 0x3E07,
    0x3E08, 0x3E09, 0x3E0A, 0x3E0D, 0x3E0C, 0x3E0B, 0x3E0E, 0x3E10, 0x3E11, 0x3E12, 0x3E13, 0x3E0F };

/* D_80101DE8: turn at which tier 1/2/3 starts, by game length (10, 15, ... 50 turns) */
static const u8 item3TierTbl[9][3] = {
    { 4, 7, 11 }, { 6, 11, 16 }, { 6, 16, 21 }, { 9, 17, 26 }, { 11, 21, 31 },
    { 11, 21, 36 }, { 14, 27, 41 }, { 16, 31, 46 }, { 16, 36, 51 },
};

/* w06 D_8011C7D8: Item Bag weight row by [shop][tier][rank] */
static const s8 item3BagRow[2][3][4] = {
    { { 0, 0, 1, 1 }, { 1, 2, 2, 3 }, { 2, 3, 3, 4 } },
    { { 0, 0, 1, 1 }, { 1, 2, 2, 3 }, { 2, 3, 3, 4 } },
};

/* w06 D_8011C7F0: cumulative Item Bag weights (MBRand(100) < value picks the slot) */
static const u8 item3BagWeight[2][5][10] = {
    {
        { 25, 55, 65, 76, 81, 86, 91, 96, 98, 100 },
        { 30, 50, 60, 70, 75, 85, 90, 95, 97, 100 },
        { 25, 45, 52, 62, 67, 82, 88, 95, 97, 100 },
        { 20, 35, 40, 45, 55, 75, 85, 95, 97, 100 },
        { 15, 25, 30, 40, 45, 70, 80, 92, 95, 100 },
    },
    {
        { 33, 53, 68, 73, 78, 83, 93, 98, 100, 0 },
        { 25, 40, 55, 63, 73, 81, 91, 98, 100, 0 },
        { 20, 38, 58, 68, 75, 82, 90, 98, 100, 0 },
        { 15, 35, 55, 65, 72, 79, 85, 97, 100, 0 },
        { 15, 25, 45, 55, 65, 75, 80, 95, 100, 0 },
    },
};

/* w06 D_8011C854: the item in each Item Bag slot */
static const s8 item3BagItem[2][10] = {
    { ITEM3_MUSHROOM, ITEM3_SKELETON_KEY, ITEM3_CELLULAR_SHOPPER, ITEM3_WARP_BLOCK, ITEM3_DUELING_GLOVE,
        ITEM3_GOLDEN_MUSHROOM, ITEM3_BOO_REPELLENT, ITEM3_MAGIC_LAMP, ITEM3_KOOPA_KARD, ITEM3_BARTER_BOX },
    { ITEM3_SKELETON_KEY, ITEM3_POISON_MUSHROOM, ITEM3_REVERSE_MUSHROOM, ITEM3_PLUNDER_CHEST, ITEM3_BOWSER_PHONE,
        ITEM3_LUCKY_LAMP, ITEM3_BOWSER_SUIT, ITEM3_BOO_BELL, ITEM3_LUCKY_CHARM, ITEM3_SKELETON_KEY },
};

/* D_80101E70: Hidden Block items, cumulative out of 100 (MBRand(100) + 1 <= value) */
static const u8 item3RareTbl[6][2] = {
    { ITEM3_SKELETON_KEY, 72 }, { ITEM3_MAGIC_LAMP, 80 }, { ITEM3_KOOPA_KARD, 85 },
    { ITEM3_WACKY_WATCH, 90 }, { ITEM3_LUCKY_CHARM, 95 }, { ITEM3_BARTER_BOX, 100 },
};

/* ---- settings --------------------------------------------------------------------------------- */

static s8 item3DataMissing;
static s8 item3FileKnown[4] = { -1, -1, -1, -1 }; /* Item3FileHas, per board start */

BOOL Item3On(void)
{
    if (!GWPartyGet() || _CheckFlag(FLAG_ID_MAKE(1, 11))) {
        return FALSE; /* Story Mode and the tutorial keep Mario Party 4's items */
    }
    return GWItemsGet() == GW_ITEMS_MP3;
}

/* data/mp3item.bin (mp3-port/items/tools/make_mp3item.py) is served through DATADIR_W10 like the orbs' file:
   the two item systems never run in the same party. Without the file the items still work (text windows),
   only their pictures are missing. */
void Item3BoardDataOpen(void)
{
    item3DataMissing = 0;
    item3FileKnown[0] = item3FileKnown[1] = item3FileKnown[2] = item3FileKnown[3] = -1;
    if (!Item3On()) {
        return;
    }
    if (!HuDataDirAliasSet(DATADIR_W10, ITEM3_DATA_FILE)) {
        OSReport("item3: %s not found (or no alias slot): MP3 items have no pictures\n", ITEM3_DATA_FILE);
        item3DataMissing = 1;
    }
}

void Item3BoardDataClose(void)
{
    if (Item3On()) {
        HuDataDirAliasSet(DATADIR_W10, NULL);
    }
}

s32 Item3DataNum(s32 file)
{
    return (file < 0) ? -1 : DATA_MAKE_NUM(DATADIR_W10, file);
}

/* data/mp3item.bin file 'file' has data (an empty 32-byte file where a picture is still missing).
   Checked once per board start. */

BOOL Item3FileHas(s32 file)
{
    u32 *data;
    s32 i;

    if (Item2On()) {
        return Item2FileHas(file); /* MP2 items: data/mp2item.bin, the same file numbers (gates, faces) */
    }
    if (item3DataMissing || !Item3On() || file < 0 || file >= 4) {
        return FALSE;
    }
    if (item3FileKnown[file] < 0) {
        data = HuDataSelHeapReadNum(Item3DataNum(file), HU_MEMNUM_OVL, HEAP_MODEL);
        item3FileKnown[file] = 0;
        if (data != NULL) {
            for (i = 0; i < 4 && data[i] == 0; i++) {
            }
            item3FileKnown[file] = (i < 4);
            HuMemDirectFree(data);
        }
    }
    return item3FileKnown[file] > 0;
}

/* how many files data/mp3item.bin holds (older test files lack the later ones); 0 without the file */
/* MP3's own sound mp3Id from MP7X entry 300 (audio.c HuAudMp3BoardSndSet), else MP4's mp4Id (-1: silent) */
s32 Item3SePlay(s32 mp3Id, s32 mp4Id)
{
    s32 se = Mp7SndSeGet(mp3Id);

    if (se < 0) {
        se = mp4Id;
    }
    if (se < 0) {
        return -1;
    }
    return HuAudFXPlay(se);
}

s32 Item3FileCount(void)
{
    u32 *dir;

    if (!Item3FileHas(ITEM3_FILE_ICONS)) {
        return 0; /* (reading a file loads the archive: its header stays in the DVD heap) */
    }
    (void)dir;
    return HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W10, 0));
}

/* ---- text ------------------------------------------------------------------------------------- */

u32 Item3MesGet(s32 mp3Mes)
{
    s32 lo = 0;
    s32 hi = (s32)(sizeof(item3MesTbl) / sizeof(item3MesTbl[0])) - 1;
    s32 mid;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (item3MesTbl[mid].id == mp3Mes) {
            return PPC_INTERN_MES_PTR(item3MesTbl[mid].text);
        }
        if (item3MesTbl[mid].id < mp3Mes) {
            lo = mid + 1;
        }
        else {
            hi = mid - 1;
        }
    }
    OSReport("item3: no MP3 message %04X\n", mp3Mes);
    return PPC_INTERN_MES_PTR("\x0B");
}

/* an MP3 message used as an insert ("a Skeleton Key"): without its leading page feed */
u32 Item3InsGet(s32 mp3Mes)
{
#ifdef TARGET_PC
    const char *text = (const char *)PpcResolvePtrOrHost(Item3MesGet(mp3Mes));
#else
    const char *text = (const char *)Item3MesGet(mp3Mes);
#endif

    if (text != NULL && *text == 0x0B) {
        text++;
    }
    return PPC_INTERN_MES_PTR(text);
}

const char *Item3NameGet(s32 id)
{
    if (ITEM3_IS_MP2(id)) {
        return Item2NameGet(id - ITEM2_MP3_ID); /* MP2 items (item2.h) */
    }
    if (id < 0 || id > ITEM3_MAX) {
        return "";
    }
    return item3Name[id];
}

char *Item3NameText(s32 id)
{
    static char text[8][32];
    static s32 next;
    char *dst = text[next];

    next = (next + 1) & 7;
    dst[0] = 0;
    OrbTextCat(dst, sizeof(text[0]), Item3NameGet(id));
    return dst;
}

char *Item3DescText(s32 id)
{
    if (ITEM3_IS_MP2(id)) {
        return Item2DescText(id - ITEM2_MP3_ID);
    }
    if (id < 0 || id > ITEM3_MAX) {
        return (char *)"\x0B";
    }
    #ifdef TARGET_PC
    return (char *)PpcResolvePtrOrHost(Item3MesGet(item3DescMes[id]));
#else
    return (char *)Item3MesGet(item3DescMes[id]);
#endif
}

/* MP3 draws a face beside most of these lines (MBDlgWin* first argument; the text leaves room with 0x1A indents):
   the same faces from data/mp3item.bin. 'mes' is a text from Item3MesGet/Item3DescText. */
s32 Item3WinPortrait(u32 mes)
{
    s32 n = (s32)(sizeof(item3MesTbl) / sizeof(item3MesTbl[0]));
    s32 i;
    s32 id;

    if (!Item3FileHas(ITEM3_FILE_PORTRAIT)) {
        return -1;
    }
#ifdef TARGET_PC
    const u8 *mesP = (const u8 *)PpcResolvePtrOrHost(mes);
#else
    const u8 *mesP = (const u8 *)mes;
#endif
    if (mesP == NULL) {
        return -1;
    }
    for (i = 0; i < n && PPC_INTERN_MES_PTR(item3MesTbl[i].text) != mes && (const u8 *)item3MesTbl[i].text != mesP && strcmp(item3MesTbl[i].text, (const char *)mesP) != 0; i++) {
    }
    if (i >= n) {
        return -1;
    }
    id = item3MesTbl[i].id;
    if (mesP[(mesP[0] == 0x0B) ? 1 : 0] != 0x0C) {
        return -1;
    }
    if (id >= 0x3A0A && id <= 0x3A0C) {
        return ITEM3_PORTRAIT_BOWSER;
    }
    if (id >= 0x3A1E && id <= 0x3A21) {
        return ITEM3_PORTRAIT_KOOPA;
    }
    if (id >= 0x3A24 && id <= 0x3A26) {
        return ITEM3_PORTRAIT_STAR;
    }
    if (id == 0x3A2F || id == 0x3A30) {
        return ITEM3_PORTRAIT_GENIE;
    }
    if ((id >= 0x3B00 && id <= 0x3B09) || (id >= 0x3C02 && id <= 0x3C13)) {
        return ITEM3_PORTRAIT_TOAD;
    }
    if ((id >= 0x3D00 && id <= 0x3D09) || (id >= 0x3C14 && id <= 0x3C21)) {
        return ITEM3_PORTRAIT_BABY_BOWSER;
    }
    if (id >= 0x3E00 && id <= 0x3E13) {
        for (i = 0; i <= ITEM3_MAX; i++) {
            if (item3DescMes[i] == id) {
                return ITEM3_PORTRAIT_ITEM(i);
            }
        }
        return -1;
    }
    if (id >= 0x4100 && id <= 0x4105) {
        return ITEM3_PORTRAIT_GATE;
    }
    if (id == 0x5C02 || (id >= 0x6200 && id <= 0x6215)) {
        return ITEM3_PORTRAIT_BOO;
    }
    return -1;
}

/* ---- prices, tiers, ranks --------------------------------------------------------------------- */

s32 Item3PriceGet(s32 id)
{
    if (id < 0 || id > ITEM3_MAX || item3Price[id] == 255) {
        return -1;
    }
    return item3Price[id];
}

/* MP3 BoardGetTurnTier(CUR_TURN) */
s32 Item3TurnTierGet(void)
{
    u32 tierIdx = (GWSystem.max_turn / 5) - 2;
    s32 turn = GWSystem.turn;
    s32 i;

    if (GWSystem.max_turn < turn) {
        turn = GWSystem.max_turn;
    }
    if (tierIdx >= 9) {
        tierIdx = 0;
    }
    for (i = 0; i < 3; i++) {
        if (item3TierTbl[tierIdx][i] > turn) {
            break;
        }
    }
    if (i > 2) {
        i = 2;
    }
    return i;
}

/* MP3 BoardPlayerRankCalc: how many players have a higher score (stars, then coins). MP4's own BoardPlayerRankCalc
   orders the same way (stars << 10 | coins). */
s32 Item3RankGet(s32 player)
{
    return BoardPlayerRankCalc(player);
}

/* ---- what this board can use ------------------------------------------------------------------
   The Skeleton Key opens MP3's gates: on MP3's boards and, Kyle 2026-12-16, on MP4's own boards, where the
   Mini Mushroom pipes become gates. The Koopa Kard empties MP3's Koopa Bank, which only MP3's boards have.
   Where an item has nothing to work on it is never sold, drawn or handed out. The Lucky
   Charm sends Game Guy, whose minigames are not ported yet (ITEM3_LUCKY_CHARM_ON). */
#ifndef ITEM3_LUCKY_CHARM_ON
#define ITEM3_LUCKY_CHARM_ON 0
#endif

BOOL Item3Sellable(s32 id)
{
    switch (id) {
        case ITEM3_SKELETON_KEY:
            /* Kyle 12-16: on MP4's own boards the Mini Mushroom pipes become MP3 gates (item3gate.c) */
            return GWBoardCustomIsMP3() || GWBoardCustomGet() == GW_BOARD_CUSTOM_NONE;
        case ITEM3_KOOPA_KARD:
            return GWBoardCustomIsMP3();
        case ITEM3_LUCKY_CHARM:
            return ITEM3_LUCKY_CHARM_ON;
        case ITEM3_WACKY_WATCH:
            return GWItem3WatchUsed == 0;
    }
    return id >= 0 && id <= ITEM3_MAX;
}

void Item3WatchUsedSet(void)
{
    GWItem3WatchUsed = 1;
}

/* ---- inventory -------------------------------------------------------------------------------- */

s32 Item3FindEmpty(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == -1) {
            return i;
        }
    }
    return -1;
}

s32 Item3Count(s32 player, s32 id)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(id)) {
            n++;
        }
    }
    return n;
}

/* ---- draws ------------------------------------------------------------------------------------ */

/* MP3 MBRand(100.0f): 0..99 */
static s32 Item3Rand100(void)
{
    return (s32)BoardRandMod(100);
}

/* one pick of the Item Bag loop in w06 func_8010C9EC; an item this board cannot use is drawn again */
s32 Item3BagDraw(s32 shop, s32 player)
{
    s32 row;
    s32 r;
    s32 i;
    s32 item;
    s32 tries;

    if (shop != ITEM3_SHOP_BABY_BOWSER) {
        shop = ITEM3_SHOP_TOAD;
    }
    for (tries = 0; tries < 50; tries++) {
        row = item3BagRow[shop][Item3TurnTierGet()][Item3RankGet(player)];
        r = Item3Rand100();
        for (i = 0; i < 9; i++) {
            if (r < item3BagWeight[shop][row][i]) {
                break;
            }
        }
        item = item3BagItem[shop][i];
        if (Item3Sellable(item)) {
            return item;
        }
    }
    return (shop == ITEM3_SHOP_TOAD) ? ITEM3_MUSHROOM : ITEM3_POISON_MUSHROOM;
}

/* Hidden Block item (shared_board 10C230.c): redrawn while the Wacky Watch is used up, and here also while
   the board cannot use the item */
s32 Item3RareDraw(void)
{
    s32 r;
    s32 i;
    s32 tries;

    for (tries = 0; tries < 50; tries++) {
        r = Item3Rand100() + 1;
        for (i = 0; i < 5; i++) {
            if (r <= item3RareTbl[i][1]) {
                break;
            }
        }
        if (Item3Sellable(item3RareTbl[i][0])) {
            return item3RareTbl[i][0];
        }
    }
    return ITEM3_MAGIC_LAMP;
}

/* player.c BoardPlayerItemAdd (through orb.c OrbItemConvert): with MP3 items, an MP4 item that a lottery,
   Mushroom Space, item minigame or Item Bag hands out becomes an MP3 item. MP3 has no such givers on MP4's
   boards, so the item is drawn like one from Toad's Item Bag for the current player. An MP4 Mushroom stays a
   Mushroom (the same item), the MP4 Bowser Suit (10) an MP3 Bowser Suit. */
s32 Item3ItemConvert(s32 item)
{
    if (!Item3On() || item < 0 || item >= 14) {
        return item;
    }
    switch (item) {
        case 0: /* Mini Mushroom */
        case 1: /* Mega Mushroom */
            return ITEM3_ITEM(ITEM3_MUSHROOM);
        case 10: /* Bowser Suit */
            return ITEM3_ITEM(ITEM3_BOWSER_SUIT);
    }
    return ITEM3_ITEM(Item3BagDraw(ITEM3_SHOP_TOAD, GWSystem.player_curr));
}

/* ---- dice (roll.c) ---------------------------------------------------------------------------- */

/* MP3 MBItemUseMushroom / MBItemUseGoldenMushroom: the number of Dice Blocks after using an item */
s32 Item3UseDiceNum(s32 itemUsed)
{
    if (ITEM2_ITEM_IS(itemUsed)) {
        return Item2UseDiceNum(ITEM2_OF_ITEM(itemUsed)); /* MP2 Mushroom 2, Golden Mushroom 3 */
    }
    switch (ITEM3_OF_ITEM(itemUsed)) {
        case ITEM3_MUSHROOM:
            return 2;
        case ITEM3_GOLDEN_MUSHROOM:
            return 3;
    }
    return 0;
}

/* MP3 dice mode 3 (Poison Mushroom): the block shows 1-3 */
s32 Item3RollMaxGet(s32 player)
{
    if (Item3On() && (Item3StatGet(player) & ITEM3_STAT_POISON)) {
        return 3;
    }
    return 0;
}

void Item3RollStart(s32 player)
{
    Item3StatClear(player, ITEM3_STAT_POISON);
}

/* MP3 EE660.c: two dice showing the same number give 10 coins (20 for 7s), three 20 (50 for 7s) */
s32 Item3SameRollCoins(s32 numDice, s32 value)
{
    if (!Item3On()) {
        return 0;
    }
    if (numDice == 2) {
        return (value == 7) ? 20 : 10;
    }
    if (numDice == 3) {
        return (value == 7) ? 50 : 20;
    }
    return 0;
}

/* the line MP3 shows with that prize: 0x3A26 "You win 10 coins", 0x3A24 "Jackpot! ... 20 coins",
   0x3A25 "Seven is your lucky number! ... 50 coins" */
u32 Item3SameRollMes(s32 numDice, s32 value)
{
    switch (Item3SameRollCoins(numDice, value)) {
        case 50:
            return Item3MesGet(0x3A25);
        case 20:
            return Item3MesGet(0x3A24);
    }
    return Item3MesGet(0x3A26);
}
