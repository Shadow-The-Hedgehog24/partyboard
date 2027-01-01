/* Backtrack (MP3 duel map 6, overlay 0x60 "duel06"; spaces MainFS 0x13 file 582, picture HVQ dir 29).
 * One loop: [20 1 2 3 4 5 22 6 7 8 9 10 23 12 13 0 11 14 21 15 16 17 18 19].
 * Five Back Spaces (20 4 8 0 16) each have a lever (models 0x13/0x153 + motion 0x154 at spaces 31 25 24 33 32):
 * landing on one pulls it and BOTH duelists turn round (GwSystem.boardData.halfWordBytes[0] = the direction).
 * Belltop at 28 (hit from 23). Start: blue 21 (player 0), red 22 (player 1).
 * Event tables D_801146C4 and D_80114750 (tools/dumpev.py). */
#include "duel.h"
#include "game/hsfman.h"
#include "game/data.h"
#include "game/memory.h"
#include "string.h"

#define BT_LEVER_NUM 5
#define BT_DIR DW->halfWord[0] /* MP3 GwSystem.boardData.halfWordBytes[0]: 1 = everybody walks backwards */

static const s16 btBackSpace[BT_LEVER_NUM] = { 20, 4, 8, 0, 16 };          /* D_8011471C */
static const s16 btLeverSpace[BT_LEVER_NUM] = { 31, 25, 24, 33, 32 };      /* D_801144F0 */
static const float btLeverRot[BT_LEVER_NUM] = { 0.0f, -12.0f, 192.0f, -192.0f, 12.0f }; /* D_801144FC */
static s16 btLeverMdl[BT_LEVER_NUM] = { -1, -1, -1, -1, -1 };

/* the lever's pull is an MP3 vertex animation (0x13/0x154 MTSK/SKNX, 24 keys, one every 2 MP3 frames), baked by
   tools/make_mp3duel.py vanm_file with MP3's own decoder: keys of HSF vertex positions + normals per object,
   blended here like func_80030414 and written into the model's vertex / normal arrays (GX reads them by index).
   MP3 makes lever 0 and links the others to it (func_8010E95C), so one update moves all five. */
typedef struct {
    char name[32];
    u32 nv, nn, posOfs, nrmOfs;
} VANMOBJ;

typedef struct {
    char magic[4];
    u16 frames, keys, ivl, objNum;
    VANMOBJ obj[1];
} VANM;

static VANM *btVanm;

static void LeverTimeSet(float t)
{
    HSFDATA *hsf;
    s32 key, key2, o, i, j;
    float f, g;

    if (btLeverMdl[0] < 0 || btVanm == NULL) {
        return;
    }
    hsf = Hu3DData[btLeverMdl[0]].hsf;
    if (t < 0.0f) {
        t = 0.0f;
    }
    key = (s32)(t / btVanm->ivl);
    if (key > btVanm->keys - 1) {
        key = btVanm->keys - 1;
    }
    f = (t - key * btVanm->ivl) / btVanm->ivl;
    key2 = key + 1;
    if (key2 > btVanm->keys - 1) {
        key2 = btVanm->keys - 1;
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    g = 1.0f - f;
    for (o = 0; o < btVanm->objNum; o++) {
        VANMOBJ *vo = &btVanm->obj[o];
        HSFOBJECT *obj = NULL;
        float *p0, *p1, *dst;
        s8 *n0, *n1, *nd;

        for (i = 0; i < hsf->objectNum; i++) {
            if (hsf->object[i].name != NULL && strcmp(hsf->object[i].name, vo->name) == 0) {
                obj = &hsf->object[i];
                break;
            }
        }
        if (obj == NULL || obj->mesh.vertex == NULL || obj->mesh.vertex->count < (s32)vo->nv) {
            continue;
        }
        p0 = (float *)((u8 *)btVanm + vo->posOfs) + key * vo->nv * 3;
        p1 = (float *)((u8 *)btVanm + vo->posOfs) + key2 * vo->nv * 3;
        dst = obj->mesh.vertex->data;
        for (j = 0; j < (s32)vo->nv * 3; j++) {
            dst[j] = p0[j] * g + p1[j] * f;
        }
        DCStoreRange(dst, vo->nv * 3 * sizeof(float));
        if (obj->mesh.normal != NULL && obj->mesh.normal->count >= (s32)vo->nn) {
            n0 = (s8 *)btVanm + vo->nrmOfs + key * vo->nn * 3;
            n1 = (s8 *)btVanm + vo->nrmOfs + key2 * vo->nn * 3;
            nd = obj->mesh.normal->data;
            for (j = 0; j < (s32)vo->nn * 3; j++) {
                nd[j] = (s8)(n0[j] * g + n1[j] * f);
            }
            DCStoreRange(nd, vo->nn * 3);
        }
    }
}

/* func_8010EAD0: the levers stand at the end of the pull while the direction is 0, at the start while it is 1 */
static float LeverMax(void)
{
    return (btVanm != NULL) ? (float)btVanm->frames : 0.0f;
}

static void BackCreate(void)
{
    Vec pos;
    s32 k;

    btVanm = HuDataSelHeapReadNum(MP3D_FILE_OBJ(MP3D_OBJ_LEVER_VANM), HU_MEMNUM_OVL, HEAP_MODEL);
    if (btVanm != NULL && (btVanm->magic[0] != 'V' || btVanm->magic[1] != 'A' || btVanm->magic[2] != 'N' || btVanm->magic[3] != 'M')) {
        HuMemDirectFree(btVanm);
        btVanm = NULL;
    }
    for (k = 0; k < BT_LEVER_NUM; k++) {
        s16 m = (k == 0) ? Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_LEVER))
                         : ((btLeverMdl[0] >= 0) ? Hu3DModelLink(btLeverMdl[0]) : -1);

        btLeverMdl[k] = m;
        if (m < 0) {
            continue;
        }
        Hu3DModelCameraSet(m, 1);
        Hu3DModelLayerSet(m, 1);
        /* Hu3DModelScaleSet(0.1) in MP3 units */
        Hu3DModelScaleSet(m, MP3D_MDL_SCALE, MP3D_MDL_SCALE, MP3D_MDL_SCALE);
        DuelSpacePos(btLeverSpace[k], &pos);
        Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
        Hu3DModelRotSet(m, 0.0f, btLeverRot[k], 0.0f);
    }
    LeverTimeSet(BT_DIR ? 0.0f : LeverMax());
}

