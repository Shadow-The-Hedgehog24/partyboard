/* Auto-generated MP7 64-bit PPC thunks & GwPlayer7/MGACTOR shadows */
#define MP7_NO_REDIRECT
#include "mp7/mp7compat.h"
#include "mp7/mp7charmap.h"
#include "mp7/mp7deluxe.h"
#include "port/ppc_thunks.h"
#include "game/hsfload.h"
#include <math.h>
#include <string.h>

#include "game/msm.h"
extern u8 GwSystem[0x100];
extern u8 MgDataTbl[0x7C * 2];
extern s16 Dc8LLightParamGet(s16 lightNo, Vec *pos, Vec *dir, GXColor *color);
extern void Dc8ModelMtxGet(s16 mdlId, Mtx mtx);
extern void Dc8MotionAttrSet(s16 motId, u16 attr);
extern void Dc8ShadowMapObjReset(s16 mdlId, char *objName);
extern void Dc8ModelObjPtrDraw(s16 mdlId, HSFOBJECT *obj, Mtx mtx);
extern void Mp7QuatNormalize(f32 *src, f32 *dst);
uint32_t Mp7Thunk_Mp7QuatNormalize(RARGS) {
    f32 s[4], d[4];
    int i;
    if (!a3 || !a4) return 0u;
    for (i = 0; i < 4; i++) s[i] = (f32)PpcLfs(a3 + (uint32_t)i * 4u);
    Mp7QuatNormalize(s, d);
    for (i = 0; i < 4; i++) PpcStfs(a4 + (uint32_t)i * 4u, d[i]);
    return 0u;
}
extern void Mp7MicWinMesMaxSizeGet(s16 num, float *size, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5);
extern BOOL ColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, HuVecF *outPos, u32 *outCode, int *outMdlNo, HSFOBJECT **outObj, int *outTriNo);
extern void ColMapActorParamSet(COLBODY_PARAM *param, int no);

static inline void PpcReadVec(uint32_t addr, Vec *out) {
    if (!addr) { out->x = out->y = out->z = 0.0f; return; }
    out->x = (float)PpcLfs(addr + 0u); out->y = (float)PpcLfs(addr + 4u); out->z = (float)PpcLfs(addr + 8u);
}
static inline void PpcWriteVec(uint32_t addr, const Vec *in) {
    if (!addr || !in) return;
    PpcStfs(addr + 0u, in->x); PpcStfs(addr + 4u, in->y); PpcStfs(addr + 8u, in->z);
}
static inline void PpcReadVec2(uint32_t addr, HuVec2f *out) {
    if (!addr) { out->x = out->y = 0.0f; return; }
    out->x = (float)PpcLfs(addr + 0u); out->y = (float)PpcLfs(addr + 4u);
}
static inline void PpcWriteVec2(uint32_t addr, const HuVec2f *in) {
    if (!addr || !in) return;
    PpcStfs(addr + 0u, in->x); PpcStfs(addr + 4u, in->y);
}
static inline void PpcReadMtx(uint32_t addr, Mtx out) {
    int r, c;
    if (!addr) { memset(out, 0, sizeof(Mtx)); return; }
    for (r = 0; r < 3; r++) for (c = 0; c < 4; c++) out[r][c] = (float)PpcLfs(addr + (uint32_t)(r * 4 + c) * 4u);
}
static inline void PpcWriteMtx(uint32_t addr, const Mtx in) {
    int r, c;
    if (!addr) return;
    for (r = 0; r < 3; r++) for (c = 0; c < 4; c++) PpcStfs(addr + (uint32_t)(r * 4 + c) * 4u, in[r][c]);
}
static inline void PpcReadMtx44(uint32_t addr, Mtx44 out) {
    int r, c;
    if (!addr) { memset(out, 0, sizeof(Mtx44)); return; }
    for (r = 0; r < 4; r++) for (c = 0; c < 4; c++) out[r][c] = (float)PpcLfs(addr + (uint32_t)(r * 4 + c) * 4u);
}
static inline void PpcWriteMtx44(uint32_t addr, const Mtx44 in) {
    int r, c;
    if (!addr) return;
    for (r = 0; r < 4; r++) for (c = 0; c < 4; c++) PpcStfs(addr + (uint32_t)(r * 4 + c) * 4u, in[r][c]);
}
static inline GXColor PpcReadColor(uint32_t addr) {
    GXColor c = { 0, 0, 0, 0 };
    if (addr) { uint8_t *p = PpcMemPtr(addr, 4); c.r = p[0]; c.g = p[1]; c.b = p[2]; c.a = p[3]; }
    return c;
}
static inline void PpcWriteColor(uint32_t addr, GXColor c) {
    if (addr) { uint8_t *p = PpcMemPtr(addr, 4); p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a; }
}


#define ERA_PLAYER_BASE  (PPC_ADDR_ERA_ACTOR_POOL + 0x00000u)
#define ERA_PLAYER_MAX   16
#define ERA_PLAYER_STRIDE 0x80u

#define ERA_ACTOR_BASE   (PPC_ADDR_ERA_ACTOR_POOL + 0x00800u)
#define ERA_ACTOR_MAX    256
#define ERA_ACTOR_STRIDE 0xA0u

#define ERA_COLBODY_BASE (PPC_ADDR_ERA_ACTOR_POOL + 0x10800u)
#define ERA_COLBODY_MAX  256
#define ERA_COLBODY_STRIDE 0xD0u

#define ERA_SCORE_BASE   (PPC_ADDR_ERA_ACTOR_POOL + 0x1D800u)
#define ERA_SCORE_MAX    32
#define ERA_SCORE_STRIDE 0x60u

#define ERA_TIMER_BASE   (PPC_ADDR_ERA_ACTOR_POOL + 0x1E400u)
#define ERA_TIMER_MAX    16
#define ERA_TIMER_STRIDE 0x70u

static MGPLAYER *s_eraPlayers[ERA_PLAYER_MAX];
static MGACTOR  *s_eraActors[ERA_ACTOR_MAX];
static COLBODY  *s_eraColBodies[ERA_COLBODY_MAX];
static MGSCORE  *s_eraScores[ERA_SCORE_MAX];
static MGTIMER  *s_eraTimers[ERA_TIMER_MAX];

static void PpcEraResetPools(void) {
    memset(s_eraPlayers, 0, sizeof(s_eraPlayers));
    memset(s_eraActors, 0, sizeof(s_eraActors));
    memset(s_eraColBodies, 0, sizeof(s_eraColBodies));
    memset(s_eraScores, 0, sizeof(s_eraScores));
    memset(s_eraTimers, 0, sizeof(s_eraTimers));
}

static void PpcEraActorSyncToPpc(MGACTOR *a, uint32_t addr) {
    if (!a || !addr) return;

    PpcStb(addr + 0x00u, (uint8_t)a->no);
    PpcStw(addr + 0x04u, (uint32_t)a->mdlId);
    PpcStb(addr + 0x08u, a->attr);
    PpcStw(addr + 0x0Cu, (uint32_t)a->param);
    PpcStw(addr + 0x10u, (uint32_t)a->type);
    PpcWriteVec(addr + 0x14u, (const Vec *)&a->oldPos);
    PpcWriteVec(addr + 0x20u, (const Vec *)&a->forceA);
    PpcWriteVec(addr + 0x2Cu, (const Vec *)&a->forceB);
    PpcStfs(addr + 0x38u, a->terminalVelY);
    PpcStw(addr + 0x3Cu, (uint32_t)a->correctHookParam);
    PpcWriteVec(addr + 0x44u, (const Vec *)&a->vel);
    PpcWriteVec(addr + 0x50u, (const Vec *)&a->pos);
    PpcWriteVec(addr + 0x5Cu, (const Vec *)&a->forceC);
    PpcStfs(addr + 0x68u, a->rotY);
    PpcStfs(addr + 0x6Cu, a->gravity);
    PpcStfs(addr + 0x70u, a->velY);
    PpcSth(addr + 0x74u, a->colMesh);
    PpcWriteVec(addr + 0x78u, (const Vec *)&a->moveDir);
    PpcWriteVec(addr + 0x84u, (const Vec *)&a->colNorm);
    PpcStw(addr + 0x90u, a->colGroundAttr);
    PpcStw(addr + 0x94u, PpcHsfObjFromNative(a->colObj));
    PpcSth(addr + 0x98u, (uint16_t)a->colFace);

}

static void PpcEraActorSyncFromPpc(MGACTOR *a, uint32_t addr) {
    if (!a || !addr) return;

    a->attr = (u8)PpcLbz(addr + 0x08u);
    a->param = (int)PpcLwz(addr + 0x0Cu);
    a->type = (int)PpcLwz(addr + 0x10u);
    PpcReadVec(addr + 0x44u, (Vec *)&a->vel);
    PpcReadVec(addr + 0x50u, (Vec *)&a->pos);
    PpcReadVec(addr + 0x5Cu, (Vec *)&a->forceC);
    a->rotY = (float)PpcLfs(addr + 0x68u);
    a->gravity = (float)PpcLfs(addr + 0x6Cu);
    a->velY = (float)PpcLfs(addr + 0x70u);
    a->terminalVelY = (float)PpcLfs(addr + 0x38u);

}

uint32_t PpcEraActorFromNative(MGACTOR *a) {
    int i, freeSlot = -1;
    uint32_t addr;
    if (!a) return 0u;
    for (i = 1; i < ERA_ACTOR_MAX; i++) {
        if (s_eraActors[i] == a) {
            addr = ERA_ACTOR_BASE + (uint32_t)i * ERA_ACTOR_STRIDE;
            PpcEraActorSyncToPpc(a, addr);
            return addr;
        }
        if (freeSlot < 0 && s_eraActors[i] == NULL) freeSlot = i;
    }
    if (freeSlot < 0) freeSlot = 1 + ((int)((uintptr_t)a >> 5) % (ERA_ACTOR_MAX - 1));
    s_eraActors[freeSlot] = a;
    addr = ERA_ACTOR_BASE + (uint32_t)freeSlot * ERA_ACTOR_STRIDE;
    memset(PpcMemPtr(addr, ERA_ACTOR_STRIDE), 0, ERA_ACTOR_STRIDE);
    PpcEraActorSyncToPpc(a, addr);
    return addr;
}

MGACTOR *PpcEraActorToNative(uint32_t addr) {
    if (addr >= ERA_ACTOR_BASE && addr < ERA_ACTOR_BASE + ERA_ACTOR_MAX * ERA_ACTOR_STRIDE) {
        uint32_t idx = (addr - ERA_ACTOR_BASE) / ERA_ACTOR_STRIDE;
        MGACTOR *a = s_eraActors[idx];
        if (a) PpcEraActorSyncFromPpc(a, ERA_ACTOR_BASE + idx * ERA_ACTOR_STRIDE);
        return a;
    }
    return NULL;
}

