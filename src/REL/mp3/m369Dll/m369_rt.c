/* Auto-generated N64 overlay runtime glue for MP3 ovl 69 (m369: Game Guy's Sweet Surprise) */
#include "n64mg/n64_abi.h"
#include "game/data.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "dolphin.h"
#include "datadir_enum.h"
#include "m369_files.inc"

extern int m369_dispatch(N64CpuCtx *ctx, u32 addr);
extern const u8 m369_data_img[736];

static N64RecompCtx m369_mem;
static N64CpuCtx m369_cpu;

static ANIMDATA *m369_chomp_eye_atb = NULL;

/* Pre-emptive fix: Chain Chomp (0x000A00D9) renders grey because its untextured body
 * material uses neutral grey defaults and 0x800A00E5 eyes are applied via stubbed 0x800323CC. */
void m369_chomp_tex_set(N64CpuCtx *ctx)
{
    u32 data_ptr;
    u32 hmf_base;
    s32 i;
    s16 hmf_id;
    N64AbiState *st;
    s16 mp4_mdl;
    HSFDATA *hsf;

    data_ptr = ctx->r[4];
    hmf_base = n64_rd32(ctx, 0x800D03F8U);
    hmf_id = -1;
    if (hmf_base != 0U) {
        for (i = 0; i < N64_ABI_HMF_MAX; i++) {
            if (n64_rd32(ctx, hmf_base + (u32)i * N64_HMF_STRIDE + 0x64U) == data_ptr) {
                hmf_id = (s16)i;
                break;
            }
        }
    }
    st = N64AbiStateGet();
    if (st != NULL && hmf_id >= 0 && hmf_id < N64_ABI_HMF_MAX && st->hmfs[hmf_id].used) {
        mp4_mdl = st->hmfs[hmf_id].mp4_mdl;
        if (mp4_mdl >= 0 && mp4_mdl < HU3D_MODEL_MAX) {
            hsf = Hu3DData[mp4_mdl].hsf;
            if (hsf != NULL && hsf != (HSFDATA *)-1) {
                if (hsf->material != NULL) {
                    for (i = 0; i < hsf->materialNum; i++) {
                        HSFMATERIAL *mat = &hsf->material[i];
                        if (mat->attrNum == 0) {
                            /* Keep mat->vtxMode untouched (vtxMode == 5 has compiled
                             * GXColor1x16 indices in dispList; mutating it to 1
                             * desyncs the GX FIFO with Unknown Opcode 0x09). */
                            mat->litColor[0] = 28;
                            mat->litColor[1] = 28;
                            mat->litColor[2] = 36;
                            mat->color[0] = 16;
                            mat->color[1] = 16;
                            mat->color[2] = 22;
                            mat->shadowColor[0] = 6;
                            mat->shadowColor[1] = 6;
                            mat->shadowColor[2] = 10;
                            mat->refAlpha = 0.0f;
                            mat->unk2C = 1.0f;
                        }
                    }
                }
                if (hsf->object != NULL && hsf->material != NULL) {
                    for (i = 0; i < hsf->objectNum; i++) {
                        HSFOBJECT *obj = &hsf->object[i];
                        if (obj->type == HSF_OBJ_MESH && obj->mesh.color != NULL &&
                            obj->mesh.color->data != NULL && obj->mesh.color->count > 0 &&
                            obj->mesh.face != NULL && obj->mesh.face->data != NULL &&
                            obj->mesh.face->count > 0) {
                            HSFFACE *faces = (HSFFACE *)obj->mesh.face->data;
                            s32 fi;
                            s32 has_untex = 0;
                            s32 has_tex = 0;
                            for (fi = 0; fi < obj->mesh.face->count; fi++) {
                                s32 midx = faces[fi].mat & 0xFFF;
                                if (midx >= 0 && midx < hsf->materialNum) {
                                    if (hsf->material[midx].attrNum == 0) {
                                        has_untex = 1;
                                    } else {
                                        has_tex = 1;
                                    }
                                }
                            }
                            if (has_untex && !has_tex) {
                                u8 *cdata = (u8 *)obj->mesh.color->data;
                                s32 ci;
                                for (ci = 0; ci < obj->mesh.color->count; ci++) {
                                    cdata[ci * 4 + 0] = 24;
                                    cdata[ci * 4 + 1] = 24;
                                    cdata[ci * 4 + 2] = 34;
                                }
                                DCFlushRange(cdata, (u32)(obj->mesh.color->count * 4));
                            }
                        }
                    }
                }
                if (m369_chomp_eye_atb == NULL) {
                    s32 dnum = N64ModelDataNumQuiet((s32)0x800A00E5U);
                    void *raw = (dnum >= 0) ? HuDataSelHeapReadNum(dnum, HU_MEMNUM_OVL, HEAP_DVD) : NULL;
                    if (raw != NULL) {
                        m369_chomp_eye_atb = HuSprAnimRead(raw);
                    }
                }
                if (m369_chomp_eye_atb != NULL && m369_chomp_eye_atb->bmp != NULL &&
                    m369_chomp_eye_atb->bmpNum > 0 && hsf->bitmap != NULL && hsf->bitmapNum > 2) {
                    ANIMBMP *sb = &m369_chomp_eye_atb->bmp[0];
                    HSFBITMAP *db = &hsf->bitmap[2];
                    u8 fmt = (u8)(sb->dataFmt & ANIM_BMP_FMTMASK);
                    if (fmt == ANIM_BMP_RGB5A3 || fmt == ANIM_BMP_RGB5A3_DUPE) {
                        db->dataFmt = 5;
                        db->pixSize = 16;
                    } else if (fmt == ANIM_BMP_RGBA8) {
                        db->dataFmt = 6;
                        db->pixSize = 32;
                    } else if (fmt == ANIM_BMP_C8) {
                        db->dataFmt = 9;
                        db->pixSize = 8;
                        db->palSize = sb->palNum;
                        db->palData = (u16 *)sb->palData;
                    }
                    db->sizeX = sb->sizeX;
                    db->sizeY = sb->sizeY;
                    db->data = sb->data;
                    GXInvalidateTexAll();
                }
            }
        }
    }
    ctx->r[2] = 0U;
}

static const N64OvlDesc m369_desc = {
    N64_GAME_MP3,
    69,
    369,
    DATADIR_M369,
    m369_data_nums,
    M369_DATA_COUNT,
    0x801059A0U,
    0x8010CB70U,
    0x8010CB70U,
    0x8010CE50U,
    0x8010CE50U,
    0x8010D100U,
    0x801059A0U,
    m369_data_img,
    736U,
    m369_dispatch
};

void ObjectSetup(void)
{
    m369_chomp_eye_atb = NULL;
    N64DataSetup(m369_desc.data_dir, m369_desc.data_nums, m369_desc.data_count);
    HuDataDirRead(DATA_MAKE_NUM(m369_desc.data_dir, 0));
    if (N64RecompInit(&m369_mem, &m369_cpu, &m369_desc, NULL) != 0) {
        return;
    }
    N64AbiRunEx(m369_desc.game, m369_desc.ovl_id, N64_ABI_KIND_1P, m369_desc.entry_addr);
}
