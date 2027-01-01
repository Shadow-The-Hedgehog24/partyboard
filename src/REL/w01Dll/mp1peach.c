/* Peach's Birthday Cake (Mario Party 1 board 2, ROM board overlay 0x37, space file MainFS 10/70, picture HVQ dir 7,
   talk picture dir 9). MP1 thread 12-20, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay
   asm + C (ovl 0x49 Bowser, 0x4A planting, 0x4B Flower Lottery, 0x4C Piranha Plant); findings in
   mp1-port/boards/RESEARCH.md. Data: data/w42.bin (mp1-port/tools/make_w4n.py <rom> 2). In progress. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp1board.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/view.h"
#include "game/board/item3.h" /* M3G_* text glyphs */
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "stdio.h"
#include "dolphin/os.h"

#define PE_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define PE_STAR 80   /* the one fixed Star (type 5); Toad (model 0x3A) stands at 68 */
#define PE_KOOPA 84  /* end of chain 0: Koopa, then chain 1 [1] */
#define PE_LOTTERY 81
#define PE_BOWSER 85
#define PE_TALK 9    /* talk picture HVQ dir */

/* board_data (MP1 GwCommon.boardWork): the star spots' slots are free on a one-star board */
#define PE_OWNER(i) (GWSystem.board_data[6 + (i)]) /* boardWork[0..13]: Piranha Plant owner + 1, 0 none */
#define PE_SEEDS (GWSystem.board_data[20])         /* boardWork[18]: seeds left (4 fresh) */
#define PE_WIN (GWSystem.board_data[21])           /* boardWork[19]: the winning seed (rand8() & 3) */
#define PE_PICK(i) (GWSystem.board_data[22 + (i)]) /* boardWork[20..23]: who picked seed i + 1, 0 not yet */
#define PE_ROUTE (GWSystem.board_data[26])         /* GwCommon+0x84: 1 = won, the way to Bowser */

static const Mp1Mes peMesTbl[] = {
#include "mp1board/peach_mes.inc"
};
#define PE_MES(id) Mp1MesGet(peMesTbl, sizeof(peMesTbl) / sizeof(peMesTbl[0]), (id))

static char peNum[8];

static void PeSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

/* ---- Piranha Plants (Strawberry Seeds). func_800F773C (land, act 3) on 14 ? Spaces: the slot is space - 2
   through jtbl_800F7D30. No plant there: 30+ coins -> ovl 0x4A (GwCommon+0x70 = slot), else 0x1A4. Your own
   plant: 0x1A6. Another's plant: no stars 0x1A5, else ovl 0x4C. ---- */
static const s16 pePiranha[14] = { 22, 33, 55, 56, 2, 3, 6, 7, 12, 13, 14, 15, 18, 19 };
static s16 pePlantMdl[14] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static s16 peHostMdl[3] = { -1, -1, -1 };

/* the owners' Piranha Plants: model 0x1D + the owner's character (Mario 0x1D .. DK 0x22; guests use Mario's), in
   the seed pots (D_800F7AC8, model 0x23). GUESS: pot k belongs to the k-th ? space of pePiranha. */
static const u8 pePot[14] = { 70, 71, 72, 73, 74, 75, 59, 60, 61, 62, 63, 64, 65, 66 };
static void PePlantsUpdate(void)
{
    s32 i, owner, chr;

    for (i = 0; i < 14; i++) {
        if (pePlantMdl[i] >= 0) {
            BoardModelKill(pePlantMdl[i]);
            pePlantMdl[i] = -1;
        }
        owner = PE_OWNER(i) - 1;
        if (owner < 0) {
            continue;
        }
        chr = GWPlayer[owner].character;
        pePlantMdl[i] = Mp1ModelAt(0x1D + (chr >= 0 && chr < 6 ? chr : 0), MP4(pePot[i]), 0.0f);
    }
}

static s32 PePiranhaSlot(s32 space)
{
    s32 i;

    for (i = 0; i < 14; i++) {
        if (MP4(pePiranha[i]) == space) {
            return i;
        }
    }
    return -1;
}

