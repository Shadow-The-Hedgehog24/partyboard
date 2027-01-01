/* Auto-generated N64 overlay runtime glue for MP2 ovl 25 (m225: Bobsled Run) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m225_files.inc"

extern int m225_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m225_data_img[2560];

static N64RecompCtx m225_mem;
static N64CpuCtx m225_cpu;

/* Ensure stage polygon objects flagged with 0x0400 also set 0x0200 so
 * mp2_stage_ground_query treats the starting platform and track as solid ground. */
void m225_enable_stage_ground(N64CpuCtx *ctx, u32 obj_vaddr)
{
    u32 work;
    u16 cur;

    if (obj_vaddr == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj_vaddr + 0x50U);
    if (work != 0U) {
        cur = (u16)n64_rd16u(ctx, work + 0x06U);
        n64_wr16(ctx, work + 0x06U, (u16)(cur | 0x0200U));
    }
}

static const N64OvlDesc m225_desc = {
    N64_GAME_MP2,
    25,
    225,
    DATADIR_M225,
    m225_data_nums,
    M225_DATA_COUNT,
    0x80102800U,
    0x8010BFF0U,
    0x8010BFF0U,
    0x8010C9F0U,
    0x8010C9F0U,
    0x8010CC40U,
    0x80102800U,
    m225_data_img,
    2560U,
    m225_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m225_desc.data_dir, m225_desc.data_nums, m225_desc.data_count);
    if (N64RecompInit(&m225_mem, &m225_cpu, &m225_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m225_desc.game, m225_desc.ovl_id, N64_ABI_KIND_2V2, m225_desc.entry_addr);
}
