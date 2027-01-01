/* Mario Party 7 orbs for Mario Party 4 (Kyle 2026-12-11), see include/game/board/orb.h.
 *
 * Everything here is read from Mario Party 7 (USA) itself, not guessed:
 *   orbData       <- CapsuleData (main.dol 0x80274488): model, shell, kind, minimum price; names and
 *                    descriptions from messdata_eng.bin bank 0x1B
 *   orbList*      <- capsule.bin files 0x59-0x5E, the Party Mode orb lists of MP7's six boards
 *                    (MBCapsuleListRead); 16-byte rows: id, price by rank tier, Orb Space weights by rank
 *                    for each half of the game, Orb Hut weights for each half
 *   orbCharTbl    <- capsuleCharTbl (0x80275450), keyed here by who the character is, since MP4's
 *                    character numbers differ from MP7's (MP4 5 is DK, MP7 5 is Daisy)
 *   price, stock and draw rules <- MBCapsuleShopPriceGet, CapsuleShopNextGet, MBCapsuleNextGet
 * The lists were generated from capsule.bin by mp7-orbs/orblists.py's sister script; MP4 boards use
 * orbListMp4 (Kyle 2026-12-11: MP7's general list without the board-only Lakitu and Bandit).
 *
 * A new main.dol unit (like bowser_work.c): its statics are main.dol globals, so they survive every
 * overlay change. What must survive a save lives in GWSystem.unk_6A (gamework_data.h). */
#include "game/board/orb.h"
#include "game/board/item5.h"
#include "game/board/item3.h"
#include "game/board/item2.h"
#include "game/board/itemdx.h"
#include "game/audio.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/chrman.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/data.h"
#include "dolphin/os.h"

typedef struct {
    s8 orb; /* ORB_NONE ends a list */
    s8 price[3]; /* rank 1st, 2nd, 3rd-4th */
    s8 space[2][4]; /* Orb Space weight by rank, first / second half of the game */
    s8 hut[4]; /* MP7: Orb Hut weight, first / second half; MP6: Orb Hut weight by rank (row byte 12 + rank) */
} ORBLISTROW;

const ORBDATA orbData[ORB_MAX] = {
    /* 0x00 */ { ORB_KIND_SELF, 0x00, 5, 0, "Mushroom", "Use on yourself\nMove using 2 Dice Blocks!" },
    /* 0x01 */ { ORB_KIND_SELF, 0x01, 10, 0, "Super 'Shroom", "Use on yourself\nMove using 3 Dice Blocks!" },
    /* 0x02 */ { ORB_KIND_SELF, 0x02, 10, 0, "Slow 'Shroom", "Use on yourself\nThe Dice Block will roll slowly..." },
    /* 0x03 */ { ORB_KIND_SELF, 0x03, 20, 0, "Metal 'Shroom", "Use on yourself\nEncase yourself in metal and move\nwithout being harmed by rivals' traps..." },
    /* 0x04 */ { ORB_KIND_SELF, 0x04, 20, 0, "Flutter", "Use on yourself\nFlutter will appear and fly you straight\nto the space where the Star is!" },
    /* 0x05 */ { ORB_KIND_SELF, 0x05, 20, 0, "Cannon", "Use on yourself\nHop aboard the big gun and ride!\nWho knows where you'll end up?" },
    /* 0x06 */ { ORB_KIND_SELF, 0x07, 20, 0, "Snack", "Use on yourself\nPrevents a Chain Chomp from stealing\nfrom you once... Lasts for 3 turns..." },
    /* 0x07 */ { ORB_KIND_SELF, 0x06, 20, 0, "Lakitu", "Use on yourself\nLakitu will bring you a treasure chest!\nOnly available in Neon Heights..." },
    /* 0x08 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x09 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x0A */ { ORB_KIND_SPACE, 0x08, 5, 0, "Hammer Bro", "Use on a space\nTake 10 coins from any opponent\nwho lands on it..." },
    /* 0x0B */ { ORB_KIND_SPACE, 0x09, 5, 0, "Piranha Plant", "Use on a space\nAny opponent who lands on it must\ngive you half of their coins..." },
    /* 0x0C */ { ORB_KIND_SPACE, 0x0A, 5, 0, "Spear Guy", "Use on a space\nAny foe who lands on it must give up\ncoins equal to a Dice Block roll..." },
    /* 0x0D */ { ORB_KIND_SPACE, 0x0B, 5, 0, "Kamek", "Use on a space\nIf an opponent lands on it, you take\nover one of his or her character spaces..." },
    /* 0x0E */ { ORB_KIND_SPACE, 0x0C, 5, 0, "Toady", "Use on a space\nTake an Orb from any opponent who\nlands on it..." },
    /* 0x0F */ { ORB_KIND_SPACE, 0x0D, 5, 0, "Mr. Blizzard", "Use on a space\nIf an opponent lands on it, the sorry\nplayer will lose every single Orb!" },
    /* 0x10 */ { ORB_KIND_SPACE, 0x0E, 5, 0, "Bandit", "Use on a space\nWhoever lands on it will lose some coins\nfrom a windmill... Only available in Windmillville..." },
    /* 0x11 */ { ORB_KIND_SPACE, 0x0F, 5, 0, "Pink Boo", "Use on a space\nAny foe who lands on it will lose a\nStar (or coins, if no Star is present)..." },
    /* 0x12 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x13 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x14 */ { ORB_KIND_ROADBLOCK, 0x10, 5, 0, "Spiny", "Use on a space\nAny opponent who passes it will\nlose 10 coins..." },
    /* 0x15 */ { ORB_KIND_ROADBLOCK, 0x11, 5, 0, "Zap", "Use on a space\nAny foe who passes it loses 3 coins\nfor every space he moves past it..." },
    /* 0x16 */ { ORB_KIND_ROADBLOCK, 0x12, 5, 0, "Tweester", "Use on a space\nAny opponent who passes it will be\nblown to another space..." },
    /* 0x17 */ { ORB_KIND_ROADBLOCK, 0x13, 5, 0, "Thwomp", "Use on a space\nAny opponent who passes it will get\nThwomped and must stop moving..." },
    /* 0x18 */ { ORB_KIND_ROADBLOCK, 0x14, 5, 0, "Warp Pipe", "Use on a space\nAn opponent who passes it will be\nwarped to another space!" },
    /* 0x19 */ { ORB_KIND_ROADBLOCK, 0x15, 5, 0, "Bob-omb", "Use on a space\nAny opponent caught in the explosion\nwill get thrown for a loop!" },
    /* 0x1A */ { ORB_KIND_CHAR, -1, 5, 0, "Circle Throw", "Use on yourself\nGrab every rival you pass and throw\nthem to a random space for 3 turns!" },
    /* 0x1B */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1C */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1D */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1E */ { ORB_KIND_CHAR, 0x16, 5, 0, "Fireball", "Use on yourself\nHit an opponent in front of you to\nsteal his or her coins for 3 turns..." },
    /* 0x1F */ { ORB_KIND_CHAR, 0x17, 5, 0, "Flower", "Use on yourself\nSpaces ahead of you will change to\nflower spaces, letting you ignore traps..." },
    /* 0x20 */ { ORB_KIND_CHAR, 0x18, 5, 0, "Egg", "Use on yourself\nEat Orbs in your path and turn them\ninto eggs... Yummy!" },
    /* 0x21 */ { ORB_KIND_CHAR, 0x19, 5, 0, "Vacuum", "Use on yourself\nSpin the wheel and take away whatever\nnumber you end up with from opponents..." },
    /* 0x22 */ { ORB_KIND_CHAR, 0x1A, 5, 0, "Magic", "Use on yourself\nUse powerful magic to turn invisible and\ndouble your Dice Block rolls for 2 turns..." },
    /* 0x23 */ { ORB_KIND_CHAR, 0x1B, 5, 0, "Triple 'Shroom", "Use on yourself\nUse the power of 3 mushrooms to\ndouble your Dice Blocks for 3 turns..." },
    /* 0x24-0x27: the new character orbs, designed by Kyle 2026-12-11 (no contents model yet: the shell alone) */
    /* 0x24 */ { ORB_KIND_CHAR, -1, 5, 0, "Banana Bushel", "Use on yourself\nA banana on every space ahead: grab\na coin for each space you pass for 3 turns!" },
    /* 0x25 */ { ORB_KIND_CHAR, -1, 5, 0, "Koopa Kid Crew", "Use on yourself\nKoopa Kid's brothers take one Orb\nfrom each opponent!" },
    /* 0x26 */ { ORB_KIND_CHAR, -1, 5, 0, "Fire Breath", "Use on yourself\nBreathe fire 5 spaces ahead or behind:\ntraps burn up, rivals hit lose 10 coins!" },
    /* 0x27 */ { ORB_KIND_CHAR, -1, 5, 0, "Arondight", "Use on yourself\nFly ahead and strike every rival you\npass for 10 coins! Lasts 2 turns..." },
    /* 0x28 */ { ORB_KIND_SPECIAL, 0x1C, 5, 0, "Koopa Kid", "Makes a Koopa Kid Space" },
};

