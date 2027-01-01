/* Bowser Land (Mario Party 2 board 6, ROM board overlay 0x49, space file MainFS 10/69, picture HVQ dir 37, song 0x0D).
   MP2 boards thread 12-21, ported from the MP2 decomp overlay (m2c + asm of ovl_49, notes mp2-port/boards/RESEARCH.md
   "Bowser Land").
   Data: data/w56.bin (make_w5n.py <rom> 5 w56-links.json hvq37.png hvq01.png out).
   Trees: mk_mp2_tree.py <rom> 49 69 include/mp2board/bl_tree.inc prefix=Bl blComJct129=80112EFC blComJct129B=8011322C
   blComJct151=80112FC8 blComJct151B=80113274 blComJct130=801130AC blComJct130B=801132B0 blComJct153=8011316C
   blComJct153B=80113304 blComKey0=8011338C blComKey1=801133B0 blComGate0Way=801131B4 blComGate1Way=801131F0
   blComGateB=80113208 blComOffice0=80113A74 blComOffice1=80113A8C blComOffice2=80113ABC
   Board events: the Bowser Parade (every 5 rounds along the route the Parade Planning Office set: everyone on it runs
   ahead of the parade to the start, 2 coins a space), the Parade Planning Office (130 / 150 / 152, 5 coins: change
   the route), Bowser Bank (44 / 68 / 49: a 5-coin loan as you pass, pay all the loans back when you land), the Item
   Shop that sells you an item whether you like it or not (131), the pipes (Happening Spaces 0 5 65 46 86 84 82), the
   circus (Happening Spaces 9 10 12 in, 92-96 out), two Skeleton Key gates (148 / 132) and four forks. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/bowser_mode.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/board/ui.h"
#include "game/board/audio.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/frand.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/sprite.h"
#include "game/pad.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"
#include "string.h"
#include "game/memory.h"

#define MP4(mp2) ((mp2) + 1)
#define BL_U MP3_BOARD_UNIT
#define BL_MDL (0.1f * MP3_BOARD_UNIT)
#define BL_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)

#define BL_FILE_GATE (MP2_FILE_BOARD + 0)       /* model 0x83 = 0A/0x210, MTN1 baked */
#define BL_FILE_PIPE (MP2_FILE_BOARD + 1)       /* 0x8C = 0A/0x20A; +1: 0x8D = 0A/0x209, the tall one */
#define BL_FILE_SIGN (MP2_FILE_BOARD + 3)       /* 0x90 = 0A/0x211, the parade route sign */
#define BL_FILE_LEADER (MP2_FILE_BOARD + 4)     /* 0x7B = 8/0xB0 (the land's Toad dressed as Bowser), move 8/0xB2 */
#define BL_FILE_FLOAT(c) (MP2_FILE_BOARD + 5 + (c)) /* 0x91-0x96 the characters' floats */
#define BL_FILE_FLOATX(k) (MP2_FILE_BOARD + 11 + (k)) /* 0x97-0x9B */
#define BL_FILE_STAND(k) (MP2_FILE_BOARD + 16 + (k))  /* 0x8E / 0x8F the grandstands */
#define BL_FILE_TITLE (MP2_FILE_BOARD + 18)     /* 0A/0x220 BOWSER PARADE (ANIM) */
#define BL_FACE_KEY MP2_FACE_BOARD(0)           /* MP2 face 0x14 */
#define BL_FACE_SHOP MP2_FACE_BOARD(1)          /* 0x20 */
#define BL_FACE_CIRCUS MP2_FACE_BOARD(2)        /* 0x21 */
#define BL_FACE_BANK MP2_FACE_BOARD_X(0)        /* 0x1F */
#define BL_FACE_OFFICE MP2_FACE_BABY_BOWSER     /* 5 */
#define BL_MUS_PARADE 0x3E

/* board state: MP2 D_800F8CE4[0] rounds to the parade (kept as rounds gone, a new board starts at 0 = 5 to go),
   [1] the route at 130 (0-2), [2] / [3] the switches at 150 / 152, [4] the parade's line-up (kept + 1) */
#define BL_PARADE_GONE (GWSystem.board_data[MP2_BOARD_DATA + 0])
#define BL_ROUTE(k) (GWSystem.board_data[MP2_BOARD_DATA + 1 + (k)])
#define BL_MODE_RAW (GWSystem.board_data[MP2_BOARD_DATA + 4])
#define BL_PARADE_LEFT() (5 - BL_PARADE_GONE)
#define BL_MODE() ((BL_MODE_RAW + 3) & 3)

static const Mp2StarDef blStar = {
    { 76, 36, 18, 71, 91, 48, 25 },
    { 98, 109, 120, 122, 123, 124, 125 },
    { 1, 2, 3, 5, 0, 4, 6 },
    { 0, 0, 0, 0, 1, 1, 1 },
    { 1, 2, -1, -1 },
};

static s32 BlWork(s32 k)
{
    if (k == 0) {
        return BL_PARADE_LEFT();
    }
    if (k >= 1 && k <= 3) {
        return BL_ROUTE(k - 1);
    }
    if (k == 4) {
        return BL_MODE();
    }
    return 0;
}
#include "mp2board/bl_tree.inc"

static void BlSpacePos(s32 mp2, Vec *pos)
{
    BoardSpacePosGet(0, MP4(mp2), pos);
}

static float BlAngleV(Vec *a, Vec *b)
{
    return atan2d(b->x - a->x, b->z - a->z);
}

static float BlAngle(s32 fromMp2, s32 toMp2)
{
    Vec a, b;

    BlSpacePos(fromMp2, &a);
    BlSpacePos(toMp2, &b);
    return BlAngleV(&a, &b);
}

static void BlCamSpace(s32 mp2)
{
    BoardCameraTargetSpaceSet(MP4(mp2));
    BoardCameraMotionWait();
}

static void BlCamBack(s32 player)
{
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
}

static BOOL BlIsBowser(s32 player)
{
    return player < 0 || player >= 4;
}

static BOOL BlLastTurn(void)
{
    return GWSystem.turn >= GWSystem.max_turn;
}

static void BlWipe(s32 mode, s32 mp2Frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, mp2Frames * 2);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static BOOL BlSuit(s32 player)
{
    return GWPlayer[player].bowser_suit != 0; /* MP2 player + 0x1A: in the Bowser Suit */
}

