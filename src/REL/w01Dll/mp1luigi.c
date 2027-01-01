/* Luigi's Engine Room (Mario Party 1 board 5, ROM board overlay 0x3A, space file MainFS 10/73, picture HVQ dir 39).
   MP1 thread 12-21, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay asm + C (ovl 0x54
   Bowser's coin Mecha, 0x55 the door guys); findings in mp1-port/boards/RESEARCH.md. Data: data/w45.bin
   (mp1-port/tools/make_w4n.py <rom> 5). In progress: scenes and models are TODOs (see each). */
#include "game/board/main.h"
#include "ext_math.h" /* v17z426: sind / cosd / atan2d are macros there (without it they were calls to missing functions) */
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp1board.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/view.h"
#include "game/board/mp6hook.h" /* boardComBranchHook */
#include "game/board/item3.h" /* M3G_* text glyphs */
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "stdio.h"
#include "dolphin/os.h"

#define LU_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define LU_TALK 41    /* talk picture HVQ dir (ovl 0x55 LoadBackgroundIndex(41)) */
#define LU_KOOPA 94   /* end of chain 5: Koopa (func_800F8B48 + func_800F8D70), then chain 8 [1] */
#define LU_BOO 105
#define LU_BOWSER 96  /* ovl 0x54 */
#define LU_DOOR_HUB 103 /* the camera looks here while the doors move (func_800F917C / 9260) */
#define LU_STAR_HOST 314

/* star spots: D_800F9540 spaces, D_800F9510 order, D_800F9520 keep (Toads at D_800F9550 88 90 71 73 92 89 91,
   model 0x3A; their flags D_800F9530 = 0x46..0x4C) */
static const Mp1StarDef luStar = { { 114, 116, 95, 97, 118, 115, 117 }, { 0, 2, 3, 5, 1, 4, 6 }, { 0, 0, 1, 1, 2, 2, 4 } };

/* board_data (MP1 GwCommon.boardWork) */
#define LU_GUY (GWSystem.board_data[20])  /* boardWork[0] (+0x54): the door guy talked to, 0 at 113, 1 at 109 */
#define LU_PAID (GWSystem.board_data[21]) /* boardWork[1] (+0x56): he was paid, the doors move after the talk */
#define LU_DOORS (GWSystem.board_data[22]) /* boardWork[2] (+0x58): counts the door moves, starts at 1 */
/* even = the Red Doors are open (0x1DF): 107 -> 99, 104 -> 30, 106 -> 45, 111 -> 112, 103 asks 49 / 9;
   odd (start) = the Blue Doors are open: 107 -> 19, 104 -> 108, 106 -> 44, 111 -> 57, 103 -> 15 */
#define LU_RED_OPEN (!(LU_DOORS & 1))

static const Mp1Mes luMesTbl[] = {
#include "mp1board/luigi_mes.inc"
};
#define LU_MES(id) Mp1MesGet(luMesTbl, sizeof(luMesTbl) / sizeof(luMesTbl[0]), (id))

static char luNum[8];

static void LuSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

static void LuSayNum(u32 mes, s32 n)
{
    sprintf(luNum, "%d", n);
    BoardWinCreate(2, mes, -1);
    BoardWinInsertMesSet(PPC_MES_PTR(luNum), 0);
    BoardWinWait();
    BoardWinKill();
}

/* ---- CPU trees (RunDecisionTree): 110 = D_800F97AC {1 (chain 9), 67 (chain 10)}, 103 = D_800F995C {49 (chain 13),
   9 (chain 11)}; the answer is the way's index ---- */
static BOOL LuCom_800F7D60(void) { return LU_RED_OPEN; }
#include "mp1board/luigi_com.inc"

static s32 LuWork(s32 k)
{
    switch (k) {
        case 0: return LU_GUY;
        case 1: return LU_PAID;
        case 2: return LU_DOORS;
    }
    return 0;
}

