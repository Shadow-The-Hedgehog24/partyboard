#ifndef _MP5BOARD_MB5FUTURE_H
#define _MP5BOARD_MB5FUTURE_H
/* MP5 port: library names Future Dream (mp5future.c) needs that mb5lib.h does not have yet; defined in
   src/REL/w01Dll/mp5eng_future.c (MP5 boards thread: move them into mb5lib.h / mp5engine.c) */
#include "dolphin.h"
#include "game/hu3d.h"
#include "game/hsfex.h" /* Hu3DMtxRotGet: MP4 has it too */

#ifndef GW_DIF_EASY
#define GW_DIF_EASY 0
#define GW_DIF_NORMAL 1
#define GW_DIF_HARD 2
#define GW_DIF_VERYHARD 3
#endif
/* MP5 window.h: a message number that is a string pointer */
#ifndef MESSNUM_PTR
#define MESSNUM_PTR(ptr) ((u32)(ptr))
#endif
/* MP5 window.h: the text of a message (MP5 number or string pointer), until the next call */
char *HuWinMesPtrGet(u32 messNum);
/* strcat (MP4's string.h declares it with a third argument) */
/* MP5 capsule.c (prototype commented out in the decomp): model attributes of a capsule object (attr bits in mask) */
void MBCapsuleObjAttrSet(int id, u32 attr, u32 mask);
char *Mb5StrCat(char *dst, const char *src);
#endif
