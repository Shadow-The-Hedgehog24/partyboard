/* Yoshi's Tropical Island (Mario Party 1 board 3, ROM board overlay 0x38, space file MainFS 10/71, picture HVQ
   dir 18, talk picture dir 20). MP1 thread 12-20, ported from the MP1 decomp (github.com/mariopartyrd/marioparty)
   overlay asm + C (ovl 0x4D Thwomp toll, 0x4E Toad / Bowser swap, 0x4F Bowser Tube); findings in
   mp1-port/boards/RESEARCH.md. Data: data/w43.bin (mp1-port/tools/make_w4n.py <rom> 3). In progress. */
#include "game/board/main.h"
#include "ext_math.h" /* v17z426: sind / cosd / atan2d are macros there (without it they were calls to missing functions) */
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
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/window.h"
#include "game/pad.h"
#include "stdio.h"
#include "dolphin/os.h"

#define YO_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define YO_TALK 20      /* talk picture HVQ dir */
#define YO_KOOPA 71     /* end of chain 2: Koopa (func_800F7DF0), then chain 6 [1] */
#define YO_BOO 73
#define YO_STAR_HOST 300 /* Toad's board lines 0x12C.. (Mp1StarBuy) */

/* The star never moves by itself: Toad stands on one island and Bowser on the other (Toad model 0x3A / Bowser
   0x3B at D_800F8058 [0x5E & 1] / [^ 1] = 58 / 59); 74 / 76 are their spaces: the one with Toad is the Star
   (type 5), the other one invisible (func_800F6B40). The ? Spaces swap them (ovl 0x4E). */
static const s16 yoSpot[2] = { 76, 74 }; /* star slot 0 / 1 (make_w4n star=[76, 74], hosts 59 / 58) */

/* board_data (MP1 GwCommon.boardWork) */
#define YO_TOLL(g) (GWSystem.board_data[20 + (g)]) /* boardWork[0] / [1]: the last toll paid (pay more than this) */
#define YO_GATE (GWSystem.board_data[22])          /* boardWork[2] (+0x58): the Thwomp being paid */
#define YO_PAID (GWSystem.board_data[23])          /* boardWork[3] (+0x5A): paid, the Thwomp is up */
#define YO_SWAP (GWSystem.board_data[24])          /* boardWork[5] (+0x5E): 1 = Toad at 76 (start), 0 = at 74 */

static const Mp1Mes yoMesTbl[] = {
#include "mp1board/yoshi_mes.inc"
};
#define YO_MES(id) Mp1MesGet(yoMesTbl, sizeof(yoMesTbl) / sizeof(yoMesTbl[0]), (id))

static char yoNum[8];

static void YoSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

static void YoSayNum(u32 mes, s32 n)
{
    sprintf(yoNum, "%d", n);
    BoardWinCreate(2, mes, -1);
    BoardWinInsertMesSet(PPC_MES_PTR(yoNum), 0);
    BoardWinWait();
    BoardWinKill();
}

static s32 YoWork(s32 k)
{
    switch (k) {
        case 0: return YO_TOLL(0);
        case 1: return YO_TOLL(1);
        case 2: return YO_GATE;
        case 3: return YO_PAID;
        case 5: return YO_SWAP;
    }
    return 0;
}

/* func_800F7598(gate, extra): more than toll + extra coins; the trees' type 6 tests */
static BOOL YoTollHas(s32 g, s32 extra)
{
    return BoardPlayerCoinsGet(GWSystem.player_curr) >= YO_TOLL(g) + extra;
}
static BOOL YoCom_800F75D8(void) { return YoTollHas(0, 40); }
static BOOL YoCom_800F75F8(void) { return YoTollHas(0, 20); }
static BOOL YoCom_800F7618(void) { return YoTollHas(0, 10); }
static BOOL YoCom_800F7638(void) { return YoTollHas(1, 10); }
#include "mp1board/yoshi_com.inc"

