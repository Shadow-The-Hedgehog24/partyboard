/* Chilly Waters (Mario Party 3 board 1, ROM overlay 0x48, decomp src/overlays/ovl_48_ChillyWaters) in
 * Toad's Midway Madness' slot (Kyle 2026-12-16). The picture, camera, space icons and walking rules are
 * main.dol's (board/mp3board.c); this file is the board's own part: its paths, star order, Koopa Bank,
 * Item Shops, Boo, Skeleton Key gates. Data: data/w31.bin (tools/mp3/make_w31.py). */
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
#include "game/chrman.h"
#include "game/animdata.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/flag.h"
#include "game/board/ui.h"
#include "game/board/basic_space.h"
#include "game/memory.h"
#include "game/pad.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/hsfman.h"
#include "game/hsfformat.h"
#include "game/bowser_mode.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "string.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void ChillyCreate(void);
void ChillyDestroy(void);

#define CHILLY_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define CW_U MP3_BOARD_UNIT
#define CW_MDL (0.1f * CW_U) /* MBBackMdlScaleGet (the picture camera's scale 0.1), in MP4 units */

/* ---- MP3 text (dirs 0x01-0x03 the board's events, 0x12 the Koopa Bank), mp3-port/items/tools/mk_item3_mes.py ---- */
typedef struct {
    u16 id;
    const char *text;
} ChillyMes;

static const ChillyMes chillyMesTbl[] = {
#include "mp3board/cw_mes.inc"
};

