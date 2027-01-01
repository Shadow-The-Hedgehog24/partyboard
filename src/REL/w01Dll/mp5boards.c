/* The seven Mario Party 5 boards (GW_BOARD_CUSTOM 34-40, data/w61.bin - w67.bin): the shared part and one
   Create / Destroy per board, each board in its own file (MP5 boards thread 12-21). See game/board/mp5board.h.
   Boards are added as they are ported; the build waits for all seven. */
#include "game/board/mp5board.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/view.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework_data.h"
#include "game/memory.h"
#include "dolphin/os.h"
#include "string.h"

typedef struct {
    const char *name;
    void (*create)(void);
    void (*destroy)(void);
} Mp5BoardFuncs;

static const Mp5BoardFuncs mp5BoardFuncs[GW_BOARD_CUSTOM_MP5_LAST - GW_BOARD_CUSTOM_MP5_FIRST + 1] = {
    { "Toy Dream", Mp5ToyCreate, Mp5ToyDestroy },
    { "Rainbow Dream", Mp5RainbowCreate, Mp5RainbowDestroy },
    { "Pirate Dream", Mp5PirateCreate, Mp5PirateDestroy },
    { "Undersea Dream", Mp5UnderseaCreate, Mp5UnderseaDestroy },
    { "Future Dream", Mp5FutureCreate, Mp5FutureDestroy },
    { "Sweet Dream", Mp5SweetCreate, Mp5SweetDestroy },
    { "Bowser's Nightmare", Mp5BowserCreate, Mp5BowserDestroy },
};

static Mp5MasuInfo mp5Masu[MP5_MASU_MAX];
static s32 mp5MasuNum;

s32 Mp5BoardNo(void)
{
    return GWBoardCustomGet() - GW_BOARD_CUSTOM_MP5_FIRST;
}

s32 Mp5MasuNum(void)
{
    return mp5MasuNum;
}

Mp5MasuInfo *Mp5MasuInfoGet(s32 masuId)
{
    if (masuId < 1 || masuId > mp5MasuNum) {
        return NULL;
    }
    return &mp5Masu[masuId - 1];
}

/* w6N.bin file 2 (make_w6n.py): u32 count, per space u32 MP5 flag, u16 MP5 type, u16 link count, 5 x u16 links */
static void Mp5MasuTblLoad(void)
{
    u8 *data;
    u8 *p;
    s32 i, j;

    memset(mp5Masu, 0, sizeof(mp5Masu));
    mp5MasuNum = 0;
    data = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, W6_MP5TBL), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) {
        OSReport("mp5boards: no MP5 space table (w6N.bin file %d)\n", W6_MP5TBL);
        return;
    }
    mp5MasuNum = PpcLoadBe32(data);
    if (mp5MasuNum > MP5_MASU_MAX) {
        mp5MasuNum = MP5_MASU_MAX;
    }
    p = data + 4;
    for (i = 0; i < mp5MasuNum; i++) {
        mp5Masu[i].flag = PpcLoadBe32(p);
        mp5Masu[i].type = PpcLoadBe16(p + 4);
        mp5Masu[i].linkNum = PpcLoadBe16(p + 6);
        for (j = 0; j < MP5_MASU_LINK_MAX; j++) {
            mp5Masu[i].link[j] = PpcLoadBe16(p + 8 + j * 2);
        }
        p += 8 + MP5_MASU_LINK_MAX * 2;
    }
    HuDataClose(data);
}

void Mp5BoardsCreate(void)
{
    const Mp5BoardFuncs *f = &mp5BoardFuncs[Mp5BoardNo()];

    Mp5MasuTblLoad();
    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, W6_SPACES));
    /* main.dol keeps these from the last board: the shared part clears every one, the board sets its own */
    BoardLightHookSet(NULL, NULL);
    BoardSpaceWalkEventFuncSet(NULL);
    BoardSpaceWalkMiniEventFuncSet(NULL);
    BoardSpaceLandEventFuncSet(NULL);
    if (_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        BoardSpaceStarSetIndex(GWSystem.star_pos); /* a loaded game: the Star back on its spot */
    }
    OSReport("mp5boards: %s, %d spaces, turn %d\n", f->name, mp5MasuNum, GWSystem.turn);
    if (f->create == NULL) {
        OSReport("mp5boards: %s is not ported yet\n", f->name);
        return;
    }
    f->create();
}

void Mp5BoardsDestroy(void)
{
    const Mp5BoardFuncs *f = &mp5BoardFuncs[Mp5BoardNo()];

    if (f->destroy != NULL) {
        f->destroy();
    }
    BoardSpaceDestroy();
}
