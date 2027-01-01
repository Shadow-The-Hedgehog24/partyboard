/* Auto-generated N64 overlay runtime glue for MP1 ovl 26 (m126: Mushroom Mix-Up) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m126_files.inc"

extern int m126_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m126_data_img[272];

static N64RecompCtx m126_mem;
static N64CpuCtx m126_cpu;

static const N64OvlDesc m126_desc = {
    N64_GAME_MP1,
    26,
    126,
    DATADIR_M126,
    m126_data_nums,
    M126_DATA_COUNT,
    0x800F65E0U,
    0x800FC700U,
    0x800FC700U,
    0x800FC810U,
    0x800FC810U,
    0x800FCAC0U,
    0x800F65E0U,
    m126_data_img,
    272U,
    m126_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m126_desc.data_dir, m126_desc.data_nums, m126_desc.data_count);
    if (N64RecompInit(&m126_mem, &m126_cpu, &m126_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m126_desc.game, m126_desc.ovl_id, N64_ABI_KIND_4P, m126_desc.entry_addr);
}
