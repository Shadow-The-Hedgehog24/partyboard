#ifndef _BOARD_MP1BOARD_H
#define _BOARD_MP1BOARD_H
#include "version.h"

/* Mario Party 1's eight boards (GW_BOARD_CUSTOM 19-26, data/w41.bin - w48.bin) on the picture-board engine of the
   Mario Party 3 boards (board/mp3board.c). MP1 thread 12-20. Archive (mp1-port/tools/make_w4n.py):
   0 spaces (MP1 index + 1, MP1 file units x 5), 1 'MP3B' picture, 2 space icons, 3 MP3-equivalent types,
   4 'CAM1' picture camera, 5 MP1 space types, board files from 6 on. */
#include "game/board/mp3board.h"

#define MP1_FILE_TYPES 5
#define MP1_FILE_BLOCK 6         /* MP1 Mushroom Space block ANIM (item2.c MP1_BLOCK_FILE) */
#define MP1_FILE_CHANCE_MID 7    /* Chance Time middle block faces (MP1 dir 0x13 file 3, 11 banks) */
#define MP1_FILE_CHANCE_FACES 8  /* Chance Time character faces (dir 0x13 file 4: 0-5 MP1 characters, 6 Bowser) */
#define MP1_FILE_MODELS 9        /* 'MP1M' model table (make_w4n.py models()): MP1 MBModelCreate id -> file + motions */
#define MP1_FILE_SCENES 10       /* 'MP1S' scene pictures (make_w4n.py scenes()): HVQ dir -> 'MP3S' file + camera */
#define MP1_FILE_BOARD 16        /* 9-15 kept for more shared MP1 files; each board's own files from 16 */

/* MP1 space types (MainFS dir 10 space files) */
#define MP1_SPACE_INVISIBLE 0
#define MP1_SPACE_BLUE 1
#define MP1_SPACE_RED 2
#define MP1_SPACE_MINIGAME 3
#define MP1_SPACE_HAPPENING 4
#define MP1_SPACE_STAR 5
#define MP1_SPACE_CHANCE 6
#define MP1_SPACE_START 7
#define MP1_SPACE_MUSHROOM 8
#define MP1_SPACE_BOWSER 9

/* the MP4 space type of a Mini-Game Space (icon slot 3 in mp3board.c) */
#define MP1_MP4TYPE_MINIGAME 15

/* GWSystem.board_data of an MP1 board (0-3 are mp3board.c's 'came from' spaces) */
#define MP1_STAR_CUR (GWSystem.board_data[4])      /* GwSystem.chosenStarSpaceIndex */
#define MP1_FLAGS (GWSystem.board_data[5])
#define MP1_STAR_ORDER(i) (GWSystem.board_data[6 + (i)])  /* GwSystem.starSpaces[7] */
#define MP1_STAR_KEEP(i) (GWSystem.board_data[13 + (i)])  /* the board's 'not before' table, shuffled with it */
#define MP1_BOARD_DATA 20                                 /* 20-30 free for the board's own state */
#define MP1_LAPS (GWSystem.board_data[31])                /* GwCommon.boardWork[31]: times start was passed */
#define MP1_FLAG_INIT 0x01
#define MP1_FLAG_ALLUSED 0x02 /* MP1 board flag 0x44: every spot had its star once */
#define MP1_FLAG_SHUFFLED 0x04
#define MP1_FLAG_LAPBONUS 0x08 /* MP1 board flag 0x4D: the first lap bonus was given */

#define MP1_STAR_NUM 7

/* one board's star spots (func_800F663C .. func_800F6958 of each board overlay) */
typedef struct {
    s16 space[MP1_STAR_NUM]; /* MP1 space index of each star spot (D_800F9900 on DK) */
    u8 order[MP1_STAR_NUM];  /* the starting order (D_800F98D0) */
    u8 keep[MP1_STAR_NUM];   /* the shuffle's 'not before' table (D_800F98E0) */
    const u8 (*preset)[MP1_STAR_NUM]; /* Magma Mountain: the shuffle draws one of these orders instead (D_800F87A4) */
    s32 presetNum;
} Mp1StarDef;

void Mp1StarInit(const Mp1StarDef *def);    /* board create: first game turn shuffles (Entrypoint1) */
s32 Mp1StarNext(s32 placed);                /* Mp3BoardDef.starNextFunc */
void Mp1StarTypesApply(void);               /* func_800F6830: old spots are Chance spaces, the rest blue */
s32 Mp1StarSpotKind(s32 space);             /* func_800F6958: 1 the star is here, 2 an old spot, 0 else */

/* MP1 text: { MP1 message id, MP4 text } tables made by mp1-port/tools/mk_mp1_mes.py */
typedef struct {
    u16 id;
    const char *text;
} Mp1Mes;
u32 Mp1MesGet(const Mp1Mes *tbl, s32 num, s32 id);

