/* Spiny Desert (Mario Party 3 board 3, ROM overlay 0x4A, decomp src/overlays/w03, mostly asm) in Toad's Midway
 * Madness' slot (Kyle 2026-12-16). The picture, camera, space icons and walking rules are main.dol's
 * (board/mp3board.c); this file is the board's own part, read from the overlay's code: paths (event tables
 * D_8011D478 + the star event's exit, run through mp3-port/spiny-desert/tools/nav.py), the Millennium Star and its
 * mirage (func_80105B44 / func_80105D20 / func_8010A2C4), Koopa Bank (func_8010A930), Item Shops (func_8010B734),
 * Boo (func_8010DF54), Skeleton Key gates (func_80109AD8 / func_8010866C), the sand pits (Happening,
 * func_8011A704) and the cactus Action Time (func_80119290). Bowser and Chance Time spaces are the shared MP3 events
 * (mp3cw.c). Data: data/w33.bin (mp3-port/spiny-desert/tools/make_w33.py). */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/shop.h"
#include "game/board/lottery.h"
#include "game/board/boo_house.h"
#include "game/board/window.h"
#include "game/board/audio.h"
#include "game/board/mp3board.h"
#include "game/board/item3.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/flag.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/bowser_mode.h"
#include "game/board/com.h"
#include "game/board/ui.h"
#include "game/objsub.h"
#include "game/memory.h"
#include "game/window.h"
#include "string.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void SpinyCreate(void);
void SpinyDestroy(void);

#define SPINY_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define SD_U MP3_BOARD_UNIT
#define SD_MDL (0.1f * SD_U) /* MBBackMdlScaleGet (the picture camera's scale 0.1), in MP4 units */
#define SD_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2) /* MP3 runs at 30 frames a second */

/* ---- MP3 text (dir 5 the sand pit, 7 the cactus, 8 the mirage, 0x12 the Koopa Bank), mk_item3_mes.py ---- */
typedef struct {
    u16 id;
    const char *text;
} SpinyMes;

static const SpinyMes spinyMesTbl[] = {
#include "mp3board/sd_mes.inc"
};

