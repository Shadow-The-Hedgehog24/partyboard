/* Auto-generated N64 overlay runtime glue for MP1 ovl 31 (m131: TightRope Treachery) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m131_files.inc"

extern int m131_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m131_data_img[1008];

static N64RecompCtx m131_mem;
static N64CpuCtx m131_cpu;

static const N64OvlDesc m131_desc = {
    N64_GAME_MP1,
    31,
    131,
    DATADIR_M131,
    m131_data_nums,
    M131_DATA_COUNT,
    0x800F65E0U,
    0x800FE2B0U,
    0x800FE2B0U,
    0x800FE6A0U,
    0x800FE6A0U,
    0x800FE8D0U,
    0x800F65E0U,
    m131_data_img,
    1008U,
    m131_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m131_desc.data_dir, m131_desc.data_nums, m131_desc.data_count);
    if (N64RecompInit(&m131_mem, &m131_cpu, &m131_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m131_desc.game, m131_desc.ovl_id, N64_ABI_KIND_1V3, m131_desc.entry_addr);
}
