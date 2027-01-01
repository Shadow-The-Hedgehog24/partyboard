/* N64 overlay runtime glue for MP1 ovl 38 (m138: Mario Bandstand) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m138_files.inc"

extern int m138_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m138_data_img[1680];

static N64RecompCtx m138_mem;
static N64CpuCtx m138_cpu;

/* Beat-clock state driving 0x8000C144 (MusSeqStatus) & 0x8000C748 (MusSeqStatGet) */
static s32 m138_seq_active;
static s32 m138_seq_frame;
static s32 m138_seq_song;

typedef struct {
    s16 frame;
    u8  marker;
    u8  pad;
} M138BeatEvt;

/* Song 2 (seq 0x2E) phrase schedule:
 * Lead-in: 120 frames (2.0s)
 * Phrase 0: base 120 (Demo 120..210, gap 30, Player 240..330)
 * Phrase 1: base 480 (Demo 480..570, gap 30, Player 600..690)
 * Phrase 2: base 840 (Demo 840..930, gap 30, Player 960..1050)
 * Outro ends at frame 1260 (21.0s), triggering song-complete & scoring.
 */
#define M138_SONG2_END_FRAME 1260

/* Role 0: Conductor (chan 7 -> outStat[5]), starts=[1,9,17] ends=[4,12,20] */
static const M138BeatEvt m138_s2_r0[] = {
    { 120,  1, 0 }, { 150,  2, 0 }, { 180,  3, 0 }, { 210,  4, 0 },
    { 240,  5, 0 }, { 270,  6, 0 }, { 300,  7, 0 }, { 330,  8, 0 },
    { 480,  9, 0 }, { 510, 10, 0 }, { 540, 11, 0 }, { 570, 12, 0 },
    { 600, 13, 0 }, { 630, 14, 0 }, { 660, 15, 0 }, { 690, 16, 0 },
    { 840, 17, 0 }, { 870, 18, 0 }, { 900, 19, 0 }, { 930, 20, 0 },
    { 960, 21, 0 }, { 990, 22, 0 }, { 1020, 23, 0 }, { 1050, 24, 0 }
};

/* Role 1: Drums (chan 4 -> outStat[4]), starts=[1,9,19] ends=[4,13,22] */
static const M138BeatEvt m138_s2_r1[] = {
    { 120,  1, 0 }, { 150,  2, 0 }, { 180,  3, 0 }, { 210,  4, 0 },
    { 240,  5, 0 }, { 270,  6, 0 }, { 300,  7, 0 }, { 330,  8, 0 },
    { 480,  9, 0 }, { 495, 10, 0 }, { 510, 11, 0 }, { 540, 12, 0 }, { 570, 13, 0 },
    { 600, 14, 0 }, { 615, 15, 0 }, { 630, 16, 0 }, { 660, 17, 0 }, { 690, 18, 0 },
    { 840, 19, 0 }, { 870, 20, 0 }, { 900, 21, 0 }, { 930, 22, 0 },
    { 960, 23, 0 }, { 990, 24, 0 }, { 1020, 25, 0 }, { 1050, 26, 0 }
};

/* Role 2: Violin (chan 6 -> outStat[6]), starts=[1,13,25] ends=[6,18,30] */
static const M138BeatEvt m138_s2_r2[] = {
    { 120,  1, 0 }, { 135,  2, 0 }, { 150,  3, 0 }, { 165,  4, 0 }, { 180,  5, 0 }, { 210,  6, 0 },
    { 240,  7, 0 }, { 255,  8, 0 }, { 270,  9, 0 }, { 285, 10, 0 }, { 300, 11, 0 }, { 330, 12, 0 },
    { 480, 13, 0 }, { 495, 14, 0 }, { 510, 15, 0 }, { 525, 16, 0 }, { 540, 17, 0 }, { 570, 18, 0 },
    { 600, 19, 0 }, { 615, 20, 0 }, { 630, 21, 0 }, { 645, 22, 0 }, { 660, 23, 0 }, { 690, 24, 0 },
    { 840, 25, 0 }, { 855, 26, 0 }, { 870, 27, 0 }, { 885, 28, 0 }, { 900, 29, 0 }, { 930, 30, 0 },
    { 960, 31, 0 }, { 975, 32, 0 }, { 990, 33, 0 }, { 1005, 34, 0 }, { 1020, 35, 0 }, { 1050, 36, 0 }
};

