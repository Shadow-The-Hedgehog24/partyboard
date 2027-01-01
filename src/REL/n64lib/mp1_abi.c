/* Mario Party 1 (N64, CLBE US 1.0) Main-Segment Engine ABI Table & Shims.
 *
 * Maps all verified MP1 main-segment functions (88.71% call-weighted coverage
 * across all 53 minigame overlays) and global addresses (97.60% ref-weighted
 * coverage) onto the shared n64_abi_common.c + n64lib runtime.
 *
 * Pure 7-bit ASCII C89, MWCC 1.3.2 compatible.
 */
#include "n64mg/n64_abi.h"

extern void N64Abi_omInitGroup(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupList(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupObj(N64CpuCtx *ctx);
extern void N64Abi_ModelCreateDL(N64CpuCtx *ctx);
extern void N64Abi_MotionShiftTimeGet(N64CpuCtx *ctx);
extern void N64Abi_CamCreateMulti(N64CpuCtx *ctx);
extern void N64Abi_CamPosSetV(N64CpuCtx *ctx);
extern void N64Abi_CamMtxBuild(N64CpuCtx *ctx);
extern void N64Abi_Cam3Dto2D(N64CpuCtx *ctx);
extern void N64Abi_FXAllStop(N64CpuCtx *ctx);
extern void N64Abi_PlayerTickCommon(N64CpuCtx *ctx);
extern void N64Abi_VecNormalize(N64CpuCtx *ctx);
extern void N64Abi_VecLength(N64CpuCtx *ctx);
extern void N64Abi_VecDot(N64CpuCtx *ctx);
extern void N64Abi_Vec2NormDot(N64CpuCtx *ctx);
extern void N64Abi_fmod(N64CpuCtx *ctx);
extern void N64Abi_floor(N64CpuCtx *ctx);
extern void N64Abi_sincosdf(N64CpuCtx *ctx);
extern void N64Abi_strcmp(N64CpuCtx *ctx);
extern void N64Abi_guMtxIdentF(N64CpuCtx *ctx);
extern void N64Abi_guRotateF(N64CpuCtx *ctx);
extern void N64Abi_guLookAt(N64CpuCtx *ctx);
extern void N64Abi_MtxTransF(N64CpuCtx *ctx);
extern void N64Abi_MtxScaleF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotRPYF(N64CpuCtx *ctx);
extern void N64Abi_MtxInv3x3F(N64CpuCtx *ctx);
extern void N64Abi_MtxInvCatF(N64CpuCtx *ctx);
extern void N64Abi_HuSprGrpKill(N64CpuCtx *ctx);
extern void N64Abi_HuSprParentSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprWorkSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprAnimReadFile(N64CpuCtx *ctx);
extern void N64Abi_CalcTriNormalS16(N64CpuCtx *ctx);
extern void N64Abi_CalcTriPlaneY(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryInit(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryNext(N64CpuCtx *ctx);
extern void N64Abi_ModelHookAttach(N64CpuCtx *ctx);
extern void N64Abi_StickClamp60(N64CpuCtx *ctx);
extern void N64Abi_GfxLoadTexTile(N64CpuCtx *ctx);
extern void N64Abi_EdgeCrossXZ(N64CpuCtx *ctx);
extern void N64Abi_EsprAlphaSet(N64CpuCtx *ctx);
extern void N64Abi_HuSpr3DPosSet(N64CpuCtx *ctx);
extern void N64Abi_MtxCopyF(N64CpuCtx *ctx);
extern void N64Abi_osSyncPrintf(N64CpuCtx *ctx);
extern void N64Abi_ModelCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_MotionCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_MotionLenFromId(N64CpuCtx *ctx);
extern void N64Abi_EsprKill(N64CpuCtx *ctx);
extern void N64Abi_omSetObjPrio(N64CpuCtx *ctx);
extern void N64Abi_omSetGroupObjFlag(N64CpuCtx *ctx);
extern void N64Abi_HuSprClipOriginSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprClipSizeSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprClipRectSet(N64CpuCtx *ctx);
extern void N64Abi_MtxRotXF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotYF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotZF(N64CpuCtx *ctx);
extern void N64Abi_MtxInvAffine4x4F(N64CpuCtx *ctx);
extern void N64Abi_asin(N64CpuCtx *ctx);
extern void N64Abi_PlayerEffectSpawn(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimAttrSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimBankSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimAlphaSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimColorSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimKill(N64CpuCtx *ctx);
extern void N64Abi_Hu3DMotionKill(N64CpuCtx *ctx);
extern void N64Abi_HuSprMemberDel(N64CpuCtx *ctx);
extern void N64Abi_TexAnimCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_TexAnimAttrSet(N64CpuCtx *ctx);
extern void N64Abi_FXStopBySfxId(N64CpuCtx *ctx);
extern void N64Abi_DynVtxAttach(N64CpuCtx *ctx, s16 hmf_id);
extern void N64Abi_ModelTexSwap(N64CpuCtx *ctx);

static const N64AbiLayout mp1AbiLayout = {
    N64_GAME_MP1,           /* game */
    N64_UCODE_F3DEX2,       /* ucode (all recompiled MP1 overlays emit F3DEX2) */
    0x800B8000U,            /* sys_vaddr (main .data + .bss) */
    0x0003E600U,            /* sys_size  (0x800B8000..0x800F6600) */
    0U,                     /* shared_vaddr (MP1 has no shared mg overlay) */
    0U,                     /* shared_size */
    0x54U,                  /* om_obj_stride (84 bytes; u8 work[4]) */
    0x4CU,                  /* om_work_off */
    0x50U,                  /* om_data_off */
    0x800C5984U,            /* om_obj_list_ptr */
    0x800F5144U,            /* om_exit_req */
    0x800C5982U,            /* om_pause_flag */
    0x800F2B7CU,            /* hmf_data_ptr */
    0x02U,                  /* hmf_cam_off (u16) */
    0x20U,                  /* hmf_attr_off */
    0x24U,                  /* hmf_pos_off */
    0x30U,                  /* hmf_rot_off */
    0x3CU,                  /* hmf_scale_off */
    0x48U,                  /* hmf_mottime_off */
    0x4CU,                  /* hmf_motspeed_off */
    0x6CU,                  /* hmf_ptr_off */
    0x800F32B0U,            /* gw_player_addr (stride 0x30) */
    0x30U,                  /* gw_player_stride */
    0x00U,                  /* gw_group_off */
    0x01U,                  /* gw_diff_off */
    0x03U,                  /* gw_pad_off */
    0x04U,                  /* gw_chr_off */
    0x06U,                  /* gw_stat_off */
    2U,                     /* gw_stat_size (u16) */
    0x08U,                  /* gw_coin_off */
    0x0AU,                  /* gw_bonus_off */
    0x800ED5C0U,            /* gw_system_addr */
    0x800EDEB4U,            /* pad_btn */
    0x800F5460U,            /* pad_btn_down */
    0x800ECE08U,            /* pad_btn_up */
    0x800F338CU,            /* pad_btn_old */
    0x800F2CE2U,            /* pad_btn_repeat */
    0x800F33CCU,            /* pad_btn_dstk */
    0x800ECE14U,            /* pad_stk_x */
    0x800F3843U,            /* pad_stk_y */
    0x800F3778U,            /* pad_connected */
    0x800F6524U,            /* cam_center */
    0x800F33ECU,            /* cam_rot */
    0x800EE98CU,            /* cam_zoom */
    0x800F52F8U,            /* cam_center_m */
    0x800F6550U,            /* cam_rot_m */
    0x800ED6C0U,            /* cam_zoom_m */
    0x800C3110U,            /* cam_tbl_ptr_addr (gCamTblPtr) */
    0x4F8U,                 /* cam_stride */
    0x00U,                  /* cam_eye_off */
    0x0CU,                  /* cam_tgt_off */
    0x18U,                  /* cam_up_off */
    0x40U,                  /* cam_fov_off */
    0x138U,                 /* cam_mtx_off (LookAt Mtx; Proj Mtx at +0xF8) */
    0x800F37DCU,            /* gfx_pos_addr */
    0x800F37DAU,            /* gfx_active_addr */
    0x800ED60CU,            /* espr_slots_ptr */
    0x800F3FB0U,            /* player_objs_addr */
    0x800F2BC0U,            /* player_cnt_addr */
    0U,                     /* player_flags_addr (0x800ED440 is stage_cnt) */
    0U,                     /* player_pause_addr (0x800EE984 is hazard_cnt) */
    0x0001,                 /* char_dir_min (MP1 MainFS character folders 1..6: Mario..Peach) */
    0x0006                  /* char_dir_max (6 characters: 1 Mario, 2 Luigi, 3 Yoshi, 4 Wario, 5 DK, 6 Peach) */
};

const N64AbiLayout *Mp1AbiLayoutGet(void)
{
    return &mp1AbiLayout;
}

#define MP1_SUBOBJ_MAX 32

typedef struct mp1_subobj_rec {
    u8 used;
    s16 hmf_id;
    s16 obj_idx;
    u32 vaddr;
} Mp1SubObjRec;

static Mp1SubObjRec mp1SubObjs[MP1_SUBOBJ_MAX];
static u32 mp1SprScratchVaddr = 0U;
static s16 mp1GpHmf[4];
static u16 mp1GpFrames[4];
static s32 mp1Sfx1E4Handle = -1;
static s32 mp1Sfx1E5Handle = -1;
static s32 mp1Sfx1EAHandle = -1;

void Mp1AbiInit(N64AbiState *st)
{
    static const u32 mp1CharTable[6][5] = {
        { 0x00000000U, 0x00010000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }, /* Mario */
        { 0x00010000U, 0x00020000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }, /* Luigi */
        { 0x00020000U, 0x00060000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }, /* Peach */
        { 0x00030000U, 0x00030000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }, /* Yoshi */
        { 0x00040000U, 0x00040000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }, /* Wario */
        { 0x00050000U, 0x00050000U, 0x0000009EU, 0x0000009FU, 0x000000A0U }  /* DK */
    };
    N64CpuCtx *cpu;
    u32 i;
    u32 j;

    if (st == NULL || st->cpu == NULL) {
        return;
    }
    cpu = st->cpu;
    /* Initialize MP1 main-segment character table (0x800C59A8, stride 20):
     * +0x00 u16 charId, +0x04 u32 dirBase, +0x08/+0x0C/+0x10 u32 lodModels */
    for (i = 0U; i < 6U; i++) {
        for (j = 0U; j < 5U; j++) {
            n64_wr32(cpu, 0x800C59A8U + (i * 20U) + (j * 4U), mp1CharTable[i][j]);
        }
    }
    /* Initialize MP1 default player physics constants (0x800B895C..0x800B899C) */
    n64_wr32(cpu, 0x800B895CU, 0x41700000U); /* 15.0f */
    n64_wr32(cpu, 0x800B8960U, 0x3F000000U); /* 0.5f */
    n64_wr32(cpu, 0x800B8964U, 0x3FBC28F6U); /* 1.47f */
    n64_wr32(cpu, 0x800B8968U, 0x3E19999AU); /* 0.15f */
    n64_wr32(cpu, 0x800B896CU, 0x40E00000U); /* 7.0f */
    n64_wr32(cpu, 0x800B8970U, 0x41F00000U); /* 30.0f */
    n64_wr32(cpu, 0x800B8974U, 0x42700000U); /* 60.0f */
    n64_wr32(cpu, 0x800B8978U, 0x41A00000U); /* 20.0f */
    n64_wr32(cpu, 0x800B897CU, 0x40555555U); /* 3.333333f */
    n64_wr32(cpu, 0x800B8980U, 0x41900000U); /* 18.0f */
    n64_wr32(cpu, 0x800B8984U, 0x41580000U); /* 13.5f */
    n64_wr32(cpu, 0x800B8988U, 0x41100000U); /* 9.0f */
    n64_wr32(cpu, 0x800B898CU, 0x40900000U); /* 4.5f */
    n64_wr32(cpu, 0x800B8990U, 0x00000000U); /* 0.0f */
    n64_wr32(cpu, 0x800B8994U, 0x3FD9999AU); /* 1.7f */
    n64_wr32(cpu, 0x800B8998U, 0x3F000000U); /* 0.5f */
    n64_wr32(cpu, 0x800B899CU, 0x3E16872BU); /* 0.147f */

    /* Reset per-minigame MP1 helper state */
    memset(mp1SubObjs, 0, sizeof(mp1SubObjs));
    mp1SprScratchVaddr = 0U;
    for (i = 0U; i < 4U; i++) {
        mp1GpHmf[i] = -1;
        mp1GpFrames[i] = 0U;
    }
    mp1Sfx1E4Handle = -1;
    mp1Sfx1E5Handle = -1;
    mp1Sfx1EAHandle = -1;

    /* Allocate gHmfTexTbl (128 entries x 0x30 bytes) at 0x800F37AC so MP1
     * HMF texture/attr loops (m102, m110, m112, etc.) do not read NULL+0x28..0x5F8. */
    if (st->mem != NULL) {
        u32 tex_tbl = N64HeapAlloc(st->mem, 128U * 0x30U, 0x54455854U);
        if (tex_tbl != 0U) {
            u32 k;
            for (k = 0U; k < 128U * 0x30U; k += 4U) {
                n64_wr32(cpu, tex_tbl + k, 0U);
            }
            n64_wr32(cpu, 0x800F37ACU, tex_tbl);
        }
    }
}

static void mp1_player_work_set(N64CpuCtx *ctx, u32 field_off)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x50U);
        if (data_ptr != 0U) {
            n64_wr32(ctx, data_ptr + field_off, ctx->r[5]);
        }
    }
}

/* 0x80009C90: Mp1PlayerStickAverage(obj, s16 sx, s16 sy)
 * Maintains a 6-sample ring buffer at work+0x6C (idx at work+0x57) and returns
 * ((s16)(sum_x / 6) << 16) | (u16)(s16)(sum_y / 6). */
static void mp1_player_stick_avg(N64CpuCtx *ctx)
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
    idx = n64_rd8u(ctx, work_vaddr + 0x57U);
    if (idx >= 6U) {
        idx = 0U;
    }
    n64_wr32(ctx, work_vaddr + 0x6CU + idx * 4U,
        (((u32)(u16)(s16)sx) << 16) | ((u32)(u16)(s16)sy));
    idx++;
    if (idx >= 6U) {
        idx = 0U;
    }
    n64_wr8(ctx, work_vaddr + 0x57U, idx);
    for (i = 0U; i < 6U; i++) {
        sum_x += (s32)(s16)n64_rd16s(ctx, work_vaddr + 0x6CU + i * 4U);
        sum_y += (s32)(s16)n64_rd16s(ctx, work_vaddr + 0x6EU + i * 4U);
    }
    sum_x = (s32)(s16)(sum_x / 6);
    sum_y = (s32)(s16)(sum_y / 6);
    ctx->r[2] = (((u32)(u16)(s16)sum_x) << 16) | ((u32)(u16)(s16)sum_y);
}

static f32 mp1_bits_to_f32(u32 bits)
{
    N64F32Bits u;

    u.u = bits;
    return u.s;
}

static f32 mp1_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void mp1_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

/* 0x80009E20: Mp1PlayerStickAvgReset(obj) - zeroes 6-sample ring buffer at work+0x6C */
static void mp1_player_stick_avg_reset(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    u32 work_vaddr;
    u32 i;

    if (obj_vaddr == 0U) {
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x50U);
    if (work_vaddr == 0U) {
        return;
    }
    for (i = 0U; i < 6U; i++) {
        n64_wr32(ctx, work_vaddr + 0x6CU + i * 4U, 0U);
    }
}

/* 0x80028498: Hu3DModelParentSet(s16 mdlId, s16 parentMdl, s16 objIdx) */
static void mp1_hmf_parent_set(N64CpuCtx *ctx)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);

    if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
        n64_wr16(ctx, base + 0x14U, ctx->r[5] & 0xFFFFU);
        n64_wr16(ctx, base + 0x16U, ctx->r[6] & 0xFFFFU);
        mp1_wr_f32(ctx, base + 0x60U, 0.0f);
        mp1_wr_f32(ctx, base + 0x64U, 1.0f);
        mp1_wr_f32(ctx, base + 0x68U, 0.0f);
    }
}

/* 0x800284E4: Hu3DModelParentClear(s16 mdlId) */
static void mp1_hmf_parent_clear_id(N64CpuCtx *ctx, s32 mdl)
{
    u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);

    if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        n64_wr16(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x14U, 0xFFFFU);
    }
}

