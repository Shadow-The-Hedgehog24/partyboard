/* Mario Party 1 and Mario Party 2 items for Mario Party 4 (Kyle 2026-12-16), see include/game/board/item2.h.
 *
 * Read from Mario Party 2 (USA) and its decomp (github mariopartyrd/marioparty2), not guessed:
 *   item2Price     <- main D_800CC000 (ROM 0xCCC00): u8 price per item, 0 = never sold in the Item Shop
 *   item2DescMes   <- D_800CC04C (ROM 0xCCC4C): the Item Shop's description per item (0x1FA..0x204)
 *   shop phases    <- Western Land (ovl 0x3E) D_801122D4: turns at which the stock grows, by game length
 *   shop lists     <- D_801122C8 (list by phase x rank) and D_801122E0 (the seven lists)
 *   texts          <- the English message bank (ROM 0x1142DD0), converted to MP4's board font by
 *                     mp2-port/items/tools/mk_item2_mes.py into include/game/board/item2_mes.inc
 * Mario Party 1 (USA): the Mushroom Space block (MainFS dir 0x0A file 0x0A and its animation table) and the two
 * lines MP1 says (ROM 0xFD274D, 0xFD2773).
 *
 * A new main.dol unit (like item3.c): its statics are main.dol globals, so they survive every overlay change. */
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/orb.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/data.h"
#include "game/hsfex.h"
#include "game/memory.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "dolphin/os.h"

typedef struct {
    u16 id;
    const char *text;
} ITEM2MES;

static const ITEM2MES item2MesTbl[] = {
#include "game/board/item2_mes.inc" /* MWCC does not search this file's own folder */

};

/* MP2's own sound (MP7X entry 301, audio.c HuAudMp2BoardSndSet), else MP4's mp4Id (-1: silent) */
s32 Item2SePlay(s32 mp2Id, s32 mp4Id)
{
    s32 se = Mp7SndSeGet(mp2Id);

    if (se < 0) {
        se = mp4Id;
    }
    if (se < 0) {
        return -1;
    }
    return HuAudFXPlay(se);
}

static const char *item2Name[ITEM2_MAX] = {
    "Mushroom", "Skeleton Key", "Plunder Chest", "Bowser Bomb", "Dueling Glove", "Warp Block", "Golden Mushroom",
    "Boo Bell", "Bowser Suit", "Magic Lamp"
};

/* D_800CC000 */
static const u8 item2Price[ITEM2_MAX] = { 10, 10, 15, 0, 15, 15, 20, 0, 0, 30 };

/* D_800CC04C */
static const u16 item2DescMes[ITEM2_MAX] = { 0x1FA, 0x1FB, 0x1FD, 0x1FE, 0x1FF, 0x200, 0x201, 0x202, 0x203, 0x204 };

/* Western Land D_801122D4: the turns at which the Item Shop's phase 0/1/2 starts, for 20, 35 and 50 turns */
static const u8 item2PhaseTbl[3][3] = { { 1, 6, 16 }, { 1, 11, 21 }, { 1, 16, 36 } };

/* D_801122C8: the list by [phase][rank] (rank 0 = in the lead) */
static const s8 item2ListRow[3][4] = { { 0, 0, 1, 1 }, { 1, 2, 3, 3 }, { 4, 5, 6, 6 } };

/* D_801122E0: the seven lists (MP2 0x1F2..0x1F8), -1 ends a list */
static const s8 item2ListTbl[7][6] = {
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_GOLDEN_MUSHROOM, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_PLUNDER_CHEST, ITEM2_GOLDEN_MUSHROOM, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_DUELING_GLOVE, ITEM2_GOLDEN_MUSHROOM, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_PLUNDER_CHEST, ITEM2_DUELING_GLOVE, ITEM2_GOLDEN_MUSHROOM, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_DUELING_GLOVE, ITEM2_WARP_BLOCK, ITEM2_GOLDEN_MUSHROOM, -1 },
    { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_WARP_BLOCK, ITEM2_GOLDEN_MUSHROOM, ITEM2_MAGIC_LAMP, -1 },
};

/* the Dueling Glove plays a ported duel (MP7 / MP3 rows; MP2's own duels are not ported): sold only when one exists */
#define ITEM2_DUEL_ON Mp7GloveDuelExists()

/* ---- settings --------------------------------------------------------------------------------- */

#define ITEM2_FILE_KNOWN 18
static s8 item2DataMissing;
static s8 item2FileKnown[ITEM2_FILE_KNOWN];

static BOOL Item2PartyOn(void)
{
    return GWPartyGet() && !_CheckFlag(FLAG_ID_MAKE(1, 11)); /* Story Mode and the tutorial keep MP4's items */
}

BOOL Item1On(void)
{
    return Item2PartyOn() && GWItemsGet() == GW_ITEMS_MP1;
}

