/* N64 overlay runtime glue for MP3 ovl 32 (m332: The Beat Goes On) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "game/object.h"
#include "game/pad.h"
#include "datadir_enum.h"
#include "m332_files.inc"

extern int m332_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m332_data_img[480];
extern HUPROCESS *N64ObjManGet(void);

static N64RecompCtx m332_mem;
static N64CpuCtx m332_cpu;

static u8 m332_prev_a[4];
static u8 m332_prev_b[4];
static u8 m332_prev_z[4];
static u16 m332_btn_down_latch[4];
static u32 m332_pad_poll_tick;
static s32 m332_pad_poll_active;

static const N64OvlDesc m332_desc = {
    N64_GAME_MP3,
    32,
    332,
    DATADIR_M332,
    m332_data_nums,
    M332_DATA_COUNT,
    0x801059A0U,
    0x8010C280U,
    0x8010C280U,
    0x8010C460U,
    0x8010C460U,
    0x8010C5A0U,
    0x801059A0U,
    m332_data_img,
    480U,
    m332_dispatch
};

/* Fix #2B: N64Abi_ObjMotionLoad uses Hu3DMotionCreate(raw) on standalone MTNX
 * files (object count == 0), leaving HSF_TRACK_TRANSFORM track->target as raw
 * string-table byte offsets instead of model object indices. Shy Guy's 4
 * motions (0x000A014F..0x000A0152) are all standalone MTNXs; bind them onto
 * Shy Guy's model (0x000A014D) via JointModel_Motion right after loading. */
void m332_bind_obj_motion(N64CpuCtx *ctx, u32 obj_vaddr, s16 mot_handle)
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

/* Fix #1 & #2A: N64Abi_MotionShiftSet updates hmf+0x02 to the new motion ID
 * (e.g. 19-frame drum hit) without resetting hmf+0x40 (motTime) to start, and
 * Hu3DMotionShiftSet keeps model->motId on the old idle motion (motWork.time
 * up to 98 frames) during the 2-frame shift so N64AbiSyncOut writes the old
 * idle time back to hmf+0x40. That caused same-tick / tick-1 completion checks
 * (motLen - 2 <= motTime) to abort player & Shy Guy drum hits immediately,
 * suppressing BOTH drum hit animations AND drum SFX (0x405/0x406/0x407).
 * For shift <= 1, switch motId immediately and always update hmf+0x40. */
void m332_motion_shift_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    s32 start;
    s32 shift;
    u32 flags;
    s16 mp4_mdl;
    s16 mot_id;
    u32 base;
    f32 s_start;

    N64Abi_MotionShiftSet(ctx);
    st = N64AbiStateGet();
    if (st == NULL || st->layout == NULL) {
        return;
    }
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    start = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    shift = (s32)(s16)(ctx->r[7] & 0xFFFFU);
    flags = N64AbiArgStack32(ctx, 4);
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    mot_id = st->hmfs[hmf_id].cur_mot;

    if (shift <= 1 && mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX &&
        mot_id >= 0 && mot_id < HU3D_MOTION_MAX &&
        Hu3DData[mp4_mdl].motIdShift == mot_id) {
        s_start = N64HmfFrameScaleGet() * (f32)start;
        if (s_start < 0.0f) {
            s_start = 0.0f;
        }
        Hu3DMotionSet(mp4_mdl, mot_id);
        Hu3DMotionTimeSet(mp4_mdl, s_start);
        Hu3DMotionSpeedSet(mp4_mdl, 1.0f);
        N64HmfMotionFlagSet(mp4_mdl, 7, (s32)(flags & 7U));
    }

    if (st->hmf_pool_vaddr != 0U) {
        N64F32Bits fb;
        fb.s = (f32)start;
        base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        n64_wr32(ctx, base + st->layout->hmf_mottime_off, fb.u);
    }
}

/* Keep N64 RAM hmf+0x40 (motTime) immediately in sync when MotionTimeSet is
 * called so same-tick checks never see stale pre-reset values. */