typedef struct {
    s16 space;
    s16 way[2];
    const Mp1ComNode *com;
} LuSplit;
static const LuSplit luSplit[2] = {
    { 110, { 1, 67 }, luComSplit110 },
    { 103, { 49, 9 }, luComSplit103 },
};

/* ---- the doors: 11 door models (MP1 model 0x77 kind 0 / 0x33 kind 1 = D_800F958C by D_800F9590) on the invisible
   spaces D_800F9574 74 76 75 77 78 79 80 82 83 85 86, turned D_800F95A8 (90 or 0 degrees), scale (1, 2, 1).
   func_800F7668: a door is up (scale 1) or down (0.1) by the door count's parity; func_800F796C lowers / raises
   one over 10 frames (sounds 0xD5, 0xD6). The ways only check doors 0 3 5 7 9, which all go with the parity. ---- */
#define LU_DOOR_NUM 11
static const s16 luDoorSpace[LU_DOOR_NUM] = { 74, 76, 75, 77, 78, 79, 80, 82, 83, 85, 86 };
static const u8 luDoorUpOdd[LU_DOOR_NUM] = { 1, 0, 1, 1, 0, 1, 0, 1, 0, 1, 0 };
static s16 luDoorMdl[LU_DOOR_NUM] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static const u8 luDoorKind[LU_DOOR_NUM] = { 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1 };      /* D_800F9590 */
static const u8 luDoorRot[LU_DOOR_NUM] = { 90, 0, 90, 0, 90, 90, 90, 90, 90, 0, 90 }; /* D_800F95A8 */
static float luDoorY[LU_DOOR_NUM];

static float LuDoorTarget(s32 d)
{
    return (luDoorUpOdd[d] ^ LU_RED_OPEN) ? 1.0f : 0.1f;
}

static void LuDoorScale(s32 d)
{
    if (luDoorMdl[d] >= 0) {
        BoardModelScaleSet(luDoorMdl[d], 1.0f, 2.0f * luDoorY[d], 1.0f);
    }
}

static void LuDoorsSet(void)
{
    s32 d;

    for (d = 0; d < LU_DOOR_NUM; d++) {
        luDoorY[d] = LuDoorTarget(d);
        LuDoorScale(d);
    }
}

/* func_800F8FE8: every door moves at once (10 frames), then 0x1DF / 0x1E0 */
static void LuDoorsMove(void)
{
    float from[LU_DOOR_NUM];
    s32 d, i;

    LU_DOORS++;
    for (d = 0; d < LU_DOOR_NUM; d++) {
        from[d] = luDoorY[d];
    }
    Mp1SePlay(0xD5);
    for (i = 1; i <= 10 * 2; i++) {
        for (d = 0; d < LU_DOOR_NUM; d++) {
            luDoorY[d] = from[d] + (LuDoorTarget(d) - from[d]) * i / (10 * 2);
            LuDoorScale(d);
        }
        HuPrcVSleep();
    }
    Mp1SePlay(0xD6);
    HuPrcSleep(12 * 2);
    LuSay(LU_MES(LU_RED_OPEN ? 0x1DF : 0x1E0));
    HuPrcSleep(5 * 2);
}

static void LuFade(s16 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 16 * 2);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* func_800F917C (after the door guy, when paid) / func_800F9260 (Happening 16 23 56): fade out, the camera on 103,
   fade in, the doors move, fade out, the camera back on the player, fade in */
static void LuDoorsScene(s32 player)
{
    Mp3PlayerStop(player);
    LuFade(WIPE_MODE_OUT);
    Mp1CamSnapSpace(MP4(LU_DOOR_HUB));
    LuFade(WIPE_MODE_IN);
    LuDoorsMove();
    LuFade(WIPE_MODE_OUT);
    Mp1CamSnapPlayer(player);
    LuFade(WIPE_MODE_IN);
    HuPrcSleep(15 * 2);
}

