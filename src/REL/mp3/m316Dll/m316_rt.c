/* Auto-generated N64 overlay runtime glue for MP3 ovl 16 (m316: Cosmic Coaster) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m316_files.inc"

extern int m316_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m316_data_img[1248];

static N64RecompCtx m316_mem;
static N64CpuCtx m316_cpu;

static const N64OvlDesc m316_desc = {
    N64_GAME_MP3,
    16,
    316,
    DATADIR_M316,
    m316_data_nums,
    M316_DATA_COUNT,
    0x801059A0U,
    0x8010BB30U,
    0x8010BB30U,
    0x8010C010U,
    0x8010C010U,
    0x8010C3D0U,
    0x801059A0U,
    m316_data_img,
    1248U,
    m316_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m316_desc.data_dir, m316_desc.data_nums, m316_desc.data_count);
    if (N64RecompInit(&m316_mem, &m316_cpu, &m316_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m316_desc.game, m316_desc.ovl_id, N64_ABI_KIND_2V2, m316_desc.entry_addr);
}
