/* N64 overlay runtime glue for MP3 ovl 24 (m324: Bounce 'n' Trounce) */
#include "n64mg/n64_abi.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "datadir_enum.h"
#include "m324_files.inc"

extern int m324_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m324_data_img[768];
extern HUPROCESS *N64ObjManGet(void);

/* Analog trigger Schmitt-trigger thresholds (0..255) for responsive midair spin
 * on GameCube / Steam Deck triggers without getting stuck during half-releases. */
#define M324_TRIG_PRESS_THRESH   105U
#define M324_TRIG_RELEASE_THRESH  60U

/* Pre-landing A-button buffer duration in 30 Hz N64 ticks (~200 ms). */
#define M324_HIGH_JUMP_BUF_TICKS   6U

static N64RecompCtx m324_mem;
static N64CpuCtx m324_cpu;

static u8 m324_prev_a[4];
static u8 m324_a_down_latch[4];
static u8 m324_prev_spin[4];
static u8 m324_spin_down_latch[4];
static u8 m324_trig_r_on[4];
static u8 m324_trig_l_on[4];
static u8 m324_a_buf[4];
static u32 m324_pad_poll_tick;
static s32 m324_pad_poll_active;

static const N64OvlDesc m324_desc = {
    N64_GAME_MP3,
    24,
    324,
    DATADIR_M324,
    m324_data_nums,
    M324_DATA_COUNT,
    0x801059A0U,
    0x8010ABB0U,
    0x8010ABB0U,
    0x8010AEB0U,
    0x8010AEB0U,
    0x8010AEF0U,
    0x801059A0U,
    m324_data_img,
    768U,
    m324_dispatch
};

static void m324_sample_pad(s32 pad_idx)
{
    u16 a_btn;
    u16 a_down;
    u16 spin_btn;
    u16 spin_down;
    u8 a_now;
    u8 spin_now;

    a_btn = (u16)(HuPadBtn[pad_idx] & PAD_BUTTON_A);
    a_down = (u16)(HuPadBtnDown[pad_idx] & PAD_BUTTON_A);
    a_now = (a_btn != 0U) ? 1U : 0U;
    if ((a_now != 0U && m324_prev_a[pad_idx] == 0U) || a_down != 0U) {
        m324_a_down_latch[pad_idx] = 1U;
    }
    m324_prev_a[pad_idx] = a_now;

    spin_btn = (u16)(HuPadBtn[pad_idx] & (PAD_TRIGGER_R | PAD_TRIGGER_Z | PAD_TRIGGER_L));
    spin_down = (u16)(HuPadBtnDown[pad_idx] & (PAD_TRIGGER_R | PAD_TRIGGER_Z | PAD_TRIGGER_L));

    if (m324_trig_r_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigR[pad_idx] >= M324_TRIG_PRESS_THRESH) {
            m324_trig_r_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigR[pad_idx] <= M324_TRIG_RELEASE_THRESH) {
            m324_trig_r_on[pad_idx] = 0U;
        }
    }

    if (m324_trig_l_on[pad_idx] == 0U) {
        if ((u32)HuPadTrigL[pad_idx] >= M324_TRIG_PRESS_THRESH) {
            m324_trig_l_on[pad_idx] = 1U;
        }
    } else {
        if ((u32)HuPadTrigL[pad_idx] <= M324_TRIG_RELEASE_THRESH) {
            m324_trig_l_on[pad_idx] = 0U;
        }
    }

    spin_now = (spin_btn != 0U || m324_trig_r_on[pad_idx] != 0U || m324_trig_l_on[pad_idx] != 0U) ? 1U : 0U;
    if ((spin_now != 0U && m324_prev_spin[pad_idx] == 0U) || spin_down != 0U) {
        m324_spin_down_latch[pad_idx] = 1U;
    }
    m324_prev_spin[pad_idx] = spin_now;
}

/* 60 Hz sampler running before N64TickObjFunc so brief A-button high-jump taps
 * and R/Z/L midair spin taps between 30 Hz N64 ticks are never dropped. */
static void m324_pad_poll_func(OMOBJ *object)
{
    s32 p;

    (void)object;
    if (m324_pad_poll_tick != N64FrameCount) {
        for (p = 0; p < 4; p++) {
            m324_a_down_latch[p] = 0U;
            m324_spin_down_latch[p] = 0U;
        }
        m324_pad_poll_tick = N64FrameCount;
    }
    for (p = 0; p < 4; p++) {
        m324_sample_pad(p);
    }
}

/* Merge 60 Hz latched A (0x8000) and R/Z/L spin (0x2000) presses into the
 * player's per-tick N64 btn_down word. */
