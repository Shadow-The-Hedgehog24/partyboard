/* Mario Party 2's Chance Time (ROM overlay 0x34, data dir 0x44), every MP2 board: the Chance Space, and Bowser's
   Chance Time from his roulette (MP2 flag 0x45). MP2 boards thread 12-20, from the MP2 decomp (m2c of overlay 0x34 +
   the asm of the functions m2c can't do; notes in mp2-port/boards/RESEARCH.md).
   The stage is a picture (0x44/4, Bowser's 0x44/5) with a 3D stage in front of it: the turn player walks under three
   spinning blocks and jumps at them. Left and right blocks show the four players (giver and receiver), the middle
   one a prize list chosen by game length, turn and rank (func_8010C268). Bowser's Chance Time has two blocks: the
   player and the coins he takes; the right block is Bowser.
   The scene sits far under the board like the Bowser Space (Mp3SceneSet). Units: the MP4 jump reaches 250 over
   the feet, MP2's block bottom is 180 over the stage, so one MP2 unit = CT_U MP4 units. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/window.h"
#include "game/board/audio.h"
#include "game/board/ui.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/chrman.h"
#include "game/process.h"
#include "game/hsfman.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/pad.h"
#include "ext_math.h"
#include "string.h"
#include "stdio.h"
#include "dolphin/os.h"

#define CT_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define CT_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2)
#define CT_U (250.0f / 180.0f)
#define CT_OFS_Y (-100000.0f)
#define CT_Z 1400.0f
#define CT_BLOCK_Y 240.0f
#define CT_X_MAX 200.0f  /* how far the player walks (MP2 units) */
#define CT_WALK 6.0f     /* MP2 units an MP2 frame */
#define CT_FACE_BOWSER 6 /* bank of the faces picture */

#define CT_MUS 0x23
#define CT_MUS_STREAM (0x200 + CT_MUS)
#define CT_MUS_MP4 4
#define CT_SE_HELLO 0x4A3
#define CT_SE_SPIN 0x2E0
#define CT_SE_SPIN_BOWSER 0x2E2
#define CT_SE_STOP 0x2E6        /* + hit order; Bowser's 0x2E3 + */
#define CT_SE_STOP_BOWSER 0x2E3

/* prizes (dir 0x44 file 3 pictures) */
enum {
    CT_P_3R, CT_P_3L, CT_P_20R, CT_P_20L, CT_P_30R, CT_P_30L, CT_P_STARR, CT_P_STARL,
    CT_P_SWAPCOIN, CT_P_SWAPSTAR, CT_P_SWAPALL, CT_P_10, CT_P_40
};
/* func_801060E0's tables: coins of a prize (0: none) and the message when the giver has too little */
static const s8 ctPrizeCoins[13] = { 3, 3, 20, 20, 30, 30, 0, 0, 0, 0, 0, 10, 40 };
static const u8 ctPrizeShort[13] = { 0x8, 0x8, 0xA, 0xA, 0xA, 0xA, 0xC, 0xC, 0xE, 0x10, 0x12, 0xA, 0xA };
/* func_8010C09C: the prize lists */
static const u8 ctList0[20] = { 0, 1, 2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 2, 3, 4, 5, 6, 7, 9, 9 };
static const u8 ctList1[20] = { 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 4, 5, 6, 7, 8, 9, 9 };
static const u8 ctList2[20] = { 2, 3, 4, 4, 5, 5, 6, 7, 8, 8, 9, 9, 10, 4, 5, 6, 7, 8, 9, 10 };
static const u8 ctListB0[10] = { 0, 11, 2, 4, 0, 11, 2, 4, 11, 2 };
static const u8 ctListB1[10] = { 0, 11, 2, 4, 12, 11, 2, 4, 2, 4 };
static const u8 ctListB2[10] = { 11, 2, 4, 12, 2, 4, 12, 2, 4, 12 };
/* D_80110174 / D_8011017C: degrees an MP2 frame, by the number of blocks hit so far */
static const float ctSpinSpeed[3] = { 10.0f, 18.0f, 30.0f };
/* the cube's side bitmaps (form2hsf names them by attribute): MP2 tex0_DEF .. tex3_DEF */
static char *const ctFaceBmp[4] = { "ctblock_tex4", "ctblock_tex1", "ctblock_tex3", "ctblock_tex2" };
/* at X turn 90 + 90 k the camera sees tex k of this order (tex0 +Y, tex3 -Z, tex2 -Y, tex1 +Z) */
static const u8 ctFrontTex[4] = { 0, 3, 2, 1 };
static const s32 ctToadMot[] = { CT_FILE(MP2_FILE_CT_TOAD_MOT1), CT_FILE(MP2_FILE_CT_TOAD_MOTF), -1 };
static const s32 ctBowserMot[] = {
    CT_FILE(MP2_FILE_CT_BOWSER_MOT), CT_FILE(MP2_FILE_CT_BOWSER_MOT + 1), CT_FILE(MP2_FILE_CT_BOWSER_MOT + 2), -1
};

