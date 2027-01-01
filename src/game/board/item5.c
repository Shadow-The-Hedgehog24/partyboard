/* Mario Party 5 capsules as Items rule 5 (Kyle 2026-12-16): the table, the draws, the use and throw flow, the
 * capsule spaces and the Capsule Machine. See include/game/board/item5.h. Ported from the MP5 decomp
 * (src/game/board/capsule.c, capmachine.c, masu.c); words from MP5's English text, banks 52-57. */
#include "game/board/item5.h"
#include "game/board/orb.h"
#include "game/board/orbmp7.h"
#include "game/board/mp3board.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/space.h"
#include "game/board/audio.h"
#include "game/board/model.h"
#include "game/bowser_mode.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/audio.h"
#include "game/flag.h"
#include "game/process.h"
#include "game/data.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "string.h"

/* capsule.c capsuleTbl + capmain.c capsuleData (masuF) + EX98 names + EX99 descriptions */
static const ITEM5DATA item5Data[ITEM5_MAX] = {
    { 0, ITEM5_COLOR_GREEN, 5, 'A', 0, 0, "Mushroom", "Adds one dice block." },
    { 1, ITEM5_COLOR_GREEN, 10, 'B', 0, 0, "Super Mushroom", "Adds two dice blocks." },
    { 2, ITEM5_COLOR_GREEN, 5, 'A', 0, 0, "Cursed Mushroom", "Reduces the dice roll by half." },
    { 3, ITEM5_COLOR_GREEN, 10, 'A', 0, 0, "Warp Pipe", "Exchanges places with another player." },
    { 4, ITEM5_COLOR_GREEN, 10, 'B', 0, 0, "Klepto", "Calls Klepto, who takes you to another\nplayer's position." },
    { 5, ITEM5_COLOR_GREEN, 10, 'C', 0, 0, "Bubble", "Advances you 10 spaces and burns\nall of your capsules." },
    { 6, ITEM5_COLOR_GREEN, 20, 'E', 1, 0, "Wiggler", "Takes you to a star space." },
    { -1 }, { -1 }, { -1 },
    { 7, ITEM5_COLOR_YELLOW, 5, 'A', 0, 0, "Hammer Bro", "Calls a Hammer Bro to hit a player\nand take away 10 coins." },
    { 8, ITEM5_COLOR_YELLOW, 5, 'A', 0, 0, "Coin Block", "Contains 10 coins." },
    { 9, ITEM5_COLOR_YELLOW, 5, 'B', 0, 0, "Spiny", "Takes 10 coins from a player and\ngives them to you." },
    { 10, ITEM5_COLOR_YELLOW, 10, 'D', 0, 0, "Paratroopa", "Takes coins equal to the number of\nyour roll away from all players." },
    { 11, ITEM5_COLOR_YELLOW, 10, 'E', 1, 0, "Bullet Bill", "Bullet Bill carries you the total of the dice and\ntakes 30 coins from each player you pass." },
    { 12, ITEM5_COLOR_YELLOW, 5, 'C', 0, 0, "Goomba", "Exchanges coins with another player." },
    { 13, ITEM5_COLOR_YELLOW, 0, 'B', 1, 1, "Bob-omb", "Sets a Bob-omb, and all players on it\nwhen it explodes lose 20 coins." },
    { 14, ITEM5_COLOR_YELLOW, 10, 'A', 1, 1, "Koopa Bank", "Calls Koopa who collects 5 coins each time\nyou pass. Land on it to get the bank's coins." },
    { -1 }, { -1 },
    { 15, ITEM5_COLOR_RED, 10, 'B', 0, 0, "Kamek", "Shuffles everyone's capsules." },
    { 16, ITEM5_COLOR_RED, 5, 'C', 0, 0, "Mr. Blizzard", "Calls Mr. Blizzard who crushes the\ncharacter and takes their capsules." },
    { 17, ITEM5_COLOR_YELLOW, 5, 'B', 0, 0, "Piranha Plant", "Calls a Piranha Plant who eats the player\nand takes half of his or her coins." },
    { 18, ITEM5_COLOR_RED, 10, 'C', 0, 0, "Magikoopa", "Exchanges capsules with another player." },
    { 19, ITEM5_COLOR_RED, 10, 'C', 0, 0, "Ukiki", "Takes all of a rival's capsules and\nuses them on the game board." },
    { 20, ITEM5_COLOR_RED, 10, 'B', 0, 0, "Lakitu", "Steals a capsule from the player\nindicated." },
    { -1 }, { -1 }, { -1 }, { -1 },
    { 21, ITEM5_COLOR_BLUE, 15, 'D', 1, 0, "Tweester", "Changes the position of a star." },
    { 22, ITEM5_COLOR_BLUE, 10, 'D', 0, 0, "Duel", "Starts a duel with a selected opponent." },
    { 23, ITEM5_COLOR_BLUE, 15, 'D', 1, 0, "Chain Chomp", "Steals either coins or a star from the\nindicated player." },
    { 24, ITEM5_COLOR_BLUE, -1, 'C', 1, 0, "Bone", "Distracts a Chain Chomp and keeps\nit from attacking you." },
    { 25, 4, -1, 'C', 0, 0, "Bowser", "Increases Bowser spaces and is\nactive as soon as it appears." },
    { 26, ITEM5_COLOR_BLUE, 20, 'E', 1, 0, "Chance", "Exchanges coins and stars among players." },
    { 27, ITEM5_COLOR_BLUE, -1, 'E', 1, 0, "Miracle", "Doesn't do anything if you have one,\nbut what happens if you get three?" },
    { 27, ITEM5_COLOR_BLUE, -1, 'Z', 1, 0, "Donkey Kong", "" },
    { 27, ITEM5_COLOR_BLUE, -1, 'Z', 1, 0, "VS", "" },
};

