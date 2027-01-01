/* Mario Party 3 (N64, NMVE US 1.0) Main-Segment + Shared ovl_82 Engine ABI.
 *
 * Maps all verified MP3 main-segment functions AND shared minigame helper
 * overlay (ovl_82 @ 0x800D6B70..0x800EC5E0) functions (91.75% call-weighted
 * coverage across all 71 minigame overlays) and global addresses (96.13%
 * ref-weighted coverage) onto the shared n64_abi_common.c + n64lib runtime.
 *
 * Pure 7-bit ASCII C89, MWCC 1.3.2 compatible.
 */
#include "n64mg/n64_abi.h"
#include "game/window.h"
#include "game/chrman.h"
#include "game/hsfman.h"
#include "mp3_mes.inc"

/* ---- Native MP4-backed HuWin & HuMesRead bridge for MP3 (M.P.I.Q., Curtain Call, Game Guy) ---- */
#define MP3_WIN_MAX 8

typedef struct mp3_win_slot {
    u8 used;
    s16 mp4_win;
    u8 insert_buf[8][128];
} Mp3WinSlot;

static Mp3WinSlot mp3Wins[MP3_WIN_MAX];
static u8 mp3WinInited = 0U;

static const char *mp3_mes_lookup(u32 msg_id)
{
    s32 lo = 0;
    s32 hi = MP3_MES_COUNT - 1;
    u16 target = (u16)(msg_id & 0xFFFFU);

    if (target >= 0x1C60U && target <= 0x1C67U) {
        s32 n64_c = (s32)(target - 0x1C60U);
        s32 p;
        for (p = 0; p < 4; p++) {
            s32 mp4_c = GWPlayerCfg[p].character;
            if (N64CharOf(mp4_c, N64_GAME_MP3) == n64_c) {
                char *gn = CharGuestNameGet((s16)mp4_c);
                if (gn != NULL && gn[0] != '\0') {
                    return gn;
                }
                break;
            }
        }
    }
    while (lo <= hi) {
        s32 mid = (lo + hi) >> 1;
        if (mp3MesTable[mid].id == target) {
            return (const char *)&mp3MesBlob[mp3MesTable[mid].off];
        }
        if (mp3MesTable[mid].id < target) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return NULL;
}

static void mp3_ascii_to_mp4_font(const u8 *src, u8 *dst, s32 dst_cap)
{
    s32 o = 0;
    s32 i = 0;

    if (src == NULL || dst == NULL || dst_cap <= 1) {
        return;
    }
    while (src[i] != 0U && o < dst_cap - 1) {
        u8 c = src[i++];
        if (c == 0x20U || c == 0x1AU) {
            dst[o++] = 0x10U;
        } else if (c == '"') {
            dst[o++] = 0x5BU;
        } else if (c == '\'') {
            dst[o++] = 0x5CU;
        } else if (c == '(') {
            dst[o++] = 0x5DU;
        } else if (c == ')') {
            dst[o++] = 0x5EU;
        } else if (c == '/') {
            dst[o++] = 0x5FU;
        } else if (c == ':') {
            dst[o++] = 0x7BU;
        } else if (c == '&') {
            dst[o++] = 0x7EU;
        } else if (c == ',') {
            dst[o++] = 0x82U;
        } else if (c == '.') {
            dst[o++] = 0x85U;
        } else if (c == '!') {
            dst[o++] = 0xC2U;
        } else if (c == '?') {
            dst[o++] = 0xC3U;
        } else if (c == '-') {
            dst[o++] = 0x3DU;
        } else {
            dst[o++] = c;
        }
    }
    dst[o] = 0U;
}

void Mp3WinShutdown(void)
{
    s32 i;

    for (i = 0; i < MP3_WIN_MAX; i++) {
        if (mp3Wins[i].used && mp3Wins[i].mp4_win >= 0) {
            HuWinKill(mp3Wins[i].mp4_win);
        }
        mp3Wins[i].used = 0U;
        mp3Wins[i].mp4_win = -1;
    }
    mp3WinInited = 0U;
}

static void mp3_win_init(void)
{
    s32 i;

    if (!mp3WinInited) {
        for (i = 0; i < MP3_WIN_MAX; i++) {
            mp3Wins[i].used = 0U;
            mp3Wins[i].mp4_win = -1;
        }
        HuWinInit(0);
        mp3WinInited = 1U;
    }
}

static void mp3_win_create(N64CpuCtx *ctx)
{
    s16 x = (s16)(ctx->r[4] & 0xFFFFU);
    s16 y = (s16)(ctx->r[5] & 0xFFFFU);
    s16 w = (s16)(ctx->r[6] & 0xFFFFU);
    s16 h = (s16)(ctx->r[7] & 0xFFFFU);
    s32 i;
    s16 mp4_w;
    f32 sx, sy;
    s16 sw, sh;

    mp3_win_init();
    for (i = 0; i < MP3_WIN_MAX; i++) {
        if (!mp3Wins[i].used) {
            break;
        }
    }
    if (i >= MP3_WIN_MAX) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    sx = (f32)x * 1.8f;
    sy = (f32)y * 2.0f;
    sw = (s16)((f32)w * 1.8f);
    sh = (s16)((f32)h * 2.0f);
    if (sw < 64) { sw = 64; }
    if (sh < 32) { sh = 32; }
    mp4_w = HuWinCreate(sx, sy, sw, sh, 0);
    if (mp4_w < 0) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    HuWinPriSet(mp4_w, 20);
    memset(&mp3Wins[i], 0, sizeof(Mp3WinSlot));
    mp3Wins[i].used = 1U;
    mp3Wins[i].mp4_win = mp4_w;
    ctx->r[2] = (u32)i;
}

static void mp3_win_insert_mes_set(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 val = ctx->r[5];
    s32 slot = (s32)(s16)(ctx->r[6] & 0xFFFFU);

    if (id < 0 || id >= MP3_WIN_MAX || !mp3Wins[id].used || mp3Wins[id].mp4_win < 0) {
        return;
    }
    if (slot < 0 || slot >= 8) {
        return;
    }
    if (val >= 0x80000000U) {
        u8 *host = N64RecompTryPtr(ctx->mem, val);
        if (host != NULL) {
            mp3_ascii_to_mp4_font(host, mp3Wins[id].insert_buf[slot], 128);
            HuWinInsertMesSet(mp3Wins[id].mp4_win, MAKE_MESSID_PTR(mp3Wins[id].insert_buf[slot]), (s16)slot);
        }
    } else {
        const char *txt = mp3_mes_lookup(val);
        if (txt != NULL) {
            HuWinInsertMesSet(mp3Wins[id].mp4_win, MAKE_MESSID_PTR(txt), (s16)slot);
        }
    }
}

static void mp3_win_mes_set(N64CpuCtx *ctx)
{
    s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 val = ctx->r[5];
    const char *txt;

    if (id < 0 || id >= MP3_WIN_MAX || !mp3Wins[id].used || mp3Wins[id].mp4_win < 0) {
        return;
    }
    if (val >= 0x80000000U) {
        u8 *host = N64RecompTryPtr(ctx->mem, val);
        if (host != NULL) {
            mp3_ascii_to_mp4_font(host, mp3Wins[id].insert_buf[7], 128);
            HuWinMesSet(mp3Wins[id].mp4_win, MAKE_MESSID_PTR(mp3Wins[id].insert_buf[7]));
        }
        return;
    }
    txt = mp3_mes_lookup(val);
    if (txt != NULL) {
        HuWinMesSet(mp3Wins[id].mp4_win, MAKE_MESSID_PTR(txt));
    }
}

static void mp3_mes_read(N64CpuCtx *ctx)
{
    const char *txt = mp3_mes_lookup(ctx->r[4]);
    u32 len;
    u32 buf;

    if (txt == NULL || ctx->mem == NULL) {
        ctx->r[2] = 0U;
        return;
    }
    len = (u32)strlen(txt) + 1U;
    buf = N64HeapAlloc(ctx->mem, (len + 15U) & ~15U, 0x4D455352U);
    if (buf != 0U) {
        memcpy(n64_ptr(ctx, buf), txt, len);
    }
    ctx->r[2] = buf;
}

extern void N64Abi_omInitGroup(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupList(N64CpuCtx *ctx);
extern void N64Abi_omGetGroupObj(N64CpuCtx *ctx);
extern void N64Abi_omOutViewEyeTgt(N64CpuCtx *ctx);
extern void N64Abi_ModelCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_ModelCreateDL(N64CpuCtx *ctx);
extern void N64Abi_ModelSubObjFind(N64CpuCtx *ctx);
extern void N64Abi_MotionCreateFromPtr(N64CpuCtx *ctx);
extern void N64Abi_EsprAlphaSet(N64CpuCtx *ctx);
extern void N64Abi_EsprZRotSet(N64CpuCtx *ctx);
extern void N64Abi_EsprReset(N64CpuCtx *ctx);
extern void N64Abi_CamCreateMulti(N64CpuCtx *ctx);
extern void N64Abi_CamPosSetV(N64CpuCtx *ctx);
extern void N64Abi_CamMtxBuild(N64CpuCtx *ctx);
extern void N64Abi_Cam3Dto2D(N64CpuCtx *ctx);
extern void N64Abi_BGColorSet(N64CpuCtx *ctx);
extern void N64Abi_VecNormalize(N64CpuCtx *ctx);
extern void N64Abi_VecDot(N64CpuCtx *ctx);
extern void N64Abi_Vec2NormDot(N64CpuCtx *ctx);
extern void N64Abi_CalcTriNormalS16(N64CpuCtx *ctx);
extern void N64Abi_CalcTriPlaneY(N64CpuCtx *ctx);
extern void N64Abi_EdgeCrossXZ(N64CpuCtx *ctx);
extern void N64Abi_PointInTriXZ(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryInit(N64CpuCtx *ctx);
static void mp3_player_squish_tick(N64CpuCtx *ctx);
extern void N64Abi_SpatialGridQueryNext(N64CpuCtx *ctx);
extern void N64Abi_FXAllStop(N64CpuCtx *ctx);
extern void N64Abi_fmod(N64CpuCtx *ctx);
extern void N64Abi_logf(N64CpuCtx *ctx);
extern void N64Abi_guMtxIdentF(N64CpuCtx *ctx);
extern void N64Abi_guLookAt(N64CpuCtx *ctx);
extern void N64Abi_MtxTransF(N64CpuCtx *ctx);
extern void N64Abi_MtxScaleF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotRPYF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotXF(N64CpuCtx *ctx);
extern void N64Abi_MtxRotYF(N64CpuCtx *ctx);
extern void N64Abi_HuPrcCurrentGet(N64CpuCtx *ctx);
extern void N64Abi_HuPrcChildLink(N64CpuCtx *ctx);
extern void N64Abi_HuPrcDestructorSet(N64CpuCtx *ctx);
extern void N64Abi_HuPrcVSleep(N64CpuCtx *ctx);
extern void N64Abi_HuPrcSleep(N64CpuCtx *ctx);
extern void N64Abi_HuSprGrpKill(N64CpuCtx *ctx);
extern void N64Abi_HuSpr3DPosSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprParentSet(N64CpuCtx *ctx);
extern void N64Abi_ModelHookAttach(N64CpuCtx *ctx);
extern void N64Abi_MtxInv3x3F(N64CpuCtx *ctx);
extern void N64Abi_MtxInvCatF(N64CpuCtx *ctx);
extern void N64Abi_StickClamp60(N64CpuCtx *ctx);
extern void N64Abi_MtxMulVec3x3InPlace(N64CpuCtx *ctx);
extern void N64Abi_MtxMulPointInPlace(N64CpuCtx *ctx);
extern void N64Abi_MtxMulPointYInPlace(N64CpuCtx *ctx);
extern void N64Abi_GfxLoadTexTile(N64CpuCtx *ctx);
extern void N64Abi_GfxLoadTexBlock(N64CpuCtx *ctx);
extern void N64Abi_GfxLoadTexBlock4b(N64CpuCtx *ctx);
extern void N64Abi_ModelPosGet(N64CpuCtx *ctx);
extern void N64Abi_EsprColorSet(N64CpuCtx *ctx);
extern void N64Abi_omAddObjToGroup(N64CpuCtx *ctx);
extern void N64Abi_HuSprClipOriginSet(N64CpuCtx *ctx);
extern void N64Abi_HuSprClipSizeSet(N64CpuCtx *ctx);
extern void N64Abi_SplineEvalF(N64CpuCtx *ctx);
extern void N64Abi_guScaleF(N64CpuCtx *ctx);
extern void N64Abi_PlayerEffectSpawn(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimAttrSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimBankSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimColorSet(N64CpuCtx *ctx);
extern void N64Abi_Hu3DAnimReset(N64CpuCtx *ctx);
extern void N64Abi_Hu3DMotionKill(N64CpuCtx *ctx);
extern void N64Abi_PlayerAnimAttach(N64CpuCtx *ctx);
extern void N64Abi_FXStopBySfxId(N64CpuCtx *ctx);
extern void N64Abi_MtxCopyF(N64CpuCtx *ctx);
extern void N64Abi_MtxInvAffine4x4F(N64CpuCtx *ctx);
extern void N64GMesClose(void);

typedef struct mp3_player_phys {
    f32 vy;
    f32 kvx;
    f32 kvz;
    s16 action;       /* 0=normal, 1=punch, 2=airkick, 3=gp_dive, 4=gp_land, 5=stunned */
    s16 action_timer;
    u8 hit_done;
    u8 hitstop;
    u8 pad[2];
} Mp3PlayerPhys;

static Mp3PlayerPhys mp3PlPhys[4];

static f32 mp3_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void mp3_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

/* 0x8001F6BC / 0x8001F6F8: Hu3DModelColorBytesSet(mdl, r, g, b, a) */
static void mp3_hmf_rgba_set(N64CpuCtx *ctx, u32 byte_off)
{
    s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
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

/* 0x8005F784: Mp3WinQueuePush(s16 a0, s16 a1, s16 a2, s16 a3, u16 tag) */
static void mp3_win_queue_push_raw(N64CpuCtx *ctx, s16 a0, s16 a1, s16 a2, s16 a3, u16 tag)
{
    u32 idx = n64_rd8u(ctx, 0x800D1F34U);
    u32 base = 0x800CDA88U + idx * 10U;

    n64_wr16(ctx, base + 0U, (u16)a0);
    n64_wr16(ctx, base + 2U, (u16)a1);
    n64_wr16(ctx, base + 4U, (u16)a2);
    n64_wr16(ctx, base + 6U, (u16)a3);
    n64_wr16(ctx, base + 8U, tag);
    n64_wr8(ctx, 0x800D1F34U, (idx + 1U) & 0x1FU);
    if (mp3WinInited && ((u16)a0 == 0x8000U || (u16)a1 == 0x8000U ||
                         (u16)a2 == 0x8000U || (u16)a3 == 0x8000U)) {
        s32 wi;
        for (wi = 0; wi < MP3_WIN_MAX; wi++) {
            if (mp3Wins[wi].used && mp3Wins[wi].mp4_win >= 0) {
                HuWinComKeySet(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A);
                break;
            }
        }
    }
}

static const N64AbiLayout mp3AbiLayout = {
    N64_GAME_MP3,           /* game */
    N64_UCODE_F3DEX2,       /* ucode */
    0x80098000U,            /* sys_vaddr (main .data + .bss) */
    0x0003EC00U,            /* sys_size  (0x80098000..0x800D6C00) */
    0x800EB700U,            /* shared_vaddr (ovl_82 .data + .bss) */
    0x00001000U,            /* shared_size  (0x800EB700..0x800EC700) */
    0x60U,                  /* om_obj_stride (96 bytes; s32 work[4]) */
    0x4CU,                  /* om_work_off */
    0x5CU,                  /* om_data_off */
    0x800A1770U,            /* om_obj_list_ptr */
    0x800D530CU,            /* om_exit_req (D_800D530C_main) */
    0x800A1906U,            /* om_pause_flag */
    0x800D03F8U,            /* hmf_data_ptr */
    0x01U,                  /* hmf_cam_off (u8) */
    0x18U,                  /* hmf_attr_off */
    0x1CU,                  /* hmf_pos_off */
    0x28U,                  /* hmf_rot_off */
    0x34U,                  /* hmf_scale_off */
    0x40U,                  /* hmf_mottime_off */
    0x44U,                  /* hmf_motspeed_off */
    0x64U,                  /* hmf_ptr_off */
    0x800D1108U,            /* gw_player_addr (stride 0x38) */
    0x38U,                  /* gw_player_stride */
    0x00U,                  /* gw_group_off */
    0x01U,                  /* gw_diff_off */
    0x02U,                  /* gw_pad_off */
    0x03U,                  /* gw_chr_off */
    0x04U,                  /* gw_stat_off */
    1U,                     /* gw_stat_size (u8) */
    0x0AU,                  /* gw_coin_off (board coins; +0x06 is minigame coin_mg) */
    0x08U,                  /* gw_bonus_off */
    0x800CD058U,            /* gw_system_addr */
    0x800CDA7CU,            /* pad_btn (D_800CDA7C_main) */
    0x800D5558U,            /* pad_btn_down (D_800D5558_main) */
    0x800CBB66U,            /* pad_btn_up */
    0x800D1244U,            /* pad_btn_old */
    0x800D056AU,            /* pad_btn_repeat */
    0x800D1382U,            /* pad_btn_dstk */
    0x800CBB6EU,            /* pad_stk_x (D_800CBB6E_main) */
    0x800D20A1U,            /* pad_stk_y (D_800D20A1_main) */
    0x800D1FA2U,            /* pad_connected */
    0x800D6ABCU,            /* cam_center */
    0x800D138CU,            /* cam_rot */
    0x800CE1C8U,            /* cam_zoom */
    0x800D54F8U,            /* cam_center_m */
    0x800D6AE0U,            /* cam_rot_m */
    0x800CD288U,            /* cam_zoom_m */
    0x800A0550U,            /* cam_tbl_ptr_addr (gCamTblPtr) */
    0x230U,                 /* cam_stride */
    0x10U,                  /* cam_eye_off */
    0x1CU,                  /* cam_tgt_off */
    0x28U,                  /* cam_up_off */
    0x50U,                  /* cam_fov_off */
    0xF0U,                  /* cam_mtx_off */
    0x800D1FF4U,            /* gfx_pos_addr (gMainGfxPos) */
    0x800D1FF0U,            /* gfx_active_addr */
    0x800CD1DCU,            /* espr_slots_ptr (D_800CD1DC_main) */
    0x800EC598U,            /* player_objs_addr (D_800EC598_minigame) */
    0U,                     /* player_cnt_addr (games increment 0x800EC280 themselves after PlayerCreate!) */
    0U,                     /* player_flags_addr */
    0U,                     /* player_pause_addr (0x800EC1B8 is hazard/item count!) */
    0x0002,                 /* char_dir_min (MP3 MainFS 0x0002xxxx..0x0009xxxx) */
    0x0009                  /* char_dir_max (8 characters: Mario..Waluigi/Daisy) */
};

const N64AbiLayout *Mp3AbiLayoutGet(void)
{
    return &mp3AbiLayout;
}

void Mp3AbiInit(N64AbiState *st)
{
    static const u32 mp3CharTable[8][6] = {
        { 0x00020000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F800000U, 0x00010000U },
        { 0x00030000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F800000U, 0x00020000U },
        { 0x00070000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F800000U, 0x00030000U },
        { 0x00040000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F666666U, 0x00040000U },
        { 0x00050000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F4CCCCDU, 0x00050000U },
        { 0x00060000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F333333U, 0x00060000U },
        { 0x00080000U, 0x000000A2U, 0x000000A0U, 0x000000A1U, 0x3F800000U, 0x00070000U },
        { 0x00090000U, 0x00000003U, 0x00000000U, 0x00000001U, 0x3F800000U, 0x00000000U }
    };
    static const u32 mp3Ovl82Phys[24] = {
        0x3F800000U, 0x41A00000U, 0x40800000U, 0x3D75C28FU,
        0x00000000U, 0x00010000U, 0xFF000000U, 0x41700000U,
        0x3F000000U, 0x3FBC28F6U, 0x3E19999AU, 0x40E00000U,
        0x41F00000U, 0x42700000U, 0x41A00000U, 0x40555555U,
        0x41900000U, 0x41580000U, 0x41100000U, 0x40900000U,
        0x00000000U, 0x3FD9999AU, 0x3F000000U, 0x3E16872BU
    };
    static const u32 mp3Ovl82CharMot[8] = {
        0x000200A3U, 0x000300A3U, 0x000700A3U, 0x000400A3U,
        0x000500A3U, 0x000600A3U, 0x000800A3U, 0x0009001AU
    };
    N64CpuCtx *cpu;
    u32 i;
    u32 j;

    if (st == NULL || st->cpu == NULL) {
        return;
    }
    memset(mp3PlPhys, 0, sizeof(mp3PlPhys));
    memset(mp3Wins, 0, sizeof(mp3Wins));
    for (i = 0U; i < MP3_WIN_MAX; i++) {
        mp3Wins[i].mp4_win = -1;
    }
    mp3WinInited = 0U;
    cpu = st->cpu;
    /* MP3 main-segment character table (0x800A178C..0x800A184B) */
    for (i = 0U; i < 8U; i++) {
        for (j = 0U; j < 6U; j++) {
            n64_wr32(cpu, 0x800A178CU + (i * 24U) + (j * 4U), mp3CharTable[i][j]);
        }
    }
    /* MP3 ovl_82 default player physics constants (0x800EB720..0x800EB77F) */
    for (i = 0U; i < 24U; i++) {
        n64_wr32(cpu, 0x800EB720U + (i * 4U), mp3Ovl82Phys[i]);
    }
    /* MP3 ovl_82 shared motion IDs (0x800EB800..0x800EB8FF) */
    for (i = 0U; i < 8U; i++) {
        n64_wr32(cpu, 0x800EB800U + (i * 4U), mp3Ovl82CharMot[i]);
    }
    for (i = 0U; i < 56U; i++) {
        n64_wr32(cpu, 0x800EB820U + (i * 4U), 0x000000A4U + (i % 7U));
    }
    /* MP3 Item minigame slot items (0x800A11D0[6]) & weighted RNG table (0x800A11DC[5]) */
    n64_wr16(cpu, 0x800A11D0U, 0U);  /* Mushroom */
    n64_wr16(cpu, 0x800A11D2U, 1U);  /* Skeleton Key */
    n64_wr16(cpu, 0x800A11D4U, 2U);  /* Plunder Chest */
    n64_wr16(cpu, 0x800A11D6U, 3U);  /* Dueling Glove */
    n64_wr16(cpu, 0x800A11D8U, 5U);  /* Golden Mushroom */
    n64_wr16(cpu, 0x800A11DAU, 6U);  /* Magic Lamp */
    n64_wr16(cpu, 0x800A11DCU, 25U);
    n64_wr16(cpu, 0x800A11DEU, 25U);
    n64_wr16(cpu, 0x800A11E0U, 20U);
    n64_wr16(cpu, 0x800A11E2U, 20U);
    n64_wr16(cpu, 0x800A11E4U, 10U);
    /* MP3 ovl_82 HUD / timer defaults (0x800EB91C..0x800EB937) */
    n64_wr32(cpu, 0x800EB91CU, 0x00000090U);
    n64_wr32(cpu, 0x800EB920U, 0x000000D0U);
    n64_wr32(cpu, 0x800EB924U, 0x00000001U);
    n64_wr32(cpu, 0x800EB928U, 0x0000FFFFU);
    n64_wr32(cpu, 0x800EB92CU, 0xFFFFFFFFU);
    n64_wr32(cpu, 0x800EB930U, 0xFFFF004BU);
    /* MP3 HmfFrameScale = 1.0f (0.0f softlocks intro timers e.g. m324) */
    n64_wr32(cpu, 0x800D2120U, 0x3F800000U);
}

static void mp3_player_work_set(N64CpuCtx *ctx, u32 field_off)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            n64_wr32(ctx, data_ptr + field_off, ctx->r[5]);
        }
    }
}

static void mp3_player_bounds_set_08(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | 0x0008U));
            n64_wr32(ctx, data_ptr + 0x14U, ctx->r[5]);
            n64_wr32(ctx, data_ptr + 0xA0U, ctx->r[6]);
            n64_wr32(ctx, data_ptr + 0xA4U, ctx->r[7]);
            n64_wr32(ctx, data_ptr + 0xA8U, N64AbiArgStack32(ctx, 4));
            n64_wr32(ctx, data_ptr + 0xACU, N64AbiArgStack32(ctx, 5));
        }
    }
}

