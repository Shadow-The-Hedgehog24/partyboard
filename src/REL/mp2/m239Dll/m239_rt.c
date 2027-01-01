/* Auto-generated N64 overlay runtime glue for MP2 ovl 39 (m239: Abandon Ship) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m239_files.inc"

extern int m239_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m239_data_img[448];

static N64RecompCtx m239_mem;
static N64CpuCtx m239_cpu;

static const N64OvlDesc m239_desc = {
    N64_GAME_MP2,
    39,
    239,
    DATADIR_M239,
    m239_data_nums,
    M239_DATA_COUNT,
    0x80102800U,
    0x80109380U,
    0x80109380U,
    0x80109540U,
    0x80109540U,
    0x801096F0U,
    0x80102800U,
    m239_data_img,
    448U,
    m239_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m239_desc.data_dir, m239_desc.data_nums, m239_desc.data_count);
    if (N64RecompInit(&m239_mem, &m239_cpu, &m239_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m239_desc.game, m239_desc.ovl_id, N64_ABI_KIND_4P, m239_desc.entry_addr);
}