static u32 ChillyMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(chillyMesTbl) / sizeof(chillyMesTbl[0])); i++) {
        if (chillyMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(chillyMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char chillyNumText[2][8];

static void ChillySay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, ChillyMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(chillyNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(chillyNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(chillyNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(chillyNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* ---- paths: MP3's chains and branch events (tools/mp3/gen_nav.py from the overlay's tables) ---- */
#include "mp3board/cw_nav.inc"

/* ---- star: MP3 MB1Ev_StarShuffle / MB1Ev_StarNextPos. Toad stands at the one active spot ---- */
/* board_data (the slot's 32 bytes, cleared for every new game): 0-3 back spaces (mp3board.c), 4-5 bank coins,
   6 star index, 7 flags, 8-15 the star order (MP3 star_spawn_indices) */
#define CHILLY_BANK_HI (GWSystem.board_data[4])
#define CHILLY_BANK_LO (GWSystem.board_data[5])
#define CHILLY_STAR_CUR (GWSystem.board_data[6])
#define CHILLY_FLAGS (GWSystem.board_data[7])
#define CHILLY_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define CHILLY_FLAG_SHUFFLED 0x01
#define CHILLY_FLAG_ROUND2 0x02 /* MP3 board flag 4: every spot had its star once */

static const u8 chillyStarInit[8] = { 1, 2, 3, 0, 4, 5, 6, 7 };   /* D_8011D280 */
static const u8 chillyStarEarliest[8] = { 0, 0, 0, 1, 1, 1, 1, 2 }; /* D_8011D290: the first place in the order a spot may take */

/* ---- Koopa Bank coins (MB1_BankCoinCreate / MB1_BankCoinHide): MP3 model 0x1E (w31 file 57) x5 at each bank
   space 0x72 / 0x70 (D_8011D3A0), offsets D_8011D3A4, tilt D_8011D3E0; one coin shows per 10 coins banked, up to 5 ---- */
#define CW_FILE_BANK_COIN 57
static const s16 cwBankMasu[2] = { 0x72, 0x70 };
static const float cwBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float cwBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 cwBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 ChillyBankGet(void);

static void ChillyBankCoinHide(void)
{
    s32 count = (ChillyBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (cwBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(cwBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void ChillyBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        cwBankCoinMdl[i] = BoardModelCreate(CHILLY_FILE(CW_FILE_BANK_COIN), NULL, 1);
        BoardSpacePosGet(0, MP4(cwBankMasu[i / 5]), &pos);
        BoardModelPosSet(cwBankCoinMdl[i], pos.x + cwBankCoinOfs[slot][0] * CW_U, pos.y + cwBankCoinOfs[slot][1] * CW_U,
            pos.z + cwBankCoinOfs[slot][2] * CW_U);
        BoardModelRotSet(cwBankCoinMdl[i], cwBankCoinRot[slot][0], 0.0f, cwBankCoinRot[slot][1]);
        BoardModelScaleSet(cwBankCoinMdl[i], CW_MDL, CW_MDL, CW_MDL);
    }
    ChillyBankCoinHide();
}

static void ChillyBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (cwBankCoinMdl[i] >= 0) {
            BoardModelKill(cwBankCoinMdl[i]);
            cwBankCoinMdl[i] = -1;
        }
    }
}

static s32 ChillyBankGet(void)
{
    return (CHILLY_BANK_HI << 8) | CHILLY_BANK_LO;
}

static void ChillyBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    CHILLY_BANK_HI = (u8)(coins >> 8);
    CHILLY_BANK_LO = (u8)coins;
    ChillyBankCoinHide();
}

static void ChillyStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = chillyStarInit[i];
        cons[i] = chillyStarEarliest[i];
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
        CHILLY_STAR_ORDER(i) = order[i];
    }
}

static s32 ChillyStarNext(s32 placed)
{
    s32 last;

    if (!(CHILLY_FLAGS & CHILLY_FLAG_SHUFFLED)) {
        ChillyStarShuffle(); /* MB1_SaveInit */
        CHILLY_STAR_CUR = 0;
        CHILLY_FLAGS |= CHILLY_FLAG_SHUFFLED;
        return CHILLY_STAR_ORDER(0);
    }
    if (placed) {
        if (++CHILLY_STAR_CUR >= 8) {
            last = CHILLY_STAR_ORDER(7);
            CHILLY_STAR_CUR = 0;
            CHILLY_FLAGS |= CHILLY_FLAG_ROUND2;
            ChillyStarShuffle();
            if (last == CHILLY_STAR_ORDER(0)) {
                CHILLY_STAR_ORDER(0) = CHILLY_STAR_ORDER(7);
                CHILLY_STAR_ORDER(7) = last;
            }
        }
    }
    return CHILLY_STAR_ORDER(CHILLY_STAR_CUR & 7);
}

/* ---- Koopa Bank (MB1Ev_BankMasu): passing pays 5 coins in, landing takes them all ---- */
static void ChillyBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = ChillyBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            ChillySay(0x1201, coins, bank + coins);
            ChillyBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            ChillySay(0x1202, bank, -1);
        }
        else {
            ChillySay(0x1200, bank + 5, -1);
            ChillyBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        ChillySay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        ChillyBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: happy */
        HuPrcSleep(30);
    }
    else {
        ChillySay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates (MB1Ev_KeyManMasu at 121 / 123 walking forward) ---- */
static BOOL ChillyHasKey(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void ChillyGateExec(s32 player, s32 space)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 gate = -1;
    s32 back = -1;
    s32 i;
    s32 next;

    for (i = 0; i < sp->link_cnt; i++) {
        if (sp->link[i] == MP4(109) || sp->link[i] == MP4(147)) {
            gate = sp->link[i];
        }
        else if (!(BoardSpaceFlagGet(0, sp->link[i]) & 0x06000000)) {
            back = sp->link[i];
        }
    }
    if (gate < 0 || back < 0) {
        return; /* walking away from the gate: nothing to open */
    }
    next = (ChillyHasKey(player) && Item3GateKeyAsk(player)) ? gate : back;
    Mp3NavLinksSet(space, 1, &next);
}


/* ---- Mario Party 3 timing and helpers. MP3 runs at 30 frames a second, MP4 at 60: one MP3 frame is two here,
   and MP3's per-frame moves are halved and done every frame. ---- */
#define CW_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2)
/* MP3 runtime units are its board-file units; MP4 units are 5 times that (MP3_BOARD_UNIT) */
/* MP3 sound effects: MP7X entry 300 in mpgcsnd.msm holds them keyed by the raw MP3 id (HuAudMp3BoardSndSet,
   tools mk_mp3snd.py); silent if this build's sound data lacks the bank */
#define CW_SE_ICE_SLIDE 0x187
#define CW_SE_ICE_SLIP 0x188
#define CW_SE_LAKE_RUMBLE 0x183
#define CW_SE_LAKE_CRACK 0x184
#define CW_SE_LAKE_RUN 0x286
static s32 ChillySePlay(s32 mp3Se)
{
    return Item3SePlay(mp3Se, -1);
}

/* func_8004ACE0: a character's call, MP3 id + MP3 character + 1 (MP3 order: ... Wario DK Waluigi Daisy) */
static s32 ChillyVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    return Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

/* MBPlayerVibrate(player, kind) */
static void ChillyVibrate(s32 player, s32 kind)
{
    static const s16 len[6] = { 0, 6, 12, 18, 24, 30 };

    omVibrate(GWPlayer[player].port, len[kind < 6 ? kind : 5], 4, 2);
}

/* MP3 func_800ED75C / func_800ED5E0 / MBPlayerPosMoveCreate: a straight move at speed (MP3 units per MP3 frame) */
static void ChillyPlayerMove(s32 player, Vec *to, float speed)
{
    Vec pos;
    float dx, dz, len;

    BoardPlayerPosGet(player, &pos);
    while (1) {
        dx = to->x - pos.x;
        dz = to->z - pos.z;
        len = sqrtf(dx * dx + dz * dz);
        if (len <= speed * CW_U * 0.5f) {
            break;
        }
        pos.x += dx / len * speed * CW_U * 0.5f;
        pos.z += dz / len * speed * CW_U * 0.5f;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    pos.x = to->x;
    pos.z = to->z;
    BoardPlayerPosSetV(player, &pos);
}

static s32 ChillyMasuOf(s32 player)
{
    return GWPlayer[player].space_curr;
}

/* MP4 motion files standing in for MP3's MOTION ids (MP3 0x0A slip down, 0x10 get up, 0x1A run) */
#define CW_MOT_SLIP 0x0A
#define CW_MOT_GETUP 0x09
#define CW_MOT_RUN 0x03

/* ---- slippery ice: MB1Ev_TuruturuMain (asm, read from ovl_48 31B9F0 MB1Ev_TuruturuMain.s). Passing (or
   starting the walk on) MP3 spaces 0x5A, 0x47, 0x3E the player skids back, then slides on to the hidden
   space after it (0x74, 0x75, 0x76) and walks on from there. 30 % of the time (10 % right after a slip) he
   slips instead: falls, goes back to the ice space and the walk ends there. ---- */
#define CHILLY_SLIP_BITS (GWSystem.board_data[16]) /* MP3 boardData.halfWordBytes[2]: slipped last time */
static const u8 chillyIce[3] = { 0x5A, 0x47, 0x3E };
static const u8 chillyIceSlide[3] = { 0x74, 0x75, 0x76 };
static const u8 chillyIceAside[3] = { 0x8A, 0x8B, 0x8C };

static s32 ChillyIceIndex(s32 space)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (space == MP4(chillyIce[i])) {
            return i;
        }
    }
    return -1;
}

static BOOL ChillyIceExec(s32 player, s32 ice)
{
    BoardSpace *slide = BoardSpaceGet(0, MP4(chillyIceSlide[ice]));
    BoardSpace *home = BoardSpaceGet(0, MP4(chillyIce[ice]));
    BoardSpace *aside = BoardSpaceGet(0, MP4(chillyIceAside[ice]));
    s32 bit = 1 << player;
    BOOL slip;
    Vec pos, to;
    float ang, speed;
    s32 i, k, se = -1;
    s32 slipMot, upMot;

    slip = !(BoardRandMod(100) < ((CHILLY_SLIP_BITS & bit) ? 90 : 70)); /* MBRandCheck100 */
    if (slip) {
        CHILLY_SLIP_BITS |= bit;
    }
    else {
        CHILLY_SLIP_BITS &= ~bit;
    }
    slipMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, CW_MOT_SLIP));
    upMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, CW_MOT_GETUP));
    BoardPlayerPosGet(player, &pos);
    ang = atan2d(slide->pos.x - pos.x, slide->pos.z - pos.z);
    BoardPlayerRotYSet(player, ang);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    for (k = 0; k < 6; k++) { /* 3 MP3 frames, 2 a frame, away from the slide */
        pos.x -= sind(ang) * CW_U;
        pos.z -= cosd(ang) * CW_U;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    CW_SLEEP(2);
    Mp3ViewZoomMotWait(1.6f);
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 4; i++) { /* the others on the ice make room */
        if (i != player && (ChillyMasuOf(i) == MP4(0x47) || ChillyMasuOf(i) == MP4(0x5A))) {
            BoardPlayerPosGet(i, &to);
            to.x += ((ChillyMasuOf(i) == MP4(0x47)) ? 10.0f : 5.0f) * CW_U;
            to.z -= 5.0f * CW_U;
            BoardPlayerPosLerpStart(i, NULL, &to, 4);
        }
    }
    ChillyVibrate(player, 1);
    for (k = 0, speed = 4.0f; k < 60; k++) { /* 30 MP3 frames: 4 a frame, slowing by 0.25 */
        BoardPlayerPosGet(player, &pos);
        pos.x += sind(ang) * speed * CW_U * 0.5f;
        pos.z += cosd(ang) * speed * CW_U * 0.5f;
        BoardPlayerPosSetV(player, &pos);
        if (k & 1) {
            if (speed > 0.0f) {
                speed -= 0.25f;
            }
            else if (se < 0) {
                se = ChillySePlay(CW_SE_ICE_SLIDE) + 1000;
            }
        }
        HuPrcVSleep();
    }
    if (se >= 1000 && se - 1000 >= 0) {
        HuAudFXStop(se - 1000);
    }
    if (!slip) {
        Mp3ViewZoomMotWait(1.3f);
        /* the player stands on the hidden slide space now, coming from the ice space */
        GWPlayer[player].space_curr = MP4(chillyIceSlide[ice]);
        Mp3NavBackSet(player, MP4(chillyIce[ice]));
        Mp3NavApply(GWPlayer[player].space_curr, MP4(chillyIce[ice]));
    }
    else {
        ChillyVibrate(player, 3);
        ChillySePlay(CW_SE_ICE_SLIP);
        BoardPlayerMotionShiftSet(player, slipMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        BoardPlayerMotionEndWait(player);
        BoardPlayerMotionShiftSet(player, upMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        to = home->pos;
        for (i = 0; i < 4; i++) { /* whoever stands on the ice space goes aside */
            if (i != player && ChillyMasuOf(i) == ChillyMasuOf(player)) {
                BoardPlayerPosLerpStart(i, NULL, &aside->pos, 30);
                break;
            }
        }
        ChillyPlayerMove(player, &to, 2.0f);
        ChillySay(0x300, -1, -1);
        BoardPlayerMotionShiftSet(player, upMot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        BoardPlayerMotionEndWait(player);
        BoardPlayerIdleSet(player);
        CW_SLEEP(5);
    }
    BoardPlayerMotionKill(player, slipMot);
    BoardPlayerMotionKill(player, upMot);
    return slip;
}

/* the walk starts on an ice space (MP3 func_80118AE8, event 9): TRUE = slipped, no walk */
static void ChillyGateShut(void);

static BOOL ChillyMoveStart(s32 player)
{
    s32 ice = ChillyIceIndex(GWPlayer[player].space_curr);

    ChillyGateShut();
    if (ice < 0 || Item3ReverseIs(player)) {
        return FALSE;
    }
    return ChillyIceExec(player, ice);
}

/* ---- the frozen lake: MB1Ev_Lake / func_8011BF3C. Landing on a lake space while another player stands on
   the lake cracks the ice: both run to the shore (MP3 space 0x78) and the spaces stay hidden until the next
   turn. Else "The ice looks like it might crack...". ---- */
static const u8 chillyLake[] = { 0x5A, 0x59, 0x57, 0x47, 0x46, 0x54, 0x55, 0x56, 0x3E, 0x3D, 0x3A, 0x3B, 0x3C }; /* D_8011E6EC */
static const u8 chillyLakeLand[] = { 87, 70, 61, 86, 90, 71, 62 }; /* MB1Ev_Lake's spaces (event 5, after the landing) */
static const s16 chillyIceChunk[4][2] = { { 0x5A, 0x11 }, { 0x47, 0x14 }, { 0x46, 0x23 }, { 0x57, 0x26 } }; /* D_8011E6CC */

static BOOL ChillyLakeIs(s32 space)
{
    s32 i;

    for (i = 0; i < (s32)sizeof(chillyLakeLand); i++) {
        if (space == MP4(chillyLakeLand[i])) {
            return TRUE;
        }
    }
    return FALSE;
}

/* the crack lines (w31 file 35): revealed in a growing circle round (66, 44) like func_80105A64 */
typedef struct {
    u8 *src;
    u8 *dst;
    s32 w, h;
    float x, y;
    BOOL done;
} ChillyCrack;
static ChillyCrack chillyCrack;
static void *chillyCrackData;
static void *chillyCrackBuf;

static void ChillyCrackProc(void)
{
    static const u8 growth[8] = { 2, 2, 16, 6, 8, 6, 20, 4 };
    ChillyCrack *c = &chillyCrack;
    GXColor color = { 0x20, 0xA0, 0x90, 0xFF };
    s32 radius = 0, frame = 0, x, y, dx, dy, o;

    Mp3OverlaySet(c->dst, c->w, c->h, c->x, c->y, color);
    while (radius < c->w - 66) {
        for (y = 0; y < c->h; y++) {
            dy = (y - 44) * (y - 44);
            for (x = 0; x < c->w; x += 2) {
                dx = x - 66;
                if (dx * dx + dy < radius * radius) {
                    o = ((y >> 3) * (c->w >> 3) + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1);
                    c->dst[o] = c->src[o];
                }
            }
        }
        DCFlushRange(c->dst, c->w * c->h / 2);
        GXInvalidateTexAll();
        radius += growth[frame & 7];
        frame++;
        CW_SLEEP(2);
    }
    c->done = TRUE;
    while (1) {
        HuPrcVSleep();
    }
}

static HUPROCESS *ChillyCrackCreate(void)
{
    ChillyCrack *c = &chillyCrack;
    u8 *data = HuDataSelHeapReadNum(CHILLY_FILE(35), HU_MEMNUM_OVL, HEAP_MODEL);
    Vec center = { 0.0f, 0.0f, -12.0f * CW_U };
    float px, py;

    if (data == NULL) {
        return NULL;
    }
    c->w = PpcLoadBe16(data);
    c->h = PpcLoadBe16(data + 2);
    c->src = data + 32;
    chillyCrackBuf = c->dst = HuMemDirectMallocNum(HEAP_MODEL, c->w * c->h / 2 + 32, HU_MEMNUM_OVL);
    if (c->dst == NULL) {
        HuDataClose(data);
        return NULL;
    }
    c->dst = (u8 *)(((uintptr_t)c->dst + 31U) & ~(uintptr_t)31U);
    memset(c->dst, 0, c->w * c->h / 2);
    Mp3ViewPicturePosGet(&center, &px, &py); /* MBCamera3Dto2D at zoom 1: the sprite's origin (184, 101) */
    c->x = px - *(s16 *)(data + 4);
    c->y = py - *(s16 *)(data + 6);
    c->done = FALSE;
    chillyCrackData = data;
    return HuPrcChildCreate(ChillyCrackProc, 0x2003, 0x2000, 0, boardMainProc);
}

/* func_80105DB8 */
static void ChillyCrackKill(HUPROCESS *proc)
{
    Mp3OverlaySet(NULL, 0, 0, 0.0f, 0.0f, (GXColor) { 0, 0, 0, 0 });
    if (proc) {
        HuPrcKill(proc);
    }
    if (chillyCrackBuf) {
        HuMemDirectFree(chillyCrackBuf);
        chillyCrackBuf = NULL;
    }
    if (chillyCrackData) {
        HuDataClose(chillyCrackData);
        chillyCrackData = NULL;
    }
}

static void ChillyPlayerLerp(s32 player, Vec *to, s16 time)
{
    Vec from;

    BoardPlayerPosGet(player, &from);
    BoardPlayerPosLerpStart(player, &from, to, time);
}

/* func_8011BBA4: an ice chunk (w31 file 34) grows out of the lake: scale 0.1 + 0.03 a frame for 30 frames */
static void ChillyIceChunkProc(void)
{
    s32 idx = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s16 mdl;
    float scale;
    s32 i;

    CW_SLEEP(chillyIceChunk[idx][1]);
    mdl = BoardModelCreate(CHILLY_FILE(34), NULL, 0);
    BoardModelPosSetV(mdl, &BoardSpaceGet(0, MP4(chillyIceChunk[idx][0]))->pos);
    for (i = 0, scale = 0.1f; i < 60; i++) { /* (its MP3 motion: the chunk grows; model scale 0.1 x 5) */
        if (!(i & 1)) {
            scale += 0.03f;
        }
        BoardModelScaleSet(mdl, scale * 0.5f, scale * 0.5f, scale * 0.5f);
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    HuPrcEnd();
}

/* func_8011BD48: how long a player waits before running, by where he stands */
static s32 ChillyLakeRunDelay(s32 space)
{
    switch (space - 1) {
        case 0x3A: case 0x3B: case 0x3C: case 0x54: case 0x55: case 0x56:
            return 0x14;
        case 0x3D: case 0x3E:
            return 0x28;
    }
    return 1;
}

static s32 chillyLakePair[2];

/* func_8011BD8C: a player jumps with fright and runs to the shore (MP3 0x78), left or right of the other */
static void ChillyLakeRunProc(void)
{
    s32 who = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 player = chillyLakePair[who];
    s32 other = chillyLakePair[who ^ 1];
    Vec pos, opos, dest;
    s32 runMot;
    s32 k;

    CW_SLEEP(ChillyLakeRunDelay(GWPlayer[player].space_curr));
    CW_SLEEP(8);
    BoardPlayerPosGet(player, &pos);
    for (k = 0; k < 20; k++) { /* func_800EE688(obj, 5, -1): a hop, 5 up and gravity 1 a frame */
        float t = k * 0.5f;
        Vec p = pos;
        p.y = pos.y + (5.0f * t - 0.5f * t * t) * CW_U;
        if (p.y < pos.y) {
            p.y = pos.y;
        }
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &pos);
    runMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, CW_MOT_RUN));
    BoardPlayerMotionShiftSet(player, runMot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosGet(other, &opos);
    dest = BoardSpaceGet(0, MP4(0x78))->pos;
    dest.x += ((pos.x < opos.x) ? -7.0f : 7.0f) * CW_U; /* D_8011E6AC */
    dest.z += ((pos.x < opos.x) ? -7.0f : 7.0f) * CW_U;
    BoardPlayerRotYSet(player, atan2d(dest.x - pos.x, dest.z - pos.z));
    ChillySePlay(CW_SE_LAKE_RUN);
    ChillyPlayerMove(player, &dest, 2.0f);
    BoardPlayerMotionKill(player, runMot);
    BoardPlayerIdleSet(player);
    HuPrcEnd();
}

static void ChillyLakeCrackExec(s32 player, s32 other)
{
    HUPROCESS *crack, *run[2];
    Vec shore;
    s32 i;

    BoardStatusShowSetAll(0);
    Mp3SpaceDispSet(FALSE);
    Mp3ViewZoomMotWait(1.0f);
    BoardCameraTargetSpaceSet(MP4(0x7D));
    BoardCameraMotionWait();
    CW_SLEEP(0xF);
    ChillyVibrate(player, 4);
    ChillyVibrate(other, 4);
    ChillySePlay(CW_SE_LAKE_RUMBLE);
    BoardCameraQuakeSet(60, 3.0f); /* 30 MP3 frames, 3 deep */
    CW_SLEEP(30);
    ChillyVibrate(player, 2);
    ChillyVibrate(other, 2);
    ChillySePlay(CW_SE_LAKE_CRACK);
    crack = ChillyCrackCreate();
    for (i = 0; i < 4; i++) {
        HUPROCESS *p = HuPrcChildCreate(ChillyIceChunkProc, 0x2003, 0x2000, 0, boardMainProc);
        p->user_data = (void *)(intptr_t)(i);
    }
    chillyLakePair[0] = player;
    chillyLakePair[1] = other;
    for (i = 0; i < 2; i++) {
        run[i] = HuPrcChildCreate(ChillyLakeRunProc, 0x2003, 0x2000, 0, HuPrcCurrentGet());
        run[i]->user_data = (void *)(intptr_t)(i);
    }
    CW_SLEEP(0x32 + 0xA);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    HuPrcChildWatch();
    /* both stand on the shore space now (MP3 link 0x10 index 0), walking on to MP3 65 */
    shore = BoardSpaceGet(0, MP4(0x78))->pos;
    for (i = 0; i < 2; i++) {
        s32 p = chillyLakePair[i];
        Vec pos = shore;

        GWPlayer[p].space_curr = MP4(0x78);
        Mp3NavBackSet(p, MP4(65));
        pos.x += (i == 0) ? -40.0f : 40.0f; /* MBPlayerPosFixSet: two on one space stand apart */
        BoardPlayerPosSetV(p, &pos);
        BoardPlayerRotYSet(p, 0.0f);
        BoardPlayerIdleSet(p);
    }
    Mp3NavApply(MP4(0x78), MP4(65));
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    Mp3ViewZoomCurSet(1.3f);
    BoardStatusShowSetAll(1);
    ChillyCrackKill(crack);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    CW_SLEEP(0xA);
    ChillySay(0x101, -1, -1);
    CW_SLEEP(0x14);
}

/* MB1Ev_Lake */
static void ChillyLakeExec(s32 player)
{
    s32 i, k;

    for (k = 0; k < (s32)sizeof(chillyLake); k++) {
        for (i = 0; i < 4; i++) {
            if (i != player && GWPlayer[i].space_curr == MP4(chillyLake[k])) {
                ChillyLakeCrackExec(player, i);
                return;
            }
        }
    }
    ChillySay(0x100, -1, -1);
}

/* ---- the Snowman: MB1Ev_SnowmanObjMain, MB1Ev_Snowman (C) and MB1Ev_SnowmanStart, MB1Ev_SnowmanRoll,
   MB1Ev_ActionTimeSpr (asm, ovl_48 31B9F0). Passing MP3 space 0x8F the player may pay the Snowman 5 coins: he
   rolls a snowball down one of two routes (two legs each). Every player on a leg gets an Action Time: A at the
   right moment jumps the ball, too early or too late and the ball carries him to the end of the leg, then he
   walks back to its start. The Happening space runs the roll for free. ---- */
#define CW_BALL_R (163.5f * CW_MDL) /* the snowball model's root lift = its radius */
#define CW_SE_SNOW_ROLL 0x185
#define CW_SE_SNOW_BOUNCE 0x186
#define CW_SE_SNOW_LIFT 0x189
#define CW_SE_SNOW_RUN 0x286
#define CW_FILE_FACE_SLEEP 36
#define CW_FILE_FACE_AWAKE 37
#define CW_FILE_BALL 38
#define CW_FILE_RING 39
#define CW_FILE_AT_LOGO 40 /* then READY, A, GOOD, MISS (states 1-4), player frame */
#define CW_FILE_AT_FRAME 45
#define CW_SNOW_MASU 0x8F  /* MB1Ev_Snowman's space */
#define CW_SNOW_FACE 0x81  /* the face sits here (+1, -20) */
#define CW_SNOW_BALL 0x83  /* the snowball rests here (-10) */
#define CW_SNOW_LOOK 0x80

static const s16 cwSnowPath0[] = { 0x86, 0x11, 0x12, 0x13, 0x8D, 0x14, 0x15, 0x17, 0x18, 0x19, 0x8F, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x90, -1 };
static const s16 cwSnowPath1[] = { 0x1F, 0x20, 0x22, 0x91, 0x23, 0x24, 0x25, 0x92, 0x26, -1 };
static const s16 cwSnowPath2[] = { 0x7F, 0x90, 0x1E, 0x1D, 0x1C, 0x1B, 0x1A, 0x8F, 0x19, 0x18, 0x17, 0x15, 0x14, 0x8D, 0x13, 0x12, 0x11, -1 };
static const s16 cwSnowPath3[] = { 0x10, 0x0F, 0x0E, 0x0D, 0x0C, 0x0A, 0x09, 0x08, -1 };
static const s16 *const cwSnowPath[4] = { cwSnowPath0, cwSnowPath1, cwSnowPath2, cwSnowPath3 }; /* D_8011E63C */
static const s16 cwSnowStart[4] = { 0x1F, 0x27, 0x10, 0x2D }; /* D_8011E64C: where a carried player is put back */
static const s16 cwSnowEnd[4] = { 0x7F, 0x26, 0x7E, 0x08 };   /* D_8011E654: where the ball rolls to */
static const s16 cwSnowCam[4] = { 0x12, 0x1F, 0x90, 0x10 };   /* D_8011E65C */
static const s16 cwSnowSide[2] = { 0x20, 0x0F };              /* players here step aside (z + 15) */
static const s16 cwSnowBack[4] = { 0x90, 0x26, 0x0F, 0x82 };  /* the MP3 previous space after the put back */
static const s16 cwSnowNext[4] = { 0x20, 0x28, 0x11, 0x2E };  /* and the next one (backwards when reversed) */
static const float cwSnowOfs2[2][2] = { { -7.0f, 0.0f }, { 7.0f, 0.0f } };                                   /* D_8011E664 */
static const float cwSnowOfs3[3][2] = { { -7.0f, 4.0f }, { 7.0f, 4.0f }, { 0.0f, -8.0f } };                  /* D_8011E674 */
static const float cwSnowOfs4[4][2] = { { -7.0f, 4.0f }, { 7.0f, 4.0f }, { -7.0f, -8.0f }, { 7.0f, -8.0f } }; /* D_8011E68C */

/* MBComTreeExec nodes {type << 24, data, odds}: odds = 4 x 7-bit percent by difficulty, bit 28 = the answer */
static const u32 cwSnowComJump0[] = { 0x02000000, 0xE1, 0x0B542332, 0x00000000, 0, 0x00A50F32 }; /* D_8011E538 */
static const u32 cwSnowComJump1[] = { 0x02000000, 0xC1, 0x0B542332, 0x00000000, 0, 0x00A50F32 }; /* D_8011E550 */
static const u32 cwSnowComJump2[] = { 0x02000000, 0x0E, 0x0B542332, 0x00000000, 0, 0x00A50F32 }; /* D_8011E568 */
static const u32 cwSnowComKey[] = { 0x08000000, 0x01, 0x0B541E32, 0x00000000, 0, 0x00A50F32 };   /* D_8011E580 */
static const u32 cwSnowComJump3[] = { 0x02000000, 0x02, 0x0B542332, 0x02000000, 0x04, 0xFFFFFFFF,
                                      0x00000000, 0, 0x00A50F32 };                           /* D_8011E598 */
static const u32 *const cwSnowComJump[4] = { cwSnowComJump0, cwSnowComJump1, cwSnowComJump2, cwSnowComJump3 };
static const u32 cwSnowComYes[] = { 0x02000000, 0x43, 0x0A119E32, 0x0C000000, 0x19, 0x00000F32,
                                    0x02000000, 0xA8, 0x0C96A332, 0x00000000, 0, 0x00A28F32 }; /* D_8011E508 */

static s16 cwFaceMdl = -1;      /* D_8011D314: asleep */
static s16 cwFaceAwakeMdl = -1; /* D_8011D318 */
static s16 cwBallIdleMdl = -1;  /* D_8011FAE8: the snowball resting by the Snowman */
static s16 cwBallMdl = -1;      /* D_8011FAE4: the rolling one */
static s32 cwBallLift;          /* D_8011D30C */
static HUPROCESS *cwSnowIdleProc;
static HUPROCESS *cwBallProc;
static float cwBallSpeed;          /* D_8011FADC, MP3 units a MP3 frame */
static float cwBallSpeedCur;       /* D_8011FAE0 */
static float cwSpeedLast = -1.0f;  /* D_8011D310 */
static volatile s32 cwSnowState[4]; /* D_8011FAF8: 0 off, 1 READY, 2 A, 3 GOOD, 4 MISS; [0] = -1 ends */
static volatile s32 cwActionDone;   /* MB1Ev_ActionTimeSpr's done flag (process + 0x8C) */
static Vec cwBallPos, cwBallLast, cwCamPos;
static float cwBallH, cwBallVy, cwBallG, cwBallRoll, cwBallYaw; /* Object velocity x/y/z: height, speed, gravity */
static s32 cwCamOn;
static s32 cwRollLive;

static Vec ChillyMasuPos(s32 mp3)
{
    return BoardSpaceGet(0, MP4(mp3))->pos;
}

/* MBComTreeExec: the turn player's difficulty and items decide, as in MP3 */
static s32 ChillyComTree(const u32 *node)
{
    s32 turn = GWSystem.player_curr;
    s32 star = (CHILLY_FLAGS & CHILLY_FLAG_SHUFFLED) ? CHILLY_STAR_ORDER(CHILLY_STAR_CUR & 7) : -1;
    s32 pct, take;

    for (;; node += 3) {
        switch (node[0] >> 24) {
            case 0:
                take = TRUE;
                break;
            case 2: /* the star is at one of these spots */
                take = star >= 0 && (node[1] & (1 << star));
                break;
            case 8: /* the turn player has this MP3 item */
                take = (node[1] == ITEM3_SKELETON_KEY) && ChillyHasKey(turn);
                break;
            case 12: /* fewer coins than this */
                take = BoardPlayerCoinsGet(turn) < (s32)node[1];
                break;
            default:
                take = FALSE;
                break;
        }
        if (!take) {
            continue;
        }
        if (node[2] == 0xFFFFFFFF) { /* the next node is a subtree */
            node = cwSnowComKey - 3;
            continue;
        }
        pct = (node[2] >> (7 * GWPlayer[turn].diff)) & 0x7F;
        if (BoardRandMod(99) < pct) {
            return (node[2] >> 28) & 1;
        }
        return ((node[2] >> 28) ^ 1) & 1;
    }
}

/* MB1Ev_SnowmanPathGet: who stands on a leg (READY for each of them) */
static s32 ChillySnowPathGet(s32 path)
{
    const s16 *list = cwSnowPath[path];
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        cwSnowState[i] = 0;
    }
    do {
        for (i = 0; i < 4; i++) {
            if (GWPlayer[i].space_curr == MP4(*list)) {
                cwSnowState[i] = 1;
                count++;
            }
        }
        list++;
    } while (*list != -1);
    return count;
}

/* func_80119A60: the ball's speed, a different one each leg (3 = the fastest) */
static void ChillySnowSpeedSet(s32 idx)
{
    static const float speed[4] = { 2.0f, 2.3f, 2.5f, 2.7f };

    if (idx == -1) {
        do {
            idx = BoardRandMod(4);
        } while (cwSpeedLast == (float)idx);
        cwSpeedLast = (float)idx;
    }
    cwBallSpeed = speed[idx < 4 ? idx : 3];
}

/* func_80118D6C / func_80118E2C: the Snowman wakes up / falls asleep */
static void ChillySnowFaceSet(s32 awake)
{
    Vec pos = ChillyMasuPos(CW_SNOW_FACE);
    s16 *want = awake ? &cwFaceAwakeMdl : &cwFaceMdl;
    s16 *other = awake ? &cwFaceMdl : &cwFaceAwakeMdl;

    if (*want != -1) {
        return;
    }
    *want = BoardModelCreate(CHILLY_FILE(awake ? CW_FILE_FACE_AWAKE : CW_FILE_FACE_SLEEP), NULL, 0);
    BoardModelPosSet(*want, pos.x + 1.0f * CW_U, pos.y, pos.z - 20.0f * CW_U);
    BoardModelScaleSet(*want, 1.2f * CW_MDL, CW_MDL, 1.2f * CW_MDL);
    BoardModelVisibilitySet(*want, 1);
    if (*other != -1) {
        BoardModelKill(*other);
        *other = -1;
    }
}

/* MB1Ev_SnowmanObjMain: the snowball by the Snowman; it wobbles and flies off when he takes it */
static void ChillySnowIdleProc(void)
{
    Vec home = ChillyMasuPos(CW_SNOW_BALL);
    Vec pos;
    float ang;

    home.x -= 10.0f * CW_U;
    home.y += CW_BALL_R;
    while (1) {
        pos = home;
        BoardModelPosSetV(cwBallIdleMdl, &pos);
        BoardModelRotSet(cwBallIdleMdl, 354.0f, 0.0f, 0.0f);
        BoardModelVisibilitySet(cwBallIdleMdl, 1);
        while (!cwBallLift) {
            HuPrcVSleep();
        }
        for (ang = 0.0f; ang < 720.0f; ang += 20.0f) { /* 40 degrees a MP3 frame */
            pos.z = home.z + 2.0f * CW_U * sind(ang);
            BoardModelPosSetV(cwBallIdleMdl, &pos);
            HuPrcVSleep();
        }
        pos.z = home.z;
        ChillySePlay(CW_SE_SNOW_LIFT);
        while (cwBallLift) {
            pos.y += 10.0f * CW_U * 0.5f;
            BoardModelPosSetV(cwBallIdleMdl, &pos);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(cwBallIdleMdl, 0);
    }
}

/* the rolling ball's object: MP3's hop (func_800EE688: height += speed, speed += gravity, a MP3 frame), the
   roll (its own motion in MP3: turned by how far it went), and the camera's focus point (MBCameraFocusVecSet) */
static void ChillyBallProc(void)
{
    Vec d;
    float dist;

    while (1) {
        if (cwBallMdl != -1) {
            if (cwBallG != 0.0f) {
                cwBallVy += cwBallG * 0.5f;
                cwBallH += cwBallVy * 0.5f;
                if (cwBallH < 0.0f) {
                    cwBallH = cwBallVy = cwBallG = 0.0f;
                }
            }
            VECSubtract(&cwBallPos, &cwBallLast, &d);
            d.y = 0.0f;
            dist = VECMag(&d);
            if (dist > 0.001f) {
                cwBallRoll += dist / CW_BALL_R * (180.0f / M_PI);
                cwBallLast = cwBallPos;
            }
            BoardModelPosSet(cwBallMdl, cwBallPos.x, cwBallPos.y + CW_BALL_R + cwBallH * CW_U, cwBallPos.z);
            BoardModelRotSet(cwBallMdl, cwBallRoll, cwBallYaw, 0.0f);
        }
        if (cwCamOn) {
            BoardCameraTargetSet(cwCamPos.x, cwCamPos.y, cwCamPos.z);
        }
        HuPrcVSleep();
    }
}

static void ChillyBallHop(float speed, float gravity)
{
    cwBallVy = speed;
    cwBallG = gravity;
    if (cwBallH <= 0.0f) {
        cwBallH = 0.001f;
    }
}

static void ChillyBallHopWait(void)
{
    while (cwBallG != 0.0f) {
        HuPrcVSleep();
    }
}

static void ChillyBallFace(s32 mp3)
{
    Vec to = ChillyMasuPos(mp3);

    cwBallYaw = atan2d(to.x - cwBallPos.x, to.z - cwBallPos.z);
}

/* func_8011A838 / func_8011A794: the snow ring (MP3 0x330008) where the ball lands; its MP3 motion (spread
   and fade) is played here by scale and alpha over 20 MP3 frames */
static void ChillyRingProc(void)
{
    s16 mdl = BoardModelCreate(CHILLY_FILE(CW_FILE_RING), NULL, 0);
    s32 i;
    float t;

    BoardModelPosSet(mdl, cwBallPos.x, cwBallPos.y + 1.0f, cwBallPos.z);
    for (i = 0; i < 40; i++) {
        t = i / 40.0f;
        BoardModelScaleSet(mdl, (0.4f + 0.6f * t) * 5.0f * CW_MDL, 5.0f * CW_MDL, (0.4f + 0.6f * t) * 5.0f * CW_MDL);
        BoardModelAlphaSet(mdl, (u8)(255.0f * (1.0f - t)));
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    HuPrcEnd();
}

static void ChillyRingCreate(void)
{
    HuPrcChildCreate(ChillyRingProc, 0x2004, 0x2000, 0, boardMainProc);
}

/* func_80119C54 / func_80119B3C: a point moves to dest, speeding up by 0.05 a MP3 frame to the ball's speed;
   the speed it has is the ball's (D_8011FAE0) */
typedef struct {
    Vec dest;
    Vec *out;
    float speed;
} ChillySnowMove;
static ChillySnowMove cwSnowMove[2];

static void ChillySnowMoveProc(void)
{
    ChillySnowMove *m = HuPrcCurrentGet()->user_data;
    float speed = m->speed;
    Vec d;
    float len;

    while (1) {
        VECSubtract(&m->dest, m->out, &d);
        len = VECMag(&d);
        if (speed * CW_U * 0.5f > len) {
            break;
        }
        VECScale(&d, &d, speed * CW_U * 0.5f / len);
        VECAdd(m->out, &d, m->out);
        if (speed < cwBallSpeed) {
            speed += 0.025f;
        }
        if (cwBallSpeed < speed) {
            speed = cwBallSpeed;
        }
        cwBallSpeedCur = speed;
        HuPrcVSleep();
    }
    *m->out = m->dest;
    HuPrcEnd();
}

static HUPROCESS *ChillySnowMoveCreate(s32 slot, Vec *out, s32 destMp3, float speed, HUPROCESS *parent)
{
    HUPROCESS *proc;

    cwSnowMove[slot].dest = ChillyMasuPos(destMp3);
    cwSnowMove[slot].out = out;
    cwSnowMove[slot].speed = speed;
    proc = HuPrcChildCreate(ChillySnowMoveProc, 0x2003, 0x2000, 0, parent);
    proc->user_data = &cwSnowMove[slot];
    return proc;
}

/* a player's straight move at speed (func_800ED5E0 / func_80119C54 with a player) */
static void ChillySnowPlayerMove(s32 player, Vec *dest, float speed, BOOL accel)
{
    Vec pos, d;
    float len;

    BoardPlayerPosGet(player, &pos);
    while (1) {
        VECSubtract(dest, &pos, &d);
        d.y = 0.0f;
        len = VECMag(&d);
        if (speed * CW_U * 0.5f > len) {
            break;
        }
        BoardPlayerRotYSet(player, atan2d(d.x, d.z));
        VECScale(&d, &d, speed * CW_U * 0.5f / len);
        VECAdd(&pos, &d, &pos);
        BoardPlayerPosSetV(player, &pos);
        if (accel) {
            if (speed < cwBallSpeed) {
                speed += 0.025f;
            }
            if (cwBallSpeed < speed) {
                speed = cwBallSpeed;
            }
        }
        HuPrcVSleep();
    }
    pos.x = dest->x;
    pos.z = dest->z;
    BoardPlayerPosSetV(player, &pos);
}

static void ChillySnowOfsGet(s32 count, s32 idx, float *dx, float *dz)
{
    *dx = *dz = 0.0f;
    if (idx < 0 || idx >= count) {
        return;
    }
    switch (count) {
        case 2:
            *dx = cwSnowOfs2[idx][0];
            *dz = cwSnowOfs2[idx][1];
            break;
        case 3:
            *dx = cwSnowOfs3[idx][0];
            *dz = cwSnowOfs3[idx][1];
            break;
        case 4:
            *dx = cwSnowOfs4[idx][0];
            *dz = cwSnowOfs4[idx][1];
            break;
    }
}

/* MB1Ev_SnowmanRoll: one player on the leg. args: player, order on the leg, leg, how many were counted */
typedef struct {
    s32 player;
    s32 order;
    s32 path;
    s32 total;
} ChillySnowRoll;
static ChillySnowRoll cwSnowRoll[8];

static void ChillySnowRollProc(void)
{
    ChillySnowRoll *a = HuPrcCurrentGet()->user_data;
    s32 player = a->player;
    s32 path = a->path;
    float step = (path & 1) ? 15.0f : 20.0f;
    s32 pressed = 0; /* s0: 0 not yet, 1 jumps when the ball comes, 2 pressed too soon */
    s32 runMot;
    Vec pos, ball, p0, p1, dest, d;
    const s16 *list;
    float dist, g, h, v, back;
    s32 frames, n, idx;
    float dx, dz;

    runMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, CW_MOT_RUN));
    while (1) {
        BoardPlayerPosGet(player, &pos);
        p0 = pos;
        p1 = cwBallPos;
        if (path & 1) {
            p0.x = p1.x = 0.0f;
        }
        else {
            p0.z = p1.z = 0.0f;
        }
        VECSubtract(&p0, &p1, &d);
        dist = VECMag(&d) / CW_U;
        if (dist < cwBallSpeed * 2.0f + 100.0f + a->order * step && pressed == 0) {
            cwSnowState[player] = 2;
        }
        if (!GWPlayer[player].com && (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A)) {
            if (pressed == 0 && dist < 100.0f + a->order * step) {
                pressed = 1;
            }
            else if (pressed != 2) {
                cwSnowState[player] = 4;
                BoardPlayerMotionStart(player, 4, 0); /* MP3 motion 4: the jump, too soon */
                pressed = 2;
            }
        }
        if (dist < a->order * step + 31.0f) {
            break;
        }
        BoardPlayerRotYSet(player, atan2d(cwBallPos.x - pos.x, cwBallPos.z - pos.z));
        HuPrcVSleep();
    }
    if (GWPlayer[player].com && ChillyComTree(cwSnowComJump[path])) {
        pressed = 1;
    }
    if (pressed == 1) {
        /* GOOD: a jump long enough for the ball to roll under */
        cwSnowState[player] = 3;
        BoardPlayerMotionStart(player, 4, 0);
        ChillyVoicePlay(player, 0x274);
        ChillyVoicePlay(player, 0x3A);
        frames = (s32)((dist + ((cwBallSpeedCur < cwBallSpeed) ? 50.0f : 40.0f)) / cwBallSpeed);
        g = -0.5f;
        while (1) {
            h = 0.0f;
            v = 7.0f;
            n = 0;
            do {
                v += g;
                h += v;
                n++;
            } while (h >= 0.0f);
            idx = frames < n;
            g += 0.05f; /* (the branch's delay slot: always) */
            if (idx || !(g < -0.2f)) {
                break;
            }
        }
        BoardPlayerPosGet(player, &pos);
        h = 0.0f;
        v = 7.0f;
        while (1) {
            v += g * 0.5f;
            h += v * 0.5f;
            if (h < 0.0f) {
                break;
            }
            dest = pos;
            dest.y += h * CW_U;
            BoardPlayerPosSetV(player, &dest);
            HuPrcVSleep();
        }
        BoardPlayerPosSetV(player, &pos);
        ChillyVoicePlay(player, 0x31);
        BoardPlayerMotionShiftSet(player, 1, 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    }
    else {
        /* MISS: run ahead of the ball to the end of the leg, then back to its start */
        cwSnowState[player] = 4;
        BoardPlayerMotionShiftSet(player, runMot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        for (list = cwSnowPath[path]; list[1] != -1; list++) {
        }
        dest = ChillyMasuPos(*list);
        ChillySePlay(CW_SE_SNOW_RUN);
        ChillySnowPlayerMove(player, &dest, cwBallSpeedCur, TRUE);
        dest = ChillyMasuPos(cwSnowStart[path]);
        idx = (a->order + 1) - a->total;
        if (idx < 0) {
            idx = -idx;
        }
        ChillySnowOfsGet(a->total, idx, &dx, &dz);
        dest.x += dx * CW_U;
        dest.z += dz * CW_U;
        if (path == 1) {
            dest.x -= 20.0f * CW_U;
        }
        ChillySnowPlayerMove(player, &dest, cwBallSpeed, FALSE);
        if (!(path & 1)) {
            dest.z += 35.0f * CW_U;
            ChillySnowPlayerMove(player, &dest, cwBallSpeed, FALSE);
        }
        BoardPlayerIdleSet(player);
        if (!(path & 1)) {
            Vec look = ChillyMasuPos(cwSnowEnd[path]);
            BoardPlayerRotYSet(player, atan2d(look.x - dest.x, look.z - dest.z));
        }
        /* he stands on the leg's start now (MP3 sets his chain place, next and previous) */
        GWPlayer[player].space_curr = MP4(cwSnowStart[path]);
        back = (player == GWSystem.player_curr && Item3ReverseIs(player)) ? cwSnowNext[path] : cwSnowBack[path];
        Mp3NavBackSet(player, MP4((s32)back));
        if (player == GWSystem.player_curr) {
            Mp3NavApply(MP4(cwSnowStart[path]), MP4((s32)back));
        }
    }
    BoardPlayerMotionKill(player, runMot);
    cwRollLive--;
    HuPrcEnd();
}

/* the players on a leg, in MP3's order: sorted along the leg (x on the first leg, z on the second), then
   space by space down the leg */
static void ChillySnowRollStart(s32 path, s32 total, BOOL first)
{
    s32 order[4];
    s32 i, j, t, base = first ? 0 : 4, k = base; /* (the first leg's runners may still be on the way) */
    const s16 *list;
    Vec a, b;
    BOOL swap;
    HUPROCESS *proc;

    for (i = 0; i < 4; i++) {
        order[i] = i;
    }
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            BoardPlayerPosGet(order[i], &a);
            BoardPlayerPosGet(order[j], &b);
            if (first) {
                swap = (path != 0) ? (a.x < b.x) : (b.x < a.x);
            }
            else {
                swap = b.z < a.z;
            }
            if (swap) {
                t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }
    for (list = cwSnowPath[path]; *list != -1; list++) {
        for (i = 0; i < 4; i++) {
            if (GWPlayer[order[i]].space_curr != MP4(*list) || k >= base + 4) {
                continue;
            }
            cwSnowRoll[k].player = order[i];
            cwSnowRoll[k].order = k - base;
            cwSnowRoll[k].path = path;
            cwSnowRoll[k].total = total;
            cwRollLive++;
            proc = HuPrcChildCreate(ChillySnowRollProc, 0x2003, 0x2000, 0, boardMainProc);
            proc->user_data = &cwSnowRoll[k];
            k++;
        }
    }
}

/* players standing on the leg's start space make room (count = on the leg + on that space) */
static s32 ChillySnowArrange(s32 path, s32 total, BOOL first)
{
    Vec base = ChillyMasuPos(cwSnowStart[path]);
    Vec pos;
    s32 i, n = 0;
    float dx, dz;

    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr != MP4(cwSnowStart[path])) {
            continue;
        }
        ChillySnowOfsGet(total, n, &dx, &dz);
        BoardPlayerPosGet(i, &pos);
        pos.x = base.x + dx * CW_U;
        pos.z = base.z + dz * CW_U;
        if (first) {
            pos.z += 35.0f * CW_U;
        }
        else if (path == 1) {
            pos.x -= 20.0f * CW_U;
        }
        BoardPlayerPosSetV(i, &pos);
        n++;
    }
    return n;
}

static s32 ChillySnowCountAt(s32 mp3)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += GWPlayer[i].space_curr == MP4(mp3);
    }
    return n;
}

