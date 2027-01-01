/* N64 overlay runtime glue for MP3 ovl 29 (m329: Messy Memory) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "game/object.h"
#include "game/pad.h"
#include "datadir_enum.h"
#include "m329_files.inc"

extern int m329_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m329_data_img[1600];
extern HUPROCESS *N64ObjManGet(void);

/* Analog trigger Schmitt-trigger thresholds (0..255) for crisp curtain toggling
 * on GameCube / Steam Deck triggers without chatter or stuck half-releases. */
#define M329_TRIG_PRESS_THRESH   105U
#define M329_TRIG_RELEASE_THRESH  60U

static N64RecompCtx m329_mem;
static N64CpuCtx m329_cpu;

static u8 m329_trig_r_on[4];
static u8 m329_trig_l_on[4];
static u8 m329_prev_r[4];
static u8 m329_prev_l[4];
static u8 m329_prev_z[4];
static u8 m329_prev_a[4];
static u8 m329_curtain_down_latch[4];
static u8 m329_a_down_latch[4];
static u32 m329_pad_poll_tick;
static s32 m329_pad_poll_active;

static const N64OvlDesc m329_desc = {
    N64_GAME_MP3,
    29,
    329,
    DATADIR_M329,
    m329_data_nums,
    M329_DATA_COUNT,
    0x801059A0U,
    0x80110FC0U,
    0x80110FC0U,
    0x80111600U,
    0x80111600U,
    0x80115DA0U,
    0x801059A0U,
    m329_data_img,
    1600U,
    m329_dispatch
};

/* Fix #1: N64Abi_ModelAttrSet skips updating HmfModelData.attr in N64 RAM when
 * mp4_mdl < 0 (pure GfxHook slots created by GfxHookCreate). Update attr directly
 * so N64AbiSyncOut respects bit 4 (DISPOFF) for the 4-way splitscreen divider
 * callback fn_80105B88 during the intro (states 0..7) and ending reveal (12..17). */
void m329_gfx_hook_attr_set(N64CpuCtx *ctx, s16 hmf_id, u32 mask, u32 val)
{
    N64AbiState *st;
    u32 base;
    u32 cur;

    st = N64AbiStateGet();
    if (st == NULL || st->layout == NULL || st->hmf_pool_vaddr == 0U) {
        return;
    }
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    cur = n64_rd32(ctx, base + st->layout->hmf_attr_off);
    cur = (cur & ~mask) | (val & mask);
    n64_wr32(ctx, base + st->layout->hmf_attr_off, cur);
    st->hmfs[hmf_id].last_attr = cur;
}

/* Fix #2: N64Abi_ObjMotionLoad uses Hu3DMotionCreate(raw) on standalone MTNX
 * files (object count == 0), leaving HSF_TRACK_TRANSFORM track->target as raw
 * string-table byte offsets instead of model object indices. For curtain motion
 * 0x003E001B on 0x003E001A (6 objects), track[0] ("mp3_62_26_o1", offset 4)
 * accidentally animated obj[4] (right curtain half) while track[1] (offset 17)
 * was out of range, leaving obj[2] (left curtain half) permanently at scale 1.0.
 * Call JointModel_Motion right after loading whenever targets are unresolved. */
void m329_bind_obj_motion(N64CpuCtx *ctx, u32 obj_vaddr, s16 mot_handle)
{
    N64AbiState *st;
    u32 mdl_vaddr;
    s16 hmf_id;
    s16 mp4_mdl;
    s16 mp4_mot;
    HSFDATA *mdl_hsf;
    HSFDATA *mot_hsf;
    HSFMOTION *mot;
    HSFTRACK *trk;
    s32 i;
    s32 needs_bind;

    st = N64AbiStateGet();
    if (st == NULL || obj_vaddr == 0U) {
        return;
    }
    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_vaddr);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    if (mot_handle >= N64_ABI_HMF_MAX && mot_handle < (N64_ABI_HMF_MAX + st->mot_count)) {
        mp4_mot = st->mot_ids[mot_handle - N64_ABI_HMF_MAX];
    } else if (mot_handle >= 0 && mot_handle < st->mot_count) {
        mp4_mot = st->mot_ids[mot_handle];
    } else {
        return;
    }
    if (mp4_mot < 0 || mp4_mot >= HU3D_MOTION_MAX) {
        return;
    }
    mdl_hsf = Hu3DData[mp4_mdl].hsf;
    mot_hsf = Hu3DMotion[mp4_mot].hsf;
    if (mdl_hsf == NULL || mdl_hsf == (HSFDATA *)-1 || mot_hsf == NULL ||
        mot_hsf->motion == NULL || mot_hsf->motion->track == NULL) {
        return;
    }
    mot = mot_hsf->motion;
    trk = mot->track;
    needs_bind = 0;
    for (i = 0; i < mot->numTracks; i++, trk++) {
        if (trk->type == HSF_TRACK_TRANSFORM &&
            trk->target != 0xFFFFU && (s32)trk->target >= mdl_hsf->objectNum) {
            needs_bind = 1;
            break;
        }
    }
    if (needs_bind) {
        JointModel_Motion(mp4_mdl, mp4_mot);
    }
}