#include "game/board/orb_lists.inc" /* MWCC does not search this file's own folder */

/* v17z316 Mario Party 6 orbs (Kyle 2026-12-14: a third Items choice). capsuleData (MP6 main.dol, capsule.s, 60 x 40 bytes):
   +0 contents capsule.bin file, +0x10 kind, +0x18 price (mbCapCostGet), names messdata bank 0x38, descriptions bank 0x37.
   MP6 ids: self 0-7, space 0x0A-0x11, roadblock 0x14-0x19, kept-only 0x1E-0x20 (MP6 kind 3: Snack, Boo-away, Barrel). */
const ORBDATA orbData6[ORB_MAX] = {
    /* 0x00 */ { ORB_KIND_SELF, 0x00, 5, 0, "Mushroom", "Use on yourself\nMove using two Dice Blocks!" },
    /* 0x01 */ { ORB_KIND_SELF, 0x01, 10, 0, "Super 'Shroom", "Use on yourself\nMove using three Dice Blocks!" },
    /* 0x02 */ { ORB_KIND_SELF, 0x02, 10, 0, "Sluggish 'Shroom", "Use on yourself\nThe Dice Block will roll slowly." },
    /* 0x03 */ { ORB_KIND_SELF, 0x03, 20, 0, "Metal Mushroom", "Use on yourself\nEncase yourself in metal and move\nwithout being harmed by traps." },
    /* 0x04 */ { ORB_KIND_SELF, 0x04, 20, 0, "Bullet Bill", "Use on yourself\nCatch a ride on a Bullet Bill and overtake\nan opponent to steal 20 coins." },
    /* 0x05 */ { ORB_KIND_SELF, 0x05, 15, 0, "Warp Pipe", "Use on yourself\nSwitch places with whoever the wheel\nof chance chooses!" },
    /* 0x06 */ { ORB_KIND_SELF, 0x06, 30, 0, "Flutter", "Use on yourself\nFlutter will appear and fly you straight\nto the Star Space!" },
    /* 0x07 */ { ORB_KIND_SELF, 0x07, 30, 0, "Cursed Mushroom", "Use on yourself\nThe numbers on the Dice Block will be\nreduced to 1-3." },
    /* 0x08 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x09 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x0A */ { ORB_KIND_SPACE, 0x08, 10, 0, "Spiny", "Use on a space\nAny opponent who lands on it will\nlose 10 coins." },
    /* 0x0B */ { ORB_KIND_SPACE, 0x09, 15, 0, "Goomba", "Use on a space\nAny foe who lands on it hits a Dice Block\nthat determines how many coins they give you." },
    /* 0x0C */ { ORB_KIND_SPACE, 0x0A, 20, 0, "Piranha Plant", "Use on a space\nAny opponent who lands on it must\ngive you half of their coins." },
    /* 0x0D */ { ORB_KIND_SPACE, 0x0B, 5, 0, "Klepto", "Use on a space\nAny opponent who lands on it will\nbe sent back to the Start Space." },
    /* 0x0E */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x0F */ { ORB_KIND_SPACE, 0x0C, 10, 0, "Toady", "Use on a space\nTake an Orb from any opponent who\nlands on it." },
    /* 0x10 */ { ORB_KIND_SPACE, 0x0D, 5, 0, "Kamek", "Use on a space\nIf an opponent lands on it, you get one\nof the Orbs he has placed on the board." },
    /* 0x11 */ { ORB_KIND_SPACE, 0x0E, 10, 0, "Mr. Blizzard", "Use on a space\nIf an opponent lands on it, she'll lose all of\nher Orbs." },
    /* 0x12 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x13 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x14 */ { ORB_KIND_ROADBLOCK, 0x0F, 10, 0, "Podoboo", "Use on a space\nAny opponent who passes it loses 10 coins." },
    /* 0x15 */ { ORB_KIND_ROADBLOCK, 0x10, 15, 0, "Zap", "Use on a space\nAny foe who passes it loses five\ncoins for every space he moves past it." },
    /* 0x16 */ { ORB_KIND_ROADBLOCK, 0x11, 15, 0, "Tweester", "Use on a space\nAny opponent who passes it will be\nblown away to another space." },
    /* 0x17 */ { ORB_KIND_ROADBLOCK, 0x12, 15, 0, "Thwomp", "Use on a space\nAny opponent who lands on it will get\nThwomped and must stop moving." },
    /* 0x18 */ { ORB_KIND_ROADBLOCK, 0x13, 10, 0, "Bob-omb", "Use on a space\nAny opponent who passes it will go\nhalf the spaces they rolled." },
    /* 0x19 */ { ORB_KIND_ROADBLOCK, 0x14, 10, 0, "Koopa Troopa", "Use on a space\nSwitch places with any opponent who\npasses it." },
    /* 0x1A */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1B */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1C */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1D */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x1E */ { ORB_KIND_PASSIVE, 0x15, 20, 0, "Snack", "Can't use\nPrevents a Chain-Chomp from stealing\nfrom you once. Can't be used or placed." },
    /* 0x1F */ { ORB_KIND_PASSIVE, 0x16, 10, 0, "Boo-away", "Can't use\nPrevents a Boo from stealing from you\nonce. Can't be used or placed." },
    /* 0x20 */ { ORB_KIND_PASSIVE, 0x21, 15, 0, "Barrel", "Can't use\nHide in a barrel to avoid a duel one\ntime. Can't be used or placed." },
    /* 0x21 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x22 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x23 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x24 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x25 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x26 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x27 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
    /* 0x28 */ { ORB_NONE, -1, 0, 0, NULL, NULL },
};

#include "game/board/orb6_lists.inc" /* mp6-boards/orbs/orb6lists.py from MP6 capsule.bin 74-79 */

static s8 orbSpacesFixed; /* OrbBoardSpacesFix done for this board start (reset by OrbBoardDataOpen) */

/* ---- settings --------------------------------------------------------------------------------- */

static s8 orbDataMissing; /* data/orb.bin is not on the disc: MP4 items, so nothing reads w10.bin's files as orb data */

BOOL OrbItemsOn(void)
{
    if (!GWPartyGet() || _CheckFlag(FLAG_ID_MAKE(1, 11)) || orbDataMissing) {
        return FALSE; /* Story Mode and the tutorial keep Mario Party 4's items */
    }
    return GWItemsGet() == GW_ITEMS_MP7 || GWItemsGet() == GW_ITEMS_MP6 || Item5On(); /* MP5 capsules run on the orb engine (item5.c) */
}

/* v17z316: the orbs are Mario Party 6's (Items: MP6) */
BOOL Orb6On(void)
{
    return OrbItemsOn() && GWItemsGet() == GW_ITEMS_MP6;
}

/* data/orb.bin (= MP7 capsule.bin repacked by mp7-orbs/tools/make_orb.py) is served through DATADIR_W10, the
   tutorial board's folder, which a party never reads. Opened at board start, given back when the party ends. */
void OrbBoardDataOpen(void)
{
    orbSpacesFixed = 0;
    orbBoardOrbHook = NULL; /* the board REL sets its Lakitu/Bandit part again in its create function */
    OrbPortSpacesSet(NULL, 0);
    OrbMasuDispReset(); /* the board (and its models) is made anew after every minigame */
    orbDataMissing = 0;
    Item5BoardDataOpen(); /* MP5 capsules: data/mp5cap.bin there? */
    if (OrbItemsOn()) {
        char *file = (GWItemsGet() == GW_ITEMS_MP6) ? ORB6_DATA_FILE : ORB_DATA_FILE;

        if (!HuDataDirAliasSet(DATADIR_W10, file)) {
            OSReport("orb: %s not found (or no alias slot): this party plays with MP4 items\n", file);
            orbDataMissing = 1;
        }
    }
    else if (!_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        HuDataDirAliasSet(DATADIR_W10, NULL);
    }
}

void OrbBoardDataClose(void)
{
    orbBoardOrbHook = NULL;
    HuDataDirAliasSet(DATADIR_W10, NULL);
}

s32 OrbDataNum(s32 file)
{
    if (file >= ITEM5_ORB_FILE_BASE) {
        return Item5DataNum(file - ITEM5_ORB_FILE_BASE); /* MP5 capsules: data/mp5cap.bin */
    }
    return (file < 0) ? -1 : DATA_MAKE_NUM(DATADIR_W10, file);
}