/* MB1Ev_ActionTimeSpr: "ACTION TIME" flips in, the "A ...Jump" help and a frame per player (face + state) */
static void ChillySnowSprPos(s16 grp, float x, float y)
{
    HuSprGrpPosSet(grp, 288.0f + (x - 160.0f) * 2.0f, y * 2.0f); /* MP3's 320 x 240 screen */
}

static void ChillyActionTimeProc(void)
{
    static const char help[] = M3G_A "\x85\x85\x85Jump";
    s16 logo, panel[4], spr, win;
    ANIMDATA *anim;
    float ang, size[2], alpha;
    s32 laps, half, fade, i, k, st;

    logo = HuSprGrpCreate(1);
    BoardSpriteCreate(CHILLY_FILE(CW_FILE_AT_LOGO), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(logo, 0, spr);
    HuSprAttrSet(logo, 0, HUSPR_ATTR_LINEAR);
    ChillySnowSprPos(logo, 160.0f, 90.0f);
    for (ang = 0.0f, laps = 0, half = 0; laps < 2;) { /* 30 degrees a MP3 frame, until it faces front twice */
        if (ang >= 90.0f && !half) {
            half = 1;
            laps++;
        }
        if (ang >= 360.0f) {
            half = 0;
            ang -= 360.0f;
        }
        HuSprScaleSet(logo, 0, 1.0f, fabs(sind(ang))); /* (MP3 shows the turned side flipped) */
        if (laps >= 2) {
            break;
        }
        HuPrcVSleep();
        ang += 15.0f;
    }
    HuSprScaleSet(logo, 0, 1.0f, 1.0f);
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
    win = HuWinCreate(288.0f - size[0] / 2, 320.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    for (i = 0; i < 4; i++) {
        panel[i] = HuSprGrpCreate(6);
        BoardSpriteCreate(CHILLY_FILE(CW_FILE_AT_FRAME), 0x5DC, NULL, &spr);
        HuSprGrpMemberSet(panel[i], 0, spr);
        BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + GWPlayer[i].character), 0x5D8, &anim, &spr);
        HuSprGrpMemberSet(panel[i], 1, spr);
        HuSprPosSet(panel[i], 1, 0.0f, -18.0f);
        if (anim && anim->bmp && anim->bmp->sizeX > 0) {
            HuSprScaleSet(panel[i], 1, 36.0f / anim->bmp->sizeX, 36.0f / anim->bmp->sizeX); /* MP3 18 x 18 */
        }
        for (k = 0; k < 4; k++) {
            BoardSpriteCreate(CHILLY_FILE(CW_FILE_AT_LOGO + 1 + k), 0x5D8, NULL, &spr);
            HuSprGrpMemberSet(panel[i], 2 + k, spr);
            HuSprPosSet(panel[i], 2 + k, 0.0f, 18.0f);
            HuSprAttrSet(panel[i], 2 + k, HUSPR_ATTR_DISPOFF);
        }
        for (k = 0; k < 6; k++) {
            HuSprAttrSet(panel[i], k, HUSPR_ATTR_LINEAR);
            if (cwSnowState[i] == 0) {
                HuSprAttrSet(panel[i], k, HUSPR_ATTR_DISPOFF);
            }
        }
        if (cwSnowState[i] == 0) {
            HuSprAttrSet(panel[i], 0, HUSPR_ATTR_DISPOFF);
        }
        ChillySnowSprPos(panel[i], 55.0f + i * 70.0f, 200.0f);
    }
    CW_SLEEP(20);
    for (ang = 90.0f, laps = 0, half = 0, fade = 0, alpha = 255.0f; laps < 2;) { /* fades out */
        if (ang >= 90.0f && !half) { /* (MP3 counts its turns on, the picture no longer turns) */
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
    cwActionDone = TRUE;
    while (1) {
        for (i = 0; i < 4; i++) {
            st = cwSnowState[i];
            if (st < 0 || st > 4) {
                goto done;
            }
            for (k = 0; k < 6; k++) {
                if (st == 0 || (k >= 2 && k != st + 1)) {
                    HuSprAttrSet(panel[i], k, HUSPR_ATTR_DISPOFF);
                }
                else {
                    HuSprAttrReset(panel[i], k, HUSPR_ATTR_DISPOFF);
                }
            }
        }
        HuPrcVSleep();
    }
done:
    HuWinKill(win);
    for (i = 0; i < 4; i++) {
        HuSprGrpKill(panel[i]);
    }
    HuPrcEnd();
}

static void ChillyWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void ChillySnowVibrate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (cwSnowState[i] != 0) {
            ChillyVibrate(i, 4);
        }
    }
}

