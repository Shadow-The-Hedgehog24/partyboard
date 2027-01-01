/* Auto-generated N64 overlay runtime glue for MP3 ovl 7 (m307: Ridiculous Relay) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m307_files.inc"

extern int m307_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m307_data_img[2880];

static N64RecompCtx m307_mem;
static N64CpuCtx m307_cpu;

/* MP3 1v3 expects unique GwPlayer[i].group values: 0 = solo, 1..3 = team of 3 */
static void m307_fix_1v3_groups(N64CpuCtx *ctx)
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

static int m307_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m307_fix_1v3_groups(ctx);
    }
    return m307_dispatch(ctx, addr);
}

static const N64OvlDesc m307_desc = {
    N64_GAME_MP3,
    7,
    307,
    DATADIR_M307,
    m307_data_nums,
    M307_DATA_COUNT,
    0x801059A0U,
    0x80110CB0U,
    0x80110CB0U,
    0x801117F0U,
    0x801117F0U,
    0x80111AA0U,
    0x801059A0U,
    m307_data_img,
    2880U,
    m307_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m307_desc.data_dir, m307_desc.data_nums, m307_desc.data_count);
    if (N64RecompInit(&m307_mem, &m307_cpu, &m307_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m307_desc.game, m307_desc.ovl_id, N64_ABI_KIND_1V3, m307_desc.entry_addr);
}
