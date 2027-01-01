#ifndef _BOARD_MP2BOARD_H
#define _BOARD_MP2BOARD_H

/* Mario Party 2's six boards (GW_BOARD_CUSTOM 27-32, data/w51.bin - w56.bin) on the picture-board engine of the
 * Mario Party 3 boards (board/mp3board.c). MP2 boards thread 12-20, ported from the MP2 decomp (github
 * mariopartyrd/marioparty2: board overlays 0x3E Western, 0x41 Pirate, 0x43 Horror, 0x45 Space, 0x47 Mystery,
 * 0x49 Bowser Land; MP2's shared board engine is in its main segment).
 *
 * Archive (mp2-port/boards/tools/make_w5n.py):
 *   0 spaces (MP4 layout, MP2 index + 1, MP2 file units x 5), 1 'MP3B' picture 1152 x 864, 2 space icons (cell =
 *   MP2 space type), 3 MP2 space types (MP2's numbers are MP3's), 4 'CAM1' picture camera, 5 MP2 space types,
 *   6.. MP2 models (MP2_FILE_*), 78 + n window face n 0-13 (MP2 face table D_800CDB98: portrait MP3_PORTRAIT_BOARD
 *   + n), 92-95 the board's own faces (MP2_FACE_BOARD); never 96 files or more (mp3board.c's shop stands)
 *
 * The shared part (w01Dll mp2common.c) is the code every MP2 board overlay carries its own copy of: star order and
 * Baby Bowser's spot (func_8010285C .. func_80102C3C), Koopa Bank (func_8010964C), the Item Shop (func_80109B30),
 * Boo (func_8010BA48), Keyed Gates (func_80108424 / func_8010871C) and the star spot event (func_80108E0C). */
#include "game/board/mp3board.h"

#define MP2_FILE_TYPES 5

/* MP2 space types (MainFS dir 10 space files, D_800CC284 icon table) */
#define MP2_SPACE_NONE 0
#define MP2_SPACE_BLUE 1
#define MP2_SPACE_RED 2
#define MP2_SPACE_INVISIBLE 3
#define MP2_SPACE_HAPPENING 4
#define MP2_SPACE_CHANCE 5
#define MP2_SPACE_ITEM 6
#define MP2_SPACE_BANK 7
#define MP2_SPACE_BATTLE 9
#define MP2_SPACE_STARSPOT 10 /* where Toad stands */
#define MP2_SPACE_BOO 11
#define MP2_SPACE_BOWSER 12
#define MP2_SPACE_ARROW 13
#define MP2_SPACE_STAR 14
#define MP2_SPACE_BLACKSTAR 15 /* Baby Bowser's spot */

/* window faces: MP2 face n (D_800CDB98 -> dir 0 picture) = board file 78 + n */
#define MP2_FACE(n) (MP3_PORTRAIT_BOARD + (n))
#define MP2_FACE_KOOPA_SHOP MP2_FACE(1)
#define MP2_FACE_KOOPA_BANK MP2_FACE(2)
#define MP2_FACE_TOAD MP2_FACE(3)
#define MP2_FACE_BOWSER MP2_FACE(4)
#define MP2_FACE_BABY_BOWSER MP2_FACE(5)
#define MP2_FACE_BOO MP2_FACE(7)
#define MP2_FACE_8 MP2_FACE(8) /* Western Land's train */
/* the board's own faces past 13 (files 92-95; the archive stays under 96 files: 96-98 would be MP3 shop stands) */
#define MP2_FACE_BOARD(k) MP2_FACE(14 + (k))
#define MP2_FACE_BOARD_X(k) MP2_FACE(9 + (k)) /* board faces 3.. in the unused shared slots 9-13 (make_w5n faces2) */

