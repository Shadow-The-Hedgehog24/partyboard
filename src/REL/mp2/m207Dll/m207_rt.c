/* Auto-generated N64 overlay runtime glue for MP2 ovl 7 (m207: Grab Bag) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m207_files.inc"

extern void N64CamDirectPosSet(s32 cam, const Vec *eye, const Vec *up, const Vec *target);
extern void N64ViewportSet(s32 cam, float sx, float sy, float sz, float tx, float ty, float tz);
extern int m207_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m207_data_img[880];

static N64RecompCtx m207_mem;
static N64CpuCtx m207_cpu;

static f32 m207_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

/* m207 stores normalize(tgt - eye) (the forward vector!) in cam_tbl+0x24 and passes
 * it as the up-vector to CamPosSetV, producing a degenerate LookAt matrix. Use (0,1,0). */
void m207_cam_pos_fix(N64CpuCtx *ctx, u32 cam_tbl)
{
    Vec eye, tgt, up;

    if (cam_tbl == 0U) {
        return;
    }
    eye.x = m207_rd_f32(ctx, cam_tbl + 0x0CU);
    eye.y = m207_rd_f32(ctx, cam_tbl + 0x10U);
    eye.z = m207_rd_f32(ctx, cam_tbl + 0x14U);
    tgt.x = m207_rd_f32(ctx, cam_tbl + 0x18U);
    tgt.y = m207_rd_f32(ctx, cam_tbl + 0x1CU);
    tgt.z = m207_rd_f32(ctx, cam_tbl + 0x20U);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    N64CamDirectPosSet(0, &eye, &up, &tgt);
}

/* Apply m207 CamVpSet (0x80020378) directly to the MP4 viewport so zoom/pan works. */
void m207_vp_apply(N64CpuCtx *ctx, u32 scale_v, u32 trans_v)
{
    f32 sx, sy, sz, tx, ty, tz;

    if (scale_v == 0U || trans_v == 0U) {
        return;
    }
    sx = m207_rd_f32(ctx, scale_v + 0x00U);
    sy = m207_rd_f32(ctx, scale_v + 0x04U);
    sz = m207_rd_f32(ctx, scale_v + 0x08U);
    tx = m207_rd_f32(ctx, trans_v + 0x00U);
    ty = m207_rd_f32(ctx, trans_v + 0x04U);
    tz = m207_rd_f32(ctx, trans_v + 0x08U);
    if (sx > 10.0f && sy > 10.0f) {
        N64ViewportSet(0, sx, sy, sz, tx, ty, tz);
    }
}

static const N64OvlDesc m207_desc = {
    N64_GAME_MP2,
    7,
    207,
    DATADIR_M207,
    m207_data_nums,
    M207_DATA_COUNT,
    0x80102800U,
    0x8010A300U,
    0x8010A300U,
    0x8010A670U,
    0x8010A670U,
    0x8010A850U,
    0x80102800U,
    m207_data_img,
    880U,
    m207_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m207_desc.data_dir, m207_desc.data_nums, m207_desc.data_count);
    if (N64RecompInit(&m207_mem, &m207_cpu, &m207_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m207_desc.game, m207_desc.ovl_id, N64_ABI_KIND_BATTLE, m207_desc.entry_addr);
}
