/* The Belltop: every duel map has one (duel01 func_8010DCA8 create, func_8010DB2C wind-up key, func_8010DC04 count
 * dial, func_80111DFC pass, func_80118414 after the bonus game, func_80118530 the way on; duel02-06 the same code
 * with their own spaces). Each pass hits it once: the count goes 5 -> 0, at 0 everyone plays a bonus Mini-Game
 * worth 20 / 30 / 40 coins (turn 1-10 / 11-19 / 20+, mgresultduel 10 x 2 / 3 / 4) and the count goes back to 5.
 * The wind-up key spin and the count dial are baked into the Belltop motions (make_mp3duel.py bell_motion). */
#include "duel.h"

static s16 bellMdl = -1;
static s16 bellMot[18];

static void BellMot(s32 file, BOOL loop, float speed)
{
    s16 m = bellMot[file];

    if (bellMdl < 0 || m < 0) {
        return;
    }
    Hu3DMotionSet(bellMdl, m);
    Hu3DMotionTimeSet(bellMdl, 0.0f);
    Hu3DMotionSpeedSet(bellMdl, speed);
    if (loop) {
        Hu3DModelAttrSet(bellMdl, HU3D_MOTATTR_LOOP);
    } else {
        Hu3DModelAttrReset(bellMdl, HU3D_MOTATTR_LOOP);
    }
}

static s32 BellCount(void)
{
    s32 k = DW->bell;

    return (k < 0) ? 0 : ((k > 5) ? 5 : k);
}

void DuelBellCreate(void)
{
    Vec pos;
    s32 i;

    for (i = 0; i < 18; i++) {
        bellMot[i] = -1;
    }
    bellMdl = -1;
    if (duelBoard->bellMdlSpace < 0) {
        return;
    }
    bellMdl = Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_BELL));
    if (bellMdl < 0) {
        return;
    }
    for (i = MP3D_OBJ_BELL_IDLE(0); i <= MP3D_OBJ_BELL_LAST; i++) {
        bellMot[i] = Hu3DMotionCreateFile(MP3D_FILE_OBJ(i));
    }
    Hu3DModelCameraSet(bellMdl, 1);
    Hu3DModelLayerSet(bellMdl, 1);
    /* ovl 0x81 D_80101C48[0x34]: scale 1.6667 */
    Hu3DModelScaleSet(bellMdl, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
    DuelSpacePos(duelBoard->bellMdlSpace, &pos);
    Hu3DModelPosSet(bellMdl, pos.x, pos.y, pos.z);
    Hu3DModelRotSet(bellMdl, 0.0f, 0.0f, 0.0f);
    BellMot(MP3D_OBJ_BELL_IDLE(BellCount()), TRUE, 1.0f);
}

void DuelBellKill(void)
{
    if (bellMdl >= 0) {
        Hu3DModelKill(bellMdl);
    }
    bellMdl = -1;
}

static void BellWaitTime(float t)
{
    s32 guard = 0;

    while (bellMdl >= 0 && Hu3DMotionTimeGet(bellMdl) < t && guard++ < 600) {
        HuPrcVSleep();
    }
}

static void BellWaitEnd(void)
{
    s32 guard = 0;

    while (bellMdl >= 0 && !Hu3DMotionEndCheck(bellMdl) && guard++ < 600) {
        HuPrcVSleep();
    }
}

/* func_80111DFC */
void DuelBellPass(void)
{
    s32 cur = DCUR();
    s32 k = BellCount();
    Vec bell, at;
    static char coins[4];

    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelSpacePos(duelBoard->bellMdlSpace, &bell);
    DuelPlayerPosGet(cur, &at);
    DuelViewTarget(&bell);
    DuelViewZoomMot(2.0f);
    /* the hit: motion 0x121 (sound 0x1C5 at its frame 8), then the dial turns one down (0x1C7) */
    if (k > 0) {
        BellMot(MP3D_OBJ_BELL_HIT(k), FALSE, 1.0f);
        BellWaitTime(16.0f);
        DuelFX(0x1C5, 0x316);
        BellWaitTime(2.0f * 29);
        DuelFX(0x1C7, 0x30A);
        BellWaitEnd();
        DW->bell = k - 1;
    }
    if (DW->bell != 0) {
        DuelFX(0x207, 0x307);
        BellMot(MP3D_OBJ_BELL_RING(DW->bell), FALSE, (5.0f - DW->bell) / 4.0f + 1.0f);
        DUEL_SLEEP(24);
        BellMot(MP3D_OBJ_BELL_IDLE(DW->bell), TRUE, 1.0f);
    } else {
        DuelFX(0x1C6, 0x34A);
        BellMot(MP3D_OBJ_BELL_LAST, FALSE, 1.0f);
        BellWaitEnd();
        coins[0] = (DW->turn < 11) ? '2' : ((DW->turn >= 20) ? '4' : '3');
        coins[1] = '0';
        coins[2] = 0;
        DuelFX(0x2A7, 0x34A);
        DuelMesId(-1, 0x1F30, coins, NULL);
        DuelWinClose();
        DuelBellBonusEnd();
        DW->resume = 2; /* main.c DUEL_RESUME_WALK */
        DuelMgStart(MP3DUEL_MG_BONUS, (coins[0] - '0') * 10);
        /* only back here when no duel Mini-Game is installed */
        DW->resume = 0;
        DuelBellReset();
    }
    DuelViewTarget(&at);
    DuelViewZoomMot(1.7f);
}

