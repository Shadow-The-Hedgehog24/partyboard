/* Auto-generated N64 overlay runtime glue for MP1 ovl 45 (m145: Running of the Bulb) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m145_files.inc"

extern int m145_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m145_data_img[512];

static N64RecompCtx m145_mem;
static N64CpuCtx m145_cpu;

static const N64OvlDesc m145_desc = {
    N64_GAME_MP1,
    45,
    145,
    DATADIR_M145,
    m145_data_nums,
    M145_DATA_COUNT,
    0x800F65E0U,
    0x800FE240U,
    0x800FE240U,
    0x800FE440U,
    0x800FE440U,
    0x800FE4D0U,
    0x800F65E0U,
    m145_data_img,
    512U,
    m145_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m145_desc.data_dir, m145_desc.data_nums, m145_desc.data_count);
    if (N64RecompInit(&m145_mem, &m145_cpu, &m145_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m145_desc.game, m145_desc.ovl_id, N64_ABI_KIND_4P, m145_desc.entry_addr);
}
