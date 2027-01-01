/* Auto-generated MP5 64-bit PPC thunks & GwPlayer/MGACTOR shadows */
#define MP5_NO_REDIRECT
#include "mp5/mp5compat.h"
#include "game/msm.h"
#include "port/ppc_thunks.h"
#include <math.h>
#include <string.h>

extern void Hu3DMotionTimingHookSet(HU3DMODELID modelId, void (*timingHook)(HU3DMODELID, HU3DMOTID, BOOL));
extern HUPROCESS *Mp5PrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra, HUPROCESS *parent);
extern HUPROCESS *Mp5PrcCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra);
extern HUPROCESS *Mp5InitObjMan(s16 maxObj, s32 prio);
extern void Mp5GameSysInit(HUPROCESS *objman);
extern void Mp5OvlReturnEx(s16 level, s16 changeHis);
extern void Mp5OvlReturn(s16 level);
extern void Mp5WinMesMaxSizeGet(s16 num, HuVec2f *maxSize, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5);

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
    PpcWriteVec(addr + 0x20u, (const Vec *)&a->vel);
    PpcWriteVec(addr + 0x2Cu, (const Vec *)&a->pos);
    PpcWriteVec(addr + 0x38u, (const Vec *)&a->moveDir);
    PpcWriteVec(addr + 0x44u, (const Vec *)&a->colNorm);
    PpcWriteVec(addr + 0x50u, (const Vec *)&a->forceA);
    PpcWriteVec(addr + 0x5Cu, (const Vec *)&a->forceB);
    PpcStfs(addr + 0x68u, a->rotY);
    PpcStfs(addr + 0x6Cu, a->gravity);
    PpcStfs(addr + 0x70u, a->velY);
    PpcStfs(addr + 0x74u, a->terminalVelY);
    PpcSth(addr + 0x78u, a->colMesh);
    PpcStw(addr + 0x7Cu, PpcHsfObjFromNative(a->colObj));
    PpcSth(addr + 0x80u, (uint16_t)a->colFace);
    PpcStw(addr + 0x84u, a->colGroundAttr);
    PpcStw(addr + 0x88u, (uint32_t)a->correctHookParam);

}

static void PpcEraActorSyncFromPpc(MGACTOR *a, uint32_t addr) {
    if (!a || !addr) return;

    a->attr = (u8)PpcLbz(addr + 0x08u);
    a->param = (int)PpcLwz(addr + 0x0Cu);
    a->type = (int)PpcLwz(addr + 0x10u);
    PpcReadVec(addr + 0x20u, (Vec *)&a->vel);
    PpcReadVec(addr + 0x2Cu, (Vec *)&a->pos);
    a->rotY = (float)PpcLfs(addr + 0x68u);
    a->gravity = (float)PpcLfs(addr + 0x6Cu);
    a->velY = (float)PpcLfs(addr + 0x70u);
    a->terminalVelY = (float)PpcLfs(addr + 0x74u);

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
    PpcSth(addr + 0x44u, (uint16_t)s->grpId);
    PpcSth(addr + 0x46u, (uint16_t)s->prio);
    PpcStw(addr + 0x48u, (uint32_t)s->dispF);
    PpcStw(addr + 0x4Cu, (uint32_t)s->validF);
    PpcStw(addr + 0x50u, (uint32_t)s->dispLeadZeroF);
    PpcStw(addr + 0x54u, PpcAnimFromNative(s->digitAnim));
    PpcStw(addr + 0x58u, PpcProcFromNative(s->proc));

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

void Mp5PpcSyncToPpc(void)
{
    int i, j;
    for (i = 0; i < 4; i++) {
        uint32_t ca = PPC_ADDR_GwPlayerConf + (uint32_t)i * 0x0Au;
        uint32_t pa = PPC_ADDR_GwPlayer + (uint32_t)i * 0x108u;
        uint16_t bf0 = (uint16_t)(((GwPlayer[i].dif & 3u) << 14) | ((GwPlayer[i].comF & 1u) << 13) |
                       ((GwPlayer[i].charNo & 15u) << 9) | ((GwPlayer[i].field3 & 3u) << 7) |
                       ((GwPlayer[i].deadF & 1u) << 6) | (GwPlayer[i].saiMode & 63u));
        uint8_t bf2 = (uint8_t)(((GwPlayer[i].grp & 1u) << 7) | ((GwPlayer[i].storySkipEventF & 1u) << 6) |
                       ((GwPlayer[i].playerNo & 3u) << 4));
        PpcSth(ca + 0x00u, (uint16_t)GwPlayerConf[i].charNo);
        PpcSth(ca + 0x02u, (uint16_t)GwPlayerConf[i].padNo);
        PpcSth(ca + 0x04u, (uint16_t)GwPlayerConf[i].dif);
        PpcSth(ca + 0x06u, (uint16_t)GwPlayerConf[i].grp);
        PpcSth(ca + 0x08u, (uint16_t)GwPlayerConf[i].type);

        PpcSth(pa + 0x00u, bf0);
        PpcStb(pa + 0x02u, bf2);
        PpcStb(pa + 0x03u, (uint8_t)GwPlayer[i].handicap);
        PpcStb(pa + 0x04u, (uint8_t)GwPlayer[i].padNo);
        PpcStb(pa + 0x05u, (uint8_t)GwPlayer[i].capsule[0]);
        PpcStb(pa + 0x06u, (uint8_t)GwPlayer[i].capsule[1]);
        PpcStb(pa + 0x07u, (uint8_t)GwPlayer[i].capsule[2]);
        PpcSth(pa + 0x20u, (uint16_t)GwPlayer[i].coin);
        PpcSth(pa + 0x2Au, (uint16_t)GwPlayer[i].mgCoin);
        PpcSth(pa + 0x2Cu, (uint16_t)GwPlayer[i].mgCoinBonus);
        PpcStw(pa + 0x30u, (uint32_t)GwPlayer[i].mgScore);
        PpcSth(pa + 0x34u, (uint16_t)GwPlayer[i].star);
    }
    {
        uint8_t b0 = (uint8_t)(((GwSystem.partyF & 1u) << 7) | ((GwSystem.teamF & 1u) << 6));
        uint16_t b2 = (uint16_t)(((GwSystem.messSpeed & 3u) << 2));
        PpcStb(PPC_ADDR_GwSystem + 0x00u, b0);
        PpcStb(PPC_ADDR_GwSystem + 0x01u, GwSystem.storyDif);
        PpcSth(PPC_ADDR_GwSystem + 0x02u, b2);
        PpcStb(PPC_ADDR_GwSystem + 0x04u, GwSystem.turnNo);
        PpcStb(PPC_ADDR_GwSystem + 0x05u, GwSystem.turnMax);
        PpcSth(PPC_ADDR_GwSystem + 0x34u, GwSystem.mgNo);
    }
    {
        PpcStb(PPC_ADDR_GwCommon + 0x06u, GwCommon.languageNo);
        PpcStb(PPC_ADDR_GwCommon + 0x07u, GwCommon.soundOutputMode);
        PpcStb(PPC_ADDR_GwCommon + 0x08u, (uint8_t)GwCommon.rumbleF);
        for (i = 0; i < 12; i++) {
            PpcStw(PPC_ADDR_GwCommon + 0x38u + (uint32_t)i * 4u, GwCommon.mgRecord[i]);
        }
    }
    for (i = 0; i < 84; i++) {
        uint32_t ma = PPC_ADDR_mgDataTbl + (uint32_t)i * 0x50u;
        if (mgDataTbl[i].ovl == 0 && i > 0) break;
        PpcSth(ma + 0x00u, mgDataTbl[i].ovl);
        PpcStb(ma + 0x02u, mgDataTbl[i].type);
        PpcStb(ma + 0x03u, mgDataTbl[i].flag);
        PpcStb(ma + 0x04u, (uint8_t)mgDataTbl[i].recordNo);
        PpcStw(ma + 0x08u, mgDataTbl[i].nameMes);
        PpcStw(ma + 0x0Cu, mgDataTbl[i].dataDir);
        for (j = 0; j < 3; j++) PpcStw(ma + 0x10u + (uint32_t)j * 4u, mgDataTbl[i].instPic[j]);
        for (j = 0; j < 10; j++) PpcStw(ma + 0x28u + (uint32_t)j * 4u, ((const u32 *)mgDataTbl[i].instMes)[j]);
    }
    for (i = 0; i < (int)(sizeof(charDataDirTbl) / sizeof(unsigned int)); i++) {
        PpcStw(PPC_ADDR_charDataDirTbl + (uint32_t)i * 4u, (uint32_t)((const unsigned int *)charDataDirTbl)[i]);
    }
    PpcSth(PPC_ADDR_mgMatchMaxScore, (uint16_t)mgMatchMaxScore);
    PpcStw(PPC_ADDR_mgSubMode, (uint32_t)mgSubMode);
    PpcStw(PPC_ADDR_m562CtrlNo, (uint32_t)m562CtrlNo);
    PpcStw(PPC_ADDR_lbl_80288A28, (uint32_t)lbl_80288A28);
    PpcEraSyncActorsToPpc();
}

void Mp5PpcSyncFromPpc(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        uint32_t pa = PPC_ADDR_GwPlayer + (uint32_t)i * 0x108u;
        /* Check both +0x2A and +0x2C in case compiler padded masuNum bytes to 0x2C! */
        s16 c2a = (s16)PpcLha(pa + 0x2Au);
        s16 c2c = (s16)PpcLha(pa + 0x2Cu);
        s16 c2e = (s16)PpcLha(pa + 0x2Eu);
        if (c2c != 0 && GwPlayer[i].mgCoin == 0) {
            GwPlayer[i].mgCoin = c2c;
            GwPlayer[i].mgCoinBonus = c2e;
        } else {
            GwPlayer[i].mgCoin = c2a;
            GwPlayer[i].mgCoinBonus = c2c;
        }
        GwPlayer[i].mgScore = (s32)PpcLwz(pa + 0x30u);
    }
    mgSubMode = (int)PpcLwz(PPC_ADDR_mgSubMode);
    m562CtrlNo = (int)PpcLwz(PPC_ADDR_m562CtrlNo);
    PpcEraSyncActorsFromPpc();
}