/* ---- the door guys at 113 (guy 0, faces 87) and 109 (guy 1, faces 84): func_800F8E94. Under 20 coins 0x1D8
   (sound 0xDA); else ovl 0x55: 0x1D5 Yes x20 / No / See Map; Yes: -20, 0x1D6, sound 0xE1, then the doors move;
   No: 0x1D7. Scene: talk picture 41, the guy model 0x11 at (-80, 0, 1310), the player at (80, 0, 1520).
   TODO: the guy models on the board (0xA00CF / 0xA00D0 are his motions). ---- */

/* ovl 0x55 func_800F66D0: a CPU's answer (1 Yes, 2 No): Yes when rand 0-99 < tbl[k][s1], k by guy, doors and
   level, s1 by the star's spot (D_800F9540 order, 1-7), steps left, coins and rank */
static const u8 luGuyT0[] = { 0, 50, 80, 5, 90, 5, 50, 90, 5, 90, 5, 50, 80, 90, 5, 80, 75, 90, 100, 80, 75, 90, 100, 5 };
static const u8 luGuyT1[] = { 5, 60, 60, 30, 60, 20, 60, 60, 30, 60, 20, 60, 60, 60, 20, 60, 60, 70, 80, 60, 60, 70, 80, 10 };
static const u8 luGuyT2[] = { 50, 80, 0, 50, 80, 90, 0, 70, 80, 0, 0, 80, 75, 90, 100, 0, 80, 75, 90, 100, 15, 5, 0, 0 };
static const u8 luGuyT3[] = { 60, 60, 5, 60, 60, 60, 5, 60, 70, 5, 5, 60, 60, 70, 80, 5, 60, 60, 70, 80, 30, 20, 10, 0 };
static const u8 luGuyT4[] = { 5, 40, 75, 90, 100, 5, 5, 0 };
static const u8 luGuyT5[] = { 20, 60, 60, 70, 80, 10, 10, 0 };
static const u8 luGuyT6[] = { 60, 75, 90, 100, 5, 60, 75, 90, 100, 5, 0, 0 };
static const u8 luGuyT7[] = { 40, 60, 70, 80, 10, 40, 60, 70, 80, 10, 0, 0 };
static const u8 *const luGuyTbl[8] = { luGuyT0, luGuyT1, luGuyT2, luGuyT3, luGuyT4, luGuyT5, luGuyT6, luGuyT7 };

static s32 LuRankPick(s32 player, s32 first, s32 last, s32 mid)
{
    s32 r = Mp1RankGet(player);

    return (r == 0) ? first : (r == 3) ? last : mid;
}

static s32 LuGuyCom(s32 player)
{
    s32 spot = MP1_STAR_ORDER(MP1_STAR_CUR) + 1;
    s32 steps = GWPlayer[player].roll; /* func_800415E8 */
    s32 coins = BoardPlayerCoinsGet(player);
    s32 easy = GWPlayer[player].diff == 0;
    s32 k, s1 = 0;

    if (coins < 20) {
        return 2;
    }
    if (LU_GUY == 0 && !LU_RED_OPEN) {
        k = easy ? 1 : 0;
        switch (spot) {
            case 1:
                s1 = (steps < 5) ? 0 : (steps < 8) ? ((coins < 40) ? 1 : 2) : ((coins < 40) ? 3 : 4);
                break;
            case 3:
                s1 = (steps < 5) ? 5 : (steps < 7) ? ((coins < 40) ? 6 : 7) : ((coins < 40) ? 8 : 9);
                break;
            case 4:
                s1 = (steps < 5) ? 10 : (coins < 40) ? 11 : (coins < 59) ? 12 : 13;
                break;
            case 6:
                s1 = (steps < 5) ? 14 : (coins < 40) ? 15 : LuRankPick(player, 16, 18, 17);
                break;
            default: /* 2 5 7 */
                s1 = (steps >= 5) ? 23 : (coins < 40) ? 19 : LuRankPick(player, 20, 22, 21);
                break;
        }
    }
    else if (LU_GUY == 0) {
        k = easy ? 3 : 2;
        switch (spot) { /* jtbl_800F77F0 */
            case 1:
            case 3:
                s1 = (steps >= 5) ? 2 : (coins < 40) ? 0 : 1;
                break;
            case 4:
                s1 = (steps >= 5) ? 6 : (coins < 40) ? 3 : (coins < 59) ? 4 : 5;
                break;
            case 6:
                s1 = (steps >= 5) ? 9 : (coins < 40) ? 7 : 8;
                break;
            case 2:
                s1 = (steps < 5) ? 10 : (coins < 40) ? 11 : LuRankPick(player, 12, 14, 13);
                break;
            case 5:
            case 7:
                s1 = (steps < 5) ? 15 : (steps >= 9) ? LuRankPick(player, 20, 22, 21)
                    : (coins < 40) ? 16 : LuRankPick(player, 17, 19, 18);
                break;
            default:
                s1 = 0;
                break;
        }
    }
    else if (!LU_RED_OPEN) {
        k = easy ? 5 : 4;
        s1 = (spot != 6) ? 6 : (steps < 2) ? 0 : (steps >= 4) ? 5 : (coins < 40) ? 1 : LuRankPick(player, 2, 4, 3);
    }
    else {
        k = easy ? 7 : 6;
        if (spot != 6) {
            s1 = 9;
        }
        else if (steps < 2) {
            s1 = (coins < 40) ? 0 : LuRankPick(player, 1, 3, 2);
        }
        else {
            s1 = (steps < 4) ? 4 : (coins < 40) ? 5 : LuRankPick(player, 6, 8, 7);
        }
    }
    return ((s32)BoardRandMod(100) < luGuyTbl[k][s1]) ? 1 : 2;
}

