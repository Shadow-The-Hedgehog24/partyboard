/* MP3 port: Tick Tock Hop system.c (MP3 ovl_39 system.c). Function groups, colliders and maths
 * are MP3's code unchanged; sprites, animated models and billboards are MP3's bookkeeping on
 * MP4 sprites, models and particles. */
#include "m357.h"

#define FUNC_GRP_MAX 5
#define SPRITES_MAX 8
#define ANIMMDL_MAX 8
#define BILLS_MAX 2
#define COLLIDERS_MAX 2

#undef VECMagXZ
#define VECMagXZ(a) sqrtf(((a)->x * (a)->x) + ((a)->z * (a)->z))
#define M_ID(m, i, j) ((m)[(i) * 4 + (j)])

#define sindf Mp3Sind
#define cosdf Mp3Cosd
#define atan2df Mp3Atan2d
#define rand16 Mp3Rand16

static void *m257_Alloc(s32 size)
{
    return HuMemDirectMallocNum(HEAP_HEAP, size, HU_MEMNUM_OVL);
}

void m257_SortFuncGroup(FuncGroup *group);
void m257_UpdateColliders(FuncGroupContext *groupCtx, FuncContext *ctx);
f32 m257_CalcSideOfEdge(QuadCollider *collider, ModelTracker *model, Vec *a, Vec *b);
static void m257_KnockEffectReset(void);

BillboardData *m257_billboards;
FuncGroup *m257_funcGroups;
SpriteData *m257_sprites;
AnimModelData *m257_animModels;
QuadCollider *m257_colliders;

u8 m257_quadEdges[][3] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };

void m257_CreateSystem(void) {
    m257_sprites = m257_Alloc(SPRITES_MAX * sizeof(SpriteData));
    memset(m257_sprites, 0, SPRITES_MAX * sizeof(SpriteData));
    m257_animModels = m257_Alloc(ANIMMDL_MAX * sizeof(AnimModelData));
    memset(m257_animModels, 0, ANIMMDL_MAX * sizeof(AnimModelData));
    m257_billboards = m257_Alloc(BILLS_MAX * sizeof(BillboardData));
    memset(m257_billboards, 0, BILLS_MAX * sizeof(BillboardData));
    m257_funcGroups = m257_Alloc(5 * sizeof(FuncGroup));
    memset(m257_funcGroups, 0, 5 * sizeof(FuncGroup));
    m257_KnockEffectReset();
}

FuncGroup *m257_CreateFuncGroup(Mp3Obj *object, s8 groupId, s16 maxModels, s16 maxFuncs) {
    FuncGroup *group;

    if (groupId >= FUNC_GRP_MAX) {
        return NULL;
    }
    group = &m257_funcGroups[groupId];
    if (maxFuncs != 0) {
        group->funcCtx = m257_Alloc(maxFuncs * sizeof(FuncContext));
        memset(group->funcCtx, 0, maxFuncs * sizeof(FuncContext));
        group->order = m257_Alloc((maxFuncs + 1) * sizeof(FuncOrder));
        memset(group->order, 0, (maxFuncs + 1) * sizeof(FuncOrder));
    }
    group->maxFuncs = maxFuncs;
    group->groupCtx = m257_Alloc(sizeof(FuncGroupContext));
    if (maxModels != 0) {
        group->groupCtx->modelIds = m257_Alloc(maxModels * sizeof(s16));
        memset(group->groupCtx->modelIds, 0, maxModels * sizeof(s16));
    }
    group->groupCtx->maxModels = maxModels;
    group->sort = TRUE;
    group->groupCtx->object = object;
    return group;
}

s16 m257_SetFunc(s8 groupId, s32 prio, void *data, void (*func)(FuncGroupContext *, FuncContext *), s8 tag) {
    FuncGroup *group = &m257_funcGroups[groupId];
    FuncContext *ctx = group->funcCtx;
    s16 maxFuncs = group->maxFuncs;
    s16 i;

    for (i = 0; i < maxFuncs; i++, ctx++) {
        if (!ctx->set) {
            ctx->set = TRUE;
            ctx->prio = prio;
            ctx->id = i;
            ctx->tag = tag;
            ctx->state = 0;
            ctx->data = data;
            ctx->func = func;
            break;
        }
    }
    if (i == maxFuncs) {
        OSReport("SetFunc Error %d!\n", groupId);
        return -1;
    }
    group->sort = TRUE;
    return i;
}

