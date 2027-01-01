/* Waluigi's Island (Mario Party 3 board 6, ROM overlay 0x4D, decomp src/overlays/w06/39AD50.c) in Toad's Midway
 * Madness' slot (Kyle 2026-12-16). The picture, camera, space icons and walking rules are main.dol's
 * (board/mp3board.c); this file is the board's own part, rebuilt from the decomp:
 *  - the walking rules of every branch, gate, trap and hole (tools mp3-port/waluigi-island/tools/wi_nav.py, the
 *    two bridge states as two tables),
 *  - the star order (func_801059F8 / func_80105B00), Koopa Bank (func_8010BBF0), Item Shops (func_8010C9EC),
 *    Boo (func_8010F20C), Skeleton Key gates (func_8010B088),
 *  - the centre: the jump onto the spinning arrows (func_801091EC / func_80108F94),
 *  - the pipe trap at 124 / 125 (func_8010A860) and the holes at 132 / 118 / 134 (func_8011A30C),
 *  - the colour-changing spaces of the north-west island (func_8011A1E8 / func_8011A2A0, every round),
 *  - the Happening spaces: the dynamite countdown (func_80119748) and the bridges (func_80119E00),
 *  - Bowser space and Chance Time: the shared MP3 events (mp3cw.c).
 * Data: data/w36.bin (mp3-port/waluigi-island/tools/make_w36.py). MP3 runs at 30 frames a second: one MP3 frame is
 * two here (WI_SLEEP), MP3 units x 5 (MP3_BOARD_UNIT). */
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
#include "game/board/orb.h"
#include "game/board/mp6hook.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/window.h"
#include "game/bowser_mode.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/board/ui.h"
#include "game/board/basic_space.h"
#include "string.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void WaluigiCreate(void);
void WaluigiDestroy(void);

#define WI_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define MP3(mp4) ((mp4) - 1)
#define WI_U MP3_BOARD_UNIT
#define WI_MDL (0.1f * WI_U) /* MBBackMdlScaleGet (the picture camera's scale 0.1), in MP4 units */
#define WI_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2)

#define WI_FILE_ARROW 67     /* 0x13/0x188 the centre's arrow light */
#define WI_FILE_BURST 68     /* 0x13/0x18B the trap */
#define WI_FILE_SMOKE 69     /* 0x13/0x18C */
#define WI_FILE_BLAST 74     /* + 0..2: 0x0B/0x10, 0x11, 0x1B the dynamite */
#define WI_FILE_BANK_COIN 57 /* shared with Chilly Waters (MP3 model 0x1E) */

/* ---- MP3 text (dirs 0x0E-0x12), mp3-port/items/tools/mk_item3_mes.py ---- */
typedef struct {
    u16 id;
    const char *text;
} WiMes;

static const WiMes wiMesTbl[] = {
#include "mp3board/wi_mes.inc"
};

