/* Auto-generated N64 overlay runtime glue for MP3 ovl 46 (m346: Slap Down) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "dolphin.h"
#include "datadir_enum.h"
#include "m346_files.inc"

extern int m346_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m346_data_img[880];

static N64RecompCtx m346_mem;
static N64CpuCtx m346_cpu;

#define M346_ATB_BASE 0x804F0001U
#define M346_ATB_MAX  22
#define M346_SFX_RING 8

static ANIMDATA *m346_atb_cache[M346_ATB_MAX];
static s32 m346_47b_handles[M346_SFX_RING];
static s32 m346_47b_ttl[M346_SFX_RING];
static s32 m346_47a_handle = -1;

static void m346_reset_state(void)
{
    s32 i;

    for (i = 0; i < M346_ATB_MAX; i++) {
        m346_atb_cache[i] = NULL;
    }
    for (i = 0; i < M346_SFX_RING; i++) {
        m346_47b_handles[i] = -1;
        m346_47b_ttl[i] = 0;
    }
    m346_47a_handle = -1;
}

static void m346_copy_bmp(HSFBITMAP *db, const ANIMBMP *sb)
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

static s16 m346_find_hmf_by_data_ptr(N64CpuCtx *ctx, u32 data_ptr)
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

/* Fix identical flower/target/paddle textures: resolve ATB pointer from BSS tables
 * and swap bitmap onto the target HSF model (bmp[1] for 0x004F0016 flowers, bmp[0]
 * for 0x004F0018 paddles and 0x004F0019 target display). */
void m346_tex_swap(N64CpuCtx *ctx)
{
    u32 data_ptr;
    u32 atb_ptr;
    u32 atb_id;
    s32 bmp_idx;
    s32 i;
    s16 hmf_id;
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    ANIMDATA *anm;
    u32 cache_idx;

    data_ptr = ctx->r[4];
    atb_ptr = ctx->r[5];
    atb_id = 0U;
    bmp_idx = 0;

    if (atb_ptr != 0U) {
        for (i = 0; i < 6; i++) {
            if (n64_rd32(ctx, 0x8010AA78U + (u32)i * 4U) == atb_ptr) {
                atb_id = 0x804F0001U + (u32)i;
                bmp_idx = 1;
                break;
            }
        }
        if (atb_id == 0U) {
            for (i = 0; i < 5; i++) {
                if (n64_rd32(ctx, 0x8010AA58U + (u32)i * 4U) == atb_ptr) {
                    atb_id = 0x804F0011U + (u32)i;
                    bmp_idx = 0;
                    break;
                }
            }
        }
        if (atb_id == 0U) {
            for (i = 0; i < 4; i++) {
                if (n64_rd32(ctx, 0x8010AA20U + (u32)i * 4U) == atb_ptr) {
                    atb_id = 0x804F0007U + (u32)i;
                    bmp_idx = 0;
                    break;
                }
            }
        }
    }

    if (atb_id >= M346_ATB_BASE && atb_id < M346_ATB_BASE + M346_ATB_MAX) {
        cache_idx = atb_id - M346_ATB_BASE;
        if (m346_atb_cache[cache_idx] == NULL) {
            s32 dnum = N64ModelDataNumQuiet((s32)atb_id);
            void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_DVD) : NULL;
            if (raw != NULL) {
                m346_atb_cache[cache_idx] = HuSprAnimRead(raw);
            }
        }
        anm = m346_atb_cache[cache_idx];
        hmf_id = m346_find_hmf_by_data_ptr(ctx, data_ptr);
        st = N64AbiStateGet();
        if (anm != NULL && anm->bmp != NULL && anm->bmpNum > 0 &&
            st != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
            mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
            if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
                hsf = Hu3DData[mp4_mdl].hsf;
                if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->bitmap != NULL && bmp_idx < hsf->bitmapNum) {
                    m346_copy_bmp(&hsf->bitmap[bmp_idx], &anm->bmp[0]);
                    GXInvalidateTexAll();
                }
            }
        }
    }

    ctx->r[2] = 0U;
}

/* Fix looping slap SFX (0x047B has a bogus DSP loop in mpgcsnd.msm Bank 346):
 * track played handles and auto-stop after 15 ticks (~0.50s, matching 11187/22050). */
void m346_fx_play_47b(N64CpuCtx *ctx)
{
    s32 h;
    s32 i;
    s32 slot;

    n64_call_sys(ctx, 0x8004AC98U);
    h = (s32)ctx->r[2];
    if (h >= 0) {
        slot = -1;
        for (i = 0; i < M346_SFX_RING; i++) {
            if (m346_47b_handles[i] < 0) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            slot = 0;
            if (m346_47b_handles[0] >= 0) {
                N64FXStop(m346_47b_handles[0]);
            }
        }
        m346_47b_handles[slot] = h;
        m346_47b_ttl[slot] = 15;
    }
}

void m346_fx_play_47a(N64CpuCtx *ctx)
{
    if (m346_47a_handle >= 0) {
        N64FXStop(m346_47a_handle);
        m346_47a_handle = -1;
    }
    n64_call_sys(ctx, 0x8004AA88U);
    m346_47a_handle = (s32)ctx->r[2];
}

void m346_fx_stop(N64CpuCtx *ctx)
{
    s32 i;

    if (ctx->r[4] == 0xFFFFFFFFU) {
        for (i = 0; i < M346_SFX_RING; i++) {
            if (m346_47b_handles[i] >= 0) {
                N64FXStop(m346_47b_handles[i]);
                m346_47b_handles[i] = -1;
                m346_47b_ttl[i] = 0;
            }
        }
        if (m346_47a_handle >= 0) {
            N64FXStop(m346_47a_handle);
            m346_47a_handle = -1;
        }
        N64FXAllFadeOut(1);
        return;
    }
    if ((s32)ctx->r[4] == m346_47a_handle) {
        m346_47a_handle = -1;
    }
    n64_call_sys(ctx, 0x8004AD50U);
}

static int m346_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x80109EE8U) {
        s32 i;
        for (i = 0; i < M346_SFX_RING; i++) {
            if (m346_47b_handles[i] >= 0) {
                m346_47b_ttl[i]--;
                if (m346_47b_ttl[i] <= 0) {
                    N64FXStop(m346_47b_handles[i]);
                    m346_47b_handles[i] = -1;
                    m346_47b_ttl[i] = 0;
                }
            }
        }
    }
    return m346_dispatch(ctx, addr);
}

static const N64OvlDesc m346_desc = {
    N64_GAME_MP3,
    46,
    346,
    DATADIR_M346,
    m346_data_nums,
    M346_DATA_COUNT,
    0x801059A0U,
    0x8010A6A0U,
    0x8010A6A0U,
    0x8010AA10U,
    0x8010AA10U,
    0x8010C480U,
    0x801059A0U,
    m346_data_img,
    880U,
    m346_dispatch_wrap
};

void ObjectSetup(void)
{
    m346_reset_state();
    N64DataSetup(m346_desc.data_dir, m346_desc.data_nums, m346_desc.data_count);
    if (N64RecompInit(&m346_mem, &m346_cpu, &m346_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m346_desc.game, m346_desc.ovl_id, N64_ABI_KIND_BATTLE, m346_desc.entry_addr);
}
