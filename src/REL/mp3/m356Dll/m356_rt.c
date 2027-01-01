/* Auto-generated N64 overlay runtime glue for MP3 ovl 56 (m356: Crowd Cover) */
#include "n64mg/n64_abi.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m356_files.inc"
#include <string.h>

extern int m356_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m356_data_img[2240];

static N64RecompCtx m356_mem;
static N64CpuCtx m356_cpu;

/* Fix #1: Crowd sheets 0x00590001 (56 frames) and 0x00590002 (64 frames) are raw-only
 * N64 ImgPacks in m356.bin (no ATB). N64Abi_HuSprAnimRead returns -1 when no ATB exists,
 * leaving 0x800C9530[idx] NULL -> unmapped addr 0x00..0x18 and div-by-0 break 0x1C00 so
 * all 30 crowd models fail to spawn. Register raw-only ImgPacks directly into N64 heap
 * and 0x800C9530 so fn_8010A12C/fn_8010980C build and draw every crowd character cleanly. */
void m356_hu_spr_anim_read(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_vaddr;
    u32 pic_off;
    u32 bank_off;
    u32 pix_off0;
    u32 pal_off;
    u16 frame_cnt;
    u16 w;
    u16 h;
    u16 bpp;
    u16 pal_cnt;
    u32 fsize;
    u32 file_vaddr;
    u32 anm_vaddr;
    u8 *src_host;
    u8 *dst_host;
    s32 idx;
    u16 i;

    data_vaddr = ctx->r[4];
    n64_call_sys(ctx, 0x80055810U);
    if (ctx->r[2] != 0xFFFFFFFFU || data_vaddr == 0U) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL || st->mem == NULL || st->spr_anm_cnt >= N64_ABI_SPR_GRP_MAX) {
        return;
    }
    src_host = (u8 *)N64RecompTryPtr(st->mem, data_vaddr);
    if (src_host == NULL) {
        return;
    }
    pic_off = n64_rd32(ctx, data_vaddr + 0x00U);
    bank_off = n64_rd32(ctx, data_vaddr + 0x04U);
    pix_off0 = n64_rd32(ctx, data_vaddr + 0x08U);
    pal_off = n64_rd32(ctx, data_vaddr + 0x0CU);
    frame_cnt = (u16)n64_rd16u(ctx, data_vaddr + 0x10U);
    w = (u16)n64_rd16u(ctx, data_vaddr + 0x14U);
    h = (u16)n64_rd16u(ctx, data_vaddr + 0x16U);
    bpp = (u16)n64_rd16u(ctx, data_vaddr + 0x18U);
    pal_cnt = (u16)n64_rd8u(ctx, data_vaddr + 0x1AU);
    if ((pic_off != 0x20U && pic_off != 0x1BU) || frame_cnt == 0U || frame_cnt > 256U ||
        w == 0U || h == 0U) {
        return;
    }
    if (pal_off > 0U) {
        u32 p_entries = (pal_cnt > 0U) ? (u32)pal_cnt : 256U;
        fsize = pal_off + p_entries * 2U;
    } else {
        u32 bpp_bits = (u32)(bpp & 0xFFU);
        if (bpp_bits == 0U) {
            bpp_bits = 16U;
        }
        fsize = pix_off0 + ((u32)w * (u32)h * bpp_bits) / 8U;
    }
    file_vaddr = N64HeapAlloc(st->mem, fsize + 512U, 0x53505252U);
    if (file_vaddr == 0U) {
        return;
    }
    dst_host = (u8 *)N64RecompTryPtr(st->mem, file_vaddr);
    if (dst_host == NULL) {
        return;
    }
    memcpy(dst_host, src_host, fsize);
    memset(dst_host + fsize, 0, 512U);
    for (i = 0U; i < frame_cnt; i++) {
        u32 pv = file_vaddr + pic_off + (u32)i * 12U;
        u32 po = n64_rd32(ctx, pv);
        n64_wr32(ctx, pv, file_vaddr + po);
    }
    anm_vaddr = N64HeapAlloc(st->mem, 0x20U, 0x53505241U);
    if (anm_vaddr == 0U) {
        return;
    }
    n64_wr32(ctx, anm_vaddr + 0x00U, file_vaddr + pic_off);
    n64_wr32(ctx, anm_vaddr + 0x04U, (bank_off != 0U && bank_off < fsize) ? (file_vaddr + bank_off) : 0U);
    n64_wr32(ctx, anm_vaddr + 0x08U, (pix_off0 != 0U && pix_off0 < fsize) ? (file_vaddr + pix_off0) : 0U);
    n64_wr32(ctx, anm_vaddr + 0x0CU, (pal_off != 0U && pal_off < fsize) ? (file_vaddr + pal_off) : 0U);
    n64_wr16(ctx, anm_vaddr + 0x10U, frame_cnt);
    n64_wr16(ctx, anm_vaddr + 0x14U, w);
    n64_wr16(ctx, anm_vaddr + 0x16U, h);
    n64_wr16(ctx, anm_vaddr + 0x18U, bpp);
    n64_wr16(ctx, anm_vaddr + 0x1AU, pal_cnt);

    idx = st->spr_anm_cnt++;
    st->espr_anm_cnt = st->spr_anm_cnt;
    st->spr_anms[idx] = NULL;
    st->espr_anms[idx].used = 1;
    st->espr_anms[idx].file_vaddr = file_vaddr;
    st->espr_anms[idx].anm_vaddr = anm_vaddr;
    st->espr_anms[idx].pic_vaddr = file_vaddr + pic_off;
    st->espr_anms[idx].pal_vaddr = (pal_off != 0U && pal_off < fsize) ? (file_vaddr + pal_off) : 0U;
    st->espr_anms[idx].frame_cnt = frame_cnt;
    st->espr_anms[idx].bpp = bpp;
    n64_wr32(ctx, 0x800C9530U + (u32)idx * 4U, anm_vaddr);
    ctx->r[2] = (u32)(s32)idx;
}

