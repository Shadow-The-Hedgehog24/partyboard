#include "dolphin.h"

/* v17z206 diagnostic for Mad Props (m751): the game's flow runs as a coroutine (its own OS
   thread, m751_f1_685C). Log when it reaches each stage: 0 start, 1 intro done (music),
   2 START done (game loop begins), 3 game loop (every 300 frames), 4 game over. */
extern s32 m751ComStage;       /* v17z233, m751_com.c */
extern void m751_ComReset(void);

void m751_Stage(s32 stage, u32 game)
{
    static s32 last = -1;
    static s32 loops;

    m751ComStage = stage;
    if (stage == 0) {
        m751_ComReset();
    }

    if (stage == 3) {
        loops++;
        if (loops == 1 || loops % 300 == 0) {
            OSReport("m751 stage 3: game loop frame %d\n", loops);
        }
        return;
    }
    if (stage == 0) {
        loops = 0;
    }
    if (stage != last) {
        OSReport("m751 stage %d\n", stage);
    }
    last = stage;
}
