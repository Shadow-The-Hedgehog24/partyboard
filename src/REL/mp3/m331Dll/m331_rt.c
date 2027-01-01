/* Auto-generated N64 overlay runtime glue for MP3 ovl 31 (m331: Mario's Puzzle Party) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m331_files.inc"

extern int m331_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m331_data_img[608];

static N64RecompCtx m331_mem;
static N64CpuCtx m331_cpu;

u32 m331_portrait_data_id(s32 player_idx, u32 orig_id)
{
    s16 chr;
    s16 g;

    if (player_idx < 0 || player_idx >= 4) {
        return orig_id;
    }
    chr = GWPlayerCfg[player_idx].character;
    if (chr < 0 || chr >= CHARNO_MAX) {
        return orig_id;
    }
    if (CharGuestIsShadow(chr)) {
        return 0x00400028U;
    }
    if (CharGuestIsLancelot(chr)) {
        return 0x00400027U;
    }
    if (CharGuestIsPangoro(chr)) {
        return 0x00400029U;
    }
    g = CharGuestGet(chr);
    if (g == CHAR_GUEST_DRYBONES && CharSkinGet(chr) > 0) {
        return 0x0040002AU;
    }
    if (g >= 0 && g < 7) {
        return 0x00400020U + (u32)g;
    }
    return orig_id;
}

static const N64OvlDesc m331_desc = {
    N64_GAME_MP3,
    31,
    331,
    DATADIR_M331,
    m331_data_nums,
    M331_DATA_COUNT,
    0x801059A0U,
    0x80110080U,
    0x80110080U,
    0x801102E0U,
    0x801102E0U,
    0x801168E0U,
    0x801059A0U,
    m331_data_img,
    608U,
    m331_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m331_desc.data_dir, m331_desc.data_nums, m331_desc.data_count);
    if (N64RecompInit(&m331_mem, &m331_cpu, &m331_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m331_desc.game, m331_desc.ovl_id, N64_ABI_KIND_4P, m331_desc.entry_addr);
}
