/* Eternal Star (Mario Party 1 board 8, ROM board overlay 0x3D, space file MainFS 10/76, picture HVQ dir 68).
   MP1 thread 12-21, ported from the MP1 decomp (github.com/mariopartyrd/marioparty): src/overlays/ovl_3D_EternalStar
   (C) + ovl 0x5C Happening, 0x5D Bowser at the centre, 0x5E the Baby Bowser star battle; findings in
   mp1-port/boards/RESEARCH.md. Data: data/w48.bin (mp1-port/tools/make_w4n.py <rom> 8). In progress: scenes and
   models are TODOs (see each).

   The board: twelve Warp Machines (invisible spaces D_800F8F08) send the player on to another course part; where each
   one sends is one of three Warp Courses (boardWork[15], D_800F8ED8). Seven Baby Bowsers each hold a Star at once
   (spots 85 .. 79, flags 0x46 .. 0x4C): bet 20 coins, beat his number and the Star is yours (the spot turns into a
   Chance Space). After all seven the Baby Bowsers come back. Bowser at 87 takes a Star or 20 coins, sends the player
   back to the start and changes the Warp Course. No Koopa (no start bonus). MP4's own Star is hidden
   (GWBoardStarHiddenCheck): no star platform, no star scene on the star spots. */
#include "game/board/main.h"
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
#include "ext_math.h"
#include "stdio.h"
#include "dolphin/os.h"

#define ES_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define ES_TALK 71     /* talk picture HVQ dir */
#define ES_START 65    /* chain 18 [65, 10, 20, 89] */
#define ES_BACK 10     /* chain 18 [1]: where Bowser and the Happening send players */
#define ES_BOWSER 87   /* chain 17 [78, 87]: ovl 0x5D */
#define ES_BOWSER_EXIT 93 /* chain 19 [93, 10] */
#define ES_BOO 86      /* chain 16 [76, 86, 75]: func_800F89FC, ovl 0x65 (only without board flag 0xF) */

/* board_data (MP1 GwCommon.boardWork) */
#define ES_WARP_LO (GWSystem.board_data[20])  /* boardWork[0 .. 7]: Warp Machine i was used (bits) */
#define ES_WARP_HI (GWSystem.board_data[21])  /* boardWork[8 .. 11] */
#define ES_COURSE (GWSystem.board_data[22])   /* boardWork[15]: the Warp Course, 0 .. 2 */
#define ES_TAKEN (GWSystem.board_data[23])    /* flags 0x46 .. 0x4C: the Star at spot i was won (bits) */
#define ES_SHOW (GWSystem.board_data[24])     /* 1: the Baby Bowsers' scene (func_800F6BD8) is still to come */

static const Mp1Mes esMesTbl[] = {
#include "mp1board/eternal_mes.inc"
};
#define ES_MES(id) Mp1MesGet(esMesTbl, sizeof(esMesTbl) / sizeof(esMesTbl[0]), (id))

static char esNum[8];

static void EsSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

static void EsFade(s16 mode, s32 frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, frames * 2);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* ---- the seven star spots (D_800F8BD0 spaces, D_800F8BC0 flags 0x46 .. 0x4C, Baby Bowsers (model 0x79) at
   D_800F8BF8 1 9 8 7 6 5 4 turned by D_800F8C18) ---- */
static const s16 esSpot[MP1_STAR_NUM] = { 85, 84, 83, 82, 81, 80, 79 };
static s16 esBabyMdl[MP1_STAR_NUM] = { -1, -1, -1, -1, -1, -1, -1 }; /* func_800F709C: model 0x79 on D_800F8BF8 */
static const u8 esBabySpace[MP1_STAR_NUM] = { 1, 9, 8, 7, 6, 5, 4 };

static s32 EsSpotOf(s32 space)
{
    s32 i;

    for (i = 0; i < MP1_STAR_NUM; i++) {
        if (MP4(esSpot[i]) == space) {
            return i;
        }
    }
    return -1;
}

