/* Auto-generated N64 overlay runtime glue for MP2 ovl 20 (m220: Shock Drop or Roll) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m220_files.inc"

extern int m220_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m220_data_img[896];

static N64RecompCtx m220_mem;
static N64CpuCtx m220_cpu;

static const N64OvlDesc m220_desc = {
    N64_GAME_MP2,
    20,
    220,
    DATADIR_M220,
    m220_data_nums,
    M220_DATA_COUNT,
    0x80102800U,
    0x80106ED0U,
    0x80106ED0U,
    0x80107250U,
    0x80107250U,
    0x801072D0U,
    0x80102800U,
    m220_data_img,
    896U,
    m220_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m220_desc.data_dir, m220_desc.data_nums, m220_desc.data_count);
    if (N64RecompInit(&m220_mem, &m220_cpu, &m220_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m220_desc.game, m220_desc.ovl_id, N64_ABI_KIND_1V3, m220_desc.entry_addr);
}
