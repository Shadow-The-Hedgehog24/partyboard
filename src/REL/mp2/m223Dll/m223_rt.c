/* Auto-generated N64 overlay runtime glue for MP2 ovl 23 (m223: Archer-ival) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m223_files.inc"

extern int m223_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m223_data_img[1248];

static N64RecompCtx m223_mem;
static N64CpuCtx m223_cpu;

static const N64OvlDesc m223_desc = {
    N64_GAME_MP2,
    23,
    223,
    DATADIR_M223,
    m223_data_nums,
    M223_DATA_COUNT,
    0x80102800U,
    0x80107390U,
    0x80107390U,
    0x80107870U,
    0x80107870U,
    0x801087A0U,
    0x80102800U,
    m223_data_img,
    1248U,
    m223_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m223_desc.data_dir, m223_desc.data_nums, m223_desc.data_count);
    if (N64RecompInit(&m223_mem, &m223_cpu, &m223_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m223_desc.game, m223_desc.ovl_id, N64_ABI_KIND_1V3, m223_desc.entry_addr);
}
