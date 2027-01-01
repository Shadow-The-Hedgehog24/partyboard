/* MP3 Duel Mode: the two duelists and their partners on the map, walking, junctions (MP3 ovl 0x81
 * func_800ECC34 step, func_800FCF50 placement, func_800ECF1C partner offsets, partner objects func_800D8010). */
#include "duel.h"

#define DUEL_CHAR_SCALE 1.0f     /* the MP4 heroes keep their size, as on the MP3 boards */
/* MP3 models: ovl 0x81 D_80101C48 scale x the duel world's 0.1 x MP3D_UNIT (Koopa 160 FORM units tall = 80) */
#define DUEL_MDL_SCALE (0.1f * MP3D_UNIT)
static const float duelPartnerMdlScale[MP3DUEL_PARTNERS] = {
    1.0f, 1.2f, 0.9f, 1.2f, 0.6f, 0.4f, 1.0f, 0.6f, 0.6f, 0.9f, 2.0f, 0.8f
};
#define DUEL_PARTNER_OFS 120.0f  /* func_800ECF1C: 12 MP3 units in front / behind, at the heroes' size */
#define DUEL_SAME_OFS 90.0f      /* func_800FCD44: two duelists on one space stand apart */

static const s32 duelMotFile[DUEL_MOT_NUM] = { 0, 2, 3, 5, 23, 22 }; /* MP4 character motion files */

typedef struct {
    s16 mdl;
    s16 mot[DUEL_MOT_NUM];
    s32 motNow;
    Vec pos;
    float rotY;
    s16 pmdl[2];        /* partner models */
    s16 pmot[2][6];     /* 0-3 MP3 motions, 4-5 attack */
    s8 pid[2];          /* partner shown */
    s8 pmotNow[2];
    Vec ppos[2];
    float prot[2];
} DUELACTOR;

static DUELACTOR da[2];
s16 duelPlayerMdl[2];

/* ---- the duelists -------------------------------------------------------------------------------- */

void DuelPlayerCreate(s32 player)
{
    DUELACTOR *a = &da[player];
    s32 chr = DP(player)->character;
    s32 i;

    memset(a, 0, sizeof(*a));
    a->mdl = -1;
    for (i = 0; i < DUEL_MOT_NUM; i++) {
        a->mot[i] = -1;
    }
    a->pmdl[0] = a->pmdl[1] = -1;
    a->pid[0] = a->pid[1] = -1;
    CharDataShortForceSet(TRUE);
    a->mdl = CharModelCreate(chr, 2);
    CharDataShortForceSet(FALSE);
    duelPlayerMdl[player] = a->mdl;
    if (a->mdl < 0) {
        return;
    }
    for (i = 0; i < DUEL_MOT_NUM; i++) {
        a->mot[i] = CharMotionCreate(chr, duelMotFile[i]);
    }
    Hu3DModelCameraSet(a->mdl, 1);
    Hu3DModelLayerSet(a->mdl, 1);
    Hu3DModelScaleSet(a->mdl, DUEL_CHAR_SCALE, DUEL_CHAR_SCALE, DUEL_CHAR_SCALE);
    if (a->mot[DUEL_MOT_IDLE] >= 0) {
        CharMotionSet(chr, a->mot[DUEL_MOT_IDLE]);
    }
    Hu3DModelAttrSet(a->mdl, HU3D_MOTATTR_LOOP);
    a->motNow = DUEL_MOT_IDLE;
    for (i = 0; i < 2; i++) {
        DuelPartnerCreate(player, i);
    }
    DuelPlayerPlace(player);
}

void DuelPlayerKill(s32 player)
{
    DUELACTOR *a = &da[player];
    s32 i;

    for (i = 0; i < 2; i++) {
        DuelPartnerKill(player, i);
    }
    if (a->mdl >= 0) {
        CharModelKill(DP(player)->character);
    }
    a->mdl = -1;
}

void DuelPlayersSwap(void)
{
    DUELACTOR t = da[0];
    s16 m = duelPlayerMdl[0];

    da[0] = da[1];
    da[1] = t;
    duelPlayerMdl[0] = duelPlayerMdl[1];
    duelPlayerMdl[1] = m;
}

static void ActorUpdate(s32 player)
{
    DUELACTOR *a = &da[player];
    s32 i;

    if (a->mdl >= 0) {
        Hu3DModelPosSet(a->mdl, a->pos.x, a->pos.y, a->pos.z);
        Hu3DModelRotSet(a->mdl, 0.0f, a->rotY, 0.0f);
    }
    for (i = 0; i < 2; i++) {
        if (a->pmdl[i] >= 0) {
            Hu3DModelPosSet(a->pmdl[i], a->ppos[i].x, a->ppos[i].y, a->ppos[i].z);
            Hu3DModelRotSet(a->pmdl[i], 0.0f, a->prot[i], 0.0f);
        }
    }
}