static void mp3_player_bounds_set_10(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | 0x0010U));
            n64_wr32(ctx, data_ptr + 0x14U, ctx->r[5]);
            n64_wr32(ctx, data_ptr + 0x98U, ctx->r[6]);
            n64_wr32(ctx, data_ptr + 0xA0U, ctx->r[7]);
            n64_wr32(ctx, data_ptr + 0xA4U, N64AbiArgStack32(ctx, 4));
            n64_wr32(ctx, data_ptr + 0xA8U, N64AbiArgStack32(ctx, 5));
            n64_wr32(ctx, data_ptr + 0xACU, N64AbiArgStack32(ctx, 6));
        }
    }
}

static void mp3_player_flag_or_400(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | 0x0400U));
        }
    }
}

static void mp3_player_flag_or_200(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | 0x0200U));
        }
    }
}

static void mp3_player_bounds_set_20(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];

    if (obj_vaddr != 0U) {
        u32 data_ptr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (data_ptr != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, data_ptr + 0x06U);
            n64_wr16(ctx, data_ptr + 0x06U, (u16)(fl | 0x0020U));
            n64_wr32(ctx, data_ptr + 0x14U, ctx->r[5]);
            n64_wr32(ctx, data_ptr + 0x9CU, ctx->r[6]);
        }
    }
}

static void mp3_player_cb_set(N64CpuCtx *ctx)
{
    u32 work_vaddr = ctx->r[4];
    s32 idx = (s32)ctx->r[5];
    u32 fn_vaddr = ctx->r[6];

    if (work_vaddr != 0U && idx >= 0 && idx < 0x15) {
        n64_wr32(ctx, work_vaddr + 0x104U + (u32)(idx * 4), fn_vaddr);
    }
}

/* ovl_82 0x800E2250: Mp3PlayerStickFilter(obj, s8 sx, s8 sy) -> (sx << 16) | (u16)sy */
static void mp3_player_stick_filter(N64CpuCtx *ctx)
{
    s32 sx = (s32)(s8)(ctx->r[5] & 0xFFU);
    s32 sy = (s32)(s8)(ctx->r[6] & 0xFFU);

    if (sx > -8 && sx < 8) {
        sx = 0;
    }
    if (sy > -8 && sy < 8) {
        sy = 0;
    }
    ctx->r[2] = (((u32)(u16)(s16)sx) << 16) | ((u32)(u16)(s16)sy);
}

/* ovl_82 0x800DD530: Mp3PlayerWallCol(obj, pos_rad_ptr, flag)
 * Resolves 2D circle-vs-wall-mesh pushout against loaded course wall HSFs (e.g. m370 0x00670003..05),
 * writing pushout (dx, dz) to 0x800EBE2C / 0x800EC5D8 and updating pos_rad[0], pos_rad[2]. */
static void mp3_wall_col_tri(const Vec *v0, const Vec *v1, const Vec *v2,
    f32 px, f32 py, f32 pz, f32 rad, f32 *io_dx, f32 *io_dz, s32 *io_hit)
{
    f32 miny = v0->y;
    f32 maxy = v0->y;
    f32 e1x, e1y, e1z, e2x, e2y, e2z;
    f32 nx, ny, nz, nlen;
    const Vec *pts[3];
    s32 ei;

    if (v1->y < miny) { miny = v1->y; }
    if (v2->y < miny) { miny = v2->y; }
    if (v1->y > maxy) { maxy = v1->y; }
    if (v2->y > maxy) { maxy = v2->y; }
    if (maxy < py - 120.0f || miny > py + 180.0f) {
        return;
    }
    e1x = v1->x - v0->x; e1y = v1->y - v0->y; e1z = v1->z - v0->z;
    e2x = v2->x - v0->x; e2y = v2->y - v0->y; e2z = v2->z - v0->z;
    nx = e1y * e2z - e1z * e2y;
    ny = e1z * e2x - e1x * e2z;
    nz = e1x * e2y - e1y * e2x;
    nlen = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));
    if (nlen < 1e-4f) {
        return;
    }
    if (ny / nlen > 0.65f || ny / nlen < -0.65f) {
        return;
    }
    pts[0] = v0;
    pts[1] = v1;
    pts[2] = v2;
    for (ei = 0; ei < 3; ei++) {
        const Vec *a = pts[ei];
        const Vec *b = pts[(ei + 1) % 3];
        f32 sx = b->x - a->x;
        f32 sz = b->z - a->z;
        f32 slen2 = sx * sx + sz * sz;
        f32 t, cx, cz, dx, dz, d2, d, pen;

        if (slen2 < 1.0f) {
            continue;
        }
        t = ((px - a->x) * sx + (pz - a->z) * sz) / slen2;
        if (t < 0.0f) { t = 0.0f; }
        else if (t > 1.0f) { t = 1.0f; }
        cx = a->x + sx * t;
        cz = a->z + sz * t;
        dx = px - cx;
        dz = pz - cz;
        d2 = dx * dx + dz * dz;
        if (d2 > 1e-4f && d2 < rad * rad) {
            d = (f32)sqrt((double)d2);
            pen = rad - d;
            *io_dx += (dx / d) * pen;
            *io_dz += (dz / d) * pen;
            *io_hit = 1;
        }
    }
}

static void mp3_player_wall_col(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 pos_ptr = ctx->r[5];
    f32 px, py, pz, rad;
    f32 push_x = 0.0f;
    f32 push_z = 0.0f;
    s32 hit = 0;
    s32 hi;

    n64_wr8(ctx, 0x800EBDC4U, 0xFFU);
    n64_wr16(ctx, 0x800EB736U, 0U);
    if (st == NULL || pos_ptr == 0U || st->ovl_id != 70) {
        ctx->r[2] = 0U;
        return;
    }
    px = mp3_rd_f32(ctx, pos_ptr + 0x00U);
    py = mp3_rd_f32(ctx, pos_ptr + 0x04U);
    pz = mp3_rd_f32(ctx, pos_ptr + 0x08U);
    rad = mp3_rd_f32(ctx, pos_ptr + 0x0CU);
    if (rad < 10.0f) { rad = 45.0f; }
    if (rad > 160.0f) { rad = 160.0f; }

    for (hi = 0; hi < N64_ABI_HMF_MAX; hi++) {
        s32 nnum;
        s16 mp4_mdl;
        HSFDATA *hsf;
        s32 oi;

        if (!st->hmfs[hi].used) {
            continue;
        }
        nnum = st->hmfs[hi].n64_num;
        if (nnum < 0x00670003 || nnum > 0x00670005) {
            continue;
        }
        mp4_mdl = st->hmfs[hi].mp4_mdl;
        if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
            continue;
        }
        hsf = Hu3DData[mp4_mdl].hsf;
        if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
            continue;
        }
        for (oi = 0; oi < hsf->objectNum; oi++) {
            HSFOBJECT *obj = &hsf->object[oi];
            HSFFACE *faces;
            Vec *verts;
            s32 vcnt, fcnt, fi;

            if (obj->type != HSF_OBJ_MESH || obj->mesh.face == NULL || obj->mesh.vertex == NULL ||
                obj->mesh.face->data == NULL || obj->mesh.vertex->data == NULL) {
                continue;
            }
            faces = (HSFFACE *)obj->mesh.face->data;
            verts = (Vec *)obj->mesh.vertex->data;
            vcnt = obj->mesh.vertex->count;
            fcnt = obj->mesh.face->count;
            for (fi = 0; fi < fcnt; fi++) {
                s32 ftype = faces[fi].type & HSF_FACE_MASK;
                if (ftype == HSF_FACE_TRI) {
                    s32 i0 = faces[fi].indices[0][0];
                    s32 i1 = faces[fi].indices[1][0];
                    s32 i2 = faces[fi].indices[2][0];
                    if (i0 >= 0 && i0 < vcnt && i1 >= 0 && i1 < vcnt && i2 >= 0 && i2 < vcnt) {
                        mp3_wall_col_tri(&verts[i0], &verts[i1], &verts[i2],
                            px, py, pz, rad, &push_x, &push_z, &hit);
                    }
                } else if (ftype == HSF_FACE_QUAD) {
                    s32 i0 = faces[fi].indices[0][0];
                    s32 i1 = faces[fi].indices[1][0];
                    s32 i2 = faces[fi].indices[2][0];
                    s32 i3 = faces[fi].indices[3][0];
                    if (i0 >= 0 && i0 < vcnt && i1 >= 0 && i1 < vcnt &&
                        i2 >= 0 && i2 < vcnt && i3 >= 0 && i3 < vcnt) {
                        mp3_wall_col_tri(&verts[i0], &verts[i1], &verts[i2],
                            px, py, pz, rad, &push_x, &push_z, &hit);
                        mp3_wall_col_tri(&verts[i0], &verts[i2], &verts[i3],
                            px, py, pz, rad, &push_x, &push_z, &hit);
                    }
                }
            }
        }
    }

    if (hit) {
        f32 plen = (f32)sqrt((double)(push_x * push_x + push_z * push_z));
        f32 maxp = rad * 1.25f;
        if (plen > maxp && plen > 1e-4f) {
            push_x = (push_x / plen) * maxp;
            push_z = (push_z / plen) * maxp;
        }
        mp3_wr_f32(ctx, pos_ptr + 0x00U, px + push_x);
        mp3_wr_f32(ctx, pos_ptr + 0x08U, pz + push_z);
        mp3_wr_f32(ctx, 0x800EBE2CU, push_x);
        mp3_wr_f32(ctx, 0x800EC5D8U, push_z);
        n64_wr8(ctx, 0x800EBDC4U, 1U);
        n64_wr16(ctx, 0x800EB736U, 1U);
        ctx->r[2] = 1U;
    } else {
        mp3_wr_f32(ctx, 0x800EBE2CU, 0.0f);
        mp3_wr_f32(ctx, 0x800EC5D8U, 0.0f);
        ctx->r[2] = 0U;
    }
}

/* ovl_82 0x800E4A90: Mp3PlayerStatusGet(obj) -> status bits (bit 1 = grounded/ready) */
static void mp3_player_status_get(N64CpuCtx *ctx)
{
    u32 obj_vaddr = ctx->r[4];
    u32 st = 0U;

    if (obj_vaddr != 0U) {
        u32 work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
        if (work_vaddr != 0U) {
            u16 st50 = (u16)n64_rd16u(ctx, work_vaddr + 0x50U);
            u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
            st = (u32)st50;
            if (cur_m == 0x27U) {
                st |= 0x00200000U;
            }
            if (cur_m == 0x1EU || cur_m == 0x1FU || (st50 & 0x10U) != 0U) {
                st |= 0x8000U;
            }
        }
    }
    ctx->r[2] = (st != 0U) ? st : 2U;
}

