#ifndef _BOARD_ITEM2_H
#define _BOARD_ITEM2_H

#include "dolphin.h"

/* Mario Party 1 and Mario Party 2 items as the item system of a party (Kyle 2026-12-16: "Items: Mario Party" and
 * "Items: Mario Party 2" on the settings page, GWItemsGet() == GW_ITEMS_MP1 / GW_ITEMS_MP2). Same frame as the
 * MP3 items (item3.h), whose code also carries these: one item system per game.
 *
 * Mario Party 1 had no items a player could hold (Kyle 12-16 11:03Z picked "No items, MP1 Mushroom roulette"):
 * nobody holds an item, the shops stay shut, and a Mushroom Space shows MP1's spinning block (Mushroom: hit the
 * Dice Block again for another turn; Poisonous Mushroom: lose your next turn).
 *
 * Mario Party 2: ONE item at a time (MP2 GwPlayer item byte), Koopa's Item Shop with MP2's stock by turn and rank,
 * the MP2 items and lines, read from the MP2 (USA) ROM and the decomp (github mariopartyrd/marioparty2), see
 * mp2-port/items/README.md. In GWPlayer.items[] an MP2 item is ITEM2_ITEM_BASE + its MP2 id (0x34..0x3D), which
 * item3.h counts as an MP3-range item with MP3 id 20 + MP2 id, so every place that already handles MP3 items
 * (status icons, names, descriptions, the item window, roll.c) handles MP2 items too. */

#ifndef GW_ITEMS_MP1
#define GW_ITEMS_MP1 1
#endif
#ifndef GW_ITEMS_MP2
#define GW_ITEMS_MP2 2
#endif

/* MP2 item ids (decomp D_800CC010 order) */
#define ITEM2_NONE -1
#define ITEM2_MUSHROOM 0
#define ITEM2_SKELETON_KEY 1
#define ITEM2_PLUNDER_CHEST 2
#define ITEM2_BOWSER_BOMB 3
#define ITEM2_DUELING_GLOVE 4
#define ITEM2_WARP_BLOCK 5
#define ITEM2_GOLDEN_MUSHROOM 6
#define ITEM2_BOO_BELL 7
#define ITEM2_BOWSER_SUIT 8
#define ITEM2_MAGIC_LAMP 9
#define ITEM2_MAX 10

/* GWPlayer.items[] value of an MP2 item (the MP3 code sees MP3 id ITEM2_MP3_ID + MP2 id) */
#define ITEM2_ITEM_BASE 0x34
#define ITEM2_MP3_ID 20
#define ITEM2_ITEM(id) ((s8)(ITEM2_ITEM_BASE + (id)))
#define ITEM2_ITEM_IS(item) ((item) >= ITEM2_ITEM_BASE && (item) < ITEM2_ITEM_BASE + ITEM2_MAX)
#define ITEM2_OF_ITEM(item) (ITEM2_ITEM_IS(item) ? (s32)(item) - ITEM2_ITEM_BASE : ITEM2_NONE)

/* GWPlayer.unk_2E[0] (the MP3 status byte: MP3 items never run in the same party) */
#define ITEM1_STAT_SICK 0x10 /* MP1: Poisonous Mushroom, the next turn is lost */

/* data/mp2item.bin through DATADIR_W10 (as data/mp3item.bin for MP3 items, make_mp2item.py). The file layout
 * follows mp3item.bin so window.c's faces and item3gate.c's gates read the same file numbers:
 *   0 icons (bank = MP2 id, 32x32: MP2's own 30x30 pictures, ROM dir 0x0A files 0x144-0x151)
 *   1 MP1's Mushroom Space block (7 banks, 32x32, MP1 ROM dir 0x0A file 0x0A: mushroom, turning, poison, edge)
 *   2.. window faces, file 2 + portrait - 19 (MP2 dir 0 faces, 40x40 at 2x)
 *   30..47 Skeleton Key gates (Mario Party 3's, as in mp3item.bin) */
