#ifndef _BOARD_SHOP_H
#define _BOARD_SHOP_H

#include "dolphin/types.h"
#include "dolphin/mtx.h"

void BoardShopHostSet(s16 arg0);
s16 BoardShopHostGet(void);
void BoardShopInit(void);
void BoardShopKill(void);
void BoardShopExec(s32 player, s32 space);
void BoardShopRemoteExec(s32 player); /* Deluxe Cellular Shopper: the shop list where the player stands */
void BoardShopTutorialExec(s32 arg0);
void BoardShopCustomSet(s32 file, s32 *mot, Vec *hostOfs); /* v17z171: an MP7 board's own shop building */

#endif
