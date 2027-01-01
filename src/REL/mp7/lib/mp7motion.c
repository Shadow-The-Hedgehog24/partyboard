/* MP7 port (SHARED), v17z192: Mario Party 7's Hu3DMotionKill.
 *
 * MP4's Hu3DMotionKill only refuses a motion that some model plays as its main motion (motId).
 * MP7's (0x8002E714 in MP7's main.dol) also refuses one that a model uses as its overlay, shift,
 * shape or cluster motion, and MP7 games count on that: they "kill" motions that are still in
 * use and keep playing them. With MP4's version the motion was freed, Hu3DExec ran it next
 * frame and read Hu3DMotion[id].hsf == NULL (Picture This: page flip motion, crash reading
 * address 0x48). mp7recomp.h maps Hu3DMotionKill here. The model fields have the same offsets
 * in both games (motId 0x08 ... motIdCluster 0x10-0x16). */
#define MP7_NO_REDIRECT
#include "game/hu3d.h"
#include "game/memory.h"

s32 Mp7MotionKill(s16 motId)
{
    HU3DMOTION *motion;
    HU3DMODEL *model;
    s16 i;
    s16 j;

    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return 0;
    }
    motion = &Hu3DMotion[motId];
    if (motion->hsf == NULL) {
        return 0;
    }
    model = Hu3DData;
    for (i = 0; i < HU3D_MODEL_MAX; i++, model++) {
        if (model->hsf == NULL || motion->modelId == i) {
            continue;
        }
        if (model->motId == motId || model->motIdOvl == motId || model->motIdShift == motId
            || model->motIdShape == motId) {
            return 0;
        }
        for (j = 0; j < HU3D_CLUSTER_MAX; j++) {
            if (model->motIdCluster[j] == motId) {
                return 0;
            }
        }
    }
    if (motion->modelId == -1) {
        HuMemDirectFree(motion->hsf);
    }
    else {
        Hu3DData[motion->modelId].motIdSrc = -1;
    }
    motion->hsf = NULL;
    return 1;
}

/* MP7's Hu3DMotionSet (0x8002E930). With motId -1 MP7 stops every motion of the model (unless
 * it plays its own source motion); MP4 sets motId -1 and then reads Hu3DMotion[-1] for the end
 * time. Any other motion behaves as in MP4. */
void Mp7MotionSet(s16 mdlId, s16 motId)
{
    HU3DMODEL *model;
    s16 i;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return;
    }
    if (motId != -1) {
        Hu3DMotionSet(mdlId, motId);
        return;
    }
    model = &Hu3DData[mdlId];
    if (model->motId == model->motIdSrc) {
        return;
    }
    model->motWork.speed = 1.0f;
    for (i = 0; i < HU3D_CLUSTER_MAX; i++) {
        model->motIdCluster[i] = -1;
    }
    model->motIdOvl = -1;
    model->motIdShift = -1;
    model->motIdShape = -1;
    model->motWork.time = 0.0f;
    model->motId = -1;
}
