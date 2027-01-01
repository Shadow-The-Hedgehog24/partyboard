/* Arrowhead (MP3 duel map 2, overlay 0x5C "duel02"; spaces MainFS 0x13 file 578, picture HVQ dir 25).
 * Chains: 0 [25 26 27 28 1 2 30 3 4 5 6 41]  1 [7 8 9 11 12 13 29 0 10 21 24 31]  2 [19 20 22 42 23 38]
 * 3 [14 15 16 17 18 40]. Free junctions at 41, 31, 38 and 40 (choose the way, no toll); the arrow signs on 37 / 39
 * flip as players come through. Belltop at 32 (hit from 42). Start: blue 30 (player 0), red 29 (player 1).
 * Event tables D_801167B8 and D_80117008 (tools/dumpev.py). */
#include "duel.h"
#include "comlook.h"

#define AH_ARROW_NUM 2

/* D_801165E0 / D_801165E4 */
static const s16 ahArrowSpace[AH_ARROW_NUM] = { 37, 39 };
static const float ahArrowRot[AH_ARROW_NUM][3] = { { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } };
static s16 ahArrowMdl[AH_ARROW_NUM] = { -1, -1 };

/* type-5 tree functions (duel02 func_80113CEC func_80114630 func_80114B94 func_801154DC): look-ahead, MP3's own code in comlook.c */