/* ---- the two Thwomps (model 0x0D at 56 / 57). Junction 72 (D_800F851C): ways {53 free (chain 1, default),
   50 Thwomp (chain 0)}; 77 (D_800F854C): {43 free (chain 3), 37 Thwomp (chain 2)}. func_800F7754: with no more
   than the toll the player hears 0x1B5 and takes the free way; else the way is picked (CPU: the trees above,
   answer = Down presses), the Thwomp way runs ovl 0x4D. Paid: the Thwomp rises (y + 200 over 20 frames), the
   player walks under it, and passing 50 / 37 (func_800F7B4C) drops it again (func_800F715C: speed 0, gravity -10,
   func_800F7954 waits for it to land). ---- */
typedef struct {
    s16 space;   /* junction */
    s16 freeWay; /* first space of the default way */
    s16 tollWay; /* first space past the Thwomp */
    s16 spot;    /* where the Thwomp stands */
    const Mp1ComNode *com;
} YoGate;
static const YoGate yoGate[2] = {
    { 72, 53, 50, 56, yoComThwomp0 },
    { 77, 43, 37, 57, yoComThwomp1 },
};
static s16 yoThwompMdl[2] = { -1, -1 }; /* MP1 model 0x0D at the gate spots, up while paid */
#define YO_THWOMP_UP 200.0f

static s32 YoGateOf(s32 space)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (space == MP4(yoGate[g].space)) {
            return g;
        }
    }
    return -1;
}

static void YoThwompHeight(s32 g, float y)
{
    Vec pos;

    if (yoThwompMdl[g] < 0) {
        return;
    }
    BoardSpacePosGet(0, MP4(yoGate[g].spot), &pos);
    pos.y += y;
    BoardModelPosSetV(yoThwompMdl[g], &pos);
}

static void YoThwompRise(s32 g)
{
    s32 i;

    for (i = 1; i <= 20; i++) {
        YoThwompHeight(g, YO_THWOMP_UP * i / 20);
        HuPrcVSleep();
    }
}

static void YoThwompDrop(s32 g)
{
    float y = YO_THWOMP_UP, v = 0.0f;

    while (y > 0.0f) {
        v -= 10.0f / 2; /* MP1 runs its board at 30 frames a second */
        y += v / 2;
        YoThwompHeight(g, (y < 0.0f) ? 0.0f : y);
        HuPrcVSleep();
    }
    /* TODO: the landing (func_80058910(player, 2)) */
}

static void YoGateWalk(s32 player, s32 g)
{
    s32 next[2];

    Mp3PlayerStop(player);
    next[0] = MP4(yoGate[g].freeWay);
    if (BoardPlayerCoinsGet(player) < YO_TOLL(g) + 1) {
        YoSayNum(YO_MES(0x1B5), YO_TOLL(g) + 1);
        Mp3NavLinksSet(MP4(yoGate[g].space), 1, next);
        return;
    }
    next[1] = MP4(yoGate[g].tollWay);
    Mp3NavLinksSet(MP4(yoGate[g].space), 2, next);
}

/* boardComBranchHook: the CPU's way at a Thwomp junction (RunDecisionTree: 0 free, 1 the Thwomp) */
static s16 YoComBranch(s32 player, s16 space)
{
    s32 g = YoGateOf(space);
    BoardSpace *sp;
    s32 j, next;

    if (g < 0) {
        return -1;
    }
    next = Mp1ComTreeRun(player, yoGate[g].com, YoWork) ? MP4(yoGate[g].tollWay) : MP4(yoGate[g].freeWay);
    sp = BoardSpaceGet(0, space);
    for (j = 0; sp != NULL && j < sp->link_cnt; j++) {
        if (sp->link[j] == next) {
            return next;
        }
    }
    return MP4(yoGate[g].freeWay);
}

