/* Auto-generated N64 overlay runtime glue for MP1 ovl 47 (m147: Handcar Havoc) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m147_files.inc"

extern int m147_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m147_data_img[480];

static N64RecompCtx m147_mem;
static N64CpuCtx m147_cpu;

static const N64OvlDesc m147_desc = {
    N64_GAME_MP1,
    47,
    147,
    DATADIR_M147,
    m147_data_nums,
    M147_DATA_COUNT,
    0x800F65E0U,
    0x800FF3A0U,
    0x800FF3A0U,
    0x800FF580U,
    0x800FF580U,
    0x80101CF0U,
    0x800F65E0U,
    m147_data_img,
    480U,
    m147_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m147_desc.data_dir, m147_desc.data_nums, m147_desc.data_count);
    if (N64RecompInit(&m147_mem, &m147_cpu, &m147_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m147_desc.game, m147_desc.ovl_id, N64_ABI_KIND_2V2, m147_desc.entry_addr);
}