BOOL Item2On(void)
{
    return Item2PartyOn() && GWItemsGet() == GW_ITEMS_MP2;
}

/* MP2's GwPlayer has one item byte; MP1 has none */
s32 BoardItemSlotMax(void)
{
    if (Item1On()) {
        return 0;
    }
    if (Item2On()) {
        return 1;
    }
    return 3;
}

BOOL BoardItemFull(s32 player)
{
    return BoardPlayerItemCount(player) >= BoardItemSlotMax();
}

void Item2BoardDataOpen(void)
{
    s32 i;

    item2DataMissing = 0;
    Item2BabyBowserReset();
    for (i = 0; i < ITEM2_FILE_KNOWN; i++) {
        item2FileKnown[i] = -1;
    }
    if (!Item1On() && !Item2On()) {
        return;
    }
    if (!HuDataDirAliasSet(DATADIR_W10, ITEM2_DATA_FILE)) {
        OSReport("item2: %s not found (or no alias slot): MP1/MP2 items have no pictures\n", ITEM2_DATA_FILE);
        item2DataMissing = 1;
    }
}

void Item2BoardDataClose(void)
{
    if (Item1On() || Item2On()) {
        HuDataDirAliasSet(DATADIR_W10, NULL);
    }
}

/* data/mp2item.bin file 'file' has data (32 zero bytes where a picture is missing), checked once per board */
BOOL Item2FileHas(s32 file)
{
    u32 *data;
    s32 i;

    if (item2DataMissing || (!Item1On() && !Item2On()) || file < 0) {
        return FALSE;
    }
    if (file >= ITEM2_FILE_KNOWN) {
        return Item2FileHas(ITEM2_FILE_ICONS); /* gates: the file is there (item3gate.c counts its files) */
    }
    if (item2FileKnown[file] < 0) {
        data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W10, file), HU_MEMNUM_OVL, HEAP_MODEL);
        item2FileKnown[file] = 0;
        if (data != NULL) {
            for (i = 0; i < 4 && data[i] == 0; i++) {
            }
            item2FileKnown[file] = (i < 4);
            HuMemDirectFree(data);
        }
    }
    return item2FileKnown[file] > 0;
}

s32 Item2WinPortrait(s32 portrait)
{
    if (portrait < ITEM2_PORTRAIT_KOOPA || !Item2FileHas(ITEM3_FILE_PORTRAIT + portrait - ITEM3_PORTRAIT_FIRST)) {
        return -1;
    }
    return portrait;
}

/* ---- text ------------------------------------------------------------------------------------- */

u32 Item2MesGet(s32 mp2Mes)
{
    s32 lo = 0;
    s32 hi = (s32)(sizeof(item2MesTbl) / sizeof(item2MesTbl[0])) - 1;
    s32 mid;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (item2MesTbl[mid].id == mp2Mes) {
            return PPC_INTERN_MES_PTR(item2MesTbl[mid].text);
        }
        if (item2MesTbl[mid].id < mp2Mes) {
            lo = mid + 1;
        }
        else {
            hi = mid - 1;
        }
    }
    OSReport("item2: no MP2 message %04X\n", mp2Mes);
    return PPC_INTERN_MES_PTR("\x0B");
}

const char *Item2NameGet(s32 id)
{
    if (id < 0 || id >= ITEM2_MAX) {
        return "";
    }
    return item2Name[id];
}

char *Item2DescText(s32 id)
{
    if (id < 0 || id >= ITEM2_MAX) {
        return (char *)"\x0B";
    }
    #ifdef TARGET_PC
    return (char *)PpcResolvePtrOrHost(Item2MesGet(item2DescMes[id]));
#else
    return (char *)Item2MesGet(item2DescMes[id]);
#endif
}

s32 Item2PriceGet(s32 id)
{
    if (id < 0 || id >= ITEM2_MAX || item2Price[id] == 0) {
        return -1;
    }
    return item2Price[id];
}

s32 Item2UseDiceNum(s32 id)
{
    switch (id) {
        case ITEM2_MUSHROOM:
            return 2;
        case ITEM2_GOLDEN_MUSHROOM:
            return 3;
    }
    return 0;
}

/* ---- the Item Shop's stock -------------------------------------------------------------------- */

/* MP2 games last 20, 35 or 50 turns; MP4's other lengths take the nearest MP2 table */
static s32 Item2PhaseGet(void)
{
    s32 len = GWSystem.max_turn;
    s32 turn = GWSystem.turn;
    s32 t = (len <= 27) ? 0 : (len <= 42) ? 1 : 2;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (item2PhaseTbl[t][i] <= turn && turn < item2PhaseTbl[t][i + 1]) {
            break;
        }
    }
    return i;
}