static void LuDoorGuy(s32 player, s32 guy)
{
    s32 choice, com = -1;

    Mp3PlayerStop(player);
    LU_GUY = guy;
    if (BoardPlayerCoinsGet(player) < 20) {
        Mp1SePlay(0xDA);
        LuSay(LU_MES(0x1D8));
        return;
    }
    LU_PAID = 0;
    { /* scene (func_800F7590..): picture dir 41, the door guy 0x11 at (-80, 0, 1310), the player at (80, 0, 1520) */
        static Vec playerAt = { 80.0f, 0.0f, 1520.0f };
        static Vec guyAt = { -80.0f, 0.0f, 1310.0f };

        Mp1EventSceneBeginDark(player, LU_TALK, &playerAt, &guyAt);
        Mp1EventModel(0x11, guyAt.x, guyAt.y, guyAt.z, Mp1AngleTo(&guyAt, &playerAt), 1.0f);
        Mp1SceneFadeIn();
    }
    if (GWPlayer[player].com) {
        com = LuGuyCom(player) - 1;
    }
    while (TRUE) {
        Mp1SePlay(0xDA);
        BoardWinCreateChoice(2, LU_MES(0x1D5), -1, 0);
        if (com >= 0) {
            Mp1ComChoiceSet(player, com);
        }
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
        LuSay(LU_MES(0x1D7));
        Mp1EventSceneEnd(player);
        return;
    }
    BoardPlayerCoinsAdd(player, -20);
    HuPrcSleep(30 * 2);
    LU_PAID = 1;
    LuSay(LU_MES(0x1D6));
    Mp1SePlay(0xE1);
    HuPrcSleep(15 * 2);
    Mp1EventSceneEnd(player);
    LU_PAID = 0; /* func_800F917C */
    LuDoorsScene(player);
}

/* ---- Bowser's Make-as-many-Coins-as-you-want Mecha (96, ovl 0x54): 0 coins 0x1DE; under 20 0x1DC (+ coins),
   sound 0x469, 0x1DD, takes them all; else 0x1D9, sound 0xDB, the Mecha (model 0x3D) shakes out one coin (sound
   0x108, 0x1DA, +1), 0x1DB, sound 0x469, -20. Scene (ovl 0x54): talk picture dir 0x29, Bowser
   x1.5 at (-115, 0, 1120), the Mecha (0x3C) at (135, 0, 995), the player at (115, 0, 1520). The coin: LuMechaCoin (shake, arc; MP1's exact path not traced). ---- */
