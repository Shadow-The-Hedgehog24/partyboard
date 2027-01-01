#ifndef _BOARD_ORB_H
#define _BOARD_ORB_H
#include "version.h"

#include "dolphin.h"

/* Mario Party 7 orbs ("capsules" inside MP7) as the item system of a party (Kyle 2026-12-11).
 * Picked on settings page 2 (Items: MP4 / MP7, GWItemsGet() == GW_ITEMS_MP7). One system per game:
 * with MP7 items every item giver hands out orbs, except the Bowser Space's Bowser Suit, which stays.
 *
 * Orb ids are MP7's own (CapsuleData in MP7 main.dol, 0x80274488, 40 bytes each). In a player's
 * GWPlayer.items[3] an orb is stored as ORB_ITEM_BASE + id, so MP4 items (0-13, the Bowser Suit is 10)
 * and orbs can sit side by side and no MP4 item table is ever indexed with an orb.
 *
 * Saved with the game (GWSystem.unk_6A, see gamework_data.h): the orbs thrown on spaces (ORB_MASU_MAX
 * entries) and one effect byte per player. Everything is reset by BoardSaveInit. */

#define ORB_NONE -1

/* kind (CapsuleData +0x10): how the orb is used */
#define ORB_KIND_SELF 0 /* used on yourself (green) */
#define ORB_KIND_SPACE 1 /* thrown on a space: the thrower's character space (yellow) */
#define ORB_KIND_ROADBLOCK 2 /* thrown on a space: fires on rivals walking past (red) */
#define ORB_KIND_CHAR 3 /* character orb, only the owner's characters may use it */
#define ORB_KIND_SPECIAL 4 /* Koopa Kid orb */
#define ORB_KIND_PASSIVE 5 /* v17z316 MP6 kind 3: held only, a board event asks for it (Snack, Boo-away, Barrel) */

/* ids (MP7 numbers) */
#define ORB_MUSHROOM 0x00
#define ORB_SUPER_SHROOM 0x01
#define ORB_SLOW_SHROOM 0x02
#define ORB_METAL_MUSHROOM 0x03
#define ORB_FLUTTER 0x04
#define ORB_CANNON 0x05
#define ORB_SNACK 0x06
#define ORB_LAKITU 0x07 /* Neon Heights only */
#define ORB_HAMMER_BRO 0x0A
#define ORB_PIRANHA_PLANT 0x0B
#define ORB_SPEAR_GUY 0x0C
#define ORB_KAMEK 0x0D
#define ORB_TOADY 0x0E
#define ORB_MR_BLIZZARD 0x0F
#define ORB_BANDIT 0x10 /* Windmillville only */
#define ORB_PINK_BOO 0x11
#define ORB_SPINY 0x14
#define ORB_ZAP 0x15
#define ORB_TWEESTER 0x16
#define ORB_THWOMP 0x17
#define ORB_WARP_PIPE 0x18
#define ORB_BOBOMB 0x19
#define ORB_FIREBALL 0x1E /* Mario, Luigi */
#define ORB_FLOWER 0x1F /* Peach, Daisy */
#define ORB_EGG 0x20 /* Yoshi, Birdo */
#define ORB_VACUUM 0x21 /* Wario, Waluigi */
#define ORB_MAGIC 0x22 /* Boo, Dry Bones */
#define ORB_TRIPLE_SHROOM 0x23 /* Toad, Toadette */
/* 0x24-0x27: MP7's empty character slots, kept for the new character orbs of DK, Koopa Kid, Bowser
   and Lancelot (Kyle 2026-12-11: every character gets one; designs not picked yet) */
#define ORB_CHAR_DK 0x24
#define ORB_CHAR_KOOPAKID 0x25
#define ORB_CHAR_BOWSER 0x26
#define ORB_CHAR_LANCELOT 0x27
/* 0x1A: an MP7 empty slot, Pangoro's Circle Throw (Kyle 2026-12-14) */
#define ORB_CHAR_PANGORO 0x1A
#define ORB_KOOPA_KID 0x28 /* MP7 "MINI KOOPA": makes a Koopa Kid Space */
#define ORB_MAX 0x29