/* ovl 0x4A func_800F66D0: a CPU's answer (1 = Yes, 2 = No). D_800F7BA0 (CPU level > 0) / D_800F7BB4, index =
   place (0 first, 1 second/third, 2 last; func_8004FEBC counts stars x 1000 + coins) + 3 for slots 5-8, 6 for
   9-13, + 9 with 60+ coins; Yes when rand 0..99 < the value. One turn left: only on the last turn, Yes unless
   the richest other player is within 40 below .. 50 above. */
static const u8 pePlantOdds[2][18] = {
    { 60, 70, 70, 95, 80, 80, 60, 70, 80, 60, 70, 70, 70, 80, 80, 60, 70, 80 },
    { 70, 85, 95, 50, 60, 70, 80, 90, 100, 80, 90, 100, 70, 80, 90, 85, 95, 100 },
};

static s32 PeRank(s32 player)
{
    s32 i, n = 0;
    s32 me = GWStarsGet(player) * 1000 + BoardPlayerCoinsGet(player);

    for (i = 0; i < 4; i++) {
        if (i != player && GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i) > me) {
            n++;
        }
    }
    return n;
}

static BOOL PeComPlants(s32 player, s32 slot)
{
    s32 left = GWSystem.max_turn - GWSystem.turn;
    s32 coins = BoardPlayerCoinsGet(player);
    s32 i, rank, max;

    if (left >= 2) {
        rank = PeRank(player);
        i = (rank == 0) ? 0 : (rank < 3) ? 1 : 2;
        if (slot >= 9) {
            i += 6;
        }
        else if (slot >= 5) {
            i += 3;
        }
        if (coins >= 60) {
            i += 9;
        }
        return BoardRandMod(100) < pePlantOdds[GWPlayer[player].diff > 0][i];
    }
    if (GWSystem.turn != GWSystem.max_turn - 1) {
        return FALSE;
    }
    for (max = -1, i = 0; i < 4; i++) {
        if (i != player && BoardPlayerCoinsGet(i) > max) {
            max = BoardPlayerCoinsGet(i);
        }
    }
    return !(coins - 40 < max && max < coins + 50);
}

/* ovl 0x4A (planting): under 30 coins 0x195; else 0x1A3 Yes x30 / No / See Map; Yes: -30, the slot is the
   player's, the seed grows (0x198, 0x199); No: 0x197. */
static void PePlantBody(s32 player, s32 slot);

/* the seed 0x23 comes up at (-145, 0, 1440) and opens into the player's flower 0x1D + character */
static void PeGrow(s32 player)
{
    s32 chr = GWPlayer[player].character;
    s16 seed = Mp1EventModel(0x23, -145.0f, 0.0f, 1440.0f, 0.0f, 1.0f);
    s16 flower;
    s32 i;

    for (i = 1; i <= 20 * 2 && seed >= 0; i++) {
        float sc = (float)i / (20 * 2);

        BoardModelScaleSet(seed, sc, sc, sc);
        HuPrcVSleep();
    }
    HuPrcSleep(10 * 2);
    if (seed >= 0) {
        BoardModelVisibilitySet(seed, 0);
    }
    flower = Mp1EventModel(0x1D + (chr >= 0 && chr < 6 ? chr : 0), -145.0f, 0.0f, 1440.0f, 0.0f, 1.0f);
    for (i = 1; i <= 10 * 2 && flower >= 0; i++) {
        float sc = 0.3f + 0.9f * i / (10 * 2);

        BoardModelScaleSet(flower, sc, sc, sc);
        HuPrcVSleep();
    }
    if (flower >= 0) {
        BoardModelScaleSet(flower, 1.0f, 1.0f, 1.0f);
    }
    HuPrcSleep(20 * 2);
}

/* scene (func_800F77D0): picture dir 9, the Goomba 0xB at (-55, 0, 935) (MP1 walks him in from x 415), the player at
   (115, 0, 1520) facing him. The walk in and the seed growing (PeGrow: 0x23, then flower 0x1D + character at (-145, 0, 1440)). */