static void BackKill(void)
{
    s32 k;

    for (k = BT_LEVER_NUM - 1; k >= 0; k--) { /* the links before the model they share */
        if (btLeverMdl[k] >= 0) {
            Hu3DModelKill(btLeverMdl[k]);
        }
        btLeverMdl[k] = -1;
    }
    if (btVanm != NULL) {
        HuMemDirectFree(btVanm);
        btVanm = NULL;
    }
}

/* func_8010EBAC: pull (direction 1 -> forwards to the end, 0 -> back to the start), one MP3 frame a 30 fps frame */
static void LeverPull(void)
{
    float max = LeverMax();
    float t = BT_DIR ? 0.0f : max;

    DuelFX(0x1ED, 0x316);
    if (btLeverMdl[0] >= 0) {
        while (BT_DIR ? (t < max) : (t > 0.0f)) {
            t += BT_DIR ? 0.5f : -0.5f;
            if (t > max) {
                t = max;
            }
            if (t < 0.0f) {
                t = 0.0f;
            }
            LeverTimeSet(t);
            HuPrcVSleep();
        }
    }
    DUEL_SLEEP(5);
}

/* func_801140A0: turn a duelist round for the new direction (next <-> back); the way over the loop's ends
   (19 / 20) is set again if the player stands next to them */
static void BackTurn(s32 player)
{
    MP3DUELPLAYER *p = DP(player);
    s8 l = p->nlink, i = p->nidx;
    s8 chain, idx;

    p->nlink = p->blink;
    p->nidx = p->bidx;
    p->blink = l;
    p->bidx = i;
    if (BT_DIR) {
        p->rev = 1;
        DuelSpaceFind(1, &chain, &idx);
        if (p->cidx == idx) {
            DuelNextNextSpaceSet(player, 19);
            return;
        }
    }
    else {
        p->rev = 0;
        DuelSpaceFind(18, &chain, &idx);
        if (p->cidx == idx) {
            DuelNextNextSpaceSet(player, 20);
            return;
        }
    }
    p->nnlink = -1;
    p->nnidx = -1;
}

/* func_80114174 (land on 20 / 4 / 8 / 0 / 16): the camera goes to the space's lever, it is pulled, everybody
   turns round (partners swap places too), 2300 "Oh my! You're now moving in the other direction!" */