/* v17z316: Mario Party 6 orb ids (Items: MP6; one game's orbs per party, so they share the 0x40 + id item range) */
#define ORB6_MUSHROOM 0x00
#define ORB6_SUPER_SHROOM 0x01
#define ORB6_SLUGGISH_SHROOM 0x02
#define ORB6_METAL_MUSHROOM 0x03
#define ORB6_BULLET_BILL 0x04
#define ORB6_WARP_PIPE 0x05
#define ORB6_FLUTTER 0x06
#define ORB6_CURSED_MUSHROOM 0x07
#define ORB6_SPINY 0x0A
#define ORB6_GOOMBA 0x0B
#define ORB6_PIRANHA_PLANT 0x0C
#define ORB6_KLEPTO 0x0D
#define ORB6_TOADY 0x0F
#define ORB6_KAMEK 0x10
#define ORB6_MR_BLIZZARD 0x11
#define ORB6_PODOBOO 0x14
#define ORB6_ZAP 0x15
#define ORB6_TWEESTER 0x16
#define ORB6_THWOMP 0x17
#define ORB6_BOBOMB 0x18
#define ORB6_KOOPA_TROOPA 0x19
#define ORB6_SNACK 0x1E
#define ORB6_BOO_AWAY 0x1F
/* v17z316: the Boo-away test for board events (Treetop Mp6BooEvent): MP6 0x1F only under the MP6 items rule (MP7 0x1F is
   the Flower orb); -2 matches no slot otherwise */
#define ORB_BOO_AWAY (Orb6On() ? ORB6_BOO_AWAY : -2)
#define ORB6_BARREL 0x20

/* in an orb list the Fireball row stands for "the buyer's own character orb" (MP7 MBCapsuleSpecialReplace) */
#define ORB_LIST_CHAR ORB_FIREBALL

/* GWPlayer.items[] value of an orb */
#define ORB_ITEM_BASE 0x40
#define ORB_ITEM(orb) ((s8)(ORB_ITEM_BASE + (orb)))
#define ORB_ITEM_IS_ORB(item) ((item) >= ORB_ITEM_BASE && (item) < ORB_ITEM_BASE + ORB_MAX)
#define ORB_OF_ITEM(item) (ORB_ITEM_IS_ORB(item) ? (s32)(item) - ORB_ITEM_BASE : ORB_NONE)

#define ORB_HOLD_MAX 3 /* MP7 MBPlayerCapsuleMaxGet (5 only in MP7's team mode) */
#define ORB_THROW_RANGE 5 /* spaces ahead or behind (MBCapsuleValidFront/BackMasuNumGet) */
#define ORB_HUT_STOCK 3 /* orbs an Orb Hut shows (MBCapsuleShopListGet) */
#define ORB_SHOP_STOCK 5 /* v17z330: orbs a shop shows under Item Style Shop (Mario Party 4's five rows) */
#define ORB_HUT_MIN_COINS 5 /* coins needed to enter an Orb Hut */
#define ORB_CHAR_SPACE_COINS 5 /* owner landing on their own character space */

/* thrown orbs on the board: space id 1-255 (0 = free entry), orb id, owner 0-3 */
#define ORB_MASU_MAX 44
#define ORB_OWNER_KOOPA 4 /* Koopa Kid Spaces belong to nobody */

/* per player effect that lasts some turns (MP7 refuses a second orb while one is in effect) */
#define ORB_EFFECT_NONE 0
#define ORB_EFFECT_SNACK 1 /* 3 turns */
#define ORB_EFFECT_FIREBALL 2 /* 3 turns */
#define ORB_EFFECT_MAGIC 3 /* 2 turns */
#define ORB_EFFECT_TRIPLE 4 /* 3 turns */
#define ORB_EFFECT_CHAR_NEW 5 /* reserved for the new character orbs */
#define ORB_EFFECT_CURSE 6 /* Koopa Kid's cursed mushroom: next roll 1-5 */
#define ORB_EFFECT_BANANA 7 /* DK's Banana Bushel: a coin per space passed, 3 turns */
#define ORB_EFFECT_SWORD 8 /* Lancelot's Arondight: 10 coins from each rival passed, 2 turns */
#define ORB_EFFECT_THROW 9 /* Pangoro's Circle Throw: for 3 turns, every rival on a space he walks onto is thrown to a
                             random space (Kyle 2026-12-14) */