void m257_ResetFunc(s8 groupId, FuncContext *ctx) {
    memset(ctx, 0, sizeof(FuncContext));
    m257_funcGroups[groupId].sort = TRUE;
}

void m257_ResetFuncTag(s8 groupId, s8 tag) {
    FuncGroup *group = &m257_funcGroups[groupId];
    FuncContext *ctx;
    s16 i;

    ctx = group->funcCtx;
    for (i = 0; i < group->maxFuncs; i++, ctx++) {
        if (ctx->tag == tag) {
            m257_ResetFunc(groupId, ctx);
        }
    }
}

void m257_ResetFuncGroup(s8 groupId) {
    FuncGroup *group = &m257_funcGroups[groupId];

    memset(group->funcCtx, 0, group->maxFuncs * sizeof(FuncContext));
    group->sort = TRUE;
}

void m257_UpdateFuncGroup(s8 groupId) {
    FuncGroup *group = &m257_funcGroups[groupId];
    FuncContext *ctx;
    s8 orderId;

    if (group->sort) {
        m257_SortFuncGroup(group);
    }
    orderId = 0;
    while (group->order[orderId].next != -1) {
        orderId = group->order[orderId].next;
        ctx = &group->funcCtx[group->order[orderId].id];
        if (ctx->set) {
            ctx->func(group->groupCtx, ctx);
        }
    }
}

/* MP3's sort, quirks included: an entry goes in after the first one with a lower priority
   (unsigned compare), so equal priorities keep their slot order. */
void m257_SortFuncGroup(FuncGroup *group) {
    FuncOrder *order = group->order;
    FuncContext *currCtx = group->funcCtx;
    s16 orderId;
    s16 prevId;
    s16 i, j;

    order[0].next = -1;
    orderId = 1;
    for (i = 0; i < group->maxFuncs; i++, currCtx++) {
        if (!currCtx->set) {
            continue;
        }
        prevId = j = 0;
        while (order[j].next != -1) {
            j = order[j].next;
            if (order[j].prio < (u32)currCtx->prio) {
                prevId = j;
                break;
            }
        }
        order[orderId].id = i;
        order[orderId].prio = currCtx->prio;
        order[orderId].next = order[prevId].next;
        order[orderId].prev = prevId;
        order[prevId].next = orderId;
        if (order[orderId].next != -1) {
            order[order[orderId].next].prev = orderId;
        }
        orderId++;
    }
    group->sort = FALSE;
}

/* ---- sprites ---- */
s16 m257_SetSprite(u16 prio, s32 dataNum, u16 arg3, s32 attr) {
    SpriteData *sprite;
    s16 i;

    sprite = m257_sprites;
    for (i = 0; i < SPRITES_MAX; i++, sprite++) {
        if (sprite->state == SPRITE_STATE_NOTSET) {
            /* prio 0xFFFF = MP3's backmost sprite: behind the 3D scene */
            sprite->groupId = Mp3SprCreate(dataNum, prio == 0xFFFF ? 1000 : prio, prio == 0xFFFF);
            sprite->unk06 = 0xFF;
            Mp3SprBankSet(sprite->groupId, 0);
            Mp3SprPosSet(sprite->groupId, 100, 100);
            if (arg3 == 0) {
                sprite->unk04 = 99;
            } else {
                sprite->unk04 = Mp3SprFrameNum(sprite->groupId);
            }
            sprite->state = SPRITE_STATE_VISIBLE;
            m257_SetSpriteDispOff(i);
            break;
        }
    }
    return i;
}

void m257_SetSpriteDispOn(s16 spriteId, s32 posX, s32 posY) {
    SpriteData *sprite = &m257_sprites[spriteId];

    if (sprite->state != SPRITE_STATE_NOTSET) {
        Mp3SprBankSet(sprite->groupId, 0);
        Mp3SprDispSet(sprite->groupId, TRUE);
        Mp3SprPosSet(sprite->groupId, posX, posY);
        sprite->state = SPRITE_STATE_VISIBLE;
    }
}

void m257_SetSpriteDispOff(s16 spriteId) {
    SpriteData *sprite = &m257_sprites[spriteId];

    if (sprite->state != SPRITE_STATE_NOTSET) {
        Mp3SprDispSet(sprite->groupId, FALSE);
        sprite->state = SPRITE_STATE_INVISIBLE;
    }
}

