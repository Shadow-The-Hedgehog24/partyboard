/* N64 overlay runtime glue for MP3 ovl 33 (m333: M.P.I.Q.) */
#include "n64mg/n64_abi.h"
#include "game/object.h"
#include "game/pad.h"
#include "datadir_enum.h"
#include "m333_files.inc"

extern int m333_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m333_data_img[816];
extern HUPROCESS *N64ObjManGet(void);

static N64RecompCtx m333_mem;
static N64CpuCtx m333_cpu;

static u16 m333_prev_btn[4];
static u16 m333_btn_down_latch[4];
static u32 m333_pad_poll_tick;
static s32 m333_pad_poll_active;
static u32 m333_choice_mes_ptr;

/* Answer choice window template matching MP3 msg 0x533C, with MP4 GameCube Z
 * button icon (0x0E 0x0C, WIN_ICON_ANM bank 11) in place of 0x0E 0x08
 * (WIN_ICON_ANM bank 7, animated GC R button). */
static const u8 m333_choice_mes_str[27] = {
    0x0EU, 0x03U, 0x10U, 0x10U, 0x1FU, 0x01U, 0x1FU, 0x04U, 0x0AU,
    0x0EU, 0x04U, 0x10U, 0x10U, 0x1FU, 0x02U, 0x1FU, 0x04U, 0x0AU,
    0x0EU, 0x0CU, 0x10U, 0x10U, 0x1FU, 0x03U, 0x1FU, 0x04U, 0x00U
};

static const N64OvlDesc m333_desc = {
    N64_GAME_MP3,
    33,
    333,
    DATADIR_M333_N64,
    m333_data_nums,
    M333_DATA_COUNT,
    0x801059A0U,
    0x8010C680U,
    0x8010C680U,
    0x8010C9B0U,
    0x8010C9B0U,
    0x8010D030U,
    0x801059A0U,
    m333_data_img,
    816U,
    m333_dispatch
};

static void m333_sample_pad(s32 pad_idx)
{
    u16 cur;
    u16 down;
    u16 rising;

    cur = 0U;
    down = 0U;
    if ((HuPadBtn[pad_idx] & PAD_BUTTON_A) != 0U) {
        cur = (u16)(cur | N64_A_BUTTON);
    }
    if ((HuPadBtn[pad_idx] & PAD_BUTTON_B) != 0U) {
        cur = (u16)(cur | N64_B_BUTTON);
    }
    if ((HuPadBtn[pad_idx] & PAD_TRIGGER_Z) != 0U) {
        cur = (u16)(cur | N64_Z_TRIG);
    }
    if ((HuPadBtnDown[pad_idx] & PAD_BUTTON_A) != 0U) {
        down = (u16)(down | N64_A_BUTTON);
    }
    if ((HuPadBtnDown[pad_idx] & PAD_BUTTON_B) != 0U) {
        down = (u16)(down | N64_B_BUTTON);
    }
    if ((HuPadBtnDown[pad_idx] & PAD_TRIGGER_Z) != 0U) {
        down = (u16)(down | N64_Z_TRIG);
    }
    rising = (u16)((cur & (u16)(~m333_prev_btn[pad_idx])) | down);
    m333_btn_down_latch[pad_idx] = (u16)(m333_btn_down_latch[pad_idx] | rising);
    m333_prev_btn[pad_idx] = cur;
}

/* 60 Hz pad sampler running before N64TickObjFunc (prio 50 < 100) so brief
 * A/B/Z presses between 30 Hz N64 ticks are never dropped. */
static void m333_pad_poll_func(OMOBJ *object)
{
    s32 p;

    (void)object;
    if (m333_pad_poll_tick != N64FrameCount) {
        for (p = 0; p < 4; p++) {
            m333_btn_down_latch[p] = 0U;
        }
        m333_pad_poll_tick = N64FrameCount;
    }
    for (p = 0; p < 4; p++) {
        m333_sample_pad(p);
    }
}

/* Merge 60 Hz latched A press for human buzz-in / jump during state 0. */
void m333_buzz_pad_merge(N64CpuCtx *ctx, s32 player_idx, s32 pad_idx)
{
    u32 down_addr;
    u16 cur_down;

    if (ctx == NULL || player_idx < 0 || player_idx >= 4) {
        return;
    }
    if (GWPlayerCfg[player_idx].iscom) {
        return;
    }
    if ((n64_rd32(ctx, 0x8010C9E8U + ((u32)player_idx << 2U)) & 1U) != 0U) {
        return;
    }
    pad_idx &= 3;
    if (!m333_pad_poll_active) {
        m333_sample_pad(pad_idx);
    }
    if ((m333_btn_down_latch[pad_idx] & N64_A_BUTTON) != 0U) {
        down_addr = 0x800D5558U + ((u32)pad_idx << 1U);
        cur_down = (u16)n64_rd16u(ctx, down_addr);
        n64_wr16(ctx, down_addr, (u16)(cur_down | N64_A_BUTTON));
    }
}

/* Merge 60 Hz latched A/B/Z presses for human answer selection in fn_80109018. */
u32 m333_answer_pad_merge(N64CpuCtx *ctx, u32 player_idx, u32 pad_down)
{
    s32 pad_idx;

    (void)ctx;
    if (player_idx >= 4U || GWPlayerCfg[player_idx].iscom) {
        return pad_down;
    }
    pad_idx = GWPlayerCfg[player_idx].pad_idx & 3;
    if (!m333_pad_poll_active) {
        m333_sample_pad(pad_idx);
    }
    return pad_down | (u32)m333_btn_down_latch[pad_idx];
}

/* Return an N64 RAM pointer to the corrected A/B/Z choice template string. */
u32 m333_choice_mes_vaddr(N64CpuCtx *ctx)
{
    u32 i;

    if (ctx == NULL || ctx->mem == NULL) {
        return 0x533CU;
    }
    if (m333_choice_mes_ptr == 0U) {
        m333_choice_mes_ptr = N64HeapAlloc(ctx->mem, 32U, 0x4D33434DU);
        if (m333_choice_mes_ptr == 0U) {
            return 0x533CU;
        }
        for (i = 0U; i < 27U; i++) {
            n64_wr8(ctx, m333_choice_mes_ptr + i, m333_choice_mes_str[i]);
        }
    }
    return m333_choice_mes_ptr;
}

void ObjectSetup(void)
{
    s32 i;
    HUPROCESS *objman;

    for (i = 0; i < 4; i++) {
        m333_prev_btn[i] = 0U;
        m333_btn_down_latch[i] = 0U;
    }
    m333_pad_poll_tick = 0U;
    m333_pad_poll_active = 0;
    m333_choice_mes_ptr = 0U;

    N64DataSetup(m333_desc.data_dir, m333_desc.data_nums, m333_desc.data_count);
    if (N64RecompInit(&m333_mem, &m333_cpu, &m333_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m333_desc.game, m333_desc.ovl_id, N64_ABI_KIND_4P, m333_desc.entry_addr);
    objman = N64ObjManGet();
    if (objman != NULL) {
        if (omAddObjEx(objman, 50, 0, 0, -1, m333_pad_poll_func) != NULL) {
            m333_pad_poll_active = 1;
        }
    }
}
