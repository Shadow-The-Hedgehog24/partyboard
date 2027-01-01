/* MP5 board engine calls (MB*) that Pirate Dream (mp5pirate.c) needs beyond mp5engine.c (Pirate Dream thread 12-21).
 *
 * Same rule as mp5engine.c: each one does what the MP5 decomp's src/game/board/<file>.c does, with the MP4 piece
 * that does the same job. The shared MP5 thread moves these into mp5engine.c (BOARD-API.md: two board threads must
 * never define the same function). On wip2: everything else Pirate Dream calls is in the shared layer. */
#define MB5_ENGINE
#include "mp5board/mb5.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "dolphin/os.h"
#include "math.h"

/* ---- main.c -------------------------------------------------------------------------------------------- */

/* ---- audio.c ------------------------------------------------------------------------------------------- */

int MBAudFXEmiterSet(int seId, Vec *pos)
{
    return MBAudFXEmiterCreate(seId, pos, TRUE);
}

/* ---- camera.c: MP5 writes the camera fields, the MP4 camera takes the same values through its setters ---- */

void MBCameraPosTargetSet(float targetX, float targetY, float targetZ) { BoardCameraTargetSet(targetX, targetY, targetZ); }
void MBCameraRotSet(float rotX, float rotY, float rotZ) { (void)rotZ; BoardCameraRotSet(rotX, rotY); }
void MBCameraRotSetV(HuVecF *rot) { BoardCameraRotSet(rot->x, rot->y); }

/* ---- player.c ------------------------------------------------------------------------------------------ */

/* MP5 MBPlayerPosFix / PosFixWarp: the other players on a space stand on its corners (MP5 by arrival order, MP4
   keeps none: player order); not snapped = they walk there (MP5 PlayerPosFixUpdate, MP4 BoardPlayerPosLerpStart) */
static void Mb5PlayerCornerGo(s32 playerNo, s32 masuId, s32 cornerNo, BOOL snapF)
{
    HuVecF pos;
    HuVecF from;

    if (cornerNo == 0) {
        MBMasuPosGet(MASU_LAYER_DEFAULT, masuId, &pos);
    } else {
        BoardSpaceCornerPosGet(masuId, cornerNo - 1, &pos);
    }
    if (snapF) {
        MBPlayerPosSetV(playerNo, &pos);
    } else {
        MBPlayerPosGet(playerNo, &from);
        BoardPlayerPosLerpStart(playerNo, &from, &pos, 25);
    }
}

/* MP5 MBPlayerPosFixCurr = MBPlayerPosFixPlayer(turn player): the turn player stays (on the space's middle), each
   other player goes to its own space, to a corner when it shares the space */