typedef struct {
    s16 mdl, shadow;
    s16 anim[4];
    float x, y, rot;      /* MP2 units, X turn in degrees */
    const u8 *list;       /* entries; NULL = the players */
    s32 len, cur;         /* cur = the entry in front */
    s32 face[4];          /* entry each side shows */
    BOOL hit, fixed;      /* fixed: Bowser's block, never spins */
    s32 bounce;
    s32 result;
} CtBlock;

static CtBlock ctBlock[3];
static s32 ctPlayer;
static BOOL ctBowser;
static void *ctStage;
static void *ctFaceAnim, *ctPrizeAnim;
static s16 ctHost[2] = { -1, -1 };
static float ctPx;
static s32 ctHits;
static char ctNum[8];

static void CtPos(Vec *out, float x, float y, float z)
{
    out->x = x * CT_U;
    out->y = CT_OFS_Y + y * CT_U;
    out->z = z * CT_U;
}

static void CtSay(s32 mes, u32 ins0, u32 ins1, s32 num)
{
    BoardWinCreate(2, Mp2MesGet(mes), ctBowser ? MP2_FACE_BOWSER : MP2_FACE_TOAD);
    if (ins0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1) {
        BoardWinInsertMesSet(ins1, 1);
    }
    if (num >= 0) {
        sprintf(ctNum, "%d", num);
        BoardWinInsertMesSet(PPC_MES_PTR(ctNum), 2);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* func_8010C268: the prize list by game length, turn and the turn player's rank */
static const u8 *CtListGet(s32 *len)
{
    s32 tier = 0, r = 0, i;
    s32 me = GWStarsGet(ctPlayer) * 1000 + BoardPlayerCoinsGet(ctPlayer);

    if (GWSystem.max_turn <= 20) {
        tier = (GWSystem.turn < 6) ? 0 : (GWSystem.turn < 16) ? 1 : 2;
    }
    else if (GWSystem.max_turn <= 35) {
        tier = (GWSystem.turn < 11) ? 0 : (GWSystem.turn < 21) ? 1 : 2;
    }
    else {
        tier = (GWSystem.turn < 16) ? 0 : (GWSystem.turn < 36) ? 1 : 2;
    }
    for (i = 0; i < 4; i++) {
        if (i != ctPlayer && me < GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i)) {
            r++;
        }
    }
    *len = ctBowser ? 10 : 20;
    if (ctBowser) {
        if (tier == 0) {
            return ctListB0;
        }
        if (tier == 1) {
            return (r == 1) ? ctListB2 : ctListB1;
        }
        return (r < 3) ? ctListB2 : ctListB1;
    }
    if (tier == 0) {
        return ctList0;
    }
    if (tier == 1) {
        return (r == 1) ? ctList0 : ctList1;
    }
    return ctList2;
}

/* a cube side: the player's MP2 face, Bowser, or a prize; MP4-only characters (Daisy, Waluigi, guests) show the
   MP4 board face, as the MP3 port's Chance Time */
static void CtSideSet(CtBlock *b, s32 side, s32 entry)
{
    HU3DMODELID id = BoardModelIDGet(b->mdl);
    void *faceData;
    s32 chr;

    b->face[side] = entry;
    if (id < 0) {
        return;
    }
    if (b->list != NULL) {
        if (b->anim[side] < 0 && ctPrizeAnim != NULL) {
            b->anim[side] = Hu3DAnimCreate(ctPrizeAnim, id, ctFaceBmp[side]);
        }
        if (b->anim[side] >= 0) {
            Hu3DAnimBankSet(b->anim[side], b->list[entry]);
        }
        return;
    }
    if (b->fixed) {
        if (ctFaceAnim != NULL) {
            b->anim[side] = Hu3DAnimCreate(ctFaceAnim, id, ctFaceBmp[side]);
            if (b->anim[side] >= 0) {
                Hu3DAnimBankSet(b->anim[side], CT_FACE_BOWSER);
            }
        }
        return;
    }
    chr = GWPlayer[entry].character;
    if (chr >= 0 && chr < 6 && CharGuestGet(chr) == CHAR_GUEST_NONE) {
        if (ctFaceAnim != NULL) {
            b->anim[side] = Hu3DAnimCreate(ctFaceAnim, id, ctFaceBmp[side]);
            if (b->anim[side] >= 0) {
                Hu3DAnimBankSet(b->anim[side], chr);
            }
        }
    }
    else {
        faceData = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + (chr & 7)),
            HU_MEMNUM_OVL, HEAP_MODEL);
        if (faceData != NULL) {
            b->anim[side] = Hu3DAnimCreate(faceData, id, ctFaceBmp[side]);
        }
    }
}

