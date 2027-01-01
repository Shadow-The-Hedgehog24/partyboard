/* N64 overlay runtime glue for MP2 ovl 56 (m256: Quicksand Cache) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "datadir_enum.h"
#include "m256_files.inc"

extern int m256_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m256_data_img[592];

static N64RecompCtx m256_mem;
static N64CpuCtx m256_cpu;

static f32 m256_u32_to_f32(u32 bits)
{
    union { u32 u; f32 f; } v;
    v.u = bits;
    return v.f;
}

static u32 m256_f32_to_u32(f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    return v.u;
}

static f32 m256_funnel_y(f32 r)
{
    if (r <= 0.0f) {
        return 0.0f;
    }
    if (r <= 250.0f) {
        return (r / 250.0f) * 100.0f;
    }
    if (r <= 420.0f) {
        return 100.0f + ((r - 250.0f) / 170.0f) * 100.0f;
    }
    if (r <= 700.0f) {
        return 200.0f + ((r - 420.0f) / 280.0f) * 100.0f;
    }
    if (r <= 1500.0f) {
        return 300.0f + ((r - 700.0f) / 800.0f) * 100.0f;
    }
    return 400.0f;
}

void m256_enable_sand_vtxalpha(N64CpuCtx *ctx, u32 stage_obj)
{
    N64AbiState *st = N64AbiStateGet();
    u32 mdl_arr;
    s32 slot;

    if (st == NULL || stage_obj < 0x80000000U || stage_obj >= 0xC0000000U) {
        return;
    }
    mdl_arr = n64_rd32(ctx, stage_obj + 0x40U);
    if (mdl_arr < 0x80000000U || mdl_arr >= 0xC0000000U) {
        return;
    }
    /* Sand rings 0x00480002, 0x00480003, 0x00480004 are mdl[2], mdl[3], mdl[4] */
    for (slot = 2; slot <= 4; slot++) {
        s16 hmf_id = (s16)n64_rd16s(ctx, mdl_arr + (u32)slot * 2U);
        s16 mp4_mdl;
        HSFDATA *hsf;
        s32 oi;

        if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
            continue;
        }
        mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
        if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
            continue;
        }
        hsf = Hu3DData[mp4_mdl].hsf;
        if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
            continue;
        }
        for (oi = 0; oi < hsf->objectNum; oi++) {
            HSFOBJECT *obj = &hsf->object[oi];
            HSFCONSTDATA *cd;
            u32 alloc_no;

            if (obj->type != HSF_OBJ_MESH) {
                continue;
            }
            cd = (HSFCONSTDATA *)obj->constData;
            if (cd == NULL) {
                alloc_no = (Hu3DData[mp4_mdl].linkMdlId != -1)
                    ? Hu3DData[mp4_mdl].mallocNoLink
                    : Hu3DData[mp4_mdl].mallocNo;
                cd = (HSFCONSTDATA *)HuMemDirectMallocNum(HEAP_MODEL, (s32)sizeof(HSFCONSTDATA), alloc_no);
                if (cd == NULL) {
                    continue;
                }
                memset(cd, 0, sizeof(HSFCONSTDATA));
                cd->hookMdlId = -1;
                cd->hiliteMap = NULL;
                obj->constData = cd;
            }
            cd->attr |= 0x4000U;
        }
    }
}