static BOOL EsBought(s32 spot)
{
    return (ES_TAKEN & (1 << spot)) != 0;
}

/* func_800F671C: a spot whose Star was won is a Chance Space, the rest MP1 star spaces (MP4 type 8: the CPUs' path
   search heads for them, com_path.c) */
static void EsTypesApply(void)
{
    s32 i;

    for (i = 0; i < MP1_STAR_NUM; i++) {
        BoardSpaceTypeSet(0, MP4(esSpot[i]), EsBought(i) ? MP3_MP4TYPE_CHANCE : 8);
        /* func_800F719C: a Baby Bowser stands on his host space while his Star is not won */
        if (EsBought(i) && esBabyMdl[i] >= 0) {
            BoardModelKill(esBabyMdl[i]);
            esBabyMdl[i] = -1;
        } else if (!EsBought(i) && esBabyMdl[i] < 0) {
            esBabyMdl[i] = Mp1ModelAt(0x79, MP4(esBabySpace[i]), 0.0f);
        }
    }
}

static const Mp1Place esPlaces[] = {
    { 0x6A, 0, -1, 0.6f, 100.0f }, /* func_800F7224 (D_800F8C34) */
    { 0x3B, 2, -1, 1.0f, 0.0f },   /* func_800F736C: Bowser */
};

/* func_800F6BD8 (board entry 2, after the 7th Star with flag 0x44): Bowser's picture (model 0x7B, sound 0xF0)
   0x4EE + 0x4EF the first time, 0x4F0 + 0x4F1 when the Baby Bowsers come back (music 0x30). MP1 shows model 0x7B in a
   window (func_800F68E4); here the camera goes to Bowser on his space 2 (model 0x3B) for the talk. */
static void EsBabySceneBody(void)
{
    BOOL again = (MP1_FLAGS & MP1_FLAG_ALLUSED) != 0;

    ES_SHOW = 0;
    BowserModePieceHide(1); /* Bowser Mode: one Bowser in the picture */
    BoardCameraTargetSpaceSet(MP4(2));
    BoardCameraMotionWait();
    Mp1SePlay(0xF0);
    EsSay(ES_MES(again ? 0x4F0 : 0x4EE));
    EsSay(ES_MES(again ? 0x4F1 : 0x4EF));
    BowserModePieceHide(0);
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
}

static void EsBabyScene(void)
{
    Mp1MusEvent(MP1_MUS_BABY, -1);
    EsBabySceneBody();
    Mp1MusEventEnd();
}

/* ---- ovl 0x5E, the star battle (passing an untaken spot, func_800F8A30). 99 Stars: 0x207. Under 20 coins: 0x200.
   Else 0x201 Bet x20 / Don't (0x202) / See Map (the CPU always bets). Bet: -20, 0x203; the player's block has only
   8 9 10 (func_800415CC rand % 3 + 8), Baby Bowser's any of 1 .. 10 but the player's (rand8() % 10 + 1); A stops a
   block (the CPU after 15 frames). Higher number wins: 0x206 and the Star (sounds 0x474, 0x443), the spot's flag
   (func_8004D8A4) and one more Star gone; else 0x204 (no Stars) or 0x205 and Baby Bowser takes one (0x474). ---- */
static s32 EsBlock(s32 player, BOOL human, s32 num)
{
    static const char help[] = M3G_A "\x10Stop";
    s32 port = GWPlayer[player].port;
    s32 t = 0;
    float size[2];
    s16 win = -1;

    if (human) {
        HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
        win = HuWinCreate(288.0f - size[0] / 2, 400.0f - size[1] / 2, size[0], size[1], 0);
        HuWinMesSpeedSet(win, 0);
        HuWinMesSet(win, PPC_MES_PTR(help));
    }
    while (TRUE) {
        HuPrcVSleep();
        t++;
        if (!human || GWPlayer[player].com ? (t >= 15 * 2) : (HuPadBtnDown[port] & PAD_BUTTON_A)) {
            break;
        }
    }
    if (win >= 0) {
        HuWinKill(win);
    }
    Mp1SePlay(0xFF); /* TODO: the number block (func_80040780 / func_800413B0) over the hitter's head */
    sprintf(esNum, "%d", num);
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(esNum));
    win = HuWinCreate(288.0f - size[0] / 2, 120.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(esNum));
    HuPrcSleep(40 * 2);
    HuWinKill(win);
    return num;
}

