/* Auto-generated N64 overlay runtime glue for MP1 ovl 39 (m139: Desert Dash) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m139_files.inc"

extern int m139_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m139_data_img[736];

static N64RecompCtx m139_mem;
static N64CpuCtx m139_cpu;

static const N64OvlDesc m139_desc = {
    N64_GAME_MP1,
    39,
    139,
    DATADIR_M139,
    m139_data_nums,
    M139_DATA_COUNT,
    0x800F65E0U,
    0x800FC000U,
    0x800FC000U,
    0x800FC2E0U,
    0x800FC2E0U,
    0x800FC6F0U,
    0x800F65E0U,
    m139_data_img,
    736U,
    m139_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m139_desc.data_dir, m139_desc.data_nums, m139_desc.data_count);
    if (N64RecompInit(&m139_mem, &m139_cpu, &m139_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m139_desc.game, m139_desc.ovl_id, N64_ABI_KIND_2V2, m139_desc.entry_addr);
}