static s32 mp3_player_apply_hit(N64CpuCtx *ctx, s32 attacker, f32 ax, f32 ay, f32 az,
    f32 yaw, f32 radius, f32 knock_spd, f32 knock_vy, s16 stun_frames, s32 radial, s32 hit_state)
{
    s32 j;
    s32 hit_cnt = 0;
    f32 fx = N64Sind(yaw);
    f32 fz = N64Cosd(yaw);

    for (j = 0; j < 4; j++) {
        u32 tobj;
        u32 twork;
        u16 tstat;
        f32 tx, ty, tz, dx, dz, dist, dir_x, dir_z;
        u32 saved_r4, saved_r5;
        s32 eff_state = hit_state;

        if (j == attacker) {
            continue;
        }
        tobj = n64_rd32(ctx, 0x800EC598U + (u32)(j * 4));
        if (tobj == 0U) {
            continue;
        }
        twork = n64_rd32(ctx, tobj + 0x5CU);
        if (twork == 0U) {
            continue;
        }
        tstat = (u16)n64_rd16u(ctx, twork + 0x50U);
        if ((tstat & 0x0400U) != 0U) {
            continue;
        }
        tx = mp3_rd_f32(ctx, tobj + 0x18U);
        ty = mp3_rd_f32(ctx, tobj + 0x1CU);
        tz = mp3_rd_f32(ctx, tobj + 0x20U);
        dx = tx - ax;
        dz = tz - az;
        if (ty - ay > 90.0f || ay - ty > 90.0f) {
            continue;
        }
        dist = (f32)sqrt((double)(dx * dx + dz * dz));
        if (dist > radius) {
            continue;
        }
        if (!radial && dist > 1.0f) {
            f32 dot = (dx * fx + dz * fz) / dist;
            if (dot < 0.05f) {
                continue;
            }
        }
        if (dist > 1.0f) {
            dir_x = dx / dist;
            dir_z = dz / dist;
        } else {
            dir_x = fx;
            dir_z = fz;
        }
        mp3PlPhys[j].kvx = dir_x * knock_spd;
        mp3PlPhys[j].kvz = dir_z * knock_spd;
        if (knock_vy > 0.0f) {
            mp3PlPhys[j].vy = knock_vy;
        }
        mp3PlPhys[j].action = 5;
        mp3PlPhys[j].action_timer = stun_frames;
        mp3PlPhys[j].hit_done = 0;
        mp3PlPhys[j].hitstop = 3U;
        if (!radial) {
            f32 tyaw = mp3_rd_f32(ctx, tobj + 0x28U);
            f32 tdot = N64Sind(tyaw) * dir_x + N64Cosd(tyaw) * dir_z;
            eff_state = (tdot > 0.0f) ? 0x1F : 0x1E;
        }
        saved_r4 = ctx->r[4];
        saved_r5 = ctx->r[5];
        ctx->r[4] = tobj;
        ctx->r[5] = (u32)eff_state;
        N64Abi_PlayerMotionSet(ctx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
        {
            s16 vchr = GWPlayerCfg[j].character;
            HuVecF hitPos;
            HuVecF hitRot;
            hitPos.x = (ax + tx) * 0.5f;
            hitPos.y = (ay + ty) * 0.5f + 50.0f;
            hitPos.z = (az + tz) * 0.5f;
            hitRot.x = 0.0f;
            hitRot.y = yaw;
            hitRot.z = 0.0f;
            CharEffectHitCreate(HU3D_CAM0, &hitPos, &hitRot);
            CharFXPlay(vchr, 0x119);
            CharFXPlay(vchr, (radial || knock_spd >= 26.0f) ? 0x123 : 0x122);
            if (!GWPlayerCfg[j].iscom) {
                omVibrate(j, (radial || knock_spd >= 26.0f) ? 16 : 14, 4, 2);
            }
        }
        hit_cnt++;
    }
    if (hit_cnt > 0) {
        mp3PlPhys[attacker].hitstop = 2U;
        if (!GWPlayerCfg[attacker].iscom) {
            omVibrate(attacker, 6, 4, 2);
        }
    }
    return hit_cnt;
}

static void mp3_player_tick(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 obj_vaddr = ctx->r[4];
    u32 work_vaddr;
    u32 cb0;
    u32 cb1;
    u32 cb20;
    u16 status;
    s8 pad;
    s32 p_idx;
    Mp3PlayerPhys *phys;
    u8 flow_state;
    f32 px, py, pz, vy;
    f32 floor_y;
    f32 max_spd;
    s32 on_plat;
    s32 has_plat;
    s32 on_ground;
    s32 has_circ;
    f32 circ_ox, circ_oz, circ_lim;
    u32 scnt;
    u32 si;

    if (obj_vaddr == 0U) {
        return;
    }
    work_vaddr = n64_rd32(ctx, obj_vaddr + 0x5CU);
    if (work_vaddr == 0U) {
        return;
    }

    p_idx = (s32)n64_rd8s(ctx, work_vaddr + 0x59U);
    if (p_idx < 0 || p_idx >= 4) {
        p_idx = 0;
    }
    phys = &mp3PlPhys[p_idx];
    if (phys->hitstop > 0U) {
        phys->hitstop--;
        return;
    }

    /* Pre-tick hook (COM AI input injection, custom state setup) */
    cb0 = n64_rd32(ctx, work_vaddr + 0x104U);
    if (cb0 != 0U) {
        n64_invoke(ctx, cb0, obj_vaddr, 0U, 0U, 0U);
    }

    status = (u16)n64_rd16u(ctx, work_vaddr + 0x50U);
    cb20 = n64_rd32(ctx, work_vaddr + 0x154U);
    pad = (s8)n64_rd8s(ctx, work_vaddr + 0x57U);

    if ((status & 0x0400U) != 0U && cb20 != 0U) {
        u32 sp_save = ctx->r[29];
        u32 tmp_vaddr = (sp_save - 16U) & ~7U;
        u32 ox = n64_rd32(ctx, obj_vaddr + 0x18U);
        u32 oy = n64_rd32(ctx, obj_vaddr + 0x1CU);
        u32 oz = n64_rd32(ctx, obj_vaddr + 0x20U);
        u32 nx, ny, nz;

        phys->vy = 0.0f;
        phys->kvx = 0.0f;
        phys->kvz = 0.0f;
        phys->action = 0;
        phys->action_timer = 0;

        ctx->r[29] = tmp_vaddr;
        n64_wr32(ctx, tmp_vaddr + 0U, ox);
        n64_wr32(ctx, tmp_vaddr + 4U, oy);
        n64_wr32(ctx, tmp_vaddr + 8U, oz);
        n64_invoke(ctx, cb20, obj_vaddr, tmp_vaddr + 0U, tmp_vaddr + 4U, tmp_vaddr + 8U);
        nx = n64_rd32(ctx, tmp_vaddr + 0U);
        ny = n64_rd32(ctx, tmp_vaddr + 4U);
        nz = n64_rd32(ctx, tmp_vaddr + 8U);
        if (nx != ox) {
            n64_wr32(ctx, obj_vaddr + 0x18U, nx);
        }
        if (ny != oy) {
            n64_wr32(ctx, obj_vaddr + 0x1CU, ny);
        }
        if (nz != oz) {
            n64_wr32(ctx, obj_vaddr + 0x20U, nz);
        }
        /* Apply ovl_82 horizontal velocity (work+0x3C yaw, work+0x40 speed) when
         * cb20 updates Y/yaw/speed instead of writing *px/*pz directly (e.g. m321 burn flight). */
        if (nx == ox && nz == oz) {
            f32 move_yaw = mp3_rd_f32(ctx, work_vaddr + 0x3CU);
            f32 move_spd = mp3_rd_f32(ctx, work_vaddr + 0x40U);
            if (move_spd > 0.001f || move_spd < -0.001f) {
                f32 cur_x = mp3_rd_f32(ctx, obj_vaddr + 0x18U);
                f32 cur_z = mp3_rd_f32(ctx, obj_vaddr + 0x20U);
                cur_x += N64Sind(move_yaw) * move_spd;
                cur_z += N64Cosd(move_yaw) * move_spd;
                mp3_wr_f32(ctx, obj_vaddr + 0x18U, cur_x);
                mp3_wr_f32(ctx, obj_vaddr + 0x20U, cur_z);
                mp3_wr_f32(ctx, obj_vaddr + 0x28U, move_yaw);
            }
        }
        ctx->r[29] = sp_save;
    } else {
        flow_state = 2U;
        if (st != NULL && st->flow.active && st->flow.flow_vaddr != 0U) {
            flow_state = (u8)n64_rd8u(ctx, st->flow.flow_vaddr);
        }
        px = mp3_rd_f32(ctx, obj_vaddr + 0x18U);
        py = mp3_rd_f32(ctx, obj_vaddr + 0x1CU);
        pz = mp3_rd_f32(ctx, obj_vaddr + 0x20U);
        vy = phys->vy;

        /* Determine supporting platform / floor from registered stage objects */
        floor_y = 0.0f;
        max_spd = mp3_rd_f32(ctx, 0x800EB760U);
        if (max_spd < 6.0f || max_spd > 35.0f) {
            max_spd = 18.0f;
        }
        on_plat = 0;
        has_plat = 0;
        has_circ = 0;
        circ_ox = 0.0f;
        circ_oz = 0.0f;
        circ_lim = 0.0f;
        scnt = n64_rd16u(ctx, 0x800EBE28U);
        if (scnt > 16U) {
            scnt = 16U;
        }
        for (si = 0U; si < scnt; si++) {
            u32 sobj = n64_rd32(ctx, 0x800EC1C0U + si * 4U);
            u32 sdata;
            u16 sflag;
            f32 ox, oy, oz, minx, minz, maxx, maxz, topy;

            if (sobj == 0U) {
                continue;
            }
            sdata = n64_rd32(ctx, sobj + 0x5CU);
            if (sdata == 0U) {
                continue;
            }
            sflag = (u16)n64_rd16u(ctx, sdata + 0x06U);
            ox = mp3_rd_f32(ctx, sobj + 0x18U);
            oy = mp3_rd_f32(ctx, sobj + 0x1CU);
            oz = mp3_rd_f32(ctx, sobj + 0x20U);
            minx = ox + mp3_rd_f32(ctx, sdata + 0xA0U);
            minz = oz + mp3_rd_f32(ctx, sdata + 0xA4U);
            maxx = ox + mp3_rd_f32(ctx, sdata + 0xA8U);
            maxz = oz + mp3_rd_f32(ctx, sdata + 0xACU);
            topy = oy + mp3_rd_f32(ctx, sdata + 0x14U);

            if ((sflag & 0x0010U) != 0U) {
                has_plat = 1;
                if (px >= minx && px <= maxx && pz >= minz && pz <= maxz && py >= (topy - 60.0f)) {
                    f32 sspd = mp3_rd_f32(ctx, sdata + 0x10U);
                    floor_y = topy;
                    on_plat = 1;
                    if (sspd >= 6.0f && sspd <= 35.0f) {
                        max_spd = sspd;
                    }
                }
            } else if ((sflag & 0x0020U) != 0U) {
                f32 circ_rad = mp3_rd_f32(ctx, sdata + 0x9CU);
                f32 pl_rad = mp3_rd_f32(ctx, work_vaddr + 0x48U);
                f32 sspd = mp3_rd_f32(ctx, sdata + 0x10U);
                if (circ_rad > pl_rad + 1.0f) {
                    has_circ = 1;
                    circ_ox = ox;
                    circ_oz = oz;
                    circ_lim = circ_rad - pl_rad;
                }
                floor_y = topy;
                on_plat = 1;
                has_plat = 1;
                if (sspd >= 6.0f && sspd <= 35.0f) {
                    max_spd = sspd;
                }
            } else if ((sflag & 0x0002U) != 0U) {
                /* Dynamic moving platform (e.g. m362 Dorrie Dip back registered via 0x800E1370(obj, 2, 133.0f)) */
                f32 sspd = mp3_rd_f32(ctx, sdata + 0x10U);
                if (!on_plat || topy > floor_y) {
                    floor_y = topy;
                }
                on_plat = 1;
                has_plat = 1;
                if (sspd >= 6.0f && sspd <= 35.0f) {
                    max_spd = sspd;
                }
            } else if ((sflag & 0x0008U) != 0U && !on_plat) {
                if (px >= minx && px <= maxx && pz >= minz && pz <= maxz) {
                    f32 sspd = mp3_rd_f32(ctx, sdata + 0x10U);
                    floor_y = topy;
                    if (sspd >= 6.0f && sspd <= 35.0f) {
                        max_spd = sspd;
                    }
                }
            }
        }

        on_ground = (py <= floor_y + 2.0f && vy <= 0.1f);

        if (flow_state < 2U) {
            /* Keep idle animation running during intro/countdown so characters never T-pose */
            u32 saved_r4 = ctx->r[4];
            u32 saved_r5 = ctx->r[5];
            ctx->r[4] = obj_vaddr;
            ctx->r[5] = 0U;
            N64Abi_PlayerMotionSet(ctx);
            ctx->r[4] = saved_r4;
            ctx->r[5] = saved_r5;
        } else if (flow_state == 2U && pad >= 0 && pad < 4 && (status & 0x0001U) == 0U) {
            s8 sx = (s8)n64_rd8s(ctx, 0x800CBB6EU + (u32)pad);
            s8 sy = (s8)n64_rd8s(ctx, 0x800D20A1U + (u32)pad);
            u16 btn_down = (u16)n64_rd16u(ctx, 0x800D5558U + (u32)pad * 2U);
            f32 mag = (f32)sqrt((double)((f32)sx * (f32)sx + (f32)sy * (f32)sy));
            u32 saved_r4 = ctx->r[4];
            u32 saved_r5 = ctx->r[5];

            if (phys->action == 5) {
                /* Stunned / recoiling from hit */
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0) {
                    phys->action = 0;
                }
            } else if (phys->action == 3) {
                /* Ground-pound dive (MP3 ovl_82 state 8 / mot 0x06) */
                vy = -32.0f;
                n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status | 0x0080U));
                if (py <= floor_y + 2.0f) {
                    phys->action = 4;
                    phys->action_timer = 8;
                    ctx->r[4] = obj_vaddr;
                    ctx->r[5] = 0x12U;
                    N64Abi_PlayerMotionSet(ctx);
                    mp3_player_apply_hit(ctx, p_idx, px, py, pz,
                        mp3_rd_f32(ctx, obj_vaddr + 0x28U),
                        125.0f, 30.0f, 16.0f, 28, 1, 0x1F);
                }
            } else if (phys->action == 4) {
                /* Ground-pound landing recovery (hold 0x0080 briefly for stage callbacks) */
                if (phys->action_timer > 4) {
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status | 0x0080U));
                } else {
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                }
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0) {
                    phys->action = 0;
                    n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status & ~0x0080U));
                }
            } else if (phys->action == 1 || phys->action == 2) {
                /* Ground punch (1) or air kick (2) */
                f32 yaw = mp3_rd_f32(ctx, obj_vaddr + 0x28U);
                f32 lunge = (phys->action == 2) ? 5.0f : 3.5f;
                if (phys->action_timer > 7) {
                    px += N64Sind(yaw) * lunge;
                    pz += N64Cosd(yaw) * lunge;
                }
                if (!phys->hit_done && phys->action_timer <= 11 && phys->action_timer >= 4) {
                    s32 hits = mp3_player_apply_hit(ctx, p_idx, px, py, pz, yaw,
                        (phys->action == 2) ? 110.0f : 105.0f,
                        (phys->action == 2) ? 28.0f : 24.0f,
                        (phys->action == 2) ? 15.0f : 12.0f,
                        (phys->action == 2) ? 24 : 22, 0, 0x1E);
                    if (hits > 0) {
                        phys->hit_done = 1;
                    }
                }
                if (phys->action_timer > 0) {
                    phys->action_timer--;
                }
                if (phys->action_timer <= 0 || (phys->action == 2 && on_ground)) {
                    phys->action = 0;
                }
            } else {
                /* Normal free movement */
                if (mag >= 10.0f) {
                    f32 clamped = (mag > 60.0f) ? 60.0f : mag;
                    f32 spd = (clamped / 60.0f) * max_spd;
                    f32 vx = ((f32)sx / mag) * spd;
                    f32 vz = -((f32)sy / mag) * spd;
                    f32 yaw = N64Atan2d(vx, vz);

                    px += vx;
                    pz += vz;
                    mp3_wr_f32(ctx, obj_vaddr + 0x28U, yaw);
                    mp3_wr_f32(ctx, work_vaddr + 0x3CU, yaw);
                    if (on_ground) {
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = (clamped > 35.0f) ? 2U : 1U;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                } else if (on_ground) {
                    u16 cur_m = (u16)(n64_rd16u(ctx, work_vaddr + 0xDAU) & 0x3FFFU);
                    if (cur_m == 1U || cur_m == 2U || cur_m == 5U || cur_m == 6U ||
                        cur_m == 8U || cur_m == 0x11U || cur_m == 0x12U || cur_m == 0x20U ||
                        cur_m == 0x1EU || cur_m == 0x1FU || cur_m == 0x21U) {
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = 0U;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                }

                /* A button: Jump on ground, or Ground Pound while airborne (matches GC MP4-7;
                 * Z trigger in mid-air also kept as fallback for N64 COM AI).
                 * B button: Ground Punch (ovl_82 state 0x05 / mot 0x03 when registered, else 0x11) or Air Kick (state 0x20 / mot 0x22). */
                {
                    u8 lib_mode = (u8)n64_rd8u(ctx, 0x800EB739U);
                    if (lib_mode == 0U && (btn_down & N64_A_BUTTON) != 0U && on_ground) {
                        f32 jspd = mp3_rd_f32(ctx, 0x800EB758U);
                        if (jspd < 1.0f || jspd > 60.0f) {
                            jspd = 20.0f;
                        }
                        vy = jspd;
                        on_ground = 0;
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = 6U;
                        N64Abi_PlayerMotionSet(ctx);
                    } else if (lib_mode == 0U && (btn_down & (N64_A_BUTTON | N64_Z_TRIG)) != 0U &&
                               !on_ground && py > (floor_y + 6.0f)) {
                        /* A (or Z) in mid-air: Ground Pound / Hip Drop (ovl_82 state 8 / mot 0x06) */
                        phys->action = 3;
                        phys->action_timer = 30;
                        phys->hit_done = 0;
                        vy = -32.0f;
                        n64_wr16(ctx, work_vaddr + 0x50U, (u16)(status | 0x0080U));
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = 8U;
                        N64Abi_PlayerMotionSet(ctx);
                    } else if (lib_mode == 0U && (btn_down & N64_B_BUTTON) != 0U) {
                        /* B button: Ground Punch (state 0x05 / mot 0x03 when registered) or Air Kick (state 0x20 / mot 0x22) */
                        u32 gmot = 0x11U;
                        u32 mtn_arr = n64_rd32(ctx, obj_vaddr + 0x48U);
                        u16 mtn_cnt = (u16)n64_rd16u(ctx, obj_vaddr + 0x44U);
                        if (mtn_arr != 0U && mtn_cnt > 5U &&
                            n64_rd16u(ctx, mtn_arr + 5U * 2U) != 0xFFFFU) {
                            gmot = 0x05U;
                        }
                        phys->action = on_ground ? 1 : 2;
                        phys->action_timer = 14;
                        phys->hit_done = 0;
                        CharFXPlay(GWPlayerCfg[p_idx].character, 0x118);
                        ctx->r[4] = obj_vaddr;
                        ctx->r[5] = on_ground ? gmot : 0x20U;
                        N64Abi_PlayerMotionSet(ctx);
                    }
                }
            }
            ctx->r[4] = saved_r4;
            ctx->r[5] = saved_r5;
        }

        /* Apply knockback velocity with smooth horizontal decay */
        if (phys->kvx != 0.0f || phys->kvz != 0.0f) {
            px += phys->kvx;
            pz += phys->kvz;
            phys->kvx *= 0.86f;
            phys->kvz *= 0.86f;
            if (phys->kvx > -0.25f && phys->kvx < 0.25f) {
                phys->kvx = 0.0f;
            }
            if (phys->kvz > -0.25f && phys->kvz < 0.25f) {
                phys->kvz = 0.0f;
            }
        }

        /* Soft player-vs-player body separation so rivals jostle cleanly */
        if (flow_state == 2U) {
            s32 j;
            for (j = 0; j < 4; j++) {
                u32 oobj;
                u32 owork;
                f32 ox, oy, oz, dx, dz, dist, push;

                if (j == p_idx) {
                    continue;
                }
                oobj = n64_rd32(ctx, 0x800EC598U + (u32)(j * 4));
                if (oobj == 0U) {
                    continue;
                }
                owork = n64_rd32(ctx, oobj + 0x5CU);
                if (owork == 0U || (n64_rd16u(ctx, owork + 0x50U) & 0x0400U) != 0U) {
                    continue;
                }
                ox = mp3_rd_f32(ctx, oobj + 0x18U);
                oy = mp3_rd_f32(ctx, oobj + 0x1CU);
                oz = mp3_rd_f32(ctx, oobj + 0x20U);
                if (oy - py > 70.0f || py - oy > 70.0f) {
                    continue;
                }
                dx = px - ox;
                dz = pz - oz;
                dist = (f32)sqrt((double)(dx * dx + dz * dz));
                if (dist > 0.5f && dist < 68.0f) {
                    push = (68.0f - dist) * 0.55f;
                    px += (dx / dist) * push;
                    pz += (dz / dist) * push;
                }
            }
        }

        /* Clamp to circular stage boundary (sflag & 0x0020: Ice Rink Risk, etc.) */
        if (has_circ && circ_lim > 1.0f) {
            f32 dx = px - circ_ox;
            f32 dz = pz - circ_oz;
            f32 dist = (f32)sqrt((double)(dx * dx + dz * dz));
            if (dist > circ_lim && dist > 0.001f) {
                px = circ_ox + (dx / dist) * circ_lim;
                pz = circ_oz + (dz / dist) * circ_lim;
            }
        }

        {
            f32 grav = mp3_rd_f32(ctx, 0x800EB774U);
            if (grav < 0.05f || grav > 10.0f) {
                grav = 1.7f;
            }
            vy -= grav;
        }
        py += vy;
        if (py <= floor_y) {
            py = floor_y;
            vy = 0.0f;
        }
        phys->vy = vy;
        mp3_wr_f32(ctx, obj_vaddr + 0x18U, px);
        mp3_wr_f32(ctx, obj_vaddr + 0x1CU, py);
        mp3_wr_f32(ctx, obj_vaddr + 0x20U, pz);
        if ((status & 7U) != 0U) {
            u32 saved_r4 = ctx->r[4];
            ctx->r[4] = obj_vaddr;
            mp3_player_squish_tick(ctx);
            ctx->r[4] = saved_r4;
        }
        /* MP3 ovl_82 work+0x38 is 1000.0f when grounded and a jump-time (< 1000) while airborne */
        if (py <= floor_y + 0.5f && vy == 0.0f) {
            mp3_wr_f32(ctx, work_vaddr + 0x38U, 1000.0f);
        } else {
            mp3_wr_f32(ctx, work_vaddr + 0x38U, -vy * 0.08f);
        }
        n64_wr8(ctx, work_vaddr + 0x53U, (on_plat || !has_plat || py > 20.0f) ? 1U : 0U);

        /* Invoke registered hazard collision callback (work+0xEC) against 0x800EBE70[] */
        if (flow_state == 2U && (status & 0x0400U) == 0U) {
            u32 cb_hit = n64_rd32(ctx, work_vaddr + 0xECU);
            u32 hcnt = n64_rd16u(ctx, 0x800EC1B8U);
            if (cb_hit != 0U && hcnt > 0U) {
                f32 pl_rad = mp3_rd_f32(ctx, work_vaddr + 0x48U);
                u32 hi;
                if (pl_rad <= 0.0f) {
                    pl_rad = 40.0f;
                }
                if (hcnt > 64U) {
                    hcnt = 64U;
                }
                for (hi = 0U; hi < hcnt; hi++) {
                    u32 hobj = n64_rd32(ctx, 0x800EBE70U + hi * 4U);
                    u32 hdata;
                    f32 hx, hy, hz, hrad, hh, dx, dz, rsum;
                    if (hobj == 0U || n64_rd32(ctx, hobj + 0x14U) == 0U) {
                        continue;
                    }
                    hdata = n64_rd32(ctx, hobj + 0x5CU);
                    if (hdata == 0U || n64_rd32(ctx, hdata + 0x54U) == 0U) {
                        continue;
                    }
                    hx = mp3_rd_f32(ctx, hobj + 0x18U);
                    hy = mp3_rd_f32(ctx, hobj + 0x1CU);
                    hz = mp3_rd_f32(ctx, hobj + 0x20U);
                    hrad = mp3_rd_f32(ctx, hdata + 0x48U);
                    hh = mp3_rd_f32(ctx, hdata + 0x34U);
                    if (hrad <= 0.0f) {
                        hrad = 35.0f;
                    }
                    if (hh <= 0.0f) {
                        hh = 60.0f;
                    }
                    dx = px - hx;
                    dz = pz - hz;
                    rsum = pl_rad + hrad;
                    if ((dx * dx + dz * dz) <= (rsum * rsum) &&
                        py <= (hy + hh) && (py + 80.0f) >= hy) {
                        n64_invoke(ctx, cb_hit, obj_vaddr, hobj, 0U, 0U);
                        if ((n64_rd16u(ctx, work_vaddr + 0x50U) & 0x0400U) != 0U) {
                            break;
                        }
                    }
                }
            }
        }

        /* Keep shadow model synced under player */
        {
            u32 mdl_arr = n64_rd32(ctx, obj_vaddr + 0x40U);
            if (mdl_arr != 0U && st != NULL && st->hmf_pool_vaddr != 0U) {
                s16 sh_hmf = (s16)n64_rd16s(ctx, mdl_arr + 2U);
                if (sh_hmf >= 0 && sh_hmf < N64_ABI_HMF_MAX && st->hmfs[sh_hmf].used) {
                    u32 sh_base = st->hmf_pool_vaddr + (u32)sh_hmf * N64_HMF_STRIDE;
                    mp3_wr_f32(ctx, sh_base + st->layout->hmf_pos_off + 0U, px);
                    mp3_wr_f32(ctx, sh_base + st->layout->hmf_pos_off + 4U, floor_y + 1.0f);
                    mp3_wr_f32(ctx, sh_base + st->layout->hmf_pos_off + 8U, pz);
                }
            }
        }
    }

    /* Post-tick hook (hazard collision, COM pad restore) */
    cb1 = n64_rd32(ctx, work_vaddr + 0x108U);
    if (cb1 != 0U) {
        n64_invoke(ctx, cb1, obj_vaddr, 0U, 0U, 0U);
    }
    ctx->r[4] = obj_vaddr;
    N64Abi_PlayerUpdate(ctx);
}