/* the scene (func_800F7B0C..): picture dir 71, Baby Bowser 0x78 x1.5 at (-115, 0, 1120), the player at (115, 0, 1520) */
static Vec esBabyAt = { -115.0f, 0.0f, 1120.0f };
static Vec esPlayerAt = { 115.0f, 0.0f, 1520.0f };

static void EsStarWon(s32 player)
{
    Mp1StarArcTo(&esBabyAt, &esPlayerAt);
    Mp1SePlay(0x474);
    BoardPlayerStarsAdd(player, 1);
    Mp1VoicePlay(player, 0x443);
    HuPrcSleep(48 * 2);
}

static void EsStarWonApply(s32 spot)
{
    ES_TAKEN |= (1 << spot);
    if (++MP1_STAR_CUR >= MP1_STAR_NUM) { /* func_800F66C8 (next load, flag 0x4E): flag 0x44, all spots again */
        MP1_STAR_CUR = 0;
        MP1_FLAGS |= MP1_FLAG_ALLUSED;
        ES_TAKEN = 0;
        ES_SHOW = 1;
    }
    EsTypesApply();
    if (ES_SHOW) {
        EsBabyScene();
    }
}

static BOOL EsStarBattleBody(s32 player, s32 spot);

static void EsStarBattle(s32 player, s32 spot)
{
    BOOL won;

    Mp3PlayerStop(player);
    Mp1EventSceneBeginDark(player, 71, &esPlayerAt, &esBabyAt);
    Mp1EventModel(0x78, esBabyAt.x, esBabyAt.y, esBabyAt.z, Mp1AngleTo(&esBabyAt, &esPlayerAt), 1.5f);
    Mp1SceneFadeIn();
    won = EsStarBattleBody(player, spot);
    Mp1EventSceneEnd(player);
    if (won) {
        EsStarWonApply(spot);
    }
}

static BOOL EsStarBattleBody(s32 player, s32 spot)
{
    s32 choice, mine, his;

    Mp1SePlay(0xF0);
    if (GWStarsGet(player) >= 99) {
        EsSay(ES_MES(0x207));
        return FALSE;
    }
    if (BoardPlayerCoinsGet(player) < 20) {
        EsSay(ES_MES(0x200));
        return FALSE;
    }
    while (TRUE) {
        BoardWinCreateChoice(2, ES_MES(0x201), -1, 0);
        Mp1ComChoiceSet(player, 0); /* func_800F66D8: the CPU bets */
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
        EsSay(ES_MES(0x202));
        return FALSE;
    }
    BoardPlayerCoinsAdd(player, -20);
    HuPrcSleep(30 * 2);
    EsSay(ES_MES(0x203));
    mine = EsBlock(player, TRUE, 8 + BoardRandMod(3));
    do {
        his = BoardRandMod(10) + 1;
    } while (his == mine);
    EsBlock(player, FALSE, his);
    if (mine > his) {
        EsSay(ES_MES(0x206));
        EsStarWon(player);
        return TRUE;
    }
    else if (GWStarsGet(player) == 0) {
        EsSay(ES_MES(0x204));
    }
    else {
        EsSay(ES_MES(0x205));
        Mp1StarArcTo(&esPlayerAt, &esBabyAt);
        Mp1SePlay(0x474);
        BoardPlayerStarsAdd(player, -1);
        BowserModeStarTaken(); /* Bowser Mode: it goes in his vault */
        HuPrcSleep(48 * 2);
    }
    return FALSE;
}

