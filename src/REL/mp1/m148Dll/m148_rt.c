/* Auto-generated N64 overlay runtime glue for MP1 ovl 48 (m148: Deep Sea Divers) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m148_files.inc"

extern int m148_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m148_data_img[2704];

static N64RecompCtx m148_mem;
static N64CpuCtx m148_cpu;

static const N64OvlDesc m148_desc = {
    N64_GAME_MP1,
    48,
    148,
    DATADIR_M148,
    m148_data_nums,
    M148_DATA_COUNT,
    0x800F65E0U,
    0x800FF960U,
    0x800FF960U,
    0x801003F0U,
    0x801003F0U,
    0x80101BE0U,
    0x800F65E0U,
    m148_data_img,
    2704U,
    m148_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m148_desc.data_dir, m148_desc.data_nums, m148_desc.data_count);
    if (N64RecompInit(&m148_mem, &m148_cpu, &m148_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m148_desc.game, m148_desc.ovl_id, N64_ABI_KIND_2V2, m148_desc.entry_addr);
}
