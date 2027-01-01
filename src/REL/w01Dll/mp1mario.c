/* Mario's Rainbow Castle (Mario Party 1 board 6, ROM board overlay 0x3B, space file MainFS 10/74, picture HVQ
   dir 47). MP1 thread 12-21, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay asm + C (ovl 0x56
   Toad and Bowser trade places, 0x57 the castle top); findings in mp1-port/boards/RESEARCH.md. Data: data/w46.bin
   (mp1-port/tools/make_w4n.py <rom> 6). In progress: scenes and models are TODOs (see each). */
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
#include "game/wipe.h"
#include "stdio.h"
#include "dolphin/os.h"

#define MA_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define MA_TALK 49   /* talk picture HVQ dir */
#define MA_TOP 60    /* the end of chain 6: the castle top (func_800F7430 + func_800F7774) */
#define MA_START 58
#define MA_KOOPA 63  /* chain 8 [58, 63]: Koopa (func_800F7C04 + func_800F7E2C), then chain 0 [1] */
#define MA_STAR_HOST 321

/* board_data (MP1 GwCommon.boardWork) */
#define MA_BOWSER (GWSystem.board_data[20]) /* boardWork[0] (+0x54): Bowser stands on the castle top, not Toad */

static const Mp1Mes maMesTbl[] = {
#include "mp1board/mario_mes.inc"
};
#define MA_MES(id) Mp1MesGet(maMesTbl, sizeof(maMesTbl) / sizeof(maMesTbl[0]), (id))

static void MaSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

/* ---- CPU trees (RunDecisionTree): 61 = D_800F8060 {11 (chain 1), 24 (chain 2)}, 62 = D_800F8210 {39 (chain 4),
   45 (chain 5)} ---- */
#include "mp1board/mario_com.inc"

static s32 MaWork(s32 k)
{
    return (k == 0) ? MA_BOWSER : 0;
}

typedef struct {
    s16 space;
    s16 way[2];
    const Mp1ComNode *com;
} MaSplit;
static const MaSplit maSplit[2] = {
    { 61, { 11, 24 }, maComSplit61 },
    { 62, { 39, 45 }, maComSplit62 },
};

static s16 MaComBranch(s32 player, s16 space)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (space == MP4(maSplit[i].space)) {
            return MP4(maSplit[i].way[Mp1ComTreeRun(player, maSplit[i].com, MaWork) ? 1 : 0]);
        }
    }
    return -1;
}

/* ---- Toad (model 0x6A at 1) and Bowser (at 0) on the castle top. ovl 0x56 (Happening 24 35 43 50 54): the two
   go round each other (180 degrees by 5 a frame, sounds 0xE2 + 0x46B Bowser / 0x467 Toad, 0xE4), boardWork[0] ^= 1,
   then 0x466 Toad hops twice / 0x46A Bowser laughs. ovl 0x57 swaps them the same way after every visit. TODO: the
   ovl 0x56 scene (D_800F6DBC centre (0, -190, -500), radius 200; models 0xA006A Toad / 0x70004 Bowser). ---- */
static s16 maTopMdl[2] = { -1, -1 }; /* func_800F6F70: MBModelCreate(0x6A) x 0.6, y + 100 on D_800F7FA8 spaces 1 / 0 */

/* func_800F6EA4: the castle top's host on space 2, Toad 0x3A or (boardWork[0]) Bowser 0x3B */
static s16 maHostMdl = -1;

static void MaHostSet(void)
{
    if (maHostMdl >= 0) {
        BoardModelKill(maHostMdl);
    }
    maHostMdl = Mp1ModelAt(MA_BOWSER ? 0x3B : 0x3A, MP4(2), 0.0f);
}

static const Mp1Place maPlaces[] = {
    { 0x39, 0, -1, 1.0f, 0.0f }, /* func_800F6E08 */
    { 0x12, 3, -1, 1.0f, 0.0f }, /* func_800F6D8C */
};

static void MaTopSceneBegin(s32 player, s32 hostId, float hostScale);
static void MaTopSceneEnd(s32 player);

static void MaTopSwap(void)
{
    Mp1SePlay(0xE2);
    HuPrcSleep(36 * 2);
    Mp1SePlay(0xE4);
    MA_BOWSER ^= 1;
    MaHostSet();
    MaHostSet();
}

/* scene (func_800F6B1C): picture dir 51, the castle top 0x14 x1.5 at (0, -190, -500), Bowser 0x6C x1.5 / Toad 7 at
   (0, -190, -300) (the one on top shown), no player. The two circle round the centre (radius 200). */
