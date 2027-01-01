/* Auto-generated N64 overlay runtime glue for MP3 ovl 4 (m304: Boulder Ball) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m304_files.inc"

extern int m304_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m304_data_img[384];

static N64RecompCtx m304_mem;
static N64CpuCtx m304_cpu;

/* Physical hill collision support (m304 registers hill with sflag=1, which
 * mp3_player_tick ignores so players and boulder fall through the hill). */
static s16 m304_hill_hmf = -1;
static u32 m304_boulder_obj;

static f32 m304_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m304_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

void m304_on_hill_created(s16 hmf_id)
{
    m304_hill_hmf = hmf_id;
}

void m304_on_boulder_created(u32 obj_vaddr)
{
    m304_boulder_obj = obj_vaddr;
}

static s32 m304_tri_height(const Vec *a, const Vec *b, const Vec *c, f32 x, f32 z, f32 *out_y)
{
    f32 v0x, v0z, v1x, v1z, v2x, v2z;
    f32 det, u, v, w;
    f32 ny;

    /* Skip near-vertical walls */
    ny = (b->z - a->z) * (c->x - a->x) - (b->x - a->x) * (c->z - a->z);
    if (ny > -1.0f && ny < 1.0f) {
        return 0;
    }
    v0x = c->x - a->x; v0z = c->z - a->z;
    v1x = b->x - a->x; v1z = b->z - a->z;
    v2x = x - a->x;    v2z = z - a->z;
    det = v0x * v1z - v1x * v0z;
    if (det > -1e-4f && det < 1e-4f) {
        return 0;
    }
    u = (v2x * v1z - v1x * v2z) / det;
    v = (v0x * v2z - v2x * v0z) / det;
    w = 1.0f - u - v;
    if (u < -0.002f || v < -0.002f || w < -0.002f) {
        return 0;
    }
    *out_y = w * a->y + v * b->y + u * c->y;
    return 1;
}

static s32 m304_hill_query_y(f32 x, f32 cur_y, f32 z, f32 *out_y)
{
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 oi, fi;
    f32 best_y;
    s32 found;

    st = N64AbiStateGet();
    if (st == NULL || m304_hill_hmf < 0 || m304_hill_hmf >= N64_ABI_HMF_MAX ||
        !st->hmfs[m304_hill_hmf].used) {
        return 0;
    }
    mp4_mdl = st->hmfs[m304_hill_hmf].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return 0;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return 0;
    }
    best_y = -1e9f;
    found = 0;
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj = &hsf->object[oi];
        HSFBUFFER *vbuf;
        HSFBUFFER *fbuf;
        Vec *verts;
        HSFFACE *faces;

        if (obj->type != HSF_OBJ_MESH) {
            continue;
        }
        vbuf = obj->mesh.vertex;
        fbuf = obj->mesh.face;
        if (vbuf == NULL || fbuf == NULL || vbuf->data == NULL || fbuf->data == NULL) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        faces = (HSFFACE *)fbuf->data;
        for (fi = 0; fi < fbuf->count; fi++) {
            HSFFACE *f = &faces[fi];
            s32 ftype = f->type & HSF_FACE_MASK;
            f32 hy;

            if (ftype == HSF_FACE_TRI) {
                if (m304_tri_height(&verts[f->indices[0][0]], &verts[f->indices[1][0]],
                                    &verts[f->indices[2][0]], x, z, &hy)) {
                    if (hy <= cur_y + 120.0f && (!found || hy > best_y)) {
                        best_y = hy;
                        found = 1;
                    }
                }
            } else if (ftype == HSF_FACE_QUAD) {
                if (m304_tri_height(&verts[f->indices[0][0]], &verts[f->indices[1][0]],
                                    &verts[f->indices[2][0]], x, z, &hy)) {
                    if (hy <= cur_y + 120.0f && (!found || hy > best_y)) {
                        best_y = hy;
                        found = 1;
                    }
                }
                if (m304_tri_height(&verts[f->indices[0][0]], &verts[f->indices[2][0]],
                                    &verts[f->indices[3][0]], x, z, &hy)) {
                    if (hy <= cur_y + 120.0f && (!found || hy > best_y)) {
                        best_y = hy;
                        found = 1;
                    }
                }
            }
        }
    }
    if (found) {
        *out_y = best_y;
    }
    return found;
}

static void m304_hill_collide_tick(N64CpuCtx *ctx)
{
    s32 i;
    f32 hy;

    for (i = 0; i < 4; i++) {
        u32 pobj = n64_rd32(ctx, 0x800EC598U + (u32)(i * 4));
        f32 px, py, pz;

        if (pobj == 0U) {
            continue;
        }
        px = m304_rd_f32(ctx, pobj + 0x18U);
        py = m304_rd_f32(ctx, pobj + 0x1CU);
        pz = m304_rd_f32(ctx, pobj + 0x20U);
        if (m304_hill_query_y(px, py, pz, &hy)) {
            if (py < hy) {
                m304_wr_f32(ctx, pobj + 0x1CU, hy);
            }
        }
    }
    if (m304_boulder_obj != 0U) {
        f32 bx = m304_rd_f32(ctx, m304_boulder_obj + 0x18U);
        f32 by = m304_rd_f32(ctx, m304_boulder_obj + 0x1CU);
        f32 bz = m304_rd_f32(ctx, m304_boulder_obj + 0x20U);
        if (m304_hill_query_y(bx, by, bz, &hy)) {
            if (by < hy + 72.0f) {
                m304_wr_f32(ctx, m304_boulder_obj + 0x1CU, hy + 72.0f);
            }
        }
    }
}

static int m304_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    int ret;

    if (addr == 0x801059A0U) {
        m304_hill_hmf = -1;
        m304_boulder_obj = 0U;
    }
    ret = m304_dispatch(ctx, addr);
    if (addr == 0x80108E5CU || addr == 0x80108CFCU) {
        m304_hill_collide_tick(ctx);
    }
    return ret;
}

static const N64OvlDesc m304_desc = {
    N64_GAME_MP3,
    4,
    304,
    DATADIR_M304,
    m304_data_nums,
    M304_DATA_COUNT,
    0x801059A0U,
    0x80109700U,
    0x80109700U,
    0x80109880U,
    0x80109880U,
    0x801098B0U,
    0x801059A0U,
    m304_data_img,
    384U,
    m304_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m304_desc.data_dir, m304_desc.data_nums, m304_desc.data_count);
    if (N64RecompInit(&m304_mem, &m304_cpu, &m304_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m304_desc.game, m304_desc.ovl_id, N64_ABI_KIND_1V3, m304_desc.entry_addr);
}
