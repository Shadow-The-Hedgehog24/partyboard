/* Mario Party 2 (N64, NMWE US 1.0) Main-Segment Engine ABI Table & Shims.
 *
 * Maps all verified MP2 main-segment functions (88.66% call-weighted coverage
 * across all 61 minigame overlays) and global addresses (95.78% ref-weighted
 * coverage) onto the shared n64_abi_common.c + n64lib runtime.
 *
 * Pure 7-bit ASCII C89, MWCC 1.3.2 compatible.
 */
#include "n64mg/n64_abi.h"

extern void N64Abi_omInitGroup(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupList(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupObj(N64CpuCtx *ctx);
extern void N64Abi_omOutViewEyeTgt(N64CpuCtx *ctx);
extern void N64Abi_HuPrcSleep(N64CpuCtx *ctx);
extern void N64Abi_HuPrcVSleep(N64CpuCtx *ctx);
extern void N64Abi_ModelCreateDL(N64CpuCtx *ctx);
extern void N64Abi_ModelHookAttach(N64CpuCtx *ctx);
extern void N64Abi_ModelSubObjFind(N64CpuCtx *ctx);
extern void N64Abi_MotionCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_MotionLenFromId(N64CpuCtx *ctx);
extern void N64Abi_MotionShiftTimeGet(N64CpuCtx *ctx);
extern void N64Abi_MotionOverlaySet(N64CpuCtx *ctx);
extern void N64Abi_MotionOverlayClear(N64CpuCtx *ctx);
extern void N64Abi_CamPosSetV(N64CpuCtx *ctx);
extern void N64Abi_CamMtxBuild(N64CpuCtx *ctx);
extern void N64Abi_Cam3Dto2D(N64CpuCtx *ctx);
extern void N64Abi_BGColorSet(N64CpuCtx *ctx);
extern void N64Abi_FXAllStop(N64CpuCtx *ctx);
extern void N64Abi_VecLength(N64CpuCtx *ctx);
extern void N64Abi_VecNormalize(N64CpuCtx *ctx);
extern void N64Abi_VecCross(N64CpuCtx *ctx);
extern void N64Abi_VecScale(N64CpuCtx *ctx);
extern void N64Abi_VecDist(N64CpuCtx *ctx);
extern void N64Abi_VecDot(N64CpuCtx *ctx);
extern void N64Abi_Vec2NormDot(N64CpuCtx *ctx);
extern void N64Abi_CalcTriNormalS16(N64CpuCtx *ctx);
extern void N64Abi_CalcTriPlaneY(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryInit(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryNext(N64CpuCtx *ctx);
extern void N64Abi_PlayerTickCommon(N64CpuCtx *ctx);
extern void N64Abi_EsprAlphaSet(N64CpuCtx *ctx);
extern void N64Abi_fmod(N64CpuCtx *ctx);
extern void N64Abi_sqrt(N64CpuCtx *ctx);
extern void N64Abi_cosd(N64CpuCtx *ctx);
extern void N64Abi_sincosdf(N64CpuCtx *ctx);
extern void N64Abi_strcmp(N64CpuCtx *ctx);
extern void N64Abi_guMtxIdentF(N64CpuCtx *ctx);
extern void N64Abi_guLookAt(N64CpuCtx *ctx);
extern void N64Abi_MtxTransF(N64CpuCtx *ctx);
extern void N64Abi_MtxScaleF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotRPYF(N64CpuCtx *ctx);
extern void N64Abi_CamCreateMulti(N64CpuCtx *ctx);
extern void N64Abi_HuSprParentSet(N64CpuCtx *ctx);
extern void N64Abi_HuSpr3DPosSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprGrpKill(N64CpuCtx *ctx);
extern void N64Abi_MtxInv3x3F(N64CpuCtx *ctx);
extern void N64Abi_MtxCopyF(N64CpuCtx *ctx);
extern void N64Abi_EsprColorSet(N64CpuCtx *ctx);
extern void N64Abi_EsprKill(N64CpuCtx *ctx);
extern void N64Abi_EsprReset(N64CpuCtx *ctx);
extern void N64Abi_omSetObjPrio(N64CpuCtx *ctx);
extern void N64Abi_HuSprWorkSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprWork58Set(N64CpuCtx *ctx);
extern void N64Abi_HuSprBankGet(N64CpuCtx *ctx);
extern void N64Abi_SplineEvalF(N64CpuCtx *ctx);
extern void N64Abi_guPositionF(N64CpuCtx *ctx);
extern void N64Abi_guPerspective(N64CpuCtx *ctx);
extern void N64Abi_guRotateF(N64CpuCtx *ctx);
extern void N64Abi_MtxInvAffine4x4F(N64CpuCtx *ctx);
extern void N64Abi_MtxInvCatF(N64CpuCtx *ctx);
extern void N64Abi_MtxPostTransF(N64CpuCtx *ctx);
extern void N64Abi_guTranslateFVec(N64CpuCtx *ctx);
extern void N64Abi_VecScaleAdd(N64CpuCtx *ctx);
extern void N64Abi_VecRotateYDeg(N64CpuCtx *ctx);
extern void N64Abi_EdgeCrossXZ(N64CpuCtx *ctx);
extern void N64Abi_GfxLoadTexTile(N64CpuCtx *ctx);
extern void N64Abi_StickClamp60(N64CpuCtx *ctx);
extern void N64Abi_floor(N64CpuCtx *ctx);
extern void N64Abi_asin(N64CpuCtx *ctx);
extern void N64Abi_PlayerEffectSpawn(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimAttrSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimBankSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimAlphaSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimColorSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimReset(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimKill(N64CpuCtx *ctx);
extern void N64Abi_Hu3DMotionKill(N64CpuCtx *ctx);
extern void N64Abi_HuSprAnimKill(N64CpuCtx *ctx);
extern void N64Abi_PlayerAnimAttach(N64CpuCtx *ctx);
extern void N64Abi_PlayerAnimAttachSlot(N64CpuCtx *ctx);
extern void N64Abi_FXFindChan(N64CpuCtx *ctx);
extern s32 N64GMesStatGet(void);

static const N64AbiLayout mp2AbiLayout = {
    N64_GAME_MP2,           /* game */
    N64_UCODE_F3DEX2,       /* ucode */
    0x800BF000U,            /* sys_vaddr (main .data + .bss) */
    0x00043800U,            /* sys_size  (0x800BF000..0x80102800) */
    0U,                     /* shared_vaddr (MP2 has no shared mg overlay) */
    0U,                     /* shared_size */
    0x54U,                  /* om_obj_stride (84 bytes; u8 work[4]) */
    0x4CU,                  /* om_work_off */
    0x50U,                  /* om_data_off */
    0x800CD420U,            /* om_obj_list_ptr */
    0x801011FCU,            /* om_exit_req */
    0x800CD40EU,            /* om_pause_flag */
    0x800FC834U,            /* hmf_data_ptr */
    0x01U,                  /* hmf_cam_off (u8) */
    0x18U,                  /* hmf_attr_off */
    0x1CU,                  /* hmf_pos_off */
    0x28U,                  /* hmf_rot_off */
    0x34U,                  /* hmf_scale_off */
    0x40U,                  /* hmf_mottime_off */
    0x44U,                  /* hmf_motspeed_off */
    0x64U,                  /* hmf_ptr_off */
    0x800FD2C0U,            /* gw_player_addr (stride 0x34) */
    0x34U,                  /* gw_player_stride */
    0x00U,                  /* gw_group_off */
    0x01U,                  /* gw_diff_off */
    0x03U,                  /* gw_pad_off */
    0x04U,                  /* gw_chr_off */
    0x06U,                  /* gw_stat_off */
    2U,                     /* gw_stat_size (u16) */
    0x08U,                  /* gw_coin_off (board coins; +0x0A is minigame coin_mg) */
    0x0CU,                  /* gw_bonus_off */
    0x800F93A8U,            /* gw_system_addr */
    0x800F9D24U,            /* pad_btn */
    0x8010163CU,            /* pad_btn_down */
    0x800F8700U,            /* pad_btn_up */
    0x800FD410U,            /* pad_btn_old */
    0x800FC9BEU,            /* pad_btn_repeat */
    0x800FD468U,            /* pad_btn_dstk */
    0x800F870CU,            /* pad_stk_x */
    0x800FDC94U,            /* pad_stk_y */
    0x800FD868U,            /* pad_connected */
    0x8010274CU,            /* cam_center */
    0x800FD474U,            /* cam_rot */
    0x800FA610U,            /* cam_zoom */
    0x801013B0U,            /* cam_center_m */
    0x80102770U,            /* cam_rot_m */
    0x800F94A8U,            /* cam_zoom_m */
    0x800C9B80U,            /* cam_tbl_ptr_addr (gCamTblPtr) */
    0x2B8U,                 /* cam_stride */
    0x0CU,                  /* cam_eye_off */
    0x18U,                  /* cam_tgt_off */
    0x24U,                  /* cam_up_off */
    0x4CU,                  /* cam_fov_off */
    0xF8U,                  /* cam_mtx_off (LookAt Mtx; Proj Mtx at +0xB8) */
    0x800FDBCCU,            /* gfx_pos_addr */
    0x800FDBCAU,            /* gfx_active_addr */
    0x800F93FCU,            /* espr_slots_ptr */
    0x800FFFD8U,            /* player_objs_addr */
    0U,                     /* player_cnt_addr (all MP2 overlays increment 0x800FC87A themselves) */
    0U,                     /* player_flags_addr (0x800F8FE0 is stage_cnt) */
    0U,                     /* player_pause_addr (0x800FA606 is hazard_cnt) */
    0x0002,                 /* char_dir_min (MP2 MainFS character folders) */
    0x0007                  /* char_dir_max (6 characters: Mario..DK) */
};

const N64AbiLayout *Mp2AbiLayoutGet(void)
{
    return &mp2AbiLayout;
}

static s16 mp2_bg_espr = -1;
static s32 mp2_bg_is_scroll = 0;

void Mp2AbiInit(N64AbiState *st)
{
    static const u32 mp2CharTable[6][6] = {
        { 0x00020000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00010000U }, /* Mario */
        { 0x00030000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00020000U }, /* Luigi */
        { 0x00070000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00030000U }, /* Peach */
        { 0x00040000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00040000U }, /* Yoshi */
        { 0x00050000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00050000U }, /* Wario */
        { 0x00060000U, 0x000000D3U, 0x000000D1U, 0x000000D2U, 0x3F800000U, 0x00060000U }  /* DK */
    };
    static const u16 mp2ItemPool[5] = { 0U, 1U, 3U, 5U, 7U };
    static const u16 mp2ItemWeights[5] = { 25U, 25U, 20U, 15U, 15U };
    static const u32 mp2NpcModels[16] = {
        0x00020000U, 0x00030000U, 0x00070000U, 0x00040000U,
        0x00050000U, 0x00060000U, 0x0008003BU, 0x000800A6U,
        0x000800A6U, 0x000800A6U, 0x000800A6U, 0x000800A6U,
        0x000800A6U, 0x000800A6U, 0x000A020DU, 0x000800A6U
    };
    N64CpuCtx *cpu;
    u32 i;
    u32 j;

    mp2_bg_espr = -1;
    mp2_bg_is_scroll = 0;
    if (st == NULL || st->cpu == NULL) {
        return;
    }
    cpu = st->cpu;
    /* Initialize MP2 main-segment character table (0x800CD43C, stride 24) */
    for (i = 0U; i < 6U; i++) {
        for (j = 0U; j < 6U; j++) {
            n64_wr32(cpu, 0x800CD43CU + (i * 24U) + (j * 4U), mp2CharTable[i][j]);
        }
    }
    /* Initialize MP2 item minigame pool (0x800CAFD8) & selection weights (0x800CAFE4) */
    for (i = 0U; i < 5U; i++) {
        n64_wr16(cpu, 0x800CAFD8U + i * 2U, mp2ItemPool[i]);
        n64_wr16(cpu, 0x800CAFE4U + i * 2U, mp2ItemWeights[i]);
    }
    /* Initialize MP2 board NPC model table (0x800CB160, stride 16) for duel minigames */
    for (i = 0U; i < 16U; i++) {
        n64_wr32(cpu, 0x800CB160U + i * 16U, mp2NpcModels[i]);
    }
    /* Initialize MP2 framebuffer count (0x800FDBCA=2) & active buffer index (0x800FDBE0=0)
     * Required by m201/m202 custom 3D billboard/reel DL builders (fn_8010EBE8, fn_80107D68) */
    n64_wr8(cpu, 0x800FDBCAU, 2U);
    n64_wr8(cpu, 0x800FDBE0U, 0U);
    /* Initialize MP2 default player physics constants (0x800BF79C..0x800BF7DC) */
    n64_wr32(cpu, 0x800BF79CU, 0x41700000U); /* 15.0f */
    n64_wr32(cpu, 0x800BF7A0U, 0x3F000000U); /* 0.5f */
    n64_wr32(cpu, 0x800BF7A4U, 0x3FB9999AU); /* 1.45f */
    n64_wr32(cpu, 0x800BF7A8U, 0x3E19999AU); /* 0.15f */
    n64_wr32(cpu, 0x800BF7ACU, 0x40E00000U); /* 7.0f */
    n64_wr32(cpu, 0x800BF7B0U, 0x41F00000U); /* 30.0f */
    n64_wr32(cpu, 0x800BF7B4U, 0x42700000U); /* 60.0f */
    n64_wr32(cpu, 0x800BF7B8U, 0x41A00000U); /* 20.0f */
    n64_wr32(cpu, 0x800BF7BCU, 0x40555555U); /* 3.333333f */
    n64_wr32(cpu, 0x800BF7C0U, 0x41900000U); /* 18.0f */
    n64_wr32(cpu, 0x800BF7C4U, 0x41580000U); /* 13.5f */
    n64_wr32(cpu, 0x800BF7C8U, 0x41100000U); /* 9.0f */
    n64_wr32(cpu, 0x800BF7CCU, 0x40900000U); /* 4.5f */
    n64_wr32(cpu, 0x800BF7D0U, 0x00000000U); /* 0.0f */
    n64_wr32(cpu, 0x800BF7D4U, 0x3FD9999AU); /* 1.7f */
    n64_wr32(cpu, 0x800BF7D8U, 0x3F000000U); /* 0.5f */
    n64_wr32(cpu, 0x800BF7DCU, 0x3E16872BU); /* 0.147f */
    n64_wr32(cpu, 0x800CA02CU, 0x3F800000U); /* HmfFrameScale = 1.0f */
    if (st->ovl_id == 55) {
        /* m255 Tile Driver: randomize target picture (0=Goomba, 1=Koopa, 2=Boo) */
        n64_wr8(cpu, 0x800FA656U, (u32)((u16)N64Rand16() % 3U));
    }
}

static void mp2_player_work_set(N64CpuCtx *ctx, u32 field_off)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
        if (data_ptr != 0U) {
            n64_wr32(ctx, data_ptr + field_off, ctx->r[5]);
        }
    }
}

static void mp2_player_flag_or(N64CpuCtx *ctx, u16 bit)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | bit));
        }
    }
}

/* 0x8000BEF8: Mp2PlayerColFlagSet(obj, u8 mask, f32 param) */
static void mp2_player_col_flag_set(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    u32 mask = ctx->r[5] & 0xFFU;

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | mask));
            if ((mask & 0x02U) != 0U) {
                n64_wr32(ctx, data_ptr + 0x14U, ctx->r[6]);
            }
        }
    }
}

/* 0x8000E0C0: Mp2PlayerCallbackSet(PlayerWork *work, s32 idx, void *fn) */
static void mp2_player_cb_set(N64CpuCtx *ctx)
{
    u32 work_vaddr = ctx->r[4];
    s32 idx = (s32)ctx->r[5];
    u32 fn_vaddr = ctx->r[6];

    if (work_vaddr != 0U && idx >= 0 && idx < 0x15) {
        n64_wr32(ctx, work_vaddr + 0x104U + (u32)(idx * 4), fn_vaddr);
    }
}

/* 0x80018FF0: Mp2PlayerMotIdGet(obj) -> work->0xDA & 0x3FFF */
static u32 mp2_player_mot_id_get(N64CpuCtx *ctx, u32 obj_vaddr)
{
    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
        if (data_ptr != 0U) {
            return n64_rd16u(ctx, data_ptr + 0xDAU) & 0x3FFFU;
        }
    }
    return 0U;
}