void DuelPlayerMot(s32 player, s32 mot, BOOL loop)
{
    DUELACTOR *a = &da[player];

    if (mot < 0 || mot >= DUEL_MOT_NUM || a->mdl < 0 || a->mot[mot] < 0) {
        return;
    }
    if (a->motNow == mot && loop) {
        return;
    }
    a->motNow = mot;
    CharMotionShiftSet(DP(player)->character, a->mot[mot], 0.0f, 8.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

void DuelPlayerPosGet(s32 player, Vec *pos)
{
    *pos = da[player].pos;
}

void DuelPlayerPosSet(s32 player, Vec *pos)
{
    da[player].pos = *pos;
    ActorUpdate(player);
}

float DuelAngleTo(Vec *from, Vec *to)
{
    float dx = to->x - from->x;
    float dz = to->z - from->z;

    if (dx * dx + dz * dz < 1.0f) {
        return 0.0f;
    }
    return MTXRadToDeg(atan2f(dx, dz));
}

void DuelPlayerRot(s32 player, float rotY)
{
    da[player].rotY = rotY;
    ActorUpdate(player);
}

void DuelPlayerFace(s32 player, Vec *to)
{
    DuelPlayerRot(player, DuelAngleTo(&da[player].pos, to));
}

void DuelPlayerFaceCam(s32 player)
{
    DuelPlayerRot(player, 0.0f);
}

/* func_800ECF1C: where the partners stand: the front one toward the next space, the back one toward the space
   the duelist came from (rev bit 2 swaps the two directions) */
static void PartnerSpots(s32 player, Vec *at, Vec *front, Vec *back)
{
    MP3DUELPLAYER *p = DP(player);
    Vec next, prev;
    s32 ns = DuelNextSpace(player);
    s32 bs = DuelBackSpace(player);
    float af, ab;

    if (ns >= 0) {
        DuelSpacePos(ns, &next);
    } else {
        next = *at;
        next.z += 1.0f;
    }
    if (bs >= 0) {
        DuelSpacePos(bs, &prev);
    } else {
        prev = *at;
        prev.z -= 1.0f;
    }
    if (p->rev & 4) {
        Vec t = next;

        next = prev;
        prev = t;
    }
    af = MTXDegToRad(DuelAngleTo(at, &next));
    ab = MTXDegToRad(DuelAngleTo(at, &prev));
    front->x = at->x + sinf(af) * DUEL_PARTNER_OFS;
    front->z = at->z + cosf(af) * DUEL_PARTNER_OFS;
    front->y = at->y;
    back->x = at->x + sinf(ab) * DUEL_PARTNER_OFS;
    back->z = at->z + cosf(ab) * DUEL_PARTNER_OFS;
    back->y = at->y;
}

/* func_800FCF50: stand on the current space (beside the other duelist when both are there), partners around */
void DuelPlayerPlace(s32 player)
{
    DUELACTOR *a = &da[player];
    MP3DUELPLAYER *p = DP(player);
    MP3DUELPLAYER *o = DP(player ^ 1);
    Vec at, front, back;

    DuelSpacePos(DuelPlayerSpace(player), &at);
    if (player != DCUR() && p->clink == o->clink && p->cidx == o->cidx) {
        at.x += (player == 0) ? -DUEL_SAME_OFS : DUEL_SAME_OFS;
    }
    a->pos = at;
    PartnerSpots(player, &at, &front, &back);
    a->ppos[0] = front;
    a->ppos[1] = back;
    a->prot[0] = a->prot[1] = a->rotY;
    ActorUpdate(player);
}

void DuelPartnersPlace(s32 player)
{
    DuelPlayerPlace(player);
}

void DuelPlayerJumpTo(s32 player, Vec *to, s32 time)
{
    DUELACTOR *a = &da[player];
    Vec from = a->pos;
    s32 t;

    DuelPlayerMot(player, DUEL_MOT_JUMP, FALSE);
    for (t = 1; t <= time; t++) {
        float f = (float)t / time;

        a->pos.x = from.x + (to->x - from.x) * f;
        a->pos.z = from.z + (to->z - from.z) * f;
        a->pos.y = from.y + (to->y - from.y) * f + sinf(f * M_PI) * 150.0f;
        ActorUpdate(player);
        HuPrcVSleep();
    }
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
}

/* move the duelist and partners from where they are to stand at `to` (partners follow behind / lead ahead) */
static void WalkTo(s32 player, Vec *to, s32 time, BOOL run)
{
    DUELACTOR *a = &da[player];
    Vec from = a->pos;
    Vec pf0 = a->ppos[0], pb0 = a->ppos[1];
    Vec front, back;
    s32 t;

    PartnerSpots(player, to, &front, &back);
    DuelPlayerRot(player, DuelAngleTo(&from, to));
    DuelPlayerMot(player, run ? DUEL_MOT_RUN : DUEL_MOT_WALK, TRUE);
    for (t = 0; t < 2; t++) {
        DuelPartnerMot(player, t, 1, TRUE);
    }
    for (t = 1; t <= time; t++) {
        float f = (float)t / time;

        a->pos.x = from.x + (to->x - from.x) * f;
        a->pos.y = from.y + (to->y - from.y) * f;
        a->pos.z = from.z + (to->z - from.z) * f;
        a->ppos[0].x = pf0.x + (front.x - pf0.x) * f;
        a->ppos[0].y = pf0.y + (front.y - pf0.y) * f;
        a->ppos[0].z = pf0.z + (front.z - pf0.z) * f;
        a->ppos[1].x = pb0.x + (back.x - pb0.x) * f;
        a->ppos[1].y = pb0.y + (back.y - pb0.y) * f;
        a->ppos[1].z = pb0.z + (back.z - pb0.z) * f;
        a->prot[0] = DuelAngleTo(&pf0, &front);
        a->prot[1] = DuelAngleTo(&pb0, &back);
        ActorUpdate(player);
        DuelViewTarget(&a->pos);
        HuPrcVSleep();
    }
    for (t = 0; t < 2; t++) {
        DuelPartnerMot(player, t, 0, TRUE);
    }
}

void DuelPlayerWalkTo(s32 player, Vec *to, float speed)
{
    float dx = to->x - da[player].pos.x;
    float dz = to->z - da[player].pos.z;
    s32 time = (s32)(sqrtf(dx * dx + dz * dz) / speed);

    WalkTo(player, to, (time < 1) ? 1 : time, speed > 30.0f);
}

/* func_800ECC34: one step to the next space (nlink, nidx). MP3 frames: speed 5 / 4 / 3 per walk speed setting;
   here about as fast as MP3 (30 fps) at 60 fps */
void DuelStep(s32 player, float speed)
{
    Vec to;
    s32 ns = DuelNextSpace(player);

    if (ns < 0) {
        return;
    }
    DuelSpacePos(ns, &to);
    WalkTo(player, &to, (s32)(speed * 4.0f), FALSE);
}

/* warp to a space: chain position from the space, facing along its chain */
void DuelWarp(s32 player, s32 space)
{
    s8 c, i;

    DuelSpaceFind(space, &c, &i);
    DuelPosSet(player, c, i);
    DuelPlayerPlace(player);
}

void DuelPlayerWin(s32 player)
{
    DuelPlayerFaceCam(player);
    DuelPlayerMot(player, DUEL_MOT_WIN, FALSE);
    HuPrcSleep(50);
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
}

void DuelPlayerLose(s32 player)
{
    DuelPlayerFaceCam(player);
    DuelPlayerMot(player, DUEL_MOT_LOSE, FALSE);
    HuPrcSleep(50);
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
}

/* ---- partner models --------------------------------------------------------------------------- */

/* MP3 steps its motions two keys in each of its frames (hmfman.c func_8001B0B4, always called with 2); the
   converted ones have a key every two time units, so MP3's speed 1 is 2 here */
void DuelMotStart(s16 mdl, s16 mot, float shift, BOOL loop)
{
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
    if (shift > 0.0f) {
        Hu3DMotionShiftSet(mdl, mot, 0.0f, shift, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
        Hu3DMotionShiftSpeedSet(mdl, 2.0f);
    } else {
        Hu3DMotionSet(mdl, mot);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        if (loop) {
            Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
        }
    }
    Hu3DMotionSpeedSet(mdl, 2.0f);
}

void DuelPartnerCreate(s32 player, s32 slot)
{
    DUELACTOR *a = &da[player];
    s32 id = DP(player)->p.id[slot];
    s32 k;

    DuelPartnerKill(player, slot);
    if (id < 0 || id >= MP3DUEL_PARTNERS) {
        return;
    }
    a->pmdl[slot] = Hu3DModelCreateFile(MP3D_FILE_PARTNER(id));
    if (a->pmdl[slot] < 0) {
        return;
    }
    a->pid[slot] = id;
    Hu3DModelCameraSet(a->pmdl[slot], 1);
    Hu3DModelLayerSet(a->pmdl[slot], 1);
    Hu3DModelScaleSet(a->pmdl[slot], DUEL_MDL_SCALE * duelPartnerMdlScale[id], DUEL_MDL_SCALE * duelPartnerMdlScale[id],
        DUEL_MDL_SCALE * duelPartnerMdlScale[id]);
    for (k = 0; k < 6; k++) {
        a->pmot[slot][k] = -1;
    }
    for (k = 0; k < 4; k++) {
        a->pmot[slot][k] = Hu3DMotionCreateFile(MP3D_FILE_PMOT(id, k));
    }
    for (k = 0; k < 2; k++) {
        u8 *head = HuDataSelHeapReadNum(MP3D_FILE_PATK(id, k), HU_MEMNUM_OVL, HEAP_MODEL);

        if (head != NULL && head[0] == 'H' && head[1] == 'S' && head[2] == 'F') {
            a->pmot[slot][4 + k] = Hu3DMotionCreate(head);
        } else if (head != NULL) {
            HuMemDirectFree(head);
        }
    }
    a->pmotNow[slot] = -1;
    DuelPartnerMot(player, slot, 0, TRUE);
    a->ppos[slot] = a->pos;
    ActorUpdate(player);
}

void DuelPartnerKill(s32 player, s32 slot)
{
    DUELACTOR *a = &da[player];

    if (a->pmdl[slot] >= 0) {
        s32 k;

        Hu3DModelKill(a->pmdl[slot]);
        for (k = 0; k < 6; k++) {
            if (a->pmot[slot][k] >= 0) {
                Hu3DMotionKill(a->pmot[slot][k]);
            }
            a->pmot[slot][k] = -1;
        }
    }
    a->pmdl[slot] = -1;
    a->pid[slot] = -1;
}

void DuelPartnerMot(s32 player, s32 slot, s32 mot, BOOL loop)
{
    DUELACTOR *a = &da[player];
    s16 m;

    if (a->pmdl[slot] < 0 || mot < 0 || mot >= 6 || (a->pmotNow[slot] == mot && loop)) {
        return;
    }
    m = a->pmot[slot][mot];
    if (m < 0) {
        return;
    }
    a->pmotNow[slot] = mot;
    DuelMotStart(a->pmdl[slot], m, 6.0f, loop);
}

s16 DuelPartnerMdl(s32 player, s32 slot)
{
    return da[player].pmdl[slot];
}

void DuelPartnerPosGet(s32 player, s32 slot, Vec *pos)
{
    *pos = da[player].ppos[slot];
}

void DuelPartnerPosSet(s32 player, s32 slot, Vec *pos)
{
    da[player].ppos[slot] = *pos;
    ActorUpdate(player);
}

void DuelPartnerFace(s32 player, s32 slot, Vec *to)
{
    da[player].prot[slot] = DuelAngleTo(&da[player].ppos[slot], to);
    ActorUpdate(player);
}

/* where the partner of a slot stands when the duelist is where it is now (func_800ECF1C) */
void DuelPartnerSpotGet(s32 player, s32 slot, Vec *pos)
{
    Vec front, back;

    PartnerSpots(player, &da[player].pos, &front, &back);
    *pos = (slot == 0) ? front : back;
}

float DuelPlayerRotGet(s32 player)
{
    return da[player].rotY;
}

/* a partner's model on the map before it has joined anyone (the partner roulette's booth) */
float DuelPartnerScale(s32 id)
{
    return DUEL_MDL_SCALE * duelPartnerMdlScale[id];
}

/* a partner model again after its id changed (new partner, swap, removed) */
void DuelPartnersRefresh(s32 player)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (da[player].pid[i] != DP(player)->p.id[i]) {
            DuelPartnerCreate(player, i);
        }
    }
    DuelPlayerPlace(player);
}

/* ---- junctions --------------------------------------------------------------------------------- */

/* choose one of num ways (spaces): humans with the stick + A (R: View Map), COM through tree (0 / 1 = way) or at
   random. Returns the index */
s32 DuelJunction(s32 player, s32 num, s16 *space, const DTREE *tree, s32 cancelOk)
{
    Vec at, to[4];
    s32 i, pick;

    DuelPlayerPosGet(player, &at);
    for (i = 0; i < num && i < 4; i++) {
        DuelSpacePos(space[i], &to[i]);
    }
    if (DuelIsCom(player)) {
        pick = (tree != NULL) ? DuelTreeRun(tree) : DuelRand(num);
        if (pick >= num) {
            pick = num - 1;
        }
    } else {
        pick = -1;
    }
    return DuelArrowPick(player, num, to, pick, cancelOk);
}
