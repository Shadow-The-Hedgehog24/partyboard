#ifndef MP7CHARMAP_H
#define MP7CHARMAP_H
/* v17z223: character numbers as MP7 code sees them.
 * MP7 minigame code indexes its own tables (icons, names, files, colors) with MP7 character
 * numbers: 0 Mario 1 Luigi 2 Peach 3 Yoshi 4 Wario 5 Daisy 6 Waluigi 7 Toad 8 Boo 9 Toadette
 * 10 Birdo 11 Dry Bones (MP7 has no Koopa Kid: v17z227 gives him a free number). It used to read MP4's GWPlayerCfg directly, so Donkey Kong
 * got Daisy's entries, Daisy Waluigi's, Waluigi Toad's and each guest its lender's.
 * While a recompiled MP7 game runs, Mp7GwPlayerCfg is GWPlayerCfg with MP7 numbers (guests their
 * own, Donkey Kong / Bowser a number nobody else in the game has), and every engine call that
 * takes a character number from that code changes it back (lib/mp7charmap.c). The map is one to
 * one per game, so going back always finds the right player. Off (numbers unchanged) for the
 * hand-written MP7 games and the Deluxe Cruise 8-player games. Lives in main.dol (mp7deluxe.c). */
#include "game/gamework_data.h"

#define MP7_CHAR_NUM 12 /* v17z227: was 13; MP7's tables have 12 rows */

SHARED_SYM extern PlayerConfig Mp7GwPlayerCfg[4];
void Mp7CharMapInit(s32 ovl, BOOL mp7Ovl); /* objmain.c, before each overlay's ObjectSetup */
BOOL Mp7CharMapOn(void);
s16 Mp7ChrToGame(s16 mp4CharNo);   /* MP4 number -> number MP7 code sees */
s16 Mp7ChrToEngine(s16 gameCharNo); /* back to the MP4 number */

#endif
