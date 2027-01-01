/* Auto-generated N64 overlay runtime glue for MP3 ovl 36 (m336: Frigid Bridges) */
#include "n64mg/n64_abi.h"
#include "game/charhook.h"
#include "game/chrman.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m336_files.inc"

extern int m336_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m336_data_img[1056];

static N64RecompCtx m336_mem;
static N64CpuCtx m336_cpu;

static f32 m336_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    N64F32Bits u;

    u.u = n64_rd32(ctx, addr);
    return u.s;
}

static void m336_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    N64F32Bits u;

    u.s = val;
    n64_wr32(ctx, addr, u.u);
}

static f32 m336_fabsf(f32 v)
{
    return (v < 0.0f) ? -v : v;
}

static HSFDATA *m336_hmf_to_hsf(N64AbiState *st, s32 hmf_id)
{
    s16 mp4_mdl;
    HSFDATA *hsf;

    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return NULL;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return NULL;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 ||
        hsf->vertex == NULL || hsf->vertexNum <= 0 ||
        hsf->face == NULL || hsf->faceNum <= 0 ||
        hsf->vertex[0].data == NULL || hsf->face[0].data == NULL) {
        return NULL;
    }
    return hsf;
}

/* Query upward-facing walkable triangles of a stage (is_stage != 0) or bridge
 * block (is_stage == 0) HSF mesh at local XZ coordinate (lx, lz).
 * Returns 1 if a triangle beat *best_y, updating *best_y and *best_flag. */
static s32 m336_query_hsf(HSFDATA *hsf, f32 lx, f32 lz, s32 is_stage,
                          u16 bridge_flag, f32 *best_y, u16 *best_flag)
{
    Vec *verts;
    HSFFACE *faces;
    s32 vtx_cnt;
    s32 face_cnt;
    s32 fi;
    s32 hit;

    if (hsf == NULL) {
        return 0;
    }
    verts = (Vec *)hsf->vertex[0].data;
    vtx_cnt = hsf->vertex[0].count;
    faces = (HSFFACE *)hsf->face[0].data;
    face_cnt = hsf->face[0].count;
    hit = 0;

    for (fi = 0; fi < face_cnt; fi++) {
        s32 mat;
        s32 i0;
        s32 i1;
        s32 i2;
        Vec v0;
        Vec v1;
        Vec v2;
        f32 c0;
        f32 c1;
        f32 c2;
        f32 ax;
        f32 ay;
        f32 az;
        f32 bx;
        f32 by;
        f32 bz;
        f32 nx;
        f32 ny;
        f32 nz;
        f32 len2;
        f32 tri_y;

        if ((faces[fi].type & HSF_FACE_MASK) != HSF_FACE_TRI) {
            continue;
        }
        mat = (s32)(faces[fi].mat & 0x0FFF);
        if (is_stage && mat != 0 && mat != 2 && mat != 4 && mat != 6) {
            continue;
        }
        i0 = (s32)faces[fi].indices[0][0];
        i1 = (s32)faces[fi].indices[1][0];
        i2 = (s32)faces[fi].indices[2][0];
        if (i0 < 0 || i0 >= vtx_cnt || i1 < 0 || i1 >= vtx_cnt || i2 < 0 || i2 >= vtx_cnt) {
            continue;
        }
        v0 = verts[i0];
        v1 = verts[i1];
        v2 = verts[i2];

        c0 = (v1.x - v0.x) * (lz - v0.z) - (v1.z - v0.z) * (lx - v0.x);
        c1 = (v2.x - v1.x) * (lz - v1.z) - (v2.z - v1.z) * (lx - v1.x);
        c2 = (v0.x - v2.x) * (lz - v2.z) - (v0.z - v2.z) * (lx - v2.x);
        if (!((c0 >= -0.05f && c1 >= -0.05f && c2 >= -0.05f) ||
              (c0 <= 0.05f && c1 <= 0.05f && c2 <= 0.05f))) {
            continue;
        }

        ax = v1.x - v0.x;
        ay = v1.y - v0.y;
        az = v1.z - v0.z;
        bx = v2.x - v0.x;
        by = v2.y - v0.y;
        bz = v2.z - v0.z;
        nx = ay * bz - az * by;
        ny = az * bx - ax * bz;
        nz = ax * by - ay * bx;
        len2 = nx * nx + ny * ny + nz * nz;
        if (ny <= 0.0001f || (ny * ny) <= 0.25f * len2) {
            continue;
        }

        tri_y = v0.y - (nx * (lx - v0.x) + nz * (lz - v0.z)) / ny;
        if (tri_y > *best_y) {
            *best_y = tri_y;
            if (!is_stage) {
                *best_flag = bridge_flag;
            } else if (mat == 0 || mat == 2) {
                *best_flag = 0x0600U;
            } else if (mat == 4) {
                *best_flag = 0x0100U;
            } else {
                f32 min_az;
                f32 az1;
                f32 az2;
                f32 max_ax;
                f32 ax1;
                f32 ax2;

                min_az = m336_fabsf(v0.z);
                az1 = m336_fabsf(v1.z);
                az2 = m336_fabsf(v2.z);
                if (az1 < min_az) {
                    min_az = az1;
                }
                if (az2 < min_az) {
                    min_az = az2;
                }
                max_ax = m336_fabsf(v0.x);
                ax1 = m336_fabsf(v1.x);
                ax2 = m336_fabsf(v2.x);
                if (ax1 > max_ax) {
                    max_ax = ax1;
                }
                if (ax2 > max_ax) {
                    max_ax = ax2;
                }
                if (min_az < 540.0f && max_ax < 400.0f && m336_fabsf(lz) <= 600.0f) {
                    *best_flag = 0x0200U;
                } else {
                    *best_flag = 0x0000U;
                }
            }
            hit = 1;
        }
    }
    return hit;
}

