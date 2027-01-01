/* Auto-generated N64 overlay runtime glue for MP3 ovl 48 (m348: Eye Sore) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m348_files.inc"

extern int m348_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m348_data_img[784];

static N64RecompCtx m348_mem;
static N64CpuCtx m348_cpu;

static u32 m348_frame_cnt;
static u32 m348_last_step_frame;

/* Attach the 8-frame animated Podoboo flame texture (0x000A008C / 0x800A008C)
 * onto each Podoboo model (0x000A008A). mp3_abi.c stubs 0x800323CC so player
 * face blink calls remain no-ops; routing only Podoboo's call here restores
 * its 8-frame fire animation without altering MP4 character textures. */
void m348_podoboo_texanim(N64CpuCtx *ctx)
{
    N64Abi_TexAnimCreateFromPtr(ctx);
}

/* Attenuate and deduplicate synchronized 4-player footstep SFX (0x001F/0x0028)
 * in fn_80106328 so all 4 runners don't stack at full 127 volume at game start. */
void m348_footstep_fx(N64CpuCtx *ctx)
{
    s32 p_idx;
    s32 h;

    p_idx = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    if (m348_last_step_frame != 0U && (m348_frame_cnt - m348_last_step_frame) < 4U) {
        ctx->r[2] = 0U;
        return;
    }
    n64_call_sys(ctx, 0x8004ACE0U);
    h = (s32)ctx->r[2];
    if (h >= 0) {
        s32 vol = (p_idx >= 0 && p_idx < 4 && !GWPlayerCfg[p_idx].iscom) ? 38 : 22;
        N64FXVolSet(h, vol);
        m348_last_step_frame = m348_frame_cnt;
    }
}

static int m348_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m348_frame_cnt = 1U;
        m348_last_step_frame = 0U;
    } else if (addr == 0x80106510U) {
        m348_frame_cnt++;
    }
    return m348_dispatch(ctx, addr);
}

static const N64OvlDesc m348_desc = {
    N64_GAME_MP3,
    48,
    348,
    DATADIR_M348,
    m348_data_nums,
    M348_DATA_COUNT,
    0x801059A0U,
    0x8010AC10U,
    0x8010AC10U,
    0x8010AF20U,
    0x8010AF20U,
    0x8010CC40U,
    0x801059A0U,
    m348_data_img,
    784U,
    m348_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m348_desc.data_dir, m348_desc.data_nums, m348_desc.data_count);
    if (N64RecompInit(&m348_mem, &m348_cpu, &m348_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m348_desc.game, m348_desc.ovl_id, N64_ABI_KIND_BATTLE, m348_desc.entry_addr);
}