/* ovl 0x4D func_800F68C8: what a CPU pays = toll + 1 (+1..4 at random, more with more coins), max 50 and its coins */
static s32 YoComToll(s32 player, s32 g)
{
    s32 r = BoardRandMod(100);
    s32 coins = BoardPlayerCoinsGet(player);
    s32 hard = GWPlayer[player].diff != 0;
    s32 add, toll = YO_TOLL(g);

    if (toll + 40 < coins) {
        add = !hard ? ((r >= 80) ? ((r >= 95) ? 3 : 2) : 1) : (r < 60) ? 1 : (r < 80) ? 2 : (r < 90) ? 3 : 4;
    }
    else if (toll + 20 < coins) {
        add = hard ? ((r >= 70) ? ((r >= 90) ? 3 : 2) : 1) : ((r >= 80) ? ((r >= 95) ? 3 : 2) : 1);
    }
    else {
        add = (!hard || r < 80) ? 1 : (r >= 95) ? 3 : 2;
    }
    add += toll;
    if (add > 50) {
        add = 50;
    }
    if (add > coins) {
        add = coins;
    }
    return add;
}

/* ovl 0x4D func_800F6A98: 0x1B0 with the amount ("%-3d"): Up +1 (not past the coins), Down -1 (not under toll + 1),
   Right +10 (else all the coins), Left -10 (else toll + 1), at most 50; A pays (0xF7), B goes back (0xF8), a change
   0xF5. A CPU steps +1 every 16 frames up to YoComToll, then pays. Returns the amount, 0 = back. */
static s32 YoTollAmount(s32 player, s32 g)
{
    u32 mes = YO_MES(0x1B0);
    s32 port = GWPlayer[player].port;
    s32 min = YO_TOLL(g) + 1, amt = min, last = -1, coins = BoardPlayerCoinsGet(player);
    s32 target = GWPlayer[player].com ? YoComToll(player, g) : 0;
    s32 timer = 0, go = -1;
    float size[2];
    u16 btn, rep;
    s16 win;

    HuWinInsertMesSizeGet(PPC_MES_PTR("50 "), 0);
    HuWinMesMaxSizeGet(1, size, mes);
    win = HuWinCreate(288.0f - size[0] / 2, 240.0f - size[1] / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    if (GWPlayer[player].com) {
        HuPrcSleep(30 * 2); /* func_8004DBBC: the CPU thinks */
    }
    while (go < 0) {
        if (amt != last) {
            sprintf(yoNum, "%-3d", amt);
            HuWinInsertMesSet(win, PPC_MES_PTR(yoNum), 0);
            HuWinMesSet(win, mes);
            if (last >= 0) {
                Mp1SePlay(0xF5);
            }
            last = amt;
        }
        HuPrcVSleep();
        if (GWPlayer[player].com) {
            if (++timer < 16 * 2) {
                continue;
            }
            timer = 0;
            if (amt == target) {
                go = 1;
                Mp1SePlay(0xF7);
            }
            else {
                amt++;
            }
            continue;
        }
        btn = HuPadBtnDown[port];
        rep = HuPadBtnRep[port] | HuPadDStkRep[port];
        if (btn & PAD_BUTTON_A) {
            go = 1;
            Mp1SePlay(0xF7);
        }
        else if (btn & PAD_BUTTON_B) {
            go = 0;
            Mp1SePlay(0xF8);
        }
        else if (rep & PAD_BUTTON_UP) {
            amt += (coins >= amt + 1);
        }
        else if (rep & PAD_BUTTON_RIGHT) {
            amt = (coins < amt + 10) ? coins : amt + 10;
        }
        else if (rep & PAD_BUTTON_DOWN) {
            amt -= (amt - 1 >= min);
        }
        else if (rep & PAD_BUTTON_LEFT) {
            amt = (amt - 10 < min) ? min : amt - 10;
        }
        if (amt > 50) {
            amt = 50;
        }
    }
    HuWinKill(win);
    return go ? amt : 0;
}

/* ovl 0x4D: 0x1AF Pass / Don't Pass / See Map (0x1B7 when the toll is 50; a CPU always passes); Don't: 0x1B3
   and the free way; Pass: the amount (B asks again); paid: -amount, the next toll = the amount (50 -> 49, so
   it stays 50), 0x1B1, the Thwomp rises. Scene (func_800F741C): picture dir 0x15, the Thwomp 13 x2 at (-80, 0, 1310),
   the player at (80, 0, 1520), facing each other; the rise is shown on the board after the scene. */
static s32 YoGatePick(s32 player, s32 to)
{
    s32 g = YoGateOf(GWPlayer[player].space_curr);
    s32 choice, amt, min;

    if (g < 0 || to != MP4(yoGate[g].tollWay)) {
        return to;
    }
    {
        static Vec playerAt = { 80.0f, 0.0f, 1520.0f };
        static Vec thwompAt = { -80.0f, 0.0f, 1310.0f };

        Mp1EventSceneBeginDark(player, 0x15, &playerAt, &thwompAt);
        Mp1EventModel(13, thwompAt.x, thwompAt.y, thwompAt.z, Mp1AngleTo(&thwompAt, &playerAt), 2.0f);
        Mp1SceneFadeIn();
    }
    Mp1SePlay(0xAA);
    while (TRUE) {
        min = YO_TOLL(g) + 1;
        sprintf(yoNum, "%d", min);
        BoardWinCreateChoice(2, YO_MES(min == 50 ? 0x1B7 : 0x1AF), -1, 0);
        BoardWinInsertMesSet(PPC_MES_PTR(yoNum), 0);
        Mp1ComChoiceSet(player, 0);
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 2) {
            Mp1SceneMap(player);
            continue;
        }
        if (choice != 0) {
            YoSay(YO_MES(0x1B3));
            Mp1EventSceneEnd(player);
            return MP4(yoGate[g].freeWay);
        }
        amt = YoTollAmount(player, g);
        if (amt > 0) {
            break;
        }
    }
    BoardPlayerCoinsAdd(player, -amt);
    YO_GATE = g;
    YO_PAID = 1;
    YO_TOLL(g) = (amt == 50) ? 49 : amt;
    YoSay(YO_MES(0x1B1));
    Mp1EventSceneEnd(player);
    YoThwompRise(g);
    return to;
}