/* Direct HSFDATA ground & bridge-plank collision query replacing fn_80109988,
 * because N64Abi_SpatialGridQueryInit/Next returns no N64 HMF triangles.
 * Queries the player's quadrant island (0x00450004+p) and all placed bridge
 * planks (0x00450001..0x00450003) across the 9 probe points (8 on r=55 ring
 * + 1 center) and restores all N64 surface flags (0x0100..0x0600). */
void m336_ground_query(N64CpuCtx *ctx)
{
    static const f32 probe_dx[9] = {
        0.0f, 38.890873f, 55.0f, 38.890873f, 0.0f,
        -38.890873f, -55.0f, -38.890873f, 0.0f
    };
    static const f32 probe_dz[9] = {
        55.0f, 38.890873f, 0.0f, -38.890873f, -55.0f,
        -38.890873f, 0.0f, 38.890873f, 0.0f
    };
    N64AbiState *st;
    u32 player_obj;
    u32 out;
    u32 work;
    s32 player_idx;
    s32 placed;
    u32 stage_obj;
    u32 bridge_obj;
    HSFDATA *stage_hsf;
    HSFDATA *bridge_hsf[3];
    f32 bx[3];
    f32 bz[3];
    f32 px;
    f32 pz;
    s32 miss_count;
    s32 i;
    s32 b;

    player_obj = ctx->r[4];
    out = ctx->r[5];
    work = n64_rd32(ctx, player_obj + 0x5CU);
    n64_wr16(ctx, work + 0x1CU, 0xFFFFU);

    player_idx = (s32)(s16)n64_rd16s(ctx, work + 0x02U);
    placed = (s32)(s16)n64_rd16u(ctx, work + 0x24U);
    if (placed < 0) {
        placed = 0;
    } else if (placed > 3) {
        placed = 3;
    }

    st = N64AbiStateGet();
    stage_hsf = NULL;
    if (player_idx >= 0 && player_idx < 4) {
        stage_obj = n64_rd32(ctx, 0x8010DA6CU);
        if (stage_obj != 0U) {
            u32 mdls = n64_rd32(ctx, stage_obj + 0x40U);
            if (mdls != 0U) {
                s32 hmf_id = (s32)(s16)n64_rd16s(ctx, mdls + (u32)player_idx * 2U);
                stage_hsf = m336_hmf_to_hsf(st, hmf_id);
            }
        }
    }

    bridge_obj = n64_rd32(ctx, 0x8010DA70U);
    for (b = 0; b < placed; b++) {
        u32 pos_addr;

        bridge_hsf[b] = NULL;
        bx[b] = 0.0f;
        bz[b] = 0.0f;
        if (player_idx >= 0 && player_idx < 4) {
            pos_addr = 0x8010D9A0U + (u32)(player_idx * 3 + b) * 8U;
            bx[b] = m336_rd_f32(ctx, pos_addr + 0U);
            bz[b] = m336_rd_f32(ctx, pos_addr + 4U);
            if (bridge_obj != 0U) {
                u32 mdls = n64_rd32(ctx, bridge_obj + 0x40U);
                if (mdls != 0U) {
                    s32 hmf_id = (s32)(s16)n64_rd16s(ctx, mdls + (u32)(player_idx * 5 + b) * 2U + 2U);
                    bridge_hsf[b] = m336_hmf_to_hsf(st, hmf_id);
                }
            }
        }
    }

    px = m336_rd_f32(ctx, out + 0x38U);
    pz = m336_rd_f32(ctx, out + 0x40U);
    miss_count = 0;

    for (i = 0; i < 9; i++) {
        f32 qx;
        f32 qz;
        f32 best_y;
        u16 best_flag;

        qx = px + probe_dx[i];
        qz = pz + probe_dz[i];
        best_y = -10000.0f;
        best_flag = 0xFFFFU;

        if (m336_query_hsf(stage_hsf, qx, qz, 1, 0U, &best_y, &best_flag)) {
            if (i == 8) {
                n64_wr16(ctx, work + 0x1CU, best_flag);
            }
        }

        for (b = 0; b < placed; b++) {
            u16 bflag = (u16)(0x0300U + (u32)b * 0x0100U);

            if (m336_query_hsf(bridge_hsf[b], qx - bx[b], qz - bz[b], 0, bflag,
                               &best_y, &best_flag)) {
                n64_wr16(ctx, work + 0x1CU, best_flag);
            }
        }

        m336_wr_f32(ctx, out + (u32)i * 4U, best_y);
        n64_wr16(ctx, out + 0x24U + (u32)i * 2U, best_flag);
        if (best_y == -10000.0f) {
            miss_count++;
        }
    }

    ctx->r[2] = (u32)miss_count;
}

