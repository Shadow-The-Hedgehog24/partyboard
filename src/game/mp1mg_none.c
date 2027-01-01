/* v17z426 (Kyle 12-20: "a build of everything available, don't worry about the MP1 minigames thread"):
 * the MP1 boards call the MP1 minigames thread's mp1mg.c to start MP1's own games. Until that ships, this
 * stands in for it: nothing is ported (Mp1MgOvl answers -1), so the MP1 boards skip the Mini-Game Space game
 * and Bowser gives his coin event instead of one of his four games (mp1boards.c asks Mp1MgOvl first).
 * The MP1 minigames thread's mp1mg.c replaces this file (remove it from configure.py with it). */
#include "game/board/mp1mg.h"

Mp1MgState mp1MgState;

OMOVL Mp1MgOvl(s32 game)
{
    (void)game;
    return DLL_NONE;
}

void Mp1MgSpaceStartGame(s32 player, s32 game)
{
    OSReport("mp1mg: no MP1 minigames in this build (player %d, game %d)\n", player, game);
}

void Mp1MgSpaceStart(s32 player)
{
    Mp1MgSpaceStartGame(player, -1);
}

void Mp1BowserMgStart(s32 kind, s32 player)
{
    OSReport("mp1mg: no MP1 Bowser games in this build (player %d, game %d)\n", player, kind);
}

s32 Mp1MgResultTake(Mp1MgResult *out)
{
    (void)out;
    return FALSE;
}