static void PePlant(s32 player, s32 slot)
{
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };
    static const Vec goombaAt = { -55.0f, 0.0f, 935.0f };

    s16 goomba;
    s32 i;

    Mp1EventSceneBeginDark(player, 9, &playerAt, &goombaAt);
    goomba = Mp1EventModel(0xB, 415.0f, goombaAt.y, goombaAt.z, -90.0f, 1.0f);
    Mp1SceneFadeIn();
    for (i = 1; i <= 40 * 2 && goomba >= 0; i++) { /* he walks in from x 415 */
        BoardModelPosSet(goomba, 415.0f + (goombaAt.x - 415.0f) * i / (40.0f * 2), goombaAt.y + MP1_SCENE_Y, goombaAt.z);
        HuPrcVSleep();
    }
    if (goomba >= 0) {
        BoardModelRotYSet(goomba, Mp1AngleTo((Vec *)&goombaAt, (Vec *)&playerAt));
    }
    PePlantBody(player, slot);
    Mp1EventSceneEnd(player);
}

static void PePlantBody(s32 player, s32 slot)
{
    s32 choice;

    if (BoardPlayerCoinsGet(player) < 30) {
        PeSay(PE_MES(0x195));
        return;
    }
    while (TRUE) {
        Mp1SePlay(0x435);
        BoardWinCreateChoice(2, PE_MES(0x1A3), -1, 0);
        if (GWPlayer[player].com) {
            Mp1ComChoiceSet(player, PeComPlants(player, slot) ? 0 : 1);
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
        Mp1SePlay(0x435);
        PeSay(PE_MES(0x197));
        return;
    }
    BoardPlayerCoinsAdd(player, -30);
    PE_OWNER(slot) = player + 1;
    PePlantsUpdate();
    PeGrow(player);
    PeSay(PE_MES(0x198));
    PeSay(PE_MES(0x199));
}

/* ovl 0x4C: the plant takes a Star from the player and gives it to its owner (max 99), the plant is gone. */
static void PePiranhaSteal(s32 player, s32 slot)
{
    static const Vec playerAt = { 115.0f, 0.0f, 1520.0f };
    static const Vec plantAt = { -80.0f, 0.0f, 1310.0f };
    s32 owner = PE_OWNER(slot) - 1;
    s32 chr = owner >= 0 ? GWPlayer[owner].character : 0;

    /* scene (func_800F718C): picture dir 9, the Piranha Plant 0xC at (-80, 0, 1310) turned to +x, the owner's
       flower 0x1D + character at (-145, 0, 1440), the player at (115, 0, 1520) facing the plant. TODO: the bite
       motions and the star flying to the owner (sounds 0x6D 0x44 0x9E 0x474). */
    Mp1EventSceneBeginDark(player, 9, &playerAt, &plantAt);
    Mp1EventModel(0xC, plantAt.x, plantAt.y, plantAt.z, 90.0f, 1.0f);
    Mp1EventModel(0x1D + (chr >= 0 && chr < 6 ? chr : 0), -145.0f, 0.0f, 1440.0f, 0.0f, 1.0f);
    Mp1SceneFadeIn();
    HuPrcSleep(26 * 2);
    Mp1SePlay(0x9D);
    HuPrcSleep(15 * 2);
    Mp1SePlay(0x9D);
    BoardPlayerStarsAdd(player, -1);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x6D);
    Mp1SePlay(0x44);
    HuPrcSleep(30 * 2);
    Mp1EventSceneEnd(player);
    if (owner >= 0 && GWStarsGet(owner) < 99) {
        BoardPlayerStarsAdd(owner, 1);
    }
    Mp1VoicePlay(player, 0x443);
    PE_OWNER(slot) = 0;
    PePlantsUpdate();
}

static BOOL PePiranhaLand(s32 player, s32 space)
{
    s32 slot = PePiranhaSlot(space);

    if (slot < 0) {
        return FALSE;
    }
    Mp3PlayerStop(player);
    if (PE_OWNER(slot) == 0) {
        if (BoardPlayerCoinsGet(player) >= 30) {
            PePlant(player, slot);
        }
        else {
            PeSay(PE_MES(0x1A4));
        }
        return TRUE;
    }
    if (PE_OWNER(slot) - 1 == player) {
        PeSay(PE_MES(0x1A6));
        return TRUE;
    }
    if (GWStarsGet(player) == 0) {
        PeSay(PE_MES(0x1A5));
        return TRUE;
    }
    PePiranhaSteal(player, slot);
    return TRUE;
}