static void PpcEraPlayerSyncToPpc(MGPLAYER *p, uint32_t addr) {
    int i;
    if (!p || !addr) return;
    PpcSth(addr + 0x00u, (uint16_t)p->playerNo);
    PpcSth(addr + 0x02u, (uint16_t)p->charNo);
    PpcStb(addr + 0x04u, (uint8_t)p->padNo);
    PpcStb(addr + 0x05u, (uint8_t)p->camBit);
    PpcStw(addr + 0x08u, PpcOmObjFromNative(p->omObj));
    PpcStw(addr + 0x0Cu, p->actionFlag);
    PpcSth(addr + 0x10u, p->motNo);
    PpcStb(addr + 0x12u, (uint8_t)p->stunType);
    PpcStfs(addr + 0x14u, p->stunAngle);
    PpcStfs(addr + 0x18u, p->stunTime);
    PpcStfs(addr + 0x1Cu, p->squishTime);
    PpcSth(addr + 0x20u, p->attr);
    PpcSth(addr + 0x22u, p->modeAttr);
    PpcSth(addr + 0x24u, p->vibAttr);
    PpcSth(addr + 0x26u, (uint16_t)p->subMode);
    PpcStw(addr + 0x28u, (uint32_t)p->mode);
    PpcStfs(addr + 0x2Cu, p->timer);
    PpcStfs(addr + 0x30u, p->squishOldHeight);
    for (i = 0; i < 4; i++) PpcSth(addr + 0x34u + (uint32_t)i * 2u, (uint16_t)p->work[i]);
    PpcStw(addr + 0x3Cu, PpcEraActorFromNative(p->actor));
}

static void PpcEraPlayerSyncFromPpc(MGPLAYER *p, uint32_t addr) {
    int i;
    if (!p || !addr) return;
    p->padNo = (s8)PpcLbz(addr + 0x04u);
    p->actionFlag = PpcLwz(addr + 0x0Cu);
    p->motNo = (u16)PpcLhz(addr + 0x10u);
    p->stunType = (s8)PpcLbz(addr + 0x12u);
    p->attr = (u16)PpcLhz(addr + 0x20u);
    p->modeAttr = (u16)PpcLhz(addr + 0x22u);
    p->vibAttr = (u16)PpcLhz(addr + 0x24u);
    p->subMode = (s16)PpcLha(addr + 0x26u);
    p->mode = (int)PpcLwz(addr + 0x28u);
    p->timer = (float)PpcLfs(addr + 0x2Cu);
    for (i = 0; i < 4; i++) p->work[i] = (s16)PpcLha(addr + 0x34u + (uint32_t)i * 2u);
    if (p->actor) PpcEraActorToNative(PpcLwz(addr + 0x3Cu));
}

uint32_t PpcEraPlayerFromNative(MGPLAYER *p) {
    int i, freeSlot = -1;
    uint32_t addr;
    if (!p) return 0u;
    for (i = 1; i < ERA_PLAYER_MAX; i++) {
        if (s_eraPlayers[i] == p) {
            addr = ERA_PLAYER_BASE + (uint32_t)i * ERA_PLAYER_STRIDE;
            PpcEraPlayerSyncToPpc(p, addr);
            return addr;
        }
        if (freeSlot < 0 && s_eraPlayers[i] == NULL) freeSlot = i;
    }
    if (freeSlot < 0) freeSlot = 1;
    s_eraPlayers[freeSlot] = p;
    addr = ERA_PLAYER_BASE + (uint32_t)freeSlot * ERA_PLAYER_STRIDE;
    memset(PpcMemPtr(addr, ERA_PLAYER_STRIDE), 0, ERA_PLAYER_STRIDE);
    PpcEraPlayerSyncToPpc(p, addr);
    return addr;
}

MGPLAYER *PpcEraPlayerToNative(uint32_t addr) {
    if (addr >= ERA_PLAYER_BASE && addr < ERA_PLAYER_BASE + ERA_PLAYER_MAX * ERA_PLAYER_STRIDE) {
        uint32_t idx = (addr - ERA_PLAYER_BASE) / ERA_PLAYER_STRIDE;
        MGPLAYER *p = s_eraPlayers[idx];
        if (p) PpcEraPlayerSyncFromPpc(p, ERA_PLAYER_BASE + idx * ERA_PLAYER_STRIDE);
        return p;
    }
    return NULL;
}

static void PpcEraColBodySyncToPpc(COLBODY *b, uint32_t addr) {
    int i;
    if (!b || !addr) return;
    PpcStfs(addr + 0x00u, b->param.height);
    PpcStfs(addr + 0x04u, b->param.radius);
    PpcStw(addr + 0x08u, (uint32_t)b->param.paramA);
    PpcStw(addr + 0x0Cu, (uint32_t)b->param.paramB);
    PpcStw(addr + 0x10u, (uint32_t)b->param.type);
    PpcStw(addr + 0x14u, b->param.mask);
    PpcStw(addr + 0x28u, b->param.attr);
    PpcStw(addr + 0x2Cu, b->groundAttr);
    PpcWriteVec(addr + 0x30u, (const Vec *)&b->pos[0]);
    PpcWriteVec(addr + 0x3Cu, (const Vec *)&b->pos[1]);
    PpcSth(addr + 0x48u, (uint16_t)b->colPointNum);
    for (i = 0; i < 5; i++) {
        uint32_t cp = addr + 0x4Cu + (uint32_t)i * 0x24u;
        PpcWriteVec(cp + 0x00u, (const Vec *)&b->colPoint[i].colOfs);
        PpcWriteVec(cp + 0x0Cu, (const Vec *)&b->colPoint[i].normal);
        PpcStw(cp + 0x18u, b->colPoint[i].polyAttr);
        PpcSth(cp + 0x1Cu, b->colPoint[i].meshNo);
        PpcSth(cp + 0x22u, (uint16_t)b->colPoint[i].faceNo);
    }
}

static uint32_t PpcEraColBodyFromNative(COLBODY *b) {
    int i, freeSlot = -1;
    uint32_t addr;
    if (!b) return 0u;
    for (i = 1; i < ERA_COLBODY_MAX; i++) {
        if (s_eraColBodies[i] == b) {
            addr = ERA_COLBODY_BASE + (uint32_t)i * ERA_COLBODY_STRIDE;
            PpcEraColBodySyncToPpc(b, addr);
            return addr;
        }
        if (freeSlot < 0 && s_eraColBodies[i] == NULL) freeSlot = i;
    }
    if (freeSlot < 0) freeSlot = 1 + ((int)((uintptr_t)b >> 5) % (ERA_COLBODY_MAX - 1));
    s_eraColBodies[freeSlot] = b;
    addr = ERA_COLBODY_BASE + (uint32_t)freeSlot * ERA_COLBODY_STRIDE;
    memset(PpcMemPtr(addr, ERA_COLBODY_STRIDE), 0, ERA_COLBODY_STRIDE);
    PpcEraColBodySyncToPpc(b, addr);
    return addr;
}

static COLBODY *PpcEraColBodyToNative(uint32_t addr) {
    if (addr >= ERA_COLBODY_BASE && addr < ERA_COLBODY_BASE + ERA_COLBODY_MAX * ERA_COLBODY_STRIDE) {
        uint32_t idx = (addr - ERA_COLBODY_BASE) / ERA_COLBODY_STRIDE;
        return s_eraColBodies[idx];
    }
    return NULL;
}

static uint32_t PpcEraScoreFromNative(MGSCORE *s) {
    int i, freeSlot = -1;
    uint32_t addr;
    if (!s) return 0u;
    for (i = 1; i < ERA_SCORE_MAX; i++) {
        if (s_eraScores[i] == s) { freeSlot = i; break; }
        if (freeSlot < 0 && s_eraScores[i] == NULL) freeSlot = i;
    }
    if (freeSlot < 0) freeSlot = 1;
    s_eraScores[freeSlot] = s;
    addr = ERA_SCORE_BASE + (uint32_t)freeSlot * ERA_SCORE_STRIDE;

    PpcStw(addr + 0x00u, (uint32_t)s->mode);
    PpcStw(addr + 0x04u, (uint32_t)s->prevMode);
    PpcWriteVec2(addr + 0x08u, &s->pos);
    PpcWriteVec2(addr + 0x10u, &s->scale);
    PpcWriteVec2(addr + 0x18u, &s->digitScale);
    PpcWriteVec2(addr + 0x20u, &s->unitOfs);
    PpcStfs(addr + 0x28u, s->zRot);
    PpcStfs(addr + 0x2Cu, s->digitW);
    PpcStfs(addr + 0x30u, s->tpLvl);
    PpcStb(addr + 0x34u, s->r); PpcStb(addr + 0x35u, s->g); PpcStb(addr + 0x36u, s->b);
    PpcStw(addr + 0x38u, (uint32_t)s->value);
    PpcStw(addr + 0x3Cu, (uint32_t)s->maxDigit);
    PpcSth(addr + 0x48u, (uint16_t)s->grpId);
    PpcSth(addr + 0x4Au, (uint16_t)s->prio);
    PpcStw(addr + 0x4Cu, (uint32_t)s->dispF);
    PpcStw(addr + 0x50u, (uint32_t)s->validF);
    PpcStw(addr + 0x54u, (uint32_t)s->dispLeadZeroF);
    PpcStw(addr + 0x58u, PpcAnimFromNative(s->digitAnim));
    PpcStw(addr + 0x5Cu, PpcProcFromNative(s->proc));

    return addr;
}

MGSCORE *PpcEraScoreToNative(uint32_t addr) {
    if (addr >= ERA_SCORE_BASE && addr < ERA_SCORE_BASE + ERA_SCORE_MAX * ERA_SCORE_STRIDE) {
        return s_eraScores[(addr - ERA_SCORE_BASE) / ERA_SCORE_STRIDE];
    }
    return NULL;
}

static uint32_t PpcEraTimerFromNative(MGTIMER *t) {
    int i, freeSlot = -1;
    uint32_t addr;
    if (!t) return 0u;
    for (i = 1; i < ERA_TIMER_MAX; i++) {
        if (s_eraTimers[i] == t) { freeSlot = i; break; }
        if (freeSlot < 0 && s_eraTimers[i] == NULL) freeSlot = i;
    }
    if (freeSlot < 0) freeSlot = 1;
    s_eraTimers[freeSlot] = t;
    addr = ERA_TIMER_BASE + (uint32_t)freeSlot * ERA_TIMER_STRIDE;
    PpcStw(addr + 0x00u, (uint32_t)t->mode);
    PpcStw(addr + 0x04u, (uint32_t)t->prevMode);
    PpcStw(addr + 0x24u, (uint32_t)t->maxTime);
    PpcStw(addr + 0x28u, (uint32_t)t->endTime);
    PpcStw(addr + 0x2Cu, (uint32_t)t->speed);
    PpcStw(addr + 0x30u, (uint32_t)t->time);
    PpcStw(addr + 0x34u, (uint32_t)t->recordTime);
    PpcWriteVec2(addr + 0x3Cu, &t->pos);
    return addr;
}