/* ---- data ------------------------------------------------------------------------------------- */

const ORBDATA *OrbDataGet(s32 orb)
{
    const ORBDATA *tbl;

    if (Item5On()) {
        return Item5OrbDataGet(orb); /* MP5 capsules: MP5's table (item5.c) */
    }
    tbl = Orb6On() ? orbData6 : orbData;
    if (orb < 0 || orb >= ORB_MAX || tbl[orb].name == NULL) {
        return NULL;
    }
    return &tbl[orb];
}

s32 OrbKindGet(s32 orb)
{
    const ORBDATA *data = OrbDataGet(orb);

    return (data != NULL) ? data->kind : ORB_NONE;
}

char *OrbNameGet(s32 orb)
{
    const ORBDATA *data = OrbDataGet(orb);

    return (data != NULL) ? data->name : "";
}

char *OrbDescGet(s32 orb)
{
    const ORBDATA *data = OrbDataGet(orb);

    return (data != NULL) ? data->desc : "";
}

s32 OrbModelFile(s32 orb)
{
    const ORBDATA *data;

    if (Item5On()) {
        return Item5ModelFile(orb);
    }
    data = OrbDataGet(orb);

    return (data != NULL) ? data->model : -1;
}

s32 OrbShellFile(s32 orb)
{
    s32 kind = OrbKindGet(orb);

    if (Item5On()) {
        return Item5ShellFile(orb); /* the capsule's colour */
    }
    if (kind == ORB_NONE) {
        return -1;
    }
    if (Orb6On()) {
        /* MP6 capsuleData +4: 0x1C self, 0x1D space, 0x1E roadblock, 0x1F kept-only (MP6 kind 3) */
        return 0x1C + ((kind == ORB_KIND_PASSIVE) ? 3 : kind);
    }
    if (kind == ORB_KIND_SPECIAL) {
        kind = ORB_KIND_CHAR; /* MP7 gives the Koopa Kid orb the character orbs' shell */
    }
    return 0x22 + kind;
}

/* ---- character orbs --------------------------------------------------------------------------- */

/* MP4 character number -> orb (capsuleCharTbl by character: Mario, Luigi, Peach, Yoshi, Wario, DK, Daisy, Waluigi) */
static const s8 orbCharTbl[8] = { ORB_FIREBALL, ORB_FIREBALL, ORB_FLOWER, ORB_EGG, ORB_VACUUM, ORB_CHAR_DK, ORB_FLOWER, ORB_VACUUM };
/* guests (chrman.h CHAR_GUEST_*): Toad, Toadette, Boo, Birdo, Dry Bones, Koopa Kid, Bowser */
static const s8 orbGuestTbl[CHAR_GUEST_MAX] = { ORB_TRIPLE_SHROOM, ORB_TRIPLE_SHROOM, ORB_MAGIC, ORB_EGG, ORB_MAGIC, ORB_CHAR_KOOPAKID, ORB_CHAR_BOWSER };

s32 OrbCharOrbGet(s32 player)
{
    s32 charNo = GWPlayer[player].character;
    s32 guest = CharGuestGet(charNo);
    s32 orb;

    if (Orb6On()) {
        return ORB_NONE; /* Mario Party 6 has no character orbs */
    }
    if (guest == CHAR_GUEST_BOWSER && CharGuestIsLancelot(charNo)) {
        orb = ORB_CHAR_LANCELOT;
    }
    else if (guest == CHAR_GUEST_DRYBONES && CharGuestIsPangoro(charNo)) {
        orb = ORB_CHAR_PANGORO; /* Kyle 2026-12-14: Circle Throw (Dry Bones keeps Magic) */
    }
    else if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        orb = orbGuestTbl[guest];
    }
    else if (charNo >= 0 && charNo < 8) {
        orb = orbCharTbl[charNo];
    }
    else {
        return ORB_NONE;
    }
    return (OrbDataGet(orb) != NULL) ? orb : ORB_NONE;
}

BOOL OrbCharOrbUsable(s32 player, s32 orb)
{
    if (OrbKindGet(orb) != ORB_KIND_CHAR) {
        return TRUE;
    }
    return OrbCharOrbGet(player) == orb;
}

/* ---- lists, prices, draws --------------------------------------------------------------------- */

static const ORBLISTROW *OrbListGet(void)
{
    if (Orb6On()) {
        /* MP6 mbCapListRead: capsuleListFileTbl[board] (MP6 boards 0-5 = w01-w06) */
        switch (GWBoardCustomGet()) {
            case GW_BOARD_CUSTOM_TREETOP:
                return orbList6W01;
            case GW_BOARD_CUSTOM_GADD:
                return orbList6W02;
            case GW_BOARD_CUSTOM_FAIRE:
                return orbList6W03;
            case GW_BOARD_CUSTOM_SNOWFLAKE:
                return orbList6W04;
            case GW_BOARD_CUSTOM_CASTAWAY:
                return orbList6W05;
            case GW_BOARD_CUSTOM_CLOCKWORK:
                return orbList6W06;
            default:
                return orbList6Mp4;
        }
    }
    switch (GWBoardCustomGet()) {
        case GW_BOARD_CUSTOM_GCANAL:
            return orbListW01;
        case GW_BOARD_CUSTOM_PAGODA:
            return orbListW02;
        case GW_BOARD_CUSTOM_PYRAMID:
            return orbListW03;
        case GW_BOARD_CUSTOM_NEON:
            return orbListW04;
        case GW_BOARD_CUSTOM_WINDMILL:
            return orbListW05;
        case GW_BOARD_CUSTOM_INFERNO:
            return orbListW06;
        default:
            return orbListMp4;
    }
}

/* the list row's orb as this player sees it (the character placeholder becomes their own orb) */
static s32 OrbRowOrb(s32 player, const ORBLISTROW *row)
{
    if (Orb6On()) {
        return Orb6Ported(row->orb) ? row->orb : ORB_NONE; /* v17z316: MP6 orbs come in as their scenes are ported */
    }
    if (row->orb == ORB_LIST_CHAR) {
        return OrbCharOrbGet(player);
    }
    if (!Orb6On() && (row->orb == ORB_LAKITU || row->orb == ORB_BANDIT) && !OrbBoardOrbUsable(row->orb)) {
        return ORB_NONE; /* Lakitu / Bandit only where the board plays them (MP7 star style) */
    }
    return row->orb;
}

static const ORBLISTROW *OrbRowFind(s32 player, s32 orb)
{
    const ORBLISTROW *row;

    for (row = OrbListGet(); row->orb != ORB_NONE; row++) {
        if (OrbRowOrb(player, row) == orb) {
            return row;
        }
    }
    return NULL;
}

/* MP7 GwSystem turn > max_turn / 2 */
static s32 OrbGameHalf(void)
{
    return (GWSystem.turn > GWSystem.max_turn / 2) ? 1 : 0;
}

static s32 OrbRankGet(s32 player)
{
    s32 rank = BoardPlayerRankCalc(player);

    if (rank < 0) {
        rank = 0;
    }
    if (rank > 3) {
        rank = 3;
    }
    return rank;
}

s32 OrbPriceGet(s32 player, s32 orb)
{
    const ORBLISTROW *row = OrbRowFind(player, orb);
    const ORBDATA *data = OrbDataGet(orb);
    s32 tier = OrbRankGet(player);

    if (Item5On()) {
        return (data != NULL) ? data->minPrice : 0; /* MP5 capsules in a shop: what using it costs */
    }
    if (Orb6On()) {
        /* MP6 mbCapBuyCostGet: by day every rank pays column 0; at night 1st pays column 1, 2nd column 0, 3rd/4th
           column 2 (off the MP6 boards there is no night: column 0) */
        if (!(GWBoardCustomIsMP6() && (GWMp6TimeGet() & 0x80))) {
            tier = 0;
        } else {
            tier = (tier == 0) ? 1 : (tier == 1) ? 0 : 2;
        }
    }
    if (tier > 2) {
        tier = 2;
    }
    if (row != NULL && row->price[tier] > 0) {
        return row->price[tier];
    }
    return (data != NULL) ? data->minPrice : 0; /* MBCapsuleShopPriceMinGet */
}

/* MP6 CapShopNextGet / mbCapMasuNextGet: copy the list rows that pass ('filterOfs' byte > 0, not skip1/skip2), halve
   the 'sumOfs' byte once for every copy of the orb the player holds, sum the 'sumOfs' bytes, shuffle with 256 random
   swaps, sort by the 'pickOfs' byte (smallest first), then walk the 'pickOfs' bytes down from rand * sum; nothing hit
   = the first row. The Orb Hut sums one column (Orb Space, first half) and picks by another (Orb Hut) as MP6 does. */