static void MaSwapEvent(s32 player)
{
    static Vec hideAt = { 0.0f, 0.0f, -20000.0f };
    static Vec topAt = { 0.0f, -190.0f, -500.0f };
    s16 bowser, toad;

    Mp3PlayerStop(player);
    Mp1EventSceneBeginDark(player, 51, &hideAt, &topAt);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    Mp1EventModel(0x14, topAt.x, topAt.y, topAt.z, 0.0f, 1.5f);
    bowser = Mp1EventModel(0x6C, 0.0f, -190.0f, -300.0f, 0.0f, 1.5f);
    toad = Mp1EventModel(7, 0.0f, -190.0f, -300.0f, 0.0f, 1.0f);
    if (bowser >= 0) {
        BoardModelVisibilitySet(bowser, MA_BOWSER != 0);
    }
    if (toad >= 0) {
        BoardModelVisibilitySet(toad, MA_BOWSER == 0);
    }
    Mp1SceneFadeIn();
    HuPrcSleep(26 * 2);
    Mp1SePlay(0xE2);
    Mp1SePlay(MA_BOWSER ? 0x46B : 0x467);
    {
        /* the two circle round the top's centre (radius 200): the one on top goes round to the back, the other
           comes to the front (half a turn in 36 MP1 frames) */
        s16 front = MA_BOWSER ? bowser : toad;
        s16 back = MA_BOWSER ? toad : bowser;
        s32 i;

        if (back >= 0) {
            BoardModelVisibilitySet(back, 1);
        }
        for (i = 0; i <= 36 * 2; i++) {
            float a = 180.0f * i / (36.0f * 2);

            if (front >= 0) {
                BoardModelPosSet(front, sind(a) * 200.0f, -190.0f + MP1_SCENE_Y, topAt.z + cosd(a) * 200.0f);
            }
            if (back >= 0) {
                BoardModelPosSet(back, -sind(a) * 200.0f, -190.0f + MP1_SCENE_Y, topAt.z - cosd(a) * 200.0f);
            }
            HuPrcVSleep();
        }
    }
    Mp1SePlay(0xE4);
    MA_BOWSER ^= 1;
    MaHostSet();
    if (bowser >= 0) {
        BoardModelVisibilitySet(bowser, MA_BOWSER != 0);
    }
    if (toad >= 0) {
        BoardModelVisibilitySet(toad, MA_BOWSER == 0);
    }
    if (!MA_BOWSER) {
        Mp1SePlay(0x466);
        Mp1ModelHop(toad, 2); /* Toad hops twice */
    }
    else {
        Mp1SePlay(0x46A);
    }
    HuPrcSleep(40 * 2);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    Mp1EventSceneEnd(player);
}

/* ---- the castle top (func_800F7430): the player jumps up to 3 and 4 (with Toad), ovl 0x57: Toad sells the Star
   like ovl 0x44 (0x11D 99 stars, 0x118 under 20, 0x119 Yes x20 / No / See Map, 0x11B, 0x11A); Bowser: 0 coins 0x1E5,
   under 40 0x1E3 + 0x1E4 (sound 0x469) takes them all, else 0x1E1, the fake star, 0x1E2 (0x469), -40. Then the two
   swap places (not after See Map). func_800F7774: the player flies down to the start (model 0x13 + character model
   D_800F8318, fade 8) and goes on along chain 8. Scene (ovl 0x57, func_800F7A78): talk picture dir 0x32, the castle top 0x14 x1.5
   at (-225, -45.5, 350), Bowser 0x6C x1.5 (or Toad 7) at (-225, -45.5, 550), the player and his cloud 0x12 at
   (175, -75, 750). Toad's sale (mp1StarSceneHook) and Bowser's talk are on it. The climb (MaClimb) and the flight (MaFlight) are
   simplified: arcs and a cloud ride with MP4 moves. ---- */
static void MaBowserTop(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    Mp1SePlay(0x46A);
    if (coins == 0) {
        MaSay(MA_MES(0x1E5));
        return;
    }
    if (coins < 40) {
        MaSay(MA_MES(0x1E3));
        Mp1SePlay(0x469);
        MaSay(MA_MES(0x1E4));
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
    }
    else {
        MaSay(MA_MES(0x1E1));
        { /* func_800F6FA4: Bowser's fake star 0x15 arcs onto the player like the real one (0x44), pops (0x476) */
            static Vec bowserAt = { -225.0f, -45.5f, 550.0f };
            static Vec playerAt = { 175.0f, -75.0f, 750.0f };

            Mp1ModelArcTo(0x15, &bowserAt, &playerAt);
            Mp1SePlay(0x476);
            HuPrcSleep(70 * 2);
        }
        Mp1SePlay(0x469);
        MaSay(MA_MES(0x1E2));
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -40);
    }
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(45 * 2);
}

