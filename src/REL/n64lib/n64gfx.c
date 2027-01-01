/* Shared N64 display list interpreter over GameCube GX.
 *
 * Supports both F3DEX1 (Mario Party 1) and F3DEX2 (Mario Party 2 / 3) microcodes:
 *  - Full RDP 2D pipeline (G_TEXRECT, G_TEXRECTFLIP, G_FILLRECT, tile/block/TLUT loads,
 *    RGBA/CI/IA/I texel decoding, 1-cycle & 2-cycle combiner -> TEV, alpha blend/compare)
 *  - Basic 3D RSP pipeline (G_MTX, G_POPMTX, G_VTX, G_MODIFYVTX, G_TRI1, G_TRI2, G_QUAD,
 *    G_LINE3D, G_TEXTURE, G_GEOMETRYMODE / G_SETGEOMETRYMODE / G_CLEARGEOMETRYMODE,
 *    G_MOVEMEM viewport) with a 16-deep modelview matrix stack, 4-deep projection stack,
 *    and 64-vertex buffer -> GXBegin(GX_TRIANGLES, ...).
 *  - Compact 48-slot LRU RGBA8 texture cache freed cleanly in N64GfxClose().
 */
#include "n64mg/n64lib.h"
#include "game/hsfman.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/init.h"
#include "dolphin.h"
#include "string.h"

#define _LANGUAGE_C
#define F3DEX_GBI_2
#include "mp3/PR/gbi.h"

#define N64_GFX_BG_MAX   3072
#define N64_GFX_FG_MAX   3072
#define N64_GFX_CB_MAX   8
#define N64_GFX_CB_LIST  2048
#define N64_GFX_CAMS     4
#define N64_GFX_TEX_MAX       128 /* LRU cache (covers 72+ tile dynamic backgrounds) */
#define N64_GFX_TEX_HASH_SIZE 256 /* open-addressed hash table (2x cache size) */
#define N64_GFX_TEX_HASH_MASK (N64_GFX_TEX_HASH_SIZE - 1)
#define N64_PAL_MEMO_SIZE     16  /* per-DL palette hash memo */
#define N64_PAL_MEMO_MASK     (N64_PAL_MEMO_SIZE - 1)
#define N64_TRI_BATCH_MAX     192 /* 64 triangles * 3 vertex indices */
#define N64_MV_STACK_MAX      16
#define N64_PR_STACK_MAX      4
#define N64_VTX_BUF_MAX       64

/* Explicit F3DEX1 opcodes (not identical to F3DEX2) */
#define F3D1_SPNOOP          0x00
#define F3D1_MTX             0x01
#define F3D1_MOVEMEM         0x03
#define F3D1_VTX             0x04
#define F3D1_DL              0x06
#define F3D1_NOOP            0xC0
#define F3D1_TRI1            0xBF
#define F3D1_CULLDL          0xBE
#define F3D1_POPMTX          0xBD
#define F3D1_MOVEWORD        0xBC
#define F3D1_TEXTURE         0xBB
#define F3D1_SETOTHERMODE_H  0xBA
#define F3D1_SETOTHERMODE_L  0xB9
#define F3D1_ENDDL           0xB8
#define F3D1_SETGEOMETRYMODE 0xB7
#define F3D1_CLEARGEOMMODE   0xB6
#define F3D1_LINE3D          0xB5
#define F3D1_RDPHALF_1       0xB4
#define F3D1_RDPHALF_2       0xB3
#define F3D1_MODIFYVTX       0xB2
#define F3D1_TRI2            0xB1
#define F3D1_BRANCH_Z        0xB0
#define F3D1_LOAD_UCODE      0xAF

/* F3DEX1 geometry mode bits that differ from F3DEX2 */
#define F3D1_CULL_FRONT      0x00001000
#define F3D1_CULL_BACK       0x00002000
#define F3D2_CULL_FRONT      0x00000200
#define F3D2_CULL_BACK       0x00000400

/* F3DEX1 vs F3DEX2 matrix flags */
#define F3D1_MTX_PROJECTION  0x01
#define F3D1_MTX_LOAD        0x02
#define F3D1_MTX_PUSH        0x04
#define F3D2_MTX_PUSH        0x01
#define F3D2_MTX_LOAD        0x02
#define F3D2_MTX_PROJECTION  0x04

typedef void (*N64GfxFunc)(N64GfxCmd **, s32, s32);

typedef struct {
    s16 model;
    N64GfxFunc func;
    N64GfxCmd *list[N64_GFX_CAMS];
    N64GfxCmd *end[N64_GFX_CAMS];
} N64GfxCallback;

N64GfxCmd *N64GfxPos;
static N64GfxCmd *gfxBg;
static N64GfxCmd *gfxBgEnd;
static N64GfxCmd *gfxMid;
static N64GfxCmd *gfxMidEnd;
static N64GfxCmd *gfxFg;
static N64GfxCmd *gfxFgEnd;
static N64GfxCmd *gfxSavedBgPos;
static N64GfxCallback gfxCb[N64_GFX_CB_MAX];
static s32 gfxOn;
static s32 gfxUcode = N64_UCODE_F3DEX2;
static s32 gfxDrawFrame;
static N64GfxCmd gfxDummy[64];

/* ---- RDP state ---- */
typedef struct {
    u8 fmt, siz, pal, cms, cmt, masks, maskt, shifts, shiftt;
    u16 line, tmem;
    u16 uls, ult, lrs, lrt;
} N64GfxTile;

typedef struct {
    u8 used, block;
    u8 siz;
    u16 tmem, line;
    u8 *addr;
    u16 width;
    u16 uls, ult;
    u32 bytes;
} N64GfxLoad;

typedef struct {
    u16 tmem, count;
    u16 *addr;
} N64GfxTlut;

static struct {
    u32 othH, othL;
    u32 cmb0, cmb1;
    GXColor prim, env, blend, fog;
    u32 fill;
    u8 primLod;
    N64GfxTile tile[8];
    u8 *timg;
    u8 timgFmt, timgSiz;
    u16 timgWidth;
    N64GfxLoad load[8];
    s32 loadNext;
    N64GfxTlut tlut[8];
    s32 tlutNext;
    u8 tlut_dirty;
    u16 *tlut_hash_pal;
    s32 tlut_hash_cnt;
    u32 tlut_hash;
    s32 scX0, scY0, scX1, scY1;
    u32 zimg, cimg;
    u32 half1, half2;
    uintptr_t seg[16];
} rdp;

/* ---- RSP 3D state ---- */
typedef struct {
    f32 x, y, z;
    f32 s, t;
    u8 r, g, b, a;
} N64RspVtx;

static struct {
    f32 mvStack[N64_MV_STACK_MAX][4][4];
    s32 mvTop;
    f32 projStack[N64_PR_STACK_MAX][4][4];
    s32 projTop;
    s32 hasProj;
    s32 hasVp;
    f32 vpX, vpY, vpW, vpH;
    u32 geomMode;
    u8 texOn;
    u8 texTile;
    u16 texScaleS;
    u16 texScaleT;
    N64RspVtx vtx[N64_VTX_BUF_MAX];
} rsp;

/* ---- compact LRU texture cache ---- */
typedef struct {
    u8 *src;
    u16 *pal;
    u32 key[6];
    u16 w, h;
    u8 *data;
    u32 size;
    s32 frame;
    u8 hashIdx;
    u8 inHash;
    GXTexObj obj;
} N64GfxTex;

typedef struct {
    u16 *pal;
    s32 cnt;
    u32 hash;
    u32 gen;
} N64PalHashMemo;

static N64GfxTex gfxTex[N64_GFX_TEX_MAX];
static s16 gfxTexHash[N64_GFX_TEX_HASH_SIZE];
static s32 gfxTexHashReady;
static N64PalHashMemo gfxPalMemo[N64_PAL_MEMO_SIZE];
static u32 gfxPalHashGen;
static u8 gfxTlutLut[256][4];
static s32 gfxTexNew;
static s32 gfxWarned;
static s32 gfxTexHashEnable;

/* Exact integer-division lookup tables matching ((c * 255u) / 31u) and ((c * 255u) / 7u) */
static const u8 gfx5to8[32] = {
    0, 8, 16, 24, 32, 41, 49, 57,
    65, 74, 82, 90, 98, 106, 115, 123,
    131, 139, 148, 156, 164, 172, 180, 189,
    197, 205, 213, 222, 230, 238, 246, 255
};
static const u8 gfx3to8[8] = { 0, 36, 72, 109, 145, 182, 218, 255 };

/* ---- GX dirty-flag tracking & 3D triangle batch buffer ---- */
static s32 gx3d_ready;
static s32 gx_pixel_dirty;
static s32 gx_pixel_shade;
static s32 gx_uses_tex;
static s32 gx_tex_dirty;
static s32 gx_tex_tile;
static f32 gx_tex_w, gx_tex_h, gx_tex_os, gx_tex_ot;
static s32 triBatchIdx[N64_TRI_BATCH_MAX];
static s32 triBatchCnt;

void N64GfxTexHashSet(s32 en)
{
    gfxTexHashEnable = (en != 0) ? 1 : 0;
}

/* ---- 4x4 matrix helpers ---- */
static void Mtx44Identity(f32 m[4][4])
{
    s32 r, c;

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            m[r][c] = (r == c) ? 1.0f : 0.0f;
        }
    }
}

static void Mtx44Copy(f32 src[4][4], f32 dst[4][4])
{
    memcpy(dst, src, sizeof(f32) * 16);
}

static void Mtx44Mul(f32 a[4][4], f32 b[4][4], f32 out[4][4])
{
    f32 tmp[4][4];
    s32 r, c, k;

    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            f32 sum = 0.0f;
            for (k = 0; k < 4; k++) {
                sum += a[r][k] * b[k][c];
            }
            tmp[r][c] = sum;
        }
    }
    memcpy(out, tmp, sizeof(tmp));
}

/* Decode N64 16.16 fixed-point row-vector matrix into GX column-vector 4x4 float matrix */

static inline s32 GfxPtrIsBe(const void *ptr)
{
#ifdef BYTESWAPPING
    return PpcHostToAddr(ptr) != 0;
#else
    (void)ptr;
    return 0;
#endif
}
static inline u16 GfxRdU16(const void *p, s32 is_be)
{
    const u8 *b = (const u8 *)p;
    if (is_be) {
        return (u16)(((u16)b[0] << 8) | (u16)b[1]);
    }
    return *(const u16 *)p;
}
static inline s16 GfxRdS16(const void *p, s32 is_be)
{
    return (s16)GfxRdU16(p, is_be);
}

static void N64MtxDecode(const void *src, f32 out[4][4])
{
    const s16 *intPart = (const s16 *)src;
    const u16 *fracPart = (const u16 *)src + 16;
    s32 is_be;
    s32 r, c;

    if (src == NULL) {
        Mtx44Identity(out);
        return;
    }
    is_be = GfxPtrIsBe(src);
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            s32 idx = r * 4 + c;
            s16 ip = GfxRdS16(&intPart[idx], is_be);
            u16 fp = GfxRdU16(&fracPart[idx], is_be);
            f32 v = (f32)ip + (f32)fp * (1.0f / 65536.0f);
            out[c][r] = v;
        }
    }
}

static void GfxResetState(void)
{
    memset(&rdp, 0, sizeof(rdp));
    rdp.tlut_dirty = 1;
    rdp.scX1 = 320 << 2;
    rdp.scY1 = 240 << 2;
    memset(&rsp, 0, sizeof(rsp));
    Mtx44Identity(rsp.mvStack[0]);
    Mtx44Identity(rsp.projStack[0]);
    rsp.mvTop = 0;
    rsp.projTop = 0;
    rsp.hasProj = 0;
    rsp.hasVp = 0;
    rsp.texScaleS = 0xFFFF;
    rsp.texScaleT = 0xFFFF;
}

/* ======================================================================== public API */
void N64GfxUcodeSet(s32 ucode)
{
    if (ucode == N64_UCODE_F3DEX1) {
        gfxUcode = N64_UCODE_F3DEX1;
    } else {
        gfxUcode = N64_UCODE_F3DEX2;
    }
}

s32 N64GfxUcodeGet(void)
{
    return gfxUcode;
}

static void GfxTexHashClear(void);
static void GfxDrawList(N64GfxCmd *dl, N64GfxCmd *end);
static void GfxLayerHook(s16 layer);
static void GfxMidLayerHook(s16 layer);
static void GfxFgLayerHook(s16 layer);

