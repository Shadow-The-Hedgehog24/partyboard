/* Auto-generated MP6 64-bit PPC thunks, GwPlayer shadows, & Mp6Nat_* wrappers */
#include "mp6/mp6compat.h"
#include "game/msm.h"
#include "port/ppc_thunks.h"
#include <math.h>
#include <string.h>

extern void Hu3DMotionTimingHookSet(HU3DMODELID modelId, void (*timingHook)(HU3DMODELID, HU3DMOTID, BOOL));
extern HUPROCESS *Mp6PrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra, HUPROCESS *parent);
extern HUPROCESS *Mp6PrcCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra);
extern HUPROCESS *Mp6InitObjMan(s16 maxObj, s32 prio);
extern void Mp6GameSysInit(HUPROCESS *objman);
extern void Mp6OvlReturnEx(s16 level, s16 changeHis);
extern void Mp6OvlReturn(s16 level);
extern void Mp6WinMesMaxSizeGet(s16 num, HuVec2f *maxSize, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5);
extern s32 Mp6OvlNo;
typedef struct {
    u8 stat;
    u8 unk01[3];
    s16 grpId;
    s16 sprId[31];
    u8 unk44[0x10];
    ANIMDATA *animFrame[2];
    u8 unk5C[0x200 - 0x5C];
} MP6WINDATA_LOCAL;
extern MP6WINDATA_LOCAL Mp6WinData[32];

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


void Mp6PpcSyncToPpc(void)
{
    int i;
    PpcStw(PPC_ADDR_Mp6Hu3DData, PPC_ADDR_Hu3DData);
    PpcStw(PPC_ADDR_Mp6HuSprData, PPC_ADDR_HuSprData);
    PpcStw(PPC_ADDR_Mp6OvlNo, (uint32_t)Mp6OvlNo);
    PpcSth(PPC_ADDR_GwMgTime, (uint16_t)GwMgTime);

    for (i = 0; i < 4; i++) {
        uint32_t ca = PPC_ADDR_GwPlayerConf + (uint32_t)i * 0x0Au;
        uint32_t pa = PPC_ADDR_GwPlayer + (uint32_t)i * 0x108u;
        uint16_t bf0 = (uint16_t)(((GwPlayer[i].comDif & 3u) << 14) | ((GwPlayer[i].comF & 1u) << 13) |
                       ((GwPlayer[i].charNo & 15u) << 9) | ((GwPlayer[i].autoSize & 3u) << 7) |
                       ((GwPlayer[i].deadF & 1u) << 6) | (GwPlayer[i].diceMode & 63u));
        uint8_t bf2 = (uint8_t)(((GwPlayer[i].team & 1u) << 7) | ((GwPlayer[i].skipEventF & 1u) << 6) |
                       ((GwPlayer[i].circuitOrder & 3u) << 4));
        PpcSth(ca + 0x00u, (uint16_t)GwPlayerConf[i].charNo);
        PpcSth(ca + 0x02u, (uint16_t)GwPlayerConf[i].padNo);
        PpcSth(ca + 0x04u, (uint16_t)GwPlayerConf[i].comDif);
        PpcSth(ca + 0x06u, (uint16_t)GwPlayerConf[i].grpNo);
        PpcSth(ca + 0x08u, (uint16_t)GwPlayerConf[i].type);

        PpcSth(pa + 0x00u, bf0);
        PpcStb(pa + 0x02u, bf2);
        PpcStb(pa + 0x03u, (uint8_t)GwPlayer[i].handicap);
        PpcStb(pa + 0x04u, (uint8_t)GwPlayer[i].padNo);
        PpcStb(pa + 0x05u, (uint8_t)GwPlayer[i].capsule[0]);
        PpcStb(pa + 0x06u, (uint8_t)GwPlayer[i].capsule[1]);
        PpcStb(pa + 0x07u, (uint8_t)GwPlayer[i].capsule[2]);
        PpcSth(pa + 0x1Cu, (uint16_t)GwPlayer[i].coin);
        PpcSth(pa + 0x26u, (uint16_t)GwPlayer[i].mgCoin);
        PpcSth(pa + 0x28u, (uint16_t)GwPlayer[i].mgCoinBonus);
        PpcStw(pa + 0x2Cu, (uint32_t)GwPlayer[i].mgScore);
        PpcSth(pa + 0x30u, (uint16_t)GwPlayer[i].star);
    }
    {
        uint8_t b0 = (uint8_t)(((GwSystem.partyF & 1u) << 7) | ((GwSystem.tagF & 1u) << 6));
        uint16_t b2 = (uint16_t)((GwSystem.messSpeed & 3u));
        uint8_t b10 = (uint8_t)(((GwSystem.nextTime & 1u) << 7) | ((GwSystem.curTime & 1u) << 6));
        PpcStb(PPC_ADDR_GwSystem + 0x00u, b0);
        PpcStb(PPC_ADDR_GwSystem + 0x01u, GwSystem.storyComDif);
        PpcSth(PPC_ADDR_GwSystem + 0x02u, b2);
        PpcStb(PPC_ADDR_GwSystem + 0x04u, GwSystem.turnNo);
        PpcStb(PPC_ADDR_GwSystem + 0x05u, GwSystem.turnMax);
        PpcStb(PPC_ADDR_GwSystem + 0x10u, b10);
        PpcStb(PPC_ADDR_GwSystem + 0x34u, GwSystem.comKeyDelay);
        PpcSth(PPC_ADDR_GwSystem + 0x38u, GwSystem.mgNo);
        PpcSth(PPC_ADDR_GwSystem + 0x3Au, (uint16_t)GwSystem.subGameNo);
    }
    {
        uint8_t opt = (uint8_t)(((GwCommon.languageNo & 7u) << 5) | ((GwCommon.outputMode & 3u) << 3) |
                      ((GwCommon.vibrateF & 1u) << 2) | (GwCommon.mic & 3u));
        PpcStb(PPC_ADDR_GwCommon + 0x06u, opt);
        for (i = 0; i < 8; i++) {
            PpcStw(PPC_ADDR_GwCommon + 0x34u + (uint32_t)i * 4u, GwCommon.record[i]);
        }
    }
    for (i = 0; i < (int)(sizeof(CharDataDirTbl) / sizeof(unsigned int)); i++) {
        PpcStw(PPC_ADDR_CharDataDirTbl + (uint32_t)i * 4u, (uint32_t)((const unsigned int *)CharDataDirTbl)[i]);
    }
    for (i = 0; i <= MP6_CHARNO_MAX; i++) {
        if (CharHeadObjNameTbl[i]) {
            PpcStw(PPC_ADDR_CharHeadObjNameTbl + (uint32_t)i * 4u, PPC_INTERN_MES_PTR(CharHeadObjNameTbl[i]));
        }
    }
    for (i = 0; i < 32; i++) {
        int k;
        uint32_t wa = PPC_ADDR_Mp6WinData + (uint32_t)i * 0x200u;
        PpcStb(wa + 0x00u, Mp6WinData[i].stat);
        PpcSth(wa + 0x04u, (uint16_t)Mp6WinData[i].grpId);
        for (k = 0; k < 31; k++) {
            PpcSth(wa + 0x06u + (uint32_t)k * 2u, (uint16_t)Mp6WinData[i].sprId[k]);
        }
        PpcStw(wa + 0x54u, PpcAnimFromNative(Mp6WinData[i].animFrame[0]));
        PpcStw(wa + 0x58u, PpcAnimFromNative(Mp6WinData[i].animFrame[1]));
    }
}

void Mp6PpcSyncFromPpc(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        uint32_t pa = PPC_ADDR_GwPlayer + (uint32_t)i * 0x108u;
        GwPlayer[i].mgCoin      = (s16)PpcLha(pa + 0x26u);
        GwPlayer[i].mgCoinBonus = (s16)PpcLha(pa + 0x28u);
        GwPlayer[i].mgScore     = (s32)PpcLwz(pa + 0x2Cu);
    }
}

void Mp6PpcRuntimeStart(void)
{
    PpcResetOverlayPools();
    PpcRegisterEraSync(Mp6PpcSyncToPpc, Mp6PpcSyncFromPpc);
    Mp6PpcSyncToPpc();
}

