/* Auto-generated N64 overlay runtime glue for MP2 ovl 24 (m224: TOAD Bandstand) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "datadir_enum.h"
#include "m224_files.inc"

extern int m224_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m224_data_img[3280];

static N64RecompCtx m224_mem;
static N64CpuCtx m224_cpu;
static u32 m224_hud_gpos_start;

/* MP2 asymmetric 2v2 (Toad Bandstand): players spawn in slots 0,1 (left) and 2,3 (right). */
void m224_fix_2v2_groups(N64CpuCtx *ctx)
{
    s32 i;
    u8 t0 = 0U;
    u8 t1 = 2U;

    for (i = 0; i < 4; i++) {
        u8 grp = (GWPlayerCfg[i].group != 0) ? t1++ : t0++;
        n64_wr8(ctx, 0x800FD2C0U + (u32)i * 0x34U, grp);
    }
}

static uintptr_t m224_xlate_ptr(N64RecompCtx *mem, u32 w1)
{
    u8 *p;

    if (w1 >= 0x80000000U && w1 < 0xC0000000U) {
        p = N64RecompTryPtr(mem, w1);
        if (p != NULL) {
            return (uintptr_t)p;
        }
    }
    return w1;
}

static s32 m224_op_has_ptr(u8 op)
{
    return (op == 0xFDU || op == 0xFEU || op == 0xFFU ||
            op == 0x01U || op == 0xDAU || op == 0xDCU) ? 1 : 0;
}

/* Flush fn_80109388's raw GBI note/instrument HUD on the foreground layer so it draws
 * on top of the 3D bandstand stage instead of behind it on layer 0. */
void m224_hud_begin(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();

    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U) {
        m224_hud_gpos_start = N64_ABI_GBI_VADDR;
        return;
    }
    m224_hud_gpos_start = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (m224_hud_gpos_start < N64_ABI_GBI_VADDR ||
        m224_hud_gpos_start > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        m224_hud_gpos_start = N64_ABI_GBI_VADDR;
    }
}

void m224_hud_flush_fg(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 end_vaddr;
    u32 start_off;
    u32 count;
    u32 i;
    const N64RawGfxCmd *src;

    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U ||
        st->gbi_host == NULL) {
        return;
    }
    end_vaddr = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (end_vaddr <= m224_hud_gpos_start ||
        end_vaddr > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        return;
    }
    start_off = (m224_hud_gpos_start - N64_ABI_GBI_VADDR) >> 3;
    count = (end_vaddr - m224_hud_gpos_start) >> 3;
    if (count == 0U) {
        return;
    }
    if (count > 1536U) {
        count = 1536U;
    }

    N64GfxUse();
    N64GfxFgBegin();
    src = ((const N64RawGfxCmd *)(const void *)st->gbi_host) + start_off;
    for (i = 0U; i < count; i++) {
        u32 w0 = ((u32)((const u8 *)&src[i])[0] << 24) | ((u32)((const u8 *)&src[i])[1] << 16) | ((u32)((const u8 *)&src[i])[2] << 8) | (u32)((const u8 *)&src[i])[3];
        u32 w1 = ((u32)((const u8 *)&src[i])[4] << 24) | ((u32)((const u8 *)&src[i])[5] << 16) | ((u32)((const u8 *)&src[i])[6] << 8) | (u32)((const u8 *)&src[i])[7];
        uintptr_t out_w1 = (uintptr_t)w1;
        u8 op = (u8)(w0 >> 24);

        if (op == 0xDFU) {
            continue;
        }
        if (m224_op_has_ptr(op)) {
            out_w1 = m224_xlate_ptr(st->mem, w1);
        }
        N64GfxPos->words.w0 = (uintptr_t)w0;
        N64GfxPos->words.w1 = out_w1;
        N64GfxPos++;
    }
    N64GfxFgEnd();

    n64_wr32(ctx, st->layout->gfx_pos_addr, m224_hud_gpos_start);
}

static const N64OvlDesc m224_desc = {
    N64_GAME_MP2,
    24,
    224,
    DATADIR_M224,
    m224_data_nums,
    M224_DATA_COUNT,
    0x80102800U,
    0x8010CA40U,
    0x8010CA40U,
    0x8010D710U,
    0x8010D710U,
    0x8010DAE0U,
    0x80102800U,
    m224_data_img,
    3280U,
    m224_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m224_desc.data_dir, m224_desc.data_nums, m224_desc.data_count);
    if (N64RecompInit(&m224_mem, &m224_cpu, &m224_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m224_desc.game, m224_desc.ovl_id, N64_ABI_KIND_2V2, m224_desc.entry_addr);
}
