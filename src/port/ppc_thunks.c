/* ==========================================================================
 * PPC64 Runtime Tables, Global Shadows, Hook Bridges, & Special Thunks
 * ========================================================================== */

#include "types.h"
#include "dolphin.h"
#include "port/ppcrecomp64.h"
#include "port/ppc_thunks.h"
#include "port/byteswap.h"
#include "REL/board_executor.h"
#include "game/audio.h"
#include "game/armem.h"
#include "game/bowser_mode.h"
#include "game/card.h"
#include "game/charhook.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/disp.h"
#include "game/dvd.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/hsfex.h"
#include "game/hsfformat.h"
#include "game/hsfload.h"
#include "game/hsfman.h"
#include "game/hu3d.h"
#include "game/hu3dmp7.h"
#include "game/init.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/msm.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/saveload.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "game/board/ally.h"
#include "game/board/audio.h"
#include "game/board/battle.h"
#include "game/board/boo.h"
#include "game/board/boo_house.h"
#include "game/board/bowser.h"
#include "game/board/char_wheel.h"
#include "game/board/com.h"
#include "game/board/com_path.h"
#include "game/board/fortune.h"
#include "game/board/item.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/item5.h"
#include "game/board/itemdx.h"
#include "game/board/lottery.h"
#include "game/board/main.h"
#include "game/board/mg_setup.h"
#include "game/board/model.h"
#include "game/board/mp1board.h"
#include "game/board/mp2board.h"
#include "game/board/mp3board.h"
#include "game/board/mp6hook.h"
#include "game/board/mpsboard.h"
#include "game/board/orb.h"
#include "game/board/orbmp7.h"
#include "game/board/pause.h"
#include "game/board/player.h"
#include "game/board/roll.h"
#include "game/board/shop.h"
#include "game/board/smpboard.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/start.h"
#include "game/board/tutorial.h"
#include "game/board/ui.h"
#include "game/board/view.h"
#include "game/board/warp.h"
#include "game/board/window.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void PpcRunToPpcSync(void);
extern void PpcRunFromPpcSync(void);

extern u32 GlobalCounter;
extern s32 rand8(void);
extern s32 BoardBlockExec(s32 player);
extern s16 BoardCoinChgCreate(Vec *pos, s8 value);
extern BOOL BoardCoinChgKillCheck(s16 id);
extern void BoardEraMp5FreeItemGive(s32 player);
extern void BoardLandBlueExec(s32 player, s32 space);
extern void BoardSoloDuelCfgRestore(void);
extern u32 (*boardStartMesHook)(s32 no, s16 focusMdl);
extern Mtx Hu3DCameraMtx;
extern Mtx Hu3DCameraMtxXPose;
extern s16 Hu3DCameraNo;
extern s16 Hu3DCameraBit;
extern HU3DLIGHT Hu3DGlobalLight[8];
extern HU3DLIGHT Hu3DLocalLight[32];
extern HU3DSHADOW Hu3DShadowData;

/* Float pad globals exported for MP6/MP7 games */
static float s_padStkXf[4], s_padStkYf[4], s_padSubStkXf[4], s_padSubStkYf[4], s_padTrigLf[4], s_padTrigRf[4];
static u16   s_padDStkDown[4], s_padDStkPrev[4];
static u16   s_padBtnMask[4] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };

/* --------------------------------------------------------------------------
 * Fixed 32-bit PPC Global Shadow Map (0x80010000..0x806FFFFF)
 * -------------------------------------------------------------------------- */
static int s_globalsInited = 0;

void PpcInitGlobalShadows(void)
{
    if (s_globalsInited) {
        return;
    }
    PpcRecompRuntimeInit();
    PpcStw(PPC_ADDR___float_huge, 0x7F800000u);
    PpcStw(PPC_ADDR___float_nan,  0x7FC00000u);
    /* RenderMode pointer at PPC_ADDR_RenderMode -> struct at PPC_ADDR_RenderMode + 16 */
    PpcStw(PPC_ADDR_RenderMode, PPC_ADDR_RenderMode + 16u);
    PpcSth(PPC_ADDR_RenderMode + 16u + 4u, 640); /* fbWidth */
    PpcSth(PPC_ADDR_RenderMode + 16u + 6u, 480); /* efbHeight */
    PpcSth(PPC_ADDR_RenderMode + 16u + 8u, 480); /* xfbHeight */
    s_globalsInited = 1;
}

/* --------------------------------------------------------------------------
 * Vec / Mtx / Color / Scalar Array Marshaling Helpers
 * -------------------------------------------------------------------------- */
static inline void PpcReadVec(uint32_t addr, Vec *out)
{
    if (addr == 0) {
        out->x = out->y = out->z = 0.0f;
        return;
    }
    out->x = (float)PpcLfs(addr + 0u);
    out->y = (float)PpcLfs(addr + 4u);
    out->z = (float)PpcLfs(addr + 8u);
}

static inline void PpcWriteVec(uint32_t addr, const Vec *in)
{
    if (addr == 0 || in == NULL) {
        return;
    }
    PpcStfs(addr + 0u, in->x);
    PpcStfs(addr + 4u, in->y);
    PpcStfs(addr + 8u, in->z);
}

static inline void PpcReadVec2(uint32_t addr, HuVec2f *out)
{
    if (addr == 0) {
        out->x = out->y = 0.0f;
        return;
    }
    out->x = (float)PpcLfs(addr + 0u);
    out->y = (float)PpcLfs(addr + 4u);
}

static inline void PpcWriteVec2(uint32_t addr, const HuVec2f *in)
{
    if (addr == 0 || in == NULL) {
        return;
    }
    PpcStfs(addr + 0u, in->x);
    PpcStfs(addr + 4u, in->y);
}

static inline void PpcReadQuat(uint32_t addr, Quaternion *out)
{
    if (addr == 0) {
        out->x = out->y = out->z = 0.0f;
        out->w = 1.0f;
        return;
    }
    out->x = (float)PpcLfs(addr + 0u);
    out->y = (float)PpcLfs(addr + 4u);
    out->z = (float)PpcLfs(addr + 8u);
    out->w = (float)PpcLfs(addr + 12u);
}

static inline void PpcWriteQuat(uint32_t addr, const Quaternion *in)
{
    if (addr == 0 || in == NULL) {
        return;
    }
    PpcStfs(addr + 0u,  in->x);
    PpcStfs(addr + 4u,  in->y);
    PpcStfs(addr + 8u,  in->z);
    PpcStfs(addr + 12u, in->w);
}

static inline void PpcReadMtx(uint32_t addr, Mtx out)
{
    int r, c;
    if (addr == 0) {
        memset(out, 0, sizeof(Mtx));
        return;
    }
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 4; c++) {
            out[r][c] = (float)PpcLfs(addr + (uint32_t)(r * 4 + c) * 4u);
        }
    }
}

static inline void PpcWriteMtx(uint32_t addr, const Mtx in)
{
    int r, c;
    if (addr == 0) {
        return;
    }
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 4; c++) {
            PpcStfs(addr + (uint32_t)(r * 4 + c) * 4u, in[r][c]);
        }
    }
}

static inline void PpcReadMtx44(uint32_t addr, Mtx44 out)
{
    int r, c;
    if (addr == 0) {
        memset(out, 0, sizeof(Mtx44));
        return;
    }
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            out[r][c] = (float)PpcLfs(addr + (uint32_t)(r * 4 + c) * 4u);
        }
    }
}

static inline void PpcWriteMtx44(uint32_t addr, const Mtx44 in)
{
    int r, c;
    if (addr == 0) {
        return;
    }
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            PpcStfs(addr + (uint32_t)(r * 4 + c) * 4u, in[r][c]);
        }
    }
}

static inline void PpcReadROMtx(uint32_t addr, ROMtx out)
{
    int r, c;
    if (addr == 0) {
        memset(out, 0, sizeof(ROMtx));
        return;
    }
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 3; c++) {
            out[r][c] = (float)PpcLfs(addr + (uint32_t)(r * 3 + c) * 4u);
        }
    }
}

static inline void PpcWriteROMtx(uint32_t addr, const ROMtx in)
{
    int r, c;
    if (addr == 0) {
        return;
    }
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 3; c++) {
            PpcStfs(addr + (uint32_t)(r * 3 + c) * 4u, in[r][c]);
        }
    }
}

static inline GXColor PpcReadColor(uint32_t addr)
{
    GXColor c = { 0, 0, 0, 255 };
    if (addr != 0) {
        uint8_t *p = PpcMemPtr(addr, 4);
        c.r = p[0];
        c.g = p[1];
        c.b = p[2];
        c.a = p[3];
    }
    return c;
}

static inline void PpcWriteColor(uint32_t addr, GXColor c)
{
    if (addr != 0) {
        uint8_t *p = PpcMemPtr(addr, 4);
        p[0] = c.r;
        p[1] = c.g;
        p[2] = c.b;
        p[3] = c.a;
    }
}

/* --------------------------------------------------------------------------
 * Handle Side-Tables: HUPROCESS, OMOBJ, GXTexObj, GXTlutObj, ANIMDATA, HSFOBJECT, BoardSpace
 * -------------------------------------------------------------------------- */
#define PPC_PROC_MAX 256
static HUPROCESS *s_procTbl[PPC_PROC_MAX];

uint32_t PpcProcFromNative(HUPROCESS *proc)
{
    int i, freeSlot = -1;
    uint32_t addr;
    if (proc == NULL) {
        return 0;
    }
    PpcInitGlobalShadows();
    for (i = 1; i < PPC_PROC_MAX; i++) {
        if (s_procTbl[i] == proc) {
            addr = PPC_ADDR_PROC_POOL + (uint32_t)i * 0x40u;
            PpcStw(addr + 0x34u, (uint32_t)(uintptr_t)proc->user_data);
            return addr;
        }
        if (freeSlot < 0 && s_procTbl[i] == NULL) {
            freeSlot = i;
        }
    }
    if (freeSlot < 0) {
        freeSlot = 1 + (int)(((uintptr_t)proc >> 6) % (PPC_PROC_MAX - 1));
    }
    s_procTbl[freeSlot] = proc;
    addr = PPC_ADDR_PROC_POOL + (uint32_t)freeSlot * 0x40u;
    memset(PpcMemPtr(addr, 0x40u), 0, 0x40u);
    PpcStw(addr + 0x34u, (uint32_t)(uintptr_t)proc->user_data);
    return addr;
}

HUPROCESS *PpcProcToNative(uint32_t addr)
{
    uint32_t idx;
    HUPROCESS *proc;
    if (addr == 0) {
        return NULL;
    }
    if (addr >= PPC_ADDR_PROC_POOL && addr < PPC_ADDR_PROC_POOL + PPC_PROC_MAX * 0x40u) {
        idx = (addr - PPC_ADDR_PROC_POOL) / 0x40u;
        proc = s_procTbl[idx];
        if (proc != NULL) {
            proc->user_data = (void *)(uintptr_t)PpcLwz(addr + 0x34u);
        }
        return proc;
    }
    return (HUPROCESS *)PpcResolvePtrOrHost((uintptr_t)addr);
}

static void PpcSyncAllProcsFromPpc(void)
{
    int i;
    for (i = 1; i < PPC_PROC_MAX; i++) {
        if (s_procTbl[i] != NULL) {
            uint32_t addr = PPC_ADDR_PROC_POOL + (uint32_t)i * 0x40u;
            uint32_t ud = PpcLwz(addr + 0x34u);
            s_procTbl[i]->user_data = (void *)(uintptr_t)ud;
        }
    }
}

/* OMOBJ 32-bit PowerPC layout (0x58 bytes):
 * 0x00 u16 stat, 0x02 s16 next_idx_alloc, 0x04 s16 prio, 0x06 s16 prev,
 * 0x08 s16 next, 0x0A s16 next_idx, 0x0C s16 group, 0x0E u16 group_idx,
 * 0x10 u32 mode, 0x14 u32 func, 0x18 Vec trans, 0x24 Vec rot, 0x30 Vec scale,
 * 0x3C u16 mdlcnt, 0x40 u32 model, 0x44 u16 mtncnt, 0x48 u32 motion,
 * 0x4C u32 work[4], 0x5C u32 data (total 0x60 bytes)
 * Extra 0x40 bytes at +0x60..0x9F hold big-endian s16 model[16] and motion[16]! */
#define PPC_OMOBJ_MAX    512
#define PPC_OMOBJ_STRIDE 0xA0u
static OMOBJ *s_omObjTbl[PPC_OMOBJ_MAX];

static void PpcOmObjSyncToPpc(OMOBJ *obj, uint32_t addr)
{
    int i;
    uint32_t mdlAddr = addr + 0x60u;
    uint32_t mtnAddr = addr + 0x80u;
    if (obj == NULL || addr == 0) {
        return;
    }
    PpcSth(addr + 0x00u, obj->stat);
    PpcSth(addr + 0x02u, (uint16_t)obj->next_idx_alloc);
    PpcSth(addr + 0x04u, (uint16_t)obj->prio);
    PpcSth(addr + 0x06u, (uint16_t)obj->prev);
    PpcSth(addr + 0x08u, (uint16_t)obj->next);
    PpcSth(addr + 0x0Au, (uint16_t)obj->next_idx);
    PpcSth(addr + 0x0Cu, (uint16_t)obj->group);
    PpcSth(addr + 0x0Eu, obj->group_idx);
    PpcStw(addr + 0x10u, (uint32_t)obj->mode);
    PpcStw(addr + 0x14u, obj->ppc_func_id);
    PpcWriteVec(addr + 0x18u, &obj->trans);
    PpcWriteVec(addr + 0x24u, &obj->rot);
    PpcWriteVec(addr + 0x30u, &obj->scale);
    PpcSth(addr + 0x3Cu, obj->mdlcnt);
    if (obj->model != NULL && obj->mdlcnt > 0) {
        int n = obj->mdlcnt < 16 ? obj->mdlcnt : 16;
        for (i = 0; i < n; i++) {
            PpcSth(mdlAddr + (uint32_t)i * 2u, (uint16_t)obj->model[i]);
        }
        PpcStw(addr + 0x40u, mdlAddr);
    } else {
        PpcStw(addr + 0x40u, 0);
    }
    PpcSth(addr + 0x44u, obj->mtncnt);
    if (obj->motion != NULL && obj->mtncnt > 0) {
        int n = obj->mtncnt < 16 ? obj->mtncnt : 16;
        for (i = 0; i < n; i++) {
            PpcSth(mtnAddr + (uint32_t)i * 2u, (uint16_t)obj->motion[i]);
        }
        PpcStw(addr + 0x48u, mtnAddr);
    } else {
        PpcStw(addr + 0x48u, 0);
    }
    for (i = 0; i < 4; i++) {
        PpcStw(addr + 0x4Cu + (uint32_t)i * 4u, (uint32_t)obj->work[i]);
    }
    PpcStw(addr + 0x5Cu, PpcHostToAddr(obj->data));
}

static void PpcOmObjSyncFromPpc(OMOBJ *obj, uint32_t addr)
{
    int i;
    uint32_t mdlAddr, mtnAddr, dataAddr, newFn;
    if (obj == NULL || addr == 0) {
        return;
    }
    obj->stat  = (u16)PpcLhz(addr + 0x00u);
    obj->group = (s16)PpcLha(addr + 0x0Cu);
    obj->mode  = (uintptr_t)PpcLwz(addr + 0x10u);
    newFn      = PpcLwz(addr + 0x14u);
    if (newFn != 0) {
        obj->ppc_func_id = newFn;
    } else if (obj->ppc_func_id != 0 && newFn == 0) {
        obj->ppc_func_id = 0;
        obj->func = NULL;
    }
    PpcReadVec(addr + 0x18u, &obj->trans);
    PpcReadVec(addr + 0x24u, &obj->rot);
    PpcReadVec(addr + 0x30u, &obj->scale);
    mdlAddr = PpcLwz(addr + 0x40u);
    if (obj->model != NULL && mdlAddr != 0 && obj->mdlcnt > 0) {
        int n = obj->mdlcnt < 16 ? obj->mdlcnt : 16;
        for (i = 0; i < n; i++) {
            obj->model[i] = (s16)PpcLha(mdlAddr + (uint32_t)i * 2u);
        }
    }
    mtnAddr = PpcLwz(addr + 0x48u);
    if (obj->motion != NULL && mtnAddr != 0 && obj->mtncnt > 0) {
        int n = obj->mtncnt < 16 ? obj->mtncnt : 16;
        for (i = 0; i < n; i++) {
            obj->motion[i] = (s16)PpcLha(mtnAddr + (uint32_t)i * 2u);
        }
    }
    for (i = 0; i < 4; i++) {
        obj->work[i] = (uintptr_t)PpcLwz(addr + 0x4Cu + (uint32_t)i * 4u);
    }
    dataAddr = PpcLwz(addr + 0x5Cu);
    if (dataAddr != 0) {
        obj->data = PpcAddrToHost(dataAddr);
    } else {
        obj->data = NULL;
    }
}

uint32_t PpcOmObjFromNative(OMOBJ *obj)
{
    int i, freeSlot = -1;
    uint32_t addr;
    if (obj == NULL) {
        return 0;
    }
    PpcInitGlobalShadows();
    if (obj->ppc_obj_addr >= PPC_ADDR_OMOBJ_POOL &&
        obj->ppc_obj_addr < PPC_ADDR_OMOBJ_POOL + PPC_OMOBJ_MAX * PPC_OMOBJ_STRIDE) {
        idx_check:
        i = (int)((obj->ppc_obj_addr - PPC_ADDR_OMOBJ_POOL) / PPC_OMOBJ_STRIDE);
        if (s_omObjTbl[i] == obj) {
            PpcOmObjSyncToPpc(obj, obj->ppc_obj_addr);
            return obj->ppc_obj_addr;
        }
    }
    for (i = 1; i < PPC_OMOBJ_MAX; i++) {
        if (s_omObjTbl[i] == obj) {
            obj->ppc_obj_addr = PPC_ADDR_OMOBJ_POOL + (uint32_t)i * PPC_OMOBJ_STRIDE;
            goto idx_check;
        }
        if (freeSlot < 0 && (s_omObjTbl[i] == NULL || (s_omObjTbl[i]->stat & 0x8000))) {
            freeSlot = i;
        }
    }
    if (freeSlot < 0) {
        freeSlot = 1 + (int)(((uintptr_t)obj >> 6) % (PPC_OMOBJ_MAX - 1));
    }
    s_omObjTbl[freeSlot] = obj;
    addr = PPC_ADDR_OMOBJ_POOL + (uint32_t)freeSlot * PPC_OMOBJ_STRIDE;
    memset(PpcMemPtr(addr, PPC_OMOBJ_STRIDE), 0, PPC_OMOBJ_STRIDE);
    obj->ppc_obj_addr = addr;
    PpcOmObjSyncToPpc(obj, addr);
    return addr;
}

OMOBJ *PpcOmObjToNative(uint32_t addr)
{
    uint32_t idx;
    OMOBJ *obj;
    if (addr == 0) {
        return NULL;
    }
    if (addr >= PPC_ADDR_OMOBJ_POOL && addr < PPC_ADDR_OMOBJ_POOL + PPC_OMOBJ_MAX * PPC_OMOBJ_STRIDE) {
        idx = (addr - PPC_ADDR_OMOBJ_POOL) / PPC_OMOBJ_STRIDE;
        obj = s_omObjTbl[idx];
        if (obj != NULL) {
            PpcOmObjSyncFromPpc(obj, PPC_ADDR_OMOBJ_POOL + idx * PPC_OMOBJ_STRIDE);
        }
        return obj;
    }
    return (OMOBJ *)PpcResolvePtrOrHost((uintptr_t)addr);
}