/* Fix #3: 60 Hz pad sampler with Schmitt-trigger analog R/L hysteresis.
 * Tracks R (analog + digital unified), L (analog + digital unified), and Z
 * separately so pulling an analog GameCube / Steam Deck trigger through 105
 * down to the digital click fires exactly one curtain toggle (no double-toggle),
 * and brief taps between 30 Hz N64 ticks are never dropped. */
static void m329_sample_pad(s32 pad_idx)
{
    u8 r_now;
    u8 l_now;
    u8 z_now;
    u8 a_now;

    if (m329_trig_r_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigR[pad_idx] >= M329_TRIG_PRESS_THRESH) {
            m329_trig_r_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigR[pad_idx] <= M329_TRIG_RELEASE_THRESH) {
            m329_trig_r_on[pad_idx] = 0U;
        }
    }

    if (m329_trig_l_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigL[pad_idx] >= M329_TRIG_PRESS_THRESH) {
            m329_trig_l_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigL[pad_idx] <= M329_TRIG_RELEASE_THRESH) {
            m329_trig_l_on[pad_idx] = 0U;
        }
    }

    r_now = ((HuPadBtn[pad_idx] & PAD_TRIGGER_R) != 0U || m329_trig_r_on[pad_idx] != 0U) ? 1U : 0U;
    l_now = ((HuPadBtn[pad_idx] & PAD_TRIGGER_L) != 0U || m329_trig_l_on[pad_idx] != 0U) ? 1U : 0U;
    z_now = ((HuPadBtn[pad_idx] & PAD_TRIGGER_Z) != 0U) ? 1U : 0U;

    if ((r_now != 0U && m329_prev_r[pad_idx] == 0U) ||
        (l_now != 0U && m329_prev_l[pad_idx] == 0U) ||
        (z_now != 0U && m329_prev_z[pad_idx] == 0U)) {
        m329_curtain_down_latch[pad_idx] = 1U;
    }

    m329_prev_r[pad_idx] = r_now;
    m329_prev_l[pad_idx] = l_now;
    m329_prev_z[pad_idx] = z_now;

    a_now = ((HuPadBtn[pad_idx] & PAD_BUTTON_A) != 0U) ? 1U : 0U;
    if ((a_now != 0U && m329_prev_a[pad_idx] == 0U) ||
        (HuPadBtnDown[pad_idx] & PAD_BUTTON_A) != 0U) {
        m329_a_down_latch[pad_idx] = 1U;
    }
    m329_prev_a[pad_idx] = a_now;
}

static void m329_pad_poll_func(OMOBJ *object)
{
    s32 p;

    (void)object;
    if (m329_pad_poll_tick != N64FrameCount) {
        for (p = 0; p < 4; p++) {
            m329_curtain_down_latch[p] = 0U;
            m329_a_down_latch[p] = 0U;
        }
        m329_pad_poll_tick = N64FrameCount;
    }
    for (p = 0; p < 4; p++) {
        m329_sample_pad(p);
    }
}

void m329_apply_pad_input(N64CpuCtx *ctx, s32 pad_idx, u32 down_vaddr)
{
    u16 down;

    if (pad_idx < 0 || pad_idx >= 4) {
        return;
    }
    if (!m329_pad_poll_active) {
        m329_sample_pad(pad_idx);
    }
    down = (u16)n64_rd16u(ctx, down_vaddr);
    /* Replace n64obj.c's 30 Hz single-threshold (> 40) R/Z/L edge bits with our
     * 60 Hz Schmitt-trigger latched curtain toggle so analog triggers do not
     * chatter or double-toggle. */
    down = (u16)(down & ~0x2010U);
    if (m329_curtain_down_latch[pad_idx] != 0U) {
        down = (u16)(down | 0x0010U);
        m329_curtain_down_latch[pad_idx] = 0U;
    }
    if (m329_a_down_latch[pad_idx] != 0U) {
        down = (u16)(down | 0x8000U);
        m329_a_down_latch[pad_idx] = 0U;
    }
    n64_wr16(ctx, down_vaddr, down);
}

void ObjectSetup(void)
{
    s32 i;
    HUPROCESS *objman;

    for (i = 0; i < 4; i++) {
        m329_trig_r_on[i] = 0U;
        m329_trig_l_on[i] = 0U;
        m329_prev_r[i] = 0U;
        m329_prev_l[i] = 0U;
        m329_prev_z[i] = 0U;
        m329_prev_a[i] = 0U;
        m329_curtain_down_latch[i] = 0U;
        m329_a_down_latch[i] = 0U;
    }
    m329_pad_poll_tick = 0U;
    m329_pad_poll_active = 0;

    N64DataSetup(m329_desc.data_dir, m329_desc.data_nums, m329_desc.data_count);
    if (N64RecompInit(&m329_mem, &m329_cpu, &m329_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m329_desc.game, m329_desc.ovl_id, N64_ABI_KIND_4P, m329_desc.entry_addr);
    objman = N64ObjManGet();
    if (objman != NULL) {
        if (omAddObjEx(objman, 50, 0, 0, -1, m329_pad_poll_func) != NULL) {
            m329_pad_poll_active = 1;
        }
    }
}
