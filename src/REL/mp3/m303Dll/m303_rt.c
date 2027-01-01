/* Auto-generated N64 overlay runtime glue for MP3 ovl 3 (m303: Spotlight Swim) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m303_files.inc"

extern int m303_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m303_data_img[1584];

static N64RecompCtx m303_mem;
static N64CpuCtx m303_cpu;

/* Foreground 160x120 GX IA4 spotlight darkness overlay (renders post-3D, behind HUD) */
static u8 m303_spot_tex[160 * 120] ATTRIBUTE_ALIGN(32);
static ANIMBMP m303_spot_bmp;
static ANIMLAYER m303_spot_layer;
static ANIMPAT m303_spot_pat;
static ANIMFRAME m303_spot_frame;
static ANIMBANK m303_spot_bank;
static ANIMDATA m303_spot_anim;
static s16 m303_spot_grp = HUSPR_GRP_NONE;
static s16 m303_spot_spr = HUSPR_NONE;
static f32 m303_dive_y;

static f32 m303_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m303_spot_init(void)
{
    if (m303_spot_grp != HUSPR_GRP_NONE) {
        return;
    }
    memset(m303_spot_tex, 0, sizeof(m303_spot_tex));
    DCFlushRange(m303_spot_tex, sizeof(m303_spot_tex));

    m303_spot_bmp.pixSize = 8;
    m303_spot_bmp.dataFmt = ANIM_BMP_IA4;
    m303_spot_bmp.palNum = 0;
    m303_spot_bmp.sizeX = 160;
    m303_spot_bmp.sizeY = 120;
    m303_spot_bmp.dataSize = sizeof(m303_spot_tex);
    m303_spot_bmp.palData = NULL;
    m303_spot_bmp.data = m303_spot_tex;

    m303_spot_layer.alpha = 255;
    m303_spot_layer.flip = 0;
    m303_spot_layer.bmpNo = 0;
    m303_spot_layer.startX = 0;
    m303_spot_layer.startY = 0;
    m303_spot_layer.sizeX = 160;
    m303_spot_layer.sizeY = 120;
    m303_spot_layer.shiftX = 0;
    m303_spot_layer.shiftY = 0;
    m303_spot_layer.vtx[0] = -80; m303_spot_layer.vtx[1] = -60;
    m303_spot_layer.vtx[2] =  80; m303_spot_layer.vtx[3] = -60;
    m303_spot_layer.vtx[4] =  80; m303_spot_layer.vtx[5] =  60;
    m303_spot_layer.vtx[6] = -80; m303_spot_layer.vtx[7] =  60;

    m303_spot_pat.layerNum = 1;
    m303_spot_pat.centerX = 80;
    m303_spot_pat.centerY = 60;
    m303_spot_pat.sizeX = 160;
    m303_spot_pat.sizeY = 120;
    m303_spot_pat.layer = &m303_spot_layer;

    m303_spot_frame.pat = 0;
    m303_spot_frame.time = 100;
    m303_spot_frame.shiftX = 0;
    m303_spot_frame.shiftY = 0;
    m303_spot_frame.flip = 0;
    m303_spot_frame.pad = 0;

    m303_spot_bank.timeNum = 1;
    m303_spot_bank.unk = 0;
    m303_spot_bank.frame = &m303_spot_frame;

    m303_spot_anim.bankNum = 1;
    m303_spot_anim.patNum = 1;
    m303_spot_anim.bmpNum = 1;
    m303_spot_anim.useNum = 0;
    m303_spot_anim.bank = &m303_spot_bank;
    m303_spot_anim.pat = &m303_spot_pat;
    m303_spot_anim.bmp = &m303_spot_bmp;

    m303_spot_grp = HuSprGrpCreate(1);
    if (m303_spot_grp != HUSPR_GRP_NONE) {
        m303_spot_spr = HuSprCreate(&m303_spot_anim, 60, 0);
        if (m303_spot_spr != HUSPR_NONE) {
            HuSprGrpMemberSet(m303_spot_grp, 0, m303_spot_spr);
            HuSprPosSet(m303_spot_grp, 0, 288.0f, 240.0f);
            HuSprScaleSet(m303_spot_grp, 0, 3.65f, 4.05f);
            HuSprAttrSet(m303_spot_grp, 0, HUSPR_ATTR_LINEAR | HUSPR_ATTR_NOANIM);
        }
    }
}

