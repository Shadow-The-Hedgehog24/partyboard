/* Auto-generated N64 overlay runtime glue for MP2 ovl 28 (m228: Sky Pilots) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m228_files.inc"

extern int m228_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m228_data_img[1312];

static N64RecompCtx m228_mem;
static N64CpuCtx m228_cpu;

/* MP2 asymmetric 2v2 (Sky Pilots): 0,2=Pilot, 1,3=Flapper. */
void m228_fix_2v2_groups(N64CpuCtx *ctx)
{
    s32 i;
    u8 t0 = 0U;
    u8 t1 = 2U;

    for (i = 0; i < 4; i++) {
        u8 grp = (GWPlayerCfg[i].group != 0) ? t1++ : t0++;
        n64_wr8(ctx, 0x800FD2C0U + (u32)i * 0x34U, grp);
    }
}

/* 0x002C0014 is a flat blue backdrop quad placed in front of cam_zoom; disable
 * Z-write/Z-test and put it on background layer 0 so it never occludes the 3D scene. */
void m228_fix_sky_quad(s32 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    s16 mp4_mdl;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl >= 0) {
        Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_ZWRITE_OFF | HU3D_ATTR_ZCMP_OFF);
        Hu3DModelLayerSet(mp4_mdl, 0);
    }
}

static const N64OvlDesc m228_desc = {
    N64_GAME_MP2,
    28,
    228,
    DATADIR_M228,
    m228_data_nums,
    M228_DATA_COUNT,
    0x80102800U,
    0x8010ADA0U,
    0x8010ADA0U,
    0x8010B2C0U,
    0x8010B2C0U,
    0x8010B440U,
    0x80102800U,
    m228_data_img,
    1312U,
    m228_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m228_desc.data_dir, m228_desc.data_nums, m228_desc.data_count);
    if (N64RecompInit(&m228_mem, &m228_cpu, &m228_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m228_desc.game, m228_desc.ovl_id, N64_ABI_KIND_2V2, m228_desc.entry_addr);
}
