/* Mr. Mover (MP3 duel map 5, overlay 0x5F "duel05"; spaces MainFS 0x13 file 581, picture HVQ dir 28).
 * Chains: 0 [37 30 9 10 12 13 40], 1 [14 15 16 17], 2 [18 19 20 21], 3 [36 29 0 11 22 23 31], 4 [24 25 26 27],
 *         5 [28 1 2 3], 6 [4 5 38 6 7 8 39].
 * The conveyor belt at the top (space 39, models 0x13/0x151 + 0x152) changes direction every turn
 * (GwSystem.current_turn & 1): from 8 / 39 you go left to 37 on odd turns, right to 36 on even ones.
 * Junctions 40 and 31 (func_80114BD4 / func_80114D24), Power-Up at the bottom (4): going back you return the way
 * you came (boardData.bytes[player * 2]: 0 = left side via 21, 1 = right side via 3).
 * Belltop at 35 (hit from 38). Start: blue 30 (player 0), red 29 (player 1).
 * Event tables D_801158B0 and D_80115D00 (tools/dumpev.py). */
#include "duel.h"
#include "comlook.h"
#include "game/hsfman.h"

#define MM_BELT_SPACE 39
#define MM_SIDE(p) DW->boardVar[p] /* MP3 GwSystem.boardData.bytes[player * 2] */

static s16 mmBeltMdl[2] = { -1, -1 };
static s16 mmBeltScroll[2] = { -1, -1 };

/* type-5 tree functions (duel05 func_80113C7C, func_80114428): look-ahead, MP3's own code in comlook.c */

