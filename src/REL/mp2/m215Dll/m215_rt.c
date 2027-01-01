/* Auto-generated N64 overlay runtime glue for MP2 ovl 15 (m215: Rainbow Run) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m215_files.inc"

extern int m215_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m215_data_img[672];

static N64RecompCtx m215_mem;
static N64CpuCtx m215_cpu;

static const N64OvlDesc m215_desc = {
    N64_GAME_MP2,
    15,
    215,
    DATADIR_M215,
    m215_data_nums,
    M215_DATA_COUNT,
    0x80102800U,
    0x8010A6F0U,
    0x8010A6F0U,
    0x8010A990U,
    0x8010A990U,
    0x8010ACD0U,
    0x80102800U,
    m215_data_img,
    672U,
    m215_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m215_desc.data_dir, m215_desc.data_nums, m215_desc.data_count);
    if (N64RecompInit(&m215_mem, &m215_cpu, &m215_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m215_desc.game, m215_desc.ovl_id, N64_ABI_KIND_1V3, m215_desc.entry_addr);
}