static s32 Orb6WeightedPick(s32 player, s32 skip1, s32 skip2, s32 filterOfs, s32 sumOfs, s32 pickOfs)
{
    ORBLISTROW rows[33];
    ORBLISTROW tmp;
    const ORBLISTROW *row;
    s8 *b;
    s32 n = 0;
    s32 sum = 0;
    s32 i;
    s32 j;
    s32 r;

    for (row = OrbListGet(); row->orb != ORB_NONE && n < 33; row++) {
        if (row->orb == skip1 || row->orb == skip2 || OrbRowOrb(player, row) == ORB_NONE || ((const s8 *)row)[filterOfs] <= 0) {
            continue;
        }
        rows[n] = *row;
        b = (s8 *)&rows[n];
        for (i = 0; i < ORB_HOLD_MAX; i++) {
            if (OrbGetSlot(player, i) == row->orb) {
                b[sumOfs] = b[sumOfs] / 2;
            }
        }
        sum += b[sumOfs];
        n++;
    }
    if (n < 2) {
        return (n == 1) ? rows[0].orb : ORB_NONE;
    }
    for (i = 0; i < 256; i++) {
        j = BoardRandMod(n);
        r = BoardRandMod(n);
        if (j != r) {
            tmp = rows[j];
            rows[j] = rows[r];
            rows[r] = tmp;
        }
    }
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (((s8 *)&rows[i])[pickOfs] > ((s8 *)&rows[j])[pickOfs]) {
                tmp = rows[i];
                rows[i] = rows[j];
                rows[j] = tmp;
            }
        }
    }
    r = (s32)(BoardRandFloat() * sum);
    for (i = 0; i < n; i++) {
        r -= ((s8 *)&rows[i])[pickOfs];
        if (r <= 0) {
            break;
        }
    }
    return (i < n) ? rows[i].orb : rows[0].orb;
}

/* CapsuleShopNextGet: one weighted pick that is neither 'skip1' nor 'skip2'; an orb the buyer holds
   counts half */
static s32 OrbHutPickSkip(s32 player, const s32 *skip, s32 skipNum);

static s32 OrbHutPick(s32 player, s32 skip1, s32 skip2)
{
    s32 skip[2];

    skip[0] = skip1;
    skip[1] = skip2;
    return OrbHutPickSkip(player, skip, 2);
}

/* v17z330: the same pick, skipping every orb in 'skip' (Item Style Shop draws five) */
static s32 OrbHutPickSkip(s32 player, const s32 *skip, s32 skipNum)
{
    const ORBLISTROW *row;
    s32 weight[64];
    s32 orbs[64];
    s32 total = 0;
    s32 n = 0;
    s32 half = OrbGameHalf();
    s32 orb;
    s32 w;
    s32 i;
    s32 r;

    if (Orb6On()) {
        s32 rank = OrbRankGet(player);
        /* merge 12-16: MP6 skips two orbs (its hut shows three); a five-orb Shop list takes the first two */
        return Orb6WeightedPick(player, (skipNum > 0) ? skip[0] : ORB_NONE, (skipNum > 1) ? skip[1] : ORB_NONE, 12 + rank, 4 + rank, 12 + rank);
    }
    for (row = OrbListGet(); row->orb != ORB_NONE && n < 64; row++) {
        orb = OrbRowOrb(player, row);
        if (orb == ORB_NONE) {
            continue;
        }
        for (i = 0; i < skipNum; i++) {
            if (skip[i] == orb) {
                break;
            }
        }
        if (i < skipNum) {
            continue;
        }
        w = row->hut[half];
        if (w <= 0) {
            continue;
        }
        for (i = 0; i < ORB_HOLD_MAX; i++) {
            if (OrbGetSlot(player, i) == orb) {
                w /= 2;
            }
        }
        orbs[n] = orb;
        weight[n] = w;
        total += w;
        n++;
    }
    if (n == 0) {
        return ORB_NONE;
    }
    if (total <= 0) {
        return orbs[BoardRandMod(n)];
    }
    r = BoardRandMod(total);
    for (i = 0; i < n; i++) {
        if (r < weight[i]) {
            return orbs[i];
        }
        r -= weight[i];
    }
    return orbs[n - 1];
}

s32 OrbHutStockGet(s32 player, s32 *out)
{
    s32 n = 0;
    s32 orb;

    if (Item5On()) {
        return Item5StockGet(player, out, ORB_HUT_STOCK);
    }
    orb = OrbHutPick(player, ORB_NONE, ORB_NONE);
    if (orb != ORB_NONE) {
        out[n++] = orb;
        orb = OrbHutPick(player, out[0], ORB_NONE);
        if (orb != ORB_NONE) {
            out[n++] = orb;
            orb = OrbHutPick(player, out[0], out[1]);
            if (orb != ORB_NONE) {
                out[n++] = orb;
            }
        }
    }
    return n;
}

/* v17z330 (Kyle, Item Style Shop with orbs): up to 'max' different orbs drawn like the hut's, cheapest first
   like Mario Party 4's shop list; returns how many */
s32 OrbShopStockGet(s32 player, s32 *out, s32 max)
{
    s32 n = 0;
    s32 orb;
    s32 i;
    s32 j;

    if (Item5On()) {
        n = Item5StockGet(player, out, max);
        max = 0; /* sorted below */
    }
    while (n < max) {
        orb = OrbHutPickSkip(player, out, n);
        if (orb == ORB_NONE) {
            break;
        }
        out[n++] = orb;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j > 0 && OrbPriceGet(player, out[j]) < OrbPriceGet(player, out[j - 1]); j--) {
            orb = out[j];
            out[j] = out[j - 1];
            out[j - 1] = orb;
        }
    }
    return n;
}

s32 OrbSpaceDraw(s32 player)
{
    const ORBLISTROW *row;
    s32 rank = OrbRankGet(player);
    s32 half = OrbGameHalf();
    s32 total = 0;
    s32 orb;
    s32 r;

    if (GWSystem.turn >= GWSystem.max_turn) {
        return ORB_NONE; /* no orbs on the last turn */
    }
    if (Item5On()) {
        return Item5ForPlayer(player);
    }
    if (Orb6On()) {
        /* MP6 mbCapMasuNextGet: column rank in the first half (turn <= max_turn / 2), 4 + rank after */
        s32 ofs = 4 + ((GWSystem.turn > GWSystem.max_turn / 2) ? 4 : 0) + rank;
        return Orb6WeightedPick(player, ORB_NONE, ORB_NONE, ofs, ofs, ofs);
    }
    for (row = OrbListGet(); row->orb != ORB_NONE; row++) {
        if (OrbRowOrb(player, row) != ORB_NONE && row->space[half][rank] > 0) {
            total += row->space[half][rank];
        }
    }
    if (total <= 0) {
        return ORB_NONE;
    }
    r = BoardRandMod(total);
    for (row = OrbListGet(); row->orb != ORB_NONE; row++) {
        orb = OrbRowOrb(player, row);
        if (orb == ORB_NONE || row->space[half][rank] <= 0) {
            continue;
        }
        if (r < row->space[half][rank]) {
            return orb;
        }
        r -= row->space[half][rank];
    }
    return ORB_NONE;
}

/* ---- inventory -------------------------------------------------------------------------------- */

s32 OrbAdd(s32 player, s32 orb)
{
    if (OrbDataGet(orb) == NULL) {
        return -1;
    }
    return BoardPlayerItemAdd(player, ORB_ITEM(orb));
}

s32 OrbGetSlot(s32 player, s32 slot)
{
    if (slot < 0 || slot >= ORB_HOLD_MAX) {
        return ORB_NONE;
    }
    return ORB_OF_ITEM(GWPlayer[player].items[slot]);
}

s32 OrbRemoveSlot(s32 player, s32 slot)
{
    s32 orb = OrbGetSlot(player, slot);

    if (orb == ORB_NONE) {
        return ORB_NONE;
    }
    BoardPlayerItemRemove(player, slot);
    return orb;
}

s32 OrbCount(s32 player)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(player, i) != ORB_NONE) {
            n++;
        }
    }
    return n;
}

s32 OrbFind(s32 player, s32 orb)
{
    s32 i;

    for (i = 0; i < ORB_HOLD_MAX; i++) {
        if (OrbGetSlot(player, i) == orb) {
            return i;
        }
    }
    return -1;
}

void OrbRemoveAll(s32 player)
{
    s32 i;

    for (i = ORB_HOLD_MAX - 1; i >= 0; i--) {
        if (OrbGetSlot(player, i) != ORB_NONE) {
            BoardPlayerItemRemove(player, i);
        }
    }
}