void m256_coin_tick(N64CpuCtx *ctx, u32 obj)
{
    N64AbiState *st = N64AbiStateGet();
    u32 work;
    u32 mdl_arr;
    f32 x, y, z, yaw, spd, ry, r, gy, vy;
    u32 grounded;
    s16 hmf0, hmf1;

    if (st == NULL || obj < 0x80000000U || obj >= 0xC0000000U) {
        return;
    }
    work = n64_rd32(ctx, obj + 0x50U);
    if (work < 0x80000000U || work >= 0xC0000000U) {
        return;
    }
    if (n64_rd8u(ctx, work + 0x54U) != 1U) {
        return;
    }

    x = m256_u32_to_f32(n64_rd32(ctx, obj + 0x18U));
    y = m256_u32_to_f32(n64_rd32(ctx, obj + 0x1CU));
    z = m256_u32_to_f32(n64_rd32(ctx, obj + 0x20U));
    ry = m256_u32_to_f32(n64_rd32(ctx, obj + 0x28U));
    yaw = m256_u32_to_f32(n64_rd32(ctx, work + 0x3CU));
    spd = m256_u32_to_f32(n64_rd32(ctx, work + 0x40U));
    vy = m256_u32_to_f32(n64_rd32(ctx, work + 0x60U));
    grounded = n64_rd32(ctx, work + 0x78U);

    r = sqrtf(x * x + z * z);
    gy = m256_funnel_y(r);

    if (grounded == 0U) {
        vy -= 4.0f;
        if (vy < -32.0f) {
            vy = -32.0f;
        }
        y += vy;
        if (y <= gy) {
            y = gy;
            vy = 0.0f;
            grounded = 1U;
            n64_wr32(ctx, work + 0x78U, 1U);
        }
        n64_wr32(ctx, work + 0x60U, m256_f32_to_u32(vy));
    } else {
        if (r > 1.0f) {
            x += N64Sind(yaw) * spd;
            z += N64Cosd(yaw) * spd;
        }
        r = sqrtf(x * x + z * z);
        y = m256_funnel_y(r);
    }

    ry += 8.0f;
    if (ry >= 360.0f) {
        ry -= 360.0f;
    }

    n64_wr32(ctx, obj + 0x18U, m256_f32_to_u32(x));
    n64_wr32(ctx, obj + 0x1CU, m256_f32_to_u32(y));
    n64_wr32(ctx, obj + 0x20U, m256_f32_to_u32(z));
    n64_wr32(ctx, obj + 0x28U, m256_f32_to_u32(ry));

    mdl_arr = n64_rd32(ctx, obj + 0x40U);
    if (mdl_arr >= 0x80000000U && mdl_arr < 0xC0000000U) {
        hmf0 = (s16)n64_rd16s(ctx, mdl_arr + 0U);
        hmf1 = (s16)n64_rd16s(ctx, mdl_arr + 2U);
        if (hmf0 >= 0 && hmf0 < N64_ABI_HMF_MAX && st->hmfs[hmf0].used) {
            s16 mp4_m0 = st->hmfs[hmf0].mp4_mdl;
            if (mp4_m0 >= 0 && mp4_m0 < HU3D_MODEL_MAX) {
                Hu3DModelPosSet(mp4_m0, x, y + 25.0f, z);
                Hu3DModelRotSet(mp4_m0, 0.0f, ry, 0.0f);
            }
        }
        if (hmf1 >= 0 && hmf1 < N64_ABI_HMF_MAX && st->hmfs[hmf1].used) {
            s16 mp4_m1 = st->hmfs[hmf1].mp4_mdl;
            if (mp4_m1 >= 0 && mp4_m1 < HU3D_MODEL_MAX) {
                Hu3DModelPosSet(mp4_m1, x, gy + 2.0f, z);
            }
        }
    }
}

static const N64OvlDesc m256_desc = {
    N64_GAME_MP2,
    56,
    256,
    DATADIR_M256,
    m256_data_nums,
    M256_DATA_COUNT,
    0x80102800U,
    0x80107770U,
    0x80107770U,
    0x801079C0U,
    0x801079C0U,
    0x80108040U,
    0x80102800U,
    m256_data_img,
    592U,
    m256_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m256_desc.data_dir, m256_desc.data_nums, m256_desc.data_count);
    if (N64RecompInit(&m256_mem, &m256_cpu, &m256_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m256_desc.game, m256_desc.ovl_id, N64_ABI_KIND_1V3, m256_desc.entry_addr);
}
