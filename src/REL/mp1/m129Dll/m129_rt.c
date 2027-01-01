/* Auto-generated N64 overlay runtime glue for MP1 ovl 29 (m129: Bobsled Run) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m129_files.inc"

extern int m129_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m129_data_img[1584];

static N64RecompCtx m129_mem;
static N64CpuCtx m129_cpu;

static const N64OvlDesc m129_desc = {
    N64_GAME_MP1,
    29,
    129,
    DATADIR_M129,
    m129_data_nums,
    M129_DATA_COUNT,
    0x800F65E0U,
    0x800FF2A0U,
    0x800FF2A0U,
    0x800FF8D0U,
    0x800FF8D0U,
    0x800FFB00U,
    0x800F65E0U,
    m129_data_img,
    1584U,
    m129_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m129_desc.data_dir, m129_desc.data_nums, m129_desc.data_count);
    if (N64RecompInit(&m129_mem, &m129_cpu, &m129_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m129_desc.game, m129_desc.ovl_id, N64_ABI_KIND_2V2, m129_desc.entry_addr);
}