static void GfxStart(void)
{
    if (!gfxOn) {
        gfxOn = 1;
        gfxBg = HuMemDirectMallocNum(HEAP_MODEL, N64_GFX_BG_MAX * sizeof(N64GfxCmd), HU_MEMNUM_OVL);
        gfxBgEnd = gfxBg;
        gfxMid = HuMemDirectMallocNum(HEAP_MODEL, N64_GFX_FG_MAX * sizeof(N64GfxCmd), HU_MEMNUM_OVL);
        gfxMidEnd = gfxMid;
        gfxFg = HuMemDirectMallocNum(HEAP_MODEL, N64_GFX_FG_MAX * sizeof(N64GfxCmd), HU_MEMNUM_OVL);
        gfxFgEnd = gfxFg;
        gfxSavedBgPos = NULL;
        Hu3DLayerHookSet(0, GfxLayerHook);
        Hu3DLayerHookSet(8 + 0, GfxMidLayerHook);
        Hu3DLayerHookSet(8 + 2, GfxFgLayerHook);
    }
}

void N64GfxInit(void)
{
    s32 i;

    for (i = 0; i < N64_GFX_CB_MAX; i++) {
        gfxCb[i].model = -1;
        memset(gfxCb[i].list, 0, sizeof(gfxCb[i].list));
        memset(gfxCb[i].end, 0, sizeof(gfxCb[i].end));
    }
    for (i = 0; i < N64_GFX_TEX_MAX; i++) {
        gfxTex[i].data = NULL;
        gfxTex[i].size = 0;
        gfxTex[i].frame = 0;
        gfxTex[i].inHash = 0;
    }
    GfxTexHashClear();
    memset(gfxPalMemo, 0, sizeof(gfxPalMemo));
    gfxPalHashGen = 1u;
    gfxBg = gfxBgEnd = NULL;
    gfxMid = gfxMidEnd = NULL;
    gfxFg = gfxFgEnd = NULL;
    gfxSavedBgPos = NULL;
    gfxOn = 0;
    gfxTexNew = 0;
    gfxWarned = 0;
    N64GfxPos = gfxDummy;
    GfxResetState();
    GfxStart();
    if (gfxBg != NULL) {
        N64GfxPos = gfxBg;
    }
}

void N64GfxTickBegin(void)
{
    gfxSavedBgPos = NULL;
    if (gfxMid != NULL) {
        gfxMidEnd = gfxMid;
    }
    if (gfxFg != NULL) {
        gfxFgEnd = gfxFg;
    }
    if (gfxBg != NULL) {
        N64GfxPos = gfxBg;
    } else {
        N64GfxPos = gfxDummy;
    }
}

void N64GfxMidBegin(void)
{
    GfxStart();
    if (gfxBg != NULL && N64GfxPos >= gfxBg && N64GfxPos <= gfxBg + N64_GFX_BG_MAX) {
        gfxSavedBgPos = N64GfxPos;
    }
    if (gfxMid != NULL) {
        N64GfxPos = (gfxMidEnd >= gfxMid && gfxMidEnd <= gfxMid + N64_GFX_FG_MAX) ? gfxMidEnd : gfxMid;
    } else {
        N64GfxPos = gfxDummy;
    }
}

void N64GfxMidEnd(void)
{
    if (gfxMid != NULL && N64GfxPos >= gfxMid && N64GfxPos <= gfxMid + N64_GFX_FG_MAX) {
        gfxMidEnd = N64GfxPos;
    }
    if (gfxSavedBgPos != NULL) {
        N64GfxPos = gfxSavedBgPos;
        gfxSavedBgPos = NULL;
    } else if (gfxBg != NULL) {
        N64GfxPos = gfxBg;
    } else {
        N64GfxPos = gfxDummy;
    }
}

void N64GfxFgBegin(void)
{
    GfxStart();
    if (gfxBg != NULL && N64GfxPos >= gfxBg && N64GfxPos <= gfxBg + N64_GFX_BG_MAX) {
        gfxSavedBgPos = N64GfxPos;
    }
    if (gfxFg != NULL) {
        N64GfxPos = (gfxFgEnd >= gfxFg && gfxFgEnd <= gfxFg + N64_GFX_FG_MAX) ? gfxFgEnd : gfxFg;
    } else {
        N64GfxPos = gfxDummy;
    }
}

void N64GfxFgEnd(void)
{
    if (gfxFg != NULL && N64GfxPos >= gfxFg && N64GfxPos <= gfxFg + N64_GFX_FG_MAX) {
        gfxFgEnd = N64GfxPos;
    }
    if (gfxSavedBgPos != NULL) {
        N64GfxPos = gfxSavedBgPos;
        gfxSavedBgPos = NULL;
    } else if (gfxBg != NULL) {
        N64GfxPos = gfxBg;
    } else {
        N64GfxPos = gfxDummy;
    }
}

void N64GfxTickEnd(void)
{
    s32 i, c;
    N64GfxCallback *cb;
    HU3DMODEL *m;

    if (gfxBg != NULL) {
        if (N64GfxPos >= gfxBg && N64GfxPos <= gfxBg + N64_GFX_BG_MAX) {
            gfxBgEnd = N64GfxPos;
        } else {
            gfxBgEnd = gfxBg;
        }
        if (gfxBgEnd - gfxBg > N64_GFX_BG_MAX - 64) {
            OSReport("n64gfx: background list nearly full (%d)\n", (s32)(gfxBgEnd - gfxBg));
        }
    }
    for (i = 0, cb = gfxCb; i < N64_GFX_CB_MAX; i++, cb++) {
        if (cb->model < 0) {
            continue;
        }
        m = &Hu3DData[cb->model];
        if (m->hsf == NULL || m->hookFunc == NULL || m->hookData != cb) {
            cb->model = -1;
            continue;
        }
        for (c = 0; c < N64_GFX_CAMS; c++) {
            cb->end[c] = cb->list[c];
            if ((m->attr & HU3D_ATTR_DISPOFF) || !(m->cameraBit & (1 << c)) || !N64CamUsed(c)) {
                continue;
            }
            N64GfxPos = cb->list[c];
            cb->func(&N64GfxPos, c, 0);
            if (N64GfxPos >= cb->list[c] && N64GfxPos <= cb->list[c] + N64_GFX_CB_LIST) {
                cb->end[c] = N64GfxPos;
            }
        }
    }
    N64GfxPos = gfxDummy;
}

static void GfxModelHook(HU3DMODEL *model, Mtx mtx)
{
    N64GfxCallback *cb = (N64GfxCallback *)model->hookData;

    (void)mtx;
    if (cb == NULL || Hu3DCameraNo < 0 || Hu3DCameraNo >= N64_GFX_CAMS) {
        return;
    }
    GfxDrawList(cb->list[Hu3DCameraNo], cb->end[Hu3DCameraNo]);
}

static void GfxLayerHook(s16 layer)
{
    s32 c;

    (void)layer;
    for (c = 0; c < N64_GFX_CAMS; c++) {
        if (N64CamUsed(c)) {
            break;
        }
    }
    if (Hu3DCameraNo != c) {
        return;
    }
    gfxDrawFrame++;
    if (gfxBg != NULL && gfxBgEnd > gfxBg) {
        GfxDrawList(gfxBg, gfxBgEnd);
    }
}

static void GfxMidLayerHook(s16 layer)
{
    s32 c;

    (void)layer;
    for (c = 0; c < N64_GFX_CAMS; c++) {
        if (N64CamUsed(c)) {
            break;
        }
    }
    if (Hu3DCameraNo != c) {
        return;
    }
    if (gfxMid != NULL && gfxMidEnd > gfxMid) {
        GfxDrawList(gfxMid, gfxMidEnd);
    }
}

static void GfxFgLayerHook(s16 layer)
{
    s32 c;

    (void)layer;
    for (c = 0; c < N64_GFX_CAMS; c++) {
        if (N64CamUsed(c)) {
            break;
        }
    }
    if (Hu3DCameraNo != c) {
        return;
    }
    if (gfxFg != NULL && gfxFgEnd > gfxFg) {
        GfxDrawList(gfxFg, gfxFgEnd);
    }
}

s16 N64GfxHookCreate(void *func, s32 flags)
{
    s32 i, c;
    N64GfxCallback *cb;
    s16 mdl;

    GfxStart();
    for (i = 0, cb = gfxCb; i < N64_GFX_CB_MAX; i++, cb++) {
        if (cb->model < 0) {
            break;
        }
    }
    if (i == N64_GFX_CB_MAX) {
        OSReport("n64gfx: too many draw callbacks\n");
        return -1;
    }
    mdl = Hu3DHookFuncCreate(GfxModelHook);
    if (mdl < 0) {
        return -1;
    }
    cb->model = mdl;
    cb->func = (N64GfxFunc)func;
    for (c = 0; c < N64_GFX_CAMS; c++) {
        if (cb->list[c] == NULL) {
            cb->list[c] = HuMemDirectMallocNum(HEAP_MODEL, N64_GFX_CB_LIST * sizeof(N64GfxCmd), HU_MEMNUM_OVL);
        }
        cb->end[c] = cb->list[c];
    }
    Hu3DData[mdl].hookData = cb;
    if ((flags & 6) == 6) {
        Hu3DModelLayerSet(mdl, 7);
    }
    return mdl;
}

void N64GfxUse(void)
{
    GfxStart();
    if (gfxBg != NULL && N64GfxPos == gfxDummy) {
        N64GfxPos = gfxBg;
    }
}

s32 N64GfxBgRemain(void)
{
    if (gfxMid != NULL && N64GfxPos >= gfxMid && N64GfxPos < gfxMid + N64_GFX_FG_MAX) {
        return (s32)((gfxMid + N64_GFX_FG_MAX) - N64GfxPos);
    }
    if (gfxFg != NULL && N64GfxPos >= gfxFg && N64GfxPos < gfxFg + N64_GFX_FG_MAX) {
        return (s32)((gfxFg + N64_GFX_FG_MAX) - N64GfxPos);
    }
    if (gfxBg == NULL || N64GfxPos < gfxBg || N64GfxPos >= gfxBg + N64_GFX_BG_MAX) {
        return 0;
    }
    return (s32)((gfxBg + N64_GFX_BG_MAX) - N64GfxPos);
}

void N64GfxClose(void)
{
    s32 i, c;

    if (gfxOn) {
        Hu3DLayerHookSet(0, NULL);
        Hu3DLayerHookSet(8 + 0, NULL);
        Hu3DLayerHookSet(8 + 2, NULL);
    }
    for (i = 0; i < N64_GFX_TEX_MAX; i++) {
        if (gfxTex[i].data != NULL) {
            HuMemDirectFree(gfxTex[i].data);
            gfxTex[i].data = NULL;
            gfxTex[i].size = 0;
        }
        gfxTex[i].inHash = 0;
    }
    GfxTexHashClear();
    for (i = 0; i < N64_GFX_CB_MAX; i++) {
        for (c = 0; c < N64_GFX_CAMS; c++) {
            if (gfxCb[i].list[c] != NULL) {
                HuMemDirectFree(gfxCb[i].list[c]);
                gfxCb[i].list[c] = NULL;
                gfxCb[i].end[c] = NULL;
            }
        }
        gfxCb[i].model = -1;
    }
    if (gfxBg != NULL) {
        HuMemDirectFree(gfxBg);
        gfxBg = gfxBgEnd = NULL;
    }
    if (gfxMid != NULL) {
        HuMemDirectFree(gfxMid);
        gfxMid = gfxMidEnd = NULL;
    }
    if (gfxFg != NULL) {
        HuMemDirectFree(gfxFg);
        gfxFg = gfxFgEnd = NULL;
    }
    gfxSavedBgPos = NULL;
    GXInvalidateTexAll();
    gfxOn = 0;
    gfxTexNew = 0;
    N64GfxPos = gfxDummy;
}

/* ======================================================================== textures */
static void GfxTexHashClear(void)
{
    s32 i;

    for (i = 0; i < N64_GFX_TEX_HASH_SIZE; i++) {
        gfxTexHash[i] = -1;
    }
    for (i = 0; i < N64_GFX_TEX_MAX; i++) {
        gfxTex[i].inHash = 0;
    }
    gfxTexHashReady = 1;
}

static u32 GfxTexKeyHash(const u8 *src, const u16 *pal, const u32 *key)
{
    u32 h = ((u32)(uintptr_t)src >> 2) ^ ((u32)(uintptr_t)pal * 2654435761u);

    h ^= key[0] * 16777619u;
    h ^= key[1] * 2246822519u;
    h ^= key[2] * 3266489917u;
    h ^= key[3] * 668265263u;
    h ^= key[4] * 374761393u;
    h ^= key[5];
    h ^= h >> 16;
    h *= 2246822519u;
    h ^= h >> 13;
    return h & N64_GFX_TEX_HASH_MASK;
}