/* this move only (orbuse.c orbTurnFlag, not saved: the move ends before any minigame) */
#define ORB_TURN_METAL 1  /* Metal 'Shroom: rivals' roadblocks break on him */
#define ORB_TURN_FLOWER 2 /* Flower: the spaces ahead are flower spaces, roadblocks are ignored */
#define ORB_TURN_EGG 4    /* Egg: rivals' orbs on the way are eaten and become his */

typedef struct {
    s8 kind;
    s8 model; /* capsule.bin file of the orb's contents (-1 = none); the shell is file 0x22 + kind */
    u8 minPrice; /* CapsuleData +0x18 */
    u8 pad;
    char *name; /* "Mushroom", as the MP7 Orb Hut says it */
    char *desc; /* MP7's description, '\n' between lines */
} ORBDATA;
const ORBDATA *Item5OrbDataGet(s32 capsule); /* item5.c: MP5 capsules' rows (OrbDataGet in MP5 mode) */

SHARED_SYM extern const ORBDATA orbData[ORB_MAX];
SHARED_SYM extern const ORBDATA orbData6[ORB_MAX]; /* v17z316 Mario Party 6 */

/* the settings: TRUE when this party plays with MP7 orbs (never in Story Mode or the tutorial) */
BOOL OrbItemsOn(void);
/* v17z316: TRUE when the orbs are Mario Party 6's (Items: MP6); OrbItemsOn() is TRUE for MP6 and MP7 */
BOOL Orb6On(void);
/* v17z316 board/orbmp6.c: the Mario Party 6 orbs */
typedef void (*Orb6CoinAddFunc)(s32 player, s32 coins);
void Orb6CoinAddHookSet(Orb6CoinAddFunc func); /* MP6 boards: their coin counter (Mp6CoinAddDispExec), NULL at board end */
s32 Orb6BonusCoinGet(s32 player, s32 orb);
void Orb6CapsuleGet(s32 player, s32 orb); /* MP6 mbCapCapsuleGet: the orb spirals down into the player (orbmp6.c) */
void Orb6BonusCoinStart(s32 player, s32 orb, s32 high);
BOOL Orb6BonusCoinCheck(s32 player);
void Orb6BonusCoinGive(s32 player, s32 coins, BOOL wait, s32 high);
BOOL Orb6MasuExec(s32 lander, s32 owner, s32 orb); /* v17z316 MP6 mbev_CapCall: a rival's Space Orb */
s32 Orb6DataNum(s32 mp6Num); /* MP6 capsule/capsulechar data number -> data/orb6.bin */
typedef struct orb6_rt_hooks { /* MP6 boards' coin counter (w01Dll), NULL elsewhere */
    s32 (*coinAddDispExec)(s32 player, s32 coins, s32 dispF, s32 instantF);
    s32 (*coinDispCapsuleCreate)(Vec *pos, s32 coins);
    s32 (*coinDispKillCheck)(s32 id);
    s32 (*coinAddProcExec)(s32 player, s32 coins, s32 signHint, s32 instantF); /* mbCoinAddProcExec */
    s32 (*masuTypeGet)(s32 space); /* MP6 node type */
    s32 (*masuAttrFindLink)(s32 space, s32 attr); /* mbMasuAttrFindLink on the MP6 links */
    void (*coinEffCreate)(Vec *pos); /* mbCoinEffCreate (Goomba's coins) */
} ORB6RTHOOKS;
/* v17z316 MP6 Orb Huts (orbmp6.c, shopevent.s): the MP6 boards call these as MP6 calls mbev_Shop* */
typedef void (*Orb6ShopHook)(s16 model, s32 no);
void Orb6ShopInit(s32 dataNum); /* mbev_ShopInit: the huts on the type-9 junctions (dataNum 0: no model) */
void Orb6ShopExInit(s32 dataNum, Orb6ShopHook hook); /* mbev_ShopExInit */
void Orb6ShopEnableSet(BOOL enable); /* mbev_ShopEnableSet */
s32 Orb6ShopEntryGet(s32 no); /* hut no's junction, -1 */
void Orb6ShopBackMotCreate(s32 dataNum, s32 mot, s32 type, s32 link, char *hookName); /* mbev_ShopBackMotCreate */
void Orb6ShopBackCreate(s32 dataNum, s32 mot, s32 type, s32 link); /* mbev_ShopBackCreate */
BOOL Orb6ShopExec(s32 player, s32 space); /* shop.c: TRUE = MP6's Orb Hut ran */
void Orb6ShopKill(void);
s32 Orb6MasuTypeGet(s32 space); /* MP6 node type on an MP6 board, -1 elsewhere */
void Orb6RtHookSet(const ORB6RTHOOKS *hooks);
void OrbTurnFlagAdd(s32 player, s32 flag); /* ORB_TURN_*: this move only */
BOOL OrbTurnFlagCheck(s32 player, s32 flag);
void Orb6WalkWatch(void); /* every frame (OrbMasuDispUpdate): MP6 PlayerMove step start -> mbev_CapCallTrap */
s32 Orb6WalkExec(s32 player, s32 space, BOOL counts); /* the space a trap moved the walker to, or -1 */ /* arrival (OrbWalkExec): Zap shock, mbev_CapCall(.., b = 1) */
void Orb6MoveEnd(s32 player);
void Orb6WalkReset(void);
void Orb6BoardReset(void); /* v17z427: forget the last board's MP6 orb scenes and huts */
BOOL Orb6Ported(s32 orb); /* the MP6 scene is in (the rest stay out of MP6 huts and Orb Spaces) */
BOOL Orb6UseExec(s32 player, s32 orb);
BOOL Orb6KillerMoveExec(s32 player); /* orbuse.c OrbRollDone: MP6 Bullet Bill flight */
BOOL Orb6KillerLandStep(s32 player, s32 space); /* orbuse.c OrbWalkExec: TRUE = landing step, skip */
void OrbPortSpacesSet(const s16 *spaces, s32 num); /* v17z316: an MP6 board's Orb Spaces (w01Dll) */
void Orb6CapMasuExec(s32 player, s32 orb, s32 comSlot); /* MP6 mbCapMasuExec: the Orb Space (orbmp6.c) */

