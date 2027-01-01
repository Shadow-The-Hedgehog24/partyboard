/* Auto-generated N64 overlay runtime glue for MP3 ovl 52 (m352: Bowser Toss) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m352_files.inc"

extern int m352_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m352_data_img[2560];

static N64RecompCtx m352_mem;
static N64CpuCtx m352_cpu;

/* Static child-pointer pools for reparenting HMF-to-HSF flattened backdrop nodes */
static HSFOBJECT *m352_0001_p7_ch[8];
static HSFOBJECT *m352_0001_p24_ch[6];
static HSFOBJECT *m352_0004_p3_ch[8];
static HSFOBJECT *m352_0004_p13_ch[6];

static f32 m352_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m352_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

static void m352_reparent_list(HSFDATA *hsf, s32 par_idx, const s32 *child_idxs, s32 count,
    HSFOBJECT **buf, s32 cap)
{
    HSFOBJECT *root;
    HSFOBJECT *par;
    u32 i;
    u32 dst;
    u32 pc;
    s32 ci;

    if (hsf == NULL || hsf->object == NULL || par_idx < 0 || par_idx >= hsf->objectNum) {
        return;
    }
    root = &hsf->object[0];
    par = &hsf->object[par_idx];
    pc = 0U;
    for (i = 0U; i < par->mesh.childrenCount && (s32)pc < cap; i++) {
        buf[pc++] = par->mesh.children[i];
    }
    for (ci = 0; ci < count; ci++) {
        s32 idx = child_idxs[ci];
        HSFOBJECT *ch;
        if (idx < 0 || idx >= hsf->objectNum) {
            continue;
        }
        ch = &hsf->object[idx];
        if (ch->mesh.parent != root) {
            continue;
        }
        dst = 0U;
        for (i = 0U; i < root->mesh.childrenCount; i++) {
            if (root->mesh.children[i] != ch) {
                root->mesh.children[dst++] = root->mesh.children[i];
            }
        }
        root->mesh.childrenCount = dst;
        if ((s32)pc < cap) {
            buf[pc++] = ch;
            ch->mesh.parent = par;
        }
    }
    par->mesh.children = buf;
    par->mesh.childrenCount = pc;
}

/* Fix #1: Reparent HMF-to-HSF flattened background billboards in 0x00550001 and 0x00550004
 * so they inherit their parent's 90-deg X rotation and stand upright instead of lying flat. */
void m352_model_load_stage(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 data_id;
    s16 hmf_id;
    s16 mp4_mdl;
    HSFDATA *hsf;

    data_id = ctx->r[4];
    n64_call_sys(ctx, 0x8000B108U);
    hmf_id = (s16)(ctx->r[2] & 0xFFFFU);
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    if (data_id == 0x00550001U && hsf->objectNum == 28) {
        static const s32 p7_ch[3] = { 10, 13, 15 };
        static const s32 p24_ch[2] = { 26, 27 };
        m352_reparent_list(hsf, 7, p7_ch, 3, m352_0001_p7_ch, 8);
        m352_reparent_list(hsf, 24, p24_ch, 2, m352_0001_p24_ch, 6);
    } else if (data_id == 0x00550004U && hsf->objectNum == 16) {
        static const s32 p3_ch[2] = { 7, 9 };
        static const s32 p13_ch[1] = { 15 };
        m352_reparent_list(hsf, 3, p3_ch, 2, m352_0004_p3_ch, 8);
        m352_reparent_list(hsf, 13, p13_ch, 1, m352_0004_p13_ch, 6);
    }
}

/* Fix #2: Replace 0x800CCF58 (NULL HmfMotData) + fn_8010D9E0/fn_8010DDC4 in fn_8010858C.
 * Allocates a full 30-frame (1920-byte) item_hook matrix table at bowser->0x60 so fn_80109E4C
 * never reads OOB heap memory (eliminating unmapped addr errors, NaN softlock, and 1-frame flash).
 * Frames 10..23 smoothly pitch Bowser upward from 0 to 75 degrees so launch origin and visual
 * aim angle match the stick tilt. */
void m352_build_hook_table(N64CpuCtx *ctx)
{
    N64AbiState *st;
    u32 bowser_vaddr;
    u32 hmf_vaddr;
    u32 tbl_vaddr;
    s32 f;

    bowser_vaddr = ctx->r[20];
    hmf_vaddr = ctx->r[16];
    n64_wr8(ctx, hmf_vaddr + 0x02U, (u8)(ctx->r[18] & 0xFFU));
    n64_wr8(ctx, hmf_vaddr + 0x06U, (u8)(ctx->r[19] & 0xFFU));
    n64_wr32(ctx, bowser_vaddr + 0x5CU, 0U);

    st = N64AbiStateGet();
    if (st == NULL || st->mem == NULL) {
        n64_wr32(ctx, bowser_vaddr + 0x60U, 0U);
        return;
    }
    tbl_vaddr = N64HeapAlloc(st->mem, 30U * 64U, 0x484F4F4BU);
    n64_wr32(ctx, bowser_vaddr + 0x60U, tbl_vaddr);
    if (tbl_vaddr == 0U) {
        return;
    }
    for (f = 0; f < 30; f++) {
        u32 m = tbl_vaddr + (u32)f * 64U;
        f32 t = ((f32)f - 10.0f) / 13.0f;
        f32 ang;
        f32 s;
        f32 c;
        s32 k;

        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        ang = t * 75.0f;
        s = N64Sind(ang);
        c = N64Cosd(ang);
        for (k = 0; k < 16; k++) {
            m352_wr_f32(ctx, m + (u32)k * 4U, 0.0f);
        }
        /* Row-vector 4x4: local +Z pitches UP by ang; hand anchor at (0, 55, 40) */
        m352_wr_f32(ctx, m + 0x00U, 1.0f);
        m352_wr_f32(ctx, m + 0x14U, c);
        m352_wr_f32(ctx, m + 0x18U, -s);
        m352_wr_f32(ctx, m + 0x24U, s);
        m352_wr_f32(ctx, m + 0x28U, c);
        m352_wr_f32(ctx, m + 0x30U, 0.0f);
        m352_wr_f32(ctx, m + 0x34U, 55.0f);
        m352_wr_f32(ctx, m + 0x38U, 40.0f);
        m352_wr_f32(ctx, m + 0x3CU, 1.0f);
    }
}

