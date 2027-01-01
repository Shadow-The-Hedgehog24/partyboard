/* Mario Party 3's tutorial board (space file 0x13/576, HVQ-FS dir 21 896 x 672, ROM overlay 0x4E "w10", all asm in
 * the decomp) as a normal board you pick and play (Kyle 2026-12-20: "the tutorial board we should see about just
 * having be a main playable board"), in Toad's Midway Madness' slot like the six MP3 boards (GW_BOARD_CUSTOM 33,
 * data/w37.bin, mp3-port/tutorial/tools/make_w37.py).
 *
 * MP3 itself only plays this board as a scripted lesson (func_80109444), so the overlay has no board rules to copy:
 * one pass event (fork 39, func_80105E10) and three chains. What is the board's own and used here:
 *  - the painted path and arrows (make_w37.py links): bottom row leftward from the start, up the left column, along
 *    the top row, down the right column; fork 39 also goes up the middle, and the middle (44) turns up, left or right;
 *  - the Star Space 41 with the Millennium Star's stand at 37 (func_80105AB8, model 0x3A at masu 0x25): the board
 *    has one Star Space, so the Star stays there (it comes back after each purchase);
 *  - Koopa Bank space 21, its coins at 47 with D_8010B818's offsets (func_80105C48, model 0x1E at masu 0x2F),
 *    the stand pops at 45 (the painted BANK);
 *  - the Item Shop at arrow space 42 (the stand pops at 43, the painted ITEMS sign);
 *  - Boo at 36 (func_80105B90, model 0x0A): passing 40 meets Boo;
 *  - Bowser 7 / 31 and Chance Time 24 are the shared MP3 events (mp3cw.c), Item / Game Guy / Battle as on the other
 *    MP3 boards.
 * Happening Spaces 1, 22, 27: MP3 gives this board no Happening event (it is only a lesson there), so these three are
 * new (Kyle 12-20 picked them), each from the scenery painted beside its space:
 *  - 1 Boo's Portrait (left column, the Boo pictures): Boo takes up to 10 coins from the leader for you;
 *  - 22 Warp Pipes (bottom row, the green pipes): down a pipe, out by the top row's pipes at 9 (skips the Star!);
 *  - 27 Coin Bags (middle path, the star coin bags): a bag bursts, 5-10 coins rain down.
 * The picture size and camera come from the archive's file 4 ('CAM1', mp3board.c). */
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
#include "game/board/item2.h"
#include "game/wipe.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/flag.h"
#include "game/bowser_mode.h"
#include "string.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void TutorialCreate(void);
void TutorialDestroy(void);

#define TUT_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define TUT_U MP3_BOARD_UNIT
#define TUT_MDL (0.1f * TUT_U) /* MBBackMdlScaleGet (the picture camera's scale 0.1), in MP4 units */

/* ---- MP3 text (dir 0x12 the Koopa Bank), mk_item3_mes.py ---- */
typedef struct {
    u16 id;
    const char *text;
} TutMes;

static const TutMes tutMesTbl[] = {
#include "mp3board/tut_mes.inc"
};

