/* Auto-generated N64 overlay runtime glue for MP2 ovl 16 (m216: Crane Game) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m216_files.inc"

extern int m216_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m216_data_img[2576];

static f32 m216_u32_to_f32(u32 bits)
{
    union { u32 u; f32 f; } v;
    v.u = bits;
    return v.f;
}

void m216_raycast_y(N64CpuCtx *ctx)
{
    f32 min_x = n64_get_f32(ctx, 12);
    f32 min_z = n64_get_f32(ctx, 14);
    f32 max_x = m216_u32_to_f32(ctx->r[6]);
    f32 max_z = m216_u32_to_f32(ctx->r[7]);
    f32 cx = (min_x + max_x) * 0.5f;
    f32 cz = (min_z + max_z) * 0.5f;
    u32 cnt = n64_rd16u(ctx, 0x800FA606U);
    u32 i;
    f32 best_y = 0.0f;

    if (cnt > 32U) {
        cnt = 32U;
    }
    for (i = 0U; i < cnt; i++) {
        u32 obj = n64_rd32(ctx, 0x800F9CE0U + i * 4U);
        u32 work;
        f32 r1, r2, rad;
        f32 ox, oy, oz;
        f32 dx, dz, adx, adz, cand;

        if (obj < 0x80000000U || obj >= 0xC0000000U) {
            continue;
        }
        work = n64_rd32(ctx, obj + 0x50U);
        if (work < 0x80000000U || work >= 0xC0000000U) {
            continue;
        }
        if ((s32)n64_rd16s(ctx, work + 0x50U) < 0) {
            continue;
        }
        r1 = m216_u32_to_f32(n64_rd32(ctx, work + 0x34U));
        r2 = m216_u32_to_f32(n64_rd32(ctx, work + 0x38U));
        rad = (r1 > r2) ? r1 : r2;
        if (rad < 30.0f) {
            rad = 50.0f;
        }
        ox = m216_u32_to_f32(n64_rd32(ctx, obj + 0x18U));
        oy = m216_u32_to_f32(n64_rd32(ctx, obj + 0x1CU));
        oz = m216_u32_to_f32(n64_rd32(ctx, obj + 0x20U));
        dx = ox - cx;
        dz = oz - cz;
        adx = (dx < 0.0f) ? -dx : dx;
        adz = (dz < 0.0f) ? -dz : dz;
        if (adx < (rad + 100.0f) && adz < (rad + 100.0f) &&
            (dx * dx + dz * dz) < (120.0f * 120.0f)) {
            cand = oy + 160.0f;
            if (cand < 160.0f) {
                cand = 160.0f;
            }
            if (cand > best_y) {
                best_y = cand;
            }
        }
    }
    n64_set_f32(ctx, 0, best_y);
}

static N64RecompCtx m216_mem;
static N64CpuCtx m216_cpu;

static const N64OvlDesc m216_desc = {
    N64_GAME_MP2,
    16,
    216,
    DATADIR_M216,
    m216_data_nums,
    M216_DATA_COUNT,
    0x80102800U,
    0x8010B760U,
    0x8010B760U,
    0x8010C170U,
    0x8010C170U,
    0x8010D240U,
    0x80102800U,
    m216_data_img,
    2576U,
    m216_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m216_desc.data_dir, m216_desc.data_nums, m216_desc.data_count);
    if (N64RecompInit(&m216_mem, &m216_cpu, &m216_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m216_desc.game, m216_desc.ovl_id, N64_ABI_KIND_1V3, m216_desc.entry_addr);
}