/* 0x80017B6C: Hu3DCharFaceMotGet(s16 chr, s16 col, s16 row)
 * Looks up MP3's 0x800A06FC table [row * 3 + col] and forwards to CharMotNumGet. */
static void mp3_char_face_mot_get(N64CpuCtx *ctx)
{
    static const s16 faceTbl[12][3] = {
        { 163, 164, 164 }, {  -1, 165, 165 }, {  -1, 166, 166 }, {  -1, 167, 167 },
        {  -1, 168, 168 }, {  -1, 169, 169 }, {  -1, 170, 170 }, {   0,   2,   0 },
        {   3,   0,   7 }, {   0,   4,   0 }, {   5,   0,   6 }, {   0,   8,   0 }
    };
    s32 col = (s32)(s16)(ctx->r[5] & 0xFFFFU);
    s32 row = (s32)(s16)(ctx->r[6] & 0xFFFFU);
    s16 mot = -1;

    if (row >= 0 && row < 12 && col >= 0 && col < 3) {
        mot = faceTbl[row][col];
    }
    ctx->r[5] = (u32)(s32)mot;
    N64Abi_CharMotNumGet(ctx);
}

/* 0x80012D0C: CamScreenToPlane(s16 cam, f32 zDist, f32 inXY[2], f32 outXY[2]) */
static void mp3_cam_screen_to_plane(N64CpuCtx *ctx)
{
    s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    N64F32Bits zb;
    u32 in_vaddr = ctx->r[6];
    u32 out_vaddr = ctx->r[7];
    f32 fov = 60.0f;
    f32 half_fov, c, half_h, half_w, sx, sy;

    if (in_vaddr == 0U || out_vaddr == 0U) {
        return;
    }
    zb.u = ctx->r[5];
    if (cam >= 0 && cam < N64_CAM_MAX) {
        u32 cam_tbl = n64_rd32(ctx, 0x800A0550U);
        if (cam_tbl != 0U) {
            f32 cf = mp3_rd_f32(ctx, cam_tbl + (u32)cam * 0x230U + 0x50U);
            if (cf > 1.0f && cf < 179.0f) {
                fov = cf;
            }
        }
    }
    half_fov = fov * 0.5f;
    c = N64Cosd(half_fov);
    if (c == 0.0f) {
        c = 1.0f;
    }
    half_h = (N64Sind(half_fov) / c) * zb.s;
    half_w = half_h * (4.0f / 3.0f);
    sx = mp3_rd_f32(ctx, in_vaddr + 0U) / 320.0f;
    sy = (240.0f - mp3_rd_f32(ctx, in_vaddr + 4U)) / 240.0f;
    mp3_wr_f32(ctx, out_vaddr + 0U, (2.0f * sx - 1.0f) * half_w);
    mp3_wr_f32(ctx, out_vaddr + 4U, (2.0f * sy - 1.0f) * half_h);
}

/* 0x800DFCDC: Mp3PlayerWindAdd(f32 dx [$f12], f32 dz [$f14], f32 scale [$a2]) */
static void mp3_player_wind_add(N64CpuCtx *ctx)
{
    f32 dx = n64_get_f32(ctx, 12);
    f32 dz = n64_get_f32(ctx, 14);
    N64F32Bits us;
    f32 len;

    us.u = ctx->r[6];
    len = (f32)sqrt((double)(dx * dx + dz * dz));
    if (len > 0.0001f) {
        f32 inv = us.s / len;
        mp3_wr_f32(ctx, 0x800EBE2CU, mp3_rd_f32(ctx, 0x800EBE2CU) + dx * inv);
        mp3_wr_f32(ctx, 0x800EC5D8U, mp3_rd_f32(ctx, 0x800EC5D8U) + dz * inv);
    }
}

/* 0x800E1420: Mp3PlayerBoundsSet40(obj, a1, a2, a3) */
static void mp3_player_bounds_set_40(N64CpuCtx *ctx)
{
    if (ctx->r[4] != 0U) {
        u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
        if (wp != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, wp + 0x00U);
            n64_wr16(ctx, wp + 0x00U, (u16)(fl | 0x0040U));
            n64_wr32(ctx, wp + 0x14U, ctx->r[5]);
            n64_wr32(ctx, wp + 0x98U, ctx->r[6]);
            n64_wr32(ctx, wp + 0x9CU, ctx->r[7]);
        }
    }
}

static void mp3_player_flag_or_u16(N64CpuCtx *ctx, u16 bit)
{
    if (ctx->r[4] != 0U) {
        u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
        if (wp != 0U) {
            u16 fl = (u16)n64_rd16u(ctx, wp + 0x00U);
            n64_wr16(ctx, wp + 0x00U, (u16)(fl | bit));
        }
    }
}

/* 0x800E19FC: Mp3PlayerSfxTrigger(work, idx) */
static void mp3_player_sfx_trigger(N64CpuCtx *ctx)
{
    u32 work = ctx->r[4];
    s32 idx = (s32)ctx->r[5];
    s32 chr;
    s16 sfx;

    if (work == 0U || idx < 0 || idx >= 14) {
        return;
    }
    chr = (s32)(s8)n64_rd8s(ctx, work + 0x59U);
    if (chr < 0 || chr >= 8) {
        return;
    }
    sfx = (s16)n64_rd16s(ctx, 0x800EB784U + (u32)(chr * 28 + idx * 2));
    if (sfx <= 0) {
        n64_wr8(ctx, work + 0xC4U, 0xFFU);
        return;
    }
    if ((s32)(s8)n64_rd8s(ctx, work + 0xC4U) == idx) {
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
        n64_wr16(ctx, 0x800EBE10U + (u32)(chr * 2), (u16)sfx);
        ctx->r[4] = saved_r4;
        ctx->r[5] = saved_r5;
    }
}

/* 0x800E23E0: Mp3PlayerStickAvgReset(obj) */
static void mp3_player_stick_avg_reset(N64CpuCtx *ctx)
{
    u32 i;

    if (ctx->r[4] != 0U) {
        u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
        if (wp != 0U) {
            for (i = 0U; i < 6U; i++) {
                n64_wr32(ctx, wp + 0x74U + i * 4U, 0U);
            }
        }
    }
}

/* 0x800E6E4C/5C/6C/7C: MgFlow field setters */
static void mp3_mgflow_wr16(N64CpuCtx *ctx, u32 off)
{
    N64AbiState *st = N64AbiStateGet();
    if (st != NULL && st->flow.active && st->flow.flow_vaddr != 0U) {
        n64_wr16(ctx, st->flow.flow_vaddr + off, ctx->r[4] & 0xFFFFU);
    }
}

static void mp3_mgflow_wr8(N64CpuCtx *ctx, u32 off)
{
    N64AbiState *st = N64AbiStateGet();
    if (st != NULL && st->flow.active && st->flow.flow_vaddr != 0U) {
        n64_wr8(ctx, st->flow.flow_vaddr + off, ctx->r[4] & 0xFFU);
    }
}

/* 0x800D8818: Mp3RayPlaneIntersectTri(ox, oy, oz, s16 *verts, Tri *tri, Vec *dir, Vec *outPos) */
static void mp3_ray_plane_intersect_tri(N64CpuCtx *ctx)
{
    f32 ox = n64_get_f32(ctx, 12);
    f32 oy = n64_get_f32(ctx, 14);
    f32 oz;
    u32 verts = ctx->r[7];
    u32 tri = N64AbiArgStack32(ctx, 4);
    u32 dir = N64AbiArgStack32(ctx, 5);
    u32 out = N64AbiArgStack32(ctx, 6);
    N64F32Bits ozb;
    s32 i0, i1, i2;
    f32 v0x, v0y, v0z, v1x, v1y, v1z, v2x, v2y, v2z;
    f32 e1x, e1y, e1z, e2x, e2y, e2z;
    f32 nx, ny, nz, dx, dy, dz, denom, num, t;

    ozb.u = ctx->r[6];
    oz = ozb.s;
    if (verts == 0U || tri == 0U || dir == 0U || out == 0U) {
        return;
    }
    i0 = (s32)(s16)n64_rd16s(ctx, tri + 2U);
    i1 = (s32)(s16)n64_rd16s(ctx, tri + 4U);
    i2 = (s32)(s16)n64_rd16s(ctx, tri + 6U);
    v0x = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i0 * 6 + 0));
    v0y = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i0 * 6 + 2));
    v0z = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i0 * 6 + 4));
    v1x = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i1 * 6 + 0));
    v1y = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i1 * 6 + 2));
    v1z = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i1 * 6 + 4));
    v2x = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i2 * 6 + 0));
    v2y = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i2 * 6 + 2));
    v2z = (f32)(s16)n64_rd16s(ctx, verts + (u32)(i2 * 6 + 4));
    e1x = v1x - v0x; e1y = v1y - v0y; e1z = v1z - v0z;
    e2x = v2x - v0x; e2y = v2y - v0y; e2z = v2z - v0z;
    nx = e1y * e2z - e1z * e2y;
    ny = e1z * e2x - e1x * e2z;
    nz = e1x * e2y - e1y * e2x;
    dx = mp3_rd_f32(ctx, dir + 0U);
    dy = mp3_rd_f32(ctx, dir + 4U);
    dz = mp3_rd_f32(ctx, dir + 8U);
    denom = nx * dx + ny * dy + nz * dz;
    if (denom > -1e-6f && denom < 1e-6f) {
        mp3_wr_f32(ctx, out + 0U, ox);
        mp3_wr_f32(ctx, out + 4U, oy);
        mp3_wr_f32(ctx, out + 8U, oz);
        return;
    }
    num = nx * (v0x - ox) + ny * (v0y - oy) + nz * (v0z - oz);
    t = num / denom;
    mp3_wr_f32(ctx, out + 0U, ox + dx * t);
    mp3_wr_f32(ctx, out + 4U, oy + dy * t);
    mp3_wr_f32(ctx, out + 8U, oz + dz * t);
}

/* 0x800DC7D8: Mp3PlayerColPush(omObjData *stageObj, f32 sphere[4]) */
static void mp3_player_col_push(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 v = ctx->r[5];
    u32 work;
    f32 px, pz, sphere_r, len, rad, lim;

    if (obj == 0U || v == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x5CU);
    if (work == 0U) {
        return;
    }
    px = mp3_rd_f32(ctx, v + 0U) - mp3_rd_f32(ctx, obj + 0x18U);
    pz = mp3_rd_f32(ctx, v + 8U) - mp3_rd_f32(ctx, obj + 0x20U);
    sphere_r = mp3_rd_f32(ctx, v + 0x0CU);
    len = (f32)sqrt((double)(px * px + pz * pz));
    rad = mp3_rd_f32(ctx, work + 0x9CU);
    lim = rad - sphere_r;
    if (len > lim && len > 1e-5f) {
        f32 pen = len - lim;
        f32 nx = -px / len;
        f32 nz = -pz / len;
        u16 hit_cnt = (u16)n64_rd16u(ctx, 0x800EB736U);
        mp3_wr_f32(ctx, 0x800EC298U, nx);
        mp3_wr_f32(ctx, 0x800EC29CU, 0.0f);
        mp3_wr_f32(ctx, 0x800EC2A0U, nz);
        mp3_wr_f32(ctx, 0x800EBE2CU, mp3_rd_f32(ctx, 0x800EBE2CU) + nx * pen);
        mp3_wr_f32(ctx, 0x800EC5D8U, mp3_rd_f32(ctx, 0x800EC5D8U) + nz * pen);
        n64_wr16(ctx, 0x800EB736U, (u16)(hit_cnt + 1U));
    }
}

/* 0x800E4BA4: Mp3ModelHideIfMotEnded(u8 mdl) */
static void mp3_model_hide_if_mot_ended(N64CpuCtx *ctx)
{
    u32 mdl = ctx->r[4] & 0xFFU;
    u32 saved_r4, saved_r5, saved_r6;
    f32 t, len;

    if (mdl == 0U || mdl == 0xFFU) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    ctx->r[4] = mdl;
    N64Abi_MotionTimeGet(ctx);
    t = n64_get_f32(ctx, 0);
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

/* 0x800E5138: Mp3PlayerSquishTick(omObjData *obj) */
static void mp3_player_squish_tick(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 work;
    u16 flags, timer, max_t;

    if (obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x5CU);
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
        mp3_wr_f32(ctx, obj + 0x30U, 1.0f);
        mp3_wr_f32(ctx, obj + 0x34U, 1.0f);
        mp3_wr_f32(ctx, obj + 0x38U, 1.0f);
        n64_wr16(ctx, work + 0x50U, (u16)(flags & (u16)(~7U)));
        n64_wr16(ctx, work + 0xA8U, 0U);
    } else {
        f32 base_s = mp3_rd_f32(ctx, work + 0xACU);
        f32 sx;
        f32 sy;
        if (base_s <= 0.01f) {
            base_s = 1.0f;
        }
        sx = base_s * ((flags & 2U) ? 1.4f : 1.6f);
        sy = (flags & 2U) ? 0.6f : 0.1f;
        mp3_wr_f32(ctx, obj + 0x30U, sx);
        mp3_wr_f32(ctx, obj + 0x34U, sy);
        mp3_wr_f32(ctx, obj + 0x38U, sx);
    }
}

