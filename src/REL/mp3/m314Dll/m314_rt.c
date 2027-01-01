/* Auto-generated N64 overlay runtime glue for MP3 ovl 14 (m314: Hyper Hydrants) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m314_files.inc"

extern int m314_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m314_data_img[352];

static N64RecompCtx m314_mem;
static N64CpuCtx m314_cpu;

/* Water spray particle emitter (2 teams x 16 water droplets) */
#define M314_PTCL_TEAMS 2
#define M314_PTCL_COUNT 16
typedef struct m314_ptcl_sys {
    u8 active;
    s16 hmf_id;
    u32 work_va;
    u32 items_va;
    s16 drop_mp4[M314_PTCL_COUNT];
} M314PtclSys;

static M314PtclSys m314_ptcl[M314_PTCL_TEAMS];
static s32 m314_ptcl_cnt;

static f32 m314_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

/* MP3 2v2 expects unique GwPlayer[i].group values: 0,1 = Team A, 2,3 = Team B */
static void m314_fix_2v2_groups(N64CpuCtx *ctx)
{
    u8 g[4];
    s32 i;
    u8 next_a;
    u8 next_b;

    for (i = 0; i < 4; i++) {
        g[i] = (u8)n64_rd8u(ctx, 0x800D1108U + (u32)i * 0x38U);
        if (g[i] >= 2U) {
            return;
        }
    }
    next_a = 0U;
    next_b = 2U;
    for (i = 0; i < 4; i++) {
        u8 new_g = (g[i] == 0U) ? next_a++ : next_b++;
        n64_wr8(ctx, 0x800D1108U + (u32)i * 0x38U, new_g);
    }
}

/* Implement Hu3DParticleInit (0x80013390) for m314 water sprays so pumping
 * spawns droplets, ticks fn_80108788, and extinguishes Podoboos! */
