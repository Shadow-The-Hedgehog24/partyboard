#ifndef _BOARD_ITEMDX_H
#define _BOARD_ITEMDX_H

#include "dolphin.h"
#include "game/window.h"

/* Mario Party 4 Deluxe items (the 2024 hack by WolfGC64, GMPDX2) as the item system of a party (Kyle 2026-12-16:
 * "Items: Mario Party 4 Deluxe" on the settings page, GWItemsGet() == GW_ITEMS_MP4DX). Items only: Deluxe's board
 * changes (three hidden blocks, Koopa pays, last-5 duels, faster walking, CPU routes) stay out.
 *
 * Every number and rule here is read from Deluxe's main.dol (a GeckoLoader build of MP4 v1.01: 260 insert-asm hooks,
 * decoded in /mnt/project-files/mp4dx-port/b3-*.md, the hook number of each rule is in the comments) and its data
 * tables at 0x80071C42..0x800721BE (items-part1.md). The pictures, models and texts are Deluxe's own, read at build
 * time from Kyle's Deluxe disc into data/mp4dxitem.bin (mp4dx-port/tools/make_mp4dxitem.py).
 *
 * Item ids are Deluxe's: 0-13 are MP4's own (Deluxe changes some of them), 14-38 are new. In GWPlayer.items[] an
 * id 0-31 is stored as itself (MP4 never used 14-31) and 32-38 as 0x69-0x6F, past the MP7/MP6 orbs (0x40-0x68) and
 * the MP3/MP2 items (0x20-0x3D), so no other item system ever reads a Deluxe item as one of its own. */

#ifndef GW_ITEMS_MP4DX
#define GW_ITEMS_MP4DX 8
#endif

/* Deluxe item ids */
#define ITEMDX_NONE -1
#define ITEMDX_MINI 0
#define ITEMDX_MEGA 1
#define ITEMDX_MINI_SUPER 2
#define ITEMDX_MEGA_SUPER 3
#define ITEMDX_HAMMER 4
#define ITEMDX_PIPE 5
#define ITEMDX_SWAP 6
#define ITEMDX_SPARK 7
#define ITEMDX_LIGHT 8
#define ITEMDX_WHISTLE 9
#define ITEMDX_SUIT 10
#define ITEMDX_BOOBALL 11
#define ITEMDX_LAMP 12
#define ITEMDX_BAG 13
#define ITEMDX_BOWSER_PHONE 14
#define ITEMDX_MUSHROOM 15
#define ITEMDX_GOLDEN_MUSHROOM 16
#define ITEMDX_BLOCK_CARD 17
#define ITEMDX_CELL_SHOPPER 18
#define ITEMDX_BARTER_BOX 19
#define ITEMDX_SUPER_PIPE 20
#define ITEMDX_CHANCE_CHARM 21
#define ITEMDX_WACKY_WATCH 22
#define ITEMDX_PLUNDER_CHEST 23
#define ITEMDX_GADDBRUSH 24
#define ITEMDX_KEY 25
#define ITEMDX_WARP_BLOCK 26
#define ITEMDX_FLY_GUY 27
#define ITEMDX_PLUS_BLOCK 28
#define ITEMDX_MINUS_BLOCK 29
#define ITEMDX_SPEED_BLOCK 30
#define ITEMDX_SLOW_BLOCK 31
#define ITEMDX_POISON 32
#define ITEMDX_POISON_BUNCH 33
#define ITEMDX_DOUBLE_DIP 34
#define ITEMDX_REVERSE 35
#define ITEMDX_MYSTERY 36
#define ITEMDX_SWORDS 37
#define ITEMDX_DOUBLE_STAR 38
#define ITEMDX_MAX 39
#define ITEMDX_MP4_MAX 14

/* GWPlayer.items[] value <-> Deluxe id */
#define ITEMDX_HIGH_BASE 0x69
#define ITEMDX_ITEM(id) ((s8)((id) < 32 ? (id) : ITEMDX_HIGH_BASE + (id) - 32))
#define ITEMDX_NEW_IS(item) (((item) >= ITEMDX_MP4_MAX && (item) < 32) || ((item) >= ITEMDX_HIGH_BASE && (item) < ITEMDX_HIGH_BASE + 7))
#define ITEMDX_OF_ITEM(item) \
    (((item) >= 0 && (item) < 32) ? (s32)(item) : ((item) >= ITEMDX_HIGH_BASE && (item) < ITEMDX_HIGH_BASE + 7) ? (s32)(item) - ITEMDX_HIGH_BASE + 32 : ITEMDX_NONE)

/* Per player state, Deluxe GWSystem+0x6A + player * 9 (0x8018FD62), here the orb table GWSystem.unk_6A[0x00..0x23]
   (free while orbs are off; cleared with it at a new game). Offsets as Deluxe (#084, #159-#161). */
