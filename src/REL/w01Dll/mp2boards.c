/* The six Mario Party 2 boards (GW_BOARD_CUSTOM 27-32, data/w51.bin - w56.bin): one Create / Destroy per board, each
   in its own file (MP2 boards thread 12-20). Boards are added here as they are ported; the build waits for all six. */
#include "game/board/mp2board.h"
#include "game/gamework_data.h"
#include "dolphin/os.h"
#include "game/bowser_mode.h"


typedef struct {
    void (*create)(void);
    void (*destroy)(void);
} Mp2BoardFuncs;

static const Mp2BoardFuncs mp2BoardFuncs[GW_BOARD_CUSTOM_MP2_LAST - GW_BOARD_CUSTOM_MP2_FIRST + 1] = {
    { Mp2WlCreate, Mp2WlDestroy },
    { Mp2PlCreate, Mp2PlDestroy },
    { Mp2HlCreate, Mp2HlDestroy },
    { Mp2SlCreate, Mp2SlDestroy },
    { Mp2MlCreate, Mp2MlDestroy },
    { Mp2BlCreate, Mp2BlDestroy },
};

void Mp2BoardsCreate(void)
{
    const Mp2BoardFuncs *f = &mp2BoardFuncs[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP2_FIRST];

    if (f->create == NULL) {
        OSReport("mp2boards: board %d is not ported yet\n", GWBoardCustomGet());
        return;
    }
    f->create();
}

void Mp2BoardsDestroy(void)
{
    const Mp2BoardFuncs *f = &mp2BoardFuncs[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP2_FIRST];

    BowserModeStarMovedHookSet(NULL);
    if (f->destroy != NULL) {
        f->destroy();
    }
}
