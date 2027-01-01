/* Auto-generated N64 overlay runtime glue for MP1 ovl 35 (m135: Crane Game) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m135_files.inc"

extern int m135_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m135_data_img[2336];

static N64RecompCtx m135_mem;
static N64CpuCtx m135_cpu;

static const N64OvlDesc m135_desc = {
    N64_GAME_MP1,
    35,
    135,
    DATADIR_M135,
    m135_data_nums,
    M135_DATA_COUNT,
    0x800F65E0U,
    0x800FF500U,
    0x800FF500U,
    0x800FFE20U,
    0x800FFE20U,
    0x80100FE0U,
    0x800F65E0U,
    m135_data_img,
    2336U,
    m135_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m135_desc.data_dir, m135_desc.data_nums, m135_desc.data_count);
    if (N64RecompInit(&m135_mem, &m135_cpu, &m135_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m135_desc.game, m135_desc.ovl_id, N64_ABI_KIND_1V3, m135_desc.entry_addr);
}
