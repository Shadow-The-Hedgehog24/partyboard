/* N64 overlay runtime glue for MP2 ovl 1 (m201: BOWSER Slots) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m201_files.inc"

extern int m201_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m201_data_img[2304];
extern void N64Abi_ModelSubObjFind(N64CpuCtx *ctx);

static N64RecompCtx m201_mem;
static N64CpuCtx m201_cpu;

static u32 m201_reel_subobj_vaddr[3];
static f32 m201_reel_cx[3];
static f32 m201_reel_cy[3];
static f32 m201_reel_cz[3];

static s32 m201_parse_reel_name(N64CpuCtx *ctx, u32 name_vaddr)
{
    const char *s;

    if (ctx == NULL || ctx->mem == NULL || name_vaddr == 0U) {
        return -1;
    }
    s = (const char *)N64RecompTryPtr(ctx->mem, name_vaddr);
    if (s == NULL) {
        return -1;
    }
    if (s[0] == 'r' && s[1] >= '1' && s[1] <= '3' && s[2] == '\0') {
        return (s32)(s[1] - '1');
    }
    return -1;
}

/* Sync direct N64 HMF RAM writes (+0x40 mot_time, +0x44 mot_speed) to MP4 Hu3D motion
 * so the stop-block (0x00110002) and slot machine doors stay frozen at frame 0 until triggered. */