/* func_8010C44C. The players' block keeps one player on each side and just turns (front at X turn 90 + 90 k =
   ctFrontTex[k] = player k). The prize block re-textures instead: at every quarter turn it turns back a quarter and
   each side takes the next entry, which looks the same as turning on. */
static void CtBlockCreate(s32 i, float x, const u8 *list, s32 len, BOOL fixed)
{
    CtBlock *b = &ctBlock[i];
    Vec pos;
    s32 k;

    memset(b, 0, sizeof(*b));
    b->anim[0] = b->anim[1] = b->anim[2] = b->anim[3] = -1;
    b->x = x;
    b->y = CT_BLOCK_Y;
    b->list = list;
    b->len = (list != NULL) ? len : 4;
    b->fixed = fixed;
    b->mdl = BoardModelCreate(CT_FILE(MP2_FILE_CT_BLOCK), NULL, 0);
    BoardModelScaleSet(b->mdl, 1.2f * CT_U, 1.2f * CT_U, 1.2f * CT_U); /* obj 1.5 x model 0.8 */
    b->shadow = BoardModelCreate(CT_FILE(MP2_FILE_CT_SHADOW), NULL, 0);
    CtPos(&pos, x, 3.0f, CT_Z);
    BoardModelPosSetV(b->shadow, &pos);
    BoardModelScaleSet(b->shadow, CT_U, CT_U, CT_U);
    if (list != NULL) {
        b->cur = 2 % b->len; /* MP2 starts the list at 2 */
        b->rot = 90.0f;
        for (k = 0; k < 4; k++) { /* front, the next two as it turns, the one before it */
            CtSideSet(b, ctFrontTex[k], (b->cur + (k < 3 ? k : b->len - 1)) % b->len);
        }
    }
    else {
        for (k = 0; k < 4; k++) {
            CtSideSet(b, ctFrontTex[k], k);
        }
        b->rot = 90.0f + ((BoardRandMod(256) * 5 >> 7) < 5 ? 180.0f : 0.0f); /* MP2: a half turn on or not */
    }
}

static void CtBlockDraw(CtBlock *b)
{
    Vec pos;

    CtPos(&pos, b->x, b->y, CT_Z);
    BoardModelPosSetV(b->mdl, &pos);
    BoardModelRotSet(b->mdl, b->rot, 0.0f, 0.0f);
}

/* func_8010CCF4, one MP2 frame */
static void CtBlockStep(CtBlock *b)
{
    s32 k;

    if (b->hit) {
        if (b->bounce > 0) {
            b->bounce--;
            b->y = CT_BLOCK_Y + sind((16 - b->bounce) / 16.0f * 180.0f) * 100.0f;
        }
        CtBlockDraw(b);
        return;
    }
    if (!b->fixed) {
        b->rot += ctBowser ? 30.0f : ctSpinSpeed[ctHits < 3 ? ctHits : 2];
        if (b->list != NULL) {
            if (b->rot >= 180.0f) {
                b->rot -= 90.0f;
                b->cur = (b->cur + 1) % b->len;
                for (k = 0; k < 4; k++) {
                    CtSideSet(b, ctFrontTex[k], (b->cur + (k < 3 ? k : b->len - 1)) % b->len);
                }
            }
        }
        else if (b->rot >= 450.0f) {
            b->rot -= 360.0f;
        }
    }
    CtBlockDraw(b);
}