#define ITEMDX_ST_DICE 0    /* extra dice: Mega/Super Mini/Super Mega/Mushroom/Golden/Plus add here */
#define ITEMDX_ST_KEY 1     /* a Skeleton Key was used this turn (#183/#184) */
#define ITEMDX_ST_PLUS 2    /* Plus Block: +1 coin per pip (#161) */
#define ITEMDX_ST_MINUS 3   /* Minus Block: -2 coins per pip (#161) */
#define ITEMDX_ST_SPEED 4   /* Speed Block: roll 9-10 (2 = used on oneself) (#160) */
#define ITEMDX_ST_SLOW 5    /* Slow Block: the roll picked, 1-5 (#160) */
#define ITEMDX_ST_POISON 6  /* Poison Mushroom: roll 1-3 (#160) */
#define ITEMDX_ST_REVERSE 7 /* Reverse Mushroom: walk backwards (2 = used on oneself) (#158) */
#define ITEMDX_ST_DIP 8     /* Double Dip: items still to use this turn (#084) */
#define ITEMDX_ST_SIZE 9
#define ItemDxSt(player, k) (GWSystem.unk_6A[(player) * ITEMDX_ST_SIZE + (k)])
/* more Deluxe state, after the four players' blocks (unk_6A[0x24..]) */
#define ITEMDX_ST_EXTRA 0x24
#define ItemDxTarget() (GWSystem.unk_6A[ITEMDX_ST_EXTRA + 0])      /* DX 0x80071C3B: Super Warp Pipe / Plunder Chest target */
#define ItemDxPlunderCom() (GWSystem.unk_6A[ITEMDX_ST_EXTRA + 1])  /* DX 0x80071CA1: a CPU picked the Plunder Chest (#085 -> #253) */
#define ItemDxWarpSpaceHi() (GWSystem.unk_6A[ITEMDX_ST_EXTRA + 2]) /* DX 0x80071C40: Warp Block target space */
#define ItemDxWarpSpaceLo() (GWSystem.unk_6A[ITEMDX_ST_EXTRA + 3])
#define ItemDxDoubleStar() (GWSystem.unk_6A[ITEMDX_ST_EXTRA + 4])  /* DX 0x80072136: the next Star given is doubled */

/* data/mp4dxitem.bin through DATADIR_W10 (as data/mp3item.bin), mp4dx-port/tools/make_mp4dxitem.py */
#define ITEMDX_DATA_FILE "data/mp4dxitem.bin"
#define ITEMDX_FILE_MODEL(id) ((id) - ITEMDX_MP4_MAX)     /* 0..24: the 3D item models (Deluxe board.bin 0xA4 + 2n, 36-38 0xE0/E2/E4) */
#define ITEMDX_FILE_PANEL(id) (25 + (id) - ITEMDX_MP4_MAX) /* 25..49: the item-status cards (board.bin the file before each model) */
#define ITEMDX_FILE_DICE 50                               /* 50..57: the status Dice Blocks (board.bin 0xD4-0xDB, #159) */
#define ITEMDX_FILE_ICONS 58                              /* the item icon sprite, 40 banks = Deluxe id (board.bin 0x91) */
#define ITEMDX_FILE_TEXT 59                               /* Deluxe's text banks 55, 18, 15, 48 (itemdx.c ItemDxMes) */
#define ITEMDX_FILE_LOGO 60                               /* (unused: the logo is starstyle.bin file 7) */
/* bank 55 (MAKE_MESSID(55, n)): four lines per new item: name, title, description, shop line */
#define ITEMDX_MES_BASE(id) ((id) <= 35 ? 33 + 4 * ((id) - 14) : 140 + 4 * ((id) - 36))
#define ITEMDX_MES_NAME(id) MAKE_MESSID(55, ITEMDX_MES_BASE(id))
#define ITEMDX_MES_TITLE(id) MAKE_MESSID(55, ITEMDX_MES_BASE(id) + 1)
#define ITEMDX_MES_DESC(id) MAKE_MESSID(55, ITEMDX_MES_BASE(id) + 2)
#define ITEMDX_MES_SHOP(id) MAKE_MESSID(55, ITEMDX_MES_BASE(id) + 3)

/* ---- itemdx.c ---- */
BOOL ItemDxOn(void);
void ItemDxBoardDataOpen(void);
void ItemDxBoardDataClose(void);
BOOL ItemDxFileHas(s32 file);
s32 ItemDxDataNum(s32 file);
const char *ItemDxNameGet(s32 id);
char *ItemDxDescText(s32 id);
void *ItemDxMesPtr(u32 mess);           /* messdata.c */
u32 ItemDxMes(u32 mess);                /* Deluxe's text for a message id of a bank it changed (55 = its new lines), else mess */
s32 ItemDxPriceGet(s32 id);
s32 ItemDxRankGet(s32 player);         /* (GWPlayer+9 & 0x60) >> 5: the rank byte Deluxe reads */
s32 ItemDxPhaseGet(void);              /* 0 / 1 / 2: the first, second, last third of the game (#159) */
BOOL ItemDxRareOk(s32 id);             /* a rare item may come out now (last 10 turns, #259) */
s32 ItemDxSpaceItemGet(s32 player);    /* Mushroom Space prize box (#259): Deluxe id, 13 = all you can carry */
u32 ItemDxSpaceGotMes(s32 id);         /* #260: the "You got" line (a text pointer) */
s32 ItemDxBagItemGet(BOOL bag);        /* Item Bag pool (#096) */
s32 ItemDxMysteryGet(void);            /* Mystery Sphere (#040) */
s32 ItemDxShopStock(s32 player, s8 *list); /* the 7 items of the shop now (#257), returns the count */
void ItemDxTurnStart(s32 player);      /* main/player: new turn (#159, key flag) */
void ItemDxStatusClear(s32 player);    /* a dice item cancels the self-cancelling statuses (#084) */