void m257_UpdateSprites(void) {
    /* MP3 hides a visible sprite after its last animation frame. This game's sprites are all
       still pictures (unk04 = 99), so nothing ever ends. */
}

/* ---- animated models (the spinning stars) ----
   MP3 plays the model's own motion: time += freq every frame, wrapping at the motion length.
   The star motions turn the star once around Y over their length. */
s32 m257_SetAnimModel(s32 dataNum, f32 freq, s32 attr, f32 motLen) {
    AnimModelData *animModel;
    s16 i;

    animModel = m257_animModels;
    for (i = 0; i < ANIMMDL_MAX; i++, animModel++) {
        if (!animModel->set) {
            animModel->modelId = Mp3ModelCreate(dataNum);
            Mp3ModelDispSet(animModel->modelId, FALSE);
            animModel->hidden = TRUE;
            animModel->motTime = 0.0f;
            animModel->motSpeed = 0.0f;
            animModel->motLen = motLen;
            animModel->attr = attr;
            animModel->freq = freq;
            animModel->state = ANIMMDL_STATE_INVISIBLE;
            animModel->set = TRUE;
            break;
        }
    }
    return i;
}

s32 m257_SetAnimModelDispOn(s16 animModelId, f32 posX, f32 posY, f32 posZ, f32 rotX, f32 rotY, f32 rotZ, f32 scale, f32 animStart) {
    AnimModelData *animModel;

    if (animModelId >= ANIMMDL_MAX) {
        return FALSE;
    }
    if (!m257_animModels[animModelId].set) {
        return FALSE;
    }
    animModel = &m257_animModels[animModelId];
    if (animModel->hidden && animModel->state == ANIMMDL_STATE_INVISIBLE) {
        Hu3DModelPosSet(animModel->modelId, posX, posY, posZ);
        Hu3DModelRotSet(animModel->modelId, rotX, rotY, rotZ);
        Hu3DModelScaleSet(animModel->modelId, scale, scale, scale);
        if (animStart == 0.0f) {
            Mp3ModelDispSet(animModel->modelId, TRUE);
            animModel->hidden = FALSE;
            animModel->state = ANIMMDL_STATE_ANIM;
            animModel->animStart = 0.0f;
            animModel->animTimer = 0.0f;
            animModel->motSpeed = animModel->freq;
        } else {
            animModel->state = ANIMMDL_STATE_WAIT;
            animModel->animStart = animStart;
            animModel->animTimer = 0.0f;
        }
        return TRUE;
    }
    return FALSE;
}

void m257_UpdateAnimModels(void) {
    AnimModelData *animModel;
    s16 i;

    animModel = m257_animModels;
    for (i = 0; i < ANIMMDL_MAX; i++, animModel++) {
        if (!animModel->set || animModel->state == ANIMMDL_STATE_INVISIBLE) {
            continue;
        }
        switch (animModel->state) {
            default:
                if (animModel->motLen <= animModel->motTime) {
                    animModel->motTime = 0.0f;
                    if (!(animModel->attr & ANIMMDL_ATTR_DISPON)) {
                        Mp3ModelDispSet(animModel->modelId, FALSE);
                        animModel->hidden = TRUE;
                        animModel->state = ANIMMDL_STATE_INVISIBLE;
                        animModel->motSpeed = 0.0f;
                    }
                }
                break;
            case ANIMMDL_STATE_WAIT:
                if (animModel->animStart <= animModel->animTimer++) {
                    Mp3ModelDispSet(animModel->modelId, TRUE);
                    animModel->hidden = FALSE;
                    animModel->state = ANIMMDL_STATE_ANIM;
                    animModel->motSpeed = animModel->freq;
                }
                break;
        }
        /* the HMF motion step (MP3 does it after the objects; the order does not show here) */
        animModel->motTime += animModel->motSpeed;
        Hu3DData[animModel->modelId].rot.y = 360.0f * animModel->motTime / animModel->motLen;
    }
}

/* ---- billboards (the dust puff under a jumping player) ----
   MP3 builds a 100x100 camera-facing quad, 30 units up along the camera's up, and shows one
   picture of the animation per frame. Here it is an MP4 particle with the frame set by hand. */