/* orb models: data/orb.bin, served through DATADIR_W10 while a party with orbs is on the board */
#define ORB_DATA_FILE "data/orb.bin"
#define ORB6_DATA_FILE "data/orb6.bin" /* v17z316: MP6 capsule.bin + icons (mp6-boards/orbs/make_orb6.py), same file numbers */
void OrbBoardDataOpen(void); /* board start (BoardCustomApply) */
void OrbBoardDataClose(void); /* party over */
s32 OrbDataNum(s32 file); /* DATA_MAKE_NUM in data/orb.bin, -1 for -1 */
/* status icons: one sprite file after capsule.bin's 103 files, one bank per orb id (0x00-0x28), each a
   rendered MP7 orb (shell with its contents) at MP4's item icon size (mp7-orbs/tools/make_orb.py) */
#define ORB_FILE_ICONS 0x67
#define ORB_FILE_STAND 0x26 /* the orb on its stand, on an Orb Space (MP7 MBCapsuleMasuObjCreate) */
/* files added after the icons by mp7-orbs/tools/make_orb.py (props and moves for the new character orbs) */
#define ORB_FILE_BANANA 0x68     /* DK's Banana Bushel: a bunch of bananas on each space ahead */
#define ORB_FILE_SWORD 0x69      /* Arondight, hooked to Lancelot's Sword_Point_R */
#define ORB_FILE_LN_FLY 0x6A     /* Lancelot: flight loop, his SH_SWD_JDUSH air dash (Kyle's pick #3) */
#define ORB_FILE_LN_WARPOUT 0x6B /* Lancelot: SH_SWD_B1_BOOSTWARP (Chaos Snap out) */
#define ORB_FILE_LN_WARPIN 0x6C  /* the same, reversed (Chaos Snap in) */
#define ORB_FILE_LN_COMBO 0x6D   /* Lancelot: SH_SWD_COMBO01-03 + COMBO03_END */
#define ORB_FILE_BW_FIRE 0x6E    /* hero Bowser: fire breath (his idle, lean + roar) */
#define ORB_FILE_LN_TAKEOFF 0x6F /* Lancelot: SH_SWD_B2_FALL02 landing reversed (Kyle's pick #8) */
#define ORB_FILE_LN_LAND 0x70    /* Lancelot: SH_SWD_B2_FALL02 frames 5-22 */
/* Pangoro's Circle Throw (orb-test15, pangoro/tools/ctmot.py from his own Pokemon X/Y moves) */
#define ORB_FILE_PG_GRAB 0x74    /* Physical attack 2's low reach, into his idle with the left arm hugging a rival (v17z279) */
#define ORB_FILE_PG_THROW 0x75   /* the hug into Physical attack 1's swing round (the release) */
#define ORB_FILE_PG_SPIN 0x1C4   /* v17z281: the hug over his walk legs, a loop (appended after Lancelot's 0x1C0-0x1C3) */

