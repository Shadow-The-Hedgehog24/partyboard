/* Creepy Cavern (Mario Party 3 board 5, ROM overlay 0x4C = decomp overlays/w05, all asm: read with m2c 12-16) in
 * Toad's Midway Madness' slot (Kyle 2026-12-16). The picture, camera, space icons and walking rules are main.dol's
 * (board/mp3board.c); this file is the board's own part: paths, star order, Koopa Bank, Item Shops, Boo,
 * Skeleton Key gates, the Whomp King and the two Thwomp mine car lines. Bowser space and Chance Time are the
 * shared MP3 ones (mp3cw.c). Data: data/w35.bin (mp3-port/creepy-cavern/tools/make_w35.py).
 * MP3 names below: func_801XXXXX_w05 = the overlay function, GwSystem.unk3E.. = its board data. */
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
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/board/ui.h"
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
#include "game/pad.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/bowser_mode.h"
#include "string.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void CreepyCreate(void);
void CreepyDestroy(void);
void ChillyBowserExec(s32 player); /* mp3cw.c, every MP3 board */
void ChillyChanceExec(s32 player);

#define CC_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1)
#define CC_U MP3_BOARD_UNIT
#define CC_MDL (0.1f * CC_U) /* MBBackMdlScaleGet 0.1 in MP4 units */
#define CC_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2) /* MP3 runs at 30 frames a second */

/* w35.bin files (make_w35.py) */
#define CC_FILE_WHOMP 34       /* + motions 35 roll over (MP3 0), 36 lying (1), 37 lying the other way (2) */
#define CC_FILE_CAR 38         /* the Thwomp mine car waiting at a station (MP3 model 0x0D) */
#define CC_FILE_AT_LOGO 40     /* Action Time: 40 logo, 41 READY, 42 A, 43 GOOD, 44 MISS, 45 frame (as w31) */
#define CC_FILE_AT_FRAME 45
#define CC_FILE_BANK_COIN 57
#define CC_FILE_CART 67        /* the mine car on the track (MP3 model 0x4C) */
#define CC_FILE_DUST 68        /* MP3 model 0x4D */

/* MP3 sounds (MP7X MP3 banks, Item3SePlay; silent where this build's sound data lacks them) */
#define CC_SE_WHOMP_TALK 0x1AC
#define CC_SE_WHOMP_ROLL 0x1AD
#define CC_SE_CAR_CALL 0x1AE
#define CC_SE_CAR_RUN 0x1AF
#define CC_SE_CART_ROLL 0x1B0 /* func_8011A6E8: the cart rolling on the track (loops, panned with the cart) */
#define CC_SE_ITEM_GIVE 0x145
#define CC_SE_HIT 0x286   /* character call + MP3 char + 1 */
#define CC_SE_JUMP 0x3A
#define CC_SE_LAND0 0x31
#define CC_SE_LAND1 0x274

/* ---- MP3 text (dirs 0x0C Whomp King, 0x0D mine car, 0x12 Koopa Bank) ---- */
typedef struct {
    u16 id;
    const char *text;
} CreepyMes;

static const CreepyMes creepyMesTbl[] = {
#include "mp3board/cc_mes.inc"
};