/* 0x80019000: Mp2PlayerMotFlagUpdate(obj) -> updates work->0x5C motion bitmask */
static void mp2_player_mot_flag_update(N64CpuCtx *ctx)
{
    static const u32 mot_bits[38] = {
        0x00002U, 0x00004U, 0x00004U, 0x00004U, 0x00004U,
        0x00040U, 0x00020U, 0x00100U, 0x00200U, 0x00400U,
        0x00800U, 0x00002U, 0x00400U, 0x01000U, 0x01000U,
        0x01000U, 0x20000U, 0x02000U, 0x08000U, 0x08000U,
        0x00080U, 0x10000U, 0x00000U, 0x00800U, 0x00002U,
        0x00008U, 0x00010U, 0x00008U, 0x08000U, 0x00400U,
        0x08000U, 0x08000U, 0x04000U, 0x08000U, 0x08000U,
        0x40000U, 0x80000U, 0x08000U
    };
    u32 obj_vaddr = ctx->r[4];
    u32 data_ptr;
    u32 mid;
    u32 mask;

    if (obj_vaddr == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
    if (data_ptr == 0U || n64_rd16u(ctx, data_ptr + 0xD0U) == 0xFFFFU) {
        ctx->r[2] = 1U;
        return;
    }
    mid = mp2_player_mot_id_get(ctx, obj_vaddr);
    mask = (mid < 38U) ? mot_bits[mid] : 0U;
    n64_wr32(ctx, data_ptr + 0x5CU, mask);
    ctx->r[2] = mask;
}

/* 0x800696E4: Mp2GMesFinishWaitCheck() -> 1 while waiting/active, 0 when timer expired */
static void mp2_gmes_finish_check(N64CpuCtx *ctx)
{
    s32 gstat;
    s16 timer;

    if ((s8)n64_rd8s(ctx, 0x800FDC9CU) != 0) {
        ctx->r[2] = 1U;
        return;
    }
    if (n64_rd16u(ctx, 0x801011FCU) != 0U) {
        ctx->r[2] = 1U;
        return;
    }
    gstat = N64GMesStatGet();
    if (gstat != 0 && (gstat & 2) == 0) {
        ctx->r[2] = 1U;
        return;
    }
    {
        u32 saved_r4 = ctx->r[4];
        ctx->r[4] = 0x0CU;
        N64Abi_GwFlagCheck(ctx);
        ctx->r[4] = saved_r4;
        if (ctx->r[2] != 0U) {
            ctx->r[2] = 0U;
            return;
        }
    }
    timer = (s16)(n64_rd16s(ctx, 0x800F9508U) - 1);
    n64_wr16(ctx, 0x800F9508U, (u16)timer);
    ctx->r[2] = (timer >= 0) ? 1U : 0U;
}

/* 0x80059FD0: Mp2PlayerRankGet(s32 playerIdx) -> 0..3 rank by stars*1000 + coins */
static void mp2_player_rank_get(N64CpuCtx *ctx)
{
    s32 target = (s32)ctx->r[4];
    s32 scores[4];
    s32 i;
    s32 rank = 0;

    for (i = 0; i < 4; i++) {
        u32 base = 0x800FD2C0U + (u32)i * 0x34U;
        s32 stars = (s32)(s16)n64_rd16s(ctx, base + 0x0EU);
        s32 coins = (s32)(s16)n64_rd16s(ctx, base + 0x08U);
        scores[i] = stars * 1000 + coins;
    }
    if (target < 0 || target >= 4) {
        ctx->r[2] = 0U;
        return;
    }
    for (i = 0; i < 4; i++) {
        if (i != target && scores[target] < scores[i]) {
            rank++;
        }
    }
    ctx->r[2] = (u32)rank;
}

static f32 mp2_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void mp2_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

/* 0x8000CDC8: Mp2PlayerStickAvg(obj, s16 sx, s16 sy) -> 6-sample ring buffer at work+0x74 */
static void mp2_player_stick_avg(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    s32 sx = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 sy = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    u32 work_vaddr;
    u32 idx;
    s32 sum_x = 0;
    s32 sum_y = 0;
    u32 i;

    if (obj_vaddr == 0U) {
        ctx->r[2] = (((u32)(u16)(s16)sx) << 16) | ((u32)(u16)(s16)sy);
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x50U);
    if (work_vaddr == 0U) {
        ctx->r[2] = (((u32)(u16)(s16)sx) << 16) | ((u32)(u16)(s16)sy);
        return;
    }
    idx = n64_rd8u(ctx, work_vaddr + 0x58U);
    if (idx >= 6U) {
        idx = 0U;
    }
    n64_wr32(ctx, work_vaddr + 0x74U + idx * 4U,
        (((u32)(u16)(s16)sx) << 16) | ((u32)(u16)(s16)sy));
    idx++;
    if (idx >= 6U) {
        idx = 0U;
    }
    n64_wr8(ctx, work_vaddr + 0x58U, idx);
    for (i = 0U; i < 6U; i++) {
        sum_x += (s32)(s16)n64_rd16s(ctx, work_vaddr + 0x74U + i * 4U);
        sum_y += (s32)(s16)n64_rd16s(ctx, work_vaddr + 0x76U + i * 4U);
    }
    sum_x = (s32)(s16)(sum_x / 6);
    sum_y = (s32)(s16)(sum_y / 6);
    ctx->r[2] = (((u32)(u16)(s16)sum_x) << 16) | ((u32)(u16)(s16)sum_y);
}

/* 0x8000DC10: Mp2ColBoundsCheckXZ(Vec *pos, PlayerWork *work) -> 1 if inside */
static void mp2_col_bounds_check_xz(N64CpuCtx *ctx)
{
    u32 pos = ctx->r[4];
    u32 work = ctx->r[5];
    u16 fl;
    f32 x, z;

    if (pos == 0U || work == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    fl = (u16)n64_rd16u(ctx, work + 0x06U);
    if ((fl & 0x0050U) == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    x = mp2_rd_f32(ctx, pos + 0U);
    z = mp2_rd_f32(ctx, pos + 8U);
    if ((fl & 0x0010U) != 0U) {
        if (x >= mp2_rd_f32(ctx, work + 0xA0U) && x <= mp2_rd_f32(ctx, work + 0xA8U) &&
            z >= mp2_rd_f32(ctx, work + 0xA4U) && z <= mp2_rd_f32(ctx, work + 0xACU)) {
            ctx->r[2] = 1U;
        } else {
            ctx->r[2] = 0U;
        }
    } else {
        f32 r = (f32)sqrt((double)(x * x + z * z));
        ctx->r[2] = (r <= mp2_rd_f32(ctx, work + 0x9CU)) ? 1U : 0U;
    }
}

/* 0x8001F4AC: Mp2HmfStrHash(const char *s) -> s16 sum(i * s[i-1]), i < 28 */
static void mp2_hmf_str_hash(N64CpuCtx *ctx)
{
    u32 s = ctx->r[4];
    s32 i = 1;
    s32 sum = 0;

    if (s != 0U) {
        while (i < 28) {
            u32 ch = n64_rd8u(ctx, s);
            if (ch == 0U) {
                break;
            }
            sum += i * (s32)ch;
            s++;
            i++;
        }
    }
    ctx->r[2] = (u32)(s32)(s16)sum;
}

/* 0x80019CA4: Mp2PlayerMotionSetEx(obj, u16 motSlot) -> 1 on success, 0 if locked/invalid */
static void mp2_player_mot_set_ex(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 mot_slot = ctx->r[5] & 0xFFFFU;
    u32 work, mot_arr;

    if (obj == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    if (work == 0U || n64_rd8u(ctx, work + 0x52U) != 0U) {
        ctx->r[2] = 0U;
        return;
    }
    mot_arr = n64_rd32(ctx, obj + 0x48U);
    if (mot_arr != 0U && n64_rd16u(ctx, mot_arr + mot_slot * 2U) == 0xFFFFU) {
        ctx->r[2] = 0U;
        return;
    }
    N64Abi_PlayerMotionSet(ctx);
    n64_wr16(ctx, work + 0xD0U, 0U);
    n64_wr16(ctx, work + 0xD2U, 1U);
    n64_wr16(ctx, work + 0xD6U, 1U);
    ctx->r[2] = 1U;
}

/* 0x8005DC3C: GwPlayerPtrGet(s32 idx) -> 0x800FD2C0 + idx*0x34 */
static u32 mp2_gw_player_ptr(N64CpuCtx *ctx, s32 idx)
{
    if (idx < 0) {
        idx = (s32)(s16)n64_rd16s(ctx, 0x800F93C6U);
    }
    if (idx < 0 || idx >= 4) {
        idx = 0;
    }
    return 0x800FD2C0U + (u32)idx * 0x34U;
}

/* 0x8005DCC8: GwPlayerCoinAdd(s32 idx, s32 delta) */
static void mp2_gw_coin_add(N64CpuCtx *ctx)
{
    u32 p = mp2_gw_player_ptr(ctx, (s32)ctx->r[4]);
    s32 coins = (s32)(s16)n64_rd16s(ctx, p + 0x08U) + (s32)ctx->r[5];
    s32 max_c;

    if (coins >= 1000) {
        coins = 999;
    }
    if (coins < 0) {
        coins = 0;
    }
    n64_wr16(ctx, p + 0x08U, (u16)(s16)coins);
    max_c = (s32)(s16)n64_rd16s(ctx, p + 0x2AU);
    if (coins >= max_c) {
        n64_wr16(ctx, p + 0x2AU, (u16)(s16)coins);
    }
}

/* 0x8005DD38: GwPlayerCoinCheck(s32 idx, s32 amt) -> 1 if coins >= amt */
static void mp2_gw_coin_check(N64CpuCtx *ctx)
{
    u32 p = mp2_gw_player_ptr(ctx, (s32)ctx->r[4]);
    s32 coins = (s32)(s16)n64_rd16s(ctx, p + 0x08U);

    ctx->r[2] = (coins >= (s32)ctx->r[5]) ? 1U : 0U;
}

/* 0x80042BE0: VecDirToYawDeg(Vec *v) -> f32 [0,360) or -1.0f */
static f32 mp2_vec_dir_to_yaw_f(f32 vx, f32 vz)
{
    f32 ang;

    if (vx == 0.0f && vz == 0.0f) {
        return -1.0f;
    }
    if (vx == 0.0f) {
        return (vz > 0.0f) ? 0.0f : 180.0f;
    }
    if (vz == 0.0f) {
        return (vx > 0.0f) ? 90.0f : 270.0f;
    }
    ang = 90.0f - N64Atan2d(vz, vx);
    if (vz >= 0.0f && ang < 0.0f) {
        ang += 360.0f;
    }
    return ang;
}

/* 0x80042D38: VecNormalizeSafeZ(Vec *v) */
static void mp2_vec_norm_safe_z(N64CpuCtx *ctx, u32 v_addr)
{
    f32 x, y, z, len;

    if (v_addr == 0U) {
        return;
    }
    x = mp2_rd_f32(ctx, v_addr + 0U);
    y = mp2_rd_f32(ctx, v_addr + 4U);
    z = mp2_rd_f32(ctx, v_addr + 8U);
    if (x == 0.0f && y == 0.0f && z == 0.0f) {
        z = 1.0f;
    }
    len = (f32)sqrt((double)(x * x + y * y + z * z));
    if (len > 0.00001f) {
        x /= len;
        y /= len;
        z /= len;
    }
    mp2_wr_f32(ctx, v_addr + 0U, x);
    mp2_wr_f32(ctx, v_addr + 4U, y);
    mp2_wr_f32(ctx, v_addr + 8U, z);
}

/* 0x80056658: VecDirNormalized(Vec *from, Vec *to, Vec *out) */
static void mp2_vec_dir_norm(N64CpuCtx *ctx, u32 from_addr, u32 to_addr, u32 out_addr)
{
    f32 dx, dy, dz;

    if (from_addr == 0U || to_addr == 0U || out_addr == 0U) {
        return;
    }
    dx = mp2_rd_f32(ctx, to_addr + 0U) - mp2_rd_f32(ctx, from_addr + 0U);
    dy = mp2_rd_f32(ctx, to_addr + 4U) - mp2_rd_f32(ctx, from_addr + 4U);
    dz = mp2_rd_f32(ctx, to_addr + 8U) - mp2_rd_f32(ctx, from_addr + 8U);
    mp2_wr_f32(ctx, out_addr + 0U, dx);
    mp2_wr_f32(ctx, out_addr + 4U, dy);
    mp2_wr_f32(ctx, out_addr + 8U, dz);
    mp2_vec_norm_safe_z(ctx, out_addr);
}

/* 0x8005A5E8 / 0x8005A624: ActorMoveToward(actor, target, speed, dirOut) -> 1 when reached */
static u32 mp2_actor_move_toward(N64CpuCtx *ctx, u32 actor, u32 target, f32 speed, u32 dir_out)
{
    f32 px, py, pz, tx, ty, tz, dx, dy, dz, dist;

    if (actor == 0U || target == 0U) {
        return 1U;
    }
    px = mp2_rd_f32(ctx, actor + 0x0CU);
    py = mp2_rd_f32(ctx, actor + 0x10U);
    pz = mp2_rd_f32(ctx, actor + 0x14U);
    tx = mp2_rd_f32(ctx, target + 0x00U);
    ty = mp2_rd_f32(ctx, target + 0x04U);
    tz = mp2_rd_f32(ctx, target + 0x08U);
    dx = tx - px;
    dy = ty - py;
    dz = tz - pz;
    dist = (f32)sqrt((double)(dx * dx + dy * dy + dz * dz));
    if (dist == 0.0f) {
        return 1U;
    }
    if (dir_out != 0U) {
        mp2_vec_dir_norm(ctx, actor + 0x0CU, target, dir_out);
    }
    if (speed > dist) {
        mp2_wr_f32(ctx, actor + 0x0CU, tx);
        mp2_wr_f32(ctx, actor + 0x10U, ty);
        mp2_wr_f32(ctx, actor + 0x14U, tz);
        return 1U;
    }
    if (dir_out != 0U) {
        mp2_wr_f32(ctx, actor + 0x0CU, px + speed * mp2_rd_f32(ctx, dir_out + 0U));
        mp2_wr_f32(ctx, actor + 0x10U, py + speed * mp2_rd_f32(ctx, dir_out + 4U));
        mp2_wr_f32(ctx, actor + 0x14U, pz + speed * mp2_rd_f32(ctx, dir_out + 8U));
    }
    return 0U;
}

/* 0x8005A718: PathCtrlCreate(actor, f32 speed, u16 count, Vec *waypoints) -> PathCtrl* */
static void mp2_path_create(N64CpuCtx *ctx)
{
    u32 p = N64HeapAlloc(ctx->mem, 0x10U, 0x50415448U);

    if (p != 0U) {
        n64_wr32(ctx, p + 0x00U, ctx->r[4]);
        n64_wr16(ctx, p + 0x04U, ctx->r[6] & 0xFFFFU);
        n64_wr16(ctx, p + 0x06U, 0U);
        n64_wr32(ctx, p + 0x08U, ctx->r[5]);
        n64_wr32(ctx, p + 0x0CU, ctx->r[7]);
    }
    ctx->r[2] = p;
}

/* 0x8005A778: PathCtrlStep(PathCtrl *p) -> 1 when waypoint reached */
static void mp2_path_step(N64CpuCtx *ctx)
{
    u32 p = ctx->r[4];
    u16 idx, cnt;
    u32 actor, wps;
    f32 speed;

    if (p == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    idx = (u16)n64_rd16u(ctx, p + 0x06U);
    cnt = (u16)n64_rd16u(ctx, p + 0x04U);
    actor = n64_rd32(ctx, p + 0x00U);
    wps = n64_rd32(ctx, p + 0x0CU);
    speed = mp2_rd_f32(ctx, p + 0x08U);
    if (wps == 0U || actor == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    if (mp2_actor_move_toward(ctx, actor, wps + (u32)idx * 12U, speed, actor + 0x18U) == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    if ((u16)(idx + 1U) < cnt) {
        n64_wr16(ctx, p + 0x06U, (u16)(idx + 1U));
    } else {
        n64_wr16(ctx, p + 0x06U, idx);
    }
    ctx->r[2] = 1U;
}

/* 0x8005A7E8: ActorTurnToward(actor, Vec *target, f32 stepDeg) -> 1 when facing target */
static void mp2_actor_turn_toward(N64CpuCtx *ctx)
{
    u32 actor = ctx->r[4];
    u32 target = ctx->r[5];
    N64F32Bits sb;
    f32 step, dx, dy, dz, len, tgt_yaw, cur_yaw, diff;

    sb.u = ctx->r[6];
    step = sb.s;
    if (actor == 0U || target == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    dx = mp2_rd_f32(ctx, target + 0U) - mp2_rd_f32(ctx, actor + 0x0CU);
    dy = mp2_rd_f32(ctx, target + 4U) - mp2_rd_f32(ctx, actor + 0x10U);
    dz = mp2_rd_f32(ctx, target + 8U) - mp2_rd_f32(ctx, actor + 0x14U);
    if (dx == 0.0f && dy == 0.0f && dz == 0.0f) {
        dz = 1.0f;
    }
    len = (f32)sqrt((double)(dx * dx + dy * dy + dz * dz));
    if (len > 0.00001f) {
        dx /= len;
        dy /= len;
        dz /= len;
    }
    tgt_yaw = mp2_vec_dir_to_yaw_f(dx, dz);
    cur_yaw = mp2_vec_dir_to_yaw_f(mp2_rd_f32(ctx, actor + 0x18U), mp2_rd_f32(ctx, actor + 0x20U));
    diff = tgt_yaw - cur_yaw;
    if ((f32)fabs((double)diff) <= step) {
        cur_yaw = tgt_yaw;
    } else {
        if (diff < 0.0f) {
            diff += 360.0f;
        }
        if (diff < 180.0f) {
            cur_yaw += (step < diff) ? step : diff;
        } else {
            f32 rem = 360.0f - diff;
            cur_yaw -= (step < rem) ? step : rem;
        }
    }
    mp2_wr_f32(ctx, actor + 0x18U, N64Sind(cur_yaw));
    mp2_wr_f32(ctx, actor + 0x1CU, dy);
    mp2_wr_f32(ctx, actor + 0x20U, N64Cosd(cur_yaw));
    ctx->r[2] = (cur_yaw == tgt_yaw) ? 1U : 0U;
}

/* 0x80044530: Mp2BoardActorMotShift(actor, s16 idx, s16 start, s16 shift, s16 attr) */
static void mp2_board_actor_mot_shift(N64CpuCtx *ctx)
{
    u32 actor = ctx->r[4];
    s16 idx = (s16)(ctx->r[5] & 0xFFFFU);
    u32 om_obj, mdl_arr, mot_arr;
    u16 mot_id;
    u32 saved_r4, saved_r5, saved_r6, saved_r7, saved_s4;

    if (actor == 0U) {
        return;
    }
    om_obj = n64_rd32(ctx, actor + 0x3CU);
    if (om_obj == 0U) {
        return;
    }
    if (idx == -1) {
        mot_id = (u16)n64_rd16u(ctx, actor + 0x44U);
    } else {
        mot_arr = n64_rd32(ctx, om_obj + 0x48U);
        if (mot_arr == 0U) {
            return;
        }
        mot_id = (u16)n64_rd16u(ctx, mot_arr + (u32)(s32)idx * 2U);
    }
    n64_wr16(ctx, actor + 0x46U, (u16)idx);
    mdl_arr = n64_rd32(ctx, om_obj + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    saved_s4 = n64_rd32(ctx, ctx->r[29] + 0x10U);

    ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdl_arr);
    ctx->r[5] = (u32)(s32)(s16)mot_id;
    ctx->r[6] = (u32)(s32)(s16)(saved_r6 & 0xFFFFU);
    ctx->r[7] = (u32)(s32)(s16)(saved_r7 & 0xFFFFU);
    n64_wr32(ctx, ctx->r[29] + 0x10U, (u32)(s32)(s16)(saved_s4 & 0xFFFFU));
    N64Abi_MotionShiftSet(ctx);

    n64_wr32(ctx, ctx->r[29] + 0x10U, saved_s4);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x80044494: Mp2BoardActorMotSet(actor, s16 idx, s16 attr) */
static void mp2_board_actor_mot_set(N64CpuCtx *ctx)
{
    u32 actor = ctx->r[4];
    s16 idx = (s16)(ctx->r[5] & 0xFFFFU);
    s16 attr = (s16)(ctx->r[6] & 0xFFFFU);
    u32 om_obj, mdl_arr, mot_arr;
    u16 mot_id;
    u32 saved_r4, saved_r5, saved_r6;

    if (actor == 0U) {
        return;
    }
    om_obj = n64_rd32(ctx, actor + 0x3CU);
    if (om_obj == 0U) {
        return;
    }
    if (idx == -1) {
        mot_id = (u16)n64_rd16u(ctx, actor + 0x44U);
    } else {
        mot_arr = n64_rd32(ctx, om_obj + 0x48U);
        if (mot_arr == 0U) {
            return;
        }
        mot_id = (u16)n64_rd16u(ctx, mot_arr + (u32)(s32)idx * 2U);
    }
    n64_wr16(ctx, actor + 0x46U, (u16)idx);
    mdl_arr = n64_rd32(ctx, om_obj + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];

    ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdl_arr);
    ctx->r[5] = (u32)(s32)(s16)mot_id;
    N64Abi_MotionSet(ctx);

    ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdl_arr);
    ctx->r[5] = 0xFFFFFFFFU;
    ctx->r[6] = (u32)(s32)attr;
    N64Abi_MotionAttrSet(ctx);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80059400: Mp2CleanupBoardObjs - deletes up to 16 omObjs at 0x800FDCD8+i*12+8 */
static void mp2_cleanup_board_objs(N64CpuCtx *ctx)
{
    u32 saved_r4 = ctx->r[4];
    u32 i;

    for (i = 0U; i < 16U; i++) {
        u32 slot = 0x800FDCD8U + i * 12U + 8U;
        u32 obj = n64_rd32(ctx, slot);
        if (obj != 0U) {
            ctx->r[4] = obj;
            N64Abi_omDelObj(ctx);
            n64_wr32(ctx, slot, 0U);
        }
    }
    ctx->r[4] = saved_r4;
}

/* 0x8002CD78 / 0x8002CDB4: Hu3DModelColorBytesSet(mdl, r, g, b, a) */
static void mp2_hmf_rgba_set(N64CpuCtx *ctx, u32 byte_off)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
    u8 a = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);

    if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x64U);
        if (ptr != 0U) {
            n64_wr8(ctx, ptr + byte_off + 0U, ctx->r[5] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 1U, ctx->r[6] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 2U, ctx->r[7] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 3U, a);
        }
    }
}

/* 0x8002CDF0: Hu3DModelColorAndHalfAmbSet(mdl, r, g, b, a) */
static void mp2_hmf_rgba_half_set(N64CpuCtx *ctx)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
    u8 r = (u8)(ctx->r[5] & 0xFFU);
    u8 g = (u8)(ctx->r[6] & 0xFFU);
    u8 b = (u8)(ctx->r[7] & 0xFFU);
    u8 a = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);

    if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x64U);
        if (ptr != 0U) {
            n64_wr8(ctx, ptr + 2U, r);
            n64_wr8(ctx, ptr + 3U, g);
            n64_wr8(ctx, ptr + 4U, b);
            n64_wr8(ctx, ptr + 5U, a);
            n64_wr8(ctx, ptr + 6U, (u8)(r >> 1));
            n64_wr8(ctx, ptr + 7U, (u8)(g >> 1));
            n64_wr8(ctx, ptr + 8U, (u8)(b >> 1));
            n64_wr8(ctx, ptr + 9U, a);
        }
    }
}

/* 0x80025718: Mp2CharFaceMotGet(s16 chr, s16 faceIdx, s16 mode) -> dataNum */
static void mp2_char_face_mot_get(N64CpuCtx *ctx)
{
    static const s16 chr_dir[6] = { 2, 3, 7, 4, 5, 6 };
    static const s16 face_id[16] = {
        222, 223, 223, -1, 224, 224, -1, 225,
        225,  -1, 226, 226, -1, 227, 227, -1
    };
    s32 chr = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 face = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 mode = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    s32 idx = mode * 3 + face;
    u32 hi = (chr >= 0 && chr < 6) ? ((u32)(u16)chr_dir[chr] << 16) : 0x00020000U;
    u32 lo = (idx >= 0 && idx < 16) ? (u32)(u16)face_id[idx] : 0xFFFFU;

    ctx->r[2] = hi | lo;
}