#define ITEM2_DATA_FILE "data/mp2item.bin"
#define ITEM2_FILE_ICONS 0
#define ITEM2_FILE_BLOCK 1
#define ITEM2_PORTRAIT_KOOPA 19  /* MP2 dir 0 0x5D: the Item Shop's Koopa */
#define ITEM2_PORTRAIT_BOO 20    /* 0x62 */
#define ITEM2_PORTRAIT_GATE 21   /* 0x6B: the Skeleton Key at a Keyed Gate */
#define ITEM2_PORTRAIT_ITEM(id) (22 + (id)) /* the item pictures beside the shop's descriptions */
#define ITEM2_PORTRAIT_BOWSER 32      /* 0x5F (Bowser Bomb) */
#define ITEM2_PORTRAIT_BABY_BOWSER 33 /* 0x60 */

/* MP2 sounds: MP4's nearest until MP2's bank is converted (MP2 numbers in the comments) */
/* MP2's own sounds: MP7X entry 301 (audio.c HuAudMp2BoardSndSet, tools mp2-port/items/tools/mk_mp2snd.py), keyed by
   the raw MP2 id; Item2SePlay(mp2, mp4 fallback or -1) */
s32 Item2SePlay(s32 mp2Id, s32 mp4Id);
#define ITEM2_SE_SHOP_HOST 0xE6, -1     /* func_80109B30: the shopkeeper comes out */
#define ITEM2_SE_ITEM_GET 0x19, 0x360   /* an item is handed over */
#define ITEM2_SE_ITEM_USE 0x375, -1     /* func_8010CFCC: the item pops up over the user */
#define ITEM2_SE_PLUNDER 0x36B, -1      /* func_8010DE58: the Plunder Chest opens */
#define ITEM2_SE_WARP 0x32E, -1         /* main func_8004CF94: Warp Block */
#define ITEM2_SE_GENIE 0x366, -1        /* func_8010C6DC: the Magic Lamp's genie */
#define ITEM2_SE_SUIT 0x36C, -1         /* func_8010E3D0: Bowser Suit puff */
#define ITEM2_SE_BOO 0xEB, 0x64         /* func_8010BA48: Boo comes */
#define ITEM2_SE_BOO_MASH 0x376, -1     /* func_8010AB7C: the victim is warned */
#define ITEM2_SE_BOO_GRAB 0x377, -1     /* func_8010A27C: Boo takes */
#define ITEM2_SE_BOO_AWAY 0xE4, 0x64    /* func_8010A27C: Boo flies off */
#define ITEM2_SE_GATE 0x399, 0x32D      /* func_80106FE0: the Keyed Gate opens */
#define ITEM2_SE_GATE_SHUT 0x39A, -1    /* func_80106FE0: the gate closes */
#define ITEM2_SE_BUY ITEM2_SE_ITEM_GET
#define ITEM2_SE_BABY_BOWSER 0x120, -1 /* func_80108E0C (Western Land): Baby Bowser's laugh */
#define ITEM2_SE_HIT 0x30C   /* MP1 block hit */
/* MP1 (MP7X entry 302, mp1snd.bin, raw MP1 PlaySound ids from the block module 3F5B0) */
#define ITEM1_SE_APPEAR 0x6A, 0x34A       /* func_80040D9C: the block comes out */
#define ITEM1_SE_SPIN 0x2D, -1            /* loops while the block turns */
#define ITEM1_SE_HIT_MUSHROOM 0x7B, 0x30C /* func_80040780: hit on face kind 3 (Mushroom) */
#define ITEM1_SE_HIT_POISON 0x7C, 0x30C   /* face kind 4 (Poison Mushroom) */
#define ITEM1_SE_GOOD 0xFF, -1            /* func_800413B0, Mushroom block: face value 4 (Mushroom) */
#define ITEM1_SE_BAD 0x100, -1            /* face value 3 (Poisonous Mushroom); also the "still sick" text */

