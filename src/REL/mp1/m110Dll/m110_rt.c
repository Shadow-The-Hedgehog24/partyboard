/* Auto-generated N64 overlay runtime glue for MP1 ovl 10 (m110: Ghost Guess) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m110_files.inc"

extern int m110_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m110_data_img[1392];

static N64RecompCtx m110_mem;
static N64CpuCtx m110_cpu;

static const N64OvlDesc m110_desc = {
    N64_GAME_MP1,
    10,
    110,
    DATADIR_M110,
    m110_data_nums,
    M110_DATA_COUNT,
    0x800F65E0U,
    0x800FB670U,
    0x800FB670U,
    0x800FBBE0U,
    0x800FBBE0U,
    0x800FC330U,
    0x800F65E0U,
    m110_data_img,
    1392U,
    m110_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m110_desc.data_dir, m110_desc.data_nums, m110_desc.data_count);
    if (N64RecompInit(&m110_mem, &m110_cpu, &m110_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m110_desc.game, m110_desc.ovl_id, N64_ABI_KIND_1P, m110_desc.entry_addr);
}