/* data */
const ORBDATA *OrbDataGet(s32 orb); /* NULL for an empty id */
s32 OrbKindGet(s32 orb);
char *OrbNameGet(s32 orb);
char *OrbDescGet(s32 orb);
s32 OrbModelFile(s32 orb); /* file of the orb's contents in data/orb.bin (= MP7 capsule.bin), -1 if none */
s32 OrbShellFile(s32 orb); /* file of the orb's coloured shell: 0x22 + kind (special orbs use the character shell) */

/* character orbs */
s32 OrbCharOrbGet(s32 player); /* the orb this player's character owns */
BOOL OrbCharOrbUsable(s32 player, s32 orb); /* FALSE for a character orb of another character */
BOOL OrbUseRefused(s32 player, s32 orb); /* MP7 0x1B002B / 2C / 2D, said; TRUE = not usable now */

/* lists, prices and draws (MP7 MBCapsuleShopPriceGet, CapsuleShopNextGet, MBCapsuleNextGet) */
s32 OrbPriceGet(s32 player, s32 orb); /* coins, by the player's rank */
s32 OrbHutStockGet(s32 player, s32 *out); /* fills up to ORB_HUT_STOCK orbs, returns how many */
BOOL OrbThrowStyleOn(void); /* v17z330: FALSE under Item Style Shop (space/roadblock orbs hit a picked rival) */
BOOL OrbRivalUseExec(s32 player, s32 orb);
s32 OrbShopStockGet(s32 player, s32 *out, s32 max); /* v17z330: up to max orbs for Item Style Shop, cheapest first */
s32 OrbSpaceDraw(s32 player); /* the free orb of an Orb Space, ORB_NONE on the last turn */

/* inventory (items[3]) */
s32 OrbAdd(s32 player, s32 orb); /* slot, -1 when full */
void OrbGiveFull(s32 player, s32 orb); /* full hands: "too many Orbs", throw one away (orbuse.c) */
u32 OrbItemMesGet(s32 item); /* item givers: orb name or MP4 item name message */
u32 OrbGotMesGet(s32 item); /* "You got the X Orb!" (item = an orb item) */
s32 OrbItemConvert(s32 item); /* MP4 item handed out -> its orb item (MP7 items on; the Bowser Suit stays) */
s32 OrbRemoveSlot(s32 player, s32 slot); /* the orb taken, ORB_NONE if the slot held none */
s32 OrbGetSlot(s32 player, s32 slot);
s32 OrbCount(s32 player); /* orbs only (a Bowser Suit is not counted) */
s32 OrbFind(s32 player, s32 orb); /* slot or -1 */
void OrbRemoveAll(s32 player); /* Mr. Blizzard */

/* thrown orbs */
void OrbMasuReset(void);
s32 OrbMasuGet(s32 space); /* orb on this space or ORB_NONE */
s32 OrbMasuOwnerGet(s32 space); /* 0-3, ORB_OWNER_KOOPA, or -1 */
BOOL OrbMasuSet(s32 space, s32 orb, s32 owner); /* FALSE when the list is full */
void OrbMasuClear(s32 space);
BOOL OrbThrowTargetOk(s32 space); /* Kyle 2026-12-11: red or blue spaces, or spaces already holding an orb */