static void GfxTexHashRemove(s32 slot)
{
    u32 pos, scan, home;
    s32 probe;

    if (!gfxTex[slot].inHash) {
        return;
    }
    pos = (u32)gfxTex[slot].hashIdx;
    for (probe = 0; probe < N64_GFX_TEX_HASH_SIZE; probe++) {
        s16 cur = gfxTexHash[pos];
        if (cur == (s16)slot) {
            break;
        }
        if (cur < 0) {
            gfxTex[slot].inHash = 0;
            return;
        }
        pos = (pos + 1u) & N64_GFX_TEX_HASH_MASK;
    }
    if (probe >= N64_GFX_TEX_HASH_SIZE) {
        gfxTex[slot].inHash = 0;
        return;
    }
    /* Knuth Algorithm R backward-shift deletion (no tombstones) */
    scan = (pos + 1u) & N64_GFX_TEX_HASH_MASK;
    while (gfxTexHash[scan] >= 0) {
        s16 cur = gfxTexHash[scan];
        home = (u32)gfxTex[cur].hashIdx;
        if (((pos - home) & N64_GFX_TEX_HASH_MASK) < ((scan - home) & N64_GFX_TEX_HASH_MASK)) {
            gfxTexHash[pos] = cur;
            pos = scan;
        }
        scan = (scan + 1u) & N64_GFX_TEX_HASH_MASK;
    }
    gfxTexHash[pos] = -1;
    gfxTex[slot].inHash = 0;
}

static void GfxTexHashInsert(s32 slot, u32 bucket)
{
    u32 pos = bucket;
    s32 probe;

    for (probe = 0; probe < N64_GFX_TEX_HASH_SIZE; probe++) {
        if (gfxTexHash[pos] < 0) {
            gfxTexHash[pos] = (s16)slot;
            gfxTex[slot].hashIdx = (u8)bucket;
            gfxTex[slot].inHash = 1;
            return;
        }
        pos = (pos + 1u) & N64_GFX_TEX_HASH_MASK;
    }
}

static u32 GfxTlutHash(u16 *pal, s32 pcnt)
{
    u32 idx;
    N64PalHashMemo *m;
    u32 ph;
    s32 i;

    if (pal == NULL) {
        return 2166136261u;
    }
    if (!rdp.tlut_dirty && rdp.tlut_hash_pal == pal && rdp.tlut_hash_cnt == pcnt) {
        return rdp.tlut_hash;
    }
    idx = (((u32)(uintptr_t)pal >> 5) ^ (u32)pcnt) & N64_PAL_MEMO_MASK;
    m = &gfxPalMemo[idx];
    if (m->gen == gfxPalHashGen && m->pal == pal && m->cnt == pcnt) {
        rdp.tlut_hash_pal = pal;
        rdp.tlut_hash_cnt = pcnt;
        rdp.tlut_hash = m->hash;
        rdp.tlut_dirty = 0;
        return m->hash;
    }
    ph = 2166136261u;
    for (i = 0; i < pcnt; i++) {
        ph ^= (u32)pal[i];
        ph *= 16777619u;
    }
    m->pal = pal;
    m->cnt = pcnt;
    m->hash = ph;
    m->gen = gfxPalHashGen;
    rdp.tlut_hash_pal = pal;
    rdp.tlut_hash_cnt = pcnt;
    rdp.tlut_hash = ph;
    rdp.tlut_dirty = 0;
    return ph;
}

static s32 GfxKeySame(const u32 *a, const u32 *b)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static u32 GfxSizBits(u32 siz)
{
    return 4u << siz;
}

static u8 *GfxTmemSrc(u32 tb, s32 *ok)
{
    s32 i;
    N64GfxLoad *l;
    u32 rel, row, col, stride;

    for (i = 0; i < 8; i++) {
        l = &rdp.load[i];
        if (!l->used || l->addr == NULL || tb < (u32)l->tmem * 8u || tb >= (u32)l->tmem * 8u + l->bytes) {
            continue;
        }
        rel = tb - (u32)l->tmem * 8u;
        if (l->block) {
            *ok = 1;
            return l->addr + ((l->ult * l->width + l->uls) * GfxSizBits(l->siz)) / 8 + rel;
        }
        stride = (u32)l->line * 8u;
        if (stride == 0) {
            break;
        }
        row = rel / stride;
        col = rel % stride;
        *ok = 1;
        return l->addr + (((l->ult + row) * l->width + l->uls) * GfxSizBits(l->siz)) / 8 + col;
    }
    *ok = 0;
    return NULL;
}

/* Resolve a contiguous source pointer for an entire tile scanline if possible.
 * Returns non-NULL only when every byte in [rowTb, rowTb + rowBytes) maps
 * linearly to [ret, ret + rowBytes), matching GfxTmemSrc() identically. */
static u8 *GfxTmemRowSrc(u32 rowTb, u32 rowBytes)
{
    s32 i, j;
    N64GfxLoad *l;
    u32 lStart, lEnd, rel, stride, row, col;

    if (rowBytes == 0u) {
        return NULL;
    }
    for (i = 0; i < 8; i++) {
        l = &rdp.load[i];
        if (!l->used || l->addr == NULL) {
            continue;
        }
        lStart = (u32)l->tmem * 8u;
        lEnd = lStart + l->bytes;
        if (rowTb < lStart || rowTb >= lEnd) {
            continue;
        }
        if (rowTb + rowBytes > lEnd) {
            return NULL;
        }
        /* Ensure no earlier load overlaps [rowTb, rowTb + rowBytes) */
        for (j = 0; j < i; j++) {
            N64GfxLoad *prev = &rdp.load[j];
            if (prev->used && prev->addr != NULL) {
                u32 pStart = (u32)prev->tmem * 8u;
                u32 pEnd = pStart + prev->bytes;
                if (pStart < rowTb + rowBytes && rowTb < pEnd) {
                    return NULL;
                }
            }
        }
        rel = rowTb - lStart;
        if (l->block) {
            return l->addr + ((l->ult * l->width + l->uls) * GfxSizBits(l->siz)) / 8 + rel;
        }
        stride = (u32)l->line * 8u;
        if (stride == 0u) {
            return NULL;
        }
        row = rel / stride;
        col = rel % stride;
        if (col + rowBytes > stride) {
            return NULL;
        }
        return l->addr + (((l->ult + row) * l->width + l->uls) * GfxSizBits(l->siz)) / 8 + col;
    }
    return NULL;
}

static u16 GfxTlutGet(u32 idx)
{
    s32 i;
    N64GfxTlut *t;

    for (i = 0; i < 8; i++) {
        t = &rdp.tlut[i];
        if (t->addr != NULL && idx >= t->tmem && idx < (u32)t->tmem + t->count) {
            return GfxRdU16(&t->addr[idx - t->tmem], GfxPtrIsBe(t->addr));
        }
    }
    return 0;
}

static s32 GfxTileUsesTlut(const N64GfxTile *tile, u32 tlutType)
{
    if (tile->fmt == G_IM_FMT_CI) {
        return 1;
    }
    if (tlutType != 0U && tile->fmt == G_IM_FMT_RGBA &&
        (tile->siz == G_IM_SIZ_4b || tile->siz == G_IM_SIZ_8b)) {
        return 1;
    }
    return 0;
}

static void GfxTexel(N64GfxTile *tile, u32 tlutType, s32 x, s32 y, u8 *out)
{
    u32 bits = GfxSizBits(tile->siz);
    u32 tb = (u32)tile->tmem * 8u + (u32)y * (u32)tile->line * 8u + ((u32)x * bits) / 8u;
    s32 ok;
    u8 *p = GfxTmemSrc(tb, &ok);
    u32 v, idx;

    out[0] = out[1] = out[2] = out[3] = 0;
    if (!ok || p == NULL) {
        return;
    }
    if (GfxTileUsesTlut(tile, tlutType)) {
        if (tile->siz == G_IM_SIZ_4b) {
            idx = (x & 1) ? (p[0] & 15u) : (p[0] >> 4);
            idx = 256u + (u32)tile->pal * 16u + idx;
        } else {
            idx = 256u + p[0];
        }
        v = GfxTlutGet(idx);
        if (tlutType == (G_TT_IA16 >> G_MDSFT_TEXTLUT)) {
            out[0] = out[1] = out[2] = (u8)(v >> 8);
            out[3] = (u8)(v & 0xFF);
            return;
        }
        goto rgba16;
    }
    switch (tile->fmt) {
    case G_IM_FMT_RGBA:
        if (tile->siz == G_IM_SIZ_32b) {
            out[0] = p[0];
            out[1] = p[1];
            out[2] = p[2];
            out[3] = p[3];
            return;
        }
        v = ((u32)p[0] << 8) | p[1];
        goto rgba16;
    case G_IM_FMT_CI:
        return;
    case G_IM_FMT_IA:
        if (tile->siz == G_IM_SIZ_4b) {
            v = (x & 1) ? (p[0] & 15u) : (p[0] >> 4);
            out[0] = out[1] = out[2] = gfx3to8[v >> 1];
            out[3] = (v & 1u) ? 255 : 0;
        } else if (tile->siz == G_IM_SIZ_8b) {
            out[0] = out[1] = out[2] = (u8)((p[0] >> 4) * 17);
            out[3] = (u8)((p[0] & 15) * 17);
        } else {
            out[0] = out[1] = out[2] = p[0];
            out[3] = p[1];
        }
        return;
    case G_IM_FMT_I:
        if (tile->siz == G_IM_SIZ_4b) {
            v = (x & 1) ? (p[0] & 15u) : (p[0] >> 4);
            v *= 17u;
        } else {
            v = p[0];
        }
        out[0] = out[1] = out[2] = out[3] = (u8)v;
        return;
    default:
        return;
    }
rgba16:
    out[0] = gfx5to8[(v >> 11) & 31u];
    out[1] = gfx5to8[(v >> 6) & 31u];
    out[2] = gfx5to8[(v >> 1) & 31u];
    out[3] = (v & 1u) ? 255 : 0;
}

static GXTexWrapMode GfxWrap(u32 cm, u32 mask)
{
    if ((cm & G_TX_CLAMP) || mask == 0) {
        return GX_CLAMP;
    }
    return (cm & G_TX_MIRROR) ? GX_MIRROR : GX_REPEAT;
}