s32 Mp1SePlay(s32 mp1Se);                          /* an MP1 sound effect (board bank, mp1-port sounds) */
s32 Mp1VoicePlay(s32 player, s32 mp1Base);
/* MP1 songs (func_80060128 numbers) for events; streams 0x300 + song */
#define MP1_MUS_BOWSER 0x12 /* Bowser Space + Bowser's visits (ovl 0x46, 0x48..) */
#define MP1_MUS_CHANCE 0x24 /* Chance Time (ovl 0x01) */
#define MP1_MUS_STAR 0x2B   /* the Star's new spot is shown */
#define MP1_MUS_BABY 0x30   /* Eternal Star: the Baby Bowsers' scene */
void Mp1MusEvent(s32 song, s32 mp4Seq);
/* MBModelCreate(id) (MP1 table D_800C4350): the model from this board's file, its MTNX motions in slots 1..,
   MP1's scale; -1 if the board file has no such model. Mp1ModelAt puts it on a space (MP4 index) facing yaw. */
s16 Mp1ModelCreate(s32 id);
s16 Mp1ModelAt(s32 id, s32 space, float yaw);
s32 Mp1ModelMotCount(s32 id);
/* a board overlay's fixed models (MBModelCreate + MBModelParamCreate on spaces in its create functions, tables
   from the MP1 decomp's asm by /tmp-style scans recorded in RESEARCH.md): face = MP1 space it looks at (-1 none),
   lift = model field 0x30 (100 for the Boos; read as a height, GUESS) */
typedef struct {
    u8 id;
    u8 space;
    s16 face;
    float scale;
    float lift;
} Mp1Place;
void Mp1PlacesCreate(const Mp1Place *tbl, s32 num);
/* an MP1 scene (LoadBackgroundIndex(dir) + its camera): fades out, shows the picture with the picture's camera,
   keeps the status windows; models go at MP1 scene coordinates + MP1_SCENE_Y (far under the board). End: back to
   the board, players back on their spaces, fade in. */
#define MP1_SCENE_Y (-100000.0f)
BOOL Mp1SceneBegin(s32 dir);
void Mp1SceneFadeIn(void);
void Mp1SceneEnd(void);
/* a board's Bowser visit scene (ovl 0x48 / 0x49 / 0x5D ..): Bowser 6 at (-115, 0, 1120), the player at (115, 0, 1520) on
   picture dir, + a prop model (id -1 none) at propAt; End takes them away and returns to the board */
void Mp1BowserVisitBegin(s32 player, s32 dir, s32 propId, const Vec *propAt);
/* own layout (Magma ovl 0x5B: Bowser x1.5 at (0,0,1040), his seat 0x76 x1.5 at (0,0,840) turned 6 degrees) */
void Mp1BowserVisitBeginEx(s32 player, s32 dir, float bowserScale, const Vec *bowserAt, const Vec *playerAt,
    s32 propId, float propScale, float propRotY, const Vec *propAt);
/* any host (model id) with one prop; ended by Mp1BowserVisitEnd */
void Mp1HostSceneBegin(s32 player, s32 dir, s32 hostId, float hostScale, const Vec *hostAt, const Vec *playerAt,
    s32 propId, float propScale, float propRotY, const Vec *propAt);
/* the star sale's picture dir for this player (Yoshi, Wario), -1 = no scene; NULL = the board's own */
SHARED_SYM extern s32 (*mp1StarBuyDirHook)(s32 player);
typedef struct { /* a board's own star sale scene: begin / end it, where Toad and the player stand (the star's arc) */
    void (*begin)(s32 player);
    void (*end)(s32 player);
    Vec toadAt, playerAt;
} Mp1StarSceneDef;
SHARED_SYM extern const Mp1StarSceneDef *mp1StarSceneHook;
SHARED_SYM extern s32 (*mp1BooDirHook)(s32 player); /* the same for the Boo (ovl 0x65) */
void Mp1StarArcTo(const Vec *from, const Vec *to); /* the star (0x40) arcs from -> to on a scene (ovl 0x44 func_800F68A0) */
void Mp1ModelArcTo(s32 id, const Vec *from, const Vec *to); /* the same arc (sound 0x44) with model id (0x15 fake star) */
void Mp1ModelHop(s16 mdl, s32 n);                 /* hops a scene model n times (MP1 func_8004F00C 40, -5) */
void Mp1SceneMap(s32 player); /* See Map while on a scene picture */
void Mp1PlayerSceneBegin(s32 player, s32 dir, const Vec *lookAt, const Vec *playerAt);
void Mp1PlayerSceneEnd(s32 player);
/* a board event's picture: the player at playerAt turned to faceAt; models at scene coordinates (y without
   MP1_SCENE_Y), killed by Mp1EventSceneEnd */
