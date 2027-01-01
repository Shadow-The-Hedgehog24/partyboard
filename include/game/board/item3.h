#ifndef _BOARD_ITEM3_H
#define _BOARD_ITEM3_H
#include "version.h"

#include "dolphin.h"

/* Mario Party 3 items as the item system of a party (Kyle 2026-12-16: "Items: Mario Party 3" on the settings
 * page, GWItemsGet() == GW_ITEMS_MP3). One item system per game, like the MP7 orbs (orb.h): with MP3 items every
 * item giver hands out MP3 items, and the shops are Toad's Trading Post and Baby Bowser's Joint.
 *
 * Everything here is ported from the Mario Party 3 decomp (github mariopartyrd/marioparty3), mostly the fully
 * decompiled Waluigi's Island overlay (src/overlays/w06) and shared_board (src/overlays/ovl_80_shared_board), and
 * the numbers are read from the MP3 (USA) ROM (mp3-port/items/README.md).
 *
 * In a player's GWPlayer.items[3] an MP3 item is ITEM3_ITEM_BASE + its MP3 id, so MP4 items (0-13) and MP7/MP6 orbs
 * (0x40+) never meet an MP3 table. Per player MP3 state (Poison Mushroom, Reverse Mushroom, Bowser Suit) lives in
 * the spare GWPlayer.unk_2E[0] byte, so it is saved with the game. */

#ifndef GW_ITEMS_MP3
#define GW_ITEMS_MP3 3
#endif
/* the Chilly Waters thread's MP3 boards (GW_BOARD_CUSTOM 13-18) */
#ifndef GWBoardCustomIsMP3
#define GWBoardCustomIsMP3() ((GWBoardCustomGet() >= 13 && GWBoardCustomGet() <= 18) || GWBoardCustomGet() == 33) /* 33: the MP3 tutorial board */
#endif

/* MP3 item ids (decomp enum ITEMS) */
#define ITEM3_NONE -1
#define ITEM3_MUSHROOM 0
#define ITEM3_SKELETON_KEY 1
#define ITEM3_POISON_MUSHROOM 2
#define ITEM3_REVERSE_MUSHROOM 3
#define ITEM3_CELLULAR_SHOPPER 4
#define ITEM3_WARP_BLOCK 5
#define ITEM3_PLUNDER_CHEST 6
#define ITEM3_BOWSER_PHONE 7
#define ITEM3_DUELING_GLOVE 8
#define ITEM3_LUCKY_LAMP 9
#define ITEM3_GOLDEN_MUSHROOM 10
#define ITEM3_BOO_BELL 11
#define ITEM3_BOO_REPELLENT 12
#define ITEM3_BOWSER_SUIT 13
#define ITEM3_MAGIC_LAMP 14
#define ITEM3_KOOPA_KARD 15
#define ITEM3_BARTER_BOX 16
#define ITEM3_LUCKY_CHARM 17
#define ITEM3_WACKY_WATCH 18
#define ITEM3_MAX 19
#define ITEM3_ITEM_BAG 19 /* only in a shop list (shop 0x13 = Toad's bag, 0x14 = Baby Bowser's bag) */

/* GWPlayer.items[] value of an MP3 item */
#define ITEM3_ITEM_BASE 0x20
#define ITEM3_ITEM(id) ((s8)(ITEM3_ITEM_BASE + (id)))
/* MP2 items (item2.h, 0x34..0x3D) count as MP3-range items with MP3 id 20 + MP2 id: the places that handle MP3
   items (icons, names, descriptions, roll.c) handle them too, and item3.c hands their questions to item2.c */
#define ITEM3_ITEM_IS(item) (((item) >= ITEM3_ITEM_BASE && (item) < ITEM3_ITEM_BASE + ITEM3_MAX) || ((item) >= 0x34 && (item) < 0x3E))
#define ITEM3_IS_MP2(id) ((id) >= 20 && (id) < 30)
#define ITEM3_ICON_BANK(item) ((item) >= 0x34 ? (s32)(item) - 0x34 : (s32)(item) - ITEM3_ITEM_BASE)
#define ITEM3_OF_ITEM(item) (ITEM3_ITEM_IS(item) ? (s32)(item) - ITEM3_ITEM_BASE : ITEM3_NONE)

/* shops (MP3 SHOP_TOAD / SHOP_BABY_BOWSER) */
#define ITEM3_SHOP_TOAD 0
#define ITEM3_SHOP_BABY_BOWSER 1

