/* N64 overlay runtime glue for MP2 ovl 26 (m226: Handcar Havoc) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m226_files.inc"

extern int m226_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m226_data_img[496];

static N64RecompCtx m226_mem;
static N64CpuCtx m226_cpu;

static u32 m226_rd_be32(const u8 *p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static u16 m226_rd_be16(const u8 *p)
{
    return (u16)(((u32)p[0] << 8) | (u32)p[1]);
}

static s16 m226_round_s16(f32 v)
{
    s32 iv = (v >= 0.0f) ? (s32)(v + 0.5f) : (s32)(v - 0.5f);
    if (iv > 32767) {
        iv = 32767;
    } else if (iv < -32768) {
        iv = -32768;
    }
    return (s16)iv;
}

static void m226_load_one_spline(N64CpuCtx *ctx, s32 n64_id, u32 ptr_vaddr, u32 cnt_vaddr)
{
    s32 data_num;
    u8 *raw;
    u32 total;
    u32 pos;
    u32 found;
    u16 cnt;
    u16 typ;
    union { u32 u; f32 f; } sc;
    u32 vaddr;
    u32 k;

    data_num = N64ModelDataNumQuiet(n64_id);
    if (data_num < 0) {
        return;
    }
    raw = (u8 *)HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw == NULL) {
        raw = (u8 *)HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_HEAP);
    }
    if (raw == NULL) {
        return;
    }
    if (raw[0] != 'F' || raw[1] != 'O' || raw[2] != 'R' || raw[3] != 'M') {
        HuDataClose(raw);
        return;
    }
    total = m226_rd_be32(raw + 4) + 8U;
    if (total < 32U || total > 0x20000U) {
        HuDataClose(raw);
        return;
    }
    found = 0U;
    cnt = 0U;
    sc.u = 0x3F800000U;
    for (pos = 12U; pos + 16U <= total; pos++) {
        if (raw[pos] == 'V' && raw[pos + 1U] == 'T' &&
            raw[pos + 2U] == 'X' && raw[pos + 3U] == '1') {
            cnt = m226_rd_be16(raw + pos + 8U);
            typ = m226_rd_be16(raw + pos + 10U);
            sc.u = m226_rd_be32(raw + pos + 12U);
            if (typ == 1U && cnt > 0U && cnt < 4096U &&
                pos + 16U + (u32)cnt * 9U <= total) {
                found = pos + 16U;
                break;
            }
        }
    }
    if (found != 0U) {
        vaddr = N64HeapAlloc(ctx->mem, (u32)cnt * 6U, 0x7918U);
        if (vaddr != 0U) {
            for (k = 0U; k < (u32)cnt; k++) {
                const u8 *vp = raw + found + k * 9U;
                s16 rx = (s16)m226_rd_be16(vp + 0U);
                s16 ry = (s16)m226_rd_be16(vp + 2U);
                s16 rz = (s16)m226_rd_be16(vp + 4U);
                s16 sx = m226_round_s16((f32)rx * sc.f);
                s16 sy = m226_round_s16((f32)ry * sc.f);
                s16 sz = m226_round_s16((f32)rz * sc.f);
                n64_wr16(ctx, vaddr + k * 6U + 0U, (u16)sx);
                n64_wr16(ctx, vaddr + k * 6U + 2U, (u16)sy);
                n64_wr16(ctx, vaddr + k * 6U + 4U, (u16)sz);
            }
            n64_wr32(ctx, ptr_vaddr, vaddr);
            n64_wr16(ctx, cnt_vaddr, cnt);
        }
    }
    HuDataClose(raw);
}

void m226_load_track_splines(N64CpuCtx *ctx)
{
    if (n64_rd32(ctx, 0x8010B388U) == 0U || n64_rd16u(ctx, 0x8010B394U) == 0U) {
        m226_load_one_spline(ctx, 0x002A0004, 0x8010B388U, 0x8010B394U);
    }
    if (n64_rd32(ctx, 0x8010B38CU) == 0U || n64_rd16u(ctx, 0x8010B396U) == 0U) {
        m226_load_one_spline(ctx, 0x002A0005, 0x8010B38CU, 0x8010B396U);
    }
}

/* Use strictly non-negative GX viewports matching the 288x480 split panes with
 * aspect = 288/480 = 0.6f (same focal length as N64 640x480 scissored panes). */
void m226_fix_split_viewports(void)
{
    Hu3DCameraPerspectiveSet(1, 45.0f, 80.0f, 20000.0f, 0.6f);
    Hu3DCameraPerspectiveSet(2, 45.0f, 80.0f, 20000.0f, 0.6f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 288.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraViewportSet(2, 352.0f, 0.0f, 288.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 288, 480);
    Hu3DCameraScissorSet(2, 352, 0, 288, 480);
}

static const N64OvlDesc m226_desc = {
    N64_GAME_MP2,
    26,
    226,
    DATADIR_M226,
    m226_data_nums,
    M226_DATA_COUNT,
    0x80102800U,
    0x8010B120U,
    0x8010B120U,
    0x8010B310U,
    0x8010B310U,
    0x8010D880U,
    0x80102800U,
    m226_data_img,
    496U,
    m226_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m226_desc.data_dir, m226_desc.data_nums, m226_desc.data_count);
    if (N64RecompInit(&m226_mem, &m226_cpu, &m226_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m226_desc.game, m226_desc.ovl_id, N64_ABI_KIND_2V2, m226_desc.entry_addr);
}
