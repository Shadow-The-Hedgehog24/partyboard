/* Auto-generated N64 overlay runtime glue for MP3 ovl 17 (m317: Puddle Paddle) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m317_files.inc"

extern int m317_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m317_data_img[1072];

static N64RecompCtx m317_mem;
static N64CpuCtx m317_cpu;

u32 m317_portrait_sub_id(s32 player_idx, u32 orig_sub)
{
    s16 chr;
    s16 g;

    if (player_idx < 0 || player_idx >= 4) {
        return orig_sub;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return orig_sub;
    }
    if (CharGuestIsShadow(chr)) {
        return 0x48U;
    }
    if (CharGuestIsLancelot(chr)) {
        return 0x47U;
    }
    if (CharGuestIsPangoro(chr)) {
        return 0x49U;
    }
    g = CharGuestGet(chr);
    if (g == CHAR_GUEST_DRYBONES && CharSkinGet(chr) > 0) {
        return 0x4AU;
    }
    if (g >= 0 && g < 7) {
        return 0x40U + (u32)g;
    }
    return orig_sub;
}

static const N64OvlDesc m317_desc = {
    N64_GAME_MP3,
    17,
    317,
    DATADIR_M317,
    m317_data_nums,
    M317_DATA_COUNT,
    0x801059A0U,
    0x80111220U,
    0x80111220U,
    0x80111650U,
    0x80111650U,
    0x80111680U,
    0x801059A0U,
    m317_data_img,
    1072U,
    m317_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m317_desc.data_dir, m317_desc.data_nums, m317_desc.data_count);
    if (N64RecompInit(&m317_mem, &m317_cpu, &m317_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m317_desc.game, m317_desc.ovl_id, N64_ABI_KIND_2V2, m317_desc.entry_addr);
}
