/* DK's Jungle Adventure (Mario Party 1 board 1, ROM board overlay 0x36, space file MainFS 10/69, picture HVQ dir 0).
   MP1 thread 12-20, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay asm; findings in
   mp1-port/boards/RESEARCH.md. Data: data/w41.bin (mp1-port/tools/make_w4n.py <rom> 1). In progress. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp1board.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/view.h"
#include "game/board/item3.h" /* M3G_* text glyphs */
#include "game/board/mp6hook.h" /* boardComBranchHook */
#include "game/data.h"
#include "ext_math.h" /* atan2d */
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/board/main.h"
#include "dolphin/os.h"

#define DK_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))

/* star spots: D_800F9900 spaces, D_800F98D0 order, D_800F98E0 keep (Toads stand at D_800F9910 97 110 109 114 113
   95 96, the archive's star-host spaces) */
static const Mp1StarDef dkStar = { { 119, 128, 127, 132, 131, 117, 118 }, { 3, 5, 6, 0, 1, 2, 4 }, { 0, 0, 0, 1, 1, 1, 3 } };

#define MP4(mp1) ((mp1) + 1)

/* ---- MP1 text (mp1-port/tools/mk_mp1_mes.py) ---- */
static const Mp1Mes dkMesTbl[] = {
#include "mp1board/dk_mes.inc"
};
#define DK_MES(id) Mp1MesGet(dkMesTbl, sizeof(dkMesTbl) / sizeof(dkMesTbl[0]), (id))

static s32 DkDoorOf(s32 space);
static void DkDoorScale(s32 d, BOOL open);
static s8 dkDoorOpen[2];

/* ---- the three Whomps (GwCommon+0x54/0x56/0x58 = board_data 20-22). A Whomp blocks one way of its junction;
   the other way is free. Passing the first space of a way moves the Whomp behind the player (func_800F8248 /
   func_800F8114): state 1 when the player went the state-0 free way. Going the blocked way costs 10 coins
   (ovl 0x47: "You wanna go down this path I'm on?"); short of 10 the player is told so and goes the free way
   (func_800F7A1C, func_800F7C6C, func_800F7EC0). ---- */
#define DK_GATE(g) (GWSystem.board_data[MP1_BOARD_DATA + (g)])
typedef struct {
    s16 space;   /* the junction (D_800F997C) */
    s16 free[2]; /* the free way's first space in state 0 / 1 (chains 3/1, 15/14, 6/5) */
    s16 spot[2]; /* where the Whomp stands in state 0 / 1 (D_800F996C, D_800F9974) */
} DkGate;
static const DkGate dkGate[3] = {
    { 116, { 69, 72 }, { 104, 101 } },
    { 126, { 56, 66 }, { 102, 108 } },
    { 133, { 26, 37 }, { 103, 94 } },
};
#define DK_GATE_COINS 10
static s16 dkWhompMdl[3] = { -1, -1, -1 };

static void DkWhompPlace(s32 g)
{
    Vec pos, at;

    if (dkWhompMdl[g] < 0) {
        return;
    }
    BoardSpacePosGet(0, MP4(dkGate[g].spot[DK_GATE(g) & 1]), &pos);
    BoardSpacePosGet(0, MP4(dkGate[g].space), &at);
    BoardModelPosSetV(dkWhompMdl[g], &pos);
    BoardModelRotYSet(dkWhompMdl[g], Mp1AngleTo(&pos, &at));
}

/* func_800F8114: motion 0, turn to the new spot (10 frames), walk there (25), turn back to the junction (10) */
static void DkWhompMove(s32 g, s32 state)
{
    if ((DK_GATE(g) & 1) == state) {
        return;
    }
    DK_GATE(g) = state;
    if (dkWhompMdl[g] < 0) {
        return;
    }
    Mp1ModelWalkTo(dkWhompMdl[g], MP4(dkGate[g].spot[state]), MP4(dkGate[g].space), 10, 25);
}