/* an MP2 message as a text insert (an item's name): without its window start code */
static u32 BlMesIns(s32 mp2Mes)
{
    u32 t = Mp2MesGet(mp2Mes);

    return (t >= 0x80000000U && *(u8 *)PPC_MES_STR(t) == 0x0B) ? t + 1 : t;
}

/* on foot from where the player stands to a point, over mp2Frames (func_80056D80) */
static void BlHop(s32 player, Vec *to, s32 mp2Frames)
{
    Vec from;

    BoardPlayerPosGet(player, &from);
    BoardPlayerRotYSet(player, BlAngleV(&from, to));
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerPosLerpStart(player, &from, to, mp2Frames * 2);
    HuPrcSleep(mp2Frames * 2);
    BoardPlayerIdleSet(player);
}

/* ---- the forks (80106D94 129, 80106EAC 151, 80106FC4 130, 801070D4 153) ---- */
static void BlFork(s32 player, s32 space, s32 way0, s32 way1, const Mp2ComNode *tree)
{
    s32 ways[2];
    s32 next;

    ways[0] = MP4(way0);
    ways[1] = MP4(way1);
    if (GWPlayer[player].com) {
        next = ways[Mp2ComTreeRun(player, tree, BlWork) != 0];
        Mp3NavLinksSet(MP4(space), 1, &next);
    } else {
        Mp3NavLinksSet(MP4(space), 2, ways);
    }
}

/* ---- the gates (8010744C / 80107744 at 148 / 132; models 0x83 at 113 / 114 facing 74 -> 148 / 51 -> 132, shut
   again at 113 / 114 by 80106A64) ---- */
static const s16 blGateSpace[2] = { 148, 132 };
static const s16 blGateMdlSpace[2] = { 113, 114 }; /* D_80112D9C */
static const s16 blGateOpen[2] = { 113, 114 };     /* chain 5 / 0x11 */
static const s16 blGateShut[2] = { 4, 50 };        /* chain 3 / 0x10 */
static const s16 blGateFace[2][2] = { { 74, 148 }, { 51, 132 } }; /* D_80112CEC */
static s16 blGateMdl[2] = { -1, -1 };
static u8 blGateIsOpen[2];

static void BlGateSwing(s32 k, BOOL open)
{
    float t, end;

    if (blGateMdl[k] == -1 || blGateIsOpen[k] == open) {
        blGateIsOpen[k] = open;
        return;
    }
    blGateIsOpen[k] = open;
    if (open) {
        Item2SePlay(0x405, -1); /* D_80112DAC[Bowser Land]; no shut sound here */
    }
    end = BoardModelMotionMaxTimeGet(blGateMdl[k]);
    if (end <= 0.0f) {
        return;
    }
    for (t = 0.0f; t <= end; t += 2.0f) {
        BoardModelMotionTimeSet(blGateMdl[k], open ? t : end - t);
        HuPrcVSleep();
    }
}

static void BlGatesCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 2; k++) {
        blGateMdl[k] = BoardModelCreate(MP2_FILE_NUM(BL_FILE_GATE), NULL, 0);
        blGateIsOpen[k] = FALSE;
        if (blGateMdl[k] == -1) {
            continue;
        }
        BlSpacePos(blGateMdlSpace[k], &pos);
        BoardModelPosSetV(blGateMdl[k], &pos);
        BoardModelRotYSet(blGateMdl[k], BlAngle(blGateFace[k][0], blGateFace[k][1]));
        BoardModelScaleSet(blGateMdl[k], BL_MDL, BL_MDL, BL_MDL);
        BoardModelMotionStart(blGateMdl[k], 0, 0);
        BoardModelMotionSpeedSet(blGateMdl[k], 0.0f);
        BoardModelMotionTimeSet(blGateMdl[k], 0.0f);
    }
}

static void BlGatesKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (blGateMdl[k] != -1) {
            BoardModelKill(blGateMdl[k]);
            blGateMdl[k] = -1;
        }
    }
}

static s32 BlKeySlot(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM2_ITEM(ITEM2_SKELETON_KEY)
            || GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return i;
        }
    }
    return -1;
}

