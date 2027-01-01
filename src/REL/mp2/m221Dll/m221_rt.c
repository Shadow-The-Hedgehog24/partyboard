/* N64 overlay runtime glue for MP2 ovl 21 (m221: Lights Out) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m221_files.inc"

extern int m221_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m221_data_img[2592];

static N64RecompCtx m221_mem;
static N64CpuCtx m221_cpu;
static u32 m221_dark_gpos_start;
static s32 m221_hammer_attached;
static s32 m221_hammer_player;

static f32 m221_u32_to_f32(u32 bits)
{
    union { u32 u; f32 f; } v;
    v.u = bits;
    return v.f;
}

static u32 m221_f32_to_u32(f32 val)
{
    union { u32 u; f32 f; } v;
    v.f = val;
    return v.u;
}

static uintptr_t m221_xlate_ptr(N64RecompCtx *mem, u32 w1)
{
    u8 *p;

    if (w1 >= 0x80000000U && w1 < 0xC0000000U) {
        p = N64RecompTryPtr(mem, w1);
        if (p != NULL) {
            return (uintptr_t)p;
        }
    }
    return w1;
}

static s32 m221_op_has_ptr(u8 op)
{
    return (op == 0xFDU || op == 0xFEU || op == 0xFFU ||
            op == 0x01U || op == 0xDAU || op == 0xDCU) ? 1 : 0;
}

void m221_darkness_begin(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();

    N64GfxTexHashSet(1);
    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U) {
        m221_dark_gpos_start = N64_ABI_GBI_VADDR;
        return;
    }
    m221_dark_gpos_start = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (m221_dark_gpos_start < N64_ABI_GBI_VADDR ||
        m221_dark_gpos_start > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        m221_dark_gpos_start = N64_ABI_GBI_VADDR;
    }
}

void m221_darkness_flush_fg(N64CpuCtx *ctx)
{
    N64AbiState *st = N64AbiStateGet();
    u32 end_vaddr;
    u32 start_off;
    u32 count;
    u32 i;
    const N64RawGfxCmd *src;

    if (st == NULL || st->layout == NULL || st->layout->gfx_pos_addr == 0U ||
        st->gbi_host == NULL) {
        return;
    }
    end_vaddr = n64_rd32(ctx, st->layout->gfx_pos_addr);
    if (end_vaddr <= m221_dark_gpos_start ||
        end_vaddr > (N64_ABI_GBI_VADDR + N64_ABI_GBI_BYTES)) {
        return;
    }
    start_off = (m221_dark_gpos_start - N64_ABI_GBI_VADDR) >> 3;
    count = (end_vaddr - m221_dark_gpos_start) >> 3;
    if (count == 0U) {
        return;
    }
    if (count > 1536U) {
        count = 1536U;
    }

    N64GfxUse();
    N64GfxFgBegin();
    src = ((const N64RawGfxCmd *)(const void *)st->gbi_host) + start_off;
    for (i = 0U; i < count; i++) {
        u32 w0 = ((u32)((const u8 *)&src[i])[0] << 24) | ((u32)((const u8 *)&src[i])[1] << 16) | ((u32)((const u8 *)&src[i])[2] << 8) | (u32)((const u8 *)&src[i])[3];
        u32 w1 = ((u32)((const u8 *)&src[i])[4] << 24) | ((u32)((const u8 *)&src[i])[5] << 16) | ((u32)((const u8 *)&src[i])[6] << 8) | (u32)((const u8 *)&src[i])[7];
        uintptr_t out_w1 = (uintptr_t)w1;
        u8 op = (u8)(w0 >> 24);

        if (op == 0xDFU) {
            continue;
        }
        if (m221_op_has_ptr(op)) {
            out_w1 = m221_xlate_ptr(st->mem, w1);
        }
        N64GfxPos->words.w0 = (uintptr_t)w0;
        N64GfxPos->words.w1 = out_w1;
        N64GfxPos++;
    }
    N64GfxFgEnd();

    n64_wr32(ctx, st->layout->gfx_pos_addr, m221_dark_gpos_start);
}

void m221_attach_hammer(N64CpuCtx *ctx, u32 player_obj, u32 hammer_obj)
{
    s32 player_idx;
    u32 mdl_arr;
    s16 hammer_hmf;
    Vec pos_ofs;
    Vec rot_ofs;

    if (m221_hammer_attached) {
        return;
    }
    if (player_obj < 0x80000000U || player_obj >= 0xC0000000U ||
        hammer_obj < 0x80000000U || hammer_obj >= 0xC0000000U) {
        return;
    }
    player_idx = (s32)n64_rd8u(ctx, player_obj + 0x4CU);
    mdl_arr = n64_rd32(ctx, hammer_obj + 0x40U);
    if (player_idx < 0 || player_idx >= 4 ||
        mdl_arr < 0x80000000U || mdl_arr >= 0xC0000000U) {
        return;
    }
    hammer_hmf = (s16)n64_rd16s(ctx, mdl_arr);
    pos_ofs.x = 0.0f;
    pos_ofs.y = 0.0f;
    pos_ofs.z = 0.0f;
    rot_ofs.x = 0.0f;
    rot_ofs.y = 0.0f;
    rot_ofs.z = 0.0f;
    if (N64Abi_PlayerPropAttach(player_idx, N64_HOOK_R_HAND, hammer_hmf,
            &pos_ofs, &rot_ofs) != 0) {
        m221_hammer_attached = 1;
        m221_hammer_player = player_idx;
    }
}

void m221_detach_hammer(void)
{
    N64AbiState *st = N64AbiStateGet();
    s32 i;

    if (!m221_hammer_attached || st == NULL) {
        return;
    }
    for (i = 0; i < N64_ABI_OBJ_MAX; i++) {
        if (st->objs[i].used && st->objs[i].player_idx == m221_hammer_player) {
            N64PlayerPropDetach(&st->objs[i].host_obj, N64_HOOK_R_HAND);
            break;
        }
    }
    m221_hammer_attached = 0;
    m221_hammer_player = -1;
}

void m221_update_hammer_hitbox(N64CpuCtx *ctx)
{
    u32 player_obj = ctx->r[4];
    u32 work;
    f32 px, py, pz, yaw;
    f32 hx, hy, hz;
    u32 mtx_va = 0x8010D16CU;
    u32 i;

    if (player_obj < 0x80000000U || player_obj >= 0xC0000000U) {
        return;
    }
    work = n64_rd32(ctx, player_obj + 0x50U);
    px = m221_u32_to_f32(n64_rd32(ctx, player_obj + 0x18U));
    py = m221_u32_to_f32(n64_rd32(ctx, player_obj + 0x1CU));
    pz = m221_u32_to_f32(n64_rd32(ctx, player_obj + 0x20U));
    if (work >= 0x80000000U && work < 0xC0000000U) {
        yaw = m221_u32_to_f32(n64_rd32(ctx, work + 0x3CU));
    } else {
        yaw = m221_u32_to_f32(n64_rd32(ctx, player_obj + 0x28U));
    }

    hx = px + N64Sind(yaw) * 85.0f;
    hy = py + 35.0f;
    hz = pz + N64Cosd(yaw) * 85.0f;

    /* Write row-major inverse translation matrix at 0x8010D16C (-0x2E94)
     * so fn_80102F00 computes (target - hammer_head). */
    for (i = 0U; i < 16U; i++) {
        n64_wr32(ctx, mtx_va + i * 4U, 0U);
    }
    n64_wr32(ctx, mtx_va + 0x00U, 0x3F800000U);
    n64_wr32(ctx, mtx_va + 0x14U, 0x3F800000U);
    n64_wr32(ctx, mtx_va + 0x28U, 0x3F800000U);
    n64_wr32(ctx, mtx_va + 0x30U, m221_f32_to_u32(-hx));
    n64_wr32(ctx, mtx_va + 0x34U, m221_f32_to_u32(-hy));
    n64_wr32(ctx, mtx_va + 0x38U, m221_f32_to_u32(-hz));
    n64_wr32(ctx, mtx_va + 0x3CU, 0x3F800000U);
}

static const N64OvlDesc m221_desc = {
    N64_GAME_MP2,
    21,
    221,
    DATADIR_M221,
    m221_data_nums,
    M221_DATA_COUNT,
    0x80102800U,
    0x8010C200U,
    0x8010C200U,
    0x8010CC20U,
    0x8010CC20U,
    0x8010EC10U,
    0x80102800U,
    m221_data_img,
    2592U,
    m221_dispatch
};

void ObjectSetup(void)
{
    m221_dark_gpos_start = N64_ABI_GBI_VADDR;
    m221_hammer_attached = 0;
    m221_hammer_player = -1;
    N64DataSetup(m221_desc.data_dir, m221_desc.data_nums, m221_desc.data_count);
    if (N64RecompInit(&m221_mem, &m221_cpu, &m221_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m221_desc.game, m221_desc.ovl_id, N64_ABI_KIND_1V3, m221_desc.entry_addr);
    N64GfxTexHashSet(0);
}