/* func_800F6A48 after the pick (0x1A9): the Goomba walks to (295, 0, 785) (10 MP1 frames) and turns to the bed at
   (-100, 0, 1310); the picked seed (0x82 the winner, sound 0x98; 0x81 a dud, sound 0x9B) comes up out of the ground
   from (-200, -235, 1310) in 20 frames, turned to the player. A win: the Goomba hops (func_8004F00C 40, -5). */
static void PeSeedPop(s16 goomba, s32 player, BOOL win, const Vec *playerAt)
{
    static Vec walkTo = { 295.0f, 0.0f, 785.0f };
    static Vec bed = { -100.0f, 0.0f, 1310.0f };
    static Vec from = { -200.0f, -235.0f, 1310.0f };
    Vec g0, p;
    s16 seed;
    s32 i;

    if (goomba >= 0) {
        BoardModelPosGet(goomba, &g0);
        g0.y -= MP1_SCENE_Y;
        BoardModelRotYSet(goomba, Mp1AngleTo(&g0, &walkTo));
        for (i = 1; i <= 10 * 2; i++) {
            float t = (float)i / (10 * 2);

            BoardModelPosSet(goomba, g0.x + (walkTo.x - g0.x) * t, MP1_SCENE_Y, g0.z + (walkTo.z - g0.z) * t);
            HuPrcVSleep();
        }
        BoardModelRotYSet(goomba, Mp1AngleTo(&walkTo, &bed));
    }
    HuPrcSleep(15 * 2);
    seed = Mp1EventModel(win ? 0x82 : 0x81, from.x, from.y, from.z, Mp1AngleTo(&bed, (Vec *)playerAt), 1.0f);
    Mp1SePlay(win ? 0x98 : 0x9B);
    for (i = 1; i <= 20 * 2 && seed >= 0; i++) {
        float t = (float)i / (20 * 2);

        p.x = from.x + (bed.x - from.x) * t;
        p.y = from.y + (bed.y - from.y) * t + MP1_SCENE_Y;
        p.z = from.z + (bed.z - from.z) * t;
        BoardModelPosSetV(seed, &p);
        HuPrcVSleep();
    }
    HuPrcSleep(30 * 2);
    if (win && goomba >= 0) {
        float y = 0.0f, vy = 20.0f; /* 40 / -5 per MP1 frame at 30 Hz */

        do {
            y += vy;
            vy -= 1.25f;
            if (y < 0.0f) {
                y = 0.0f;
            }
            BoardModelPosSet(goomba, walkTo.x, y + MP1_SCENE_Y, walkTo.z);
            HuPrcVSleep();
        } while (y > 0.0f);
    }
}

/* ---- Flower Lottery (81, ovl 0x4B). Fee 10 (0 coins: 0x1AE free; under 10: 0x1AD takes all; else 0x1A7).
   Seeds picked before are greyed; 4 seeds, one winner (boardWork[19]); all four picked -> a new draw. A CPU
   picks at random. Win: 0x1AA (0x1AB with flag 0xD), the way to Bowser (chain 2); lose: 0x1AC, Toad (chain 0). ---- */