/* per player lasting effect */
s32 OrbEffectGet(s32 player);
s32 OrbEffectTurnsGet(s32 player);
void OrbEffectSet(s32 player, s32 effect, s32 turns);
s32 OrbStatusEffGet(s32 player); /* MP7 MBPlayerStatusEffGet number for the status box icon (orbuse.c), 0 none */
/* MP7 masu.c MasuDraw: spaces holding a thrown orb (Kyle 2026-12-12). From MP7 bmasu.bin by
   mp7-orbs/tools/make_masu_rows.py; 16 rows of 64 x 64: MP7's 13 (Mario Luigi Peach Yoshi Wario Daisy
   Waluigi Toad Boo Toadette Birdo Dry Bones, 12 = Koopa Kid's Bowser crest) + 13 DK, 14 Bowser, 15 Lancelot */
#define ORB_FILE_MASU_SPACE 0x71 /* RGB5A3 64 x 1024: a Space orb's space, drawn whole (bmasu 1) */
#define ORB_FILE_MASU_CREST 0x72 /* I8 64 x 1024: the owner's crest added on a roadblock's space (bmasu 2) */
#define ORB_FILE_MASU_TRAP 0x73  /* I8 64 x 64: the glow rising off a roadblock's space (bmasu 9) */
#define ORB_MASU_ROW_SHADOW 19 /* Shadow (Kyle 2026-12-13): his emblem on black, orb-test12 */
#define ORB_MASU_ROW_PANGORO 20 /* Pangoro (Kyle 2026-12-13): his emblem, orb.bin with a picture there (else Dry Bones's row) */
#define ORB_MASU_ROWS 16 /* rows per column; v17z261: orb-test11 adds a 2nd column (128 x 1024), rows 16-18 =
                            the playable Koopa Kid's own spaces (red, blue, purple) */
void OrbMasuUvGet(s32 row, float *u0, float *uw, float *v0, float *vh);
s32 OrbMasuImageGet(s32 space, s32 *row); /* space.c DrawSpaces: 0 normal, 1 owner's space, 2 roadblock */
void OrbMasuSpaceTexSet(void);
void OrbMasuCrestDraw(s32 row, Mtx mtx, Vec *pos); /* right after the space's quad, same matrix */
void OrbMasuTrapDraw(Vec *playerPos); /* after all spaces: MP7 MasuTrapEffDraw */
#define ORB_FILE_STATUS_EFF 0x7C /* MP7 board.bin 0x47: status box effect icons (orb_metal_maps.py) */
#define ORB_FILE_LN_KAMAE1 0x1C0 /* Kyle 12-13: Lancelot's strikes = SH_SWD_B1_KAMAE01-03 (warp-in from above + stance), */
#define ORB_FILE_LN_KAMAE2 0x1C1 /* one per strike from a shuffled bag (all three before any repeats); appended after */
#define ORB_FILE_LN_KAMAE3 0x1C2 /* the capsulechar files 0x80-0x1BF (orb-test17.bin, mklnfly3.py) */
#define ORB_FILE_LN_SWDIDLE 0x1C3 /* Kyle 12-13: his own sword-stance idle (SH_SWD_IDLE as is) while Arondight lasts */
#define ORB_FILE_LN_ATK1 0x1C5 /* Kyle 12-13: SH_SWD_B1_ATK0N after KAMAE0N (same N), with his Chaos Snap out */
#define ORB_FILE_LN_ATK2 0x1C6 /* (BOOSTWARP from where the slash ends) appended from motion frame 51; */
#define ORB_FILE_LN_ATK3 0x1C7 /* 0x1C4 is Pangoro's spin step (mklnfly3.py) */
void OrbEffectTurnEnd(s32 player); /* counts a turn down, clears at 0 */

/* text in the board font (orb.c OrbTextCat: ASCII punctuation becomes the font's own codes) */
void OrbTextCat(char *dst, s32 size, const char *src);
void OrbTextNumCat(char *dst, s32 size, s32 value);
char *OrbNameText(s32 orb); /* "Mushroom Orb" */
char *OrbDescText(s32 orb);

