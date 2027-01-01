/* Auto-generated N64 overlay runtime glue for MP1 ovl 12 (m112: Pedal Power) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m112_files.inc"

extern int m112_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m112_data_img[256];

static N64RecompCtx m112_mem;
static N64CpuCtx m112_cpu;

static const N64OvlDesc m112_desc = {
    N64_GAME_MP1,
    12,
    112,
    DATADIR_M112,
    m112_data_nums,
    M112_DATA_COUNT,
    0x800F65E0U,
    0x800F9DE0U,
    0x800F9DE0U,
    0x800F9EE0U,
    0x800F9EE0U,
    0x800FA750U,
    0x800F65E0U,
    m112_data_img,
    256U,
    m112_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m112_desc.data_dir, m112_desc.data_nums, m112_desc.data_count);
    if (N64RecompInit(&m112_mem, &m112_cpu, &m112_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m112_desc.game, m112_desc.ovl_id, N64_ABI_KIND_1P, m112_desc.entry_addr);
}
