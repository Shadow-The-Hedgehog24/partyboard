/* The six Mario Party 3 boards in Toad's Midway Madness' slot (GW_BOARD_CUSTOM 13-18, data/w31.bin - w36.bin).
 * Waluigi's Island thread 12-16: one place that picks the board's own file, so each board's thread only ever
 * changes its own file (mp3cw.c, mp3dbs.c, mp3sd.c, mp3ww.c, mp3cc.c, mp3wi.c). */
#include "game/board/mp3board.h"
#include "game/gamework_data.h"
#include "dolphin/os.h"

void ChillyCreate(void);      /* mp3cw.c  Chilly Waters     (ROM overlay 0x48) */
void ChillyDestroy(void);
void DeepBlooberCreate(void); /* mp3dbs.c Deep Bloober Sea  (0x49) */
void DeepBlooberDestroy(void);
void SpinyCreate(void);       /* mp3sd.c  Spiny Desert      (0x4A) */
void SpinyDestroy(void);
void WoodyCreate(void);       /* mp3ww.c  Woody Woods       (0x4B) */
void WoodyDestroy(void);
void CreepyCreate(void);      /* mp3cc.c  Creepy Cavern     (0x4C) */
void CreepyDestroy(void);
void WaluigiCreate(void);     /* mp3wi.c  Waluigi's Island  (0x4D) */
void WaluigiDestroy(void);
void TutorialCreate(void);    /* mp3tut.c  the tutorial board (0x4E, GW_BOARD_CUSTOM_MP3_TUTORIAL 33) */
void TutorialDestroy(void);

typedef struct {
    void (*create)(void);
    void (*destroy)(void);
} Mp3BoardFuncs;

static const Mp3BoardFuncs mp3BoardFuncs[GW_BOARD_CUSTOM_MP3_NUM] = {
    { ChillyCreate, ChillyDestroy },
    { DeepBlooberCreate, DeepBlooberDestroy },
    { SpinyCreate, SpinyDestroy },
    { WoodyCreate, WoodyDestroy },
    { CreepyCreate, CreepyDestroy },
    { WaluigiCreate, WaluigiDestroy },
    { TutorialCreate, TutorialDestroy }, /* GWBoardCustomMp3Index 6 */
};

void Mp3BoardsCreate(void)
{
    mp3BoardFuncs[GWBoardCustomMp3Index()].create();
}

void Mp3BoardsDestroy(void)
{
    mp3BoardFuncs[GWBoardCustomMp3Index()].destroy();
}
