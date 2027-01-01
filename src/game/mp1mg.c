/* MP1 (N64) minigame dispatcher for Mario Party 1 boards (replaces mp1mg_none.c).
 *
 * Maps MP1 overlay numbers (0x00 Memory Match .. 0x32 Tug o' War) to registered
 * MP4 overlays (dll/m1NNdll.rel + data/m1NN.bin where NN = decimal overlay ID)
 * present in _ovltbl[], mgInfoTbl[], and on disc. Launches Mini-Game Space
 * 1-player games and Bowser Space games using the same board-leave/return flow
 * as Mp7MgLaunch (FLAG_ID_MAKE(1, 4) + BoardNextOvlSet(DLL_instdll)).
 */
#include "game/board/mp1mg.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/dvd.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/process.h"
#include "game/wipe.h"
#include "game/board/audio.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "string.h"

extern FileListEntry _ovltbl[];

Mp1MgState mp1MgState;

/* MP1 1-player Mini-Game Space overlay IDs (10 games) */
static const s16 mp1SpaceGames[] = {
    0x00, /* Memory Match */
    0x02, /* Slot Machine */
    0x05, /* Shell Game */
    0x0A, /* Ghost Guess */
    0x0C, /* Pedal Power */
    0x0F, /* Whack-a-Plant */
    0x12, /* Ground Pound */
    0x19, /* Teetering Towers */
    0x20, /* Knock Block Tower */
    0x29  /* Limbo Dance */
};
#define MP1_SPACE_GAME_CNT ((s32)(sizeof(mp1SpaceGames) / sizeof(mp1SpaceGames[0])))

/* MP1 Bowser Space overlay IDs (indexed by MP1MG_BOWSER_*) */
static const s16 mp1BowserGames[4] = {
    0x10, /* MP1MG_BOWSER_BASH:    Bash 'n' Cash (1v3) */
    0x0E, /* MP1MG_BOWSER_FACE:    Face Lift (4P) */
    0x32, /* MP1MG_BOWSER_TUG:     Tug o' War (1v3) */
    0x13  /* MP1MG_BOWSER_BALLOON: Balloon Burst (4P) */
};

#define MP1_OVL_CACHE_MAX 100
static s16 mp1OvlCache[MP1_OVL_CACHE_MAX]; /* 0 = unchecked, -1 = unavailable, >0 = OMOVL + 1 */

static s16 mp1SavedGroup[4];
static s32 mp1GroupSaved;

static void Mp1FormatPaths(s32 game, char *relPath, char *binPath)
{
    s32 no = 100 + game;
    char d0 = (char)('0' + (no / 100) % 10);
    char d1 = (char)('0' + (no / 10) % 10);
    char d2 = (char)('0' + (no % 10));

    strcpy(relPath, "dll/m000dll.rel");
    relPath[5] = d0;
    relPath[6] = d1;
    relPath[7] = d2;

    strcpy(binPath, "data/m000.bin");
    binPath[6] = d0;
    binPath[7] = d1;
    binPath[8] = d2;
}

OMOVL Mp1MgOvl(s32 game)
{
    char relPath[20];
    char binPath[20];
    s32 i;
    OMOVL found = DLL_NONE;

    if (game < 0 || game >= MP1_OVL_CACHE_MAX) {
        return DLL_NONE;
    }
    if (mp1OvlCache[game] != 0) {
        return (mp1OvlCache[game] > 0) ? (OMOVL)(mp1OvlCache[game] - 1) : DLL_NONE;
    }
    Mp1FormatPaths(game, relPath, binPath);
    for (i = 0; _ovltbl[i].name != NULL; i++) {
        if (strcmp(_ovltbl[i].name, relPath) == 0) {
            found = (OMOVL)i;
            break;
        }
    }
    if (found == DLL_NONE || omMgIndexGet((s16)found) < 0) {
        mp1OvlCache[game] = -1;
        return DLL_NONE;
    }
    if (DVDConvertPathToEntrynum(relPath) < 0 || DVDConvertPathToEntrynum(binPath) < 0) {
        mp1OvlCache[game] = -1;
        return DLL_NONE;
    }
    mp1OvlCache[game] = (s16)(found + 1);
    return found;
}

