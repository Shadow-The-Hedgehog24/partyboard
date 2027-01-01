/* N64 overlay runtime glue for MP2 ovl 17 (m217: Move to the Music) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m217_files.inc"

extern int m217_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m217_data_img[2752];

static N64RecompCtx m217_mem;
static N64CpuCtx m217_cpu;
static u32 m217_score_gpos_start;

static uintptr_t m217_xlate_ptr(N64RecompCtx *mem, u32 w1)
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

static s32 m217_op_has_ptr(u8 op)
{
    return (op == 0xFDU || op == 0xFEU || op == 0xFFU ||
            op == 0x01U || op == 0xDAU || op == 0xDCU) ? 1 : 0;
}

static void m217_emit_span(N64AbiState *st, const N64RawGfxCmd *src, u32 max_cmds,
    s32 depth, u32 *seg_vaddr, s32 *remain)
{
    u32 i;

    for (i = 0U; i < max_cmds && *remain > 0; i++) {
        u32 w0 = ((u32)((const u8 *)&src[i])[0] << 24) | ((u32)((const u8 *)&src[i])[1] << 16) | ((u32)((const u8 *)&src[i])[2] << 8) | (u32)((const u8 *)&src[i])[3];
        u32 w1 = ((u32)((const u8 *)&src[i])[4] << 24) | ((u32)((const u8 *)&src[i])[5] << 16) | ((u32)((const u8 *)&src[i])[6] << 8) | (u32)((const u8 *)&src[i])[7];
        uintptr_t out_w1 = (uintptr_t)w1;
        u8 op = (u8)(w0 >> 24);

        if (op == 0xDFU) {
            if (depth > 0) {
                return;
            }
            continue;
        }
        if (op == 0xDEU) {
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
                m217_emit_span(st, (const N64RawGfxCmd *)(const void *)sub_host,
                    1536U, depth + 1, seg_vaddr, remain);
            }
            if (is_branch) {
                return;
            }
            continue;
        }
        if (op == 0xDBU && ((w0 >> 16) & 0xFFU) == 0x06U) {
            s32 seg = (s32)(((w0 & 0xFFFFU) >> 2) & 15U);
            seg_vaddr[seg] = w1;
            out_w1 = m217_xlate_ptr(st->mem, w1);
        } else if (m217_op_has_ptr(op)) {
            out_w1 = m217_xlate_ptr(st->mem, w1);
        }
        N64GfxPos->words.w0 = (uintptr_t)w0;
        N64GfxPos->words.w1 = out_w1;
        N64GfxPos++;
        (*remain)--;
    }
}

void m217_score_begin(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();

    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U) {
        m217_score_gpos_start = N64_ABI_GBI_VADDR;
        return;
    }
    m217_score_gpos_start = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (m217_score_gpos_start < N64_ABI_GBI_VADDR ||
        m217_score_gpos_start > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        m217_score_gpos_start = N64_ABI_GBI_VADDR;
    }
}

void m217_score_flush_fg(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 end_vaddr;
    u32 start_off;
    u32 count;
    s32 remain;
    u32 seg_vaddr[16];
    const N64RawGfxCmd *src;

    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U ||
        st->gbi_host == NULL) {
        return;
    }
    end_vaddr = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (end_vaddr <= m217_score_gpos_start ||
        end_vaddr > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        return;
    }
    start_off = (m217_score_gpos_start - N64_ABI_GBI_VADDR) >> 3;
    count = (end_vaddr - m217_score_gpos_start) >> 3;
    if (count == 0U) {
        return;
    }

    N64GfxUse();
    N64GfxFgBegin();
    remain = 1536;
    memset(seg_vaddr, 0, sizeof(seg_vaddr));
    src = ((const N64RawGfxCmd *)(const void *)st->gbi_host) + start_off;
    m217_emit_span(st, src, count, 0, seg_vaddr, &remain);
    N64GfxFgEnd();

    n64_wr32(ctx, st->layout->gfx_pos_addr, m217_score_gpos_start);
}

static const N64OvlDesc m217_desc = {
    N64_GAME_MP2,
    17,
    217,
    DATADIR_M217,
    m217_data_nums,
    M217_DATA_COUNT,
    0x80102800U,
    0x8010CBD0U,
    0x8010CBD0U,
    0x8010D690U,
    0x8010D690U,
    0x8010D820U,
    0x80102800U,
    m217_data_img,
    2752U,
    m217_dispatch
};

void ObjectSetup(void)
{
    m217_score_gpos_start = N64_ABI_GBI_VADDR;
    N64DataSetup(m217_desc.data_dir, m217_desc.data_nums, m217_desc.data_count);
    if (N64RecompInit(&m217_mem, &m217_cpu, &m217_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m217_desc.game, m217_desc.ovl_id, N64_ABI_KIND_1V3, m217_desc.entry_addr);
}
