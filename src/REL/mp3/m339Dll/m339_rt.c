/* Auto-generated N64 overlay runtime glue for MP3 ovl 39 (m339: Pipe Cleaners) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m339_files.inc"

extern int m339_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m339_data_img[1008];

static N64RecompCtx m339_mem;
static N64CpuCtx m339_cpu;

/* Per-player swing guard & Koopa texture animation runtime state */
static u8 m339_hit_done[4];
static f32 m339_prev_mt[4];
static ANIMDATA *m339_koopa_anim;
static u8 m339_koopa_anim_tried;
static u8 m339_koopa_prev_state[16];
static u16 m339_koopa_btick[16];
static s8 m339_koopa_last_frame[16];

/* Target pipe Koopa head positions in each player's local world space */
static const f32 m339_pipe_tgt[4][3] = {
    { -135.0f, 205.0f, 45.0f }, /* 0: Top-Left  (state 1) */
    {  135.0f, 205.0f, 45.0f }, /* 1: Top-Right (state 2) */
    { -135.0f, 115.0f, 45.0f }, /* 2: Bot-Left  (state 3) */
    {  135.0f, 115.0f, 45.0f }  /* 3: Bot-Right (state 4) */
};

static f32 m339_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m339_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

static f32 m339_lerp_angle(f32 a, f32 b, f32 t)
{
    f32 d;

    d = b - a;
    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return a + d * t;
}

/* Called right after ModelHookAttach(hammer, player, "item_hook") in fn_80107598 */
void m339_on_hammer_attached(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 mdl_vaddr;
    s32 player_hmf;
    s32 hammer_hmf;
    s16 parent_mp4;
    s16 hammer_mp4;
    s32 chr;
    const char *hname;
    HSFOBJECT *hobj;
    u32 pbase;

    st = N64AbiStateGet();
    if (st == NULL || !st->initialized || obj_vaddr == 0U) {
        return;
    }
    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    player_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr);
    hammer_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr + 0x04U);
    if (player_hmf < 0 || player_hmf >= N64_ABI_HMF_MAX ||
        hammer_hmf < 0 || hammer_hmf >= N64_ABI_HMF_MAX) {
        return;
    }
    if (!st->hmfs[player_hmf].used || !st->hmfs[hammer_hmf].used) {
        return;
    }
    parent_mp4 = st->hmfs[player_hmf].mp4_mdl;
    hammer_mp4 = st->hmfs[hammer_hmf].mp4_mdl;
    chr = (s32)st->hmfs[player_hmf].char_no;
    if (parent_mp4 < 0 || parent_mp4 >= HU3D_MODEL_MAX ||
        hammer_mp4 < 0 || hammer_mp4 >= HU3D_MODEL_MAX) {
        return;
    }
    /* Keep idle motion looping from the first frame of the minigame */
    if (st->hmf_pool_vaddr != 0U) {
        pbase = st->hmf_pool_vaddr + (u32)player_hmf * N64_HMF_STRIDE;
        n64_wr8(ctx, pbase + 0x03U, 2U);
        st->hmfs[player_hmf].last_ram_mot_flag = 2U;
    }
    N64HmfMotionFlagSet(parent_mp4, 7, 2);

    /* Anchor hammer at the live 60Hz right-hand world position with upright root orientation */
    if (chr >= 0) {
        hname = CharHookNameGet(chr, CHAR_HOOK_HAND_R);
        if (hname != NULL) {
            hobj = Hu3DModelObjPtrGet(parent_mp4, (char *)hname);
            if (hobj != NULL && hobj->constData != NULL) {
                ((HSFCONSTDATA *)hobj->constData)->attr |= HU3D_CONST_MP7_UPRIGHT;
            }
        }
    }
    Hu3DModelPosSet(hammer_mp4, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(hammer_mp4, -68.0f, -18.0f, 12.0f);
}

