/* Auto-generated N64 overlay runtime glue for MP3 ovl 47 (m347: Storm Chasers) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "dolphin.h"
#include "datadir_enum.h"
#include "m347_files.inc"

extern int m347_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m347_data_img[1008];

static N64RecompCtx m347_mem;
static N64CpuCtx m347_cpu;

#define M347_TEX_MAX 24

typedef struct {
    s16 hmf_id;
    s16 kind; /* 0 = plant (0x80500005), 1 = mole (0x80500009), 2 = dirt (0x8050000B) */
} M347TexSlot;

static M347TexSlot m347_tex_slots[M347_TEX_MAX];
static s32 m347_tex_count = 0;
static ANIMDATA *m347_atb_cache[3];
static s32 m347_trip_recover[4];

static void m347_copy_bmp(HSFBITMAP *db, const ANIMBMP *sb)
{
    u8 fmt = (u8)(sb->dataFmt & ANIM_BMP_FMTMASK);

    if (fmt == ANIM_BMP_RGB5A3 || fmt == ANIM_BMP_RGB5A3_DUPE) {
        db->dataFmt = 5;
        db->pixSize = 16;
    } else if (fmt == ANIM_BMP_RGBA8) {
        db->dataFmt = 6;
        db->pixSize = 32;
    } else if (fmt == ANIM_BMP_C8) {
        db->dataFmt = 9;
        db->pixSize = 8;
        db->palSize = sb->palNum;
        db->palData = (u16 *)sb->palData;
    } else if (fmt == ANIM_BMP_C4) {
        db->dataFmt = 8;
        db->pixSize = 4;
        db->palSize = sb->palNum;
        db->palData = (u16 *)sb->palData;
    }
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
}

static void m347_reset_state(void)
{
    s32 i;

    for (i = 0; i < M347_TEX_MAX; i++) {
        m347_tex_slots[i].hmf_id = -1;
        m347_tex_slots[i].kind = -1;
    }
    m347_tex_count = 0;
    for (i = 0; i < 3; i++) {
        m347_atb_cache[i] = NULL;
    }
    for (i = 0; i < 4; i++) {
        m347_trip_recover[i] = 0;
    }
}

static f32 m347_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m347_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

static s16 m347_find_hmf_by_data_ptr(N64CpuCtx *ctx, u32 data_ptr)
{
    u32 hmf_base;
    s32 i;

    hmf_base = n64_rd32(ctx, 0x800D03F8U);
    if (hmf_base == 0U) {
        return -1;
    }
    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        if (n64_rd32(ctx, hmf_base + (u32)i * N64_HMF_STRIDE + 0x64U) == data_ptr) {
            return (s16)i;
        }
    }
    return -1;
}

static s16 m347_kind_from_name_ptr(u32 name_ptr)
{
    if (name_ptr == 0x8010CBB4U) {
        return 1; /* mole: 247_tyropu1_DEF */
    }
    if (name_ptr == 0x8010CBC4U) {
        return 2; /* dirt: s247_004_DEF */
    }
    return 0; /* potted plant: pakkun_optimized_00_DEF (0x8010CC18) */
}

static void m347_apply_mole_layer(s16 hmf_id, s16 kind)
{
    N64AbiState *st;
    s16 mp4_mdl;

    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    if (kind == 1) {
        Hu3DModelLayerSet(mp4_mdl, 4);
    } else if (kind == 2) {
        Hu3DModelLayerSet(mp4_mdl, 2);
    }
}

static u32 m347_alloc_tex_slot(s16 hmf_id, s16 kind)
{
    s32 slot;

    m347_apply_mole_layer(hmf_id, kind);
    if (m347_tex_count + 1 >= M347_TEX_MAX) {
        return 0U;
    }
    m347_tex_count++;
    slot = m347_tex_count;
    m347_tex_slots[slot].hmf_id = hmf_id;
    m347_tex_slots[slot].kind = kind;
    return (u32)slot;
}

/* Fix potted plant water flash + Monty Mole & dirt texture animations */
void m347_tex_anim_create(N64CpuCtx *ctx)
{
    s16 hmf_id;
    s16 kind;

    hmf_id = m347_find_hmf_by_data_ptr(ctx, ctx->r[4]);
    kind = m347_kind_from_name_ptr(ctx->r[7]);
    ctx->r[2] = m347_alloc_tex_slot(hmf_id, kind);
}

void m347_tex_anim_clone(N64CpuCtx *ctx)
{
    s16 hmf_id;
    s32 src_id;
    s16 kind;

    hmf_id = m347_find_hmf_by_data_ptr(ctx, ctx->r[4]);
    src_id = (s32)ctx->r[5];
    if (src_id > 0 && src_id < M347_TEX_MAX && m347_tex_slots[src_id].kind >= 0) {
        kind = m347_tex_slots[src_id].kind;
    } else {
        kind = m347_kind_from_name_ptr(ctx->r[7]);
    }
    ctx->r[2] = m347_alloc_tex_slot(hmf_id, kind);
}

