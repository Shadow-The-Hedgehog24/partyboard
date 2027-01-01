#ifndef _BOARD_WINDMILL_H
#define _BOARD_WINDMILL_H
#include "version.h"

/* Windmillville (Mario Party 7 board w05) in Toad's Midway Madness' slot, data/w73.bin.
   GW_BOARD_CUSTOM_WINDMILL and GWStarStyleGet come from gamework_data.h (v17z124). */
#include "game/gamework_data.h"

/* Windmillville with Mario Party 7's own rule: the windmills are the Stars, there is no Star to buy */
#define WindmillMp7Style() (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL && GWStarStyleGet() == GW_STAR_STYLE_MP7)

/* start.c: when set, runs instead of BoardStarShowNext(-1) at the start of a new game */
SHARED_SYM extern void (*boardStartStarHook)(void);

#endif