/* Detach the carried ice block (0x00450000) from CharHook when N64 clears
 * HMF attr bit 0x4000, so fn_80108C60 can drop it in world coordinates. */
void m336_detach_carried_block(N64CpuCtx *ctx, s32 player_idx)
{
    N64AbiState *st;
    u32 bridge_obj;
    s32 chr;

    if (player_idx < 0 || player_idx >= 4) {
        return;
    }
    chr = GWPlayerCfg[player_idx].character;
    CharHookDetach(chr, CHAR_HOOK_HAND_R);

    st = N64AbiStateGet();
    bridge_obj = n64_rd32(ctx, 0x8010DA70U);
    if (st != NULL && bridge_obj != 0U) {
        u32 mdls = n64_rd32(ctx, bridge_obj + 0x40U);
        if (mdls != 0U) {
            s32 block_hmf = (s32)(s16)n64_rd16s(ctx, mdls + (u32)(player_idx * 5) * 2U);
            if (block_hmf >= 0 && block_hmf < N64_ABI_HMF_MAX) {
                s16 block_mp4 = st->hmfs[block_hmf].mp4_mdl;
                st->hmfs[block_hmf].hook_char = -1;
                st->hmfs[block_hmf].hook_slot = -1;
                if (block_mp4 >= 0 && block_mp4 < HU3D_MODEL_MAX) {
                    Hu3DData[block_mp4].attr &= ~HU3D_ATTR_HOOK;
                }
            }
        }
    }
}

/* Play the winner's MP4/guest victory voice instead of N64Abi_VoicePlay(0x2F). */
void m336_play_winner_voice(N64CpuCtx *ctx)
{
    s32 winner_idx;

    winner_idx = (s32)(s16)n64_rd16s(ctx, 0x8010DA60U);
    if (winner_idx >= 0 && winner_idx < 4) {
        N64PlayerVoice(winner_idx, 0x290);
    }
}

static const N64OvlDesc m336_desc = {
    N64_GAME_MP3,
    36,
    336,
    DATADIR_M336,
    m336_data_nums,
    M336_DATA_COUNT,
    0x801059A0U,
    0x8010CF20U,
    0x8010CF20U,
    0x8010D340U,
    0x8010D340U,
    0x80110AF0U,
    0x801059A0U,
    m336_data_img,
    1056U,
    m336_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m336_desc.data_dir, m336_desc.data_nums, m336_desc.data_count);
    if (N64RecompInit(&m336_mem, &m336_cpu, &m336_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m336_desc.game, m336_desc.ovl_id, N64_ABI_KIND_4P, m336_desc.entry_addr);
}
