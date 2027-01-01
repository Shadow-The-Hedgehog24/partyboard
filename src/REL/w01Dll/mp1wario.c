/* Wario's Battle Canyon (Mario Party 1 board 4, ROM board overlay 0x39, space file MainFS 10/72, picture HVQ
   dir 27). MP1 thread 12-21, ported from the MP1 decomp (github.com/mariopartyrd/marioparty) overlay asm + C
   (ovl 0x50 first cannon, 0x51 cannon targets, 0x52 Fly Guy, 0x53 Bowser's cannon); findings in
   mp1-port/boards/RESEARCH.md. Data: data/w44.bin (mp1-port/tools/make_w4n.py <rom> 4). In progress. */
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
#include "game/window.h"
#include "game/pad.h"
#include "stdio.h"
#include "dolphin/os.h"

#define WA_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp1) ((mp1) + 1)

#define WA_TALK 29    /* talk picture HVQ dir */
#define WA_KOOPA 88   /* end of chain 2: Koopa (func_800F9630), then chain 2 [1] */
#define WA_BOO 106
#define WA_BOWSER 94  /* end of chain 0: Bowser's cannon (ovl 0x53) */
#define WA_FLYGUY 89
#define WA_STAR_HOST 307

/* star spots: D_800F9820 spaces, D_800F97F0 order, D_800F9800 keep (Toads at D_800F9830 72 65 64 84 83 81 66;
   their flags D_800F9810 = 70..76) */
static const Mp1StarDef waStar = { { 99, 92, 91, 105, 104, 102, 93 }, { 1, 2, 3, 5, 0, 4, 6 }, { 0, 0, 0, 0, 1, 2, 4 } };

/* board_data (MP1 GwCommon.boardWork) */
#define WA_CANNON (GWSystem.board_data[20]) /* boardWork[2] (+0x58): the cannon being fired */
#define WA_MODE (GWSystem.board_data[21])   /* boardWork[15] (+0x72): the cannons' targets switched */
#define WA_SEEN (GWSystem.board_data[22])   /* MP1 board flags 0x4F / 0x50: the first cannon shot was shown */

static const Mp1Mes waMesTbl[] = {
#include "mp1board/wario_mes.inc"
};
#define WA_MES(id) Mp1MesGet(waMesTbl, sizeof(waMesTbl) / sizeof(waMesTbl[0]), (id))

static char waNum[8];

static void WaSay(u32 mes)
{
    BoardWinCreate(2, mes, -1);
    BoardWinWait();
    BoardWinKill();
}

/* ---- the islands (walking chains) ---- */
static const s16 waChain0[] = { 48, 47, 46, 93, 45, 44, 43, 94 }; /* Bowser's mesa */
static const s16 waChain1[] = { 7, 6, 3, 5, 4, 89, 2, 1, 0, 10, 104, 9, 8, 103 };
static const s16 waChain2[] = { 87, 53, 54, 57, 55, 101, 56, 58, 59, 60, 50, 49, 99, 51, 52, 88 };
static const s16 waChain3[] = { 33, 32, 31, 29, 30, 28, 27, 102, 18, 42, 41, 40, 38, 91, 39, 37, 36, 35, 34, 90 };
static const s16 waChain8[] = { 26, 25, 24, 23, 22, 21, 106, 20, 19, 92, 17, 14, 16, 15, 105, 13, 12, 11, 107 };
/* chains 4-7: the spaces the cannon rather does not drop a player on (just before the island's own cannon) */
static const s16 waExcl0[] = { 53, 54, 57, 55 };
static const s16 waExcl1[] = { 36, 35, 34 };
static const s16 waExcl2[] = { 13, 12, 11 };
static const s16 waExcl3[] = { 8, 9, 104 };

