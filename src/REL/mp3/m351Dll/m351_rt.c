/* Auto-generated N64 overlay runtime glue for MP3 ovl 51 (m351: End of the Line) */
#include "n64mg/n64_abi.h"
#include "game/hsfman.h"
#include "datadir_enum.h"
#include "m351_files.inc"

extern int m351_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m351_data_img[400];

static N64RecompCtx m351_mem;
static N64CpuCtx m351_cpu;

/* Fix HMF-to-HSF sibling-parenting bug on stage chunks (0x00540002, 0x00540003, 0x00540009):
 * obj[1] (ground) is at pos.y = -1650.0f while scenery/cliff/tunnel nodes (obj[4..N]) were
 * reparented to root obj[0] instead of obj[1], leaving the tunnels floating +1650 units up.
 * Shift every flattened high node down by obj[1].base.pos.y while keeping ground-level obj[13] intact. */
void m351_model_load_stage(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s16 hmf_id;
    s16 mp4_mdl;
    HSFDATA *hsf;
    f32 dy;
    s32 oi;

    n64_call_sys(ctx, 0x8000B108U);
    hmf_id = (s16)(ctx->r[2] & 0xFFFFU);
    st = N64AbiStateGet();
    if (st == NULL || hmf_id < 0 || hmf_id >= N64_ABI_HMF_MAX || !st->hmfs[hmf_id].used) {
        return;
    }
    mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL || hsf->objectNum < 5) {
        return;
    }
    dy = hsf->object[1].mesh.base.pos.y;
    if (dy > -500.0f) {
        return;
    }
    for (oi = 4; oi < hsf->objectNum; oi++) {
        HSFOBJECT *o = &hsf->object[oi];
        f32 sample_y = o->mesh.base.pos.y;
        if (o->mesh.parent != &hsf->object[0]) {
            continue;
        }
        if (sample_y <= 500.0f && o->mesh.vertex != NULL &&
            o->mesh.vertex->count > 0 && o->mesh.vertex->data != NULL) {
            Vec *vtx = (Vec *)o->mesh.vertex->data;
            sample_y += vtx[0].y;
        }
        if (sample_y > 500.0f) {
            o->mesh.base.pos.y += dy;
            o->mesh.curr.pos.y += dy;
        }
    }
}

static const N64OvlDesc m351_desc = {
    N64_GAME_MP3,
    51,
    351,
    DATADIR_M351,
    m351_data_nums,
    M351_DATA_COUNT,
    0x801059A0U,
    0x8010C5A0U,
    0x8010C5A0U,
    0x8010C730U,
    0x8010C730U,
    0x8010C7E0U,
    0x801059A0U,
    m351_data_img,
    400U,
    m351_dispatch
};

void ObjectSetup(void)
{
    N64DataSetup(m351_desc.data_dir, m351_desc.data_nums, m351_desc.data_count);
    if (N64RecompInit(&m351_mem, &m351_cpu, &m351_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m351_desc.game, m351_desc.ovl_id, N64_ABI_KIND_DUEL, m351_desc.entry_addr);
}