/* ---- Bowser (ovl 0x4F, the island without Toad): 0 coins 0x1C1, 0x1C2; under 30: 0x1BC, 0x1BD, all coins,
   0x1BE; else 0x1B9, 0x1BF, the Bowser Tube is pulled over the player (sounds 0xBA, 0xBB), 0x1C0, -30.
   Scene (ovl 0x4F): talk picture dir 0x16 (0x17 while YO_SWAP is 0), Bowser x1.5 at (-115, 0, 1120), the player at
   (115, 0, 1520). The tube 0x6E: YoTube. ---- */
/* the Bowser Tube 0x6E comes down over the player from lift 400 (sound 0xBA), squeezes him (0xBB) and goes back up
   (timings from ovl 0x4F: 40 + 45 MP1 frames; the squeeze shape is simplified: the player is pressed flat) */
static void YoTube(s32 player)
{
    s16 tube = Mp1ModelCreate(0x6E);
    s16 pm = BoardPlayerModelGet(player);
    Vec p, sc;
    s32 i;

    BoardModelScaleGet(pm, &sc);
    p.x = 115.0f;
    p.z = 1520.0f;
    Mp1SePlay(0xBA);
    for (i = 0; i <= 40 * 2; i++) {
        p.y = 400.0f * (1.0f - i / (40.0f * 2)) + MP1_SCENE_Y;
        if (tube >= 0) {
            BoardModelPosSetV(tube, &p);
        }
        HuPrcVSleep();
    }
    Mp1SePlay(0xBB);
    for (i = 0; i <= 45 * 2; i++) {
        float sq = 1.0f - 0.35f * sind(i * 8.0f) * sind(i * 8.0f);

        if (tube >= 0) {
            BoardModelScaleSet(tube, 1.0f + (1.0f - sq) * 0.3f, sq, 1.0f + (1.0f - sq) * 0.3f);
        }
        BoardModelScaleSet(pm, sc.x, sc.y * sq, sc.z);
        HuPrcVSleep();
    }
    BoardModelScaleSet(pm, sc.x, sc.y, sc.z);
    for (i = 0; i <= 20 * 2 && tube >= 0; i++) {
        BoardModelScaleSet(tube, 1.0f, 1.0f, 1.0f);
        p.y = 400.0f * (i / (20.0f * 2)) + MP1_SCENE_Y;
        BoardModelPosSetV(tube, &p);
        HuPrcVSleep();
    }
    if (tube >= 0) {
        BoardModelKill(tube);
    }
}

