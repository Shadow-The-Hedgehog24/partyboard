/* Bowser's Magma Mountain (Mario Party 1 board 7, ROM board overlay 0x3C, space file MainFS 10/75, picture HVQ
   dir 56). MP1 thread 12-21, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay asm + C (ovl 0x59
   the road roulette at 81, 0x5A the short-cut roulette, 0x5B Bowser at 71); findings in mp1-port/boards/RESEARCH.md.
   Data: data/w47.bin (mp1-port/tools/make_w4n.py <rom> 7). In progress: scenes and models are TODOs (see each). */
#include "game/board/main.h"
#include "ext_math.h" /* v17z426: sind / cosd / atan2d are macros there (without it they were calls to missing functions) */
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp1board.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/view.h"
#include "game/board/mp6hook.h" /* boardComBranchHook */
#include "game/board/item3.h"   /* M3G_* text glyphs */
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/window.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "stdio.h"
#include "dolphin/os.h"

#define MG_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define MG_TALK 58      /* talk picture HVQ dir */
#define MG_KOOPA 72     /* end of chain 8: Koopa (func_800F826C + func_800F8494), then chain 0 [1] */
#define MG_ROAD 81      /* end of chain 5: ovl 0x59 */
#define MG_BOWSER 71    /* ovl 0x5B */
#define MG_VIEW 65      /* the eruption camera (func_800F7EB8) */
#define MG_STAR_HOST 328

/* star spots: D_800F8878 spaces, flags D_800F8868 0x46..0x4C, Toads D_800F8888 56 58 59 60 61 62 63; the order is
   one of 14 fixed orders (func_800F663C: D_800F87A4[rand8() % 14]; the third one names spot 3 twice, as in MP1) */
static const u8 mgStarPreset[14][MP1_STAR_NUM] = {
    { 3, 0, 4, 1, 5, 2, 6 }, { 4, 0, 3, 1, 5, 2, 6 }, { 3, 0, 3, 1, 5, 2, 6 }, { 4, 0, 3, 1, 6, 2, 5 },
    { 3, 1, 4, 0, 5, 2, 6 }, { 4, 1, 3, 0, 5, 2, 6 }, { 3, 1, 4, 0, 6, 2, 5 }, { 4, 1, 3, 0, 6, 2, 5 },
    { 3, 1, 4, 2, 5, 0, 6 }, { 3, 1, 4, 2, 6, 0, 5 }, { 3, 0, 4, 2, 5, 1, 6 }, { 3, 0, 4, 2, 6, 1, 5 },
    { 4, 2, 6, 0, 3, 1, 5 }, { 4, 2, 6, 1, 3, 0, 5 },
};
static const Mp1StarDef mgStar = { { 67, 74, 76, 78, 80, 69, 70 }, { 0, 1, 2, 3, 4, 5, 6 }, { 0, 0, 0, 0, 0, 0, 0 },
    mgStarPreset, 14 };

/* board_data (MP1 GwCommon.boardWork) */
#define MG_FORK (GWSystem.board_data[20])     /* boardWork[0] (+0x54): the fork being asked (ovl 0x5A picture) */
#define MG_WON (GWSystem.board_data[21])      /* boardWork[1] (+0x56): the roulette was won */
#define MG_ERUPT (GWSystem.board_data[22])    /* boardWork[2] (+0x58): rounds the eruption still lasts */
#define MG_ERUPTER (GWSystem.board_data[23])  /* boardWork[3] (+0x5A): who set it off (counts his turns) */

static const Mp1Mes mgMesTbl[] = {
#include "mp1board/magma_mes.inc"
};
#define MG_MES(id) Mp1MesGet(mgMesTbl, sizeof(mgMesTbl) / sizeof(mgMesTbl[0]), (id))

static char mgNum[8];

static void MgSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

static void MgSayNum(u32 mes, s32 n)
{
    sprintf(mgNum, "%d", n);
    BoardWinCreate(2, mes, -1);
    BoardWinInsertMesSet(PPC_MES_PTR(mgNum), 0);
    BoardWinWait();
    BoardWinKill();
}

static void MgFade(s16 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 16 * 2);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* ---- the roulette blocks (MP1 func_80041048(player, kind): kind 0 model 0xA012C at 81, kind 1 0xA012D at the
   short-cuts; func_800413B0 stops it, func_80041604 = face - 1). A human hits A, a CPU after 15 frames; then 5
   (0x5A) / 20 (0x59) frames. The two faces are taken as equally likely. TODO: the block model and its spin. ---- */