s32 m257_SetBill(s32 dataNum, s32 attr) {
    BillboardData *bill;
    s16 i;

    bill = m257_billboards;
    for (i = 0; i < BILLS_MAX; i++, bill++) {
        if (!bill->set) {
            bill->unk08 = Mp3BillCreate(dataNum, 15, 100.0f, 100.0f, FALSE);
            bill->modelId = Mp3BillModel(bill->unk08);
            if (attr & BILL_ATTR_DISPOFF) {
                Mp3ModelDispSet(bill->modelId, FALSE);
            }
            bill->posX = &bill->pos.x;
            bill->posY = &bill->pos.y;
            bill->posZ = &bill->pos.z;
            bill->attr = attr;
            bill->duration = 15;
            bill->timer = 0;
            bill->set = TRUE;
            break;
        }
    }
    if (i == BILLS_MAX) {
        OSReport("SetBill Error! \n");
    }
    return i;
}

void m257_SetBillDispOn(s16 billId, f32 posX, f32 posY, f32 posZ) {
    if (billId < BILLS_MAX) {
        BillboardData *bill = &m257_billboards[billId];

        bill->pos.x = posX;
        bill->pos.y = posY;
        bill->pos.z = posZ;
        Mp3ModelDispSet(bill->modelId, TRUE);
        bill->attr &= ~(BILL_ATTR_DISPOFF | BILL_ATTR_REF);
    }
}

void m257_SetBillDispOnRef(s16 billId, f32 *posX, f32 *posY, f32 *posZ) {
    if (billId < BILLS_MAX) {
        BillboardData *bill = &m257_billboards[billId];

        bill->posX = posX != NULL ? posX : &bill->pos.x;
        bill->posY = posY != NULL ? posY : &bill->pos.y;
        bill->posZ = posZ != NULL ? posZ : &bill->pos.z;
        Mp3ModelDispSet(bill->modelId, TRUE);
        bill->attr &= ~(BILL_ATTR_DISPOFF | BILL_ATTR_REF);
        bill->attr |= BILL_ATTR_REF;
    }
}

BillboardData *m257_GetBill(s16 billId) {
    if (billId >= BILLS_MAX) {
        return NULL;
    }
    return &m257_billboards[billId];
}

HU3DPARTICLEDATA *Mp3BillData(s16 bill);

void m257_UpdateBills(void) {
    BillboardData *bill;
    HU3DPARTICLEDATA *data;
    float sx, cx, sy, cy;
    s16 i;

    bill = m257_billboards;
    for (i = 0; i < BILLS_MAX; i++, bill++) {
        if (!bill->set || (bill->attr & BILL_ATTR_DISPOFF)) {
            continue;
        }
        if (bill->attr & BILL_ATTR_REF) {
            bill->pos.x = *bill->posX;
            bill->pos.y = *bill->posY;
            bill->pos.z = *bill->posZ;
        }
        /* the quad faces the camera (rot = CRot); its centre sits 30 up along the camera's up */
        data = Mp3BillData(bill->unk08);
        sx = sindf(Mp3CRot.x);
        cx = cosdf(Mp3CRot.x);
        sy = sindf(Mp3CRot.y);
        cy = cosdf(Mp3CRot.y);
        data->pos.x = bill->pos.x + 30.0f * sy * sx;
        data->pos.y = bill->pos.y + 30.0f * cx;
        data->pos.z = bill->pos.z + 30.0f * cy * sx;
        if (bill->attr & BILL_ATTR_01) {
            if (bill->attr & BILL_ATTR_ANIM) {
                Mp3BillFrameSet(bill->unk08, bill->timer);
                bill->timer++;
                if (bill->timer >= bill->duration) {
                    if (bill->attr & BILL_ATTR_LOOP) {
                        bill->timer = 0;
                    } else {
                        bill->timer = 0;
                        bill->attr |= BILL_ATTR_DISPOFF;
                        Mp3ModelDispSet(bill->modelId, FALSE);
                    }
                }
            }
        }
    }
}

/* ---- colliders (MP3 code) ---- */
void m257_CreateColliders(FuncGroupContext *groupCtx, FuncContext *ctx) {
    m257_colliders = m257_Alloc(COLLIDERS_MAX * sizeof(QuadCollider));
    memset(m257_colliders, 0, COLLIDERS_MAX * sizeof(QuadCollider));
    ctx->func = m257_UpdateColliders;
}

