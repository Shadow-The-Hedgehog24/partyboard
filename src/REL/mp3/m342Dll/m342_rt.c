/* Auto-generated N64 overlay runtime glue for MP3 ovl 42 (m342: Stacked Deck) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m342_files.inc"

extern int m342_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m342_data_img[1120];

static N64RecompCtx m342_mem;
static N64CpuCtx m342_cpu;

static ANIMDATA *m342_card_anm[6];
static s16 m342_smoke_hmf = -1;

static f32 m342_u32_to_f32(u32 u)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = u;
    return cvt.f;
}

static u32 m342_f32_to_u32(f32 f)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = f;
    return cvt.u;
}

/* Swap card front face bitmap (bmp[0] on 0x004B0008) from cached ATB 0x804B0002..0x804B0007
 * replacing stubbed Hu3DAnimCreateFromPtr (0x800323CC). */
void m342_card_tex_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_ptr;
    u32 tex_ptr;
    s32 tex_idx;
    s32 i;
    s16 hmf_id;
    s16 mp4_mdl;
    HSFDATA *hsf;
    ANIMBMP *sb;
    HSFBITMAP *db;

    ctx->r[2] = 0U;
    st = N64AbiStateGet();
    if (st == NULL || st->hmf_pool_vaddr == 0U) {
        return;
    }
    data_ptr = ctx->r[4];
    tex_ptr = ctx->r[5];
    tex_idx = -1;
    for (i = 0; i < 6; i++) {
        if (n64_rd32(ctx, 0x8010F708U + (u32)(i * 4)) == tex_ptr && tex_ptr != 0U) {
            tex_idx = i;
            break;
        }
    }
    if (tex_idx < 0 || tex_idx >= 6) {
        return;
    }
    hmf_id = -1;
    for (i = 0; i < N64_ABI_HMF_MAX; i++) {
        if (st->hmfs[i].used &&
            n64_rd32(ctx, st->hmf_pool_vaddr + (u32)i * N64_HMF_STRIDE + 0x64U) == data_ptr) {
            hmf_id = (s16)i;
            break;
        }
    }
    if (hmf_id < 0) {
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
    if (m342_card_anm[tex_idx] == NULL) {
        s32 dnum = N64ModelDataNumQuiet(0x804B0002 + tex_idx);
        void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_MODEL) : NULL;
        if (raw != NULL) {
            m342_card_anm[tex_idx] = HuSprAnimRead(raw);
        }
    }
    if (m342_card_anm[tex_idx] == NULL || m342_card_anm[tex_idx]->bmp == NULL ||
        m342_card_anm[tex_idx]->bmpNum <= 0) {
        return;
    }
    sb = &m342_card_anm[tex_idx]->bmp[0];
    db = &hsf->bitmap[0];
    if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3 ||
        (sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGB5A3_DUPE) {
        db->dataFmt = 5;
        db->pixSize = 16;
    } else if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_RGBA8) {
        db->dataFmt = 6;
        db->pixSize = 32;
    } else if ((sb->dataFmt & ANIM_BMP_FMTMASK) == ANIM_BMP_C8) {
        db->dataFmt = 9;
        db->pixSize = 8;
        db->palSize = sb->palNum;
        db->palData = (u16 *)sb->palData;
    }
    db->sizeX = sb->sizeX;
    db->sizeY = sb->sizeY;
    db->data = sb->data;
    GXInvalidateTexAll();
}

/* Fix ground-pound card selection: populate MP3 work+0x5C (mot_bits = 0x200 during ground pound)
 * because N64Abi_PlayerMotionSet only populates work+0x5C for MP1/MP2. */
void m342_player_tick(N64CpuCtx *ctx)
{
    u32 obj_vaddr;
    u32 work_vaddr;

    obj_vaddr = ctx->r[4];
    n64_call_sys(ctx, 0x800DDD94U);
    if (obj_vaddr == 0U) {
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    if (work_vaddr != 0U) {
        u16 status = (u16)n64_rd16u(ctx, work_vaddr + 0x50U);
        u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
        u32 bits = 0U;
        if ((status & 0x0080U) != 0U || cur_m == 8U || cur_m == 0x12U) {
            bits = 0x200U;
        }
        n64_wr32(ctx, work_vaddr + 0x5CU, bits);
    }
}

/* Fix ? overlay card (model[2], 0x004B000B) Z-fighting with character card (model[0], 0x004B0008):
 * hide model[2] completely when alpha == 0, and raise it +1.8f above model[0] when visible. */
void m342_qmark_alpha_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    u32 alpha;
    s16 mp4_mdl;

    st = N64AbiStateGet();
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    alpha = ctx->r[5] & 0xFFU;
    n64_call_sys(ctx, 0x8001F9E4U);
    if (st != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
        if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
            if (alpha == 0U) {
                Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
            } else {
                Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_DISPOFF);
            }
        }
    }
}

void m342_qmark_pos_set(N64CpuCtx *ctx)
{
    f32 y = m342_u32_to_f32(ctx->r[6]);

    ctx->r[6] = m342_f32_to_u32(y + 1.8f);
    n64_call_sys(ctx, 0x8001C0C4U);
}

static void m342_smoke_sync(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 state;
    s16 mp4_mdl;

    st = N64AbiStateGet();
    if (st == NULL || m342_smoke_hmf < 0 || m342_smoke_hmf >= N64_ABI_HMF_MAX ||
        !st->hmfs[m342_smoke_hmf].used) {
        return;
    }
    mp4_mdl = st->hmfs[m342_smoke_hmf].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    state = (s16)n64_rd16s(ctx, 0x80111170U);
    if (state == 2) {
        Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_DISPOFF);
    } else {
        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
    }
}

static int m342_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;
    int ret;

    if (addr == 0x801059A0U) {
        for (i = 0; i < 6; i++) {
            m342_card_anm[i] = NULL;
        }
        m342_smoke_hmf = -1;
    }
    ret = m342_dispatch(ctx, addr);
    if (addr == 0x8010DAE4U) {
        u32 mdl_arr = n64_rd32(ctx, ctx->r[4] + 0x40U);
        if (mdl_arr != 0U) {
            m342_smoke_hmf = (s16)n64_rd16s(ctx, mdl_arr);
        }
        m342_smoke_sync(ctx);
    } else if (addr == 0x8010D98CU) {
        m342_smoke_sync(ctx);
    }
    return ret;
}

static const N64OvlDesc m342_desc = {
    N64_GAME_MP3,
    42,
    342,
    DATADIR_M342,
    m342_data_nums,
    M342_DATA_COUNT,
    0x801059A0U,
    0x8010F290U,
    0x8010F290U,
    0x8010F6F0U,
    0x8010F6F0U,
    0x80111180U,
    0x801059A0U,
    m342_data_img,
    1120U,
    m342_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m342_desc.data_dir, m342_desc.data_nums, m342_desc.data_count);
    if (N64RecompInit(&m342_mem, &m342_cpu, &m342_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m342_desc.game, m342_desc.ovl_id, N64_ABI_KIND_BATTLE, m342_desc.entry_addr);
}