/* Guard exact-float hit/return checks in fn_80107114 against dropped frames */
void m339_swing_time_guard(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 pidx;
    u32 mdl_vaddr;
    s32 player_hmf;
    u32 pbase;
    f32 mt;
    u8 mfl;

    st = N64AbiStateGet();
    if (st == NULL || !st->initialized || st->hmf_pool_vaddr == 0U || obj_vaddr == 0U) {
        return;
    }
    pidx = n64_rd32(ctx, obj_vaddr + 0x4CU);
    if (pidx >= 4U) {
        return;
    }
    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    player_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr);
    if (player_hmf < 0 || player_hmf >= N64_ABI_HMF_MAX || !st->hmfs[player_hmf].used) {
        return;
    }
    pbase = st->hmf_pool_vaddr + (u32)player_hmf * N64_HMF_STRIDE;
    mt = m339_rd_f32(ctx, pbase + 0x40U);
    mfl = (u8)n64_rd8u(ctx, pbase + 0x03U);

    if ((mfl & 4U) == 0U) {
        if (!m339_hit_done[pidx] &&
            ((mt >= 15.5f && mt <= 17.5f) || (m339_prev_mt[pidx] < 16.0f && mt > 16.0f))) {
            mt = 16.0f;
            m339_wr_f32(ctx, pbase + 0x40U, mt);
            m339_hit_done[pidx] = 1U;
        } else if (m339_hit_done[pidx] && m339_prev_mt[pidx] > 25.0f && mt < 5.0f) {
            mt = 0.0f;
            m339_wr_f32(ctx, pbase + 0x40U, mt);
        }
    } else {
        if (mt <= 0.75f || (m339_prev_mt[pidx] < 5.0f && mt > 25.0f)) {
            mt = 0.0f;
            m339_wr_f32(ctx, pbase + 0x40U, mt);
        }
    }
    m339_prev_mt[pidx] = mt;
}