static void YoBowserVisitBody(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);

    Mp3PlayerStop(player);
    Mp1SePlay(0x46A);
    if (coins == 0) {
        YoSay(YO_MES(0x1C1));
        YoSay(YO_MES(0x1C2));
        Mp1SePlay(0x46A);
        return;
    }
    if (coins < 30) {
        YoSay(YO_MES(0x1BC));
        YoSay(YO_MES(0x1BD));
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
        Mp1VoicePlay(player, 0x44A);
        HuPrcSleep(30 * 2);
        YoSay(YO_MES(0x1BE));
        Mp1SePlay(0x469);
        return;
    }
    YoSay(YO_MES(0x1B9));
    HuPrcSleep(20 * 2);
    YoSay(YO_MES(0x1BF));
    YoTube(player);
    YoSay(YO_MES(0x1C0));
    Mp1SePlay(0x469);
    Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
    BoardPlayerCoinsAdd(player, -30);
    Mp1VoicePlay(player, 0x44A);
    HuPrcSleep(30 * 2);
}

static void YoBowserVisit(s32 player)
{
    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBegin(player, YO_SWAP ? 0x16 : 0x17, -1, NULL);
    YoBowserVisitBody(player);
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
}

/* ---- Toad and Bowser trade islands (ovl 0x4E on the ? Spaces 0 54 17 48 26 34 41): Bubba the Cheep Cheep (model
   0x5C) carries them over, boardWork[5] ^= 1, 0x1C3. Scene: YoSwapScene (pictures dir 0x16 / 0x17,
   Toad 7, Bowser 6, Bubba 0x5C, sounds 0xB2 0xAE 0xB0 0xB5 0xB7 0xAC). ---- */
static const s16 yoSwapSpaces[7] = { 0, 54, 17, 48, 26, 34, 41 };

static s16 yoHostMdl[2] = { -1, -1 }; /* Toad 0x3A / Bowser 0x3B on the host spaces 59 (spot 76) / 58 (spot 74) */
#define YO_SCENERY_NUM 11

static void YoSpotsApply(void)
{
    static const s16 host[2] = { 59, 58 };
    Vec pos;
    s32 i;

    BoardSpaceTypeSet(0, MP4(yoSpot[YO_SWAP ? 1 : 0]), 0); /* Bowser's island: invisible, not a step */
    for (i = 0; i < 2; i++) { /* Toad on the star's island (yoSpot[YO_SWAP ? 0 : 1]), Bowser on the other */
        if (yoHostMdl[i] >= 0) {
            BoardSpacePosGet(0, MP4(host[(i == 0) == (YO_SWAP != 0) ? 0 : 1]), &pos);
            BoardModelPosSetV(yoHostMdl[i], &pos);
        }
    }
}

/* Thwomps, Toad / Bowser and the scenery models of ovl 0x38's create (RESEARCH.md: 0x39 at 55, 0x6A at 62,
   0x72 / 0x73 at 61 / 60, seven 0x75 at 67 66 69 64 65 68 70) */
