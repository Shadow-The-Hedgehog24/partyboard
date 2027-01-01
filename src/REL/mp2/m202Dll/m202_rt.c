/* Auto-generated N64 overlay runtime glue for MP2 ovl 2 (m202: Roll Out the Barrels) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m202_files.inc"

extern int m202_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m202_data_img[3120];

static N64RecompCtx m202_mem;
static N64CpuCtx m202_cpu;

static const N64OvlDesc m202_desc = {
    N64_GAME_MP2,
    2,
    202,
    DATADIR_M202,
    m202_data_nums,
    M202_DATA_COUNT,
    0x80102800U,
    0x801120A0U,
    0x801120A0U,
    0x80112CD0U,
    0x80112CD0U,
    0x80112ED0U,
    0x80102800U,
    m202_data_img,
    3120U,
    m202_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m202_desc.data_dir, m202_desc.data_nums, m202_desc.data_count);
    if (N64RecompInit(&m202_mem, &m202_cpu, &m202_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m202_desc.game, m202_desc.ovl_id, N64_ABI_KIND_1P, m202_desc.entry_addr);
}
