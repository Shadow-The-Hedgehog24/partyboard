#ifndef _MB5_GAMEMES_H
#define _MB5_GAMEMES_H

/* MP5 game/gamemes.h, the part the boards use (Rainbow Dream timer). MP5's GameMes is MP4's MGSeq
   (minigame_seq.h): same types and display modes, so mp5eng_rainbow.c passes them on. */
#include "dolphin.h"

#define GAMEMES_MES_TIMER 1

#define GAMEMES_DISP_NONE 0
#define GAMEMES_DISP_UPDATE 1
#define GAMEMES_DISP_SET 2
#define GAMEMES_DISP_HIDE 3

s16 GameMesCreate(s16 type, int value, int posX, int posY);
void GameMesDispSet(s16 id, s16 mode, s16 value);

#endif