static void YoModelsCreate(void)
{
    static const Mp1Place place[YO_SCENERY_NUM] = {
        { 0x39, 55, -1, 1.0f, 0.0f },   /* func_800F6DF0 */
        { 0x6A, 62, -1, 0.8f, 100.0f }, /* func_800F7188 */
        { 0x72, 61, 60, 1.0f, 0.0f },   /* func_800F724C: on 61 looking at 60 */
        { 0x73, 60, 61, 1.0f, 0.0f },   /* func_800F7310 */
        { 0x75, 67, -1, 1.0f, 0.0f }, { 0x75, 66, -1, 1.0f, 0.0f }, { 0x75, 69, -1, 1.0f, 0.0f }, { 0x75, 64, -1, 1.0f, 0.0f },
        { 0x75, 65, -1, 1.0f, 0.0f }, { 0x75, 68, -1, 1.0f, 0.0f }, { 0x75, 70, -1, 1.0f, 0.0f }, /* func_800F73D4 */
    };
    s32 i;

    for (i = 0; i < 2; i++) {
        yoThwompMdl[i] = Mp1ModelCreate(0x0D);
        YoThwompHeight(i, (YO_PAID && YO_GATE == i) ? YO_THWOMP_UP : 0.0f);
    }
    yoHostMdl[0] = Mp1ModelCreate(0x3A);
    yoHostMdl[1] = Mp1ModelCreate(0x3B);
    Mp1PlacesCreate(place, YO_SCENERY_NUM);
}

static void YoModelsKill(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (yoThwompMdl[i] >= 0) {
            BoardModelKill(yoThwompMdl[i]);
            yoThwompMdl[i] = -1;
        }
        if (yoHostMdl[i] >= 0) {
            BoardModelKill(yoHostMdl[i]);
            yoHostMdl[i] = -1;
        }
    }
}

/* move models a[0..n-1] from[] -> to[] in frames 60 Hz frames (MP1 func_8004EE14 / 8004E3E0 at 30 Hz) */
static void YoMove(s16 *mdl, s32 n, const Vec *from, const Vec *to, s32 frames)
{
    s32 f, i;
    Vec p;

    for (f = 1; f <= frames; f++) {
        for (i = 0; i < n; i++) {
            if (mdl[i] < 0) {
                continue;
            }
            p.x = from[i].x + (to[i].x - from[i].x) * f / frames;
            p.y = from[i].y + (to[i].y - from[i].y) * f / frames + MP1_SCENE_Y;
            p.z = from[i].z + (to[i].z - from[i].z) * f / frames;
            BoardModelPosSetV(mdl[i], &p);
        }
        HuPrcVSleep();
    }
}

/* ovl 0x4E func_800F67BC: Bubba (0x5C) swims in from (0, -100, -6000) to Toad (7) at (0, 0, 1120) on Toad's island
   (dir 0x16 / 0x17 by boardWork[5]), Toad gets on, both swim off to (-6000, 0, -6000); Bowser (6 x1.5, 130 up) rides
   the other Cheep (0x70) in from (700, 0, -6000) to (-300, 0, -300) and jumps onto (0, 0, 1120). Fade; on the other
   island's picture Bubba brings Toad from (-1500, 0, -2500) to (-500, 0, -1500), Toad (x0.5 -> 1) hops to (0, 0, 1120),
   Bubba leaves to (-2500, 0, -3500); 0x1C3. Simplified: no hops, splashes or body bends (TODO). The player is not on
   these pictures. */