static BOOL MgBlockRoll(s32 player, s32 after)
{
    static const char help[] = M3G_A "\x10Stop";
    s32 port = GWPlayer[player].port;
    s32 t = 0;
    float size[2];
    s16 win;

    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
    win = HuWinCreate(288.0f - size[0] / 2, 400.0f - size[1] / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    while (TRUE) {
        HuPrcVSleep();
        t++;
        if (GWPlayer[player].com ? (t >= 15 * 2) : (HuPadBtnDown[port] & PAD_BUTTON_A)) {
            break;
        }
    }
    HuWinKill(win);
    HuPrcSleep(after * 2);
    Mp1SePlay(0xFF);
    HuPrcSleep(40 * 2);
    return BoardRandMod(2) != 0;
}

/* ---- the three short-cut forks (func_800F7608 / func_800F77F4, D_800F8DA8 / 8DE0 / 8E18): ways {A, B}, one of
   them through the roulette. Under 10 coins 0x1F7 and only the other way. Else the way is picked (CPU: the tree);
   the roulette way runs ovl 0x5A: 0x1F3 Try it x10 / Don't Try it / See Map; Try: -10, the block, won 0x1F4 = the
   roulette way, lost 0x1F5 = the other way; Don't: 0x1F6, the other way. ---- */
#include "mp1board/magma_com.inc"

typedef struct {
    s16 space;
    s16 way[2];
    s16 dice; /* the roulette way's index */
    const Mp1ComNode *com;
} MgFork;
static const MgFork mgFork[3] = {
    { 73, { 44, 7 }, 1, mgComFork73 },  /* chain 1 / chain 3 */
    { 75, { 20, 5 }, 0, mgComFork75 },  /* chain 5 / chain 2 */
    { 77, { 16, 35 }, 1, mgComFork77 }, /* chain 4 / chain 8 [1] */
};

static s32 MgWork(s32 k)
{
    switch (k) {
        case 0: return MG_FORK;
        case 1: return MG_WON;
        case 2: return MG_ERUPT;
        case 3: return MG_ERUPTER;
    }
    return 0;
}

static s32 MgForkOf(s32 space)
{
    s32 f;

    for (f = 0; f < 3; f++) {
        if (space == MP4(mgFork[f].space)) {
            return f;
        }
    }
    return -1;
}

static void MgForkWalk(s32 player, s32 f)
{
    s32 next[2];

    Mp3PlayerStop(player);
    MG_FORK = f;
    MG_WON = 0;
    if (BoardPlayerCoinsGet(player) < 10) {
        MgSay(MG_MES(0x1F7));
        next[0] = MP4(mgFork[f].way[mgFork[f].dice ^ 1]);
        Mp3NavLinksSet(MP4(mgFork[f].space), 1, next);
        return;
    }
    next[0] = MP4(mgFork[f].way[0]);
    next[1] = MP4(mgFork[f].way[1]);
    Mp3NavLinksSet(MP4(mgFork[f].space), 2, next);
}

static s16 MgComBranch(s32 player, s16 space)
{
    s32 f = MgForkOf(space);

    if (f < 0 || BoardPlayerCoinsGet(player) < 10) {
        return -1;
    }
    return MP4(mgFork[f].way[Mp1ComTreeRun(player, mgFork[f].com, MgWork) ? 1 : 0]);
}

static s32 MgForkPick(s32 player, s32 to)
{
    s32 f = MgForkOf(GWPlayer[player].space_curr);
    s32 other, choice;

    if (f < 0 || to != MP4(mgFork[f].way[mgFork[f].dice])) {
        return to;
    }
    other = MP4(mgFork[f].way[mgFork[f].dice ^ 1]);
    { /* scene (func_800F711C): picture 0x3E when boardWork[0] is 1 (taken as fork 1), else 0x3D; the player alone at
         (80, 0, 1520) turned to (0, 0, 840) */
        static const Vec lookAt = { 0.0f, 0.0f, 840.0f };
        static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };

        Mp3PlayerStop(player);
        Mp1PlayerSceneBegin(player, f == 1 ? 0x3E : 0x3D, &lookAt, &playerAt);
    }
    while (TRUE) {
        Mp1SePlay(0xE6);
        BoardWinCreateChoice(2, MG_MES(0x1F3), -1, 0);
        Mp1ComChoiceSet(player, 0); /* a CPU that took this way tries it */
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 2) {
            Mp1SceneMap(player);
            continue;
        }
        break;
    }
    if (choice != 0) {
        Mp1SePlay(0xE6);
        MgSay(MG_MES(0x1F6));
        Mp1PlayerSceneEnd(player);
        return other;
    }
    BoardPlayerCoinsAdd(player, -10);
    HuPrcSleep(30 * 2);
    MG_WON = MgBlockRoll(player, 5);
    Mp1SePlay(0xE6);
    if (MG_WON) {
        MgSay(MG_MES(0x1F4));
        Mp1VoicePlay(player, 0x451);
        Mp1PlayerSceneEnd(player);
        return to;
    }
    MgSay(MG_MES(0x1F5));
    Mp1VoicePlay(player, 0x44A);
    Mp1PlayerSceneEnd(player);
    return other;
}