s32 m257_SetCollider(s16 modelId, Quad *baseQuad, f32 height, s16 maxTrackers, s32 attr) {
    HU3DMODEL *model = &Hu3DData[modelId];
    QuadCollider *collider;
    s16 i;

    collider = m257_colliders;
    for (i = 0; i < COLLIDERS_MAX; i++, collider++) {
        if (!collider->set) {
            collider->posX = &model->pos.x;
            collider->posY = &model->pos.y;
            collider->posZ = &model->pos.z;
            collider->rotX = &model->rot.x;
            collider->rotY = &model->rot.y;
            collider->rotZ = &model->rot.z;
            collider->baseQuad = *baseQuad;
            collider->height = height;
            collider->vertexCount = 4;
            if (maxTrackers != 0) {
                collider->modelTrackers = m257_Alloc(maxTrackers * sizeof(ModelTracker));
                memset(collider->modelTrackers, 0, maxTrackers * sizeof(ModelTracker));
            }
            collider->maxTrackers = maxTrackers;
            collider->trackerCount = 0;
            collider->attr = attr;
            collider->set = TRUE;
            break;
        }
    }
    if (i == COLLIDERS_MAX) {
        return -1;
    }
    return i;
}

ModelTracker *m257_SetModelTracker(s16 colliderId, s16 modelId) {
    ModelTracker *tracker;
    HU3DMODEL *model;

    if (colliderId >= COLLIDERS_MAX) {
        return NULL;
    }
    if (!m257_colliders[colliderId].set) {
        return NULL;
    }
    if (m257_colliders[colliderId].trackerCount >= m257_colliders[colliderId].maxTrackers) {
        return NULL;
    }
    tracker = &m257_colliders[colliderId].modelTrackers[m257_colliders[colliderId].trackerCount];
    model = &Hu3DData[modelId];
    tracker->posX = &model->pos.x;
    tracker->posY = &model->pos.y;
    tracker->posZ = &model->pos.z;
    m257_colliders[colliderId].trackerCount++;
    return tracker;
}

void m257_SetColliderBaseQuad(s16 colliderId, Quad *baseQuad, f32 height) {
    if (colliderId < COLLIDERS_MAX && m257_colliders[colliderId].set) {
        QuadCollider *collider = &m257_colliders[colliderId];

        memcpy(&collider->baseQuad, baseQuad, collider->vertexCount * sizeof(Vec));
        collider->height = height;
    }
}

void m257_UpdateColliders(FuncGroupContext *groupCtx, FuncContext *ctx) {
    QuadCollider *collider;
    Vec currQuad[4];
    f32 side;
    s16 i, j, k;

    collider = m257_colliders;
    for (i = 0; i < COLLIDERS_MAX; i++, collider++) {
        if (!collider->set) {
            continue;
        }
        if (collider->attr & COLLIDER_ATTR_DISABLED) {
            for (j = 0; j < collider->trackerCount; j++) {
                collider->modelTrackers[j].colliding = FALSE;
            }
            continue;
        }
        m257_MakeTransformMtx(*collider->posX, *collider->posY, *collider->posZ, *collider->rotX, *collider->rotY, *collider->rotZ, collider->transMtx);
        m257_ApplyTransformMtx(collider->baseQuad.vertices, 4, collider->transMtx, currQuad);
        for (j = 0; j < collider->trackerCount; j++) {
            ModelTracker *model = &collider->modelTrackers[j];

            if (!(collider->attr & COLLIDER_ATTR_HEIGHT_DISABLED)) {
                if (*model->posY > collider->height) {
                    model->colliding = FALSE;
                    continue;
                }
            }
            side = m257_CalcSideOfEdge(collider, model, &currQuad[m257_quadEdges[0][0]], &currQuad[m257_quadEdges[0][1]]);
            if (side == 0.0f) {
                model->colliding = FALSE;
                continue;
            }
            if (side > 0.0f) {
                model->colliding = TRUE;
                for (k = 1; k < 4; k++) {
                    side = m257_CalcSideOfEdge(collider, model, &currQuad[m257_quadEdges[k][0]], &currQuad[m257_quadEdges[k][1]]);
                    if (side == 0.0f) {
                        model->colliding = TRUE;
                        break;
                    }
                    if (side < 0.0f) {
                        model->colliding = FALSE;
                        break;
                    }
                }
            } else {
                model->colliding = TRUE;
                for (k = 1; k < 4; k++) {
                    side = m257_CalcSideOfEdge(collider, model, &currQuad[m257_quadEdges[k][0]], &currQuad[m257_quadEdges[k][1]]);
                    if (side == 0.0f) {
                        model->colliding = TRUE;
                        break;
                    }
                    if (side > 0.0f) {
                        model->colliding = FALSE;
                        break;
                    }
                }
            }
        }
    }
}

