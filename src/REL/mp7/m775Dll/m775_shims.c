/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m775). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

void m775_MotionClusterTimeSet(s16 mdl, s16 clusterNo, f32 time)
{
    if (mdl < 0 || mdl >= HU3D_MODEL_MAX || clusterNo < 0 || clusterNo >= HU3D_CLUSTER_MAX) {
        return;
    }
    Hu3DData[mdl].clusterTime[clusterNo] = time;
}
