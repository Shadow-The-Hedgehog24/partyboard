/* MP3 port: Silly Screws system.c (MP3 ovl_37 system.c). Function groups and maths are MP3's code
 * unchanged; the sprite is MP3's bookkeeping on an MP4 sprite (library). Animated models: none in this game. */
#include "m355.h"

#define FUNC_GRP_MAX 6
#define FUNC_PRIO_MAX 10
#define SPRITES_MAX 1

typedef struct {
    /* 0x00 */ FuncContext *funcCtx;
    /* 0x04 */ s8 maxFuncs;
    /* 0x05 */ u8 sort;
    /* 0x06 */ s8 order[FUNC_PRIO_MAX];
} FuncGroup; // Size 0x10

#define SPRITE_STATE_NOTSET 0
#define SPRITE_STATE_INVISIBLE 1
#define SPRITE_STATE_VISIBLE 2

typedef struct {
    /* 0x00 */ s8 state;
    /* 0x02 */ s16 groupId; /* MP4 sprite group */
    /* 0x04 */ u16 unk04;
} SpriteData;

static SpriteData *m255_sprites;

void m255_InitFuncGroup(FuncGroup *group, s16 maxFuncs);
void m255_SortFuncGroup(FuncGroup *group);

static FuncGroup *m255_funcGroups;

void m255_CreateSystem(void) {
    s8 maxFuncs[FUNC_GRP_MAX] = { 6, 4, 3, 3, 8, 8 };
    s16 i;

    m255_sprites = HuMemAllocTag(SPRITES_MAX * sizeof(SpriteData), 31000);
    memset(m255_sprites, 0, SPRITES_MAX * sizeof(SpriteData));
    m255_funcGroups = HuMemAllocTag(FUNC_GRP_MAX * sizeof(FuncGroup), 31000);
    for (i = 0; i < FUNC_GRP_MAX; i++) {
        m255_InitFuncGroup(&m255_funcGroups[i], maxFuncs[i]);
    }
}

void m255_InitFuncGroup(FuncGroup *group, s16 maxFuncs) {
    s16 i;

    group->funcCtx = HuMemAllocTag(maxFuncs * sizeof(FuncContext), 31000);
    memset(group->funcCtx, 0, maxFuncs * sizeof(FuncContext));
    memset(group->order, -1, sizeof(group->order));
    for (i = 0; i < maxFuncs; i++) {
        group->funcCtx[i].next = -1;
    }
    group->sort = FALSE;
    group->maxFuncs = maxFuncs;
}

FuncContext *m255_SetFunc(s8 groupId, s8 prio, s16 param, void *data, void (*func)(FuncContext *), u8 sort, s8 execFunc) {
    FuncGroup *group = &m255_funcGroups[groupId];
    FuncContext *ctx = group->funcCtx;
    s16 i = 0;
    s16 maxFuncs = group->maxFuncs;

    for (i = 0; i < maxFuncs; i++, ctx++) {
        if (!ctx->set) {
            ctx->set = TRUE;
            if (prio > FUNC_PRIO_MAX - 1) {
                prio = FUNC_PRIO_MAX - 1;
            }
            ctx->prio = prio;
            ctx->id = i;
            ctx->param = param;
            ctx->state = 0;
            ctx->data = data;
            ctx->func = func;
            break;
        }
    }
    if (i == maxFuncs) {
        osSyncPrintf("SetFunc Error %d!\n", groupId);
        return NULL;
    }
    if (execFunc) {
        ctx->func(ctx);
    }
    if (sort) {
        m255_SortFuncGroup(group);
        group->sort = FALSE;
    } else {
        group->sort = TRUE;
    }
    return ctx;
}

void m255_ResetFunc(s8 groupId, FuncContext *ctx) {
    s8 next = ctx->next;

    memset(ctx, 0, sizeof(FuncContext));
    ctx->next = next;
    m255_funcGroups[groupId].sort = TRUE;
}

void m255_ResetFuncGroup(s8 groupId) {
    FuncGroup *group = &m255_funcGroups[groupId];
    s8 i = 0;

    memset(group->funcCtx, 0, group->maxFuncs * sizeof(FuncContext));
    memset(group->order, -1, sizeof(group->order));
    for (i = 0; i < group->maxFuncs; i++) {
        group->funcCtx[i].next = -1;
    }
}

