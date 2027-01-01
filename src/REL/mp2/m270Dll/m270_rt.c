/* Auto-generated N64 overlay runtime glue for MP2 ovl 70 (m270: Time Bomb) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m270_files.inc"

extern int m270_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m270_data_img[1024];

static N64RecompCtx m270_mem;
static N64CpuCtx m270_cpu;

static const N64OvlDesc m270_desc = {
    N64_GAME_MP2,
    70,
    270,
    DATADIR_M270,
    m270_data_nums,
    M270_DATA_COUNT,
    0x80102800U,
    0x80107DD0U,
    0x80107DD0U,
    0x801081D0U,
    0x801081D0U,
    0x801082A0U,
    0x80102800U,
    m270_data_img,
    1024U,
    m270_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m270_desc.data_dir, m270_desc.data_nums, m270_desc.data_count);
    if (N64RecompInit(&m270_mem, &m270_cpu, &m270_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m270_desc.game, m270_desc.ovl_id, N64_ABI_KIND_DUEL, m270_desc.entry_addr);
}
