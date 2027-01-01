/* Auto-generated N64 overlay runtime glue for MP1 ovl 18 (m118: Ground Pound) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m118_files.inc"

extern int m118_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m118_data_img[576];

static N64RecompCtx m118_mem;
static N64CpuCtx m118_cpu;

static const N64OvlDesc m118_desc = {
    N64_GAME_MP1,
    18,
    118,
    DATADIR_M118,
    m118_data_nums,
    M118_DATA_COUNT,
    0x800F65E0U,
    0x800FA020U,
    0x800FA020U,
    0x800FA260U,
    0x800FA260U,
    0x800FA460U,
    0x800F65E0U,
    m118_data_img,
    576U,
    m118_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m118_desc.data_dir, m118_desc.data_nums, m118_desc.data_count);
    if (N64RecompInit(&m118_mem, &m118_cpu, &m118_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m118_desc.game, m118_desc.ovl_id, N64_ABI_KIND_1P, m118_desc.entry_addr);
}