/* ---- item2.c ---- */
BOOL Item1On(void);                 /* "Items: Mario Party" (never Story Mode or the tutorial) */
BOOL Item2On(void);                 /* "Items: Mario Party 2" */
s32 BoardItemSlotMax(void);         /* items a player may hold: 3, MP2 1, MP1 0 (player.c, board RELs) */
BOOL BoardItemFull(s32 player);     /* the board RELs' "== 3" checks */
void Item2BoardDataOpen(void);
void Item2BoardDataClose(void);
BOOL Item2FileHas(s32 file);
const char *Item2NameGet(s32 id);
char *Item2DescText(s32 id);        /* the Item Shop's description (MP2 0x1FA..) */
u32 Item2MesGet(s32 mp2Mes);
s32 Item2WinPortrait(s32 portrait); /* -1 without data/mp2item.bin */
s32 Item2PriceGet(s32 id);
s32 Item2UseDiceNum(s32 id);        /* Mushroom 2, Golden Mushroom 3 */
s32 Item2ItemConvert(s32 item);     /* an MP4 item handed out (BoardPlayerItemAdd) as an MP2 one; -1 under MP1 */
s32 Item2StockGet(s32 player, s8 *list); /* the Item Shop's list for this player now (MP2 phase x rank) */

/* MP1 (player.c BoardPlayerTurnExec, mushroom.c) */
BOOL Item1TurnSkipExec(s32 player); /* turn start: still sick, the turn is lost (TRUE) */
BOOL Item1AgainTake(s32 player);    /* after the move: a Mushroom was hit, take another turn */
void Item1MushroomExec(s32 player); /* the Mushroom Space under MP1 items and on MP1 boards */
BOOL Item1SpaceOn(void);            /* Item1On() || GWBoardCustomIsMP1() */

/* ---- item2use.c ---- */
BOOL Item2SelectExec(s32 player, s32 *used); /* ui.c ItemUseProc (as Item3SelectExec) */
void Item2BooMdlAppear(s32 player);
void Item2BooMdlGoTo(s32 target);
void Item2BooMdlGrab(s32 target);
void Item2BooMdlLeave(void);
s32 Item2BooExec(s32 player, BOOL bell);
s32 Item2BooMashAll(s32 player, s32 *out);  /* Horror Land Big Boo: all others mash; out = coins each loses */     /* MP2's Boo: steal coins (mash) or a Star */
s32 Item2ComUseGet(s32 player);              /* com.c: the item a CPU uses before rolling, -1 none */

/* ---- Dueling Glove (item2use.c + board/battle.c) ---- */
s32 Mp7GloveDuelRow(void);                              /* battle.c: a duel row, -1 none */
BOOL Mp7GloveDuelExists(void);                          /* battle.c: any ported duel row */
void Mp7GloveDuelStart(s32 player, s32 rival, s32 idx); /* battle.c: leaves the board */
s32 Mp7GloveResumeTake(void);                           /* battle.c: main.c, the user's turn goes on */
void Item2GloveDuelResult(s32 player, s32 rival, s32 winner); /* item2use.c: the pot, winner -1 = draw */

/* ---- item2bb.c: MP2's Baby Bowser on MP4 boards + the Bowser Bomb ---- */
BOOL Item2BabyBowserOn(void);
void Item2BabyBowserCreate(void);           /* orb.c OrbBoardSpacesFix */
void Item2BabyBowserStarMoved(void);        /* bowser_mode_board.c, after a Star Shuffle */
void Item2BabyBowserReset(void);            /* Item2BoardDataOpen */
void Item2BabyBowserWalkExec(s32 player, s32 space); /* space.c BoardSpaceWalkExec */
s32 Item2BombDice(s16 bowser);              /* three MP4 Dice Blocks (1-10) over a model, the total */
void Item2BombTurnEnd(s32 player);          /* main.c: end of each turn */

/* ---- item2shop.c ---- */
void Item2ShopInBuildingExec(s32 player, s32 portrait);
void Item2ShopFaceExec(s32 player, s32 portrait); /* MP2's shop with another host's face (MP3 boards) */

#endif
