/* Auto-generated N64 overlay runtime glue for MP3 ovl 64 (m364: Swing 'n' Swipe) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m364_files.inc"

extern int m364_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m364_data_img[864];

static N64RecompCtx m364_mem;
static N64CpuCtx m364_cpu;

static const N64OvlDesc m364_desc = {
    N64_GAME_MP3,
    64,
    364,
    DATADIR_M364,
    m364_data_nums,
    M364_DATA_COUNT,
    0x801059A0U,
    0x8010BD30U,
    0x8010BD30U,
    0x8010C090U,
    0x8010C090U,
    0x8010C1E0U,
    0x801059A0U,
    m364_data_img,
    864U,
    m364_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m364_desc.data_dir, m364_desc.data_nums, m364_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m364_desc.data_dir, 0));
    if (N64RecompInit(&m364_mem, &m364_cpu, &m364_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m364_desc.game, m364_desc.ovl_id, N64_ABI_KIND_1P, m364_desc.entry_addr);
}