/* 0x80019E04: Mp2PlayerMotionSwap(obj, s16 idx1, s16 idx2) */
static void mp2_player_mot_swap(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    s32 i1 = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 i2 = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    u32 mot_arr, wp, tbl;

    if (obj == 0U || i1 < 0 || i2 < 0) {
        return;
    }
    mot_arr = n64_rd32(ctx, obj + 0x48U);
    if (mot_arr != 0U) {
        u16 m1 = (u16)n64_rd16u(ctx, mot_arr + (u32)i1 * 2U);
        u16 m2 = (u16)n64_rd16u(ctx, mot_arr + (u32)i2 * 2U);
        n64_wr16(ctx, mot_arr + (u32)i1 * 2U, m2);
        n64_wr16(ctx, mot_arr + (u32)i2 * 2U, m1);
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    if (wp != 0U) {
        tbl = n64_rd32(ctx, wp + 0xE8U);
        if (tbl != 0U) {
            u32 p1 = tbl + (u32)i1 * 12U;
            u32 p2 = tbl + (u32)i2 * 12U;
            u32 w0 = n64_rd32(ctx, p1);
            u16 w1 = (u16)n64_rd16u(ctx, p1 + 4U);
            n64_wr32(ctx, p1, n64_rd32(ctx, p2));
            n64_wr16(ctx, p1 + 4U, n64_rd16u(ctx, p2 + 4U));
            n64_wr32(ctx, p2, w0);
            n64_wr16(ctx, p2 + 4U, w1);
        }
    }
    N64Abi_PlayerMotionSwap(obj, i1, i2);
}

/* 0x8000BDC4: Mp2PlayerSubModelAttach(obj, u8 slot, u32 dataNum, a3, f32 param) */
static void mp2_player_submodel_attach(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 slot = ctx->r[5] & 0xFFU;
    u32 data_num = ctx->r[6];
    u32 mdl_arr;
    u32 saved_r4, saved_r5;

    if (obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (mdl_arr == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    ctx->r[4] = data_num;
    ctx->r[5] = 0x289U | 4U; /* DISP_OFF: hidden LOD submodel aliases char mp4_mdl without Hu3DModelLink */
    N64Abi_ModelCreateFile(ctx);
    n64_wr16(ctx, mdl_arr + slot * 2U, ctx->r[2] & 0xFFFFU);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
}

/* 0x8000C2A0: Mp2PlayerAnimAttach(obj, u8 slot, u32 dataNum, a3, a4) */
static void mp2_player_anim_attach(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 slot = ctx->r[5] & 0xFFU;

    if (obj != 0U) {
        u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
        u32 wp = n64_rd32(ctx, obj + 0x50U);
        if (mdl_arr != 0U) {
            n64_wr16(ctx, mdl_arr + slot * 2U, 0xFFFFU);
        }
        if (wp != 0U) {
            n64_wr8(ctx, wp + 0x21U + slot, 0U);
        }
    }
    ctx->r[2] = 0U;
}

/* 0x8004344C: Mp2BoardActorAlloc() -> actor (0x48 bytes) */
static u32 mp2_board_actor_alloc_raw(N64CpuCtx *ctx)
{
    u32 actor = N64HeapAlloc(ctx->mem, 0x48U, 0x41435452U);
    u32 head;

    if (actor == 0U) {
        return 0U;
    }
    head = n64_rd32(ctx, 0x800DF3A0U);
    n64_wr32(ctx, actor + 0x00U, head);
    n64_wr32(ctx, 0x800DF3A0U, actor);
    n64_wr16(ctx, 0x800DF3A4U, (u16)(n64_rd16u(ctx, 0x800DF3A4U) + 1U));
    n64_wr16(ctx, actor + 0x0AU, 8U);
    mp2_wr_f32(ctx, actor + 0x0CU, 0.0f);
    mp2_wr_f32(ctx, actor + 0x10U, 0.0f);
    mp2_wr_f32(ctx, actor + 0x14U, 0.0f);
    mp2_wr_f32(ctx, actor + 0x18U, 0.0f);
    mp2_wr_f32(ctx, actor + 0x1CU, 0.0f);
    mp2_wr_f32(ctx, actor + 0x20U, 1.0f);
    mp2_wr_f32(ctx, actor + 0x24U, 1.0f);
    mp2_wr_f32(ctx, actor + 0x28U, 1.0f);
    mp2_wr_f32(ctx, actor + 0x2CU, 1.0f);
    n64_wr16(ctx, actor + 0x44U, 0xFFFFU);
    n64_wr16(ctx, actor + 0x46U, 0xFFFFU);
    return actor;
}

/* Synthetic omObj tick (0x80043900): sync MP2 board actor state -> omObj & HMF */
static void mp2_board_actor_sync_tick(N64CpuCtx *ctx)
{
    u32 om_obj = ctx->r[4];
    u32 work_ptr;
    u32 actor;
    u32 mdls;
    s16 hmf_id;
    u16 fl;
    f32 px, py, pz, py_off;
    f32 dx, dz;
    f32 sx, sy, sz;

    if (om_obj == 0U) {
        return;
    }
    work_ptr = n64_rd32(ctx, om_obj + 0x50U);
    if (work_ptr == 0U) {
        return;
    }
    actor = n64_rd32(ctx, work_ptr + 0U);
    if (actor == 0U) {
        return;
    }
    px = mp2_rd_f32(ctx, actor + 0x0CU);
    py = mp2_rd_f32(ctx, actor + 0x10U);
    pz = mp2_rd_f32(ctx, actor + 0x14U);
    py_off = mp2_rd_f32(ctx, actor + 0x30U);
    dx = mp2_rd_f32(ctx, actor + 0x18U);
    dz = mp2_rd_f32(ctx, actor + 0x20U);
    sx = mp2_rd_f32(ctx, actor + 0x24U);
    sy = mp2_rd_f32(ctx, actor + 0x28U);
    sz = mp2_rd_f32(ctx, actor + 0x2CU);

    mp2_wr_f32(ctx, om_obj + 0x18U, px);
    mp2_wr_f32(ctx, om_obj + 0x1CU, py + py_off);
    mp2_wr_f32(ctx, om_obj + 0x20U, pz);
    if ((dx * dx + dz * dz) > 1e-6f) {
        mp2_wr_f32(ctx, om_obj + 0x28U, N64Atan2d(dx, dz));
    }
    if (sx > 0.0001f || sx < -0.0001f) {
        mp2_wr_f32(ctx, om_obj + 0x30U, sx);
    }
    if (sy > 0.0001f || sy < -0.0001f) {
        mp2_wr_f32(ctx, om_obj + 0x34U, sy);
    }
    if (sz > 0.0001f || sz < -0.0001f) {
        mp2_wr_f32(ctx, om_obj + 0x38U, sz);
    }
    mdls = n64_rd32(ctx, om_obj + 0x40U);
    if (mdls != 0U) {
        hmf_id = (s16)n64_rd16s(ctx, mdls);
        if (hmf_id >= 0) {
            u32 sr4 = ctx->r[4];
            u32 sr5 = ctx->r[5];
            u32 sr6 = ctx->r[6];
            fl = (u16)n64_rd16u(ctx, actor + 0x0AU);
            ctx->r[4] = (u32)(s32)hmf_id;
            ctx->r[5] = 4U;
            ctx->r[6] = ((fl & 8U) != 0U) ? 0U : 4U;
            N64Abi_ModelAttrSet(ctx);
            ctx->r[4] = sr4;
            ctx->r[5] = sr5;
            ctx->r[6] = sr6;
        }
    }
}

/* 0x800437F8: Mp2BoardActorCreateModel(dataNum, a1, f32 scale, f32 param, u32 motList) */
static u32 mp2_board_actor_create_raw(N64CpuCtx *ctx, u32 data_num, u32 mot_list)
{
    u32 actor = mp2_board_actor_alloc_raw(ctx);
    u32 om_obj;
    u32 mdl_arr;
    u32 mot_arr;
    u32 work_ptr;
    u32 mot_cnt = 0U;
    u32 mot_ptr = mot_list;
    u32 i;
    u32 saved_r4 = ctx->r[4];
    u32 saved_r5 = ctx->r[5];
    u32 saved_r6 = ctx->r[6];
    u32 saved_r7 = ctx->r[7];
    u32 saved_s4 = n64_rd32(ctx, ctx->r[29] + 0x10U);
    s16 hmf_id;

    if (actor == 0U) {
        return 0U;
    }
    n64_wr8(ctx, actor + 0x08U, 0xFFU);
    if (mot_ptr != 0U) {
        mot_cnt = n64_rd16u(ctx, mot_ptr + 2U);
        if (mot_cnt > 32U) {
            mot_cnt = 32U;
        }
        mot_ptr += 4U;
    }
    ctx->r[4] = 0x4000U;
    ctx->r[5] = 1U;
    ctx->r[6] = mot_cnt;
    ctx->r[7] = 0xFFFFFFFFU;
    n64_wr32(ctx, ctx->r[29] + 0x10U, 0x80043900U);
    N64Abi_omAddObj(ctx);
    om_obj = ctx->r[2];
    n64_wr32(ctx, actor + 0x3CU, om_obj);

    ctx->r[4] = data_num;
    ctx->r[5] = 0x6A9U;
    N64Abi_ModelCreateFile(ctx);
    hmf_id = (s16)(ctx->r[2] & 0xFFFFU);
    if (om_obj != 0U) {
        mdl_arr = n64_rd32(ctx, om_obj + 0x40U);
        if (mdl_arr != 0U) {
            n64_wr16(ctx, mdl_arr, (u16)hmf_id);
        }
        work_ptr = N64HeapAlloc(ctx->mem, 8U, 0x4143574BU);
        if (work_ptr != 0U) {
            n64_wr32(ctx, om_obj + 0x50U, work_ptr);
            n64_wr32(ctx, work_ptr + 0U, actor);
            n64_wr32(ctx, work_ptr + 4U, saved_r6);
        }
        mot_arr = n64_rd32(ctx, om_obj + 0x48U);
        if (mot_arr != 0U && mot_ptr != 0U) {
            for (i = 0U; i < mot_cnt; i++) {
                u32 mnum = n64_rd32(ctx, mot_ptr + i * 4U);
                if (mnum != 0U) {
                    ctx->r[4] = om_obj;
                    ctx->r[5] = i;
                    ctx->r[6] = mnum;
                    N64Abi_ObjMotionLoad(ctx);
                }
            }
        }
    }
    n64_wr32(ctx, ctx->r[29] + 0x10U, saved_s4);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
    return actor;
}

/* 0x8005DFE8: Mp2BoardPlayerActorCreate(s16 playerIdx, u32 motList, s32 costumeMode) */
static void mp2_board_player_actor_create(N64CpuCtx *ctx)
{
    static const u32 chr_base_mdl[6] = {
        0x00020000U, 0x00030000U, 0x00070000U, 0x00040000U, 0x00050000U, 0x00060000U
    };
    s32 p_idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 mot_list = ctx->r[5];
    u32 gw_p = mp2_gw_player_ptr(ctx, p_idx);
    u32 chr;
    u32 mdl_num;
    u32 actor;

    if (gw_p == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    n64_wr8(ctx, gw_p + 0x1CU, (u32)p_idx & 0xFFU);
    chr = n64_rd8u(ctx, gw_p + 0x04U);
    mdl_num = (chr < 6U) ? chr_base_mdl[chr] : 0x00020000U;
    actor = mp2_board_actor_create_raw(ctx, mdl_num, mot_list);
    n64_wr32(ctx, gw_p + 0x24U, actor);
    ctx->r[2] = actor;
}

/* 0x80009684: Mp2PlayerWindAdd(f32 dx, f32 dz, f32 mag) */
static void mp2_player_wind_add(N64CpuCtx *ctx)
{
    f32 dx = n64_get_f32(ctx, 12);
    f32 dz = n64_get_f32(ctx, 14);
    N64F32Bits mb;
    f32 len;

    mb.u = ctx->r[6];
    len = (f32)sqrt((double)(dx * dx + dz * dz));
    if (len > 1e-5f) {
        mp2_wr_f32(ctx, 0x800F94A0U, mp2_rd_f32(ctx, 0x800F94A0U) + (dx / len) * mb.s);
        mp2_wr_f32(ctx, 0x80101308U, mp2_rd_f32(ctx, 0x80101308U) + (dz / len) * mb.s);
    }
}

/* 0x8000C584 / 0x8000C610: Mp2PlayerSfxTrigger(work, idx, forced) */
static void mp2_player_sfx_trigger(N64CpuCtx *ctx, s32 forced)
{
    u32 work = ctx->r[4];
    s32 idx = (s32)ctx->r[5];
    s32 chr;
    s16 sfx;

    if (work == 0U || idx < 0 || idx >= 14) {
        return;
    }
    chr = (s32)(s8)n64_rd8s(ctx, work + 0x59U);
    if (chr < 0 || chr >= 6) {
        return;
    }
    sfx = (s16)n64_rd16s(ctx, 0x800BF7E4U + (u32)(chr * 28 + idx * 2));
    if (sfx <= 0) {
        if (!forced) {
            n64_wr8(ctx, work + 0xC4U, 0xFFU);
        }
        return;
    }
    if (!forced && (s32)(s8)n64_rd8s(ctx, work + 0xC4U) == idx) {
        return;
    }
    {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        ctx->r[4] = (u32)(s32)sfx;
        ctx->r[5] = (u32)chr;
        N64Abi_FXPlayerPlay(ctx);
        n64_wr8(ctx, work + 0xC5U, ctx->r[2] & 0xFFU);
        n64_wr8(ctx, work + 0xC4U, (u32)idx & 0xFFU);
        n64_wr16(ctx, 0x800F6090U + (u32)(chr * 2), (u16)sfx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
    }
}

static f32 mp2_bits_to_f32(u32 bits)
{
    N64F32Bits b;
    b.u = bits;
    return b.s;
}

static s32 mp2_stage_ground_query(N64CpuCtx *ctx, u32 obj, f32 qx, f32 qy, f32 qz,
                                  f32 *out_y, Vec *out_nrm, u8 *out_sid)
{
    u32 scnt = n64_rd16u(ctx, 0x800F8FE0U);
    u32 si;
    f32 best_y = -65536.0f;
    s32 hit = 0;
    u8 hit_sid = 0xFFU;
    Vec best_nrm;

    best_nrm.x = 0.0f;
    best_nrm.y = 1.0f;
    best_nrm.z = 0.0f;
    if (scnt > 64U) {
        scnt = 64U;
    }
    for (si = 0U; si < scnt; si++) {
        u32 sobj = n64_rd32(ctx, 0x800FC7B0U + si * 4U);
        u32 sdata;
        u8 sid;
        u16 sflag;
        f32 ox, oy, oz;

        if (sobj == 0U) {
            continue;
        }
        sdata = n64_rd32(ctx, sobj + 0x50U);
        if (sdata == 0U) {
            continue;
        }
        sid = (u8)n64_rd8u(ctx, sdata + 0x04U);
        if (obj != 0U && (N64Abi_Mp2StageColGet(obj, si) == 1U ||
            (sid < 64U && N64Abi_Mp2StageColGet(obj, sid) == 1U))) {
            continue;
        }
        sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
        if (sflag == 0U) {
            sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
        }
        ox = mp2_rd_f32(ctx, sobj + 0x18U);
        oy = mp2_rd_f32(ctx, sobj + 0x1CU);
        oz = mp2_rd_f32(ctx, sobj + 0x20U);

        if ((sflag & 0x0018U) != 0U) {
            f32 top_off = mp2_rd_f32(ctx, sdata + 0x14U);
            f32 lminx = mp2_rd_f32(ctx, sdata + 0xA0U);
            f32 lminz = mp2_rd_f32(ctx, sdata + 0xA4U);
            f32 lmaxx = mp2_rd_f32(ctx, sdata + 0xA8U);
            f32 lmaxz = mp2_rd_f32(ctx, sdata + 0xACU);
            f32 rx = mp2_rd_f32(ctx, sobj + 0x24U);
            f32 ry = mp2_rd_f32(ctx, sobj + 0x28U);
            f32 rz = mp2_rd_f32(ctx, sobj + 0x2CU);
            f32 lx, lz, top_y;
            Vec nrm;
            nrm.x = 0.0f;
            nrm.y = 1.0f;
            nrm.z = 0.0f;
            if (rx > 0.001f || rx < -0.001f || ry > 0.001f || ry < -0.001f ||
                rz > 0.001f || rz < -0.001f) {
                Vec r0, r1, r2;
                f32 dx = qx - ox;
                f32 dy = qy - oy;
                f32 dz = qz - oz;
                N64Abi_Mp2StageRpyBasis(rx, ry, rz, &r0, &r1, &r2);
                lx = dx * r0.x + dy * r0.y + dz * r0.z;
                lz = dx * r2.x + dy * r2.y + dz * r2.z;
                nrm = r1;
                if (r1.y > 0.1f) {
                    top_y = oy + (top_off - r1.x * dx - r1.z * dz) / r1.y;
                } else {
                    top_y = oy + top_off;
                }
            } else {
                lx = qx - ox;
                lz = qz - oz;
                top_y = oy + top_off;
            }
            if (lx >= lminx && lx <= lmaxx && lz >= lminz && lz <= lmaxz &&
                top_y <= (qy + 45.0f)) {
                if (!hit || top_y > best_y) {
                    best_y = top_y;
                    best_nrm = nrm;
                    hit_sid = sid;
                    hit = 1;
                }
            }
        } else if ((sflag & 0x0600U) != 0U) {
            f32 top_y = -65536.0f;
            Vec nrm;
            if (N64Abi_Mp2StagePolyGroundQuery(ctx, sobj, qx, qy, qz, &top_y, &nrm)) {
                if (!hit || top_y > best_y) {
                    best_y = top_y;
                    best_nrm = nrm;
                    hit_sid = sid;
                    hit = 1;
                }
            }
        } else if ((sflag & 0x0002U) != 0U) {
            f32 top_y = mp2_rd_f32(ctx, sdata + 0x14U);
            if (top_y <= (qy + 45.0f)) {
                if (!hit || top_y > best_y) {
                    best_y = top_y;
                    best_nrm.x = 0.0f;
                    best_nrm.y = 1.0f;
                    best_nrm.z = 0.0f;
                    hit_sid = sid;
                    hit = 1;
                }
            }
        } else if ((sflag & 0x0040U) != 0U) {
            f32 rad = mp2_rd_f32(ctx, sdata + 0x9CU);
            f32 top_y = oy + mp2_rd_f32(ctx, sdata + 0x14U);
            f32 dx = qx - ox;
            f32 dz = qz - oz;
            if (rad > 1.0f && (dx * dx + dz * dz) <= (rad * rad) &&
                top_y <= (qy + 45.0f)) {
                if (!hit || top_y > best_y) {
                    best_y = top_y;
                    best_nrm.x = 0.0f;
                    best_nrm.y = 1.0f;
                    best_nrm.z = 0.0f;
                    hit_sid = sid;
                    hit = 1;
                }
            }
        }
    }
    if (out_y != NULL) {
        *out_y = best_y;
    }
    if (out_nrm != NULL) {
        *out_nrm = best_nrm;
    }
    if (out_sid != NULL) {
        *out_sid = hit_sid;
    }
    return hit;
}

static s32 mp2_stage_wall_collision(N64CpuCtx *ctx, u32 obj, f32 sx, f32 sy, f32 sz,
    f32 srad, f32 *out_wx, f32 *out_wz, u8 *out_sid)
{
    u32 scnt = n64_rd16u(ctx, 0x800F8FE0U);
    u32 si;
    s32 hit = 0;
    u8 hit_sid = 0xFFU;
    f32 tot_wx = 0.0f;
    f32 tot_wz = 0.0f;

    if (scnt > 64U) {
        scnt = 64U;
    }
    for (si = 0U; si < scnt; si++) {
        u32 sobj = n64_rd32(ctx, 0x800FC7B0U + si * 4U);
        u32 sdata;
        u8 sid;
        u16 sflag;

        if (sobj == 0U) {
            continue;
        }
        sdata = n64_rd32(ctx, sobj + 0x50U);
        if (sdata == 0U) {
            continue;
        }
        sid = (u8)n64_rd8u(ctx, sdata + 0x04U);
        if (obj != 0U && (N64Abi_Mp2StageColGet(obj, si) == 1U ||
            (sid < 64U && N64Abi_Mp2StageColGet(obj, sid) == 1U))) {
            continue;
        }
        sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
        if ((sflag & 0x0008U) != 0U && (sflag & 0x0400U) != 0U) {
            f32 ox = mp2_rd_f32(ctx, sobj + 0x18U);
            f32 oy = mp2_rd_f32(ctx, sobj + 0x1CU);
            f32 oz = mp2_rd_f32(ctx, sobj + 0x20U);
            f32 rx = mp2_rd_f32(ctx, sobj + 0x24U);
            f32 ry = mp2_rd_f32(ctx, sobj + 0x28U);
            f32 rz = mp2_rd_f32(ctx, sobj + 0x2CU);
            f32 top_off = mp2_rd_f32(ctx, sdata + 0x14U);
            f32 minx = mp2_rd_f32(ctx, sdata + 0xA0U) + srad;
            f32 minz = mp2_rd_f32(ctx, sdata + 0xA4U) + srad;
            f32 maxx = mp2_rd_f32(ctx, sdata + 0xA8U) - srad;
            f32 maxz = mp2_rd_f32(ctx, sdata + 0xACU) - srad;
            Vec r0, r1, r2;
            f32 dx, dy, dz, lx, lz, top_y, dlx, dlz;

            if (minx >= maxx || minz >= maxz) {
                continue;
            }
            N64Abi_Mp2StageRpyBasis(rx, ry, rz, &r0, &r1, &r2);
            dx = (sx + tot_wx) - ox;
            dy = sy - oy;
            dz = (sz + tot_wz) - oz;
            lx = dx * r0.x + dy * r0.y + dz * r0.z;
            lz = dx * r2.x + dy * r2.y + dz * r2.z;
            top_y = (r1.y > 0.1f) ? (oy + (top_off - r1.x * dx - r1.z * dz) / r1.y) : (oy + top_off);
            if (sy < (top_y - 60.0f) || sy > (top_y + 120.0f)) {
                continue;
            }
            if (lx < (minx - srad - 80.0f) || lx > (maxx + srad + 80.0f) ||
                lz < (minz - srad - 80.0f) || lz > (maxz + srad + 80.0f)) {
                continue;
            }
            dlx = 0.0f;
            dlz = 0.0f;
            if (lx < minx) { dlx = minx - lx; }
            else if (lx > maxx) { dlx = maxx - lx; }
            if (lz < minz) { dlz = minz - lz; }
            else if (lz > maxz) { dlz = maxz - lz; }
            if (dlx != 0.0f || dlz != 0.0f) {
                f32 wx = r0.x * dlx + r2.x * dlz;
                f32 wz = r0.z * dlx + r2.z * dlz;
                tot_wx += wx;
                tot_wz += wz;
                mp2_wr_f32(ctx, 0x800F94A0U, mp2_rd_f32(ctx, 0x800F94A0U) + wx);
                mp2_wr_f32(ctx, 0x80101308U, mp2_rd_f32(ctx, 0x80101308U) + wz);
                hit = 1;
                hit_sid = sid;
            }
        } else if ((sflag & 0x0200U) != 0U && (sflag & 0x0018U) == 0U) {
            f32 pwx = 0.0f;
            f32 pwz = 0.0f;
            if (N64Abi_Mp2StagePolyWallPush(ctx, sobj, sx + tot_wx, sy, sz + tot_wz, srad, &pwx, &pwz)) {
                tot_wx += pwx;
                tot_wz += pwz;
                mp2_wr_f32(ctx, 0x800F94A0U, mp2_rd_f32(ctx, 0x800F94A0U) + pwx);
                mp2_wr_f32(ctx, 0x80101308U, mp2_rd_f32(ctx, 0x80101308U) + pwz);
                hit = 1;
                hit_sid = sid;
            }
        }
    }
    if (out_wx != NULL) {
        *out_wx = tot_wx;
    }
    if (out_wz != NULL) {
        *out_wz = tot_wz;
    }
    if (out_sid != NULL) {
        *out_sid = hit ? hit_sid : 0xFFU;
    }
    return hit;
}

/* 0x80002A28: Mp2PlayerStepMove(omObjData *obj, f32 x, f32 y, f32 z, f32 oldY) -> f32 newY */
static void mp2_player_step_move(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    N64F32Bits bx, by, bz;
    f32 ret_y;

    bx.u = ctx->r[5];
    by.u = ctx->r[6];
    bz.u = ctx->r[7];
    ret_y = by.s;
    if (obj != 0U) {
        u32 work = n64_rd32(ctx, obj + 0x50U);
        if (work != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, work + 0x50U);
            f32 s0 = mp2_rd_f32(ctx, work + 0x40U);
            f32 s1 = mp2_rd_f32(ctx, work + 0x4CU);
            f32 s2 = mp2_rd_f32(ctx, work + 0xB4U);
            f32 srad = mp2_rd_f32(ctx, work + 0x48U);
            f32 spd, yaw, nx, nz, old_y, wx = 0.0f, wz = 0.0f, gy = -65536.0f;
            u8 gsid = 0xFFU;
            u8 wsid = 0xFFU;
            if (fl & 6U) {
                s0 *= 0.6f;
            }
            spd = s0 * s1 * s2;
            yaw = mp2_rd_f32(ctx, work + 0x3CU);
            nx = bx.s + N64Sind(yaw) * spd + mp2_rd_f32(ctx, 0x800F94A0U);
            nz = bz.s + N64Cosd(yaw) * spd + mp2_rd_f32(ctx, 0x80101308U);
            if (srad <= 1.0f) {
                srad = 40.0f;
            }
            if (mp2_stage_wall_collision(ctx, obj, nx, by.s, nz, srad, &wx, &wz, &wsid)) {
                nx += wx;
                nz += wz;
            }
            mp2_wr_f32(ctx, obj + 0x18U, nx);
            mp2_wr_f32(ctx, obj + 0x20U, nz);
            old_y = mp2_bits_to_f32(N64AbiArgStack32(ctx, 4));
            if (old_y < -30000.0f || old_y > 30000.0f) {
                old_y = mp2_rd_f32(ctx, obj + 0x1CU);
            }
            if (mp2_stage_ground_query(ctx, obj, nx, old_y, nz, &gy, NULL, &gsid) &&
                by.s <= gy && old_y >= (gy - 45.0f)) {
                ret_y = gy;
                mp2_wr_f32(ctx, work + 0x38U, 1000.0f);
                n64_wr8(ctx, work + 0x53U, gsid);
                n64_wr8(ctx, work + 0x54U, gsid);
            } else {
                n64_wr8(ctx, work + 0x53U, 0xFFU);
                n64_wr8(ctx, work + 0x54U, 0xFFU);
            }
        }
    }
    n64_set_f32(ctx, 0, ret_y);
}

/* 0x8000312C: Mp2PlayerStepMoveYaw(obj, f32 yaw, f32 x, f32 y, f32 z) -> f32 newY */
static void mp2_player_step_move_yaw(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    N64F32Bits byaw, bx, by, bz;

    byaw.u = ctx->r[5];
    bx.u = ctx->r[6];
    by.u = ctx->r[7];
    bz.u = N64AbiArgStack32(ctx, 4);
    if (obj != 0U) {
        u32 work = n64_rd32(ctx, obj + 0x50U);
        if (work != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, work + 0x50U);
            f32 s0 = mp2_rd_f32(ctx, work + 0x40U);
            f32 s2 = mp2_rd_f32(ctx, work + 0xB4U);
            f32 spd = ((fl & 6U) ? (s0 * 0.6f) : s0) * s2;
            mp2_wr_f32(ctx, obj + 0x18U, bx.s + N64Sind(byaw.s) * spd + mp2_rd_f32(ctx, 0x800F94A0U));
            mp2_wr_f32(ctx, obj + 0x20U, bz.s + N64Cosd(byaw.s) * spd + mp2_rd_f32(ctx, 0x80101308U));
            n64_wr8(ctx, work + 0x53U, 0xFFU);
            n64_wr8(ctx, work + 0x54U, 0xFFU);
        }
    }
    n64_set_f32(ctx, 0, by.s);
}

/* 0x8000D2F8: Mp2ColCacheMtxBuild(omObjData *obj) */
static void mp2_col_cache_mtx_build(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 work, m_out, inv_out;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;

    if (obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    if (work == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    m_out = work + 0x18U;
    inv_out = work + 0x58U;

    ctx->r[4] = m_out;
    ctx->r[5] = n64_rd32(ctx, obj + 0x18U);
    ctx->r[6] = n64_rd32(ctx, obj + 0x1CU);
    ctx->r[7] = n64_rd32(ctx, obj + 0x20U);
    N64Abi_guTranslateF(ctx);
    if (mp2_rd_f32(ctx, obj + 0x24U) != 0.0f ||
        mp2_rd_f32(ctx, obj + 0x28U) != 0.0f ||
        mp2_rd_f32(ctx, obj + 0x2CU) != 0.0f) {
        ctx->r[4] = m_out;
        ctx->r[5] = n64_rd32(ctx, obj + 0x24U);
        ctx->r[6] = n64_rd32(ctx, obj + 0x28U);
        ctx->r[7] = n64_rd32(ctx, obj + 0x2CU);
        N64Abi_MtxRotRPYF(ctx);
    }
    ctx->r[4] = m_out;
    ctx->r[5] = inv_out;
    N64Abi_MtxInvAffine4x4F(ctx);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x8000D434: Mp2PlayerColLocalTransform(MtxF *mtxOut, MtxF *invOut, Vec *ptInOut, omObjData *obj) */
static void mp2_col_local_xform(N64CpuCtx *ctx)
{
    u32 mtx_out = ctx->r[4];
    u32 inv_out = ctx->r[5];
    u32 pt = ctx->r[6];
    u32 obj = ctx->r[7];
    u32 work;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;
    f32 px, py, pz, nx, ny, nz;

    if (mtx_out == 0U || inv_out == 0U || pt == 0U || obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    px = mp2_rd_f32(ctx, pt + 0U);
    py = mp2_rd_f32(ctx, pt + 4U);
    pz = mp2_rd_f32(ctx, pt + 8U);

    if (work != 0U && (n64_rd16u(ctx, work + 6U) & 0x80U) != 0U) {
        ctx->r[4] = mtx_out;
        ctx->r[5] = work + 0x18U;
        N64Abi_MtxCopyF(ctx);
        ctx->r[4] = inv_out;
        ctx->r[5] = work + 0x58U;
        N64Abi_MtxCopyF(ctx);
    } else {
        ctx->r[4] = mtx_out;
        ctx->r[5] = n64_rd32(ctx, obj + 0x18U);
        ctx->r[6] = n64_rd32(ctx, obj + 0x1CU);
        ctx->r[7] = n64_rd32(ctx, obj + 0x20U);
        N64Abi_guTranslateF(ctx);
        if (mp2_rd_f32(ctx, obj + 0x24U) != 0.0f ||
            mp2_rd_f32(ctx, obj + 0x28U) != 0.0f ||
            mp2_rd_f32(ctx, obj + 0x2CU) != 0.0f) {
            ctx->r[4] = mtx_out;
            ctx->r[5] = n64_rd32(ctx, obj + 0x24U);
            ctx->r[6] = n64_rd32(ctx, obj + 0x28U);
            ctx->r[7] = n64_rd32(ctx, obj + 0x2CU);
            N64Abi_MtxRotRPYF(ctx);
        }
        ctx->r[4] = mtx_out;
        ctx->r[5] = inv_out;
        N64Abi_MtxInvAffine4x4F(ctx);
    }

    nx = px * mp2_rd_f32(ctx, inv_out + 0x00U) + py * mp2_rd_f32(ctx, inv_out + 0x10U) +
         pz * mp2_rd_f32(ctx, inv_out + 0x20U) + mp2_rd_f32(ctx, inv_out + 0x30U);
    ny = px * mp2_rd_f32(ctx, inv_out + 0x04U) + py * mp2_rd_f32(ctx, inv_out + 0x14U) +
         pz * mp2_rd_f32(ctx, inv_out + 0x24U) + mp2_rd_f32(ctx, inv_out + 0x34U);
    nz = px * mp2_rd_f32(ctx, inv_out + 0x08U) + py * mp2_rd_f32(ctx, inv_out + 0x18U) +
         pz * mp2_rd_f32(ctx, inv_out + 0x28U) + mp2_rd_f32(ctx, inv_out + 0x38U);
    mp2_wr_f32(ctx, pt + 0U, nx);
    mp2_wr_f32(ctx, pt + 4U, ny);
    mp2_wr_f32(ctx, pt + 8U, nz);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x8000D900: Mp2PlayerCarryStart(omObjData *carrier, omObjData *target) -> s32 */
static void mp2_player_carry_start(N64CpuCtx *ctx)
{
    u32 carrier = ctx->r[4];
    u32 target = ctx->r[5];
    u32 cw, tw;
    u16 cf, tf;

    if (carrier == 0U || target == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    cw = n64_rd32(ctx, carrier + 0x50U);
    tw = n64_rd32(ctx, target + 0x50U);
    if (cw == 0U || tw == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    cf = (u16)n64_rd16u(ctx, cw + 0x50U);
    tf = (u16)n64_rd16u(ctx, tw + 0x50U);
    if ((tf & 0x20U) == 0U || (tf & 0x10U) != 0U || (cf & 0x10U) != 0U) {
        ctx->r[2] = 0U;
        return;
    }
    cf = (u16)(cf | 0x0110U | ((tf & 0x40U) ? 0x40U : 0U));
    n64_wr16(ctx, cw + 0x50U, cf);
    n64_wr16(ctx, tw + 0x50U, (u16)(tf | 0x10U));
    n64_wr32(ctx, cw + 0xC8U, target);
    n64_wr32(ctx, tw + 0x80U, carrier);
    n64_wr32(ctx, cw + 0xB4U, n64_rd32(ctx, tw + 0x74U));
    ctx->r[2] = 1U;
}

/* 0x80019114: Mp2ModelHideIfMotEnded(u8 mdl) */
static void mp2_model_hide_if_mot_ended(N64CpuCtx *ctx, u32 mdl)
{
    u32 saved_r4, saved_r5, saved_r6;
    f32 t, len;

    if (mdl == 0U || mdl == 0xFFU || mdl >= (u32)N64_ABI_HMF_MAX) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    ctx->r[4] = mdl;
    N64Abi_MotionTimeGet(ctx);
    t = n64_get_f32(ctx, 0);
    ctx->r[4] = mdl;
    N64Abi_MotionLenGet(ctx);
    len = n64_get_f32(ctx, 0);
    if (len <= t) {
        ctx->r[4] = mdl;
        ctx->r[5] = 4U;
        ctx->r[6] = 4U;
        N64Abi_ModelAttrSet(ctx);
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80019644: Mp2PlayerSquishTick(omObjData *obj) */
static void mp2_player_squish_tick(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 work;
    u16 flags, timer, max_t;

    if (obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    if (work == 0U) {
        return;
    }
    flags = (u16)n64_rd16u(ctx, work + 0x50U);
    if ((flags & 7U) == 0U) {
        return;
    }
    timer = (u16)(n64_rd16u(ctx, work + 0xA8U) + 2U);
    n64_wr16(ctx, work + 0xA8U, timer);
    max_t = (flags & 2U) ? 0x6AU : 0xA6U;
    if (timer >= max_t) {
        mp2_wr_f32(ctx, obj + 0x30U, 1.0f);
        mp2_wr_f32(ctx, obj + 0x34U, 1.0f);
        mp2_wr_f32(ctx, obj + 0x38U, 1.0f);
        n64_wr16(ctx, work + 0x50U, (u16)(flags & (u16)(~7U)));
        n64_wr16(ctx, work + 0xA8U, 0U);
    } else {
        f32 base_s = mp2_rd_f32(ctx, work + 0xACU);
        f32 sx;
        f32 sy;
        if (base_s < 0.1f) {
            base_s = 1.0f;
        }
        sx = base_s * ((flags & 2U) ? 1.4f : 1.6f);
        sy = (flags & 2U) ? 0.6f : 0.1f;
        mp2_wr_f32(ctx, obj + 0x30U, sx);
        mp2_wr_f32(ctx, obj + 0x34U, sy);
        mp2_wr_f32(ctx, obj + 0x38U, sx);
    }
}

/* 0x8001B434: Mp2TriSphereProj(Vec tri[3], Vec *pt, f32 radius, Vec *outProj) -> s32 hit */
static void mp2_tri_sphere_proj(N64CpuCtx *ctx)
{
    u32 tri = ctx->r[4];
    u32 pt = ctx->r[5];
    N64F32Bits rb;
    u32 out = ctx->r[7];
    f32 ax, ay, az, bx, by, bz, cx, cy, cz;
    f32 abx, aby, abz, acx, acy, acz;
    f32 px, py, pz;
    f32 apx, apy, apz, bpx, bpy, bpz, cpx, cpy, cpz;
    f32 d1, d2, d3, d4, d5, d6, vc, vb, va, v, w, denom;
    f32 rx, ry, rz, dist;

    rb.u = ctx->r[6];
    if (tri == 0U || pt == 0U || out == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    ax = mp2_rd_f32(ctx, tri + 0x00U);
    ay = mp2_rd_f32(ctx, tri + 0x04U);
    az = mp2_rd_f32(ctx, tri + 0x08U);
    bx = mp2_rd_f32(ctx, tri + 0x0CU);
    by = mp2_rd_f32(ctx, tri + 0x10U);
    bz = mp2_rd_f32(ctx, tri + 0x14U);
    cx = mp2_rd_f32(ctx, tri + 0x18U);
    cy = mp2_rd_f32(ctx, tri + 0x1CU);
    cz = mp2_rd_f32(ctx, tri + 0x20U);
    px = mp2_rd_f32(ctx, pt + 0U);
    py = mp2_rd_f32(ctx, pt + 4U);
    pz = mp2_rd_f32(ctx, pt + 8U);

    abx = bx - ax; aby = by - ay; abz = bz - az;
    acx = cx - ax; acy = cy - ay; acz = cz - az;
    apx = px - ax; apy = py - ay; apz = pz - az;
    d1 = abx * apx + aby * apy + abz * apz;
    d2 = acx * apx + acy * apy + acz * apz;
    if (d1 <= 0.0f && d2 <= 0.0f) {
        rx = ax; ry = ay; rz = az;
    } else {
        bpx = px - bx; bpy = py - by; bpz = pz - bz;
        d3 = abx * bpx + aby * bpy + abz * bpz;
        d4 = acx * bpx + acy * bpy + acz * bpz;
        if (d3 >= 0.0f && d4 <= d3) {
            rx = bx; ry = by; rz = bz;
        } else {
            vc = d1 * d4 - d3 * d2;
            if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f && (d1 - d3) > 1e-8f) {
                v = d1 / (d1 - d3);
                rx = ax + v * abx; ry = ay + v * aby; rz = az + v * abz;
            } else {
                cpx = px - cx; cpy = py - cy; cpz = pz - cz;
                d5 = abx * cpx + aby * cpy + abz * cpz;
                d6 = acx * cpx + acy * cpy + acz * cpz;
                if (d6 >= 0.0f && d5 <= d6) {
                    rx = cx; ry = cy; rz = cz;
                } else {
                    vb = d5 * d2 - d1 * d6;
                    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f && (d2 - d6) > 1e-8f) {
                        w = d2 / (d2 - d6);
                        rx = ax + w * acx; ry = ay + w * acy; rz = az + w * acz;
                    } else {
                        va = d3 * d6 - d5 * d4;
                        if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f &&
                            ((d4 - d3) + (d5 - d6)) > 1e-8f) {
                            w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
                            rx = bx + w * (cx - bx);
                            ry = by + w * (cy - by);
                            rz = bz + w * (cz - bz);
                        } else if ((va + vb + vc) > 1e-8f) {
                            denom = 1.0f / (va + vb + vc);
                            v = vb * denom;
                            w = vc * denom;
                            rx = ax + abx * v + acx * w;
                            ry = ay + aby * v + acy * w;
                            rz = az + abz * v + acz * w;
                        } else {
                            rx = ax; ry = ay; rz = az;
                        }
                    }
                }
            }
        }
    }

    mp2_wr_f32(ctx, out + 0U, rx);
    mp2_wr_f32(ctx, out + 4U, ry);
    mp2_wr_f32(ctx, out + 8U, rz);
    dist = (f32)sqrt((double)((rx - px) * (rx - px) + (ry - py) * (ry - py) + (rz - pz) * (rz - pz)));
    ctx->r[2] = (rb.s < dist) ? 0U : 1U;
}

/* 0x800209C4: Mp2CamWorldToScreen(s16 camIdx, Vec *world, Vec2 *outScreen) */
static void mp2_cam_world_to_screen(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 wpos = ctx->r[5];
    u32 out = ctx->r[6];
    u32 ctbl = n64_rd32(ctx, 0x800C9B80U);
    u32 c;
    f32 ex, ey, ez, tx, ty, tz, ux, uy, uz;
    f32 fx, fy, fz, fl, rx, ry, rz, rl, vx, vy, vz;
    f32 dx, dy, dz, cx, cy, cz;
    f32 fovy, t_half, aspect, hw, hh, sx_s, sy_s;

    if (wpos == 0U || out == 0U || ctbl == 0U || cam < 0 || cam >= N64_CAM_MAX) {
        return;
    }
    c = ctbl + (u32)cam * 0x2B8U;
    ex = mp2_rd_f32(ctx, c + 0x0CU);
    ey = mp2_rd_f32(ctx, c + 0x10U);
    ez = mp2_rd_f32(ctx, c + 0x14U);
    tx = mp2_rd_f32(ctx, c + 0x18U);
    ty = mp2_rd_f32(ctx, c + 0x1CU);
    tz = mp2_rd_f32(ctx, c + 0x20U);
    ux = mp2_rd_f32(ctx, c + 0x24U);
    uy = mp2_rd_f32(ctx, c + 0x28U);
    uz = mp2_rd_f32(ctx, c + 0x2CU);

    fx = ex - tx; fy = ey - ty; fz = ez - tz;
    fl = (f32)sqrt((double)(fx * fx + fy * fy + fz * fz));
    if (fl < 1e-6f) {
        return;
    }
    fx /= fl; fy /= fl; fz /= fl;
    rx = uy * fz - uz * fy;
    ry = uz * fx - ux * fz;
    rz = ux * fy - uy * fx;
    rl = (f32)sqrt((double)(rx * rx + ry * ry + rz * rz));
    if (rl < 1e-6f) {
        return;
    }
    rx /= rl; ry /= rl; rz /= rl;
    vx = fy * rz - fz * ry;
    vy = fz * rx - fx * rz;
    vz = fx * ry - fy * rx;

    dx = mp2_rd_f32(ctx, wpos + 0U) - ex;
    dy = mp2_rd_f32(ctx, wpos + 4U) - ey;
    dz = mp2_rd_f32(ctx, wpos + 8U) - ez;
    cx = dx * rx + dy * ry + dz * rz;
    cy = dx * vx + dy * vy + dz * vz;
    cz = dx * fx + dy * fy + dz * fz;

    fovy = mp2_rd_f32(ctx, c + 0x4CU);
    t_half = N64Sind(fovy * 0.5f) / N64Cosd(fovy * 0.5f);
    aspect = mp2_rd_f32(ctx, c + 0x30U) / mp2_rd_f32(ctx, c + 0x34U);
    hw = mp2_rd_f32(ctx, c + 0x3CU) * 0.25f;
    hh = mp2_rd_f32(ctx, c + 0x40U) * 0.25f;
    sx_s = -(t_half * cz * aspect);
    sy_s = t_half * cz;
    mp2_wr_f32(ctx, out + 0U, (sx_s != 0.0f) ? (cx * (hw / sx_s) + hw) : hw);
    mp2_wr_f32(ctx, out + 4U, (sy_s != 0.0f) ? (cy * (hh / sy_s) + hh) : hh);
}

/* 0x8007B818: Mp2VecAimAngles(Vec *target, Vec *origin, f32 *outDist, Vec *outRot, Vec *outOrigin) */
static void mp2_vec_aim_angles(N64CpuCtx *ctx)
{
    u32 target = ctx->r[4];
    u32 origin = ctx->r[5];
    u32 out_dist = ctx->r[6];
    u32 out_rot = ctx->r[7];
    u32 out_orig = N64AbiArgStack32(ctx, 4);
    f32 dx, dy, dz, dist, yaw, rx, pitch;

    if (target == 0U || origin == 0U) {
        return;
    }
    dx = mp2_rd_f32(ctx, target + 0U) - mp2_rd_f32(ctx, origin + 0U);
    dy = mp2_rd_f32(ctx, target + 4U) - mp2_rd_f32(ctx, origin + 4U);
    dz = mp2_rd_f32(ctx, target + 8U) - mp2_rd_f32(ctx, origin + 8U);
    dist = (f32)sqrt((double)(dx * dx + dy * dy + dz * dz));
    if (out_dist != 0U) {
        mp2_wr_f32(ctx, out_dist, dist);
    }
    yaw = N64Atan2d(dz, dx);
    rx = dx * N64Cosd(-yaw) - dz * N64Sind(-yaw);
    pitch = -N64Atan2d(dy, rx);
    if (out_rot != 0U) {
        mp2_wr_f32(ctx, out_rot + 0U, pitch);
        mp2_wr_f32(ctx, out_rot + 4U, -(yaw - 90.0f));
        mp2_wr_f32(ctx, out_rot + 8U, 0.0f);
    }
    if (out_orig != 0U) {
        n64_wr32(ctx, out_orig + 0U, n64_rd32(ctx, origin + 0U));
        n64_wr32(ctx, out_orig + 4U, n64_rd32(ctx, origin + 4U));
        n64_wr32(ctx, out_orig + 8U, n64_rd32(ctx, origin + 8U));
    }
}

/* 0x80043510: Mp2BoardNpcCreate(u8 npcId, u32 *motList) -> actor */
static void mp2_board_npc_create(N64CpuCtx *ctx)
{
    u32 npc_id = ctx->r[4] & 0xFFU;
    u32 mot_list = ctx->r[5];
    u32 data_num = n64_rd32(ctx, 0x800CB160U + npc_id * 16U);
    u32 actor;

    if (data_num == 0U || N64ModelDataNumQuiet((s32)data_num) < 0) {
        if (N64ModelDataNumQuiet(0x000800A6) >= 0) {
            data_num = 0x000800A6U;
        }
    }
    actor = mp2_board_actor_create_raw(ctx, data_num, mot_list);

    if (actor != 0U) {
        n64_wr8(ctx, actor + 8U, npc_id);
    }
    ctx->r[2] = actor;
}

/* 0x8005AA48: Mp2BoardActorModelHook(actor, const char *hookName, s16 childHmf) */
static void mp2_board_actor_model_hook(N64CpuCtx *ctx)
{
    u32 actor = ctx->r[4];
    u32 hook_name = ctx->r[5];
    u32 child_hmf = ctx->r[6];
    u32 om_obj;
    u32 mdls;
    s16 parent_hmf;
    u32 sr4, sr5, sr6;

    if (actor == 0U || hook_name == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    om_obj = n64_rd32(ctx, actor + 0x3CU);
    if (om_obj == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    mdls = n64_rd32(ctx, om_obj + 0x40U);
    if (mdls == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    parent_hmf = (s16)n64_rd16s(ctx, mdls);
    if (parent_hmf < 0) {
        ctx->r[2] = 0U;
        return;
    }
    sr4 = ctx->r[4];
    sr5 = ctx->r[5];
    sr6 = ctx->r[6];
    ctx->r[4] = child_hmf;
    ctx->r[5] = (u32)(s32)parent_hmf;
    ctx->r[6] = hook_name;
    N64Abi_ModelHookAttach(ctx);
    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[2] = 0U;
}

/* 0x80050E00 / 0x80053FE8: Load duel arena / scrolling HVQ backdrop (0x007F0000 | bgId)
 * onto background layer 0x7F prio 0x7FFF when packed, or set a board-themed sky color. */
static void mp2_bg_load_or_color(N64CpuCtx *ctx, u32 bg_id, s32 is_scroll)
{
    u32 synth_id = 0x007F0000U | (bg_id & 0xFFFFU);
    u32 sr4 = ctx->r[4];
    u32 sr5 = ctx->r[5];
    u32 sr6 = ctx->r[6];
    u32 r = 64U, g = 128U, b = 200U;

    if (mp2_bg_espr >= 0) {
        ctx->r[4] = (u32)(s32)mp2_bg_espr;
        N64Abi_EsprKill(ctx);
        mp2_bg_espr = -1;
    }
    mp2_bg_is_scroll = is_scroll;

    if (N64ModelDataNumQuiet((s32)synth_id) >= 0) {
        s16 bank_id;
        s16 slot_id;
        ctx->r[4] = synth_id;
        N64Abi_EsprReadFile(ctx);
        bank_id = (s16)(ctx->r[2] & 0xFFFFU);
        if (bank_id >= 0) {
            ctx->r[4] = (u32)(s32)bank_id;
            ctx->r[5] = 0U;
            ctx->r[6] = 0U;
            N64Abi_InitEspriteSlot(ctx);
            slot_id = (s16)(ctx->r[2] & 0xFFFFU);
            if (slot_id >= 0) {
                mp2_bg_espr = slot_id;
                ctx->r[4] = (u32)(s32)slot_id;
                ctx->r[5] = 0U;
                ctx->r[6] = 0x4000U;
                N64Abi_HuSprAttrSet(ctx);
                ctx->r[4] = (u32)(s32)slot_id;
                ctx->r[5] = 0x7FFFU;
                N64Abi_EsprPrioSet(ctx);
                ctx->r[4] = (u32)(s32)slot_id;
                ctx->r[5] = 160U;
                ctx->r[6] = 120U;
                N64Abi_EsprPosSet(ctx);
                ctx->r[4] = (u32)(s32)slot_id;
                N64Abi_EsprDispOn(ctx);
            }
        }
    } else {
        switch (bg_id & 0xFFU) {
        case 0x03U: r = 210U; g = 150U; b = 88U; break;  /* m263 Western Land */
        case 0x0BU: r = 56U;  g = 118U; b = 178U; break; /* m266 Pirate Land */
        case 0x11U: r = 72U;  g = 58U;  b = 118U; break; /* m268 Mystery Land */
        case 0x19U: r = 28U;  g = 36U;  b = 92U; break;  /* m270 Space Land */
        case 0x1FU: r = 38U;  g = 66U;  b = 78U; break;  /* m272 Horror Land */
        case 0x26U: r = 128U; g = 44U;  b = 36U; break;  /* m274 Bowser Land */
        case 0x3DU: r = 96U;  g = 168U; b = 232U; break; /* m204 Hammer Slammer */
        default:    r = 64U;  g = 128U; b = 200U; break;
        }
        ctx->r[4] = r;
        ctx->r[5] = g;
        ctx->r[6] = b;
        N64Abi_BGColorSet(ctx);
    }

    ctx->r[4] = sr4;
    ctx->r[5] = sr5;
    ctx->r[6] = sr6;
    ctx->r[2] = 0U;
}

static void mp2_bg_free(N64CpuCtx *ctx)
{
    if (mp2_bg_espr >= 0) {
        u32 sr4 = ctx->r[4];
        ctx->r[4] = (u32)(s32)mp2_bg_espr;
        N64Abi_EsprKill(ctx);
        ctx->r[4] = sr4;
        mp2_bg_espr = -1;
    }
    mp2_bg_is_scroll = 0;
    ctx->r[2] = 0U;
}

/* 0x80007790 wrapper: keep MP2 PlayerWork+0x38 (signed -vy for jump-hit checks like m201)
 * and PlayerWork+0x5C (motion action mask, e.g. 0x40 punch for m202) in sync after tick. */
static void mp2_player_tick_common(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    u32 work_vaddr = 0U;
    f32 py_before = 0.0f;
    f32 py_after;
    u8 on_gnd;

    if (obj_vaddr != 0U) {
        work_vaddr = n64_rd32(ctx, obj_vaddr + 0x50U);
        py_before = mp2_rd_f32(ctx, obj_vaddr + 0x1CU);
    }
    N64Abi_PlayerTickCommon(ctx);
    if (obj_vaddr != 0U && work_vaddr != 0U) {
        u32 mid;
        py_after = mp2_rd_f32(ctx, obj_vaddr + 0x1CU);
        on_gnd = (u8)(n64_rd8u(ctx, work_vaddr + 0x53U) != 0xFFU);
        if (!on_gnd) {
            f32 dy = py_after - py_before;
            if (dy > 0.01f || dy < -0.01f) {
                mp2_wr_f32(ctx, work_vaddr + 0x38U, -dy);
            }
        } else {
            mp2_wr_f32(ctx, work_vaddr + 0x38U, 1000.0f);
        }
        /* Sync motion action flag (work+0x5C) and HMF+0x04 so punch checks (m202) match */
        mid = mp2_player_mot_id_get(ctx, obj_vaddr);
        if (mid == 5U) {
            u32 mdls = n64_rd32(ctx, obj_vaddr + 0x40U);
            n64_wr32(ctx, work_vaddr + 0x5CU, 0x00000040U);
            if (mdls != 0U) {
                s16 hmf_id = (s16)n64_rd16s(ctx, mdls);
                u32 hmf_pool = n64_rd32(ctx, 0x800FC834U);
                if (hmf_id >= 0 && hmf_pool != 0U) {
                    n64_wr8(ctx, hmf_pool + (u32)hmf_id * 0xC0U + 0x04U, 0xFFU);
                }
            }
        } else {
            u32 sr4 = ctx->r[4];
            u32 sr2 = ctx->r[2];
            ctx->r[4] = obj_vaddr;
            mp2_player_mot_flag_update(ctx);
            ctx->r[4] = sr4;
            ctx->r[2] = sr2;
        }
    }
}

/* 0x80043F7C: Mp2BoardActorClone(actor *src) -> actor */
static void mp2_board_actor_clone(N64CpuCtx *ctx)
{
    u32 src = ctx->r[4];
    u32 npc_id;
    u32 data_num;
    u32 actor;

    if (src == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    npc_id = n64_rd8u(ctx, src + 8U);
    data_num = n64_rd32(ctx, 0x800CB160U + npc_id * 16U);
    actor = mp2_board_actor_create_raw(ctx, data_num, 0U);
    if (actor != 0U) {
        n64_wr8(ctx, actor + 8U, npc_id);
    }
    ctx->r[2] = actor;
}

/* 0x80044258: Mp2BoardActorShow(actor *a) */
static void mp2_board_actor_show(N64CpuCtx *ctx)
{
    u32 actor = ctx->r[4];
    u32 saved_r4, saved_r5, saved_r6;

    if (actor == 0U) {
        return;
    }
    n64_wr16(ctx, actor + 0x0AU, n64_rd16u(ctx, actor + 0x0AU) | 8U);
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    {
        u32 obj = n64_rd32(ctx, actor + 0x3CU);
        if (obj != 0U) {
            u32 mdls = n64_rd32(ctx, obj + 0x40U);
            if (mdls != 0U) {
                ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdls);
                ctx->r[5] = 4U;
                ctx->r[6] = 0U;
                N64Abi_ModelAttrSet(ctx);
            }
        }
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80049ED4: Mp2BoardFollowCreate(u32 target, s16 param) -> work* */
static void mp2_board_follow_create(N64CpuCtx *ctx)
{
    u32 target = ctx->r[4];
    u16 param = (u16)(ctx->r[5] & 0xFFFFU);
    u32 w = N64HeapAlloc(ctx->mem, 0x20U, 0x464F4C57U);

    n64_wr16(ctx, 0x800DF650U, 1U);
    if (w != 0U) {
        memset(n64_ptr(ctx, w), 0, 0x20U);
        n64_wr32(ctx, w + 0x08U, target);
        mp2_wr_f32(ctx, w + 0x10U, -30.0f);
        mp2_wr_f32(ctx, w + 0x18U, 1.0f);
        n64_wr16(ctx, w + 0x1CU, param);
    }
    ctx->r[2] = w;
}

/* 0x8000DCD4: Mp2PlayerSwimInput(omObjData *obj, f32 nx, f32 nz) */
static void mp2_player_swim_input(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    N64F32Bits bnx, bnz;
    u32 wp;
    u32 p_idx;
    s32 sx, sy;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;

    if (obj == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    if (wp == 0U) {
        return;
    }
    bnx.u = ctx->r[5];
    bnz.u = ctx->r[6];
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];

    mp2_wr_f32(ctx, wp + 0x4CU, (n64_rd16u(ctx, wp + 0x5CU) & 0x200U) ? 0.7f : 0.6f);
    ctx->r[4] = obj;
    ctx->r[5] = 6U;
    N64Abi_PlayerMotionSet(ctx);

    p_idx = n64_rd8u(ctx, wp + 0x57U);
    sx = (s32)(s8)n64_rd8s(ctx, 0x800F870CU + p_idx);
    sy = (s32)(s8)n64_rd8s(ctx, 0x800FDC94U + p_idx);
    if (sx < -8 || sx > 8 || sy < -8 || sy > 8) {
        s32 cx, cy, avg_x, avg_y, i;
        u32 packed;
        if (sx < -60) { sx = -60; }
        if (sx > 60) { sx = 60; }
        if (sy < -60) { sy = -60; }
        if (sy > 60) { sy = 60; }
        ctx->r[4] = (u32)(s32)(s16)sx;
        ctx->r[5] = (u32)(s32)(s16)sy;
        N64Abi_StickClamp60(ctx);
        cx = (s32)(s16)((ctx->r[2] >> 16) & 0xFFFFU);
        cy = (s32)(s16)(ctx->r[2] & 0xFFFFU);
        packed = 0U;
        for (i = 0; i < 6; i++) {
            ctx->r[4] = obj;
            ctx->r[5] = (u32)(s32)(s16)cx;
            ctx->r[6] = (u32)(s32)(s16)cy;
            mp2_player_stick_avg(ctx);
            packed = ctx->r[2];
        }
        avg_x = (s32)(s16)((packed >> 16) & 0xFFFFU);
        avg_y = (s32)(s16)(packed & 0xFFFFU);
        mp2_wr_f32(ctx, wp + 0x3CU,
            N64Atan2d((f32)avg_x, (f32)(-avg_y)) + mp2_rd_f32(ctx, wp + 0x60U));
        mp2_wr_f32(ctx, wp + 0x40U, 18.0f);
    } else {
        f32 yaw = mp2_rd_f32(ctx, wp + 0x3CU);
        f32 dot = N64Sind(yaw) * bnx.s + N64Cosd(yaw) * bnz.s;
        mp2_wr_f32(ctx, wp + 0x40U, (dot < 0.0f) ? 18.0f : -18.0f);
    }
    mp2_wr_f32(ctx, wp + 0x38U, -1.47f * 0.9f);
    n64_wr16(ctx, wp + 0x50U, (u16)(n64_rd16u(ctx, wp + 0x50U) | 8U));

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x800098D0: Mp2PlayerKickHitCheck(omObjData *obj) */
static void mp2_player_kick_hit_check(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 wp, mdl_arr;
    s16 mdl0;
    f32 mot_t, yaw, reach, hx, hy, hz;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;
    s32 p_cnt, i;

    if (obj == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (wp == 0U || mdl_arr == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];

    mdl0 = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    ctx->r[4] = (u32)(s32)mdl0;
    N64Abi_MotionShiftTimeGet(ctx);
    mot_t = n64_get_f32(ctx, 0);
    if (mot_t == -1.0f) {
        ctx->r[4] = (u32)(s32)mdl0;
        N64Abi_MotionTimeGet(ctx);
        mot_t = n64_get_f32(ctx, 0);
    }
    if (mot_t < 16.0f || mot_t > 20.0f) {
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
        ctx->r[7] = saved_r7;
        return;
    }

    yaw = mp2_rd_f32(ctx, obj + 0x28U);
    reach = mp2_rd_f32(ctx, wp + 0x64U) + mp2_rd_f32(ctx, wp + 0x48U);
    hx = mp2_rd_f32(ctx, obj + 0x18U) + N64Sind(yaw) * reach;
    hy = mp2_rd_f32(ctx, obj + 0x1CU);
    hz = mp2_rd_f32(ctx, obj + 0x20U) + N64Cosd(yaw) * reach;
    n64_wr8(ctx, wp + 0xF0U, 1U);

    p_cnt = (s32)n64_rd16u(ctx, 0x800FC87AU);
    if (p_cnt > 4) {
        p_cnt = 4;
    }
    for (i = 0; i < p_cnt; i++) {
        u32 tgt = n64_rd32(ctx, 0x800FFFD8U + (u32)i * 4U);
        u32 twp;
        f32 dx, dy, dz, r, d2;

        if (tgt == 0U || tgt == obj) {
            continue;
        }
        if ((n64_rd16u(ctx, tgt + 0x00U) & 0x10U) != 0U) {
            continue;
        }
        twp = n64_rd32(ctx, tgt + 0x50U);
        if (twp == 0U) {
            continue;
        }
        if ((n64_rd16u(ctx, twp + 0x00U) & 0x20U) != 0U ||
            n64_rd16u(ctx, twp + 0xBAU) != 0U ||
            (n64_rd16u(ctx, twp + 0x50U) & 0x20U) != 0U) {
            continue;
        }
        dx = mp2_rd_f32(ctx, tgt + 0x18U) - hx;
        dy = mp2_rd_f32(ctx, tgt + 0x1CU) - hy;
        dz = mp2_rd_f32(ctx, tgt + 0x20U) - hz;
        r = mp2_rd_f32(ctx, twp + 0x48U) + 30.0f;
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < r * r) {
            u32 cb = n64_rd32(ctx, wp + 0x144U);
            f32 tyaw = mp2_rd_f32(ctx, tgt + 0x28U);
            f32 dot = N64Sind(tyaw) * dx + N64Cosd(tyaw) * dz;
            if (cb != 0U) {
                ctx->r[4] = obj;
                ctx->r[5] = tgt;
                n64_call_addr(ctx, cb);
            }
            ctx->r[4] = tgt;
            ctx->r[5] = (dot < 0.0f) ? 0x1EU : 0x1FU;
            N64Abi_PlayerMotionSet(ctx);
            mp2_wr_f32(ctx, twp + 0x40U, (dot < 0.0f) ? -18.0f : 18.0f);
            mp2_wr_f32(ctx, twp + 0x38U, -1.47f * 0.6f);
            n64_wr16(ctx, twp + 0x50U, (u16)(n64_rd16u(ctx, twp + 0x50U) | 0x20U));
            ctx->r[4] = 0x38U;
            N64Abi_FXPlay(ctx);
            break;
        }
    }

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x8003B628 helper + 0x8002C6F4: Hu3DModelMotAdvanceAll(HmfModel *hmf, f32 dt) */
static void mp2_mot_advance_channel(N64CpuCtx *ctx, u32 hmf, f32 dt,
    u32 id_off, u32 fl_off, u32 t_off, u32 spd_off, u32 st_off)
{
    u32 mot_id = n64_rd8u(ctx, hmf + id_off);
    u32 flags;
    u32 mot_tbl;
    f32 cur, spd, start, max_t, step;
    s32 tick;

    if (mot_id == 0xFFU) {
        return;
    }
    flags = n64_rd8u(ctx, hmf + fl_off);
    if ((flags & 1U) != 0U) {
        return;
    }
    mot_tbl = n64_rd32(ctx, 0x800F92B4U);
    max_t = 30.0f;
    if (mot_tbl != 0U) {
        s16 ml = (s16)n64_rd16s(ctx, mot_tbl + mot_id * 0x1CU + 2U);
        if (ml > 0) {
            max_t = (f32)ml;
        }
    }
    tick = (s32)(s16)n64_rd16s(ctx, 0x800CA600U);
    if (tick <= 0) {
        tick = 1;
    }
    cur = mp2_rd_f32(ctx, hmf + t_off);
    spd = mp2_rd_f32(ctx, hmf + spd_off);
    start = mp2_rd_f32(ctx, hmf + st_off);
    step = dt * spd * (f32)tick;
    if ((flags & 4U) != 0U) {
        cur -= step;
        if (cur < start) {
            cur = ((flags & 2U) != 0U) ? (max_t - step) : start;
        }
    } else {
        cur += step;
        if (cur >= max_t) {
            cur = ((flags & 2U) != 0U) ? start : max_t;
        }
    }
    mp2_wr_f32(ctx, hmf + t_off, cur);
}

static void mp2_hmf_mot_advance_all(N64CpuCtx *ctx)
{
    u32 hmf = ctx->r[4];
    N64F32Bits bdt;

    if (hmf == 0U) {
        return;
    }
    bdt.u = ctx->r[5];
    mp2_mot_advance_channel(ctx, hmf, bdt.s, 0x02U, 0x03U, 0x40U, 0x44U, 0x48U);
    mp2_mot_advance_channel(ctx, hmf, bdt.s, 0x04U, 0x05U, 0x4CU, 0x50U, 0x54U);
    mp2_mot_advance_channel(ctx, hmf, bdt.s, 0x06U, 0x07U, 0x58U, 0x5CU, 0x60U);
}

/* 0x80073014 / 0x800732D4 / 0x80073328: MP2 Character Voice Lookup & Playback (ROM 0x800CD180..0x800CD21B) */
static s16 mp2_char_voice_lookup_raw(N64CpuCtx *ctx, u32 voice_id, u32 out_vaddr,
    s16 *out_sfx_base, u8 *out_char_slot)
{
    static const u8 k_voice_ids[13] = {
        0xC7U, 0xC9U, 0xCAU, 0xCBU, 0xCCU, 0x37U,
        0x4EU, 0x4FU, 0x50U, 0x51U, 0x52U, 0x53U, 0x54U
    };
    static const u8 k_char_codes[6] = { 2U, 3U, 7U, 4U, 5U, 6U };
    static const u8 k_range_lim[3] = { 0U, 11U, 12U };
    static const u16 k_sfx_base[3] = { 0x0102U, 0x0109U, 0x0102U };
    static const u8 k_dur_tbl[6][13] = {
        { 87U, 109U, 15U,  0U, 31U, 0U,  77U, 92U, 66U, 25U,  3U,  86U, 100U },
        {  0U,  22U, 13U,  0U,  0U, 0U, 103U, 83U, 14U, 15U, 27U,  58U,  32U },
        { 87U,   9U,  9U,  9U, 21U, 0U,  91U, 62U, 61U, 18U, 27U,  79U,  95U },
        { 96U,  95U, 34U, 25U, 21U, 0U,  92U, 97U, 60U, 18U, 21U, 144U,  77U },
        { 36U,   0U,  0U,  0U, 32U, 0U,  36U, 10U,  0U, 16U,  0U,  92U,  18U },
        {  0U,  99U,  0U,  0U,  0U, 0U,  67U, 85U,  0U, 12U,  0U,  69U, 114U }
    };
    u8 lo = (u8)(voice_id & 0xFFU);
    u8 hi = (u8)((voice_id >> 16) & 0xFFU);
    s32 v_idx = -1;
    s32 c_idx = -1;
    s32 grp = 2;
    s32 i;
    s16 dur;
    s16 sfx;

    for (i = 0; i < 13; i++) {
        if (k_voice_ids[i] == lo) {
            v_idx = i;
            break;
        }
    }
    if (v_idx < 0) {
        return -1;
    }
    for (i = 0; i < 6; i++) {
        if (k_char_codes[i] == hi) {
            c_idx = i;
            break;
        }
    }
    if (c_idx < 0) {
        return -1;
    }
    for (i = 1; i < 3; i++) {
        if (v_idx < (s32)k_range_lim[i]) {
            grp = i - 1;
            break;
        }
    }
    sfx = (s16)k_sfx_base[grp];
    dur = (s16)k_dur_tbl[c_idx][v_idx];
    if (dur == 0xFF) {
        dur = -1;
        sfx = -1;
    }
    if (out_vaddr != 0U) {
        n64_wr16(ctx, out_vaddr + 0U, (u16)sfx);
        n64_wr8(ctx, out_vaddr + 6U, (u32)c_idx & 0xFFU);
        n64_wr8(ctx, out_vaddr + 7U, (u32)((dur + 1) >> 1) & 0xFFU);
    }
    if (out_sfx_base != NULL) {
        *out_sfx_base = sfx;
    }
    if (out_char_slot != NULL) {
        *out_char_slot = (u8)c_idx;
    }
    return dur;
}

static void mp2_char_voice_lookup(N64CpuCtx *ctx)
{
    s16 dur = mp2_char_voice_lookup_raw(ctx, ctx->r[4], ctx->r[5], NULL, NULL);

    ctx->r[2] = (u32)(s32)dur;
}

static void mp2_char_voice_play_ex(N64CpuCtx *ctx, u32 voice_id, s16 vol, s8 pan, s8 player)
{
    s16 sfx_base = -1;
    u8 c_slot = 0U;
    s16 dur = mp2_char_voice_lookup_raw(ctx, voice_id, 0U, &sfx_base, &c_slot);

    if (dur >= 0 && sfx_base >= 0) {
        u32 q = 0x800E2070U + (u32)c_slot * 8U;
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];

        n64_wr16(ctx, q + 0U, (u16)sfx_base);
        n64_wr16(ctx, q + 2U, (u16)vol);
        n64_wr8(ctx, q + 4U, (u32)(u8)pan);
        n64_wr8(ctx, q + 5U, (u32)(u8)player);
        n64_wr8(ctx, q + 6U, (u32)c_slot);
        n64_wr8(ctx, q + 7U, (u32)((dur + 1) >> 1) & 0xFFU);
        if (player >= 0 && player < 4) {
            ctx->r[4] = (u32)(s32)(sfx_base + 1);
            ctx->r[5] = (u32)(s32)player;
            N64Abi_CharFXPlayerPlay(ctx);
        } else {
            ctx->r[4] = (u32)(s32)(sfx_base + (s16)c_slot + 1);
            N64Abi_FXPlay(ctx);
        }
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
    }
    ctx->r[2] = n64_rd32(ctx, 0x800E20A0U);
}

s32 Mp2AbiCall(N64CpuCtx *ctx, u32 addr)
{
    switch (addr) {
    /* ---- Object Manager & Processes ---- */
    case 0x800760C0U: N64Abi_omInitObjMan(ctx); return 1;
    case 0x80076598U: N64Abi_omAddObj(ctx); return 1;
    case 0x8007695CU: N64Abi_omDelObj(ctx); return 1;
    case 0x80076AF4U: N64Abi_omSetStat(ctx); return 1;
    case 0x80076AFCU: N64Abi_omSetStatBit(ctx); return 1;
    case 0x80076B0CU: N64Abi_omResetStatBit(ctx); return 1;
    case 0x80076BA0U: N64Abi_omSetTra(ctx); return 1;
    case 0x80076BB0U: N64Abi_omSetRot(ctx); return 1;
    case 0x80076BC0U: N64Abi_omSetSca(ctx); return 1;
    case 0x80076BD0U: N64Abi_omInitGroup(ctx); return 1;
    case 0x80076D80U: N64Abi_omGetGroupList(ctx); return 1;
    case 0x80076D98U: N64Abi_omGetGroupObj(ctx); return 1;
    case 0x80076E54U: /* omSetObjFlag */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0x10U, n64_rd32(ctx, ctx->r[4] + 0x10U) | ctx->r[5]);
        }
        return 1;
    case 0x80076E64U: N64Abi_omPrcCreate(ctx); return 1;
    case 0x80076FCCU: N64Abi_omPrcKill(ctx); return 1;
    case 0x80077160U: N64Abi_omOvlReturnEx(ctx); return 1;
    case 0x80078EA8U: N64Abi_omPauseStatGet(ctx); return 1;
    case 0x80079128U: N64Abi_omGameSysInit(ctx); return 1;
    case 0x80079D10U: N64Abi_omVibrate(ctx); return 1;
    case 0x80079E60U: N64Abi_omOutView(ctx); return 1;
    case 0x80079FF4U: N64Abi_omOutViewMulti(ctx); return 1;
    case 0x8007A27CU:
        /* m206 Mallet-Go-Round passes its overlay wrapper fn_80104BC8 to draw backdrop 0x00160000;
         * forward as 0x8007A7FC so N64Abi_omOutViewEyeTgt re-enables the backdrop esprite. */
        if (ctx->r[6] == 0x80104BC8U) {
            u32 saved_cb = ctx->r[6];
            ctx->r[6] = 0x8007A7FCU;
            N64Abi_omOutViewEyeTgt(ctx);
            ctx->r[6] = saved_cb;
            return 1;
        }
        N64Abi_omOutViewEyeTgt(ctx);
        return 1;
    case 0x8007A2CCU: N64Abi_omOutViewEyeTgt(ctx); return 1;
    case 0x80068088U: /* GwCommonVarSet(s16 idx, s16 val) when not Practice Mode */
        {
            u32 saved_r4 = ctx->r[4];
            s32 idx = (s32)(s16)(saved_r4 & 0xFFFFU);
            ctx->r[4] = 0x15U;
            N64Abi_GwFlagCheck(ctx);
            ctx->r[4] = saved_r4;
            if (ctx->r[2] == 0U) {
                n64_wr16(ctx, 0x800F8C62U + (u32)(idx * 2), ctx->r[5] & 0xFFFFU);
            }
        }
        return 1;
    case 0x800680D4U: /* GwCommonVarGet(s16 idx) -> u16 */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            ctx->r[2] = n64_rd16u(ctx, 0x800F8C62U + (u32)(idx * 2));
        }
        return 1;
    case 0x80068328U: N64Abi_GwFlagCheck(ctx); return 1;
    case 0x8007C74CU: ctx->r[2] = 0U; return 1; /* no-op helper (NOT HuPrcSleep) */
    case 0x8007D9E0U: N64Abi_HuPrcSleep(ctx); return 1;
    case 0x8007DA44U: N64Abi_HuPrcVSleep(ctx); return 1;

    /* ---- Models, Motions & Lighting ---- */
    case 0x80018A30U:
    case 0x80018A64U:
    case 0x80018A98U:
    case 0x80018ACCU: N64Abi_ModelCreateFile(ctx); return 1;
    case 0x80018BD0U: N64Abi_ScissorSet(ctx); return 1;
    case 0x80018C34U: N64Abi_ViewportSet(ctx); return 1;
    case 0x80018CCCU: N64Abi_ObjMotionLoad(ctx); return 1;
    case 0x80018E30U: N64Abi_CamCreate(ctx); return 1;
    case 0x80018ED0U: N64Abi_CamCreateMulti(ctx); return 1;
    case 0x8001F4ACU: mp2_hmf_str_hash(ctx); return 1;
    case 0x80020070U: N64Abi_CamCreateMulti(ctx); return 1;
    case 0x80020260U: N64Abi_CamPosSetV(ctx); return 1;
    case 0x800202DCU: N64Abi_CamPerspectiveSet(ctx); return 1;
    case 0x80020324U: /* CamClipRectSet(cam, f32 clip[4]) */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C9B28U);
            if (cam_tbl != 0U && ctx->r[5] != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                u32 dst = cam_tbl + (u32)cam * 0x220U + 0x98U;
                u32 k;
                for (k = 0U; k < 4U; k++) {
                    n64_wr32(ctx, dst + k * 4U, n64_rd32(ctx, ctx->r[5] + k * 4U));
                }
            }
        }
        return 1;
    case 0x80020378U: /* CamVpSet(cam, f32 scale[3], f32 trans[3]) */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C9B80U);
            if (cam_tbl != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                u32 dst = cam_tbl + (u32)cam * 0x220U + 0x30U;
                u32 k;
                if (ctx->r[5] != 0U) {
                    for (k = 0U; k < 3U; k++) {
                        n64_wr32(ctx, dst + k * 4U, n64_rd32(ctx, ctx->r[5] + k * 4U));
                    }
                }
                if (ctx->r[6] != 0U) {
                    for (k = 0U; k < 3U; k++) {
                        n64_wr32(ctx, dst + 12U + k * 4U, n64_rd32(ctx, ctx->r[6] + k * 4U));
                    }
                }
            }
            if (cam >= 0 && cam < N64_CAM_MAX && ctx->r[5] != 0U && ctx->r[6] != 0U) {
                f32 sx = n64_rd_f32(ctx, ctx->r[5] + 0U);
                f32 sy = n64_rd_f32(ctx, ctx->r[5] + 4U);
                f32 sz = n64_rd_f32(ctx, ctx->r[5] + 8U);
                f32 tx = n64_rd_f32(ctx, ctx->r[6] + 0U);
                f32 ty = n64_rd_f32(ctx, ctx->r[6] + 4U);
                f32 tz = n64_rd_f32(ctx, ctx->r[6] + 8U);
                if (sx > 1.0f && sy > 1.0f) {
                    N64ViewportSet(cam, sx, sy, sz, tx, ty, tz);
                }
            }
        }
        return 1;
    case 0x800203DCU: N64Abi_CamMtxBuild(ctx); return 1;
    case 0x80020718U: /* CamParamSetA8AC */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C9B28U);
            if (cam_tbl != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                u32 base = cam_tbl + (u32)cam * 0x220U;
                n64_wr32(ctx, base + 0xA8U, ctx->r[5]);
                n64_wr32(ctx, base + 0xACU, ctx->r[6]);
            }
        }
        return 1;
    case 0x80020754U: /* CamParamSetB0 */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C9B28U);
            if (cam_tbl != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                n64_wr32(ctx, cam_tbl + (u32)cam * 0x220U + 0xB0U, ctx->r[5]);
            }
        }
        return 1;
    case 0x8002078CU: /* CamParamSetB4 */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C9B28U);
            if (cam_tbl != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                n64_wr32(ctx, cam_tbl + (u32)cam * 0x220U + 0xB4U, ctx->r[5]);
            }
        }
        return 1;
    case 0x800207C4U: N64Abi_Cam3Dto2D(ctx); return 1;
    case 0x80025718U: mp2_char_face_mot_get(ctx); return 1;
    case 0x80025770U: N64Abi_MtxTransF(ctx); return 1;
    case 0x80025830U: N64Abi_MtxScaleF(ctx); return 1;
    case 0x80025884U: N64Abi_MtxRotRPYF(ctx); return 1;
    case 0x80025BA4U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x80025F00U: N64Abi_MtxInv3x3F(ctx); return 1;
    case 0x80026E00U: N64Abi_LightDirSet(ctx); return 1;
    case 0x80027D3CU: N64Abi_ModelLink(ctx); return 1;
    case 0x80027FA4U: N64Abi_ModelCreateDL(ctx); return 1;
    case 0x8002838CU: N64Abi_GfxHookCreate(ctx); return 1;
    case 0x800283DCU: N64Abi_ModelKill(ctx); return 1;
    case 0x80029714U: N64Abi_ModelPosSet(ctx); return 1;
    case 0x8002979CU: N64Abi_ModelRotSet(ctx); return 1;
    case 0x800297E8U: N64Abi_ModelScaleSet(ctx); return 1;
    case 0x800298A4U: N64Abi_ModelAttrSet(ctx); return 1;
    case 0x80029A8CU: /* Hu3DModelBuildDL (NOT ModelKill!) */
        N64Abi_DynVtxAttach(ctx, (s16)(ctx->r[4] & 0xFFFFU));
        ctx->r[2] = 0U;
        return 1;
    case 0x80029AFCU: /* Hu3DModelStaticize (NOT ModelKill!) */
        ctx->r[2] = 0U;
        return 1;
    case 0x80029B80U: N64Abi_MotionSet(ctx); return 1;
    case 0x80029BF0U: N64Abi_MotionShiftSet(ctx); return 1;
    case 0x80029C74U: N64Abi_MotionTimeSet(ctx); return 1;
    case 0x80029CE4U: N64Abi_MotionTimeGet(ctx); return 1;
    case 0x80029D0CU: N64Abi_MotionLenGet(ctx); return 1;
    case 0x80029E14U: N64Abi_MotionIdGet(ctx); return 1;
    case 0x80029E3CU: N64Abi_MotionShiftTimeGet(ctx); return 1;
    case 0x80029E80U: N64Abi_MotionAttrSet(ctx); return 1;
    case 0x80029EDCU: N64Abi_ModelCamSet(ctx); return 1;
    case 0x80029F2CU: /* Hu3DModelLayerSet */
        {
            u32 val = ctx->r[5];
            u32 saved_r5 = ctx->r[5];
            u32 saved_r6 = ctx->r[6];
            ctx->r[5] = 0x1C00U;
            ctx->r[6] = val & 0x1C00U;
            N64Abi_ModelAttrSet(ctx);
            ctx->r[5] = saved_r5;
            ctx->r[6] = saved_r6;
        }
        return 1;
    case 0x80029F94U: /* Hu3DModelParam48Set */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                n64_wr32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x48U, ctx->r[5]);
            }
        }
        return 1;
    case 0x80029FBCU: /* Hu3DModelParam54Set */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                n64_wr32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x54U, ctx->r[5]);
            }
        }
        return 1;
    case 0x80029FE4U: N64Abi_MotionSpeedSet(ctx); return 1;
    case 0x8002A9F4U: N64Abi_ModelSubObjFind(ctx); return 1;
    case 0x8002C524U: /* Hu3DModelParentSet(mdl, parent, objIdx) / MotionOverlaySet */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
                n64_wr8(ctx, base + 0x06U, ctx->r[5] & 0xFFU);
                n64_wr8(ctx, base + 0x07U, ctx->r[6] & 0xFFU);
                mp2_wr_f32(ctx, base + 0x58U, 0.0f);
                mp2_wr_f32(ctx, base + 0x5CU, 1.0f);
                mp2_wr_f32(ctx, base + 0x60U, 0.0f);
            }
        }
        N64Abi_MotionOverlaySet(ctx);
        return 1;
    case 0x8002C570U: /* Hu3DModelParentClear(mdl) / MotionOverlayClear */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                n64_wr8(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x06U, 0xFFU);
            }
        }
        N64Abi_MotionOverlayClear(ctx);
        return 1;
    case 0x8002C5E4U: /* Hu3DModelPtrCopy(dstMdl, srcMdl) */
        {
            s32 dst = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            s32 src = (s32)(s16)(ctx->r[5] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800FC834U);
            if (hmf_tbl != 0U && dst >= 0 && dst < N64_ABI_HMF_MAX && src >= 0 && src < N64_ABI_HMF_MAX) {
                u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)src * N64_HMF_STRIDE + 0x64U);
                n64_wr32(ctx, hmf_tbl + (u32)dst * N64_HMF_STRIDE + 0x64U, ptr);
            }
        }
        return 1;
    case 0x8002C8B8U: N64Abi_MotionCreateFromPtr(ctx); return 1;
    case 0x8002C9C0U: N64Abi_MotionSet(ctx); return 1;
    case 0x8002CA14U: N64Abi_MotionLenFromId(ctx); return 1;
    case 0x8002CA48U: N64Abi_BGColorSet(ctx); return 1;
    case 0x8002CD6CU: n64_wr8(ctx, 0x800F8C48U, ctx->r[4] & 0xFFU); return 1;
    case 0x8002CD78U: mp2_hmf_rgba_set(ctx, 2U); return 1;
    case 0x8002CDB4U: mp2_hmf_rgba_set(ctx, 6U); return 1;
    case 0x8002CDF0U: mp2_hmf_rgba_half_set(ctx); return 1;
    case 0x8002D0A0U: N64Abi_ModelAlphaSet(ctx); return 1;
    case 0x8002F2C4U: N64Abi_SpatialGridQueryInit(ctx); return 1;
    case 0x8002F848U: N64Abi_SpatialGridQueryNext(ctx); return 1;
    case 0x80030CD4U: N64Abi_MtxCopyF(ctx); return 1;
    case 0x8003EAF0U: /* Hu3DTexSizeGet(name, u16 *outWH) */
        if (ctx->r[5] != 0U) {
            n64_wr16(ctx, ctx->r[5] + 0U, 64U);
            n64_wr16(ctx, ctx->r[5] + 2U, 64U);
        }
        ctx->r[2] = 0U;
        return 1;

    case 0x80021160U: N64Abi_Hu3DAnimAttrSet(ctx); return 1;
    case 0x80021198U: N64Abi_Hu3DAnimBankSet(ctx); return 1;
    case 0x800211E8U: N64Abi_Hu3DAnimAlphaSet(ctx); return 1;
    case 0x80021250U: N64Abi_Hu3DAnimColorSet(ctx); return 1;
    case 0x800212A4U: N64Abi_Hu3DAnimReset(ctx); return 1;
    case 0x80029708U: n64_wr8(ctx, 0x800F94A4U, ctx->r[4] & 0xFFU); return 1; /* Hu3DModelDispLayerSet */
    case 0x8002F290U: N64Abi_SpatialGridAlloc(ctx); return 1; /* HuMemAllocPtrTable */

    case 0x80018D64U: N64Abi_Hu3DAnimCreateFile(ctx); return 1; /* Hu3DAnimCreateFile */
    case 0x80020EBCU: N64Abi_Hu3DAnimCreate(ctx); return 1; /* Hu3DAnimCreate */
    case 0x8002109CU: N64Abi_Hu3DAnimDup(ctx); return 1; /* Hu3DAnimDup */

    /* No-op 3D engine setup functions handled by MP4 */
    case 0x8002D274U: /* Hu3DShadowColorSet (shadow RGB, NOT model ambient) */
    case 0x80018E78U: /* Hu3DCamLightInit */
    case 0x80018F58U: /* Hu3DLightReset */
    case 0x80020D20U: /* Hu3DModelInit */
    case 0x80023124U: /* Hu3DAnimClose */
    case 0x80023DACU: /* Hu3DModelSubObjCopy */
    case 0x80025384U: /* Hu3DModelMtxGet */
    case 0x80025554U: /* Hu3DCharFaceSwap */
    case 0x80026D28U: /* HmfLightMaxSet */
    case 0x80026DACU: /* HmfLightColorSet */
    case 0x8002864CU: /* Hu3DModelClose */
    case 0x800298E8U: /* Hu3DModelObjAttrSet */
    case 0x8002A15CU: /* Hu3DModelVtxMorph */
    case 0x8002AC10U: /* Hu3DModelVtxScroll */
    case 0x8002BB4CU: /* Hu3DModelTexSwap */
        ctx->r[2] = 0U;
        return 1;
    case 0x8002A00CU: /* Hu3DModelRenderModeSet (m233 DynVtx + m249 player flag CharHook trigger) */
        N64Abi_DynVtxAttach(ctx, (s16)(ctx->r[4] & 0xFFFFU));
        N64Abi_M249AttachFlag(ctx);
        ctx->r[2] = 0U;
        return 1;
    case 0x8002BCA8U: N64Abi_ModelUVScroll(ctx); return 1; /* Hu3DModelUVScroll */
    case 0x8002BED4U: N64Abi_ModelObjUVScroll(ctx); return 1; /* Hu3DModelObjUVScroll */
    case 0x8002C59CU: /* Hu3DFogSet */
    case 0x8002C5D8U: /* Hu3DFogOff */
    case 0x8002D124U: /* Hu3DModelAmbSet */
    case 0x8002D1ECU: /* Hu3DModelColorInit */
    case 0x8002D2B4U: /* Hu3DModelScaleColorSet */
    case 0x8002D4D0U: /* Hu3DAnimInit */
    case 0x8002F1A4U: /* SpatialGridReset */
    case 0x8003C8E0U: /* Hu3DShadowProjectA */
    case 0x8003C984U: /* Hu3DShadowProjectB */
    case 0x8003DF08U: /* Hu3DTexRead */
        ctx->r[2] = 0U;
        return 1;
    case 0x8002C628U: N64Abi_ModelHookAttach(ctx); return 1; /* Hu3DModelAttachSubObj */
    case 0x8003D8F0U: N64Abi_TexAnimCreateFromPtr(ctx); return 1; /* Hu3DTexAnimCreateFromPtr */
    case 0x8003DBE8U: N64Abi_TexAnimAttach(ctx); return 1;        /* Hu3DTexAnimDup */
    case 0x8003E4F4U: N64Abi_TexAnimAttrSet(ctx); return 1;       /* Hu3DTexAnimAttrSet */
    case 0x8003E52CU:                                             /* Hu3DTexAnimBankSet */
    case 0x8003E560U:                                             /* Hu3DTexAnimFrameSetA */
    case 0x8003F57CU: N64Abi_TexAnimFrameSet(ctx); return 1;      /* Hu3DTexAnimFrameSet */
    case 0x8003E888U: N64Abi_TexAnimKill(ctx); return 1;          /* Hu3DTexAnimKill */

    /* ---- MP2 Player Library (All 24 Characters/Skins/Guests) ---- */
    case 0x800023CCU: /* Mp2PlayerGroundHeightGet(obj, x, y, z, Vec *normalOut) */
        {
            u32 obj = ctx->r[4];
            f32 qx = mp2_bits_to_f32(ctx->r[5]);
            f32 qy = mp2_bits_to_f32(ctx->r[6]);
            f32 qz = mp2_bits_to_f32(ctx->r[7]);
            u32 nrm_out = N64AbiArgStack32(ctx, 4);
            f32 best_y = -65536.0f;
            u8 hit_sid = 0xFFU;
            Vec best_nrm;
            s32 hit = mp2_stage_ground_query(ctx, obj, qx, qy, qz, &best_y, &best_nrm, &hit_sid);

            if (obj != 0U) {
                u32 wp = n64_rd32(ctx, obj + 0x50U);
                if (wp != 0U) {
                    n64_wr8(ctx, wp + 0x53U, hit ? (u32)hit_sid : 0xFFU);
                }
            }
            n64_wr8(ctx, 0x800BF798U, hit ? (u32)hit_sid : 0xFFU);
            if (hit && nrm_out != 0U) {
                mp2_wr_f32(ctx, nrm_out + 0U, best_nrm.x);
                mp2_wr_f32(ctx, nrm_out + 4U, best_nrm.y);
                mp2_wr_f32(ctx, nrm_out + 8U, best_nrm.z);
            }
            n64_set_f32(ctx, 0, best_y);
        }
        return 1;
    case 0x80006F34U: /* Mp2PlayerWallCollision(obj, f32 sphere[4], u32 flags) */
        {
            u32 obj = ctx->r[4];
            u32 sph = ctx->r[5];
            s32 hit = 0;
            u8 hit_sid = 0xFFU;

            if (sph != 0U) {
                f32 sx = mp2_rd_f32(ctx, sph + 0U);
                f32 sy = mp2_rd_f32(ctx, sph + 4U);
                f32 sz = mp2_rd_f32(ctx, sph + 8U);
                f32 srad = mp2_rd_f32(ctx, sph + 12U);
                hit = mp2_stage_wall_collision(ctx, obj, sx, sy, sz, srad, NULL, NULL, &hit_sid);
            }
            n64_wr8(ctx, 0x800FD7F4U, hit ? (u32)hit_sid : 0xFFU);
            n64_wr16(ctx, 0x800BF796U, hit ? 1U : 0U);
            ctx->r[2] = hit ? 1U : 0U;
        }
        return 1;
    case 0x80007790U: mp2_player_tick_common(ctx); return 1;
    case 0x8000BDC4U: mp2_player_submodel_attach(ctx); return 1;
    case 0x8000BE74U: mp2_player_work_set(ctx, 0x38U); return 1;
    case 0x8000BE8CU: mp2_player_work_set(ctx, 0x08U); return 1;
    case 0x8000BE98U: mp2_player_work_set(ctx, 0x0CU); return 1;
    case 0x8000BEA4U: mp2_player_work_set(ctx, 0x10U); return 1;
    case 0x8000BEB0U: mp2_player_work_set(ctx, 0x48U); return 1;
    case 0x8000BEBCU: mp2_player_work_set(ctx, 0x34U); return 1;
    case 0x8000BEC8U: mp2_player_work_set(ctx, 0x64U); return 1;
    case 0x8000BEF8U: mp2_player_col_flag_set(ctx); return 1;
    case 0x8000BF24U: /* Mp2PlayerBoundsSet08(obj, topY, minX, minZ, maxX, maxZ) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x06U, (u16)(n64_rd16u(ctx, wp + 0x06U) | 0x0008U));
                n64_wr32(ctx, wp + 0x14U, ctx->r[5]);
                n64_wr32(ctx, wp + 0xA0U, ctx->r[6]);
                n64_wr32(ctx, wp + 0xA4U, ctx->r[7]);
                n64_wr32(ctx, wp + 0xA8U, N64AbiArgStack32(ctx, 4));
                n64_wr32(ctx, wp + 0xACU, N64AbiArgStack32(ctx, 5));
            }
        }
        return 1;
    case 0x8000BF54U: /* Mp2PlayerBoundsSet10 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x06U, (u16)(n64_rd16u(ctx, wp + 0x06U) | 0x0010U));
                n64_wr32(ctx, wp + 0x14U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x98U, ctx->r[6]);
                n64_wr32(ctx, wp + 0xA0U, ctx->r[7]);
                n64_wr32(ctx, wp + 0xA4U, N64AbiArgStack32(ctx, 4));
                n64_wr32(ctx, wp + 0xA8U, N64AbiArgStack32(ctx, 5));
                n64_wr32(ctx, wp + 0xACU, N64AbiArgStack32(ctx, 6));
            }
        }
        return 1;
    case 0x8000BF8CU: /* Mp2PlayerBoundsSet20 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x06U, (u16)(n64_rd16u(ctx, wp + 0x06U) | 0x0020U));
                n64_wr32(ctx, wp + 0x14U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x9CU, ctx->r[6]);
            }
        }
        return 1;
    case 0x8000BFA8U: /* Mp2PlayerBoundsSet40 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x06U, (u16)(n64_rd16u(ctx, wp + 0x06U) | 0x0040U));
                n64_wr32(ctx, wp + 0x14U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x98U, ctx->r[6]);
                n64_wr32(ctx, wp + 0x9CU, ctx->r[7]);
            }
        }
        return 1;
    case 0x8000BFC8U: mp2_player_flag_or(ctx, 0x0080U); return 1;
    case 0x8000BFDCU: mp2_player_flag_or(ctx, 0x0100U); return 1;
    case 0x8000BFF0U: mp2_player_flag_or(ctx, 0x0200U); return 1;
    case 0x8000C004U: mp2_player_flag_or(ctx, 0x0400U); return 1;
    case 0x8000C018U: /* Mp2PlayerModeSet */
        n64_wr8(ctx, 0x800BF794U, ctx->r[4] & 0xFFU);
        return 1;
    case 0x8000C024U: N64Abi_PlayerFlagSet(ctx); return 1;
    case 0x8000C2A0U: N64Abi_PlayerAnimAttachSlot(ctx); return 1;
    case 0x8000C36CU: N64Abi_omSetRot(ctx); return 1;
    case 0x8000C37CU: N64Abi_omSetSca(ctx); return 1;
    case 0x8000C690U: N64Abi_FXAllStop(ctx); return 1;
    case 0x8000CC74U: /* Mp2PlayerFaceInit(obj, a1, a2) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr8(ctx, wp + 0x5AU, ctx->r[5] & 0xFFU);
                n64_wr8(ctx, wp + 0x5BU, ctx->r[6] & 0xFFU);
            }
        }
        return 1;
    case 0x8000CDC8U: mp2_player_stick_avg(ctx); return 1;
    case 0x8000DA2CU: N64Abi_Vec2NormDot(ctx); return 1;
    case 0x8000DC10U: mp2_col_bounds_check_xz(ctx); return 1;
    case 0x8000E0C0U: mp2_player_cb_set(ctx); return 1;
    case 0x80018FF0U: ctx->r[2] = mp2_player_mot_id_get(ctx, ctx->r[4]); return 1;
    case 0x80019000U: mp2_player_mot_flag_update(ctx); return 1;
    case 0x80019B70U: /* Mp2PlayerMotIdCheck(obj, u16 id) -> 1 if match */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            ctx->r[2] = (wp != 0U && n64_rd16u(ctx, wp + 0xDAU) == (ctx->r[5] & 0xFFFFU)) ? 1U : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x80019CA4U: mp2_player_mot_set_ex(ctx); return 1;
    case 0x80059FD0U: mp2_player_rank_get(ctx); return 1;
    case 0x8000C35CU: N64Abi_omSetTra(ctx); return 1;
    case 0x8000C38CU: n64_wr32(ctx, 0x800BF790U, 0U); return 1;
    case 0x8000C398U: n64_wr32(ctx, 0x800BF790U, 2U); return 1;
    case 0x8000C3A8U: n64_wr32(ctx, 0x800BF790U, 3U); return 1;
    case 0x8000C3B8U: n64_wr32(ctx, 0x800BF790U, 1U); return 1;
    case 0x8000C3C8U:
        n64_wr32(ctx, 0x800F8FD0U, n64_rd32(ctx, 0x800BF790U));
        return 1;
    case 0x8000C578U: n64_wr8(ctx, 0x800BF799U, ctx->r[4] & 0xFFU); return 1;
    case 0x800191D4U: N64Abi_PlayerEffectSpawn(ctx); return 1;
    case 0x80019378U: N64Abi_Mp2PlayerMotTick(ctx); return 1;
    case 0x8000C460U: N64Abi_PlayerLibInit(ctx); return 1;
    case 0x8000C6FCU: N64Abi_PlayerCreate(ctx); return 1;
    case 0x80019B9CU: N64Abi_PlayerMotionSet(ctx); return 1;
    case 0x80019E04U: mp2_player_mot_swap(ctx); return 1;
    case 0x80019E84U:
    case 0x80019F0CU:
    case 0x8001A12CU: N64Abi_PlayerMotionRegister(ctx); return 1;

    /* ---- MP2 Board / Duel Actor & Coin Helpers ---- */
    case 0x80042BE0U: /* VecDirToYawDeg */
        if (ctx->r[4] != 0U) {
            n64_set_f32(ctx, 0, mp2_vec_dir_to_yaw_f(
                mp2_rd_f32(ctx, ctx->r[4] + 0U), mp2_rd_f32(ctx, ctx->r[4] + 8U)));
        } else {
            n64_set_f32(ctx, 0, -1.0f);
        }
        return 1;
    case 0x80042D38U: mp2_vec_norm_safe_z(ctx, ctx->r[4]); return 1;
    case 0x800433D8U: /* Mp2BoardActorSysInit */
        n64_wr32(ctx, 0x800DF3A0U, 0U);
        n64_wr16(ctx, 0x800DF3A4U, 0U);
        n64_wr16(ctx, 0x80101330U, 1U);
        return 1;
    case 0x8004344CU: ctx->r[2] = mp2_board_actor_alloc_raw(ctx); return 1;
    case 0x800437F8U:
        ctx->r[2] = mp2_board_actor_create_raw(ctx, ctx->r[4], N64AbiArgStack32(ctx, 4));
        return 1;
    case 0x80043900U: mp2_board_actor_sync_tick(ctx); return 1;
    case 0x80043DACU: ctx->r[2] = 0U; return 1; /* Mp2BoardActorStaticize */
    case 0x800442DCU: /* Mp2BoardActorFlagClear8 */
        if (ctx->r[4] != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, ctx->r[4] + 0x0AU);
            n64_wr16(ctx, ctx->r[4] + 0x0AU, (u16)(fl & 0xFFF7U));
        }
        return 1;
    case 0x80044494U: mp2_board_actor_mot_set(ctx); return 1;
    case 0x80044530U: mp2_board_actor_mot_shift(ctx); return 1;
    case 0x800446B4U: /* Mp2BoardActorTurnToVec(actor, Vec *target, s32 frames) */
        if (ctx->r[4] != 0U && ctx->r[5] != 0U) {
            mp2_vec_dir_norm(ctx, ctx->r[4] + 0x0CU, ctx->r[5], ctx->r[4] + 0x18U);
        }
        return 1;
    case 0x8005321CU: /* BoardCamFovParams */
        n64_wr32(ctx, 0x800CC218U, ctx->f[12]);
        n64_wr32(ctx, 0x800CC214U, ctx->f[14]);
        return 1;
    case 0x80056658U: mp2_vec_dir_norm(ctx, ctx->r[4], ctx->r[5], ctx->r[6]); return 1;
    case 0x800581A0U: /* BoardFxSlotReset */
        {
            u32 k;
            for (k = 0U; k < 32U; k++) {
                n64_wr32(ctx, 0x80101178U + k * 4U, 0U);
            }
        }
        return 1;
    case 0x800593C0U: /* BoardObjTableReset */
        {
            u32 k;
            for (k = 0U; k < 16U; k++) {
                n64_wr32(ctx, 0x800FDCD8U + k * 12U + 4U, 0U);
                n64_wr32(ctx, 0x800FDCD8U + k * 12U + 8U, 0U);
            }
        }
        return 1;
    case 0x80059400U: mp2_cleanup_board_objs(ctx); return 1;
    case 0x8005AB50U: /* BoardActorFaceSet */
        if (ctx->r[4] != 0U) {
            u32 om_obj = n64_rd32(ctx, ctx->r[4] + 0x3CU);
            if (om_obj != 0U) {
                n64_wr8(ctx, om_obj + 0x4DU, ctx->r[5] & 0xFFU);
                n64_wr8(ctx, om_obj + 0x4EU, ctx->r[6] & 0xFFU);
            }
        }
        return 1;
    case 0x8005A5E8U:
        {
            N64F32Bits sb;
            sb.u = ctx->r[6];
            ctx->r[2] = mp2_actor_move_toward(ctx, ctx->r[4], ctx->r[5], sb.s,
                (ctx->r[4] != 0U) ? (ctx->r[4] + 0x18U) : 0U);
        }
        return 1;
    case 0x8005A624U:
        {
            N64F32Bits sb;
            sb.u = ctx->r[6];
            ctx->r[2] = mp2_actor_move_toward(ctx, ctx->r[4], ctx->r[5], sb.s, ctx->r[7]);
        }
        return 1;
    case 0x8005A718U: mp2_path_create(ctx); return 1;
    case 0x8005A778U: mp2_path_step(ctx); return 1;
    case 0x8005A7E8U: mp2_actor_turn_toward(ctx); return 1;
    case 0x8005DC30U: ctx->r[2] = (u32)(s32)(s16)n64_rd16s(ctx, 0x800F93C6U); return 1;
    case 0x8005DC3CU: ctx->r[2] = mp2_gw_player_ptr(ctx, (s32)ctx->r[4]); return 1;
    case 0x8005DCC8U: mp2_gw_coin_add(ctx); return 1;
    case 0x8005DD38U: mp2_gw_coin_check(ctx); return 1;
    case 0x8005DFE8U: mp2_board_player_actor_create(ctx); return 1;
    case 0x8005E2B8U: /* Mp2BoardPlayerActorsClear */
        {
            s32 k;
            for (k = 0; k < 4; k++) {
                u32 gp = mp2_gw_player_ptr(ctx, k);
                if (gp != 0U) {
                    n64_wr32(ctx, gp + 0x24U, 0U);
                }
            }
        }
        return 1;
    case 0x80060D94U: /* BoardBannerKill */
        n64_wr16(ctx, 0x800E1D3EU, 0xFFFFU);
        n64_wr16(ctx, 0x800E1D40U, 0xFFFFU);
        return 1;
    case 0x8006135CU:
    case 0x800614B4U: mp2_gw_coin_add(ctx); return 1; /* Mp2CoinAnimateAdd */
    case 0x80050A30U: /* BoardFxTableInit */
    case 0x80050AE0U: /* BoardFxNoopA */
        ctx->r[2] = 0U;
        return 1;
    case 0x80050E00U: /* BoardBgLoad(bgId) */
        mp2_bg_load_or_color(ctx, ctx->r[4], 0);
        return 1;
    case 0x80050E1CU: /* BoardBgFree */
        mp2_bg_free(ctx);
        return 1;
    case 0x80057534U: /* HuWinPopIn */
    case 0x8005762CU: /* HuWinPopOut */
    case 0x80057730U: /* HuWinWaitPlayer */
    case 0x80057A78U: /* HuWinWaitPlayers */
        ctx->r[2] = 0U;
        return 1;
    case 0x8005AA48U: /* BoardActorModelHook */
        mp2_board_actor_model_hook(ctx);
        return 1;
    case 0x8005ABC0U: /* BoardFaceInit */
    case 0x8005ACD0U: /* BoardFaceSwap */
    case 0x8005FE10U: /* BoardHudInit */
    case 0x80060034U: /* BoardHudColor */
    case 0x800600F8U: /* BoardHudPosSet */
    case 0x800601A0U: /* BoardHudPos */
    case 0x80060C4CU: /* BoardBannerShow */
        ctx->r[2] = 0U;
        return 1;

    /* ---- Esprites & Standard Sprites ---- */
    case 0x8001A2F8U: N64Abi_EsprReadFile(ctx); return 1;
    case 0x8001A340U: ctx->r[2] = 0U; return 1; /* EsprPaletteColorScale */
    case 0x8001A614U: N64Abi_EsprDispOn(ctx); return 1;
    case 0x8001A654U: N64Abi_EsprDispOff(ctx); return 1;
    case 0x8001A694U: N64Abi_EsprPosSet(ctx); return 1;
    case 0x8001A6BCU: N64Abi_EsprAlphaSet(ctx); return 1;
    case 0x8001A708U: N64Abi_EsprAttrSet(ctx); return 1;
    case 0x8001A748U: N64Abi_EsprAttrReset(ctx); return 1;
    case 0x8001A788U: N64Abi_EsprPrioSet(ctx); return 1;
    case 0x8001A810U:
    case 0x8001A854U: N64Abi_EsprBankSet(ctx); return 1;
    case 0x8001A91CU: N64Abi_EsprScaleSet(ctx); return 1;
    case 0x8001AAACU: N64Abi_InitEspriteSlot(ctx); return 1;
    case 0x8007F8B0U: N64Abi_HuSprGrpKill(ctx); return 1;
    case 0x8007FA6CU: N64Abi_HuSprGrpCreate(ctx); return 1;
    case 0x80081AD0U: N64Abi_HuSprPosSet(ctx); return 1;
    case 0x80081C84U: N64Abi_HuSpr3DPosSet(ctx); return 1;
    case 0x80082040U: N64Abi_HuSpr3DPosScaleSet(ctx); return 1;
    case 0x80082160U: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x8008218CU: N64Abi_HuSprMemberSet(ctx); return 1;
    case 0x8008221CU: N64Abi_HuSprSpeedSet(ctx); return 1;
    case 0x8008225CU: N64Abi_HuSprReset(ctx); return 1;
    case 0x800822A8U: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x800822FCU: N64Abi_HuSprAnimGet(ctx); return 1;
    case 0x80082340U: N64Abi_HuSprScaleSet(ctx); return 1;
    case 0x80082384U: N64Abi_HuSprPriSet(ctx); return 1;
    case 0x800823DCU: N64Abi_HuSprAttrReset(ctx); return 1;
    case 0x80082418U:
        /* MP2 3D-space item sprites (e.g. m205 Give Me a Brake 0x04005828) set bit 0x4000
         * alongside 0x04000000; clear 0x4000 so N64Abi_HuSprAttrSet does not hide them on
         * background draw_no 0x7F behind the opaque 3D train. */
        if ((ctx->r[6] & 0x04004000U) == 0x04004000U) {
            u32 saved_attr = ctx->r[6];
            ctx->r[6] = saved_attr & ~0x4000U;
            N64Abi_HuSprAttrSet(ctx);
            ctx->r[6] = saved_attr;
            return 1;
        }
        N64Abi_HuSprAttrSet(ctx);
        return 1;
    case 0x80082488U: N64Abi_HuSprTPLvlSet(ctx); return 1;
    case 0x800824B4U: N64Abi_HuSprColorAlphaSet(ctx); return 1;
    case 0x800824F4U: N64Abi_HuSprParentSet(ctx); return 1;
    case 0x80082550U: N64Abi_HuSprGet(ctx); return 1;
    case 0x80082800U: N64Abi_HuSprAnimRead(ctx); return 1;

    /* ---- Game Messages, HUD & Wipes ---- */
    case 0x800691FCU:
        N64Abi_GMesCreate(ctx);
        n64_wr16(ctx, 0x800F9508U, 0x005AU);
        return 1;
    case 0x80069538U: N64Abi_GMesStatGet(ctx); return 1;
    case 0x800695D8U: /* GMesSlotTimerSet(s16 slot, s16 val) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            s16 val = (s16)(ctx->r[5] & 0xFFFFU);
            if (val == -1) {
                val = 0x7FFF;
            }
            if (slot >= 0 && slot < 8) {
                n64_wr16(ctx, 0x800F9576U + (u32)slot * 0x74U, (u16)val);
            }
        }
        return 1;
    case 0x8006961CU: /* GMesSlotPosSet(s16 slot, f32 x, f32 y) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (slot >= 0 && slot < 8) {
                n64_wr32(ctx, 0x800F95D0U + (u32)slot * 0x74U, ctx->r[5]);
                n64_wr32(ctx, 0x800F95D4U + (u32)slot * 0x74U, ctx->r[6]);
            }
        }
        return 1;
    case 0x80069654U: /* GMesSlotClose(s16 slot) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (slot >= 0 && slot < 8) {
                u32 addr_st = 0x800F9571U + (u32)slot * 0x74U;
                if (n64_rd8u(ctx, addr_st) != 0U) {
                    n64_wr8(ctx, addr_st, 4U);
                }
            }
        }
        return 1;
    case 0x800696E4U: mp2_gmes_finish_check(ctx); return 1;
    case 0x80069764U:
        n64_wr16(ctx, 0x800F9508U, ctx->r[4] & 0xFFFFU);
        return 1;
    case 0x80069770U: ctx->r[2] = 0U; return 1; /* GMesClose */
    case 0x8006D4D0U: N64Abi_GMesTimerSet(ctx); return 1;
    case 0x8006D518U: N64Abi_GMesTimerKill(ctx); return 1;
    case 0x8008DACCU: /* HuWinMesMaxSizeGet(n, s16 outWH[2], ...) */
        if (ctx->r[5] != 0U) {
            n64_wr16(ctx, ctx->r[5] + 0U, 64U);
            n64_wr16(ctx, ctx->r[5] + 2U, 24U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x8007273CU: /* HuFontPreload */
    case 0x80088640U: /* HuWinInit */
    case 0x800888A8U: /* HuWinCreate */
    case 0x800890CCU: /* HuWinMesSet */
    case 0x80089284U: /* HuWinAttrSet */
    case 0x800892D8U: /* HuWinAttrGet */
    case 0x80089308U: /* HuWinInsertMesSet */
    case 0x80089A48U: /* HuWinSpeedSet */
    case 0x80089B2CU: /* HuWinAlphaSet */
    case 0x8008AD44U: /* HuWinWait */
    case 0x8008CCA8U: /* HuWinKill */
    case 0x8008CE5CU: /* HuWinAllKill */
    case 0x8008D59CU: /* HuWinPadMaskSet */
    case 0x8008D88CU: /* HuWinNoop */
    case 0x8008D974U: /* HuWinInsertLenCalc */
        ctx->r[2] = 0U;
        return 1;
    case 0x8008F544U: N64Abi_WipeCreateIn(ctx); return 1;
    case 0x8008F5ACU: N64Abi_WipeCreateOut(ctx); return 1;
    case 0x8008F618U: N64Abi_WipeStatGet(ctx); return 1;
    case 0x8008F624U: N64Abi_WipeColorSet(ctx); return 1;

    /* ---- Audio ---- */
    case 0x800732B0U: N64Abi_VoicePlay(ctx); return 1;
    case 0x800732FCU: ctx->r[2] = 0U; return 1; /* AnnouncerVoiceNoop */
    case 0x80079390U: N64Abi_SeqPlay(ctx); return 1;
    case 0x80079464U: N64Abi_SeqStop(ctx); return 1;
    case 0x800794A8U: N64Abi_SeqFadeOut(ctx); return 1;
    case 0x800794F0U: /* SeqAuxNoop */
    case 0x80079518U: /* SeqVolSet */
    case 0x80079574U: /* SeqStatGet */
    case 0x80079684U: /* FXAuxNoop */
        ctx->r[2] = 0U;
        return 1;
    case 0x8007959CU:
    case 0x8007975CU: N64Abi_FXPlay(ctx); return 1;
    case 0x800795D8U: N64Abi_FXVolSet(ctx); return 1;
    case 0x80079614U: N64Abi_FXAllFadeOut(ctx); return 1;
    case 0x800796F0U: N64Abi_FXPitchSet(ctx); return 1;
    case 0x80079718U: N64Abi_CharFXPlay(ctx); return 1;
    case 0x80079798U: N64Abi_FXPlayerPlay(ctx); return 1;
    case 0x800797DCU: N64Abi_CharFXPlayerPlay(ctx); return 1;
    case 0x80079848U: N64Abi_FXStop(ctx); return 1;
    case 0x80079868U: N64Abi_FXAllStop(ctx); return 1;
    case 0x800798F8U:
    case 0x800799A4U: N64Abi_FXFadeOut(ctx); return 1;

    /* ---- Data & Memory ---- */
    case 0x80017680U:
    case 0x800176E4U: N64Abi_DataRead(ctx); return 1;
    case 0x80017800U:
    case 0x80040DC8U: N64Abi_DataFree(ctx); return 1;
    case 0x80027138U: N64Abi_MemAlloc(ctx); return 1;
    case 0x80027154U: N64Abi_MemAllocTag(ctx); return 1;
    case 0x800271D8U: N64Abi_MemFree(ctx); return 1;
    case 0x80040DA4U: N64Abi_MemAlloc(ctx); return 1;

    /* ---- Math, Matrix, Libc & OS ---- */
    case 0x80018AFCU: N64Abi_rand8(ctx); return 1;
    case 0x8002D958U: N64Abi_AngleWrap360(ctx); return 1;
    case 0x8002D9ACU: N64Abi_VecNormalize(ctx); return 1;
    case 0x8002DA3CU: N64Abi_CalcTriNormalS16(ctx); return 1;
    case 0x8002DBA4U: N64Abi_CalcTriPlaneY(ctx); return 1;
    case 0x800A2470U: N64Abi_osVirtualToPhysical(ctx); return 1;
    case 0x800A24D0U: N64Abi_cosf(ctx); return 1;
    case 0x800A29A0U: N64Abi_guLookAt(ctx); return 1;
    case 0x800A3D80U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x800A3F10U: N64Abi_guMtxCatL(ctx); return 1;
    case 0x800A4150U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x800A4890U: N64Abi_rand16(ctx); return 1;
    case 0x800A4FA0U: N64Abi_sinf(ctx); return 1;
    case 0x800A5140U: N64Abi_guTranslateF(ctx); return 1;
    case 0x800A5210U: N64Abi_bcopy(ctx); return 1;
    case 0x800A5530U: N64Abi_bzero(ctx); return 1;
    case 0x800A5610U: N64Abi_strlen(ctx); return 1;
    case 0x800A5634U: N64Abi_memcpy(ctx); return 1;
    case 0x800A5660U: N64Abi_sprintf(ctx); return 1;
    case 0x800A56F0U: N64Abi_osSyncPrintf(ctx); return 1;
    case 0x800A73C0U: ctx->r[2] = 0U; return 1; /* osViBlack */
    case 0x800AD230U:
    case 0x800B1830U: N64Abi_sqrtf(ctx); return 1;
    case 0x800B0D98U: N64Abi_fmod(ctx); return 1;
    case 0x800B0EF0U: N64Abi_memset(ctx); return 1;
    case 0x800B0FD0U: N64Abi_strcmp(ctx); return 1;
    case 0x800B1820U: N64Abi_sqrt(ctx); return 1;
    case 0x800B1960U: N64Abi_guLookAtF(ctx); return 1;
    case 0x800B1F50U: N64Abi_guTranslateF(ctx); return 1;
    case 0x800B1FA0U: N64Abi_guTranslate(ctx); return 1;
    case 0x800B2060U: N64Abi_guRotateRPYF(ctx); return 1;
    case 0x800B3040U: N64Abi_guMtxF2L(ctx); return 1;
    case 0x800B3160U: N64Abi_VecSet(ctx); return 1;
    case 0x800B3170U: N64Abi_VecCopy(ctx); return 1;
    case 0x800B31C0U: N64Abi_VecAdd(ctx); return 1;
    case 0x800B3200U: N64Abi_VecSub(ctx); return 1;
    case 0x800B3240U: N64Abi_VecScale(ctx); return 1;
    case 0x800B33B0U: N64Abi_VecLength(ctx); return 1;
    case 0x800B33E0U: N64Abi_VecNormalize(ctx); return 1;
    case 0x800B34B0U: N64Abi_VecDist(ctx); return 1;
    case 0x800B3500U: N64Abi_VecDot(ctx); return 1;
    case 0x800B3530U: N64Abi_VecCross(ctx); return 1;
    case 0x800B37C0U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x800B6410U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x800B75A8U: N64Abi_atan2df(ctx); return 1;
    case 0x800B75D0U: N64Abi_cosd(ctx); return 1;
    case 0x800B7890U: N64Abi_cosdf(ctx); return 1;
    case 0x800B8070U: N64Abi_sincosdf(ctx); return 1;
    case 0x800B80D0U: N64Abi_sind(ctx); return 1;
    case 0x800B83C0U: N64Abi_sindf(ctx); return 1;

    /* ---- Pass 4: Remaining 106 ROM-Verified MP2 Syscalls ---- */
    case 0x80000530U: N64Abi_PlayerTickCommon(ctx); return 1;
    case 0x80002A28U: mp2_player_step_move(ctx); return 1;
    case 0x8000312CU: mp2_player_step_move_yaw(ctx); return 1;
    case 0x80003910U: /* Mp2PlayerYOrFallback(omObjData *obj, f32 fallback) */
        {
            u32 obj = ctx->r[4];
            N64F32Bits fb;
            f32 res;
            fb.u = ctx->r[5];
            res = fb.s;
            if (obj != 0U) {
                u32 w = n64_rd32(ctx, obj + 0x50U);
                if (w != 0U) {
                    u32 idx = n64_rd8u(ctx, w + 0x53U);
                    if ((n64_rd8u(ctx, w + idx) & 2U) == 0U) {
                        res = mp2_rd_f32(ctx, obj + 0x1CU);
                    }
                }
            }
            n64_set_f32(ctx, 0, res);
        }
        return 1;
    case 0x8000776CU: /* Mp2PlayerPosSave(omObjData *obj) */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, 0x800D5760U, n64_rd32(ctx, ctx->r[4] + 0x18U));
            n64_wr32(ctx, 0x800D5764U, n64_rd32(ctx, ctx->r[4] + 0x1CU));
            n64_wr32(ctx, 0x800D5768U, n64_rd32(ctx, ctx->r[4] + 0x20U));
        }
        return 1;
    case 0x80009684U: mp2_player_wind_add(ctx); return 1;
    case 0x8000BED4U: mp2_player_work_set(ctx, 0x68U); return 1;
    case 0x8000C56CU: /* Mp2PlayerSfxModeSet(u8 v) */
        n64_wr8(ctx, 0x800BF79AU, ctx->r[4] & 0xFFU);
        return 1;
    case 0x8000C584U: mp2_player_sfx_trigger(ctx, 0); return 1;
    case 0x8000C610U: mp2_player_sfx_trigger(ctx, 1); return 1;
    case 0x8000CE80U: N64Abi_StickClamp60(ctx); return 1;
    case 0x8000D2F8U: mp2_col_cache_mtx_build(ctx); return 1;
    case 0x8000D434U: mp2_col_local_xform(ctx); return 1;
    case 0x8000D900U: mp2_player_carry_start(ctx); return 1;
    case 0x80017820U: /* HuDataFreeNullSafe */
        if (ctx->r[4] != 0U) {
            N64Abi_DataFree(ctx);
        }
        return 1;
    case 0x80019114U: mp2_model_hide_if_mot_ended(ctx, ctx->r[4] & 0xFFU); return 1;
    case 0x80019178U: /* Mp2ObjHideEndedSubmodels(omObjData *obj) */
        if (ctx->r[4] != 0U) {
            u32 cnt = n64_rd16u(ctx, ctx->r[4] + 0x3CU);
            u32 mdls = n64_rd32(ctx, ctx->r[4] + 0x40U);
            u32 i;
            if (mdls != 0U) {
                for (i = 3U; i < 9U && i < cnt; i++) {
                    mp2_model_hide_if_mot_ended(ctx, n64_rd8u(ctx, mdls + i * 2U + 1U));
                }
            }
        }
        return 1;
    case 0x800192E4U: /* Mp2PlayerMotApply2C(omObjData *obj) */
        if (ctx->r[4] != 0U) {
            u32 mdls = n64_rd32(ctx, ctx->r[4] + 0x40U);
            u32 mtns = n64_rd32(ctx, ctx->r[4] + 0x48U);
            if (mdls != 0U && mtns != 0U) {
                u32 saved_r4 = ctx->r[4];
                u32 saved_r5 = ctx->r[5];
                ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdls);
                ctx->r[5] = n64_rd16u(ctx, mtns + 0x2CU) & 0x3FFFU;
                N64Abi_MotionSet(ctx);
                ctx->r[4] = saved_r4;
                ctx->r[5] = saved_r5;
            }
        }
        return 1;
    case 0x80019644U: mp2_player_squish_tick(ctx); return 1;
    case 0x80019B28U: /* Mp2PlayerStatusOr(omObjData *obj, u8 bits) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x50U, n64_rd16u(ctx, wp + 0x50U) | (ctx->r[5] & 0xFFU));
                n64_wr16(ctx, wp + 0xA8U, 0U);
            }
        }
        return 1;
    case 0x8001A7C8U: N64Abi_EsprSpeedSet(ctx); return 1;
    case 0x8001A89CU: N64Abi_EsprReset(ctx); return 1;
    case 0x8001A96CU: N64Abi_EsprColorSet(ctx); return 1;
    case 0x8001AA08U: /* EsprAnimParamSet(u16 id, s16 a1, s16 a2, s16 a3) */
        {
            u32 tbl = n64_rd32(ctx, 0x800F93FCU);
            u32 slot = ctx->r[4] & 0xFFFFU;
            if (tbl != 0U && slot < N64_ABI_ESPR_MAX) {
                u32 e = tbl + slot * 0x24U;
                n64_wr16(ctx, e + 0x00U, n64_rd16u(ctx, e + 0x00U) | 2U);
                n64_wr16(ctx, e + 0x1CU, ctx->r[5] & 0xFFFFU);
                if ((s16)(ctx->r[6] & 0xFFFFU) > 0) {
                    n64_wr16(ctx, e + 0x1EU, ctx->r[6] & 0xFFFFU);
                }
                n64_wr16(ctx, e + 0x20U, ctx->r[7] & 0xFFFFU);
            }
        }
        return 1;
    case 0x8001AC44U: N64Abi_EsprKill(ctx); return 1;
    case 0x8001B170U: N64Abi_MtxInvAffine4x4F(ctx); return 1;
    case 0x8001B434U: mp2_tri_sphere_proj(ctx); return 1;
    case 0x800209C4U: mp2_cam_world_to_screen(ctx); return 1;
    case 0x800211C0U: /* Hu3DAnimFlagGet(s16 id) */
        {
            s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 tbl = n64_rd32(ctx, 0x800F86D8U);
            ctx->r[2] = (tbl != 0U && id >= 0 && id < 64) ? n64_rd16u(ctx, tbl + (u32)id * 36U + 4U) : 0U;
        }
        return 1;
    case 0x800231D8U:
    case 0x800232FCU: N64Abi_MotCacheCreate(ctx); return 1;
    case 0x80023A08U: N64Abi_MotCachePose(ctx); return 1;
    case 0x80023D74U: /* Hu3DMotCacheFree(void *p) */
        if (ctx->r[4] != 0U) {
            u32 p = ctx->r[4];
            u32 p8 = n64_rd32(ctx, p + 8U);
            u32 p4 = n64_rd32(ctx, p + 4U);
            if (p8 != 0U) { ctx->r[4] = p8; N64Abi_DataFree(ctx); }
            if (p4 != 0U) { ctx->r[4] = p4; N64Abi_DataFree(ctx); }
            ctx->r[4] = p;
            N64Abi_DataFree(ctx);
        }
        return 1;
    case 0x800260A4U: N64Abi_MtxInvCatF(ctx); return 1;
    case 0x8002662CU: N64Abi_SplineEvalF(ctx); return 1;
    case 0x8002DB3CU: N64Abi_EdgeCrossXZ(ctx); return 1;
    case 0x8003B6E8U: /* Hu3DModelMotTimeResetA4(Hmf *h) */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0xA4U, 0U);
        }
        return 1;
    case 0x8003F710U: N64Abi_GfxLoadTexTile(ctx); return 1;
    case 0x80040E98U: N64Abi_MemFree(ctx); return 1;
    case 0x80042E44U: N64Abi_VecRotateYDeg(ctx); return 1;
    case 0x80043510U: mp2_board_npc_create(ctx); return 1;
    case 0x80043F7CU: mp2_board_actor_clone(ctx); return 1;
    case 0x80044258U: mp2_board_actor_show(ctx); return 1;
    case 0x80049ED4U: mp2_board_follow_create(ctx); return 1;
    case 0x80049F90U: /* Mp2BoardFollowEnd(void *w) */
        if (ctx->r[4] != 0U) {
            n64_wr16(ctx, ctx->r[4] + 0x1EU, n64_rd16u(ctx, ctx->r[4] + 0x1EU) | 1U);
        }
        return 1;
    case 0x80049FA0U: /* Mp2BoardFollowFlagClear */
        n64_wr16(ctx, 0x800DF650U, 0U);
        return 1;
    case 0x80054018U: /* Mp2ScrollBgPosSet(s16 x, s16 y) */
        n64_wr16(ctx, 0x800DF9C2U, ctx->r[4] & 0xFFFFU);
        n64_wr16(ctx, 0x800DF9C4U, ctx->r[5] & 0xFFFFU);
        if (mp2_bg_espr >= 0 && mp2_bg_is_scroll) {
            u32 sr4 = ctx->r[4];
            u32 sr5 = ctx->r[5];
            u32 sr6 = ctx->r[6];
            s32 sx = 160 - (s32)(s16)(sr4 & 0xFFFFU);
            s32 sy = 120 - (s32)(s16)(sr5 & 0xFFFFU);
            ctx->r[4] = (u32)(s32)mp2_bg_espr;
            ctx->r[5] = (u32)sx;
            ctx->r[6] = (u32)sy;
            N64Abi_EsprPosSet(ctx);
            ctx->r[4] = sr4;
            ctx->r[5] = sr5;
            ctx->r[6] = sr6;
        }
        return 1;
    case 0x80054040U: /* Mp2ScrollBgScaleOffsetSet(s16 x, s16 y) */
        {
            f32 sc = mp2_rd_f32(ctx, 0x800E18BCU);
            f32 x = (f32)(s16)(ctx->r[4] & 0xFFFFU);
            f32 y = (f32)(s16)(ctx->r[5] & 0xFFFFU);
            if (sc == 0.0f) {
                sc = 1.0f;
            }
            mp2_wr_f32(ctx, 0x800E18A0U, x / sc + 160.0f);
            mp2_wr_f32(ctx, 0x800E18A4U, y / sc + 120.0f);
        }
        return 1;
    case 0x80059120U: /* Mp2ActorMoveTargetSet(void *a, f32 target, f32 step) */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0x34U, ctx->r[5]);
            n64_wr32(ctx, ctx->r[4] + 0x38U, ctx->r[6]);
        }
        return 1;
    case 0x80059158U: /* Mp2ActorMoveWait(void *a) */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0x38U, 0U);
        }
        return 1;
    case 0x8005AA98U: /* Hu3DModelAttrClear4000(s16 mdl) */
        {
            u32 saved_r5 = ctx->r[5];
            u32 saved_r6 = ctx->r[6];
            ctx->r[5] = 0x4000U;
            ctx->r[6] = 0U;
            N64Abi_ModelAttrSet(ctx);
            ctx->r[5] = saved_r5;
            ctx->r[6] = saved_r6;
        }
        return 1;
    case 0x80076724U: N64Abi_omSetObjPrio(ctx); return 1;
    case 0x8007B818U: mp2_vec_aim_angles(ctx); return 1;
    case 0x80081B28U: N64Abi_HuSprWorkSet(ctx); return 1;
    case 0x80082314U: N64Abi_HuSprBankGet(ctx); return 1;
    case 0x800823B0U: N64Abi_HuSprWork58Set(ctx); return 1;
    case 0x80082450U: N64Abi_HuSprColorSet(ctx); return 1;
    case 0x800A40A8U:
    case 0x800B30D0U: N64Abi_guMtxL2F(ctx); return 1;
    case 0x800A48C0U:
    case 0x800B1CC0U: N64Abi_guRotateF(ctx); return 1;
    case 0x800A4BA0U: N64Abi_guRotateRPYF(ctx); return 1;
    case 0x800B0750U: N64Abi_asin(ctx); return 1;
    case 0x800B0E70U: N64Abi_floor(ctx); return 1;
    case 0x800B1C70U: N64Abi_guPerspective(ctx); return 1;
    case 0x800B2400U: N64Abi_guPositionF(ctx); return 1;
    case 0x800B3270U: N64Abi_VecScaleAdd(ctx); return 1;
    case 0x800B3E20U: N64Abi_guTranslateFVec(ctx); return 1;
    case 0x800B6340U: N64Abi_MtxPostTransF(ctx); return 1;

    /* Round 20A ROM-verified gameplay, motion, audio, and sprite upgrades */
    case 0x800098D0U: mp2_player_kick_hit_check(ctx); return 1; /* Mp2PlayerKickHitCheck */
    case 0x8000C11CU: N64Abi_PlayerAnimAttach(ctx); return 1; /* Mp2PlayerAnimAttach */
    case 0x8000DCD4U: mp2_player_swim_input(ctx); return 1; /* Mp2PlayerSwimInput */
    case 0x80011738U: /* MusSeqChanInfoGet(seq, ch, outInfo[16]) */
        if (ctx->r[6] != 0U) {
            n64_wr32(ctx, ctx->r[6] + 0U, 0U);
            n64_wr32(ctx, ctx->r[6] + 4U, 0U);
            n64_wr32(ctx, ctx->r[6] + 8U, 0xFFFFFFFFU);
            n64_wr32(ctx, ctx->r[6] + 12U, 0U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x800153CCU: N64Abi_FXFindChan(ctx); return 1; /* MusFxFindChan */
    case 0x8002308CU: N64Abi_Hu3DAnimKill(ctx); return 1; /* Hu3DAnimKill */
    case 0x80023554U: /* Hu3DModelSubObjMtxEval(mdl, frame, name, MtxF *out) */
        if (ctx->r[7] != 0U) {
            u32 saved_r4 = ctx->r[4];
            ctx->r[4] = ctx->r[7];
            N64Abi_guMtxIdentF(ctx);
            ctx->r[4] = saved_r4;
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x8002C6F4U: mp2_hmf_mot_advance_all(ctx); return 1; /* Hu3DModelMotAdvanceAll */
    case 0x80039018U: N64Abi_Hu3DMotionKill(ctx); return 1; /* Hu3DMotionKill */
    case 0x80073014U: mp2_char_voice_lookup(ctx); return 1; /* Mp2CharVoiceLookup */
    case 0x800732D4U:
        mp2_char_voice_play_ex(ctx, ctx->r[4], (s16)(ctx->r[5] & 0xFFFFU), -1, -1);
        return 1;
    case 0x80073328U:
        mp2_char_voice_play_ex(ctx, ctx->r[4], (s16)(ctx->r[5] & 0xFFFFU),
            (s8)(ctx->r[6] & 0xFFU), (s8)(ctx->r[7] & 0xFFU));
        return 1;
    case 0x80082660U: N64Abi_HuSprAnimKill(ctx); return 1; /* HuSprAnimKill */

    /* Pass 4 ROM-verified safe no-ops (GBI/RDP/HMF internals, low-level Mus, board/HUD overlays) */
    case 0x800115B4U: /* MusSeqPause */
    case 0x800116B4U: /* MusSeqResume */
        ctx->r[2] = 0U;
        return 1;
    case 0x80015388U: { /* MusFxStatGet */
        s32 h = (s32)(s16)(ctx->r[4] & 0xFFFFU);
        ctx->r[2] = (h >= 0 && HuAudFXStatusGet(h) != 0) ? 1U : 0U;
        return 1;
    }
    case 0x80015710U: /* MusChanVolSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x800204C0U: N64Abi_CamGfxEmit(ctx); return 1; /* CamGfxEmit */
    case 0x8002C20CU: N64Abi_ModelSubObjVtxColorSet(ctx); return 1; /* Hu3DModelSubObjVtxColorSet */
    case 0x8002D3C0U: /* Hu3DModelPolyFlag80Set -> enable live N64 HMF vertex colors */
        N64Abi_DynVtxColorAttach(ctx, (s16)(ctx->r[4] & 0xFFFFU));
        ctx->r[2] = 0U;
        return 1;
    case 0x8002C3A0U: N64Abi_ModelFlipWinding(ctx); return 1; /* Hu3DModelFlipWinding */
    case 0x80023680U: /* Hu3DModelBoneMtxWalk */
    case 0x80025684U: /* Hu3DTexAnimReadFile */
    case 0x80026D50U: /* HmfLightAttrSet */
    case 0x80038398U: /* HmfSubObjFind (returns 0 safely) */
    case 0x80039B54U: /* Hu3DMotBlendNoop */
    case 0x8003E808U: /* Hu3DTexAnimSpeedSet */
    case 0x8003EE44U: /* Hu3DModelMatFlag80Set */
    case 0x8003EEA4U: /* Hu3DModelMatFlag80Clear */
    case 0x80053FC8U: /* Mp2ScrollBgInit */
        ctx->r[2] = 0U;
        return 1;
    case 0x80053FE8U: /* Mp2ScrollBgLoad(bgId) */
        mp2_bg_load_or_color(ctx, ctx->r[4], 1);
        return 1;
    case 0x8005AC6CU: /* Mp2BoardActorTexSwap */
    case 0x80079428U: /* HuAudSeqStatGet (0 = idle) */
    case 0x8007954CU: /* HuAudSeqVolSet */
    case 0x8007A7FCU: /* HuSprDirectGbiDraw */
    case 0x80081420U: /* HuSprSysGbiDraw */
        ctx->r[2] = 0U;
        return 1;

    default:
        return 0;
    }
}