/* a jump in an arc onto space (MP1 func_8004D3F4) */
static void MaJump(s32 player, s32 space)
{
    Vec from, to, p;
    s32 i;
    const s32 frames = 30;

    BoardPlayerPosGet(player, &from);
    BoardSpacePosGet(0, space, &to);
    BoardPlayerRotYSet(player, 90.0f - atan2d(to.z - from.z, to.x - from.x));
    BoardPlayerMotionStart(player, 4, 0);
    for (i = 1; i <= frames; i++) {
        float t = (float)i / frames;

        p.x = from.x + (to.x - from.x) * t;
        p.z = from.z + (to.z - from.z) * t;
        p.y = from.y + (to.y - from.y) * t + 4.0f * 120.0f * t * (1.0f - t);
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerIdleSet(player);
}

/* func_800F7430: from the end of chain 6 the player jumps up the castle, spaces 2 -> 3 -> 4 (the top) */
static void MaClimb(s32 player)
{
    MaJump(player, MP4(2));
    HuPrcSleep(8 * 2);
    MaJump(player, MP4(3));
    HuPrcSleep(16 * 2);
    MaJump(player, MP4(4));
    HuPrcSleep(8 * 2);
}

static void MaTop(s32 player)
{
    Mp3PlayerStop(player);
    HuPrcSleep(8 * 2);
    MaClimb(player);
    if (!MA_BOWSER) {
        Mp1StarBuy(player, MA_STAR_HOST);
    }
    else {
        Mp1MusEvent(MP1_MUS_BOWSER, 6);
        MaTopSceneBegin(player, 0x6C, 1.5f);
        MaBowserTop(player);
        Mp1HostMotion(2);
        HuPrcSleep(30 * 2);
        MaTopSceneEnd(player);
        Mp1MusEventEnd();
    }
    {
        Vec top;

        BoardSpacePosGet(0, MP4(4), &top); /* a scene puts the player back on his space (60): he is on the top */
        BoardPlayerPosSetV(player, &top);
    }
    HuPrcSleep(5 * 2);
    MaTopSwap();
    HuPrcSleep(10 * 2);
}

static void MaFade(s16 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 8 * 2);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

/* the step 60 -> 63 (func_800F7774): the player gets on the cloud 0x13, rises (sound 0xE5) and flies off, fade 8;
   the cloud comes down onto the start (chain 8 [0] = 58), the player hops off and walks on to the Koopa.
   Heights and speeds are read off func_800F7774 roughly (rise -3 a MP1 frame for 24, 500 up); MP1 flies a separate
   character model, here the player model rides. */
static void MaCloudRide(s32 player, s16 cloud, const Vec *from, const Vec *to, s32 frames)
{
    Vec p;
    s32 i;

    for (i = 1; i <= frames; i++) {
        float t = (float)i / frames;

        p.x = from->x + (to->x - from->x) * t;
        p.y = from->y + (to->y - from->y) * t;
        p.z = from->z + (to->z - from->z) * t;
        BoardPlayerPosSetV(player, &p);
        if (cloud >= 0) {
            p.y -= 10.0f;
            BoardModelPosSetV(cloud, &p);
        }
        HuPrcVSleep();
    }
}

static void MaFlight(s32 player)
{
    Vec pos, up, start, above;
    s16 cloud;

    Mp3PlayerStop(player);
    BoardPlayerPosGet(player, &pos);
    cloud = Mp1ModelCreate(0x13);
    if (cloud >= 0) {
        up = pos;
        up.y -= 10.0f;
        BoardModelPosSetV(cloud, &up);
    }
    HuPrcSleep(8 * 2);
    BoardPlayerMotionStart(player, 1, HU3D_MOTATTR_LOOP);
    Mp1SePlay(0xE5);
    up = pos;
    up.y += 150.0f;
    MaCloudRide(player, cloud, &pos, &up, 24 * 2);
    pos = up;
    up.y += 350.0f;
    up.x += 300.0f;
    MaCloudRide(player, cloud, &pos, &up, 20 * 2);
    MaFade(WIPE_MODE_OUT);
    BoardSpacePosGet(0, MP4(MA_START), &start);
    above = start;
    above.y += 400.0f;
    BoardPlayerPosSetV(player, &above);
    GWPlayer[player].space_curr = MP4(MA_START);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    MaFade(WIPE_MODE_IN);
    MaCloudRide(player, cloud, &above, &start, 50 * 2);
    if (cloud >= 0) {
        BoardModelKill(cloud);
    }
    BoardPlayerIdleSet(player);
    HuPrcSleep(10 * 2);
    BoardPlayerMoveTo(player, MP4(MA_KOOPA));
}

static s32 MaWalk(s32 player, s32 space, s32 back)
{
    if (space == MP4(MA_TOP)) {
        MaTop(player);
        return 0;
    }
    if (space == MP4(MA_KOOPA)) {
        Mp1KoopaPass(player, MA_TALK);
        return 0;
    }
    return 0;
}

static BOOL MaStep(s32 player, s32 to)
{
    if (to == MP4(MA_KOOPA) && GWPlayer[player].space_curr == MP4(MA_TOP)) {
        MaFlight(player);
        return TRUE;
    }
    return FALSE;
}

static BOOL MaLand(s32 player, s32 space)
{
    switch (space - 1) {
        case 24:
        case 35:
        case 43:
        case 50:
        case 54: /* func_800F740C: ovl 0x56 */
            MaSwapEvent(player);
            return TRUE;
    }
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, MA_TALK);
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* 14 / 52 Chance Time (func_800F7E94) */
}

