#include "game/ClusterExec.h"
#include "game/EnvelopeExec.h"
#include "game/hu3d.h"

#include "game/sprite.h"

float GetClusterCurve(HSFTRACK *arg0, float arg1)
{
    float *var_r30;

    switch (arg0->curveType) {
        case 1:
            return GetLinear(arg0->numKeyframes, arg0->data, arg1);
        case 2:
            return GetBezier(arg0->numKeyframes, arg0, arg1);
        case 4:
            var_r30 = &arg0->value;
            return *var_r30;
    }
    return 0.0f;
}

float GetClusterWeightCurve(HSFTRACK *arg0, float arg1)
{
    float *var_r30;

    switch (arg0->curveType) {
        case 1:
            return GetLinear(arg0->numKeyframes, arg0->data, arg1);
        case 2:
            return GetBezier(arg0->numKeyframes, arg0, arg1);
        case 4:
            var_r30 = &arg0->value;
            return *var_r30;
    }
    return 0.0f;
}

void SetClusterMain(HSFCLUSTER *arg0)
{
    float var_f30;
    float var_f31;
    s32 temp_r24;
    s32 temp_r29;
    u16 *var_r28;
    s32 var_r23;
    s32 i;
    s32 j;
    HSFBUFFER *temp_r25;
    HSFPART *temp_r27;
    HSFBUFFER *temp_r30;

    temp_r27 = arg0->part;
    if (temp_r27 == NULL || arg0->vertex == NULL) {
        return;
    }
    if (arg0->vertexNum != 0) {
        if (arg0->type == 2) {
            var_r28 = temp_r27->vertex;
            temp_r30 = *arg0->vertex;
            if (temp_r30 == NULL || var_r28 == NULL) {
                return;
            }
            var_f30 = 0.0f;
            for (i = 0; i < (s32)arg0->vertexNum && i < 32; i++) {
                var_f30 += arg0->weight[i];
            }
            for (i = 0; i < (s32)temp_r27->num; i++, var_r28++) {
                temp_r29 = *var_r28;
                Vertextop[temp_r29].x = ((Vec *)temp_r30->data)[i].x;
                Vertextop[temp_r29].y = ((Vec *)temp_r30->data)[i].y;
                Vertextop[temp_r29].z = ((Vec *)temp_r30->data)[i].z;
            }
            for (i = 1; i < (s32)arg0->vertexNum && i < 32; i++) {
                temp_r30 = arg0->vertex[i];
                if (temp_r30 == NULL) {
                    continue;
                }
                var_r28 = temp_r27->vertex;
                var_f31 = arg0->weight[i];
                if (var_f31 < 0.0f) {
                    var_f31 = 0.0f;
                }
                else if (var_f30 > 1.0f) {
                    var_f31 /= var_f30;
                }
                for (j = 0; j < (s32)temp_r27->num; j++, var_r28++) {
                    temp_r29 = *var_r28;
                    Vertextop[temp_r29].x += var_f31 * (((Vec *)temp_r30->data)[j].x - Vertextop[temp_r29].x);
                    Vertextop[temp_r29].y += var_f31 * (((Vec *)temp_r30->data)[j].y - Vertextop[temp_r29].y);
                    Vertextop[temp_r29].z += var_f31 * (((Vec *)temp_r30->data)[j].z - Vertextop[temp_r29].z);
                }
            }
            return;
        }
        temp_r24 = (s32)arg0->index;
        if (temp_r24 < 0) {
            temp_r24 = 0;
        } else if (temp_r24 >= (s32)arg0->vertexNum) {
            temp_r24 = (s32)arg0->vertexNum - 1;
        }
        var_r23 = temp_r24 + 1;
        if (var_r23 >= (s32)arg0->vertexNum) {
            var_r23 = temp_r24;
        }
        var_f31 = arg0->index - temp_r24;
        temp_r30 = arg0->vertex[temp_r24];
        temp_r25 = arg0->vertex[var_r23];
        var_r28 = temp_r27->vertex;
        if (temp_r30 == NULL || temp_r25 == NULL || var_r28 == NULL) {
            return;
        }
        for (i = 0; i < (s32)temp_r27->num; i++, var_r28++) {
            temp_r29 = *var_r28;
            Vertextop[temp_r29].x = ((Vec *)temp_r30->data)[i].x + var_f31 * (((Vec *)temp_r25->data)[i].x - ((Vec *)temp_r30->data)[i].x);
            Vertextop[temp_r29].y = ((Vec *)temp_r30->data)[i].y + var_f31 * (((Vec *)temp_r25->data)[i].y - ((Vec *)temp_r30->data)[i].y);
            Vertextop[temp_r29].z = ((Vec *)temp_r30->data)[i].z + var_f31 * (((Vec *)temp_r25->data)[i].z - ((Vec *)temp_r30->data)[i].z);
        }
    }
}