/* MBCameraFocusModeSet(1) under the dark screen: the camera is on the player at once */
static void ChillySnowCamBack(s32 player)
{
    cwCamOn = FALSE;
    BoardCameraTargetPlayerSet(player);
    HuPrcVSleep();
    HuPrcVSleep();
    BoardCameraMoveSet(1);
}

/* MB1Ev_SnowmanStart */
static void ChillySnowmanStart(s32 player)
{
    s32 path = (BoardRandMod(256) & 1) * 2;
    s32 total, i, se = -1;
    float bounce;
    Vec look;
    HUPROCESS *at;

    total = ChillySnowPathGet(path);
    ChillySnowSpeedSet(total ? -1 : 3);
    BoardStatusShowSetAll(0);
    BoardPlayerIdleSet(player);
    ChillyWipe(WIPE_MODE_OUT);
    CW_SLEEP(5);
    cwCamPos = ChillyMasuPos(CW_SNOW_MASU);
    BoardCameraTargetSpaceSet(-1);
    BoardCameraMoveSet(0);
    cwCamOn = TRUE;
    Mp3ViewZoomCurSet(1.0f);
    if (ChillySnowPathGet(path) + ChillySnowPathGet(path + 1)) {
        Mp3SpaceDispSet(FALSE);
    }
    total += ChillySnowCountAt(cwSnowStart[path]);
    ChillySnowArrange(path, total, TRUE);
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == MP4(cwSnowSide[path >> 1])) {
            BoardPlayerPosGet(i, &look);
            look.z += 15.0f * CW_U;
            BoardPlayerPosSetV(i, &look);
        }
    }
    CW_SLEEP(1);
    ChillyWipe(WIPE_MODE_IN);
    if (ChillySnowPathGet(path) + ChillySnowPathGet(path + 1) == 0) {
        ChillySay(0x200, -1, -1);
        ChillyWipe(WIPE_MODE_OUT);
        CW_SLEEP(5);
        ChillySnowCamBack(player);
        Mp3ViewZoomCurSet(1.3f);
        Mp3SpaceDispSet(TRUE);
        ChillyWipe(WIPE_MODE_IN);
        BoardStatusShowSetAll(1);
        return;
    }
    ChillySnowFaceSet(TRUE);
    CW_SLEEP(20);
    cwBallLift = 1;
    CW_SLEEP(38);
    ChillyWipe(WIPE_MODE_OUT);
    CW_SLEEP(5);
    ChillySnowFaceSet(FALSE);
    cwCamPos = ChillyMasuPos(cwSnowCam[path]);
    CW_SLEEP(1);
    ChillyWipe(WIPE_MODE_IN);
    ChillySnowPathGet(path);
    cwActionDone = FALSE;
    at = HuPrcChildCreate(ChillyActionTimeProc, 0x2003, 0x4000, 0, boardMainProc);
    (void)at;
    /* the ball drops in at the leg's first space, bouncing until ACTION TIME has shown */
    cwBallPos = cwBallLast = ChillyMasuPos(cwSnowPath[path][0]);
    cwBallRoll = 0.0f;
    ChillyBallFace(cwSnowEnd[path]);
    cwBallMdl = BoardModelCreate(CHILLY_FILE(CW_FILE_BALL), NULL, 0);
    BoardModelScaleSet(cwBallMdl, CW_MDL, CW_MDL, CW_MDL);
    cwBallH = 100.0f;
    cwBallVy = 0.0f;
    cwBallG = -1.0f;
    BoardModelVisibilitySet(cwBallMdl, 1);
    ChillyBallHopWait();
    ChillyRingCreate();
    for (bounce = 8.0f; !cwActionDone;) {
        ChillySnowVibrate();
        ChillySePlay(CW_SE_SNOW_BOUNCE);
        ChillyBallHop(bounce, -1.0f);
        ChillyBallHopWait();
        bounce -= 1.0f;
        if (bounce <= 0.0f) {
            bounce = 3.0f;
        }
    }
    /* first leg */
    ChillySnowRollStart(path, total, TRUE);
    se = ChillySePlay(CW_SE_SNOW_ROLL);
    /* the ball rolls to the leg's end; the camera, already on its first point (D_8011E65C), follows it to the
       corner (D_8011E65E) at the ball's speed */
    ChillySnowMoveCreate(0, &cwBallPos, cwSnowEnd[path], 0.0f, HuPrcCurrentGet());
    ChillySnowMoveCreate(1, &cwCamPos, cwSnowCam[path + 1], 0.0f, HuPrcCurrentGet());
    HuPrcChildWatch();
    if (se >= 0) {
        HuAudFXStop(se);
    }
    /* the corner: one hop, then it bounces down the second leg's way */
    path++;
    ChillyBallFace(cwSnowEnd[path]);
    ChillySePlay(CW_SE_SNOW_BOUNCE);
    ChillyBallHop(5.0f, -0.2f);
    ChillyBallHopWait();
    total = ChillySnowPathGet(path);
    ChillyRingCreate();
    ChillySnowVibrate();
    ChillySePlay(CW_SE_SNOW_BOUNCE);
    ChillyBallHop(4.0f, -0.5f);
    ChillyBallHopWait();
    ChillySnowVibrate();
    ChillySePlay(CW_SE_SNOW_BOUNCE);
    ChillyBallHop(2.0f, -0.5f);
    ChillyBallHopWait();
    ChillySnowVibrate();
    if (ChillySnowPathGet(path) == 0) {
        cwSnowState[0] = -1;
        se = ChillySePlay(CW_SE_SNOW_ROLL);
    }
    else {
        ChillySnowSpeedSet(-1);
        total += ChillySnowCountAt(cwSnowStart[path]);
        ChillySnowArrange(path, total, FALSE);
        ChillySnowRollStart(path, total, FALSE);
        se = ChillySePlay(CW_SE_SNOW_ROLL);
        ChillySnowMoveCreate(0, &cwBallPos, cwSnowEnd[path], 0.0f, HuPrcCurrentGet());
        ChillySnowMoveCreate(1, &cwCamPos, cwSnowEnd[path], 0.0f, boardMainProc);
        HuPrcChildWatch();
        cwSnowState[0] = -1;
    }
    /* it rolls on out of sight while the screen goes dark */
    look = ChillyMasuPos(cwSnowEnd[path - 1]);
    {
        Vec to = ChillyMasuPos(cwSnowEnd[path]);
        float ang = atan2d(to.x - look.x, to.z - look.z);

        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 0x20);
        while (WipeStatGet() != 0) {
            cwBallPos.x += sind(ang) * cwBallSpeed * CW_U * 0.5f;
            cwBallPos.z += cosd(ang) * cwBallSpeed * CW_U * 0.5f;
            HuPrcVSleep();
        }
    }
    CW_SLEEP(5);
    if (se >= 0) {
        HuAudFXStop(se);
    }
    while (cwRollLive > 0) { /* (MP3 lets carried players finish walking under the dark screen) */
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) { /* MBPlayerPosFixSet */
        if (i == GWSystem.player_curr) {
            look = BoardSpaceGet(0, GWPlayer[i].space_curr)->pos;
            BoardPlayerPosSetV(i, &look);
        }
        else {
            BoardPlayerCornerPosSet(i);
        }
    }
    ChillySnowCamBack(player);
    BoardModelKill(cwBallMdl);
    cwBallMdl = -1;
    cwBallLift = 0;
    Mp3SpaceDispSet(TRUE);
    ChillyWipe(WIPE_MODE_IN);
    BoardStatusShowSetAll(1);
}

/* MB1Ev_Snowman: passing MP3 space 0x8F */
static void ChillySnowmanExec(s32 player)
{
    Vec pos, to;
    float from, ang, diff;
    s32 i, choice;

    BoardPlayerIdleSet(player);
    BoardPlayerPosGet(player, &pos);
    to = ChillyMasuPos(CW_SNOW_LOOK);
    from = BoardPlayerRotYGet(player);
    ang = atan2d(to.x - pos.x, to.z - pos.z);
    diff = ang - from;
    while (diff > 180.0f) {
        diff -= 360.0f;
    }
    while (diff < -180.0f) {
        diff += 360.0f;
    }
    for (i = 1; i <= 16; i++) { /* func_800ED20C: 8 MP3 frames */
        BoardPlayerRotYSet(player, from + diff * i / 16.0f);
        HuPrcVSleep();
    }
    Mp3ViewZoomMotWait(1.6f);
    ChillySnowFaceSet(TRUE);
    CW_SLEEP(10);
    if (BoardPlayerCoinsGet(player) < 5) {
        ChillySay(0x204, -1, -1);
        ChillySnowFaceSet(FALSE);
    }
    else {
        while (1) {
            choice = GWPlayer[player].com ? ChillyComTree(cwSnowComYes) : 0;
            BoardWinCreateChoice(2, ChillyMesGet(0x201), -1, 0);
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
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
            CW_SLEEP(0x1E);
            ChillySay(0x202, -1, -1);
            ChillySnowmanStart(player);
        }
        else {
            ChillySay(0x203, -1, -1);
            ChillySnowFaceSet(FALSE);
        }
    }
    Mp3ViewZoomMotWait(1.3f);
}

static void ChillySnowCreate(void)
{
    cwFaceMdl = cwFaceAwakeMdl = -1;
    cwBallMdl = -1;
    cwBallLift = 0;
    cwCamOn = FALSE;
    cwRollLive = 0;
    cwSpeedLast = -1.0f;
    ChillySnowFaceSet(FALSE);
    cwBallIdleMdl = BoardModelCreate(CHILLY_FILE(CW_FILE_BALL), NULL, 0);
    BoardModelScaleSet(cwBallIdleMdl, CW_MDL, CW_MDL, CW_MDL);
    cwSnowIdleProc = HuPrcChildCreate(ChillySnowIdleProc, 0x2003, 0x2000, 0, boardMainProc);
    cwBallProc = HuPrcChildCreate(ChillyBallProc, 0x2002, 0x2000, 0, boardMainProc);
}

static void ChillySnowKill(void)
{
    if (cwSnowIdleProc) {
        HuPrcKill(cwSnowIdleProc);
        cwSnowIdleProc = NULL;
    }
    if (cwBallProc) {
        HuPrcKill(cwBallProc);
        cwBallProc = NULL;
    }
    if (cwBallIdleMdl != -1) {
        BoardModelKill(cwBallIdleMdl);
        cwBallIdleMdl = -1;
    }
    if (cwBallMdl != -1) {
        BoardModelKill(cwBallMdl);
        cwBallMdl = -1;
    }
    if (cwFaceMdl != -1) {
        BoardModelKill(cwFaceMdl);
        cwFaceMdl = -1;
    }
    if (cwFaceAwakeMdl != -1) {
        BoardModelKill(cwFaceAwakeMdl);
        cwFaceAwakeMdl = -1;
    }
}

/* ---- the board's pass events (MB1 common / special / Teresa tables, activation 1) ---- */

/* ---- the gates' models (func_80108748: model D_8011D420 per board, Chilly's = MP3 0x13/0x162, at MP3 spaces
   0x6D / 0x93 facing from D_8011D374[i][0] to [i][1]; func_80108A38 plays the open motion a little after the
   player steps on it). The model is data/mp3item.bin's Chilly gate (item3gate.c kind 0: frame + two doors that
   swing 75 degrees about their pivots), so it is there with MP3 items. ---- */
#define CW_GATE_OPEN 75.0f
static const s16 cwGateMasu[2] = { 0x6D, 0x93 };
static const s16 cwGateDir[2][2] = { { 0x7B, 0x4C }, { 0x79, 0x3F } };
static const float cwGateDoorX[2] = { -175.0f, 175.0f };
#define CW_GATE_DOOR_Y 202.6f
static s16 cwGateMdl[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };
static float cwGateYaw[2];
static float cwGateAng[2];

static void ChillyGateDoorsSet(s32 g)
{
    float s = sind(cwGateYaw[g]);
    float c = cosd(cwGateYaw[g]);
    float x, y;
    Vec pos;
    s32 d;

    BoardSpacePosGet(0, MP4(cwGateMasu[g]), &pos);
    for (d = 0; d < 2; d++) {
        x = cwGateDoorX[d] * CW_MDL;
        y = CW_GATE_DOOR_Y * CW_MDL;
        BoardModelPosSet(cwGateMdl[g][1 + d], pos.x + x * c, pos.y + y, pos.z - x * s);
        BoardModelRotSet(cwGateMdl[g][1 + d], 0.0f,
            cwGateYaw[g] + ((cwGateDoorX[d] < 0.0f) ? -1.0f : 1.0f) * CW_GATE_OPEN * cwGateAng[g], 0.0f);
    }
}

static void ChillyGateCreate(void)
{
    Vec pos, to;
    s32 g, d;

    if (!Item3On() || Item3FileCount() < ITEM3_FILE_GATE + 3) {
        return;
    }
    for (g = 0; g < 2; g++) {
        BoardSpacePosGet(0, MP4(cwGateMasu[g]), &pos);
        BoardSpacePosGet(0, MP4(cwGateDir[g][0]), &to);
        BoardSpacePosGet(0, MP4(cwGateDir[g][1]), &pos);
        cwGateYaw[g] = 90.0f - atan2d(pos.z - to.z, pos.x - to.x); /* +z from [0] towards [1] */
        cwGateAng[g] = 0.0f;
        BoardSpacePosGet(0, MP4(cwGateMasu[g]), &pos);
        for (d = 0; d < 3; d++) {
            cwGateMdl[g][d] = BoardModelCreate(Item3DataNum(ITEM3_FILE_GATE + d), NULL, 0);
            BoardModelScaleSet(cwGateMdl[g][d], CW_MDL, CW_MDL, CW_MDL);
        }
        BoardModelPosSetV(cwGateMdl[g][0], &pos);
        BoardModelRotSet(cwGateMdl[g][0], 0.0f, cwGateYaw[g], 0.0f);
        ChillyGateDoorsSet(g);
    }
}

static void ChillyGateKill(void)
{
    s32 g, d;

    for (g = 0; g < 2; g++) {
        for (d = 0; d < 3; d++) {
            if (cwGateMdl[g][d] >= 0) {
                BoardModelKill(cwGateMdl[g][d]);
                cwGateMdl[g][d] = -1;
            }
        }
    }
}

static void ChillyGateOpenProc(void)
{
    s32 g = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 t;

    CW_SLEEP(10); /* MP3 waits 5/10/15 by its walk speed; MP4 has one walk speed = MP3 normal */
    for (t = 1; t <= 30; t++) { /* (MP3's door motion: 15 MP3 frames) */
        cwGateAng[g] = t / 30.0f;
        ChillyGateDoorsSet(g);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

/* a player steps on a gate space (MB1Ev pass events func_8010F050 / F06C): the doors swing open */
static void ChillyGateOpen(s32 g)
{
    HUPROCESS *proc;

    if (cwGateMdl[g][0] < 0) {
        return;
    }
    proc = HuPrcCreate(ChillyGateOpenProc, 0x2004, 0x1000, 0);
    proc->user_data = (void *)(intptr_t)(g);
}

/* the next move: the gates are shut again */
static void ChillyGateShut(void)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (cwGateMdl[g][0] >= 0 && cwGateAng[g] != 0.0f) {
            cwGateAng[g] = 0.0f;
            ChillyGateDoorsSet(g);
        }
    }
}

static s32 ChillyWalk(s32 player, s32 space, s32 back)
{
    s32 ice = ChillyIceIndex(space);

    /* MB1Ev_Turuturu: only when steps remain (mbWalkNum != 0) and not walking backwards */
    if (ice >= 0 && GWPlayer[player].roll > 1 && !Item3ReverseIs(player)) {
        CW_SLEEP(0xA);
        if (ChillyIceExec(player, ice)) {
            GWPlayer[player].roll = 1; /* mbWalkNum = 0: this step is the last, he lands here */
        }
        return 0;
    }
    switch (space) {
        case MP4(55):
        case MP4(23):
            ChillyBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case MP4(119):
        case MP4(124):
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE); /* MB1Ev_ShopMasu: Toad 66 %, else Baby Bowser */
            }
            break;

        case MP4(146):
            Item3BooStealExec(player, FALSE); /* MB1Ev_Teresa */
            break;

        case MP4(CW_SNOW_MASU):
            ChillySnowmanExec(player); /* MB1Ev_Snowman */
            break;

        case MP4(123):
        case MP4(121):
            ChillyGateExec(player, space);
            break;

        case MP4(0x6D):
            ChillyGateOpen(0);
            break;

        case MP4(0x93):
            ChillyGateOpen(1);
            break;
    }
    return 0;
}