static u32 CreepyMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(creepyMesTbl) / sizeof(creepyMesTbl[0])); i++) {
        if (creepyMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(creepyMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char creepyNumText[2][8];

static void CreepySay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, CreepyMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(creepyNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(creepyNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(creepyNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(creepyNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* a message with an MP3 text inserted ({0}) */
static void CreepySayText(s32 id, s32 insId)
{
    BoardWinCreate(2, CreepyMesGet(id), -1);
    BoardWinInsertMesSet(CreepyMesGet(insId), 0);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* ---- paths: MP3's chains, branch and merge events (mp3-port/creepy-cavern/tools/nav35.py, gen_nav35.py) ---- */
#include "mp3board/cc_nav.inc"

/* ---- board data (the slot's 32 bytes, cleared for a new game): 0-3 back spaces (mp3board.c), 4-5 bank coins,
   6 star index, 7 flags, 8-15 star order, 16 Whomp King side (MP3 halfword 0, GwSystem+0x3E), 17 the item he
   wants (halfword 1), 18 mine car line A at its 0x7E end (halfword 3, +0x44), 19 line B at its 0x84 end (+0x46) ---- */
#define CC_BANK_HI (GWSystem.board_data[4])
#define CC_BANK_LO (GWSystem.board_data[5])
#define CC_STAR_CUR (GWSystem.board_data[6])
#define CC_FLAGS (GWSystem.board_data[7])
#define CC_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define CC_WHOMP (GWSystem.board_data[16])
#define CC_WANT (GWSystem.board_data[17])
#define CC_CAR_A (GWSystem.board_data[18])
#define CC_CAR_B (GWSystem.board_data[19])
#define CC_FLAG_SHUFFLED 0x01
#define CC_FLAG_ROUND2 0x02
#define CC_FLAG_INIT 0x04

/* the item the Whomp King asks for (func_80118464): 60 % Skeleton Key, 20 % Mushroom, 20 % Poison Mushroom.
   CC_WANT: 0 key, 1 Mushroom, 2 Poison Mushroom (message 0x0C03 + n) */
static void CreepyWantSet(void)
{
    s32 r = BoardRandMod(10);

    CC_WANT = (r < 6) ? 0 : ((r < 8) ? 1 : 2);
}

static s32 CreepyWantItem(void)
{
    static const s8 item[3] = { ITEM3_SKELETON_KEY, ITEM3_MUSHROOM, ITEM3_POISON_MUSHROOM };

    return ITEM3_ITEM(item[CC_WANT % 3]);
}

/* MP3 func_80107780 (save init): car line B starts at its 0x84 end, the Whomp King on side 0 */
static void CreepyInit(void)
{
    if (CC_FLAGS & CC_FLAG_INIT) {
        return;
    }
    CC_FLAGS |= CC_FLAG_INIT;
    CC_WHOMP = 0;
    CC_CAR_A = 0;
    CC_CAR_B = 1;
    CreepyWantSet();
}

/* ---- star (func_801059F8 / func_80105B00): D_8011D040 order, D_8011D050 earliest place ---- */
static const u8 ccStarInit[8] = { 0, 1, 2, 3, 6, 7, 4, 5 };
static const u8 ccStarEarliest[8] = { 0, 0, 0, 0, 0, 0, 1, 1 };

static void CreepyStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = ccStarInit[i];
        cons[i] = ccStarEarliest[i];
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
        CC_STAR_ORDER(i) = order[i];
    }
}

static s32 CreepyStarNext(s32 placed)
{
    s32 last;

    CreepyInit();
    if (!(CC_FLAGS & CC_FLAG_SHUFFLED)) {
        CreepyStarShuffle();
        CC_STAR_CUR = 0;
        CC_FLAGS |= CC_FLAG_SHUFFLED;
        return CC_STAR_ORDER(0);
    }
    if (placed) {
        if (++CC_STAR_CUR >= 8) {
            last = CC_STAR_ORDER(7);
            CC_STAR_CUR = 0;
            CC_FLAGS |= CC_FLAG_ROUND2;
            CreepyStarShuffle();
            if (last == CC_STAR_ORDER(0)) {
                CC_STAR_ORDER(0) = CC_STAR_ORDER(7);
                CC_STAR_ORDER(7) = last;
            }
        }
    }
    return CC_STAR_ORDER(CC_STAR_CUR & 7);
}

/* ---- MBComTreeExec (MP3 CPU decisions, cc_com.inc: a subtree is 0xF0000000 | node index) ---- */
#include "mp3board/cc_com.inc"

static BOOL CreepyHasItem(s32 player, s32 item)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == item) {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 CreepyBoardHalf(s32 idx)
{
    switch (idx) {
        case 0: return CC_WHOMP;
        case 1: return CC_WANT;
        case 3: return CC_CAR_A;
        case 4: return CC_CAR_B;
    }
    return 0;
}

static s32 CreepyComTree(const u32 *tree)
{
    s32 turn = GWSystem.player_curr;
    s32 star = (CC_FLAGS & CC_FLAG_SHUFFLED) ? CC_STAR_ORDER(CC_STAR_CUR & 7) : -1;
    const u32 *node = tree;
    s32 pct, take, v, cmp;

    for (;; node += 3) {
        switch (node[0] >> 24) {
            case 0:
                take = TRUE;
                break;
            case 1: /* at least this many coins */
                take = BoardPlayerCoinsGet(turn) >= (s32)node[1];
                break;
            case 2: /* the star is at one of these spots */
                take = star >= 0 && (node[1] & (1 << star));
                break;
            case 3: /* steps left (mbWalkNum) */
                take = GWPlayer[turn].roll > 0 && GWPlayer[turn].roll <= 32 && (node[1] & (1 << (GWPlayer[turn].roll - 1)));
                break;
            case 4: /* board data halfword compare */
                v = CreepyBoardHalf((node[1] >> 20) & 0xFF);
                cmp = (s16)(node[1] & 0xFFFF);
                switch ((node[1] >> 16) & 0xF) {
                    case 0: take = v == cmp; break;
                    case 1: take = v != cmp; break;
                    case 2: take = v < cmp; break;
                    case 3: take = v <= cmp; break;
                    case 4: take = v > cmp; break;
                    default: take = v >= cmp; break;
                }
                break;
            case 6: /* func_80108798: the player has none of the item the Whomp King wants */
                take = !CreepyHasItem(turn, CreepyWantItem());
                break;
            case 8: /* has this MP3 item */
                take = CreepyHasItem(turn, ITEM3_ITEM(node[1]));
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
        if ((node[2] & 0xF0000000) == 0xF0000000) {
            node = tree + 3 * (node[2] & 0xFFFF) - 3;
            continue;
        }
        pct = (node[2] >> (7 * GWPlayer[turn].diff)) & 0x7F;
        if (BoardRandMod(99) < pct) {
            return (node[2] >> 28) & 1;
        }
        return ((node[2] >> 28) ^ 1) & 1;
    }
}

/* a 3-way choice window (Yes / No / View Map) with MP3's CPU answer */
static s32 CreepyChoice(s32 player, u32 mes, s32 insId, const u32 *com)
{
    s32 choice;

    while (1) {
        choice = GWPlayer[player].com ? CreepyComTree(com) : 0;
        BoardWinCreateChoice(2, mes, -1, 0);
        if (insId >= 0) {
            BoardWinInsertMesSet(CreepyMesGet(insId), 0);
        }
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
        return choice;
    }
}

/* ---- helpers ---- */
static s32 CreepySePlay(s32 mp3Se)
{
    return Item3SePlay(mp3Se, -1);
}

static s32 CreepyVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    return Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

static void CreepyVibrate(s32 player, s32 kind)
{
    static const s16 len[6] = { 0, 6, 12, 18, 24, 30 };

    omVibrate(GWPlayer[player].port, len[kind < 6 ? kind : 5], 4, 2);
}

static Vec CreepyMasuPos(s32 mp3)
{
    return BoardSpaceGet(0, MP4(mp3))->pos;
}

/* func_800ED20C(player, 8, space): turn to face a space over 8 MP3 frames */
static void CreepyFace(s32 player, s32 mp3)
{
    Vec pos, to;
    float from, diff;
    s32 i;

    BoardPlayerPosGet(player, &pos);
    to = CreepyMasuPos(mp3);
    from = BoardPlayerRotYGet(player);
    diff = atan2d(to.x - pos.x, to.z - pos.z) - from;
    while (diff > 180.0f) {
        diff -= 360.0f;
    }
    while (diff < -180.0f) {
        diff += 360.0f;
    }
    for (i = 1; i <= 16; i++) {
        BoardPlayerRotYSet(player, from + diff * i / 16.0f);
        HuPrcVSleep();
    }
}

/* MBPlayerPosMoveCreate(from, to, time): a straight move over time MP3 frames */
static void CreepyPlayerMoveTime(s32 player, Vec *to, s32 mp3Frames)
{
    Vec from, pos;
    s32 i, n = mp3Frames * 2;

    BoardPlayerPosGet(player, &from);
    for (i = 1; i <= n; i++) {
        pos.x = from.x + (to->x - from.x) * i / n;
        pos.y = from.y + (to->y - from.y) * i / n;
        pos.z = from.z + (to->z - from.z) * i / n;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
}

static void CreepyWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* put a player on a space as if he had walked there from back (MP3 MBMoveNextMasuSet + position) */
static void CreepyPlayerPlace(s32 player, s32 mp3, s32 mp3Back)
{
    Vec pos = CreepyMasuPos(mp3);

    BoardPlayerPosSetV(player, &pos);
    GWPlayer[player].space_prev = MP4(mp3Back);
    GWPlayer[player].space_curr = MP4(mp3);
    Mp3NavBackSet(player, MP4(mp3Back));
    Mp3NavApply(MP4(mp3), MP4(mp3Back));
}

/* ---- Koopa Bank (MB1Ev_BankMasu copy at 0x21 / 0x45; coins on 0x78 / 0x7A, func_801080F0) ---- */
static const s16 ccBankMasu[2] = { 0x78, 0x7A };
static const float ccBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float ccBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 ccBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 CreepyBankGet(void)
{
    return (CC_BANK_HI << 8) | CC_BANK_LO;
}

static void CreepyBankCoinHide(void)
{
    s32 count = (CreepyBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (ccBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(ccBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void CreepyBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    CC_BANK_HI = (u8)(coins >> 8);
    CC_BANK_LO = (u8)coins;
    CreepyBankCoinHide();
}

static void CreepyBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        ccBankCoinMdl[i] = BoardModelCreate(CC_FILE(CC_FILE_BANK_COIN), NULL, 1);
        pos = CreepyMasuPos(ccBankMasu[i / 5]);
        BoardModelPosSet(ccBankCoinMdl[i], pos.x + ccBankCoinOfs[slot][0] * CC_U, pos.y + ccBankCoinOfs[slot][1] * CC_U,
            pos.z + ccBankCoinOfs[slot][2] * CC_U);
        BoardModelRotSet(ccBankCoinMdl[i], ccBankCoinRot[slot][0], 0.0f, ccBankCoinRot[slot][1]);
        BoardModelScaleSet(ccBankCoinMdl[i], CC_MDL, CC_MDL, CC_MDL);
    }
    CreepyBankCoinHide();
}

static void CreepyBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (ccBankCoinMdl[i] >= 0) {
            BoardModelKill(ccBankCoinMdl[i]);
            ccBankCoinMdl[i] = -1;
        }
    }
}

static void CreepyBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = CreepyBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            CreepySay(0x1201, coins, bank + coins);
            CreepyBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            CreepySay(0x1202, bank, -1);
        }
        else {
            CreepySay(0x1200, bank + 5, -1);
            CreepyBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        CreepySay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        CreepyBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(30);
    }
    else {
        CreepySay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates (func_80109270 at 0x73 / 0x87; gate models func_801082C4 on 0x75 / 0x89 facing
   0x73 -> 0x74 and 0x87 -> 0x88; the model is data/mp3item.bin's Creepy Cavern gate, item3gate.c kind 4) ---- */
#define CC_GATE_KIND 4
#define CC_GATE_OPEN 75.0f
static const s16 ccGateMasu[2] = { 0x75, 0x89 };
static const s16 ccGateDir[2][2] = { { 0x73, 0x74 }, { 0x87, 0x88 } };
static const float ccGateDoorX[2] = { -175.0f, 175.0f };
static s16 ccGateMdl[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };
static float ccGateYaw[2];
static float ccGateAng[2];

static void CreepyGateDoorsSet(s32 g)
{
    float s = sind(ccGateYaw[g]);
    float c = cosd(ccGateYaw[g]);
    float x;
    Vec pos = CreepyMasuPos(ccGateMasu[g]);
    s32 d;

    for (d = 0; d < 2; d++) {
        x = ccGateDoorX[d] * CC_MDL;
        BoardModelPosSet(ccGateMdl[g][1 + d], pos.x + x * c, pos.y, pos.z - x * s);
        BoardModelRotSet(ccGateMdl[g][1 + d], 0.0f,
            ccGateYaw[g] + ((ccGateDoorX[d] < 0.0f) ? -1.0f : 1.0f) * CC_GATE_OPEN * ccGateAng[g], 0.0f);
    }
}

static void CreepyGateCreate(void)
{
    Vec pos, a, b;
    s32 g, d;

    if (!Item3On() || Item3FileCount() < ITEM3_FILE_GATE + 3 * CC_GATE_KIND + 3) {
        return;
    }
    for (g = 0; g < 2; g++) {
        a = CreepyMasuPos(ccGateDir[g][0]);
        b = CreepyMasuPos(ccGateDir[g][1]);
        ccGateYaw[g] = 90.0f - atan2d(b.z - a.z, b.x - a.x);
        ccGateAng[g] = 0.0f;
        pos = CreepyMasuPos(ccGateMasu[g]);
        for (d = 0; d < 3; d++) {
            ccGateMdl[g][d] = BoardModelCreate(Item3DataNum(ITEM3_FILE_GATE + 3 * CC_GATE_KIND + d), NULL, 0);
            BoardModelScaleSet(ccGateMdl[g][d], CC_MDL, CC_MDL, CC_MDL);
        }
        BoardModelPosSetV(ccGateMdl[g][0], &pos);
        BoardModelRotSet(ccGateMdl[g][0], 0.0f, ccGateYaw[g], 0.0f);
        CreepyGateDoorsSet(g);
    }
}

static void CreepyGateKill(void)
{
    s32 g, d;

    for (g = 0; g < 2; g++) {
        for (d = 0; d < 3; d++) {
            if (ccGateMdl[g][d] >= 0) {
                BoardModelKill(ccGateMdl[g][d]);
                ccGateMdl[g][d] = -1;
            }
        }
    }
}

static void CreepyGateOpenProc(void)
{
    s32 g = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 t;

    for (t = 1; t <= 30; t++) {
        ccGateAng[g] = t / 30.0f;
        CreepyGateDoorsSet(g);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

/* func_801084EC: the gate's open motion */
static void CreepyGateOpen(s32 g)
{
    HUPROCESS *proc;

    if (ccGateMdl[g][0] < 0) {
        return;
    }
    proc = HuPrcCreate(CreepyGateOpenProc, 0x2004, 0x1000, 0);
    proc->user_data = (void *)(intptr_t)(g);
}

static void CreepyGateShut(void)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (ccGateMdl[g][0] >= 0 && ccGateAng[g] != 0.0f) {
            ccGateAng[g] = 0.0f;
            CreepyGateDoorsSet(g);
        }
    }
}

/* at 0x73 / 0x87 not coming out of the gate: open it with a key, else back the way (7,0) / (13,0) reversed */
static void CreepyGateExec(s32 player, s32 mp3)
{
    s32 g = (mp3 == 0x73) ? 0 : 1;
    s32 next;

    if (CreepyHasItem(player, ITEM3_ITEM(ITEM3_SKELETON_KEY)) && Item3GateKeyAsk(player)) {
        next = MP4(ccGateMasu[g]);
        CreepyGateOpen(g);
    }
    else {
        next = MP4(g == 0 ? 0x2A : 0x61);
    }
    Mp3NavLinksSet(MP4(mp3), 1, &next);
}

/* ---- the Whomp King (func_80118E2C: model 0x0B = 0x0A/0xCE scale 2.5 on 0x62, motion 1 lying on side 1, 2 on side 0;
   func_801184C0: he blocks 0x03 / 0x8E on side 0, 0x7C / 0x81 on side 1, and moves for the item he wants) ---- */
static s16 ccWhompMdl = -1;
static s32 ccWhompMotTbl[] = { CC_FILE(35), CC_FILE(36), CC_FILE(37), -1 };
#define CC_WHOMP_MOT(mp3Mot) ((mp3Mot) + 1)

static void CreepyWhompIdle(void)
{
    BoardModelMotionStart(ccWhompMdl, CC_WHOMP_MOT(CC_WHOMP ? 1 : 2), HU3D_MOTATTR_LOOP);
}

static void CreepyWhompCreate(void)
{
    Vec pos = CreepyMasuPos(0x62);

    ccWhompMdl = BoardModelCreate(CC_FILE(CC_FILE_WHOMP), ccWhompMotTbl, 0);
    BoardModelPosSetV(ccWhompMdl, &pos);
    BoardModelScaleSet(ccWhompMdl, 2.5f * CC_MDL, 2.5f * CC_MDL, 2.5f * CC_MDL);
    /* func_80118E2C: rot = MP3 direction vector (-1, 0, 0) = yaw -90: his roll runs along x between the two paths */
    BoardModelRotSet(ccWhompMdl, 0.0f, -90.0f, 0.0f);
    CreepyWhompIdle();
}

static void CreepyWhompKill(void)
{
    if (ccWhompMdl >= 0) {
        BoardModelKill(ccWhompMdl);
        ccWhompMdl = -1;
    }
}

/* func_80118CF8: three dust clouds where he lands */
static void CreepyDustProc(void)
{
    s32 n = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    Vec pos = CreepyMasuPos(0x62);
    s16 mdl;
    s32 t;

    if (n == 0) {
        pos.z -= 30.0f * CC_U;
        CC_SLEEP(2);
    }
    else if (n == 1) {
        pos.x += 20.0f * CC_U;
        pos.z += 30.0f * CC_U;
    }
    else {
        pos.x -= 15.0f * CC_U;
        pos.z += 40.0f * CC_U;
        CC_SLEEP(5);
    }
    mdl = BoardModelCreate(CC_FILE(CC_FILE_DUST), NULL, 0);
    BoardModelPosSetV(mdl, &pos);
    for (t = 0; t < 30; t++) { /* func_800EE688 / 6C0: grows and fades */
        BoardModelScaleSet(mdl, CC_MDL * (1.0f + t / 15.0f), CC_MDL * (1.0f + t / 15.0f), CC_MDL * (1.0f + t / 15.0f));
        BoardModelAlphaSet(mdl, (u8)(255 - t * 8));
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    HuPrcEnd();
}

/* the roll over (func_80118E2C when D_8011D0CC is set): motion 0 forward from side 1 to 0, backward from 0 to 1 */
static void CreepyWhompRoll(s32 player)
{
    HUPROCESS *proc;
    s32 i;
    float shake;
    Vec pos = CreepyMasuPos(0x62), cam;

    CreepySePlay(CC_SE_WHOMP_TALK);
    BoardModelMotionStart(ccWhompMdl, CC_WHOMP_MOT(0), HU3D_MOTATTR_NONE);
    if (CC_WHOMP) {
        BoardModelMotionSpeedSet(ccWhompMdl, 1.0f);
        BoardModelMotionTimeSet(ccWhompMdl, 0.0f);
    }
    else {
        BoardModelMotionTimeSet(ccWhompMdl, BoardModelMotionMaxTimeGet(ccWhompMdl));
        BoardModelMotionSpeedSet(ccWhompMdl, -1.0f);
    }
    for (i = 0; i < 120 * 2; i++) {
        HuPrcVSleep();
        if (CC_WHOMP ? BoardModelMotionEndCheck(ccWhompMdl) : BoardModelMotionTimeGet(ccWhompMdl) <= 0.0f) {
            break;
        }
    }
    BoardModelMotionSpeedSet(ccWhompMdl, 1.0f);
    CC_WHOMP = !CC_WHOMP;
    CreepySePlay(CC_SE_WHOMP_ROLL);
    for (i = 0; i < 3; i++) {
        proc = HuPrcCreate(CreepyDustProc, 0x2004, 0x1000, 0);
        proc->user_data = (void *)(intptr_t)(i);
    }
    CreepyVibrate(player, 3);
    cam = pos;
    for (shake = 0.0f; shake < 900.0f; shake += 45.0f) { /* the camera shakes 10 MP3 frames */
        cam.z = pos.z + sind(shake) * 3.0f * CC_U;
        BoardCameraTargetSpaceSet(MP4(0x62));
        BoardCameraOffsetSet(0.0f, 0.0f, cam.z - pos.z);
        HuPrcVSleep();
    }
    BoardCameraOffsetSet(0.0f, 0.0f, 0.0f);
    CreepyWhompIdle();
}

/* is the Whomp King in the way at this space for a walker coming from back (func_801184C0's entry checks) */
static BOOL CreepyWhompBlocks(s32 mp3)
{
    switch (mp3) {
        case 0x03:
        case 0x8E:
            return CC_WHOMP == 0;
        case 0x7C:
        case 0x81:
            return CC_WHOMP != 0;
    }
    return FALSE;
}

/* func_801184C0: he asks for his item; TRUE = he moved out of the way */
static BOOL CreepyWhompExec(s32 player, s32 mp3)
{
    static const u32 *com[4] = { ccComWhomp03, ccComWhomp8E, ccComWhomp7C, ccComWhomp81 };
    s32 which = (mp3 == 0x03) ? 0 : ((mp3 == 0x8E) ? 1 : ((mp3 == 0x7C) ? 2 : 3));
    s32 item = CreepyWantItem();
    s32 i, choice;
    BOOL moved = FALSE;

    BoardPlayerIdleSet(player);
    CreepyFace(player, (mp3 == 0x8E || mp3 == 0x03) ? 0x8D : 0x8B);
    HuPrcSleep(16);
    CreepySePlay(CC_SE_WHOMP_TALK);
    if (CreepyHasItem(player, item)) {
        CreepySay(0xC01, -1, -1);
        choice = CreepyChoice(player, CreepyMesGet(0xC02), 0xC03 + CC_WANT, com[which]);
        if (choice == 0) {
            CC_SLEEP(20);
            /* MP3 MBItemRemove: drop the item, close the gap (no MP4 sound) */
            for (i = 0; i < 3; i++) {
                if (GWPlayer[player].items[i] == item) {
                    break;
                }
            }
            for (; i < 2; i++) {
                GWPlayer[player].items[i] = GWPlayer[player].items[i + 1];
            }
            if (i == 2) {
                GWPlayer[player].items[2] = -1;
            }
            BoardItemStatusKill(player);
            CreepySePlay(CC_SE_ITEM_GIVE);
            CC_SLEEP(30);
            CreepySay(0xC06, -1, -1);
            CreepyWhompRoll(player);
            CreepyWantSet();
            moved = TRUE;
        }
        else {
            CreepySay(0xC07, -1, -1);
        }
    }
    else {
        CreepySayText(0xC08, 0xC03 + CC_WANT);
    }
    BoardCameraTargetPlayerSet(player);
    CC_SLEEP(10);
    return moved;
}

/* the walk past the Whomp King's spots: links for this step (func_801184C0's ways on) */
static void CreepyWhompWalk(s32 player, s32 mp3, s32 back)
{
    s32 next[2];
    BOOL pass;

    if (!CreepyWhompBlocks(mp3)) {
        if (mp3 == 0x81) { /* he is not there: on towards 0x8B */
            next[0] = MP4(0x8B);
            Mp3NavLinksSet(MP4(mp3), 1, next);
        }
        return; /* 0x03: walk on; 0x8E / 0x7C: the junction as it is */
    }
    pass = CreepyWhompExec(player, mp3);
    switch (mp3) {
        case 0x03:
            if (!pass) {
                next[0] = MP4(0x04); /* (14,3) */
                Mp3NavLinksSet(MP4(mp3), 1, next);
            }
            break;
        case 0x81:
            next[0] = MP4(pass ? 0x8B : 0x4E); /* (15,6) reversed / (16,1) */
            Mp3NavLinksSet(MP4(mp3), 1, next);
            break;
        case 0x8E:
            if (!pass) {
                next[0] = MP4(back == MP4(0x02) ? 0x22 : 0x02); /* (4,0) / (3,3) reversed */
                Mp3NavLinksSet(MP4(mp3), 1, next);
            }
            break;
        case 0x7C:
            if (!pass) {
                next[0] = MP4(back == MP4(0x4C) ? 0x59 : 0x4C); /* (12,0) / (15,3) reversed */
                Mp3NavLinksSet(MP4(mp3), 1, next);
            }
            break;
    }
}

/* ---- the Thwomp mine cars (func_801191C0: model 0x0D on 0x97 / 0x7F (line A), 0x71 / 0x85 (line B);
   func_8011AEA4: ride for 5 coins from the station where the car waits, jump on at the right time) ---- */
static s16 ccCarMdl[2] = { -1, -1 }; /* D_801207C4 line A, D_801207C8 line B */
static s16 ccCartMdl = -1;           /* D_801207CC: the car on the track */
static float ccCartX0, ccCartX1;     /* track ends for the rolling sound's pan */

/* MP3 func_8011A6E8: the rolling sound follows the cart, pan 32 at its start .. 96 at its end, stops with it */
static void CreepyCartSndProc(void)
{
    s32 se = CreepySePlay(CC_SE_CART_ROLL);
    Vec p;
    float d, x;

    while (ccCartMdl >= 0) {
        if (se >= 0) {
            BoardModelPosGet(ccCartMdl, &p);
            d = ccCartX1 - ccCartX0;
            if (d < 0.0f) {
                d = -d;
            }
            if (d < 1.0f) {
                d = 1.0f;
            }
            x = p.x - ccCartX0;
            if (x < 0.0f) {
                x = -x;
            }
            HuAudFXPanning(se, (s16)((x * 64.0f) / d + 32.0f));
        }
        HuPrcVSleep();
    }
    if (se >= 0) {
        HuAudFXStop(se);
    }
    HuPrcEnd();
}

static void CreepyCartSndStart(float x0, float x1)
{
    ccCartX0 = x0;
    ccCartX1 = x1;
    HuPrcChildCreate(CreepyCartSndProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
}
static s32 ccCarState[4];            /* D_801207B0: Action Time panel per player (0 off, 1 READY, 2 A, 3 GOOD, 4 MISS) */
static BOOL ccActionDone;
static BOOL ccJumped;                /* D_801207C0 */

/* stations by MP3 car index s3 (0: 0x96 -> 0x7E, 1: 0x7E -> 0x96, 2: 0x70 -> 0x84, 3: 0x84 -> 0x70) */
typedef struct {
    s16 station, look, carAt, board; /* the arrow space, where the waiting car stands, the boarding spot */
    s16 trackFrom, trackTo;          /* the car's run on the hidden track (0x8F-0x92) */
    s16 destStation, destCar;        /* where it arrives */
    s16 destSpace, destBack;         /* the player walks on from here (MP3 chain place set after the ride) */
    s16 sweepEnd, sweepTo;           /* players on the track are pushed along to here (func_801192AC) */
} CreepyCarDef;

static const CreepyCarDef ccCarDef[4] = {
    { 0x96, 0x97, 0x97, 0x6E, 0x92, 0x91, 0x7E, 0x7F, 0x7E, 0x7D, 0x35, 0x36 },
    { 0x7E, 0x7F, 0x7F, 0x80, 0x91, 0x92, 0x96, 0x97, 0x96, 0x1D, 0x1A, 0x1B },
    { 0x70, 0x71, 0x71, 0x72, 0x90, 0x8F, 0x84, 0x85, 0x84, 0x82, 0x82, 0x43 },
    { 0x84, 0x85, 0x85, 0x86, 0x8F, 0x90, 0x70, 0x71, 0x70, 0x26, 0x6F, 0x11 },
};

/* D_8011EE88..: the track spaces a car sweeps, by s3 */
static const s16 ccTrack0[] = { 0x1A, 0x95, 0x1D, 0x96, 0x1E, 0x1F, 0x20, 0x4D, 0x51, 0x57, 0x56, 0x55, 0x54, 0x7E, 0x7D, 0x35, -1 };
static const s16 ccTrack1[] = { 0x35, 0x7D, 0x7E, 0x54, 0x55, 0x56, 0x57, 0x51, 0x4D, 0x20, 0x1F, 0x1E, 0x96, 0x1D, 0x95, 0x1A, -1 };
static const s16 ccTrack2[] = { 0x10, 0x25, 0x6F, 0x26, 0x70, 0x27, 0x28, 0x29, 0x05, 0x4B, 0x60, 0x5F, 0x5E, 0x84, 0x82, -1 };
static const s16 ccTrack3[] = { 0x40, 0x41, 0x82, 0x84, 0x5E, 0x5F, 0x60, 0x4B, 0x05, 0x29, 0x28, 0x27, 0x70, 0x26, 0x6F, -1 };
static const s16 *ccTrack[4] = { ccTrack0, ccTrack1, ccTrack2, ccTrack3 };

static s32 CreepyCarLine(s32 s3)
{
    return s3 >> 1;
}

static void CreepyCarCreate(void)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 2; i++) {
        ccCarMdl[i] = BoardModelCreate(CC_FILE(CC_FILE_CAR), NULL, 0);
        if (i == 0) {
            pos = CreepyMasuPos(CC_CAR_A ? 0x7F : 0x97);
        }
        else {
            pos = CreepyMasuPos(CC_CAR_B ? 0x85 : 0x71);
        }
        BoardModelPosSetV(ccCarMdl[i], &pos);
        BoardModelScaleSet(ccCarMdl[i], 1.3f * CC_MDL, 1.3f * CC_MDL, 1.3f * CC_MDL);
    }
}

static void CreepyCarKill(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (ccCarMdl[i] >= 0) {
            BoardModelKill(ccCarMdl[i]);
            ccCarMdl[i] = -1;
        }
    }
    if (ccCartMdl >= 0) {
        BoardModelKill(ccCartMdl);
        ccCartMdl = -1;
    }
}

/* the car is at this station (func_8011BB74) */
static s32 CreepyCarAt(s32 mp3)
{
    switch (mp3) {
        case 0x96: return CC_CAR_A == 0 ? 0 : -1;
        case 0x7E: return CC_CAR_A != 0 ? 1 : -1;
        case 0x70: return CC_CAR_B == 0 ? 2 : -1;
        case 0x84: return CC_CAR_B != 0 ? 3 : -1;
    }
    return -1;
}

/* func_800ED5E0: a model moves to a point at speed MP3 units a MP3 frame */
static BOOL CreepyModelStep(s16 mdl, Vec *to, float speed)
{
    Vec pos;
    float dx, dz, len, step = speed * CC_U * 0.5f;

    BoardModelPosGet(mdl, &pos);
    dx = to->x - pos.x;
    dz = to->z - pos.z;
    len = sqrtf(dx * dx + dz * dz);
    if (len <= step) {
        BoardModelPosSetV(mdl, to);
        return TRUE;
    }
    pos.x += dx / len * step;
    pos.z += dz / len * step;
    BoardModelPosSetV(mdl, &pos);
    return FALSE;
}

/* func_801192AC: a player on the car's track is run over and pushed to the track's end (sweepTo) */
static s32 ccRiders;                 /* players still being carried by the cart */
static BOOL ccCartEnd;               /* the cart reached its track end */

/* func_8011AD34: players already standing at the sweep spot (they take the first offsets) */
static s32 CreepySweepBase(s32 s3)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == MP4(ccCarDef[s3].sweepTo)) {
            n++;
        }
    }
    return n;
}

/* func_801192AC: the cart reaches a player on its track (30 + 20 * order MP3 units): he hops on, rides it to the
   track end (sweepEnd) and hops off at the sweep spot (sweepTo + D_8011EF38 offset) */
static void CreepyRiderProc(void)
{
    static const float ofs[6][2] = { { 0.0f, 0.0f }, { -10.0f, 0.0f }, { 10.0f, 0.0f }, { 0.0f, -10.0f }, { 0.0f, 0.0f }, { -10.0f, 0.0f } };
    u32 ud = (u32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 i = ud & 0xF, n = (ud >> 4) & 0xF, s3 = (ud >> 8) & 0xF, slot = (ud >> 12) & 0xF;
    const CreepyCarDef *d = &ccCarDef[s3];
    Vec pos, cart, to, end = CreepyMasuPos(d->sweepEnd);
    float dx, dz, y, vy, ground, t;
    BOOL plus;
    s32 k;

    BoardPlayerPosGet(i, &pos);
    ground = pos.y;
    while (ccCartMdl < 0 && !ccCartEnd) {
        HuPrcVSleep();
    }
    while (ccCartMdl >= 0 && !ccCartEnd) {
        BoardModelPosGet(ccCartMdl, &cart);
        dx = cart.x - pos.x;
        dz = cart.z - pos.z;
        if (sqrtf(dx * dx + dz * dz) <= (30.0f + 20.0f * n) * CC_U) {
            break;
        }
        HuPrcVSleep();
    }
    CreepyVoicePlay(i, CC_SE_HIT);
    CreepyVibrate(i, 5);
    if (ccCartMdl >= 0 && !ccCartEnd) {
        /* hop on (as the station ride: vy 10, gravity 2 a MP3 frame, lands 7.5 up) */
        BoardModelPosGet(ccCartMdl, &cart);
        plus = end.x > cart.x;
        BoardPlayerRotYSet(i, plus ? 90.0f : -90.0f);
        CreepyVoicePlay(i, CC_SE_JUMP);
        BoardPlayerMotionStart(i, 3, 0);
        for (y = 0.0f, vy = 10.0f, t = 0.0f; ccCartMdl >= 0; vy -= 2.0f) {
            y += vy * 0.5f;
            t += 0.1f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            BoardModelPosGet(ccCartMdl, &cart);
            BoardPlayerPosSet(i, pos.x + (cart.x - pos.x) * t, ground + y * CC_U, pos.z + (cart.z - pos.z) * t);
            HuPrcVSleep();
            if (vy < 0.0f && y <= 7.5f && t >= 1.0f) {
                break;
            }
        }
        CreepyVoicePlay(i, CC_SE_LAND0);
        BoardPlayerIdleSet(i);
        /* ride until the cart passes the track end */
        while (ccCartMdl >= 0 && !ccCartEnd) {
            BoardModelPosGet(ccCartMdl, &cart);
            BoardPlayerPosSet(i, cart.x, ground + 7.5f * CC_U, cart.z);
            if (plus ? (cart.x >= end.x) : (cart.x <= end.x)) {
                break;
            }
            HuPrcVSleep();
        }
    }
    /* hop off to the sweep spot */
    BoardPlayerPosGet(i, &pos);
    to = CreepyMasuPos(d->sweepTo);
    to.x += ofs[slot % 6][0] * CC_U;
    to.z += ofs[slot % 6][1] * CC_U;
    BoardPlayerRotYSet(i, atan2d(to.x - pos.x, to.z - pos.z));
    BoardPlayerMotionStart(i, 3, 0);
    for (k = 1; k <= 20; k++) {
        t = k / 20.0f;
        BoardPlayerPosSet(i, pos.x + (to.x - pos.x) * t, pos.y + (to.y - pos.y) * t + sind(t * 180.0f) * 15.0f * CC_U,
                          pos.z + (to.z - pos.z) * t);
        HuPrcVSleep();
    }
    CreepyVoicePlay(i, CC_SE_LAND0);
    BoardPlayerIdleSet(i);
    BoardPlayerRotYSet(i, 0.0f);
    GWPlayer[i].space_curr = MP4(d->sweepTo);
    GWPlayer[i].space_prev = MP4(d->sweepEnd);
    Mp3NavBackSet(i, MP4(d->sweepEnd));
    ccRiders--;
    HuPrcEnd();
}

/* func_8011ABEC: everyone on the car's track (but the turn's player when skipTurn) is picked up by the cart.
   ride FALSE: no cart on screen (behind a wipe), they are put at the sweep spot at once */
static void CreepySweep(s32 s3, BOOL skipTurn, BOOL ride)
{
    static const float ofs[6][2] = { { 0.0f, 0.0f }, { -10.0f, 0.0f }, { 10.0f, 0.0f }, { 0.0f, -10.0f }, { 0.0f, 0.0f }, { -10.0f, 0.0f } };
    const s16 *t;
    s32 i, n = 0, base = CreepySweepBase(s3);
    Vec to;
    HUPROCESS *proc;
    const CreepyCarDef *d = &ccCarDef[s3];

    ccCartEnd = FALSE;
    for (t = ccTrack[s3]; *t != -1; t++) {
        for (i = 0; i < 4; i++) {
            if (skipTurn && i == GWSystem.player_curr) {
                continue;
            }
            if (GWPlayer[i].space_curr != MP4(*t)) {
                continue;
            }
            if (ride) {
                ccRiders++;
                proc = HuPrcChildCreate(CreepyRiderProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
                proc->user_data = (void *)(intptr_t)((i | (n << 4) | (s3 << 8) | (((base + n) % 6) << 12)));
            }
            else {
                to = CreepyMasuPos(d->sweepTo);
                to.x += ofs[(base + n) % 6][0] * CC_U;
                to.z += ofs[(base + n) % 6][1] * CC_U;
                BoardPlayerPosSetV(i, &to);
                GWPlayer[i].space_curr = MP4(d->sweepTo);
                GWPlayer[i].space_prev = MP4(d->sweepEnd);
                Mp3NavBackSet(i, MP4(d->sweepEnd));
            }
            n++;
        }
    }
}

static void CreepySweepWait(void)
{
    ccCartEnd = TRUE;
    while (ccRiders > 0) {
        HuPrcVSleep();
    }
}

/* Action Time panels (as Chilly Waters' Snowman, MP3 sprites 0x13/0xF7-0xFC) */
static void CreepyActionTimeProc(void)
{
    static const char help[] = M3G_A "\x85\x85\x85Jump";
    s16 logo, panel, spr, win;
    ANIMDATA *anim;
    float ang, size[2];
    s32 laps, half, k, st, player = GWSystem.player_curr;

    logo = HuSprGrpCreate(1);
    BoardSpriteCreate(CC_FILE(CC_FILE_AT_LOGO), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(logo, 0, spr);
    HuSprAttrSet(logo, 0, HUSPR_ATTR_LINEAR);
    HuSprGrpPosSet(logo, 288.0f, 180.0f);
    for (ang = 0.0f, laps = 0, half = 0; laps < 2;) {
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
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
    win = HuWinCreate(288.0f - size[0] / 2, 320.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    panel = HuSprGrpCreate(6);
    BoardSpriteCreate(CC_FILE(CC_FILE_AT_FRAME), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(panel, 0, spr);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + GWPlayer[player].character), 0x5D8, &anim, &spr);
    HuSprGrpMemberSet(panel, 1, spr);
    HuSprPosSet(panel, 1, 0.0f, -18.0f);
    if (anim && anim->bmp && anim->bmp->sizeX > 0) {
        HuSprScaleSet(panel, 1, 36.0f / anim->bmp->sizeX, 36.0f / anim->bmp->sizeX);
    }
    for (k = 0; k < 4; k++) {
        BoardSpriteCreate(CC_FILE(CC_FILE_AT_LOGO + 1 + k), 0x5D8, NULL, &spr);
        HuSprGrpMemberSet(panel, 2 + k, spr);
        HuSprPosSet(panel, 2 + k, 0.0f, 18.0f);
        HuSprAttrSet(panel, 2 + k, HUSPR_ATTR_DISPOFF);
    }
    HuSprGrpPosSet(panel, 55.0f * 2.0f + player * 140.0f, 400.0f);
    CC_SLEEP(20);
    HuSprGrpKill(logo);
    ccActionDone = TRUE;
    while (1) {
        st = ccCarState[player];
        if (st < 0 || st > 4) {
            break;
        }
        for (k = 2; k < 6; k++) {
            if (k == st + 1) {
                HuSprAttrReset(panel, k, HUSPR_ATTR_DISPOFF);
            }
            else {
                HuSprAttrSet(panel, k, HUSPR_ATTR_DISPOFF);
            }
        }
        HuPrcVSleep();
    }
    HuWinKill(win);
    HuSprGrpKill(panel);
    HuPrcEnd();
}

/* func_8011AEA4: the ride */
static void CreepyCarExec(s32 player, s32 mp3)
{
    static const u32 *com[4] = { ccComCar96, ccComCar7E, ccComCar70, ccComCar84 };
    s32 s3 = CreepyCarAt(mp3);
    const CreepyCarDef *d;
    s16 car;
    s32 choice, pressed = 0, line;
    float dist, y, vy;
    Vec pos, to, carPos;
    BOOL dirPlus;

    if (s3 < 0) {
        return;
    }
    d = &ccCarDef[s3];
    line = CreepyCarLine(s3);
    car = ccCarMdl[line];
    BoardPlayerIdleSet(player);
    CreepyFace(player, d->look);
    CC_SLEEP(8);
    CreepySePlay(CC_SE_CAR_CALL);
    if (BoardPlayerCoinsGet(player) < 5) {
        CreepySay(0xD01, -1, -1);
        BoardCameraTargetPlayerSet(player);
        return;
    }
    choice = CreepyChoice(player, CreepyMesGet(0xD00), -1, com[s3]);
    if (choice != 0) {
        CreepySay(0xD02, -1, -1);
        return;
    }
    BoardPlayerCoinsAdd(player, -5);
    HuAudFXPlay(14);
    CC_SLEEP(30);
    CreepySay(0xD03, -1, -1);
    BoardStatusShowSetAll(0);
    Mp3ViewZoomMotWait(1.2f);
    /* the waiting car rolls back to its boarding spot, the player steps up to the station */
    to = CreepyMasuPos(d->board);
    pos = CreepyMasuPos(d->station);
    while (!CreepyModelStep(car, &to, 1.0f)) {
        HuPrcVSleep();
    }
    CreepySePlay(CC_SE_CAR_CALL);
    CreepySePlay(CC_SE_CAR_RUN);
    for (choice = 0; choice < 4; choice++) {
        ccCarState[choice] = 0;
    }
    ccCarState[player] = 1;
    ccActionDone = FALSE;
    HuPrcChildCreate(CreepyActionTimeProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
    while (!ccActionDone) {
        HuPrcVSleep();
    }
    /* the car on the track (model 0x4C) comes along the line past the station */
    CreepySweep(s3, TRUE, TRUE);
    ccCartMdl = BoardModelCreate(CC_FILE(CC_FILE_CART), NULL, 0);
    carPos = CreepyMasuPos(d->trackFrom);
    carPos.z = pos.z;
    BoardModelPosSetV(ccCartMdl, &carPos);
    BoardModelScaleSet(ccCartMdl, CC_MDL, CC_MDL, CC_MDL);
    to = CreepyMasuPos(d->trackTo);
    to.z = pos.z;
    dirPlus = to.x > carPos.x;
    BoardModelRotSet(ccCartMdl, 0.0f, dirPlus ? 90.0f : -90.0f, 0.0f);
    CreepyCartSndStart(carPos.x, to.x);
    ccJumped = FALSE;
    BoardPlayerPosGet(player, &pos);
    while (1) {
        BOOL end = CreepyModelStep(ccCartMdl, &to, 2.0f);

        BoardModelPosGet(ccCartMdl, &carPos);
        dist = (dirPlus ? (pos.x - carPos.x) : (carPos.x - pos.x)) / CC_U; /* MP3 units ahead of the car */
        if (dist < 46.0f && pressed != 2 && !ccJumped) {
            ccCarState[player] = 2;
        }
        if (!ccJumped && pressed == 0) {
            BOOL a = GWPlayer[player].com ? (dist < 32.0f && CreepyComTree(ccComJump) == 0)
                                          : ((HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) != 0);

            if (a) {
                if (dist < 42.0f && dist > 22.0f) {
                    ccJumped = TRUE;
                }
                else if (!GWPlayer[player].com) {
                    pressed = 2; /* too early or too late: missed */
                    CreepyVoicePlay(player, CC_SE_HIT);
                    ccCarState[player] = 4;
                }
            }
            if (GWPlayer[player].com && dist < 22.0f && !ccJumped) {
                pressed = 2;
                ccCarState[player] = 4;
            }
        }
        if (ccJumped) {
            break;
        }
        if (dist < 0.0f && pressed == 0) {
            pressed = 2;
            CreepyVoicePlay(player, CC_SE_HIT);
            ccCarState[player] = 4;
        }
        if (end) {
            break;
        }
        HuPrcVSleep();
    }
    if (ccJumped) {
        /* hop in (vy 10, gravity 2 a MP3 frame, lands 7.5 up) and ride with the car */
        ccCarState[player] = 3;
        CreepyVoicePlay(player, CC_SE_JUMP);
        BoardPlayerMotionStart(player, 3, 0);
        for (y = 0.0f, vy = 10.0f; ; vy -= 2.0f) {
            y += vy * 0.5f;
            BoardModelPosGet(ccCartMdl, &carPos);
            BoardPlayerPosSet(player, carPos.x, pos.y + y * CC_U, carPos.z);
            CreepyModelStep(ccCartMdl, &to, 2.0f);
            HuPrcVSleep();
            if (vy < 0.0f && y <= 7.5f) {
                break;
            }
        }
        CreepyVoicePlay(player, CC_SE_LAND0);
        BoardPlayerIdleSet(player);
        while (!CreepyModelStep(ccCartMdl, &to, 2.0f)) {
            BoardModelPosGet(ccCartMdl, &carPos);
            BoardPlayerPosSet(player, carPos.x, pos.y + 7.5f * CC_U, carPos.z);
            HuPrcVSleep();
        }
    }
    else {
        while (!CreepyModelStep(ccCartMdl, &to, 2.0f)) {
            HuPrcVSleep();
        }
    }
    ccCarState[player] = -1;
    CreepySweepWait();
    BoardModelKill(ccCartMdl);
    ccCartMdl = -1;
    /* the waiting car is now at the other station */
    carPos = CreepyMasuPos(d->destCar);
    BoardModelPosSetV(car, &carPos);
    if (ccJumped) {
        CreepyWipe(WIPE_MODE_OUT);
        CreepySweep(s3 ^ 1, TRUE, FALSE);
        CreepyPlayerPlace(player, d->destSpace, d->destBack);
        BoardCameraTargetPlayerSet(player);
        BoardCameraMoveSet(0);
        HuPrcVSleep();
        BoardCameraMoveSet(1);
        CreepyWipe(WIPE_MODE_IN);
    }
    else {
        CreepyWipe(WIPE_MODE_OUT);
        CreepyPlayerPlace(player, d->station, Mp3NavBackGet(player));
        BoardCameraTargetPlayerSet(player);
        BoardCameraMoveSet(0);
        HuPrcVSleep();
        BoardCameraMoveSet(1);
        CreepyWipe(WIPE_MODE_IN);
    }
    CreepySePlay(CC_SE_CAR_CALL);
    CreepySePlay(CC_SE_CAR_RUN);
    if (line == 0) {
        CC_CAR_A ^= 1;
    }
    else {
        CC_CAR_B ^= 1;
    }
    BoardStatusShowSetAll(1);
    Mp3ViewZoomMotWait(1.3f);
    BoardPlayerIdleSet(player);
}

/* ---- Happening (MBHatenaFuncSet(func_80118364)): 0x4C / 0x02 the Whomp King rolls over; on line A's spaces
   (0x35 0x4D 0x51 0x57 0x1A 0x1E) car A runs, elsewhere car B runs (func_8011BC40), sweeping the track ---- */
static void CreepyCarRun(s32 player, s32 s3)
{
    const CreepyCarDef *d = &ccCarDef[s3];
    s32 line = CreepyCarLine(s3);
    s32 here = GWPlayer[player].space_curr;
    Vec from, to, hap = CreepyMasuPos(here - 1), cart;
    BOOL camMoved = FALSE;
    s32 k;

    /* func_8011BC40: wipe, camera on the Happening space, the cart comes down the line */
    CreepyWipe(WIPE_MODE_OUT);
    BoardCameraTargetSpaceSet(here);
    BoardCameraMoveSet(0);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
    ccCartMdl = BoardModelCreate(CC_FILE(CC_FILE_CART), NULL, 0);
    from = CreepyMasuPos(d->trackFrom);
    to = CreepyMasuPos(d->trackTo);
    from.z = to.z = CreepyMasuPos(d->station).z;
    BoardModelPosSetV(ccCartMdl, &from);
    BoardModelScaleSet(ccCartMdl, CC_MDL, CC_MDL, CC_MDL);
    BoardModelRotSet(ccCartMdl, 0.0f, (to.x > from.x) ? 90.0f : -90.0f, 0.0f);
    CreepySweep(s3, FALSE, TRUE);
    CreepyCartSndStart(from.x, to.x);
    CreepyWipe(WIPE_MODE_IN);
    while (!CreepyModelStep(ccCartMdl, &to, 2.0f)) {
        BoardModelPosGet(ccCartMdl, &cart);
        /* within 20 MP3 units of the Happening space the camera follows to the track end */
        if (!camMoved && fabs(cart.x - hap.x) <= 20.0f * CC_U) {
            BoardCameraTargetSpaceSet(MP4(d->sweepEnd));
            camMoved = TRUE;
        }
        HuPrcVSleep();
    }
    CreepySweepWait();
    BoardModelKill(ccCartMdl);
    ccCartMdl = -1;
    /* the waiting car moves to the other end of its line (MBPlayerPosMoveCreate 20 frames) */
    BoardModelPosGet(ccCarMdl[line], &from);
    to = CreepyMasuPos(d->destCar);
    for (k = 1; k <= 40; k++) {
        cart.x = from.x + (to.x - from.x) * k / 40.0f;
        cart.y = from.y + (to.y - from.y) * k / 40.0f;
        cart.z = from.z + (to.z - from.z) * k / 40.0f;
        BoardModelPosSetV(ccCarMdl[line], &cart);
        HuPrcVSleep();
    }
    CreepySePlay(CC_SE_CAR_CALL);
    CreepySePlay(CC_SE_CAR_RUN);
    if (line == 0) {
        CC_CAR_A ^= 1;
    }
    else {
        CC_CAR_B ^= 1;
    }
    BoardCameraTargetPlayerSet(player);
}

static s32 CreepyHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 mp3 = GWPlayer[player].space_curr - 1;

    switch (mp3) {
        case 0x4C:
        case 0x02:
            HuPrcSleep(20 * 2);
            BoardCameraTargetSpaceSet(MP4(0x62));
            CC_SLEEP(20);
            CreepyWhompRoll(player);
            CreepySay(0xC00, -1, -1);
            BoardCameraTargetPlayerSet(player);
            break;
        case 0x35:
        case 0x4D:
        case 0x51:
        case 0x57:
        case 0x1A:
        case 0x1E:
            CreepyCarRun(player, CC_CAR_A ? 1 : 0);
            break;
        default:
            CreepyCarRun(player, CC_CAR_B ? 3 : 2);
            break;
    }
    return 0;
}

/* ---- the walk: MP3's pass events (tables D_8011EC2C common, D_8011EFA8 special, D_8011ECA4 Boo) ---- */
static s32 CreepyWalk(s32 player, s32 space, s32 back)
{
    s32 mp3 = space - 1;
    s32 bk = back - 1;

    CreepyInit();
    switch (mp3) {
        case 0x21: /* Koopa Bank */
        case 0x45:
            CreepyBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case 0x93: /* Item Shops (func_8010AC0C) */
        case 0x76:
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE);
            }
            break;

        case 0x4F: /* Boo */
            Item3BooStealExec(player, FALSE);
            break;

        case 0x73: /* Skeleton Key gates */
        case 0x87:
            if (bk != 0x75 && bk != 0x89) {
                CreepyGateExec(player, mp3);
            }
            break;

        case 0x8E: /* Whomp King spots (0x8E / 0x7C as junctions, 0x81 / 0x03 one way) */
            if (bk != 0x8D) {
                CreepyWhompWalk(player, mp3, back);
            }
            break;
        case 0x7C:
            if (bk != 0x8A) {
                CreepyWhompWalk(player, mp3, back);
            }
            break;
        case 0x81:
            if (bk != 0x8B) {
                CreepyWhompWalk(player, mp3, back);
            }
            break;
        case 0x03:
            if (bk != 0x8C) {
                CreepyWhompWalk(player, mp3, back);
            }
            break;

        case 0x96: /* mine car stations */
        case 0x70:
            if (CreepyCarAt(mp3) >= 0) {
                CreepyCarExec(player, mp3);
                return GWPlayer[player].space_curr != space; /* he rode on: the next step is from the other station */
            }
            break;
        case 0x7E:
            if (bk == 0x54 && CreepyCarAt(mp3) >= 0) {
                CreepyCarExec(player, mp3);
                return GWPlayer[player].space_curr != space;
            }
            break;
        case 0x84:
            if (bk == 0x5E && CreepyCarAt(mp3) >= 0) {
                CreepyCarExec(player, mp3);
                return GWPlayer[player].space_curr != space;
            }
            break;
    }
    return 0;
}

static BOOL CreepyMoveStart(s32 player)
{
    CreepyGateShut();
    return FALSE;
}

/* Item3BoardHookSet: the Bowser Phone calls Bowser */
static BOOL CreepyItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        ChillyBowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static BOOL CreepyLand(s32 player, s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case 3:
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2;
            ChillyBowserExec(player);
            return TRUE;

        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3;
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

static const Mp3BoardDef creepyDef = { ccNavTbl, CreepyWalk, CreepyLand, CreepyStarNext, CreepyMoveStart };

/* ---- create / destroy ---- */
static s16 creepyStarHostMdl = -1;
static s32 creepyStarHostMotTbl[] = { CC_FILE(30), -1 };

void CreepyCreate(void)
{
    BoardSpaceInit(CC_FILE(0));
    Mp3BoardCreate(&creepyDef);
    CreepyInit();
    creepyStarHostMdl = BoardModelCreate(CC_FILE(29), creepyStarHostMotTbl, 0);
    BoardModelPosSet(creepyStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(creepyStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(CreepyHappening);
    BoardStarHostSet(creepyStarHostMdl);
    BoardBooHouseHostSet(creepyStarHostMdl);
    BoardLotteryHostSet(creepyStarHostMdl);
    BoardShopHostSet(creepyStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(376); /* Creepy Cavern bank: Whomp King, mine cars, Bowser, Chance Time (mk_mp3snd 376) */
    Item3BoardHookSet(CreepyItemHook);
    CreepyGateCreate();
    CreepyBankCoinCreate();
    CreepyWhompCreate();
    CreepyCarCreate();
}

void CreepyDestroy(void)
{
    Item3BoardHookSet(NULL);
    CreepyGateKill();
    CreepyBankCoinKill();
    CreepyWhompKill();
    CreepyCarKill();
    Mp3BoardKill();
    if (creepyStarHostMdl != -1) {
        BoardModelKill(creepyStarHostMdl);
        creepyStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
