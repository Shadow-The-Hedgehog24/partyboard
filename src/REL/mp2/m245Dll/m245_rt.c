/* Auto-generated N64 overlay runtime glue for MP2 ovl 45 (m245: Honeycomb Havoc) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m245_files.inc"

extern int m245_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m245_data_img[848];

static N64RecompCtx m245_mem;
static N64CpuCtx m245_cpu;

static const N64OvlDesc m245_desc = {
    N64_GAME_MP2,
    45,
    245,
    DATADIR_M245,
    m245_data_nums,
    M245_DATA_COUNT,
    0x80102800U,
    0x80107350U,
    0x80107350U,
    0x801076A0U,
    0x801076A0U,
    0x80107780U,
    0x80102800U,
    m245_data_img,
    848U,
    m245_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m245_desc.data_dir, m245_desc.data_nums, m245_desc.data_count);
    if (N64RecompInit(&m245_mem, &m245_cpu, &m245_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m245_desc.game, m245_desc.ovl_id, N64_ABI_KIND_4P, m245_desc.entry_addr);
}