/* ---- Bowser space (MP3 overlay koopa, ROM overlay 0x50, decomp src/overlays/koopa/3C27C0.c) ----
   MP3 leaves the board for Bowser's hall (HVQ-FS dir 2, a 320 x 240 picture with its own camera: eye (0, 82, 820)
   x 5, fov 20) where Bowser (0x0A/0x2F, scale 2 at (0, 0, 2250)) spins an event roulette: five windows, two
   "Coins for Bowser", one of two Presents (never won unless the 1-in-70 rig is on) and two drawn events. Bowser
   cheats: after the cursor stops he pushes it on (or back) by up to 4 (D_80109500). Here: the hall is w31 file 46
   drawn by mp3board.c (Mp3SceneSet), the scene stands far under the board, and Bowser is MP4's board Bowser
   (MP3's motions can't be read yet) at MP3 Bowser's height. Everything is in MP3 units x CW_U. */
#define CW_FILE_KP_HALL 46
#define CW_FILE_KP_PANEL 47
#define CW_FILE_KP_TITLE 48
#define CW_FILE_KP_FLAME 49
#define CW_FILE_KP_HAND 50
#define CW_FILE_KP_SUIT 51
#define CW_FILE_KP_PHONE 52
#define CW_FILE_KP_FX 53 /* + 0 Curse, 1 Reverse Curse, 2 Shuffle, 3 Revolution (0x0B/0x36-0x39) */

#define KP_SE_TICK 0x104
#define KP_SE_STOP 0x105
#define KP_SE_LAUGH 0x29C
#define KP_SE_GWAHA 0x29D
#define KP_SE_ANGRY 0x29E
#define KP_SE_COIN 0x29F
#define KP_SE_FX_IN 0x12D
#define KP_SE_FX_OUT 0x13E
#define KP_SE_REVO 0x152
#define KP_SE_GOT 0x10
#define KP_MUS 0x24          /* MP3 song: Bowser's event (stream 0x100 + song, mk_mp3mus.py) */
#define KP_MUS_MP4 6         /* MP4's Bowser music if the stream is not on the disc */
#define KP_OFS_Y (-100000.0f) /* the hall stands far under the board: nothing of the board reaches its view */
#define KP_BOWSER_H (306.0f * 2.0f) /* MP3's Bowser model is 306 tall, at scale 2 */
#define KP_BOWSER_Z 2250.0f

/* MP4's board Bowser (bowser.c): 1 idle, 2 BKOOPA 10, 3 laugh, 4 BKOOPA 12, 5 BKOOPA 13, 6 walk */
#define KP_MOT_IDLE 1
#define KP_MOT_TALK 4  /* MP3 2: while he names the event and takes coins */
#define KP_MOT_LAUGH 3 /* MP3 3: the closing laugh; MP3 7 (his rare first pose) too */
#define KP_MOT_ANGRY 5 /* MP3 4 */
#define KP_MOT_CAST 2  /* MP3 5: curses, shuffle, revolution */
#define KP_MOT_RUN 6   /* MP3 6: he runs off with the Present */
static const s32 kpBowserMotTbl[] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8), DATA_MAKE_NUM(DATADIR_BKOOPA, 10), DATA_MAKE_NUM(DATADIR_BKOOPA, 11),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 12), DATA_MAKE_NUM(DATADIR_BKOOPA, 13), DATA_MAKE_NUM(DATADIR_BKOOPA, 9),
    DATA_NUM_LISTEND
};

enum {
    KP_EV_COINS, KP_EV_POTLUCK, KP_EV_SUIT, KP_EV_PHONE, KP_EV_CURSE, KP_EV_REVERSE, KP_EV_SHUFFLE,
    KP_EV_REVOLUTION, KP_EV_PRESENT_COIN, KP_EV_PRESENT_STAR
};

/* D_80109434 [0] Coins for Bowser, [1] Coin Potluck; [2] the gift to a player with no coins, which MP3 reads past
   its two rows into the next table (D_80109464): [turn tier][rank] */
static const u8 kpCoinTbl[3][3][4] = {
    { { 20, 20, 10, 10 }, { 20, 20, 15, 15 }, { 30, 30, 20, 20 } },
    { { 10, 10, 10, 10 }, { 20, 20, 20, 20 }, { 30, 30, 30, 30 } },
    { { 20, 20, 30, 30 }, { 30, 30, 40, 40 }, { 30, 40, 50, 50 } },
};
/* D_80109418: no Bowser Shuffle while two players stand on these (Chilly Waters' lake) */
static const s16 kpNoShuffleMasu[] = { 90, 89, 87, 71, 70, 84, 85, 86, 62, 61, 58, 59, 60, -1 };
/* D_801093A8: the hand pokes (frame it lasts to, x offset) */
static const s8 kpHandOfs[4][2] = { { 1, 0 }, { 9, 15 }, { 11, 8 }, { 13, 0 } };

static s16 kpBowserMdl = -1;
static float kpBowserScale = 1.0f; /* MP3's scale 2 */
static BOOL kpBowserIdleAfter;
static s32 kpPlayer;
static char kpText[8];

typedef struct {
    s8 slot[5];      /* D_8010954A */
    s32 cheat;       /* D_80109500 */
    BOOL rigged;     /* D_80109504 */
    BOOL lights;     /* the flames show the cheat (1 in 5) */
    s16 win[5];
    s16 panel, title, flame[2], hand, help;
    s32 state;       /* work 0x4C: 3 wait, 0 in, 1 spin, 2 stopped, 4 out, -1 done */
    float y;         /* 0x1C */
    BOOL stop;       /* 0x20 */
    float bias;      /* 0x28 */
    float handFrame; /* 0x2C */
    float speed;     /* 0x30 */
    s32 dir;         /* 0x34 */
    float acc;       /* 0x38 */
    u16 slowRate;    /* 0x3C */
    u16 slowing;     /* 0x44 */
    s32 cur, target, count; /* 0x50 0x54 0x58 */
    u32 tickLast;
    s32 result;      /* D_80109568 */
} KpRoulette;
static KpRoulette kpRoul;
static u32 kpFrame;

static s32 KpMod5(s32 v)
{
    v %= 5;
    return (v < 0) ? v + 5 : v;
}

static s32 KpCoinAmount(s32 tbl, s32 player)
{
    s32 tier = Item3TurnTierGet();
    s32 rank = Item3RankGet(player);

    return kpCoinTbl[tbl][tier < 0 ? 0 : (tier > 2 ? 2 : tier)][rank & 3];
}

static void KpSay(s32 id, u32 ins0, u32 ins1)
{
    BoardWinCreate(2, ChillyMesGet(id), -1);
    if (ins0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1) {
        BoardWinInsertMesSet(ins1, 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

static u32 KpNum(s32 n)
{
    sprintf(kpText, "%d", n);
    return PPC_MES_PTR(kpText);
}

/* MBMotionShiftSet(bowser, mot, 0, frames, attr); loop: MP3 attr 2 */
static void KpBowserMot(s32 mot, s32 mp3Frames, BOOL loop)
{
    BoardModelMotionShiftSet(kpBowserMdl, mot, 0.0f, mp3Frames * 2.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

/* MBMotionShiftSet(2) + func_800EE884(bowser, -1, 2): a gesture, then back to standing */
static void KpBowserTalk(void)
{
    KpBowserMot(KP_MOT_TALK, 5, FALSE);
    kpBowserIdleAfter = TRUE;
}

static void KpBowserMotWait(void)
{
    while (!BoardModelMotionEndCheck(kpBowserMdl)) {
        HuPrcVSleep();
    }
}

static void KpBowserObj(OMOBJ *obj)
{
    if (BoardIsKill() || kpBowserMdl < 0) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (kpBowserIdleAfter && BoardModelMotionEndCheck(kpBowserMdl)) {
        kpBowserIdleAfter = FALSE;
        KpBowserMot(KP_MOT_IDLE, 5, TRUE);
    }
}

/* the height of MP4's Bowser model (its meshes' boxes), to stand him as tall as MP3's */
static float KpBowserHeight(s16 mdl)
{
    s16 id = BoardModelIDGet(mdl);
    HU3DMODEL *m;
    HSFDATA *hsf;
    float lo = 1e9f, hi = -1e9f;
    s32 i;

    if (id < 0) {
        return 150.0f;
    }
    m = &Hu3DData[id];
    hsf = m->hsf;

    if (hsf != NULL) {
        for (i = 0; i < hsf->objectNum; i++) {
            HSFOBJECT *o = &hsf->object[i];

            if (o->type != HSF_OBJ_MESH) {
                continue;
            }
            if (o->mesh.mesh.min.y < lo) {
                lo = o->mesh.mesh.min.y;
            }
            if (o->mesh.mesh.max.y > hi) {
                hi = o->mesh.mesh.max.y;
            }
        }
    }
    if (hi - lo < 20.0f || hi - lo > 5000.0f) {
        OSReport("chilly bowser: model height %f, using 150\n", hi - lo);
        return 150.0f;
    }
    return hi - lo;
}

static void KpVibrate(s32 who, s32 kind)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (who < 0 || who == i) {
            ChillyVibrate(i, kind);
        }
    }
}

/* MBCoinTakeCreate(Sound): the coins count up or down on the status, one a frame */
static void KpCoins(const s32 *delta)
{
    s32 left[4], i, any;

    for (i = 0; i < 4; i++) {
        left[i] = delta[i];
        if (left[i] < 0 && -left[i] > BoardPlayerCoinsGet(i)) {
            left[i] = -BoardPlayerCoinsGet(i);
        }
        if (left[i] != 0) {
            BoardStatusShowSet(i, 1);
        }
    }
    do {
        any = 0;
        for (i = 0; i < 4; i++) {
            if (left[i] > 0) {
                BoardPlayerCoinsAdd(i, 1);
                left[i]--;
                any = 1;
            }
            else if (left[i] < 0) {
                BoardPlayerCoinsAdd(i, -1);
                left[i]++;
                any = 1;
            }
        }
        if (any) {
            HuAudFXPlay(delta[0] + delta[1] + delta[2] + delta[3] > 0 ? 7 : 14);
            HuPrcSleep(3);
        }
    } while (any);
}

static void KpCoinsOne(s32 player, s32 delta)
{
    s32 d[4] = { 0, 0, 0, 0 };

    d[player] = delta;
    KpCoins(d);
}

/* func_80107724: the visiting player's status slides in */
static void KpStatusShow(void)
{
    BoardStatusShowSet(kpPlayer, 1);
    CW_SLEEP(20);
}

/* ---- the roulette (func_80107190 sets it up, func_80105AD8 runs it) ---- */
static void KpSprPos(s16 grp, float x, float y)
{
    HuSprGrpPosSet(grp, 288.0f + (x - 160.0f) * 2.0f, y * 2.0f);
}

static s16 KpSprCreate(s32 file, s16 prio)
{
    s16 grp = HuSprGrpCreate(1);
    s16 spr;

    BoardSpriteCreate(CHILLY_FILE(file), prio, NULL, &spr);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    return grp;
}

static BOOL KpShuffleBlocked(void)
{
    s32 i, j, n = 0;

    if (GWBoardCustomGet() != GW_BOARD_CUSTOM_CHILLY) {
        return FALSE; /* func_80107090_koopa: only on Chilly Waters (the lake) */
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; kpNoShuffleMasu[j] >= 0; j++) {
            if (GWPlayer[i].space_curr == MP4(kpNoShuffleMasu[j])) {
                n++;
                break;
            }
        }
    }
    return n >= 2;
}

static void KpWinColor(s32 i, u8 r, u8 g, u8 b)
{
    GXColor col;

    col.r = r;
    col.g = g;
    col.b = b;
    col.a = 0xFF;
    HuWinBGColSet(kpRoul.win[i], &col);
}

static void KpWinText(s32 i)
{
    s32 ev = kpRoul.slot[i];

    if (ev == KP_EV_COINS) {
        HuWinInsertMesSet(kpRoul.win[i], KpNum(KpCoinAmount(0, kpPlayer)), 0);
    }
    HuWinMesSet(kpRoul.win[i], ChillyMesGet(0x4200 + ev));
}

static void KpRouletteDraw(void)
{
    KpRoulette *r = &kpRoul;
    s32 i;

    for (i = 0; i < 5; i++) {
        HuWinPosSet(r->win[i], 288.0f + (64.0f - 160.0f) * 2.0f, (-206.0f + i * 20.0f + r->y) * 2.0f);
    }
    KpSprPos(r->panel, 164.0f, -206.0f + 50.0f + r->y);
    KpSprPos(r->title, 164.0f, -206.0f - 30.0f + r->y);
    for (i = 0; i < 2; i++) {
        KpSprPos(r->flame[i], 64.0f + i * 200.0f, -206.0f - 40.0f + r->y);
    }
}

static void KpRouletteSetup(void)
{
    KpRoulette *r = &kpRoul;
    s8 drawn[5];
    u8 order[5], pool[5];
    s32 i, k, v, n;

    memset(r, 0, sizeof(*r));
    v = BoardRandMod(256);
    r->cheat = (v < 0x46) ? 0 : (v < 0x73) ? 1 : (v < 0xA0) ? 2 : (v < 0xB9) ? 3 : (v < 0xC8) ? 4
             : (v < 0xE1) ? -1 : (v < 0xF0) ? -2 : -3;
    r->rigged = BoardRandMod(70) == 0;
    for (i = 0; i < 5; i++) {
        switch (i) {
            case 0:
            case 1:
                drawn[i] = KP_EV_COINS;
                break;
            case 2:
                drawn[i] = KP_EV_PRESENT_COIN + BoardRandMod(2);
                break;
            default:
                while (1) {
                    v = BoardRandMod(100);
                    if (!Item3On() && v >= 20 && v < 90) {
                        continue; /* MP4 items: no Phone, curses need MP3's statuses */
                    }
                    if (v < 20) {
                        if (i == 4 && drawn[3] == KP_EV_POTLUCK) {
                            continue;
                        }
                        drawn[i] = KP_EV_POTLUCK;
                    }
                    else if (v < 60) {
                        if (i == 4 && (drawn[3] == KP_EV_SUIT || drawn[3] == KP_EV_PHONE)) {
                            continue;
                        }
                        drawn[i] = KP_EV_SUIT + BoardRandMod(2);
                    }
                    else if (v < 90) {
                        if (i == 4 && (drawn[3] == KP_EV_CURSE || drawn[3] == KP_EV_REVERSE)) {
                            continue;
                        }
                        drawn[i] = KP_EV_CURSE + BoardRandMod(2);
                    }
                    else {
                        if (i == 4 && (drawn[3] == KP_EV_SHUFFLE || drawn[3] == KP_EV_REVOLUTION)) {
                            continue;
                        }
                        drawn[i] = KP_EV_SHUFFLE + BoardRandMod(2);
                        if (drawn[i] == KP_EV_SHUFFLE && KpShuffleBlocked()) {
                            continue;
                        }
                    }
                    break;
                }
                break;
        }
    }
    /* MBArrayShuffle(order, 4): the five in a random order */
    for (i = 0; i < 5; i++) {
        pool[i] = i;
    }
    for (i = 0, n = 5; i < 5; i++, n--) {
        k = BoardRandMod(n);
        order[i] = pool[k];
        for (; k < n - 1; k++) {
            pool[k] = pool[k + 1];
        }
    }
    for (i = 0; i < 5; i++) {
        r->slot[i] = drawn[order[i]];
    }
    r->panel = KpSprCreate(CW_FILE_KP_PANEL, 0x5E0);
    HuSprColorSet(r->panel, 0, 0, 0, 0);
    r->title = KpSprCreate(CW_FILE_KP_TITLE, 0x5DC);
    r->lights = BoardRandMod(5) == 0;
    for (i = 0; i < 2; i++) {
        r->flame[i] = KpSprCreate(CW_FILE_KP_FLAME, 0x5DC);
        if (r->lights && !r->rigged) {
            /* the flames tell: blue = he plays fair, yellow = a nudge of one, red = more */
            v = (r->cheat < 0) ? -r->cheat : r->cheat;
            if (r->cheat == 0) {
                HuSprColorSet(r->flame[i], 0, 0, 0, 0xFF);
            }
            else if (v < 2) {
                HuSprColorSet(r->flame[i], 0, 0xFF, 0xFF, 0);
            }
            else {
                HuSprColorSet(r->flame[i], 0, 0xFF, 0, 0);
            }
        }
        else {
            HuSprColorSet(r->flame[i], 0, 0xFF, 0, 0);
        }
    }
    for (i = 0; i < 5; i++) {
        r->win[i] = HuWinCreate(0.0f, -200.0f, 400, 40, 0);
        HuWinMesSpeedSet(r->win[i], 0);
        HuWinPriSet(r->win[i], 0x5DE);
        KpWinColor(i, 0x40, 0x40, 0x80);
        KpWinText(i);
    }
    r->hand = -1;
    r->help = -1;
    r->state = 3;
    KpRouletteDraw();
}

static void KpRouletteKill(void)
{
    KpRoulette *r = &kpRoul;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (r->win[i] >= 0) {
            HuWinKill(r->win[i]);
            r->win[i] = -1;
        }
    }
    if (r->help >= 0) {
        HuWinKill(r->help);
        r->help = -1;
    }
    HuSprGrpKill(r->panel);
    HuSprGrpKill(r->title);
    HuSprGrpKill(r->flame[0]);
    HuSprGrpKill(r->flame[1]);
    if (r->hand >= 0) {
        HuSprGrpKill(r->hand);
        r->hand = -1;
    }
}

/* func_80105A8C: the tick, at most every fourth MP3 frame */
static void KpTick(void)
{
    if (kpFrame >= kpRoul.tickLast + 4) {
        ChillySePlay(KP_SE_TICK);
        kpRoul.tickLast = kpFrame;
    }
}

static void KpRouletteStep(void)
{
    static const char help[] = M3G_A "\x10Stop";
    KpRoulette *r = &kpRoul;
    float size[2];
    s32 i, s2;

    switch (r->state) {
        case 0: /* slides down */
            r->y += 16.0f;
            KpRouletteDraw();
            if (r->y >= 288.0f) {
                KpTick();
                HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help)); /* func_800E210C(0x17, 200): the "A: stop" help */
                r->help = HuWinCreate(288.0f - size[0] / 2, 400.0f - size[1] / 2, size[0], size[1], 0);
                HuWinMesSpeedSet(r->help, 0);
                HuWinMesSet(r->help, PPC_MES_PTR(help));
                r->state = 1;
                r->speed = 0.5f;
                r->acc = -1.0f;
                r->dir = 0;
                r->cur = 0;
                r->count = 0;
                r->stop = FALSE;
                r->bias = r->cheat;
                if (r->rigged) {
                    for (i = 0; i < 5 && r->slot[i] < KP_EV_PRESENT_COIN; i++) {
                    }
                    r->target = KpMod5(i - (s32)r->bias);
                }
                else {
                    r->target = 0;
                }
                i = BoardRandMod(100);
                r->slowRate = (i < 60) ? 20 : (i < 90) ? 14 : 8;
                r->hand = KpSprCreate(CW_FILE_KP_HAND, 0x5DA); /* func_80106FC8 */
                r->slowing = 0;
            }
            break;

        case 1: /* spins */
            if (!r->stop) {
                if (GWPlayer[kpPlayer].com || (HuPadBtnDown[GWPlayer[kpPlayer].port] & PAD_BUTTON_A)) {
                    r->stop = TRUE;
                }
                if (r->stop && r->help >= 0) {
                    HuWinKill(r->help);
                    r->help = -1;
                }
                if (!r->rigged) { /* the next window that is no Present, less Bowser's nudge */
                    for (i = 0;; i++) {
                        s2 = KpMod5(i + r->cur);
                        if (r->slot[s2] < KP_EV_PRESENT_COIN) {
                            break;
                        }
                    }
                    r->target = KpMod5(s2 - (s32)r->bias);
                }
            }
            if (r->slowing) {
                r->speed = r->slowRate / 100.0f;
            }
            r->acc += r->speed;
            if (r->acc >= 1.0f) {
                if (r->count != 0 && r->speed <= 0.08f) {
                    r->count--;
                }
                r->acc -= 1.0f;
                if (r->dir == 0) {
                    r->cur = (r->cur + 1) % 5;
                }
                else if (--r->cur < 0) {
                    r->cur = 4;
                }
                KpTick();
            }
            for (i = 0; i < 5; i++) {
                if (i == r->cur) {
                    KpWinColor(i, 0, 0xC8, 0);
                }
                else {
                    KpWinColor(i, 0x40, 0x40, 0x80);
                }
            }
            if (r->stop && (r->cur == r->target || r->speed < 1.0f) && !r->slowing) {
                r->speed -= 0.01f;
            }
            if (r->speed > 0.08f && !r->slowing) {
                break;
            }
            if (!r->slowing) {
                r->speed = 0.08f;
            }
            if (r->cur != r->target || r->count != 0 || r->acc + r->speed < 1.0f) {
                break;
            }
            if ((r->bias > 0.0f) ? (r->bias <= 0.5f) : (-r->bias <= 0.5f)) {
                ChillySePlay(KP_SE_STOP); /* it stays */
                switch (r->slot[r->target]) {
                    case KP_EV_POTLUCK:
                        KpVibrate(-1, 2);
                        break;
                    case KP_EV_CURSE:
                    case KP_EV_REVERSE:
                        KpVibrate(-1, 3);
                        break;
                    case KP_EV_SHUFFLE:
                        KpVibrate(-1, 4);
                        break;
                    case KP_EV_REVOLUTION:
                        KpVibrate(-1, 5);
                        break;
                    default:
                        KpVibrate(kpPlayer, 2);
                        break;
                }
                r->state = 2;
                r->count = 60;
                KpWinColor(r->cur, 0xFE, 0xFF, 0xD0);
                HuWinMesPalSet(r->win[r->cur], 7, 0x40, 0x40, 0x40);
                KpWinText(r->cur);
                break;
            }
            r->slowing = 1; /* Bowser's nudge: one more window on (or back) */
            if (r->bias >= 0.5f) {
                r->bias -= 1.0f;
                r->target = (r->target + 1) % 5;
            }
            else {
                r->bias += 1.0f;
                r->dir = 1;
                if (--r->target < 0) {
                    r->target = 4;
                }
            }
            break;

        case 2: /* the hand pokes at it */
            if (r->count == 0) {
                r->state = 4;
                HuSprGrpKill(r->hand);
                r->hand = -1;
                break;
            }
            r->count--;
            r->handFrame += 1.0f;
            if (r->handFrame >= 13.0f) {
                r->handFrame -= 13.0f;
            }
            break;

        case 4: /* slides back up */
            r->y -= 32.0f;
            KpRouletteDraw();
            if (r->y <= 0.0f) {
                r->result = r->slot[r->target];
                r->state = -1;
            }
            break;
    }
    if (r->hand >= 0) {
        for (i = 0; r->handFrame >= kpHandOfs[i][0]; i++) {
        }
        KpSprPos(r->hand, 50.0f + kpHandOfs[i][1], 94.0f + r->cur * 20.0f);
    }
}