void Mp5PpcRuntimeStart(void)
{
    PpcResetOverlayPools();
    PpcEraResetPools();
    PpcRegisterEraSync(Mp5PpcSyncToPpc, Mp5PpcSyncFromPpc);
    Mp5PpcSyncToPpc();
}


extern void ColKill(void);
uint32_t Mp5Thunk_ColKill(RARGS)
{
    ColKill();
    return 0u;
}

extern BOOL ColMapInitCheck(void);
uint32_t Mp5Thunk_ColMapInitCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)ColMapInitCheck();
    return res_;
}

extern u32 GWMgRecordGet(s32 recordNo);
uint32_t Mp5Thunk_GWMgRecordGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GWMgRecordGet((s32)a3);
    return res_;
}

extern void GWMgRecordSet(s32 recordNo, u32 value);
uint32_t Mp5Thunk_GWMgRecordSet(RARGS)
{
    GWMgRecordSet((s32)a3, (u32)a4);
    return 0u;
}

extern void GameMesClose(void);
uint32_t Mp5Thunk_GameMesClose(RARGS)
{
    GameMesClose();
    return 0u;
}

uint32_t Mp5Thunk_GameMesCreate(RARGS) {
    return (uint32_t)(int32_t)GameMesCreate((s16)a3, (int)a4, (int)a5, (int)a6, (int)a7, (int)a8);
}

extern void GameMesDispSet(GAMEMESID id, s16 mode, s16 value);
uint32_t Mp5Thunk_GameMesDispSet(RARGS)
{
    GameMesDispSet((GAMEMESID)a3, (s16)a4, (s16)a5);
    return 0u;
}

extern void GameMesKill(GAMEMESID id);
uint32_t Mp5Thunk_GameMesKill(RARGS)
{
    GameMesKill((GAMEMESID)a3);
    return 0u;
}

extern void GameMesPosSet(GAMEMESID id, float posX, float posY);
uint32_t Mp5Thunk_GameMesPosSet(RARGS)
{
    GameMesPosSet((GAMEMESID)a3, (float)b1, (float)b2);
    return 0u;
}

extern u8 GameMesStatGet(GAMEMESID id);
uint32_t Mp5Thunk_GameMesStatGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)GameMesStatGet((GAMEMESID)a3);
    return res_;
}