static s32 GfxTexLoad(s32 t, f32 *texW, f32 *texH, f32 *orgS, f32 *orgT)
{
    N64GfxTile *tile = &rdp.tile[t & 7];
    u32 tlutType = (rdp.othH >> G_MDSFT_TEXTLUT) & 3;
    u32 filter = (rdp.othH >> G_MDSFT_TEXTFILT) & 3;
    GXTexWrapMode ws, wt;
    s32 w, h, x, y, ok, i, best, bw, bh, usesTlut;
    u8 *src;
    u16 *pal;
    u32 key[6];
    u32 bucket, bits, rowBytes, tmemBase, tileStride;
    u8 fmt, siz;
    N64GfxTex *tex;
    u8 px[4];
    u8 *d;

    if (!gfxTexHashReady) {
        GfxTexHashClear();
    }
    w = ((tile->lrs - tile->uls) >> 2) + 1;
    h = ((tile->lrt - tile->ult) >> 2) + 1;
    ws = GfxWrap(tile->cms, tile->masks);
    wt = GfxWrap(tile->cmt, tile->maskt);
    if (ws != GX_CLAMP) {
        w = 1 << tile->masks;
    }
    if (wt != GX_CLAMP) {
        h = 1 << tile->maskt;
    }
    if (w <= 0 || h <= 0 || w > 1024 || h > 1024) {
        return 0;
    }
    tmemBase = (u32)tile->tmem * 8u;
    src = GfxTmemSrc(tmemBase, &ok);
    if (!ok) {
        return 0;
    }
    fmt = tile->fmt;
    siz = tile->siz;
    bits = GfxSizBits(siz);
    usesTlut = GfxTileUsesTlut(tile, tlutType);
    pal = NULL;
    if (usesTlut) {
        u32 palBase = (siz == G_IM_SIZ_4b) ? (256u + (u32)tile->pal * 16u) : 256u;
        for (i = 0; i < 8; i++) {
            if (rdp.tlut[i].addr != NULL && rdp.tlut[i].tmem <= palBase
                && (u32)rdp.tlut[i].tmem + rdp.tlut[i].count > palBase) {
                pal = rdp.tlut[i].addr + (palBase - rdp.tlut[i].tmem);
            }
        }
    }
    rowBytes = ((u32)w * bits + 7u) / 8u;
    tileStride = (u32)tile->line * 8u;
    key[0] = ((u32)fmt << 24) | ((u32)siz << 16) | ((u32)tile->pal << 8) | tlutType;
    key[1] = ((u32)w << 16) | (u32)h;
    key[2] = ((u32)tile->line << 16) | ((u32)ws << 8) | (u32)wt;
    key[3] = (filter << 16) | tile->tmem;
    key[4] = (u32)(uintptr_t)GfxTmemSrc(tmemBase + tileStride, &ok);
    {
        s32 pcnt = (siz == G_IM_SIZ_4b) ? 16 : 256;
        u32 ph = GfxTlutHash(pal, pcnt);
        /* Hash tile source texels ONLY when enabled (e.g. m103 Buried Treasure
         * in-place CPU dirt edits); hashing every texture on every draw call
         * causes severe CPU overhead in GBI-heavy minigames like m212. */
        if (gfxTexHashEnable && rowBytes > 0u && rowBytes <= 2048u) {
            u32 row_stride = (tile->line != 0) ? tileStride : rowBytes;
            s32 ry;
            for (ry = 0; ry < h; ry++) {
                s32 rok = 0;
                u8 *rsrc = GfxTmemSrc(tmemBase + (u32)ry * row_stride, &rok);
                if (rok && rsrc != NULL) {
                    u32 bx;
                    for (bx = 0; bx < rowBytes; bx++) {
                        ph ^= (u32)rsrc[bx];
                        ph *= 16777619u;
                    }
                }
            }
        }
        key[5] = ph;
    }
    bucket = GfxTexKeyHash(src, pal, key);
    {
        u32 pos = bucket;
        s32 probe;
        for (probe = 0; probe < N64_GFX_TEX_HASH_SIZE; probe++) {
            s16 slot = gfxTexHash[pos];
            if (slot < 0) {
                break;
            }
            tex = &gfxTex[slot];
            if (tex->data != NULL && tex->src == src && tex->pal == pal && GfxKeySame(tex->key, key)) {
                tex->frame = gfxDrawFrame;
                goto load;
            }
            pos = (pos + 1u) & N64_GFX_TEX_HASH_MASK;
        }
    }
    best = -1;
    for (i = 0; i < N64_GFX_TEX_MAX; i++) {
        if (gfxTex[i].data == NULL) {
            best = i;
            break;
        }
        if (gfxTex[i].frame < gfxDrawFrame - 1 && (best < 0 || gfxTex[i].frame < gfxTex[best].frame)) {
            best = i;
        }
    }
    if (best < 0) {
        for (i = 0; i < N64_GFX_TEX_MAX; i++) {
            if (gfxTex[i].frame < gfxDrawFrame && (best < 0 || gfxTex[i].frame < gfxTex[best].frame)) {
                best = i;
            }
        }
    }
    if (best < 0) {
        return 0;
    }
    tex = &gfxTex[best];
    if (tex->inHash) {
        GfxTexHashRemove(best);
    }
    bw = (w + 3) & ~3;
    bh = (h + 3) & ~3;
    if (tex->size < (u32)(bw * bh * 4)) {
        if (tex->data != NULL) {
            HuMemDirectFree(tex->data);
        }
        tex->size = (u32)(bw * bh * 4);
        tex->data = HuMemDirectMallocNum(HEAP_MODEL, tex->size, HU_MEMNUM_OVL);
        if (tex->data == NULL) {
            tex->size = 0;
            return 0;
        }
    }
    tex->src = src;
    tex->pal = pal;
    memcpy(tex->key, key, sizeof(key));
    tex->w = (u16)w;
    tex->h = (u16)h;
    tex->frame = gfxDrawFrame;
    GfxTexHashInsert(best, bucket);
    if (usesTlut) {
        u32 palBase = (siz == G_IM_SIZ_4b) ? (256u + (u32)tile->pal * 16u) : 256u;
        s32 pcnt = (siz == G_IM_SIZ_4b) ? 16 : 256;
        s32 isIa16 = (tlutType == (G_TT_IA16 >> G_MDSFT_TEXTLUT));
        for (i = 0; i < pcnt; i++) {
            u32 v = GfxTlutGet(palBase + (u32)i);
            if (isIa16) {
                gfxTlutLut[i][0] = gfxTlutLut[i][1] = gfxTlutLut[i][2] = (u8)(v >> 8);
                gfxTlutLut[i][3] = (u8)(v & 0xFF);
            } else {
                gfxTlutLut[i][0] = gfx5to8[(v >> 11) & 31u];
                gfxTlutLut[i][1] = gfx5to8[(v >> 6) & 31u];
                gfxTlutLut[i][2] = gfx5to8[(v >> 1) & 31u];
                gfxTlutLut[i][3] = (v & 1u) ? 255 : 0;
            }
        }
    }
    {
        u32 rowSpan = rowBytes;
        if (!usesTlut && fmt == G_IM_FMT_RGBA && siz < G_IM_SIZ_16b) {
            rowSpan += 1u;
        }
        d = tex->data;
        for (y = 0; y < bh; y += 4) {
            u8 *rowPtr[4];
            s32 ry;
            for (ry = 0; ry < 4; ry++) {
                if (y + ry < h) {
                    rowPtr[ry] = GfxTmemRowSrc(tmemBase + (u32)(y + ry) * tileStride, rowSpan);
                } else {
                    rowPtr[ry] = NULL;
                }
            }
            for (x = 0; x < bw; x += 4) {
                s32 k;
                for (k = 0; k < 16; k++) {
                    s32 tx = x + (k & 3);
                    s32 ty = y + (k >> 2);
                    if (tx < w && ty < h) {
                        u8 *rp = rowPtr[k >> 2];
                        if (rp != NULL) {
                            u8 *p = rp + (((u32)tx * bits) >> 3);
                            if (usesTlut) {
                                u32 ci = (siz == G_IM_SIZ_4b)
                                    ? ((tx & 1) ? (p[0] & 15u) : (p[0] >> 4))
                                    : (u32)p[0];
                                px[0] = gfxTlutLut[ci][0];
                                px[1] = gfxTlutLut[ci][1];
                                px[2] = gfxTlutLut[ci][2];
                                px[3] = gfxTlutLut[ci][3];
                            } else if (fmt == G_IM_FMT_RGBA) {
                                if (siz == G_IM_SIZ_32b) {
                                    px[0] = p[0];
                                    px[1] = p[1];
                                    px[2] = p[2];
                                    px[3] = p[3];
                                } else {
                                    u32 v = ((u32)p[0] << 8) | p[1];
                                    px[0] = gfx5to8[(v >> 11) & 31u];
                                    px[1] = gfx5to8[(v >> 6) & 31u];
                                    px[2] = gfx5to8[(v >> 1) & 31u];
                                    px[3] = (v & 1u) ? 255 : 0;
                                }
                            } else if (fmt == G_IM_FMT_IA) {
                                if (siz == G_IM_SIZ_4b) {
                                    u32 v = (tx & 1) ? (p[0] & 15u) : (p[0] >> 4);
                                    px[0] = px[1] = px[2] = gfx3to8[v >> 1];
                                    px[3] = (v & 1u) ? 255 : 0;
                                } else if (siz == G_IM_SIZ_8b) {
                                    px[0] = px[1] = px[2] = (u8)((p[0] >> 4) * 17);
                                    px[3] = (u8)((p[0] & 15) * 17);
                                } else {
                                    px[0] = px[1] = px[2] = p[0];
                                    px[3] = p[1];
                                }
                            } else if (fmt == G_IM_FMT_I) {
                                u32 v;
                                if (siz == G_IM_SIZ_4b) {
                                    v = ((tx & 1) ? (p[0] & 15u) : (p[0] >> 4)) * 17u;
                                } else {
                                    v = p[0];
                                }
                                px[0] = px[1] = px[2] = px[3] = (u8)v;
                            } else {
                                px[0] = px[1] = px[2] = px[3] = 0;
                            }
                        } else {
                            GfxTexel(tile, tlutType, tx, ty, px);
                        }
                    } else {
                        px[0] = px[1] = px[2] = px[3] = 0;
                    }
                    d[k * 2] = px[3];
                    d[k * 2 + 1] = px[0];
                    d[32 + k * 2] = px[1];
                    d[32 + k * 2 + 1] = px[2];
                }
                d += 64;
            }
        }
    }
    DCFlushRange(tex->data, (u32)(bw * bh * 4));
    GXInitTexObj(&tex->obj, tex->data, (u16)w, (u16)h, GX_TF_RGBA8, ws, wt, GX_FALSE);
    if (filter == (G_TF_POINT >> G_MDSFT_TEXTFILT)) {
        GXInitTexObjLOD(&tex->obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    } else {
        GXInitTexObjLOD(&tex->obj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    }
    gfxTexNew = 1;
load:
    if (gfxTexNew) {
        GXInvalidateTexAll();
        gfxTexNew = 0;
    }
    GXLoadTexObj(&tex->obj, GX_TEXMAP0);
    *texW = (f32)tex->w;
    *texH = (f32)tex->h;
    *orgS = (f32)tile->uls / 4.0f;
    *orgT = (f32)tile->ult / 4.0f;
    return 1;
}

static s32 GfxEnsureTex(s32 t, f32 *texW, f32 *texH, f32 *orgS, f32 *orgT)
{
    s32 tileIdx = t & 7;

    if (!gx_tex_dirty && gx_tex_tile == tileIdx) {
        *texW = gx_tex_w;
        *texH = gx_tex_h;
        *orgS = gx_tex_os;
        *orgT = gx_tex_ot;
        return 1;
    }
    if (GfxTexLoad(tileIdx, &gx_tex_w, &gx_tex_h, &gx_tex_os, &gx_tex_ot)) {
        gx_tex_dirty = 0;
        gx_tex_tile = tileIdx;
        *texW = gx_tex_w;
        *texH = gx_tex_h;
        *orgS = gx_tex_os;
        *orgT = gx_tex_ot;
        return 1;
    }
    gx_tex_dirty = 1;
    gx_tex_tile = -1;
    return 0;
}

/* ======================================================================== combiner -> TEV */
static GXTevColorArg GfxCcArg(u32 v, s32 slot, s32 *usesTex)
{
    if (slot == 2) {
        switch (v) {
        case G_CCMUX_COMBINED: return GX_CC_C2;
        case G_CCMUX_TEXEL0: case G_CCMUX_TEXEL1: *usesTex = 1; return GX_CC_TEXC;
        case G_CCMUX_PRIMITIVE: return GX_CC_C0;
        case G_CCMUX_SHADE: return GX_CC_RASC;
        case G_CCMUX_ENVIRONMENT: return GX_CC_C1;
        case G_CCMUX_COMBINED_ALPHA: return GX_CC_A2;
        case G_CCMUX_TEXEL0_ALPHA: case G_CCMUX_TEXEL1_ALPHA: *usesTex = 1; return GX_CC_TEXA;
        case G_CCMUX_PRIMITIVE_ALPHA: return GX_CC_A0;
        case G_CCMUX_SHADE_ALPHA: return GX_CC_RASA;
        case G_CCMUX_ENV_ALPHA: return GX_CC_A1;
        case G_CCMUX_PRIM_LOD_FRAC: return GX_CC_KONST;
        case G_CCMUX_SCALE: return GX_CC_ONE;
        default: return GX_CC_ZERO;
        }
    }
    switch (v) {
    case G_CCMUX_COMBINED: return GX_CC_C2;
    case G_CCMUX_TEXEL0: case G_CCMUX_TEXEL1: *usesTex = 1; return GX_CC_TEXC;
    case G_CCMUX_PRIMITIVE: return GX_CC_C0;
    case G_CCMUX_SHADE: return GX_CC_RASC;
    case G_CCMUX_ENVIRONMENT: return GX_CC_C1;
    case 6: return (slot == 1) ? GX_CC_HALF : GX_CC_ONE;
    case 7: return (slot == 0) ? GX_CC_HALF : GX_CC_ZERO;
    default: return GX_CC_ZERO;
    }
}

static GXTevAlphaArg GfxAcArg(u32 v, s32 slot, s32 *usesTex)
{
    if (slot == 2) {
        switch (v) {
        case G_ACMUX_TEXEL0: case G_ACMUX_TEXEL1: *usesTex = 1; return GX_CA_TEXA;
        case G_ACMUX_PRIMITIVE: return GX_CA_A0;
        case G_ACMUX_SHADE: return GX_CA_RASA;
        case G_ACMUX_ENVIRONMENT: return GX_CA_A1;
        case G_ACMUX_PRIM_LOD_FRAC: return GX_CA_KONST;
        default: return GX_CA_ZERO;
        }
    }
    switch (v) {
    case G_ACMUX_COMBINED: return GX_CA_A2;
    case G_ACMUX_TEXEL0: case G_ACMUX_TEXEL1: *usesTex = 1; return GX_CA_TEXA;
    case G_ACMUX_PRIMITIVE: return GX_CA_A0;
    case G_ACMUX_SHADE: return GX_CA_RASA;
    case G_ACMUX_ENVIRONMENT: return GX_CA_A1;
    case G_ACMUX_1: return GX_CA_KONST;
    default: return GX_CA_ZERO;
    }
}

static s32 GfxCycle(s32 st, u32 a, u32 b, u32 c, u32 d, u32 aa, u32 ab, u32 ac, u32 ad, s32 last, s32 *usesTex)
{
    GXTevColorArg ca = GfxCcArg(a, 0, usesTex), cb = GfxCcArg(b, 1, usesTex);
    GXTevColorArg cc = GfxCcArg(c, 2, usesTex), cd = GfxCcArg(d, 3, usesTex);
    GXTevAlphaArg xa = GfxAcArg(aa, 0, usesTex), xb = GfxAcArg(ab, 1, usesTex);
    GXTevAlphaArg xc = GfxAcArg(ac, 2, usesTex), xd = GfxAcArg(ad, 3, usesTex);
    GXTevRegID out = last ? GX_TEVPREV : GX_TEVREG2;
    s32 needB = (cb != GX_CC_ZERO) || (xb != GX_CA_ZERO);
    s32 needD = (cd != GX_CC_ZERO) || (xd != GX_CA_ZERO);
    s32 s = st;

    GXSetTevOrder((GXTevStageID)s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevKColorSel((GXTevStageID)s, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel((GXTevStageID)s, GX_TEV_KASEL_1);
    GXSetTevColorIn((GXTevStageID)s, cb, ca, cc, GX_CC_ZERO);
    GXSetTevAlphaIn((GXTevStageID)s, xb, xa, xc, GX_CA_ZERO);
    GXSetTevColorOp((GXTevStageID)s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        (!needB && !needD) ? GX_TRUE : GX_FALSE, (!needB && !needD) ? out : GX_TEVPREV);
    GXSetTevAlphaOp((GXTevStageID)s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        (!needB && !needD) ? GX_TRUE : GX_FALSE, (!needB && !needD) ? out : GX_TEVPREV);
    s++;
    if (needB) {
        GXSetTevOrder((GXTevStageID)s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevKColorSel((GXTevStageID)s, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel((GXTevStageID)s, GX_TEV_KASEL_1);
        GXSetTevColorIn((GXTevStageID)s, cb, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GXSetTevAlphaIn((GXTevStageID)s, xb, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp((GXTevStageID)s, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1,
            needD ? GX_FALSE : GX_TRUE, needD ? GX_TEVPREV : out);
        GXSetTevAlphaOp((GXTevStageID)s, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1,
            needD ? GX_FALSE : GX_TRUE, needD ? GX_TEVPREV : out);
        s++;
    }
    if (needD) {
        GXSetTevOrder((GXTevStageID)s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevKColorSel((GXTevStageID)s, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel((GXTevStageID)s, GX_TEV_KASEL_1);
        GXSetTevColorIn((GXTevStageID)s, cd, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GXSetTevAlphaIn((GXTevStageID)s, xd, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp((GXTevStageID)s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
        GXSetTevAlphaOp((GXTevStageID)s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
        s++;
    }
    return s;
}

static s32 GfxSetupPixel(s32 shade)
{
    u32 w0 = rdp.cmb0, w1 = rdp.cmb1;
    u32 cyc = (rdp.othH >> G_MDSFT_CYCLETYPE) & 3;
    s32 usesTex = 0, st;
    u32 L = rdp.othL, bp, ba, bm, bb, ac;
    u8 ref;
    GXColor k;

    GXSetTevColor(GX_TEVREG0, rdp.prim);
    GXSetTevColor(GX_TEVREG1, rdp.env);
    k.r = k.g = k.b = k.a = rdp.primLod;
    GXSetTevKColor(GX_KCOLOR0, k);
    if (cyc == (G_CYC_COPY >> G_MDSFT_CYCLETYPE)) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumTevStages(1);
        usesTex = 1;
    } else {
        st = GfxCycle(0, (w0 >> 20) & 15, (w1 >> 28) & 15, (w0 >> 15) & 31, (w1 >> 15) & 7,
            (w0 >> 12) & 7, (w1 >> 12) & 7, (w0 >> 9) & 7, (w1 >> 9) & 7,
            cyc != (G_CYC_2CYCLE >> G_MDSFT_CYCLETYPE), &usesTex);
        if (cyc == (G_CYC_2CYCLE >> G_MDSFT_CYCLETYPE)) {
            st = GfxCycle(st, (w0 >> 5) & 15, (w1 >> 24) & 15, w0 & 31, (w1 >> 6) & 7,
                (w1 >> 21) & 7, (w1 >> 3) & 7, (w1 >> 18) & 7, w1 & 7, 1, &usesTex);
        }
        GXSetNumTevStages((u8)st);
    }
    GXSetNumChans(1);
    if (shade) {
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXColor z = { 0, 0, 0, 0 };
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, z);
    }
    if (cyc == (G_CYC_2CYCLE >> G_MDSFT_CYCLETYPE)) {
        bp = (L >> 28) & 3; ba = (L >> 24) & 3; bm = (L >> 20) & 3; bb = (L >> 16) & 3;
    } else {
        bp = (L >> 30) & 3; ba = (L >> 26) & 3; bm = (L >> 22) & 3; bb = (L >> 18) & 3;
    }
    (void)bp;
    if (cyc < 2 && bm == G_BL_CLR_MEM && (L & FORCE_BL)) {
        if (ba == G_BL_A_IN && bb == G_BL_1MA) {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        } else if (bb == G_BL_1) {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
        } else {
            GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
        }
    } else {
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    }
    ac = L & 3;
    ref = 0;
    if (ac == G_AC_THRESHOLD) {
        ref = rdp.blend.a;
    } else if (ac == G_AC_DITHER) {
        ref = 1;
    }
    if ((L & CVG_X_ALPHA) && (L & ALPHA_CVG_SEL) && ref < 128) {
        ref = 128;
    }
    if (cyc >= 2 && ac == 0) {
        ref = 0;
    }
    if (cyc == (G_CYC_COPY >> G_MDSFT_CYCLETYPE) && ac != 0) {
        ref = 1;
    }
    if (ref > 0) {
        GXSetAlphaCompare(GX_GEQUAL, ref, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetZCompLoc(GX_FALSE);
    } else {
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetZCompLoc(GX_TRUE);
    }
    return usesTex;
}

static s32 GfxEnsurePixel(s32 shade)
{
    if (gx_pixel_dirty || gx_pixel_shade != shade) {
        gx_uses_tex = GfxSetupPixel(shade);
        gx_pixel_shade = shade;
        gx_pixel_dirty = 0;
    }
    return gx_uses_tex;
}

/* ======================================================================== 2D screen setup */
static void GfxApplyScissor(void)
{
    s32 x0 = rdp.scX0 >> 1;
    s32 y0 = rdp.scY0 >> 1;
    s32 x1 = rdp.scX1 >> 1;
    s32 y1 = rdp.scY1 >> 1;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 640) x1 = 640;
    if (y1 > 480) y1 = 480;
    if (x1 <= x0 || y1 <= y0) {
        x0 = y0 = 0;
        x1 = 1;
        y1 = 1;
    }
    GXSetScissor((u32)x0, (u32)y0, (u32)(x1 - x0), (u32)(y1 - y0));
}

static void GfxScreenBegin(void)
{
    Mtx44 proj;
    Mtx mv;

    MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    MTXIdentity(mv);
    GXLoadPosMtxImm(mv, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GfxApplyScissor();
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
}

static void GfxQuad(f32 x0, f32 y0, f32 x1, f32 y1, f32 s0, f32 t0, f32 s1, f32 t1)
{
    x0 *= 0.5f;
    y0 *= 0.5f;
    x1 *= 0.5f;
    y1 *= 0.5f;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x0, y0, 0.0f);
    GXTexCoord2f32(s0, t0);
    GXPosition3f32(x1, y0, 0.0f);
    GXTexCoord2f32(s1, t0);
    GXPosition3f32(x1, y1, 0.0f);
    GXTexCoord2f32(s1, t1);
    GXPosition3f32(x0, y1, 0.0f);
    GXTexCoord2f32(s0, t1);
    GXEnd();
}

static void GfxTexRect(u32 w0, u32 w1, s32 flip)
{
    s32 lrx = (s32)((w0 >> 12) & 0xFFF);
    s32 lry = (s32)(w0 & 0xFFF);
    s32 t = (s32)((w1 >> 24) & 7);
    s32 ulx = (s32)((w1 >> 12) & 0xFFF);
    s32 uly = (s32)(w1 & 0xFFF);
    f32 s0 = (f32)(s16)(rdp.half1 >> 16) / 32.0f;
    f32 t0 = (f32)(s16)(rdp.half1 & 0xFFFF) / 32.0f;
    f32 dsdx = (f32)(s16)(rdp.half2 >> 16) / 1024.0f;
    f32 dtdy = (f32)(s16)(rdp.half2 & 0xFFFF) / 1024.0f;
    u32 cyc = (rdp.othH >> G_MDSFT_CYCLETYPE) & 3;
    f32 tw, th, os, ot, s1, t1, w, h;

    if (cyc == (G_CYC_COPY >> G_MDSFT_CYCLETYPE)) {
        dsdx *= 0.25f;
        lrx += 4;
        lry += 4;
    }
    if (lrx <= ulx || lry <= uly || lrx <= rdp.scX0 || lry <= rdp.scY0 ||
        ulx >= rdp.scX1 || uly >= rdp.scY1) {
        return;
    }
    if (!GfxEnsureTex(t, &tw, &th, &os, &ot)) {
        return;
    }
    GfxEnsurePixel(0);
    w = (f32)(lrx - ulx) / 4.0f;
    h = (f32)(lry - uly) / 4.0f;
    s0 -= os;
    t0 -= ot;
    if (!flip) {
        s1 = s0 + dsdx * w;
        t1 = t0 + dtdy * h;
        GfxQuad((f32)ulx, (f32)uly, (f32)lrx, (f32)lry, s0 / tw, t0 / th, s1 / tw, t1 / th);
    } else {
        f32 x0 = (f32)ulx * 0.5f;
        f32 y0 = (f32)uly * 0.5f;
        f32 x1 = (f32)lrx * 0.5f;
        f32 y1 = (f32)lry * 0.5f;
        s1 = s0 + dsdx * h;
        t1 = t0 + dtdy * w;
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x0, y0, 0.0f);
        GXTexCoord2f32(s0 / tw, t0 / th);
        GXPosition3f32(x1, y0, 0.0f);
        GXTexCoord2f32(s0 / tw, t1 / th);
        GXPosition3f32(x1, y1, 0.0f);
        GXTexCoord2f32(s1 / tw, t1 / th);
        GXPosition3f32(x0, y1, 0.0f);
        GXTexCoord2f32(s1 / tw, t0 / th);
        GXEnd();
    }
}

static void GfxFillRect(u32 w0, u32 w1)
{
    s32 lrx = (s32)((w0 >> 12) & 0xFFF);
    s32 lry = (s32)(w0 & 0xFFF);
    s32 ulx = (s32)((w1 >> 12) & 0xFFF);
    s32 uly = (s32)(w1 & 0xFFF);
    u32 cyc = (rdp.othH >> G_MDSFT_CYCLETYPE) & 3;
    GXColor c;
    u32 v;

    if (cyc >= 2) {
        lrx += 4;
        lry += 4;
    }
    if (lrx <= ulx || lry <= uly || lrx <= rdp.scX0 || lry <= rdp.scY0 ||
        ulx >= rdp.scX1 || uly >= rdp.scY1) {
        return;
    }
    if (cyc == (G_CYC_FILL >> G_MDSFT_CYCLETYPE)) {
        v = rdp.fill >> 16;
        c.r = gfx5to8[(v >> 11) & 31u];
        c.g = gfx5to8[(v >> 6) & 31u];
        c.b = gfx5to8[(v >> 1) & 31u];
        c.a = 255;
        GXSetTevColor(GX_TEVREG0, c);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetNumTevStages(1);
        GXSetNumChans(1);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        gx_pixel_dirty = 1;
    } else {
        GfxEnsurePixel(0);
    }
    GfxQuad((f32)ulx, (f32)uly, (f32)lrx, (f32)lry, 0.0f, 0.0f, 0.0f, 0.0f);
}

/* ======================================================================== 3D RSP pipeline */
static void Gfx3DBegin(void)
{
    Mtx44 proj;
    Mtx mv;
    s32 r, c;
    GXProjectionType projType = GX_PERSPECTIVE;
    u32 cullFront, cullBack;
    GXBool zEnable, zUpdate;

    if (rsp.hasProj) {
        f32 (*p)[4] = rsp.projStack[rsp.projTop];
        f32 invScale = 1.0f;
        /* Convert N64 clip Z [-w, +w] (near=-w, far=+w) to GX clip Z [-w, 0]
         * (near=-w, far=0): z_gx = 0.5 * (z_n64 - w). */
        if (p[3][2] == 0.0f && p[3][3] != 0.0f) {
            projType = GX_ORTHOGRAPHIC;
            invScale = 1.0f / p[3][3];
        } else if (p[3][2] != 0.0f) {
            invScale = -1.0f / p[3][2];
        }
        for (c = 0; c < 4; c++) {
            proj[0][c] = p[0][c] * invScale;
            proj[1][c] = p[1][c] * invScale;
            proj[2][c] = 0.5f * (p[2][c] - p[3][c]) * invScale;
            proj[3][c] = p[3][c] * invScale;
        }
        GXSetProjection(proj, projType);
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 4; c++) {
                mv[r][c] = rsp.mvStack[rsp.mvTop][r][c];
            }
        }
        GXLoadPosMtxImm(mv, GX_PNMTX0);
    } else {
        /* Use active MP4 Hu3D camera projection & view matrix */
        Mtx modelMtx, combined;
        if (Hu3DCameraNo >= 0 && Hu3DCameraNo < HU3D_CAM_MAX) {
            HU3DCAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
            MTXPerspective(proj, cam->fov, cam->aspect, cam->nnear, cam->ffar);
            GXSetProjection(proj, GX_PERSPECTIVE);
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 4; c++) {
                    modelMtx[r][c] = rsp.mvStack[rsp.mvTop][r][c];
                }
            }
            MTXConcat(Hu3DCameraMtx, modelMtx, combined);
            GXLoadPosMtxImm(combined, GX_PNMTX0);
        } else {
            MTXIdentity(mv);
            GXLoadPosMtxImm(mv, GX_PNMTX0);
        }
    }
    GXSetCurrentMtx(GX_PNMTX0);
    if (rsp.hasVp) {
        GXSetViewport(rsp.vpX, rsp.vpY, rsp.vpW, rsp.vpH, 0.0f, 1.0f);
    } else if (Hu3DCameraNo >= 0 && Hu3DCameraNo < HU3D_CAM_MAX) {
        HU3DCAMERA *cam = &Hu3DCamera[Hu3DCameraNo];
        GXSetViewport(cam->viewportX, cam->viewportY, cam->viewportW, cam->viewportH,
            cam->viewportNear, cam->viewportFar);
    } else {
        GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    }
    GfxApplyScissor();

    zEnable = (rdp.othL & Z_CMP) ? GX_TRUE : GX_FALSE;
    zUpdate = (rdp.othL & Z_UPD) ? GX_TRUE : GX_FALSE;
    GXSetZMode((zEnable || zUpdate) ? GX_TRUE : GX_FALSE, zEnable ? GX_LEQUAL : GX_ALWAYS, zUpdate);

    cullFront = (gfxUcode == N64_UCODE_F3DEX1) ? F3D1_CULL_FRONT : F3D2_CULL_FRONT;
    cullBack = (gfxUcode == N64_UCODE_F3DEX1) ? F3D1_CULL_BACK : F3D2_CULL_BACK;
    if ((rsp.geomMode & cullFront) && (rsp.geomMode & cullBack)) {
        GXSetCullMode(GX_CULL_ALL);
    } else if (rsp.geomMode & cullFront) {
        /* N64 RSP front is CCW, GX front is CW: swap polarity */
        GXSetCullMode(GX_CULL_BACK);
    } else if (rsp.geomMode & cullBack) {
        GXSetCullMode(GX_CULL_FRONT);
    } else {
        GXSetCullMode(GX_CULL_NONE);
    }

    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
}

static void GfxLoadVtx(const Vtx *src, s32 n, s32 v0)
{
    s32 i;
    f32 scaleS = ((f32)rsp.texScaleS / 65536.0f) / 32.0f;
    f32 scaleT = ((f32)rsp.texScaleT / 65536.0f) / 32.0f;

    if (src == NULL || n <= 0) {
        return;
    }
    for (i = 0; i < n; i++) {
        s32 idx = v0 + i;
        N64RspVtx *dst;
        const Vtx *v;

        if (idx < 0 || idx >= N64_VTX_BUF_MAX) {
            continue;
        }
        {
            s32 is_be = GfxPtrIsBe(src);
            dst = &rsp.vtx[idx];
            v = &src[i];
            dst->x = (f32)GfxRdS16(&v->v.ob[0], is_be);
            dst->y = (f32)GfxRdS16(&v->v.ob[1], is_be);
            dst->z = (f32)GfxRdS16(&v->v.ob[2], is_be);
            dst->s = (f32)GfxRdS16(&v->v.tc[0], is_be) * scaleS;
            dst->t = (f32)GfxRdS16(&v->v.tc[1], is_be) * scaleT;
        }
        if (rsp.geomMode & G_LIGHTING) {
            /* Approximate directional + ambient shading from signed vertex normal */
            f32 nx = (f32)v->n.n[0] / 127.0f;
            f32 ny = (f32)v->n.n[1] / 127.0f;
            f32 nz = (f32)v->n.n[2] / 127.0f;
            f32 ndotl = nx * 0.35f + ny * 0.75f + nz * 0.55f;
            s32 lit;
            if (ndotl < 0.0f) {
                ndotl = 0.0f;
            }
            lit = (s32)((0.45f + 0.55f * ndotl) * 255.0f);
            if (lit > 255) {
                lit = 255;
            }
            dst->r = (u8)lit;
            dst->g = (u8)lit;
            dst->b = (u8)lit;
            dst->a = v->n.a;
        } else {
            dst->r = v->v.cn[0];
            dst->g = v->v.cn[1];
            dst->b = v->v.cn[2];
            dst->a = v->v.cn[3];
        }
    }
}

static void GfxEmitTriVerts(s32 count, const s32 *idx, f32 tw, f32 th, f32 os, f32 ot, s32 hasTex)
{
    s32 i;
    s32 useUv = (hasTex && tw > 0.0f && th > 0.0f);
    f32 uvMul = ((rdp.othH & G_TP_PERSP) == 0U) ? 0.5f : 1.0f;
    f32 invTw = useUv ? (1.0f / tw) : 0.0f;
    f32 invTh = useUv ? (1.0f / th) : 0.0f;

    GXBegin(GX_TRIANGLES, GX_VTXFMT0, (u16)count);
    for (i = 0; i < count; i++) {
        s32 vi = idx[i];
        N64RspVtx *v;
        f32 u, vv;

        if (vi < 0 || vi >= N64_VTX_BUF_MAX) {
            vi = 0;
        }
        v = &rsp.vtx[vi];
        if (useUv) {
            u = ((v->s * uvMul) - os) * invTw;
            vv = ((v->t * uvMul) - ot) * invTh;
        } else {
            u = 0.0f;
            vv = 0.0f;
        }
        GXPosition3f32(v->x, v->y, v->z);
        GXColor4u8(v->r, v->g, v->b, v->a);
        GXTexCoord2f32(u, vv);
    }
    GXEnd();
}

static void GfxDrawLine3D(s32 v0, s32 v1, u8 halfWidth)
{
    N64RspVtx *a;
    N64RspVtx *b;
    u8 lw;

    if (v0 < 0 || v0 >= N64_VTX_BUF_MAX || v1 < 0 || v1 >= N64_VTX_BUF_MAX) {
        return;
    }
    if (!gx3d_ready) {
        Gfx3DBegin();
        gx3d_ready = 1;
    }
    GfxEnsurePixel((rsp.geomMode & G_SHADE) != 0);
    GXSetCullMode(GX_CULL_NONE);
    gx3d_ready = 0;
    lw = (u8)(((u32)halfWidth + 3U) * 6U);
    if (lw < 12U) {
        lw = 12U;
    }
    if (lw > 60U) {
        lw = 60U;
    }
    GXSetLineWidth(lw, GX_TO_ZERO);
    a = &rsp.vtx[v0];
    b = &rsp.vtx[v1];
    GXBegin(GX_LINES, GX_VTXFMT0, 2);
    GXPosition3f32(a->x, a->y, a->z);
    GXColor4u8(a->r, a->g, a->b, a->a);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(b->x, b->y, b->z);
    GXColor4u8(b->r, b->g, b->b, b->a);
    GXTexCoord2f32(0.0f, 0.0f);
    GXEnd();
}

static void GfxFlushTris(void)
{
    f32 tw = 1.0f, th = 1.0f, os = 0.0f, ot = 0.0f;
    s32 hasTex = 0;
    s32 usesTex;

    if (triBatchCnt <= 0) {
        return;
    }
    if (!gx3d_ready) {
        Gfx3DBegin();
        gx3d_ready = 1;
    }
    usesTex = GfxEnsurePixel((rsp.geomMode & G_SHADE) != 0);
    if (usesTex && rsp.texOn) {
        hasTex = GfxEnsureTex(rsp.texTile, &tw, &th, &os, &ot);
    }
    GfxEmitTriVerts(triBatchCnt, triBatchIdx, tw, th, os, ot, hasTex);
    triBatchCnt = 0;
}

static void GfxQueueTris(s32 triCount, const s32 *idx)
{
    s32 count = triCount * 3;
    s32 i;

    if (triBatchCnt + count > N64_TRI_BATCH_MAX) {
        GfxFlushTris();
    }
    for (i = 0; i < count; i++) {
        triBatchIdx[triBatchCnt++] = idx[i];
    }
}

static void GfxPushMtx(const void *addr, s32 isProj, s32 isLoad, s32 isPush)
{
    f32 inMtx[4][4];

    N64MtxDecode(addr, inMtx);
    if (isProj) {
        if (isPush && rsp.projTop < N64_PR_STACK_MAX - 1) {
            Mtx44Copy(rsp.projStack[rsp.projTop], rsp.projStack[rsp.projTop + 1]);
            rsp.projTop++;
        }
        if (isLoad) {
            Mtx44Copy(inMtx, rsp.projStack[rsp.projTop]);
        } else {
            Mtx44Mul(rsp.projStack[rsp.projTop], inMtx, rsp.projStack[rsp.projTop]);
        }
        rsp.hasProj = 1;
    } else {
        if (isPush && rsp.mvTop < N64_MV_STACK_MAX - 1) {
            Mtx44Copy(rsp.mvStack[rsp.mvTop], rsp.mvStack[rsp.mvTop + 1]);
            rsp.mvTop++;
        }
        if (isLoad) {
            Mtx44Copy(inMtx, rsp.mvStack[rsp.mvTop]);
        } else {
            Mtx44Mul(rsp.mvStack[rsp.mvTop], inMtx, rsp.mvStack[rsp.mvTop]);
        }
    }
}

static void GfxPopMtx(s32 isProj, s32 count)
{
    if (count < 1) {
        count = 1;
    }
    if (isProj) {
        rsp.projTop -= count;
        if (rsp.projTop < 0) {
            rsp.projTop = 0;
        }
    } else {
        rsp.mvTop -= count;
        if (rsp.mvTop < 0) {
            rsp.mvTop = 0;
        }
    }
}

/* ======================================================================== interpreter */
static void *GfxAddr(uintptr_t a)
{
    if (a == 0u) {
        return NULL;
    }
    if (a < 0x10000000ULL) {
        uintptr_t base = rdp.seg[(a >> 24) & 15];
        if (!PpcPtrValidAlign((const void *)base, 1)) {
            return NULL;
        }
        return (void *)(base + (a & 0xFFFFFFULL));
    }
    if (!PpcPtrValidAlign((const void *)a, 1)) {
        return NULL;
    }
    return (void *)a;
}

static void GfxRestore(void)
{
    Mtx dummy;

    if (Hu3DCameraNo >= 0 && Hu3DCameraNo < HU3D_CAM_MAX) {
        Hu3DCameraSet(Hu3DCameraNo, dummy);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_1);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
}

static void GfxDrawList(N64GfxCmd *dl, N64GfxCmd *end)
{
    N64GfxCmd *stack[10];
    s32 sp = 0, n = 0;
    u32 w0, op;
    uintptr_t w1;
    s32 mode = 0; /* 0 = none, 1 = 2D screen, 2 = 3D RSP */
    s32 f3d1 = (gfxUcode == N64_UCODE_F3DEX1);
    u32 half1Op = f3d1 ? F3D1_RDPHALF_1 : G_RDPHALF_1;
    u32 half2Op = f3d1 ? F3D1_RDPHALF_2 : G_RDPHALF_2;

    if (dl == NULL || end == NULL || end <= dl) {
        return;
    }
    rsp.mvTop = 0;
    Mtx44Identity(rsp.mvStack[0]);
    rsp.projTop = 0;
    Mtx44Identity(rsp.projStack[0]);
    rsp.hasProj = 0;
    rsp.hasVp = 0;
    gx3d_ready = 0;
    gx_pixel_dirty = 1;
    gx_pixel_shade = -1;
    gx_uses_tex = 0;
    gx_tex_dirty = 1;
    gx_tex_tile = -1;
    triBatchCnt = 0;
    rdp.tlut_dirty = 1;
    gfxPalHashGen++;
    if (gfxPalHashGen == 0u) {
        memset(gfxPalMemo, 0, sizeof(gfxPalMemo));
        gfxPalHashGen = 1u;
    }

    while (n++ < 20000) {
        if (sp == 0 && dl >= end) {
            break;
        }
        w0 = dl->words.w0;
        w1 = dl->words.w1;
        dl++;
        op = w0 >> 24;

        /* Flush queued 3D triangles before any non-triangle command */
        if (triBatchCnt > 0) {
            if (f3d1) {
                if (op != F3D1_TRI1 && op != F3D1_TRI2) {
                    GfxFlushTris();
                }
            } else {
                if (op != G_TRI1 && op != G_TRI2 && op != G_QUAD) {
                    GfxFlushTris();
                }
            }
        }

        /* ---- shared RDP commands (0xE4..0xFF) ---- */
        switch (op) {
        case G_RDPLOADSYNC:
        case G_RDPPIPESYNC:
        case G_RDPTILESYNC:
        case G_RDPFULLSYNC:
        case G_SETPRIMDEPTH:
        case G_SETCONVERT:
        case G_SETKEYR:
        case G_SETKEYGB:
            continue;
        case G_SETZIMG:
            rdp.zimg = w1;
            continue;
        case G_SETCIMG:
            rdp.cimg = w1;
            continue;
        case G_RDPSETOTHERMODE: {
            u32 newH = w0 & 0xFFFFFFu;
            if (rdp.othH != newH) {
                rdp.othH = newH;
                gx_pixel_dirty = 1;
                gx_tex_dirty = 1;
            }
            if (rdp.othL != w1) {
                rdp.othL = w1;
                gx3d_ready = 0;
                gx_pixel_dirty = 1;
            }
            continue;
        }
        case G_SETCOMBINE: {
            u32 c0 = w0 & 0xFFFFFFu;
            if (rdp.cmb0 != c0 || rdp.cmb1 != w1) {
                rdp.cmb0 = c0;
                rdp.cmb1 = w1;
                gx_pixel_dirty = 1;
            }
            continue;
        }
        case G_SETPRIMCOLOR: {
            u8 lod = (u8)(w0 & 0xFF);
            u8 r = (u8)(w1 >> 24);
            u8 g = (u8)(w1 >> 16);
            u8 b = (u8)(w1 >> 8);
            u8 a = (u8)w1;
            if (rdp.primLod != lod || rdp.prim.r != r || rdp.prim.g != g ||
                rdp.prim.b != b || rdp.prim.a != a) {
                rdp.primLod = lod;
                rdp.prim.r = r;
                rdp.prim.g = g;
                rdp.prim.b = b;
                rdp.prim.a = a;
                gx_pixel_dirty = 1;
            }
            continue;
        }
        case G_SETENVCOLOR: {
            u8 r = (u8)(w1 >> 24);
            u8 g = (u8)(w1 >> 16);
            u8 b = (u8)(w1 >> 8);
            u8 a = (u8)w1;
            if (rdp.env.r != r || rdp.env.g != g || rdp.env.b != b || rdp.env.a != a) {
                rdp.env.r = r;
                rdp.env.g = g;
                rdp.env.b = b;
                rdp.env.a = a;
                gx_pixel_dirty = 1;
            }
            continue;
        }
        case G_SETBLENDCOLOR: {
            u8 r = (u8)(w1 >> 24);
            u8 g = (u8)(w1 >> 16);
            u8 b = (u8)(w1 >> 8);
            u8 a = (u8)w1;
            if (rdp.blend.r != r || rdp.blend.g != g || rdp.blend.b != b || rdp.blend.a != a) {
                rdp.blend.r = r;
                rdp.blend.g = g;
                rdp.blend.b = b;
                rdp.blend.a = a;
                gx_pixel_dirty = 1;
            }
            continue;
        }
        case G_SETFOGCOLOR:
            rdp.fog.r = (u8)(w1 >> 24);
            rdp.fog.g = (u8)(w1 >> 16);
            rdp.fog.b = (u8)(w1 >> 8);
            rdp.fog.a = (u8)w1;
            continue;
        case G_SETFILLCOLOR:
            rdp.fill = w1;
            continue;
        case G_SETSCISSOR: {
            s32 x0 = (s32)((w0 >> 12) & 0xFFF);
            s32 y0 = (s32)(w0 & 0xFFF);
            s32 x1 = (s32)((w1 >> 12) & 0xFFF);
            s32 y1 = (s32)(w1 & 0xFFF);
            if (rdp.scX0 != x0 || rdp.scY0 != y0 || rdp.scX1 != x1 || rdp.scY1 != y1) {
                rdp.scX0 = x0;
                rdp.scY0 = y0;
                rdp.scX1 = x1;
                rdp.scY1 = y1;
                gx3d_ready = 0;
                if (mode == 1) {
                    GfxApplyScissor();
                }
            }
            continue;
        }
        case G_SETTIMG:
            rdp.timgFmt = (u8)((w0 >> 21) & 7);
            rdp.timgSiz = (u8)((w0 >> 19) & 3);
            rdp.timgWidth = (u16)((w0 & 0xFFF) + 1);
            rdp.timg = (u8 *)GfxAddr(w1);
            if (rdp.timgSiz == G_IM_SIZ_16b) {
                rdp.tlut_dirty = 1;
            }
            continue;
        case G_SETTILE: {
            s32 tIdx = (s32)((w1 >> 24) & 7);
            N64GfxTile *tl = &rdp.tile[tIdx];
            u8 fmt = (u8)((w0 >> 21) & 7);
            u8 siz = (u8)((w0 >> 19) & 3);
            u16 line = (u16)((w0 >> 9) & 0x1FF);
            u16 tmem = (u16)(w0 & 0x1FF);
            u8 pal = (u8)((w1 >> 20) & 15);
            u8 cmt = (u8)((w1 >> 18) & 3);
            u8 maskt = (u8)((w1 >> 14) & 15);
            u8 shiftt = (u8)((w1 >> 10) & 15);
            u8 cms = (u8)((w1 >> 8) & 3);
            u8 masks = (u8)((w1 >> 4) & 15);
            u8 shifts = (u8)(w1 & 15);
            if (tl->fmt != fmt || tl->siz != siz || tl->line != line || tl->tmem != tmem ||
                tl->pal != pal || tl->cmt != cmt || tl->maskt != maskt || tl->shiftt != shiftt ||
                tl->cms != cms || tl->masks != masks || tl->shifts != shifts) {
                tl->fmt = fmt;
                tl->siz = siz;
                tl->line = line;
                tl->tmem = tmem;
                tl->pal = pal;
                tl->cmt = cmt;
                tl->maskt = maskt;
                tl->shiftt = shiftt;
                tl->cms = cms;
                tl->masks = masks;
                tl->shifts = shifts;
                if (tIdx == gx_tex_tile) {
                    gx_tex_dirty = 1;
                }
            }
            continue;
        }
        case G_SETTILESIZE: {
            s32 tIdx = (s32)((w1 >> 24) & 7);
            N64GfxTile *tl = &rdp.tile[tIdx];
            u16 uls = (u16)((w0 >> 12) & 0xFFF);
            u16 ult = (u16)(w0 & 0xFFF);
            u16 lrs = (u16)((w1 >> 12) & 0xFFF);
            u16 lrt = (u16)(w1 & 0xFFF);
            if (tl->uls != uls || tl->ult != ult || tl->lrs != lrs || tl->lrt != lrt) {
                tl->uls = uls;
                tl->ult = ult;
                tl->lrs = lrs;
                tl->lrt = lrt;
                if (tIdx == gx_tex_tile) {
                    gx_tex_dirty = 1;
                }
            }
            continue;
        }
        case G_LOADTILE:
        case G_LOADBLOCK: {
            N64GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            N64GfxLoad *l;
            u32 uls = (w0 >> 12) & 0xFFF;
            u32 ult = w0 & 0xFFF;
            u32 lrs = (w1 >> 12) & 0xFFF;
            u32 j;
            for (j = 0; j < 8; j++) {
                if (rdp.load[j].used && rdp.load[j].tmem == tl->tmem) {
                    rdp.load[j].used = 0;
                }
            }
            l = &rdp.load[rdp.loadNext];
            rdp.loadNext = (rdp.loadNext + 1) & 7;
            l->used = 1;
            l->block = (u8)(op == G_LOADBLOCK);
            l->siz = rdp.timgSiz;
            l->tmem = tl->tmem;
            l->line = tl->line;
            l->addr = rdp.timg;
            l->width = rdp.timgWidth;
            if (op == G_LOADBLOCK) {
                u32 texels = (lrs >= uls) ? ((lrs - uls) + 1) : 1;
                l->uls = (u16)uls;
                l->ult = (u16)ult;
                l->bytes = texels * GfxSizBits(rdp.timgSiz) / 8;
            } else {
                u32 lrt = w1 & 0xFFF;
                u32 w_px = ((lrs >> 2) >= (uls >> 2)) ? (((lrs >> 2) - (uls >> 2)) + 1) : 1;
                u32 h_px = ((lrt >> 2) >= (ult >> 2)) ? (((lrt >> 2) - (ult >> 2)) + 1) : 1;
                l->uls = (u16)(uls >> 2);
                l->ult = (u16)(ult >> 2);
                if (l->line == 0) {
                    l->line = (u16)((w_px * GfxSizBits(rdp.timgSiz) / 8 + 7) / 8);
                }
                l->bytes = h_px * (u32)l->line * 8;
            }
            tl->uls = (u16)uls;
            tl->ult = (u16)ult;
            tl->lrs = (u16)lrs;
            tl->lrt = (u16)(w1 & 0xFFF);
            gx_tex_dirty = 1;
            continue;
        }
        case G_LOADTLUT: {
            N64GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            N64GfxTlut *t;
            u16 count = (u16)((((w1 >> 12) & 0xFFF) >> 2) + 1);
            u32 t_lo = (u32)tl->tmem;
            u32 t_hi = t_lo + (u32)count;
            u32 j;
            for (j = 0; j < 8; j++) {
                if (rdp.tlut[j].addr != NULL) {
                    u32 o_lo = (u32)rdp.tlut[j].tmem;
                    u32 o_hi = o_lo + (u32)rdp.tlut[j].count;
                    if (o_lo < t_hi && t_lo < o_hi) {
                        rdp.tlut[j].addr = NULL;
                        rdp.tlut[j].count = 0;
                    }
                }
            }
            t = &rdp.tlut[rdp.tlutNext];
            rdp.tlutNext = (rdp.tlutNext + 1) & 7;
            t->tmem = tl->tmem;
            t->count = count;
            t->addr = (u16 *)rdp.timg;
            rdp.tlut_dirty = 1;
            gx_tex_dirty = 1;
            continue;
        }
        case G_TEXRECT:
        case G_TEXRECTFLIP:
            if ((sp > 0 || dl < end) && (dl[0].words.w0 >> 24) == half1Op) {
                rdp.half1 = dl[0].words.w1;
                dl++;
            }
            if ((sp > 0 || dl < end) && (dl[0].words.w0 >> 24) == half2Op) {
                rdp.half2 = dl[0].words.w1;
                dl++;
            }
            if ((rdp.zimg != 0u && rdp.cimg == rdp.zimg) ||
                (rdp.cimg >= 0x80000000u && rdp.cimg < 0x81800000u)) {
                continue;
            }
            if (mode != 1) {
                GfxScreenBegin();
                mode = 1;
                gx3d_ready = 0;
            }
            GfxTexRect(w0, w1, op == G_TEXRECTFLIP);
            continue;
        case G_FILLRECT:
            if ((rdp.zimg != 0u && rdp.cimg == rdp.zimg) ||
                (rdp.cimg >= 0x80000000u && rdp.cimg < 0x81800000u)) {
                continue;
            }
            if (mode != 1) {
                GfxScreenBegin();
                mode = 1;
                gx3d_ready = 0;
            }
            GfxFillRect(w0, w1);
            continue;
        default:
            break;
        }

        /* ---- microcode-specific RSP commands ---- */
        if (f3d1) {
            switch (op) {
            case F3D1_SPNOOP:
            case F3D1_NOOP:
            case F3D1_CULLDL:
            case F3D1_BRANCH_Z:
            case F3D1_LOAD_UCODE:
                break;
            case F3D1_DL: {
                N64GfxCmd *nextDl = (N64GfxCmd *)GfxAddr(w1);
                if (nextDl == NULL) {
                    if (((w0 >> 16) & 1) != 0) {
                        if (sp == 0) {
                            goto done;
                        }
                        dl = stack[--sp];
                    }
                    break;
                }
                if (!((w0 >> 16) & 1) && sp < 10) {
                    stack[sp++] = dl;
                }
                dl = nextDl;
                break;
            }
            case F3D1_ENDDL:
                if (sp == 0) {
                    goto done;
                }
                dl = stack[--sp];
                break;
            case F3D1_RDPHALF_1:
                rdp.half1 = w1;
                break;
            case F3D1_RDPHALF_2:
                rdp.half2 = w1;
                break;
            case F3D1_MOVEWORD:
                if ((w0 & 0xFF) == G_MW_SEGMENT) {
                    rdp.seg[(((w0 >> 8) & 0xFFFF) >> 2) & 15] = w1;
                }
                break;
            case F3D1_SETOTHERMODE_H: {
                u32 sft = (w0 >> 8) & 0xFF;
                u32 len = w0 & 0xFF;
                u32 mask = ((len >= 32) ? 0xFFFFFFFFu : ((1u << len) - 1u)) << sft;
                u32 newH = (rdp.othH & ~mask) | (w1 & mask);
                if (newH != rdp.othH) {
                    rdp.othH = newH;
                    gx_pixel_dirty = 1;
                    gx_tex_dirty = 1;
                }
                break;
            }
            case F3D1_SETOTHERMODE_L: {
                u32 sft = (w0 >> 8) & 0xFF;
                u32 len = w0 & 0xFF;
                u32 mask = ((len >= 32) ? 0xFFFFFFFFu : ((1u << len) - 1u)) << sft;
                u32 newL = (rdp.othL & ~mask) | (w1 & mask);
                if (newL != rdp.othL) {
                    rdp.othL = newL;
                    gx3d_ready = 0;
                    gx_pixel_dirty = 1;
                }
                break;
            }
            case F3D1_SETGEOMETRYMODE: {
                u32 oldMode = rsp.geomMode;
                rsp.geomMode |= w1;
                if ((oldMode ^ rsp.geomMode) & (F3D1_CULL_FRONT | F3D1_CULL_BACK)) {
                    gx3d_ready = 0;
                }
                break;
            }
            case F3D1_CLEARGEOMMODE: {
                u32 oldMode = rsp.geomMode;
                rsp.geomMode &= ~w1;
                if ((oldMode ^ rsp.geomMode) & (F3D1_CULL_FRONT | F3D1_CULL_BACK)) {
                    gx3d_ready = 0;
                }
                break;
            }
            case F3D1_TEXTURE:
                rsp.texTile = (u8)((w0 >> 8) & 7);
                rsp.texOn = (u8)(w0 & 0xFF);
                rsp.texScaleS = (u16)(w1 >> 16);
                rsp.texScaleT = (u16)(w1 & 0xFFFF);
                break;
            case F3D1_MTX: {
                u32 p = (w0 >> 16) & 0xFF;
                GfxPushMtx(GfxAddr(w1), (p & F3D1_MTX_PROJECTION) != 0,
                    (p & F3D1_MTX_LOAD) != 0, (p & F3D1_MTX_PUSH) != 0);
                gx3d_ready = 0;
                break;
            }
            case F3D1_POPMTX:
                GfxPopMtx((w1 & F3D1_MTX_PROJECTION) != 0, 1);
                gx3d_ready = 0;
                break;
            case F3D1_MOVEMEM:
                if (((w0 >> 16) & 0xFF) == 0x80) {
                    const Vp *vp = (const Vp *)GfxAddr(w1);
                    if (vp != NULL) {
                        s32 vbe = GfxPtrIsBe(vp);
                        f32 hw = (f32)GfxRdS16(&vp->vp.vscale[0], vbe) / 4.0f;
                        f32 hh = (f32)GfxRdS16(&vp->vp.vscale[1], vbe) / 4.0f;
                        f32 cx = (f32)GfxRdS16(&vp->vp.vtrans[0], vbe) / 4.0f;
                        f32 cy = (f32)GfxRdS16(&vp->vp.vtrans[1], vbe) / 4.0f;
                        rsp.vpX = (cx - hw) * 2.0f;
                        rsp.vpY = (cy - hh) * 2.0f;
                        rsp.vpW = hw * 4.0f;
                        rsp.vpH = hh * 4.0f;
                        rsp.hasVp = 1;
                        gx3d_ready = 0;
                    }
                }
                break;
            case F3D1_VTX: {
                s32 v0 = (s32)(((w0 >> 16) & 0xFF) >> 1);
                s32 cnt = (s32)((w0 >> 10) & 0x3F);
                if (cnt == 0) {
                    cnt = (s32)(((w0 & 0x3FF) + 1) / sizeof(Vtx));
                }
                GfxLoadVtx((const Vtx *)GfxAddr(w1), cnt, v0);
                break;
            }
            case F3D1_MODIFYVTX: {
                s32 vi = (s32)((w0 & 0xFFFF) >> 1);
                u32 where = (w0 >> 16) & 0xFF;
                if (vi >= 0 && vi < N64_VTX_BUF_MAX) {
                    if (where == G_MWO_POINT_RGBA) {
                        rsp.vtx[vi].r = (u8)(w1 >> 24);
                        rsp.vtx[vi].g = (u8)(w1 >> 16);
                        rsp.vtx[vi].b = (u8)(w1 >> 8);
                        rsp.vtx[vi].a = (u8)w1;
                    } else if (where == G_MWO_POINT_ST) {
                        rsp.vtx[vi].s = (f32)(s16)(w1 >> 16) / 32.0f;
                        rsp.vtx[vi].t = (f32)(s16)(w1 & 0xFFFF) / 32.0f;
                    }
                }
                break;
            }
            case F3D1_TRI1: {
                s32 idx[3];
                idx[0] = (s32)(((w1 >> 16) & 0xFF) >> 1);
                idx[1] = (s32)(((w1 >> 8) & 0xFF) >> 1);
                idx[2] = (s32)((w1 & 0xFF) >> 1);
                GfxQueueTris(1, idx);
                mode = 2;
                break;
            }
            case F3D1_TRI2: {
                s32 idx[6];
                idx[0] = (s32)(((w0 >> 16) & 0xFF) >> 1);
                idx[1] = (s32)(((w0 >> 8) & 0xFF) >> 1);
                idx[2] = (s32)((w0 & 0xFF) >> 1);
                idx[3] = (s32)(((w1 >> 16) & 0xFF) >> 1);
                idx[4] = (s32)(((w1 >> 8) & 0xFF) >> 1);
                idx[5] = (s32)((w1 & 0xFF) >> 1);
                GfxQueueTris(2, idx);
                mode = 2;
                break;
            }
            case F3D1_LINE3D:
                break;
            default:
                if (!(gfxWarned & 2)) {
                    gfxWarned |= 2;
                    OSReport("n64gfx(F3DEX1): unknown cmd %08X %08X\n", w0, w1);
                }
                break;
            }
        } else {
            switch (op) {
            case G_NOOP:
            case G_SPNOOP:
            case G_CULLDL:
            case G_BRANCH_Z:
            case G_LOAD_UCODE:
                break;
            case G_DL: {
                N64GfxCmd *nextDl = (N64GfxCmd *)GfxAddr(w1);
                if (nextDl == NULL) {
                    if (((w0 >> 16) & 1) != 0) {
                        if (sp == 0) {
                            goto done;
                        }
                        dl = stack[--sp];
                    }
                    break;
                }
                if (!((w0 >> 16) & 1) && sp < 10) {
                    stack[sp++] = dl;
                }
                dl = nextDl;
                break;
            }
            case G_ENDDL:
                if (sp == 0) {
                    goto done;
                }
                dl = stack[--sp];
                break;
            case G_RDPHALF_1:
                rdp.half1 = w1;
                break;
            case G_RDPHALF_2:
                rdp.half2 = w1;
                break;
            case G_MOVEWORD:
                if (((w0 >> 16) & 0xFF) == G_MW_SEGMENT) {
                    rdp.seg[((w0 & 0xFFFF) >> 2) & 15] = w1;
                }
                break;
            case G_SETOTHERMODE_H: {
                u32 len = (w0 & 0xFF) + 1;
                u32 sft_in = (w0 >> 8) & 0xFF;
                if (sft_in + len <= 32) {
                    u32 sft = 32 - sft_in - len;
                    u32 mask = ((len >= 32) ? 0xFFFFFFFFu : ((1u << len) - 1u)) << sft;
                    u32 newH = (rdp.othH & ~mask) | (w1 & mask);
                    if (newH != rdp.othH) {
                        rdp.othH = newH;
                        gx_pixel_dirty = 1;
                        gx_tex_dirty = 1;
                    }
                }
                break;
            }
            case G_SETOTHERMODE_L: {
                u32 len = (w0 & 0xFF) + 1;
                u32 sft_in = (w0 >> 8) & 0xFF;
                if (sft_in + len <= 32) {
                    u32 sft = 32 - sft_in - len;
                    u32 mask = ((len >= 32) ? 0xFFFFFFFFu : ((1u << len) - 1u)) << sft;
                    u32 newL = (rdp.othL & ~mask) | (w1 & mask);
                    if (newL != rdp.othL) {
                        rdp.othL = newL;
                        gx3d_ready = 0;
                        gx_pixel_dirty = 1;
                    }
                }
                break;
            }
            case G_GEOMETRYMODE: {
                u32 oldMode = rsp.geomMode;
                rsp.geomMode = (rsp.geomMode & (w0 & 0xFFFFFFu)) | w1;
                if ((oldMode ^ rsp.geomMode) & (F3D2_CULL_FRONT | F3D2_CULL_BACK)) {
                    gx3d_ready = 0;
                }
                break;
            }
            case G_TEXTURE:
                rsp.texTile = (u8)((w0 >> 8) & 7);
                rsp.texOn = (u8)(w0 & 0xFF);
                rsp.texScaleS = (u16)(w1 >> 16);
                rsp.texScaleT = (u16)(w1 & 0xFFFF);
                break;
            case G_MTX: {
                u32 p = (w0 & 0xFF) ^ F3D2_MTX_PUSH;
                GfxPushMtx(GfxAddr(w1), (p & F3D2_MTX_PROJECTION) != 0,
                    (p & F3D2_MTX_LOAD) != 0, (p & F3D2_MTX_PUSH) != 0);
                gx3d_ready = 0;
                break;
            }
            case G_POPMTX: {
                s32 cnt = (s32)(w1 / 64u);
                GfxPopMtx(0, cnt > 0 ? cnt : 1);
                gx3d_ready = 0;
                break;
            }
            case G_MOVEMEM:
                if ((w0 & 0xFF) == G_MV_VIEWPORT) {
                    const Vp *vp = (const Vp *)GfxAddr(w1);
                    if (vp != NULL) {
                        s32 vbe = GfxPtrIsBe(vp);
                        f32 hw = (f32)GfxRdS16(&vp->vp.vscale[0], vbe) / 4.0f;
                        f32 hh = (f32)GfxRdS16(&vp->vp.vscale[1], vbe) / 4.0f;
                        f32 cx = (f32)GfxRdS16(&vp->vp.vtrans[0], vbe) / 4.0f;
                        f32 cy = (f32)GfxRdS16(&vp->vp.vtrans[1], vbe) / 4.0f;
                        rsp.vpX = (cx - hw) * 2.0f;
                        rsp.vpY = (cy - hh) * 2.0f;
                        rsp.vpW = hw * 4.0f;
                        rsp.vpH = hh * 4.0f;
                        rsp.hasVp = 1;
                        gx3d_ready = 0;
                    }
                }
                break;
            case G_VTX: {
                s32 cnt = (s32)((w0 >> 12) & 0xFF);
                s32 vEnd = (s32)((w0 >> 1) & 0x7F);
                s32 v0 = vEnd - cnt;
                GfxLoadVtx((const Vtx *)GfxAddr(w1), cnt, v0);
                break;
            }
            case G_MODIFYVTX: {
                s32 vi = (s32)((w0 & 0xFFFF) >> 1);
                u32 where = (w0 >> 16) & 0xFF;
                if (vi >= 0 && vi < N64_VTX_BUF_MAX) {
                    if (where == G_MWO_POINT_RGBA) {
                        rsp.vtx[vi].r = (u8)(w1 >> 24);
                        rsp.vtx[vi].g = (u8)(w1 >> 16);
                        rsp.vtx[vi].b = (u8)(w1 >> 8);
                        rsp.vtx[vi].a = (u8)w1;
                    } else if (where == G_MWO_POINT_ST) {
                        rsp.vtx[vi].s = (f32)(s16)(w1 >> 16) / 32.0f;
                        rsp.vtx[vi].t = (f32)(s16)(w1 & 0xFFFF) / 32.0f;
                    }
                }
                break;
            }
            case G_TRI1: {
                s32 idx[3];
                idx[0] = (s32)(((w0 >> 16) & 0xFF) >> 1);
                idx[1] = (s32)(((w0 >> 8) & 0xFF) >> 1);
                idx[2] = (s32)((w0 & 0xFF) >> 1);
                GfxQueueTris(1, idx);
                mode = 2;
                break;
            }
            case G_TRI2:
            case G_QUAD: {
                s32 idx[6];
                idx[0] = (s32)(((w0 >> 16) & 0xFF) >> 1);
                idx[1] = (s32)(((w0 >> 8) & 0xFF) >> 1);
                idx[2] = (s32)((w0 & 0xFF) >> 1);
                idx[3] = (s32)(((w1 >> 16) & 0xFF) >> 1);
                idx[4] = (s32)(((w1 >> 8) & 0xFF) >> 1);
                idx[5] = (s32)((w1 & 0xFF) >> 1);
                GfxQueueTris(2, idx);
                mode = 2;
                break;
            }
            case G_LINE3D: {
                s32 v0 = (s32)(((w0 >> 16) & 0xFF) >> 1);
                s32 v1 = (s32)(((w0 >> 8) & 0xFF) >> 1);
                u8 hw = (u8)(w0 & 0xFF);
                GfxDrawLine3D(v0, v1, hw);
                mode = 2;
                break;
            }
            default:
                if (!(gfxWarned & 2)) {
                    gfxWarned |= 2;
                    OSReport("n64gfx(F3DEX2): unknown cmd %08X %08X\n", w0, w1);
                }
                break;
            }
        }
    }
done:
    if (triBatchCnt > 0) {
        GfxFlushTris();
    }
    if (mode != 0) {
        GfxRestore();
    }
}