/* the Mecha shakes (sound 0xDB, 30 frames), out comes one coin 0x3D spinning (0x108) that lands at the player's feet */
static void LuMechaCoin(s32 shakeSe)
{
    static const Vec mechaAt = { 135.0f, 0.0f, 995.0f };
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };
    s16 mecha = Mp1VisitPropGet();
    s16 coin;
    Vec p;
    s32 i;

    for (i = 0; i < 30 * 2; i++) {
        if (mecha >= 0) {
            BoardModelRotYSet(mecha, ((i & 4) ? 6.0f : -6.0f));
        }
        HuPrcVSleep();
    }
    if (shakeSe >= 0) {
        HuAudFXStop(shakeSe);
    }
    if (mecha >= 0) {
        BoardModelRotYSet(mecha, 0.0f);
    }
    Mp1SePlay(0x108);
    coin = Mp1ModelCreate(0x3D);
    for (i = 0; i <= 50 * 2 && coin >= 0; i++) {
        float t = i / (50.0f * 2);

        p.x = mechaAt.x + (playerAt.x - mechaAt.x) * t;
        p.y = 150.0f + 120.0f * sind(180.0f * t) - 150.0f * t + MP1_SCENE_Y;
        p.z = mechaAt.z + (playerAt.z - mechaAt.z) * t;
        BoardModelPosSetV(coin, &p);
        BoardModelRotYSet(coin, i * 12.0f);
        HuPrcVSleep();
    }
    if (coin >= 0) {
        BoardModelKill(coin);
    }
}

static void LuBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    Mp3PlayerStop(player);
    Mp1SePlay(0xD7);
    Mp1SePlay(0x46A);
    HuPrcSleep(10 * 2);
    if (coins == 0) {
        LuSay(LU_MES(0x1DE));
        return;
    }
    if (coins < 20) {
        LuSayNum(LU_MES(0x1DC), coins);
        Mp1SePlay(0x469);
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
        Mp1VoicePlay(player, 0x44A);
        HuPrcSleep(50 * 2);
        return;
    }
    LuSay(LU_MES(0x1D9));
    HuPrcSleep(10 * 2);
    LuMechaCoin(Mp1SePlay(0xDB));
    LuSay(LU_MES(0x1DA));
    BoardPlayerCoinsAdd(player, 1);
    HuPrcSleep(20 * 2);
    LuSay(LU_MES(0x1DB));
    Mp1SePlay(0x469);
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerCoinsAdd(player, -20);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(50 * 2);
}

static void LuBowserVisit(s32 player)
{
    static const Vec bowserAt = { -115.0f, 0.0f, 1120.0f };
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };
    static const Vec mechaAt = { 135.0f, 0.0f, 995.0f };

    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBeginEx(player, 0x29, 1.5f, &bowserAt, &playerAt, 0x3C, 1.0f, 0.0f, &mechaAt);
    LuBowserVisitBody(player);
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
}

/* ---- the pipes 99 100 101 102 (func_800F8258): the player sinks (10 a frame, sound 0xD4), comes up out of 98
   and walks on along chain 5. Set as the data link pipe -> 98; the step itself is the pipe ride. ---- */
static BOOL LuIsPipe(s32 space)
{
    return space == MP4(99) || space == MP4(100) || space == MP4(101) || space == MP4(102);
}

static void LuJumpArc(s32 player, s32 to, float height, s32 frames)
{
    Vec from, dst, p;
    s32 i;

    Mp3PlayerStop(player);
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, to, &dst);
    BoardPlayerRotYSet(player, Mp1AngleTo(&from, &dst));
    BoardPlayerMotionStart(player, 4, 0);
    for (i = 1; i <= frames; i++) {
        float t = (float)i / (float)frames;

        p.x = from.x + (dst.x - from.x) * t;
        p.y = from.y + (dst.y - from.y) * t + height * sind(180.0f * t);
        p.z = from.z + (dst.z - from.z) * t;
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &dst);
    BoardPlayerIdleSet(player);
}