static void BlGateExec(s32 player, s32 k)
{
    s32 slot = BlKeySlot(player);
    s32 next = MP4(blGateShut[k]);
    s32 choice, ways[2];

    if (slot >= 0) {
        Mp3PlayerStop(player);
        BlCamSpace(blGateMdlSpace[k]);
        while (1) {
            choice = Mp2Choose(BL_FACE_KEY, 0x13, Mp2ComTreeRun(player, k == 0 ? blComKey0 : blComKey1, BlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            BoardPlayerItemRemove(player, slot);
            Mp2Say(BL_FACE_KEY, 0x14, -1, -1);
            BlGateSwing(k, TRUE);
            BL_SLEEP(20);
            ways[0] = MP4(blGateOpen[k]);
            ways[1] = MP4(blGateShut[k]);
            if (GWPlayer[player].com) {
                next = ways[Mp2ComTreeRun(player, k == 0 ? blComGate0Way : blComGate1Way, BlWork) != 0];
            } else {
                Mp3NavLinksSet(MP4(blGateSpace[k]), 2, ways);
                next = BoardPlayerJunctionPick(player);
                if (next != ways[0] && next != ways[1]) {
                    next = ways[0];
                }
            }
            if (next != ways[0]) {
                BlGateSwing(k, FALSE);
            }
        } else {
            Mp2Say(BL_FACE_KEY, 0x15, -1, -1);
        }
        BlCamBack(player);
    }
    Mp3NavLinksSet(MP4(blGateSpace[k]), 1, &next);
}

/* ---- Bowser Bank (80108650 at 44 / 68 / 49): passing, a 5-coin loan (20 in the Bowser Suit) on everyone's tab;
   landing, the whole tab is due ---- */
static const s16 blBankSpace[3] = { 44, 68, 49 };
static const s16 blBankCam[3] = { 126, 127, 99 }; /* D_801134C8 */

static s32 BlBankK(s32 space)
{
    s32 k;

    for (k = 0; k < 3; k++) {
        if (space == MP4(blBankSpace[k])) {
            return k;
        }
    }
    return 0;
}

static void BlBankExec(s32 player, BOOL landing)
{
    s32 k = BlBankK(GWPlayer[player].space_curr);
    s32 debt = Mp2BankGet();
    s32 coins = BoardPlayerCoinsGet(player);

    if (BlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    BlCamSpace(blBankCam[k]);
    Item2SePlay(0x363, -1);
    if (landing) {
        if (debt == 0) {
            Mp2Say(BL_FACE_BANK, 0x243, -1, -1);
        } else if (coins == 0) {
            if (GWStarsGet(player) > 0) {
                Mp2Say(BL_FACE_BANK, 0x241, debt, -1); /* then it takes a Star */
                Mp2BankSet(0);
                Mp2BankCoinsShow();
                BoardPlayerStarsAdd(player, -1);
                BowserModeStarTaken(); /* Bowser Mode: Bowser's own bank, so it goes in his vault */
                CharFXPlay(GWPlayer[player].character, 0x123); /* MP2 voice 0xFC */
                BL_SLEEP(30);
            } else {
                Mp2Say(BL_FACE_BANK, 0x242, debt, -1);
                Mp2BankSet(0);
                Mp2BankCoinsShow();
                BoardPlayerMotionShiftSet(player, 24, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 motion 5 + voice 0x103 */
                BL_SLEEP(50);
            }
        } else if (coins < debt) {
            Mp2Say(BL_FACE_BANK, 0x240, debt, -1);
            Mp2BankSet(0);
            Mp2BankCoinsShow();
            BoardPlayerCoinsAdd(player, -coins);
            BL_SLEEP(30);
        } else {
            Mp2Say(BL_FACE_BANK, 0x23F, debt, -1);
            BoardPlayerCoinsAdd(player, -debt);
            Mp2BankSet(0);
            Mp2BankCoinsShow();
            BL_SLEEP(30);
        }
    } else if (!BlSuit(player)) {
        Mp2BankSet(debt + 5);
        Mp2Say(BL_FACE_BANK, 0x23E, debt + 5, -1);
        BoardPlayerCoinsAdd(player, 5);
        Mp2BankCoinsShow();
        BL_SLEEP(30);
    } else {
        Mp2BankSet(debt + 20);
        Mp2Say(BL_FACE_BANK, 0x244, debt + 20, -1);
        BoardPlayerCoinsAdd(player, 20);
        Mp2BankCoinsShow();
        BL_SLEEP(30);
    }
    BoardPlayerIdleSet(player);
    BlCamBack(player);
}

/* ---- the Item Shop at 131 (80111EDC): it sells you an item, like it or not ---- */
static const u8 blShopItem[5] = { ITEM2_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_BOWSER_BOMB, ITEM2_WARP_BLOCK, ITEM2_BOWSER_SUIT };
static const s16 blShopPrice[5] = { 12, 12, 12, 17, 12 };
static const s16 blShopOdds[5] = { 40, 65, 70, 90, 100 };
static const s16 blShopName[5] = { 0x249, 0x24A, 0x24C, 0x24B, 0x24D };
static const u8 blShopSuitItem[4] = { ITEM2_GOLDEN_MUSHROOM, ITEM2_SKELETON_KEY, ITEM2_MAGIC_LAMP, ITEM2_BOO_BELL };
static const s16 blShopSuitOdds[4] = { 50, 70, 90, 100 };
static const s16 blShopSuitName[4] = { 0x24F, 0x250, 0x251, 0x252 };

static BOOL BlBombHeld(void)
{
    s32 p, i;

    for (p = 0; p < 4; p++) {
        for (i = 0; i < 3; i++) {
            if (GWPlayer[p].items[i] == ITEM2_ITEM(ITEM2_BOWSER_BOMB)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void BlItemShopExec(s32 player)
{
    s32 k, r, coins, pay, item;

    if (BlIsBowser(player) || !Item2On()) {
        return; /* other Items rules: MP2's items can't be handed out */
    }
    Mp3PlayerStop(player);
    BlCamSpace(100);
    do {
        r = frandmod(100);
        for (k = 0; k < 4 && r >= blShopOdds[k]; k++) {
        }
    } while (blShopItem[k] == ITEM2_BOWSER_BOMB && (BowserModeIsActive() || BlBombHeld())); /* Bowser Mode has its own Bowser: a Bomb would do nothing */
    Item2SePlay(0x363, -1);
    if (BlSuit(player)) {
        r = frandmod(100);
        for (k = 0; k < 3 && r >= blShopSuitOdds[k]; k++) {
        }
        Mp2SayIns(BL_FACE_SHOP, 0x24E, BlMesIns(blShopSuitName[k]), 0);
        item = blShopSuitItem[k];
    } else if (BoardPlayerItemCount(player) > 0) {
        Mp2Say(BL_FACE_SHOP, 0x248, -1, -1);
        BlCamBack(player);
        return;
    } else {
        coins = BoardPlayerCoinsGet(player);
        if (coins == 0) {
            Mp2SayIns(BL_FACE_SHOP, 0x247, BlMesIns(blShopName[k]), 0);
            pay = 0;
        } else if (coins < blShopPrice[k]) {
            Mp2SayIns(BL_FACE_SHOP, 0x246, BlMesIns(blShopName[k]), 0);
            pay = coins;
        } else {
            Mp2SayIns(BL_FACE_SHOP, 0x245, BlMesIns(blShopName[k]), 0);
            pay = blShopPrice[k];
        }
        if (pay > 0) {
            BoardPlayerCoinsAdd(player, -pay);
            BL_SLEEP(30);
        }
        item = blShopItem[k];
    }
    BoardPlayerItemAdd(player, ITEM2_ITEM(item));
    Item2SePlay(0x19, -1);
    BoardPlayerMotionShiftSet(player, 72, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 motion 5 + voice 0x103 */
    BL_SLEEP(50);
    BoardPlayerIdleSet(player);
    BlCamBack(player);
}

/* ---- the parade route signs (model 0x90 at 130 / 150 / 152, D_80112E54 angles) ---- */
static const s16 blSignSpace[3] = { 130, 150, 152 };
static const float blSignAngle[3][3] = { { 180.0f, 91.0f, -91.0f }, { -91.0f, 180.0f, 0.0f }, { -90.0f, 0.0f, 0.0f } };
static s16 blSignMdl[3] = { -1, -1, -1 };

static void BlSignsCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < 3; k++) {
        blSignMdl[k] = BoardModelCreate(MP2_FILE_NUM(BL_FILE_SIGN), NULL, 0);
        if (blSignMdl[k] == -1) {
            continue;
        }
        BlSpacePos(blSignSpace[k], &pos);
        BoardModelPosSetV(blSignMdl[k], &pos);
        BoardModelScaleSet(blSignMdl[k], BL_MDL, BL_MDL, BL_MDL);
        BoardModelRotYSet(blSignMdl[k], blSignAngle[k][BL_ROUTE(k) % 3]);
    }
}

static void BlSignsKill(void)
{
    s32 k;

    for (k = 0; k < 3; k++) {
        if (blSignMdl[k] != -1) {
            BoardModelKill(blSignMdl[k]);
            blSignMdl[k] = -1;
        }
    }
}

static void BlSignTurn(s32 k, float to)
{
    float from, d;
    s32 i;

    if (blSignMdl[k] == -1) {
        return;
    }
    from = BoardModelRotYGet(blSignMdl[k]);
    d = to - from;
    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    Item2SePlay(0x404, -1);
    for (i = 1; i <= 40; i++) {
        BoardModelRotYSet(blSignMdl[k], from + d * i / 40);
        HuPrcVSleep();
    }
}

/* ---- the Parade Planning Office (80111588(k) at 130 / 150 / 152), Baby Bowser's ---- */
static const s16 blOfficeCam[3] = { 115, 102, 103 };  /* D_80113AD4 */
static const s16 blRouteWay[3] = { 39, 60, 40 };      /* D_80113ADC: the three ways out of 130 */

static void BlOfficeExec(s32 player, s32 k)
{
    s32 choice, i, ways[3], pick;
    const Mp2ComNode *tree = k == 0 ? blComOffice0 : k == 1 ? blComOffice1 : blComOffice2;

    if (BlIsBowser(player)) {
        return;
    }
    Mp3PlayerStop(player);
    BlCamSpace(blOfficeCam[k]);
    Item2SePlay(0x363, -1);
    if (BlLastTurn()) {
        Mp2Say(BL_FACE_OFFICE, BlSuit(player) ? 0x20B : 0x20A, -1, -1);
    } else if (BoardPlayerCoinsGet(player) < 5 && !BlSuit(player)) {
        Mp2Say(BL_FACE_OFFICE, 0x206, BL_PARADE_LEFT(), -1);
    } else {
        while (1) {
            choice = Mp2Choose(BL_FACE_OFFICE, BlSuit(player) ? 0x209 : 0x205, Mp2ComTreeRun(player, tree, BlWork), -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            if (!BlSuit(player)) {
                BoardPlayerCoinsAdd(player, -5);
                BL_SLEEP(30);
            }
            if (k != 0) {
                BL_ROUTE(k) ^= 1;
            } else {
                Mp2Say(BL_FACE_OFFICE, 0x208, -1, -1);
                if (GWPlayer[player].com) {
                    /* a CPU never picks the route it has (func_8005A358(2) + 1 past it) */
                    pick = frandmod(2);
                    if (BL_ROUTE(0) == 1) {
                        pick += pick == 1;
                    } else if (BL_ROUTE(0) == 0) {
                        pick += 1;
                    }
                } else {
                    for (i = 0; i < 3; i++) {
                        ways[i] = MP4(blRouteWay[i]);
                    }
                    BlCamSpace(130);
                    Mp3NavLinksSet(MP4(130), 3, ways);
                    pick = BoardPlayerJunctionPick(player);
                    for (i = 0; i < 3 && ways[i] != pick; i++) {
                    }
                    pick = i < 3 ? i : BL_ROUTE(0);
                }
                BL_ROUTE(0) = pick;
            }
            BlCamSpace(blSignSpace[k]);
            BlSignTurn(k, blSignAngle[k][BL_ROUTE(k) % 3]);
            BL_SLEEP(20);
        }
        Mp2Say(BL_FACE_OFFICE, 0x207, BL_PARADE_LEFT(), -1);
    }
    BlCamBack(player);
}

/* ---- the pipes (8010ECC4(from, pipe), Happening Spaces): into the pipe, out of one of the five others ---- */
static const s16 blPipeSpot[8] = { 104, 105, 106, 107, 108, 112, 111, 110 }; /* D_801137C8 */
static const s16 blPipeOut[5] = { 0, 5, 65, 57, 46 };                         /* D_801137D8 */
static const u8 blPipeTall[8] = { 0, 0, 0, 1, 0, 1, 0, 0 };                   /* D_801137E4 */

static s16 BlPipeCreate(s32 p, Vec *pos)
{
    s16 mdl = BoardModelCreate(MP2_FILE_NUM(BL_FILE_PIPE + blPipeTall[p]), NULL, 0);

    BlSpacePos(blPipeSpot[p], pos);
    if (mdl != -1) {
        BoardModelPosSetV(mdl, pos);
        BoardModelScaleSet(mdl, BL_MDL, BL_MDL, BL_MDL);
    }
    return mdl;
}

static void BlPipeJump(s32 player, Vec *from, Vec *to, s32 mp2Frames)
{
    s32 i, n = mp2Frames * 2;
    float h = 0.0f, vy = 5.5f;
    Vec p;

    for (i = 1; i <= n; i++) {
        if (i & 1) {
            h += vy;
            vy -= 0.5f;
        }
        p.x = from->x + (to->x - from->x) * i / n;
        p.z = from->z + (to->z - from->z) * i / n;
        p.y = from->y + (to->y - from->y) * i / n + (h > 0.0f ? h * BL_U : 0.0f);
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
}

static void BlPipeSink(s32 player, Vec *top, Vec *bottom)
{
    s32 i;
    Vec p;

    for (i = 1; i <= 40; i++) {
        p.x = top->x + (bottom->x - top->x) * i / 40;
        p.y = top->y + (bottom->y - top->y) * i / 40;
        p.z = top->z + (bottom->z - top->z) * i / 40;
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
}

static void BlPipeExec(s32 player, s32 from, s32 pipe)
{
    s32 to;
    s16 mdl;
    Vec spot, top, p;

    if (BlIsBowser(player)) {
        return;
    }
    Mp2SayIns(-1, 0x356, BoardPlayerGetCharMess(player), 0);
    mdl = BlPipeCreate(pipe, &spot);
    top = spot;
    top.y += (blPipeTall[pipe] * 10.0f + 40.0f) / 2.0f * BL_U;
    BoardPlayerPosGet(player, &p);
    BoardPlayerRotYSet(player, BlAngleV(&p, &spot));
    BoardPlayerMotionShiftSet(player, 5, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    CharFXPlay(GWPlayer[player].character, 0x123); /* MP2 voice 0x42 */
    BlPipeJump(player, &p, &top, 20);
    BoardPlayerIdleSet(player);
    Item2SePlay(0x408, -1);
    BlPipeSink(player, &top, &spot);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    do {
        to = frandmod(5);
    } while (to == from);
    BlWipe(WIPE_MODE_OUT, 0x10);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    mdl = BlPipeCreate(to, &spot);
    top = spot;
    top.y += (blPipeTall[to] * 10.0f + 40.0f) / 2.0f * BL_U;
    BoardPlayerPosSetV(player, &spot);
    GWPlayer[player].space_curr = MP4(blPipeOut[to]);
    Mp3NavBackSet(player, 0);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    BlWipe(WIPE_MODE_IN, 0x10);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    Item2SePlay(0x408, -1);
    BlPipeSink(player, &spot, &top);
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    BlSpacePos(blPipeOut[to], &p);
    BoardPlayerRotYSet(player, BlAngleV(&top, &p));
    BoardPlayerMotionShiftSet(player, 5, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    CharFXPlay(GWPlayer[player].character, 0x123); /* MP2 voice 0x42 */
    BlPipeJump(player, &top, &p, 20);
    BoardPlayerIdleSet(player);
    BL_SLEEP(5);
}

/* ---- the circus (80111ACC in at 9 / 10 / 12, 80111CB8 out at 92-96): walked in to 89, out to 63 ---- */
static const s16 blCircusIn9[] = { 10, 89, -1 };
static const s16 blCircusIn10[] = { 89, -1 };
static const s16 blCircusOut92[] = { 93, 94, 63, -1 };
static const s16 blCircusOut93[] = { 94, 63, -1 };
static const s16 blCircusOut94[] = { 63, -1 };
static const s16 blCircusOut95[] = { 136, 94, 63, -1 };
static const s16 blCircusOut96[] = { 95, 136, 94, 63, -1 };

static void BlCircusExec(s32 player, const s16 *path, s32 mes)
{
    s32 i;
    Vec p;

    if (BlIsBowser(player)) {
        return;
    }
    Mp2Say(BL_FACE_CIRCUS, mes, -1, -1);
    for (i = 0; path[i] != -1; i++) {
        BlSpacePos(path[i], &p);
        BlHop(player, &p, 10);
    }
    GWPlayer[player].space_curr = MP4(path[i - 1]);
    Mp3NavBackSet(player, 0);
}

static s32 BlHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;

    switch (space) {
        case MP4(0): BlPipeExec(player, 0, 0); break;
        case MP4(5): BlPipeExec(player, 1, 1); break;
        case MP4(65): BlPipeExec(player, 2, 2); break;
        case MP4(46): BlPipeExec(player, 4, 4); break;
        case MP4(86): BlPipeExec(player, -1, 5); break;
        case MP4(84): BlPipeExec(player, -1, 6); break;
        case MP4(82): BlPipeExec(player, -1, 7); break;
        case MP4(9):
        case MP4(12): BlCircusExec(player, blCircusIn9, 0x354); break;
        case MP4(10): BlCircusExec(player, blCircusIn10, 0x354); break;
        case MP4(92): BlCircusExec(player, blCircusOut92, 0x355); break;
        case MP4(93): BlCircusExec(player, blCircusOut93, 0x355); break;
        case MP4(94): BlCircusExec(player, blCircusOut94, 0x355); break;
        case MP4(95): BlCircusExec(player, blCircusOut95, 0x355); break;
        case MP4(96): BlCircusExec(player, blCircusOut96, 0x355); break;
    }
    return 0;
}

/* ---- the Bowser Parade (8011056C, event -2: as a round starts) ---- */
static const s16 blRouteA[] = { 130, 39, 38, 37, 36, 35, 34, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0, -1 };
static const s16 blRouteB[] = { 130, 60, 61, 62, 63, 64, 65, 134, 67, 68, 69, 70, 71, 72, 73, 150, -1 };
static const s16 blRouteC[] = { 7, 6, 5, 149, 4, 148, 147, 3, 2, 140, 1, 88, 77, 129, 66, 55, 44, 33, 22, 11, 0, -1 };
static const s16 blRouteD[] = { 8, 9, 10, 12, 13, 14, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0, -1 };
static const s16 blRouteE[] = { 40, 41, 42, 43, 131, 45, 135, 46, 47, 48, 49, 132, 50, 152, -1 };
static const s16 blRouteF[] = { 21, 23, 24, 153, 25, 26, 0, -1 };
static const s16 blRouteG[] = { 20, 19, 18, 17, 16, 15, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0, -1 };
static const s16 *const blRoute[5][3] = { /* D_80113990 */
    { blRouteA, NULL, NULL }, { blRouteB, blRouteC, NULL }, { blRouteB, blRouteD, NULL },
    { blRouteE, blRouteF, NULL }, { blRouteE, blRouteG, NULL },
};
static const u8 blGap[2][7] = { { 0, 15, 30, 45, 60, 75, 90 }, { 0, 15, 30, 42, 54, 66, 81 } }; /* D_801139DC / F8 */
static const float blCaughtOfs[5][2] = { { 0, 0 }, { 5, 5 }, { -5, -5 }, { 10, 10 }, { -10, -10 } }; /* D_80113A24 */

#define BL_PATH_MAX 64
#define BL_HIST 256
#define BL_MARCH 7
#define BL_POPS 8

typedef struct {
    s16 space[BL_PATH_MAX];
    s32 n;
    Vec hist[BL_HIST];
    float histRot[BL_HIST];
    s32 histN;
    s16 mdl[BL_MARCH];
    u8 gap[BL_MARCH];
    s16 pop[BL_POPS];
    s16 popT[BL_POPS];
    Vec popPos[BL_POPS];
} BlParade;

typedef struct {
    s8 state;   /* 0 waiting for the parade, 1 running ahead of it, 2 to the start, 3 done */
    s8 order;
    s16 at;     /* path index of the next point */
    s16 count;  /* spaces run over (+ 1 at the end) */
    s16 frames; /* the last stretch */
    Vec from, to;
} BlCaught;

static BlParade *blParade;

static s32 BlRoutePath(s32 r, s16 *out)
{
    s32 n = 0, part, i;

    out[n++] = 146;
    for (part = 0; part < 3 && blRoute[r][part]; part++) {
        for (i = 0; blRoute[r][part][i] != -1 && n < BL_PATH_MAX; i++) {
            if (out[n - 1] != blRoute[r][part][i]) {
                out[n++] = blRoute[r][part][i];
            }
        }
    }
    return n;
}

static s32 BlRouteNow(void)
{
    if (BL_ROUTE(0) == 0) {
        return 0;
    }
    if (BL_ROUTE(0) == 1) {
        return BL_ROUTE(1) == 0 ? 1 : 2;
    }
    return BL_ROUTE(2) == 0 ? 3 : 4;
}

static void BlCoinPop(Vec *at)
{
    BlParade *pd = blParade;
    s32 i;

    for (i = 0; i < BL_POPS; i++) {
        if (pd->pop[i] == -1) {
            pd->pop[i] = BoardModelCreate(MP2_FILE_NUM(MP2_FILE_CT_COIN), NULL, 0);
            if (pd->pop[i] != -1) {
                BoardModelScaleSet(pd->pop[i], 0.25f * BL_MDL, 0.25f * BL_MDL, 0.25f * BL_MDL);
            }
            pd->popT[i] = 0;
            pd->popPos[i] = *at;
            pd->popPos[i].y += 12.0f * BL_U;
            return;
        }
    }
}

/* func_8010FF2C: the coins fly up off a running player (vy 5, gravity -0.4, spinning, 20 frames) */
static void BlCoinPopsUpdate(void)
{
    BlParade *pd = blParade;
    s32 i;
    float t;
    Vec p;

    for (i = 0; i < BL_POPS; i++) {
        if (pd->pop[i] == -1) {
            continue;
        }
        pd->popT[i]++;
        t = pd->popT[i] / 2.0f;
        p = pd->popPos[i];
        p.y += (5.0f * t - 0.2f * t * t) * BL_U;
        BoardModelPosSetV(pd->pop[i], &p);
        BoardModelRotYSet(pd->pop[i], pd->popT[i] * 10.0f);
        if (pd->popT[i] >= 40) {
            BoardModelKill(pd->pop[i]);
            pd->pop[i] = -1;
        }
    }
}

static s16 BlMarchModel(s32 file, float scale)
{
    s16 mdl = BoardModelCreate(MP2_FILE_NUM(file), NULL, 0);

    if (mdl != -1) {
        BoardModelScaleSet(mdl, scale * BL_MDL, scale * BL_MDL, scale * BL_MDL);
        BoardModelMotionStart(mdl, 0, HU3D_MOTATTR_LOOP);
    }
    return mdl;
}

/* the line-up (the four versions of 8011056C, the mode going round 0 1 2 3) */
static void BlMarchCreate(s32 mode)
{
    BlParade *pd = blParade;
    s32 perm[6], i, j, t;

    for (i = 0; i < 6; i++) {
        perm[i] = i;
    }
    for (i = 5; i > 0; i--) { /* func_8004B224(.., 5): the six floats in a random order */
        j = frandmod(i + 1);
        t = perm[i];
        perm[i] = perm[j];
        perm[j] = t;
    }
    pd->mdl[0] = BlMarchModel(BL_FILE_LEADER, 1.2f);
    for (i = 1; i < BL_MARCH; i++) {
        pd->gap[i] = blGap[mode == 2][i];
        if (i == 6) {
            pd->mdl[i] = BlMarchModel(BL_FILE_LEADER, 1.2f); /* a second leader at the back */
            continue;
        }
        switch (mode) {
            case 0: /* 0x9A, 0x9B, then three floats */
                pd->mdl[i] = BlMarchModel(i <= 2 ? BL_FILE_FLOATX(3 + i - 1) : BL_FILE_FLOAT(perm[i - 1]), 1.0f);
                break;
            case 1: /* five floats */
                pd->mdl[i] = BlMarchModel(BL_FILE_FLOAT(perm[i - 1]), 1.0f);
                break;
            case 2: /* a float, 0x97, then 0x98 three times */
                pd->mdl[i] = BlMarchModel(i == 1 ? BL_FILE_FLOAT(perm[0]) : i == 2 ? BL_FILE_FLOATX(0) : BL_FILE_FLOATX(1), 1.0f);
                if (i == 4 && pd->mdl[i] != -1) {
                    BoardModelMotionTimeSet(pd->mdl[i], 15.0f * 2);
                }
                break;
            default: /* 0x99 five times, each a step behind */
                pd->mdl[i] = BlMarchModel(BL_FILE_FLOATX(2), 1.0f);
                if (pd->mdl[i] != -1) {
                    BoardModelMotionTimeSet(pd->mdl[i], (6 - i) * 15.0f * 2);
                }
                break;
        }
    }
}

static void BlMarchPlace(void)
{
    BlParade *pd = blParade;
    s32 i, k;

    for (i = 0; i < BL_MARCH; i++) {
        if (pd->mdl[i] == -1) {
            continue;
        }
        k = pd->histN - 1 - pd->gap[i] * 2;
        if (k < 0) {
            k = 0;
        }
        BoardModelPosSetV(pd->mdl[i], &pd->hist[k % BL_HIST]);
        BoardModelRotYSet(pd->mdl[i], pd->histRot[k % BL_HIST]);
    }
}

static void BlHistPush(Vec *pos, float rot)
{
    BlParade *pd = blParade;

    pd->hist[pd->histN % BL_HIST] = *pos;
    pd->histRot[pd->histN % BL_HIST] = rot;
    pd->histN++;
}

/* one caught player for a frame (801101E0): waits for the parade to come within 20, then runs on ahead of it
   along the rest of the route, 2 coins a space, and on to the start (128) */
static void BlCaughtUpdate(s32 p, BlCaught *c, Vec *head)
{
    BlParade *pd = blParade;
    Vec pos, d;
    float len, step = BL_U; /* MP2 speed 2 a frame */

    BoardPlayerPosGet(p, &pos);
    switch (c->state) {
        case 0:
            if (VECDistanceXZ(&pos, head) >= 20.0f * BL_U) {
                return;
            }
            CharFXPlay(GWPlayer[p].character, 0x123); /* MP2 voice 0x111 */
            BoardPlayerMotionShiftSet(p, 3, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            c->state = 1;
            /* fallthrough */
        case 1:
            if (c->at >= pd->n) {
                c->count++;
                BlCoinPop(&pos);
                BlSpacePos(128, &c->to);
                c->to.x += blCaughtOfs[c->order % 5][0] * BL_U;
                c->to.z += blCaughtOfs[c->order % 5][1] * BL_U;
                c->from = pos;
                c->frames = 0;
                c->state = 2;
                BoardPlayerRotYSet(p, BlAngleV(&pos, &c->to));
                return;
            }
            BlSpacePos(pd->space[c->at], &d);
            d.x -= pos.x;
            d.y -= pos.y;
            d.z -= pos.z;
            len = VECMag(&d);
            if (len <= step) {
                BlSpacePos(pd->space[c->at], &pos);
                if (BoardSpaceTypeGet(0, MP4(pd->space[c->at])) != 0) { /* a space you can see (not 3 8 10 11) */
                    c->count++;
                    BlCoinPop(&pos);
                }
                c->at++;
            } else {
                BoardPlayerRotYSet(p, atan2d(d.x, d.z));
                pos.x += d.x / len * step;
                pos.y += d.y / len * step;
                pos.z += d.z / len * step;
            }
            BoardPlayerPosSetV(p, &pos);
            return;
        case 2:
            len = VECDistanceXZ(&c->from, &c->to);
            c->frames++;
            if (c->frames * step >= len) {
                BoardPlayerPosSetV(p, &c->to);
                BoardPlayerMotionShiftSet(p, 73, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 motion 4 + voice 0xFC */
                CharFXPlay(GWPlayer[p].character, 0x123);
                GWPlayer[p].space_curr = MP4(128);
                Mp3NavBackSet(p, 0);
                c->state = 3;
                return;
            }
            pos.x = c->from.x + (c->to.x - c->from.x) * c->frames * step / len;
            pos.y = c->from.y + (c->to.y - c->from.y) * c->frames * step / len;
            pos.z = c->from.z + (c->to.z - c->from.z) * c->frames * step / len;
            BoardPlayerPosSetV(p, &pos);
            return;
    }
}

static void BlParadeExec(void)
{
    BlParade *pd;
    BlCaught caught[4];
    s32 r, p, i, k, n = 0, seg, grp = -1, after, loss, best = -1, bestLoss = 0;
    s16 spr, stand[2];
    BOOL anyone, busy;
    Vec head, a, b, d;
    float len, rot = 0.0f;

    if (++BL_PARADE_GONE < 5) {
        return;
    }
    BL_PARADE_GONE = 0;
    r = BlRouteNow();
    pd = blParade = HuMemDirectMallocNum(HEAP_HEAP, sizeof(BlParade), HU_MEMNUM_OVL);
    if (pd == NULL) {
        return;
    }
    memset(pd, 0, sizeof(BlParade));
    for (i = 0; i < BL_POPS; i++) {
        pd->pop[i] = -1;
    }
    pd->n = BlRoutePath(r, pd->space);
    /* who is on the route: they will run */
    for (p = 0; p < 4; p++) {
        caught[p].state = 3;
        for (i = 1; i < pd->n; i++) {
            if (GWPlayer[p].space_curr == MP4(pd->space[i])) {
                caught[p].state = 0;
                caught[p].order = n++;
                caught[p].at = i + 1;
                caught[p].count = 0;
                break;
            }
        }
    }
    anyone = n > 0;
    BlWipe(WIPE_MODE_OUT, 1);
    BoardCameraMoveSet(0);
    BoardCameraTargetSpaceSet(MP4(115));
    BoardCameraMotionWait();
    BoardCameraMoveSet(1);
    BlWipe(WIPE_MODE_IN, 0x10);
    Item2SePlay(0x40F, -1);
    for (p = 0; p < 4; p++) {
        BoardPlayerMotionShiftSet(p, 72, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    }
    /* the BOWSER PARADE title (func_8010F56C), 45 frames */
    BoardSpriteCreate(MP2_FILE_NUM(BL_FILE_TITLE), 0x10, NULL, &spr);
    grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprAttrSet(grp, 0, HUSPR_ATTR_LINEAR);
    HuSprGrpPosSet(grp, 288.0f, 240.0f);
    Item2SePlay(0x409, -1);
    BL_SLEEP(45);
    HuSprGrpKill(grp);
    for (p = 0; p < 4; p++) {
        BoardPlayerIdleSet(p);
    }
    if (!anyone) {
        Mp2Say(BL_FACE_OFFICE, BlLastTurn() ? 0x507 : 0x506, -1, -1);
    } else {
        Mp2Say(BL_FACE_OFFICE, 0x503, -1, -1);
        BoardMusStartFallback(1, 0x200 + BL_MUS_PARADE, 6, 127, 0);
        BL_MODE_RAW = (BL_MODE_RAW + 1) & 3;
        BlMarchCreate(BL_MODE());
        for (k = 0; k < 2; k++) {
            stand[k] = BoardModelCreate(MP2_FILE_NUM(BL_FILE_STAND(k)), NULL, 0);
            if (stand[k] != -1) {
                BlSpacePos(k == 0 ? 145 : 104, &a);
                BoardModelPosSetV(stand[k], &a);
                BoardModelScaleSet(stand[k], BL_MDL, BL_MDL, BL_MDL);
            }
        }
        BlSpacePos(pd->space[0], &head);
        rot = BlAngle(pd->space[0], pd->space[1]);
        BlHistPush(&head, rot);
        BlMarchPlace();
        if (pd->mdl[0] != -1) {
            BoardCameraTargetModelSet(pd->mdl[0]);
        }
        seg = 1;
        after = 0;
        while (1) {
            if (seg < pd->n) {
                BlSpacePos(pd->space[seg], &b);
                d.x = b.x - head.x;
                d.y = b.y - head.y;
                d.z = b.z - head.z;
                len = VECMag(&d);
                if (len <= BL_U) {
                    head = b;
                    seg++;
                    if (seg == pd->n) {
                        BoardCameraTargetSpaceSet(MP4(128));
                    }
                } else {
                    rot = atan2d(d.x, d.z);
                    head.x += d.x / len * BL_U;
                    head.y += d.y / len * BL_U;
                    head.z += d.z / len * BL_U;
                }
            } else {
                after++;
            }
            BlHistPush(&head, rot);
            BlMarchPlace();
            busy = FALSE;
            for (p = 0; p < 4; p++) {
                if (caught[p].state != 3) {
                    BlCaughtUpdate(p, &caught[p], &head);
                    busy = TRUE;
                }
            }
            BlCoinPopsUpdate();
            HuPrcVSleep();
            if (seg >= pd->n && after >= 0x62 * 2 && !busy) {
                break;
            }
        }
        /* 2 coins for each space run over (all you have, if less) */
        for (p = 0; p < 4; p++) {
            if (caught[p].count == 0) {
                continue;
            }
            loss = BoardPlayerCoinsGet(p) < caught[p].count * 2 ? BoardPlayerCoinsGet(p) : caught[p].count * 2;
            if (loss > bestLoss) {
                bestLoss = loss;
                best = p;
            }
            BoardPlayerCoinsAdd(p, -loss);
        }
        (void)best;
        BL_SLEEP(30);
        Mp2Say(BL_FACE_OFFICE, BlLastTurn() ? 0x505 : 0x504, -1, -1);
        for (k = 0; k < 2; k++) {
            if (stand[k] != -1) {
                BoardModelKill(stand[k]);
            }
        }
        for (i = 0; i < BL_MARCH; i++) {
            if (pd->mdl[i] != -1) {
                BoardModelKill(pd->mdl[i]);
            }
        }
        for (i = 0; i < BL_POPS; i++) {
            if (pd->pop[i] != -1) {
                BoardModelKill(pd->pop[i]);
            }
        }
    }
    BL_SLEEP(30);
    BlWipe(WIPE_MODE_OUT, 0x10);
    for (p = 0; p < 4; p++) {
        BoardPlayerIdleSet(p);
    }
    BoardCameraMoveSet(0);
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    BoardCameraMoveSet(1);
    BlWipe(WIPE_MODE_IN, 1);
    if (anyone) {
        BoardMusStartBoard();
    }
    HuMemDirectFree(pd);
    blParade = NULL;
}

static void BlTurn(s32 player)
{
    Mp2StarTypesApply();
    if (player == 0) {
        BlParadeExec();
    }
}

/* event tables 8011369C / 80113C48 / 8011370C, activation 1 = passing */
static s32 BlWalk(s32 player, s32 space, s32 back)
{
    BOOL passing = GWPlayer[player].roll > 1;

    if (Mp2StarExec(player, space)) {
        return 1;
    }
    if (Mp2BabyBowserExec(player, space)) {
        return 0;
    }
    switch (space) {
        case MP4(44):
        case MP4(68):
        case MP4(49):
            if (passing) {
                BlBankExec(player, FALSE);
            }
            break;

        case MP4(140):
            Mp2ShopExec(player);
            break;

        case MP4(131):
            BlItemShopExec(player);
            break;

        case MP4(149):
        case MP4(133):
            Mp2BooExec(player);
            break;

        case MP4(129):
            BlFork(player, 129, 77, 27, blComJct129);
            break;

        case MP4(151):
            BlFork(player, 151, 34, 15, blComJct151);
            break;

        case MP4(153):
            BlFork(player, 153, 25, 81, blComJct153);
            break;

        case MP4(130):
            BlOfficeExec(player, 0);
            BlFork(player, 130, 60, 40, blComJct130);
            break;

        case MP4(150):
            BlOfficeExec(player, 1);
            break;

        case MP4(152):
            BlOfficeExec(player, 2);
            break;

        case MP4(148):
            BlGateExec(player, 0);
            break;

        case MP4(132):
            BlGateExec(player, 1);
            break;

        case MP4(113):
            BlGateSwing(0, FALSE);
            break;

        case MP4(114):
            BlGateSwing(1, FALSE);
            break;
    }
    return 0;
}

static BOOL BlLand(s32 player, s32 space)
{
    if (space == MP4(44) || space == MP4(68) || space == MP4(49)) {
        GWPlayer[player].color = 3;
        BlBankExec(player, TRUE);
        return TRUE;
    }
    return Mp2LandExec(player, space);
}

/* Bowser's turn: gates shut, his own trees at the forks */
static s32 BlBowserWay(s32 space)
{
    switch (space) {
        case MP4(148):
            return MP4(4);
        case MP4(132):
            return MP4(50);
        case MP4(129):
            return Mp2ComTreeRun(0, blComJct129B, BlWork) ? MP4(27) : MP4(77);
        case MP4(151):
            return Mp2ComTreeRun(0, blComJct151B, BlWork) ? MP4(15) : MP4(34);
        case MP4(130):
            return Mp2ComTreeRun(0, blComJct130B, BlWork) ? MP4(40) : MP4(60);
        case MP4(153):
            return Mp2ComTreeRun(0, blComJct153B, BlWork) ? MP4(81) : MP4(25);
    }
    return 0;
}

static const Mp3BoardDef blDef = { NULL, BlWalk, BlLand, Mp2StarNext, NULL, NULL };

void Mp2BlCreate(void)
{
    BoardSpaceInit(DATA_MAKE_NUM(DATADIR_W01, 0));
    Mp2StarInit(&blStar);
    Mp3BoardCreate(&blDef);
    Mp3TurnHookSet(BlTurn);
    Mp3RoundEndHookSet(Mp2BowserTurn);
    Mp2BowserWaySet(BlBowserWay);
    Mp2BabyBowserCreate();
    Mp2ToadCreate();
    Mp2BankCoinsCreate3(118, 121, 119, TRUE); /* D_80112D1C */
    BlGatesCreate();
    BlSignsCreate();
    blParade = NULL;
    BoardSpaceLandEventFuncSet(BlHappening);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(MP2_BOARD_BANK(5)); /* Bowser Land: shared MP2 board sounds + its own */
}

void Mp2BlDestroy(void)
{
    BlSignsKill();
    BlGatesKill();
    Mp2BankCoinsKill();
    Mp2BabyBowserKill();
    Mp2ToadKill();
    Mp3TurnHookSet(NULL);
    Mp3RoundEndHookSet(NULL);
    Mp2BowserWaySet(NULL);
    Mp3BoardKill();
    BoardSpaceDestroy();
}