/* ---- the Warp Machines (func_800F8130): passing machine i marks boardWork[i] and sends the player to the first space
   of chain D_800F8ED8[i][course]; func_800F7F7C: the player fades into a silhouette (model 0x4C burst, sound 0x47),
   flies there unseen (func_8004D648, speed 25) and fades back in (0x47). Set as data links (all three courses); the
   walk keeps the course's one, the step is the flight. ---- */
static const s16 esWarp[12] = { 66, 77, 68, 69, 73, 74, 98, 99, 94, 95, 96, 75 };
static const s16 esWarpTo[12][3] = { /* first spaces of chains 2 13 5 10 19 6 20 17 16 */
    { 70, 70, 70 }, { 88, 88, 88 }, { 71, 67, 93 }, { 93, 71, 72 }, { 67, 97, 78 }, { 76, 93, 67 },
    { 97, 76, 97 }, { 78, 78, 76 }, { 93, 72, 71 }, { 72, 93, 93 }, { 93, 93, 93 }, { 93, 93, 93 },
};

static s32 EsWarpOf(s32 space)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (MP4(esWarp[i]) == space) {
            return i;
        }
    }
    return -1;
}

static BOOL EsWarpUsed(s32 i)
{
    return (i < 8) ? (ES_WARP_LO & (1 << i)) != 0 : (ES_WARP_HI & (1 << (i - 8))) != 0;
}

static void EsWarpWalk(s32 space, s32 i)
{
    s32 next[1];

    if (i < 8) {
        ES_WARP_LO |= (1 << i);
    }
    else {
        ES_WARP_HI |= (1 << (i - 8));
    }
    next[0] = MP4(esWarpTo[i][ES_COURSE % 3]);
    Mp3NavLinksSet(space, 1, next);
}

/* func_800F7F7C: the flight itself */
static void EsWarpFly(s32 player, s32 to)
{
    s16 mdl = BoardPlayerModelGet(player);
    Vec from, at, pos;
    float dist;
    s32 i, n;

    Mp3PlayerStop(player);
    Mp1SePlay(0x47); /* TODO: the silhouette cross-fade (func_800F7EE0) and the burst model 0x4C */
    HuPrcSleep(32 * 2);
    BoardModelVisibilitySet(mdl, 0);
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, to, &at);
    dist = VECDistance(&from, &at);
    n = (s32)(dist / (25.0f * 5 / 2)); /* 25 MP1 units a frame at 30 = 62.5 MP4 units at 60 */
    if (n < 1) {
        n = 1;
    }
    for (i = 1; i <= n; i++) {
        float t = (float)i / n;

        pos.x = from.x + (at.x - from.x) * t;
        pos.y = from.y + (at.y - from.y) * t;
        pos.z = from.z + (at.z - from.z) * t;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &at);
    Mp1SePlay(0x47);
    BoardModelVisibilitySet(mdl, 1);
    HuPrcSleep(32 * 2); /* func_800F7E78 */
}

/* ---- the CPU at the five forks (func_800F87E4: DirectionPrompt, RunDecisionTree = Down presses): {option 0, 1} ----
   89 D_800F8F68 {39 chain 1, 62 chain 0}, 92 D_800F8F8C {41 chain 3, 38 chain 4}, 53 D_800F8FB0 {73 chain 9, 54 chain 8},
   91 D_800F8FD4 {99 chain 12, 31 chain 11}, 90 D_800F8FF8 {16 chain 15, 15 chain 14}. The trees (D_800F8DDC ..) call
   func_800F7B6C .. func_800F7C3C: two checks of the warps used, the course and the Stars won pick one of 16 small
   rank trees (D_800F8D6C). */
#include "mp1board/eternal_com.inc"

static s32 esComPlayer;

static BOOL EsFlag(s32 flag) /* MP1 flags 0x46 .. 0x4C */
{
    return EsBought(flag - 0x46);
}

static s32 EsW(s32 i) /* GwCommon.boardWork[i] */
{
    return EsWarpUsed(i) ? 1 : 0;
}

static s32 EsCheck0(void) /* func_800F775C */
{
    return (EsW(0) && !EsFlag(0x48)) ? 0 : 1;
}