f32 m257_CalcSideOfEdge(QuadCollider *collider, ModelTracker *model, Vec *a, Vec *b) {
    Vec modelPos;
    Vec ma;
    Vec mb;

    modelPos.x = *model->posX;
    modelPos.z = *model->posZ;
    ma.x = a->x - modelPos.x;
    ma.z = a->z - modelPos.z;
    mb.x = b->x - modelPos.x;
    mb.z = b->z - modelPos.z;
    return ma.z * mb.x - ma.x * mb.z;
}

u8 m257_CalcLerp(f32 *out, u8 *timer, f32 start, f32 end, f32 duration) {
    f32 t = *timer / duration;

    *out = start + (end - start) * t;
    if (++(*timer) > duration) {
        *timer = 0;
        *out = end;
        return TRUE;
    }
    return FALSE;
}

f32 m257_CalcQuadraticBezier(f32 t, f32 p0, f32 p1, f32 p2) {
    if (t > 1.0f) {
        t = 1.0f;
    }
    return (1.0f - t) * (1.0f - t) * p0 + 2.0f * (1.0f - t) * t * p1 + t * t * p2;
}

// Fisher-Yates shuffle on [0, n-1].
void m257_MakeRandPermutation(s16 *out, s16 n) {
    s16 temp;
    s16 i;

    for (i = 0; i < n; i++) {
        out[i] = i;
    }
    for (i = n - 1; i >= 0; i--) {
        s16 rand = rand16() % (i + 1);

        temp = out[i];
        out[i] = out[rand];
        out[rand] = temp;
    }
}

void m257_SyncWithModel(Mp3Obj *object) {
    HU3DMODEL *model = &Hu3DData[object->model[0]];

    object->scale.x = model->scale.x;
    object->scale.y = model->scale.y;
    object->scale.z = model->scale.z;
    object->trans.x = model->pos.x;
    object->trans.y = model->pos.y;
    object->trans.z = model->pos.z;
    if (model->rot.x >= 360.0f) {
        model->rot.x -= 360.0f;
    }
    if (model->rot.x < 0.0f) {
        model->rot.x += 360.0f;
    }
    if (model->rot.y >= 360.0f) {
        model->rot.y -= 360.0f;
    }
    if (model->rot.y < 0.0f) {
        model->rot.y += 360.0f;
    }
    if (model->rot.z >= 360.0f) {
        model->rot.z -= 360.0f;
    }
    if (model->rot.z < 0.0f) {
        model->rot.z += 360.0f;
    }
    object->rot.x = model->rot.x;
    object->rot.y = model->rot.y;
    object->rot.z = model->rot.z;
}

void m257_CalcPitchAndYaw(Vec from, Vec to, f32 *out) {
    Vec direction;
    f32 fullRot = 360.0f;
    f32 pitch;
    f32 yaw;

    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    pitch = atan2df(direction.y, VECMagXZ(&direction));
    if (pitch < 0.0f) {
        pitch += fullRot;
    } else if (pitch >= fullRot) {
        pitch -= fullRot;
    }
    *(out++) = pitch;
    yaw = atan2df(direction.x, direction.z);
    if (yaw < 0.0f) {
        yaw += fullRot;
    } else if (yaw >= fullRot) {
        yaw -= fullRot;
    }
    *(out++) = yaw;
}

void m257_MinimizeAngleDiff(f32 *a, f32 *b) {
    f32 diff;

    while (*b < 0.0f) {
        *b += 360.0f;
    }
    while (*b >= 360.0f) {
        *b -= 360.0f;
    }
    while (*a < 0.0f) {
        *a += 360.0f;
    }
    while (*a >= 360.0f) {
        *a -= 360.0f;
    }
    diff = ABS(*b - *a);
    if (diff > 180.0f) {
        if (*a < *b) {
            *b -= 360.0f;
        } else {
            *a -= 360.0f;
        }
    }
}

void m257_MakeIdentityMtx(f32 *out) {
    s16 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            M_ID(out, i, j) = 0.0f;
        }
        M_ID(out, i, i) = 1.0f;
    }
}

