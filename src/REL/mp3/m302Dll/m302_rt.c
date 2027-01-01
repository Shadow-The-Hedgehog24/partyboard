/* Auto-generated N64 overlay runtime glue for MP3 ovl 2 (m302: Coconut Conk) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m302_files.inc"

extern int m302_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m302_data_img[608];

static N64RecompCtx m302_mem;
static N64CpuCtx m302_cpu;

/* Track player Y velocity for end-of-game ground check (work+0x3C / work+0x5C)
 * and barrel model IDs so barrels sit centered around the player waist instead
 * of swinging from the right-hand item_hook. */
static f32 m302_prev_y[4];
static u8 m302_prev_valid[4];
static s16 m302_barrel_hmf[4];
static u32 m302_player_obj[4];

static f32 m302_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m302_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

/* Called in place of ModelHookAttach(barrel, player, "item_hook") at L3834 */
void m302_on_barrel_setup(N64CpuCtx *ctx, u32 obj_vaddr)
{
    u32 mdl_va;
    s32 p_idx;
    s16 barrel_id;

    if (obj_vaddr == 0U) {
        return;
    }
    p_idx = (s32)n64_rd32(ctx, obj_vaddr + 0x58U);
    mdl_va = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (p_idx < 0 || p_idx >= 4 || mdl_va == 0U) {
        return;
    }
    barrel_id = (s16)n64_rd16s(ctx, mdl_va + 0x06U);
    m302_barrel_hmf[p_idx] = barrel_id;
    m302_player_obj[p_idx] = obj_vaddr;
}

/* Fix CPU simultaneous A+Z ground pound loop:
 * m302 CPU sets both A (0x8000) and Z (0x2000) on the same frame; split into
 * clean Jump (A on ground) -> wait until apex -> Ground Pound (Z in air). */
void m302_fix_cpu_gp(N64CpuCtx *ctx, u32 obj_vaddr)
{
    s32 p_idx;
    u32 pad_addr;
    u16 btn;
    f32 py;
    f32 vy;

    if (obj_vaddr == 0U) {
        return;
    }
    p_idx = (s32)n64_rd32(ctx, obj_vaddr + 0x58U);
    if (p_idx < 0 || p_idx >= 4) {
        return;
    }
    pad_addr = 0x800D5558U + (u32)(p_idx * 2);
    btn = (u16)n64_rd16u(ctx, pad_addr);
    if ((btn & 0xA000U) == 0xA000U) {
        py = m302_rd_f32(ctx, obj_vaddr + 0x1CU);
        vy = m302_prev_valid[p_idx] ? (py - m302_prev_y[p_idx]) : 0.0f;
        if (py <= 514.0f) {
            /* Grounded: press A only to initiate jump cleanly */
            n64_wr16(ctx, pad_addr, (u16)(btn & (u16)~0x2000U));
        } else if (py < 565.0f && vy > 2.5f) {
            /* Still ascending: hold off on GP until near apex */
            n64_wr16(ctx, pad_addr, (u16)(btn & (u16)~0xA000U));
        } else {
            /* Near apex or falling: press Z only to slam coconut */
            n64_wr16(ctx, pad_addr, (u16)(btn & (u16)~0x8000U));
        }
    }
}

/* Sync work+0x3C (vy, clobbered with yaw by mp3_abi) and work+0x5C (=2 when
 * grounded) so fn_80109940 end-of-game check doesn't softlock, and position
 * barrels cleanly around each character's torso. */
void m302_sync_players(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 i;

    st = N64AbiStateGet();
    for (i = 0; i < 4; i++) {
        u32 pobj = n64_rd32(ctx, 0x800EC598U + (u32)(i * 4));
        u32 work;
        f32 px, py, pz, vy;
        s32 grounded;

        if (pobj == 0U) {
            continue;
        }
        work = n64_rd32(ctx, pobj + 0x5CU);
        px = m302_rd_f32(ctx, pobj + 0x18U);
        py = m302_rd_f32(ctx, pobj + 0x1CU);
        pz = m302_rd_f32(ctx, pobj + 0x20U);
        vy = m302_prev_valid[i] ? (py - m302_prev_y[i]) : 0.0f;
        grounded = (py <= 515.0f && vy > -0.5f && vy < 0.5f);
        m302_prev_y[i] = py;
        m302_prev_valid[i] = 1U;

        if (work != 0U) {
            m302_wr_f32(ctx, work + 0x3CU, grounded ? 0.0f : vy);
            if (grounded) {
                n64_wr32(ctx, work + 0x5CU, 2U);
            } else {
                n64_wr32(ctx, work + 0x5CU, 0U);
            }
        }
        if (st != NULL && m302_barrel_hmf[i] >= 0 && m302_barrel_hmf[i] < N64_ABI_HMF_MAX &&
            st->hmfs[m302_barrel_hmf[i]].used) {
            s16 bmp4 = st->hmfs[m302_barrel_hmf[i]].mp4_mdl;
            f32 yaw = m302_rd_f32(ctx, pobj + 0x28U);
            if (bmp4 >= 0 && bmp4 < HU3D_MODEL_MAX) {
                Hu3DModelPosSet(bmp4, px, py + 42.0f, pz);
                Hu3DModelRotSet(bmp4, 0.0f, yaw, 0.0f);
            }
        }
    }
}

static int m302_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    s32 i;

    if (addr == 0x801059A0U) {
        for (i = 0; i < 4; i++) {
            m302_prev_y[i] = 0.0f;
            m302_prev_valid[i] = 0U;
            m302_barrel_hmf[i] = -1;
            m302_player_obj[i] = 0U;
        }
    }
    return m302_dispatch(ctx, addr);
}

static const N64OvlDesc m302_desc = {
    N64_GAME_MP3,
    2,
    302,
    DATADIR_M302_N64,
    m302_data_nums,
    M302_DATA_COUNT,
    0x801059A0U,
    0x8010AF60U,
    0x8010AF60U,
    0x8010B1C0U,
    0x8010B1C0U,
    0x8010CBD0U,
    0x801059A0U,
    m302_data_img,
    608U,
    m302_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m302_desc.data_dir, m302_desc.data_nums, m302_desc.data_count);
    if (N64RecompInit(&m302_mem, &m302_cpu, &m302_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m302_desc.game, m302_desc.ovl_id, N64_ABI_KIND_1V3, m302_desc.entry_addr);
}