/* the block is hit: its turn snaps back to the quarter (MP2: (int)(rot / 90) * 90) and the front entry counts */
static void CtBlockHit(CtBlock *b)
{
    s32 q;

    b->hit = TRUE;
    b->bounce = 16;
    if (b->list != NULL) {
        b->rot = 90.0f;
        b->result = b->list[b->cur];
    }
    else {
        q = (s32)(b->rot / 90.0f);
        b->rot = q * 90.0f;
        b->result = (q + 3) % 4; /* at 90 + 90 k: player k */
    }
    Item2SePlay((ctBowser ? CT_SE_STOP_BOWSER : CT_SE_STOP) + (ctHits < 3 ? ctHits : 2), -1);
    omVibrate(ctPlayer, 12, 4, 2);
    ctHits++;
}

static void CtBlocksStep(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (ctBlock[i].mdl >= 0) {
            CtBlockStep(&ctBlock[i]);
        }
    }
}

static void CtWait(s32 mp2Frames)
{
    while (mp2Frames-- > 0) {
        CtBlocksStep();
        HuPrcSleep(2);
    }
}

static void CtPlayerPlace(void)
{
    Vec pos;

    CtPos(&pos, ctPx, 0.0f, CT_Z);
    BoardPlayerPosSetV(ctPlayer, &pos);
}

/* the block above the player (func_8010DFF8: within a 80-unit box of its centre) */
static s32 CtBlockAbove(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (ctBlock[i].mdl >= 0 && !ctBlock[i].hit && !ctBlock[i].fixed && ctPx > ctBlock[i].x - 40.0f
            && ctPx < ctBlock[i].x + 40.0f) {
            return i;
        }
    }
    return -1;
}

/* the jump: MP4's dice jump; at its top the block above (if any) is hit */
static void CtJump(void)
{
    s32 i;

    BoardPlayerDiceJumpStart(ctPlayer);
    while (!BoardPlayerDiceJumpCheck(ctPlayer)) {
        CtBlocksStep();
        HuPrcVSleep();
    }
    i = CtBlockAbove();
    if (i >= 0) {
        CtBlockHit(&ctBlock[i]);
    }
    while (GWPlayer[ctPlayer].jump) {
        CtBlocksStep();
        HuPrcVSleep();
    }
}

/* the player's part (func_8010E7C0): walk with the stick, A jumps; CPU (D_801109D0): the two players' blocks in a
   random order and the prize last (Bowser's: player, then prize), stop within 21, wait 60-89 MP2 frames, jump */
