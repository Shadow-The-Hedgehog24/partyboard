/* Bowser games thread (2026-12-08): MP7 engine functions the Bowser games (m763 m767 m768) call that MP4
 * and the rest of the library lack. A new file so no shared file changes (linked into every MP7 REL). */
#include "mp7/mp7compat.h"
#include "game/hsfman.h"

/* MP7 Hu3DMotionClusterTimeSet(model, cluster, time): MP4 keeps the same per-cluster time array */
void Hu3DMotionClusterTimeSet(s16 mdlId, s16 clusterNo, float time)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || clusterNo < 0 || clusterNo >= HU3D_CLUSTER_MAX) {
        return;
    }
    Hu3DData[mdlId].clusterTime[clusterNo] = time;
}