void m332_motion_time_set(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hmf_id;
    N64F32Bits fb;
    u32 base;

    N64Abi_MotionTimeSet(ctx);
    st = N64AbiStateGet();
    if (st == NULL || st->layout == NULL || st->hmf_pool_vaddr == 0U) {
        return;
    }
    hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    fb.u = ctx->r[5];
    if (fb.s < 0.0f) {
        fb.s = 0.0f;
    }
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    n64_wr32(ctx, base + st->layout->hmf_mottime_off, fb.u);
}

/* Fix #4: 60 Hz digital edge-latched drum input.
 * Maps GameCube A -> N64 A (0x8000), B -> N64 B (0x4000), and digital
 * PAD_TRIGGER_Z -> N64 Z (0x2000) exclusively, avoiding finicky analog L/R
 * triggers and matching the on-screen Z button graphic without dropping rapid
 * taps between 30 Hz N64 ticks. */
static void m332_sample_pad(s32 pad_idx)
{
    u8 a_now;
    u8 b_now;
    u8 z_now;

    a_now = ((HuPadBtn[pad_idx] & PAD_BUTTON_A) != 0U) ? 1U : 0U;
    if ((a_now != 0U && m332_prev_a[pad_idx] == 0U) ||
        (HuPadBtnDown[pad_idx] & PAD_BUTTON_A) != 0U) {
        m332_btn_down_latch[pad_idx] = (u16)(m332_btn_down_latch[pad_idx] | 0x8000U);
    }
    m332_prev_a[pad_idx] = a_now;

    b_now = ((HuPadBtn[pad_idx] & PAD_BUTTON_B) != 0U) ? 1U : 0U;
    if ((b_now != 0U && m332_prev_b[pad_idx] == 0U) ||
        (HuPadBtnDown[pad_idx] & PAD_BUTTON_B) != 0U) {
        m332_btn_down_latch[pad_idx] = (u16)(m332_btn_down_latch[pad_idx] | 0x4000U);
    }
    m332_prev_b[pad_idx] = b_now;

    z_now = ((HuPadBtn[pad_idx] & PAD_TRIGGER_Z) != 0U) ? 1U : 0U;
    if ((z_now != 0U && m332_prev_z[pad_idx] == 0U) ||
        (HuPadBtnDown[pad_idx] & PAD_TRIGGER_Z) != 0U) {
        m332_btn_down_latch[pad_idx] = (u16)(m332_btn_down_latch[pad_idx] | 0x2000U);
    }
    m332_prev_z[pad_idx] = z_now;
}

static void m332_pad_poll_func(OMOBJ *object)
{
    s32 p;

    (void)object;
    if (m332_pad_poll_tick != N64FrameCount) {
        for (p = 0; p < 4; p++) {
            m332_btn_down_latch[p] = 0U;
        }
        m332_pad_poll_tick = N64FrameCount;
    }
    for (p = 0; p < 4; p++) {
        m332_sample_pad(p);
    }
}

u16 m332_read_pad_down(s32 pad_idx)
{
    u16 down;

    if (pad_idx < 0 || pad_idx >= 4) {
        return 0U;
    }
    if (!m332_pad_poll_active) {
        m332_sample_pad(pad_idx);
    }
    down = m332_btn_down_latch[pad_idx];
    m332_btn_down_latch[pad_idx] = 0U;
    return down;
}

void ObjectSetup(void)
{
    s32 i;
    HUPROCESS *objman;

    for (i = 0; i < 4; i++) {
        m332_prev_a[i] = 0U;
        m332_prev_b[i] = 0U;
        m332_prev_z[i] = 0U;
        m332_btn_down_latch[i] = 0U;
    }
    m332_pad_poll_tick = 0U;
    m332_pad_poll_active = 0;

    N64DataSetup(m332_desc.data_dir, m332_desc.data_nums, m332_desc.data_count);
    if (N64RecompInit(&m332_mem, &m332_cpu, &m332_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m332_desc.game, m332_desc.ovl_id, N64_ABI_KIND_4P, m332_desc.entry_addr);
    objman = N64ObjManGet();
    if (objman != NULL) {
        if (omAddObjEx(objman, 50, 0, 0, -1, m332_pad_poll_func) != NULL) {
            m332_pad_poll_active = 1;
        }
    }
}
