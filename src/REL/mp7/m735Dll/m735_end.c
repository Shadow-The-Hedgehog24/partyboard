#include "dolphin.h"
#include "port/ppc_thunks.h"

/* v17z199: after FINISH, Tile and Error waits until all four players stand on the ground
   (game+340 counts them, set from MgActorColNormalSet). In MP4 at least one never counts as
   grounded, so the game sat there forever. Wait at most 3 seconds, logging who is missing. */
s32 m735_EndWait(u32 game, u32 count)
{
    static s32 frames;
    static u32 lastGame;
    if (game != lastGame) {
        lastGame = game;
        frames = 0;
    }
    frames++;
    if (frames == 1 || frames == 180) {
        s32 i;
        OSReport("m735 end wait: %d of 4 players on the ground, frame %d:", (s32)count, frames);
        for (i = 0; i < 4; i++) {
            OSReport(" %d", (u8)PpcLbz(game + 52u + (uint32_t)i * 52u + 50u));
        }
        OSReport("\n");
    }
    if (frames >= 180) {
        lastGame = 0;
        return 0;
    }
    return 1;
}