static s32 DkGateOf(s32 space)
{
    s32 g;

    for (g = 0; g < 3; g++) {
        if (space == MP4(dkGate[g].space)) {
            return g;
        }
    }
    return -1;
}

static void DkGateWalk(s32 player, s32 g)
{
    s32 next[2];

    Mp3PlayerStop(player);
    next[0] = MP4(dkGate[g].free[DK_GATE(g) & 1]);
    if (BoardPlayerCoinsGet(player) < DK_GATE_COINS) {
        BoardWinCreate(2, DK_MES(0x18B), -1);
        Mp1SePlay(0x8F);
        BoardWinWait();
        BoardWinKill();
        Mp3NavLinksSet(MP4(dkGate[g].space), 1, next);
        return;
    }
    next[1] = MP4(dkGate[g].free[(DK_GATE(g) & 1) ^ 1]);
    Mp3NavLinksSet(MP4(dkGate[g].space), 2, next);
}

/* ovl 0x47 func_800F6924: the Whomp's question; 0 pay, 1 nope, 2 see the map (then asked again) */
static s32 DkGatePick(s32 player, s32 to)
{
    s32 g = DkGateOf(GWPlayer[player].space_curr);
    s32 d = DkDoorOf(GWPlayer[player].space_curr);
    s32 choice;

    if (d >= 0 && dkDoorOpen[d]) {
        DkDoorScale(d, FALSE);
        return to;
    }
    if (g < 0 || to != MP4(dkGate[g].free[(DK_GATE(g) & 1) ^ 1])) {
        return to;
    }
    while (TRUE) {
        Mp1SePlay(0x8F);
        BoardWinCreateChoice(2, DK_MES(0x187), -1, 0);
        BoardWinInsertMesSet(PPC_MES_PTR(""), 0);
        Mp1ComChoiceSet(player, BoardPlayerCoinsGet(player) < DK_GATE_COINS ? 1 : 0); /* ovl 0x47 func_800F66D0 */
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 2) {
            Mp1SceneMap(player);
            continue;
        }
        break;
    }
    if (choice == 0) {
        BoardPlayerCoinsAdd(player, -DK_GATE_COINS);
        BoardWinCreate(2, DK_MES(0x188), -1);
        BoardWinWait();
        BoardWinKill();
        DkWhompMove(g, (DK_GATE(g) & 1) ^ 1); /* ovl 0x47 toggles GwCommon+0x54 + gate; the Whomp steps aside */
        return to;
    }
    BoardWinCreate(2, DK_MES(0x189), -1);
    BoardWinWait();
    BoardWinKill();
    return MP4(dkGate[g].free[DK_GATE(g) & 1]);
}

static s32 DkWayPass(s32 space)
{
    s32 g;

    for (g = 0; g < 3; g++) {
        if (space == MP4(dkGate[g].free[0])) {
            DkWhompMove(g, 1);
            return TRUE;
        }
        if (space == MP4(dkGate[g].free[1])) {
            DkWhompMove(g, 0);
            return TRUE;
        }
    }
    return FALSE;
}

/* ---- the two doors (models 0x29 at 100 / 99, facing 122 / 123): func_800F8FC4 / func_800F91B4. Under 20 coins
   a voice behind the door turns the player away (msg 0x186, the free way); with 20 the door sinks into the ground
   (func_800F8EBC: y scale 1 -> 0 by 0.05 a frame, sounds 0x92 / 0x93), the player picks a way and the door comes
   back up (func_800F8DC8). No coins are paid. ---- */
typedef struct {
    s16 space;   /* the junction */
    s16 freeWay; /* first space of the way everyone may take (chain 10 / 16) */
    s16 doorWay; /* first space of the way behind the door (chain 11 / 8) */
    s16 spot;    /* where the door stands (D_800F9990) */
} DkDoor;
static const DkDoor dkDoor[2] = {
    { 122, 87, 77, 100 },
    { 123, 46, 42, 99 },
};
#define DK_DOOR_COINS 20
static s16 dkDoorMdl[2] = { -1, -1 };

