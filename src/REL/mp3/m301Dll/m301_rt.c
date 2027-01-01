/* Auto-generated N64 overlay runtime glue for MP3 ovl 1 (m301: Hand, Line and Sinker) */
#include "n64mg/n64_abi.h"
#include "string.h"
#include "datadir_enum.h"
#include "m301_files.inc"

extern int m301_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m301_data_img[480];

static N64RecompCtx m301_mem;
static N64CpuCtx m301_cpu;

/* Fishing rod & lure-line upright alignment + real MP4 character heads on fish */
static s16 m301_solo_hmf = -1;
static s16 m301_rod_hmf = -1;
static s16 m301_lure_hmf = -1;
static u32 m301_solo_obj;

static s16 m301_fish_hmf[4];
static s16 m301_head_mp4[4];
static u8 m301_fish_done[4];

static f32 m301_rd_f32(N64CpuCtx *ctx, u32 addr)
{
    union {
        u32 u;
        f32 f;
    } cvt;

    cvt.u = n64_rd32(ctx, addr);
    return cvt.f;
}

static s32 m301_has_sub(const char *s, const char *sub)
{
    const char *p;
    const char *q;

    if (s == NULL || sub == NULL || *sub == '\0') {
        return 0;
    }
    for (; *s != '\0'; s++) {
        p = s;
        q = sub;
        while (*q != '\0' && *p == *q) {
            p++;
            q++;
        }
        if (*q == '\0') {
            return 1;
        }
    }
    return 0;
}

static s32 m301_name_is_head(const char *nm, const char *head_hook)
{
    if (nm == NULL) {
        return 0;
    }
    if (head_hook != NULL && strcmp(nm, head_hook) == 0) {
        return 1;
    }
    if (m301_has_sub(nm, "head") || m301_has_sub(nm, "Head") ||
        m301_has_sub(nm, "HEAD") || m301_has_sub(nm, "face") ||
        m301_has_sub(nm, "Face") || m301_has_sub(nm, "hat") ||
        m301_has_sub(nm, "Hat") || m301_has_sub(nm, "cap") ||
        m301_has_sub(nm, "Cap") || m301_has_sub(nm, "hair") ||
        m301_has_sub(nm, "Hair") || m301_has_sub(nm, "ear") ||
        m301_has_sub(nm, "Ear") || m301_has_sub(nm, "eye") ||
        m301_has_sub(nm, "Eye") || m301_has_sub(nm, "nose") ||
        m301_has_sub(nm, "jaw") || m301_has_sub(nm, "mouth") ||
        m301_has_sub(nm, "crown") || m301_has_sub(nm, "helmet") ||
        m301_has_sub(nm, "beak") || m301_has_sub(nm, "snout")) {
        return 1;
    }
    return 0;
}

static s32 m301_obj_under_head(HSFOBJECT *obj, const char *head_hook)
{
    HSFOBJECT *cur;
    s32 depth;

    cur = obj;
    for (depth = 0; cur != NULL && depth < 16; depth++) {
        if (m301_name_is_head(cur->name, head_hook)) {
            return 1;
        }
        cur = cur->mesh.parent;
    }
    return 0;
}

/* Hide body meshes of an MP4 character model so only its real head remains */
static void m301_isolate_char_head(s16 mp4_mdl, s16 chr)
{
    HSFDATA *hsf;
    const char *head_hook;
    s32 oi;
    s32 kept;

    if (mp4_mdl < 0 || mp4_mdl >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mp4_mdl].hsf;
    if (hsf == NULL || hsf == (HSFDATA *)-1 || hsf->object == NULL) {
        return;
    }
    head_hook = CharHookNameGet((s32)chr, CHAR_HOOK_HEAD);
    kept = 0;
    for (oi = 0; oi < hsf->objectNum; oi++) {
        if (hsf->object[oi].type == HSF_OBJ_MESH && m301_obj_under_head(&hsf->object[oi], head_hook)) {
            kept++;
        }
    }
    if (kept == 0) {
        return;
    }
    for (oi = 0; oi < hsf->objectNum; oi++) {
        if (hsf->object[oi].type == HSF_OBJ_MESH && !m301_obj_under_head(&hsf->object[oi], head_hook)) {
            hsf->object[oi].mesh.base.scale.x = 0.0f;
            hsf->object[oi].mesh.base.scale.y = 0.0f;
            hsf->object[oi].mesh.base.scale.z = 0.0f;
            hsf->object[oi].mesh.curr.scale.x = 0.0f;
            hsf->object[oi].mesh.curr.scale.y = 0.0f;
            hsf->object[oi].mesh.curr.scale.z = 0.0f;
        }
    }
}

