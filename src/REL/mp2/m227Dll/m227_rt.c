/* Auto-generated N64 overlay runtime glue for MP2 ovl 27 (m227: Balloon Burst) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m227_files.inc"
#include "math.h"

extern void N64CamDirectPosSet(s32 cam, const Vec *eye, const Vec *up, const Vec *target);
extern int m227_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m227_data_img[2416];

static N64RecompCtx m227_mem;
static N64CpuCtx m227_cpu;

static f32 m227_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union { u32 u; f32 f; } v;
    v.u = n64_rd32(ctx, addr);
    return v.f;
}

/* Compute spherical camera from MP2 globals (0x8010274C center, 0x800FD474 rot,
 * 0x800FA610 zoom) after fn_80103C10 finishes writing the real zoom (~11000). */
void m227_sync_cam(N64CpuCtx *ctx)
{
    f32 cx = m227_rd_f32(ctx, 0x8010274CU);
    f32 cy = m227_rd_f32(ctx, 0x80102750U);
    f32 cz = m227_rd_f32(ctx, 0x80102754U);
    f32 rx = m227_rd_f32(ctx, 0x800FD474U);
    f32 ry = m227_rd_f32(ctx, 0x800FD478U);
    f32 zoom = m227_rd_f32(ctx, 0x800FA610U);
    f32 rad = 3.14159265f / 180.0f;
    f32 sx = (f32)sin((double)(rx * rad));
    f32 cxr = (f32)cos((double)(rx * rad));
    f32 sy = (f32)sin((double)(ry * rad));
    f32 cyr = (f32)cos((double)(ry * rad));
    Vec eye, tgt, up;

    if (zoom < 100.0f) {
        return;
    }
    tgt.x = cx;
    tgt.y = cy;
    tgt.z = cz;
    eye.x = cx + sy * cxr * zoom;
    eye.y = cy - sx * zoom;
    eye.z = cz + cyr * cxr * zoom;
    up.x = sy * sx;
    up.y = cxr;
    up.z = cyr * sx;
    N64CamDirectPosSet(0, &eye, &up, &tgt);
}

static const N64OvlDesc m227_desc = {
    N64_GAME_MP2,
    27,
    227,
    DATADIR_M227,
    m227_data_nums,
    M227_DATA_COUNT,
    0x80102800U,
    0x80109C80U,
    0x80109C80U,
    0x8010A5F0U,
    0x8010A5F0U,
    0x8010AB10U,
    0x80102800U,
    m227_data_img,
    2416U,
    m227_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m227_desc.data_dir, m227_desc.data_nums, m227_desc.data_count);
    if (N64RecompInit(&m227_mem, &m227_cpu, &m227_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m227_desc.game, m227_desc.ovl_id, N64_ABI_KIND_2V2, m227_desc.entry_addr);
}
