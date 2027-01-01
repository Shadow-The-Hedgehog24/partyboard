/* Mario Party 5 board engine calls that Bowser's Nightmare (mp5bowser.c) needs and the shared layer (mp5engine.c,
 * mp5eng_core.c) does not have yet (Bowser's Nightmare thread 12-21). Same rule as mp5engine.c: each function does
 * what the MP5 decomp's version does (src/game/board/<file>.c named above it), with MP4's piece for the job.
 * For the shared-layer thread to move into mp5engine.c. MBAngleMoveTo and MBMotionShapeSpeedSet are also in the
 * Sweet Dream patch and MBCameraPosTargetGet in the Future Dream patch (same code): keep one copy when folding. */
#define MB5_ENGINE
#include "mp5board/mb5.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "math.h"

/* main.c */

/* model.c (MP4 has no prototype for its BoardModelMotionShapeSpeedSet in model.h) */
s32 BoardModelMotionShapeSpeedSet(s16 model, float speed);

/* camera.c: MP5's camera target = MP4 boardCamera.target */

/* masu.c: every space of one type becomes another (Bowser's Nightmare: red -> Bowser in the last five turns) */
void MBMasuTypeChange(u16 oldType, u16 newType)
{
    int i;
    int num = MBMasuNumGet(MASU_LAYER_DEFAULT);

    for (i = 1; i <= num; i++) { /* MP5 loops masuData[0][0 .. num-1] = space ids 1 .. num */
        MASU *masuP = MBMasuGet(MASU_LAYER_DEFAULT, i);
        if (masuP != NULL && masuP->type == oldType) {
            MBMasuTypeSet(MASU_LAYER_DEFAULT, i, newType);
            MBMasuCapsuleSet(MASU_LAYER_DEFAULT, i, CAPSULE_NULL);
        }
    }
}

/* window.c: who may press A on a window (-1 = every human player). MP4's board window takes its pads when its
   process starts (the frame after MBWinCreate), so BoardWinPlayerSet still reaches the window MBWinCreate made. */
void MBWinPlayerDisable(s16 winNo, int playerNo)
{
    (void)winNo;
    BoardWinPlayerSet(playerNo);
}

/* main.c MBPreTurnHookSet (one hook before every player's turn) + player.c MBPlayerPreTurnHookSet (one hook per
   player, dropped once it returns TRUE). MP4 has only the per-player one (player.c preTurnHook[4], reset in
   BoardPlayerInit, run in BoardPlayerTurnExec), so both MP5 hooks go through one MP4 per-player hook. MP5 order
   kept: the board's hook first (main.c turn loop), then the player's (player.c ExecPreTurnHook). */
static MBTURNHOOK mb5PreTurnHook;
static MBPLAYERTURNHOOK mb5PlayerPreTurnHook[4];

static s32 Mb5PreTurnExec(void)
{
    s32 playerNo = GWSystem.player_curr & 3;

    if (mb5PreTurnHook != NULL) {
        mb5PreTurnHook();
    }
    if (mb5PlayerPreTurnHook[playerNo] != NULL) {
        if (mb5PlayerPreTurnHook[playerNo]()) {
            mb5PlayerPreTurnHook[playerNo] = NULL;
        }
    }
    return 0; /* stay set (MP4 drops a hook that returns non-zero) */
}

static void Mb5PreTurnInstall(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        BoardPlayerPreTurnHookSet(i, Mb5PreTurnExec);
    }
}

void MBPreTurnHookSet(MBTURNHOOK turnHook)
{
    mb5PreTurnHook = turnHook;
    if (turnHook == NULL) { /* board end (MP5 player.c clears the player hooks at the next player init) */
        s32 i;
        for (i = 0; i < 4; i++) {
            mb5PlayerPreTurnHook[i] = NULL;
            BoardPlayerPreTurnHookSet(i, NULL);
        }
        return;
    }
    Mb5PreTurnInstall();
}

void MBPlayerPreTurnHookSet(int playerNo, MBPLAYERTURNHOOK hook)
{
    mb5PlayerPreTurnHook[playerNo & 3] = hook;
    Mb5PreTurnInstall();
}