void m324_apply_latched_input(N64CpuCtx *ctx, s32 pad_idx, u32 down_vaddr)
{
    u16 down;

    if (pad_idx < 0 || pad_idx >= 4) {
        return;
    }
    if (!m324_pad_poll_active) {
        m324_sample_pad(pad_idx);
    }
    down = (u16)n64_rd16u(ctx, down_vaddr);
    if (m324_a_down_latch[pad_idx] != 0U) {
        down = (u16)(down | 0x8000U);
        m324_a_down_latch[pad_idx] = 0U;
    }
    if (m324_spin_down_latch[pad_idx] != 0U) {
        down = (u16)(down | 0x2000U);
        m324_spin_down_latch[pad_idx] = 0U;
    }
    n64_wr16(ctx, down_vaddr, down);
}

/* Buffer human A-button presses for a few ticks before landing and on the
 * exact launch tick (bounce_state == 4) so high jumps feel responsive on GC/Dolphin. */
void m324_buffer_high_jump(N64CpuCtx *ctx, u32 work_vaddr, u32 btn_down)
{
    s32 p;
    u16 bounce_state;

    if (work_vaddr == 0U) {
        return;
    }
    p = (s32)n64_rd16u(ctx, work_vaddr);
    if (p < 0 || p >= 4 || GWPlayerCfg[p].iscom != 0) {
        return;
    }
    if ((btn_down & 0x8000U) != 0U) {
        m324_a_buf[p] = M324_HIGH_JUMP_BUF_TICKS;
    } else if (m324_a_buf[p] > 0U) {
        m324_a_buf[p]--;
    }
    bounce_state = (u16)n64_rd16u(ctx, work_vaddr + 0x04U);
    if (m324_a_buf[p] > 0U && (bounce_state == 2U || bounce_state == 4U)) {
        n64_wr16(ctx, work_vaddr + 0x0CU, 1U);
        m324_a_buf[p] = 0U;
    }
}

/* Display the 320x240 sky backdrop esprite (0x00390002 / ATB slot 17) on the
 * background layer behind 3D geometry. On N64, omOutViewEyeTgt draws it via
 * callback 0x8004BCE4 (currently a no-op in mp3_abi.c) after EsprDispOff hides it. */
void m324_setup_bg_sprite(s16 espr_slot)
{
    N64AbiState *st;
    s16 grp;

    st = N64AbiStateGet();
    if (st == NULL || espr_slot < 0 || espr_slot >= st->espr_cnt) {
        return;
    }
    grp = st->esprs[espr_slot].mp4_spr_grp;
    if (grp < 0) {
        return;
    }
    HuSprGrpDrawNoSet(grp, 0x7F);
    HuSprDrawNoSet(grp, 0, 0x7F);
    HuSprPriSet(grp, 0, 0x7FFF);
    HuSprPosSet(grp, 0, N64_SCR_X(160.0f), N64_SCR_Y(120.0f));
    HuSprScaleSet(grp, 0, 1.8f, 2.0f);
    HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
}

/* Mark flat 4-vertex XY billboard quads (e.g., pogo ball mesh o7 in slots 3..10
 * and collision stars in slot 12) with HSF_MATERIAL_BBOARD | HSF_MATERIAL_NOCULL
 * while leaving true 3D meshes (pogo shaft o5, handlebar o6) untouched. */
void m324_enable_flat_billboards(s16 hmf_id)
{
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;
    s32 oi;

    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        HSFOBJECT *obj;
        HSFBUFFER *vbuf;
        Vec *verts;
        s32 vi;
        s32 flat_xy;

        obj = &hsf->object[oi];
        if (obj->type != HSF_OBJ_MESH) {
            continue;
        }
        vbuf = obj->mesh.vertex;
        if (vbuf == NULL || vbuf->data == NULL || vbuf->count != 4) {
            continue;
        }
        verts = (Vec *)vbuf->data;
        flat_xy = 1;
        for (vi = 0; vi < 4; vi++) {
            if (verts[vi].z > 0.01f || verts[vi].z < -0.01f) {
                flat_xy = 0;
                break;
            }
        }
        if (flat_xy) {
            obj->flags |= (HSF_MATERIAL_BBOARD | HSF_MATERIAL_NOCULL);
        }
    }
}

void ObjectSetup(void)
{
    s32 i;
    HUPROCESS *objman;

    for (i = 0; i < 4; i++) {
        m324_prev_a[i] = 0U;
        m324_a_down_latch[i] = 0U;
        m324_prev_spin[i] = 0U;
        m324_spin_down_latch[i] = 0U;
        m324_trig_r_on[i] = 0U;
        m324_trig_l_on[i] = 0U;
        m324_a_buf[i] = 0U;
    }
    m324_pad_poll_tick = 0U;
    m324_pad_poll_active = 0;

    N64DataSetup(m324_desc.data_dir, m324_desc.data_nums, m324_desc.data_count);
    if (N64RecompInit(&m324_mem, &m324_cpu, &m324_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m324_desc.game, m324_desc.ovl_id, N64_ABI_KIND_4P, m324_desc.entry_addr);
    objman = N64ObjManGet();
    if (objman != NULL) {
        if (omAddObjEx(objman, 50, 0, 0, -1, m324_pad_poll_func) != NULL) {
            m324_pad_poll_active = 1;
        }
    }
}