/* the same rows for the orb engine (OrbDataGet in MP5 mode): every capsule can be thrown on a space */
static ORBDATA item5Orb[ITEM5_MAX];
static s8 item5OrbInit;
static s8 item5Missing; /* data/mp5cap.bin is not on the disc */

BOOL Item5On(void)
{
    if (!GWPartyGet() || _CheckFlag(FLAG_ID_MAKE(1, 11)) || item5Missing) {
        return FALSE;
    }
    return GWItemsGet() == 5;
}

const ITEM5DATA *Item5DataGet(s32 capsule)
{
    if (capsule < 0 || capsule >= ITEM5_MAX || item5Data[capsule].sel < 0) {
        return NULL;
    }
    return &item5Data[capsule];
}

const ORBDATA *Item5OrbDataGet(s32 capsule)
{
    s32 i;

    if (!item5OrbInit) {
        for (i = 0; i < ITEM5_MAX; i++) {
            item5Orb[i].kind = ORB_KIND_SPACE;
            item5Orb[i].model = -1;
            item5Orb[i].minPrice = (item5Data[i].cost > 0) ? item5Data[i].cost : 5;
            item5Orb[i].name = (item5Data[i].sel >= 0) ? item5Data[i].name : NULL;
            item5Orb[i].desc = item5Data[i].desc;
        }
        item5OrbInit = TRUE;
    }
    if (Item5DataGet(capsule) == NULL || capsule >= ITEM5_DONKEY) {
        return NULL;
    }
    return &item5Orb[capsule];
}

s32 Item5DataNum(s32 file)
{
    return (file < 0) ? -1 : DATA_MAKE_NUM(DATADIR_MP5CAP, file);
}

void Item5BoardDataOpen(void)
{
    item5Missing = 0;
    if (GWItemsGet() == 5 && DVDConvertPathToEntrynum(ITEM5_DATA_FILE) < 0) {
        OSReport("item5: %s not found: this party plays with MP4 items\n", ITEM5_DATA_FILE);
        item5Missing = 1;
    }
}

s32 Item5ModelFile(s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    return (data != NULL) ? ITEM5_ORB_FILE_BASE + data->sel : -1;
}

s32 Item5ShellFile(s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    if (data == NULL) {
        return -1;
    }
    return ITEM5_ORB_FILE_BASE + ((data->color >= 4) ? ITEM5_FILE_SHELL_KOOPA : ITEM5_FILE_SHELL + data->color);
}

