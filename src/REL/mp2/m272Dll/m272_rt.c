/* Auto-generated N64 overlay runtime glue for MP2 ovl 72 (m272: Psychic Safari) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m272_files.inc"

extern int m272_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m272_data_img[1088];

static N64RecompCtx m272_mem;
static N64CpuCtx m272_cpu;

static const N64OvlDesc m272_desc = {
    N64_GAME_MP2,
    72,
    272,
    DATADIR_M272,
    m272_data_nums,
    M272_DATA_COUNT,
    0x80102800U,
    0x801084D0U,
    0x801084D0U,
    0x80108910U,
    0x80108910U,
    0x80108C60U,
    0x80102800U,
    m272_data_img,
    1088U,
    m272_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m272_desc.data_dir, m272_desc.data_nums, m272_desc.data_count);
    if (N64RecompInit(&m272_mem, &m272_cpu, &m272_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m272_desc.game, m272_desc.ovl_id, N64_ABI_KIND_DUEL, m272_desc.entry_addr);
}