/* 0x800E58F8: Mp3PlayerMotionSwap(omObjData *obj, s32 idxA, s32 idxB) */
static void mp3_player_mot_swap(N64CpuCtx *ctx)
{
    u32 obj = ctx->r[4];
    u32 idx_a = ctx->r[5];
    u32 idx_b = ctx->r[6];
    u32 work, mtn, tbl;

    if (obj == 0U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x5CU);
    mtn = n64_rd32(ctx, obj + 0x48U);
    if (mtn != 0U) {
        u16 ma = (u16)n64_rd16u(ctx, mtn + idx_a * 2U);
        u16 mb = (u16)n64_rd16u(ctx, mtn + idx_b * 2U);
        n64_wr16(ctx, mtn + idx_a * 2U, mb);
        n64_wr16(ctx, mtn + idx_b * 2U, ma);
    }
    if (work != 0U) {
        tbl = n64_rd32(ctx, work + 0xE8U);
        if (tbl != 0U) {
            u32 ea = tbl + idx_a * 12U;
            u32 eb = tbl + idx_b * 12U;
            u16 a0 = (u16)n64_rd16u(ctx, ea + 0U);
            u16 a2 = (u16)n64_rd16u(ctx, ea + 2U);
            u16 a4 = (u16)n64_rd16u(ctx, ea + 4U);
            n64_wr16(ctx, ea + 0U, (u16)n64_rd16u(ctx, eb + 0U));
            n64_wr16(ctx, ea + 2U, (u16)n64_rd16u(ctx, eb + 2U));
            n64_wr16(ctx, ea + 4U, (u16)n64_rd16u(ctx, eb + 4U));
            n64_wr16(ctx, eb + 0U, a0);
            n64_wr16(ctx, eb + 2U, a2);
            n64_wr16(ctx, eb + 4U, a4);
        }
    }
    N64Abi_PlayerMotionSwap(obj, (s32)idx_a, (s32)idx_b);
}

/* 0x800E905C: ovl_82 Story/Rank Calc (reads 0x800D0360 / 0x800D0317) */
static void mp3_story_rank_calc(N64CpuCtx *ctx)
{
    static const u8 k_wt[5] = { 0U, 0U, 1U, 2U, 3U };
    static const u8 k_th[4] = { 13U, 26U, 30U, 34U };
    s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
    u32 head_addr, list_addr;
    u8 v;
    s32 sum, i, rank;

    if (slot >= 6) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    if (slot < 0) {
        head_addr = 0x800D0317U;
        list_addr = 0x800D030BU;
    } else {
        head_addr = 0x800D0360U + (u32)slot;
        list_addr = 0x800D0318U + (u32)slot * 12U;
    }
    v = (u8)n64_rd8u(ctx, head_addr);
    if (v == 0U) {
        ctx->r[2] = 0xFFFFFFFFU;
        return;
    }
    if (v >= 5U) {
        v = 4U;
        n64_wr8(ctx, head_addr, v);
    }
    sum = (s32)k_wt[v];
    for (i = 0; i < 12; i++) {
        v = (u8)n64_rd8u(ctx, list_addr + (u32)i);
        if (v == 0U) {
            ctx->r[2] = 0xFFFFFFFFU;
            return;
        }
        if (v >= 5U) {
            v = 4U;
            n64_wr8(ctx, list_addr + (u32)i, v);
        }
        sum += (s32)k_wt[v];
    }
    rank = 0;
    while (rank < 4 && sum >= (s32)k_th[rank]) {
        rank++;
    }
    ctx->r[2] = (u32)rank;
}

/* 0x800E28BC: Mp3PlayerColMtxBuild(MtxF *m, MtxF *inv, Vec *pos, omObjData *obj) */
static void mp3_player_col_mtx_build(N64CpuCtx *ctx)
{
    u32 mtx_out = ctx->r[4];
    u32 inv_out = ctx->r[5];
    u32 pt = ctx->r[6];
    u32 obj = ctx->r[7];
    u32 wp;
    u32 saved_r4, saved_r5, saved_r6, saved_r7;
    f32 px, py, pz, nx, ny, nz;

    if (mtx_out == 0U || inv_out == 0U || pt == 0U || obj == 0U) {
        return;
    }
    wp = n64_rd32(ctx, obj + 0x5CU);
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    saved_r7 = ctx->r[7];
    px = mp3_rd_f32(ctx, pt + 0U);
    py = mp3_rd_f32(ctx, pt + 4U);
    pz = mp3_rd_f32(ctx, pt + 8U);

    if (wp != 0U && (n64_rd16u(ctx, wp + 6U) & 0x80U) != 0U) {
        ctx->r[4] = mtx_out;
        ctx->r[5] = wp + 0x18U;
        N64Abi_MtxCopyF(ctx);
        ctx->r[4] = inv_out;
        ctx->r[5] = wp + 0x58U;
        N64Abi_MtxCopyF(ctx);
    } else {
        f32 ox = mp3_rd_f32(ctx, obj + 0x18U);
        f32 oy = mp3_rd_f32(ctx, obj + 0x1CU);
        f32 oz = mp3_rd_f32(ctx, obj + 0x20U);

        if (ox == 0.0f && oy == 0.0f && oz == 0.0f) {
            ctx->r[4] = mtx_out;
            N64Abi_guMtxIdentF(ctx);
        } else {
            ctx->r[4] = mtx_out;
            ctx->r[5] = n64_rd32(ctx, obj + 0x18U);
            ctx->r[6] = n64_rd32(ctx, obj + 0x1CU);
            ctx->r[7] = n64_rd32(ctx, obj + 0x20U);
            N64Abi_guTranslateF(ctx);
        }
        if (mp3_rd_f32(ctx, obj + 0x24U) != 0.0f ||
            mp3_rd_f32(ctx, obj + 0x28U) != 0.0f ||
            mp3_rd_f32(ctx, obj + 0x2CU) != 0.0f) {
            ctx->r[4] = mtx_out;
            ctx->r[5] = n64_rd32(ctx, obj + 0x24U);
            ctx->r[6] = n64_rd32(ctx, obj + 0x28U);
            ctx->r[7] = n64_rd32(ctx, obj + 0x2CU);
            N64Abi_MtxRotRPYF(ctx);
        }
        if (wp != 0U && (n64_rd16u(ctx, wp + 6U) & 0x100U) != 0U) {
            u32 mdl_arr = n64_rd32(ctx, obj + 0x40U);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (mdl_arr != 0U && hmf_tbl != 0U) {
                s32 mdl0 = (s32)(s16)n64_rd16s(ctx, mdl_arr + 0U);
                if (mdl0 >= 0 && mdl0 < N64_ABI_HMF_MAX) {
                    ctx->r[4] = hmf_tbl + (u32)mdl0 * N64_HMF_STRIDE + 0x74U;
                    ctx->r[5] = mtx_out;
                    ctx->r[6] = mtx_out;
                    N64Abi_guMtxCatF(ctx);
                }
            }
        }
        ctx->r[4] = mtx_out;
        ctx->r[5] = inv_out;
        N64Abi_MtxInvAffine4x4F(ctx);
    }

    nx = px * mp3_rd_f32(ctx, inv_out + 0x00U) +
         py * mp3_rd_f32(ctx, inv_out + 0x10U) +
         pz * mp3_rd_f32(ctx, inv_out + 0x20U) +
         mp3_rd_f32(ctx, inv_out + 0x30U);
    ny = px * mp3_rd_f32(ctx, inv_out + 0x04U) +
         py * mp3_rd_f32(ctx, inv_out + 0x14U) +
         pz * mp3_rd_f32(ctx, inv_out + 0x24U) +
         mp3_rd_f32(ctx, inv_out + 0x34U);
    nz = px * mp3_rd_f32(ctx, inv_out + 0x08U) +
         py * mp3_rd_f32(ctx, inv_out + 0x18U) +
         pz * mp3_rd_f32(ctx, inv_out + 0x28U) +
         mp3_rd_f32(ctx, inv_out + 0x38U);
    mp3_wr_f32(ctx, pt + 0U, nx);
    mp3_wr_f32(ctx, pt + 4U, ny);
    mp3_wr_f32(ctx, pt + 8U, nz);

    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
    ctx->r[7] = saved_r7;
}

/* ovl_82 HUD Gauge Bar family (0x800E9C20 / 0x800E9F40 / 0x800EA0FC / 0x800EA178 / 0x800EA2A8) */
static void mp3_gauge_pos_set_raw(N64CpuCtx *ctx, s16 idx, s16 x, s16 y, s16 mode)
{
    u32 bars = n64_rd32(ctx, 0x800EBDF4U);
    s32 seg_cnt = (s32)n64_rd16u(ctx, 0x800EBDFCU);
    u32 bar, bg_arr, fg_arr;
    s32 i;
    u32 saved_r4, saved_r5, saved_r6;

    if (bars == 0U || idx < 0 || seg_cnt <= 0) {
        return;
    }
    bar = bars + (u32)idx * 24U;
    bg_arr = n64_rd32(ctx, bar + 0U);
    fg_arr = n64_rd32(ctx, bar + 4U);
    if (bg_arr == 0U || fg_arr == 0U) {
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];
    if (mode == 0) {
        for (i = 0; i < seg_cnt; i++) {
            s16 sx = (s16)(x + i * 10 + 5);
            s16 sy = (s16)(y + 5);
            ctx->r[4] = n64_rd16u(ctx, bg_arr + (u32)i * 2U);
            ctx->r[5] = (u32)(s32)sx;
            ctx->r[6] = (u32)(s32)sy;
            N64Abi_EsprPosSet(ctx);
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            ctx->r[5] = (u32)(s32)sx;
            ctx->r[6] = (u32)(s32)sy;
            N64Abi_EsprPosSet(ctx);
        }
    } else if (mode == 1) {
        for (i = seg_cnt - 1; i >= 0; i--) {
            s16 sx = (s16)(x + (seg_cnt - 1 - i) * 10 + 5);
            s16 sy = (s16)(y + 5);
            ctx->r[4] = n64_rd16u(ctx, bg_arr + (u32)i * 2U);
            ctx->r[5] = (u32)(s32)sx;
            ctx->r[6] = (u32)(s32)sy;
            N64Abi_EsprPosSet(ctx);
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            ctx->r[5] = (u32)(s32)sx;
            ctx->r[6] = (u32)(s32)sy;
            N64Abi_EsprPosSet(ctx);
        }
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

static void mp3_gauge_update_raw(N64CpuCtx *ctx, s16 idx)
{
    u32 bars = n64_rd32(ctx, 0x800EBDF4U);
    s32 seg_cnt = (s32)n64_rd16u(ctx, 0x800EBDFCU);
    u32 bar, bg_arr, fg_arr;
    u16 flags;
    f32 norm_v, seg_f, step, frac;
    s32 full_cnt, i;
    u32 saved_r4, saved_r5;

    if (bars == 0U || idx < 0) {
        return;
    }
    bar = bars + (u32)idx * 24U;
    flags = (u16)n64_rd16u(ctx, bar + 0x14U);
    n64_wr16(ctx, bar + 0x14U, (u16)(flags & 0xFFFEU));
    if ((flags & 2U) != 0U || seg_cnt <= 0) {
        return;
    }
    bg_arr = n64_rd32(ctx, bar + 0U);
    fg_arr = n64_rd32(ctx, bar + 4U);
    if (bg_arr == 0U || fg_arr == 0U) {
        return;
    }
    norm_v = mp3_rd_f32(ctx, bar + 0x10U);
    seg_f = (f32)seg_cnt;
    full_cnt = (s32)(seg_f * norm_v);
    step = 1.0f / seg_f;
    frac = (norm_v - step * (f32)full_cnt) / step;

    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    for (i = 0; i < seg_cnt; i++) {
        ctx->r[4] = n64_rd16u(ctx, bg_arr + (u32)i * 2U);
        N64Abi_EsprDispOn(ctx);
        if (i < full_cnt) {
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            N64Abi_EsprDispOn(ctx);
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            ctx->r[5] = 0x100U;
            N64Abi_EsprAlphaSet(ctx);
        } else if (i == full_cnt) {
            s32 a = (s32)(frac * 256.0f);
            if (a < 0) { a = 0; }
            if (a > 256) { a = 256; }
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            N64Abi_EsprDispOn(ctx);
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            ctx->r[5] = (u32)(s32)(s16)a;
            N64Abi_EsprAlphaSet(ctx);
        } else {
            ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)i * 2U);
            N64Abi_EsprDispOff(ctx);
        }
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
}

static void mp3_gauge_val_set_raw(N64CpuCtx *ctx, s16 idx, f32 val)
{
    u32 bars = n64_rd32(ctx, 0x800EBDF4U);
    u32 bar;
    f32 min_v, max_v, denom, norm_v;

    if (bars == 0U || idx < 0) {
        return;
    }
    bar = bars + (u32)idx * 24U;
    min_v = mp3_rd_f32(ctx, bar + 0x08U);
    max_v = mp3_rd_f32(ctx, bar + 0x0CU);
    denom = max_v - min_v;
    norm_v = (denom != 0.0f) ? ((val - min_v) / denom) : 0.0f;
    mp3_wr_f32(ctx, bar + 0x10U, norm_v);
    if ((n64_rd16u(ctx, bar + 0x14U) & 1U) == 0U) {
        mp3_gauge_update_raw(ctx, idx);
    }
}

static void mp3_gauge_init(N64CpuCtx *ctx)
{
    s16 bar_cnt = (s16)(ctx->r[4] & 0xFFFFU);
    s16 seg_cnt = (s16)(ctx->r[5] & 0xFFFFU);
    u32 bars;
    u16 bg_anm, fg_anm;
    s32 i, j;
    u32 saved_r4, saved_r5, saved_r6;

    n64_wr16(ctx, 0x800EBDF0U, (u16)bar_cnt);
    n64_wr16(ctx, 0x800EBDFCU, (u16)seg_cnt);
    if (bar_cnt <= 0 || seg_cnt < 0) {
        n64_wr32(ctx, 0x800EBDF4U, 0U);
        return;
    }
    saved_r4 = ctx->r[4];
    saved_r5 = ctx->r[5];
    saved_r6 = ctx->r[6];

    bars = N64HeapAlloc(ctx->mem, (u32)bar_cnt * 24U, 0x47415547U);
    n64_wr32(ctx, 0x800EBDF4U, bars);
    ctx->r[4] = 0x00210018U;
    N64Abi_EsprReadFile(ctx);
    bg_anm = (u16)(ctx->r[2] & 0xFFFFU);
    n64_wr16(ctx, 0x800EBDF8U, bg_anm);
    ctx->r[4] = 0x00210019U;
    N64Abi_EsprReadFile(ctx);
    fg_anm = (u16)(ctx->r[2] & 0xFFFFU);
    n64_wr16(ctx, 0x800EBDFAU, fg_anm);

    if (bars != 0U) {
        for (i = 0; i < (s32)bar_cnt; i++) {
            u32 bar = bars + (u32)i * 24U;
            u32 bg_arr = N64HeapAlloc(ctx->mem, (u32)(seg_cnt > 0 ? seg_cnt : 1) * 2U, 0x47424753U);
            u32 fg_arr = N64HeapAlloc(ctx->mem, (u32)(seg_cnt > 0 ? seg_cnt : 1) * 2U, 0x47464753U);
            n64_wr32(ctx, bar + 0U, bg_arr);
            n64_wr32(ctx, bar + 4U, fg_arr);
            n64_wr16(ctx, bar + 0x14U, 0U);
            n64_wr16(ctx, bar + 0x16U, 0U);
            for (j = 0; j < (s32)seg_cnt; j++) {
                u16 sp_bg, sp_fg;
                ctx->r[4] = (u32)(s32)(s16)bg_anm;
                ctx->r[5] = 0U;
                ctx->r[6] = 0U;
                N64Abi_InitEspriteSlot(ctx);
                sp_bg = (u16)(ctx->r[2] & 0xFFFFU);
                if (bg_arr != 0U) {
                    n64_wr16(ctx, bg_arr + (u32)j * 2U, sp_bg);
                }
                ctx->r[4] = (u32)(s32)(s16)fg_anm;
                ctx->r[5] = 0U;
                ctx->r[6] = 0U;
                N64Abi_InitEspriteSlot(ctx);
                sp_fg = (u16)(ctx->r[2] & 0xFFFFU);
                if (fg_arr != 0U) {
                    n64_wr16(ctx, fg_arr + (u32)j * 2U, sp_fg);
                }
            }
            mp3_gauge_pos_set_raw(ctx, (s16)i, 24, 16, 0);
            mp3_wr_f32(ctx, bar + 0x08U, 0.0f);
            mp3_wr_f32(ctx, bar + 0x0CU, 100.0f);
            mp3_gauge_val_set_raw(ctx, (s16)i, 0.0f);
            /* Default priority 0x8000 (0x800EA1E4) and initial hide (0x800EA444) */
            for (j = 0; j < (s32)seg_cnt; j++) {
                if (bg_arr != 0U) {
                    ctx->r[4] = n64_rd16u(ctx, bg_arr + (u32)j * 2U);
                    ctx->r[5] = 0x8001U;
                    N64Abi_EsprPrioSet(ctx);
                    ctx->r[4] = n64_rd16u(ctx, bg_arr + (u32)j * 2U);
                    N64Abi_EsprDispOff(ctx);
                }
                if (fg_arr != 0U) {
                    ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)j * 2U);
                    ctx->r[5] = 0x8000U;
                    N64Abi_EsprPrioSet(ctx);
                    ctx->r[4] = n64_rd16u(ctx, fg_arr + (u32)j * 2U);
                    N64Abi_EsprDispOff(ctx);
                }
            }
            n64_wr16(ctx, bar + 0x14U, (u16)(n64_rd16u(ctx, bar + 0x14U) | 1U));
        }
    }
    ctx->r[4] = saved_r4;
    ctx->r[5] = saved_r5;
    ctx->r[6] = saved_r6;
}