static s32 DkDoorOf(s32 space)
{
    s32 d;

    for (d = 0; d < 2; d++) {
        if (space == MP4(dkDoor[d].space)) {
            return d;
        }
    }
    return -1;
}

static void DkDoorScale(s32 d, BOOL open)
{
    Vec scale;
    float y = open ? 1.0f : 0.0f;

    HuPrcSleep(5 * 2);
    Mp1SePlay(0x92);
    while (TRUE) {
        y += open ? -0.05f : 0.05f;
        if (open ? (y <= 0.0f) : (y >= 1.0f)) {
            break;
        }
        if (dkDoorMdl[d] >= 0) {
            BoardModelScaleGet(dkDoorMdl[d], &scale);
            BoardModelScaleSet(dkDoorMdl[d], scale.x, y * scale.x, scale.z);
        }
        HuPrcSleep(2);
    }
    if (dkDoorMdl[d] >= 0) {
        BoardModelScaleGet(dkDoorMdl[d], &scale);
        BoardModelScaleSet(dkDoorMdl[d], scale.x, open ? 0.0f : scale.x, scale.z);
    }
    Mp1SePlay(0x93);
    dkDoorOpen[d] = open;
}

static void DkDoorWalk(s32 player, s32 d)
{
    s32 next[2];

    Mp3PlayerStop(player);
    next[0] = MP4(dkDoor[d].freeWay);
    if (BoardPlayerCoinsGet(player) < DK_DOOR_COINS) {
        BoardWinCreate(2, DK_MES(0x186), -1);
        BoardWinWait();
        BoardWinKill();
        Mp3NavLinksSet(MP4(dkDoor[d].space), 1, next);
        return;
    }
    DkDoorScale(d, TRUE);
    next[1] = MP4(dkDoor[d].doorWay);
    Mp3NavLinksSet(MP4(dkDoor[d].space), 2, next); /* CPUs: DkComBranch */
}

/* ---- the boulder (land on a ? Space, func_800F8A00). Only players on the boulder's way (chain 17: the top row
   from 55 to the middle column down to 73) are hit; with nobody there: "Huh? Nothing happened!?!" (0x194).
   The boulder (model 0x26, scale 0.8) rolls from space 0 down chain 12's points D_800F9FCC (1-7) at 20 MP1 units a
   frame, hopping at 6 (vy 38, gravity -2), the camera on it (func_800F8978); sounds 0x8B roll, 0x8D bump. Each
   player on the way (func_800F869C) waits until it is 310 units off, screams (voice 0x45F), runs on to the end of
   the way at 20 a frame (jump at 124: vy 40, gravity -5; at 36 stops, looks back for 30 frames), then goes on to
   chain 9 index 1 (space 63) and stands there. ---- */
static const s16 dkBoulderWay[] = { 55, 54, 53, 51, 50, 127, 49, 48, 47, 124, 125, 42, 40, 36, 35, 34, 33, 32, 131,
    31, 29, 28, 73, 63 };
static const s16 dkBoulderPath[] = { 1, 2, 3, 4, 5, 6, 7 };
/* MP1 runtime units = MP4 units (space file x 5 is already in the board data): no MP3_BOARD_UNIT here. 12-24 fix:
   these were x5 (boulder 5x too fast, runners left too early). Also DkHop moved from the boulder's live position
   (set() updates it every frame), so the boulder overshot each step and its hop climbed away: the "stuck" boulder. */
#define DK_BOULDER_NEAR 310.0f
#define DK_SPEED (20.0f / 2.0f) /* 20 MP1 units a 30 Hz frame, per 60 Hz frame */
#define DK_BOULDER_RADIUS 60.0f /* GUESS: model 0x26 x0.8, for the rolling turn */
static s16 dkBoulderMdl = -1;
static Vec dkBoulderPos;
static BOOL dkBoulderOn;
static s32 dkFleeN; /* runners still going (the boulder waits for them; not HuPrcChildWatch: the event can run in a
                       process that has other, lasting children, which hung the event on 12-24) */

