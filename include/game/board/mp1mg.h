#include "version.h"
#ifndef MP1MG_H
#define MP1MG_H
/* MP1 (N64) minigames on MP4 boards: Mini-Game Space 1-player games and the four Bowser Space games.
 * The game runs in its own program (dll/m1NNdll.rel, MP1's code recompiled), so starting one leaves
 * the board like an MP4 minigame does; the board comes back afterwards and asks Mp1MgResultTake. */
#include "dolphin.h"
#include "game/object.h"

#define MP1MG_KIND_SPACE 0  /* Mini-Game Space: one player plays a 1-player game */
#define MP1MG_KIND_BOWSER 1 /* Bowser Space: Bash 'n' Cash, Face Lift, Tug o' War, Balloon Burst */

#define MP1MG_BOWSER_BASH 0
#define MP1MG_BOWSER_FACE 1
#define MP1MG_BOWSER_TUG 2
#define MP1MG_BOWSER_BALLOON 3

typedef struct {
    s8 kind;      /* MP1MG_KIND_* */
    s8 player;    /* the player who landed on the space (MP4 player number) */
    s16 game;     /* MP1 overlay number (0x00 Memory Match ... 0x32 Tug o' War) */
    s16 coins[4]; /* coins the game gives (+) or takes (-) per MP4 player, not yet added */
} Mp1MgResult;

/* leave the board for an MP1 game; these do not come back (the board program ends) */
void Mp1MgSpaceStart(s32 player);              /* a random one of the ten 1-player games */
void Mp1MgSpaceStartGame(s32 player, s32 game); /* one game by MP1 overlay number */
void Mp1BowserMgStart(s32 kind, s32 player);   /* kind MP1MG_BOWSER_* */

/* after the board came back: TRUE once, with what the game gave; the board adds the coins */
s32 Mp1MgResultTake(Mp1MgResult *out);

/* for the m1NN programs */
typedef struct {
    s8 kind;
    s8 player;
    s16 game;
    s8 active;    /* set by the start, cleared by Mp1MgResultTake */
    s8 done;      /* set by the game program when it ends */
    s16 coins[4];
} Mp1MgState;
SHARED_SYM extern Mp1MgState mp1MgState;
OMOVL Mp1MgOvl(s32 game); /* MP1 overlay number -> MP4 program, -1 if not ported */

#endif