/* ---- thrown orbs (saved: GWOrbMasu) ----------------------------------------------------------- */

void OrbMasuReset(void)
{
    s32 i;

    for (i = 0; i < ORB_MASU_MAX; i++) {
        GWOrbMasuSpace(i) = 0;
        GWOrbMasuInfo(i) = 0;
    }
    for (i = 0; i < 4; i++) {
        GWOrbEffect(i) = 0;
    }
}

static s32 OrbMasuIndex(s32 space)
{
    s32 i;

    if (space <= 0 || space > 255) {
        return -1;
    }
    for (i = 0; i < ORB_MASU_MAX; i++) {
        if (GWOrbMasuSpace(i) == space) {
            return i;
        }
    }
    return -1;
}

s32 OrbMasuGet(s32 space)
{
    s32 i = OrbMasuIndex(space);

    return (i < 0) ? ORB_NONE : (GWOrbMasuInfo(i) & 0x3F);
}

s32 OrbMasuOwnerGet(s32 space)
{
    s32 i = OrbMasuIndex(space);
    s32 orb;

    if (i < 0) {
        return -1;
    }
    orb = GWOrbMasuInfo(i) & 0x3F;
    if (orb == ORB_KOOPA_KID) {
        return ORB_OWNER_KOOPA;
    }
    return GWOrbMasuInfo(i) >> 6;
}

BOOL OrbMasuSet(s32 space, s32 orb, s32 owner)
{
    s32 i = OrbMasuIndex(space);

    if (space <= 0 || space > 255 || OrbDataGet(orb) == NULL) {
        return FALSE;
    }
    if (i < 0) {
        for (i = 0; i < ORB_MASU_MAX; i++) {
            if (GWOrbMasuSpace(i) == 0) {
                break;
            }
        }
        if (i >= ORB_MASU_MAX) {
            return FALSE;
        }
    }
    GWOrbMasuSpace(i) = (u8)space;
    GWOrbMasuInfo(i) = (u8)((orb & 0x3F) | ((owner & 3) << 6));
    return TRUE;
}

void OrbMasuClear(s32 space)
{
    s32 i = OrbMasuIndex(space);

    if (i >= 0) {
        GWOrbMasuSpace(i) = 0;
        GWOrbMasuInfo(i) = 0;
    }
}

/* MP4 space types: 1 blue, 2 red */
BOOL OrbThrowTargetOk(s32 space)
{
    s32 type;

    if (Orb6On()) { /* MP6 mbCapThrowMasuCheck: a Blue or Red Space, empty or holding a Space orb (mbCapMasuDispTypeGet 0/1),
                       never one with a roadblock; the caller checks for players */
        type = BoardSpaceTypeGet(0, space);
        if (type != 1 && type != 2) {
            return FALSE;
        }
        return OrbMasuGet(space) == ORB_NONE || OrbKindGet(OrbMasuGet(space)) == ORB_KIND_SPACE;
    }
    if (OrbMasuGet(space) != ORB_NONE) {
        return TRUE; /* another orb's space (a Koopa Kid Space too) can be thrown over */
    }
    if (OrbSpaceIs(space)) {
        return FALSE; /* an Orb Space is a special space */
    }
    type = BoardSpaceTypeGet(0, space);
    return type == 1 || type == 2;
}

/* ---- lasting effects (saved: GWOrbEffect) ----------------------------------------------------- */

s32 OrbEffectGet(s32 player)
{
    return GWOrbEffect(player) >> 4;
}

s32 OrbEffectTurnsGet(s32 player)
{
    return GWOrbEffect(player) & 0xF;
}

void OrbEffectSet(s32 player, s32 effect, s32 turns)
{
    if (effect == ORB_EFFECT_NONE || turns <= 0) {
        GWOrbEffect(player) = 0;
        return;
    }
    GWOrbEffect(player) = (u8)(((effect & 0xF) << 4) | (turns & 0xF));
}

void OrbEffectTurnEnd(s32 player)
{
    s32 turns = OrbEffectTurnsGet(player);

    if (turns <= 1) {
        GWOrbEffect(player) = 0;
    }
    else {
        GWOrbEffect(player) = (u8)((GWOrbEffect(player) & 0xF0) | (turns - 1));
    }
}

/* ---- text ------------------------------------------------------------------------------------- */

/* The board font has no ASCII punctuation (charWETbl widths are 0 for 0x21-0x2F); MP7's messages use
   the same font codes as MP4's (read from messdata_eng.bin, and battle.c's duel text uses them):
   ' ' 0x10 (narrow space), '\'' 0x5C, '!' 0xC2, '?' 0xC3, ',' 0x82, '.' 0x85, '-' 0x3D, ':' 0x3B,
   '(' 0x5D, ')' 0x5E. Every other byte (letters, '\n', 0x0F choice marks) is copied as it is. */
void OrbTextCat(char *dst, s32 size, const char *src)
{
    s32 n = 0;
    u8 c;

    while (n < size - 1 && dst[n] != 0) {
        n++;
    }
    for (; *src != 0 && n < size - 1; src++) {
        c = (u8)*src;
        switch (c) {
            case ' ':
                c = 0x10;
                break;
            case '\'':
                c = 0x5C;
                break;
            case '!':
                c = 0xC2;
                break;
            case '?':
                c = 0xC3;
                break;
            case ',':
                c = 0x82;
                break;
            case '.':
                c = 0x85;
                break;
            case '-':
                c = 0x3D;
                break;
            case ':':
                c = 0x3B;
                break;
            case '(':
                c = 0x5D;
                break;
            case ')':
                c = 0x5E;
                break;
        }
        dst[n++] = (char)c;
    }
    dst[n] = 0;
}