/* Drive clean hammer idle pose and full wind-up -> impact -> recovery swing arc */
void m339_on_player_tick(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 pidx;
    u32 st_addr;
    u32 state;
    u32 mdl_vaddr;
    s32 player_hmf;
    s32 hammer_hmf;
    s16 hammer_mp4;
    s32 chr;
    u32 pbase;
    f32 mt;
    u8 rev;
    f32 rx_idle;
    f32 ry_idle;
    f32 rz_idle;
    f32 rx;
    f32 ry;
    f32 rz;
    s32 pipe;
    Vec hand_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz;
    f32 rx_aim;
    f32 ry_aim;
    f32 sgn;
    f32 u;
    f32 e;
    f32 p;

    st = N64AbiStateGet();
    if (st == NULL || !st->initialized || st->hmf_pool_vaddr == 0U || obj_vaddr == 0U) {
        return;
    }
    pidx = n64_rd32(ctx, obj_vaddr + 0x4CU);
    if (pidx >= 4U) {
        return;
    }
    st_addr = 0x8010AB30U + pidx * 0x38U;
    state = n64_rd32(ctx, st_addr);
    if (state == 0U) {
        m339_hit_done[pidx] = 0U;
        m339_prev_mt[pidx] = 0.0f;
    }

    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    player_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr);
    hammer_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr + 0x04U);
    if (player_hmf < 0 || player_hmf >= N64_ABI_HMF_MAX ||
        hammer_hmf < 0 || hammer_hmf >= N64_ABI_HMF_MAX) {
        return;
    }
    if (!st->hmfs[player_hmf].used || !st->hmfs[hammer_hmf].used) {
        return;
    }
    /* Do not touch the hammer after it is detached for the post-game toss */
    if (st->hmfs[hammer_hmf].hook_char < 0) {
        return;
    }
    hammer_mp4 = st->hmfs[hammer_hmf].mp4_mdl;
    if (hammer_mp4 < 0 || hammer_mp4 >= HU3D_MODEL_MAX) {
        return;
    }

    rx_idle = -68.0f;
    ry_idle = -18.0f;
    rz_idle = 12.0f;

    if (state == 0U) {
        f32 bob;
        bob = 2.5f * N64Sind((f32)((N64FrameCount * 4U) % 360U));
        Hu3DModelPosSet(hammer_mp4, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(hammer_mp4, rx_idle + bob, ry_idle, rz_idle);
        return;
    }
    if (state > 4U) {
        return;
    }

    pipe = (s32)state - 1;
    chr = (s32)st->hmfs[player_hmf].char_no;
    hand_pos.x = 0.0f;
    hand_pos.y = 100.0f;
    hand_pos.z = 20.0f;
    if (chr >= 0) {
        (void)CharHookPosGet(chr, CHAR_HOOK_HAND_R, &hand_pos);
    }

    dx = m339_pipe_tgt[pipe][0] - hand_pos.x;
    dy = m339_pipe_tgt[pipe][1] - hand_pos.y;
    dz = m339_pipe_tgt[pipe][2] - hand_pos.z;
    horiz = (f32)sqrt((double)(dx * dx + dz * dz));
    if (horiz < 1.0f) {
        horiz = 1.0f;
    }
    ry_aim = N64Atan2d(dx, dz);
    rx_aim = N64Atan2d(-dy, horiz);
    sgn = (pipe < 2) ? 1.0f : -1.0f;

    pbase = st->hmf_pool_vaddr + (u32)player_hmf * N64_HMF_STRIDE;
    mt = m339_rd_f32(ctx, pbase + 0x40U);
    rev = (u8)((n64_rd8u(ctx, pbase + 0x03U) & 4U) != 0U);

    if (!rev && mt <= 16.0f) {
        if (mt <= 6.0f) {
            f32 rx_peak;
            u = mt / 6.0f;
            if (u < 0.0f) {
                u = 0.0f;
            }
            e = u * (2.0f - u);
            rx_peak = rx_aim + sgn * 100.0f;
            rx = rx_idle + (rx_peak - rx_idle) * e;
            ry = m339_lerp_angle(ry_idle, ry_aim, e);
            rz = rz_idle * (1.0f - e);
        } else {
            u = (mt - 6.0f) / 10.0f;
            if (u > 1.0f) {
                u = 1.0f;
            }
            p = u * u * u;
            rx = rx_aim + sgn * 100.0f * (1.0f - p);
            ry = ry_aim;
            rz = 0.0f;
        }
    } else if (rev) {
        u = (16.0f - mt) / 16.0f;
        if (u < 0.0f) {
            u = 0.0f;
        } else if (u > 1.0f) {
            u = 1.0f;
        }
        if (u < 0.35f) {
            f32 b;
            b = u / 0.35f;
            e = b * (2.0f - b);
            rx = rx_aim + sgn * 50.0f * e;
            ry = ry_aim;
            rz = 0.0f;
        } else {
            f32 rx_rec;
            f32 b;
            b = (u - 0.35f) / 0.65f;
            e = b * b * (3.0f - 2.0f * b);
            rx_rec = rx_aim + sgn * 50.0f;
            rx = rx_rec + (rx_idle - rx_rec) * e;
            ry = m339_lerp_angle(ry_aim, ry_idle, e);
            rz = rz_idle * e;
        }
    } else {
        if (mt <= 22.0f) {
            u = (mt - 16.0f) / 6.0f;
            if (u > 1.0f) {
                u = 1.0f;
            }
            e = u * (2.0f - u);
            rx = rx_aim - sgn * 28.0f * e;
            ry = ry_aim;
            rz = 0.0f;
        } else {
            f32 rx_ov;
            u = (mt - 22.0f) / 17.0f;
            if (u > 1.0f) {
                u = 1.0f;
            }
            e = u * u * (3.0f - 2.0f * u);
            rx_ov = rx_aim - sgn * 28.0f;
            rx = rx_ov + (rx_idle - rx_ov) * e;
            ry = m339_lerp_angle(ry_aim, ry_idle, e);
            rz = rz_idle * e;
        }
    }

    Hu3DModelPosSet(hammer_mp4, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(hammer_mp4, rx, ry, rz);
}

/* Drive authentic 3-bank Koopa Kid face/wave texture animation (ATB 0x80480009) */
void m339_on_koopa_tick(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 kidx;
    u32 kst_addr;
    u32 kstate;
    u32 ktimer;
    u32 was_bonked;
    u32 mdl_vaddr;
    s32 koopa_hmf;
    s16 koopa_mp4;
    s32 frame;
    s32 dnum;
    HSFDATA *hsf;

    st = N64AbiStateGet();
    if (st == NULL || !st->initialized || obj_vaddr == 0U) {
        return;
    }
    if (!m339_koopa_anim_tried) {
        m339_koopa_anim_tried = 1U;
        dnum = N64ModelDataNumQuiet((s32)0x80480009U);
        if (dnum >= 0) {
            m339_koopa_anim = HuSprAnimReadFile(dnum);
            if (m339_koopa_anim != NULL) {
                HuSprAnimLock(m339_koopa_anim);
            }
        }
    }
    if (m339_koopa_anim == NULL || m339_koopa_anim->bmp == NULL) {
        return;
    }

    kidx = n64_rd32(ctx, obj_vaddr + 0x4CU);
    if (kidx >= 16U) {
        return;
    }
    kst_addr = 0x8010A968U + kidx * 0x1CU;
    kstate = n64_rd32(ctx, kst_addr);
    ktimer = n64_rd32(ctx, kst_addr + 0x14U);
    was_bonked = n64_rd32(ctx, kst_addr + 0x18U);

    if (kstate == 0U) {
        m339_koopa_btick[kidx] = 0U;
        frame = 0;
    } else if (kstate == 1U || kstate == 2U) {
        u16 bt;
        if (kstate == 1U && m339_koopa_prev_state[kidx] != 1U) {
            m339_koopa_btick[kidx] = 0U;
        }
        bt = m339_koopa_btick[kidx];
        if (bt < 15U) {
            frame = 0;
        } else if (bt < 19U) {
            frame = 1;
        } else if (bt < 23U) {
            frame = 2;
        } else if (bt < 27U) {
            frame = 3;
        } else {
            frame = 4;
        }
        if (bt < 600U) {
            m339_koopa_btick[kidx] = (u16)(bt + 1U);
        }
    } else if (kstate == 4U) {
        frame = 5;
    } else if (kstate == 3U) {
        if (was_bonked != 0U) {
            frame = 5;
        } else if (ktimer < 4U) {
            frame = 4;
        } else if (ktimer < 8U) {
            frame = 3;
        } else if (ktimer < 12U) {
            frame = 2;
        } else if (ktimer < 16U) {
            frame = 1;
        } else {
            frame = 0;
        }
    } else {
        frame = 0;
    }
    m339_koopa_prev_state[kidx] = (u8)kstate;

    if (frame == (s32)m339_koopa_last_frame[kidx]) {
        return;
    }
    if (frame < 0 || frame >= (s32)m339_koopa_anim->bmpNum) {
        return;
    }
    mdl_vaddr = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_vaddr == 0U) {
        return;
    }
    koopa_hmf = (s32)(s16)n64_rd16s(ctx, mdl_vaddr);
    if (koopa_hmf < 0 || koopa_hmf >= N64_ABI_HMF_MAX || !st->hmfs[koopa_hmf].used) {
        return;
    }
    koopa_mp4 = st->hmfs[koopa_hmf].mp4_mdl;
    if (koopa_mp4 < 0 || koopa_mp4 >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[koopa_mp4].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->bitmap == NULL || hsf->bitmapNum <= 0) {
        return;
    }
    if (m339_koopa_anim->bmp[frame].data != NULL) {
        hsf->bitmap[0].data = m339_koopa_anim->bmp[frame].data;
        m339_koopa_last_frame[kidx] = (s8)frame;
    }
}

static const N64OvlDesc m339_desc = {
    N64_GAME_MP3,
    39,
    339,
    DATADIR_M339,
    m339_data_nums,
    M339_DATA_COUNT,
    0x801059A0U,
    0x80109EC0U,
    0x80109EC0U,
    0x8010A2B0U,
    0x8010A2B0U,
    0x8010AD60U,
    0x801059A0U,
    m339_data_img,
    1008U,
    m339_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m339_hit_done[i] = 0U;
        m339_prev_mt[i] = 0.0f;
    }
    m339_koopa_anim = NULL;
    m339_koopa_anim_tried = 0U;
    for (i = 0; i < 16; i++) {
        m339_koopa_prev_state[i] = 0U;
        m339_koopa_btick[i] = 0U;
        m339_koopa_last_frame[i] = -1;
    }
    N64DataSetup(m339_desc.data_dir, m339_desc.data_nums, m339_desc.data_count);
    if (N64RecompInit(&m339_mem, &m339_cpu, &m339_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m339_desc.game, m339_desc.ovl_id, N64_ABI_KIND_4P, m339_desc.entry_addr);
}