/* 0x80037258: GMesCloseAll() */
static void mp3_gmes_close_all(N64CpuCtx *ctx)
{
    s32 i;

    N64GMesClose();
    for (i = 0; i < 9; i++) {
        if (i != 2 || (s8)n64_rd8s(ctx, 0x800B1A53U) == -1) {
            n64_wr16(ctx, 0x800B1A58U + (u32)i * 2U, 0xFFFFU);
            n64_wr16(ctx, 0x800B1A70U + (u32)i * 2U, 0xFFFFU);
        }
    }
    for (i = 0; i < 28; i++) {
        n64_wr16(ctx, 0x800B1A88U + (u32)i * 2U, 0xFFFFU);
        n64_wr16(ctx, 0x800B1AC0U + (u32)i * 2U, 0xFFFFU);
        n64_wr16(ctx, 0x800B1AF8U + (u32)i * 2U, 0xFFFFU);
    }
    for (i = 0; i < 16; i++) {
        n64_wr16(ctx, 0x800B1B30U + (u32)i * 2U, 0xFFFFU);
        n64_wr16(ctx, 0x800B1B50U + (u32)i * 2U, 0xFFFFU);
        n64_wr16(ctx, 0x800B1B70U + (u32)i * 2U, 0xFFFFU);
    }
}