/* func_80107648 + the wait: the roulette runs, one step a MP3 frame */
static s32 KpRouletteRun(void)
{
    kpRoul.state = 0;
    while (kpRoul.state >= 0) {
        kpFrame++;
        KpRouletteStep();
        HuPrcSleep(2);
    }
    KpRouletteKill();
    return kpRoul.result;
}

/* ---- the events (D_801093EC) ---- */
static s32 KpEvCoins(void) /* func_8010778C */
{
    s32 n = KpCoinAmount(0, kpPlayer);

    KpSay(BoardPlayerCoinsGet(kpPlayer) >= n ? 0x420D : 0x420E, KpNum(n), 0);
    KpStatusShow();
    KpBowserTalk();
    CW_SLEEP(14);
    ChillySePlay(KP_SE_COIN);
    KpVibrate(kpPlayer, 3);
    KpCoinsOne(kpPlayer, -n);
    CW_SLEEP(30);
    KpSay(0x420F, 0, 0);
    return 0;
}

static s32 KpEvPotluck(void) /* func_801078CC */
{
    s32 n = KpCoinAmount(1, kpPlayer);
    s32 d[4], i;

    for (i = 0; i < 4 && BoardPlayerCoinsGet(i) >= n; i++) {
    }
    KpSay(i == 4 ? 0x4210 : 0x4211, KpNum(n), 0);
    BoardStatusShowSetAll(1);
    CW_SLEEP(20);
    KpBowserTalk();
    CW_SLEEP(14);
    ChillySePlay(KP_SE_COIN);
    for (i = 0; i < 4; i++) {
        d[i] = -n;
        KpVibrate(i, 3);
    }
    KpCoins(d);
    CW_SLEEP(30);
    KpSay(0x420F, 0, 0);
    return 0;
}

/* items full: "Scram!", he stamps (MP3 motions 4, 7) */
static s32 KpItemsFull(s32 mes)
{
    KpStatusShow();
    KpSay(mes, 0, 0);
    ChillySePlay(KP_SE_ANGRY);
    KpBowserMot(KP_MOT_ANGRY, 20, FALSE);
    KpBowserMotWait();
    KpBowserMot(KP_MOT_LAUGH, 5, TRUE);
    CW_SLEEP(10);
    return 1;
}

static BOOL KpItemRoom(void)
{
    return Item3On() ? Item3FindEmpty(kpPlayer) >= 0 : BoardPlayerItemCount(kpPlayer) < 3;
}

/* the picture drops in, then spirals off to the status (func_80107A9C / func_80107DDC), and the item is given */
static void KpItemFly(s16 grp, BOOL drop)
{
    s32 s;

    if (drop) {
        for (s = 0; s < 0x79; s += 4) {
            KpSprPos(grp, 160.0f, s - 32.0f);
            HuPrcSleep(2);
        }
        CW_SLEEP(15);
    }
    for (s = 0; s < 0x46; s += 5) {
        KpSprPos(grp, sind(s) * 90.0f + 160.0f, sind(s + 90) * 50.0f + 38.0f);
        HuSprTPLvlSet(grp, 0, (256 - 2 * s) / 256.0f);
        HuSprScaleSet(grp, 0, 1.0f - s / 140.0f, 1.0f - s / 140.0f);
        HuPrcSleep(2);
    }
    HuSprAttrSet(grp, 0, HUSPR_ATTR_DISPOFF);
    ChillySePlay(KP_SE_GOT);
}

static void KpItemGive(s32 mp3Item)
{
    if (Item3On()) {
        GWPlayer[kpPlayer].items[Item3FindEmpty(kpPlayer)] = ITEM3_ITEM(mp3Item);
    }
    else {
        BoardPlayerItemAdd(kpPlayer, 10); /* MP4's Bowser Suit */
    }
}

static s32 KpEvSuit(void) /* func_80107A9C */
{
    s16 grp;

    KpSay(0x4212, 0, 0);
    if (!KpItemRoom()) {
        return KpItemsFull(0x4213);
    }
    grp = KpSprCreate(CW_FILE_KP_SUIT, 0x5DA);
    BoardStatusShowSet(kpPlayer, 1);
    KpItemFly(grp, TRUE);
    KpItemGive(ITEM3_BOWSER_SUIT);
    HuSprGrpKill(grp);
    KpSay(0x420F, 0, 0);
    return 0;
}

static s32 KpEvPhone(void) /* func_80107DDC */
{
    s16 grp;
    s32 s;

    KpSay(0x4214, 0, 0);
    if (!KpItemRoom()) {
        return KpItemsFull(0x4215);
    }
    grp = KpSprCreate(CW_FILE_KP_PHONE, 0x5DA);
    BoardStatusShowSet(kpPlayer, 1);
    KpItemFly(grp, TRUE);
    KpItemGive(ITEM3_BOWSER_PHONE);
    if (KpItemRoom() && BoardRandMod(10) == 0) { /* "Fine! I'll give you another!" */
        KpSay(0x4216, 0, 0);
        HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
        HuSprTPLvlSet(grp, 0, 1.0f);
        for (s = 0; s < 11; s++) {
            KpSprPos(grp, 160.0f, 88.0f);
            HuSprScaleSet(grp, 0, s / 10.0f, s / 10.0f);
            HuPrcSleep(2);
        }
        CW_SLEEP(15);
        KpItemFly(grp, FALSE);
        KpItemGive(ITEM3_BOWSER_PHONE);
    }
    HuSprGrpKill(grp);
    KpSay(0x420F, 0, 0);
    return 0;
}

/* func_80108360: Bowser casts; the glow (0x0B/0x36-0x39) turns and grows over him, then shrinks */
static void KpCast(s32 fx)
{
    s16 mdl = BoardModelCreate(CHILLY_FILE(CW_FILE_KP_FX + fx), NULL, 0);
    float scale, rot = 0.0f;
    s32 n;

    KpBowserMot(KP_MOT_CAST, 5, FALSE);
    BoardModelPosSet(mdl, 0.0f, KP_OFS_Y + 200.0f * CW_U, KP_BOWSER_Z * CW_U);
    for (scale = 1.0f, n = 0; scale < 12.0f; n++) {
        BoardModelScaleSet(mdl, scale * CW_U, scale * CW_U, scale * CW_U);
        BoardModelRotSet(mdl, 0.0f, 0.0f, rot);
        rot += 20.0f;
        if (n == 5) {
            ChillySePlay(KP_SE_FX_IN);
        }
        HuPrcSleep(2);
        scale += 0.25f;
    }
    for (n = 0; scale >= 1.0f; n++) {
        BoardModelScaleSet(mdl, scale * CW_U, scale * CW_U, scale * CW_U);
        BoardModelRotSet(mdl, 0.0f, 0.0f, rot);
        rot += 20.0f;
        if (n == 32) {
            ChillySePlay(KP_SE_FX_OUT);
        }
        HuPrcSleep(2);
        scale -= 0.25f;
    }
    BoardModelKill(mdl);
    KpBowserMotWait();
    KpBowserMot(KP_MOT_IDLE, 5, TRUE);
}

static s32 KpEvCurse(void) /* func_801085E4: everyone moves 1-3 next time (MP3 rev |= 0x20 | 0x08) */
{
    s32 i;

    KpSay(0x4217, 0, 0);
    KpCast(0);
    KpSay(0x4218, 0, 0);
    KpSay(0x420F, 0, 0);
    for (i = 0; i < 4; i++) {
        Item3StatClear(i, ITEM3_STAT_REVERSE);
        Item3StatSet(i, ITEM3_STAT_POISON);
    }
    return 0;
}

static s32 KpEvReverse(void) /* func_80108664: everyone walks backwards next time */
{
    s32 i;

    KpSay(0x421A, 0, 0);
    KpCast(1);
    KpSay(0x421B, 0, 0);
    KpSay(0x420F, 0, 0);
    for (i = 0; i < 4; i++) {
        Item3StatClear(i, ITEM3_STAT_POISON);
        Item3StatSet(i, ITEM3_STAT_REVERSE);
    }
    return 0;
}

/* MBPlayerMasuSwap: two players trade places (and the way they came) */
static void KpSwap(s32 a, s32 b)
{
    s32 sp = GWPlayer[a].space_curr;
    s32 back = Mp3NavBackGet(a);

    GWPlayer[a].space_curr = GWPlayer[b].space_curr;
    Mp3NavBackSet(a, Mp3NavBackGet(b));
    GWPlayer[b].space_curr = sp;
    Mp3NavBackSet(b, back);
}

static s32 KpEvShuffle(void) /* func_801086E4 */
{
    s32 other = BoardRandMod(3) + 1;
    s32 i, a = -1, b = -1;

    KpSay(0x421D, 0, 0);
    KpCast(2);
    KpSwap(0, other);
    for (i = 0; i < 4; i++) {
        if (i != 0 && i != other) {
            if (a < 0) {
                a = i;
            }
            else {
                b = i;
            }
        }
    }
    KpSwap(a, b);
    KpSay(0x421E, 0, 0);
    KpSay(0x420F, 0, 0);
    return 0;
}

static s32 kpRevoDone;

static void KpRevoCastProc(void)
{
    KpCast(3);
    kpRevoDone = 1;
    HuPrcEnd();
}

static s32 KpEvRevolution(void) /* func_80108A2C + func_801087F0 */
{
    s32 total = 0, d[4], i, best = -10000, who = 0;

    for (i = 0; i < 4; i++) {
        total += BoardPlayerCoinsGet(i);
    }
    if (total < 4) {
        KpSay(0x4220, 0, 0);
        BoardStatusShowSetAll(1);
        ChillySePlay(KP_SE_ANGRY);
        KpBowserMot(KP_MOT_ANGRY, 20, FALSE);
        KpBowserMotWait();
        KpBowserMot(KP_MOT_LAUGH, 5, TRUE);
        CW_SLEEP(10);
        return 1;
    }
    KpSay(0x421F, 0, 0);
    BoardStatusShowSetAll(1);
    CW_SLEEP(20);
    kpRevoDone = 0;
    HuPrcChildCreate(KpRevoCastProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
    ChillySePlay(KP_SE_REVO);
    total /= 4;
    for (i = 0; i < 4; i++) {
        d[i] = total - BoardPlayerCoinsGet(i);
        if (d[i] > best) {
            best = d[i];
            who = i;
        }
    }
    CW_SLEEP(60); /* (MP3 flashes the status colours here) */
    KpCoins(d);
    CW_SLEEP(30);
    while (!kpRevoDone) {
        HuPrcVSleep();
    }
    KpSay(0x4221, 0, 0);
    KpSay(0x420F, 0, 0);
    (void)who;
    return 0;
}

static s32 KpEvPresent(void) /* func_80108BB0: he runs off with it */
{
    float s, from, to, ang;
    s32 i;

    CW_SLEEP(15);
    KpBowserMot(KP_MOT_RUN, 2, TRUE);
    for (i = 1; i <= 20; i++) { /* turns to the far end of the hall (func_800ED128, 10 MP3 frames) */
        BoardModelRotYSet(kpBowserMdl, 180.0f * i / 20.0f);
        HuPrcVSleep();
    }
    from = KP_BOWSER_Z * CW_U;
    to = -1000.0f * CW_U;
    for (i = 0; i < 30; i++) { /* MBPlayerPosMoveCreate over 30 MP3 frames while he shrinks to nothing */
        s = 2.0f - i / 15.0f;
        ang = (i + 1) / 30.0f;
        BoardModelPosSet(kpBowserMdl, 0.0f, KP_OFS_Y, from + (to - from) * ang);
        BoardModelScaleSet(kpBowserMdl, s * 0.5f * kpBowserScale, s * 0.5f * kpBowserScale, s * 0.5f * kpBowserScale);
        HuPrcSleep(2);
    }
    BoardModelVisibilitySet(kpBowserMdl, 0);
    KpSay(0x4222, 0, 0);
    return 1;
}

static s32 (*const kpEvFunc[10])(void) = {
    KpEvCoins, KpEvPotluck, KpEvSuit, KpEvPhone, KpEvCurse, KpEvReverse, KpEvShuffle, KpEvRevolution,
    KpEvPresent, KpEvPresent
};

/* the board side (mbGameMode 6, func_800FF794(0x50)) + func_801059A0 / func_80108D2C / func_801091C4: into the hall,
   Bowser's greeting, the roulette or his gift to the coinless, out again */
void ChillyBowserExec(s32 player) /* every MP3 board: Mp3BowserExec (mp3board.h) */
{
    static const Vec eye = { 0.0f, KP_OFS_Y + 82.0f * 5.0f * CW_U, 820.0f * 5.0f * CW_U };
    static const Vec look = { 0.0f, KP_OFS_Y, 0.0f };
    void *hall;
    OMOBJ *obj;
    s32 status, i, n, done = 0;
    BOOL rare;
    Vec pos;

    kpPlayer = player;
    BoardAudSeqPause(0, 1, 1000);
    ChillyWipe(WIPE_MODE_OUT);
    status = BoardDataDirReadAsync(DATADIR_BKOOPA);
    BoardDataAsyncWait(status);
    hall = HuDataSelHeapReadNum(CHILLY_FILE(CW_FILE_KP_HALL), HU_MEMNUM_OVL, HEAP_MODEL);
    BoardStatusShowSetAll(0);
    kpBowserMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), (s32 *)kpBowserMotTbl, 0);
    kpBowserScale = KP_BOWSER_H * CW_U / KpBowserHeight(kpBowserMdl);
    BoardModelScaleSet(kpBowserMdl, kpBowserScale, kpBowserScale, kpBowserScale);
    BoardModelPosSet(kpBowserMdl, 0.0f, KP_OFS_Y, KP_BOWSER_Z * CW_U);
    BoardModelRotYSet(kpBowserMdl, 0.0f);
    kpBowserIdleAfter = FALSE;
    obj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, KpBowserObj);
    rare = BoardRandMod(5) == 0; /* MP3 motion 7 */
    BoardModelMotionStart(kpBowserMdl, rare ? KP_MOT_LAUGH : KP_MOT_IDLE, HU3D_MOTATTR_LOOP);
    KpRouletteSetup();
    Mp3SceneSet(hall, 20.0f, (Vec *)&eye, (Vec *)&look, 100.0f * CW_U, 10000.0f * CW_U);
    BoardMusStartFallback(1, 0x100 + KP_MUS, KP_MUS_MP4, 0x7F, 0);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    CW_SLEEP(20);
    if (rare) { /* MP3 motion 4 once, then standing */
        BoardModelMotionShiftSet(kpBowserMdl, KP_MOT_ANGRY, 0.0f, 10.0f, HU3D_MOTATTR_NONE);
        KpBowserMotWait();
        KpBowserMot(KP_MOT_IDLE, 10, TRUE);
        CW_SLEEP(10);
        CW_SLEEP(36);
    }
    KpBowserMot(KP_MOT_IDLE, 10, TRUE);
    CW_SLEEP(10);
    ChillySePlay(KP_SE_GWAHA);
    if (BoardPlayerCoinsGet(player) == 0) {
        n = KpCoinAmount(2, player);
        KpSay(0x420B, BoardPlayerGetCharMess(player), KpNum(n));
        KpStatusShow();
        KpBowserTalk();
        CW_SLEEP(14);
        KpCoinsOne(player, n);
        CW_SLEEP(30);
        KpSay(0x420C, 0, 0);
    }
    else {
        KpSay(0x420A, BoardPlayerGetCharMess(player), 0);
        KpBowserTalk();
        CW_SLEEP(14);
        i = KpRouletteRun();
        done = kpEvFunc[i]();
    }
    if (!done) {
        ChillySePlay(KP_SE_LAUGH);
        KpBowserMot(KP_MOT_LAUGH, 5, FALSE);
        kpBowserIdleAfter = FALSE;
    }
    CW_SLEEP(20);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 40);
    BoardAudSeqFadeOut(1, 1000);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    if (kpRoul.state >= 0) {
        KpRouletteKill(); /* (only if the coinless gift skipped the roulette) */
    }
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    BoardModelKill(kpBowserMdl);
    kpBowserMdl = -1;
    omDelObjEx(boardObjMan, obj);
    HuDataClose(hall);
    if (!BowserModeIsActive()) {
        HuDataDirClose(DATADIR_BKOOPA);
    }
    /* everyone stands where the event left them (Bowser Shuffle) */
    for (i = 0; i < 4; i++) {
        BoardSpacePosGet(0, GWPlayer[i].space_curr, &pos);
        BoardPlayerPosSetV(i, &pos);
    }
    for (i = 0; i < 4; i++) {
        if (i != GWSystem.player_curr) {
            BoardPlayerCornerPosSet(i);
        }
    }
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    BoardStatusShowSetAll(1);
    BoardAudSeqPause(0, 0, 1000);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* ---- Chance Time (MP3 overlay chancetime, ovl 0x6A, data dir 0x1C; MB1 Chance space) ----
 * Toad's machine: three windows (giver, receiver, prize), the turn player hits a block for each one.
 * The scene is a picture + camera under the board like the Bowser event (Mp3SceneSet). Scene units: the MP4
 * dice jump reaches a block 250 over the feet, MP3's reaches its block at 220, so one MP3 unit = CT_U. */
