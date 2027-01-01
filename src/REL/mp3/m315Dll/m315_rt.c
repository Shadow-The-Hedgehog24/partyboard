/* Auto-generated N64 overlay runtime glue for MP3 ovl 15 (m315: Picking Panic) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m315_files.inc"

extern int m315_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m315_data_img[1648];

static N64RecompCtx m315_mem;
static N64CpuCtx m315_cpu;

/* MP3 2v2 expects unique GwPlayer[i].group values: 0,1 = Team A, 2,3 = Team B */
static void m315_fix_2v2_groups(N64CpuCtx *ctx)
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

static int m315_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m315_fix_2v2_groups(ctx);
    }
    return m315_dispatch(ctx, addr);
}

static const N64OvlDesc m315_desc = {
    N64_GAME_MP3,
    15,
    315,
    DATADIR_M315,
    m315_data_nums,
    M315_DATA_COUNT,
    0x801059A0U,
    0x8010E5B0U,
    0x8010E5B0U,
    0x8010EC20U,
    0x8010EC20U,
    0x8010F010U,
    0x801059A0U,
    m315_data_img,
    1648U,
    m315_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m315_desc.data_dir, m315_desc.data_nums, m315_desc.data_count);
    if (N64RecompInit(&m315_mem, &m315_cpu, &m315_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m315_desc.game, m315_desc.ovl_id, N64_ABI_KIND_2V2, m315_desc.entry_addr);
}