/* GWPlayer.unk_2E[0]: MP3 per player state */
#define ITEM3_STAT_POISON 0x01  /* MP3 dice mode 3: next roll 1-3 (Poison Mushroom) */
#define ITEM3_STAT_REVERSE 0x02 /* MP3 rev & 0x80: next move goes backwards (Reverse Mushroom) */
#define ITEM3_STAT_SUIT 0x04    /* MP3 itemTurn: Bowser Suit on for this move */
#define Item3StatGet(player) ((u8)GWPlayer[(player)].unk_2E[0])
#define Item3StatSet(player, bits) (GWPlayer[(player)].unk_2E[0] |= (u8)(bits))
#define Item3StatClear(player, bits) (GWPlayer[(player)].unk_2E[0] &= (u8)~(bits))

/* MP3 text glyphs in MP4's window font (0x0E n, window.c spcFontTbl) */
#define M3G_A "\x0E\x03"
#define M3G_B "\x0E\x04"
#define M3G_CU "\x0E\x05"
#define M3G_CR "\x0E\x05"
#define M3G_CL "\x0E\x06"
#define M3G_CD "\x0E\x06"
#define M3G_Z "\x0E\x07"
#define M3G_STICK "\x0E\x0F"
#define M3G_START "\x0E\x0D"
#define M3G_R "\x0E\x08"
#define M3G_COIN "\x0E\x14"
#define M3G_STAR "\x0E\x13"
/* a shop price ("<coin>x 5" in MP3): MP4's coin glyph number is not known yet, so the word until it is */
#ifndef M3G_COIN_PRICE
#define M3G_COIN_PRICE "x"
#endif

/* data/mp3item.bin, served through DATADIR_W10 while a party with MP3 items is on the board (the orbs' folder:
 * the two item systems never run together). Files (mp3-port/items/tools/make_mp3item.py): */
#define ITEM3_DATA_FILE "data/mp3item.bin"
#define ITEM3_FILE_ICONS 0    /* status/shop icons: bank = MP3 item id, 19 Toad's bag, 20 Baby Bowser's bag (24x24) */
#define ITEM3_FILE_CURSOR 1   /* the item hand cursor: bank = MP4 character (MP3 D_80101040 hands) */
#define ITEM3_FILE_PORTRAIT 2 /* window portraits, one file each from here (80x80, MP3's 40x40 faces at 2x):
                                 file 2 + (portrait - ITEM3_PORTRAIT_FIRST), bank 0 */
#define ITEM3_FILE_GATE 30   /* MP3 gates: 3 files per design (frame, door 0, door 1), item3gate.c */
#define ITEM3_ICON_BAG_TOAD 19
#define ITEM3_ICON_BAG_BOWSER 20
/* window.c winPortraitTbl has 19 MP4 portraits; 19.. come from data/mp3item.bin. MP3 portrait numbers
   (main D_800A25D0) in the comments. */
#define ITEM3_PORTRAIT_FIRST 19
#define ITEM3_PORTRAIT_BABY_BOWSER 19 /* MP3 5 */
#define ITEM3_PORTRAIT_TOAD 20        /* MP3 3 */
#define ITEM3_PORTRAIT_BOWSER 21      /* MP3 4: Bowser Phone */
#define ITEM3_PORTRAIT_KOOPA 22       /* MP3 2: Koopa Bank */
#define ITEM3_PORTRAIT_STAR 23        /* MP3 0x16: Millennium Star (same-number dice bonus) */
#define ITEM3_PORTRAIT_GENIE 24       /* MP3 0x3C: Lucky Lamp genie */
#define ITEM3_PORTRAIT_GATE 25        /* MP3 0x38: Skeleton Key gates */
#define ITEM3_PORTRAIT_BOO 26         /* MP3 7 */
#define ITEM3_PORTRAIT_ITEM(id) (27 + (id)) /* MP3 0x23..0x36 (D_80101148): item pictures beside descriptions */
#define ITEM3_PORTRAIT_LAST ITEM3_PORTRAIT_ITEM(ITEM3_MAX)

/* MP3 sound effects (MP3 numbers in the comment). Until MP3's sound bank is converted (make_mp3item.py step),
   these are the nearest MP4 sounds; ITEM3_SND_BANK switches them to the MP3 bank. */
#ifndef ITEM3_SND_BANK
/* MP3's own sounds (Kyle 2026-12-16: exactly like MP3): MP7X entry 300 holds them keyed by the raw MP3 id
   (audio.c HuAudMp3BoardSndSet); Item3SePlay falls back to the MP4 sound given (or silence, -1) if the bank
   is not in this build's mpgcsnd.msm. */
