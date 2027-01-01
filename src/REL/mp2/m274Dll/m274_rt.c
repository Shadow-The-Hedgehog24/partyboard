/* Auto-generated N64 overlay runtime glue for MP2 ovl 74 (m274: Rock, Paper, MARIO) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m274_files.inc"

extern int m274_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m274_data_img[1088];

static N64RecompCtx m274_mem;
static N64CpuCtx m274_cpu;

static const N64OvlDesc m274_desc = {
    N64_GAME_MP2,
    74,
    274,
    DATADIR_M274,
    m274_data_nums,
    M274_DATA_COUNT,
    0x80102800U,
    0x80108840U,
    0x80108840U,
    0x80108C80U,
    0x80108C80U,
    0x80108FE0U,
    0x80102800U,
    m274_data_img,
    1088U,
    m274_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m274_desc.data_dir, m274_desc.data_nums, m274_desc.data_count);
    if (N64RecompInit(&m274_mem, &m274_cpu, &m274_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m274_desc.game, m274_desc.ovl_id, N64_ABI_KIND_DUEL, m274_desc.entry_addr);
}