void OrbTextNumCat(char *dst, s32 size, s32 value)
{
    char num[12];
    s32 i = 0;
    s32 j;
    char t;

    if (value < 0) {
        value = 0;
    }
    do {
        num[i++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0 && i < 11);
    num[i] = 0;
    for (j = 0; j < i / 2; j++) {
        t = num[j];
        num[j] = num[i - 1 - j];
        num[i - 1 - j] = t;
    }
    OrbTextCat(dst, size, num);
}

/* ---- Orb Hut keepers -------------------------------------------------------------------------- */

/* MP7 shopevent.c ShopMesGet: shopMesTbl picks one of six keepers' message sets (bank 0x1D, 10 lines
   each from 0x1D0002) by the board (GwSystem+8 & 0x1F); any other board falls back to the first set.
   The MP7 boards here use their own keeper; MP4's boards use MP7's fallback. */
s32 OrbHutKeeperGet(void)
{
    switch (GWBoardCustomGet()) {
        case GW_BOARD_CUSTOM_GCANAL:
            return 0;
        case GW_BOARD_CUSTOM_PAGODA:
            return 1;
        case GW_BOARD_CUSTOM_PYRAMID:
            return 2;
        case GW_BOARD_CUSTOM_NEON:
            return 3;
        case GW_BOARD_CUSTOM_WINDMILL:
            return 4;
        case GW_BOARD_CUSTOM_INFERNO:
            return 5;
        default:
            return 0;
    }
}

/* MP7's English lines word for word (messdata_eng.bin 0x1D0002-0x1D003D), MP7's line breaks;
   "%1" = an orb name, "%2" = the second orb name (OrbHutLineGet fills them in) */
static const char *orbHutLines[6][ORB_HUT_LINE_NUM] = {
    { /* 0x1D0002: Orbistro */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "Ooo......... Sorry, pal, but you're a\nfew coins short... Get a\njob and come back, eh?",
        "Yeah, yeah... Welcome to the\nOrbistro, where we sell\nnothin' but Orbs...",
        "Um.........yeah.........that one's sold out...\nTry again later... Or don't...\nWhatever.........",
        "You got the %1 Orb...",
        "Gee, some money... Wow...\nThanks.........and stuff.........\nCome back if ya want...",
        "Hey, ya can't carry any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got\nthe %2 Orb...",
        "Hey! You can't buy Orbs\non the last turn! Sheesh!\nWassamatta, you?!",
    },
    { /* 0x1D000C: House of Orbs */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "Hmm......... This will not do...\nYou need more coins...\nCome back again, please...",
        "Welcome to the House of Orbs!\nWhere we've been selling Orbs\nfor centuries!",
        "Hmm......... That one's out of stock...\nPlease come back again...",
        "You got the %1 Orb...",
        "Many thanks to you!\nPlease come back!",
        "Hmm.........you can't carry any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got a\n%2 Orb...",
        "Hmmm......... You can't buy Orbs on\nthe last turn... Please come back\nin the next game!",
    },
    { /* 0x1D0016: 1,001 Orbs */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "Dude! You need more coins\nto buy these Orbs!\nCome back with mo' dough, yo!",
        "Welcome to 1,001 Orbs!\nWe got so many Orbs, they're\nfallin' off the shelves!",
        "Dude, tough luck! We just sold\noutta that one, yo?\nSwing by again!",
        "You got the %1 Orb...",
        "Dude, sweet Orb!\nCome back anytime!",
        "Yo, you can't hold any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got the\n%2 Orb...",
        "Yo! Dude! You can't buy Orbs on\nthe last turn... I know, it's weak...\nCome back again, yo?",
    },
    { /* 0x1D0020: Orb-N-Go */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "Tsk... My dear! You need more\ncoins to buy an Orb...\nWhat a low-class brigand!!",
        "Welcome to Orb-N-Go...\nWe sell only the finest Orbs...\nNo cheap phonies here...",
        "Tsk... Oh, my good heavens...\nI fear we just sold out...\nYou'll have to try again...",
        "You got the %1 Orb...",
        "What a discerning eye\nyou have! Yes, yes...\nCome see us again!",
        "Tsk! You can't carry any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got the\n%2 Orb...",
        "Tsk! You can't buy Orbs on\nthe last turn... Perhaps you were\nborn in a barn? Hmmmm?",
    },
    { /* 0x1D002A: Sporbs */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "Yeeeah......... You're gonna need\nextra coins, m'kay?\nYeeeah.........just a little short.........",
        "Welcome to Sporbs.........\nIf you need Orbs, this is\nthe place, m'kay? Yeeeah.........",
        "Yeeeah.........we just ran out...\nI'm gonna need you to come\nback on Saturday.........m'kay?",
        "You got the %1 Orb...",
        "Yeeeah.........thanks for that...\nCome back again, m'kay?\nThat would be great.........",
        "Yeeeah, you can't hold any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got the\n%2 Orb...",
        "Yeeeah......... You can't buy Orbs\non the last turn... Come again,\nm'kay? That would be great.........",
    },
    { /* 0x1D0034: King Bowser's Wonderful World of Orbs */
        "Visit the Orb shop?\n\x0FYes  \x0FNo",
        "You need more coins!\nI c-can't go lower......... Mr... Bowser\nwould be SO ANGRY.........",
        "Welcome to King Bowser's\nWonderful World of Orbs!\nF-for all your Orb needs...",
        "S-sorry! That one's sold out...\nPeople can't resist our low,\nlow prices!",
        "You got the %1 Orb...",
        "We have many fine deals!\nCome back anytime!",
        "Say, you can't carry any more\nOrbs... Throw one away?\n\x0FYes  \x0FNo",
        "You threw away the\n%1 Orb and got the\n%2 Orb...",
        "You can't buy Orbs on\nthe last turn... Sorry! I'd like to\nhelp, I really would!",
    },
};

/* one hut line in board font codes, in a buffer that stays valid until the next call */
char *OrbHutLineGet(s32 line, s32 orb1, s32 orb2)
{
    static char text[2][256];
    static s32 which;
    const char *src;
    char *dst;
    char part[2];
    s32 keeper = OrbHutKeeperGet();

    which ^= 1;
    dst = text[which];
    dst[0] = 0;
    if (line < 0 || line >= ORB_HUT_LINE_NUM) {
        return dst;
    }
    part[1] = 0;
    for (src = orbHutLines[keeper][line]; *src != 0; src++) {
        if (src[0] == '%' && (src[1] == '1' || src[1] == '2')) {
            OrbTextCat(dst, sizeof(text[0]), OrbNameGet(src[1] == '1' ? orb1 : orb2));
            src++;
            continue;
        }
        part[0] = *src;
        OrbTextCat(dst, sizeof(text[0]), part);
    }
    return dst;
}

/* ---- computer players ------------------------------------------------------------------------- */

/* How much a CPU wants an orb, 0 = never. MP7's own CPU choice (MBCapsuleComChoice and its weight
   tables in capsule.c) is still to be read; until then: character orbs first, then the orbs that win
   Stars or coins, a Flutter only while a Star can be flown to. */
s32 OrbComValue(s32 player, s32 orb)
{
    if (Item5On()) {
        return Item5ComValue(player, orb);
    }
    switch (OrbKindGet(orb)) {
        case ORB_KIND_CHAR:
            return OrbCharOrbUsable(player, orb) ? 30 : 0;
        case ORB_KIND_SPACE:
            return (orb == ORB_PINK_BOO || orb == ORB_PIRANHA_PLANT) ? 20 : 12;
        case ORB_KIND_ROADBLOCK:
            return 10;
        case ORB_KIND_SELF:
            switch (orb) {
                case ORB_FLUTTER:
                    return GWBoardStarHiddenCheck() ? 0 : 28;
                case ORB_SUPER_SHROOM:
                    return 16;
                case ORB_MUSHROOM:
                    return 10;
                case ORB_SLOW_SHROOM:
                    return 12;
                case ORB_CANNON:
                    return 8;
                case ORB_METAL_MUSHROOM:
                    return 7;
                default:
                    return 5;
            }
        default:
            return 0;
    }
}

/* "Mushroom Orb" / the description, in board font codes, for MP4's own windows (item pick, shop).
   Each comes from a small ring of buffers, so a few can be on screen at once (item pick shows 3). */
char *OrbNameText(s32 orb)
{
    static char text[8][32];
    static s32 next;
    char *dst = text[next];

    next = (next + 1) & 7;
    dst[0] = 0;
    OrbTextCat(dst, sizeof(text[0]), OrbNameGet(orb));
    OrbTextCat(dst, sizeof(text[0]), Item5On() ? " Capsule" : " Orb");
    return dst;
}

char *OrbDescText(s32 orb)
{
    static char text[4][192];
    static s32 next;
    char *dst = text[next];

    next = (next + 1) & 3;
    dst[0] = 0;
    OrbTextCat(dst, sizeof(text[0]), OrbDescGet(orb));
    return dst;
}

/* ---- Orb Spaces and the MP7 boards' space types ------------------------------------------------
   MP7 main.dol: MBMasuWalkEndEvent's jump table runs MBMasuKoopaEvent (capsule 0x2A, the Bowser
   event) on type 4, and MBCapsuleMasuObjCreateAll stands an orb on every type 8 space (passing it
   gives an orb, MBMasuCapsuleEvent; hidden on the last turn). The converters (make_w7x.py) turned
   type 4 into MP4 Fortune Spaces (7) and type 8 into MP4 Bowser Spaces (3). Space numbers are kept
   by the converters, so the ids below are MP7's (checked by position against the current data:
   pagoda-w72-test5, pyramid-w75-test7, neon-heights-w74-test9, windmillville-w73-test6, and since
   2026-12-11 grand-canal-w71-test4 + inferno-w76-test6 against MP7 w01/w06).
   ORB_MP7_SPACE_FIX (Kyle 2026-12-11 confirmed): Bowser Spaces back on MP7's Bowser spots; the Orb
   Space spots are Orb Spaces with MP7 items and Mushroom Spaces with MP4 items. */
#define ORB_MP7_SPACE_FIX 1

typedef struct {
    s8 board; /* GW_BOARD_CUSTOM_* */
    u8 orb[ORB_SPACE_MAX]; /* MP7 type 8, 0 = none */
    u8 bowser[4]; /* MP7 type 4 */
} ORBBOARDSPACES;

static const ORBBOARDSPACES orbBoardSpaces[] = {
    { GW_BOARD_CUSTOM_PAGODA, { 10, 35, 53, 0 }, { 48, 0, 0, 0 } },
    { GW_BOARD_CUSTOM_PYRAMID, { 12, 28, 56, 76 }, { 33, 81, 0, 0 } },
    { GW_BOARD_CUSTOM_NEON, { 4, 11, 39, 58 }, { 61, 67, 0, 0 } },
    { GW_BOARD_CUSTOM_WINDMILL, { 4, 14, 50, 54 }, { 121, 138, 0, 0 } },
    /* checked 2026-12-11 by position against MP7 w01/w06 (same ids): Grand Canal and Inferno have no type 4 */
    { GW_BOARD_CUSTOM_GCANAL, { 2, 43, 54, 0 }, { 0, 0, 0, 0 } },
    { GW_BOARD_CUSTOM_INFERNO, { 10, 40, 0, 0 }, { 0, 0, 0, 0 } },
};


static const ORBBOARDSPACES *OrbBoardSpacesGet(void)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(orbBoardSpaces) / sizeof(orbBoardSpaces[0])); i++) {
        if (orbBoardSpaces[i].board == GWBoardCustomGet()) {
            return &orbBoardSpaces[i];
        }
    }
    return NULL;
}