/* Role 3: Trumpet (chan 5 -> outStat[5]), starts=[1,11,25] ends=[5,17,29] */
static const M138BeatEvt m138_s2_r3[] = {
    { 120,  1, 0 }, { 135,  2, 0 }, { 150,  3, 0 }, { 180,  4, 0 }, { 210,  5, 0 },
    { 240,  6, 0 }, { 255,  7, 0 }, { 270,  8, 0 }, { 300,  9, 0 }, { 330, 10, 0 },
    { 480, 11, 0 }, { 495, 12, 0 }, { 510, 13, 0 }, { 525, 14, 0 }, { 540, 15, 0 }, { 555, 16, 0 }, { 570, 17, 0 },
    { 600, 18, 0 }, { 615, 19, 0 }, { 630, 20, 0 }, { 645, 21, 0 }, { 660, 22, 0 }, { 675, 23, 0 }, { 690, 24, 0 },
    { 840, 25, 0 }, { 855, 26, 0 }, { 870, 27, 0 }, { 900, 28, 0 }, { 930, 29, 0 },
    { 960, 30, 0 }, { 975, 31, 0 }, { 990, 32, 0 }, { 1020, 33, 0 }, { 1050, 34, 0 }
};

static u8 m138_eval_track(const M138BeatEvt *evts, s32 count, s32 frame)
{
    u8 val = 0U;
    s32 i;

    for (i = 0; i < count; i++) {
        if (frame >= (s32)evts[i].frame) {
            val = evts[i].marker;
        } else {
            break;
        }
    }
    return val;
}

void m138_seq_start(s32 song_idx)
{
    m138_seq_song = song_idx;
    m138_seq_frame = 0;
    m138_seq_active = 1;
}

void m138_seq_status(N64CpuCtx *ctx)
{
    if (m138_seq_active && m138_seq_frame < M138_SONG2_END_FRAME) {
        ctx->r[2] = 1U;
    } else {
        m138_seq_active = 0;
        ctx->r[2] = 0U;
    }
}

void m138_seq_stat_get(N64CpuCtx *ctx)
{
    u32 chan = ctx->r[4];
    u32 out_va = ctx->r[5];
    u8 m = 0U;

    if (out_va != 0U) {
        n64_wr32(ctx, out_va + 0U, 0U);
        n64_wr32(ctx, out_va + 4U, 0U);
    }
    if (!m138_seq_active) {
        ctx->r[2] = 0U;
        return;
    }
    if (chan == 7U) {
        /* Role 0 (conductor) is polled first each frame; advance frame clock here */
        m = m138_eval_track(m138_s2_r0, (s32)(sizeof(m138_s2_r0) / sizeof(m138_s2_r0[0])), m138_seq_frame);
        if (out_va != 0U) {
            n64_wr8(ctx, out_va + 5U, m);
        }
        m138_seq_frame++;
    } else if (chan == 4U) {
        m = m138_eval_track(m138_s2_r1, (s32)(sizeof(m138_s2_r1) / sizeof(m138_s2_r1[0])), m138_seq_frame - 1);
        if (out_va != 0U) {
            n64_wr8(ctx, out_va + 4U, m);
        }
    } else if (chan == 6U) {
        m = m138_eval_track(m138_s2_r2, (s32)(sizeof(m138_s2_r2) / sizeof(m138_s2_r2[0])), m138_seq_frame - 1);
        if (out_va != 0U) {
            n64_wr8(ctx, out_va + 6U, m);
        }
    } else if (chan == 5U) {
        m = m138_eval_track(m138_s2_r3, (s32)(sizeof(m138_s2_r3) / sizeof(m138_s2_r3[0])), m138_seq_frame - 1);
        if (out_va != 0U) {
            n64_wr8(ctx, out_va + 5U, m);
        }
    }
    (void)m138_seq_song;
    ctx->r[2] = 0U;
}