/* --- 21 Native C -> m6_*.c (RARGS) Reverse Wrappers --- */
extern uint32_t GameMesInit(RARGS);
extern uint32_t GameMesExec(RARGS);
extern uint32_t MgNoGet(RARGS);
extern uint32_t MgScoreBoxInit(RARGS);
extern uint32_t MgScoreBoxPosSet(RARGS);
extern uint32_t MgSeqModeGet(RARGS);
extern uint32_t MgSeqWinnerSet(RARGS);
extern uint32_t MgActorCreate(RARGS);
extern uint32_t MgActorPosSet(RARGS);
extern uint32_t MgActorColMaskSet(RARGS);
extern uint32_t MgActorColAttrSet(RARGS);
extern uint32_t MgActorColAttrReset(RARGS);
extern uint32_t MgActorColMapMaskGet(RARGS);
extern uint32_t MgActorColMapMaskSet(RARGS);
extern uint32_t MgActorColMapPolyGet(RARGS);
extern uint32_t MgPlayerModeSet(RARGS);
extern uint32_t MgPlayerPadSet(RARGS);
extern uint32_t MgPlayerDespawn(RARGS);
extern uint32_t MgPlayerSpawn(RARGS);
extern uint32_t MgPlayerAttrSet(RARGS);
extern uint32_t MgPlayerAttrReset(RARGS);