/* the items for sale to this player now; a Skeleton Key only where the board has Keyed Gates (Kyle 12-16: the
   Mini Mushroom pipes of MP4's boards are gates) and the Dueling Glove only once MP2's duels are ported */
s32 Item2StockGet(s32 player, s8 *list)
{
    s32 rank = BoardPlayerRankCalc(player);
    const s8 *src;
    s32 n = 0;
    s32 i;

    if (rank < 0 || rank > 3) {
        rank = 3;
    }
    src = item2ListTbl[item2ListRow[Item2PhaseGet()][rank]];
    for (i = 0; i < 6 && src[i] >= 0; i++) {
        if (src[i] == ITEM2_SKELETON_KEY && GWBoardCustomGet() != GW_BOARD_CUSTOM_NONE
            && !GWBoardCustomIsMP2() && !GWBoardCustomIsMP3()) {
            continue;
        }
        if (src[i] == ITEM2_DUELING_GLOVE && !ITEM2_DUEL_ON) {
            continue;
        }
        list[n++] = src[i];
    }
    return n;
}

/* player.c BoardPlayerItemAdd (through orb.c OrbItemConvert): an MP4 item that a lottery, Mushroom Space or item
   minigame hands out, as the MP2 item that does the same (MP2 has no such givers on MP4's boards); the rest
   become an item from the Item Shop's list for the current player */
s32 Item2ItemConvert(s32 item)
{
    s8 list[6];
    s32 n;

    if (!Item2On() || item < 0 || item >= 14) {
        return item;
    }
    switch (item) {
        case 0: /* Mini Mushroom */
        case 1: /* Mega Mushroom */
            return ITEM2_ITEM(ITEM2_MUSHROOM);
        case 2: /* Super Mini Mushroom */
        case 3: /* Super Mega Mushroom */
            return ITEM2_ITEM(ITEM2_GOLDEN_MUSHROOM);
        case 5: /* Warp Pipe */
            return ITEM2_ITEM(ITEM2_WARP_BLOCK);
        case 6: /* Swap Card */
            return ITEM2_ITEM(ITEM2_PLUNDER_CHEST);
        case 10: /* Bowser Suit */
            return ITEM2_ITEM(ITEM2_BOWSER_SUIT);
        case 12: /* Magic Lamp */
            return ITEM2_ITEM(ITEM2_MAGIC_LAMP);
        case 7: /* Sparky Sticker */
        case 9: /* Chomp Call: MP2's item minigames hand out the Bowser Bomb */
            if (Item2BabyBowserOn()) {
                return ITEM2_ITEM(ITEM2_BOWSER_BOMB);
            }
            break;
    }
    n = Item2StockGet(GWSystem.player_curr, list);
    if (n <= 0) {
        return ITEM2_ITEM(ITEM2_MUSHROOM);
    }
    return ITEM2_ITEM(list[BoardRandMod(n)]);
}

/* ---- Mario Party 1: the Mushroom Space ----------------------------------------------------------- */

static s8 item1Again[4];

/* MP1's own Mushroom Space: controlled by Settings Page 2 "Special Dice" (defaults ON on MP1 boards and under
   MP1 items; OFF elsewhere, and toggleable independently on any board). */
BOOL Item1SpaceOn(void)
{
    return Item2PartyOn() && GWSpecialDiceGet() == GW_SPECIAL_DICE_ON;
}

#define MP1_BLOCK_FILE 6 /* data/w4N.bin file 6 (mp1-port/tools/make_w4n.py), see game/board/mp1board.h */

/* MP1 0xFD2773 */
static const char item1SickText[] = "\x0BYou\x5Cre\x10still\x10sick\x10" "from\x10the\x10\x1E\x04Poisonous\x10Mushroom\x1E\x08\x85\xFF";
/* MP1 0xFD274D */
static const char item1PoisonText[] = "\x0BYou\x10picked\x10" "a\x10\x1E\x04Poisonous\x10Mushroom\x1E\x08\xC2\xFF";

