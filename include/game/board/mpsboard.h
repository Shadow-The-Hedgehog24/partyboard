#ifndef _BOARD_MPSBOARD_H
#define _BOARD_MPSBOARD_H
#include "version.h"

/* The Mario Party Superstars boards (GW_BOARD_CUSTOM 45-49, data/w95.bin - w99.bin) as real 3D boards on the MP4
 * board engine. They play in Toad's Midway Madness' slot like every other ported board.
 *
 *  main.dol  board/mpsboard.c            camera views, space icon cells, the hooks below
 *  REL       dll/w01mpsdll.rel (W01_PART 9): REL/w01Dll/mpsboards.c shared rules, mpsyoshi.c Yoshi's Tropical Island
 *  data      data/w95.bin (tools/mps/make_w95.py): WS_* below
 *
 * One Superstars metre = 100 units. */
#include "dolphin.h"
#include "game/board/main.h"
#include "game/data.h"
#include "game/gamework_data.h"

#define WS_SPACES 0
#define WS_BOARD 1
#define WS_SEA 2
#define WS_SKY 3
#define WS_PALM 4
#define WS_MELON_BED 5
#define WS_SURFBOARD 6
#define WS_FLOAT 7
#define WS_ICONS 8 /* 512 x 512, 4 x 4 cells; read by space.c in place of board.bin 28 */
/* characters (REL/w01Dll/mpsactor.c): model, then its bones and moves */
#define WS_THWOMP 50
#define WS_BOWSER 52
#define WS_KOOPA 54
#define WS_BOO 56
#define WS_TOAD 58
#define WS_TOADETTE 60
#define WS_YOSHI_B 62
#define WS_YOSHI_R 64
#define WS_YOSHI_Y 66
#define WS_YOSHI_P 68
#define WS_CHEEP 70
#define WS_URCHIN 72
#define WS_CRAB 74
#define WS_CHOMP 76
/* 78-82 are faces for talk windows: window.c reads portrait 100 + n from file 78 + n */
#define MPS_FACE_TOAD 100
#define MPS_FACE_TOADETTE 101
#define MPS_FACE_BOWSER 102
#define MPS_FACE_KOOPA 103
#define MPS_FACE_BOO 104
#define WS_CLOWN 90
/* ways of single nodes (same format, no points) */
#define WS_WAY_FISH 92
#define WS_WAY_URCHIN 93
#define WS_WAY_STAGE 94
#define WS_WAY_BED 95
#define WS_WAY_SURF 96
#define WS_STAR_STAGE 97
#define WS_SHOP 98
/* Peach's Birthday Cake, data/w96.bin (tools/mps/make_board.py) */
#define WP_PUDDING 2
#define WP_BRIDGE 3 /* two macaroons, three wafers */
#define WP_TOP 9    /* Mario, Luigi, Donkey Kong, Wario, Yoshi */
#define WP_MOUND 14 /* cream: empty, small, large */
#define WP_SEED 17
#define WP_SEED_CREAM 18
#define WP_CAKE 19
#define WP_FLOWER 20 /* no luck, Bowser */
#define WP_SEED_MORE 22
#define WP_BOWSER 50
#define WP_KOOPA 52
#define WP_TOAD 54
#define WP_TOADETTE 56
#define WP_GOOMBA 58
#define WP_PIRANHA 60
#define WP_LAKITU 62
#define WP_WAY_SLIDE 92
#define WP_SIGN 110 /* by character: Mario Luigi Peach Yoshi Wario Donkey Kong Daisy Waluigi */
#define MPS_FACE_LAKITU 104
#define MPS_FACE_GOOMBA 105
/* Space Land, data/w97.bin */
#define WL_DOOR_L 2
#define WL_SKY 3
#define WL_DOOR_R 4
#define WL_LASER 5
#define WL_BANK 6
#define WL_NUM 9 /* 0-5 */
#define WL_BOWSER 50
#define WL_BOO 52
#define WL_TOAD 54
#define WL_TOADETTE 56
#define WL_SNIFIT 58
#define WL_WHOMP 60
#define WL_THWOMP_C 62
#define WL_THWOMP_R 64
#define WL_CANNON 66
#define WL_PATROL 68
#define WL_RUNAWAY 70
#define WL_CARRIER 72
#define WL_ROPE 74
#define WL_WAY_ROPE 92
#define WL_WAY_CARRIER 93
#define MPS_FACE_SNIFIT 105
/* Horror Land, data/w98.bin */
#define WH_GATE 2 /* gate 504 left, right, gate 511 left, right */
#define WH_HALL_DOOR 6
#define WH_BANK 7
#define WH_SKY_DAY 9
#define WH_SKY_NIGHT 10
#define WH_NIGHT 11 /* the board's corner colours at night */
#define WH_BOWSER 50
#define WH_BOO 52
#define WH_TOAD 54
#define WH_TOADETTE 56
#define WH_KING 58
#define WH_KAMEK 60
#define WH_EYE 62
#define WH_WHOMP 64
#define WH_PEEPA 66
#define WH_SWOOP 68
#define WH_PIANO 70
#define WH_BASS 72
#define WH_GHOST 74 /* the Boo of the party */
#define WH_WAY_PEEPA0 92
#define WH_WAY_PEEPA1 93
#define WH_WAY_SWOOP 94
#define MPS_FACE_KING 105
#define MPS_FACE_KAMEK 106
/* Woody Woods, data/w99.bin */
#define WW_GATE_L 2
#define WW_GATE_R 3
#define WW_GATE_POST 4
#define WW_PLATE 5
#define WW_SHOP_FOREST 6
#define WW_BANK 7
#define WW_ARROW 9  /* signs 2, 1, 0 (a, b, c): left, right each */
#define WW_FRUIT 15 /* coin, dice, minus coin, reverse dice */
#define WW_BALL 19
#define WW_BOWSER 50
#define WW_BOO 52
#define WW_TOAD 54
#define WW_TOADETTE 56
#define WW_MOLE 58
#define WW_TREE 60 /* good, bad */
#define WW_RABBIT 64
#define WW_BIRD 70
#define WW_PIRANHA 76
#define WW_GALOOMBA 86
#define WW_SWOOP 88
#define WW_WAY_FRUIT 92 /* good tree, bad tree */
#define WW_WAY_BALL 94 /* on the playing Galoomba's head */
#define MPS_FACE_MOLE 105
#define WS_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))