static u32 WiMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(wiMesTbl) / sizeof(wiMesTbl[0])); i++) {
        if (wiMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(wiMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char wiNumText[2][8];

/* MBDlgResultWinExec / MBDlgWinExec with up to two numbers */
static void WiSay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, WiMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(wiNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(wiNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(wiNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(wiNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* ---- paths: the board's chains and pass events (make_w36.py / wi_nav.py) ---- */
#include "mp3board/wi_nav.inc"

/* ---- board_data (the slot's 32 bytes, cleared for every new game): 0-3 back spaces (mp3board.c), 4-5 bank coins,
   6 star index, 7 flags, 8-15 the star order, 16 bridges (MP3 boardData.halfWordBytes[0]), 17 dynamite count
   (halfWordBytes[1]), 18 colour of the north-west island (halfWordBytes[2], 0xFF = none yet), 19 the round it was
   picked for ---- */
#define WI_BANK_HI (GWSystem.board_data[4])
#define WI_BANK_LO (GWSystem.board_data[5])
#define WI_STAR_CUR (GWSystem.board_data[6])
#define WI_FLAGS (GWSystem.board_data[7])
#define WI_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define WI_BRIDGE (GWSystem.board_data[16])
#define WI_BOMB (GWSystem.board_data[17])
#define WI_COLOR (GWSystem.board_data[18])
#define WI_COLOR_ROUND (GWSystem.board_data[19])
#define WI_FLAG_INIT 0x01     /* func_80107780: the board's save data was set up */
#define WI_FLAG_ROUND2 0x02   /* MP3 board flag 4: every spot had its star once */
#define WI_FLAG_SHUFFLED 0x04 /* the star order was drawn */

static const u8 wiStarMasu[8] = { 22, 9, 19, 39, 47, 78, 69, 85 };   /* D_8011B5B0 */
static const u8 wiStarInit[8] = { 2, 3, 4, 5, 6, 7, 0, 1 };          /* D_8011B580 */
static const u8 wiStarEarliest[8] = { 0, 0, 0, 0, 0, 0, 1, 1 };      /* D_8011B590 */

static void WiColorPick(void);

static void WiSaveInit(void)
{
    if (WI_FLAGS & WI_FLAG_INIT) {
        return;
    }
    WI_FLAGS |= WI_FLAG_INIT; /* func_80107780 */
    WI_BRIDGE = 0;
    WI_BOMB = 5;
    WI_COLOR = 0xFF;
    WiColorPick(); /* func_80107780 -> func_8011A2A0: the first colour */
    WI_COLOR_ROUND = (u8)GWSystem.turn;
}

/* func_801059F8 */
static void WiStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = wiStarInit[i];
        cons[i] = wiStarEarliest[i];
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
        WI_STAR_ORDER(i) = order[i];
    }
}

/* func_80105B00: the next star spot (the first call of a game: the shuffle of func_80107780) */
static s32 WiStarNext(s32 placed)
{
    s32 last;

    WiSaveInit();
    if (!(WI_FLAGS & WI_FLAG_SHUFFLED)) {
        WiStarShuffle();
        WI_STAR_CUR = 0;
        WI_FLAGS |= WI_FLAG_SHUFFLED;
        return WI_STAR_ORDER(0);
    }
    if (placed) {
        if (++WI_STAR_CUR >= 8) {
            last = WI_STAR_ORDER(7);
            WI_STAR_CUR = 0;
            WI_FLAGS |= WI_FLAG_ROUND2;
            WiStarShuffle();
            if (last == WI_STAR_ORDER(0)) {
                WI_STAR_ORDER(0) = WI_STAR_ORDER(7);
                WI_STAR_ORDER(7) = last;
            }
        }
    }
    return WI_STAR_ORDER(WI_STAR_CUR & 7);
}

static s32 WiStarSpotNow(void)
{
    return (WI_FLAGS & WI_FLAG_SHUFFLED) ? WI_STAR_ORDER(WI_STAR_CUR & 7) : -1;
}

/* ---- helpers ---- */
static s32 WiSePlay(s32 mp3Se)
{
    return Item3SePlay(mp3Se, -1);
}

/* func_8004ACE0: a character's call, MP3 id + MP3 character + 1 */
static s32 WiVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    return Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

/* MBPlayerVibrate(player, kind) */
static void WiVibrate(s32 player, s32 kind)
{
    static const s16 len[6] = { 0, 6, 12, 18, 24, 30 };

    omVibrate(GWPlayer[player].port, len[kind < 6 ? kind : 5], 4, 2);
}

static void WiMasuPos(s32 mp3, Vec *out)
{
    BoardSpacePosGet(0, MP4(mp3), out);
}

static void WiWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x20); /* WipeCreateOut / In (0, 0x10): 16 MP3 frames */
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* func_800EE688(obj, speed, gravity) + MBPlayerPosMoveCreate: a hop to a point over mp3Frames, MP3 jump speed and
   gravity per MP3 frame */
static void WiPlayerHop(s32 player, Vec *to, s32 mp3Frames, float speed, float gravity)
{
    Vec from, pos;
    float h = 0.0f, v = speed;
    s32 t, n = mp3Frames * 2;

    BoardPlayerPosGet(player, &from);
    BoardPlayerMotionStart(player, 4, 0); /* MP3 motion 2: the jump (MP4 jump) */
    for (t = 1; t <= n; t++) {
        if (t & 1) {
            h += v;
            v += gravity;
        }
        pos.x = from.x + (to->x - from.x) * t / n;
        pos.z = from.z + (to->z - from.z) * t / n;
        pos.y = from.y + (to->y - from.y) * t / n + ((h > 0.0f) ? h * WI_U : 0.0f);
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, to);
    BoardPlayerIdleSet(player);
}

static void WiPlayerFace(s32 player, Vec *to)
{
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    BoardPlayerRotYSet(player, atan2d(to->x - pos.x, to->z - pos.z));
}

/* the walk goes on from another space (MBMoveMasuSet + MBMoveBackMasuSet mid-walk) */
static void WiWalkJump(s32 player, s32 mp3Space, s32 mp3Back)
{
    GWPlayer[player].space_curr = MP4(mp3Space);
    GWPlayer[player].space_prev = MP4(mp3Back);
    Mp3NavBackSet(player, MP4(mp3Back));
    Mp3NavApply(MP4(mp3Space), MP4(mp3Back));
}

/* MBComTreeExec over the board's decision trees (DecisionTreeNonLeafNode: type, data, leaf or subtree) */
typedef struct WiCom {
    u8 type;
    u32 data;
    u32 leaf;
    const struct WiCom *sub;
} WiCom;

#include "mp3board/wi_com.inc"

static s32 wiComCand; /* D_80102BC2 (func_800DA778): the player node type 15 asks about */

/* the player stands on MP3 chain c between idx a and b (data bytes: [1] chain, [2] a, [3] b) */
static BOOL WiOnChain(s32 player, u32 data)
{
    s32 c = (data >> 16) & 0xFF;
    s32 a = (data >> 8) & 0xFF;
    s32 b = data & 0xFF;
    s32 i;

    if (player < 0 || player > 3 || c >= (s32)(sizeof(wiChainStart) / sizeof(wiChainStart[0])) - 1) {
        return FALSE;
    }
    for (i = a; i <= b && wiChainStart[c] + i < wiChainStart[c + 1]; i++) {
        if (wiChainSpace[wiChainStart[c] + i] == GWPlayer[player].space_curr) {
            return TRUE;
        }
    }
    return FALSE;
}

/* MBComTreeExec node test for the turn player (the node types Waluigi's Island's trees use, and the rest that
   need no MP3 chain positions) */
static BOOL WiComTake(s32 type, u32 data)
{
    s32 turn = GWSystem.player_curr;
    s32 star = WiStarSpotNow();
    s32 i, v, cmp;

    switch (type) {
        case 0:
            return TRUE;
        case 1: /* at least this many coins (MBPlayerCoinCheck) */
            return BoardPlayerCoinsGet(turn) >= (s32)data;
        case 2: /* the star is at one of these spots */
            return star >= 0 && (data & (1 << star));
        case 3: /* steps left (mbWalkNum) */
            return GWPlayer[turn].roll > 0 && GWPlayer[turn].roll <= 32 && (data & (1 << (GWPlayer[turn].roll - 1)));
        case 4: /* board data halfword compare (halfWordBytes[0] bridges, [1] dynamite) */
            i = (data >> 20) & 0xFF;
            v = (i == 0) ? WI_BRIDGE : (i == 1) ? WI_BOMB : 0;
            cmp = (s16)(data & 0xFFFF);
            switch ((data >> 16) & 0xF) {
                case 0: return v == cmp;
                case 1: return v != cmp;
                case 2: return v < cmp;
                case 3: return v <= cmp;
                case 4: return v > cmp;
                case 5: return v >= cmp;
            }
            return TRUE;
        case 5: /* the turn player's rank */
            return (data & (1 << Item3RankGet(turn))) != 0;
        case 7: /* turns left >= this */
            return GWSystem.max_turn - GWSystem.turn + 1 >= (s32)data;
        case 8: /* has this MP3 item */
            for (i = 0; i < 3; i++) {
                if (GWPlayer[turn].items[i] == ITEM3_ITEM(data)) {
                    return TRUE;
                }
            }
            return FALSE;
        case 9: /* steps left >= this */
            return GWPlayer[turn].roll >= (s32)data;
        case 10: /* the turn player is on this stretch */
            return WiOnChain(turn, data);
        case 11: /* another player is on this stretch, then (MP3 falls through) fewer coins than the data word */
            for (i = 0; i < 4; i++) {
                if (i != turn && WiOnChain(i, data)) {
                    break;
                }
            }
            if (i >= 4) {
                return FALSE;
            }
            return BoardPlayerCoinsGet(turn) < (s32)data;
        case 12: /* fewer coins than this */
            return BoardPlayerCoinsGet(turn) < (s32)data;
        case 14: /* player data[0] is on this stretch */
            return WiOnChain((data >> 24) & 0xFF, data);
        case 15: /* the player being weighed is on this stretch */
            return WiOnChain(wiComCand, data);
        case 13: /* the turn player is not this MP3 character */
            return TRUE;
        default:
            return FALSE;
    }
}

/* MBComTreeExec leaf: the answer (bit 28) at the CPU's difficulty's percent (MBRandCheck100), else the other one */
static s32 WiComLeaf(u32 leaf)
{
    s32 pct = (leaf >> (7 * GWPlayer[GWSystem.player_curr].diff)) & 0x7F;

    if (BoardRandMod(99) < pct) {
        return (leaf >> 28) & 1;
    }
    return ((leaf >> 28) ^ 1) & 1;
}

static s32 WiComTree(const WiCom *node)
{
    for (;; node++) {
        if (!WiComTake(node->type, node->data)) {
            continue;
        }
        if (node->sub != NULL) {
            node = node->sub - 1;
            continue;
        }
        return WiComLeaf(node->leaf);
    }
}

/* ---- the CPU at a fork (func_80117814): MP3's own tree for the row the player came in by ---- */

static s32 WiComPool(s32 at)
{
    for (;; at++) {
        if (!WiComTake(wiComPool[at][0], wiComPool[at][1])) {
            continue;
        }
        if ((wiComPool[at][2] >> 28) == 0xF) {
            at = (s32)(wiComPool[at][2] & 0xFFFF) - 1;
            continue;
        }
        return WiComLeaf(wiComPool[at][2]);
    }
}

/* boardComBranchHook: the space a computer player takes from fork `space`, -1 = not one of MP3's forks */
static s16 WiComBranch(s32 player, s16 space)
{
    s32 back = Mp3NavBackGet(player);
    BoardSpace *sp;
    s32 i, j, next;

    for (i = 0; wiFork[i][0] != 0; i++) {
        if (wiFork[i][0] != space || wiFork[i][1] == back || wiFork[i][2] == back) {
            continue;
        }
        next = wiFork[i][4 + WiComPool(wiFork[i][3])];
        sp = BoardSpaceGet(0, space);
        for (j = 0; sp != NULL && j < sp->link_cnt; j++) {
            if (sp->link[j] == next) {
                return next;
            }
        }
        break; /* not a way out of here now (bridge state): MP4's own choice */
    }
    return -1;
}

/* ---- the CPU's item use (func_8011AB80, MBComItemDecideHookSet) and its targets (func_8011A89C / func_8011A96C):
   item3use.c item3ComUseHook / item3ComTargetHook ---- */
static const u8 wiItemWorth[19] = { 3, 1, 2, 4, 3, 2, 4, 2, 3, 5, 5, 6, 3, 3, 7, 4, 6, 6, 6 }; /* D_80100FA8 */
static const u8 wiItemPrio[19] = { 3, 1, 2, 4, 3, 2, 4, 2, 3, 5, 5, 8, 1, 3, 10, 1, 7, 6, 9 };  /* D_80100FF4 */
static s32 wiTgtPlunder = -1, wiTgtBarter = -1, wiTgtPoison = -1, wiTgtReverse = -1; /* D_8011E364 E360 E3AC E3A8 */
static s32 wiComUseKey = -1, wiComUseSlot = -1;
static s32 wiShopNo; /* D_8011C8C8: 0 = the shop at 108, 1 = at 121 */

static BOOL WiRand100(s32 pct) /* MBRandCheck100 */
{
    return (s32)BoardRandMod(99) < pct;
}

static s32 WiItemAt(s32 player, s32 slot)
{
    return ITEM3_OF_ITEM(GWPlayer[player].items[slot]);
}

/* func_8011AA44: 1 when the free item slots are not fewer than the turns left */
static s32 WiComSlotsVsTurns(void)
{
    s32 free = Item3FindEmpty(GWSystem.player_curr);

    if (free == -1) {
        free = 3;
    }
    return (free < GWSystem.max_turn - GWSystem.turn + 1) ? 0 : 1;
}

/* func_8011AA98: 0 when a rival holding a Plunder Chest or Barter Box makes the CPU use it now */
static s32 WiComThiefNear(s32 base, s32 step)
{
    s32 i, j;

    for (i = 0; i < 4; i++) {
        if (i == GWSystem.player_curr) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            if (WiItemAt(i, j) == ITEM3_PLUNDER_CHEST || WiItemAt(i, j) == ITEM3_BARTER_BOX) {
                break;
            }
        }
        if (j < 3) {
            break;
        }
    }
    if (i < 4) {
        return !WiRand100(base + step * GWPlayer[i].diff);
    }
    return 1;
}

static s32 WiComStar(void)
{
    s32 star = WiStarSpotNow();

    return (star < 0) ? 0 : star;
}

/* func_8011A89C: whom to poison */
static s32 WiComPoisonTarget(void)
{
    s32 cur = GWSystem.player_curr;
    s32 i;

    wiComCand = cur;
    if (WiComPool(WI_COM_POISON_SELF) == 0) {
        return cur;
    }
    for (i = 0; i < 4; i++) {
        if (i != cur) {
            wiComCand = i;
            if (WiComPool(wiComPoisonTgt[WiComStar()]) == 0) {
                return i;
            }
        }
    }
    return BoardRandMod(4);
}

/* func_8011A96C: whom to reverse */
static s32 WiComReverseTarget(void)
{
    s32 cur = GWSystem.player_curr;
    s32 i;

    wiComCand = cur;
    if (WiComPool(wiComReverseSelf[WiComStar()]) == 0) {
        return cur;
    }
    for (i = 0; i < 4; i++) {
        if (i != cur) {
            wiComCand = i;
            if (WiComPool(wiComReverseTgt[WiComStar()]) == 0) {
                return i;
            }
        }
    }
    return BoardRandMod(4);
}

static s32 WiItemsWorth(s32 player, s32 skip)
{
    s32 j, it, sum = 0;

    for (j = 0; j < 3; j++) {
        it = WiItemAt(player, j);
        if (j != skip && it >= 0 && it < 19) {
            sum += wiItemWorth[it];
        }
    }
    return sum;
}

static s32 WiComUseDecide(s32 cur)
{
    s32 results[3];
    s32 item, slot, i, j, count, best;

    for (slot = 0; slot < 3; slot++) {
        results[slot] = -1;
        item = WiItemAt(cur, slot);
        switch (item) {
            case ITEM3_NONE:
                continue;
            case ITEM3_SKELETON_KEY:
            case ITEM3_BOO_REPELLENT:
            case ITEM3_KOOPA_KARD:
                for (i = 0, count = 0; i < 3; i++) {
                    if (WiItemAt(cur, i) == item) {
                        count++;
                    }
                }
                if (count < 2) {
                    continue;
                }
                break;
            case ITEM3_WACKY_WATCH:
                if (GWSystem.max_turn == GWSystem.turn && Item3RankGet(cur) != 0) {
                    break;
                }
                if (GWSystem.max_turn - GWSystem.turn < 6) {
                    continue;
                }
                if (Item3RankGet(cur) == 0) {
                    break;
                }
                continue;
            case ITEM3_MUSHROOM:
            case ITEM3_LUCKY_CHARM:
                if (WiComSlotsVsTurns() != 0) {
                    break;
                }
                if (!WiRand100(80)) {
                    continue;
                }
                break;
            case ITEM3_BOWSER_PHONE:
                if (BoardPlayerCoinsGet(cur) == 0) {
                    break;
                }
                for (i = 0; i < 4; i++) {
                    if (i != cur && BoardPlayerCoinsGet(i) == 0) {
                        break;
                    }
                }
                if (i >= 4) {
                    break;
                }
                if (WiRand100(70) && WiComSlotsVsTurns() == 0) {
                    continue;
                }
                break;
            case ITEM3_GOLDEN_MUSHROOM:
                if (WiComSlotsVsTurns() != 0) {
                    break;
                }
                if (WiComPool(WI_COM_GOLDEN) != 0) {
                    continue;
                }
                break;
            case ITEM3_BOWSER_SUIT:
                if (WiComSlotsVsTurns() != 0) {
                    break;
                }
                if (WiComPool(WI_COM_SUIT) != 0) {
                    continue;
                }
                break;
            case ITEM3_WARP_BLOCK:
                if (WiComPool(WI_COM_WARP) != 0) {
                    continue;
                }
                break;
            case ITEM3_POISON_MUSHROOM:
                if (WiComPool(WI_COM_POISON) == 0) {
                    wiTgtPoison = WiComPoisonTarget();
                    if (Item3StatGet(wiTgtPoison) & ITEM3_STAT_POISON) {
                        continue;
                    }
                    break;
                }
                continue;
            case ITEM3_REVERSE_MUSHROOM:
                if (WiComPool(WI_COM_REVERSE) == 0) {
                    wiTgtReverse = WiComReverseTarget();
                    if (Item3StatGet(wiTgtReverse) & ITEM3_STAT_REVERSE) {
                        continue;
                    }
                    break;
                }
                continue;
            case ITEM3_PLUNDER_CHEST:
                for (i = 0, best = 0, wiTgtPlunder = -1; i < 4; i++) {
                    if (i == cur) {
                        continue;
                    }
                    for (j = 0; j < 3; j++) {
                        s32 it = WiItemAt(i, j);

                        if (it >= 0 && it < 19 && best < wiItemWorth[it]) {
                            best = wiItemWorth[it];
                            wiTgtPlunder = i;
                        }
                    }
                }
                if (wiTgtPlunder == -1) {
                    continue;
                }
                if (best >= 4) {
                    break;
                }
                if (!WiRand100(5)) {
                    continue;
                }
                break;
            case ITEM3_BARTER_BOX:
                best = WiItemsWorth(cur, slot);
                for (i = 0, wiTgtBarter = -1; i < 4; i++) {
                    if (i != cur && best < (count = WiItemsWorth(i, -1))) {
                        wiTgtBarter = i;
                        best = count;
                    }
                }
                if (wiTgtBarter == -1) {
                    continue;
                }
                break;
            case ITEM3_BOO_BELL:
                if (WiComThiefNear(50, 10) == 0) {
                    break;
                }
                if (BoardPlayerCoinsGet(cur) < 5) {
                    continue;
                }
                break;
            case ITEM3_CELLULAR_SHOPPER:
                if (GWSystem.max_turn == GWSystem.turn || BoardPlayerCoinsGet(cur) < 5) {
                    continue;
                }
                break;
            case ITEM3_MAGIC_LAMP:
                if (WiComThiefNear(60, 10) == 0) {
                    break;
                }
                if (BoardPlayerCoinsGet(cur) < 20) {
                    continue;
                }
                if (WiComPool(WI_COM_MAGIC) != 0) {
                    continue;
                }
                break;
            case ITEM3_DUELING_GLOVE:
                if (BoardPlayerCoinsGet(cur) < 10 && WiComSlotsVsTurns() == 0) {
                    continue;
                }
                break;
            case ITEM3_LUCKY_LAMP:
                if (WiComPool(WI_COM_LUCKY) != 0) {
                    continue;
                }
                break;
        }
        results[slot] = item;
    }
    best = 0;
    i = 0;
    for (j = 0; j < 3; j++) {
        item = results[j];
        if (item < 0 || item >= 19) {
            continue;
        }
        if (GWSystem.max_turn == GWSystem.turn && item == ITEM3_WACKY_WATCH) {
            return j;
        }
        if (best < wiItemPrio[item]) {
            i = j;
            best = wiItemPrio[item];
        }
    }
    return (best == 0) ? -1 : i;
}

/* item3ComUseHook: decided once per turn (com.c and the item menu both ask) */
static s32 WiComUse(s32 player)
{
    s32 key = (GWSystem.turn << 8) | (player << 6) | ((GWPlayer[player].items[0] ^ GWPlayer[player].items[1] * 3
                                                       ^ GWPlayer[player].items[2] * 7) & 0x3F);

    if (key != wiComUseKey) {
        wiComUseKey = key;
        wiComUseSlot = WiComUseDecide(player);
    }
    return wiComUseSlot;
}

/* item3ComShopTreeHook: the shop's trees (func_8011B4EC go in, func_8011B188 key / second look) */
static s32 WiComShopTree(s32 player, s32 kind)
{
    switch (kind) {
        case 0:
            return WiComPool(wiComShopIn[wiShopNo]);
        case 1:
            return WiComPool(wiComShopKey[wiShopNo]);
        case 2:
            return WiComPool(wiComShopMore[wiShopNo]);
    }
    return -1;
}

/* item3ComTargetHook */
static s32 WiComTarget(s32 player, s32 id)
{
    switch (id) {
        case ITEM3_POISON_MUSHROOM:
            return wiTgtPoison;
        case ITEM3_REVERSE_MUSHROOM:
            return wiTgtReverse;
        case ITEM3_PLUNDER_CHEST:
            return wiTgtPlunder;
        case ITEM3_BARTER_BOX:
            return wiTgtBarter;
    }
    return -1;
}

/* ---- Koopa Bank (func_8010BBF0 at 34 / 89): passing pays 5 coins in, landing takes them all. The coin pile
   (func_801080BC): MP3 model 0x1E x5 at 146 / 147, one per 10 coins banked ---- */
static const s16 wiBankCoinMasu[2] = { 146, 147 }; /* D_8011B6AC, by nearness to 34 / 89 */
static const float wiBankCoinOfs[5][3] = {         /* D_8011B6B0 */
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float wiBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 wiBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 WiBankGet(void)
{
    return (WI_BANK_HI << 8) | WI_BANK_LO;
}

static void WiBankCoinHide(void)
{
    s32 count = (WiBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (wiBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(wiBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void WiBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    WI_BANK_HI = (u8)(coins >> 8);
    WI_BANK_LO = (u8)coins;
    WiBankCoinHide();
}

static void WiBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        wiBankCoinMdl[i] = BoardModelCreate(WI_FILE(WI_FILE_BANK_COIN), NULL, 1);
        WiMasuPos(wiBankCoinMasu[i / 5], &pos);
        BoardModelPosSet(wiBankCoinMdl[i], pos.x + wiBankCoinOfs[slot][0] * WI_U, pos.y + wiBankCoinOfs[slot][1] * WI_U,
            pos.z + wiBankCoinOfs[slot][2] * WI_U);
        BoardModelRotSet(wiBankCoinMdl[i], wiBankCoinRot[slot][0], 0.0f, wiBankCoinRot[slot][1]);
        BoardModelScaleSet(wiBankCoinMdl[i], WI_MDL, WI_MDL, WI_MDL);
    }
    WiBankCoinHide();
}

static void WiBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (wiBankCoinMdl[i] >= 0) {
            BoardModelKill(wiBankCoinMdl[i]);
            wiBankCoinMdl[i] = -1;
        }
    }
}

static void WiBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = WiBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            WiSay(0x1201, coins, bank + coins);
            WiBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            WiSay(0x1202, bank, -1);
        }
        else {
            WiSay(0x1200, bank + 5, -1);
            WiBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        WiSay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        WiBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: happy */
        HuPrcSleep(30);
    }
    else {
        WiSay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates (func_8010B088 at 131 / 137 and 150 / 130, the corridors through 136 and 141): from
   inside (came from 136 / 141) the player walks out; from outside the key opens it, else he turns back ---- */
static BOOL WiHasKey(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void WiGateExec(s32 player, s32 mp3, s32 back)
{
    static const s16 gate[4] = { 131, 137, 150, 130 };
    static const s16 turn[4] = { 93, 94, 149, 21 };   /* (1, 1) rev, (1, 5), (6, 14) rev, (6, 5) */
    static const s16 through[4] = { 136, 136, 141, 141 };
    s32 g, next;

    for (g = 0; g < 4; g++) {
        if (gate[g] == mp3) {
            break;
        }
    }
    if (g == 4) {
        return;
    }
    if (back == through[g]) {
        next = MP4(turn[g]); /* walking out */
    }
    else {
        Mp3ViewZoomMotWait(1.6f);
        WiVibrate(player, 1);
        if (WiHasKey(player) && Item3GateKeyAsk(player)) {
            next = MP4(through[g]);
        }
        else {
            if (!WiHasKey(player)) {
                WiSay(0x4106, -1, -1);
            }
            next = MP4(turn[g]);
        }
        Mp3ViewZoomMotWait(1.3f);
    }
    Mp3NavLinksSet(MP4(mp3), 1, &next);
}

/* ---- the centre (func_801091EC): the arrow light runs round the four arrows (func_80108F94); A (or a COM's
   choice) jumps onto the centre and the lit arrow sends the player on; no jump in 150 MP3 frames: on from 119 ---- */
static const s16 wiArrowMasu[4] = { 0x6E, 0x6F, 0x98, 0x6D }; /* 110 111 152 109 */
static const s16 wiArrowNext[4] = { 110, 111, -1, 109 };      /* D_8011E12C/13C: (4, 0) (3, 0) back (5, 0) */
static const u8 wiArrowDelay[10] = { 2, 4, 4, 4, 8, 8, 8, 8, 8, 8 };
static const s32 wiComChaseA[4] = { 50, 70, 90, 100 }; /* D_8011E10C: the lit arrow is the one it wants */
static const s32 wiComChaseB[4] = { 10, 7, 3, 0 };     /* D_8011E11C: any arrow */
static const WiCom wiComArrow1[] = { { 4, 0, 0x0C97ED55, NULL }, { 3, 8, 0x0C97ED55, NULL }, { 0, 0, 0, NULL } }; /* D_8011C030 */
static const WiCom wiComArrow[] = { { 2, 0x18, 0, wiComArrow1 }, { 2, 0x60, 0x0C97ED55, NULL }, { 0, 0, 0, NULL } }; /* D_8011C054 */
static const WiCom wiComArrow2[] = { { 2, 0x80, 0x0C97ED55, NULL }, { 0, 0, 0, NULL } }; /* D_8011C078 */

typedef struct {
    s32 state;  /* func_80108F94's user_data: 0 running, 1 stopped (flash), 2 done; 3 = the process ended */
    s32 lit;    /* D_8011E338 */
    s32 picked; /* D_8011E334 */
    s16 mdl;
} WiArrow;
static WiArrow wiArrow;

static void WiArrowProc(void)
{
    Vec pos;
    s32 delay = wiArrowDelay[BoardRandMod(10)];
    s32 idx = BoardRandMod(4);
    s32 played = 0;
    s32 t;

    wiArrow.mdl = BoardModelCreate(WI_FILE(WI_FILE_ARROW), NULL, 0);
    BoardModelScaleSet(wiArrow.mdl, WI_MDL * 1.1f, WI_MDL * 1.1f, WI_MDL * 1.1f);
    while (wiArrow.state == 0) {
        idx = (idx + 1) & 3;
        wiArrow.lit = idx;
        WiMasuPos(wiArrowMasu[idx], &pos);
        pos.z -= 1.0f * WI_U;
        BoardModelPosSetV(wiArrow.mdl, &pos);
        BoardModelRotSet(wiArrow.mdl, 0.0f, 180.0f - idx * 90.0f, 0.0f);
        WiSePlay(0x1B6);
        for (t = 0; t < (delay - 1) * 2 && wiArrow.state == 0; t++) {
            HuPrcVSleep();
        }
    }
    wiArrow.picked = idx;
    WI_SLEEP(10);
    t = 0;
    while (wiArrow.state != 2) {
        if (!played) {
            WiSePlay(0x1B7);
            played = 1;
        }
        t++;
        BoardModelVisibilitySet(wiArrow.mdl, !((t >> 1) & 2));
        HuPrcVSleep();
    }
    BoardModelKill(wiArrow.mdl);
    wiArrow.mdl = -1;
    wiArrow.state = 3;
    HuPrcEnd();
}

static void WiCentreExec(s32 player)
{
    Vec centre, at119;
    s32 com = 0, i, next;
    BOOL jumped = FALSE;

    /* MP4 walked him onto 153; MP3 keeps him on 119 until the jump */
    WiMasuPos(119, &at119);
    WiMasuPos(0x99, &centre);
    BoardPlayerPosSetV(player, &at119);
    WiPlayerFace(player, &centre);
    Mp3ViewZoomMotWait(1.0f);
    BoardCameraTargetSpaceSet(MP4(0x99));
    memset(&wiArrow, 0, sizeof(wiArrow));
    wiArrow.mdl = -1;
    HuPrcChildCreate(WiArrowProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
    WI_SLEEP(30);
    if (GWPlayer[player].com) {
        if (WiComTree(wiComArrow)) {
            com = 1;
            com |= WiComTree(wiComArrow2) ? 2 : 0;
        }
    }
    /* 150 MP3 frames = 300 MP4 frames. v17z399 (Kyle 12-18: "I couldn't do anything but wait to tell me i failed
       to jump"): A is read on every MP4 frame. HuPadBtnDown holds a press for one frame only, and the loop used
       to sleep two frames (WI_SLEEP(1)) between reads. CPUs still decide once per MP3 frame. */
    for (i = 0; i < 300; i++) {
        if (GWPlayer[player].com) {
            if (!(i & 1) && ((wiArrow.lit == com && BoardRandMod(100) < wiComChaseA[GWPlayer[player].diff & 3])
                || BoardRandMod(100) < wiComChaseB[GWPlayer[player].diff & 3])) {
                jumped = TRUE;
            }
        }
        else if (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) {
            jumped = TRUE;
        }
        if (jumped) {
            break;
        }
        HuPrcVSleep();
    }
    if (!jumped) {
        wiArrow.state = 2;
        WiSay(0x1000, -1, -1);
        next = MP4(3);
    }
    else {
        WiVoicePlay(player, 0x3A);
        WiPlayerHop(player, &centre, 31, 16.0f, -0.95f);
        WiVibrate(player, 2);
        WiVoicePlay(player, 0x31);
        wiArrow.state = 1;
        WI_SLEEP(40);
        wiArrow.state = 2;
        if (wiArrowNext[wiArrow.picked] >= 0) {
            next = MP4(wiArrowNext[wiArrow.picked]);
        }
        else {
            /* the back arrow: down to 119 and on from 3 */
            WiVoicePlay(player, 0x3A);
            WiPlayerHop(player, &at119, 14, 15.0f, -2.0f);
            WiVoicePlay(player, 0x31);
            next = MP4(3);
        }
    }
    while (wiArrow.state != 3) {
        HuPrcVSleep();
    }
    if (next == MP4(3)) {
        WiWalkJump(player, 119, 1); /* on from 119 like a player who came up from 1 */
        Mp3NavLinksSet(MP4(119), 1, &next);
    }
    else {
        Mp3NavLinksSet(MP4(153), 1, &next);
    }
    BoardCameraTargetPlayerSet(player);
    Mp3ViewZoomMotWait(1.3f);
}

/* ---- the pipe trap at 124 / 125 (func_8010A860): 1 in 2 the player drops down the pipe and comes out at 0x8B,
   hops to 0x8A and walks on from 138; the holes at 132 / 118 / 134 (func_8011A30C) always do ---- */
static void WiPipeExec(s32 player, BOOL trap, s32 mp3)
{
    static const s16 holeEdge[3] = { 0x85, 0x78, 0x87 }; /* D_8011E214 */
    Vec pos, to;
    s16 burst = -1, smoke = -1;
    float scale, y;
    s32 t;

    if (trap) {
        WI_SLEEP(30);
        BoardPlayerPosGet(player, &pos);
        burst = BoardModelCreate(WI_FILE(WI_FILE_BURST), NULL, 0);
        smoke = BoardModelCreate(WI_FILE(WI_FILE_SMOKE), NULL, 0);
        BoardModelPosSetV(burst, &pos);
        BoardModelPosSetV(smoke, &pos);
        BoardModelScaleSet(burst, WI_MDL, WI_MDL, WI_MDL);
        BoardModelScaleSet(smoke, WI_MDL, WI_MDL, WI_MDL);
        WiSePlay(0x1BD);
        WiVoicePlay(player, 0x286);
        WiVibrate(player, 4);
    }
    else {
        WiMasuPos(holeEdge[(mp3 == 0x84) ? 0 : (mp3 == 0x76) ? 1 : 2], &to);
        WiPlayerFace(player, &to);
        WiPlayerHop(player, &to, 10, 10.0f, -1.4f);
        WiSePlay(0x1BC);
        WiVibrate(player, 2);
    }
    /* sink and shrink (MP3's velocity.x is the height offset) */
    BoardPlayerPosGet(player, &pos);
    y = 0.0f;
    scale = 1.0f;
    for (t = 0; y >= (trap ? -25.0f : -3.0f); t++) {
        if (!(t & 1)) {
            y -= trap ? 3.0f : 1.0f;
            scale -= 0.1f;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
        }
        BoardPlayerScaleSet(player, scale, scale, scale);
        BoardPlayerPosSet(player, pos.x, pos.y + y * WI_U, pos.z);
        HuPrcVSleep();
    }
    BoardPlayerScaleSet(player, 0.0f, 0.0f, 0.0f);
    WiWipe(WIPE_MODE_OUT);
    if (burst >= 0) {
        BoardModelKill(smoke);
        BoardModelKill(burst);
    }
    WiMasuPos(0x8B, &pos);
    y = -4.0f;
    BoardPlayerPosSet(player, pos.x, pos.y + y * WI_U, pos.z);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMoveSet(0);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
    WiWipe(WIPE_MODE_IN);
    WiSePlay(0x1BC);
    scale = 0.0f;
    for (t = 0; y <= 15.0f; t++) {
        if (!(t & 1)) {
            y += 1.5f;
            scale += 0.08f;
            if (scale > 1.0f) {
                scale = 1.0f;
            }
        }
        BoardPlayerScaleSet(player, scale, scale, scale);
        BoardPlayerPosSet(player, pos.x, pos.y + y * WI_U, pos.z);
        HuPrcVSleep();
    }
    BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
    WiMasuPos(0x8A, &to);
    WiPlayerFace(player, &to);
    WiPlayerHop(player, &to, 14, 10.0f, -1.5f);
    if (trap) {
        WiSay(0x0E00, -1, -1);
    }
    WiWalkJump(player, 0x8A, 92); /* MBMoveMasuSet(-1, 1, 7) + MBMoveBackMasuSet(-1, 1, 0) */
}

/* ---- the north-west island's colour (func_8011A2A0 picks one of ten a round, never the same type twice in a
   row; func_8011A1E8 paints the 17 spaces, not the Star) ---- */
static const s16 wiColorMasu[17] = { 32, 35, 36, 37, 38, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51 }; /* D_8011CBF8 */
static const u8 wiColorType[10] = { 1, 1, 2, 2, 6, 6, 12, 9, 15, 5 };                                  /* D_8011CC1C */

static s32 WiMp4Type(s32 mp3Type)
{
    switch (mp3Type) {
        case MP3_SPACE_BLUE:
            return 1;
        case MP3_SPACE_RED:
            return 2;
        case MP3_SPACE_BOWSER:
            return 3;
        case MP3_SPACE_BATTLE:
            return 5;
        case MP3_SPACE_HAPPENING:
            return 6;
        case MP3_SPACE_CHANCE:
            return MP3_MP4TYPE_CHANCE;
        case MP3_SPACE_ITEM:
            return MP3_MP4TYPE_ITEM;
        case MP3_SPACE_BANK:
            return MP3_MP4TYPE_BANK;
        case MP3_SPACE_GAMEGUY:
            return MP3_MP4TYPE_GAMEGUY;
    }
    return 1;
}

static void WiColorApply(void)
{
    s32 i, t;

    if (WI_COLOR >= 10) {
        return;
    }
    t = wiColorType[WI_COLOR];
    for (i = 0; i < 17; i++) {
        if (wiColorMasu[i] == 39 || wiColorMasu[i] == 47) {
            continue; /* the two star spots on the island keep MP4's star type (the Star moves there) */
        }
        if (OrbSpaceIs(MP4(wiColorMasu[i]))) {
            continue; /* v17z402: an Item Space turned Orb Space (orb.c OrbMp3SpacesFix) stays one */
        }
        Mp3SpaceTypeSet(MP4(wiColorMasu[i]), t);
        BoardSpaceTypeSet(0, MP4(wiColorMasu[i]), WiMp4Type(t));
    }
}

static void WiColorPick(void)
{
    s32 next, prev;

    do {
        next = BoardRandMod(10);
        prev = WI_COLOR;
    } while (prev < 10 && wiColorType[prev] == wiColorType[next]);
    WI_COLOR = next;
}

/* -3 (func_8011A2A0) once a round, -2 (func_8011A1E8) paints */
static void WiColorRound(void)
{
    if (WI_COLOR >= 10 || WI_COLOR_ROUND != (u8)GWSystem.turn) {
        WiColorPick();
        WI_COLOR_ROUND = (u8)GWSystem.turn;
        WiColorApply();
        BowserModeBoardRecheck(); /* Bowser Mode: a trap on a space that is no longer blue or red goes back to him */
        return;
    }
    WiColorApply();
}

/* ---- Happening: the dynamite (func_80119748 at 1 4 6 8 55 77): one less each time; at 0 it blows and everyone on
   the road round it loses all their coins, then it is 5 again ---- */
static const s16 wiBlastMasu[14] = { 3, 4, 5, 6, 7, 8, 9, 10, 55, 66, 77, 88, 1, 119 }; /* D_8011CBD8 */
static char *wiBombNum[4] = { "1", "2", "3", "4" };

static BOOL WiOnBlastRoad(s32 player)
{
    s32 j;

    for (j = 0; j < 14; j++) {
        if (GWPlayer[player].space_curr == MP4(wiBlastMasu[j])) {
            return TRUE;
        }
    }
    return FALSE;
}

static void WiBombCountShow(void);
static void WiBlastWatch(s16 mdl, s32 which);

static void WiBombExec(s32 player)
{
    s16 blast[3] = { -1, -1, -1 };
    Vec pos;
    s32 i, mask = 0;

    if (WI_BOMB == 1) {
        WiSePlay(0x1BA);
    }
    BoardCameraTargetSpaceSet(MP4(0x94));
    WI_SLEEP(35);
    if (WI_BOMB > 0) {
        WI_BOMB--;
    }
    WiBombCountShow();
    if (WI_BOMB != 0) {
        WiSePlay(0x1B8);
        for (i = 0; i < 4; i++) {
            if (WiOnBlastRoad(i)) {
                WiVibrate(i, 3);
            }
        }
        WI_SLEEP(20);
        BoardWinCreate(2, WiMesGet(0x0F00), -1);
        BoardWinInsertMesSet(PPC_MES_PTR(wiBombNum[WI_BOMB - 1]), 0);
        BoardWinWait();
        BoardWinKill();
    }
    else {
        WiSePlay(0x1B9);
        Mp3ViewZoomMotWait(1.0f);
        WI_SLEEP(20);
        for (i = 0; i < 4; i++) {
            if (WiOnBlastRoad(i)) {
                mask |= 1 << i;
                WiVibrate(i, 4);
            }
            else {
                WiVibrate(i, 2);
            }
        }
        WiSePlay(0x1BB);
        WiMasuPos(0x94, &pos);
        for (i = 0; i < 3; i++) {
            blast[i] = BoardModelCreate(WI_FILE(WI_FILE_BLAST + i), NULL, 0);
            BoardModelPosSetV(blast[i], &pos);
            BoardModelScaleSet(blast[i], 25.0f * WI_MDL, 25.0f * WI_MDL, 25.0f * WI_MDL);
            BoardModelMotionStart(blast[i], 0, HU3D_MOTATTR_NONE); /* its MTN1, once (func_80119698) */
            WiBlastWatch(blast[i], i);
            WI_SLEEP(12);
        }
        for (i = 0; i < 4; i++) {
            if (mask & (1 << i)) {
                BoardPlayerMotionShiftSet(i, 6, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 4: shock */
                WiVoicePlay(i, 0x286);
            }
        }
        WI_SLEEP(40);
        for (i = 0; i < 4; i++) {
            if ((mask & (1 << i)) && BoardPlayerCoinsGet(i) > 0) {
                BoardPlayerCoinsAdd(i, -BoardPlayerCoinsGet(i));
            }
        }
        if (mask) {
            HuAudFXPlay(15);
        }
        WI_SLEEP(30);
        for (i = 0; i < 4; i++) {
            if (mask & (1 << i)) {
                BoardPlayerIdleSet(i);
            }
        }
        WI_BOMB = 5;
        WiBombCountShow();
        Mp3ViewZoomMotWait(1.6f);
    }
    BoardCameraTargetPlayerSet(player);
}

static void WiBridgeTurn(s32 i);
static void WiNavSet(void);

/* ---- Happening: the bridges (func_80119E00 at 27 28 52 56): both bridges turn, the roads change ---- */
static void WiCamCut(s32 space, s32 player)
{
    WiWipe(WIPE_MODE_OUT);
    if (space > 0) {
        BoardCameraTargetSpaceSet(space);
    }
    else {
        BoardCameraTargetPlayerSet(player);
    }
    BoardCameraMoveSet(0);
    HuPrcVSleep();
    BoardCameraMoveSet(1);
    WiWipe(WIPE_MODE_IN);
}

static void WiBridgeExec(s32 player, s32 mp3)
{
    static const s16 bridgeMasu[2] = { 0x75, 0x70 };
    s32 index = (mp3 == 0x34 || mp3 == 0x38) ? 0 : 1;

    BoardCameraTargetSpaceSet(MP4(bridgeMasu[index]));
    WI_SLEEP(35);
    WiBridgeTurn(index); /* 0x75 is bridge 0 (117), 0x70 bridge 1 (112) */
    index ^= 1;
    WiCamCut(MP4(bridgeMasu[index]), player);
    WiBridgeTurn(index);
    WiSay(0x1100, -1, -1);
    WI_BRIDGE ^= 1;
    WiNavSet();
    WiCamCut(0, player);
}

/* ---- the board's props (func_80108764 .. func_80108A2C): the pipe at 0x8B (0x13/0x186), the three hole covers at
   133 / 120 / 135 (0x185), the dynamite at 0x94 (0x189, its counter = HmfAnim 0x18A frame boardData count, here one
   model per digit, files 77-82) and the two bridges at 117 / 112 (0x187 with its own MTN1 motion, turned from 115 to
   116 and from 113 to 151). Bridge i stands at the motion's end while the bridges are in state i (func_8001C6A8 1000) ---- */
#define WI_FILE_HOLE 70   /* 0x13/0x185 */
#define WI_FILE_PIPE 71   /* 0x13/0x186 */
#define WI_FILE_BRIDGE 72 /* 0x13/0x187 */
#define WI_FILE_COUNT 77  /* + 0..5: 0x13/0x189 showing 0 .. 5 */
static s16 wiPropMdl[7] = { -1, -1, -1, -1, -1, -1, -1 }; /* pipe, 3 holes, (unused), 2 bridges */
static s16 wiCountMdl[6] = { -1, -1, -1, -1, -1, -1 };

/* func_8001C814: MP3 HMF motion flags 1 pause, 2 loop, 4 reverse: clear `clr`, set `set` */
static void WiMotFlags(s16 mdl, s32 clr, s32 set)
{
    static const u32 attr[3] = { HU3D_MOTATTR_PAUSE, HU3D_MOTATTR_LOOP, HU3D_MOTATTR_REV };
    s32 i;

    for (i = 0; i < 3; i++) {
        if (clr & (1 << i)) {
            BoardModelAttrReset(mdl, attr[i]);
        }
        if (set & (1 << i)) {
            BoardModelAttrSet(mdl, attr[i]);
        }
    }
}

static s16 WiPropCreate(s32 file, s32 mp3)
{
    Vec pos;
    s16 mdl = BoardModelCreate(WI_FILE(file), NULL, 0);

    WiMasuPos(mp3, &pos);
    BoardModelPosSetV(mdl, &pos);
    BoardModelScaleSet(mdl, WI_MDL, WI_MDL, WI_MDL);
    return mdl;
}

/* func_801088B4 */
static void WiBombCountShow(void)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (wiCountMdl[i] >= 0) {
            BoardModelVisibilitySet(wiCountMdl[i], i == WI_BOMB);
        }
    }
}

/* func_80119698: a blast plays its motion once, then goes */
/* v17z399 (Kyle 12-18: "the explosion set piece doesn't display an explosion"): the blast's look is in MP3's
   material colour tracks (MTN1 kind 0x08 'cI': colour and alpha per material, linear keys in MP3 frames), not in
   its shape motion; without them the materials kept their file colours. w36-test3 files 74-76 keep MP3's
   material order (permat), and the colours are played here each frame, as Deep Bloober Sea's torpedo blast does. */
#include "mp3board/wi_blast.inc"

static void WiBlastStep(s16 mdl, s32 which)
{
    HSFDATA *hsf;
    const u8 *a, *b;
    float t, f;
    s32 i, j, k, end, first;
    u8 c[4];

    if (mdl < 0 || BoardModelIDGet(mdl) < 0) {
        return;
    }
    hsf = Hu3DData[BoardModelIDGet(mdl)].hsf;
    if (hsf == NULL) {
        return;
    }
    first = 0;
    for (i = 0; i < which; i++) {
        first += wiBlastMats[i];
    }
    for (i = 0; i < wiBlastMats[which] && i < hsf->materialNum; i++) {
        t = BoardModelMotionTimeGet(mdl) / 2.0f; /* keys at 2x the MP3 frame */
        k = wiBlastStart[first + i];
        end = wiBlastStart[first + i + 1] - 1;
        while (k < end && t >= wiBlastKey[k][4]) {
            t -= wiBlastKey[k][4];
            k++;
        }
        a = wiBlastKey[k];
        b = (k < end) ? wiBlastKey[k + 1] : a;
        f = (a[4] != 0) ? t / a[4] : 0.0f;
        if (f > 1.0f) {
            f = 1.0f;
        }
        for (j = 0; j < 4; j++) {
            c[j] = a[j] + (b[j] - a[j]) * f;
        }
        hsf->material[i].color[0] = c[0];
        hsf->material[i].color[1] = c[1];
        hsf->material[i].color[2] = c[2];
        hsf->material[i].invAlpha = 1.0f - c[3] / 255.0f;
    }
}

static void WiBlastProc(void)
{
    s32 data = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s16 mdl = (s16)(data & 0xFFFF);
    s32 which = (data >> 16) & 3;
    s32 t;

    for (t = 0; t < 600 && !BoardModelMotionEndCheck(mdl); t++) {
        WiBlastStep(mdl, which);
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    HuPrcEnd();
}

static void WiBlastWatch(s16 mdl, s32 which)
{
    HUPROCESS *proc;

    WiBlastStep(mdl, which);
    proc = HuPrcChildCreate(WiBlastProc, 0x2004, 0x1000, 0, boardMainProc);
    proc->user_data = (void *)(intptr_t)((((u32)which << 16) | (u16)mdl));
}

static void WiPropsCreate(void)
{
    static const s16 holeMasu[3] = { 133, 120, 135 };  /* D_8011B81C */
    static const s16 bridgeMasu[2] = { 117, 112 };     /* D_8011B830 */
    static const s16 bridgeDir[2][2] = { { 115, 116 }, { 113, 151 } }; /* D_8011B834 */
    Vec a, b;
    s32 i;

    wiPropMdl[0] = WiPropCreate(WI_FILE_PIPE, 0x8B);
    for (i = 0; i < 3; i++) {
        wiPropMdl[1 + i] = WiPropCreate(WI_FILE_HOLE, holeMasu[i]);
    }
    for (i = 0; i < 6; i++) {
        wiCountMdl[i] = WiPropCreate(WI_FILE_COUNT + i, 0x94);
    }
    WiBombCountShow();
    for (i = 0; i < 2; i++) {
        wiPropMdl[5 + i] = WiPropCreate(WI_FILE_BRIDGE, bridgeMasu[i]);
        WiMasuPos(bridgeDir[i][0], &a);
        WiMasuPos(bridgeDir[i][1], &b);
        BoardModelRotSet(wiPropMdl[5 + i], 0.0f, atan2d(b.x - a.x, b.z - a.z), 0.0f);
        BoardModelMotionStart(wiPropMdl[5 + i], 0, HU3D_MOTATTR_NONE);
        if (WI_BRIDGE == i) {
            BoardModelMotionTimeSet(wiPropMdl[5 + i], BoardModelMotionMaxTimeGet(wiPropMdl[5 + i]));
        }
        else {
            BoardModelMotionTimeSet(wiPropMdl[5 + i], 0.0f);
        }
        WiMotFlags(wiPropMdl[5 + i], 6, 1);
    }
}

static void WiPropsKill(void)
{
    s32 i;

    for (i = 0; i < 7; i++) {
        if (wiPropMdl[i] >= 0) {
            BoardModelKill(wiPropMdl[i]);
            wiPropMdl[i] = -1;
        }
    }
    for (i = 0; i < 6; i++) {
        if (wiCountMdl[i] >= 0) {
            BoardModelKill(wiCountMdl[i]);
            wiCountMdl[i] = -1;
        }
    }
}

/* func_80119E00: the bridge in use plays its motion backwards to 0 (flags 3 -> 4, wait for time 0),
   the other one forwards to its end (flags 7 -> 0, MBModelMotionWait) */
static void WiBridgeTurn(s32 i)
{
    s16 mdl = wiPropMdl[5 + i];
    s32 t;

    if (WI_BRIDGE == i) {
        WiSePlay(0x1BE);
        WiMotFlags(mdl, 3, 4);
        for (t = 0; t < 600 && BoardModelMotionTimeGet(mdl) > 0.0f; t++) {
            HuPrcVSleep();
        }
    }
    else {
        WiSePlay(0x1BF);
        WiMotFlags(mdl, 7, 0);
        for (t = 0; t < 600 && !BoardModelMotionEndCheck(mdl); t++) {
            HuPrcVSleep();
        }
    }
}

/* MBHatenaFuncSet(func_8011A110) */
static s32 WiHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 mp3 = MP3(GWPlayer[player].space_curr);

    WI_SLEEP(4);
    switch (mp3) {
        case 1:
        case 4:
        case 6:
        case 8:
        case 0x37:
        case 0x4D:
            WiBombExec(player);
            break;
        default:
            WiBridgeExec(player, mp3);
            break;
    }
    return 0;
}

/* ---- walking ---- */
static s32 WiWalk(s32 player, s32 space, s32 back)
{
    s32 mp3 = MP3(space);
    const Mp3NavRow *row;
    s32 next[3], i;

    if (WI_BRIDGE == 1) { /* the rows of bridge state 1 */
        for (row = wiNavTbl1; row->space != 0; row++) {
            if (row->space == space && row->back == back) {
                for (i = 0; i < 3; i++) {
                    next[i] = (i < row->num) ? row->next[i] : 0;
                }
                Mp3NavLinksSet(space, row->num, next);
                break;
            }
        }
    }
    switch (mp3) {
        case 34:
        case 89:
            WiBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case 108:
        case 121:
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                wiShopNo = (mp3 == 108) ? 0 : 1; /* D_8011C8C8 */
                Item3ShopExec(player, -1, FALSE); /* func_8010C9EC */
            }
            break;

        case 127:
            Item3BooStealExec(player, FALSE); /* func_8010F20C */
            break;

        case 131:
        case 137:
        case 150:
        case 130:
            WiGateExec(player, mp3, MP3(back));
            break;

        case 153:
            WiCentreExec(player);
            break;

        case 124:
        case 125:
            if (Item3ReverseIs(player) || BoardRandMod(2) != 0) {
                break; /* the safe road */
            }
            WiPipeExec(player, TRUE, mp3);
            break;

        case 132:
        case 118:
        case 134:
            WiPipeExec(player, FALSE, mp3);
            break;
    }
    return 0;
}

/* v17z399 (Kyle 12-18: "the character steps on it then teleports to the space before it"): MP3 stops the player
   on 119 below the arrow platform; MP4 walked him up onto 153 and WiCentreExec put him back on 119. The walk
   from 119 onto 153 is skipped: he stays on 119 and the platform event (WiWalk 153) starts there. */
static BOOL WiStep(s32 player, s32 to)
{
    return to == MP4(153) && GWPlayer[player].space_curr == MP4(119);
}

static BOOL WiMoveStart(s32 player)
{
    WiColorRound();
    return FALSE;
}

static BOOL WiItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        Mp3BowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static BOOL WiLand(s32 player, s32 space)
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
            GWPlayer[player].color = 3; /* the bank paid out on the way in (WiWalk) */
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

static Mp3BoardDef wiDef = { wiNavTbl, WiWalk, WiLand, WiStarNext, WiMoveStart, WiStep };

/* the ways of the bridges' state now: WiWalk sets them for a hero as he steps there, this is for Bowser Mode's own
   Bowser, who asks the table (Mp3NavApply). Off, the table stays as it was. */
static Mp3NavRow wiNavNow[sizeof(wiNavTbl) / sizeof(wiNavTbl[0]) + sizeof(wiNavTbl1) / sizeof(wiNavTbl1[0])];

static void WiNavSet(void)
{
    s32 i, n = 0;

    wiDef.nav = wiNavTbl;
    if (!BowserModeIsActive() || WI_BRIDGE != 1) {
        return;
    }
    for (i = 0; wiNavTbl1[i].space != 0; i++) { /* the first row that fits counts */
        wiNavNow[n++] = wiNavTbl1[i];
    }
    for (i = 0; wiNavTbl[i].space != 0; i++) {
        wiNavNow[n++] = wiNavTbl[i];
    }
    wiNavNow[n] = wiNavTbl[i];
    wiDef.nav = wiNavNow;
}

/* ---- create / destroy ---- */
static s16 wiStarHostMdl = -1;
static s32 wiStarHostMotTbl[] = { WI_FILE(30), -1 };

void WaluigiCreate(void)
{
    BoardSpaceInit(WI_FILE(0));
    WiSaveInit();
    WiNavSet();
    Mp3BoardCreate(&wiDef);
    wiStarHostMdl = BoardModelCreate(WI_FILE(29), wiStarHostMotTbl, 0);
    BoardModelPosSet(wiStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(wiStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(WiHappening);
    BoardStarHostSet(wiStarHostMdl);
    BoardBooHouseHostSet(wiStarHostMdl);
    BoardLotteryHostSet(wiStarHostMdl);
    BoardShopHostSet(wiStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(377); /* Waluigi's Island bank: its events + Bowser + Chance Time (mk_mp3snd 377) */
    Item3BoardHookSet(WiItemHook);
    boardComBranchHook = WiComBranch;
    item3ComUseHook = WiComUse;
    item3ComTargetHook = WiComTarget;
    item3ComShopTreeHook = WiComShopTree;
    WiBankCoinCreate();
    WiPropsCreate();
    WiColorApply();
}

void WaluigiDestroy(void)
{
    Item3BoardHookSet(NULL);
    boardComBranchHook = NULL;
    item3ComUseHook = NULL;
    item3ComTargetHook = NULL;
    item3ComShopTreeHook = NULL;
    WiBankCoinKill();
    WiPropsKill();
    Mp3BoardKill();
    if (wiStarHostMdl != -1) {
        BoardModelKill(wiStarHostMdl);
        wiStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