void m255_UpdateFuncGroup(s8 groupId) {
    FuncGroup *group = &m255_funcGroups[groupId];
    FuncContext *ctx = group->funcCtx;
    s8 i;

    if (group->sort) {
        m255_SortFuncGroup(group);
    }
    for (i = 0; i < FUNC_PRIO_MAX; i++) {
        s8 funcId = group->order[i];

        while (funcId != -1) {
            group->funcCtx[funcId].func(&ctx[funcId]);
            funcId = group->funcCtx[funcId].next;
        }
    }
}

void m255_SortFuncGroup(FuncGroup *group) {
    FuncContext *currCtx = group->funcCtx;
    s8 prio;
    s8 i;

    for (i = 0; i < FUNC_PRIO_MAX; i++) {
        group->order[i] = -1;
    }
    for (i = 0; i < group->maxFuncs; i++, currCtx++) {
        if (!currCtx->set) {
            continue;
        }
        prio = currCtx->prio;
        currCtx->next = group->order[prio];
        group->order[prio] = i;
    }
    group->sort = FALSE;
}

/* MP4: MP3 sprite (func_8000B838 picture, one member) on an MP4 sprite group; MP3 prio 0xFFF0 is in
   front of the 3D scene */
s16 m255_SetSprite(s32 dir, s32 file, u16 arg2, s32 attr) {
    SpriteData *sprite;
    s16 i;

    sprite = m255_sprites;
    for (i = 0; i < SPRITES_MAX; i++, sprite++) {
        if (sprite->state == SPRITE_STATE_NOTSET) {
            sprite->groupId = Mp3SprCreate(Mp3ModelDataNum((dir << 16) | file), 100, FALSE);
            Mp3SprBankSet(sprite->groupId, 0);
            Mp3SprPosSet(sprite->groupId, 100, 100);
            if (arg2 == 0) {
                sprite->unk04 = 99;
            } else {
                sprite->unk04 = Mp3SprFrameNum(sprite->groupId);
            }
            sprite->state = SPRITE_STATE_INVISIBLE;
            break;
        }
    }
    return i;
}

void m255_SetSpriteDispOn(s16 spriteId, s32 posX, s32 posY) {
    SpriteData *sprite = &m255_sprites[spriteId];

    if (sprite->state != SPRITE_STATE_NOTSET) {
        Mp3SprBankSet(sprite->groupId, 0);
        Mp3SprDispSet(sprite->groupId, TRUE);
        Mp3SprPosSet(sprite->groupId, posX, posY);
        sprite->state = SPRITE_STATE_VISIBLE;
    }
}

void m255_SetSpriteDispOff(s16 spriteId) {
    SpriteData *sprite = &m255_sprites[spriteId];

    if (sprite->state != SPRITE_STATE_NOTSET) {
        Mp3SprDispSet(sprite->groupId, FALSE);
        sprite->state = SPRITE_STATE_INVISIBLE;
    }
}

/* MP3: a still sprite (arg2 0) shows until hidden; MP4 sprites do not advance by themselves here */
void m255_UpdateSprites(void) {
}

u8 m255_CalcLerp(f32 *out, u8 *timer, f32 start, f32 end, f32 duration) {
    f32 t = *timer / duration;

    *out = start + (end - start) * t;
    if (++(*timer) > duration) {
        *timer = 0;
        *out = end;
        return TRUE;
    }
    return FALSE;
}

// TODO: doesn't work with -Wa,--vr4300mul-off.
f32 m255_CalcQuadraticBezier(f32 t, f32 p0, f32 p1, f32 p2) {
    f32 u = 1.0f - t;
    f32 ret;

    ret = u * u * p0;
    ret += 2.0f * u * t * p1;
    ret += u * u * p2; // Bug? Should be t * t * p2.
    return ret;
}

void m255_SyncWithModel(omObjData *object) {
    object->trans.x = HmfModelData[object->model[0]].pos.x;
    object->trans.y = HmfModelData[object->model[0]].pos.y;
    object->trans.z = HmfModelData[object->model[0]].pos.z;
    object->rot.x = HmfModelData[object->model[0]].rot.x;
    object->rot.y = HmfModelData[object->model[0]].rot.y;
    object->rot.z = HmfModelData[object->model[0]].rot.z;
}