/* models every MP2 archive carries (MP2 main model table D_800CB160) */
#define MP2_FILE_TOAD 6        /* the land's Toad (Western 0x76 = dir 8 file 0x0E) */
#define MP2_FILE_BABY_BOWSER 7 /* model 0x1D (dir 8 file 0xBB) */
/* MP2's Bowser Space scene (overlay 0x53, mp2bowser.c): the same in every MP2 archive */
#define MP2_FILE_BS_SCENE 8    /* 'MP3S' 640 x 480 RGB565: HVQ dir 1 at 2x */
#define MP2_FILE_BS_PANEL 9    /* MP4 ANIM at 2x: dir 0x0A 0x19 roulette backing */
#define MP2_FILE_BS_TITLE 10   /* 0x1C BOWSER EVENT */
#define MP2_FILE_BS_FLAME 11   /* 0x10D, 5 frames */
#define MP2_FILE_BS_HAND 12    /* 0x1D */
#define MP2_FILE_BS_BOWSER 13  /* model 0x80049 = dir 8 file 0x49, idle 0x3D baked in */
#define MP2_FILE_BS_ROAR 14    /* motion 0x48 */
#define MP2_FILE_BS_LAUGH 15   /* motion 0x47 */
#define MP2_FILE_BOARD 16      /* first file of the board's own models (16-47) */
/* the land's Bowser for his turn on the board (MP2 main D_800CC128 / D_800CC1D8: models 0x66-0x6B) */
#define MP2_FILE_LB 48         /* Western 8/0x4B, Pirate 0x51, Horror 0x59, Space 0x5B, Mystery 0x5F, Bowser 0x4A;
                                  idle 8/0x3D baked in (MP2 motion -1 = the model's own) */
#define MP2_FILE_LB_MOT 49     /* 49-54 = MP2 motions 0-5: 8/0x46 walk, 0x40, 0x3E, 0x41, 0x44, 0x73 + land
                                  (Space Land: 0x5D five times, 0x76) */
#define MP2_FILE_LB_PUFF 55    /* model 0x6F = 0A/0x188, the smoke he comes and goes in */
#define MP2_FACE_LAND_BOWSER MP2_FACE_BOARD(3) /* file 95: the land's Bowser (D_8011259C 0x1A 0x1B 0x24 0x1E 0x23 0x25) */
/* MP2's Chance Time (overlay 0x34, dir 0x44; mp2chance.c) */
#define MP2_FILE_CT_STAGE 56        /* 'MP3S' 0x44/4 */
#define MP2_FILE_CT_STAGE_BOWSER 57 /* 0x44/5 */
#define MP2_FILE_CT_BLOCK 58        /* 0x44/1 */
#define MP2_FILE_CT_FACES 59        /* ANIM, bank = MP2 character, 6 Bowser */
#define MP2_FILE_CT_PRIZES 60       /* ANIM, bank = prize 0-12 */
#define MP2_FILE_CT_SHADOW 61
#define MP2_FILE_CT_SPOT 62
#define MP2_FILE_CT_SPOT_BOWSER 63
#define MP2_FILE_CT_TOAD 64         /* 8/0, idle 8/2 */
#define MP2_FILE_CT_TOAD_MOT1 65
#define MP2_FILE_CT_TOAD_MOTF 66
#define MP2_FILE_CT_BOWSER 68       /* 0A/0x67, idle 0A/0x68 */
#define MP2_FILE_CT_BOWSER_MOT 69   /* 69-74: 0A/0x6D 0x69 0x6A 0x6B 0x6C 0x6E */
#define MP2_FILE_CT_COIN 75
#define MP2_FILE_CT_STAR 76        /* also the Star Toad gives (model 0x19) */
#define MP2_FILE_FAKE_STAR 77      /* model 0x0D = 0A/0x15B, Baby Bowser's fake Star */
#define MP2_FILE_NUM(n) DATA_MAKE_NUM(DATADIR_W01, (n))

/* GWSystem.board_data of an MP2 board (0-3 are mp3board.c's 'came from' spaces) */
#define MP2_STAR_CUR (GWSystem.board_data[4])     /* GwSystem +0xA */
#define MP2_FLAGS (GWSystem.board_data[5])
#define MP2_STAR_ORDER(i) (GWSystem.board_data[6 + (i)]) /* GwSystem +0xC s16[7] */
#define MP2_BABY_SPOT (GWSystem.board_data[13])  /* GwSystem +0x1C: star spot 0-6 of Baby Bowser, 0xFF none */
#define MP2_BANK_HI (GWSystem.board_data[14])    /* D_800F8D1A +4: Koopa Bank */
#define MP2_BANK_LO (GWSystem.board_data[15])
#define MP2_POT_HI (GWSystem.board_data[16])     /* D_800F8D18: what Baby Bowser took for Bowser */
#define MP2_POT_LO (GWSystem.board_data[17])
#define MP2_BOARD_BANK(b) (378 + (b)) /* MP7X sound entry of MP2 board b 0-5: shared + its own sounds (mk_mp2boardsnd.py) */
#define MP2_BOARD_DATA 20                        /* first byte free for the board's own state */
#define MP2_FLAG_INIT 0x01
#define MP2_FLAG_SHUFFLED 0x02
#define MP2_FLAG_ALLUSED 0x04 /* MP2 flag 0x44: every spot had its star once */
#define MP2_FLAG_FAKE 0x08    /* D_800F8D12: Bowser's Multiplying Toads, Baby Bowser plays Toad */
#define MP2_FLAG_BOMB 0x10    /* D_800F8D16: Bowser's Appearing Act, Bowser comes at the end of the turn */

#define MP2_STAR_NUM 7

/* one board's star spots (the overlay's tables; Western Land D_80111984 / D_80111994 / D_80111950 / D_80111960 /
   D_80111970) */
typedef struct {
    s16 space[MP2_STAR_NUM]; /* MP2 space index of each star spot */
    s16 toad[MP2_STAR_NUM];  /* MP2 space where Toad (or Baby Bowser) stands */
    u8 order[MP2_STAR_NUM];  /* the starting order */
    u8 keep[MP2_STAR_NUM];   /* the shuffle's 'not before' table */
    s8 noBaby[4];            /* spots Baby Bowser never takes, -1 ends */
} Mp2StarDef;

/* ---- mp2common.c ---- */
void Mp2StarInit(const Mp2StarDef *def);
s32 Mp2StarNext(s32 placed);                   /* Mp3BoardDef.starNextFunc */
void Mp2StarTypesApply(void);                   /* func_80102B54: the star's and Baby Bowser's icons */
s32 Mp2StarSpotKind(s32 space);                 /* func_80102C3C: 1 the star, 2 Baby Bowser, 3 an old spot, 0 */
BOOL Mp2BabyBowserExec(s32 player, s32 space);  /* func_80108E0C, Baby Bowser's half; TRUE = it was his spot */
void Mp2BabyBowserCreate(void);
void Mp2BabyBowserKill(void);

u32 Mp2MesGet(s32 mp2Mes);                      /* MP2 message id -> MP4 window text (include/mp2board/mes.inc) */
void Mp2Say(s32 portrait, s32 mp2Mes, s32 num0, s32 num1); /* func_80056368 + wait; num -1 = none */
s32 Mp2Choose(s32 portrait, s32 mp2Mes, s32 com, s32 num0); /* a window with choices; the index picked */

void Mp2BankExec(s32 player, BOOL landing);     /* func_8010964C: pass pays 5 in, landing takes it all */
void Mp2BankCoinsCreate(s32 mp2Space0, s32 mp2Space1); /* the bank's coin piles (5 at each space) */
void Mp2BankCoinsKill(void);
void Mp2BankCoinsCreate3(s32 mp2Space0, s32 mp2Space1, s32 mp2Space2, BOOL debt); /* up to 3 piles; debt: Bowser Bank */
void Mp2BankCoinsShow(void);                   /* after the bank changed */
s32 Mp2BankGet(void);                           /* MP2_BANK_HI/LO */
void Mp2BankSet(s32 coins);
void Mp2ShopExec(s32 player);                   /* func_80109B30 */
void Mp2BooExec(s32 player);                    /* func_8010BA48 */
BOOL Mp2GateExec(s32 player, s32 space, s32 open, s32 shut); /* func_80108424: links of a Keyed Gate, TRUE opened */
BOOL Mp2LandExec(s32 player, s32 space);        /* the landing every MP2 board shares (Bowser, Chance, Bank ...) */
void Mp2SayIns(s32 portrait, s32 mp2Mes, u32 ins0, u32 ins1); /* text inserts (names) */
BOOL Mp2BombAround(void);                       /* func_8004E94C: Appearing Act done or a Bowser Bomb held */
void Mp2ToadsMultiply(void);                    /* func_80057448 + func_80102A44 */
void Mp2BabyBowserFocus(void);                  /* the camera on Baby Bowser's spot */
s32 Mp2StarSpaceGet(s32 spot);                  /* MP4 space of star spot 0-6 */
s16 Mp2BabyBowserMdlGet(void);                  /* his board model, -1 none */
void Mp2BabyBowserShow(BOOL on);
void Mp2Puff(s16 at, s16 hide, s16 show, void (*swap)(void)); /* the smoke (model 0x6F) over a model, a swap inside */
void Mp2ToadsBack(void);                        /* func_80108C0C: Multiplying Toads is over */
void Mp2ToadCreate(void);                       /* the land's Toad, the star host */
void Mp2ToadKill(void);
BOOL Mp2StarExec(s32 player, s32 space);        /* func_80108E0C, Toad's half: TRUE = it was the star's spot */

/* CPU decision trees (MP2 main func_80044800), tables from mp2-port/boards/tools/mk_mp2_tree.py. Node types:
   0 always, 1 coins >= data, 2 the Star at a masked spot, 3 (1 << (steps left - 1)) & data, 4 work(k) compare
   (k = data >> 20 & 0xFF, op data >> 16 & 0xF: 0 ==, 1 !=, 2 <, 3 <=, 4 >, 5 >=, value (s16)data), 5 (1 << rank) &
   data, 6 fn(), 7 turns gone >= data, 8 holds MP2 item data, 9 Baby Bowser at a masked spot, 10 steps left >= data,
   11/13 on one of 'spaces', 12/14 another player on them, 15 coins < data, 16 MP2 character data, 17 player
   data >> 24 on them. sub >= 0 = go on there, else the leaf: answer bit 16 at the percent in byte 0 (CPU level 0)
   or byte 1, else the other answer. */
typedef struct {
    u8 type;
    s16 sub;
    u32 data;
    u32 leaf;
    BOOL (*fn)(void);
    const s16 *spaces; /* MP4 space ids, -1 ends */
} Mp2ComNode;
s32 Mp2ComTreeRun(s32 player, const Mp2ComNode *tree, s32 (*work)(s32 k)); /* the answer (0 / 1) */
s32 Mp2RankGet(s32 player);                     /* func_80059FD0 */

/* ---- mp2chance.c ---- */
void Mp2ChanceExec(s32 player, BOOL fromBowser); /* overlay 0x34; fromBowser: MP2 flag 0x45, Bowser hosts */
/* ---- mp2bowser.c ---- */
void Mp2BowserExec(s32 player);                 /* overlay 0x53 */
void Mp2BowserTurn(void);
void Mp2BowserWaySet(s32 (*way)(s32 space));   /* MP4 space -> the way Bowser takes from it (0 = any) */                       /* Mp3RoundEndHookSet: Bowser's turn after an Appearing Act / Bomb */

void Mp2WlCreate(void);      /* mp2wl.c Western Land */
void Mp2WlDestroy(void);
void Mp2PlCreate(void);      /* mp2pl.c Pirate Land */
void Mp2PlDestroy(void);
void Mp2HlCreate(void);      /* mp2hl.c Horror Land */
void Mp2HlDestroy(void);
void Mp2SlCreate(void);      /* mp2sl.c Space Land */
void Mp2SlDestroy(void);
void Mp2MlCreate(void);      /* mp2ml.c Mystery Land */
void Mp2MlDestroy(void);
void Mp2BlCreate(void);      /* mp2bl.c Bowser Land */
void Mp2BlDestroy(void);
void Mp2BoardsCreate(void);  /* w01Dll mp2boards.c */
void Mp2BoardsDestroy(void);

#endif
