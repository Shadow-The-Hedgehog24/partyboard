/* Woody Woods (Mario Party 3 board 4, ROM overlay 0x4B = decomp src/overlays/w04, all asm) in its MP3 board slot
 * (GW_BOARD_CUSTOM_WOODY 16, data/w34.bin, Kyle 2026-12-16: everything 1 to 1 with MP3). The picture, camera, space
 * icons and walking rules are main.dol's (board/mp3board.c); the Bowser space and Chance Time are every MP3 board's
 * (mp3cw.c, Mp3BowserExec / Mp3ChanceExec); this file is the board's own part. Data: data/w34.bin
 * (mp3-port/woody-woods/tools/make_w34.py: 0-3 board, 40-66 = w31.bin's shared MP3 files, 67-77 Woody Woods'
 * models, 78-82 window faces).
 *
 * Read from the overlay (Woody Woods thread 12-16, VRAM 0x801059A0 = ROM 0x367930):
 *  - func_80107B34: stars { 0x4B 0x46 0x16 0x25 0x35 0x30 0x09 0x03 }, Toad's spots { 0x63 0x64 0x62 0x61 0x60 0x5F
 *    0x65 0x5E }, shuffle tables { 0 1 2 4 6 3 5 7 } / { 0 0 0 0 0 1 1 1 }; Koopa Bank 61 / 6 (func_8010A400, coin
 *    piles at 120 / 110), Item Shops 113 / 140 (func_8010B1FC), Boo 141 (func_8010DA1C), Skeleton Key gates at
 *    0x6F / 0x6A (func_801098A0 at 112 / 105 / 136 / 107, the doors open on 111 / 106);
 *  - the walk events (42 handlers, D_8011C9C0): run in a MIPS emulator over the board's chains for all 8 settings
 *    of Monty Mole's three arrows (GwSystem+0x3E/0x40/0x42) and for MP3's backward walk (rev & 0x80, Reverse
 *    Mushroom; + GwSystem+0x46, Evil Woody's Reverse Fruit) -> include/mp3board/ww_nav.inc (woody-woods/tools
 *    gen_nav.py, gen_rev.py);
 *  - Monty Mole (func_80119FCC): his hole 0x178 + Monty 0x0A/0x156 come up at D_8011DE80 { 129 131 130 }, he spins
 *    and turns an arrow sign (0x177 at D_8011B9BC { 122 121 123 }) round; every round from turn 2 he turns all
 *    three (func_8011A91C, MBMasuEventCall(-2, 7)); his hut at 104 / 115 does it for 5 coins (func_8011A5DC);
 *    Happening spaces 0x4F / 0x0C / 0x3B turn one (func_8011A4E0);
 *  - Woody / Evil Woody (Happening 0x3F 0x49 0x4A / 0x1F 0x21 0x22, func_801183D4 / func_801191B8): ACTION TIME,
 *    two fruits fall out of the leaves; catch one (stick left / right): Plus Coin (+5) / Forward Fruit (roll again)
 *    or Minus Coin (-5) / Reverse Fruit (roll again backwards).
 */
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
#include "game/board/view.h"
#include "game/board/ui.h"
#include "game/board/basic_space.h"
#include "game/board/mp3board.h"
#include "game/board/item3.h"
#include "game/board/com.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/object.h"
#include "game/hu3d.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/bowser_mode.h"
#include "dolphin/os.h"
#include "ext_math.h"
#include "game/objsub.h"
#include "stdio.h"

void WoodyCreate(void);
void WoodyDestroy(void);

#define WW_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define WW_U MP3_BOARD_UNIT
#define WW_MDL (0.1f * WW_U) /* MBBackMdlScaleGet (0.1) in MP4 units */
#define WW_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2)

#define WW_FILE_AT_LOGO 40 /* w31's ACTION TIME logo (MP3 0x13/0xF7) */
#define WW_FILE_BANK_COIN 57
#define WW_FILE_ARROW 67
#define WW_FILE_HOLE 68
#define WW_FILE_MOLE 69
#define WW_FILE_LEAF 70  /* + 1 Evil Woody's */
#define WW_FILE_FRUIT 72 /* + 0 Plus Coin, 1 Forward, 2 Minus Coin, 3 Reverse */
#define WW_FILE_PUFF 76
#define WW_FILE_SPARK 77

/* window faces: window.c reads portrait MP3_PORTRAIT_BOARD + n from the board's own file 78 + n */
#define WW_FACE_KOOPA (MP3_PORTRAIT_BOARD + 0)
#define WW_FACE_KEY (MP3_PORTRAIT_BOARD + 1)
#define WW_FACE_MOLE (MP3_PORTRAIT_BOARD + 2)
#define WW_FACE_WOODY (MP3_PORTRAIT_BOARD + 3)
#define WW_FACE_EVIL (MP3_PORTRAIT_BOARD + 4)

/* MP3 sound ids (MP7X entry 375, mk_mp3snd.py; Item3SePlay plays nothing if the bank is missing) */
#define WW_SE_HOLE 0x1A2
#define WW_SE_SINK 0x1A3
#define WW_SE_TURN 0x1A4
#define WW_SE_AT 0x1A5
#define WW_SE_CATCH 0x1A6
#define WW_SE_CATCH_EVIL 0x1A7
#define WW_SE_PUFF 0x1A8
#define WW_SE_GIFT 0x19
#define WW_VOICE_HAPPY 0x274
#define WW_VOICE_SAD 0x286

/* MP4 player motions for MP3's MBPlayerMotionSet numbers */
#define WW_MOT_IDLE 1   /* MP3 -1 */
#define WW_MOT_WALK 2   /* MP3 0 */
#define WW_MOT_RUN 3    /* MP3 1 */
#define WW_MOT_HAPPY 12 /* MP3 5 */
#define WW_MOT_SAD 13   /* MP3 3 */

/* ---- MP3 text (dir 0x09 Woody, 0x0A / 0x0B Monty Mole, 0x12 the Koopa Bank, 0x41 the gates), mk_item3_mes.py ---- */
typedef struct {
    u16 id;
    const char *text;
} WwMes;

static const WwMes wwMesTbl[] = {
#include "mp3board/ww_mes.inc"
};