void m257_MakeTranslationMtx(f32 *out, f32 x, f32 y, f32 z) {
    m257_MakeIdentityMtx(out);
    M_ID(out, 3, 0) = x;
    M_ID(out, 3, 1) = y;
    M_ID(out, 3, 2) = z;
}

void m257_MakeRotXMtx(f32 *out, f32 angle) {
    m257_MakeIdentityMtx(out);
    M_ID(out, 1, 1) = cosdf(angle);
    M_ID(out, 1, 2) = sindf(angle);
    M_ID(out, 2, 1) = -sindf(angle);
    M_ID(out, 2, 2) = cosdf(angle);
}

void m257_MakeRotYMtx(f32 *out, f32 angle) {
    m257_MakeIdentityMtx(out);
    M_ID(out, 0, 0) = cosdf(angle);
    M_ID(out, 0, 2) = -sindf(angle);
    M_ID(out, 2, 0) = sindf(angle);
    M_ID(out, 2, 2) = cosdf(angle);
}

void m257_MultiplyMtx(f32 *a, f32 *b, f32 *out) {
    s16 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            M_ID(out, i, j) = M_ID(a, i, 0) * M_ID(b, 0, j) + M_ID(a, i, 1) * M_ID(b, 1, j) + M_ID(a, i, 2) * M_ID(b, 2, j) + M_ID(a, i, 3) * M_ID(b, 3, j);
        }
    }
}

void m257_MakeTransformMtx(f32 transX, f32 transY, f32 transZ, f32 rotX, f32 rotY, f32 rotZ, f32 *out) {
    f32 translationMtx[16];
    f32 rotXMtx[16];
    f32 rotYMtx[16];
    f32 rotMtx[16];

    m257_MakeTranslationMtx(translationMtx, transX, transY, transZ);
    m257_MakeRotXMtx(rotXMtx, rotX);
    m257_MakeRotYMtx(rotYMtx, rotY);
    m257_MultiplyMtx(rotXMtx, rotYMtx, rotMtx);
    m257_MultiplyMtx(rotMtx, translationMtx, out);
}

void m257_ApplyTransformMtx(Vec *in, s16 n, f32 *mtx, Vec *out) {
    s16 i;

    for (i = 0; i < n; i++) {
        out[i].x = (M_ID(mtx, 3, 0) + in[i].x) * M_ID(mtx, 0, 0) + (M_ID(mtx, 3, 1) + in[i].y) * M_ID(mtx, 1, 0) + (M_ID(mtx, 3, 2) + in[i].z) * M_ID(mtx, 2, 0);
        out[i].y = (M_ID(mtx, 3, 0) + in[i].x) * M_ID(mtx, 0, 1) + (M_ID(mtx, 3, 1) + in[i].y) * M_ID(mtx, 1, 1) + (M_ID(mtx, 3, 2) + in[i].z) * M_ID(mtx, 2, 1);
        out[i].z = (M_ID(mtx, 3, 0) + in[i].x) * M_ID(mtx, 0, 2) + (M_ID(mtx, 3, 1) + in[i].y) * M_ID(mtx, 1, 2) + (M_ID(mtx, 3, 2) + in[i].z) * M_ID(mtx, 2, 2);
    }
}

/* ---- the knock-out star burst: MP3 model "Hipdrop00" (dir 0 file 8) ----
   Five 25x25 billboards with the "hosi" star picture, colour 0xFEE004. Its motion (40 frames,
   read from the model's MTN1 chunks): each star flies in a straight line from the model's origin
   to its point below in 19 frames; scale 3.0 -> 2.5289 at frame 16 -> 1.0 at frame 19 (cubic
   keys, slope -0.1053 at 16; the third star uses a straight 3.0 -> 1.0); the material colour
   keeps alpha 255 to frame 20, then fades to 0 by frame 39. */
#define KNOCK_EFF_MAX 2
#define KNOCK_STARS 5
static const Vec m257_knockStarEnd[KNOCK_STARS] = {
    { 0.0f, 137.5f, -200.0f },
    { 200.0f, 137.5f, 0.0f },
    { 100.0f, 137.5f, 200.0f },
    { -100.0f, 137.5f, 200.0f },
    { -200.0f, 137.5f, 0.0f },
};
typedef struct {
    s16 mdlId;
    s16 on;
    f32 time;
    Vec pos;
} KnockEff;
static KnockEff m257_knockEff[KNOCK_EFF_MAX];
static s16 m257_knockEffNum;