/* MP4's own boards: the Mushroom Spaces turned into Orb Spaces at this board start (OrbBoardSpacesFix) */
static s16 orbMp4Space[ORB_SPACE_MAX];

/* v17z316: the Mario Party 6 boards (w01Dll Mp6BoardCreate) hand over their Orb Spaces, MP6 node type 8. MP6
   puts the Star on one of them (star.s mbMasuTypeSet 7): that one is no Orb Space while the Star is there. */
static s16 orbPortSpace[ORB_SPACE_MAX];
static s32 orbPortSpaceNum;

void OrbPortSpacesSet(const s16 *spaces, s32 num)
{
    s32 i;

    orbPortSpaceNum = (num > ORB_SPACE_MAX) ? ORB_SPACE_MAX : ((num < 0) ? 0 : num);
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        orbPortSpace[i] = (spaces != NULL && i < orbPortSpaceNum) ? spaces[i] : 0;
    }
}

s32 OrbSpaceGet(s32 i)
{
    const ORBBOARDSPACES *b = OrbBoardSpacesGet();

    if (i < 0 || i >= ORB_SPACE_MAX) {
        return 0;
    }
    if (b == NULL) {
        if (GWBoardCustomIsMP6() || GWBoardCustomIsPic()) { /* v17z402: MP3 boards' Item Spaces (OrbMp3SpacesFix) */
            return (orbPortSpace[i] > 0 && orbPortSpace[i] != BoardSpaceStarGetCurr()) ? orbPortSpace[i] : 0;
        }
        return GWBoardCustomIsPort() ? 0 : orbMp4Space[i];
    }
    return b->orb[i];
}

BOOL OrbSpaceIs(s32 space)
{
    s32 i;

    if (!OrbItemsOn() || space <= 0 || Item5On()) {
        return FALSE; /* MP5 capsules: no Orb Spaces (the Capsule Machine hands them out) */
    }
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        if (OrbSpaceGet(i) == space) {
            return TRUE;
        }
    }
    return FALSE;
}

/* ---- MP4's own boards: Orb Space and DK Space spots (Kyle 2026-12-11) ------------------------------
   MP4 boards have far more Mushroom Spaces (Toad's Midway Madness 18) than MP7 boards have Orb Spaces
   (3-4) and DK Spaces (2-5). Kyle's rule: a run of back-to-back Mushroom Spaces counts once (the middle
   one is the spot), spots within ORB_MP4_SHOP_GAP spaces of a shop (either way along the path) are
   dropped, and what is left is shared out MP7-style: Orb Space, DK Space, Orb Space, ... in board order.
   An Orb spot is an Orb Space while orbs are on; a DK spot is a DK Space under MP7 rules (battle.c
   Mp7DkSpace / space.c DrawSpaces ask OrbMp4DkSpaceIs). Orbs on + MP4 rules: DK spots are red; MP7 rules +
   MP4 items: Orb spots stay Mushroom Spaces (Kyle 2026-12-11). With
   orbs on or MP7 rules, every other Mushroom Space becomes blue or red (OrbBoardSpacesFix); with MP4
   items and MP4 rules the board is MP4's own. Toad's Midway Madness: 14 runs, 9 clear of the shop. */
#define ORB_MP4_SHOP_GAP 6
#define ORB_MP4_SPACES 256
#define ORB_MP4_DK_MAX 12

static s16 orbMp4Dk[ORB_MP4_DK_MAX];

static BOOL OrbSpaceReal(s32 s)
{
    return BoardSpaceTypeGet(0, s) != 0; /* type 0 = a path point, not a space */
}

/* fewest real spaces a player walks from a shop to each space (back = from each space to a shop) */
static void OrbMp4ShopDist(s16 *dist, s32 num, BOOL back)
{
    BoardSpace *a;
    s32 i;
    s32 j;
    s32 d;
    BOOL changed;

    for (i = 1; i <= num; i++) {
        dist[i] = (BoardSpaceFlagGet(0, i) & 0x80000) ? 0 : 0x7FFF; /* shop.c: a shop's space */
    }
    do {
        changed = FALSE;
        for (i = 1; i <= num; i++) {
            a = BoardSpaceGet(0, i);
            for (j = 0; a != NULL && j < a->link_cnt; j++) {
                s32 k = a->link[j];

                if (k <= 0 || k > num) {
                    continue;
                }
                if (!back && dist[i] != 0x7FFF) {
                    d = dist[i] + (OrbSpaceReal(k) ? 1 : 0);
                    if (d < dist[k]) {
                        dist[k] = d;
                        changed = TRUE;
                    }
                }
                if (back && dist[k] != 0x7FFF) {
                    d = dist[k] + (OrbSpaceReal(i) ? 1 : 0);
                    if (d < dist[i]) {
                        dist[i] = d;
                        changed = TRUE;
                    }
                }
            }
        }
    } while (changed);
}

static void OrbMp4SpotsPick(void)
{
    static s16 group[ORB_MP4_SPACES + 1];
    static s16 dist[ORB_MP4_SPACES + 1];
    static s16 distBack[ORB_MP4_SPACES + 1];
    s16 stack[32];
    s32 num = BoardSpaceCountGet(0);
    s32 i;
    s32 g;
    s32 nOrb = 0;
    s32 nDk = 0;
    s32 n = 0;

    for (i = 0; i < ORB_SPACE_MAX; i++) {
        orbMp4Space[i] = 0;
    }
    for (i = 0; i < ORB_MP4_DK_MAX; i++) {
        orbMp4Dk[i] = 0;
    }
    if (GWBoardCustomIsPort() || num <= 0 || num > ORB_MP4_SPACES) {
        return;
    }
    /* runs: Mushroom Spaces joined through path points only get the id of the run's first space */
    for (i = 0; i <= num; i++) {
        group[i] = 0;
    }
    for (i = 1; i <= num; i++) {
        s32 sp = 0;

        if (BoardSpaceTypeGet(0, i) != 4) {
            continue;
        }
        if (group[i] == 0) {
            group[i] = i;
        }
        stack[sp++] = i;
        while (sp > 0) {
            BoardSpace *a = BoardSpaceGet(0, stack[--sp]);
            s32 j;

            for (j = 0; a != NULL && j < a->link_cnt; j++) {
                s32 k = a->link[j];
                s32 t = BoardSpaceTypeGet(0, k);

                if (t == 0 && sp < 32) {
                    stack[sp++] = k; /* a path point: keep walking */
                } else if (t == 4 && group[k] != group[i]) {
                    s32 old = group[k];
                    s32 m;

                    for (m = 1; m <= num; m++) { /* merge k's run into i's */
                        if (old != 0 && group[m] == old) {
                            group[m] = group[i];
                        }
                    }
                    group[k] = group[i];
                }
            }
        }
    }
    OrbMp4ShopDist(dist, num, FALSE);
    OrbMp4ShopDist(distBack, num, TRUE);
    /* each run, in board order: its middle space, unless the run comes within the gap of a shop */
    for (g = 1; g <= num; g++) {
        s32 cnt = 0;
        s32 near = FALSE;
        s32 k;
        s32 mid = 0;

        if (BoardSpaceTypeGet(0, g) != 4 || group[g] != g) {
            continue;
        }
        for (k = 1; k <= num; k++) {
            if (group[k] == g) {
                cnt++;
                if (dist[k] <= ORB_MP4_SHOP_GAP || distBack[k] <= ORB_MP4_SHOP_GAP) {
                    near = TRUE;
                }
            }
        }
        if (near) {
            continue;
        }
        cnt /= 2; /* the middle one (of a pair, the second) */
        for (k = 1; k <= num && mid == 0; k++) {
            if (group[k] == g && cnt-- == 0) {
                mid = k;
            }
        }
        if (mid == 0) {
            mid = g;
        }
        if ((n++ & 1) == 0) {
            if (nOrb < ORB_SPACE_MAX) {
                orbMp4Space[nOrb++] = mid;
            }
        } else if (nDk < ORB_MP4_DK_MAX) {
            orbMp4Dk[nDk++] = mid;
        }
    }
    OSReport("orb: MP4 board spots: %d Orb, %d DK\n", nOrb, nDk);
}

/* battle.c Mp7DkSpace and space.c DrawSpaces: is this Mushroom Space an MP7 DK Space under MP7 rules?
   On the MP7 ports every Mushroom Space is (they store MP7's DK spots as Mushroom Spaces). */
BOOL OrbMp4DkSpaceIs(s32 space)
{
    s32 i;

    if (GWBoardCustomIsPort()) {
        for (i = 0; i < ORB_SPACE_MAX; i++) {
            if (OrbSpaceGet(i) == space) {
                return FALSE; /* an MP7 Orb Space spot that is a Mushroom Space with MP4 items: not a DK Space */
            }
        }
        return TRUE;
    }
    for (i = 0; i < ORB_MP4_DK_MAX; i++) {
        if (orbMp4Dk[i] == space) {
            return TRUE;
        }
    }
    return FALSE;
}

