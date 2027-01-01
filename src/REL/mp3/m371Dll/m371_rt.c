/* Auto-generated N64 overlay runtime glue for MP3 ovl 31 (m371: Mario's Puzzle Party Pro) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "datadir_enum.h"
#include "m371_files.inc"

extern int m371_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m371_data_img[608];

static N64RecompCtx m371_mem;
static N64CpuCtx m371_cpu;

static const N64OvlDesc m371_desc = {
    N64_GAME_MP3,
    31,
    371,
    DATADIR_M371,
    m371_data_nums,
    M371_DATA_COUNT,
    0x801059A0U,
    0x80110080U,
    0x80110080U,
    0x801102E0U,
    0x801102E0U,
    0x801168E0U,
    0x801059A0U,
    m371_data_img,
    608U,
    m371_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m371_desc.data_dir, m371_desc.data_nums, m371_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m371_desc.data_dir, 0));
    if (N64RecompInit(&m371_mem, &m371_cpu, &m371_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m371_desc.game, m371_desc.ovl_id, N64_ABI_KIND_1P, m371_desc.entry_addr);
}
