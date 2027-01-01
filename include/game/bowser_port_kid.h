/* MP5 and MP6 games in Bowser Mode: up to three Koopa Kids who help Bowser, for the m5NN_bowser.c / m6NN_bowser.c
 * files. Include it after bowser_port.h. Mario Party 4's own Koopa Kid (bkoopa 14, about 140 high) with his own moves,
 * and every Kid has another color (Kyle's rule). He has no walk, so he hops along. When there is no memory for one,
 * pk[i].mdl stays -1 and the game's rules go on without the picture. */
#ifndef BOWSER_PORT_KID_H
#define BOWSER_PORT_KID_H

#include "game/chrman.h"
#include "game/data.h"

#define PK_MAX 3
#define PKM_IDLE 0
#define PKM_THROW 1 /* a wide swing of the right arm, 100 frames */
#define PKM_CHEER 2
#define PKM_NUM 3

typedef struct {
    s16 mdl;
    s16 mot[PKM_NUM];
    s16 now;
    s32 once;   /* frames left of a move that plays once */
    s32 on;     /* to be seen */
    s32 color;
    HuVecF pos; /* where he is; hops are only drawn */
    f32 rot;
    f32 hop;    /* where in the hop he is, 0..1 */
} BOWSERPORTKID;

/* -1 until pkCreate: a game that makes no Kids must not touch model 0 */
static BOWSERPORTKID pk[PK_MAX] = { { -1 }, { -1 }, { -1 } };

static const s32 pkMotFile[PKM_NUM] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 18),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 16),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 20),
};

static void pkShow(s32 i, s32 on)
{
    pk[i].on = on;
    if (pk[i].mdl >= 0) {
        if (on) {
            Hu3DModelAttrReset(pk[i].mdl, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(pk[i].mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

static void pkMotSet(s32 i, s32 mot, s32 loop, f32 time, f32 speed)
{
    if (pk[i].mdl < 0 || pk[i].mot[mot] < 0 || (loop && pk[i].now == mot)) {
        return;
    }
    pk[i].now = (s16)mot;
    Hu3DModelAttrReset(pk[i].mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(pk[i].mdl, pk[i].mot[mot], time, 4.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    Hu3DMotionSpeedSet(pk[i].mdl, speed);
}

static void pkAct(s32 i, s32 mot, s32 frames, f32 time, f32 speed)
{
    pk[i].once = frames;
    pkMotSet(i, mot, 0, time, speed);
}

/* a color no Kid before this one has, and not the one of a hero who plays Koopa Kid */
static s32 pkColorGet(s32 no)
{
    s32 i, k, color = 0;

    for (k = 0; k < 60; k++) {
        color = KoopaKidColorRandom();
        for (i = 0; i < no && pk[i].color != color; i++) {
        }
        if (i >= no) {
            return color;
        }
    }
    return no; /* 0 normal, 1 red, 2 green */
}

/* n Kids, not to be seen yet */
static void pkCreate(s32 n, f32 scale, s32 layer, s32 cam)
{
    s32 i, k;
    void *data;

    for (i = 0; i < PK_MAX; i++) {
        memset(&pk[i], 0, sizeof(pk[i]));
        pk[i].mdl = pk[i].now = -1;
    }
    for (i = 0; i < n && i < PK_MAX; i++) {
        data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 14), HU_MEMNUM_OVL, HEAP_MODEL);
        if (data == NULL) {
            OSReport("bowser port: no memory for Koopa Kid %d\n", i);
            break;
        }
        pk[i].mdl = Hu3DModelCreate(data);
        if (pk[i].mdl < 0) {
            break;
        }
        pk[i].color = pkColorGet(i);
        KoopaKidColorHu3DSet(pk[i].mdl, pk[i].color);
        for (k = 0; k < PKM_NUM; k++) {
            data = HuDataReadNumHeapShortForce(pkMotFile[k], HU_MEMNUM_OVL, HEAP_MODEL);
            pk[i].mot[k] = data == NULL ? -1 : Hu3DJointMotion(pk[i].mdl, data);
        }
        Hu3DModelScaleSet(pk[i].mdl, scale, scale, scale);
        Hu3DModelLayerSet(pk[i].mdl, layer);
        Hu3DModelCameraSet(pk[i].mdl, cam);
        Hu3DModelShadowSet(pk[i].mdl);
        pkMotSet(i, PKM_IDLE, 1, i * 9.0f, 1.0f);
        pkShow(i, 0);
    }
    HuDataDirClose(DATADIR_BKOOPA);
}

/* one frame of a Kid: go = he moves, so he hops */
static void pkPut(s32 i, s32 go)
{
    f32 up;

    if (pk[i].once > 0 && --pk[i].once == 0) {
        pkMotSet(i, PKM_IDLE, 1, 0.0f, 1.0f);
    }
    if (go || pk[i].hop > 0.0f) {
        pk[i].hop += 0.08f;
        if (pk[i].hop >= 1.0f) {
            pk[i].hop = go ? pk[i].hop - 1.0f : 0.0f;
        }
    }
    up = pk[i].hop * (1.0f - pk[i].hop) * 4.0f * 40.0f;
    if (pk[i].mdl >= 0) {
        Hu3DModelPosSet(pk[i].mdl, pk[i].pos.x, pk[i].pos.y + up, pk[i].pos.z);
        Hu3DModelRotSet(pk[i].mdl, 0.0f, pk[i].rot, 0.0f);
    }
}

#endif