/* mgresultduel func_80106744: at 0 the dial turns back to 5 */
void DuelBellReset(void)
{
    if (DW->bell == 0) {
        DW->bell = 5;
    }
    if (bellMdl >= 0) {
        BellMot(MP3D_OBJ_BELL_IDLE(BellCount()), TRUE, 1.0f);
    }
}

/* func_80118414: the player who did not hit it waits at the bell (between bellSpace and the Belltop) and goes
   on from there next turn, choosing the way (nn -2 marks it for DuelBellWay) */
void DuelBellBonusEnd(void)
{
    s32 other = DCUR() ^ 1;
    MP3DUELPLAYER *p = DP(other);
    s8 chain, idx;
    Vec a, b, mid, f, r;

    DuelSpaceFind(duelBoard->bellSpace, &chain, &idx);
    DuelPosSet(other, chain, idx);
    p->rev = 0;
    DuelSpacePos(duelBoard->bellSpace, &a);
    DuelSpacePos(duelBoard->bellMdlSpace, &b);
    mid.x = (a.x + b.x) * 0.5f;
    mid.y = (a.y + b.y) * 0.5f;
    mid.z = (a.z + b.z) * 0.5f;
    p->nnlink = p->nnidx = duelBoard->bellEndMark;
    f = mid;
    r = mid;
    f.x += duelBoard->bellEndOfs[0][0] * MP3D_UNIT;
    f.z += duelBoard->bellEndOfs[0][1] * MP3D_UNIT;
    r.x += duelBoard->bellEndOfs[1][0] * MP3D_UNIT;
    r.z += duelBoard->bellEndOfs[1][1] * MP3D_UNIT;
    DuelPlayerPosSet(other, &mid);
    DuelPartnerPosSet(other, 0, &f);
    DuelPartnerPosSet(other, 1, &r);
}

/* func_80118530 (act 8 on bellSpace): after the bonus game, choose the way (1 = turn round) */
void DuelBellWay(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s16 way[2];
    s32 pick;

    if (p->nnlink != -2 || p->nnidx != -2) {
        return;
    }
    p->nnlink = -1;
    p->nnidx = -1;
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    HuPrcVSleep();
    way[0] = duelBoard->bellWay[0];
    way[1] = duelBoard->bellWay[1];
    pick = DuelJunction(cur, 2, way, duelBoard->bellTree, FALSE);
    if (pick == 1) {
        s8 l = p->nlink, i = p->nidx;

        p->nlink = p->blink;
        p->nidx = p->bidx;
        p->blink = l;
        p->bidx = i;
        p->rev |= 1;
        DuelPlayerPlace(cur);
    }
}

/* ---- shared by the duel maps ---- */

void DuelLapEvent0(void)
{
    if (DCUR() == 0 && !(DP(0)->rev & 4)) {
        DuelPlayerMot(0, DUEL_MOT_IDLE, TRUE);
        DuelLap(0);
    }
}

void DuelLapEvent1(void)
{
    if (DCUR() == 1 && !(DP(1)->rev & 4)) {
        DuelPlayerMot(1, DUEL_MOT_IDLE, TRUE);
        DuelLap(1);
    }
}

BOOL DuelCameForward(s32 player)
{
    MP3DUELPLAYER *p = DP(player);

    return DuelSpaceGet(p->blink, p->bidx) == DuelSpaceGet(p->clink, p->cidx + 1);
}

void DuelWayPick(s16 skipFrom, s16 backFrom, s32 chain, const s16 *ways, const DTREE *tree, s16 alt, s16 altNN)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = DuelSpaceGet(p->blink, p->bidx);
    s16 w[2];

    if (back == skipFrom) {
        return;
    }
    if (back == backFrom) {
        DuelNextSet(cur, chain, 0);
        return;
    }
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelNextSet(cur, chain, 0);
    HuPrcVSleep();
    w[0] = ways[0];
    w[1] = ways[1];
    DuelStepCountShow(cur, -1);
    if (DuelJunction(cur, 2, w, tree, FALSE) != 0) {
        DuelNextSpaceSet(cur, alt);
        DuelPlayerPlace(cur); /* func_800ED788 */
        DuelNextNextSpaceSet(cur, altNN);
    }
    DuelStepCountShow(cur, duelWalkNum);
}
