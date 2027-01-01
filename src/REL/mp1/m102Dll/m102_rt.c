/* Auto-generated N64 overlay runtime glue for MP1 ovl 2 (m102: Slot Machine) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m102_files.inc"

extern int m102_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m102_data_img[4432];

static N64RecompCtx m102_mem;
static N64CpuCtx m102_cpu;

static const N64OvlDesc m102_desc = {
    N64_GAME_MP1,
    2,
    102,
    DATADIR_M102,
    m102_data_nums,
    M102_DATA_COUNT,
    0x800F65E0U,
    0x800FE100U,
    0x800FE100U,
    0x800FF250U,
    0x800FF250U,
    0x800FFCF0U,
    0x800F65E0U,
    m102_data_img,
    4432U,
    m102_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m102_desc.data_dir, m102_desc.data_nums, m102_desc.data_count);
    if (N64RecompInit(&m102_mem, &m102_cpu, &m102_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m102_desc.game, m102_desc.ovl_id, N64_ABI_KIND_1P, m102_desc.entry_addr);
}