static s32 EsCheck1(void) /* func_800F7794 */
{
    return (EsW(1) && !EsFlag(0x4C)) ? 0 : 1;
}

static s32 EsCheck2(void) /* func_800F77CC */
{
    if (EsW(2)) {
        switch (ES_COURSE) {
            case 0: if (!EsFlag(0x46) || !EsFlag(0x47)) return 0; break;
            case 1: if (!EsFlag(0x49) || !EsFlag(0x4A)) return 0; break;
            default: return 2;
        }
    }
    return 1;
}

static s32 EsCheck3(void) /* func_800F784C */
{
    if (EsW(3)) {
        switch (ES_COURSE) {
            case 0: return 2;
            case 1: if (!EsFlag(0x46) || !EsFlag(0x47)) return 0; break;
            case 2: if (!EsFlag(0x46)) return 0; break;
        }
    }
    return 1;
}

static s32 EsCheck4(void) /* func_800F78CC */
{
    if (EsW(4)) {
        switch (ES_COURSE) {
            case 0: if (!EsFlag(0x49) || !EsFlag(0x4A)) return 0; break;
            case 1: if (!EsFlag(0x4B)) return 0; break;
        }
    }
    return 1;
}

static s32 EsCheck5(void) /* func_800F7934 */
{
    if (EsW(5)) {
        switch (ES_COURSE) {
            case 0: return 3;
            case 1: return 2;
            case 2: if (!EsFlag(0x49) || !EsFlag(0x4A)) return 0; break;
        }
    }
    return 1;
}

static s32 EsCheck6(void) /* func_800F79BC */
{
    if (EsW(6)) {
        switch (ES_COURSE) {
            case 0: if (!EsFlag(0x4B)) return 0; break;
            case 2: if (!EsFlag(0x4B)) return 0; break;
            case 1: return 3;
        }
    }
    return 1;
}

static s32 EsCheck7(void) /* func_800F7A2C */
{
    return (EsW(7) && ES_COURSE == 2) ? 3 : 1;
}

static s32 EsCheck8(void) /* func_800F7A60 */
{
    if (EsW(8)) {
        switch (ES_COURSE) {
            case 0: return 2;
            case 1: if (!EsFlag(0x46)) return 0; break;
            case 2: if (!EsFlag(0x46) || !EsFlag(0x47)) return 0; break;
        }
    }
    return 1;
}

static s32 EsCheck9(void) /* func_800F7AE8 */
{
    if (EsW(9)) {
        if (ES_COURSE == 0) {
            if (!EsFlag(0x46)) {
                return 0;
            }
        }
        else {
            return 2;
        }
    }
    return 1;
}

/* D_800F8D6C: [(a & 3) << 2 | (b & 3)] = a tree, some answers turned round (^ 1) */
typedef struct {
    const Mp1ComNode *tree;
    s32 flip;
} EsPick;
static const EsPick esPick[16] = {
    { esComD60, 0 }, { esComC40, 0 }, { esComC70, 0 }, { esComCA0, 0 },
    { esComC40, 1 }, { esComD60, 0 }, { esComCD0, 0 }, { esComD00, 0 },
    { esComC70, 1 }, { esComCD0, 1 }, { esComD60, 0 }, { esComD30, 0 },
    { esComCA0, 1 }, { esComD00, 1 }, { esComD30, 1 }, { esComD60, 0 },
};

static BOOL EsPickRun(s32 a, s32 b) /* func_800F7B30 */
{
    const EsPick *p = &esPick[((a & 3) << 2) | (b & 3)];

    return (Mp1ComTreeRun(esComPlayer, p->tree, NULL) ^ p->flip) != 0;
}

static BOOL EsCom_800F7B6C(void) { return EsPickRun(EsCheck0(), EsCheck1()); }
static BOOL EsCom_800F7BA0(void) { return EsPickRun(EsCheck3(), EsCheck2()); }
static BOOL EsCom_800F7BD4(void) { return EsPickRun(EsCheck4(), EsCheck5()); }
static BOOL EsCom_800F7C08(void) { return EsPickRun(EsCheck7(), EsCheck6()); }
static BOOL EsCom_800F7C3C(void) { return EsPickRun(EsCheck9(), EsCheck8()); }

