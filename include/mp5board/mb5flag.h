#ifndef _MP5BOARD_MB5FLAG_H
#define _MP5BOARD_MB5FLAG_H
/* MP5 port: Mario Party 5's flag names (MP5 game/flag.h) for the ported board code. Where MP4 has the same flag its
   number is used (so MP4's engine and the MP5 code agree); MP5-only flags live in the MP5 layer (bit 31 set,
   mp5engine.c Mb5Flag*), never in MP4's flag memory. _CheckFlag / _SetFlag / _ClearFlag are routed (mb5lib.h). */
#include "game/flag.h"

#define MB5_FLAG_OWN(n) (0x80000000 | (n))

#define FLAG_STORY_MAP1_COMPLETE MB5_FLAG_OWN(1)
#define FLAG_STORY_MAP2_COMPLETE MB5_FLAG_OWN(2)
#define FLAG_STORY_MAP3_COMPLETE MB5_FLAG_OWN(3)
#define FLAG_STORY_MAP4_COMPLETE MB5_FLAG_OWN(4)
#define FLAG_STORY_MAP5_COMPLETE MB5_FLAG_OWN(5)
#define FLAG_STORY_MAP6_COMPLETE MB5_FLAG_OWN(6)
#define FLAG_BOARD_LAST5 MB5_FLAG_OWN(7)          /* last 5 turns: Mb5 reads MP4's own state (mp5engine.c) */
#define FLAG_MGINST_ON MB5_FLAG_OWN(8)
#define FLAG_BOARD_SAVEINIT MB5_FLAG_OWN(9)
#define FLAG_BOARD_OPENING FLAG_ID_MAKE(1, 1)     /* MP4: the party has started (back from a minigame / loaded) */
#define FLAG_BOARD_MG MB5_FLAG_OWN(10)
#define FLAG_BOARD_MGKUPA MB5_FLAG_OWN(11)
#define FLAG_BOARD_MGVS MB5_FLAG_OWN(12)
#define FLAG_BOARD_MGKETTOU MB5_FLAG_OWN(13)
#define FLAG_BOARD_MGDONKEY MB5_FLAG_OWN(14)
#define FLAG_MG_PAUSE_OFF MB5_FLAG_OWN(15)
#define FLAG_BOARD_TUTORIAL FLAG_ID_MAKE(1, 11)   /* MP4's tutorial board */
#define FLAG_MG_PRACTICE MB5_FLAG_OWN(16)
#define FLAG_MG_CIRCUIT MB5_FLAG_OWN(17)          /* MP5 Super Duel / circuit mode: never on here */
#define FLAG_BOARD_WALKDONE MB5_FLAG_OWN(18)
#define FLAG_BOARD_INIT MB5_FLAG_OWN(19)
#define FLAG_BOARD_PAUSE MB5_FLAG_OWN(20)
#define FLAG_BOARD_CAMERAMOT FLAG_ID_MAKE(1, 21)  /* MP4 main.c camera motion running */
#define FLAG_BOARD_STARMUS_RESET MB5_FLAG_OWN(21)
#define FLAG_BOARD_STORYEND MB5_FLAG_OWN(22)
#define FLAG_BOARD_PAUSE_DISABLE MB5_FLAG_OWN(23)
#define FLAG_BOARD_EXIT MB5_FLAG_OWN(24)
#define FLAG_BOARD_TURN_NOSTART MB5_FLAG_OWN(25)
#define FLAG_BOARD_STAR_RESET MB5_FLAG_OWN(26)
#define FLAG_BOARD_NOMG MB5_FLAG_OWN(27)
#define FLAG_BOARD_DEBUG FLAG_ID_MAKE(2, 1)       /* MP4 debug walk */
#define FLAG_BOARD_SAI_SHORT MB5_FLAG_OWN(28)
#define FLAG_INST_MGMODE MB5_FLAG_OWN(29)
#define FLAG_INST_DECA MB5_FLAG_OWN(30)
#define FLAG_INST_NOHISCHG MB5_FLAG_OWN(31)

s32 Mb5CheckFlag(u32 flag);
void Mb5SetFlag(u32 flag);
void Mb5ClearFlag(u32 flag);
#ifndef MB5_ENGINE
#define _CheckFlag(flag) Mb5CheckFlag(flag)
#define _SetFlag(flag) Mb5SetFlag(flag)
#define _ClearFlag(flag) Mb5ClearFlag(flag)
#endif
#endif
