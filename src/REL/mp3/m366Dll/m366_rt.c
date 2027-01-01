/* Auto-generated N64 overlay runtime glue for MP3 ovl 66 (m366: Game Guy's Roulette) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m366_files.inc"

extern int m366_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m366_data_img[464];

static N64RecompCtx m366_mem;
static N64CpuCtx m366_cpu;

static const N64OvlDesc m366_desc = {
    N64_GAME_MP3,
    66,
    366,
    DATADIR_M366,
    m366_data_nums,
    M366_DATA_COUNT,
    0x801059A0U,
    0x8010A640U,
    0x8010A640U,
    0x8010A810U,
    0x8010A810U,
    0x8010AC50U,
    0x801059A0U,
    m366_data_img,
    464U,
    m366_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m366_desc.data_dir, m366_desc.data_nums, m366_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m366_desc.data_dir, 0));
    if (N64RecompInit(&m366_mem, &m366_cpu, &m366_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m366_desc.game, m366_desc.ovl_id, N64_ABI_KIND_1P, m366_desc.entry_addr);
}
