/* Auto-generated N64 overlay runtime glue for MP2 ovl 11 (m211: Day at the Races) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m211_files.inc"

extern void N64CamDirectPosSet(s32 cam, const Vec *eye, const Vec *up, const Vec *target);
extern void N64CamPerspectiveSet(s32 cam, float fov, float nearZ, float farZ);
extern int m211_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m211_data_img[2992];

static N64RecompCtx m211_mem;
static N64CpuCtx m211_cpu;

static f32 m211_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

/* m211 builds its own camera matrix via guPositionF + matrix invert without calling
 * CamPosSetV or omOutView. Extract (eye, up, target) from r18+0x6C and push to MP4. */
void m211_sync_cam(N64CpuCtx *ctx, u32 cam_obj)
{
    s32 cam;
    u32 mtx;
    f32 fov, near_z, far_z;
    Vec eye, up, tgt;

    if (cam_obj == 0U) {
        return;
    }
    cam = (s32)n64_rd16s(ctx, cam_obj + 0x02U);
    if (cam < 0 || cam >= 4) {
        return;
    }
    fov = m211_rd_f32(ctx, cam_obj + 0x1CU);
    near_z = m211_rd_f32(ctx, cam_obj + 0x20U);
    far_z = m211_rd_f32(ctx, cam_obj + 0x24U);
    if (fov > 1.0f && fov < 179.0f) {
        if (near_z < 10.0f) {
            near_z = 10.0f;
        }
        if (far_z < 10000.0f) {
            far_z = 20000.0f;
        }
        N64CamPerspectiveSet(cam, fov, near_z, far_z);
    }

    mtx = cam_obj + 0x6CU;
    eye.x = m211_rd_f32(ctx, cam_obj + 0x04U);
    eye.y = m211_rd_f32(ctx, cam_obj + 0x08U);
    eye.z = m211_rd_f32(ctx, cam_obj + 0x0CU);
    up.x = m211_rd_f32(ctx, mtx + 0x10U);
    up.y = m211_rd_f32(ctx, mtx + 0x14U);
    up.z = m211_rd_f32(ctx, mtx + 0x18U);
    if (up.x == 0.0f && up.y == 0.0f && up.z == 0.0f) {
        up.y = 1.0f;
    }
    tgt.x = eye.x - m211_rd_f32(ctx, mtx + 0x20U) * 500.0f;
    tgt.y = eye.y - m211_rd_f32(ctx, mtx + 0x24U) * 500.0f;
    tgt.z = eye.z - m211_rd_f32(ctx, mtx + 0x28U) * 500.0f;
    N64CamDirectPosSet(cam, &eye, &up, &tgt);
}

static const N64OvlDesc m211_desc = {
    N64_GAME_MP2,
    11,
    211,
    DATADIR_M211,
    m211_data_nums,
    M211_DATA_COUNT,
    0x80102800U,
    0x8010A060U,
    0x8010A060U,
    0x8010AC10U,
    0x8010AC10U,
    0x8010AF10U,
    0x80102800U,
    m211_data_img,
    2992U,
    m211_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m211_desc.data_dir, m211_desc.data_nums, m211_desc.data_count);
    if (N64RecompInit(&m211_mem, &m211_cpu, &m211_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m211_desc.game, m211_desc.ovl_id, N64_ABI_KIND_BATTLE, m211_desc.entry_addr);
}