typedef struct {
    const s16 *sp;
    s32 num;
    const s16 *excl;
    s32 exclNum;
    s16 view; /* D_800F98BC: the space the camera looks at */
} WaIsle;
#define WA_N(a) (s32)(sizeof(a) / sizeof(a[0]))
/* target 0-3 = D_800F98A8 chains 2 3 8 1, 4 = chain 0 (the Fly Guy) */
static const WaIsle waIsle[5] = {
    { waChain2, WA_N(waChain2), waExcl0, WA_N(waExcl0), 97 },
    { waChain3, WA_N(waChain3), waExcl1, WA_N(waExcl1), 98 },
    { waChain8, WA_N(waChain8), waExcl2, WA_N(waExcl2), 95 },
    { waChain1, WA_N(waChain1), waExcl3, WA_N(waExcl3), 96 },
    { waChain0, WA_N(waChain0), NULL, 0, 46 },
};
/* the four cannons (spaces 101 90 107 103 = cannon 0-3, models at D_800F988C 71 73 69 70) and where they aim */
static const s16 waCannonSpace[4] = { 101, 90, 107, 103 };
static const u8 waAim[2][4] = { { 1, 2, 3, 0 }, { 3, 0, 1, 2 } }; /* D_800F98D4 / D_800F98DC by WA_MODE */

static BOOL WaInList(const s16 *l, s32 n, s32 mp1)
{
    s32 i;

    for (i = 0; i < n; i++) {
        if (l[i] == mp1) {
            return TRUE;
        }
    }
    return FALSE;
}

/* D_800C51B0 & 0xE: MP1 blue, red and Mini-Game Spaces (a star spot is MP1 type 5 / 6: never) */
static BOOL WaDropOk(s32 mp1)
{
    s32 t = BoardSpaceTypeGet(0, MP4(mp1));

    if (WaInList(waStar.space, MP1_STAR_NUM, mp1)) {
        return FALSE;
    }
    return t == 1 || t == 2 || t == MP1_MP4TYPE_MINIGAME;
}

/* BoardGetRandomSpaceTypeInChain(0xE, chain): the (rand8() % 30 + 1)th such space, round the chain */
static s32 WaChainPick(const WaIsle *isle)
{
    s32 k = BoardRandMod(256) % 30 + 1;
    s32 i = 0, n;

    for (n = 0; n < isle->num; n++) {
        if (WaDropOk(isle->sp[n])) {
            break;
        }
    }
    if (n >= isle->num) {
        return 0;
    }
    while (TRUE) {
        if (WaDropOk(isle->sp[i]) && --k == 0) {
            return i;
        }
        if (++i >= isle->num) {
            i = 0;
        }
    }
}

/* func_800F7DCC: the target (model 0x4B) jumps to another space every 3 frames; A (a CPU: after 30 frames) stops
   it (0xC8), it spins 40 frames. A pick on the island's 'rather not' stretch is drawn once more. */
static s16 waMarkMdl = -1; /* the target, MP1 model 0x4B */