typedef struct {
    s16 space;
    s16 way[2];
    const Mp1ComNode *com;
} EsSplit;
static const EsSplit esSplit[5] = {
    { 89, { 39, 62 }, esComSplit89 },
    { 92, { 41, 38 }, esComSplit92 },
    { 53, { 73, 54 }, esComSplit53 },
    { 91, { 99, 31 }, esComSplit91 },
    { 90, { 16, 15 }, esComSplit90 },
};

static s16 EsComBranch(s32 player, s16 space)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (space == MP4(esSplit[i].space)) {
            esComPlayer = player;
            return MP4(esSplit[i].way[Mp1ComTreeRun(player, esSplit[i].com, NULL) ? 1 : 0]);
        }
    }
    return -1;
}

/* ---- a player put on a space (SetPlayerOntoChain): position, the way back, the links on ---- */
static void EsPlace(s32 player, s32 space, s32 back)
{
    Vec pos;

    BoardSpacePosGet(0, space, &pos);
    BoardPlayerPosSetV(player, &pos);
    GWPlayer[player].space_prev = back;
    GWPlayer[player].space_curr = space;
    Mp3NavBackSet(player, back);
    Mp3NavApply(space, back);
}

/* ---- Bowser at 87 (func_800F8240: flag 0x4F, ovl 0x5D). In MP1's talk scene (the board's talk picture, Bowser model
   6 x1.5, sound 0x46A). Stars: 0x1F8, he takes one (sounds 0x6C, 0x79, the star model 0x25 circling up, 0x9E), 0x1F9
   (0x469). No coins: 0x1FB. Else 0x1FA with min(20, coins), takes them (0x6C), 0x1F9 (0x469). Back on the board
   Bowser (model 0x3B at space 2) jumps (0x4D, func_800F73F0). func_800F8298 (after): the player warps to 93, walks
   onto 10 (15 frames), turns -90 / +170 / -80, the Warp Course changes to another one (rand8() % 3), the warps used
   are forgotten (func_800F7F4C), and Bowser says 0x1FD / 0x1FE / 0x1FF. Bowser's motions and the star circling up as ovl 0x5D. ---- */