s32 Mp3AbiCall(N64CpuCtx *ctx, u32 addr)
{
    switch (addr) {
    /* ---- Object Manager & Processes ---- */
    case 0x80047160U: N64Abi_omInitObjMan(ctx); return 1;
    case 0x80047620U: N64Abi_omAddObj(ctx); return 1;
    case 0x800479ACU: N64Abi_omDelObj(ctx); return 1;
    case 0x80047B30U: N64Abi_omSetStat(ctx); return 1;
    case 0x80047B38U: N64Abi_omSetStatBit(ctx); return 1;
    case 0x80047B48U: N64Abi_omResetStatBit(ctx); return 1;
    case 0x80047BDCU: N64Abi_omSetTra(ctx); return 1;
    case 0x80047BECU: N64Abi_omSetRot(ctx); return 1;
    case 0x80047BFCU: N64Abi_omSetSca(ctx); return 1;
    case 0x80047C0CU: N64Abi_omInitGroup(ctx); return 1;
    case 0x80047DBCU: N64Abi_omGetGroupList(ctx); return 1;
    case 0x80047DD4U: N64Abi_omGetGroupObj(ctx); return 1;
    case 0x80047E90U:
        if (ctx->r[4] != 0U) {
            n64_wr32(ctx, ctx->r[4] + 0x10U, n64_rd32(ctx, ctx->r[4] + 0x10U) | ctx->r[5]);
        }
        return 1;
    case 0x80047EA0U: N64Abi_omPrcCreate(ctx); return 1;
    case 0x80048008U:
    case 0x8004EED8U: N64Abi_omPrcKill(ctx); return 1;
    case 0x800480E4U: N64Abi_HuPrcDestructorSet(ctx); return 1;
    case 0x8004819CU: N64Abi_omOvlReturnEx(ctx); return 1;
    case 0x80049F98U: N64Abi_omPauseStatGet(ctx); return 1;
    case 0x8004A208U: N64Abi_omGameSysInit(ctx); return 1;
    case 0x8004A650U: /* Mp3CamWork34Set */
        {
            u32 obj = n64_rd32(ctx, 0x800D6A40U);
            if (obj != 0U) {
                u32 wp = n64_rd32(ctx, obj + 0x5CU);
                if (wp != 0U) {
                    n64_wr32(ctx, wp + 0x34U, ctx->r[4]);
                }
            }
        }
        return 1;
    case 0x8004B25CU: N64Abi_omVibrate(ctx); return 1;
    case 0x8004B340U: N64Abi_omOutView(ctx); return 1;
    case 0x8004B4D4U: N64Abi_omOutViewMulti(ctx); return 1;
    case 0x8004B760U:
    case 0x8004B7B0U: N64Abi_omOutViewEyeTgt(ctx); return 1;
    case 0x80047B80U: ctx->r[2] = 0U; return 1; /* omObjAuxNoop */
    case 0x8004ED30U: N64Abi_HuPrcChildLink(ctx); return 1;
    case 0x8004EE18U: N64Abi_HuPrcChildWatch(ctx); return 1;
    case 0x8004F074U: N64Abi_HuPrcVSleep(ctx); return 1;
    case 0x8004EE68U: N64Abi_HuPrcCurrentGet(ctx); return 1;
    case 0x8004F010U: N64Abi_HuPrcSleep(ctx); return 1;

    /* ---- Models, Motions, Gfx Hooks & Lighting ---- */
    case 0x8000B0A0U:
    case 0x8000B0D4U:
    case 0x8000B108U:
    case 0x8000B13CU:
    case 0x8000B5BCU: N64Abi_ModelCreateFile(ctx); return 1;
    case 0x8000B364U: N64Abi_ScissorSet(ctx); return 1;
    case 0x8000B3C8U: N64Abi_ViewportSet(ctx); return 1;
    case 0x8000B460U: N64Abi_ObjMotionLoad(ctx); return 1;
    case 0x8000B554U: N64Abi_TexAnimCreateFile(ctx); return 1; /* Hu3DAnimCreateFile (texture anim) */
    case 0x8000B5F0U: N64Abi_CamCreate(ctx); return 1;
    case 0x8000B690U: N64Abi_CamCreateMulti(ctx); return 1;
    case 0x80012408U: N64Abi_CamPosSetV(ctx); return 1;
    case 0x8001247CU: N64Abi_CamPerspectiveSet(ctx); return 1;
    case 0x80012564U: N64Abi_CamMtxBuild(ctx); return 1;
    case 0x8001291CU:
    case 0x80012B14U: N64Abi_Cam3Dto2D(ctx); return 1;
    case 0x80012D0CU: mp3_cam_screen_to_plane(ctx); return 1;
    case 0x80016784U: N64Abi_MotCacheCreate(ctx); return 1;
    case 0x80016FB4U: N64Abi_MotCachePose(ctx); return 1;
    case 0x80017B6CU: mp3_char_face_mot_get(ctx); return 1;
    case 0x80017BB8U: N64Abi_CharMotNumGet(ctx); return 1;
    case 0x80017C10U: N64Abi_MtxTransF(ctx); return 1;
    case 0x80017CD0U: N64Abi_MtxScaleF(ctx); return 1;
    case 0x80017D24U: N64Abi_MtxRotRPYF(ctx); return 1;
    case 0x80018044U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x800183A0U: N64Abi_MtxInv3x3F(ctx); return 1;
    case 0x80018544U: N64Abi_MtxInvCatF(ctx); return 1;
    case 0x80019568U: N64Abi_LightDirSet(ctx); return 1;
    case 0x8001A150U: N64Abi_ModelCreateFromPtr(ctx); return 1;
    case 0x8001A61CU: N64Abi_ModelLink(ctx); return 1;
    case 0x8001A894U: N64Abi_ModelCreateDL(ctx); return 1;
    case 0x8001AC8CU: N64Abi_GfxHookCreate(ctx); return 1;
    case 0x8001ACDCU: N64Abi_ModelKill(ctx); return 1;
    case 0x8001C0C4U: N64Abi_ModelPosSet(ctx); return 1;
    case 0x8001C150U: N64Abi_ModelRotSet(ctx); return 1;
    case 0x8001C1A0U: N64Abi_ModelScaleSet(ctx); return 1;
    case 0x8001C258U: N64Abi_ModelAttrSet(ctx); return 1;
    case 0x8001C448U: /* Hu3DModelBuildDL (NOT ModelKill!) */
    case 0x8001C514U: /* Hu3DModelStaticize (NOT ModelKill!) */
        ctx->r[2] = 0U;
        return 1;
    case 0x8001C5B4U: N64Abi_MotionSet(ctx); return 1;
    case 0x8001C624U: N64Abi_MotionShiftSet(ctx); return 1;
    case 0x8001C6A8U: N64Abi_MotionTimeSet(ctx); return 1;
    case 0x8001C814U: N64Abi_MotionAttrSet(ctx); return 1;
    case 0x8001C8A8U: N64Abi_ModelCamSet(ctx); return 1;
    case 0x8001C92CU: N64Abi_MotionSpeedSet(ctx); return 1;
    case 0x8001C954U: N64Abi_MotionTimeGet(ctx); return 1;
    case 0x8001D33CU: N64Abi_ModelSubObjFind(ctx); return 1;
    case 0x8001F1FCU: N64Abi_MotionCreateFromPtr(ctx); return 1;
    case 0x8001F38CU: N64Abi_BGColorSet(ctx); return 1;
    case 0x8001F6BCU: mp3_hmf_rgba_set(ctx, 2U); return 1;
    case 0x8001F6F8U: mp3_hmf_rgba_set(ctx, 6U); return 1;
    case 0x8001F9E4U: N64Abi_ModelAlphaSet(ctx); return 1;
    case 0x80021C14U: N64Abi_SpatialGridQueryInit(ctx); return 1;
    case 0x80022198U: N64Abi_SpatialGridQueryNext(ctx); return 1;

    case 0x8000CFA4U: /* EnvParticleVelSet(s16 mdl, f32 vx, f32 vy, f32 vz) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0xBCU);
                if (ptr != 0U) {
                    n64_wr32(ctx, ptr + 0x1CU, ctx->r[5]);
                    n64_wr32(ctx, ptr + 0x20U, ctx->r[6]);
                    n64_wr32(ctx, ptr + 0x24U, ctx->r[7]);
                }
            }
        }
        return 1;
    case 0x800138ECU: /* EnvParticleAttrSet(s16 mdl, u16 mask, u16 bits) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0xBCU);
                if (ptr != 0U) {
                    u32 cur = n64_rd16u(ctx, ptr + 0x04U);
                    cur = (cur & (~(ctx->r[5] & 0xFFFFU))) | (ctx->r[6] & 0xFFFFU);
                    n64_wr16(ctx, ptr + 0x04U, cur);
                }
            }
        }
        return 1;
    case 0x8001EED8U: /* Hu3DMotionSetEx(s16 mdl, u8 mot, u8 flags) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 mot_raw = ctx->r[5] & 0xFFU;
            u32 mflags = ctx->r[6] & 0xFFU;
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
                n64_wr8(ctx, base + 0x06U, mot_raw);
                n64_wr8(ctx, base + 0x07U, mflags);
                mp3_wr_f32(ctx, base + 0x58U, 0.0f);
                mp3_wr_f32(ctx, base + 0x5CU, 1.0f);
                mp3_wr_f32(ctx, base + 0x60U, 0.0f);
                N64Abi_MotionSet(ctx);
                {
                    N64AbiState *st = N64AbiStateGet();
                    if (st != NULL && mdl >= 0 && mdl < N64_ABI_HMF_MAX && st->hmfs[mdl].used &&
                        st->hmfs[mdl].mp4_mdl >= 0) {
                        s16 mp4_mdl = st->hmfs[mdl].mp4_mdl;
                        N64HmfMotionFlagSet(mp4_mdl, 7, (mflags & 2U) ? 2 : 0);
                    }
                }
            }
        }
        return 1;

    case 0x8000B4F8U: N64Abi_Hu3DAnimCreateFile(ctx); return 1; /* Hu3DAnimCreateFile */
    /* No-op 3D engine setup functions handled by MP4 */
    case 0x8000B638U: /* Hu3DCamLightInit */
    case 0x8000B710U: /* Hu3DLightReset */
    case 0x8000CD00U: /* Hu3DWaveGravitySet */
    case 0x8000CED8U: /* EnvParticleObjCreate */
    case 0x8000D658U: /* EnvEffectSpawn */
        ctx->r[2] = 0U;
        return 1;
    case 0x80013390U: /* Hu3DParticleInit(s16 mdl, s16 a1, s16 a2, void *cb) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
                u32 hdr = N64HeapAlloc(ctx->mem, 0x20U, 0x50415248U);
                u32 sys = N64HeapAlloc(ctx->mem, 0x60U, 0x50415253U);
                u32 arr = N64HeapAlloc(ctx->mem, 16U * 0x30U, 0x50415241U);
                if (hdr != 0U) {
                    memset(n64_ptr(ctx, hdr), 0, 0x20U);
                    n64_wr16(ctx, hdr + 0x1AU, 16U);
                    n64_wr32(ctx, base + 0x64U, hdr);
                }
                if (arr != 0U) {
                    memset(n64_ptr(ctx, arr), 0, 16U * 0x30U);
                }
                if (sys != 0U) {
                    memset(n64_ptr(ctx, sys), 0, 0x60U);
                    n64_wr32(ctx, sys + 0x58U, arr);
                    n64_wr32(ctx, base + 0xBCU, sys);
                }
                /* Hide raw cluster mesh until particle system renders */
                n64_wr32(ctx, base + 0x18U, n64_rd32(ctx, base + 0x18U) | 4U);
            }
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x8001443CU: N64Abi_Hu3DAnimCreate(ctx); return 1; /* Hu3DAnimCreate */
    case 0x80014618U: N64Abi_Hu3DAnimDup(ctx); return 1; /* Hu3DAnimDup */
    case 0x800142A0U: /* Hu3DModelInit */
    case 0x80016B00U: /* Hu3DModelBoneMtxCompute */
    case 0x80016C2CU: /* Hu3DMotAuxNoop */
    case 0x80017358U: /* Hu3DModelSubObjCopy */
    case 0x80017790U: /* Hu3DCharFaceSwap */
    case 0x80017954U: /* Hu3DCharFaceTexSet */
    case 0x80017AD8U: /* Hu3DCharFaceInit */
    case 0x80019490U: /* HmfLightMaxSet */
    case 0x800194B8U: /* HmfLightAttrSet */
    case 0x80019514U: /* HmfLightColorSet */
    case 0x80019C00U: /* HuMemDeferredFree */
        ctx->r[2] = 0U;
        return 1;
    case 0x8001C2FCU: /* Hu3DModelObjAttrSet(s16 mdl, u32 mask, u32 val) */
        {
            N64AbiState *st = N64AbiStateGet();
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 mask = ctx->r[5];
            u32 val = ctx->r[6];
            if (st != NULL && (mask & 0x600U) != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX &&
                st->hmfs[mdl].used && st->hmfs[mdl].mp4_mdl >= 0) {
                s16 mp4_mdl = st->hmfs[mdl].mp4_mdl;
                if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
                    HSFDATA *hsf = Hu3DData[mp4_mdl].hsf;
                    u32 cbits = val & 0x600U;
                    if (cbits == 0x200U) {
                        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_CULL_FRONT);
                    } else {
                        Hu3DModelAttrReset(mp4_mdl, HU3D_ATTR_CULL_FRONT);
                    }
                    if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->material != NULL) {
                        s32 mi;
                        for (mi = 0; mi < hsf->materialNum; mi++) {
                            if (cbits == 0U) {
                                hsf->material[mi].flags |= HSF_MATERIAL_NOCULL;
                            } else {
                                hsf->material[mi].flags &= ~HSF_MATERIAL_NOCULL;
                            }
                        }
                    }
                }
            }
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x8001E65CU: N64Abi_ModelUVScroll(ctx); return 1; /* Hu3DModelUVScroll */
    case 0x8001E888U: N64Abi_ModelObjUVScroll(ctx); return 1; /* Hu3DModelObjUVScroll */
    case 0x8001EF24U: /* Hu3DFogSet */
    case 0x8001EF60U: /* Hu3DFogOff */
    case 0x8004BCE4U: /* HuSprDirectGbiDraw (default omOutViewEyeTgt cb) */
        ctx->r[2] = 0U;
        return 1;
    case 0x80017320U: /* Hu3DMotCacheKill(cachePtr) */
        if (ctx->r[4] != 0U) {
            u32 ptr = ctx->r[4];
            u32 p8 = n64_rd32(ctx, ptr + 8U);
            u32 p4 = n64_rd32(ctx, ptr + 4U);
            if (p8 != 0U) {
                N64HeapFree(ctx->mem, p8);
            }
            if (p4 != 0U) {
                N64HeapFree(ctx->mem, p4);
            }
            N64HeapFree(ctx->mem, ptr);
        }
        return 1;
    case 0x8001766CU: /* Hu3DCharFaceTableInit() */
        {
            s32 i;
            for (i = 0; i < 6; i++) {
                n64_wr8(ctx, 0x800D6A50U + (u32)i, 0U);
            }
            for (i = 0; i < 126; i++) {
                n64_wr16(ctx, 0x800D4090U + (u32)i * 2U, 0xFFFFU);
            }
            for (i = 0; i < 48; i++) {
                n64_wr8(ctx, 0x800D20B8U + (u32)i, 0xFFU);
            }
        }
        return 1;
    case 0x8001C8E4U: /* Hu3DModelRenderModeSet(s16 mdl, u32 mode) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 mode = ctx->r[5];
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 base = hmf_tbl + (u32)mdl * N64_HMF_STRIDE;
                u32 data_ptr;
                n64_wr32(ctx, base + 0x18U, (n64_rd32(ctx, base + 0x18U) & (~0x1C00U)) | mode);
                data_ptr = n64_rd32(ctx, base + 0x64U);
                if (data_ptr != 0U) {
                    n64_wr8(ctx, data_ptr + 0U, (mode >> 10) & 7U);
                }
            }
        }
        return 1;
    case 0x8001EF6CU: N64Abi_ModelHookAttach(ctx); return 1;
    case 0x8000D018U: /* EnvParticleParamSet(s16 mdl, u32 val) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0xBCU);
                if (ptr != 0U) {
                    n64_wr32(ctx, ptr + 0x10U, ctx->r[5]);
                }
            }
        }
        return 1;
    case 0x800341D0U: N64Abi_GfxLoadTexTile(ctx); return 1;
    case 0x8003465CU: N64Abi_GfxLoadTexBlock(ctx); return 1;
    case 0x80034998U: N64Abi_GfxLoadTexBlock4b(ctx); return 1;
    case 0x8004849CU: /* Mp3PauseExitCleanup */
        n64_wr8(ctx, 0x800A1762U, 4U);
        n64_wr16(ctx, 0x800CD280U, 1U);
        ctx->r[2] = 0U;
        return 1;
    case 0x800146DCU: N64Abi_Hu3DAnimAttrSet(ctx); return 1;
    case 0x80014714U: N64Abi_Hu3DAnimBankSet(ctx); return 1;
    case 0x8001473CU: /* Hu3DAnimFrameSet(s16 id, s16 frame) */
        {
            s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 tbl = n64_rd32(ctx, 0x800CBB60U);
            if (tbl != 0U && id >= 0 && id < 64) {
                u32 e = tbl + (u32)id * 36U;
                u16 frame = (u16)(ctx->r[5] & 0xFFFFU);
                n64_wr16(ctx, e + 0x04U, frame);
                n64_wr16(ctx, e + 0x06U, frame);
                n64_wr16(ctx, e + 0x08U, 0U);
                n64_wr16(ctx, e + 0x10U, n64_rd16u(ctx, e + 0x10U) | 1U);
            }
        }
        return 1;
    case 0x8001476CU: /* Hu3DAnimBankGet(s16 id) */
        {
            s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 tbl = n64_rd32(ctx, 0x800CBB60U);
            ctx->r[2] = (tbl != 0U && id >= 0 && id < 64) ? n64_rd16u(ctx, tbl + (u32)id * 36U + 0x04U) : 0U;
        }
        return 1;
    case 0x800147FCU: N64Abi_Hu3DAnimColorSet(ctx); return 1;
    case 0x80014850U: N64Abi_Hu3DAnimReset(ctx); return 1;
    case 0x80045C2CU: /* SndSlotInit */
        {
            u32 k;
            n64_wr32(ctx, 0x800B2390U, 0U);
            for (k = 0U; k < 8U; k++) {
                n64_wr16(ctx, 0x800B2350U + k * 8U, 0xFFFFU);
            }
        }
        return 1;
    case 0x8000B880U: /* EsprPaletteColorScale */
    case 0x8001E500U: /* Hu3DModelTexSwap */
    case 0x8002EAC0U: /* Hu3DMotSubObjBlend */
    case 0x8003302CU: /* Hu3DTexAnimFrameSet */
    case 0x8001FA68U: /* Hu3DModelAmbSet */
    case 0x8001FB34U: /* Hu3DShadowCreate */
    case 0x8001FBBCU: /* Hu3DShadowColorSet (shadow RGB, NOT model ambient) */
    case 0x8001FBFCU: /* Hu3DShadowDirSet */
    case 0x8001FE20U: /* Hu3DAnimInit */
    case 0x8002C834U: /* HmfSubObjFind */
    case 0x8002DFF8U: /* Hu3DMotBlendNoop */
    case 0x8002FD8CU: /* Hu3DMotSubObjTrackSet */
    case 0x800323CCU: /* Hu3DAnimCreateFromPtr */
        ctx->r[2] = 0U;
        return 1;
    case 0x80032694U: N64Abi_TexAnimAttach(ctx); return 1; /* Hu3DAnimAttach */
    case 0x800329B4U: /* Hu3DTexAnimRead */
    case 0x80032FC0U: /* Hu3DAnimAttrSet */
    case 0x80032FF8U: /* Hu3DAnimBankSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x80033354U: N64Abi_TexAnimKill(ctx); return 1; /* Hu3DAnimKill */
    case 0x80034048U: /* Hu3DTexNoop */
    case 0x8004DD7CU: /* HuDebugPrint */
        ctx->r[2] = 0U;
        return 1;
    case 0x8001FDE8U: /* Hu3DMotionDrop(s16 mdl) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                n64_wr8(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0x02U, 0xFFU);
            }
        }
        return 1;
    case 0x800EA0FCU: /* ovl_82 HUD gauge range set(s16 idx, f32 minV, f32 maxV) */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 bars = n64_rd32(ctx, 0x800EBDF4U);
            if (bars != 0U && idx >= 0) {
                u32 bar = bars + (u32)idx * 24U;
                n64_wr32(ctx, bar + 0x08U, ctx->r[5]);
                n64_wr32(ctx, bar + 0x0CU, ctx->r[6]);
            }
        }
        return 1;
    case 0x8000D550U: /* EnvEffectPoolAlloc -> -1 when pool unavailable so caller skips */
        ctx->r[2] = 0xFFFFFFFFU;
        return 1;
    case 0x800335BCU: /* Hu3DTexSizeGet(texName, u16 *outWH) */
        if (ctx->r[5] != 0U) {
            n64_wr16(ctx, ctx->r[5] + 0U, 64U);
            n64_wr16(ctx, ctx->r[5] + 2U, 64U);
        }
        ctx->r[2] = 0U;
        return 1;

    /* ---- Esprites & Standard Sprites ---- */
    case 0x8000B838U: N64Abi_EsprReadFile(ctx); return 1;
    case 0x8000BB54U: N64Abi_EsprDispOn(ctx); return 1;
    case 0x8000BB94U: N64Abi_EsprDispOff(ctx); return 1;
    case 0x8000BBD4U: N64Abi_EsprPosSet(ctx); return 1;
    case 0x8000BBFCU: N64Abi_EsprAlphaSet(ctx); return 1;
    case 0x8000BC48U: N64Abi_EsprAttrSet(ctx); return 1;
    case 0x8000BC88U: N64Abi_EsprAttrReset(ctx); return 1;
    case 0x8000BCC8U: N64Abi_EsprPrioSet(ctx); return 1;
    case 0x8000BD50U:
    case 0x8000BD94U: N64Abi_EsprBankSet(ctx); return 1;
    case 0x8000BDDCU: N64Abi_EsprReset(ctx); return 1;
    case 0x8000BE5CU: N64Abi_EsprScaleSet(ctx); return 1;
    case 0x8000BF00U: N64Abi_EsprZRotSet(ctx); return 1;
    case 0x8000BFECU: N64Abi_InitEspriteSlot(ctx); return 1;
    case 0x800525C8U: N64Abi_HuSprGrpKill(ctx); return 1;
    case 0x8005279CU: N64Abi_HuSprGrpCreate(ctx); return 1;
    case 0x80054904U: N64Abi_HuSprPosSet(ctx); return 1;
    case 0x80054B1CU:
    case 0x80054EE0U: N64Abi_HuSpr3DPosSet(ctx); return 1;
    case 0x80054FF8U: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x80055024U: N64Abi_HuSprMemberSet(ctx); return 1;
    case 0x800550B4U: N64Abi_HuSprSpeedSet(ctx); return 1;
    case 0x800550F4U: N64Abi_HuSprReset(ctx); return 1;
    case 0x80055140U: N64Abi_HuSprBankSet(ctx); return 1;
    case 0x80055194U: N64Abi_HuSprAnimGet(ctx); return 1;
    case 0x800551ACU: N64Abi_HuSprAnimStep(ctx); return 1;
    case 0x800551D8U: N64Abi_HuSprScaleSet(ctx); return 1;
    case 0x80055294U: N64Abi_HuSprPriSet(ctx); return 1;
    case 0x800552DCU: N64Abi_HuSprZRotSet(ctx); return 1;
    case 0x8005532CU: N64Abi_HuSprAttrReset(ctx); return 1;
    case 0x800553A8U: N64Abi_HuSprAttrSet(ctx); return 1;
    case 0x80055420U: N64Abi_HuSprColorSet(ctx); return 1;
    case 0x80055458U: N64Abi_HuSprTPLvlSet(ctx); return 1;
    case 0x80055484U: N64Abi_HuSprColorAlphaSet(ctx); return 1;
    case 0x800554C4U: N64Abi_HuSprParentSet(ctx); return 1;
    case 0x80055520U: N64Abi_HuSprGet(ctx); return 1;
    case 0x800555E8U: ctx->r[2] = 0U; return 1; /* HuSprClipRectSet (out-of-struct guard) */
    case 0x80055810U: N64Abi_HuSprAnimRead(ctx); return 1;

    /* ---- Game Messages, HUD & Wipes ---- */
    case 0x80035C20U: /* GwCommonVarSet(s16 idx, s16 val) */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            n64_wr16(ctx, 0x800CC0CAU + (u32)(idx * 2), ctx->r[5] & 0xFFFFU);
        }
        return 1;
    case 0x80035C6CU: /* GwCommonVarGet(s16 idx) -> u16 */
        {
            s32 idx = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            ctx->r[2] = n64_rd16u(ctx, 0x800CC0CAU + (u32)(idx * 2));
        }
        return 1;
    case 0x80036C4CU: N64Abi_GMesCreate(ctx); return 1;
    case 0x80037030U: N64Abi_GMesStatGet(ctx); return 1;
    case 0x800370D0U: /* GMesSlotTimerSet(s16 slot, s16 val) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            s16 val = (s16)(ctx->r[5] & 0xFFFFU);
            if (val == -1) {
                val = 0x7FFF;
            }
            if (slot >= 0 && slot < 8) {
                n64_wr16(ctx, 0x800CD306U + (u32)slot * 0x74U, (u16)val);
            }
        }
        return 1;
    case 0x80037114U: /* GMesSlotPosSet(s16 slot, f32 x, f32 y) */
        {
            s32 slot = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (slot >= 0 && slot < 8) {
                n64_wr32(ctx, 0x800CD360U + (u32)slot * 0x74U, ctx->r[5]);
                n64_wr32(ctx, 0x800CD364U + (u32)slot * 0x74U, ctx->r[6]);
            }
        }
        return 1;
    case 0x8003F578U: N64Abi_GMesTimerSet(ctx); return 1;
    case 0x8003F5C0U: N64Abi_GMesTimerKill(ctx); return 1;
    case 0x8005F698U: /* Mp3WinQueuePushPair */
        {
            s16 a0 = (s16)(ctx->r[4] & 0xFFFFU);
            s16 a1 = (s16)(ctx->r[5] & 0xFFFFU);
            s16 a2 = (s16)(ctx->r[6] & 0xFFFFU);
            s16 a3 = (s16)(ctx->r[7] & 0xFFFFU);
            u16 tag = (u16)(N64AbiArgStack32(ctx, 4) & 0xFFU);
            mp3_win_queue_push_raw(ctx,
                (a0 == -1) ? -1 : 0, (a1 == -1) ? -1 : 0,
                (a2 == -1) ? -1 : 0, (a3 == -1) ? -1 : 0, tag);
            mp3_win_queue_push_raw(ctx, a0, a1, a2, a3, 1U);
        }
        return 1;
    case 0x8005F744U: /* Mp3WinQueuePush1 */
        mp3_win_queue_push_raw(ctx,
            (s16)(ctx->r[4] & 0xFFFFU), (s16)(ctx->r[5] & 0xFFFFU),
            (s16)(ctx->r[6] & 0xFFFFU), (s16)(ctx->r[7] & 0xFFFFU), 1U);
        return 1;
    case 0x8005F784U: /* Mp3WinQueuePush */
        mp3_win_queue_push_raw(ctx,
            (s16)(ctx->r[4] & 0xFFFFU), (s16)(ctx->r[5] & 0xFFFFU),
            (s16)(ctx->r[6] & 0xFFFFU), (s16)(ctx->r[7] & 0xFFFFU),
            (u16)(N64AbiArgStack32(ctx, 4) & 0xFFFFU));
        return 1;
    case 0x8005F904U: /* Mp3WinQueueClear */
        n64_wr8(ctx, 0x800D1F34U, 0U);
        n64_wr8(ctx, 0x800D6A26U, 0U);
        return 1;
    case 0x80035EB0U: N64Abi_GwFlagCheck(ctx); return 1; /* _CheckFlag (0x0F = Practice Mode) */
    case 0x80037190U: /* GMesClose */
    case 0x80045010U: /* HuFontPreload */
    case 0x800557A0U: /* HuSprClose */
    case 0x8005A6B0U: mp3_win_init(); ctx->r[2] = 0U; return 1; /* HuWinInit */
    case 0x8005A968U: mp3_win_create(ctx); return 1; /* HuWinCreate */
    case 0x8005B43CU: mp3_win_mes_set(ctx); return 1; /* HuWinMesSet */
    case 0x8005B63CU: /* HuWinAttrSet(win, attr, mask) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                if ((ctx->r[5] & 0x40U) != 0U) {
                    HuWinBGTPLvlSet(mp3Wins[wid].mp4_win, 0.0f);
                }
            }
        }
        return 1;
    case 0x8005B6BCU: mp3_win_insert_mes_set(ctx); return 1; /* HuWinInsertMesSet */
    case 0x8005BDFCU: /* HuWinMesSpeedSet(win, speed) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            s16 spd = (s16)(ctx->r[5] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                HuWinMesSpeedSet(mp3Wins[wid].mp4_win, (spd <= 0) ? 0 : (s16)(spd * 6));
            }
        }
        return 1;
    case 0x8005BEE0U: /* HuWinBGTPLvlSet(win, alpha) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            s16 alpha = (s16)(ctx->r[5] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                f32 lvl = (alpha <= 0) ? 0.0f : ((alpha >= 255) ? 1.0f : ((f32)alpha / 255.0f));
                HuWinBGTPLvlSet(mp3Wins[wid].mp4_win, lvl);
            }
        }
        return 1;
    case 0x8005D294U: /* HuWinHomeClear(win) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                HuWinHomeClear(mp3Wins[wid].mp4_win);
            }
        }
        return 1;
    case 0x8005E0C0U: /* HuWinStatGet(win) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                ctx->r[2] = (u32)(s32)HuWinStatGet(mp3Wins[wid].mp4_win);
            } else {
                ctx->r[2] = 0U;
            }
        }
        return 1;
    case 0x8005E1D8U: /* HuWinChoiceGet (0 = first choice) */
        ctx->r[2] = 0U;
        return 1;
    case 0x8005F364U: /* HuWinKill(win) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used) {
                if (mp3Wins[wid].mp4_win >= 0) {
                    HuWinKill(mp3Wins[wid].mp4_win);
                }
                mp3Wins[wid].used = 0U;
                mp3Wins[wid].mp4_win = -1;
            }
        }
        return 1;
    case 0x8005F524U: Mp3WinShutdown(); return 1; /* HuWinAllKill */
    case 0x8005FE54U: /* HuWinActivePadSet */
        ctx->r[2] = 0U;
        return 1;
    case 0x8005FE90U: /* HuWinDispOff(win) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                HuWinDispOff(mp3Wins[wid].mp4_win);
            }
        }
        return 1;
    case 0x8005FFA8U: /* HuWinDispOn(win) */
        {
            s32 wid = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (wid >= 0 && wid < MP3_WIN_MAX && mp3Wins[wid].used && mp3Wins[wid].mp4_win >= 0) {
                HuWinDispOn(mp3Wins[wid].mp4_win);
            }
        }
        return 1;
    case 0x80060880U: /* HuWinAuxCreate */
    case 0x80060C14U: /* HuWinAuxB */
    case 0x80060EA8U: /* HuWinAuxC */
    case 0x800610E0U: /* HuWinAuxD */
    case 0x80061100U: /* HuWinAuxE */
        ctx->r[2] = 0U;
        return 1;
    case 0x80061FE8U: N64Abi_WipeCreateIn(ctx); return 1;
    case 0x80062050U: N64Abi_WipeCreateOut(ctx); return 1;
    case 0x800620BCU: N64Abi_WipeStatGet(ctx); return 1;
    case 0x800620C8U: N64Abi_WipeColorSet(ctx); return 1;

    /* ---- Audio ---- */
    case 0x80045ED0U: N64Abi_VoicePlay(ctx); return 1;
    case 0x80045F1CU: N64Abi_PlayerCheer(ctx); return 1;
    case 0x8004A520U: N64Abi_SeqPlay(ctx); return 1;
    case 0x8004A670U: N64Abi_SeqPause(ctx); return 1;
    case 0x8004A72CU: N64Abi_SeqResume(ctx); return 1;
    case 0x8004A950U: N64Abi_SeqStop(ctx); return 1;
    case 0x8004A994U: N64Abi_SeqFadeOut(ctx); return 1;
    case 0x8004AA88U: N64Abi_FXPlay(ctx); return 1;
    case 0x8004AAD0U: N64Abi_FXVolSet(ctx); return 1;
    case 0x8004AB0CU: N64Abi_FXAllFadeOut(ctx); return 1;
    case 0x8004ABE8U: N64Abi_FXPitchSet(ctx); return 1;
    case 0x8004AC10U: N64Abi_CharFXPlay(ctx); return 1;
    case 0x8004AC5CU:
    case 0x8004AC98U: N64Abi_FXPlayerPlay(ctx); return 1;
    case 0x8004ACE0U: N64Abi_CharFXPlayerPlay(ctx); return 1;
    case 0x8004AD50U: N64Abi_FXStop(ctx); return 1;
    case 0x8004AD70U: N64Abi_FXAllStop(ctx); return 1;
    case 0x8004AD8CU: N64Abi_FXStopBySfxId(ctx); return 1; /* FXStopBySfxId */
    case 0x8004AE00U:
    case 0x8004AEF0U: N64Abi_FXFadeOut(ctx); return 1;

    /* ---- Data & Memory ---- */
    case 0x80009C10U: N64Abi_DataRead(ctx); return 1;
    case 0x80009E6CU:
    case 0x80035888U: N64Abi_DataFree(ctx); return 1;
    case 0x800199F8U: N64Abi_MemAlloc(ctx); return 1;
    case 0x80019A14U: N64Abi_MemAllocTag(ctx); return 1;
    case 0x80019A98U: N64Abi_MemFree(ctx); return 1;
    case 0x80021BE0U: N64Abi_SpatialGridAlloc(ctx); return 1; /* HuMemAllocPtrTable */

    /* ---- Math, Matrix, Libc & OS ---- */
    case 0x8000B16CU: N64Abi_rand8(ctx); return 1;
    case 0x800202A8U: N64Abi_AngleWrap360(ctx); return 1;
    case 0x800202FCU: N64Abi_VecNormalize(ctx); return 1;
    case 0x8002038CU: N64Abi_CalcTriNormalS16(ctx); return 1;
    case 0x8002048CU: N64Abi_EdgeCrossXZ(ctx); return 1;
    case 0x800204F4U: N64Abi_CalcTriPlaneY(ctx); return 1;
    case 0x80021550U: N64Abi_PointInTriXZ(ctx); return 1;
    case 0x8002367CU: N64Abi_MtxCopyF(ctx); return 1;
    case 0x800792D0U: N64Abi_osVirtualToPhysical(ctx); return 1;
    case 0x80079480U: N64Abi_guLookAtF(ctx); return 1;
    case 0x8007B970U: N64Abi_bcopy(ctx); return 1;
    case 0x8007BC90U: N64Abi_bzero(ctx); return 1;
    case 0x8007BD94U: N64Abi_memcpy(ctx); return 1;
    case 0x8007BDC0U: N64Abi_sprintf(ctx); return 1;
    case 0x8007BE80U: N64Abi_osSyncPrintf(ctx); return 1;
    case 0x8007DC60U: ctx->r[2] = 0U; return 1; /* osViBlack */
    case 0x8007DCC0U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x8007DD20U: N64Abi_guMtxF2L(ctx); return 1;
    case 0x8007DDA0U: N64Abi_guMtxL2F(ctx); return 1;
    case 0x8007DE20U: N64Abi_guMtxCatF(ctx); return 1;
    case 0x8007DFE0U: N64Abi_guTranslateF(ctx); return 1;
    case 0x8007E040U: N64Abi_guMtxCatL(ctx); return 1;
    case 0x80081240U:
    case 0x800880E0U: N64Abi_sqrtf(ctx); return 1;
    case 0x800878E8U: N64Abi_fmod(ctx); return 1;
    case 0x80087A40U: N64Abi_memset(ctx); return 1;
    case 0x80088800U: N64Abi_guTranslateF(ctx); return 1;
    case 0x80088850U: N64Abi_guTranslate(ctx); return 1;
    case 0x80088910U: N64Abi_guRotateRPYF(ctx); return 1;
    case 0x80089A70U: N64Abi_VecAdd(ctx); return 1;
    case 0x80089AB0U: N64Abi_VecSub(ctx); return 1;
    case 0x80089DB0U: N64Abi_VecDot(ctx); return 1;
    case 0x8008A070U: N64Abi_guMtxIdentF(ctx); return 1;
    case 0x8008A120U: N64Abi_MtxRotXF(ctx); return 1;
    case 0x8008A2A0U: N64Abi_MtxRotYF(ctx); return 1;
    case 0x8008E108U: N64Abi_atan2df(ctx); return 1;
    case 0x8008E3F0U: N64Abi_cosdf(ctx); return 1;
    case 0x8008EA20U: N64Abi_logf(ctx); return 1;
    case 0x8008EF20U: N64Abi_sindf(ctx); return 1;

    /* ---- Shared Minigame Helper Overlay (ovl_82 @ 0x800D6B70..0x800EC5E0) ---- */
    case 0x800DD530U: mp3_player_wall_col(ctx); return 1; /* Mp3PlayerWallCol */
    case 0x800DDD94U: mp3_player_tick(ctx); return 1;
    case 0x800DFCDCU: mp3_player_wind_add(ctx); return 1;
    case 0x800E12ECU: mp3_player_work_set(ctx, 0x04U); return 1;
    case 0x800E1304U: mp3_player_work_set(ctx, 0x08U); return 1;
    case 0x800E1310U: mp3_player_work_set(ctx, 0x0CU); return 1;
    case 0x800E131CU: mp3_player_work_set(ctx, 0x10U); return 1;
    case 0x800E1328U: mp3_player_work_set(ctx, 0x48U); return 1;
    case 0x800E1334U: mp3_player_work_set(ctx, 0x18U); return 1;
    case 0x800E1340U: mp3_player_work_set(ctx, 0x1CU); return 1;
    case 0x800E134CU: mp3_player_work_set(ctx, 0x68U); return 1;
    case 0x800E1358U: mp3_player_work_set(ctx, 0x6CU); return 1;
    case 0x800E1364U: mp3_player_work_set(ctx, 0x70U); return 1;
    case 0x800E1370U: /* Mp3PlayerColFlagSet(obj, u8 bits, f32 param14) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
            if (wp != 0U) {
                u32 bits = ctx->r[5] & 0xFFU;
                n64_wr16(ctx, wp + 0x06U, n64_rd16u(ctx, wp + 0x06U) | bits);
                if ((bits & 2U) != 0U) {
                    n64_wr32(ctx, wp + 0x14U, ctx->r[6]);
                }
            }
        }
        return 1;
    case 0x800E139CU: mp3_player_bounds_set_08(ctx); return 1;
    case 0x800E13CCU: mp3_player_bounds_set_10(ctx); return 1;
    case 0x800E1404U: mp3_player_bounds_set_20(ctx); return 1;
    case 0x800E1420U: mp3_player_bounds_set_40(ctx); return 1;
    case 0x800E1440U: mp3_player_flag_or_u16(ctx, 0x0080U); return 1;
    case 0x800E1454U: mp3_player_flag_or_u16(ctx, 0x0100U); return 1;
    case 0x800E1468U: mp3_player_flag_or_200(ctx); return 1;
    case 0x800E147CU: mp3_player_flag_or_400(ctx); return 1;
    case 0x800E1490U: n64_wr8(ctx, 0x800EB734U, ctx->r[4] & 0xFFU); return 1;
    case 0x800E149CU: N64Abi_PlayerFlagSet(ctx); return 1;
    case 0x800E17D4U: N64Abi_omSetTra(ctx); return 1;
    case 0x800E17F4U: N64Abi_omSetSca(ctx); return 1;
    case 0x800E1804U: N64Abi_PlayerLibInit(ctx); return 1;
    case 0x800E18D8U: /* Mp3PlayerStageInit: called after stage bounds are set; do not wipe stage/player tables */
        ctx->r[2] = 0U;
        return 1;
    case 0x800E1840U: /* Mp3PlayerResetWorkParam */
        n64_wr32(ctx, 0x800EBE24U, n64_rd32(ctx, 0x800EB730U));
        return 1;
    case 0x800E19F0U: n64_wr8(ctx, 0x800EB739U, ctx->r[4] & 0xFFU); return 1; /* Mp3PlayerLibModeSet */
    case 0x800E19FCU: mp3_player_sfx_trigger(ctx); return 1;
    case 0x800E1BA8U: N64Abi_PlayerCreate(ctx); return 1;
    case 0x800E2250U: mp3_player_stick_filter(ctx); return 1;
    case 0x800E2308U: N64Abi_StickClamp60(ctx); return 1;
    case 0x800E23E0U: mp3_player_stick_avg_reset(ctx); return 1;
    case 0x800E28BCU: mp3_player_col_mtx_build(ctx); return 1; /* Mp3PlayerColMtxBuild */
    case 0x800E2B58U: N64Abi_MtxMulVec3x3InPlace(ctx); return 1;
    case 0x800E2BD4U: N64Abi_MtxMulPointInPlace(ctx); return 1;
    case 0x800E2C68U: N64Abi_MtxMulPointYInPlace(ctx); return 1;
    case 0x800E2ED4U: N64Abi_Vec2NormDot(ctx); return 1;
    case 0x800E3568U: mp3_player_cb_set(ctx); return 1;
    case 0x800E3584U: N64Abi_MotionTimeGet(ctx); return 1;
    case 0x800E3628U: ctx->r[2] = 0U; return 1; /* Mp3ShadowProjectPlane */
    case 0x800E4A90U: mp3_player_status_get(ctx); return 1;
    case 0x800E4C88U: N64Abi_PlayerEffectSpawn(ctx); return 1; /* Mp3PlayerEffectSpawn */
    case 0x800E4E30U: N64Abi_PlayerUpdate(ctx); return 1;
    case 0x800E561CU: /* Mp3PlayerStatusOr(obj, u16 bits) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
            if (wp != 0U) {
                n64_wr16(ctx, wp + 0x50U, n64_rd16u(ctx, wp + 0x50U) | (ctx->r[5] & 0xFFFFU));
                n64_wr16(ctx, wp + 0xA8U, 0U);
            }
        }
        return 1;
    case 0x800E5664U: /* Mp3PlayerMotIdCheck(obj, u16 id) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
            ctx->r[2] = (wp != 0U && n64_rd16u(ctx, wp + 0xDAU) == (ctx->r[5] & 0xFFFFU)) ? 1U : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x800E567CU: /* Mp3PlayerMotIdCheckWork(work, u16 id) */
        ctx->r[2] = (ctx->r[4] != 0U && n64_rd16u(ctx, ctx->r[4] + 0xDAU) == (ctx->r[5] & 0xFFFFU)) ? 1U : 0U;
        return 1;
    case 0x800E5690U:
    case 0x800E5798U: N64Abi_PlayerMotionSet(ctx); return 1;
    case 0x800E5978U:
    case 0x800E5A00U: N64Abi_PlayerMotionRegister(ctx); return 1;
    case 0x800E5EA0U: N64Abi_MgFlowInit(ctx); return 1;
    case 0x800E6E4CU: mp3_mgflow_wr16(ctx, 0x1CU); return 1;
    case 0x800E6E5CU: mp3_mgflow_wr16(ctx, 0x1EU); return 1;
    case 0x800E6E6CU: mp3_mgflow_wr16(ctx, 0x24U); return 1;
    case 0x800E6E7CU: mp3_mgflow_wr8(ctx, 0x01U); return 1;
    case 0x800E6E8CU: N64Abi_MgFlowStateGet(ctx); return 1;
    case 0x800E6E9CU: N64Abi_MgFlowTimerGet(ctx); return 1;
    case 0x800E6F0CU: N64Abi_MgFlowStateSet(ctx); return 1;
    case 0x800E6F1CU: N64Abi_MgFlowNext(ctx); return 1;
    case 0x800E6F34U: N64Abi_MgFlowResultDelaySet(ctx); return 1;
    case 0x800E6F40U: N64Abi_MgFlowMain(ctx); return 1;
    case 0x800E9F40U: /* ovl_82 HUD gauge pos set(idx, x, y, mode) */
        mp3_gauge_pos_set_raw(ctx, (s16)(ctx->r[4] & 0xFFFFU),
            (s16)(ctx->r[5] & 0xFFFFU), (s16)(ctx->r[6] & 0xFFFFU),
            (s16)(ctx->r[7] & 0xFFFFU));
        return 1;

    /* ---- Pass 4: Remaining 57 ROM-Verified MP3 Syscalls ---- */
    case 0x8000BEACU: N64Abi_EsprColorSet(ctx); return 1;
    case 0x8000CFD8U: /* EnvParticleParam14Set(s16 mdl, s16 val) */
        {
            s32 mdl = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 hmf_tbl = n64_rd32(ctx, 0x800D03F8U);
            if (hmf_tbl != 0U && mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                u32 ptr = n64_rd32(ctx, hmf_tbl + (u32)mdl * N64_HMF_STRIDE + 0xBCU);
                if (ptr != 0U) {
                    mp3_wr_f32(ctx, ptr + 0x14U, (f32)(s16)(ctx->r[5] & 0xFFFFU));
                }
            }
        }
        return 1;
    case 0x80012888U: /* CamParamSetA0A4(s16 cam, u32 a1, u32 a2) */
        {
            s32 cam = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 ctbl = n64_rd32(ctx, 0x800A0550U);
            if (ctbl != 0U && cam >= 0 && cam < N64_CAM_MAX) {
                n64_wr32(ctx, ctbl + (u32)cam * 0x230U + 0xA0U, ctx->r[5]);
                n64_wr32(ctx, ctbl + (u32)cam * 0x230U + 0xA4U, ctx->r[6]);
            }
        }
        return 1;
    case 0x80018ACCU: N64Abi_SplineEvalF(ctx); return 1;
    case 0x8001C114U: N64Abi_ModelPosGet(ctx); return 1;
    case 0x8001F304U: /* Hu3DMotionSetRaw(s16 mdl, u8 mot) */
    case 0x8001F974U: /* Hu3DMotionSetCopyFlag(s16 mdl, s16 mot) */
        N64Abi_MotionSet(ctx);
        return 1;
    case 0x80035BD8U: /* GwFlagCheck(s16 flag) */
        {
            s32 f = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            if (f < 0) {
                f = (s32)n64_rd8s(ctx, 0x800CD068U) - 1;
            }
            if (f >= 0 && f < 512) {
                u32 b = n64_rd8u(ctx, 0x800CC0DEU + (u32)(f >> 3));
                ctx->r[2] = (b & (1U << (f & 7))) ? 1U : 0U;
            } else {
                ctx->r[2] = 0U;
            }
        }
        return 1;
    case 0x800365E8U: /* HuDataFreeNullSafe(void *ptr) */
        if (ctx->r[4] != 0U) {
            N64Abi_DataFree(ctx);
        }
        return 1;
    case 0x80045EF4U: N64Abi_VoicePlay(ctx); return 1;
    case 0x800465A8U: /* AudioParam3Set(u32 unused, u32 a1, u32 a2, u32 a3) */
        n64_wr32(ctx, 0x800B23A0U, ctx->r[5]);
        n64_wr32(ctx, 0x800B23A4U, ctx->r[6]);
        n64_wr32(ctx, 0x800B23A8U, ctx->r[7]);
        return 1;
    case 0x80047CDCU: N64Abi_omAddObjToGroup(ctx); return 1;
    case 0x8004A5C4U: /* HuAudSubSeqPlay(s16 seq) */
        if ((s16)(ctx->r[4] & 0xFFFFU) == 0) {
            ctx->r[2] = 0xFFFFFFFFU;
        } else {
            N64Abi_SeqPlay(ctx);
            n64_wr16(ctx, 0x800D037EU, 0U);
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x8004A7C4U: N64Abi_SeqFadeOut(ctx); return 1;
    case 0x80055588U: N64Abi_HuSprClipOriginSet(ctx); return 1;
    case 0x800555B8U: N64Abi_HuSprClipSizeSet(ctx); return 1;
    case 0x8005B5ECU: N64Abi_strlen(ctx); return 1;
    case 0x80060394U: /* HuWinMesSizeCalc(cnt, s16 *outWH, ...) */
        n64_wr16(ctx, 0x800D5206U, 0U);
        n64_wr16(ctx, 0x800D5208U, 0U);
        n64_wr16(ctx, 0x800D520AU, 0U);
        n64_wr16(ctx, 0x800D5540U, 12U);
        if (ctx->r[5] != 0U) {
            n64_wr16(ctx, ctx->r[5] + 0U, 160U);
            n64_wr16(ctx, ctx->r[5] + 2U, 32U);
        }
        ctx->r[2] = 0U;
        return 1;
    case 0x8006022CU: /* HuWinMesMeasure */
        n64_wr16(ctx, 0x800CD2A4U, 0U);
        ctx->r[2] = 0U;
        return 1;
    case 0x80079330U: N64Abi_cosf(ctx); return 1;
    case 0x80079800U: N64Abi_guLookAt(ctx); return 1;
    case 0x8007B530U: N64Abi_sinf(ctx); return 1;
    case 0x80088700U: N64Abi_guScaleF(ctx); return 1;
    case 0x8008EC30U: N64Abi_sind(ctx); return 1;
    case 0x800D861CU: /* ColWorkSlotSet(void *w, s32 idx, u32 val) */
        if (ctx->r[4] != 0U && (s32)ctx->r[5] >= 0 && (s32)ctx->r[5] < 9) {
            n64_wr32(ctx, ctx->r[4] + ctx->r[5] * 4U + 0x84U, ctx->r[6]);
        }
        return 1;
    case 0x800D8818U: mp3_ray_plane_intersect_tri(ctx); return 1;
    case 0x800DC7D8U: mp3_player_col_push(ctx); return 1;
    case 0x800E4A80U: /* Mp3PlayerMotIdGet(omObjData *obj) */
        if (ctx->r[4] != 0U) {
            u32 wp = n64_rd32(ctx, ctx->r[4] + 0x5CU);
            ctx->r[2] = (wp != 0U) ? (n64_rd16u(ctx, wp + 0xDAU) & 0x3FFFU) : 0U;
        } else {
            ctx->r[2] = 0U;
        }
        return 1;
    case 0x800E4BA4U: mp3_model_hide_if_mot_ended(ctx); return 1;
    case 0x800E5138U: mp3_player_squish_tick(ctx); return 1;
    case 0x800E58F8U: mp3_player_mot_swap(ctx); return 1;
    case 0x800E905CU: mp3_story_rank_calc(ctx); return 1;

    /* Round 20A ROM-verified gameplay, HUD gauge, motion, and GMes upgrades */
    case 0x80014794U: /* Hu3DAnimAlphaByteSet(s16 id, u8 alpha) */
        {
            s32 id = (s32)(s16)(ctx->r[4] & 0xFFFFU);
            u32 alpha = ctx->r[5] & 0xFFU;
            u32 tbl = n64_rd32(ctx, 0x800CBB60U);
            if (id >= 0 && id < 64 && tbl != 0U) {
                u32 e = tbl + (u32)id * 36U;
                s16 mdl = (s16)n64_rd16s(ctx, e + 0U);
                n64_wr8(ctx, e + 0x12U, alpha);
                if (mdl >= 0 && mdl < N64_ABI_HMF_MAX) {
                    u32 saved_r4 = ctx->r[4];
                    u32 saved_r5 = ctx->r[5];
                    u32 saved_r6 = ctx->r[6];
                    ctx->r[4] = (u32)(s32)mdl;
                    ctx->r[5] = 0x10000U;
                    ctx->r[6] = (alpha != 0xFFU) ? 0x10000U : 0U;
                    N64Abi_ModelAttrSet(ctx);
                    ctx->r[4] = saved_r4;
                    ctx->r[5] = saved_r5;
                    ctx->r[6] = saved_r6;
                }
            }
        }
        return 1;
    case 0x8002D4B8U: N64Abi_Hu3DMotionKill(ctx); return 1; /* Hu3DMotionKill */
    case 0x80037258U: mp3_gmes_close_all(ctx); return 1; /* GMesCloseAll */
    case 0x800E1594U: N64Abi_PlayerAnimAttach(ctx); return 1; /* Mp3PlayerAnimAttach */
    case 0x800E9C20U: mp3_gauge_init(ctx); return 1; /* ovl_82 HUD gauge bar init */
    case 0x800EA178U: /* ovl_82 HUD gauge bar val set(s16 idx, f32 val) */
        {
            N64F32Bits bv;
            bv.u = ctx->r[5];
            mp3_gauge_val_set_raw(ctx, (s16)(ctx->r[4] & 0xFFFFU), bv.s);
        }
        return 1;
    case 0x800EA2A8U: /* ovl_82 HUD gauge bar update(s16 idx) */
        mp3_gauge_update_raw(ctx, (s16)(ctx->r[4] & 0xFFFFU));
        return 1;
    case 0x8001ED54U: N64Abi_ModelFlipWinding(ctx); return 1; /* Hu3DModelFlipWinding */
    case 0x800364DCU: mp3_mes_read(ctx); return 1; /* HuMesRead */

    /* Pass 4 ROM-verified safe no-ops (VTX morph/deform, low-level Mus/Gfx, particle/win) */
    case 0x80007D2CU: /* MusChanVolSet */
    case 0x8000CBA0U: /* EnvParticleCreate */
    case 0x8000CD74U: /* EnvParticleEmit */
    case 0x80019668U: /* HmfLightApplyToGfx */
    case 0x8001CAA4U: /* Hu3DModelVtxMorph */
    case 0x8001CF1CU: /* Hu3DModelSubObjVtxMorph */
    case 0x8001D558U: /* Hu3DModelVtxDeform */
    case 0x8001EFECU: /* Hu3DModelBBoxCompute */
    case 0x80024DF0U: /* Hu3DSubObjQueueDraw */
    case 0x8002FDCCU: /* Hu3DMotSubObjTrackSet2 */
    case 0x800332D4U: /* Hu3DTexAnimSpeedSet */
    case 0x80033910U: /* Hu3DModelMatFlagSet80 */
    case 0x800461B4U: /* CharFaceSwap5 */
    case 0x8005FBF8U: /* HuWinColorSet */
    case 0x80060144U: /* HuWinNoop (literal jr $ra; nop in ROM) */
        ctx->r[2] = 0U;
        return 1;

    default:
        return 0;
    }
}
