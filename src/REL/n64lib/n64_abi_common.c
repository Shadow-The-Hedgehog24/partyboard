/* Shared N64 Main-Segment Engine ABI & Runtime Shim Layer (MP1 / MP2 / MP3).
 *
 * Implements the common N64 engine systems mapped onto Mario Party 4 + n64lib:
 *  - Simulated N64 object manager (exact per-game omObjData structs in N64 heap)
 *  - HmfModelData[128] bi-directional sync <-> MP4 Hu3DData[mdlId]
 *  - Universal 24-character / guest / N64-skin Player Library + CharHook props
 *  - Raw ImgPack esprites in N64 heap + GBI display list translation to n64gfx.c
 *  - Standard HuSpr*, cameras (Center/CRot/CZoom + multi), GMes HUD, wipes,
 *    shared minigame flow, authentic N64 audio, C stdlib/math/matrix helpers,
 *    and clean prize/duel/board-space exit via N64OvlReturn().
 *
 * Pure 7-bit ASCII C89, MWCC 1.3.2 compatible.
 */
#include "n64mg/n64_abi.h"
static inline u16 n64_host_be16(const u8 *p) { return (u16)(((u16)p[0] << 8) | (u16)p[1]); }
static inline u32 n64_host_be32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3]; }
static inline u16 n64_to_be16(u16 v) {
#ifdef BYTESWAPPING
    return (u16)((v >> 8) | (v << 8));
#else
    return v;
#endif
}

#include "datadir_enum.h"
#include "game/audio.h"
#include "stdio.h"
#include "stdarg.h"

/* ---- Static singleton state ---- */
static N64AbiState n64AbiState;

extern s32 N64ModelDataNumQuiet(s32 n64Num);
extern void N64RecompDataApply(void);
extern void N64CamDirectPosSet(s32 cam, const Vec *eye, const Vec *up, const Vec *target);
extern float N64CharBaseScaleGet(s32 chr);
extern s32 N64GfxBgRemain(void);
extern HUPROCESS *N64ObjManGet(void);

#define N64_ABI_DATA_REC_MAX  64
#define N64_ABI_GROUP_MAX     16
#define N64_ABI_PRC_MAX       96
#define N64_ABI_PRC_N64_STACK 0x2000U
#define N64_ABI_PRC_STRUCT_SZ 0xA0U
#define N64_ABI_FX_TRACK_MAX  32
#define N64_ABI_TEXANIM_MAX   128
#define N64_ABI_ANIMBILL_MAX  64
#define N64_ABI_SUBOBJ_MAX    64

typedef struct n64_abi_anim_bill {
    u8 used;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 anim_data_id;
    ANIMDATA *anim;
    f32 base_w;
    u32 tick;
} N64AbiAnimBill;

static N64AbiAnimBill n64AbiAnimBills[N64_ABI_ANIMBILL_MAX];

typedef struct n64_abi_texanim {
    u8 used;
    u8 bank_cnt;
    u8 cur_bank;
    u8 tick_acc;
    u8 paused;
    s16 mp4_anim_id;
    s16 hmf_id;
} N64AbiTexAnim;

typedef struct n64_abi_subobj {
    u8 used;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 obj_idx;
    u32 vaddr;
    Vec last_pos;
    Vec last_mtx_pos;
    Vec last_rot;
    Vec last_sca;
} N64AbiSubObj;

static N64AbiSubObj n64AbiSubObjs[N64_ABI_SUBOBJ_MAX];
static u8 n64AbiMp2ObjStageCol[N64_ABI_OBJ_MAX][64];

typedef struct n64_abi_dyn_vtx {
    u8 used;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 obj_idx;
    u16 vtx_cnt;
    u32 orig_vaddr;
    u32 dyn_vaddr[2];
} N64AbiDynVtx;

#define N64_ABI_DYN_VTX_MAX 32
static N64AbiDynVtx n64AbiDynVtx[N64_ABI_DYN_VTX_MAX];
static void n64_abi_sync_dyn_vtx(N64AbiState *st);

typedef struct n64_abi_dyn_col {
    u8 used;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 obj_idx;
    u16 vtx_cnt;
    u32 vtx_vaddr;
} N64AbiDynCol;

#define N64_ABI_DYN_COL_MAX 16
static N64AbiDynCol n64AbiDynCols[N64_ABI_DYN_COL_MAX];
static void n64_abi_sync_dyn_vtx_color(N64AbiState *st);
static f32 n64AbiMotSpeed[N64_ABI_MOT_MAX];
static u8 n64AbiHmfCustomSpd[N64_ABI_HMF_MAX];

typedef struct n64_abi_sgrid_cap {
    u32 query_vaddr;
    u16 cap;
} N64AbiSgridCap;

static N64AbiSgridCap n64AbiSgridCaps[16];
static s32 n64AbiSgridCapCnt;

static N64AbiTexAnim n64AbiTexAnims[N64_ABI_TEXANIM_MAX];
static void n64_abi_texanim_tick(void);
static void n64_abi_texanim_kill_all(void);

typedef struct n64_abi_fx_track {
    s32 n64_se;
    s32 handle;
} N64AbiFxTrack;

static N64AbiFxTrack n64AbiFxTrack[N64_ABI_FX_TRACK_MAX];
static s32 n64AbiFxTrackNext = 0;

typedef struct n64_abi_prc {
    u8 used;
    u8 killing;
    s16 parent_idx;
    u32 func_vaddr;
    u32 dtor_vaddr;
    u32 proc_vaddr;
    u32 stack_vaddr;
    u32 stack_size;
    HUPROCESS *mp4_prc;
    N64CpuCtx cpu;
} N64AbiPrc;

static N64AbiPrc n64AbiPrcs[N64_ABI_PRC_MAX];
static N64AbiPrc *n64AbiCurPrc = NULL;
static N64CpuCtx *n64AbiMainCpu = NULL;
static u32 n64AbiMainProcVaddr = 0U;

static void n64_abi_prc_kill_all(N64AbiState *st);

typedef struct n64_abi_data_rec {
    u32 vaddr;
    s32 n64_num;
    s32 fsize;
} N64AbiDataRec;

typedef struct n64_abi_spr_anm_meta {
    s32 n64_num;
    u32 n64_vaddr;
    u32 pix0_vaddr;
    u16 w;
    u16 h;
    u16 bpp;
    u16 frames;
    u8 watch;
    u8 pad[3];
    u32 last_cksum;
} N64AbiSprAnmMeta;

typedef struct n64_abi_group {
    u16 count;
    u16 max;
    u32 objs_vaddr;
    u32 next_vaddr;
} N64AbiGroup;

typedef struct n64_abi_cam_track {
    f32 fov;
    f32 near_z;
    f32 far_z;
    f32 aspect;
    f32 vp_hw;
    f32 vp_hh;
    f32 vp_cx;
    f32 vp_cy;
    Vec eye;
    Vec up;
    Vec target;
    u8 direct;
} N64AbiCamTrack;

static N64AbiDataRec n64AbiDataRecs[N64_ABI_DATA_REC_MAX];
static N64AbiGroup n64AbiGroups[N64_ABI_GROUP_MAX];
static N64AbiCamTrack n64AbiCams[N64_CAM_MAX];
static N64AbiSprAnmMeta n64AbiSprAnmMeta[N64_ABI_SPR_GRP_MAX];
static s32 n64AbiEsprAtbNum[N64_ABI_ESPR_ANM_MAX];
static u32 n64AbiSubObjScratchVaddr;
static u32 n64AbiSprGrpScratchVaddr;
static u32 n64AbiMotTblVaddr;
static u32 n64AbiMotTblStride;
static u32 n64AbiAnimTblVaddr;
static s8 n64AbiChrToPlayer[8]; /* maps virtual N64 char id 0..7 -> MP4 player index 0..3 (-1 unused) */
static s8 n64AbiPlayerToN64Chr[4]; /* maps MP4 player index 0..3 -> unique virtual N64 char id */
static u16 n64AbiPrevDstk[4]; /* previous digital-stick + button state for edge-triggered UI input */

/* ---- IEEE-754 float <-> u32 bit conversion helpers ---- */
static f32 n64_bits_to_f32(u32 bits)
{
    N64F32Bits u;

    u.u = bits;
    return u.s;
}

static u32 n64_f32_to_bits(f32 val)
{
    N64F32Bits u;

    u.s = val;
    return u.u;
}

f32 n64_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    return n64_bits_to_f32(n64_rd32(ctx, addr));
}

void n64_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    n64_wr32(ctx, addr, n64_f32_to_bits(val));
}

u32 N64AbiArgStack32(N64CpuCtx *ctx, s32 stack_index)
{
    return n64_rd32(ctx, ctx->r[29] + (u32)(stack_index * 4));
}

f32 N64AbiArgF32(N64CpuCtx *ctx, s32 fpr_reg, s32 gpr_reg)
{
    if (fpr_reg >= 0) {
        return n64_get_f32(ctx, fpr_reg);
    }
    return n64_bits_to_f32(ctx->r[gpr_reg]);
}

N64AbiState *N64AbiStateGet(void)
{
    return &n64AbiState;
}

/* ---- Lookup helpers ---- */
static N64AbiObj *n64_abi_find_obj(N64AbiState *st, u32 obj_vaddr)
{
    s32 i;

    if (obj_vaddr == 0U) {
        return NULL;
    }
    for (i = 0; i < N64_ABI_OBJ_MAX; i++) {
        if (st->objs[i].used && st->objs[i].obj_vaddr == obj_vaddr) {
            return &st->objs[i];
        }
    }
    return NULL;
}

static s16 n64_abi_resolve_mot(N64AbiState *st, s32 mot_handle);

static s16 n64_abi_alloc_hmf_slot(N64AbiState *st)
{
    s32 i;

    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        if (!st->hmfs[i].used) {
            memset(&st->hmfs[i], 0, sizeof(N64AbiHmf));
            st->hmfs[i].used = 1;
            st->hmfs[i].player_idx = -1;
            st->hmfs[i].char_no = -1;
            st->hmfs[i].hook_char = -1;
            st->hmfs[i].hook_slot = -1;
            st->hmfs[i].mp4_mdl = -1;
            st->hmfs[i].cur_mot = -1;
            st->hmfs[i].embed_mot = -1;
            st->hmfs[i].last_ram_mot_id = 0xFFU;
            st->hmfs[i].last_ram_shift_id = 0xFFU;
            st->hmfs[i].last_ram_mot_spd = 1.0f;
            return (s16)i;
        }
    }
    return -1;
}

static void n64_abi_init_hmf_ram(N64AbiState *st, s16 hmf_id)
{
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    u32 base;

    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || st->hmf_pool_vaddr == 0U) {
        return;
    }
    lay = st->layout;
    cpu = st->cpu;
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    memset(n64_ptr(cpu, base), 0, N64_HMF_STRIDE);
    if (st->game == N64_GAME_MP1) {
        n64_wr16(cpu, base + lay->hmf_cam_off, 1U);
    } else {
        n64_wr8(cpu, base + lay->hmf_cam_off, 1U);
        n64_wr8(cpu, base + 0x02U, 0xFFU);
        n64_wr8(cpu, base + 0x04U, 0xFFU);
    }
    st->hmfs[hmf_id].last_ram_mot_id = 0xFFU;
    st->hmfs[hmf_id].last_ram_mot_flag = 0U;
    st->hmfs[hmf_id].last_ram_shift_id = 0xFFU;
    st->hmfs[hmf_id].last_ram_mot_time = 0.0f;
    st->hmfs[hmf_id].last_ram_mot_spd = 1.0f;
    n64_wr32(cpu, base + lay->hmf_attr_off, 1U);
    n64_wr_f32(cpu, base + lay->hmf_scale_off + 0U, 1.0f);
    n64_wr_f32(cpu, base + lay->hmf_scale_off + 4U, 1.0f);
    n64_wr_f32(cpu, base + lay->hmf_scale_off + 8U, 1.0f);
    n64_wr_f32(cpu, base + lay->hmf_motspeed_off, 1.0f);
    /* Point hmf->hmfPtr at a dedicated zeroed dummy HmfData block per slot so
     * N64 code inspecting internal vertex/material counts (+0x1A/+0xB0) reads 0
     * instead of aliasing the slot's own transform matrix (1.0f = 0x3F800000),
     * while still giving every HMF slot a unique non-NULL hmfPtr for reverse lookup. */
    if (st->hmf_dummy_pool_vaddr != 0U) {
        u32 dummy = st->hmf_dummy_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        memset(n64_ptr(cpu, dummy), 0, N64_HMF_STRIDE);
        if (st->hmf_sub_dummy_vaddr != 0U) {
            n64_wr32(cpu, dummy + 0x40U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x44U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x48U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x60U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x64U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x80U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x84U, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0x9CU, st->hmf_sub_dummy_vaddr);
            n64_wr32(cpu, dummy + 0xB4U, st->hmf_sub_dummy_vaddr);
        }
        n64_wr32(cpu, base + lay->hmf_ptr_off, dummy);
    } else {
        n64_wr32(cpu, base + lay->hmf_ptr_off, base);
    }
    /* Initialize MP2/MP3 local 4x4 matrix (+0x74..+0xB3) to identity */
    if (st->game != N64_GAME_MP1) {
        n64_wr_f32(cpu, base + 0x74U + 0x00U, 1.0f);
        n64_wr_f32(cpu, base + 0x74U + 0x14U, 1.0f);
        n64_wr_f32(cpu, base + 0x74U + 0x28U, 1.0f);
        n64_wr_f32(cpu, base + 0x74U + 0x3CU, 1.0f);
    }
}

static s32 n64_abi_hmf_is_aliased(N64AbiState *st, s32 hmf_id, s16 mp4_mdl)
{
    s32 k;

    if (mp4_mdl < 0) {
        return 0;
    }
    for (k = 0; k < N64_ABI_HMF_MAX; k++) {
        if (k != hmf_id && st->hmfs[k].used && st->hmfs[k].mp4_mdl == mp4_mdl) {
            return 1;
        }
    }
    return 0;
}

static s32 n64_abi_hmf_has_visible_alias(N64AbiState *st, s32 hmf_id, s16 mp4_mdl)
{
    s32 k;
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;

    if (mp4_mdl < 0 || st->hmf_pool_vaddr == 0U) {
        return 0;
    }
    lay = st->layout;
    cpu = st->cpu;
    for (k = 0; k < N64_ABI_HMF_MAX; k++) {
        if (k != hmf_id && st->hmfs[k].used && st->hmfs[k].mp4_mdl == mp4_mdl) {
            u32 obase = st->hmf_pool_vaddr + (u32)k * N64_HMF_STRIDE;
            u32 oattr = n64_rd32(cpu, obase + lay->hmf_attr_off);
            if ((oattr & 4U) == 0U) {
                return 1;
            }
        }
    }
    return 0;
}

static s16 n64_abi_hmf_to_mp4(N64AbiState *st, s32 hmf_id)
{
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return -1;
    }
    if (!st->hmfs[hmf_id].used) {
        return -1;
    }
    return st->hmfs[hmf_id].mp4_mdl;
}

static void n64_abi_insert_obj(N64AbiState *st, N64AbiObj *slot)
{
    s16 idx;
    s16 i;
    s16 prev_idx;
    N64AbiObj *o;

    idx = slot->idx;
    prev_idx = -1;
    o = NULL;
    if (st->obj_first == -1) {
        slot->prev = -1;
        slot->next = -1;
        st->obj_first = idx;
        st->obj_last = idx;
        return;
    }
    for (i = st->obj_first; i != -1; i = o->next) {
        o = &st->objs[i];
        if (o->prio <= slot->prio) {
            break;
        }
        prev_idx = i;
    }
    if (i != -1) {
        slot->prev = o->prev;
        slot->next = i;
        if (o->prev != -1) {
            st->objs[o->prev].next = idx;
        } else {
            st->obj_first = idx;
        }
        o->prev = idx;
    } else {
        slot->next = -1;
        slot->prev = prev_idx;
        st->objs[prev_idx].next = idx;
        st->obj_last = idx;
    }
}

/* ---- GBI display list translation (N64 vaddr -> host pointer for n64gfx.c) ---- */
static uintptr_t n64_abi_xlate_gbi_ptr(N64RecompCtx *mem, u32 w1)
{
    u8 *host;

    if (w1 < 0x80000000U || w1 >= 0xC0000000U) {
        return (uintptr_t)w1;
    }
    host = N64RecompTryPtr(mem, w1);
    if (host != NULL) {
        return (uintptr_t)host;
    }
    return 0U;
}

static s32 n64_abi_gbi_has_ptr(s32 ucode, u8 op)
{
    if (op == 0xFD || op == 0xFE || op == 0xFF) {
        /* G_SETTIMG, G_SETZIMG, G_SETCIMG */
        return 1;
    }
    if (ucode == N64_UCODE_F3DEX1) {
        if (op == 0x01 || op == 0x03 || op == 0x04) {
            /* F3D1: G_MTX, G_MOVEMEM, G_VTX */
            return 1;
        }
    } else {
        if (op == 0x01 || op == 0xDA || op == 0xDC) {
            /* F3D2: G_VTX, G_MTX, G_MOVEMEM */
            return 1;
        }
    }
    return 0;
}

static s32 n64_abi_gbi_seg_idx(s32 ucode, u32 w0)
{
    u8 op = (u8)(w0 >> 24);

    if (ucode == N64_UCODE_F3DEX1) {
        if (op == 0xBCU && (w0 & 0xFFU) == 0x06U) {
            return (s32)((((w0 >> 8) & 0xFFFFU) >> 2) & 15U);
        }
    } else {
        if (op == 0xDBU && ((w0 >> 16) & 0xFFU) == 0x06U) {
            return (s32)(((w0 & 0xFFFFU) >> 2) & 15U);
        }
    }
    return -1;
}

static void n64_abi_emit_gbi_span(N64AbiState *st, const N64RawGfxCmd *src, u32 max_cmds,
    s32 depth, u32 *seg_vaddr, s32 *remain)
{
    s32 ucode = st->layout->ucode;
    u8 dl_op = (ucode == N64_UCODE_F3DEX1) ? 0x06U : 0xDEU;
    u8 end_op = (ucode == N64_UCODE_F3DEX1) ? 0xB8U : 0xDFU;
    u32 i;

    for (i = 0; i < max_cmds && *remain > 0; i++) {
        u32 w0 = ((u32)((const u8 *)&src[i])[0] << 24) | ((u32)((const u8 *)&src[i])[1] << 16) | ((u32)((const u8 *)&src[i])[2] << 8) | (u32)((const u8 *)&src[i])[3];
        u32 w1 = ((u32)((const u8 *)&src[i])[4] << 24) | ((u32)((const u8 *)&src[i])[5] << 16) | ((u32)((const u8 *)&src[i])[6] << 8) | (u32)((const u8 *)&src[i])[7];
        uintptr_t out_w1 = (uintptr_t)w1;
        u8 op = (u8)(w0 >> 24);
        s32 seg;

        if (op == end_op) {
            if (depth > 0) {
                return;
            }
            continue;
        }
        if (op == dl_op) {
            u32 sub_vaddr = w1;
            u8 *sub_host;
            s32 is_branch = (s32)((w0 >> 16) & 1U);

            if (sub_vaddr < 0x10000000U) {
                u32 base = seg_vaddr[(sub_vaddr >> 24) & 15U];
                sub_vaddr = (base != 0U) ? (base + (sub_vaddr & 0x00FFFFFFU)) : 0U;
            }
            sub_host = (sub_vaddr >= 0x80000000U && sub_vaddr < 0xC0000000U)
                ? N64RecompTryPtr(st->mem, sub_vaddr) : NULL;
            if (sub_host != NULL && depth < 8) {
                n64_abi_emit_gbi_span(st, (const N64RawGfxCmd *)(const void *)sub_host,
                    2048U, depth + 1, seg_vaddr, remain);
            }
            if (is_branch) {
                return;
            }
            continue;
        }
        seg = n64_abi_gbi_seg_idx(ucode, w0);
        if (seg >= 0) {
            seg_vaddr[seg] = w1;
            out_w1 = n64_abi_xlate_gbi_ptr(st->mem, w1);
        } else if (n64_abi_gbi_has_ptr(ucode, op)) {
            out_w1 = n64_abi_xlate_gbi_ptr(st->mem, w1);
        }
        N64GfxPos->words.w0 = (uintptr_t)w0;
        N64GfxPos->words.w1 = out_w1;
        N64GfxPos++;
        (*remain)--;
    }
}

static void n64_abi_flush_gbi(N64AbiState *st)
{
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    u32 end_vaddr;
    u32 count;
    s32 remain;
    u32 seg_vaddr[16];
    const N64RawGfxCmd *src;

    lay = st->layout;
    cpu = st->cpu;
    if (lay->gfx_pos_addr == 0U || st->gbi_host == NULL || N64GfxPos == NULL) {
        return;
    }
    end_vaddr = n64_rd32(cpu, lay->gfx_pos_addr);
    if (end_vaddr <= N64_ABI_GBI_VADDR || end_vaddr > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        return;
    }
    count = (end_vaddr - N64_ABI_GBI_VADDR) >> 3;
    if (count == 0U) {
        return;
    }
    N64GfxUse();
    remain = N64GfxBgRemain();
    if (remain <= 0) {
        n64_wr32(cpu, lay->gfx_pos_addr, N64_ABI_GBI_VADDR);
        return;
    }
    memset(seg_vaddr, 0, sizeof(seg_vaddr));
    src = (const N64RawGfxCmd *)(const void *)st->gbi_host;
    n64_abi_emit_gbi_span(st, src, count, 0, seg_vaddr, &remain);
    /* Reset cursor for next tick */
    n64_wr32(cpu, lay->gfx_pos_addr, N64_ABI_GBI_VADDR);
}

static void n64_abi_sync_mot_times(N64AbiState *st)
{
    const N64AbiLayout *lay = st->layout;
    N64CpuCtx *cpu = st->cpu;
    f32 fscale;
    s32 i;

    if (st->hmf_pool_vaddr == 0U) {
        return;
    }
    fscale = N64HmfFrameScaleGet();
    if (fscale <= 0.0f) {
        fscale = 1.0f;
    }
    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        N64AbiHmf *hmf = &st->hmfs[i];
        u32 base;
        s16 shift_id;
        f32 mtime, n64_mt;

        if (!hmf->used || hmf->mp4_mdl < 0) {
            continue;
        }
        base = st->hmf_pool_vaddr + (u32)i * N64_HMF_STRIDE;
        shift_id = Hu3DMotionShiftIDGet(hmf->mp4_mdl);
        mtime = (shift_id >= 0)
            ? Hu3DMotionShiftTimeGet(hmf->mp4_mdl)
            : Hu3DMotionTimeGet(hmf->mp4_mdl);
        n64_mt = mtime / fscale;
        if (shift_id < 0 && hmf->mp4_mdl < HU3D_MODEL_MAX &&
            !(Hu3DData[hmf->mp4_mdl].motAttr & HU3D_MOTATTR_LOOP)) {
            f32 mmax = Hu3DMotionMaxTimeGet(hmf->mp4_mdl);
            if ((Hu3DData[hmf->mp4_mdl].motAttr & HU3D_MOTATTR_REV) != 0U ||
                Hu3DData[hmf->mp4_mdl].motWork.speed < 0.0f) {
                if (n64_mt <= 0.5f) {
                    n64_mt = 0.0f;
                }
            } else {
                u32 end_off = (st->game == N64_GAME_MP1) ? 0x50U : 0x48U;
                f32 mend = n64_rd_f32(cpu, base + end_off);
                if (mmax > 0.5f && mtime >= mmax - 0.5f && mend > 0.0f && n64_mt >= mend - 1.5f) {
                    n64_mt = mend;
                }
            }
            if (n64AbiMotTblVaddr != 0U && n64AbiMotTblStride != 0U &&
                mmax > 0.5f && mtime >= mmax - 0.5f &&
                !(Hu3DData[hmf->mp4_mdl].motAttr & HU3D_MOTATTR_REV) &&
                Hu3DData[hmf->mp4_mdl].motWork.speed >= 0.0f) {
                u32 mid = (st->game == N64_GAME_MP1)
                    ? n64_rd16u(cpu, base + 0x08U)
                    : n64_rd8u(cpu, base + 0x02U);
                if (mid < 256U) {
                    s16 mlen = (s16)n64_rd16s(cpu, n64AbiMotTblVaddr + mid * n64AbiMotTblStride + 0x02U);
                    if (mlen > 0 && n64_mt < (f32)mlen) {
                        n64_mt = (f32)mlen;
                    }
                }
            }
        }
        n64_wr_f32(cpu, base + lay->hmf_mottime_off, n64_mt);
        hmf->last_ram_mot_time = n64_mt;
        if (st->game != N64_GAME_MP1 && hmf->mp4_mdl < HU3D_MODEL_MAX) {
            if (shift_id >= 0) {
                f32 st_n64 = Hu3DMotionShiftTimeGet(hmf->mp4_mdl) / fscale;
                s16 s_cnt = (s16)(n64_rd16s(cpu, base + 0x0EU) + 1);
                s16 s_len = (s16)n64_rd16s(cpu, base + 0x0CU);
                if (s_len > 0 && s_cnt > s_len) {
                    s_cnt = s_len;
                }
                n64_wr_f32(cpu, base + 0x4CU, st_n64);
                n64_wr16(cpu, base + 0x0EU, (u16)s_cnt);
            } else {
                u8 sh_id = (u8)n64_rd8u(cpu, base + 0x04U);
                if (sh_id != 0xFFU) {
                    f32 sh_end = n64_rd_f32(cpu, base + 0x54U);
                    n64_wr8(cpu, base + 0x02U, sh_id);
                    n64_wr8(cpu, base + 0x04U, 0xFFU);
                    n64_wr16(cpu, base + 0x0EU, 0U);
                    if (sh_end > 0.0f) {
                        n64_wr_f32(cpu, base + 0x48U, sh_end);
                    }
                    hmf->last_ram_mot_id = sh_id;
                    hmf->last_ram_shift_id = 0xFFU;
                }
            }
        }
    }
}

/* ---- Sync MP4 state -> N64 system RAM before tick ---- */
void N64AbiSyncIn(void)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    s32 p;
    u16 prev_btn;
    u16 cur_btn;

    st = &n64AbiState;
    if (!st->initialized || st->cpu == NULL || st->layout == NULL) {
        return;
    }
    lay = st->layout;
    cpu = st->cpu;

    /* Sync N64 controllers -> sys_ram (preserve CPU AI synthetic inputs on CPU-only pads) */
    {
        u8 human_pad_mask = 0U;
        for (p = 0; p < 4; p++) {
            if (!GWPlayerCfg[p].iscom) {
                human_pad_mask |= (u8)(1U << (GWPlayerCfg[p].pad_idx & 3));
            }
        }
        for (p = 0; p < 4; p++) {
            u16 dstk_btn;
            u16 dstk_down;

            if ((human_pad_mask & (u8)(1U << p)) == 0U) {
                continue;
            }

            prev_btn = (lay->pad_btn != 0U) ? (u16)n64_rd16u(cpu, lay->pad_btn + (u32)(p * 2)) : 0;
            cur_btn = N64PadBtn[p];
            dstk_btn = cur_btn;
            if (N64PadStkY[p] > 36) {
                dstk_btn |= N64_U_JPAD;
            } else if (N64PadStkY[p] < -36) {
                dstk_btn |= N64_D_JPAD;
            }
            if (N64PadStkX[p] < -36) {
                dstk_btn |= N64_L_JPAD;
            } else if (N64PadStkX[p] > 36) {
                dstk_btn |= N64_R_JPAD;
            }
            dstk_down = (u16)(dstk_btn & ~n64AbiPrevDstk[p]);
            n64AbiPrevDstk[p] = dstk_btn;

            if (lay->pad_btn_old != 0U) {
                n64_wr16(cpu, lay->pad_btn_old + (u32)(p * 2), prev_btn);
            }
            if (lay->pad_btn != 0U) {
                n64_wr16(cpu, lay->pad_btn + (u32)(p * 2), cur_btn);
            }
            if (lay->pad_btn_down != 0U) {
                n64_wr16(cpu, lay->pad_btn_down + (u32)(p * 2), N64PadBtnDown[p]);
            }
            if (lay->pad_btn_up != 0U) {
                n64_wr16(cpu, lay->pad_btn_up + (u32)(p * 2), (u16)(prev_btn & ~cur_btn));
            }
            if (lay->pad_btn_repeat != 0U) {
                n64_wr16(cpu, lay->pad_btn_repeat + (u32)(p * 2), N64PadBtnDown[p]);
            }
            if (lay->pad_btn_dstk != 0U) {
                n64_wr16(cpu, lay->pad_btn_dstk + (u32)(p * 2), dstk_btn);
            }
            if (st->game == N64_GAME_MP2) {
                /* MP2 pad_btn_dstk_down (0x800F6098[4]): edge-triggered buttons+stick for all 6 Duels */
                n64_wr16(cpu, 0x800F6098U + (u32)(p * 2), dstk_down);
            }
            if (lay->pad_stk_x != 0U) {
                n64_wr8(cpu, lay->pad_stk_x + (u32)p, (u8)N64PadStkX[p]);
            }
            if (lay->pad_stk_y != 0U) {
                n64_wr8(cpu, lay->pad_stk_y + (u32)p, (u8)N64PadStkY[p]);
            }
        }
    }
    if (lay->pad_connected != 0U) {
        n64_wr16(cpu, lay->pad_connected, 4U);
    }

    /* Sync exit request & pause flag */
    if (lay->om_exit_req != 0U) {
        n64_wr16(cpu, lay->om_exit_req, N64ExitRequested() ? 1U : 0U);
    }
    if (lay->om_pause_flag != 0U) {
        n64_wr16(cpu, lay->om_pause_flag, 0U);
    }

    /* Reset N64 GBI display list cursor to start of ring buffer */
    if (lay->gfx_pos_addr != 0U) {
        n64_wr32(cpu, lay->gfx_pos_addr, N64_ABI_GBI_VADDR);
    }
    if (lay->gfx_active_addr != 0U) {
        n64_wr8(cpu, lay->gfx_active_addr, 1U);
    }

    /* Sync post-Hu3DMotionNext() motion times into N64 HmfModelData before objects tick */
    n64_abi_sync_mot_times(st);
}

static void n64_abi_build_lookat_f(f32 mf[4][4],
    f32 xEye, f32 yEye, f32 zEye,
    f32 xAt, f32 yAt, f32 zAt,
    f32 xUp, f32 yUp, f32 zUp)
{
    f32 xLook, yLook, zLook;
    f32 xRight, yRight, zRight;
    f32 len;

    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;
    len = (f32)sqrt((double)(xLook * xLook + yLook * yLook + zLook * zLook));
    if (len < 0.0001f) {
        xLook = 0.0f;
        yLook = 0.0f;
        zLook = 1.0f;
    } else {
        len = -1.0f / len;
        xLook *= len;
        yLook *= len;
        zLook *= len;
    }

    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = (f32)sqrt((double)(xRight * xRight + yRight * yRight + zRight * zRight));
    if (len < 0.0001f) {
        xRight = 1.0f;
        yRight = 0.0f;
        zRight = 0.0f;
    } else {
        len = 1.0f / len;
        xRight *= len;
        yRight *= len;
        zRight *= len;
    }

    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    len = (f32)sqrt((double)(xUp * xUp + yUp * yUp + zUp * zUp));
    if (len >= 0.0001f) {
        len = 1.0f / len;
        xUp *= len;
        yUp *= len;
        zUp *= len;
    }

    mf[0][0] = xRight;
    mf[1][0] = yRight;
    mf[2][0] = zRight;
    mf[3][0] = -(xEye * xRight + yEye * yRight + zEye * zRight);

    mf[0][1] = xUp;
    mf[1][1] = yUp;
    mf[2][1] = zUp;
    mf[3][1] = -(xEye * xUp + yEye * yUp + zEye * zUp);

    mf[0][2] = xLook;
    mf[1][2] = yLook;
    mf[2][2] = zLook;
    mf[3][2] = -(xEye * xLook + yEye * yLook + zEye * zLook);

    mf[0][3] = 0.0f;
    mf[1][3] = 0.0f;
    mf[2][3] = 0.0f;
    mf[3][3] = 1.0f;
}

static void n64_abi_wr_fixed_mtx(N64CpuCtx *ctx, u32 mtx_vaddr, f32 mf[4][4])
{
    s32 i, j, idx;

    if (mtx_vaddr == 0U) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            s32 fixed = (s32)(mf[i][j] * 65536.0f);
            idx = i * 4 + j;
            n64_wr16(ctx, mtx_vaddr + (u32)(idx * 2), (u16)((u32)fixed >> 16));
            n64_wr16(ctx, mtx_vaddr + 32U + (u32)(idx * 2), (u16)((u32)fixed & 0xFFFFU));
        }
    }
}

static void n64_abi_sync_cam_tbl(N64AbiState *st, s32 cam)
{
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    u32 base;
    Vec eye, up, tgt;
    f32 mf[4][4];

    if (st == NULL || st->cpu == NULL || st->layout == NULL || st->cam_pool_vaddr == 0U) {
        return;
    }
    if (cam < 0 || cam >= N64_CAM_MAX) {
        return;
    }
    lay = st->layout;
    cpu = st->cpu;
    if (lay->cam_stride == 0U) {
        return;
    }
    base = st->cam_pool_vaddr + (u32)cam * lay->cam_stride;
    if (n64AbiCams[cam].direct) {
        eye = n64AbiCams[cam].eye;
        up = n64AbiCams[cam].up;
        tgt = n64AbiCams[cam].target;
    } else {
        f32 s_rx = N64Sind(N64CRotM[cam].x);
        f32 c_rx = N64Cosd(N64CRotM[cam].x);
        f32 s_ry = N64Sind(N64CRotM[cam].y);
        f32 c_ry = N64Cosd(N64CRotM[cam].y);

        tgt = N64CenterM[cam];
        eye.x = tgt.x + s_ry * c_rx * N64CZoomM[cam];
        eye.y = tgt.y - s_rx * N64CZoomM[cam];
        eye.z = tgt.z + c_ry * c_rx * N64CZoomM[cam];
        up.x = s_ry * s_rx;
        up.y = c_rx;
        up.z = c_ry * s_rx;
        n64AbiCams[cam].eye = eye;
        n64AbiCams[cam].up = up;
        n64AbiCams[cam].target = tgt;
    }

    n64_wr_f32(cpu, base + lay->cam_eye_off + 0U, eye.x);
    n64_wr_f32(cpu, base + lay->cam_eye_off + 4U, eye.y);
    n64_wr_f32(cpu, base + lay->cam_eye_off + 8U, eye.z);
    n64_wr_f32(cpu, base + lay->cam_tgt_off + 0U, tgt.x);
    n64_wr_f32(cpu, base + lay->cam_tgt_off + 4U, tgt.y);
    n64_wr_f32(cpu, base + lay->cam_tgt_off + 8U, tgt.z);
    n64_wr_f32(cpu, base + lay->cam_up_off + 0U, up.x);
    n64_wr_f32(cpu, base + lay->cam_up_off + 4U, up.y);
    n64_wr_f32(cpu, base + lay->cam_up_off + 8U, up.z);
    n64_wr_f32(cpu, base + lay->cam_fov_off, n64AbiCams[cam].fov);
    {
        f32 nz = (n64AbiCams[cam].near_z > 0.01f) ? n64AbiCams[cam].near_z : 80.0f;
        f32 fz = (n64AbiCams[cam].far_z > nz + 1.0f) ? n64AbiCams[cam].far_z : 4000.0f;
        n64_wr_f32(cpu, base + lay->cam_fov_off + 4U, nz);
        n64_wr_f32(cpu, base + lay->cam_fov_off + 8U, fz);
    }

    /* Sync double-buffered N64 Vp struct (+0x58/+0x68 MP1/MP2, +0x60/+0x70 MP3) */
    {
        u32 vp_base = (lay->game == N64_GAME_MP3) ? 0x60U : 0x58U;
        if (vp_base + 0x20U <= lay->cam_stride) {
            s16 vsx = (s16)(n64AbiCams[cam].vp_hw * 4.0f);
            s16 vsy = (s16)(n64AbiCams[cam].vp_hh * 4.0f);
            s16 vtx = (s16)(n64AbiCams[cam].vp_cx * 4.0f);
            s16 vty = (s16)(n64AbiCams[cam].vp_cy * 4.0f);
            u32 vp_ofs;

            for (vp_ofs = vp_base; vp_ofs <= vp_base + 0x10U; vp_ofs += 0x10U) {
                n64_wr16(cpu, base + vp_ofs + 0x00U, (u16)vsx);
                n64_wr16(cpu, base + vp_ofs + 0x02U, (u16)vsy);
                n64_wr16(cpu, base + vp_ofs + 0x04U, 511U);
                n64_wr16(cpu, base + vp_ofs + 0x06U, 0U);
                n64_wr16(cpu, base + vp_ofs + 0x08U, (u16)vtx);
                n64_wr16(cpu, base + vp_ofs + 0x0AU, (u16)vty);
                n64_wr16(cpu, base + vp_ofs + 0x0CU, 511U);
                n64_wr16(cpu, base + vp_ofs + 0x0EU, 0U);
            }
        }
    }

    if (lay->cam_mtx_off != 0U) {
        if (lay->cam_mtx_off >= 0x40U) {
            f32 pmf[4][4];
            f32 fov = n64AbiCams[cam].fov;
            f32 aspect = n64AbiCams[cam].aspect;
            f32 near_z = n64AbiCams[cam].near_z;
            f32 far_z = n64AbiCams[cam].far_z;
            f32 s, c, cot, nf;
            s32 ri, ci;

            if (cam >= 0 && cam < HU3D_CAM_MAX &&
                Hu3DCamera[cam].ffar > Hu3DCamera[cam].nnear + 1.0f &&
                Hu3DCamera[cam].nnear > 0.01f) {
                near_z = Hu3DCamera[cam].nnear;
                far_z = Hu3DCamera[cam].ffar;
            }
            for (ri = 0; ri < 4; ri++) {
                for (ci = 0; ci < 4; ci++) {
                    pmf[ri][ci] = 0.0f;
                }
            }
            if (fov <= 1.0f || fov >= 179.0f) {
                fov = 60.0f;
            }
            if (aspect <= 0.01f) {
                aspect = 4.0f / 3.0f;
            }
            if (near_z <= 0.01f) {
                near_z = 80.0f;
            }
            if (far_z <= near_z + 1.0f) {
                far_z = 4000.0f;
            }
            s = N64Sind(fov * 0.5f);
            c = N64Cosd(fov * 0.5f);
            cot = (s != 0.0f) ? (c / s) : 1.0f;
            nf = near_z - far_z;
            pmf[0][0] = cot / aspect;
            pmf[1][1] = cot;
            pmf[2][2] = (near_z + far_z) / nf;
            pmf[2][3] = -1.0f;
            pmf[3][2] = (2.0f * near_z * far_z) / nf;
            n64_abi_wr_fixed_mtx(cpu, base + lay->cam_mtx_off - 0x40U, pmf);
            if (lay->cam_mtx_off + 0x80U <= lay->cam_stride) {
                n64_abi_wr_fixed_mtx(cpu, base + lay->cam_mtx_off + 0x40U, pmf);
            }
        }
        n64_abi_build_lookat_f(mf, eye.x, eye.y, eye.z, tgt.x, tgt.y, tgt.z, up.x, up.y, up.z);
        n64_abi_wr_fixed_mtx(cpu, base + lay->cam_mtx_off, mf);
        if (lay->cam_mtx_off + 0xC0U <= lay->cam_stride) {
            n64_abi_wr_fixed_mtx(cpu, base + lay->cam_mtx_off + 0x80U, mf);
        }
    }
}

static void n64_abi_sync_watched_sprites(N64AbiState *st)
{
    s32 i;
    s32 any_updated = 0;

    if (st == NULL || st->cpu == NULL) {
        return;
    }
    for (i = 0; i < st->spr_anm_cnt; i++) {
        N64AbiSprAnmMeta *meta = &n64AbiSprAnmMeta[i];
        ANIMDATA *anim = st->spr_anms[i];
        u8 *src_bytes;
        u16 *dst_px;
        u16 fmt;
        u32 k;
        u32 cksum;
        u32 w, h, pw, ph, tiles_x, x, y;

        if (!meta->watch || meta->pix0_vaddr == 0U || anim == NULL) {
            continue;
        }
        fmt = meta->bpp & 0xFFU;
        if (fmt != 16U && fmt != 8U && fmt != 4U) {
            continue;
        }
        if (anim->bmpNum <= 0 || anim->bmp == NULL || anim->bmp[0].data == NULL) {
            continue;
        }
        if ((anim->bmp[0].dataFmt & ANIM_BMP_FMTMASK) != ANIM_BMP_RGB5A3) {
            continue;
        }
        w = (u32)meta->w;
        h = (u32)meta->h;
        pw = (w + 3U) & ~3U;
        ph = (h + 3U) & ~3U;
        if (w == 0U || h == 0U ||
            ((s16)w != anim->bmp[0].sizeX && (s16)pw != anim->bmp[0].sizeX) ||
            ((s16)h != anim->bmp[0].sizeY && (s16)ph != anim->bmp[0].sizeY)) {
            continue;
        }
        src_bytes = N64RecompTryPtr(st->mem, meta->pix0_vaddr);
        if (src_bytes == NULL) {
            continue;
        }
        dst_px = (u16 *)anim->bmp[0].data;
        tiles_x = ((u32)anim->bmp[0].sizeX + 3U) >> 2;
        if (fmt == 16U) {
            const u16 *src_px = (const u16 *)(const void *)src_bytes;
            u32 total_px = w * h;
            cksum = 0U;
            for (k = 0U; k < total_px; k++) {
                cksum = ((cksum << 5) - cksum) ^ (u32)src_px[k];
            }
            if (cksum == meta->last_cksum) {
                continue;
            }
            meta->last_cksum = cksum;
            for (y = 0U; y < h; y++) {
                u32 ty = y >> 2;
                u32 iy = (y & 3U) << 2;
                const u16 *row = src_px + y * w;
                for (x = 0U; x < w; x++) {
                    u16 p = row[x];
                    u32 tile_idx = ty * tiles_x + (x >> 2);
                    u16 gx_px = (p & 1U) ? (u16)(0x8000U | (p >> 1)) : 0U;
                    dst_px[(tile_idx << 4) + iy + (x & 3U)] = gx_px;
                }
            }
        } else {
            u32 pal_vaddr = (meta->n64_vaddr != 0U) ? n64_rd32(st->cpu, meta->n64_vaddr + 0x0CU) : 0U;
            const u16 *pal_px = (pal_vaddr != 0U) ? (const u16 *)(const void *)N64RecompTryPtr(st->mem, pal_vaddr) : NULL;
            u32 row_bytes = (fmt == 8U) ? w : ((w + 1U) >> 1);
            u32 total_bytes = row_bytes * h;
            u32 pal_cnt = (fmt == 8U) ? 256U : 16U;
            if (pal_px == NULL) {
                continue;
            }
            cksum = 0U;
            for (k = 0U; k < total_bytes; k++) {
                cksum = ((cksum << 5) - cksum) ^ (u32)src_bytes[k];
            }
            for (k = 0U; k < pal_cnt; k++) {
                cksum = ((cksum << 5) - cksum) ^ (u32)pal_px[k];
            }
            if (cksum == meta->last_cksum) {
                continue;
            }
            meta->last_cksum = cksum;
            for (y = 0U; y < h; y++) {
                u32 ty = y >> 2;
                u32 iy = (y & 3U) << 2;
                const u8 *row = src_bytes + y * row_bytes;
                for (x = 0U; x < w; x++) {
                    u8 idx = (fmt == 8U) ? row[x] : ((x & 1U) ? (row[x >> 1] & 0x0FU) : (row[x >> 1] >> 4));
                    u16 p = pal_px[idx];
                    u32 tile_idx = ty * tiles_x + (x >> 2);
                    u16 gx_px = (p & 1U) ? (u16)(0x8000U | (p >> 1)) : 0U;
                    dst_px[(tile_idx << 4) + iy + (x & 3U)] = gx_px;
                }
            }
        }
        /* Salt bytes 0..7 (always hashed by Dolphin Fast Texture Cache GetHash64)
         * so small edits between sampled cache blocks are visible immediately. */
        {
            u8 gen = (u8)(meta->pad[0] + 1U);
            u32 sk;
            meta->pad[0] = gen;
            for (sk = 0U; sk < 4U; sk++) {
                u16 px = dst_px[sk];
                if ((px & 0xF000U) == 0U) {
                    dst_px[sk] = (u16)((gen + sk) & 0x0FFFU);
                } else {
                    dst_px[sk] = (u16)((px & 0xFFDEU) |
                        (((gen >> sk) & 1U) ? 1U : 0U) |
                        (((gen >> (sk + 4U)) & 1U) ? 0x20U : 0U));
                }
            }
        }
        DCFlushRange(anim->bmp[0].data, anim->bmp[0].dataSize);
        any_updated = 1;
    }
    if (any_updated) {
        GXInvalidateTexAll();
    }
}

/* ---- Sync N64 system RAM -> MP4 engine after tick ---- */
static f32 n64_m250_char_scale(s32 chr)
{
    s16 guest = CharGuestGet((s16)chr);

    if (CharGuestIsPangoro((s16)chr)) {
        return 0.52f;
    }
    if (CharGuestIsLancelot((s16)chr) || CharGuestIsShadow((s16)chr)) {
        return 0.76f;
    }
    if (guest == CHAR_GUEST_BOWSER) {
        return 0.62f;
    }
    if (guest == CHAR_GUEST_BIRDO) {
        return 0.66f;
    }
    if (guest != CHAR_GUEST_NONE) {
        return 0.88f;
    }
    switch (chr) {
    case 1: return 0.82f; /* Luigi */
    case 2: return 0.68f; /* Peach */
    case 3: return 0.80f; /* Yoshi */
    case 4: return 0.74f; /* Wario */
    case 5: return 0.46f; /* DK */
    case 6: return 0.70f; /* Daisy */
    case 7: return 0.56f; /* Waluigi */
    default: return 0.88f;
    }
}

/* Compute Sneak 'n' Snore (m250) barrel hide factor [0..1] and parent player HMF transform. */
static f32 n64_m250_player_hide_info(N64AbiState *st, N64CpuCtx *cpu, s32 char_no, f32 fscale,
                                     f32 *opx, f32 *opy, f32 *opz,
                                     f32 *orx, f32 *ory, f32 *orz,
                                     f32 *osx, f32 *osy, f32 *osz)
{
    const N64AbiLayout *lay = st->layout;
    s32 p_idx = -1;
    s32 j;
    u32 pobj, work;
    f32 hide_t = 0.0f;

    if (opx != NULL) *opx = 0.0f;
    if (opy != NULL) *opy = 0.0f;
    if (opz != NULL) *opz = 0.0f;
    if (orx != NULL) *orx = 0.0f;
    if (ory != NULL) *ory = 0.0f;
    if (orz != NULL) *orz = 0.0f;
    if (osx != NULL) *osx = 1.0f;
    if (osy != NULL) *osy = 1.0f;
    if (osz != NULL) *osz = 1.0f;

    for (j = 0; j < 4; j++) {
        if ((s32)GWPlayerCfg[j].character == char_no) {
            p_idx = j;
            break;
        }
    }
    for (j = 0; j < N64_ABI_HMF_MAX; j++) {
        if (st->hmfs[j].used && st->hmfs[j].is_char && (s32)st->hmfs[j].char_no == char_no &&
            st->hmfs[j].mp4_mdl >= 0) {
            u32 pbase = st->hmf_pool_vaddr + (u32)j * N64_HMF_STRIDE;
            if (opx != NULL) *opx = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 0U);
            if (opy != NULL) *opy = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 4U);
            if (opz != NULL) *opz = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 8U);
            if (orx != NULL) *orx = n64_rd_f32(cpu, pbase + lay->hmf_rot_off + 0U);
            if (ory != NULL) *ory = n64_rd_f32(cpu, pbase + lay->hmf_rot_off + 4U);
            if (orz != NULL) *orz = n64_rd_f32(cpu, pbase + lay->hmf_rot_off + 8U);
            if (osx != NULL) *osx = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 0U);
            if (osy != NULL) *osy = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 4U);
            if (osz != NULL) *osz = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 8U);
            if (p_idx >= 0 && lay->player_objs_addr != 0U) {
                u8 moved = (u8)n64_rd8u(cpu, 0x80108394U + (u32)p_idx);
                pobj = n64_rd32(cpu, lay->player_objs_addr + (u32)p_idx * 4U);
                if (moved != 0U && pobj != 0U && (n64_rd8u(cpu, pobj + 0x4CU) & 6U) == 0U) {
                    work = n64_rd32(cpu, pobj + 0x50U);
                    if (work != 0U && (n64_rd16u(cpu, work + 0xDAU) & 0x3FFFU) == 0U) {
                        f32 mt = Hu3DMotionTimeGet(st->hmfs[j].mp4_mdl) / fscale;
                        hide_t = mt / 36.0f;
                        if (hide_t < 0.0f) hide_t = 0.0f;
                        if (hide_t > 1.0f) hide_t = 1.0f;
                    }
                }
            }
            break;
        }
    }
    return hide_t;
}

static s16 n64_abi_resolve_ram_mot(N64AbiState *st, const N64AbiHmf *dst_hmf, u8 ram_id)
{
    s32 h = (s32)ram_id;

    if (ram_id == 0xFFU) {
        return -1;
    }
    if (h >= N64_ABI_HMF_MAX && h < N64_ABI_HMF_MAX + st->mot_count) {
        s16 m = st->mot_ids[h - N64_ABI_HMF_MAX];
        if (m >= 0 && m < HU3D_MOTION_MAX &&
            !(dst_hmf->is_char && Hu3DMotion[m].hsf != NULL && Hu3DMotion[m].hsf->objectNum > 0)) {
            return m;
        }
        return -1;
    }
    if (h >= 0 && h < N64_ABI_HMF_MAX && st->hmfs[h].used) {
        if (dst_hmf->is_char && !st->hmfs[h].is_char) {
            return -1;
        }
        if (st->hmfs[h].embed_mot >= 0) {
            return st->hmfs[h].embed_mot;
        }
        if (st->hmfs[h].mp4_mdl < 0 && st->hmfs[h].cur_mot >= 0) {
            return st->hmfs[h].cur_mot;
        }
    }
    return -1;
}

void N64AbiSyncOut(void)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    s32 i;

    st = &n64AbiState;
    if (!st->initialized || st->cpu == NULL || st->layout == NULL) {
        return;
    }
    lay = st->layout;
    cpu = st->cpu;

    /* 1. Sync cameras from N64 sys_ram -> N64CenterM / N64CRotM / N64CZoomM */
    if (st->cam_multi_used && lay->cam_center_m != 0U && lay->cam_rot_m != 0U && lay->cam_zoom_m != 0U) {
        for (i = 0; i < N64_CAM_MAX; i++) {
            f32 cx, cy, cz, rx, ry, rz, zm;
            if (!N64CamUsed(i)) {
                continue;
            }
            cx = n64_rd_f32(cpu, lay->cam_center_m + (u32)(i * 12) + 0U);
            cy = n64_rd_f32(cpu, lay->cam_center_m + (u32)(i * 12) + 4U);
            cz = n64_rd_f32(cpu, lay->cam_center_m + (u32)(i * 12) + 8U);
            rx = n64_rd_f32(cpu, lay->cam_rot_m + (u32)(i * 12) + 0U);
            ry = n64_rd_f32(cpu, lay->cam_rot_m + (u32)(i * 12) + 4U);
            rz = n64_rd_f32(cpu, lay->cam_rot_m + (u32)(i * 12) + 8U);
            zm = n64_rd_f32(cpu, lay->cam_zoom_m + (u32)(i * 4));
            if (n64AbiCams[i].direct &&
                (cx != N64CenterM[i].x || cy != N64CenterM[i].y || cz != N64CenterM[i].z ||
                 rx != N64CRotM[i].x || ry != N64CRotM[i].y || rz != N64CRotM[i].z ||
                 zm != N64CZoomM[i])) {
                n64AbiCams[i].direct = 0;
            }
            N64CenterM[i].x = cx;
            N64CenterM[i].y = cy;
            N64CenterM[i].z = cz;
            N64CRotM[i].x = rx;
            N64CRotM[i].y = ry;
            N64CRotM[i].z = rz;
            N64CZoomM[i] = zm;
            if (st->cam_pool_vaddr != 0U && lay->cam_stride != 0U) {
                f32 ram_fov = n64_rd_f32(cpu, st->cam_pool_vaddr + (u32)i * lay->cam_stride + lay->cam_fov_off);
                if (ram_fov > 1.0f && ram_fov < 179.0f && ram_fov != n64AbiCams[i].fov) {
                    n64AbiCams[i].fov = ram_fov;
                    N64CamPerspectiveSet(i, ram_fov, n64AbiCams[i].near_z, n64AbiCams[i].far_z);
                }
            }
            n64_abi_sync_cam_tbl(st, i);
        }
    } else if (lay->cam_center != 0U && lay->cam_rot != 0U && lay->cam_zoom != 0U) {
        N64Center.x = n64_rd_f32(cpu, lay->cam_center + 0U);
        N64Center.y = n64_rd_f32(cpu, lay->cam_center + 4U);
        N64Center.z = n64_rd_f32(cpu, lay->cam_center + 8U);
        N64CRot.x = n64_rd_f32(cpu, lay->cam_rot + 0U);
        N64CRot.y = n64_rd_f32(cpu, lay->cam_rot + 4U);
        N64CRot.z = n64_rd_f32(cpu, lay->cam_rot + 8U);
        N64CZoom = n64_rd_f32(cpu, lay->cam_zoom);
        if (st->cam_pool_vaddr != 0U && lay->cam_stride != 0U) {
            f32 ram_fov = n64_rd_f32(cpu, st->cam_pool_vaddr + lay->cam_fov_off);
            if (ram_fov > 1.0f && ram_fov < 179.0f && ram_fov != n64AbiCams[0].fov) {
                n64AbiCams[0].fov = ram_fov;
                N64CamPerspectiveSet(0, ram_fov, n64AbiCams[0].near_z, n64AbiCams[0].far_z);
            }
        }
        n64_abi_sync_cam_tbl(st, 0);
    }

    /* 2. Sync HmfModelData[i] pos/rot/scale/attr -> real MP4 Hu3DData[mp4_mdl] */
    if (st->hmf_pool_vaddr != 0U) {
        f32 fscale = N64HmfFrameScaleGet();
        if (fscale <= 0.0f) {
            fscale = 1.0f;
        }
        for (i = 0; i < N64_ABI_HMF_MAX; i++) {
            N64AbiHmf *hmf = &st->hmfs[i];
            u32 base;
            u32 attr;
            s32 suppressed;
            f32 px, py, pz, rx, ry, rz, sx, sy, sz;

            if (!hmf->used || hmf->mp4_mdl < 0) {
                continue;
            }
            base = st->hmf_pool_vaddr + (u32)i * N64_HMF_STRIDE;
            attr = n64_rd32(cpu, base + lay->hmf_attr_off);
            /* If this slot is hidden (DISPOFF) and another active HMF slot sharing
             * the same MP4 character model is visible, do not overwrite the live
             * model's transform or hide it. */
            suppressed = ((attr & 4U) != 0U &&
                n64_abi_hmf_has_visible_alias(st, i, hmf->mp4_mdl));
            if (!suppressed) {
                s32 hooked = (hmf->hook_char >= 0) ||
                    (hmf->mp4_mdl < HU3D_MODEL_MAX &&
                     (Hu3DData[hmf->mp4_mdl].attr & HU3D_ATTR_HOOK) != 0U);
                sx = n64_rd_f32(cpu, base + lay->hmf_scale_off + 0U);
                sy = n64_rd_f32(cpu, base + lay->hmf_scale_off + 4U);
                sz = n64_rd_f32(cpu, base + lay->hmf_scale_off + 8U);
                if (!hooked) {
                    px = n64_rd_f32(cpu, base + lay->hmf_pos_off + 0U);
                    py = n64_rd_f32(cpu, base + lay->hmf_pos_off + 4U);
                    pz = n64_rd_f32(cpu, base + lay->hmf_pos_off + 8U);
                    rx = n64_rd_f32(cpu, base + lay->hmf_rot_off + 0U);
                    ry = n64_rd_f32(cpu, base + lay->hmf_rot_off + 4U);
                    rz = n64_rd_f32(cpu, base + lay->hmf_rot_off + 8U);
                    Hu3DModelPosSet(hmf->mp4_mdl, px, py, pz);
                    Hu3DModelRotSet(hmf->mp4_mdl, rx, ry, rz);
                }
                if (hmf->is_char) {
                    f32 bs = N64CharBaseScaleGet((s32)hmf->char_no);
                    if (st->game == N64_GAME_MP2 && st->ovl_id == 45 &&
                        hmf->mp4_mdl < HU3D_MODEL_MAX && Hu3DData[hmf->mp4_mdl].motIdOvl >= 0 &&
                        (n64_rd8u(cpu, base + 0x07U) & 2U) != 0U) {
                        Hu3DModelAttrSet(hmf->mp4_mdl, HU3D_MOTATTR_OVL_LOOP);
                    }
                    if (st->game == N64_GAME_MP2 && st->ovl_id == 50) {
                        f32 ht = n64_m250_player_hide_info(st, cpu, (s32)hmf->char_no, fscale,
                            NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
                        f32 cs = bs * n64_m250_char_scale((s32)hmf->char_no);
                        f32 xz = cs * (0.82f - 0.44f * ht);
                        f32 yy = cs * (0.96f - 0.56f * ht);
                        Hu3DModelScaleSet(hmf->mp4_mdl, sx * xz, sy * yy, sz * xz);
                    } else {
                        Hu3DModelScaleSet(hmf->mp4_mdl, sx * bs, sy * bs, sz * bs);
                    }
                } else if (st->game == N64_GAME_MP2 && st->ovl_id == 50 &&
                           hmf->hook_char >= 0 && hmf->hook_slot == CHAR_HOOK_BODY) {
                    f32 ppx, ppy, ppz, prx, pry, prz, psx, psy, psz;
                    f32 ht = n64_m250_player_hide_info(st, cpu, (s32)hmf->hook_char, fscale,
                        &ppx, &ppy, &ppz, &prx, &pry, &prz, &psx, &psy, &psz);
                    f32 bar_y = ppy + (52.0f - 12.5f * ht) * psy;
                    Hu3DModelPosSet(hmf->mp4_mdl, ppx, bar_y, ppz);
                    Hu3DModelRotSet(hmf->mp4_mdl, prx, pry, prz);
                    Hu3DModelScaleSet(hmf->mp4_mdl, psx, psy, psz);
                } else if (st->game == N64_GAME_MP2 && st->ovl_id == 45 &&
                           hmf->hook_char >= 0 && hmf->hook_slot == CHAR_HOOK_BODY) {
                    s32 pi;
                    for (pi = 0; pi < N64_ABI_HMF_MAX; pi++) {
                        if (st->hmfs[pi].used && st->hmfs[pi].is_char &&
                            st->hmfs[pi].char_no == hmf->hook_char) {
                            u32 pbase = st->hmf_pool_vaddr + (u32)pi * N64_HMF_STRIDE;
                            f32 ppx = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 0U);
                            f32 ppy = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 4U);
                            f32 ppz = n64_rd_f32(cpu, pbase + lay->hmf_pos_off + 8U);
                            f32 pry = n64_rd_f32(cpu, pbase + lay->hmf_rot_off + 4U);
                            f32 psx = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 0U);
                            f32 psy = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 4U);
                            f32 psz = n64_rd_f32(cpu, pbase + lay->hmf_scale_off + 8U);
                            f32 fx = N64Sind(pry);
                            f32 fz = N64Cosd(pry);
                            f32 by = ppy + 52.0f * psy;
                            f32 end_scl = 1.0f;
                            s16 pmdl = st->hmfs[pi].mp4_mdl;
                            if (pmdl >= 0 && pmdl < HU3D_MODEL_MAX &&
                                Hu3DData[pmdl].motIdOvl >= 0) {
                                Vec lh, rh;
                                if (CharHookPosGet((s32)hmf->hook_char, CHAR_HOOK_HAND_L, &lh) &&
                                    CharHookPosGet((s32)hmf->hook_char, CHAR_HOOK_HAND_R, &rh)) {
                                    by = 0.5f * (lh.y + rh.y) - 26.0f;
                                    if (by < ppy + 42.0f) {
                                        by = ppy + 42.0f;
                                    } else if (by > ppy + 110.0f) {
                                        by = ppy + 110.0f;
                                    }
                                }
                            }
                            if (n64_rd16u(cpu, 0x801076ACU) == 4U) {
                                f32 es = n64_rd_f32(cpu, 0x801076A4U);
                                if (es >= 0.05f && es <= 1.0f) {
                                    end_scl = es;
                                }
                            }
                            Hu3DModelPosSet(hmf->mp4_mdl, ppx + fx * 42.0f * psx, by, ppz + fz * 42.0f * psz);
                            Hu3DModelRotSet(hmf->mp4_mdl, 0.0f, pry, 0.0f);
                            Hu3DModelScaleSet(hmf->mp4_mdl, sx * end_scl, sy * end_scl, sz * end_scl);
                            break;
                        }
                    }
                } else {
                    Hu3DModelScaleSet(hmf->mp4_mdl, sx, sy, sz);
                }
                /* Sync custom local 4x4 matrix (+0x7C MP1, +0x74 MP2/MP3; row-vector -> GX 3x4) */
                if (hmf->mp4_mdl < HU3D_MODEL_MAX) {
                    u32 mtx_off = (st->game == N64_GAME_MP1) ? 0x7CU : 0x74U;
                    f32 m00 = n64_rd_f32(cpu, base + mtx_off + 0x00U);
                    f32 m01 = n64_rd_f32(cpu, base + mtx_off + 0x04U);
                    f32 m02 = n64_rd_f32(cpu, base + mtx_off + 0x08U);
                    f32 m10 = n64_rd_f32(cpu, base + mtx_off + 0x10U);
                    f32 m11 = n64_rd_f32(cpu, base + mtx_off + 0x14U);
                    f32 m12 = n64_rd_f32(cpu, base + mtx_off + 0x18U);
                    f32 m20 = n64_rd_f32(cpu, base + mtx_off + 0x20U);
                    f32 m21 = n64_rd_f32(cpu, base + mtx_off + 0x24U);
                    f32 m22 = n64_rd_f32(cpu, base + mtx_off + 0x28U);
                    if (m00 != 0.0f || m01 != 0.0f || m02 != 0.0f ||
                        m10 != 0.0f || m11 != 0.0f || m12 != 0.0f ||
                        m20 != 0.0f || m21 != 0.0f || m22 != 0.0f) {
                        f32 m30 = n64_rd_f32(cpu, base + mtx_off + 0x30U);
                        f32 m31 = n64_rd_f32(cpu, base + mtx_off + 0x34U);
                        f32 m32 = n64_rd_f32(cpu, base + mtx_off + 0x38U);
                        Hu3DData[hmf->mp4_mdl].mtx[0][0] = m00;
                        Hu3DData[hmf->mp4_mdl].mtx[0][1] = m10;
                        Hu3DData[hmf->mp4_mdl].mtx[0][2] = m20;
                        Hu3DData[hmf->mp4_mdl].mtx[0][3] = m30;
                        Hu3DData[hmf->mp4_mdl].mtx[1][0] = m01;
                        Hu3DData[hmf->mp4_mdl].mtx[1][1] = m11;
                        Hu3DData[hmf->mp4_mdl].mtx[1][2] = m21;
                        Hu3DData[hmf->mp4_mdl].mtx[1][3] = m31;
                        Hu3DData[hmf->mp4_mdl].mtx[2][0] = m02;
                        Hu3DData[hmf->mp4_mdl].mtx[2][1] = m12;
                        Hu3DData[hmf->mp4_mdl].mtx[2][2] = m22;
                        Hu3DData[hmf->mp4_mdl].mtx[2][3] = m32;
                    } else {
                        Hu3DData[hmf->mp4_mdl].mtx[0][0] = 1.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[0][1] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[0][2] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[0][3] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[1][0] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[1][1] = 1.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[1][2] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[1][3] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[2][0] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[2][1] = 0.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[2][2] = 1.0f;
                        Hu3DData[hmf->mp4_mdl].mtx[2][3] = 0.0f;
                    }
                }
            }
            /* Sync direct-RAM motion edits (MP2/MP3) -> MP4, or MP1 live motTime -> RAM */
            if (st->game != N64_GAME_MP1 && hmf->mp4_mdl >= 0 && hmf->mp4_mdl < HU3D_MODEL_MAX) {
                u8 ram_mid = (u8)n64_rd8u(cpu, base + 0x02U);
                u8 ram_mfl = (u8)n64_rd8u(cpu, base + 0x03U);
                u8 ram_sid = (u8)n64_rd8u(cpu, base + 0x04U);
                f32 ram_mt = n64_rd_f32(cpu, base + lay->hmf_mottime_off);
                f32 ram_spd = n64_rd_f32(cpu, base + lay->hmf_motspeed_off);
                s32 mid_chg = (ram_mid != hmf->last_ram_mot_id);
                s32 fl_chg = (ram_mfl != hmf->last_ram_mot_flag);
                s32 spd_chg = (ram_spd != hmf->last_ram_mot_spd);
                s32 mt_chg = (ram_mt != hmf->last_ram_mot_time);
                s32 sid_chg = (ram_sid != hmf->last_ram_shift_id);

                if (mid_chg && ram_mid != 0xFFU && !suppressed) {
                    s16 mot_id = n64_abi_resolve_ram_mot(st, hmf, ram_mid);
                    if (mot_id >= 0) {
                        N64HmfMotionSet(hmf->mp4_mdl, mot_id);
                        hmf->cur_mot = mot_id;
                    }
                }
                if ((mid_chg || fl_chg || spd_chg) && !suppressed) {
                    if (!hmf->is_char || n64_abi_resolve_ram_mot(st, hmf, ram_mid) >= 0) {
                        f32 eff_spd = ram_spd;
                        if (st->game == N64_GAME_MP2 && st->ovl_id == 43 && !hmf->is_char) {
                            eff_spd *= fscale;
                        }
                        N64HmfMotionFlagSet(hmf->mp4_mdl, 7, (s32)(ram_mfl & 7U));
                        Hu3DMotionSpeedSet(hmf->mp4_mdl, eff_spd);
                        if (Hu3DData[hmf->mp4_mdl].motIdShift != -1) {
                            Hu3DMotionShiftSpeedSet(hmf->mp4_mdl, eff_spd);
                        }
                    }
                }
                if ((mid_chg || mt_chg) && !suppressed) {
                    if (!hmf->is_char || n64_abi_resolve_ram_mot(st, hmf, ram_mid) >= 0) {
                        N64HmfMotionTimeSet(hmf->mp4_mdl, ram_mt);
                    }
                }
                if (sid_chg && ram_sid != 0xFFU && !suppressed) {
                    s16 smot = n64_abi_resolve_ram_mot(st, hmf, ram_sid);
                    if (smot >= 0) {
                        s32 s_len = (s32)(s16)n64_rd16s(cpu, base + 0x0CU);
                        s32 s_t = (s32)(s16)n64_rd16s(cpu, base + 0x0EU);
                        s32 s_start = (s32)n64_rd_f32(cpu, base + 0x4CU);
                        s32 s_fl = (s32)(n64_rd8u(cpu, base + 0x05U) & 7U);
                        s32 rem = s_len - s_t;
                        if (rem < 1) {
                            rem = 1;
                        }
                        N64HmfMotionShift(hmf->mp4_mdl, smot, s_start, rem, s_fl);
                    }
                }
                hmf->last_ram_mot_id = ram_mid;
                hmf->last_ram_mot_flag = ram_mfl;
                hmf->last_ram_shift_id = ram_sid;
                hmf->last_ram_mot_time = ram_mt;
                hmf->last_ram_mot_spd = ram_spd;
            } else {
                f32 ram_mt = n64_rd_f32(cpu, base + lay->hmf_mottime_off);
                f32 ram_spd = n64_rd_f32(cpu, base + lay->hmf_motspeed_off);
                if (ram_spd != hmf->last_ram_mot_spd && !suppressed &&
                    hmf->mp4_mdl >= 0 && hmf->mp4_mdl < HU3D_MODEL_MAX) {
                    Hu3DMotionSpeedSet(hmf->mp4_mdl, ram_spd);
                    if (Hu3DData[hmf->mp4_mdl].motIdShift != -1) {
                        Hu3DMotionShiftSpeedSet(hmf->mp4_mdl, ram_spd);
                    }
                    hmf->last_ram_mot_spd = ram_spd;
                }
                if (ram_mt != hmf->last_ram_mot_time && !suppressed &&
                    hmf->mp4_mdl >= 0 && hmf->mp4_mdl < HU3D_MODEL_MAX) {
                    N64HmfMotionTimeSet(hmf->mp4_mdl, ram_mt);
                    hmf->last_ram_mot_time = ram_mt;
                } else {
                    s16 shift_id = Hu3DMotionShiftIDGet(hmf->mp4_mdl);
                    f32 mtime = (shift_id >= 0)
                        ? Hu3DMotionShiftTimeGet(hmf->mp4_mdl)
                        : Hu3DMotionTimeGet(hmf->mp4_mdl);
                    f32 n64_mt = mtime / fscale;
                    if (shift_id < 0 && hmf->mp4_mdl >= 0 && hmf->mp4_mdl < HU3D_MODEL_MAX &&
                        !(Hu3DData[hmf->mp4_mdl].motAttr & HU3D_MOTATTR_LOOP)) {
                        if ((Hu3DData[hmf->mp4_mdl].motAttr & HU3D_MOTATTR_REV) != 0U ||
                            Hu3DData[hmf->mp4_mdl].motWork.speed < 0.0f) {
                            if (n64_mt <= 0.5f) {
                                n64_mt = 0.0f;
                            }
                        } else if (n64AbiMotTblVaddr != 0U && n64AbiMotTblStride != 0U) {
                            f32 mmax = Hu3DMotionMaxTimeGet(hmf->mp4_mdl);
                            if (mmax > 0.5f && mtime >= mmax - 0.5f) {
                                u32 mid = n64_rd16u(cpu, base + 0x08U);
                                if (mid < 256U) {
                                    s16 mlen = (s16)n64_rd16s(cpu, n64AbiMotTblVaddr + mid * n64AbiMotTblStride + 0x02U);
                                    if (mlen > 0 && n64_mt < (f32)mlen) {
                                        n64_mt = (f32)mlen;
                                    }
                                }
                            }
                        }
                    }
                    n64_wr_f32(cpu, base + lay->hmf_mottime_off, n64_mt);
                    hmf->last_ram_mot_time = n64_mt;
                }
            }

            if (attr != hmf->last_attr) {
                s32 vis = ((attr & 0x00080004U) == 0U) ? 1 : 0;
                if (!vis) {
                    if (!suppressed) {
                        N64ModelDispSet(hmf->mp4_mdl, 0);
                    }
                } else {
                    N64ModelDispSet(hmf->mp4_mdl, 1);
                }
                Hu3DModelLayerSet(hmf->mp4_mdl, (s16)((attr >> 10) & 7U));
                if (hmf->is_char && hmf->char_no >= 0) {
                    s32 hk;
                    for (hk = 0; hk < N64_ABI_HMF_MAX; hk++) {
                        if (st->hmfs[hk].used && st->hmfs[hk].mp4_mdl >= 0 &&
                            st->hmfs[hk].hook_char == hmf->char_no) {
                            N64ModelDispSet(st->hmfs[hk].mp4_mdl, vis);
                        }
                    }
                }
                hmf->last_attr = attr;
            }
            if (st->game == N64_GAME_MP2 && st->ovl_id == 50 &&
                hmf->is_char && !suppressed && (attr & 0x00080004U) == 0U) {
                f32 ht = n64_m250_player_hide_info(st, cpu, (s32)hmf->char_no, fscale,
                    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
                N64ModelDispSet(hmf->mp4_mdl, (ht >= 0.85f) ? 0 : 1);
            }
        }
    }

    /* 3. Sync in-place pixel modifications, dynamic vertices/colors, sub-objects, and texture animations */
    n64_abi_sync_watched_sprites(st);
    n64_abi_sync_dyn_vtx(st);
    n64_abi_sync_dyn_vtx_color(st);
    n64_abi_texanim_tick();
    {
        s32 si;
        for (si = 0; si < N64_ABI_SUBOBJ_MAX; si++) {
            N64AbiSubObj *so = &n64AbiSubObjs[si];
            HSFDATA *hsf;
            HSFOBJECT *obj;
            f32 bp_x, bp_y, bp_z, br_x, br_y, br_z, bs_x, bs_y, bs_z;
            f32 cp_x, cp_y, cp_z, cr_x, cr_y, cr_z, cs_x, cs_y, cs_z;
            f32 mp_x, mp_y, mp_z;
            f32 np_x, np_y, np_z, nr_x, nr_y, nr_z, ns_x, ns_y, ns_z;
            s32 changed = 0;

            if (!so->used || so->vaddr == 0U || so->mp4_mdl < 0 || so->mp4_mdl >= HU3D_MODEL_MAX) {
                continue;
            }
            if (so->hmf_id < 0 || so->hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[so->hmf_id].used) {
                so->used = 0;
                continue;
            }
            hsf = Hu3DData[so->mp4_mdl].hsf;
            if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL ||
                so->obj_idx < 0 || so->obj_idx >= hsf->objectNum) {
                continue;
            }
            obj = &hsf->object[so->obj_idx];
            bp_x = n64_rd_f32(cpu, so->vaddr + 0x04U);
            bp_y = n64_rd_f32(cpu, so->vaddr + 0x08U);
            bp_z = n64_rd_f32(cpu, so->vaddr + 0x0CU);
            br_x = n64_rd_f32(cpu, so->vaddr + 0x10U);
            br_y = n64_rd_f32(cpu, so->vaddr + 0x14U);
            br_z = n64_rd_f32(cpu, so->vaddr + 0x18U);
            bs_x = n64_rd_f32(cpu, so->vaddr + 0x1CU);
            bs_y = n64_rd_f32(cpu, so->vaddr + 0x20U);
            bs_z = n64_rd_f32(cpu, so->vaddr + 0x24U);
            cp_x = n64_rd_f32(cpu, so->vaddr + 0x28U);
            cp_y = n64_rd_f32(cpu, so->vaddr + 0x2CU);
            cp_z = n64_rd_f32(cpu, so->vaddr + 0x30U);
            cr_x = n64_rd_f32(cpu, so->vaddr + 0x34U);
            cr_y = n64_rd_f32(cpu, so->vaddr + 0x38U);
            cr_z = n64_rd_f32(cpu, so->vaddr + 0x3CU);
            cs_x = n64_rd_f32(cpu, so->vaddr + 0x40U);
            cs_y = n64_rd_f32(cpu, so->vaddr + 0x44U);
            cs_z = n64_rd_f32(cpu, so->vaddr + 0x48U);
            mp_x = n64_rd_f32(cpu, so->vaddr + 0x88U);
            mp_y = n64_rd_f32(cpu, so->vaddr + 0x8CU);
            mp_z = n64_rd_f32(cpu, so->vaddr + 0x90U);

            np_x = (mp_x != so->last_mtx_pos.x) ? mp_x : ((cp_x != so->last_pos.x) ? cp_x : bp_x);
            np_y = (mp_y != so->last_mtx_pos.y) ? mp_y : ((cp_y != so->last_pos.y) ? cp_y : bp_y);
            np_z = (mp_z != so->last_mtx_pos.z) ? mp_z : ((cp_z != so->last_pos.z) ? cp_z : bp_z);
            nr_x = (cr_x != so->last_rot.x) ? cr_x : br_x;
            nr_y = (cr_y != so->last_rot.y) ? cr_y : br_y;
            nr_z = (cr_z != so->last_rot.z) ? cr_z : br_z;
            ns_x = (cs_x != so->last_sca.x) ? cs_x : bs_x;
            ns_y = (cs_y != so->last_sca.y) ? cs_y : bs_y;
            ns_z = (cs_z != so->last_sca.z) ? cs_z : bs_z;

            if (np_x != so->last_pos.x || np_y != so->last_pos.y || np_z != so->last_pos.z ||
                mp_x != so->last_mtx_pos.x || mp_y != so->last_mtx_pos.y || mp_z != so->last_mtx_pos.z) {
                obj->mesh.base.pos.x = obj->mesh.curr.pos.x = np_x;
                obj->mesh.base.pos.y = obj->mesh.curr.pos.y = np_y;
                obj->mesh.base.pos.z = obj->mesh.curr.pos.z = np_z;
                so->last_pos.x = np_x;
                so->last_pos.y = np_y;
                so->last_pos.z = np_z;
                so->last_mtx_pos.x = np_x;
                so->last_mtx_pos.y = np_y;
                so->last_mtx_pos.z = np_z;
                n64_wr_f32(cpu, so->vaddr + 0x04U, np_x);
                n64_wr_f32(cpu, so->vaddr + 0x08U, np_y);
                n64_wr_f32(cpu, so->vaddr + 0x0CU, np_z);
                n64_wr_f32(cpu, so->vaddr + 0x28U, np_x);
                n64_wr_f32(cpu, so->vaddr + 0x2CU, np_y);
                n64_wr_f32(cpu, so->vaddr + 0x30U, np_z);
                n64_wr_f32(cpu, so->vaddr + 0x88U, np_x);
                n64_wr_f32(cpu, so->vaddr + 0x8CU, np_y);
                n64_wr_f32(cpu, so->vaddr + 0x90U, np_z);
                n64_wr_f32(cpu, so->vaddr + 0x94U, 1.0f);
                changed = 1;
            }
            if (nr_x != so->last_rot.x || nr_y != so->last_rot.y || nr_z != so->last_rot.z) {
                obj->mesh.base.rot.x = obj->mesh.curr.rot.x = nr_x;
                obj->mesh.base.rot.y = obj->mesh.curr.rot.y = nr_y;
                obj->mesh.base.rot.z = obj->mesh.curr.rot.z = nr_z;
                so->last_rot.x = nr_x;
                so->last_rot.y = nr_y;
                so->last_rot.z = nr_z;
                n64_wr_f32(cpu, so->vaddr + 0x10U, nr_x);
                n64_wr_f32(cpu, so->vaddr + 0x14U, nr_y);
                n64_wr_f32(cpu, so->vaddr + 0x18U, nr_z);
                n64_wr_f32(cpu, so->vaddr + 0x34U, nr_x);
                n64_wr_f32(cpu, so->vaddr + 0x38U, nr_y);
                n64_wr_f32(cpu, so->vaddr + 0x3CU, nr_z);
                changed = 1;
            }
            if (ns_x != so->last_sca.x || ns_y != so->last_sca.y || ns_z != so->last_sca.z) {
                obj->mesh.base.scale.x = obj->mesh.curr.scale.x = ns_x;
                obj->mesh.base.scale.y = obj->mesh.curr.scale.y = ns_y;
                obj->mesh.base.scale.z = obj->mesh.curr.scale.z = ns_z;
                so->last_sca.x = ns_x;
                so->last_sca.y = ns_y;
                so->last_sca.z = ns_z;
                n64_wr_f32(cpu, so->vaddr + 0x1CU, ns_x);
                n64_wr_f32(cpu, so->vaddr + 0x20U, ns_y);
                n64_wr_f32(cpu, so->vaddr + 0x24U, ns_z);
                n64_wr_f32(cpu, so->vaddr + 0x40U, ns_x);
                n64_wr_f32(cpu, so->vaddr + 0x44U, ns_y);
                n64_wr_f32(cpu, so->vaddr + 0x48U, ns_z);
                changed = 1;
            }
            (void)changed;
        }
    }

    /* 3b. Sync 3D billboard anims (Hu3DAnimCreate / Hu3DAnimCreateFile / Hu3DAnimDup) */
    if (n64AbiAnimTblVaddr != 0U && st->hmf_pool_vaddr != 0U) {
        for (i = 0; i < N64_ABI_ANIMBILL_MAX; i++) {
            N64AbiAnimBill *ab = &n64AbiAnimBills[i];
            if (ab->used && ab->mp4_mdl >= 0 && ab->hmf_id >= 0 && ab->hmf_id < N64_ABI_HMF_MAX) {
                u32 hbase = st->hmf_pool_vaddr + (u32)ab->hmf_id * N64_HMF_STRIDE;
                u32 e = n64AbiAnimTblVaddr + (u32)i * 36U;
                f32 sx = n64_rd_f32(cpu, hbase + lay->hmf_scale_off + 0U);
                f32 rz = n64_rd_f32(cpu, hbase + lay->hmf_rot_off + 8U);
                u8 alpha = (u8)n64_rd8u(cpu, e + 0x12U);
                u8 cr = (u8)n64_rd8u(cpu, e + 0x13U);
                u8 cg = (u8)n64_rd8u(cpu, e + 0x14U);
                u8 cb = (u8)n64_rd8u(cpu, e + 0x15U);
                u16 eattr = (u16)n64_rd16u(cpu, e + 0x10U);
                s16 ebank = (s16)n64_rd16s(cpu, e + 0x04U);
                s16 edata = (s16)n64_rd16s(cpu, e + 0x02U);
                if (edata != ab->anim_data_id && edata >= 0 && edata < N64_ABI_ANIMBILL_MAX &&
                    n64AbiAnimBills[edata].used && n64AbiAnimBills[edata].anim != NULL) {
                    ab->anim_data_id = edata;
                    ab->anim = n64AbiAnimBills[edata].anim;
                    ab->base_w = n64AbiAnimBills[edata].base_w;
                    ab->tick = 0U;
                    if (ab->mp4_mdl < HU3D_MODEL_MAX && Hu3DData[ab->mp4_mdl].hookData != NULL) {
                        HU3DPARTICLE *pp = (HU3DPARTICLE *)Hu3DData[ab->mp4_mdl].hookData;
                        pp->anim = ab->anim;
                        pp->animBank = 0;
                        pp->animTime = 0.0f;
                    }
                }
                if (sx < 0.0f) {
                    sx = -sx;
                }
                Hu3DParticleScaleSet(ab->mp4_mdl, ab->base_w * sx);
                Hu3DParticleZRotSet(ab->mp4_mdl, rz * (3.14159265f / 180.0f));
                Hu3DParticleColSet(ab->mp4_mdl, cr, cg, cb);
                Hu3DParticleTPLvlSet(ab->mp4_mdl, (f32)alpha / 255.0f);
                if (ab->anim != NULL && ab->anim->bankNum > 1 &&
                    ab->mp4_mdl < HU3D_MODEL_MAX && Hu3DData[ab->mp4_mdl].hookData != NULL) {
                    HU3DPARTICLE *pp = (HU3DPARTICLE *)Hu3DData[ab->mp4_mdl].hookData;
                    if ((eattr & 8U) != 0U && (eattr & 1U) == 0U) {
                        ab->tick++;
                        pp->animBank = (s16)((ab->tick / 4U) % (u32)ab->anim->bankNum);
                    } else if (ebank >= 0 && ebank < ab->anim->bankNum) {
                        pp->animBank = ebank;
                    }
                }
            }
        }
    }

    /* 3c. Tick one-shot HuSpr bank playback (e.g. m260 water splashes polling HuSprBankGet & 2) */
    {
        s32 gi, mi;
        for (gi = 0; gi < N64_ABI_SPR_GRP_MAX; gi++) {
            N64AbiSprGrp *g = &st->spr_grps[gi];
            if (!g->used || g->mp4_grp < 0) {
                continue;
            }
            for (mi = 0; mi < g->count && mi < N64_ABI_SPR_MEM_MAX; mi++) {
                if (g->member_spr[mi] >= 0 && g->member_anim_mode[mi] != 0U &&
                    (g->member_anim_stat[mi] & 2U) == 0U) {
                    s16 anm_idx = g->member_anm[mi];
                    s16 max_b = 1;
                    s16 nb;
                    if (anm_idx >= 0 && anm_idx < st->spr_anm_cnt && st->spr_anms[anm_idx] != NULL &&
                        st->spr_anms[anm_idx]->bankNum > 0) {
                        max_b = st->spr_anms[anm_idx]->bankNum;
                    }
                    g->member_anim_tick[mi]++;
                    nb = (s16)(g->member_anim_tick[mi] / 2U);
                    if (nb >= max_b) {
                        g->member_anim_stat[mi] |= 2U;
                        if (g->spr_vaddr[mi] != 0U) {
                            n64_wr8(cpu, g->spr_vaddr[mi] + 0x88U, g->member_anim_stat[mi]);
                        }
                    } else {
                        HuSprBankSet(g->mp4_grp, (s16)mi, nb);
                        if (g->spr_vaddr[mi] != 0U) {
                            n64_wr16(cpu, g->spr_vaddr[mi] + 0x8AU, (u16)nb);
                        }
                    }
                }
            }
        }
    }

    /* 4. Execute registered Gfx draw hooks (background layer 0) BEFORE post-3D ModelCreateDL */
    for (i = 0; i < N64_ABI_GFX_CB_MAX; i++) {
        if (st->gfx_cbs[i].used && st->gfx_cbs[i].func_vaddr != 0U) {
            s16 hid = st->gfx_cbs[i].hmf_id;
            u32 hmf_vaddr = 0U;
            u32 cam_mtx_vaddr = 0U;
            u32 gpos_ptr = lay->gfx_pos_addr;
            s32 cam_idx = 0;

            if (hid >= 0 && hid < N64_ABI_HMF_MAX) {
                u32 attr;
                u32 cam_mask;

                if (!st->hmfs[hid].used) {
                    continue;
                }
                hmf_vaddr = st->hmf_pool_vaddr + (u32)hid * N64_HMF_STRIDE;
                attr = n64_rd32(cpu, hmf_vaddr + lay->hmf_attr_off);
                if ((attr & 4U) != 0U) {
                    continue;
                }
                cam_mask = (st->game == N64_GAME_MP1)
                    ? n64_rd16u(cpu, hmf_vaddr + lay->hmf_cam_off)
                    : n64_rd8u(cpu, hmf_vaddr + lay->hmf_cam_off);
                if (cam_mask != 0U) {
                    s32 ci;
                    for (ci = 0; ci < N64_CAM_MAX; ci++) {
                        if ((cam_mask & (1U << ci)) != 0U) {
                            cam_idx = ci;
                            break;
                        }
                    }
                }
            }
            if (gpos_ptr != 0U) {
                u32 cur_gpos = n64_rd32(cpu, gpos_ptr);
                if (cur_gpos < N64_ABI_GBI_VADDR ||
                    cur_gpos >= (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
                    n64_wr32(cpu, gpos_ptr, N64_ABI_GBI_VADDR);
                }
            }
            if (st->cam_pool_vaddr != 0U && lay->cam_mtx_off >= 0x40U) {
                cam_mtx_vaddr = st->cam_pool_vaddr + (u32)cam_idx * lay->cam_stride +
                    lay->cam_mtx_off - 0x40U;
            }
            n64_invoke(cpu, st->gfx_cbs[i].func_vaddr, gpos_ptr, cam_mtx_vaddr, hmf_vaddr, 0U);
        }
    }
    n64_abi_flush_gbi(st);

    /* 4b. Execute custom display-list models (ModelCreateDL).
     * dl_type==2 (direct 2D/screen-space DLs like m331/m371) emit into gfxBg.
     * dl_type==4 (3D HMF Gfx** tables like m212 fireballs) emit into post-opaque
     * gfxFg (layer 8+2) with Projection, ModelView/billboard, and Segment 1 bound. */
    if (st->hmf_pool_vaddr != 0U) {
        s32 ucode = lay->ucode;
        u8 mtx_op = (ucode == N64_UCODE_F3DEX1) ? 0x01U : 0xDAU;
        u8 mw_op = (ucode == N64_UCODE_F3DEX1) ? 0xBCU : 0xDBU;
        for (i = 0; i < N64_ABI_HMF_MAX; i++) {
            N64AbiHmf *hmf = &st->hmfs[i];
            if (hmf->used && hmf->is_dl && hmf->dl_hdr_vaddr != 0U) {
                u32 base = st->hmf_pool_vaddr + (u32)i * N64_HMF_STRIDE;
                u32 attr = n64_rd32(cpu, base + lay->hmf_attr_off);
                if ((attr & 4U) == 0U) {
                    u32 dl_tbl_off = (st->game == N64_GAME_MP1) ? 0x00U : 0x3CU;
                    u32 raw_ptr = n64_rd32(cpu, hmf->dl_hdr_vaddr + dl_tbl_off);
                    u32 dl_vaddr = 0U;
                    u8 *dl_host;

                    if (raw_ptr >= 0x80000000U && raw_ptr < 0xC0000000U) {
                        u32 first = n64_rd32(cpu, raw_ptr);
                        if (first >= 0x80000000U && first < 0xC0000000U) {
                            dl_vaddr = first;
                        } else if (hmf->dl_type != 4U) {
                            dl_vaddr = raw_ptr;
                        }
                    }
                    if (dl_vaddr < 0x80000000U || dl_vaddr >= 0xC0000000U) {
                        continue;
                    }
                    dl_host = N64RecompTryPtr(st->mem, dl_vaddr);
                    if (dl_host == NULL) {
                        continue;
                    }
                    {
                        u32 w0_chk = n64_host_be32((const u8 *)dl_host);
                        u8 op_chk = (u8)(w0_chk >> 24);
                        if (op_chk >= 0x80U && op_chk <= 0xBFU && ucode != N64_UCODE_F3DEX1) {
                            continue;
                        }
                    }
                    if (hmf->dl_type == 4U) {
                        s32 remain;
                        s32 use_mid = ((((attr >> 10) & 7U) == 0U) ||
                            (st->game == N64_GAME_MP1 && st->ovl_id == 27)) ? 1 : 0;
                        u32 seg_vaddr[16];
                        u32 sub_off = (st->game == N64_GAME_MP1) ? 0x80U
                            : ((st->game == N64_GAME_MP3) ? 0x60U : 0x64U);
                        u32 sub_flags_off = (st->game == N64_GAME_MP1) ? 0x14U : 0x50U;
                        u32 vtx_off = (st->game == N64_GAME_MP1) ? 0x08U : 0x44U;
                        u32 sub_vaddr = n64_rd32(cpu, hmf->dl_hdr_vaddr + sub_off);
                        u32 sub_flags = (sub_vaddr >= 0x80000000U && sub_vaddr < 0xC0000000U)
                            ? n64_rd32(cpu, sub_vaddr + sub_flags_off) : 0U;
                        u32 vtx_vaddr = n64_rd32(cpu, hmf->dl_hdr_vaddr + vtx_off);
                        if (vtx_vaddr < 0x80000000U || vtx_vaddr >= 0xC0000000U) {
                            vtx_vaddr = n64_rd32(cpu, hmf->dl_hdr_vaddr +
                                ((st->game == N64_GAME_MP1) ? 0x04U : 0x40U));
                        }
                        if (use_mid) {
                            N64GfxMidBegin();
                        } else {
                            N64GfxFgBegin();
                        }
                        remain = N64GfxBgRemain();
                        if (remain > 8) {
                            memset(seg_vaddr, 0, sizeof(seg_vaddr));
                            /* Emit camera projection matrix so Gfx3DBegin does not double-multiply View */
                            if (st->cam_pool_vaddr != 0U && lay->cam_mtx_off >= 0x40U) {
                                u32 proj_v = st->cam_pool_vaddr + lay->cam_mtx_off - 0x40U;
                                u32 proj_h = n64_abi_xlate_gbi_ptr(st->mem, proj_v);
                                if (proj_h >= 0x80000000U && proj_h < 0x81800000U) {
                                    N64GfxPos->words.w0 = ((u32)mtx_op << 24) |
                                        ((ucode == N64_UCODE_F3DEX1) ? 0x03000040U : 0x00380007U);
                                    N64GfxPos->words.w1 = proj_h;
                                    N64GfxPos++;
                                    remain--;
                                }
                            }
                            /* Build Model*View (or billboard) matrix into hmf->dl_mtx_vaddr */
                            if (hmf->dl_mtx_vaddr != 0U) {
                                f32 px = n64_rd_f32(cpu, base + lay->hmf_pos_off + 0U);
                                f32 py = n64_rd_f32(cpu, base + lay->hmf_pos_off + 4U);
                                f32 pz = n64_rd_f32(cpu, base + lay->hmf_pos_off + 8U);
                                f32 sx = n64_rd_f32(cpu, base + lay->hmf_scale_off + 0U);
                                f32 sy = n64_rd_f32(cpu, base + lay->hmf_scale_off + 4U);
                                f32 sz = n64_rd_f32(cpu, base + lay->hmf_scale_off + 8U);
                                f32 look[4][4];
                                f32 mv[4][4];
                                u32 mv_h;
                                n64_abi_build_lookat_f(look,
                                    n64AbiCams[0].eye.x, n64AbiCams[0].eye.y, n64AbiCams[0].eye.z,
                                    n64AbiCams[0].target.x, n64AbiCams[0].target.y, n64AbiCams[0].target.z,
                                    n64AbiCams[0].up.x, n64AbiCams[0].up.y, n64AbiCams[0].up.z);
                                memset(mv, 0, sizeof(mv));
                                if ((sub_flags & 0x00010000U) != 0U) {
                                    /* Billboard in camera space: T(LookAt * pos) * S(scale) */
                                    mv[0][0] = sx;
                                    mv[1][1] = sy;
                                    mv[2][2] = sz;
                                    mv[3][0] = px * look[0][0] + py * look[1][0] + pz * look[2][0] + look[3][0];
                                    mv[3][1] = px * look[0][1] + py * look[1][1] + pz * look[2][1] + look[3][1];
                                    mv[3][2] = px * look[0][2] + py * look[1][2] + pz * look[2][2] + look[3][2];
                                    mv[3][3] = 1.0f;
                                } else {
                                    /* Standard Model * View */
                                    f32 rx = n64_rd_f32(cpu, base + lay->hmf_rot_off + 0U);
                                    f32 ry = n64_rd_f32(cpu, base + lay->hmf_rot_off + 4U);
                                    f32 rz = n64_rd_f32(cpu, base + lay->hmf_rot_off + 8U);
                                    f32 cx = N64Cosd(rx), sxr = N64Sind(rx);
                                    f32 cy = N64Cosd(ry), syr = N64Sind(ry);
                                    f32 cz = N64Cosd(rz), szr = N64Sind(rz);
                                    f32 m[4][4];
                                    s32 r, c, k;
                                    memset(m, 0, sizeof(m));
                                    m[0][0] = sx * (cy * cz);
                                    m[0][1] = sx * (cy * szr);
                                    m[0][2] = sx * (-syr);
                                    m[1][0] = sy * (sxr * syr * cz - cx * szr);
                                    m[1][1] = sy * (sxr * syr * szr + cx * cz);
                                    m[1][2] = sy * (sxr * cy);
                                    m[2][0] = sz * (cx * syr * cz + sxr * szr);
                                    m[2][1] = sz * (cx * syr * szr - sxr * cz);
                                    m[2][2] = sz * (cx * cy);
                                    m[3][0] = px;
                                    m[3][1] = py;
                                    m[3][2] = pz;
                                    m[3][3] = 1.0f;
                                    for (r = 0; r < 4; r++) {
                                        for (c = 0; c < 4; c++) {
                                            f32 sum = 0.0f;
                                            for (k = 0; k < 4; k++) {
                                                sum += m[r][k] * look[k][c];
                                            }
                                            mv[r][c] = sum;
                                        }
                                    }
                                }
                                n64_abi_wr_fixed_mtx(cpu, hmf->dl_mtx_vaddr, mv);
                                mv_h = n64_abi_xlate_gbi_ptr(st->mem, hmf->dl_mtx_vaddr);
                                if (mv_h >= 0x80000000U && mv_h < 0x81800000U) {
                                    N64GfxPos->words.w0 = ((u32)mtx_op << 24) |
                                        ((ucode == N64_UCODE_F3DEX1) ? 0x02000040U : 0x00380003U);
                                    N64GfxPos->words.w1 = mv_h;
                                    N64GfxPos++;
                                    remain--;
                                }
                            }
                            if (vtx_vaddr >= 0x80000000U && vtx_vaddr < 0xC0000000U) {
                                u32 vtx_h = n64_abi_xlate_gbi_ptr(st->mem, vtx_vaddr);
                                if (vtx_h >= 0x80000000U && vtx_h < 0x81800000U) {
                                    seg_vaddr[1] = vtx_vaddr;
                                    N64GfxPos->words.w0 = ((u32)mw_op << 24) |
                                        ((ucode == N64_UCODE_F3DEX1) ? 0x00000406U : 0x00060004U);
                                    N64GfxPos->words.w1 = vtx_h;
                                    N64GfxPos++;
                                    remain--;
                                }
                            }
                            n64_abi_emit_gbi_span(st, (const N64RawGfxCmd *)(const void *)dl_host,
                                2048U, 1, seg_vaddr, &remain);
                        }
                        if (use_mid) {
                            N64GfxMidEnd();
                        } else {
                            N64GfxFgEnd();
                        }
                    } else {
                        s32 remain;
                        u32 seg_vaddr[16];
                        N64GfxUse();
                        remain = N64GfxBgRemain();
                        if (remain > 0) {
                            memset(seg_vaddr, 0, sizeof(seg_vaddr));
                            n64_abi_emit_gbi_span(st, (const N64RawGfxCmd *)(const void *)dl_host,
                                2048U, 1, seg_vaddr, &remain);
                        }
                    }
                }
            }
        }
    }
}

void N64Abi_CamGfxEmit(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 gpos_ptr = ctx->r[5];
    u32 gpos;
    u32 base;

    if (!st->initialized || lay == NULL || st->cam_pool_vaddr == 0U ||
        lay->cam_mtx_off < 0x40U || gpos_ptr == 0U) {
        return;
    }
    if (cam < 0 || cam >= N64_CAM_MAX) {
        cam = 0;
    }
    gpos = n64_rd32(ctx, gpos_ptr);
    if (gpos < 0x80000000U || gpos >= 0xC0000000U) {
        return;
    }
    base = st->cam_pool_vaddr + (u32)cam * lay->cam_stride;
    if (lay->ucode == N64_UCODE_F3DEX1) {
        n64_wr32(ctx, gpos + 0U, 0x01030040U);
        n64_wr32(ctx, gpos + 4U, base + lay->cam_mtx_off - 0x40U);
        n64_wr32(ctx, gpos + 8U, 0x01020040U);
        n64_wr32(ctx, gpos + 12U, base + lay->cam_mtx_off);
    } else {
        n64_wr32(ctx, gpos + 0U, 0xDA380007U);
        n64_wr32(ctx, gpos + 4U, base + lay->cam_mtx_off - 0x40U);
        n64_wr32(ctx, gpos + 8U, 0xDA380003U);
        n64_wr32(ctx, gpos + 12U, base + lay->cam_mtx_off);
    }
    n64_wr32(ctx, gpos_ptr, gpos + 16U);
}

/* ---- Single N64 frame tick (driven by N64ObjMain at 30 Hz or 60 Hz) ---- */
void N64AbiTick(void)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    N64CpuCtx *cpu;
    s16 i;
    s16 prev;

    st = &n64AbiState;
    if (!st->initialized || st->ended || st->cpu == NULL) {
        return;
    }
    lay = st->layout;
    cpu = st->cpu;

    N64AbiSyncIn();

    /* Walk priority-sorted N64 object list from lowest priority (obj_last) upward */
    for (i = st->obj_last; i != -1; i = prev) {
        N64AbiObj *slot = &st->objs[i];
        u16 stat;
        u32 func;

        prev = slot->prev;
        if (!slot->used) {
            continue;
        }
        stat = (u16)n64_rd16u(cpu, slot->obj_vaddr + 0x00U);
        if (stat & 3U) {
            continue;
        }
        func = n64_rd32(cpu, slot->obj_vaddr + 0x14U);
        slot->func_vaddr = func;
        if (func != 0U && !(stat & (0x40U | 0x10U | 0x08U))) {
            n64_invoke(cpu, func, slot->obj_vaddr, 0U, 0U, 0U);
        }
        if (!slot->used || st->ended) {
            if (st->ended) {
                return;
            }
            continue;
        }
        stat = (u16)n64_rd16u(cpu, slot->obj_vaddr + 0x00U);
        if (stat == 0U || (stat & 3U)) {
            continue;
        }
        /* Sync omObjData trans/rot/scale -> obj->model[0] HmfModelData entry */
        if (slot->mdlcnt != 0U && slot->model_vaddr != 0U && !(stat & N64_OBJ_STAT_NOMODELSYNC)) {
            s16 hmf_id = (s16)n64_rd16s(cpu, slot->model_vaddr);
            if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
                u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
                f32 tx = n64_rd_f32(cpu, slot->obj_vaddr + 0x18U);
                f32 ty = n64_rd_f32(cpu, slot->obj_vaddr + 0x1CU);
                f32 tz = n64_rd_f32(cpu, slot->obj_vaddr + 0x20U);
                f32 rx = n64_rd_f32(cpu, slot->obj_vaddr + 0x24U);
                f32 ry = n64_rd_f32(cpu, slot->obj_vaddr + 0x28U);
                f32 rz = n64_rd_f32(cpu, slot->obj_vaddr + 0x2CU);
                f32 sx = n64_rd_f32(cpu, slot->obj_vaddr + 0x30U);
                f32 sy = n64_rd_f32(cpu, slot->obj_vaddr + 0x34U);
                f32 sz = n64_rd_f32(cpu, slot->obj_vaddr + 0x38U);

                n64_wr_f32(cpu, base + lay->hmf_pos_off + 0U, tx);
                n64_wr_f32(cpu, base + lay->hmf_pos_off + 4U, ty);
                n64_wr_f32(cpu, base + lay->hmf_pos_off + 8U, tz);
                n64_wr_f32(cpu, base + lay->hmf_rot_off + 0U, rx);
                n64_wr_f32(cpu, base + lay->hmf_rot_off + 4U, ry);
                n64_wr_f32(cpu, base + lay->hmf_rot_off + 8U, rz);
                n64_wr_f32(cpu, base + lay->hmf_scale_off + 0U, sx);
                n64_wr_f32(cpu, base + lay->hmf_scale_off + 4U, sy);
                n64_wr_f32(cpu, base + lay->hmf_scale_off + 8U, sz);

                /* Keep host shadow object synced for N64PlayerUpdate */
                if (slot->player_idx >= 0) {
                    slot->host_obj.trans.x = tx;
                    slot->host_obj.trans.y = ty;
                    slot->host_obj.trans.z = tz;
                    slot->host_obj.rot.x = rx;
                    slot->host_obj.rot.y = ry;
                    slot->host_obj.rot.z = rz;
                    slot->host_obj.scale.x = sx;
                    slot->host_obj.scale.y = sy;
                    slot->host_obj.scale.z = sz;
                }
            }
        }
    }

    N64AbiSyncOut();
}

static void N64AbiTickDriver(N64Obj *driver)
{
    (void)driver;
    N64AbiTick();
}

/* ---- Master Initialization & Run Entry Points ---- */
s32 N64AbiInit(N64RecompCtx *mem, N64CpuCtx *cpu, s32 game, s32 ovl_id, s32 kind)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    s32 i;

    if (mem == NULL || cpu == NULL) {
        return -1;
    }
    st = &n64AbiState;
    memset(st, 0, sizeof(N64AbiState));
    st->mem = mem;
    st->cpu = cpu;
    st->game = game;
    st->ovl_id = ovl_id;
    st->kind = kind;
    st->obj_first = -1;
    st->obj_last = -1;
    st->obj_max = N64_ABI_OBJ_MAX;

    if (game == N64_GAME_MP1) {
        lay = Mp1AbiLayoutGet();
    } else if (game == N64_GAME_MP2) {
        lay = Mp2AbiLayoutGet();
    } else {
        lay = Mp3AbiLayoutGet();
    }
    st->layout = lay;

    /* Start shared n64lib runtime & object manager */
    N64GameStart(game);
    N64RecompDataApply();
    N64GfxUcodeSet(lay->ucode);
    N64GfxTexHashSet((game == N64_GAME_MP1 && ovl_id == 3) || (game == N64_GAME_MP2 && ovl_id == 21));
    N64EsprReset();
    N64ChrMdlReset();
    N64MotCacheReset();

    memset(n64AbiDataRecs, 0, sizeof(n64AbiDataRecs));
    memset(n64AbiGroups, 0, sizeof(n64AbiGroups));
    memset(n64AbiSprAnmMeta, 0, sizeof(n64AbiSprAnmMeta));
    memset(n64AbiPrcs, 0, sizeof(n64AbiPrcs));
    memset(n64AbiTexAnims, 0, sizeof(n64AbiTexAnims));
    memset(n64AbiAnimBills, 0, sizeof(n64AbiAnimBills));
    for (i = 0; i < N64_ABI_PRC_MAX; i++) {
        n64AbiPrcs[i].parent_idx = -1;
    }
    n64AbiCurPrc = NULL;
    n64AbiMainCpu = cpu;
    n64AbiMainProcVaddr = 0U;
    for (i = 0; i < N64_ABI_ESPR_ANM_MAX; i++) {
        n64AbiSprAnmMeta[i].n64_num = -1;
    }
    n64AbiSubObjScratchVaddr = 0U;
    n64AbiSprGrpScratchVaddr = 0U;
    n64AbiMotTblVaddr = 0U;
    n64AbiMotTblStride = 0U;
    n64AbiAnimTblVaddr = 0U;
    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        n64AbiFxTrack[i].n64_se = -1;
        n64AbiFxTrack[i].handle = -1;
    }
    n64AbiFxTrackNext = 0;
    for (i = 0; i < 8; i++) {
        n64AbiChrToPlayer[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        n64AbiPlayerToN64Chr[i] = (s8)i;
        n64AbiPrevDstk[i] = 0U;
    }
    for (i = 0; i < N64_ABI_ESPR_ANM_MAX; i++) {
        n64AbiEsprAtbNum[i] = -1;
    }
    for (i = 0; i < N64_CAM_MAX; i++) {
        n64AbiCams[i].fov = 60.0f;
        n64AbiCams[i].near_z = 80.0f;
        n64AbiCams[i].far_z = 4000.0f;
        n64AbiCams[i].aspect = 4.0f / 3.0f;
        n64AbiCams[i].vp_hw = 160.0f;
        n64AbiCams[i].vp_hh = 120.0f;
        n64AbiCams[i].vp_cx = 160.0f;
        n64AbiCams[i].vp_cy = 120.0f;
        n64AbiCams[i].eye.x = 0.0f;
        n64AbiCams[i].eye.y = 0.0f;
        n64AbiCams[i].eye.z = 1000.0f;
        n64AbiCams[i].up.x = 0.0f;
        n64AbiCams[i].up.y = 1.0f;
        n64AbiCams[i].up.z = 0.0f;
        n64AbiCams[i].target.x = 0.0f;
        n64AbiCams[i].target.y = 0.0f;
        n64AbiCams[i].target.z = 0.0f;
        n64AbiCams[i].direct = 0;
    }

    /* Map simulated N64 main-segment data/BSS RAM (use HEAP_MODEL to keep HEAP_HEAP free) */
    if (lay->sys_size > 0U) {
        st->sys_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, lay->sys_size, HU_MEMNUM_OVL);
        if (st->sys_host == NULL) {
            OSReport("n64_abi: sys_host alloc failed (%u bytes)\n", (unsigned)lay->sys_size);
            return -1;
        }
        memset(st->sys_host, 0, lay->sys_size);
        N64RecompMapSeg(mem, lay->sys_vaddr, lay->sys_size, st->sys_host);
    }

    /* Map optional shared minigame overlay data/BSS (MP3 ovl_82) */
    if (lay->shared_size > 0U) {
        st->shared_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, lay->shared_size, HU_MEMNUM_OVL);
        if (st->shared_host == NULL) {
            OSReport("n64_abi: shared_host alloc failed (%u bytes)\n", (unsigned)lay->shared_size);
            return -1;
        }
        memset(st->shared_host, 0, lay->shared_size);
        N64RecompMapSeg(mem, lay->shared_vaddr, lay->shared_size, st->shared_host);
    }

    /* Map virtual N64 GBI display list ring buffer */
    st->gbi_host = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, N64_ABI_GBI_BYTES, HU_MEMNUM_OVL);
    if (st->gbi_host != NULL) {
        memset(st->gbi_host, 0, N64_ABI_GBI_BYTES);
        N64RecompMapSeg(mem, N64_ABI_GBI_VADDR, N64_ABI_GBI_BYTES, st->gbi_host);
    }

    memset(n64AbiSubObjs, 0, sizeof(n64AbiSubObjs));
    memset(n64AbiMp2ObjStageCol, 0, sizeof(n64AbiMp2ObjStageCol));
    memset(n64AbiDynVtx, 0, sizeof(n64AbiDynVtx));
    memset(n64AbiDynCols, 0, sizeof(n64AbiDynCols));
    memset(n64AbiHmfCustomSpd, 0, sizeof(n64AbiHmfCustomSpd));
    {
        s32 mi;
        for (mi = 0; mi < N64_ABI_MOT_MAX; mi++) {
            n64AbiMotSpeed[mi] = 1.0f;
        }
    }
    memset(n64AbiSgridCaps, 0, sizeof(n64AbiSgridCaps));
    n64AbiSgridCapCnt = 0;

    /* Allocate engine tables inside N64 virtual heap so MIPS code can inspect them.
     * Reserve N64_ABI_HMF_MAX + N64_ABI_MOT_MAX entries so MP2/MP3 ObjMotionLoad
     * motion handles (128..254) live in HmfModelData[] with byte +0x02 = motId. */
    st->obj_pool_vaddr = N64HeapAlloc(mem, (u32)N64_ABI_OBJ_MAX * lay->om_obj_stride, 0x4F424A53U);
    st->hmf_pool_vaddr = N64HeapAlloc(mem, (u32)(N64_ABI_HMF_MAX + N64_ABI_MOT_MAX) * N64_HMF_STRIDE, 0x484D4653U);
    st->hmf_dummy_pool_vaddr = N64HeapAlloc(mem, (u32)N64_ABI_HMF_MAX * N64_HMF_STRIDE, 0x484D4644U);
    if (st->hmf_dummy_pool_vaddr != 0U) {
        memset(n64_ptr(cpu, st->hmf_dummy_pool_vaddr), 0, (u32)N64_ABI_HMF_MAX * N64_HMF_STRIDE);
    }
    st->hmf_sub_dummy_vaddr = N64HeapAlloc(mem, 0x100U, 0x484D5344U);
    if (st->hmf_sub_dummy_vaddr != 0U) {
        memset(n64_ptr(cpu, st->hmf_sub_dummy_vaddr), 0, 0x100U);
    }
    st->espr_slots_vaddr = N64HeapAlloc(mem, (u32)N64_ABI_ESPR_MAX * 0x24U, 0x45535052U);
    if (lay->cam_tbl_ptr_addr != 0U && lay->cam_stride != 0U) {
        st->cam_pool_vaddr = N64HeapAlloc(mem, (u32)N64_CAM_MAX * lay->cam_stride, 0x43414D53U);
        n64_wr32(cpu, lay->cam_tbl_ptr_addr, st->cam_pool_vaddr);
        if (game == N64_GAME_MP3) {
            n64_wr32(cpu, 0x800D10F4U, st->cam_pool_vaddr); /* gCurCamPtr */
        }
    }

    if (game == N64_GAME_MP2) {
        u32 tex_tbl = N64HeapAlloc(mem, (u32)N64_ABI_TEXANIM_MAX * 12U, 0x5458414EU);
        if (tex_tbl != 0U) {
            memset(n64_ptr(cpu, tex_tbl), 0, (u32)N64_ABI_TEXANIM_MAX * 12U);
            n64_wr32(cpu, 0x800FD7F8U, tex_tbl);
        }
    }

    /* Allocate HmfMotionData table (256 entries, +0x02 = s16 frame length) so games
     * checking motion end directly in RAM (MP1 0x800ED554, MP2 0x800F92B4, MP3 0x800CCF58)
     * never read NULL / 0-frame motion lengths. */
    {
        u32 mot_stride = (game == N64_GAME_MP2) ? 0x1CU : 0x18U;
        u32 mot_ptr_addr = (game == N64_GAME_MP1) ? 0x800ED554U
            : (game == N64_GAME_MP2) ? 0x800F92B4U : 0x800CCF58U;
        u32 anim_ptr_addr = (game == N64_GAME_MP1) ? 0x800ECDE0U
            : (game == N64_GAME_MP2) ? 0x800F86D8U : 0x800CBB60U;

        n64AbiMotTblStride = mot_stride;
        n64AbiMotTblVaddr = N64HeapAlloc(mem, 256U * mot_stride, 0x4D4F5453U);
        if (n64AbiMotTblVaddr != 0U) {
            for (i = 0; i < 256; i++) {
                n64_wr16(cpu, n64AbiMotTblVaddr + (u32)i * mot_stride + 0x02U, 30U);
            }
            n64_wr32(cpu, mot_ptr_addr, n64AbiMotTblVaddr);
        }
        /* Allocate Hu3DAnimData table (64 x 36 B) with mdlId (+0x00) = -1 so direct
         * anim-table lookups (56 games) never hide/corrupt model 0 (stage or P1). */
        n64AbiAnimTblVaddr = N64HeapAlloc(mem, 64U * 36U, 0x414E494DU);
        if (n64AbiAnimTblVaddr != 0U) {
            for (i = 0; i < 64; i++) {
                n64_wr16(cpu, n64AbiAnimTblVaddr + (u32)i * 36U, 0xFFFFU);
            }
            n64_wr32(cpu, anim_ptr_addr, n64AbiAnimTblVaddr);
        }
    }

    if (lay->om_obj_list_ptr != 0U) {
        n64_wr32(cpu, lay->om_obj_list_ptr, st->obj_pool_vaddr);
    }
    if (lay->hmf_data_ptr != 0U) {
        n64_wr32(cpu, lay->hmf_data_ptr, st->hmf_pool_vaddr);
    }
    if (lay->espr_slots_ptr != 0U) {
        n64_wr32(cpu, lay->espr_slots_ptr, st->espr_slots_vaddr);
    }
    if (lay->gfx_active_addr != 0U) {
        n64_wr8(cpu, lay->gfx_active_addr, (game == N64_GAME_MP1) ? 2U : 1U);
    }
    if (game == N64_GAME_MP2) {
        /* Default N64 Vp scale/trans (640, 480, 511) so games copying default Vp never get 0x0 */
        n64_wr32(cpu, 0x800C98C4U, 0x44200000U);
        n64_wr32(cpu, 0x800C98C8U, 0x43F00000U);
        n64_wr32(cpu, 0x800C98CCU, 0x43FF8000U);
        n64_wr32(cpu, 0x800C990CU, 0x44200000U);
        n64_wr32(cpu, 0x800C9910U, 0x43F00000U);
        n64_wr32(cpu, 0x800C9914U, 0x43FF8000U);
    }

    /* Assign each player a unique virtual N64 char ID (heroes keep their exact N64 ID;
     * guests/duplicates get distinct unused N64 slots so 4-guest matches never collide). */
    {
        s32 max_n64_chr = (game == N64_GAME_MP3) ? 8 : 6;
        u8 used_mask[8];
        s32 j;

        memset(used_mask, 0, sizeof(used_mask));
        for (i = 0; i < 4; i++) {
            s32 mp4_c = GWPlayerCfg[i].character;
            if (mp4_c >= 0 && mp4_c < max_n64_chr && CharGuestGet((s16)mp4_c) < 0) {
                s32 pref = N64CharOf(mp4_c, game);
                if (pref >= 0 && pref < max_n64_chr && !used_mask[pref]) {
                    used_mask[pref] = 1;
                    n64AbiPlayerToN64Chr[i] = (s8)pref;
                    n64AbiChrToPlayer[pref] = (s8)i;
                } else {
                    n64AbiPlayerToN64Chr[i] = -1;
                }
            } else {
                n64AbiPlayerToN64Chr[i] = -1;
            }
        }
        for (i = 0; i < 4; i++) {
            if (n64AbiPlayerToN64Chr[i] < 0) {
                s32 picked = 0;
                for (j = 0; j < max_n64_chr; j++) {
                    if (!used_mask[j]) {
                        used_mask[j] = 1;
                        picked = j;
                        break;
                    }
                }
                n64AbiPlayerToN64Chr[i] = (s8)picked;
                n64AbiChrToPlayer[picked] = (s8)i;
            }
        }
    }

    /* Populate GwPlayer[0..3] in simulated N64 sys_ram from MP4 GWPlayerCfg */
    if (lay->gw_player_addr != 0U) {
        s32 grp_vals[4];
        s32 g0_cnt = 0;
        s32 duel_p0 = -1;
        s32 duel_p1 = -1;

        for (i = 0; i < 4; i++) {
            if (kind == N64_ABI_KIND_2V2 || kind == N64_ABI_KIND_1V3) {
                grp_vals[i] = (s32)(GWPlayerCfg[i].group & 1);
            } else {
                /* Preserve full 0..3 group IDs for 4P, Battle, Duel, 1P, Item */
                grp_vals[i] = (s32)GWPlayerCfg[i].group;
            }
            if (grp_vals[i] == 0) {
                g0_cnt++;
                if (duel_p0 < 0) {
                    duel_p0 = i;
                }
            } else if (grp_vals[i] == 1 && duel_p1 < 0) {
                duel_p1 = i;
            }
        }
        /* Safety net for 4P/team/duel minigames if launched with mismatched groups (e.g. Free Play) */
        if (kind == N64_ABI_KIND_4P || kind == N64_ABI_KIND_BATTLE) {
            u32 gmask = 0U;
            for (i = 0; i < 4; i++) {
                if (grp_vals[i] >= 0 && grp_vals[i] < 4) {
                    gmask |= (1U << (u32)grp_vals[i]);
                }
            }
            if (gmask != 0x0FU) {
                for (i = 0; i < 4; i++) {
                    grp_vals[i] = i;
                }
            }
        } else if (kind == N64_ABI_KIND_2V2 && g0_cnt != 2) {
            grp_vals[0] = 0;
            grp_vals[1] = 0;
            grp_vals[2] = 1;
            grp_vals[3] = 1;
        } else if (kind == N64_ABI_KIND_1V3 && g0_cnt != 1 && g0_cnt != 3) {
            grp_vals[0] = 0;
            grp_vals[1] = 1;
            grp_vals[2] = 1;
            grp_vals[3] = 1;
        } else if (kind == N64_ABI_KIND_DUEL && (duel_p0 < 0 || duel_p1 < 0)) {
            grp_vals[0] = 0;
            grp_vals[1] = 1;
            grp_vals[2] = 2;
            grp_vals[3] = 3;
            duel_p0 = 0;
            duel_p1 = 1;
        }
        {
            s32 all_zero = 1;
            for (i = 0; i < 4; i++) {
                if (GWPlayer[i].coins > 0) {
                    all_zero = 0;
                    break;
                }
            }
            for (i = 0; i < 4; i++) {
                u32 paddr = lay->gw_player_addr + (u32)i * lay->gw_player_stride;
                s32 n64_chr = (s32)n64AbiPlayerToN64Chr[i];
                u32 stat_val = GWPlayerCfg[i].iscom ? 1U : 0U;
                s32 init_coins = GWPlayer[i].coins;

                if (init_coins < 0) {
                    init_coins = 0;
                } else if (init_coins > 999) {
                    init_coins = 999;
                }
                if (game == N64_GAME_MP1 && ovl_id == 28 && all_zero) {
                    /* Grab Bag in Free Play / Practice: give each player 10 coins to steal */
                    init_coins = 10;
                }

                n64_wr8(cpu, paddr + lay->gw_group_off, (u8)grp_vals[i]);
                n64_wr8(cpu, paddr + lay->gw_diff_off, (u8)GWPlayerCfg[i].diff);
                n64_wr8(cpu, paddr + lay->gw_pad_off, (u8)GWPlayerCfg[i].pad_idx);
                n64_wr8(cpu, paddr + lay->gw_chr_off, (u8)n64_chr);
                if (lay->gw_stat_size == 2U) {
                    n64_wr16(cpu, paddr + lay->gw_stat_off, stat_val);
                } else {
                    n64_wr8(cpu, paddr + lay->gw_stat_off, stat_val);
                }
                n64_wr16(cpu, paddr + lay->gw_coin_off, (u16)init_coins);
                n64_wr16(cpu, paddr + lay->gw_bonus_off, 0U);
                if (game == N64_GAME_MP2) {
                    n64_wr16(cpu, paddr + 0x0AU, 0U); /* coin_mg */
                    n64_wr16(cpu, paddr + 0x0EU, (u16)GWPlayer[i].stars);
                } else if (game == N64_GAME_MP3) {
                    n64_wr16(cpu, paddr + 0x06U, 0U); /* coin_mg */
                    n64_wr8(cpu, paddr + 0x0EU, (u8)GWPlayer[i].stars);
                }
            }
        }
        /* MP2 Duel minigames (m263/m266/m268/m270/m272/m274) read bitmasks of the two
         * duelists from 0x800F8D1C (challenger) & 0x800F8D1A (opponent) and write the
         * winning player index to 0x800FC880 (or -1 on draw). */
        if (game == N64_GAME_MP2 && kind == N64_ABI_KIND_DUEL) {
            n64_wr16(cpu, 0x800F8D1CU, (u16)(1U << duel_p0));
            n64_wr16(cpu, 0x800F8D1AU, (u16)(1U << duel_p1));
            n64_wr32(cpu, 0x800FC880U, 0xFFFFFFFFU);
            n64_wr32(cpu, 0x800F8C5CU, 0xFFFFFFFFU);
        }
    }

    /* Initialize default camera zoom & camera table in N64 sys_ram */
    if (lay->cam_zoom != 0U) {
        n64_wr_f32(cpu, lay->cam_zoom, 1000.0f);
    }
    if (lay->cam_zoom_m != 0U) {
        for (i = 0; i < N64_CAM_MAX; i++) {
            n64_wr_f32(cpu, lay->cam_zoom_m + (u32)(i * 4), 1000.0f);
        }
    }
    for (i = 0; i < N64_CAM_MAX; i++) {
        n64_abi_sync_cam_tbl(st, i);
    }

    /* Per-game tuning constants (physics globals, defaults) */
    if (game == N64_GAME_MP1) {
        Mp1AbiInit(st);
    } else if (game == N64_GAME_MP2) {
        Mp2AbiInit(st);
    } else {
        Mp3AbiInit(st);
        /* MP3 ovl 31 (Mario's Puzzle Party) runs Pro 1P mode when 0x800CE20A == 2 */
        if (ovl_id == 31 && kind == N64_ABI_KIND_1P) {
            n64_wr8(cpu, 0x800CE20AU, 2U);
        }
    }

    N64RecompSysCallSet(mem, N64AbiCallSys);
    st->initialized = 1;
    N64AbiSyncIn();

    /* Attach tick driver to MP4's N64 object manager */
    N64InitObjMan(N64_ABI_OBJ_MAX);
    N64AddObj(0, 0, 0, -1, N64AbiTickDriver);
    return 0;
}

void N64AbiShutdown(void)
{
    N64AbiState *st = &n64AbiState;

    st->ended = 1;
    Mp3WinShutdown();
    n64_abi_texanim_kill_all();
    n64_abi_prc_kill_all(st);
    st->initialized = 0;
}

void N64AbiRunEx(s32 game, s32 ovl_id, s32 kind, u32 entry_addr)
{
    N64RecompCtx *mem;
    N64CpuCtx *cpu;

    mem = N64RecompCtxGet();
    cpu = N64CpuCtxGet();
    if (mem == NULL || cpu == NULL) {
        OSReport("n64_abi: N64AbiRunEx called before N64RecompInit\n");
        return;
    }
    if (N64AbiInit(mem, cpu, game, ovl_id, kind) != 0) {
        return;
    }
    if (entry_addr != 0U) {
        n64_invoke(cpu, entry_addr, 0U, 0U, 0U, 0U);
        N64AbiSyncOut();
    }
}

void N64AbiRun(s32 game, s32 ovl_id, u32 entry_addr)
{
    N64AbiRunEx(game, ovl_id, N64_ABI_KIND_4P, entry_addr);
}

/* ---- Master System Call Dispatcher ---- */
void N64AbiCallSys(N64CpuCtx *ctx, u32 addr)
{
    N64AbiState *st;
    s32 handled;

    st = &n64AbiState;
    if (!st->initialized) {
        ctx->r[2] = 0U;
        return;
    }
    handled = 0;
    if (st->game == N64_GAME_MP1) {
        handled = Mp1AbiCall(ctx, addr);
    } else if (st->game == N64_GAME_MP2) {
        handled = Mp2AbiCall(ctx, addr);
    } else {
        handled = Mp3AbiCall(ctx, addr);
    }
    if (!handled) {
        st->unknown_call_cnt++;
        st->unknown_last_addr = addr;
        if (st->unknown_call_cnt <= 24U) {
            OSReport("n64_abi[mp%d]: unmapped call 0x%08X (a0=0x%08X a1=0x%08X)\n",
                     (int)st->game, (unsigned)addr,
                     (unsigned)ctx->r[4], (unsigned)ctx->r[5]);
        }
        ctx->r[2] = 0U;
    }
}

/* =========================================================================
 * Object Manager Shims
 * ========================================================================= */
void N64Abi_omInitObjMan(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 max_objs;

    st = &n64AbiState;
    max_objs = (s16)(ctx->r[4] & 0xFFFFU);
    if (max_objs <= 0 || max_objs > N64_ABI_OBJ_MAX) {
        max_objs = N64_ABI_OBJ_MAX;
    }
    st->obj_max = max_objs;
    ctx->r[2] = st->obj_pool_vaddr;
}

void N64Abi_omAddObj(N64CpuCtx *ctx)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    s16 prio;
    u16 mdlcnt;
    u16 mtncnt;
    s16 group;
    u32 func;
    s32 i;
    N64AbiObj *slot;
    u32 obj_vaddr;

    st = &n64AbiState;
    lay = st->layout;
    prio = (s16)(ctx->r[4] & 0xFFFFU);
    mdlcnt = (u16)(ctx->r[5] & 0xFFFFU);
    mtncnt = (u16)(ctx->r[6] & 0xFFFFU);
    group = (s16)(ctx->r[7] & 0xFFFFU);
    func = N64AbiArgStack32(ctx, 4);

    for (i = 0; i < st->obj_max; i++) {
        if (!st->objs[i].used) {
            break;
        }
    }
    if (i >= st->obj_max) {
        OSReport("n64_abi: omAddObj pool full\n");
        ctx->r[2] = 0U;
        return;
    }
    slot = &st->objs[i];
    memset(slot, 0, sizeof(N64AbiObj));
    slot->used = 1;
    slot->player_idx = -1;
    slot->custom_mot_state = -1;
    {
        s32 mi;
        for (mi = 0; mi < N64_PLAYER_MOT_MAX; mi++) {
            slot->custom_mot[mi] = -1;
        }
    }
    slot->idx = (s16)i;
    slot->prio = prio;
    slot->mdlcnt = mdlcnt;
    slot->mtncnt = mtncnt;
    slot->func_vaddr = func;

    obj_vaddr = st->obj_pool_vaddr + (u32)i * lay->om_obj_stride;
    slot->obj_vaddr = obj_vaddr;
    memset(n64_ptr(ctx, obj_vaddr), 0, lay->om_obj_stride);

    n64_wr16(ctx, obj_vaddr + 0x00U, 4U); /* stat = active */
    n64_wr16(ctx, obj_vaddr + 0x02U, (u16)i);
    n64_wr16(ctx, obj_vaddr + 0x04U, (u16)prio);
    n64_wr16(ctx, obj_vaddr + 0x0CU, (u16)group);
    n64_wr32(ctx, obj_vaddr + 0x14U, func);
    n64_wr_f32(ctx, obj_vaddr + 0x30U, 1.0f); /* scale.x */
    n64_wr_f32(ctx, obj_vaddr + 0x34U, 1.0f); /* scale.y */
    n64_wr_f32(ctx, obj_vaddr + 0x38U, 1.0f); /* scale.z */
    n64_wr16(ctx, obj_vaddr + 0x3CU, mdlcnt);
    n64_wr16(ctx, obj_vaddr + 0x44U, mtncnt);

    if (mdlcnt != 0U) {
        u32 j;
        slot->model_vaddr = N64HeapAlloc(st->mem, (u32)mdlcnt * 2U, 0x4D444C53U);
        n64_wr32(ctx, obj_vaddr + 0x40U, slot->model_vaddr);
        for (j = 0U; j < (u32)mdlcnt; j++) {
            n64_wr16(ctx, slot->model_vaddr + j * 2U, 0xFFFFU);
        }
    }
    if (mtncnt != 0U) {
        u32 j;
        slot->motion_vaddr = N64HeapAlloc(st->mem, (u32)mtncnt * 2U, 0x4D4F5453U);
        n64_wr32(ctx, obj_vaddr + 0x48U, slot->motion_vaddr);
        for (j = 0U; j < (u32)mtncnt; j++) {
            n64_wr16(ctx, slot->motion_vaddr + j * 2U, 0xFFFFU);
        }
    }

    n64_abi_insert_obj(st, slot);
    n64_wr16(ctx, obj_vaddr + 0x06U, (u16)slot->prev);
    n64_wr16(ctx, obj_vaddr + 0x08U, (u16)slot->next);

    if (group >= 0 && group < N64_ABI_GROUP_MAX && n64AbiGroups[group].objs_vaddr != 0U) {
        u32 g;
        N64AbiGroup *grp = &n64AbiGroups[group];
        for (g = 0U; g < (u32)grp->max; g++) {
            if (n64_rd32(ctx, grp->objs_vaddr + g * 4U) == 0U) {
                u32 gbase = 0U;
                n64_wr32(ctx, grp->objs_vaddr + g * 4U, obj_vaddr);
                n64_wr16(ctx, obj_vaddr + 0x0EU, (u16)g);
                grp->count++;
                if (st->game == N64_GAME_MP1) {
                    gbase = 0x800ED618U;
                } else if (st->game == N64_GAME_MP2) {
                    gbase = 0x800F9400U;
                } else if (st->game == N64_GAME_MP3) {
                    gbase = 0x800CD1E0U;
                }
                if (gbase != 0U) {
                    n64_wr16(ctx, gbase + (u32)group * 16U, grp->count);
                }
                break;
            }
        }
    }

    /* Detect omOutViewMulti registration by checking obj->work[0] later */
    ctx->r[2] = obj_vaddr;
}

void N64Abi_omDelObj(N64CpuCtx *ctx)
{
    N64AbiState *st;
    N64AbiObj *slot;
    u32 obj_vaddr;
    s16 group;
    u16 gidx;

    st = &n64AbiState;
    obj_vaddr = ctx->r[4];
    slot = n64_abi_find_obj(st, obj_vaddr);
    if (slot == NULL) {
        return;
    }
    group = (s16)n64_rd16s(ctx, obj_vaddr + 0x0CU);
    gidx = (u16)n64_rd16u(ctx, obj_vaddr + 0x0EU);
    if (group >= 0 && group < N64_ABI_GROUP_MAX && n64AbiGroups[group].objs_vaddr != 0U) {
        N64AbiGroup *grp = &n64AbiGroups[group];
        if (gidx < grp->max && n64_rd32(ctx, grp->objs_vaddr + (u32)gidx * 4U) == obj_vaddr) {
            u32 gbase = 0U;
            n64_wr32(ctx, grp->objs_vaddr + (u32)gidx * 4U, 0U);
            if (grp->count > 0U) {
                grp->count--;
            }
            if (st->game == N64_GAME_MP1) {
                gbase = 0x800ED618U;
            } else if (st->game == N64_GAME_MP2) {
                gbase = 0x800F9400U;
            } else if (st->game == N64_GAME_MP3) {
                gbase = 0x800CD1E0U;
            }
            if (gbase != 0U) {
                n64_wr16(ctx, gbase + (u32)group * 16U, grp->count);
            }
        }
    }
    if (slot->next >= 0) {
        st->objs[slot->next].prev = slot->prev;
    } else {
        st->obj_last = slot->prev;
    }
    if (slot->prev >= 0) {
        st->objs[slot->prev].next = slot->next;
    } else {
        st->obj_first = slot->next;
    }
    n64_wr16(ctx, obj_vaddr + 0x00U, 0U);
    if (slot->model_vaddr != 0U) {
        N64HeapFree(st->mem, slot->model_vaddr);
    }
    if (slot->motion_vaddr != 0U) {
        N64HeapFree(st->mem, slot->motion_vaddr);
    }
    slot->used = 0;
}

void N64Abi_omInitGroup(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u16 group = (u16)(ctx->r[4] & 0xFFFFU);
    u16 max_objs = (u16)(ctx->r[5] & 0xFFFFU);
    N64AbiGroup *grp;
    u32 i;

    if (group >= N64_ABI_GROUP_MAX) {
        return;
    }
    grp = &n64AbiGroups[group];
    if (grp->objs_vaddr != 0U) {
        N64HeapFree(st->mem, grp->objs_vaddr);
        grp->objs_vaddr = 0U;
    }
    if (grp->next_vaddr != 0U) {
        N64HeapFree(st->mem, grp->next_vaddr);
        grp->next_vaddr = 0U;
    }
    grp->count = 0U;
    grp->max = max_objs;
    if (max_objs > 0U) {
        grp->objs_vaddr = N64HeapAlloc(st->mem, (u32)max_objs * 4U, 0x4F4D4752U);
        grp->next_vaddr = N64HeapAlloc(st->mem, (u32)max_objs * 2U, 0x4F4D4752U);
        if (grp->next_vaddr != 0U) {
            for (i = 0U; i < (u32)max_objs; i++) {
                n64_wr16(ctx, grp->next_vaddr + i * 2U, (u16)(i + 1U));
            }
        }
    }
    {
        u32 gbase = 0U;
        if (st->game == N64_GAME_MP1) {
            gbase = 0x800ED618U;
        } else if (st->game == N64_GAME_MP2) {
            gbase = 0x800F9400U;
        } else if (st->game == N64_GAME_MP3) {
            gbase = 0x800CD1E0U;
        }
        if (gbase != 0U) {
            u32 gaddr = gbase + (u32)group * 16U;
            n64_wr16(ctx, gaddr + 0x00U, 0U);
            n64_wr16(ctx, gaddr + 0x02U, max_objs);
            n64_wr16(ctx, gaddr + 0x04U, 0U);
            n64_wr32(ctx, gaddr + 0x08U, grp->next_vaddr);
            n64_wr32(ctx, gaddr + 0x0CU, grp->objs_vaddr);
        }
    }
}

void N64Abi_omGetGroupList(N64CpuCtx *ctx)
{
    s16 group = (s16)(ctx->r[4] & 0xFFFFU);

    if (group >= 0 && group < N64_ABI_GROUP_MAX) {
        ctx->r[2] = n64AbiGroups[group].objs_vaddr;
    } else {
        ctx->r[2] = 0U;
    }
}

/* MP1 0x8005DB5C / MP2 0x80076D98 / MP3 0x80047DD4:
 * omGetGroupObj(s16 group, u16 idx) -> omObjData * */
void N64Abi_omGetGroupObj(N64CpuCtx *ctx)
{
    s16 group = (s16)(ctx->r[4] & 0xFFFFU);
    u16 idx = (u16)(ctx->r[5] & 0xFFFFU);

    if (group >= 0 && group < N64_ABI_GROUP_MAX &&
        n64AbiGroups[group].objs_vaddr != 0U && idx < n64AbiGroups[group].max) {
        ctx->r[2] = n64_rd32(ctx, n64AbiGroups[group].objs_vaddr + (u32)idx * 4U);
    } else {
        ctx->r[2] = 0U;
    }
}

void N64Abi_omSetStat(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    u16 stat = (u16)(ctx->r[5] & 0xFFFFU);

    if (obj_vaddr != 0U) {
        n64_wr16(ctx, obj_vaddr, stat);
    }
}

void N64Abi_omSetStatBit(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u16 bit;

    obj_vaddr = ctx->r[4];
    bit = (u16)(ctx->r[5] & 0xFFFFU);
    if (obj_vaddr != 0U) {
        u16 cur = (u16)n64_rd16u(ctx, obj_vaddr);
        n64_wr16(ctx, obj_vaddr, (u16)(cur | bit));
    }
}

void N64Abi_omResetStatBit(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u16 bit;

    obj_vaddr = ctx->r[4];
    bit = (u16)(ctx->r[5] & 0xFFFFU);
    if (obj_vaddr != 0U) {
        u16 cur = (u16)n64_rd16u(ctx, obj_vaddr);
        n64_wr16(ctx, obj_vaddr, (u16)(cur & (u16)(~bit)));
    }
}

void N64Abi_omSetTra(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        n64_wr32(ctx, obj_vaddr + 0x18U, ctx->r[5]);
        n64_wr32(ctx, obj_vaddr + 0x1CU, ctx->r[6]);
        n64_wr32(ctx, obj_vaddr + 0x20U, ctx->r[7]);
    }
}

void N64Abi_omSetRot(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        n64_wr32(ctx, obj_vaddr + 0x24U, ctx->r[5]);
        n64_wr32(ctx, obj_vaddr + 0x28U, ctx->r[6]);
        n64_wr32(ctx, obj_vaddr + 0x2CU, ctx->r[7]);
    }
}

void N64Abi_omSetSca(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        n64_wr32(ctx, obj_vaddr + 0x30U, ctx->r[5]);
        n64_wr32(ctx, obj_vaddr + 0x34U, ctx->r[6]);
        n64_wr32(ctx, obj_vaddr + 0x38U, ctx->r[7]);
    }
}

static N64AbiPrc *n64_abi_prc_find(u32 proc_vaddr)
{
    s32 i;

    if (proc_vaddr == 0U) {
        return NULL;
    }
    for (i = 0; i < N64_ABI_PRC_MAX; i++) {
        if (n64AbiPrcs[i].used && n64AbiPrcs[i].proc_vaddr == proc_vaddr) {
            return &n64AbiPrcs[i];
        }
    }
    return NULL;
}

static void n64_abi_prc_cleanup_slot(N64AbiState *st, N64AbiPrc *p)
{
    if (p == NULL || !p->used) {
        return;
    }
    if (st != NULL && st->mem != NULL) {
        if (p->stack_vaddr != 0U) {
            N64HeapFree(st->mem, p->stack_vaddr);
            p->stack_vaddr = 0U;
        }
        if (p->proc_vaddr != 0U) {
            N64HeapFree(st->mem, p->proc_vaddr);
            p->proc_vaddr = 0U;
        }
    }
    p->mp4_prc = NULL;
    p->used = 0;
    p->killing = 0;
    p->func_vaddr = 0U;
    p->dtor_vaddr = 0U;
    p->parent_idx = -1;
}

static void n64_abi_prc_kill_slot(N64AbiState *st, N64AbiPrc *p)
{
    s32 idx;
    s32 i;
    HUPROCESS *mp4_prc;

    if (p == NULL || !p->used || p->killing) {
        return;
    }
    p->killing = 1;
    idx = (s32)(p - n64AbiPrcs);

    /* Recursively kill linked child processes first */
    for (i = 0; i < N64_ABI_PRC_MAX; i++) {
        if (n64AbiPrcs[i].used && n64AbiPrcs[i].parent_idx == idx) {
            n64_abi_prc_kill_slot(st, &n64AbiPrcs[i]);
        }
    }

    /* Run registered N64 destructor callback while Process struct is still valid */
    if (p->dtor_vaddr != 0U && st != NULL && st->initialized && !st->ended) {
        u32 dtor = p->dtor_vaddr;
        N64CpuCtx *saved_cpu = st->cpu;
        N64AbiPrc *saved_prc = n64AbiCurPrc;
        p->dtor_vaddr = 0U;
        st->cpu = &p->cpu;
        n64AbiCurPrc = p;
        n64_invoke(&p->cpu, dtor, 0U, 0U, 0U, 0U);
        st->cpu = saved_cpu;
        n64AbiCurPrc = saved_prc;
    }

    /* Self-kill defers HuPrcEnd() to the next HuPrcVSleep/HuPrcSleep or trampoline return */
    if (p == n64AbiCurPrc) {
        return;
    }
    mp4_prc = p->mp4_prc;
    n64_abi_prc_cleanup_slot(st, p);
    if (mp4_prc != NULL) {
        HuPrcKill(mp4_prc);
    }
}

static void n64_abi_prc_kill_all(N64AbiState *st)
{
    s32 i;

    for (i = 0; i < N64_ABI_PRC_MAX; i++) {
        N64AbiPrc *p = &n64AbiPrcs[i];
        HUPROCESS *mp4_prc;
        if (!p->used) {
            continue;
        }
        p->killing = 1;
        if (p == n64AbiCurPrc) {
            continue;
        }
        mp4_prc = p->mp4_prc;
        n64_abi_prc_cleanup_slot(st, p);
        if (mp4_prc != NULL) {
            HuPrcKill(mp4_prc);
        }
    }
}

static void n64_abi_prc_trampoline(void)
{
    HUPROCESS *self = HuPrcCurrentGet();
    N64AbiPrc *p = (self != NULL) ? (N64AbiPrc *)self->user_data : NULL;
    N64AbiState *st = &n64AbiState;

    if (p == NULL || !p->used || p->func_vaddr == 0U || !st->initialized || st->ended) {
        HuPrcEnd();
        return;
    }
    st->cpu = &p->cpu;
    n64AbiCurPrc = p;
    n64_invoke(&p->cpu, p->func_vaddr, 0U, 0U, 0U, 0U);
    if (p->used && !p->killing) {
        n64_abi_prc_kill_slot(st, p);
    }
    st->cpu = n64AbiMainCpu;
    n64AbiCurPrc = NULL;
    n64_abi_prc_cleanup_slot(st, p);
    HuPrcEnd();
}

void N64Abi_omPrcCreate(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 func = ctx->r[4];
    u32 req_stack = ctx->r[6];
    u32 n64_stack;
    u32 proc_vaddr;
    u32 stack_vaddr;
    HUPROCESS *parent;
    HUPROCESS *mp4_prc;
    N64AbiPrc *p;
    s32 i;

    if (func == 0U || st->mem == NULL) {
        ctx->r[2] = 0U;
        return;
    }
    p = NULL;
    for (i = 0; i < N64_ABI_PRC_MAX; i++) {
        if (!n64AbiPrcs[i].used) {
            p = &n64AbiPrcs[i];
            break;
        }
    }
    if (p == NULL) {
        OSReport("n64_abi: omPrcCreate pool full\n");
        ctx->r[2] = 0U;
        return;
    }
    if (req_stack > 0U && req_stack <= 0x1000U) {
        n64_stack = 0x1000U;
    } else if (req_stack > 0x1000U && req_stack <= 0x8000U) {
        n64_stack = (req_stack + 0xFFU) & ~0xFFU;
    } else {
        n64_stack = N64_ABI_PRC_N64_STACK;
    }
    proc_vaddr = N64HeapAlloc(st->mem, N64_ABI_PRC_STRUCT_SZ, 0x50524353U);
    stack_vaddr = N64HeapAlloc(st->mem, n64_stack, 0x5052434BU);
    if (proc_vaddr == 0U || stack_vaddr == 0U) {
        if (proc_vaddr != 0U) {
            N64HeapFree(st->mem, proc_vaddr);
        }
        if (stack_vaddr != 0U) {
            N64HeapFree(st->mem, stack_vaddr);
        }
        ctx->r[2] = 0U;
        return;
    }

    memset(p, 0, sizeof(N64AbiPrc));
    p->used = 1;
    p->killing = 0;
    p->parent_idx = -1;
    p->func_vaddr = func;
    p->dtor_vaddr = 0U;
    p->proc_vaddr = proc_vaddr;
    p->stack_vaddr = stack_vaddr;
    p->stack_size = n64_stack;
    p->cpu.mem = st->mem;
    p->cpu.r[28] = ctx->r[28];
    p->cpu.r[29] = (stack_vaddr + n64_stack - 0x40U) & ~0x7U;

    parent = N64ObjManGet();
    if (parent == NULL) {
        parent = HuPrcCurrentGet();
    }
    mp4_prc = HuPrcChildCreate(n64_abi_prc_trampoline, 200,
        (req_stack <= 0x1000U) ? 0x2000 : 0x4000, 0, parent);
    if (mp4_prc == NULL) {
        mp4_prc = HuPrcChildCreate(n64_abi_prc_trampoline, 200, 0x1800, 0, parent);
    }
    if (mp4_prc == NULL) {
        n64_abi_prc_cleanup_slot(st, p);
        ctx->r[2] = 0U;
        return;
    }
    mp4_prc->user_data = p;
    p->mp4_prc = mp4_prc;
    ctx->r[2] = proc_vaddr;
}

void N64Abi_omPrcKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 proc_vaddr = ctx->r[4];
    N64AbiPrc *p;

    ctx->r[2] = 0U;
    if (proc_vaddr == 0U) {
        p = n64AbiCurPrc;
    } else {
        p = n64_abi_prc_find(proc_vaddr);
    }
    if (p != NULL && !p->killing) {
        n64_abi_prc_kill_slot(st, p);
        if (p == n64AbiCurPrc) {
            st->cpu = n64AbiMainCpu;
            n64AbiCurPrc = NULL;
            n64_abi_prc_cleanup_slot(st, p);
            HuPrcEnd();
        }
    }
}

void N64Abi_HuPrcCurrentGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;

    if (n64AbiCurPrc != NULL) {
        ctx->r[2] = n64AbiCurPrc->proc_vaddr;
        return;
    }
    if (n64AbiMainProcVaddr == 0U && st->mem != NULL) {
        n64AbiMainProcVaddr = N64HeapAlloc(st->mem, N64_ABI_PRC_STRUCT_SZ, 0x5052434DU);
    }
    ctx->r[2] = n64AbiMainProcVaddr;
}

void N64Abi_HuPrcChildLink(N64CpuCtx *ctx)
{
    N64AbiPrc *parent = n64_abi_prc_find(ctx->r[4]);
    N64AbiPrc *child = n64_abi_prc_find(ctx->r[5]);

    if (parent != NULL && child != NULL && parent != child) {
        child->parent_idx = (s16)(parent - n64AbiPrcs);
    }
}

void N64Abi_HuPrcDestructorSet(N64CpuCtx *ctx)
{
    N64AbiPrc *p = (ctx->r[4] != 0U) ? n64_abi_prc_find(ctx->r[4]) : n64AbiCurPrc;

    if (p != NULL) {
        p->dtor_vaddr = ctx->r[5];
    }
}

static void n64_abi_prc_sleep_frames(N64CpuCtx *ctx, s32 frames)
{
    N64AbiState *st = &n64AbiState;
    N64AbiPrc *p = n64AbiCurPrc;
    u32 target;

    if (p == NULL) {
        ctx->r[2] = 0U;
        return;
    }
    if (frames < 1) {
        frames = 1;
    }
    target = N64FrameCount + (u32)frames;
    st->cpu = n64AbiMainCpu;
    n64AbiCurPrc = NULL;
    while (N64FrameCount < target) {
        if (!st->initialized || st->ended || !p->used || p->killing) {
            break;
        }
        HuPrcVSleep();
    }
    if (!st->initialized || st->ended || !p->used || p->killing) {
        n64_abi_prc_cleanup_slot(st, p);
        HuPrcEnd();
        return;
    }
    st->cpu = &p->cpu;
    n64AbiCurPrc = p;
    ctx->r[2] = 0U;
}

void N64Abi_HuPrcVSleep(N64CpuCtx *ctx)
{
    n64_abi_prc_sleep_frames(ctx, 1);
}

void N64Abi_HuPrcSleep(N64CpuCtx *ctx)
{
    s32 frames = (s32)ctx->r[4];

    n64_abi_prc_sleep_frames(ctx, frames);
}

void N64Abi_HuPrcChildWatch(N64CpuCtx *ctx)
{
    N64AbiPrc *self = n64AbiCurPrc;
    s16 self_idx;
    s32 i;
    s32 has_child;

    if (self == NULL) {
        ctx->r[2] = 0U;
        return;
    }
    self_idx = (s16)(self - n64AbiPrcs);
    for (;;) {
        has_child = 0;
        for (i = 0; i < N64_ABI_PRC_MAX; i++) {
            if (n64AbiPrcs[i].used && !n64AbiPrcs[i].killing &&
                n64AbiPrcs[i].parent_idx == self_idx) {
                has_child = 1;
                break;
            }
        }
        if (!has_child) {
            break;
        }
        n64_abi_prc_sleep_frames(ctx, 1);
        if (n64AbiCurPrc != self) {
            return;
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_omOutView(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 obj_vaddr = ctx->r[4];

    st->cam_multi_used = 0;
    if (lay != NULL && lay->cam_center != 0U && lay->cam_rot != 0U && lay->cam_zoom != 0U) {
        N64Center.x = n64_rd_f32(ctx, lay->cam_center + 0U);
        N64Center.y = n64_rd_f32(ctx, lay->cam_center + 4U);
        N64Center.z = n64_rd_f32(ctx, lay->cam_center + 8U);
        N64CRot.x = n64_rd_f32(ctx, lay->cam_rot + 0U);
        N64CRot.y = n64_rd_f32(ctx, lay->cam_rot + 4U);
        N64CRot.z = n64_rd_f32(ctx, lay->cam_rot + 8U);
        N64CZoom = n64_rd_f32(ctx, lay->cam_zoom);
        n64AbiCams[0].direct = 0;
        n64_abi_sync_cam_tbl(st, 0);
    }
    /* Invoke omOutViewEyeTgt per-frame callback cb(work_vaddr) when attached to a live omObj */
    if (lay != NULL && obj_vaddr != 0U && n64_abi_find_obj(st, obj_vaddr) != NULL) {
        u32 work_vaddr = n64_rd32(ctx, obj_vaddr + lay->om_data_off);
        if (work_vaddr != 0U) {
            u32 cb = n64_rd32(ctx, work_vaddr + 0x2CU);
            if (cb != 0U) {
                n64_invoke(ctx, cb, work_vaddr, 0U, 0U, 0U);
            }
        }
    }
}

/* MP2 0x8007A27C / 0x8007A2CC, MP3 0x8004B760 / 0x8004B7B0:
 * omOutViewEyeTgt(s16 prio, s16 mode, void *cb, f32 fov, Vec *eye, Vec *tgt)
 * Converts eye/target into Center/CRot/CZoom, sets perspective, and spawns
 * an omOutView camera object with a 0x34-byte work struct. */
void N64Abi_omOutViewEyeTgt(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    s16 prio = (s16)(ctx->r[4] & 0xFFFFU);
    s16 mode = (s16)(ctx->r[5] & 0xFFFFU);
    u32 cb = ctx->r[6];
    u32 fov_bits = ctx->r[7];
    u32 eye_vaddr = N64AbiArgStack32(ctx, 4);
    u32 tgt_vaddr = N64AbiArgStack32(ctx, 5);
    f32 ex, ey, ez, tx, ty, tz;
    f32 dx, dy, dz, zoom, ang_y, hx, rot_x, rot_y;
    u32 saved_r4, saved_r5, saved_r6, saved_r7, saved_s4;
    u32 tick_fn;
    u32 obj_vaddr;
    u32 work_vaddr;

    if (lay == NULL) {
        return;
    }
    if (st->game == N64_GAME_MP2) {
        n64_wr_f32(ctx, 0x8010270CU, 0.0f);
        n64_wr_f32(ctx, 0x80102710U, 1.0f);
        n64_wr_f32(ctx, 0x80102714U, 0.0f);
    }
    /* MP3 0x8004BCE4 / MP2 0x8007A7FC (HuSprDirectGbiDraw) draws the hidden backdrop esprite
     * (mode = espr slot) directly behind the 3D scene; re-enable it on background layer 0x7F
     * (m324, m359, m361, m203, m229, m242, m245 Honeycomb Havoc, etc.). */
    if ((st->game == N64_GAME_MP3 && cb == 0x8004BCE4U) ||
        (st->game == N64_GAME_MP2 && cb == 0x8007A7FCU)) {
        s16 bg_grp = -1;
        if (mode >= N64_ABI_SPR_GRP_MAX && mode < N64_ABI_SPR_GRP_MAX + st->espr_cnt) {
            bg_grp = st->esprs[mode - N64_ABI_SPR_GRP_MAX].mp4_spr_grp;
        } else if (mode >= 0 && mode < st->espr_cnt) {
            bg_grp = st->esprs[mode].mp4_spr_grp;
        } else if (mode >= 0 && mode < N64_ABI_SPR_GRP_MAX && st->spr_grps[mode].used) {
            bg_grp = st->spr_grps[mode].mp4_grp;
        }
        if (bg_grp >= 0) {
            HuSprGrpDrawNoSet(bg_grp, 0x7F);
            HuSprDrawNoSet(bg_grp, 0, 0x7F);
            HuSprPriSet(bg_grp, 0, 0x7FFF);
            HuSprPosSet(bg_grp, 0, N64_SCR_X(160.0f), N64_SCR_Y(120.0f));
            HuSprScaleSet(bg_grp, 0, 1.8f, 2.0f);
            HuSprAttrReset(bg_grp, 0, HUSPR_ATTR_DISPOFF);
        }
    }

    zoom = 500.0f;
    if (eye_vaddr != 0U && tgt_vaddr != 0U &&
        lay->cam_center != 0U && lay->cam_rot != 0U && lay->cam_zoom != 0U) {
        ex = n64_rd_f32(ctx, eye_vaddr + 0U);
        ey = n64_rd_f32(ctx, eye_vaddr + 4U);
        ez = n64_rd_f32(ctx, eye_vaddr + 8U);
        tx = n64_rd_f32(ctx, tgt_vaddr + 0U);
        ty = n64_rd_f32(ctx, tgt_vaddr + 4U);
        tz = n64_rd_f32(ctx, tgt_vaddr + 8U);
        dx = ex - tx;
        dy = ey - ty;
        dz = ez - tz;
        zoom = (f32)sqrt((double)(dx * dx + dy * dy + dz * dz));
        ang_y = N64Atan2d(dz, dx);
        rot_y = -(ang_y - 90.0f);
        hx = dx * N64Cosd(-ang_y) - dz * N64Sind(-ang_y);
        rot_x = -N64Atan2d(dy, hx);

        n64_wr_f32(ctx, lay->cam_center + 0U, tx);
        n64_wr_f32(ctx, lay->cam_center + 4U, ty);
        n64_wr_f32(ctx, lay->cam_center + 8U, tz);
        n64_wr_f32(ctx, lay->cam_rot + 0U, rot_x);
        n64_wr_f32(ctx, lay->cam_rot + 4U, rot_y);
        n64_wr_f32(ctx, lay->cam_rot + 8U, 0.0f);
        n64_wr_f32(ctx, lay->cam_zoom, zoom);
    }

    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    saved_s4 = n64_rd32(ctx, ctx->r[29] + 0x10U);

    if (st->game == N64_GAME_MP3) {
        tick_fn = 0x8004B340U;
    } else if (st->game == N64_GAME_MP2) {
        tick_fn = 0x80079E60U;
    } else {
        tick_fn = 0x8005EB1CU;
    }

    ctx->r[4] = (u32)(s32)prio;
    ctx->r[5] = 0U;
    ctx->r[6] = 0U;
    ctx->r[7] = 0xFFFFFFFFU;
    n64_wr32(ctx, ctx->r[29] + 0x10U, tick_fn);
    N64Abi_omAddObj(ctx);
    obj_vaddr = ctx->r[2];

    if (obj_vaddr != 0U) {
        u16 stat = (u16)n64_rd16u(ctx, obj_vaddr + 0x00U);
        n64_wr16(ctx, obj_vaddr + 0x00U, (u16)(stat | 0x00A0U));
        work_vaddr = N64HeapAlloc(st->mem, 0x34U, 0x43414D57U);
        if (work_vaddr != 0U) {
            memset(n64_ptr(ctx, work_vaddr), 0, 0x34U);
            n64_wr16(ctx, work_vaddr + 0x00U, (u16)mode);
            n64_wr_f32(ctx, work_vaddr + 0x14U, zoom);
            n64_wr32(ctx, work_vaddr + 0x2CU, cb);
            n64_wr32(ctx, obj_vaddr + lay->om_data_off, work_vaddr);
        }
    }

    ctx->r[4] = 0U;
    ctx->r[5] = fov_bits;
    ctx->r[6] = 0x42A00000U; /* 80.0f */
    ctx->r[7] = 0x45FA0000U; /* 8000.0f */
    N64Abi_CamPerspectiveSet(ctx);

    n64_wr32(ctx, ctx->r[29] + 0x10U, saved_s4);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;

    N64Abi_omOutView(ctx);
}

void N64Abi_omOutViewMulti(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 obj_vaddr = ctx->r[4];
    s32 n = 1;
    s32 i;

    if (obj_vaddr != 0U) {
        if (st->game == N64_GAME_MP3) {
            n = (s32)n64_rd32(ctx, obj_vaddr + 0x4CU);
        } else {
            n = (s32)n64_rd8u(ctx, obj_vaddr + 0x4CU);
        }
    }
    if (n > N64_CAM_MAX) {
        n = N64_CAM_MAX;
    }
    if (n > 1) {
        if (!st->cam_multi_used) {
            N64CameraMultiInit(n);
        }
    }
    st->cam_multi_used = 1;
    if (lay != NULL && lay->cam_center_m != 0U && lay->cam_rot_m != 0U && lay->cam_zoom_m != 0U) {
        for (i = 0; i < n; i++) {
            N64CenterM[i].x = n64_rd_f32(ctx, lay->cam_center_m + (u32)(i * 12) + 0U);
            N64CenterM[i].y = n64_rd_f32(ctx, lay->cam_center_m + (u32)(i * 12) + 4U);
            N64CenterM[i].z = n64_rd_f32(ctx, lay->cam_center_m + (u32)(i * 12) + 8U);
            N64CRotM[i].x = n64_rd_f32(ctx, lay->cam_rot_m + (u32)(i * 12) + 0U);
            N64CRotM[i].y = n64_rd_f32(ctx, lay->cam_rot_m + (u32)(i * 12) + 4U);
            N64CRotM[i].z = n64_rd_f32(ctx, lay->cam_rot_m + (u32)(i * 12) + 8U);
            N64CZoomM[i] = n64_rd_f32(ctx, lay->cam_zoom_m + (u32)(i * 4));
            n64AbiCams[i].direct = 0;
            n64_abi_sync_cam_tbl(st, i);
        }
    }
}

void N64Abi_omPauseStatGet(N64CpuCtx *ctx)
{
    ctx->r[2] = 0U;
}

void N64Abi_omGameSysInit(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    s32 i;

    if (lay->gw_player_addr != 0U) {
        for (i = 0; i < 4; i++) {
            u32 paddr = lay->gw_player_addr + (u32)i * lay->gw_player_stride;
            n64_wr16(ctx, paddr + lay->gw_bonus_off, 0U);
        }
    }
}

void N64Abi_omVibrate(N64CpuCtx *ctx)
{
    s16 player = (s16)(ctx->r[4] & 0xFFFFU);
    s16 dur = (s16)(ctx->r[5] & 0xFFFFU);
    s16 off = (s16)(ctx->r[6] & 0xFFFFU);
    s16 on = (s16)(ctx->r[7] & 0xFFFFU);

    if (player >= 0 && player < 4 && !GWPlayerCfg[player].iscom) {
        omVibrate(player, dur * 2, off * 2, on * 2);
    }
}

void N64Abi_omOvlReturnEx(N64CpuCtx *ctx)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    s32 i;
    s32 duel_winner;
    s32 duel_ties;
    s32 max_bonus;

    st = &n64AbiState;
    if (st->ended) {
        return;
    }
    st->ended = 1;
    lay = st->layout;
    duel_winner = -1;
    duel_ties = 0;
    max_bonus = 0;

    if (lay->gw_player_addr != 0U) {
        s32 is_mp3_game_guy = (st->game == N64_GAME_MP3 && st->ovl_id >= 66 && st->ovl_id <= 69);

        for (i = 0; i < 4; i++) {
            u32 paddr = lay->gw_player_addr + (u32)i * lay->gw_player_stride;
            s16 bonus = (s16)n64_rd16s(ctx, paddr + lay->gw_bonus_off);
            s16 coin_mg = 0;

            if (st->game == N64_GAME_MP2) {
                coin_mg = (s16)n64_rd16s(ctx, paddr + 0x0AU);
            } else if (st->game == N64_GAME_MP3) {
                coin_mg = (s16)n64_rd16s(ctx, paddr + 0x06U);
            }

            if (st->game == N64_GAME_MP1 && mp1MgState.active && !_CheckFlag(FLAG_ID_MAKE(1, 12))) {
                mp1MgState.coins[i] = bonus;
            } else if (st->kind == N64_ABI_KIND_BATTLE) {
                /* MP2/MP3 Battle minigames write 0..3 rank (0=1st, 3=4th) into bonusCoin,
                 * matching MP4 resultDll's rank[GWPlayerCoinWinGet(i)]. Clamp for safety. */
                s16 rank = bonus;
                if (rank < 0) {
                    rank = 0;
                } else if (rank > 3) {
                    rank = 3;
                }
                if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
                    GWPlayerCoinWinSet(i, rank);
                }
            } else if (is_mp3_game_guy) {
                /* Game Guy writes multiplier (0 on loss, 2..64 on win) to bonus and coins to coin_mg */
                if (bonus > 0) {
                    s32 prize = (coin_mg > 0) ? (s32)coin_mg : (s32)bonus;
                    N64BonusCoinAdd(i, prize);
                }
            } else {
                s32 total = (bonus > 0 ? (s32)bonus : 0) + (coin_mg > 0 ? (s32)coin_mg : 0);
                if (total > 0) {
                    N64BonusCoinAdd(i, total);
                } else if (st->game == N64_GAME_MP1 && st->ovl_id == 28 && bonus < 0 &&
                           !_CheckFlag(FLAG_ID_MAKE(1, 12))) {
                    s32 nc = (s32)GWPlayer[i].coins + (s32)bonus;
                    if (nc < 0) {
                        nc = 0;
                    }
                    GWPlayer[i].coins = (s16)nc;
                }
                if (bonus > 0) {
                    if (bonus > max_bonus) {
                        max_bonus = bonus;
                        duel_winner = i;
                        duel_ties = 1;
                    } else if (bonus == max_bonus) {
                        duel_ties++;
                    }
                }
            }
        }
    }
    if (duel_ties > 1) {
        duel_winner = -1;
    }
    if (st->game == N64_GAME_MP1 && mp1MgState.active && !_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        mp1MgState.done = 1;
    }
    if (st->kind == N64_ABI_KIND_DUEL) {
        if (st->game == N64_GAME_MP2) {
            s32 mp2_win = (s32)n64_rd32(ctx, 0x800FC880U);
            if (mp2_win >= 0 && mp2_win < 4) {
                duel_winner = mp2_win;
            } else {
                duel_winner = -1;
            }
        }
        N64DuelResultSet(duel_winner);
    }
    Mp3WinShutdown();
    n64_abi_prc_kill_all(st);
    N64OvlReturn();
}

/* =========================================================================
 * Models, Motions, Characters (All 24 Chars/Skins/Guests) & CharHook
 * ========================================================================= */
/* Exact MainFS folder -> N64 character ID mapping (Peach is folder 6 in MP1, 7 in MP2/MP3!) */
static s32 n64_abi_dir_to_n64_chr(s32 game, s32 dir)
{
    static const s8 coreDirToChr[6] = { 0, 1, 3, 4, 5, 2 }; /* Mario,Luigi,Yoshi,Wario,DK,Peach */

    if (game == N64_GAME_MP1) {
        if (dir >= 1 && dir <= 6) {
            return coreDirToChr[dir - 1];
        }
        return -1;
    }
    if (dir >= 2 && dir <= 7) {
        return coreDirToChr[dir - 2];
    }
    if (game == N64_GAME_MP3) {
        if (dir == 8) {
            return 6; /* Waluigi */
        }
        if (dir == 9) {
            return 7; /* Daisy */
        }
    }
    return -1;
}

static s32 n64_abi_n64_chr_to_dir(s32 game, s32 n64_chr)
{
    static const s8 mp1Dirs[6] = { 1, 2, 6, 3, 4, 5 };
    static const s8 mp23Dirs[8] = { 2, 3, 7, 4, 5, 6, 8, 9 };

    if (game == N64_GAME_MP1) {
        if (n64_chr >= 0 && n64_chr < 6) {
            return mp1Dirs[n64_chr];
        }
        return 1;
    }
    if (n64_chr >= 0 && n64_chr < 8) {
        return mp23Dirs[n64_chr];
    }
    return 2;
}

static s32 n64_abi_mp4_chr_from_n64(s32 n64_chr)
{
    if (n64_chr >= 0 && n64_chr < 8 && n64AbiChrToPlayer[n64_chr] >= 0) {
        return GWPlayerCfg[n64AbiChrToPlayer[n64_chr]].character;
    }
    if (n64AbiState.game == N64_GAME_MP3) {
        if (n64_chr == 6) {
            return 7; /* MP3 Waluigi -> MP4 Waluigi */
        }
        if (n64_chr == 7) {
            return 6; /* MP3 Daisy -> MP4 Daisy */
        }
    }
    return (n64_chr >= 0 && n64_chr < 8) ? n64_chr : 0;
}

static s32 n64_abi_char_player_from_dir(N64AbiState *st, s32 dir)
{
    s32 n64_chr = n64_abi_dir_to_n64_chr(st->game, dir);

    if (n64_chr < 0 || n64_chr >= 8) {
        return -1;
    }
    if (n64AbiChrToPlayer[n64_chr] >= 0) {
        return (s32)n64AbiChrToPlayer[n64_chr];
    }
    return -1;
}

static void n64_abi_mot_len_sync(N64CpuCtx *ctx, s32 mot_handle, s16 mp4_mot, s16 mp4_mdl);

static s32 n64_abi_is_char_mesh_idx(s32 game, s32 dir, s32 file_idx)
{
    if (game == N64_GAME_MP2) {
        return (file_idx == 0xD1 || file_idx == 0xD2 || file_idx == 0xD3);
    }
    if (game == N64_GAME_MP3) {
        if (dir == 9) {
            return (file_idx >= 0x00 && file_idx <= 0x03);
        }
        return (file_idx == 0xA0 || file_idx == 0xA1 || file_idx == 0xA2);
    }
    return 1;
}

static void n64_abi_sync_embedded_mot(N64CpuCtx *ctx, N64AbiState *st, s16 hmf_id)
{
    s16 mp4_mdl;
    s32 mot_idx;
    u32 base;

    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || st->hmf_pool_vaddr == 0U) {
        return;
    }
    if (st->hmfs[hmf_id].is_char) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX || Hu3DData[mp4_mdl].motId < 0) {
        return;
    }
    st->hmfs[hmf_id].embed_mot = Hu3DData[mp4_mdl].motId;
    st->hmfs[hmf_id].cur_mot = Hu3DData[mp4_mdl].motId;
    mot_idx = (st->game == N64_GAME_MP1) ? (32 + ((s32)hmf_id % 96)) : (s32)hmf_id;
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    if (st->game == N64_GAME_MP1) {
        n64_wr16(ctx, base + 0x08U, (u16)mot_idx);
    } else {
        n64_wr8(ctx, base + 0x02U, (u32)mot_idx & 0xFFU);
        st->hmfs[hmf_id].last_ram_mot_id = (u8)(mot_idx & 0xFF);
    }
    n64_abi_mot_len_sync(ctx, mot_idx, st->hmfs[hmf_id].embed_mot, mp4_mdl);
}

static s16 n64_abi_create_char_mp4_mdl(N64AbiState *st, s32 dir, s32 file_idx,
    u32 init_attr, s32 chr)
{
    s16 mp4_mdl;
    s32 k;
    s32 already_owned = 0;

    (void)dir;
    (void)file_idx;
    mp4_mdl = N64ChrModelCreate(chr);
    if (mp4_mdl < 0) {
        return -1;
    }
    for (k = 0; k < N64_ABI_HMF_MAX; k++) {
        if (st->hmfs[k].used && st->hmfs[k].mp4_mdl == mp4_mdl) {
            already_owned = 1;
            break;
        }
    }
    if (already_owned) {
        /* Hidden secondary LOD / face-swap slots (e.g. MP3 0xA0 created with DISPOFF)
         * alias the existing character mp4_mdl without spawning a duplicate body;
         * alias-aware guards in SyncOut/Model*Set ensure hidden slots never clobber
         * a visible slot, while still allowing finish-line LOD swaps (e.g. Cosmic Coaster). */
        if (init_attr & 4U) {
            return mp4_mdl;
        }
        {
            s16 link = N64ModelLink(mp4_mdl);
            if (link >= 0) {
                /* Hu3DModelLink copies attr/motAttr from the source model; clear
                 * DISPOFF and PAUSE so victory-screen clones of hidden gameplay
                 * models (e.g. Mecha Marathon) render visibly. */
                N64ModelDispSet(link, 1);
                Hu3DModelAttrReset(link, HU3D_MOTATTR_PAUSE);
            }
            return link;
        }
    }
    return mp4_mdl;
}

static void n64_abi_apply_init_attr(N64CpuCtx *ctx, N64AbiState *st, s16 hmf_id, u32 init_attr)
{
    if (init_attr != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr32(ctx, base + st->layout->hmf_attr_off, init_attr);
        st->hmfs[hmf_id].last_attr = init_attr;
        /* Bit 4 = DISPOFF; bit 0x00080000 = MP3 Z-only occluder / no-color-write */
        if (st->hmfs[hmf_id].mp4_mdl >= 0) {
            if ((init_attr & 0x00080004U) != 0U) {
                if (!n64_abi_hmf_has_visible_alias(st, hmf_id, st->hmfs[hmf_id].mp4_mdl)) {
                    N64ModelDispSet(st->hmfs[hmf_id].mp4_mdl, 0);
                }
            } else {
                N64ModelDispSet(st->hmfs[hmf_id].mp4_mdl, 1);
            }
            Hu3DModelLayerSet(st->hmfs[hmf_id].mp4_mdl, (s16)((init_attr >> 10) & 7U));
        }
    }
}

/* Build N64 SpatialGrid collision vertex/polygon tables from a non-character HSF
 * so MP1/MP2/MP3 spatial-grid ground queries (Bumper Balls + 12 other games) work. */
static void n64_abi_build_hmf_col(N64AbiState *st, s16 hmf_id)
{
    N64AbiHmf *hmf;
    HSFDATA *hsf;
    N64CpuCtx *cpu;
    u32 total_v = 0U;
    u32 total_t = 0U;
    s32 oi;
    u32 vtx_vaddr;
    u32 poly_vaddr;
    u32 vcur = 0U;
    u32 tcur = 0U;
    u16 poly_attr = 0x0200U;
    u32 base;
    u32 hmf_ptr;
    u32 vtx_ptr_off;

    if (st == NULL || st->mem == NULL || st->cpu == NULL ||
        hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    hmf = &st->hmfs[hmf_id];
    if (!hmf->used || hmf->is_char || hmf->mp4_mdl < 0 || hmf->mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[hmf->mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 0) {
        return;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj = &hsf->object[oi];
        s32 fi;
        if (obj->type != HSF_OBJ_MESH || obj->mesh.vertex == NULL || obj->mesh.face == NULL ||
            obj->mesh.vertex->data == NULL || obj->mesh.face->data == NULL) {
            continue;
        }
        if (obj->mesh.vertex->count <= 0 || obj->mesh.face->count <= 0) {
            continue;
        }
        total_v += (u32)obj->mesh.vertex->count;
        for (fi = 0; fi < obj->mesh.face->count; fi++) {
            HSFFACE *f = &((HSFFACE *)obj->mesh.face->data)[fi];
            s16 ft = (s16)(f->type & HSF_FACE_MASK);
            if (ft == HSF_FACE_TRI) {
                total_t += 1U;
            } else if (ft == HSF_FACE_QUAD) {
                total_t += 2U;
            }
        }
    }
    if (total_v == 0U || total_t == 0U || total_v > 4096U || total_t > 4096U) {
        return;
    }
    vtx_vaddr = N64HeapAlloc(st->mem, total_v * 6U, 0x434F4C56U);
    poly_vaddr = N64HeapAlloc(st->mem, total_t * 8U, 0x434F4C50U);
    if (vtx_vaddr == 0U || poly_vaddr == 0U) {
        if (vtx_vaddr != 0U) {
            N64HeapFree(st->mem, vtx_vaddr);
        }
        if (poly_vaddr != 0U) {
            N64HeapFree(st->mem, poly_vaddr);
        }
        return;
    }
    if (st->game == N64_GAME_MP2 && hmf->n64_num == 0x003A0009) {
        poly_attr = 0x0900U; /* Bumper Balls Ice Island slippery surface */
    }
    cpu = st->cpu;
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj = &hsf->object[oi];
        Vec *verts;
        HSFFACE *faces;
        f32 ox, oy, oz;
        u32 vbase;
        s32 vi, fi;

        if (obj->type != HSF_OBJ_MESH || obj->mesh.vertex == NULL || obj->mesh.face == NULL ||
            obj->mesh.vertex->data == NULL || obj->mesh.face->data == NULL) {
            continue;
        }
        if (obj->mesh.vertex->count <= 0 || obj->mesh.face->count <= 0) {
            continue;
        }
        verts = (Vec *)obj->mesh.vertex->data;
        faces = (HSFFACE *)obj->mesh.face->data;
        ox = obj->mesh.base.pos.x;
        oy = obj->mesh.base.pos.y;
        oz = obj->mesh.base.pos.z;
        vbase = vcur;
        for (vi = 0; vi < obj->mesh.vertex->count; vi++) {
            f32 vx = verts[vi].x + ox;
            f32 vy = verts[vi].y + oy;
            f32 vz = verts[vi].z + oz;
            s16 sx = (s16)(vx >= 0.0f ? (s32)(vx + 0.5f) : (s32)(vx - 0.5f));
            s16 sy = (s16)(vy >= 0.0f ? (s32)(vy + 0.5f) : (s32)(vy - 0.5f));
            s16 sz = (s16)(vz >= 0.0f ? (s32)(vz + 0.5f) : (s32)(vz - 0.5f));
            u32 vo = vtx_vaddr + vcur * 6U;
            n64_wr16(cpu, vo + 0U, (u16)sx);
            n64_wr16(cpu, vo + 2U, (u16)sy);
            n64_wr16(cpu, vo + 4U, (u16)sz);
            vcur++;
        }
        for (fi = 0; fi < obj->mesh.face->count; fi++) {
            HSFFACE *f = &faces[fi];
            s16 ft = (s16)(f->type & HSF_FACE_MASK);
            if (ft == HSF_FACE_TRI) {
                u32 po = poly_vaddr + tcur * 8U;
                n64_wr16(cpu, po + 0U, (u16)(0x4000U | (poly_attr & 0x3FFFU)));
                n64_wr16(cpu, po + 2U, (u16)(vbase + (u32)f->indices[0][0]));
                n64_wr16(cpu, po + 4U, (u16)(vbase + (u32)f->indices[1][0]));
                n64_wr16(cpu, po + 6U, (u16)(vbase + (u32)f->indices[2][0]));
                tcur++;
            } else if (ft == HSF_FACE_QUAD) {
                u32 po0 = poly_vaddr + tcur * 8U;
                u32 po1 = poly_vaddr + (tcur + 1U) * 8U;
                n64_wr16(cpu, po0 + 0U, (u16)(0x4000U | (poly_attr & 0x3FFFU)));
                n64_wr16(cpu, po0 + 2U, (u16)(vbase + (u32)f->indices[0][0]));
                n64_wr16(cpu, po0 + 4U, (u16)(vbase + (u32)f->indices[1][0]));
                n64_wr16(cpu, po0 + 6U, (u16)(vbase + (u32)f->indices[2][0]));
                n64_wr16(cpu, po1 + 0U, (u16)(0x4000U | (poly_attr & 0x3FFFU)));
                n64_wr16(cpu, po1 + 2U, (u16)(vbase + (u32)f->indices[0][0]));
                n64_wr16(cpu, po1 + 4U, (u16)(vbase + (u32)f->indices[2][0]));
                n64_wr16(cpu, po1 + 6U, (u16)(vbase + (u32)f->indices[3][0]));
                tcur += 2U;
            }
        }
    }
    hmf->col_vtx_vaddr = vtx_vaddr;
    hmf->col_poly_vaddr = poly_vaddr;
    hmf->col_poly_cnt = (u16)tcur;
    if (st->hmf_pool_vaddr != 0U) {
        base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        hmf_ptr = n64_rd32(cpu, base + st->layout->hmf_ptr_off);
        if (hmf_ptr != 0U) {
            vtx_ptr_off = (st->game == N64_GAME_MP1) ? 0x78U
                : (st->game == N64_GAME_MP2) ? 0x54U : 0x50U;
            n64_wr32(cpu, hmf_ptr + vtx_ptr_off, vtx_vaddr);
        }
    }
}

void N64Abi_ModelCreateFile(N64CpuCtx *ctx)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    s32 data_num;
    u32 init_attr;
    s32 dir;
    s32 file_idx;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 char_mot_id;
    s32 player_idx;

    st = &n64AbiState;
    lay = st->layout;
    data_num = (s32)ctx->r[4];
    init_attr = ctx->r[5];
    dir = (data_num >> 16) & 0xFFFF;
    file_idx = data_num & 0xFFFF;
    char_mot_id = -1;

    hmf_id = n64_abi_alloc_hmf_slot(st);
    if (hmf_id < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }

    /* Intercept N64 character model/motion folders -> MP4 universal 24-character system */
    if (dir >= lay->char_dir_min && dir <= lay->char_dir_max) {
        s32 chr;
        player_idx = n64_abi_char_player_from_dir(st, dir);
        chr = (player_idx >= 0) ? GWPlayerCfg[player_idx].character
            : n64_abi_mp4_chr_from_n64(n64_abi_dir_to_n64_chr(st->game, dir));
        if (!n64_abi_is_char_mesh_idx(st->game, dir, file_idx)) {
            mp4_mdl = -1;
            char_mot_id = N64ChrMotionCreate(chr, file_idx);
            st->hmfs[hmf_id].is_char = 1;
            st->hmfs[hmf_id].player_idx = (s8)player_idx;
            st->hmfs[hmf_id].char_no = (s8)chr;
            st->hmfs[hmf_id].cur_mot = char_mot_id;
        } else {
            mp4_mdl = n64_abi_create_char_mp4_mdl(st, dir, file_idx, init_attr, chr);
            if (mp4_mdl >= 0) {
                st->hmfs[hmf_id].is_char = 1;
                st->hmfs[hmf_id].player_idx = (s8)player_idx;
                st->hmfs[hmf_id].char_no = (s8)chr;
            }
        }
    } else {
        s32 load_num = data_num;
        s32 dnum;
        if (st->game == N64_GAME_MP2 && st->ovl_id == 49 &&
            data_num >= 0x00410000 && data_num <= 0x00410017 && (data_num & 1) == 0) {
            /* Use Mario's clean pole+cloth Red/White flags for all 24 characters */
            load_num = ((data_num & 3) == 2) ? 0x00410002 : 0x00410000;
        }
        dnum = N64ModelDataNum(load_num);
        if (dnum >= 0) {
            void *raw = HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
            if (raw != NULL) {
                const u8 *rb = (const u8 *)raw;
                u32 obj_cnt = 0U;
                u32 mot_cnt = 0U;
                if (memcmp(rb, "HSFV", 4) == 0) {
                    obj_cnt = ((u32)rb[0x4CU] << 24) | ((u32)rb[0x4DU] << 16) |
                              ((u32)rb[0x4EU] << 8) | (u32)rb[0x4FU];
                    mot_cnt = ((u32)rb[0x64U] << 24) | ((u32)rb[0x65U] << 16) |
                              ((u32)rb[0x66U] << 8) | (u32)rb[0x67U];
                }
                if (obj_cnt == 0U && mot_cnt > 0U) {
                    /* Standalone MTNX loaded via ModelCreateFile (e.g. m236 Toad/Koopa):
                     * create as Hu3DMotion and bind bone names to best-matching HMF model. */
                    s16 mot_id = Hu3DMotionCreate(raw);
                    if (mot_id >= 0 && mot_id < HU3D_MOTION_MAX &&
                        Hu3DMotion[mot_id].hsf != NULL &&
                        Hu3DMotion[mot_id].hsf->motion != NULL &&
                        Hu3DMotion[mot_id].hsf->motion->track != NULL) {
                        HSFMOTION *m_mot = Hu3DMotion[mot_id].hsf->motion;
                        static u16 saved_tgt[256];
                        s32 ntr = (s32)m_mot->numTracks;
                        s32 ti, j;
                        s16 best_mp4 = -1;
                        s32 best_score = 0;
                        if (ntr > 256) {
                            ntr = 256;
                        }
                        for (ti = 0; ti < ntr; ti++) {
                            saved_tgt[ti] = m_mot->track[ti].target;
                        }
                        for (j = hmf_id - 1; j >= 0; j--) {
                            s16 cand_mp4 = st->hmfs[j].mp4_mdl;
                            s32 matched = 0;
                            s32 score;
                            if (!st->hmfs[j].used || st->hmfs[j].is_char || cand_mp4 < 0) {
                                continue;
                            }
                            for (ti = 0; ti < ntr; ti++) {
                                m_mot->track[ti].target = saved_tgt[ti];
                            }
                            JointModel_Motion(cand_mp4, mot_id);
                            for (ti = 0; ti < ntr; ti++) {
                                if ((m_mot->track[ti].type == HSF_TRACK_TRANSFORM ||
                                     m_mot->track[ti].type == HSF_TRACK_MORPH) &&
                                    m_mot->track[ti].target != 0xFFFFU) {
                                    matched++;
                                }
                            }
                            score = matched * 2;
                            if (matched > 0 && ((st->hmfs[j].n64_num >> 16) == ((data_num >> 16) & 0xFFFF))) {
                                score += 1;
                            }
                            if (score > best_score) {
                                best_score = score;
                                best_mp4 = cand_mp4;
                            }
                        }
                        for (ti = 0; ti < ntr; ti++) {
                            m_mot->track[ti].target = saved_tgt[ti];
                        }
                        if (best_mp4 >= 0) {
                            JointModel_Motion(best_mp4, mot_id);
                        }
                    }
                    mp4_mdl = -1;
                    char_mot_id = mot_id;
                    st->hmfs[hmf_id].cur_mot = mot_id;
                } else {
                    mp4_mdl = N64ModelCreateRaw(raw);
                    /* MP1 Hammer Drop (m127): register dummy water/foam quad textures into
                     * MP1's HMF texture table *(u32*)0x800F37AC as N64 CI4 + 16-color TLUT
                     * so fn_800FA2E0/fn_800FAA30 render blue ocean waves instead of grey. */
                    if (st->game == N64_GAME_MP1 &&
                        (data_num == 0x00380002 || data_num == 0x00380003) &&
                        mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX &&
                        Hu3DData[mp4_mdl].hsf != NULL &&
                        Hu3DData[mp4_mdl].hsf->bitmap != NULL &&
                        Hu3DData[mp4_mdl].hsf->bitmapNum > 0) {
                        const char *tname = (data_num == 0x00380002) ? "47mt002_IA44" : "47mt003_DEF";
                        HSFBITMAP *tbmp = &Hu3DData[mp4_mdl].hsf->bitmap[0];
                        u32 tbl = n64_rd32(ctx, 0x800F37ACU);
                        u32 slot_i, e_vaddr = 0U;
                        if (tbl == 0U && st->mem != NULL) {
                            tbl = N64HeapAlloc(st->mem, 128U * 0x30U, 0x4D315458U);
                            if (tbl != 0U) {
                                memset(n64_ptr(ctx, tbl), 0, 128U * 0x30U);
                                n64_wr32(ctx, 0x800F37ACU, tbl);
                            }
                        }
                        if (tbl != 0U && tbmp->data != NULL && tbmp->sizeX == 32 && tbmp->sizeY == 32) {
                            for (slot_i = 0U; slot_i < 128U; slot_i++) {
                                u32 cand = tbl + slot_i * 0x30U;
                                if (n64_rd8u(ctx, cand) == 0U) {
                                    e_vaddr = cand;
                                    break;
                                }
                            }
                        }
                        if (e_vaddr != 0U) {
                            u32 timg_vaddr = N64HeapAlloc(st->mem, 512U, 0x4D315449U);
                            u32 pal_vaddr = N64HeapAlloc(st->mem, 0x50U, 0x4D315450U);
                            if (timg_vaddr != 0U && pal_vaddr != 0U) {
                                static u8 px_r[1024], px_g[1024], px_b[1024], px_a[1024], px_l[1024];
                                static u32 bsum_r[16], bsum_g[16], bsum_b[16], bsum_a[16], bcnt[16];
                                u8 *timg = (u8 *)n64_ptr(ctx, timg_vaddr);
                                u32 tlut_vaddr = pal_vaddr + 0x30U;
                                const u8 *src_raw = (const u8 *)tbmp->data;
                                s32 min_l = 255, max_l = 0;
                                s32 tx, ty, bx, by, bi, ni;
                                s32 hsum = 0;

                                memset(n64_ptr(ctx, pal_vaddr), 0, 0x50U);
                                memset(bsum_r, 0, sizeof(bsum_r));
                                memset(bsum_g, 0, sizeof(bsum_g));
                                memset(bsum_b, 0, sizeof(bsum_b));
                                memset(bsum_a, 0, sizeof(bsum_a));
                                memset(bcnt, 0, sizeof(bcnt));
                                for (ty = 0; ty < 32; ty++) {
                                    for (tx = 0; tx < 32; tx++) {
                                        s32 idx = ty * 32 + tx;
                                        u32 r8 = 32U, g8 = 112U, b8 = 216U, a8 = 255U;
                                        if (tbmp->dataFmt == 5) {
                                            /* GC RGB5A3 4x4 tiles (16-bit big-endian) */
                                            s32 tile_idx = (ty >> 2) * 8 + (tx >> 2);
                                            s32 px_off = (tile_idx * 16 + ((ty & 3) * 4) + (tx & 3)) * 2;
                                            u16 v = ((u16)src_raw[px_off] << 8) | (u16)src_raw[px_off + 1];
                                            if ((v & 0x8000U) != 0U) {
                                                r8 = ((u32)((v >> 10) & 0x1FU) * 255U) / 31U;
                                                g8 = ((u32)((v >> 5) & 0x1FU) * 255U) / 31U;
                                                b8 = ((u32)(v & 0x1FU) * 255U) / 31U;
                                                a8 = 255U;
                                            } else {
                                                a8 = ((u32)((v >> 12) & 0x07U) * 255U) / 7U;
                                                r8 = ((u32)((v >> 8) & 0x0FU) * 255U) / 15U;
                                                g8 = ((u32)((v >> 4) & 0x0FU) * 255U) / 15U;
                                                b8 = ((u32)(v & 0x0FU) * 255U) / 15U;
                                            }
                                        } else if (tbmp->dataFmt == 3) {
                                            /* GC IA8 4x4 tiles */
                                            s32 tile_idx = (ty >> 2) * 8 + (tx >> 2);
                                            s32 px_off = (tile_idx * 16 + ((ty & 3) * 4) + (tx & 3)) * 2;
                                            a8 = src_raw[px_off];
                                            r8 = g8 = b8 = src_raw[px_off + 1];
                                        }
                                        px_r[idx] = (u8)r8;
                                        px_g[idx] = (u8)g8;
                                        px_b[idx] = (u8)b8;
                                        px_a[idx] = (u8)a8;
                                        px_l[idx] = (u8)((r8 * 3U + g8 * 6U + b8 * 2U) / 11U);
                                        if ((s32)px_l[idx] < min_l) min_l = (s32)px_l[idx];
                                        if ((s32)px_l[idx] > max_l) max_l = (s32)px_l[idx];
                                    }
                                }
                                if (max_l <= min_l) {
                                    max_l = min_l + 1;
                                }
                                for (by = 0; by < 32; by++) {
                                    for (bx = 0; bx < 32; bx += 2) {
                                        s32 i0 = by * 32 + bx;
                                        s32 i1 = i0 + 1;
                                        s32 c0 = ((s32)px_l[i0] - min_l) * 15 / (max_l - min_l);
                                        s32 c1 = ((s32)px_l[i1] - min_l) * 15 / (max_l - min_l);
                                        if (c0 < 0) c0 = 0;
                                        if (c0 > 15) c0 = 15;
                                        if (c1 < 0) c1 = 0;
                                        if (c1 > 15) c1 = 15;
                                        timg[(by * 32 + bx) >> 1] = (u8)((c0 << 4) | c1);
                                        bsum_r[c0] += px_r[i0]; bsum_g[c0] += px_g[i0];
                                        bsum_b[c0] += px_b[i0]; bsum_a[c0] += px_a[i0]; bcnt[c0]++;
                                        bsum_r[c1] += px_r[i1]; bsum_g[c1] += px_g[i1];
                                        bsum_b[c1] += px_b[i1]; bsum_a[c1] += px_a[i1]; bcnt[c1]++;
                                    }
                                }
                                for (bi = 0; bi < 16; bi++) {
                                    u32 rr, gg, bb, aa;
                                    u16 col5551;
                                    if (bcnt[bi] > 0U) {
                                        rr = bsum_r[bi] / bcnt[bi];
                                        gg = bsum_g[bi] / bcnt[bi];
                                        bb = bsum_b[bi] / bcnt[bi];
                                        aa = (bsum_a[bi] / bcnt[bi]) >= 64U ? 1U : 0U;
                                    } else {
                                        rr = (u32)(24 + bi * 10);
                                        gg = (u32)(88 + bi * 10);
                                        bb = (u32)(168 + bi * 5);
                                        aa = 1U;
                                    }
                                    col5551 = (u16)((((rr >> 3) & 0x1FU) << 11) |
                                                    (((gg >> 3) & 0x1FU) << 6) |
                                                    (((bb >> 3) & 0x1FU) << 1) | aa);
                                    n64_wr16(ctx, tlut_vaddr + (u32)bi * 2U, col5551);
                                }
                                n64_wr32(ctx, pal_vaddr + 0x24U, tlut_vaddr);
                                for (ni = 0; tname[ni] != '\0' && ni < 23; ni++) {
                                    n64_wr8(ctx, e_vaddr + (u32)ni, (u8)tname[ni]);
                                    hsum += (ni + 1) * (s32)(u8)tname[ni];
                                }
                                n64_wr8(ctx, e_vaddr + 0x18U, 2U);  /* G_IM_FMT_CI */
                                n64_wr8(ctx, e_vaddr + 0x1AU, 32U); /* width */
                                n64_wr8(ctx, e_vaddr + 0x1BU, 32U); /* height */
                                n64_wr16(ctx, e_vaddr + 0x20U, (u16)(s16)hsum);
                                n64_wr32(ctx, e_vaddr + 0x24U, timg_vaddr);
                                n64_wr32(ctx, e_vaddr + 0x2CU, pal_vaddr);
                            }
                        }
                    }
                    /* MP2 m247 Big Boo (0x003F000A): enable NOCULL on all ghostly planar
                     * layers (o6/o9/o10), disable Z-write on eyes/mouth (mat[1].pass=1) so
                     * o13 blue face glow isn't Z-clipped, and brighten IA8 hands (bmp[3]). */
                    if (st->game == N64_GAME_MP2 && data_num == 0x003F000A &&
                        mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX && Hu3DData[mp4_mdl].hsf != NULL) {
                        HSFDATA *bhsf = Hu3DData[mp4_mdl].hsf;
                        s32 mi;
                        if (bhsf->material != NULL) {
                            for (mi = 0; mi < bhsf->materialNum; mi++) {
                                bhsf->material[mi].flags |= HSF_MATERIAL_NOCULL;
                            }
                            if (bhsf->materialNum > 1) {
                                bhsf->material[1].pass = 1;
                            }
                        }
                        if (bhsf->bitmap != NULL && bhsf->bitmapNum > 3 && bhsf->bitmap[3].data != NULL &&
                            bhsf->bitmap[3].sizeX == 32 && bhsf->bitmap[3].sizeY == 32) {
                            u8 *hd = (u8 *)bhsf->bitmap[3].data;
                            s32 bi;
                            for (bi = 0; bi < 32 * 32 * 2; bi += 2) {
                                if (hd[bi] > 0) {
                                    hd[bi + 1] = 238;
                                }
                            }
                            DCFlushRange(hd, 32 * 32 * 2);
                        }
                    }
                }
            } else {
                mp4_mdl = -1;
            }
        } else {
            mp4_mdl = N64ModelLoad(data_num);
        }
    }

    st->hmfs[hmf_id].mp4_mdl = mp4_mdl;
    st->hmfs[hmf_id].n64_num = data_num;
    n64_abi_init_hmf_ram(st, hmf_id);
    if (char_mot_id >= 0 && st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        if (st->game == N64_GAME_MP1) {
            n64_wr16(ctx, base + 0x08U, (u16)hmf_id);
        } else {
            n64_wr8(ctx, base + 0x02U, (u32)hmf_id & 0xFFU);
            st->hmfs[hmf_id].last_ram_mot_id = (u8)(hmf_id & 0xFF);
        }
        n64_abi_mot_len_sync(ctx, (s32)hmf_id, char_mot_id, -1);
    } else {
        n64_abi_sync_embedded_mot(ctx, st, hmf_id);
        n64_abi_build_hmf_col(st, hmf_id);
    }
    n64_abi_apply_init_attr(ctx, st, hmf_id, init_attr);
    ctx->r[2] = (u32)(s32)hmf_id;
}

void N64Abi_ModelCreateFromPtr(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 ptr_vaddr = ctx->r[4];
    u32 init_attr = ctx->r[5];
    s32 data_num = -1;
    s32 i;
    s16 hmf_id;
    s16 mp4_mdl = -1;
    s16 char_mot_id = -1;

    if (ptr_vaddr != 0U) {
        for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
            if (n64AbiDataRecs[i].vaddr == ptr_vaddr) {
                data_num = n64AbiDataRecs[i].n64_num;
                break;
            }
        }
    }

    hmf_id = n64_abi_alloc_hmf_slot(st);
    if (hmf_id < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }

    if (data_num >= 0) {
        s32 dir = (data_num >> 16) & 0xFFFF;
        s32 file_idx = data_num & 0xFFFF;
        if (dir >= lay->char_dir_min && dir <= lay->char_dir_max) {
            s32 player_idx = n64_abi_char_player_from_dir(st, dir);
            s32 chr = (player_idx >= 0) ? GWPlayerCfg[player_idx].character
                : n64_abi_mp4_chr_from_n64(n64_abi_dir_to_n64_chr(st->game, dir));
            if (!n64_abi_is_char_mesh_idx(st->game, dir, file_idx)) {
                mp4_mdl = -1;
                char_mot_id = N64ChrMotionCreate(chr, file_idx);
                st->hmfs[hmf_id].is_char = 1;
                st->hmfs[hmf_id].player_idx = (s8)player_idx;
                st->hmfs[hmf_id].char_no = (s8)chr;
                st->hmfs[hmf_id].cur_mot = char_mot_id;
            } else {
                mp4_mdl = n64_abi_create_char_mp4_mdl(st, dir, file_idx, init_attr, chr);
                if (mp4_mdl >= 0) {
                    st->hmfs[hmf_id].is_char = 1;
                    st->hmfs[hmf_id].player_idx = (s8)player_idx;
                    st->hmfs[hmf_id].char_no = (s8)chr;
                }
            }
        } else {
            mp4_mdl = N64ModelLoad(data_num);
        }
    }

    st->hmfs[hmf_id].mp4_mdl = mp4_mdl;
    st->hmfs[hmf_id].n64_num = data_num;
    n64_abi_init_hmf_ram(st, hmf_id);
    if (char_mot_id >= 0 && st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        if (st->game == N64_GAME_MP1) {
            n64_wr16(ctx, base + 0x08U, (u16)hmf_id);
        } else {
            n64_wr8(ctx, base + 0x02U, (u32)hmf_id & 0xFFU);
            st->hmfs[hmf_id].last_ram_mot_id = (u8)(hmf_id & 0xFF);
        }
        n64_abi_mot_len_sync(ctx, (s32)hmf_id, char_mot_id, -1);
    } else {
        n64_abi_sync_embedded_mot(ctx, st, hmf_id);
        n64_abi_build_hmf_col(st, hmf_id);
    }
    n64_abi_apply_init_attr(ctx, st, hmf_id, init_attr);
    ctx->r[2] = (u32)(s32)hmf_id;
}

void N64Abi_ModelCreateDL(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 init_attr = ctx->r[4];
    u32 dl_vaddr = ctx->r[5];
    u8 dl_type = (u8)(ctx->r[6] & 0xFFU);
    s16 hmf_id;
    u32 hdr_vaddr = 0U;
    u32 dl_tbl_vaddr = 0U;
    u32 sub_vaddr = 0U;
    u32 mtx_vaddr = 0U;

    hmf_id = n64_abi_alloc_hmf_slot(st);
    if (hmf_id < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    st->hmfs[hmf_id].mp4_mdl = -1;
    st->hmfs[hmf_id].n64_num = -1;
    st->hmfs[hmf_id].is_dl = 1;
    st->hmfs[hmf_id].dl_type = dl_type;
    if (st->mem != NULL) {
        hdr_vaddr = N64HeapAlloc(st->mem, 0x90U, 0x484D444CU);
        dl_tbl_vaddr = N64HeapAlloc(st->mem, 0x20U, 0x484D544CU);
        sub_vaddr = N64HeapAlloc(st->mem, 0x80U, 0x484D534FU);
        mtx_vaddr = N64HeapAlloc(st->mem, 0x40U, 0x484D4D58U);
        if (dl_tbl_vaddr != 0U) {
            memset(n64_ptr(ctx, dl_tbl_vaddr), 0, 0x20U);
            n64_wr32(ctx, dl_tbl_vaddr, dl_vaddr);
        }
        if (sub_vaddr != 0U) {
            memset(n64_ptr(ctx, sub_vaddr), 0, 0x80U);
        }
        if (hdr_vaddr != 0U) {
            u32 dl_tbl_off = (st->game == N64_GAME_MP1) ? 0x00U : 0x3CU;
            u32 sub_off = (st->game == N64_GAME_MP1) ? 0x80U
                : ((st->game == N64_GAME_MP3) ? 0x60U : 0x64U);
            memset(n64_ptr(ctx, hdr_vaddr), 0, 0x90U);
            n64_wr32(ctx, hdr_vaddr + dl_tbl_off, (dl_tbl_vaddr != 0U) ? dl_tbl_vaddr : dl_vaddr);
            n64_wr32(ctx, hdr_vaddr + sub_off, sub_vaddr);
        }
    }
    st->hmfs[hmf_id].dl_hdr_vaddr = hdr_vaddr;
    st->hmfs[hmf_id].dl_mtx_vaddr = mtx_vaddr;
    n64_abi_init_hmf_ram(st, hmf_id);
    if (st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr32(ctx, base + st->layout->hmf_ptr_off, (hdr_vaddr != 0U) ? hdr_vaddr : dl_vaddr);
    }
    n64_abi_apply_init_attr(ctx, st, hmf_id, init_attr);
    ctx->r[2] = (u32)(s32)hmf_id;
}

void N64Abi_ModelSubObjFind(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 name_vaddr = ctx->r[5];
    const char *name = (name_vaddr != 0U && st->mem != NULL)
        ? (const char *)N64RecompTryPtr(st->mem, name_vaddr) : NULL;
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);

    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX && name != NULL && name[0] != '\0' && st->mem != NULL) {
        HSFDATA *hsf = Hu3DData[mp4_mdl].hsf;
        if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->object != NULL) {
            s32 oi;
            for (oi = 0; oi < hsf->objectNum; oi++) {
                HSFOBJECT *obj = &hsf->object[oi];
                if (obj->name != NULL && strcmp(obj->name, name) == 0) {
                    s32 si;
                    s32 free_si = -1;
                    for (si = 0; si < N64_ABI_SUBOBJ_MAX; si++) {
                        if (n64AbiSubObjs[si].used &&
                            n64AbiSubObjs[si].hmf_id == (s16)hmf_id &&
                            n64AbiSubObjs[si].obj_idx == (s16)oi) {
                            ctx->r[2] = n64AbiSubObjs[si].vaddr;
                            return;
                        }
                        if (!n64AbiSubObjs[si].used && free_si < 0) {
                            free_si = si;
                        }
                    }
                    if (free_si >= 0) {
                        u32 vaddr = N64HeapAlloc(st->mem, 0xA0U, 0x5355424FU);
                        if (vaddr != 0U) {
                            N64AbiSubObj *so = &n64AbiSubObjs[free_si];
                            memset(n64_ptr(ctx, vaddr), 0, 0xA0U);
                            so->used = 1U;
                            so->hmf_id = (s16)hmf_id;
                            so->mp4_mdl = mp4_mdl;
                            so->obj_idx = (s16)oi;
                            so->vaddr = vaddr;
                            so->last_pos.x = obj->mesh.base.pos.x;
                            so->last_pos.y = obj->mesh.base.pos.y;
                            so->last_pos.z = obj->mesh.base.pos.z;
                            so->last_mtx_pos.x = obj->mesh.base.pos.x;
                            so->last_mtx_pos.y = obj->mesh.base.pos.y;
                            so->last_mtx_pos.z = obj->mesh.base.pos.z;
                            so->last_rot.x = obj->mesh.base.rot.x;
                            so->last_rot.y = obj->mesh.base.rot.y;
                            so->last_rot.z = obj->mesh.base.rot.z;
                            so->last_sca.x = obj->mesh.base.scale.x;
                            so->last_sca.y = obj->mesh.base.scale.y;
                            so->last_sca.z = obj->mesh.base.scale.z;
                            n64_wr_f32(ctx, vaddr + 0x04U, so->last_pos.x);
                            n64_wr_f32(ctx, vaddr + 0x08U, so->last_pos.y);
                            n64_wr_f32(ctx, vaddr + 0x0CU, so->last_pos.z);
                            n64_wr_f32(ctx, vaddr + 0x10U, so->last_rot.x);
                            n64_wr_f32(ctx, vaddr + 0x14U, so->last_rot.y);
                            n64_wr_f32(ctx, vaddr + 0x18U, so->last_rot.z);
                            n64_wr_f32(ctx, vaddr + 0x1CU, so->last_sca.x);
                            n64_wr_f32(ctx, vaddr + 0x20U, so->last_sca.y);
                            n64_wr_f32(ctx, vaddr + 0x24U, so->last_sca.z);
                            n64_wr_f32(ctx, vaddr + 0x28U, so->last_pos.x);
                            n64_wr_f32(ctx, vaddr + 0x2CU, so->last_pos.y);
                            n64_wr_f32(ctx, vaddr + 0x30U, so->last_pos.z);
                            n64_wr_f32(ctx, vaddr + 0x34U, so->last_rot.x);
                            n64_wr_f32(ctx, vaddr + 0x38U, so->last_rot.y);
                            n64_wr_f32(ctx, vaddr + 0x3CU, so->last_rot.z);
                            n64_wr_f32(ctx, vaddr + 0x40U, so->last_sca.x);
                            n64_wr_f32(ctx, vaddr + 0x44U, so->last_sca.y);
                            n64_wr_f32(ctx, vaddr + 0x48U, so->last_sca.z);
                            /* Identity 4x4 at +0x58..+0x97 with translation at +0x88/+0x8C/+0x90 */
                            n64_wr_f32(ctx, vaddr + 0x58U, 1.0f);
                            n64_wr_f32(ctx, vaddr + 0x6CU, 1.0f);
                            n64_wr_f32(ctx, vaddr + 0x80U, 1.0f);
                            n64_wr_f32(ctx, vaddr + 0x88U, so->last_pos.x);
                            n64_wr_f32(ctx, vaddr + 0x8CU, so->last_pos.y);
                            n64_wr_f32(ctx, vaddr + 0x90U, so->last_pos.z);
                            n64_wr_f32(ctx, vaddr + 0x94U, 1.0f);
                            ctx->r[2] = vaddr;
                            return;
                        }
                    }
                    break;
                }
            }
        }
    }

    if (n64AbiSubObjScratchVaddr == 0U && st->mem != NULL) {
        n64AbiSubObjScratchVaddr = N64HeapAlloc(st->mem, 0xA0U, 0x5355424FU);
        if (n64AbiSubObjScratchVaddr != 0U) {
            memset(n64_ptr(ctx, n64AbiSubObjScratchVaddr), 0, 0xA0U);
        }
    }
    ctx->r[2] = n64AbiSubObjScratchVaddr;
}

void N64Abi_ModelLink(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 src_hmf;
    s16 dst_hmf;
    s16 src_mp4;
    u32 src_attr;

    st = &n64AbiState;
    src_hmf = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    src_mp4 = n64_abi_hmf_to_mp4(st, src_hmf);
    if (src_mp4 < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    dst_hmf = n64_abi_alloc_hmf_slot(st);
    if (dst_hmf < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    st->hmfs[dst_hmf].mp4_mdl = N64ModelLink(src_mp4);
    st->hmfs[dst_hmf].n64_num = st->hmfs[src_hmf].n64_num;
    st->hmfs[dst_hmf].col_vtx_vaddr = st->hmfs[src_hmf].col_vtx_vaddr;
    st->hmfs[dst_hmf].col_poly_vaddr = st->hmfs[src_hmf].col_poly_vaddr;
    st->hmfs[dst_hmf].col_poly_cnt = st->hmfs[src_hmf].col_poly_cnt;
    n64_abi_init_hmf_ram(st, dst_hmf);
    if (st->hmfs[dst_hmf].col_vtx_vaddr != 0U && st->hmf_pool_vaddr != 0U) {
        u32 dbase = st->hmf_pool_vaddr + (u32)dst_hmf * N64_HMF_STRIDE;
        u32 dhptr = n64_rd32(ctx, dbase + st->layout->hmf_ptr_off);
        if (dhptr != 0U) {
            u32 voff = (st->game == N64_GAME_MP1) ? 0x78U
                : (st->game == N64_GAME_MP2) ? 0x54U : 0x50U;
            n64_wr32(ctx, dhptr + voff, st->hmfs[dst_hmf].col_vtx_vaddr);
        }
    }
    n64_abi_sync_embedded_mot(ctx, st, dst_hmf);
    src_attr = n64_rd32(ctx, st->hmf_pool_vaddr + (u32)src_hmf * N64_HMF_STRIDE + st->layout->hmf_attr_off);
    n64_abi_apply_init_attr(ctx, st, dst_hmf, src_attr);
    ctx->r[2] = (u32)(s32)dst_hmf;
}

void N64Abi_ModelKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 i;

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        for (i = 0; i < N64_ABI_GFX_CB_MAX; i++) {
            if (st->gfx_cbs[i].used && st->gfx_cbs[i].hmf_id == (s16)hmf_id) {
                st->gfx_cbs[i].used = 0;
                st->gfx_cbs[i].func_vaddr = 0U;
                st->gfx_cbs[i].hmf_id = -1;
            }
        }
        for (i = 0; i < N64_ABI_SUBOBJ_MAX; i++) {
            if (n64AbiSubObjs[i].used && n64AbiSubObjs[i].hmf_id == (s16)hmf_id) {
                if (n64AbiSubObjs[i].vaddr != 0U && st->mem != NULL) {
                    N64HeapFree(st->mem, n64AbiSubObjs[i].vaddr);
                }
                n64AbiSubObjs[i].used = 0;
                n64AbiSubObjs[i].vaddr = 0U;
            }
        }
        for (i = 0; i < N64_ABI_DYN_VTX_MAX; i++) {
            if (n64AbiDynVtx[i].used &&
                (n64AbiDynVtx[i].hmf_id == (s16)hmf_id ||
                 (st->hmfs[hmf_id].mp4_mdl >= 0 && n64AbiDynVtx[i].mp4_mdl == st->hmfs[hmf_id].mp4_mdl))) {
                n64AbiDynVtx[i].used = 0;
            }
        }
        for (i = 0; i < N64_ABI_DYN_COL_MAX; i++) {
            if (n64AbiDynCols[i].used &&
                (n64AbiDynCols[i].hmf_id == (s16)hmf_id ||
                 (st->hmfs[hmf_id].mp4_mdl >= 0 && n64AbiDynCols[i].mp4_mdl == st->hmfs[hmf_id].mp4_mdl))) {
                n64AbiDynCols[i].used = 0;
            }
        }
        if (st->hmfs[hmf_id].hook_char >= 0 && st->hmfs[hmf_id].hook_slot >= 0) {
            CharHookDetach((s32)st->hmfs[hmf_id].hook_char, (s32)st->hmfs[hmf_id].hook_slot);
        }
        st->hmfs[hmf_id].hook_char = -1;
        st->hmfs[hmf_id].hook_slot = -1;
        if (st->hmfs[hmf_id].mp4_mdl >= 0 &&
            !n64_abi_hmf_is_aliased(st, hmf_id, st->hmfs[hmf_id].mp4_mdl)) {
            Hu3DModelKill(st->hmfs[hmf_id].mp4_mdl);
        }
        if (st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            n64_wr32(ctx, base + st->layout->hmf_ptr_off, 0U);
        }
        if (st->hmfs[hmf_id].col_vtx_vaddr != 0U || st->hmfs[hmf_id].col_poly_vaddr != 0U) {
            s32 k;
            s32 col_aliased = 0;
            for (k = 0; k < N64_ABI_HMF_MAX; k++) {
                if (k != hmf_id && st->hmfs[k].used &&
                    st->hmfs[k].col_vtx_vaddr == st->hmfs[hmf_id].col_vtx_vaddr) {
                    col_aliased = 1;
                    break;
                }
            }
            if (!col_aliased && st->mem != NULL) {
                if (st->hmfs[hmf_id].col_vtx_vaddr != 0U) {
                    N64HeapFree(st->mem, st->hmfs[hmf_id].col_vtx_vaddr);
                }
                if (st->hmfs[hmf_id].col_poly_vaddr != 0U) {
                    N64HeapFree(st->mem, st->hmfs[hmf_id].col_poly_vaddr);
                }
            }
            st->hmfs[hmf_id].col_vtx_vaddr = 0U;
            st->hmfs[hmf_id].col_poly_vaddr = 0U;
            st->hmfs[hmf_id].col_poly_cnt = 0U;
        }
        st->hmfs[hmf_id].used = 0;
        st->hmfs[hmf_id].mp4_mdl = -1;
    }
}

void N64Abi_ModelPosSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 x = n64_bits_to_f32(ctx->r[5]);
    f32 y = n64_bits_to_f32(ctx->r[6]);
    f32 z = n64_bits_to_f32(ctx->r[7]);

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr_f32(ctx, base + st->layout->hmf_pos_off + 0U, x);
        n64_wr_f32(ctx, base + st->layout->hmf_pos_off + 4U, y);
        n64_wr_f32(ctx, base + st->layout->hmf_pos_off + 8U, z);
        if (mp4_mdl >= 0) {
            u32 cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if ((cur & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
                Hu3DModelPosSet(mp4_mdl, x, y, z);
            }
        }
    }
}

void N64Abi_ModelRotSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 x = n64_bits_to_f32(ctx->r[5]);
    f32 y = n64_bits_to_f32(ctx->r[6]);
    f32 z = n64_bits_to_f32(ctx->r[7]);

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr_f32(ctx, base + st->layout->hmf_rot_off + 0U, x);
        n64_wr_f32(ctx, base + st->layout->hmf_rot_off + 4U, y);
        n64_wr_f32(ctx, base + st->layout->hmf_rot_off + 8U, z);
        if (mp4_mdl >= 0) {
            u32 cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if ((cur & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
                Hu3DModelRotSet(mp4_mdl, x, y, z);
            }
        }
    }
}

void N64Abi_ModelScaleSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 x = n64_bits_to_f32(ctx->r[5]);
    f32 y = n64_bits_to_f32(ctx->r[6]);
    f32 z = n64_bits_to_f32(ctx->r[7]);

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr_f32(ctx, base + st->layout->hmf_scale_off + 0U, x);
        n64_wr_f32(ctx, base + st->layout->hmf_scale_off + 4U, y);
        n64_wr_f32(ctx, base + st->layout->hmf_scale_off + 8U, z);
        if (mp4_mdl >= 0) {
            u32 cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if ((cur & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
                if (st->hmfs[hmf_id].is_char) {
                    f32 bs = N64CharBaseScaleGet((s32)st->hmfs[hmf_id].char_no);
                    Hu3DModelScaleSet(mp4_mdl, x * bs, y * bs, z * bs);
                } else {
                    Hu3DModelScaleSet(mp4_mdl, x, y, z);
                }
            }
        }
    }
}

void N64Abi_ModelAttrSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    u32 mask = ctx->r[5];
    u32 val = ctx->r[6];

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        u32 cur;
        /* m255 Tile Driver fallback: if static target-picture models 0x0047000D..F are not packed
         * in m255.bin yet, keep the parked 3x3 intro demo board (0x00470003..C) visible on Cam 4. */
        if (st->game == N64_GAME_MP2 && st->ovl_id == 55 &&
            (mask & 4U) != 0U && (val & 4U) != 0U &&
            st->hmfs[hmf_id].n64_num >= 0x00470003 &&
            st->hmfs[hmf_id].n64_num <= 0x0047000C &&
            N64ModelDataNumQuiet(0x0047000D) < 0) {
            return;
        }
        cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
        cur = (cur & ~mask) | (val & mask);
        n64_wr32(ctx, base + st->layout->hmf_attr_off, cur);
        st->hmfs[hmf_id].last_attr = cur;
        if (mp4_mdl >= 0) {
            u32 eff_mask = mask;
            if ((mask & 0x4000U) != 0U && (val & 0x4000U) == 0U) {
                if (st->hmfs[hmf_id].hook_char >= 0 && st->hmfs[hmf_id].hook_slot >= 0) {
                    CharHookDetach((s32)st->hmfs[hmf_id].hook_char, (s32)st->hmfs[hmf_id].hook_slot);
                    st->hmfs[hmf_id].hook_char = -1;
                    st->hmfs[hmf_id].hook_slot = -1;
                }
                if (mp4_mdl < HU3D_MODEL_MAX) {
                    Hu3DData[mp4_mdl].attr &= ~HU3D_ATTR_HOOK;
                }
            }
            if ((cur & 4U) != 0U && n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
                eff_mask &= ~4U;
            }
            if (eff_mask != 0U) {
                N64ModelAttrSet(mp4_mdl, (s32)eff_mask, (s32)val);
            }
        }
    }
}

void N64Abi_ModelCamSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    s32 cam_mask = (s32)(ctx->r[5] & 0xFFFFU);

    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmf_pool_vaddr != 0U) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        if (st->game != N64_GAME_MP1) {
            n64_wr16(ctx, base + 0x06U, (u16)cam_mask);
        }
        if (mp4_mdl >= 0) {
            u32 cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if ((cur & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
                N64ModelCamSet(mp4_mdl, cam_mask);
            }
        }
    }
}

void N64Abi_ModelAlphaSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    u32 alpha = ctx->r[5] & 0xFFU;

    if (mp4_mdl >= 0) {
        Hu3DModelTPLvlSet(mp4_mdl, (f32)alpha / 255.0f);
    }
}

void N64Abi_ModelColorSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 r = (f32)(ctx->r[5] & 0xFFU) / 255.0f;
    f32 g = (f32)(ctx->r[6] & 0xFFU) / 255.0f;
    f32 b = (f32)(ctx->r[7] & 0xFFU) / 255.0f;

    if (mp4_mdl >= 0) {
        Hu3DModelAmbSet(mp4_mdl, r, g, b);
    }
}

static void n64_abi_mot_len_sync(N64CpuCtx *ctx, s32 mot_handle, s16 mp4_mot, s16 mp4_mdl)
{
    f32 fscale;
    f32 flen = 30.0f;
    s32 ilen;

    if (n64AbiMotTblVaddr == 0U || n64AbiMotTblStride == 0U || mot_handle < 0) {
        return;
    }
    fscale = N64HmfFrameScaleGet();
    if (fscale <= 0.0f) {
        fscale = 1.0f;
    }
    if (mp4_mot >= 0 && mp4_mot < HU3D_MOTION_MAX &&
        Hu3DMotion[mp4_mot].hsf != NULL && Hu3DMotion[mp4_mot].hsf->motion != NULL) {
        flen = Hu3DMotionMotionMaxTimeGet(mp4_mot) / fscale;
    } else if (mp4_mdl >= 0) {
        flen = Hu3DMotionMaxTimeGet(mp4_mdl) / fscale;
    }
    ilen = (s32)flen;
    if (ilen < 1) {
        ilen = 1;
    } else if (ilen > 32767) {
        ilen = 32767;
    }
    n64_wr16(ctx, n64AbiMotTblVaddr + (u32)(mot_handle & 0xFF) * n64AbiMotTblStride + 0x02U, (u16)ilen);
}

/* Signature in MP1 (0x8001775C), MP2 (0x80018CCC), MP3 (0x8000B460):
 *   s16 Hu3DObjMotionLoad(omObjData *obj, s16 motSlot, s32 dataNum)
 * Writes the created motion handle into obj->motion[motSlot] and returns it. */
void N64Abi_ObjMotionLoad(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 obj_vaddr = ctx->r[4];
    s32 mot_slot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 data_num = (s32)ctx->r[6];
    s32 dir;
    s16 mot_id;
    s16 handle;
    f32 mot_spd = 1.0f;
    N64AbiObj *slot;

    if (st->mot_count >= N64_ABI_MOT_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    dir = (data_num >> 16) & 0xFFFF;
    /* Intercept N64 character motion loads -> universal N64ChrMotionCreate (24 chars!) */
    if (dir >= lay->char_dir_min && dir <= lay->char_dir_max) {
        s32 player_idx = n64_abi_char_player_from_dir(st, dir);
        s32 chr = (player_idx >= 0) ? GWPlayerCfg[player_idx].character
            : n64_abi_mp4_chr_from_n64(n64_abi_dir_to_n64_chr(st->game, dir));
        s32 n64_mot = data_num & 0xFFFF;
        if (st->game == N64_GAME_MP2 && n64_mot == 0xA5) {
            /* Honeycomb Havoc (m245) dice-block hit: use native MP4 board dice jump (0x2F)
             * at 1.5x speed so apex (t=30) hits on tick 10 (20f) and lands cleanly by tick 20 (40f). */
            mot_id = CharMotionCreate((s16)chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x2F));
            if (mot_id >= 0) {
                N64ChrMp4MotNormalizeScale(chr, mot_id);
                CharMotionVoiceOnSet((s16)chr, mot_id, FALSE);
                mot_spd = 1.5f;
            } else {
                mot_id = N64ChrMotionCreate(chr, n64_mot);
            }
        } else {
            mot_id = N64ChrMotionCreate(chr, n64_mot);
        }
    } else if (st->game == N64_GAME_MP2 && data_num >= 0x00350022 && data_num <= 0x00350027) {
        /* Mecha Marathon (m237) per-character wind-up animations stored as raw N64 FORM
         * character models in dir 0x0035: route to retargeted MP2 push/crank motion (0x09)
         * for the player's actual picked character so skeletons never mangle. */
        s32 chr = n64_abi_mp4_chr_from_n64(data_num - 0x00350022);
        N64AbiObj *mslot = n64_abi_find_obj(st, obj_vaddr);
        if (mslot != NULL && mslot->model_vaddr != 0U && mslot->mdlcnt > 0) {
            s16 m_hmf = (s16)n64_rd16s(ctx, mslot->model_vaddr);
            if (m_hmf >= 0 && m_hmf < N64_ABI_HMF_MAX && st->hmfs[m_hmf].used &&
                st->hmfs[m_hmf].is_char && st->hmfs[m_hmf].char_no >= 0) {
                chr = (s32)st->hmfs[m_hmf].char_no;
            }
        }
        mot_id = N64ChrMotionCreate(chr, 0xD4);
        if (mot_id < 0) {
            mot_id = N64ChrMotionCreate(chr, 0x09);
        }
    } else {
        s32 load_num = data_num;
        s32 dnum;
        if (st->game == N64_GAME_MP2 && st->ovl_id == 49 &&
            data_num >= 0x00410000 && data_num <= 0x00410017 && (data_num & 1) == 0) {
            /* Use Mario's clean pole+cloth Red/White flags for all 24 characters */
            load_num = ((data_num & 3) == 2) ? 0x00410002 : 0x00410000;
        }
        dnum = N64ModelDataNum(load_num);
        if (dnum >= 0) {
            void *raw = HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
            mot_id = (raw != NULL) ? Hu3DMotionCreate(raw) : -1;
            /* Standalone MTNX files (objectNum == 0) leave HSF_TRACK_TRANSFORM targets
             * as raw string-table byte offsets; bind immediately to the matching model
             * in obj->model[0..mdlcnt-1] while hsfload.c's StringTable still points to
             * this MTNX (e.g. m328 parasol is obj->model[1], while model[0] is player). */
            if (mot_id >= 0 && mot_id < HU3D_MOTION_MAX &&
                Hu3DMotion[mot_id].hsf != NULL && Hu3DMotion[mot_id].hsf->objectNum == 0 &&
                Hu3DMotion[mot_id].hsf->motion != NULL && Hu3DMotion[mot_id].hsf->motion->track != NULL) {
                N64AbiObj *mslot = n64_abi_find_obj(st, obj_vaddr);
                if (mslot != NULL && mslot->model_vaddr != 0U && mslot->mdlcnt > 0) {
                    HSFMOTION *m_mot = Hu3DMotion[mot_id].hsf->motion;
                    static u16 saved_tgt[256];
                    s32 ntr = (s32)m_mot->numTracks;
                    s32 ti, mk;
                    if (ntr > 256) {
                        ntr = 256;
                    }
                    for (ti = 0; ti < ntr; ti++) {
                        saved_tgt[ti] = m_mot->track[ti].target;
                    }
                    for (mk = 0; mk < (s32)mslot->mdlcnt; mk++) {
                        s16 m_hmf = (s16)n64_rd16s(ctx, mslot->model_vaddr + (u32)mk * 2U);
                        s16 m_mp4 = n64_abi_hmf_to_mp4(st, m_hmf);
                        s32 matched = 0;
                        if (m_mp4 < 0) {
                            continue;
                        }
                        if (mk > 0) {
                            for (ti = 0; ti < ntr; ti++) {
                                m_mot->track[ti].target = saved_tgt[ti];
                            }
                        }
                        JointModel_Motion(m_mp4, mot_id);
                        for (ti = 0; ti < ntr; ti++) {
                            if ((m_mot->track[ti].type == HSF_TRACK_TRANSFORM ||
                                 m_mot->track[ti].type == HSF_TRACK_MORPH) &&
                                m_mot->track[ti].target != 0xFFFFU) {
                                matched++;
                            }
                        }
                        if (matched > 0) {
                            break;
                        }
                    }
                }
            }
        } else {
            mot_id = -1;
        }
    }
    {
        s32 idx = st->mot_count;
        n64AbiMotSpeed[idx] = mot_spd;
        st->mot_ids[st->mot_count++] = mot_id;
        if (idx < (N64_ABI_MOT_MAX - 1)) {
            handle = (s16)(N64_ABI_HMF_MAX + idx);
            if (st->hmf_pool_vaddr != 0U) {
                u32 mbase = st->hmf_pool_vaddr + (u32)handle * N64_HMF_STRIDE;
                memset(n64_ptr(ctx, mbase), 0, N64_HMF_STRIDE);
                n64_wr8(ctx, mbase + 0x02U, (u32)handle & 0xFFU);
                n64_wr16(ctx, mbase + 0x08U, (u16)handle);
            }
        } else {
            handle = (s16)idx;
        }
        n64_abi_mot_len_sync(ctx, (s32)handle, mot_id, -1);
    }
    slot = n64_abi_find_obj(st, obj_vaddr);
    if (slot != NULL && slot->motion_vaddr != 0U && mot_slot >= 0 && mot_slot < (s32)slot->mtncnt) {
        n64_wr16(ctx, slot->motion_vaddr + (u32)mot_slot * 2U, (u16)handle);
    }
    ctx->r[2] = (u32)(s32)handle;
}

void N64Abi_CharMotNumGet(N64CpuCtx *ctx)
{
    /* Returns (char_dir << 16) | mot_idx using exact per-game MainFS folder mapping */
    s32 n64_chr = (s32)(ctx->r[4] & 0xFFU);
    s32 mot = (s32)(ctx->r[5] & 0xFFFFU);
    s32 dir = n64_abi_n64_chr_to_dir(n64AbiState.game, n64_chr);

    ctx->r[2] = (u32)((dir << 16) | mot);
}

static s16 n64_abi_resolve_mot(N64AbiState *st, s32 mot_handle)
{
    if (mot_handle >= N64_ABI_HMF_MAX && mot_handle < N64_ABI_HMF_MAX + st->mot_count) {
        return st->mot_ids[mot_handle - N64_ABI_HMF_MAX];
    }
    if (mot_handle >= 0 && mot_handle < N64_ABI_HMF_MAX && st->hmfs[mot_handle].used) {
        if (st->hmfs[mot_handle].embed_mot >= 0) {
            return st->hmfs[mot_handle].embed_mot;
        }
        if (st->hmfs[mot_handle].mp4_mdl < 0 && st->hmfs[mot_handle].cur_mot >= 0) {
            return st->hmfs[mot_handle].cur_mot;
        }
    }
    if (mot_handle >= 0 && mot_handle < st->mot_count) {
        return st->mot_ids[mot_handle];
    }
    return (s16)mot_handle;
}

void N64Abi_MotionSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 raw_mot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    s16 mot_id = n64_abi_resolve_mot(st, raw_mot);

    if (mp4_mdl >= 0 && mot_id >= 0) {
        u32 cur_attr = 0U;
        st->hmfs[hmf_id].cur_mot = mot_id;
        if (st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            cur_attr = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if (st->game == N64_GAME_MP1) {
                n64_wr16(ctx, base + 0x08U, (u16)(raw_mot & 0xFFFF));
            } else {
                n64_wr8(ctx, base + 0x02U, (u32)raw_mot & 0xFFU);
                n64_wr8(ctx, base + 0x04U, 0xFFU);
                st->hmfs[hmf_id].last_ram_mot_id = (u8)(raw_mot & 0xFF);
                st->hmfs[hmf_id].last_ram_shift_id = 0xFFU;
            }
            n64_wr_f32(ctx, base + st->layout->hmf_mottime_off, 0.0f);
            st->hmfs[hmf_id].last_ram_mot_time = 0.0f;
        }
        if (st->hmfs[hmf_id].is_char && mot_id < HU3D_MOTION_MAX &&
            Hu3DMotion[mot_id].hsf != NULL && Hu3DMotion[mot_id].hsf->objectNum > 0) {
            /* Do not apply raw non-character FORM HSF motion onto an MP4 character rig */
            return;
        }
        if ((cur_attr & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
            f32 spd = 1.0f;
            if (st->game != N64_GAME_MP1 && raw_mot >= N64_ABI_HMF_MAX &&
                (raw_mot - N64_ABI_HMF_MAX) < st->mot_count) {
                spd = n64AbiMotSpeed[raw_mot - N64_ABI_HMF_MAX];
            } else if (raw_mot >= 0 && raw_mot < st->mot_count) {
                spd = n64AbiMotSpeed[raw_mot];
            }
            N64HmfMotionSet(mp4_mdl, mot_id);
            if (spd != 1.0f) {
                Hu3DMotionSpeedSet(mp4_mdl, spd);
                n64AbiHmfCustomSpd[hmf_id] = 1U;
            } else if (n64AbiHmfCustomSpd[hmf_id] != 0U) {
                Hu3DMotionSpeedSet(mp4_mdl, 1.0f);
                n64AbiHmfCustomSpd[hmf_id] = 0U;
            }
        }
        n64_abi_mot_len_sync(ctx, raw_mot, mot_id, mp4_mdl);
    }
}

void N64Abi_MotionShiftSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 raw_mot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    s16 mot_id = n64_abi_resolve_mot(st, raw_mot);
    s32 start = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    s32 shift = (s32)(s16)(ctx->r[7] & 0xFFFFU);
    u32 flags = N64AbiArgStack32(ctx, 4);

    if (mp4_mdl >= 0 && mot_id >= 0) {
        u32 cur_attr = 0U;
        st->hmfs[hmf_id].cur_mot = mot_id;
        if (st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            cur_attr = n64_rd32(ctx, base + st->layout->hmf_attr_off);
            if (st->game == N64_GAME_MP1) {
                n64_wr16(ctx, base + 0x08U, (u16)(raw_mot & 0xFFFF));
                n64_wr_f32(ctx, base + st->layout->hmf_mottime_off, (f32)start);
            } else if (shift > 1) {
                n64_wr8(ctx, base + 0x04U, (u32)raw_mot & 0xFFU);
                n64_wr8(ctx, base + 0x05U, flags & 0xFFU);
                n64_wr16(ctx, base + 0x0CU, (u16)shift);
                n64_wr16(ctx, base + 0x0EU, 0U);
                n64_wr_f32(ctx, base + 0x4CU, (f32)start);
                st->hmfs[hmf_id].last_ram_shift_id = (u8)(raw_mot & 0xFF);
            } else {
                n64_wr8(ctx, base + 0x02U, (u32)raw_mot & 0xFFU);
                n64_wr8(ctx, base + 0x03U, flags & 0xFFU);
                n64_wr8(ctx, base + 0x04U, 0xFFU);
                n64_wr_f32(ctx, base + st->layout->hmf_mottime_off, (f32)start);
                st->hmfs[hmf_id].last_ram_mot_id = (u8)(raw_mot & 0xFF);
                st->hmfs[hmf_id].last_ram_mot_flag = (u8)(flags & 0xFFU);
                st->hmfs[hmf_id].last_ram_shift_id = 0xFFU;
                st->hmfs[hmf_id].last_ram_mot_time = (f32)start;
            }
        }
        if (st->hmfs[hmf_id].is_char && mot_id < HU3D_MOTION_MAX &&
            Hu3DMotion[mot_id].hsf != NULL && Hu3DMotion[mot_id].hsf->objectNum > 0) {
            /* Do not apply raw non-character FORM HSF motion onto an MP4 character rig */
            return;
        }
        if ((cur_attr & 4U) == 0U || !n64_abi_hmf_has_visible_alias(st, hmf_id, mp4_mdl)) {
            if (shift <= 1) {
                N64HmfMotionSet(mp4_mdl, mot_id);
                N64HmfMotionTimeSet(mp4_mdl, (f32)start);
                N64HmfMotionFlagSet(mp4_mdl, 7, (s32)(flags & 7U));
            } else {
                N64HmfMotionShift(mp4_mdl, mot_id, start, shift, (s32)flags);
            }
        }
        n64_abi_mot_len_sync(ctx, raw_mot, mot_id, mp4_mdl);
    }
}

void N64Abi_MotionOverlaySet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 raw_mot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    u32 flags = ctx->r[6];
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, mdl);
    s16 mp4_mot = n64_abi_resolve_mot(st, raw_mot);

    if (st->game == N64_GAME_MP2 && st->ovl_id == 45 &&
        mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX && mp4_mot >= 0) {
        Hu3DMotionOverlaySet(mp4_mdl, mp4_mot);
        if ((flags & 2U) != 0U) {
            Hu3DModelAttrSet(mp4_mdl, HU3D_MOTATTR_OVL_LOOP);
        } else {
            Hu3DModelAttrReset(mp4_mdl, HU3D_MOTATTR_OVL_LOOP);
        }
    }
}

void N64Abi_MotionOverlayClear(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, mdl);

    if (st->game == N64_GAME_MP2 && st->ovl_id == 45 &&
        mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
        Hu3DMotionOverlayReset(mp4_mdl);
    }
}

void N64Abi_MotionTimeSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 time = n64_bits_to_f32(ctx->r[5]);

    if (mp4_mdl >= 0) {
        if (st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            n64_wr_f32(ctx, base + st->layout->hmf_mottime_off, time);
        }
        st->hmfs[hmf_id].last_ram_mot_time = time;
        N64HmfMotionTimeSet(mp4_mdl, time);
    }
}

void N64Abi_MotionTimeGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 t = 0.0f;

    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX &&
        (Hu3DData[mp4_mdl].motId != -1 || Hu3DData[mp4_mdl].motIdShift != -1)) {
        f32 fscale = N64HmfFrameScaleGet();
        s16 shift_id = Hu3DMotionShiftIDGet(mp4_mdl);
        f32 mtime = (shift_id >= 0)
            ? Hu3DMotionShiftTimeGet(mp4_mdl)
            : Hu3DMotionTimeGet(mp4_mdl);
        t = mtime / fscale;
        if (shift_id < 0 && !(Hu3DData[mp4_mdl].motAttr & HU3D_MOTATTR_LOOP) &&
            !(Hu3DData[mp4_mdl].motAttr & HU3D_MOTATTR_REV) &&
            Hu3DData[mp4_mdl].motWork.speed >= 0.0f) {
            f32 mmax = Hu3DMotionMaxTimeGet(mp4_mdl);
            if (mmax > 0.5f && mtime >= mmax - 0.5f) {
                t = mmax / fscale;
            }
        }
        n64_set_f32(ctx, 0, t);
        return;
    }
    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used &&
        st->hmfs[hmf_id].is_char && st->hmfs[hmf_id].player_idx >= 0) {
        s32 oi;
        for (oi = 0; oi < N64_ABI_OBJ_MAX; oi++) {
            if (st->objs[oi].used && st->objs[oi].player_idx == st->hmfs[hmf_id].player_idx) {
                t = N64PlayerMotionTime(&st->objs[oi].host_obj);
                n64_set_f32(ctx, 0, t);
                return;
            }
        }
    }
    if (mp4_mdl >= 0) {
        t = Hu3DMotionTimeGet(mp4_mdl) / N64HmfFrameScaleGet();
    }
    n64_set_f32(ctx, 0, t);
}

void N64Abi_MotionLenGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 len = (hmf_id < 0) ? 0.0f : 30.0f;

    if (mp4_mdl >= 0) {
        len = Hu3DMotionMaxTimeGet(mp4_mdl) / N64HmfFrameScaleGet();
    } else {
        s16 mot_id = n64_abi_resolve_mot(st, hmf_id);
        if (mot_id >= 0 && mot_id < HU3D_MOTION_MAX &&
            Hu3DMotion[mot_id].hsf != NULL && Hu3DMotion[mot_id].hsf->motion != NULL) {
            len = Hu3DMotionMotionMaxTimeGet(mot_id) / N64HmfFrameScaleGet();
        } else if (mot_id < 0) {
            len = 0.0f;
        }
    }
    n64_set_f32(ctx, 0, len);
}

/* MP2 0x8002C8B8 / MP3 0x8001F1FC:
 * Hu3DMotionCreateFromPtr(void *dataPtr, u32 attr) -> s16 motHandle */
void N64Abi_MotionCreateFromPtr(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 ptr_vaddr = ctx->r[4];
    u32 flags = ctx->r[5];
    s32 data_num = -1;
    s32 i;
    s16 mot_id = -1;
    s16 handle;
    f32 mot_spd = 1.0f;

    if (st->mot_count >= N64_ABI_MOT_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    if (ptr_vaddr != 0U) {
        for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
            if (n64AbiDataRecs[i].vaddr == ptr_vaddr) {
                data_num = n64AbiDataRecs[i].n64_num;
                break;
            }
        }
    }
    if (data_num >= 0) {
        s32 dir = (data_num >> 16) & 0xFFFF;
        if (dir >= lay->char_dir_min && dir <= lay->char_dir_max) {
            s32 player_idx = n64_abi_char_player_from_dir(st, dir);
            s32 chr = (player_idx >= 0) ? GWPlayerCfg[player_idx].character
                : n64_abi_mp4_chr_from_n64(n64_abi_dir_to_n64_chr(st->game, dir));
            s32 n64_mot = data_num & 0xFFFF;
            mot_id = N64ChrMotionCreate(chr, n64_mot);
        } else {
            s32 dnum = N64ModelDataNum(data_num);
            if (dnum >= 0) {
                void *raw = HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
                mot_id = (raw != NULL) ? Hu3DMotionCreate(raw) : -1;
            }
        }
    }
    if ((flags & 8U) != 0U && ptr_vaddr != 0U) {
        u32 saved_r4 = ctx->r[4];
        ctx->r[4] = ptr_vaddr;
        N64Abi_DataFree(ctx);
        ctx->r[4] = saved_r4;
    }
    {
        s32 idx = st->mot_count;
        n64AbiMotSpeed[idx] = mot_spd;
        st->mot_ids[st->mot_count++] = mot_id;
        if (idx < (N64_ABI_MOT_MAX - 1)) {
            handle = (s16)(N64_ABI_HMF_MAX + idx);
            if (st->hmf_pool_vaddr != 0U) {
                u32 mbase = st->hmf_pool_vaddr + (u32)handle * N64_HMF_STRIDE;
                memset(n64_ptr(ctx, mbase), 0, N64_HMF_STRIDE);
                n64_wr8(ctx, mbase + 0x02U, (u32)handle & 0xFFU);
                n64_wr16(ctx, mbase + 0x08U, (u16)handle);
            }
        } else {
            handle = (s16)idx;
        }
        n64_abi_mot_len_sync(ctx, (s32)handle, mot_id, -1);
    }
    ctx->r[2] = (u32)(s32)handle;
}

/* MP2 0x8002CA14: Hu3DMotionLenFromId(s16 motHandle) -> f32 frames */
void N64Abi_MotionLenFromId(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 mot_id = n64_abi_resolve_mot(st, (s32)(s16)(ctx->r[4] & 0xFFFFU));
    f32 len = 30.0f;

    if (mot_id >= 0 && mot_id < HU3D_MOTION_MAX &&
        Hu3DMotion[mot_id].hsf != NULL && Hu3DMotion[mot_id].hsf->motion != NULL) {
        len = Hu3DMotionMotionMaxTimeGet(mot_id) / N64HmfFrameScaleGet();
    }
    n64_set_f32(ctx, 0, len);
}

void N64Abi_MotionIdGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    if (hmf_id >= N64_ABI_HMF_MAX && hmf_id < N64_ABI_HMF_MAX + st->mot_count) {
        ctx->r[2] = (u32)hmf_id;
    } else if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        if (st->hmfs[hmf_id].embed_mot >= 0 ||
            (st->hmfs[hmf_id].mp4_mdl < 0 && st->hmfs[hmf_id].cur_mot >= 0)) {
            ctx->r[2] = (u32)hmf_id;
        } else {
            ctx->r[2] = (u32)(s32)st->hmfs[hmf_id].cur_mot;
        }
    } else {
        ctx->r[2] = 0xFFFFFFFFU;
    }
}

void N64Abi_MotionShiftTimeGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 t = -1.0f;

    if (mp4_mdl >= 0 && Hu3DMotionShiftIDGet(mp4_mdl) >= 0) {
        t = Hu3DMotionShiftTimeGet(mp4_mdl) / N64HmfFrameScaleGet();
    }
    n64_set_f32(ctx, 0, t);
}

void N64Abi_MotionEndCheck(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);

    ctx->r[2] = (mp4_mdl >= 0 && Hu3DMotionEndCheck(mp4_mdl)) ? 1U : 0U;
}

void N64Abi_MotionAttrSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    s32 mask = (s32)ctx->r[5];
    s32 val = (s32)ctx->r[6];

    if (mp4_mdl >= 0) {
        if (st->game != N64_GAME_MP1 && st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            u8 cur_fl = (u8)n64_rd8u(ctx, base + 0x03U);
            cur_fl = (u8)((cur_fl & (u8)(~(mask & 0xFF))) | (u8)(val & mask & 0xFF));
            n64_wr8(ctx, base + 0x03U, cur_fl);
            st->hmfs[hmf_id].last_ram_mot_flag = cur_fl;
        }
        N64HmfMotionFlagSet(mp4_mdl, mask, val);
    }
}

void N64Abi_MotionSpeedSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    f32 speed = n64_bits_to_f32(ctx->r[5]);

    if (mp4_mdl >= 0) {
        if (st->hmf_pool_vaddr != 0U && st->layout != NULL) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            n64_wr_f32(ctx, base + st->layout->hmf_motspeed_off, speed);
            st->hmfs[hmf_id].last_ram_mot_spd = speed;
        }
        Hu3DMotionSpeedSet(mp4_mdl, speed);
    }
}

void N64Abi_MotCacheCreate(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    s32 step = (s32)ctx->r[5];

    if (mp4_mdl >= 0) {
        s32 handle = N64MotCacheCreate(mp4_mdl, step);
        if (handle > 0 && st->mem != NULL) {
            u32 vaddr = N64HeapAlloc(st->mem, 8U, 0x4D434143U);
            if (vaddr != 0U) {
                f32 fscale = N64HmfFrameScaleGet();
                s16 frames;
                if (fscale <= 0.0f) {
                    fscale = 1.0f;
                }
                frames = (s16)(Hu3DMotionMaxTimeGet(mp4_mdl) / fscale) + 1;
                if (frames < 2) {
                    frames = 31;
                }
                n64_wr16(ctx, vaddr + 0x00U, (u16)frames);
                n64_wr16(ctx, vaddr + 0x02U, (u16)step);
                n64_wr32(ctx, vaddr + 0x04U, (u32)handle);
                ctx->r[2] = vaddr;
                return;
            }
        }
        ctx->r[2] = (u32)handle;
    } else {
        ctx->r[2] = 0xFFFFFFFFU;
    }
}

void N64Abi_MotCachePose(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, hmf_id);
    u32 raw_h = ctx->r[5];
    s32 handle = (raw_h >= 0x80000000U) ? (s32)n64_rd32(ctx, raw_h + 0x04U) : (s32)raw_h;
    s16 frame = (s16)(ctx->r[6] & 0xFFFFU);

    if (mp4_mdl >= 0) {
        N64MotCachePose(mp4_mdl, handle, frame);
    }
}

/* =========================================================================
 * Universal 24-Character Player Library + CharHook Integration
 * ========================================================================= */
void N64Abi_PlayerLibInit(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;

    if (lay->player_cnt_addr != 0U) {
        n64_wr16(ctx, lay->player_cnt_addr, 0U);
    }
    if (lay->player_flags_addr != 0U) {
        n64_wr16(ctx, lay->player_flags_addr, 0U);
    }
    if (lay->player_pause_addr != 0U) {
        n64_wr16(ctx, lay->player_pause_addr, 0U);
    }
    /* Do NOT clear stage_cnt/hazard_cnt here: MP1 (m111/116/120/126/132),
     * MP2 (m240), and MP3 overlays zero those during scene init and often
     * spawn stages/hazards before calling PlayerLibInit. */
    memset(n64AbiMp2ObjStageCol, 0, sizeof(n64AbiMp2ObjStageCol));
    if (st->game == N64_GAME_MP2) {
        n64_wr16(ctx, 0x800FC87AU, 0U);
    }
}

void N64Abi_PlayerCreate(N64CpuCtx *ctx)
{
    N64AbiState *st;
    const N64AbiLayout *lay;
    u32 obj_vaddr;
    s32 player;
    N64AbiObj *slot;
    N64Player *pl;
    s16 hmf_id;
    u32 work_vaddr;
    s32 cnt;

    st = &n64AbiState;
    lay = st->layout;
    obj_vaddr = ctx->r[4];
    player = (s32)(ctx->r[7] & 0xFFU);
    if (player < 0 || player >= 4) {
        player = 0;
    }

    slot = n64_abi_find_obj(st, obj_vaddr);
    if (slot == NULL) {
        return;
    }
    slot->player_idx = (s8)player;

    /* Allocate 0x15C-byte N64 PlayerWork struct in simulated heap into obj->data */
    work_vaddr = N64HeapAlloc(st->mem, 0x15CU, 0x504C574BU);
    n64_wr32(ctx, obj_vaddr + lay->om_data_off, work_vaddr);
    if (work_vaddr != 0U) {
        u32 mot_info_vaddr;
        s32 oi = (s32)(slot - st->objs);
        if (oi >= 0 && oi < N64_ABI_OBJ_MAX) {
            memset(n64AbiMp2ObjStageCol[oi], 0, sizeof(n64AbiMp2ObjStageCol[oi]));
        }
        n64_wr8(ctx, work_vaddr + 0x53U, 1U);
        n64_wr_f32(ctx, work_vaddr + 0x34U, 135.0f);
        n64_wr_f32(ctx, work_vaddr + 0x38U, 1000.0f);
        n64_wr_f32(ctx, work_vaddr + 0x48U, 40.0f);
        n64_wr_f32(ctx, work_vaddr + 0x4CU, 0.5f);
        n64_wr_f32(ctx, work_vaddr + 0xACU, 1.0f);
        if (st->game == N64_GAME_MP1) {
            /* MP1 PlayerWork: +0x54 hit_player (-1=none), +0x56 pad_idx, +0x57 stick_avg_idx, +0x58 player_idx, +0x59 chr */
            n64_wr8(ctx, work_vaddr + 0x54U, 0xFFU);
            n64_wr8(ctx, work_vaddr + 0x56U, (u8)GWPlayerCfg[player].pad_idx);
            n64_wr8(ctx, work_vaddr + 0x57U, 0U);
            n64_wr8(ctx, work_vaddr + 0x58U, (u8)player);
            n64_wr8(ctx, work_vaddr + 0x59U, (u8)n64AbiPlayerToN64Chr[player]);
            n64_wr_f32(ctx, work_vaddr + 0xA0U, 1.0f);
            n64_wr_f32(ctx, work_vaddr + 0xA4U, 1.0f);
            n64_wr8(ctx, work_vaddr + 0xB2U, 0xFFU);
            n64_wr8(ctx, work_vaddr + 0xB3U, 0xFFU);
            n64_wr16(ctx, work_vaddr + 0xC0U, 0xFFFFU);
        } else {
            /* MP2/MP3 PlayerWork: +0x56 player, +0x57 pad_idx, +0x58 stick_avg_idx, +0x59 player_idx */
            n64_wr8(ctx, work_vaddr + 0x56U, (u8)player);
            n64_wr8(ctx, work_vaddr + 0x57U, (u8)GWPlayerCfg[player].pad_idx);
            n64_wr8(ctx, work_vaddr + 0x58U, 0U);
            n64_wr8(ctx, work_vaddr + 0x59U, (u8)player);
            n64_wr_f32(ctx, work_vaddr + 0xB0U, 1.0f);
            n64_wr_f32(ctx, work_vaddr + 0xB4U, 1.0f);
            n64_wr_f32(ctx, work_vaddr + 0xCCU, 1.0f);
            n64_wr16(ctx, work_vaddr + 0xD0U, 0xFFFFU);
            n64_wr8(ctx, work_vaddr + 0xC3U, 0xFFU);
            n64_wr8(ctx, work_vaddr + 0xC4U, 0xFFU);
            if (slot->mtncnt > 0U) {
                u32 mi;
                mot_info_vaddr = N64HeapAlloc(st->mem, (u32)slot->mtncnt * 12U, 0x504C4D49U);
                n64_wr32(ctx, work_vaddr + 0xE8U, mot_info_vaddr);
                if (mot_info_vaddr != 0U) {
                    for (mi = 0U; mi < (u32)slot->mtncnt; mi++) {
                        n64_wr16(ctx, mot_info_vaddr + mi * 12U + 4U, 0xFFFFU);
                        n64_wr32(ctx, mot_info_vaddr + mi * 12U + 8U, 0xFFFFFFFFU);
                    }
                }
            }
        }
    }

    /* Create real MP4 character model (supports all 24 heroes, N64 skins, guests, customs!) */
    memset(&slot->host_obj, 0, sizeof(N64Obj));
    slot->host_obj.scale.x = 1.0f;
    slot->host_obj.scale.y = 1.0f;
    slot->host_obj.scale.z = 1.0f;
    {
        s32 sh_n64 = (st->game == N64_GAME_MP1) ? 0x00000006
            : (st->game == N64_GAME_MP2) ? 0x0000000D : 0x00000000;
        pl = N64PlayerCreate(&slot->host_obj, player, N64ModelDataNumQuiet(sh_n64));
    }

    hmf_id = n64_abi_alloc_hmf_slot(st);
    if (hmf_id >= 0 && pl != NULL) {
        st->hmfs[hmf_id].is_char = 1;
        st->hmfs[hmf_id].player_idx = (s8)player;
        st->hmfs[hmf_id].char_no = (s8)pl->chr;
        st->hmfs[hmf_id].mp4_mdl = pl->mdlId;
        n64_abi_init_hmf_ram(st, hmf_id);
        if (slot->model_vaddr != 0U) {
            n64_wr16(ctx, slot->model_vaddr, (u16)hmf_id);
        }
    }
    if (pl != NULL && slot->mdlcnt >= 2U && slot->model_vaddr != 0U) {
        s16 sh_hmf = n64_abi_alloc_hmf_slot(st);
        if (sh_hmf >= 0) {
            st->hmfs[sh_hmf].mp4_mdl = pl->shadowId;
            n64_abi_init_hmf_ram(st, sh_hmf);
            n64_wr16(ctx, slot->model_vaddr + 2U, (u16)sh_hmf);
        }
    }

    /* MP3 ovl_82 / MP2 PlayerCreate replaces one-shot init obj->func with default player tick */
    if (st->game == N64_GAME_MP3) {
        n64_wr32(ctx, obj_vaddr + 0x14U, 0x800DDD94U);
        slot->func_vaddr = 0x800DDD94U;
    } else if (st->game == N64_GAME_MP2) {
        n64_wr32(ctx, obj_vaddr + 0x14U, 0x80007790U);
        slot->func_vaddr = 0x80007790U;
    }

    /* Register player object in game's shared gPlayerObjs[4] & gPlayerCount */
    if (lay->player_objs_addr != 0U) {
        n64_wr32(ctx, lay->player_objs_addr + (u32)(player * 4), obj_vaddr);
    }
    if (lay->player_cnt_addr != 0U) {
        cnt = (s32)n64_rd16u(ctx, lay->player_cnt_addr);
        if (player + 1 > cnt) {
            n64_wr16(ctx, lay->player_cnt_addr, (u16)(player + 1));
        }
    }
}

static s16 n64_abi_obj_hmf0(N64AbiState *st, N64CpuCtx *ctx, N64AbiObj *slot)
{
    s16 hmf_id;

    if (st == NULL || slot == NULL || slot->model_vaddr == 0U || slot->mdlcnt == 0U) {
        return -1;
    }
    hmf_id = (s16)n64_rd16s(ctx, slot->model_vaddr);
    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        return hmf_id;
    }
    return -1;
}

void N64Abi_PlayerMotionRegister(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot = n64_abi_find_obj(st, ctx->r[4]);
    s32 state = (s32)(ctx->r[5] & 0xFFFFU);
    s32 n64_mot = (s32)(ctx->r[6] & 0xFFFFU);
    u32 flags = ctx->r[7];
    s32 loop_start = ((flags & 1U) != 0U) ? (s32)N64AbiArgStack32(ctx, 4) : 9999;

    if (slot == NULL || state < 0 || state >= N64_PLAYER_MOT_MAX) {
        return;
    }
    if (slot->player_idx >= 0) {
        N64PlayerMotionRegister(&slot->host_obj, state, n64_mot, loop_start);
        if (slot->motion_vaddr != 0U && state < (s32)slot->mtncnt) {
            u16 h = (st->game != N64_GAME_MP1) ? (u16)(0x0100U + (u32)state) : (u16)state;
            n64_wr16(ctx, slot->motion_vaddr + (u32)state * 2U, h);
        }
        return;
    }
    /* Custom-created object (e.g. Eatsa Pizza char or Slot Car Derby prop) */
    {
        s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
        if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0) {
            s16 mot = -1;
            if (st->hmfs[hmf_id].is_char) {
                s32 chr = (st->hmfs[hmf_id].char_no >= 0) ? (s32)st->hmfs[hmf_id].char_no : 0;
                mot = N64ChrMotionCreate(chr, n64_mot);
            } else {
                s32 dnum = N64ModelDataNum((s32)ctx->r[6]);
                if (dnum >= 0) {
                    void *raw = HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
                    if (raw != NULL) {
                        mot = Hu3DMotionCreate(raw);
                        if (mot >= 0 && mot < HU3D_MOTION_MAX) {
                            s16 tgt_mdl = st->hmfs[hmf_id].mp4_mdl;
                            HSFDATA *mhsf = Hu3DMotion[mot].hsf;
                            HSFDATA *thsf = (tgt_mdl < HU3D_MODEL_MAX) ? Hu3DData[tgt_mdl].hsf : NULL;
                            JointModel_Motion(tgt_mdl, mot);
                            if (mhsf != NULL && mhsf->motion != NULL && mhsf->motion->track != NULL &&
                                thsf != NULL && thsf != (HSFDATA *)-1 && thsf->object != NULL) {
                                s32 ti;
                                for (ti = 0; ti < (s32)mhsf->motion->numTracks; ti++) {
                                    HSFTRACK *tr = &mhsf->motion->track[ti];
                                    if (tr->type == HSF_TRACK_TRANSFORM && tr->target == 0xFFFFU &&
                                        mhsf->objectNum == 0 && thsf->objectNum >= 8 &&
                                        ((s32)ctx->r[6] == 0x00400014)) {
                                        tr->target = (u16)((ti == 0) ? 5 : 7);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            slot->custom_mot[state] = mot;
            slot->custom_mot_loop[state] = ((flags & 1U) != 0U) ? 1U : 0U;
            if (slot->motion_vaddr != 0U && state < (s32)slot->mtncnt) {
                u16 h = (st->game != N64_GAME_MP1) ? (u16)(0x0100U + (u32)state) : (u16)state;
                n64_wr16(ctx, slot->motion_vaddr + (u32)state * 2U, h);
            }
        }
    }
}

void N64Abi_PlayerMotionSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot = n64_abi_find_obj(st, ctx->r[4]);
    s32 state = (s32)(ctx->r[5] & 0xFFFFU);

    if (slot != NULL && slot->player_idx >= 0) {
        s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
        u32 work = (st->layout != NULL) ? n64_rd32(ctx, slot->obj_vaddr + st->layout->om_data_off) : 0U;
        u32 done_off = (st->game == N64_GAME_MP1) ? 0xC0U : 0xD0U;
        if (work != 0U) {
            N64PlayerMotionRestart(&slot->host_obj, state,
                (n64_rd16u(ctx, work + done_off) == 0xFFFFU) ? 1 : 0);
        } else {
            N64PlayerMotionSet(&slot->host_obj, state);
        }
        if (work != 0U) {
            u32 mot_off = (st->game == N64_GAME_MP1) ? 0xCAU : 0xDAU;
            n64_wr16(ctx, work + done_off, 0U);
            n64_wr16(ctx, work + mot_off, (u16)(state & 0x3FFF));
            if (st->game == N64_GAME_MP1 || st->game == N64_GAME_MP2 || st->game == N64_GAME_MP3) {
                static const u32 mot_bits[38] = {
                    0x00002U, 0x00004U, 0x00004U, 0x00004U, 0x00004U,
                    0x00040U, 0x00020U, 0x00100U, 0x00200U, 0x00400U,
                    0x00800U, 0x00002U, 0x00400U, 0x01000U, 0x01000U,
                    0x01000U, 0x20000U, 0x02000U, 0x08000U, 0x08000U,
                    0x00080U, 0x10000U, 0x00000U, 0x00800U, 0x00002U,
                    0x00008U, 0x00010U, 0x00008U, 0x08000U, 0x00400U,
                    0x08000U, 0x08000U, 0x04000U, 0x08000U, 0x08000U,
                    0x40000U, 0x80000U, 0x08000U
                };
                u32 mid = (u32)(state & 0x3FFF);
                u32 lim = (st->game == N64_GAME_MP1) ? 35U : 38U;
                n64_wr32(ctx, work + 0x5CU, (mid < lim) ? mot_bits[mid] : 0U);
            }
        }
        if (hmf_id >= 0 && st->hmf_pool_vaddr != 0U) {
            u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
            if (st->game == N64_GAME_MP1) {
                n64_wr16(ctx, base + 0x08U, (u16)state);
            } else {
                n64_wr8(ctx, base + 0x02U, (u32)state & 0xFFU);
                n64_wr8(ctx, base + 0x04U, 0xFFU);
                st->hmfs[hmf_id].last_ram_mot_id = (u8)(state & 0xFFU);
                st->hmfs[hmf_id].last_ram_shift_id = 0xFFU;
            }
            if (n64AbiMotTblVaddr != 0U && n64AbiMotTblStride != 0U) {
                s32 plen = N64PlayerMotionLen(&slot->host_obj);
                if (plen < 1) {
                    plen = 1;
                }
                n64_wr16(ctx, n64AbiMotTblVaddr + (u32)(state & 0xFF) * n64AbiMotTblStride + 0x02U, (u16)plen);
            }
        }
        ctx->r[2] = 1U;
        return;
    }
    if (slot != NULL && state >= 0 && state < N64_PLAYER_MOT_MAX && slot->custom_mot[state] >= 0) {
        s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
        if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0) {
            u32 work = (st->layout != NULL) ? n64_rd32(ctx, slot->obj_vaddr + st->layout->om_data_off) : 0U;
            u32 done_off = (st->game == N64_GAME_MP1) ? 0xC0U : 0xD0U;
            u32 mot_off = (st->game == N64_GAME_MP1) ? 0xCAU : 0xDAU;
            s32 was_done = (work != 0U && n64_rd16u(ctx, work + done_off) == 0xFFFFU) ? 1 : 0;
            if (work != 0U) {
                n64_wr16(ctx, work + done_off, 0U);
                n64_wr16(ctx, work + mot_off, (u16)(state & 0x3FFF));
                if (st->game == N64_GAME_MP1 || st->game == N64_GAME_MP2 || st->game == N64_GAME_MP3) {
                    static const u32 cmot_bits[38] = {
                        0x00002U, 0x00004U, 0x00004U, 0x00004U, 0x00004U,
                        0x00040U, 0x00020U, 0x00100U, 0x00200U, 0x00400U,
                        0x00800U, 0x00002U, 0x00400U, 0x01000U, 0x01000U,
                        0x01000U, 0x20000U, 0x02000U, 0x08000U, 0x08000U,
                        0x00080U, 0x10000U, 0x00000U, 0x00800U, 0x00002U,
                        0x00008U, 0x00010U, 0x00008U, 0x08000U, 0x00400U,
                        0x08000U, 0x08000U, 0x04000U, 0x08000U, 0x08000U,
                        0x40000U, 0x80000U, 0x08000U
                    };
                    u32 mid = (u32)(state & 0x3FFF);
                    u32 lim = (st->game == N64_GAME_MP1) ? 35U : 38U;
                    n64_wr32(ctx, work + 0x5CU, (mid < lim) ? cmot_bits[mid] : 0U);
                }
            }
            if (slot->custom_mot_state != (s16)state || was_done) {
                /* N64HmfMotionShift flags: bit 0 = pause, bit 1 = loop */
                s32 n64_flags = slot->custom_mot_loop[state] ? 2 : 0;
                slot->custom_mot_state = (s16)state;
                st->hmfs[hmf_id].cur_mot = slot->custom_mot[state];
                if (st->hmf_pool_vaddr != 0U) {
                    u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
                    if (st->game == N64_GAME_MP1) {
                        n64_wr16(ctx, base + 0x08U, (u16)state);
                    } else {
                        n64_wr8(ctx, base + 0x02U, (u32)state & 0xFFU);
                        n64_wr8(ctx, base + 0x04U, 0xFFU);
                        st->hmfs[hmf_id].last_ram_mot_id = (u8)(state & 0xFFU);
                        st->hmfs[hmf_id].last_ram_shift_id = 0xFFU;
                    }
                }
                N64HmfMotionSet(st->hmfs[hmf_id].mp4_mdl, slot->custom_mot[state]);
                N64HmfMotionFlagSet(st->hmfs[hmf_id].mp4_mdl, 7, n64_flags);
                n64_abi_mot_len_sync(ctx, state, slot->custom_mot[state], st->hmfs[hmf_id].mp4_mdl);
            }
            ctx->r[2] = 1U;
            return;
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_PlayerMotionSwap(u32 obj_vaddr, s32 idxA, s32 idxB)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot = n64_abi_find_obj(st, obj_vaddr);

    if (slot != NULL) {
        if (slot->player_idx >= 0) {
            N64PlayerMotionSwap(&slot->host_obj, idxA, idxB);
        }
        if (idxA >= 0 && idxA < N64_PLAYER_MOT_MAX && idxB >= 0 && idxB < N64_PLAYER_MOT_MAX) {
            s16 tm = slot->custom_mot[idxA];
            u8 tl = slot->custom_mot_loop[idxA];
            slot->custom_mot[idxA] = slot->custom_mot[idxB];
            slot->custom_mot_loop[idxA] = slot->custom_mot_loop[idxB];
            slot->custom_mot[idxB] = tm;
            slot->custom_mot_loop[idxB] = tl;
        }
    }
}

void N64Abi_PlayerUpdate(N64CpuCtx *ctx)
{
    N64AbiObj *slot = n64_abi_find_obj(&n64AbiState, ctx->r[4]);

    if (slot != NULL && slot->player_idx >= 0) {
        N64PlayerUpdate(&slot->host_obj);
    }
}

void N64Abi_PlayerMotionTimeGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot = n64_abi_find_obj(st, ctx->r[4]);
    f32 t = 0.0f;

    if (slot != NULL && slot->player_idx >= 0) {
        t = N64PlayerMotionTime(&slot->host_obj);
    } else if (slot != NULL) {
        s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
        if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0) {
            t = Hu3DMotionTimeGet(st->hmfs[hmf_id].mp4_mdl) / N64HmfFrameScaleGet();
        }
    }
    n64_set_f32(ctx, 0, t);
}

void N64Abi_PlayerMotionLenGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot = n64_abi_find_obj(st, ctx->r[4]);
    s32 len = 30;

    if (slot != NULL && slot->player_idx >= 0) {
        len = N64PlayerMotionLen(&slot->host_obj);
    } else if (slot != NULL) {
        s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
        if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0) {
            len = (s32)(Hu3DMotionMaxTimeGet(st->hmfs[hmf_id].mp4_mdl) / N64HmfFrameScaleGet());
            if (len < 1) {
                len = 1;
            }
        }
    }
    ctx->r[2] = (u32)len;
}

u8 N64Abi_Mp2StageColGet(u32 obj_vaddr, u32 stage_id)
{
    N64AbiState *st = &n64AbiState;
    N64AbiObj *slot;
    s32 oi;

    if (obj_vaddr == 0U || stage_id >= 64U) {
        return 0U;
    }
    slot = n64_abi_find_obj(st, obj_vaddr);
    if (slot == NULL) {
        return 0U;
    }
    oi = (s32)(slot - st->objs);
    if (oi < 0 || oi >= N64_ABI_OBJ_MAX) {
        return 0U;
    }
    return n64AbiMp2ObjStageCol[oi][stage_id];
}

void N64Abi_Mp2StageRpyBasis(f32 rx_deg, f32 ry_deg, f32 rz_deg, Vec *r0, Vec *r1, Vec *r2)
{
    f32 sr = N64Sind(rx_deg);
    f32 cr = N64Cosd(rx_deg);
    f32 sp = N64Sind(ry_deg);
    f32 cp = N64Cosd(ry_deg);
    f32 sy = N64Sind(rz_deg);
    f32 cy = N64Cosd(rz_deg);

    r0->x = cp * cy;
    r0->y = cp * sy;
    r0->z = -sp;

    r1->x = sr * sp * cy - cr * sy;
    r1->y = sr * sp * sy + cr * cy;
    r1->z = sr * cp;

    r2->x = cr * sp * cy + sr * sy;
    r2->y = cr * sp * sy - sr * cy;
    r2->z = cr * cp;
}

s32 N64Abi_Mp2StagePolyGroundQuery(N64CpuCtx *ctx, u32 sobj, f32 qx, f32 qy, f32 qz, f32 *out_y, Vec *out_nrm)
{
    N64AbiState *st = &n64AbiState;
    u32 smdl_arr;
    s16 shmf;
    u32 cvtx, cpoly, pcnt, pi;
    f32 ox, oy, oz, ry, sx, sy, sz, dx, dz, lx, lz;
    f32 best_y = -65536.0f;
    s32 hit = 0;

    if (sobj == 0U || !st->initialized) {
        return 0;
    }
    smdl_arr = n64_rd32(ctx, sobj + 0x40U);
    if (smdl_arr == 0U) {
        return 0;
    }
    shmf = (s16)n64_rd16s(ctx, smdl_arr);
    if (shmf < 0 || shmf >= N64_ABI_HMF_MAX || !st->hmfs[shmf].used ||
        st->hmfs[shmf].col_vtx_vaddr == 0U || st->hmfs[shmf].col_poly_vaddr == 0U ||
        st->hmfs[shmf].col_poly_cnt == 0U) {
        return 0;
    }
    cvtx = st->hmfs[shmf].col_vtx_vaddr;
    cpoly = st->hmfs[shmf].col_poly_vaddr;
    pcnt = (u32)st->hmfs[shmf].col_poly_cnt;
    ox = n64_rd_f32(ctx, sobj + 0x18U);
    oy = n64_rd_f32(ctx, sobj + 0x1CU);
    oz = n64_rd_f32(ctx, sobj + 0x20U);
    ry = n64_rd_f32(ctx, sobj + 0x28U);
    sx = n64_rd_f32(ctx, sobj + 0x30U);
    sy = n64_rd_f32(ctx, sobj + 0x34U);
    sz = n64_rd_f32(ctx, sobj + 0x38U);
    if (sx <= 0.01f) sx = 1.0f;
    if (sy <= 0.01f) sy = 1.0f;
    if (sz <= 0.01f) sz = 1.0f;
    dx = qx - ox;
    dz = qz - oz;
    lx = dx;
    lz = dz;
    if (ry > 0.001f || ry < -0.001f) {
        f32 cr = N64Cosd(-ry);
        f32 sr = N64Sind(-ry);
        lx = dx * cr + dz * sr;
        lz = -dx * sr + dz * cr;
    }
    lx /= sx;
    lz /= sz;
    for (pi = 0U; pi < pcnt; pi++) {
        u32 po = cpoly + pi * 8U;
        s16 i0 = (s16)n64_rd16s(ctx, po + 2U);
        s16 i1 = (s16)n64_rd16s(ctx, po + 4U);
        s16 i2 = (s16)n64_rd16s(ctx, po + 6U);
        f32 x0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 0U);
        f32 y0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 2U);
        f32 z0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 4U);
        f32 x1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 0U);
        f32 y1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 2U);
        f32 z1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 4U);
        f32 x2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 0U);
        f32 y2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 2U);
        f32 z2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 4U);
        f32 denom = (z1 - z2) * (x0 - x2) + (x2 - x1) * (z0 - z2);
        f32 w0, w1, w2;
        if (denom > -0.001f && denom < 0.001f) {
            continue;
        }
        w0 = ((z1 - z2) * (lx - x2) + (x2 - x1) * (lz - z2)) / denom;
        w1 = ((z2 - z0) * (lx - x2) + (x0 - x2) * (lz - z2)) / denom;
        w2 = 1.0f - w0 - w1;
        if (w0 >= -0.002f && w1 >= -0.002f && w2 >= -0.002f) {
            f32 top_y = oy + sy * (w0 * y0 + w1 * y1 + w2 * y2);
            if (top_y <= (qy + 75.0f) && (!hit || top_y > best_y)) {
                best_y = top_y;
                hit = 1;
                if (out_nrm != NULL) {
                    f32 ux = x1 - x0, uy = y1 - y0, uz = z1 - z0;
                    f32 vx = x2 - x0, vy = y2 - y0, vz = z2 - z0;
                    f32 nx = uy * vz - uz * vy;
                    f32 ny = uz * vx - ux * vz;
                    f32 nz = ux * vy - uy * vx;
                    f32 nlen;
                    if (ny < 0.0f) {
                        nx = -nx;
                        ny = -ny;
                        nz = -nz;
                    }
                    nlen = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
                    if (nlen > 0.001f) {
                        nx /= nlen;
                        ny /= nlen;
                        nz /= nlen;
                        if (ry > 0.001f || ry < -0.001f) {
                            f32 cr = N64Cosd(ry);
                            f32 sr = N64Sind(ry);
                            f32 wnx = nx * cr + nz * sr;
                            f32 wnz = -nx * sr + nz * cr;
                            nx = wnx;
                            nz = wnz;
                        }
                        out_nrm->x = nx;
                        out_nrm->y = ny;
                        out_nrm->z = nz;
                    } else {
                        out_nrm->x = 0.0f;
                        out_nrm->y = 1.0f;
                        out_nrm->z = 0.0f;
                    }
                }
            }
        }
    }
    if (hit && out_y != NULL) {
        *out_y = best_y;
    }
    return hit;
}

s32 N64Abi_Mp2StagePolyWallPush(N64CpuCtx *ctx, u32 sobj, f32 sx, f32 sy, f32 sz,
    f32 srad, f32 *out_wx, f32 *out_wz)
{
    N64AbiState *st = &n64AbiState;
    u32 smdl_arr;
    s16 shmf;
    u32 cvtx, cpoly, pcnt, pi;
    f32 ox, oy, oz, ry, cr = 1.0f, sr = 0.0f;
    f32 dx, dz, orig_lx, orig_lz, lx, lz;
    s32 rot_en = 0;
    s32 pushed = 0;

    if (out_wx != NULL) {
        *out_wx = 0.0f;
    }
    if (out_wz != NULL) {
        *out_wz = 0.0f;
    }
    if (sobj == 0U || !st->initialized) {
        return 0;
    }
    smdl_arr = n64_rd32(ctx, sobj + 0x40U);
    if (smdl_arr == 0U) {
        return 0;
    }
    shmf = (s16)n64_rd16s(ctx, smdl_arr);
    if (shmf < 0 || shmf >= N64_ABI_HMF_MAX || !st->hmfs[shmf].used ||
        st->hmfs[shmf].col_vtx_vaddr == 0U || st->hmfs[shmf].col_poly_vaddr == 0U ||
        st->hmfs[shmf].col_poly_cnt == 0U) {
        return 0;
    }
    cvtx = st->hmfs[shmf].col_vtx_vaddr;
    cpoly = st->hmfs[shmf].col_poly_vaddr;
    pcnt = (u32)st->hmfs[shmf].col_poly_cnt;
    if (pcnt > 512U) {
        pcnt = 512U;
    }
    ox = n64_rd_f32(ctx, sobj + 0x18U);
    oy = n64_rd_f32(ctx, sobj + 0x1CU);
    oz = n64_rd_f32(ctx, sobj + 0x20U);
    ry = n64_rd_f32(ctx, sobj + 0x28U);
    dx = sx - ox;
    dz = sz - oz;
    lx = dx;
    lz = dz;
    if (ry > 0.001f || ry < -0.001f) {
        cr = N64Cosd(-ry);
        sr = N64Sind(-ry);
        lx = dx * cr + dz * sr;
        lz = -dx * sr + dz * cr;
        rot_en = 1;
    }
    orig_lx = lx;
    orig_lz = lz;
    for (pi = 0U; pi < pcnt; pi++) {
        u32 po = cpoly + pi * 8U;
        s16 i0 = (s16)n64_rd16s(ctx, po + 2U);
        s16 i1 = (s16)n64_rd16s(ctx, po + 4U);
        s16 i2 = (s16)n64_rd16s(ctx, po + 6U);
        f32 x0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 0U);
        f32 y0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 2U);
        f32 z0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 4U);
        f32 x1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 0U);
        f32 y1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 2U);
        f32 z1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 4U);
        f32 x2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 0U);
        f32 y2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 2U);
        f32 z2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 4U);
        f32 ux = x1 - x0, uy = y1 - y0, uz = z1 - z0;
        f32 vx = x2 - x0, vy = y2 - y0, vz = z2 - z0;
        f32 nx = uy * vz - uz * vy;
        f32 ny = uz * vx - ux * vz;
        f32 nz = ux * vy - uy * vx;
        f32 nlen = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
        f32 tri_min_y, tri_max_y, wlen, wnx, wnz;
        f32 d01, d12, d20, ax, az, bx, bz, ex, ez, elen2, t, cx, cz;
        f32 sd, ddx, ddz, dist2;

        if (nlen <= 0.001f || (ny > 0.3f * nlen) || (ny < -0.3f * nlen)) {
            continue;
        }
        tri_min_y = y0;
        if (y1 < tri_min_y) tri_min_y = y1;
        if (y2 < tri_min_y) tri_min_y = y2;
        tri_max_y = y0;
        if (y1 > tri_max_y) tri_max_y = y1;
        if (y2 > tri_max_y) tri_max_y = y2;
        tri_min_y += oy;
        tri_max_y += oy;
        if (sy >= (tri_max_y - 35.0f) || (sy + 120.0f) <= tri_min_y) {
            continue;
        }
        wlen = (f32)sqrt((double)(nx * nx + nz * nz));
        if (wlen <= 0.001f) {
            continue;
        }
        wnx = nx / wlen;
        wnz = nz / wlen;
        d01 = (x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0);
        d12 = (x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1);
        d20 = (x0 - x2) * (x0 - x2) + (z0 - z2) * (z0 - z2);
        if (d01 >= d12 && d01 >= d20) {
            ax = x0; az = z0; bx = x1; bz = z1;
        } else if (d12 >= d20) {
            ax = x1; az = z1; bx = x2; bz = z2;
        } else {
            ax = x2; az = z2; bx = x0; bz = z0;
        }
        ex = bx - ax;
        ez = bz - az;
        elen2 = ex * ex + ez * ez;
        if (elen2 <= 0.001f) {
            continue;
        }
        t = ((lx - ax) * ex + (lz - az) * ez) / elen2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        cx = ax + t * ex;
        cz = az + t * ez;
        sd = (lx - ax) * wnx + (lz - az) * wnz;
        ddx = lx - cx;
        ddz = lz - cz;
        dist2 = ddx * ddx + ddz * ddz;
        if (sd > -60.0f && sd < srad) {
            if (t > 0.0f && t < 1.0f) {
                f32 push = srad - sd;
                lx += wnx * push;
                lz += wnz * push;
                pushed = 1;
            } else if (dist2 < srad * srad && dist2 > 0.0001f) {
                f32 d = (f32)sqrt((double)dist2);
                f32 push = srad - d;
                lx += (ddx / d) * push;
                lz += (ddz / d) * push;
                pushed = 1;
            }
        }
    }
    if (pushed) {
        f32 dlx = lx - orig_lx;
        f32 dlz = lz - orig_lz;
        if (rot_en) {
            f32 crp = N64Cosd(ry);
            f32 srp = N64Sind(ry);
            if (out_wx != NULL) *out_wx = dlx * crp + dlz * srp;
            if (out_wz != NULL) *out_wz = -dlx * srp + dlz * crp;
        } else {
            if (out_wx != NULL) *out_wx = dlx;
            if (out_wz != NULL) *out_wz = dlz;
        }
    }
    return pushed;
}

void N64Abi_Mp2PlayerMotTick(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 obj_vaddr = ctx->r[4];
    N64AbiObj *slot = n64_abi_find_obj(st, obj_vaddr);
    u32 work;
    s32 done = 0;

    if (slot != NULL && st->layout != NULL) {
        u32 done_off = (st->game == N64_GAME_MP1) ? 0xC0U : 0xD0U;
        work = n64_rd32(ctx, obj_vaddr + st->layout->om_data_off);
        if (work != 0U) {
            if (slot->player_idx >= 0) {
                if (N64PlayerMotionFinished(&slot->host_obj)) {
                    n64_wr16(ctx, work + done_off, 0xFFFFU);
                    done = 1;
                }
            } else {
                s16 hmf_id = n64_abi_obj_hmf0(st, ctx, slot);
                if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0 &&
                    st->hmfs[hmf_id].mp4_mdl < HU3D_MODEL_MAX) {
                    s16 mp4_m = st->hmfs[hmf_id].mp4_mdl;
                    if (Hu3DData[mp4_m].motIdShift == -1 &&
                        (Hu3DData[mp4_m].motAttr & HU3D_MOTATTR_LOOP) == 0U &&
                        Hu3DData[mp4_m].motWork.end > 0.0f &&
                        Hu3DData[mp4_m].motWork.time >= (Hu3DData[mp4_m].motWork.end - 0.5f)) {
                        n64_wr16(ctx, work + done_off, 0xFFFFU);
                        done = 1;
                    }
                }
            }
        }
    }
    ctx->r[2] = (u32)done;
}

void N64Abi_DynVtxAttach(N64CpuCtx *ctx, s16 hmf_id)
{
    N64AbiState *st = &n64AbiState;
    N64AbiHmf *hmf;
    HSFDATA *hsf;
    s32 oi, best_oi = -1, best_fcnt = 0;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    HSFBUFFER *fbuf;
    Vec *vtx_arr;
    HSFFACE *face_arr;
    s32 vcnt, fcnt, fi, vi, slot_idx;
    u32 sub_vaddr, faces_vaddr, orig_vaddr, dyn0_vaddr, dyn1_vaddr;
    u32 hbase, dummy;

    if (st->mem == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    hmf = &st->hmfs[hmf_id];
    if (!hmf->used || hmf->mp4_mdl < 0 || hmf->mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    /* Only attach to models that request dynamic vertices (m244/m133 tiles, m114/m233 Face Lift, m109 pipes, m131 rope) */
    if (hmf->n64_num != 0x003C0001 &&
        !(st->game == N64_GAME_MP1 &&
          (hmf->n64_num == 0x00200001 || hmf->n64_num == 0x00200002 ||
           hmf->n64_num == 0x00340001 || hmf->n64_num == 0x001B0001 ||
           hmf->n64_num == 0x001B0003 || hmf->n64_num == 0x00320000)) &&
        !(st->game == N64_GAME_MP2 &&
          hmf->n64_num >= 0x00310001 && hmf->n64_num <= 0x00310030)) {
        return;
    }
    hsf = Hu3DData[hmf->mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *cand = &hsf->object[oi];
        if (cand->type == HSF_OBJ_MESH && cand->mesh.vertex != NULL && cand->mesh.face != NULL &&
            cand->mesh.vertex->count > 0 && cand->mesh.face->count > best_fcnt) {
            best_fcnt = cand->mesh.face->count;
            best_oi = oi;
        }
    }
    if (best_oi < 0 || best_fcnt <= 0) {
        return;
    }
    for (slot_idx = 0; slot_idx < N64_ABI_DYN_VTX_MAX; slot_idx++) {
        if (n64AbiDynVtx[slot_idx].used && n64AbiDynVtx[slot_idx].hmf_id == hmf_id) {
            return;
        }
    }
    for (slot_idx = 0; slot_idx < N64_ABI_DYN_VTX_MAX; slot_idx++) {
        if (!n64AbiDynVtx[slot_idx].used) {
            break;
        }
    }
    if (slot_idx >= N64_ABI_DYN_VTX_MAX) {
        return;
    }

    obj = &hsf->object[best_oi];
    vbuf = obj->mesh.vertex;
    fbuf = obj->mesh.face;
    vtx_arr = (Vec *)vbuf->data;
    face_arr = (HSFFACE *)fbuf->data;
    vcnt = (s32)vbuf->count;
    fcnt = (s32)fbuf->count;
    if (vtx_arr == NULL || face_arr == NULL || vcnt <= 0 || fcnt <= 0 || vcnt > 2048 || fcnt > 1024) {
        return;
    }

    sub_vaddr = N64HeapAlloc(st->mem, 0x60U, 0x44565342U);
    faces_vaddr = N64HeapAlloc(st->mem, (u32)fcnt * 0x18U, 0x44564643U);
    orig_vaddr = N64HeapAlloc(st->mem, (u32)vcnt * 16U, 0x44564F56U);
    dyn0_vaddr = N64HeapAlloc(st->mem, (u32)vcnt * 16U, 0x44564430U);
    dyn1_vaddr = N64HeapAlloc(st->mem, (u32)vcnt * 16U, 0x44564431U);
    if (sub_vaddr == 0U || faces_vaddr == 0U || orig_vaddr == 0U || dyn0_vaddr == 0U || dyn1_vaddr == 0U) {
        return;
    }
    memset(n64_ptr(ctx, sub_vaddr), 0, 0x60U);
    n64_wr16(ctx, sub_vaddr + 0x0EU, 0U);

    {
        s16 min_x = 32767, min_y = 32767, min_z = 32767;
        s16 max_x = -32768, max_y = -32768, max_z = -32768;
        memset(n64_ptr(ctx, orig_vaddr), 0, (u32)vcnt * 16U);
        for (vi = 0; vi < vcnt; vi++) {
            s16 vx = (s16)(vtx_arr[vi].x >= 0.0f ? (vtx_arr[vi].x + 0.5f) : (vtx_arr[vi].x - 0.5f));
            s16 vy = (s16)(vtx_arr[vi].y >= 0.0f ? (vtx_arr[vi].y + 0.5f) : (vtx_arr[vi].y - 0.5f));
            s16 vz = (s16)(vtx_arr[vi].z >= 0.0f ? (vtx_arr[vi].z + 0.5f) : (vtx_arr[vi].z - 0.5f));
            u32 vo = orig_vaddr + (u32)vi * 16U;
            if (vx < min_x) { min_x = vx; }
            if (vy < min_y) { min_y = vy; }
            if (vz < min_z) { min_z = vz; }
            if (vx > max_x) { max_x = vx; }
            if (vy > max_y) { max_y = vy; }
            if (vz > max_z) { max_z = vz; }
            n64_wr16(ctx, vo + 0U, (u16)vx);
            n64_wr16(ctx, vo + 2U, (u16)vy);
            n64_wr16(ctx, vo + 4U, (u16)vz);
        }
        n64_wr16(ctx, sub_vaddr + 0x4AU, (u16)min_x);
        n64_wr16(ctx, sub_vaddr + 0x4CU, (u16)min_y);
        n64_wr16(ctx, sub_vaddr + 0x4EU, (u16)min_z);
        n64_wr16(ctx, sub_vaddr + 0x50U, (u16)max_x);
        n64_wr16(ctx, sub_vaddr + 0x52U, (u16)max_y);
        n64_wr16(ctx, sub_vaddr + 0x54U, (u16)max_z);
    }
    memcpy(n64_ptr(ctx, dyn0_vaddr), n64_ptr(ctx, orig_vaddr), (u32)vcnt * 16U);
    memcpy(n64_ptr(ctx, dyn1_vaddr), n64_ptr(ctx, orig_vaddr), (u32)vcnt * 16U);

    memset(n64_ptr(ctx, faces_vaddr), 0, (u32)fcnt * 0x18U);
    {
        s32 out_fcnt = 0;
        for (fi = 0; fi < fcnt; ) {
            u32 fo = faces_vaddr + (u32)out_fcnt * 0x18U;
            s32 ftype = face_arr[fi].type & HSF_FACE_MASK;
            s16 qv[4];
            s32 npts = 0;
            f32 cx = 0.0f, cy = 0.0f, cz = 0.0f;
            s32 ci;

            if (ftype == HSF_FACE_TRI && (fi + 1) < fcnt &&
                (face_arr[fi + 1].type & HSF_FACE_MASK) == HSF_FACE_TRI) {
                s16 a0 = face_arr[fi].indices[0][0];
                s16 a1 = face_arr[fi].indices[1][0];
                s16 a2 = face_arr[fi].indices[2][0];
                s32 shared = 0;
                s16 extra = -1;
                for (ci = 0; ci < 3; ci++) {
                    s16 b = face_arr[fi + 1].indices[ci][0];
                    if (b == a0 || b == a1 || b == a2) {
                        shared++;
                    } else {
                        extra = b;
                    }
                }
                if (shared == 2 && extra >= 0 && extra < vcnt) {
                    qv[0] = a0;
                    qv[1] = a1;
                    qv[2] = a2;
                    qv[3] = extra;
                    npts = 4;
                    fi += 2;
                }
            }
            if (npts == 0) {
                npts = (ftype == HSF_FACE_QUAD) ? 4 : 3;
                for (ci = 0; ci < npts; ci++) {
                    qv[ci] = face_arr[fi].indices[ci][0];
                }
                fi++;
            }
            n64_wr8(ctx, fo + 0x00U, (u8)npts);
            for (ci = 0; ci < npts; ci++) {
                s16 vidx = qv[ci];
                s16 vx, vy, vz;
                if (vidx < 0 || vidx >= vcnt) {
                    vidx = 0;
                }
                n64_wr16(ctx, fo + 0x02U + (u32)ci * 2U, (u16)vidx);
                vx = (s16)(vtx_arr[vidx].x >= 0.0f ? (vtx_arr[vidx].x + 0.5f) : (vtx_arr[vidx].x - 0.5f));
                vy = (s16)(vtx_arr[vidx].y >= 0.0f ? (vtx_arr[vidx].y + 0.5f) : (vtx_arr[vidx].y - 0.5f));
                vz = (s16)(vtx_arr[vidx].z >= 0.0f ? (vtx_arr[vidx].z + 0.5f) : (vtx_arr[vidx].z - 0.5f));
                cx += (f32)vx;
                cy += (f32)vy;
                cz += (f32)vz;
            }
            cx /= (f32)npts;
            cy /= (f32)npts;
            cz /= (f32)npts;
            n64_wr_f32(ctx, fo + 0x0CU, cx);
            n64_wr_f32(ctx, fo + 0x10U, cy);
            n64_wr_f32(ctx, fo + 0x14U, cz);
            out_fcnt++;
        }
        n64_wr16(ctx, sub_vaddr + 0x10U, (u16)out_fcnt);
    }

    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    dummy = n64_rd32(ctx, hbase + st->layout->hmf_ptr_off);
    if (dummy != 0U) {
        if (st->game == N64_GAME_MP1) {
            n64_wr32(ctx, dummy + 0x80U, sub_vaddr);
            n64_wr32(ctx, dummy + 0xD0U, faces_vaddr);
            n64_wr16(ctx, dummy + 0x72U, (u16)vcnt);
            n64_wr32(ctx, dummy + 0x04U, orig_vaddr);
            n64_wr32(ctx, dummy + 0x08U, dyn0_vaddr);
            n64_wr32(ctx, dummy + 0x0CU, dyn1_vaddr);
        } else {
            n64_wr32(ctx, dummy + 0x64U, sub_vaddr);
            n64_wr32(ctx, dummy + 0xB4U, faces_vaddr);
            n64_wr16(ctx, dummy + 0x14U, (u16)vcnt);
            n64_wr16(ctx, dummy + 0x18U, (u16)vcnt);
            n64_wr32(ctx, dummy + 0x40U, orig_vaddr);
            n64_wr32(ctx, dummy + 0x44U, dyn0_vaddr);
            n64_wr32(ctx, dummy + 0x48U, dyn1_vaddr);
        }
    }

    n64AbiDynVtx[slot_idx].used = 1;
    n64AbiDynVtx[slot_idx].hmf_id = hmf_id;
    n64AbiDynVtx[slot_idx].mp4_mdl = hmf->mp4_mdl;
    n64AbiDynVtx[slot_idx].obj_idx = (s16)best_oi;
    n64AbiDynVtx[slot_idx].vtx_cnt = (u16)vcnt;
    n64AbiDynVtx[slot_idx].orig_vaddr = orig_vaddr;
    n64AbiDynVtx[slot_idx].dyn_vaddr[0] = dyn0_vaddr;
    n64AbiDynVtx[slot_idx].dyn_vaddr[1] = dyn1_vaddr;
}

static void n64_abi_sync_dyn_vtx(N64AbiState *st)
{
    N64CpuCtx *cpu;
    s32 i;

    if (st == NULL || st->cpu == NULL) {
        return;
    }
    cpu = st->cpu;
    for (i = 0; i < N64_ABI_DYN_VTX_MAX; i++) {
        N64AbiDynVtx *dv = &n64AbiDynVtx[i];
        HSFDATA *hsf;
        Vec *vtx_arr;
        u32 buf_idx = 0U;
        u32 dv_base;
        s32 vi;
        s32 dirty = 0;

        if (!dv->used || dv->hmf_id < 0 || dv->hmf_id >= N64_ABI_HMF_MAX ||
            !st->hmfs[dv->hmf_id].used || st->hmfs[dv->hmf_id].mp4_mdl != dv->mp4_mdl ||
            dv->mp4_mdl < 0 || dv->mp4_mdl >= HU3D_MODEL_MAX) {
            continue;
        }
        hsf = Hu3DData[dv->mp4_mdl].hsf;
        if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL ||
            dv->obj_idx < 0 || dv->obj_idx >= hsf->objectNum ||
            hsf->object[dv->obj_idx].type != HSF_OBJ_MESH ||
            hsf->object[dv->obj_idx].mesh.vertex == NULL ||
            hsf->object[dv->obj_idx].mesh.vertex->data == NULL) {
            continue;
        }
        if (st->game == N64_GAME_MP1) {
            buf_idx = n64_rd8u(cpu, 0x800F37F0U) & 1U;
        } else if (st->game == N64_GAME_MP2) {
            buf_idx = n64_rd8u(cpu, 0x800FDBE0U) & 1U;
        }
        dv_base = dv->dyn_vaddr[buf_idx];
        vtx_arr = (Vec *)hsf->object[dv->obj_idx].mesh.vertex->data;
        for (vi = 0; vi < (s32)dv->vtx_cnt; vi++) {
            u32 oo = dv->orig_vaddr + (u32)vi * 16U;
            u32 dofs = dv_base + (u32)vi * 16U;
            s16 dx = (s16)n64_rd16s(cpu, dofs + 0U);
            s16 dy = (s16)n64_rd16s(cpu, dofs + 2U);
            s16 dz = (s16)n64_rd16s(cpu, dofs + 4U);
            u16 ds = (u16)n64_rd16u(cpu, dofs + 8U);
            u16 os = (u16)n64_rd16u(cpu, oo + 8U);
            f32 nx = (f32)dx;
            f32 ny = (ds != os) ? ((f32)(s16)n64_rd16s(cpu, oo + 2U) - 40.0f) : (f32)dy;
            f32 nz = (f32)dz;
            if (vtx_arr[vi].x != nx || vtx_arr[vi].y != ny || vtx_arr[vi].z != nz) {
                vtx_arr[vi].x = nx;
                vtx_arr[vi].y = ny;
                vtx_arr[vi].z = nz;
                dirty = 1;
            }
        }
        if (dirty) {
            DCStoreRange(vtx_arr, (u32)dv->vtx_cnt * (u32)sizeof(Vec));
        }
    }
}

void N64Abi_DynVtxColorAttach(N64CpuCtx *ctx, s16 hmf_id)
{
    N64AbiState *st = &n64AbiState;
    N64AbiHmf *hmf;
    HSFDATA *hsf;
    s32 oi, best_oi = -1, slot_idx;
    HSFOBJECT *obj;
    HSFBUFFER *vbuf;
    HSFBUFFER *fbuf;
    Vec *vtx_arr;
    HSFFACE *face_arr;
    s32 vcnt, fcnt, fi, vi;
    u32 base_vaddr, vtx_vaddr, faces_vaddr;
    u32 hbase, dummy;
    GXColor *new_cols;
    HSFCONSTDATA *cd;

    if (st->mem == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    hmf = &st->hmfs[hmf_id];
    if (!hmf->used || hmf->mp4_mdl < 0 || hmf->mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[hmf->mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *cand = &hsf->object[oi];
        if (cand->type == HSF_OBJ_MESH && cand->mesh.vertex != NULL && cand->mesh.face != NULL &&
            cand->mesh.color != NULL && cand->mesh.vertex->count > 0 && cand->mesh.face->count > 0) {
            best_oi = oi;
            break;
        }
    }
    if (best_oi < 0) {
        return;
    }
    for (slot_idx = 0; slot_idx < N64_ABI_DYN_COL_MAX; slot_idx++) {
        if (n64AbiDynCols[slot_idx].used && n64AbiDynCols[slot_idx].hmf_id == hmf_id) {
            return;
        }
    }
    for (slot_idx = 0; slot_idx < N64_ABI_DYN_COL_MAX; slot_idx++) {
        if (!n64AbiDynCols[slot_idx].used) {
            break;
        }
    }
    if (slot_idx >= N64_ABI_DYN_COL_MAX) {
        return;
    }

    obj = &hsf->object[best_oi];
    vbuf = obj->mesh.vertex;
    fbuf = obj->mesh.face;
    vtx_arr = (Vec *)vbuf->data;
    face_arr = (HSFFACE *)fbuf->data;
    vcnt = (s32)vbuf->count;
    fcnt = (s32)fbuf->count;
    if (vtx_arr == NULL || face_arr == NULL || vcnt <= 0 || fcnt <= 0 || vcnt > 2048 || fcnt > 1024) {
        return;
    }

    new_cols = (GXColor *)HuMemDirectMallocNum(HEAP_MODEL, (u32)vcnt * 4U, Hu3DData[hmf->mp4_mdl].mallocNo);
    if (new_cols == NULL) {
        return;
    }
    for (vi = 0; vi < vcnt; vi++) {
        new_cols[vi].r = 255;
        new_cols[vi].g = 255;
        new_cols[vi].b = 255;
        new_cols[vi].a = 255;
    }
    obj->mesh.color->data = new_cols;
    obj->mesh.color->count = vcnt;
    for (fi = 0; fi < fcnt; fi++) {
        s32 npts = ((face_arr[fi].type & HSF_FACE_MASK) == HSF_FACE_QUAD) ? 4 : 3;
        s32 ci;
        for (ci = 0; ci < npts; ci++) {
            s16 vidx = face_arr[fi].indices[ci][0];
            if (vidx < 0 || vidx >= vcnt) {
                vidx = 0;
            }
            face_arr[fi].indices[ci][2] = vidx;
        }
    }
    DCFlushRange(new_cols, (u32)vcnt * 4U);
    cd = (HSFCONSTDATA *)obj->constData;
    if (cd != NULL) {
        if (cd->dlBuf != NULL) {
            HuMemDirectFree(cd->dlBuf);
        }
        if (cd->drawData != NULL) {
            HuMemDirectFree(cd->drawData);
        }
        HuMemDirectFree(cd);
        obj->constData = NULL;
    }
    MakeDisplayList(hmf->mp4_mdl, Hu3DData[hmf->mp4_mdl].mallocNo);

    base_vaddr = N64HeapAlloc(st->mem, (u32)vcnt * 16U, 0x44434256U);
    vtx_vaddr = N64HeapAlloc(st->mem, (u32)vcnt * 16U, 0x44434456U);
    faces_vaddr = N64HeapAlloc(st->mem, (u32)fcnt * 0x18U, 0x44434643U);
    if (base_vaddr == 0U || vtx_vaddr == 0U || faces_vaddr == 0U) {
        return;
    }
    memset(n64_ptr(ctx, base_vaddr), 0, (u32)vcnt * 16U);
    for (vi = 0; vi < vcnt; vi++) {
        s16 vx = (s16)(vtx_arr[vi].x >= 0.0f ? (vtx_arr[vi].x + 0.5f) : (vtx_arr[vi].x - 0.5f));
        s16 vy = (s16)(vtx_arr[vi].y >= 0.0f ? (vtx_arr[vi].y + 0.5f) : (vtx_arr[vi].y - 0.5f));
        s16 vz = (s16)(vtx_arr[vi].z >= 0.0f ? (vtx_arr[vi].z + 0.5f) : (vtx_arr[vi].z - 0.5f));
        u32 vo = base_vaddr + (u32)vi * 16U;
        n64_wr16(ctx, vo + 0U, (u16)vx);
        n64_wr16(ctx, vo + 2U, (u16)vy);
        n64_wr16(ctx, vo + 4U, (u16)vz);
        n64_wr8(ctx, vo + 12U, 255U);
        n64_wr8(ctx, vo + 13U, 255U);
        n64_wr8(ctx, vo + 14U, 255U);
        n64_wr8(ctx, vo + 15U, 255U);
    }
    memcpy(n64_ptr(ctx, vtx_vaddr), n64_ptr(ctx, base_vaddr), (u32)vcnt * 16U);

    memset(n64_ptr(ctx, faces_vaddr), 0, (u32)fcnt * 0x18U);
    for (fi = 0; fi < fcnt; fi++) {
        u32 fo = faces_vaddr + (u32)fi * 0x18U;
        s32 npts = ((face_arr[fi].type & HSF_FACE_MASK) == HSF_FACE_QUAD) ? 4 : 3;
        s32 ci;
        n64_wr8(ctx, fo + 0x00U, (u8)npts);
        for (ci = 0; ci < npts; ci++) {
            s16 vidx = face_arr[fi].indices[ci][0];
            if (vidx < 0 || vidx >= vcnt) {
                vidx = 0;
            }
            n64_wr16(ctx, fo + 0x02U + (u32)ci * 2U, (u16)vidx);
        }
    }

    hbase = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    dummy = n64_rd32(ctx, hbase + st->layout->hmf_ptr_off);
    if (dummy != 0U) {
        n64_wr16(ctx, dummy + 0x1AU, (u16)fcnt);
        n64_wr32(ctx, dummy + 0x40U, base_vaddr);
        n64_wr32(ctx, dummy + 0x44U, vtx_vaddr);
        n64_wr32(ctx, dummy + 0x48U, vtx_vaddr);
        n64_wr32(ctx, dummy + 0xB4U, faces_vaddr);
    }

    n64AbiDynCols[slot_idx].used = 1;
    n64AbiDynCols[slot_idx].hmf_id = hmf_id;
    n64AbiDynCols[slot_idx].mp4_mdl = hmf->mp4_mdl;
    n64AbiDynCols[slot_idx].obj_idx = (s16)best_oi;
    n64AbiDynCols[slot_idx].vtx_cnt = (u16)vcnt;
    n64AbiDynCols[slot_idx].vtx_vaddr = vtx_vaddr;
}

static void n64_abi_sync_dyn_vtx_color(N64AbiState *st)
{
    N64CpuCtx *cpu;
    s32 i;

    if (st == NULL || st->cpu == NULL) {
        return;
    }
    cpu = st->cpu;
    for (i = 0; i < N64_ABI_DYN_COL_MAX; i++) {
        N64AbiDynCol *dc = &n64AbiDynCols[i];
        HSFDATA *hsf;
        GXColor *cols;
        s32 vi;
        s32 dirty = 0;

        if (!dc->used || dc->hmf_id < 0 || dc->hmf_id >= N64_ABI_HMF_MAX ||
            !st->hmfs[dc->hmf_id].used || dc->mp4_mdl < 0 || dc->mp4_mdl >= HU3D_MODEL_MAX) {
            continue;
        }
        hsf = Hu3DData[dc->mp4_mdl].hsf;
        if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL ||
            dc->obj_idx < 0 || dc->obj_idx >= hsf->objectNum ||
            hsf->object[dc->obj_idx].mesh.color == NULL ||
            hsf->object[dc->obj_idx].mesh.color->data == NULL) {
            continue;
        }
        cols = (GXColor *)hsf->object[dc->obj_idx].mesh.color->data;
        for (vi = 0; vi < (s32)dc->vtx_cnt; vi++) {
            u32 vo = dc->vtx_vaddr + (u32)vi * 16U;
            u8 r = (u8)n64_rd8u(cpu, vo + 12U);
            u8 g = (u8)n64_rd8u(cpu, vo + 13U);
            u8 b = (u8)n64_rd8u(cpu, vo + 14U);
            if (cols[vi].r != r || cols[vi].g != g || cols[vi].b != b) {
                cols[vi].r = r;
                cols[vi].g = g;
                cols[vi].b = b;
                cols[vi].a = 255;
                dirty = 1;
            }
        }
        if (dirty) {
            DCFlushRange(cols, (u32)dc->vtx_cnt * 4U);
        }
    }
}

void N64Abi_M249AttachFlag(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 flag_hmf = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 data_num;
    s32 is_white;
    s32 parent_hmf;
    s32 slot;
    Vec pos_ofs;
    Vec rot_ofs;

    if (!st->initialized || st->game != N64_GAME_MP2 || st->ovl_id != 49) {
        return;
    }
    if (flag_hmf < 0 || flag_hmf >= N64_ABI_HMF_MAX || !st->hmfs[flag_hmf].used ||
        st->hmfs[flag_hmf].mp4_mdl < 0 || st->hmfs[flag_hmf].hook_char >= 0) {
        return;
    }
    data_num = st->hmfs[flag_hmf].n64_num;
    if (data_num < 0x00410000 || data_num > 0x00410017 || (data_num & 1) != 0) {
        return;
    }
    is_white = ((data_num & 3) == 2) ? 1 : 0;
    parent_hmf = flag_hmf - (is_white ? 2 : 1);
    if (parent_hmf < 0 || parent_hmf >= N64_ABI_HMF_MAX ||
        !st->hmfs[parent_hmf].used || !st->hmfs[parent_hmf].is_char ||
        st->hmfs[parent_hmf].char_no < 0) {
        return;
    }
    slot = is_white ? CHAR_HOOK_HAND_L : CHAR_HOOK_HAND_R;
    pos_ofs.x = 0.0f;
    pos_ofs.y = 0.0f;
    pos_ofs.z = 0.0f;
    rot_ofs.x = 0.0f;
    rot_ofs.y = 0.0f;
    rot_ofs.z = 0.0f;
    {
        s32 chr = (s32)st->hmfs[parent_hmf].char_no;
        f32 ry_mag = 20.0f;
        if (CharGuestGet((s16)chr) == CHAR_GUEST_NONE) {
            static const f32 hero_ry[8] = {
                20.0f, 25.0f, 25.0f, -90.0f, 35.0f, 50.0f, 25.0f, 25.0f
            };
            if (chr >= 0 && chr < 8) {
                ry_mag = hero_ry[chr];
            }
        }
        rot_ofs.y = is_white ? ry_mag : -ry_mag;
    }
    if (CharHookAttach((s32)st->hmfs[parent_hmf].char_no, slot,
                       st->hmfs[flag_hmf].mp4_mdl, &pos_ofs, &rot_ofs) >= 0) {
        st->hmfs[flag_hmf].hook_char = st->hmfs[parent_hmf].char_no;
        st->hmfs[flag_hmf].hook_slot = (s8)slot;
        if (st->hmf_pool_vaddr != 0U && st->layout != NULL) {
            u32 base = st->hmf_pool_vaddr + (u32)flag_hmf * N64_HMF_STRIDE;
            u32 attr = n64_rd32(ctx, base + st->layout->hmf_attr_off) & ~4U;
            n64_wr32(ctx, base + st->layout->hmf_attr_off, attr);
            st->hmfs[flag_hmf].last_attr = attr;
        }
        N64ModelDispSet(st->hmfs[flag_hmf].mp4_mdl, 1);
    }
}

void N64Abi_ModelFlipWinding(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 mp4_mdl = n64_abi_hmf_to_mp4(st, (s32)(s16)(ctx->r[4] & 0xFFFFU));

    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
        if ((Hu3DData[mp4_mdl].attr & HU3D_ATTR_CULL_FRONT) != 0U) {
            Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_CULL_FRONT);
        } else {
            Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_CULL_FRONT);
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_ModelSubObjVtxColorSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    const char *name = (ctx->r[5] != 0U && st->mem != NULL)
        ? (const char *)N64RecompTryPtr(st->mem, ctx->r[5]) : NULL;
    u8 cr = (u8)(ctx->r[6] & 0xFFU);
    u8 cg = (u8)(ctx->r[7] & 0xFFU);
    u8 cb = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);
    u32 col_idx = N64AbiArgStack32(ctx, 5);

    if (name != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX &&
        st->hmfs[hmf_id].used && st->hmfs[hmf_id].mp4_mdl >= 0 &&
        st->hmfs[hmf_id].mp4_mdl < HU3D_MODEL_MAX) {
        HSFDATA *hsf = Hu3DData[st->hmfs[hmf_id].mp4_mdl].hsf;
        if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->object != NULL) {
            HSFOBJECT *target = NULL;
            s32 oi;
            for (oi = 0; oi < hsf->objectNum; oi++) {
                if (hsf->object[oi].name != NULL &&
                    strcmp(hsf->object[oi].name, name) == 0) {
                    target = &hsf->object[oi];
                    break;
                }
            }
            if (target == NULL && st->hmfs[hmf_id].n64_num == 0x0008000B &&
                strcmp(name, "c100_1-hata_R") == 0) {
                for (oi = 0; oi < hsf->objectNum; oi++) {
                    if (hsf->object[oi].name != NULL &&
                        strcmp(hsf->object[oi].name, "mp2_8_11_o9") == 0) {
                        target = &hsf->object[oi];
                        break;
                    }
                }
            } else if (target == NULL && st->hmfs[hmf_id].n64_num == 0x0000005A) {
                const char *mp1_flag_obj = NULL;
                if (strcmp(name, "c100_001-hata_L") == 0) {
                    mp1_flag_obj = "mp1_0_90_o10";
                } else if (strcmp(name, "c100_001-hata_R") == 0) {
                    mp1_flag_obj = "mp1_0_90_o14";
                }
                if (mp1_flag_obj != NULL) {
                    for (oi = 0; oi < hsf->objectNum; oi++) {
                        if (hsf->object[oi].name != NULL &&
                            strcmp(hsf->object[oi].name, mp1_flag_obj) == 0) {
                            target = &hsf->object[oi];
                            col_idx = 0U;
                            break;
                        }
                    }
                }
            }
            if (target != NULL && target->type == HSF_OBJ_MESH &&
                target->mesh.color != NULL && target->mesh.color->data != NULL &&
                col_idx < (u32)target->mesh.color->count) {
                u8 *cd = (u8 *)target->mesh.color->data;
                cd[col_idx * 4U + 0U] = cr;
                cd[col_idx * 4U + 1U] = cg;
                cd[col_idx * 4U + 2U] = cb;
                cd[col_idx * 4U + 3U] = 255U;
                DCFlushRange(cd, (u32)target->mesh.color->count * 4U);
            }
        }
    }
    ctx->r[2] = 0U;
}

static u32 n64_abi_hsf_bmp_bytes(const HSFBITMAP *bmp)
{
    u32 pixels;
    if (bmp == NULL || bmp->sizeX <= 0 || bmp->sizeY <= 0) {
        return 0U;
    }
    pixels = (u32)bmp->sizeX * (u32)bmp->sizeY;
    if (bmp->pixSize == 4) {
        return (pixels + 1U) / 2U;
    }
    if (bmp->pixSize == 8) {
        return pixels;
    }
    if (bmp->pixSize == 16) {
        return pixels * 2U;
    }
    if (bmp->pixSize == 32) {
        return pixels * 4U;
    }
    return pixels * 2U;
}

void N64Abi_ModelTexSwap(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    const char *dst_name = (ctx->r[5] != 0U && st->mem != NULL)
        ? (const char *)N64RecompTryPtr(st->mem, ctx->r[5]) : NULL;
    const char *src_name = (ctx->r[6] != 0U && st->mem != NULL)
        ? (const char *)N64RecompTryPtr(st->mem, ctx->r[6]) : NULL;

    if (src_name != NULL && dst_name != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX &&
        st->hmfs[hmf_id].used && st->hmfs[hmf_id].mp4_mdl >= 0 &&
        st->hmfs[hmf_id].mp4_mdl < HU3D_MODEL_MAX) {
        HSFDATA *dst_hsf = Hu3DData[st->hmfs[hmf_id].mp4_mdl].hsf;
        HSFBITMAP *dst_bmp = NULL;
        HSFBITMAP *src_bmp = NULL;
        s32 bi, hi;

        if (dst_hsf != NULL && dst_hsf != (HSFDATA *)-1 && dst_hsf->bitmap != NULL) {
            for (bi = 0; bi < dst_hsf->bitmapNum; bi++) {
                if (dst_hsf->bitmap[bi].name != NULL &&
                    strcmp(dst_hsf->bitmap[bi].name, dst_name) == 0) {
                    dst_bmp = &dst_hsf->bitmap[bi];
                    break;
                }
            }
            for (hi = 0; hi < N64_ABI_HMF_MAX && src_bmp == NULL; hi++) {
                HSFDATA *shsf;
                if (!st->hmfs[hi].used || st->hmfs[hi].mp4_mdl < 0 ||
                    st->hmfs[hi].mp4_mdl >= HU3D_MODEL_MAX) {
                    continue;
                }
                shsf = Hu3DData[st->hmfs[hi].mp4_mdl].hsf;
                if (shsf == NULL || shsf == (HSFDATA *)-1 || shsf->bitmap == NULL) {
                    continue;
                }
                for (bi = 0; bi < shsf->bitmapNum; bi++) {
                    if (shsf->bitmap[bi].name != NULL &&
                        strcmp(shsf->bitmap[bi].name, src_name) == 0) {
                        src_bmp = &shsf->bitmap[bi];
                        break;
                    }
                }
            }
            /* Fallback for MP1 Mushroom Mix-Up (m126): mushroom cap 0x002C0000 <- palette sheet 0x002C0001 */
            if (dst_bmp == NULL && st->hmfs[hmf_id].n64_num == 0x002C0000 && dst_hsf->bitmapNum > 0) {
                dst_bmp = &dst_hsf->bitmap[0];
            }
            if (src_bmp == NULL && st->hmfs[hmf_id].n64_num == 0x002C0000) {
                s32 want_idx = -1;
                if (strcmp(src_name, "32mt009_DEF") == 0) want_idx = 0;
                else if (strcmp(src_name, "32mt002_DEF") == 0) want_idx = 1;
                else if (strcmp(src_name, "32mt004_DEF") == 0) want_idx = 2;
                else if (strcmp(src_name, "32mt006_DEF") == 0) want_idx = 3;
                else if (strcmp(src_name, "32mt001_DEF") == 0) want_idx = 4;
                else if (strcmp(src_name, "32mt005_DEF") == 0) want_idx = 5;
                else if (strcmp(src_name, "32mt003_DEF") == 0) want_idx = 6;
                if (want_idx >= 0) {
                    for (hi = 0; hi < N64_ABI_HMF_MAX; hi++) {
                        HSFDATA *shsf;
                        if (!st->hmfs[hi].used || st->hmfs[hi].n64_num != 0x002C0001 ||
                            st->hmfs[hi].mp4_mdl < 0 || st->hmfs[hi].mp4_mdl >= HU3D_MODEL_MAX) {
                            continue;
                        }
                        shsf = Hu3DData[st->hmfs[hi].mp4_mdl].hsf;
                        if (shsf != NULL && shsf != (HSFDATA *)-1 && shsf->bitmap != NULL &&
                            want_idx < shsf->bitmapNum) {
                            src_bmp = &shsf->bitmap[want_idx];
                            break;
                        }
                    }
                }
            }
            if (dst_bmp != NULL && src_bmp != NULL &&
                dst_bmp->data != NULL && src_bmp->data != NULL &&
                dst_bmp->dataFmt == src_bmp->dataFmt &&
                dst_bmp->pixSize == src_bmp->pixSize &&
                dst_bmp->sizeX == src_bmp->sizeX &&
                dst_bmp->sizeY == src_bmp->sizeY) {
                u32 nbytes = n64_abi_hsf_bmp_bytes(dst_bmp);
                if (nbytes > 0U) {
                    memcpy(dst_bmp->data, src_bmp->data, nbytes);
                    DCFlushRange(dst_bmp->data, nbytes);
                    if (dst_bmp->palData != NULL && src_bmp->palData != NULL &&
                        dst_bmp->palSize > 0 && dst_bmp->palSize == src_bmp->palSize) {
                        u32 pbytes = (u32)dst_bmp->palSize * 2U;
                        memcpy(dst_bmp->palData, src_bmp->palData, pbytes);
                        DCFlushRange(dst_bmp->palData, pbytes);
                    }
                    GXInvalidateTexAll();
                }
            }
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_PlayerFlagSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 obj_vaddr = ctx->r[4];
    u32 off = ctx->r[5] & 0xFFU;
    u32 val = ctx->r[6] & 0xFFU;

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + lay->om_data_off);
        if (st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) {
            /* MP1 0x800090C4 / MP2 0x8000C024(obj, stage_id, mode): per-object stage
             * collision mask (1 = disabled, 2 = enabled), keyed by N64AbiObj slot. */
            N64AbiObj *pslot = n64_abi_find_obj(st, obj_vaddr);
            if (pslot != NULL && off < 64U) {
                s32 oi = (s32)(pslot - st->objs);
                if (oi >= 0 && oi < N64_ABI_OBJ_MAX) {
                    n64AbiMp2ObjStageCol[oi][off] = (u8)val;
                }
            }
            return;
        }
        if (data_ptr != 0U) {
            n64_wr8(ctx, data_ptr + off, val);
        }
    }
}

void N64Abi_PlayerFlagGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 obj_vaddr = ctx->r[4];
    u32 off = ctx->r[5] & 0xFFU;

    ctx->r[2] = 0U;
    if (obj_vaddr != 0U) {
        if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) && off < 64U) {
            ctx->r[2] = (u32)N64Abi_Mp2StageColGet(obj_vaddr, off);
            return;
        }
        {
            u32 data_ptr = n64_rd32(ctx, obj_vaddr + lay->om_data_off);
            if (data_ptr != 0U) {
                ctx->r[2] = n64_rd8u(ctx, data_ptr + off);
            }
        }
    }
}

/* Universal cross-rig bone/prop attachment via CharHook */
s32 N64Abi_PlayerPropAttach(s32 player_idx, s32 hook_slot, s16 prop_hmf_id,
                            const Vec *pos_ofs, const Vec *rot_ofs)
{
    N64AbiState *st = &n64AbiState;
    s16 prop_mdl = n64_abi_hmf_to_mp4(st, prop_hmf_id);
    Vec p_ofs;
    Vec r_ofs;

    if (player_idx < 0 || player_idx >= 4 || prop_mdl < 0) {
        return 0;
    }
    if (pos_ofs != NULL) {
        p_ofs = *pos_ofs;
    } else {
        p_ofs.x = p_ofs.y = p_ofs.z = 0.0f;
    }
    if (rot_ofs != NULL) {
        r_ofs = *rot_ofs;
    } else {
        r_ofs.x = r_ofs.y = r_ofs.z = 0.0f;
    }
    return CharHookAttach(GWPlayerCfg[player_idx].character, hook_slot, prop_mdl, &p_ofs, &r_ofs);
}

s32 N64Abi_PlayerBonePosGet(s32 player_idx, s32 hook_slot, Vec *out_pos)
{
    if (player_idx < 0 || player_idx >= 4 || out_pos == NULL) {
        return 0;
    }
    return CharHookPosGet(GWPlayerCfg[player_idx].character, hook_slot, out_pos);
}

s32 N64Abi_PlayerBoneMtxGet(s32 player_idx, s32 hook_slot, Mtx out_mtx)
{
    if (player_idx < 0 || player_idx >= 4) {
        return 0;
    }
    return CharHookMtxGet(GWPlayerCfg[player_idx].character, hook_slot, out_mtx);
}

/* =========================================================================
 * Raw ImgPack Esprites (in N64 Heap for GBI DLs), HuSpr* & Gfx Hooks
 * ========================================================================= */
static void n64_abi_spr_anm_ram_sync(N64AbiState *st, s32 idx, u32 anm_vaddr)
{
    u32 tbl_addr;

    if (st == NULL || st->cpu == NULL || idx < 0 || idx >= 64) {
        return;
    }
    tbl_addr = (st->game == N64_GAME_MP1) ? 0x800EC700U
        : (st->game == N64_GAME_MP2) ? 0x800F60B0U : 0x800C9530U;
    n64_wr32(st->cpu, tbl_addr + (u32)idx * 4U, anm_vaddr);
}




static s32 n64_abi_is_raw_imgpack(const u8 *buf, s32 fsize)
{
    u32 pic_off;
    u16 npic, w, h;
    u8 bpp;

    if (buf == NULL || fsize < 32) {
        return 0;
    }
    pic_off = n64_host_be32(buf);
    npic = n64_host_be16(buf + 16);
    w = n64_host_be16(buf + 20);
    h = n64_host_be16(buf + 22);
    bpp = buf[25];
    return ((pic_off == 0x20U || pic_off == 0x1BU) && npic >= 1U && npic <= 256U &&
            w >= 1U && w <= 1024U && h >= 1U && h <= 4096U &&
            (bpp == 4U || bpp == 8U || bpp == 16U || bpp == 32U)) ? 1 : 0;
}

static s32 n64_abi_is_valid_atb(const u8 *buf, s32 fsize)
{
    s16 bank_num, pat_num, bmp_num;
    u32 bank_off, pat_off, bmp_off;

    if (buf == NULL || fsize < 20) {
        return 0;
    }
    if (n64_abi_is_raw_imgpack(buf, fsize)) {
        return 0;
    }
    bank_num = (s16)n64_host_be16(buf + 0);
    pat_num = (s16)n64_host_be16(buf + 2);
    bmp_num = (s16)n64_host_be16(buf + 4);
    if (bank_num <= 0 || bank_num > 512 ||
        pat_num <= 0 || pat_num > 1024 ||
        bmp_num <= 0 || bmp_num > 1024) {
        return 0;
    }
    bank_off = n64_host_be32(buf + 8);
    pat_off = n64_host_be32(buf + 12);
    bmp_off = n64_host_be32(buf + 16);
    if (bank_off < 20U || bank_off >= (u32)fsize ||
        pat_off < 20U || pat_off >= (u32)fsize ||
        bmp_off < 20U || bmp_off >= (u32)fsize) {
        return 0;
    }
    return 1;
}

/* Load a validated MP4 ATB buffer for an N64 data ID regardless of kind 3 (ATB at base)
 * vs kind 4 (ATB at base | 0x80000000). Never returns a raw N64 ImgPack buffer. */
static void *n64_abi_read_atb_buf(s32 n64_num, s32 *out_dnum)
{
    s32 cands[2];
    s32 ci;

    if (out_dnum != NULL) {
        *out_dnum = -1;
    }
    if (n64_num < 0) {
        return NULL;
    }
    cands[0] = n64_num;
    cands[1] = n64_num | (s32)0x80000000U;
    for (ci = 0; ci < 2; ci++) {
        s32 dnum = N64ModelDataNumQuiet(cands[ci]);
        s32 fsize;
        void *raw;

        if (dnum < 0) {
            continue;
        }
        HuDataDirRead(dnum);
        fsize = HuDataGetSize(dnum);
        if (fsize < (s32)sizeof(ANIMDATA)) {
            continue;
        }
        raw = HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
        if (raw == NULL) {
            continue;
        }
        if (n64_abi_is_valid_atb((const u8 *)raw, fsize)) {
            if (out_dnum != NULL) {
                *out_dnum = dnum;
            }
            return raw;
        }
        HuDataClose(raw);
    }
    return NULL;
}

/* Load a validated raw N64 ImgPack buffer for an N64 data ID regardless of kind 3 vs kind 4. */
static u8 *n64_abi_read_raw_imgpack_buf(s32 n64_num, s32 *out_fsize)
{
    s32 cands[2];
    s32 ci;

    if (out_fsize != NULL) {
        *out_fsize = 0;
    }
    if (n64_num < 0) {
        return NULL;
    }
    cands[0] = n64_num | (s32)0x80000000U;
    cands[1] = n64_num;
    for (ci = 0; ci < 2; ci++) {
        s32 dnum = N64ModelDataNumQuiet(cands[ci]);
        s32 fsize;
        u8 *raw;

        if (dnum < 0) {
            continue;
        }
        HuDataDirRead(dnum);
        fsize = HuDataGetSize(dnum);
        if (fsize < 32) {
            continue;
        }
        raw = (u8 *)HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL);
        if (raw == NULL) {
            continue;
        }
        if (n64_abi_is_raw_imgpack(raw, fsize)) {
            if (out_fsize != NULL) {
                *out_fsize = fsize;
            }
            return raw;
        }
        HuDataClose(raw);
    }
    return NULL;
}

void N64Abi_EsprReadFile(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 n64_num;
    s32 data_num;
    s32 fsize;
    u8 *tmp;
    u32 file_vaddr;
    u8 *file_host;
    u32 *hdr;
    u32 pic_off;
    u32 pal_off;
    u16 frame_cnt;
    u16 i;
    u32 anm_vaddr;
    N64AbiEsprAnm *anm;

    st = &n64AbiState;
    n64_num = (s32)ctx->r[4];
    if (st->espr_anm_cnt >= N64_ABI_ESPR_ANM_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    tmp = n64_abi_read_raw_imgpack_buf(n64_num, &fsize);
    if (tmp == NULL) {
        data_num = N64ModelDataNum(n64_num);
        if (data_num < 0) {
            ctx->r[2] = 0xFFFFFFFFU;
            return;
        }
        HuDataDirRead(data_num);
        fsize = HuDataGetSize(data_num);
        if (fsize <= 32) {
            ctx->r[2] = 0xFFFFFFFFU;
            return;
        }
        tmp = (u8 *)HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
        if (tmp == NULL) {
            ctx->r[2] = 0xFFFFFFFFU;
            return;
        }
    }

    /* Copy raw ImgPack into N64 virtual heap (+512B zero tail for 256-entry TLUT hash safety) */
    file_vaddr = N64HeapAlloc(st->mem, (u32)fsize + 512U, 0x45535052U);
    if (file_vaddr == 0U) {
        HuDataClose(tmp);
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    file_host = n64_ptr(ctx, file_vaddr);
    memcpy(file_host, tmp, (u32)fsize);
    memset(file_host + (u32)fsize, 0, 512U);
    HuDataClose(tmp);
    DCFlushRange(file_host, fsize + 512);

    (void)hdr;
    pic_off = n64_host_be32(file_host + 0);
    pal_off = n64_host_be32(file_host + 12);
    frame_cnt = n64_host_be16(file_host + 16);

    /* Relocate N64SprPic.unk00 only if file is a valid raw ImgPack */
    {
        u32 pix0_vaddr = 0U;
        if (pic_off >= 27U && (pic_off + (u32)frame_cnt * 12U) <= (u32)fsize) {
            for (i = 0; i < frame_cnt; i++) {
                u32 pic_vaddr = file_vaddr + pic_off + (u32)i * 12U;
                u32 pix_off = n64_rd32(ctx, pic_vaddr);
                n64_wr32(ctx, pic_vaddr, file_vaddr + pix_off);
                if (i == 0U) {
                    pix0_vaddr = file_vaddr + pix_off;
                }
            }
        } else {
            pic_off = 0U;
            pal_off = 0U;
            frame_cnt = 0U;
        }

        /* Build N64SprAnm struct in virtual heap */
        {
            s32 idx;
            u16 sw = n64_host_be16(file_host + 20);
            u16 sh = n64_host_be16(file_host + 22);
            u16 bpp = n64_host_be16(file_host + 24);
            s32 atb_dnum;

            idx = st->spr_anm_cnt;
            if (idx >= N64_ABI_ESPR_ANM_MAX) {
                ctx->r[2] = 0xFFFFFFFFU;
                return;
            }
            anm_vaddr = N64HeapAlloc(st->mem, 0x20U, 0x45535052U);
            n64_wr32(ctx, anm_vaddr + 0x00U, (pic_off != 0U) ? (file_vaddr + pic_off) : 0U);
            {
                u32 h1 = n64_host_be32(file_host + 4);
                u32 h2 = n64_host_be32(file_host + 8);
                n64_wr32(ctx, anm_vaddr + 0x04U, (h1 != 0U && h1 < (u32)fsize) ? (file_vaddr + h1) : 0U);
                n64_wr32(ctx, anm_vaddr + 0x08U, (h2 != 0U && h2 < (u32)fsize) ? (file_vaddr + h2) : 0U);
            }
            n64_wr32(ctx, anm_vaddr + 0x0CU, (pal_off != 0U && pal_off < (u32)fsize) ? (file_vaddr + pal_off) : 0U);
            n64_wr16(ctx, anm_vaddr + 0x10U, frame_cnt);
            n64_wr16(ctx, anm_vaddr + 0x14U, (sw > 0U) ? sw : 64U);
            n64_wr16(ctx, anm_vaddr + 0x16U, (sh > 0U) ? sh : 64U);
            n64_wr16(ctx, anm_vaddr + 0x18U, bpp);
            {
                u16 pal_cnt = (pal_off >= 27U && (u32)fsize > pal_off)
                    ? (u16)(((u32)fsize - pal_off) / 2U)
                    : (u16)file_host[26];
                n64_wr16(ctx, anm_vaddr + 0x1AU, pal_cnt);
            }

            anm = &st->espr_anms[idx];
            anm->used = 1;
            anm->file_vaddr = file_vaddr;
            anm->anm_vaddr = anm_vaddr;
            anm->pic_vaddr = (pic_off != 0U) ? (file_vaddr + pic_off) : 0U;
            anm->pal_vaddr = (pal_off != 0U && pal_off < (u32)fsize) ? (file_vaddr + pal_off) : 0U;
            anm->frame_cnt = frame_cnt;
            anm->bpp = bpp;
            n64_abi_spr_anm_ram_sync(st, idx, anm_vaddr);

            atb_dnum = -1;
            st->spr_anms[idx] = NULL;
            {
                s32 ov_n64_chr = -1;
                if (st->game == N64_GAME_MP1 && st->ovl_id == 29 &&
                    n64_num >= 0x00300030 && n64_num <= 0x00300035) {
                    ov_n64_chr = n64_num - 0x00300030;
                } else if (st->game == N64_GAME_MP1 && st->ovl_id == 44 &&
                    n64_num >= 0x0043000F && n64_num <= 0x00430014) {
                    ov_n64_chr = n64_num - 0x0043000F;
                } else if (st->game == N64_GAME_MP2 && st->ovl_id == 24 &&
                    n64_num >= 0x002A000B && n64_num <= 0x002A0010) {
                    ov_n64_chr = n64_num - 0x002A000B;
                } else if (st->game == N64_GAME_MP3 &&
                    n64_num >= 0x00210008 && n64_num <= 0x0021000F) {
                    ov_n64_chr = n64_num - 0x00210008;
                }
                if (ov_n64_chr >= 0 && ov_n64_chr < 8) {
                    s32 p = n64AbiChrToPlayer[ov_n64_chr];
                    s32 mp4_chr = (p >= 0 && p < 4) ? GWPlayerCfg[p].character
                        : n64_abi_mp4_chr_from_n64(ov_n64_chr);
                    ANIMDATA *ea = HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x3B + mp4_chr));
                    if (ea != NULL) {
                        HuSprAnimLock(ea);
                        st->spr_anms[idx] = ea;
                    }
                }
                if (st->spr_anms[idx] == NULL) {
                    void *atb_raw = n64_abi_read_atb_buf(n64_num, &atb_dnum);
                    n64AbiEsprAtbNum[idx] = atb_dnum;
                    if (atb_raw != NULL) {
                        ANIMDATA *ea = HuSprAnimRead(atb_raw);
                        if (ea != NULL) {
                            HuSprAnimLock(ea);
                            st->spr_anms[idx] = ea;
                        }
                    }
                } else {
                    n64AbiEsprAtbNum[idx] = -1;
                }
            }
            memset(&n64AbiSprAnmMeta[idx], 0, sizeof(N64AbiSprAnmMeta));
            n64AbiSprAnmMeta[idx].n64_num = n64_num;
            n64AbiSprAnmMeta[idx].n64_vaddr = anm_vaddr;
            n64AbiSprAnmMeta[idx].pix0_vaddr = pix0_vaddr;
            n64AbiSprAnmMeta[idx].w = (sw > 0U) ? sw : 64U;
            n64AbiSprAnmMeta[idx].h = (sh > 0U) ? sh : 64U;
            n64AbiSprAnmMeta[idx].bpp = bpp;
            n64AbiSprAnmMeta[idx].frames = frame_cnt;

            st->spr_anm_cnt = idx + 1;
            st->espr_anm_cnt = st->spr_anm_cnt;
            ctx->r[2] = (u32)(s32)idx;
        }
    }
}

/* Map N64 u16 sprite priority (0x0000..0xFFFF, larger draws behind smaller)
 * monotonically into non-negative MP4 s16 priority (0..32767) so bit 0x8000
 * never wraps negative in HuSprOrderEntry. */
static s16 n64_abi_spr_prio(u16 raw_prio)
{
    return (s16)(raw_prio >> 1);
}

void N64Abi_InitEspriteSlot(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 anm_id = (s16)(ctx->r[4] & 0xFFFFU);
    s16 prio = (s16)(ctx->r[5] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[6] & 0xFFFFU);
    s16 slot;
    s16 spr_grp;
    u32 hu_spr_vaddr;
    u32 slot_vaddr;

    if (anm_id < 0 || anm_id >= st->espr_anm_cnt || st->espr_cnt >= N64_ABI_ESPR_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    slot = (s16)(st->espr_cnt++);
    hu_spr_vaddr = N64HeapAlloc(st->mem, 0x98U, 0x45535052U);
    {
        u32 data_off = (st->game == N64_GAME_MP1) ? 0x4CU : 0x84U;
        u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
        n64_wr32(ctx, hu_spr_vaddr + data_off, st->espr_anms[anm_id].anm_vaddr);
        n64_wr16(ctx, hu_spr_vaddr + pat_off, 0U);
        if (st->game != N64_GAME_MP1) {
            n64_wr_f32(ctx, hu_spr_vaddr + 0x8CU, 1.0f);
            n64_wr16(ctx, hu_spr_vaddr + 0x90U, 0U);
        }
    }

    slot_vaddr = st->espr_slots_vaddr + (u32)slot * 0x24U;
    n64_wr16(ctx, slot_vaddr + 0x04U, (u16)(N64_ABI_SPR_GRP_MAX + slot));

    spr_grp = -1;
    if (st->spr_anms[anm_id] != NULL) {
        s16 grp = HuSprGrpCreate(1);
        if (grp >= 0) {
            s16 spr = HuSprCreate(st->spr_anms[anm_id], n64_abi_spr_prio((u16)prio), 0);
            if (spr >= 0) {
                f32 esx = 1.8f;
                f32 esy = 2.0f;
                if (st->spr_anms[anm_id]->bmp != NULL && st->spr_anms[anm_id]->bmpNum > 0 &&
                    n64AbiSprAnmMeta[anm_id].w > 0U && n64AbiSprAnmMeta[anm_id].h > 0U) {
                    s16 bw = st->spr_anms[anm_id]->bmp[0].sizeX;
                    s16 bh = st->spr_anms[anm_id]->bmp[0].sizeY;
                    if (bw > (s16)n64AbiSprAnmMeta[anm_id].w && bh > 0) {
                        esx = 1.8f * ((f32)n64AbiSprAnmMeta[anm_id].w / (f32)bw);
                        esy = 2.0f * ((f32)n64AbiSprAnmMeta[anm_id].h / (f32)bh);
                    }
                }
                HuSprGrpMemberSet(grp, 0, spr);
                HuSprScaleSet(grp, 0, esx, esy);
                HuSprSpeedSet(grp, 0, 0.0f);
                if (attr & 0x4000U) {
                    HuSprGrpDrawNoSet(grp, 0x7F);
                }
                if (attr & 0x8000U) {
                    HuSprAttrSet(grp, 0, HUSPR_ATTR_DISPOFF);
                }
                spr_grp = grp;
            } else {
                HuSprGrpKill(grp);
            }
        }
    } else if (n64AbiEsprAtbNum[anm_id] >= 0) {
        spr_grp = N64SprCreate(n64AbiEsprAtbNum[anm_id], n64_abi_spr_prio((u16)prio),
            (attr & 0x4000U) ? 1 : 0);
        if (spr_grp >= 0 && (attr & 0x8000U)) {
            N64SprDispSet(spr_grp, 0);
        }
    }

    st->esprs[slot].used = 1;
    st->esprs[slot].anm_id = anm_id;
    st->esprs[slot].prio = prio;
    st->esprs[slot].attr = attr;
    st->esprs[slot].mp4_spr_grp = spr_grp;
    st->esprs[slot].hu_spr_vaddr = hu_spr_vaddr;
    ctx->r[2] = (u32)(s32)slot;
}

void N64Abi_EsprDispOn(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        N64SprDispSet(st->esprs[slot].mp4_spr_grp, 1);
    }
}

void N64Abi_EsprDispOff(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        N64SprDispSet(st->esprs[slot].mp4_spr_grp, 0);
    }
}

void N64Abi_EsprPosSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    s16 x = (s16)(ctx->r[5] & 0xFFFFU);
    s16 y = (s16)(ctx->r[6] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        N64SprPosSet(st->esprs[slot].mp4_spr_grp, (f32)x, (f32)y);
    }
}

void N64Abi_EsprScaleSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    f32 sx = n64_bits_to_f32(ctx->r[5]);
    f32 sy = n64_bits_to_f32(ctx->r[6]);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        HuSprScaleSet(st->esprs[slot].mp4_spr_grp, 0, sx * 1.8f, sy * 2.0f);
    }
}

void N64Abi_EsprAlphaSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    u16 alpha = (u16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt) {
        u32 slot_vaddr = st->espr_slots_vaddr + (u32)slot * 0x24U;
        if (st->espr_slots_vaddr != 0U) {
            n64_wr16(ctx, slot_vaddr + 0x1CU, alpha);
            n64_wr16(ctx, slot_vaddr + 0x1EU, alpha);
        }
        if (st->esprs[slot].mp4_spr_grp >= 0) {
            HuSprTPLvlSet(st->esprs[slot].mp4_spr_grp, 0, (f32)(alpha & 0xFFU) / 255.0f);
        }
    }
}

void N64Abi_EsprZRotSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    f32 zrot = n64_bits_to_f32(ctx->r[5]);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        HuSprZRotSet(st->esprs[slot].mp4_spr_grp, 0, zrot);
    }
}

void N64Abi_EsprAttrSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt) {
        st->esprs[slot].attr |= attr;
        if (st->esprs[slot].mp4_spr_grp >= 0) {
            if (attr & 0x4000U) {
                HuSprDrawNoSet(st->esprs[slot].mp4_spr_grp, 0, 0x7F);
            }
            if (attr & 0x8000U) {
                N64SprDispSet(st->esprs[slot].mp4_spr_grp, 0);
            }
        }
    }
}

void N64Abi_EsprAttrReset(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt) {
        st->esprs[slot].attr &= (u16)(~attr);
        if (st->esprs[slot].mp4_spr_grp >= 0) {
            if (attr & 0x4000U) {
                HuSprDrawNoSet(st->esprs[slot].mp4_spr_grp, 0, 0);
            }
            if (attr & 0x8000U) {
                N64SprDispSet(st->esprs[slot].mp4_spr_grp, 1);
            }
        }
    }
}

void N64Abi_EsprPrioSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    s16 prio = (s16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt) {
        st->esprs[slot].prio = prio;
        if (st->esprs[slot].mp4_spr_grp >= 0) {
            HuSprPriSet(st->esprs[slot].mp4_spr_grp, 0, n64_abi_spr_prio((u16)prio));
        }
    }
}

void N64Abi_EsprSpeedSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    f32 speed = n64_bits_to_f32(ctx->r[5]);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        HuSprSpeedSet(st->esprs[slot].mp4_spr_grp, 0, speed);
    }
}

void N64Abi_EsprBankSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    s16 bank = (s16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        N64SprBankSet(st->esprs[slot].mp4_spr_grp, bank);
    }
}

/* MP3 0x8000BDDC: EsprReset(s16 slot) -> resets bank/frame to 0 */
void N64Abi_EsprReset(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        N64SprBankSet(st->esprs[slot].mp4_spr_grp, 0);
    }
}

static u32 n64_abi_ensure_spr_anm_n64(N64AbiState *st, s16 anim_idx)
{
    N64CpuCtx *cpu;
    N64AbiSprAnmMeta *meta;
    s32 fsize;
    u8 *tmp;
    u32 file_vaddr;
    u8 *file_host;
    u32 *hdr;
    u32 pic_off;
    u32 bank_off;
    u32 pix_off0;
    u32 pal_off;
    u16 frame_cnt;
    u16 w, h, bpp, pal_cnt;
    u16 i;
    u32 anm_vaddr;

    if (st == NULL || st->cpu == NULL || anim_idx < 0 || anim_idx >= st->spr_anm_cnt) {
        return 0U;
    }
    cpu = st->cpu;
    meta = &n64AbiSprAnmMeta[anim_idx];
    if (meta->n64_vaddr != 0U) {
        return meta->n64_vaddr;
    }

    file_vaddr = 0U;
    pic_off = 0U;
    bank_off = 0U;
    pix_off0 = 0U;
    pal_off = 0U;
    frame_cnt = 1U;
    w = 0U;
    h = 0U;
    bpp = 0U;
    pal_cnt = 0U;

    tmp = n64_abi_read_raw_imgpack_buf(meta->n64_num, &fsize);
    if (tmp != NULL) {
        file_vaddr = N64HeapAlloc(st->mem, (u32)fsize + 512U, 0x53505252U);
        if (file_vaddr != 0U) {
            file_host = n64_ptr(cpu, file_vaddr);
            memcpy(file_host, tmp, (u32)fsize);
            memset(file_host + (u32)fsize, 0, 512U);
            hdr = (u32 *)(void *)file_host;
            pic_off = hdr[0];
            bank_off = hdr[1];
            pix_off0 = hdr[2];
            pal_off = hdr[3];
            frame_cnt = n64_host_be16(file_host + 16);
            w = n64_host_be16(file_host + 20);
            h = n64_host_be16(file_host + 22);
            bpp = n64_host_be16(file_host + 24);
            if (pal_off >= 27U && (u32)fsize > pal_off) {
                pal_cnt = (u16)(((u32)fsize - pal_off) / 2U);
            } else {
                pal_cnt = (u16)file_host[26];
            }
            if (pic_off >= 27U && (pic_off + (u32)frame_cnt * 12U) <= (u32)fsize) {
                for (i = 0; i < frame_cnt; i++) {
                    u32 pic_vaddr = file_vaddr + pic_off + (u32)i * 12U;
                    u32 pix_off = n64_rd32(cpu, pic_vaddr);
                    n64_wr32(cpu, pic_vaddr, file_vaddr + pix_off);
                    if (i == 0U) {
                        meta->pix0_vaddr = file_vaddr + pix_off;
                    }
                }
            } else {
                pic_off = 0U;
                pal_off = 0U;
                frame_cnt = 1U;
            }
        }
        HuDataClose(tmp);
    }

    if (pic_off == 0U && st->spr_anms[anim_idx] != NULL) {
        if (st->spr_anms[anim_idx]->bankNum > 0) {
            frame_cnt = (u16)st->spr_anms[anim_idx]->bankNum;
        } else if (st->spr_anms[anim_idx]->bmpNum > 0) {
            frame_cnt = (u16)st->spr_anms[anim_idx]->bmpNum;
        }
    }

    anm_vaddr = N64HeapAlloc(st->mem, 0x20U, 0x53505241U);
    if (anm_vaddr != 0U) {
        u32 pic_ptr = (file_vaddr != 0U && pic_off != 0U) ? (file_vaddr + pic_off) : 0U;
        u32 bank_ptr = (file_vaddr != 0U && bank_off != 0U && bank_off < (u32)fsize) ? (file_vaddr + bank_off) : 0U;
        u32 pix_ptr = (file_vaddr != 0U && pix_off0 != 0U && pix_off0 < (u32)fsize) ? (file_vaddr + pix_off0) : 0U;
        u32 pal_ptr = (file_vaddr != 0U && pal_off != 0U) ? (file_vaddr + pal_off) : 0U;
        u16 sw = w;
        u16 sh = h;
        if ((sw == 0U || sh == 0U) && st->spr_anms[anim_idx] != NULL &&
            st->spr_anms[anim_idx]->bmpNum > 0 && st->spr_anms[anim_idx]->bmp != NULL) {
            if (sw == 0U && st->spr_anms[anim_idx]->bmp[0].sizeX > 0) {
                sw = (u16)st->spr_anms[anim_idx]->bmp[0].sizeX;
            }
            if (sh == 0U && st->spr_anms[anim_idx]->bmp[0].sizeY > 0) {
                sh = (u16)st->spr_anms[anim_idx]->bmp[0].sizeY;
            }
        }
        n64_wr32(cpu, anm_vaddr + 0x00U, pic_ptr);
        n64_wr32(cpu, anm_vaddr + 0x04U, bank_ptr);
        n64_wr32(cpu, anm_vaddr + 0x08U, pix_ptr);
        n64_wr32(cpu, anm_vaddr + 0x0CU, pal_ptr);
        n64_wr16(cpu, anm_vaddr + 0x10U, frame_cnt);
        n64_wr16(cpu, anm_vaddr + 0x14U, (sw > 0U) ? sw : 64U);
        n64_wr16(cpu, anm_vaddr + 0x16U, (sh > 0U) ? sh : 64U);
        n64_wr16(cpu, anm_vaddr + 0x18U, bpp);
        n64_wr16(cpu, anm_vaddr + 0x1AU, pal_cnt);
    }
    meta->n64_vaddr = anm_vaddr;
    meta->w = w;
    meta->h = h;
    meta->bpp = (u16)(bpp & 0xFFU);
    meta->frames = frame_cnt;
    n64_abi_spr_anm_ram_sync(st, (s32)anim_idx, anm_vaddr);
    return anm_vaddr;
}

void N64Abi_HuSprGrpCreate(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 count = (s16)(ctx->r[4] & 0xFFFFU);
    s16 layer = (s16)(ctx->r[5] & 0xFFFFU);
    s32 i;
    s32 j;

    if (count <= 0) {
        count = 1;
    }
    if (count > N64_ABI_SPR_MEM_MAX) {
        count = N64_ABI_SPR_MEM_MAX;
    }
    for (i = 0; i < N64_ABI_SPR_GRP_MAX; i++) {
        if (!st->spr_grps[i].used) {
            st->spr_grps[i].used = 1;
            /* Default to foreground HUD layer (0); background sprites opt into
             * layer 0x7F explicitly via HuSprAttrSet(..., 0x4000U). */
            (void)layer;
            st->spr_grps[i].draw_no = 0U;
            st->spr_grps[i].mp4_grp = HuSprGrpCreate(count);
            st->spr_grps[i].count = count;
            for (j = 0; j < N64_ABI_SPR_MEM_MAX; j++) {
                st->spr_grps[i].member_spr[j] = -1;
                st->spr_grps[i].member_anm[j] = -1;
                st->spr_grps[i].member_parent[j] = -1;
                st->spr_grps[i].member_x[j] = 0.0f;
                st->spr_grps[i].member_y[j] = 0.0f;
                st->spr_grps[i].member_sx[j] = 1.0f;
                st->spr_grps[i].member_sy[j] = 1.0f;
                st->spr_grps[i].member_anim_mode[j] = 0U;
                st->spr_grps[i].member_anim_stat[j] = 0U;
                st->spr_grps[i].member_anim_tick[j] = 0U;
                st->spr_grps[i].spr_vaddr[j] = 0U;
            }
            ctx->r[2] = (u32)(s32)i;
            return;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

void N64Abi_HuSprGrpKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s32 j;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        if (st->spr_grps[grp].mp4_grp >= 0) {
            HuSprGrpKill(st->spr_grps[grp].mp4_grp);
        }
        st->spr_grps[grp].used = 0;
        st->spr_grps[grp].mp4_grp = -1;
        for (j = 0; j < N64_ABI_SPR_MEM_MAX; j++) {
            st->spr_grps[grp].member_spr[j] = -1;
            st->spr_grps[grp].member_anm[j] = -1;
            st->spr_grps[grp].member_parent[j] = -1;
            st->spr_grps[grp].member_x[j] = 0.0f;
            st->spr_grps[grp].member_y[j] = 0.0f;
            st->spr_grps[grp].member_sx[j] = 1.0f;
            st->spr_grps[grp].member_sy[j] = 1.0f;
            st->spr_grps[grp].member_anim_mode[j] = 0U;
            st->spr_grps[grp].member_anim_stat[j] = 0U;
            st->spr_grps[grp].member_anim_tick[j] = 0U;
            st->spr_grps[grp].spr_vaddr[j] = 0U;
        }
    }
}

void N64Abi_HuSprAnimRead(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 data_vaddr = ctx->r[4];
    u8 *host;
    void *atb_buf;
    ANIMDATA *anim;
    s32 n64_num = -1;
    s32 fsize = 0;
    s32 i;
    s32 idx;

    if (st->spr_anm_cnt >= N64_ABI_SPR_GRP_MAX || data_vaddr == 0U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    host = N64RecompTryPtr(st->mem, data_vaddr);
    if (host == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
        if (n64AbiDataRecs[i].vaddr == data_vaddr) {
            n64_num = n64AbiDataRecs[i].n64_num;
            fsize = n64AbiDataRecs[i].fsize;
            break;
        }
    }

    /* Copy ATB out of N64 heap into HEAP_MODEL so caller's HuDataFree(data_vaddr)
     * never corrupts live ANIMDATA textures (fixes systemic use-after-free). */
    atb_buf = NULL;
    if (n64_abi_is_raw_imgpack(host, fsize > 0 ? fsize : 64) && n64_num >= 0) {
        atb_buf = n64_abi_read_atb_buf(n64_num, NULL);
    } else if (fsize > 0 && n64_abi_is_valid_atb((const u8 *)host, fsize)) {
        atb_buf = HuMemDirectMallocNum(HEAP_MODEL, fsize, HU_MEMNUM_OVL);
        if (atb_buf != NULL) {
            memcpy(atb_buf, host, (u32)fsize);
            DCFlushRange(atb_buf, fsize);
        }
    } else if (n64_num >= 0) {
        atb_buf = n64_abi_read_atb_buf(n64_num, NULL);
    }
    if (atb_buf == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }

    anim = HuSprAnimRead(atb_buf);
    if (anim == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    HuSprAnimLock(anim);
    idx = st->spr_anm_cnt++;
    st->espr_anm_cnt = st->spr_anm_cnt;
    st->spr_anms[idx] = anim;
    memset(&n64AbiSprAnmMeta[idx], 0, sizeof(N64AbiSprAnmMeta));
    n64AbiSprAnmMeta[idx].n64_num = n64_num;
    {
        u32 anm_v = n64_abi_ensure_spr_anm_n64(st, (s16)idx);
        st->espr_anms[idx].used = 1;
        st->espr_anms[idx].anm_vaddr = anm_v;
        st->espr_anms[idx].frame_cnt = n64AbiSprAnmMeta[idx].frames;
        st->espr_anms[idx].bpp = n64AbiSprAnmMeta[idx].bpp;
    }
    ctx->r[2] = (u32)(s32)idx;
}

static void n64_abi_spr_apply_pos(N64AbiSprGrp *g, s16 member);

void N64Abi_HuSprMemberSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s16 anim_idx = (s16)(ctx->r[6] & 0xFFFFU);
    s16 bank = (s16)(ctx->r[7] & 0xFFFFU);

    if (bank < 0) {
        bank = 0;
    }
    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        anim_idx >= 0 && anim_idx < st->spr_anm_cnt) {
        s16 spr;
        u32 hu_spr_vaddr;
        u32 anm_vaddr;

        /* Fast in-place bank update when rebinding the same animation to an existing member:
         * preserves position, parent, priority, drawNo, scale, and color (e.g. score digits). */
        if (st->spr_grps[grp].member_spr[member] >= 0 &&
            st->spr_grps[grp].member_anm[member] == anim_idx) {
            HuSprBankSet(st->spr_grps[grp].mp4_grp, member, bank);
            st->spr_grps[grp].member_anim_stat[member] = 0U;
            st->spr_grps[grp].member_anim_tick[member] = 0U;
            if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
                u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
                n64_wr8(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x88U, 0U);
                n64_wr16(ctx, st->spr_grps[grp].spr_vaddr[member] + pat_off, (u16)bank);
            }
            return;
        }
        /* Release previous sprite in this slot so repeated member reuse never leaks HUSPR_MAX */
        if (st->spr_grps[grp].member_spr[member] >= 0) {
            HuSprGrpMemberKill(st->spr_grps[grp].mp4_grp, member);
            st->spr_grps[grp].member_spr[member] = -1;
        }
        spr = (st->spr_anms[anim_idx] != NULL) ? HuSprCreate(st->spr_anms[anim_idx], 100, bank) : -1;
        if (spr >= 0) {
            HuSprGrpMemberSet(st->spr_grps[grp].mp4_grp, member, spr);
            HuSprDrawNoSet(st->spr_grps[grp].mp4_grp, member, (s32)st->spr_grps[grp].draw_no);
            HuSprScaleSet(st->spr_grps[grp].mp4_grp, member, 1.8f, 2.0f);
            HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, 0.0f);
            st->spr_grps[grp].member_spr[member] = spr;
            st->spr_grps[grp].member_anm[member] = anim_idx;
            st->spr_grps[grp].member_sx[member] = 1.0f;
            st->spr_grps[grp].member_sy[member] = 1.0f;
            st->spr_grps[grp].member_anim_stat[member] = 0U;
            st->spr_grps[grp].member_anim_tick[member] = 0U;
            n64_abi_spr_apply_pos(&st->spr_grps[grp], member);
        }
        hu_spr_vaddr = st->spr_grps[grp].spr_vaddr[member];
        if (hu_spr_vaddr == 0U && st->mem != NULL) {
            hu_spr_vaddr = N64HeapAlloc(st->mem, 0x98U, 0x48535052U);
            st->spr_grps[grp].spr_vaddr[member] = hu_spr_vaddr;
        }
        if (hu_spr_vaddr != 0U) {
            u32 parent_off = (st->game == N64_GAME_MP1) ? 0x2AU : 0x2EU;
            u32 data_off = (st->game == N64_GAME_MP1) ? 0x4CU : 0x84U;
            u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
            anm_vaddr = n64_abi_ensure_spr_anm_n64(st, anim_idx);
            n64_wr16(ctx, hu_spr_vaddr + parent_off, 0xFFFFU);
            n64_wr32(ctx, hu_spr_vaddr + data_off, anm_vaddr);
            n64_wr8(ctx, hu_spr_vaddr + 0x88U, 0U);
            n64_wr16(ctx, hu_spr_vaddr + pat_off, (u16)bank);
            if (st->game != N64_GAME_MP1) {
                n64_wr_f32(ctx, hu_spr_vaddr + 0x8CU, 1.0f);
                n64_wr16(ctx, hu_spr_vaddr + 0x90U, 0U);
            }
        }
    }
}

static void n64_abi_spr_apply_pos(N64AbiSprGrp *g, s16 member)
{
    f32 wx = g->member_x[member];
    f32 wy = g->member_y[member];
    s16 cur = g->member_parent[member];
    s32 depth = 0;

    while (cur >= 0 && cur < N64_ABI_SPR_MEM_MAX && depth < 8) {
        wx += g->member_x[cur];
        wy += g->member_y[cur];
        cur = g->member_parent[cur];
        depth++;
    }
    HuSprPosSet(g->mp4_grp, member, N64_SCR_X(wx), N64_SCR_Y(wy));
}

static void n64_abi_spr_sync_children(N64AbiSprGrp *g)
{
    s16 m;

    for (m = 0; m < g->count && m < N64_ABI_SPR_MEM_MAX; m++) {
        if (g->member_spr[m] >= 0 && g->member_parent[m] >= 0) {
            n64_abi_spr_apply_pos(g, m);
        }
    }
}

void N64Abi_HuSprPosSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    f32 x = (f32)(s16)(ctx->r[6] & 0xFFFFU);
    f32 y = (f32)(s16)(ctx->r[7] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        N64AbiSprGrp *g = &st->spr_grps[grp];
        g->member_x[member] = x;
        g->member_y[member] = y;
        n64_abi_spr_apply_pos(g, member);
        n64_abi_spr_sync_children(g);
    }
}

void N64Abi_HuSprZRotSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    f32 rot = n64_bits_to_f32(ctx->r[6]);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        if (st->game == N64_GAME_MP1) {
            if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
                n64_wr32(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x44U, ctx->r[6]);
            }
            HuSprZRotSet(st->spr_grps[grp].mp4_grp, member, -rot);
        } else {
            HuSprZRotSet(st->spr_grps[grp].mp4_grp, member, rot);
        }
    }
}

void N64Abi_HuSprScaleSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    f32 sx = n64_bits_to_f32(ctx->r[6]);
    f32 sy = n64_bits_to_f32(ctx->r[7]);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        st->spr_grps[grp].member_sx[member] = sx;
        st->spr_grps[grp].member_sy[member] = sy;
        HuSprScaleSet(st->spr_grps[grp].mp4_grp, member, sx * 1.8f, sy * 2.0f);
    }
}

void N64Abi_HuSprBankSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s16 bank = (s16)(ctx->r[6] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprBankSet(st->spr_grps[grp].mp4_grp, member, bank);
        if (member >= 0 && member < N64_ABI_SPR_MEM_MAX && st->spr_grps[grp].spr_vaddr[member] != 0U) {
            u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
            n64_wr16(ctx, st->spr_grps[grp].spr_vaddr[member] + pat_off, (u16)bank);
        }
    }
}

void N64Abi_HuSprPriSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u16 prio = (u16)(ctx->r[6] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprPriSet(st->spr_grps[grp].mp4_grp, member, n64_abi_spr_prio(prio));
    }
}

void N64Abi_HuSprAttrSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[6] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        if (attr & 0x4000U) {
            HuSprGrpDrawNoSet(st->spr_grps[grp].mp4_grp, 0x7F);
            HuSprDrawNoSet(st->spr_grps[grp].mp4_grp, member, 0x7F);
        }
        if (attr & 0x0008U) {
            HuSprAttrSet(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_NOANIM);
            HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, 0.0f);
        }
        if (attr & 0x8000U) {
            HuSprAttrSet(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_DISPOFF);
        }
    } else if (grp >= 0 && grp < st->espr_cnt && st->esprs[grp].used &&
               st->esprs[grp].mp4_spr_grp >= 0) {
        st->esprs[grp].attr |= attr;
        if (attr & 0x4000U) {
            HuSprDrawNoSet(st->esprs[grp].mp4_spr_grp, 0, 0x7F);
        }
        if (attr & 0x8000U) {
            N64SprDispSet(st->esprs[grp].mp4_spr_grp, 0);
        }
    }
}

void N64Abi_HuSprAttrReset(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[6] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        if (attr & 0x4000U) {
            HuSprDrawNoSet(st->spr_grps[grp].mp4_grp, member, 0);
        }
        if (attr & 0x0008U) {
            HuSprAttrReset(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_NOANIM);
            HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, 1.0f);
        }
        if (attr & 0x8000U) {
            HuSprAttrReset(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_DISPOFF);
        }
    } else if (grp >= 0 && grp < st->espr_cnt && st->esprs[grp].used &&
               st->esprs[grp].mp4_spr_grp >= 0) {
        st->esprs[grp].attr &= (u16)(~attr);
        if (attr & 0x4000U) {
            HuSprDrawNoSet(st->esprs[grp].mp4_spr_grp, 0, 0);
        }
        if (attr & 0x8000U) {
            N64SprDispSet(st->esprs[grp].mp4_spr_grp, 1);
        }
    }
}

void N64Abi_HuSprTPLvlSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s16 alpha = (s16)(ctx->r[6] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprTPLvlSet(st->spr_grps[grp].mp4_grp, member, (f32)alpha / 255.0f);
    }
}

void N64Abi_HuSprGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    if (grp >= N64_ABI_SPR_GRP_MAX && grp < N64_ABI_SPR_GRP_MAX + st->espr_cnt) {
        s32 es = grp - N64_ABI_SPR_GRP_MAX;
        if (st->esprs[es].used) {
            s16 anm_idx = st->esprs[es].anm_id;
            if (anm_idx >= 0 && anm_idx < st->spr_anm_cnt) {
                n64AbiSprAnmMeta[anm_idx].watch = 1U;
            }
            ctx->r[2] = st->esprs[es].hu_spr_vaddr;
            return;
        }
    }
    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
            s16 anm_idx = st->spr_grps[grp].member_anm[member];
            if (anm_idx >= 0 && anm_idx < st->spr_anm_cnt) {
                n64AbiSprAnmMeta[anm_idx].watch = 1U;
            }
            ctx->r[2] = st->spr_grps[grp].spr_vaddr[member];
            return;
        }
    }
    if (grp >= 0 && grp < st->espr_cnt && st->esprs[grp].used) {
        s16 anm_idx = st->esprs[grp].anm_id;
        if (anm_idx >= 0 && anm_idx < st->spr_anm_cnt) {
            n64AbiSprAnmMeta[anm_idx].watch = 1U;
        }
        ctx->r[2] = st->esprs[grp].hu_spr_vaddr;
        return;
    }
    ctx->r[2] = (st->espr_cnt > 0) ? st->esprs[0].hu_spr_vaddr : 0U;
}

void N64Abi_HuSprColorSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u8 r = (u8)(ctx->r[6] & 0xFFU);
    u8 g = (u8)(ctx->r[7] & 0xFFU);
    u8 b = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprColorSet(st->spr_grps[grp].mp4_grp, member, r, g, b);
    }
}

void N64Abi_HuSprColorAlphaSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u8 r = (u8)(ctx->r[6] & 0xFFU);
    u8 g = (u8)(ctx->r[7] & 0xFFU);
    u8 b = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);
    u32 a = N64AbiArgStack32(ctx, 5) & 0xFFFFU;
    f32 tp;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprColorSet(st->spr_grps[grp].mp4_grp, member, r, g, b);
        tp = (a >= 255U) ? 1.0f : ((f32)a / 255.0f);
        HuSprTPLvlSet(st->spr_grps[grp].mp4_grp, member, tp);
    }
}

void N64Abi_HuSprSpeedSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    f32 speed = n64_bits_to_f32(ctx->r[6]);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, speed);
    }
}

/* MP1 0x80067598 / MP2 0x800824F4 / MP3 0x800554C4:
 * HuSprParentSet(s16 grp, s16 member, s16 parentMember)
 * Stores 16-bit parent member index (-1 = root) at HuSpr+0x2A (MP1) / +0x2E (MP2/MP3). */
void N64Abi_HuSprParentSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s16 parent = (s16)(ctx->r[6] & 0xFFFFU);
    u32 parent_off = (st->game == N64_GAME_MP1) ? 0x2AU : 0x2EU;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        N64AbiSprGrp *g = &st->spr_grps[grp];
        g->member_parent[member] = (parent >= 0 && parent < N64_ABI_SPR_MEM_MAX && parent != member)
            ? parent : -1;
        if (g->spr_vaddr[member] != 0U) {
            n64_wr16(ctx, g->spr_vaddr[member] + parent_off, (u16)parent);
        }
        if (g->member_spr[member] >= 0) {
            n64_abi_spr_apply_pos(g, member);
        }
    }
}

/* MP1 0x80076FF4: HuSprAnimReadFile(s32 dataNum) -> s16 animIdx */
void N64Abi_HuSprAnimReadFile(N64CpuCtx *ctx)
{
    u32 saved_r4 = ctx->r[4];
    u32 ptr_vaddr;
    u32 anim_res;

    N64Abi_DataRead(ctx);
    ptr_vaddr = ctx->r[2];
    if (ptr_vaddr == 0U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    ctx->r[4] = ptr_vaddr;
    N64Abi_HuSprAnimRead(ctx);
    anim_res = ctx->r[2];
    ctx->r[4] = ptr_vaddr;
    N64Abi_DataFree(ctx);
    ctx->r[4] = saved_r4;
    ctx->r[2] = anim_res;
}

/* MP1 0x800673B0: HuSprWorkSet(s16 grp, s16 member, u32 val) */
void N64Abi_HuSprWorkSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        st->spr_grps[grp].spr_vaddr[member] != 0U) {
        n64_wr32(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x44U, ctx->r[6]);
    }
}

void N64Abi_HuSprReset(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s16 val = (s16)(ctx->r[6] & 0xFFFFU);

    if (grp >= N64_ABI_SPR_GRP_MAX && grp < N64_ABI_SPR_GRP_MAX + st->espr_cnt) {
        s32 es = grp - N64_ABI_SPR_GRP_MAX;
        if (st->esprs[es].used && st->esprs[es].mp4_spr_grp >= 0) {
            if (val == 0) {
                HuSprBankSet(st->esprs[es].mp4_spr_grp, 0, 0);
            } else {
                HuSprSpeedSet(st->esprs[es].mp4_spr_grp, 0, 0.0f);
            }
        }
        ctx->r[2] = 0U;
        return;
    }
    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        st->spr_grps[grp].member_anim_mode[member] = (st->game != N64_GAME_MP1 && val != 0) ? 1U : 0U;
        st->spr_grps[grp].member_anim_stat[member] = 0U;
        st->spr_grps[grp].member_anim_tick[member] = 0U;
        if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
            n64_wr8(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x88U, 0U);
        }
        if (val == 0) {
            if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
                u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
                n64_wr16(ctx, st->spr_grps[grp].spr_vaddr[member] + pat_off, 0U);
            }
            if (st->spr_grps[grp].member_spr[member] >= 0) {
                HuSprBankSet(st->spr_grps[grp].mp4_grp, member, 0);
            }
        } else if (st->spr_grps[grp].member_spr[member] >= 0) {
            HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, 0.0f);
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_HuSprAnimStep(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u32 done = 0U;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        u32 sv = st->spr_grps[grp].spr_vaddr[member];
        s16 anm_idx = st->spr_grps[grp].member_anm[member];
        if (sv != 0U) {
            u32 pat_off = (st->game == N64_GAME_MP1) ? 0x52U : 0x8AU;
            s16 f = (s16)(n64_rd16s(ctx, sv + pat_off) + 1);
            s16 max_f = 1;
            if (anm_idx >= 0 && anm_idx < st->spr_anm_cnt && n64AbiSprAnmMeta[anm_idx].frames > 0U) {
                max_f = (s16)n64AbiSprAnmMeta[anm_idx].frames;
            }
            if (f >= max_f) {
                f = (s16)(max_f - 1);
                done = 2U;
            }
            n64_wr16(ctx, sv + pat_off, (u16)f);
            if (st->spr_grps[grp].member_spr[member] >= 0 && anm_idx >= 0 &&
                st->spr_anms[anm_idx] != NULL) {
                if (st->spr_anms[anm_idx]->bankNum > 1) {
                    s16 b = f;
                    if (b >= st->spr_anms[anm_idx]->bankNum) {
                        b = (s16)(st->spr_anms[anm_idx]->bankNum - 1);
                    }
                    HuSprBankSet(st->spr_grps[grp].mp4_grp, member, b);
                }
            }
        }
    }
    ctx->r[2] = done;
}

void N64Abi_HuSprAnimGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 anim_idx = (s16)(ctx->r[4] & 0xFFFFU);
    u32 anm_vaddr;

    if (anim_idx >= 0 && anim_idx < st->spr_anm_cnt) {
        anm_vaddr = n64_abi_ensure_spr_anm_n64(st, anim_idx);
        n64AbiSprAnmMeta[anim_idx].watch = 1U;
        ctx->r[2] = anm_vaddr;
        return;
    }
    if (anim_idx >= 0 && anim_idx < st->espr_anm_cnt && st->espr_anms[anim_idx].used) {
        ctx->r[2] = st->espr_anms[anim_idx].anm_vaddr;
        return;
    }
    N64Abi_HuSprGrpGet(ctx);
}

void N64Abi_HuSprGrpGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;

    if (n64AbiSprGrpScratchVaddr == 0U && st->mem != NULL) {
        n64AbiSprGrpScratchVaddr = N64HeapAlloc(st->mem, 0x80U, 0x53505247U);
    }
    ctx->r[2] = n64AbiSprGrpScratchVaddr;
}

void N64Abi_GfxHookCreate(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 work_size = ctx->r[4];
    u32 fn_vaddr = ctx->r[5];
    u8 flags = (u8)(ctx->r[6] & 0xFFU);
    s32 i;
    s16 hmf_id;

    for (i = 0; i < N64_ABI_GFX_CB_MAX; i++) {
        if (!st->gfx_cbs[i].used) {
            hmf_id = n64_abi_alloc_hmf_slot(st);
            if (hmf_id >= 0) {
                n64_abi_init_hmf_ram(st, hmf_id);
                if (work_size > 0U && work_size <= 0x10000U && st->mem != NULL &&
                    st->hmf_pool_vaddr != 0U) {
                    u32 work_vaddr = N64HeapAlloc(st->mem, work_size, 0x47465857U);
                    u32 hmf_vaddr = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
                    n64_wr32(ctx, hmf_vaddr + st->layout->hmf_ptr_off, work_vaddr);
                }
            }
            st->gfx_cbs[i].used = 1;
            st->gfx_cbs[i].flags = flags;
            st->gfx_cbs[i].hmf_id = hmf_id;
            st->gfx_cbs[i].func_vaddr = fn_vaddr;
            ctx->r[2] = (u32)(s32)hmf_id;
            return;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

/* =========================================================================
 * Cameras, Lighting, HUD, Shared Flow & Wipes
 * ========================================================================= */
void N64Abi_CamCreate(N64CpuCtx *ctx)
{
    u32 mask = ctx->r[4] & 0xFFU;
    s32 n = 1;
    s32 i;

    if (mask > 1U) {
        n = (mask > N64_CAM_MAX) ? N64_CAM_MAX : (s32)mask;
        N64CameraMultiInit(n);
        n64AbiState.cam_multi_used = 1;
    } else {
        N64CameraInit(60.0f, 80.0f, 4000.0f);
        n64AbiCams[0].fov = 60.0f;
    }
    for (i = 0; i < n; i++) {
        n64AbiCams[i].near_z = 80.0f;
        n64AbiCams[i].far_z = 4000.0f;
        n64_abi_sync_cam_tbl(&n64AbiState, i);
    }
}

void N64Abi_CamCreateMulti(N64CpuCtx *ctx)
{
    s32 count = (s32)(ctx->r[4] & 0xFFU);
    s32 i;

    if (count <= 0) {
        count = 1;
    }
    if (count > N64_CAM_MAX) {
        count = N64_CAM_MAX;
    }
    if (count > 1) {
        N64CameraMultiInit(count);
        n64AbiState.cam_multi_used = 1;
    } else {
        N64CameraInit(45.0f, 80.0f, 4000.0f);
    }
    for (i = 0; i < count; i++) {
        n64AbiCams[i].fov = 45.0f;
        Hu3DCameraPerspectiveSet(1 << i, 45.0f, 80.0f, 4000.0f, 4.0f / 3.0f);
        n64_abi_sync_cam_tbl(&n64AbiState, i);
    }
}

void N64Abi_CamPerspectiveSet(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    f32 fov = n64_bits_to_f32(ctx->r[5]);
    f32 near_z = n64_bits_to_f32(ctx->r[6]);
    f32 far_z = n64_bits_to_f32(ctx->r[7]);

    N64CamPerspectiveSet(cam, fov, near_z, far_z);
    if (cam >= 0 && cam < N64_CAM_MAX) {
        n64AbiCams[cam].fov = fov;
        n64AbiCams[cam].near_z = near_z;
        n64AbiCams[cam].far_z = far_z;
        n64_abi_sync_cam_tbl(&n64AbiState, cam);
    }
}

void N64Abi_ScissorSet(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    f32 x0 = n64_bits_to_f32(ctx->r[5]);
    f32 y0 = n64_bits_to_f32(ctx->r[6]);
    f32 x1 = n64_bits_to_f32(ctx->r[7]);
    f32 y1 = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));

    if (cam >= 0 && cam < N64_CAM_MAX && (y1 - y0) > 1.0f) {
        n64AbiCams[cam].aspect = (x1 - x0) / (y1 - y0);
    }
    N64ScissorSet(cam, x0, y0, x1, y1);
}

void N64Abi_ViewportSet(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    f32 sx = n64_bits_to_f32(ctx->r[5]);
    f32 sy = n64_bits_to_f32(ctx->r[6]);
    f32 sz = n64_bits_to_f32(ctx->r[7]);
    f32 tx = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 ty = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 tz = n64_bits_to_f32(N64AbiArgStack32(ctx, 6));

    if (cam >= 0 && cam < N64_CAM_MAX) {
        n64AbiCams[cam].vp_hw = sx * 0.25f;
        n64AbiCams[cam].vp_hh = sy * 0.25f;
        n64AbiCams[cam].vp_cx = tx * 0.25f;
        n64AbiCams[cam].vp_cy = ty * 0.25f;
        if (sy > 1.0f) {
            n64AbiCams[cam].aspect = sx / sy;
        }
        if (n64AbiState.cam_pool_vaddr != 0U && n64AbiState.layout != NULL &&
            n64AbiState.layout->cam_fov_off != 0U) {
            u32 cbase = n64AbiState.cam_pool_vaddr + (u32)cam * n64AbiState.layout->cam_stride;
            f32 rfov = n64_rd_f32(ctx, cbase + n64AbiState.layout->cam_fov_off);
            if (rfov > 1.0f && rfov < 179.0f && rfov != n64AbiCams[cam].fov) {
                f32 nz = (n64AbiCams[cam].near_z > 0.01f) ? n64AbiCams[cam].near_z : 80.0f;
                f32 fz = (n64AbiCams[cam].far_z > 10000.0f) ? n64AbiCams[cam].far_z : 20000.0f;
                n64AbiCams[cam].fov = rfov;
                n64AbiCams[cam].far_z = fz;
                N64CamPerspectiveSet(cam, rfov, nz, fz);
            }
        }
        n64_abi_sync_cam_tbl(&n64AbiState, cam);
    }
    N64ViewportSet(cam, sx, sy, sz, tx, ty, tz);
}

void N64Abi_CamPosSetV(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 eye_v = ctx->r[5];
    u32 tgt_v = ctx->r[6];
    u32 up_v = ctx->r[7];
    N64AbiCamTrack *ct;

    if (cam < 0 || cam >= N64_CAM_MAX || eye_v == 0U || up_v == 0U || tgt_v == 0U) {
        return;
    }
    ct = &n64AbiCams[cam];
    ct->eye.x = n64_rd_f32(ctx, eye_v + 0U);
    ct->eye.y = n64_rd_f32(ctx, eye_v + 4U);
    ct->eye.z = n64_rd_f32(ctx, eye_v + 8U);
    ct->up.x = n64_rd_f32(ctx, up_v + 0U);
    ct->up.y = n64_rd_f32(ctx, up_v + 4U);
    ct->up.z = n64_rd_f32(ctx, up_v + 8U);
    ct->target.x = n64_rd_f32(ctx, tgt_v + 0U);
    ct->target.y = n64_rd_f32(ctx, tgt_v + 4U);
    ct->target.z = n64_rd_f32(ctx, tgt_v + 8U);
    ct->direct = 1;
    N64CamDirectPosSet(cam, &ct->eye, &ct->up, &ct->target);
    if (n64AbiState.cam_pool_vaddr != 0U && n64AbiState.layout != NULL &&
        n64AbiState.layout->cam_fov_off != 0U) {
        u32 cbase = n64AbiState.cam_pool_vaddr + (u32)cam * n64AbiState.layout->cam_stride;
        f32 rfov = n64_rd_f32(ctx, cbase + n64AbiState.layout->cam_fov_off);
        if (rfov > 1.0f && rfov < 179.0f && rfov != n64AbiCams[cam].fov) {
            f32 nz = (n64AbiCams[cam].near_z > 0.01f) ? n64AbiCams[cam].near_z : 80.0f;
            f32 fz = (n64AbiCams[cam].far_z > 10000.0f) ? n64AbiCams[cam].far_z : 20000.0f;
            n64AbiCams[cam].fov = rfov;
            n64AbiCams[cam].far_z = fz;
            N64CamPerspectiveSet(cam, rfov, nz, fz);
        }
    }
    n64_abi_sync_cam_tbl(&n64AbiState, cam);
}

void N64Abi_CamMtxBuild(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    if (cam >= 0 && cam < N64_CAM_MAX) {
        if (n64AbiCams[cam].direct) {
            N64CamDirectPosSet(cam, &n64AbiCams[cam].eye, &n64AbiCams[cam].up, &n64AbiCams[cam].target);
        }
        if (n64AbiState.cam_pool_vaddr != 0U && n64AbiState.layout != NULL &&
            n64AbiState.layout->cam_fov_off != 0U) {
            u32 cbase = n64AbiState.cam_pool_vaddr + (u32)cam * n64AbiState.layout->cam_stride;
            f32 rfov = n64_rd_f32(ctx, cbase + n64AbiState.layout->cam_fov_off);
            if (rfov > 1.0f && rfov < 179.0f && rfov != n64AbiCams[cam].fov) {
                f32 nz = (n64AbiCams[cam].near_z > 0.01f) ? n64AbiCams[cam].near_z : 80.0f;
                f32 fz = (n64AbiCams[cam].far_z > 10000.0f) ? n64AbiCams[cam].far_z : 20000.0f;
                n64AbiCams[cam].fov = rfov;
                n64AbiCams[cam].far_z = fz;
                N64CamPerspectiveSet(cam, rfov, nz, fz);
            }
        }
        n64_abi_sync_cam_tbl(&n64AbiState, cam);
    }
}

static void n64_abi_project_3d_to_2d_ex(s32 cam, f32 wx, f32 wy, f32 wz, f32 *out_x, f32 *out_y, f32 *out_persp)
{
    N64AbiCamTrack *ct;
    Vec eye, up, target;
    f32 dx, dy, dz;
    f32 zx, zy, zz, zlen;
    f32 rx, ry, rz, rlen;
    f32 ux, uy, uz;
    f32 cx, cy, cz;
    f32 tan_h, x_clip, y_clip;

    *out_x = -1000.0f;
    *out_y = -1000.0f;
    if (out_persp != NULL) {
        *out_persp = 0.0f;
    }
    if (cam < 0 || cam >= N64_CAM_MAX) {
        return;
    }
    ct = &n64AbiCams[cam];
    if (ct->direct) {
        eye = ct->eye;
        up = ct->up;
        target = ct->target;
    } else {
        Vec rot = N64CRotM[cam];
        f32 zoom = N64CZoomM[cam];
        target = N64CenterM[cam];
        if (n64AbiState.cpu != NULL && n64AbiState.layout != NULL) {
            const N64AbiLayout *lay = n64AbiState.layout;
            N64CpuCtx *cpu = n64AbiState.cpu;
            u32 z_addr = (cam == 0) ? lay->cam_zoom : (lay->cam_zoom_m != 0U ? lay->cam_zoom_m + (u32)cam * 4U : 0U);
            u32 r_addr = (cam == 0) ? lay->cam_rot : (lay->cam_rot_m != 0U ? lay->cam_rot_m + (u32)cam * 12U : 0U);
            u32 c_addr = (cam == 0) ? lay->cam_center : (lay->cam_center_m != 0U ? lay->cam_center_m + (u32)cam * 12U : 0U);
            if (z_addr != 0U) {
                f32 rzoom = n64_rd_f32(cpu, z_addr);
                if (rzoom > 0.001f) {
                    zoom = rzoom;
                    if (r_addr != 0U) {
                        rot.x = n64_rd_f32(cpu, r_addr + 0U);
                        rot.y = n64_rd_f32(cpu, r_addr + 4U);
                        rot.z = n64_rd_f32(cpu, r_addr + 8U);
                    }
                    if (c_addr != 0U) {
                        target.x = n64_rd_f32(cpu, c_addr + 0U);
                        target.y = n64_rd_f32(cpu, c_addr + 4U);
                        target.z = n64_rd_f32(cpu, c_addr + 8U);
                    }
                }
            }
        }
        {
            f32 s_rx = N64Sind(rot.x);
            f32 c_rx = N64Cosd(rot.x);
            f32 s_ry = N64Sind(rot.y);
            f32 c_ry = N64Cosd(rot.y);
            eye.x = target.x + s_ry * c_rx * zoom;
            eye.y = target.y - s_rx * zoom;
            eye.z = target.z + c_ry * c_rx * zoom;
            up.x = s_ry * s_rx;
            up.y = c_rx;
            up.z = c_ry * s_rx;
        }
    }
    zx = eye.x - target.x;
    zy = eye.y - target.y;
    zz = eye.z - target.z;
    zlen = (f32)sqrt((double)(zx * zx + zy * zy + zz * zz));
    if (zlen < 0.0001f) {
        return;
    }
    zx /= zlen;
    zy /= zlen;
    zz /= zlen;

    rx = up.y * zz - up.z * zy;
    ry = up.z * zx - up.x * zz;
    rz = up.x * zy - up.y * zx;
    rlen = (f32)sqrt((double)(rx * rx + ry * ry + rz * rz));
    if (rlen < 0.0001f) {
        rx = 1.0f;
        ry = 0.0f;
        rz = 0.0f;
    } else {
        rx /= rlen;
        ry /= rlen;
        rz /= rlen;
    }
    ux = zy * rz - zz * ry;
    uy = zz * rx - zx * rz;
    uz = zx * ry - zy * rx;

    dx = wx - eye.x;
    dy = wy - eye.y;
    dz = wz - eye.z;

    cx = dx * rx + dy * ry + dz * rz;
    cy = dx * ux + dy * uy + dz * uz;
    cz = dx * zx + dy * zy + dz * zz;
    if (cz >= -0.001f) {
        return;
    }
    tan_h = N64Sind(ct->fov * 0.5f) / N64Cosd(ct->fov * 0.5f);
    y_clip = tan_h * cz;
    x_clip = y_clip * ct->aspect;
    *out_x = cx * (ct->vp_hw / (-x_clip)) + ct->vp_cx;
    *out_y = cy * (ct->vp_hh / y_clip) + ct->vp_cy;
    if (out_persp != NULL) {
        *out_persp = ct->vp_hh / (-y_clip);
    }
}

static void n64_abi_project_3d_to_2d(s32 cam, f32 wx, f32 wy, f32 wz, f32 *out_x, f32 *out_y)
{
    n64_abi_project_3d_to_2d_ex(cam, wx, wy, wz, out_x, out_y, NULL);
}

void N64Abi_Cam3Dto2D(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 world_v = ctx->r[5];
    u32 out_v = ctx->r[6];
    f32 sx, sy;

    if (out_v == 0U || world_v == 0U || cam < 0 || cam >= N64_CAM_MAX) {
        return;
    }
    n64_abi_project_3d_to_2d(
        cam,
        n64_rd_f32(ctx, world_v + 0U),
        n64_rd_f32(ctx, world_v + 4U),
        n64_rd_f32(ctx, world_v + 8U),
        &sx, &sy);
    n64_wr_f32(ctx, out_v + 0U, sx);
    n64_wr_f32(ctx, out_v + 4U, sy);
}

/* MP2 0x80081C84: HuSpr3DPosSet(s16 grp, s16 member, s16 cam, f32 wx, f32 wy, f32 wz) */
void N64Abi_HuSpr3DPosSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s32 cam = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    f32 wx = n64_bits_to_f32(ctx->r[7]);
    f32 wy = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 wz = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 sx, sy;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        n64_abi_project_3d_to_2d(cam, wx, wy, wz, &sx, &sy);
        HuSprPosSet(st->spr_grps[grp].mp4_grp, member, N64_SCR_X(sx), N64_SCR_Y(sy));
    }
}

/* MP2 0x80082040: HuSpr3DPosScaleSet(s16 grp, s16 member, s16 cam, f32 wx, f32 wy, f32 wz) */
void N64Abi_HuSpr3DPosScaleSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    s32 cam = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    f32 wx = n64_bits_to_f32(ctx->r[7]);
    f32 wy = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 wz = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 sx, sy, persp;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        n64_abi_project_3d_to_2d_ex(cam, wx, wy, wz, &sx, &sy, &persp);
        HuSprPosSet(st->spr_grps[grp].mp4_grp, member, N64_SCR_X(sx), N64_SCR_Y(sy));
        if (persp > 0.0f) {
            f32 ps = persp * 1.15f;
            if (ps > 4.0f) {
                ps = 4.0f;
            }
            HuSprScaleSet(st->spr_grps[grp].mp4_grp, member,
                st->spr_grps[grp].member_sx[member] * ps * 1.8f,
                st->spr_grps[grp].member_sy[member] * ps * 2.0f);
        }
    }
}

/* MP1 0x800295FC: CalcTriNormalS16(s16 *v0, s16 *v1, s16 *v2, Vec *out) */
void N64Abi_CalcTriNormalS16(N64CpuCtx *ctx)
{
    u32 v0 = ctx->r[4];
    u32 v1 = ctx->r[5];
    u32 v2 = ctx->r[6];
    u32 out = ctx->r[7];
    f32 x0, y0, z0, ax, ay, az, bx, by, bz;
    f32 nx, ny, nz, len;

    if (v0 == 0U || v1 == 0U || v2 == 0U || out == 0U) {
        return;
    }
    x0 = (f32)(s16)n64_rd16s(ctx, v0 + 0U);
    y0 = (f32)(s16)n64_rd16s(ctx, v0 + 2U);
    z0 = (f32)(s16)n64_rd16s(ctx, v0 + 4U);
    ax = (f32)(s16)n64_rd16s(ctx, v1 + 0U) - x0;
    ay = (f32)(s16)n64_rd16s(ctx, v1 + 2U) - y0;
    az = (f32)(s16)n64_rd16s(ctx, v1 + 4U) - z0;
    bx = (f32)(s16)n64_rd16s(ctx, v2 + 0U) - x0;
    by = (f32)(s16)n64_rd16s(ctx, v2 + 2U) - y0;
    bz = (f32)(s16)n64_rd16s(ctx, v2 + 4U) - z0;
    nx = ay * bz - az * by;
    ny = az * bx - ax * bz;
    nz = ax * by - ay * bx;
    len = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
    if (len > 0.00001f) {
        nx /= len;
        ny /= len;
        nz /= len;
    }
    n64_wr_f32(ctx, out + 0U, nx);
    n64_wr_f32(ctx, out + 4U, ny);
    n64_wr_f32(ctx, out + 8U, nz);
}

/* MP1 0x80029764 / MP2 0x8002DBA4 / MP3 0x800204F4:
 * CalcTriPlaneY(f32 x, f32 y, f32 z, s16 *vtxArr, s16 *triIdx) -> f32 planeY */
void N64Abi_CalcTriPlaneY(N64CpuCtx *ctx)
{
    f32 x = n64_get_f32(ctx, 12);
    f32 y = n64_get_f32(ctx, 14);
    f32 z = n64_bits_to_f32(ctx->r[6]);
    u32 vtx_arr = ctx->r[7];
    u32 tri = N64AbiArgStack32(ctx, 4);
    s32 i0, i1, i2;
    u32 p0, p1, p2;
    f32 x0, y0, z0, ax, ay, az, bx, by, bz;
    f32 nx, ny, nz, len, res;

    if (vtx_arr == 0U || tri == 0U) {
        n64_set_f32(ctx, 0, y);
        return;
    }
    i0 = (s32)(s16)n64_rd16s(ctx, tri + 2U);
    i1 = (s32)(s16)n64_rd16s(ctx, tri + 4U);
    i2 = (s32)(s16)n64_rd16s(ctx, tri + 6U);
    p0 = vtx_arr + (u32)(i0 * 6);
    p1 = vtx_arr + (u32)(i1 * 6);
    p2 = vtx_arr + (u32)(i2 * 6);

    x0 = (f32)(s16)n64_rd16s(ctx, p0 + 0U);
    y0 = (f32)(s16)n64_rd16s(ctx, p0 + 2U);
    z0 = (f32)(s16)n64_rd16s(ctx, p0 + 4U);
    ax = (f32)(s16)n64_rd16s(ctx, p1 + 0U) - x0;
    ay = (f32)(s16)n64_rd16s(ctx, p1 + 2U) - y0;
    az = (f32)(s16)n64_rd16s(ctx, p1 + 4U) - z0;
    bx = (f32)(s16)n64_rd16s(ctx, p2 + 0U) - x0;
    by = (f32)(s16)n64_rd16s(ctx, p2 + 2U) - y0;
    bz = (f32)(s16)n64_rd16s(ctx, p2 + 4U) - z0;

    nx = ay * bz - az * by;
    ny = az * bx - ax * bz;
    nz = ax * by - ay * bx;
    len = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
    if (len > 0.00001f) {
        nx /= len;
        ny /= len;
        nz /= len;
    }
    if (ny == 0.0f) {
        res = y0;
    } else {
        res = y + (nx * (x0 - x) + ny * (y0 - y) + nz * (z0 - z)) / ny;
    }
    n64_set_f32(ctx, 0, res);
}

static f32 n64_edge_cross_xz(N64CpuCtx *ctx, f32 px, f32 pz, u32 va, u32 vb)
{
    f32 dax = (f32)(s16)n64_rd16s(ctx, va + 0U) - px;
    f32 daz = (f32)(s16)n64_rd16s(ctx, va + 4U) - pz;
    f32 dbx = (f32)(s16)n64_rd16s(ctx, vb + 0U) - px;
    f32 dbz = (f32)(s16)n64_rd16s(ctx, vb + 4U) - pz;

    return -(daz * dbx - dax * dbz);
}

/* MP3 0x8002048C: EdgeCrossXZ(f32 px, f32 pz, s16 *va, s16 *vb) -> f32 */
void N64Abi_EdgeCrossXZ(N64CpuCtx *ctx)
{
    f32 px = n64_get_f32(ctx, 12);
    f32 pz = n64_get_f32(ctx, 14);
    u32 va = ctx->r[6];
    u32 vb = ctx->r[7];

    if (va == 0U || vb == 0U) {
        n64_set_f32(ctx, 0, 0.0f);
        return;
    }
    n64_set_f32(ctx, 0, n64_edge_cross_xz(ctx, px, pz, va, vb));
}

/* MP3 0x80021550: PointInTriXZ(f32 px, f32 pz, s16 *triVerts3) -> 1/0 */
void N64Abi_PointInTriXZ(N64CpuCtx *ctx)
{
    f32 px = n64_get_f32(ctx, 12);
    f32 pz = n64_get_f32(ctx, 14);
    u32 verts = ctx->r[6];
    f32 c0, c;
    s32 i;

    if (verts == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    c0 = n64_edge_cross_xz(ctx, px, pz, verts + 0U, verts + 6U);
    if (c0 > 0.0f) {
        for (i = 1; i < 3; i++) {
            s32 next = (i + 1) % 3;
            c = n64_edge_cross_xz(ctx, px, pz, verts + (u32)(i * 6), verts + (u32)(next * 6));
            if (c == 0.0f) {
                ctx->r[2] = 1U;
                return;
            }
            if (c < 0.0f) {
                ctx->r[2] = 0U;
                return;
            }
        }
        ctx->r[2] = 1U;
    } else {
        for (i = 1; i < 3; i++) {
            s32 next = (i + 1) % 3;
            c = n64_edge_cross_xz(ctx, px, pz, verts + (u32)(i * 6), verts + (u32)(next * 6));
            if (c == 0.0f) {
                ctx->r[2] = 1U;
                return;
            }
            if (c > 0.0f) {
                ctx->r[2] = 0U;
                return;
            }
        }
        ctx->r[2] = 1U;
    }
}

static u16 n64_abi_sgrid_cap_get(u32 query_vaddr)
{
    s32 i;
    for (i = 0; i < n64AbiSgridCapCnt; i++) {
        if (n64AbiSgridCaps[i].query_vaddr == query_vaddr) {
            return n64AbiSgridCaps[i].cap;
        }
    }
    return 64U;
}

void N64Abi_SpatialGridAlloc(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u16 count = (u16)(ctx->r[5] & 0xFFFFU);
    u32 ptr = N64HeapAlloc(ctx->mem, (u32)count * 4U, 0x55F0U);
    s32 i;

    if (dst != 0U) {
        n64_wr32(ctx, dst, ptr);
        for (i = 0; i < n64AbiSgridCapCnt; i++) {
            if (n64AbiSgridCaps[i].query_vaddr == dst) {
                n64AbiSgridCaps[i].cap = count;
                break;
            }
        }
        if (i == n64AbiSgridCapCnt && n64AbiSgridCapCnt < 16) {
            n64AbiSgridCaps[n64AbiSgridCapCnt].query_vaddr = dst;
            n64AbiSgridCaps[n64AbiSgridCapCnt].cap = count;
            n64AbiSgridCapCnt++;
        }
    }
    ctx->r[2] = ptr;
}

static s32 n64_point_in_poly_xz(N64CpuCtx *ctx, u32 pos_vaddr, u32 poly_vaddr, u32 vtx_vaddr)
{
    f32 px, pz, c;
    s32 nv, i;
    s32 has_pos = 0;
    s32 has_neg = 0;
    u32 va, vb;

    if (pos_vaddr == 0U || poly_vaddr == 0U || vtx_vaddr == 0U) {
        return 0;
    }
    px = n64_rd_f32(ctx, pos_vaddr + 0U);
    pz = n64_rd_f32(ctx, pos_vaddr + 8U);
    nv = (s32)((n64_rd16u(ctx, poly_vaddr) >> 14) + 2U);
    if (nv < 3 || nv > 4) {
        return 0;
    }
    for (i = 0; i < nv; i++) {
        s32 nxt = (i + 1) % nv;
        va = vtx_vaddr + (u32)((s32)(s16)n64_rd16s(ctx, poly_vaddr + 2U + (u32)i * 2U) * 6);
        vb = vtx_vaddr + (u32)((s32)(s16)n64_rd16s(ctx, poly_vaddr + 2U + (u32)nxt * 2U) * 6);
        c = n64_edge_cross_xz(ctx, px, pz, va, vb);
        if (c > 0.0f) {
            has_pos = 1;
        } else if (c < 0.0f) {
            has_neg = 1;
        }
        if (has_pos && has_neg) {
            return 0;
        }
    }
    return 1;
}

/* MP1 0x8002AE24 / MP2 0x8002F2C4 / MP3 0x80021C14: SpatialGridQueryInit */
void N64Abi_SpatialGridQueryInit(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 query = ctx->r[5];
    u32 filter_cb = ctx->r[6];
    u32 user_arg = ctx->r[7];
    u32 arr = 0U;
    u16 cap = 64U;
    u16 cnt = 0U;
    u32 i;
    s32 is_ovl_cb;

    if (query != 0U) {
        arr = n64_rd32(ctx, query + 0U);
        cap = n64_abi_sgrid_cap_get(query);
        n64_wr16(ctx, query + 4U, 0U);
        n64_wr16(ctx, query + 6U, 0U);
    }
    if (query == 0U || arr == 0U || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX ||
        !st->hmfs[hmf_id].used || st->hmfs[hmf_id].col_poly_cnt == 0U ||
        st->hmfs[hmf_id].col_vtx_vaddr == 0U || st->hmfs[hmf_id].col_poly_vaddr == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    is_ovl_cb = (ctx->mem != NULL && filter_cb >= ctx->mem->ovl_text_start &&
                 filter_cb < ctx->mem->ovl_text_end);
    for (i = 0U; i < (u32)st->hmfs[hmf_id].col_poly_cnt && cnt < cap; i++) {
        u32 poly = st->hmfs[hmf_id].col_poly_vaddr + i * 8U;
        u32 hit = 0U;
        if (is_ovl_cb) {
            hit = n64_invoke(ctx, filter_cb, (u32)hmf_id, poly + 2U,
                             st->hmfs[hmf_id].col_vtx_vaddr, user_arg);
        } else if (filter_cb == 0x80005110U || filter_cb == 0x80002060U ||
                   filter_cb == 0x800DB704U || filter_cb == 0U) {
            hit = (u32)n64_point_in_poly_xz(ctx, user_arg, poly,
                                            st->hmfs[hmf_id].col_vtx_vaddr);
        }
        if (hit != 0U) {
            n64_wr32(ctx, arr + (u32)cnt * 4U, poly);
            cnt++;
        }
    }
    n64_wr16(ctx, query + 4U, cnt);
    n64_wr16(ctx, query + 6U, 0U);
    ctx->r[2] = (u32)cnt;
}

/* MP1 0x8002B3A8 / MP2 0x8002F848 / MP3 0x80022198: SpatialGridQueryNext */
void N64Abi_SpatialGridQueryNext(N64CpuCtx *ctx)
{
    if (ctx->r[4] != 0U) {
        u16 cnt = (u16)n64_rd16u(ctx, ctx->r[4] + 4U);
        u16 idx = (u16)n64_rd16u(ctx, ctx->r[4] + 6U);
        if (idx != cnt) {
            u32 arr = n64_rd32(ctx, ctx->r[4]);
            n64_wr16(ctx, ctx->r[4] + 6U, (u16)(idx + 1U));
            ctx->r[2] = (arr != 0U) ? n64_rd32(ctx, arr + (u32)idx * 4U) : 0U;
            return;
        }
    }
    ctx->r[2] = 0U;
}

void N64Abi_BGColorSet(N64CpuCtx *ctx)
{
    u8 r = (u8)(ctx->r[4] & 0xFFU);
    u8 g = (u8)(ctx->r[5] & 0xFFU);
    u8 b = (u8)(ctx->r[6] & 0xFFU);

    if (n64AbiState.game == N64_GAME_MP3) {
        n64_wr8(ctx, 0x800A0540U, r);
        n64_wr8(ctx, 0x800A0541U, g);
        n64_wr8(ctx, 0x800A0542U, b);
    }
    Hu3DBGColorSet(r, g, b);
}

void N64Abi_LightDirSet(N64CpuCtx *ctx)
{
    f32 x = n64_bits_to_f32(ctx->r[5]);
    f32 y = n64_bits_to_f32(ctx->r[6]);
    f32 z = n64_bits_to_f32(ctx->r[7]);

    N64LightSet(x, y, z);
}

static s16 n64_abi_map_gmes_no(s32 game, s16 raw_mes)
{
    if (game == N64_GAME_MP1) {
        switch (raw_mes) {
        case 0:
        case 13: return N64_GMES_MG_START;
        case 2:
        case 11:
        case 14:
        case 18: return N64_GMES_MG_FINISH;
        case 4: return N64_GMES_MG_WINNER;
        case 15: return N64_GMES_MG_WINNERS_2;
        case 19: return N64_GMES_MG_WINNERS_3;
        case 8: return N64_GMES_TIMER;
        case 12:
        case 16: return N64_GMES_MG_CLEAR;
        case 17: return N64_GMES_MG_DRAW;
        default: return -1;
        }
    }
    if (game == N64_GAME_MP2) {
        switch (raw_mes) {
        case 0:
        case 1:
        case 15: return N64_GMES_MG_START;
        case 3:
        case 18:
        case 20: return N64_GMES_MG_FINISH;
        case 14: return N64_GMES_NEW_RECORD;
        case 6: return N64_GMES_MG_WINNER;
        case 10: return N64_GMES_TIMER;
        case 11:
        case 23: return N64_GMES_MG_CLEAR;
        case 16:
        case 19: return N64_GMES_MG_DRAW;
        case 17: return N64_GMES_MG_WINNERS_2;
        case 21: return N64_GMES_MG_WINNERS_3;
        case 22: return N64_GMES_MG_WINNERS_4;
        case 24: return N64_GMES_MG_MISS;
        default: return -1;
        }
    }
    /* MP3: normalize START (3..9), FINISH (0x0E..0x14), and MISS (29) */
    if (raw_mes >= 3 && raw_mes <= 9) {
        return N64_GMES_MG_START;
    }
    if (raw_mes >= 0x0E && raw_mes <= 0x14) {
        return N64_GMES_MG_FINISH;
    }
    if (raw_mes == 29) {
        return N64_GMES_MG_MISS;
    }
    return raw_mes;
}

void N64Abi_GMesCreate(N64CpuCtx *ctx)
{
    s16 raw_mes = (s16)(ctx->r[4] & 0xFFFFU);
    s16 mes_no = n64_abi_map_gmes_no(n64AbiState.game, raw_mes);
    s32 a1 = (s32)ctx->r[5];
    s32 a2 = (s32)ctx->r[6];
    s32 a3 = (s32)ctx->r[7];
    s32 a4 = (s32)N64AbiArgStack32(ctx, 4);
    s16 res;

    if (n64AbiState.game == N64_GAME_MP1 && raw_mes == 5) {
        /* MP1 GMes 5 = 1 loser / other 3 win (Hot Bob-omb m107, Hot Rope Jump m146) */
        s32 loser_p = (a1 >= 0 && a1 < 8) ? (s32)n64AbiChrToPlayer[a1] : -1;
        s32 w[3] = { 0, 1, 2 };
        s32 wn = 0;
        s32 i;
        for (i = 0; i < 4 && wn < 3; i++) {
            if (i != loser_p) {
                w[wn++] = GWPlayerCfg[i].character;
            }
        }
        res = N64GMesCreate(N64_GMES_MG_WINNERS_3, w[0], w[1], w[2], 0);
        ctx->r[2] = (u32)(s32)res;
        return;
    }
    if (mes_no < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    /* Map virtual N64 character IDs back to real MP4 hero/guest character IDs for WINNER text */
    if (mes_no == N64_GMES_MG_WINNER || mes_no == N64_GMES_MG_WINNERS_2 ||
        mes_no == N64_GMES_MG_WINNERS_3 || mes_no == N64_GMES_MG_WINNERS_4) {
        a1 = n64_abi_mp4_chr_from_n64(a1);
        a2 = n64_abi_mp4_chr_from_n64(a2);
        a3 = n64_abi_mp4_chr_from_n64(a3);
        a4 = n64_abi_mp4_chr_from_n64(a4);
    }
    res = N64GMesCreate(mes_no, a1, a2, a3, a4);
    ctx->r[2] = (u32)(s32)res;
}

void N64Abi_GMesStatGet(N64CpuCtx *ctx)
{
    ctx->r[2] = (u32)N64GMesStatGet();
}

void N64Abi_GMesTimerSet(N64CpuCtx *ctx)
{
    s32 sec = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    N64GMesTimerSet(sec);
}

void N64Abi_GMesTimerKill(N64CpuCtx *ctx)
{
    (void)ctx;
    N64GMesTimerKill();
}

void N64Abi_WipeCreateIn(N64CpuCtx *ctx)
{
    s16 frames = (s16)(ctx->r[5] & 0xFFFFU);

    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, frames * N64TickDivGet());
}

void N64Abi_WipeCreateOut(N64CpuCtx *ctx)
{
    s16 frames = (s16)(ctx->r[5] & 0xFFFFU);

    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, frames * N64TickDivGet());
}

void N64Abi_WipeStatGet(N64CpuCtx *ctx)
{
    ctx->r[2] = (u32)WipeStatGet();
}

void N64Abi_WipeColorSet(N64CpuCtx *ctx)
{
    u8 r = (u8)(ctx->r[4] & 0xFFU);
    u8 g = (u8)(ctx->r[5] & 0xFFU);
    u8 b = (u8)(ctx->r[6] & 0xFFU);

    WipeColorSet(r, g, b);
}

/* Shared MP3 ovl_82 / MP2 Minigame Flow bridge */
void N64Abi_MgFlowInit(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;
    u32 flow_vaddr = ctx->r[4];

    memset(fl, 0, sizeof(N64AbiFlow));
    fl->active = (flow_vaddr != 0U) ? 1 : 0;
    fl->flow_vaddr = flow_vaddr;
    fl->start_seq = -1;
    if (flow_vaddr != 0U) {
        n64_wr8(ctx, flow_vaddr + 0x00U, 0U); /* state = WIPE */
    }
    if (n64AbiState.game == N64_GAME_MP3) {
        n64_wr16(ctx, 0x800EB934U, 0U); /* mgFlowResultShown */
        n64_wr16(ctx, 0x800EB918U, 0U); /* mgFlowResultTime */
    }
}

void N64Abi_MgFlowStateGet(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;

    if (fl->active && fl->flow_vaddr != 0U) {
        ctx->r[2] = n64_rd8u(ctx, fl->flow_vaddr + 0x00U);
    } else {
        ctx->r[2] = 5U;
    }
}

void N64Abi_MgFlowTimerGet(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;

    if (fl->active && fl->flow_vaddr != 0U) {
        ctx->r[2] = (u32)fl->state_time;
    } else {
        ctx->r[2] = 0U;
    }
}

void N64Abi_MgFlowStateSet(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;
    u8 st_val = (u8)(ctx->r[4] & 0xFFU);

    if (fl->active && fl->flow_vaddr != 0U) {
        u8 cur = (u8)n64_rd8u(ctx, fl->flow_vaddr + 0x00U);
        n64_wr8(ctx, fl->flow_vaddr + 0x00U, st_val);
        if (cur != st_val) {
            fl->state_time = 0;
            if (st_val == 1U) { fl->start_time = 0; }
            else if (st_val == 2U) { fl->play_time = 0; }
            else if (st_val == 3U) { fl->finish_time = 0; }
            else if (st_val == 4U) {
                fl->result_time = 0;
                if (n64AbiState.game == N64_GAME_MP3) {
                    n64_wr16(ctx, 0x800EB934U, 0U);
                    n64_wr16(ctx, 0x800EB918U, 0U);
                }
            }
        }
    }
}

void N64Abi_MgFlowNext(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;

    if (fl->active && fl->flow_vaddr != 0U) {
        u8 cur = (u8)n64_rd8u(ctx, fl->flow_vaddr + 0x00U);
        u8 nxt = (u8)(cur + 1U);
        n64_wr8(ctx, fl->flow_vaddr + 0x00U, nxt);
        fl->state_time = 0;
        if (nxt == 1U) { fl->start_time = 0; }
        else if (nxt == 2U) { fl->play_time = 0; }
        else if (nxt == 3U) { fl->finish_time = 0; }
        else if (nxt == 4U) {
            fl->result_time = 0;
            if (n64AbiState.game == N64_GAME_MP3) {
                n64_wr16(ctx, 0x800EB918U, 0U);
            }
        }
    }
}

void N64Abi_MgFlowResultDelaySet(N64CpuCtx *ctx)
{
    s16 frames = (s16)(ctx->r[4] & 0xFFFFU);

    n64AbiState.flow.result_delay = (u16)(frames > 0 ? frames : 0);
}

void N64Abi_MgFlowMain(N64CpuCtx *ctx)
{
    N64AbiFlow *fl = &n64AbiState.flow;
    u32 fv = fl->flow_vaddr;
    u8 state;
    s8 time_dir;
    s8 time_mode;
    s16 start_wait;
    s16 time_val;
    s16 time_lim;
    s16 fin_wait;
    s16 res_wait;
    s32 fps;

    if (!fl->active || fv == 0U) {
        ctx->r[2] = 5U;
        return;
    }
    if (N64ExitRequested()) {
        n64_wr8(ctx, fv + 0x00U, 5U);
        ctx->r[2] = 5U;
        return;
    }
    fps = 60 / N64TickDivGet();
    state = (u8)n64_rd8u(ctx, fv + 0x00U);
    time_dir = (s8)n64_rd8s(ctx, fv + 0x02U);
    time_mode = (s8)n64_rd8s(ctx, fv + 0x03U);
    start_wait = (s16)n64_rd16s(ctx, fv + 0x1CU);
    time_val = (s16)n64_rd16s(ctx, fv + 0x1EU);
    time_lim = (s16)n64_rd16s(ctx, fv + 0x20U);
    fin_wait = (s16)n64_rd16s(ctx, fv + 0x22U);
    res_wait = (s16)n64_rd16s(ctx, fv + 0x24U);

    if (n64AbiState.game == N64_GAME_MP3) {
        /* mgFlowResultShown (D_800EB934) is a 1-frame edge pulse: clear it every frame
         * and only set it to 1 on the exact frame result_time == result_delay. */
        n64_wr16(ctx, 0x800EB934U, 0U);
    }
    if (state == 0U) {
        if (WipeStatGet() == 0) {
            if (start_wait == 0) {
                state = 1U;
                n64_wr8(ctx, fv + 0x00U, state);
                fl->start_time = 0;
                fl->state_time = 0;
            } else {
                if (start_wait > 0) {
                    start_wait--;
                    n64_wr16(ctx, fv + 0x1CU, (u16)start_wait);
                }
                fl->state_time++;
            }
        }
    } else if (state == 1U) {
        u8 moved = 0U;
        if (fl->start_time == 0U) {
            N64GMesCreate(N64_GMES_MG_START);
        } else if (fl->start_time == 75U) {
            state = 2U;
            n64_wr8(ctx, fv + 0x00U, state);
            fl->play_time = 0;
            fl->state_time = 0;
            moved = 1U;
        }
        if (n64AbiState.game == N64_GAME_MP3) {
            s16 ram_seq = (s16)n64_rd16s(ctx, 0x800EB930U);
            s16 ram_time = (s16)n64_rd16s(ctx, 0x800EB932U);
            if (ram_seq >= 0) {
                fl->start_seq = ram_seq;
                fl->start_seq_time = ram_time;
            }
        }
        if (fl->start_seq >= 0 && (s16)fl->start_time == fl->start_seq_time) {
            N64SeqPlay(fl->start_seq);
        }
        fl->start_time++;
        if (!moved) {
            fl->state_time++;
        }
    } else if (state == 2U) {
        u8 moved = 0U;
        if (fl->play_time == 0U && time_mode == 2) {
            s32 init_sec = (time_val > 0) ? (time_val / fps + 1) : 30;
            N64GMesCreate(N64_GMES_TIMER, init_sec);
            fl->timer_shown = 1;
        }
        if (time_mode == 1 && time_lim == (s16)fl->play_time) {
            state = 3U;
            n64_wr8(ctx, fv + 0x00U, state);
            fl->finish_time = 0;
            fl->state_time = 0;
            moved = 1U;
        } else if (time_mode == 2 && fl->timer_shown) {
            N64GMesTimerSet(time_val > 0 ? (time_val / fps + 1) : 0);
        }
        if (time_lim > 0) {
            s32 warn_frames = 30 * fps;
            if (time_lim - warn_frames == (s32)fl->play_time && !fl->timer_shown) {
                N64GMesCreate(N64_GMES_TIMER, 30);
                fl->timer_shown = 1;
            } else if (fl->timer_shown && time_mode != 2 && time_lim - warn_frames < (s32)fl->play_time) {
                s32 rem = time_lim - (s32)fl->play_time;
                N64GMesTimerSet(rem > 0 ? (rem / fps + 1) : 0);
            }
        }
        if (time_val != -1) {
            if (time_dir == 1) {
                if (time_val <= 0) {
                    if (fl->timer_shown) {
                        N64GMesTimerSet(0);
                    }
                    state = 3U;
                    n64_wr8(ctx, fv + 0x00U, state);
                    fl->finish_time = 0;
                    fl->state_time = 0;
                    moved = 1U;
                } else {
                    time_val--;
                    n64_wr16(ctx, fv + 0x1EU, (u16)time_val);
                }
            } else if (time_dir == 0) {
                if (time_lim > 0 && time_val >= time_lim) {
                    state = 3U;
                    n64_wr8(ctx, fv + 0x00U, state);
                    fl->finish_time = 0;
                    fl->state_time = 0;
                    moved = 1U;
                } else {
                    time_val++;
                    n64_wr16(ctx, fv + 0x1EU, (u16)time_val);
                }
            }
        }
        fl->play_time++;
        if (!moved) {
            fl->state_time++;
        }
    } else if (state == 3U) {
        u8 moved = 0U;
        if (fl->finish_time == 0U) {
            if (fl->timer_shown) {
                N64GMesTimerKill();
                fl->timer_shown = 0;
            }
            N64GMesCreate(N64_GMES_MG_FINISH);
            N64SeqFadeOut(120);
        }
        if (fin_wait == 0) {
            state = 4U;
            n64_wr8(ctx, fv + 0x00U, state);
            fl->result_time = 0;
            fl->state_time = 0;
            moved = 1U;
            if (n64AbiState.game == N64_GAME_MP3) {
                n64_wr16(ctx, 0x800EB934U, 0U);
                n64_wr16(ctx, 0x800EB918U, 0U);
            }
        } else if (fin_wait > 0) {
            fin_wait--;
            n64_wr16(ctx, fv + 0x22U, (u16)fin_wait);
        }
        fl->finish_time++;
        if (!moved) {
            fl->state_time++;
        }
    } else if (state == 4U) {
        u8 moved = 0U;
        if (fl->result_time == fl->result_delay) {
            s8 mg_kind = (s8)n64_rd8s(ctx, fv + 0x01U);
            s8 new_rec = (s8)n64_rd8s(ctx, fv + 0x04U);
            s8 res_kind = (s8)n64_rd8s(ctx, fv + 0x06U);
            s8 w0 = (s8)n64_rd8s(ctx, fv + 0x18U);
            s8 w1 = (s8)n64_rd8s(ctx, fv + 0x19U);
            s8 w2 = (s8)n64_rd8s(ctx, fv + 0x1AU);
            s8 w3 = (s8)n64_rd8s(ctx, fv + 0x1BU);
            s32 c0 = (w0 >= 0 && w0 < 4) ? GWPlayerCfg[w0].character : 0;
            s32 c1 = (w1 >= 0 && w1 < 4) ? GWPlayerCfg[w1].character : 0;
            s32 c2 = (w2 >= 0 && w2 < 4) ? GWPlayerCfg[w2].character : 0;
            s32 c3 = (w3 >= 0 && w3 < 4) ? GWPlayerCfg[w3].character : 0;

            switch (res_kind) {
            case 0:
                N64GMesCreate(N64_GMES_MG_WINNER, c0);
                if (new_rec == 1) {
                    N64JinglePlay(0x6A);
                } else if (mg_kind == 4) {
                    N64JinglePlay(0x67);
                } else {
                    N64JinglePlay(0x65);
                }
                break;
            case 1:
                N64GMesCreate(N64_GMES_MG_WINNERS_2, c0, c1);
                N64JinglePlay(new_rec == 1 ? 0x6A : 0x66);
                break;
            case 2:
                N64GMesCreate(N64_GMES_MG_WINNERS_3, c0, c1, c2);
                N64JinglePlay(0x66);
                break;
            case 3:
                N64GMesCreate(N64_GMES_MG_WINNERS_4, c0, c1, c2, c3);
                N64JinglePlay(0x66);
                break;
            case 4:
                N64GMesCreate(N64_GMES_MG_DRAW);
                N64JinglePlay(0x6C);
                break;
            case 5:
                N64GMesCreate(N64_GMES_MG_CLEAR);
                N64JinglePlay(0x68);
                break;
            case 6:
                N64GMesCreate(N64_GMES_MG_MISS);
                N64JinglePlay(0x6C);
                break;
            case 7:
                N64GMesCreate(N64_GMES_NEW_RECORD);
                N64JinglePlay(0x6B);
                break;
            case 9:
                /* Overlay renders its own custom result banner/jingle (e.g. m330) */
                break;
            default:
                N64GMesCreate(N64_GMES_MG_DRAW);
                N64JinglePlay(0x6C);
                break;
            }
            if (n64AbiState.game == N64_GAME_MP3) {
                n64_wr16(ctx, 0x800EB934U, 1U);
            }
        }
        if (res_wait == 0) {
            state = 5U;
            n64_wr8(ctx, fv + 0x00U, state);
            fl->state_time = 0;
            moved = 1U;
        } else if (res_wait > 0) {
            res_wait--;
            n64_wr16(ctx, fv + 0x24U, (u16)res_wait);
        }
        fl->result_time++;
        if (!moved) {
            fl->state_time++;
        }
        if (n64AbiState.game == N64_GAME_MP3) {
            n64_wr16(ctx, 0x800EB918U, (u16)fl->result_time);
        }
    }
    ctx->r[2] = (u32)state;
}

/* =========================================================================
 * Authentic N64 Audio Shims (routes to N64FXPlay / N64SeqPlay / N64CharFX)
 * ========================================================================= */
static void n64_abi_fx_track_add(s32 se, s32 handle)
{
    s32 i;
    s32 slot = -1;

    if (se < 0 || handle < 0) {
        return;
    }
    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        if (n64AbiFxTrack[i].handle < 0 || HuAudFXStatusGet(n64AbiFxTrack[i].handle) == 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = n64AbiFxTrackNext % N64_ABI_FX_TRACK_MAX;
        n64AbiFxTrackNext = (slot + 1) % N64_ABI_FX_TRACK_MAX;
    }
    n64AbiFxTrack[slot].n64_se = se;
    n64AbiFxTrack[slot].handle = handle;
}

static void n64_abi_fx_track_clear_handle(s32 handle)
{
    s32 i;

    if (handle < 0) {
        return;
    }
    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        if (n64AbiFxTrack[i].handle == handle) {
            n64AbiFxTrack[i].n64_se = -1;
            n64AbiFxTrack[i].handle = -1;
        }
    }
}

void N64Abi_FXPlay(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 h;

    /* MP1 scripted pure-tone whine SFX (0x145, 0x164..0x18C) were encoded as
     * broken constant-pitch tones in mpgcsnd.msm (e.g. m104 Treasure Divers);
     * 0x462 maps cleanly to 0x45F. */
    if (n64AbiState.game == N64_GAME_MP1) {
        if (se == 0x145 || (se >= 0x164 && se <= 0x18C) ||
            se == 0x239 || se == 0x23C) {
            ctx->r[2] = 0xFFFFFFFFU;
            return;
        }
        if (se == 0x462) {
            se = 0x45F;
        }
        /* MP1 Hammer Drop (m127): 0x293 item water splash was encoded with a bogus
         * 3.06s infinite loop in mpgcsnd.msm; remap to clean 0.80s one-shot splash 0x294. */
        if (se == 0x293) {
            se = 0x294;
        }
        /* MP1 Hot Bob-omb (m107): fuse loop 0x20E plays until explosion 0x20A */
        if (se == 0x20A) {
            s32 i;
            for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
                if (n64AbiFxTrack[i].n64_se == 0x20E && n64AbiFxTrack[i].handle >= 0) {
                    N64FXStop(n64AbiFxTrack[i].handle);
                    n64AbiFxTrack[i].n64_se = -1;
                    n64AbiFxTrack[i].handle = -1;
                }
            }
        }
    }
    /* MP2 ambient SFX 0x4A1 was encoded with a broken 20.3ms loop in mpgcsnd.msm
     * (49 Hz metallic buzz in m210/m218/m224/m237/m238); suppress until rebuilt. */
    if (n64AbiState.game == N64_GAME_MP2 && se == 0x4A1) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    /* MP3 score-roulette drum roll (0x3EC) loops until reveal ding (0x3ED);
     * stop any tracked 0x3EC right before 0x3ED plays (m329, m330, m339, etc.). */
    if (n64AbiState.game == N64_GAME_MP3 && se == 0x3ED) {
        s32 i;
        for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
            if (n64AbiFxTrack[i].n64_se == 0x3EC && n64AbiFxTrack[i].handle >= 0) {
                N64FXStop(n64AbiFxTrack[i].handle);
                n64AbiFxTrack[i].n64_se = -1;
                n64AbiFxTrack[i].handle = -1;
            }
        }
    }
    h = N64FXPlay(se);
    if (h < 0 && n64AbiState.game == N64_GAME_MP1 && se == 0x10A) {
        se = 0x108;
        h = N64FXPlay(se);
    }
    n64_abi_fx_track_add(se, h);
    if (h >= 0 && n64AbiState.game == N64_GAME_MP1) {
        if (se == 0x235) {
            N64FXVolSet(h, 55);
        } else if (se == 0x237) {
            N64FXVolSet(h, 42);
        }
    }
    ctx->r[2] = (u32)h;
}

void N64Abi_FXStop(N64CpuCtx *ctx)
{
    s32 h = (s32)ctx->r[4];

    if (h < 0) {
        s32 i;
        for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
            n64AbiFxTrack[i].n64_se = -1;
            n64AbiFxTrack[i].handle = -1;
        }
        N64FXAllFadeOut(1);
        return;
    }
    n64_abi_fx_track_clear_handle(h);
    N64FXStop(h);
}

void N64Abi_FXFindChan(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 i;

    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        if (n64AbiFxTrack[i].n64_se == se && n64AbiFxTrack[i].handle >= 0) {
            if (HuAudFXStatusGet(n64AbiFxTrack[i].handle) != 0) {
                ctx->r[2] = (u32)n64AbiFxTrack[i].handle;
                return;
            }
            n64AbiFxTrack[i].n64_se = -1;
            n64AbiFxTrack[i].handle = -1;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

void N64Abi_FXStopBySfxId(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 i;
    s32 found = 0;

    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        if (n64AbiFxTrack[i].n64_se == se && n64AbiFxTrack[i].handle >= 0) {
            N64FXStop(n64AbiFxTrack[i].handle);
            n64AbiFxTrack[i].n64_se = -1;
            n64AbiFxTrack[i].handle = -1;
            found = 1;
        }
    }
    ctx->r[2] = found ? 0U : 0xFFFFFFFFU;
}

void N64Abi_FXVolSet(N64CpuCtx *ctx)
{
    N64FXVolSet((s32)ctx->r[4], (s32)(s16)(ctx->r[5] & 0xFFFFU));
}

void N64Abi_FXPitchSet(N64CpuCtx *ctx)
{
    N64FXPitchSet((s32)ctx->r[4], (s32)(s16)(ctx->r[5] & 0xFFFFU));
}

void N64Abi_FXFadeOut(N64CpuCtx *ctx)
{
    N64FXFadeOut((s32)ctx->r[4], (s32)(s16)(ctx->r[5] & 0xFFFFU));
}

void N64Abi_FXAllFadeOut(N64CpuCtx *ctx)
{
    s32 i;

    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        n64AbiFxTrack[i].n64_se = -1;
        n64AbiFxTrack[i].handle = -1;
    }
    N64FXAllFadeOut((s32)(s16)(ctx->r[4] & 0xFFFFU));
}

void N64Abi_FXAllStop(N64CpuCtx *ctx)
{
    s32 i;

    (void)ctx;
    for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
        n64AbiFxTrack[i].n64_se = -1;
        n64AbiFxTrack[i].handle = -1;
    }
    N64FXAllFadeOut(1);
}

void N64Abi_FXPlayerPlay(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 player = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 h = N64FXPlayerPlay(se, player);

    n64_abi_fx_track_add(se, h);
    if (h >= 0 && n64AbiState.game == N64_GAME_MP1) {
        if (se == 0x235) {
            N64FXVolSet(h, 55);
        } else if (se == 0x237) {
            N64FXVolSet(h, 42);
        }
    }
    ctx->r[2] = (u32)h;
}

void N64Abi_CharFXPlay(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 n64_chr = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 h;

    if (n64_chr >= 0 && n64_chr < 8 && n64AbiChrToPlayer[n64_chr] >= 0) {
        h = N64CharFX((s32)n64AbiChrToPlayer[n64_chr], se);
        n64_abi_fx_track_add(se, h);
        ctx->r[2] = (u32)h;
        return;
    }
    h = (s32)N64CharFXChr(se, n64_abi_mp4_chr_from_n64(n64_chr));
    n64_abi_fx_track_add(se, h);
    if (h >= 0 && n64AbiState.game == N64_GAME_MP1) {
        if (se == 0x235) {
            N64FXVolSet(h, 55);
        } else if (se == 0x237) {
            N64FXVolSet(h, 42);
        }
    }
    ctx->r[2] = (u32)h;
}

void N64Abi_CharFXPlayerPlay(N64CpuCtx *ctx)
{
    s32 se = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 player = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 h = N64CharFX(player, se);

    n64_abi_fx_track_add(se, h);
    if (h >= 0 && n64AbiState.game == N64_GAME_MP1) {
        if (se == 0x235) {
            N64FXVolSet(h, 55);
        } else if (se == 0x237) {
            N64FXVolSet(h, 42);
        }
    }
    ctx->r[2] = (u32)h;
}

void N64Abi_VoicePlay(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    u32 raw = ctx->r[4];
    s32 hi = (s32)((raw >> 16) & 0xFFFFU);
    s32 lo = (s32)(raw & 0xFFFFU);

    if (st->game == N64_GAME_MP3 && ((hi >= 1 && hi <= 7) || (hi == 0 && (lo == 0x2F || lo == 0x30)))) {
        s32 n64_chr = (hi >= 1 && hi <= 7) ? (hi - 1) : 7;
        s32 player_idx = (n64_chr >= 0 && n64_chr < 8) ? (s32)n64AbiChrToPlayer[n64_chr] : -1;
        if (player_idx >= 0 && player_idx < 4) {
            CharFXPlay((s16)GWPlayerCfg[player_idx].character, 0x124);
        }
        ctx->r[2] = 0U;
        return;
    }
    if (lay != NULL && hi >= lay->char_dir_min && hi <= lay->char_dir_max) {
        s32 player_idx = n64_abi_char_player_from_dir(st, hi);
        if (player_idx >= 0 && player_idx < 4) {
            CharFXPlay((s16)GWPlayerCfg[player_idx].character, 0x124);
        }
        ctx->r[2] = 0U;
        return;
    }
    ctx->r[2] = (u32)N64FXPlay((s32)(s16)lo);
}

void N64Abi_PlayerCheer(N64CpuCtx *ctx)
{
    s32 player = (s32)(s16)(ctx->r[6] & 0xFFFFU);

    if (player >= 0 && player < 4) {
        N64PlayerVoice(player, 0x290);
    }
}

void N64Abi_SeqPlay(N64CpuCtx *ctx)
{
    s32 seq = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    if (n64AbiState.game == N64_GAME_MP1) {
        s32 i;
        for (i = 0; i < N64_ABI_FX_TRACK_MAX; i++) {
            if (n64AbiFxTrack[i].n64_se == 0x1A2 && n64AbiFxTrack[i].handle >= 0) {
                N64FXStop(n64AbiFxTrack[i].handle);
                n64AbiFxTrack[i].n64_se = -1;
                n64AbiFxTrack[i].handle = -1;
            }
        }
    }
    N64SeqPlay(seq);
}

void N64Abi_SeqStop(N64CpuCtx *ctx)
{
    (void)ctx;
    N64SeqFadeOut(1);
}

void N64Abi_SeqFadeOut(N64CpuCtx *ctx)
{
    s32 frames = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    N64SeqFadeOut(frames);
}

void N64Abi_SeqPause(N64CpuCtx *ctx)
{
    s32 frames = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    N64SeqPause(frames);
}

void N64Abi_SeqResume(N64CpuCtx *ctx)
{
    s32 frames = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    N64SeqResume(frames);
}

/* =========================================================================
 * Memory, Data, Math, Matrix, Libc & OS Shims
 * ========================================================================= */
void N64Abi_MemAlloc(N64CpuCtx *ctx)
{
    ctx->r[2] = N64HeapAlloc(ctx->mem, ctx->r[4], 0U);
}

void N64Abi_MemAllocTag(N64CpuCtx *ctx)
{
    ctx->r[2] = N64HeapAlloc(ctx->mem, ctx->r[4], ctx->r[5] & 0xFFFFU);
}

void N64Abi_MemFree(N64CpuCtx *ctx)
{
    N64HeapFree(ctx->mem, ctx->r[4]);
}

void N64Abi_DataRead(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    s32 n64_num = (s32)ctx->r[4];
    s32 dir = (n64_num >> 16) & 0xFFFF;
    s32 data_num;
    s32 fsize;
    u8 *tmp;
    u32 vaddr;
    s32 i;

    if (lay != NULL && dir >= lay->char_dir_min && dir <= lay->char_dir_max) {
        data_num = N64ModelDataNumQuiet(n64_num);
    } else {
        data_num = N64ModelDataNum(n64_num);
    }

    if (data_num < 0) {
        ctx->r[2] = 0U;
        return;
    }
    HuDataDirRead(data_num);
    fsize = HuDataGetSize(data_num);
    if (fsize <= 0) {
        ctx->r[2] = 0U;
        return;
    }
    tmp = (u8 *)HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (tmp == NULL) {
        ctx->r[2] = 0U;
        return;
    }
    vaddr = N64HeapAlloc(ctx->mem, (u32)fsize, 0x44415441U);
    if (vaddr != 0U) {
        memcpy(n64_ptr(ctx, vaddr), tmp, (u32)fsize);
        for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
            if (n64AbiDataRecs[i].vaddr == 0U) {
                n64AbiDataRecs[i].vaddr = vaddr;
                n64AbiDataRecs[i].n64_num = n64_num;
                n64AbiDataRecs[i].fsize = fsize;
                break;
            }
        }
    }
    HuDataClose(tmp);
    ctx->r[2] = vaddr;
}

void N64Abi_DataFree(N64CpuCtx *ctx)
{
    u32 vaddr = ctx->r[4];
    s32 i;

    if (vaddr != 0U) {
        for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
            if (n64AbiDataRecs[i].vaddr == vaddr) {
                n64AbiDataRecs[i].vaddr = 0U;
                n64AbiDataRecs[i].n64_num = 0;
                n64AbiDataRecs[i].fsize = 0;
                break;
            }
        }
    }
    N64HeapFree(ctx->mem, vaddr);
}

void N64Abi_GwFlagCheck(N64CpuCtx *ctx)
{
    /* Practice Mode flag: MP2 = 0x15, MP3 = 0x0F (matches MP4 FLAG_ID_MAKE(1, 12)).
     * Note: MP1 0x2B is Mini-Game Island and MP2 0x0C is Mini-Game Coaster (both 0). */
    s32 flag = (s32)ctx->r[4];
    s32 game = n64AbiState.game;

    if ((game == N64_GAME_MP2 && flag == 0x15) ||
        (game == N64_GAME_MP3 && flag == 0x0F)) {
        ctx->r[2] = _CheckFlag(FLAG_ID_MAKE(1, 12)) ? 1U : 0U;
    } else {
        ctx->r[2] = 0U;
    }
}

void N64Abi_sindf(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, N64Sind(n64_get_f32(ctx, 12)));
}

void N64Abi_sind(N64CpuCtx *ctx)
{
    f64 deg = n64_get_f64(ctx, 12);
    n64_set_f64(ctx, 0, sin(M_PI * deg / 180.0));
}

void N64Abi_cosdf(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, N64Cosd(n64_get_f32(ctx, 12)));
}

void N64Abi_cosd(N64CpuCtx *ctx)
{
    f64 deg = n64_get_f64(ctx, 12);

    n64_set_f64(ctx, 0, cos(M_PI * deg / 180.0));
}

void N64Abi_sincosdf(N64CpuCtx *ctx)
{
    f32 deg = n64_get_f32(ctx, 12);
    u32 psin = ctx->r[5];
    u32 pcos = ctx->r[6];

    if (psin != 0U) {
        n64_wr_f32(ctx, psin, N64Sind(deg));
    }
    if (pcos != 0U) {
        n64_wr_f32(ctx, pcos, N64Cosd(deg));
    }
}

void N64Abi_sinf(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, (f32)sin((double)n64_get_f32(ctx, 12)));
}

void N64Abi_cosf(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, (f32)cos((double)n64_get_f32(ctx, 12)));
}

void N64Abi_tanf(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, (f32)tan((double)n64_get_f32(ctx, 12)));
}

void N64Abi_atan2df(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, N64Atan2d(n64_get_f32(ctx, 12), n64_get_f32(ctx, 14)));
}

void N64Abi_atan2f(N64CpuCtx *ctx)
{
    n64_set_f32(ctx, 0, (f32)atan2((double)n64_get_f32(ctx, 12), (double)n64_get_f32(ctx, 14)));
}

void N64Abi_sqrtf(N64CpuCtx *ctx)
{
    f32 x = n64_get_f32(ctx, 12);

    n64_set_f32(ctx, 0, (x > 0.0f) ? (f32)sqrt((double)x) : 0.0f);
}

void N64Abi_sqrt(N64CpuCtx *ctx)
{
    f64 x = n64_get_f64(ctx, 12);

    n64_set_f64(ctx, 0, (x > 0.0) ? sqrt(x) : 0.0);
}

void N64Abi_fmodf(N64CpuCtx *ctx)
{
    f32 x = n64_get_f32(ctx, 12);
    f32 y = n64_get_f32(ctx, 14);

    n64_set_f32(ctx, 0, (y != 0.0f) ? (f32)fmod((double)x, (double)y) : 0.0f);
}

void N64Abi_fmod(N64CpuCtx *ctx)
{
    f64 x = n64_get_f64(ctx, 12);
    f64 y = n64_get_f64(ctx, 14);

    n64_set_f64(ctx, 0, (y != 0.0) ? fmod(x, y) : 0.0);
}

void N64Abi_floor(N64CpuCtx *ctx)
{
    f64 x = n64_get_f64(ctx, 12);

    n64_set_f64(ctx, 0, floor(x));
}

void N64Abi_AngleWrap360(N64CpuCtx *ctx)
{
    f32 a = n64_get_f32(ctx, 12);

    while (a >= 360.0f) {
        a -= 360.0f;
    }
    while (a < 0.0f) {
        a += 360.0f;
    }
    n64_set_f32(ctx, 0, a);
}

void N64Abi_rand8(N64CpuCtx *ctx)
{
    ctx->r[2] = (u32)N64Rand8();
}

void N64Abi_rand16(N64CpuCtx *ctx)
{
    ctx->r[2] = (u32)N64Rand16();
}

void N64Abi_VecSet(N64CpuCtx *ctx)
{
    u32 v = ctx->r[4];

    if (v != 0U) {
        n64_wr32(ctx, v + 0U, ctx->r[5]);
        n64_wr32(ctx, v + 4U, ctx->r[6]);
        n64_wr32(ctx, v + 8U, ctx->r[7]);
    }
}

void N64Abi_VecCopy(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 src = ctx->r[5];

    if (dst != 0U && src != 0U) {
        n64_wr32(ctx, dst + 0U, n64_rd32(ctx, src + 0U));
        n64_wr32(ctx, dst + 4U, n64_rd32(ctx, src + 4U));
        n64_wr32(ctx, dst + 8U, n64_rd32(ctx, src + 8U));
    }
}

void N64Abi_VecAdd(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 a = ctx->r[5];
    u32 b = ctx->r[6];

    if (dst != 0U && a != 0U && b != 0U) {
        n64_wr_f32(ctx, dst + 0U, n64_rd_f32(ctx, a + 0U) + n64_rd_f32(ctx, b + 0U));
        n64_wr_f32(ctx, dst + 4U, n64_rd_f32(ctx, a + 4U) + n64_rd_f32(ctx, b + 4U));
        n64_wr_f32(ctx, dst + 8U, n64_rd_f32(ctx, a + 8U) + n64_rd_f32(ctx, b + 8U));
    }
}

void N64Abi_VecSub(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 a = ctx->r[5];
    u32 b = ctx->r[6];

    if (dst != 0U && a != 0U && b != 0U) {
        n64_wr_f32(ctx, dst + 0U, n64_rd_f32(ctx, a + 0U) - n64_rd_f32(ctx, b + 0U));
        n64_wr_f32(ctx, dst + 4U, n64_rd_f32(ctx, a + 4U) - n64_rd_f32(ctx, b + 4U));
        n64_wr_f32(ctx, dst + 8U, n64_rd_f32(ctx, a + 8U) - n64_rd_f32(ctx, b + 8U));
    }
}

void N64Abi_VecNormalize(N64CpuCtx *ctx)
{
    u32 v = ctx->r[4];
    f32 x, y, z, len;

    if (v == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    y = n64_rd_f32(ctx, v + 4U);
    z = n64_rd_f32(ctx, v + 8U);
    len = (f32)sqrt((double)(x * x + y * y + z * z));
    if (len == 0.0f) {
        ctx->r[2] = 0U;
        return;
    }
    n64_wr_f32(ctx, v + 0U, x / len);
    n64_wr_f32(ctx, v + 4U, y / len);
    n64_wr_f32(ctx, v + 8U, z / len);
    ctx->r[2] = 1U;
}

void N64Abi_VecLength(N64CpuCtx *ctx)
{
    u32 v = ctx->r[4];
    f32 x, y, z;

    if (v == 0U) {
        n64_set_f32(ctx, 0, 0.0f);
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    y = n64_rd_f32(ctx, v + 4U);
    z = n64_rd_f32(ctx, v + 8U);
    n64_set_f32(ctx, 0, (f32)sqrt((double)(x * x + y * y + z * z)));
}

void N64Abi_VecDot(N64CpuCtx *ctx)
{
    u32 a = ctx->r[4];
    u32 b = ctx->r[5];
    f32 dot = 0.0f;

    if (a != 0U && b != 0U) {
        dot = n64_rd_f32(ctx, a + 0U) * n64_rd_f32(ctx, b + 0U)
            + n64_rd_f32(ctx, a + 4U) * n64_rd_f32(ctx, b + 4U)
            + n64_rd_f32(ctx, a + 8U) * n64_rd_f32(ctx, b + 8U);
    }
    n64_set_f32(ctx, 0, dot);
}

void N64Abi_Vec2NormDot(N64CpuCtx *ctx)
{
    f32 ax = n64_get_f32(ctx, 12);
    f32 az = n64_get_f32(ctx, 14);
    f32 bx = n64_bits_to_f32(ctx->r[6]);
    f32 bz = n64_bits_to_f32(ctx->r[7]);
    f32 alen = (f32)sqrt((double)(ax * ax + az * az));
    f32 blen = (f32)sqrt((double)(bx * bx + bz * bz));
    f32 dot = 0.0f;

    if (alen > 0.0f && blen > 0.0f) {
        dot = (ax / alen) * (bx / blen) + (az / alen) * (bz / blen);
    }
    n64_set_f32(ctx, 0, dot);
}

void N64Abi_guTranslateF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    s32 i;

    if (mf == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        n64_wr_f32(ctx, mf + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
    }
    n64_wr32(ctx, mf + 0x30U, ctx->r[5]);
    n64_wr32(ctx, mf + 0x34U, ctx->r[6]);
    n64_wr32(ctx, mf + 0x38U, ctx->r[7]);
}

void N64Abi_guRotateRPYF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 r = n64_bits_to_f32(ctx->r[5]);
    f32 p = n64_bits_to_f32(ctx->r[6]);
    f32 y = n64_bits_to_f32(ctx->r[7]);
    f32 sr, cr, sp, cp, sy, cy;
    f32 m[16];
    s32 i;

    if (mf == 0U) {
        return;
    }
    sr = N64Sind(r);
    cr = N64Cosd(r);
    sp = N64Sind(p);
    cp = N64Cosd(p);
    sy = N64Sind(y);
    cy = N64Cosd(y);

    m[0] = cp * cy;
    m[1] = cp * sy;
    m[2] = -sp;
    m[3] = 0.0f;
    m[4] = sr * sp * cy - cr * sy;
    m[5] = sr * sp * sy + cr * cy;
    m[6] = sr * cp;
    m[7] = 0.0f;
    m[8] = cr * sp * cy + sr * sy;
    m[9] = cr * sp * sy - sr * cy;
    m[10] = cr * cp;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;

    for (i = 0; i < 16; i++) {
        n64_wr_f32(ctx, mf + (u32)(i * 4), m[i]);
    }
}

void N64Abi_guRotateF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 a = n64_bits_to_f32(ctx->r[5]);
    f32 x = n64_bits_to_f32(ctx->r[6]);
    f32 y = n64_bits_to_f32(ctx->r[7]);
    f32 z = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 len;
    f32 s, c, t;
    f32 m[16];
    s32 i;

    if (mf == 0U) {
        return;
    }
    len = (f32)sqrt((double)(x * x + y * y + z * z));
    if (len == 0.0f) {
        for (i = 0; i < 16; i++) {
            n64_wr_f32(ctx, mf + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
        }
        return;
    }
    x /= len;
    y /= len;
    z /= len;
    s = N64Sind(a);
    c = N64Cosd(a);
    t = 1.0f - c;

    m[0] = t * x * x + c;
    m[1] = t * x * y + z * s;
    m[2] = t * x * z - y * s;
    m[3] = 0.0f;
    m[4] = t * x * y - z * s;
    m[5] = t * y * y + c;
    m[6] = t * y * z + x * s;
    m[7] = 0.0f;
    m[8] = t * x * z + y * s;
    m[9] = t * y * z - x * s;
    m[10] = t * z * z + c;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;

    for (i = 0; i < 16; i++) {
        n64_wr_f32(ctx, mf + (u32)(i * 4), m[i]);
    }
}

void N64Abi_guMtxCatF(N64CpuCtx *ctx)
{
    u32 m_addr = ctx->r[4];
    u32 n_addr = ctx->r[5];
    u32 r_addr = ctx->r[6];
    f32 a[4][4];
    f32 b[4][4];
    f32 out[4][4];
    s32 i, j, k;

    if (m_addr == 0U || n_addr == 0U || r_addr == 0U) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            a[i][j] = n64_rd_f32(ctx, m_addr + (u32)((i * 4 + j) * 4));
            b[i][j] = n64_rd_f32(ctx, n_addr + (u32)((i * 4 + j) * 4));
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            for (k = 0; k < 4; k++) {
                sum += a[i][k] * b[k][j];
            }
            out[i][j] = sum;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            n64_wr_f32(ctx, r_addr + (u32)((i * 4 + j) * 4), out[i][j]);
        }
    }
}

static void n64_abi_rd_fixed_mtx(N64CpuCtx *ctx, u32 mtx_vaddr, f32 mf[4][4])
{
    s32 i, j, idx;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            u32 hi, lo;
            s32 fixed;
            idx = i * 4 + j;
            hi = n64_rd16u(ctx, mtx_vaddr + (u32)(idx * 2));
            lo = n64_rd16u(ctx, mtx_vaddr + 32U + (u32)(idx * 2));
            fixed = (s32)((hi << 16) | lo);
            mf[i][j] = (f32)fixed / 65536.0f;
        }
    }
}

void N64Abi_guMtxL2F(N64CpuCtx *ctx)
{
    u32 mf_addr = ctx->r[4];
    u32 m_addr = ctx->r[5];
    f32 mf[4][4];
    s32 i, j;

    if (mf_addr == 0U || m_addr == 0U) {
        return;
    }
    n64_abi_rd_fixed_mtx(ctx, m_addr, mf);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            n64_wr_f32(ctx, mf_addr + (u32)((i * 4 + j) * 4), mf[i][j]);
        }
    }
}

void N64Abi_guMtxF2L(N64CpuCtx *ctx)
{
    u32 mf_addr = ctx->r[4];
    u32 m_addr = ctx->r[5];
    f32 mf[4][4];
    s32 i, j;

    if (mf_addr == 0U || m_addr == 0U) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            mf[i][j] = n64_rd_f32(ctx, mf_addr + (u32)((i * 4 + j) * 4));
        }
    }
    n64_abi_wr_fixed_mtx(ctx, m_addr, mf);
}

void N64Abi_guTranslate(N64CpuCtx *ctx)
{
    u32 m_addr = ctx->r[4];
    f32 mf[4][4];
    s32 i, j;

    if (m_addr == 0U) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            mf[i][j] = (i == j) ? 1.0f : 0.0f;
        }
    }
    mf[3][0] = n64_bits_to_f32(ctx->r[5]);
    mf[3][1] = n64_bits_to_f32(ctx->r[6]);
    mf[3][2] = n64_bits_to_f32(ctx->r[7]);
    n64_abi_wr_fixed_mtx(ctx, m_addr, mf);
}

void N64Abi_guMtxCatL(N64CpuCtx *ctx)
{
    u32 m_addr = ctx->r[4];
    u32 n_addr = ctx->r[5];
    u32 r_addr = ctx->r[6];
    f32 a[4][4];
    f32 b[4][4];
    f32 out[4][4];
    s32 i, j, k;

    if (m_addr == 0U || n_addr == 0U || r_addr == 0U) {
        return;
    }
    n64_abi_rd_fixed_mtx(ctx, m_addr, a);
    n64_abi_rd_fixed_mtx(ctx, n_addr, b);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            for (k = 0; k < 4; k++) {
                sum += a[i][k] * b[k][j];
            }
            out[i][j] = sum;
        }
    }
    n64_abi_wr_fixed_mtx(ctx, r_addr, out);
}

void N64Abi_guLookAtF(N64CpuCtx *ctx)
{
    u32 mf_addr = ctx->r[4];
    f32 xEye = n64_bits_to_f32(ctx->r[5]);
    f32 yEye = n64_bits_to_f32(ctx->r[6]);
    f32 zEye = n64_bits_to_f32(ctx->r[7]);
    f32 xAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 yAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 zAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 6));
    f32 xUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 7));
    f32 yUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 8));
    f32 zUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 9));
    f32 mf[4][4];
    s32 i, j;

    if (mf_addr == 0U) {
        return;
    }
    n64_abi_build_lookat_f(mf, xEye, yEye, zEye, xAt, yAt, zAt, xUp, yUp, zUp);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            n64_wr_f32(ctx, mf_addr + (u32)((i * 4 + j) * 4), mf[i][j]);
        }
    }
}

void N64Abi_guLookAt(N64CpuCtx *ctx)
{
    u32 m_addr = ctx->r[4];
    f32 xEye = n64_bits_to_f32(ctx->r[5]);
    f32 yEye = n64_bits_to_f32(ctx->r[6]);
    f32 zEye = n64_bits_to_f32(ctx->r[7]);
    f32 xAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 yAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 zAt = n64_bits_to_f32(N64AbiArgStack32(ctx, 6));
    f32 xUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 7));
    f32 yUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 8));
    f32 zUp = n64_bits_to_f32(N64AbiArgStack32(ctx, 9));
    f32 mf[4][4];

    if (m_addr == 0U) {
        return;
    }
    n64_abi_build_lookat_f(mf, xEye, yEye, zEye, xAt, yAt, zAt, xUp, yUp, zUp);
    n64_abi_wr_fixed_mtx(ctx, m_addr, mf);
}

void N64Abi_MtxCopyF(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 src = ctx->r[5];
    u32 i;

    if (dst == 0U || src == 0U) {
        return;
    }
    for (i = 0U; i < 16U; i++) {
        n64_wr32(ctx, dst + i * 4U, n64_rd32(ctx, src + i * 4U));
    }
}

void N64Abi_memset(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u8 val = (u8)(ctx->r[5] & 0xFFU);
    u32 len = ctx->r[6];
    u32 i;

    for (i = 0U; i < len; i++) {
        n64_wr8(ctx, dst + i, val);
    }
    ctx->r[2] = dst;
}

void N64Abi_bzero(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 len = ctx->r[5];
    u32 i;

    for (i = 0U; i < len; i++) {
        n64_wr8(ctx, dst + i, 0U);
    }
}

void N64Abi_memcpy(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 src = ctx->r[5];
    u32 len = ctx->r[6];
    u32 i;

    for (i = 0U; i < len; i++) {
        n64_wr8(ctx, dst + i, n64_rd8u(ctx, src + i));
    }
    ctx->r[2] = dst;
}

void N64Abi_bcopy(N64CpuCtx *ctx)
{
    /* BSD bcopy(src, dst, len) handles overlap safely */
    u32 src = ctx->r[4];
    u32 dst = ctx->r[5];
    u32 len = ctx->r[6];
    u32 i;

    if (dst > src && dst < (src + len)) {
        for (i = len; i > 0U; i--) {
            n64_wr8(ctx, dst + i - 1U, n64_rd8u(ctx, src + i - 1U));
        }
    } else {
        for (i = 0U; i < len; i++) {
            n64_wr8(ctx, dst + i, n64_rd8u(ctx, src + i));
        }
    }
}

void N64Abi_strlen(N64CpuCtx *ctx)
{
    u32 s = ctx->r[4];
    u32 len = 0U;

    while (s != 0U && n64_rd8u(ctx, s + len) != 0U && len < 4096U) {
        len++;
    }
    ctx->r[2] = len;
}

void N64Abi_strcpy(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 src = ctx->r[5];
    u32 i = 0U;

    while (dst != 0U && src != 0U && i < 4096U) {
        u8 c = (u8)n64_rd8u(ctx, src + i);
        n64_wr8(ctx, dst + i, c);
        if (c == 0U) {
            break;
        }
        i++;
    }
    ctx->r[2] = dst;
}

void N64Abi_strcmp(N64CpuCtx *ctx)
{
    u32 s1 = ctx->r[4];
    u32 s2 = ctx->r[5];
    u32 i = 0U;

    if (s1 == s2) {
        ctx->r[2] = 0U;
        return;
    }
    if (s1 == 0U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    if (s2 == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    while (i < 4096U) {
        u8 c1 = (u8)n64_rd8u(ctx, s1 + i);
        u8 c2 = (u8)n64_rd8u(ctx, s2 + i);
        if (c1 != c2 || c1 == 0U) {
            ctx->r[2] = (u32)(s32)((s32)c1 - (s32)c2);
            return;
        }
        i++;
    }
    ctx->r[2] = 0U;
}

void N64Abi_sprintf(N64CpuCtx *ctx)
{
    /* Safe N64 sprintf handling %d, %u, %x, %X, %0Nd, %s, %c, %% */
    u32 dst = ctx->r[4];
    u32 fmt = ctx->r[5];
    u32 arg_idx = 0U;
    u32 out_len = 0U;
    u32 fi = 0U;
    char tmp[32];

    if (dst == 0U || fmt == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    while (out_len < 250U) {
        u8 c = (u8)n64_rd8u(ctx, fmt + fi);
        fi++;
        if (c == 0U) {
            break;
        }
        if (c != '%') {
            n64_wr8(ctx, dst + out_len, c);
            out_len++;
            continue;
        }
        {
            char spec_buf[16];
            s32 si = 0;
            u32 val;
            s32 n;
            s32 k;

            spec_buf[si++] = '%';
            while (si < 12) {
                u8 sc = (u8)n64_rd8u(ctx, fmt + fi);
                fi++;
                if (sc == 0U) {
                    break;
                }
                spec_buf[si++] = (char)sc;
                if (sc == '%' || sc == 'd' || sc == 'i' || sc == 'u' ||
                    sc == 'x' || sc == 'X' || sc == 's' || sc == 'c') {
                    break;
                }
            }
            spec_buf[si] = '\0';
            if (si >= 2 && spec_buf[si - 1] == '%') {
                n64_wr8(ctx, dst + out_len, '%');
                out_len++;
                continue;
            }
            if (arg_idx == 0U) {
                val = ctx->r[6];
            } else if (arg_idx == 1U) {
                val = ctx->r[7];
            } else {
                val = N64AbiArgStack32(ctx, (s32)(arg_idx + 2U));
            }
            arg_idx++;
            if (spec_buf[si - 1] == 's') {
                u32 si2 = 0U;
                while (val != 0U && out_len < 250U) {
                    u8 ch = (u8)n64_rd8u(ctx, val + si2);
                    if (ch == 0U) {
                        break;
                    }
                    n64_wr8(ctx, dst + out_len, ch);
                    out_len++;
                    si2++;
                }
            } else {
                n = sprintf(tmp, spec_buf, (int)val);
                for (k = 0; k < n && out_len < 250U; k++) {
                    n64_wr8(ctx, dst + out_len, (u8)tmp[k]);
                    out_len++;
                }
            }
        }
    }
    n64_wr8(ctx, dst + out_len, 0U);
    ctx->r[2] = out_len;
}

void N64Abi_osVirtualToPhysical(N64CpuCtx *ctx)
{
    /* Preserve virtual N64 address bits so GBI translator resolves it cleanly */
    ctx->r[2] = ctx->r[4];
}

void N64Abi_osGetTime(N64CpuCtx *ctx)
{
    u32 t = OSGetTick();

    ctx->r[2] = 0U;
    ctx->r[3] = t;
}

void N64Abi_osGetCount(N64CpuCtx *ctx)
{
    ctx->r[2] = OSGetTick();
}

void N64Abi_osSyncPrintf(N64CpuCtx *ctx)
{
    (void)ctx;
}

/* =========================================================================
 * Extended Matrix, Vector & MP1/MP2 Shared Player Tick Shims
 * ========================================================================= */
void N64Abi_VecCross(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 a = ctx->r[5];
    u32 b = ctx->r[6];
    f32 ax, ay, az, bx, by, bz;

    if (dst == 0U || a == 0U || b == 0U) {
        return;
    }
    ax = n64_rd_f32(ctx, a + 0U);
    ay = n64_rd_f32(ctx, a + 4U);
    az = n64_rd_f32(ctx, a + 8U);
    bx = n64_rd_f32(ctx, b + 0U);
    by = n64_rd_f32(ctx, b + 4U);
    bz = n64_rd_f32(ctx, b + 8U);
    n64_wr_f32(ctx, dst + 0U, ay * bz - az * by);
    n64_wr_f32(ctx, dst + 4U, az * bx - ax * bz);
    n64_wr_f32(ctx, dst + 8U, ax * by - ay * bx);
}

/* MP2 0x800B3240: VecScale(Vec *dst, f32 s, const Vec *src) */
void N64Abi_VecScale(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    f32 s = n64_bits_to_f32(ctx->r[5]);
    u32 src = ctx->r[6];

    if (dst == 0U || src == 0U) {
        return;
    }
    n64_wr_f32(ctx, dst + 0U, s * n64_rd_f32(ctx, src + 0U));
    n64_wr_f32(ctx, dst + 4U, s * n64_rd_f32(ctx, src + 4U));
    n64_wr_f32(ctx, dst + 8U, s * n64_rd_f32(ctx, src + 8U));
}

/* MP2 0x800B34B0: VecDist(const Vec *a, const Vec *b) -> f32 */
void N64Abi_VecDist(N64CpuCtx *ctx)
{
    u32 a = ctx->r[4];
    u32 b = ctx->r[5];
    f32 dx, dy, dz;

    if (a == 0U || b == 0U) {
        n64_set_f32(ctx, 0, 0.0f);
        return;
    }
    dx = n64_rd_f32(ctx, a + 0U) - n64_rd_f32(ctx, b + 0U);
    dy = n64_rd_f32(ctx, a + 4U) - n64_rd_f32(ctx, b + 4U);
    dz = n64_rd_f32(ctx, a + 8U) - n64_rd_f32(ctx, b + 8U);
    n64_set_f32(ctx, 0, (f32)sqrt((double)(dx * dx + dy * dy + dz * dz)));
}

/* MP3 0x8008EA20: logf(f32 x) -> f32 */
void N64Abi_logf(N64CpuCtx *ctx)
{
    f32 x = n64_get_f32(ctx, 12);
    s32 e = 0;
    double m, t, t2, res;

    if (x <= 0.0f) {
        n64_set_f32(ctx, 0, -1e30f);
        return;
    }
    m = (double)x;
    while (m >= 1.4142135623730951) {
        m *= 0.5;
        e++;
    }
    while (m < 0.7071067811865476) {
        m *= 2.0;
        e--;
    }
    t = (m - 1.0) / (m + 1.0);
    t2 = t * t;
    res = 2.0 * t * (1.0 + t2 * (1.0 / 3.0 + t2 * (1.0 / 5.0 + t2 * (1.0 / 7.0 + t2 * (1.0 / 9.0)))));
    res += (double)e * 0.6931471805599453;
    n64_set_f32(ctx, 0, (f32)res);
}

static s32 n64_mtx_inv_3x3(const f32 src[4][4], f32 dst[4][4])
{
    f32 c00, c10, c20, det, inv_det;

    c00 = src[1][1] * src[2][2] - src[1][2] * src[2][1];
    c10 = src[1][2] * src[2][0] - src[1][0] * src[2][2];
    c20 = src[1][0] * src[2][1] - src[1][1] * src[2][0];
    det = c00 * src[0][0] + c10 * src[0][1] + c20 * src[0][2];
    if (det == 0.0f) {
        return 0;
    }
    inv_det = 1.0f / det;
    dst[0][0] = c00 * inv_det;
    dst[1][0] = c10 * inv_det;
    dst[2][0] = c20 * inv_det;
    dst[0][1] = (src[0][2] * src[2][1] - src[0][1] * src[2][2]) * inv_det;
    dst[0][2] = (src[0][1] * src[1][2] - src[0][2] * src[1][1]) * inv_det;
    dst[1][1] = (src[0][0] * src[2][2] - src[0][2] * src[2][0]) * inv_det;
    dst[1][2] = (src[0][2] * src[1][0] - src[0][0] * src[1][2]) * inv_det;
    dst[2][1] = (src[0][1] * src[2][0] - src[0][0] * src[2][1]) * inv_det;
    dst[2][2] = (src[0][0] * src[1][1] - src[0][1] * src[1][0]) * inv_det;
    dst[0][3] = 0.0f;
    dst[1][3] = 0.0f;
    dst[2][3] = 0.0f;
    dst[3][0] = 0.0f;
    dst[3][1] = 0.0f;
    dst[3][2] = 0.0f;
    dst[3][3] = 1.0f;
    return 1;
}

/* MP1 0x8002292C: MtxInv3x3F(MtxF *src, MtxF *dst) -> 1/0 */
void N64Abi_MtxInv3x3F(N64CpuCtx *ctx)
{
    u32 s_addr = ctx->r[4];
    u32 d_addr = ctx->r[5];
    f32 src[4][4];
    f32 dst[4][4];
    s32 i, j;

    if (s_addr == 0U || d_addr == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            src[i][j] = n64_rd_f32(ctx, s_addr + (u32)((i * 4 + j) * 4));
        }
    }
    if (!n64_mtx_inv_3x3(src, dst)) {
        ctx->r[2] = 0U;
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            n64_wr_f32(ctx, d_addr + (u32)((i * 4 + j) * 4), dst[i][j]);
        }
    }
    ctx->r[2] = 1U;
}

/* MP1 0x80022AD0: MtxInvCatF(MtxF *src, MtxF *dst) -> 1/0 */
void N64Abi_MtxInvCatF(N64CpuCtx *ctx)
{
    u32 s_addr = ctx->r[4];
    u32 d_addr = ctx->r[5];
    f32 src[4][4];
    f32 inv[4][4];
    f32 out[4][4];
    s32 i, j, k;

    if (s_addr == 0U || d_addr == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            src[i][j] = n64_rd_f32(ctx, s_addr + (u32)((i * 4 + j) * 4));
        }
    }
    if (!n64_mtx_inv_3x3(src, inv)) {
        for (i = 0; i < 16; i++) {
            n64_wr_f32(ctx, d_addr + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
        }
        ctx->r[2] = 0U;
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            for (k = 0; k < 4; k++) {
                sum += inv[i][k] * src[k][j];
            }
            out[i][j] = sum;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            n64_wr_f32(ctx, d_addr + (u32)((i * 4 + j) * 4), out[i][j]);
        }
    }
    ctx->r[2] = 1U;
}

void N64Abi_guMtxIdentF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    s32 i;

    if (mf == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        n64_wr_f32(ctx, mf + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
    }
}

void N64Abi_MtxTransF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 tx = n64_bits_to_f32(ctx->r[5]);
    f32 ty = n64_bits_to_f32(ctx->r[6]);
    f32 tz = n64_bits_to_f32(ctx->r[7]);
    s32 j;

    if (mf == 0U) {
        return;
    }
    for (j = 0; j < 4; j++) {
        f32 v = n64_rd_f32(ctx, mf + (u32)((12 + j) * 4))
            + tx * n64_rd_f32(ctx, mf + (u32)((0 + j) * 4))
            + ty * n64_rd_f32(ctx, mf + (u32)((4 + j) * 4))
            + tz * n64_rd_f32(ctx, mf + (u32)((8 + j) * 4));
        n64_wr_f32(ctx, mf + (u32)((12 + j) * 4), v);
    }
}

void N64Abi_MtxScaleF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 sx = n64_bits_to_f32(ctx->r[5]);
    f32 sy = n64_bits_to_f32(ctx->r[6]);
    f32 sz = n64_bits_to_f32(ctx->r[7]);
    s32 j;

    if (mf == 0U) {
        return;
    }
    for (j = 0; j < 4; j++) {
        n64_wr_f32(ctx, mf + (u32)((0 + j) * 4), n64_rd_f32(ctx, mf + (u32)((0 + j) * 4)) * sx);
        n64_wr_f32(ctx, mf + (u32)((4 + j) * 4), n64_rd_f32(ctx, mf + (u32)((4 + j) * 4)) * sy);
        n64_wr_f32(ctx, mf + (u32)((8 + j) * 4), n64_rd_f32(ctx, mf + (u32)((8 + j) * 4)) * sz);
    }
}

void N64Abi_MtxRotRPYF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 r = n64_bits_to_f32(ctx->r[5]);
    f32 p = n64_bits_to_f32(ctx->r[6]);
    f32 y = n64_bits_to_f32(ctx->r[7]);
    f32 sr, cr, sp, cp, sy, cy;
    f32 rot[3][3];
    f32 src[3][4];
    s32 i, j;

    if (mf == 0U) {
        return;
    }
    sr = N64Sind(r);
    cr = N64Cosd(r);
    sp = N64Sind(p);
    cp = N64Cosd(p);
    sy = N64Sind(y);
    cy = N64Cosd(y);

    rot[0][0] = cp * cy;
    rot[0][1] = cp * sy;
    rot[0][2] = -sp;
    rot[1][0] = sr * sp * cy - cr * sy;
    rot[1][1] = sr * sp * sy + cr * cy;
    rot[1][2] = sr * cp;
    rot[2][0] = cr * sp * cy + sr * sy;
    rot[2][1] = cr * sp * sy - sr * cy;
    rot[2][2] = cr * cp;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            src[i][j] = n64_rd_f32(ctx, mf + (u32)((i * 4 + j) * 4));
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            f32 v = rot[i][0] * src[0][j] + rot[i][1] * src[1][j] + rot[i][2] * src[2][j];
            n64_wr_f32(ctx, mf + (u32)((i * 4 + j) * 4), v);
        }
    }
}

void N64Abi_MtxRotXF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 deg = n64_bits_to_f32(ctx->r[5]);
    f32 s, c;
    s32 j;

    if (mf == 0U) {
        return;
    }
    s = N64Sind(deg);
    c = N64Cosd(deg);
    for (j = 0; j < 4; j++) {
        f32 r1 = n64_rd_f32(ctx, mf + (u32)((4 + j) * 4));
        f32 r2 = n64_rd_f32(ctx, mf + (u32)((8 + j) * 4));
        n64_wr_f32(ctx, mf + (u32)((4 + j) * 4), c * r1 + s * r2);
        n64_wr_f32(ctx, mf + (u32)((8 + j) * 4), -s * r1 + c * r2);
    }
}

void N64Abi_MtxRotYF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 deg = n64_bits_to_f32(ctx->r[5]);
    f32 s, c;
    s32 j;

    if (mf == 0U) {
        return;
    }
    s = N64Sind(deg);
    c = N64Cosd(deg);
    for (j = 0; j < 4; j++) {
        f32 r0 = n64_rd_f32(ctx, mf + (u32)((0 + j) * 4));
        f32 r2 = n64_rd_f32(ctx, mf + (u32)((8 + j) * 4));
        n64_wr_f32(ctx, mf + (u32)((0 + j) * 4), c * r0 - s * r2);
        n64_wr_f32(ctx, mf + (u32)((8 + j) * 4), s * r0 + c * r2);
    }
}

typedef struct n64_abi_pl_phys {
    f32 vy;
    f32 kvx;
    f32 kvz;
    f32 prev_floor_y;
    u16 prev_btn_down;
    u8 action;     /* 0=normal, 1=punch, 2=kick, 3=gp_dive, 4=gp_land, 5=stun */
    u8 hit_done;
    u8 hitstop;
    s16 action_timer;
    s8 ground_stage;
} N64AbiPlPhys;

static N64AbiPlPhys n64AbiPlPhys[4];

static s32 n64_abi_player_has_mot(N64CpuCtx *ctx, const N64AbiObj *pslot, u32 state)
{
    if (pslot == NULL || state >= N64_PLAYER_MOT_MAX) {
        return 0;
    }
    if (pslot->custom_mot[state] >= 0) {
        return 1;
    }
    if (pslot->motion_vaddr != 0U && state < pslot->mtncnt &&
        n64_rd16u(ctx, pslot->motion_vaddr + state * 2U) != 0xFFFFU) {
        return 1;
    }
    return 0;
}

static void n64_abi_mp2_sync_facing_mtx(N64CpuCtx *ctx, N64AbiState *st, u32 obj_vaddr, f32 yaw)
{
    u32 mdl_arr;
    s16 hmf_id;
    u32 base;
    u32 mtx_off = (st->game == N64_GAME_MP1) ? 0x7CU : 0x74U;
    f32 s, c;

    if (st->hmf_pool_vaddr == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_arr);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    s = N64Sind(yaw);
    c = N64Cosd(yaw);
    n64_wr_f32(ctx, base + mtx_off + 0x00U, c);
    n64_wr_f32(ctx, base + mtx_off + 0x04U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x08U, -s);
    n64_wr_f32(ctx, base + mtx_off + 0x0CU, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x10U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x14U, 1.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x18U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x1CU, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x20U, s);
    n64_wr_f32(ctx, base + mtx_off + 0x24U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x28U, c);
    n64_wr_f32(ctx, base + mtx_off + 0x2CU, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x30U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x34U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x38U, 0.0f);
    n64_wr_f32(ctx, base + mtx_off + 0x3CU, 1.0f);
    n64_wr_f32(ctx, obj_vaddr + 0x28U, 0.0f);
}

static s32 n64_abi_mp2_apply_hit(N64CpuCtx *ctx, N64AbiState *st, s32 attacker,
    f32 ax, f32 ay, f32 az, f32 yaw, f32 reach, f32 knock, f32 up_vy, s16 stun_fr,
    s32 omni, u32 stun_mot)
{
    const N64AbiLayout *lay = st->layout;
    f32 fx = N64Sind(yaw);
    f32 fz = N64Cosd(yaw);
    s32 j;
    s32 hit_cnt = 0;

    if (lay == NULL || lay->player_objs_addr == 0U) {
        return 0;
    }
    for (j = 0; j < 4; j++) {
        u32 oobj;
        u32 owork;
        f32 ox, oy, oz, dx, dz, dist, dir_x, dir_z;
        u32 hit_mot = stun_mot;
        if (j == attacker) {
            continue;
        }
        oobj = n64_rd32(ctx, lay->player_objs_addr + (u32)(j * 4));
        if (oobj == 0U) {
            continue;
        }
        owork = n64_rd32(ctx, oobj + lay->om_data_off);
        if (owork == 0U || (n64_rd16u(ctx, owork + 0x50U) & 0x0407U) != 0U) {
            continue;
        }
        ox = n64_rd_f32(ctx, oobj + 0x18U);
        oy = n64_rd_f32(ctx, oobj + 0x1CU);
        oz = n64_rd_f32(ctx, oobj + 0x20U);
        if (oy - ay > 90.0f || ay - oy > 90.0f) {
            continue;
        }
        dx = ox - ax;
        dz = oz - az;
        dist = (f32)sqrt((double)(dx * dx + dz * dz));
        if (dist > reach) {
            continue;
        }
        if (!omni && dist > 1.0f) {
            f32 dot = (dx * fx + dz * fz) / dist;
            if (dot < 0.05f) {
                continue;
            }
        }
        if (dist > 0.5f) {
            dir_x = dx / dist;
            dir_z = dz / dist;
        } else {
            dir_x = fx;
            dir_z = fz;
        }
        n64AbiPlPhys[j].kvx = dir_x * knock;
        n64AbiPlPhys[j].kvz = dir_z * knock;
        if (up_vy > 0.0f && n64AbiPlPhys[j].vy < up_vy) {
            n64AbiPlPhys[j].vy = up_vy;
        }
        n64AbiPlPhys[j].action = 5U;
        n64AbiPlPhys[j].action_timer = stun_fr;
        n64AbiPlPhys[j].hit_done = 0U;
        n64AbiPlPhys[j].hitstop = 3U;
        if (!omni) {
            f32 tyaw = n64_rd_f32(ctx, owork + 0x3CU);
            f32 tdot = N64Sind(tyaw) * dir_x + N64Cosd(tyaw) * dir_z;
            hit_mot = (tdot > 0.0f) ? 0x1FU : 0x1EU;
        }
        {
            u32 sr4 = ctx->r[4];
            u32 sr5 = ctx->r[5];
            ctx->r[4] = oobj;
            ctx->r[5] = hit_mot;
            N64Abi_PlayerMotionSet(ctx);
            ctx->r[4] = sr4;
            ctx->r[5] = sr5;
        }
        {
            s16 vchr = GWPlayerCfg[j].character;
            HuVecF hitPos;
            HuVecF hitRot;
            hitPos.x = (ax + ox) * 0.5f;
            hitPos.y = (ay + oy) * 0.5f + 50.0f;
            hitPos.z = (az + oz) * 0.5f;
            hitRot.x = 0.0f;
            hitRot.y = yaw;
            hitRot.z = 0.0f;
            CharEffectHitCreate(HU3D_CAM0, &hitPos, &hitRot);
            if (N64FXPlay(0x38) < 0) {
                CharFXPlay(vchr, 0x119);
            }
            CharFXPlay(vchr, (omni || knock >= 26.0f) ? 0x123 : 0x122);
            if (!GWPlayerCfg[j].iscom) {
                omVibrate(j, (omni || knock >= 26.0f) ? 16 : 14, 4, 2);
            }
        }
        hit_cnt++;
    }
    if (hit_cnt > 0) {
        n64AbiPlPhys[attacker].hitstop = 2U;
        if (!GWPlayerCfg[attacker].iscom) {
            omVibrate(attacker, 6, 4, 2);
        }
    }
    return hit_cnt;
}

/* Shared player movement, gravity, jumping, combat, stage collision, and shadow tick for MP1/MP2 */
void N64Abi_PlayerTickCommon(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay;
    u32 obj_vaddr = ctx->r[4];
    u32 work_vaddr;
    u32 cb0;
    u32 cb1;
    u32 cb20;
    u16 status;
    s8 pad;
    f32 px, py, pz, py_prev;
    s32 can_ctrl;
    s32 p_idx = -1;
    s32 on_ground;
    N64AbiObj *pslot;
    N64AbiPlPhys *phys;

    if (obj_vaddr == 0U || !st->initialized || st->layout == NULL) {
        return;
    }
    if (N64FrameCount <= 1) {
        s32 k;
        memset(n64AbiPlPhys, 0, sizeof(n64AbiPlPhys));
        for (k = 0; k < 4; k++) {
            n64AbiPlPhys[k].ground_stage = -1;
        }
    }
    lay = st->layout;
    work_vaddr = n64_rd32(ctx, obj_vaddr + lay->om_data_off);
    if (work_vaddr == 0U) {
        return;
    }
    if (lay->player_pause_addr != 0U && n64_rd16u(ctx, lay->player_pause_addr) != 0U) {
        return;
    }
    pslot = n64_abi_find_obj(st, obj_vaddr);
    if (pslot != NULL && pslot->player_idx >= 0 && pslot->player_idx < 4) {
        p_idx = pslot->player_idx;
    }
    pad = (s8)n64_rd8s(ctx, work_vaddr + ((st->game == N64_GAME_MP1) ? 0x56U : 0x57U));
    if (p_idx < 0 && st->game == N64_GAME_MP2) {
        s32 pw_p = (s32)n64_rd8u(ctx, work_vaddr + 0x56U);
        if (pw_p >= 0 && pw_p < 4) {
            p_idx = pw_p;
        }
    }
    if (p_idx < 0 && pad >= 0 && pad < 4) {
        p_idx = (s32)pad;
    }
    if (p_idx < 0 || p_idx >= 4) {
        p_idx = 0;
    }
    phys = &n64AbiPlPhys[p_idx];
    if (phys->hitstop > 0U) {
        phys->hitstop--;
        return;
    }

    /* MP2 PlayerWork callback slot 0 (0x104): pre-tick hook (COM AI, custom state) */
    if (st->game == N64_GAME_MP2) {
        cb0 = n64_rd32(ctx, work_vaddr + 0x104U);
        if (cb0 != 0U) {
            n64_invoke(ctx, cb0, obj_vaddr, 0U, 0U, 0U);
        }
    }

    status = (u16)n64_rd16u(ctx, work_vaddr + 0x50U);

    /* MP2 squish timer tick (bits 0..2 set by hazards like Toad in the Box Bowser) */
    if (st->game == N64_GAME_MP2 && (status & 7U) != 0U) {
        u16 sq_t = (u16)(n64_rd16u(ctx, work_vaddr + 0xA8U) + 2U);
        u16 max_t = (status & 2U) ? 0x6AU : 0xA6U;
        n64_wr16(ctx, work_vaddr + 0xA8U, sq_t);
        if (sq_t >= max_t) {
            n64_wr_f32(ctx, obj_vaddr + 0x30U, 1.0f);
            n64_wr_f32(ctx, obj_vaddr + 0x34U, 1.0f);
            n64_wr_f32(ctx, obj_vaddr + 0x38U, 1.0f);
            status = (u16)(status & (u16)(~7U));
            n64_wr16(ctx, work_vaddr + 0x50U, status);
            n64_wr16(ctx, work_vaddr + 0xA8U, 0U);
            if ((n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU) == 0x15U) {
                u32 sr4 = ctx->r[4];
                u32 sr5 = ctx->r[5];
                ctx->r[4] = obj_vaddr;
                ctx->r[5] = 0U;
                N64Abi_PlayerMotionSet(ctx);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
            }
        } else {
            f32 base_s = n64_rd_f32(ctx, work_vaddr + 0xACU);
            f32 sx, sy;
            if (base_s < 0.1f) {
                base_s = 1.0f;
            }
            sx = base_s * ((status & 2U) ? 1.4f : 1.6f);
            sy = (status & 2U) ? 0.6f : 0.1f;
            n64_wr_f32(ctx, obj_vaddr + 0x30U, sx);
            n64_wr_f32(ctx, obj_vaddr + 0x34U, sy);
            n64_wr_f32(ctx, obj_vaddr + 0x38U, sx);
            if (n64_abi_player_has_mot(ctx, pslot, 0x15U)) {
                u32 sr4 = ctx->r[4];
                u32 sr5 = ctx->r[5];
                ctx->r[4] = obj_vaddr;
                ctx->r[5] = 0x15U;
                N64Abi_PlayerMotionSet(ctx);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
            }
        }
    }

    cb20 = (st->game == N64_GAME_MP2) ? n64_rd32(ctx, work_vaddr + 0x154U) : 0U;
    if (st->game == N64_GAME_MP2 && (status & 0x0400U) != 0U && cb20 != 0U) {
        u32 sp_save = ctx->r[29];
        u32 sp_buf = (sp_save - 0x10U) & ~7U;
        u32 ox = n64_rd32(ctx, obj_vaddr + 0x18U);
        u32 oy = n64_rd32(ctx, obj_vaddr + 0x1CU);
        u32 oz = n64_rd32(ctx, obj_vaddr + 0x20U);
        u32 nx, ny, nz;

        ctx->r[29] = sp_buf;
        phys->vy = 0.0f;
        phys->kvx = 0.0f;
        phys->kvz = 0.0f;
        phys->action = 0U;
        phys->action_timer = 0;
        n64_wr32(ctx, sp_buf + 0U, ox);
        n64_wr32(ctx, sp_buf + 4U, oy);
        n64_wr32(ctx, sp_buf + 8U, oz);
        n64_invoke(ctx, cb20, obj_vaddr, sp_buf + 0U, sp_buf + 4U, sp_buf + 8U);
        nx = n64_rd32(ctx, sp_buf + 0U);
        ny = n64_rd32(ctx, sp_buf + 4U);
        nz = n64_rd32(ctx, sp_buf + 8U);
        if (nx != ox) {
            n64_wr32(ctx, obj_vaddr + 0x18U, nx);
        }
        if (ny != oy) {
            n64_wr32(ctx, obj_vaddr + 0x1CU, ny);
        }
        if (nz != oz) {
            n64_wr32(ctx, obj_vaddr + 0x20U, nz);
        }
        if (nx == ox && nz == oz) {
            f32 move_yaw = n64_rd_f32(ctx, work_vaddr + 0x3CU);
            f32 move_spd = n64_rd_f32(ctx, work_vaddr + 0x40U);
            if (move_spd > 0.001f || move_spd < -0.001f) {
                f32 cur_x = n64_rd_f32(ctx, obj_vaddr + 0x18U);
                f32 cur_z = n64_rd_f32(ctx, obj_vaddr + 0x20U);
                cur_x += N64Sind(move_yaw) * move_spd;
                cur_z += N64Cosd(move_yaw) * move_spd;
                n64_wr_f32(ctx, obj_vaddr + 0x18U, cur_x);
                n64_wr_f32(ctx, obj_vaddr + 0x20U, cur_z);
            }
        }
        ctx->r[29] = sp_save;
        n64_abi_mp2_sync_facing_mtx(ctx, st, obj_vaddr, n64_rd_f32(ctx, work_vaddr + 0x3CU));
    } else {
        f32 floor_y = 0.0f;
        s32 has_plat = 0;
        s32 on_plat = 0;
        s32 mp1_mesh_plat = 0;
        u32 mp1_room_sobj = 0U;
        u32 mp1_room_sdata = 0U;
        s32 mp1_room_cnt = 0;
        s32 ground_stage = -1;
        u32 ground_sobj = 0U;
        u32 ground_sdata = 0U;
        u16 ground_sflag = 0U;
        s32 prev_grounded = 0;
        s32 has_circ = 0;
        f32 circ_ox = 0.0f;
        f32 circ_oz = 0.0f;
        f32 circ_lim = 0.0f;
        f32 max_spd = 10.0f;
        f32 jump_vy = 18.0f;
        f32 grav = 1.8f;
        u16 btn_down = 0U;

        px = n64_rd_f32(ctx, obj_vaddr + 0x18U);
        py = n64_rd_f32(ctx, obj_vaddr + 0x1CU);
        pz = n64_rd_f32(ctx, obj_vaddr + 0x20U);
        py_prev = py;
        prev_grounded = (n64_rd8u(ctx, work_vaddr + 0x53U) != 0xFFU && phys->vy <= 0.1f);

        /* Read MP2 / MP1 physics constants (max_spd, jump_vy, grav) */
        if (st->game == N64_GAME_MP2) {
            f32 c_spd = n64_rd_f32(ctx, 0x800BF79CU);
            f32 c_jmp = n64_rd_f32(ctx, 0x800BF7B8U);
            f32 c_grv = n64_rd_f32(ctx, 0x800BF7D4U);
            max_spd = (c_spd >= 4.0f && c_spd <= 25.0f) ? c_spd : 15.0f;
            jump_vy = (c_jmp >= 8.0f && c_jmp <= 35.0f) ? c_jmp : 20.0f;
            grav = (c_grv >= 0.5f && c_grv <= 4.0f) ? c_grv : 1.7f;
        } else if (st->game == N64_GAME_MP1) {
            f32 c_spd = n64_rd_f32(ctx, 0x800B8980U);
            f32 c_jmp = n64_rd_f32(ctx, 0x800B8978U);
            f32 c_grv = n64_rd_f32(ctx, 0x800B8994U);
            if (c_spd < 1.0f || c_spd > 25.0f) {
                c_spd = n64_rd_f32(ctx, 0x800B895CU);
            }
            max_spd = (c_spd >= 1.0f && c_spd <= 25.0f) ? c_spd : 15.0f;
            jump_vy = ((c_jmp >= 8.0f && c_jmp <= 35.0f) ? c_jmp : 20.0f) * 1.25f;
            grav = (c_grv >= 0.5f && c_grv <= 4.0f) ? c_grv : 1.7f;
        }

        /* MP2 stage platform & boundary scan (0x800F8FE0 count, 0x800FC7B0[] up to 64 stages) */
        if (st->game == N64_GAME_MP2) {
            u32 scnt = n64_rd16u(ctx, 0x800F8FE0U);
            u32 si;
            if (scnt > 64U) {
                scnt = 64U;
            }
            for (si = 0U; si < scnt; si++) {
                u32 sobj = n64_rd32(ctx, 0x800FC7B0U + si * 4U);
                u32 sdata;
                u8 sid;
                u16 sflag;
                f32 ox, oy, oz;

                if (sobj == 0U) {
                    continue;
                }
                sdata = n64_rd32(ctx, sobj + 0x50U);
                if (sdata == 0U) {
                    continue;
                }
                sid = (u8)n64_rd8u(ctx, sdata + 0x04U);
                if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                    (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                    continue;
                }
                sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
                if (sflag == 0U) {
                    sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
                }
                ox = n64_rd_f32(ctx, sobj + 0x18U);
                oy = n64_rd_f32(ctx, sobj + 0x1CU);
                oz = n64_rd_f32(ctx, sobj + 0x20U);

                if ((sflag & 0x0010U) != 0U ||
                    ((sflag & 0x0008U) != 0U && ((sflag & 0x0400U) != 0U || (sflag & 0x0200U) != 0U))) {
                    f32 top_off = n64_rd_f32(ctx, sdata + 0x14U);
                    f32 lminx = n64_rd_f32(ctx, sdata + 0xA0U);
                    f32 lminz = n64_rd_f32(ctx, sdata + 0xA4U);
                    f32 lmaxx = n64_rd_f32(ctx, sdata + 0xA8U);
                    f32 lmaxz = n64_rd_f32(ctx, sdata + 0xACU);
                    f32 rx = n64_rd_f32(ctx, sobj + 0x24U);
                    f32 ry = n64_rd_f32(ctx, sobj + 0x28U);
                    f32 rz = n64_rd_f32(ctx, sobj + 0x2CU);
                    f32 lx, lz, top_y;
                    has_plat = 1;
                    if (rx > 0.001f || rx < -0.001f || ry > 0.001f || ry < -0.001f ||
                        rz > 0.001f || rz < -0.001f) {
                        Vec r0, r1, r2;
                        f32 dx = px - ox;
                        f32 dy = py_prev - oy;
                        f32 dz = pz - oz;
                        N64Abi_Mp2StageRpyBasis(rx, ry, rz, &r0, &r1, &r2);
                        lx = dx * r0.x + dy * r0.y + dz * r0.z;
                        lz = dx * r2.x + dy * r2.y + dz * r2.z;
                        if (r1.y > 0.1f) {
                            top_y = oy + (top_off - r1.x * dx - r1.z * dz) / r1.y;
                        } else {
                            top_y = oy + top_off;
                        }
                    } else {
                        lx = px - ox;
                        lz = pz - oz;
                        top_y = oy + top_off;
                    }
                    if (lx >= lminx && lx <= lmaxx && lz >= lminz && lz <= lmaxz &&
                        py_prev >= (top_y - 45.0f)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                } else if ((sflag & 0x0008U) != 0U) {
                    /* Unwalled 0x0008 plane (e.g. m243 Bombs Away): sdata+0x14 is world-space Y */
                    f32 top_y = n64_rd_f32(ctx, sdata + 0x14U);
                    f32 minx = ox + n64_rd_f32(ctx, sdata + 0xA0U);
                    f32 minz = oz + n64_rd_f32(ctx, sdata + 0xA4U);
                    f32 maxx = ox + n64_rd_f32(ctx, sdata + 0xA8U);
                    f32 maxz = oz + n64_rd_f32(ctx, sdata + 0xACU);
                    has_plat = 1;
                    if (px >= minx && px <= maxx && pz >= minz && pz <= maxz &&
                        py_prev >= (top_y - 45.0f)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                } else if ((sflag & 0x0200U) != 0U || sflag == 0U) {
                    /* MP2 polygon-mesh stage (e.g. m246 Hexagon Heat platforms) */
                    u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
                    if (smdl_arr != 0U) {
                        s16 shmf = (s16)n64_rd16s(ctx, smdl_arr);
                        if (shmf >= 0 && shmf < N64_ABI_HMF_MAX && st->hmfs[shmf].used &&
                            st->hmfs[shmf].col_vtx_vaddr != 0U &&
                            st->hmfs[shmf].col_poly_vaddr != 0U &&
                            st->hmfs[shmf].col_poly_cnt > 0U) {
                            u32 cvtx = st->hmfs[shmf].col_vtx_vaddr;
                            u32 cpoly = st->hmfs[shmf].col_poly_vaddr;
                            u32 pcnt = (u32)st->hmfs[shmf].col_poly_cnt;
                            f32 ry = n64_rd_f32(ctx, sobj + 0x28U);
                            f32 dx = px - ox;
                            f32 dz = pz - oz;
                            f32 lx = dx;
                            f32 lz = dz;
                            u32 pi;
                            if (ry > 0.001f || ry < -0.001f) {
                                f32 cr = N64Cosd(-ry);
                                f32 sr = N64Sind(-ry);
                                lx = dx * cr + dz * sr;
                                lz = -dx * sr + dz * cr;
                            }
                            has_plat = 1;
                            for (pi = 0U; pi < pcnt; pi++) {
                                u32 po = cpoly + pi * 8U;
                                s16 i0 = (s16)n64_rd16s(ctx, po + 2U);
                                s16 i1 = (s16)n64_rd16s(ctx, po + 4U);
                                s16 i2 = (s16)n64_rd16s(ctx, po + 6U);
                                f32 x0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 0U);
                                f32 y0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 2U);
                                f32 z0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 4U);
                                f32 x1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 0U);
                                f32 y1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 2U);
                                f32 z1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 4U);
                                f32 x2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 0U);
                                f32 y2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 2U);
                                f32 z2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 4U);
                                f32 denom = (z1 - z2) * (x0 - x2) + (x2 - x1) * (z0 - z2);
                                f32 w0, w1, w2;
                                if (denom > -0.001f && denom < 0.001f) {
                                    continue;
                                }
                                w0 = ((z1 - z2) * (lx - x2) + (x2 - x1) * (lz - z2)) / denom;
                                w1 = ((z2 - z0) * (lx - x2) + (x0 - x2) * (lz - z2)) / denom;
                                w2 = 1.0f - w0 - w1;
                                if (w0 >= -0.002f && w1 >= -0.002f && w2 >= -0.002f) {
                                    f32 top_y = oy + (w0 * y0 + w1 * y1 + w2 * y2);
                                    f32 step_tol = (st->ovl_id == 46) ? 28.0f : 35.0f;
                                    if (py_prev >= (top_y - step_tol)) {
                                        if (!on_plat || top_y > floor_y) {
                                            floor_y = top_y;
                                            ground_stage = (s32)sid;
                                            ground_sobj = sobj;
                                            ground_sdata = sdata;
                                            ground_sflag = sflag;
                                            on_plat = 1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                } else if ((sflag & 0x0002U) != 0U) {
                    /* Infinite floor plane (0x8000BEF8 mask 0x02, e.g. m208 Lava Tile Isle): sdata+0x14 is world-space Y */
                    f32 top_y = n64_rd_f32(ctx, sdata + 0x14U);
                    has_plat = 1;
                    if (py_prev >= (top_y - 45.0f)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                }
                if ((sflag & 0x0020U) != 0U) {
                    f32 rad = n64_rd_f32(ctx, sdata + 0x9CU);
                    if (rad > 10.0f) {
                        has_circ = 1;
                        circ_ox = ox;
                        circ_oz = oz;
                        circ_lim = rad;
                    }
                } else if ((sflag & 0x0040U) != 0U) {
                    f32 rad = n64_rd_f32(ctx, sdata + 0x9CU);
                    f32 top_y = oy + n64_rd_f32(ctx, sdata + 0x14U);
                    f32 dx = px - ox;
                    f32 dz = pz - oz;
                    has_plat = 1;
                    if (rad > 1.0f && (dx * dx + dz * dz) <= (rad * rad) &&
                        py_prev >= (top_y - 45.0f)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                }
            }
            if (has_plat && !on_plat) {
                floor_y = -65536.0f;
            }
            /* Lift player smoothly on rising platforms (e.g. Toad in the Box towers) */
            if (on_plat && phys->vy <= 0.1f && py >= (phys->prev_floor_y - 8.0f) &&
                py < floor_y && (floor_y - py) < 40.0f) {
                py = floor_y;
                py_prev = floor_y;
            }
            /* Track downward-tilting stages smoothly while grounded (e.g. Tipsy Tourney) */
            if (on_plat && prev_grounded && phys->vy <= 0.1f &&
                py > floor_y && (py - floor_y) < 35.0f) {
                py = floor_y;
                py_prev = floor_y;
            }
            phys->prev_floor_y = on_plat ? floor_y : py;
        } else if (st->game == N64_GAME_MP1) {
            /* MP1 stage platform scan (0x800ED440 count, 0x800F2AF8[] up to 64 stages) */
            u32 scnt = n64_rd16u(ctx, 0x800ED440U);
            u32 si;
            s32 has_flat_gnd = 0;
            if (scnt > 64U) {
                scnt = 64U;
            }
            for (si = 0U; si < scnt; si++) {
                u32 sobj = n64_rd32(ctx, 0x800F2AF8U + si * 4U);
                u32 sdata;
                u16 sflag;
                u8 sid;
                f32 ox, oy, oz;
                if (sobj == 0U) {
                    continue;
                }
                sdata = n64_rd32(ctx, sobj + 0x50U);
                if (sdata == 0U || n64_rd8u(ctx, sdata + 0x04U) == 0U) {
                    continue;
                }
                sid = (u8)n64_rd8u(ctx, sdata + 0x05U);
                if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                    (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                    continue;
                }
                sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
                {
                    u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
                    u16 smdl_cnt = (u16)n64_rd16u(ctx, sobj + 0x3CU);
                    s32 has_mdl = 0;
                    u16 smi;
                    if (smdl_arr != 0U) {
                        if (smdl_cnt == 0U) {
                            smdl_cnt = 1U;
                        }
                        if (smdl_cnt > 16U) {
                            smdl_cnt = 16U;
                        }
                        for (smi = 0U; smi < smdl_cnt; smi++) {
                            if ((s16)n64_rd16s(ctx, smdl_arr + (u32)smi * 2U) >= 0) {
                                has_mdl = 1;
                                break;
                            }
                        }
                    }
                    if (has_mdl) {
                        ox = n64_rd_f32(ctx, sobj + 0x18U);
                        oy = n64_rd_f32(ctx, sobj + 0x1CU);
                        oz = n64_rd_f32(ctx, sobj + 0x20U);
                    } else {
                        ox = 0.0f;
                        oy = 0.0f;
                        oz = 0.0f;
                    }
                }
                if (sflag == 0U) {
                    f32 py_hit = -65536.0f;
                    u32 smdl_arr0 = n64_rd32(ctx, sobj + 0x40U);
                    s16 shmf0 = (smdl_arr0 != 0U) ? (s16)n64_rd16s(ctx, smdl_arr0) : -1;
                    if (shmf0 >= 0 && shmf0 < N64_ABI_HMF_MAX && st->hmfs[shmf0].used &&
                        st->hmfs[shmf0].col_poly_cnt > 0U) {
                        mp1_mesh_plat = 1;
                        has_plat = 1;
                        if (N64Abi_Mp2StagePolyGroundQuery(ctx, sobj, px, py_prev, pz, &py_hit, NULL) &&
                            py_prev >= (py_hit - 35.0f)) {
                            if (!on_plat || py_hit > floor_y) {
                                floor_y = py_hit;
                                ground_stage = (s32)sid;
                                ground_sobj = sobj;
                                ground_sdata = sdata;
                                ground_sflag = sflag;
                                on_plat = 1;
                            }
                        }
                    } else {
                        has_flat_gnd = 1;
                    }
                } else if ((sflag & 0x0018U) != 0U) {
                    f32 top_y = oy + n64_rd_f32(ctx, sdata + 0x10U);
                    f32 minx = ox + n64_rd_f32(ctx, sdata + 0x18U);
                    f32 minz = oz + n64_rd_f32(ctx, sdata + 0x1CU);
                    f32 maxx = ox + n64_rd_f32(ctx, sdata + 0x20U);
                    f32 maxz = oz + n64_rd_f32(ctx, sdata + 0x24U);
                    f32 step_tol = ((sflag & 0x0010U) != 0U) ? 35.0f : 45.0f;
                    has_plat = 1;
                    if ((sflag & 0x0008U) != 0U) {
                        mp1_room_sobj = sobj;
                        mp1_room_sdata = sdata;
                        mp1_room_cnt++;
                    }
                    if (px >= minx && px <= maxx && pz >= minz && pz <= maxz &&
                        py_prev >= (top_y - step_tol)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                } else if ((sflag & 0x0084U) != 0U) {
                    f32 py_hit = -65536.0f;
                    f32 step_tol = (st->ovl_id == 11) ? 10.0f : 35.0f;
                    mp1_mesh_plat = 1;
                    has_plat = 1;
                    if (N64Abi_Mp2StagePolyGroundQuery(ctx, sobj, px, py_prev, pz, &py_hit, NULL) &&
                        py_prev >= (py_hit - step_tol)) {
                        if (!on_plat || py_hit > floor_y) {
                            floor_y = py_hit;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                } else if ((sflag & 0x0002U) != 0U) {
                    f32 top_y = n64_rd_f32(ctx, sdata + 0x10U);
                    has_plat = 1;
                    if (py_prev >= (top_y - 45.0f)) {
                        if (!on_plat || top_y > floor_y) {
                            floor_y = top_y;
                            ground_stage = (s32)sid;
                            ground_sobj = sobj;
                            ground_sdata = sdata;
                            ground_sflag = sflag;
                            on_plat = 1;
                        }
                    }
                }
            }
            if (has_plat && !on_plat) {
                if (has_flat_gnd) {
                    floor_y = 0.0f;
                    ground_stage = 0;
                    on_plat = 1;
                } else {
                    floor_y = -65536.0f;
                }
            }
            if (on_plat && phys->vy <= 0.1f) {
                if (py < floor_y && (floor_y - py) < 40.0f) {
                    py = floor_y;
                } else if (py > floor_y && (py - floor_y) < 35.0f &&
                           py <= (phys->prev_floor_y + 4.0f)) {
                    py = floor_y;
                }
            }
            phys->prev_floor_y = on_plat ? floor_y : py;
        }

        on_ground = (on_plat || !has_plat) &&
            (py <= floor_y + 2.0f && py >= floor_y - 45.0f && phys->vy <= 0.1f);
        can_ctrl = (pad >= 0 && pad < 4 && (status & 0x0007U) == 0U &&
            N64GMesStatGet() == N64_GMES_STAT_NONE);
        if (st->game == N64_GAME_MP1) {
            u32 mp1_phase = n64_rd32(ctx, 0x800ED430U);
            if (mp1_phase != 1U) {
                can_ctrl = 0;
                if (mp1_phase == 0U) {
                    n64_wr_f32(ctx, obj_vaddr + 0x28U, n64_rd_f32(ctx, work_vaddr + 0x3CU));
                }
            }
        }

        if (can_ctrl && lay->pad_stk_x != 0U && lay->pad_stk_y != 0U && lay->pad_btn_down != 0U) {
            s8 sx = (s8)n64_rd8s(ctx, lay->pad_stk_x + (u32)pad);
            s8 sy = (s8)n64_rd8s(ctx, lay->pad_stk_y + (u32)pad);
            f32 mag = (f32)sqrt((double)((f32)sx * (f32)sx + (f32)sy * (f32)sy));
            u32 saved_r4 = ctx->r[4];
            u32 saved_r5 = ctx->r[5];
            btn_down = (u16)n64_rd16u(ctx, lay->pad_btn_down + (u32)pad * 2U);

            if (phys->action == 5U) {
                /* Stunned / recoiling from hit */
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0) {
                    phys->action = 0U;
                }
            } else if (phys->action == 3U) {
                /* Mid-air ground pound: brief somersault flip hang, then rapid dive */
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                    phys->vy = 0.0f;
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                } else {
                    phys->vy = -26.0f;
                    if (py <= floor_y + 2.0f && (on_plat || !has_plat)) {
                        phys->action = 4U;
                        phys->action_timer = 10;
                        n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status | 0x0080U));
                        if (st->game == N64_GAME_MP2 ||
                            (st->game == N64_GAME_MP1 && st->ovl_id == 26)) {
                            u8 mp2_cbt = (st->game == N64_GAME_MP2)
                                ? (u8)n64_rd8u(ctx, 0x800BF799U) : 1U;
                            if (mp2_cbt != 0U || st->ovl_id == 46) {
                                n64_abi_mp2_apply_hit(ctx, st, p_idx, px, py, pz,
                                    n64_rd_f32(ctx, work_vaddr + 0x3CU),
                                    125.0f, 30.0f, 16.0f, 28, 1, 0x1FU);
                            }
                        }
                    } else {
                        n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                    }
                }
            } else if (phys->action == 4U) {
                /* Ground pound landing recovery */
                if (phys->action_timer == 10) {
                    ctx->r[4] = obj_vaddr;
                    ctx->r[5] = 0x11U;
                    N64Abi_PlayerMotionSet(ctx);
                }
                if (phys->action_timer > 5) {
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status | 0x0080U));
                } else {
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                }
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0) {
                    phys->action = 0U;
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                    if (on_ground) {
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = 0U;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                }
            } else if (phys->action == 1U || phys->action == 2U) {
                /* Ground punch (1) or air kick (2) */
                f32 yaw = n64_rd_f32(ctx, work_vaddr + 0x3CU);
                f32 lunge = (phys->action == 2U) ? 5.0f : 3.5f;
                s32 lunge_min = (st->game == N64_GAME_MP1) ? 20 : 7;
                if (phys->action_timer > lunge_min) {
                    px += N64Sind(yaw) * lunge;
                    pz += N64Cosd(yaw) * lunge;
                }
                if (!phys->hit_done && phys->action_timer <= 11 && phys->action_timer >= 4) {
                    if (st->game == N64_GAME_MP2 ||
                        (st->game == N64_GAME_MP1 && st->ovl_id == 26 && (status & 0x0200U) == 0U)) {
                        s32 hits = n64_abi_mp2_apply_hit(ctx, st, p_idx, px, py, pz, yaw,
                            (phys->action == 2U) ? 110.0f : 105.0f,
                            (phys->action == 2U) ? 28.0f : 24.0f,
                            (phys->action == 2U) ? 15.0f : 12.0f,
                            (phys->action == 2U) ? 24 : 22, 0, 0x1EU);
                        if (hits > 0) {
                            phys->hit_done = 1U;
                        }
                    } else {
                        phys->hit_done = 1U;
                    }
                }
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0 || (phys->action == 2U && on_ground) ||
                    (st->game == N64_GAME_MP1 && phys->action_timer < 10 &&
                     pslot != NULL && N64PlayerMotionFinished(&pslot->host_obj))) {
                    phys->action = 0U;
                }
            } else {
                /* Normal free movement (0x0200 / work+0xED==1 locks m128 grab/recoil players) */
                s32 grab_lock = (st->game == N64_GAME_MP1 && st->ovl_id == 28 &&
                    ((status & 0x0200U) != 0U || n64_rd8s(ctx, work_vaddr + 0xEDU) == 1));
                if (!grab_lock && mag >= 10.0f) {
                    f32 clamped = (mag > 60.0f) ? 60.0f : mag;
                    f32 target_spd = (clamped / 60.0f) * max_spd;
                    f32 spd = target_spd;
                    f32 vx;
                    f32 vz;
                    f32 yaw;

                    if (st->game == N64_GAME_MP2) {
                        f32 accel = n64_rd_f32(ctx, work_vaddr + 0x44U);
                        if (accel > 0.01f && accel < max_spd) {
                            f32 cur_spd = n64_rd_f32(ctx, work_vaddr + 0x40U);
                            if (cur_spd < 0.0f) {
                                cur_spd = 0.0f;
                            }
                            if (cur_spd < target_spd) {
                                cur_spd += accel;
                                if (cur_spd > target_spd) {
                                    cur_spd = target_spd;
                                }
                            } else if (cur_spd > target_spd) {
                                cur_spd -= accel;
                                if (cur_spd < target_spd) {
                                    cur_spd = target_spd;
                                }
                            }
                            spd = cur_spd;
                            n64_wr_f32(ctx, work_vaddr + 0x40U, spd);
                        } else {
                            n64_wr_f32(ctx, work_vaddr + 0x40U, spd);
                        }
                    }
                    vx = ((f32)sx / mag) * spd;
                    vz = -((f32)sy / mag) * spd;
                    yaw = N64Atan2d(vx, vz);

                    px += vx;
                    pz += vz;
                    if (st->game != N64_GAME_MP2 && st->game != N64_GAME_MP1) {
                        n64_wr_f32(ctx, obj_vaddr + 0x28U, yaw);
                    }
                    n64_wr_f32(ctx, work_vaddr + 0x3CU, yaw);
                    if (on_ground && !grab_lock) {
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = (clamped > 35.0f) ? 2U : 1U;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                } else {
                    if (st->game == N64_GAME_MP2) {
                        n64_wr_f32(ctx, work_vaddr + 0x40U, 0.0f);
                    }
                    if (on_ground && !grab_lock) {
                        u32 mot_off = (st->game == N64_GAME_MP1) ? 0xCAU : 0xDAU;
                        u32 done_off = (st->game == N64_GAME_MP1) ? 0xC0U : 0xD0U;
                        u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + mot_off) & 0x3FFFU);
                        s32 mot_done = (st->game != N64_GAME_MP2 && st->game != N64_GAME_MP1) ||
                            (n64_rd16u(ctx, work_vaddr + done_off) == 0xFFFFU);
                        if ((st->game != N64_GAME_MP2 && st->game != N64_GAME_MP1) ||
                            cur_m == 1U || cur_m == 2U || cur_m == 5U || cur_m == 6U ||
                            cur_m == 7U || cur_m == 8U || cur_m == 0x11U || cur_m == 0x20U ||
                            (mot_done && (cur_m == 0x09U || cur_m == 0x0AU || cur_m == 0x0CU ||
                                          cur_m == 0x12U || cur_m == 0x17U || cur_m == 0x1DU ||
                                          cur_m == 0x1EU || cur_m == 0x1FU))) {
                            ctx->r[4] = obj_vaddr;
                            ctx->r[5] = 0U;
                            N64Abi_PlayerMotionSet(ctx);
                        }
                    }
                }

                if (!grab_lock) {
                    u8 mp2_combat_en = (st->game == N64_GAME_MP2)
                        ? (u8)n64_rd8u(ctx, 0x800BF799U) : 1U;
                    s32 is_com = (p_idx >= 0 && p_idx < 4 && GWPlayerCfg[p_idx].iscom);
                    s32 has_gp = (st->game != N64_GAME_MP2 && st->game != N64_GAME_MP1) ||
                        n64_abi_player_has_mot(ctx, pslot, 8U);
                    s32 has_punch = n64_abi_player_has_mot(ctx, pslot, 5U) &&
                        !(st->game == N64_GAME_MP1 && st->ovl_id == 28);
                    s32 a_fresh = ((btn_down & N64_A_BUTTON) != 0U) &&
                        ((phys->prev_btn_down & N64_A_BUTTON) == 0U);
                    s32 gp_btn = ((btn_down & N64_Z_TRIG) != 0U) || (a_fresh && !is_com);
                    if ((btn_down & N64_A_BUTTON) != 0U && on_ground) {
                        u32 jmot = 5U;
                        if (st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) {
                            jmot = n64_abi_player_has_mot(ctx, pslot, 6U) ? 6U : 5U;
                        }
                        phys->vy = jump_vy;
                        on_ground = 0;
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = jmot;
                        N64Abi_PlayerMotionSet(ctx);
                    } else if (has_gp && gp_btn &&
                               !on_ground && py > (floor_y + 12.0f)) {
                        /* Fresh A (humans) or Z while airborne: Ground Pound / Hip Drop */
                        phys->action = 3U;
                        phys->action_timer = 10;
                        phys->hit_done = 0U;
                        phys->vy = 0.0f;
                        n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = 8U;
                        N64Abi_PlayerMotionSet(ctx);
                    } else if (st->game == N64_GAME_MP1 && (status & 0x0020U) != 0U &&
                               (btn_down & N64_B_BUTTON) != 0U &&
                               (phys->prev_btn_down & N64_B_BUTTON) == 0U) {
                        u32 tspd = n64_rd32(ctx, 0x800B8988U);
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = (tspd != 0U) ? tspd : 0x41700000U;
                        n64_call_sys(ctx, 0x8000A534U);
                    } else if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) &&
                               mp2_combat_en != 0U && has_punch &&
                               (btn_down & N64_B_BUTTON) != 0U) {
                        /* B button: Ground Punch (mot 0x05) or Air Kick (MP1 mot 0x07 / MP2 mot 0x20) */
                        u32 kick_mot = (st->game == N64_GAME_MP1) ? 7U : 0x20U;
                        u32 amot = on_ground ? 5U
                            : (n64_abi_player_has_mot(ctx, pslot, kick_mot) ? kick_mot : 5U);
                        phys->action = on_ground ? 1U : 2U;
                        phys->action_timer = (st->game == N64_GAME_MP1) ? 26 : 14;
                        phys->hit_done = 0U;
                        CharFXPlay(GWPlayerCfg[p_idx].character, 0x118);
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = amot;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                }
            }
            ctx->r[4] = saved_r4;
            ctx->r[5] = saved_r5;
        }
        phys->prev_btn_down = btn_down;

        /* MP1 work+0x40 speed velocity (grab pull-in / post-grab knockback bounce in m128) */
        if (st->game == N64_GAME_MP1) {
            f32 w_spd = n64_rd_f32(ctx, work_vaddr + 0x40U);
            if (w_spd > 0.01f || w_spd < -0.01f) {
                f32 w_yaw = n64_rd_f32(ctx, work_vaddr + 0x3CU);
                px += N64Sind(w_yaw) * w_spd;
                pz += N64Cosd(w_yaw) * w_spd;
                w_spd *= 0.85f;
                if (w_spd > -0.25f && w_spd < 0.25f) {
                    w_spd = 0.0f;
                }
                n64_wr_f32(ctx, work_vaddr + 0x40U, w_spd);
            }
        }

        /* Knockback velocity decay */
        if (phys->kvx != 0.0f || phys->kvz != 0.0f) {
            px += phys->kvx;
            pz += phys->kvz;
            phys->kvx *= 0.86f;
            phys->kvz *= 0.86f;
            if (phys->kvx > -0.25f && phys->kvx < 0.25f) {
                phys->kvx = 0.0f;
            }
            if (phys->kvz > -0.25f && phys->kvz < 0.25f) {
                phys->kvz = 0.0f;
            }
        }

        /* Player-vs-player XZ cylinder separation (prevents CPU huddling/stacking) */
        if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) &&
            lay->player_objs_addr != 0U && can_ctrl &&
            !(st->game == N64_GAME_MP1 && st->ovl_id == 28 &&
              ((status & 0x0200U) != 0U || n64_rd8s(ctx, work_vaddr + 0xEDU) == 1))) {
            s32 j;
            for (j = 0; j < 4; j++) {
                u32 oobj, owork;
                f32 ox, oy, oz, dx, dz, dist, push;
                oobj = n64_rd32(ctx, lay->player_objs_addr + (u32)(j * 4));
                if (oobj == 0U || oobj == obj_vaddr) {
                    continue;
                }
                owork = n64_rd32(ctx, oobj + lay->om_data_off);
                if (owork == 0U || (n64_rd16u(ctx, owork + 0x50U) & 0x0400U) != 0U) {
                    continue;
                }
                if (st->game == N64_GAME_MP1 && st->ovl_id == 28 &&
                    ((n64_rd16u(ctx, owork + 0x50U) & 0x0200U) != 0U ||
                     n64_rd8s(ctx, owork + 0xEDU) == 1)) {
                    continue;
                }
                ox = n64_rd_f32(ctx, oobj + 0x18U);
                oy = n64_rd_f32(ctx, oobj + 0x1CU);
                oz = n64_rd_f32(ctx, oobj + 0x20U);
                if (oy - py > 70.0f || py - oy > 70.0f) {
                    continue;
                }
                dx = px - ox;
                dz = pz - oz;
                dist = (f32)sqrt((double)(dx * dx + dz * dz));
                if (dist <= 0.5f) {
                    px += (p_idx < j) ? -12.0f : 12.0f;
                } else if (dist < 64.0f) {
                    push = (64.0f - dist) * 0.35f;
                    px += (dx / dist) * push;
                    pz += (dz / dist) * push;
                }
            }
        }

        /* Circular stage boundary clamp */
        if (has_circ && circ_lim > 1.0f) {
            f32 dx = px - circ_ox;
            f32 dz = pz - circ_oz;
            f32 dist = (f32)sqrt((double)(dx * dx + dz * dz));
            if (dist > circ_lim && dist > 0.001f) {
                px = circ_ox + (dx / dist) * circ_lim;
                pz = circ_oz + (dz / dist) * circ_lim;
            }
        }

        /* MP2 polygon-mesh (sflag & 0x0200U) vertical side-wall push-out (e.g. m246 raised hexes) */
        if (st->game == N64_GAME_MP2) {
            u32 scnt = n64_rd16u(ctx, 0x800F8FE0U);
            f32 prad = n64_rd_f32(ctx, work_vaddr + 0x48U);
            u32 si;
            if (scnt > 64U) {
                scnt = 64U;
            }
            if (prad < 20.0f) {
                prad = 20.0f;
            } else if (st->ovl_id == 46 && prad > 36.0f) {
                prad = 36.0f;
            } else if (prad > 55.0f) {
                prad = 55.0f;
            }
            for (si = 0U; si < scnt; si++) {
                u32 sobj = n64_rd32(ctx, 0x800FC7B0U + si * 4U);
                u32 sdata, cvtx, cpoly;
                u16 sflag, pcnt;
                u8 sid;
                f32 ox, oy, oz, ry, cr = 1.0f, sr = 0.0f;
                f32 dx, dz, lx, lz;
                s32 rot_en = 0;
                s32 pushed = 0;
                s32 wall_cnt = 0;
                s32 all_inside = 1;
                f32 best_sd = -1e9f;
                f32 best_wnx = 0.0f;
                f32 best_wnz = 0.0f;
                u32 pi;

                if (sobj == 0U) {
                    continue;
                }
                sdata = n64_rd32(ctx, sobj + 0x50U);
                if (sdata == 0U) {
                    continue;
                }
                sid = (u8)n64_rd8u(ctx, sdata + 0x04U);
                if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                    (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                    continue;
                }
                sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
                if ((sflag & 0x0040U) != 0U) {
                    f32 rad = n64_rd_f32(ctx, sdata + 0x9CU);
                    f32 top_y = n64_rd_f32(ctx, sobj + 0x1CU) + n64_rd_f32(ctx, sdata + 0x14U);
                    f32 h = n64_rd_f32(ctx, sdata + 0x98U);
                    f32 bot_y = (h > 0.0f) ? (top_y - h) : (top_y - 1000.0f);
                    if (rad > 1.0f && py < (top_y - 45.0f) && (py + 120.0f) > bot_y) {
                        f32 cx = n64_rd_f32(ctx, sobj + 0x18U);
                        f32 cz = n64_rd_f32(ctx, sobj + 0x20U);
                        f32 cdx = px - cx;
                        f32 cdz = pz - cz;
                        f32 min_d = rad + prad;
                        f32 d2 = cdx * cdx + cdz * cdz;
                        if (d2 < min_d * min_d && d2 > 0.0001f) {
                            f32 d = (f32)sqrt((double)d2);
                            px = cx + (cdx / d) * min_d;
                            pz = cz + (cdz / d) * min_d;
                        }
                    }
                    continue;
                }
                if ((sflag & 0x0200U) == 0U || (sflag & 0x0018U) != 0U) {
                    continue;
                }
                cvtx = 0U;
                cpoly = 0U;
                pcnt = 0U;
                {
                    u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
                    if (smdl_arr != 0U) {
                        s16 shmf = (s16)n64_rd16s(ctx, smdl_arr);
                        if (shmf >= 0 && shmf < N64_ABI_HMF_MAX && st->hmfs[shmf].used &&
                            st->hmfs[shmf].col_vtx_vaddr != 0U &&
                            st->hmfs[shmf].col_poly_vaddr != 0U &&
                            st->hmfs[shmf].col_poly_cnt > 0U) {
                            cvtx = st->hmfs[shmf].col_vtx_vaddr;
                            cpoly = st->hmfs[shmf].col_poly_vaddr;
                            pcnt = st->hmfs[shmf].col_poly_cnt;
                        }
                    }
                }
                if (cvtx == 0U || cpoly == 0U || pcnt == 0U) {
                    cvtx = n64_rd32(ctx, sdata + 0x70U);
                    cpoly = n64_rd32(ctx, sdata + 0x74U);
                    pcnt = (u16)n64_rd16u(ctx, sdata + 0x78U);
                }
                if (cvtx == 0U || cpoly == 0U || pcnt == 0U || pcnt > 512U) {
                    continue;
                }
                ox = n64_rd_f32(ctx, sobj + 0x18U);
                oy = n64_rd_f32(ctx, sobj + 0x1CU);
                oz = n64_rd_f32(ctx, sobj + 0x20U);
                ry = n64_rd_f32(ctx, sobj + 0x28U);
                dx = px - ox;
                dz = pz - oz;
                lx = dx;
                lz = dz;
                if (ry > 0.001f || ry < -0.001f) {
                    cr = N64Cosd(-ry);
                    sr = N64Sind(-ry);
                    lx = dx * cr + dz * sr;
                    lz = -dx * sr + dz * cr;
                    rot_en = 1;
                }
                for (pi = 0U; pi < (u32)pcnt; pi++) {
                    u32 po = cpoly + pi * 8U;
                    s16 i0 = (s16)n64_rd16s(ctx, po + 2U);
                    s16 i1 = (s16)n64_rd16s(ctx, po + 4U);
                    s16 i2 = (s16)n64_rd16s(ctx, po + 6U);
                    f32 x0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 0U);
                    f32 y0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 2U);
                    f32 z0 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i0 * 6U + 4U);
                    f32 x1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 0U);
                    f32 y1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 2U);
                    f32 z1 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i1 * 6U + 4U);
                    f32 x2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 0U);
                    f32 y2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 2U);
                    f32 z2 = (f32)(s16)n64_rd16s(ctx, cvtx + (u32)i2 * 6U + 4U);
                    f32 ux = x1 - x0, uy = y1 - y0, uz = z1 - z0;
                    f32 vx = x2 - x0, vy = y2 - y0, vz = z2 - z0;
                    f32 nx = uy * vz - uz * vy;
                    f32 ny = uz * vx - ux * vz;
                    f32 nz = ux * vy - uy * vx;
                    f32 nlen = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
                    f32 tri_min_y, tri_max_y, wlen, wnx, wnz;
                    f32 d01, d12, d20, ax, az, bx, bz, ex, ez, elen2, t, cx, cz;
                    f32 sd, ddx, ddz, dist2;

                    if (nlen <= 0.001f || (ny > 0.3f * nlen) || (ny < -0.3f * nlen)) {
                        continue;
                    }
                    tri_min_y = y0;
                    if (y1 < tri_min_y) tri_min_y = y1;
                    if (y2 < tri_min_y) tri_min_y = y2;
                    tri_max_y = y0;
                    if (y1 > tri_max_y) tri_max_y = y1;
                    if (y2 > tri_max_y) tri_max_y = y2;
                    tri_min_y += oy;
                    tri_max_y += oy;
                    if (st->ovl_id == 46 && tri_min_y > 0.0f) {
                        tri_min_y = 0.0f;
                    }
                    if (py >= (tri_max_y - 16.0f) || (py + 120.0f) <= tri_min_y) {
                        continue;
                    }
                    wlen = (f32)sqrt((double)(nx * nx + nz * nz));
                    if (wlen <= 0.001f) {
                        continue;
                    }
                    wnx = nx / wlen;
                    wnz = nz / wlen;
                    d01 = (x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0);
                    d12 = (x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1);
                    d20 = (x0 - x2) * (x0 - x2) + (z0 - z2) * (z0 - z2);
                    if (d01 >= d12 && d01 >= d20) {
                        ax = x0; az = z0; bx = x1; bz = z1;
                    } else if (d12 >= d20) {
                        ax = x1; az = z1; bx = x2; bz = z2;
                    } else {
                        ax = x2; az = z2; bx = x0; bz = z0;
                    }
                    ex = bx - ax;
                    ez = bz - az;
                    elen2 = ex * ex + ez * ez;
                    if (elen2 <= 0.001f) {
                        continue;
                    }
                    t = ((lx - ax) * ex + (lz - az) * ez) / elen2;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    cx = ax + t * ex;
                    cz = az + t * ez;
                    sd = (lx - ax) * wnx + (lz - az) * wnz;
                    ddx = lx - cx;
                    ddz = lz - cz;
                    dist2 = ddx * ddx + ddz * ddz;
                    wall_cnt++;
                    if (sd > 0.0f) {
                        all_inside = 0;
                    } else if (sd > best_sd) {
                        best_sd = sd;
                        best_wnx = wnx;
                        best_wnz = wnz;
                    }
                    if (t > 0.0f && t < 1.0f) {
                        if (sd > -80.0f && sd < prad) {
                            f32 push = prad - sd;
                            lx += wnx * push;
                            lz += wnz * push;
                            pushed = 1;
                        }
                    } else if (sd > 0.0f && dist2 > 0.0001f && dist2 < prad * prad) {
                        f32 d = (f32)sqrt((double)dist2);
                        f32 push = prad - d;
                        lx += (ddx / d) * push;
                        lz += (ddz / d) * push;
                        pushed = 1;
                    }
                }
                if (st->ovl_id == 46 && !pushed && wall_cnt >= 3 && all_inside && best_sd > -250.0f) {
                    f32 push = prad - best_sd;
                    lx += best_wnx * push;
                    lz += best_wnz * push;
                    pushed = 1;
                }
                if (pushed) {
                    if (rot_en) {
                        f32 crp = N64Cosd(ry);
                        f32 srp = N64Sind(ry);
                        px = ox + lx * crp + lz * srp;
                        pz = oz - lx * srp + lz * crp;
                    } else {
                        px = ox + lx;
                        pz = oz + lz;
                    }
                }
            }
        } else if (st->game == N64_GAME_MP1) {
            /* MP1 solid box (sflag & 0x0010U) exterior AABB side-wall push-out (2 passes for box seams) */
            u32 scnt = n64_rd16u(ctx, 0x800ED440U);
            f32 prad = n64_rd_f32(ctx, work_vaddr + 0x48U);
            s32 pass;
            if (scnt > 64U) {
                scnt = 64U;
            }
            if (prad < 20.0f) {
                prad = 20.0f;
            } else if (prad > 55.0f) {
                prad = 55.0f;
            }
            for (pass = 0; pass < 2; pass++) {
                u32 si;
                for (si = 0U; si < scnt; si++) {
                    u32 sobj = n64_rd32(ctx, 0x800F2AF8U + si * 4U);
                    u32 sdata;
                    u8 sid;
                    u16 sflag;
                    f32 ox, oy, oz, top_y, h, bot_y, ex0, ez0, ex1, ez1;
                    if (sobj == 0U) {
                        continue;
                    }
                    sdata = n64_rd32(ctx, sobj + 0x50U);
                    if (sdata == 0U || n64_rd8u(ctx, sdata + 0x04U) == 0U) {
                        continue;
                    }
                    sid = (u8)n64_rd8u(ctx, sdata + 0x05U);
                    if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                        (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                        continue;
                    }
                    sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
                    if ((sflag & 0x0010U) == 0U) {
                        continue;
                    }
                    {
                        u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
                        u16 smdl_cnt = (u16)n64_rd16u(ctx, sobj + 0x3CU);
                        s32 has_mdl = 0;
                        u16 smi;
                        if (smdl_arr != 0U) {
                            if (smdl_cnt == 0U) {
                                smdl_cnt = 1U;
                            }
                            if (smdl_cnt > 16U) {
                                smdl_cnt = 16U;
                            }
                            for (smi = 0U; smi < smdl_cnt; smi++) {
                                if ((s16)n64_rd16s(ctx, smdl_arr + (u32)smi * 2U) >= 0) {
                                    has_mdl = 1;
                                    break;
                                }
                            }
                        }
                        if (!has_mdl) {
                            continue;
                        }
                    }
                    ox = n64_rd_f32(ctx, sobj + 0x18U);
                    oy = n64_rd_f32(ctx, sobj + 0x1CU);
                    oz = n64_rd_f32(ctx, sobj + 0x20U);
                    top_y = oy + n64_rd_f32(ctx, sdata + 0x10U);
                    h = n64_rd_f32(ctx, sdata + 0x14U);
                    bot_y = (h > 1.0f) ? (top_y - h) : (top_y - 1000.0f);
                    if (py >= (top_y - 30.0f) || (py + 120.0f) <= bot_y) {
                        continue;
                    }
                    ex0 = ox + n64_rd_f32(ctx, sdata + 0x18U) - prad;
                    ez0 = oz + n64_rd_f32(ctx, sdata + 0x1CU) - prad;
                    ex1 = ox + n64_rd_f32(ctx, sdata + 0x20U) + prad;
                    ez1 = oz + n64_rd_f32(ctx, sdata + 0x24U) + prad;
                    if (px > ex0 && px < ex1 && pz > ez0 && pz < ez1) {
                        f32 pl = px - ex0;
                        f32 pr = ex1 - px;
                        f32 pf = pz - ez0;
                        f32 pb = ez1 - pz;
                        f32 best = pl;
                        s32 axis = 0;
                        if (pr < best) { best = pr; axis = 1; }
                        if (pf < best) { best = pf; axis = 2; }
                        if (pb < best) { axis = 3; }
                        if (axis == 0) { px = ex0; }
                        else if (axis == 1) { px = ex1; }
                        else if (axis == 2) { pz = ez0; }
                        else { pz = ez1; }
                    }
                }
            }
            /* MP1 0x0008 arena room-wall XZ clamp (keeps players inside arena even atop edge boxes) */
            if ((on_plat && (ground_sflag & 0x0008U) != 0U && ground_sobj != 0U && ground_sdata != 0U) ||
                (mp1_room_cnt == 1 && mp1_room_sobj != 0U && mp1_room_sdata != 0U)) {
                u32 rsobj = (on_plat && (ground_sflag & 0x0008U) != 0U) ? ground_sobj : mp1_room_sobj;
                u32 rsdata = (on_plat && (ground_sflag & 0x0008U) != 0U) ? ground_sdata : mp1_room_sdata;
                f32 rox = n64_rd_f32(ctx, rsobj + 0x18U);
                f32 roz = n64_rd_f32(ctx, rsobj + 0x20U);
                f32 rad = 35.0f;
                f32 wminx = rox + n64_rd_f32(ctx, rsdata + 0x18U) + rad;
                f32 wminz = roz + n64_rd_f32(ctx, rsdata + 0x1CU) + rad;
                f32 wmaxx = rox + n64_rd_f32(ctx, rsdata + 0x20U) - rad;
                f32 wmaxz = roz + n64_rd_f32(ctx, rsdata + 0x24U) - rad;
                if (wminx < wmaxx && wminz < wmaxz) {
                    if (px < wminx) { px = wminx; }
                    if (px > wmaxx) { px = wmaxx; }
                    if (pz < wminz) { pz = wminz; }
                    if (pz > wmaxz) { pz = wmaxz; }
                }
            }
            if (st->ovl_id == 20) {
                /* m120 Coin Block Blitz brick-wall & wooden-fence arena bounds */
                if (px < -515.0f) { px = -515.0f; }
                if (px > 515.0f) { px = 515.0f; }
                if (pz < -505.0f) { pz = -505.0f; }
                if (pz > 505.0f) { pz = 505.0f; }
            }
        }

        /* MP2 walled rectangular stage rim clamp & post-move slope height update */
        if (st->game == N64_GAME_MP2 && on_plat && ground_sobj != 0U && ground_sdata != 0U &&
            ((ground_sflag & 0x0010U) != 0U || (ground_sflag & 0x0008U) != 0U)) {
            f32 ox = n64_rd_f32(ctx, ground_sobj + 0x18U);
            f32 oy = n64_rd_f32(ctx, ground_sobj + 0x1CU);
            f32 oz = n64_rd_f32(ctx, ground_sobj + 0x20U);
            f32 rx = n64_rd_f32(ctx, ground_sobj + 0x24U);
            f32 ry = n64_rd_f32(ctx, ground_sobj + 0x28U);
            f32 rz = n64_rd_f32(ctx, ground_sobj + 0x2CU);
            f32 top_off = n64_rd_f32(ctx, ground_sdata + 0x14U);
            if ((ground_sflag & 0x0008U) != 0U) {
                f32 rad = 35.0f;
                f32 minx = n64_rd_f32(ctx, ground_sdata + 0xA0U) + rad;
                f32 minz = n64_rd_f32(ctx, ground_sdata + 0xA4U) + rad;
                f32 maxx = n64_rd_f32(ctx, ground_sdata + 0xA8U) - rad;
                f32 maxz = n64_rd_f32(ctx, ground_sdata + 0xACU) - rad;
                if ((ground_sflag & 0x0400U) != 0U || (ground_sflag & 0x0200U) != 0U) {
                    Vec r0, r1, r2;
                    f32 dx = px - ox;
                    f32 dy = py - oy;
                    f32 dz = pz - oz;
                    f32 lx, ly, lz;
                    N64Abi_Mp2StageRpyBasis(rx, ry, rz, &r0, &r1, &r2);
                    lx = dx * r0.x + dy * r0.y + dz * r0.z;
                    ly = dx * r1.x + dy * r1.y + dz * r1.z;
                    lz = dx * r2.x + dy * r2.y + dz * r2.z;
                    if (minx < maxx && minz < maxz) {
                        s32 clamped = 0;
                        if (lx < minx) { lx = minx; clamped = 1; }
                        if (lx > maxx) { lx = maxx; clamped = 1; }
                        if (lz < minz) { lz = minz; clamped = 1; }
                        if (lz > maxz) { lz = maxz; clamped = 1; }
                        if (clamped) {
                            px = ox + lx * r0.x + ly * r1.x + lz * r2.x;
                            pz = oz + lx * r0.z + ly * r1.z + lz * r2.z;
                        }
                    }
                    if (r1.y > 0.1f) {
                        floor_y = oy + (top_off - r1.x * (px - ox) - r1.z * (pz - oz)) / r1.y;
                    }
                } else {
                    /* Plain 0x0008 room walls (m254 Dizzy Dancing, m255 Tile Driver, m221 Lights Out, etc.):
                     * clamp in XZ without altering world-space floor_y (preserves m243 Bombs Away oy=-20). */
                    f32 wminx = ox + minx;
                    f32 wminz = oz + minz;
                    f32 wmaxx = ox + maxx;
                    f32 wmaxz = oz + maxz;
                    if (wminx < wmaxx && wminz < wmaxz) {
                        if (px < wminx) { px = wminx; }
                        if (px > wmaxx) { px = wmaxx; }
                        if (pz < wminz) { pz = wminz; }
                        if (pz > wmaxz) { pz = wmaxz; }
                    }
                }
            } else if (rx > 0.001f || rx < -0.001f || ry > 0.001f || ry < -0.001f ||
                       rz > 0.001f || rz < -0.001f) {
                Vec r0, r1, r2;
                N64Abi_Mp2StageRpyBasis(rx, ry, rz, &r0, &r1, &r2);
                if (r1.y > 0.1f) {
                    floor_y = oy + (top_off - r1.x * (px - ox) - r1.z * (pz - oz)) / r1.y;
                }
            }
            if (on_ground && phys->vy <= 0.1f && py > floor_y && (py - floor_y) < 35.0f) {
                py = floor_y;
            }
        }

        /* Gravity integration (skip while hovering in ground-pound midair flip) */
        if ((py > floor_y || phys->vy != 0.0f) &&
            !(phys->action == 3U && phys->action_timer > 0)) {
            f32 eff_grav = grav;
            if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) && can_ctrl && phys->vy > 0.0f &&
                phys->action == 0U && lay->pad_btn != 0U &&
                (n64_rd16u(ctx, lay->pad_btn + (u32)pad * 2U) & N64_A_BUTTON) != 0U) {
                eff_grav *= (st->game == N64_GAME_MP1) ? 0.88f : 0.72f;
            }
            phys->vy -= eff_grav;
            py += phys->vy;
        }

        /* MP2 underside / ceiling collision (e.g. Toad in the Box dice hit -> cb4 work+0x114) */
        if (st->game == N64_GAME_MP2 && phys->vy > 0.0f) {
            u32 scnt = n64_rd16u(ctx, 0x800F8FE0U);
            u32 si;
            if (scnt > 64U) {
                scnt = 64U;
            }
            for (si = 0U; si < scnt; si++) {
                u32 sobj = n64_rd32(ctx, 0x800FC7B0U + si * 4U);
                u32 sdata;
                u8 sid;
                u16 sflag;
                f32 ox, oy, oz, minx, minz, maxx, maxz, box_bot, bot_y;
                if (sobj == 0U) {
                    continue;
                }
                sdata = n64_rd32(ctx, sobj + 0x50U);
                if (sdata == 0U) {
                    continue;
                }
                sid = (u8)n64_rd8u(ctx, sdata + 0x04U);
                if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                    (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                    continue;
                }
                sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
                if ((sflag & 0x0010U) == 0U) {
                    continue;
                }
                ox = n64_rd_f32(ctx, sobj + 0x18U);
                oy = n64_rd_f32(ctx, sobj + 0x1CU);
                oz = n64_rd_f32(ctx, sobj + 0x20U);
                minx = ox + n64_rd_f32(ctx, sdata + 0xA0U) - 16.0f;
                minz = oz + n64_rd_f32(ctx, sdata + 0xA4U) - 16.0f;
                maxx = ox + n64_rd_f32(ctx, sdata + 0xA8U) + 16.0f;
                maxz = oz + n64_rd_f32(ctx, sdata + 0xACU) + 16.0f;
                box_bot = oy + n64_rd_f32(ctx, sdata + 0x14U) - n64_rd_f32(ctx, sdata + 0x98U);
                bot_y = box_bot - 200.0f;
                if (bot_y > (floor_y + 10.0f) &&
                    px >= minx && px <= maxx && pz >= minz && pz <= maxz &&
                    py_prev < bot_y && py >= bot_y) {
                    u32 cb4 = n64_rd32(ctx, work_vaddr + 0x114U);
                    py = bot_y;
                    phys->vy = -2.0f;
                    if (cb4 != 0U) {
                        n64_invoke(ctx, cb4, obj_vaddr, sobj, 0U, 0U);
                    }
                    break;
                }
            }
        }

        /* MP1 underside / ceiling collision for solid floating blocks (e.g. m120 Coin Block Blitz) */
        if (st->game == N64_GAME_MP1 && phys->vy > 0.0f) {
            u32 scnt = n64_rd16u(ctx, 0x800ED440U);
            u32 si;
            if (scnt > 64U) {
                scnt = 64U;
            }
            for (si = 0U; si < scnt; si++) {
                u32 sobj = n64_rd32(ctx, 0x800F2AF8U + si * 4U);
                u32 sdata;
                u8 sid;
                u16 sflag;
                f32 ox, oy, oz, top_y, h, box_bot, ceil_y, minx, minz, maxx, maxz;
                if (sobj == 0U) {
                    continue;
                }
                sdata = n64_rd32(ctx, sobj + 0x50U);
                if (sdata == 0U || n64_rd8u(ctx, sdata + 0x04U) == 0U) {
                    continue;
                }
                sid = (u8)n64_rd8u(ctx, sdata + 0x05U);
                if (N64Abi_Mp2StageColGet(obj_vaddr, si) == 1U ||
                    (sid < 64U && N64Abi_Mp2StageColGet(obj_vaddr, sid) == 1U)) {
                    continue;
                }
                sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
                if ((sflag & 0x0010U) == 0U) {
                    continue;
                }
                ox = n64_rd_f32(ctx, sobj + 0x18U);
                oy = n64_rd_f32(ctx, sobj + 0x1CU);
                oz = n64_rd_f32(ctx, sobj + 0x20U);
                top_y = oy + n64_rd_f32(ctx, sdata + 0x10U);
                h = n64_rd_f32(ctx, sdata + 0x14U);
                if (h <= 1.0f) {
                    continue;
                }
                box_bot = top_y - h;
                ceil_y = box_bot - 135.0f;
                minx = ox + n64_rd_f32(ctx, sdata + 0x18U) - 25.0f;
                minz = oz + n64_rd_f32(ctx, sdata + 0x1CU) - 25.0f;
                maxx = ox + n64_rd_f32(ctx, sdata + 0x20U) + 25.0f;
                maxz = oz + n64_rd_f32(ctx, sdata + 0x24U) + 25.0f;
                if (ceil_y > (floor_y + 10.0f) &&
                    px >= minx && px <= maxx && pz >= minz && pz <= maxz &&
                    py_prev < ceil_y && py >= ceil_y) {
                    py = ceil_y;
                    phys->vy = -2.0f;
                    break;
                }
            }
        }

        /* Floor landing snap */
        if (phys->vy <= 0.0f && (on_plat || !has_plat) &&
            py_prev >= (floor_y - 45.0f) && py <= floor_y) {
            py = floor_y;
            phys->vy = 0.0f;
        }

        n64_wr_f32(ctx, obj_vaddr + 0x18U, px);
        n64_wr_f32(ctx, obj_vaddr + 0x1CU, py);
        n64_wr_f32(ctx, obj_vaddr + 0x20U, pz);
        if ((on_plat || !has_plat) && py <= (floor_y + 2.0f) && phys->vy <= 0.1f) {
            n64_wr_f32(ctx, work_vaddr + 0x38U, 1000.0f);
            if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) && has_plat) {
                n64_wr8(ctx, work_vaddr + 0x53U, (u8)ground_stage);
                if (st->game == N64_GAME_MP2 && (ground_sflag & 0x0002U) != 0U && cb20 != 0U) {
                    status |= 0x0400U;
                    n64_wr16(ctx, work_vaddr + 0x50U, status);
                }
            } else {
                n64_wr8(ctx, work_vaddr + 0x53U, (py >= 0.0f) ? 1U : 0U);
            }
        } else {
            if (st->game == N64_GAME_MP1 && st->ovl_id == 15) {
                n64_wr_f32(ctx, work_vaddr + 0x38U, -phys->vy);
            } else {
                n64_wr_f32(ctx, work_vaddr + 0x38U, phys->vy);
            }
            if ((st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) && has_plat) {
                n64_wr8(ctx, work_vaddr + 0x53U, 0xFFU);
            } else {
                n64_wr8(ctx, work_vaddr + 0x53U, (py >= 0.0f) ? 1U : 0U);
            }
        }

        if (st->game == N64_GAME_MP2 || st->game == N64_GAME_MP1) {
            n64_abi_mp2_sync_facing_mtx(ctx, st, obj_vaddr, n64_rd_f32(ctx, work_vaddr + 0x3CU));
        }

        /* MP1 item/hazard table collision scan (0x800EE984 count, 0x800EDE70[] objs):
         * invokes player_work+0xDC callback (e.g. m127 Hammer Drop hammer knockback)
         * and handles m127 coin/coin-bag collection. */
        if (st->game == N64_GAME_MP1 && (status & 0x0400U) == 0U &&
            n64_rd32(ctx, 0x800ED430U) == 1U) {
            u32 icnt = n64_rd16u(ctx, 0x800EE984U);
            u32 cb_hit = n64_rd32(ctx, work_vaddr + 0xDCU);
            f32 prad = n64_rd_f32(ctx, work_vaddr + 0x48U);
            u32 ii;
            if (icnt > 32U) {
                icnt = 32U;
            }
            if (prad < 20.0f || prad > 100.0f) {
                prad = 50.0f;
            }
            for (ii = 0U; ii < icnt; ii++) {
                u32 iobj = n64_rd32(ctx, 0x800EDE70U + ii * 4U);
                u32 iwork;
                f32 ix, iy, iz, irad, dx, dz, sum_r;
                if (iobj == 0U) {
                    continue;
                }
                iwork = n64_rd32(ctx, iobj + 0x50U);
                if (iwork == 0U || n64_rd8u(ctx, iwork + 0x54U) == 0U) {
                    continue;
                }
                ix = n64_rd_f32(ctx, iobj + 0x18U);
                iy = n64_rd_f32(ctx, iobj + 0x1CU);
                iz = n64_rd_f32(ctx, iobj + 0x20U);
                {
                    if (st->ovl_id == 15) {
                        if (iy > (py + 45.0f) || py > (iy + 120.0f)) {
                            continue;
                        }
                    } else {
                        f32 max_dy = (st->ovl_id == 44 && py > 25.0f && n64_rd8u(ctx, iwork + 0x52U) == 3U)
                            ? 230.0f : 115.0f;
                        if (iy < (py - 45.0f) || iy > (py + max_dy)) {
                            continue;
                        }
                    }
                }
                irad = n64_rd_f32(ctx, iwork + 0x48U);
                if (irad < 15.0f || irad > 100.0f) {
                    irad = 30.0f;
                }
                dx = px - ix;
                dz = pz - iz;
                sum_r = prad + irad;
                if ((dx * dx + dz * dz) > (sum_r * sum_r)) {
                    continue;
                }
                if (st->ovl_id == 27) {
                    u32 isub = n64_rd32(ctx, iwork + 0x68U);
                    u32 ikind = (isub != 0U) ? n64_rd32(ctx, isub + 0x38U) : 2U;
                    u8 cval = (u8)n64_rd8u(ctx, iwork + 0x52U);
                    if (ikind < 2U && cval > 0U) {
                        u32 imdl = n64_rd32(ctx, iobj + 0x40U);
                        n64_wr8(ctx, iwork + 0x54U, 0U);
                        if (imdl != 0U) {
                            u32 sr4 = ctx->r[4], sr5 = ctx->r[5], sr6 = ctx->r[6];
                            s16 hm0 = (s16)n64_rd16s(ctx, imdl + 0U);
                            s16 hm1 = (s16)n64_rd16s(ctx, imdl + 2U);
                            if (hm0 >= 0 && hm0 < N64_ABI_HMF_MAX) {
                                ctx->r[4] = (u32)(s32)hm0; ctx->r[5] = 4U; ctx->r[6] = 4U;
                                N64Abi_ModelAttrSet(ctx);
                            }
                            if (hm1 >= 0 && hm1 < N64_ABI_HMF_MAX) {
                                ctx->r[4] = (u32)(s32)hm1; ctx->r[5] = 4U; ctx->r[6] = 4U;
                                N64Abi_ModelAttrSet(ctx);
                            }
                            ctx->r[4] = sr4; ctx->r[5] = sr5; ctx->r[6] = sr6;
                        }
                        if (p_idx >= 0 && p_idx < 4 && lay->gw_player_addr != 0U) {
                            u32 pa = lay->gw_player_addr + (u32)p_idx * lay->gw_player_stride;
                            s16 award = (ikind == 1U) ? 5 : 1;
                            s16 cur_c = (s16)n64_rd16s(ctx, pa + lay->gw_coin_off);
                            s16 cur_b = (s16)n64_rd16s(ctx, pa + lay->gw_bonus_off);
                            n64_wr16(ctx, pa + lay->gw_coin_off, (u16)(cur_c + award));
                            n64_wr16(ctx, pa + lay->gw_bonus_off, (u16)(cur_b + award));
                        }
                        N64FXPlay(0x108);
                        continue;
                    }
                }
                if (cb_hit >= 0x800F0000U && cb_hit < 0x80400000U) {
                    u16 pre_ae = (u16)n64_rd16u(ctx, work_vaddr + 0xAEU);
                    f32 pre_w38 = n64_rd_f32(ctx, work_vaddr + 0x38U);
                    n64_invoke(ctx, cb_hit, obj_vaddr, iobj, 0U, 0U);
                    if (st->ovl_id == 15) {
                        f32 new_w38 = n64_rd_f32(ctx, work_vaddr + 0x38U);
                        if (pre_w38 >= 0.0f && new_w38 < -0.1f && new_w38 > -5.0f) {
                            phys->vy = (-new_w38) * 18.0f;
                            phys->action = 2U;
                            n64_wr8(ctx, work_vaddr + 0x53U, 0xFFU);
                        }
                    }
                    if (pre_ae == 0U && n64_rd16u(ctx, work_vaddr + 0xAEU) != 0U) {
                        f32 d = (f32)sqrt((double)(dx * dx + dz * dz));
                        f32 nx = (d > 0.01f) ? (dx / d) : 0.0f;
                        f32 nz = (d > 0.01f) ? (dz / d) : 1.0f;
                        phys->kvx = nx * 16.0f;
                        phys->kvz = nz * 16.0f;
                        if (phys->vy < 12.0f) {
                            phys->vy = 12.0f;
                        }
                    }
                }
            }
        }

        {
            u32 mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
            if (mdl_arr != 0U && st->hmf_pool_vaddr != 0U) {
                s16 sh_hmf = (s16)n64_rd16s(ctx, mdl_arr + 2U);
                if (sh_hmf >= 0 && sh_hmf < N64_ABI_HMF_MAX && st->hmfs[sh_hmf].used) {
                    u32 sh_base = st->hmf_pool_vaddr + (u32)sh_hmf * N64_HMF_STRIDE;
                    f32 sh_y = (on_plat || !has_plat) ? (floor_y + 1.0f) : -10000.0f;
                    n64_wr_f32(ctx, sh_base + lay->hmf_pos_off + 0U, px);
                    n64_wr_f32(ctx, sh_base + lay->hmf_pos_off + 4U, sh_y);
                    n64_wr_f32(ctx, sh_base + lay->hmf_pos_off + 8U, pz);
                }
            }
        }
    }

    /* MP2 PlayerWork callback slot 1 (0x108): post-tick hook */
    if (st->game == N64_GAME_MP2) {
        cb1 = n64_rd32(ctx, work_vaddr + 0x108U);
        if (cb1 != 0U) {
            n64_invoke(ctx, cb1, obj_vaddr, 0U, 0U, 0U);
        }
    }
    if (pslot != NULL) {
        u32 done_off = (st->game == N64_GAME_MP1) ? 0xC0U : 0xD0U;
        if (pslot->player_idx >= 0) {
            if (N64PlayerMotionFinished(&pslot->host_obj)) {
                n64_wr16(ctx, work_vaddr + done_off, 0xFFFFU);
            }
        } else {
            s16 hmf_id = n64_abi_obj_hmf0(st, ctx, pslot);
            if (hmf_id >= 0 && st->hmfs[hmf_id].mp4_mdl >= 0 &&
                st->hmfs[hmf_id].mp4_mdl < HU3D_MODEL_MAX) {
                s16 mp4_m = st->hmfs[hmf_id].mp4_mdl;
                if (Hu3DData[mp4_m].motIdShift == -1 &&
                    (Hu3DData[mp4_m].motAttr & HU3D_MOTATTR_LOOP) == 0U &&
                    Hu3DData[mp4_m].motWork.end > 0.0f &&
                    Hu3DData[mp4_m].motWork.time >= (Hu3DData[mp4_m].motWork.end - 0.5f)) {
                    n64_wr16(ctx, work_vaddr + done_off, 0xFFFFU);
                }
            }
        }
    }
    ctx->r[4] = obj_vaddr;
    N64Abi_PlayerUpdate(ctx);
}

/* =========================================================================
 * Pass 3 Shared Helpers: Model Hook Attach, Stick Clamp, Vec*Mtx, GBI Loads
 * ========================================================================= */
static s32 n64_str_contains_ci(const char *hay, const char *needle)
{
    s32 i;
    s32 j;

    if (hay == NULL || needle == NULL || needle[0] == '\0') {
        return 0;
    }
    for (i = 0; hay[i] != '\0'; i++) {
        for (j = 0; needle[j] != '\0'; j++) {
            char c1 = hay[i + j];
            char c2 = needle[j];
            if (c1 == '\0') {
                return 0;
            }
            if (c1 >= 'A' && c1 <= 'Z') {
                c1 = (char)(c1 + ('a' - 'A'));
            }
            if (c2 >= 'A' && c2 <= 'Z') {
                c2 = (char)(c2 + ('a' - 'A'));
            }
            if (c1 != c2) {
                break;
            }
        }
        if (needle[j] == '\0') {
            return 1;
        }
    }
    return 0;
}

static s32 n64_guess_char_hook_slot(const char *name)
{
    if (n64_str_contains_ci(name, "r_hand") || n64_str_contains_ci(name, "hand_r")
        || n64_str_contains_ci(name, "rhand") || n64_str_contains_ci(name, "item_r")
        || n64_str_contains_ci(name, "item_hook") || n64_str_contains_ci(name, "itemhook")
        || n64_str_contains_ci(name, "right_hand") || n64_str_contains_ci(name, "te_r")) {
        return CHAR_HOOK_HAND_R;
    }
    if (n64_str_contains_ci(name, "l_hand") || n64_str_contains_ci(name, "hand_l")
        || n64_str_contains_ci(name, "lhand") || n64_str_contains_ci(name, "item_l")
        || n64_str_contains_ci(name, "left_hand") || n64_str_contains_ci(name, "te_l")) {
        return CHAR_HOOK_HAND_L;
    }
    if (n64_str_contains_ci(name, "r_foot") || n64_str_contains_ci(name, "foot_r")
        || n64_str_contains_ci(name, "rfoot") || n64_str_contains_ci(name, "asi_r")) {
        return CHAR_HOOK_FOOT_R;
    }
    if (n64_str_contains_ci(name, "l_foot") || n64_str_contains_ci(name, "foot_l")
        || n64_str_contains_ci(name, "lfoot") || n64_str_contains_ci(name, "asi_l")) {
        return CHAR_HOOK_FOOT_L;
    }
    if (n64_str_contains_ci(name, "head") || n64_str_contains_ci(name, "atama")
        || n64_str_contains_ci(name, "cap") || n64_str_contains_ci(name, "hat")) {
        return CHAR_HOOK_HEAD;
    }
    if (n64_str_contains_ci(name, "mouth") || n64_str_contains_ci(name, "kuchi")) {
        return CHAR_HOOK_MOUTH;
    }
    if (n64_str_contains_ci(name, "body") || n64_str_contains_ci(name, "waist")
        || n64_str_contains_ci(name, "koshi") || n64_str_contains_ci(name, "root")) {
        return CHAR_HOOK_BODY;
    }
    return -1;
}

/* MP3 0x8001EF6C / MP1 0x8002859C: Hu3DModelHookAttach(s16 childMdl, s16 parentMdl, const char *objName) */
void N64Abi_ModelHookAttach(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 child_hmf = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 parent_hmf = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    u32 name_vaddr = ctx->r[6];
    s16 child_mp4;
    s16 parent_mp4;
    char name[64];
    s32 i;

    ctx->r[2] = 0U;
    if (!st->initialized || st->layout == NULL) {
        return;
    }
    name[0] = '\0';
    if (name_vaddr != 0U) {
        for (i = 0; i < 63; i++) {
            u8 ch = (u8)n64_rd8u(ctx, name_vaddr + (u32)i);
            name[i] = (char)ch;
            if (ch == 0U) {
                break;
            }
        }
        name[63] = '\0';
    }
    if (st->hmf_pool_vaddr != 0U && child_hmf >= 0 && child_hmf < N64_ABI_HMF_MAX
        && parent_hmf >= 0 && parent_hmf < N64_ABI_HMF_MAX) {
        u32 child_base = st->hmf_pool_vaddr + (u32)child_hmf * N64_HMF_STRIDE;
        u32 parent_base = st->hmf_pool_vaddr + (u32)parent_hmf * N64_HMF_STRIDE;
        /* Clear stale world pos/rot on the child HMF when attaching to a parent bone */
        n64_wr_f32(ctx, child_base + st->layout->hmf_pos_off + 0U, 0.0f);
        n64_wr_f32(ctx, child_base + st->layout->hmf_pos_off + 4U, 0.0f);
        n64_wr_f32(ctx, child_base + st->layout->hmf_pos_off + 8U, 0.0f);
        n64_wr_f32(ctx, child_base + st->layout->hmf_rot_off + 0U, 0.0f);
        n64_wr_f32(ctx, child_base + st->layout->hmf_rot_off + 4U, 0.0f);
        n64_wr_f32(ctx, child_base + st->layout->hmf_rot_off + 8U, 0.0f);
        if (st->game == N64_GAME_MP3) {
            u32 parent_ptr = n64_rd32(ctx, parent_base + 0x64U);
            n64_wr32(ctx, child_base + 0x68U, parent_ptr);
        }
    }
    child_mp4 = n64_abi_hmf_to_mp4(st, child_hmf);
    parent_mp4 = n64_abi_hmf_to_mp4(st, parent_hmf);
    if (child_mp4 < 0 || parent_mp4 < 0 || child_mp4 == parent_mp4 || name[0] == '\0') {
        return;
    }
    if (st->hmfs[parent_hmf].is_char && st->hmfs[parent_hmf].char_no >= 0) {
        s32 slot = n64_guess_char_hook_slot(name);
        if (st->game == N64_GAME_MP2 && (st->ovl_id == 50 || st->ovl_id == 45) &&
            strcmp(name, "item_hook") == 0) {
            /* Drive Sneak 'n' Snore barrels (m250) and Honeycomb Havoc baskets (m245) in world
             * space in N64AbiSyncOut so props stay upright & centered across all character rigs. */
            st->hmfs[child_hmf].hook_char = st->hmfs[parent_hmf].char_no;
            st->hmfs[child_hmf].hook_slot = CHAR_HOOK_BODY;
            return;
        }
        if (slot >= 0) {
            Vec zero;
            zero.x = 0.0f;
            zero.y = 0.0f;
            zero.z = 0.0f;
            if (CharHookAttach((s32)st->hmfs[parent_hmf].char_no, slot, child_mp4, &zero, &zero)) {
                st->hmfs[child_hmf].hook_char = st->hmfs[parent_hmf].char_no;
                st->hmfs[child_hmf].hook_slot = (s8)slot;
                if (st->game == N64_GAME_MP2 && st->ovl_id == 50 && slot == CHAR_HOOK_BODY) {
                    const char *hname = CharHookNameGet((s32)st->hmfs[parent_hmf].char_no, slot);
                    if (hname != NULL) {
                        HSFOBJECT *hobj = Hu3DModelObjPtrGet(parent_mp4, (char *)hname);
                        if (hobj != NULL && hobj->constData != NULL) {
                            ((HSFCONSTDATA *)hobj->constData)->attr |= HU3D_CONST_MP7_UPRIGHT;
                        }
                    }
                }
                return;
            }
        }
    }
    if (Hu3DData[parent_mp4].hsf != NULL) {
        Hu3DModelHookSet(parent_mp4, name, child_mp4);
        Hu3DModelPosSet(child_mp4, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(child_mp4, 0.0f, 0.0f, 0.0f);
    }
}

/* MP1 0x80009D48 / MP3 0x800E2308: StickClamp60(s16 *sx, s16 *sy) */
void N64Abi_StickClamp60(N64CpuCtx *ctx)
{
    u32 x_addr = ctx->r[4];
    u32 y_addr = ctx->r[5];
    f32 x;
    f32 y;
    f32 len;

    if (x_addr == 0U || y_addr == 0U) {
        return;
    }
    x = (f32)(s16)n64_rd16s(ctx, x_addr);
    y = (f32)(s16)n64_rd16s(ctx, y_addr);
    len = (f32)sqrt((double)(x * x + y * y));
    if (len > 60.0f) {
        f32 scale = 60.0f / len;
        n64_wr16(ctx, x_addr, (u16)(s16)(x * scale));
        n64_wr16(ctx, y_addr, (u16)(s16)(y * scale));
    }
}

/* MP3 0x800E2B58: MtxMulVec3x3InPlace(MtxF *m, Vec *v) */
void N64Abi_MtxMulVec3x3InPlace(N64CpuCtx *ctx)
{
    u32 m = ctx->r[4];
    u32 v = ctx->r[5];
    f32 x, y, z, ox, oy, oz;

    if (m == 0U || v == 0U) {
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    y = n64_rd_f32(ctx, v + 4U);
    z = n64_rd_f32(ctx, v + 8U);
    ox = x * n64_rd_f32(ctx, m + 0x00U) + y * n64_rd_f32(ctx, m + 0x10U) + z * n64_rd_f32(ctx, m + 0x20U);
    oy = x * n64_rd_f32(ctx, m + 0x04U) + y * n64_rd_f32(ctx, m + 0x14U) + z * n64_rd_f32(ctx, m + 0x24U);
    oz = x * n64_rd_f32(ctx, m + 0x08U) + y * n64_rd_f32(ctx, m + 0x18U) + z * n64_rd_f32(ctx, m + 0x28U);
    n64_wr_f32(ctx, v + 0U, ox);
    n64_wr_f32(ctx, v + 4U, oy);
    n64_wr_f32(ctx, v + 8U, oz);
}

/* MP3 0x800E2BD4: MtxMulPointInPlace(MtxF *m, Vec *v) */
void N64Abi_MtxMulPointInPlace(N64CpuCtx *ctx)
{
    u32 m = ctx->r[4];
    u32 v = ctx->r[5];
    f32 x, y, z, ox, oy, oz;

    if (m == 0U || v == 0U) {
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    y = n64_rd_f32(ctx, v + 4U);
    z = n64_rd_f32(ctx, v + 8U);
    ox = x * n64_rd_f32(ctx, m + 0x00U) + y * n64_rd_f32(ctx, m + 0x10U)
        + z * n64_rd_f32(ctx, m + 0x20U) + n64_rd_f32(ctx, m + 0x30U);
    oy = x * n64_rd_f32(ctx, m + 0x04U) + y * n64_rd_f32(ctx, m + 0x14U)
        + z * n64_rd_f32(ctx, m + 0x24U) + n64_rd_f32(ctx, m + 0x34U);
    oz = x * n64_rd_f32(ctx, m + 0x08U) + y * n64_rd_f32(ctx, m + 0x18U)
        + z * n64_rd_f32(ctx, m + 0x28U) + n64_rd_f32(ctx, m + 0x38U);
    n64_wr_f32(ctx, v + 0U, ox);
    n64_wr_f32(ctx, v + 4U, oy);
    n64_wr_f32(ctx, v + 8U, oz);
}

/* MP3 0x800E2C68: MtxMulPointYInPlace(MtxF *m, Vec *v) */
void N64Abi_MtxMulPointYInPlace(N64CpuCtx *ctx)
{
    u32 m = ctx->r[4];
    u32 v = ctx->r[5];
    f32 x, y, z, oy;

    if (m == 0U || v == 0U) {
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    y = n64_rd_f32(ctx, v + 4U);
    z = n64_rd_f32(ctx, v + 8U);
    oy = x * n64_rd_f32(ctx, m + 0x04U) + y * n64_rd_f32(ctx, m + 0x14U)
        + z * n64_rd_f32(ctx, m + 0x24U) + n64_rd_f32(ctx, m + 0x34U);
    n64_wr_f32(ctx, v + 4U, oy);
}

/* MP3 0x800341D0 / MP1 0x8003A060: gDPLoadTextureTile(Gfx **pkt, timg, fmt, siz, ...) */
void N64Abi_GfxLoadTexTile(N64CpuCtx *ctx)
{
    static const u32 tile_bpt[4] = { 0U, 1U, 2U, 2U };
    u32 pkt_ptr = ctx->r[4];
    u32 timg = ctx->r[5];
    u32 fmt = ctx->r[6] & 7U;
    u32 siz = ctx->r[7] & 3U;
    u32 width = N64AbiArgStack32(ctx, 4);
    u32 uls = N64AbiArgStack32(ctx, 6);
    u32 ult = N64AbiArgStack32(ctx, 7);
    u32 lrs = N64AbiArgStack32(ctx, 8);
    u32 lrt = N64AbiArgStack32(ctx, 9);
    u32 pal = N64AbiArgStack32(ctx, 10) & 0xFU;
    u32 cms = N64AbiArgStack32(ctx, 11) & 3U;
    u32 cmt = N64AbiArgStack32(ctx, 12) & 3U;
    u32 masks = N64AbiArgStack32(ctx, 13) & 0xFU;
    u32 maskt = N64AbiArgStack32(ctx, 14) & 0xFU;
    u32 shifts = N64AbiArgStack32(ctx, 15) & 0xFU;
    u32 shiftt = N64AbiArgStack32(ctx, 16) & 0xFU;
    u32 dl;
    u32 line;
    u32 tile_w1;

    if (pkt_ptr == 0U) {
        return;
    }
    dl = n64_rd32(ctx, pkt_ptr);
    if (dl == 0U) {
        return;
    }
    line = ((((lrs - uls + 1U) * tile_bpt[siz]) + 7U) >> 3) & 0x1FFU;
    tile_w1 = (cmt << 18) | (maskt << 14) | (shiftt << 10) | (cms << 8) | (masks << 4) | shifts;

    /* 1. G_SETTIMG */
    n64_wr32(ctx, dl + 0x00U, 0xFD000000U | (fmt << 21) | (siz << 19) | ((width - 1U) & 0xFFFU));
    n64_wr32(ctx, dl + 0x04U, timg);
    /* 2. G_SETTILE (load tile 7) */
    n64_wr32(ctx, dl + 0x08U, 0xF5000000U | (fmt << 21) | (siz << 19) | (line << 9));
    n64_wr32(ctx, dl + 0x0CU, 0x07000000U | tile_w1);
    /* 3. G_RDPLOADSYNC */
    n64_wr32(ctx, dl + 0x10U, 0xE6000000U);
    n64_wr32(ctx, dl + 0x14U, 0U);
    /* 4. G_LOADTILE */
    n64_wr32(ctx, dl + 0x18U, 0xF4000000U | (((uls << 2) & 0xFFFU) << 12) | ((ult << 2) & 0xFFFU));
    n64_wr32(ctx, dl + 0x1CU, 0x07000000U | (((lrs << 2) & 0xFFFU) << 12) | ((lrt << 2) & 0xFFFU));
    /* 5. G_RDPPIPESYNC */
    n64_wr32(ctx, dl + 0x20U, 0xE7000000U);
    n64_wr32(ctx, dl + 0x24U, 0U);
    /* 6. G_SETTILE (render tile 0) */
    n64_wr32(ctx, dl + 0x28U, 0xF5000000U | (fmt << 21) | (siz << 19) | (line << 9));
    n64_wr32(ctx, dl + 0x2CU, (pal << 20) | tile_w1);
    /* 7. G_SETTILESIZE */
    n64_wr32(ctx, dl + 0x30U, 0xF2000000U | (((uls << 2) & 0xFFFU) << 12) | ((ult << 2) & 0xFFFU));
    n64_wr32(ctx, dl + 0x34U, (((lrs << 2) & 0xFFFU) << 12) | ((lrt << 2) & 0xFFFU));
    n64_wr32(ctx, pkt_ptr, dl + 0x38U);
}

/* MP3 0x8003465C: gDPLoadTextureBlock(Gfx **pkt, timg, fmt, siz, w, h, uls, ult, lrs, lrt, ...) */
void N64Abi_GfxLoadTexBlock(N64CpuCtx *ctx)
{
    static const u32 line_bpt[4] = { 0U, 1U, 2U, 4U };
    static const u32 tile_bpt[4] = { 0U, 1U, 2U, 2U };
    static const u32 load_siz[4] = { 2U, 2U, 2U, 3U };
    static const u32 tex_incr[4] = { 3U, 1U, 0U, 0U };
    static const u32 tex_shft[4] = { 2U, 1U, 0U, 0U };
    u32 pkt_ptr = ctx->r[4];
    u32 timg = ctx->r[5];
    u32 fmt = ctx->r[6] & 7U;
    u32 siz = ctx->r[7] & 3U;
    u32 width = N64AbiArgStack32(ctx, 4);
    u32 height = N64AbiArgStack32(ctx, 5);
    u32 uls = N64AbiArgStack32(ctx, 6);
    u32 ult = N64AbiArgStack32(ctx, 7);
    u32 lrs = N64AbiArgStack32(ctx, 8);
    u32 lrt = N64AbiArgStack32(ctx, 9);
    u32 pal = N64AbiArgStack32(ctx, 10) & 0xFU;
    u32 cms = N64AbiArgStack32(ctx, 11) & 3U;
    u32 cmt = N64AbiArgStack32(ctx, 12) & 3U;
    u32 masks = N64AbiArgStack32(ctx, 13) & 0xFU;
    u32 maskt = N64AbiArgStack32(ctx, 14) & 0xFU;
    u32 shifts = N64AbiArgStack32(ctx, 15) & 0xFU;
    u32 shiftt = N64AbiArgStack32(ctx, 16) & 0xFU;
    u32 dl;
    u32 words_per_row;
    u32 dxt;
    u32 texels;
    u32 line;
    u32 tile_w1;

    if (pkt_ptr == 0U) {
        return;
    }
    dl = n64_rd32(ctx, pkt_ptr);
    if (dl == 0U) {
        return;
    }
    if (siz > 0U) {
        timg += (width * ult) << (siz - 1U);
    }
    words_per_row = (width * line_bpt[siz]) >> 3;
    dxt = (words_per_row == 0U) ? 0x800U : ((words_per_row + 0x7FFU) / words_per_row);
    texels = ((width * height + tex_incr[siz]) >> tex_shft[siz]) - 1U;
    if (texels >= 0x800U) {
        texels = 0x7FFU;
    }
    line = (((width * tile_bpt[siz]) + 7U) >> 3) & 0x1FFU;
    tile_w1 = (cmt << 18) | (maskt << 14) | (shiftt << 10) | (cms << 8) | (masks << 4) | shifts;

    /* 1. G_SETTIMG */
    n64_wr32(ctx, dl + 0x00U, 0xFD000000U | (fmt << 21) | (load_siz[siz] << 19));
    n64_wr32(ctx, dl + 0x04U, timg);
    /* 2. G_SETTILE (load tile 7) */
    n64_wr32(ctx, dl + 0x08U, 0xF5000000U | (fmt << 21) | (load_siz[siz] << 19));
    n64_wr32(ctx, dl + 0x0CU, 0x07000000U | tile_w1);
    /* 3. G_RDPLOADSYNC */
    n64_wr32(ctx, dl + 0x10U, 0xE6000000U);
    n64_wr32(ctx, dl + 0x14U, 0U);
    /* 4. G_LOADBLOCK */
    n64_wr32(ctx, dl + 0x18U, 0xF3000000U);
    n64_wr32(ctx, dl + 0x1CU, 0x07000000U | ((texels & 0xFFFU) << 12) | (dxt & 0xFFFU));
    /* 5. G_RDPPIPESYNC */
    n64_wr32(ctx, dl + 0x20U, 0xE7000000U);
    n64_wr32(ctx, dl + 0x24U, 0U);
    /* 6. G_SETTILE (render tile 0) */
    n64_wr32(ctx, dl + 0x28U, 0xF5000000U | (fmt << 21) | (siz << 19) | (line << 9));
    n64_wr32(ctx, dl + 0x2CU, (pal << 20) | tile_w1);
    /* 7. G_SETTILESIZE */
    n64_wr32(ctx, dl + 0x30U, 0xF2000000U | (((uls << 2) & 0xFFFU) << 12) | ((ult << 2) & 0xFFFU));
    n64_wr32(ctx, dl + 0x34U, (((lrs << 2) & 0xFFFU) << 12) | ((lrt << 2) & 0xFFFU));
    n64_wr32(ctx, pkt_ptr, dl + 0x38U);
}

/* MP3 0x80034998: gDPLoadTextureBlock_4b(Gfx **pkt, timg, fmt, w, h, uls, ult, lrs, lrt, ...) */
void N64Abi_GfxLoadTexBlock4b(N64CpuCtx *ctx)
{
    u32 pkt_ptr = ctx->r[4];
    u32 timg = ctx->r[5];
    u32 fmt = ctx->r[6] & 7U;
    u32 width = ctx->r[7];
    u32 height = N64AbiArgStack32(ctx, 4);
    u32 uls = N64AbiArgStack32(ctx, 5);
    u32 ult = N64AbiArgStack32(ctx, 6);
    u32 lrs = N64AbiArgStack32(ctx, 7);
    u32 lrt = N64AbiArgStack32(ctx, 8);
    u32 pal = N64AbiArgStack32(ctx, 9) & 0xFU;
    u32 cms = N64AbiArgStack32(ctx, 10) & 3U;
    u32 cmt = N64AbiArgStack32(ctx, 11) & 3U;
    u32 masks = N64AbiArgStack32(ctx, 12) & 0xFU;
    u32 maskt = N64AbiArgStack32(ctx, 13) & 0xFU;
    u32 shifts = N64AbiArgStack32(ctx, 14) & 0xFU;
    u32 shiftt = N64AbiArgStack32(ctx, 15) & 0xFU;
    u32 dl;
    u32 words_per_row;
    u32 dxt;
    u32 texels;
    u32 line;
    u32 tile_w1;

    if (pkt_ptr == 0U) {
        return;
    }
    dl = n64_rd32(ctx, pkt_ptr);
    if (dl == 0U) {
        return;
    }
    timg += (width * ult) >> 1;
    words_per_row = width >> 4;
    dxt = (words_per_row == 0U) ? 0x800U : ((words_per_row + 0x7FFU) / words_per_row);
    texels = ((width * height + 3U) >> 2) - 1U;
    if (texels >= 0x800U) {
        texels = 0x7FFU;
    }
    line = (((width >> 1) + 7U) >> 3) & 0x1FFU;
    tile_w1 = (cmt << 18) | (maskt << 14) | (shiftt << 10) | (cms << 8) | (masks << 4) | shifts;

    /* 1. G_SETTIMG (16b load) */
    n64_wr32(ctx, dl + 0x00U, 0xFD100000U | (fmt << 21));
    n64_wr32(ctx, dl + 0x04U, timg);
    /* 2. G_SETTILE (load tile 7, 16b) */
    n64_wr32(ctx, dl + 0x08U, 0xF5100000U | (fmt << 21));
    n64_wr32(ctx, dl + 0x0CU, 0x07000000U | tile_w1);
    /* 3. G_RDPLOADSYNC */
    n64_wr32(ctx, dl + 0x10U, 0xE6000000U);
    n64_wr32(ctx, dl + 0x14U, 0U);
    /* 4. G_LOADBLOCK */
    n64_wr32(ctx, dl + 0x18U, 0xF3000000U);
    n64_wr32(ctx, dl + 0x1CU, 0x07000000U | ((texels & 0xFFFU) << 12) | (dxt & 0xFFFU));
    /* 5. G_RDPPIPESYNC */
    n64_wr32(ctx, dl + 0x20U, 0xE7000000U);
    n64_wr32(ctx, dl + 0x24U, 0U);
    /* 6. G_SETTILE (render tile 0, 4b) */
    n64_wr32(ctx, dl + 0x28U, 0xF5000000U | (fmt << 21) | (line << 9));
    n64_wr32(ctx, dl + 0x2CU, (pal << 20) | tile_w1);
    /* 7. G_SETTILESIZE */
    n64_wr32(ctx, dl + 0x30U, 0xF2000000U | (((uls << 2) & 0xFFFU) << 12) | ((ult << 2) & 0xFFFU));
    n64_wr32(ctx, dl + 0x34U, (((lrs << 2) & 0xFFFU) << 12) | ((lrt << 2) & 0xFFFU));
    n64_wr32(ctx, pkt_ptr, dl + 0x38U);
}

/* =========================================================================
 * Pass 4 Shared ROM-Verified ABI Primitives (MP1 / MP2 / MP3)
 * ========================================================================= */

/* MP3 0x8001C114: Hu3DModelPosGet(s16 mdl, Vec *out) */
void N64Abi_ModelPosGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    const N64AbiLayout *lay = st->layout;
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 out_vaddr = ctx->r[5];

    if (out_vaddr == 0U) {
        return;
    }
    if (st->hmf_pool_vaddr != 0U && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE + lay->hmf_pos_off;
        n64_wr32(ctx, out_vaddr + 0U, n64_rd32(ctx, base + 0U));
        n64_wr32(ctx, out_vaddr + 4U, n64_rd32(ctx, base + 4U));
        n64_wr32(ctx, out_vaddr + 8U, n64_rd32(ctx, base + 8U));
    } else {
        n64_wr32(ctx, out_vaddr + 0U, 0U);
        n64_wr32(ctx, out_vaddr + 4U, 0U);
        n64_wr32(ctx, out_vaddr + 8U, 0U);
    }
}

/* MP2 0x8001A96C / MP3 0x8000BEAC: EsprColorSet(u16 slot, u8 r, u8 g, u8 b) */
void N64Abi_EsprColorSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);
    u8 r = (u8)(ctx->r[5] & 0xFFU);
    u8 g = (u8)(ctx->r[6] & 0xFFU);
    u8 b = (u8)(ctx->r[7] & 0xFFU);

    if (slot >= 0 && slot < st->espr_cnt && st->esprs[slot].mp4_spr_grp >= 0) {
        HuSprColorSet(st->esprs[slot].mp4_spr_grp, 0, r, g, b);
    }
}

/* MP1 0x800191F8 / MP2 0x8001AC44: EsprKill(u16 slot) */
void N64Abi_EsprKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 slot = (s16)(ctx->r[4] & 0xFFFFU);

    if (slot >= 0 && slot < st->espr_cnt) {
        if (st->esprs[slot].mp4_spr_grp >= 0) {
            HuSprGrpKill(st->esprs[slot].mp4_spr_grp);
            st->esprs[slot].mp4_spr_grp = -1;
        }
        st->esprs[slot].used = 0;
        if (st->espr_slots_vaddr != 0U) {
            n64_wr16(ctx, st->espr_slots_vaddr + (u32)slot * 0x24U, 0U);
        }
    }
}

/* MP3 0x80047CDC: omAddObjToGroup(u16 group, omObjData *obj) */
void N64Abi_omAddObjToGroup(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 group = (s16)(ctx->r[4] & 0xFFFFU);
    u32 obj_vaddr = ctx->r[5];

    if (obj_vaddr != 0U && group >= 0 && group < N64_ABI_GROUP_MAX &&
        n64AbiGroups[group].objs_vaddr != 0U) {
        u32 g;
        N64AbiGroup *grp = &n64AbiGroups[group];
        for (g = 0U; g < (u32)grp->max; g++) {
            if (n64_rd32(ctx, grp->objs_vaddr + g * 4U) == 0U) {
                u32 gbase = 0U;
                n64_wr32(ctx, grp->objs_vaddr + g * 4U, obj_vaddr);
                n64_wr16(ctx, obj_vaddr + 0x0CU, (u16)group);
                n64_wr16(ctx, obj_vaddr + 0x0EU, (u16)g);
                grp->count++;
                if (st->game == N64_GAME_MP1) {
                    gbase = 0x800ED618U;
                } else if (st->game == N64_GAME_MP2) {
                    gbase = 0x800F9400U;
                } else if (st->game == N64_GAME_MP3) {
                    gbase = 0x800CD1E0U;
                }
                if (gbase != 0U) {
                    n64_wr16(ctx, gbase + (u32)group * 16U, grp->count);
                }
                break;
            }
        }
    }
}

/* MP1 0x8005D4E0 / MP2 0x80076724: omSetObjPrio(omObjData *obj, s16 prio) */
void N64Abi_omSetObjPrio(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 obj_vaddr = ctx->r[4];
    s16 prio = (s16)(ctx->r[5] & 0xFFFFU);
    N64AbiObj *slot;

    if (obj_vaddr == 0U) {
        return;
    }
    n64_wr16(ctx, obj_vaddr + 0x04U, (u16)prio);
    slot = n64_abi_find_obj(st, obj_vaddr);
    if (slot == NULL || slot->prio == prio) {
        return;
    }
    if (slot->prev != -1) {
        st->objs[slot->prev].next = slot->next;
    } else {
        st->obj_first = slot->next;
    }
    if (slot->next != -1) {
        st->objs[slot->next].prev = slot->prev;
    } else {
        st->obj_last = slot->prev;
    }
    slot->prev = -1;
    slot->next = -1;
    slot->prio = prio;
    n64_abi_insert_obj(st, slot);
    n64_wr16(ctx, obj_vaddr + 0x06U, (u16)slot->prev);
    n64_wr16(ctx, obj_vaddr + 0x08U, (u16)slot->next);
}

/* MP1 0x8005DB84: omSetGroupObjFlag(s16 group, u32 bits) */
void N64Abi_omSetGroupObjFlag(N64CpuCtx *ctx)
{
    s16 group = (s16)(ctx->r[4] & 0xFFFFU);
    u32 bits = ctx->r[5];

    if (group >= 0 && group < N64_ABI_GROUP_MAX && n64AbiGroups[group].objs_vaddr != 0U) {
        u32 g;
        N64AbiGroup *grp = &n64AbiGroups[group];
        for (g = 0U; g < (u32)grp->max; g++) {
            u32 obj_vaddr = n64_rd32(ctx, grp->objs_vaddr + g * 4U);
            if (obj_vaddr != 0U) {
                u32 cur = n64_rd32(ctx, obj_vaddr + 0x10U);
                n64_wr32(ctx, obj_vaddr + 0x10U, cur | bits);
            }
        }
    }
}

/* MP1 0x8006765C / MP3 0x80055588: HuSprClipOriginSet(grp, mem, x, y) */
void N64Abi_HuSprClipOriginSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u32 off = (st->game == N64_GAME_MP1) ? 0x2CU : 0x30U;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        st->spr_grps[grp].spr_vaddr[member] != 0U) {
        u32 sv = st->spr_grps[grp].spr_vaddr[member];
        n64_wr32(ctx, sv + off + 0U, ctx->r[6]);
        n64_wr32(ctx, sv + off + 4U, ctx->r[7]);
    }
}

/* MP1 0x8006768C / MP3 0x800555B8: HuSprClipSizeSet(grp, mem, w, h) */
void N64Abi_HuSprClipSizeSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u32 off = (st->game == N64_GAME_MP1) ? 0x34U : 0x38U;

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        st->spr_grps[grp].spr_vaddr[member] != 0U) {
        u32 sv = st->spr_grps[grp].spr_vaddr[member];
        n64_wr16(ctx, sv + off + 0U, (u16)(ctx->r[6] & 0xFFFFU));
        n64_wr16(ctx, sv + off + 2U, (u16)(ctx->r[7] & 0xFFFFU));
    }
}

/* MP1 0x8006761C: HuSprClipRectSet(grp, mem, x, y, w, h) */
void N64Abi_HuSprClipRectSet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        st->spr_grps[grp].spr_vaddr[member] != 0U) {
        u32 sv = st->spr_grps[grp].spr_vaddr[member];
        n64_wr16(ctx, sv + 0x38U, (u16)(ctx->r[6] & 0xFFFFU));
        n64_wr16(ctx, sv + 0x3AU, (u16)(ctx->r[7] & 0xFFFFU));
        n64_wr16(ctx, sv + 0x3CU, (u16)(N64AbiArgStack32(ctx, 4) & 0xFFFFU));
        n64_wr16(ctx, sv + 0x3EU, (u16)(N64AbiArgStack32(ctx, 5) & 0xFFFFU));
    }
}

/* MP2 0x800823B0: HuSprWork58Set(grp, mem, val) -> writes spr+0x58 */
void N64Abi_HuSprWork58Set(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX &&
        st->spr_grps[grp].spr_vaddr[member] != 0U) {
        n64_wr32(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x58U, ctx->r[6]);
    }
}

/* MP2 0x80082314: HuSprBankGet(grp, mem) -> lbu spr+0x88 */
void N64Abi_HuSprBankGet(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    if (grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        u32 v = (u32)st->spr_grps[grp].member_anim_stat[member];
        if (st->spr_grps[grp].spr_vaddr[member] != 0U) {
            v |= n64_rd8u(ctx, st->spr_grps[grp].spr_vaddr[member] + 0x88U);
        }
        ctx->r[2] = v;
    } else {
        ctx->r[2] = 0U;
    }
}

/* MP2 0x8002662C / MP3 0x80018ACC: piecewise quadratic spline evaluator
 * f32 SplineEvalF(const f32 y[4], const f32 x[4], f32 t) */
void N64Abi_SplineEvalF(N64CpuCtx *ctx)
{
    u32 y_ptr = ctx->r[4];
    u32 x_ptr = ctx->r[5];
    f32 t = n64_bits_to_f32(ctx->r[6]);
    f32 y0, y1, y2, y3;
    f32 x0, x1, x2, x3;
    f32 s0, s1;
    f32 mid_x, ds, x_cross;
    s32 use_quad;
    f32 mid_y, mid_s;
    f32 xa, xb, ya, yb, sa, sb;
    f32 dx, dt, d_s, res;

    if (y_ptr == 0U || x_ptr == 0U) {
        n64_set_f32(ctx, 0, 0.0f);
        return;
    }
    y0 = n64_rd_f32(ctx, y_ptr + 0x0U);
    y1 = n64_rd_f32(ctx, y_ptr + 0x4U);
    y2 = n64_rd_f32(ctx, y_ptr + 0x8U);
    y3 = n64_rd_f32(ctx, y_ptr + 0xCU);
    if (y0 == y1 && y0 == y2 && y0 == y3) {
        n64_set_f32(ctx, 0, y0);
        return;
    }
    x0 = n64_rd_f32(ctx, x_ptr + 0x0U);
    x1 = n64_rd_f32(ctx, x_ptr + 0x4U);
    x2 = n64_rd_f32(ctx, x_ptr + 0x8U);
    x3 = n64_rd_f32(ctx, x_ptr + 0xCU);

    s0 = 0.5f * ((y1 - y0) / (x1 - x0) + (y2 - y1) / (x2 - x1));
    s1 = 0.5f * ((y2 - y1) / (x2 - x1) + (y3 - y2) / (x3 - x2));
    mid_x = 0.5f * (x2 + x1);
    ds = s1 - s0;
    use_quad = 0;
    if (ds != 0.0f) {
        x_cross = (s1 * x2 - s0 * x1 - (y2 - y1)) / ds;
        if (x1 <= x_cross && x_cross <= x2) {
            use_quad = 1;
        }
    }
    if (use_quad) {
        f32 h = mid_x - x1;
        f32 span = x2 - x1;
        f32 b = (y2 - y1) / span - ds * 0.5f;
        mid_y = (ds / (span + span)) * h * h + b * h + y1;
        mid_s = (ds / span) * h + b;
    } else {
        f32 h = mid_x - x1;
        f32 span = x2 - x1;
        f32 ratio = h / span;
        mid_y = (y2 + y1) * ratio;
        mid_s = (2.0f * (y2 - y1)) / span - (s1 + s0) * ratio;
    }
    if (t < mid_x) {
        xa = x1;
        xb = mid_x;
        ya = y1;
        yb = mid_y;
        sa = s0;
        sb = mid_s;
    } else {
        xa = mid_x;
        xb = x2;
        ya = mid_y;
        yb = y2;
        sa = mid_s;
        sb = s1;
    }
    d_s = sb - sa;
    dx = xb - xa;
    dt = t - xa;
    res = (d_s / (dx + dx)) * dt * dt + ((yb - ya) / dx - d_s * 0.5f) * dt + ya;
    n64_set_f32(ctx, 0, res);
}

/* MP3 0x80088700: guScaleF(float mf[4][4], float x, float y, float z) */
void N64Abi_guScaleF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    s32 i;

    if (mf == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        n64_wr32(ctx, mf + (u32)(i * 4), 0U);
    }
    n64_wr32(ctx, mf + 0x00U, ctx->r[5]);
    n64_wr32(ctx, mf + 0x14U, ctx->r[6]);
    n64_wr32(ctx, mf + 0x28U, ctx->r[7]);
    n64_wr_f32(ctx, mf + 0x3CU, 1.0f);
}

/* MP2 0x800B2400: guPositionF(mf, r, p, h, s, x, y, z) */
void N64Abi_guPositionF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 r = n64_bits_to_f32(ctx->r[5]);
    f32 p = n64_bits_to_f32(ctx->r[6]);
    f32 h = n64_bits_to_f32(ctx->r[7]);
    f32 sc = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 tx = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 ty = n64_bits_to_f32(N64AbiArgStack32(ctx, 6));
    f32 tz = n64_bits_to_f32(N64AbiArgStack32(ctx, 7));
    f32 sr, cr, sp, cp, sh, ch;

    if (mf == 0U) {
        return;
    }
    sr = N64Sind(r);
    cr = N64Cosd(r);
    sp = N64Sind(p);
    cp = N64Cosd(p);
    sh = N64Sind(h);
    ch = N64Cosd(h);

    n64_wr_f32(ctx, mf + 0x00U, (cp * ch) * sc);
    n64_wr_f32(ctx, mf + 0x04U, (cp * sh) * sc);
    n64_wr_f32(ctx, mf + 0x08U, (-sp) * sc);
    n64_wr_f32(ctx, mf + 0x0CU, 0.0f);

    n64_wr_f32(ctx, mf + 0x10U, (sr * sp * ch - cr * sh) * sc);
    n64_wr_f32(ctx, mf + 0x14U, (sr * sp * sh + cr * ch) * sc);
    n64_wr_f32(ctx, mf + 0x18U, (sr * cp) * sc);
    n64_wr_f32(ctx, mf + 0x1CU, 0.0f);

    n64_wr_f32(ctx, mf + 0x20U, (cr * sp * ch + sr * sh) * sc);
    n64_wr_f32(ctx, mf + 0x24U, (cr * sp * sh - sr * ch) * sc);
    n64_wr_f32(ctx, mf + 0x28U, (cr * cp) * sc);
    n64_wr_f32(ctx, mf + 0x2CU, 0.0f);

    n64_wr_f32(ctx, mf + 0x30U, tx);
    n64_wr_f32(ctx, mf + 0x34U, ty);
    n64_wr_f32(ctx, mf + 0x38U, tz);
    n64_wr_f32(ctx, mf + 0x3CU, 1.0f);
}

/* MP2 0x800B1C70: guPerspective(Mtx *m, u16 *perspNorm, fovy, aspect, near, far, scale) */
void N64Abi_guPerspective(N64CpuCtx *ctx)
{
    u32 m_addr = ctx->r[4];
    u32 pn_addr = ctx->r[5];
    f32 fovy = n64_bits_to_f32(ctx->r[6]);
    f32 aspect = n64_bits_to_f32(ctx->r[7]);
    f32 near_z = n64_bits_to_f32(N64AbiArgStack32(ctx, 4));
    f32 far_z = n64_bits_to_f32(N64AbiArgStack32(ctx, 5));
    f32 scale = n64_bits_to_f32(N64AbiArgStack32(ctx, 6));
    f32 mf[16];
    f32 s, c, cot, nf;
    s32 i;

    if (m_addr == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        mf[i] = 0.0f;
    }
    s = N64Sind(fovy * 0.5f);
    c = N64Cosd(fovy * 0.5f);
    cot = (s != 0.0f) ? (c / s) : 1.0f;
    nf = near_z - far_z;
    if (nf == 0.0f) {
        nf = -1.0f;
    }
    mf[0] = (aspect != 0.0f) ? (cot / aspect) * scale : cot * scale;
    mf[5] = cot * scale;
    mf[10] = ((near_z + far_z) / nf) * scale;
    mf[11] = -scale;
    mf[14] = ((2.0f * near_z * far_z) / nf) * scale;
    mf[15] = 0.0f;

    if (pn_addr != 0U) {
        u16 pn;
        if (near_z + far_z <= 2.0f) {
            pn = 65535U;
        } else {
            f32 v = (f32)(1 << 17) / (near_z + far_z);
            pn = (v <= 0.0f) ? 1U : (u16)v;
        }
        n64_wr16(ctx, pn_addr, pn);
    }
    for (i = 0; i < 16; i++) {
        s32 fixed = (s32)(mf[i] * 65536.0f);
        n64_wr16(ctx, m_addr + (u32)(i * 2), (u16)((u32)fixed >> 16));
        n64_wr16(ctx, m_addr + 0x20U + (u32)(i * 2), (u16)((u32)fixed & 0xFFFFU));
    }
}

/* MP1 0x80022CCC: MtxRotZF(MtxF *mf, f32 deg) */
void N64Abi_MtxRotZF(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    f32 deg = n64_bits_to_f32(ctx->r[5]);
    f32 s, c;
    s32 j;

    if (mf == 0U) {
        return;
    }
    s = N64Sind(deg);
    c = N64Cosd(deg);
    for (j = 0; j < 3; j++) {
        f32 r0 = n64_rd_f32(ctx, mf + (u32)((0 + j) * 4));
        f32 r1 = n64_rd_f32(ctx, mf + (u32)((4 + j) * 4));
        n64_wr_f32(ctx, mf + (u32)((0 + j) * 4), c * r0 + s * r1);
        n64_wr_f32(ctx, mf + (u32)((4 + j) * 4), -s * r0 + c * r1);
    }
}

/* MP2 0x8001B170 / MP1 0x800196A0: MtxInvAffine4x4F(const MtxF *src, MtxF *dst) */
void N64Abi_MtxInvAffine4x4F(N64CpuCtx *ctx)
{
    u32 src = ctx->r[4];
    u32 dst = ctx->r[5];
    f32 m00, m01, m02, m10, m11, m12, m20, m21, m22, tx, ty, tz;
    f32 c00, c01, c02, c10, c11, c12, c20, c21, c22;
    f32 det, inv;
    f32 r00, r01, r02, r10, r11, r12, r20, r21, r22;

    if (src == 0U || dst == 0U) {
        return;
    }
    m00 = n64_rd_f32(ctx, src + 0x00U);
    m01 = n64_rd_f32(ctx, src + 0x04U);
    m02 = n64_rd_f32(ctx, src + 0x08U);
    m10 = n64_rd_f32(ctx, src + 0x10U);
    m11 = n64_rd_f32(ctx, src + 0x14U);
    m12 = n64_rd_f32(ctx, src + 0x18U);
    m20 = n64_rd_f32(ctx, src + 0x20U);
    m21 = n64_rd_f32(ctx, src + 0x24U);
    m22 = n64_rd_f32(ctx, src + 0x28U);
    tx = n64_rd_f32(ctx, src + 0x30U);
    ty = n64_rd_f32(ctx, src + 0x34U);
    tz = n64_rd_f32(ctx, src + 0x38U);

    c00 = m11 * m22 - m12 * m21;
    c01 = -(m01 * m22 - m02 * m21);
    c02 = m01 * m12 - m02 * m11;
    c10 = -(m10 * m22 - m12 * m20);
    c11 = m00 * m22 - m02 * m20;
    c12 = -(m00 * m12 - m02 * m10);
    c20 = m10 * m21 - m11 * m20;
    c21 = -(m00 * m21 - m01 * m20);
    c22 = m00 * m11 - m01 * m10;

    det = m00 * c00 + m10 * c01 + m20 * c02;
    if (det > -1e-7f && det < 1e-7f) {
        s32 i;
        for (i = 0; i < 16; i++) {
            n64_wr_f32(ctx, dst + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
        }
        return;
    }
    inv = 1.0f / det;
    r00 = c00 * inv; r01 = c01 * inv; r02 = c02 * inv;
    r10 = c10 * inv; r11 = c11 * inv; r12 = c12 * inv;
    r20 = c20 * inv; r21 = c21 * inv; r22 = c22 * inv;

    n64_wr_f32(ctx, dst + 0x00U, r00);
    n64_wr_f32(ctx, dst + 0x04U, r01);
    n64_wr_f32(ctx, dst + 0x08U, r02);
    n64_wr_f32(ctx, dst + 0x0CU, 0.0f);

    n64_wr_f32(ctx, dst + 0x10U, r10);
    n64_wr_f32(ctx, dst + 0x14U, r11);
    n64_wr_f32(ctx, dst + 0x18U, r12);
    n64_wr_f32(ctx, dst + 0x1CU, 0.0f);

    n64_wr_f32(ctx, dst + 0x20U, r20);
    n64_wr_f32(ctx, dst + 0x24U, r21);
    n64_wr_f32(ctx, dst + 0x28U, r22);
    n64_wr_f32(ctx, dst + 0x2CU, 0.0f);

    n64_wr_f32(ctx, dst + 0x30U, -(tx * r00 + ty * r10 + tz * r20));
    n64_wr_f32(ctx, dst + 0x34U, -(tx * r01 + ty * r11 + tz * r21));
    n64_wr_f32(ctx, dst + 0x38U, -(tx * r02 + ty * r12 + tz * r22));
    n64_wr_f32(ctx, dst + 0x3CU, 1.0f);
}

/* MP2 0x800B6340: MtxPostTransF(const MtxF *src, const Vec *t, MtxF *dst) */
void N64Abi_MtxPostTransF(N64CpuCtx *ctx)
{
    u32 src = ctx->r[4];
    u32 v = ctx->r[5];
    u32 dst = ctx->r[6];
    f32 tx, ty, tz;
    s32 r;

    if (src == 0U || v == 0U || dst == 0U) {
        return;
    }
    tx = n64_rd_f32(ctx, v + 0U);
    ty = n64_rd_f32(ctx, v + 4U);
    tz = n64_rd_f32(ctx, v + 8U);
    for (r = 0; r < 4; r++) {
        u32 ro = (u32)(r * 16);
        f32 w = n64_rd_f32(ctx, src + ro + 12U);
        f32 x = n64_rd_f32(ctx, src + ro + 0U) + w * tx;
        f32 y = n64_rd_f32(ctx, src + ro + 4U) + w * ty;
        f32 z = n64_rd_f32(ctx, src + ro + 8U) + w * tz;
        n64_wr_f32(ctx, dst + ro + 0U, x);
        n64_wr_f32(ctx, dst + ro + 4U, y);
        n64_wr_f32(ctx, dst + ro + 8U, z);
        n64_wr_f32(ctx, dst + ro + 12U, w);
    }
}

/* MP2 0x800B3E20: guTranslateFVec(MtxF *mf, const Vec *v) */
void N64Abi_guTranslateFVec(N64CpuCtx *ctx)
{
    u32 mf = ctx->r[4];
    u32 v = ctx->r[5];
    s32 i;

    if (mf == 0U || v == 0U) {
        return;
    }
    for (i = 0; i < 16; i++) {
        n64_wr_f32(ctx, mf + (u32)(i * 4), ((i % 5) == 0) ? 1.0f : 0.0f);
    }
    n64_wr32(ctx, mf + 0x30U, n64_rd32(ctx, v + 0U));
    n64_wr32(ctx, mf + 0x34U, n64_rd32(ctx, v + 4U));
    n64_wr32(ctx, mf + 0x38U, n64_rd32(ctx, v + 8U));
}

/* MP2 0x800B3270: VecScaleAdd(Vec *dst, const Vec *a, f32 s, const Vec *b) */
void N64Abi_VecScaleAdd(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    u32 a = ctx->r[5];
    f32 s = n64_bits_to_f32(ctx->r[6]);
    u32 b = ctx->r[7];

    if (dst == 0U || a == 0U || b == 0U) {
        return;
    }
    n64_wr_f32(ctx, dst + 0U, n64_rd_f32(ctx, a + 0U) + s * n64_rd_f32(ctx, b + 0U));
    n64_wr_f32(ctx, dst + 4U, n64_rd_f32(ctx, a + 4U) + s * n64_rd_f32(ctx, b + 4U));
    n64_wr_f32(ctx, dst + 8U, n64_rd_f32(ctx, a + 8U) + s * n64_rd_f32(ctx, b + 8U));
}

/* MP2 0x80042E44: VecRotateYDeg(Vec *v, f32 deg) */
void N64Abi_VecRotateYDeg(N64CpuCtx *ctx)
{
    u32 v = ctx->r[4];
    f32 deg = n64_bits_to_f32(ctx->r[5]);
    f32 x, z, c, s;

    if (v == 0U) {
        return;
    }
    x = n64_rd_f32(ctx, v + 0U);
    z = n64_rd_f32(ctx, v + 8U);
    c = N64Cosd(deg);
    s = N64Sind(deg);
    n64_wr_f32(ctx, v + 0U, c * x + s * z);
    n64_wr_f32(ctx, v + 8U, c * z - s * x);
}

/* MP1 0x8009AFD0 / MP2 0x800B0750: double asin(double x) */
void N64Abi_asin(N64CpuCtx *ctx)
{
    f64 x = n64_get_f64(ctx, 12);
    f64 res;

    if (x > 1.0 || x < -1.0) {
        res = 0.0;
    } else {
        res = atan2(x, sqrt(1.0 - x * x));
    }
    n64_set_f64(ctx, 0, res);
}

/* MP1 0x80017C0C / MP2 0x800191D4 / MP3 0x800E4C88:
 * PlayerEffectSpawn(omObjData *obj, u8 slot, f32 x, f32 y, f32 z, f32 rx, f32 ry)
 * Unhides, resets (if finished), positions, and rotates a player effect submodel. */
void N64Abi_PlayerEffectSpawn(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 slot = ctx->r[5] & 0xFFU;
    u32 x_bits = ctx->r[6];
    u32 y_bits = ctx->r[7];
    u32 z_bits;
    u32 rx_bits;
    u32 ry_bits;
    u32 mdl_cnt;
    u32 mdl_arr;
    u32 mdl;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;
    f32 cur_t, max_t;

    if (obj == 0U) {
        return;
    }
    mdl_cnt = n64_rd16u(ctx, obj + 0x3CU);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (mdl_arr == 0U || slot >= mdl_cnt) {
        return;
    }
    mdl = n64_rd8u(ctx, mdl_arr + slot * 2U + 1U);
    if (mdl == 0U || mdl >= (u32)N64_ABI_HMF_MAX) {
        return;
    }

    z_bits = N64AbiArgStack32(ctx, 4);
    rx_bits = N64AbiArgStack32(ctx, 5);
    ry_bits = N64AbiArgStack32(ctx, 6);

    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];

    ctx->r[4] = mdl;
    N64Abi_MotionTimeGet(ctx);
    cur_t = n64_get_f32(ctx, 0);
    ctx->r[4] = mdl;
    N64Abi_MotionLenGet(ctx);
    max_t = n64_get_f32(ctx, 0);
    if (max_t <= cur_t) {
        ctx->r[4] = mdl;
        ctx->r[5] = 0U;
        N64Abi_MotionTimeSet(ctx);
    }

    ctx->r[4] = mdl;
    ctx->r[5] = 4U;
    ctx->r[6] = 0U;
    N64Abi_ModelAttrSet(ctx);

    ctx->r[4] = mdl;
    ctx->r[5] = x_bits;
    ctx->r[6] = y_bits;
    ctx->r[7] = z_bits;
    N64Abi_ModelPosSet(ctx);

    ctx->r[4] = mdl;
    ctx->r[5] = rx_bits;
    ctx->r[6] = ry_bits;
    ctx->r[7] = 0U;
    N64Abi_ModelRotSet(ctx);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* Shared Hu3DAnimData[64] (36 B/entry) table helpers (MP1/MP2/MP3) */
void N64Abi_Hu3DAnimAttrSet(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 mask = ctx->r[5] & 0xFFFFU;
    u32 val = ctx->r[6] & 0xFFFFU;
    u32 e;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    if (n64AbiState.game == N64_GAME_MP1) {
        mask &= 0xFFU;
        val &= 0xFFU;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    n64_wr16(ctx, e + 0x10U, (n64_rd16u(ctx, e + 0x10U) & (~mask)) | val);
}

void N64Abi_Hu3DAnimBankSet(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 e;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    n64_wr16(ctx, e + 0x04U, ctx->r[5] & 0xFFFFU);
}

void N64Abi_Hu3DAnimAlphaSet(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 e;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    n64_wr8(ctx, e + 0x12U, ctx->r[5] & 0xFFU);
}

void N64Abi_Hu3DAnimColorSet(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 e;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    n64_wr8(ctx, e + 0x13U, ctx->r[5] & 0xFFU);
    n64_wr8(ctx, e + 0x14U, ctx->r[6] & 0xFFU);
    n64_wr8(ctx, e + 0x15U, ctx->r[7] & 0xFFU);
}

void N64Abi_Hu3DAnimReset(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 e;
    s16 mdl;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    n64_wr16(ctx, e + 0x0AU, 0U);
    n64_wr16(ctx, e + 0x04U, 0U);
    n64_wr16(ctx, e + 0x10U, n64_rd16u(ctx, e + 0x10U) & 0xFF7FU);
    mdl = (s16)n64_rd16s(ctx, e + 0x00U);
    if (mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        u32 saved_r6 = ctx->r[6];
        ctx->r[4] = (u32)(s32)mdl;
        ctx->r[5] = 4U;
        ctx->r[6] = 0U;
        N64Abi_ModelAttrSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
    }
}

static s32 n64_abi_anim_bill_create_from_anim(N64CpuCtx *ctx, ANIMDATA *anim, u32 init_attr, u32 anim_attr)
{
    N64AbiState *st = &n64AbiState;
    s32 aid;
    s16 hmf_id;
    s16 mp4_mdl;
    f32 base_w = 32.0f;
    u32 e;

    if (n64AbiAnimTblVaddr == 0U) {
        return -1;
    }
    for (aid = 0; aid < N64_ABI_ANIMBILL_MAX; aid++) {
        u32 te = n64AbiAnimTblVaddr + (u32)aid * 36U;
        if (!n64AbiAnimBills[aid].used && (s16)n64_rd16s(ctx, te + 0x00U) < 0) {
            break;
        }
    }
    if (aid >= N64_ABI_ANIMBILL_MAX) {
        return -1;
    }
    hmf_id = n64_abi_alloc_hmf_slot(st);
    if (hmf_id < 0) {
        return -1;
    }
    if (anim != NULL) {
        mp4_mdl = Hu3DParticleCreate(anim, 1);
        if (mp4_mdl < 0) {
            st->hmfs[hmf_id].used = 0;
            return -1;
        }
        if (anim->bmp != NULL && anim->bmp[0].sizeX > 0) {
            base_w = (f32)anim->bmp[0].sizeX;
        }
        Hu3DParticleAnimModeSet(mp4_mdl, 0);
        if (mp4_mdl < HU3D_MODEL_MAX && Hu3DData[mp4_mdl].hookData != NULL) {
            HU3DPARTICLE *pp = (HU3DPARTICLE *)Hu3DData[mp4_mdl].hookData;
            pp->animSpeed = 0.0f;
            if (pp->data != NULL) {
                pp->data[0].cameraBit = -1;
                pp->data[0].pos.x = 0.0f;
                pp->data[0].pos.y = 0.0f;
                pp->data[0].pos.z = 0.0f;
                pp->data[0].scale = base_w;
                pp->data[0].zRot = 0.0f;
                pp->data[0].color.r = 255;
                pp->data[0].color.g = 255;
                pp->data[0].color.b = 255;
                pp->data[0].color.a = 255;
            }
        }
    } else {
        mp4_mdl = -1;
    }
    st->hmfs[hmf_id].mp4_mdl = mp4_mdl;
    st->hmfs[hmf_id].n64_num = -1;
    n64_abi_init_hmf_ram(st, hmf_id);
    n64_abi_apply_init_attr(ctx, st, hmf_id, init_attr);

    e = n64AbiAnimTblVaddr + (u32)aid * 36U;
    n64_wr16(ctx, e + 0x00U, (u16)hmf_id);
    n64_wr16(ctx, e + 0x02U, (u16)aid);
    n64_wr16(ctx, e + 0x04U, 0U);
    n64_wr16(ctx, e + 0x0AU, 0U);
    n64_wr16(ctx, e + 0x10U, (u16)(anim_attr & 0xFFFFU));
    n64_wr8(ctx, e + 0x12U, 0xFFU);
    n64_wr8(ctx, e + 0x13U, 0xFFU);
    n64_wr8(ctx, e + 0x14U, 0xFFU);
    n64_wr8(ctx, e + 0x15U, 0xFFU);

    n64AbiAnimBills[aid].used = 1;
    n64AbiAnimBills[aid].hmf_id = hmf_id;
    n64AbiAnimBills[aid].mp4_mdl = mp4_mdl;
    n64AbiAnimBills[aid].anim_data_id = (s16)aid;
    n64AbiAnimBills[aid].anim = anim;
    n64AbiAnimBills[aid].base_w = base_w;
    n64AbiAnimBills[aid].tick = 0U;
    return aid;
}

void N64Abi_Hu3DAnimCreate(N64CpuCtx *ctx)
{
    u32 raw_vaddr = ctx->r[4];
    u32 init_attr = ctx->r[5];
    u32 anim_attr = ctx->r[6];
    s32 n64_num = -1;
    s32 mp4_dnum;
    void *atb_raw = NULL;
    ANIMDATA *anim = NULL;
    s32 i;
    s32 aid;

    for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
        if (n64AbiDataRecs[i].vaddr == raw_vaddr && raw_vaddr != 0U) {
            n64_num = n64AbiDataRecs[i].n64_num;
            break;
        }
    }
    if (n64_num >= 0) {
        atb_raw = n64_abi_read_atb_buf(n64_num, &mp4_dnum);
        if (atb_raw != NULL) {
            anim = HuSprAnimRead(atb_raw);
            if (anim != NULL) {
                HuSprAnimLock(anim);
            }
        }
    }
    /* Never return -1 when raw_vaddr is missing/unloaded (e.g. m339 smoke 0xFFFFFFFF),
     * because callers index animTbl[aid] directly and -1 aliases hmf_id=0 (stage pipes). */
    aid = n64_abi_anim_bill_create_from_anim(ctx, anim, init_attr, anim_attr);
    ctx->r[2] = (aid >= 0) ? (u32)aid : 0xFFFFFFFFU;
}

void N64Abi_Hu3DAnimCreateFile(N64CpuCtx *ctx)
{
    s32 n64_num = (s32)ctx->r[4];
    u32 init_attr = ctx->r[5];
    u32 anim_attr = ctx->r[6];
    s32 mp4_dnum;
    void *atb_raw;
    ANIMDATA *anim;
    s32 aid;

    atb_raw = n64_abi_read_atb_buf(n64_num, &mp4_dnum);
    if (atb_raw == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    anim = HuSprAnimRead(atb_raw);
    if (anim == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    HuSprAnimLock(anim);
    aid = n64_abi_anim_bill_create_from_anim(ctx, anim, init_attr, anim_attr);
    ctx->r[2] = (aid >= 0) ? (u32)aid : 0xFFFFFFFFU;
}

void N64Abi_Hu3DAnimDup(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 base_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 anim_attr = ctx->r[5];
    u32 init_attr = 0U;
    ANIMDATA *base_anim = NULL;
    s32 aid;

    if (base_id >= 0 && base_id < N64_ABI_ANIMBILL_MAX && n64AbiAnimBills[base_id].used) {
        base_anim = n64AbiAnimBills[base_id].anim;
        if (anim_attr == 0U && n64AbiAnimTblVaddr != 0U) {
            anim_attr = n64_rd16u(ctx, n64AbiAnimTblVaddr + (u32)base_id * 36U + 0x10U);
        }
        if (st->hmf_pool_vaddr != 0U && n64AbiAnimBills[base_id].hmf_id >= 0) {
            u32 hbase = st->hmf_pool_vaddr + (u32)n64AbiAnimBills[base_id].hmf_id * N64_HMF_STRIDE;
            init_attr = n64_rd32(ctx, hbase + st->layout->hmf_attr_off);
        }
    }
    /* Never return -1 when base_id is missing/unused: callers store (u8)aid and index
     * animTbl[255] out of bounds, reading hmf_id=0 and clobbering model 0 (e.g. m337 floor). */
    aid = n64_abi_anim_bill_create_from_anim(ctx, base_anim, init_attr, anim_attr);
    if (aid >= 0 && base_id >= 0 && base_id < N64_ABI_ANIMBILL_MAX && n64AbiAnimBills[base_id].used) {
        n64AbiAnimBills[aid].anim_data_id = n64AbiAnimBills[base_id].anim_data_id;
        if (n64AbiAnimTblVaddr != 0U) {
            n64_wr16(ctx, n64AbiAnimTblVaddr + (u32)aid * 36U + 0x02U,
                (u16)n64AbiAnimBills[aid].anim_data_id);
        }
    }
    ctx->r[2] = (aid >= 0) ? (u32)aid : 0xFFFFFFFFU;
}

void N64Abi_Hu3DAnimKill(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 e;
    s16 mdl;

    if (n64AbiAnimTblVaddr == 0U || id < 0 || id >= 64) {
        return;
    }
    e = n64AbiAnimTblVaddr + (u32)id * 36U;
    mdl = (s16)n64_rd16s(ctx, e + 0x00U);
    if (mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 saved_r4 = ctx->r[4];
        ctx->r[4] = (u32)(s32)mdl;
        N64Abi_ModelKill(ctx);
        ctx->r[4] = saved_r4;
    }
    n64_wr16(ctx, e + 0x00U, 0xFFFFU);
    if (id < N64_ABI_ANIMBILL_MAX) {
        n64AbiAnimBills[id].used = 0;
        n64AbiAnimBills[id].hmf_id = -1;
        n64AbiAnimBills[id].mp4_mdl = -1;
    }
}

void N64Abi_Hu3DMotionKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    if (id < 0 || id == 0xFF || id >= 256) {
        return;
    }
    if (n64AbiMotTblVaddr != 0U && n64AbiMotTblStride != 0U) {
        n64_wr16(ctx, n64AbiMotTblVaddr + (u32)id * n64AbiMotTblStride + 0x02U, 0xFFFFU);
    }
    if (id >= N64_ABI_HMF_MAX) {
        s32 slot = id - N64_ABI_HMF_MAX;
        if (slot >= 0 && slot < N64_ABI_MOT_MAX) {
            st->mot_ids[slot] = -1;
        }
    } else if (id < N64_ABI_MOT_MAX) {
        st->mot_ids[id] = -1;
    }
}

/* MP1 0x8006503C: HuSprMemberDel(s16 grp, s16 startIdx, s16 count) */
void N64Abi_HuSprMemberDel(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 start_idx = (s16)(ctx->r[5] & 0xFFFFU);
    s16 del_cnt = (s16)(ctx->r[6] & 0xFFFFU);
    s32 i;
    s32 old_cnt;
    s32 new_cnt;

    if (grp < 0 || grp >= N64_ABI_SPR_GRP_MAX || !st->spr_grps[grp].used) {
        ctx->r[2] = 0U;
        return;
    }
    old_cnt = (s32)st->spr_grps[grp].count;
    if (del_cnt <= 0 || start_idx < 0 || start_idx >= old_cnt) {
        ctx->r[2] = 0U;
        return;
    }
    if (start_idx + del_cnt > old_cnt) {
        del_cnt = (s16)(old_cnt - start_idx);
    }
    for (i = 0; i < (s32)del_cnt; i++) {
        s32 idx = (s32)start_idx + i;
        if (st->spr_grps[grp].member_spr[idx] >= 0) {
            HuSprGrpMemberKill(st->spr_grps[grp].mp4_grp, (s16)idx);
            st->spr_grps[grp].member_spr[idx] = -1;
        }
        st->spr_grps[grp].member_anm[idx] = -1;
        if (st->spr_grps[grp].spr_vaddr[idx] != 0U && st->mem != NULL) {
            N64HeapFree(st->mem, st->spr_grps[grp].spr_vaddr[idx]);
            st->spr_grps[grp].spr_vaddr[idx] = 0U;
        }
    }
    new_cnt = old_cnt - (s32)del_cnt;
    if (new_cnt <= 0) {
        N64Abi_HuSprGrpKill(ctx);
        ctx->r[2] = 0U;
        return;
    }
    for (i = (s32)start_idx; i < new_cnt; i++) {
        s32 src = i + (s32)del_cnt;
        st->spr_grps[grp].member_spr[i] = st->spr_grps[grp].member_spr[src];
        st->spr_grps[grp].member_anm[i] = st->spr_grps[grp].member_anm[src];
        st->spr_grps[grp].spr_vaddr[i] = st->spr_grps[grp].spr_vaddr[src];
        st->spr_grps[grp].member_spr[src] = -1;
        st->spr_grps[grp].member_anm[src] = -1;
        st->spr_grps[grp].spr_vaddr[src] = 0U;
    }
    st->spr_grps[grp].count = (s16)new_cnt;
    ctx->r[2] = 0U;
}

/* MP2 0x80082660: HuSprAnimKill(s16 animId) */
void N64Abi_HuSprAnimKill(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    s16 id = (s16)(ctx->r[4] & 0xFFFFU);

    if (id < 0 || id >= st->spr_anm_cnt) {
        return;
    }
    st->spr_anms[id] = NULL;
    memset(&n64AbiSprAnmMeta[id], 0, sizeof(n64AbiSprAnmMeta[id]));
    n64AbiSprAnmMeta[id].n64_num = -1;
    while (st->spr_anm_cnt > 0 && st->spr_anms[st->spr_anm_cnt - 1] == NULL) {
        st->spr_anm_cnt--;
    }
}

/* MP2 0x8000C11C / MP3 0x800E1594: PlayerAnimAttach(obj, dataNum, initAttr, animAttr) */
void N64Abi_PlayerAnimAttach(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 obj = ctx->r[4];
    s32 data_num = (s32)ctx->r[5];
    u32 init_attr = ctx->r[6];
    u32 anim_attr = ctx->r[7];
    u32 wp_off = (st->game == N64_GAME_MP3) ? 0x5CU : 0x50U;
    u32 wp;
    u32 mdl_arr;
    s32 mp4_dnum;
    void *atb_raw = NULL;
    ANIMDATA *anim = NULL;
    s32 aid;
    s16 hmf_id = -1;

    if (obj == 0U || n64AbiAnimTblVaddr == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + wp_off);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (data_num >= 0) {
        atb_raw = n64_abi_read_atb_buf(data_num, &mp4_dnum);
        if (atb_raw != NULL) {
            anim = HuSprAnimRead(atb_raw);
            if (anim != NULL) {
                HuSprAnimLock(anim);
            }
        }
    }
    aid = n64_abi_anim_bill_create_from_anim(ctx, anim, init_attr, anim_attr);
    if (aid < 0) {
        return;
    }
    hmf_id = n64AbiAnimBills[aid].hmf_id;
    if (wp != 0U) {
        n64_wr8(ctx, wp + 0x55U, (u32)aid & 0xFFU);
        if (st->game == N64_GAME_MP1) {
            n64_wr8(ctx, wp + 0x21U, (u32)aid & 0xFFU);
        }
    }
    if (mdl_arr != 0U && hmf_id >= 0) {
        n64_wr16(ctx, mdl_arr + 0U, (u16)hmf_id);
    }
    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        u32 saved_r6 = ctx->r[6];
        ctx->r[4] = (u32)(s32)hmf_id;
        ctx->r[5] = 0x70000000U;
        ctx->r[6] = 0x70000000U;
        N64Abi_ModelAttrSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
    }
}

/* MP1 0x80009340: PlayerAnimAttachSlot(obj, slot, dataNum, initAttr, animAttr) */
void N64Abi_PlayerAnimAttachSlot(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 obj = ctx->r[4];
    u32 slot = ctx->r[5] & 0xFFU;
    s32 data_num = (s32)ctx->r[6];
    u32 init_attr = ctx->r[7];
    u32 anim_attr = N64AbiArgStack32(ctx, 4);
    u32 wp;
    u32 mdl_arr;
    s32 mp4_dnum;
    void *atb_raw = NULL;
    ANIMDATA *anim = NULL;
    s32 aid;
    s16 hmf_id;

    if (obj == 0U || n64AbiAnimTblVaddr == 0U || slot >= 8U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (data_num >= 0) {
        atb_raw = n64_abi_read_atb_buf(data_num, &mp4_dnum);
        if (atb_raw != NULL) {
            anim = HuSprAnimRead(atb_raw);
            if (anim != NULL) {
                HuSprAnimLock(anim);
            }
        }
    }
    if (anim == NULL) {
        if (wp != 0U && slot < 4U) {
            n64_wr8(ctx, wp + 0x21U + slot, 0xFFU);
        }
        return;
    }
    aid = n64_abi_anim_bill_create_from_anim(ctx, anim, init_attr, anim_attr);
    if (aid < 0) {
        if (wp != 0U && slot < 4U) {
            n64_wr8(ctx, wp + 0x21U + slot, 0xFFU);
        }
        return;
    }
    hmf_id = n64AbiAnimBills[aid].hmf_id;
    if (wp != 0U && slot < 4U) {
        n64_wr8(ctx, wp + 0x21U + slot, (u32)aid & 0xFFU);
    }
    if (mdl_arr != 0U && hmf_id >= 0) {
        n64_wr16(ctx, mdl_arr + slot * 2U, (u16)hmf_id);
    }
    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        u32 saved_r6 = ctx->r[6];
        ctx->r[4] = (u32)(s32)hmf_id;
        ctx->r[5] = 0x70000000U;
        ctx->r[6] = 0x70000000U;
        N64Abi_ModelAttrSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
    }
}

/* =========================================================================
 * Model UV Scroll & Texture Animation Bridge (MP1 / MP2 / MP3)
 * ========================================================================= */
static s16 n64_abi_hmf_from_ptr(N64AbiState *st, u32 hmf_ptr)
{
    u32 ofs;
    s32 idx;

    if (st == NULL || hmf_ptr == 0U) {
        return -1;
    }
    if (st->hmf_dummy_pool_vaddr != 0U && hmf_ptr >= st->hmf_dummy_pool_vaddr) {
        ofs = hmf_ptr - st->hmf_dummy_pool_vaddr;
        if (ofs < (u32)N64_ABI_HMF_MAX * N64_HMF_STRIDE) {
            idx = (s32)(ofs / N64_HMF_STRIDE);
            if (st->hmfs[idx].used) {
                return (s16)idx;
            }
        }
    }
    if (st->hmf_pool_vaddr != 0U && hmf_ptr >= st->hmf_pool_vaddr) {
        ofs = hmf_ptr - st->hmf_pool_vaddr;
        if (ofs < (u32)N64_ABI_HMF_MAX * N64_HMF_STRIDE) {
            idx = (s32)(ofs / N64_HMF_STRIDE);
            if (st->hmfs[idx].used) {
                return (s16)idx;
            }
        }
    }
    return -1;
}

static s32 n64_abi_anim_has_semi_alpha(const ANIMDATA *anim)
{
    s32 bi;
    u32 i;

    if (anim == NULL || anim->bmp == NULL || anim->bmpNum <= 0) {
        return 0;
    }
    for (bi = 0; bi < anim->bmpNum; bi++) {
        const ANIMBMP *b = &anim->bmp[bi];
        u8 fmt = (u8)(b->dataFmt & ANIM_BMP_FMTMASK);
        if (fmt == ANIM_BMP_IA8 || fmt == ANIM_BMP_IA4 || fmt == ANIM_BMP_A8) {
            return 1;
        }
        if ((fmt == ANIM_BMP_RGB5A3 || fmt == ANIM_BMP_RGB5A3_DUPE) && b->data != NULL && b->dataSize >= 2U) {
            const u16 *px = (const u16 *)b->data;
            u32 cnt = b->dataSize >> 1;
            for (i = 0; i < cnt; i++) {
                u16 v = px[i];
                if ((v & 0x8000U) == 0U) {
                    u32 a3 = (v >> 12) & 7U;
                    if (a3 >= 1U && a3 <= 6U) {
                        return 1;
                    }
                }
            }
        } else if (fmt == ANIM_BMP_RGBA8 && b->data != NULL && b->dataSize >= 64U) {
            const u8 *raw = (const u8 *)b->data;
            u32 tiles = b->dataSize >> 6;
            u32 t;
            for (t = 0; t < tiles; t++) {
                const u8 *tp = raw + (t << 6);
                for (i = 0; i < 32U; i += 2U) {
                    u8 a = tp[i];
                    if (a >= 1U && a <= 249U) {
                        return 1;
                    }
                }
            }
        } else if ((fmt == ANIM_BMP_C8 || fmt == ANIM_BMP_C4) && b->palData != NULL && b->palNum > 0) {
            const u16 *pal = (const u16 *)b->palData;
            u32 cnt = (u32)b->palNum;
            for (i = 0; i < cnt; i++) {
                u16 v = pal[i];
                if ((v & 0x8000U) == 0U) {
                    u32 a3 = (v >> 12) & 7U;
                    if (a3 >= 1U && a3 <= 6U) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static void n64_abi_mark_model_xlu(s16 mp4_mdl, const char *bmp_name)
{
    HSFDATA *hsf;
    s32 i, j;
    s32 marked_mat = 0;

    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL) {
        return;
    }
    if (hsf->material != NULL) {
        for (i = 0; i < hsf->materialNum; i++) {
            s32 hit = (bmp_name == NULL || hsf->attribute == NULL);
            if (!hit && hsf->material[i].attr != NULL && hsf->material[i].attrNum > 0U) {
                for (j = 0; j < (s32)hsf->material[i].attrNum; j++) {
                    s32 aidx = hsf->material[i].attr[j];
                    if (aidx >= 0 && aidx < hsf->attributeNum &&
                        hsf->attribute[aidx].bitmap != NULL &&
                        hsf->attribute[aidx].bitmap->name != NULL &&
                        strcmp(hsf->attribute[aidx].bitmap->name, bmp_name) == 0) {
                        hit = 1;
                        break;
                    }
                }
            }
            if (hit) {
                hsf->material[i].pass |= 1;
                marked_mat = 1;
            }
        }
    }
    if (hsf->object != NULL && (bmp_name == NULL || !marked_mat)) {
        for (i = 0; i < hsf->objectNum; i++) {
            if (hsf->object[i].constData != NULL) {
                ((HSFCONSTDATA *)hsf->object[i].constData)->attr |= HU3D_CONST_XLU;
            }
        }
    } else if (hsf->object != NULL && hsf->material != NULL) {
        for (i = 0; i < hsf->objectNum; i++) {
            HSFOBJECT *ob = &hsf->object[i];
            if (ob->type == HSF_OBJ_MESH && ob->constData != NULL &&
                ob->mesh.face != NULL && ob->mesh.face->data != NULL) {
                HSFFACE *fa = (HSFFACE *)ob->mesh.face->data;
                s32 fi;
                for (fi = 0; fi < (s32)ob->mesh.face->count; fi++) {
                    s32 mi = fa[fi].mat & 0xFFF;
                    if (mi >= 0 && mi < hsf->materialNum && (hsf->material[mi].pass & 0xF) != 0) {
                        ((HSFCONSTDATA *)ob->constData)->attr |= HU3D_CONST_XLU;
                        break;
                    }
                }
            }
        }
    }
}

static char *n64_abi_find_hsf_bmp_name(HSFDATA *hsf, const char *n64_name, s16 want_w, s16 want_h)
{
    s32 i;
    char *first_name = NULL;

    if (hsf == NULL || hsf->attribute == NULL || hsf->attributeNum <= 0) {
        return NULL;
    }
    /* Explicit fix for m250 Chain Chomp eyes ("c165n_4_DEF" -> mp2_66_21_tex2, not tex1 teeth)
     * and m107 Hot Bob-omb body/spark ("maru_DEF" -> tex0, "spark0_DEF" -> tex2). */
    if (n64_name != NULL) {
        const char *forced = NULL;
        if (strcmp(n64_name, "c165n_4_DEF") == 0) {
            forced = "mp2_66_21_tex2";
        } else if (strcmp(n64_name, "maru_DEF") == 0) {
            forced = "mp1_25_6_tex0";
        } else if (strcmp(n64_name, "spark0_DEF") == 0) {
            forced = "mp1_25_6_tex2";
        }
        if (forced != NULL) {
            for (i = 0; i < hsf->attributeNum; i++) {
                HSFBITMAP *bmp = hsf->attribute[i].bitmap;
                if (bmp != NULL && bmp->name != NULL && strcmp(bmp->name, forced) == 0) {
                    return bmp->name;
                }
            }
        }
    }
    /* Pass 1: exact name match */
    if (n64_name != NULL && n64_name[0] != '\0') {
        for (i = 0; i < hsf->attributeNum; i++) {
            HSFBITMAP *bmp = hsf->attribute[i].bitmap;
            if (bmp != NULL && bmp->name != NULL && strcmp(bmp->name, n64_name) == 0) {
                return bmp->name;
            }
        }
    }
    /* Pass 2: numeric prefix (e.g. "0_DEF", "1_DEF") -> N-th matching-size attribute */
    if (n64_name != NULL && n64_name[0] >= '0' && n64_name[0] <= '9' &&
        (n64_name[1] == '_' || n64_name[1] == '\0') && want_w > 0 && want_h > 0) {
        s32 want_idx = (s32)(n64_name[0] - '0');
        s32 match_idx = 0;
        for (i = 0; i < hsf->attributeNum; i++) {
            HSFBITMAP *bmp = hsf->attribute[i].bitmap;
            if (bmp != NULL && bmp->name != NULL && bmp->sizeX == want_w && bmp->sizeY == want_h) {
                if (match_idx == want_idx) {
                    return bmp->name;
                }
                match_idx++;
            }
        }
    }
    /* Pass 3a: prefer unbound attribute matching want_w x want_h on an alpha/XLU material */
    if (want_w > 0 && want_h > 0 && hsf->material != NULL) {
        for (i = 0; i < hsf->attributeNum; i++) {
            HSFBITMAP *bmp = hsf->attribute[i].bitmap;
            if (bmp != NULL && bmp->name != NULL && bmp->sizeX == want_w && bmp->sizeY == want_h &&
                hsf->attribute[i].animWorkP == NULL) {
                s32 mi, j;
                for (mi = 0; mi < hsf->materialNum; mi++) {
                    if ((hsf->material[mi].pass & 0xF) != 0 && hsf->material[mi].attr != NULL) {
                        for (j = 0; j < (s32)hsf->material[mi].attrNum; j++) {
                            if (hsf->material[mi].attr[j] == i) {
                                return bmp->name;
                            }
                        }
                    }
                }
            }
        }
    }
    /* Pass 3b: first unbound attribute matching want_w x want_h */
    if (want_w > 0 && want_h > 0) {
        for (i = 0; i < hsf->attributeNum; i++) {
            HSFBITMAP *bmp = hsf->attribute[i].bitmap;
            if (bmp != NULL && bmp->name != NULL && bmp->sizeX == want_w && bmp->sizeY == want_h &&
                hsf->attribute[i].animWorkP == NULL) {
                return bmp->name;
            }
        }
        /* Pass 4: any attribute matching want_w x want_h */
        for (i = 0; i < hsf->attributeNum; i++) {
            HSFBITMAP *bmp = hsf->attribute[i].bitmap;
            if (bmp != NULL && bmp->name != NULL && bmp->sizeX == want_w && bmp->sizeY == want_h) {
                return bmp->name;
            }
        }
    }
    for (i = 0; i < hsf->attributeNum; i++) {
        HSFBITMAP *bmp = hsf->attribute[i].bitmap;
        if (bmp != NULL && bmp->name != NULL && hsf->attribute[i].animWorkP == NULL) {
            return bmp->name;
        }
    }
    for (i = 0; i < hsf->attributeNum; i++) {
        HSFBITMAP *bmp = hsf->attribute[i].bitmap;
        if (bmp != NULL && bmp->name != NULL) {
            first_name = bmp->name;
            break;
        }
    }
    return first_name;
}

static void n64_abi_uv_scroll_apply(s16 hmf_id, f32 u_px, f32 v_px, s32 tex_w, s32 tex_h)
{
    N64AbiState *st = &n64AbiState;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 i;

    mp4_mdl = n64_abi_hmf_to_mp4(st, (s32)hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf->attribute == NULL || hsf->attributeNum <= 0) {
        return;
    }
    for (i = 0; i < hsf->attributeNum; i++) {
        HSFATTRIBUTE *attrP = &hsf->attribute[i];
        f32 w;
        f32 h;
        f32 un;
        f32 vn;

        w = (tex_w > 0) ? (f32)tex_w : ((attrP->bitmap != NULL && attrP->bitmap->sizeX > 0) ? (f32)attrP->bitmap->sizeX : 32.0f);
        h = (tex_h > 0) ? (f32)tex_h : ((attrP->bitmap != NULL && attrP->bitmap->sizeY > 0) ? (f32)attrP->bitmap->sizeY : 32.0f);
        un = -(f32)fmod((double)(u_px / w), 1.0);
        vn = -(f32)fmod((double)(v_px / h), 1.0);
        attrP->trans.x = un;
        attrP->trans.y = vn;
        if (u_px != 0.0f) {
            attrP->wrapS = 1U;
        }
        if (v_px != 0.0f) {
            attrP->wrapT = 1U;
        }
    }
}

/* Hu3DModelUVScroll(s16 hmf_id, f32 u_px, f32 v_px, s32 tex_w, s32 tex_h) */
void N64Abi_ModelUVScroll(N64CpuCtx *ctx)
{
    s16 hmf_id = (s16)(ctx->r[4] & 0xFFFFU);
    f32 u_px = n64_bits_to_f32(ctx->r[5]);
    f32 v_px = n64_bits_to_f32(ctx->r[6]);
    s32 tex_w = (s32)ctx->r[7];
    s32 tex_h = (s32)N64AbiArgStack32(ctx, 4);

    n64_abi_uv_scroll_apply(hmf_id, u_px, v_px, tex_w, tex_h);
    ctx->r[2] = 0U;
}

/* Hu3DModelObjUVScroll(s16 hmf_id, s16 obj_idx, f32 u_px, f32 v_px, s32 tex_w, s32 tex_h) */
void N64Abi_ModelObjUVScroll(N64CpuCtx *ctx)
{
    s16 hmf_id = (s16)(ctx->r[4] & 0xFFFFU);
    f32 u_px = n64_bits_to_f32(ctx->r[6]);
    f32 v_px = n64_bits_to_f32(ctx->r[7]);
    s32 tex_w = (s32)N64AbiArgStack32(ctx, 4);
    s32 tex_h = (s32)N64AbiArgStack32(ctx, 5);

    n64_abi_uv_scroll_apply(hmf_id, u_px, v_px, tex_w, tex_h);
    ctx->r[2] = 0U;
}

static void n64_abi_texanim_tick(void)
{
    s32 i;

    for (i = 0; i < N64_ABI_TEXANIM_MAX; i++) {
        N64AbiTexAnim *ta = &n64AbiTexAnims[i];
        if (!ta->used || ta->mp4_anim_id < 0 || ta->mp4_anim_id >= HU3D_TEXANIM_MAX) {
            continue;
        }
        if (Hu3DTexAnimData[ta->mp4_anim_id].modelId == HU3D_MODELID_NONE) {
            ta->used = 0;
            ta->mp4_anim_id = HU3D_ANIMID_NONE;
            continue;
        }
        if (ta->bank_cnt > 1U && ta->paused == 0U) {
            ta->tick_acc++;
            if (ta->tick_acc >= 2U) {
                ta->tick_acc = 0U;
                ta->cur_bank = (u8)((ta->cur_bank + 1U) % ta->bank_cnt);
                Hu3DAnimBankSet(ta->mp4_anim_id, (s32)ta->cur_bank);
            }
        }
    }
}

static void n64_abi_texanim_kill_all(void)
{
    s32 i;

    for (i = 0; i < N64_ABI_TEXANIM_MAX; i++) {
        if (n64AbiTexAnims[i].used && n64AbiTexAnims[i].mp4_anim_id >= 0) {
            Hu3DAnimKill(n64AbiTexAnims[i].mp4_anim_id);
        }
        n64AbiTexAnims[i].used = 0;
        n64AbiTexAnims[i].mp4_anim_id = HU3D_ANIMID_NONE;
    }
}

/* Hu3DAnimCreateFile(HmfData *hmf_ptr, s32 dataNum, const char *texName) -> s16 texAnimId */
void N64Abi_TexAnimCreateFile(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 hmf_ptr = ctx->r[4];
    s32 data_num = (s32)ctx->r[5];
    u32 name_vaddr = ctx->r[6];
    s16 hmf_id;
    s16 mp4_mdl;
    s32 mp4_data;
    void *raw;
    const char *n64_name;
    char *bmp_name;
    s16 want_w = 0;
    s16 want_h = 0;
    s16 mp4_anim;
    s32 slot;
    ANIMDATA *anim;
    u8 bcnt = 1U;

    hmf_id = n64_abi_hmf_from_ptr(st, hmf_ptr);
    mp4_mdl = n64_abi_hmf_to_mp4(st, (s32)hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX || Hu3DData[mp4_mdl].hsf == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    raw = n64_abi_read_atb_buf(data_num, &mp4_data);
    if (raw == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    /* Peek raw ATB header before Hu3DAnimCreate relocates offsets via HuSprAnimRead */
    {
        ANIMDATA *hdr = (ANIMDATA *)raw;
#ifdef BYTESWAPPING
        if (hdr->valid == ANIM_DATA_ALLOCATION_VALID) {
            if ((hdr->bmpNum & ANIM_BMP_NUM_MASK) > 0 && hdr->bmp != NULL) {
                want_w = hdr->bmp[0].sizeX;
                want_h = hdr->bmp[0].sizeY;
            }
        } else {
            s16 bmp_num = (s16)n64_host_be16((const u8 *)raw + 4);
            u32 bmp_ofs = n64_host_be32((const u8 *)raw + 16);
            if ((bmp_num & ANIM_BMP_NUM_MASK) > 0 && bmp_ofs >= 20U && bmp_ofs < 0x100000U) {
                want_w = (s16)n64_host_be16((const u8 *)raw + bmp_ofs + 4);
                want_h = (s16)n64_host_be16((const u8 *)raw + bmp_ofs + 6);
            }
        }
#else
        u32 bmp_ofs = (u32)(uintptr_t)hdr->bmp;
        if (hdr->bmpNum > 0 && bmp_ofs >= sizeof(ANIMDATA) && bmp_ofs < 0x100000U) {
            ANIMBMP *b0 = (ANIMBMP *)((u8 *)raw + bmp_ofs);
            want_w = b0->sizeX;
            want_h = b0->sizeY;
        }
#endif
    }
    n64_name = (name_vaddr != 0U) ? (const char *)N64RecompTryPtr(st->mem, name_vaddr) : NULL;
    bmp_name = n64_abi_find_hsf_bmp_name(Hu3DData[mp4_mdl].hsf, n64_name, want_w, want_h);
    if (bmp_name == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    mp4_anim = Hu3DAnimCreate(raw, mp4_mdl, bmp_name);
    if (mp4_anim < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    anim = Hu3DTexAnimData[mp4_anim].anim;
    if (n64_abi_anim_has_semi_alpha(anim)) {
        n64_abi_mark_model_xlu(mp4_mdl, bmp_name);
    }
    if (anim != NULL && anim->bankNum > 1 && anim->bank != NULL && anim->bank[0].timeNum <= 1) {
        bcnt = (u8)((anim->bankNum > 255) ? 255 : anim->bankNum);
    }
    for (slot = 0; slot < N64_ABI_TEXANIM_MAX; slot++) {
        if (!n64AbiTexAnims[slot].used) {
            n64AbiTexAnims[slot].used = 1U;
            n64AbiTexAnims[slot].bank_cnt = bcnt;
            n64AbiTexAnims[slot].cur_bank = 0U;
            n64AbiTexAnims[slot].tick_acc = 0U;
            n64AbiTexAnims[slot].paused = 0U;
            n64AbiTexAnims[slot].mp4_anim_id = mp4_anim;
            n64AbiTexAnims[slot].hmf_id = hmf_id;
            ctx->r[2] = (u32)slot;
            return;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

/* Hu3DAnimAttach(HmfData *hmf_ptr, s16 animId, s16 bank, const char *texName) -> s16 linkedId */
void N64Abi_TexAnimAttach(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 hmf_ptr = ctx->r[4];
    s32 src_slot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 bank = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    u32 name_vaddr = ctx->r[7];
    s16 hmf_id;
    s16 mp4_mdl;
    s16 parent_anim;
    ANIMDATA *anim;
    s16 want_w = 0;
    s16 want_h = 0;
    const char *n64_name;
    char *bmp_name;
    s16 linked_anim;
    s32 slot;
    u8 bcnt;
    u8 init_bank;

    if (src_slot < 0 || src_slot >= N64_ABI_TEXANIM_MAX || !n64AbiTexAnims[src_slot].used) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    parent_anim = n64AbiTexAnims[src_slot].mp4_anim_id;
    if (parent_anim < 0 || parent_anim >= HU3D_TEXANIM_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    hmf_id = n64_abi_hmf_from_ptr(st, hmf_ptr);
    mp4_mdl = n64_abi_hmf_to_mp4(st, (s32)hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX || Hu3DData[mp4_mdl].hsf == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    anim = Hu3DTexAnimData[parent_anim].anim;
    if (anim != NULL && anim->bmpNum > 0 && anim->bmp != NULL) {
        want_w = anim->bmp[0].sizeX;
        want_h = anim->bmp[0].sizeY;
    }
    n64_name = (name_vaddr != 0U) ? (const char *)N64RecompTryPtr(st->mem, name_vaddr) : NULL;
    bmp_name = n64_abi_find_hsf_bmp_name(Hu3DData[mp4_mdl].hsf, n64_name, want_w, want_h);
    if (bmp_name == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    linked_anim = Hu3DAnimLink(parent_anim, mp4_mdl, bmp_name);
    if (linked_anim < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    if (n64_abi_anim_has_semi_alpha(anim)) {
        n64_abi_mark_model_xlu(mp4_mdl, bmp_name);
    }
    bcnt = n64AbiTexAnims[src_slot].bank_cnt;
    init_bank = (bcnt > 1U && bank >= 0) ? (u8)((u32)bank % (u32)bcnt) : 0U;
    if (init_bank != 0U) {
        Hu3DAnimBankSet(linked_anim, (s32)init_bank);
    }
    for (slot = 0; slot < N64_ABI_TEXANIM_MAX; slot++) {
        if (!n64AbiTexAnims[slot].used) {
            n64AbiTexAnims[slot].used = 1U;
            n64AbiTexAnims[slot].bank_cnt = bcnt;
            n64AbiTexAnims[slot].cur_bank = init_bank;
            n64AbiTexAnims[slot].tick_acc = 0U;
            n64AbiTexAnims[slot].paused = n64AbiTexAnims[src_slot].paused;
            n64AbiTexAnims[slot].mp4_anim_id = linked_anim;
            n64AbiTexAnims[slot].hmf_id = hmf_id;
            ctx->r[2] = (u32)slot;
            return;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

void N64Abi_TexAnimKill(N64CpuCtx *ctx)
{
    s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);

    if (slot >= 0 && slot < N64_ABI_TEXANIM_MAX && n64AbiTexAnims[slot].used) {
        if (n64AbiTexAnims[slot].mp4_anim_id >= 0) {
            Hu3DAnimKill(n64AbiTexAnims[slot].mp4_anim_id);
        }
        n64AbiTexAnims[slot].used = 0U;
        n64AbiTexAnims[slot].paused = 0U;
        n64AbiTexAnims[slot].mp4_anim_id = HU3D_ANIMID_NONE;
    }
    ctx->r[2] = 0U;
}

/* Convert a raw N64 ImgPack (e.g. tall sheets with h > 1024 like Roll Call Toads/Bob-ombs)
 * into a 32-byte-aligned RGB5A3 ATB buffer on HEAP_MODEL for Hu3DAnimCreate(). */
static u16 n64_abi_rgba8_to_rgb5a3(u8 r, u8 g, u8 b, u8 a)
{
    if (a >= 0xE0U) {
        return (u16)(0x8000U | (((u32)r >> 3) << 10) | (((u32)g >> 3) << 5) | ((u32)b >> 3));
    }
    return (u16)((((u32)a >> 5) << 12) | (((u32)r >> 4) << 8) | (((u32)g >> 4) << 4) | ((u32)b >> 4));
}

static void *n64_abi_imgpack_to_atb(const u8 *src, s32 fsize)
{
    u32 pic_off;
    u32 pal_off;
    u16 npic;
    u8 fmt;
    u8 bpp;
    u32 hdr_sz;
    u32 banks_off;
    u32 frames_off;
    u32 pats_off;
    u32 layers_off;
    u32 bmps_off;
    u32 pix_off;
    u32 total_sz;
    u8 *out;
    u32 cur_pix_off;
    s32 i;

    if (!n64_abi_is_raw_imgpack(src, fsize)) {
        return NULL;
    }
    pic_off = n64_host_be32(src + 0);
    pal_off = n64_host_be32(src + 12);
    npic = n64_host_be16(src + 16);
    fmt = src[24];
    bpp = src[25];
    if (npic == 0U || npic > 128U) {
        return NULL;
    }
    if ((u32)fsize < pic_off + (u32)npic * 12U) {
        return NULL;
    }

    banks_off = sizeof(ANIMDATA);
    frames_off = banks_off + (u32)npic * sizeof(ANIMBANK);
    pats_off = frames_off + (u32)npic * sizeof(ANIMFRAME);
    layers_off = pats_off + (u32)npic * sizeof(ANIMPAT);
    bmps_off = layers_off + (u32)npic * sizeof(ANIMLAYER);
    hdr_sz = bmps_off + (u32)npic * sizeof(ANIMBMP);
    pix_off = (hdr_sz + 31U) & ~31U;

    total_sz = pix_off;
    for (i = 0; i < (s32)npic; i++) {
        const u8 *pe = src + pic_off + (u32)i * 12U;
        u16 pw = n64_host_be16(pe + 4);
        u16 ph = n64_host_be16(pe + 6);
        u32 tw = ((u32)pw + 3U) & ~3U;
        u32 th = ((u32)ph + 3U) & ~3U;
        u32 bsz = (tw * th * 2U + 31U) & ~31U;
        if (pw == 0U || ph == 0U || pw > 512U || ph > 512U) {
            return NULL;
        }
        total_sz += bsz;
    }

    out = (u8 *)HuMemDirectMallocNum(HEAP_MODEL, (s32)total_sz, HU_MEMNUM_OVL);
    if (out == NULL) {
        return NULL;
    }
    memset(out, 0, total_sz);
    {
        ANIMDATA *ad = (ANIMDATA *)(void *)out;
        ad->bankNum = (s16)npic;
        ad->patNum = (s16)npic;
        ad->bmpNum = (s16)npic;
        ad->useNum = 0;
#ifdef BYTESWAPPING
        ad->valid = ANIM_DATA_ALLOCATION_VALID;
        ad->bank = (ANIMBANK *)HuMemDirectMallocNum(HEAP_MODEL, (s32)((u32)npic * sizeof(ANIMBANK)), HU_MEMNUM_OVL);
        ad->pat = (ANIMPAT *)HuMemDirectMallocNum(HEAP_MODEL, (s32)((u32)npic * sizeof(ANIMPAT)), HU_MEMNUM_OVL);
        ad->bmp = (ANIMBMP *)HuMemDirectMallocNum(HEAP_MODEL, (s32)((u32)npic * sizeof(ANIMBMP)), HU_MEMNUM_OVL);
        if (ad->bank == NULL || ad->pat == NULL || ad->bmp == NULL) {
            if (ad->bank) HuMemDirectFree(ad->bank);
            if (ad->pat) HuMemDirectFree(ad->pat);
            if (ad->bmp) HuMemDirectFree(ad->bmp);
            HuMemDirectFree(out);
            return NULL;
        }
        memset(ad->bank, 0, (u32)npic * sizeof(ANIMBANK));
        memset(ad->pat, 0, (u32)npic * sizeof(ANIMPAT));
        memset(ad->bmp, 0, (u32)npic * sizeof(ANIMBMP));
#else
        ad->bank = (ANIMBANK *)(void *)(uintptr_t)banks_off;
        ad->pat = (ANIMPAT *)(void *)(uintptr_t)pats_off;
        ad->bmp = (ANIMBMP *)(void *)(uintptr_t)bmps_off;
#endif
    }

    cur_pix_off = pix_off;
    for (i = 0; i < (s32)npic; i++) {
        const u8 *pe = src + pic_off + (u32)i * 12U;
        u32 pdata_off = n64_host_be32(pe + 0);
        u16 pw = n64_host_be16(pe + 4);
        u16 ph = n64_host_be16(pe + 6);
        u32 tw = ((u32)pw + 3U) & ~3U;
        u32 th = ((u32)ph + 3U) & ~3U;
        u32 bsz = (tw * th * 2U + 31U) & ~31U;
#ifdef BYTESWAPPING
        ANIMBANK *bk = &((ANIMDATA *)(void *)out)->bank[i];
        ANIMPAT *pt = &((ANIMDATA *)(void *)out)->pat[i];
        ANIMBMP *bm = &((ANIMDATA *)(void *)out)->bmp[i];
#else
        ANIMBANK *bk = (ANIMBANK *)(void *)(out + banks_off + (u32)i * sizeof(ANIMBANK));
        ANIMPAT *pt = (ANIMPAT *)(void *)(out + pats_off + (u32)i * sizeof(ANIMPAT));
        ANIMBMP *bm = (ANIMBMP *)(void *)(out + bmps_off + (u32)i * sizeof(ANIMBMP));
#endif
        ANIMFRAME *fr = (ANIMFRAME *)(void *)(out + frames_off + (u32)i * sizeof(ANIMFRAME));
        ANIMLAYER *ly = (ANIMLAYER *)(void *)(out + layers_off + (u32)i * sizeof(ANIMLAYER));
        u16 *dst = (u16 *)(void *)(out + cur_pix_off);
        s32 bx, by, y, x;

        bk->timeNum = 1;
        bk->unk = 0;
        #ifdef BYTESWAPPING
        bk->frame = fr;
#else
        bk->frame = (ANIMFRAME *)(void *)(uintptr_t)(frames_off + (u32)i * sizeof(ANIMFRAME));
#endif
        fr->pat = (s16)i;
        fr->time = 1;

        pt->layerNum = 1;
        pt->centerX = (s16)(pw / 2U);
        pt->centerY = (s16)(ph / 2U);
        pt->sizeX = (s16)pw;
        pt->sizeY = (s16)ph;
        #ifdef BYTESWAPPING
        pt->layer = ly;
#else
        pt->layer = (ANIMLAYER *)(void *)(uintptr_t)(layers_off + (u32)i * sizeof(ANIMLAYER));
#endif

        ly->alpha = 255U;
        ly->flip = 0U;
        ly->bmpNo = (s16)i;
        ly->sizeX = (s16)pw;
        ly->sizeY = (s16)ph;

        bm->pixSize = 16U;
        bm->dataFmt = ANIM_BMP_RGB5A3;
        bm->palNum = 0;
        bm->sizeX = (s16)pw;
        bm->sizeY = (s16)ph;
        bm->dataSize = tw * th * 2U;
        bm->palData = NULL;
        #ifdef BYTESWAPPING
        bm->data = (void *)(out + cur_pix_off);
#else
        bm->data = (void *)(uintptr_t)cur_pix_off;
#endif

        if (pdata_off < (u32)fsize) {
            const u8 *psrc = src + pdata_off;
            const u8 *pal = (pal_off > 0U && pal_off < (u32)fsize)
                ? (src + pal_off) : NULL;
            u32 row_bytes = (bpp == 4U) ? (((u32)pw + 1U) / 2U)
                : (bpp == 8U) ? (u32)pw
                : (bpp == 16U) ? ((u32)pw * 2U) : ((u32)pw * 4U);
            u32 dpos = 0U;

            for (by = 0; by < (s32)th; by += 4) {
                for (bx = 0; bx < (s32)tw; bx += 4) {
                    for (y = 0; y < 4; y++) {
                        s32 sy = by + y;
                        for (x = 0; x < 4; x++) {
                            s32 sx = bx + x;
                            u8 r = 0U, g = 0U, b = 0U, a = 0U;
                            if (sx < (s32)pw && sy < (s32)ph) {
                                u32 rofs = (u32)sy * row_bytes;
                                if (bpp == 8U && (fmt == 2U || fmt == 0U) && pal != NULL) {
                                    if (pdata_off + rofs + (u32)sx < (u32)fsize) {
                                        u8 idx = psrc[rofs + (u32)sx];
                                        if (pal_off + (u32)idx * 2U + 1U < (u32)fsize) {
                                            u16 c = (u16)(((u16)pal[(u32)idx * 2U] << 8) | pal[(u32)idx * 2U + 1U]);
                                            r = (u8)(((c >> 11) & 31U) * 255U / 31U);
                                            g = (u8)(((c >> 6) & 31U) * 255U / 31U);
                                            b = (u8)(((c >> 1) & 31U) * 255U / 31U);
                                            a = (c & 1U) ? 255U : 0U;
                                        }
                                    }
                                } else if (bpp == 4U && (fmt == 2U || fmt == 0U) && pal != NULL) {
                                    u32 bo = rofs + ((u32)sx >> 1);
                                    if (pdata_off + bo < (u32)fsize) {
                                        u8 byte = psrc[bo];
                                        u8 idx = (sx & 1) ? (byte & 0x0FU) : (byte >> 4);
                                        if (pal_off + (u32)idx * 2U + 1U < (u32)fsize) {
                                            u16 c = (u16)(((u16)pal[(u32)idx * 2U] << 8) | pal[(u32)idx * 2U + 1U]);
                                            r = (u8)(((c >> 11) & 31U) * 255U / 31U);
                                            g = (u8)(((c >> 6) & 31U) * 255U / 31U);
                                            b = (u8)(((c >> 1) & 31U) * 255U / 31U);
                                            a = (c & 1U) ? 255U : 0U;
                                        }
                                    }
                                } else if (bpp == 16U) {
                                    u32 bo = rofs + (u32)sx * 2U;
                                    if (pdata_off + bo + 1U < (u32)fsize) {
                                        u16 c = (u16)(((u16)psrc[bo] << 8) | psrc[bo + 1U]);
                                        if (fmt == 3U) {
                                            r = g = b = (u8)(c >> 8);
                                            a = (u8)(c & 0xFFU);
                                        } else {
                                            r = (u8)(((c >> 11) & 31U) * 255U / 31U);
                                            g = (u8)(((c >> 6) & 31U) * 255U / 31U);
                                            b = (u8)(((c >> 1) & 31U) * 255U / 31U);
                                            a = (c & 1U) ? 255U : 0U;
                                        }
                                    }
                                } else if (bpp == 32U) {
                                    u32 bo = rofs + (u32)sx * 4U;
                                    if (pdata_off + bo + 3U < (u32)fsize) {
                                        r = psrc[bo + 0U];
                                        g = psrc[bo + 1U];
                                        b = psrc[bo + 2U];
                                        a = psrc[bo + 3U];
                                    }
                                } else if (bpp == 8U) {
                                    if (pdata_off + rofs + (u32)sx < (u32)fsize) {
                                        u8 v = psrc[rofs + (u32)sx];
                                        if (fmt == 3U) {
                                            r = g = b = (u8)((v >> 4) * 17U);
                                            a = (u8)((v & 0x0FU) * 17U);
                                        } else {
                                            r = g = b = a = v;
                                        }
                                    }
                                }
                            }
                            dst[dpos++] = n64_to_be16(n64_abi_rgba8_to_rgb5a3(r, g, b, a));
                        }
                    }
                }
            }
        }
        cur_pix_off += bsz;
    }
    DCFlushRange(out, total_sz);
    return out;
}

/* MP2 Hu3DTexAnimCreateFromPtr(HmfData *hmf_ptr, void *imgPackPtr, s16 initBank, const char *texName) */
void N64Abi_TexAnimCreateFromPtr(N64CpuCtx *ctx)
{
    N64AbiState *st = &n64AbiState;
    u32 hmf_ptr = ctx->r[4];
    u32 img_vaddr = ctx->r[5];
    s32 init_bank = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    u32 name_vaddr = ctx->r[7];
    s16 hmf_id;
    s16 mp4_mdl;
    s32 n64_num = -1;
    s32 fsize = 0;
    s32 mp4_data;
    void *raw = NULL;
    const char *n64_name;
    char *bmp_name;
    s16 want_w = 0;
    s16 want_h = 0;
    s16 mp4_anim;
    s32 slot;
    s32 i;
    ANIMDATA *anim;
    u8 bcnt = 1U;

    hmf_id = n64_abi_hmf_from_ptr(st, hmf_ptr);
    mp4_mdl = n64_abi_hmf_to_mp4(st, (s32)hmf_id);
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX || Hu3DData[mp4_mdl].hsf == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (i = 0; i < N64_ABI_DATA_REC_MAX; i++) {
        if (n64AbiDataRecs[i].vaddr == img_vaddr && img_vaddr != 0U) {
            n64_num = n64AbiDataRecs[i].n64_num;
            fsize = n64AbiDataRecs[i].fsize;
            break;
        }
    }
    if (n64_num >= 0) {
        raw = n64_abi_read_atb_buf(n64_num, &mp4_data);
    }
    if (raw == NULL && img_vaddr != 0U && st->mem != NULL) {
        const u8 *src = N64RecompTryPtr(st->mem, img_vaddr);
        if (src != NULL) {
            if (fsize <= 0) {
                fsize = 0x20000;
            }
            raw = n64_abi_imgpack_to_atb(src, fsize);
        }
    }
    if (raw == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    {
        ANIMDATA *hdr = (ANIMDATA *)raw;
#ifdef BYTESWAPPING
        if (hdr->valid == ANIM_DATA_ALLOCATION_VALID) {
            if ((hdr->bmpNum & ANIM_BMP_NUM_MASK) > 0 && hdr->bmp != NULL) {
                want_w = hdr->bmp[0].sizeX;
                want_h = hdr->bmp[0].sizeY;
            }
        } else {
            s16 bmp_num = (s16)n64_host_be16((const u8 *)raw + 4);
            u32 bmp_ofs = n64_host_be32((const u8 *)raw + 16);
            if ((bmp_num & ANIM_BMP_NUM_MASK) > 0 && bmp_ofs >= 20U && bmp_ofs < 0x100000U) {
                want_w = (s16)n64_host_be16((const u8 *)raw + bmp_ofs + 4);
                want_h = (s16)n64_host_be16((const u8 *)raw + bmp_ofs + 6);
            }
        }
#else
        u32 bmp_ofs = (u32)(uintptr_t)hdr->bmp;
        if (hdr->bmpNum > 0 && bmp_ofs >= sizeof(ANIMDATA) && bmp_ofs < 0x100000U) {
            ANIMBMP *b0 = (ANIMBMP *)((u8 *)raw + bmp_ofs);
            want_w = b0->sizeX;
            want_h = b0->sizeY;
        }
#endif
    }
    n64_name = (name_vaddr != 0U) ? (const char *)N64RecompTryPtr(st->mem, name_vaddr) : NULL;
    bmp_name = n64_abi_find_hsf_bmp_name(Hu3DData[mp4_mdl].hsf, n64_name, want_w, want_h);
    if (bmp_name == NULL) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    mp4_anim = Hu3DAnimCreate(raw, mp4_mdl, bmp_name);
    if (mp4_anim < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    anim = Hu3DTexAnimData[mp4_anim].anim;
    if (n64_abi_anim_has_semi_alpha(anim)) {
        n64_abi_mark_model_xlu(mp4_mdl, bmp_name);
    }
    if (anim != NULL && anim->bankNum > 1 && anim->bank != NULL && anim->bank[0].timeNum <= 1) {
        bcnt = (u8)((anim->bankNum > 255) ? 255 : anim->bankNum);
    }
    if (init_bank < 0) {
        init_bank = 0;
    }
    if (bcnt > 1U && init_bank > 0) {
        init_bank = init_bank % (s32)bcnt;
        Hu3DAnimBankSet(mp4_anim, init_bank);
    } else {
        init_bank = 0;
    }
    for (slot = 0; slot < N64_ABI_TEXANIM_MAX; slot++) {
        if (!n64AbiTexAnims[slot].used) {
            n64AbiTexAnims[slot].used = 1U;
            n64AbiTexAnims[slot].bank_cnt = bcnt;
            n64AbiTexAnims[slot].cur_bank = (u8)init_bank;
            n64AbiTexAnims[slot].tick_acc = 0U;
            n64AbiTexAnims[slot].paused = 0U;
            n64AbiTexAnims[slot].mp4_anim_id = mp4_anim;
            n64AbiTexAnims[slot].hmf_id = hmf_id;
            ctx->r[2] = (u32)slot;
            return;
        }
    }
    ctx->r[2] = 0xFFFFFFFFU;
}

/* MP2 Hu3DTexAnimFrameSet(s16 animId, s16 frame) */
void N64Abi_TexAnimFrameSet(N64CpuCtx *ctx)
{
    s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 frame = (s32)(s16)(ctx->r[5] & 0xFFFFU);

    if (slot >= 0 && slot < N64_ABI_TEXANIM_MAX && n64AbiTexAnims[slot].used) {
        N64AbiTexAnim *ta = &n64AbiTexAnims[slot];
        if (ta->mp4_anim_id >= 0 && ta->mp4_anim_id < HU3D_TEXANIM_MAX) {
            ANIMDATA *anim = Hu3DTexAnimData[ta->mp4_anim_id].anim;
            ta->paused = 1U;
            Hu3DAnimAttrSet(ta->mp4_anim_id, 0x0001U); /* HU3D_ANIM_ATTR_ANIMON */
            if (frame < 0) {
                frame = 0;
            }
            if (anim != NULL && anim->bankNum == 1 && anim->bank != NULL && anim->bank[0].timeNum > 1) {
                if (frame >= anim->bank[0].timeNum) {
                    frame = anim->bank[0].timeNum - 1;
                }
                Hu3DAnmNoSet(ta->mp4_anim_id, frame);
                ta->cur_bank = (u8)frame;
            } else if (ta->bank_cnt > 0U) {
                if (frame >= (s32)ta->bank_cnt) {
                    frame = (s32)ta->bank_cnt - 1;
                }
                Hu3DAnimBankSet(ta->mp4_anim_id, frame);
                ta->cur_bank = (u8)frame;
            }
        }
    }
    ctx->r[2] = 0U;
}

/* MP2 Hu3DTexAnimAttrSet(s16 animId, s16 mask, s16 val) */
void N64Abi_TexAnimAttrSet(N64CpuCtx *ctx)
{
    s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 mask = ctx->r[5] & 0xFFFFU;
    u32 val = ctx->r[6] & 0xFFFFU;

    if (slot >= 0 && slot < N64_ABI_TEXANIM_MAX && n64AbiTexAnims[slot].used) {
        N64AbiTexAnim *ta = &n64AbiTexAnims[slot];
        if ((mask & 1U) != 0U) {
            ta->paused = (val & 1U) ? 1U : 0U;
            if (ta->mp4_anim_id >= 0 && ta->mp4_anim_id < HU3D_TEXANIM_MAX) {
                if (ta->paused) {
                    Hu3DAnimAttrSet(ta->mp4_anim_id, 0x0001U);
                } else {
                    Hu3DAnimAttrReset(ta->mp4_anim_id, 0x0001);
                }
            }
        }
    }
    ctx->r[2] = 0U;
}