static u32 TutMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(tutMesTbl) / sizeof(tutMesTbl[0])); i++) {
        if (tutMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(tutMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char tutNumText[2][8];

static void TutSay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, TutMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(tutNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(tutNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(tutNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(tutNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* ---- paths: every junction (39, 44) is reached from one side only and nothing walks it backwards, so the static
   links of data/w37.bin file 0 are the whole walk (no (space, back) rows) ---- */
static const Mp3NavRow tutNavTbl[] = {
    { 0, 0, 0, { 0, 0, 0 } }
};

/* ---- star: one Star Space (MP3 index 41, star slot 0) ----
   board_data (the slot's 32 bytes): 0-3 back spaces (mp3board.c), 4-5 bank coins */
#define TUT_BANK_HI (GWSystem.board_data[4])
#define TUT_BANK_LO (GWSystem.board_data[5])

static s32 TutStarNext(s32 placed)
{
    return 0;
}

/* ---- Koopa Bank (MB1Ev_BankMasu): passing pays 5 coins in, landing takes them all ----
   coins: MP3 model 0x1E (w37 file 57) x5 at the invisible spot 47 (func_80105C48, masu 0x2F), offsets D_8010B818;
   one coin shows per 10 coins banked, up to 5 */
#define TUT_FILE_BANK_COIN 57
#define TUT_BANK_COIN_MASU 47
static const float tutBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float tutBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 tutBankCoinMdl[5] = { -1, -1, -1, -1, -1 };

static s32 TutBankGet(void)
{
    return (TUT_BANK_HI << 8) | TUT_BANK_LO;
}

static void TutBankCoinHide(void)
{
    s32 count = (TutBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 5; i++) {
        if (tutBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(tutBankCoinMdl[i], i < count);
        }
    }
}

static void TutBankCoinCreate(void)
{
    Vec pos;
    s32 i;

    BoardSpacePosGet(0, MP4(TUT_BANK_COIN_MASU), &pos);
    for (i = 0; i < 5; i++) {
        tutBankCoinMdl[i] = BoardModelCreate(TUT_FILE(TUT_FILE_BANK_COIN), NULL, 1);
        BoardModelPosSet(tutBankCoinMdl[i], pos.x + tutBankCoinOfs[i][0] * TUT_U, pos.y + tutBankCoinOfs[i][1] * TUT_U,
            pos.z + tutBankCoinOfs[i][2] * TUT_U);
        BoardModelRotSet(tutBankCoinMdl[i], tutBankCoinRot[i][0], 0.0f, tutBankCoinRot[i][1]);
        BoardModelScaleSet(tutBankCoinMdl[i], TUT_MDL, TUT_MDL, TUT_MDL);
    }
    TutBankCoinHide();
}

static void TutBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (tutBankCoinMdl[i] >= 0) {
            BoardModelKill(tutBankCoinMdl[i]);
            tutBankCoinMdl[i] = -1;
        }
    }
}

static void TutBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    TUT_BANK_HI = (u8)(coins >> 8);
    TUT_BANK_LO = (u8)coins;
    TutBankCoinHide();
}

static void TutBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = TutBankGet();
    s16 stand;

    stand = Mp3StandUp(player, MP3_STAND_BANK); /* the Koopa Bank stand springs up at 45 (MP3 model 0x32) */
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            TutSay(0x1201, coins, bank + coins);
            TutBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            TutSay(0x1202, bank, -1);
        }
        else {
            TutSay(0x1200, bank + 5, -1);
            TutBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        TutSay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        TutBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: happy */
        HuPrcSleep(30);
    }
    else {
        TutSay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- pass events ---- */
static s32 TutWalk(s32 player, s32 space, s32 back)
{
    switch (space) {
        case MP4(21): /* Koopa Bank */
            TutBankExec(player, GWPlayer[player].roll <= 1);
            break;
        case MP4(42): /* the arrow space under the painted ITEMS sign */
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE);
            }
            break;
        case MP4(40): /* beside Boo (36) */
            Item3BooStealExec(player, FALSE);
            break;
    }
    return 0;
}

/* Item3BoardHookSet: the Bowser Phone calls Bowser (the shared koopa overlay) */
static BOOL TutItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        Mp3BowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static BOOL TutLand(s32 player, s32 space)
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
            GWPlayer[player].color = 3; /* the bank paid out on the way in (TutWalk) */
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

/* ---- Happening Spaces (new, Kyle 12-20: "we will have to invent some happenings for this board") ---- */

/* plain text -> MP4 window text: ' ' \x10, '.' \x85, ',' \x82, '!' \xC2, '?' \xC3, '\'' \x5C, '\n' new line,
   '|' next page (A to go on) */
static char tutText[256];

static u32 TutText(const char *src)
{
    char *d = tutText;
    char *end = tutText + sizeof(tutText) - 3;

    *d++ = 0x0B;
    for (; *src != 0 && d < end; src++) {
        switch (*src) {
            case ' ': *d++ = 0x10; break;
            case '.': *d++ = (char)0x85; break;
            case ',': *d++ = (char)0x82; break;
            case '!': *d++ = (char)0xC2; break;
            case '?': *d++ = (char)0xC3; break;
            case '\'': *d++ = 0x5C; break;
            case '\n': *d++ = 0x0A; break;
            case '|': *d++ = (char)0xFF; *d++ = 0x0B; break;
            default: *d++ = *src; break;
        }
    }
    *d++ = (char)0xFF;
    *d = 0;
    return PPC_MES_PTR(tutText);
}

static void TutSayText(const char *text, s32 portrait)
{
    BoardWinCreate(2, TutText(text), portrait);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* one coin at a time, MP3's coin sound each (like a bank payout) */
static void TutCoinsGive(s32 player, s32 coins)
{
    s32 i;
    s32 step = (coins < 0) ? -1 : 1;

    for (i = 0; i != coins; i += step) {
        BoardPlayerCoinsAdd(player, step);
        HuAudFXPlay(step > 0 ? 7 : 14);
        HuPrcSleep(4);
    }
}

/* 1: Boo's Portrait. Boo comes out of the painting, flies to the leader (most Stars, then coins, among the others
   who have coins), takes up to 10 coins and brings them back. */
static void TutBooPortrait(s32 player)
{
    char buf[128];
    s32 leader = -1;
    s32 coins;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == player || BoardPlayerCoinsGet(i) <= 0) {
            continue;
        }
        if (leader < 0 || GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i) > GWStarsGet(leader) * 1000 + BoardPlayerCoinsGet(leader)) {
            leader = i;
        }
    }
    Item3SePlay(ITEM3_SE_BOO_LAUGH);
    Item2BooMdlAppear(player);
    if (leader < 0) {
        TutSayText("Hee hee hee! You woke me up!|Nobody has any coins for me\nto take. How boring!", ITEM3_PORTRAIT_BOO);
        Item2BooMdlLeave();
        return;
    }
    coins = BoardPlayerCoinsGet(leader);
    if (coins > 10) {
        coins = 10;
    }
    TutSayText("Hee hee hee! You found my portrait!|As thanks, I'll swipe some coins\nfrom the leader for you!", ITEM3_PORTRAIT_BOO);
    Item2BooMdlGoTo(leader);
    Item2BooMdlGrab(leader);
    TutCoinsGive(leader, -coins);
    HuPrcSleep(20);
    Item2BooMdlGoTo(player);
    TutCoinsGive(player, coins);
    sprintf(buf, "Hee hee! Here are %d coins.\nDon't spend them all at once!", coins);
    TutSayText(buf, ITEM3_PORTRAIT_BOO);
    Item2BooMdlLeave();
}