static MGTIMER *PpcEraTimerToNative(uint32_t addr) {
    if (addr >= ERA_TIMER_BASE && addr < ERA_TIMER_BASE + ERA_TIMER_MAX * ERA_TIMER_STRIDE) {
        return s_eraTimers[(addr - ERA_TIMER_BASE) / ERA_TIMER_STRIDE];
    }
    return NULL;
}

static void PpcEraSyncActorsToPpc(void) {
    int i;
    for (i = 1; i < ERA_ACTOR_MAX; i++) {
        if (s_eraActors[i]) PpcEraActorSyncToPpc(s_eraActors[i], ERA_ACTOR_BASE + (uint32_t)i * ERA_ACTOR_STRIDE);
    }
    for (i = 1; i < ERA_PLAYER_MAX; i++) {
        if (s_eraPlayers[i]) PpcEraPlayerSyncToPpc(s_eraPlayers[i], ERA_PLAYER_BASE + (uint32_t)i * ERA_PLAYER_STRIDE);
    }
    for (i = 1; i < ERA_SCORE_MAX; i++) {
        if (s_eraScores[i]) (void)PpcEraScoreFromNative(s_eraScores[i]);
    }
    for (i = 1; i < ERA_TIMER_MAX; i++) {
        if (s_eraTimers[i]) (void)PpcEraTimerFromNative(s_eraTimers[i]);
    }
}

static void PpcEraSyncActorsFromPpc(void) {
    int i;
    for (i = 1; i < ERA_ACTOR_MAX; i++) {
        if (s_eraActors[i]) PpcEraActorSyncFromPpc(s_eraActors[i], ERA_ACTOR_BASE + (uint32_t)i * ERA_ACTOR_STRIDE);
    }
    for (i = 1; i < ERA_PLAYER_MAX; i++) {
        if (s_eraPlayers[i]) PpcEraPlayerSyncFromPpc(s_eraPlayers[i], ERA_PLAYER_BASE + (uint32_t)i * ERA_PLAYER_STRIDE);
    }
}

/* MGSEQ_FUNC callback trampolines (32 slots) */
#define ERA_SEQ_TRAMP_MAX 32
static uint32_t s_seqHookHandles[ERA_SEQ_TRAMP_MAX];
static int s_seqHookNext = 0;

static void PpcRunSeqHook(int slot, s16 mode, s16 frameNo) {
    uint32_t h = s_seqHookHandles[slot];
    if (!h) return;
    PpcRunToPpcSync();
    PpcCallIndirect(h, (uint32_t)(int32_t)mode, (uint32_t)(int32_t)frameNo, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcRunFromPpcSync();
}

#define DEF_SEQ_T(N) static void EraSeqTramp_##N(s16 m, s16 f) { PpcRunSeqHook(N, m, f); }
DEF_SEQ_T(0)  DEF_SEQ_T(1)  DEF_SEQ_T(2)  DEF_SEQ_T(3)  DEF_SEQ_T(4)  DEF_SEQ_T(5)  DEF_SEQ_T(6)  DEF_SEQ_T(7)
DEF_SEQ_T(8)  DEF_SEQ_T(9)  DEF_SEQ_T(10) DEF_SEQ_T(11) DEF_SEQ_T(12) DEF_SEQ_T(13) DEF_SEQ_T(14) DEF_SEQ_T(15)
DEF_SEQ_T(16) DEF_SEQ_T(17) DEF_SEQ_T(18) DEF_SEQ_T(19) DEF_SEQ_T(20) DEF_SEQ_T(21) DEF_SEQ_T(22) DEF_SEQ_T(23)
DEF_SEQ_T(24) DEF_SEQ_T(25) DEF_SEQ_T(26) DEF_SEQ_T(27) DEF_SEQ_T(28) DEF_SEQ_T(29) DEF_SEQ_T(30) DEF_SEQ_T(31)

static const MGSEQ_FUNC s_seqTrampTbl[ERA_SEQ_TRAMP_MAX] = {
    EraSeqTramp_0,  EraSeqTramp_1,  EraSeqTramp_2,  EraSeqTramp_3,  EraSeqTramp_4,  EraSeqTramp_5,  EraSeqTramp_6,  EraSeqTramp_7,
    EraSeqTramp_8,  EraSeqTramp_9,  EraSeqTramp_10, EraSeqTramp_11, EraSeqTramp_12, EraSeqTramp_13, EraSeqTramp_14, EraSeqTramp_15,
    EraSeqTramp_16, EraSeqTramp_17, EraSeqTramp_18, EraSeqTramp_19, EraSeqTramp_20, EraSeqTramp_21, EraSeqTramp_22, EraSeqTramp_23,
    EraSeqTramp_24, EraSeqTramp_25, EraSeqTramp_26, EraSeqTramp_27, EraSeqTramp_28, EraSeqTramp_29, EraSeqTramp_30, EraSeqTramp_31
};

static MGSEQ_FUNC PpcAllocSeqHook(uint32_t h) {
    int i, slot;
    if (!h) return NULL;
    for (i = 0; i < ERA_SEQ_TRAMP_MAX; i++) if (s_seqHookHandles[i] == h) return s_seqTrampTbl[i];
    slot = (s_seqHookNext++) & (ERA_SEQ_TRAMP_MAX - 1);
    s_seqHookHandles[slot] = h;
    return s_seqTrampTbl[slot];
}

static void PpcReadSeqParam(uint32_t addr, MGSEQ_PARAM *out) {
    memset(out, 0, sizeof(*out));
    if (!addr) return;
    out->maxTime       = (s16)PpcLha(addr + 0x00u);
    out->timerPos      = (u8)PpcLbz(addr + 0x02u);
    out->initHook      = PpcAllocSeqHook(PpcLwz(addr + 0x04u));
    out->fadeInHook    = PpcAllocSeqHook(PpcLwz(addr + 0x08u));
    out->startHook     = PpcAllocSeqHook(PpcLwz(addr + 0x0Cu));
    out->mainHook      = PpcAllocSeqHook(PpcLwz(addr + 0x10u));
    out->finishHook    = PpcAllocSeqHook(PpcLwz(addr + 0x14u));
    out->preWinnerHook = PpcAllocSeqHook(PpcLwz(addr + 0x18u));
    out->winnerHook    = PpcAllocSeqHook(PpcLwz(addr + 0x1Cu));
    out->fadeOutHook   = PpcAllocSeqHook(PpcLwz(addr + 0x20u));
    out->closeHook     = PpcAllocSeqHook(PpcLwz(addr + 0x24u));
}

/* COL_NARROW_HOOK & MGACTOR_CORRECT_HOOK trampolines */
#define ERA_AHOOK_MAX 16
static uint32_t s_narrowHandles[ERA_AHOOK_MAX];
static int s_narrowNext = 0;
static int PpcRunNarrowHook(int slot, COL_NARROW_PARAM *a, COL_NARROW_PARAM *b) {
    uint32_t h = s_narrowHandles[slot], saved = 0, sp, res;
    if (!h) return 1;
    sp = PpcStackAlloc(&saved, 0x80u);
    PpcStw(sp + 0x00u, (uint32_t)a->paramA); PpcStw(sp + 0x04u, (uint32_t)a->paramB); PpcStw(sp + 0x08u, (uint32_t)a->type);
    PpcWriteVec(sp + 0x0Cu, (const Vec *)&a->point); PpcWriteVec(sp + 0x18u, (const Vec *)&a->normPos); PpcStw(sp + 0x24u, (uint32_t)a->colResult);
    PpcStw(sp + 0x40u, (uint32_t)b->paramA); PpcStw(sp + 0x44u, (uint32_t)b->paramB); PpcStw(sp + 0x48u, (uint32_t)b->type);
    PpcWriteVec(sp + 0x4Cu, (const Vec *)&b->point); PpcWriteVec(sp + 0x58u, (const Vec *)&b->normPos); PpcStw(sp + 0x64u, (uint32_t)b->colResult);
    res = PpcCallIndirect(h, sp, sp + 0x40u, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    a->colResult = (int)PpcLwz(sp + 0x24u);
    b->colResult = (int)PpcLwz(sp + 0x64u);
    PpcReadVec(sp + 0x0Cu, (Vec *)&a->point); PpcReadVec(sp + 0x18u, (Vec *)&a->normPos);
    PpcReadVec(sp + 0x4Cu, (Vec *)&b->point); PpcReadVec(sp + 0x58u, (Vec *)&b->normPos);
    PpcStackFree(saved);
    return (int)res;
}
#define DEF_NAR_T(N) static int EraNarTramp_##N(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b) { return PpcRunNarrowHook(N, a, b); }
DEF_NAR_T(0) DEF_NAR_T(1) DEF_NAR_T(2) DEF_NAR_T(3) DEF_NAR_T(4) DEF_NAR_T(5) DEF_NAR_T(6) DEF_NAR_T(7)
DEF_NAR_T(8) DEF_NAR_T(9) DEF_NAR_T(10) DEF_NAR_T(11) DEF_NAR_T(12) DEF_NAR_T(13) DEF_NAR_T(14) DEF_NAR_T(15)
static const COL_NARROW_HOOK s_narTrampTbl[ERA_AHOOK_MAX] = {
    EraNarTramp_0, EraNarTramp_1, EraNarTramp_2, EraNarTramp_3, EraNarTramp_4, EraNarTramp_5, EraNarTramp_6, EraNarTramp_7,
    EraNarTramp_8, EraNarTramp_9, EraNarTramp_10, EraNarTramp_11, EraNarTramp_12, EraNarTramp_13, EraNarTramp_14, EraNarTramp_15
};
static COL_NARROW_HOOK PpcAllocNarrowHook(uint32_t h) {
    int i, slot;
    if (!h) return NULL;
    for (i = 0; i < ERA_AHOOK_MAX; i++) if (s_narrowHandles[i] == h) return s_narTrampTbl[i];
    slot = (s_narrowNext++) & (ERA_AHOOK_MAX - 1);
    s_narrowHandles[slot] = h;
    return s_narTrampTbl[slot];
}

static uint32_t s_corrHandles[ERA_AHOOK_MAX];
static int s_corrNext = 0;
static void PpcRunCorrectHook(int slot, MGACTOR *actorP, int param) {
    uint32_t h = s_corrHandles[slot], addr;
    if (!h) return;
    addr = PpcEraActorFromNative(actorP);
    PpcCallIndirect(h, addr, (uint32_t)param, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcEraActorSyncFromPpc(actorP, addr);
}
#define DEF_COR_T(N) static void EraCorTramp_##N(MGACTOR *a, int p) { PpcRunCorrectHook(N, a, p); }
DEF_COR_T(0) DEF_COR_T(1) DEF_COR_T(2) DEF_COR_T(3) DEF_COR_T(4) DEF_COR_T(5) DEF_COR_T(6) DEF_COR_T(7)
DEF_COR_T(8) DEF_COR_T(9) DEF_COR_T(10) DEF_COR_T(11) DEF_COR_T(12) DEF_COR_T(13) DEF_COR_T(14) DEF_COR_T(15)
static const MGACTOR_CORRECT_HOOK s_corTrampTbl[ERA_AHOOK_MAX] = {
    EraCorTramp_0, EraCorTramp_1, EraCorTramp_2, EraCorTramp_3, EraCorTramp_4, EraCorTramp_5, EraCorTramp_6, EraCorTramp_7,
    EraCorTramp_8, EraCorTramp_9, EraCorTramp_10, EraCorTramp_11, EraCorTramp_12, EraCorTramp_13, EraCorTramp_14, EraCorTramp_15
};
static MGACTOR_CORRECT_HOOK PpcAllocCorrectHook(uint32_t h) {
    int i, slot;
    if (!h) return NULL;
    for (i = 0; i < ERA_AHOOK_MAX; i++) if (s_corrHandles[i] == h) return s_corTrampTbl[i];
    slot = (s_corrNext++) & (ERA_AHOOK_MAX - 1);
    s_corrHandles[slot] = h;
    return s_corTrampTbl[slot];
}

static void PpcReadActorParam(uint32_t addr, MGACTOR_PARAM *out) {
    memset(out, 0, sizeof(*out));
    if (!addr) return;
    out->height           = (float)PpcLfs(addr + 0x00u);
    out->radius           = (float)PpcLfs(addr + 0x04u);
    out->param            = (int)PpcLwz(addr + 0x08u);
    out->type             = (int)PpcLwz(addr + 0x0Cu);
    out->narrowHook       = PpcAllocNarrowHook(PpcLwz(addr + 0x10u));
    out->attr             = PpcLwz(addr + 0x14u);
    out->correctHookParam = (int)PpcLwz(addr + 0x18u);
    out->correctHook      = PpcAllocCorrectHook(PpcLwz(addr + 0x1Cu));
}

/* MGPLAYER_MODE_FUNC custom mode trampolines */
static uint32_t s_pModeHandles[ERA_PLAYER_MAX][MGPLAYER_MODE_MAX];
static void PpcRunPlayerMode(int modeIdx, MGPLAYER *playerP) {
    int pSlot = -1, i;
    uint32_t h, addr;
    for (i = 1; i < ERA_PLAYER_MAX; i++) if (s_eraPlayers[i] == playerP) { pSlot = i; break; }
    if (pSlot < 0 || !s_pModeHandles[pSlot][modeIdx]) return;
    h = s_pModeHandles[pSlot][modeIdx];
    addr = PpcEraPlayerFromNative(playerP);
    PpcCallIndirect(h, addr, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcEraPlayerSyncFromPpc(playerP, addr);
}
#define DEF_PM_T(M) static void EraPMode_##M(MGPLAYER *p) { PpcRunPlayerMode(M, p); }
DEF_PM_T(0) DEF_PM_T(1) DEF_PM_T(2) DEF_PM_T(3) DEF_PM_T(4) DEF_PM_T(5) DEF_PM_T(6) DEF_PM_T(7) DEF_PM_T(8)
DEF_PM_T(9) DEF_PM_T(10) DEF_PM_T(11) DEF_PM_T(12) DEF_PM_T(13) DEF_PM_T(14) DEF_PM_T(15) DEF_PM_T(16) DEF_PM_T(17)
static const MGPLAYER_MODE_FUNC s_pModeTrampTbl[MGPLAYER_MODE_MAX] = {
    EraPMode_0, EraPMode_1, EraPMode_2, EraPMode_3, EraPMode_4, EraPMode_5, EraPMode_6, EraPMode_7, EraPMode_8,
    EraPMode_9, EraPMode_10, EraPMode_11, EraPMode_12, EraPMode_13, EraPMode_14, EraPMode_15, EraPMode_16, EraPMode_17
};

void Mp7PpcSyncToPpc(void)
{
    int i;
    PpcStw(PPC_ADDR_Mp7Hu3DDataP, PPC_ADDR_Hu3DData);
    PpcStw(PPC_ADDR_lbl_802F2830, 0x7FFFFFFFu);
    PpcStw(PPC_ADDR_lbl_802F2834, 0x7F800000u);

    for (i = 0; i < 4; i++) {
        uint32_t ca = PPC_ADDR_Mp7GwPlayerCfg + (uint32_t)i * 0x0Au;
        PpcSth(ca + 0x00u, (uint16_t)Mp7ChrToGame(GWPlayerCfg[i].character));
        PpcSth(ca + 0x02u, (uint16_t)GWPlayerCfg[i].pad_idx);
        PpcSth(ca + 0x04u, (uint16_t)(GWPlayerCfg[i].diff & 3));
        PpcSth(ca + 0x06u, (uint16_t)GWPlayerCfg[i].group);
        PpcSth(ca + 0x08u, (uint16_t)GWPlayerCfg[i].iscom);
    }
    for (i = 0; i < 8; i++) {
        uint32_t c8 = PPC_ADDR_Mp7PlayerConf8 + (uint32_t)i * 0x0Au;
        PpcSth(c8 + 0x00u, (uint16_t)Mp7ChrToGame(Mp7PlayerConf8[i].character));
        PpcSth(c8 + 0x02u, (uint16_t)Mp7PlayerConf8[i].pad_idx);
        PpcSth(c8 + 0x04u, (uint16_t)(Mp7PlayerConf8[i].diff & 3));
        PpcSth(c8 + 0x06u, (uint16_t)Mp7PlayerConf8[i].group);
        PpcSth(c8 + 0x08u, (uint16_t)Mp7PlayerConf8[i].iscom);
    }
    memcpy(PpcMemPtr(PPC_ADDR_GwSystem, 0x100u), GwSystem, 0x100u);
    memcpy(PpcMemPtr(PPC_ADDR_MgDataTbl, 0xF8u), MgDataTbl, 0xF8u);
    memcpy(PpcMemPtr(PPC_ADDR_GwCommon, 0xB48u), GwCommon, 0xB48u);
    PpcEraSyncActorsToPpc();
}

void Mp7PpcSyncFromPpc(void)
{
    PpcEraSyncActorsFromPpc();
}

void Mp7PpcRuntimeStart(void)
{
    PpcResetOverlayPools();
    PpcEraResetPools();
    memset(PpcMemPtr(PPC_ADDR_Mp7GwPlayer7, 0x880u), 0, 0x880u);
    PpcRegisterEraSync(Mp7PpcSyncToPpc, Mp7PpcSyncFromPpc);
    Mp7PpcSyncToPpc();
}


extern u32 CharAttrGet(s16 charNo);
uint32_t Mp7Thunk_CharAttrGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)CharAttrGet((s16)a3);
    return res_;
}

extern void CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale);
uint32_t Mp7Thunk_CharEffectSmokeCreateScale(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    CharEffectSmokeCreateScale((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL), (float)b1);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern s32 CharFXPlayPan(s16 charNo, s32 seId, s16 pan);
uint32_t Mp7Thunk_CharFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)CharFXPlayPan((s16)a3, (s32)a4, (s16)a5);
    return res_;
}