static void YoSwapScene(s32 player)
{
    static const Vec playerAt = { 0.0f, 0.0f, -20000.0f };
    static const Vec islandAt = { 0.0f, 0.0f, 1120.0f };
    s16 mdl[2];
    Vec from[2], to[2];
    s16 toad, bubba, bowser, cheep;

    Mp1EventSceneBeginDark(player, YO_SWAP ? 0x17 : 0x16, &playerAt, &islandAt);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    toad = Mp1EventModel(7, 0.0f, 0.0f, 1120.0f, 0.0f, 1.0f);
    bubba = Mp1EventModel(0x5C, 0.0f, -100.0f, -6000.0f, 0.0f, 1.0f);
    bowser = Mp1EventModel(6, 700.0f, 130.0f, -6000.0f, 0.0f, 1.5f);
    cheep = Mp1EventModel(0x70, 700.0f, 130.0f, -6000.0f, 0.0f, 1.0f);
    if (bowser >= 0) {
        BoardModelVisibilitySet(bowser, 0);
    }
    Mp1SceneFadeIn();
    HuPrcSleep(26 * 2);
    Mp1SePlay(0xB2);
    mdl[0] = bubba;
    from[0].x = 0.0f; from[0].y = -100.0f; from[0].z = -6000.0f;
    to[0] = islandAt;
    YoMove(mdl, 1, from, to, 45 * 2);
    Mp1SePlay(0xAE);
    if (toad >= 0) {
        BoardModelVisibilitySet(toad, 0); /* on Bubba's back */
    }
    HuPrcSleep(10 * 2);
    Mp1SePlay(0xB0);
    from[0] = islandAt;
    to[0].x = -6000.0f; to[0].y = 0.0f; to[0].z = -6000.0f;
    YoMove(mdl, 1, from, to, 40 * 2);
    HuPrcSleep(20 * 2);
    if (bowser >= 0) {
        BoardModelVisibilitySet(bowser, 1);
    }
    mdl[0] = bowser;
    mdl[1] = cheep;
    from[0].x = from[1].x = 700.0f; from[0].y = from[1].y = 130.0f; from[0].z = from[1].z = -6000.0f;
    to[0].x = to[1].x = -300.0f; to[0].y = to[1].y = 130.0f; to[0].z = to[1].z = -300.0f;
    YoMove(mdl, 2, from, to, 45 * 2);
    Mp1SePlay(0xB5);
    from[0] = to[0];
    to[0] = islandAt;
    from[1] = to[1];
    to[1].x = -800.0f; to[1].y = 130.0f; to[1].z = -300.0f;
    YoMove(mdl, 2, from, to, 10 * 2);
    if (cheep >= 0) {
        BoardModelVisibilitySet(cheep, 0);
    }
    HuPrcSleep(13 * 2);
    Mp1SePlay(0xB7);
    HuPrcSleep(10 * 2);
    YO_SWAP ^= 1;
    Mp1SceneBegin(YO_SWAP ? 0x17 : 0x16); /* the other island */
    if (bowser >= 0) {
        BoardModelVisibilitySet(bowser, 0);
    }
    if (toad >= 0) {
        BoardModelVisibilitySet(toad, 1);
        BoardModelScaleSet(toad, 0.5f, 0.5f, 0.5f);
    }
    mdl[0] = bubba;
    mdl[1] = toad;
    from[0].x = from[1].x = -1500.0f; from[0].y = 0.0f; from[1].y = 80.0f; from[0].z = from[1].z = -2500.0f;
    to[0].x = to[1].x = -500.0f; to[0].y = 0.0f; to[1].y = 80.0f; to[0].z = to[1].z = -1500.0f;
    Mp1SceneFadeIn();
    YoMove(mdl, 2, from, to, 15 * 2);
    HuPrcSleep(20 * 2);
    Mp1SePlay(0xAC);
    if (toad >= 0) {
        float sc;
        s32 f;
        Vec p;

        for (f = 1; f <= 20; f++) { /* func_8004E3E0 + scale 0.5 -> 1 over 10 MP1 frames */
            sc = 0.5f + f / 40.0f;
            BoardModelScaleSet(toad, sc, sc, sc);
            p.x = -500.0f + (islandAt.x + 500.0f) * f / 20;
            p.y = 80.0f + (islandAt.y - 80.0f) * f / 20 + MP1_SCENE_Y;
            p.z = -1500.0f + (islandAt.z + 1500.0f) * f / 20;
            BoardModelPosSetV(toad, &p);
            HuPrcVSleep();
        }
        BoardModelScaleSet(toad, 1.0f, 1.0f, 1.0f);
    }
    mdl[0] = bubba;
    from[0].x = -500.0f; from[0].y = 0.0f; from[0].z = -1500.0f;
    to[0].x = -2500.0f; to[0].y = 0.0f; to[0].z = -3500.0f;
    YoMove(mdl, 1, from, to, 30 * 2);
    YO_SWAP ^= 1; /* YoSwap flips it for good */
}

