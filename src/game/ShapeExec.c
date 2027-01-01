#include "game/ShapeExec.h"
#include "game/EnvelopeExec.h"

static void SetShapeMain(HSFOBJECT *arg0) {
    HSFBUFFER *temp_r28;
    HSFBUFFER *temp_r30;
    float var_f30;
    float var_f31;
    s32 temp_r27;
    s32 var_r29;
    s32 var_r26;
    s32 i;

    if (arg0->mesh.shape == NULL || arg0->mesh.shapeNum == 0) {
        return;
    }
    if (arg0->mesh.shapeType == 2) {
        var_f30 = 0.0f;
        for (i = 0; i < (s32)arg0->mesh.shapeNum && i < 33; i++) {
            var_f30 += arg0->mesh.mesh.morphWeight[i];
        }
        temp_r30 = *arg0->mesh.shape;
        if (temp_r30 == NULL || temp_r30->data == NULL) {
            return;
        }
        for (i = 0; i < temp_r30->count; i++) {
            Vertextop[i].x = ((Vec*) temp_r30->data)[i].x;
            Vertextop[i].y = ((Vec*) temp_r30->data)[i].y;
            Vertextop[i].z = ((Vec*) temp_r30->data)[i].z;
        }
        for (i = 0; i < (s32)arg0->mesh.shapeNum && i < 33; i++) {
            temp_r30 = arg0->mesh.shape[i];
            if (temp_r30 == NULL || temp_r30->data == NULL) {
                continue;
            }
            var_f31 = arg0->mesh.mesh.morphWeight[i];
            if (var_f31 < 0.0f) {
                var_f31 = 0.0f;
            } else if (var_f30 > 1.0f) {
                var_f31 /= var_f30;
            }
            for (var_r29 = 0; var_r29 < temp_r30->count; var_r29++) {
                Vertextop[var_r29].x += var_f31 * (((Vec*) temp_r30->data)[var_r29].x - Vertextop[var_r29].x);
                Vertextop[var_r29].y += var_f31 * (((Vec*) temp_r30->data)[var_r29].y - Vertextop[var_r29].y);
                Vertextop[var_r29].z += var_f31 * (((Vec*) temp_r30->data)[var_r29].z - Vertextop[var_r29].z);
            }
        }
    } else {
        temp_r27 = (s32)arg0->mesh.mesh.baseMorph;
        if (temp_r27 < 0) {
            temp_r27 = 0;
        } else if (temp_r27 >= (s32)arg0->mesh.shapeNum) {
            temp_r27 = (s32)arg0->mesh.shapeNum - 1;
        }
        var_r26 = temp_r27 + 1;
        if (var_r26 >= (s32)arg0->mesh.shapeNum) {
            var_r26 = temp_r27;
        }
        var_f31 = arg0->mesh.mesh.baseMorph - temp_r27;
        temp_r30 = arg0->mesh.shape[temp_r27];
        temp_r28 = arg0->mesh.shape[var_r26];
        if (temp_r30 == NULL || temp_r28 == NULL || temp_r30->data == NULL || temp_r28->data == NULL) {
            return;
        }
        for (i = 0; i < temp_r30->count; i++) {
            Vertextop[i].x = ((Vec*) temp_r30->data)[i].x + var_f31 * (((Vec*) temp_r28->data)[i].x - ((Vec*) temp_r30->data)[i].x);
            Vertextop[i].y = ((Vec*) temp_r30->data)[i].y + var_f31 * (((Vec*) temp_r28->data)[i].y - ((Vec*) temp_r30->data)[i].y);
            Vertextop[i].z = ((Vec*) temp_r30->data)[i].z + var_f31 * (((Vec*) temp_r28->data)[i].z - ((Vec*) temp_r30->data)[i].z);
        }
    }
}

void ShapeProc(HSFDATA *arg0) {
    HSFOBJECT *var_r31;
    s32 i;

    if (arg0 == NULL || arg0->object == NULL) {
        return;
    }
    var_r31 = arg0->object;
    for (i = 0; i < arg0->objectNum; i++, var_r31++) {
        if (var_r31->type == 2 && var_r31->mesh.shapeNum != 0 && var_r31->mesh.vertex != NULL && var_r31->mesh.vertex->data != NULL) {
            Vertextop = var_r31->mesh.vertex->data;
            SetShapeMain(var_r31);
            DCStoreRange(Vertextop, var_r31->mesh.vertex->count * sizeof(Vec));
            var_r31->mesh.writeNum++;
        }
    }
}
