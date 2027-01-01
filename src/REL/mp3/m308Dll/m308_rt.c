/* Auto-generated N64 overlay runtime glue for MP3 ovl 8 (m308: Thwomp Pull) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m308_files.inc"

extern int m308_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m308_data_img[1808];

static N64RecompCtx m308_mem;
static N64CpuCtx m308_cpu;

/* MP3 1v3 expects unique GwPlayer[i].group values: 0 = solo, 1..3 = team of 3 */
static void m308_fix_1v3_groups(N64CpuCtx *ctx)
{
    u8 g[4];
    s32 i;
    s32 c0;
    u8 solo_val;
    u8 next_team;

    c0 = 0;
    for (i = 0; i < 4; i++) {
        g[i] = (u8)n64_rd8u(ctx, 0x800D1108U + (u32)i * 0x38U);
        if (g[i] >= 2U) {
            return;
        }
        if (g[i] == 0U) {
            c0++;
        }
    }
    solo_val = (c0 == 3) ? 1U : 0U;
    next_team = 1U;
    for (i = 0; i < 4; i++) {
        u8 new_g = (g[i] == solo_val) ? 0U : next_team++;
        n64_wr8(ctx, 0x800D1108U + (u32)i * 0x38U, new_g);
    }
}

static int m308_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m308_fix_1v3_groups(ctx);
    }
    return m308_dispatch(ctx, addr);
}

static const N64OvlDesc m308_desc = {
    N64_GAME_MP3,
    8,
    308,
    DATADIR_M308,
    m308_data_nums,
    M308_DATA_COUNT,
    0x801059A0U,
    0x8010ED60U,
    0x8010ED60U,
    0x8010F470U,
    0x8010F470U,
    0x8010F5C0U,
    0x801059A0U,
    m308_data_img,
    1808U,
    m308_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m308_desc.data_dir, m308_desc.data_nums, m308_desc.data_count);
    if (N64RecompInit(&m308_mem, &m308_cpu, &m308_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m308_desc.game, m308_desc.ovl_id, N64_ABI_KIND_1V3, m308_desc.entry_addr);
}