static void YoSwap(s32 player)
{
    Mp3PlayerStop(player);
    YoSwapScene(player);
    YO_SWAP ^= 1;
    BoardSpaceStarSetIndex(YO_SWAP ? 0 : 1);
    YoSpotsApply();
    YoSay(YO_MES(0x1C3));
    Mp1EventSceneEnd(player);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
}

static s32 YoWalk(s32 player, s32 space, s32 back)
{
    s32 g = YoGateOf(space);
    s32 i;

    for (i = 0; i < 2; i++) {
        if (space != MP4(yoSpot[i])) {
            continue;
        }
        if ((YO_SWAP ? 0 : 1) == i) { /* func_800F7E24 / 7E8C: Toad: ovl 0x44 */
            Mp1StarBuy(player, YO_STAR_HOST);
            return 1;
        }
        YoBowserVisit(player); /* ovl 0x4F */
        return 0;
    }
    if (g >= 0) {
        YoGateWalk(player, g);
        return 0;
    }
    for (g = 0; g < 2; g++) { /* func_800F7B4C: past the Thwomp, it comes down */
        if (space == MP4(yoGate[g].tollWay) && YO_PAID && YO_GATE == g) {
            YO_PAID = 0;
            YoThwompDrop(g);
            return 0;
        }
    }
    if (space == MP4(YO_BOO)) { /* func_800F7EF4: ovl 0x65 */
        Mp1BooExec(player);
        return 0;
    }
    if (space == MP4(YO_KOOPA)) { /* func_800F7DF0 -> func_800F7D20 (laps, ovl 0x5F) */
        Mp1KoopaPass(player, YO_TALK);
        return 0;
    }
    return 0;
}

static BOOL YoLand(s32 player, s32 space)
{
    s32 i;

    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, YO_TALK);
        return TRUE;
    }
    for (i = 0; i < 7; i++) {
        if (space == MP4(yoSwapSpaces[i])) {
            YoSwap(player);
            return TRUE;
        }
    }
    return Mp1LandCommon(player, space); /* 45 / 14: Chance Time (func_800F7F4C) */
}

static s32 YoStarNext(s32 placed)
{
    return YO_SWAP ? 0 : 1;
}

static BOOL YoStarShow(s32 player)
{
    return TRUE; /* the Star stays with Toad */
}

static const Mp3BoardDef yoDef = { NULL, YoWalk, YoLand, YoStarNext, NULL, NULL, YoGatePick, YoStarShow };

/* ovl 0x44 on Yoshi's board: the island Toad stands on (GwCommon +0x5E) */
static s32 YoStarBuyDir(s32 player)
{
    return YO_SWAP ? 0x17 : 0x16;
}

void Mp1YoshiCreate(void)
{
    mp1StarBuyDirHook = YoStarBuyDir;
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) { /* Entrypoint 1 (func_800F6ABC) */
        YO_TOLL(0) = 0;
        YO_TOLL(1) = 0;
        YO_GATE = 0;
        YO_PAID = 0;
        YO_SWAP = 1;
    }
    BoardSpaceInit(YO_FILE(0));
    Mp1StarInit(NULL);
    Mp3BoardCreate(&yoDef);
    YoModelsCreate();
    YoSpotsApply();
    boardComBranchHook = YoComBranch;
}

void Mp1YoshiDestroy(void)
{
    YoModelsKill();
    boardComBranchHook = NULL;
    Mp3BoardKill();
    BoardSpaceDestroy();
}
