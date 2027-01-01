#ifndef _BOARD_MP3BOARD_H
#define _BOARD_MP3BOARD_H

/* Mario Party 3 boards in Mario Party 4 (Kyle 2026-12-16), Chilly Waters first.
 *
 * A Mario Party 3 board is not a 3D map: it is one pre-rendered picture (1152 x 864, HVQ on the cartridge)
 * seen through a fixed camera (eye (0, 3000, 3000) board units, looking at the centre, 15 degree field of
 * view over the whole picture height). Mario Party 3 shows a 320 x 240 window of the picture and scrolls
 * it by moving the viewport (MBCameraZoom scales it). The spaces, players and props are 3D and drawn with
 * that same camera, so they sit exactly on the picture.
 *
 * Here (board/mp3board.c, main.dol):
 *  - the board's archive (data/w3N.bin in DATADIR_W01's place) is read file by file: 0 spaces (MP4 layout,
 *    MP3 board units x 5; MP3's own runtime units are its board units), 1 picture, 2 MP3 space icons, 3 MP3 space types;
 *  - the picture is drawn behind everything (layer hook), and camera 0 is set to Mario Party 3's camera
 *    every frame after the board camera ran: the board camera keeps working as Mario Party 4's (target,
 *    zoom, motions), only the picture window follows its target;
 *  - Hu3D3Dto2D / Hu3D2Dto3D and the space drawing (space.c DrawSpaces) use that camera;
 *  - Mario Party 3's walking rules: its chains and branch events give, for a (space, previous space) pair,
 *    where a player can go. A board passes that as a Mp3NavRow table; every step rewrites the current
 *    space's links from it (static links = the forward walk, used where the table has no row);
 *  - the board's land / pass events and the star order come from the board REL through Mp3BoardDef.
 */

#include "dolphin.h"
#include "game/hsfformat.h"

#define MP3_BOARD_UNIT 5.0f /* MP3 board-file units (= MP3's runtime units) -> MP4 units */

/* MP3 space types (shared_board) */
#define MP3_SPACE_NONE 0
#define MP3_SPACE_BLUE 1
#define MP3_SPACE_RED 2
#define MP3_SPACE_INVISIBLE 3
#define MP3_SPACE_HAPPENING 4
#define MP3_SPACE_CHANCE 5
#define MP3_SPACE_ITEM 6
#define MP3_SPACE_BANK 7
#define MP3_SPACE_START 8
#define MP3_SPACE_BATTLE 9
#define MP3_SPACE_BOWSER 12
#define MP3_SPACE_ARROW 13
#define MP3_SPACE_STAR 14
#define MP3_SPACE_GAMEGUY 15

/* the MP4 space types the MP3 boards use beyond Mario Party 4's own (counted steps: player.c only skips 0, 8, 10) */
#define MP3_MP4TYPE_CHANCE 11
#define MP3_MP4TYPE_ITEM 12
#define MP3_MP4TYPE_BANK 13
#define MP3_MP4TYPE_GAMEGUY 14

/* MP2 boards thread 12-20: Mp3SpaceTypeSet(space, MP3_SPACE_ICON | cell) draws a path space (MP4 type 0, not
   counted as a step) with atlas cell 'cell' of the board's icons: Mario Party 2's Baby Bowser star spot (black star) */
#define MP3_SPACE_ICON 0x40

typedef struct {
    u8 space; /* MP4 space id (MP3 index + 1) */
    u8 back;  /* the space the player came from */
    u8 num;   /* 1-3 ways on */
    u8 next[3];
} Mp3NavRow;

typedef struct {
    const Mp3NavRow *nav;                        /* ends with a row of space 0 */
    s32 (*walkFunc)(s32 player, s32 space, s32 back); /* pass events, after the links are set; return as BoardSpaceWalkEventFuncSet's */
    BOOL (*landFunc)(s32 player, s32 space);     /* TRUE = the board handled the landing (any type) */
    s32 (*starNextFunc)(s32 placed);
    BOOL (*moveStartFunc)(s32 player); /* after the dice, before the walk (MP3 activation 9); TRUE = no walk */             /* next star slot 0-7 (placed: a star is on the board and moves) */
    BOOL (*stepFunc)(s32 player, s32 to); /* a step was picked (after the junction), before the walk to 'to':
                                             TRUE = the board moved the player itself (Spiny Desert's cacti) */
    s32 (*pickFunc)(s32 player, s32 to);  /* MP1 thread 12-20: the way picked at the junction -> the way really taken
                                             (MP1 DK's Whomps: decline to pay = the free way) */
    BOOL (*starShowFunc)(s32 player);     /* MP1: the board shows where the Star went (star.c BoardStarShowNext);
                                             TRUE = done */
} Mp3BoardDef;