static void m257_KnockEffectReset(void) {
    m257_knockEffNum = 0;
    memset(m257_knockEff, 0, sizeof(m257_knockEff));
}

s16 m257_KnockEffectCreate(void) {
    KnockEff *eff;
    HU3DPARTICLE *particle;
    HU3DPARTICLEDATA *data;
    s16 i;

    if (m257_knockEffNum >= KNOCK_EFF_MAX) {
        return -1;
    }
    eff = &m257_knockEff[m257_knockEffNum];
    eff->mdlId = Hu3DParticleCreate(HuSprAnimReadFile(M357_SPR_KNOCK_STAR), KNOCK_STARS);
    Hu3DParticleBlendModeSet(eff->mdlId, 0);
    particle = Hu3DData[eff->mdlId].hookData;
    for (i = 0, data = particle->data; i < KNOCK_STARS; i++, data++) {
        data->scale = 0.0f;
        data->zRot = 0.0f;
        data->color.r = 0xFE;
        data->color.g = 0xE0;
        data->color.b = 0x04;
        data->color.a = 0xFF;
        data->cameraBit = -1;
    }
    Hu3DModelAttrSet(eff->mdlId, HU3D_ATTR_DISPOFF);
    eff->on = FALSE;
    return m257_knockEffNum++;
}

void m257_KnockEffectStart(s16 effId, f32 x, f32 y, f32 z) {
    KnockEff *eff;

    if (effId < 0 || effId >= m257_knockEffNum) {
        return;
    }
    eff = &m257_knockEff[effId];
    eff->pos.x = x;
    eff->pos.y = y;
    eff->pos.z = z;
    eff->time = 0.0f;
    eff->on = TRUE;
    Hu3DModelAttrReset(eff->mdlId, HU3D_ATTR_DISPOFF);
}

/* Hermite key (MP3/HSF cubic): value, in- and out-slope per frame */
static f32 m257_Hermite(f32 t, f32 t0, f32 v0, f32 s0, f32 t1, f32 v1, f32 s1) {
    f32 d = t1 - t0;
    f32 u = (t - t0) / d;
    f32 u2 = u * u;
    f32 u3 = u2 * u;

    return v0 * (2 * u3 - 3 * u2 + 1) + v1 * (-2 * u3 + 3 * u2) + s0 * d * (u3 - 2 * u2 + u) + s1 * d * (u3 - u2);
}

void m257_UpdateKnockEffects(void) {
    KnockEff *eff;
    HU3DPARTICLE *particle;
    HU3DPARTICLEDATA *data;
    f32 t, k, scale, alpha;
    s16 i, j;

    for (i = 0, eff = m257_knockEff; i < m257_knockEffNum; i++, eff++) {
        if (!eff->on) {
            continue;
        }
        t = eff->time;
        k = t < 19.0f ? t / 19.0f : 1.0f;
        if (t < 16.0f) {
            scale = m257_Hermite(t, 0.0f, 3.0f, 0.0f, 16.0f, 2.5289f, -0.1053f);
        } else if (t < 19.0f) {
            scale = m257_Hermite(t, 16.0f, 2.5289f, -0.1053f, 19.0f, 1.0f, 0.0f);
        } else {
            scale = 1.0f;
        }
        alpha = t <= 20.0f ? 1.0f : (t >= 39.0f ? 0.0f : 1.0f - (t - 20.0f) / 19.0f);
        particle = Hu3DData[eff->mdlId].hookData;
        for (j = 0, data = particle->data; j < KNOCK_STARS; j++, data++) {
            data->pos.x = eff->pos.x + m257_knockStarEnd[j].x * k;
            data->pos.y = eff->pos.y + m257_knockStarEnd[j].y * k;
            data->pos.z = eff->pos.z + m257_knockStarEnd[j].z * k;
            data->scale = 25.0f * (j == 2 ? (t < 19.0f ? 3.0f - 2.0f * t / 19.0f : 1.0f) : scale);
            data->color.a = alpha * 255.0f;
        }
        eff->time += 1.0f;
        if (eff->time > 40.0f) {
            eff->on = FALSE;
            Hu3DModelAttrSet(eff->mdlId, HU3D_ATTR_DISPOFF);
        }
    }
}
