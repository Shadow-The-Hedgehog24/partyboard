/* Pipesqueak (MP3 duel map 3, overlay 0x5D "duel03"; spaces MainFS 0x13 file 579, picture HVQ dir 26).
 * One loop: [11 9 19 24 8 7 36 6 5 17 18 16 4 3 37 2 1 10 23 0 22 34 15 14 21 38 20 13 12 35].
 * Four pipes (spaces 25 27 32 33, next to the pipe stops 36 37 34 35): at a pipe stop you may jump in, and come
 * out of one of the other three pipes at random (func_80116000). Belltop at 26 (hit from 38).
 * Start: blue 24 (player 0), red 23 (player 1). Event tables D_8011762C and D_80117AD4 (tools/dumpev.py). */
#include "duel.h"
#include "comlook.h"

#define PS_PIPE_NUM 4

/* D_80117470 = D_80117A34 pipes, D_80117A3C their stops */
static const s16 psPipeSpace[PS_PIPE_NUM] = { 25, 27, 32, 33 };
static const s16 psPipeStop[PS_PIPE_NUM] = { 36, 37, 34, 35 };
static s16 psPipeMdl[PS_PIPE_NUM] = { -1, -1, -1, -1 };

/* type-5 tree functions (duel03 func_80113AE0 .. func_80115B18): look-ahead, MP3's own code in comlook.c */