/* 22: Warp Pipes. Down the green pipe, out of the top row's pipes at MP3 space 9 (back 8), as if walked there. */
#define TUT_PIPE_TO 9
#define TUT_PIPE_BACK 8
#define TUT_PIPE_DEPTH (30.0f * TUT_U)

static void TutPlayerSink(s32 player, float from, float to, s32 frames)
{
    Vec pos;
    s32 i;

    BoardPlayerPosGet(player, &pos);
    for (i = 1; i <= frames; i++) {
        pos.y = from + (to - from) * i / frames;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
}

static void TutWarpPipe(s32 player)
{
    Vec pos;

    TutSayText("A warp pipe opened up\nunder your feet!", -1);
    BoardPlayerPosGet(player, &pos);
    HuAudFXPlay(0x318); /* MP4 Warp Pipe (item.c ExecItemPipe) */
    TutPlayerSink(player, pos.y, pos.y - TUT_PIPE_DEPTH, 30);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, MP4(TUT_PIPE_TO), &pos);
    pos.y -= TUT_PIPE_DEPTH;
    BoardPlayerPosSetV(player, &pos);
    GWPlayer[player].space_prev = MP4(TUT_PIPE_BACK);
    GWPlayer[player].space_curr = MP4(TUT_PIPE_TO);
    Mp3NavBackSet(player, MP4(TUT_PIPE_BACK));
    Mp3NavApply(MP4(TUT_PIPE_TO), MP4(TUT_PIPE_BACK));
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HuAudFXPlay(0x318);
    TutPlayerSink(player, pos.y, pos.y + TUT_PIPE_DEPTH, 30);
    BoardPlayerIdleSet(player);
}

/* 27: Coin Bags. A bag bursts over the player: 5-10 MP3 coins (file 57) fall on him, one coin each. */
#define TUT_RAIN_MAX 10