extern void Hu3DAmbColorSet(float r, float g, float b);
uint32_t Mp5Thunk_Hu3DAmbColorSet(RARGS)
{
    Hu3DAmbColorSet((float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *nearZ, float *farZ);
uint32_t Mp5Thunk_Hu3DCameraPerspectiveGet(RARGS)
{
    uint32_t fa_1 = a4; float fv_1 = fa_1 ? (float)PpcLfs(fa_1) : 0.0f;
    uint32_t fa_2 = a5; float fv_2 = fa_2 ? (float)PpcLfs(fa_2) : 0.0f;
    uint32_t fa_3 = a6; float fv_3 = fa_3 ? (float)PpcLfs(fa_3) : 0.0f;
    Hu3DCameraPerspectiveGet((int)a3, (fa_1 ? &fv_1 : NULL), (fa_2 ? &fv_2 : NULL), (fa_3 ? &fv_3 : NULL));
    if (fa_1) PpcStfs(fa_1, fv_1);
    if (fa_2) PpcStfs(fa_2, fv_2);
    if (fa_3) PpcStfs(fa_3, fv_3);
    return 0u;
}

extern void Hu3DCameraPosGet(int cameraBit, Vec *pos, Vec *up, Vec *target);
uint32_t Mp5Thunk_Hu3DCameraPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    uint32_t va_3 = a6;
    Vec vec_3; PpcReadVec(va_3, &vec_3);
    Hu3DCameraPosGet((int)a3, (va_1 ? (Vec *)&vec_1 : NULL), (va_2 ? (Vec *)&vec_2 : NULL), (va_3 ? (Vec *)&vec_3 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (va_2) PpcWriteVec(va_2, &vec_2);
    if (va_3) PpcWriteVec(va_3, &vec_3);
    return 0u;
}

extern s16 Hu3DGLightParamGet(HU3DLIGHTID lightId, Vec *pos, Vec *dir, GXColor *color);
uint32_t Mp5Thunk_Hu3DGLightParamGet(RARGS)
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

extern HU3DLIGHTID Hu3DModelLightIdGet(HU3DMODELID modelId, const char *objName);
uint32_t Mp5Thunk_Hu3DModelLightIdGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(HU3DLIGHTID)Hu3DModelLightIdGet((HU3DMODELID)a3, (a_1 ? (const char *)PpcMemPtr(a_1, 4) : NULL));
    return res_;
}

extern void Hu3DModelShadowMapObjReset(HU3DMODELID modelId);
uint32_t Mp5Thunk_Hu3DModelShadowMapObjReset(RARGS)
{
    Hu3DModelShadowMapObjReset((HU3DMODELID)a3);
    return 0u;
}

extern void Hu3DMotionAttrReset(HU3DMOTID motId, u16 attr);
uint32_t Mp5Thunk_Hu3DMotionAttrReset(RARGS)
{
    Hu3DMotionAttrReset((HU3DMOTID)a3, (u16)a4);
    return 0u;
}

extern void Hu3DMotionAttrSet(HU3DMOTID motId, u16 attr);
uint32_t Mp5Thunk_Hu3DMotionAttrSet(RARGS)
{
    Hu3DMotionAttrSet((HU3DMOTID)a3, (u16)a4);
    return 0u;
}

extern void Hu3DMotionClusterSpeedSet(HU3DMODELID modelId, s16 clusterNo, float speed);
uint32_t Mp5Thunk_Hu3DMotionClusterSpeedSet(RARGS)
{
    Hu3DMotionClusterSpeedSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern void Hu3DMotionClusterTimeSet(HU3DMODELID modelId, s16 clusterNo, float time);
uint32_t Mp5Thunk_Hu3DMotionClusterTimeSet(RARGS)
{
    Hu3DMotionClusterTimeSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern float Hu3DMotionOverlayMaxTimeGet(HU3DMODELID modelId);
uint32_t Mp5Thunk_Hu3DMotionOverlayMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionOverlayMaxTimeGet((HU3DMODELID)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Hu3DMotionShiftTimeSet(HU3DMODELID modelId, float time);
uint32_t Mp5Thunk_Hu3DMotionShiftTimeSet(RARGS)
{
    Hu3DMotionShiftTimeSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

static uint32_t s_timingHookHandles[8];
static HU3DMODELID s_timingHookModels[8];
static int s_timingHookNext = 0;
static void PpcEraTimingHookBridge(HU3DMODELID mdlId, HU3DMOTID motId, BOOL lagF) {
    int i;
    for (i = 0; i < 8; i++) {
        if (s_timingHookHandles[i] && s_timingHookModels[i] == mdlId) {
            PpcCallIndirect(s_timingHookHandles[i], (uint32_t)(int32_t)mdlId, (uint32_t)(int32_t)motId, (uint32_t)lagF, 0,0,0,0,0, 0,0,0,0,0,0,0,0);
            break;
        }
    }
}
uint32_t Mp5Thunk_Hu3DMotionTimingHookSet(RARGS) {
    int slot = (s_timingHookNext++) & 7;
    s_timingHookModels[slot] = (HU3DMODELID)a3;
    s_timingHookHandles[slot] = a4;
    Hu3DMotionTimingHookSet((HU3DMODELID)a3, a4 ? PpcEraTimingHookBridge : NULL);
    return 0u;
}

extern void Hu3DShadowColSet(u8 r, u8 g, u8 b);
uint32_t Mp5Thunk_Hu3DShadowColSet(RARGS)
{
    Hu3DShadowColSet((u8)a3, (u8)a4, (u8)a5);
    return 0u;
}

extern void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit);
uint32_t Mp5Thunk_Hu3DShadowMultiColSet(RARGS)
{
    Hu3DShadowMultiColSet((u8)a3, (u8)a4, (u8)a5, (s16)a6);
    return 0u;
}

extern void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s16 cameraBit);
uint32_t Mp5Thunk_Hu3DShadowMultiCreate(RARGS)
{
    Hu3DShadowMultiCreate((float)b1, (float)b2, (float)b3, (s16)a3);
    return 0u;
}

extern void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit);
uint32_t Mp5Thunk_Hu3DShadowMultiPosSet(RARGS)
{
    uint32_t va_0 = a3;
    Vec vec_0; PpcReadVec(va_0, &vec_0);
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Hu3DShadowMultiPosSet((va_0 ? (HuVecF *)&vec_0 : NULL), (va_1 ? (HuVecF *)&vec_1 : NULL), (va_2 ? (HuVecF *)&vec_2 : NULL), (s16)a6);
    if (va_0) PpcWriteVec(va_0, &vec_0);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern void Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit);
uint32_t Mp5Thunk_Hu3DShadowMultiSizeSet(RARGS)
{
    Hu3DShadowMultiSizeSet((u16)a3, (s16)a4);
    return 0u;
}

extern void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit);
uint32_t Mp5Thunk_Hu3DShadowMultiTPLvlSet(RARGS)
{
    Hu3DShadowMultiTPLvlSet((float)b1, (s16)a3);
    return 0u;
}

extern void Hu3DSubMotionReset(HU3DMODELID modelId);
uint32_t Mp5Thunk_Hu3DSubMotionReset(RARGS)
{
    Hu3DSubMotionReset((HU3DMODELID)a3);
    return 0u;
}

extern void Hu3DSubMotionSet(HU3DMODELID modelId, HU3DMOTID motId, float time);
uint32_t Mp5Thunk_Hu3DSubMotionSet(RARGS)
{
    Hu3DSubMotionSet((HU3DMODELID)a3, (HU3DMOTID)a4, (float)b1);
    return 0u;
}

extern void Hu3DSubMotionTimeSet(HU3DMODELID modelId, float time);
uint32_t Mp5Thunk_Hu3DSubMotionTimeSet(RARGS)
{
    Hu3DSubMotionTimeSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Hu3DWaterCameraSet(u16 cameraBit);
uint32_t Mp5Thunk_Hu3DWaterCameraSet(RARGS)
{
    Hu3DWaterCameraSet((u16)a3);
    return 0u;
}

extern void Hu3DWaterCreate(s16 type, void *tex1, void *tex2, void *tex3, BOOL flag, HuVecF *pos, HuVecF *scale);
uint32_t Mp5Thunk_Hu3DWaterCreate(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t a_2 = a5;
    uint32_t a_3 = a6;
    uint32_t va_5 = a8;
    Vec vec_5; PpcReadVec(va_5, &vec_5);
    uint32_t va_6 = a9;
    Vec vec_6; PpcReadVec(va_6, &vec_6);
    Hu3DWaterCreate((s16)a3, (a_1 ? (void *)PpcMemPtr(a_1, 4) : NULL), (a_2 ? (void *)PpcMemPtr(a_2, 4) : NULL), (a_3 ? (void *)PpcMemPtr(a_3, 4) : NULL), (BOOL)a7, (va_5 ? (HuVecF *)&vec_5 : NULL), (va_6 ? (HuVecF *)&vec_6 : NULL));
    if (va_5) PpcWriteVec(va_5, &vec_5);
    if (va_6) PpcWriteVec(va_6, &vec_6);
    return 0u;
}

extern void Hu3DWaterGlowSet(s16 no, GXColor *color);
uint32_t Mp5Thunk_Hu3DWaterGlowSet(RARGS)
{
    uint32_t ca_1 = a4;
    GXColor col_1 = PpcReadColor(ca_1);
    Hu3DWaterGlowSet((s16)a3, (ca_1 ? &col_1 : NULL));
    if (ca_1) PpcWriteColor(ca_1, col_1);
    return 0u;
}

extern void Hu3DWaterHiliteSet(float value);
uint32_t Mp5Thunk_Hu3DWaterHiliteSet(RARGS)
{
    Hu3DWaterHiliteSet((float)b1);
    return 0u;
}

uint32_t Mp5Thunk_Hu3DWaterIndTexMtxSet(RARGS) {
    float m[2][3];
    int r, c;
    if (!a3) return 0u;
    for (r = 0; r < 2; r++) for (c = 0; c < 3; c++) m[r][c] = (float)PpcLfs(a3 + (uint32_t)(r * 3 + c) * 4u);
    Hu3DWaterIndTexMtxSet(m);
    return 0u;
}

extern void Hu3DWaterPadYSet(float y);
uint32_t Mp5Thunk_Hu3DWaterPadYSet(RARGS)
{
    Hu3DWaterPadYSet((float)b1);
    return 0u;
}

extern void Hu3DWaterTexPosSet(float x, float y, float z);
uint32_t Mp5Thunk_Hu3DWaterTexPosSet(RARGS)
{
    Hu3DWaterTexPosSet((float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void Hu3DWaterTexScaleSet(float x, float y, float z);
uint32_t Mp5Thunk_Hu3DWaterTexScaleSet(RARGS)
{
    Hu3DWaterTexScaleSet((float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void Hu3DWaterWaveCreate(HuVecF *pos, float a, float b);
uint32_t Mp5Thunk_Hu3DWaterWaveCreate(RARGS)
{
    uint32_t va_0 = a3;
    Vec vec_0; PpcReadVec(va_0, &vec_0);
    Hu3DWaterWaveCreate((va_0 ? (HuVecF *)&vec_0 : NULL), (float)b1, (float)b2);
    if (va_0) PpcWriteVec(va_0, &vec_0);
    return 0u;
}

extern void Hu3DZClearLayerSet(s16 layerNo);
uint32_t Mp5Thunk_Hu3DZClearLayerSet(RARGS)
{
    Hu3DZClearLayerSet((s16)a3);
    return 0u;
}

extern void HuWinExClose(HUWINID winId);
uint32_t Mp5Thunk_HuWinExClose(RARGS)
{
    HuWinExClose((HUWINID)a3);
    return 0u;
}

extern HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame);
uint32_t Mp5Thunk_HuWinExCreateFrame(RARGS)
{
    uint32_t res_ = (uint32_t)(HUWINID)HuWinExCreateFrame((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern void HuWinExKill(HUWINID winId);
uint32_t Mp5Thunk_HuWinExKill(RARGS)
{
    HuWinExKill((HUWINID)a3);
    return 0u;
}

extern void HuWinExOpen(HUWINID winId);
uint32_t Mp5Thunk_HuWinExOpen(RARGS)
{
    HuWinExOpen((HUWINID)a3);
    return 0u;
}

extern void MgActorColAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp5Thunk_MgActorColAttrParamGet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    MgActorColAttrParamGet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

extern void MgActorColAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
uint32_t Mp5Thunk_MgActorColAttrParamSet(RARGS)
{
    uint32_t apa_0 = a3;
    COL_ATTRPARAM ap_0; memset(&ap_0, 0, sizeof(ap_0));
    if (apa_0) { ap_0.type = (int)PpcLwz(apa_0); ap_0.speed = (float)PpcLfs(apa_0 + 4u); ap_0.yDeviate = (float)PpcLfs(apa_0 + 8u); ap_0.maxDot = (float)PpcLfs(apa_0 + 12u); ap_0.attr = PpcLwz(apa_0 + 16u); }
    MgActorColAttrParamSet((apa_0 ? &ap_0 : NULL), (u32)a4);
    if (apa_0) { PpcStw(apa_0, (uint32_t)ap_0.type); PpcStfs(apa_0 + 4u, ap_0.speed); PpcStfs(apa_0 + 8u, ap_0.yDeviate); PpcStfs(apa_0 + 12u, ap_0.maxDot); PpcStw(apa_0 + 16u, ap_0.attr); }
    return 0u;
}

extern void MgActorColAttrReset(MGACTOR *actorP, u32 mask);
uint32_t Mp5Thunk_MgActorColAttrReset(RARGS)
{
    MgActorColAttrReset(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorColAttrSet(MGACTOR *actorP, u32 mask);
uint32_t Mp5Thunk_MgActorColAttrSet(RARGS)
{
    MgActorColAttrSet(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorColCylSet(void);
uint32_t Mp5Thunk_MgActorColCylSet(RARGS)
{
    MgActorColCylSet();
    return 0u;
}

uint32_t Mp5Thunk_MgActorColMapInit(RARGS) {
    HU3DMODELID mdls[64];
    s16 num = (s16)a4;
    int i;
    if (num > 64) num = 64;
    for (i = 0; i < num; i++) mdls[i] = a3 ? (s16)PpcLha(a3 + (uint32_t)i * 2u) : -1;
    MgActorColMapInit(a3 ? mdls : NULL, num, (int)a5);
    return 0u;
}

extern void MgActorColMapMaskSet(int mdlNo, u32 mask);
uint32_t Mp5Thunk_MgActorColMapMaskSet(RARGS)
{
    MgActorColMapMaskSet((int)a3, (u32)a4);
    return 0u;
}

uint32_t Mp5Thunk_MgActorColMapPolyGet(RARGS) {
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
uint32_t Mp5Thunk_MgActorColMaskSet(RARGS)
{
    MgActorColMaskSet(PpcEraActorToNative(a3), (u32)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp5Thunk_MgActorCreate(RARGS) {
    MGACTOR_PARAM p;
    PpcReadActorParam(a3, &p);
    return PpcEraActorFromNative(MgActorCreate(&p, (int)a4));
}

extern void MgActorExec(void);
uint32_t Mp5Thunk_MgActorExec(RARGS)
{
    MgActorExec();
    return 0u;
}

extern void MgActorKill(MGACTOR *actorP);
uint32_t Mp5Thunk_MgActorKill(RARGS)
{
    MgActorKill(PpcEraActorToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern OMOBJMAN * MgActorObjectSetup(void);
uint32_t Mp5Thunk_MgActorObjectSetup(RARGS)
{
    HUPROCESS *res_ = MgActorObjectSetup();
    return PpcProcFromNative(res_);
}

extern void MgActorPauseOff(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp5Thunk_MgActorPauseOff(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPauseOff(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPauseOn(MGACTOR *actorP);
uint32_t Mp5Thunk_MgActorPauseOn(RARGS)
{
    MgActorPauseOn(PpcEraActorToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosGet(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp5Thunk_MgActorPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosGet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosSet(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp5Thunk_MgActorPosSet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosSet(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgActorPosUpdate(MGACTOR *actorP, HuVecF *pos);
uint32_t Mp5Thunk_MgActorPosUpdate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgActorPosUpdate(PpcEraActorToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern u16 MgPlayerAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp5Thunk_MgPlayerAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerAttrReset(MGPLAYER *playerP, u16 attr);
uint32_t Mp5Thunk_MgPlayerAttrReset(RARGS)
{
    MgPlayerAttrReset(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerAttrSet(MGPLAYER *playerP, u16 attr);
uint32_t Mp5Thunk_MgPlayerAttrSet(RARGS)
{
    MgPlayerAttrSet(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerComStkOff(MGPLAYER *playerP);
uint32_t Mp5Thunk_MgPlayerComStkOff(RARGS)
{
    MgPlayerComStkOff(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgPlayerComStkOn(MGPLAYER *playerP);
uint32_t Mp5Thunk_MgPlayerComStkOn(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerComStkOn(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

uint32_t Mp5Thunk_MgPlayerCreate(RARGS) {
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

uint32_t Mp5Thunk_MgPlayerCreateJumpAlt(RARGS) {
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
    return PpcEraPlayerFromNative(MgPlayerCreateJumpAlt((s16)a3, a4 ? &p : NULL, (s16)a5, (s16)a6, a7, a8 ? mots : NULL, a9));
}

extern u16 MgPlayerModeAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp5Thunk_MgPlayerModeAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerModeAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

uint32_t Mp5Thunk_MgPlayerModeFuncSet(RARGS) {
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

extern BOOL MgPlayerModeLandSet(MGPLAYER *playerP, int mode);
uint32_t Mp5Thunk_MgPlayerModeLandSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerModeLandSet(PpcEraPlayerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern BOOL MgPlayerModeSet(MGPLAYER *playerP, int mode);
uint32_t Mp5Thunk_MgPlayerModeSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerModeSet(PpcEraPlayerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerPadSet(MGPLAYER *playerP, int stkX, int stkY, int btnDown, int btn);
uint32_t Mp5Thunk_MgPlayerPadSet(RARGS)
{
    MgPlayerPadSet(PpcEraPlayerToNative(a3), (int)a4, (int)a5, (int)a6, (int)a7);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerPauseOff(MGPLAYER *playerP, HuVecF *pos);
uint32_t Mp5Thunk_MgPlayerPauseOff(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    MgPlayerPauseOff(PpcEraPlayerToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerPauseOn(MGPLAYER *playerP);
uint32_t Mp5Thunk_MgPlayerPauseOn(RARGS)
{
    MgPlayerPauseOn(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgPlayerStunSet(MGPLAYER *playerP, int stunType, float angle, int maxTime);
uint32_t Mp5Thunk_MgPlayerStunSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerStunSet(PpcEraPlayerToNative(a3), (int)a4, (float)b1, (int)a5);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern BOOL MgPlayerVecChase(MGPLAYER *playerP, HuVecF *pos, float velZ, float radius);
uint32_t Mp5Thunk_MgPlayerVecChase(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t res_ = (uint32_t)(BOOL)MgPlayerVecChase(PpcEraPlayerToNative(a3), (va_1 ? (HuVecF *)&vec_1 : NULL), (float)b1, (float)b2);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern u16 MgPlayerVibAttrCheck(MGPLAYER *playerP, u16 attr);
uint32_t Mp5Thunk_MgPlayerVibAttrCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgPlayerVibAttrCheck(PpcEraPlayerToNative(a3), (u16)a4);
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgPlayerVibrateCreate(MGPLAYER *playerP);
uint32_t Mp5Thunk_MgPlayerVibrateCreate(RARGS)
{
    MgPlayerVibrateCreate(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgPlayerVibrateKill(MGPLAYER *playerP);
uint32_t Mp5Thunk_MgPlayerVibrateKill(RARGS)
{
    MgPlayerVibrateKill(PpcEraPlayerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreColorSet(MGSCORE *score, u8 r, u8 g, u8 b);
uint32_t Mp5Thunk_MgScoreColorSet(RARGS)
{
    MgScoreColorSet(PpcEraScoreToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern MGSCORE * MgScoreCreate(int digitFile, int unitFile, BOOL dispLeadZeroF);
uint32_t Mp5Thunk_MgScoreCreate(RARGS)
{
    MGSCORE *res_ = MgScoreCreate((int)a3, (int)a4, (BOOL)a5);
    return PpcEraScoreFromNative(res_);
}

extern void MgScoreDigitScaleSet(MGSCORE *score, float scaleX, float scaleY);
uint32_t Mp5Thunk_MgScoreDigitScaleSet(RARGS)
{
    MgScoreDigitScaleSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDigitWidthSet(MGSCORE *score, float digitW);
uint32_t Mp5Thunk_MgScoreDigitWidthSet(RARGS)
{
    MgScoreDigitWidthSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDispOff(MGSCORE *score);
uint32_t Mp5Thunk_MgScoreDispOff(RARGS)
{
    MgScoreDispOff(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreDispOn(MGSCORE *score);
uint32_t Mp5Thunk_MgScoreDispOn(RARGS)
{
    MgScoreDispOn(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern MGSCORE * MgScoreInit(int digitFile);
uint32_t Mp5Thunk_MgScoreInit(RARGS)
{
    MGSCORE *res_ = MgScoreInit((int)a3);
    return PpcEraScoreFromNative(res_);
}

extern void MgScoreKill(MGSCORE *score);
uint32_t Mp5Thunk_MgScoreKill(RARGS)
{
    MgScoreKill(PpcEraScoreToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreMaxDigitSet(MGSCORE *score, int maxDigit);
uint32_t Mp5Thunk_MgScoreMaxDigitSet(RARGS)
{
    MgScoreMaxDigitSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScorePosSet(MGSCORE *score, float posX, float posY);
uint32_t Mp5Thunk_MgScorePosSet(RARGS)
{
    MgScorePosSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScorePriSet(MGSCORE *score, s16 arg1);
uint32_t Mp5Thunk_MgScorePriSet(RARGS)
{
    MgScorePriSet(PpcEraScoreToNative(a3), (s16)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreScaleSet(MGSCORE *score, float scaleX, float scaleY);
uint32_t Mp5Thunk_MgScoreScaleSet(RARGS)
{
    MgScoreScaleSet(PpcEraScoreToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreTPLvlSet(MGSCORE *score, float tpLvl);
uint32_t Mp5Thunk_MgScoreTPLvlSet(RARGS)
{
    MgScoreTPLvlSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreValueSet(MGSCORE *score, int value);
uint32_t Mp5Thunk_MgScoreValueSet(RARGS)
{
    MgScoreValueSet(PpcEraScoreToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgScoreWinColorSet(HUSPRGRPID gid, u8 r, u8 g, u8 b);
uint32_t Mp5Thunk_MgScoreWinColorSet(RARGS)
{
    MgScoreWinColorSet((HUSPRGRPID)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

extern HUSPRGRPID MgScoreWinCreate(s16 sizeX, s16 sizeY);
uint32_t Mp5Thunk_MgScoreWinCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HUSPRGRPID)MgScoreWinCreate((s16)a3, (s16)a4);
    return res_;
}

extern void MgScoreWinDispSet(HUSPRGRPID gid, BOOL disp);
uint32_t Mp5Thunk_MgScoreWinDispSet(RARGS)
{
    MgScoreWinDispSet((HUSPRGRPID)a3, (BOOL)a4);
    return 0u;
}

extern void MgScoreWinPosSet(HUSPRGRPID gid, float posX, float posY);
uint32_t Mp5Thunk_MgScoreWinPosSet(RARGS)
{
    MgScoreWinPosSet((HUSPRGRPID)a3, (float)b1, (float)b2);
    return 0u;
}

extern void MgScoreWinTPLvlSet(HUSPRGRPID gid, float tpLvl);
uint32_t Mp5Thunk_MgScoreWinTPLvlSet(RARGS)
{
    MgScoreWinTPLvlSet((HUSPRGRPID)a3, (float)b1);
    return 0u;
}

extern void MgScoreZRotSet(MGSCORE *score, float zRot);
uint32_t Mp5Thunk_MgScoreZRotSet(RARGS)
{
    MgScoreZRotSet(PpcEraScoreToNative(a3), (float)b1);
    PpcEraSyncActorsToPpc();
    return 0u;
}

uint32_t Mp5Thunk_MgSeqCreate(RARGS) {
    MGSEQ_PARAM p;
    PpcReadSeqParam(a3, &p);
    MgSeqCreate(&p);
    return 0u;
}

uint32_t Mp5Thunk_MgSeqCreatePrio(RARGS) {
    MGSEQ_PARAM p;
    PpcReadSeqParam(a3, &p);
    MgSeqCreatePrio(&p, (s32)a4);
    return 0u;
}

extern u16 MgSeqDrawSet();
uint32_t Mp5Thunk_MgSeqDrawSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqDrawSet();
    return res_;
}

extern u32 MgSeqFrameNoGet();
uint32_t Mp5Thunk_MgSeqFrameNoGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqFrameNoGet();
    return res_;
}

extern GAMEMESID MgSeqGameMesIdGet();
uint32_t Mp5Thunk_MgSeqGameMesIdGet(RARGS)
{
    uint32_t res_ = (uint32_t)(GAMEMESID)MgSeqGameMesIdGet();
    return res_;
}

extern void MgSeqMaxTimeSet(s16 maxTime);
uint32_t Mp5Thunk_MgSeqMaxTimeSet(RARGS)
{
    MgSeqMaxTimeSet((s16)a3);
    return 0u;
}

extern u16 MgSeqModeChangeOff();
uint32_t Mp5Thunk_MgSeqModeChangeOff(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqModeChangeOff();
    return res_;
}

extern u16 MgSeqModeChangeOn();
uint32_t Mp5Thunk_MgSeqModeChangeOn(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqModeChangeOn();
    return res_;
}

extern void MgSeqModeDelaySet(s16 mode, s16 delay);
uint32_t Mp5Thunk_MgSeqModeDelaySet(RARGS)
{
    MgSeqModeDelaySet((s16)a3, (s16)a4);
    return 0u;
}

extern u32 MgSeqModeGet(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32);
uint32_t Mp5Thunk_MgSeqModeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeGet((u32)a3, (u32)a4, (u32)a5, (u32)a6, (u32)a7, (u32)a8, (u32)a9, (u32)a10, (u32)PpcLwz(g_ppcCallSp + 8u), (u32)PpcLwz(g_ppcCallSp + 12u), (u32)PpcLwz(g_ppcCallSp + 16u), (u32)PpcLwz(g_ppcCallSp + 20u), (u32)PpcLwz(g_ppcCallSp + 24u), (u32)PpcLwz(g_ppcCallSp + 28u), (u32)PpcLwz(g_ppcCallSp + 32u), (u32)PpcLwz(g_ppcCallSp + 36u));
    return res_;
}

uint32_t Mp5Thunk_MgSeqModeHookAdd(RARGS) {
    return MgSeqModeHookAdd((s16)a3, PpcAllocSeqHook(a4));
}

extern u32 MgSeqModeNext();
uint32_t Mp5Thunk_MgSeqModeNext(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeNext();
    return res_;
}

extern u32 MgSeqModeSet(u32 mode);
uint32_t Mp5Thunk_MgSeqModeSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)MgSeqModeSet((u32)a3);
    return res_;
}

extern void MgSeqRecordSet(int recordVal);
uint32_t Mp5Thunk_MgSeqRecordSet(RARGS)
{
    MgSeqRecordSet((int)a3);
    return 0u;
}

extern void MgSeqStatBitReset(u16 bit);
uint32_t Mp5Thunk_MgSeqStatBitReset(RARGS)
{
    MgSeqStatBitReset((u16)a3);
    return 0u;
}

extern void MgSeqStatBitSet(u16 bit);
uint32_t Mp5Thunk_MgSeqStatBitSet(RARGS)
{
    MgSeqStatBitSet((u16)a3);
    return 0u;
}

extern s32 MgSeqTimerValueGet();
uint32_t Mp5Thunk_MgSeqTimerValueGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)MgSeqTimerValueGet();
    return res_;
}

extern u16 MgSeqWinnerSet(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
uint32_t Mp5Thunk_MgSeqWinnerSet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)MgSeqWinnerSet((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern int MgSubModeGet(void);
uint32_t Mp5Thunk_MgSubModeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(int)MgSubModeGet();
    return res_;
}

extern MGTIMER* MgTimerCreate(int type);
uint32_t Mp5Thunk_MgTimerCreate(RARGS)
{
    MGTIMER *res_ = MgTimerCreate((int)a3);
    return PpcEraTimerFromNative(res_);
}

extern void MgTimerDigitColorSet(MGTIMER* timer, u8 r, u8 g, u8 b);
uint32_t Mp5Thunk_MgTimerDigitColorSet(RARGS)
{
    MgTimerDigitColorSet(PpcEraTimerToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerDispOff(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerDispOff(RARGS)
{
    MgTimerDispOff(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern BOOL MgTimerDoneCheck(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerDoneCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)MgTimerDoneCheck(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgTimerKill(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerKill(RARGS)
{
    MgTimerKill(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern int MgTimerModeGet(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerModeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(int)MgTimerModeGet(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgTimerModeOffSet(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerModeOffSet(RARGS)
{
    MgTimerModeOffSet(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerModeOnSet(MGTIMER* timer, int offType);
uint32_t Mp5Thunk_MgTimerModeOnSet(RARGS)
{
    MgTimerModeOnSet(PpcEraTimerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerParamSet(MGTIMER* timer, int maxTime, int endTime, int recordTime);
uint32_t Mp5Thunk_MgTimerParamSet(RARGS)
{
    MgTimerParamSet(PpcEraTimerToNative(a3), (int)a4, (int)a5, (int)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerPosSet(MGTIMER* timer, float posX, float posY);
uint32_t Mp5Thunk_MgTimerPosSet(RARGS)
{
    MgTimerPosSet(PpcEraTimerToNative(a3), (float)b1, (float)b2);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerRecordDispOn(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerRecordDispOn(RARGS)
{
    MgTimerRecordDispOn(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void MgTimerRecordSet(MGTIMER* timer, int recordTime);
uint32_t Mp5Thunk_MgTimerRecordSet(RARGS)
{
    MgTimerRecordSet(PpcEraTimerToNative(a3), (int)a4);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern int MgTimerValueGet(MGTIMER* timer);
uint32_t Mp5Thunk_MgTimerValueGet(RARGS)
{
    uint32_t res_ = (uint32_t)(int)MgTimerValueGet(PpcEraTimerToNative(a3));
    PpcEraSyncActorsToPpc();
    return res_;
}

extern void MgTimerWinColorSet(MGTIMER* timer, u8 r, u8 g, u8 b);
uint32_t Mp5Thunk_MgTimerWinColorSet(RARGS)
{
    MgTimerWinColorSet(PpcEraTimerToNative(a3), (u8)a4, (u8)a5, (u8)a6);
    PpcEraSyncActorsToPpc();
    return 0u;
}

extern void * Mp5ARAMtoMRAMFileRead(unsigned int dataNum, u32 memNum, HeapID heap);
uint32_t Mp5Thunk_Mp5ARAMtoMRAMFileRead(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5ARAMtoMRAMFileRead((unsigned int)a3, (u32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void Mp5CameraCreate(int cameraBit);
uint32_t Mp5Thunk_Mp5CameraCreate(RARGS)
{
    Mp5CameraCreate((int)a3);
    return 0u;
}

extern void Mp5CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos);
uint32_t Mp5Thunk_Mp5CharEffectDustCreate(RARGS)
{
    uint32_t va_2 = a4;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Mp5CharEffectDustCreate((s16)a3, (float)b1, (va_2 ? (HuVecF *)&vec_2 : NULL));
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern s32 Mp5CharFXPlay(s16 charNo, s16 seId);
uint32_t Mp5Thunk_Mp5CharFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5CharFXPlay((s16)a3, (s16)a4);
    return res_;
}

extern s32 Mp5CharFXPlayPan(s16 charNo, s16 seId, s16 pan);
uint32_t Mp5Thunk_Mp5CharFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5CharFXPlayPan((s16)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp5CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan);
uint32_t Mp5Thunk_Mp5CharFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5CharFXPlayVolPan((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern void Mp5CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
uint32_t Mp5Thunk_Mp5CharLoseVoicePlay(RARGS)
{
    Mp5CharLoseVoicePlay((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return 0u;
}

extern void Mp5CharModelAttrReset(s16 charNo, u32 attr);
uint32_t Mp5Thunk_Mp5CharModelAttrReset(RARGS)
{
    Mp5CharModelAttrReset((s16)a3, (u32)a4);
    return 0u;
}

extern void Mp5CharModelAttrSet(s16 charNo, u32 attr);
uint32_t Mp5Thunk_Mp5CharModelAttrSet(RARGS)
{
    Mp5CharModelAttrSet((s16)a3, (u32)a4);
    return 0u;
}

extern HU3DMODELID Mp5CharModelCreate(s16 charNo, s16 model);
uint32_t Mp5Thunk_Mp5CharModelCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Mp5CharModelCreate((s16)a3, (s16)a4);
    return res_;
}

extern void Mp5CharModelCryCreate(s16 charNo, float yOfs, float ofsY);
uint32_t Mp5Thunk_Mp5CharModelCryCreate(RARGS)
{
    Mp5CharModelCryCreate((s16)a3, (float)b1, (float)b2);
    return 0u;
}

extern void Mp5CharModelDataClose(s16 charNo);
uint32_t Mp5Thunk_Mp5CharModelDataClose(RARGS)
{
    Mp5CharModelDataClose((s16)a3);
    return 0u;
}

extern char ** Mp5CharModelEyeBmpGet(s16 charNo, s16 model);
uint32_t Mp5Thunk_Mp5CharModelEyeBmpGet(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5CharModelEyeBmpGet((s16)a3, (s16)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void Mp5CharModelFxFlagSet(s16 charNo, BOOL fxFlag);
uint32_t Mp5Thunk_Mp5CharModelFxFlagSet(RARGS)
{
    Mp5CharModelFxFlagSet((s16)a3, (BOOL)a4);
    return 0u;
}

extern float Mp5CharModelHeightGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharModelHeightGet(RARGS)
{
    double res_ = (double)Mp5CharModelHeightGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp5CharModelHitCreate(s16 charNo);
uint32_t Mp5Thunk_Mp5CharModelHitCreate(RARGS)
{
    Mp5CharModelHitCreate((s16)a3);
    return 0u;
}

extern void Mp5CharModelHookDustCreate(s16 charNo, char *objName);
uint32_t Mp5Thunk_Mp5CharModelHookDustCreate(RARGS)
{
    uint32_t a_1 = a4;
    Mp5CharModelHookDustCreate((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return 0u;
}

extern char * Mp5CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
uint32_t Mp5Thunk_Mp5CharModelItemHookGet(RARGS)
{
    const char *res_ = Mp5CharModelItemHookGet((s16)a3, (s16)a4, (s16)a5);
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

extern void Mp5CharModelKill(s16 charNo);
uint32_t Mp5Thunk_Mp5CharModelKill(RARGS)
{
    Mp5CharModelKill((s16)a3);
    return 0u;
}

extern void Mp5CharModelLandDustCreate(s16 charNo, HuVecF *pos);
uint32_t Mp5Thunk_Mp5CharModelLandDustCreate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp5CharModelLandDustCreate((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

uint32_t Mp5Thunk_Mp5CharModelMotListCreate(RARGS) {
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
    mdl = Mp5CharModelMotListCreate((s16)a3, (s16)a4, a5 ? mots : NULL, a6 ? ids : NULL);
    if (a6) {
        for (i = 0; i < n; i++) PpcSth(a6 + (uint32_t)i * 2u, (uint16_t)ids[i]);
    }
    return (uint32_t)(int32_t)mdl;
}

extern void Mp5CharModelStepFxSet(s16 charNo, s16 stepFx);
uint32_t Mp5Thunk_Mp5CharModelStepFxSet(RARGS)
{
    Mp5CharModelStepFxSet((s16)a3, (s16)a4);
    return 0u;
}

extern s32 Mp5CharModelTimingHookNoGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharModelTimingHookNoGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5CharModelTimingHookNoGet((s16)a3);
    return res_;
}

extern void Mp5CharModelVoicePanSet(s16 charNo, s16 pan);
uint32_t Mp5Thunk_Mp5CharModelVoicePanSet(RARGS)
{
    Mp5CharModelVoicePanSet((s16)a3, (s16)a4);
    return 0u;
}

extern void Mp5CharModelVoiceVolSet(s16 charNo, s16 vol);
uint32_t Mp5Thunk_Mp5CharModelVoiceVolSet(RARGS)
{
    Mp5CharModelVoiceVolSet((s16)a3, (s16)a4);
    return 0u;
}

extern HU3DMOTID Mp5CharMotionCreate(s16 charNo, unsigned int dataNum);
uint32_t Mp5Thunk_Mp5CharMotionCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMOTID)Mp5CharMotionCreate((s16)a3, (unsigned int)a4);
    return res_;
}

extern void Mp5CharMotionDataClose(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionDataClose(RARGS)
{
    Mp5CharMotionDataClose((s16)a3);
    return 0u;
}

extern BOOL Mp5CharMotionEndCheck(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)Mp5CharMotionEndCheck((s16)a3);
    return res_;
}

extern s16 Mp5CharMotionExtraTimeGet(s16 charNo, int motNo);
uint32_t Mp5Thunk_Mp5CharMotionExtraTimeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp5CharMotionExtraTimeGet((s16)a3, (int)a4);
    return res_;
}

extern void Mp5CharMotionKill(s16 charNo, unsigned int motId);
uint32_t Mp5Thunk_Mp5CharMotionKill(RARGS)
{
    Mp5CharMotionKill((s16)a3, (unsigned int)a4);
    return 0u;
}

extern float Mp5CharMotionMaxTimeGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionMaxTimeGet(RARGS)
{
    double res_ = (double)Mp5CharMotionMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp5CharMotionSet(s16 charNo, HU3DMOTID motId);
uint32_t Mp5Thunk_Mp5CharMotionSet(RARGS)
{
    Mp5CharMotionSet((s16)a3, (HU3DMOTID)a4);
    return 0u;
}

extern HU3DMOTID Mp5CharMotionShiftIDGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionShiftIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMOTID)Mp5CharMotionShiftIDGet((s16)a3);
    return res_;
}

extern void Mp5CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr);
uint32_t Mp5Thunk_Mp5CharMotionShiftSet(RARGS)
{
    Mp5CharMotionShiftSet((s16)a3, (HU3DMOTID)a4, (float)b1, (float)b2, (u32)a5);
    return 0u;
}

extern float Mp5CharMotionShiftTimeGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionShiftTimeGet(RARGS)
{
    double res_ = (double)Mp5CharMotionShiftTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp5CharMotionSpeedSet(s16 charNo, float speed);
uint32_t Mp5Thunk_Mp5CharMotionSpeedSet(RARGS)
{
    Mp5CharMotionSpeedSet((s16)a3, (float)b1);
    return 0u;
}

extern void Mp5CharMotionStartEndSet(s16 charNo, float start, float end);
uint32_t Mp5Thunk_Mp5CharMotionStartEndSet(RARGS)
{
    Mp5CharMotionStartEndSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

extern float Mp5CharMotionTimeGet(s16 charNo);
uint32_t Mp5Thunk_Mp5CharMotionTimeGet(RARGS)
{
    double res_ = (double)Mp5CharMotionTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp5CharMotionTimeSet(s16 charNo, float time);
uint32_t Mp5Thunk_Mp5CharMotionTimeSet(RARGS)
{
    Mp5CharMotionTimeSet((s16)a3, (float)b1);
    return 0u;
}

extern s16 Mp5CharMotionTotalTimeGet(s16 charNo, int motNo);
uint32_t Mp5Thunk_Mp5CharMotionTotalTimeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp5CharMotionTotalTimeGet((s16)a3, (int)a4);
    return res_;
}

extern void Mp5CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);
uint32_t Mp5Thunk_Mp5CharMotionUpdateSet(RARGS)
{
    Mp5CharMotionUpdateSet((s16)a3, (unsigned int)a4, (BOOL)a5);
    return 0u;
}

extern void Mp5CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn);
uint32_t Mp5Thunk_Mp5CharMotionVoiceOnSet(RARGS)
{
    Mp5CharMotionVoiceOnSet((s16)a3, (s16)a4, (BOOL)a5);
    return 0u;
}

extern void Mp5CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId);
uint32_t Mp5Thunk_Mp5CharWinLoseVoicePlay(RARGS)
{
    Mp5CharWinLoseVoicePlay((s16)a3, (unsigned int)a4, (s16)a5);
    return 0u;
}

extern void Mp5DataDirClose(s32 dataNum);
uint32_t Mp5Thunk_Mp5DataDirClose(RARGS)
{
    Mp5DataDirClose((s32)a3);
    return 0u;
}

extern void * Mp5DataReadNum(s32 dataNum, s32 memNum);
uint32_t Mp5Thunk_Mp5DataReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5DataReadNum((s32)a3, (s32)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void * Mp5DataReadNumHeapShortForce(s32 dataNum, s32 memNum, HeapID heap);
uint32_t Mp5Thunk_Mp5DataReadNumHeapShortForce(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5DataReadNumHeapShortForce((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void * Mp5DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap);
uint32_t Mp5Thunk_Mp5DataSelHeapReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5DataSelHeapReadNum((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern s16 Mp5EspEntry(unsigned int dataNum, s16 prio, s16 bank);
uint32_t Mp5Thunk_Mp5EspEntry(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp5EspEntry((unsigned int)a3, (s16)a4, (s16)a5);
    return res_;
}

uint32_t Mp5Thunk_Mp5Fabs(RARGS) { g_ppcRecompF1 = fabs(b1); return 0u; }

extern s32 Mp5FlagCheck(u32 flag);
uint32_t Mp5Thunk_Mp5FlagCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5FlagCheck((u32)a3);
    return res_;
}

extern void Mp5FlagClear(u32 flag);
uint32_t Mp5Thunk_Mp5FlagClear(RARGS)
{
    Mp5FlagClear((u32)a3);
    return 0u;
}

extern void Mp5FlagSet(u32 flag);
uint32_t Mp5Thunk_Mp5FlagSet(RARGS)
{
    Mp5FlagSet((u32)a3);
    return 0u;
}

extern void Mp5GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
uint32_t Mp5Thunk_Mp5GLightSpotSet(RARGS)
{
    Mp5GLightSpotSet((HU3DLIGHTID)a3, (GXSpotFn)a4, (float)b1);
    return 0u;
}

uint32_t Mp5Thunk_Mp5GameSysInit(RARGS) {
    PpcRunFromPpcSync();
    Mp5GameSysInit(PpcProcToNative(a3));
    PpcRunToPpcSync();
    return 0u;
}

extern int Mp5HuAudBGMPlay(s16 musId);
uint32_t Mp5Thunk_Mp5HuAudBGMPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudBGMPlay((s16)a3);
    return res_;
}

extern int Mp5HuAudFXEmiterPlay(int seId, Vec *pos);
uint32_t Mp5Thunk_Mp5HuAudFXEmiterPlay(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t res_ = (uint32_t)(int)Mp5HuAudFXEmiterPlay((int)a3, (va_1 ? (Vec *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return res_;
}

extern void Mp5HuAudFXEmiterUpDate(int handle, Vec *pos);
uint32_t Mp5Thunk_Mp5HuAudFXEmiterUpDate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp5HuAudFXEmiterUpDate((int)a3, (va_1 ? (Vec *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Mp5HuAudFXFadeOut(int handle, s32 speed);
uint32_t Mp5Thunk_Mp5HuAudFXFadeOut(RARGS)
{
    Mp5HuAudFXFadeOut((int)a3, (s32)a4);
    return 0u;
}

extern void Mp5HuAudFXPanning(int handle, s16 pan);
uint32_t Mp5Thunk_Mp5HuAudFXPanning(RARGS)
{
    Mp5HuAudFXPanning((int)a3, (s16)a4);
    return 0u;
}

extern s32 Mp5HuAudFXPitchSet(int handle, s16 pitch);
uint32_t Mp5Thunk_Mp5HuAudFXPitchSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5HuAudFXPitchSet((int)a3, (s16)a4);
    return res_;
}

extern int Mp5HuAudFXPlay(int seId);
uint32_t Mp5Thunk_Mp5HuAudFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudFXPlay((int)a3);
    return res_;
}

extern int Mp5HuAudFXPlayPan(int seId, s16 pan);
uint32_t Mp5Thunk_Mp5HuAudFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudFXPlayPan((int)a3, (s16)a4);
    return res_;
}

extern int Mp5HuAudFXPlayVol(int seId, s16 vol);
uint32_t Mp5Thunk_Mp5HuAudFXPlayVol(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudFXPlayVol((int)a3, (s16)a4);
    return res_;
}

extern int Mp5HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
uint32_t Mp5Thunk_Mp5HuAudFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudFXPlayVolPan((int)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp5HuAudFXStatusGet(int handle);
uint32_t Mp5Thunk_Mp5HuAudFXStatusGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5HuAudFXStatusGet((int)a3);
    return res_;
}

extern void Mp5HuAudFXStop(int handle);
uint32_t Mp5Thunk_Mp5HuAudFXStop(RARGS)
{
    Mp5HuAudFXStop((int)a3);
    return 0u;
}

extern s32 Mp5HuAudFXVolSet(int handle, s16 vol);
uint32_t Mp5Thunk_Mp5HuAudFXVolSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5HuAudFXVolSet((int)a3, (s16)a4);
    return res_;
}

extern int Mp5HuAudJinglePlay(s16 jingleNo);
uint32_t Mp5Thunk_Mp5HuAudJinglePlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudJinglePlay((s16)a3);
    return res_;
}

extern int Mp5HuAudSStreamChanPlay(s16 streamId, s16 chanNo);
uint32_t Mp5Thunk_Mp5HuAudSStreamChanPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudSStreamChanPlay((s16)a3, (s16)a4);
    return res_;
}

extern void Mp5HuAudSStreamFadeOut(int handle, s32 speed);
uint32_t Mp5Thunk_Mp5HuAudSStreamFadeOut(RARGS)
{
    Mp5HuAudSStreamFadeOut((int)a3, (s32)a4);
    return 0u;
}

extern int Mp5HuAudSStreamPlay(s16 streamId);
uint32_t Mp5Thunk_Mp5HuAudSStreamPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp5HuAudSStreamPlay((s16)a3);
    return res_;
}

extern void Mp5HuAudSStreamStop(int handle);
uint32_t Mp5Thunk_Mp5HuAudSStreamStop(RARGS)
{
    Mp5HuAudSStreamStop((int)a3);
    return 0u;
}

extern void Mp5HuAudSStreamVolSet(int handle, u8 vol, u32 speed);
uint32_t Mp5Thunk_Mp5HuAudSStreamVolSet(RARGS)
{
    Mp5HuAudSStreamVolSet((int)a3, (u8)a4, (u32)a5);
    return 0u;
}

uint32_t Mp5Thunk_Mp5InitObjMan(RARGS) {
    PpcRunFromPpcSync();
    HUPROCESS *p = Mp5InitObjMan((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return PpcProcFromNative(p);
}

extern void Mp5LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
uint32_t Mp5Thunk_Mp5LLightSpotSet(RARGS)
{
    Mp5LLightSpotSet((HU3DMODELID)a3, (HU3DLIGHTID)a4, (GXSpotFn)a5, (float)b1);
    return 0u;
}

extern void Mp5ModelHookObjReset(HU3DMODELID modelId, char *objName);
uint32_t Mp5Thunk_Mp5ModelHookObjReset(RARGS)
{
    uint32_t a_1 = a4;
    Mp5ModelHookObjReset((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return 0u;
}

extern void Mp5ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId);
uint32_t Mp5Thunk_Mp5ModelHookSet(RARGS)
{
    uint32_t a_1 = a4;
    Mp5ModelHookSet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (HU3DMODELID)a5);
    return 0u;
}

extern void Mp5ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx);
uint32_t Mp5Thunk_Mp5ModelObjMtxGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t ma_2 = a5;
    Mtx mtx_2; PpcReadMtx(ma_2, mtx_2);
    Mp5ModelObjMtxGet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), mtx_2);
    if (ma_2) PpcWriteMtx(ma_2, mtx_2);
    return 0u;
}

extern void Mp5ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos);
uint32_t Mp5Thunk_Mp5ModelObjPosGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Mp5ModelObjPosGet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (va_2 ? (Vec *)&vec_2 : NULL));
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern s32 Mp5MotionEndCheck(HU3DMODELID modelId);
uint32_t Mp5Thunk_Mp5MotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5MotionEndCheck((HU3DMODELID)a3);
    return res_;
}

extern void Mp5MotionForceSet(s16 modelId, char *objName, u32 attr, float val);
uint32_t Mp5Thunk_Mp5MotionForceSet(RARGS)
{
    uint32_t a_1 = a4;
    Mp5MotionForceSet((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (u32)a5, (float)b1);
    return 0u;
}

extern void Mp5MotionKill(HU3DMOTID motId);
uint32_t Mp5Thunk_Mp5MotionKill(RARGS)
{
    Mp5MotionKill((HU3DMOTID)a3);
    return 0u;
}

extern void Mp5MotionSet(HU3DMODELID modelId, HU3DMOTID motId);
uint32_t Mp5Thunk_Mp5MotionSet(RARGS)
{
    Mp5MotionSet((HU3DMODELID)a3, (HU3DMOTID)a4);
    return 0u;
}

uint32_t Mp5Thunk_Mp5OvlReturn(RARGS) {
    PpcRunFromPpcSync();
    Mp5OvlReturn((s16)a3);
    return 0u;
}

uint32_t Mp5Thunk_Mp5OvlReturnEx(RARGS) {
    PpcRunFromPpcSync();
    Mp5OvlReturnEx((s16)a3, (s16)a4);
    return 0u;
}

uint32_t Mp5Thunk_Mp5PrcChildCreate(RARGS) {
    return PpcProcFromNative(Mp5PrcChildCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6, PpcProcToNative(a7)));
}

uint32_t Mp5Thunk_Mp5PrcCreate(RARGS) {
    return PpcProcFromNative(Mp5PrcCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6));
}

uint32_t Mp5Thunk_Mp5Sqrt(RARGS) { g_ppcRecompF1 = (b1 > 0.0) ? sqrt(b1) : 0.0; return 0u; }

extern void Mp5WinInsertMesSet(HUWINID winId, u32 mess, s16 insertNo);
uint32_t Mp5Thunk_Mp5WinInsertMesSet(RARGS)
{
    Mp5WinInsertMesSet((HUWINID)a3, (u32)a4, (s16)a5);
    return 0u;
}

extern void Mp5WinMesMaxSizeBetGet(HuVec2f *maxSize, u32 messStart, u32 messEnd);
uint32_t Mp5Thunk_Mp5WinMesMaxSizeBetGet(RARGS)
{
    uint32_t v2a_0 = a3;
    HuVec2f v2_0; PpcReadVec2(v2a_0, &v2_0);
    Mp5WinMesMaxSizeBetGet((v2a_0 ? (HuVec2f *)&v2_0 : NULL), (u32)a4, (u32)a5);
    if (v2a_0) PpcWriteVec2(v2a_0, &v2_0);
    return 0u;
}

uint32_t Mp5Thunk_Mp5WinMesMaxSizeGet(RARGS) {
    HuVec2f sz = { 0.0f, 0.0f };
    Mp5WinMesMaxSizeGet((s16)a3, &sz, a5, a6, a7, a8, a9, a10);
    if (a4) PpcWriteVec2(a4, &sz);
    return 0u;
}

extern void Mp5WinMesSet(HUWINID winId, u32 mess);
uint32_t Mp5Thunk_Mp5WinMesSet(RARGS)
{
    Mp5WinMesSet((HUWINID)a3, (u32)a4);
    return 0u;
}

extern u8 Mp5WipeCheck(void);
uint32_t Mp5Thunk_Mp5WipeCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)Mp5WipeCheck();
    return res_;
}

extern u8 Mp5WipeCheckEnd(void);
uint32_t Mp5Thunk_Mp5WipeCheckEnd(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)Mp5WipeCheckEnd();
    return res_;
}

extern void Mp5WipeCreate(s16 mode, s16 type, s16 maxTime);
uint32_t Mp5Thunk_Mp5WipeCreate(RARGS)
{
    Mp5WipeCreate((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

extern s32 Mp5msmSeSetParam(int handle, MSM_SEPARAM *param);
uint32_t Mp5Thunk_Mp5msmSeSetParam(RARGS)
{
    uint32_t spa_1 = a4;
    MSM_SEPARAM sp_1; memset(&sp_1, 0, sizeof(sp_1));
    if (spa_1) { sp_1.flag = (s32)PpcLwz(spa_1 + 0u); sp_1.vol = (s8)PpcLbz(spa_1 + 4u); sp_1.pan = (s8)PpcLbz(spa_1 + 5u); sp_1.pitch = (s16)PpcLha(spa_1 + 6u); sp_1.span = (s8)PpcLbz(spa_1 + 8u); PpcReadVec(spa_1 + 16u, &sp_1.pos); }
    uint32_t res_ = (uint32_t)(s32)Mp5msmSeSetParam((int)a3, (spa_1 ? &sp_1 : NULL));
    return res_;
}

extern BOOL omCameraViewCheck(u32 cameraBit);
uint32_t Mp5Thunk_omCameraViewCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)omCameraViewCheck((u32)a3);
    return res_;
}

extern s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp5Thunk_omCameraViewMove(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMove((cva_0 ? &cv_0 : NULL), (s32)a4, (s16)a5);
    return res_;
}

extern s16 omCameraViewMoveMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp5Thunk_omCameraViewMoveMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveMulti((u32)a3, (cva_1 ? &cv_1 : NULL), (s32)a5, (s16)a6);
    return res_;
}

extern s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 time);
uint32_t Mp5Thunk_omCameraViewMoveSimple(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveSimple((cva_0 ? &cv_0 : NULL), (s32)a4);
    return res_;
}

extern s16 omCameraViewMoveSimpleMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time);
uint32_t Mp5Thunk_omCameraViewMoveSimpleMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveSimpleMulti((u32)a3, (cva_1 ? &cv_1 : NULL), (s32)a5);
    return res_;
}

extern void omCameraViewSet(OMCAMERAVIEW *view);
uint32_t Mp5Thunk_omCameraViewSet(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    omCameraViewSet((cva_0 ? &cv_0 : NULL));
    return 0u;
}

extern void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
uint32_t Mp5Thunk_omCameraViewSetMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    omCameraViewSetMulti((s16)a3, (cva_1 ? &cv_1 : NULL));
    return 0u;
}