BOOL Item1TurnSkipExec(s32 player)
{
    item1Again[player] = 0;
    if (!Item1SpaceOn() || !(Item3StatGet(player) & ITEM1_STAT_SICK)) {
        return FALSE;
    }
    Item3StatClear(player, ITEM1_STAT_SICK);
    Item2SePlay(ITEM1_SE_BAD); /* func_8005727C: PlaySound(0x100) with text 0x17C */
    BoardWinCreate(0, (uintptr_t)item1SickText, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return TRUE;
}

BOOL Item1AgainTake(s32 player)
{
    if (!item1Again[player]) {
        return FALSE;
    }
    item1Again[player] = 0;
    return Item1SpaceOn();
}

/* MP1's spinning block (dir 0x0A file 0x0A animation): picture, N64 frames (30 a second, so x2 here).
   Pictures 0 Mushroom, 1/5 Mushroom turning, 2 Poisonous Mushroom, 3/4 Poisonous Mushroom turning, 6 edge on.
   A hit lands on the face the block shows or turns toward: half the turn each, as in MP1. */
static const u8 item1BlockSeq[8][3] = {
    { 0, 7, 0 }, { 1, 4, 0 }, { 6, 4, 1 }, { 3, 4, 1 }, { 2, 7, 1 }, { 4, 4, 1 }, { 6, 4, 0 }, { 5, 4, 0 },
};

#define ITEM1_BLOCK_Y 270.0f /* above the head, where MP4's Mushroom Space boxes float */

void Item1MushroomExec(s32 player)
{
    ANIMDATA *anim;
    void *data;
    s16 grp = -1;
    s16 sprite;
    s32 seq = 0;
    s32 timer;
    s32 comWait;
    BOOL hit = FALSE;
    BOOL poison;
    s32 spin;
    Vec pos;
    Vec scr;

    item1Again[player] = 0;
    omVibrate(player, 12, 6, 6);
    BoardCameraViewSet(3);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    BoardCameraMotionWait();
    BoardPlayerIdleSet(player);
    data = NULL;
    if (Item2FileHas(ITEM2_FILE_BLOCK)) {
        data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W10, ITEM2_FILE_BLOCK), HU_MEMNUM_OVL, HEAP_MODEL);
    }
    else if (GWBoardCustomIsMP1() && HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) > MP1_BLOCK_FILE) {
        data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP1_BLOCK_FILE), HU_MEMNUM_OVL, HEAP_MODEL);
    }
    {
        if (data != NULL) {
            anim = HuSprAnimRead(data);
            sprite = HuSprCreate(anim, 0x0B, 0);
            grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(grp, 0, sprite);
            HuSprAttrSet(grp, 0, HUSPR_ATTR_NOANIM);
            HuSprScaleSet(grp, 0, 2.5f, 2.5f);
        }
    }
    Item2SePlay(ITEM1_SE_APPEAR);
    spin = Item2SePlay(ITEM1_SE_SPIN); /* loops until the hit (MP1 stops it the same way) */
    timer = item1BlockSeq[0][1] * 2;
    comWait = 40 + (s32)BoardRandMod(90);
    while (1) {
        if (grp != -1) {
            BoardPlayerPosGet(player, &pos);
            pos.y += ITEM1_BLOCK_Y;
            Hu3D3Dto2D(&pos, 1, &scr);
            HuSprPosSet(grp, 0, scr.x, scr.y);
            HuSprBankSet(grp, 0, item1BlockSeq[seq][0]);
        }
        if (!hit) {
            if (GWPlayer[player].com ? (--comWait <= 0) : (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) != 0) {
                hit = TRUE;
                BoardPlayerMotionStart(player, 11, 0); /* MP4's jump at a block */
            }
        }
        else if (BoardPlayerMotionTimeGet(player) >= 27.0f) {
            break; /* the head meets the block: it stops on this face */
        }
        HuPrcVSleep();
        if (--timer <= 0) {
            seq = (seq + 1) & 7;
            timer = item1BlockSeq[seq][1] * 2;
        }
    }
    /* MP1 func_8004017C (block kind 3): the face is drawn when the block is hit, rand8() % 3 + 3, and every
       value but 3 becomes 4; func_80041644 = value - 3, and the turn code (func_8005727C) rolls again on 1.
       So a Poisonous Mushroom one hit in three, whatever face the block was showing. */
    poison = BoardRandMod(3) == 0;
    if (spin != -1) {
        HuAudFXStop(spin);
    }
    if (poison) {
        Item2SePlay(ITEM1_SE_HIT_POISON);
    }
    else {
        Item2SePlay(ITEM1_SE_HIT_MUSHROOM);
    }
    omVibrate(player, 12, 4, 2);
    if (grp != -1) {
        HuSprBankSet(grp, 0, poison ? 2 : 0);
    }
    while (!BoardPlayerMotionEndCheck(player)) {
        HuPrcVSleep();
    }
    BoardPlayerIdleSet(player);
    HuPrcSleep(30);
    if (poison) {
        Item2SePlay(ITEM1_SE_BAD);
    }
    else {
        Item2SePlay(ITEM1_SE_GOOD);
    }
    if (poison) {
        Item3StatSet(player, ITEM1_STAT_SICK);
        BoardWinCreate(0, (uintptr_t)item1PoisonText, -1);
        BoardWinWait();
        BoardWinKill();
    }
    else {
        BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE); /* the joy pose */
        HuPrcSleep(30);
        BoardPlayerMotionEndWait(player);
        BoardPlayerIdleSet(player);
        item1Again[player] = 1; /* player.c: the Dice Block again */
    }
    if (grp != -1) {
        HuSprGrpKill(grp);
    }
    BoardCameraViewSet(2);
    BoardCameraMotionWait();
}