static void LuPipeRide(s32 player)
{
    Vec pos, to;
    float y;
    s32 i;

    Mp3PlayerStop(player);
    BoardPlayerPosGet(player, &pos);
    /* Short hop before dropping down into the pipe */
    BoardPlayerMotionStart(player, 4, 0);
    for (i = 1; i <= 10; i++) {
        BoardPlayerPosSet(player, pos.x, pos.y + 40.0f * sind(180.0f * i / 10.0f), pos.z);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &pos);
    BoardPlayerIdleSet(player);
    Mp1SePlay(0xD4);
    for (y = pos.y; y > pos.y - 150.0f; y -= 10.0f * 5 / 2) { /* MP1 units x 5, 30 frames a second */
        BoardPlayerPosSet(player, pos.x, y, pos.z);
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, MP4(98), &to);
    BoardPlayerPosSet(player, to.x, to.y - 150.0f, to.z);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    Mp1SePlay(0xD4);
    for (y = to.y - 150.0f; y < to.y; y += 10.0f * 5 / 2) {
        BoardPlayerPosSet(player, to.x, y, to.z);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &to);
}

/* ---- Happening 61 / 62 (func_800F87A4): the player is thrown onto chain 4 (62 -> 46, 61 -> 47) over 30 frames,
   the space he left sinks and comes back. TODO: the throw scene (character models D_800F9AA8, e.g. Mario 0x10049 /
   0x10068, voice 0x45E, SetSpaceDisappearAnim / SetSpaceSpawnAnim). ---- */
static void LuThrow(s32 player, s32 idx)
{
    static const s16 dest[2] = { 46, 47 };
    s32 sp = MP4(dest[idx]);
    s32 back = (idx > 0) ? MP4(dest[idx - 1]) : 0;
    Vec from, to;
    s32 i;

    Mp3PlayerStop(player);
    Mp1SePlay(0xDF);
    HuPrcSleep(10 * 2);
    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, sp, &to);
    Mp1VoicePlay(player, 0x45E);
    for (i = 1; i <= 30 * 2; i++) {
        float t = i / (30.0f * 2);

        BoardPlayerPosSet(player, from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t + 600.0f * t * (1.0f - t),
            from.z + (to.z - from.z) * t);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &to);
    GWPlayer[player].space_prev = back;
    GWPlayer[player].space_curr = sp;
    Mp3NavBackSet(player, back);
    Mp3NavApply(sp, back);
    HuPrcSleep(15 * 2);
}

/* ---- the forks: func_800F8138 (107), 817C (104), 81C8 (106), 820C (111), 7F78 (103), 7E70 (110) ---- */
static BOOL LuForkWalk(s32 space)
{
    s32 next[2];
    s32 n = 1;

    switch (space - 1) {
        case 107: next[0] = MP4(LU_RED_OPEN ? 99 : 19); break;
        case 104: next[0] = MP4(LU_RED_OPEN ? 30 : 108); break;
        case 106: next[0] = MP4(LU_RED_OPEN ? 45 : 44); break;
        case 111: next[0] = MP4(LU_RED_OPEN ? 112 : 57); break;
        case 103:
            if (!LU_RED_OPEN) {
                next[0] = MP4(15);
            }
            else {
                next[0] = MP4(49);
                next[1] = MP4(9);
                n = 2;
            }
            break;
        case 110:
            next[0] = MP4(1);
            next[1] = MP4(67);
            n = 2;
            break;
        default:
            return FALSE;
    }
    Mp3NavLinksSet(space, n, next);
    return TRUE;
}

/* boardComBranchHook: the CPU's way at 110 / 103 */
static s16 LuComBranch(s32 player, s16 space)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (space == MP4(luSplit[i].space)) {
            if (i == 1 && !LU_RED_OPEN) {
                return -1;
            }
            return MP4(luSplit[i].way[Mp1ComTreeRun(player, luSplit[i].com, LuWork) ? 1 : 0]);
        }
    }
    return -1;
}