static s32 WaRoulette(s32 player, s32 t)
{
    static const char help[] = M3G_A "\x10Set\x10Target";
    const WaIsle *isle = &waIsle[t];
    s32 port = GWPlayer[player].port;
    s32 cur = -1, last = -1, tick = 0, timer = 30 * 2;
    float size[2];
    Vec pos;
    s16 win;

    BoardCameraTargetSpaceSet(MP4(isle->view));
    BoardCameraMotionWait();
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
    win = HuWinCreate(288.0f - size[0] / 2, 400.0f - size[1] / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    if (waMarkMdl >= 0) {
        BoardModelVisibilitySet(waMarkMdl, TRUE); /* its place is set below, before the next frame is drawn */
    }
    while (TRUE) {
        if (tick-- <= 0) {
            do {
                cur = WaChainPick(isle);
            } while (cur == last && isle->num > 1);
            if (isle->excl != NULL && WaInList(isle->excl, isle->exclNum, isle->sp[cur])) {
                do {
                    cur = WaChainPick(isle);
                } while (cur == last && isle->num > 1);
            }
            last = cur;
            if (waMarkMdl >= 0) {
                BoardSpacePosGet(0, MP4(isle->sp[cur]), &pos);
                BoardModelPosSetV(waMarkMdl, &pos);
            }
            tick = 3 * 2;
            Mp1SePlay(0xC1);
        }
        HuPrcVSleep();
        if (GWPlayer[player].com ? (--timer <= 0) : (HuPadBtnDown[port] & PAD_BUTTON_A)) {
            break;
        }
    }
    Mp1SePlay(0xC8);
    HuPrcSleep(40 * 2);
    if (waMarkMdl >= 0) {
        BoardModelVisibilitySet(waMarkMdl, FALSE);
    }
    HuWinKill(win);
    return cur;
}

/* func_800F86A8: the player comes down from the sky (y + 1000, gravity) on space idx of island t and walks on
   from there */
static void WaDrop(s32 player, s32 t, s32 idx)
{
    const WaIsle *isle = &waIsle[t];
    s32 sp = MP4(isle->sp[idx]);
    s32 back = (idx > 0) ? MP4(isle->sp[idx - 1]) : 0;
    float y = 1000.0f, v = 0.0f;
    Vec pos;

    BoardSpacePosGet(0, sp, &pos);
    GWPlayer[player].space_prev = back;
    GWPlayer[player].space_curr = sp;
    Mp3NavBackSet(player, back);
    Mp3NavApply(sp, back);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    while (y > 0.0f) {
        v -= 5.0f; /* -10 a 30 fps frame */
        if (v < -30.0f) {
            v = -30.0f;
        }
        y += v;
        BoardPlayerPosSet(player, pos.x, pos.y + ((y < 0.0f) ? 0.0f : y), pos.z);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &pos);
    HuPrcSleep(15 * 2);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

/* func_800F88A0: 0x1CE (shown = FALSE after the first-shot scene), the player goes into the cannon and is fired
   at the island the cannon aims at. TODO: the cannon scene (cannon models 0x2E, the shot: sounds 0xCB 0xC4 0xC5
   0xC2 0xBE 0xC6). */
static void WaCannonFire(s32 player, s32 c, BOOL talk)
{
    s32 t, idx;

    Mp3PlayerStop(player);
    WA_CANNON = c;
    if (talk) {
        Mp1SePlay(0xCB);
        WaSay(WA_MES(0x1CE));
        Mp1SePlay(0xC4);
        HuPrcSleep(30 * 2);
        Mp1SePlay(0xC5);
        Mp1SePlay(0xC2);
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    Mp1SePlay(0xBE);
    Mp1SePlay(0xC6);
    HuPrcSleep(12 * 2);
    t = waAim[WA_MODE ? 1 : 0][c];
    idx = WaRoulette(player, t);
    WaDrop(player, t, idx);
}

/* ovl 0x50: the first shot of the game: "Attack orders! Load the cannon!" (0x1CC) */
static void WaFirstCannon(s32 player)
{
    static Vec playerAt = { 80.0f, 0.0f, 1520.0f };
    static Vec bombAt = { -80.0f, 0.0f, 1310.0f };

    Mp3PlayerStop(player);
    WA_SEEN = 1;
    /* scene (func_800F6918): picture dir 29, the Bob-omb (0xE, 0xF by boardWork[0]: taken as 0xE) at (-80, 0, 1310),
       the player at (80, 0, 1520). TODO: the Bob-omb loading the cannon. */
    Mp1EventSceneBeginDark(player, 29, &playerAt, &bombAt);
    Mp1EventModel(0xE, bombAt.x, bombAt.y, bombAt.z, Mp1AngleTo(&bombAt, &playerAt), 1.0f);
    Mp1SceneFadeIn();
    Mp1SePlay(0xBF);
    WaSay(WA_MES(0x1CC));
    Mp1SePlay(0xC2);
    Mp1SePlay(0x145);
    HuPrcSleep(30 * 2);
    Mp1EventSceneEnd(player);
    WaCannonFire(player, 0, FALSE);
}

/* ---- the Happening Spaces 10 / 38 (ovl 0x51): 0x1C4, the cannons turn, 0x1C5, then the targets switch (+0x72
   ^= 1) and 0x1C6. Scene (ovl 0x51): picture dir 0x1D with the "?" cannon 0x2E at (0, 0, 1310), then dir 0x20 for
   0x1C6; the player is not on them. The cannon turns half round with each 0xC4 (WaCannonTurn; MP1's exact angles
   D_800F6C24 not read). ---- */
/* the "?" cannon turns half round while sound 0xC4 plays (27 MP1 frames), then 0xC5 */
static void WaCannonTurn(s16 cannon, float *rot)
{
    s32 i;

    Mp1SePlay(0xC4);
    for (i = 1; i <= 27 * 2; i++) {
        if (cannon >= 0) {
            BoardModelRotYSet(cannon, *rot + 180.0f * i / (27.0f * 2));
        }
        HuPrcVSleep();
    }
    *rot += 180.0f;
    Mp1SePlay(0xC5);
    HuPrcSleep(30 * 2);
}

static void WaTargetsSwitch(s32 player)
{
    static Vec playerAt = { 0.0f, 0.0f, -20000.0f };
    static Vec cannonAt = { 0.0f, 0.0f, 1310.0f };
    float rot = 0.0f;
    s16 cannon;

    Mp3PlayerStop(player);
    Mp1EventSceneBeginDark(player, 0x1D, &playerAt, &cannonAt);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    cannon = Mp1EventModel(0x2E, cannonAt.x, cannonAt.y, cannonAt.z, 0.0f, 1.0f);
    Mp1SceneFadeIn();
    Mp1SePlay(0xBF);
    WaSay(WA_MES(0x1C4));
    WaCannonTurn(cannon, &rot);
    Mp1SceneBegin(0x20);
    Mp1SceneFadeIn();
    WaSay(WA_MES(0x1C5));
    WaCannonTurn(cannon, &rot);
    WA_MODE ^= 1;
    WaSay(WA_MES(0x1C6));
    Mp1EventSceneEnd(player);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
}

/* ---- Bowser's cannon (94, ovl 0x53): 0 coins 0x1D1 free; under 20 0x1D0 all of them; else 0x1CF -20; 0x1D2,
   0x1D3, 0x1D4 and the player is fired at a random island (func_800F8D10: rand8() & 3). Scene (ovl 0x53): talk picture dir 0x1E,
   Bowser x1.5 at (-115, 0, 1120), the player at (115, 0, 1520); back on the board for the shot. ---- */
static void WaBowserCannon(s32 player)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 isle;

    Mp3PlayerStop(player);
    Mp1MusEvent(MP1_MUS_BOWSER, 6);
    Mp1BowserVisitBegin(player, 0x1E, -1, NULL);
    Mp1SePlay(0x46A);
    if (coins == 0) {
        WaSay(WA_MES(0x1D1));
    }
    else if (coins < 20) {
        sprintf(waNum, "%d", coins);
        BoardWinCreate(2, WA_MES(0x1D0), -1);
        BoardWinInsertMesSet(PPC_MES_PTR(waNum), 0);
        BoardWinWait();
        BoardWinKill();
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -coins);
    }
    else {
        WaSay(WA_MES(0x1CF));
        Mp1HostMotion(3); /* MP1 func_8004F4D4(bowser, 3, 0): he grabs them */
        BoardPlayerCoinsAdd(player, -20);
    }
    HuPrcSleep(30 * 2);
    WaSay(WA_MES(0x1D2));
    HuPrcSleep(20 * 2);
    WaSay(WA_MES(0x1D3));
    HuPrcSleep(15 * 2);
    WaSay(WA_MES(0x1D4));
    Mp1HostMotion(2); /* the laugh at the end, HuPrcSleep(30) */
    HuPrcSleep(30 * 2);
    Mp1BowserVisitEnd(player);
    Mp1MusEventEnd();
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    isle = BoardRandMod(256) & 3; /* one island for both: the islands' lists have different lengths */
    WaDrop(player, isle, WaRoulette(player, isle));
}

/* ---- the Fly Guy (89, ovl 0x52): 0x1C7 Take me to Bowser x10 / Bring Somebody Here x10 / Nothing / See Map
   (the paid ones greyed under 10 coins). Bowser: 0x1C8, -10, carried to Bowser's mesa (chain 0) on the target
   roulette (func_800F8FEC). Bring: 0x1C9 who (the three others), 0x1CA, -10, that player is put on the space
   behind this one. Nothing: 0x1CB. ---- */
static const u8 waFlyCom[2][0x68] = {
    /* D_800F8188 (CPU level 0) */
    { 80, 0, 90, 0, 90, 0, 100, 0, 70, 50, 0, 60, 20, 0, 60, 20, 0, 40, 0, 0,
      0, 20, 90, 0, 0, 0, 20, 100, 0, 0, 0, 10, 90, 100, 0, 0, 10, 90, 100, 0,
      0, 20, 100, 0, 0, 0, 20, 100, 0, 0, 0, 10, 90, 100, 0, 0, 10, 90, 100, 0, 0,
      0, 20, 90, 0, 0, 0, 20, 100, 0, 0, 0, 10, 90, 100, 0, 0, 10, 90, 100, 0,
      0, 20, 100, 0, 0, 0, 20, 100, 0, 0, 0, 10, 90, 100, 0, 0, 10, 90, 100, 0, 0, 0, 0 },
    /* D_800F8120 (else) */
    { 100, 0, 100, 0, 100, 0, 100, 0, 80, 40, 0, 70, 10, 0, 70, 10, 0, 30, 0, 0,
      0, 40, 90, 0, 0, 0, 40, 100, 0, 0, 0, 30, 90, 100, 0, 0, 30, 90, 100, 0,
      0, 30, 100, 0, 0, 0, 30, 100, 0, 0, 0, 20, 90, 100, 0, 0, 20, 90, 100, 0, 0,
      0, 40, 90, 0, 0, 0, 40, 100, 0, 0, 0, 30, 90, 100, 0, 0, 30, 90, 100, 0,
      0, 30, 100, 0, 0, 0, 30, 100, 0, 0, 0, 20, 90, 100, 0, 0, 20, 90, 100, 0, 0, 0, 0 },
};
static s32 waFlyChoice, waFlyRank; /* D_800F8250 / D_800F8258 */

/* func_800F66D0 */
static void WaFlyOdds(const u8 *tbl, s32 rank, s32 off)
{
    s32 r = BoardRandMod(100);
    const u8 *t = &tbl[rank * 5 + off];

    if (r < t[0]) {
        waFlyChoice = 0;
        return;
    }
    if (r >= t[1]) {
        waFlyChoice = 2;
        return;
    }
    r = BoardRandMod(100);
    if (r < t[2]) {
        waFlyChoice = 1;
        waFlyRank = (rank != 0) ? 0 : 1;
    }
    else if (r < t[3]) {
        waFlyChoice = 1;
        waFlyRank = 2;
    }
    else {
        waFlyChoice = 2;
    }
}

/* func_800F6834: by the spot the star is on (1-7, D_800F9820 order) and the targets */
static void WaFlyComDecide(s32 player)
{
    s32 spot = (MP1_FLAGS & MP1_FLAG_SHUFFLED) ? MP1_STAR_ORDER(MP1_STAR_CUR) + 1 : 0;
    s32 rank = Mp1RankGet(player);
    s32 coins = BoardPlayerCoinsGet(player);
    const u8 *tbl = waFlyCom[GWPlayer[player].diff != 0];
    s32 r, v;

    if (!WA_MODE) {
        if (spot < 1 || spot > 7) {
            return;
        }
        switch (spot) {
            case 2:
            case 4:
                if (coins >= 40) {
                    WaFlyOdds(tbl, rank, 0x14);
                }
                else if (coins >= 20) {
                    WaFlyOdds(tbl, rank, 0x28);
                }
                else {
                    waFlyChoice = 2;
                }
                return;
            case 7:
                break;
            default:
                waFlyChoice = 2;
                return;
        }
    }
    else {
        if (spot == 1) {
            if (coins >= 40) {
                WaFlyOdds(tbl, rank, 0x3D);
            }
            else if (coins >= 20) {
                WaFlyOdds(tbl, rank, 0x51);
            }
            else {
                waFlyChoice = 2;
            }
            return;
        }
        if (spot != 7) {
            if (spot < 7) {
                waFlyChoice = 2;
            }
            return;
        }
    }
    /* the star is on Bowser's mesa (93) */
    if (coins >= 40) {
        r = BoardRandMod(100);
        v = tbl[rank * 2];
    }
    else if (coins < 20) {
        waFlyChoice = 2;
        return;
    }
    else {
        r = BoardRandMod(100);
        v = tbl[rank * 3 + ((GWPlayer[player].roll < 3) ? 8 : 9)]; /* func_800415E8 = steps left */
    }
    waFlyChoice = (r < v) ? 0 : 2;
}

static BOOL WaOnChain3(s32 player)
{
    s32 i;

    for (i = 0; i < WA_N(waChain3); i++) {
        if (GWPlayer[player].space_curr == MP4(waChain3[i])) {
            return TRUE;
        }
    }
    return FALSE;
}

/* func_800F6B54: the choice, and for "bring" a random player of the wanted rank (the next better rank if nobody
   has it), only one standing on chain 3 */
static s32 WaFlyCom(s32 player, s32 *target)
{
    s32 cnt[4] = { 0, 0, 0, 0 };
    s32 i, r, k;

    for (i = 0; i < 4; i++) {
        cnt[Mp1RankGet(i)]++;
    }
    waFlyChoice = -1;
    waFlyRank = -1;
    WaFlyComDecide(player);
    if (waFlyChoice == -1) {
        waFlyChoice = 2;
    }
    if (waFlyChoice != 1) {
        return waFlyChoice;
    }
    for (r = waFlyRank; r > 0 && cnt[r] == 0; r--) { }
    if (Mp1RankGet(player) == r) {
        cnt[r]--;
    }
    if (cnt[r] <= 0) {
        return 2;
    }
    k = BoardRandMod(256) % cnt[r];
    for (i = 0; i < 4; i++) {
        if (i == player || Mp1RankGet(i) != r) {
            continue;
        }
        if (k-- == 0) {
            break;
        }
    }
    if (i >= 4 || !WaOnChain3(i)) {
        return 2;
    }
    *target = i;
    return 1;
}

/* the Fly Guy 0x10: to == NULL lifts the player from where he stands up out of sight; else he comes down from
   600 above and sets the player on to (sound 0xCE; simplified from ovl 0x52) */
static void WaFlyGuyCarry(s32 player, const Vec *to)
{
    s16 guy = Mp1ModelCreate(0x10);
    Vec base, p;
    s32 i;

    if (to == NULL) {
        BoardPlayerPosGet(player, &base);
    }
    else {
        base = *to;
    }
    Mp1SePlay(0xCE);
    if (guy >= 0) {
        BoardModelMotionStart(guy, 0, HU3D_MOTATTR_LOOP);
    }
    for (i = 0; i <= 40 * 2; i++) {
        float t = (float)i / (40 * 2);
        float lift = (to == NULL) ? (600.0f * t * t) : (600.0f * (1.0f - t) * (1.0f - t));

        p = base;
        p.y += lift;
        BoardPlayerPosSetV(player, &p);
        if (guy >= 0) {
            p.y += 160.0f;
            BoardModelPosSetV(guy, &p);
        }
        HuPrcVSleep();
    }
    if (to != NULL && guy >= 0) { /* he flies off */
        for (i = 0; i <= 30 * 2; i++) {
            p = base;
            p.y += 160.0f + 600.0f * i / (30.0f * 2);
            BoardModelPosSetV(guy, &p);
            HuPrcVSleep();
        }
    }
    if (guy >= 0) {
        BoardModelKill(guy);
    }
}

static void WaFlyGuy(s32 player)
{
    s32 choice, i, n, who[3], target = -1, com = -1;
    s32 coins = BoardPlayerCoinsGet(player);

    Mp3PlayerStop(player);
    { /* scene (ovl 0x52): picture dir 0x20, the Fly Guy 0x10 at (-80, 0, 1310), the player at (80, 0, 1520) */
        static Vec playerAt = { 80.0f, 0.0f, 1520.0f };
        static Vec flyAt = { -80.0f, 0.0f, 1310.0f };

        Mp1EventSceneBeginDark(player, 0x20, &playerAt, &flyAt);
        Mp1EventModel(0x10, flyAt.x, flyAt.y, flyAt.z, Mp1AngleTo(&flyAt, &playerAt), 1.0f);
        Mp1SceneFadeIn();
    }
    Mp1SePlay(0xC9);
    if (GWPlayer[player].com) {
        com = WaFlyCom(player, &target);
    }
    for (n = 0, i = 0; i < 4; i++) {
        if (i != player) {
            who[n++] = i;
        }
    }
    while (TRUE) {
        BoardWinCreateChoice(2, WA_MES(0x1C7), -1, 0);
        if (coins < 10) {
            BoardWinChoiceDisable(0);
            BoardWinChoiceDisable(1);
        }
        if (com >= 0) {
            Mp1ComChoiceSet(player, (coins < 10) ? 0 : com);
        }
        BoardWinWait();
        choice = BoardWinChoiceGet();
        BoardWinKill();
        if (choice == 3) {
            Mp1SceneMap(player);
            continue;
        }
        if (choice == 1) {
            BoardWinCreateChoice(2, WA_MES(0x1C9), -1, 0);
            for (i = 0; i < 3; i++) {
                BoardWinInsertMesSet(GWPlayer[who[i]].character, i);
            }
            if (com >= 0) {
                for (i = 0; i < 3 && who[i] != target; i++) { }
                Mp1ComChoiceSet(player, i);
            }
            BoardWinWait();
            i = BoardWinChoiceGet();
            BoardWinKill();
            if (i == 3) {
                Mp1SceneMap(player);
                continue;
            }
            if (i < 0 || i > 2) {
                continue;
            }
            target = who[i];
        }
        break;
    }
    if (choice != 0 && choice != 1) {
        WaSay(WA_MES(0x1CB));
        Mp1EventSceneEnd(player);
        return;
    }
    BoardPlayerCoinsAdd(player, -10);
    HuPrcSleep(30 * 2);
    if (choice == 0) {
        WaSay(WA_MES(0x1C8));
        Mp1EventSceneEnd(player);
        Mp1SePlay(0xCE);
        WaFlyGuyCarry(player, NULL); /* the Fly Guy (model 0x10) carries him off */
        BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
        WaDrop(player, 4, WaRoulette(player, 4));
        return;
    }
    WaSay(WA_MES(0x1CA));
    Mp1EventSceneEnd(player);
    /* func_800F9210: SetPlayerOntoChain(target, this chain, this index - 1) */
    {
        s32 here = GWPlayer[player].space_curr;
        s32 back = GWPlayer[player].space_prev;
        s32 back2 = 0;
        Vec pos;

        for (i = 0; i < WA_N(waChain1) - 1; i++) {
            if (MP4(waChain1[i + 1]) == back && i > 0) {
                back2 = MP4(waChain1[i - 1]);
            }
        }
        if (back <= 0) {
            back = here;
        }
        BoardCameraTargetPlayerSet(target);
        BoardCameraMotionWait();
        WaFlyGuyCarry(target, NULL); /* the Fly Guy picks him up ... */
        BoardModelVisibilitySet(BoardPlayerModelGet(target), 0);
        BoardSpacePosGet(0, back, &pos);
        GWPlayer[target].space_prev = back2;
        GWPlayer[target].space_curr = back;
        Mp3NavBackSet(target, back2);
        BoardPlayerPosSetV(target, &pos);
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
        BoardModelVisibilitySet(BoardPlayerModelGet(target), 1);
        WaFlyGuyCarry(target, &pos); /* ... and sets him down behind the player */
        BoardCameraTargetPlayerSet(player);
        HuPrcSleep(10 * 2);
    }
}

static s32 WaWalk(s32 player, s32 space, s32 back)
{
    s32 c;

    if (Mp1StarSpotKind(space) == 1) { /* func_800F9664: ovl 0x44 */
        Mp1StarBuy(player, WA_STAR_HOST);
        return 1;
    }
    for (c = 0; c < 4; c++) {
        if (space != MP4(waCannonSpace[c])) {
            continue;
        }
        if (c == 0 && !WA_SEEN) { /* func_800F8B54: flags 0x4F / 0x50, ovl 0x50 */
            WaFirstCannon(player);
        }
        else {
            WaCannonFire(player, c, TRUE);
        }
        return 0;
    }
    if (space == MP4(WA_BOWSER)) { /* func_800F8CC8: ovl 0x53, then func_800F8D10 */
        WaBowserCannon(player);
        return 0;
    }
    if (space == MP4(WA_FLYGUY)) { /* func_800F8D48: ovl 0x52, then func_800F9210 */
        WaFlyGuy(player);
        return 0;
    }
    if (space == MP4(WA_BOO)) { /* func_800F93C8: ovl 0x65 */
        Mp1BooExec(player);
        return 0;
    }
    if (space == MP4(WA_KOOPA)) { /* func_800F9630 -> func_800F9560 (laps, ovl 0x5F) */
        Mp1KoopaPass(player, WA_TALK);
        return 0;
    }
    return 0;
}

static BOOL WaLand(s32 player, s32 space)
{
    if (BoardSpaceTypeGet(0, space) == 3 && !BowserModeIsActive()) { /* MP1 Bowser Space */
        Mp1BowserSpaceExec(player, WA_TALK);
        return TRUE;
    }
    if (space == MP4(10) || space == MP4(38)) { /* func_800F9308 + func_800F9348 */
        WaTargetsSwitch(player);
        return TRUE;
    }
    return Mp1LandCommon(player, space); /* old star spots: Chance Time (func_800F96C8) */
}

static const Mp3BoardDef waDef = { NULL, WaWalk, WaLand, Mp1StarNext, NULL, NULL, NULL, Mp1StarShow };

static const Mp1Place waPlaces[] = {
    { 0x3B, 67, -1, 1.0f, 0.0f },
    { 0x39, 61, -1, 1.0f, 0.0f },
    { 0x6A, 85, -1, 0.6f, 100.0f },
    { 0x0E, 63, -1, 1.0f, 0.0f },
    { 0x0E, 82, -1, 1.0f, 0.0f },
    { 0x0F, 80, -1, 1.0f, 0.0f },
    { 0x0F, 86, -1, 1.0f, 0.0f },
    { 0x43, 71, -1, 0.8f, 0.0f },
    { 0x43, 73, -1, 0.8f, 0.0f },
    { 0x43, 69, -1, 0.8f, 0.0f },
    { 0x43, 70, -1, 0.8f, 0.0f },
    { 0x10, 62, -1, 1.0f, 0.0f },
};

/* ovl 0x44 on Wario's board: the picture by the player's island (GwPlayer chain: 0 0x1E, 1 0x20, 2 0x1D, 3 0x21,
   8 0x1F) */
static s32 WaStarBuyDir(s32 player)
{
    static const struct { const s16 *list; s32 n; s32 dir; } isle[] = {
        { waChain0, WA_N(waChain0), 0x1E }, { waChain1, WA_N(waChain1), 0x20 }, { waChain2, WA_N(waChain2), 0x1D },
        { waChain3, WA_N(waChain3), 0x21 }, { waChain8, WA_N(waChain8), 0x1F },
    };
    s32 i, j;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < isle[i].n; j++) {
            if (GWPlayer[player].space_curr == MP4(isle[i].list[j])) {
                return isle[i].dir;
            }
        }
    }
    return 0x1E;
}

void Mp1WarioCreate(void)
{
    mp1StarBuyDirHook = WaStarBuyDir;
    mp1BooDirHook = WaStarBuyDir; /* ovl 0x65 uses the same islands */
    if (!(MP1_FLAGS & MP1_FLAG_INIT)) {
        WA_CANNON = 0;
        WA_MODE = 0;
        WA_SEEN = 0;
    }
    BoardSpaceInit(WA_FILE(0));
    Mp1StarInit(&waStar);
    Mp3BoardCreate(&waDef);
    Mp1PlacesCreate(waPlaces, sizeof(waPlaces) / sizeof(waPlaces[0]));
    waMarkMdl = Mp1ModelCreate(0x4B);
    if (waMarkMdl >= 0) {
        BoardModelVisibilitySet(waMarkMdl, FALSE);
    }
}

void Mp1WarioDestroy(void)
{
    if (waMarkMdl >= 0) {
        BoardModelKill(waMarkMdl);
        waMarkMdl = -1;
    }
    Mp3BoardKill();
    BoardSpaceDestroy();
}
