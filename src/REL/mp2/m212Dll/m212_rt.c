/* Auto-generated N64 overlay runtime glue for MP2 ovl 12 (m212: Hot Rope Jump) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m212_files.inc"

extern int m212_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m212_data_img[2096];

static N64RecompCtx m212_mem;
static N64CpuCtx m212_cpu;

static const N64OvlDesc m212_desc = {
    N64_GAME_MP2,
    12,
    212,
    DATADIR_M212,
    m212_data_nums,
    M212_DATA_COUNT,
    0x80102800U,
    0x8010C110U,
    0x8010C110U,
    0x8010C940U,
    0x8010C940U,
    0x80111930U,
    0x80102800U,
    m212_data_img,
    2096U,
    m212_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m212_desc.data_dir, m212_desc.data_nums, m212_desc.data_count);
    if (N64RecompInit(&m212_mem, &m212_cpu, &m212_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m212_desc.game, m212_desc.ovl_id, N64_ABI_KIND_4P, m212_desc.entry_addr);
}