/* Superstars spaces Mario Party 4 has no type for. player.c counts them as steps (it only skips 0, 8, 10) */
#define WS_TYPE_CHANCE 11
#define WS_TYPE_ITEM 12
#define WS_TYPE_START 13
#define WS_TYPE_BANK 14

typedef struct {
    s16 xRot;
    s16 zoom;
    s16 fov;
} MpsView; /* same layout as main.c CameraView */

/* a board's own cameras: main.c camViewTbl rows 0-5, the scrolled map and the whole-board view */
typedef struct {
    MpsView view[6];
    float lift;                   /* the turn camera looks at this height over the player (MP4: 100) */
    float mapMinX, mapMaxX, mapMinZ, mapMaxZ;
    float allRot, allZoom, allZ, allX; /* the whole board: x rotation, distance, z/x looked at */
} MpsCamera;

const MpsCamera *MpsCameraGet(void);     /* the board in the slot, NULL if it is no Superstars board */
void MpsViewTblApply(void *tbl, s32 size); /* main.c BoardObjectSetup: camViewTbl of this board, or MP4's own again */
void MpsCameraCalc(BoardCameraData *camera);   /* BoardCameraData.pos_calc */
s32 MpsSpaceCellGet(s32 type);           /* space.c DrawSpaces: icon cell of types 11-14, else 7 (empty) */

/* set by the board program (REL), cleared at board start (MpsViewTblApply) */
SHARED_SYM extern s32 (*mpsPickHook)(s32 player, s32 to);   /* mp3board.c Mp3PickExec: may change the way taken at a fork */
SHARED_SYM extern BOOL (*mpsMoveStartHook)(s32 player);     /* mp3board.c Mp3MoveStartExec: TRUE = the board made the move itself */
SHARED_SYM extern s32 (*mpsStarNextHook)(void);             /* Mp3StarNextGet: next star slot, -1 = Mario Party 4's choice */
/* a VS Space minigame: how each player did, taken before MP4's result screen pays (and clears) it.
   mpsVsState: 0 none, 1 being played, 2 mpsVsResult holds the result */
SHARED_SYM extern s16 mpsVsResult[4];
SHARED_SYM extern s8 mpsVsState;
BOOL MpsVsResultTake(void);                      /* resultDll ObjectSetup: TRUE = straight back to the board */
/* the game's own songs and sounds in place of MP4's (audio.c, board/audio.c; NULL off the board) */
#define MPS_SND_BOARD 0  /* the board's song */
#define MPS_SND_SEQ 1    /* for sequence no: a stream, 0 = none */
#define MPS_SND_STREAM 2 /* for jingle no: a stream, 0 = none */
#define MPS_SND_SE 3     /* for sound no: the one to play, -1 = none */
SHARED_SYM extern s32 (*mpsMusHook)(s32 kind, s32 no);
void BoardMusMpsStart(s32 boardNo, s32 stream, s32 seq, s8 vol, u16 speed);
SHARED_SYM extern void (*mpsLast5Hook)(void);               /* last5.c BoardLast5Exec: the board's own scene instead of the lottery */
BOOL MpsOpeningTalk(void);                       /* start.c ExecStartRoll: the board's own opening words */
SHARED_SYM extern BOOL (*mpsStarShowHook)(s32 player);      /* Mp3StarShowExec: TRUE = no "next Star" tour */

#endif