/* ---- the road roulette at 81 (ovl 0x59, func_800F759C + func_800F75D0): 0x1F0, the block (kind 0, free);
   0 = 0x1F1 the Bowser Course (chain 6, Bowser at 71), 1 = 0x1F2 (chain 7). Scene (ovl 0x59): talk picture dir 0x3C, the
   player alone at (80, 0, 1520) turned to (0, 0, 840). ---- */
static void MgRoad(s32 player)
{
    static const Vec lookAt = { 0.0f, 0.0f, 840.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };
    s32 next[1];

    Mp3PlayerStop(player);
    Mp1PlayerSceneBegin(player, 0x3C, &lookAt, &playerAt);
    MG_FORK = 0;
    Mp1SePlay(0xE6);
    MgSay(MG_MES(0x1F0));
    MG_WON = MgBlockRoll(player, 20);
    Mp1SePlay(0xE6);
    if (MG_WON) {
        MgSay(MG_MES(0x1F2));
        Mp1VoicePlay(player, 0x451);
        next[0] = MP4(28);
    }
    else {
        MgSay(MG_MES(0x1F1));
        Mp1VoicePlay(player, 0x44A);
        next[0] = MP4(46);
    }
    Mp1PlayerSceneEnd(player);
    Mp3NavLinksSet(MP4(MG_ROAD), 1, next);
}

/* ---- Bowser at 71 (ovl 0x5B): stars but no coins 0x1EE, takes a star (sound 0x79); coins but no stars 0x1E6 takes
   up to 20; neither 0x1EA (and that's all); both 0x1E7: the Coin / Star block (func_800410E8, a CPU stops it after
   15 frames, 20 frames on): coins 0x1E9 (up to 20) / star 0x1E8. Then 0x1EF (sound 0x469). Scene: MgBowserVisit
   (talk picture, Bowser models 0xA006A.., the star flying off, model 0x25). ---- */
static void MgTakeStar(s32 player)
{
    Mp1SePlay(0x6C);
    HuPrcSleep(20 * 2);
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerStarsAdd(player, -1);
    BowserModeStarTaken(); /* Bowser Mode: it goes in his vault */
    Mp1VoicePlay(player, 0x44A);
    Mp1SePlay(0x79);
    HuPrcSleep(70 * 2);
}

static void MgTakeCoins(s32 player, s32 n)
{
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerCoinsAdd(player, -n);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(30 * 2);
}

static void MgBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 stars = GWStarsGet(player);
    s32 n = (coins < 20) ? coins : 20;

    Mp3PlayerStop(player);
    HuPrcSleep(16 * 2);
    Mp1SePlay(0x46A);
    HuPrcSleep(10 * 2);
    if (stars != 0 && coins == 0) {
        MgSay(MG_MES(0x1EE));
        MgTakeStar(player);
    }
    else if (coins != 0 && stars == 0) {
        MgSayNum(MG_MES(0x1E6), n);
        MgTakeCoins(player, n);
    }
    else if (stars == 0 && coins == 0) {
        MgSay(MG_MES(0x1EA));
        return;
    }
    else {
        MgSay(MG_MES(0x1E7));
        if (!MgBlockRoll(player, 20)) {
            MgSayNum(MG_MES(0x1E9), n);
            MgTakeCoins(player, n);
        }
        else {
            MgSay(MG_MES(0x1E8));
            MgTakeStar(player);
        }
    }
    Mp1SePlay(0x469);
    MgSay(MG_MES(0x1EF));
}