static void CtPlay(void)
{
    s32 order[3], n, k = 0, wait = -1, i, target, need = ctBowser ? 2 : 3;
    float dx, dir = 0.0f, last = 0.0f;
    BOOL walking = FALSE;

    if (ctBowser) {
        order[0] = 0;
        order[1] = 1;
        n = 2;
    }
    else {
        if (BoardRandMod(256) & 0x10) {
            order[0] = 2;
            order[1] = 0;
        }
        else {
            order[0] = 0;
            order[1] = 2;
        }
        order[2] = 1;
        n = 3;
    }
    while (ctHits < need) {
        dx = 0.0f;
        if (GWPlayer[ctPlayer].com) {
            while (k < n && ctBlock[order[k]].hit) {
                k++;
                wait = -1;
            }
            if (k < n) {
                target = order[k];
                if (ctPx < ctBlock[target].x - 20.0f) {
                    dx = CT_WALK;
                }
                else if (ctPx > ctBlock[target].x + 20.0f) {
                    dx = -CT_WALK;
                }
                else if (wait < 0) {
                    wait = BoardRandMod(30) + 60;
                }
                else if (--wait == 0) {
                    CtJump();
                    wait = -1;
                    continue;
                }
            }
        }
        else {
            i = HuPadStkX[GWPlayer[ctPlayer].port];
            if (i > 20 || i < -20) {
                dx = CT_WALK * i / 72.0f;
            }
            if (HuPadBtnDown[GWPlayer[ctPlayer].port] & PAD_BUTTON_A) {
                if (walking) {
                    BoardPlayerMotionShiftSet(ctPlayer, 1, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                    walking = FALSE;
                }
                CtJump();
                continue;
            }
        }
        if (dx != 0.0f) {
            ctPx += dx;
            if (ctPx > CT_X_MAX) {
                ctPx = CT_X_MAX;
            }
            if (ctPx < -CT_X_MAX) {
                ctPx = -CT_X_MAX;
            }
            dir = (dx > 0.0f) ? 90.0f : -90.0f;
            if (!walking) {
                BoardPlayerMotionShiftSet(ctPlayer, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                walking = TRUE;
            }
        }
        else {
            dir = 0.0f;
            if (walking) {
                BoardPlayerMotionShiftSet(ctPlayer, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                walking = FALSE;
            }
        }
        last += (dir - last) * 0.3f;
        BoardPlayerRotYSet(ctPlayer, last);
        CtPlayerPlace();
        CtBlocksStep();
        HuPrcSleep(2);
    }
    if (walking) {
        BoardPlayerMotionShiftSet(ctPlayer, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    BoardPlayerRotYSet(ctPlayer, 0.0f);
}

/* ---- the prize (func_801060E0 result, func_80107594 the exchange) ---- */
static void CtCoinsMove(s32 from, s32 to, s32 n)
{
    s32 i;

    if (n > BoardPlayerCoinsGet(from)) {
        n = BoardPlayerCoinsGet(from);
    }
    BoardStatusShowSet(from, 1);
    BoardStatusShowSet(to, 1);
    for (i = 0; i < n; i++) { /* func_80106604: they fly over one by one */
        BoardPlayerCoinsAdd(from, -1);
        BoardPlayerCoinsAdd(to, 1);
        HuAudFXPlay(7);
        HuPrcSleep(n >= 20 ? 2 : 4);
    }
}

static void CtCoinsSwap(s32 a, s32 b)
{
    s32 ca = BoardPlayerCoinsGet(a), cb = BoardPlayerCoinsGet(b);

    BoardStatusShowSet(a, 1);
    BoardStatusShowSet(b, 1);
    BoardPlayerCoinsAdd(a, cb - ca);
    BoardPlayerCoinsAdd(b, ca - cb);
    HuAudFXPlay(7);
    CT_SLEEP(30);
}

static void CtStarsSwap(s32 a, s32 b)
{
    s32 sa = GWStarsGet(a), sb = GWStarsGet(b);

    BoardStatusShowSet(a, 1);
    BoardStatusShowSet(b, 1);
    BoardPlayerStarsAdd(a, sb - sa);
    BoardPlayerStarsAdd(b, sa - sb);
    CT_SLEEP(30);
}

static void CtPrize(void)
{
    s32 giver, recv, prize = ctBlock[1].result, coins, t;
    u32 gName, rName;

    if (ctBowser) { /* mes 0x1-0x3: the player gives Bowser coins */
        giver = ctBlock[0].result;
        coins = ctPrizeCoins[prize];
        gName = BoardPlayerGetCharMess(giver);
        sprintf(ctNum, "%d", coins);
        BoardWinCreate(2, Mp2MesGet(0x1), MP2_FACE_BOWSER);
        BoardWinInsertMesSet(gName, 0);
        BoardWinInsertMesSet(PPC_MES_PTR(ctNum), 1);
        BoardWinWait();
        BoardWinKill();
        BoardStatusShowSet(giver, 1);
        if (BoardPlayerCoinsGet(giver) == 0) {
            CtSay(0x3, 0, 0, -1);
            for (t = 0; t < 10; t++) {
                BoardPlayerCoinsAdd(giver, 1);
                HuAudFXPlay(7);
                HuPrcSleep(3);
            }
        }
        else {
            if (BoardPlayerCoinsGet(giver) < coins) {
                CtSay(0x2, 0, 0, -1);
                coins = BoardPlayerCoinsGet(giver);
            }
            for (t = 0; t < coins; t++) {
                BoardPlayerCoinsAdd(giver, -1);
                HuAudFXPlay(14);
                HuPrcSleep(3);
            }
        }
        CT_SLEEP(30);
        CtSay(0x4, 0, 0, -1);
        return;
    }
    giver = ctBlock[0].result;
    recv = ctBlock[2].result;
    if (prize <= CT_P_STARL && (prize & 1)) { /* the arrow points left: the right one gives */
        t = giver;
        giver = recv;
        recv = t;
    }
    gName = BoardPlayerGetCharMess(giver);
    rName = BoardPlayerGetCharMess(recv);
    coins = ctPrizeCoins[prize];
    OSReport("mp2 chance: player %d, giver %d, receiver %d, prize %d\n", ctPlayer, giver, recv, prize);
    switch (prize) {
        case CT_P_3R:
        case CT_P_3L:
        case CT_P_20R:
        case CT_P_20L:
        case CT_P_30R:
        case CT_P_30L:
            CtSay(coins == 3 ? 0x7 : 0x9, gName, rName, coins);
            if (BoardPlayerCoinsGet(giver) < coins) {
                CtSay(ctPrizeShort[prize], gName, rName, coins);
            }
            CtCoinsMove(giver, recv, coins);
            break;
        case CT_P_STARR:
        case CT_P_STARL:
            CtSay(0xB, gName, rName, -1);
            if (GWStarsGet(giver) <= 0) {
                CtSay(0xC, gName, rName, -1);
                break;
            }
            BoardStatusShowSet(giver, 1);
            BoardStatusShowSet(recv, 1);
            BoardPlayerStarsAdd(giver, -1);
            BoardPlayerStarsAdd(recv, 1);
            HuAudFXPlay(0x332);
            CT_SLEEP(30);
            break;
        case CT_P_SWAPCOIN:
            CtSay(0xD, gName, rName, -1);
            if (BoardPlayerCoinsGet(giver) + BoardPlayerCoinsGet(recv) == 0) {
                CtSay(0xE, gName, rName, -1);
                break;
            }
            CtCoinsSwap(giver, recv);
            break;
        case CT_P_SWAPSTAR:
            CtSay(0xF, gName, rName, -1);
            if (GWStarsGet(giver) + GWStarsGet(recv) == 0) {
                CtSay(0x10, gName, rName, -1);
                break;
            }
            CtStarsSwap(giver, recv);
            break;
        default: /* CT_P_SWAPALL */
            CtSay(0x11, gName, rName, -1);
            if (GWStarsGet(giver) + GWStarsGet(recv) + BoardPlayerCoinsGet(giver) + BoardPlayerCoinsGet(recv) == 0) {
                CtSay(0x12, gName, rName, -1);
                break;
            }
            for (t = 0; t < 4; t++) {
                omVibrate(t, 12, 4, 2);
            }
            CtCoinsSwap(giver, recv);
            CtStarsSwap(giver, recv);
            break;
    }
    CT_SLEEP(30);
}

/* ---- in and out ---- */
static void CtWipe(s32 mode, s32 frames)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, frames);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void CtHostsCreate(void)
{
    Vec pos;
    s32 i;

    if (ctBowser) { /* func_8010B02C: Bowser (0A/0x67) at (90, 10, 1470), scale 1.35 */
        ctHost[0] = BoardModelCreate(CT_FILE(MP2_FILE_CT_BOWSER), (s32 *)ctBowserMot, 0);
        CtPos(&pos, 90.0f, 10.0f, 1470.0f);
        BoardModelPosSetV(ctHost[0], &pos);
        BoardModelScaleSet(ctHost[0], 1.35f * CT_U, 1.35f * CT_U, 1.35f * CT_U);
        BoardModelMotionStart(ctHost[0], 0, HU3D_MOTATTR_LOOP);
        return;
    }
    for (i = 0; i < 2; i++) { /* func_80103714 / func_80103398: two Toads at x -325 (mirrored) and 325 */
        ctHost[i] = BoardModelCreate(CT_FILE(MP2_FILE_CT_TOAD), (s32 *)ctToadMot, 0);
        CtPos(&pos, i == 0 ? -325.0f : 325.0f, 10.0f, CT_Z);
        BoardModelPosSetV(ctHost[i], &pos);
        BoardModelScaleSet(ctHost[i], (i == 0 ? -0.9f : 0.9f) * CT_U, 0.9f * CT_U, 0.9f * CT_U);
        BoardModelMotionStart(ctHost[i], 0, HU3D_MOTATTR_LOOP);
    }
}

static void CtSceneOpen(void)
{
    static const Vec eye = { 0.0f, CT_OFS_Y + 250.0f * CT_U, 2800.0f * CT_U };
    static const Vec look = { 0.0f, CT_OFS_Y, 0.0f };
    const u8 *list;
    s32 len;

    ctStage = HuDataSelHeapReadNum(CT_FILE(ctBowser ? MP2_FILE_CT_STAGE_BOWSER : MP2_FILE_CT_STAGE), HU_MEMNUM_OVL,
        HEAP_MODEL);
    ctFaceAnim = HuDataSelHeapReadNum(CT_FILE(MP2_FILE_CT_FACES), HU_MEMNUM_OVL, HEAP_MODEL);
    ctPrizeAnim = HuDataSelHeapReadNum(CT_FILE(MP2_FILE_CT_PRIZES), HU_MEMNUM_OVL, HEAP_MODEL);
    list = CtListGet(&len);
    ctBlock[0].mdl = ctBlock[1].mdl = ctBlock[2].mdl = -1;
    CtBlockCreate(0, -140.0f, NULL, 4, FALSE);
    CtBlockCreate(1, 0.0f, list, len, FALSE);
    CtBlockCreate(2, 140.0f, NULL, 4, ctBowser);
    CtHostsCreate();
    ctHits = 0;
    ctPx = 0.0f;
    CtBlocksStep();
    Mp3SceneSet(ctStage, 20.0f, (Vec *)&eye, (Vec *)&look, 80.0f * CT_U, 8000.0f * CT_U);
}

static void CtSceneClose(void)
{
    s32 i;

    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    for (i = 0; i < 3; i++) {
        if (ctBlock[i].mdl >= 0) {
            BoardModelKill(ctBlock[i].mdl); /* its texture animations go with it */
            BoardModelKill(ctBlock[i].shadow);
            ctBlock[i].mdl = -1;
        }
    }
    for (i = 0; i < 2; i++) {
        if (ctHost[i] >= 0) {
            BoardModelKill(ctHost[i]);
            ctHost[i] = -1;
        }
    }
    HuDataClose(ctStage);
    HuDataClose(ctFaceAnim);
    HuDataClose(ctPrizeAnim);
    ctStage = ctFaceAnim = ctPrizeAnim = NULL;
}

void Mp2ChanceExec(s32 player, BOOL fromBowser)
{
    Vec pos;
    s32 i;

    ctPlayer = player;
    ctBowser = fromBowser;
    BoardAudSeqPause(0, 1, 1000);
    CtWipe(WIPE_MODE_OUT, 0x20);
    BoardStatusShowSetAll(0);
    for (i = 0; i < 4; i++) { /* only the turn player is on the stage */
        if (i != player) {
            BoardPlayerModelAttrSet(i, HU3D_ATTR_DISPOFF);
        }
    }
    CtSceneOpen();
    BoardPlayerRotYSet(player, 0.0f);
    BoardPlayerMotionStart(player, 1, HU3D_MOTATTR_LOOP);
    CtPlayerPlace();
    BoardMusStartFallback(1, CT_MUS_STREAM, CT_MUS_MP4, 0x7F, 0);
    CtWipe(WIPE_MODE_IN, 0x20);
    if (!ctBowser) {
        Item2SePlay(CT_SE_HELLO, -1);
    }
    CtSay(ctBowser ? 0x0 : 0x6, 0, 0, -1);
    Item2SePlay(ctBowser ? CT_SE_SPIN_BOWSER : CT_SE_SPIN, -1);
    CtPlay();
    CtWait(30);
    CtPrize();
    CtWipe(WIPE_MODE_OUT, 0x28);
    BoardAudSeqFadeOut(1, 1000);
    CtSceneClose();
    for (i = 0; i < 4; i++) {
        BoardPlayerModelAttrReset(i, HU3D_ATTR_DISPOFF);
        BoardSpacePosGet(0, GWPlayer[i].space_curr, &pos);
        BoardPlayerPosSetV(i, &pos);
        if (i != GWSystem.player_curr) {
            BoardPlayerCornerPosSet(i);
        }
    }
    BoardPlayerIdleSet(player);
    BoardCameraTargetPlayerSet(GWSystem.player_curr);
    BoardCameraMotionWait();
    BoardStatusShowSetAll(1);
    BoardAudSeqPause(0, 0, 1000);
    CtWipe(WIPE_MODE_IN, 0x20);
}