s32 Item5IconBank(s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    return (data != NULL) ? data->color : 0;
}

/* ---- saved state: unk_6A[0x5C..0x5D] Koopa Bank coins, [0x5E..0x5F] the dice each player rolls next (one
   nibble each: 0 normal, 1 Mushroom, 2 Super Mushroom, 3 Cursed Mushroom, 4 Bullet Bill; MP5 GwPlayer.saiMode) */
s32 Item5BankGet(void)
{
    return (GWSystem.unk_6A[0x5C] << 8) | GWSystem.unk_6A[0x5D];
}

void Item5BankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 0xFFFF) {
        coins = 0xFFFF;
    }
    GWSystem.unk_6A[0x5C] = (u8)(coins >> 8);
    GWSystem.unk_6A[0x5D] = (u8)coins;
}

s32 Item5SaiModeGet(s32 player)
{
    u8 b = GWSystem.unk_6A[0x5E + ((player & 3) >> 1)];

    return (player & 1) ? (b >> 4) : (b & 0xF);
}

void Item5SaiModeSet(s32 player, s32 mode)
{
    u8 *b = &GWSystem.unk_6A[0x5E + ((player & 3) >> 1)];

    if (player & 1) {
        *b = (u8)((*b & 0x0F) | ((mode & 0xF) << 4));
    }
    else {
        *b = (u8)((*b & 0xF0) | (mode & 0xF));
    }
}

/* ---- text ---------------------------------------------------------------------------------------- */

static char item5Text[512];