s32 Item3SePlay(s32 mp3Id, s32 mp4Id);
#define ITEM3_SE_GOT 0x19, 0x360        /* an item is yours */
#define ITEM3_SE_BAG 0x15A, 0x360       /* an item jumps out of the bag */
#define ITEM3_SE_HOST_IN 0x114, 0x330   /* shop host appears */
#define ITEM3_SE_HOST_OUT 0x115, 0x330  /* shop host leaves */
#define ITEM3_SE_TOAD_HI 0x298, 0x32D
#define ITEM3_SE_TOAD_SORRY 0x29A, 0x32D
#define ITEM3_SE_BOWSER_HI 0x2A0, 0x32D
#define ITEM3_SE_GATE 0x148, 0x32D      /* MP3 328 (w06 D_8011B780): a gate swings open */
#define ITEM3_SE_USE 0x145, -1          /* MP3 item hooks 6/7/8/0x11/0x15: the item is used */
#define ITEM3_SE_PHONE 0x147, -1        /* Cellular Shopper / Bowser Phone rings */
#define ITEM3_SE_BOWSER_CALL 0x29F, -1  /* Bowser answers the phone */
#define ITEM3_SE_BOWSER_LAUGH 0x29C, -1 /* Bowser heads off */
#define ITEM3_SE_GENIE_IN 0x127, -1     /* a lamp's genie appears */
#define ITEM3_SE_GENIE_GO 0x128, -1     /* the genie flies off */
#define ITEM3_SE_STAR_GO 0x129, -1      /* Lucky Lamp: the Star moves / Wacky Watch: turns fall */
#define ITEM3_SE_STAR_SET 0x12C, -1     /* Lucky Lamp: the Star lands */
#define ITEM3_SE_CHEST 0x142, -1        /* Plunder Chest / Barter Box opens */
#define ITEM3_SE_CHEST2 0x149, -1
#define ITEM3_SE_BARTER_GO 0x150, -1
#define ITEM3_SE_BARTER_SWAP 0x151, -1
#define ITEM3_SE_BARTER_BACK 0x152, -1
#define ITEM3_SE_BARTER_END 0x15B, -1
#define ITEM3_SE_WATCH_TICK 0x14D, -1
#define ITEM3_SE_WATCH_SPIN 0x14E, -1
#define ITEM3_SE_WATCH_RING 0x14F, -1
#define ITEM3_SE_BOO_LAUGH 0x257, -1    /* Boo appears / comes back */
#define ITEM3_SE_BOO_COINS 0x134, -1    /* Boo swoops for coins */
#define ITEM3_SE_BOO_STAR 0x133, -1     /* Boo swoops for a Star */
#endif

/* ---- item3.c ---- */
BOOL Item3On(void);              /* this party plays with MP3 items (never Story Mode or the tutorial) */
void Item3BoardDataOpen(void);   /* board start, after OrbBoardDataOpen (board/main.c) */
void Item3BoardDataClose(void);  /* party over */
s32 Item3DataNum(s32 file);
BOOL Item3FileHas(s32 file);
s32 Item3FileCount(void);
s32 Item3WinPortrait(u32 mes); /* MP3 window portrait for an Item3MesGet text (-1: none) */

const char *Item3NameGet(s32 id);          /* "Mushroom" */
char *Item3NameText(s32 id);               /* the name in MP4's board font */
char *Item3DescText(s32 id);               /* the MP3 description (Item Bag: id 19) */
u32 Item3MesGet(s32 mp3Mes);               /* an MP3 message (id dir << 8 | index) as an MP4 text pointer */
u32 Item3InsGet(s32 mp3Mes);               /* the same, without its page feed, for an insert */
void Item3WatchUsedSet(void);
s32 Item3PriceGet(s32 id);                 /* MP3 price (-1: never sold) */
s32 Item3TurnTierGet(void);                /* MP3 BoardGetTurnTier(-1) */
s32 Item3RankGet(s32 player);              /* MP3 BoardPlayerRankCalc */
BOOL Item3Sellable(s32 id);                /* Kyle 12-16: keys/Koopa Kards only where the board has gates/bank */
s32 Item3FindEmpty(s32 player);            /* MBItemFindEmpty: first free slot or -1 */
s32 Item3Count(s32 player, s32 id);
s32 Item3BagDraw(s32 shop, s32 player);    /* one Item Bag pick (shop tables D_8011C7D8/7F0/854) */
s32 Item3RareDraw(void);                   /* D_80101E70: Skeleton Key 72, Magic Lamp 80, Koopa Kard 85, ... */
s32 Item3ItemConvert(s32 item);            /* player.c BoardPlayerItemAdd: an MP4 item handed out becomes an MP3 one */

/* roll.c */
s32 Item3UseDiceNum(s32 itemUsed);         /* Mushroom 2, Golden Mushroom 3, else 0 */
s32 Item3RollMaxGet(s32 player);           /* Poison Mushroom: 3, else 0 */
void Item3RollStart(s32 player);           /* the roll begins: a poison is spent */
s32 Item3SameRollCoins(s32 numDice, s32 value); /* MP3 doubles/triples prize (0: not MP3) */
u32 Item3SameRollMes(s32 numDice, s32 value);