void m201_sync_hmf_mot(N64CpuCtx *ctx, s16 hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    s16 mp4_mdl;
    u32 base;
    f32 mtime;
    f32 mspd;
    f32 fscale;

    if (ctx == NULL || st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    if (!st->hmfs[hmf_id].used || st->hmf_pool_vaddr == 0U) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    mtime = n64_rd_f32(ctx, base + 0x40U);
    mspd = n64_rd_f32(ctx, base + 0x44U);
    fscale = N64HmfFrameScaleGet();
    if (Hu3DData[mp4_mdl].motId != -1) {
        Hu3DMotionSpeedSet(mp4_mdl, mspd);
        Hu3DMotionTimeSet(mp4_mdl, mtime * fscale);
        Hu3DMotionCalc(mp4_mdl);
    }
}

/* Populate a synthetic N64 HMF vertex + sub-object stub for 0x00110001 ("r1"/"r2"/"r3")
 * from the real HSF mesh bounds so fn_80107D68 builds the 3 textured 8-face slot reel DLs. */
void m201_setup_reel_hmf(N64CpuCtx *ctx, s16 reel_hmf_id)
{
    N64AbiState *st = N64AbiStateGet();
    s16 mp4_mdl;
    HSFDATA *hsf;
    f32 cx[3], cy[3], cz[3], hw[3], rad[3];
    s32 found = 0;
    s32 oi, i, j, k;
    u32 base, raw_hdr, sub_arr, vtx_arr;

    cx[0] = -160.0f; cx[1] = 0.0f;   cx[2] = 160.0f;
    cy[0] = 440.0f;  cy[1] = 440.0f; cy[2] = 440.0f;
    cz[0] = -200.0f; cz[1] = -200.0f; cz[2] = -200.0f;
    hw[0] = 55.0f;   hw[1] = 55.0f;  hw[2] = 55.0f;
    rad[0] = 120.0f; rad[1] = 120.0f; rad[2] = 120.0f;

    if (ctx == NULL || st == NULL || st->mem == NULL ||
        reel_hmf_id < 0 || reel_hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    mp4_mdl = st->hmfs[reel_hmf_id].mp4_mdl;
    if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
        hsf = Hu3DData[mp4_mdl].hsf;
        if (hsf != NULL && hsf != (HSFDATA *)-1 && hsf->object != NULL) {
            f32 cand_cx[8], cand_cy[8], cand_cz[8], cand_hw[8], cand_rad[8];
            s32 cand_cnt = 0;
            for (oi = 0; oi < hsf->objectNum && cand_cnt < 8; oi++) {
                HSFOBJECT *obj = &hsf->object[oi];
                HSFBUFFER *vbuf;
                Vec *verts;
                f32 minx, maxx, miny, maxy, minz, maxz;
                f32 ox = 0.0f, oy = 0.0f, oz = 0.0f;
                HSFOBJECT *cur = obj;
                s32 guard = 0;
                u32 vi;

                if (obj->type != HSF_OBJ_MESH) {
                    continue;
                }
                vbuf = obj->mesh.vertex;
                if (vbuf == NULL || vbuf->data == NULL || vbuf->count < 8) {
                    continue;
                }
                while (cur != NULL && guard < 16) {
                    ox += cur->mesh.base.pos.x;
                    oy += cur->mesh.base.pos.y;
                    oz += cur->mesh.base.pos.z;
                    cur = cur->mesh.parent;
                    guard++;
                }
                verts = (Vec *)vbuf->data;
                minx = maxx = verts[0].x;
                miny = maxy = verts[0].y;
                minz = maxz = verts[0].z;
                for (vi = 1U; vi < (u32)vbuf->count; vi++) {
                    if (verts[vi].x < minx) { minx = verts[vi].x; }
                    if (verts[vi].x > maxx) { maxx = verts[vi].x; }
                    if (verts[vi].y < miny) { miny = verts[vi].y; }
                    if (verts[vi].y > maxy) { maxy = verts[vi].y; }
                    if (verts[vi].z < minz) { minz = verts[vi].z; }
                    if (verts[vi].z > maxz) { maxz = verts[vi].z; }
                }
                cand_cx[cand_cnt] = ox + (minx + maxx) * 0.5f;
                cand_cy[cand_cnt] = oy + (miny + maxy) * 0.5f;
                cand_cz[cand_cnt] = oz + (minz + maxz) * 0.5f;
                cand_hw[cand_cnt] = (maxx - minx) * 0.5f;
                cand_rad[cand_cnt] = ((maxy - miny) > (maxz - minz))
                    ? ((maxy - miny) * 0.5f) : ((maxz - minz) * 0.5f);
                if (cand_hw[cand_cnt] < 10.0f) { cand_hw[cand_cnt] = 55.0f; }
                if (cand_rad[cand_cnt] < 20.0f) { cand_rad[cand_cnt] = 120.0f; }
                cand_cnt++;
            }
            if (cand_cnt >= 3) {
                /* Sort candidates left-to-right by X so r1=left, r2=center, r3=right */
                for (i = 0; i < cand_cnt - 1; i++) {
                    for (j = i + 1; j < cand_cnt; j++) {
                        if (cand_cx[j] < cand_cx[i]) {
                            f32 tmp;
                            tmp = cand_cx[i];  cand_cx[i] = cand_cx[j];   cand_cx[j] = tmp;
                            tmp = cand_cy[i];  cand_cy[i] = cand_cy[j];   cand_cy[j] = tmp;
                            tmp = cand_cz[i];  cand_cz[i] = cand_cz[j];   cand_cz[j] = tmp;
                            tmp = cand_hw[i];  cand_hw[i] = cand_hw[j];   cand_hw[j] = tmp;
                            tmp = cand_rad[i]; cand_rad[i] = cand_rad[j]; cand_rad[j] = tmp;
                        }
                    }
                }
                for (i = 0; i < 3; i++) {
                    cx[i] = cand_cx[i];
                    cy[i] = cand_cy[i];
                    cz[i] = cand_cz[i];
                    hw[i] = cand_hw[i];
                    rad[i] = cand_rad[i];
                }
                found = 1;
            }
        }
    }
    (void)found;

    base = st->hmf_pool_vaddr + (u32)reel_hmf_id * N64_HMF_STRIDE;
    raw_hdr = n64_rd32(ctx, base + 0x64U);
    if (raw_hdr == 0U) {
        return;
    }
    sub_arr = N64HeapAlloc(st->mem, 3U * 0x68U, 0x524C5342U);
    vtx_arr = N64HeapAlloc(st->mem, 3U * 32U * 16U, 0x524C5658U);
    if (sub_arr == 0U || vtx_arr == 0U) {
        return;
    }
    memset(n64_ptr(ctx, sub_arr), 0, 3U * 0x68U);
    memset(n64_ptr(ctx, vtx_arr), 0, 3U * 32U * 16U);
    n64_wr32(ctx, raw_hdr + 0x64U, sub_arr);
    n64_wr32(ctx, raw_hdr + 0x40U, vtx_arr);

    for (i = 0; i < 3; i++) {
        u32 sub = sub_arr + (u32)i * 0x68U;
        u32 sobj = N64HeapAlloc(st->mem, 0xA0U, 0x524C4F42U);
        s16 x_pos = (s16)(hw[i] + 0.5f);
        s16 x_neg = (s16)(-x_pos);

        m201_reel_cx[i] = cx[i];
        m201_reel_cy[i] = cy[i];
        m201_reel_cz[i] = cz[i];
        m201_reel_subobj_vaddr[i] = sobj;
        if (sobj != 0U) {
            memset(n64_ptr(ctx, sobj), 0, 0xA0U);
            n64_wr_f32(ctx, sobj + 0x04U, cx[i]);
            n64_wr_f32(ctx, sobj + 0x08U, cy[i]);
            n64_wr_f32(ctx, sobj + 0x0CU, cz[i]);
            n64_wr_f32(ctx, sobj + 0x1CU, 1.0f);
            n64_wr_f32(ctx, sobj + 0x20U, 1.0f);
            n64_wr_f32(ctx, sobj + 0x24U, 1.0f);
            n64_wr_f32(ctx, sobj + 0x40U, 1.0f);
            n64_wr_f32(ctx, sobj + 0x44U, 1.0f);
            n64_wr_f32(ctx, sobj + 0x48U, 1.0f);
            n64_wr_f32(ctx, sobj + 0x88U, cx[i]);
            n64_wr_f32(ctx, sobj + 0x8CU, cy[i]);
            n64_wr_f32(ctx, sobj + 0x90U, cz[i]);
        }

        n64_wr16(ctx, sub + 0x0AU, (u16)(i * 32));
        n64_wr16(ctx, sub + 0x0CU, 32U);

        /* 8 octagonal faces (45 deg each); UV corner order is BR, TR, TL, BL */
        for (k = 0; k < 8; k++) {
            f32 deg_mid = (f32)k * 45.0f;
            f32 deg_bot = deg_mid - 22.5f;
            f32 deg_top = deg_mid + 22.5f;
            s16 y_bot = (s16)(N64Sind(deg_bot) * rad[i]);
            s16 z_bot = (s16)(N64Cosd(deg_bot) * rad[i]);
            s16 y_top = (s16)(N64Sind(deg_top) * rad[i]);
            s16 z_top = (s16)(N64Cosd(deg_top) * rad[i]);
            s16 vx[4], vy[4], vz[4];
            s32 c;

            vx[0] = x_pos; vy[0] = y_bot; vz[0] = z_bot;
            vx[1] = x_pos; vy[1] = y_top; vz[1] = z_top;
            vx[2] = x_neg; vy[2] = y_top; vz[2] = z_top;
            vx[3] = x_neg; vy[3] = y_bot; vz[3] = z_bot;

            for (c = 0; c < 4; c++) {
                u32 vaddr = vtx_arr + (u32)((i * 32 + k * 4 + c) * 16);
                n64_wr16(ctx, vaddr + 0x0U, (u16)vx[c]);
                n64_wr16(ctx, vaddr + 0x2U, (u16)vy[c]);
                n64_wr16(ctx, vaddr + 0x4U, (u16)vz[c]);
                n64_wr16(ctx, vaddr + 0x6U, 0U);
                n64_wr16(ctx, vaddr + 0x8U, 0U);
                n64_wr16(ctx, vaddr + 0xAU, 0U);
                n64_wr32(ctx, vaddr + 0xCU, 0xFFFFFFFFU);
            }
        }
    }
}

void m201_reel_subobj_idx(N64CpuCtx *ctx)
{
    s32 idx = m201_parse_reel_name(ctx, ctx->r[5]);
    ctx->r[2] = (idx >= 0) ? (u32)idx : 0U;
}

void m201_reel_subobj_ptr(N64CpuCtx *ctx)
{
    s32 idx = m201_parse_reel_name(ctx, ctx->r[5]);
    if (idx >= 0 && m201_reel_subobj_vaddr[idx] != 0U) {
        ctx->r[2] = m201_reel_subobj_vaddr[idx];
        return;
    }
    N64Abi_ModelSubObjFind(ctx);
}

/* Sync each reel DL model's world position and X rotation into its HMF transform
 * so n64_abi_common.c dl_type==4 renders all 3 spinning slot reels in 3D. */
void m201_sync_reel_dl_xform(N64CpuCtx *ctx, s32 reel_idx, u32 reel_work)
{
    N64AbiState *st = N64AbiStateGet();
    s32 hmf_id;
    u32 base;
    f32 ang;

    if (ctx == NULL || st == NULL || st->hmf_pool_vaddr == 0U ||
        reel_idx < 0 || reel_idx >= 3 || reel_work == 0U) {
        return;
    }
    hmf_id = (s32)n64_rd32(ctx, reel_work);
    if (hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    ang = n64_rd_f32(ctx, reel_work + 0x24U) + n64_rd_f32(ctx, reel_work + 0x28U);
    base = st->hmf_pool_vaddr + (u32)hmf_id * N64_HMF_STRIDE;
    n64_wr_f32(ctx, base + 0x1CU, m201_reel_cx[reel_idx]);
    n64_wr_f32(ctx, base + 0x20U, m201_reel_cy[reel_idx]);
    n64_wr_f32(ctx, base + 0x24U, m201_reel_cz[reel_idx]);
    n64_wr_f32(ctx, base + 0x28U, ang);
    n64_wr_f32(ctx, base + 0x2CU, 0.0f);
    n64_wr_f32(ctx, base + 0x30U, 0.0f);
}

static const N64OvlDesc m201_desc = {
    N64_GAME_MP2,
    1,
    201,
    DATADIR_M201,
    m201_data_nums,
    M201_DATA_COUNT,
    0x80102800U,
    0x8010B6B0U,
    0x8010B6B0U,
    0x8010BFB0U,
    0x8010BFB0U,
    0x8010C1A0U,
    0x80102800U,
    m201_data_img,
    2304U,
    m201_dispatch
};

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        m201_reel_subobj_vaddr[i] = 0U;
        m201_reel_cx[i] = 0.0f;
        m201_reel_cy[i] = 0.0f;
        m201_reel_cz[i] = 0.0f;
    }
    N64DataSetup(m201_desc.data_dir, m201_desc.data_nums, m201_desc.data_count);
    if (N64RecompInit(&m201_mem, &m201_cpu, &m201_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m201_desc.game, m201_desc.ovl_id, N64_ABI_KIND_1P, m201_desc.entry_addr);
}