void m347_tex_anim_bank_set(N64CpuCtx *ctx)
{
    static const s32 k_atb_ids[3] = { (s32)0x80500005U, (s32)0x80500009U, (s32)0x8050000BU };
    s32 slot;
    s32 bank;
    s16 hmf_id;
    s16 kind;
    ANIMDATA *anm;
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    const ANIMBMP *sb;

    slot = (s32)(s16)ctx->r[4];
    bank = (s32)(s16)ctx->r[5];
    if (slot <= 0 || slot >= M347_TEX_MAX) {
        return;
    }
    hmf_id = m347_tex_slots[slot].hmf_id;
    kind = m347_tex_slots[slot].kind;
    if (hmf_id < 0 || kind < 0 || kind >= 3) {
        return;
    }
    if (m347_atb_cache[kind] == NULL) {
        s32 dnum = N64ModelDataNumQuiet(k_atb_ids[kind]);
        void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_DVD) : NULL;
        if (raw != NULL) {
            m347_atb_cache[kind] = HuSprAnimRead(raw);
        }
    }
    anm = m347_atb_cache[kind];
    if (anm == NULL || anm->bmp == NULL || anm->bmpNum <= 0) {
        return;
    }
    if (bank < 0) {
        bank = 0;
    }
    if (bank >= anm->bmpNum) {
        bank = anm->bmpNum - 1;
    }
    st = N64AbiStateGet();
    if (st == NULL || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->bitmap == NULL || hsf->bitmapNum <= 0) {
        return;
    }
    sb = &anm->bmp[bank];
    m347_copy_bmp(&hsf->bitmap[0], sb);
    if (kind == 0 && hsf->bitmapNum > 1) {
        m347_copy_bmp(&hsf->bitmap[1], sb);
    }
    GXInvalidateTexAll();
}

/* Fix ground dirt mound rendering on top of Monty Mole: push dirt HMF (kind == 2)
 * -12.0f in Z (away from the +Z camera) so Monty Mole is strictly closer in depth. */
void m347_dirt_pos_set(N64CpuCtx *ctx)
{
    s16 hmf_id;
    s32 i;
    s32 is_dirt;

    hmf_id = (s16)ctx->r[4];
    is_dirt = 0;
    for (i = 1; i <= m347_tex_count && i < M347_TEX_MAX; i++) {
        if (m347_tex_slots[i].hmf_id == hmf_id && m347_tex_slots[i].kind == 2) {
            is_dirt = 1;
            break;
        }
    }
    if (is_dirt) {
        union {
            u32 u;
            f32 f;
        } zc;
        zc.u = ctx->r[7];
        zc.f -= 12.0f;
        ctx->r[7] = zc.u;
    }
    n64_call_sys(ctx, 0x8001C0C4U);
}

static void m347_sync_player_hmf(N64CpuCtx *ctx, u32 obj_vaddr, f32 px, f32 pz)
{
    u32 hmf_base;
    u32 mdl_ptr;
    s16 hmf_id;
    s16 shd_id;

    hmf_base = n64_rd32(ctx, 0x800D03F8U);
    mdl_ptr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (hmf_base == 0U || mdl_ptr == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_ptr);
    if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX) {
        u32 h = hmf_base + (u32)hmf_id * N64_HMF_STRIDE;
        m347_wr_f32(ctx, h + 0x0CU, px);
        m347_wr_f32(ctx, h + 0x14U, pz);
    }
    shd_id = (s16)n64_rd16s(ctx, mdl_ptr + 2U);
    if (shd_id >= 0 && shd_id < N64_ABI_HMF_MAX) {
        u32 h = hmf_base + (u32)shd_id * N64_HMF_STRIDE;
        m347_wr_f32(ctx, h + 0x0CU, px);
        m347_wr_f32(ctx, h + 0x14U, pz);
    }
}

