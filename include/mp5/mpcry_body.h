/* Mario Party 5 / 6 tears (CharModelCryCreate / CharEffectCryCreate, MP5 and MP6 decomp src/game/charman.c). Included
 * once by src/REL/mp5/lib/mp5char.c and once by src/REL/mp6/lib/mp6char.c: both games have the same effect.
 * The including file defines first:
 *   MPCRY_ANIM_READ()   reads the tear picture (file 9 of the game's effect archive) into HEAP_MODEL, NULL when missing
 *
 * Added for MP4: one particle model serves every camera (MP4's particles carry a camera mask each; MP5 makes one model
 * per camera), nothing happens when the picture or a head joint is missing, and the model is made again when the game
 * has killed all models in between. The model and picture go away with the game like every other model. */

#define MPCRY_MAX 100

static HU3DMODELID mpCryModel = HU3D_MODELID_NONE;
static HU3DPARTICLE *mpCryParticle;
static u8 mpCryMissingF;

/* once a frame: MP5's EffectParticleHook with the tears' numbers */
static void MpCryHook(HU3DMODEL *modelP, HU3DPARTICLE *particleP, Mtx mtx)
{
    HU3DPARTICLEDATA *dataP = particleP->data;
    s32 i;
    s32 color;

    for (i = 0; i < particleP->maxCnt; i++, dataP++) {
        if (dataP->scale == 0.0f) {
            continue;
        }
        dataP->vel.x *= 0.85f;
        dataP->vel.y *= 0.85f;
        dataP->vel.z *= 0.85f;
        VECAdd(&dataP->vel, &dataP->pos, &dataP->pos);
        dataP->vel.y -= 0.5f;
        color = dataP->color.r + 0.02f * (255 - 128); /* light blue to white */
        dataP->color.r = (color > 255) ? 255 : color;
        color = dataP->color.a - 16;
        if (color < 1) {
            dataP->color.a = 0;
            dataP->scale = 0.0f;
        } else {
            dataP->color.a = color;
            dataP->scale = dataP->scaleBase;
            dataP->scaleBase -= 0.1f;
            if (dataP->scaleBase <= 0.01f) {
                dataP->scale = 0.0f;
            }
        }
        dataP->time++;
    }
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3DPARTICLEDATA));
}

static HU3DPARTICLE *MpCryParticleGet(void)
{
    HU3DMODEL *modelP;
    ANIMDATA *anim;

    if (mpCryModel != HU3D_MODELID_NONE) {
        modelP = &Hu3DData[mpCryModel];
        if (modelP->hsf != NULL && (modelP->attr & HU3D_ATTR_HOOKFUNC) && (modelP->attr & HU3D_ATTR_PARTICLE_KILL)
            && modelP->hookData == mpCryParticle && mpCryParticle->hook == MpCryHook) {
            return mpCryParticle;
        }
        mpCryModel = HU3D_MODELID_NONE; /* killed with the scene */
    }
    if (mpCryMissingF) {
        return NULL;
    }
    anim = MPCRY_ANIM_READ();
    if (anim != NULL) {
        anim = HuSprAnimRead(anim);
    }
    if (anim != NULL) {
        mpCryModel = Hu3DParticleCreate(anim, MPCRY_MAX);
    }
    if (mpCryModel == HU3D_MODELID_NONE) {
        OSReport("mpcry: no tears\n");
        mpCryMissingF = TRUE; /* do not ask the disc again on every tear */
        return NULL;
    }
    Hu3DParticleBlendModeSet(mpCryModel, HU3D_PARTICLE_BLEND_ADDCOL);
    Hu3DParticleHookSet(mpCryModel, MpCryHook);
    mpCryParticle = Hu3DData[mpCryModel].hookData;
    mpCryParticle->emitCnt = 0;
    mpCryParticle->count = 1; /* as MP4's own character effects (chrman.c EffectInit) */
    return mpCryParticle;
}

/* one tear at pos, thrown along offset (within 45 degrees); offset is a direction */
static void MpCryEffectCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale)
{
    HU3DPARTICLE *particleP = MpCryParticleGet();
    HU3DPARTICLEDATA *dataP;
    HuVecF dir;
    Mtx rotMtx;
    s32 i, no;

    if (particleP == NULL) {
        return;
    }
    no = particleP->emitCnt;
    for (i = 0; i < particleP->maxCnt; i++) {
        if (no >= particleP->maxCnt) {
            no = 0;
        }
        if (particleP->data[no].scale == 0.0f) {
            break;
        }
        no++;
    }
    if (i >= particleP->maxCnt) {
        return;
    }
    dir = *offset;
    if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f) {
        dir.y = 1.0f;
    }
    VECNormalize(&dir, &dir);
    mtxRot(rotMtx, (s32)frandmod(90) - 45, (s32)frandmod(90) - 45, 0.0f);
    MTXMultVec(rotMtx, &dir, &dir);
    dataP = &particleP->data[no];
    dataP->cameraBit = cameraBit;
    dataP->vel.x = 15.0f * dir.x;
    dataP->vel.y = 15.0f * dir.y;
    dataP->vel.z = 15.0f * dir.z;
    dataP->pos.x = pos->x + scale * ((s32)frandmod(30) - 15);
    dataP->pos.y = pos->y + scale * ((s32)frandmod(20) - 10);
    dataP->pos.z = pos->z + scale * ((s32)frandmod(30) - 15);
    dataP->color.r = 128;
    dataP->color.g = dataP->color.b = dataP->color.a = 255;
    dataP->scaleBase = scale * 8.0f;
    dataP->scale = dataP->scaleBase;
    dataP->zRot = 0.0f;
    dataP->time = 0;
    dataP->parManId = HU3D_PARMANID_NONE;
    particleP->emitCnt = no;
}

/* the head joint of a character model: its own name first, then the names the other bodies use (guests); NULL none */
static char *MpCryHeadName(HSFDATA *hsf, char *ownName)
{
    static char *headName[5] = { "root_head", "ske_head", "eff_head", "root_hair1", "hair1" };
    char *name;
    s32 i, j;

    for (i = -1; i < 5; i++) {
        name = (i < 0) ? ownName : headName[i];
        if (name == NULL) {
            continue;
        }
        for (j = 0; j < hsf->objectNum; j++) {
            if (strcmp(hsf->object[j].name, name) == 0) {
                return name;
            }
        }
    }
    return NULL;
}

/* one tear from a character's head, thrown backwards */
static void MpCryModelCreate(HU3DMODELID modelId, char *ownName, float yOfs, float ofsY)
{
    HU3DMODEL *modelP;
    HuVecF pos;
    HuVecF offset;
    char *name;

    if (modelId == HU3D_MODELID_NONE) {
        return;
    }
    modelP = &Hu3DData[modelId];
    if (modelP->hsf == NULL || (modelP->attr & HU3D_ATTR_HOOKFUNC)) {
        return;
    }
    name = MpCryHeadName(modelP->hsf, ownName);
    if (name != NULL) {
        Hu3DModelObjPosGet(modelId, name, &pos);
    } else {
        pos = modelP->pos;
        pos.y += 100.0f * modelP->scale.y; /* about head height */
    }
    pos.y += yOfs;
    offset.x = HuSin(modelP->rot.y + 180.0f);
    offset.y = ofsY;
    offset.z = HuCos(modelP->rot.y + 180.0f);
    MpCryEffectCreate(modelP->cameraBit, &pos, &offset, modelP->scale.x);
}
