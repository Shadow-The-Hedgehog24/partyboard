/* Deluxe Cruise (MP7 8-player games in MP4): main.dol functions of Mario Party 7 that the
 * 8-player games call and neither MP4 nor the shared MP7 library (src/REL/mp7/lib) has.
 * Same file in every 8-player game folder; names carry a Dc8 prefix (renamed by the
 * recompiler config) so they never clash with later library additions.
 * Semantics follow MP7's main.dol (GP7E01), read from its disassembly. */
#include "mp7/mp7compat.h"
#include "game/hsfman.h"
#include "game/hu3d.h"
#include "game/hsfload.h"
#include "string.h"

SHARED_SYM extern HU3DLIGHT Hu3DLocalLight[0x20];

/* MP7 0x8002A478: copies a local light's position, aim and colour, returns its type. */
s16 Dc8LLightParamGet(s16 lightNo, Vec *pos, Vec *dir, GXColor *color)
{
    HU3DLIGHT *light;

    if (lightNo < 0 || lightNo >= 0x20) {
        return -1;
    }
    light = &Hu3DLocalLight[lightNo];
    if (pos != NULL) {
        *pos = light->pos;
    }
    if (dir != NULL) {
        *dir = light->dir;
    }
    if (color != NULL) {
        *color = light->color;
    }
    return light->type;
}

/* MP7 0x800274B0: copies the model's matrix. */
void Dc8ModelMtxGet(s16 mdlId, Mtx mtx)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || mtx == NULL) {
        return;
    }
    MTXCopy(Hu3DData[mdlId].mtx, mtx);
}

/* MP7 0x8002FC44: ORs attribute bits into a motion. */
void Dc8MotionAttrSet(s16 motId, u16 attr)
{
    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    Hu3DMotion[motId].attr |= attr;
}

/* MP7 0x80027CB8: the opposite of Hu3DModelShadowMapObjSet (clears const attr bit 3). */
void Dc8ShadowMapObjReset(s16 mdlId, char *objName)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    const char *made;
    char name[0x100];
    s16 i;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || objName == NULL) {
        return;
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return;
    }
    made = MakeObjectName(objName);
    if (made == NULL) {
        return;
    }
    strncpy(name, made, sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->constData != NULL && obj->name != NULL && strcmp(name, obj->name) == 0) {
            ((HSFCONSTDATA *)obj->constData)->attr &= ~8;
            break;
        }
    }
}

/* MP7 0x80024FDC: draws one object of a model with the given matrix (scale 1). MP4 only has
 * the by-name version; object names are unique inside a model. */
void Dc8ModelObjPtrDraw(s16 mdlId, HSFOBJECT *obj, Mtx mtx)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || obj == NULL || obj->name == NULL) {
        return;
    }
    Hu3DModelObjDraw(mdlId, obj->name, mtx);
}
