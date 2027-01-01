/* Gate Guy (MP3 duel map 1, overlay 0x5B "duel01"; spaces MainFS 0x13 file 577, picture HVQ dir 24).
 * Chains: 0 [13 14 0 11 20 21 22 23 28 24 25 26 34]  1 [1 2 3 4 5 6 7 8 27 9 10 12 33]  2 [19 18 17 30 16 15]
 * Two Gate Guys (spaces 35 and 32) let you through to the inner way (chain 2) for 5 coins from spaces 34 / 33;
 * the Belltop stands at 29 (hit from 30). Start: blue corner 28 (player 0), red corner 27 (player 1).
 * Event tables D_80118914 (laps, turn, Belltop) and D_80118DEC (gates, ways), dumped by tools/dumpev.py. */
#include "duel.h"
#include "comlook.h"

#define GG_GATE_NUM 2

/* D_80118750: Gate Guy spaces; D_80118754: facing from -> to */
static const s16 ggGateSpace[GG_GATE_NUM] = { 0x23, 0x20 };
static const s16 ggGateFace[GG_GATE_NUM][2] = { { 0x13, 0x22 }, { 0x0F, 0x21 } };
static s16 ggGateMdl[GG_GATE_NUM] = { -1, -1 };
static s8 ggGateOpen; /* D_8011875C: the open sound plays once */

/* ---- COM trees (D_80118AEC gate 34, D_80118CC0 gate 33, D_80118CF0 after the bonus game) ---- */

/* the type-5 tree functions (duel01 func_80113CAC .. func_80117480): look-ahead, MP3's own code in comlook.c */