/* Fix player-vs-player collision and Monty Mole trip animation loop recovery */
void m347_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    s32 p_idx;
    s32 j;
    u32 work_vaddr;
    u32 work2_vaddr;
    f32 px, py, pz;

    obj_vaddr = ctx->r[4];
    n64_call_sys(ctx, 0x800DDD94U);

    if (obj_vaddr == 0U) {
        return;
    }
    p_idx = -1;
    for (j = 0; j < 4; j++) {
        if (n64_rd32(ctx, 0x800EC598U + (u32)j * 4U) == obj_vaddr) {
            p_idx = j;
            break;
        }
    }
    if (p_idx < 0) {
        return;
    }

    /* 1. Solid player-vs-player collision push (radius 82.0f, clamped inside R=460.0f) */
    px = m347_rd_f32(ctx, obj_vaddr + 0x18U);
    py = m347_rd_f32(ctx, obj_vaddr + 0x1CU);
    pz = m347_rd_f32(ctx, obj_vaddr + 0x20U);
    for (j = 0; j < 4; j++) {
        u32 other;
        f32 ox, oy, oz;
        f32 dx, dy, dz, d2;
        if (j == p_idx) {
            continue;
        }
        other = n64_rd32(ctx, 0x800EC598U + (u32)j * 4U);
        if (other == 0U) {
            continue;
        }
        ox = m347_rd_f32(ctx, other + 0x18U);
        oy = m347_rd_f32(ctx, other + 0x1CU);
        oz = m347_rd_f32(ctx, other + 0x20U);
        dy = py - oy;
        if (dy < 0.0f) {
            dy = -dy;
        }
        if (dy >= 70.0f) {
            continue;
        }
        dx = px - ox;
        dz = pz - oz;
        d2 = dx * dx + dz * dz;
        if (d2 < 82.0f * 82.0f) {
            f32 nx, nz, push, r2;
            if (d2 > 0.0001f) {
                f32 dist = n64_sqrt_s(d2);
                nx = dx / dist;
                nz = dz / dist;
                push = (82.0f - dist) * 0.5f;
            } else {
                nx = 1.0f;
                nz = 0.0f;
                push = 41.0f;
            }
            px += nx * push;
            pz += nz * push;
            ox -= nx * push;
            oz -= nz * push;
            r2 = px * px + pz * pz;
            if (r2 > 460.0f * 460.0f) {
                f32 sc = 460.0f / n64_sqrt_s(r2);
                px *= sc;
                pz *= sc;
            }
            r2 = ox * ox + oz * oz;
            if (r2 > 460.0f * 460.0f) {
                f32 sc = 460.0f / n64_sqrt_s(r2);
                ox *= sc;
                oz *= sc;
            }
            m347_wr_f32(ctx, obj_vaddr + 0x18U, px);
            m347_wr_f32(ctx, obj_vaddr + 0x20U, pz);
            m347_wr_f32(ctx, other + 0x18U, ox);
            m347_wr_f32(ctx, other + 0x20U, oz);
            m347_sync_player_hmf(ctx, obj_vaddr, px, pz);
            m347_sync_player_hmf(ctx, other, ox, oz);
        }
    }

    /* 2. Populate MP3 work+0x5C (mot_bits) and recover from Monty Mole trip motion 0x21 */
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    if (work_vaddr != 0U) {
        u16 cur_m;
        u32 state3c;
        u32 air20;
        f32 y24;

        cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
        work2_vaddr = 0x8010CD80U + (u32)p_idx * 0x58U;
        state3c = n64_rd32(ctx, work2_vaddr + 0x3CU);
        air20 = n64_rd32(ctx, work2_vaddr + 0x20U);
        y24 = m347_rd_f32(ctx, work2_vaddr + 0x24U);

        if ((state3c == 1U || state3c == 2U) && air20 == 1U && y24 <= 0.0f) {
            m347_trip_recover[p_idx]++;
            if (m347_trip_recover[p_idx] >= 20 || cur_m != 0x21U) {
                u32 saved_r4 = ctx->r[4];
                u32 saved_r5 = ctx->r[5];
                ctx->r[4] = obj_vaddr;
                ctx->r[5] = 0U;
                N64Abi_PlayerMotionSet(ctx);
                ctx->r[4] = saved_r4;
                ctx->r[5] = saved_r5;
                n64_wr32(ctx, work_vaddr + 0x5CU, 0x00002U);
                m347_trip_recover[p_idx] = 0;
            } else {
                n64_wr32(ctx, work_vaddr + 0x5CU, 0U);
            }
        } else {
            m347_trip_recover[p_idx] = 0;
            n64_wr32(ctx, work_vaddr + 0x5CU, (cur_m == 0U) ? 0x00002U : 0U);
        }
    }
}

static const N64OvlDesc m347_desc = {
    N64_GAME_MP3,
    47,
    347,
    DATADIR_M347,
    m347_data_nums,
    M347_DATA_COUNT,
    0x801059A0U,
    0x8010C8B0U,
    0x8010C8B0U,
    0x8010CCA0U,
    0x8010CCA0U,
    0x8010CF80U,
    0x801059A0U,
    m347_data_img,
    1008U,
    m347_dispatch
};

void ObjectSetup(void)
{
    m347_reset_state();
    N64DataSetup(m347_desc.data_dir, m347_desc.data_nums, m347_desc.data_count);
    if (N64RecompInit(&m347_mem, &m347_cpu, &m347_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m347_desc.game, m347_desc.ovl_id, N64_ABI_KIND_BATTLE, m347_desc.entry_addr);
}
