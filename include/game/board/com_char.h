#ifndef _BOARD_COM_CHAR_H
#define _BOARD_COM_CHAR_H

#include "dolphin.h"

/* Whose likes a CPU player follows (com.c BoardComCharGet). 0-7 are MP4's character numbers; a guest
 * borrows one of those numbers, so the guests and Lancelot get rows of their own. */
#define COM_CHAR_TOAD 8
#define COM_CHAR_TOADETTE 9
#define COM_CHAR_BOO 10
#define COM_CHAR_BIRDO 11
#define COM_CHAR_DRYBONES 12
#define COM_CHAR_KOOPAKID 13
#define COM_CHAR_BOWSER 14
#define COM_CHAR_LANCELOT 15
#define COM_CHAR_PANGORO 16 /* hidden behind Dry Bones (Kyle 2026-12-13) */
#define COM_CHAR_MAX 17

s32 BoardComCharGet(s32 player);
s32 BoardComOrbWeightGet(s32 player, s32 orb); /* MP7 CapsuleComSelData weight, -1 = orb not listed */
s32 BoardComOrbCondGet(s32 player, s32 orb);   /* MP7 condition byte, 0 = orb not listed */

#endif