static const DTREE ah_80116808[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ah_80113CEC },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ah_80116820[] = {
    { 21, 0x00000001, 0x00000000, ah_80116808, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ah_80114630 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ah_80116844[] = {
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_80116868[] = {
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_80116880[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116844, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116868, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_801168B0[] = {
    { 21, 0x00000001, 0x00000000, ah_80116880, NULL },
    {  2, 0x00000008, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0001060B, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0000000B, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE ah_80116904[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  7, 0x00000007, 0x0A142850, NULL, NULL },
    { 11, 0x00020005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE ah_8011694C[] = {
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    { 11, 0x00030005, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_80116934[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_80116970[] = {
    { 21, 0x00000001, 0x00000000, ah_80116904, NULL },
    {  7, 0x00000004, 0x00000000, ah_8011694C, NULL },
    { 11, 0x00020005, 0x00000000, ah_80116934, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_801169A0[] = {
    { 22, 0x00000003, 0x00000000, ah_80116820, NULL },
    { 22, 0x00000002, 0x00000000, ah_801168B0, NULL },
    { 22, 0x00000001, 0x00000000, ah_80116970, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE ah_801169D0[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ah_80114B94 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ah_801169E8[] = {
    { 21, 0x00000000, 0x00000000, ah_801169D0, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ah_801154DC },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ah_80116A0C[] = {
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_80116A30[] = {
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_80116A48[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116A0C, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116A30, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE ah_80116A78[] = {
    { 21, 0x00000000, 0x00000000, ah_80116A48, NULL },
    {  2, 0x00000008, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0000060B, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0001000B, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE ah_80116ACC[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  7, 0x00000007, 0x0A142850, NULL, NULL },
    { 11, 0x00030005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE ah_80116B14[] = {
    { 11, 0x00030005, 0x1A142850, NULL, NULL },
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_80116AFC[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_80116B38[] = {
    { 21, 0x00000000, 0x00000000, ah_80116ACC, NULL },
    {  7, 0x00000004, 0x00000000, ah_80116B14, NULL },
    { 11, 0x00030005, 0x00000000, ah_80116AFC, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE ah_80116B68[] = {
    { 22, 0x00000003, 0x00000000, ah_801169E8, NULL },
    { 22, 0x00000002, 0x00000000, ah_80116A78, NULL },
    { 22, 0x00000001, 0x00000000, ah_80116B38, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE ah_80116B98[] = {
    {  5, 0x00000000, 0x1C993264, NULL, ah_80114B94 },
    {  0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE ah_80116BB0[] = {
    { 21, 0x00000000, 0x00000000, ah_80116B98, NULL },
    {  5, 0x00000000, 0x1C993264, NULL, ah_801154DC },
    {  0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE ah_80116BD4[] = {
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116BF8[] = {
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116C10[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116BD4, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116BF8, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116C40[] = {
    { 21, 0x00000000, 0x00000000, ah_80116C10, NULL },
    {  2, 0x00000008, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0000060B, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0001000B, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE ah_80116C94[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  7, 0x00000007, 0x1A142850, NULL, NULL },
    { 11, 0x00030005, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x1A142850, NULL, NULL },
};
static const DTREE ah_80116CDC[] = {
    { 11, 0x00030005, 0x0A142850, NULL, NULL },
    { 11, 0x00020005, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116CC4[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116D00[] = {
    { 21, 0x00000000, 0x00000000, ah_80116C94, NULL },
    {  7, 0x00000004, 0x00000000, ah_80116CDC, NULL },
    { 11, 0x00030005, 0x00000000, ah_80116CC4, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116D30[] = {
    { 22, 0x00000003, 0x00000000, ah_80116BB0, NULL },
    { 22, 0x00000002, 0x00000000, ah_80116C40, NULL },
    { 22, 0x00000001, 0x00000000, ah_80116D00, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE ah_80116D60[] = {
    {  5, 0x00000000, 0x1C993264, NULL, ah_80113CEC },
    {  0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE ah_80116D78[] = {
    { 21, 0x00000001, 0x00000000, ah_80116D60, NULL },
    {  5, 0x00000000, 0x1C993264, NULL, ah_80114630 },
    {  0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE ah_80116D9C[] = {
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116DC0[] = {
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116DD8[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116D9C, NULL },
    {  7, 0x00000009, 0x00000000, ah_80116DC0, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE ah_80116E08[] = {
    { 21, 0x00000001, 0x00000000, ah_80116DD8, NULL },
    {  2, 0x00000008, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0001060B, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0000000B, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE ah_80116E5C[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  7, 0x00000007, 0x1A142850, NULL, NULL },
    { 11, 0x00020005, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x1A142850, NULL, NULL },
};
static const DTREE ah_80116EA4[] = {
    { 11, 0x00020005, 0x0A142850, NULL, NULL },
    { 11, 0x00030005, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116E8C[] = {
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116EC8[] = {
    { 21, 0x00000001, 0x00000000, ah_80116E5C, NULL },
    {  7, 0x00000004, 0x00000000, ah_80116EA4, NULL },
    { 11, 0x00020005, 0x00000000, ah_80116E8C, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ah_80116EF8[] = {
    { 22, 0x00000003, 0x00000000, ah_80116D78, NULL },
    { 22, 0x00000002, 0x00000000, ah_80116E08, NULL },
    { 22, 0x00000001, 0x00000000, ah_80116EC8, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};

/* ---- arrow signs (func_8010E958 create, func_8010EB98 flip, func_8010EB40 flip back) ---- */

static void ArrowCreate(void)
{
    Vec pos;
    s32 g;

    for (g = 0; g < AH_ARROW_NUM; g++) {
        s16 m = Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_ARROW));

        ahArrowMdl[g] = m;
        if (m < 0) {
            continue;
        }
        Hu3DModelCameraSet(m, 1);
        Hu3DModelLayerSet(m, 1);
        /* ovl 0x81 D_80101C48[0x2E]: scale 1.6667 */
        Hu3DModelScaleSet(m, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
        DuelSpacePos(ahArrowSpace[g], &pos);
        Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
        Hu3DModelRotSet(m, ahArrowRot[g][0], ahArrowRot[g][1], ahArrowRot[g][2]);
        Hu3DMotionTimeSet(m, 0.0f);
        Hu3DModelAttrReset(m, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(m, HU3D_MOTATTR_PAUSE);
    }
}

static void ArrowKill(void)
{
    s32 g;

    for (g = 0; g < AH_ARROW_NUM; g++) {
        if (ahArrowMdl[g] >= 0) {
            Hu3DModelKill(ahArrowMdl[g]);
        }
        ahArrowMdl[g] = -1;
    }
}

/* func_8010EB98: the flip (motion 0, once) */
static void ArrowFlip(s32 g)
{
    s16 m = ahArrowMdl[g];

    if (m < 0) {
        return;
    }
    Hu3DModelAttrReset(m, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_LOOP | HU3D_MOTATTR_REV);
    Hu3DMotionTimeSet(m, 0.0f);
}

/* func_8010EB40 / func_8010EA68: the flip played backward to its start, then still */
static void ArrowBack(s32 g)
{
    s16 m = ahArrowMdl[g];

    if (m < 0) {
        return;
    }
    Hu3DModelAttrReset(m, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(m, Hu3DMotionMaxTimeGet(m));
    Hu3DModelAttrSet(m, HU3D_MOTATTR_REV);
}

/* ---- junctions (D_80116F28 .. D_80116F70 ways, COM trees D_801169A0 / D_80116B68 / D_80116D30 / D_80116EF8) */

static const s16 ahWay41[2] = { 7, 40 };
static const s16 ahWay31[2] = { 25, 38 };
static const s16 ahWay38[2] = { 14, 31 };
static const s16 ahWay40[2] = { 19, 41 };

static void Way41(void) /* func_80115A54 */
{
    DuelWayPick(7, 40, 1, ahWay41, ah_801169A0, 40, 19);
}

static void Way31(void) /* func_80115BDC */
{
    DuelWayPick(25, 38, 0, ahWay31, ah_80116B68, 38, 14);
}

static void Way38(void) /* func_80115D64 */
{
    DuelWayPick(-100, 31, 3, ahWay38, ah_80116D30, 31, 25);
}

static void Way40(void) /* func_80115EE4 */
{
    DuelWayPick(-100, 41, 2, ahWay40, ah_80116EF8, 41, 7);
}

/* the chain ends next to the junctions */
static void Way25(void) /* func_80116064 */
{
    if (DuelCameForward(DCUR())) {
        DuelNextSpaceSet(DCUR(), 31);
        if (duelWalkNum != 0) {
            ArrowFlip(1);
        }
    }
}

static void Way7(void) /* func_8011611C */
{
    if (DuelCameForward(DCUR())) {
        DuelNextSpaceSet(DCUR(), 41);
        if (duelWalkNum != 0) {
            ArrowFlip(0);
        }
    }
}

static void Way24(void) /* func_801161D4 */
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (!(p->rev & 1) || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 25);
    }
    if (p->rev & 1) {
        ArrowBack(1);
    }
}

static void Way26(void) /* func_80116240 */
{
    if ((DP(DCUR())->rev & 1) && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 31);
    }
}

static void Way6(void) /* func_8011628C */
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (!(p->rev & 1) || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 7);
    }
    if (p->rev & 1) {
        ArrowBack(0);
    }
}

static void Way8(void) /* func_801162F8 */
{
    if ((DP(DCUR())->rev & 1) && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 41);
    }
}

static void Way18(void) /* func_80116344 */
{
    DuelNextNextSpaceSet(DCUR(), 19);
}

static void Way23(void) /* func_80116370 */
{
    DuelNextNextSpaceSet(DCUR(), 14);
}

/* func_801163A4: the opponent on my next space -> battle (kind = walking backward) */
static s32 ArrowBattle(void)
{
    MP3DUELPLAYER *me = DP(DCUR());
    MP3DUELPLAYER *opp = DP(DOPP());

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    return me->rev & 1;
}

static const DEVENT ahEvent[] = {
    /* D_801167B8 */
    { 30, EV_PASS, DuelLapEvent0 },
    { 29, EV_PASS, DuelLapEvent1 },
    { 42, EV_PASS, DuelBellPass },
    /* (42 act 8 = func_80116564: empty) */
    /* D_80117008 */
    { 41, EV_PASS, Way41 },
    { 31, EV_PASS, Way31 },
    { 38, EV_PASS, Way38 },
    { 40, EV_PASS, Way40 },
    { 25, EV_PASS, Way25 },
    { 7, EV_PASS, Way7 },
    { 24, EV_PASS, Way24 },
    { 26, EV_PASS, Way26 },
    { 6, EV_PASS, Way6 },
    { 8, EV_PASS, Way8 },
    { 18, EV_PASS, Way18 },
    { 23, EV_PASS, Way23 },
};

static const s8 ahHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardArrowhead = {
    "Arrowhead",
    ahEvent,
    sizeof(ahEvent) / sizeof(ahEvent[0]),
    ArrowCreate,
    ArrowKill,
    ArrowBattle,
    DuelHappenCommon,
    DuelBellBonusEnd,
    29, /* red corner */
    30, /* blue corner */
    ahHappen,
    42, /* the Belltop's event space */
    32, /* the Belltop */
    { -1, -1 },
    NULL,
    -1, /* func_80116414: no way choice after the bonus game */
    { { 12.0f, 0.0f }, { -10.392305f, -6.0f } }, /* x + 12; x - sin 60 * 12, z - cos 60 * 12 */
    NULL,
};