void ClusterProc(HU3DMODEL *arg0)
{
    s32 temp_r24;
    s32 i;
    s32 j;
    s32 k;
    HSFDATA *temp_r27;
    HSFDATA *temp_r23;
    HU3DMOTION *temp_r22;
    HSFCLUSTER *var_r29;
    HSFOBJECT *temp_r31;

    if (arg0 == NULL || arg0->hsf == NULL) {
        return;
    }
    for (i = 0; i < 4; i++) {
        temp_r24 = arg0->motIdCluster[i];
        if (temp_r24 >= 0 && temp_r24 < HU3D_MOTION_MAX) {
            temp_r22 = &Hu3DMotion[temp_r24];
            temp_r27 = temp_r22->hsf;
            temp_r23 = arg0->hsf;
            if (temp_r27 == NULL || temp_r27->cluster == NULL || temp_r23->object == NULL) {
                continue;
            }
            var_r29 = temp_r27->cluster;
            for (j = 0; j < temp_r27->clusterNum; j++, var_r29++) {
                if (var_r29->target >= 0 && var_r29->target < temp_r23->objectNum) {
                    temp_r31 = temp_r23->object;
                    temp_r31 += var_r29->target;
                    if (temp_r31->mesh.vertex == NULL || temp_r31->mesh.vertex->data == NULL) {
                        continue;
                    }
                    Vertextop = temp_r31->mesh.vertex->data;
                    if (temp_r31->mesh.cenvNum && temp_r31->mesh.vtxtop != NULL) {
                        for (k = 0; k < temp_r31->mesh.vertex->count; k++) {
                            Vertextop[k].x = ((Vec *)temp_r31->mesh.vtxtop)[k].x;
                            Vertextop[k].y = ((Vec *)temp_r31->mesh.vtxtop)[k].y;
                            Vertextop[k].z = ((Vec *)temp_r31->mesh.vtxtop)[k].z;
                        }
                    }
                    SetClusterMain(var_r29);
                    DCStoreRangeNoSync(Vertextop, temp_r31->mesh.vertex->count * sizeof(Vec));
                    temp_r31->mesh.writeNum++;
                }
            }
        }
    }
}

void ClusterMotionExec(HU3DMODEL *arg0)
{
    float temp_f31;
    s32 i;
    s32 j;
    s16 var_r20;
    HSFCLUSTER *temp_r26;
    HSFDATA *temp_r28;
    HSFMOTION *temp_r27;
    HSFTRACK *var_r31;
    HSFTRACK *var_r30;
    HU3DMOTION *var_r23;

    if (arg0 == NULL) {
        return;
    }
    for (i = 0; i < 4; i++) {
        var_r20 = arg0->motIdCluster[i];
        if (var_r20 >= 0 && var_r20 < HU3D_MOTION_MAX) {
            var_r23 = &Hu3DMotion[var_r20];
            temp_r28 = var_r23->hsf;
            if (temp_r28 == NULL || temp_r28->motion == NULL || temp_r28->cluster == NULL) {
                continue;
            }
            temp_r27 = temp_r28->motion;
            var_r31 = temp_r27->track;
            temp_f31 = arg0->clusterTime[i];
            for (j = 0; j < temp_r27->numTracks; j++, var_r31++) {
                switch (var_r31->type) {
                    case 5:
                        if (var_r31->cluster >= 0 && var_r31->cluster < temp_r28->clusterNum) {
                            temp_r26 = &temp_r28->cluster[var_r31->cluster];
                            temp_r26->index = GetClusterCurve(var_r31, temp_f31);
                        }
                        break;
                    case 6:
                        var_r30 = var_r31;
                        if (var_r30->cluster >= 0 && var_r30->cluster < temp_r28->clusterNum
                            && var_r30->clusterWeight >= 0 && var_r30->clusterWeight < 32) {
                            temp_r26 = &temp_r28->cluster[var_r30->cluster];
                            temp_r26->weight[var_r30->clusterWeight] = GetClusterCurve(var_r30, temp_f31);
                        }
                        break;
                }
            }
        }
    }
}
