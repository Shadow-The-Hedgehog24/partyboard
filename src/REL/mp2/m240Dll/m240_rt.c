/* Auto-generated N64 overlay runtime glue for MP2 ovl 40 (m240: Platform Peril) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m240_files.inc"

extern int m240_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m240_data_img[880];

static N64RecompCtx m240_mem;
static N64CpuCtx m240_cpu;

static const N64OvlDesc m240_desc = {
    N64_GAME_MP2,
    40,
    240,
    DATADIR_M240,
    m240_data_nums,
    M240_DATA_COUNT,
    0x80102800U,
    0x80109040U,
    0x80109040U,
    0x801093B0U,
    0x801093B0U,
    0x80109590U,
    0x80102800U,
    m240_data_img,
    880U,
    m240_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m240_desc.data_dir, m240_desc.data_nums, m240_desc.data_count);
    if (N64RecompInit(&m240_mem, &m240_cpu, &m240_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m240_desc.game, m240_desc.ovl_id, N64_ABI_KIND_4P, m240_desc.entry_addr);
}