static u32 SpinyMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(spinyMesTbl) / sizeof(spinyMesTbl[0])); i++) {
        if (spinyMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(spinyMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char spinyNumText[2][8];

static void SpinySay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, SpinyMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(spinyNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(spinyNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(spinyNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(spinyNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static s32 SpinySePlay(s32 mp3Se)
{
    return Item3SePlay(mp3Se, -1);
}

/* ---- paths: forward play needs no (space, back) rows on Spiny Desert: every fork is reached from one side only
   and the static links of data/w33.bin file 0 are MP3's walk (gen_nav.py, 0 rows) ---- */
#include "mp3board/sd_nav.inc"

/* ---- star: MP3 func_801059F8 (shuffle) / func_80105B44 (next + mirage) / func_80105C50 / func_80105D20 ----
   board_data (the slot's 32 bytes): 0-3 back spaces (mp3board.c), 4-5 bank coins, 6 star index, 7 flags,
   8-15 the star order (MP3 star_spawn_indices), 16 the mirage's spot (MP3 halfWordBytes[0], 0xFF none) */
#define SD_BANK_HI (GWSystem.board_data[4])
#define SD_BANK_LO (GWSystem.board_data[5])
#define SD_STAR_CUR (GWSystem.board_data[6])
#define SD_FLAGS (GWSystem.board_data[7])
#define SD_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define SD_MIRAGE (GWSystem.board_data[16])
#define SD_FLAG_SHUFFLED 0x01
#define SD_FLAG_ROUND2 0x02 /* MP3 board flag 4 */
#define SD_NO_MIRAGE 0xFF

static const s16 sdStarMasu[8] = { 4, 90, 20, 30, 40, 79, 2, 62 };          /* D_8011C140 */
static const s16 sdStarGuide[8] = { 100, 101, 102, 103, 104, 105, 106, 107 }; /* D_8011C150: the Star's stand */
static const u8 sdStarInit[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };                 /* D_8011C110 */
static const u8 sdStarEarliest[8] = { 0, 0, 0, 0, 0, 0, 0, 1 };             /* D_8011C120 */

static void SpinyStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = sdStarInit[i];
        cons[i] = sdStarEarliest[i];
    }
    for (i = 0; i < 60; i++) {
        a = BoardRandMod(8);
        b = BoardRandMod(8);
        if (a != b && a >= cons[b] && b >= cons[a]) {
            t = order[a];
            order[a] = order[b];
            order[b] = t;
            t = cons[a];
            cons[a] = cons[b];
            cons[b] = t;
        }
    }
    for (i = 0; i < 8; i++) {
        SD_STAR_ORDER(i) = order[i];
    }
}

/* func_80105B44's last part: the mirage stands at a spot later in the order (or, on the last one, at one of
   the first six) */
static void SpinyMiragePick(void)
{
    s32 cur = SD_STAR_CUR & 7;

    if (cur >= 7) {
        SD_MIRAGE = SD_STAR_ORDER(BoardRandMod(6));
    }
    else {
        SD_MIRAGE = SD_STAR_ORDER(cur + 1 + BoardRandMod(7 - cur));
    }
}

static s16 sdMirageMdl = -1;
static s16 sdMirageSpace; /* MP4 space the mirage icon is on (0 none) */
static void SpinyMirageShow(void);

static s32 SpinyStarNext(s32 placed)
{
    s32 last;

    if (!(SD_FLAGS & SD_FLAG_SHUFFLED)) {
        SpinyStarShuffle(); /* func_80107970 (the board's save init) */
        SD_STAR_CUR = 0;
        SD_FLAGS |= SD_FLAG_SHUFFLED;
        SpinyMiragePick();
        SpinyMirageShow();
        return SD_STAR_ORDER(0);
    }
    if (placed) {
        if (++SD_STAR_CUR >= 8) {
            last = SD_STAR_ORDER(7);
            SD_STAR_CUR = 0;
            SD_FLAGS |= SD_FLAG_ROUND2;
            SpinyStarShuffle();
            if (last == SD_STAR_ORDER(0)) {
                SD_STAR_ORDER(0) = SD_STAR_ORDER(7);
                SD_STAR_ORDER(7) = last;
            }
        }
        SpinyMiragePick();
        SpinyMirageShow();
    }
    return SD_STAR_ORDER(SD_STAR_CUR & 7);
}

/* the mirage: a star space (MBMasuTypeSet 0xE) with the Star's stand next to it, like the real one */
static void SpinyMirageShow(void)
{
    Vec pos;
    s32 m = SD_MIRAGE;

    if (sdMirageSpace != 0) {
        if (sdMirageSpace != BoardSpaceStarGetCurr()) {
            BoardSpaceTypeSet(0, sdMirageSpace, 1);
        }
        sdMirageSpace = 0;
    }
    if (sdMirageMdl < 0) {
        return;
    }
    if (m == SD_NO_MIRAGE || m >= 8 || m == SD_STAR_ORDER(SD_STAR_CUR & 7)) {
        BoardModelVisibilitySet(sdMirageMdl, 0);
        return;
    }
    sdMirageSpace = MP4(sdStarMasu[m]);
    BoardSpaceTypeSet(0, sdMirageSpace, 8);
    BoardSpacePosGet(0, MP4(sdStarGuide[m]), &pos);
    BoardModelPosSetV(sdMirageMdl, &pos);
    BoardModelAlphaSet(sdMirageMdl, 0xFF);
    BoardModelVisibilitySet(sdMirageMdl, 1);
}

/* func_8010A2C4, func_80105D20 = 2: the player reached the mirage. Zoom 1.6, sound 0x19C, the Star fades
   (alpha -10 a frame), "the Star was a mirage", the space shrinks back into a blue one, zoom 1.3 */
#define SD_SE_MIRAGE 0x19C
static void SpinyMirageExec(s32 player)
{
    BoardSpace *sp;
    Vec scale;
    s32 a, t;

    BoardPlayerIdleSet(player);
    Mp3ViewZoomMotWait(1.6f);
    SD_SLEEP(0x14);
    SpinySePlay(SD_SE_MIRAGE);
    for (a = 0xFF; a > 0; a -= 10) {
        if (sdMirageMdl >= 0) {
            BoardModelAlphaSet(sdMirageMdl, a);
        }
        SD_SLEEP(1);
    }
    if (sdMirageMdl >= 0) {
        BoardModelVisibilitySet(sdMirageMdl, 0);
    }
    SpinySay(0x0800, -1, -1);
    sp = BoardSpaceGet(0, sdMirageSpace);
    if (sp != NULL) {
        scale = sp->scale;
        for (t = 9; t >= 0; t--) { /* the space shrinks by a tenth each MP3 frame */
            sp->scale.x = scale.x * t / 10.0f;
            sp->scale.z = scale.z * t / 10.0f;
            SD_SLEEP(1);
        }
        BoardSpaceTypeSet(0, sdMirageSpace, 1);
        for (t = 1; t <= 10; t++) {
            sp->scale.x = scale.x * t / 10.0f;
            sp->scale.z = scale.z * t / 10.0f;
            SD_SLEEP(1);
        }
        sp->scale = scale;
    }
    sdMirageSpace = 0;
    SD_MIRAGE = SD_NO_MIRAGE;
    Mp3ViewZoomMotWait(1.3f);
}

/* ---- Koopa Bank (func_8010A930 = MB1Ev_BankMasu): passing pays 5 coins in, landing takes them all ----
   coins: MP3 model 0x1E (w33 file 57) x5 at the invisible spots 124 / 122 (D_8011C1EC), offsets D_8011C1F0,
   tilt D_8011C234; one coin shows per 10 coins banked, up to 5 */
#define SD_FILE_BANK_COIN 57
static const s16 sdBankMasu[2] = { 124, 122 };
static const float sdBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float sdBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 sdBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 SpinyBankGet(void)
{
    return (SD_BANK_HI << 8) | SD_BANK_LO;
}

static void SpinyBankCoinHide(void)
{
    s32 count = (SpinyBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (sdBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(sdBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void SpinyBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        sdBankCoinMdl[i] = BoardModelCreate(SPINY_FILE(SD_FILE_BANK_COIN), NULL, 1);
        BoardSpacePosGet(0, MP4(sdBankMasu[i / 5]), &pos);
        BoardModelPosSet(sdBankCoinMdl[i], pos.x + sdBankCoinOfs[slot][0] * SD_U, pos.y + sdBankCoinOfs[slot][1] * SD_U,
            pos.z + sdBankCoinOfs[slot][2] * SD_U);
        BoardModelRotSet(sdBankCoinMdl[i], sdBankCoinRot[slot][0], 0.0f, sdBankCoinRot[slot][1]);
        BoardModelScaleSet(sdBankCoinMdl[i], SD_MDL, SD_MDL, SD_MDL);
    }
    SpinyBankCoinHide();
}

static void SpinyBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (sdBankCoinMdl[i] >= 0) {
            BoardModelKill(sdBankCoinMdl[i]);
            sdBankCoinMdl[i] = -1;
        }
    }
}

static void SpinyBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    SD_BANK_HI = (u8)(coins >> 8);
    SD_BANK_LO = (u8)coins;
    SpinyBankCoinHide();
}

static void SpinyBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = SpinyBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            SpinySay(0x1201, coins, bank + coins);
            SpinyBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            SpinySay(0x1202, bank, -1);
        }
        else {
            SpinySay(0x1200, bank + 5, -1);
            SpinyBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        SpinySay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        SpinyBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: happy */
        HuPrcSleep(30);
    }
    else {
        SpinySay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates (func_80109AD8 at 116 / 140 walking forward: no key, or kept = turned back to
   66 / 52 (MoveNext (10,1) / (11,2) + reverse); the gate itself is 125 / 126 (func_8010F128 / F144 open it).
   Model: Spiny Desert's MP3 gate 0x16E = data/mp3item.bin gate design 2 (item3gate.c), facing 116 -> 117 and
   140 -> 141; doors swing 120 degrees about (+-175, 300) ---- */
#define SD_GATE_OPEN 120.0f
#define SD_GATE_KIND 2
static const s16 sdGateMasu[2] = { 125, 126 };
static const s16 sdGateDir[2][2] = { { 116, 117 }, { 140, 141 } };
static const float sdGateDoorX[2] = { 175.0f, -175.0f };
#define SD_GATE_DOOR_Y 300.0f
static s16 sdGateMdl[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };
static float sdGateYaw[2];
static float sdGateAng[2];

static BOOL SpinyHasKey(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void SpinyGateExec(s32 player, s32 space, s32 back)
{
    s32 g = (space == MP4(116)) ? 0 : 1;
    s32 gate = MP4(sdGateMasu[g]);
    s32 next;

    if (back == gate || back <= 0 || Item3ReverseIs(player)) {
        return; /* only walking towards the gate (rev & 1 clear) */
    }
    next = (SpinyHasKey(player) && Item3GateKeyAsk(player)) ? gate : back;
    Mp3NavLinksSet(space, 1, &next);
}

static void SpinyGateDoorsSet(s32 g)
{
    float s = sind(sdGateYaw[g]);
    float c = cosd(sdGateYaw[g]);
    float x, y;
    Vec pos;
    s32 d;

    BoardSpacePosGet(0, MP4(sdGateMasu[g]), &pos);
    for (d = 0; d < 2; d++) {
        x = sdGateDoorX[d] * SD_MDL;
        y = SD_GATE_DOOR_Y * SD_MDL;
        BoardModelPosSet(sdGateMdl[g][1 + d], pos.x + x * c, pos.y + y, pos.z - x * s);
        BoardModelRotSet(sdGateMdl[g][1 + d], 0.0f,
            sdGateYaw[g] + ((sdGateDoorX[d] < 0.0f) ? -1.0f : 1.0f) * SD_GATE_OPEN * sdGateAng[g], 0.0f);
    }
}

static void SpinyGateCreate(void)
{
    Vec pos, to;
    s32 g, d;

    if (!Item3On() || Item3FileCount() < ITEM3_FILE_GATE + SD_GATE_KIND * 3 + 3) {
        return;
    }
    for (g = 0; g < 2; g++) {
        BoardSpacePosGet(0, MP4(sdGateDir[g][0]), &to);
        BoardSpacePosGet(0, MP4(sdGateDir[g][1]), &pos);
        sdGateYaw[g] = 90.0f - atan2d(pos.z - to.z, pos.x - to.x);
        sdGateAng[g] = 0.0f;
        BoardSpacePosGet(0, MP4(sdGateMasu[g]), &pos);
        for (d = 0; d < 3; d++) {
            sdGateMdl[g][d] = BoardModelCreate(Item3DataNum(ITEM3_FILE_GATE + SD_GATE_KIND * 3 + d), NULL, 0);
            BoardModelScaleSet(sdGateMdl[g][d], SD_MDL, SD_MDL, SD_MDL);
        }
        BoardModelPosSetV(sdGateMdl[g][0], &pos);
        BoardModelRotSet(sdGateMdl[g][0], 0.0f, sdGateYaw[g], 0.0f);
        SpinyGateDoorsSet(g);
    }
}

static void SpinyGateKill(void)
{
    s32 g, d;

    for (g = 0; g < 2; g++) {
        for (d = 0; d < 3; d++) {
            if (sdGateMdl[g][d] >= 0) {
                BoardModelKill(sdGateMdl[g][d]);
                sdGateMdl[g][d] = -1;
            }
        }
    }
}

static void SpinyGateOpenProc(void)
{
    s32 g = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 t;

    SD_SLEEP(10);
    for (t = 1; t <= 30; t++) { /* the door motion: 15 MP3 frames */
        sdGateAng[g] = t / 30.0f;
        SpinyGateDoorsSet(g);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

static void SpinyGateOpen(s32 g)
{
    HUPROCESS *proc;

    if (sdGateMdl[g][0] < 0) {
        return;
    }
    proc = HuPrcCreate(SpinyGateOpenProc, 0x2004, 0x1000, 0);
    proc->user_data = (void *)(intptr_t)(g);
}

static void SpinyGateShut(void)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (sdGateMdl[g][0] >= 0 && sdGateAng[g] != 0.0f) {
            sdGateAng[g] = 0.0f;
            SpinyGateDoorsSet(g);
        }
    }
}

/* the board's own events (sand pits, cactus Action Time): below */
static BOOL SpinyCactusExec(s32 player, s32 space, s32 back);
static s32 SpinyHappening(void);
static void SpinyEvCreate(void);
static void SpinyEvKill(void);
static BOOL SpinyStep(s32 player, s32 to);

static BOOL SpinyMoveStart(s32 player)
{
    SpinyGateShut();
    return FALSE;
}

/* ---- the board's pass events (D_8011D1C4 / D_8011D478 / D_8011D23C, activation 1) ---- */
static s32 SpinyWalk(s32 player, s32 space, s32 back)
{
    if (sdMirageSpace != 0 && space == sdMirageSpace) {
        SpinyMirageExec(player);
        return 0;
    }
    if (SpinyCactusExec(player, space, back)) {
        return 0;
    }
    switch (space) {
        case MP4(28):
        case MP4(95):
            SpinyBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case MP4(110):
        case MP4(113):
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE); /* func_8010B734 (MB1Ev_ShopMasu) */
            }
            break;

        case MP4(142):
            Item3BooStealExec(player, FALSE); /* func_8010DF54 (MB1Ev_Teresa) */
            break;

        case MP4(116):
        case MP4(140):
            SpinyGateExec(player, space, back);
            break;

        case MP4(125):
            SpinyGateOpen(0);
            break;

        case MP4(126):
            SpinyGateOpen(1);
            break;
    }
    return 0;
}

/* Item3BoardHookSet: the Bowser Phone calls Bowser (the shared koopa overlay) */
static BOOL SpinyItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        Mp3BowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static BOOL SpinyLand(s32 player, s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case 3: /* Bowser space: MP3's own Bowser event (not in Bowser Mode, which has its own Bowser) */
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2;
            Mp3BowserExec(player);
            return TRUE;

        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3; /* the bank paid out on the way in (SpinyWalk) */
            return TRUE;

        case MP3_MP4TYPE_CHANCE:
            GWPlayer[player].color = 3;
            Mp3ChanceExec(player);
            return TRUE;

        case MP3_MP4TYPE_ITEM:
        case MP3_MP4TYPE_GAMEGUY:
            GWPlayer[player].color = 3;
            return TRUE;
    }
    return FALSE;
}

static const Mp3BoardDef spinyDef = { sdNavTbl, SpinyWalk, SpinyLand, SpinyStarNext, SpinyMoveStart, SpinyStep };

/* ---- create / destroy ---- */
static s16 spinyStarHostMdl = -1;
static s32 spinyStarHostMotTbl[] = { SPINY_FILE(30), -1 };
static s32 spinyMirageMotTbl[] = { SPINY_FILE(30), -1 };

void SpinyCreate(void)
{
    BoardSpaceInit(SPINY_FILE(0));
    Mp3BoardCreate(&spinyDef);
    spinyStarHostMdl = BoardModelCreate(SPINY_FILE(29), spinyStarHostMotTbl, 0);
    BoardModelPosSet(spinyStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(spinyStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    sdMirageMdl = BoardModelCreate(SPINY_FILE(29), spinyMirageMotTbl, 0);
    BoardModelMotionStart(sdMirageMdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(sdMirageMdl, 0);
    sdMirageSpace = 0;
    if (SD_FLAGS & SD_FLAG_SHUFFLED) {
        SpinyMirageShow(); /* a saved game: the mirage stands where it stood */
    }
    BoardSpaceLandEventFuncSet(SpinyHappening);
    BoardStarHostSet(spinyStarHostMdl);
    BoardBooHouseHostSet(spinyStarHostMdl);
    BoardLotteryHostSet(spinyStarHostMdl);
    BoardShopHostSet(spinyStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(372); /* the MP3 board events bank (Bowser, Chance Time) */
    Item3BoardHookSet(SpinyItemHook);
    SpinyGateCreate();
    SpinyBankCoinCreate();
    SpinyEvCreate();
}

void SpinyDestroy(void)
{
    SpinyEvKill();
    Item3BoardHookSet(NULL);
    SpinyGateKill();
    SpinyBankCoinKill();
    Mp3BoardKill();
    if (sdMirageMdl != -1) {
        BoardModelKill(sdMirageMdl);
        sdMirageMdl = -1;
    }
    if (spinyStarHostMdl != -1) {
        BoardModelKill(spinyStarHostMdl);
        spinyStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}

/* ================= the board's own events ================= */
#include "mp3board/sd_events.inc"