static s32 MaStarNext(s32 placed)
{
    return 0;
}

static BOOL MaStarShow(s32 player)
{
    return TRUE; /* the Star stays on the castle top */
}

static const Mp3BoardDef maDef = { NULL, MaWalk, MaLand, MaStarNext, NULL, MaStep, NULL, MaStarShow };

/* Toad's sale is on the castle top (ovl 0x57 func_800F7A78, dir 0x32): the castle top 0x14 x1.5 at (-225, -45.5, 350),
   Toad 7 at (-225, -45.5, 550), the player on his cloud 0x12 at (175, -75, 750), like Bowser's talk there */
static const Vec maTopAt = { -225.0f, -45.5f, 350.0f };
static const Vec maHostAt = { -225.0f, -45.5f, 550.0f };
static const Vec maPlayerAt = { 175.0f, -75.0f, 750.0f };
static s16 maCloud = -1;

static void MaTopSceneBegin(s32 player, s32 hostId, float hostScale)
{
    Vec p = maPlayerAt;

    Mp1HostSceneBegin(player, 0x32, hostId, hostScale, &maHostAt, &maPlayerAt, 0x14, 1.5f, 0.0f, &maTopAt);
    maCloud = Mp1ModelCreate(0x12);
    if (maCloud >= 0) {
        p.y += MP1_SCENE_Y;
        BoardModelPosSetV(maCloud, &p);
    }
}

static void MaTopSceneEnd(s32 player)
{
    if (maCloud >= 0) {
        BoardModelKill(maCloud);
        maCloud = -1;
    }
    Mp1BowserVisitEnd(player); /* the host scene's end (any host) */
}

static void MaStarSceneBegin(s32 player)
{
    MaTopSceneBegin(player, 7, 1.0f);
}

static const Mp1StarSceneDef maStarScene = { MaStarSceneBegin, MaTopSceneEnd, { -225.0f, -45.5f, 550.0f },
    { 175.0f, -75.0f, 750.0f } };

static s32 MaStarBuyDir(s32 player)
{
    return 0x32;
}

void Mp1MarioCreate(void)
{
    mp1StarBuyDirHook = MaStarBuyDir;
    mp1StarSceneHook = &maStarScene;
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* Entrypoint 1 (func_800F6ABC) */
        MA_BOWSER = 0;
    }
    BoardSpaceInit(MA_FILE(0));
    Mp1StarInit(NULL);
    Mp3BoardCreate(&maDef);
    boardComBranchHook = MaComBranch;
    Mp1PlacesCreate(maPlaces, sizeof(maPlaces) / sizeof(maPlaces[0]));
    MaHostSet();
    {
        static const u8 topSpace[2] = { 1, 0 };
        Vec pos;
        s32 i;

        for (i = 0; i < 2; i++) {
            maTopMdl[i] = Mp1ModelCreate(0x6A);
            if (maTopMdl[i] >= 0) {
                BoardSpacePosGet(0, MP4(topSpace[i]), &pos);
                pos.y += 100.0f;
                BoardModelPosSetV(maTopMdl[i], &pos);
                BoardModelScaleSet(maTopMdl[i], 0.6f, 0.6f, 0.6f);
            }
        }
    }
}

void Mp1MarioDestroy(void)
{
    s32 i;

    if (maHostMdl >= 0) {
        BoardModelKill(maHostMdl);
        maHostMdl = -1;
    }
    for (i = 0; i < 2; i++) {
        if (maTopMdl[i] >= 0) {
            BoardModelKill(maTopMdl[i]);
            maTopMdl[i] = -1;
        }
    }
    boardComBranchHook = NULL;
    Mp3BoardKill();
    BoardSpaceDestroy();
}