static s32 DkBoulderWayIdx(s32 space)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(dkBoulderWay) / sizeof(dkBoulderWay[0])) - 1; i++) {
        if (MP4(dkBoulderWay[i]) == space) {
            return i;
        }
    }
    return -1;
}

/* move at DK_SPEED; jump: MP1 vy / gravity per 30 Hz frame */
static void DkHop(Vec *pos, Vec *to, float vy, float g, void (*set)(s32, Vec *), s32 who)
{
    Vec d, from = *pos; /* pos may be the boulder's own position, which set() moves every frame */
    float dist, y = 0.0f;
    s32 i, n;

    VECSubtract(to, &from, &d);
    dist = VECMag(&d);
    n = (s32)(dist / DK_SPEED) + 1;
    for (i = 1; i <= n; i++) {
        Vec p;

        if (vy != 0.0f || y > 0.0f) {
            y += vy / 2.0f;
            vy += g / 2.0f; /* vy stays in 30 Hz units: half a step a 60 Hz frame, half the gravity */
            if (y < 0.0f) {
                y = 0.0f;
            }
        }
        p.x = from.x + d.x * i / n;
        p.y = from.y + d.y * i / n + y;
        p.z = from.z + d.z * i / n;
        set(who, &p);
        HuPrcVSleep();
    }
    *pos = *to;
}

static float dkBoulderRoll, dkBoulderYaw;

/* moves the boulder and turns it the way it rolls (forward along its path, MP1 spins it as it goes) */
static void DkBoulderPosSet(s32 who, Vec *p)
{
    float dx = p->x - dkBoulderPos.x, dz = p->z - dkBoulderPos.z;
    float d = sqrtf(dx * dx + dz * dz);

    if (d > 0.01f) {
        dkBoulderYaw = atan2d(dx, dz);
        dkBoulderRoll += d / DK_BOULDER_RADIUS * (180.0f / M_PI);
        if (dkBoulderRoll >= 360.0f) {
            dkBoulderRoll -= 360.0f;
        }
    }
    dkBoulderPos = *p;
    if (dkBoulderMdl >= 0) {
        BoardModelPosSetV(dkBoulderMdl, p);
        BoardModelRotSet(dkBoulderMdl, dkBoulderRoll, dkBoulderYaw, 0.0f);
    }
}

static void DkPlayerPosSet(s32 who, Vec *p)
{
    BoardPlayerPosSetV(who, p);
}