static void BackLever(void)
{
    s32 cur = DCUR();
    s32 space = DuelPlayerSpace(cur);
    s32 k;
    Vec pos;

    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelPlayerFaceCam(cur);
    DUEL_SLEEP(8);
    DuelStatusShow(FALSE);
    for (k = 0; k < BT_LEVER_NUM; k++) {
        if (btBackSpace[k] == space) {
            break;
        }
    }
    if (k >= BT_LEVER_NUM) {
        k = 0;
    }
    DuelSpacePos(btLeverSpace[k], &pos);
    DuelViewTarget(&pos);
    HuPrcSleep(30);
    LeverPull();
    BT_DIR ^= 1;
    BackTurn(0);
    BackTurn(1);
    DuelPartnersSwap(0);
    DuelPartnersSwap(1);
    DuelViewFocusPlayer(cur);
    HuPrcSleep(30);
    DuelStatusShow(TRUE);
    DuelMesId(cur, 0x2300, NULL, NULL);
}

static BOOL CameFromAhead(s32 player) /* back == the chain's next one */
{
    MP3DUELPLAYER *p = DP(player);

    return DuelSpaceGet(p->blink, p->bidx) == DuelSpaceGet(p->clink, p->cidx + 1);
}

static BOOL CameFromBehind(s32 player)
{
    MP3DUELPLAYER *p = DP(player);

    return DuelSpaceGet(p->blink, p->bidx) == DuelSpaceGet(p->clink, p->cidx - 1);
}

static void Way20(void) /* func_80113E74: backwards over the loop's start */
{
    if (CameFromAhead(DCUR())) {
        DuelNextSpaceSet(DCUR(), 19);
    }
}

static void Way19(void) /* func_80113F14: forwards over the loop's end */
{
    if (CameFromBehind(DCUR())) {
        DuelNextSpaceSet(DCUR(), 20);
    }
}

static void Way18(void) /* func_80113FB4 */
{
    if (!(DP(DCUR())->rev & 1)) {
        DuelNextNextSpaceSet(DCUR(), 20);
    }
}

static void Way1(void) /* func_80113FF0 */
{
    if (DP(DCUR())->rev & 1) {
        DuelNextNextSpaceSet(DCUR(), 19);
    }
}

/* func_80114034: kind 0 when the next space is the opponent's */
static s32 BackBattle(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *me = DP(cur);
    MP3DUELPLAYER *opp = DP(cur ^ 1);

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    return 0;
}

/* func_80114324: the other duelist waits between 23 and the Belltop (28), facing the board's direction */
static void BackBonusEnd(void)
{
    s32 other = DCUR() ^ 1;
    MP3DUELPLAYER *p = DP(other);
    s8 chain, idx;
    Vec a, b, mid, f, r;
    float ofs = BT_DIR ? 12.0f : -12.0f;

    DuelSpaceFind(23, &chain, &idx);
    DuelPosSet(other, chain, idx);
    p->rev = 0;
    p->nnlink = -1;
    p->nnidx = -1;
    if (BT_DIR) {
        BackTurn(other);
    }
    DuelSpacePos(23, &a);
    DuelSpacePos(28, &b);
    mid.x = (a.x + b.x) * 0.5f;
    mid.y = (a.y + b.y) * 0.5f;
    mid.z = (a.z + b.z) * 0.5f;
    f = mid;
    r = mid;
    f.x += ofs * MP3D_UNIT;
    r.x -= ofs * MP3D_UNIT;
    DuelPlayerPosSet(other, &mid);
    DuelPartnerPosSet(other, 0, &f);
    DuelPartnerPosSet(other, 1, &r);
}

static const DEVENT btEvent[] = {
    /* D_801146C4 */
    { 21, EV_PASS, DuelLapEvent0 },
    { 22, EV_PASS, DuelLapEvent1 },
    { 23, EV_PASS, DuelBellPass },
    /* (23 act 8 = func_80114474: empty) */
    /* D_80114750 */
    { 19, EV_PASS, Way19 },
    { 18, EV_PASS, Way18 },
    { 1, EV_PASS, Way1 },
    { 20, EV_LAND, BackLever },
    { 20, EV_PASS, Way20 },
    { 4, EV_LAND, BackLever },
    { 8, EV_LAND, BackLever },
    { 0, EV_LAND, BackLever },
    { 16, EV_LAND, BackLever },
};

static const s8 btHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardBacktrack = {
    "Backtrack",
    btEvent,
    sizeof(btEvent) / sizeof(btEvent[0]),
    BackCreate,
    BackKill,
    BackBattle,
    DuelHappenCommon,
    BackBonusEnd,
    22, /* red corner */
    21, /* blue corner */
    btHappen,
    23, /* the Belltop's event space */
    28, /* the Belltop */
    { -1, -1 },
    NULL,
    -1,
    { { 0.0f, 0.0f }, { 0.0f, 0.0f } }, /* (BackBonusEnd places them) */
    NULL,
};
