#ifndef _BOARD_MP5BOARD_H
#define _BOARD_MP5BOARD_H

/* The seven Mario Party 5 boards (MP5 boards thread 12-21, GW_BOARD_CUSTOM 34-40, data/w61.bin - w67.bin).
 * Kyle 12-21: the MP4 board engine runs them (so every Rules / Items / Minigames mix, the guests and Bowser Mode
 * keep working) and Mario Party 5's own board code sits on top, ported from the MP5 decomp
 * (github.com/mariopartyrd/marioparty5: src/REL/w0NDll/world0N.c and the board engine in src/game/board/).
 *
 * Board program: dll/w01mp5dll.rel (W01_PART 5), files src/REL/w01Dll/mp5*.c:
 *   mp5boards.c  shared part: slots, w6N.bin layout, MP5 space table, map, Create / Destroy per board
 *   mp5engine.c  Mario Party 5's board engine calls (MB*) the boards use, on the MP4 engine
 *   mp5toy.c     Toy Dream (MP5 w01Dll world01.c), ... one file per board
 *
 * Data (made on the Deck at build time, nothing of MP5 is shipped):
 *   data/w6N.bin  tools/mp5/make_w6n.py: W6_SPACES MP4 spaces, W6_MP5TBL MP5's own space table, W6_FILE(k) = MP5 w0N file k
 *   data/mp5rt.bin tools/mp5/make_mp5rt.py: MP5's board.bin, guide.bin, effect.bin ... at MP5RT_* bases
 */

#include "dolphin.h"
#include "game/data.h"
#include "game/gamework_data.h"

#define W6_SPACES 0
#define W6_MP5TBL 2
#define W6_FILE0 100
#define W6_FILE(k) DATA_MAKE_NUM(DATADIR_W01, W6_FILE0 + (k))

/* data/mp5rt.bin: MP5 archive -> first file (keep in step with tools/mp5/make_mp5rt.py DIRS) */
#define MP5RT_BOARD 0
#define MP5RT_GUIDE 200
#define MP5RT_EFFECT 300
#define MP5RT_BLAST5 400
#define MP5RT_BDEMO 500
#define MP5RT_BBATTLE 600
#define MP5RT_BPAUSE 700
#define MP5RT_WIN 800
#define MP5RT_W10 900
#define MP5RT_W20 1000
#define MP5RT_GAMEMES 1200
#define MP5RT_CAPSULE 1300
#define MP5RT_CAPSULECHAR(n) (1400 + (n) * 100)
#define MP5RT_MES 2000 /* + MP5 message dir: that dir of messdata_eng.bin as it is (u32 count, offsets, texts) */
#define MP5RT_CHARMOT_HAVE 2999 /* 16 bytes, 1 per character slot: the slot has MP5 moves */
#define MP5RT_CHARMOT_BASE 3000
#define MP5RT_CHARMOT_PER 160
#define MP5RT_CHARMOT(slot, k) (MP5RT_CHARMOT_BASE + MP5RT_CHARMOT_PER * (slot) + (k)) /* slot 0-7 MP4 chars, 8 + guest */
#define MP5RT_FILE(base, k) DATA_MAKE_NUM(DATADIR_MP5RT, (base) + (k))

/* MP5's space types (MP5 masu.h MASU_TYPE_*), as the MP5 table (W6_MP5TBL) keeps them */
#define MP5_MASU_NONE 0
#define MP5_MASU_BLUE 1
#define MP5_MASU_RED 2
#define MP5_MASU_KUPA 3
#define MP5_MASU_HATENA 4
#define MP5_MASU_STAR 5
#define MP5_MASU_BLANKHATENA 6
#define MP5_MASU_VS 7
#define MP5_MASU_DONKEY 8
#define MP5_MASU_LINK_MAX 5
#define MP5_SPACE_HIDDEN 0x8000 /* MP4 space flag (w6N.bin file 0): an MP5 blank ? space, never drawn */
#define MP5_MASU_MAX 256

typedef struct {
    u32 flag;
    u16 type;
    u16 linkNum;
    u16 link[MP5_MASU_LINK_MAX];
} Mp5MasuInfo;

/* w01Dll main.c calls these for GWBoardCustomIsMP5() */
void Mp5BoardsCreate(void);
void Mp5BoardsDestroy(void);

/* shared part (mp5boards.c) */
s32 Mp5MasuNum(void);
Mp5MasuInfo *Mp5MasuInfoGet(s32 masuId); /* 1-based, NULL if out of range */
s32 Mp5BoardNo(void); /* 0 Toy Dream .. 6 Bowser's Nightmare (MP5 MBNO_WORLD_1 - 7) */

/* the boards (one file each); NULL rows in mp5boards.c are boards not ported yet */
void Mp5ToyCreate(void);
void Mp5ToyDestroy(void);
void Mp5FutureCreate(void); /* mp5future.c */
void Mp5FutureDestroy(void);
void Mp5SweetCreate(void);
void Mp5SweetDestroy(void);
void Mp5PirateCreate(void); /* Pirate Dream thread 12-21 */
void Mp5PirateDestroy(void);
void Mp5BowserCreate(void);  /* Bowser's Nightmare (mp5bowser.c) */
void Mp5BowserDestroy(void);
void Mp5UnderseaCreate(void); /* Undersea Dream (mp5undersea.c) */
void Mp5UnderseaDestroy(void);
void Mp5RainbowCreate(void); /* Rainbow Dream (mp5rainbow.c) */
void Mp5RainbowDestroy(void);

#endif