/* Orb Hut: MP7's keeper (by board) and their lines (MP7 bank 0x1D, word for word) */
#define ORB_HUT_LINE_ASK 0 /* Yes / No */
#define ORB_HUT_LINE_NO_COINS 1
#define ORB_HUT_LINE_WELCOME 2
#define ORB_HUT_LINE_SOLD_OUT 3
#define ORB_HUT_LINE_GOT 4 /* %1 */
#define ORB_HUT_LINE_THANKS 5
#define ORB_HUT_LINE_FULL 6 /* Yes / No */
#define ORB_HUT_LINE_SWAPPED 7 /* %1 thrown, %2 got */
#define ORB_HUT_LINE_LAST_TURN 8
#define ORB_HUT_LINE_NUM 9
s32 OrbHutKeeperGet(void);
char *OrbHutLineGet(s32 line, s32 orb1, s32 orb2);

/* computer players */
s32 OrbComValue(s32 player, s32 orb); /* how much a CPU wants this orb, 0 = never */

/* using orbs (orbuse.c) */
BOOL OrbUseDone(s32 orb); /* its MP7 effect is ported */
BOOL OrbUseExec(s32 player, s32 orb); /* the orb left the inventory; FALSE = put back, not used */
s32 OrbUseDiceNum(s32 item); /* Dice Blocks for a used orb item (roll.c), 0 = MP4 decides */
BOOL OrbUseDiceSlow(s32 item); /* Slow 'Shroom */
/* board orbs (Lakitu, Bandit): step 0 = ask, else the board's part; see orbmp7.c Orb7Jugem/Orb7Bandit */
typedef s32 (*OrbBoardOrbFunc)(s32 player, s32 orb, s32 step, s16 mdl);
SHARED_SYM extern OrbBoardOrbFunc orbBoardOrbHook;
void OrbBoardOrbHookSet(OrbBoardOrbFunc func); /* force_active: called by w01Dll */
BOOL OrbBoardOrbUsable(s32 orb); /* Lakitu / Bandit: this board plays it */
s32 OrbComUseGet(s32 player); /* orb item a CPU uses at the Dice Block, -1 = none */
s32 OrbEffectDiceNum(s32 player); /* Dice Blocks from a lasting orb (Triple 'Shroom), 0 = none (roll.c) */
BOOL OrbSnackHas(s32 player); /* v17z316: MP6 bag orb or MP7 effect */
BOOL OrbSnackUse(s32 player); /* Pyramid Park Chain Chomp: TRUE = the Snack was eaten instead (w01Dll) */

/* Orb Spaces: MP7 type 8 spots on the ported MP7 boards; on MP4's own boards, MP7-style spots picked
   out of the Mushroom Spaces (orb.c OrbMp4SpotsPick, Kyle 2026-12-11) */
#define ORB_SPACE_MAX 24
s32 OrbSpaceGet(s32 i); /* space id of this board's Orb Space i, 0 = none */
BOOL OrbSpaceIs(s32 space); /* with MP7 items on */
BOOL OrbMp4DkSpaceIs(s32 space); /* Mushroom Space that is a DK Space under MP7 rules (all of them on MP7 ports) */
void OrbBoardSpacesFix(void); /* MP7 Bowser / Orb Space spots back to MP7's (once per board start) */

/* the board side (orbuse.c) */
BOOL OrbThrowExec(s32 player, s32 orb);
BOOL OrbLandExec(s32 player, s32 space); /* TRUE = replaces the space's own event */
void BoardLandPreHookSet(BOOL (*func)(s32 player, s32 space)); /* MP5 boards: their own landing first, TRUE = done */
void OrbWalkExec(s32 player, s32 space); /* each step: roadblocks, Orb Spaces */
void OrbMasuDispUpdate(void); /* once a frame while the board runs */
void OrbMasuDispReset(void);

/* Koopa Kid Spaces */
void OrbStandTake(s32 space); /* the orb on this Orb Space's stand was taken (shrinks, comes back) */
s32 OrbKoopaKidSpacePick(void); /* a free red or blue space, -1 if none */
BOOL OrbKoopaKidSpacePlace(void);
s32 OrbRollMaxGet(s32 player); /* roll.c: highest face (cursed mushroom), 0 = normal */
void OrbRollDone(s32 player);

#endif