/* 0x800078E8: Mp1PlayerWindAdd(f32 dx, f32 dz, f32 scale) */
static void mp1_player_wind_add(N64CpuCtx *ctx)
{
    N64F32Bits ux, uz, us;
    f32 len;

    ux.u = ctx->r[4];
    uz.u = ctx->r[5];
    us.u = ctx->r[6];
    len = (f32)sqrt((double)(ux.s * ux.s + uz.s * uz.s));
    if (len > 0.0001f) {
        f32 inv = us.s / len;
        mp1_wr_f32(ctx, 0x800ED6B8U, mp1_rd_f32(ctx, 0x800ED6B8U) + ux.s * inv);
        mp1_wr_f32(ctx, 0x800F5254U, mp1_rd_f32(ctx, 0x800F5254U) + uz.s * inv);
    }
}

/* 0x80008EF0: Mp1PlayerSubModelAttach(obj, u8 slot, u32 dataNum, a3, f32 param) */
static void mp1_player_submodel_attach(N64CpuCtx *ctx)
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
    ctx->r[5] = 0x289U | 4U; /* DISP_OFF: hidden LOD submodel must not spawn visible Hu3DModelLink */
    N64Abi_ModelCreateFile(ctx);
    n64_wr16(ctx, mdl_arr + slot * 2U, ctx->r[2] & 0xFFFFU);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
}

/* 0x80009624: Mp1PlayerSfxTrigger(work, idx) */
static void mp1_player_sfx_trigger(N64CpuCtx *ctx)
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
    sfx = (s16)n64_rd16s(ctx, 0x800B89A4U + (u32)(chr * 28 + idx * 2));
    if (sfx <= 0) {
        n64_wr8(ctx, work + 0xB2U, 0xFFU);
        return;
    }
    if ((s32)(s8)n64_rd8s(ctx, work + 0xB2U) == idx) {
        return;
    }
    {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        ctx->r[4] = (u32)(s32)sfx;
        ctx->r[5] = (u32)chr;
        N64Abi_FXPlayerPlay(ctx);
        n64_wr8(ctx, work + 0xB3U, ctx->r[2] & 0xFFU);
        n64_wr8(ctx, work + 0xB2U, (u32)idx & 0xFFU);
        n64_wr16(ctx, 0x800EC6E0U + (u32)(chr * 2), (u16)sfx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
    }
}

/* 0x80017B4C: Mp1ModelHideIfMotEnded(u8 mdl) */
static void mp1_model_hide_if_mot_ended(N64CpuCtx *ctx, u32 mdl)
{
    u32 saved_r4, saved_r5, saved_r6;
    f32 t, len;

    if (mdl == 0U || mdl >= (u32)N64_ABI_HMF_MAX) {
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
    if (len > 0.0f && t >= len) {
        ctx->r[4] = mdl;
        ctx->r[5] = 4U;
        ctx->r[6] = 4U;
        N64Abi_ModelAttrSet(ctx);
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80009730: Mp1PlayerStopAllSfx(void) */
static void mp1_player_stop_all_sfx(N64CpuCtx *ctx)
{
    u32 cnt = n64_rd16u(ctx, 0x800F2BC0U);
    u32 i;

    if (cnt > 4U) {
        cnt = 4U;
    }
    for (i = 0U; i < cnt; i++) {
        u32 obj = n64_rd32(ctx, 0x800F3FB0U + i * 4U);
        if (obj != 0U) {
            u32 wp = n64_rd32(ctx, obj + 0x50U);
            if (wp != 0U) {
                s32 hdl = (s32)(s8)n64_rd8s(ctx, wp + 0xB3U);
                if (hdl >= 0) {
                    N64FXStop(hdl);
                }
            }
        }
    }
}

/* 0x80017A60: Mp1PlayerActionBitUpdate(omObjData *obj) -> action bitmask (stored at wp+0x5C) */
static void mp1_player_action_bit_update(N64CpuCtx *ctx)
{
    static const u32 mot_bits[35] = {
        0x00002U, 0x00004U, 0x00004U, 0x00004U, 0x00004U,
        0x00040U, 0x00020U, 0x00100U, 0x00200U, 0x00400U,
        0x00800U, 0x00002U, 0x00400U, 0x01000U, 0x01000U,
        0x01000U, 0x20000U, 0x02000U, 0x08000U, 0x08000U,
        0x00080U, 0x10000U, 0x00000U, 0x00800U, 0x00002U,
        0x00008U, 0x00010U, 0x00008U, 0x08000U, 0x00400U,
        0x08000U, 0x08000U, 0x04000U, 0x08000U, 0x08000U
    };
    u32 obj = ctx->r[4];
    u32 wp;
    u32 mot;
    u32 bits;

    if (obj == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    if (wp == 0U || n64_rd16u(ctx, wp + 0xC0U) == 0xFFFFU) {
        ctx->r[2] = 1U;
        return;
    }
    mot = n64_rd16u(ctx, wp + 0xCAU) & 0x3FFFU;
    bits = (mot < 35U) ? mot_bits[mot] : 0U;
    n64_wr32(ctx, wp + 0x5CU, bits);
    ctx->r[2] = bits;
}

/* 0x80076174: GMesWait(void) -> 1 while GMes animating or wait timer active, 0 when done */
static void mp1_gmes_wait(N64CpuCtx *ctx)
{
    s32 stat;
    s16 timer;
    s32 p;

    if (N64ExitRequested()) {
        ctx->r[2] = 0U;
        return;
    }
    stat = N64GMesStatGet();
    if ((stat & 1) != 0) {
        ctx->r[2] = 1U;
        return;
    }
    timer = (s16)n64_rd16s(ctx, 0x800ED720U);
    if (timer > 0) {
        timer--;
        n64_wr16(ctx, 0x800ED720U, (u16)timer);
        if (timer >= 0) {
            for (p = 0; p < 4; p++) {
                if ((N64PadBtnDown[p] & (N64_A_BUTTON | N64_B_BUTTON)) != 0U) {
                    ctx->r[2] = 0U;
                    return;
                }
            }
            ctx->r[2] = 1U;
            return;
        }
    }
    ctx->r[2] = 0U;
}

/* 0x80028BEC / 0x80028C28: Hu3DModelColorBytesSet(mdl, r, g, b, a) */
static void mp1_hmf_rgba_set(N64CpuCtx *ctx, u32 byte_off)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);
    u8 a = (u8)(N64AbiArgStack32(ctx, 4) & 0xFFU);

    if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
        u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x6CU);
        if (ptr != 0U) {
            n64_wr8(ctx, ptr + byte_off + 0U, ctx->r[5] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 1U, ctx->r[6] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 2U, ctx->r[7] & 0xFFU);
            n64_wr8(ctx, ptr + byte_off + 3U, a);
        }
    }
}

/* 0x8006B9D0: Mp1CounterScaleSet(obj, f32 sx, f32 sy, f32 sz) */
static void mp1_counter_scale_set(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];

    if (obj == 0U) {
        return;
    }
    n64_wr32(ctx, obj + 0x30U, ctx->r[5]);
    n64_wr32(ctx, obj + 0x34U, ctx->r[6]);
    n64_wr32(ctx, obj + 0x38U, ctx->r[7]);
    {
        u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
        if (mdl_arr != 0U) {
            u32 saved_r4 = ctx->r[4];
            ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdl_arr + 4U);
            N64Abi_ModelScaleSet(ctx);
            ctx->r[4] = saved_r4;
        }
    }
}

/* 0x8000A634: Mp1PlayerCarryStart(obj *carrier, obj *target) -> 1/0 */
static void mp1_player_carry_start(N64CpuCtx *ctx)
{
    u32 carrier = ctx->r[4];
    u32 target = ctx->r[5];
    u32 cwork, twork;
    u16 cstat, tstat;
    u32 tmdl_arr;

    if (carrier == 0U || target == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    cwork = n64_rd32(ctx, carrier + 0x50U);
    twork = n64_rd32(ctx, target + 0x50U);
    if (cwork == 0U || twork == 0U) {
        ctx->r[2] = 0U;
        return;
    }
    tstat = (u16)n64_rd16u(ctx, twork + 0x50U);
    cstat = (u16)n64_rd16u(ctx, cwork + 0x50U);
    if ((tstat & 0x0040U) == 0U || (tstat & 0x0020U) != 0U || (cstat & 0x0020U) != 0U) {
        ctx->r[2] = 0U;
        return;
    }
    n64_wr16(ctx, cwork + 0x50U, (u16)(cstat | 0x0120U));
    n64_wr16(ctx, twork + 0x50U, (u16)(tstat | 0x0020U));
    n64_wr32(ctx, cwork + 0xB8U, target);
    n64_wr32(ctx, twork + 0x64U, carrier);
    tmdl_arr = n64_rd32(ctx, target + 0x40U);
    if (tmdl_arr != 0U) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        u32 saved_r6 = ctx->r[6];
        ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, tmdl_arr);
        ctx->r[5] = 0x4000U;
        ctx->r[6] = 0x4000U;
        N64Abi_ModelAttrSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
    }
    n64_wr32(ctx, cwork + 0xA4U, n64_rd32(ctx, twork + 0x58U));
    ctx->r[2] = 1U;
}

/* 0x8000A534: Mp1PlayerThrow(obj *carrier, f32 throwSpd) */
static void mp1_player_throw(N64CpuCtx *ctx)
{
    u32 carrier = ctx->r[4];
    u32 spd_bits = ctx->r[5];
    u32 cwork, target, twork;
    u16 cstat, tstat;
    u32 tmdl_arr, cmdl_arr;
    f32 vy;

    if (carrier == 0U) {
        return;
    }
    cwork = n64_rd32(ctx, carrier + 0x50U);
    if (cwork == 0U) {
        return;
    }
    cstat = (u16)n64_rd16u(ctx, cwork + 0x50U);
    if ((cstat & 0x0020U) == 0U) {
        return;
    }
    target = n64_rd32(ctx, cwork + 0xB8U);
    n64_wr16(ctx, cwork + 0x50U, (u16)(cstat & 0xFEDFU));
    if (target == 0U) {
        n64_wr32(ctx, cwork + 0xB8U, 0U);
        mp1_wr_f32(ctx, cwork + 0xA4U, 1.0f);
        return;
    }
    twork = n64_rd32(ctx, target + 0x50U);
    if (twork != 0U) {
        tstat = (u16)n64_rd16u(ctx, twork + 0x50U);
        n64_wr16(ctx, twork + 0x50U, (u16)(tstat & 0xFFDFU));
    }
    tmdl_arr = n64_rd32(ctx, target + 0x40U);
    if (tmdl_arr != 0U) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        u32 saved_r6 = ctx->r[6];
        ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, tmdl_arr);
        ctx->r[5] = 0x4000U;
        ctx->r[6] = 0U;
        N64Abi_ModelAttrSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        ctx->r[6] = saved_r6;
    }
    cmdl_arr = n64_rd32(ctx, carrier + 0x40U);
    if (cmdl_arr != 0U) {
        mp1_hmf_parent_clear_id(ctx, (s32)(s16)n64_rd16s(ctx, cmdl_arr));
    }
    if (twork != 0U) {
        vy = -mp1_rd_f32(ctx, 0x800B8964U) * 0.8f;
        mp1_wr_f32(ctx, twork + 0x38U, vy);
        n64_wr32(ctx, twork + 0x3CU, n64_rd32(ctx, cwork + 0x3CU));
        n64_wr32(ctx, twork + 0x40U, spd_bits);
        n64_wr32(ctx, twork + 0x64U, 0U);
        mp1_wr_f32(ctx, target + 0x18U, mp1_rd_f32(ctx, carrier + 0x18U));
        mp1_wr_f32(ctx, target + 0x1CU,
            mp1_rd_f32(ctx, cwork + 0x34U) + mp1_rd_f32(ctx, twork + 0x48U) +
            mp1_rd_f32(ctx, carrier + 0x1CU));
        mp1_wr_f32(ctx, target + 0x20U, mp1_rd_f32(ctx, carrier + 0x20U));
    }
    n64_wr32(ctx, cwork + 0xB8U, 0U);
    mp1_wr_f32(ctx, cwork + 0xA4U, 1.0f);
}