/* ovl 0x5B (BowservisitMagmaMountain, matched C): talk picture dir 0x3B; model 0x76 x1.5 at (0, 0, 840) turned
   6 degrees, Bowser (6) x1.5 at (0, 0, 1040), the player at (80, 0, 1520), Bowser and player face each other. */
static void MgBowserVisit(s32 player)
{
    static const Vec seatAt = { 0.0f, 0.0f, 840.0f };
    static const Vec bowserAt = { 0.0f, 0.0f, 1040.0f };
    static const Vec playerAt = { 80.0f, 0.0f, 1520.0f };

    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBeginEx(player, 0x3B, 1.5f, &bowserAt, &playerAt, 0x76, 1.5f, 6.0f, &seatAt);
    MgBowserVisitBody(player);
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
}

/* ---- the eruption (Happening 1 10 21 39 51, func_800F819C / func_800F7EB8): when none is on, the camera goes to
   65, Bowser's volcano erupts (model 0x56 at 79, sounds 0xE8 0xEE, rocks 0xEB 0xEC 0xED over chain 9), every blue
   space in chain 10 turns red (BoardSetSpaceTypeInChain(10, 1, 2)), 0x1ED. It lasts until the second start of his
   turns after (func_800F85EC, func_800F8664: red back to blue, 0x1EB). While on: 0x1EC. The look: MgEruptFx (flame 0x56, rocks 0x4F; simplified). ---- */
static const s16 mgChain10[] = { 0, 11, 22, 67, 33, 44, 74, 54, 55, 2, 3, 4, 7, 8, 76, 9, 12, 13, 14, 15, 16, 18, 78,
    20, 24, 80, 25, 26, 27, 46, 48, 50, 28, 29, 30, 31, 69, 32, 34, 35, 37, 70, 40, 42, 43, 45 };

static void MgChain10Types(s32 from, s32 to)
{
    s32 i, sp;

    for (i = 0; i < (s32)(sizeof(mgChain10) / sizeof(mgChain10[0])); i++) {
        sp = MP4(mgChain10[i]);
        if (BoardSpaceTypeGet(0, sp) == from) {
            BoardSpaceTypeSet(0, sp, to);
            Mp3SpaceTypeSet(sp, to); /* MP3 blue 1 / red 2 */
        }
    }
}

/* the eruption's look (simplified from func_800F7EB8): the flame 0x56 bursts out of the volcano at 79 and pulses
   (40 MP1 frames), then (sound 0xEB) the lava rocks 0x4F fly from there onto the spaces of chain 9 in arcs (30) */
static const s16 mgChain9[14] = { 48, 31, 29, 30, 50, 64, 68, 69, 28, 71, 49, 62, 32, 47 };

static void MgEruptFx(void)
{
    s16 flame = Mp1ModelCreate(0x56);
    s16 rock[14];
    Vec top, to[14], p;
    s32 i, k;

    BoardSpacePosGet(0, MP4(79), &top);
    if (flame >= 0) {
        BoardModelPosSetV(flame, &top);
    }
    for (i = 0; i <= 40 * 2; i++) {
        float sc = (i < 20) ? (2.0f * i / 20.0f) : (1.8f + 0.3f * sind(i * 24.0f));

        if (flame >= 0) {
            BoardModelScaleSet(flame, sc, sc, sc);
        }
        HuPrcVSleep();
    }
    Mp1SePlay(0xEB);
    for (k = 0; k < 14; k++) {
        rock[k] = Mp1ModelCreate(0x4F);
        BoardSpacePosGet(0, MP4(mgChain9[k]), &to[k]);
    }
    for (i = 0; i <= 30 * 2; i++) {
        float t = i / (30.0f * 2);

        for (k = 0; k < 14; k++) {
            if (rock[k] < 0) {
                continue;
            }
            p.x = top.x + (to[k].x - top.x) * t;
            p.y = top.y + (to[k].y - top.y) * t + 600.0f * 4.0f * t * (1.0f - t);
            p.z = top.z + (to[k].z - top.z) * t;
            BoardModelPosSetV(rock[k], &p);
        }
        if (flame >= 0) {
            BoardModelScaleSet(flame, 2.0f * (1.0f - t), 2.0f * (1.0f - t), 2.0f * (1.0f - t));
        }
        HuPrcVSleep();
    }
    HuPrcSleep(10 * 2);
    for (k = 0; k < 14; k++) {
        if (rock[k] >= 0) {
            BoardModelKill(rock[k]);
        }
    }
    if (flame >= 0) {
        BoardModelKill(flame);
    }
}

