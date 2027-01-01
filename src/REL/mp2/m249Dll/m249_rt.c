/* Auto-generated N64 overlay runtime glue for MP2 ovl 49 (m249: Shy Guy Says) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m249_files.inc"

extern int m249_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m249_data_img[1968];

static N64RecompCtx m249_mem;
static N64CpuCtx m249_cpu;

static const N64OvlDesc m249_desc = {
    N64_GAME_MP2,
    49,
    249,
    DATADIR_M249,
    m249_data_nums,
    M249_DATA_COUNT,
    0x80102800U,
    0x80109DB0U,
    0x80109DB0U,
    0x8010A560U,
    0x8010A560U,
    0x8010AB80U,
    0x80102800U,
    m249_data_img,
    1968U,
    m249_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m249_desc.data_dir, m249_desc.data_nums, m249_desc.data_count);
    if (N64RecompInit(&m249_mem, &m249_cpu, &m249_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m249_desc.game, m249_desc.ovl_id, N64_ABI_KIND_4P, m249_desc.entry_addr);
}