extern void CharModelAttrReset(s16 charNo, u32 attr);
uint32_t Mp7Thunk_CharModelAttrReset(RARGS)
{
    CharModelAttrReset((s16)a3, (u32)a4);
    return 0u;
}

extern void CharModelAttrSet(s16 charNo, u32 attr);
uint32_t Mp7Thunk_CharModelAttrSet(RARGS)
{
    CharModelAttrSet((s16)a3, (u32)a4);
    return 0u;
}

extern void CharModelCryCreate(s16 charNo, s32 flag);
uint32_t Mp7Thunk_CharModelCryCreate(RARGS)
{
    CharModelCryCreate((s16)a3, (s32)a4);
    return 0u;
}

extern float CharModelHeightGet(s16 charNo);
uint32_t Mp7Thunk_CharModelHeightGet(RARGS)
{
    double res_ = (double)CharModelHeightGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void CharModelLandDustCreate(s16 charNo, HuVecF *pos);
uint32_t Mp7Thunk_CharModelLandDustCreate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    CharModelLandDustCreate((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void CharModelLandDustCreateStep(s16 charNo, HuVecF *pos);
uint32_t Mp7Thunk_CharModelLandDustCreateStep(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    CharModelLandDustCreateStep((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

uint32_t Mp7Thunk_CharModelMotListCreate(RARGS) {
    unsigned int mots[32];
    HU3DMOTID ids[32];
    int i, n = 0;
    HU3DMODELID mdl;
    memset(mots, 0, sizeof(mots));
    memset(ids, 0, sizeof(ids));
    if (a5) {
        for (i = 0; i < 31; i++) {
            mots[i] = PpcLwz(a5 + (uint32_t)i * 4u);
            if (mots[i] == 0) break;
            n++;
        }
    }
    mdl = CharModelMotListCreate((s16)a3, (s16)a4, a5 ? mots : NULL, a6 ? ids : NULL);
    if (a6) {
        for (i = 0; i < n; i++) PpcSth(a6 + (uint32_t)i * 2u, (uint16_t)ids[i]);
    }
    return (uint32_t)(int32_t)mdl;
}

extern void CharModelStepSet(s16 charNo, s8 step);
uint32_t Mp7Thunk_CharModelStepSet(RARGS)
{
    CharModelStepSet((s16)a3, (s8)a4);
    return 0u;
}

extern void CharModelVoiceFlagSet(s16 charNo, BOOL flag);
uint32_t Mp7Thunk_CharModelVoiceFlagSet(RARGS)
{
    CharModelVoiceFlagSet((s16)a3, (BOOL)a4);
    return 0u;
}

extern void CharMotionUpdateSet(s16 charNo, u32 dataNum, s32 flag);
uint32_t Mp7Thunk_CharMotionUpdateSet(RARGS)
{
    CharMotionUpdateSet((s16)a3, (u32)a4, (s32)a5);
    return 0u;
}

extern void ColMapActorExec(void);
uint32_t Mp7Thunk_ColMapActorExec(RARGS)
{
    ColMapActorExec();
    return 0u;
}

extern COLBODY * ColMapActorGet(int no);
uint32_t Mp7Thunk_ColMapActorGet(RARGS)
{
    COLBODY *res_ = ColMapActorGet((int)a3);
    return PpcEraColBodyFromNative(res_);
}

extern COLBODY * ColMapActorGetSafe(int no);
uint32_t Mp7Thunk_ColMapActorGetSafe(RARGS)
{
    COLBODY *res_ = ColMapActorGetSafe((int)a3);
    return PpcEraColBodyFromNative(res_);
}

uint32_t Mp7Thunk_ColMapActorParamSet(RARGS) {
    COLBODY_PARAM p;
    memset(&p, 0, sizeof(p));
    if (a3) {
        p.height      = (float)PpcLfs(a3 + 0x00u);
        p.radius      = (float)PpcLfs(a3 + 0x04u);
        p.paramA      = (int)PpcLwz(a3 + 0x08u);
        p.paramB      = (int)PpcLwz(a3 + 0x0Cu);
        p.type        = (int)PpcLwz(a3 + 0x10u);
        p.mask        = PpcLwz(a3 + 0x14u);
        p.narrowHook  = PpcAllocNarrowHook(PpcLwz(a3 + 0x18u));
        p.narrowHook2 = PpcAllocNarrowHook(PpcLwz(a3 + 0x1Cu));
        p.user        = (void *)(uintptr_t)PpcLwz(a3 + 0x24u);
        p.attr        = PpcLwz(a3 + 0x28u);
    }
    ColMapActorParamSet(a3 ? &p : NULL, (int)a4);
    return 0u;
}

extern void ColMapActorPosGet(HuVecF *pos, int no);
uint32_t Mp7Thunk_ColMapActorPosGet(RARGS)
{
    uint32_t va_0 = a3;
    Vec vec_0; PpcReadVec(va_0, &vec_0);
    ColMapActorPosGet((va_0 ? (HuVecF *)&vec_0 : NULL), (int)a4);
    if (va_0) PpcWriteVec(va_0, &vec_0);
    return 0u;
}

extern void ColMapActorPosSet(HuVecF *pos, int no);
uint32_t Mp7Thunk_ColMapActorPosSet(RARGS)
{
    uint32_t va_0 = a3;
    Vec vec_0; PpcReadVec(va_0, &vec_0);
    ColMapActorPosSet((va_0 ? (HuVecF *)&vec_0 : NULL), (int)a4);
    if (va_0) PpcWriteVec(va_0, &vec_0);
    return 0u;
}

extern void ColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp7Thunk_ColMapAttrParamGet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    ColMapAttrParamGet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

extern void ColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp7Thunk_ColMapAttrParamSet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    ColMapAttrParamSet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

extern void ColMapClear(void);
uint32_t Mp7Thunk_ColMapClear(RARGS)
{
    ColMapClear();
    return 0u;
}

uint32_t Mp7Thunk_ColMapInit(RARGS) {
    HU3DMODELID mdls[64];
    s16 num = (s16)a4;
    int i;
    if (num > 64) num = 64;
    for (i = 0; i < num; i++) mdls[i] = a3 ? (s16)PpcLha(a3 + (uint32_t)i * 2u) : -1;
    ColMapInit(a3 ? mdls : NULL, num, (int)a5);
    return 0u;
}

extern void ColMapKill(void);
uint32_t Mp7Thunk_ColMapKill(RARGS)
{
    ColMapKill();
    return 0u;
}

extern u32 ColMapMaskGet(int mdlNo);
uint32_t Mp7Thunk_ColMapMaskGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)ColMapMaskGet((int)a3);
    return res_;
}

extern void ColMapMaskSet(int mdlNo, u32 mask);
uint32_t Mp7Thunk_ColMapMaskSet(RARGS)
{
    ColMapMaskSet((int)a3, (u32)a4);
    return 0u;
}

uint32_t Mp7Thunk_ColMapPolyGet(RARGS) {
    Vec p1, p2, outPos;
    u32 outCode = 0;
    int outMdl = 0, outTri = 0;
    HSFOBJECT *outObj = NULL;
    BOOL ok;
    PpcReadVec(a3, &p1);
    PpcReadVec(a4, &p2);
    memset(&outPos, 0, sizeof(outPos));
    ok = ColMapPolyGet((HuVecF *)&p1, (HuVecF *)&p2, a5,
        a6 ? (HuVecF *)&outPos : NULL, a7 ? &outCode : NULL,
        a8 ? &outMdl : NULL, a9 ? &outObj : NULL, a10 ? &outTri : NULL);
    if (a6) PpcWriteVec(a6, &outPos);
    if (a7) PpcStw(a7, outCode);
    if (a8) PpcStw(a8, (uint32_t)outMdl);
    if (a9) PpcStw(a9, PpcHsfObjFromNative(outObj));
    if (a10) PpcStw(a10, (uint32_t)outTri);
    return (uint32_t)ok;
}

uint32_t Mp7Thunk_Dc8LLightParamGet(RARGS) {
    Vec pos, dir; GXColor col = {0,0,0,0};
    s16 r = Dc8LLightParamGet((s16)a3, &pos, &dir, &col);
    if (a4) PpcWriteVec(a4, &pos);
    if (a5) PpcWriteVec(a5, &dir);
    if (a6) PpcWriteColor(a6, col);
    return (uint32_t)(int32_t)r;
}

uint32_t Mp7Thunk_Dc8ModelMtxGet(RARGS) {
    Mtx m; Dc8ModelMtxGet((s16)a3, m);
    if (a4) PpcWriteMtx(a4, m);
    return 0u;
}

uint32_t Mp7Thunk_Dc8ModelObjPtrDraw(RARGS) {
    Mtx m; PpcReadMtx(a5, m);
    Dc8ModelObjPtrDraw((s16)a3, PpcHsfObjToNative(a4), m);
    return 0u;
}

extern void Dc8MotionAttrSet(s16 motId, u16 attr);
uint32_t Mp7Thunk_Dc8MotionAttrSet(RARGS)
{
    Dc8MotionAttrSet((s16)a3, (u16)a4);
    return 0u;
}

extern void Dc8ShadowMapObjReset(s16 mdlId, char *objName);
uint32_t Mp7Thunk_Dc8ShadowMapObjReset(RARGS)
{
    uint32_t a_1 = a4;
    Dc8ShadowMapObjReset((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return 0u;
}

extern void GMesClose(void);
uint32_t Mp7Thunk_GMesClose(RARGS)
{
    GMesClose();
    return 0u;
}

uint32_t Mp7Thunk_GMesCreate(RARGS) {
    return (uint32_t)(int32_t)GMesCreate((s16)a3, (int)a4, (int)a5, (int)a6, (int)a7, (int)a8);
}

extern void GMesKill(GAMEMESID id);
uint32_t Mp7Thunk_GMesKill(RARGS)
{
    GMesKill((GAMEMESID)a3);
    return 0u;
}

extern u8 GMesStatGet(GAMEMESID id);
uint32_t Mp7Thunk_GMesStatGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)GMesStatGet((GAMEMESID)a3);
    return res_;
}

extern u32 GWMgRecordGet(s32 recordNo);
uint32_t Mp7Thunk_GWMgRecordGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GWMgRecordGet((s32)a3);
    return res_;
}

extern void GWMgRecordSet(s32 recordNo, u32 value);
uint32_t Mp7Thunk_GWMgRecordSet(RARGS)
{
    GWMgRecordSet((s32)a3, (u32)a4);
    return 0u;
}

extern void Hu3DBloomFadeSet(float fade, s32 time);
uint32_t Mp7Thunk_Hu3DBloomFadeSet(RARGS)
{
    Hu3DBloomFadeSet((float)b1, (s32)a3);
    return 0u;
}

extern void Hu3DBloomPowerSet(float power);
uint32_t Mp7Thunk_Hu3DBloomPowerSet(RARGS)
{
    Hu3DBloomPowerSet((float)b1);
    return 0u;
}

extern void Hu3DBloomSet(s32 a, s32 b, s32 c);
uint32_t Mp7Thunk_Hu3DBloomSet(RARGS)
{
    Hu3DBloomSet((s32)a3, (s32)a4, (s32)a5);
    return 0u;
}

extern void Hu3DCameraPerspectiveGet(s16 camBit, float *fov, float *nearZ, float *farZ);
uint32_t Mp7Thunk_Hu3DCameraPerspectiveGet(RARGS)
{
    uint32_t fa_1 = a4; float fv_1 = fa_1 ? (float)PpcLfs(fa_1) : 0.0f;
    uint32_t fa_2 = a5; float fv_2 = fa_2 ? (float)PpcLfs(fa_2) : 0.0f;
    uint32_t fa_3 = a6; float fv_3 = fa_3 ? (float)PpcLfs(fa_3) : 0.0f;
    Hu3DCameraPerspectiveGet((s16)a3, (fa_1 ? &fv_1 : NULL), (fa_2 ? &fv_2 : NULL), (fa_3 ? &fv_3 : NULL));
    if (fa_1) PpcStfs(fa_1, fv_1);
    if (fa_2) PpcStfs(fa_2, fv_2);
    if (fa_3) PpcStfs(fa_3, fv_3);
    return 0u;
}

extern s16 Hu3DGLightParamGet(HU3DLIGHTID lightId, Vec *pos, Vec *dir, GXColor *color);
uint32_t Mp7Thunk_Hu3DGLightParamGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    uint32_t ca_3 = a6;
    GXColor col_3 = PpcReadColor(ca_3);
    uint32_t res_ = (uint32_t)(s16)Hu3DGLightParamGet((HU3DLIGHTID)a3, (va_1 ? (Vec *)&vec_1 : NULL), (va_2 ? (Vec *)&vec_2 : NULL), (ca_3 ? &col_3 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (va_2) PpcWriteVec(va_2, &vec_2);
    if (ca_3) PpcWriteColor(ca_3, col_3);
    return res_;
}

extern u8 Hu3DModelLightBitReset(s16 mdlId, s16 bit);
uint32_t Mp7Thunk_Hu3DModelLightBitReset(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)Hu3DModelLightBitReset((s16)a3, (s16)a4);
    return res_;
}

extern s16 Hu3DModelLightIdGet(s16 mdlId, char *objName);
uint32_t Mp7Thunk_Hu3DModelLightIdGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(s16)Hu3DModelLightIdGet((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return res_;
}

extern void Hu3DModelMtxSet(s16 mdlId, Mtx mtx);
uint32_t Mp7Thunk_Hu3DModelMtxSet(RARGS)
{
    uint32_t ma_1 = a4;
    Mtx mtx_1; PpcReadMtx(ma_1, mtx_1);
    Hu3DModelMtxSet((s16)a3, mtx_1);
    if (ma_1) PpcWriteMtx(ma_1, mtx_1);
    return 0u;
}

extern void Hu3DModelShadowMapReset(HU3DMODELID modelId);
uint32_t Mp7Thunk_Hu3DModelShadowMapReset(RARGS)
{
    Hu3DModelShadowMapReset((HU3DMODELID)a3);
    return 0u;
}

extern void Hu3DMotionClusterSpeedSet(HU3DMODELID modelId, s16 clusterNo, float speed);
uint32_t Mp7Thunk_Hu3DMotionClusterSpeedSet(RARGS)
{
    Hu3DMotionClusterSpeedSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern void Hu3DMotionClusterTimeSet(HU3DMODELID modelId, s16 clusterNo, float time);
uint32_t Mp7Thunk_Hu3DMotionClusterTimeSet(RARGS)
{
    Hu3DMotionClusterTimeSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern float Hu3DMotionShapeTimeGet(s16 mdlId);
uint32_t Mp7Thunk_Hu3DMotionShapeTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionShapeTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Hu3DParManLayerSet(s16 parManId, s16 layer);
uint32_t Mp7Thunk_Hu3DParManLayerSet(RARGS)
{
    Hu3DParManLayerSet((s16)a3, (s16)a4);
    return 0u;
}

extern void Hu3DShadowColSet(u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_Hu3DShadowColSet(RARGS)
{
    Hu3DShadowColSet((u8)a3, (u8)a4, (u8)a5);
    return 0u;
}

uint32_t Mp7Thunk_Hu3DShadowMultiColSet(RARGS) { Hu3DShadowMultiColSet((u8)a3, (u8)a4, (u8)a5, (s32)a6); return 0u; }

uint32_t Mp7Thunk_Hu3DShadowMultiCreate(RARGS) { Hu3DShadowMultiCreate((float)b1, (float)b2, (float)b3, (s32)a3); return 0u; }

uint32_t Mp7Thunk_Hu3DShadowMultiPosSet(RARGS) { HuVecF p, u, t; if (a3) PpcReadVec(a3, &p); if (a4) PpcReadVec(a4, &u); if (a5) PpcReadVec(a5, &t); Hu3DShadowMultiPosSet(a3 ? &p : NULL, a4 ? &u : NULL, a5 ? &t : NULL, (s32)a6); return 0u; }

uint32_t Mp7Thunk_Hu3DShadowMultiTPLvlSet(RARGS) { Hu3DShadowMultiTPLvlSet((float)b1, (s32)a3); return 0u; }

extern int HuAudFXPlayPan(int seId, s16 pan);
uint32_t Mp7Thunk_HuAudFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)HuAudFXPlayPan((int)a3, (s16)a4);
    return res_;
}

extern void HuAudSStreamPauseFadeOut(s32 streamId, s32 speed);
uint32_t Mp7Thunk_HuAudSStreamPauseFadeOut(RARGS)
{
    HuAudSStreamPauseFadeOut((s32)a3, (s32)a4);
    return 0u;
}

extern void HuSprGrpAttrReset(HUSPRGRPID gid, u32 attr);
uint32_t Mp7Thunk_HuSprGrpAttrReset(RARGS)
{
    HuSprGrpAttrReset((HUSPRGRPID)a3, (u32)a4);
    return 0u;
}

extern void HuSprGrpAttrSet(HUSPRGRPID gid, u32 attr);
uint32_t Mp7Thunk_HuSprGrpAttrSet(RARGS)
{
    HuSprGrpAttrSet((HUSPRGRPID)a3, (u32)a4);
    return 0u;
}

extern void MgActorAltColSet(void);
uint32_t Mp7Thunk_MgActorAltColSet(RARGS)
{
    MgActorAltColSet();
    return 0u;
}

extern void MgActorColAttrReset(MGACTOR *actorP, u32 mask);
uint32_t Mp7Thunk_MgActorColAttrReset(RARGS)
{
    MgActorColAttrReset(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorColAttrSet(MGACTOR *actorP, u32 mask);
uint32_t Mp7Thunk_MgActorColAttrSet(RARGS)
{
    MgActorColAttrSet(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgActorColCodeSet(MGACTOR *actorP, u32 *code);
uint32_t Mp7Thunk_MgActorColCodeSet(RARGS)
{
    uint32_t ia_1 = a4; u32 iv_1 = ia_1 ? (u32)PpcLwz(ia_1) : 0;
    uint32_t res_ = (uint32_t)(BOOL)MgActorColCodeSet(PpcEraActorToNative(a3), (ia_1 ? &iv_1 : NULL));
    if (ia_1) PpcStw(ia_1, (uint32_t)iv_1);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgActorColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp7Thunk_MgActorColMapAttrParamGet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    MgActorColMapAttrParamGet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

extern void MgActorColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp7Thunk_MgActorColMapAttrParamSet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    MgActorColMapAttrParamSet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

uint32_t Mp7Thunk_MgActorColMapInit(RARGS) {
    HU3DMODELID mdls[64];
    s16 num = (s16)a4;
    int i;
    if (num > 64) num = 64;
    for (i = 0; i < num; i++) mdls[i] = a3 ? (s16)PpcLha(a3 + (uint32_t)i * 2u) : -1;
    MgActorColMapInit(a3 ? mdls : NULL, num, (int)a5);
    return 0u;
}

extern void MgActorColMapMaskSet(int mdlNo, u32 mask);
uint32_t Mp7Thunk_MgActorColMapMaskSet(RARGS)
{
    MgActorColMapMaskSet((int)a3, (u32)a4);
    return 0u;
}

uint32_t Mp7Thunk_MgActorColMapPolyGet(RARGS) {
    Vec p1, p2;
    MGACTOR_COLMAP_POLY poly;
    BOOL ok;
    PpcReadVec(a3, &p1);
    PpcReadVec(a4, &p2);
    memset(&poly, 0, sizeof(poly));
    ok = MgActorColMapPolyGet((HuVecF *)&p1, (HuVecF *)&p2, a5, &poly);
    if (a6) {
        PpcWriteVec(a6 + 0x00u, (const Vec *)&poly.pos);
        PpcStw(a6 + 0x0Cu, poly.code);
        PpcStw(a6 + 0x10u, (uint32_t)poly.mdlNo);
        PpcStw(a6 + 0x14u, PpcHsfObjFromNative(poly.obj));
        PpcStw(a6 + 0x18u, (uint32_t)poly.triNo);
    }
    return (uint32_t)ok;
}

extern void MgActorColMaskSet(MGACTOR *actorP, u32 mask);
uint32_t Mp7Thunk_MgActorColMaskSet(RARGS)
{
    MgActorColMaskSet(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgActorColNormalSet(MGACTOR *actorP, HuVecF *normal);
uint32_t Mp7Thunk_MgActorColNormalSet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t res_ = (uint32_t)(BOOL)MgActorColNormalSet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return res_;
}

uint32_t Mp7Thunk_MgActorCreate(RARGS) {
    MGACTOR_PARAM p;
    PpcReadActorParam(a3, &p);
    return PpcEraActorFromNative(MgActorCreate(&p, (int)a4));
}

extern void MgActorExec(void);
uint32_t Mp7Thunk_MgActorExec(RARGS)
{
    MgActorExec();
    return 0u;
}

extern void MgActorGravitySet(MGACTOR *actorP, float gravity);
uint32_t Mp7Thunk_MgActorGravitySet(RARGS)
{
    MgActorGravitySet(PpcEraActorToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgActorModeSet(MGACTOR *actorP, u32 *colMesh);
uint32_t Mp7Thunk_MgActorModeSet(RARGS)
{
    uint32_t ia_1 = a4; u32 iv_1 = ia_1 ? (u32)PpcLwz(ia_1) : 0;
    uint32_t res_ = (uint32_t)(BOOL)MgActorModeSet(PpcEraActorToNative(a3), (ia_1 ? &iv_1 : NULL));
    if (ia_1) PpcStw(ia_1, (uint32_t)iv_1);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern OMOBJMAN * MgActorObjectSetup(void);
uint32_t Mp7Thunk_MgActorObjectSetup(RARGS)
{
    HUPROCESS *res_ = MgActorObjectSetup();
    return PpcProcFromNative(res_);
}

extern void MgActorPosGet(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp7Thunk_MgActorPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosGet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosSet(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp7Thunk_MgActorPosSet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosSet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosSetHit(MGPLAYER *playerP, HuVecF *pos);
uint32_t Mp7Thunk_MgActorPosSetHit(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosSetHit(PpcEraPlayerToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosSetRaw(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp7Thunk_MgActorPosSetRaw(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosSetRaw(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorRotYGet(MGACTOR *actorP, float *rotY);
uint32_t Mp7Thunk_MgActorRotYGet(RARGS)
{
    uint32_t fa_1 = a4; float fv_1 = fa_1 ? (float)PpcLfs(fa_1) : 0.0f;
    MgActorRotYGet(PpcEraActorToNative(a3), (fa_1 ? &fv_1 : NULL));
    if (fa_1) PpcStfs(fa_1, fv_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorRotYSet(MGACTOR *actorP, float rotY);
uint32_t Mp7Thunk_MgActorRotYSet(RARGS)
{
    MgActorRotYSet(PpcEraActorToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp7Thunk_MgActorVecChase(RARGS) {
    Vec v; PpcReadVec(a4, &v);
    uint32_t res = (uint32_t)MgActorVecChase(PpcEraPlayerToNative(a3), a4 ? (HuVecF *)&v : NULL, (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return res;
}

extern BOOL MgActorVecChaseAlways(MGACTOR *actorP, HuVecF *pos, float velZ, float radius);
uint32_t Mp7Thunk_MgActorVecChaseAlways(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t res_ = (uint32_t)(BOOL)MgActorVecChaseAlways(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL), (float)b1, (float)b2);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgActorVelSet(MGACTOR *actorP, HuVecF *vel);
uint32_t Mp7Thunk_MgActorVelSet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorVelSet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorVelYSet(MGACTOR *actorP, float velY);
uint32_t Mp7Thunk_MgActorVelYSet(RARGS)
{
    MgActorVelYSet(PpcEraActorToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern u16 MgPlayerAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerAttrReset(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerAttrReset(RARGS)
{
    MgPlayerAttrReset(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerAttrSet(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerAttrSet(RARGS)
{
    MgPlayerAttrSet(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern u16 MgPlayerColAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerColAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerColAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerColAttrSet(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerColAttrSet(RARGS)
{
    MgPlayerColAttrSet(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerColDisable(MGACTOR *actorP);
uint32_t Mp7Thunk_MgPlayerColDisable(RARGS)
{
    MgPlayerColDisable(PpcEraActorToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerComStkOff(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerComStkOff(RARGS)
{
    MgPlayerComStkOff(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgPlayerComStkOn(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerComStkOn(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerComStkOn(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

uint32_t Mp7Thunk_MgPlayerCreate(RARGS) {
    MGACTOR_PARAM p;
    unsigned int mots[16];
    int i;
    PpcReadActorParam(a4, &p);
    memset(mots, 0, sizeof(mots));
    if (a8) {
        for (i = 0; i < 16; i++) {
            mots[i] = PpcLwz(a8 + (uint32_t)i * 4u);
            if (mots[i] == 0 || mots[i] == 0xFFFFFFFFu) break;
        }
    }
    return PpcEraPlayerFromNative(MgPlayerCreate((s16)a3, a4 ? &p : NULL, (s16)a5, (s16)a6, a7, a8 ? mots : NULL));
}

extern void MgPlayerDespawn(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerDespawn(RARGS)
{
    MgPlayerDespawn(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerDespawnSet(MGACTOR *actorP);
uint32_t Mp7Thunk_MgPlayerDespawnSet(RARGS)
{
    MgPlayerDespawnSet(PpcEraActorToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgPlayerHitModeSet(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerHitModeSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerHitModeSet(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern u16 MgPlayerModeAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerModeAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerModeAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerModeAttrReset(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerModeAttrReset(RARGS)
{
    MgPlayerModeAttrReset(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerModeAttrSet(MGPLAYER *playerP, u16 attr);
uint32_t Mp7Thunk_MgPlayerModeAttrSet(RARGS)
{
    MgPlayerModeAttrSet(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp7Thunk_MgPlayerModeFuncSet(RARGS) {
    MGPLAYER *pl = PpcEraPlayerToNative(a3);
    MGPLAYER_MODE_FUNC tbl[MGPLAYER_MODE_MAX];
    int i, pSlot = 1;
    if (!pl || !a4) return 0u;
    for (i = 1; i < ERA_PLAYER_MAX; i++) if (s_eraPlayers[i] == pl) { pSlot = i; break; }
    for (i = 0; i < MGPLAYER_MODE_MAX; i++) {
        uint32_t h = PpcLwz(a4 + (uint32_t)i * 4u);
        s_pModeHandles[pSlot][i] = h;
        tbl[i] = h ? s_pModeTrampTbl[i] : NULL;
    }
    MgPlayerModeFuncSet(pl, tbl);
    return 0u;
}

extern BOOL MgPlayerModeSet(MGPLAYER *playerP, int mode);
uint32_t Mp7Thunk_MgPlayerModeSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerModeSet(PpcEraPlayerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerPadSet(MGPLAYER *playerP, int stkX, int stkY, int btnDown, int btn);
uint32_t Mp7Thunk_MgPlayerPadSet(RARGS)
{
    MgPlayerPadSet(PpcEraPlayerToNative(a3), (int)a4, (int)a5, (int)a6, (int)a7);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerSpawn(MGPLAYER *playerP, HuVecF *pos);
uint32_t Mp7Thunk_MgPlayerSpawn(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgPlayerSpawn(PpcEraPlayerToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerSpawnSet(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp7Thunk_MgPlayerSpawnSet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgPlayerSpawnSet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgPlayerStunSet(MGPLAYER *playerP, int stunType, float angle, int maxTime);
uint32_t Mp7Thunk_MgPlayerStunSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerStunSet(PpcEraPlayerToNative(a3), (int)a4, (float)b1, (int)a5);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerVibrateCreate(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerVibrateCreate(RARGS)
{
    MgPlayerVibrateCreate(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerVibrateKill(MGPLAYER *playerP);
uint32_t Mp7Thunk_MgPlayerVibrateKill(RARGS)
{
    MgPlayerVibrateKill(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreBoxCharColorSet(HUSPRGRPID gid, s16 team);
uint32_t Mp7Thunk_MgScoreBoxCharColorSet(RARGS)
{
    MgScoreBoxCharColorSet((HUSPRGRPID)a3, (s16)a4);
    return 0u;
}

extern void MgScoreBoxColorSet(HUSPRGRPID gid, u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_MgScoreBoxColorSet(RARGS)
{
    MgScoreBoxColorSet((HUSPRGRPID)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

extern HUSPRGRPID MgScoreBoxCreate(s16 sizeX, s16 sizeY);
uint32_t Mp7Thunk_MgScoreBoxCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HUSPRGRPID)MgScoreBoxCreate((s16)a3, (s16)a4);
    return res_;
}

extern HUSPRGRPID MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
uint32_t Mp7Thunk_MgScoreBoxCreateChar(RARGS)
{
    uint32_t res_ = (uint32_t)(HUSPRGRPID)MgScoreBoxCreateChar((s16)a3, (s16)a4, (s16)a5);
    return res_;
}

extern HUSPRGRPID MgScoreBoxCreateCharMulti(s16 sizeX, s16 sizeY, s16 num, u8 *charNo);
uint32_t Mp7Thunk_MgScoreBoxCreateCharMulti(RARGS)
{
    uint32_t a_3 = a6;
    uint32_t res_ = (uint32_t)(HUSPRGRPID)MgScoreBoxCreateCharMulti((s16)a3, (s16)a4, (s16)a5, (a_3 ? (u8 *)PpcMemPtr(a_3, 4) : NULL));
    return res_;
}

extern void MgScoreBoxDispSet(HUSPRGRPID gid, BOOL disp);
uint32_t Mp7Thunk_MgScoreBoxDispSet(RARGS)
{
    MgScoreBoxDispSet((HUSPRGRPID)a3, (BOOL)a4);
    return 0u;
}

extern void MgScoreBoxKill(HUSPRGRPID gid);
uint32_t Mp7Thunk_MgScoreBoxKill(RARGS)
{
    MgScoreBoxKill((HUSPRGRPID)a3);
    return 0u;
}

extern void MgScoreBoxPosSet(HUSPRGRPID gid, float posX, float posY);
uint32_t Mp7Thunk_MgScoreBoxPosSet(RARGS)
{
    MgScoreBoxPosSet((HUSPRGRPID)a3, (float)b1, (float)b2);
    return 0u;
}

extern void MgScoreBoxTPLvlSet(HUSPRGRPID gid, float tpLvl);
uint32_t Mp7Thunk_MgScoreBoxTPLvlSet(RARGS)
{
    MgScoreBoxTPLvlSet((HUSPRGRPID)a3, (float)b1);
    return 0u;
}

extern void MgScoreColorSet(MGSCORE *score, u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_MgScoreColorSet(RARGS)
{
    MgScoreColorSet(PpcEraScoreToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern MGSCORE * MgScoreCreate(int digitFile, int unitFile, BOOL dispLeadZeroF);
uint32_t Mp7Thunk_MgScoreCreate(RARGS)
{
    MGSCORE *res_ = MgScoreCreate((int)a3, (int)a4, (BOOL)a5);
    return PpcEraScoreFromNative(res_);
}

extern void MgScoreDigitNumSet(MGSCORE *score, int digitNum);
uint32_t Mp7Thunk_MgScoreDigitNumSet(RARGS)
{
    MgScoreDigitNumSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDigitScaleSet(MGSCORE *score, float scaleX, float scaleY);
uint32_t Mp7Thunk_MgScoreDigitScaleSet(RARGS)
{
    MgScoreDigitScaleSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDigitWidthSet(MGSCORE *score, float digitW);
uint32_t Mp7Thunk_MgScoreDigitWidthSet(RARGS)
{
    MgScoreDigitWidthSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDispOff(MGSCORE *score);
uint32_t Mp7Thunk_MgScoreDispOff(RARGS)
{
    MgScoreDispOff(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDispOn(MGSCORE *score);
uint32_t Mp7Thunk_MgScoreDispOn(RARGS)
{
    MgScoreDispOn(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern MGSCORE * MgScoreInit(int digitFile);
uint32_t Mp7Thunk_MgScoreInit(RARGS)
{
    MGSCORE *res_ = MgScoreInit((int)a3);
    return PpcEraScoreFromNative(res_);
}

extern void MgScoreKill(MGSCORE *score);
uint32_t Mp7Thunk_MgScoreKill(RARGS)
{
    MgScoreKill(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScorePosSet(MGSCORE *score, float posX, float posY);
uint32_t Mp7Thunk_MgScorePosSet(RARGS)
{
    MgScorePosSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScorePriSet(MGSCORE *score, s16 arg1);
uint32_t Mp7Thunk_MgScorePriSet(RARGS)
{
    MgScorePriSet(PpcEraScoreToNative(a3), (s16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreScaleSet(MGSCORE *score, float scaleX, float scaleY);
uint32_t Mp7Thunk_MgScoreScaleSet(RARGS)
{
    MgScoreScaleSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreSpeedSet(MGSCORE *score, int speed);
uint32_t Mp7Thunk_MgScoreSpeedSet(RARGS)
{
    MgScoreSpeedSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreTPLvlSet(MGSCORE *score, float tpLvl);
uint32_t Mp7Thunk_MgScoreTPLvlSet(RARGS)
{
    MgScoreTPLvlSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreUnitSet(MGSCORE *score, s16 bank);
uint32_t Mp7Thunk_MgScoreUnitSet(RARGS)
{
    MgScoreUnitSet(PpcEraScoreToNative(a3), (s16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreValueIntSet(MGSCORE *score, int value);
uint32_t Mp7Thunk_MgScoreValueIntSet(RARGS)
{
    MgScoreValueIntSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreValueNowSet(MGSCORE *score, int value);
uint32_t Mp7Thunk_MgScoreValueNowSet(RARGS)
{
    MgScoreValueNowSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp7Thunk_MgScoreValueSet(RARGS) {
    MgScoreValueSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp7Thunk_MgSeqCreate(RARGS) {
    MGSEQ_PARAM p;
    PpcReadSeqParam(a3, &p);
    MgSeqCreate(&p);
    return 0u;
}

extern u16 MgSeqDrawSet();
uint32_t Mp7Thunk_MgSeqDrawSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqDrawSet();
    return res_;
}

extern u32 MgSeqFrameNoGet();
uint32_t Mp7Thunk_MgSeqFrameNoGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqFrameNoGet();
    return res_;
}

extern void MgSeqFrameNoSet(u32 frameNo);
uint32_t Mp7Thunk_MgSeqFrameNoSet(RARGS)
{
    MgSeqFrameNoSet((u32)a3);
    return 0u;
}

extern u16 MgSeqModeChangeOff();
uint32_t Mp7Thunk_MgSeqModeChangeOff(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqModeChangeOff();
    return res_;
}

extern u16 MgSeqModeChangeOn();
uint32_t Mp7Thunk_MgSeqModeChangeOn(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqModeChangeOn();
    return res_;
}

extern u32 MgSeqModeGet(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
uint32_t Mp7Thunk_MgSeqModeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeGet((u32)a3, (u32)a4, (u32)a5, (u32)a6, (u32)a7, (u32)a8, (u32)a9, (u32)a10, (u32)PpcLwz(g_ppcCallSp + 8u), (u32)PpcLwz(g_ppcCallSp + 12u), (u32)PpcLwz(g_ppcCallSp + 16u), (u32)PpcLwz(g_ppcCallSp + 20u), (u32)PpcLwz(g_ppcCallSp + 24u), (u32)PpcLwz(g_ppcCallSp + 28u), (u32)PpcLwz(g_ppcCallSp + 32u), (u32)PpcLwz(g_ppcCallSp + 36u));
    return res_;
}

uint32_t Mp7Thunk_MgSeqModeHookAdd(RARGS) {
    return MgSeqModeHookAdd((s16)a3, PpcAllocSeqHook(a4));
}

extern u32 MgSeqModeNext();
uint32_t Mp7Thunk_MgSeqModeNext(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeNext();
    return res_;
}

extern u32 MgSeqModeSet(u32 mode);
uint32_t Mp7Thunk_MgSeqModeSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeSet((u32)a3);
    return res_;
}

extern void MgSeqRecordSet(int recordVal);
uint32_t Mp7Thunk_MgSeqRecordSet(RARGS)
{
    MgSeqRecordSet((int)a3);
    return 0u;
}

extern GAMEMESID MgSeqTimerGMesIDGet(void);
uint32_t Mp7Thunk_MgSeqTimerGMesIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(GAMEMESID)MgSeqTimerGMesIDGet();
    return res_;
}

extern s32 MgSeqTimerValueGet();
uint32_t Mp7Thunk_MgSeqTimerValueGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)MgSeqTimerValueGet();
    return res_;
}

extern u16 MgSeqWinSet(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
uint32_t Mp7Thunk_MgSeqWinSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqWinSet((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern void MgTimerBackColorSet(MGTIMER *timer, u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_MgTimerBackColorSet(RARGS)
{
    MgTimerBackColorSet(PpcEraTimerToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerColorSet(MGTIMER *timer, u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_MgTimerColorSet(RARGS)
{
    MgTimerColorSet(PpcEraTimerToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern MGTIMER* MgTimerCreate(int type);
uint32_t Mp7Thunk_MgTimerCreate(RARGS)
{
    MGTIMER *res_ = MgTimerCreate((int)a3);
    return PpcEraTimerFromNative(res_);
}

extern BOOL MgTimerDoneCheck(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerDoneCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgTimerDoneCheck(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgTimerKill(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerKill(RARGS)
{
    MgTimerKill(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerModeOffSet(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerModeOffSet(RARGS)
{
    MgTimerModeOffSet(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerModeOnSet(MGTIMER* timer, int offType);
uint32_t Mp7Thunk_MgTimerModeOnSet(RARGS)
{
    MgTimerModeOnSet(PpcEraTimerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerParamSet(MGTIMER* timer, int maxTime, int endTime, int recordTime);
uint32_t Mp7Thunk_MgTimerParamSet(RARGS)
{
    MgTimerParamSet(PpcEraTimerToNative(a3), (int)a4, (int)a5, (int)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerPosSet(MGTIMER* timer, float posX, float posY);
uint32_t Mp7Thunk_MgTimerPosSet(RARGS)
{
    MgTimerPosSet(PpcEraTimerToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerRecordDispOff(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerRecordDispOff(RARGS)
{
    MgTimerRecordDispOff(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerRecordDispOn(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerRecordDispOn(RARGS)
{
    MgTimerRecordDispOn(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerRecordSet(MGTIMER* timer, int recordTime);
uint32_t Mp7Thunk_MgTimerRecordSet(RARGS)
{
    MgTimerRecordSet(PpcEraTimerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern int MgTimerValueGet(MGTIMER* timer);
uint32_t Mp7Thunk_MgTimerValueGet(RARGS)
{
    uint32_t res_ = (uint32_t)(int)MgTimerValueGet(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void Mp7CameraCreate(s32 camBit);
uint32_t Mp7Thunk_Mp7CameraCreate(RARGS)
{
    Mp7CameraCreate((s32)a3);
    return 0u;
}

extern void Mp7CameraPosGet(s16 camBit, HuVecF *pos, HuVecF *up, HuVecF *target);
uint32_t Mp7Thunk_Mp7CameraPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    uint32_t va_3 = a6;
    Vec vec_3; PpcReadVec(va_3, &vec_3);
    Mp7CameraPosGet((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL), (va_2 ? (HuVecF *)&vec_2 : NULL), (va_3 ? (HuVecF *)&vec_3 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (va_2) PpcWriteVec(va_2, &vec_2);
    if (va_3) PpcWriteVec(va_3, &vec_3);
    return 0u;
}

extern HU3DMODELID Mp7CharModelCreate(s16 charNo, s16 model);
uint32_t Mp7Thunk_Mp7CharModelCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Mp7CharModelCreate((s16)a3, (s16)a4);
    return res_;
}

extern HU3DMOTID Mp7CharMotionCreate(s16 charNo, u32 dataNum);
uint32_t Mp7Thunk_Mp7CharMotionCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMOTID)Mp7CharMotionCreate((s16)a3, (u32)a4);
    return res_;
}

extern s16 Mp7EspEntry(u32 dataNum, s16 prio, s16 bank);
uint32_t Mp7Thunk_Mp7EspEntry(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp7EspEntry((u32)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp7HuAudBGMPlay(s32 musId);
uint32_t Mp7Thunk_Mp7HuAudBGMPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7HuAudBGMPlay((s32)a3);
    return res_;
}

extern int Mp7HuAudFXPlay(int seId);
uint32_t Mp7Thunk_Mp7HuAudFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp7HuAudFXPlay((int)a3);
    return res_;
}

extern int Mp7HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
uint32_t Mp7Thunk_Mp7HuAudFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp7HuAudFXPlayVolPan((int)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp7HuAudSStreamPlay(s16 streamId);
uint32_t Mp7Thunk_Mp7HuAudSStreamPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7HuAudSStreamPlay((s16)a3);
    return res_;
}

extern void Mp7HuAudSndGrpSet(s16 grpId);
uint32_t Mp7Thunk_Mp7HuAudSndGrpSet(RARGS)
{
    Mp7HuAudSndGrpSet((s16)a3);
    return 0u;
}

extern void Mp7ModelPosGet(s16 mdlId, HuVecF *pos);
uint32_t Mp7Thunk_Mp7ModelPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp7ModelPosGet((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Mp7ModelRotGet(s16 mdlId, HuVecF *rot);
uint32_t Mp7Thunk_Mp7ModelRotGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp7ModelRotGet((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern s32 Mp7MotionEndCheck(s16 modelId);
uint32_t Mp7Thunk_Mp7MotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7MotionEndCheck((s16)a3);
    return res_;
}

extern s32 Mp7MotionKill(s16 motId);
uint32_t Mp7Thunk_Mp7MotionKill(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7MotionKill((s16)a3);
    return res_;
}

extern void Mp7MotionSet(s16 mdlId, s16 motId);
uint32_t Mp7Thunk_Mp7MotionSet(RARGS)
{
    Mp7MotionSet((s16)a3, (s16)a4);
    return 0u;
}

extern void Mp7ParticleColSet(HU3DMODELID modelId, u8 r, u8 g, u8 b);
uint32_t Mp7Thunk_Mp7ParticleColSet(RARGS)
{
    Mp7ParticleColSet((HU3DMODELID)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

extern HU3DMODELID Mp7ParticleCreate(ANIMDATA *anim, s16 maxCnt);
uint32_t Mp7Thunk_Mp7ParticleCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Mp7ParticleCreate(PpcAnimToNative(a3), (s16)a4);
    return res_;
}

extern void Mp7ParticleScaleSet(HU3DMODELID modelId, float scale);
uint32_t Mp7Thunk_Mp7ParticleScaleSet(RARGS)
{
    Mp7ParticleScaleSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Mp7ParticleTPLvlSet(HU3DMODELID modelId, float tpLvl);
uint32_t Mp7Thunk_Mp7ParticleTPLvlSet(RARGS)
{
    Mp7ParticleTPLvlSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Mp7ParticleZRotSet(HU3DMODELID modelId, float zRot);
uint32_t Mp7Thunk_Mp7ParticleZRotSet(RARGS)
{
    Mp7ParticleZRotSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern s32 Mp7WipeCheckEnd(void);
uint32_t Mp7Thunk_Mp7WipeCheckEnd(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7WipeCheckEnd();
    return res_;
}

extern s32 _CharFXPlay(s16 charNo, s32 seId, u8 flag);
uint32_t Mp7Thunk__CharFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)_CharFXPlay((s16)a3, (s32)a4, (u8)a5);
    return res_;
}

extern void __msl_assertion_failed(const char *cond, const char *file, const char *func, int line);
uint32_t Mp7Thunk___msl_assertion_failed(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t a_1 = a4;
    uint32_t a_2 = a5;
    __msl_assertion_failed((a_0 ? (const char *)PpcMemPtr(a_0, 4) : NULL), (a_1 ? (const char *)PpcMemPtr(a_1, 4) : NULL), (a_2 ? (const char *)PpcMemPtr(a_2, 4) : NULL), (int)a6);
    return 0u;
}

extern double exp(double x);
uint32_t Mp7Thunk_exp(RARGS)
{
    double res_ = (double)exp(b1);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void fn_800821B0(void);
uint32_t Mp7Thunk_fn_800821B0(RARGS)
{
    fn_800821B0();
    return 0u;
}

extern void fn_800F6464(void);
uint32_t Mp7Thunk_fn_800F6464(RARGS)
{
    fn_800F6464();
    return 0u;
}

extern BOOL omCameraViewCheck(u32 cameraBit);
uint32_t Mp7Thunk_omCameraViewCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)omCameraViewCheck((u32)a3);
    return res_;
}

extern s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp7Thunk_omCameraViewMove(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMove((cva_0 ? &cv_0 : NULL), (s32)a4, (s16)a5);
    return res_;
}

extern s16 omCameraViewMoveMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp7Thunk_omCameraViewMoveMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveMulti((u32)a3, (cva_1 ? &cv_1 : NULL), (s32)a5, (s16)a6);
    return res_;
}

extern void omCameraViewSet(OMCAMERAVIEW *view);
uint32_t Mp7Thunk_omCameraViewSet(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    omCameraViewSet((cva_0 ? &cv_0 : NULL));
    return 0u;
}

extern void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
uint32_t Mp7Thunk_omCameraViewSetMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    omCameraViewSetMulti((s16)a3, (cva_1 ? &cv_1 : NULL));
    return 0u;
}