static void Mp1MgLaunch(s32 kind, s32 player, s32 game)
{
    static const s32 boardDir[] = {
        DATADIR_W01, DATADIR_W02, DATADIR_W03, DATADIR_W04, DATADIR_W05,
        DATADIR_W06, DATADIR_W10, DATADIR_W20, DATADIR_W21
    };
    OMOVL ovl;
    s32 idx;
    s32 async;
    s32 dir;
    s32 i;
    s32 boardNo;

    ovl = Mp1MgOvl(game);
    if (ovl == DLL_NONE) {
        OSReport("mp1mg: overlay 0x%02X not installed on disc (player %d)\n", game, player);
        return;
    }
    idx = omMgIndexGet((s16)ovl);
    if (idx < 0) {
        OSReport("mp1mg: overlay %d missing from mgInfoTbl\n", (s32)ovl);
        return;
    }
    if (player < 0 || player >= 4) {
        player = 0;
    }

    mp1MgState.kind = (s8)kind;
    mp1MgState.player = (s8)player;
    mp1MgState.game = (s16)game;
    mp1MgState.active = 1;
    mp1MgState.done = 0;
    for (i = 0; i < 4; i++) {
        mp1MgState.coins[i] = 0;
        mp1SavedGroup[i] = GWPlayerCfg[i].group;
    }
    mp1GroupSaved = 1;

    if (kind == MP1MG_KIND_SPACE || game == 0x10 || game == 0x32) {
        /* 1P space game or 1v3 Bowser game: landing player is group 0, others group 1 */
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].group = (i == player) ? 0 : 1;
        }
    }

    BoardAudSeqFadeOut(0, 1000);
    HuDataDirClose(DATADIR_BOARD);
    HuDataDirClose(DATADIR_BGUEST);
    boardNo = GWBoardGet();
    if (boardNo >= 0 && boardNo < 9) {
        HuDataDirClose(boardDir[boardNo]);
    }
    HuPrcSleep(2);
    GWMGAvailSet(idx + 401);
    GWSystem.mg_next = (s16)idx;
    dir = _CheckFlag(FLAG_ID_MAKE(0, 11)) ? DATADIR_INST : (s32)mgInfoTbl[idx].data_dir;
    async = BoardDataDirReadAsync(dir);
    _SetFlag(FLAG_ID_MAKE(1, 14));
    WipeColorSet(0xFF, 0xFF, 0xFF);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, -1);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HuAudFXAllStop();
    _SetFlag(FLAG_ID_MAKE(1, 28));
    for (i = 0; i < 4; i++) {
        BoardPlayerMotionStart(i, 1, 0x40000001);
    }
    BoardDataAsyncWait(async);
    _SetFlag(FLAG_ID_MAKE(1, 4));
    BoardNextOvlSet(DLL_instdll);
    BoardFilterFadeOut(30);
}

void Mp1MgSpaceStartGame(s32 player, s32 game)
{
    Mp1MgLaunch(MP1MG_KIND_SPACE, player, game);
}

void Mp1MgSpaceStart(s32 player)
{
    s16 usable[MP1_SPACE_GAME_CNT];
    s32 cnt = 0;
    s32 i;
    s32 pick;

    for (i = 0; i < MP1_SPACE_GAME_CNT; i++) {
        if (Mp1MgOvl(mp1SpaceGames[i]) != DLL_NONE) {
            usable[cnt++] = mp1SpaceGames[i];
        }
    }
    if (cnt == 0) {
        OSReport("mp1mg: no MP1 1-player minigames installed on disc (player %d)\n", player);
        return;
    }
    pick = (s32)frandmod((u32)cnt);
    Mp1MgSpaceStartGame(player, usable[pick]);
}

void Mp1BowserMgStart(s32 kind, s32 player)
{
    s32 game;
    s32 i;

    if (kind < 0 || kind >= 4) {
        kind = MP1MG_BOWSER_BASH;
    }
    game = mp1BowserGames[kind];
    if (Mp1MgOvl(game) == DLL_NONE) {
        /* Fallback gracefully to any ported Bowser game present on disc */
        game = -1;
        for (i = 0; i < 4; i++) {
            if (Mp1MgOvl(mp1BowserGames[i]) != DLL_NONE) {
                game = mp1BowserGames[i];
                break;
            }
        }
    }
    if (game < 0) {
        OSReport("mp1mg: no MP1 Bowser minigames installed on disc (kind %d, player %d)\n", kind, player);
        return;
    }
    Mp1MgLaunch(MP1MG_KIND_BOWSER, player, game);
}

s32 Mp1MgResultTake(Mp1MgResult *out)
{
    s32 i;

    if (!mp1MgState.active || !mp1MgState.done) {
        return FALSE;
    }
    if (mp1GroupSaved) {
        for (i = 0; i < 4; i++) {
            GWPlayerCfg[i].group = mp1SavedGroup[i];
        }
        mp1GroupSaved = 0;
    }
    if (out != NULL) {
        out->kind = mp1MgState.kind;
        out->player = mp1MgState.player;
        out->game = mp1MgState.game;
        for (i = 0; i < 4; i++) {
            out->coins[i] = mp1MgState.coins[i];
        }
    }
    mp1MgState.active = 0;
    mp1MgState.done = 0;
    return TRUE;
}
