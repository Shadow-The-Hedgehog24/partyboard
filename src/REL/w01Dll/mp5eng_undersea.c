/* Mario Party 5's board engine calls (MB*) that Undersea Dream (mp5undersea.c) needs and the shared mp5engine.c did
 * not have yet (Undersea Dream thread 12-21). Each one does what the MP5 decomp's src/game/board/<file>.c does, on the
 * MP4 board engine. The shared MP5 thread moves them into mp5engine.c; until then they live here so the board threads'
 * patches stay apart. */
#define MB5_ENGINE
#include "mp5board/mb5.h"
#include "game/board/player.h"
#include "game/board/mp6hook.h"

/* MP5 player.c MBPlayerScaleGet */
void MBPlayerScaleGet(int playerNo, HuVecF *scale)
{
    BoardPlayerScaleGet(playerNo, scale);
}

/* MP5 scroll.c MBMapViewHookSet: the hook runs with TRUE when the map view opens and FALSE when it closes. MP4's map
 * view (view.c ExecMapView / DestroyView, also reached through MBScrollExec) has the same hook, boardMapHook. */
void MBMapViewHookSet(MAPVIEWHOOK hook)
{
    boardMapHook = (void (*)(s32))hook;
}