static void EsBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 n, old;
    Vec rot;

    Mp3PlayerStop(player);
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x46A);
    if (GWStarsGet(player) != 0) {
        EsSay(ES_MES(0x1F8));
        Mp1HostMotion(3); /* func_8004F4D4(bowser, 3, 0): he grabs it */
        HuPrcSleep(20 * 2);
        Mp1SePlay(0x6C);
        Mp1SePlay(0x79);
        BoardPlayerStarsAdd(player, -1);
        BowserModeStarTaken(); /* Bowser Mode: it goes in his vault */
        {
            /* ovl 0x5D: the star 0x25 (x0.5) starts 200 over Bowser and circles up (radius 7, 5 degrees and half a
               unit up per step, turning 10 degrees, steps 0..350 by 5); at step 75 Bowser laughs (sound 0x9E) */
            static const Vec bowserAt = { -115.0f, 0.0f, 1120.0f };
            s16 star = Mp1ModelCreate(0x25);
            Vec p;
            s32 k;

            if (star >= 0) {
                BoardModelScaleSet(star, 0.5f, 0.5f, 0.5f);
            }
            for (k = 0; k < 0x15F; k += 5) {
                if (star >= 0) {
                    p.x = bowserAt.x + sind(k * 5.0f) * 7.0f;
                    p.y = bowserAt.y + 200.0f + k / 2 + MP1_SCENE_Y;
                    p.z = bowserAt.z + cosd(k * 5.0f) * 7.0f;
                    BoardModelPosSetV(star, &p);
                    BoardModelRotYSet(star, k * 2.0f);
                }
                HuPrcVSleep();
                HuPrcVSleep();
                if (k == 0x4B) {
                    Mp1HostMotion(1); /* MBMotionSet(bowser, 1): the laugh */
                    Mp1SePlay(0x9E);
                }
            }
            if (star >= 0) {
                BoardModelKill(star);
            }
        }
        Mp1SePlay(0x469);
        EsSay(ES_MES(0x1F9));
        Mp1HostMotion(2);
    }
    else if (coins == 0) {
        EsSay(ES_MES(0x1FB));
        Mp1HostMotion(2);
    }
    else {
        n = (coins < 20) ? coins : 20;
        sprintf(esNum, "%d", n);
        BoardWinCreate(2, ES_MES(0x1FA), -1);
        BoardWinInsertMesSet(PPC_MES_PTR(esNum), 0);
        BoardWinWait();
        BoardWinKill();
        Mp1HostMotion(3);
        Mp1SePlay(0x6C);
        BoardPlayerCoinsAdd(player, -n);
        Mp1VoicePlay(player, 0x44A);
        HuPrcSleep(30 * 2);
        Mp1HostMotion(1);
        HuPrcSleep(30 * 2);
        Mp1SePlay(0x469);
        EsSay(ES_MES(0x1F9));
        Mp1HostMotion(2);
    }
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player); /* back on the board: Bowser jumps, the player warps */
    Mp1SePlay(0x4D);
    HuPrcSleep(50 * 2);
    EsWarpFly(player, MP4(ES_BOWSER_EXIT));
    EsPlace(player, MP4(ES_BOWSER_EXIT), MP4(ES_BOWSER));
    {
        Vec from, to, pos;
        s32 i;

        BoardPlayerPosGet(player, &from);
        BoardSpacePosGet(0, MP4(ES_BACK), &to);
        BoardPlayerRotYSet(player, Mp1AngleTo(&from, &to));
        for (i = 1; i <= 15 * 2; i++) {
            float t = i / (15.0f * 2);

            pos.x = from.x + (to.x - from.x) * t;
            pos.y = from.y + (to.y - from.y) * t;
            pos.z = from.z + (to.z - from.z) * t;
            BoardPlayerPosSetV(player, &pos);
            HuPrcVSleep();
        }
    }
    EsPlace(player, MP4(ES_BACK), MP4(ES_START));
    BoardCameraTargetPlayerSet(player);
    HuPrcSleep(15 * 2);
    BoardPlayerRotGet(player, &rot);
    BoardPlayerRotYSet(player, rot.y - 90.0f);
    HuPrcSleep(4 * 2);
    BoardPlayerRotYSet(player, rot.y + 80.0f);
    HuPrcSleep(8 * 2);
    BoardPlayerRotYSet(player, rot.y);
    HuPrcSleep(4 * 2);
    old = ES_COURSE;
    do {
        ES_COURSE = BoardRandMod(3);
    } while (ES_COURSE == old);
    ES_WARP_LO = 0;
    ES_WARP_HI = 0;
    EsSay(ES_MES(0x1FD + ES_COURSE));
}

static void EsBowserVisit(s32 player)
{
    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBegin(player, 70, -1, NULL);
    EsBowserVisitBody(player); /* ends the scene itself after the talk */
    Mp1MusEventEnd();
}

/* ---- Happening 42 52 14 26 (func_800F8514, ovl 0x5C): Bowser (talk picture, sound 0x46A) 0x208, sound 0x71, every
   player back on 10 (chain 18 [1]); func_800F8588: the current player fades in, then the others (x0.7), sound 0x47.
   Scene (func_800F6824): picture dir 70, Bowser 6 x1.5 at (0, 0, 1320), no player. TODO: the fade-ins. ---- */