static u32 WwMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(wwMesTbl) / sizeof(wwMesTbl[0])); i++) {
        if (wwMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(wwMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char wwNumText[2][8];

/* MBDlgWinExec(speaker, id) (face) / MBDlgResultWinExec(id) (face -1) */
static void WwSay(s32 id, s32 face, s32 num0, s32 num1)
{
    BoardWinCreate(2, WwMesGet(id), face);
    if (num0 >= 0) {
        sprintf(wwNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(wwNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(wwNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(wwNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static s32 WwSePlay(s32 mp3Se)
{
    return Item3SePlay(mp3Se, -1);
}

/* func_8004ACE0: a character's call, MP3 id + MP3 character + 1 */
static s32 WwVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    return Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

/* MBPlayerVibrate(player, kind) */
static void WwVibrate(s32 player, s32 kind)
{
    static const s16 len[6] = { 0, 6, 12, 18, 24, 30 };

    omVibrate(GWPlayer[player].port, len[kind < 6 ? kind : 5], 4, 2);
}

static Vec WwMasuPos(s32 mp3)
{
    return BoardSpaceGet(0, MP4(mp3))->pos;
}

/* WipeCreateOut / In (MP3 type 0xB) over n MP3 frames */
static void WwWipe(s32 mode, s32 mp3Frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, mp3Frames * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* ---- paths ---- */
#include "mp3board/ww_nav.inc"

/* ---- board_data (32 bytes, cleared for a new game): 0-3 back spaces (mp3board.c), 4-5 bank coins, 6 star index,
   7 flags, 8-15 star order, 16-18 Monty Mole's arrows (GwSystem+0x3E/0x40/0x42), 19 the round they last turned ---- */
#define WW_BANK_HI (GWSystem.board_data[4])
#define WW_BANK_LO (GWSystem.board_data[5])
#define WW_STAR_CUR (GWSystem.board_data[6])
#define WW_FLAGS (GWSystem.board_data[7])
#define WW_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define WW_ARROW(i) (GWSystem.board_data[16 + (i)])
#define WW_ROUND_DONE (GWSystem.board_data[19])
#define WW_FLAG_SHUFFLED 0x01
#define WW_FLAG_ROUND2 0x02

static const u8 wwStarInit[8] = { 0, 1, 2, 4, 6, 3, 5, 7 };     /* the star shuffle's start order */
static const u8 wwStarEarliest[8] = { 0, 0, 0, 0, 0, 1, 1, 1 }; /* the first place in the order a spot may take */

static void WwStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = wwStarInit[i];
        cons[i] = wwStarEarliest[i];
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
        WW_STAR_ORDER(i) = order[i];
    }
}

static s32 WwStarNext(s32 placed)
{
    s32 last;

    if (!(WW_FLAGS & WW_FLAG_SHUFFLED)) {
        WwStarShuffle();
        WW_STAR_CUR = 0;
        WW_FLAGS |= WW_FLAG_SHUFFLED;
        return WW_STAR_ORDER(0);
    }
    if (placed) {
        if (++WW_STAR_CUR >= 8) {
            last = WW_STAR_ORDER(7);
            WW_STAR_CUR = 0;
            WW_FLAGS |= WW_FLAG_ROUND2;
            WwStarShuffle();
            if (last == WW_STAR_ORDER(0)) {
                WW_STAR_ORDER(0) = WW_STAR_ORDER(7);
                WW_STAR_ORDER(7) = last;
            }
        }
    }
    return WW_STAR_ORDER(WW_STAR_CUR & 7);
}

/* the Star is at one of these spots (MBComTreeExec node 2) */
static BOOL WwStarAt(u32 mask)
{
    s32 star;

    if (!(WW_FLAGS & WW_FLAG_SHUFFLED)) {
        return FALSE;
    }
    star = WW_STAR_ORDER(WW_STAR_CUR & 7);
    return (mask & (1 << star)) != 0;
}

/* ---- the nav table for the arrows (and the backward walk) ---- */
static Mp3BoardDef wwDef;
static s8 wwRevOn;      /* 0 forward, 1 Reverse Mushroom (rev & 0x80), 2 Reverse Fruit (+ GwSystem+0x46) */
static s8 wwRevPending; /* Evil Woody's Reverse Fruit: the next roll goes backwards */
static s8 wwRevPlayer = -1;
static u8 wwRevSpace, wwRevBack; /* the backward walk's last step */

static s32 WwArrowBits(void)
{
    return (WW_ARROW(0) & 1) | ((WW_ARROW(1) & 1) << 1) | ((WW_ARROW(2) & 1) << 2);
}

static const Mp3NavRow *WwNavGet(void)
{
    if (wwRevOn == 1) {
        return wwRevATbl[WwArrowBits()];
    }
    if (wwRevOn == 2) {
        return wwRevETbl[WwArrowBits()];
    }
    return wwNavTbl[WwArrowBits()];
}

static void WwNavRefresh(void)
{
    wwDef.nav = WwNavGet();
}

static const Mp3NavRow *WwNavRow(const Mp3NavRow *tbl, s32 space, s32 back)
{
    for (; tbl->space != 0; tbl++) {
        if (tbl->space == space && tbl->back == back) {
            return tbl;
        }
    }
    return NULL;
}

/* the end of a backward walk (10C230.c: rev & 0x80 -> blink / nlink swapped, rev &= ~0x81, GwSystem+0x46 = 0):
   he faces forward again, the space he came from being the way on */
static void WwRevEnd(void)
{
    const Mp3NavRow *row;
    s32 player = wwRevPlayer;
    s32 back;

    if (!wwRevOn || player < 0) {
        wwRevOn = 0;
        WwNavRefresh();
        return;
    }
    row = WwNavRow(WwNavGet(), wwRevSpace, wwRevBack);
    wwRevOn = 0;
    wwRevPlayer = -1;
    WwNavRefresh();
    if (row != NULL && row->num > 0) {
        back = row->next[0];
        Mp3NavBackSet(player, back);
        Mp3NavApply(GWPlayer[player].space_curr, back);
    }
}

/* ---- camera: MBCameraFocusModeSet(4) on a moving point / (1) back on the player ---- */
static Vec wwCamPos;
static s32 wwCamOn;
static OMOBJ *wwCamObj;

static void WwCamObjFunc(OMOBJ *obj)
{
    if (wwCamOn) {
        BoardCameraTargetSet(wwCamPos.x, wwCamPos.y, wwCamPos.z);
    }
}

static void WwCamFocus(Vec *at)
{
    wwCamPos = *at;
    BoardCameraTargetSpaceSet(-1);
    BoardCameraMoveSet(0);
    wwCamOn = TRUE;
    BoardCameraTargetSet(wwCamPos.x, wwCamPos.y, wwCamPos.z);
}

/* MBPlayerPosMoveCreate on the camera point: a straight move over n MP3 frames */
static void WwCamMove(Vec *to, s32 mp3Frames)
{
    Vec from = wwCamPos;
    s32 i, n = mp3Frames * 2;

    for (i = 1; i <= n; i++) {
        wwCamPos.x = from.x + (to->x - from.x) * i / n;
        wwCamPos.y = from.y + (to->y - from.y) * i / n;
        wwCamPos.z = from.z + (to->z - from.z) * i / n;
        HuPrcVSleep();
    }
}

static void WwCamPlayer(s32 player)
{
    wwCamOn = FALSE;
    BoardCameraTargetPlayerSet(player);
    BoardCameraMoveSet(1);
}

/* ---- player helpers ---- */
static float WwAngleDiff(float diff)
{
    while (diff > 180.0f) {
        diff -= 360.0f;
    }
    while (diff < -180.0f) {
        diff += 360.0f;
    }
    return diff;
}

/* func_800ED128 / MBVecDirGet: turn to an angle over n MP3 frames (0 = at once) */
static void WwPlayerFaceYaw(s32 player, float ang, s32 mp3Frames)
{
    float from = BoardPlayerRotYGet(player);
    float diff = WwAngleDiff(ang - from);
    s32 i, n = mp3Frames * 2;

    for (i = 1; i <= n; i++) {
        BoardPlayerRotYSet(player, from + diff * i / n);
        HuPrcVSleep();
    }
    BoardPlayerRotYSet(player, ang);
}

static void WwPlayerFace(s32 player, Vec *to, s32 mp3Frames)
{
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    WwPlayerFaceYaw(player, atan2d(to->x - pos.x, to->z - pos.z), mp3Frames);
}

/* a player move over n MP3 frames, a MP4 frame at a time from the calling loop (MBPlayerPosMoveCreate with the
   object's velocity: y speed vy and gravity g a MP3 frame make a hop; vy 0 = flat) */
typedef struct {
    s32 player;
    Vec from, to;
    s32 t, n;
    float vy, g, h;
    BOOL on;
} WwPlayerMove;

static void WwPlayerMoveStart(WwPlayerMove *m, s32 player, Vec *to, s32 mp3Frames, float vy, float g)
{
    m->player = player;
    BoardPlayerPosGet(player, &m->from);
    m->to = *to;
    m->to.y = m->from.y;
    m->t = 0;
    m->n = mp3Frames * 2;
    m->vy = vy;
    m->g = g;
    m->h = 0.0f;
    m->on = TRUE;
}

static void WwPlayerMoveStep(WwPlayerMove *m)
{
    Vec pos;

    if (!m->on) {
        return;
    }
    m->t++;
    if (m->vy != 0.0f || m->h > 0.0f) { /* half a MP3 frame's speed each MP4 frame */
        m->h += m->vy * 0.5f;
        m->vy += m->g * 0.5f;
        if (m->h < 0.0f) {
            m->h = 0.0f;
        }
    }
    pos.x = m->from.x + (m->to.x - m->from.x) * m->t / m->n;
    pos.z = m->from.z + (m->to.z - m->from.z) * m->t / m->n;
    pos.y = m->from.y + m->h * WW_U;
    if (m->t >= m->n) {
        pos.y = m->from.y;
        m->on = FALSE;
    }
    BoardPlayerPosSetV(m->player, &pos);
}

static void WwPlayerMoveWait(WwPlayerMove *m)
{
    while (m->on) {
        WwPlayerMoveStep(m);
        HuPrcVSleep();
    }
}

static void WwPlayerMot(s32 player, s32 mot, BOOL loop)
{
    BoardPlayerMotionShiftSet(player, mot, 0.0f, 4.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

static void WwPlayerMotWait(s32 player)
{
    while (!BoardPlayerMotionEndCheck(player)) {
        HuPrcVSleep();
    }
}

/* MBCoinChangeCreate + MBCoinTakeCreate */
static void WwCoins(s32 player, s32 delta)
{
    Vec pos;
    s32 left = delta;
    s8 chg;

    if (left < 0 && -left > BoardPlayerCoinsGet(player)) {
        left = -BoardPlayerCoinsGet(player);
    }
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    chg = BoardCoinChgCreate(&pos, (s8)delta);
    while (left != 0) {
        if (left > 0) {
            BoardPlayerCoinsAdd(player, 1);
            left--;
            HuAudFXPlay(7);
        }
        else {
            BoardPlayerCoinsAdd(player, -1);
            left++;
            HuAudFXPlay(14);
        }
        HuPrcSleep(6);
    }
    while (BoardCoinChgKillCheck(chg) == 0) {
        HuPrcVSleep();
    }
}

/* ---- Koopa Bank (func_8010A400 at 61 / 6) + its coin piles (MP3 model 0x1E = file 57 at 120 / 110) ---- */
static const s16 wwBankMasu[2] = { 0x78, 0x6E };
static const float wwBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float wwBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 wwBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 WwBankGet(void)
{
    return (WW_BANK_HI << 8) | WW_BANK_LO;
}

static void WwBankCoinHide(void)
{
    s32 count = (WwBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (wwBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(wwBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void WwBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        wwBankCoinMdl[i] = BoardModelCreate(WW_FILE(WW_FILE_BANK_COIN), NULL, 1);
        pos = WwMasuPos(wwBankMasu[i / 5]);
        BoardModelPosSet(wwBankCoinMdl[i], pos.x + wwBankCoinOfs[slot][0] * WW_U, pos.y + wwBankCoinOfs[slot][1] * WW_U,
            pos.z + wwBankCoinOfs[slot][2] * WW_U);
        BoardModelRotSet(wwBankCoinMdl[i], wwBankCoinRot[slot][0], 0.0f, wwBankCoinRot[slot][1]);
        BoardModelScaleSet(wwBankCoinMdl[i], WW_MDL, WW_MDL, WW_MDL);
    }
    WwBankCoinHide();
}

static void WwBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (wwBankCoinMdl[i] >= 0) {
            BoardModelKill(wwBankCoinMdl[i]);
            wwBankCoinMdl[i] = -1;
        }
    }
}

static void WwBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    WW_BANK_HI = (u8)(coins >> 8);
    WW_BANK_LO = (u8)coins;
    WwBankCoinHide();
}

static void WwBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = WwBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            WwSay(0x1201, WW_FACE_KOOPA, coins, bank + coins);
            WwBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            WwSay(0x1202, WW_FACE_KOOPA, bank, -1);
        }
        else {
            WwSay(0x1200, WW_FACE_KOOPA, bank + 5, -1);
            WwBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        WwSay(0x1203, WW_FACE_KOOPA, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        WwBankSet(0);
        BoardPlayerMotionShiftSet(player, WW_MOT_HAPPY, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(30);
    }
    else {
        WwSay(0x1204, WW_FACE_KOOPA, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates: MP3 0x13/0x175 = mp3item.bin's Woody Woods gate (item3gate.c kind 3: a frame + two doors
   that swing 120 degrees) at 0x6F / 0x6A facing from [0] to [1]; there with MP3 items, like Chilly Waters' ---- */
#define WW_GATE_OPEN 120.0f
#define WW_GATE_FILE (ITEM3_FILE_GATE + 3 * 3)
static const s16 wwGateMasu[2] = { 0x6F, 0x6A };
static const s16 wwGateDir[2][2] = { { 0x70, 0x88 }, { 0x69, 0x6B } };
static const float wwGateDoorX[2] = { 175.0f, -175.0f };
#define WW_GATE_DOOR_Y 300.0f
static s16 wwGateMdl[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };
static float wwGateYaw[2];
static float wwGateAng[2];

static BOOL WwHasKey(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void WwGateDoorsSet(s32 g)
{
    float s = sind(wwGateYaw[g]);
    float c = cosd(wwGateYaw[g]);
    float x, y;
    Vec pos = WwMasuPos(wwGateMasu[g]);
    s32 d;

    for (d = 0; d < 2; d++) {
        x = wwGateDoorX[d] * WW_MDL;
        y = WW_GATE_DOOR_Y * WW_MDL;
        BoardModelPosSet(wwGateMdl[g][1 + d], pos.x + x * c, pos.y + y, pos.z - x * s);
        BoardModelRotSet(wwGateMdl[g][1 + d], 0.0f,
            wwGateYaw[g] + ((wwGateDoorX[d] < 0.0f) ? -1.0f : 1.0f) * WW_GATE_OPEN * wwGateAng[g], 0.0f);
    }
}

static void WwGateCreate(void)
{
    Vec pos, to;
    s32 g, d;

    if (!Item3On() || Item3FileCount() < WW_GATE_FILE + 3) {
        return;
    }
    for (g = 0; g < 2; g++) {
        to = WwMasuPos(wwGateDir[g][0]);
        pos = WwMasuPos(wwGateDir[g][1]);
        wwGateYaw[g] = 90.0f - atan2d(pos.z - to.z, pos.x - to.x);
        wwGateAng[g] = 0.0f;
        pos = WwMasuPos(wwGateMasu[g]);
        for (d = 0; d < 3; d++) {
            wwGateMdl[g][d] = BoardModelCreate(Item3DataNum(WW_GATE_FILE + d), NULL, 0);
            BoardModelScaleSet(wwGateMdl[g][d], WW_MDL, WW_MDL, WW_MDL);
        }
        BoardModelPosSetV(wwGateMdl[g][0], &pos);
        BoardModelRotSet(wwGateMdl[g][0], 0.0f, wwGateYaw[g], 0.0f);
        WwGateDoorsSet(g);
    }
}

static void WwGateKill(void)
{
    s32 g, d;

    for (g = 0; g < 2; g++) {
        for (d = 0; d < 3; d++) {
            if (wwGateMdl[g][d] >= 0) {
                BoardModelKill(wwGateMdl[g][d]);
                wwGateMdl[g][d] = -1;
            }
        }
    }
}

static void WwGateOpenProc(void)
{
    s32 g = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 t;

    WW_SLEEP(10);
    for (t = 1; t <= 30; t++) {
        wwGateAng[g] = t / 30.0f;
        WwGateDoorsSet(g);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

/* func_8010EBF0 / EC0C at 111 / 106 (func_80108608): the doors swing open */
static void WwGateOpen(s32 g)
{
    HUPROCESS *proc;

    if (wwGateMdl[g][0] < 0) {
        return;
    }
    proc = HuPrcCreate(WwGateOpenProc, 0x2004, 0x1000, 0);
    proc->user_data = (void *)(intptr_t)(g);
}

static void WwGateShut(void)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (wwGateMdl[g][0] >= 0 && wwGateAng[g] != 0.0f) {
            wwGateAng[g] = 0.0f;
            WwGateDoorsSet(g);
        }
    }
}

/* func_801098A0 at 112 / 105 / 136 / 107: through the gate or back the way he came (no key: "You don't have a
   Skeleton Key..." 0x4106 beside the key's face) */
static void WwGateExec(s32 player, s32 space)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 gate = -1;
    s32 back = -1;
    s32 i;
    s32 next;

    for (i = 0; i < sp->link_cnt; i++) {
        if (sp->link[i] == MP4(0x6F) || sp->link[i] == MP4(0x6A)) {
            gate = sp->link[i];
        }
        else if (!(BoardSpaceFlagGet(0, sp->link[i]) & 0x06000000)) {
            back = sp->link[i];
        }
    }
    if (gate < 0 || back < 0) {
        return; /* coming out through the gate: nothing to open */
    }
    if (WwHasKey(player)) {
        next = Item3GateKeyAsk(player) ? gate : back;
    }
    else {
        WwSay(0x4106, WW_FACE_KEY, -1, -1);
        next = back;
    }
    Mp3NavLinksSet(space, 1, &next);
}

/* ---- Monty Mole's arrow signs (func_801087CC: 0x177 scale 3 at D_8011B9BC; func_8010873C: an arrow at 0 faces +z,
   at 1 faces -z) ---- */
static const s16 wwArrowMasu[3] = { 122, 121, 123 };
static const s16 wwHoleMasu[3] = { 129, 131, 130 };
static s16 wwArrowMdl[3] = { -1, -1, -1 };
static float wwArrowYaw[3];

static void WwArrowSet(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        wwArrowYaw[i] = (WW_ARROW(i) & 1) ? 180.0f : 0.0f;
        if (wwArrowMdl[i] >= 0) {
            BoardModelRotSet(wwArrowMdl[i], 0.0f, wwArrowYaw[i], 0.0f);
        }
    }
}

static void WwArrowCreate(void)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 3; i++) {
        wwArrowMdl[i] = BoardModelCreate(WW_FILE(WW_FILE_ARROW), NULL, 0);
        pos = WwMasuPos(wwArrowMasu[i]);
        BoardModelPosSetV(wwArrowMdl[i], &pos);
        BoardModelScaleSet(wwArrowMdl[i], WW_MDL * 3.0f, WW_MDL * 3.0f, WW_MDL * 3.0f);
    }
    WwArrowSet();
}

static void WwArrowKill(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (wwArrowMdl[i] >= 0) {
            BoardModelKill(wwArrowMdl[i]);
            wwArrowMdl[i] = -1;
        }
    }
}

/* the way on changes with the arrows: every player's links again (each turn applies them too) */
static void WwArrowNavApply(void)
{
    s32 i;

    WwNavRefresh();
    for (i = 0; i < 4; i++) {
        Mp3NavApply(GWPlayer[i].space_curr, Mp3NavBackGet(i));
    }
}

/* func_80119FCC(idx, round): Monty Mole comes up by the arrow and turns it (idx -1: all three, at arrow 0) */
static void WwMoleExec(s32 idx, BOOL round)
{
    s32 k = (idx < 0) ? 0 : idx;
    s16 hole, mole;
    Vec pos;
    float t, ang, y;
    s32 spin, i, turned = FALSE;

    pos = WwMasuPos(wwHoleMasu[k]);
    hole = BoardModelCreate(WW_FILE(WW_FILE_HOLE), NULL, 0);
    BoardModelPosSetV(hole, &pos);
    BoardModelScaleSet(hole, WW_MDL, WW_MDL, WW_MDL);
    mole = BoardModelCreate(WW_FILE(WW_FILE_MOLE), NULL, 0);
    BoardModelScaleSet(mole, WW_MDL * 1.8f, WW_MDL * 1.8f, WW_MDL * 1.8f);
    BoardModelPosSet(mole, pos.x, pos.y - 30.0f * WW_U, pos.z);
    WwSePlay(WW_SE_HOLE);
    for (t = 0.0f; t <= 135.0f; t += 7.5f) { /* up: sin(t) * 35 - 30, t + 15 a MP3 frame */
        y = sind(t) * 35.0f - 30.0f;
        BoardModelPosSet(mole, pos.x, pos.y + y * WW_U, pos.z);
        HuPrcVSleep();
    }
    WW_SLEEP(10);
    ang = wwArrowYaw[k];
    for (spin = 0; spin <= 360; spin += 20) { /* he spins 20 degrees a MP3 frame; from 181 the sign turns with him */
        for (i = 0; i < 2; i++) {
            BoardModelRotSet(mole, 0.0f, spin + i * 10.0f, 0.0f);
            if (spin >= 181) {
                if (!turned) {
                    WwSePlay(WW_SE_TURN);
                    turned = TRUE;
                }
                ang -= 10.0f;
                if (wwArrowMdl[k] >= 0) {
                    BoardModelRotSet(wwArrowMdl[k], 0.0f, ang, 0.0f);
                }
            }
            HuPrcVSleep();
        }
    }
    BoardModelRotSet(mole, 0.0f, 0.0f, 0.0f);
    WW_SLEEP(1);
    WwSePlay(WW_SE_SINK);
    for (t = 135.0f; t >= 0.0f; t -= 10.0f) { /* down: sin(t) * 25 - 20, t - 20 a MP3 frame */
        y = sind(t) * 25.0f - 20.0f;
        BoardModelPosSet(mole, pos.x, pos.y + y * WW_U, pos.z);
        HuPrcVSleep();
    }
    BoardModelKill(mole);
    BoardModelKill(hole);
    WW_SLEEP(5);
    if (idx < 0) {
        for (i = 0; i < 3; i++) {
            WW_ARROW(i) ^= 1;
        }
    }
    else {
        WW_ARROW(idx) ^= 1;
    }
    WwArrowSet();
    WwArrowNavApply();
    if (idx >= 0) {
        WwSay(0xA00, -1, -1, -1);
    }
    else if (round) {
        WwSay(0xB05, -1, -1, -1); /* func_800EC5B4(-1, 0xB05) */
    }
    else {
        WwSay(0xB03, -1, -1, -1);
    }
}

/* func_800F29EC / func_800F292C: the board view opens / closes left to right, 32 MP3 pixels a MP3 frame */
static void WwScissor(BOOL open)
{
    s32 i, x;

    for (i = 0; i < 9; i++) {
        HuPrcVSleep();
        HuPrcVSleep();
        x = 32 + 64 * (i + 1);
        if (x > 640) {
            x = 640;
        }
        if (open) {
            Hu3DCameraScissorSet(HU3D_CAM0, 0, 0, x, 480);
        }
        else {
            Hu3DCameraScissorSet(HU3D_CAM0, x, 0, (x >= 640) ? 1 : 640 - x, 480);
        }
    }
    if (open) {
        Hu3DCameraScissorSet(HU3D_CAM0, 0, 0, 640, 480);
    }
}

/* func_8011A91C (MBMasuEventCall(-2, 7) as a round starts): from turn 2 Monty Mole turns all the arrows */
static void WwRoundStart(void)
{
    Vec pos;

    if (GWSystem.turn < 2 || WW_ROUND_DONE == (u8)GWSystem.turn) {
        return;
    }
    WW_ROUND_DONE = (u8)GWSystem.turn;
    pos = WwMasuPos(wwArrowMasu[0]);
    Hu3DCameraScissorSet(HU3D_CAM0, 0, 0, 1, 480);
    WwCamFocus(&pos);
    WW_SLEEP(2);
    WwScissor(TRUE);
    WwMoleExec(-1, TRUE);
    WwScissor(FALSE);
    WwCamPlayer(GWSystem.player_curr);
    WW_SLEEP(5);
    Hu3DCameraScissorSet(HU3D_CAM0, 0, 0, 640, 480);
}

/* a turn starts: a backward walk of the last turn is over even if its landing ran no board event (MP3 ends it at
   the walk's end, 10C230.c); a new round starts with the arrows' turn */
static void WwTurnStart(s32 player)
{
    if (wwRevOn) {
        WwRevEnd();
    }
    if (player == 0) {
        WwRoundStart();
    }
}

/* func_8011A4E0: a Happening space turns one arrow (the camera goes over to it and back) */
static void WwArrowHappening(s32 player, s32 idx)
{
    Vec pos, at = WwMasuPos(wwArrowMasu[idx]);

    BoardPlayerPosGet(player, &pos);
    WwCamFocus(&pos);
    WwCamMove(&at, 15);
    WwMoleExec(idx, FALSE);
    WwCamMove(&pos, 10);
    WwCamPlayer(player);
}

/* MBComTreeExec leaf: the pick (bit 28) at the CPU's difficulty's percent, else the other one; 0 = pay, 1 = no */
static s32 WwComPick(u32 v)
{
    s32 pct = (v >> (7 * GWPlayer[GWSystem.player_curr].diff)) & 0x7F;

    if (BoardRandMod(99) < pct) {
        return (v >> 28) & 1;
    }
    return ((v >> 28) ^ 1) & 1;
}

/* the hut's trees: D_8011BF6C at 115 (steps left >= 6 / the Star at spot 0 / arrow 0), D_8011BF9C at 104 */
static s32 WwHutCom(s32 space)
{
    BOOL a0 = WW_ARROW(0) == 0;

    if (space != MP4(0x73)) {
        return WwComPick(0x03C78F1E);
    }
    if (GWPlayer[GWSystem.player_curr].roll >= 6) {
        if (WwStarAt(1)) {
            return WwComPick(a0 ? 0x0B54233C : 0x1B54233C);
        }
        return WwComPick(a0 ? 0x1B54233C : 0x0B54233C);
    }
    if (WwStarAt(1)) {
        return WwComPick(a0 ? 0x1B54233C : 0x0B54233C);
    }
    return WwComPick(a0 ? 0x0B54233C : 0x1B54233C);
}

/* func_8011A5DC: Monty Mole's hut at 104 / 115 (5 coins: he turns all the arrows) */
static void WwHutExec(s32 player, s32 space)
{
    Vec look = WwMasuPos((space == MP4(0x73)) ? 0x7F : 0x80);
    Vec at = WwMasuPos(wwArrowMasu[0]);
    s32 choice;

    Mp3ViewZoomMotWait(1.6f); /* func_800DBEC0 */
    BoardPlayerIdleSet(player);
    WwPlayerFace(player, &look, 8);
    WW_SLEEP(8);
    if (BoardPlayerCoinsGet(player) < 5) {
        WwSay(0xB01, WW_FACE_MOLE, -1, -1);
    }
    else {
        while (1) {
            choice = GWPlayer[player].com ? WwHutCom(space) : 0;
            BoardWinCreateChoice(2, WwMesGet(0xB00), WW_FACE_MOLE, 0);
            if (GWPlayer[player].com) {
                if (choice == 0) {
                    BoardComKeySetUp();
                }
                else {
                    BoardComKeySetDown();
                }
            }
            BoardWinWait();
            BoardWinKill();
            HuPrcVSleep();
            choice = BoardWinChoiceGet();
            if (choice == 2) {
                BoardViewMapExec(player);
                continue;
            }
            break;
        }
        if (choice == 0) {
            WwCoins(player, -5);
            WwSay(0xB02, WW_FACE_MOLE, -1, -1);
            WwWipe(WIPE_MODE_OUT, 16);
            WwCamFocus(&at);
            WW_SLEEP(5);
            WwWipe(WIPE_MODE_IN, 16);
            WwMoleExec(-1, FALSE);
            WwWipe(WIPE_MODE_OUT, 16);
            WwCamPlayer(player);
            WW_SLEEP(5);
            WwWipe(WIPE_MODE_IN, 16);
        }
        else {
            WwSay(0xB04, WW_FACE_MOLE, -1, -1);
        }
    }
    Mp3ViewZoomMotWait(1.3f); /* func_800DB884 */
    WW_SLEEP(10);
}

/* ---- Woody / Evil Woody (func_801183D4 / func_801191B8) ---- */
/* func_80117EA8: "ACTION TIME" (w31 file 40) flips in at (160, 90), stays 20 MP3 frames and flips out fading */
static void WwActionTimeProc(void)
{
    s16 logo, spr;
    float ang, alpha;
    s32 laps, half, fade;

    logo = HuSprGrpCreate(1);
    BoardSpriteCreate(WW_FILE(WW_FILE_AT_LOGO), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(logo, 0, spr);
    HuSprAttrSet(logo, 0, HUSPR_ATTR_LINEAR);
    HuSprGrpPosSet(logo, 288.0f, 180.0f); /* MP3 (160, 90) on its 320 x 240 screen */
    for (ang = 0.0f, laps = 0, half = 0; laps < 2;) { /* 30 degrees a MP3 frame, until it faces front twice */
        if (ang >= 90.0f && !half) {
            half = 1;
            laps++;
        }
        if (ang >= 360.0f) {
            half = 0;
            ang -= 360.0f;
        }
        HuSprScaleSet(logo, 0, 1.0f, fabs(sind(ang)));
        if (laps >= 2) {
            break;
        }
        HuPrcVSleep();
        ang += 15.0f;
    }
    HuSprScaleSet(logo, 0, 1.0f, 1.0f);
    WW_SLEEP(20);
    for (ang = 90.0f, laps = 0, half = 0, fade = 0, alpha = 255.0f; laps < 2;) {
        if (ang >= 90.0f && !half) {
            half = 1;
            laps++;
        }
        if (ang >= 360.0f) {
            half = 0;
            ang -= 360.0f;
        }
        if (!fade && laps && ang >= 90.0f && ang < 180.0f) {
            fade = 1;
        }
        if (fade) {
            alpha -= 21.0f * 0.5f;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        }
        HuSprTPLvlSet(logo, 0, alpha / 255.0f);
        if (laps >= 2) {
            break;
        }
        HuPrcVSleep();
        ang += 15.0f;
    }
    HuSprGrpKill(logo);
    HuPrcEnd();
}

/* func_8011826C: the two bunches of leaves shake (x + MBRand(30) / 10 - 1.5 every MP3 frame) */
static s16 wwLeafMdl[2] = { -1, -1 };
static const s16 *wwLeafMasu;
static s32 wwLeafOn;
static u32 wwLeafFrame;

static void WwLeafObjFunc(OMOBJ *obj)
{
    Vec pos;
    s32 i;

    if (!wwLeafOn || (wwLeafFrame++ & 1)) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (wwLeafMdl[i] < 0) {
            continue;
        }
        pos = WwMasuPos(wwLeafMasu[i]);
        pos.x += (BoardRandMod(30) / 10.0f - 1.5f) * WW_U;
        BoardModelPosSetV(wwLeafMdl[i], &pos);
    }
}

/* the stick or the + pad held left (0x200) / right (0x100) */
static BOOL WwPadPick(s32 player, s32 *pick)
{
    s32 port = GWPlayer[player].port;
    u32 btn = HuPadBtn[port] | HuPadDStk[port];

    if (btn & PAD_BUTTON_LEFT) {
        *pick = 0;
        return TRUE;
    }
    if (btn & PAD_BUTTON_RIGHT) {
        *pick = 1;
        return TRUE;
    }
    return FALSE;
}

static const s16 wwFruitMasu[2][2] = { { 133, 132 }, { 134, 135 } }; /* D_8011C998 / D_8011C99C */

static void WwFruitRun(WwPlayerMove *move, s32 player, s32 masu, Vec *home)
{
    Vec pos = WwMasuPos(masu);

    pos.y = home->y;
    WwPlayerFace(player, &pos, 0);
    WwPlayerMoveStart(move, player, &pos, 10, 0.0f, 0.0f);
    WwPlayerMot(player, WW_MOT_RUN, TRUE);
}

static void WwWoodyExec(s32 player, BOOL evil)
{
    static const char helpRight[] = M3G_STICK "Right\x85\x85\x85Pick\x10Right\x10" "Fruit"; /* 0x301A */
    static const char helpLeft[] = M3G_STICK "Left\x85\x85\x85Pick\x10Left\x10" "Fruit";    /* 0x301B */
    const s16 *masu = wwFruitMasu[evil ? 1 : 0];
    s32 face = evil ? WW_FACE_EVIL : WW_FACE_WOODY;
    s32 fruitFile[2];
    s32 kind[2]; /* sp60 after MBArrayShuffle: 0 the coin fruit, 1 the move fruit */
    s16 fruit[2], fx[2], gift, win[2];
    Vec home, stand, woody, pos, cam;
    WwPlayerMove move;
    float drop, scale, size[2], fy[2];
    s32 pick = -1, i, wait, t, alpha, frame = 0;
    OMOBJ *leafObj;

    fruitFile[0] = WW_FILE_FRUIT + (evil ? 2 : 0);
    fruitFile[1] = WW_FILE_FRUIT + (evil ? 3 : 1);
    fx[0] = fx[1] = -1;
    BoardPlayerPosGet(player, &home);
    stand = WwMasuPos(evil ? 0x8A : 0x89);
    woody = WwMasuPos(evil ? 0x7E : 0x7C);
    /* "Hi there, <name>. Since you came to visit me..." */
    BoardWinCreate(2, WwMesGet(evil ? 0x905 : 0x900), face);
    BoardWinInsertMesSet(BoardPlayerGetCharMess(player), 0);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    /* he hops over in front of the tree (15 MP3 frames, y speed 6, gravity -0.75), faces it, the camera follows */
    WwPlayerFace(player, &stand, 5);
    WwPlayerMot(player, WW_MOT_WALK, TRUE);
    WwPlayerMoveStart(&move, player, &stand, 15, 6.0f, -0.75f);
    WwPlayerMoveWait(&move);
    WwPlayerMot(player, WW_MOT_IDLE, TRUE);
    WwPlayerFace(player, &woody, 5);
    BoardPlayerPosGet(player, &cam);
    WwCamFocus(&cam);
    WwCamMove(&woody, 10);
    BoardStatusShowSetAll(0);
    /* the leaves (0x179 / Evil Woody's 0x17A) and a fruit in each (shuffled) */
    for (i = 0; i < 2; i++) {
        wwLeafMdl[i] = BoardModelCreate(WW_FILE(WW_FILE_LEAF + (evil ? 1 : 0)), NULL, 0);
        pos = WwMasuPos(masu[i]);
        BoardModelPosSetV(wwLeafMdl[i], &pos);
        BoardModelScaleSet(wwLeafMdl[i], WW_MDL, WW_MDL, WW_MDL);
    }
    wwLeafMasu = masu;
    wwLeafOn = TRUE;
    leafObj = omAddObjEx(boardObjMan, 0x1000, 0, 0, -1, WwLeafObjFunc);
    kind[0] = BoardRandMod(2);
    kind[1] = kind[0] ^ 1;
    for (i = 0; i < 2; i++) {
        fruit[i] = BoardModelCreate(WW_FILE(fruitFile[kind[i]]), NULL, 0);
        pos = WwMasuPos(masu[i]);
        BoardModelPosSetV(fruit[i], &pos);
        BoardModelScaleSet(fruit[i], WW_MDL, WW_MDL, WW_MDL);
        fy[i] = pos.y;
    }
    WwSePlay(WW_SE_AT);
    WwVibrate(player, 5);
    HuPrcChildCreate(WwActionTimeProc, 0x2003, 0x2000, 0, HuPrcCurrentGet());
    WW_SLEEP(0x1E);
    /* the help window (func_8005A968 + MBHelpWinCreate 0x18 / 0x19) */
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(helpRight));
    win[0] = HuWinCreate(288.0f - size[0] / 2, 364.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win[0], 0);
    HuWinMesSet(win[0], PPC_MES_PTR(helpRight));
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(helpLeft));
    win[1] = HuWinCreate(288.0f - size[0] / 2, 400.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win[1], 0);
    HuWinMesSet(win[1], PPC_MES_PTR(helpLeft));
    /* MBRand(20) + 20 MP3 frames: only a human can pick yet */
    wait = BoardRandMod(20) + 20;
    move.on = FALSE;
    for (t = 0; t < wait * 2; t++) {
        if (pick < 0 && !GWPlayer[player].com && WwPadPick(player, &pick)) {
            WwFruitRun(&move, player, masu[pick], &home);
        }
        WwPlayerMoveStep(&move);
        HuPrcVSleep();
    }
    /* they fall: speed 0.5 + 0.2 a MP3 frame (at most 2), 0.01 smaller a MP3 frame, until fruit 0 is under 20;
       a CPU makes up its mind with 1 chance in 10 a MP3 frame */
    drop = 0.5f;
    scale = 1.0f;
    while (fy[0] >= 20.0f * WW_U) {
        for (i = 0; i < 2; i++) {
            fy[i] -= drop * WW_U * 0.5f;
            pos = WwMasuPos(masu[i]);
            BoardModelPosSet(fruit[i], pos.x, fy[i], pos.z);
            BoardModelScaleSet(fruit[i], WW_MDL * scale, WW_MDL * scale, WW_MDL * scale);
        }
        scale -= 0.005f;
        drop += 0.1f;
        if (drop >= 2.0f) {
            drop = 2.0f;
        }
        if (pick < 0) {
            if (GWPlayer[player].com) {
                if ((frame++ & 1) == 0 && BoardRandMod(10) == 0) {
                    pick = BoardRandMod(2) != 0;
                }
            }
            else {
                WwPadPick(player, &pick);
            }
            if (pick >= 0) {
                WwFruitRun(&move, player, masu[pick], &home);
            }
        }
        WwPlayerMoveStep(&move);
        HuPrcVSleep();
    }
    HuWinKill(win[0]);
    HuWinKill(win[1]);
    /* the one not caught goes up in a puff (0x0B/0x3C, scale 2); both sink 0.75 and shrink 0.1 a MP3 frame */
    while (scale > 0.0f) {
        for (i = 0; i < 2; i++) {
            if (i != pick) {
                BoardModelVisibilitySet(fruit[i], FALSE);
                if (fx[i] < 0) {
                    fx[i] = BoardModelCreate(WW_FILE(WW_FILE_PUFF), NULL, 0);
                    pos = WwMasuPos(masu[i]);
                    pos.y = fy[i];
                    BoardModelPosSetV(fx[i], &pos);
                    BoardModelScaleSet(fx[i], WW_MDL * 2.0f, WW_MDL * 2.0f, WW_MDL * 2.0f);
                    BoardModelMotionStart(fx[i], 0, HU3D_MOTATTR_NONE);
                    if (pick < 0 && i == 0) {
                        WwSePlay(WW_SE_PUFF);
                    }
                }
            }
            fy[i] -= 0.75f * WW_U * 0.5f;
            pos = WwMasuPos(masu[i]);
            BoardModelPosSet(fruit[i], pos.x, fy[i], pos.z);
            BoardModelScaleSet(fruit[i], WW_MDL * scale, WW_MDL * scale, WW_MDL * scale);
        }
        scale -= 0.05f;
        if (scale < 0.0f) {
            scale = 0.0f;
        }
        WwPlayerMoveStep(&move);
        HuPrcVSleep();
    }
    WwPlayerMoveWait(&move);
    /* the caught one sparkles (0x0B/0x3B, scale 2) */
    if (pick >= 0) {
        fx[pick] = BoardModelCreate(WW_FILE(WW_FILE_SPARK), NULL, 0);
        pos = WwMasuPos(masu[pick]);
        pos.y = fy[pick];
        BoardModelPosSetV(fx[pick], &pos);
        BoardModelScaleSet(fx[pick], WW_MDL * 2.0f, WW_MDL * 2.0f, WW_MDL * 2.0f);
        BoardModelMotionStart(fx[pick], 0, HU3D_MOTATTR_NONE);
        WwSePlay(evil ? WW_SE_CATCH_EVIL : WW_SE_CATCH);
        WwVibrate(player, 3);
    }
    for (i = 0; i < 2; i++) {
        if (fx[i] >= 0) {
            for (t = 0; t < 600 && !BoardModelMotionEndCheck(fx[i]); t++) {
                HuPrcVSleep();
            }
        }
    }
    wwLeafOn = FALSE;
    omDelObjEx(boardObjMan, leafObj);
    for (i = 0; i < 2; i++) {
        BoardModelKill(wwLeafMdl[i]);
        wwLeafMdl[i] = -1;
        BoardModelKill(fruit[i]);
        if (fx[i] >= 0) {
            BoardModelKill(fx[i]);
        }
    }
    WwPlayerMot(player, WW_MOT_IDLE, TRUE);
    BoardPlayerRotYSet(player, 0.0f); /* MBVecForwardSet */
    if (pick < 0) {
        /* "Don't be so shy..." and he hands over the move fruit: it fades in above the player */
        WwSay(evil ? 0x908 : 0x903, face, -1, -1);
        gift = BoardModelCreate(WW_FILE(fruitFile[1]), NULL, 0);
        BoardPlayerPosGet(player, &pos);
        pos.x += 3.0f * WW_U;
        pos.y += 60.0f * WW_U;
        BoardModelPosSetV(gift, &pos);
        BoardModelScaleSet(gift, WW_MDL, WW_MDL, WW_MDL);
        BoardModelAlphaSet(gift, 0);
        WwSePlay(WW_SE_GIFT);
        for (alpha = 0; alpha < 256; alpha += 6) {
            BoardModelAlphaSet(gift, (u8)alpha);
            HuPrcVSleep();
        }
        BoardModelAlphaSet(gift, 255);
        WwVoicePlay(player, evil ? WW_VOICE_SAD : WW_VOICE_HAPPY);
        WwPlayerMot(player, evil ? WW_MOT_SAD : WW_MOT_HAPPY, FALSE);
        WwPlayerMotWait(player);
        WwSay(evil ? 0x909 : 0x904, -1, -1, -1);
        BoardModelKill(gift);
        pick = 0;
        kind[0] = 1;
    }
    else {
        WwVoicePlay(player, evil ? WW_VOICE_SAD : WW_VOICE_HAPPY);
        WwPlayerMot(player, evil ? WW_MOT_SAD : WW_MOT_HAPPY, FALSE);
        WwPlayerMotWait(player);
        WwSay(kind[pick] == 1 ? (evil ? 0x907 : 0x902) : (evil ? 0x906 : 0x901), -1, -1, -1);
    }
    /* the camera back (10 MP3 frames), he hops back to his space (20, y speed 6, gravity -0.6) */
    BoardPlayerPosGet(player, &pos);
    WwCamMove(&pos, 10);
    WwCamPlayer(player);
    WwPlayerFace(player, &home, 0);
    WwPlayerMot(player, WW_MOT_WALK, TRUE);
    WwPlayerMoveStart(&move, player, &home, 20, 6.0f, -0.6f);
    WwPlayerMoveWait(&move);
    BoardPlayerPosSetV(player, &home);
    WwPlayerMot(player, WW_MOT_IDLE, TRUE);
    WwPlayerFaceYaw(player, 0.0f, 5);
    BoardStatusShowSetAll(1);
    if (kind[pick] == 1) {
        /* GwSystem+0x44 = 1 (roll again), +0x50 = 1 (no items); Evil: +0x46 = 1 and rev |= 0x80 (backwards) */
        if (evil) {
            wwRevPending = TRUE;
        }
        Mp3AgainSet(player, TRUE);
    }
    else {
        WwCoins(player, evil ? -5 : 5);
        WW_SLEEP(0x1E - 6);
    }
}

/* MBHatenaFuncSet(func_8011A858) */
static s32 WwHappening(void)
{
    s32 player = GWSystem.player_curr;

    switch (GWPlayer[player].space_curr) {
        case MP4(0x3F):
        case MP4(0x49):
        case MP4(0x4A):
            WwWoodyExec(player, FALSE);
            break;

        case MP4(0x1F):
        case MP4(0x21):
        case MP4(0x22):
            WwWoodyExec(player, TRUE);
            break;

        case MP4(0x4F):
            WwArrowHappening(player, 0);
            break;

        case MP4(0x0C):
            WwArrowHappening(player, 1);
            break;

        case MP4(0x3B):
            WwArrowHappening(player, 2);
            break;
    }
    return 0;
}

/* ---- the walk ---- */
static s32 WwWalk(s32 player, s32 space, s32 back)
{
    if (wwRevOn && player == wwRevPlayer) {
        wwRevSpace = (u8)space;
        wwRevBack = (u8)back;
    }
    switch (space) {
        case MP4(61):
        case MP4(6):
            WwBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case MP4(113):
        case MP4(140):
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE); /* func_8010B1FC */
            }
            break;

        case MP4(141):
            Item3BooStealExec(player, FALSE); /* func_8010DA1C */
            break;

        case MP4(104):
        case MP4(115):
            WwHutExec(player, space);
            Mp3NavApply(space, back); /* the arrows may have turned */
            break;

        case MP4(0x70):
        case MP4(0x69):
        case MP4(0x88):
        case MP4(0x6B):
            WwGateExec(player, space);
            break;

        case MP4(0x6F):
            WwGateOpen(0);
            break;

        case MP4(0x6A):
            WwGateOpen(1);
            break;
    }
    return 0;
}

/* the walk starts (MP3 event activation 9): the gates shut; a backward walk starts toward the space he came from
   (10C230.c: nlink = blink, rev ^= 1) */
static BOOL WwMoveStart(s32 player)
{
    s32 back;

    WwGateShut();
    if (wwRevOn) {
        WwRevEnd(); /* a backward walk that ended without a landing event */
    }
    if (wwRevPending || Item3ReverseIs(player)) {
        if (wwRevPending) {
            wwRevOn = 2;
            wwRevPending = FALSE;
        }
        else {
            /* the Reverse Mushroom (item3use.c Item3ReverseMoveExec's words; MP3's own walk on this board) */
            Item3StatClear(player, ITEM3_STAT_REVERSE);
            BoardWinCreate(2, Item3MesGet(0x3A03), -1);
            BoardWinWait();
            BoardWinKill();
            HuPrcVSleep();
            wwRevOn = 1;
        }
        wwRevPlayer = player;
        back = Mp3NavBackGet(player);
        wwRevSpace = (u8)GWPlayer[player].space_curr;
        wwRevBack = (u8)back;
        WwNavRefresh();
        if (back > 0) {
            Mp3NavLinksSet(GWPlayer[player].space_curr, 1, &back);
        }
    }
    return FALSE;
}

static BOOL WwLand(s32 player, s32 space)
{
    if (wwRevOn && player == wwRevPlayer) {
        WwRevEnd();
    }
    switch (BoardSpaceTypeGet(0, space)) {
        case 3: /* Bowser space: MP3's own Bowser event (not in Bowser Mode, which has its own Bowser) */
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2;
            Mp3BowserExec(player);
            return TRUE;

        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3;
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

static BOOL WwItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        Mp3BowserExec(target);
        return TRUE;
    }
    return FALSE;
}

/* ---- create / destroy ---- */
static s16 wwStarHostMdl = -1;
static s32 wwStarHostMotTbl[] = { WW_FILE(30), -1 };

void WoodyCreate(void)
{
    wwRevOn = 0;
    wwRevPending = FALSE;
    wwRevPlayer = -1;
    wwCamOn = FALSE;
    wwDef.nav = wwNavTbl[WwArrowBits()];
    wwDef.walkFunc = WwWalk;
    wwDef.landFunc = WwLand;
    wwDef.starNextFunc = WwStarNext;
    wwDef.moveStartFunc = WwMoveStart;
    BoardSpaceInit(WW_FILE(0));
    Mp3BoardCreate(&wwDef);
    Mp3TurnHookSet(WwTurnStart);
    wwStarHostMdl = BoardModelCreate(WW_FILE(29), wwStarHostMotTbl, 0);
    BoardModelPosSet(wwStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(wwStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(WwHappening);
    BoardStarHostSet(wwStarHostMdl);
    BoardBooHouseHostSet(wwStarHostMdl);
    BoardLotteryHostSet(wwStarHostMdl);
    BoardShopHostSet(wwStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(375); /* Woody Woods' own MP3 sounds (Monty Mole, Woody, Bowser, Chance Time) */
    Item3BoardHookSet(WwItemHook);
    WwGateCreate();
    WwBankCoinCreate();
    WwArrowCreate();
    wwCamObj = omAddObjEx(boardObjMan, 32290, 0, 0, -1, WwCamObjFunc); /* before mp3board.c's view (32300) */
}

void WoodyDestroy(void)
{
    Mp3TurnHookSet(NULL);
    Item3BoardHookSet(NULL);
    if (wwCamObj) {
        omDelObjEx(boardObjMan, wwCamObj);
        wwCamObj = NULL;
    }
    WwArrowKill();
    WwGateKill();
    WwBankCoinKill();
    Mp3BoardKill();
    if (wwStarHostMdl != -1) {
        BoardModelKill(wwStarHostMdl);
        wwStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