/* Fix #2: N64Abi_HuSprAttrSet/Reset ignore N64's HUSPR_ATTR_NOANIM bit (0x0008),
 * causing the 3-frame portrait sprites (0x00590004..0x00590009, 0x0059000B) to loop
 * continuously instead of freezing on their selected portrait bank. */
void m356_hu_spr_attr_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[6] & 0xFFFFU);

    n64_call_sys(ctx, 0x800553A8U);
    st = N64AbiStateGet();
    if (st != NULL && grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        if ((attr & 0x0008U) != 0U) {
            HuSprAttrSet(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_NOANIM);
            HuSprSpeedSet(st->spr_grps[grp].mp4_grp, member, 0.0f);
        }
    }
}

void m356_hu_spr_attr_reset(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);
    u16 attr = (u16)(ctx->r[6] & 0xFFFFU);

    n64_call_sys(ctx, 0x8005532CU);
    st = N64AbiStateGet();
    if (st != NULL && grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used) {
        if ((attr & 0x0008U) != 0U) {
            HuSprAttrReset(st->spr_grps[grp].mp4_grp, member, HUSPR_ATTR_NOANIM);
        }
    }
}

static const N64OvlDesc m356_desc = {
    N64_GAME_MP3,
    56,
    356,
    DATADIR_M356,
    m356_data_nums,
    M356_DATA_COUNT,
    0x801059A0U,
    0x8010C6C0U,
    0x8010C6C0U,
    0x8010CF80U,
    0x8010CF80U,
    0x8010D9F0U,
    0x801059A0U,
    m356_data_img,
    2240U,
    m356_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m356_desc.data_dir, m356_desc.data_nums, m356_desc.data_count);
    if (N64RecompInit(&m356_mem, &m356_cpu, &m356_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m356_desc.game, m356_desc.ovl_id, N64_ABI_KIND_DUEL, m356_desc.entry_addr);
}