static s32 LuWalk(s32 player, s32 space, s32 back)
{
    if (Mp1StarSpotKind(space) == 1) { /* func_800F8DA4: ovl 0x44 */
        Mp1StarBuy(player, LU_STAR_HOST);
        return 1;
    }
    if (LuForkWalk(space)) {
        return 0;
    }
    if (space == MP4(113)) {
        LuDoorGuy(player, 0);
        return 0;
    }
    if (space == MP4(109)) {
        LuDoorGuy(player, 1);
        return 0;
    }
    if (space == MP4(LU_BOWSER)) { /* func_800F8B10: ovl 0x54 */
        LuBowserVisit(player);
        return 0;
    }
    if (space == MP4(LU_BOO)) { /* func_800F8ADC: ovl 0x65 */
        Mp1BooExec(player);
        return 0;
    }
    if (space == MP4(LU_KOOPA)) { /* func_800F8D70 -> func_800F8CA0 (laps, ovl 0x5F) */
        Mp1KoopaPass(player, LU_TALK);
        return 0;
    }
    return 0;
}

static BOOL LuStep(s32 player, s32 to)
{
    if (LuIsPipe(to)) {
        LuJumpArc(player, to, 140.0f, 24);
        return TRUE;
    }
    if (to == MP4(98) && LuIsPipe(GWPlayer[player].space_curr)) {
        LuPipeRide(player);
        return TRUE;
    }
    if (GWPlayer[player].space_curr == MP4(98)) {
        LuJumpArc(player, to, 110.0f, 22);
        return TRUE;
    }
    return FALSE;
}

static BOOL LuLand(s32 player, s32 space)
{
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, LU_TALK);
        return TRUE;
    }
    if (space == MP4(16) || space == MP4(23) || space == MP4(56)) { /* func_800F9260 */
        LuDoorsScene(player);
        return TRUE;
    }
    if (space == MP4(61) || space == MP4(62)) { /* func_800F8A94 / func_800F8AB8 */
        LuThrow(player, (space == MP4(61)) ? 1 : 0);
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* old star spots: Chance Time (func_800F8E08) */
}

static const Mp3BoardDef luDef = { NULL, LuWalk, LuLand, Mp1StarNext, NULL, LuStep, NULL, Mp1StarShow };

static const Mp1Place luPlaces[] = {
    { 0x3B, 72, -1, 1.0f, 0.0f },
    { 0x39, 70, -1, 1.0f, 0.0f },
    { 0x16, 98, -1, 1.0f, 0.0f },
    { 0x16, 102, -1, 1.0f, 0.0f },
    { 0x16, 101, -1, 1.0f, 0.0f },
    { 0x16, 99, -1, 1.0f, 0.0f },
    { 0x16, 100, -1, 1.0f, 0.0f },
    { 0x6A, 81, -1, 0.6f, 100.0f },
};

void Mp1LuigiCreate(void)
{
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* Entrypoint 1 (func_800F6F48) */
        LU_GUY = 0;
        LU_PAID = 0;
        LU_DOORS = 1;
    }
    BoardSpaceInit(LU_FILE(0));
    Mp1StarInit(&luStar);
    Mp3BoardCreate(&luDef);
    Mp1PlacesCreate(luPlaces, sizeof(luPlaces) / sizeof(luPlaces[0]));
    {
        s32 d;

        for (d = 0; d < LU_DOOR_NUM; d++) { /* D_800F958C: kind 0 = model 0x77, 1 = 0x33 */
            luDoorMdl[d] = Mp1ModelAt(luDoorKind[d] ? 0x33 : 0x77, MP4(luDoorSpace[d]), luDoorRot[d]);
        }
    }
    LuDoorsSet();
    boardComBranchHook = LuComBranch;
}

void Mp1LuigiDestroy(void)
{
    s32 d;

    for (d = 0; d < LU_DOOR_NUM; d++) {
        if (luDoorMdl[d] >= 0) {
            BoardModelKill(luDoorMdl[d]);
            luDoorMdl[d] = -1;
        }
    }
    boardComBranchHook = NULL;
    Mp3BoardKill();
    BoardSpaceDestroy();
}