static const DTREE ps_80117674[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ps_80113AE0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_8011768C[] = {
    { 21, 0x00000001, 0x00000000, ps_80117674, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ps_80114030 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_801176B0[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    { 11, 0x0000070D, 0x0A142850, NULL, NULL },
    { 11, 0x00000005, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE ps_801176E0[] = {
    { 21, 0x00000001, 0x00000000, ps_801176B0, NULL },
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    { 11, 0x0000070D, 0x0A142850, NULL, NULL },
    { 11, 0x00000005, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE ps_8011771C[] = {
    { 21, 0x00000001, 0x0972E5CB, NULL, NULL },
    {  0, 0x00000000, 0x1972E5CB, NULL, NULL },
};
static const DTREE ps_80117734[] = {
    { 22, 0x00000003, 0x00000000, ps_8011768C, NULL },
    { 22, 0x00000002, 0x00000000, ps_801176E0, NULL },
    { 22, 0x00000001, 0x00000000, ps_8011771C, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE ps_80117764[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ps_8011454C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_8011777C[] = {
    { 21, 0x00000001, 0x00000000, ps_80117764, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ps_8011485C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_801177A0[] = {
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00000F14, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0000070D, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE ps_801177D0[] = {
    { 21, 0x00000001, 0x00000000, ps_801177A0, NULL },
    { 25, 0x00000001, 0x1972E5CB, NULL, NULL },
    { 11, 0x00000F14, 0x0A142850, NULL, NULL },
    { 11, 0x0000070D, 0x1972E5CB, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ps_8011780C[] = {
    { 21, 0x00000001, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE ps_80117824[] = {
    { 22, 0x00000003, 0x00000000, ps_8011777C, NULL },
    { 22, 0x00000002, 0x00000000, ps_801177D0, NULL },
    { 22, 0x00000001, 0x00000000, ps_8011780C, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE ps_80117854[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ps_80114D80 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_8011786C[] = {
    { 21, 0x00000000, 0x00000000, ps_80117854, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ps_801152E0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_80117890[] = {
    { 25, 0x00000001, 0x0A142850, NULL, NULL },
    { 11, 0x0000161C, 0x0A142850, NULL, NULL },
    { 11, 0x00000F14, 0x0A142850, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE ps_801178C0[] = {
    { 21, 0x00000000, 0x00000000, ps_80117890, NULL },
    { 25, 0x00000001, 0x1A142850, NULL, NULL },
    { 11, 0x0000161C, 0x0A142850, NULL, NULL },
    { 11, 0x00000F14, 0x1A142850, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE ps_801178FC[] = {
    { 21, 0x00000000, 0x0972E5CB, NULL, NULL },
    {  0, 0x00000000, 0x1972E5CB, NULL, NULL },
};
static const DTREE ps_80117914[] = {
    { 22, 0x00000003, 0x00000000, ps_8011786C, NULL },
    { 22, 0x00000002, 0x00000000, ps_801178C0, NULL },
    { 22, 0x00000001, 0x00000000, ps_801178FC, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE ps_80117944[] = {
    {  5, 0x00000000, 0x0C993264, NULL, ps_8011580C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_8011795C[] = {
    { 21, 0x00000000, 0x00000000, ps_80117944, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, ps_80115B18 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE ps_80117980[] = {
    { 25, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00000005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x0000161C, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE ps_801179B0[] = {
    { 21, 0x00000000, 0x00000000, ps_80117980, NULL },
    { 25, 0x00000001, 0x1972E5CB, NULL, NULL },
    { 11, 0x00000005, 0x0A142850, NULL, NULL },
    { 11, 0x0000161C, 0x1972E5CB, NULL, NULL },
    {  0, 0x00000000, 0x178F1E3C, NULL, NULL },
};
static const DTREE ps_801179EC[] = {
    { 21, 0x00000000, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE ps_80117A04[] = {
    { 22, 0x00000003, 0x00000000, ps_8011795C, NULL },
    { 22, 0x00000002, 0x00000000, ps_801179B0, NULL },
    { 22, 0x00000001, 0x00000000, ps_801179EC, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};

static void PipeCreate(void)
{
    Vec pos;
    s32 k;

    for (k = 0; k < PS_PIPE_NUM; k++) {
        s16 m = Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_PIPE(k)));

        psPipeMdl[k] = m;
        if (m < 0) {
            continue;
        }
        Hu3DModelCameraSet(m, 1);
        Hu3DModelLayerSet(m, 1);
        Hu3DModelScaleSet(m, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
        DuelSpacePos(psPipeSpace[k], &pos);
        Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
    }
}

static void PipeKill(void)
{
    s32 k;

    for (k = 0; k < PS_PIPE_NUM; k++) {
        if (psPipeMdl[k] >= 0) {
            Hu3DModelKill(psPipeMdl[k]);
        }
        psPipeMdl[k] = -1;
    }
}

/* the pipe squashes as someone goes through (Object scale x / z 1 - sin * 0.3, 10 MP3 frames), sound 0x1BC */
static void PipeSquash(s32 k)
{
    float a;
    float s = MP3D_MDL_SCALE * 1.6666666f;

    DuelFX(0x1BC, 0x318);
    for (a = 0.0f; a < 180.0f; a += 9.0f) {
        float f = 1.0f - sind(a) * 0.3f;

        if (psPipeMdl[k] >= 0) {
            Hu3DModelScaleSet(psPipeMdl[k], s * f, s, s * f);
        }
        HuPrcVSleep();
    }
    if (psPipeMdl[k] >= 0) {
        Hu3DModelScaleSet(psPipeMdl[k], s, s, s);
    }
}

/* who: 0 front partner, 1 the duelist, 2 back partner */
static s16 WhoMdl(s32 player, s32 who)
{
    return (who == 1) ? duelPlayerMdl[player] : DuelPartnerMdl(player, who >> 1);
}

static void WhoPosGet(s32 player, s32 who, Vec *pos)
{
    if (who == 1) {
        DuelPlayerPosGet(player, pos);
    } else {
        DuelPartnerPosGet(player, who >> 1, pos);
    }
}

static void WhoPosSet(s32 player, s32 who, Vec *pos)
{
    if (who == 1) {
        DuelPlayerPosSet(player, pos);
    } else {
        DuelPartnerPosSet(player, who >> 1, pos);
    }
}

/* func_800EBF2C(from, to, out, time) with the jump's velocity: a hop of mp3Frames MP3 frames */
static void Hop(s32 player, s32 who, Vec *to, s32 mp3Frames, float height)
{
    Vec from, p;
    s32 t, n = mp3Frames * 2;

    WhoPosGet(player, who, &from);
    for (t = 1; t <= n; t++) {
        float f = (float)t / n;

        p.x = from.x + (to->x - from.x) * f;
        p.y = from.y + (to->y - from.y) * f + sinf(f * M_PI) * height;
        p.z = from.z + (to->z - from.z) * f;
        WhoPosSet(player, who, &p);
        HuPrcVSleep();
    }
}

static BOOL WhoThere(s32 player, s32 who)
{
    return who == 1 || DP(player)->p.id[who >> 1] >= 0;
}

/* func_80116000: into pipe `in`, out of another one at random */
static void PipeTrip(s32 in)
{
    s32 cur = DCUR();
    Vec pipe, top, at, mid, spot[3];
    s32 out, who;
    s8 chain, idx;

    DuelStepCountShow(cur, -1);
    DuelSpacePos(psPipeSpace[in], &pipe);
    DuelPlayerPosGet(cur, &at);
    mid.x = (at.x + pipe.x) * 0.5f;
    mid.y = (at.y + pipe.y) * 0.5f;
    mid.z = (at.z + pipe.z) * 0.5f;
    DuelViewTarget(&mid);
    DUEL_SLEEP(10);
    top = pipe;
    top.y += 20.0f * MP3D_UNIT;
    /* front partner, the duelist, back partner: up onto the pipe (15 frames), down in (10) */
    for (who = 0; who < 3; who++) {
        s16 m;

        if (!WhoThere(cur, who)) {
            continue;
        }
        if (who == 1) {
            DuelPlayerFace(cur, &pipe);
            DuelPlayerMot(cur, DUEL_MOT_JUMP, FALSE);
        } else {
            DuelPartnerFace(cur, who >> 1, &pipe);
        }
        Hop(cur, who, &top, 15, 5.5f * MP3D_UNIT * 3.0f);
        Hop(cur, who, &pipe, 10, 0.0f);
        m = WhoMdl(cur, who);
        if (m >= 0) {
            Hu3DModelAttrSet(m, HU3D_ATTR_DISPOFF);
        }
        PipeSquash(in);
        if (who == 1) {
            DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
        }
    }
    /* another pipe at random (func_800EFE20(4) until it is not this one) */
    do {
        out = DuelRand(PS_PIPE_NUM);
    } while (out == in);
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 16);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    DuelSpacePos(psPipeSpace[out], &pipe);
    DuelSpacePos(psPipeStop[out], &at);
    mid.x = (at.x + pipe.x) * 0.5f;
    mid.y = (at.y + pipe.y) * 0.5f;
    mid.z = (at.z + pipe.z) * 0.5f;
    DuelViewTargetNow(&mid);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 16);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    DuelSpaceFind(psPipeStop[out], &chain, &idx);
    DuelPosSet(cur, chain, idx);
    if (psPipeStop[out] == 35) {
        DuelNextSpaceSet(cur, 11); /* the loop's end */
    }
    /* where everyone stands on the stop (func_800ECF1C): placed, read back, then they start in the pipe */
    DuelPlayerPlace(cur);
    for (who = 0; who < 3; who++) {
        WhoPosGet(cur, who, &spot[who]);
    }
    top = pipe;
    top.y += 20.0f * MP3D_UNIT;
    for (who = 0; who < 3; who++) {
        s16 m;

        if (!WhoThere(cur, who)) {
            continue;
        }
        WhoPosSet(cur, who, &pipe);
        m = WhoMdl(cur, who);
        if (m >= 0) {
            Hu3DModelAttrReset(m, HU3D_ATTR_DISPOFF);
        }
        Hop(cur, who, &top, 10, 0.0f);
        PipeSquash(out);
        if (who == 1) {
            DuelPlayerFace(cur, &spot[1]);
            DuelPlayerMot(cur, DUEL_MOT_JUMP, FALSE);
        } else {
            DuelPartnerFace(cur, who >> 1, &spot[who]);
        }
        Hop(cur, who, &spot[who], 15, 5.5f * MP3D_UNIT * 3.0f);
        if (who == 1) {
            DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
        }
    }
    DuelPlayerPlace(cur);
    DuelViewTarget(&at);
    DUEL_SLEEP(10);
    DuelStepCountShow(cur, duelWalkNum);
}

/* the pipe stops (func_80116C54 / 80116D84 / 80116EB4 / 80116FE4): from the way ahead (walking backward) nothing */
static void PipeStop(s32 k, const s16 *ways, const DTREE *tree)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s16 w[2];

    if (DuelSpaceGet(p->blink, p->bidx) == ways[0]) {
        return;
    }
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    if (k == 3) {
        DuelNextSet(cur, 0, 0); /* 35 = the loop's end */
    }
    HuPrcVSleep();
    w[0] = ways[0];
    w[1] = ways[1];
    DuelStepCountShow(cur, -1);
    if (DuelJunction(cur, 2, w, tree, FALSE) != 0) {
        PipeTrip(k);
    }
    DuelStepCountShow(cur, duelWalkNum);
}

/* D_80117A44 .. D_80117A8C: { the way on, the pipe } */
static const s16 psWay36[2] = { 6, 25 };
static const s16 psWay37[2] = { 2, 27 };
static const s16 psWay34[2] = { 15, 32 };
static const s16 psWay35[2] = { 11, 33 };

static void Stop36(void)
{
    PipeStop(0, psWay36, ps_80117734);
}

static void Stop37(void)
{
    PipeStop(1, psWay37, ps_80117824);
}

static void Stop34(void)
{
    PipeStop(2, psWay34, ps_80117914);
}

static void Stop35(void)
{
    PipeStop(3, psWay35, ps_80117A04);
}

/* the loop's ends: func_80117124 (11), func_801171C4 (9), func_80117210 (12) */
static void Way11(void)
{
    if (DuelCameForward(DCUR())) {
        DuelNextSpaceSet(DCUR(), 35);
    }
}

static void Way9(void)
{
    if ((DP(DCUR())->rev & 1) && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 35);
    }
}

static void Way12(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (!(p->rev & 1) || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 11);
    }
}

/* func_80117264 */
static s32 PipeBattle(void)
{
    MP3DUELPLAYER *me = DP(DCUR());
    MP3DUELPLAYER *opp = DP(DOPP());

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    return me->rev & 1;
}

static const DEVENT psEvent[] = {
    /* D_8011762C */
    { 24, EV_PASS, DuelLapEvent0 },
    { 23, EV_PASS, DuelLapEvent1 },
    { 38, EV_PASS, DuelBellPass },
    /* (38 act 8 = func_801173F0: empty) */
    /* D_80117AD4 */
    { 36, EV_PASS, Stop36 },
    { 37, EV_PASS, Stop37 },
    { 34, EV_PASS, Stop34 },
    { 35, EV_PASS, Stop35 },
    { 11, EV_PASS, Way11 },
    { 9, EV_PASS, Way9 },
    { 12, EV_PASS, Way12 },
};

static const s8 psHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardPipesqueak = {
    "Pipesqueak",
    psEvent,
    sizeof(psEvent) / sizeof(psEvent[0]),
    PipeCreate,
    PipeKill,
    PipeBattle,
    DuelHappenCommon,
    DuelBellBonusEnd,
    23, /* red corner */
    24, /* blue corner */
    psHappen,
    38, /* the Belltop's event space */
    26, /* the Belltop */
    { -1, -1 },
    NULL,
    -1, /* func_801172D4 */
    { { -12.0f, 0.0f }, { 12.0f, 0.0f } },
    NULL,
};