/* Convert N64 160x120 RGBA32 lightmap in RAM into foreground GX IA4 mask */
void m303_update_spotlight(N64CpuCtx *ctx)
{
    u32 buf_idx;
    u32 buf_va;
    const u8 *src;
    u8 *dst;
    s32 ty, tx, py, px;

    m303_spot_init();
    if (m303_spot_grp == HUSPR_GRP_NONE || m303_spot_spr == HUSPR_NONE) {
        return;
    }
    buf_idx = n64_rd32(ctx, 0x8010D2F0U) & 1U;
    buf_va = n64_rd32(ctx, 0x8010D2F8U + buf_idx * 4U);
    if (buf_va == 0U) {
        return;
    }
    src = (const u8 *)N64RecompTryPtr(&m303_mem, buf_va);
    if (src == NULL) {
        return;
    }
    dst = m303_spot_tex;
    /* GX_TF_IA4 tiles are 8x4 pixels, each byte = (alpha4 << 4) | intensity4 */
    for (ty = 0; ty < 120; ty += 4) {
        for (tx = 0; tx < 160; tx += 8) {
            for (py = 0; py < 4; py++) {
                const u8 *row = src + ((ty + py) * 160 + tx) * 4;
                for (px = 0; px < 8; px++) {
                    u8 r = row[px * 4 + 0];
                    u8 g = row[px * 4 + 1];
                    u8 b = row[px * 4 + 2];
                    u8 a = row[px * 4 + 3];
                    u32 lum = ((u32)r + (u32)g + (u32)b) / 3U;
                    *dst++ = (u8)((a & 0xF0U) | ((lum >> 4) & 0x0FU));
                }
            }
        }
    }
    DCFlushRange(m303_spot_tex, sizeof(m303_spot_tex));
}

/* Smoothly submerge solo swimmer beneath water surface while diving */
void m303_update_swimmer_dive(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 mdl_va;
    s16 hmf_id;
    s16 mp4_mdl;
    s8 dive_state;
    f32 target_y;
    f32 px, py, pz;

    if (obj_vaddr == 0U) {
        return;
    }
    dive_state = (s8)n64_rd8s(ctx, 0x8010D32CU);
    target_y = (dive_state == 1) ? -95.0f : 0.0f;
    m303_dive_y += (target_y - m303_dive_y) * 0.25f;
    if (m303_dive_y > -0.5f && target_y == 0.0f) {
        m303_dive_y = 0.0f;
    }
    st = N64AbiStateGet();
    if (st == NULL) {
        return;
    }
    mdl_va = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_va == 0U) {
        return;
    }
    hmf_id = (s16)n64_rd16s(ctx, mdl_va);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    px = m303_rd_f32(ctx, obj_vaddr + 0x18U);
    py = m303_rd_f32(ctx, obj_vaddr + 0x1CU);
    pz = m303_rd_f32(ctx, obj_vaddr + 0x20U);
    Hu3DModelPosSet(mp4_mdl, px, py + m303_dive_y, pz);
}

static int m303_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m303_spot_grp = HUSPR_GRP_NONE;
        m303_spot_spr = HUSPR_NONE;
        m303_dive_y = 0.0f;
    }
    return m303_dispatch(ctx, addr);
}

static const N64OvlDesc m303_desc = {
    N64_GAME_MP3,
    3,
    303,
    DATADIR_M303_N64,
    m303_data_nums,
    M303_DATA_COUNT,
    0x801059A0U,
    0x8010CCC0U,
    0x8010CCC0U,
    0x8010D2F0U,
    0x8010D2F0U,
    0x8010EE70U,
    0x801059A0U,
    m303_data_img,
    1584U,
    m303_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m303_desc.data_dir, m303_desc.data_nums, m303_desc.data_count);
    if (N64RecompInit(&m303_mem, &m303_cpu, &m303_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m303_desc.game, m303_desc.ovl_id, N64_ABI_KIND_1V3, m303_desc.entry_addr);
}
