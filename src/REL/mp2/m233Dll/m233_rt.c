/* Auto-generated N64 overlay runtime glue for MP2 ovl 33 (m233: Face Lift) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m233_files.inc"

extern int m233_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m233_data_img[3360];

static N64RecompCtx m233_mem;
static N64CpuCtx m233_cpu;

static const N64OvlDesc m233_desc = {
    N64_GAME_MP2,
    33,
    233,
    DATADIR_M233,
    m233_data_nums,
    M233_DATA_COUNT,
    0x80102800U,
    0x80108E60U,
    0x80108E60U,
    0x80109B80U,
    0x80109B80U,
    0x80109D50U,
    0x80102800U,
    m233_data_img,
    3360U,
    m233_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m233_desc.data_dir, m233_desc.data_nums, m233_desc.data_count);
    if (N64RecompInit(&m233_mem, &m233_cpu, &m233_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m233_desc.game, m233_desc.ovl_id, N64_ABI_KIND_BATTLE, m233_desc.entry_addr);
}