BOOL Mp3ViewOn(void);
void Mp3BoardCreate(const Mp3BoardDef *def);    /* after BoardSpaceInit */
void Mp3BoardKill(void);
void Mp3BoardPictureSwap(s32 file); /* MP2 boards 12-21: another w01 alias picture file (Horror Land night) */
s32 Mp3SpaceTypeGet(s32 space);                 /* MP3 type of an MP4 space id, 0xFF = start */
void Mp3SpaceTypeSet(s32 space, s32 type);      /* MBMasuTypeSet: change the icon (Waluigi's Island colours) */
void Mp3ViewZoomMotStart(float zoom);           /* MBCameraZoomMotStart */
void Mp3ViewZoomCurSet(float zoom);             /* MBCameraZoomSet */
BOOL Mp3ViewZoomMotDone(void);
void Mp3ViewZoomMotWait(float zoom);            /* MBCameraZoomMotStart + HuPrcChildWait */
BOOL Mp3MoveStartExec(s32 player);              /* player.c hook after the dice */
void Mp3MoveSkipExec(s32 player);
BOOL Mp3StepExec(s32 player, s32 to);            /* player.c: before BoardPlayerMoveTo; TRUE = no walk */
void Mp3ViewZoomSet(float zoom);
void Mp3SpaceDispSet(BOOL on);                  /* MBMasuDispOn / Off */
void Mp3OverlaySet(void *data, s32 w, s32 h, float x, float y, GXColor color); /* I4 picture over the board picture */
void Mp3SceneSet(void *data, float fov, Vec *eye, Vec *look, float nnear, float ffar); /* a scene of its own, NULL: board */
void Mp3ViewPicturePosGet(Vec *world, float *x, float *y); /* world -> picture pixel */
void Mp3NavApply(s32 space, s32 back);          /* set a space's links for a player coming from back */
s32 Mp3NavBackGet(s32 player);                  /* the space the player came from (0 = unknown) */
void Mp3NavBackSet(s32 player, s32 back);
void Mp3NavLinksSet(s32 space, s32 num, s32 *next); /* gates etc.: the walkable links of a space (Toad links stay) */
void Mp3TurnHookSet(void (*func)(s32 player));  /* runs as every turn starts, before the player's links are set
                                                   (player 0 = a new round: MBMasuEventCall(-2, 7)) */
void Mp3RollMaxHookSet(s32 (*func)(s32 player)); /* MP2 Mystery Land Slow Curse: highest roll, 0 = normal */
s32 Mp3RollMaxGet(s32 player);
void Mp3RoundEndHookSet(void (*func)(void)); /* runs after the 4th player's turn of a round (MP2: Bowser's turn) */
void Mp3RoundEndExec(void);                     /* board main.c */
void Mp3AgainSet(s32 player, BOOL on);          /* the player rolls the Dice Block again after this move (Woody Woods' move fruit) */
BOOL Mp3AgainTake(s32 player);                  /* player.c: TRUE once per Mp3AgainSet */

/* window faces of a board's own people (window.c): portrait MP3_PORTRAIT_BOARD + n = file MP3_FILE_PORTRAIT + n of
   the board's archive (data/w3N.bin in DATADIR_W01's place, 80x80 ANIM, bank 0) */
#define MP3_PORTRAIT_BOARD 100
#define MP3_FILE_PORTRAIT 78

/* w01Dll (Waluigi's Island thread, 12-16): the shared_board events every MP3 board plays, in mp3cw.c. They read
   files 46-66 of the board's archive (Bowser's hall + roulette, curse effects, Chance Time), so every data/w3N.bin
   carries those at the same numbers (make_w31.py's code). */