/* 0x8000A6F4: Mp1PlayerDropDetach(obj) */
static void mp1_player_drop_detach(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 work, mdl_arr;

    if (obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (mdl_arr != 0U) {
        mp1_hmf_parent_clear_id(ctx, (s32)(s16)n64_rd16s(ctx, mdl_arr));
    }
    if (work != 0U) {
        u16 stat = (u16)n64_rd16u(ctx, work + 0x50U);
        n64_wr16(ctx, work + 0x50U, (u16)(stat & 0xFEFFU));
    }
}

/* 0x8000A910: Mp1ColBoxCheckXZ(Vec *pos, ColWork *cw) -> 1 if inside or disabled */
static void mp1_col_box_check_xz(N64CpuCtx *ctx)
{
    u32 pos = ctx->r[4];
    u32 cw = ctx->r[5];
    f32 x, z;

    if (pos == 0U || cw == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    if ((n64_rd8u(ctx, cw + 1U) & 0x10U) == 0U) {
        ctx->r[2] = 1U;
        return;
    }
    x = mp1_rd_f32(ctx, pos + 0U);
    z = mp1_rd_f32(ctx, pos + 8U);
    if (x >= mp1_rd_f32(ctx, cw + 0x18U) && x <= mp1_rd_f32(ctx, cw + 0x20U) &&
        z >= mp1_rd_f32(ctx, cw + 0x1CU) && z <= mp1_rd_f32(ctx, cw + 0x24U)) {
        ctx->r[2] = 1U;
    } else {
        ctx->r[2] = 0U;
    }
}

/* 0x8001CD00: Mp1HmfStrHash(const char *s) -> s16 sum(i * s[i-1]), i < 24 */
static void mp1_hmf_str_hash(N64CpuCtx *ctx)
{
    u32 s = ctx->r[4];
    s32 i = 1;
    s32 sum = 0;

    if (s != 0U) {
        while (i < 24) {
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

/* 0x8006BC38: Mp1CounterObjTick(omObjData *obj) - clear work+0x20 after chest bounce */
static void mp1_counter_obj_tick(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];

    if (obj != 0U) {
        u32 wp = n64_rd32(ctx, obj + 0x50U);
        if (wp != 0U && n64_rd32(ctx, wp + 0x20U) != 0U) {
            u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
            s16 hmf_id = (mdl_arr != 0U) ? (s16)n64_rd16s(ctx, mdl_arr) : (s16)-1;
            u32 t = n64_rd32(ctx, wp + 0x24U);
            if (t == 0U && hmf_id >= 0) {
                u32 sr4 = ctx->r[4];
                u32 sr5 = ctx->r[5];
                ctx->r[4] = (u32)(s32)hmf_id;
                ctx->r[5] = 0x40400000U; /* 3.0f: open 98-frame lid in ~30 ticks */
                N64Abi_MotionSpeedSet(ctx);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
            }
            t += 1U;
            if (t >= 30U) {
                if (hmf_id >= 0) {
                    u32 sr4 = ctx->r[4];
                    u32 sr5 = ctx->r[5];
                    ctx->r[4] = (u32)(s32)hmf_id;
                    N64Abi_MotionLenGet(ctx);
                    ctx->r[4] = (u32)(s32)hmf_id;
                    ctx->r[5] = ctx->f[0];
                    N64Abi_MotionTimeSet(ctx);
                    ctx->r[4] = (u32)(s32)hmf_id;
                    ctx->r[5] = 0U;
                    N64Abi_MotionSpeedSet(ctx);
                    ctx->r[4] = sr4;
                    ctx->r[5] = sr5;
                }
                n64_wr32(ctx, wp + 0x20U, 0U);
                n64_wr32(ctx, wp + 0x24U, 0U);
            } else {
                n64_wr32(ctx, wp + 0x24U, t);
            }
        }
    }
    ctx->r[2] = 0U;
}

/* 0x8006B8A4: Mp1CounterObjCreate(s16 prio, s16 a1, s16 a2, s16 a3, u16 a4) -> omObjData* */
static void mp1_counter_obj_create(N64CpuCtx *ctx)
{
    s16 prio = (s16)(ctx->r[4] & 0xFFFFU);
    u16 a1 = (u16)(ctx->r[5] & 0xFFFFU);
    u16 a2 = (u16)(ctx->r[6] & 0xFFFFU);
    u16 a3 = (u16)(ctx->r[7] & 0xFFFFU);
    u16 a4 = (u16)(N64AbiArgStack32(ctx, 4) & 0xFFFFU);
    u32 saved_r4 = ctx->r[4];
    u32 saved_r5 = ctx->r[5];
    u32 saved_r6 = ctx->r[6];
    u32 saved_r7 = ctx->r[7];
    u32 saved_s4 = n64_rd32(ctx, ctx->r[29] + 0x10U);
    u32 obj_vaddr;
    u32 work_vaddr;

    ctx->r[4] = (u32)(s32)prio;
    ctx->r[5] = 0x17U;
    ctx->r[6] = 0U;
    ctx->r[7] = 0xFFFFFFFFU;
    n64_wr32(ctx, ctx->r[29] + 0x10U, 0x8006BC38U);
    N64Abi_omAddObj(ctx);
    obj_vaddr = ctx->r[2];

    n64_wr32(ctx, ctx->r[29] + 0x10U, saved_s4);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;

    if (obj_vaddr != 0U) {
        work_vaddr = N64HeapAlloc(ctx->mem, 0x290U, 0x7918U);
        n64_wr32(ctx, obj_vaddr + 0x50U, work_vaddr);
        if (work_vaddr != 0U) {
            memset(n64_ptr(ctx, work_vaddr), 0, 0x290U);
            n64_wr16(ctx, work_vaddr + 0x282U, a1);
            n64_wr16(ctx, work_vaddr + 0x284U, a2);
            n64_wr16(ctx, work_vaddr + 0x286U, a3);
            n64_wr16(ctx, work_vaddr + 0x288U, a4);
            n64_wr16(ctx, work_vaddr + 0x28AU, 0x18U);
            n64_wr16(ctx, work_vaddr + 0x28CU, 0x78U);
            n64_wr16(ctx, work_vaddr + 0x28EU, 1U);
            n64_wr32(ctx, work_vaddr + 0x08U, 0x8006C5A8U);
            n64_wr32(ctx, work_vaddr + 0x0CU, 0x8006C7A4U);
        }
        if (N64ModelDataNumQuiet(0x00000035) >= 0) {
            u32 mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
            ctx->r[4] = 0x00000035U;
            ctx->r[5] = (u32)a1;
            N64Abi_ModelCreateFile(ctx);
            if (mdl_arr != 0U && (s16)(ctx->r[2] & 0xFFFFU) >= 0) {
                s16 hmf_id = (s16)(ctx->r[2] & 0xFFFFU);
                n64_wr16(ctx, mdl_arr, (u16)hmf_id);
                ctx->r[4] = (u32)(s32)hmf_id;
                ctx->r[5] = 0U; /* speed 0.0f: keep chest closed until hit */
                N64Abi_MotionSpeedSet(ctx);
                ctx->r[4] = (u32)(s32)hmf_id;
                ctx->r[5] = 0U; /* time 0.0f */
                N64Abi_MotionTimeSet(ctx);
            }
            ctx->r[4] = saved_r4;
            ctx->r[5] = saved_r5;
        }
    }
    ctx->r[2] = obj_vaddr;
}

/* 0x8000A1C0: Mp1PlayerColLocalTransform(MtxF *mtxOut, MtxF *invOut, Vec *ptInOut, omObjData *obj) */
static void mp1_col_local_xform(N64CpuCtx *ctx)
{
    u32 mtx_out = ctx->r[4];
    u32 inv_out = ctx->r[5];
    u32 pt = ctx->r[6];
    u32 obj = ctx->r[7];
    u32 saved_r4, saved_r5, saved_r6, saved_r7;
    f32 px, py, pz, nx, ny, nz;

    if (mtx_out == 0U || inv_out == 0U || pt == 0U || obj == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    px = mp1_rd_f32(ctx, pt + 0U);
    py = mp1_rd_f32(ctx, pt + 4U);
    pz = mp1_rd_f32(ctx, pt + 8U);

    ctx->r[4] = mtx_out;
    ctx->r[5] = n64_rd32(ctx, obj + 0x18U);
    ctx->r[6] = n64_rd32(ctx, obj + 0x1CU);
    ctx->r[7] = n64_rd32(ctx, obj + 0x20U);
    N64Abi_guTranslateF(ctx);

    if (mp1_rd_f32(ctx, obj + 0x24U) != 0.0f ||
        mp1_rd_f32(ctx, obj + 0x28U) != 0.0f ||
        mp1_rd_f32(ctx, obj + 0x2CU) != 0.0f) {
        ctx->r[4] = mtx_out;
        ctx->r[5] = n64_rd32(ctx, obj + 0x24U);
        ctx->r[6] = n64_rd32(ctx, obj + 0x28U);
        ctx->r[7] = n64_rd32(ctx, obj + 0x2CU);
        N64Abi_MtxRotRPYF(ctx);
    }

    ctx->r[4] = mtx_out;
    ctx->r[5] = inv_out;
    N64Abi_MtxInvAffine4x4F(ctx);

    nx = px * mp1_rd_f32(ctx, inv_out + 0x00U) + py * mp1_rd_f32(ctx, inv_out + 0x10U) +
         pz * mp1_rd_f32(ctx, inv_out + 0x20U) + mp1_rd_f32(ctx, inv_out + 0x30U);
    ny = px * mp1_rd_f32(ctx, inv_out + 0x04U) + py * mp1_rd_f32(ctx, inv_out + 0x14U) +
         pz * mp1_rd_f32(ctx, inv_out + 0x24U) + mp1_rd_f32(ctx, inv_out + 0x34U);
    nz = px * mp1_rd_f32(ctx, inv_out + 0x08U) + py * mp1_rd_f32(ctx, inv_out + 0x18U) +
         pz * mp1_rd_f32(ctx, inv_out + 0x28U) + mp1_rd_f32(ctx, inv_out + 0x38U);
    mp1_wr_f32(ctx, pt + 0U, nx);
    mp1_wr_f32(ctx, pt + 4U, ny);
    mp1_wr_f32(ctx, pt + 8U, nz);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x800185A4: Mp1PlayerMotionSetEx(obj, u16 motSlot) -> 1 on success, 0 if locked/invalid */
static void mp1_player_mot_set_ex(N64CpuCtx *ctx)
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
    n64_wr16(ctx, work + 0xC0U, 0U);
    n64_wr16(ctx, work + 0xC2U, 1U);
    n64_wr16(ctx, work + 0xC6U, 1U);
    ctx->r[2] = 1U;
}

static s32 mp1_stage_ground_query(N64CpuCtx *ctx, u32 obj, f32 qx, f32 qy, f32 qz,
    f32 *out_y, Vec *out_nrm, u8 *out_sid)
{
    u32 scnt = n64_rd16u(ctx, 0x800ED440U);
    u32 si;
    s32 hit = 0;
    f32 best_y = -65536.0f;
    Vec best_nrm = { 0.0f, 1.0f, 0.0f };
    u8 hit_sid = 0xFFU;

    if (scnt > 64U) {
        scnt = 64U;
    }
    for (si = 0U; si < scnt; si++) {
        u32 sobj = n64_rd32(ctx, 0x800F2AF8U + si * 4U);
        u32 sdata;
        u8 sid;
        u16 sflag;
        f32 ox, oy, oz;

        if (sobj == 0U) {
            continue;
        }
        sdata = n64_rd32(ctx, sobj + 0x50U);
        if (sdata == 0U || n64_rd8u(ctx, sdata + 0x04U) == 0U) {
            continue;
        }
        sid = (u8)n64_rd8u(ctx, sdata + 0x05U);
        if (obj != 0U && (N64Abi_Mp2StageColGet(obj, si) == 1U ||
            (sid < 64U && N64Abi_Mp2StageColGet(obj, sid) == 1U))) {
            continue;
        }
        sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
        {
            u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
            s32 has_mdl = (smdl_arr != 0U && (s16)n64_rd16s(ctx, smdl_arr) >= 0) ? 1 : 0;
            ox = has_mdl ? mp1_rd_f32(ctx, sobj + 0x18U) : 0.0f;
            oy = has_mdl ? mp1_rd_f32(ctx, sobj + 0x1CU) : 0.0f;
            oz = has_mdl ? mp1_rd_f32(ctx, sobj + 0x20U) : 0.0f;
        }

        if ((sflag & 0x0018U) != 0U) {
            f32 top_off = mp1_rd_f32(ctx, sdata + 0x10U);
            f32 lminx = mp1_rd_f32(ctx, sdata + 0x18U);
            f32 lminz = mp1_rd_f32(ctx, sdata + 0x1CU);
            f32 lmaxx = mp1_rd_f32(ctx, sdata + 0x20U);
            f32 lmaxz = mp1_rd_f32(ctx, sdata + 0x24U);
            f32 rx = mp1_rd_f32(ctx, sobj + 0x24U);
            f32 ry = mp1_rd_f32(ctx, sobj + 0x28U);
            f32 rz = mp1_rd_f32(ctx, sobj + 0x2CU);
            f32 lx, lz, top_y;
            Vec nrm = { 0.0f, 1.0f, 0.0f };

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
                top_y = (r1.y > 0.1f) ? (oy + (top_off - r1.x * dx - r1.z * dz) / r1.y) : (oy + top_off);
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
        } else if ((sflag & 0x0084U) != 0U) {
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
            f32 top_y = mp1_rd_f32(ctx, sdata + 0x10U);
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

static s32 mp1_stage_wall_collision(N64CpuCtx *ctx, u32 obj, f32 sx, f32 sy, f32 sz,
    f32 srad, f32 *out_wx, f32 *out_wz, u8 *out_sid)
{
    u32 scnt = n64_rd16u(ctx, 0x800ED440U);
    u32 si;
    s32 hit = 0;
    u8 hit_sid = 0xFFU;
    f32 tot_wx = 0.0f;
    f32 tot_wz = 0.0f;

    if (scnt > 64U) {
        scnt = 64U;
    }
    for (si = 0U; si < scnt; si++) {
        u32 sobj = n64_rd32(ctx, 0x800F2AF8U + si * 4U);
        u32 sdata;
        u8 sid;
        u16 sflag;

        if (sobj == 0U) {
            continue;
        }
        sdata = n64_rd32(ctx, sobj + 0x50U);
        if (sdata == 0U || n64_rd8u(ctx, sdata + 0x04U) == 0U) {
            continue;
        }
        sid = (u8)n64_rd8u(ctx, sdata + 0x05U);
        if (obj != 0U && (N64Abi_Mp2StageColGet(obj, si) == 1U ||
            (sid < 64U && N64Abi_Mp2StageColGet(obj, sid) == 1U))) {
            continue;
        }
        sflag = (u16)n64_rd16u(ctx, sdata + 0x00U);
        if ((sflag & 0x0008U) != 0U && (sflag & 0x0080U) != 0U) {
            f32 ox = mp1_rd_f32(ctx, sobj + 0x18U);
            f32 oy = mp1_rd_f32(ctx, sobj + 0x1CU);
            f32 oz = mp1_rd_f32(ctx, sobj + 0x20U);
            f32 rx = mp1_rd_f32(ctx, sobj + 0x24U);
            f32 ry = mp1_rd_f32(ctx, sobj + 0x28U);
            f32 rz = mp1_rd_f32(ctx, sobj + 0x2CU);
            f32 top_off = mp1_rd_f32(ctx, sdata + 0x10U);
            f32 minx = mp1_rd_f32(ctx, sdata + 0x18U) + srad;
            f32 minz = mp1_rd_f32(ctx, sdata + 0x1CU) + srad;
            f32 maxx = mp1_rd_f32(ctx, sdata + 0x20U) - srad;
            f32 maxz = mp1_rd_f32(ctx, sdata + 0x24U) - srad;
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
                mp1_wr_f32(ctx, 0x800ED6B8U, mp1_rd_f32(ctx, 0x800ED6B8U) + wx);
                mp1_wr_f32(ctx, 0x800F5254U, mp1_rd_f32(ctx, 0x800F5254U) + wz);
                hit = 1;
                hit_sid = sid;
            }
        } else if ((sflag & 0x0010U) != 0U) {
            /* Solid obstacle / platform box: exterior AABB push-out (skip model-less floor stages) */
            u32 smdl_arr = n64_rd32(ctx, sobj + 0x40U);
            if (smdl_arr == 0U || (s16)n64_rd16s(ctx, smdl_arr) < 0) {
                continue;
            }
            {
            f32 ox = mp1_rd_f32(ctx, sobj + 0x18U);
            f32 oy = mp1_rd_f32(ctx, sobj + 0x1CU);
            f32 oz = mp1_rd_f32(ctx, sobj + 0x20U);
            f32 rx = mp1_rd_f32(ctx, sobj + 0x24U);
            f32 ry = mp1_rd_f32(ctx, sobj + 0x28U);
            f32 rz = mp1_rd_f32(ctx, sobj + 0x2CU);
            f32 top_off = mp1_rd_f32(ctx, sdata + 0x10U);
            f32 height = mp1_rd_f32(ctx, sdata + 0x14U);
            f32 minx = mp1_rd_f32(ctx, sdata + 0x18U) - srad;
            f32 minz = mp1_rd_f32(ctx, sdata + 0x1CU) - srad;
            f32 maxx = mp1_rd_f32(ctx, sdata + 0x20U) + srad;
            f32 maxz = mp1_rd_f32(ctx, sdata + 0x24U) + srad;
            Vec r0, r1, r2;
            f32 dx, dy, dz, lx, lz, top_y, bot_y;

            if (height <= 1.0f) {
                height = 1000.0f;
            }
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
            bot_y = top_y - height;
            if (sy >= (top_y - 35.0f) || (sy + 120.0f) <= bot_y) {
                continue;
            }
            if (lx > minx && lx < maxx && lz > minz && lz < maxz) {
                f32 pl = lx - minx;
                f32 pr = maxx - lx;
                f32 pf = lz - minz;
                f32 pb = maxz - lz;
                f32 dlx = 0.0f;
                f32 dlz = 0.0f;
                f32 best = pl;
                dlx = -pl;
                if (pr < best) { best = pr; dlx = pr; dlz = 0.0f; }
                if (pf < best) { best = pf; dlx = 0.0f; dlz = -pf; }
                if (pb < best) { dlx = 0.0f; dlz = pb; }
                {
                    f32 wx = r0.x * dlx + r2.x * dlz;
                    f32 wz = r0.z * dlx + r2.z * dlz;
                    tot_wx += wx;
                    tot_wz += wz;
                    mp1_wr_f32(ctx, 0x800ED6B8U, mp1_rd_f32(ctx, 0x800ED6B8U) + wx);
                    mp1_wr_f32(ctx, 0x800F5254U, mp1_rd_f32(ctx, 0x800F5254U) + wz);
                    hit = 1;
                    hit_sid = sid;
                }
            }
            }
        } else if ((sflag & 0x0080U) != 0U) {
            f32 pwx = 0.0f;
            f32 pwz = 0.0f;
            if (N64Abi_Mp2StagePolyWallPush(ctx, sobj, sx + tot_wx, sy, sz + tot_wz, srad, &pwx, &pwz)) {
                tot_wx += pwx;
                tot_wz += pwz;
                mp1_wr_f32(ctx, 0x800ED6B8U, mp1_rd_f32(ctx, 0x800ED6B8U) + pwx);
                mp1_wr_f32(ctx, 0x800F5254U, mp1_rd_f32(ctx, 0x800F5254U) + pwz);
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

/* 0x80004578: Mp1PlayerStepMove(omObjData *obj, f32 x, f32 y, f32 z, f32 oldY) -> f32 newY */
static void mp1_player_step_move(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    N64F32Bits bx, by, bz;
    u32 work;
    f32 ret_y;

    bx.u = ctx->r[5];
    by.u = ctx->r[6];
    bz.u = ctx->r[7];
    ret_y = by.s;
    if (obj != 0U) {
        work = n64_rd32(ctx, obj + 0x50U);
        if (work != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, work + 0x50U);
            f32 s0 = mp1_rd_f32(ctx, work + 0x40U);
            f32 s1 = mp1_rd_f32(ctx, work + 0x4CU);
            f32 s2 = mp1_rd_f32(ctx, work + 0xA4U);
            f32 srad = mp1_rd_f32(ctx, work + 0x48U);
            f32 spd, yaw, nx, nz, old_y, wx = 0.0f, wz = 0.0f, gy = -65536.0f;
            u8 gsid = 0xFFU;
            u8 wsid = 0xFFU;
            if (fl & 6U) {
                s0 *= 0.6f;
            }
            spd = s0 * s1 * s2;
            yaw = mp1_rd_f32(ctx, work + 0x3CU);
            nx = bx.s + N64Sind(yaw) * spd + mp1_rd_f32(ctx, 0x800ED6B8U);
            nz = bz.s + N64Cosd(yaw) * spd + mp1_rd_f32(ctx, 0x800F5254U);
            if (srad <= 1.0f) {
                srad = 40.0f;
            }
            if (mp1_stage_wall_collision(ctx, obj, nx, by.s, nz, srad, &wx, &wz, &wsid)) {
                nx += wx;
                nz += wz;
            }
            mp1_wr_f32(ctx, obj + 0x18U, nx);
            mp1_wr_f32(ctx, obj + 0x20U, nz);
            old_y = mp1_bits_to_f32(N64AbiArgStack32(ctx, 4));
            if (old_y < -30000.0f || old_y > 30000.0f) {
                old_y = mp1_rd_f32(ctx, obj + 0x1CU);
            }
            if (mp1_stage_ground_query(ctx, obj, nx, old_y, nz, &gy, NULL, &gsid) &&
                by.s <= gy && old_y >= (gy - 45.0f)) {
                ret_y = gy;
                mp1_wr_f32(ctx, work + 0x38U, 1000.0f);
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

/* 0x800096B0: Mp1PlayerSfxForced(work, idx) */
static void mp1_player_sfx_forced(N64CpuCtx *ctx)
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
    sfx = (s16)n64_rd16s(ctx, 0x800B89A4U + (u32)(chr * 28 + idx * 2));
    if (sfx > 0) {
        u32 saved_r4 = ctx->r[4];
        u32 saved_r5 = ctx->r[5];
        ctx->r[4] = (u32)(s32)sfx;
        ctx->r[5] = (u32)chr;
        N64Abi_FXPlayerPlay(ctx);
        n64_wr8(ctx, work + 0xB3U, ctx->r[2] & 0xFFU);
        n64_wr8(ctx, work + 0xB2U, (u32)idx & 0xFFU);
        n64_wr16(ctx, 0x800EC6E0U + (u32)(chr * 2), (u16)sfx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
    }
}

/* 0x8000947C: Mp1PlayerFindByByte54(u8 val) -> s32 idx */
static void mp1_player_find_by_54(N64CpuCtx *ctx)
{
    u32 target = ctx->r[4] & 0xFFU;
    u32 cnt = n64_rd16u(ctx, 0x800F2BC2U);
    u32 buf = n64_rd32(ctx, 0x800F2BC4U);
    u32 i;

    if (buf != 0U) {
        for (i = 0U; i < cnt && i < 8U; i++) {
            u32 w = buf + i * 0x104U;
            if (n64_rd8u(ctx, w + 0x54U) == target) {
                ctx->r[2] = i;
                return;
            }
        }
    }
    ctx->r[2] = n64_rd8u(ctx, 0x800B8954U);
}

/* 0x80028928: Hu3DModelMotAttrMaskSet(mdl, slotMask, clearMask, setMask) */
static void mp1_hmf_mot_attr_mask(N64CpuCtx *ctx)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 mask = ctx->r[5];
    u16 clr = (u16)(ctx->r[6] & 0xFFFFU);
    u16 setb = (u16)(ctx->r[7] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);

    if (hmf_tbl == 0U || mdl < 0 || mdl >= N64_ABI_HMF_MAX) {
        return;
    }
    {
        u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
        if (mask & 1U) {
            if (n64_rd16s(ctx, base + 0x08U) >= 0) {
                u16 v = (u16)((n64_rd16u(ctx, base + 0x0AU) & (u16)(~clr)) | setb);
                n64_wr16(ctx, base + 0x0AU, v);
            }
        }
        if (mask & 2U) {
            if (n64_rd16s(ctx, base + 0x0CU) >= 0) {
                u16 v = (u16)((n64_rd16u(ctx, base + 0x0EU) & (u16)(~clr)) | setb);
                n64_wr16(ctx, base + 0x0EU, v);
            }
        }
        if (mask & 4U) {
            if (n64_rd16s(ctx, base + 0x14U) >= 0) {
                u16 v = (u16)((n64_rd16u(ctx, base + 0x16U) & (u16)(~clr)) | setb);
                n64_wr16(ctx, base + 0x16U, v);
            }
        }
    }
}

/* 0x80028C64: Hu3DModelColorHalfSet(mdl, r, g, b, a) */
static void mp1_hmf_rgba_half_set(N64CpuCtx *ctx)
{
    u32 saved_r5 = ctx->r[5];
    u32 saved_r6 = ctx->r[6];
    u32 saved_r7 = ctx->r[7];

    mp1_hmf_rgba_set(ctx, 0x2AU);
    ctx->r[5] = (saved_r5 & 0xFFU) >> 1;
    ctx->r[6] = (saved_r6 & 0xFFU) >> 1;
    ctx->r[7] = (saved_r7 & 0xFFU) >> 1;
    mp1_hmf_rgba_set(ctx, 0x2EU);
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x800369FC: Mp1MotTimeAdvance(motPtr, flags, f32 cur, f32 start, f32 speed) -> f32 */
static void mp1_mot_time_advance(N64CpuCtx *ctx)
{
    u32 mot = ctx->r[4];
    u32 flags = ctx->r[5];
    N64F32Bits bc, bs, bsp;
    f32 cur, start, step, max_t;
    s32 tick;

    bc.u = ctx->r[6];
    bs.u = ctx->r[7];
    bsp.u = N64AbiArgStack32(ctx, 4);
    cur = bc.s;
    start = bs.s;
    tick = n64_rd16s(ctx, 0x800C34A0U);
    if (tick <= 0) {
        tick = 1;
    }
    step = bsp.s * (f32)tick;
    if ((flags & 9U) != 0U) {
        n64_set_f32(ctx, 0, cur);
        return;
    }
    max_t = (mot != 0U) ? (f32)(s16)n64_rd16s(ctx, mot + 2U) : 30.0f;
    if (flags & 4U) {
        cur -= step;
        if (cur < start) {
            cur = (flags & 2U) ? (max_t - step) : start;
        }
    } else {
        cur += step;
        if (max_t <= cur) {
            cur = (flags & 2U) ? start : max_t;
        }
    }
    n64_set_f32(ctx, 0, cur);
}

/* 0x8006BB08: Mp1CounterDispSet(omObjData *obj, u16 hideAttr) */
static void mp1_counter_disp_set(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 attr = ctx->r[5] & 0xFFFFU;
    u32 mdls;
    s32 i;
    u32 saved_r4, saved_r5, saved_r6;

    if (obj == 0U) {
        return;
    }
    mdls = n64_rd32(ctx, obj + 0x40U);
    if (mdls == 0U || n64_rd16s(ctx, mdls) < 0) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    for (i = 0; i < 23; i++) {
        s16 m = (s16)n64_rd16s(ctx, mdls + (u32)(i * 2));
        if (m < 0) {
            continue;
        }
        if (i < 2 && attr == 0U) {
            ctx->r[4] = (u32)(s32)m;
            ctx->r[5] = 0U;
            N64Abi_MotionTimeSet(ctx);
        }
        ctx->r[4] = (u32)(s32)m;
        ctx->r[5] = 4U;
        ctx->r[6] = (i < 2) ? attr : 4U;
        N64Abi_ModelAttrSet(ctx);
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80009E4C: Mp1StickSpinDetect(s16 pIdx, s16 holdLimit, s8 sx, s8 sy) -> s16 */
static void mp1_stick_spin_detect(N64CpuCtx *ctx)
{
    s32 p = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 hold_lim = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 sx = (s32)(s8)(ctx->r[6] & 0xFFU);
    s32 sy = (s32)(s8)(ctx->r[7] & 0xFFU);
    s32 ang, quad, prev_q, mult, diff, step_dir, cur_dir;
    u32 t_addr, last_addr;
    u16 tval;

    if ((sx == 0 && sy == 0) || p < 0 || p >= 8) {
        ctx->r[2] = 0U;
        return;
    }
    ang = (s32)N64Atan2d((f32)sy, (f32)sx);
    if (ang < 0) {
        ang += 360;
    }
    quad = (ang / 90) & 3;
    prev_q = (s32)n64_rd8u(ctx, 0x800ED0C9U + (u32)p);
    t_addr = 0x800ECB08U + (u32)p * 2U;
    last_addr = 0x800F377AU + (u32)p * 2U;

    if (quad == prev_q) {
        s32 hold = (s32)(s8)((n64_rd8u(ctx, 0x800F2BD4U + (u32)p) + 1U) & 0xFFU);
        n64_wr8(ctx, 0x800F2BD4U + (u32)p, (u32)hold & 0xFFU);
        if (hold > hold_lim) {
            n64_wr8(ctx, 0x800F2BD4U + (u32)p, (u32)hold_lim & 0xFFU);
            n64_wr8(ctx, 0x800F0A38U + (u32)p, 0U);
            n64_wr8(ctx, 0x800F64EEU + (u32)p, (u32)quad & 0xFFU);
            n64_wr16(ctx, t_addr, 0U);
            ctx->r[2] = 0U;
            return;
        }
        tval = (u16)(n64_rd16u(ctx, t_addr) + 1U);
        n64_wr16(ctx, t_addr, tval);
        ctx->r[2] = (u32)(s32)(s8)n64_rd8s(ctx, 0x800F0A38U + (u32)p);
        return;
    }

    mult = 1;
    tval = (u16)(n64_rd16u(ctx, t_addr) + 1U);
    n64_wr16(ctx, t_addr, tval);
    n64_wr8(ctx, 0x800F2BD4U + (u32)p, 0U);
    if ((s32)n64_rd8u(ctx, 0x800F64EEU + (u32)p) == quad) {
        mult = 2;
        n64_wr16(ctx, last_addr, tval);
        n64_wr16(ctx, t_addr, 0U);
    }

    diff = quad - prev_q;
    if (diff == 3 || diff == -3) {
        diff = -diff;
    }
    step_dir = (diff < 0) ? -1 : 1;
    cur_dir = (s32)(s8)n64_rd8s(ctx, 0x800F0A38U + (u32)p);
    if (step_dir != cur_dir) {
        n64_wr8(ctx, 0x800F0A38U + (u32)p, (u32)step_dir & 0xFFU);
        n64_wr8(ctx, 0x800ED0C9U + (u32)p, (u32)quad & 0xFFU);
        n64_wr8(ctx, 0x800F2BD4U + (u32)p, 0U);
        n64_wr8(ctx, 0x800F64EEU + (u32)p, (u32)quad & 0xFFU);
        n64_wr16(ctx, t_addr, 0U);
        ctx->r[2] = 0U;
        return;
    }

    tval = (u16)(n64_rd16u(ctx, t_addr) + 1U);
    n64_wr16(ctx, t_addr, tval);
    if (((prev_q + cur_dir) & 3) != quad) {
        n64_wr8(ctx, 0x800F0A38U + (u32)p, (u32)step_dir & 0xFFU);
        n64_wr8(ctx, 0x800ED0C9U + (u32)p, (u32)quad & 0xFFU);
        n64_wr8(ctx, 0x800F2BD4U + (u32)p, 0U);
        n64_wr16(ctx, t_addr, 0U);
        ctx->r[2] = 0U;
        return;
    }
    n64_wr8(ctx, 0x800ED0C9U + (u32)p, (u32)quad & 0xFFU);
    ctx->r[2] = (u32)(s32)(s16)(cur_dir * mult);
}

/* 0x80017BB0 helper: hide finished effect submodels 3..cnt-1 */
static void mp1_obj_hide_ended_models(N64CpuCtx *ctx, u32 obj)
{
    u32 mdl_arr;
    s32 cnt, k;

    if (obj == 0U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    cnt = (s32)(s16)n64_rd16s(ctx, obj + 0x3CU);
    if (cnt > 9) {
        cnt = 9;
    }
    if (mdl_arr != 0U) {
        for (k = 3; k < cnt; k++) {
            s16 m = (s16)n64_rd16s(ctx, mdl_arr + (u32)k * 2U);
            if (m > 0) {
                mp1_model_hide_if_mot_ended(ctx, (u32)m & 0xFFU);
            }
        }
    }
}

/* 0x80017D1C: Mp1PlayerAttachProp(omObjData *obj) */
static void mp1_player_attach_prop(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 wp, unk48, mdl_arr, d8;
    u32 obj_idx, raw_id, parent_mdl;
    s16 mdl0;
    u32 saved_r4, saved_r5, saved_r6;

    if (obj == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    unk48 = n64_rd32(ctx, obj + 0x48U);
    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (wp == 0U || unk48 == 0U || mdl_arr == 0U) {
        return;
    }
    mdl0 = (s16)n64_rd16s(ctx, mdl_arr + 0U);
    obj_idx = (n64_rd16u(ctx, wp + 0xC8U) & 1U) << 1;
    raw_id = n64_rd16u(ctx, unk48 + 0x2CU) & 0x3FFFU;
    d8 = n64_rd32(ctx, wp + 0xD8U);
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    if (d8 != 0U && (n64_rd16u(ctx, d8 + 0x58U) & 4U) != 0U) {
        parent_mdl = raw_id;
    } else {
        ctx->r[4] = raw_id;
        N64Abi_MotionIdGet(ctx);
        parent_mdl = ctx->r[2];
    }
    ctx->r[4] = (u32)(s32)mdl0;
    ctx->r[5] = parent_mdl;
    ctx->r[6] = obj_idx;
    mp1_hmf_parent_set(ctx);
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x8001802C: Mp1PlayerSquishTick(omObjData *obj) */
static void mp1_player_squish_tick(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 wp;
    u16 flags, timer, t0, t_end, blink;

    if (obj == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x50U);
    if (wp == 0U) {
        return;
    }
    flags = (u16)n64_rd16u(ctx, wp + 0x50U);
    if ((flags & 7U) != 0U) {
        f32 base_s = mp1_rd_f32(ctx, wp + 0xA0U);
        f32 sxz, sy;

        timer = (u16)(n64_rd16u(ctx, wp + 0x9CU) + 2U);
        n64_wr16(ctx, wp + 0x9CU, timer);
        if ((flags & 2U) != 0U) {
            t0 = 0x3CU;
            t_end = 0x6AU;
            sy = 0.6f;
            sxz = base_s * 1.4f;
        } else {
            t0 = 0x78U;
            t_end = 0xA6U;
            sy = 0.1f;
            sxz = base_s * 1.6f;
            if (timer >= 0x78U && (flags & 1U) != 0U) {
                flags = (u16)((flags & 0xFFFEU) | 4U);
                n64_wr16(ctx, wp + 0x50U, flags);
            }
        }
        if (timer >= t_end) {
            mp1_wr_f32(ctx, obj + 0x30U, 1.0f);
            mp1_wr_f32(ctx, obj + 0x34U, 1.0f);
            mp1_wr_f32(ctx, obj + 0x38U, 1.0f);
            n64_wr16(ctx, wp + 0x50U, (u16)(flags & 0xFFF8U));
            n64_wr16(ctx, wp + 0x9CU, 0U);
        } else if (timer <= t0) {
            mp1_wr_f32(ctx, obj + 0x30U, sxz);
            mp1_wr_f32(ctx, obj + 0x34U, sy);
            mp1_wr_f32(ctx, obj + 0x38U, sxz);
        } else if (timer <= (u16)(t0 + 10U)) {
            f32 dt = (f32)(s32)(timer - t0);
            f32 w_xz = 1.8f - dt * 0.08f;
            mp1_wr_f32(ctx, obj + 0x34U, 0.2f + dt * 0.05f);
            mp1_wr_f32(ctx, obj + 0x30U, w_xz);
            mp1_wr_f32(ctx, obj + 0x38U, w_xz);
        } else if (timer <= (u16)(t0 + 20U)) {
            f32 dt = (f32)(s32)(timer - t0 - 10U);
            f32 w_xz = 1.0f + dt * 0.05f;
            mp1_wr_f32(ctx, obj + 0x34U, 0.9f - dt * 0.05f);
            mp1_wr_f32(ctx, obj + 0x30U, w_xz);
            mp1_wr_f32(ctx, obj + 0x38U, w_xz);
        } else if (timer <= (u16)(t0 + 30U)) {
            f32 dt = (f32)(s32)(timer - t0 - 20U);
            f32 w_xz = 1.4f - dt * 0.04f;
            mp1_wr_f32(ctx, obj + 0x34U, 0.7f + dt * 0.05f);
            mp1_wr_f32(ctx, obj + 0x30U, w_xz);
            mp1_wr_f32(ctx, obj + 0x38U, w_xz);
        } else if (timer <= (u16)(t0 + 38U)) {
            f32 dt = (f32)(s32)(timer - t0 - 30U);
            f32 w_xz = 1.0f + dt * 0.02f;
            mp1_wr_f32(ctx, obj + 0x34U, 1.3f - dt * 0.1f);
            mp1_wr_f32(ctx, obj + 0x30U, w_xz);
            mp1_wr_f32(ctx, obj + 0x38U, w_xz);
        } else {
            f32 dt = (f32)(s32)(timer - t0 - 38U);
            f32 w_xz = 1.1f - dt * 0.01f;
            mp1_wr_f32(ctx, obj + 0x34U, 0.3f + dt * 0.1f);
            mp1_wr_f32(ctx, obj + 0x30U, w_xz);
            mp1_wr_f32(ctx, obj + 0x38U, w_xz);
        }
    }
    blink = (u16)n64_rd16u(ctx, wp + 0xAEU);
    if (blink != 0U) {
        u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
        u8 b0;
        u32 hide_bit;
        blink--;
        n64_wr16(ctx, wp + 0xAEU, blink);
        if (blink == 0U) {
            if (n64_rd16u(ctx, 0x800F370CU) != 0U) {
                n64_wr16(ctx, wp + 0xAEU, 1U);
            } else {
                n64_wr8(ctx, wp + 0xB0U, 1U);
            }
        }
        b0 = (u8)n64_rd8u(ctx, wp + 0xB0U);
        hide_bit = ((b0 & 1U) == 0U) ? 4U : 0U;
        if (mdl_arr != 0U) {
            u32 saved_r4 = ctx->r[4];
            u32 saved_r5 = ctx->r[5];
            u32 saved_r6 = ctx->r[6];
            ctx->r[4] = (u32)(s32)(s16)n64_rd16s(ctx, mdl_arr + 0U);
            ctx->r[5] = 4U;
            ctx->r[6] = hide_bit;
            N64Abi_ModelAttrSet(ctx);
            ctx->r[4] = saved_r4;
            ctx->r[5] = saved_r5;
            ctx->r[6] = saved_r6;
        }
        n64_wr8(ctx, wp + 0xB0U, ((u32)b0 + 1U) & 3U);
    }
    mp1_obj_hide_ended_models(ctx, obj);
}

/* 0x8000A988: Mp1PlayerPushSub(omObjData *obj, f32 nx, f32 nz) */
static void mp1_player_push_sub(N64CpuCtx *ctx)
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

    mp1_wr_f32(ctx, wp + 0x4CU, (n64_rd16u(ctx, wp + 0x5CU) & 0x200U) ? 0.7f : 0.6f);
    ctx->r[4] = obj;
    ctx->r[5] = 6U;
    N64Abi_PlayerMotionSet(ctx);

    p_idx = n64_rd8u(ctx, wp + 0x56U);
    sx = (s32)(s8)n64_rd8s(ctx, 0x800ECE14U + p_idx);
    sy = (s32)(s8)n64_rd8s(ctx, 0x800F3843U + p_idx);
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
            mp1_player_stick_avg(ctx);
            packed = ctx->r[2];
        }
        avg_x = (s32)(s16)((packed >> 16) & 0xFFFFU);
        avg_y = (s32)(s16)(packed & 0xFFFFU);
        mp1_wr_f32(ctx, wp + 0x3CU,
            N64Atan2d((f32)avg_x, (f32)(-avg_y)) + mp1_rd_f32(ctx, wp + 0x60U));
        mp1_wr_f32(ctx, wp + 0x40U, 18.0f);
    } else {
        f32 yaw = mp1_rd_f32(ctx, wp + 0x3CU);
        f32 dot = N64Sind(yaw) * bnx.s + N64Cosd(yaw) * bnz.s;
        mp1_wr_f32(ctx, wp + 0x40U, (dot < 0.0f) ? 18.0f : -18.0f);
    }
    mp1_wr_f32(ctx, wp + 0x38U, -1.47f * 0.9f);
    n64_wr16(ctx, wp + 0x50U, (u16)(n64_rd16u(ctx, wp + 0x50U) | 0x10U));

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* 0x80026A0C: Hu3DModelSubObjMeshFind(s16 hmf_id, const char *name) -> HmfSubObj* (0xB0B) or -1
 * MP1 HmfSubObj layout: +0x44 rot[3], +0x50 scale[3], +0x64 mtx[4][4], +0x94 pos[3]. */
static void mp1_model_subobj_mesh_find(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 name_vaddr = ctx->r[5];
    char name[64];
    s32 mp4_mdl;
    HSFDATA *hsf;
    s32 obj_idx = -1;
    s32 i;
    u32 sub_vaddr;
    u32 k;

    if (st == NULL || st->mem == NULL || name_vaddr == 0U ||
        hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (i = 0; i < 63; i++) {
        u8 c = (u8)n64_rd8u(ctx, name_vaddr + (u32)i);
        name[i] = (char)c;
        if (c == 0U) {
            break;
        }
    }
    name[63] = '\0';

    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum <= 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (i = 0; i < hsf->objectNum; i++) {
        if (hsf->object[i].name != NULL && strcmp(hsf->object[i].name, name) == 0) {
            obj_idx = i;
            break;
        }
    }
    /* m102 Slot Machine converted HSF renames "r1"/"r2"/"r3" to mp1_20_0_o5/o7/o9 */
    if (obj_idx < 0 && st->ovl_id == 2) {
        if (strcmp(name, "r1") == 0) {
            obj_idx = 5;
        } else if (strcmp(name, "r2") == 0) {
            obj_idx = 7;
        } else if (strcmp(name, "r3") == 0) {
            obj_idx = 9;
        }
    }
    if (obj_idx < 0 || obj_idx >= hsf->objectNum) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (i = 0; i < MP1_SUBOBJ_MAX; i++) {
        if (mp1SubObjs[i].used && mp1SubObjs[i].hmf_id == (s16)hmf_id &&
            mp1SubObjs[i].obj_idx == (s16)obj_idx) {
            ctx->r[2] = mp1SubObjs[i].vaddr;
            return;
        }
    }
    sub_vaddr = N64HeapAlloc(ctx->mem, 0xB0U, 0x534F424AU);
    if (sub_vaddr == 0U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    for (k = 0U; k < 0xB0U; k += 4U) {
        n64_wr32(ctx, sub_vaddr + k, 0U);
    }
    mp1_wr_f32(ctx, sub_vaddr + 0x44U, hsf->object[obj_idx].mesh.base.rot.x);
    mp1_wr_f32(ctx, sub_vaddr + 0x48U, hsf->object[obj_idx].mesh.base.rot.y);
    mp1_wr_f32(ctx, sub_vaddr + 0x4CU, hsf->object[obj_idx].mesh.base.rot.z);
    mp1_wr_f32(ctx, sub_vaddr + 0x50U, hsf->object[obj_idx].mesh.base.scale.x);
    mp1_wr_f32(ctx, sub_vaddr + 0x54U, hsf->object[obj_idx].mesh.base.scale.y);
    mp1_wr_f32(ctx, sub_vaddr + 0x58U, hsf->object[obj_idx].mesh.base.scale.z);
    mp1_wr_f32(ctx, sub_vaddr + 0x64U, 1.0f);
    mp1_wr_f32(ctx, sub_vaddr + 0x78U, 1.0f);
    mp1_wr_f32(ctx, sub_vaddr + 0x8CU, 1.0f);
    mp1_wr_f32(ctx, sub_vaddr + 0xA0U, 1.0f);
    mp1_wr_f32(ctx, sub_vaddr + 0x94U, hsf->object[obj_idx].mesh.base.pos.x);
    mp1_wr_f32(ctx, sub_vaddr + 0x98U, hsf->object[obj_idx].mesh.base.pos.y);
    mp1_wr_f32(ctx, sub_vaddr + 0x9CU, hsf->object[obj_idx].mesh.base.pos.z);
    for (i = 0; i < MP1_SUBOBJ_MAX; i++) {
        if (!mp1SubObjs[i].used) {
            mp1SubObjs[i].used = 1U;
            mp1SubObjs[i].hmf_id = (s16)hmf_id;
            mp1SubObjs[i].obj_idx = (s16)obj_idx;
            mp1SubObjs[i].vaddr = sub_vaddr;
            break;
        }
    }
    ctx->r[2] = sub_vaddr;
}

/* 0x800224A4 wrapper: also syncs MP1 HmfSubObj (+0x44 rot) into GC HSFOBJECT */
static void mp1_mtx_rot_rpy_wrap(N64CpuCtx *ctx)
{
    u32 dst = ctx->r[4];
    N64AbiState *st;
    s32 i;

    N64Abi_MtxRotRPYF(ctx);
    if (dst == 0U) {
        return;
    }
    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    for (i = 0; i < MP1_SUBOBJ_MAX; i++) {
        if (mp1SubObjs[i].used && (mp1SubObjs[i].vaddr + 0x64U) == dst) {
            s16 hmf_id = mp1SubObjs[i].hmf_id;
            s16 obj_idx = mp1SubObjs[i].obj_idx;
            if (hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
                s16 mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
                if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
                    HSFDATA *hsf = Hu3DData[mp4_mdl].hsf;
                    if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->object != NULL &&
                        obj_idx >= 0 && obj_idx < hsf->objectNum) {
                        f32 rx = mp1_rd_f32(ctx, mp1SubObjs[i].vaddr + 0x44U);
                        f32 ry = mp1_rd_f32(ctx, mp1SubObjs[i].vaddr + 0x48U);
                        f32 rz = mp1_rd_f32(ctx, mp1SubObjs[i].vaddr + 0x4CU);
                        hsf->object[obj_idx].mesh.base.rot.x = rx;
                        hsf->object[obj_idx].mesh.base.rot.y = ry;
                        hsf->object[obj_idx].mesh.base.rot.z = rz;
                        hsf->object[obj_idx].mesh.curr.rot.x = rx;
                        hsf->object[obj_idx].mesh.curr.rot.y = ry;
                        hsf->object[obj_idx].mesh.curr.rot.z = rz;
                    }
                }
            }
            break;
        }
    }
}

/* Helper: ensure an N64 HuSprite struct exists for (grp, member) */
static u32 mp1_spr_vaddr_ensure(N64CpuCtx *ctx, N64AbiState *st, s16 grp, s16 member)
{
    u32 sv;
    u32 k;

    if (st == NULL || ctx == NULL || grp < 0 || grp >= N64_ABI_SPR_GRP_MAX ||
        !st->spr_grps[grp].used || member < 0 || member >= N64_ABI_SPR_MEM_MAX) {
        return 0U;
    }
    sv = st->spr_grps[grp].spr_vaddr[member];
    if (sv == 0U && ctx->mem != NULL) {
        sv = N64HeapAlloc(ctx->mem, 0x60U, 0x53505231U);
        if (sv != 0U) {
            for (k = 0U; k < 0x60U; k += 4U) {
                n64_wr32(ctx, sv + k, 0U);
            }
            st->spr_grps[grp].spr_vaddr[member] = sv;
        }
    }
    return sv;
}

/* 0x80066DF4 / 0x800670C4: HuSpr3DPosSet wrapper that also writes projected N64
 * screen X/Y into spr_vaddr+0x40/+0x42 (read by m105 Shell Game item arcs). */
static void mp1_hu_spr_3d_pos_set(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    N64Abi_HuSpr3DPosSet(ctx);
    if (st != NULL && grp >= 0 && grp < N64_ABI_SPR_GRP_MAX && st->spr_grps[grp].used &&
        member >= 0 && member < N64_ABI_SPR_MEM_MAX) {
        s16 mp4_spr = st->spr_grps[grp].member_spr[member];
        u32 sv = mp1_spr_vaddr_ensure(ctx, st, grp, member);
        if (sv != 0U && mp4_spr >= 0 && mp4_spr < HUSPR_MAX) {
            s16 n64_x = (s16)(HuSprData[mp4_spr].pos.x / 1.8f);
            s16 n64_y = (s16)(HuSprData[mp4_spr].pos.y / 2.0f);
            n64_wr16(ctx, sv + 0x40U, (u16)n64_x);
            n64_wr16(ctx, sv + 0x42U, (u16)n64_y);
        }
    }
}

/* 0x800675F4: HuSprGet wrapper that guarantees a valid non-NULL sprite struct */
static void mp1_hu_spr_get(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s16 grp = (s16)(ctx->r[4] & 0xFFFFU);
    s16 member = (s16)(ctx->r[5] & 0xFFFFU);

    N64Abi_HuSprGet(ctx);
    if (ctx->r[2] == 0U) {
        u32 sv = mp1_spr_vaddr_ensure(ctx, st, grp, member);
        if (sv == 0U && ctx->mem != NULL) {
            if (mp1SprScratchVaddr == 0U) {
                u32 k;
                mp1SprScratchVaddr = N64HeapAlloc(ctx->mem, 0x60U, 0x53505253U);
                if (mp1SprScratchVaddr != 0U) {
                    for (k = 0U; k < 0x60U; k += 4U) {
                        n64_wr32(ctx, mp1SprScratchVaddr + k, 0U);
                    }
                }
            }
            sv = mp1SprScratchVaddr;
        }
        ctx->r[2] = sv;
    }
}

/* 0x80005A28 wrapper:
 * 1) Preserves MP1 ground-pound action mask (work+0x5C = 0x200) and frame count
 *    across landing impact so m100 (Memory Match) & m118 (Ground Pound) register hits.
 * 2) Populates work+0x55 (punched stage ID) and applies negative work+0x40 recoil
 *    so m132 (Knock Block Tower) box-punching and Thwomp knockback work. */
static void mp1_player_tick_wrap(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 work = 0U;
    u32 p_idx = 0U;
    f32 pre_w40 = 0.0f;
    u32 pre_w5c = 0U;
    u16 status;
    u16 cur_mot;
    u32 mot_mask;
    s16 hmf_id = -1;

    if (obj != 0U) {
        work = n64_rd32(ctx, obj + 0x50U);
        if (work != 0U) {
            p_idx = n64_rd8u(ctx, work + 0x56U);
            pre_w40 = mp1_rd_f32(ctx, work + 0x40U);
            pre_w5c = n64_rd32(ctx, work + 0x5CU);
        }
    }

    N64Abi_PlayerTickCommon(ctx);

    if (obj == 0U || work == 0U || p_idx >= 4U) {
        return;
    }
    {
        u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
        if (mdl_arr != 0U) {
            hmf_id = (s16)n64_rd16s(ctx, mdl_arr);
        }
    }
    mp1GpHmf[p_idx] = hmf_id;
    status = (u16)n64_rd16u(ctx, work + 0x50U);
    cur_mot = (u16)(n64_rd16u(ctx, work + 0xCAU) & 0x3FFFU);
    mot_mask = n64_rd32(ctx, work + 0x5CU);

    /* 1) Ground-pound state preservation for m100 & m118 */
    if (cur_mot == 8U || (mot_mask & 0x00000200U) != 0U) {
        if (mp1GpFrames[p_idx] < 60U) {
            mp1GpFrames[p_idx]++;
        }
    } else if ((cur_mot == 0x11U || (pre_w5c & 0x00000200U) != 0U) &&
               (status & 0x0080U) != 0U) {
        if (mp1GpFrames[p_idx] < 10U) {
            mp1GpFrames[p_idx] = 10U;
        } else if (mp1GpFrames[p_idx] < 60U) {
            mp1GpFrames[p_idx]++;
        }
        n64_wr32(ctx, work + 0x5CU, 0x00000200U);
        mot_mask = 0x00000200U;
    } else {
        mp1GpFrames[p_idx] = 0U;
    }

    /* 2) Punch / kick vs MP1 solid stage hit (work+0x55) + negative work+0x40 recoil (m132) */
    n64_wr8(ctx, work + 0x55U, 0xFFU);
    if ((mot_mask & 0x000000C0U) != 0U) {
        f32 px = mp1_rd_f32(ctx, obj + 0x18U);
        f32 py = mp1_rd_f32(ctx, obj + 0x1CU);
        f32 pz = mp1_rd_f32(ctx, obj + 0x20U);
        f32 yaw = mp1_rd_f32(ctx, work + 0x3CU);
        f32 rad = mp1_rd_f32(ctx, work + 0x48U);
        f32 hx;
        f32 hz;
        u8 hit_sid = 0xFFU;
        if (rad < 20.0f || rad > 60.0f) {
            rad = 35.0f;
        }
        hx = px + N64Sind(yaw) * (rad + 18.0f);
        hz = pz + N64Cosd(yaw) * (rad + 18.0f);
        if (mp1_stage_wall_collision(ctx, obj, hx, py + 35.0f, hz, rad + 18.0f,
                                     NULL, NULL, &hit_sid)) {
            n64_wr8(ctx, work + 0x55U, (u32)hit_sid);
        }
    }
    if (pre_w40 < -1.0f) {
        f32 px = mp1_rd_f32(ctx, obj + 0x18U);
        f32 pz = mp1_rd_f32(ctx, obj + 0x20U);
        f32 yaw = mp1_rd_f32(ctx, work + 0x3CU);
        f32 next_w40 = pre_w40 * 0.80f;
        px += N64Sind(yaw) * (pre_w40 * 0.45f);
        pz += N64Cosd(yaw) * (pre_w40 * 0.45f);
        mp1_wr_f32(ctx, obj + 0x18U, px);
        mp1_wr_f32(ctx, obj + 0x20U, pz);
        if (next_w40 > -1.0f) {
            next_w40 = 0.0f;
        }
        mp1_wr_f32(ctx, work + 0x40U, next_w40);
    }
}

static s32 mp1_gp_mot_time_override(N64CpuCtx *ctx, f32 *out_time)
{
    s16 hmf_id = (s16)(ctx->r[4] & 0xFFFFU);
    u32 i;

    if (hmf_id < 0) {
        return 0;
    }
    for (i = 0U; i < 4U; i++) {
        if (mp1GpHmf[i] == hmf_id && mp1GpFrames[i] >= 10U) {
            *out_time = (f32)(20U + mp1GpFrames[i]);
            return 1;
        }
    }
    return 0;
}

static void mp1_motion_time_get_wrap(N64CpuCtx *ctx)
{
    f32 gp_t;

    if (mp1_gp_mot_time_override(ctx, &gp_t)) {
        n64_set_f32(ctx, 0, gp_t);
        return;
    }
    N64Abi_MotionTimeGet(ctx);
}

static void mp1_motion_shift_time_get_wrap(N64CpuCtx *ctx)
{
    f32 gp_t;

    if (mp1_gp_mot_time_override(ctx, &gp_t)) {
        n64_set_f32(ctx, 0, gp_t);
        return;
    }
    N64Abi_MotionShiftTimeGet(ctx);
}

/* Synthetic 0x80000101: mp1_hmf_alpha_set(s16 hmf_id, u8 alpha)
 * Drives real GC Hu3DModelTPLvlSet + DISPOFF for m110 ghosts and m112 bulb glow. */
static void mp1_hmf_alpha_set(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 alpha = ctx->r[5] & 0xFFU;
    s16 mp4_mdl;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    if (alpha == 0U) {
        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelTPLvlSet(mp4_mdl, 0.0f);
    } else {
        Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelTPLvlSet(mp4_mdl, (f32)alpha / 255.0f);
    }
}

/* Synthetic 0x80000102: mp1_limbo_guest_bend(s16 hmf_id, f32 bend_deg)
 * Tilts guest characters (who lack mp1mot limbo bend animations) backwards under
 * m141 Limbo Dance poles via hmf_rot_off + 0 (X pitch). */
static void mp1_limbo_guest_bend(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s32 hmf_id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    f32 bend_deg = mp1_bits_to_f32(ctx->r[5]);
    s32 chr;

    if (st == NULL || st->hmf_pool_vaddr == 0U ||
        hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    chr = st->hmfs[hmf_id].char_no;
    if (chr >= 0 && CharGuestGet((s16)chr) != CHAR_GUEST_NONE) {
        u32 base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
        mp1_wr_f32(ctx, base + st->layout->hmf_rot_off + 0U, -bend_deg);
    }
}

/* 0x800602AC wrapper: prevent infinite-looping extracted SFX from stacking in m105 */
static void mp1_fx_play_wrap(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    s32 sfx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    s32 handle;

    if (st != NULL && st->ovl_id == 5) {
        if (sfx == 0x1E4 && mp1Sfx1E4Handle >= 0) {
            N64FXStop(mp1Sfx1E4Handle);
            mp1Sfx1E4Handle = -1;
        } else if (sfx == 0x1E5 && mp1Sfx1E5Handle >= 0) {
            N64FXStop(mp1Sfx1E5Handle);
            mp1Sfx1E5Handle = -1;
        } else if (sfx == 0x1EA && mp1Sfx1EAHandle >= 0) {
            N64FXStop(mp1Sfx1EAHandle);
            mp1Sfx1EAHandle = -1;
        }
    }
    N64Abi_FXPlay(ctx);
    handle = (s32)ctx->r[2];
    if (st != NULL && st->ovl_id == 5 && handle >= 0) {
        if (sfx == 0x1E4) {
            mp1Sfx1E4Handle = handle;
            N64FXFadeOut(handle, 22);
        } else if (sfx == 0x1E5) {
            mp1Sfx1E5Handle = handle;
            N64FXFadeOut(handle, 30);
        } else if (sfx == 0x1EA) {
            mp1Sfx1EAHandle = handle;
            N64FXFadeOut(handle, 14);
        }
    }
}

s32 Mp1AbiCall(N64CpuCtx *ctx, u32 addr)
{
    switch (addr) {
    /* ---- Object Manager & Processes ---- */
    case 0x8005CF30U: N64Abi_omInitObjMan(ctx); return 1;
    case 0x8005D384U: N64Abi_omAddObj(ctx); return 1;
    case 0x8005D718U: N64Abi_omDelObj(ctx); return 1;
    case 0x8005D8B0U: N64Abi_omSetStat(ctx); return 1;
    case 0x8005D8B8U: N64Abi_omSetStatBit(ctx); return 1;
    case 0x8005D8C8U: N64Abi_omResetStatBit(ctx); return 1;
    case 0x8005D95CU: N64Abi_omSetTra(ctx); return 1;
    case 0x8005D96CU: N64Abi_omSetRot(ctx); return 1;
    case 0x8005D97CU: N64Abi_omSetSca(ctx); return 1;
    case 0x8005D98CU: N64Abi_omInitGroup(ctx); return 1;
    case 0x8005DB44U: N64Abi_omGetGroupList(ctx); return 1;
    case 0x8005DB5CU: N64Abi_omGetGroupObj(ctx); return 1;
    case 0x8005DC18U: /* omSetObjFlag */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0x10U, n64_rd32(ctx, ctx->r[4] + 0x10U) | ctx->r[5]);
        }
        return 1;
    case 0x8005DC50U:
    case 0x80063144U: N64Abi_omPrcCreate(ctx); return 1;
    case 0x8005DFB8U: N64Abi_omOvlReturnEx(ctx); return 1;
    case 0x8005EB1CU: N64Abi_omOutView(ctx); return 1;
    case 0x8005ECC0U: N64Abi_omOutViewMulti(ctx); return 1;
    case 0x8005FD5CU: N64Abi_omPauseStatGet(ctx); return 1;
    case 0x80060088U: N64Abi_omGameSysInit(ctx); return 1;
    case 0x80060F04U: N64Abi_omVibrate(ctx); return 1;
    case 0x800594E4U: /* GwCommonVarSet(s16 idx, s16 val) */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            n64_wr16(ctx, 0x800ED102U + (u32)(idx * 2), ctx->r[5] & 0xFFFFU);
        }
        return 1;
    case 0x800594FCU: /* GwCommonVarGet(s16 idx) -> u16 */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            ctx->r[2] = n64_rd16u(ctx, 0x800ED102U + (u32)(idx * 2));
        }
        return 1;
    case 0x80059798U: N64Abi_GwFlagCheck(ctx); return 1;

    /* ---- Models, Motions & Lighting ---- */
    case 0x800174C0U:
    case 0x800174F4U:
    case 0x80017528U:
    case 0x8001755CU:
    case 0x80017800U: N64Abi_ModelCreateFile(ctx); return 1;
    case 0x8001775CU: N64Abi_ObjMotionLoad(ctx); return 1;
    case 0x800178A0U: N64Abi_CamCreate(ctx); return 1;
    case 0x8001CD00U: mp1_hmf_str_hash(ctx); return 1;
    case 0x8001D240U: N64Abi_CamCreateMulti(ctx); return 1;
    case 0x8001D420U: N64Abi_CamPosSetV(ctx); return 1;
    case 0x8001D494U: N64Abi_CamPerspectiveSet(ctx); return 1;
    case 0x8001D57CU: N64Abi_CamMtxBuild(ctx); return 1;
    case 0x8001D934U: N64Abi_Cam3Dto2D(ctx); return 1;
    case 0x80017660U: N64Abi_ScissorSet(ctx); return 1;
    case 0x800176C4U: N64Abi_ViewportSet(ctx); return 1;
    case 0x80022390U: N64Abi_MtxTransF(ctx); return 1;
    case 0x80022450U: N64Abi_MtxScaleF(ctx); return 1;
    case 0x800224A4U: mp1_mtx_rot_rpy_wrap(ctx); return 1;
    case 0x800227C4U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x8002292CU: N64Abi_MtxInv3x3F(ctx); return 1;
    case 0x80022AD0U: N64Abi_MtxInvCatF(ctx); return 1;
    case 0x80023504U: N64Abi_LightDirSet(ctx); return 1;
    case 0x80023FC8U: N64Abi_ModelLink(ctx); return 1;
    case 0x80024198U: N64Abi_ModelCreateDL(ctx); return 1;
    case 0x8002451CU: N64Abi_GfxHookCreate(ctx); return 1;
    case 0x8002456CU: N64Abi_ModelKill(ctx); return 1;
    case 0x80025AD4U: /* Hu3DModelBuildDL (NOT ModelKill!) */
    case 0x80025B34U: /* Hu3DModelStaticize (NOT ModelKill!) */
        ctx->r[2] = 0U;
        return 1;
    case 0x8002578CU: /* Hu3DDispLayerFlagSet */
        n64_wr8(ctx, 0x800ED6BCU, ctx->r[4] & 0xFFU);
        return 1;
    case 0x80025798U: N64Abi_ModelPosSet(ctx); return 1;
    case 0x800257E4U: N64Abi_ModelRotSet(ctx); return 1;
    case 0x80025830U: N64Abi_ModelScaleSet(ctx); return 1;
    case 0x800258ECU: N64Abi_ModelAttrSet(ctx); return 1;
    case 0x80025BB8U: N64Abi_MotionSet(ctx); return 1;
    case 0x80025C20U: N64Abi_MotionShiftSet(ctx); return 1;
    case 0x80025CA8U: N64Abi_MotionTimeSet(ctx); return 1;
    case 0x80025D18U: mp1_motion_time_get_wrap(ctx); return 1;
    case 0x80025D40U: N64Abi_MotionLenGet(ctx); return 1;
    case 0x80025D90U: /* Hu3DModelBlendWeightGet(mdl) -> max(0.0f, hmf+0x60) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);
            f32 v = 0.0f;
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                v = mp1_rd_f32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x60U);
                if (v < 0.0f) {
                    v = 0.0f;
                }
            }
            n64_set_f32(ctx, 0, v);
        }
        return 1;
    case 0x80025E48U: N64Abi_MotionIdGet(ctx); return 1;
    case 0x80025E70U: mp1_motion_shift_time_get_wrap(ctx); return 1;
    case 0x80025EB4U: N64Abi_MotionAttrSet(ctx); return 1;
    case 0x80025F10U: N64Abi_ModelCamSet(ctx); return 1;
    case 0x80026040U: /* Hu3DModelDynVtxCreate (1-arg: s16 mdl) */
        N64Abi_DynVtxAttach(ctx, (s16)(ctx->r[4] & 0xFFFFU));
        ctx->r[2] = 0U;
        return 1;
    case 0x800370D4U: N64Abi_MotionSpeedSet(ctx); return 1;
    case 0x80026174U: ctx->r[2] = 0U; return 1; /* Hu3DModelVtxMorph (not alpha!) */
    case 0x80028498U: mp1_hmf_parent_set(ctx); return 1;
    case 0x800284E4U: mp1_hmf_parent_clear_id(ctx, (s32)(s16)(ctx->r[4] & 0xFFFFU)); return 1;
    case 0x80039C48U: /* Hu3DTexSizeGet(name, u16 *outWH) */
        if (ctx->r[5] != 0U) {
            n64_wr16(ctx, ctx->r[5] + 0U, 64U);
            n64_wr16(ctx, ctx->r[5] + 2U, 64U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x8002AE24U: N64Abi_SpatialGridQueryInit(ctx); return 1;
    case 0x8002B3A8U: N64Abi_SpatialGridQueryNext(ctx); return 1;

    case 0x8001E268U: N64Abi_Hu3DAnimAttrSet(ctx); return 1;
    case 0x8001E2A8U: N64Abi_Hu3DAnimBankSet(ctx); return 1;
    case 0x8001E2F8U: N64Abi_Hu3DAnimAlphaSet(ctx); return 1;
    case 0x8001E360U: N64Abi_Hu3DAnimColorSet(ctx); return 1;
    case 0x8002ADF0U: N64Abi_SpatialGridAlloc(ctx); return 1; /* HuMemAllocPtrTable */

    case 0x800177F4U: N64Abi_Hu3DAnimCreateFile(ctx); return 1; /* Hu3DAnimCreateFile */
    case 0x8001E00CU: N64Abi_Hu3DAnimCreate(ctx); return 1; /* Hu3DAnimCreate */
    case 0x8001E1D0U: N64Abi_Hu3DAnimDup(ctx); return 1; /* Hu3DAnimDup */

    /* No-op 3D engine setup functions handled by MP4 */
    case 0x8002890CU: /* Hu3DGlobalAmbColorSet (r,g,b; NOT per-model) */
    case 0x800178E8U: /* Hu3DCamLightInit */
    case 0x8001DE70U: /* Hu3DModelInit */
    case 0x80020EA0U: /* Hu3DModelSubObjCopy */
    case 0x800211BCU: /* Hu3DModelObjVtxColorSet */
    case 0x80021240U: /* Hu3DModelVtxAlphaInit */
    case 0x80021E58U: /* Hu3DParticlePoolInit */
    case 0x80021EC0U: /* Hu3DParticleSpawn */
    case 0x80023448U: /* HmfLightMaxSet */
    case 0x800234B8U: /* HmfLightColorSet */
    case 0x80025930U: /* Hu3DModelObjAttrSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x80027AC8U: N64Abi_ModelTexSwap(ctx); return 1; /* Hu3DModelTexSwap */
    case 0x80027C1CU: N64Abi_ModelUVScroll(ctx); return 1; /* Hu3DModelUVScroll */
    case 0x80027E48U: N64Abi_ModelObjUVScroll(ctx); return 1; /* Hu3DModelObjUVScroll */
    case 0x80028510U: /* Hu3DFogSet */
    case 0x80029090U: /* Hu3DAnimInit */
    case 0x80037178U: /* Hu3DShadowProjectPlane */
    case 0x80039084U: /* Hu3DTexRead */
    case 0x8003967CU: /* Hu3DTexAnimBankSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x80039644U: N64Abi_TexAnimAttrSet(ctx); return 1; /* Hu3DTexAnimAttrSet */
    case 0x8001D658U: N64Abi_CamGfxEmit(ctx); return 1; /* CamGfxEmit */
    case 0x8002346CU: /* HmfLightAttrSet */
    case 0x80026B8CU: /* Hu3DModelVtxScroll */
    case 0x80033718U: /* HmfSubObjFind */
    case 0x800622BCU: /* DebugTextPrint */
        ctx->r[2] = 0U;
        return 1;
    case 0x80023888U: N64Abi_MemFree(ctx); return 1; /* HuMemDeferredFree */
    case 0x8002859CU: N64Abi_ModelHookAttach(ctx); return 1;
    case 0x80026A0CU: mp1_model_subobj_mesh_find(ctx); return 1; /* Hu3DModelSubObjMeshFind */
    case 0x80017940U: N64Abi_CamCreateMulti(ctx); return 1;
    case 0x8001D4D4U: /* CamClipRectSet(cam, f32 clip[4]) */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C3110U);
            if (ctx->r[5] != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                f32 x0 = mp1_rd_f32(ctx, ctx->r[5] + 0U);
                f32 y0 = mp1_rd_f32(ctx, ctx->r[5] + 4U);
                f32 x1 = mp1_rd_f32(ctx, ctx->r[5] + 8U);
                f32 y1 = mp1_rd_f32(ctx, ctx->r[5] + 12U);
                if (cam_tbl != 0U) {
                    u32 dst = cam_tbl + (u32)cam * 0x4F8U + 0xD8U;
                    u32 k;
                    for (k = 0U; k < 4U; k++) {
                        n64_wr32(ctx, dst + k * 4U, n64_rd32(ctx, ctx->r[5] + k * 4U));
                    }
                }
                N64ScissorSet(cam, x0, y0, x1, y1);
            }
        }
        return 1;
    case 0x8001D520U: /* CamVpSet(cam, f32 scale[3], f32 trans[3]) */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 cam_tbl = n64_rd32(ctx, 0x800C3110U);
            if (cam >= 0 && cam < N64_CAM_MAX) {
                f32 sx = 640.0f, sy = 480.0f, sz = 511.0f;
                f32 tx = 640.0f, ty = 480.0f, tz = 511.0f;
                u32 k;
                if (ctx->r[5] != 0U) {
                    sx = mp1_rd_f32(ctx, ctx->r[5] + 0U);
                    sy = mp1_rd_f32(ctx, ctx->r[5] + 4U);
                    sz = mp1_rd_f32(ctx, ctx->r[5] + 8U);
                }
                if (ctx->r[6] != 0U) {
                    tx = mp1_rd_f32(ctx, ctx->r[6] + 0U);
                    ty = mp1_rd_f32(ctx, ctx->r[6] + 4U);
                    tz = mp1_rd_f32(ctx, ctx->r[6] + 8U);
                }
                if (cam_tbl != 0U) {
                    u32 dst = cam_tbl + (u32)cam * 0x4F8U + 0x24U;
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
                N64ViewportSet(cam, sx, sy, sz, tx, ty, tz);
            }
        }
        return 1;
    case 0x8002040CU: /* Hu3DMotCacheCreate -> small scratch block */
        ctx->r[2] = N64HeapAlloc(ctx->mem, 0x10U, 0x4D434143U);
        return 1;
    case 0x80020CC4U: /* Hu3DMotCacheFree(ptr) */
        if (ctx->r[4] != 0U) {
            u32 p = ctx->r[4];
            u32 p8 = n64_rd32(ctx, p + 8U);
            u32 p4 = n64_rd32(ctx, p + 4U);
            if (p8 != 0U) {
                ctx->r[4] = p8;
                N64Abi_DataFree(ctx);
            }
            if (p4 != 0U) {
                ctx->r[4] = p4;
                N64Abi_DataFree(ctx);
            }
            ctx->r[4] = p;
            N64Abi_DataFree(ctx);
        }
        return 1;
    case 0x80028BE0U: n64_wr8(ctx, 0x800ED0C8U, ctx->r[4] & 0xFFU); return 1;
    case 0x80028BECU: mp1_hmf_rgba_set(ctx, 0x2AU); return 1;
    case 0x80028C28U: mp1_hmf_rgba_set(ctx, 0x2EU); return 1;
    case 0x8003A060U: N64Abi_GfxLoadTexTile(ctx); return 1;

    /* ---- MP1 Player Library (All 24 Characters/Skins/Guests) ---- */
    case 0x80004D1CU: /* Mp1PlayerWallCollision(obj, f32 sphere[4], u32 flags) */
        {
            u32 obj = ctx->r[4];
            u32 sph = ctx->r[5];
            s32 hit = 0;
            u8 hit_sid = 0xFFU;

            if (sph != 0U) {
                f32 sx = mp1_rd_f32(ctx, sph + 0U);
                f32 sy = mp1_rd_f32(ctx, sph + 4U);
                f32 sz = mp1_rd_f32(ctx, sph + 8U);
                f32 srad = mp1_rd_f32(ctx, sph + 12U);
                hit = mp1_stage_wall_collision(ctx, obj, sx, sy, sz, srad, NULL, NULL, &hit_sid);
            }
            n64_wr8(ctx, 0x800F3704U, hit ? (u32)hit_sid : 0xFFU);
            n64_wr16(ctx, 0x800B8956U, hit ? 1U : 0U);
            ctx->r[2] = hit ? 1U : 0U;
        }
        return 1;
    case 0x800051D4U: /* Mp1PlayerGroundHeightGet(obj, f32 x, f32 y, f32 z, Vec *outNrm) */
        {
            u32 obj = ctx->r[4];
            f32 qx = mp1_bits_to_f32(ctx->r[5]);
            f32 qy = mp1_bits_to_f32(ctx->r[6]);
            f32 qz = mp1_bits_to_f32(ctx->r[7]);
            u32 nrm_v = N64AbiArgStack32(ctx, 4);
            f32 best_y = -65536.0f;
            Vec best_nrm = { 0.0f, 1.0f, 0.0f };
            u8 hit_sid = 0xFFU;
            s32 hit = mp1_stage_ground_query(ctx, obj, qx, qy, qz, &best_y, &best_nrm, &hit_sid);

            n64_wr8(ctx, 0x800B8958U, hit ? (u32)hit_sid : 0xFFU);
            if (obj != 0U) {
                u32 wp = n64_rd32(ctx, obj + 0x50U);
                if (wp != 0U) {
                    n64_wr8(ctx, wp + 0x53U, hit ? (u32)hit_sid : 0xFFU);
                }
            }
            if (nrm_v != 0U) {
                mp1_wr_f32(ctx, nrm_v + 0U, best_nrm.x);
                mp1_wr_f32(ctx, nrm_v + 4U, best_nrm.y);
                mp1_wr_f32(ctx, nrm_v + 8U, best_nrm.z);
            }
            n64_set_f32(ctx, 0, best_y);
        }
        return 1;
    case 0x80005A04U: /* Mp1PlayerPosSave */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, 0x800CD9B0U, n64_rd32(ctx, ctx->r[4] + 0x18U));
            n64_wr32(ctx, 0x800CD9B4U, n64_rd32(ctx, ctx->r[4] + 0x1CU));
            n64_wr32(ctx, 0x800CD9B8U, n64_rd32(ctx, ctx->r[4] + 0x20U));
        }
        return 1;
    case 0x80005A28U: mp1_player_tick_wrap(ctx); return 1;
    case 0x800078E8U: mp1_player_wind_add(ctx); return 1;
    case 0x80008EF0U: mp1_player_submodel_attach(ctx); return 1;
    case 0x80008FA0U: mp1_player_work_set(ctx, 0x38U); return 1;
    case 0x80008FB8U: mp1_player_work_set(ctx, 0x08U); return 1;
    case 0x80008FC4U: mp1_player_work_set(ctx, 0x0CU); return 1;
    case 0x80008FD0U: mp1_player_work_set(ctx, 0x48U); return 1; /* body radius */
    case 0x80008FDCU: mp1_player_work_set(ctx, 0x34U); return 1; /* body height */
    case 0x80008FE8U: mp1_player_work_set(ctx, 0x64U); return 1; /* grab reach */
    case 0x80008FF4U: mp1_player_work_set(ctx, 0x68U); return 1;
    case 0x80009000U: /* Mp1PlayerColFlagSet(obj, fl, p10) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x00U, (u16)(n64_rd16u(ctx, wp + 0x00U) | (ctx->r[5] & 0xFFFFU)));
                if ((ctx->r[5] & 2U) != 0U) {
                    n64_wr32(ctx, wp + 0x10U, ctx->r[6]);
                }
            }
        }
        return 1;
    case 0x80009028U: /* Mp1PlayerBoundsSet08 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x00U, (u16)(n64_rd16u(ctx, wp + 0x00U) | 0x0008U));
                n64_wr32(ctx, wp + 0x10U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x18U, ctx->r[6]);
                n64_wr32(ctx, wp + 0x1CU, ctx->r[7]);
                n64_wr32(ctx, wp + 0x20U, N64AbiArgStack32(ctx, 4));
                n64_wr32(ctx, wp + 0x24U, N64AbiArgStack32(ctx, 5));
            }
        }
        return 1;
    case 0x80009058U: /* Mp1PlayerBoundsSet10(obj, topY, height, minX, minZ, maxX, maxZ) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x00U, (u16)(n64_rd16u(ctx, wp + 0x00U) | 0x0010U));
                n64_wr32(ctx, wp + 0x10U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x14U, ctx->r[6]);
                n64_wr32(ctx, wp + 0x18U, ctx->r[7]);
                n64_wr32(ctx, wp + 0x1CU, N64AbiArgStack32(ctx, 4));
                n64_wr32(ctx, wp + 0x20U, N64AbiArgStack32(ctx, 5));
                n64_wr32(ctx, wp + 0x24U, N64AbiArgStack32(ctx, 6));
            }
        }
        return 1;
    case 0x80009090U: /* Mp1PlayerFlagOr20 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x00U, (u16)(n64_rd16u(ctx, wp + 0x00U) | 0x0020U));
            }
        }
        return 1;
    case 0x800090A4U: /* Mp1PlayerWorkFlagOr80 */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr8(ctx, wp + 1U, n64_rd8u(ctx, wp + 1U) | 0x80U);
            }
        }
        return 1;
    case 0x800090B8U: /* Mp1PlayerModeSet */
        n64_wr8(ctx, 0x800B8954U, ctx->r[4] & 0xFFU);
        return 1;
    case 0x800090C4U: N64Abi_PlayerFlagSet(ctx); return 1;
    case 0x800090D8U: /* Mp1ObjModelDispSet(omObjData *obj, u32 mdl_idx, u32 disp_on) */
        if (ctx->r[4] != 0U) {
            u32 mdl_arr = n64_rd32(ctx, ctx->r[4] + 0x40U);
            u32 mdl_cnt = n64_rd16u(ctx, ctx->r[4] + 0x3CU);
            u32 idx = ctx->r[5] & 0xFFFFU;
            if (mdl_arr != 0U && idx < mdl_cnt) {
                s16 hmf_id = (s16)n64_rd16s(ctx, mdl_arr + idx * 2U);
                if (hmf_id >= 0) {
                    u32 sr4 = ctx->r[4], sr5 = ctx->r[5], sr6 = ctx->r[6];
                    ctx->r[4] = (u32)(s32)hmf_id;
                    ctx->r[5] = 0x4U;
                    ctx->r[6] = (sr6 == 0U) ? 0x4U : 0U;
                    N64Abi_ModelAttrSet(ctx);
                    ctx->r[4] = sr4;
                    ctx->r[5] = sr5;
                    ctx->r[6] = sr6;
                }
            }
        }
        return 1;
    case 0x8000940CU: N64Abi_omSetRot(ctx); return 1;
    case 0x80009500U: N64Abi_PlayerLibInit(ctx); return 1;
    case 0x80009624U: mp1_player_sfx_trigger(ctx); return 1;
    case 0x8000979CU: N64Abi_PlayerCreate(ctx); return 1;
    case 0x80009C90U: mp1_player_stick_avg(ctx); return 1;
    case 0x80009D48U: N64Abi_StickClamp60(ctx); return 1;
    case 0x80009E20U: mp1_player_stick_avg_reset(ctx); return 1;
    case 0x80009E4CU: mp1_stick_spin_detect(ctx); return 1; /* Mp1StickSpinDetect */
    case 0x8000A534U: mp1_player_throw(ctx); return 1;
    case 0x8000A634U: mp1_player_carry_start(ctx); return 1;
    case 0x8000A6F4U: mp1_player_drop_detach(ctx); return 1;
    case 0x8000A72CU: N64Abi_Vec2NormDot(ctx); return 1;
    case 0x8000A910U: mp1_col_box_check_xz(ctx); return 1;
    case 0x8000C144U: /* Mp1PadSystemStatGet */
        {
            u32 fl = n64_rd32(ctx, 0x800CDAF0U);
            if ((fl & 2U) != 0U) {
                ctx->r[2] = 0x100U;
            } else if ((fl & 1U) != 0U) {
                ctx->r[2] = 0x200U;
            } else {
                ctx->r[2] = n64_rd32(ctx, 0x800CDAECU);
            }
        }
        return 1;
    case 0x800179C0U: /* Mp1CharFaceInit(s32 count) -> u8 total */
        {
            s32 cnt = (s32)ctx->r[4];
            u32 cur = n64_rd8u(ctx, 0x800C3001U);
            if (cnt > 0) {
                cur = (cur + (u32)cnt) & 0xFFU;
                n64_wr8(ctx, 0x800C3001U, cur);
            }
            ctx->r[2] = cur;
        }
        return 1;
    case 0x80017A50U: /* Mp1PlayerMotIdGet(obj) -> work+0xCA & 0x3FFF */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            ctx->r[2] = (wp != 0U) ? (n64_rd16u(ctx, wp + 0xCAU) & 0x3FFFU) : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x80017B4CU: mp1_model_hide_if_mot_ended(ctx, ctx->r[4] & 0xFFU); return 1;
    case 0x80017BB0U: mp1_obj_hide_ended_models(ctx, ctx->r[4]); return 1;
    case 0x80017C0CU: N64Abi_PlayerEffectSpawn(ctx); return 1;
    case 0x80017D1CU: mp1_player_attach_prop(ctx); return 1; /* Mp1PlayerAttachProp */
    case 0x8001802CU: mp1_player_squish_tick(ctx); return 1; /* Mp1PlayerSquishTick */
    case 0x80018450U: /* Mp1PlayerStatusOr(obj, u8 bits) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr8(ctx, wp + 0x50U, n64_rd8u(ctx, wp + 0x50U) | (ctx->r[5] & 0xFFU));
                n64_wr8(ctx, wp + 0x9CU, 0U);
            }
        }
        return 1;
    case 0x80018490U: /* Mp1PlayerMotIdCheck(obj, u16 id) -> 1 if match */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            ctx->r[2] = (wp != 0U && n64_rd16u(ctx, wp + 0xCAU) == (ctx->r[5] & 0xFFFFU)) ? 1U : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x800184BCU: N64Abi_PlayerMotionSet(ctx); return 1;
    case 0x800185A4U: mp1_player_mot_set_ex(ctx); return 1;
    case 0x800186E4U:
        N64Abi_PlayerMotionSwap(ctx->r[4], (s32)(ctx->r[5] & 0xFFFFU), (s32)(ctx->r[6] & 0xFFFFU));
        return 1;
    case 0x8001874CU:
    case 0x800187D0U: N64Abi_PlayerMotionRegister(ctx); return 1;
    case 0x800093FCU: N64Abi_omSetTra(ctx); return 1;
    case 0x8000941CU: N64Abi_omSetSca(ctx); return 1;
    case 0x8000942CU: n64_wr32(ctx, 0x800B8950U, 0U); return 1;
    case 0x80009438U: n64_wr32(ctx, 0x800B8950U, 2U); return 1;
    case 0x80009448U: n64_wr32(ctx, 0x800B8950U, 3U); return 1;
    case 0x80009458U: n64_wr32(ctx, 0x800B8950U, 1U); return 1;
    case 0x80009468U:
        n64_wr32(ctx, 0x800ED430U, n64_rd32(ctx, 0x800B8950U));
        return 1;
    case 0x80009618U: n64_wr8(ctx, 0x800B8959U, ctx->r[4] & 0xFFU); return 1;
    case 0x80009730U: mp1_player_stop_all_sfx(ctx); return 1;
    case 0x80017A60U: mp1_player_action_bit_update(ctx); return 1;
    case 0x80017DB0U: N64Abi_Mp2PlayerMotTick(ctx); return 1; /* Mp1PlayerMotTick */
    case 0x800091BCU: N64Abi_PlayerAnimAttach(ctx); return 1;
    case 0x80009340U: N64Abi_PlayerAnimAttachSlot(ctx); return 1;

    /* ---- Esprites & Standard Sprites ---- */
    case 0x80018910U: N64Abi_EsprReadFile(ctx); return 1;
    case 0x8001897CU: ctx->r[2] = 0U; return 1; /* EsprPaletteColorScale */
    case 0x80018C50U: N64Abi_EsprDispOn(ctx); return 1;
    case 0x80018C90U: N64Abi_EsprDispOff(ctx); return 1;
    case 0x80018CD0U: N64Abi_EsprPosSet(ctx); return 1;
    case 0x80018CF8U: N64Abi_EsprAlphaSet(ctx); return 1;
    case 0x80018D44U: N64Abi_EsprAttrSet(ctx); return 1;
    case 0x80018D84U: N64Abi_EsprPrioSet(ctx); return 1;
    case 0x80018DC4U: N64Abi_EsprSpeedSet(ctx); return 1;
    case 0x80018E0CU:
    case 0x80018E50U: N64Abi_EsprBankSet(ctx); return 1; /* 0x80018E50 calls HuSprBankSet (0x800672DC) */
    case 0x80018F18U: N64Abi_EsprScaleSet(ctx); return 1;
    case 0x80019060U: N64Abi_InitEspriteSlot(ctx); return 1;
    case 0x80064D38U: N64Abi_HuSprGrpKill(ctx); return 1;
    case 0x80064EF4U: N64Abi_HuSprGrpCreate(ctx); return 1;
    case 0x80066DC4U: N64Abi_HuSprPosSet(ctx); return 1;
    case 0x80066DF4U: mp1_hu_spr_3d_pos_set(ctx); return 1;
    case 0x800670C4U: mp1_hu_spr_3d_pos_set(ctx); return 1;
    case 0x800671DCU: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x80067208U: N64Abi_HuSprMemberSet(ctx); return 1;
    case 0x80067284U: N64Abi_HuSprSpeedSet(ctx); return 1;
    case 0x800672B0U: N64Abi_HuSprReset(ctx); return 1;
    case 0x800672DCU: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x80067310U: N64Abi_HuSprAnimGet(ctx); return 1;
    case 0x80067328U: N64Abi_HuSprAnimStep(ctx); return 1;
    case 0x80067354U: N64Abi_HuSprScaleSet(ctx); return 1;
    case 0x80067384U: N64Abi_HuSprPriSet(ctx); return 1;
    case 0x800673B0U: N64Abi_HuSprZRotSet(ctx); return 1;
    case 0x80067480U: N64Abi_HuSprAttrReset(ctx); return 1;
    case 0x800674BCU: N64Abi_HuSprAttrSet(ctx); return 1;
    case 0x800674F4U: N64Abi_HuSprColorSet(ctx); return 1;
    case 0x8006752CU: N64Abi_HuSprTPLvlSet(ctx); return 1;
    case 0x80067558U: N64Abi_HuSprColorAlphaSet(ctx); return 1;
    case 0x80067598U: N64Abi_HuSprParentSet(ctx); return 1;
    case 0x800675F4U: mp1_hu_spr_get(ctx); return 1;
    case 0x800678A4U: N64Abi_HuSprAnimRead(ctx); return 1;
    case 0x80076FF4U: N64Abi_HuSprAnimReadFile(ctx); return 1;

    /* ---- 3D Counter / Scoreboard Object Helpers ---- */
    case 0x8006B870U: /* Mp1CounterSlotReset */
        {
            u32 i;
            for (i = 0U; i < 4U; i++) {
                n64_wr16(ctx, 0x800E4130U + i * 2U, 0xFFFFU);
            }
        }
        return 1;
    case 0x8006B8A4U: mp1_counter_obj_create(ctx); return 1;
    case 0x8006B9B0U: N64Abi_omSetTra(ctx); return 1;
    case 0x8006B9D0U: mp1_counter_scale_set(ctx); return 1;
    case 0x8006BAD0U: /* Mp1CounterParamSet */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr32(ctx, wp + 0x1CU, ctx->r[5]);
            }
        }
        return 1;
    case 0x8006BADCU: /* Mp1CounterWorkVecSet */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr32(ctx, wp + 0x10U, ctx->r[5]);
                n64_wr32(ctx, wp + 0x14U, ctx->r[6]);
                n64_wr32(ctx, wp + 0x18U, ctx->r[7]);
            }
        }
        return 1;
    case 0x8006BAF0U: /* Mp1CounterValSet */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            if (wp != 0U) {
                n64_wr32(ctx, wp + 0x20U, ctx->r[5]);
            }
        }
        return 1;
    case 0x8006BAFCU: /* Mp1CounterValGet */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x50U);
            ctx->r[2] = (wp != 0U) ? n64_rd32(ctx, wp + 0x20U) : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x8006BC38U: mp1_counter_obj_tick(ctx); return 1; /* Mp1CounterObjTick */

    /* ---- Game Messages, HUD & Wipes ---- */
    case 0x80072644U: N64Abi_WipeCreateIn(ctx); return 1;
    case 0x800726ACU: N64Abi_WipeCreateOut(ctx); return 1;
    case 0x80072718U: N64Abi_WipeStatGet(ctx); return 1;
    case 0x80072724U: N64Abi_WipeColorSet(ctx); return 1;
    case 0x80075CCCU: N64Abi_GMesCreate(ctx); return 1;
    case 0x80075FE0U: N64Abi_GMesStatGet(ctx); return 1;
    case 0x800760ACU: /* GMesSlotPosSet(s16 slot, f32 x, f32 y) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (slot >= 0 && slot < 8) {
                n64_wr32(ctx, 0x800ED794U + (u32)slot * 0x68U, ctx->r[5]);
                n64_wr32(ctx, 0x800ED798U + (u32)slot * 0x68U, ctx->r[6]);
            }
        }
        return 1;
    case 0x80076174U: mp1_gmes_wait(ctx); return 1;
    case 0x8007624CU: /* GMesClose */
        ctx->r[2] = 0U;
        return 1;
    case 0x80079078U: N64Abi_GMesTimerSet(ctx); return 1;
    case 0x800790C0U: N64Abi_GMesTimerKill(ctx); return 1;
    case 0x8007B168U: ctx->r[2] = 0U; return 1; /* HuFontPreload */

    /* ---- Audio ---- */
    case 0x80010ED4U: /* SndDriverAuxNoop */
    case 0x80011A30U: /* SndDriverReset */
        if (addr == 0x80011A30U) {
            n64_wr32(ctx, 0x800CEAACU, 0U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x80060128U: N64Abi_SeqPlay(ctx); return 1;
    case 0x80060198U: N64Abi_SeqStop(ctx); return 1;
    case 0x800601D4U: N64Abi_SeqFadeOut(ctx); return 1;
    case 0x80060214U: /* SeqMasterVolSet */
    case 0x800603F0U: /* FXAllVolSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x800602ACU: mp1_fx_play_wrap(ctx); return 1;
    case 0x80000101U: mp1_hmf_alpha_set(ctx); return 1;
    case 0x80000102U: mp1_limbo_guest_bend(ctx); return 1;
    case 0x8006035CU:
    case 0x800607C4U: N64Abi_FXVolSet(ctx); return 1;
    case 0x80060398U: N64Abi_FXAllFadeOut(ctx); return 1;
    case 0x80060440U: N64Abi_FXPitchSet(ctx); return 1;
    case 0x80060468U: N64Abi_CharFXPlay(ctx); return 1;
    case 0x80060540U: N64Abi_FXPlayerPlay(ctx); return 1;
    case 0x80060618U: N64Abi_CharFXPlayerPlay(ctx); return 1;
    case 0x8006071CU: N64Abi_FXStop(ctx); return 1;
    case 0x80060758U: N64Abi_FXStopBySfxId(ctx); return 1;
    case 0x8006073CU: N64Abi_FXAllStop(ctx); return 1;

    /* ---- Data & Memory ---- */
    case 0x800145B0U: N64Abi_DataRead(ctx); return 1;
    case 0x80038A9CU: N64Abi_TexAnimCreateFromPtr(ctx); return 1; /* Hu3DTexAnimCreateFromPtr */
    case 0x80014730U:
    case 0x8003B6C8U: N64Abi_DataFree(ctx); return 1;
    case 0x80023668U: N64Abi_MemAlloc(ctx); return 1;
    case 0x80023684U: N64Abi_MemAllocTag(ctx); return 1;
    case 0x80023728U: N64Abi_MemFree(ctx); return 1;
    case 0x8003B6A4U: N64Abi_MemAlloc(ctx); return 1;

    /* ---- Math, Matrix, Libc & OS ---- */
    case 0x8001758CU: N64Abi_rand8(ctx); return 1;
    case 0x80023A38U: N64Abi_bcopy(ctx); return 1;
    case 0x80029518U: N64Abi_AngleWrap360(ctx); return 1;
    case 0x8002956CU: N64Abi_VecNormalize(ctx); return 1;
    case 0x800295FCU: N64Abi_CalcTriNormalS16(ctx); return 1;
    case 0x800296FCU: N64Abi_EdgeCrossXZ(ctx); return 1;
    case 0x80029764U: N64Abi_CalcTriPlaneY(ctx); return 1;
    case 0x8002C37CU: N64Abi_MtxCopyF(ctx); return 1;
    case 0x800855B0U:
    case 0x800B1750U: N64Abi_sqrtf(ctx); return 1;
    case 0x800855C0U: N64Abi_cosf(ctx); return 1; /* ROM-verified cosf */
    case 0x80085A90U: N64Abi_guLookAt(ctx); return 1;
    case 0x80086F08U: N64Abi_guMtxL2F(ctx); return 1;
    case 0x80086FB0U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x800870F0U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x80087280U: N64Abi_guMtxCatL(ctx); return 1;
    case 0x80087980U: N64Abi_guRotateF(ctx); return 1;
    case 0x80088060U: N64Abi_sinf(ctx); return 1; /* ROM-verified sinf */
    case 0x80088200U: N64Abi_guTranslateF(ctx); return 1;
    case 0x80088254U: N64Abi_guTranslate(ctx); return 1;
    case 0x800882D0U: N64Abi_rand16(ctx); return 1;
    case 0x80089230U: N64Abi_osVirtualToPhysical(ctx); return 1;
    case 0x8008B6A0U: ctx->r[2] = 0U; return 1; /* osViBlack */
    case 0x8008C520U: N64Abi_osSyncPrintf(ctx); return 1;
    case 0x80093780U: N64Abi_osGetCount(ctx); return 1;
    case 0x8009B618U: N64Abi_fmod(ctx); return 1;
    case 0x8009B6F0U: N64Abi_floor(ctx); return 1;
    case 0x8009B770U: N64Abi_memset(ctx); return 1;
    case 0x8009B850U: N64Abi_strcmp(ctx); return 1;
    case 0x8009C2A0U: N64Abi_guLookAtF(ctx); return 1;
    case 0x8009E060U: N64Abi_guRotateF(ctx); return 1;
    case 0x8009EA40U: N64Abi_guTranslateF(ctx); return 1;
    case 0x8009ECB0U: N64Abi_guRotateRPYF(ctx); return 1;
    case 0x800A0A20U: N64Abi_guMtxF2L(ctx); return 1;
    case 0x800A0D00U: N64Abi_VecSet(ctx); return 1;
    case 0x800A1200U: N64Abi_VecLength(ctx); return 1;
    case 0x800A1480U: N64Abi_VecDot(ctx); return 1;
    case 0x800A2A50U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x800AC0B0U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x800AEAC0U: N64Abi_sindf(ctx); return 1;
    case 0x800AEFD0U: N64Abi_cosdf(ctx); return 1;
    case 0x800AF2E0U: N64Abi_sincosdf(ctx); return 1;
    case 0x800B0CD8U: N64Abi_atan2df(ctx); return 1;

    /* ---- Pass 4: Remaining 58 ROM-Verified MP1 Syscalls ---- */
    case 0x800006E4U: /* Mp1PlayerYOrFallback(omObjData *obj, f32 fallback) */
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
                        res = mp1_rd_f32(ctx, obj + 0x1CU);
                    }
                }
            }
            n64_set_f32(ctx, 0, res);
        }
        return 1;
    case 0x80004578U: mp1_player_step_move(ctx); return 1;
    case 0x80008FACU: mp1_player_work_set(ctx, 0x44U); return 1;
    case 0x8000947CU: mp1_player_find_by_54(ctx); return 1;
    case 0x800096B0U: mp1_player_sfx_forced(ctx); return 1;
    case 0x8000A1C0U: mp1_col_local_xform(ctx); return 1;
    case 0x8000C544U: /* MusSeqTempoGet */
    case 0x80060288U: /* HuAudSeqTempoGet */
        ctx->r[2] = 120U;
        return 1;
    case 0x80014614U: N64Abi_DataRead(ctx); return 1;
    case 0x80014750U: /* HuDataFreeNullSafe */
        if (ctx->r[4] != 0U) {
            N64Abi_DataFree(ctx);
        }
        return 1;
    case 0x800184A8U: /* Mp1PlayerMotIdCheckWork(work, u16 id) */
        ctx->r[2] = (ctx->r[4] != 0U && n64_rd16u(ctx, ctx->r[4] + 0xCAU) == (ctx->r[5] & 0xFFFFU)) ? 1U : 0U;
        return 1;
    case 0x80018FBCU: /* EsprAnimParamSet(u16 id, s16 a1, s16 a2, s16 a3) */
        {
            u32 tbl = n64_rd32(ctx, 0x800ED5C4U);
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
    case 0x800191F8U: N64Abi_EsprKill(ctx); return 1;
    case 0x800202E8U: N64Abi_MotCacheCreate(ctx); return 1;
    case 0x80020958U: N64Abi_MotCachePose(ctx); return 1;
    case 0x80022B30U: N64Abi_MtxRotXF(ctx); return 1;
    case 0x80022C00U: N64Abi_MtxRotYF(ctx); return 1;
    case 0x80022CCCU: N64Abi_MtxRotZF(ctx); return 1;
    case 0x80023C14U: N64Abi_ModelCreateFromPtr(ctx); return 1;
    case 0x80024464U: /* Hu3DModelLinkWithByte0(s16 mdl, u8 b0) */
        {
            u32 b0 = ctx->r[5] & 0xFFU;
            u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);
            s32 res;
            N64Abi_ModelLink(ctx);
            res = (s32)(s16)(ctx->r[2] & 0xFFFFU);
            if (hmf_tbl != 0U && res >= 0 && res < N64_ABI_HMF_MAX) {
                n64_wr8(ctx, hmf_tbl + (u32)res * N64_HMF_STRIDE, b0);
            }
        }
        return 1;
    case 0x80025DD8U: /* Hu3DModelBlendMotLenGet(s16 mdl) -> f32 */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX &&
                n64_rd16s(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x60U) < 0) {
                n64_set_f32(ctx, 0, 0.0f);
            } else {
                N64Abi_MotionLenGet(ctx);
            }
        }
        return 1;
    case 0x80025FC8U: /* Hu3DModelField50Set(s16 mdl, u32 val) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800F2B7CU);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                n64_wr32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x50U, ctx->r[5]);
            }
        }
        return 1;
    case 0x80028784U: N64Abi_MotionCreateFromPtr(ctx); return 1;
    case 0x800288D8U: N64Abi_MotionLenFromId(ctx); return 1;
    case 0x80028928U: mp1_hmf_mot_attr_mask(ctx); return 1;
    case 0x80028C64U: mp1_hmf_rgba_half_set(ctx); return 1;
    case 0x800369FCU: mp1_mot_time_advance(ctx); return 1;
    case 0x80036ABCU: /* Hu3DMotClearC0(void *p) */
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0xC0U, 0U);
        }
        return 1;
    case 0x800597DCU: /* GwFlagSet(s32 flag) */
        {
            s32 f = (s32)ctx->r[4];
            if (f >= 0 && f < 512) {
                u32 addr = 0x800ED148U + (u32)(f >> 3);
                n64_wr8(ctx, addr, n64_rd8u(ctx, addr) | (1U << (f & 7)));
            }
        }
        return 1;
    case 0x8005D4E0U: N64Abi_omSetObjPrio(ctx); return 1;
    case 0x8005DB84U: N64Abi_omSetGroupObjFlag(ctx); return 1;
    case 0x8006761CU: N64Abi_HuSprClipRectSet(ctx); return 1;
    case 0x8006765CU: N64Abi_HuSprClipOriginSet(ctx); return 1;
    case 0x8006768CU: N64Abi_HuSprClipSizeSet(ctx); return 1;
    case 0x8006B9C0U: N64Abi_omSetRot(ctx); return 1;
    case 0x8006BB08U: mp1_counter_disp_set(ctx); return 1;
    case 0x80076080U: /* GMesSlotWorkSet(s16 slot, s16 val) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (slot >= 0 && slot < 8) {
                n64_wr16(ctx, 0x800ED746U + (u32)slot * 0x68U, ctx->r[5] & 0xFFFFU);
            }
        }
        return 1;
    case 0x80087C60U: N64Abi_guRotateRPYF(ctx); return 1;
    case 0x8008C490U: N64Abi_sprintf(ctx); return 1;
    case 0x8009AFD0U: N64Abi_asin(ctx); return 1;
    case 0x800A0B90U: N64Abi_guMtxL2F(ctx); return 1;

    case 0x8000A988U: mp1_player_push_sub(ctx); return 1; /* Mp1PlayerPushSub */
    case 0x8000C748U: /* MusSeqStatGet(chan, outStat[8]) */
        if (ctx->r[5] != 0U) {
            n64_wr32(ctx, ctx->r[5] + 0U, 0U);
            n64_wr32(ctx, ctx->r[5] + 4U, 0U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x8002019CU: N64Abi_Hu3DAnimKill(ctx); return 1; /* Hu3DAnimKill */
    case 0x800343C8U: N64Abi_Hu3DMotionKill(ctx); return 1; /* Hu3DMotionKill */
    case 0x8006503CU: N64Abi_HuSprMemberDel(ctx); return 1; /* HuSprMemberDel */

    /* Pass 4 ROM-verified safe no-ops (low-level Mus driver, HMF tex/vtx/anim, col substeps) */
    case 0x80000F3CU: /* Mp1PlayerColCheckSub */
    case 0x80002C48U: /* Mp1PlayerJumpColSub */
    case 0x8000BEBCU: /* MusSeqPause */
    case 0x8000C5C4U: /* MusSeqResume */
    case 0x8000C64CU: /* MusSeqTempoSet */
    case 0x8001249CU: /* MusChanVolSet */
    case 0x80028180U: N64Abi_ModelSubObjVtxColorSet(ctx); return 1; /* Hu3DModelSubObjVtxColorSet */
    case 0x80038178U: /* HmfTexFind */
    case 0x80038D5CU: /* Hu3DTexAnimAttach */
    case 0x80039970U: /* Hu3DTexAnimSpeedSet */
    case 0x800399F0U: /* Hu3DTexAnimKill */
    case 0x80060268U: /* HuAudSeqTempoSet */
        ctx->r[2] = 0U;
        return 1;

    default:
        return 0;
    }
}