void m314_particle_init(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 hmf_id;
    u32 hmf_entry;
    u32 hmf_data_va;
    u32 work_va;
    u32 items_va;
    s16 base_mp4;
    s32 slot;
    s32 k;

    st = N64AbiStateGet();
    hmf_id = (s16)(ctx->r[4] & 0xFFFFU);
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX ||
        !st->hmfs[hmf_id].used || m314_ptcl_cnt >= M314_PTCL_TEAMS) {
        return;
    }
    work_va = N64HeapAlloc(&m314_mem, 0x60U, 0x7918U);
    items_va = N64HeapAlloc(&m314_mem, (u32)(M314_PTCL_COUNT * 0x30), 0x7918U);
    if (work_va == 0U || items_va == 0U) {
        return;
    }
    {
        void *wp = N64RecompTryPtr(&m314_mem, work_va);
        void *ip = N64RecompTryPtr(&m314_mem, items_va);
        if (wp != NULL) {
            memset(wp, 0, 0x60U);
        }
        if (ip != NULL) {
            memset(ip, 0, (u32)(M314_PTCL_COUNT * 0x30));
        }
    }
    n64_wr32(ctx, work_va + 0x58U, items_va);

    hmf_entry = n64_rd32(ctx, 0x800D03F8U) + (u32)hmf_id * N64_HMF_STRIDE;
    n64_wr32(ctx, hmf_entry + 0xBCU, work_va);
    hmf_data_va = n64_rd32(ctx, hmf_entry + 0x64U);
    if (hmf_data_va != 0U) {
        n64_wr16(ctx, hmf_data_va + 0x1AU, (u16)M314_PTCL_COUNT);
    }

    slot = m314_ptcl_cnt++;
    m314_ptcl[slot].active = 1U;
    m314_ptcl[slot].hmf_id = hmf_id;
    m314_ptcl[slot].work_va = work_va;
    m314_ptcl[slot].items_va = items_va;
    base_mp4 = st->hmfs[hmf_id].mp4_mdl;
    if (base_mp4 >= 0 && base_mp4 < HU3D_MODEL_MAX) {
        Hu3DModelAttrSet(base_mp4, HU3D_ATTR_DISPOFF);
    }
    for (k = 0; k < M314_PTCL_COUNT; k++) {
        s16 link_mdl = (base_mp4 >= 0 && base_mp4 < HU3D_MODEL_MAX)
            ? Hu3DModelLink(base_mp4) : -1;
        m314_ptcl[slot].drop_mp4[k] = link_mdl;
        if (link_mdl >= 0 && link_mdl < HU3D_MODEL_MAX) {
            Hu3DModelAttrSet(link_mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

/* Tick fn_80108788 water physics + Podoboo hit detection and sync visuals */
static void m314_particle_tick(N64CpuCtx *ctx)
{
    s32 slot;
    s32 k;
    u32 saved_r4;

    for (slot = 0; slot < m314_ptcl_cnt; slot++) {
        if (!m314_ptcl[slot].active) {
            continue;
        }
        saved_r4 = ctx->r[4];
        ctx->r[4] = (u32)(u16)m314_ptcl[slot].hmf_id;
        m314_dispatch(ctx, 0x80108788U);
        ctx->r[4] = saved_r4;

        for (k = 0; k < M314_PTCL_COUNT; k++) {
            s16 dmp4 = m314_ptcl[slot].drop_mp4[k];
            u32 item_va = m314_ptcl[slot].items_va + (u32)(k * 0x30);
            f32 px, py, pz, sc;

            if (dmp4 < 0 || dmp4 >= HU3D_MODEL_MAX) {
                continue;
            }
            px = m314_rd_f32(ctx, item_va + 0x0CU);
            py = m314_rd_f32(ctx, item_va + 0x10U);
            pz = m314_rd_f32(ctx, item_va + 0x14U);
            sc = m314_rd_f32(ctx, item_va + 0x04U);
            if (py <= 0.5f) {
                Hu3DModelAttrSet(dmp4, HU3D_ATTR_DISPOFF);
            } else {
                if (sc < 0.3f) {
                    sc = 1.0f;
                }
                Hu3DModelAttrReset(dmp4, HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(dmp4, px, py, pz);
                Hu3DModelScaleSet(dmp4, sc, sc, sc);
            }
        }
    }
}

/* Neutralize heavy white vignette sprite (0x002F0001) into subtle dark tint */
void m314_fix_vignette_spr(s16 espr_grp_id)
{
    N64AbiState *st;
    s16 mp4_grp;

    st = N64AbiStateGet();
    if (st == NULL || espr_grp_id < 0 || espr_grp_id >= N64_ABI_SPR_GRP_MAX ||
        !st->spr_grps[espr_grp_id].used) {
        return;
    }
    mp4_grp = st->spr_grps[espr_grp_id].mp4_grp;
    if (mp4_grp != HUSPR_GRP_NONE) {
        HuSprColorSet(mp4_grp, 0, 0, 0, 0);
        HuSprTPLvlSet(mp4_grp, 0, 0.25f);
    }
}

static int m314_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    int ret;

    if (addr == 0x801059A0U) {
        m314_ptcl_cnt = 0;
        memset(m314_ptcl, 0, sizeof(m314_ptcl));
        m314_fix_2v2_groups(ctx);
    }
    ret = m314_dispatch(ctx, addr);
    if (addr == 0x80107A90U) {
        /* Tick water spray particle system when team 0 emitter updates */
        if (ctx->r[4] != 0U && n64_rd32(ctx, ctx->r[4] + 0x4CU) == 0U) {
            m314_particle_tick(ctx);
        }
    }
    return ret;
}

static const N64OvlDesc m314_desc = {
    N64_GAME_MP3,
    14,
    314,
    DATADIR_M314,
    m314_data_nums,
    M314_DATA_COUNT,
    0x801059A0U,
    0x8010BDE0U,
    0x8010BDE0U,
    0x8010BF40U,
    0x8010BF40U,
    0x8010C040U,
    0x801059A0U,
    m314_data_img,
    352U,
    m314_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m314_desc.data_dir, m314_desc.data_nums, m314_desc.data_count);
    if (N64RecompInit(&m314_mem, &m314_cpu, &m314_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m314_desc.game, m314_desc.ovl_id, N64_ABI_KIND_2V2, m314_desc.entry_addr);
}