void Mp6Nat_GameMesInit(void)     { Mp6PpcSyncToPpc(); GameMesInit(0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); Mp6PpcSyncFromPpc(); }
void Mp6Nat_GameMesExec(void)     { Mp6PpcSyncToPpc(); GameMesExec(0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); Mp6PpcSyncFromPpc(); }
s32  Mp6Nat_MgNoGet(s32 ovlNo)    { return (s32)MgNoGet((uint32_t)ovlNo, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgScoreBoxInit(void)  { MgScoreBoxInit(0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgScoreBoxPosSet(s16 id, f32 x, f32 y) {
    MgScoreBoxPosSet((uint32_t)(int32_t)id, 0,0,0,0,0,0,0, (double)x, (double)y, 0,0,0,0,0,0);
}
s32  Mp6Nat_MgSeqModeGet(void)    { return (s32)MgSeqModeGet(0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
s16  Mp6Nat_MgSeqWinnerSet(s16 n1, s16 n2, s16 n3, s16 n4) {
    return (s16)MgSeqWinnerSet((uint32_t)(int32_t)n1, (uint32_t)(int32_t)n2, (uint32_t)(int32_t)n3, (uint32_t)(int32_t)n4, 0,0,0,0, 0,0,0,0,0,0,0,0);
}
u32  Mp6Nat_MgActorCreate(const void *param, s32 mdl) {
    uint32_t pa = PPC_ADDR_SCRATCH_RET_POOL + 0x3000u;
    const f32 *fp = (const f32 *)param;
    const u32 *up = (const u32 *)param;
    memset(PpcMemPtr(pa, 32), 0, 32);
    if (param) {
        PpcStfs(pa + 0x00u, fp[0]);
        PpcStfs(pa + 0x04u, fp[1]);
        PpcStw(pa + 0x08u, up[2]);
        PpcStw(pa + 0x0Cu, up[3]);
        PpcStw(pa + 0x10u, up[4]);
        PpcStw(pa + 0x14u, up[5]);
        PpcStw(pa + 0x18u, up[6]);
        PpcStw(pa + 0x1Cu, up[7]);
    }
    return MgActorCreate(pa, (uint32_t)mdl, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
}
void Mp6Nat_MgActorPosSet(u32 actorAddr, const void *pos) {
    uint32_t va = PPC_ADDR_SCRATCH_RET_POOL + 0x3040u;
    PpcWriteVec(va, (const Vec *)pos);
    MgActorPosSet(actorAddr, va, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
}
void Mp6Nat_MgActorColMaskSet(u32 actorAddr, u32 mask)      { MgActorColMaskSet(actorAddr, mask, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgActorColAttrSet(u32 actorAddr, u32 mask)      { MgActorColAttrSet(actorAddr, mask, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgActorColAttrReset(u32 actorAddr, u32 mask)    { MgActorColAttrReset(actorAddr, mask, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
u32  Mp6Nat_MgActorColMapMaskGet(s32 no)                    { return MgActorColMapMaskGet((uint32_t)no, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgActorColMapMaskSet(s32 no, u32 mask)          { MgActorColMapMaskSet((uint32_t)no, mask, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
s32  Mp6Nat_MgActorColMapPolyGet(const void *p1, const void *p2, u32 mask, void *out) {
    uint32_t a1 = PPC_ADDR_SCRATCH_RET_POOL + 0x3060u;
    uint32_t a2 = PPC_ADDR_SCRATCH_RET_POOL + 0x3070u;
    uint32_t ao = PPC_ADDR_SCRATCH_RET_POOL + 0x3080u;
    uint32_t ok;
    PpcWriteVec(a1, (const Vec *)p1);
    PpcWriteVec(a2, (const Vec *)p2);
    memset(PpcMemPtr(ao, 32), 0, 32);
    ok = MgActorColMapPolyGet(a1, a2, mask, ao, 0,0,0,0, 0,0,0,0,0,0,0,0);
    if (out) {
        Vec v;
        PpcReadVec(ao, &v);
        memcpy(out, &v, 12);
        ((u32 *)out)[3] = PpcLwz(ao + 12u);
        ((u32 *)out)[4] = PpcLwz(ao + 16u);
    }
    return (s32)ok;
}
s32  Mp6Nat_MgPlayerModeSet(u32 playerAddr, int mode)       { return (s32)MgPlayerModeSet(playerAddr, (uint32_t)mode, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgPlayerPadSet(u32 playerAddr, int sx, int sy, int down, int btn) {
    MgPlayerPadSet(playerAddr, (uint32_t)sx, (uint32_t)sy, (uint32_t)down, (uint32_t)btn, 0,0,0, 0,0,0,0,0,0,0,0);
}
void Mp6Nat_MgPlayerDespawn(u32 playerAddr)                 { MgPlayerDespawn(playerAddr, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgPlayerSpawn(u32 playerAddr, const void *pos) {
    uint32_t va = PPC_ADDR_SCRATCH_RET_POOL + 0x30B0u;
    PpcWriteVec(va, (const Vec *)pos);
    MgPlayerSpawn(playerAddr, va, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
}
void Mp6Nat_MgPlayerAttrSet(u32 playerAddr, u32 attr)       { MgPlayerAttrSet(playerAddr, attr, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
void Mp6Nat_MgPlayerAttrReset(u32 playerAddr, u32 attr)     { MgPlayerAttrReset(playerAddr, attr, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }


extern u32 GWMikeActRecordGet(s16 recordNo);
uint32_t Mp6Thunk_GWMikeActRecordGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GWMikeActRecordGet((s16)a3);
    return res_;
}

extern u32 GWRecordGet(s32 recordNo);
uint32_t Mp6Thunk_GWRecordGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GWRecordGet((s32)a3);
    return res_;
}

extern void GWRecordSet(s32 recordNo, u32 value);
uint32_t Mp6Thunk_GWRecordSet(RARGS)
{
    GWRecordSet((s32)a3, (u32)a4);
    return 0u;
}

extern void GXDrawCylinder(u8 numEdges);
uint32_t Mp6Thunk_GXDrawCylinder(RARGS)
{
    GXDrawCylinder((u8)a3);
    return 0u;
}

extern void GXDrawSphere(u8 numMajor, u8 numMinor);
uint32_t Mp6Thunk_GXDrawSphere(RARGS)
{
    GXDrawSphere((u8)a3, (u8)a4);
    return 0u;
}

extern void Hu3DAmbColorSet(float r, float g, float b);
uint32_t Mp6Thunk_Hu3DAmbColorSet(RARGS)
{
    Hu3DAmbColorSet((float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *nearZ, float *farZ);
uint32_t Mp6Thunk_Hu3DCameraPerspectiveGet(RARGS)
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
uint32_t Mp6Thunk_Hu3DCameraPosGet(RARGS)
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

extern void Hu3DFbCopyExec(s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf);
uint32_t Mp6Thunk_Hu3DFbCopyExec(RARGS)
{
    uint32_t a_6 = a9;
    Hu3DFbCopyExec((s16)a3, (s16)a4, (s16)a5, (s16)a6, (GXTexFmt)a7, (s16)a8, (a_6 ? (void *)PpcMemPtr(a_6, 4) : NULL));
    return 0u;
}

extern void Hu3DFbCopyLayerSet(s16 layerNo, s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf);
uint32_t Mp6Thunk_Hu3DFbCopyLayerSet(RARGS)
{
    uint32_t a_7 = a10;
    Hu3DFbCopyLayerSet((s16)a3, (s16)a4, (s16)a5, (s16)a6, (s16)a7, (GXTexFmt)a8, (s16)a9, (a_7 ? (void *)PpcMemPtr(a_7, 4) : NULL));
    return 0u;
}

extern s16 Hu3DGLightParamGet(HU3DLIGHTID lightId, Vec *pos, Vec *dir, GXColor *color);
uint32_t Mp6Thunk_Hu3DGLightParamGet(RARGS)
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

extern void Hu3DLayerHookReset(s16 layerNo);
uint32_t Mp6Thunk_Hu3DLayerHookReset(RARGS)
{
    Hu3DLayerHookReset((s16)a3);
    return 0u;
}

extern HU3DMODELID Hu3DModelDieCreate(void *data);
uint32_t Mp6Thunk_Hu3DModelDieCreate(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(HU3DMODELID)Hu3DModelDieCreate((a_0 ? (void *)PpcMemPtr(a_0, 4) : NULL));
    return res_;
}

extern u8 Hu3DModelLightBitReset(s16 mdlId, s16 bit);
uint32_t Mp6Thunk_Hu3DModelLightBitReset(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)Hu3DModelLightBitReset((s16)a3, (s16)a4);
    return res_;
}

extern HU3DLIGHTID Hu3DModelLightIdGet(HU3DMODELID modelId, const char *objName);
uint32_t Mp6Thunk_Hu3DModelLightIdGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(HU3DLIGHTID)Hu3DModelLightIdGet((HU3DMODELID)a3, (a_1 ? (const char *)PpcMemPtr(a_1, 4) : NULL));
    return res_;
}

extern HU3DMODELID Hu3DModelLinkDieCreate(HU3DMODELID linkMdlId);
uint32_t Mp6Thunk_Hu3DModelLinkDieCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Hu3DModelLinkDieCreate((HU3DMODELID)a3);
    return res_;
}

extern void Hu3DModelMtxGet(HU3DMODELID modelId, Mtx *mtx);
uint32_t Mp6Thunk_Hu3DModelMtxGet(RARGS)
{
    uint32_t ma_1 = a4;
    Mtx mtx_1; PpcReadMtx(ma_1, mtx_1);
    Hu3DModelMtxGet((HU3DMODELID)a3, &mtx_1);
    if (ma_1) PpcWriteMtx(ma_1, mtx_1);
    return 0u;
}

extern void Hu3DModelMtxSet(s16 mdlId, Mtx mtx);
uint32_t Mp6Thunk_Hu3DModelMtxSet(RARGS)
{
    uint32_t ma_1 = a4;
    Mtx mtx_1; PpcReadMtx(ma_1, mtx_1);
    Hu3DModelMtxSet((s16)a3, mtx_1);
    if (ma_1) PpcWriteMtx(ma_1, mtx_1);
    return 0u;
}

extern void Hu3DModelObjPtrDraw(HU3DMODELID modelId, HSFOBJECT *objPtr, Mtx mtx);
uint32_t Mp6Thunk_Hu3DModelObjPtrDraw(RARGS)
{
    uint32_t ma_2 = a5;
    Mtx mtx_2; PpcReadMtx(ma_2, mtx_2);
    Hu3DModelObjPtrDraw((HU3DMODELID)a3, PpcHsfObjToNative(a4), mtx_2);
    if (ma_2) PpcWriteMtx(ma_2, mtx_2);
    return 0u;
}

extern void Hu3DModelPosGet(HU3DMODELID modelId, HuVecF *pos);
uint32_t Mp6Thunk_Hu3DModelPosGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Hu3DModelPosGet((HU3DMODELID)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Hu3DModelRotGet(HU3DMODELID modelId, HuVecF *rot);
uint32_t Mp6Thunk_Hu3DModelRotGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Hu3DModelRotGet((HU3DMODELID)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Hu3DModelScaleGet(HU3DMODELID modelId, HuVecF *scale);
uint32_t Mp6Thunk_Hu3DModelScaleGet(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Hu3DModelScaleGet((HU3DMODELID)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Hu3DModelShadowMapReset(HU3DMODELID modelId);
uint32_t Mp6Thunk_Hu3DModelShadowMapReset(RARGS)
{
    Hu3DModelShadowMapReset((HU3DMODELID)a3);
    return 0u;
}

extern void Hu3DModelShadowMapTPLvlSet(HU3DMODELID modelId, float tpLvl);
uint32_t Mp6Thunk_Hu3DModelShadowMapTPLvlSet(RARGS)
{
    Hu3DModelShadowMapTPLvlSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Hu3DMotionAttrSet(HU3DMOTID motId, u16 attr);
uint32_t Mp6Thunk_Hu3DMotionAttrSet(RARGS)
{
    Hu3DMotionAttrSet((HU3DMOTID)a3, (u16)a4);
    return 0u;
}

extern void Hu3DMotionClusterSpeedSet(HU3DMODELID modelId, s16 clusterNo, float speed);
uint32_t Mp6Thunk_Hu3DMotionClusterSpeedSet(RARGS)
{
    Hu3DMotionClusterSpeedSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern void Hu3DMotionClusterTimeSet(HU3DMODELID modelId, s16 clusterNo, float time);
uint32_t Mp6Thunk_Hu3DMotionClusterTimeSet(RARGS)
{
    Hu3DMotionClusterTimeSet((HU3DMODELID)a3, (s16)a4, (float)b1);
    return 0u;
}

extern float Hu3DMotionOverlayMaxTimeGet(HU3DMODELID modelId);
uint32_t Mp6Thunk_Hu3DMotionOverlayMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionOverlayMaxTimeGet((HU3DMODELID)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Hu3DMotionShiftTimeSet(HU3DMODELID modelId, float time);
uint32_t Mp6Thunk_Hu3DMotionShiftTimeSet(RARGS)
{
    Hu3DMotionShiftTimeSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Hu3DMotionTimingHookReset(HU3DMODELID modelId);
uint32_t Mp6Thunk_Hu3DMotionTimingHookReset(RARGS)
{
    Hu3DMotionTimingHookReset((HU3DMODELID)a3);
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
uint32_t Mp6Thunk_Hu3DMotionTimingHookSet(RARGS) {
    int slot = (s_timingHookNext++) & 7;
    s_timingHookModels[slot] = (HU3DMODELID)a3;
    s_timingHookHandles[slot] = a4;
    Hu3DMotionTimingHookSet((HU3DMODELID)a3, a4 ? PpcEraTimingHookBridge : NULL);
    return 0u;
}

extern void Hu3DObjHookSet(HU3DMODELID modelId, char *objName, void *hook);
uint32_t Mp6Thunk_Hu3DObjHookSet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t a_2 = a5;
    Hu3DObjHookSet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (a_2 ? (void *)PpcMemPtr(a_2, 4) : NULL));
    return 0u;
}

extern void Hu3DShadowColSet(u8 r, u8 g, u8 b);
uint32_t Mp6Thunk_Hu3DShadowColSet(RARGS)
{
    Hu3DShadowColSet((u8)a3, (u8)a4, (u8)a5);
    return 0u;
}

extern void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit);
uint32_t Mp6Thunk_Hu3DShadowMultiColSet(RARGS)
{
    Hu3DShadowMultiColSet((u8)a3, (u8)a4, (u8)a5, (s16)a6);
    return 0u;
}

extern void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s16 cameraBit);
uint32_t Mp6Thunk_Hu3DShadowMultiCreate(RARGS)
{
    Hu3DShadowMultiCreate((float)b1, (float)b2, (float)b3, (s16)a3);
    return 0u;
}

extern void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit);
uint32_t Mp6Thunk_Hu3DShadowMultiPosSet(RARGS)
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
uint32_t Mp6Thunk_Hu3DShadowMultiSizeSet(RARGS)
{
    Hu3DShadowMultiSizeSet((u16)a3, (s16)a4);
    return 0u;
}

extern void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit);
uint32_t Mp6Thunk_Hu3DShadowMultiTPLvlSet(RARGS)
{
    Hu3DShadowMultiTPLvlSet((float)b1, (s16)a3);
    return 0u;
}

extern void Hu3DShineSet(BOOL shineF);
uint32_t Mp6Thunk_Hu3DShineSet(RARGS)
{
    Hu3DShineSet((BOOL)a3);
    return 0u;
}

extern void Hu3DSubMotionReset(HU3DMODELID modelId);
uint32_t Mp6Thunk_Hu3DSubMotionReset(RARGS)
{
    Hu3DSubMotionReset((HU3DMODELID)a3);
    return 0u;
}

extern void Hu3DSubMotionSet(HU3DMODELID modelId, HU3DMOTID motId, float time);
uint32_t Mp6Thunk_Hu3DSubMotionSet(RARGS)
{
    Hu3DSubMotionSet((HU3DMODELID)a3, (HU3DMOTID)a4, (float)b1);
    return 0u;
}

extern void Hu3DSubMotionTimeSet(HU3DMODELID modelId, float time);
uint32_t Mp6Thunk_Hu3DSubMotionTimeSet(RARGS)
{
    Hu3DSubMotionTimeSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Hu3DTexLoad(void *buf, s16 w, s16 h, u32 format, GXTexWrapMode wrapS, GXTexWrapMode wrapT, BOOL filterF, GXTexMapID texMapId);
uint32_t Mp6Thunk_Hu3DTexLoad(RARGS)
{
    uint32_t a_0 = a3;
    Hu3DTexLoad((a_0 ? (void *)PpcMemPtr(a_0, 4) : NULL), (s16)a4, (s16)a5, (u32)a6, (GXTexWrapMode)a7, (GXTexWrapMode)a8, (BOOL)a9, (GXTexMapID)a10);
    return 0u;
}

extern void Hu3DWaterCreate(s16 type, void *tex1, void *tex2, void *tex3, BOOL flag, HuVecF *pos, HuVecF *scale);
uint32_t Mp6Thunk_Hu3DWaterCreate(RARGS)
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
uint32_t Mp6Thunk_Hu3DWaterGlowSet(RARGS)
{
    uint32_t ca_1 = a4;
    GXColor col_1 = PpcReadColor(ca_1);
    Hu3DWaterGlowSet((s16)a3, (ca_1 ? &col_1 : NULL));
    if (ca_1) PpcWriteColor(ca_1, col_1);
    return 0u;
}

uint32_t Mp6Thunk_Hu3DWaterIndTexMtxSet(RARGS) {
    float m[2][3];
    int r, c;
    if (!a3) return 0u;
    for (r = 0; r < 2; r++) for (c = 0; c < 3; c++) m[r][c] = (float)PpcLfs(a3 + (uint32_t)(r * 3 + c) * 4u);
    Hu3DWaterIndTexMtxSet(m);
    return 0u;
}

extern void Hu3DWaterPadYSet(float y);
uint32_t Mp6Thunk_Hu3DWaterPadYSet(RARGS)
{
    Hu3DWaterPadYSet((float)b1);
    return 0u;
}

extern void Hu3DWaterTexPosSet(float x, float y, float z);
uint32_t Mp6Thunk_Hu3DWaterTexPosSet(RARGS)
{
    Hu3DWaterTexPosSet((float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void Hu3DZClearLayerSet(s16 layerNo);
uint32_t Mp6Thunk_Hu3DZClearLayerSet(RARGS)
{
    Hu3DZClearLayerSet((s16)a3);
    return 0u;
}

extern void HuAudFXPlayDelayPan(int seId, u8 pan, u16 delay);
uint32_t Mp6Thunk_HuAudFXPlayDelayPan(RARGS)
{
    HuAudFXPlayDelayPan((int)a3, (u8)a4, (u16)a5);
    return 0u;
}

extern void HuMCClose(void);
uint32_t Mp6Thunk_HuMCClose(RARGS)
{
    HuMCClose();
    return 0u;
}

extern s16 HuMCContextCreate(char *path);
uint32_t Mp6Thunk_HuMCContextCreate(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(s16)HuMCContextCreate((a_0 ? (char *)PpcMemPtr(a_0, 4) : NULL));
    return res_;
}

extern s32 HuMCInit(s16 lang);
uint32_t Mp6Thunk_HuMCInit(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuMCInit((s16)a3);
    return res_;
}

static uint32_t s_mp6McCbHandle = 0;
static void PpcMp6McCallbackBridge(MP6MCRESP *resp) {
    uint32_t ra = PPC_ADDR_SCRATCH_RET_POOL + 0x3100u;
    if (!s_mp6McCbHandle || !resp) return;
    memset(PpcMemPtr(ra, 0x70u), 0, 0x70u);
    PpcSth(ra + 0x00u, (uint16_t)resp->result);
    PpcSth(ra + 0x02u, resp->conf);
    PpcSth(ra + 0x04u, (uint16_t)resp->nbrWords);
    if (resp->itemP) {
        PpcSth(ra + 0x60u, (uint16_t)(*resp->itemP));
        PpcStw(ra + 0x08u, ra + 0x60u);
    }
    PpcStw(ra + 0x0Cu, (uint32_t)resp->val);
    PpcRunToPpcSync();
    PpcCallIndirect(s_mp6McCbHandle, ra, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcRunFromPpcSync();
}
uint32_t Mp6Thunk_HuMCListenerCreate(RARGS) {
    s_mp6McCbHandle = a4;
    HuMCListenerCreate((s16)a3, a4 ? PpcMp6McCallbackBridge : NULL, (u8)a5);
    return 0u;
}

extern void HuMCListenerKill(void);
uint32_t Mp6Thunk_HuMCListenerKill(RARGS)
{
    HuMCListenerKill();
    return 0u;
}

extern s32 HuMCProbe(s32 chan);
uint32_t Mp6Thunk_HuMCProbe(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuMCProbe((s32)a3);
    return res_;
}

extern s32 HuMCResponseResultGet(void);
uint32_t Mp6Thunk_HuMCResponseResultGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuMCResponseResultGet();
    return res_;
}

extern void HuMCSelWinCreate(float posX, float posY);
uint32_t Mp6Thunk_HuMCSelWinCreate(RARGS)
{
    HuMCSelWinCreate((float)b1, (float)b2);
    return 0u;
}

extern s16 HuMCSelWinItemSet(u32 mesBase, s16 numItem, s16 padNo);
uint32_t Mp6Thunk_HuMCSelWinItemSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)HuMCSelWinItemSet((u32)a3, (s16)a4, (s16)a5);
    return res_;
}

extern void HuMCThresholdSet(s32 threshold);
uint32_t Mp6Thunk_HuMCThresholdSet(RARGS)
{
    HuMCThresholdSet((s32)a3);
    return 0u;
}

extern u16 HuPadStkDirGet(s16 padNo);
uint32_t Mp6Thunk_HuPadStkDirGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)HuPadStkDirGet((s16)a3);
    return res_;
}

extern u16 HuPadSubStkDirGet(s16 padNo);
uint32_t Mp6Thunk_HuPadSubStkDirGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u16)HuPadSubStkDirGet((s16)a3);
    return res_;
}

extern void HuSpr3DRotSet(s16 sprId, float x, float y, float z);
uint32_t Mp6Thunk_HuSpr3DRotSet(RARGS)
{
    HuSpr3DRotSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

extern void HuSprGrpAttrReset(HUSPRGRPID gid, u32 attr);
uint32_t Mp6Thunk_HuSprGrpAttrReset(RARGS)
{
    HuSprGrpAttrReset((HUSPRGRPID)a3, (u32)a4);
    return 0u;
}

extern void HuSprGrpAttrSet(HUSPRGRPID gid, u32 attr);
uint32_t Mp6Thunk_HuSprGrpAttrSet(RARGS)
{
    HuSprGrpAttrSet((HUSPRGRPID)a3, (u32)a4);
    return 0u;
}

extern void HuWinExClose(HUWINID winId);
uint32_t Mp6Thunk_HuWinExClose(RARGS)
{
    HuWinExClose((HUWINID)a3);
    return 0u;
}

extern HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame);
uint32_t Mp6Thunk_HuWinExCreateFrame(RARGS)
{
    uint32_t res_ = (uint32_t)(HUWINID)HuWinExCreateFrame((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern void HuWinExKill(HUWINID winId);
uint32_t Mp6Thunk_HuWinExKill(RARGS)
{
    HuWinExKill((HUWINID)a3);
    return 0u;
}

extern void HuWinExOpen(HUWINID winId);
uint32_t Mp6Thunk_HuWinExOpen(RARGS)
{
    HuWinExOpen((HUWINID)a3);
    return 0u;
}

extern void * Mp6ARAMtoMRAMFileRead(unsigned int dataNum, u32 memNum, HeapID heap);
uint32_t Mp6Thunk_Mp6ARAMtoMRAMFileRead(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6ARAMtoMRAMFileRead((unsigned int)a3, (u32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern s32 Mp6ArNone(u32 dir);
uint32_t Mp6Thunk_Mp6ArNone(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6ArNone((u32)a3);
    return res_;
}

extern void Mp6CameraCreate(int cameraBit);
uint32_t Mp6Thunk_Mp6CameraCreate(RARGS)
{
    Mp6CameraCreate((int)a3);
    return 0u;
}

extern u32 Mp6CharAttrGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharAttrGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)Mp6CharAttrGet((s16)a3);
    return res_;
}

extern void Mp6CharEffectCryCreate(s16 cameraBit, HuVecF *pos, HuVecF *offset, float scale);
uint32_t Mp6Thunk_Mp6CharEffectCryCreate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Mp6CharEffectCryCreate((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL), (va_2 ? (HuVecF *)&vec_2 : NULL), (float)b1);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern void Mp6CharEffectDustCreate(s16 cameraBit, float scale, HuVecF *pos);
uint32_t Mp6Thunk_Mp6CharEffectDustCreate(RARGS)
{
    uint32_t va_2 = a4;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Mp6CharEffectDustCreate((s16)a3, (float)b1, (va_2 ? (HuVecF *)&vec_2 : NULL));
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern void Mp6CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale);
uint32_t Mp6Thunk_Mp6CharEffectSmokeCreateScale(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp6CharEffectSmokeCreateScale((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL), (float)b1);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern s32 Mp6CharFXPlay(s16 charNo, s16 seId);
uint32_t Mp6Thunk_Mp6CharFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6CharFXPlay((s16)a3, (s16)a4);
    return res_;
}

extern s32 Mp6CharFXPlayPan(s16 charNo, s16 seId, s16 pan);
uint32_t Mp6Thunk_Mp6CharFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6CharFXPlayPan((s16)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp6CharFXPlayVolPan(s16 charNo, s16 seId, s16 vol, s16 pan);
uint32_t Mp6Thunk_Mp6CharFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6CharFXPlayVolPan((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return res_;
}

extern s16 Mp6CharLightCreateV(HuVecF *pos, HuVecF *dir, GXColor *color);
uint32_t Mp6Thunk_Mp6CharLightCreateV(RARGS)
{
    uint32_t va_0 = a3;
    Vec vec_0; PpcReadVec(va_0, &vec_0);
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t ca_2 = a5;
    GXColor col_2 = PpcReadColor(ca_2);
    uint32_t res_ = (uint32_t)(s16)Mp6CharLightCreateV((va_0 ? (HuVecF *)&vec_0 : NULL), (va_1 ? (HuVecF *)&vec_1 : NULL), (ca_2 ? &col_2 : NULL));
    if (va_0) PpcWriteVec(va_0, &vec_0);
    if (va_1) PpcWriteVec(va_1, &vec_1);
    if (ca_2) PpcWriteColor(ca_2, col_2);
    return res_;
}

extern void Mp6CharLightInfinitytSet(void);
uint32_t Mp6Thunk_Mp6CharLightInfinitytSet(RARGS)
{
    Mp6CharLightInfinitytSet();
    return 0u;
}

extern void Mp6CharLightStaticSet(BOOL staticF);
uint32_t Mp6Thunk_Mp6CharLightStaticSet(RARGS)
{
    Mp6CharLightStaticSet((BOOL)a3);
    return 0u;
}

extern void Mp6CharLoseVoicePlay(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
uint32_t Mp6Thunk_Mp6CharLoseVoicePlay(RARGS)
{
    Mp6CharLoseVoicePlay((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return 0u;
}

extern void Mp6CharModelAttrReset(s16 charNo, u32 attr);
uint32_t Mp6Thunk_Mp6CharModelAttrReset(RARGS)
{
    Mp6CharModelAttrReset((s16)a3, (u32)a4);
    return 0u;
}

extern void Mp6CharModelAttrSet(s16 charNo, u32 attr);
uint32_t Mp6Thunk_Mp6CharModelAttrSet(RARGS)
{
    Mp6CharModelAttrSet((s16)a3, (u32)a4);
    return 0u;
}

extern HU3DMODELID Mp6CharModelCreate(s16 charNo, s16 model);
uint32_t Mp6Thunk_Mp6CharModelCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Mp6CharModelCreate((s16)a3, (s16)a4);
    return res_;
}

extern void Mp6CharModelCryCreate(s16 charNo, float yOfs, float ofsY);
uint32_t Mp6Thunk_Mp6CharModelCryCreate(RARGS)
{
    Mp6CharModelCryCreate((s16)a3, (float)b1, (float)b2);
    return 0u;
}

extern void Mp6CharModelDataClose(s16 charNo);
uint32_t Mp6Thunk_Mp6CharModelDataClose(RARGS)
{
    Mp6CharModelDataClose((s16)a3);
    return 0u;
}

extern char ** Mp6CharModelEyeBmpGet(s16 charNo, s16 model);
uint32_t Mp6Thunk_Mp6CharModelEyeBmpGet(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6CharModelEyeBmpGet((s16)a3, (s16)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void Mp6CharModelFxFlagSet(s16 charNo, BOOL fxFlag);
uint32_t Mp6Thunk_Mp6CharModelFxFlagSet(RARGS)
{
    Mp6CharModelFxFlagSet((s16)a3, (BOOL)a4);
    return 0u;
}

extern float Mp6CharModelHeightGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharModelHeightGet(RARGS)
{
    double res_ = (double)Mp6CharModelHeightGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp6CharModelHitCreate(s16 charNo);
uint32_t Mp6Thunk_Mp6CharModelHitCreate(RARGS)
{
    Mp6CharModelHitCreate((s16)a3);
    return 0u;
}

extern void Mp6CharModelHookDustCreate(s16 charNo, char *objName);
uint32_t Mp6Thunk_Mp6CharModelHookDustCreate(RARGS)
{
    uint32_t a_1 = a4;
    Mp6CharModelHookDustCreate((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return 0u;
}

extern char * Mp6CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
uint32_t Mp6Thunk_Mp6CharModelItemHookGet(RARGS)
{
    const char *res_ = Mp6CharModelItemHookGet((s16)a3, (s16)a4, (s16)a5);
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

extern void Mp6CharModelKill(s16 charNo);
uint32_t Mp6Thunk_Mp6CharModelKill(RARGS)
{
    Mp6CharModelKill((s16)a3);
    return 0u;
}

extern void Mp6CharModelLandDustCreate(s16 charNo, HuVecF *pos);
uint32_t Mp6Thunk_Mp6CharModelLandDustCreate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp6CharModelLandDustCreate((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Mp6CharModelLandDustCreateStep(s16 charNo, HuVecF *pos);
uint32_t Mp6Thunk_Mp6CharModelLandDustCreateStep(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp6CharModelLandDustCreateStep((s16)a3, (va_1 ? (HuVecF *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

uint32_t Mp6Thunk_Mp6CharModelMotListCreate(RARGS) {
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
    mdl = Mp6CharModelMotListCreate((s16)a3, (s16)a4, a5 ? mots : NULL, a6 ? ids : NULL);
    if (a6) {
        for (i = 0; i < n; i++) PpcSth(a6 + (uint32_t)i * 2u, (uint16_t)ids[i]);
    }
    return (uint32_t)(int32_t)mdl;
}

extern void Mp6CharModelStepSet(s16 charNo, s16 step);
uint32_t Mp6Thunk_Mp6CharModelStepSet(RARGS)
{
    Mp6CharModelStepSet((s16)a3, (s16)a4);
    return 0u;
}

extern s32 Mp6CharModelTimingHookNoGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharModelTimingHookNoGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6CharModelTimingHookNoGet((s16)a3);
    return res_;
}

extern void Mp6CharModelVoiceFlagSet(s16 charNo, BOOL fxFlag);
uint32_t Mp6Thunk_Mp6CharModelVoiceFlagSet(RARGS)
{
    Mp6CharModelVoiceFlagSet((s16)a3, (BOOL)a4);
    return 0u;
}

extern void Mp6CharModelVoicePanSet(s16 charNo, s16 pan);
uint32_t Mp6Thunk_Mp6CharModelVoicePanSet(RARGS)
{
    Mp6CharModelVoicePanSet((s16)a3, (s16)a4);
    return 0u;
}

extern void Mp6CharModelVoiceVolSet(s16 charNo, s16 vol);
uint32_t Mp6Thunk_Mp6CharModelVoiceVolSet(RARGS)
{
    Mp6CharModelVoiceVolSet((s16)a3, (s16)a4);
    return 0u;
}

extern HU3DMOTID Mp6CharMotionCreate(s16 charNo, unsigned int dataNum);
uint32_t Mp6Thunk_Mp6CharMotionCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMOTID)Mp6CharMotionCreate((s16)a3, (unsigned int)a4);
    return res_;
}

extern void Mp6CharMotionDataClose(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionDataClose(RARGS)
{
    Mp6CharMotionDataClose((s16)a3);
    return 0u;
}

extern BOOL Mp6CharMotionEndCheck(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)Mp6CharMotionEndCheck((s16)a3);
    return res_;
}

extern s16 Mp6CharMotionExtraTimeGet(s16 charNo, int motNo);
uint32_t Mp6Thunk_Mp6CharMotionExtraTimeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp6CharMotionExtraTimeGet((s16)a3, (int)a4);
    return res_;
}

extern void Mp6CharMotionKill(s16 charNo, unsigned int motId);
uint32_t Mp6Thunk_Mp6CharMotionKill(RARGS)
{
    Mp6CharMotionKill((s16)a3, (unsigned int)a4);
    return 0u;
}

extern float Mp6CharMotionMaxTimeGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionMaxTimeGet(RARGS)
{
    double res_ = (double)Mp6CharMotionMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp6CharMotionSet(s16 charNo, HU3DMOTID motId);
uint32_t Mp6Thunk_Mp6CharMotionSet(RARGS)
{
    Mp6CharMotionSet((s16)a3, (HU3DMOTID)a4);
    return 0u;
}

extern HU3DMOTID Mp6CharMotionShiftIDGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionShiftIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMOTID)Mp6CharMotionShiftIDGet((s16)a3);
    return res_;
}

extern void Mp6CharMotionShiftSet(s16 charNo, HU3DMOTID motId, float start, float end, u32 attr);
uint32_t Mp6Thunk_Mp6CharMotionShiftSet(RARGS)
{
    Mp6CharMotionShiftSet((s16)a3, (HU3DMOTID)a4, (float)b1, (float)b2, (u32)a5);
    return 0u;
}

extern float Mp6CharMotionShiftTimeGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionShiftTimeGet(RARGS)
{
    double res_ = (double)Mp6CharMotionShiftTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp6CharMotionSpeedSet(s16 charNo, float speed);
uint32_t Mp6Thunk_Mp6CharMotionSpeedSet(RARGS)
{
    Mp6CharMotionSpeedSet((s16)a3, (float)b1);
    return 0u;
}

extern void Mp6CharMotionStartEndSet(s16 charNo, float start, float end);
uint32_t Mp6Thunk_Mp6CharMotionStartEndSet(RARGS)
{
    Mp6CharMotionStartEndSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

extern float Mp6CharMotionTimeGet(s16 charNo);
uint32_t Mp6Thunk_Mp6CharMotionTimeGet(RARGS)
{
    double res_ = (double)Mp6CharMotionTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

extern void Mp6CharMotionTimeSet(s16 charNo, float time);
uint32_t Mp6Thunk_Mp6CharMotionTimeSet(RARGS)
{
    Mp6CharMotionTimeSet((s16)a3, (float)b1);
    return 0u;
}

extern s16 Mp6CharMotionTotalTimeGet(s16 charNo, int motNo);
uint32_t Mp6Thunk_Mp6CharMotionTotalTimeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp6CharMotionTotalTimeGet((s16)a3, (int)a4);
    return res_;
}

extern void Mp6CharMotionUpdateSet(s16 charNo, unsigned int dataNum, BOOL updateF);
uint32_t Mp6Thunk_Mp6CharMotionUpdateSet(RARGS)
{
    Mp6CharMotionUpdateSet((s16)a3, (unsigned int)a4, (BOOL)a5);
    return 0u;
}

extern void Mp6CharMotionVoiceOnSet(s16 charNo, s16 motNo, BOOL voiceOn);
uint32_t Mp6Thunk_Mp6CharMotionVoiceOnSet(RARGS)
{
    Mp6CharMotionVoiceOnSet((s16)a3, (s16)a4, (BOOL)a5);
    return 0u;
}

extern void Mp6CharWinLoseVoicePlay(s16 charNo, unsigned int motId, s16 seId);
uint32_t Mp6Thunk_Mp6CharWinLoseVoicePlay(RARGS)
{
    Mp6CharWinLoseVoicePlay((s16)a3, (unsigned int)a4, (s16)a5);
    return 0u;
}

extern void Mp6DataDirClose(s32 dataNum);
uint32_t Mp6Thunk_Mp6DataDirClose(RARGS)
{
    Mp6DataDirClose((s32)a3);
    return 0u;
}

extern void * Mp6DataReadNum(s32 dataNum, s32 memNum);
uint32_t Mp6Thunk_Mp6DataReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6DataReadNum((s32)a3, (s32)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void * Mp6DataReadNumHeapShortForce(s32 dataNum, s32 memNum, HeapID heap);
uint32_t Mp6Thunk_Mp6DataReadNumHeapShortForce(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6DataReadNumHeapShortForce((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern void * Mp6DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap);
uint32_t Mp6Thunk_Mp6DataSelHeapReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6DataSelHeapReadNum((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern s16 Mp6EspEntry(unsigned int dataNum, s16 prio, s16 bank);
uint32_t Mp6Thunk_Mp6EspEntry(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Mp6EspEntry((unsigned int)a3, (s16)a4, (s16)a5);
    return res_;
}

uint32_t Mp6Thunk_Mp6Fabs(RARGS) { g_ppcRecompF1 = fabs(b1); return 0u; }

extern s32 Mp6FlagCheck(u32 flag);
uint32_t Mp6Thunk_Mp6FlagCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6FlagCheck((u32)a3);
    return res_;
}

extern void Mp6GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
uint32_t Mp6Thunk_Mp6GLightSpotSet(RARGS)
{
    Mp6GLightSpotSet((HU3DLIGHTID)a3, (GXSpotFn)a4, (float)b1);
    return 0u;
}

uint32_t Mp6Thunk_Mp6GameSysInit(RARGS) {
    PpcRunFromPpcSync();
    Mp6GameSysInit(PpcProcToNative(a3));
    PpcRunToPpcSync();
    return 0u;
}

extern int Mp6HuAudBGMPlay(s16 musId);
uint32_t Mp6Thunk_Mp6HuAudBGMPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudBGMPlay((s16)a3);
    return res_;
}

extern int Mp6HuAudFXEmiterPlay(int seId, Vec *pos);
uint32_t Mp6Thunk_Mp6HuAudFXEmiterPlay(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    uint32_t res_ = (uint32_t)(int)Mp6HuAudFXEmiterPlay((int)a3, (va_1 ? (Vec *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return res_;
}

extern void Mp6HuAudFXEmiterUpDate(int handle, Vec *pos);
uint32_t Mp6Thunk_Mp6HuAudFXEmiterUpDate(RARGS)
{
    uint32_t va_1 = a4;
    Vec vec_1; PpcReadVec(va_1, &vec_1);
    Mp6HuAudFXEmiterUpDate((int)a3, (va_1 ? (Vec *)&vec_1 : NULL));
    if (va_1) PpcWriteVec(va_1, &vec_1);
    return 0u;
}

extern void Mp6HuAudFXFadeOut(int handle, s32 speed);
uint32_t Mp6Thunk_Mp6HuAudFXFadeOut(RARGS)
{
    Mp6HuAudFXFadeOut((int)a3, (s32)a4);
    return 0u;
}

extern void Mp6HuAudFXPanning(int handle, s16 pan);
uint32_t Mp6Thunk_Mp6HuAudFXPanning(RARGS)
{
    Mp6HuAudFXPanning((int)a3, (s16)a4);
    return 0u;
}

extern s32 Mp6HuAudFXPitchSet(int handle, s16 pitch);
uint32_t Mp6Thunk_Mp6HuAudFXPitchSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6HuAudFXPitchSet((int)a3, (s16)a4);
    return res_;
}

extern int Mp6HuAudFXPlay(int seId);
uint32_t Mp6Thunk_Mp6HuAudFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudFXPlay((int)a3);
    return res_;
}

extern int Mp6HuAudFXPlayPan(int seId, s16 pan);
uint32_t Mp6Thunk_Mp6HuAudFXPlayPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudFXPlayPan((int)a3, (s16)a4);
    return res_;
}

extern int Mp6HuAudFXPlayVol(int seId, s16 vol);
uint32_t Mp6Thunk_Mp6HuAudFXPlayVol(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudFXPlayVol((int)a3, (s16)a4);
    return res_;
}

extern int Mp6HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);
uint32_t Mp6Thunk_Mp6HuAudFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudFXPlayVolPan((int)a3, (s16)a4, (s16)a5);
    return res_;
}

extern s32 Mp6HuAudFXStatusGet(int handle);
uint32_t Mp6Thunk_Mp6HuAudFXStatusGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6HuAudFXStatusGet((int)a3);
    return res_;
}

extern void Mp6HuAudFXStop(int handle);
uint32_t Mp6Thunk_Mp6HuAudFXStop(RARGS)
{
    Mp6HuAudFXStop((int)a3);
    return 0u;
}

extern s32 Mp6HuAudFXVolSet(int handle, s16 vol);
uint32_t Mp6Thunk_Mp6HuAudFXVolSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6HuAudFXVolSet((int)a3, (s16)a4);
    return res_;
}

extern int Mp6HuAudJinglePlay(s16 jingleNo);
uint32_t Mp6Thunk_Mp6HuAudJinglePlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudJinglePlay((s16)a3);
    return res_;
}

extern int Mp6HuAudSStreamChanPlay(s16 streamId, s16 chan);
uint32_t Mp6Thunk_Mp6HuAudSStreamChanPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudSStreamChanPlay((s16)a3, (s16)a4);
    return res_;
}

extern void Mp6HuAudSStreamFadeOut(int handle, s32 speed);
uint32_t Mp6Thunk_Mp6HuAudSStreamFadeOut(RARGS)
{
    Mp6HuAudSStreamFadeOut((int)a3, (s32)a4);
    return 0u;
}

extern void Mp6HuAudSStreamPauseFadeOut(int handle, BOOL pause, s32 speed);
uint32_t Mp6Thunk_Mp6HuAudSStreamPauseFadeOut(RARGS)
{
    Mp6HuAudSStreamPauseFadeOut((int)a3, (BOOL)a4, (s32)a5);
    return 0u;
}

extern int Mp6HuAudSStreamPlay(s16 streamId);
uint32_t Mp6Thunk_Mp6HuAudSStreamPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)Mp6HuAudSStreamPlay((s16)a3);
    return res_;
}

extern void Mp6HuAudSStreamStop(int handle);
uint32_t Mp6Thunk_Mp6HuAudSStreamStop(RARGS)
{
    Mp6HuAudSStreamStop((int)a3);
    return 0u;
}

extern void Mp6HuAudSStreamVolSet(int handle, u8 vol, u32 speed);
uint32_t Mp6Thunk_Mp6HuAudSStreamVolSet(RARGS)
{
    Mp6HuAudSStreamVolSet((int)a3, (u8)a4, (u32)a5);
    return 0u;
}

uint32_t Mp6Thunk_Mp6InitObjMan(RARGS) {
    PpcRunFromPpcSync();
    HUPROCESS *p = Mp6InitObjMan((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return PpcProcFromNative(p);
}

extern void Mp6LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff);
uint32_t Mp6Thunk_Mp6LLightSpotSet(RARGS)
{
    Mp6LLightSpotSet((HU3DMODELID)a3, (HU3DLIGHTID)a4, (GXSpotFn)a5, (float)b1);
    return 0u;
}

extern void * Mp6MemDirectMalloc(HeapID heap, s32 size);
uint32_t Mp6Thunk_Mp6MemDirectMalloc(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp6MemDirectMalloc((HeapID)a3, (s32)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

extern char * Mp6MesPtrGet(u32 mess);
uint32_t Mp6Thunk_Mp6MesPtrGet(RARGS)
{
    const char *res_ = Mp6MesPtrGet((u32)a3);
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

extern void Mp6ModelHookObjReset(HU3DMODELID modelId, char *objName);
uint32_t Mp6Thunk_Mp6ModelHookObjReset(RARGS)
{
    uint32_t a_1 = a4;
    Mp6ModelHookObjReset((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL));
    return 0u;
}

extern void Mp6ModelHookSet(HU3DMODELID modelId, char *objName, HU3DMODELID hookMdlId);
uint32_t Mp6Thunk_Mp6ModelHookSet(RARGS)
{
    uint32_t a_1 = a4;
    Mp6ModelHookSet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (HU3DMODELID)a5);
    return 0u;
}

extern void Mp6ModelObjMtxGet(HU3DMODELID modelId, char *objName, Mtx mtx);
uint32_t Mp6Thunk_Mp6ModelObjMtxGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t ma_2 = a5;
    Mtx mtx_2; PpcReadMtx(ma_2, mtx_2);
    Mp6ModelObjMtxGet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), mtx_2);
    if (ma_2) PpcWriteMtx(ma_2, mtx_2);
    return 0u;
}

extern void Mp6ModelObjPosGet(HU3DMODELID modelId, char *objName, Vec *pos);
uint32_t Mp6Thunk_Mp6ModelObjPosGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t va_2 = a5;
    Vec vec_2; PpcReadVec(va_2, &vec_2);
    Mp6ModelObjPosGet((HU3DMODELID)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (va_2 ? (Vec *)&vec_2 : NULL));
    if (va_2) PpcWriteVec(va_2, &vec_2);
    return 0u;
}

extern s32 Mp6MotionEndCheck(HU3DMODELID modelId);
uint32_t Mp6Thunk_Mp6MotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6MotionEndCheck((HU3DMODELID)a3);
    return res_;
}

extern void Mp6MotionForceSet(s16 modelId, char *objName, u32 attr, float val);
uint32_t Mp6Thunk_Mp6MotionForceSet(RARGS)
{
    uint32_t a_1 = a4;
    Mp6MotionForceSet((s16)a3, (a_1 ? (char *)PpcMemPtr(a_1, 4) : NULL), (u32)a5, (float)b1);
    return 0u;
}

extern void Mp6MotionKill(HU3DMOTID motId);
uint32_t Mp6Thunk_Mp6MotionKill(RARGS)
{
    Mp6MotionKill((HU3DMOTID)a3);
    return 0u;
}

extern void Mp6MotionSet(HU3DMODELID modelId, HU3DMOTID motId);
uint32_t Mp6Thunk_Mp6MotionSet(RARGS)
{
    Mp6MotionSet((HU3DMODELID)a3, (HU3DMOTID)a4);
    return 0u;
}

uint32_t Mp6Thunk_Mp6OvlReturn(RARGS) {
    PpcRunFromPpcSync();
    Mp6OvlReturn((s16)a3);
    return 0u;
}

uint32_t Mp6Thunk_Mp6OvlReturnEx(RARGS) {
    PpcRunFromPpcSync();
    Mp6OvlReturnEx((s16)a3, (s16)a4);
    return 0u;
}

extern void Mp6ParticleColSet(HU3DMODELID modelId, u8 r, u8 g, u8 b);
uint32_t Mp6Thunk_Mp6ParticleColSet(RARGS)
{
    Mp6ParticleColSet((HU3DMODELID)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

extern HU3DMODELID Mp6ParticleCreate(ANIMDATA *anim, s16 maxCnt);
uint32_t Mp6Thunk_Mp6ParticleCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(HU3DMODELID)Mp6ParticleCreate(PpcAnimToNative(a3), (s16)a4);
    return res_;
}

extern void Mp6ParticleScaleSet(HU3DMODELID modelId, float scale);
uint32_t Mp6Thunk_Mp6ParticleScaleSet(RARGS)
{
    Mp6ParticleScaleSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Mp6ParticleTPLvlSet(HU3DMODELID modelId, float tpLvl);
uint32_t Mp6Thunk_Mp6ParticleTPLvlSet(RARGS)
{
    Mp6ParticleTPLvlSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

extern void Mp6ParticleZRotSet(HU3DMODELID modelId, float zRot);
uint32_t Mp6Thunk_Mp6ParticleZRotSet(RARGS)
{
    Mp6ParticleZRotSet((HU3DMODELID)a3, (float)b1);
    return 0u;
}

uint32_t Mp6Thunk_Mp6PrcChildCreate(RARGS) {
    return PpcProcFromNative(Mp6PrcChildCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6, PpcProcToNative(a7)));
}

uint32_t Mp6Thunk_Mp6PrcCreate(RARGS) {
    return PpcProcFromNative(Mp6PrcCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6));
}

uint32_t Mp6Thunk_Mp6Sqrt(RARGS) { g_ppcRecompF1 = (b1 > 0.0) ? sqrt(b1) : 0.0; return 0u; }

extern void Mp6WinInit(s32 messDataNo);
uint32_t Mp6Thunk_Mp6WinInit(RARGS)
{
    Mp6WinInit((s32)a3);
    return 0u;
}

extern void Mp6WinInsertMesSet(HUWINID winId, u32 mess, s16 insertNo);
uint32_t Mp6Thunk_Mp6WinInsertMesSet(RARGS)
{
    Mp6WinInsertMesSet((HUWINID)a3, (u32)a4, (s16)a5);
    return 0u;
}

extern void Mp6WinMesMaxSizeBetGet(HuVec2f *maxSize, u32 messStart, u32 messEnd);
uint32_t Mp6Thunk_Mp6WinMesMaxSizeBetGet(RARGS)
{
    uint32_t v2a_0 = a3;
    HuVec2f v2_0; PpcReadVec2(v2a_0, &v2_0);
    Mp6WinMesMaxSizeBetGet((v2a_0 ? (HuVec2f *)&v2_0 : NULL), (u32)a4, (u32)a5);
    if (v2a_0) PpcWriteVec2(v2a_0, &v2_0);
    return 0u;
}

uint32_t Mp6Thunk_Mp6WinMesMaxSizeGet(RARGS) {
    HuVec2f sz = { 0.0f, 0.0f };
    Mp6WinMesMaxSizeGet((s16)a3, &sz, a5, a6, a7, a8, a9, a10);
    if (a4) PpcWriteVec2(a4, &sz);
    return 0u;
}

extern void Mp6WinMesSet(HUWINID winId, u32 mess);
uint32_t Mp6Thunk_Mp6WinMesSet(RARGS)
{
    Mp6WinMesSet((HUWINID)a3, (u32)a4);
    return 0u;
}

extern u8 Mp6WipeCheck(void);
uint32_t Mp6Thunk_Mp6WipeCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)Mp6WipeCheck();
    return res_;
}

extern void Mp6WipeCreate(s16 mode, s16 type, s16 maxTime);
uint32_t Mp6Thunk_Mp6WipeCreate(RARGS)
{
    Mp6WipeCreate((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

extern s32 Mp6_CharFXPlay(s16 charNo, s16 seId, u8 voiceFlag);
uint32_t Mp6Thunk_Mp6_CharFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp6_CharFXPlay((s16)a3, (s16)a4, (u8)a5);
    return res_;
}

extern s32 Mp6msmSeSetParam(int handle, MSM_SEPARAM *param);
uint32_t Mp6Thunk_Mp6msmSeSetParam(RARGS)
{
    uint32_t spa_1 = a4;
    MSM_SEPARAM sp_1; memset(&sp_1, 0, sizeof(sp_1));
    if (spa_1) { sp_1.flag = (s32)PpcLwz(spa_1 + 0u); sp_1.vol = (s8)PpcLbz(spa_1 + 4u); sp_1.pan = (s8)PpcLbz(spa_1 + 5u); sp_1.pitch = (s16)PpcLha(spa_1 + 6u); sp_1.span = (s8)PpcLbz(spa_1 + 8u); PpcReadVec(spa_1 + 16u, &sp_1.pos); }
    uint32_t res_ = (uint32_t)(s32)Mp6msmSeSetParam((int)a3, (spa_1 ? &sp_1 : NULL));
    return res_;
}

extern u8 WipeCheckIn(void);
uint32_t Mp6Thunk_WipeCheckIn(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)WipeCheckIn();
    return res_;
}

extern void __msl_assertion_failed(const char *cond, const char *file, const char *func, int line);
uint32_t Mp6Thunk___msl_assertion_failed(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t a_1 = a4;
    uint32_t a_2 = a5;
    __msl_assertion_failed((a_0 ? (const char *)PpcMemPtr(a_0, 4) : NULL), (a_1 ? (const char *)PpcMemPtr(a_1, 4) : NULL), (a_2 ? (const char *)PpcMemPtr(a_2, 4) : NULL), (int)a6);
    return 0u;
}

extern u32 frandom(u32 seed);
uint32_t Mp6Thunk_frandom(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)frandom((u32)a3);
    return res_;
}

extern s32 mbPlayerRankGet(s32 playerNo);
uint32_t Mp6Thunk_mbPlayerRankGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)mbPlayerRankGet((s32)a3);
    return res_;
}

extern BOOL omCameraViewCheck(u32 cameraBit);
uint32_t Mp6Thunk_omCameraViewCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)omCameraViewCheck((u32)a3);
    return res_;
}

extern s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp6Thunk_omCameraViewMove(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMove((cva_0 ? &cv_0 : NULL), (s32)a4, (s16)a5);
    return res_;
}

extern s16 omCameraViewMoveMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time, s16 moveType);
uint32_t Mp6Thunk_omCameraViewMoveMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveMulti((u32)a3, (cva_1 ? &cv_1 : NULL), (s32)a5, (s16)a6);
    return res_;
}

extern s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 time);
uint32_t Mp6Thunk_omCameraViewMoveSimple(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveSimple((cva_0 ? &cv_0 : NULL), (s32)a4);
    return res_;
}

extern s16 omCameraViewMoveSimpleMulti(u32 cameraBit, OMCAMERAVIEW *view, s32 time);
uint32_t Mp6Thunk_omCameraViewMoveSimpleMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    uint32_t res_ = (uint32_t)(s16)omCameraViewMoveSimpleMulti((u32)a3, (cva_1 ? &cv_1 : NULL), (s32)a5);
    return res_;
}

extern void omCameraViewSet(OMCAMERAVIEW *view);
uint32_t Mp6Thunk_omCameraViewSet(RARGS)
{
    uint32_t cva_0 = a3;
    OMCAMERAVIEW cv_0; memset(&cv_0, 0, sizeof(cv_0));
    if (cva_0) { PpcReadVec(cva_0, (Vec *)&cv_0.center); PpcReadVec(cva_0 + 12u, (Vec *)&cv_0.rot); cv_0.zoom = (float)PpcLfs(cva_0 + 24u); }
    omCameraViewSet((cva_0 ? &cv_0 : NULL));
    return 0u;
}

extern void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view);
uint32_t Mp6Thunk_omCameraViewSetMulti(RARGS)
{
    uint32_t cva_1 = a4;
    OMCAMERAVIEW cv_1; memset(&cv_1, 0, sizeof(cv_1));
    if (cva_1) { PpcReadVec(cva_1, (Vec *)&cv_1.center); PpcReadVec(cva_1 + 12u, (Vec *)&cv_1.rot); cv_1.zoom = (float)PpcLfs(cva_1 + 24u); }
    omCameraViewSetMulti((s16)a3, (cva_1 ? &cv_1 : NULL));
    return 0u;
}
