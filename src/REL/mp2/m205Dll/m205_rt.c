/* Auto-generated N64 overlay runtime glue for MP2 ovl 5 (m205: Give Me a Brake!) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m205_files.inc"

extern int m205_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m205_data_img[2096];

static N64RecompCtx m205_mem;
static N64CpuCtx m205_cpu;

static const N64OvlDesc m205_desc = {
    N64_GAME_MP2,
    5,
    205,
    DATADIR_M205,
    m205_data_nums,
    M205_DATA_COUNT,
    0x80102800U,
    0x801087B0U,
    0x801087B0U,
    0x80108FE0U,
    0x80108FE0U,
    0x801090C0U,
    0x80102800U,
    m205_data_img,
    2096U,
    m205_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m205_desc.data_dir, m205_desc.data_nums, m205_desc.data_count);
    if (N64RecompInit(&m205_mem, &m205_cpu, &m205_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m205_desc.game, m205_desc.ovl_id, N64_ABI_KIND_1P, m205_desc.entry_addr);
}