static void EsHappening(s32 player)
{
    static Vec hideAt = { 0.0f, 0.0f, -20000.0f };
    static Vec bowserAt = { 0.0f, 0.0f, 1320.0f };
    s32 i;

    Mp3PlayerStop(player);
    Mp1EventSceneBeginDark(player, 70, &hideAt, &bowserAt);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    Mp1EventModel(6, bowserAt.x, bowserAt.y, bowserAt.z, 0.0f, 1.5f);
    Mp1SceneFadeIn();
    HuPrcSleep(16 * 2);
    Mp1SePlay(0x46A);
    EsSay(ES_MES(0x208));
    Mp1SePlay(0x71);
    HuPrcSleep(30 * 2);
    for (i = 0; i < 4; i++) { /* off the picture: nobody sees them move */
        EsPlace(i, MP4(ES_BACK), MP4(ES_START));
        BoardPlayerIdleSet(i);
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    Mp1EventSceneEnd(player);
    Mp1SePlay(0x47);
    HuPrcSleep(40 * 2);
    Mp1SePlay(0x47);
    HuPrcSleep(40 * 2);
}

static s32 EsWalk(s32 player, s32 space, s32 back)
{
    s32 i;

    if ((i = EsSpotOf(space)) >= 0) { /* func_800F8A30 */
        if (!EsBought(i)) {
            EsStarBattle(player, i);
        }
        return 0;
    }
    if ((i = EsWarpOf(space)) >= 0) {
        EsWarpWalk(space, i);
        return 0;
    }
    if (space == MP4(ES_BOWSER)) {
        EsBowserVisit(player);
        return 1; /* the player is on 10 now (chain 18 [1]) and walks on from there */
    }
    if (space == MP4(ES_BOO)) {
        Mp1BooExec(player);
        return 0;
    }
    return 0;
}

static BOOL EsStep(s32 player, s32 to)
{
    if (EsWarpOf(GWPlayer[player].space_curr) >= 0) {
        EsWarpFly(player, to);
        return TRUE;
    }
    return FALSE;
}

static BOOL EsLand(s32 player, s32 space)
{
    switch (space - 1) {
        case 42:
        case 52:
        case 14:
        case 26:
            EsHappening(player);
            return TRUE;
    }
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, ES_TALK);
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* won spots: Chance Time (func_800F8A94) */
}

static s32 EsStarNext(s32 placed)
{
    return 0;
}

static BOOL EsStarShow(s32 player)
{
    return TRUE; /* MP4's Star is hidden here (GWBoardStarHiddenCheck); the Baby Bowsers' scene is EsBabyScene */
}

/* every turn: the spot types again (space.c may have put MP4's star type on spot 0), the scene once at the start */
static void EsTurn(s32 player)
{
    EsTypesApply();
    if (ES_SHOW) {
        EsBabyScene();
    }
}

static const Mp3BoardDef esDef = { NULL, EsWalk, EsLand, EsStarNext, NULL, EsStep, NULL, EsStarShow };

void Mp1EternalCreate(void)
{
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* InitBoard: course rand8() % 3, flags 0x46 .. 0x4C clear, boardWork 0 .. 11 */
        ES_WARP_LO = 0;
        ES_WARP_HI = 0;
        ES_COURSE = BoardRandMod(3);
        ES_TAKEN = 0;
        ES_SHOW = 1;
    }
    BoardSpaceInit(ES_FILE(0));
    Mp1StarInit(NULL);
    Mp3BoardCreate(&esDef);
    EsTypesApply();
    mp1StarBoughtHook = EsBought;
    boardComBranchHook = EsComBranch;
    Mp3TurnHookSet(EsTurn);
    Mp1PlacesCreate(esPlaces, sizeof(esPlaces) / sizeof(esPlaces[0]));
}

void Mp1EternalDestroy(void)
{
    s32 k;

    for (k = 0; k < MP1_STAR_NUM; k++) {
        if (esBabyMdl[k] >= 0) {
            BoardModelKill(esBabyMdl[k]);
            esBabyMdl[k] = -1;
        }
    }
    Mp3TurnHookSet(NULL);
    boardComBranchHook = NULL;
    mp1StarBoughtHook = NULL;
    Mp3BoardKill();
    BoardSpaceDestroy();
}