/* roll.c */
s32 ItemDxDiceNum(s32 player, s32 numDice); /* extra dice (Double Dip stacking, #160) */
s32 ItemDxRollMaxGet(s32 player, s32 maxRoll);
s32 ItemDxForcedRoll(s32 player, s32 roll);  /* Speed 9-10 / Slow / Poison 1-3 (#160) */
s32 ItemDxRollExtra(s32 player);             /* the Dice Blocks past three, added to the third (#160) */
void ItemDxRollEnd(s32 player, s32 roll);    /* Plus / Minus coins (#161), the statuses are spent */
s32 ItemDxDiceStatusFile(s32 player);        /* the Dice Block model for this player's status, -1 = MP4's */
s32 ItemDxModelNum(s32 item);                /* 3D model of an item (GWPlayer.items[] value) */
s32 ItemDxPanelNum(s32 item);                /* item-status card of an item, -1 = MP4's own table */
u32 ItemDxNameMes(s32 item);                 /* item name message (MP4: bank 18) */
u32 ItemDxDescMes(s32 item);                 /* description message */

/* ---- itemdxuse.c ---- */
BOOL ItemDxUseExec(s32 player, s32 id);      /* item.c ItemProcess: the new items (FALSE = MP4's own) */
s32 ItemDxComTarget(s32 player, s32 id);     /* #129: a CPU's target, -1 = MP4's own */
BOOL ItemDxReverseIs(s32 player);
s32 ItemDxReverseLinks(s32 player, s16 *links); /* #158 */
BOOL ItemDxReverseMoveExec(s32 player);         /* player.c: FALSE = go on forwards with the steps left */
BOOL ItemDxKeyAsk(s32 player, BOOL junction);   /* #183/#184: TRUE = a Skeleton Key works for this player now */
BOOL ItemDxPipeOpen(s32 player);                /* the Mini-Pipes are open to this player (key used this turn) */
void ItemDxJunctionKey(s32 player);             /* player.c ExecJunction: the key's question beside a Mini-Pipe */
BOOL ItemDxMgSpaceKey(s32 player, s32 space);   /* space.c: the key's question at an item minigame */
void (*ItemDxProcessStart(s32 player, s32 item))(void); /* item.c ItemProcess (#084): NULL = run ItemDxRunAs(item) */
s32 ItemDxRunAs(s32 item);                       /* the MP4 item scene (0-13) a Deluxe item runs */
s32 ItemDxWheelTarget(s32 player);               /* #060: no roulette */
BOOL ItemDxSwapExchange(s32 player, s32 target); /* #133 Gaddbrush */
s32 ItemDxBagRandom(void);                       /* #096 */
s32 ItemDxBagCount(s32 player, s32 count);       /* #131 Plunder Chest */
void ItemDxBagGive(s32 player, s32 item);
void BoardWarpDxExec(s32 player, s32 space);     /* warp.c: Fly Guy / Warp Block */

void ItemDxDoubleStarAsk(s32 player);         /* star.c: after the Star is paid for (55:152) */
BOOL ItemDxDoubleStarTake(s32 player);        /* star.c BoardStarGive (#038): TRUE = two Stars, the card is gone */

/* ---- itemdxcom.c ---- */
#define ITEMDX_COM_KEEP -1 /* MP4's own check for the item */
#define ITEMDX_COM_NO 0
#define ITEMDX_COM_MINI 1  /* com.c CheckMiniUse */
#define ITEMDX_COM_GEN 2   /* Deluxe's generic check: use it */
#define ITEMDX_COM_BOO 3   /* com.c CheckBooUse */
#define ITEMDX_COM_LAMP 4  /* com.c CheckLampUse */
s32 ItemDxComUseCheck(s32 player, s32 id);   /* #085: ITEMDX_COM_* */
s32 ItemDxComBuyWeight(s32 player, s32 id, s32 weight); /* #120 */
s32 ItemDxComSlotPick(s32 player, s32 slot); /* #253 */

/* ---- itemdxduel.c: Dueling Swords ---- */
void ItemDxSwordsExec(s32 player);
void ItemDxDuelResult(s32 player, s32 rival, s32 winner); /* battle.c Mp7GloveReturnExec: the bets (#030) */

#endif