/* Called right after fishing rod (0x00220006) attaches to solo player at L799 */
void m301_on_rod_attached(N64CpuCtx *ctx, u32 obj_vaddr)
{
    N64AbiState *st;
    u32 mdl_va;
    s16 solo_id;
    s16 rod_id;
    s16 lure_id;
    s16 solo_mp4;
    s32 chr;
    const char *hname;
    HSFOBJECT *hobj;

    st = N64AbiStateGet();
    if (st == NULL || obj_vaddr == 0U) {
        return;
    }
    mdl_va = n64_rd32(ctx, obj_vaddr + 0x40U);
    if (mdl_va == 0U) {
        return;
    }
    solo_id = (s16)n64_rd16s(ctx, mdl_va);
    rod_id = (s16)n64_rd16s(ctx, mdl_va + 0x02U);
    lure_id = (s16)n64_rd16s(ctx, mdl_va + 0x06U);
    m301_solo_obj = obj_vaddr;
    m301_solo_hmf = solo_id;
    m301_rod_hmf = rod_id;
    m301_lure_hmf = lure_id;

    if (solo_id >= 0 && solo_id < N64_ABI_HMF_MAX && st->hmfs[solo_id].used) {
        solo_mp4 = st->hmfs[solo_id].mp4_mdl;
        chr = (s32)st->hmfs[solo_id].char_no;
        if (solo_mp4 >= 0 && solo_mp4 < HU3D_MODEL_MAX && chr >= 0) {
            hname = CharHookNameGet(chr, CHAR_HOOK_HAND_R);
            if (hname != NULL) {
                hobj = Hu3DModelObjPtrGet(solo_mp4, (char *)hname);
                if (hobj != NULL && hobj->constData != NULL) {
                    ((HSFCONSTDATA *)hobj->constData)->attr |= HU3D_CONST_MP7_UPRIGHT;
                }
            }
        }
    }
}

/* Keep rod & lure line cleanly aligned with solo player's aim yaw, and swap
 * fish N64 heads (o9) for real MP4 playable character heads (including guests). */