static const DTREE mm_80115910[] = {
    {  5, 0x00000000, 0x0C993264, NULL, mm_80113C7C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE mm_80115928[] = {
    {  2, 0x0000000F, 0x0B56AD5A, NULL, NULL },
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x178F1E3C, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE mm_80115964[] = {
    { 21, 0x00000001, 0x00000000, mm_80115928, NULL },
    {  2, 0x0000000F, 0x0B56AD5A, NULL, NULL },
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE mm_801159AC[] = {
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x178F1E3C, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE mm_801159DC[] = {
    { 21, 0x00000001, 0x00000000, mm_801159AC, NULL },
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    { 11, 0x00060006, 0x08D1A346, NULL, NULL },
    { 11, 0x00010003, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE mm_80115A18[] = {
    { 22, 0x00000003, 0x00000000, mm_80115910, NULL },
    { 22, 0x00000002, 0x00000000, mm_80115964, NULL },
    { 22, 0x00000001, 0x00000000, mm_801159DC, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE mm_80115A48[] = {
    {  5, 0x00000000, 0x0C993264, NULL, mm_80114428 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE mm_80115A60[] = {
    {  2, 0x0000000F, 0x0B56AD5A, NULL, NULL },
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x178F1E3C, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE mm_80115A9C[] = {
    { 21, 0x00000001, 0x00000000, mm_80115A60, NULL },
    {  2, 0x0000000F, 0x0B56AD5A, NULL, NULL },
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE mm_80115AE4[] = {
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060006, 0x0A142850, NULL, NULL },
    { 11, 0x00010003, 0x178F1E3C, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE mm_80115B14[] = {
    { 21, 0x00000001, 0x00000000, mm_80115AE4, NULL },
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    { 11, 0x00060006, 0x08D1A346, NULL, NULL },
    { 11, 0x00010003, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE mm_80115B50[] = {
    { 22, 0x00000003, 0x00000000, mm_80115A48, NULL },
    { 22, 0x00000002, 0x00000000, mm_80115A9C, NULL },
    { 22, 0x00000001, 0x00000000, mm_80115B14, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
/* type-5 functions: 80113C7C 80114428 */

/* D_801156F4: belt model by turn parity (0x31 = 0x13/0x152 on even turns, 0x30 = 0x13/0x151 on odd) */
static s32 BeltOdd(void)
{
    return DW->turn & 1;
}

/* func_8010E96C: show the belt of this turn; func_8010EA00 scrolls "d005_000-cube2" by 2 of 32 texels a
   (30 fps) frame, + on odd turns, - on even ones */
static void BeltSet(void)
{
    s32 odd = BeltOdd();
    s32 k;

    for (k = 0; k < 2; k++) {
        if (mmBeltMdl[k] < 0) {
            continue;
        }
        if (k == odd) {
            Hu3DModelAttrReset(mmBeltMdl[k], HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(mmBeltMdl[k], HU3D_ATTR_DISPOFF);
        }
        if (mmBeltScroll[k] >= 0) {
            Hu3DTexScrollPosMoveSet(mmBeltScroll[k], odd ? (1.0f / 32.0f) : (-1.0f / 32.0f), 0.0f, 0.0f);
        }
    }
}

/* func_8010EAFC */
static void MoverCreate(void)
{
    Vec pos;
    s32 k;

    DuelSpacePos(MM_BELT_SPACE, &pos);
    for (k = 0; k < 2; k++) {
        /* k 0 = even turns (MP3 model 0x31, 0x13/0x152), k 1 = odd (0x30, 0x13/0x151) */
        s16 m = Hu3DModelCreateFile(MP3D_FILE_OBJ(k == 0 ? MP3D_OBJ_BELT_EVEN : MP3D_OBJ_BELT_ODD));

        mmBeltMdl[k] = m;
        mmBeltScroll[k] = -1;
        if (m < 0) {
            continue;
        }
        Hu3DModelCameraSet(m, 1);
        Hu3DModelLayerSet(m, 1);
        /* ovl 0x81 D_80101C48[0x30 / 0x31]: scale 1.6667 */
        Hu3DModelScaleSet(m, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
        Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
        /* func_8001E888 scrolls object "d005_000-cube2": its only texture = attribute 0 */
        mmBeltScroll[k] = Hu3DTexScrollCreate(m, (k == 0) ? "belt_even_tex0" : "belt_odd_tex0");
    }
    BeltSet();
}

static void MoverKill(void)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (mmBeltScroll[k] >= 0) {
            Hu3DTexScrollKill(mmBeltScroll[k]);
        }
        if (mmBeltMdl[k] >= 0) {
            Hu3DModelKill(mmBeltMdl[k]);
        }
        mmBeltMdl[k] = mmBeltScroll[k] = -1;
    }
}

/* space -2 act 7 (func_8011544C): every turn */
static void MoverTurn(void)
{
    BeltSet();
}

/* func_80114BD4 / func_80114D24: a two-way junction at the end of a chain; the way back (skipFrom) is no choice */
static void MoverJunction(s16 skipFrom, s32 chain, const s16 *ways, const DTREE *tree, s32 altChain)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s16 w[2];

    if (DuelSpaceGet(p->blink, p->bidx) == skipFrom) {
        return;
    }
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelNextSet(cur, chain, 0);
    HuPrcVSleep();
    w[0] = ways[0];
    w[1] = ways[1];
    DuelStepCountShow(cur, -1);
    if (DuelJunction(cur, 2, w, tree, FALSE) != 0) {
        DuelNextSet(cur, altChain, 0);
        DuelPlayerPlace(cur);
    }
    DuelStepCountShow(cur, duelWalkNum);
}

static const s16 mmWays40[2] = { 18, 14 }; /* D_80115B80 */
static const s16 mmWays31[2] = { 28, 24 }; /* D_80115B98 */

static void Way40(void)
{
    MoverJunction(18, 2, mmWays40, mm_80115A18, 1);
}

static void Way31(void)
{
    MoverJunction(28, 5, mmWays31, mm_80115B50, 4);
}

#define REV() (DP(DCUR())->rev & 1)

static void Way17(void) /* func_80114E74 */
{
    DuelNextSet(DCUR(), 0, 3);
}

static void Way27(void) /* func_80114E98 */
{
    DuelNextSet(DCUR(), 3, 3);
}

static void Way21(void) /* func_80114EBC */
{
    if (!REV()) {
        DuelNextSet(DCUR(), 6, 0);
    }
    MM_SIDE(DCUR()) = 0;
}

static void Way3(void) /* func_80114F10 */
{
    if (!REV()) {
        DuelNextSet(DCUR(), 6, 0);
    }
    MM_SIDE(DCUR()) = 1;
}

/* func_80114F68: on the belt, it carries you left on odd turns (chain 0: 37), right on even ones (chain 3: 36) */
static void Way39(void)
{
    s32 cur = DCUR();

    DuelNextSet(cur, BeltOdd() ? 0 : 3, 0);
}

/* func_80114FD8: the Power-Up Space at the bottom; going back you return the way you came */
static void Way4(void)
{
    s32 cur = DCUR();

    if (REV()) {
        DuelNextSpaceSet(cur, MM_SIDE(cur) == 0 ? 21 : 3);
        if (duelWalkNum != 0) {
            DuelMesId(cur, 0x2200, NULL, NULL);
        }
    }
}

static void Way18(void) /* func_8011505C */
{
    if (REV()) {
        DuelNextSpaceSet(DCUR(), 40);
    }
}

static void Way28(void) /* func_80115098 */
{
    if (REV()) {
        DuelNextSpaceSet(DCUR(), 31);
    }
}

static void Way23(void) /* func_801150D4 */
{
    if (!REV() || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 28);
    }
}

static void Way26(void) /* func_80115120 */
{
    DuelNextNextSpaceSet(DCUR(), 11);
}

static void Way1(void) /* func_8011514C */
{
    if (REV() && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 31);
    }
}

static void Way2(void) /* func_80115198 */
{
    if (!REV() || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 4);
    }
}

static void Way13(void) /* func_801151E4 */
{
    if (!REV() || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 18);
    }
}

static void Way16(void) /* func_80115230 */
{
    DuelNextNextSpaceSet(DCUR(), 10);
}

static void Way19(void) /* func_8011525C */
{
    if (REV() && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 40);
    }
}

static void Way20(void) /* func_801152A8 */
{
    if (!REV() || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 4);
    }
}

static void Way5(void) /* func_801152F4 */
{
    s32 cur = DCUR();

    if (REV() && duelWalkNum != 0) {
        DuelNextNextSpaceSet(cur, MM_SIDE(cur) == 0 ? 21 : 3);
    }
}

static void Side0(void) /* func_801153E8 */
{
    MM_SIDE(DCUR()) = 1;
}

static void Side9(void) /* func_8011541C */
{
    MM_SIDE(DCUR()) = 0;
}

/* func_80115468: after the belt (39) on to its end of this turn (odd 37, even 36). Stopping here with the
   Piranha Plant, its extra die is rolled now (50 %, D_80101A50 = 1) so that the way is set first; else none
   (D_80101A50 = -1) */
static void Way8(void)
{
    s32 cur = DCUR();

    if (duelWalkNum != 0) {
        DuelNextNextSpaceSet(cur, BeltOdd() ? 37 : 36);
        return;
    }
    if (!DuelHasPartner(cur, 7) || duelRevTurn) {
        return;
    }
    if (DuelRand(100) < 50) {
        duelPiranhaForce = 1;
        DuelNextNextSpaceSet(cur, BeltOdd() ? 37 : 36);
    }
    else {
        duelPiranhaForce = -1;
    }
}

/* func_80115378 */
static s32 MoverBattle(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *me = DP(cur);
    MP3DUELPLAYER *opp = DP(cur ^ 1);

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    return me->rev & 1;
}

static const DEVENT mmEvent[] = {
    /* D_801158B0 */
    { 30, EV_PASS, DuelLapEvent0 },
    { 29, EV_PASS, DuelLapEvent1 },
    { 38, EV_PASS, DuelBellPass },
    /* (38 act 8 = func_8011566C: empty) */
    /* D_80115D00 */
    { 40, EV_PASS, Way40 },
    { 31, EV_PASS, Way31 },
    { 17, EV_PASS, Way17 },
    { 27, EV_PASS, Way27 },
    { 21, EV_PASS, Way21 },
    { 3, EV_PASS, Way3 },
    { 39, EV_PASS, Way39 },
    { 4, EV_PASS, Way4 },
    { 18, EV_PASS, Way18 },
    { 28, EV_PASS, Way28 },
    { 23, EV_PASS, Way23 },
    { 26, EV_PASS, Way26 },
    { 1, EV_PASS, Way1 },
    { 2, EV_PASS, Way2 },
    { 13, EV_PASS, Way13 },
    { 16, EV_PASS, Way16 },
    { 19, EV_PASS, Way19 },
    { 20, EV_PASS, Way20 },
    { 5, EV_PASS, Way5 },
    { 0, EV_PASS, Side0 },
    { 9, EV_PASS, Side9 },
    { EV_SPACE_TURN0, EV_TURN, MoverTurn },
    { 8, EV_PASS, Way8 },
};

static const s8 mmHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardMrMover = {
    "Mr. Mover",
    mmEvent,
    sizeof(mmEvent) / sizeof(mmEvent[0]),
    MoverCreate,
    MoverKill,
    MoverBattle,
    DuelHappenCommon,
    DuelBellBonusEnd,
    29, /* red corner */
    30, /* blue corner */
    mmHappen,
    38, /* the Belltop's event space */
    35, /* the Belltop (func_8010DCB8 MBDMasuGet(0x23)) */
    { -1, -1 },
    NULL,
    -1, /* func_80115550 */
    { { 0.0f, 12.0f }, { 0.0f, -12.0f } },
    NULL,
};