void Mp1EventSceneBegin(s32 player, s32 dir, const Vec *playerAt, const Vec *faceAt);
void Mp1EventSceneBeginDark(s32 player, s32 dir, const Vec *playerAt, const Vec *faceAt);
s16 Mp1EventModel(s32 id, float x, float y, float z, float rotY, float scale);
void Mp1EventSceneEnd(s32 player);
void Mp1CamSnapPlayer(s32 player);
void Mp1CamSnapSpace(s32 space);
s16 Mp1VisitPropGet(void); /* the visit scene's prop model (Luigi's Mecha ...), -1 none */
void Mp1HostMotion(s32 mot); /* the talk scene host plays MP1 motion mot once, then stands (motion 0) */
void Mp1VisitPropDrop(void); /* the bought thing floats down (propAt y = its lift), ~6 s */
void Mp1BowserVisitEnd(s32 player); /* killed by Mp1BoardsDestroy */
void Mp1ToadKill(void); /* the star spot Toad (Mp1StarTypesApply shows it), killed by Mp1BoardsDestroy */
void Mp1MusEventEnd(void);         /* a character voice: MP1 id + character (0x443 0x44A 0x451 0x45E 0x45F) */
float Mp1AngleTo(Vec *from, Vec *to);              /* func_8004CCD0: y angle (degrees) looking from -> to */
void Mp1ModelWalkTo(s16 mdl, s32 space, s32 face, s32 turnFrames, s32 moveFrames); /* func_800F8114 style move */

BOOL Mp1LastFiveTurns(void);                       /* MP1 board flag 0x42 */
void Mp1KoopaPass(s32 player, s32 talkDir);       /* the start space's Koopa (DK func_800F95A4; ovl 0x5F) */

void Mp1ComChoiceSet(s32 player, s32 downs);       /* a CPU's answer in the next choice window: Down x n, then A */
void Mp1BooExec(s32 player);                       /* ovl 0x65: Boo steals coins or a star for the player */

void Mp1StarBuy(s32 player, s32 talkBase);         /* ovl 0x44 at the star's spot; talkBase = Toad's board lines */
BOOL Mp1StarShow(s32 player);                      /* func_800F6CD8: Mp3BoardDef.starShowFunc */

/* Bowser Space (ovl 0x46). Its four minigame events (0 Bash 'n' Cash, 1 Face Lift, 2 Bowser's Tug o' War,
   3 Bowser Balloon Burst) and the Mini-Game Space (MP4 type 15) games run in their own programs
   (main.dol mp1mg.c, MP1 minigames thread): the board leaves, comes back through battle.c boardMgReturnHook
   (mp1boards.c Mp1MgReturn: Mp1MgResultTake, Bowser's results text, coins) */
void Mp1BowserSpaceExec(s32 player, s32 talkDir);
BOOL Mp1LandCommon(s32 player, s32 space);         /* the shared MP1 landings; TRUE = handled */
void Mp1ChanceTimeExec(s32 player, BOOL bowser);                /* ovl 0x01 (TODO) */

/* CPU decision trees (RunDecisionTree, MP1 src/3F5B0.c), tables from mp1-port/tools/mk_mp1_tree.py. Node types:
   0 always, 1 has >= data coins, 2 a masked star spot (flag 70+i) not bought yet, 3 (1 << (steps left - 1)) & data,
   4 boardWork[(data >> 20) & 0xF] compare ((data >> 16) & 0xF: 0 ==, 1 !=, 2 <, 3 <=, 4 >, 5 >=) (s16)data,
   5 (1 << rank) & data, 6 fn() != 0, 7 turns gone >= data. sub >= 0 = go on at that node, else the leaf:
   answer bit 16 at the percent in byte 0 (CPU level 0) or byte 1 (else), the other answer if the roll fails. */
typedef struct {
    u8 type;
    s16 sub;
    u32 data;
    u32 leaf;
    BOOL (*fn)(void);
} Mp1ComNode;
/* node type 2 on a board whose spots are not Mp1StarDef's order (Eternal Star: flags 0x46-0x4C): TRUE = spot bought */
SHARED_SYM extern BOOL (*mp1StarBoughtHook)(s32 spot);
s32 Mp1ComTreeRun(s32 player, const Mp1ComNode *tree, s32 (*work)(s32 k)); /* work = the board's boardWork[k] */
s32 Mp1RankGet(s32 player);                         /* func_8004FEBC: others with more stars x 1000 + coins */

void Mp1BoardsCreate(void);  /* w01Dll mp1boards.c */
void Mp1BoardsDestroy(void);

#endif
