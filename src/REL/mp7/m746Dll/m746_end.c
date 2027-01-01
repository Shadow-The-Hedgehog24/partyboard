#include "dolphin.h"
#include "port/ppc_thunks.h"

/* v17z205: after the finish, Warp Pipe Dreams waits until both players are back in state 0
   (standing on a platform, player+24). A player leaves state 1 (coming out of a pipe) only
   when landing on ground whose attribute has a bit of 0x407F (MGACTOR colGroundAttr, actor
   +0x90). In MP4 the game sat there forever. Wait at most 3 seconds, logging each player's
   state, pipe flag (+96) and ground attribute, to find the real cause. */
s32 m746_EndWait(u32 players, u32 count)
{
    static s32 frames;
    static u32 lastRetrace;
    u32 now = VIGetRetraceCount();
    s32 i;

    if (now - lastRetrace > 10) {
        frames = 0; /* a new wait (the last call was long ago) */
    }
    lastRetrace = now;
    frames++;
    if (frames == 1 || frames == 180) {
        OSReport("m746 end wait: %d of 2 players ready, frame %d:", (s32)count, frames);
        for (i = 0; i < 2; i++) {
            u32 p = players + i * 108;
            u32 player = PpcLwz(p);
            u32 ground = 0xFFFFFFFF;
            s32 y = -99999;
            if (player >= 0x80000000 && player < 0x94000000u) {
                u32 actor = PpcLwz(player + 60u);
                if (actor >= 0x80000000 && actor < 0x94000000u) {
                    ground = PpcLwz(actor + 144u);
                    y = (s32)(f32)PpcLfs(actor + 84u);
                }
            }
            OSReport(" [state %d pipe %d ground %08x y %d]", (s32)PpcLwz(p + 24u), (s32)PpcLwz(p + 96u), ground, y);
        }
        OSReport("\n");
    }
    if (frames >= 180) {
        frames = 0;
        return 0;
    }
    return 1;
}