static void PeLottery(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 next[1];
    s32 i, n, choice;
    s32 avail[4];
    s16 goomba;
    static Vec playerAt = { 115.0f, 0.0f, 1520.0f };

    Mp3PlayerStop(player);
    if ((u32)(PE_SEEDS - 1) >= 3) {
        PE_SEEDS = 4;
        PE_WIN = BoardRandMod(4);
        for (i = 0; i < 4; i++) {
            PE_PICK(i) = 0;
        }
    }
    { /* scene (func_800F744C): picture dir 9, the Goomba 0xB at (-175, 0, 935), the player at (115, 0, 1520);
         the picked seed comes up after the pick (PeSeedPop) */
        static Vec goombaAt = { -175.0f, 0.0f, 935.0f };

        Mp1EventSceneBeginDark(player, 9, &playerAt, &goombaAt);
        goomba = Mp1EventModel(0xB, goombaAt.x, goombaAt.y, goombaAt.z, Mp1AngleTo(&goombaAt, &playerAt), 1.0f);
        Mp1SceneFadeIn();
    }
    if (coins == 0) {
        PeSay(PE_MES(0x1AE));
    }
    else if (coins < 10) {
        sprintf(peNum, "%d", coins);
        BoardWinCreate(2, PE_MES(0x1AD), -1);
        BoardWinInsertMesSet(PPC_MES_PTR(peNum), 0);
        BoardWinWait();
        BoardWinKill();
        BoardPlayerCoinsAdd(player, -coins);
    }
    else {
        Mp1SePlay(0x435);
        PeSay(PE_MES(0x1A7));
        BoardPlayerCoinsAdd(player, -10);
    }
    HuPrcSleep(30 * 2);
    for (n = 0, i = 0; i < 4; i++) {
        if (PE_PICK(i) == 0) {
            avail[n++] = i;
        }
    }
    Mp1SePlay(0x435);
    BoardWinCreateChoice(2, PE_MES(0x1A8), -1, 0);
    for (i = 0; i < 4; i++) {
        if (PE_PICK(i) != 0) {
            BoardWinChoiceDisable(i);
        }
    }
    if (GWPlayer[player].com) {
        /* func_800F6740: a random seed among those left; Down counts skip the greyed ones */
        s32 pick = avail[BoardRandMod(n)];
        s32 downs = 0;

        for (i = 0; i < pick; i++) {
            if (PE_PICK(i) == 0) {
                downs++;
            }
        }
        Mp1ComChoiceSet(player, downs);
    }
    BoardWinWait();
    choice = BoardWinChoiceGet();
    BoardWinKill();
    if (choice < 0 || choice > 3 || PE_PICK(choice) != 0) {
        choice = avail[0];
    }
    PE_PICK(choice) = player + 1;
    PE_SEEDS--;
    PeSay(PE_MES(0x1A9));
    PeSeedPop(goomba, player, choice == PE_WIN, &playerAt);
    if (choice == PE_WIN) {
        Mp1VoicePlay(player, 0x44A);
        Mp1SePlay(0xA6);
        PeSay(PE_MES(0x1AA));
        PE_ROUTE = 1;
        next[0] = MP4(82);
    }
    else {
        Mp1VoicePlay(player, 0x451);
        PeSay(PE_MES(0x1AC));
        PE_ROUTE = 0;
        next[0] = MP4(86);
    }
    Mp1EventSceneEnd(player);
    Mp3NavLinksSet(MP4(PE_LOTTERY), 1, next); /* func_800F7430: chain 2 [0] or chain 0 [0] */
}

/* ---- Bowser (85, ovl 0x49): 0 coins 0x1A0, 0x1A1; under 20: 0x19D, 0x19E, all coins, 0x19F; else 0x19A, the
   Bowser Cake comes down, 0x19B, -20, 0x19C. ---- */
static void PeBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    Mp3PlayerStop(player);
    Mp1SePlay(0x46A);
    if (coins == 0) {
        PeSay(PE_MES(0x1A0));
        Mp1SePlay(0x46A);
        PeSay(PE_MES(0x1A1));
        return;
    }
    if (coins < 20) {
        PeSay(PE_MES(0x19D));
        PeSay(PE_MES(0x19E));
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
        Mp1VoicePlay(player, 0x44A);
        HuPrcSleep(30 * 2);
        Mp1SePlay(0x469);
        PeSay(PE_MES(0x19F));
        return;
    }
    PeSay(PE_MES(0x19A));
    Mp1VisitPropDrop(); /* floats down, then a pause */
    PeSay(PE_MES(0x19B));
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerCoinsAdd(player, -20);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x469);
    PeSay(PE_MES(0x19C));
}

static void PeBowserVisit(s32 player)
{
    static const Vec prop = { 30.0f, 120.0f, 1475.0f }; /* the overlay's prop at its resting place */

    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBegin(player, 10, 0x80, &prop);
    PeBowserVisitBody(player);
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
}