/* Fix #3: Position held Bowser directly from the spin/aim world transform so the player
 * clearly sees Bowser swinging and raising/lowering with the throw angle in real time. */
void m352_held_bowser_init(N64CpuCtx *ctx)
{
    u32 bowser_vaddr = ctx->r[20];
    u32 player_obj = n64_rd32(ctx, bowser_vaddr);
    s16 held_hmf = (s16)n64_rd16s(ctx, bowser_vaddr + 0x04U);
    u32 hmf_base = n64_rd32(ctx, 0x800D03F8U);

    if (player_obj != 0U && hmf_base != 0U && held_hmf >= 0 && held_hmf < N64_ABI_HMF_MAX) {
        f32 px = m352_rd_f32(ctx, player_obj + 0x18U);
        f32 py = m352_rd_f32(ctx, player_obj + 0x1CU);
        f32 pz = m352_rd_f32(ctx, player_obj + 0x20U);
        f32 ry = m352_rd_f32(ctx, player_obj + 0x28U);
        f32 sy = N64Sind(ry);
        f32 cy = N64Cosd(ry);
        u32 h = hmf_base + (u32)held_hmf * N64_HMF_STRIDE;

        m352_wr_f32(ctx, h + 0x0CU, px + sy * 165.0f);
        m352_wr_f32(ctx, h + 0x10U, py + 55.0f);
        m352_wr_f32(ctx, h + 0x14U, pz + cy * 165.0f);
        m352_wr_f32(ctx, h + 0x18U, 0.0f);
        m352_wr_f32(ctx, h + 0x1CU, ry);
        m352_wr_f32(ctx, h + 0x20U, 0.0f);
    }
}

void m352_held_bowser_sync(N64CpuCtx *ctx)
{
    u32 bowser_vaddr = ctx->r[18];
    u32 player_obj = ctx->r[22];
    s16 held_hmf = (s16)n64_rd16s(ctx, bowser_vaddr + 0x04U);
    u32 hmf_base = n64_rd32(ctx, 0x800D03F8U);

    if (player_obj != 0U && hmf_base != 0U && held_hmf >= 0 && held_hmf < N64_ABI_HMF_MAX) {
        f32 px = m352_rd_f32(ctx, player_obj + 0x18U);
        f32 py = m352_rd_f32(ctx, player_obj + 0x1CU);
        f32 pz = m352_rd_f32(ctx, player_obj + 0x20U);
        f32 ry = m352_rd_f32(ctx, player_obj + 0x28U);
        f32 t = m352_rd_f32(ctx, bowser_vaddr + 0x2CU);
        f32 ang;
        f32 ca;
        f32 sa;
        f32 sy;
        f32 cy;
        f32 rad;
        u32 h;

        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        ang = t * 75.0f;
        ca = N64Cosd(ang);
        sa = N64Sind(ang);
        sy = N64Sind(ry);
        cy = N64Cosd(ry);
        rad = 40.0f + 150.0f * ca;
        h = hmf_base + (u32)held_hmf * N64_HMF_STRIDE;

        m352_wr_f32(ctx, h + 0x0CU, px + sy * rad);
        m352_wr_f32(ctx, h + 0x10U, py + 55.0f + 150.0f * sa);
        m352_wr_f32(ctx, h + 0x14U, pz + cy * rad);
        m352_wr_f32(ctx, h + 0x18U, -ang);
        m352_wr_f32(ctx, h + 0x1CU, ry);
        m352_wr_f32(ctx, h + 0x20U, 0.0f);
    }
}

static const N64OvlDesc m352_desc = {
    N64_GAME_MP3,
    52,
    352,
    DATADIR_M352,
    m352_data_nums,
    M352_DATA_COUNT,
    0x801059A0U,
    0x8010F150U,
    0x8010F150U,
    0x8010FB50U,
    0x8010FB50U,
    0x8010FBE0U,
    0x801059A0U,
    m352_data_img,
    2560U,
    m352_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m352_desc.data_dir, m352_desc.data_nums, m352_desc.data_count);
    if (N64RecompInit(&m352_mem, &m352_cpu, &m352_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m352_desc.game, m352_desc.ovl_id, N64_ABI_KIND_DUEL, m352_desc.entry_addr);
}