/* once per board start, after the board's spaces are read (ui.c's status update runs it each frame) */
/* Kyle 12-18: on Mario Party 3's boards, with orbs on (MP6/MP7 items), MP3's Item Spaces are the Orb Spaces, as MP4's
   Mushroom Spaces are on MP4's boards: the "?" orb stands over them, passing one hands out an orb, and like MP4's
   they are path points (no circle, not counted). MP5 capsules have none (the Capsule Machine). */
static void OrbMp3SpacesFix(void)
{
    s16 list[ORB_SPACE_MAX];
    s32 num = BoardSpaceCountGet(0);
    s32 n = 0;
    s32 s;
    s32 i;

    if (!OrbItemsOn() || Item5On()) {
        OrbPortSpacesSet(NULL, 0);
        return;
    }
    for (s = 1; s <= num && n < ORB_SPACE_MAX; s++) {
        if (BoardSpaceTypeGet(0, s) == 12) { /* mp3board.h MP3_MP4TYPE_ITEM */
            list[n++] = s;
        }
    }
    OrbPortSpacesSet((n > 0) ? list : NULL, n);
    for (i = 0; i < orbPortSpaceNum; i++) {
        if (orbPortSpace[i] > 0) {
            BoardSpaceTypeSet(0, orbPortSpace[i], 0);
        }
    }
    OSReport("orb: MP3 board, %d Item Spaces are Orb Spaces\n", orbPortSpaceNum);
}

void OrbBoardSpacesFix(void)
{
    const ORBBOARDSPACES *b;
    s32 i;

    if (orbSpacesFixed) {
        return;
    }
    orbSpacesFixed = 1;
    if (OrbItemsOn() || GWBoardCustomIsMP6()) {
        HuAudMp7OrbSndSet(); /* MP7's orb sounds (audio.c); v17z297: an MP6 board's own sounds too */
    } else if (Item3On()) {
        HuAudMp3BoardSndSet(); /* MP3's item sounds (audio.c) */
    } else if (Item1On()) {
        HuAudMp1BoardSndSet(); /* MP1's Mushroom Space block sounds (audio.c) */
    } else if (Item2On()) {
        HuAudMp2BoardSndSet(); /* MP2's item sounds (audio.c) */
        Item2BabyBowserCreate(); /* MP2's Baby Bowser on MP4 boards (item2bb.c) */
    }
    /* MP4's own boards: MP7-style Orb Space and DK Space spots picked out of the Mushroom Spaces */
    OrbMp4SpotsPick();
    if (GWBoardCustomIsPic()) { /* MP1 / MP2 picture boards too */
        OrbMp3SpacesFix();
    }
    if (!GWBoardCustomIsPort() && (OrbItemsOn() || GWRulesGet() == 7 || GWRulesGet() == 6)) {
        /* Kyle 2026-12-11: the Mushroom Spaces that are not a spot become plain spaces, so a run of three
           is one Orb or DK Space with plain spaces around it (about one in five red, like MP4's own mix) */
        s32 num = BoardSpaceCountGet(0);
        s32 s;
        s32 plain = 0;

        for (s = 1; s <= num; s++) {
            BOOL spot = OrbMp4DkSpaceIs(s);

            for (i = 0; i < ORB_SPACE_MAX; i++) {
                if (orbMp4Space[i] == s) {
                    spot = TRUE;
                }
            }
            if (BoardSpaceTypeGet(0, s) == 4 && !spot) {
                BoardSpaceTypeSet(0, s, ((plain++ % 5) == 4) ? 2 : 1);
            }
        }
    }
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        if (orbMp4Space[i] > 0 && OrbItemsOn()) {
            BoardSpaceTypeSet(0, orbMp4Space[i], 0); /* Kyle 2026-12-11: no space circle, not counted (a path point under the stand) */
        }
    }
    if (!GWBoardCustomIsPort() && OrbItemsOn() && GWRulesGet() != 7 && GWRulesGet() != 6) {
        /* Kyle 2026-12-11: orbs on but no DK Spaces (MP4 rules): the DK spots are red spaces. With DK
           Spaces on and orbs off, the Orb spots stay Mushroom Spaces. */
        for (i = 0; i < ORB_MP4_DK_MAX; i++) {
            if (orbMp4Dk[i] > 0) {
                BoardSpaceTypeSet(0, orbMp4Dk[i], 2);
            }
        }
    }
#if ORB_MP7_SPACE_FIX
    b = OrbBoardSpacesGet();
    if (b == NULL || BoardSpaceCountGet(0) <= 0) {
        return;
    }
    for (i = 0; i < ORB_SPACE_MAX; i++) {
        s32 t = (b->orb[i] != 0) ? BoardSpaceTypeGet(0, b->orb[i]) : 0;

        /* the converters made these Bowser Spaces (3); Grand Canal's are Blue (1) or Mushroom (4) */
        if (t == 3 || t == 1 || t == 4) {
            /* Kyle 2026-12-11 "fix it mushroom": with MP4 items an Orb Space spot is a Mushroom Space;
               with MP7 items it is an Orb Space: a path point (type 0) under the orb stand, passed but never counted */
            BoardSpaceTypeSet(0, b->orb[i], OrbItemsOn() ? 0 : 4); /* Kyle 2026-12-11: no circle, not counted */
        }
    }
    for (i = 0; i < 4; i++) {
        if (b->bowser[i] != 0 && BoardSpaceTypeGet(0, b->bowser[i]) == 7) {
            BoardSpaceTypeSet(0, b->bowser[i], 3);
        }
    }
#endif
}

/* ---- every other item giver -------------------------------------------------------------------
   player.c BoardPlayerItemAdd (above BoardPlayerTurnMoveExec, so Bowser Mode's offsets there do not
   move): with MP7 items, an MP4 item that the lottery, a Mushroom Space, an item minigame or an Item
   Bag hands out turns into an orb drawn like an Orb Space's (MBCapsuleNextGet); the Bowser Suit stays
   (Kyle 2026-12-11). Givers that name or show the item convert it first (OrbItemConvert, then
   OrbItemMesGet / OrbGotMesGet) so they name the orb they hand over (Kyle 12-11). */
s32 OrbItemConvert(s32 item)
{
    s32 orb;
    s32 player;

    if (Item3On()) {
        return Item3ItemConvert(item); /* MP3 items (Kyle 2026-12-16): item3.c */
    }
    if (Item2On()) {
        return Item2ItemConvert(item); /* MP2 items (Kyle 2026-12-16): item2.c */
    }
    if (!OrbItemsOn() || item < 0 || item >= 14 || item == 10) {
        return item;
    }
    player = GWSystem.player_curr;
    if (player < 0 || player >= 4) {
        player = 0;
    }
    orb = OrbSpaceDraw(player);
    if (Item5On() && (orb == ORB_NONE || orb == ITEM5_KOOPA)) {
        orb = ITEM5_KINOKO; /* a Bowser Capsule is never handed over (it goes off at once) */
    }
    if (orb == ORB_NONE || orb == ORB_KOOPA_KID) {
        orb = ORB_MUSHROOM;
    }
    return ORB_ITEM(orb);
}

/* item givers (Kyle 2026-12-11): the text a giver inserts for the item it hands over: the orb's name for an
   orb (OrbItemConvert ran first), else MP4's item name message */
u32 OrbItemMesGet(s32 item)
{
    if (ORB_ITEM_IS_ORB(item)) {
        return PPC_MES_PTR(OrbNameText(ORB_OF_ITEM(item)));
    }
    if (ITEM3_ITEM_IS(item)) {
        return PPC_MES_PTR(Item3NameText(ITEM3_OF_ITEM(item)));
    }
    if (ItemDxOn() && ITEMDX_NEW_IS(item)) {
        return ItemDxNameMes(item);
    }
    return MAKE_MESSID(8, item);
}

/* "You got the <name> Orb!" for givers whose own line names a fixed MP4 item (Mushroom Space) */
u32 OrbGotMesGet(s32 item)
{
    static char text[64];

    text[0] = 0;
    OrbTextCat(text, sizeof(text), "You got the \x1E\x05");
    OrbTextCat(text, sizeof(text), ITEM3_ITEM_IS(item) ? Item3NameText(ITEM3_OF_ITEM(item)) : OrbNameText(ORB_OF_ITEM(item)));
    OrbTextCat(text, sizeof(text), "\x1E\x08!\xFF"); /* v17z247: wait for A, like MP4's own line */
    return PPC_MES_PTR(text);
}