static void m301_frame_sync(N64CpuCtx *ctx)
{
    N64AbiState *st;
    s32 hi;
    s32 p;

    st = N64AbiStateGet();
    if (st == NULL || !st->initialized) {
        return;
    }

    /* Keep fishing rod upright & aligned to solo player aim angle */
    if (m301_solo_obj != 0U && m301_rod_hmf >= 0 && m301_rod_hmf < N64_ABI_HMF_MAX &&
        st->hmfs[m301_rod_hmf].used) {
        s16 rod_mp4 = st->hmfs[m301_rod_hmf].mp4_mdl;
        f32 px = m301_rd_f32(ctx, m301_solo_obj + 0x18U);
        f32 py = m301_rd_f32(ctx, m301_solo_obj + 0x1CU);
        f32 pz = m301_rd_f32(ctx, m301_solo_obj + 0x20U);
        f32 yaw = m301_rd_f32(ctx, m301_solo_obj + 0x28U);
        if (rod_mp4 >= 0 && rod_mp4 < HU3D_MODEL_MAX) {
            Hu3DModelPosSet(rod_mp4, px, py + 45.0f, pz);
            Hu3DModelRotSet(rod_mp4, 0.0f, yaw, 0.0f);
        }
    }

    /* Detect fish character models (0x0022000C..0x00220013), hide N64 head o9,
     * and attach each player's actual MP4 character head (including guests). */
    for (hi = 0; hi < N64_ABI_HMF_MAX; hi++) {
        s32 num;
        s32 n64_chr;
        s32 match_p;
        s16 fmp4;
        HSFDATA *fhsf;

        if (!st->hmfs[hi].used) {
            continue;
        }
        num = st->hmfs[hi].n64_num;
        if (num < 0x0022000C || num > 0x00220013) {
            continue;
        }
        /* Check if already tracked */
        match_p = -1;
        for (p = 0; p < 4; p++) {
            if (m301_fish_done[p] && m301_fish_hmf[p] == (s16)hi) {
                match_p = p;
                break;
            }
        }
        if (match_p < 0) {
            n64_chr = num - 0x0022000C;
            for (p = 0; p < 4; p++) {
                u8 grp = (u8)n64_rd8u(ctx, 0x800D1108U + (u32)p * 0x38U);
                u8 pchr = (u8)n64_rd8u(ctx, 0x800D110BU + (u32)p * 0x38U);
                if (grp != 0U && !m301_fish_done[p] && (s32)pchr == n64_chr) {
                    match_p = p;
                    break;
                }
            }
            if (match_p < 0) {
                for (p = 0; p < 4; p++) {
                    u8 grp = (u8)n64_rd8u(ctx, 0x800D1108U + (u32)p * 0x38U);
                    if (grp != 0U && !m301_fish_done[p]) {
                        match_p = p;
                        break;
                    }
                }
            }
            if (match_p >= 0) {
                s16 real_chr = GWPlayerCfg[match_p].character;
                m301_fish_hmf[match_p] = (s16)hi;
                m301_fish_done[match_p] = 1U;
                m301_head_mp4[match_p] = -1;

                fmp4 = st->hmfs[hi].mp4_mdl;
                if (fmp4 >= 0 && fmp4 < HU3D_MODEL_MAX) {
                    fhsf = Hu3DData[fmp4].hsf;
                    /* Hide standalone N64 head sub-object (obj[3] = mp3_34_XX_o9) */
                    if (fhsf != NULL && fhsf != (HSFDATA *)-1 && fhsf->object != NULL &&
                        fhsf->objectNum > 3) {
                        fhsf->object[3].mesh.base.scale.x = 0.0f;
                        fhsf->object[3].mesh.base.scale.y = 0.0f;
                        fhsf->object[3].mesh.base.scale.z = 0.0f;
                        fhsf->object[3].mesh.curr.scale.x = 0.0f;
                        fhsf->object[3].mesh.curr.scale.y = 0.0f;
                        fhsf->object[3].mesh.curr.scale.z = 0.0f;
                    }
                }
                if (real_chr >= 0 && real_chr < CHARNO_MAX) {
                    s16 hmdl = N64ChrModelCreate(real_chr);
                    if (hmdl >= 0 && hmdl < HU3D_MODEL_MAX) {
                        m301_isolate_char_head(hmdl, real_chr);
                        Hu3DModelScaleSet(hmdl, 0.9f, 0.9f, 0.9f);
                        m301_head_mp4[match_p] = hmdl;
                    }
                }
            }
        }
    }

    /* Sync each real MP4 character head to its fish body's live transform */
    for (p = 0; p < 4; p++) {
        s16 fhmf = m301_fish_hmf[p];
        s16 hmp4 = m301_head_mp4[p];
        s16 fmp4;

        if (!m301_fish_done[p] || hmp4 < 0 || hmp4 >= HU3D_MODEL_MAX ||
            fhmf < 0 || fhmf >= N64_ABI_HMF_MAX || !st->hmfs[fhmf].used) {
            continue;
        }
        fmp4 = st->hmfs[fhmf].mp4_mdl;
        if (fmp4 < 0 || fmp4 >= HU3D_MODEL_MAX) {
            continue;
        }
        if ((Hu3DData[fmp4].attr & HU3D_ATTR_DISPOFF) != 0U) {
            Hu3DModelAttrSet(hmp4, HU3D_ATTR_DISPOFF);
        } else {
            f32 fx = Hu3DData[fmp4].pos.x;
            f32 fy = Hu3DData[fmp4].pos.y;
            f32 fz = Hu3DData[fmp4].pos.z;
            f32 ry = Hu3DData[fmp4].rot.y;
            f32 rx = Hu3DData[fmp4].rot.x;
            f32 rz = Hu3DData[fmp4].rot.z;
            Hu3DModelAttrReset(hmp4, HU3D_ATTR_DISPOFF);
            Hu3DModelPosSet(hmp4, fx, fy - 42.0f, fz);
            Hu3DModelRotSet(hmp4, rx, ry, rz);
        }
    }
}

static int m301_dispatch_wrap(N64CpuCtx *ctx, u32 addr)
{
    int ret;
    s32 i;

    if (addr == 0x801059A0U) {
        m301_solo_hmf = -1;
        m301_rod_hmf = -1;
        m301_lure_hmf = -1;
        m301_solo_obj = 0U;
        for (i = 0; i < 4; i++) {
            m301_fish_hmf[i] = -1;
            m301_head_mp4[i] = -1;
            m301_fish_done[i] = 0U;
        }
    }
    ret = m301_dispatch(ctx, addr);
    if (addr == 0x8010689CU) {
        m301_frame_sync(ctx);
    }
    return ret;
}

static const N64OvlDesc m301_desc = {
    N64_GAME_MP3,
    1,
    301,
    DATADIR_M301,
    m301_data_nums,
    M301_DATA_COUNT,
    0x801059A0U,
    0x8010BF00U,
    0x8010BF00U,
    0x8010C0E0U,
    0x8010C0E0U,
    0x8010C1A0U,
    0x801059A0U,
    m301_data_img,
    480U,
    m301_dispatch_wrap
};

void ObjectSetup(void)
{
    N64DataSetup(m301_desc.data_dir, m301_desc.data_nums, m301_desc.data_count);
    if (N64RecompInit(&m301_mem, &m301_cpu, &m301_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m301_desc.game, m301_desc.ovl_id, N64_ABI_KIND_1V3, m301_desc.entry_addr);
}