/* Load a character or prop motion via ObjMotionLoad and store a collision-free
 * handle (N64_ABI_HMF_MAX + mot_idx) in obj->motion[slot] so N64Abi_MotionSet /
 * MotionIdGet / MotionShiftSet always resolve directly to st->mot_ids[mot_idx]
 * without colliding with st->hmfs[0..127].embed_mot. */
void m138_load_mot(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    s32 mot_slot = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 raw_idx;
    s16 handle;
    u32 mot_vaddr;
    u16 mtncnt;

    n64_call_sys(ctx, 0x8001775CU);
    raw_idx = (s32)(s16)(ctx->r[2] & 0xFFFFU);
    if (raw_idx < 0) {
        return;
    }
    handle = (raw_idx < N64_ABI_HMF_MAX) ? (s16)(N64_ABI_HMF_MAX + raw_idx) : (s16)raw_idx;
    if (obj_vaddr != 0U && mot_slot >= 0) {
        mtncnt = (u16)n64_rd16u(ctx, obj_vaddr + 0x44U);
        mot_vaddr = n64_rd32(ctx, obj_vaddr + 0x48U);
        if (mot_vaddr != 0U && mot_slot < (s32)mtncnt) {
            n64_wr16(ctx, mot_vaddr + (u32)mot_slot * 2U, (u16)handle);
        }
    }
    ctx->r[2] = (u32)(s32)handle;
}

/* Replacement for fn_800FA790(mdl_id, mot_handle, flags, speed_f32_bits):
 * Drive Hu3DMotionSet, loop/attr flags, and playback speed directly through the
 * ABI instead of poking MP1 HmfModelPool RAM (which MP1 SyncOut ignores). */
void m138_motion_play_ex(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 mdl_id = ctx->r[4];
    u32 mot_hdl = ctx->r[5];
    u32 flags = ctx->r[6];
    u32 spd_bits = ctx->r[7];
    s32 hmf_idx = (s32)(s16)(mdl_id & 0xFFFFU);
    union { u32 u; f32 f; } u;
    f32 spd;

    ctx->r[4] = mdl_id;
    ctx->r[5] = mot_hdl;
    n64_call_sys(ctx, 0x80025BB8U);

    ctx->r[4] = mdl_id;
    ctx->r[5] = 0xFFFFU;
    ctx->r[6] = flags;
    n64_call_sys(ctx, 0x80025EB4U);

    u.u = spd_bits;
    spd = u.f;
    if (spd <= 0.0f || spd > 8.0f) {
        spd = 1.0f;
    }
    if (st != NULL && hmf_idx >= 0 && hmf_idx < N64_ABI_HMF_MAX && st->hmfs[hmf_idx].used) {
        s16 mp4_mdl = st->hmfs[hmf_idx].mp4_mdl;
        if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
            Hu3DMotionSpeedSet(mp4_mdl, spd);
        }
    }
}

static const N64OvlDesc m138_desc = {
    N64_GAME_MP1,
    38,
    138,
    DATADIR_M138,
    m138_data_nums,
    M138_DATA_COUNT,
    0x800F65E0U,
    0x800FCBF0U,
    0x800FCBF0U,
    0x800FD280U,
    0x800FD280U,
    0x800FD720U,
    0x800F65E0U,
    m138_data_img,
    1680U,
    m138_dispatch
};

void ObjectSetup(void)
{
    m138_seq_active = 0;
    m138_seq_frame = 0;
    m138_seq_song = 2;
    N64DataSetup(m138_desc.data_dir, m138_desc.data_nums, m138_desc.data_count);
    if (N64RecompInit(&m138_mem, &m138_cpu, &m138_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m138_desc.game, m138_desc.ovl_id, N64_ABI_KIND_4P, m138_desc.entry_addr);
}