void ChillyBowserExec(s32 player);  /* MP3 overlay koopa: the Bowser space */
void ChillyChanceExec(s32 player);  /* MP3 overlay chancetime: the Chance Time space */
#define Mp3BowserExec ChillyBowserExec
#define Mp3ChanceExec ChillyChanceExec

/* w01Dll mp3boards.c: one Create / Destroy per MP3 board, in its own file (mp3cw.c Chilly Waters, mp3dbs.c Deep
   Bloober Sea, mp3sd.c Spiny Desert, mp3ww.c Woody Woods, mp3cc.c Creepy Cavern, mp3wi.c Waluigi's Island) */
void Mp3BoardsCreate(void);
void Mp3BoardsDestroy(void);

/* Kyle 12-17: the player stands still at an event on the way (shop, bank, gate, Boo), and MP3's Item Shop / Koopa Bank
   stands spring out of the ground beside the event space (mp3board.c). Stand models = board archive files
   MP3_FILE_STAND + kind (mp3-port/mp3-board-spaces: make_mp3stands.py + add_mp3stands.py). */
#define MP3_FILE_STAND 96
#define MP3_STAND_TOAD 0        /* MP3 model 0x30 (ROM 0x13/0x157) */
#define MP3_STAND_BABY_BOWSER 1 /* 0x31 (0x13/0x15A) */
#define MP3_STAND_BANK 2        /* 0x32 (0x13/0x155) */
s32 Mp3StandSpaceGet(s32 space);          /* where the shop stand of this event space comes up, -1 = none */
void Mp3PlayerStop(s32 player);           /* MBPlayerMotionSet(-1, -1, 2): stand still (not in the Bowser Suit) */
s16 Mp3StandUp(s32 player, s32 kind);     /* stops the player, pops the stand up; -1 = none here */
void Mp3StandDown(s16 mdl);               /* sinks it back and kills it (-1: nothing) */

/* Kyle 12-20: Mario Party 3 plays its start and last-five-turns ceremonies on a picture of their own (HVQ dirs 4, 7,
   10, 13, 16, 19: the board's people on a stand behind a white arrow path) with that picture's camera. start.c /
   last5.c run Mario Party 4's ceremony as always; between Begin and End the view is that picture (mp3board.c).
   Picture = file MP3_FILE_CEREMONY of the board's archive ('MP3S' RGB565 / 'MP3T' CMPR, add_mp3ceremony.py). */
#define MP3_FILE_CEREMONY 111
#define MP3_CEREMONY_START 0
#define MP3_CEREMONY_LAST5 1
BOOL Mp3CeremonyBegin(s32 kind, Vec *startPos, BOOL wipe); /* FALSE: not an MP3 board / no picture (board view kept) */
void Mp3CeremonyEnd(BOOL wipe);                             /* back to the board picture (start: players onto the start space) */
BOOL Mp3CeremonyOn(void);

/* Kyle 12-20: the overhead map view (view.c, R on the dice) shows MP3's own board map (HVQ dirs 5, 8, 11, 14, 17, 20:
   the board darkened, paths white, way arrows yellow) in place of the board picture, no spaces on it, like MP3's
   map. Picture = file MP3_FILE_MAP of the board's archive ('MP3S' / 'MP3T', add_mp3map.py). */
#define MP3_FILE_MAP 112
void Mp3MapViewSet(BOOL on); /* FALSE frees it; TRUE does nothing off MP3 boards or without the file */
BOOL Mp3MapViewOn(void);

/* main.dol hooks (one line each in Mario Party 4's code) */
BOOL Mp3View3Dto2D(Vec *in, s16 mask, Vec *out);
BOOL Mp3View2Dto3D(Vec *in, s16 mask, Vec *out);
BOOL Mp3SpaceDraw(void);                         /* space.c DrawSpaces */
BOOL Mp3LandExec(s32 player, s32 space);        /* orbuse.c OrbLandExec, before the space's own event */
s32 Mp3PickExec(s32 player, s32 to);             /* player.c BoardPlayerTurnMoveExec, after ExecJunction */
BOOL Mp3StarShowExec(s32 player);                /* star.c BoardStarShowNext: TRUE = the board showed it */
s32 Mp3StarNextGet(void);                        /* space.c BoardSpaceStarGetNext: -1 = Mario Party 4's choice */

#endif