static void TutCoinBags(s32 player)
{
    char buf[96];
    s16 mdl[TUT_RAIN_MAX];
    float y0[TUT_RAIN_MAX];
    Vec pos;
    s32 coins = 5 + BoardRandMod(6);
    s32 i, t;

    BoardPlayerPosGet(player, &pos);
    HuAudFXPlay(0x30D); /* MP4 Item Bag coming out (item.c ExecItemBagShow) */
    for (i = 0; i < coins; i++) {
        mdl[i] = BoardModelCreate(TUT_FILE(TUT_FILE_BANK_COIN), NULL, 1);
        y0[i] = pos.y + 80.0f * TUT_U; /* all from the same height, one every 6 frames: each lands in ~17 */
        BoardModelPosSet(mdl[i], pos.x + ((i % 3) - 1) * 6.0f * TUT_U, y0[i], pos.z + ((i % 2) * 2 - 1) * 4.0f * TUT_U);
        BoardModelScaleSet(mdl[i], TUT_MDL, TUT_MDL, TUT_MDL);
    }
    /* they fall one after another (one every 6 frames), each paid as it lands on the player */
    for (t = 0; t < coins * 6 + 30; t++) {
        for (i = 0; i < coins; i++) {
            float y;
            s32 ft = t - i * 6;

            if (mdl[i] < 0 || ft < 0) {
                continue;
            }
            y = y0[i] - ft * ft * 0.25f * TUT_U;
            BoardModelRotSet(mdl[i], 0.0f, t * 12.0f, 0.0f);
            if (y <= pos.y + 10.0f * TUT_U) {
                BoardModelKill(mdl[i]);
                mdl[i] = -1;
                BoardPlayerCoinsAdd(player, 1);
                HuAudFXPlay(7);
                continue;
            }
            BoardModelPosSet(mdl[i], pos.x + ((i % 3) - 1) * 6.0f * TUT_U, y, pos.z + ((i % 2) * 2 - 1) * 4.0f * TUT_U);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < coins; i++) {
        if (mdl[i] >= 0) { /* never reached the player: paid anyway */
            BoardModelKill(mdl[i]);
            BoardPlayerCoinsAdd(player, 1);
        }
    }
    BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* happy */
    sprintf(buf, "A coin bag burst open!\nYou got %d coins!", coins);
    TutSayText(buf, -1);
    BoardPlayerIdleSet(player);
}

static s32 TutHappening(void)
{
    s32 player = GWSystem.player_curr;

    switch (GWPlayer[player].space_curr) {
        case MP4(1):
            TutBooPortrait(player);
            break;
        case MP4(22):
            TutWarpPipe(player);
            break;
        case MP4(27):
            TutCoinBags(player);
            break;
        default:
            OSReport("mp3tut: Happening Space %d has no event\n", GWPlayer[player].space_curr);
            break;
    }
    return 0;
}

static const Mp3BoardDef tutDef = { tutNavTbl, TutWalk, TutLand, TutStarNext, NULL, NULL };

/* ---- create / destroy ---- */
static s16 tutStarHostMdl = -1;
static s32 tutStarHostMotTbl[] = { TUT_FILE(30), -1 };

void TutorialCreate(void)
{
    BoardSpaceInit(TUT_FILE(0));
    Mp3BoardCreate(&tutDef);
    tutStarHostMdl = BoardModelCreate(TUT_FILE(29), tutStarHostMotTbl, 0);
    BoardModelPosSet(tutStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(tutStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(TutHappening);
    BoardStarHostSet(tutStarHostMdl);
    BoardBooHouseHostSet(tutStarHostMdl);
    BoardLotteryHostSet(tutStarHostMdl);
    BoardShopHostSet(tutStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(372); /* the MP3 board events bank (Bowser, Chance Time) */
    Item3BoardHookSet(TutItemHook);
    TutBankCoinCreate();
}

void TutorialDestroy(void)
{
    Item3BoardHookSet(NULL);
    TutBankCoinKill();
    Mp3BoardKill();
    if (tutStarHostMdl != -1) {
        BoardModelKill(tutStarHostMdl);
        tutStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
