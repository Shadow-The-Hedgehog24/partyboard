/* Auto-generated N64 overlay runtime glue for MP3 ovl 10 (m310: Tidal Toss) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m310_files.inc"

extern int m310_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m310_data_img[880];

static N64RecompCtx m310_mem;
static N64CpuCtx m310_cpu;

/* Boat solo jump & water-floor support state */
static f32 m310_solo_deck_y;
static f32 m310_solo_vy;
static u8 m310_solo_air;
static u8 m310_solo_init;

static f32 m310_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static void m310_wr_f32(N64CpuCtx *ctx, u32 addr, f32 val)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.f = val;
    n64_wr32(ctx, addr, cvt.u);
}

/* Fix solo player in boat skipping jump & freezing in ground-pound anim:
 * mp3_player_tick checks (py > floor_y + 12.0f) and falsely enters mid-air
 * ground pound (mot 8) because the boat deck sits above floor_y = 0.
 * Set lib_mode=1 during solo tick to suppress false GP and handle crisp boat
 * jumping directly. */
void m310_solo_tick(N64CpuCtx *ctx, u32 obj_vaddr)
{
    u8 saved_mode;
    u32 work;
    s32 p_idx;
    u16 btn_down;
    f32 py;

    if (obj_vaddr == 0U) {
        n64_call_sys(ctx, 0x800DDD94U);
        return;
    }
    py = m310_rd_f32(ctx, obj_vaddr + 0x1CU);
    if (!m310_solo_init) {
        m310_solo_deck_y = py;
        m310_solo_vy = 0.0f;
        m310_solo_air = 0U;
        m310_solo_init = 1U;
    }
    work = n64_rd32(ctx, obj_vaddr + 0x5CU);
    p_idx = (work != 0U) ? (s32)n64_rd8u(ctx, work + 0x57U) : 0;
    btn_down = (p_idx >= 0 && p_idx < 4)
        ? (u16)n64_rd16u(ctx, 0x800D5558U + (u32)(p_idx * 2)) : 0U;

    /* Suppress false mid-air ground pound inside mp3_player_tick */
    saved_mode = (u8)n64_rd8u(ctx, 0x800EB739U);
    n64_wr8(ctx, 0x800EB739U, 1U);
    if (p_idx >= 0 && p_idx < 4 && (btn_down & 0x8000U) != 0U && !m310_solo_air) {
        /* Consume A so mp3_player_tick doesn't mis-trigger ground pound */
        n64_wr16(ctx, 0x800D5558U + (u32)(p_idx * 2), (u16)(btn_down & (u16)~0x8000U));
        m310_solo_air = 1U;
        m310_solo_vy = 20.0f;
        {
            u32 sr4 = ctx->r[4], sr5 = ctx->r[5];
            ctx->r[4] = obj_vaddr;
            ctx->r[5] = 6U;
            N64Abi_PlayerMotionSet(ctx);
            ctx->r[4] = sr4;
            ctx->r[5] = sr5;
        }
    }
    n64_call_sys(ctx, 0x800DDD94U);
    n64_wr8(ctx, 0x800EB739U, saved_mode);

    /* Apply clean boat-deck jump arc & landing reset */
    if (m310_solo_air) {
        py = m310_rd_f32(ctx, obj_vaddr + 0x1CU) + m310_solo_vy;
        m310_solo_vy -= 1.4f;
        if (py <= m310_solo_deck_y) {
            py = m310_solo_deck_y;
            m310_solo_vy = 0.0f;
            m310_solo_air = 0U;
            if (work != 0U) {
                u16 st_bits = (u16)n64_rd16u(ctx, work + 0x50U);
                n64_wr16(ctx, work + 0x50U, (u16)(st_bits & (u16)~0x0080U));
            }
            {
                u32 sr4 = ctx->r[4], sr5 = ctx->r[5];
                ctx->r[4] = obj_vaddr;
                ctx->r[5] = 0U;
                N64Abi_PlayerMotionSet(ctx);
                ctx->r[4] = sr4;
                ctx->r[5] = sr5;
            }
        }
        m310_wr_f32(ctx, obj_vaddr + 0x1CU, py);
    } else if (m310_rd_f32(ctx, obj_vaddr + 0x1CU) < m310_solo_deck_y) {
        m310_wr_f32(ctx, obj_vaddr + 0x1CU, m310_solo_deck_y);
    }
}

/* Support team of 3 on the water arena floor (radius 730) so they never fall
 * through the map and trigger an immediate state-3 softlock. */
void m310_team_tick(N64CpuCtx *ctx, u32 obj_vaddr)
{
    f32 px, py, pz;
    f32 r2;

    n64_call_sys(ctx, 0x800DDD94U);
    if (obj_vaddr == 0U) {
        return;
    }
    px = m310_rd_f32(ctx, obj_vaddr + 0x18U);
    py = m310_rd_f32(ctx, obj_vaddr + 0x1CU);
    pz = m310_rd_f32(ctx, obj_vaddr + 0x20U);
    r2 = px * px + pz * pz;
    if (r2 <= (735.0f * 735.0f) && py < 0.0f) {
        m310_wr_f32(ctx, obj_vaddr + 0x1CU, 0.0f);
    }
}

static int m310_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m310_solo_deck_y = 0.0f;
        m310_solo_vy = 0.0f;
        m310_solo_air = 0U;
        m310_solo_init = 0U;
        /* Bright ocean water backdrop so the arena water is visible */
        Hu3DBGColorSet(32, 140, 224);
    }
    return m310_dispatch(ctx, addr);
}

static const N64OvlDesc m310_desc = {
    N64_GAME_MP3,
    10,
    310,
    DATADIR_M310,
    m310_data_nums,
    M310_DATA_COUNT,
    0x801059A0U,
    0x8010AA70U,
    0x8010AA70U,
    0x8010ADE0U,
    0x8010ADE0U,
    0x8010B0E0U,
    0x801059A0U,
    m310_data_img,
    880U,
    m310_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m310_desc.data_dir, m310_desc.data_nums, m310_desc.data_count);
    if (N64RecompInit(&m310_mem, &m310_cpu, &m310_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m310_desc.game, m310_desc.ovl_id, N64_ABI_KIND_1V3, m310_desc.entry_addr);
}