static const DTREE gg_8011893C[] = {
    { 5, 0x00000000, 0x1C993264, NULL, gg_80113CAC },
    { 0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE gg_80118954[] = {
    { 21, 0x00000001, 0x00000000, gg_8011893C, NULL },
    { 5, 0x00000000, 0x1C993264, NULL, gg_801147FC },
    { 0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE gg_80118978[] = {
    { 2, 0x00000020, 0x1B56AD5A, NULL, NULL },
    { 2, 0x00000001, 0x08D1A346, NULL, NULL },
    { 0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE gg_8011899C[] = {
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0001050B, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000004, 0x1B56AD5A, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_801189CC[] = {
    { 5, 0x00000000, 0x1B56AD5A, NULL, gg_80115850 },
    { 0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE gg_801189E4[] = {
    { 21, 0x00000001, 0x00000000, gg_80118978, NULL },
    { 2, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 2, 0x00000020, 0x1B56AD5A, NULL, NULL },
    { 7, 0x00000007, 0x00000000, gg_8011899C, NULL },
    { 11, 0x00020005, 0x00000000, gg_801189CC, NULL },
    { 11, 0x0001050B, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000004, 0x1B56AD5A, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_80118A44[] = {
    { 2, 0x0000001F, 0x0A142850, NULL, NULL },
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    { 0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE gg_80118A8C[] = {
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    { 15, 0x00000003, 0x18D1A346, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_80118A68[] = {
    { 23, 0x00000020, 0x1A142850, NULL, NULL },
    { 23, 0x00000001, 0x0A142850, NULL, NULL },
    { 0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE gg_80118AB0[] = {
    { 21, 0x00000001, 0x00000000, gg_80118A44, NULL },
    { 7, 0x00000006, 0x00000000, gg_80118A8C, NULL },
    { 11, 0x00020005, 0x00000000, gg_80118A68, NULL },
    { 15, 0x00000003, 0x18D1A346, NULL, NULL },
    { 0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE gg_80118AEC[] = {
    { 22, 0x00000003, 0x00000000, gg_80118954, NULL },
    { 22, 0x00000002, 0x00000000, gg_801189E4, NULL },
    { 22, 0x00000001, 0x00000000, gg_80118AB0, NULL },
    { 0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE gg_80118B1C[] = {
    { 5, 0x00000000, 0x1C993264, NULL, gg_801159F8 },
    { 0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE gg_80118B34[] = {
    { 21, 0x00000000, 0x00000000, gg_80118B1C, NULL },
    { 5, 0x00000000, 0x1C993264, NULL, gg_80116484 },
    { 0, 0x00000000, 0x0C993264, NULL, NULL },
};
static const DTREE gg_80118B58[] = {
    { 2, 0x00000020, 0x1B56AD5A, NULL, NULL },
    { 2, 0x00000001, 0x08D1A346, NULL, NULL },
    { 0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE gg_80118B7C[] = {
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x0000050B, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000004, 0x1B56AD5A, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_80118BAC[] = {
    { 5, 0x00000000, 0x1B56AD5A, NULL, gg_80117480 },
    { 0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE gg_80118BC4[] = {
    { 21, 0x00000000, 0x00000000, gg_80118B58, NULL },
    { 2, 0x00000001, 0x0B56AD5A, NULL, NULL },
    { 7, 0x00000006, 0x00000000, gg_80118B7C, NULL },
    { 11, 0x00020005, 0x00000000, gg_80118BAC, NULL },
    { 11, 0x0000050B, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000004, 0x1B56AD5A, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_80118C18[] = {
    { 2, 0x0000001F, 0x0A142850, NULL, NULL },
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    { 0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE gg_80118C60[] = {
    { 11, 0x00020005, 0x1A142850, NULL, NULL },
    { 15, 0x00000003, 0x18D1A346, NULL, NULL },
    { 0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE gg_80118C3C[] = {
    { 23, 0x00000020, 0x1A142850, NULL, NULL },
    { 23, 0x00000001, 0x0A142850, NULL, NULL },
    { 0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE gg_80118C84[] = {
    { 21, 0x00000000, 0x00000000, gg_80118C18, NULL },
    { 7, 0x00000006, 0x00000000, gg_80118C60, NULL },
    { 11, 0x00020005, 0x00000000, gg_80118C3C, NULL },
    { 15, 0x00000003, 0x18D1A346, NULL, NULL },
    { 0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE gg_80118CC0[] = {
    { 22, 0x00000003, 0x00000000, gg_80118B34, NULL },
    { 22, 0x00000002, 0x00000000, gg_80118BC4, NULL },
    { 22, 0x00000001, 0x00000000, gg_80118C84, NULL },
    { 0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE gg_80118CF0[] = {
    { 21, 0x00000000, 0x0C97ED50, NULL, NULL },
    { 21, 0x00000001, 0x1C97ED50, NULL, NULL },
    { 0, 0x00000000, 0x064C9932, NULL, NULL },
};

/* ---- the Gate Guys ---- */

static void GateCreate(void)
{
    Vec pos, a, b;
    s32 g;

    ggGateOpen = 0;
    for (g = 0; g < GG_GATE_NUM; g++) {
        s16 m = Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_GATE));

        ggGateMdl[g] = m;
        if (m < 0) {
            continue;
        }
        Hu3DModelCameraSet(m, 1);
        Hu3DModelLayerSet(m, 1);
        /* ovl 0x81 D_80101C48[0x2D]: scale 1.6667 */
        Hu3DModelScaleSet(m, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
        DuelSpacePos(ggGateSpace[g], &pos);
        DuelSpacePos(ggGateFace[g][0], &a);
        DuelSpacePos(ggGateFace[g][1], &b);
        Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
        Hu3DModelRotSet(m, 0.0f, atan2d(b.x - a.x, b.z - a.z), 0.0f);
        /* func_8001C814(2, 1): closed, standing still */
        Hu3DMotionTimeSet(m, 0.0f);
        Hu3DModelAttrReset(m, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(m, HU3D_MOTATTR_PAUSE);
    }
}

static void GateKill(void)
{
    s32 g;

    for (g = 0; g < GG_GATE_NUM; g++) {
        if (ggGateMdl[g] >= 0) {
            Hu3DModelKill(ggGateMdl[g]);
        }
        ggGateMdl[g] = -1;
    }
}

/* func_8010EAD4: the gate opens (once, sound 0x1C4) */
static void GateOpen(s32 g)
{
    if (!ggGateOpen) {
        DuelFX(0x1C4, 0x32D);
    }
    ggGateOpen = 1;
    if (ggGateMdl[g] >= 0) {
        Hu3DModelAttrReset(ggGateMdl[g], HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(ggGateMdl[g], 0.0f);
        Hu3DMotionSpeedSet(ggGateMdl[g], 1.0f);
    }
    DUEL_SLEEP(10);
}

/* func_8010EB44: closed again */
static void GateClose(s32 g)
{
    if (ggGateMdl[g] >= 0) {
        Hu3DMotionTimeSet(ggGateMdl[g], 0.0f);
        Hu3DModelAttrSet(ggGateMdl[g], HU3D_MOTATTR_PAUSE);
    }
    ggGateOpen = 0;
}

static s32 BackSpace(MP3DUELPLAYER *p)
{
    return DuelSpaceGet(p->blink, p->bidx);
}

/* func_80117624 (gate 34, g 0) / func_801179AC (gate 33, g 1): 5 coins to the inner way */
static void GateToll(s32 g)
{
    static const s16 skipFrom[GG_GATE_NUM] = { 0x01, 0x0D }; /* came back through the gate: nothing */
    static const s16 innerFrom[GG_GATE_NUM] = { 0x13, 0x0F }; /* came out of the inner way */
    static const s8 outChain[GG_GATE_NUM] = { 1, 0 };
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = BackSpace(p);
    Vec at;
    s32 c;

    if (back == skipFrom[g]) {
        return;
    }
    if (back == innerFrom[g]) {
        DuelNextSet(cur, outChain[g], 0);
        GateClose(g);
        return;
    }
    DuelNextSet(cur, outChain[g], 0);
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelSpacePos(ggGateSpace[g], &at);
    DuelPlayerFace(cur, &at); /* func_800EBDDC(-1, 8, gate space) */
    DUEL_SLEEP(8);
    DuelStepCountShow(cur, -1);
    if (p->coin < 5) {
        DuelMesId(cur, 0x2103, NULL, NULL);
    } else {
        while (TRUE) {
            s32 com = 0;

            if (DuelIsCom(cur)) {
                com = DuelTreeRun((g == 0) ? gg_80118AEC : gg_80118CC0) ? 0 : 1;
            }
            c = DuelChoiceId(cur, 0x2100, com, NULL, NULL);
            if (c == 2) {
                DuelWinClose();
                DuelViewMap(cur);
                continue;
            }
            if (c == 3) {
                DuelWinClose();
                DuelPartnerView(cur);
                continue;
            }
            break;
        }
        if (c == 0) {
            DuelWinClose();
            DuelCoinAdd(cur, -5);
            DUEL_SLEEP(30);
            if (g == 0) {
                DuelNextSet(cur, 2, 0);
            } else {
                DuelNextSet(cur, 2, 5);
                p->rev |= 1; /* func_800ECDE8: the inner way backward */
            }
            DuelPlayerPlace(cur); /* func_800ED788: partners to the new way */
            DuelMesId(cur, 0x2101, NULL, NULL);
            DuelWinClose();
            GateOpen(g);
        } else {
            DuelMesId(cur, 0x2102, NULL, NULL);
        }
    }
    DuelWinClose();
    DuelStepCountShow(cur, duelWalkNum);
}

static void Gate34(void)
{
    GateToll(0);
}

static void Gate33(void)
{
    GateToll(1);
}

/* ---- the ways at the gates (func_80117D3C .. func_801182E4) ---- */

static BOOL CameForward(MP3DUELPLAYER *p)
{
    return BackSpace(p) == DuelSpaceGet(p->clink, p->cidx + 1);
}

/* 13: walking back from 14 -> through gate 33 */
static void Way13(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (CameForward(p)) {
        DuelNextSpaceSet(DCUR(), 0x21);
    }
}

/* 1: walking back from 2 -> through gate 34 */
static void Way1(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (CameForward(p)) {
        DuelNextSpaceSet(DCUR(), 0x22);
    }
}

/* 19 act 8: stepping out to 34 opens gate 0 */
static void Way19Step(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (DuelSpaceGet(p->nlink, p->nidx) == 0x22) {
        GateOpen(0);
    }
}

/* 19: the inner way's end at gate 0 */
static void Way19(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = BackSpace(p);

    if (p->rev & 1) {
        if (duelWalkNum != 0) {
            GateOpen(0);
        }
    } else {
        GateClose(0);
    }
    if (p->rev & 1) {
        DuelNextNextSpaceSet(cur, 1);
    }
    if (back != 0x22 && CameForward(p)) {
        DuelNextSpaceSet(cur, 0x22);
        p->rev &= ~1; /* func_800ECE10 */
    }
}

/* 15 act 8: stepping out to 33 opens gate 1 */
static void Way15Step(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (DuelSpaceGet(p->nlink, p->nidx) == 0x21) {
        GateOpen(1);
    }
}

/* 15: the inner way's end at gate 1 */
static void Way15(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = BackSpace(p);

    if (p->rev & 1) {
        GateClose(1);
    } else if (duelWalkNum != 0) {
        GateOpen(1);
    }
    if (!(p->rev & 1)) {
        DuelNextNextSpaceSet(cur, 0x0D);
    }
    if (back != 0x21 && back == DuelSpaceGet(p->clink, p->cidx - 1)) {
        DuelNextSpaceSet(cur, 0x21);
    }
}

static void Way26(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (!(p->rev & 1) || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 1);
    }
}

static void Way2(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if ((p->rev & 1) && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 0x22);
    }
}

static void Way12(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if (!(p->rev & 1) || duelWalkNum == 0) {
        DuelNextNextSpaceSet(DCUR(), 0x0D);
    }
}

static void Way14(void)
{
    MP3DUELPLAYER *p = DP(DCUR());

    if ((p->rev & 1) && duelWalkNum != 0) {
        DuelNextNextSpaceSet(DCUR(), 0x21);
    }
}

static void Way16(void)
{
    if (!(DP(DCUR())->rev & 1)) {
        DuelNextNextSpaceSet(DCUR(), 0x21);
    }
}

static void Way18(void)
{
    if (DP(DCUR())->rev & 1) {
        DuelNextNextSpaceSet(DCUR(), 0x22);
    }
}

/* ---- battle check (func_80118328): the opponent stands on my next space -> battle kind ---- */

static s32 GateBattle(void)
{
    MP3DUELPLAYER *me = DP(DCUR());
    MP3DUELPLAYER *opp = DP(DOPP());

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    if (me->nlink == 2) {
        if (me->rev & 1) {
            if (opp->rev & 1) {
                return 0;
            }
            if (me->nidx != 0) {
                return 3;
            }
            return (opp->nlink == 0) ? 0 : 3;
        }
        if (opp->rev & 1) {
            return 3;
        }
        if (me->nidx != 0) {
            return 0;
        }
        return (opp->nlink != 0) ? 0 : 3;
    }
    return (me->rev & 4) != 0;
}

static void GateBoardCreate(void)
{
    GateCreate();
}

static void GateBoardKill(void)
{
    GateKill();
}

static const DEVENT ggEvent[] = {
    /* D_80118914 */
    { 28, EV_PASS, DuelLapEvent0 },
    { 27, EV_PASS, DuelLapEvent1 },
    /* -5 / 7 = func_80110C3C, the turn start: main.c runs DuelTurnStart itself */
    { 30, EV_PASS, DuelBellPass },
    { 30, EV_STEP, DuelBellWay },
    /* D_80118DEC */
    { 34, EV_PASS, Gate34 },
    { 33, EV_PASS, Gate33 },
    { 13, EV_PASS, Way13 },
    { 1, EV_PASS, Way1 },
    { 19, EV_PASS, Way19 },
    { 19, EV_STEP, Way19Step },
    { 15, EV_PASS, Way15 },
    { 15, EV_STEP, Way15Step },
    { 26, EV_PASS, Way26 },
    { 2, EV_PASS, Way2 },
    { 12, EV_PASS, Way12 },
    { 14, EV_PASS, Way14 },
    { 16, EV_PASS, Way16 },
    { 18, EV_PASS, Way18 },
};

/* duel01 D_801188E4: all eleven happenings */
static const s8 ggHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardGateGuy = {
    "Gate Guy",
    ggEvent,
    sizeof(ggEvent) / sizeof(ggEvent[0]),
    GateBoardCreate,
    GateBoardKill,
    GateBattle,
    DuelHappenCommon,
    DuelBellBonusEnd,
    27, /* red corner */
    28, /* blue corner */
    ggHappen,
    30, /* the Belltop's event space */
    29, /* the Belltop */
    { 0x10, 0x11 },
    gg_80118CF0,
    -2,
    { { -12.0f, 0.0f }, { 12.0f, 0.0f } },
    NULL,
};