#define CW_FILE_CT_STAGE 58
#define CW_FILE_CT_MACHINE 59
#define CW_FILE_CT_FACE 60  /* bank = MP3 character */
#define CW_FILE_CT_PRIZE 61 /* bank = prize 0-8 */
#define CW_FILE_CT_ARROW 62
#define CW_FILE_CT_LOGO 63
#define CW_FILE_CT_COVER 64
#define CW_FILE_CT_HAKO 65
#define CW_FILE_CT_COIN 66
#define CT_U (250.0f / 220.0f)
#define CT_MUS 0x42      /* MP3 song 0x42 (stream 0x142) */
#define CT_MUS_MP4 4     /* MP4 seq if the stream is not on the disc */
#define CT_SE_START 0x4FF
#define CT_SE_MACHINE 0x500
#define CT_SE_LOGO 0x261
#define CT_SE_SPIN 0x4F9 /* + the reel's start order */
#define CT_SE_STOP 0x4FC /* + the reel's start order */
#define CT_SE_GIVE 0x109
#define CT_SE_COIN 0x106
#define CT_SE_STAR 0x11B
#define CT_SE_SHORT 0x29A
#define CT_MOT_HAPPY 12
#define CT_MOT_SAD 13

static const u8 ctPrizeTbl[3][13] = { /* D_8010FC98, row = turn tier */
    { 4, 2, 8, 3, 7, 4, 8, 2, 3, 0, 3, 5, 8 },
    { 0, 3, 6, 1, 8, 7, 2, 8, 4, 5, 0, 7, 2 },
    { 1, 7, 5, 4, 7, 1, 0, 6, 2, 0, 7, 8, 6 },
};
static const s16 ctPrize[9][2] = { /* D_8010FD68 {coins, stars} */
    { 1000, 0 }, { 30, 0 }, { 20, 0 }, { 10, 0 }, { 1, 0 }, { 0, 1000 }, { 0, 3 }, { 0, 2 }, { 0, 1 }
};
static const u16 ctMesHave[9] = { 0x1B0C, 0x1B06, 0x1B06, 0x1B06, 0x1B04, 0x1B0E, 0x1B09, 0x1B09, 0x1B09 }; /* D_8010FD8C */
static const u16 ctMesSome[9] = { 0, 0x1B07, 0x1B07, 0x1B07, 0, 0, 0x1B0A, 0x1B0A, 0x1B0A };                /* D_8010FDB0 */
static const u16 ctMesNone[9] = { 0x1B0D, 0x1B08, 0x1B08, 0x1B08, 0x1B05, 0x1B0F, 0x1B0B, 0x1B0B, 0x1B0B }; /* D_8010FDD4 */
static const float ctWinOfs[3][2] = { { -35.0f, -27.0f }, { 38.0f, -27.0f }, { 1.0f, 43.0f } }; /* window centres - machine centre */
static const float ctToadPos[7][3] = {
    { 0.0f, 80.0f, -300.0f }, { -210.0f, 0.0f, -50.0f }, { -70.0f, 0.0f, -50.0f }, { 70.0f, 0.0f, -50.0f },
    { 210.0f, 0.0f, -50.0f }, { -200.0f, 80.0f, -300.0f }, { 200.0f, 80.0f, -300.0f }
};
static s32 ctToadMotTbl[] = { CHILLY_FILE(30), CHILLY_FILE(33), -1 }; /* 1 idle, 2 the star-giving gesture */

typedef struct {
    s32 state; /* -1 covered, 4 spinning, 1 stop asked, 2 stopping, 3 stopped, 0 done */
    float speed, pos, target, accel, max;
    s32 base, count;
    s8 ent[13];
    s32 result;
    s32 started; /* start order 0-2 */
    s32 se;
    s16 grp;
    BOOL prize;
} CtReel;
static CtReel ctReel[3];
static s32 ctStarted;
static s16 ctMachine = -1, ctArrow = -1, ctCover = -1, ctLogo = -1;
static float ctMachX = 160.0f, ctMachY = -600.0f; /* the machine's centre, MP3 screen */
static BOOL ctMachOn;
static u32 ctFrame;
static s16 ctToadMdl[9];
static s16 ctHakoMdl = -1;
static float ctHakoLift;
static char ctNum[2][8];

static s32 CtMod(s32 v, s32 n)
{
    v %= n;
    return (v < 0) ? v + n : v;
}

static void CtPos(Vec *out, float x, float y, float z)
{
    out->x = x * CT_U;
    out->y = KP_OFS_Y + y * CT_U;
    out->z = z * CT_U;
}

static void CtSprMember(s16 grp, s32 m, s32 file, s32 bank, float w, float h)
{
    ANIMDATA *anim = NULL;
    s16 spr;

    BoardSpriteCreate(file, 0x5DE, &anim, &spr);
    HuSprGrpMemberSet(grp, m, spr);
    HuSprAttrSet(grp, m, HUSPR_ATTR_LINEAR);
    if (bank >= 0) {
        HuSprBankSet(grp, m, bank);
    }
    if (w > 0.0f && anim != NULL && anim->pat != NULL && anim->pat[0].sizeX > 0 && anim->pat[0].sizeY > 0) {
        /* a picture of another size (MP4 faces of guests): w x h MP3 pixels */
        HuSprScaleSet(grp, m, w * 1.8f / anim->pat[0].sizeX, h * 2.0f / anim->pat[0].sizeY);
    }
    else {
        HuSprScaleSet(grp, m, 0.9f, 1.0f); /* the MP3 pictures are stored at twice MP3's size */
    }
}

static void CtSprAt(s16 grp, s32 m, float x, float y)
{
    HuSprPosSet(grp, m, 288.0f + (x - 160.0f) * 1.8f, y * 2.0f);
}

static void CtReelCreate(s32 i)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };
    CtReel *r = &ctReel[i];
    s32 k, p, chr, row;

    memset(r, 0, sizeof(*r));
    r->state = -1;
    r->result = -1;
    r->se = -1;
    r->prize = (i == 2);
    if (r->prize) {
        row = Item3TurnTierGet();
        row = (row < 0) ? 0 : (row > 2 ? 2 : row);
        r->count = 13;
        for (k = 0; k < 13; k++) {
            r->ent[k] = ctPrizeTbl[row][k];
        }
        r->base = BoardRandMod(13);
        r->grp = HuSprGrpCreate(2);
        CtSprMember(r->grp, 0, CHILLY_FILE(CW_FILE_CT_PRIZE), 0, 0.0f, 0.0f);
        CtSprMember(r->grp, 1, CHILLY_FILE(CW_FILE_CT_PRIZE), 0, 0.0f, 0.0f);
    }
    else {
        /* the players in D_801100D0's order: the turn player first */
        r->count = 4;
        r->ent[0] = GWSystem.player_curr;
        for (p = 0, k = 1; p < 4; p++) {
            if (p != GWSystem.player_curr) {
                r->ent[k++] = p;
            }
        }
        r->base = BoardRandMod(256) & 3;
        r->grp = HuSprGrpCreate(4);
        for (p = 0; p < 4; p++) {
            chr = GWPlayer[p].character;
            if (chr >= 0 && chr < 8 && CharGuestGet(chr) == CHAR_GUEST_NONE) {
                CtSprMember(r->grp, p, CHILLY_FILE(CW_FILE_CT_FACE), mp3Chr[chr], 0.0f, 0.0f);
            }
            else { /* a guest: MP4's status face (the guest's own art through the data redirect) */
                CtSprMember(r->grp, p, DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (chr & 7)), -1, 32.0f, 32.0f);
            }
        }
    }
}

static void CtReelDraw(s32 i)
{
    CtReel *r = &ctReel[i];
    float wx = ctMachX + ctWinOfs[i][0], wy = ctMachY + ctWinOfs[i][1];
    float frac = (r->pos - 100.0f * (s32)(r->pos / 100.0f)) / 100.0f;
    s32 k = CtMod(r->base + (s32)(r->pos / 100.0f) - 2, r->count);
    s32 k1 = CtMod(k + 1, r->count);
    s32 m, m0, m1, n = r->prize ? 2 : 4;
    s16 sx = 320 + (s16)((wx - 16.0f - 160.0f) * 2.0f), sy = (s16)((wy - 16.0f) * 2.0f);

    if (r->prize) {
        m0 = 0;
        m1 = 1;
        HuSprBankSet(r->grp, 0, r->ent[k]);
        HuSprBankSet(r->grp, 1, r->ent[k1]);
    }
    else {
        m0 = r->ent[k];
        m1 = r->ent[k1];
    }
    for (m = 0; m < n; m++) {
        if (!ctMachOn || (m != m0 && m != m1) || sy < 0) {
            HuSprAttrSet(r->grp, m, HUSPR_ATTR_DISPOFF);
            continue;
        }
        HuSprAttrReset(r->grp, m, HUSPR_ATTR_DISPOFF);
        HuSprScissorSet(r->grp, m, sx, sy, 64, 64);
        CtSprAt(r->grp, m, wx, (m == m0) ? wy + frac * 32.0f : wy + (frac - 1.0f) * 32.0f);
    }
}

/* func_8010D320: one MP3 frame of a reel */
static void CtReelStep(CtReel *r)
{
    if (r->state <= 0) {
        return;
    }
    if (r->state == 4) {
        r->speed += r->accel;
        if (r->speed > r->max) {
            r->speed = r->max;
        }
    }
    else if (r->state == 1) {
        r->target = ((s32)(r->pos / 100.0f) + 1) * 100.0f;
        r->state = 2;
    }
    r->pos += r->speed;
    r->speed *= 0.98f;
    if (r->state == 2 && r->pos >= r->target) {
        r->pos = r->target;
        r->speed = 0.0f;
        r->state = 3;
    }
    if (r->pos >= 200.0f) {
        r->pos -= 200.0f;
        r->base = CtMod(r->base + 2, r->count);
    }
    if (r->state == 3) {
        r->result = r->ent[CtMod(r->base + (s32)(r->pos / 100.0f) - 2, r->count)];
        r->state = 0;
    }
}

/* func_8010D6A4 */
static void CtReelStart(s32 i)
{
    static const float accel[3] = { 10.0f, 20.0f, 40.0f };
    CtReel *r = &ctReel[i];
    s32 p, n;

    if (i < 2 && ctReel[1 - i].result >= 0) { /* the other one is decided: the three others only */
        for (p = 0, n = 0; p < 4; p++) {
            if (p != ctReel[1 - i].result) {
                r->ent[n++] = p;
            }
        }
        r->count = 3;
        r->base = CtMod(r->base, 3);
    }
    r->started = ctStarted++;
    r->accel = r->max = accel[r->started];
    r->se = ChillySePlay(CT_SE_SPIN + r->started);
    HuSprAttrSet(ctCover, i, HUSPR_ATTR_DISPOFF);
    r->state = 4;
}

/* func_8010D92C */
static void CtReelStop(s32 i)
{
    CtReel *r = &ctReel[i];

    if (r->se >= 0) {
        HuAudFXStop(r->se);
        r->se = -1;
    }
    ChillySePlay(CT_SE_STOP + r->started);
    r->state = 1;
}

