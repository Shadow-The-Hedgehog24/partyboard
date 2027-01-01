/* Auto-generated N64 overlay runtime glue for MP2 ovl 35 (m235: Crazy Cutters) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m235_files.inc"

extern int m235_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m235_data_img[1264];

static N64RecompCtx m235_mem;
static N64CpuCtx m235_cpu;

static const N64OvlDesc m235_desc = {
    N64_GAME_MP2,
    35,
    235,
    DATADIR_M235,
    m235_data_nums,
    M235_DATA_COUNT,
    0x80102800U,
    0x80109070U,
    0x80109070U,
    0x80109560U,
    0x80109560U,
    0x80109AA0U,
    0x80102800U,
    m235_data_img,
    1264U,
    m235_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m235_desc.data_dir, m235_desc.data_nums, m235_desc.data_count);
    if (N64RecompInit(&m235_mem, &m235_cpu, &m235_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m235_desc.game, m235_desc.ovl_id, N64_ABI_KIND_BATTLE, m235_desc.entry_addr);
}