static s32 PeWalk(s32 player, s32 space, s32 back)
{
    if (space == MP4(PE_STAR)) { /* func_800F76FC: ovl 0x44 */
        Mp1StarBuy(player, 293);
        return 1;
    }
    if (space == MP4(PE_KOOPA)) { /* func_800F76C8 -> func_800F75F8 (laps, ovl 0x5F) */
        Mp1KoopaPass(player, PE_TALK);
        return 0;
    }
    if (space == MP4(PE_LOTTERY)) { /* func_800F73F4: ovl 0x4B */
        PeLottery(player);
        return 0;
    }
    if (space == MP4(PE_BOWSER)) { /* func_800F7468: ovl 0x49 */
        PeBowserVisit(player);
        return 0;
    }
    return 0;
}

static BOOL PeLand(s32 player, s32 space)
{
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, PE_TALK);
        return TRUE;
    }
    if (PePiranhaLand(player, space)) {
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* 31 / 51: Chance Time (func_800F79BC) */
}

static s32 PeStarNext(s32 placed)
{
    return 0;
}

static BOOL PeStarShow(s32 player)
{
    return TRUE; /* the Star never moves */
}

static const Mp3BoardDef peDef = { NULL, PeWalk, PeLand, PeStarNext, NULL, NULL, NULL, PeStarShow };

static const Mp1Place pePlaces[] = {
    { 0x39, 58, -1, 1.0f, 0.0f },
    { 0x23, 70, -1, 0.8f, 0.0f },
    { 0x23, 71, -1, 0.8f, 0.0f },
    { 0x23, 72, -1, 0.8f, 0.0f },
    { 0x23, 73, -1, 0.8f, 0.0f },
    { 0x23, 74, -1, 0.8f, 0.0f },
    { 0x23, 75, -1, 0.8f, 0.0f },
    { 0x23, 59, -1, 0.8f, 0.0f },
    { 0x23, 60, -1, 0.8f, 0.0f },
    { 0x23, 61, -1, 0.8f, 0.0f },
    { 0x23, 62, -1, 0.8f, 0.0f },
    { 0x23, 63, -1, 0.8f, 0.0f },
    { 0x23, 64, -1, 0.8f, 0.0f },
    { 0x23, 65, -1, 0.8f, 0.0f },
    { 0x23, 66, -1, 0.8f, 0.0f },
};

void Mp1PeachCreate(void)
{
    s32 i;

    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* Entrypoint 1 (func_800F6ABC) */
        for (i = 0; i < 14; i++) {
            PE_OWNER(i) = 0;
        }
        PE_SEEDS = 4;
        PE_WIN = BoardRandMod(4);
        for (i = 0; i < 4; i++) {
            PE_PICK(i) = 0;
        }
        PE_ROUTE = 0;
    }
    BoardSpaceInit(PE_FILE(0));
    Mp1StarInit(NULL);
    Mp3BoardCreate(&peDef);
    Mp1PlacesCreate(pePlaces, sizeof(pePlaces) / sizeof(pePlaces[0]));
    PePlantsUpdate();
    peHostMdl[0] = Mp1ModelAt(0x3B, MP4(67), 0.0f); /* Bowser by the cake (ovl 0x49) */
    peHostMdl[1] = Mp1ModelAt(0x0B, MP4(69), 0.0f); /* the Goomba of the Flower Lottery (ovl 0x4B) */
    peHostMdl[2] = Mp1ModelAt(0x3A, MP4(68), 0.0f); /* Toad by the fixed star (ovl 0x44) */
}

void Mp1PeachDestroy(void)
{
    s32 i;

    for (i = 0; i < 14; i++) {
        if (pePlantMdl[i] >= 0) {
            BoardModelKill(pePlantMdl[i]);
            pePlantMdl[i] = -1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (peHostMdl[i] >= 0) {
            BoardModelKill(peHostMdl[i]);
            peHostMdl[i] = -1;
        }
    }
    Mp3BoardKill();
    BoardSpaceDestroy();
}