/* Native OMOBJFUNC trampoline that dispatches obj->ppc_func_id */
void PpcOmObjCallbackBridge(OMOBJ *obj)
{
    uint32_t addr;
    if (obj == NULL || obj->ppc_func_id == 0) {
        return;
    }
    addr = PpcOmObjFromNative(obj);
    PpcRunToPpcSync();
    PpcCallIndirect(obj->ppc_func_id, addr, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    PpcOmObjSyncFromPpc(obj, addr);
    PpcRunFromPpcSync();
}

/* GXTexObj & GXTlutObj Side-Tables (32B PPC <-> 64B Native Aurora) */
#define PPC_TEXOBJ_MAX 1024
typedef struct {
    uint32_t ppcAddr;
    GXTexObj nativeObj;
} PpcTexObjEntry;
static PpcTexObjEntry s_texObjTbl[PPC_TEXOBJ_MAX];
static int s_texObjNext = 0;

GXTexObj *PpcGetTexObj(uint32_t ppcAddr, int createIfMissing)
{
    int i, slot;
    if (ppcAddr == 0) {
        return NULL;
    }
    for (i = 0; i < PPC_TEXOBJ_MAX; i++) {
        if (s_texObjTbl[i].ppcAddr == ppcAddr) {
            return &s_texObjTbl[i].nativeObj;
        }
    }
    if (!createIfMissing) {
        return &s_texObjTbl[0].nativeObj;
    }
    for (i = 0; i < PPC_TEXOBJ_MAX; i++) {
        if (s_texObjTbl[i].ppcAddr == 0) {
            s_texObjTbl[i].ppcAddr = ppcAddr;
            memset(&s_texObjTbl[i].nativeObj, 0, sizeof(GXTexObj));
            return &s_texObjTbl[i].nativeObj;
        }
    }
    slot = (s_texObjNext++) & (PPC_TEXOBJ_MAX - 1);
    s_texObjTbl[slot].ppcAddr = ppcAddr;
    memset(&s_texObjTbl[slot].nativeObj, 0, sizeof(GXTexObj));
    return &s_texObjTbl[slot].nativeObj;
}

#define PPC_TLUTOBJ_MAX 256
typedef struct {
    uint32_t  ppcAddr;
    GXTlutObj nativeObj;
} PpcTlutObjEntry;
static PpcTlutObjEntry s_tlutObjTbl[PPC_TLUTOBJ_MAX];
static int s_tlutObjNext = 0;

GXTlutObj *PpcGetTlutObj(uint32_t ppcAddr, int createIfMissing)
{
    int i, slot;
    if (ppcAddr == 0) {
        return NULL;
    }
    for (i = 0; i < PPC_TLUTOBJ_MAX; i++) {
        if (s_tlutObjTbl[i].ppcAddr == ppcAddr) {
            return &s_tlutObjTbl[i].nativeObj;
        }
    }
    if (!createIfMissing) {
        return &s_tlutObjTbl[0].nativeObj;
    }
    slot = (s_tlutObjNext++) & (PPC_TLUTOBJ_MAX - 1);
    s_tlutObjTbl[slot].ppcAddr = ppcAddr;
    memset(&s_tlutObjTbl[slot].nativeObj, 0, sizeof(GXTlutObj));
    return &s_tlutObjTbl[slot].nativeObj;
}

/* ANIMDATA * <-> 32-bit PPC AnimData32b + AnimBmpData32b shadow */
#define PPC_ANIM_MAX    512
#define PPC_ANIM_STRIDE 0x60u
static ANIMDATA *s_animTbl[PPC_ANIM_MAX];
static int s_animNext = 1;

uint32_t PpcAnimFromNative(ANIMDATA *anim)
{
    int i, slot = -1;
    uint32_t addr, bmpAddr;
    if (anim == NULL) {
        return 0;
    }
    PpcInitGlobalShadows();
    for (i = 1; i < PPC_ANIM_MAX; i++) {
        if (s_animTbl[i] == anim) {
            slot = i;
            break;
        }
        if (slot < 0 && s_animTbl[i] == NULL) {
            slot = i;
        }
    }
    if (slot < 0) {
        slot = 1 + ((s_animNext++) % (PPC_ANIM_MAX - 1));
    }
    s_animTbl[slot] = anim;
    addr    = PPC_ADDR_ANIM_POOL + (uint32_t)slot * PPC_ANIM_STRIDE;
    bmpAddr = addr + 0x20u;
    PpcSth(addr + 0x00u, (uint16_t)anim->bankNum);
    PpcSth(addr + 0x02u, (uint16_t)anim->patNum);
    PpcSth(addr + 0x04u, (uint16_t)anim->bmpNum);
    PpcSth(addr + 0x06u, (uint16_t)anim->useNum);
    PpcStw(addr + 0x08u, PpcHostToAddr(anim->bank));
    PpcStw(addr + 0x0Cu, PpcHostToAddr(anim->pat));
    if (anim->bmp != NULL) {
        PpcStw(addr + 0x10u, bmpAddr);
        PpcStb(bmpAddr + 0x00u, anim->bmp->pixSize);
        PpcStb(bmpAddr + 0x01u, anim->bmp->dataFmt);
        PpcSth(bmpAddr + 0x02u, (uint16_t)anim->bmp->palNum);
        PpcSth(bmpAddr + 0x04u, (uint16_t)anim->bmp->sizeX);
        PpcSth(bmpAddr + 0x06u, (uint16_t)anim->bmp->sizeY);
        PpcStw(bmpAddr + 0x08u, anim->bmp->dataSize);
        PpcStw(bmpAddr + 0x0Cu, PpcHostToAddr(anim->bmp->palData));
        PpcStw(bmpAddr + 0x10u, PpcHostToAddr(anim->bmp->data));
    } else {
        PpcStw(addr + 0x10u, 0);
    }
    return addr;
}

ANIMDATA *PpcAnimToNative(uint32_t addr)
{
    uint32_t idx;
    if (addr == 0) {
        return NULL;
    }
    if (addr >= PPC_ADDR_ANIM_POOL && addr < PPC_ADDR_ANIM_POOL + PPC_ANIM_MAX * PPC_ANIM_STRIDE) {
        idx = (addr - PPC_ADDR_ANIM_POOL) / PPC_ANIM_STRIDE;
        return s_animTbl[idx];
    }
    return (ANIMDATA *)PpcResolvePtrOrHost((uintptr_t)addr);
}

/* HSFOBJECT * <-> 32-bit PPC HsfObject32b shadow (0x140 bytes per entry) */
#define PPC_HSFOBJ_MAX    256
#define PPC_HSFOBJ_STRIDE 0x140u
static HSFOBJECT *s_hsfObjTbl[PPC_HSFOBJ_MAX];
static int s_hsfObjNext = 1;

static void PpcHsfObjSyncToPpc(HSFOBJECT *obj, uint32_t addr)
{
    int k;
    if (obj == NULL || addr == 0) {
        return;
    }
    PpcStw(addr + 0x00u, PPC_INTERN_MES_PTR(obj->name));
    PpcStw(addr + 0x04u, obj->type);
    PpcStw(addr + 0x08u, PpcHostToAddr(obj->constData));
    PpcStw(addr + 0x0Cu, obj->flags);
    /* mesh.base at +0x1C (36B), mesh.curr at +0x40 (36B) */
    PpcWriteVec(addr + 0x1Cu, (const Vec *)&obj->mesh.base.pos);
    PpcWriteVec(addr + 0x28u, (const Vec *)&obj->mesh.base.rot);
    PpcWriteVec(addr + 0x34u, (const Vec *)&obj->mesh.base.scale);
    PpcWriteVec(addr + 0x40u, (const Vec *)&obj->mesh.curr.pos);
    PpcWriteVec(addr + 0x4Cu, (const Vec *)&obj->mesh.curr.rot);
    PpcWriteVec(addr + 0x58u, (const Vec *)&obj->mesh.curr.scale);
    PpcStfs(addr + 0x7Cu, obj->mesh.mesh.baseMorph);
    for (k = 0; k < 32; k++) {
        PpcStfs(addr + 0x80u + (uint32_t)k * 4u, obj->mesh.mesh.morphWeight[k]);
    }
}

static void PpcHsfObjSyncFromPpc(HSFOBJECT *obj, uint32_t addr)
{
    int k;
    if (obj == NULL || addr == 0) {
        return;
    }
    obj->flags = PpcLwz(addr + 0x0Cu);
    PpcReadVec(addr + 0x40u, (Vec *)&obj->mesh.curr.pos);
    PpcReadVec(addr + 0x4Cu, (Vec *)&obj->mesh.curr.rot);
    PpcReadVec(addr + 0x58u, (Vec *)&obj->mesh.curr.scale);
    obj->mesh.mesh.baseMorph = (float)PpcLfs(addr + 0x7Cu);
    for (k = 0; k < 32; k++) {
        obj->mesh.mesh.morphWeight[k] = (float)PpcLfs(addr + 0x80u + (uint32_t)k * 4u);
    }
}

uint32_t PpcHsfObjFromNative(HSFOBJECT *obj)
{
    int i, slot = -1;
    uint32_t addr;
    if (obj == NULL) {
        return 0;
    }
    PpcInitGlobalShadows();
    for (i = 1; i < PPC_HSFOBJ_MAX; i++) {
        if (s_hsfObjTbl[i] == obj) {
            addr = PPC_ADDR_HSFOBJ_POOL + (uint32_t)i * PPC_HSFOBJ_STRIDE;
            PpcHsfObjSyncToPpc(obj, addr);
            return addr;
        }
        if (slot < 0 && s_hsfObjTbl[i] == NULL) {
            slot = i;
        }
    }
    if (slot < 0) {
        slot = 1 + ((s_hsfObjNext++) % (PPC_HSFOBJ_MAX - 1));
    }
    s_hsfObjTbl[slot] = obj;
    addr = PPC_ADDR_HSFOBJ_POOL + (uint32_t)slot * PPC_HSFOBJ_STRIDE;
    memset(PpcMemPtr(addr, PPC_HSFOBJ_STRIDE), 0, PPC_HSFOBJ_STRIDE);
    PpcHsfObjSyncToPpc(obj, addr);
    return addr;
}

HSFOBJECT *PpcHsfObjToNative(uint32_t addr)
{
    uint32_t idx;
    HSFOBJECT *obj;
    if (addr == 0) {
        return NULL;
    }
    if (addr >= PPC_ADDR_HSFOBJ_POOL && addr < PPC_ADDR_HSFOBJ_POOL + PPC_HSFOBJ_MAX * PPC_HSFOBJ_STRIDE) {
        idx = (addr - PPC_ADDR_HSFOBJ_POOL) / PPC_HSFOBJ_STRIDE;
        obj = s_hsfObjTbl[idx];
        PpcHsfObjSyncFromPpc(obj, PPC_ADDR_HSFOBJ_POOL + idx * PPC_HSFOBJ_STRIDE);
        return obj;
    }
    return (HSFOBJECT *)PpcResolvePtrOrHost((uintptr_t)addr);
}

static void PpcSyncAllHsfObjsFromPpc(void)
{
    int i;
    for (i = 1; i < PPC_HSFOBJ_MAX; i++) {
        if (s_hsfObjTbl[i] != NULL) {
            PpcHsfObjSyncFromPpc(s_hsfObjTbl[i], PPC_ADDR_HSFOBJ_POOL + (uint32_t)i * PPC_HSFOBJ_STRIDE);
        }
    }
}

/* BoardSpace * <-> 32-bit PPC BoardSpace shadow (0x38 bytes per space, up to 512 spaces) */
#define PPC_SPACE_MAX    512
#define PPC_SPACE_STRIDE 0x38u
static BoardSpace *s_spaceTbl[PPC_SPACE_MAX];
static int s_spaceCount = 0;

static void PpcSpaceSyncToPpc(const BoardSpace *sp, uint32_t addr)
{
    int k;
    PpcWriteVec(addr + 0x00u, &sp->pos);
    PpcStw(addr + 0x0Cu, sp->flag);
    PpcWriteVec(addr + 0x10u, &sp->scale);
    PpcWriteVec(addr + 0x1Cu, &sp->rot);
    PpcSth(addr + 0x28u, sp->type);
    PpcSth(addr + 0x2Au, sp->link_cnt);
    for (k = 0; k < BOARD_SPACE_LINKMAX + 1; k++) {
        PpcSth(addr + 0x2Cu + (uint32_t)k * 2u, sp->link[k]);
    }
}

static void PpcSpaceSyncFromPpc(BoardSpace *sp, uint32_t addr)
{
    int k;
    PpcReadVec(addr + 0x00u, &sp->pos);
    sp->flag = PpcLwz(addr + 0x0Cu);
    PpcReadVec(addr + 0x10u, &sp->scale);
    PpcReadVec(addr + 0x1Cu, &sp->rot);
    sp->type     = (u16)PpcLhz(addr + 0x28u);
    sp->link_cnt = (u16)PpcLhz(addr + 0x2Au);
    for (k = 0; k < BOARD_SPACE_LINKMAX + 1; k++) {
        sp->link[k] = (u16)PpcLhz(addr + 0x2Cu + (uint32_t)k * 2u);
    }
}

uint32_t PpcSpaceFromNative(BoardSpace *sp)
{
    int i;
    uint32_t addr;
    if (sp == NULL) {
        return 0;
    }
    PpcInitGlobalShadows();
    for (i = 0; i < s_spaceCount; i++) {
        if (s_spaceTbl[i] == sp) {
            addr = PPC_ADDR_SPACE_POOL + (uint32_t)i * PPC_SPACE_STRIDE;
            PpcSpaceSyncToPpc(sp, addr);
            return addr;
        }
    }
    if (s_spaceCount >= PPC_SPACE_MAX) {
        s_spaceCount = 0;
    }
    i = s_spaceCount++;
    s_spaceTbl[i] = sp;
    addr = PPC_ADDR_SPACE_POOL + (uint32_t)i * PPC_SPACE_STRIDE;
    PpcSpaceSyncToPpc(sp, addr);
    return addr;
}

static void PpcSyncAllSpacesFromPpc(void)
{
    int i;
    for (i = 0; i < s_spaceCount; i++) {
        if (s_spaceTbl[i] != NULL) {
            PpcSpaceSyncFromPpc(s_spaceTbl[i], PPC_ADDR_SPACE_POOL + (uint32_t)i * PPC_SPACE_STRIDE);
        }
    }
}

void PpcResetOverlayPools(void)
{
    memset(s_procTbl, 0, sizeof(s_procTbl));
    memset(s_omObjTbl, 0, sizeof(s_omObjTbl));
    memset(s_animTbl, 0, sizeof(s_animTbl));
    memset(s_hsfObjTbl, 0, sizeof(s_hsfObjTbl));
    memset(s_spaceTbl, 0, sizeof(s_spaceTbl));
    s_spaceCount = 0;
    PpcStackResetOverlay();
}

/* --------------------------------------------------------------------------
 * 16 Board & MPS Hook Bridges (Native 64-bit dol -> Recompiled PPC REL)
 * -------------------------------------------------------------------------- */
static uint32_t s_hookComBranch   = 0;
static uint32_t s_hookLastTurns   = 0;
static uint32_t s_hookMgReturn    = 0;
static uint32_t s_hookMoveStart   = 0;
static uint32_t s_hookMusSwap     = 0;
static uint32_t s_hookStarAsk     = 0;
static uint32_t s_hookStarMes     = 0;
static uint32_t s_hookStarNext    = 0;
static uint32_t s_hookStarPrice   = 0;
static uint32_t s_hookStartMes    = 0;
static uint32_t s_hookMpsLast5    = 0;
static uint32_t s_hookMpsMoveSt   = 0;
static uint32_t s_hookMpsMus      = 0;
static uint32_t s_hookMpsPick     = 0;
static uint32_t s_hookMpsStarNext = 0;
static uint32_t s_hookMpsStarShow = 0;

static uint32_t PpcInvokeHook(uint32_t h, uint32_t r3, uint32_t r4)
{
    uint32_t res;
    if (h == 0) {
        return 0;
    }
    PpcRunToPpcSync();
    res = PpcCallIndirect(h, r3, r4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    PpcRunFromPpcSync();
    return res;
}

static s16       Bridge_ComBranch(s32 p, s16 sp)       { return (s16)PpcInvokeHook(s_hookComBranch, (uint32_t)p, (uint32_t)(int32_t)sp); }
static void      Bridge_LastTurns(void)                { (void)PpcInvokeHook(s_hookLastTurns, 0, 0); }
static s32       Bridge_MgReturn(s32 p)                { return (s32)PpcInvokeHook(s_hookMgReturn, (uint32_t)p, 0); }
static void      Bridge_MoveStart(s32 p)               { (void)PpcInvokeHook(s_hookMoveStart, (uint32_t)p, 0); }
static s32       Bridge_MusSwap(BOOL st, s32 no)       { return (s32)PpcInvokeHook(s_hookMusSwap, (uint32_t)st, (uint32_t)no); }
static s32       Bridge_StarAsk(s32 p)                 { return (s32)PpcInvokeHook(s_hookStarAsk, (uint32_t)p, 0); }
static uintptr_t Bridge_StarMes(s32 line)              { return (uintptr_t)PpcInvokeHook(s_hookStarMes, (uint32_t)line, 0); }
static s32       Bridge_StarNext(void)                 { return (s32)PpcInvokeHook(s_hookStarNext, 0, 0); }
static s32       Bridge_StarPrice(void)                { return (s32)PpcInvokeHook(s_hookStarPrice, 0, 0); }
static u32       Bridge_StartMes(s32 no, s16 mdl)      { return (u32)PpcInvokeHook(s_hookStartMes, (uint32_t)no, (uint32_t)(int32_t)mdl); }
static void      Bridge_MpsLast5(void)                 { (void)PpcInvokeHook(s_hookMpsLast5, 0, 0); }
static BOOL      Bridge_MpsMoveStart(s32 p)            { return (BOOL)PpcInvokeHook(s_hookMpsMoveSt, (uint32_t)p, 0); }
static s32       Bridge_MpsMus(s32 k, s32 no)          { return (s32)PpcInvokeHook(s_hookMpsMus, (uint32_t)k, (uint32_t)no); }
static s32       Bridge_MpsPick(s32 p, s32 to)         { return (s32)PpcInvokeHook(s_hookMpsPick, (uint32_t)p, (uint32_t)to); }
static s32       Bridge_MpsStarNext(void)              { return (s32)PpcInvokeHook(s_hookMpsStarNext, 0, 0); }
static BOOL      Bridge_MpsStarShow(s32 p)             { return (BOOL)PpcInvokeHook(s_hookMpsStarShow, (uint32_t)p, 0); }

/* --------------------------------------------------------------------------
 * Fast Bidirectional DOL Global Shadow Sync
 * -------------------------------------------------------------------------- */
void PpcSyncHu3DModelSlotToPpc(int id)
{
    uint32_t base;
    HU3DMODEL *m;
    if (id < 0 || id >= HU3D_MODEL_MAX) {
        return;
    }
    /* PowerPC MP4 HU3DMODEL size is 0x124 bytes:
     * 0x00..0x04 tick/camInfoBit/projBit/hiliteIdx/reflectType, 0x06 layerNo,
     * 0x08 motId, 0x0A motIdOvl, 0x0C motIdShift, 0x0E motIdShape,
     * 0x10 motIdCluster[4], 0x18 clusterAttr[4], 0x20 motIdSrc, 0x22 cameraBit,
     * 0x24 linkMdlId, 0x26 lightNum, 0x28 lightId[8], 0x38 lLightId[8],
     * 0x48 mallocNo, 0x4C mallocNoLink, 0x50 attr, 0x54 motAttr,
     * 0x58 ambR, 0x5C ambB, 0x60 ambG, 0x64 motWork..0xB4,
     * 0xD4 hsf, 0xD8 hsfLink, 0xDC pos, 0xE8 rot, 0xF4 scale, 0x100 mtx (48B), 0x130 hookData */
    base = PPC_ADDR_Hu3DData + (uint32_t)id * 0x124u;
    m    = &Hu3DData[id];
    PpcStb(base + 0x00u, m->tick);
    PpcStb(base + 0x01u, m->camInfoBit);
    PpcStb(base + 0x02u, m->projBit);
    PpcStb(base + 0x03u, m->hiliteIdx);
    PpcStb(base + 0x04u, (uint8_t)m->reflectType);
    PpcSth(base + 0x06u, (uint16_t)m->layerNo);
    PpcSth(base + 0x08u, (uint16_t)m->motId);
    PpcSth(base + 0x0Au, (uint16_t)m->motIdOvl);
    PpcSth(base + 0x0Cu, (uint16_t)m->motIdShift);
    PpcSth(base + 0x0Eu, (uint16_t)m->motIdShape);
    PpcSth(base + 0x22u, m->cameraBit);
    PpcSth(base + 0x24u, (uint16_t)m->linkMdlId);
    PpcStw(base + 0x50u, m->attr);
    PpcStw(base + 0x54u, m->motAttr);
    PpcStfs(base + 0x58u, m->ambR);
    PpcStfs(base + 0x5Cu, m->ambB);
    PpcStfs(base + 0x60u, m->ambG);
    PpcStw(base + 0xC4u, (m->hsf != NULL) ? 1u : 0u);
    PpcWriteVec(base + 0xCCu, (const Vec *)&m->pos);
    PpcWriteVec(base + 0xD8u, (const Vec *)&m->rot);
    PpcWriteVec(base + 0xE4u, (const Vec *)&m->scale);
    PpcWriteMtx(base + 0xF0u, m->mtx);
}

void PpcSyncHu3DCamToPpc(void)
{
    int i;
    for (i = 0; i < 16; i++) {
        /* HU3DCAMERA is 0x60 bytes of pure floats & s16s (zero pointers!) */
        uint32_t b = PPC_ADDR_Hu3DCamera + (uint32_t)i * 0x60u;
        const HU3DCAMERA *c = &Hu3DCamera[i];
        PpcStfs(b + 0x00u, c->fov);
        PpcStfs(b + 0x04u, c->nnear);
        PpcStfs(b + 0x08u, c->ffar);
        PpcStfs(b + 0x0Cu, c->aspect);
        PpcStfs(b + 0x10u, c->upRot);
        PpcWriteVec(b + 0x14u, (const Vec *)&c->pos);
        PpcWriteVec(b + 0x20u, (const Vec *)&c->up);
        PpcWriteVec(b + 0x2Cu, (const Vec *)&c->target);
        PpcSth(b + 0x38u, (uint16_t)c->scissorX);
        PpcSth(b + 0x3Au, (uint16_t)c->scissorY);
        PpcSth(b + 0x3Cu, (uint16_t)c->scissorW);
        PpcSth(b + 0x3Eu, (uint16_t)c->scissorH);
        PpcStfs(b + 0x40u, c->viewportX);
        PpcStfs(b + 0x44u, c->viewportY);
        PpcStfs(b + 0x48u, c->viewportW);
        PpcStfs(b + 0x4Cu, c->viewportH);
        PpcStfs(b + 0x50u, c->viewportNear);
        PpcStfs(b + 0x54u, c->viewportFar);
    }
    PpcWriteMtx(PPC_ADDR_Hu3DCameraMtx, Hu3DCameraMtx);
    PpcWriteMtx(PPC_ADDR_Hu3DCameraMtxXPose, Hu3DCameraMtxXPose);
    PpcSth(PPC_ADDR_Hu3DCameraNo, (uint16_t)Hu3DCameraNo);
    PpcSth(PPC_ADDR_Hu3DCameraBit, (uint16_t)Hu3DCameraBit);
}

void PpcSyncWinDataToPpc(void)
{
    int i, k;
    for (i = 0; i < 32; i++) {
        uint32_t b = PPC_ADDR_winData + (uint32_t)i * 0x180u;
        const WindowData *w = &winData[i];
        PpcStb(b + 0x000u, w->stat);
        PpcStb(b + 0x001u, w->active_pad);
        PpcStb(b + 0x002u, w->player_disable);
        PpcStb(b + 0x003u, w->color_key);
        PpcSth(b + 0x004u, (uint16_t)w->group);
        PpcSth(b + 0x048u, (uint16_t)w->prio);
        PpcStw(b + 0x04Cu, w->attr);
        PpcSth(b + 0x068u, (uint16_t)w->w);
        PpcSth(b + 0x06Au, (uint16_t)w->h);
        PpcStfs(b + 0x06Cu, w->pos_x);
        PpcStfs(b + 0x070u, w->pos_y);
        PpcStfs(b + 0x074u, w->scale_x);
        PpcStfs(b + 0x078u, w->scale_y);
        PpcStfs(b + 0x07Cu, w->z_rot);
        PpcSth(b + 0x080u, (uint16_t)w->num_chars);
        PpcSth(b + 0x082u, (uint16_t)w->max_chars);
        PpcSth(b + 0x0D4u, (uint16_t)w->num_choices);
        PpcSth(b + 0x0D6u, (uint16_t)w->choice);
        for (k = 0; k < 16; k++) {
            PpcStb(b + 0x0DAu + (uint32_t)k, w->choice_disable[k]);
            PpcStb(b + 0x0EAu + (uint32_t)k * 6u, w->choice_data[k].stat);
        }
        PpcSth(b + 0x154u, (uint16_t)w->push_key);
        PpcSth(b + 0x156u, (uint16_t)w->key_down);
        PpcSth(b + 0x158u, (uint16_t)w->key_auto);
    }
}

void PpcSyncWinDataFromPpc(void)
{
    int i, k;
    for (i = 0; i < 32; i++) {
        uint32_t b = PPC_ADDR_winData + (uint32_t)i * 0x180u;
        WindowData *w = &winData[i];
        if (w->group == 0 && PpcLhz(b + 0x004u) == 0) {
            continue;
        }
        w->player_disable = (u8)PpcLbz(b + 0x002u);
        w->attr           = PpcLwz(b + 0x04Cu);
        w->choice         = (s16)PpcLha(b + 0x0D6u);
        for (k = 0; k < 16; k++) {
            w->choice_disable[k]   = (u8)PpcLbz(b + 0x0DAu + (uint32_t)k);
            w->choice_data[k].stat = (u8)PpcLbz(b + 0x0EAu + (uint32_t)k * 6u);
        }
    }
}

void PpcSyncDolToPpc(void)
{
    int i;
    SystemState sysTmp;
    PlayerState plrTmp;
    GameStat    statTmp;

    PpcInitGlobalShadows();

    /* 1. GWSystem, GWPlayer[4], GWPlayerCfg[4], GWGameStat */
    sysTmp = GWSystem;
    byteswap_systemstate(&sysTmp);
    memcpy(PpcMemPtr(PPC_ADDR_GWSystem, sizeof(SystemState)), &sysTmp, sizeof(SystemState));

    for (i = 0; i < 4; i++) {
        uint32_t cfgBase;
        plrTmp = GWPlayer[i];
        byteswap_playerstate(&plrTmp);
        memcpy(PpcMemPtr(PPC_ADDR_GWPlayer + (uint32_t)i * sizeof(PlayerState), sizeof(PlayerState)),
               &plrTmp, sizeof(PlayerState));

        cfgBase = PPC_ADDR_GWPlayerCfg + (uint32_t)i * 10u;
        PpcSth(cfgBase + 0u, (uint16_t)GWPlayerCfg[i].character);
        PpcSth(cfgBase + 2u, (uint16_t)GWPlayerCfg[i].pad_idx);
        PpcSth(cfgBase + 4u, (uint16_t)GWPlayerCfg[i].diff);
        PpcSth(cfgBase + 6u, (uint16_t)GWPlayerCfg[i].group);
        PpcSth(cfgBase + 8u, (uint16_t)GWPlayerCfg[i].iscom);
    }

    statTmp = GWGameStat;
    byteswap_gamestat(&statTmp);
    memcpy(PpcMemPtr(PPC_ADDR_GWGameStat, sizeof(GameStat)), &statTmp, sizeof(GameStat));

    /* 2. Controller pads */
    for (i = 0; i < 4; i++) {
        s_padDStkDown[i] = HuPadDStk[i] & ~s_padDStkPrev[i];
        s_padDStkPrev[i] = HuPadDStk[i];
        s_padStkXf[i]    = (float)HuPadStkX[i] / 72.0f;
        s_padStkYf[i]    = (float)HuPadStkY[i] / 72.0f;
        s_padSubStkXf[i] = (float)HuPadSubStkX[i] / 59.0f;
        s_padSubStkYf[i] = (float)HuPadSubStkY[i] / 59.0f;
        s_padTrigLf[i]   = (float)HuPadTrigL[i] / 150.0f;
        s_padTrigRf[i]   = (float)HuPadTrigR[i] / 150.0f;

        PpcSth(PPC_ADDR_HuPadBtn     + (uint32_t)i * 2u, HuPadBtn[i]);
        PpcSth(PPC_ADDR_HuPadBtnDown + (uint32_t)i * 2u, HuPadBtnDown[i]);
        PpcSth(PPC_ADDR_HuPadBtnRep  + (uint32_t)i * 2u, HuPadBtnRep[i]);
        PpcSth(PPC_ADDR_HuPadDStk    + (uint32_t)i * 2u, HuPadDStk[i]);
        PpcSth(PPC_ADDR_HuPadDStkRep + (uint32_t)i * 2u, HuPadDStkRep[i]);
        PpcSth(PPC_ADDR_HuPadDStkDown+ (uint32_t)i * 2u, s_padDStkDown[i]);
        PpcSth(PPC_ADDR_HuPadBtnMask + (uint32_t)i * 2u, s_padBtnMask[i]);
        PpcStb(PPC_ADDR_HuPadStkX    + (uint32_t)i, (uint8_t)HuPadStkX[i]);
        PpcStb(PPC_ADDR_HuPadStkY    + (uint32_t)i, (uint8_t)HuPadStkY[i]);
        PpcStb(PPC_ADDR_HuPadSubStkX + (uint32_t)i, (uint8_t)HuPadSubStkX[i]);
        PpcStb(PPC_ADDR_HuPadSubStkY + (uint32_t)i, (uint8_t)HuPadSubStkY[i]);
        PpcStb(PPC_ADDR_HuPadTrigL   + (uint32_t)i, HuPadTrigL[i]);
        PpcStb(PPC_ADDR_HuPadTrigR   + (uint32_t)i, HuPadTrigR[i]);
        PpcSth(PPC_ADDR_Mp7PadBtn    + (uint32_t)i * 2u, Mp7PadBtn[i]);
        PpcSth(PPC_ADDR_Mp7PadBtnDown+ (uint32_t)i * 2u, Mp7PadBtnDown[i]);
        PpcStfs(PPC_ADDR_HuPadStkXf   + (uint32_t)i * 4u, s_padStkXf[i]);
        PpcStfs(PPC_ADDR_HuPadStkYf   + (uint32_t)i * 4u, s_padStkYf[i]);
        PpcStfs(PPC_ADDR_HuPadSubStkXf+ (uint32_t)i * 4u, s_padSubStkXf[i]);
        PpcStfs(PPC_ADDR_HuPadSubStkYf+ (uint32_t)i * 4u, s_padSubStkYf[i]);
        PpcStfs(PPC_ADDR_HuPadTrigLf  + (uint32_t)i * 4u, s_padTrigLf[i]);
        PpcStfs(PPC_ADDR_HuPadTrigRf  + (uint32_t)i * 4u, s_padTrigRf[i]);
    }
    PpcSth(PPC_ADDR_bowserPadBtnDown, bowserPadBtnDown);

    /* 3. Camera & overlay scalars */
    PpcWriteVec(PPC_ADDR_CRot, &CRot);
    PpcWriteVec(PPC_ADDR_Center, &Center);
    PpcStfs(PPC_ADDR_CZoom, CZoom);
    for (i = 0; i < 16; i++) {
        PpcWriteVec(PPC_ADDR_CRotM   + (uint32_t)i * 12u, &CRotM[i]);
        PpcWriteVec(PPC_ADDR_CenterM + (uint32_t)i * 12u, &CenterM[i]);
        PpcStfs(PPC_ADDR_CZoomM      + (uint32_t)i * 4u,  CZoomM[i]);
    }
    PpcStw(PPC_ADDR_GlobalCounter, GlobalCounter);
    PpcStw(PPC_ADDR_omSysExitReq, (uint32_t)omSysExitReq);
    PpcStb(PPC_ADDR_omUPauseFlag, (uint8_t)omUPauseFlag);
    PpcSth(PPC_ADDR_omovlevtno, (uint16_t)omovlevtno);
    PpcSth(PPC_ADDR_omovlstat,  (uint16_t)omovlstat);
    PpcStw(PPC_ADDR_partyVictoryCeremonyFlag, (uint32_t)partyVictoryCeremonyFlag);
    PpcStb(PPC_ADDR_boardTutorialF, (uint8_t)boardTutorialF);
    PpcStw(PPC_ADDR_fontcolor, (uint32_t)fontcolor);
    PpcStw(PPC_ADDR_messDataPtr, PpcHostToAddr(messDataPtr));

    /* 4. Board globals */
    PpcStw(PPC_ADDR_boardObjMan,   PpcProcFromNative(boardObjMan));
    PpcStw(PPC_ADDR_boardMainProc, PpcProcFromNative(boardMainProc));
    for (i = 0; i < 4; i++) {
        PpcSth(PPC_ADDR_boardPlayerMdl + (uint32_t)i * 2u, (uint16_t)boardPlayerMdl[i]);
        PpcSth(PPC_ADDR_mpsVsResult    + (uint32_t)i * 2u, (uint16_t)mpsVsResult[i]);
    }
    for (i = 0; i < 8; i++) {
        PpcSth(PPC_ADDR_boardSpaceStarTbl + (uint32_t)i * 2u, (uint16_t)boardSpaceStarTbl[i]);
    }
    PpcStb(PPC_ADDR_mpsVsState, (uint8_t)mpsVsState);
    PpcStw(PPC_ADDR_boardBlockPrize, (uint32_t)boardBlockPrize);
    PpcStw(PPC_ADDR_boardBlockText,  PPC_INTERN_MES_PTR(boardBlockText));

    /* boardCamera (32-bit PPC layout: 0x00 flags, 0x02 mask, 0x04 target_mdl, 0x06 target_space,
     * 0x08 quake_timer, 0x0C quake_strength, 0x10 fov..0x2C viewport_far,
     * 0x30 pos, 0x3C up, 0x48 target, 0x54 offset, 0x60 rot, 0x6C zoom) */
    {
        uint32_t bc = PPC_ADDR_boardCamera;
        uint8_t bflags = (boardCamera.hide_all ? 0x80u : 0u) |
                         (boardCamera.moving   ? 0x40u : 0u) |
                         (boardCamera.quaking  ? 0x20u : 0u);
        PpcStb(bc + 0x00u, bflags);
        PpcSth(bc + 0x02u, boardCamera.mask);
        PpcSth(bc + 0x04u, (uint16_t)boardCamera.target_mdl);
        PpcSth(bc + 0x06u, (uint16_t)boardCamera.target_space);
        PpcStw(bc + 0x08u, (uint32_t)boardCamera.quake_timer);
        PpcStfs(bc + 0x0Cu, boardCamera.quake_strength);
        PpcStfs(bc + 0x10u, boardCamera.fov);
        PpcStfs(bc + 0x14u, boardCamera.nnear);
        PpcStfs(bc + 0x18u, boardCamera.ffar);
        PpcStfs(bc + 0x1Cu, boardCamera.aspect);
        PpcStfs(bc + 0x20u, boardCamera.viewport_x);
        PpcStfs(bc + 0x24u, boardCamera.viewport_y);
        PpcStfs(bc + 0x28u, boardCamera.viewport_w);
        PpcStfs(bc + 0x2Cu, boardCamera.viewport_h);
        PpcStfs(bc + 0x30u, boardCamera.viewport_near);
        PpcStfs(bc + 0x34u, boardCamera.viewport_far);
        PpcWriteVec(bc + 0x38u, &boardCamera.pos);
        PpcWriteVec(bc + 0x44u, &boardCamera.up);
        PpcWriteVec(bc + 0x50u, &boardCamera.target);
        PpcWriteVec(bc + 0x5Cu, &boardCamera.offset);
        PpcWriteVec(bc + 0x68u, &boardCamera.rot);
        PpcStfs(bc + 0x74u, boardCamera.zoom);
    }

    /* bowserModeWork key fields read by mstory3Dll / mentDll */
    {
        uint32_t bw = PPC_ADDR_bowserModeWork;
        memcpy(PpcMemPtr(bw, 8), bowserModeWork.magic, 8);
        PpcSth(bw + 0x08u, bowserModeWork.version);
        PpcStb(bw + 0x0Au, bowserModeWork.active);
        PpcStb(bw + 0x0Bu, bowserModeWork.phase);
        PpcSth(bw + 0x0Cu, (uint16_t)bowserModeWork.space);
        PpcSth(bw + 0x0Eu, (uint16_t)bowserModeWork.bp);
        PpcStb(bw + 0x10u, bowserModeWork.trap_charges);
        PpcStb(bw + 0x11u, bowserModeWork.vault_stars);
        PpcStb(bw + 0x12u, bowserModeWork.team_stars);
        PpcStb(bw + 0x13u, bowserModeWork.star_goal);
        PpcStb(bw + 0x23u, bowserModeWork.winner);
    }

    PpcSyncHu3DCamToPpc();
    PpcSyncWinDataToPpc();
}

void PpcSyncDolFromPpc(void)
{
    int i;
    SystemState sysTmp;
    PlayerState plrTmp;
    GameStat    statTmp;

    if (!s_globalsInited) {
        return;
    }

    /* 1. GWSystem, GWPlayer[4], GWPlayerCfg[4], GWGameStat */
    memcpy(&sysTmp, PpcMemPtr(PPC_ADDR_GWSystem, sizeof(SystemState)), sizeof(SystemState));
    byteswap_systemstate(&sysTmp);
    GWSystem = sysTmp;

    for (i = 0; i < 4; i++) {
        uint32_t cfgBase = PPC_ADDR_GWPlayerCfg + (uint32_t)i * 10u;
        memcpy(&plrTmp, PpcMemPtr(PPC_ADDR_GWPlayer + (uint32_t)i * sizeof(PlayerState), sizeof(PlayerState)),
               sizeof(PlayerState));
        byteswap_playerstate(&plrTmp);
        GWPlayer[i] = plrTmp;

        GWPlayerCfg[i].character = (s16)PpcLha(cfgBase + 0u);
        GWPlayerCfg[i].pad_idx   = (s16)PpcLha(cfgBase + 2u);
        GWPlayerCfg[i].diff      = (s16)PpcLha(cfgBase + 4u);
        GWPlayerCfg[i].group     = (s16)PpcLha(cfgBase + 6u);
        GWPlayerCfg[i].iscom     = (s16)PpcLha(cfgBase + 8u);
    }

    memcpy(&statTmp, PpcMemPtr(PPC_ADDR_GWGameStat, sizeof(GameStat)), sizeof(GameStat));
    byteswap_gamestat(&statTmp);
    GWGameStat = statTmp;

    /* 2. Camera & overlay scalars */
    PpcReadVec(PPC_ADDR_CRot, &CRot);
    PpcReadVec(PPC_ADDR_Center, &Center);
    CZoom = (float)PpcLfs(PPC_ADDR_CZoom);
    for (i = 0; i < 16; i++) {
        PpcReadVec(PPC_ADDR_CRotM   + (uint32_t)i * 12u, &CRotM[i]);
        PpcReadVec(PPC_ADDR_CenterM + (uint32_t)i * 12u, &CenterM[i]);
        CZoomM[i] = (float)PpcLfs(PPC_ADDR_CZoomM + (uint32_t)i * 4u);
    }
    omovlevtno = (u16)PpcLhz(PPC_ADDR_omovlevtno);
    omovlstat  = (s16)PpcLha(PPC_ADDR_omovlstat);
    partyVictoryCeremonyFlag = (s32)PpcLwz(PPC_ADDR_partyVictoryCeremonyFlag);
    boardTutorialF = (s8)PpcLbz(PPC_ADDR_boardTutorialF);
    fontcolor  = (int)PpcLwz(PPC_ADDR_fontcolor);

    /* 3. Board globals & 16 hook bridges */
    for (i = 0; i < 4; i++) {
        mpsVsResult[i] = (s16)PpcLha(PPC_ADDR_mpsVsResult + (uint32_t)i * 2u);
    }
    for (i = 0; i < 8; i++) {
        boardSpaceStarTbl[i] = (s16)PpcLha(PPC_ADDR_boardSpaceStarTbl + (uint32_t)i * 2u);
    }
    mpsVsState      = (s8)PpcLbz(PPC_ADDR_mpsVsState);
    boardBlockPrize = (s32)PpcLwz(PPC_ADDR_boardBlockPrize);
    {
        uint32_t bt = PpcLwz(PPC_ADDR_boardBlockText);
        boardBlockText = (bt != 0) ? (char *)PpcAddrToHost(bt) : NULL;
    }

#define SYNC_HOOK(ppcSym, slotVar, nativeVar, bridgeFn) \
    do {                                                \
        uint32_t h_ = PpcLwz(ppcSym);                   \
        if (h_ != slotVar) {                            \
            slotVar   = h_;                             \
            nativeVar = (h_ != 0) ? (bridgeFn) : NULL;  \
        }                                               \
    } while (0)

    SYNC_HOOK(PPC_ADDR_boardComBranchHook, s_hookComBranch,   boardComBranchHook, Bridge_ComBranch);
    SYNC_HOOK(PPC_ADDR_boardLastTurnsHook, s_hookLastTurns,   boardLastTurnsHook, Bridge_LastTurns);
    SYNC_HOOK(PPC_ADDR_boardMgReturnHook,  s_hookMgReturn,    boardMgReturnHook,  Bridge_MgReturn);
    SYNC_HOOK(PPC_ADDR_boardMoveStartHook, s_hookMoveStart,   boardMoveStartHook, Bridge_MoveStart);
    SYNC_HOOK(PPC_ADDR_boardMusSwapHook,   s_hookMusSwap,     boardMusSwapHook,   Bridge_MusSwap);
    SYNC_HOOK(PPC_ADDR_boardStarAskHook,   s_hookStarAsk,     boardStarAskHook,   Bridge_StarAsk);
    SYNC_HOOK(PPC_ADDR_boardStarMesHook,   s_hookStarMes,     boardStarMesHook,   Bridge_StarMes);
    SYNC_HOOK(PPC_ADDR_boardStarNextHook,  s_hookStarNext,    boardStarNextHook,  Bridge_StarNext);
    SYNC_HOOK(PPC_ADDR_boardStarPriceHook, s_hookStarPrice,   boardStarPriceHook, Bridge_StarPrice);
    SYNC_HOOK(PPC_ADDR_boardStartMesHook,  s_hookStartMes,    boardStartMesHook,  Bridge_StartMes);
    SYNC_HOOK(PPC_ADDR_mpsLast5Hook,       s_hookMpsLast5,    mpsLast5Hook,       Bridge_MpsLast5);
    SYNC_HOOK(PPC_ADDR_mpsMoveStartHook,   s_hookMpsMoveSt,   mpsMoveStartHook,   Bridge_MpsMoveStart);
    SYNC_HOOK(PPC_ADDR_mpsMusHook,         s_hookMpsMus,      mpsMusHook,         Bridge_MpsMus);
    SYNC_HOOK(PPC_ADDR_mpsPickHook,        s_hookMpsPick,     mpsPickHook,        Bridge_MpsPick);
    SYNC_HOOK(PPC_ADDR_mpsStarNextHook,    s_hookMpsStarNext, mpsStarNextHook,    Bridge_MpsStarNext);
    SYNC_HOOK(PPC_ADDR_mpsStarShowHook,    s_hookMpsStarShow, mpsStarShowHook,    Bridge_MpsStarShow);
#undef SYNC_HOOK

    PpcSyncWinDataFromPpc();
    PpcSyncAllProcsFromPpc();
    PpcSyncAllHsfObjsFromPpc();
    PpcSyncAllSpacesFromPpc();
}

/* --------------------------------------------------------------------------
 * Callback Trampoline Pools (HuPrcCreate, Hu3DHookFunc, HuSprFunc, Board hooks)
 * -------------------------------------------------------------------------- */
#define PPC_PRC_TRAMP_MAX 64
static uint32_t s_prcFuncHandles[PPC_PRC_TRAMP_MAX];
static int      s_prcNextSlot = 0;

#define DEFINE_PRC_TRAMP(N)                                                                \
    static void PpcPrcTramp_##N(void) {                                                    \
        uint32_t h = s_prcFuncHandles[N];                                                  \
        if (h != 0) {                                                                      \
            PpcRunToPpcSync();                                                             \
            PpcCallIndirect(h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);            \
            PpcRunFromPpcSync();                                                           \
        }                                                                                  \
    }

#define PRC_ROW8(B) \
    DEFINE_PRC_TRAMP(B##0) DEFINE_PRC_TRAMP(B##1) DEFINE_PRC_TRAMP(B##2) DEFINE_PRC_TRAMP(B##3) \
    DEFINE_PRC_TRAMP(B##4) DEFINE_PRC_TRAMP(B##5) DEFINE_PRC_TRAMP(B##6) DEFINE_PRC_TRAMP(B##7)

DEFINE_PRC_TRAMP(0)  DEFINE_PRC_TRAMP(1)  DEFINE_PRC_TRAMP(2)  DEFINE_PRC_TRAMP(3)
DEFINE_PRC_TRAMP(4)  DEFINE_PRC_TRAMP(5)  DEFINE_PRC_TRAMP(6)  DEFINE_PRC_TRAMP(7)
DEFINE_PRC_TRAMP(8)  DEFINE_PRC_TRAMP(9)
PRC_ROW8(1) DEFINE_PRC_TRAMP(18) DEFINE_PRC_TRAMP(19)
PRC_ROW8(2) DEFINE_PRC_TRAMP(28) DEFINE_PRC_TRAMP(29)
PRC_ROW8(3) DEFINE_PRC_TRAMP(38) DEFINE_PRC_TRAMP(39)
PRC_ROW8(4) DEFINE_PRC_TRAMP(48) DEFINE_PRC_TRAMP(49)
PRC_ROW8(5) DEFINE_PRC_TRAMP(58) DEFINE_PRC_TRAMP(59)
DEFINE_PRC_TRAMP(60) DEFINE_PRC_TRAMP(61) DEFINE_PRC_TRAMP(62) DEFINE_PRC_TRAMP(63)

static void (* const s_prcTrampTbl[PPC_PRC_TRAMP_MAX])(void) = {
    PpcPrcTramp_0,  PpcPrcTramp_1,  PpcPrcTramp_2,  PpcPrcTramp_3,  PpcPrcTramp_4,  PpcPrcTramp_5,  PpcPrcTramp_6,  PpcPrcTramp_7,
    PpcPrcTramp_8,  PpcPrcTramp_9,  PpcPrcTramp_10, PpcPrcTramp_11, PpcPrcTramp_12, PpcPrcTramp_13, PpcPrcTramp_14, PpcPrcTramp_15,
    PpcPrcTramp_16, PpcPrcTramp_17, PpcPrcTramp_18, PpcPrcTramp_19, PpcPrcTramp_20, PpcPrcTramp_21, PpcPrcTramp_22, PpcPrcTramp_23,
    PpcPrcTramp_24, PpcPrcTramp_25, PpcPrcTramp_26, PpcPrcTramp_27, PpcPrcTramp_28, PpcPrcTramp_29, PpcPrcTramp_30, PpcPrcTramp_31,
    PpcPrcTramp_32, PpcPrcTramp_33, PpcPrcTramp_34, PpcPrcTramp_35, PpcPrcTramp_36, PpcPrcTramp_37, PpcPrcTramp_38, PpcPrcTramp_39,
    PpcPrcTramp_40, PpcPrcTramp_41, PpcPrcTramp_42, PpcPrcTramp_43, PpcPrcTramp_44, PpcPrcTramp_45, PpcPrcTramp_46, PpcPrcTramp_47,
    PpcPrcTramp_48, PpcPrcTramp_49, PpcPrcTramp_50, PpcPrcTramp_51, PpcPrcTramp_52, PpcPrcTramp_53, PpcPrcTramp_54, PpcPrcTramp_55,
    PpcPrcTramp_56, PpcPrcTramp_57, PpcPrcTramp_58, PpcPrcTramp_59, PpcPrcTramp_60, PpcPrcTramp_61, PpcPrcTramp_62, PpcPrcTramp_63
};

void (*PpcAllocVoidTrampoline(uint32_t fnHandle))(void)
{
    int i, slot;
    if (fnHandle == 0) {
        return NULL;
    }
    for (i = 0; i < PPC_PRC_TRAMP_MAX; i++) {
        if (s_prcFuncHandles[i] == fnHandle) {
            return s_prcTrampTbl[i];
        }
    }
    slot = (s_prcNextSlot++) & (PPC_PRC_TRAMP_MAX - 1);
    s_prcFuncHandles[slot] = fnHandle;
    return s_prcTrampTbl[slot];
}

/* Hu3DHookFuncCreate(void (*hook)(HU3DMODEL *modelP, Mtx mtx)) trampolines */
#define PPC_MHOOK_MAX 32
static uint32_t s_mhookHandles[PPC_MHOOK_MAX];
static int      s_mhookNext = 0;

static void PpcRunModelHookSlot(int slot, HU3DMODEL *modelP, Mtx mtx)
{
    uint32_t h = s_mhookHandles[slot];
    int mdlIdx;
    uint32_t mdlAddr, mtxSp, savedSp = 0;
    if (h == 0) {
        return;
    }
    mdlIdx = (int)(modelP - Hu3DData);
    if (mdlIdx >= 0 && mdlIdx < HU3D_MODEL_MAX) {
        PpcSyncHu3DModelSlotToPpc(mdlIdx);
        mdlAddr = PPC_ADDR_Hu3DData + (uint32_t)mdlIdx * 0x124u;
    } else {
        mdlAddr = 0;
    }
    mtxSp = PpcStackAlloc(&savedSp, 64);
    PpcWriteMtx(mtxSp, mtx);
    PpcCallIndirect(h, mdlAddr, mtxSp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    PpcStackFree(savedSp);
}

#define DEF_MHOOK(N) static void PpcMHook_##N(HU3DMODEL *m, Mtx mtx) { PpcRunModelHookSlot(N, m, mtx); }
DEF_MHOOK(0)  DEF_MHOOK(1)  DEF_MHOOK(2)  DEF_MHOOK(3)  DEF_MHOOK(4)  DEF_MHOOK(5)  DEF_MHOOK(6)  DEF_MHOOK(7)
DEF_MHOOK(8)  DEF_MHOOK(9)  DEF_MHOOK(10) DEF_MHOOK(11) DEF_MHOOK(12) DEF_MHOOK(13) DEF_MHOOK(14) DEF_MHOOK(15)
DEF_MHOOK(16) DEF_MHOOK(17) DEF_MHOOK(18) DEF_MHOOK(19) DEF_MHOOK(20) DEF_MHOOK(21) DEF_MHOOK(22) DEF_MHOOK(23)
DEF_MHOOK(24) DEF_MHOOK(25) DEF_MHOOK(26) DEF_MHOOK(27) DEF_MHOOK(28) DEF_MHOOK(29) DEF_MHOOK(30) DEF_MHOOK(31)

static const HU3DMODELHOOK s_mhookTbl[PPC_MHOOK_MAX] = {
    PpcMHook_0,  PpcMHook_1,  PpcMHook_2,  PpcMHook_3,  PpcMHook_4,  PpcMHook_5,  PpcMHook_6,  PpcMHook_7,
    PpcMHook_8,  PpcMHook_9,  PpcMHook_10, PpcMHook_11, PpcMHook_12, PpcMHook_13, PpcMHook_14, PpcMHook_15,
    PpcMHook_16, PpcMHook_17, PpcMHook_18, PpcMHook_19, PpcMHook_20, PpcMHook_21, PpcMHook_22, PpcMHook_23,
    PpcMHook_24, PpcMHook_25, PpcMHook_26, PpcMHook_27, PpcMHook_28, PpcMHook_29, PpcMHook_30, PpcMHook_31
};

HU3DMODELHOOK PpcAllocModelHook(uint32_t fnHandle)
{
    int i, slot;
    if (fnHandle == 0) {
        return NULL;
    }
    for (i = 0; i < PPC_MHOOK_MAX; i++) {
        if (s_mhookHandles[i] == fnHandle) {
            return s_mhookTbl[i];
        }
    }
    slot = (s_mhookNext++) & (PPC_MHOOK_MAX - 1);
    s_mhookHandles[slot] = fnHandle;
    return s_mhookTbl[slot];
}

/* Hu3DLayerHookSet / Hu3DCameraLayerHookSet (void (*hook)(s16 layerNo)) */
#define PPC_LHOOK_MAX 16
static uint32_t s_lhookHandles[PPC_LHOOK_MAX];
static int      s_lhookNext = 0;
#define DEF_LHOOK(N) static void PpcLHook_##N(s16 l) { if (s_lhookHandles[N]) PpcCallIndirect(s_lhookHandles[N], (uint32_t)(int32_t)l, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0); }
DEF_LHOOK(0) DEF_LHOOK(1) DEF_LHOOK(2) DEF_LHOOK(3) DEF_LHOOK(4) DEF_LHOOK(5) DEF_LHOOK(6) DEF_LHOOK(7)
DEF_LHOOK(8) DEF_LHOOK(9) DEF_LHOOK(10) DEF_LHOOK(11) DEF_LHOOK(12) DEF_LHOOK(13) DEF_LHOOK(14) DEF_LHOOK(15)
static const HU3DLAYERHOOK s_lhookTbl[PPC_LHOOK_MAX] = {
    PpcLHook_0, PpcLHook_1, PpcLHook_2, PpcLHook_3, PpcLHook_4, PpcLHook_5, PpcLHook_6, PpcLHook_7,
    PpcLHook_8, PpcLHook_9, PpcLHook_10, PpcLHook_11, PpcLHook_12, PpcLHook_13, PpcLHook_14, PpcLHook_15
};
HU3DLAYERHOOK PpcAllocLayerHook(uint32_t fnHandle)
{
    int i, slot;
    if (fnHandle == 0) return NULL;
    for (i = 0; i < PPC_LHOOK_MAX; i++) if (s_lhookHandles[i] == fnHandle) return s_lhookTbl[i];
    slot = (s_lhookNext++) & (PPC_LHOOK_MAX - 1);
    s_lhookHandles[slot] = fnHandle;
    return s_lhookTbl[slot];
}

/* HuSprFuncCreate(void (*func)(HUSPRITE *spr)) */
#define PPC_SPRFN_MAX 16
static uint32_t s_sprFnHandles[PPC_SPRFN_MAX];
static int      s_sprFnNext = 0;
static void PpcRunSprFunc(int slot, HUSPRITE *spr)
{
    uint32_t h = s_sprFnHandles[slot];
    uint32_t sp, saved = 0;
    if (h == 0 || spr == NULL) return;
    sp = PpcStackAlloc(&saved, 0x60u);
    /* PowerPC HUSPRITE layout: 0x00 r,g,b,drawNo, 0x04 animNo..prio, 0x0E pad, 0x10 time, 0x14 pos, 0x1C zRot, 0x20 scale, 0x28 speed, 0x2C a, 0x44 work[4] */
    PpcStb(sp + 0x00u, spr->r); PpcStb(sp + 0x01u, spr->g); PpcStb(sp + 0x02u, spr->b); PpcStb(sp + 0x03u, spr->drawNo);
    PpcSth(sp + 0x08u, (uint16_t)spr->attr); PpcSth(sp + 0x0Cu, (uint16_t)spr->prio);
    PpcStfs(sp + 0x10u, spr->time); PpcWriteVec2(sp + 0x14u, &spr->pos); PpcStfs(sp + 0x1Cu, spr->zRot);
    PpcWriteVec2(sp + 0x20u, &spr->scale); PpcStfs(sp + 0x28u, spr->speed); PpcStfs(sp + 0x2Cu, spr->a);
    PpcSth(sp + 0x44u, (uint16_t)spr->work[0]); PpcSth(sp + 0x46u, (uint16_t)spr->work[1]);
    PpcSth(sp + 0x48u, (uint16_t)spr->work[2]); PpcSth(sp + 0x4Au, (uint16_t)spr->work[3]);
    PpcCallIndirect(h, sp, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    spr->work[0] = (s16)PpcLha(sp + 0x44u); spr->work[1] = (s16)PpcLha(sp + 0x46u);
    spr->work[2] = (s16)PpcLha(sp + 0x48u); spr->work[3] = (s16)PpcLha(sp + 0x4Au);
    PpcStackFree(saved);
}
#define DEF_SPRFN(N) static void PpcSprFn_##N(HUSPRITE *s) { PpcRunSprFunc(N, s); }
DEF_SPRFN(0) DEF_SPRFN(1) DEF_SPRFN(2) DEF_SPRFN(3) DEF_SPRFN(4) DEF_SPRFN(5) DEF_SPRFN(6) DEF_SPRFN(7)
DEF_SPRFN(8) DEF_SPRFN(9) DEF_SPRFN(10) DEF_SPRFN(11) DEF_SPRFN(12) DEF_SPRFN(13) DEF_SPRFN(14) DEF_SPRFN(15)
static const HUSPRFUNC s_sprFnTbl[PPC_SPRFN_MAX] = {
    PpcSprFn_0, PpcSprFn_1, PpcSprFn_2, PpcSprFn_3, PpcSprFn_4, PpcSprFn_5, PpcSprFn_6, PpcSprFn_7,
    PpcSprFn_8, PpcSprFn_9, PpcSprFn_10, PpcSprFn_11, PpcSprFn_12, PpcSprFn_13, PpcSprFn_14, PpcSprFn_15
};
HUSPRFUNC PpcAllocSprFunc(uint32_t fnHandle)
{
    int i, slot;
    if (fnHandle == 0) return NULL;
    for (i = 0; i < PPC_SPRFN_MAX; i++) if (s_sprFnHandles[i] == fnHandle) return s_sprFnTbl[i];
    slot = (s_sprFnNext++) & (PPC_SPRFN_MAX - 1);
    s_sprFnHandles[slot] = fnHandle;
    return s_sprFnTbl[slot];
}

/* Board event & turn hooks */
static uint32_t s_walkEvtH = 0, s_walkMiniEvtH = 0, s_landEvtH = 0, s_landPreH = 0;
static uint32_t s_preTurnH[4], s_postTurnH[4], s_mp3TurnH = 0, s_mp3RoundH = 0;
static uint32_t s_camCalcH = 0, s_lightSetH = 0, s_lightResetH = 0, s_item3HookH = 0, s_orbHookH = 0;

static s32  Bridge_WalkEvt(void)      { return (s32)PpcInvokeHook(s_walkEvtH, 0, 0); }
static s32  Bridge_WalkMiniEvt(void)  { return (s32)PpcInvokeHook(s_walkMiniEvtH, 0, 0); }
static s32  Bridge_LandEvt(void)      { return (s32)PpcInvokeHook(s_landEvtH, 0, 0); }
static BOOL Bridge_LandPre(s32 p, s32 sp) { return (BOOL)PpcInvokeHook(s_landPreH, (uint32_t)p, (uint32_t)sp); }
static s32  Bridge_PreTurn0(void)     { return (s32)PpcInvokeHook(s_preTurnH[0], 0, 0); }
static s32  Bridge_PreTurn1(void)     { return (s32)PpcInvokeHook(s_preTurnH[1], 0, 0); }
static s32  Bridge_PreTurn2(void)     { return (s32)PpcInvokeHook(s_preTurnH[2], 0, 0); }
static s32  Bridge_PreTurn3(void)     { return (s32)PpcInvokeHook(s_preTurnH[3], 0, 0); }
static s32  Bridge_PostTurn0(void)    { return (s32)PpcInvokeHook(s_postTurnH[0], 0, 0); }
static s32  Bridge_PostTurn1(void)    { return (s32)PpcInvokeHook(s_postTurnH[1], 0, 0); }
static s32  Bridge_PostTurn2(void)    { return (s32)PpcInvokeHook(s_postTurnH[2], 0, 0); }
static s32  Bridge_PostTurn3(void)    { return (s32)PpcInvokeHook(s_postTurnH[3], 0, 0); }
static void Bridge_Mp3Turn(s32 p)     { (void)PpcInvokeHook(s_mp3TurnH, (uint32_t)p, 0); }
static void Bridge_Mp3Round(void)     { (void)PpcInvokeHook(s_mp3RoundH, 0, 0); }
static void Bridge_LightSet(void)     { (void)PpcInvokeHook(s_lightSetH, 0, 0); }
static void Bridge_LightReset(void)   { (void)PpcInvokeHook(s_lightResetH, 0, 0); }
static s32  Bridge_Item3Hook(s32 p, s32 item, s32 arg2)
{
    uint32_t res;
    if (s_item3HookH == 0) return 0;
    PpcRunToPpcSync();
    res = PpcCallIndirect(s_item3HookH, (uint32_t)p, (uint32_t)item, (uint32_t)arg2, 0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcRunFromPpcSync();
    return (s32)res;
}
static BOOL Bridge_OrbHook(s32 p, s32 orb, s32 arg2, s16 arg3)
{
    uint32_t res;
    if (s_orbHookH == 0) return 0;
    PpcRunToPpcSync();
    res = PpcCallIndirect(s_orbHookH, (uint32_t)p, (uint32_t)orb, (uint32_t)arg2, (uint32_t)(int32_t)arg3, 0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcRunFromPpcSync();
    return (BOOL)res;
}
static void Bridge_CamPosCalc(BoardCameraData *cam)
{
    if (s_camCalcH == 0 || cam == NULL) return;
    PpcRunToPpcSync();
    PpcCallIndirect(s_camCalcH, PPC_ADDR_boardCamera, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
    PpcReadVec(PPC_ADDR_boardCamera + 0x38u, &cam->pos);
    PpcReadVec(PPC_ADDR_boardCamera + 0x44u, &cam->up);
    PpcReadVec(PPC_ADDR_boardCamera + 0x50u, &cam->target);
    PpcRunFromPpcSync();
}

/* --------------------------------------------------------------------------
 * PowerPC EABI Runtime & C++ / Math / String / Variadic Thunks
 * -------------------------------------------------------------------------- */
uint32_t PpcThunk___ptmf_scall(RARGS)
{
    uint32_t ptmf      = g_ppcRecompR12;
    int32_t  thisDelta = (int32_t)PpcLwz(ptmf + 0u);
    int32_t  vOffset   = (int32_t)PpcLwz(ptmf + 4u);
    uint32_t fData     = PpcLwz(ptmf + 8u);
    uint32_t thisPtr   = a3 + (uint32_t)thisDelta;
    uint32_t target;

    if (vOffset < 0) {
        target = fData;
    } else {
        uint32_t vptr = PpcLwz(thisPtr + fData);
        target = PpcLwz(vptr + (uint32_t)vOffset);
    }
    return PpcCallIndirect(target, thisPtr, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8);
}

uint32_t PpcThunk___div2i(RARGS)
{
    int64_t num = ((int64_t)(int32_t)a3 << 32) | (uint64_t)a4;
    int64_t den = ((int64_t)(int32_t)a5 << 32) | (uint64_t)a6;
    int64_t q   = (den != 0) ? (num / den) : 0;
    g_ppcRecompR4 = (uint32_t)((uint64_t)q & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)((uint64_t)q >> 32);
}

uint32_t PpcThunk___div2u(RARGS)
{
    uint64_t num = ((uint64_t)a3 << 32) | (uint64_t)a4;
    uint64_t den = ((uint64_t)a5 << 32) | (uint64_t)a6;
    uint64_t q   = (den != 0) ? (num / den) : 0;
    g_ppcRecompR4 = (uint32_t)(q & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)(q >> 32);
}

uint32_t PpcThunk___mod2i(RARGS)
{
    int64_t num = ((int64_t)(int32_t)a3 << 32) | (uint64_t)a4;
    int64_t den = ((int64_t)(int32_t)a5 << 32) | (uint64_t)a6;
    int64_t r   = (den != 0) ? (num % den) : 0;
    g_ppcRecompR4 = (uint32_t)((uint64_t)r & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)((uint64_t)r >> 32);
}

uint32_t PpcThunk___mod2u(RARGS)
{
    uint64_t num = ((uint64_t)a3 << 32) | (uint64_t)a4;
    uint64_t den = ((uint64_t)a5 << 32) | (uint64_t)a6;
    uint64_t r   = (den != 0) ? (num % den) : 0;
    g_ppcRecompR4 = (uint32_t)(r & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)(r >> 32);
}

uint32_t PpcThunk___shl2i(RARGS)
{
    uint64_t val = (((uint64_t)a3 << 32) | (uint64_t)a4) << (a5 & 63u);
    g_ppcRecompR4 = (uint32_t)(val & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)(val >> 32);
}

uint32_t PpcThunk___shr2i(RARGS)
{
    int64_t val = (int64_t)(((uint64_t)a3 << 32) | (uint64_t)a4) >> (a5 & 63u);
    g_ppcRecompR4 = (uint32_t)((uint64_t)val & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)((uint64_t)val >> 32);
}

uint32_t PpcThunk___shr2u(RARGS)
{
    uint64_t val = (((uint64_t)a3 << 32) | (uint64_t)a4) >> (a5 & 63u);
    g_ppcRecompR4 = (uint32_t)(val & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)(val >> 32);
}

uint32_t PpcThunk___cvt_fp2unsigned(RARGS)
{
    (void)a3;(void)a4;(void)a5;(void)a6;(void)a7;(void)a8;(void)a9;(void)a10;
    (void)b2;(void)b3;(void)b4;(void)b5;(void)b6;(void)b7;(void)b8;
    if (b1 <= 0.0) return 0u;
    if (b1 >= 4294967295.0) return 0xFFFFFFFFu;
    return (uint32_t)b1;
}

uint32_t PpcThunk___cvt_ull_flt(RARGS)
{
    uint64_t v = ((uint64_t)a3 << 32) | (uint64_t)a4;
    g_ppcRecompF1 = (double)(float)v;
    return 0u;
}

uint32_t PpcThunk___cvt_sll_flt(RARGS)
{
    int64_t v = (int64_t)(((uint64_t)a3 << 32) | (uint64_t)a4);
    g_ppcRecompF1 = (double)(float)v;
    return 0u;
}

uint32_t PpcThunk___cvt_dbl_usll(RARGS)
{
    uint64_t v = (b1 <= 0.0) ? 0ULL : (uint64_t)b1;
    g_ppcRecompR4 = (uint32_t)(v & 0xFFFFFFFFu);
    g_ppcHasR4    = 1;
    return (uint32_t)(v >> 32);
}

/* PowerPC EABI __va_arg(ap_ppc, type) over g_ppcArenaBase */
uint32_t PpcThunk___va_arg(RARGS)
{
    uint32_t list      = a3;
    int32_t  type      = (int32_t)a4;
    int32_t  isFpr     = (type == 3);
    uint32_t regOff    = isFpr ? (list + 1u) : (list + 0u);
    int32_t  g_reg     = (int32_t)PpcLbz(regOff);
    int32_t  maxsize   = 8;
    uint32_t size      = 4u;
    int32_t  increment = 1;
    int32_t  even      = 0;
    uint32_t fpr_off   = 0u;
    uint32_t regsize   = 4u;
    uint32_t addr;

    if (type == 3) {
        size    = 8u;
        fpr_off = 32u;
        regsize = 8u;
    }
    if (type == 2) {
        size      = 8u;
        maxsize   = 7;
        if (g_reg & 1) even = 1;
        increment = 2;
    }
    if (g_reg < maxsize) {
        uint32_t reg_save_area = PpcLwz(list + 8u);
        g_reg += even;
        addr   = reg_save_area + fpr_off + (uint32_t)g_reg * regsize;
        PpcStb(regOff, (uint32_t)(g_reg + increment));
    } else {
        uint32_t input_arg = PpcLwz(list + 4u);
        PpcStb(regOff, 8u);
        addr = (input_arg + (size - 1u)) & ~(size - 1u);
        PpcStw(list + 4u, addr + size);
    }
    if (type == 0) {
        addr = PpcLwz(addr);
    }
    return addr;
}

uint32_t PpcThunk___construct_array(RARGS)
{
    uint32_t block = a3, ctor = a4, size = a6, n = a7, i;
    if (ctor != 0) {
        for (i = 0; i < n; i++) {
            PpcCallIndirect(ctor, block + i * size, 1u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        }
    }
    return 0;
}

uint32_t PpcThunk___destroy_arr(RARGS)
{
    uint32_t block = a3, dtor = a4, size = a5, n = a6, i;
    if (dtor != 0) {
        for (i = n; i > 0; i--) {
            PpcCallIndirect(dtor, block + (i - 1u) * size, (uint32_t)-1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        }
    }
    return 0;
}

/* Reentrant qsort over big-endian PPC memory */
static void PpcQsortRec(uint32_t base, int lo, int hi, uint32_t size, uint32_t cmpHandle, uint8_t *tmp)
{
    int i = lo, j = hi;
    uint32_t pivAddr;
    uint8_t pivBuf[256];
    uint8_t *pivHeap = NULL;
    uint8_t *piv;
    uint32_t pivSp, savedSp = 0;

    if (lo >= hi || size == 0) {
        return;
    }
    piv = (size <= sizeof(pivBuf)) ? pivBuf : (pivHeap = (uint8_t *)malloc(size));
    memcpy(piv, PpcMemPtr(base + (uint32_t)((lo + hi) / 2) * size, size), size);
    pivSp = PpcStackAlloc(&savedSp, size + 16u);
    memcpy(PpcMemPtr(pivSp, size), piv, size);
    pivAddr = pivSp;

    while (i <= j) {
        while ((int32_t)PpcCallIndirect(cmpHandle, base + (uint32_t)i * size, pivAddr, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0) < 0) {
            i++;
        }
        while ((int32_t)PpcCallIndirect(cmpHandle, base + (uint32_t)j * size, pivAddr, 0,0,0,0,0,0, 0,0,0,0,0,0,0,0) > 0) {
            j--;
        }
        if (i <= j) {
            uint8_t *pi = PpcMemPtr(base + (uint32_t)i * size, size);
            uint8_t *pj = PpcMemPtr(base + (uint32_t)j * size, size);
            memcpy(tmp, pi, size);
            memcpy(pi, pj, size);
            memcpy(pj, tmp, size);
            i++;
            j--;
        }
    }
    PpcStackFree(savedSp);
    if (pivHeap) free(pivHeap);
    if (lo < j) PpcQsortRec(base, lo, j, size, cmpHandle, tmp);
    if (i < hi) PpcQsortRec(base, i, hi, size, cmpHandle, tmp);
}

uint32_t PpcThunk_qsort(RARGS)
{
    uint32_t base = a3, nmemb = a4, size = a5, cmp = a6;
    uint8_t stackTmp[256];
    uint8_t *tmp;
    if (base == 0 || nmemb <= 1 || size == 0 || cmp == 0) {
        return 0;
    }
    tmp = (size <= sizeof(stackTmp)) ? stackTmp : (uint8_t *)malloc(size);
    PpcQsortRec(base, 0, (int)nmemb - 1, size, cmp, tmp);
    if (tmp != stackTmp) free(tmp);
    return 0;
}

/* Variadic string formatter pulling args from PPC EABI GPRs/FPRs + stack */
int PpcFormatArgs(char *out, size_t outCap, const char *fmt, int nextGpr,
                  const uint32_t gpr[8], const double fpr[8], uint32_t callerSp)
{
    size_t pos = 0;
    int nextFpr = 0;
    uint32_t stackCur = callerSp + 8u;
    const char *p = fmt;

    if (outCap == 0) return 0;
    if (fmt == NULL) {
        out[0] = '\0';
        return 0;
    }
    while (*p && pos + 1 < outCap) {
        if (*p != '%') {
            out[pos++] = *p++;
            continue;
        }
        p++;
        if (*p == '%') {
            out[pos++] = *p++;
            continue;
        }
        {
            char spec[32];
            int si = 0, isLongLong = 0;
            char conv;
            char piece[512];
            spec[si++] = '%';
            while (*p && strchr("-+ #0", *p) && si < 24) spec[si++] = *p++;
            if (*p == '*') {
                uint32_t w = (nextGpr < 8) ? gpr[nextGpr++] : (stackCur += 4u, PpcLwz(stackCur - 4u));
                si += snprintf(spec + si, sizeof(spec) - (size_t)si, "%d", (int32_t)w);
                p++;
            } else {
                while (*p >= '0' && *p <= '9' && si < 24) spec[si++] = *p++;
            }
            if (*p == '.') {
                spec[si++] = *p++;
                if (*p == '*') {
                    uint32_t pr = (nextGpr < 8) ? gpr[nextGpr++] : (stackCur += 4u, PpcLwz(stackCur - 4u));
                    si += snprintf(spec + si, sizeof(spec) - (size_t)si, "%d", (int32_t)pr);
                    p++;
                } else {
                    while (*p >= '0' && *p <= '9' && si < 24) spec[si++] = *p++;
                }
            }
            while (*p && (*p == 'h' || *p == 'l' || *p == 'L' || *p == 'z')) {
                if (*p == 'l' && p[1] == 'l') {
                    isLongLong = 1;
                    spec[si++] = 'l';
                    spec[si++] = 'l';
                    p += 2;
                    break;
                }
                if (*p != 'l') spec[si++] = *p;
                p++;
            }
            conv = *p ? *p++ : '\0';
            if (!conv) break;
            spec[si++] = conv;
            spec[si]   = '\0';

            piece[0] = '\0';
            if (conv == 'f' || conv == 'F' || conv == 'e' || conv == 'E' || conv == 'g' || conv == 'G') {
                double dv;
                if (nextFpr < 8) {
                    dv = fpr[nextFpr++];
                } else {
                    stackCur = (stackCur + 7u) & ~7u;
                    dv = PpcLfd(stackCur);
                    stackCur += 8u;
                }
                snprintf(piece, sizeof(piece), spec, dv);
            } else if (conv == 's') {
                uint32_t sp = (nextGpr < 8) ? gpr[nextGpr++] : (stackCur += 4u, PpcLwz(stackCur - 4u));
                const char *s = (sp != 0) ? (const char *)PpcAddrToHost(sp) : "(null)";
                snprintf(piece, sizeof(piece), spec, s ? s : "(null)");
            } else if (isLongLong) {
                uint32_t hi, lo;
                if (nextGpr & 1) nextGpr++;
                if (nextGpr <= 6) {
                    hi = gpr[nextGpr];
                    lo = gpr[nextGpr + 1];
                    nextGpr += 2;
                } else {
                    nextGpr = 8;
                    stackCur = (stackCur + 7u) & ~7u;
                    hi = PpcLwz(stackCur);
                    lo = PpcLwz(stackCur + 4u);
                    stackCur += 8u;
                }
                snprintf(piece, sizeof(piece), spec, (((uint64_t)hi << 32) | (uint64_t)lo));
            } else if (conv == 'd' || conv == 'i' || conv == 'c') {
                uint32_t v = (nextGpr < 8) ? gpr[nextGpr++] : (stackCur += 4u, PpcLwz(stackCur - 4u));
                snprintf(piece, sizeof(piece), spec, (int32_t)v);
            } else {
                uint32_t v = (nextGpr < 8) ? gpr[nextGpr++] : (stackCur += 4u, PpcLwz(stackCur - 4u));
                snprintf(piece, sizeof(piece), spec, v);
            }
            {
                size_t pl = strlen(piece);
                if (pos + pl >= outCap) pl = outCap - 1 - pos;
                memcpy(out + pos, piece, pl);
                pos += pl;
            }
        }
    }
    out[pos] = '\0';
    return (int)pos;
}

/* Stack-overflow 9th-arg helpers */
uint32_t Mp7StkHu3DCameraPosSet(RARGS, uint32_t sp8)
{
    float tz = (float)PpcLfs(sp8);
    Hu3DCameraPosSet((s32)a3, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6, (float)b7, (float)b8, tz);
    return 0;
}

uint32_t Mp7StkGXInitTexObjCI(RARGS, uint32_t sp8)
{
    uint32_t tlutName = PpcLwz(sp8);
    GXTexObj *obj = PpcGetTexObj(a3, 1);
    void *data = (a4 != 0) ? PpcAddrToHost(a4) : NULL;
    if (obj != NULL) {
        GXInitTexObjCI(obj, data, (u16)a5, (u16)a6, (GXCITexFmt)a7, (GXTexWrapMode)a8, (GXTexWrapMode)a9, (GXBool)a10, tlutName);
        PpcStw(a3 + 0u, a4);
        PpcSth(a3 + 4u, (uint16_t)a5);
        PpcSth(a3 + 6u, (uint16_t)a6);
        PpcStw(a3 + 8u, a7);
    }
    return 0;
}


/* --- Auto-Generated Type-Exact DOL Thunks --- */

uint32_t PpcThunk_BoardAllyCountGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardAllyCountGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardAllyReset(RARGS)
{
    PpcRunFromPpcSync();
    BoardAllyReset();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardAudSeqFadeOut(RARGS)
{
    PpcRunFromPpcSync();
    BoardAudSeqFadeOut((s32)a3, (u16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardAudSeqFadeOutAll(RARGS)
{
    PpcRunFromPpcSync();
    BoardAudSeqFadeOutAll();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardAudSeqPause(RARGS)
{
    PpcRunFromPpcSync();
    BoardAudSeqPause((s32)a3, (s32)a4, (u16)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardBattleStart(RARGS)
{
    PpcRunFromPpcSync();
    BoardBattleStart();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardBlockExec(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardBlockExec((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardBooHouseHostSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardBooHouseHostSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardBowserSuitModelGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)BoardBowserSuitModelGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardCameraCullCheck(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardCameraCullCheck((a_0 ? (Vec *)&v_0 : NULL), (float)b1);
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    return res_;
}

uint32_t PpcThunk_BoardCameraFovSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraFovSet((float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraMotionIsDone(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardCameraMotionIsDone();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardCameraMotionStart(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardCameraMotionStart((s16)a3, (a_1 ? (Vec *)&v_1 : NULL), (float)b1, (float)b2);
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardCameraMotionStartEx(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    BoardCameraMotionStartEx((s16)a3, (a_1 ? (Vec *)&v_1 : NULL), (a_2 ? (Vec *)&v_2 : NULL), (float)b1, (float)b2, (s16)a6);
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_BoardCameraMotionWait(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraMotionWait();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraMoveSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraMoveSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraNearFarSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraNearFarSet((float)b1, (float)b2);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraOffsetSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraOffsetSet((float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraPosCalcFuncSet(RARGS){ s_camCalcH = a3; BoardCameraPosCalcFuncSet(a3 ? Bridge_CamPosCalc : NULL); return 0u; }

uint32_t PpcThunk_BoardCameraPosGet(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardCameraPosGet((a_0 ? (Vec *)&v_0 : NULL));
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    return res_;
}

uint32_t PpcThunk_BoardCameraQuakeReset(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraQuakeReset();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraQuakeSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraQuakeSet((s32)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraRotSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraRotSet((float)b1, (float)b2);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraTargetGet(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardCameraTargetGet((a_0 ? (Vec *)&v_0 : NULL));
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    return res_;
}

uint32_t PpcThunk_BoardCameraTargetModelSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraTargetModelSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraTargetPlayerSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraTargetPlayerSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraTargetSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraTargetSet((float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraTargetSpaceSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraTargetSpaceSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraViewSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraViewSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraXRotZoomSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraXRotZoomSet((float)b1, (float)b2);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCameraZoomSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardCameraZoomSet((float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardCoinChgCreate(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s8)BoardCoinChgCreate((a_0 ? (Vec*)&v_0 : NULL), (s8)a4);
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    return res_;
}

uint32_t PpcThunk_BoardCoinChgKillCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardCoinChgKillCheck((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardComKeySetDown(RARGS)
{
    PpcRunFromPpcSync();
    BoardComKeySetDown();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardComKeySetLeft(RARGS)
{
    PpcRunFromPpcSync();
    BoardComKeySetLeft();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardComKeySetRight(RARGS)
{
    PpcRunFromPpcSync();
    BoardComKeySetRight();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardComKeySetUp(RARGS)
{
    PpcRunFromPpcSync();
    BoardComKeySetUp();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardComPreferItemGet(RARGS)
{
    uint32_t a_1 = a4;
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s8)BoardComPreferItemGet((s32)a3, (a_1 ? (s8 *)PpcAddrToHost(a_1) : NULL), (s8)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardDAngleCalc(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardDAngleCalc((float)b1);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardDAngleCalcRange(RARGS)
{
    uint32_t a_0 = a3; float fl_0[16]; if (a_0) { for (int k_=0; k_<16; k_++) fl_0[k_] = (float)PpcLfs(a_0 + (uint32_t)k_*4u); }
    float fl_orig_0[16]; if (a_0) memcpy(fl_orig_0, fl_0, sizeof(fl_0));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardDAngleCalcRange((a_0 ? fl_0 : NULL), (float)b1, (float)b2);
    PpcRunToPpcSync();
    if (a_0) { for (int k_=0; k_<16; k_++) if (fl_0[k_] != fl_orig_0[k_]) PpcStfs(a_0 + (uint32_t)k_*4u, fl_0[k_]); }
    return res_;
}

uint32_t PpcThunk_BoardEraMp5FreeItemGive(RARGS)
{
    PpcRunFromPpcSync();
    BoardEraMp5FreeItemGive((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardEventFlagGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardEventFlagGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardIsKill(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardIsKill();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardItemFull(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)BoardItemFull((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardItemSlotMax(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardItemSlotMax();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardJamboreeBuddyHas(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardJamboreeBuddyHas((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardJamboreeBuddySecondStar(RARGS)
{
    PpcRunFromPpcSync();
    BoardJamboreeBuddySecondStar((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardJunctionMaskSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardJunctionMaskSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardLandBlueExec(RARGS)
{
    PpcRunFromPpcSync();
    BoardLandBlueExec((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardLandPreHookSet(RARGS)            { s_landPreH = a3; BoardLandPreHookSet(a3 ? Bridge_LandPre : NULL); return 0u; }

uint32_t PpcThunk_BoardLast5GfxInit(RARGS)
{
    PpcRunFromPpcSync();
    BoardLast5GfxInit();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardLightHookSet(RARGS)        { s_lightSetH = a3; s_lightResetH = a4; BoardLightHookSet(a3 ? Bridge_LightSet : NULL, a4 ? Bridge_LightReset : NULL); return 0u; }

uint32_t PpcThunk_BoardLotteryHostSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardLotteryHostSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMGDoneFlagGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardMGDoneFlagGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardMGDoneFlagSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardMGDoneFlagSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMGExit(RARGS)
{
    PpcRunFromPpcSync();
    BoardMGExit();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMTXCalcLookAt(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    PpcRunFromPpcSync();
    BoardMTXCalcLookAt(m_0, (a_1 ? (Vec *)&v_1 : NULL), (a_2 ? (Vec *)&v_2 : NULL), (a_3 ? (Vec *)&v_3 : NULL));
    PpcRunToPpcSync();
    if (a_0) PpcWriteMtx(a_0, m_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteVec(a_3, &v_3);
    return 0u;
}

uint32_t PpcThunk_BoardModelAlphaSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelAlphaSet((s16)a3, (u8)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelAmbSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelAmbSet((s16)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelAttrReset(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelAttrReset((s16)a3, (u32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelAttrSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelAttrSet((s16)a3, (u32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelCreate(RARGS)
{
    uint32_t a_1 = a4; uint32_t in_1[32]; uint32_t in_orig_1[32]; if (a_1) { for (int k_=0; k_<32; k_++) in_1[k_] = in_orig_1[k_] = PpcLwz(a_1 + (uint32_t)k_*4u); }
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)BoardModelCreate((s32)a3, (a_1 ? (s32 *)in_1 : NULL), (s32)a5);
    PpcRunToPpcSync();
    if (a_1) { for (int k_=0; k_<32; k_++) if (in_1[k_] != in_orig_1[k_]) PpcStw(a_1 + (uint32_t)k_*4u, in_1[k_]); }
    return res_;
}

uint32_t PpcThunk_BoardModelExistDupe(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelExistDupe((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelHookObjReset(RARGS)
{
    uint32_t a_1 = a4;
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelHookObjReset((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL));
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelHookSet(RARGS)
{
    uint32_t a_1 = a4;
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelHookSet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (s16)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelIDGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)BoardModelIDGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelKill(RARGS)
{
    PpcRunFromPpcSync();
    BoardModelKill((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardModelLayerSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelLayerSet((s16)a3, (u8)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionCreate(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionCreate((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionEndCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionEndCheck((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionKill(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionKill((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionMaxTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardModelMotionMaxTimeGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardModelMotionShiftSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionShiftSet((s16)a3, (s32)a4, (float)b1, (float)b2, (u32)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionSpeedSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionSpeedSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionStart(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionStart((s16)a3, (s32)a4, (u32)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardModelMotionTimeGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardModelMotionTimeSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionTimeSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMotionUpdateSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMotionUpdateSet((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelMtxSet(RARGS)
{
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelMtxSet((s16)a3, (a_1 ? &m_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteMtx(a_1, m_1);
    return res_;
}

uint32_t PpcThunk_BoardModelPosGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelPosGet((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelPosSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelPosSet((s16)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelPosSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelPosSetV((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelRotGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelRotGet((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelRotSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelRotSet((s16)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelRotSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelRotSetV((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelRotYGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardModelRotYGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardModelRotYSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelRotYSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelScaleGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelScaleGet((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelScaleSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelScaleSet((s16)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelScaleSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelScaleSetV((s16)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardModelVisibilityGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelVisibilityGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardModelVisibilitySet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardModelVisibilitySet((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardMusMpsStart(RARGS)
{
    PpcRunFromPpcSync();
    BoardMusMpsStart((s32)a3, (s32)a4, (s32)a5, (s8)a6, (u16)a7);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMusStart(RARGS)
{
    PpcRunFromPpcSync();
    BoardMusStart((s32)a3, (s32)a4, (s8)a5, (u16)a6);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMusStartBoard(RARGS)
{
    PpcRunFromPpcSync();
    BoardMusStartBoard();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardMusStartFallback(RARGS)
{
    PpcRunFromPpcSync();
    BoardMusStartFallback((s32)a3, (s32)a4, (s32)a5, (s8)a6, (u16)a7);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardObjectSetup(RARGS) {
    PpcResetOverlayPools();
    PpcRunToPpcSync();
    BoardObjectSetup(PpcAllocVoidTrampoline(a3), PpcAllocVoidTrampoline(a4));
    PpcRunFromPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPartyConfigSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPartyConfigSet((s32)a3, (s32)a4, (s32)a5, (s32)a6, (s32)a7, (s32)a8, (s32)a9, (s32)a10);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerCoinsAdd(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerCoinsAdd((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerCoinsGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerCoinsGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerCornerPosSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerCornerPosSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerExistCheck(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerExistCheck((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerGetCharName(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = BoardPlayerGetCharName((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_BoardPlayerIdleSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerIdleSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerItemAdd(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerItemAdd((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerItemCount(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerItemCount((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerItemFind(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerItemFind((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerItemRemove(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerItemRemove((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerJunctionPick(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerJunctionPick((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerMotBlendCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerMotBlendCheck((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerMotBlendSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotBlendSet((s32)a3, (s16)a4, (s16)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionCreate(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerMotionCreate((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerMotionEndCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerMotionEndCheck((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerMotionEndWait(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotionEndWait((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionKill(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerMotionKill((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerMotionShiftSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotionShiftSet((s32)a3, (s32)a4, (float)b1, (float)b2, (u32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionSpeedSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotionSpeedSet((s32)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionStart(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotionStart((s32)a3, (s32)a4, (s32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardPlayerMotionTimeGet((s32)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMotionTimeSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMotionTimeSet((s32)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMoveAwayStartCurr(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMoveAwayStartCurr((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMoveBetween(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerMoveBetween((s32)a3, (s32)a4, (s32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerMtxSet(RARGS)
{
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PpcRunFromPpcSync();
    BoardPlayerMtxSet((s32)a3, (a_1 ? &m_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteMtx(a_1, m_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPosGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerPosGet((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPosLerpStart(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    BoardPlayerPosLerpStart((s32)a3, (a_1 ? (Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL), (s16)a6);
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPosSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerPosSet((s32)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPosSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerPosSetV((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPostTurnHookSet(RARGS) {
    static s32 (* const tbl[4])() = { Bridge_PostTurn0, Bridge_PostTurn1, Bridge_PostTurn2, Bridge_PostTurn3 };
    int p = (int)a3 & 3;
    s_postTurnH[p] = a4;
    BoardPlayerPostTurnHookSet((s32)a3, a4 ? tbl[p] : NULL);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerPreTurnHookSet(RARGS) {
    static s32 (* const tbl[4])() = { Bridge_PreTurn0, Bridge_PreTurn1, Bridge_PreTurn2, Bridge_PreTurn3 };
    int p = (int)a3 & 3;
    s_preTurnH[p] = a4;
    BoardPlayerPreTurnHookSet((s32)a3, a4 ? tbl[p] : NULL);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerRankCalc(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerRankCalc((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerRotGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerRotGet((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerRotSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerRotSet((s32)a3, (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerRotSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerRotSetV((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerRotYGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardPlayerRotYGet((s32)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardPlayerRotYSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerRotYSet((s32)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardPlayerScaleGet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerScaleGet((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerScaleSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardPlayerScaleSetV((s32)a3, (a_1 ? (Vec*)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardPlayerSizeGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardPlayerSizeGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardPlayerStarsAdd(RARGS)
{
    PpcRunFromPpcSync();
    BoardPlayerStarsAdd((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardRand(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(u32)BoardRand();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardRandFloat(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)BoardRandFloat();
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardRandMod(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(u32)BoardRandMod((u32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardRollDispSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardRollDispSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardRollUpdateSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardRollUpdateSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSaveInit(RARGS)
{
    PpcRunFromPpcSync();
    BoardSaveInit((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardShopHostSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardShopHostSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardShopMp3Buy(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)BoardShopMp3Buy((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSoloDuelCfgRestore(RARGS)
{
    PpcRunFromPpcSync();
    BoardSoloDuelCfgRestore();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceAttrReset(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceAttrReset((s32)a3, (u32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceAttrSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceAttrSet((s32)a3, (u32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceCountGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceCountGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceDestroy(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceDestroy();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceFlagGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(u32)BoardSpaceFlagGet((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceFlagPosGet(RARGS)
{
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceFlagPosGet((s32)a3, (u32)a4, (a_2 ? (Vec *)&v_2 : NULL));
    PpcRunToPpcSync();
    if (a_2) PpcWriteVec(a_2, &v_2);
    return res_;
}

uint32_t PpcThunk_BoardSpaceFlagSearch(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceFlagSearch((s32)a3, (u32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceGet(RARGS) {
    PpcSyncAllSpacesFromPpc();
    return PpcSpaceFromNative(BoardSpaceGet((s32)a3, (s32)a4));
}

uint32_t PpcThunk_BoardSpaceInit(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceInit((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceLandEventFuncSet(RARGS)     { s_landEvtH = a3; BoardSpaceLandEventFuncSet(a3 ? Bridge_LandEvt : NULL); return 0u; }

uint32_t PpcThunk_BoardSpaceLandExec(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceLandExec((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceLinkFlagSearch(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceLinkFlagSearch((s32)a3, (s32)a4, (u32)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceLinkTargetListGet(RARGS)
{
    uint32_t a_2 = a5; s16 sh_2[32]; s16 sh_orig_2[32]; if (a_2) { for (int k_=0; k_<32; k_++) sh_2[k_] = sh_orig_2[k_] = (s16)PpcLha(a_2 + (uint32_t)k_*2u); }
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceLinkTargetListGet((s32)a3, (s32)a4, (a_2 ? (s16 *)sh_2 : NULL));
    PpcRunToPpcSync();
    if (a_2) { for (int k_=0; k_<32; k_++) if (sh_2[k_] != sh_orig_2[k_]) PpcSth(a_2 + (uint32_t)k_*2u, (uint16_t)sh_2[k_]); }
    return res_;
}

uint32_t PpcThunk_BoardSpacePosGet(RARGS)
{
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpacePosGet((s32)a3, (s32)a4, (a_2 ? (Vec *)&v_2 : NULL));
    PpcRunToPpcSync();
    if (a_2) PpcWriteVec(a_2, &v_2);
    return res_;
}

uint32_t PpcThunk_BoardSpaceRead(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceRead((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceRotGet(RARGS)
{
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceRotGet((s32)a3, (s32)a4, (a_2 ? (Vec *)&v_2 : NULL));
    PpcRunToPpcSync();
    if (a_2) PpcWriteVec(a_2, &v_2);
    return res_;
}

uint32_t PpcThunk_BoardSpaceStarCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceStarCheck((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceStarGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceStarGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceStarGetCurr(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceStarGetCurr();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceStarSetIndex(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceStarSetIndex((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceStarSlotNumSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceStarSlotNumSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceTypeGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardSpaceTypeGet((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardSpaceTypeSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardSpaceTypeSet((s32)a3, (s32)a4, (s32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardSpaceWalkEventFuncSet(RARGS)     { s_walkEvtH = a3; BoardSpaceWalkEventFuncSet(a3 ? Bridge_WalkEvt : NULL); return 0u; }

uint32_t PpcThunk_BoardSpaceWalkMiniEventFuncSet(RARGS) { s_walkMiniEvtH = a3; BoardSpaceWalkMiniEventFuncSet(a3 ? Bridge_WalkMiniEvt : NULL); return 0u; }

uint32_t PpcThunk_BoardStarExec(RARGS)
{
    PpcRunFromPpcSync();
    BoardStarExec((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStarGive(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    BoardStarGive((s32)a3, (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_BoardStarHostMdlGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)BoardStarHostMdlGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardStarHostSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardStarHostSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStarShowNext(RARGS)
{
    PpcRunFromPpcSync();
    BoardStarShowNext((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStatusItemSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardStatusItemSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStatusShowSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardStatusShowSet((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStatusShowSetAll(RARGS)
{
    PpcRunFromPpcSync();
    BoardStatusShowSetAll((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStatusShowSetForce(RARGS)
{
    PpcRunFromPpcSync();
    BoardStatusShowSetForce((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardStatusStopCheck(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)BoardStatusStopCheck((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardStoryConfigSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardStoryConfigSet((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardVecDistXZCalc(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    double res_ = (double)BoardVecDistXZCalc((a_0 ? (Vec *)&v_0 : NULL), (a_1 ? (Vec *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_BoardVecMaxDistXZCheck(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardVecMaxDistXZCheck((a_0 ? (Vec *)&v_0 : NULL), (a_1 ? (Vec *)&v_1 : NULL), (float)b1);
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardVecMinDistCheck(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardVecMinDistCheck((a_0 ? (Vec *)&v_0 : NULL), (a_1 ? (Vec *)&v_1 : NULL), (float)b1);
    PpcRunToPpcSync();
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return res_;
}

uint32_t PpcThunk_BoardViewMapExec(RARGS)
{
    PpcRunFromPpcSync();
    BoardViewMapExec((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinAttrSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinAttrSet((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinChoiceDisable(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinChoiceDisable((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinChoiceGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardWinChoiceGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardWinCreate(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinCreate((s32)a3, (uintptr_t)a4, (s32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinCreateChoice(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinCreateChoice((s32)a3, (uintptr_t)a4, (s32)a5, (s32)a6);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinInsertMesSet(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinInsertMesSet((uintptr_t)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinKill(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinKill();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BoardWinPortraitGetStar(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BoardWinPortraitGetStar();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BoardWinWait(RARGS)
{
    PpcRunFromPpcSync();
    BoardWinWait();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BowserModeBattleReturn(RARGS)
{
    PpcRunFromPpcSync();
    BowserModeBattleReturn();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BowserModeIsActive(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BowserModeIsActive();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BowserModeMGLossGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)BowserModeMGLossGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_BowserModeMGLossTake(RARGS)
{
    PpcRunFromPpcSync();
    BowserModeMGLossTake();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BowserModeMenuIcon(RARGS)
{
    PpcRunFromPpcSync();
    BowserModeMenuIcon();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_BowserModePadUpdate(RARGS)
{
    PpcRunFromPpcSync();
    BowserModePadUpdate();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_C_MTXLightPerspective(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    C_MTXLightPerspective(m_0, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_C_MTXLookAt(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    C_MTXLookAt(m_0, (a_1 ? (const Point3d*)&v_1 : NULL), (a_2 ? (const Vec*)&v_2 : NULL), (a_3 ? (const Point3d*)&v_3 : NULL));
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_C_MTXOrtho(RARGS)
{
    uint32_t a_0 = a3; Mtx44 m44_0; if (a_0) PpcReadMtx44(a_0, m44_0); else memset(m44_0, 0, sizeof(m44_0));
    C_MTXOrtho(m44_0, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    if (a_0) PpcWriteMtx44(a_0, m44_0);
    return 0u;
}

uint32_t PpcThunk_C_MTXPerspective(RARGS)
{
    uint32_t a_0 = a3; Mtx44 m44_0; if (a_0) PpcReadMtx44(a_0, m44_0); else memset(m44_0, 0, sizeof(m44_0));
    C_MTXPerspective(m44_0, (float)b1, (float)b2, (float)b3, (float)b4);
    if (a_0) PpcWriteMtx44(a_0, m44_0);
    return 0u;
}

uint32_t PpcThunk_C_QUATMtx(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    C_QUATMtx((a_0 ? &q_0 : NULL), m_1);
    if (a_0) PpcWriteQuat(a_0, &q_0);
    return 0u;
}

uint32_t PpcThunk_C_QUATRotAxisRad(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    C_QUATRotAxisRad((a_0 ? &q_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL), (float)b1);
    if (a_0) PpcWriteQuat(a_0, &q_0);
    return 0u;
}

uint32_t PpcThunk_C_QUATSlerp(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Quaternion q_1; if (a_1) PpcReadQuat(a_1, &q_1); else memset(&q_1, 0, sizeof(q_1));
    uint32_t a_2 = a5; Quaternion q_2; if (a_2) PpcReadQuat(a_2, &q_2); else memset(&q_2, 0, sizeof(q_2));
    C_QUATSlerp((a_0 ? &q_0 : NULL), (a_1 ? &q_1 : NULL), (a_2 ? &q_2 : NULL), (float)b1);
    if (a_2) PpcWriteQuat(a_2, &q_2);
    return 0u;
}

uint32_t PpcThunk_C_VECReflect(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    C_VECReflect((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_CharDataClose(RARGS)
{
    PpcRunFromPpcSync();
    CharDataClose((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharEffectCoinGlowCreate(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    CharEffectCoinGlowCreate((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_CharEffectHitCreate(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    CharEffectHitCreate((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_CharEffectLayerSet(RARGS)
{
    PpcRunFromPpcSync();
    CharEffectLayerSet((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharEffectShoeHitCreate(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PpcRunFromPpcSync();
    CharEffectShoeHitCreate((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_CharEffectSmokeCreate(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PpcRunFromPpcSync();
    CharEffectSmokeCreate((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_CharFXPlay(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)CharFXPlay((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestAvailable(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)CharGuestAvailable((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestCfgAssign(RARGS)
{
    PpcRunFromPpcSync();
    CharGuestCfgAssign();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharGuestGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)CharGuestGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestIsLancelot(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)CharGuestIsLancelot((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestIsPangoro(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)CharGuestIsPangoro((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestIsShadow(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)CharGuestIsShadow((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharGuestReset(RARGS)
{
    PpcRunFromPpcSync();
    CharGuestReset();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharModelCreate(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(HU3DMODELID)CharModelCreate((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharModelDataClose(RARGS)
{
    PpcRunFromPpcSync();
    CharModelDataClose((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharModelFxFlagSet(RARGS)
{
    PpcRunFromPpcSync();
    CharModelFxFlagSet((s16)a3, (BOOL)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharModelKill(RARGS)
{
    PpcRunFromPpcSync();
    CharModelKill((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionCreate(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(HU3DMOTID)CharMotionCreate((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharMotionDataClose(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionDataClose((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionInit(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionInit((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionKill(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionKill((s16)a3, (u32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionMaxTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)CharMotionMaxTimeGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_CharMotionSet(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionSet((s16)a3, (HU3DMOTID)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionShiftIDGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)CharMotionShiftIDGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharMotionShiftSet(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionShiftSet((s16)a3, (HU3DMOTID)a4, (float)b1, (float)b2, (u32)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionShiftTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)CharMotionShiftTimeGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_CharMotionSpeedSet(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionSpeedSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionTimeGet(RARGS)
{
    PpcRunFromPpcSync();
    double res_ = (double)CharMotionTimeGet((s16)a3);
    PpcRunToPpcSync();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_CharMotionTimeSet(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionTimeSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharMotionVoiceOnSet(RARGS)
{
    PpcRunFromPpcSync();
    CharMotionVoiceOnSet((s16)a3, (s16)a4, (BOOL)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_CharNpcDustSet(RARGS)
{
    PpcRunFromPpcSync();
    HUPROCESS *res_ = CharNpcDustSet((HU3DMODELID)a3, (HU3DMOTID)a4, (s16)a5, (s16)a6);
    PpcRunToPpcSync();
    return PpcProcFromNative(res_);
}

uint32_t PpcThunk_CharNpcDustVoiceOffSet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)CharNpcDustVoiceOffSet((HU3DMODELID)a3, (HU3DMOTID)a4, (s16)a5);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharSkinGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)CharSkinGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharSkinN64Available(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)CharSkinN64Available((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharSkinPickGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)CharSkinPickGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_CharSkinPickSet(RARGS)
{
    PpcRunFromPpcSync();
    CharSkinPickSet((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_DCFlushRange(RARGS)         { return 0u; }

uint32_t PpcThunk_DCFlushRangeNoSync(RARGS)   { return 0u; }

uint32_t PpcThunk_DCInvalidateRange(RARGS)    { return 0u; }

uint32_t PpcThunk_DCStoreRange(RARGS)         { return 0u; }

uint32_t PpcThunk_DCStoreRangeNoSync(RARGS)   { return 0u; }

uint32_t PpcThunk_DVDConvertPathToEntrynum(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(s32)DVDConvertPathToEntrynum((a_0 ? (const char*)PpcAddrToHost(a_0) : NULL));
    return res_;
}

uint32_t PpcThunk_GWBoardMaxCoinsGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)GWBoardMaxCoinsGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_GWBoardMaxCoinsSet(RARGS)
{
    GWBoardMaxCoinsSet((s32)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_GWBoardMaxStarsGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)GWBoardMaxStarsGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_GWBoardMaxStarsSet(RARGS)
{
    GWBoardMaxStarsSet((s32)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_GWBoardPlayCountAdd(RARGS)
{
    GWBoardPlayCountAdd((s32)a3, (u8)a4);
    return 0u;
}

uint32_t PpcThunk_GWBoardWinCountInc(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)GWBoardWinCountInc((s32)a3, (s32)a4);
    return res_;
}

uint32_t PpcThunk_GWCoinsAdd(RARGS)
{
    GWCoinsAdd((s32)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_GWMessDelayGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)GWMessDelayGet();
    return res_;
}

uint32_t PpcThunk_GWStarsGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)GWStarsGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_GWTotalStarsAdd(RARGS)
{
    GWTotalStarsAdd((s16)a3);
    return 0u;
}

uint32_t PpcThunk_GXBegin(RARGS)
{
    GXBegin((GXPrimitive)a3, (GXVtxFmt)a4, (u16)a5);
    return 0u;
}

uint32_t PpcThunk_GXBeginDisplayList(RARGS)
{
    uint32_t a_0 = a3;
    GXBeginDisplayList((a_0 ? (void*)PpcAddrToHost(a_0) : NULL), (u32)a4);
    return 0u;
}

uint32_t PpcThunk_GXCallDisplayList(RARGS)
{
    uint32_t a_0 = a3;
    GXCallDisplayList((a_0 ? (const void*)PpcAddrToHost(a_0) : NULL), (u32)a4);
    return 0u;
}

uint32_t PpcThunk_GXClearVtxDesc(RARGS)
{
    GXClearVtxDesc();
    return 0u;
}

uint32_t PpcThunk_GXCopyTex(RARGS)
{
    uint32_t a_0 = a3;
    GXCopyTex((a_0 ? (void*)PpcAddrToHost(a_0) : NULL), (GXBool)a4);
    return 0u;
}

uint32_t PpcThunk_GXDrawDone(RARGS)
{
    GXDrawDone();
    return 0u;
}

uint32_t PpcThunk_GXEnableTexOffsets(RARGS)
{
    GXEnableTexOffsets((GXTexCoordID)a3, (GXBool)a4, (GXBool)a5);
    return 0u;
}

uint32_t PpcThunk_GXEndDisplayList(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GXEndDisplayList();
    return res_;
}

uint32_t PpcThunk_GXGetProjectionv(RARGS)
{
    uint32_t a_0 = a3; float fl_0[16]; if (a_0) { for (int k_=0; k_<16; k_++) fl_0[k_] = (float)PpcLfs(a_0 + (uint32_t)k_*4u); }
    float fl_orig_0[16]; if (a_0) memcpy(fl_orig_0, fl_0, sizeof(fl_0));
    GXGetProjectionv((a_0 ? fl_0 : NULL));
    if (a_0) { for (int k_=0; k_<16; k_++) if (fl_0[k_] != fl_orig_0[k_]) PpcStfs(a_0 + (uint32_t)k_*4u, fl_0[k_]); }
    return 0u;
}

uint32_t PpcThunk_GXGetTexBufferSize(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)GXGetTexBufferSize((u16)a3, (u16)a4, (u32)a5, (GXBool)a6, (u8)a7);
    return res_;
}

uint32_t PpcThunk_GXGetTexObjFmt(RARGS)    { return a3 ? PpcLwz(a3 + 8u) : 0u; }

uint32_t PpcThunk_GXInitTexObj(RARGS) {
    GXTexObj *obj = PpcGetTexObj(a3, 1);
    void *img = a4 ? PpcAddrToHost(a4) : NULL;
    if (obj) {
        GXInitTexObj(obj, img, (u16)a5, (u16)a6, (GXTexFmt)a7, (GXTexWrapMode)a8, (GXTexWrapMode)a9, (GXBool)a10);
        PpcStw(a3 + 0u, a4); PpcSth(a3 + 4u, (uint16_t)a5); PpcSth(a3 + 6u, (uint16_t)a6); PpcStw(a3 + 8u, a7);
    }
    return 0u;
}

uint32_t PpcThunk_GXInitTexObjCI(RARGS) {
    return Mp7StkGXInitTexObjCI(a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8, g_ppcCallSp + 8u);
}

uint32_t PpcThunk_GXInitTexObjLOD(RARGS) {
    GXTexObj *obj = PpcGetTexObj(a3, 1);
    if (obj) GXInitTexObjLOD(obj, (GXTexFilter)a4, (GXTexFilter)a5, (float)b1, (float)b2, (float)b3, (GXBool)a6, (GXBool)a7, (GXAnisotropy)a8);
    return 0u;
}

uint32_t PpcThunk_GXInitTlutObj(RARGS) {
    GXTlutObj *tlut = PpcGetTlutObj(a3, 1);
    if (tlut) GXInitTlutObj(tlut, a4 ? PpcAddrToHost(a4) : NULL, (GXTlutFmt)a5, (u16)a6);
    return 0u;
}

uint32_t PpcThunk_GXInvalidateTexAll(RARGS)
{
    GXInvalidateTexAll();
    return 0u;
}

uint32_t PpcThunk_GXInvalidateVtxCache(RARGS)
{
    GXInvalidateVtxCache();
    return 0u;
}

uint32_t PpcThunk_GXLoadNrmMtxImm(RARGS)
{
    uint32_t a_0 = a3;
    GXLoadNrmMtxImm((a_0 ? (const void*)PpcAddrToHost(a_0) : NULL), (u32)a4);
    return 0u;
}

uint32_t PpcThunk_GXLoadPosMtxImm(RARGS)
{
    uint32_t a_0 = a3;
    GXLoadPosMtxImm((a_0 ? (const void*)PpcAddrToHost(a_0) : NULL), (u32)a4);
    return 0u;
}

uint32_t PpcThunk_GXLoadTexMtxImm(RARGS)
{
    uint32_t a_0 = a3;
    GXLoadTexMtxImm((a_0 ? (const void*)PpcAddrToHost(a_0) : NULL), (u32)a4, (GXTexMtxType)a5);
    return 0u;
}

uint32_t PpcThunk_GXLoadTexObj(RARGS) {
    GXTexObj *obj = PpcGetTexObj(a3, 0);
    if (obj) GXLoadTexObj(obj, (GXTexMapID)a4);
    return 0u;
}

uint32_t PpcThunk_GXLoadTlut(RARGS) {
    GXTlutObj *tlut = PpcGetTlutObj(a3, 0);
    if (tlut) GXLoadTlut(tlut, a4);
    return 0u;
}

uint32_t PpcThunk_GXPixModeSync(RARGS)
{
    GXPixModeSync();
    return 0u;
}

uint32_t PpcThunk_GXResetWriteGatherPipe(RARGS) { return 0u; }

uint32_t PpcThunk_GXSetAlphaCompare(RARGS)
{
    GXSetAlphaCompare((GXCompare)a3, (u8)a4, (GXAlphaOp)a5, (GXCompare)a6, (u8)a7);
    return 0u;
}

uint32_t PpcThunk_GXSetAlphaUpdate(RARGS)
{
    GXSetAlphaUpdate((GXBool)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetArray(RARGS) {
    /* Recompiled PPC buffers hold big-endian vertex attributes, so le = false! */
    GXSetArray((GXAttr)a3, a4 ? PpcAddrToHost(a4) : NULL, 0x10000u, (u8)a5, false);
    return 0u;
}

uint32_t PpcThunk_GXSetBlendMode(RARGS)
{
    GXSetBlendMode((GXBlendMode)a3, (GXBlendFactor)a4, (GXBlendFactor)a5, (GXLogicOp)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetChanAmbColor(RARGS) { GXSetChanAmbColor((GXChannelID)a3, PpcReadColor(a4)); return 0u; }

uint32_t PpcThunk_GXSetChanCtrl(RARGS)
{
    GXSetChanCtrl((GXChannelID)a3, (GXBool)a4, (GXColorSrc)a5, (GXColorSrc)a6, (u32)a7, (GXDiffuseFn)a8, (GXAttnFn)a9);
    return 0u;
}

uint32_t PpcThunk_GXSetChanMatColor(RARGS) { GXSetChanMatColor((GXChannelID)a3, PpcReadColor(a4)); return 0u; }

uint32_t PpcThunk_GXSetColorUpdate(RARGS)
{
    GXSetColorUpdate((GXBool)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetCopyClear(RARGS)    { GXSetCopyClear(PpcReadColor(a3), a4); return 0u; }

uint32_t PpcThunk_GXSetCopyFilter(RARGS) {
    u8 sp[12][2], vf[7];
    if (a5) memcpy(sp, PpcMemPtr(a5, 24u), 24u); else memset(sp, 0, 24u);
    if (a7) memcpy(vf, PpcMemPtr(a7, 7u), 7u);   else memset(vf, 0, 7u);
    GXSetCopyFilter((GXBool)a3, a5 ? sp : NULL, (GXBool)a6, a7 ? vf : NULL);
    return 0u;
}

uint32_t PpcThunk_GXSetCullMode(RARGS)
{
    GXSetCullMode((GXCullMode)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetDstAlpha(RARGS)
{
    GXSetDstAlpha((GXBool)a3, (u8)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetFog(RARGS) {
    GXSetFog((GXFogType)a3, (float)b1, (float)b2, (float)b3, (float)b4, PpcReadColor(a4));
    return 0u;
}

uint32_t PpcThunk_GXSetIndTexCoordScale(RARGS)
{
    GXSetIndTexCoordScale((GXIndTexStageID)a3, (GXIndTexScale)a4, (GXIndTexScale)a5);
    return 0u;
}

uint32_t PpcThunk_GXSetIndTexMtx(RARGS) {
    float m[2][3];
    int r, c;
    for (r = 0; r < 2; r++) for (c = 0; c < 3; c++) m[r][c] = a4 ? (float)PpcLfs(a4 + (uint32_t)(r * 3 + c) * 4u) : 0.0f;
    GXSetIndTexMtx((GXIndTexMtxID)a3, m, (s8)a5);
    return 0u;
}

uint32_t PpcThunk_GXSetIndTexOrder(RARGS)
{
    GXSetIndTexOrder((GXIndTexStageID)a3, (GXTexCoordID)a4, (GXTexMapID)a5);
    return 0u;
}

uint32_t PpcThunk_GXSetLineWidth(RARGS)
{
    GXSetLineWidth((u8)a3, (GXTexOffset)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetNumChans(RARGS)
{
    GXSetNumChans((u8)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetNumIndStages(RARGS)
{
    GXSetNumIndStages((u8)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetNumTevStages(RARGS)
{
    GXSetNumTevStages((u8)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetNumTexGens(RARGS)
{
    GXSetNumTexGens((u8)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetPixelFmt(RARGS)
{
    GXSetPixelFmt((GXPixelFmt)a3, (GXZFmt16)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetProjection(RARGS)
{
    uint32_t a_0 = a3;
    GXSetProjection((a_0 ? (const void*)PpcAddrToHost(a_0) : NULL), (GXProjectionType)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetScissor(RARGS)
{
    GXSetScissor((u32)a3, (u32)a4, (u32)a5, (u32)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetTevAlphaIn(RARGS)
{
    GXSetTevAlphaIn((GXTevStageID)a3, (GXTevAlphaArg)a4, (GXTevAlphaArg)a5, (GXTevAlphaArg)a6, (GXTevAlphaArg)a7);
    return 0u;
}

uint32_t PpcThunk_GXSetTevAlphaOp(RARGS)
{
    GXSetTevAlphaOp((GXTevStageID)a3, (GXTevOp)a4, (GXTevBias)a5, (GXTevScale)a6, (GXBool)a7, (GXTevRegID)a8);
    return 0u;
}

uint32_t PpcThunk_GXSetTevColor(RARGS) {
    GXSetTevColor((GXTevRegID)a3, PpcReadColor(a4));
    return 0u;
}

uint32_t PpcThunk_GXSetTevColorIn(RARGS)
{
    GXSetTevColorIn((GXTevStageID)a3, (GXTevColorArg)a4, (GXTevColorArg)a5, (GXTevColorArg)a6, (GXTevColorArg)a7);
    return 0u;
}

uint32_t PpcThunk_GXSetTevColorOp(RARGS)
{
    GXSetTevColorOp((GXTevStageID)a3, (GXTevOp)a4, (GXTevBias)a5, (GXTevScale)a6, (GXBool)a7, (GXTevRegID)a8);
    return 0u;
}

uint32_t PpcThunk_GXSetTevDirect(RARGS)
{
    GXSetTevDirect((GXTevStageID)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetTevIndTile(RARGS)
{
    GXSetTevIndTile((GXTevStageID)a3, (GXIndTexStageID)a4, (u16)a5, (u16)a6, (u16)a7, (u16)a8, (GXIndTexFormat)a9, (GXIndTexMtxID)a10, (GXIndTexBiasSel)PpcLwz(g_ppcCallSp + 8u), (GXIndTexAlphaSel)PpcLwz(g_ppcCallSp + 12u));
    return 0u;
}

uint32_t PpcThunk_GXSetTevIndWarp(RARGS)
{
    GXSetTevIndWarp((GXTevStageID)a3, (GXIndTexStageID)a4, (GXBool)a5, (GXBool)a6, (GXIndTexMtxID)a7);
    return 0u;
}

uint32_t PpcThunk_GXSetTevKAlphaSel(RARGS)
{
    GXSetTevKAlphaSel((GXTevStageID)a3, (GXTevKAlphaSel)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetTevKColor(RARGS) {
    GXSetTevKColor((GXTevKColorID)a3, PpcReadColor(a4));
    return 0u;
}

uint32_t PpcThunk_GXSetTevKColorSel(RARGS)
{
    GXSetTevKColorSel((GXTevStageID)a3, (GXTevKColorSel)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetTevOp(RARGS)
{
    GXSetTevOp((GXTevStageID)a3, (GXTevMode)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetTevOrder(RARGS)
{
    GXSetTevOrder((GXTevStageID)a3, (GXTexCoordID)a4, (GXTexMapID)a5, (GXChannelID)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetTexCoordGen2(RARGS)
{
    GXSetTexCoordGen2((GXTexCoordID)a3, (GXTexGenType)a4, (GXTexGenSrc)a5, (u32)a6, (GXBool)a7, (u32)a8);
    return 0u;
}

uint32_t PpcThunk_GXSetTexCoordScaleManually(RARGS)
{
    GXSetTexCoordScaleManually((GXTexCoordID)a3, (GXBool)a4, (u16)a5, (u16)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetTexCopyDst(RARGS)
{
    GXSetTexCopyDst((u16)a3, (u16)a4, (GXTexFmt)a5, (GXBool)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetTexCopySrc(RARGS)
{
    GXSetTexCopySrc((u16)a3, (u16)a4, (u16)a5, (u16)a6);
    return 0u;
}

uint32_t PpcThunk_GXSetViewport(RARGS)
{
    GXSetViewport((float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_GXSetVtxAttrFmt(RARGS)
{
    GXSetVtxAttrFmt((GXVtxFmt)a3, (GXAttr)a4, (GXCompCnt)a5, (GXCompType)a6, (u8)a7);
    return 0u;
}

uint32_t PpcThunk_GXSetVtxDesc(RARGS)
{
    GXSetVtxDesc((GXAttr)a3, (GXAttrType)a4);
    return 0u;
}

uint32_t PpcThunk_GXSetZCompLoc(RARGS)
{
    GXSetZCompLoc((GXBool)a3);
    return 0u;
}

uint32_t PpcThunk_GXSetZMode(RARGS)
{
    GXSetZMode((GXBool)a3, (GXCompare)a4, (GXBool)a5);
    return 0u;
}

uint32_t PpcThunk_GXSetZTexture(RARGS)
{
    GXSetZTexture((GXZTexOp)a3, (GXTexFmt)a4, (u32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3D2Dto3D(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3D2Dto3D((a_0 ? (Vec *)&v_0 : NULL), (s16)a4, (a_2 ? (Vec *)&v_2 : NULL));
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3D3Dto2D(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3D3Dto2D((a_0 ? (Vec *)&v_0 : NULL), (s16)a4, (a_2 ? (Vec *)&v_2 : NULL));
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DAllKill(RARGS)
{
    Hu3DAllKill();
    return 0u;
}

uint32_t PpcThunk_Hu3DAnimAttrSet(RARGS)
{
    Hu3DAnimAttrSet((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DAnimBankSet(RARGS)
{
    Hu3DAnimBankSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DAnimCreate(RARGS)  { return (uint32_t)(int32_t)Hu3DAnimCreate(a3 ? PpcAddrToHost(a3) : NULL, (s16)a4, a5 ? (char *)PpcAddrToHost(a5) : NULL); }

uint32_t PpcThunk_Hu3DAnimKill(RARGS)
{
    Hu3DAnimKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DAnimSpeedSet(RARGS)
{
    Hu3DAnimSpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DAnmNoSet(RARGS)
{
    Hu3DAnmNoSet((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DBGColorSet(RARGS)
{
    Hu3DBGColorSet((u8)a3, (u8)a4, (u8)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraCreate(RARGS)
{
    Hu3DCameraCreate((s32)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraKill(RARGS)
{
    Hu3DCameraKill((s32)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraLayerHookReset(RARGS)
{
    Hu3DCameraLayerHookReset((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraLayerHookSet(RARGS) { Hu3DCameraLayerHookSet((s16)a3, (s16)a4, PpcAllocLayerHook(a5)); return 0u; }

uint32_t PpcThunk_Hu3DCameraMotionExec(RARGS)
{
    Hu3DCameraMotionExec((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraMotionOff(RARGS)
{
    Hu3DCameraMotionOff((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraMotionOn(RARGS)
{
    Hu3DCameraMotionOn((s16)a3, (s8)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraMotionStart(RARGS)
{
    Hu3DCameraMotionStart((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraPerspectiveSet(RARGS)
{
    Hu3DCameraPerspectiveSet((s32)a3, (float)b1, (float)b2, (float)b3, (float)b4);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraPosSet(RARGS) {
    return Mp7StkHu3DCameraPosSet(a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8, g_ppcCallSp + 8u);
}

uint32_t PpcThunk_Hu3DCameraPosSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    Hu3DCameraPosSetV((s32)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL), (a_3 ? (HuVecF *)&v_3 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteVec(a_3, &v_3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraReflectCreate(RARGS)
{
    Hu3DCameraReflectCreate((s16)a3, (float)b1, (float)b2, (float)b3, (float)b4);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraReflectKill(RARGS)
{
    Hu3DCameraReflectKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraScissorSet(RARGS)
{
    Hu3DCameraScissorSet((s32)a3, (u32)a4, (u32)a5, (u32)a6, (u32)a7);
    return 0u;
}

uint32_t PpcThunk_Hu3DCameraViewportSet(RARGS)
{
    Hu3DCameraViewportSet((s32)a3, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_Hu3DFogClear(RARGS)
{
    Hu3DFogClear();
    return 0u;
}

uint32_t PpcThunk_Hu3DFogSet(RARGS)
{
    Hu3DFogSet((float)b1, (float)b2, (u8)a3, (u8)a4, (u8)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightColorSet(RARGS)
{
    Hu3DGLightColorSet((s16)a3, (u8)a4, (u8)a5, (u8)a6, (u8)a7);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DGLightCreate((float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6, (u8)a3, (u8)a4, (u8)a5);
    return res_;
}

uint32_t PpcThunk_Hu3DGLightCreateV(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; GXColor col_2 = PpcReadColor(a_2);
    uint32_t res_ = (uint32_t)(s16)Hu3DGLightCreateV((a_0 ? (HuVecF *)&v_0 : NULL), (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? &col_2 : NULL));
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteColor(a_2, col_2);
    return res_;
}

uint32_t PpcThunk_Hu3DGLightInfinitytSet(RARGS)
{
    Hu3DGLightInfinitytSet((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightKill(RARGS)
{
    Hu3DGLightKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightPointSet(RARGS)
{
    Hu3DGLightPointSet((s16)a3, (float)b1, (float)b2, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightPosAimSet(RARGS)
{
    Hu3DGLightPosAimSet((s16)a3, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightPosAimSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3DGLightPosAimSetV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightPosSet(RARGS)
{
    Hu3DGLightPosSet((s16)a3, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightPosSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3DGLightPosSetV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightSpotSet(RARGS)
{
    Hu3DGLightSpotSet((s16)a3, (float)b1, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DGLightStaticSet(RARGS)
{
    Hu3DGLightStaticSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DHookFuncCreate(RARGS)     { s16 id = Hu3DHookFuncCreate(PpcAllocModelHook(a3)); PpcSyncHu3DModelSlotToPpc(id); return (uint32_t)(int32_t)id; }

uint32_t PpcThunk_Hu3DJointMotion(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(s16)Hu3DJointMotion((s16)a3, (a_1 ? (void *)PpcAddrToHost(a_1) : NULL));
    return res_;
}

uint32_t PpcThunk_Hu3DJointMotionFileFunc(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DJointMotionFileFunc((s16)a3, (s32)a4);
    return res_;
}

uint32_t PpcThunk_Hu3DLLightColorSet(RARGS)
{
    Hu3DLLightColorSet((s16)a3, (s16)a4, (u8)a5, (u8)a6, (u8)a7, (u8)a8);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DLLightCreate((s16)a3, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6, (u8)a4, (u8)a5, (u8)a6);
    return res_;
}

uint32_t PpcThunk_Hu3DLLightCreateV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; GXColor col_3 = PpcReadColor(a_3);
    uint32_t res_ = (uint32_t)(s16)Hu3DLLightCreateV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL), (a_3 ? &col_3 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteColor(a_3, col_3);
    return res_;
}

uint32_t PpcThunk_Hu3DLLightInfinitytSet(RARGS)
{
    Hu3DLLightInfinitytSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightKill(RARGS)
{
    Hu3DLLightKill((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightPointSet(RARGS)
{
    Hu3DLLightPointSet((s16)a3, (s16)a4, (float)b1, (float)b2, (u16)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightPosAimSet(RARGS)
{
    Hu3DLLightPosAimSet((s16)a3, (s16)a4, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightPosAimSetV(RARGS)
{
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    Hu3DLLightPosAimSetV((s16)a3, (s16)a4, (a_2 ? (HuVecF *)&v_2 : NULL), (a_3 ? (HuVecF *)&v_3 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteVec(a_3, &v_3);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightPosSet(RARGS)
{
    Hu3DLLightPosSet((s16)a3, (s16)a4, (float)b1, (float)b2, (float)b3, (float)b4, (float)b5, (float)b6);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightPosSetV(RARGS)
{
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    Hu3DLLightPosSetV((s16)a3, (s16)a4, (a_2 ? (HuVecF *)&v_2 : NULL), (a_3 ? (HuVecF *)&v_3 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteVec(a_3, &v_3);
    return 0u;
}

uint32_t PpcThunk_Hu3DLLightStaticSet(RARGS)
{
    Hu3DLLightStaticSet((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DLayerHookSet(RARGS)       { Hu3DLayerHookSet((s16)a3, PpcAllocLayerHook(a4)); return 0u; }

uint32_t PpcThunk_Hu3DLighInit(RARGS)
{
    Hu3DLighInit();
    return 0u;
}

uint32_t PpcThunk_Hu3DLightAllKill(RARGS)
{
    Hu3DLightAllKill();
    return 0u;
}

uint32_t PpcThunk_Hu3DLightSet(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    uint32_t a_2 = a5; Mtx m_2; if (a_2) PpcReadMtx(a_2, m_2); else memset(m_2, 0, sizeof(m_2));
    uint32_t res_ = (uint32_t)(s16)Hu3DLightSet((a_0 ? (HU3DMODEL *)PpcAddrToHost(a_0) : NULL), (a_1 ? &m_1 : NULL), (a_2 ? &m_2 : NULL), (float)b1);
    if (a_1) PpcWriteMtx(a_1, m_1);
    if (a_2) PpcWriteMtx(a_2, m_2);
    return res_;
}

uint32_t PpcThunk_Hu3DMatLightSet(RARGS)
{
    uint32_t a_0 = a3;
    Hu3DMatLightSet((a_0 ? (HU3DMODEL *)PpcAddrToHost(a_0) : NULL), (u32)a4, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelAllKill(RARGS)
{
    Hu3DModelAllKill();
    return 0u;
}

uint32_t PpcThunk_Hu3DModelAmbSet(RARGS)
{
    Hu3DModelAmbSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelAttrGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)Hu3DModelAttrGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DModelAttrReset(RARGS)
{
    Hu3DModelAttrReset((s16)a3, (u32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelAttrSet(RARGS)
{
    Hu3DModelAttrSet((s16)a3, (u32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelCameraCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DModelCameraCreate((s16)a3, (u16)a4);
    return res_;
}

uint32_t PpcThunk_Hu3DModelCameraInfoSet(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)Hu3DModelCameraInfoSet((s16)a3, (u16)a4);
    return res_;
}

uint32_t PpcThunk_Hu3DModelCameraSet(RARGS)
{
    Hu3DModelCameraSet((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelClusterAttrReset(RARGS)
{
    Hu3DModelClusterAttrReset((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelClusterAttrSet(RARGS)
{
    Hu3DModelClusterAttrSet((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelCreate(RARGS)        { s16 id = Hu3DModelCreate(a3 ? PpcAddrToHost(a3) : NULL); PpcSyncHu3DModelSlotToPpc(id); return (uint32_t)(int32_t)id; }

uint32_t PpcThunk_Hu3DModelHookObjReset(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DModelHookObjReset((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL));
    return 0u;
}

uint32_t PpcThunk_Hu3DModelHookReset(RARGS)
{
    Hu3DModelHookReset((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelHookSet(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DModelHookSet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (s16)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelKill(RARGS)
{
    Hu3DModelKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelLayerSet(RARGS)
{
    Hu3DModelLayerSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelLightInfoSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Hu3DModelLightInfoSet((s16)a3, (s16)a4);
    return res_;
}

uint32_t PpcThunk_Hu3DModelLink(RARGS)          { s16 id = Hu3DModelLink((s16)a3); PpcSyncHu3DModelSlotToPpc(id); return (uint32_t)(int32_t)id; }

uint32_t PpcThunk_Hu3DModelMatHookSet(RARGS)    { return 0u; }

uint32_t PpcThunk_Hu3DModelMotionAttrGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)Hu3DModelMotionAttrGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DModelObjDraw(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t a_2 = a5; Mtx m_2; if (a_2) PpcReadMtx(a_2, m_2); else memset(m_2, 0, sizeof(m_2));
    Hu3DModelObjDraw((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), m_2);
    if (a_2) PpcWriteMtx(a_2, m_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelObjDrawInit(RARGS)
{
    Hu3DModelObjDrawInit();
    return 0u;
}

uint32_t PpcThunk_Hu3DModelObjMtxGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t a_2 = a5; Mtx m_2; if (a_2) PpcReadMtx(a_2, m_2); else memset(m_2, 0, sizeof(m_2));
    Hu3DModelObjMtxGet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), m_2);
    if (a_2) PpcWriteMtx(a_2, m_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelObjPosGet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3DModelObjPosGet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (a_2 ? (Vec *)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelObjPtrGet(RARGS)     { HSFOBJECT *o = Hu3DModelObjPtrGet((s16)a3, a4 ? (char *)PpcAddrToHost(a4) : NULL); return PpcHsfObjFromNative(o); }

uint32_t PpcThunk_Hu3DModelPosSet(RARGS)
{
    Hu3DModelPosSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelPosSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DModelPosSetV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelProjectionSet(RARGS)
{
    Hu3DModelProjectionSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelReflectTypeSet(RARGS)
{
    Hu3DModelReflectTypeSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelRotSet(RARGS)
{
    Hu3DModelRotSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelRotSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DModelRotSetV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelScaleSet(RARGS)
{
    Hu3DModelScaleSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelScaleSetV(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DModelScaleSetV((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowDispOff(RARGS)
{
    Hu3DModelShadowDispOff((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowDispOn(RARGS)
{
    Hu3DModelShadowDispOn((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowMapObjSet(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DModelShadowMapObjSet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL));
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowMapSet(RARGS)
{
    Hu3DModelShadowMapSet((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowReset(RARGS)
{
    Hu3DModelShadowReset((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelShadowSet(RARGS)
{
    Hu3DModelShadowSet((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DModelTPLvlSet(RARGS)
{
    Hu3DModelTPLvlSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionCalc(RARGS)
{
    Hu3DMotionCalc((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionCreate(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(s16)Hu3DMotionCreate((a_0 ? (void *)PpcAddrToHost(a_0) : NULL));
    return res_;
}

uint32_t PpcThunk_Hu3DMotionEndCheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Hu3DMotionEndCheck((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DMotionExec(RARGS)
{
    Hu3DMotionExec((s16)a3, (s16)a4, (float)b1, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionForceSet(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DMotionForceSet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (u32)a5, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DMotionIDGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DMotionKill(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Hu3DMotionKill((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DMotionMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionMotionMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionMotionMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionNoMotReset(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DMotionNoMotReset((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (u32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionNoMotSet(RARGS)
{
    uint32_t a_1 = a4;
    Hu3DMotionNoMotSet((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL), (u32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionOverlayReset(RARGS)
{
    Hu3DMotionOverlayReset((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionOverlaySet(RARGS)
{
    Hu3DMotionOverlaySet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionOverlaySpeedSet(RARGS)
{
    Hu3DMotionOverlaySpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionOverlayTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionOverlayTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionOverlayTimeSet(RARGS)
{
    Hu3DMotionOverlayTimeSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionSet(RARGS)
{
    Hu3DMotionSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShapeIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DMotionShapeIDGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DMotionShapeMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionShapeMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShapeSet(RARGS)
{
    Hu3DMotionShapeSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShapeSpeedSet(RARGS)
{
    Hu3DMotionShapeSpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShapeStartEndSet(RARGS)
{
    Hu3DMotionShapeStartEndSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShapeTimeSet(RARGS)
{
    Hu3DMotionShapeTimeSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShiftIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DMotionShiftIDGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DMotionShiftMaxTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionShiftMaxTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShiftSet(RARGS)
{
    Hu3DMotionShiftSet((s16)a3, (s16)a4, (float)b1, (float)b2, (u32)a5);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShiftSpeedSet(RARGS)
{
    Hu3DMotionShiftSpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShiftStartEndSet(RARGS)
{
    Hu3DMotionShiftStartEndSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionShiftTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionShiftTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionSpeedSet(RARGS)
{
    Hu3DMotionSpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionStartEndSet(RARGS)
{
    Hu3DMotionStartEndSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionTimeGet(RARGS)
{
    double res_ = (double)Hu3DMotionTimeGet((s16)a3);
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_Hu3DMotionTimeSet(RARGS)
{
    Hu3DMotionTimeSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMtxRotGet(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DMtxRotGet(m_0, (a_1 ? (Vec *)&v_1 : NULL));
    if (a_0) PpcWriteMtx(a_0, m_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMtxScaleGet(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DMtxScaleGet(m_0, (a_1 ? (Vec *)&v_1 : NULL));
    if (a_0) PpcWriteMtx(a_0, m_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DMtxTransGet(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    Hu3DMtxTransGet(m_0, (a_1 ? (Vec *)&v_1 : NULL));
    if (a_0) PpcWriteMtx(a_0, m_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_Hu3DNoSyncSet(RARGS)
{
    Hu3DNoSyncSet((BOOL)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManAllKill(RARGS)
{
    Hu3DParManAllKill();
    return 0u;
}

uint32_t PpcThunk_Hu3DParManAttrReset(RARGS)
{
    Hu3DParManAttrReset((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManAttrSet(RARGS)
{
    Hu3DParManAttrSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManCreate(RARGS) {
    HU3DPARMANPARAM pm;
    memset(&pm, 0, sizeof(pm));
    if (a5 != 0) {
        pm.maxTime    = (s16)PpcLha(a5 + 0x00u);
        pm.accelRange = (float)PpcLfs(a5 + 0x04u);
        pm.scaleRange = (float)PpcLfs(a5 + 0x08u);
        pm.angleRange = (float)PpcLfs(a5 + 0x0Cu);
        PpcReadVec(a5 + 0x10u, (Vec *)&pm.gravity);
        pm.speedBase  = (float)PpcLfs(a5 + 0x1Cu);
        pm.speedDecay = (float)PpcLfs(a5 + 0x20u);
        pm.scaleBase  = (float)PpcLfs(a5 + 0x24u);
        pm.scaleDecay = (float)PpcLfs(a5 + 0x28u);
        pm.colorNum   = (s16)PpcLha(a5 + 0x2Cu);
        for (int c = 0; c < 4; c++) {
            pm.colorStart[c] = PpcReadColor(a5 + 0x2Eu + (uint32_t)c * 4u);
            pm.colorEnd[c]   = PpcReadColor(a5 + 0x3Eu + (uint32_t)c * 4u);
        }
    }
    return (uint32_t)(int32_t)Hu3DParManCreate(PpcAnimToNative(a3), (s16)a4, &pm);
}

uint32_t PpcThunk_Hu3DParManInit(RARGS)
{
    Hu3DParManInit();
    return 0u;
}

uint32_t PpcThunk_Hu3DParManKill(RARGS)
{
    Hu3DParManKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManModelIDGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DParManModelIDGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_Hu3DParManPosSet(RARGS)
{
    Hu3DParManPosSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManRotSet(RARGS)
{
    Hu3DParManRotSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManTimeLimitSet(RARGS)
{
    Hu3DParManTimeLimitSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParManVecSet(RARGS)
{
    Hu3DParManVecSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleAnimModeSet(RARGS)
{
    Hu3DParticleAnimModeSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleAttrReset(RARGS)
{
    Hu3DParticleAttrReset((s16)a3, (u8)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleAttrSet(RARGS)
{
    Hu3DParticleAttrSet((s16)a3, (u8)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleBlendModeSet(RARGS)
{
    Hu3DParticleBlendModeSet((s16)a3, (u8)a4);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleColSet(RARGS)
{
    Hu3DParticleColSet((s16)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)Hu3DParticleCreate(PpcAnimToNative(a3), (s16)a4);
    return res_;
}

uint32_t PpcThunk_Hu3DParticleHookSet(RARGS)    { return 0u; }

uint32_t PpcThunk_Hu3DParticleScaleSet(RARGS)
{
    Hu3DParticleScaleSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DParticleTPLvlSet(RARGS)
{
    Hu3DParticleTPLvlSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DProjectionCreate(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(s16)Hu3DProjectionCreate((a_0 ? (void *)PpcAddrToHost(a_0) : NULL), (float)b1, (float)b2, (float)b3);
    return res_;
}

uint32_t PpcThunk_Hu3DProjectionPosSet(RARGS)
{
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    uint32_t a_3 = a6; Vec v_3; if (a_3) PpcReadVec(a_3, &v_3); else memset(&v_3, 0, sizeof(v_3));
    Hu3DProjectionPosSet((s16)a3, (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL), (a_3 ? (HuVecF *)&v_3 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    if (a_3) PpcWriteVec(a_3, &v_3);
    return 0u;
}

uint32_t PpcThunk_Hu3DProjectionTPLvlSet(RARGS)
{
    Hu3DProjectionTPLvlSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DReflectMapSet(RARGS)
{
    Hu3DReflectMapSet(PpcAnimToNative(a3));
    return 0u;
}

uint32_t PpcThunk_Hu3DReflectNoSet(RARGS)
{
    Hu3DReflectNoSet((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DShadowCreate(RARGS)
{
    Hu3DShadowCreate((float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DShadowPosSet(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    Hu3DShadowPosSet((a_0 ? (HuVecF *)&v_0 : NULL), (a_1 ? (HuVecF *)&v_1 : NULL), (a_2 ? (HuVecF *)&v_2 : NULL));
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_Hu3DShadowSizeSet(RARGS)
{
    Hu3DShadowSizeSet((u16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DShadowTPLvlSet(RARGS)
{
    Hu3DShadowTPLvlSet((float)b1);
    return 0u;
}

uint32_t PpcThunk_Hu3DTevStageTexSet(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t a_1 = a4;
    Hu3DTevStageTexSet((a_0 ? (HU3DDRAWOBJ *)PpcAddrToHost(a_0) : NULL), (a_1 ? (HSFMATERIAL *)PpcAddrToHost(a_1) : NULL));
    return 0u;
}

uint32_t PpcThunk_Hu3DTexScrollAllKill(RARGS)
{
    Hu3DTexScrollAllKill();
    return 0u;
}

uint32_t PpcThunk_Hu3DTexScrollCreate(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(s16)Hu3DTexScrollCreate((s16)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL));
    return res_;
}

uint32_t PpcThunk_Hu3DTexScrollKill(RARGS)
{
    Hu3DTexScrollKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_Hu3DTexScrollPosMoveSet(RARGS)
{
    Hu3DTexScrollPosMoveSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DTexScrollPosSet(RARGS)
{
    Hu3DTexScrollPosSet((s16)a3, (float)b1, (float)b2, (float)b3);
    return 0u;
}

uint32_t PpcThunk_Hu3DZClear(RARGS)
{
    Hu3DZClear((s16)a3);
    return 0u;
}

uint32_t PpcThunk_HuARDMACheck(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuARDMACheck();
    return res_;
}

uint32_t PpcThunk_HuAR_ARAMtoMRAMFileRead(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuAR_ARAMtoMRAMFileRead((u32)a3, (u32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuAR_DVDtoARAM(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuAR_DVDtoARAM((u32)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuAR_MRAMtoARAM(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuAR_MRAMtoARAM((s32)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuAudAUXSet(RARGS)
{
    HuAudAUXSet((s32)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudAUXVolSet(RARGS)
{
    HuAudAUXVolSet((s8)a3, (s8)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudAllStop(RARGS)
{
    HuAudAllStop();
    return 0u;
}

uint32_t PpcThunk_HuAudFXAllStop(RARGS)
{
    HuAudFXAllStop();
    return 0u;
}

uint32_t PpcThunk_HuAudFXFadeOut(RARGS)
{
    HuAudFXFadeOut((int)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudFXListnerKill(RARGS)
{
    HuAudFXListnerKill();
    return 0u;
}

uint32_t PpcThunk_HuAudFXListnerSet(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    HuAudFXListnerSet((a_0 ? (Vec *)&v_0 : NULL), (a_1 ? (Vec *)&v_1 : NULL), (float)b1, (float)b2);
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_HuAudFXListnerUpdate(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    HuAudFXListnerUpdate((a_0 ? (Vec *)&v_0 : NULL), (a_1 ? (Vec *)&v_1 : NULL));
    if (a_0) PpcWriteVec(a_0, &v_0);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_HuAudFXPanning(RARGS)
{
    HuAudFXPanning((int)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudFXPitchSet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudFXPitchSet((int)a3, (s16)a4);
    return res_;
}

uint32_t PpcThunk_HuAudFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(int)HuAudFXPlay((int)a3);
    return res_;
}

uint32_t PpcThunk_HuAudFXPlayVolPan(RARGS)
{
    uint32_t res_ = (uint32_t)(int)HuAudFXPlayVolPan((int)a3, (s16)a4, (s16)a5);
    return res_;
}

uint32_t PpcThunk_HuAudFXStatusGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudFXStatusGet((int)a3);
    return res_;
}

uint32_t PpcThunk_HuAudFXStop(RARGS)
{
    HuAudFXStop((int)a3);
    return 0u;
}

uint32_t PpcThunk_HuAudFadeOut(RARGS)
{
    HuAudFadeOut((s32)a3);
    return 0u;
}

uint32_t PpcThunk_HuAudGuestSelVoicePlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudGuestSelVoicePlay((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuAudMp3BoardBankSet(RARGS)
{
    HuAudMp3BoardBankSet((s32)a3);
    return 0u;
}

uint32_t PpcThunk_HuAudMp3BoardSndSet(RARGS)
{
    HuAudMp3BoardSndSet();
    return 0u;
}

uint32_t PpcThunk_HuAudP3JokePlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudP3JokePlay();
    return res_;
}

uint32_t PpcThunk_HuAudP3JokePreload(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudP3JokePreload();
    return res_;
}

uint32_t PpcThunk_HuAudSStreamAllFadeOut(RARGS)
{
    HuAudSStreamAllFadeOut((s32)a3);
    return 0u;
}

uint32_t PpcThunk_HuAudSStreamAllStop(RARGS)
{
    HuAudSStreamAllStop();
    return 0u;
}

uint32_t PpcThunk_HuAudSStreamPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudSStreamPlay((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuAudSStreamStatGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudSStreamStatGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuAudSeqAllFadeOut(RARGS)
{
    HuAudSeqAllFadeOut((s32)a3);
    return 0u;
}

uint32_t PpcThunk_HuAudSeqFadeOut(RARGS)
{
    HuAudSeqFadeOut((s32)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudSeqPause(RARGS)
{
    HuAudSeqPause((s32)a3, (s32)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_HuAudSeqPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuAudSeqPlay((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuAudSndCommonGrpSet(RARGS)
{
    HuAudSndCommonGrpSet((s16)a3, (BOOL)a4);
    return 0u;
}

uint32_t PpcThunk_HuAudSndGrpSetSet(RARGS)
{
    HuAudSndGrpSetSet((s16)a3);
    return 0u;
}

uint32_t PpcThunk_HuDataClose(RARGS)
{
    uint32_t a_0 = a3;
    HuDataClose((a_0 ? (void *)PpcAddrToHost(a_0) : NULL));
    return 0u;
}

uint32_t PpcThunk_HuDataDirAliasSet(RARGS)
{
    uint32_t a_1 = a4;
    uint32_t res_ = (uint32_t)(BOOL)HuDataDirAliasSet((s32)a3, (a_1 ? (char *)PpcAddrToHost(a_1) : NULL));
    return res_;
}

uint32_t PpcThunk_HuDataDirClose(RARGS)
{
    HuDataDirClose((s32)a3);
    return 0u;
}

uint32_t PpcThunk_HuDataDirFileCountGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuDataDirFileCountGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuDataDirRead(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataDirRead((s32)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuDataDirReadAsync(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuDataDirReadAsync((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuDataGetAsyncStat(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)HuDataGetAsyncStat((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuDataGetDirPtr(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataGetDirPtr((s32)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuDataGetSize(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuDataGetSize((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuDataMp7CacheClear(RARGS)
{
    HuDataMp7CacheClear();
    return 0u;
}

uint32_t PpcThunk_HuDataPackedSizeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)HuDataPackedSizeGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_HuDataRead(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataRead((s32)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuDataReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataReadNum((s32)a3, (s32)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuDataReadNumHeapShortForce(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataReadNumHeapShortForce((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuDataSelHeapReadNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuDataSelHeapReadNum((s32)a3, (s32)a4, (HeapID)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuMemDirectFree(RARGS)
{
    uint32_t a_0 = a3;
    HuMemDirectFree((a_0 ? (void *)PpcAddrToHost(a_0) : NULL));
    return 0u;
}

uint32_t PpcThunk_HuMemDirectMallocNum(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuMemDirectMallocNum((HeapID)a3, (size_t)a4, (uintptr_t)a5);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuMemHeapPtrGet(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)HuMemHeapPtrGet((HeapID)a3);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_HuMemHeapSizeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(size_t)HuMemHeapSizeGet((HeapID)a3);
    return res_;
}

uint32_t PpcThunk_HuMemLargestFreeGet(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t res_ = (uint32_t)(s32)HuMemLargestFreeGet((a_0 ? (void *)PpcAddrToHost(a_0) : NULL));
    return res_;
}

uint32_t PpcThunk_HuMemUsedMallocSizeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(size_t)HuMemUsedMallocSizeGet((HeapID)a3);
    return res_;
}

uint32_t PpcThunk_HuPadRumbleAllStop(RARGS)
{
    HuPadRumbleAllStop();
    return 0u;
}

uint32_t PpcThunk_HuPadRumbleGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)HuPadRumbleGet();
    return res_;
}

uint32_t PpcThunk_HuPadRumbleSet(RARGS)
{
    HuPadRumbleSet((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    return 0u;
}

uint32_t PpcThunk_HuPadRumbleStop(RARGS)
{
    HuPadRumbleStop((s16)a3);
    return 0u;
}

uint32_t PpcThunk_HuPadStatGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)HuPadStatGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuPrcChildCreate(RARGS) {
    HUPROCESS *p;
    PpcRunFromPpcSync();
    p = HuPrcChildCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6, PpcProcToNative(a7));
    PpcRunToPpcSync();
    return PpcProcFromNative(p);
}

uint32_t PpcThunk_HuPrcCreate(RARGS) {
    HUPROCESS *p;
    PpcRunFromPpcSync();
    p = HuPrcCreate(PpcAllocVoidTrampoline(a3), (u16)a4, a5, (s32)a6);
    PpcRunToPpcSync();
    return PpcProcFromNative(p);
}

uint32_t PpcThunk_HuPrcCurrentGet(RARGS)     { return PpcProcFromNative(HuPrcCurrentGet()); }

uint32_t PpcThunk_HuPrcDestructorSet2(RARGS) { HuPrcDestructorSet2(PpcProcToNative(a3), PpcAllocVoidTrampoline(a4)); return 0u; }

uint32_t PpcThunk_HuPrcEnd(RARGS) {
    PpcRunFromPpcSync();
    HuPrcEnd();
    return 0u;
}

uint32_t PpcThunk_HuPrcKill(RARGS)      { return (uint32_t)HuPrcKill(PpcProcToNative(a3)); }

uint32_t PpcThunk_HuPrcSleep(RARGS) {
    PpcRunFromPpcSync();
    HuPrcSleep((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuPrcVSleep(RARGS) {
    PpcRunFromPpcSync();
    HuPrcVSleep();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuSprAnimKill(RARGS)   { HuSprAnimKill(PpcAnimToNative(a3)); return 0u; }

uint32_t PpcThunk_HuSprAnimLock(RARGS)   { HuSprAnimLock(PpcAnimToNative(a3)); return 0u; }

uint32_t PpcThunk_HuSprAnimMake(RARGS)   { return PpcAnimFromNative(HuSprAnimMake((s16)a3, (s16)a4, (s16)a5)); }

uint32_t PpcThunk_HuSprAnimRead(RARGS)   { return PpcAnimFromNative(HuSprAnimRead(a3 ? PpcAddrToHost(a3) : NULL)); }

uint32_t PpcThunk_HuSprAttrReset(RARGS)
{
    HuSprAttrReset((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprAttrSet(RARGS)
{
    HuSprAttrSet((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprBankSet(RARGS)
{
    HuSprBankSet((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprClose(RARGS)
{
    HuSprClose();
    return 0u;
}

uint32_t PpcThunk_HuSprColorSet(RARGS)
{
    HuSprColorSet((s16)a3, (s16)a4, (u8)a5, (u8)a6, (u8)a7);
    return 0u;
}

uint32_t PpcThunk_HuSprCreate(RARGS)     { return (uint32_t)(int32_t)HuSprCreate(PpcAnimToNative(a3), (s16)a4, (s16)a5); }

uint32_t PpcThunk_HuSprDrawNoSet(RARGS)
{
    HuSprDrawNoSet((s16)a3, (s16)a4, (s32)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprExecLayerSet(RARGS)
{
    HuSprExecLayerSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_HuSprFuncCreate(RARGS) { return (uint32_t)(int32_t)HuSprFuncCreate(PpcAllocSprFunc(a3), (s16)a4); }

uint32_t PpcThunk_HuSprGrpCopy(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)HuSprGrpCopy((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuSprGrpCreate(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)HuSprGrpCreate((s16)a3);
    return res_;
}

uint32_t PpcThunk_HuSprGrpDrawNoSet(RARGS)
{
    HuSprGrpDrawNoSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpKill(RARGS)
{
    HuSprGrpKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpMemberKill(RARGS)
{
    HuSprGrpMemberKill((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpMemberSet(RARGS)
{
    HuSprGrpMemberSet((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpPosSet(RARGS)
{
    HuSprGrpPosSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpScaleSet(RARGS)
{
    HuSprGrpScaleSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpTPLvlSet(RARGS)
{
    HuSprGrpTPLvlSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_HuSprGrpZRotSet(RARGS)
{
    HuSprGrpZRotSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_HuSprInit(RARGS)
{
    HuSprInit();
    return 0u;
}

uint32_t PpcThunk_HuSprKill(RARGS)
{
    HuSprKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_HuSprPosSet(RARGS)
{
    HuSprPosSet((s16)a3, (s16)a4, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_HuSprPriSet(RARGS)
{
    HuSprPriSet((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

uint32_t PpcThunk_HuSprScaleSet(RARGS)
{
    HuSprScaleSet((s16)a3, (s16)a4, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_HuSprSpeedSet(RARGS)
{
    HuSprSpeedSet((s16)a3, (s16)a4, (float)b1);
    return 0u;
}

uint32_t PpcThunk_HuSprTPLvlSet(RARGS)
{
    HuSprTPLvlSet((s16)a3, (s16)a4, (float)b1);
    return 0u;
}

uint32_t PpcThunk_HuSprTexLoad(RARGS)    { HuSprTexLoad(PpcAnimToNative(a3), (s16)a4, (s16)a5, (GXTexWrapMode)a6, (GXTexWrapMode)a7, (GXTexFilter)a8); return 0u; }

uint32_t PpcThunk_HuSprZRotSet(RARGS)
{
    HuSprZRotSet((s16)a3, (s16)a4, (float)b1);
    return 0u;
}

uint32_t PpcThunk_HuSysVWaitGet(RARGS) { (void)a3; return 1u; }

uint32_t PpcThunk_HuWinAllKill(RARGS)
{
    PpcRunFromPpcSync();
    HuWinAllKill();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinAttrReset(RARGS)
{
    PpcRunFromPpcSync();
    HuWinAttrReset((s16)a3, (u32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinAttrSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinAttrSet((s16)a3, (u32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinBGTPLvlSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinBGTPLvlSet((s16)a3, (float)b1);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinChoiceGet(RARGS) {
    s32 res;
    PpcRunFromPpcSync();
    res = HuWinChoiceGet((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return (uint32_t)res;
}

uint32_t PpcThunk_HuWinComKeyReset(RARGS)
{
    PpcRunFromPpcSync();
    HuWinComKeyReset();
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinComKeySet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinComKeySet((s32)a3, (s32)a4, (s32)a5, (s32)a6);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinComKeyWait(RARGS)
{
    PpcRunFromPpcSync();
    HuWinComKeyWait((s32)a3, (s32)a4, (s32)a5, (s32)a6, (s16)a7);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinCreate(RARGS) {
    s16 id = HuWinCreate((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5);
    PpcSyncWinDataToPpc();
    return (uint32_t)(int32_t)id;
}

uint32_t PpcThunk_HuWinDisablePlayerSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinDisablePlayerSet((s16)a3, (u8)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinDispOff(RARGS)
{
    PpcRunFromPpcSync();
    HuWinDispOff((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinDispOn(RARGS)
{
    PpcRunFromPpcSync();
    HuWinDispOn((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinDrawNoSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinDrawNoSet((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinExAnimIn(RARGS)
{
    PpcRunFromPpcSync();
    HuWinExAnimIn((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinExAnimOut(RARGS)
{
    PpcRunFromPpcSync();
    HuWinExAnimOut((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinExCleanup(RARGS)
{
    PpcRunFromPpcSync();
    HuWinExCleanup((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinExCreate(RARGS) {
    s16 id = HuWinExCreate((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5);
    PpcSyncWinDataToPpc();
    return (uint32_t)(int32_t)id;
}

uint32_t PpcThunk_HuWinExCreateStyled(RARGS) {
    s16 id = HuWinExCreateStyled((float)b1, (float)b2, (s16)a3, (s16)a4, (s16)a5, (s16)a6);
    PpcSyncWinDataToPpc();
    return (uint32_t)(int32_t)id;
}

uint32_t PpcThunk_HuWinHomeClear(RARGS)
{
    PpcRunFromPpcSync();
    HuWinHomeClear((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinInit(RARGS)
{
    PpcRunFromPpcSync();
    HuWinInit((s32)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinInsertMesSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinInsertMesSet((s16)a3, (uintptr_t)a4, (s16)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinKeyWaitEntry(RARGS)
{
    PpcRunFromPpcSync();
    HuWinKeyWaitEntry((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinKeyWaitNumGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)HuWinKeyWaitNumGet((uintptr_t)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_HuWinKill(RARGS)
{
    PpcRunFromPpcSync();
    HuWinKill((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinMesColSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinMesColSet((s16)a3, (u8)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinMesMaxSizeGet(RARGS) {
    float sz[2] = { 0.0f, 0.0f };
    s16 num = (s16)a3;
    uint32_t m[6] = { a5, a6, a7, a8, a9, a10 };
    if (num <= 1) HuWinMesMaxSizeGet(1, sz, m[0]);
    else if (num == 2) HuWinMesMaxSizeGet(2, sz, m[0], m[1]);
    else if (num == 3) HuWinMesMaxSizeGet(3, sz, m[0], m[1], m[2]);
    else if (num == 4) HuWinMesMaxSizeGet(4, sz, m[0], m[1], m[2], m[3]);
    else if (num == 5) HuWinMesMaxSizeGet(5, sz, m[0], m[1], m[2], m[3], m[4]);
    else HuWinMesMaxSizeGet(6, sz, m[0], m[1], m[2], m[3], m[4], m[5]);
    if (a4 != 0) { PpcStfs(a4 + 0u, sz[0]); PpcStfs(a4 + 4u, sz[1]); }
    return 0u;
}

uint32_t PpcThunk_HuWinMesPalSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinMesPalSet((s16)a3, (u8)a4, (u8)a5, (u8)a6, (u8)a7);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinMesSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinMesSet((s16)a3, (uintptr_t)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinMesSpeedSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinMesSpeedSet((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinMesWait(RARGS) {
    PpcRunFromPpcSync();
    HuWinMesWait((s16)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinPosSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinPosSet((s16)a3, (float)b1, (float)b2);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinPriSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinPriSet((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinPushKeySet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinPushKeySet((s16)a3, (s16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinScaleSet(RARGS)
{
    PpcRunFromPpcSync();
    HuWinScaleSet((s16)a3, (float)b1, (float)b2);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_HuWinStatGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s16)HuWinStatGet((s16)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item1On(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item1On();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item2NameGet(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = Item2NameGet((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_Item2On(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item2On();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item2ShopFaceExec(RARGS)
{
    PpcRunFromPpcSync();
    Item2ShopFaceExec((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_Item2StockGet(RARGS)
{
    uint32_t a_1 = a4;
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)Item2StockGet((s32)a3, (a_1 ? (s8 *)PpcAddrToHost(a_1) : NULL));
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item3BoardHookSet(RARGS)        { s_item3HookH = a3; Item3BoardHookSet(a3 ? Bridge_Item3Hook : NULL); return 0u; }

uint32_t PpcThunk_Item3NameGet(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = Item3NameGet((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_Item3On(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item3On();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item3Sellable(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item3Sellable((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item3ShopExec(RARGS)
{
    PpcRunFromPpcSync();
    Item3ShopExec((s32)a3, (s32)a4, (BOOL)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_Item5DataGet(RARGS) {
    const ITEM5DATA *d = Item5DataGet((s32)a3);
    uint32_t out = PPC_ADDR_SCRATCH_RET_POOL + 0x1000u + ((a3 & 63u) * 16u);
    if (d == NULL) return 0u;
    PpcStb(out + 0u, (uint8_t)d->sel); PpcStb(out + 1u, (uint8_t)d->color);
    PpcStb(out + 2u, (uint8_t)d->cost); PpcStb(out + 3u, (uint8_t)d->cls);
    PpcStb(out + 4u, (uint8_t)d->partyOnly); PpcStb(out + 5u, (uint8_t)d->masuF);
    PpcStw(out + 8u, PPC_INTERN_MES_PTR(d->name));
    PpcStw(out + 12u, PPC_INTERN_MES_PTR(d->desc));
    return out;
}

uint32_t PpcThunk_Item5ForPlayer(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)Item5ForPlayer((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item5MachineExec(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item5MachineExec((s32)a3, (s16)a4, (float)b1);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Item5On(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Item5On();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_ItemDxBagItemGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)ItemDxBagItemGet((BOOL)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_ItemDxNameGet(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = ItemDxNameGet((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_ItemDxOn(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)ItemDxOn();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_KoopaKidColorHu3DSet(RARGS)
{
    KoopaKidColorHu3DSet((s16)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_KoopaKidColorPickGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)KoopaKidColorPickGet();
    return res_;
}

uint32_t PpcThunk_KoopaKidColorPickSet(RARGS)
{
    KoopaKidColorPickSet((s32)a3);
    return 0u;
}

uint32_t PpcThunk_KoopaKidColorPlayerGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)KoopaKidColorPlayerGet();
    return res_;
}

uint32_t PpcThunk_MGSeqCreate(RARGS) {
    return (uint32_t)(int32_t)MGSeqCreate((s16)a3, a4, a5, a6, a7, a8);
}

uint32_t PpcThunk_MGSeqKillAll(RARGS)
{
    MGSeqKillAll();
    return 0u;
}

uint32_t PpcThunk_MGSeqParamSet(RARGS)
{
    MGSeqParamSet((s16)a3, (s16)a4, (s16)a5);
    return 0u;
}

uint32_t PpcThunk_MGSeqStatGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u8)MGSeqStatGet((s16)a3);
    return res_;
}

uint32_t PpcThunk_MessData_MesPtrGet(RARGS)
{
    uint32_t a_0 = a3;
    const void *res_ = (const void *)(uintptr_t)MessData_MesPtrGet((a_0 ? (void *)PpcAddrToHost(a_0) : NULL), (u32)a4);
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_Mp3AgainSet(RARGS)
{
    PpcRunFromPpcSync();
    Mp3AgainSet((s32)a3, (BOOL)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_Mp3RoundEndHookSet(RARGS)       { s_mp3RoundH = a3; Mp3RoundEndHookSet(a3 ? Bridge_Mp3Round : NULL); return 0u; }

uint32_t PpcThunk_Mp3TurnHookSet(RARGS)           { s_mp3TurnH = a3; Mp3TurnHookSet(a3 ? Bridge_Mp3Turn : NULL); return 0u; }

uint32_t PpcThunk_Mp5KeepWorkGet(RARGS)
{
    const void *res_ = (const void *)(uintptr_t)Mp5KeepWorkGet();
    return res_ ? PpcHostToAddr(res_) : 0u;
}

uint32_t PpcThunk_Mp5MgLaunch(RARGS)
{
    Mp5MgLaunch((s32)a3, (s32)a4, (s32)a5, (s32)a6);
    return 0u;
}

uint32_t PpcThunk_Mp5MgRow(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp5MgRow((s32)a3);
    return res_;
}

uint32_t PpcThunk_Mp5MgTake(RARGS)
{
    uint32_t a_1 = a4; s16 sh_1[32]; s16 sh_orig_1[32]; if (a_1) { for (int k_=0; k_<32; k_++) sh_1[k_] = sh_orig_1[k_] = (s16)PpcLha(a_1 + (uint32_t)k_*2u); }
    uint32_t res_ = (uint32_t)(s32)Mp5MgTake((s32)a3, (a_1 ? (s16 *)sh_1 : NULL));
    if (a_1) { for (int k_=0; k_<32; k_++) if (sh_1[k_] != sh_orig_1[k_]) PpcSth(a_1 + (uint32_t)k_*2u, (uint16_t)sh_1[k_]); }
    return res_;
}

uint32_t PpcThunk_Mp7GloveDuelExists(RARGS)
{
    uint32_t res_ = (uint32_t)(BOOL)Mp7GloveDuelExists();
    return res_;
}

uint32_t PpcThunk_Mp7MgFilterGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7MgFilterGet();
    return res_;
}

uint32_t PpcThunk_Mp7MgFilterSet(RARGS)
{
    Mp7MgFilterSet((s32)a3);
    return 0u;
}

uint32_t PpcThunk_Mp7MgRecordGet(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)Mp7MgRecordGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_Mp7MgRecordSet(RARGS)
{
    Mp7MgRecordSet((s32)a3, (u32)a4);
    return 0u;
}

uint32_t PpcThunk_Mp7SndSeGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)Mp7SndSeGet((s32)a3);
    return res_;
}

uint32_t PpcThunk_MpsCameraCalc(RARGS)
{
    uint32_t a_0 = a3;
    PpcRunFromPpcSync();
    MpsCameraCalc((a_0 ? (BoardCameraData *)PpcAddrToHost(a_0) : NULL));
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_MpsVsResultTake(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)MpsVsResultTake();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OSCancelThread(RARGS)       { if (a3) PpcSth(a3 + 0x08u, 8u); return 0u; }

uint32_t PpcThunk_OSCheckActiveThreads(RARGS) { return 1u; }

uint32_t PpcThunk_OSCreateThread(RARGS) {
    if (a3 != 0) {
        PpcStw(a3 + 0x00u, a4); /* func handle */
        PpcStw(a3 + 0x04u, a5); /* param */
        PpcSth(a3 + 0x08u, 1u); /* READY */
        PpcStw(a3 + 0x0Cu, a8); /* priority */
    }
    return 1u;
}

uint32_t PpcThunk_OSGetCurrentThread(RARGS)   { return 0u; }

uint32_t PpcThunk_OSGetSoundMode(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)OSGetSoundMode();
    return res_;
}

uint32_t PpcThunk_OSGetThreadPriority(RARGS)  { return a3 ? PpcLwz(a3 + 0x0Cu) : 16u; }

uint32_t PpcThunk_OSGetTick(RARGS) { return (uint32_t)OSGetTick(); }

uint32_t PpcThunk_OSGetTime(RARGS) {
    OSTime t = OSGetTime();
    g_ppcRecompR4 = (uint32_t)((uint64_t)t & 0xFFFFFFFFULL);
    g_ppcHasR4 = 1;
    return (uint32_t)((uint64_t)t >> 32);
}

uint32_t PpcThunk_OSInitSemaphore(RARGS)      { if (a3) PpcStw(a3, a4); return 0u; }

uint32_t PpcThunk_OSIsThreadTerminated(RARGS) { return (a3 == 0 || PpcLhz(a3 + 0x08u) == 8u || PpcLhz(a3 + 0x08u) == 0u) ? 1u : 0u; }

uint32_t PpcThunk_OSPanic(RARGS) {
    uint32_t gpr[8] = { a3, a4, a5, a6, a7, a8, a9, a10 };
    double   fpr[8] = { b1, b2, b3, b4, b5, b6, b7, b8 };
    char buf[1024];
    PpcFormatArgs(buf, sizeof(buf), a5 ? (const char *)PpcAddrToHost(a5) : "", 3, gpr, fpr, g_ppcCallSp);
    OSReport("OSPanic(%s:%d): %s\n", a3 ? (const char *)PpcAddrToHost(a3) : "?", (int)a4, buf);
    return 0;
}

uint32_t PpcThunk_OSReport(RARGS) {
    uint32_t gpr[8] = { a3, a4, a5, a6, a7, a8, a9, a10 };
    double   fpr[8] = { b1, b2, b3, b4, b5, b6, b7, b8 };
    char buf[1024];
    PpcFormatArgs(buf, sizeof(buf), a3 ? (const char *)PpcAddrToHost(a3) : "", 1, gpr, fpr, g_ppcCallSp);
    OSReport("%s", buf);
    return 0;
}

uint32_t PpcThunk_OSResumeThread(RARGS) {
    if (a3 != 0 && PpcLhz(a3 + 0x08u) == 1u) {
        uint32_t fn  = PpcLwz(a3 + 0x00u);
        uint32_t arg = PpcLwz(a3 + 0x04u);
        PpcSth(a3 + 0x08u, 2u); /* RUNNING */
        if (fn != 0) {
            PpcCallIndirect(fn, arg, 0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0);
        }
        PpcSth(a3 + 0x08u, 8u); /* MORIBUND */
    }
    return 0u;
}

uint32_t PpcThunk_OSSignalSemaphore(RARGS)    { int32_t c = a3 ? (int32_t)PpcLwz(a3) : 0; if (a3) PpcStw(a3, (uint32_t)(c + 1)); return (uint32_t)c; }

uint32_t PpcThunk_OSSuspendThread(RARGS)      { return 1u; }

uint32_t PpcThunk_OSTicksToCalendarTime(RARGS) {
    OSTime ticks = (OSTime)(((uint64_t)a3 << 32) | (uint64_t)a4);
    OSCalendarTime td;
    memset(&td, 0, sizeof(td));
    OSTicksToCalendarTime(ticks, &td);
    if (a5 != 0) {
        PpcStw(a5 + 0u,  (uint32_t)td.sec);  PpcStw(a5 + 4u,  (uint32_t)td.min);
        PpcStw(a5 + 8u,  (uint32_t)td.hour); PpcStw(a5 + 12u, (uint32_t)td.mday);
        PpcStw(a5 + 16u, (uint32_t)td.mon);  PpcStw(a5 + 20u, (uint32_t)td.year);
        PpcStw(a5 + 24u, (uint32_t)td.wday); PpcStw(a5 + 28u, (uint32_t)td.yday);
        PpcStw(a5 + 32u, (uint32_t)td.msec); PpcStw(a5 + 36u, (uint32_t)td.usec);
    }
    return 0;
}

uint32_t PpcThunk_OSWaitSemaphore(RARGS)      { int32_t c = a3 ? (int32_t)PpcLwz(a3) : 1; if (a3 && c > 0) PpcStw(a3, (uint32_t)(c - 1)); return (uint32_t)c; }

uint32_t PpcThunk_Orb6On(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Orb6On();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_Orb6PlayerHandHookGet(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = Orb6PlayerHandHookGet((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_Orb6Ported(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)Orb6Ported((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbAdd(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)OrbAdd((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbBoardOrbHookSet(RARGS)       { s_orbHookH = a3; OrbBoardOrbHookSet(a3 ? Bridge_OrbHook : NULL); return 0u; }

uint32_t PpcThunk_OrbDataGet(RARGS) {
    const ORBDATA *d = OrbDataGet((s32)a3);
    uint32_t out = PPC_ADDR_SCRATCH_RET_POOL + 0x1800u + ((a3 & 63u) * 16u);
    if (d == NULL) return 0u;
    PpcStb(out + 0u, (uint8_t)d->kind); PpcStb(out + 1u, (uint8_t)d->model);
    PpcStb(out + 2u, d->minPrice); PpcStb(out + 3u, d->pad);
    PpcStw(out + 4u, PPC_INTERN_MES_PTR(d->name));
    PpcStw(out + 8u, PPC_INTERN_MES_PTR(d->desc));
    return out;
}

uint32_t PpcThunk_OrbHutStockGet(RARGS)
{
    uint32_t a_1 = a4; uint32_t in_1[32]; uint32_t in_orig_1[32]; if (a_1) { for (int k_=0; k_<32; k_++) in_1[k_] = in_orig_1[k_] = PpcLwz(a_1 + (uint32_t)k_*4u); }
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)OrbHutStockGet((s32)a3, (a_1 ? (s32 *)in_1 : NULL));
    PpcRunToPpcSync();
    if (a_1) { for (int k_=0; k_<32; k_++) if (in_1[k_] != in_orig_1[k_]) PpcStw(a_1 + (uint32_t)k_*4u, in_1[k_]); }
    return res_;
}

uint32_t PpcThunk_OrbItemConvert(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)OrbItemConvert((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbItemMesGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(u32)OrbItemMesGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbItemsOn(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(BOOL)OrbItemsOn();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbMasuGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)OrbMasuGet((s32)a3);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbNameGet(RARGS)
{
    PpcRunFromPpcSync();
    const char *res_ = OrbNameGet((s32)a3);
    PpcRunToPpcSync();
    return res_ ? PPC_INTERN_MES_PTR(res_) : 0u;
}

uint32_t PpcThunk_OrbPriceGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(s32)OrbPriceGet((s32)a3, (s32)a4);
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_OrbTextCat(RARGS)
{
    uint32_t a_0 = a3;
    uint32_t a_2 = a5;
    PpcRunFromPpcSync();
    OrbTextCat((a_0 ? (char *)PpcAddrToHost(a_0) : NULL), (s32)a4, (a_2 ? (const char *)PpcAddrToHost(a_2) : NULL));
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_PPCSync(RARGS)              { return 0u; }

uint32_t PpcThunk_PSMTXConcat(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    uint32_t a_2 = a5; Mtx m_2; if (a_2) PpcReadMtx(a_2, m_2); else memset(m_2, 0, sizeof(m_2));
    PSMTXConcat(m_0, m_1, m_2);
    if (a_2) PpcWriteMtx(a_2, m_2);
    return 0u;
}

uint32_t PpcThunk_PSMTXCopy(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PSMTXCopy(m_0, m_1);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return 0u;
}

uint32_t PpcThunk_PSMTXIdentity(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    PSMTXIdentity(m_0);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXInvXpose(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    uint32_t res_ = (uint32_t)(u32)PSMTXInvXpose(m_0, m_1);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return res_;
}

uint32_t PpcThunk_PSMTXInverse(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    uint32_t res_ = (uint32_t)(u32)PSMTXInverse(m_0, m_1);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return res_;
}

uint32_t PpcThunk_PSMTXMultVec(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSMTXMultVec(m_0, (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PSMTXMultVecArray(RARGS) {
    Mtx m; Vec v, out; uint32_t i;
    PpcReadMtx(a3, m);
    for (i = 0; i < a6; i++) {
        PpcReadVec(a4 + i * 12u, &v);
        PSMTXMultVec(m, &v, &out);
        PpcWriteVec(a5 + i * 12u, &out);
    }
    return 0u;
}

uint32_t PpcThunk_PSMTXMultVecArraySR(RARGS) {
    Mtx m; Vec v, out; uint32_t i;
    PpcReadMtx(a3, m);
    for (i = 0; i < a6; i++) {
        PpcReadVec(a4 + i * 12u, &v);
        PSMTXMultVecSR(m, &v, &out);
        PpcWriteVec(a5 + i * 12u, &out);
    }
    return 0u;
}

uint32_t PpcThunk_PSMTXMultVecSR(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSMTXMultVecSR(m_0, (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PSMTXQuat(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Quaternion q_1; if (a_1) PpcReadQuat(a_1, &q_1); else memset(&q_1, 0, sizeof(q_1));
    PSMTXQuat(m_0, (a_1 ? &q_1 : NULL));
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXROMultVecArray(RARGS)
{
    uint32_t a_0 = a3; ROMtx rom_0; if (a_0) PpcReadROMtx(a_0, rom_0); else memset(rom_0, 0, sizeof(rom_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSMTXROMultVecArray(rom_0, (a_1 ? (const Vec *)&v_1 : NULL), (a_2 ? (Vec *)&v_2 : NULL), (u32)a6);
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PSMTXReorder(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; ROMtx rom_1; if (a_1) PpcReadROMtx(a_1, rom_1); else memset(rom_1, 0, sizeof(rom_1));
    PSMTXReorder(m_0, rom_1);
    if (a_1) PpcWriteROMtx(a_1, rom_1);
    return 0u;
}

uint32_t PpcThunk_PSMTXRotAxisRad(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PSMTXRotAxisRad(m_0, (a_1 ? (const Vec*)&v_1 : NULL), (float)b1);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXRotRad(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    PSMTXRotRad(m_0, (char)a4, (float)b1);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXScale(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    PSMTXScale(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXScaleApply(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PSMTXScaleApply(m_0, m_1, (float)b1, (float)b2, (float)b3);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return 0u;
}

uint32_t PpcThunk_PSMTXTrans(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    PSMTXTrans(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_PSMTXTransApply(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PSMTXTransApply(m_0, m_1, (float)b1, (float)b2, (float)b3);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return 0u;
}

uint32_t PpcThunk_PSMTXTranspose(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    uint32_t a_1 = a4; Mtx m_1; if (a_1) PpcReadMtx(a_1, m_1); else memset(m_1, 0, sizeof(m_1));
    PSMTXTranspose(m_0, m_1);
    if (a_1) PpcWriteMtx(a_1, m_1);
    return 0u;
}

uint32_t PpcThunk_PSQUATInverse(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Quaternion q_1; if (a_1) PpcReadQuat(a_1, &q_1); else memset(&q_1, 0, sizeof(q_1));
    PSQUATInverse((a_0 ? &q_0 : NULL), (a_1 ? &q_1 : NULL));
    if (a_1) PpcWriteQuat(a_1, &q_1);
    return 0u;
}

uint32_t PpcThunk_PSQUATMultiply(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Quaternion q_1; if (a_1) PpcReadQuat(a_1, &q_1); else memset(&q_1, 0, sizeof(q_1));
    uint32_t a_2 = a5; Quaternion q_2; if (a_2) PpcReadQuat(a_2, &q_2); else memset(&q_2, 0, sizeof(q_2));
    PSQUATMultiply((a_0 ? &q_0 : NULL), (a_1 ? &q_1 : NULL), (a_2 ? &q_2 : NULL));
    if (a_2) PpcWriteQuat(a_2, &q_2);
    return 0u;
}

uint32_t PpcThunk_PSQUATNormalize(RARGS)
{
    uint32_t a_0 = a3; Quaternion q_0; if (a_0) PpcReadQuat(a_0, &q_0); else memset(&q_0, 0, sizeof(q_0));
    uint32_t a_1 = a4; Quaternion q_1; if (a_1) PpcReadQuat(a_1, &q_1); else memset(&q_1, 0, sizeof(q_1));
    PSQUATNormalize((a_0 ? &q_0 : NULL), (a_1 ? &q_1 : NULL));
    if (a_1) PpcWriteQuat(a_1, &q_1);
    return 0u;
}

uint32_t PpcThunk_PSVECAdd(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSVECAdd((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PSVECCrossProduct(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSVECCrossProduct((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PSVECDistance(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    double res_ = (double)PSVECDistance((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL));
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_PSVECDotProduct(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    double res_ = (double)PSVECDotProduct((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL));
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_PSVECMag(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    double res_ = (double)PSVECMag((a_0 ? (const Vec*)&v_0 : NULL));
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_PSVECNormalize(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PSVECNormalize((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (Vec*)&v_1 : NULL));
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_PSVECScale(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    PSVECScale((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (Vec*)&v_1 : NULL), (float)b1);
    if (a_1) PpcWriteVec(a_1, &v_1);
    return 0u;
}

uint32_t PpcThunk_PSVECSquareDistance(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    double res_ = (double)PSVECSquareDistance((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL));
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_PSVECSquareMag(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    double res_ = (double)PSVECSquareMag((a_0 ? (const Vec*)&v_0 : NULL));
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_PSVECSubtract(RARGS)
{
    uint32_t a_0 = a3; Vec v_0; if (a_0) PpcReadVec(a_0, &v_0); else memset(&v_0, 0, sizeof(v_0));
    uint32_t a_1 = a4; Vec v_1; if (a_1) PpcReadVec(a_1, &v_1); else memset(&v_1, 0, sizeof(v_1));
    uint32_t a_2 = a5; Vec v_2; if (a_2) PpcReadVec(a_2, &v_2); else memset(&v_2, 0, sizeof(v_2));
    PSVECSubtract((a_0 ? (const Vec*)&v_0 : NULL), (a_1 ? (const Vec*)&v_1 : NULL), (a_2 ? (Vec*)&v_2 : NULL));
    if (a_2) PpcWriteVec(a_2, &v_2);
    return 0u;
}

uint32_t PpcThunk_PlayerFXPlay(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)PlayerFXPlay((s16)a3, (s16)a4);
    return res_;
}

uint32_t PpcThunk_SLCommonSet(RARGS)
{
    SLCommonSet();
    return 0u;
}

uint32_t PpcThunk_SLLoadBoard(RARGS)
{
    SLLoadBoard();
    return 0u;
}

uint32_t PpcThunk_SLLoadBoardStory(RARGS)
{
    SLLoadBoardStory();
    return 0u;
}

uint32_t PpcThunk_SLSave(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)SLSave();
    return res_;
}

uint32_t PpcThunk_SLSaveBoard(RARGS)
{
    SLSaveBoard();
    return 0u;
}

uint32_t PpcThunk_SLSaveBoardStory(RARGS)
{
    SLSaveBoardStory();
    return 0u;
}

uint32_t PpcThunk_SLSaveFlagGet(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)SLSaveFlagGet();
    return res_;
}

uint32_t PpcThunk_VIGetRetraceCount(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)VIGetRetraceCount();
    return res_;
}

uint32_t PpcThunk_WipeColorSet(RARGS)
{
    PpcRunFromPpcSync();
    WipeColorSet((u8)a3, (u8)a4, (u8)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_WipeCreate(RARGS)
{
    PpcRunFromPpcSync();
    WipeCreate((s16)a3, (s16)a4, (s16)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_WipeStatGet(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(u8)WipeStatGet();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk__CheckFlag(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)_CheckFlag((u32)a3);
    return res_;
}

uint32_t PpcThunk__ClearFlag(RARGS)
{
    _ClearFlag((u32)a3);
    return 0u;
}

uint32_t PpcThunk__SetFlag(RARGS)
{
    _SetFlag((u32)a3);
    return 0u;
}

uint32_t PpcThunk_abort(RARGS)   { OSReport("PPC abort() called\n"); return 0u; }

uint32_t PpcThunk_abs(RARGS)     { int32_t v = (int32_t)a3; return (uint32_t)(v < 0 ? -v : v); }

uint32_t PpcThunk_acos(RARGS)  { g_ppcRecompF1 = acos(b1); return 0u; }

uint32_t PpcThunk_asin(RARGS)  { g_ppcRecompF1 = asin(b1); return 0u; }

uint32_t PpcThunk_atan(RARGS)  { g_ppcRecompF1 = atan(b1); return 0u; }

uint32_t PpcThunk_atan2(RARGS) { g_ppcRecompF1 = atan2(b1, b2); return 0u; }

uint32_t PpcThunk_cos(RARGS)   { g_ppcRecompF1 = cos(b1); return 0u; }

uint32_t PpcThunk_espAttrReset(RARGS)
{
    espAttrReset((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_espAttrSet(RARGS)
{
    espAttrSet((s16)a3, (u16)a4);
    return 0u;
}

uint32_t PpcThunk_espBankSet(RARGS)
{
    espBankSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_espColorSet(RARGS)
{
    espColorSet((s16)a3, (u8)a4, (u8)a5, (u8)a6);
    return 0u;
}

uint32_t PpcThunk_espDispOff(RARGS)
{
    espDispOff((s16)a3);
    return 0u;
}

uint32_t PpcThunk_espDispOn(RARGS)
{
    espDispOn((s16)a3);
    return 0u;
}

uint32_t PpcThunk_espDrawNoSet(RARGS)
{
    espDrawNoSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_espEntry(RARGS)
{
    uint32_t res_ = (uint32_t)(s16)espEntry((unsigned int)a3, (s16)a4, (s16)a5);
    return res_;
}

uint32_t PpcThunk_espInit(RARGS)
{
    espInit();
    return 0u;
}

uint32_t PpcThunk_espKill(RARGS)
{
    espKill((s16)a3);
    return 0u;
}

uint32_t PpcThunk_espPosSet(RARGS)
{
    espPosSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_espPriSet(RARGS)
{
    espPriSet((s16)a3, (s16)a4);
    return 0u;
}

uint32_t PpcThunk_espScaleSet(RARGS)
{
    espScaleSet((s16)a3, (float)b1, (float)b2);
    return 0u;
}

uint32_t PpcThunk_espSpeedSet(RARGS)
{
    espSpeedSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_espTPLvlSet(RARGS)
{
    espTPLvlSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_espZRotSet(RARGS)
{
    espZRotSet((s16)a3, (float)b1);
    return 0u;
}

uint32_t PpcThunk_floor(RARGS) { g_ppcRecompF1 = floor(b1); return 0u; }

uint32_t PpcThunk_fmod(RARGS)  { g_ppcRecompF1 = (b2 != 0.0) ? fmod(b1, b2) : 0.0; return 0u; }

uint32_t PpcThunk_fn_8006DDE8(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)fn_8006DDE8((s16)a3, (float)b1);
    return res_;
}

uint32_t PpcThunk_fprintf(RARGS) {
    uint32_t gpr[8] = { a3, a4, a5, a6, a7, a8, a9, a10 };
    double   fpr[8] = { b1, b2, b3, b4, b5, b6, b7, b8 };
    char buf[1024];
    int n = PpcFormatArgs(buf, sizeof(buf), a4 ? (const char *)PpcAddrToHost(a4) : "", 2, gpr, fpr, g_ppcCallSp);
    OSReport("%s", buf);
    return (uint32_t)n;
}

uint32_t PpcThunk_frand(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)frand();
    return res_;
}

uint32_t PpcThunk_frandf(RARGS)
{
    double res_ = (double)frandf();
    g_ppcRecompF1 = res_;
    return 0u;
}

uint32_t PpcThunk_frandmod(RARGS)
{
    uint32_t res_ = (uint32_t)(u32)frandmod((u32)a3);
    return res_;
}

uint32_t PpcThunk_memcmp(RARGS)  { return (a3 && a4 && a5) ? (uint32_t)memcmp(PpcMemPtr(a3, a5), PpcMemPtr(a4, a5), a5) : 0u; }

uint32_t PpcThunk_memcpy(RARGS)  { if (a3 && a4 && a5) memcpy(PpcMemPtr(a3, a5), PpcMemPtr(a4, a5), a5); return a3; }

uint32_t PpcThunk_memmove(RARGS) { if (a3 && a4 && a5) memmove(PpcMemPtr(a3, a5), PpcMemPtr(a4, a5), a5); return a3; }

uint32_t PpcThunk_memset(RARGS)  { if (a3 && a5) memset(PpcMemPtr(a3, a5), (int)a4, a5); return a3; }

uint32_t PpcThunk_msmSeStopAll(RARGS)
{
    msmSeStopAll((BOOL)a3, (s32)a4);
    return 0u;
}

uint32_t PpcThunk_msmStreamGetStatus(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)msmStreamGetStatus((int)a3);
    return res_;
}

uint32_t PpcThunk_msmStreamPlay(RARGS) {
    MSM_STREAMPARAM p;
    memset(&p, 0, sizeof(p));
    if (a4 != 0) {
        p.flag = (s32)PpcLwz(a4 + 0u);
        p.vol  = (s8)PpcLbz(a4 + 4u);
        p.pan  = (s8)PpcLbz(a4 + 5u);
    }
    return (uint32_t)msmStreamPlay((int)a3, a4 ? &p : NULL);
}

uint32_t PpcThunk_msmStreamSetMasterVolume(RARGS)
{
    msmStreamSetMasterVolume((s32)a3);
    return 0u;
}

uint32_t PpcThunk_msmStreamSetVolume(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)msmStreamSetVolume((int)a3, (s32)a4);
    return res_;
}

uint32_t PpcThunk_msmStreamStop(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)msmStreamStop((int)a3, (s32)a4);
    return res_;
}

uint32_t PpcThunk_mtxRot(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    mtxRot(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_mtxRotCat(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    mtxRotCat(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_mtxScaleCat(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    mtxScaleCat(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_mtxTransCat(RARGS)
{
    uint32_t a_0 = a3; Mtx m_0; if (a_0) PpcReadMtx(a_0, m_0); else memset(m_0, 0, sizeof(m_0));
    mtxTransCat(m_0, (float)b1, (float)b2, (float)b3);
    if (a_0) PpcWriteMtx(a_0, m_0);
    return 0u;
}

uint32_t PpcThunk_omAddObjEx(RARGS) {
    OMOBJ *obj;
    PpcRunFromPpcSync();
    obj = omAddObjEx(PpcProcToNative(a3), (s16)a4, (u16)a5, (u16)a6, (s16)a7, a8 ? PpcOmObjCallbackBridge : NULL);
    if (obj != NULL) {
        obj->ppc_func_id = a8;
    }
    PpcRunToPpcSync();
    return PpcOmObjFromNative(obj);
}

uint32_t PpcThunk_omDelObjEx(RARGS) {
    OMOBJ *obj = PpcOmObjToNative(a4);
    omDelObjEx(PpcProcToNative(a3), obj);
    return 0u;
}

uint32_t PpcThunk_omGameSysInit(RARGS) { omGameSysInit(PpcProcToNative(a3)); return 0u; }

uint32_t PpcThunk_omGetGroupMemberListEx(RARGS) {
    OMOBJ **list = omGetGroupMemberListEx(PpcProcToNative(a3), (s16)a4);
    static uint32_t s_grpSlot = 0;
    uint32_t outAddr, i;
    if (list == NULL) return 0u;
    outAddr = PPC_ADDR_SCRATCH_RET_POOL + ((s_grpSlot++ & 7u) * 256u);
    for (i = 0; i < 63u; i++) {
        PpcStw(outAddr + i * 4u, list[i] ? PpcOmObjFromNative(list[i]) : 0u);
        if (list[i] == NULL) break;
    }
    return outAddr;
}

uint32_t PpcThunk_omInitObjMan(RARGS) {
    HUPROCESS *p;
    PpcRunFromPpcSync();
    p = omInitObjMan((s16)a3, (s32)a4);
    PpcRunToPpcSync();
    return PpcProcFromNative(p);
}

uint32_t PpcThunk_omMakeGroupEx(RARGS)
{
    PpcRunFromPpcSync();
    omMakeGroupEx(PpcProcToNative(a3), (u16)a4, (u16)a5);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omOutView(RARGS)
{
    PpcRunFromPpcSync();
    omOutView(PpcOmObjToNative(a3));
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omOutViewMulti(RARGS)
{
    PpcRunFromPpcSync();
    omOutViewMulti(PpcOmObjToNative(a3));
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omOvlCallEx(RARGS)   { PpcRunFromPpcSync(); omOvlCallEx((OMOVL)a3, (s16)a4, (s32)(u16)a5, (s32)(s16)a6); return 0u; }

uint32_t PpcThunk_omOvlGotoEx(RARGS)   { PpcRunFromPpcSync(); omOvlGotoEx((OMOVL)a3, (s16)a4, (s32)(u16)a5, (s32)(s16)a6); return 0u; }

uint32_t PpcThunk_omOvlHisChg(RARGS)
{
    PpcRunFromPpcSync();
    omOvlHisChg((s32)a3, (OMOVL)a4, (s32)a5, (s32)a6);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omOvlHisGet(RARGS) {
    omOvlHisData *h = omOvlHisGet((s32)a3);
    uint32_t outAddr = PPC_ADDR_SCRATCH_RET_POOL + 0x800u + ((a3 & 15u) * 16u);
    if (h == NULL) return 0u;
    PpcStw(outAddr + 0u, (uint32_t)h->overlay);
    PpcSth(outAddr + 4u, h->event);
    PpcSth(outAddr + 6u, (uint16_t)h->stat);
    return outAddr;
}

uint32_t PpcThunk_omOvlReturnEx(RARGS) { PpcRunFromPpcSync(); omOvlReturnEx((s16)a3, (s16)a4); return 0u; }

uint32_t PpcThunk_omPauseChk(RARGS)
{
    PpcRunFromPpcSync();
    uint32_t res_ = (uint32_t)(char)omPauseChk();
    PpcRunToPpcSync();
    return res_;
}

uint32_t PpcThunk_omResetStatBit(RARGS)
{
    PpcRunFromPpcSync();
    omResetStatBit(PpcOmObjToNative(a3), (u16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omSetRot(RARGS)
{
    PpcRunFromPpcSync();
    omSetRot(PpcOmObjToNative(a3), (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omSetSca(RARGS)
{
    PpcRunFromPpcSync();
    omSetSca(PpcOmObjToNative(a3), (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omSetStatBit(RARGS)
{
    PpcRunFromPpcSync();
    omSetStatBit(PpcOmObjToNative(a3), (u16)a4);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omSetTra(RARGS)
{
    PpcRunFromPpcSync();
    omSetTra(PpcOmObjToNative(a3), (float)b1, (float)b2, (float)b3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omSysPauseEnable(RARGS)
{
    PpcRunFromPpcSync();
    omSysPauseEnable((u8)a3);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_omVibrate(RARGS)
{
    PpcRunFromPpcSync();
    omVibrate((s16)a3, (s16)a4, (s16)a5, (s16)a6);
    PpcRunToPpcSync();
    return 0u;
}

uint32_t PpcThunk_pow(RARGS)   { g_ppcRecompF1 = pow(b1, b2); return 0u; }

uint32_t PpcThunk_print8(RARGS) {
    uint32_t gpr[8] = { a3, a4, a5, a6, a7, a8, a9, a10 };
    double   fpr[8] = { b2, b3, b4, b5, b6, b7, b8, 0.0 };
    char buf[512];
    PpcFormatArgs(buf, sizeof(buf), a5 ? (const char *)PpcAddrToHost(a5) : "", 3, gpr, fpr, g_ppcCallSp);
    return (uint32_t)(int32_t)print8((s16)a3, (s16)a4, (float)b1, "%s", buf);
}

uint32_t PpcThunk_printf(RARGS) {
    return PpcThunk_OSReport(a3, a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8);
}

uint32_t PpcThunk_rand8(RARGS)
{
    uint32_t res_ = (uint32_t)(s32)rand8();
    return res_;
}

uint32_t PpcThunk_sin(RARGS)   { g_ppcRecompF1 = sin(b1); return 0u; }

uint32_t PpcThunk_sprintf(RARGS) {
    uint32_t gpr[8] = { a3, a4, a5, a6, a7, a8, a9, a10 };
    double   fpr[8] = { b1, b2, b3, b4, b5, b6, b7, b8 };
    char buf[1024];
    int n = PpcFormatArgs(buf, sizeof(buf), a4 ? (const char *)PpcAddrToHost(a4) : "", 2, gpr, fpr, g_ppcCallSp);
    if (a3) memcpy(PpcMemPtr(a3, (uint32_t)n + 1u), buf, (size_t)n + 1u);
    return (uint32_t)n;
}

uint32_t PpcThunk_strcat(RARGS)  { if (a3 && a4) strcat((char *)PpcMemPtr(a3, 1), (const char *)PpcMemPtr(a4, 1)); return a3; }

uint32_t PpcThunk_strcmp(RARGS)  { return (a3 && a4) ? (uint32_t)strcmp((const char *)PpcMemPtr(a3, 1), (const char *)PpcMemPtr(a4, 1)) : 0u; }

uint32_t PpcThunk_strcpy(RARGS)  { if (a3 && a4) strcpy((char *)PpcMemPtr(a3, 1), (const char *)PpcMemPtr(a4, 1)); return a3; }

uint32_t PpcThunk_strlen(RARGS)  { return a3 ? (uint32_t)strlen((const char *)PpcMemPtr(a3, 1)) : 0u; }

uint32_t PpcThunk_tan(RARGS)   { g_ppcRecompF1 = tan(b1); return 0u; }

uint32_t PpcThunk_vprintf(RARGS) { if (a3) OSReport("%s", (const char *)PpcAddrToHost(a3)); return 0; }