/* ---- item3use.c ---- */
BOOL Item3Chance100(s32 pct);              /* MP3 MBRandCheck100 */
BOOL Item3SelectExec(s32 player, s32 *used); /* the item menu (MP3 MBItemSel), TRUE when an item was used */
/* an MP3 board's own scene for an item (Chilly Waters thread): TRUE when it ran it */
#define ITEM3_HOOK_BOWSER 0     /* Bowser Phone: Bowser visits 'target' (Mp3BowserEventExec) */
#define ITEM3_HOOK_LUCKY_LAMP 1 /* Lucky Lamp: the Star moves */
#define ITEM3_HOOK_MAGIC_LAMP 2 /* Magic Lamp: the genie flies 'player' to the Star */
typedef BOOL (*Item3BoardHook)(s32 kind, s32 player, s32 target);
void Item3BoardHookSet(Item3BoardHook hook); /* NULL at board end */
BOOL Item3UseExec(s32 player, s32 slot);   /* use the item in a slot (MBItemFunctions) */
BOOL Item3ReverseIs(s32 player);           /* player.c: this move goes backwards */
void Item3ReverseMoveExec(s32 player);     /* player.c: the reversed move (replaces BoardPlayerTurnMoveExec) */

/* ---- item3gate.c (Kyle 12-16: MP4 boards' Mini Mushroom pipes are Skeleton Key gates) ---- */
void Item3GateBoardInit(void); /* shop.c BoardShopInit: MP3 gates on MP4 pipe spaces */
void Item3GateBoardKill(void); /* shop.c BoardShopKill */
BOOL Item3GateOpenIs(s32 space);
BOOL Item3GateWalkExec(s32 player, s32 space); /* space.c BoardSpaceWalkExec */
void Item3GateMoveStart(s32 player);       /* player.c BoardPlayerTurnExec, before the move */
void Item3GateMoveEnd(void);               /* ...after it */
BOOL Item3GateKeyAsk(s32 player);          /* MP3 boards' own gates: TRUE when the key opened it */

/* ---- item3shop.c ---- */
void Item3ShopExec(s32 player, s32 shop, BOOL phone); /* MP3 shop event (w06 func_8010C9EC) */
void Item3ShopHostSet(s32 shop, s16 mdlId); /* an MP3 board's host model (hidden until the shop opens) */
s32 Item3ShopHostPick(void);               /* Toad 66 %, else Baby Bowser */
void Item3ShopInBuildingExec(s32 player, s32 portrait); /* shop.c: MP4's building, MP3's shop inside */
s32 Item3ShopForMp4Shop(s32 player);       /* which host an MP4 board's shop has under MP3 items */
/* Kyle 12-18: MP3 boards' shop spaces under every item rule but MP1's (no items): MP3's stand and host,
   the picked rule's items or orbs (shop.c BoardShopMp3Buy) */
BOOL Item1On(void);
#define Item3ShopOpen() (!Item1On())
BOOL BoardShopMp3Full(s32 player);          /* shop.c: no room for one more of this rule's items */
BOOL BoardShopMp3Buy(s32 player, s32 portrait); /* shop.c: the list + the buy; FALSE = backed out */

/* ---- item3boo.c ---- */
s32 Item3BooStealExec(s32 player, BOOL bell); /* MP3 Boo: steal coins or a Star (MB1Ev_TeresaSteal) */

/* ---- item3com.c ---- */
s32 Item3ComUseSlot(s32 player);           /* CPU: the slot to use before the roll, -1 none */
s32 Item3ComShopPick(s32 player, const s8 *list, s32 count); /* CPU shop choice (MB1_ComShopItemChoice) */
s32 Item3ComTargetPick(s32 player, s32 id); /* CPU: whom to use a targeting item on */
SHARED_SYM extern s32 (*item3ComUseHook)(s32 player);            /* board's own CPU use rules: slot, -1 none, -2 default */
SHARED_SYM extern s32 (*item3ComTargetHook)(s32 player, s32 id); /* board's own CPU target, -1 default */
SHARED_SYM extern s32 (*item3ComShopTreeHook)(s32 player, s32 kind); /* board's shop trees: 0 enter 1 key 2 second look */

/* the Chilly Waters thread's names for the same calls */
#define Mp3ShopExec(player, host) Item3ShopExec((player), (host), FALSE)
#define Mp3ShopHostSet(host, mdlId) Item3ShopHostSet((host), (mdlId))
#define Mp3BooStealExec(player) Item3BooStealExec((player), FALSE)
#define Mp3GateKeyAsk(player) Item3GateKeyAsk(player)

#endif
