/* MP5 and MP6 games in Bowser Mode: Bowser himself in a game that has no Bowser of its own, for the
 * m5NN_bowser.c / m6NN_bowser.c files. Include it after bowser_port.h and mp7/m757Dll/bowser_draw.h.
 * Model and moves are the ones of the MP7 games (m757Dll/bowser_body.h): bkoopa 7 is 245 high, a hero 150. */
#ifndef BOWSER_PORT_BODY_H
#define BOWSER_PORT_BODY_H

#include "game/data.h"

#define BPM_IDLE 0
#define BPM_LAUGH 1
#define BPM_HIT 2
#define BPM_PUNCH 3 /* uppercut, fist highest at 24-36 of 64 */
#define BPM_WALK 4
#define BPM_NUM 5

typedef struct {
    s16 mdl;
    s16 mot[BPM_NUM];
    s16 now;
    s16 plate;   /* the hover platform's drawing model */
    s32 once;    /* frames left of a move that plays once, then he stands again */
    s32 time;
    f32 scale;
    f32 rot;
    HuVecF pos;
} BOWSERPORTBODY;

static BOWSERPORTBODY pb = { -1 }; /* -1 until pbCreate: model 0 belongs to the game */

static const s32 pbMotFile[BPM_NUM] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 0xB),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1F),
    DATA_MAKE_NUM(DATADIR_M458, 42),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1A),
};

static void pbMotSet(s32 mot, s32 loop, f32 time, f32 speed)
{
    if (pb.mdl < 0 || pb.mot[mot] < 0 || (loop && pb.now == mot)) {
        return;
    }
    pb.now = (s16)mot;
    Hu3DModelAttrReset(pb.mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(pb.mdl, pb.mot[mot], time, 6.0f, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    Hu3DMotionSpeedSet(pb.mdl, speed);
}

/* a move that plays once for so many frames */
static void pbAct(s32 mot, s32 frames, f32 time, f32 speed)
{
    pb.once = frames;
    pbMotSet(mot, 0, time, speed);
}

static void pbPut(void)
{
    if (pb.mdl < 0) {
        return;
    }
    pb.time++;
    if (pb.once > 0 && --pb.once == 0) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    Hu3DModelPosSet(pb.mdl, pb.pos.x, pb.pos.y, pb.pos.z);
    Hu3DModelRotSet(pb.mdl, 0.0f, pb.rot, 0.0f);
}

static void pbShow(s32 on)
{
    if (pb.mdl >= 0) {
        if (on) {
            Hu3DModelAttrReset(pb.mdl, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(pb.mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

/* the disc he hovers on, with a glow under it */
static void pbPlateDraw(HU3DMODEL *model, Mtx mtx)
{
    f32 r = 120.0f * pb.scale, y = pb.pos.y - 4.0f, glow = 0.85f + 0.15f * (f32)sin(pb.time * 0.2);

    if (pb.mdl < 0) {
        return;
    }
    bdBegin(mtx, 1);
    bdColor(255, 120, 20, 90);
    bdDisc(pb.pos.x, y - 34.0f, pb.pos.z, r * 0.9f * glow, 0.0f);
    bdColor(255, 200, 80, 110);
    bdDisc(pb.pos.x, y - 26.0f, pb.pos.z, r * 0.6f * glow, 0.0f);
    bdBegin(mtx, 0);
    bdColor(60, 62, 74, 255);
    bdDisc(pb.pos.x, y - 14.0f, pb.pos.z, r, 0.0f);
    bdColor(110, 114, 130, 255);
    bdDisc(pb.pos.x, y, pb.pos.z, r, 0.0f);
    bdColor(200, 60, 40, 255);
    bdRing(pb.pos.x, y + 1.0f, pb.pos.z, r * 0.86f, r * 0.95f);
}

/* how high a model of the game is (its own units, not scaled), to stand him on it; def when that looks wrong */
static f32 pbTopGet(s16 mdl, f32 def)
{
    HSFDATA *hsf;
    f32 top = -100000.0f;
    s32 i;

    if (mdl < 0 || Hu3DData[mdl].hsf == NULL) {
        return def;
    }
    hsf = Hu3DData[mdl].hsf;
    for (i = 0; i < hsf->objectNum; i++) {
        if (hsf->object[i].type == HSF_OBJ_MESH && hsf->object[i].mesh.mesh.max.y > top) {
            top = hsf->object[i].mesh.mesh.max.y;
        }
    }
    OSReport("bowser port: model %d is %d high\n", mdl, (s32)top);
    return top < def * 0.4f || top > def * 2.5f ? def : top;
}

/* an empty model for a game that wants a number, when there was no memory for the real one. The engine calls the function
 * without looking, so it must not be NULL */
static void pbNilDraw(HU3DMODEL *model, Mtx mtx)
{
}

static s16 pbEmpty(void)
{
    return bdCreate(pbNilDraw, 3, 1);
}

/* FALSE = no memory for him (the game goes on without the picture) */
static s32 pbCreate(f32 scale, s32 plate, s32 cam)
{
    s32 i;
    void *data;

    memset(&pb, 0, sizeof(pb));
    pb.scale = scale;
    pb.now = -1;
    pb.plate = -1;
    pb.mdl = -1;
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data != NULL) {
        pb.mdl = Hu3DModelCreate(data);
    }
    if (pb.mdl < 0) {
        OSReport("bowser port: no model\n");
        return 0;
    }
    for (i = 0; i < BPM_NUM; i++) {
        data = HuDataReadNumHeapShortForce(pbMotFile[i], HU_MEMNUM_OVL, HEAP_MODEL);
        pb.mot[i] = data == NULL ? -1 : Hu3DJointMotion(pb.mdl, data);
    }
    HuDataDirClose(DATADIR_BKOOPA);
    HuDataDirClose(DATADIR_BKOOPASUIT);
    HuDataDirClose(DATADIR_M458);
    Hu3DModelScaleSet(pb.mdl, scale, scale, scale);
    Hu3DModelCameraSet(pb.mdl, cam);
    if (plate) {
        pb.plate = bdCreate(pbPlateDraw, 5, cam);
    }
    pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    return 1;
}

#endif