static void CtObj(OMOBJ *obj)
{
    Vec pos;
    s32 i;

    if (BoardIsKill()) {
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (ctFrame++ & 1) { /* MP3 runs at 30 */
        for (i = 0; i < 3; i++) {
            CtReelStep(&ctReel[i]);
        }
    }
    for (i = 0; i < 3; i++) {
        CtReelDraw(i);
        CtSprAt(ctCover, i, ctMachX + ctWinOfs[i][0], ctMachY + ctWinOfs[i][1]);
    }
    CtSprAt(ctMachine, 0, ctMachX, ctMachY);
    CtSprAt(ctArrow, 0, ctMachX + 1.0f, ctMachY - 27.0f);
    if (ctHakoMdl >= 0) {
        CtPos(&pos, 180.0f, 220.0f + ctHakoLift, 0.0f);
        BoardModelPosSetV(ctHakoMdl, &pos);
    }
}

static void CtSay(s32 id)
{
    BoardWinCreate(2, ChillyMesGet(id), -1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* the crowd: three hops, a cheer, then they walk off toward (-400, 300) */
static void CtIntro(void)
{
    Vec pos;
    float t, dx, dz, d, s;
    s32 i, j, f;

    for (j = 0; j < 3; j++) {
        for (f = 1; f <= 9; f++) {
            for (i = 0; i < 7; i++) {
                CtPos(&pos, ctToadPos[i][0], ctToadPos[i][1] + 50.0f * sind(180.0f * f / 9.0f), ctToadPos[i][2]);
                BoardModelPosSetV(ctToadMdl[2 + i], &pos);
            }
            CW_SLEEP(1);
        }
    }
    for (i = 0; i < 7; i++) {
        BoardModelMotionShiftSet(ctToadMdl[2 + i], 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    CW_SLEEP(50);
    for (i = 0; i < 7; i++) {
        dx = -400.0f - ctToadPos[i][0];
        dz = 300.0f - ctToadPos[i][2];
        BoardModelRotYSet(ctToadMdl[2 + i], atan2d(dx, dz));
        BoardModelMotionShiftSet(ctToadMdl[2 + i], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    for (f = 1; f <= 40; f++) {
        for (i = 0; i < 7; i++) {
            dx = -400.0f - ctToadPos[i][0];
            dz = 300.0f - ctToadPos[i][2];
            d = sqrtf(dx * dx + dz * dz);
            s = (d > 0.0f) ? (f * 12.0f) / d : 1.0f;
            t = (s > 1.0f) ? 1.0f : s;
            CtPos(&pos, ctToadPos[i][0] + dx * t, ctToadPos[i][1], ctToadPos[i][2] + dz * t);
            BoardModelPosSetV(ctToadMdl[2 + i], &pos);
        }
        CW_SLEEP(1);
    }
    for (i = 0; i < 7; i++) {
        BoardModelVisibilitySet(ctToadMdl[2 + i], 0);
    }
}

/* the CHANCE TIME logo: grows in 5 MP3 frames, holds 30, shrinks and fades in 20 */
static void CtLogo(void)
{
    s32 f;

    ChillySePlay(CT_SE_LOGO);
    HuSprAttrReset(ctLogo, 0, HUSPR_ATTR_DISPOFF);
    for (f = 1; f <= 5; f++) {
        HuSprScaleSet(ctLogo, 0, 0.9f * f / 5.0f, 1.0f * f / 5.0f);
        CW_SLEEP(1);
    }
    CW_SLEEP(30);
    for (f = 19; f >= 0; f--) {
        HuSprScaleSet(ctLogo, 0, 0.9f * f / 20.0f, 1.0f * f / 20.0f);
        HuSprTPLvlSet(ctLogo, 0, f / 20.0f);
        CW_SLEEP(1);
    }
    HuSprAttrSet(ctLogo, 0, HUSPR_ATTR_DISPOFF);
}

/* func_8010C610: the machine drops in from above and settles with a small bounce */
static void CtMachineDrop(void)
{
    float top = -600.0f, v = 0.0f;
    s32 i;

    ChillySePlay(CT_SE_MACHINE);
    ctMachOn = TRUE;
    for (i = 0; i < 3; i++) {
        HuSprAttrReset(ctCover, i, HUSPR_ATTR_DISPOFF);
    }
    HuSprAttrReset(ctMachine, 0, HUSPR_ATTR_DISPOFF);
    HuSprAttrReset(ctArrow, 0, HUSPR_ATTR_DISPOFF);
    while (1) {
        v += 1.2f;
        if (v > 30.0f) {
            v = 30.0f;
        }
        top += v;
        if (top >= 25.0f) {
            top = 25.0f;
            if (v < 2.4f) {
                break;
            }
            v = -v * 0.1f;
        }
        ctMachY = top + 73.0f;
        CW_SLEEP(1);
    }
    ctMachY = 25.0f + 73.0f;
}

/* the player walks in from the right (the right Toad steps aside) and turns to the front */
static void CtWalkIn(s32 player)
{
    Vec pos;
    float x = 360.0f, tx = 200.0f, rot = -90.0f;

    BoardPlayerRotYSet(player, rot);
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    while (x > 180.0f) {
        x -= 25.0f;
        if (x < 180.0f) {
            x = 180.0f;
        }
        CtPos(&pos, x, 0.0f, -50.0f);
        BoardPlayerPosSetV(player, &pos);
        if (tx < 400.0f) {
            tx += 30.0f;
            CtPos(&pos, tx, 0.0f, -50.0f);
            BoardModelPosSetV(ctToadMdl[1], &pos);
        }
        CW_SLEEP(1);
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    while (rot < 0.0f) {
        rot += 8.0f;
        if (rot > 0.0f) {
            rot = 0.0f;
        }
        BoardPlayerRotYSet(player, rot);
        CW_SLEEP(1);
    }
    BoardModelVisibilitySet(ctToadMdl[1], 0);
}

/* one block: start the reel, wait for the hit (CPU: rand%15+15 MP3 frames), jump, stop */
static void CtBlock(s32 player, s32 reel)
{
    s32 f;

    CtReelStart(reel);
    CW_SLEEP(10);
    if (GWPlayer[player].com) {
        CW_SLEEP(BoardRandMod(15) + 15);
    }
    else {
        while (!(HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A)) {
            HuPrcVSleep();
        }
    }
    BoardPlayerDiceJumpStart(player);
    while (!BoardPlayerDiceJumpCheck(player)) {
        HuPrcVSleep();
    }
    CtReelStop(reel);
    for (f = 1; f <= 6; f++) { /* the block bumps up */
        ctHakoLift = 12.0f * sind(180.0f * f / 6.0f);
        CW_SLEEP(1);
    }
    ctHakoLift = 0.0f;
    while (GWPlayer[player].jump) {
        HuPrcVSleep();
    }
}

static s32 CtHave(s32 player, BOOL coin)
{
    return coin ? BoardPlayerCoinsGet(player) : GWStarsGet(player);
}

static void CtHaveSet(s32 player, BOOL coin, s32 v)
{
    if (coin) {
        BoardPlayerCoinsSet(player, v);
    }
    else {
        GWStarsSet(player, v);
    }
}

/* func_8010E4D0: coins (up to 20) or stars (up to 10) fly from the giver's status to the receiver's */
static void CtTransfer(s32 giver, s32 recv, BOOL coin, s32 need)
{
    Vec from, to;
    s16 grp;
    s32 have = CtHave(giver, coin), amount, n, flight, gap, per, i, t, launched = 0, landed = 0, end;
    s32 gEnd, rEnd;
    float u;

    amount = (need < have) ? need : have;
    if (amount <= 0) {
        return;
    }
    n = coin ? (amount < 20 ? amount : 20) : (amount < 10 ? amount : 10);
    flight = coin ? 20 : 40;
    gap = 20 / n;
    if (gap < 5) {
        gap = 5;
    }
    per = amount / n;
    gEnd = have - amount;
    rEnd = CtHave(recv, coin) + amount;
    BoardStatusPosGet(giver, &from);
    BoardStatusPosGet(recv, &to);
    grp = HuSprGrpCreate(n);
    for (i = 0; i < n; i++) {
        if (coin) {
            CtSprMember(grp, i, CHILLY_FILE(CW_FILE_CT_COIN), -1, 0.0f, 0.0f);
        }
        else {
            CtSprMember(grp, i, CHILLY_FILE(CW_FILE_CT_PRIZE), 5, 0.0f, 0.0f);
        }
        HuSprPriSet(grp, i, 0x5C0);
        HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
    }
    end = (n - 1) * gap + flight;
    for (t = 0; t <= end; t++) {
        for (i = 0; i < n; i++) {
            s32 t0 = i * gap;

            if (t == t0) {
                CtHaveSet(giver, coin, (CtHave(giver, coin) - per < gEnd) ? gEnd : CtHave(giver, coin) - per);
                ChillySePlay(CT_SE_GIVE);
                HuSprAttrReset(grp, i, HUSPR_ATTR_DISPOFF);
                launched++;
            }
            if (t == t0 + flight) {
                CtHaveSet(recv, coin, (CtHave(recv, coin) + per > rEnd) ? rEnd : CtHave(recv, coin) + per);
                ChillySePlay(coin ? CT_SE_COIN : CT_SE_STAR);
                HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
                landed++;
            }
            if (t >= t0 && t < t0 + flight) {
                u = (float)(t - t0) / flight;
                HuSprPosSet(grp, i, from.x + (to.x - from.x) * u, from.y + (to.y - from.y) * u - 60.0f * sind(180.0f * u));
            }
        }
        CW_SLEEP(1);
    }
    CtHaveSet(giver, coin, gEnd);
    CtHaveSet(recv, coin, rEnd);
    HuSprGrpKill(grp);
}

void ChillyChanceExec(s32 player) /* every MP3 board: Mp3ChanceExec (mp3board.h) */
{
    static const Vec eye = { 0.0f, KP_OFS_Y + 230.0f * CT_U, 1020.0f * CT_U };
    static const Vec look = { 0.0f, KP_OFS_Y + 230.0f * CT_U, 920.0f * CT_U };
    void *stage;
    OMOBJ *obj;
    Vec pos, oldPos;
    float oldRot;
    s32 order[3], v, i, giver, recv, prize, coins, stars, need, have, mes;
    s32 coin0, star0;

    BoardAudSeqPause(0, 1, 1000);
    ChillyWipe(WIPE_MODE_OUT);
    BoardStatusShowSetAll(0);
    BoardPlayerPosGet(player, &oldPos);
    oldRot = BoardPlayerRotYGet(player);
    stage = HuDataSelHeapReadNum(CHILLY_FILE(CW_FILE_CT_STAGE), HU_MEMNUM_OVL, HEAP_MODEL);
    /* D_8010FE64: which window each block decides */
    v = BoardRandMod(10) + 1;
    if (v <= 7) {
        order[0] = 2;
        order[1] = 0;
        order[2] = 1;
    }
    else if (v <= 9) {
        order[0] = 0;
        order[1] = 1;
        order[2] = 2;
    }
    else {
        order[0] = 1;
        order[1] = 0;
        order[2] = 2;
    }
    for (i = 0; i < 5; i++) {
        if (BoardRandMod(2)) {
            v = order[1];
            order[1] = order[2];
            order[2] = v;
        }
    }
    ctStarted = 0;
    ctFrame = 0;
    ctMachOn = FALSE;
    ctMachX = 160.0f;
    ctMachY = -600.0f;
    ctHakoLift = 0.0f;
    ctMachine = HuSprGrpCreate(1);
    CtSprMember(ctMachine, 0, CHILLY_FILE(CW_FILE_CT_MACHINE), -1, 0.0f, 0.0f);
    HuSprPriSet(ctMachine, 0, 0x5E0);
    HuSprAttrSet(ctMachine, 0, HUSPR_ATTR_DISPOFF);
    for (i = 0; i < 3; i++) {
        CtReelCreate(i);
    }
    ctCover = HuSprGrpCreate(3);
    for (i = 0; i < 3; i++) {
        CtSprMember(ctCover, i, CHILLY_FILE(CW_FILE_CT_COVER), -1, 0.0f, 0.0f);
        HuSprPriSet(ctCover, i, 0x5DC);
        HuSprAttrSet(ctCover, i, HUSPR_ATTR_DISPOFF);
    }
    ctArrow = HuSprGrpCreate(1);
    CtSprMember(ctArrow, 0, CHILLY_FILE(CW_FILE_CT_ARROW), -1, 0.0f, 0.0f);
    HuSprPriSet(ctArrow, 0, 0x5DC);
    HuSprAttrSet(ctArrow, 0, HUSPR_ATTR_DISPOFF);
    ctLogo = HuSprGrpCreate(1);
    CtSprMember(ctLogo, 0, CHILLY_FILE(CW_FILE_CT_LOGO), -1, 0.0f, 0.0f);
    HuSprPriSet(ctLogo, 0, 0x5D0);
    CtSprAt(ctLogo, 0, 160.0f, 120.0f);
    HuSprAttrSet(ctLogo, 0, HUSPR_ATTR_DISPOFF);
    /* Toads: 0-1 the hosts at the sides, 2-8 the crowd */
    for (i = 0; i < 9; i++) {
        ctToadMdl[i] = BoardModelCreate(CHILLY_FILE(29), ctToadMotTbl, 0);
        BoardModelMotionStart(ctToadMdl[i], 1, HU3D_MOTATTR_LOOP);
        BoardModelRotYSet(ctToadMdl[i], 0.0f);
        if (i < 2) {
            CtPos(&pos, i ? 200.0f : -200.0f, 0.0f, -50.0f);
        }
        else {
            CtPos(&pos, ctToadPos[i - 2][0], ctToadPos[i - 2][1], ctToadPos[i - 2][2]);
        }
        BoardModelPosSetV(ctToadMdl[i], &pos);
    }
    ctHakoMdl = BoardModelCreate(CHILLY_FILE(CW_FILE_CT_HAKO), NULL, 0);
    BoardModelScaleSet(ctHakoMdl, 0.7f * CT_U, 0.7f * CT_U, 0.7f * CT_U);
    CtPos(&pos, 360.0f, 0.0f, -50.0f);
    BoardPlayerPosSetV(player, &pos);
    BoardPlayerRotYSet(player, -90.0f);
    obj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, CtObj);
    CtObj(obj);
    Mp3SceneSet(stage, 30.0f, (Vec *)&eye, (Vec *)&look, 80.0f * CT_U, 8000.0f * CT_U);
    BoardMusStartFallback(1, 0x100 + CT_MUS, CT_MUS_MP4, 0x7F, 0);
    ChillySePlay(CT_SE_START);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    CtLogo();
    CtIntro();
    CtMachineDrop();
    CW_SLEEP(10);
    CtWalkIn(player);
    CtSay(0x1B00);
    for (i = 0; i < 3; i++) {
        CtSay(0x1B01 + order[i]);
        CtBlock(player, order[i]);
    }
    while (ctReel[0].result < 0 || ctReel[1].result < 0 || ctReel[2].result < 0) {
        HuPrcVSleep();
    }
    CW_SLEEP(20);
    /* func_8010E280: the results */
    giver = ctReel[0].result;
    recv = ctReel[1].result;
    prize = ctReel[2].result;
    coins = ctPrize[prize][0];
    stars = ctPrize[prize][1];
    need = coins ? coins : stars;
    have = CtHave(giver, coins != 0);
    coin0 = BoardPlayerCoinsGet(player);
    star0 = GWStarsGet(player);
    sprintf(ctNum[0], "%d", coins);
    sprintf(ctNum[1], "%d", stars);
    BoardWinCreate(2, ChillyMesGet(ctMesHave[prize]), -1);
    BoardWinInsertMesSet(BoardPlayerGetCharMess(giver), 0);
    BoardWinInsertMesSet(BoardPlayerGetCharMess(recv), 1);
    BoardWinInsertMesSet(PPC_MES_PTR(ctNum[0]), 2);
    BoardWinInsertMesSet(PPC_MES_PTR(ctNum[1]), 3);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    if (have < need) {
        mes = (have > 0) ? ctMesSome[prize] : ctMesNone[prize];
        if (mes != 0) {
            BoardWinCreate(2, ChillyMesGet(mes), -1);
            BoardWinInsertMesSet(BoardPlayerGetCharMess(giver), 0);
            BoardWinInsertMesSet(BoardPlayerGetCharMess(recv), 1);
            BoardWinInsertMesSet(PPC_MES_PTR(ctNum[0]), 2);
            BoardWinInsertMesSet(PPC_MES_PTR(ctNum[1]), 3);
            ChillySePlay(CT_SE_SHORT);
            BoardWinWait();
            BoardWinKill();
            HuPrcVSleep();
        }
    }
    BoardStatusShowSet(giver, 1);
    BoardStatusShowSet(recv, 1);
    CW_SLEEP(10);
    CW_SLEEP(40);
    CtTransfer(giver, recv, coins != 0, need);
    /* the hitter's face: one coin up = no reaction, more = happy, less = sad */
    v = BoardPlayerCoinsGet(player) - coin0;
    i = GWStarsGet(player) - star0;
    if (v == 1 && i == 0) {
    }
    else if (v > 0 || i > 0) {
        BoardPlayerMotionShiftSet(player, CT_MOT_HAPPY, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    else if (v < 0 || i < 0) {
        BoardPlayerMotionShiftSet(player, CT_MOT_SAD, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    CW_SLEEP(30);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 40);
    BoardAudSeqFadeOut(1, 1000);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        if (ctReel[i].se >= 0) {
            HuAudFXStop(ctReel[i].se);
        }
        HuSprGrpKill(ctReel[i].grp);
    }
    omDelObjEx(boardObjMan, obj);
    HuSprGrpKill(ctMachine);
    HuSprGrpKill(ctCover);
    HuSprGrpKill(ctArrow);
    HuSprGrpKill(ctLogo);
    ctMachine = ctCover = ctArrow = ctLogo = -1;
    for (i = 0; i < 9; i++) {
        BoardModelKill(ctToadMdl[i]);
        ctToadMdl[i] = -1;
    }
    BoardModelKill(ctHakoMdl);
    ctHakoMdl = -1;
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    HuDataClose(stage);
    BoardPlayerPosSetV(player, &oldPos);
    BoardPlayerRotYSet(player, oldRot);
    BoardPlayerIdleSet(player);
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    BoardStatusShowSetAll(1);
    BoardAudSeqPause(0, 0, 1000);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* Item3BoardHookSet: the Bowser Phone calls Bowser to the target (MB1Ev_ItemBowserPhone: the same koopa overlay) */
static BOOL ChillyItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        ChillyBowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static BOOL ChillyLand(s32 player, s32 space)
{
    if (ChillyLakeIs(space) && (BoardSpaceTypeGet(0, space) == 1 || BoardSpaceTypeGet(0, space) == 2)) {
        /* the space's own coins first, then the lake (MP3 event 5 runs after the landing) */
        if (BoardSpaceTypeGet(0, space) == 1) {
            if (++GWPlayer[player].blue_count > 99) {
                GWPlayer[player].blue_count = 99;
            }
            BoardLandBlueExec(player, space);
        }
        else {
            if (++GWPlayer[player].red_count > 99) {
                GWPlayer[player].red_count = 99;
            }
            BoardLandRedExec(player, space);
        }
        ChillyLakeExec(player);
        return TRUE;
    }
    switch (BoardSpaceTypeGet(0, space)) {
        case 3: /* Bowser space: MP3's own Bowser event (not in Bowser Mode, which has its own Bowser) */
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2; /* MBPlayerMasuColorSet: red */
            ChillyBowserExec(player);
            return TRUE;

        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3; /* the bank paid out on the way in (ChillyWalk) */
            return TRUE;

        case MP3_MP4TYPE_CHANCE:
            GWPlayer[player].color = 3;
            ChillyChanceExec(player);
            return TRUE;

        case MP3_MP4TYPE_ITEM:
        case MP3_MP4TYPE_GAMEGUY:
            GWPlayer[player].color = 3;
            return TRUE;
    }
    return FALSE;
}

/* MBHatenaFuncSet(MB1Ev_SnowmanStart): the Happening space rolls the snowball for free */
static s32 ChillyHappening(void)
{
    ChillySnowmanStart(GWSystem.player_curr);
    return 0;
}

static const Mp3BoardDef chillyDef = { chillyNavTbl, ChillyWalk, ChillyLand, ChillyStarNext, ChillyMoveStart };

/* ---- create / destroy ---- */
static s16 chillyStarHostMdl = -1;
static s32 chillyStarHostMotTbl[] = { CHILLY_FILE(30), -1 };

void ChillyCreate(void)
{
    BoardSpaceInit(CHILLY_FILE(0));
    Mp3BoardCreate(&chillyDef);
    chillyStarHostMdl = BoardModelCreate(CHILLY_FILE(29), chillyStarHostMotTbl, 0);
    BoardModelPosSet(chillyStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(chillyStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(ChillyHappening);
    BoardStarHostSet(chillyStarHostMdl);
    BoardBooHouseHostSet(chillyStarHostMdl);
    BoardLotteryHostSet(chillyStarHostMdl);
    BoardShopHostSet(chillyStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(372); /* Chilly Waters' own MP3 sounds (events, Bowser, Chance Time) */
    ChillySnowCreate();
    Item3BoardHookSet(ChillyItemHook);
    ChillyGateCreate();
    ChillyBankCoinCreate();
}

void ChillyDestroy(void)
{
    ChillySnowKill();
    Item3BoardHookSet(NULL);
    ChillyGateKill();
    ChillyBankCoinKill();
    Mp3BoardKill();
    if (chillyStarHostMdl != -1) {
        BoardModelKill(chillyStarHostMdl);
        chillyStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
