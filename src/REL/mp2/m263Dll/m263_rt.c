/* Auto-generated N64 overlay runtime glue for MP2 ovl 63 (m263: Quick Draw Corks) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m263_files.inc"

extern int m263_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m263_data_img[1248];

static N64RecompCtx m263_mem;
static N64CpuCtx m263_cpu;

static const N64OvlDesc m263_desc = {
    N64_GAME_MP2,
    63,
    263,
    DATADIR_M263,
    m263_data_nums,
    M263_DATA_COUNT,
    0x80102800U,
    0x80108730U,
    0x80108730U,
    0x80108C10U,
    0x80108C10U,
    0x80108D00U,
    0x80102800U,
    m263_data_img,
    1248U,
    m263_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m263_desc.data_dir, m263_desc.data_nums, m263_desc.data_count);
    if (N64RecompInit(&m263_mem, &m263_cpu, &m263_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m263_desc.game, m263_desc.ovl_id, N64_ABI_KIND_DUEL, m263_desc.entry_addr);
}
