/* Auto-generated N64 overlay runtime glue for MP3 ovl 5 (m305: Crazy Cogs) */
#include "n64mg/n64_abi.h"
#include "datadir_enum.h"
#include "m305_files.inc"

extern int m305_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m305_data_img[384];

static N64RecompCtx m305_mem;
static N64CpuCtx m305_cpu;

/* Bullet Bill smoke pool: stop looping & auto-hide once one-shot anim ends */
#define M305_SMOKE_MAX 8
static s16 m305_smoke_mp4[M305_SMOKE_MAX];
static s16 m305_smoke_hmf[M305_SMOKE_MAX];
static s16 m305_smoke_ttl[M305_SMOKE_MAX];
static s32 m305_smoke_cnt;

void m305_on_smoke_created(N64CpuCtx *ctx, s16 hmf_id)
{
    N64AbiState *st;
    s16 mp4_mdl;

    (void)ctx;
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    Hu3DModelAttrSet(mp4_mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(mp4_mdl, HU3D_MOTATTR_LOOP);
    if (m305_smoke_cnt < M305_SMOKE_MAX) {
        m305_smoke_hmf[m305_smoke_cnt] = hmf_id;
        m305_smoke_mp4[m305_smoke_cnt] = mp4_mdl;
        m305_smoke_ttl[m305_smoke_cnt] = 0;
        m305_smoke_cnt++;
    }
}

void m305_on_smoke_trigger(N64CpuCtx *ctx, s16 hmf_id)
{
    N64AbiState *st;
    s32 i;

    (void)ctx;
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    for (i = 0; i < m305_smoke_cnt; i++) {
        if (m305_smoke_hmf[i] == hmf_id) {
            Hu3DModelAttrReset(m305_smoke_mp4[i], HU3D_ATTR_DISPOFF);
            Hu3DModelAttrReset(m305_smoke_mp4[i], HU3D_MOTATTR_LOOP);
            Hu3DMotionTimeSet(m305_smoke_mp4[i], 0.0f);
            /* Embedded smoke anim is 46 frames played at 2.0x speed (~23 frames) */
            m305_smoke_ttl[i] = 24;
            return;
        }
    }
}

static void m305_smoke_tick(void)
{
    s32 i;

    for (i = 0; i < m305_smoke_cnt; i++) {
        if (m305_smoke_ttl[i] > 0) {
            m305_smoke_ttl[i]--;
            if (m305_smoke_ttl[i] == 0) {
                Hu3DModelAttrSet(m305_smoke_mp4[i], HU3D_ATTR_DISPOFF);
            }
        }
    }
}

static int m305_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    if (addr == 0x801059A0U) {
        m305_smoke_cnt = 0;
    }
    if (addr == 0x80106204U || addr == 0x80106210U || addr == 0x8010621CU ||
        addr == 0x80106228U || addr == 0x80106234U) {
        m305_smoke_tick();
    }
    return m305_dispatch(ctx, addr);
}

static const N64OvlDesc m305_desc = {
    N64_GAME_MP3,
    5,
    305,
    DATADIR_M305,
    m305_data_nums,
    M305_DATA_COUNT,
    0x801059A0U,
    0x8010B810U,
    0x8010B810U,
    0x8010B990U,
    0x8010B990U,
    0x8010DEC0U,
    0x801059A0U,
    m305_data_img,
    384U,
    m305_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m305_desc.data_dir, m305_desc.data_nums, m305_desc.data_count);
    if (N64RecompInit(&m305_mem, &m305_cpu, &m305_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m305_desc.game, m305_desc.ovl_id, N64_ABI_KIND_1V3, m305_desc.entry_addr);
}