void Item5Say(const char *text, u32 insert0, u32 insert1)
{
    item5Text[0] = 0;
    OrbTextCat(item5Text, sizeof(item5Text), text);
    OrbTextCat(item5Text, sizeof(item5Text), "\xFF");
    BoardWinCreate(2, (uintptr_t)item5Text, -1);
    if (insert0 != ITEM5_NOINS) {
        BoardWinInsertMesSet(insert0, 0);
    }
    if (insert1 != ITEM5_NOINS) {
        BoardWinInsertMesSet(insert1, 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* EX03 29 "You got the X Capsule!" */
static void Item5StrCat(char *dst, s32 size, const char *src)
{
    s32 n = 0;

    while (n < size - 1 && dst[n] != 0) {
        n++;
    }
    while (*src != 0 && n < size - 1) {
        dst[n++] = *src++;
    }
    dst[n] = 0;
}

void Item5GotSay(s32 capsule)
{
    char got[96];

    got[0] = 0;
    Item5StrCat(got, sizeof(got), "You got the \x1E\x05");
    Item5StrCat(got, sizeof(got), (Item5DataGet(capsule) != NULL) ? item5Data[capsule].name : "");
    Item5StrCat(got, sizeof(got), " Capsule\x1E\x08!");
    Item5Say(got, ITEM5_NOINS, ITEM5_NOINS);
}

/* a text, a number, a text */
void Item5SayNum(const char *a, s32 num, const char *b)
{
    item5Text[0] = 0;
    OrbTextCat(item5Text, sizeof(item5Text), a);
    OrbTextNumCat(item5Text, sizeof(item5Text), num);
    OrbTextCat(item5Text, sizeof(item5Text), b);
    OrbTextCat(item5Text, sizeof(item5Text), "\xFF");
    BoardWinCreate(2, (uintptr_t)item5Text, -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* a choice window; inserts 0-2 are character names (-1 = none); returns the row, -1 for B */
s32 Item5Choice(const char *text, const s32 *names, s32 nameNum, s32 comChoice, s32 player)
{
    s32 i;

    item5Text[0] = 0;
    OrbTextCat(item5Text, sizeof(item5Text), text);
    BoardWinCreateChoice(2, (uintptr_t)item5Text, -1, (comChoice >= 0) ? comChoice : 0);
    for (i = 0; i < nameNum; i++) {
        BoardWinInsertMesSet(GWPlayer[names[i]].character, i);
    }
    if (player >= 0 && GWPlayer[player].com) {
        BoardComKeySetUp();
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return BoardWinChoiceGet();
}

/* ---- draws (capsule.c MBCapsuleListGet, MBCapsuleNextGet) ------------------------------------------ */

static s32 Item5BankSpaceNum(void)
{
    s32 n = 0;
    s32 i;

    for (i = 1; i <= BoardSpaceCountGet(0); i++) {
        if (OrbMasuGet(i) == ITEM5_BANK) {
            n++;
        }
    }
    return n;
}

static s32 Item5ListGet(s32 *list)
{
    s32 redNum = 0;
    s32 bankNum = Item5BankSpaceNum();
    s32 num = 0;
    s32 i;

    for (i = 1; i <= BoardSpaceCountGet(0); i++) {
        if (BoardSpaceTypeGet(0, i) == 2) {
            redNum++;
        }
    }
    for (i = 0; i <= ITEM5_MIRACLE; i++) {
        if (Item5DataGet(i) == NULL) {
            continue;
        }
        if (GWTeamGet() && i == ITEM5_MIRACLE) {
            continue;
        }
        if (redNum <= 0 && i == ITEM5_KOOPA) {
            continue;
        }
        if (Item5BankGet() > 0 && bankNum >= 1 && i == ITEM5_BANK) {
            continue;
        }
        if (GWSystem.max_turn - GWSystem.turn < 5 && i == ITEM5_DUEL) {
            continue;
        }
        list[num++] = i;
    }
    return num;
}

static float Item5Rand(void)
{
    return (BoardRandMod(0x8000) & 0x7F) * (1.0f / 127.0f);
}

static void Item5Shuffle(s32 *list, s32 num)
{
    s32 i;
    s32 j;
    s32 t;

    for (i = 0; i < num * 5; i++) {
        j = BoardRandMod(num);
        if (i % num != j) {
            t = list[i % num];
            list[i % num] = list[j];
            list[j] = t;
        }
    }
}

s32 Item5NextGet(s32 rank)
{
    static const s8 chanceData[3][4][5] = {
        { { 70, 15, 15, 0, 0 }, { 70, 20, 10, 0, 0 }, { 70, 20, 0, 10, 0 }, { 50, 30, 0, 20, 0 } },
        { { 40, 30, 30, 0, 0 }, { 30, 30, 20, 20, 0 }, { 10, 40, 10, 30, 10 }, { 10, 40, 0, 30, 20 } },
        { { 30, 30, 30, 10, 0 }, { 20, 20, 20, 30, 10 }, { 10, 30, 0, 40, 20 }, { 10, 20, 0, 40, 30 } },
    };
    static const s8 maxTurnTbl[9] = { 10, 15, 20, 25, 30, 35, 40, 45, 50 };
    static const s8 turnTbl[9][2] = { { 3, 6 }, { 5, 10 }, { 5, 15 }, { 8, 16 }, { 10, 20 }, { 10, 20 }, { 13, 26 }, { 15, 30 }, { 15, 35 } };
    s32 list[ITEM5_MAX];
    s32 out[ITEM5_MAX];
    s32 code[5];
    s32 acc[5];
    s32 num = Item5ListGet(list);
    s32 part;
    s32 seg;
    s32 total = 0;
    s32 idx = 0;
    s32 pick;
    s32 i;
    float chance;

    if (num <= 0) {
        return ITEM5_KINOKO;
    }
    if (rank < 0) {
        Item5Shuffle(list, num);
        return list[BoardRandMod(num)];
    }
    for (i = 0; i < 8; i++) {
        if (GWSystem.max_turn <= maxTurnTbl[i]) {
            break;
        }
    }
    seg = i;
    for (i = 0; i < 2; i++) {
        if (GWSystem.turn < turnTbl[seg][i]) {
            break;
        }
    }
    part = i;
    if (rank > 3) {
        rank = 3;
    }
    for (i = 0; i < 5; i++) {
        if (chanceData[part][rank][i] > 0) {
            total += chanceData[part][rank][i];
            code[idx] = 'A' + i;
            acc[idx] = total;
            idx++;
        }
    }
    chance = Item5Rand() * total;
    for (i = 0; i < idx; i++) {
        if (chance < acc[i]) {
            break;
        }
    }
    if (i >= idx) {
        i = 0;
    }
    pick = code[i];
    for (i = 0, idx = 0; i < num; i++) {
        if (item5Data[list[i]].cls == pick) {
            out[idx++] = list[i];
        }
    }
    if (idx <= 0) {
        return Item5NextGet(-1);
    }
    Item5Shuffle(out, idx);
    return out[BoardRandMod(idx)];
}

s32 Item5ForPlayer(s32 player)
{
    s32 rank = BoardPlayerRankCalc(player);

    return Item5NextGet((rank < 0) ? 0 : rank);
}

/* ---- dice (player.c MBPlayerSaiTypeGet + sai.c saiMaxTbl / saiMaxNumTbl) --------------------------- */

static s8 item5KillerMove[4]; /* this move rides Bullet Bill (MBKillerExec), cleared on landing */

/* Dice Blocks for this roll and the highest number on them (roll.c); consumes the player's dice mode */
s32 Item5RollDice(s32 player, s32 *max)
{
    s32 mode = Item5SaiModeGet(player);

    Item5SaiModeSet(player, 0);
    switch (mode) {
        case 1:
            return 2;
        case 2:
            return 3;
        case 3:
            *max = (GWSystem.max_turn <= 20) ? 3 : 5; /* saiShortMaxNumTbl / saiMaxNumTbl */
            return 1;
        case 4:
            item5KillerMove[player & 3] = 1;
            return 1;
        default:
            return 0;
    }
}

s32 Item5UseDiceNum(s32 item)
{
    (void)item;
    return 0; /* MP5 keeps the dice in the player's dice mode (Item5RollDice) */
}

BOOL Item5UseDiceSlow(s32 item)
{
    (void)item;
    return FALSE;
}

/* ---- use (capsule.c MBCapsuleUseExec): pick a space, your own = use it yourself ----------------------- */

s32 Item5ComPosGet(s32 player, s32 capsule); /* item5com: the CPU's space (own space = self) */

static BOOL Item5SelfCheck(s32 player, s32 capsule)
{
    const ITEM5DATA *data = Item5DataGet(capsule);

    if (data == NULL || data->cost < 0 || capsule == ITEM5_HONE || capsule == ITEM5_MIRACLE) {
        Item5Say("You cannot use this capsule on yourself.", ITEM5_NOINS, ITEM5_NOINS);
        return FALSE;
    }
    if (BoardPlayerCoinsGet(player) < data->cost) {
        Item5Say("You don't have enough coins to use\nthis capsule on yourself.", ITEM5_NOINS, ITEM5_NOINS);
        return FALSE;
    }
    return TRUE;
}

BOOL Item5UseExec(s32 player, s32 capsule)
{
    s32 space;
    s32 here = GWPlayer[player].space_curr;
    const ITEM5DATA *data = Item5DataGet(capsule);
    s32 i;

    if (data == NULL) {
        return FALSE;
    }
    if (GWPlayer[player].com) {
        space = Item5ComPosGet(player, capsule);
    }
    else {
        Orb7PosMp5Set(TRUE);
        space = Orb7PosSet(player, capsule);
        Orb7PosMp5Set(FALSE);
    }
    OSReport("item5 use: player %d capsule %d -> space %d\n", player, capsule, space);
    if (space < 0) {
        return FALSE;
    }
    if (space == here) {
        if (!Item5SelfCheck(player, capsule)) {
            return FALSE;
        }
        for (i = 0; i < data->cost; i++) {
            BoardPlayerCoinsAdd(player, -1); /* MP5: using it yourself costs its coins */
            HuAudFXPlay(0xE);
            HuPrcSleep(2);
        }
        if (data->cost > 0) {
            HuAudFXPlay(0xF);
        }
        Item5ExecSpaceSet(-1);
        Item5Exec(player, capsule, FALSE);
        return TRUE;
    }
    Orb7Throw(player, space, capsule);
    OrbMasuClear(space);
    OrbMasuSet(space, capsule, (capsule == ITEM5_BOMHEI) ? 3 : 0); /* MBMasuBomheiSet: the fuse counts 3 */
    return TRUE;
}

/* ---- spaces (masu.c MBMasuWalkExec / MBMasuWalkEndExec) -------------------------------------------- */

BOOL Item5LandExec(s32 player, s32 space)
{
    s32 capsule = OrbMasuGet(space);
    BOOL moved;

    item5KillerMove[player & 3] = 0;
    if (capsule == ORB_NONE || Item5DataGet(capsule) == NULL) {
        return Mp3LandExec(player, space);
    }
    if (capsule == ITEM5_KOOPA && BowserModeIsActive() && BoardSpaceTypeGet(0, space) == 3) {
        return Mp3LandExec(player, space); /* QA5: a Bowser Space of its own then: Bowser's Gift, not both events */
    }
    Item5ExecSpaceSet(space);
    moved = !Item5Exec(player, capsule, FALSE);
    if (moved) {
        return TRUE; /* MP5: a player moved by the capsule skips the space's own event */
    }
    return Mp3LandExec(player, space);
}

void Item5WalkExec(s32 player, s32 space)
{
    s32 capsule = OrbMasuGet(space);
    s32 i;
    s32 coins;

    if (item5KillerMove[player & 3]) {
        /* capmain.c CapsuleKillerMain: Bullet Bill hits everyone on the spaces he passes, 30 coins each */
        for (i = 0; i < 4; i++) {
            if (i == player || GWPlayer[i].space_curr != space) {
                continue;
            }
            if (GWTeamGet() && GWPlayerTeamGet(i) == GWPlayerTeamGet(player)) {
                continue;
            }
            coins = BoardPlayerCoinsGet(i);
            if (coins > 30) {
                coins = 30;
            }
            Item5CoinsMove(i, player, coins);
        }
    }
    if (capsule == ORB_NONE || Item5DataGet(capsule) == NULL || !item5Data[capsule].masuF) {
        return;
    }
    if (GWPlayer[player].roll <= 1) {
        return; /* MBCapsuleExec: masuF only while walkNum > 1 (landing does it then) */
    }
    Item5ExecSpaceSet(space);
    Item5Exec(player, capsule, TRUE);
}

/* ---- the Capsule Machine (capmachine.c MBCapMachineExec, Item Style Capsule Machine) ---------------- */

BOOL Item5MachineExec(s32 player, s16 shopModel, float scale)
{
    s32 capsule;
    s32 choice;
    BOOL sceneF;

    if (OrbCount(player) >= ORB_HOLD_MAX) {
        Item5Say("You can only hold three capsules,\nso you can't have another one.", ITEM5_NOINS, ITEM5_NOINS);
        return FALSE;
    }
    if (GWSystem.turn >= GWSystem.max_turn) {
        Item5Say("Because it's your last turn,\nyou can't use the capsule machine.", ITEM5_NOINS, ITEM5_NOINS);
        return FALSE;
    }
    choice = Item5Choice("It's a capsule machine!\nDo you want to use it?\n\x0FYes\n\x0FNo", NULL, 0, 0, player);
    if (choice != 0) {
        return FALSE;
    }
    sceneF = Item5MachineOpen(player, shopModel, scale);
    capsule = Item5ForPlayer(player);
    if (sceneF) {
        Item5MachineBallGive(player, capsule);
    }
    if (capsule == ITEM5_KOOPA) {
        if (sceneF) {
            Item5MachineClose(player, TRUE); /* his own scene needs the board */
        }
        Item5ExecSpaceSet(-1);
        Item5Exec(player, capsule, FALSE); /* "active as soon as it appears" */
        return TRUE;
    }
    OrbAdd(player, capsule);
    HuAudFXPlay(0x19);
    if (sceneF) {
        BoardPlayerRotYSet(player, 0.0f);
        BoardPlayerMotionShiftSet(player, 0xC, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    }
    Item5GotSay(capsule);
    if (sceneF) {
        BoardPlayerMotionEndWait(player);
        BoardPlayerIdleSet(player);
        if (OrbCount(player) >= ORB_HOLD_MAX) {
            Item5Say("Now your capsule capacity is full!\nUse some of the ones you have, or\nyou can't get any new ones!", ITEM5_NOINS, ITEM5_NOINS);
        }
        Item5MachineClose(player, TRUE);
    }
    Item5MiracleCheck(player);
    return TRUE;
}
