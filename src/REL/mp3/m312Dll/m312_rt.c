/* Auto-generated N64 overlay runtime glue for MP3 ovl 12 (m312: Baby Bowser Broadside) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m312_files.inc"

extern int m312_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m312_data_img[672];

static N64RecompCtx m312_mem;
static N64CpuCtx m312_cpu;
static u8 m312_win_voice_played[4];

u32 m312_portrait_sub_id(s32 player_idx, u32 orig_sub)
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

s32 m312_victory_voice_once(s32 player_idx)
{
    if (player_idx < 0 || player_idx >= 4) {
        return 1;
    }
    if (m312_win_voice_played[player_idx] != 0U) {
        return 0;
    }
    m312_win_voice_played[player_idx] = 1U;
    return 1;
}

static int m312_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        s32 i;
        for (i = 0; i < 4; i++) {
            m312_win_voice_played[i] = 0U;
        }
    }
    return m312_dispatch(ctx, addr);
}

static const N64OvlDesc m312_desc = {
    N64_GAME_MP3,
    12,
    312,
    DATADIR_M312,
    m312_data_nums,
    M312_DATA_COUNT,
    0x801059A0U,
    0x8010FD60U,
    0x8010FD60U,
    0x80110000U,
    0x80110000U,
    0x80110030U,
    0x801059A0U,
    m312_data_img,
    672U,
    m312_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m312_desc.data_dir, m312_desc.data_nums, m312_desc.data_count);
    if (N64RecompInit(&m312_mem, &m312_cpu, &m312_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m312_desc.game, m312_desc.ovl_id, N64_ABI_KIND_2V2, m312_desc.entry_addr);
}