static void MgEruption(s32 player)
{
    Mp3PlayerStop(player);
    if (MG_ERUPT != 0) {
        MgSay(MG_MES(0x1EC));
        return;
    }
    MgFade(WIPE_MODE_OUT);
    BowserModePieceHide(1); /* Bowser Mode: one Bowser in the picture */
    BoardCameraTargetSpaceSet(MP4(MG_VIEW));
    BoardCameraMotionWait();
    MgFade(WIPE_MODE_IN);
    Mp1SePlay(0xE8);
    Mp1SePlay(0xEE);
    MgEruptFx();
    Mp1SePlay(0xEC);
    MgChain10Types(1, 2);
    Mp1SePlay(0xED);
    HuPrcSleep(60 * 2);
    MgSay(MG_MES(0x1ED));
    MG_ERUPTER = player;
    MG_ERUPT = 2;
    MgFade(WIPE_MODE_OUT);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    BowserModePieceHide(0);
    MgFade(WIPE_MODE_IN);
    HuPrcSleep(15 * 2);
}

static void MgTurn(s32 player)
{
    if (MG_ERUPT == 0 || player != MG_ERUPTER) {
        return;
    }
    if (--MG_ERUPT != 0) {
        return;
    }
    MgChain10Types(2, 1);
    MgSay(MG_MES(0x1EB));
}

static s32 MgWalk(s32 player, s32 space, s32 back)
{
    s32 f = MgForkOf(space);

    if (Mp1StarSpotKind(space) == 1) { /* func_800F84FC: ovl 0x44 */
        Mp1StarBuy(player, MG_STAR_HOST);
        return 1;
    }
    if (f >= 0) {
        MgForkWalk(player, f);
        return 0;
    }
    if (space == MP4(MG_ROAD)) {
        MgRoad(player);
        return 0;
    }
    if (space == MP4(MG_BOWSER)) { /* func_800F799C: ovl 0x5B */
        MgBowserVisit(player);
        return 0;
    }
    if (space == MP4(MG_KOOPA)) { /* func_800F8494 (laps, ovl 0x5F) */
        Mp1KoopaPass(player, MG_TALK);
        return 0;
    }
    return 0;
}

static BOOL MgLand(s32 player, s32 space)
{
    switch (space - 1) {
        case 1:
        case 10:
        case 21:
        case 39:
        case 51:
            MgEruption(player);
            return TRUE;
    }
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, MG_TALK);
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* old star spots: Chance Time (func_800F8560) */
}

static const Mp3BoardDef mgDef = { NULL, MgWalk, MgLand, Mp1StarNext, NULL, NULL, MgForkPick, Mp1StarShow };

static const Mp1Place mgPlaces[] = {
    { 0x3B, 65, -1, 1.0f, 0.0f },
    { 0x39, 57, -1, 1.0f, 0.0f },
    { 0x6A, 64, -1, 0.6f, 100.0f },
};

void Mp1MagmaCreate(void)
{
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* Entrypoint 1 (func_800F6E80) */
        MG_FORK = 0;
        MG_WON = 0;
        MG_ERUPT = 0;
        MG_ERUPTER = 0;
    }
    BoardSpaceInit(MG_FILE(0));
    Mp1StarInit(&mgStar);
    Mp3BoardCreate(&mgDef);
    Mp1PlacesCreate(mgPlaces, sizeof(mgPlaces) / sizeof(mgPlaces[0]));
    Mp1StarTypesApply();
    if (MG_ERUPT != 0) { /* func_800F6F08 */
        MgChain10Types(1, 2);
    }
    Mp3TurnHookSet(MgTurn);
    boardComBranchHook = MgComBranch;
}

void Mp1MagmaDestroy(void)
{
    boardComBranchHook = NULL;
    Mp3TurnHookSet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