static void DkFleeProc(void)
{
    s32 player = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 i = DkBoulderWayIdx(GWPlayer[player].space_curr);
    Vec pos, to;

    BoardPlayerPosGet(player, &pos);
    while (dkBoulderOn && VECDistance(&pos, &dkBoulderPos) >= DK_BOULDER_NEAR) {
        BoardPlayerRotYSet(player, Mp1AngleTo(&pos, &dkBoulderPos));
        HuPrcVSleep();
    }
    Mp1VoicePlay(player, 0x45F);
    BoardPlayerMotionShiftSet(player, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i++; i < (s32)(sizeof(dkBoulderWay) / sizeof(dkBoulderWay[0])); i++) {
        BoardSpacePosGet(0, MP4(dkBoulderWay[i]), &to);
        BoardPlayerRotYSet(player, Mp1AngleTo(&pos, &to));
        if (dkBoulderWay[i] == 124) {
            BoardPlayerMotionShiftSet(player, 4, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            DkHop(&pos, &to, 40.0f, -5.0f, DkPlayerPosSet, player);
            BoardPlayerMotionShiftSet(player, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        } else {
            DkHop(&pos, &to, 0.0f, 0.0f, DkPlayerPosSet, player);
        }
        GWPlayer[player].space_curr = MP4(dkBoulderWay[i]);
        if (dkBoulderWay[i] == 36) {
            BoardPlayerIdleSet(player);
            BoardPlayerRotYSet(player, Mp1AngleTo(&pos, &dkBoulderPos));
            HuPrcSleep(30 * 2);
            BoardPlayerMotionShiftSet(player, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
    }
    BoardPlayerIdleSet(player);
    dkFleeN--;
    HuPrcEnd();
}

static void DkBoulderExec(s32 player)
{
    s32 i, n = 0;
    Vec to;
    HUPROCESS *proc;

    dkBoulderOn = TRUE;
    dkFleeN = 0;
    BoardSpacePosGet(0, MP4(0), &dkBoulderPos);
    for (i = 0; i < 4; i++) {
        if (DkBoulderWayIdx(GWPlayer[i].space_curr) >= 0) {
            proc = HuPrcChildCreate(DkFleeProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
            proc->user_data = (void *)(intptr_t)(i);
            n++;
            dkFleeN++;
        }
    }
    if (n == 0) {
        dkBoulderOn = FALSE;
        Mp3PlayerStop(player);
        BoardWinCreate(2, DK_MES(0x194), -1);
        BoardWinWait();
        BoardWinKill();
        return;
    }
    if (dkBoulderMdl >= 0) {
        BoardModelVisibilitySet(dkBoulderMdl, TRUE);
        BoardModelPosSetV(dkBoulderMdl, &dkBoulderPos);
        BoardCameraTargetModelSet(dkBoulderMdl);
    }
    HuPrcSleep(30 * 2);
    Mp1SePlay(0x8B);
    for (i = 0; i < (s32)(sizeof(dkBoulderPath) / sizeof(dkBoulderPath[0])); i++) {
        BoardSpacePosGet(0, MP4(dkBoulderPath[i]), &to);
        DkHop(&dkBoulderPos, &to, 0.0f, 0.0f, DkBoulderPosSet, 0);
        if (dkBoulderPath[i] == 6 && i + 1 < (s32)(sizeof(dkBoulderPath) / sizeof(dkBoulderPath[0]))) {
            Mp1SePlay(0x8D);
            BoardSpacePosGet(0, MP4(dkBoulderPath[i + 1]), &to);
            DkHop(&dkBoulderPos, &to, 38.0f, -2.0f, DkBoulderPosSet, 0);
            Mp1SePlay(0x8D);
            i++;
        }
    }
    if (dkBoulderMdl >= 0) {
        BoardModelVisibilitySet(dkBoulderMdl, FALSE);
    }
    dkBoulderOn = FALSE;
    HuPrcSleep(30 * 2);
    for (i = 0; dkFleeN > 0 && i < 60 * 60; i++) {
        HuPrcVSleep();
    }
    if (dkFleeN > 0) {
        OSReport("mp1dk: boulder: %d runner(s) still going after 60 s, going on\n", (int)dkFleeN);
    }
    BoardCameraTargetPlayerSet(player);
}

/* ---- Bowser (pass space 130, func_800F9804: face 112, ovl 0x48 in the talk scene: Bowser model 6 x1.5 at
   (-115, 0, 1120), the player at (115, 0, 1520), the Gold-plated Bowser Statue (model 0x28) floats down from y 350 to
   65 spinning). No coins: 0x192, 0x193. Under 10: 0x18F, 0x190, takes them all, 0x191 (laugh 0x469). Else 0x18C,
   the statue comes down, 0x18D, -10 coins, 0x18E (laugh). The player's sad voice 0x44A. ---- */
static void DkBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    Mp3PlayerStop(player);
    Mp1SePlay(0x46A);
    if (coins == 0) {
        BoardWinCreate(2, DK_MES(0x192), -1);
        BoardWinWait();
        BoardWinCreate(2, DK_MES(0x193), -1);
        Mp1SePlay(0x46A);
        BoardWinWait();
        BoardWinKill();
        return;
    }
    if (coins < 10) {
        BoardWinCreate(2, DK_MES(0x18F), -1);
        BoardWinWait();
        BoardWinCreate(2, DK_MES(0x190), -1);
        BoardWinWait();
        BoardWinKill();
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
        Mp1VoicePlay(player, 0x44A);
        HuPrcSleep(30 * 2);
        BoardWinCreate(2, DK_MES(0x191), -1);
        Mp1SePlay(0x469);
        BoardWinWait();
        BoardWinKill();
        return;
    }
    BoardWinCreate(2, DK_MES(0x18C), -1);
    BoardWinWait();
    BoardWinKill();
    Mp1VisitPropDrop(); /* floats down, then a pause */
    BoardWinCreate(2, DK_MES(0x18D), -1);
    BoardWinWait();
    BoardWinKill();
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerCoinsAdd(player, -10);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(30 * 2);
    BoardWinCreate(2, DK_MES(0x18E), -1);
    Mp1SePlay(0x469);
    BoardWinWait();
    BoardWinKill();
}

static void DkBowserVisit(s32 player)
{
    static const Vec prop = { 30.0f, 65.0f, 1475.0f }; /* the overlay's prop at its resting place */

    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBegin(player, 2, 0x28, &prop);
    DkBowserVisitBody(player);
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
}

static void DkTurn(s32 player)
{
    Mp1StarTypesApply();
}

static s32 DkWalk(s32 player, s32 space, s32 back)
{
    s32 g = DkGateOf(space);

    if (Mp1StarSpotKind(space) == 1) { /* func_800F96A8: the star's spot */
        Mp1StarBuy(player, 286);
        return 1;
    }
    if (g >= 0) {
        DkGateWalk(player, g);
        return 0;
    }
    if (DkDoorOf(space) >= 0) {
        DkDoorWalk(player, DkDoorOf(space));
        return 0;
    }
    if (space == MP4(129) || space == MP4(10)) { /* Boo (func_800F9798: face 111 / 98, ovl 0x65) */
        Mp1BooExec(player);
        return 0;
    }
    if (space == MP4(130)) {
        DkBowserVisit(player);
        return 0;
    }
    if (space == MP4(121)) { /* Koopa (func_800F9674), talk picture HVQ dir 2 */
        Mp1KoopaPass(player, 2);
        return 0;
    }
    DkWayPass(space);
    return 0;
}

static const s16 dkBoulderSpaces[] = { 47, 51, 53, 34, 33, 89, 22, 13, 12 }; /* the ? Spaces (act 3 func_800F8A00) */

static BOOL DkLand(s32 player, s32 space)
{
    s32 i;

    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space: DK's talk picture */
        Mp1BowserSpaceExec(player, 2);
        return TRUE;
    }

    for (i = 0; i < (s32)(sizeof(dkBoulderSpaces) / sizeof(dkBoulderSpaces[0])); i++) {
        if (space == MP4(dkBoulderSpaces[i])) {
            DkBoulderExec(player);
            return TRUE;
        }
    }
    return Mp1LandCommon(player, space);
}

/* ---- the CPU at the Whomp junctions (func_800F7A1C / 7C6C / 7EC0) and the doors (func_800F8FC4 / 91B4): the
   tree's answer = Down presses in DirectionPrompt over the option list (D_800F9F5C {72, 69}, 9F7C {66, 56}, 9F9C
   {26, 37}, 9FEC {77, 87}, A004 {42, 46}); type 4 nodes read the Whomps' states (boardWork 0-2). Only asked when
   both ways are open (enough coins). ---- */
#include "mp1board/dk_com.inc"

static s32 DkWork(s32 k)
{
    return (k >= 0 && k < 3) ? DK_GATE(k) : 0;
}

typedef struct {
    s16 space;
    s16 way[2];
    const Mp1ComNode *com;
} DkSplit;
static const DkSplit dkSplit[5] = {
    { 116, { 72, 69 }, dkComGate116 },
    { 126, { 66, 56 }, dkComGate126 },
    { 133, { 26, 37 }, dkComGate133 },
    { 122, { 77, 87 }, dkComDoor122 },
    { 123, { 42, 46 }, dkComDoor123 },
};

static s16 DkComBranch(s32 player, s16 space)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 i;

    if (sp == NULL || sp->link_cnt < 2) {
        return -1;
    }
    for (i = 0; i < 5; i++) {
        if (space == MP4(dkSplit[i].space)) {
            return MP4(dkSplit[i].way[Mp1ComTreeRun(player, dkSplit[i].com, DkWork) ? 1 : 0]);
        }
    }
    return -1;
}

static const Mp3BoardDef dkDef = { NULL, DkWalk, DkLand, Mp1StarNext, NULL, NULL, DkGatePick, Mp1StarShow };

/* the board's own models (ovl 0x36 func_800F6E60 ..): Whomps 0x0A x0.8 at their gate spots (D_800F9974), doors 0x29 at
   100 / 99 facing their junctions, the two Boos 0x6A x0.6 at 111 / 98, the boulder 0x26 x0.8 (shown when it rolls) */
static s16 dkBooMdl[2] = { -1, -1 };

static void DkModelsCreate(void)
{
    static const s16 booSpace[2] = { 111, 98 };
    Vec a, b;
    s32 i;

    for (i = 0; i < 3; i++) {
        dkWhompMdl[i] = Mp1ModelCreate(0x0A);
        if (dkWhompMdl[i] >= 0) {
            BoardModelScaleSet(dkWhompMdl[i], 0.8f * 0.5f, 0.8f * 0.5f, 0.8f * 0.5f); /* table 0.5 x the overlay's 0.8 */
        }
        DkWhompPlace(i);
    }
    for (i = 0; i < 2; i++) {
        BoardSpacePosGet(0, MP4(dkDoor[i].spot), &a);
        BoardSpacePosGet(0, MP4(dkDoor[i].space), &b);
        dkDoorMdl[i] = Mp1ModelAt(0x29, MP4(dkDoor[i].spot), Mp1AngleTo(&a, &b));
        dkBooMdl[i] = Mp1ModelAt(0x6A, MP4(booSpace[i]), 0.0f);
        if (dkBooMdl[i] >= 0) {
            BoardModelScaleSet(dkBooMdl[i], 0.6f, 0.6f, 0.6f);
            BoardSpacePosGet(0, MP4(booSpace[i]), &a);
            a.y += 100.0f; /* field 0x30 = 100, as on every board's 0x6A */
            BoardModelPosSetV(dkBooMdl[i], &a);
        }
    }
    dkBoulderMdl = Mp1ModelCreate(0x26);
    if (dkBoulderMdl >= 0) {
        BoardModelScaleSet(dkBoulderMdl, 0.8f, 0.8f, 0.8f);
        BoardModelVisibilitySet(dkBoulderMdl, FALSE);
    }
}

void Mp1DkCreate(void)
{
    BoardSpaceInit(DK_FILE(0));
    Mp1StarInit(&dkStar);
    Mp3BoardCreate(&dkDef);
    Mp3TurnHookSet(DkTurn);
    boardComBranchHook = DkComBranch;
    DkModelsCreate();
}

void Mp1DkDestroy(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (dkWhompMdl[i] >= 0) {
            BoardModelKill(dkWhompMdl[i]);
            dkWhompMdl[i] = -1;
        }
    }
    for (i = 0; i < 2; i++) {
        if (dkDoorMdl[i] >= 0) {
            BoardModelKill(dkDoorMdl[i]);
            dkDoorMdl[i] = -1;
        }
        if (dkBooMdl[i] >= 0) {
            BoardModelKill(dkBooMdl[i]);
            dkBooMdl[i] = -1;
        }
    }
    if (dkBoulderMdl >= 0) {
        BoardModelKill(dkBoulderMdl);
        dkBoulderMdl = -1;
    }
    boardComBranchHook = NULL;
    Mp3TurnHookSet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
