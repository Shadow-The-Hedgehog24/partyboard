/* MP3 port: N64 display lists drawn with GX.
 *
 * About a third of the MP3 minigames draw part of their screen with raw N64 graphics commands (gbi.h
 * macros writing to gMainGfxPos): scrolling backgrounds, HUD strips, generated meshes. The game code is
 * kept as MP3 wrote it; its commands go into lists here and are drawn by this interpreter:
 *  - commands written while the MP3 objects run (MP3 put them in the frame's list before any model)
 *    are drawn at the start of the first camera pass, under everything else (layer 0 hook);
 *  - draw callbacks (MP3 func_8001AC8C_main) become MP4 hook models; once per MP3 frame each callback
 *    runs once for every camera it draws in, like on the N64, and its list is drawn in that camera's pass.
 * MP3 logic runs at 30 Hz: the lists are made on MP3 frames and drawn again on the MP4 frame between.
 *
 * The RDP part (texture rectangles, fill rectangles, texture loads, TLUTs, the colour combiner, render
 * modes) follows the RDP: texels are read straight from the MP3 texture data in memory the way TMEM would
 * hold them, decoded to GX RGBA8 (cached), and the combiner (a - b) * c + d becomes three TEV stages per
 * cycle. The N64 screen is 320x240; the MP4 screen is 640x480, so every coordinate is doubled. */
#include "mp3/mp3lib.h"
#include "game/hsfman.h"
#include "game/memory.h"
#include "game/init.h"
#include "dolphin.h"
#include "string.h"

#define _LANGUAGE_C
#define F3DEX_GBI_2
#include "mp3/PR/gbi.h"

#define GFX_BG_MAX 3072      /* commands written by the objects in one MP3 frame */
#define GFX_CB_MAX 8         /* draw callbacks */
#define GFX_CB_LIST 2048     /* commands per callback per camera */
#define GFX_CAMS 4
#define GFX_TEX_MAX 64       /* decoded textures kept */

typedef void (*Mp3GfxFunc)(Gfx **, s32, s32);

typedef struct {
    s16 model;               /* MP4 hook model, -1 = free */
    Mp3GfxFunc func;
    Gfx *list[GFX_CAMS];
    Gfx *end[GFX_CAMS];
} GfxCallback;

Gfx *Mp3GfxPos;              /* MP3 gMainGfxPos */
static Gfx *gfxBg;
static Gfx *gfxBgEnd;
static GfxCallback gfxCb[GFX_CB_MAX];
static s32 gfxOn;
static s32 gfxDrawFrame;     /* MP4 frames drawn, for the texture cache */
static Gfx gfxDummy[64];     /* gMainGfxPos outside a list (should not happen; keeps writes harmless) */

/* ---- RDP state ---- */
typedef struct {
    u8 fmt, siz, pal, cms, cmt, masks, maskt, shifts, shiftt;
    u16 line, tmem;
    u16 uls, ult, lrs, lrt;  /* 10.2 */
} GfxTile;

typedef struct {
    u8 used, block;
    u8 siz;
    u16 tmem, line;          /* line of the load tile, in 64-bit words */
    u8 *addr;
    u16 width;               /* image width in texels of the load size */
    u16 uls, ult;            /* texels */
    u32 bytes;               /* bytes written to TMEM */
} GfxLoad;

typedef struct {
    u16 tmem, count;         /* TMEM entries 256..511 */
    u16 *addr;
} GfxTlut;

static struct {
    u32 othH, othL;
    u32 cmb0, cmb1;
    GXColor prim, env, blend, fog;
    u32 fill;
    u8 primLod;
    GfxTile tile[8];
    u8 *timg;
    u8 timgFmt, timgSiz;
    u16 timgWidth;
    GfxLoad load[8];
    s32 loadNext;
    GfxTlut tlut[8];
    s32 tlutNext;
    s32 scX0, scY0, scX1, scY1; /* 10.2 */
    u32 half1, half2;
    uintptr_t seg[16];
} rdp;

/* ---- texture cache ---- */
typedef struct {
    u8 *src;                 /* key: texel source of TMEM byte 0 of the tile */
    u16 *pal;
    u32 key[6];
    u16 w, h;
    u8 *data;
    u32 size;
    s32 frame;
    GXTexObj obj;
} GfxTex;

static GfxTex gfxTex[GFX_TEX_MAX];
static s32 gfxTexNew;

static void GfxResetRdp(void)
{
    memset(&rdp, 0, sizeof(rdp));
    rdp.scX1 = 320 << 2;
    rdp.scY1 = 240 << 2;
}

/* ======================================================================== lib side */
static void GfxStart(void);
void Mp3GfxInit(void)
{
    s32 i;

    for (i = 0; i < GFX_CB_MAX; i++) {
        gfxCb[i].model = -1;
    }
    for (i = 0; i < GFX_TEX_MAX; i++) {
        gfxTex[i].data = NULL;
        gfxTex[i].size = 0;
    }
    gfxBg = gfxBgEnd = NULL;
    gfxOn = 0;
    gfxTexNew = 0;
    Mp3GfxPos = gfxDummy;
    GfxResetRdp();
    GfxStart();
}

static void GfxDrawList(Gfx *dl, Gfx *end);
static void GfxLayerHook(s16 layer);

static void GfxStart(void)
{
    if (!gfxOn) {
        gfxOn = 1;
        gfxBg = HuMemDirectMallocNum(HEAP_HEAP, GFX_BG_MAX * sizeof(Gfx), HU_MEMNUM_OVL);
        gfxBgEnd = gfxBg;
        Hu3DLayerHookSet(0, GfxLayerHook);
    }
}

/* MP3 frame start: the objects' commands go to the background list */
void Mp3GfxTickBegin(void)
{
    if (gfxBg != NULL) {
        Mp3GfxPos = gfxBg;
    } else {
        Mp3GfxPos = gfxDummy;
    }
}

/* MP3 frame end: close the background list, run the draw callbacks once per camera */
void Mp3GfxTickEnd(void)
{
    s32 i, c;
    GfxCallback *cb;
    HU3DMODEL *m;

    if (gfxBg != NULL) {
        if (Mp3GfxPos >= gfxBg && Mp3GfxPos <= gfxBg + GFX_BG_MAX) {
            gfxBgEnd = Mp3GfxPos;
        } else {
            gfxBgEnd = gfxBg;
        }
        if (gfxBgEnd - gfxBg > GFX_BG_MAX - 64) {
            OSReport("mp3gfx: background list nearly full (%d)\n", gfxBgEnd - gfxBg);
        }
    }
    for (i = 0, cb = gfxCb; i < GFX_CB_MAX; i++, cb++) {
        if (cb->model < 0) {
            continue;
        }
        m = &Hu3DData[cb->model];
        if (m->hsf == NULL || m->hookFunc == NULL || m->hookData != cb) {
            cb->model = -1;
            continue;
        }
        for (c = 0; c < GFX_CAMS; c++) {
            cb->end[c] = cb->list[c];
            if ((m->attr & HU3D_ATTR_DISPOFF) || !(m->cameraBit & (1 << c)) || !Mp3CamUsed(c)) {
                continue;
            }
            Mp3GfxPos = cb->list[c];
            cb->func(&Mp3GfxPos, c, 0);
            if (Mp3GfxPos >= cb->list[c] && Mp3GfxPos <= cb->list[c] + GFX_CB_LIST) {
                cb->end[c] = Mp3GfxPos;
            }
        }
    }
    Mp3GfxPos = gfxDummy;
}

static void GfxModelHook(HU3DMODEL *model, Mtx mtx)
{
    GfxCallback *cb = model->hookData;

    if (cb == NULL || Hu3DCameraNo < 0 || Hu3DCameraNo >= GFX_CAMS) {
        return;
    }
    GfxDrawList(cb->list[Hu3DCameraNo], cb->end[Hu3DCameraNo]);
}

static void GfxLayerHook(s16 layer)
{
    s32 c;

    /* the frame's own commands come before every camera's models: draw them in the first camera pass */
    for (c = 0; c < GFX_CAMS; c++) {
        if (Mp3CamUsed(c)) {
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

/* MP3 func_8001AC8C_main(0, func, flags): a model that draws with func. flags & 6 = 6: drawn over every
 * camera once (the MP3 sprite layer), else in each camera (MP3 camera mask 0xFF until the game sets one). */
s16 Mp3GfxHookCreate(void *func, s32 flags)
{
    s32 i, c;
    GfxCallback *cb;
    s16 mdl;

    GfxStart();
    for (i = 0, cb = gfxCb; i < GFX_CB_MAX; i++, cb++) {
        if (cb->model < 0) {
            break;
        }
    }
    if (i == GFX_CB_MAX) {
        OSReport("mp3gfx: too many draw callbacks\n");
        return -1;
    }
    mdl = Hu3DHookFuncCreate(GfxModelHook);
    if (mdl < 0) {
        return -1;
    }
    cb->model = mdl;
    cb->func = (Mp3GfxFunc)func;
    for (c = 0; c < GFX_CAMS; c++) {
        if (cb->list[c] == NULL) {
            cb->list[c] = HuMemDirectMallocNum(HEAP_HEAP, GFX_CB_LIST * sizeof(Gfx), HU_MEMNUM_OVL);
        }
        cb->end[c] = cb->list[c];
    }
    Hu3DData[mdl].hookData = cb;
    if ((flags & 6) == 6) {
        Hu3DModelLayerSet(mdl, 7);
    }
    return mdl;
}

/* the objects of this game write commands: make the background list */
void Mp3GfxUse(void)
{
    GfxStart();
}

/* overlay end: everything was allocated with the overlay's memory number */
void Mp3GfxClose(void)
{
    s32 i;

    if (gfxOn) {
        Hu3DLayerHookSet(0, NULL);
    }
    for (i = 0; i < GFX_TEX_MAX; i++) {
        if (gfxTex[i].data != NULL) {
            HuMemDirectFree(gfxTex[i].data);
            gfxTex[i].data = NULL;
            gfxTex[i].size = 0;
        }
    }
    for (i = 0; i < GFX_CB_MAX; i++) {
        gfxCb[i].model = -1;
        memset(gfxCb[i].list, 0, sizeof(gfxCb[i].list));
    }
    GXInvalidateTexAll();
    gfxOn = 0;
    gfxTexNew = 0;
    gfxBg = gfxBgEnd = NULL;
    Mp3GfxPos = gfxDummy;
}

/* ======================================================================== textures */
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
    return 4 << siz;
}

/* source byte of TMEM byte offset tb (as the loads left it) */
static u8 *GfxTmemSrc(u32 tb, s32 *ok)
{
    s32 i;
    GfxLoad *l;
    u32 rel, row, col, stride;

    for (i = 0; i < 8; i++) {
        l = &rdp.load[i];
        if (!l->used || tb < l->tmem * 8u || tb >= l->tmem * 8u + l->bytes) {
            continue;
        }
        rel = tb - l->tmem * 8u;
        if (l->block) {
            *ok = 1;
            return l->addr + (l->ult * l->width + l->uls) * GfxSizBits(l->siz) / 8 + rel;
        }
        stride = l->line * 8;
        if (stride == 0) {
            break;
        }
        row = rel / stride;
        col = rel % stride;
        *ok = 1;
        return l->addr + ((l->ult + row) * l->width + l->uls) * GfxSizBits(l->siz) / 8 + col;
    }
    *ok = 0;
    return NULL;
}

static u16 GfxTlutGet(u32 idx)
{
    s32 i;
    GfxTlut *t;

    for (i = 0; i < 8; i++) {
        t = &rdp.tlut[i];
        if (t->addr != NULL && idx >= t->tmem && idx < (u32)t->tmem + t->count) {
            return t->addr[idx - t->tmem];
        }
    }
    return 0;
}

/* N64 texel -> RGBA8 */
static void GfxTexel(GfxTile *tile, u32 tlutType, s32 x, s32 y, u8 *out)
{
    u32 bits = GfxSizBits(tile->siz);
    u32 tb = tile->tmem * 8 + y * tile->line * 8 + (x * bits) / 8;
    s32 ok;
    u8 *p = GfxTmemSrc(tb, &ok);
    u32 v, idx;

    out[0] = out[1] = out[2] = out[3] = 0;
    if (!ok) {
        return;
    }
    switch (tile->fmt) {
    case G_IM_FMT_RGBA:
        if (tile->siz == G_IM_SIZ_32b) {
            out[0] = p[0]; out[1] = p[1]; out[2] = p[2]; out[3] = p[3];
            return;
        }
        v = (p[0] << 8) | p[1];
        goto rgba16;
    case G_IM_FMT_CI:
        if (tile->siz == G_IM_SIZ_4b) {
            idx = (x & 1) ? (p[0] & 15) : (p[0] >> 4);
            idx = 256 + tile->pal * 16 + idx;
        } else {
            idx = 256 + p[0];
        }
        v = GfxTlutGet(idx);
        if (tlutType == G_TT_IA16) {
            out[0] = out[1] = out[2] = v >> 8;
            out[3] = v & 0xFF;
            return;
        }
        goto rgba16;
    case G_IM_FMT_IA:
        if (tile->siz == G_IM_SIZ_4b) {
            v = (x & 1) ? (p[0] & 15) : (p[0] >> 4);
            out[0] = out[1] = out[2] = ((v >> 1) * 255) / 7;
            out[3] = (v & 1) ? 255 : 0;
        } else if (tile->siz == G_IM_SIZ_8b) {
            out[0] = out[1] = out[2] = (p[0] >> 4) * 17;
            out[3] = (p[0] & 15) * 17;
        } else {
            out[0] = out[1] = out[2] = p[0];
            out[3] = p[1];
        }
        return;
    case G_IM_FMT_I:
        if (tile->siz == G_IM_SIZ_4b) {
            v = (x & 1) ? (p[0] & 15) : (p[0] >> 4);
            v *= 17;
        } else {
            v = p[0];
        }
        out[0] = out[1] = out[2] = out[3] = v;
        return;
    default:
        return;
    }
rgba16:
    out[0] = ((v >> 11) & 31) * 255 / 31;
    out[1] = ((v >> 6) & 31) * 255 / 31;
    out[2] = ((v >> 1) & 31) * 255 / 31;
    out[3] = (v & 1) ? 255 : 0;
}

static GXTexWrapMode GfxWrap(u32 cm, u32 mask)
{
    if ((cm & G_TX_CLAMP) || mask == 0) {
        return GX_CLAMP;
    }
    return (cm & G_TX_MIRROR) ? GX_MIRROR : GX_REPEAT;
}

/* the texture tile t, decoded and loaded into GX_TEXMAP0; returns 0 when nothing was loaded there */
static s32 GfxTexLoad(s32 t, f32 *texW, f32 *texH, f32 *orgS, f32 *orgT)
{
    GfxTile *tile = &rdp.tile[t];
    u32 tlutType = (rdp.othH >> G_MDSFT_TEXTLUT) & 3;
    u32 filter = (rdp.othH >> G_MDSFT_TEXTFILT) & 3;
    GXTexWrapMode ws, wt;
    s32 w, h, x, y, ok, i, best, bw, bh;
    u8 *src;
    u16 *pal;
    u32 key[6];
    GfxTex *tex;
    u8 px[4];
    u8 *d;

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
    src = GfxTmemSrc(tile->tmem * 8, &ok);
    if (!ok) {
        return 0;
    }
    pal = NULL;
    if (tile->fmt == G_IM_FMT_CI) {
        u32 palBase = (tile->siz == G_IM_SIZ_4b) ? (256u + (u32)tile->pal * 16u) : 256u;
        for (i = 0; i < 8; i++) {
            if (rdp.tlut[i].addr != NULL && rdp.tlut[i].tmem <= palBase
                && (u32)rdp.tlut[i].tmem + rdp.tlut[i].count > palBase) {
                pal = rdp.tlut[i].addr + (palBase - rdp.tlut[i].tmem);
            }
        }
    }
    key[0] = (tile->fmt << 24) | (tile->siz << 16) | (tile->pal << 8) | tlutType;
    key[1] = (w << 16) | h;
    key[2] = (tile->line << 16) | (ws << 8) | wt;
    key[3] = (filter << 16) | tile->tmem;
    key[4] = (u32)(uintptr_t)GfxTmemSrc(tile->tmem * 8 + tile->line * 8, &ok); /* second row: image width */
    key[5] = 0;
    best = -1;
    for (i = 0; i < GFX_TEX_MAX; i++) {
        tex = &gfxTex[i];
        if (tex->data != NULL && tex->src == src && tex->pal == pal && GfxKeySame(tex->key, key)) {
            tex->frame = gfxDrawFrame;
            goto load;
        }
    }
    /* new: the least recently drawn slot (never one drawn this or the last frame: GX may still read it) */
    for (i = 0; i < GFX_TEX_MAX; i++) {
        if (gfxTex[i].data == NULL) {
            best = i;
            break;
        }
        if (gfxTex[i].frame < gfxDrawFrame - 1 && (best < 0 || gfxTex[i].frame < gfxTex[best].frame)) {
            best = i;
        }
    }
    if (best < 0) {
        return 0;
    }
    tex = &gfxTex[best];
    bw = (w + 3) & ~3;
    bh = (h + 3) & ~3;
    if (tex->size < (u32)(bw * bh * 4)) {
        if (tex->data != NULL) {
            HuMemDirectFree(tex->data);
        }
        tex->size = bw * bh * 4;
        tex->data = HuMemDirectMallocNum(HEAP_HEAP, tex->size, HU_MEMNUM_OVL);
        if (tex->data == NULL) {
            tex->size = 0;
            return 0;
        }
    }
    tex->src = src;
    tex->pal = pal;
    memcpy(tex->key, key, sizeof(key));
    tex->w = w;
    tex->h = h;
    tex->frame = gfxDrawFrame;
    /* GX RGBA8: 4x4 blocks of 64 bytes, AR pairs then GB pairs */
    d = tex->data;
    for (y = 0; y < bh; y += 4) {
        for (x = 0; x < bw; x += 4) {
            s32 k;
            for (k = 0; k < 16; k++) {
                s32 tx = x + (k & 3), ty = y + (k >> 2);
                if (tx < w && ty < h) {
                    GfxTexel(tile, tlutType, tx, ty, px);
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
    DCFlushRange(tex->data, bw * bh * 4);
    GXInitTexObj(&tex->obj, tex->data, w, h, GX_TF_RGBA8, ws, wt, GX_FALSE);
    if (filter == G_TF_POINT >> G_MDSFT_TEXTFILT) {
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
    *texW = tex->w;
    *texH = tex->h;
    *orgS = tile->uls / 4.0f;
    *orgT = tile->ult / 4.0f;
    return 1;
}

/* ======================================================================== combiner -> TEV */
static GXTevColorArg GfxCcArg(u32 v, s32 slot, s32 *usesTex)
{
    /* slot 0 = a, 1 = b, 2 = c, 3 = d (N64 numbering differs per slot) */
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
    case 6: return (slot == 1) ? GX_CC_HALF : GX_CC_ONE; /* a/d: 1, b: CENTER (chroma key, ~half) */
    case 7: return (slot == 0) ? GX_CC_HALF : GX_CC_ZERO; /* a: NOISE, b: K4, d: 0 */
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
        default: return GX_CA_ZERO; /* LOD_FRACTION, 0 */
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

/* one N64 cycle (a - b) * c + d as up to three TEV stages; returns the next stage */
static s32 GfxCycle(s32 st, u32 a, u32 b, u32 c, u32 d, u32 aa, u32 ab, u32 ac, u32 ad, s32 last, s32 *usesTex)
{
    GXTevColorArg ca = GfxCcArg(a, 0, usesTex), cb = GfxCcArg(b, 1, usesTex);
    GXTevColorArg cc = GfxCcArg(c, 2, usesTex), cd = GfxCcArg(d, 3, usesTex);
    GXTevAlphaArg xa = GfxAcArg(aa, 0, usesTex), xb = GfxAcArg(ab, 1, usesTex);
    GXTevAlphaArg xc = GfxAcArg(ac, 2, usesTex), xd = GfxAcArg(ad, 3, usesTex);
    GXTevRegID out = last ? GX_TEVPREV : GX_TEVREG2;
    s32 needB = (cb != GX_CC_ZERO) || (xb != GX_CA_ZERO);
    s32 needD = (cd != GX_CC_ZERO) || (xd != GX_CA_ZERO);
    s32 s;

    /* stage 1: b * (1 - c) + a * c = b + (a - b) * c */
    s = st;
    GXSetTevOrder(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevKColorSel(s, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(s, GX_TEV_KASEL_1);
    GXSetTevColorIn(s, cb, ca, cc, GX_CC_ZERO);
    GXSetTevAlphaIn(s, xb, xa, xc, GX_CA_ZERO);
    GXSetTevColorOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, (!needB && !needD) ? GX_TRUE : GX_FALSE,
                    (!needB && !needD) ? out : GX_TEVPREV);
    GXSetTevAlphaOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, (!needB && !needD) ? GX_TRUE : GX_FALSE,
                    (!needB && !needD) ? out : GX_TEVPREV);
    s++;
    if (needB) {
        /* stage 2: prev - b */
        GXSetTevOrder(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevKColorSel(s, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel(s, GX_TEV_KASEL_1);
        GXSetTevColorIn(s, cb, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GXSetTevAlphaIn(s, xb, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(s, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, needD ? GX_FALSE : GX_TRUE, needD ? GX_TEVPREV : out);
        GXSetTevAlphaOp(s, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, needD ? GX_FALSE : GX_TRUE, needD ? GX_TEVPREV : out);
        s++;
    }
    if (needD) {
        /* stage 3: prev + d */
        GXSetTevOrder(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevKColorSel(s, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel(s, GX_TEV_KASEL_1);
        GXSetTevColorIn(s, cd, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GXSetTevAlphaIn(s, xd, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GXSetTevColorOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
        GXSetTevAlphaOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, out);
        s++;
    }
    return s;
}

/* combiner, colours, blender and alpha compare for the next draw; shade = vertex colour (tris) or none */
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
    if (cyc == G_CYC_COPY >> G_MDSFT_CYCLETYPE) {
        /* copy mode: the texel as it is */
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
        GXSetNumTevStages(st);
    }
    GXSetNumChans(1);
    if (shade) {
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    } else {
        GXColor z = { 0, 0, 0, 0 };
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR0A0, z);
    }
    /* blender: CLR_IN * A_IN + CLR_MEM * (1 - A) = alpha blend, anything else = opaque */
    if (cyc == (G_CYC_2CYCLE >> G_MDSFT_CYCLETYPE)) {
        bp = (L >> 28) & 3; ba = (L >> 24) & 3; bm = (L >> 20) & 3; bb = (L >> 16) & 3;
    } else {
        bp = (L >> 30) & 3; ba = (L >> 26) & 3; bm = (L >> 22) & 3; bb = (L >> 18) & 3;
    }
    if (cyc < 2 && bm == G_BL_CLR_MEM && ba == G_BL_A_IN && bb == G_BL_1MA && (L & FORCE_BL)) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    } else {
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    }
    (void)bp;
    /* alpha compare (threshold = blend colour alpha) and coverage from alpha (TEX_EDGE) */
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
        ref = 1; /* copy mode: alpha compare drops alpha 0 */
    }
    if (ref > 0) {
        GXSetAlphaCompare(GX_GEQUAL, ref, GX_AOP_AND, GX_ALWAYS, 0);
    } else {
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    }
    return usesTex;
}

/* ======================================================================== rectangles */
static void GfxScreenBegin(void)
{
    Mtx44 proj;
    Mtx mv;
    s32 x0, y0, x1, y1;

    MTXOrtho(proj, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    MTXIdentity(mv);
    GXLoadPosMtxImm(mv, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    x0 = rdp.scX0 >> 1; y0 = rdp.scY0 >> 1; x1 = rdp.scX1 >> 1; y1 = rdp.scY1 >> 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 640) x1 = 640;
    if (y1 > 480) y1 = 480;
    if (x1 <= x0 || y1 <= y0) {
        x0 = y0 = 0; x1 = 1; y1 = 1;
    }
    GXSetScissor(x0, y0, x1 - x0, y1 - y0);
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

/* N64 rectangle (10.2 screen coordinates, x1/y1 exclusive) with texture coordinates (texels) */
static void GfxQuad(f32 x0, f32 y0, f32 x1, f32 y1, f32 s0, f32 t0, f32 s1, f32 t1)
{
    x0 *= 0.5f; y0 *= 0.5f; x1 *= 0.5f; y1 *= 0.5f; /* (10.2 / 4) * 2 */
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
    s32 lrx = (w0 >> 12) & 0xFFF, lry = w0 & 0xFFF;
    s32 t = (w1 >> 24) & 7, ulx = (w1 >> 12) & 0xFFF, uly = w1 & 0xFFF;
    f32 s0 = (s16)(rdp.half1 >> 16) / 32.0f, t0 = (s16)(rdp.half1 & 0xFFFF) / 32.0f;
    f32 dsdx = (s16)(rdp.half2 >> 16) / 1024.0f, dtdy = (s16)(rdp.half2 & 0xFFFF) / 1024.0f;
    u32 cyc = (rdp.othH >> G_MDSFT_CYCLETYPE) & 3;
    f32 tw, th, os, ot, s1, t1, w, h;

    if (cyc == (G_CYC_COPY >> G_MDSFT_CYCLETYPE)) {
        dsdx *= 0.25f;
        lrx += 4;
        lry += 4;
    }
    if (lrx <= ulx || lry <= uly) {
        return;
    }
    if (!GfxTexLoad(t, &tw, &th, &os, &ot)) {
        return;
    }
    GfxSetupPixel(0);
    w = (lrx - ulx) / 4.0f;
    h = (lry - uly) / 4.0f;
    s0 -= os;
    t0 -= ot;
    if (!flip) {
        s1 = s0 + dsdx * w;
        t1 = t0 + dtdy * h;
        GfxQuad(ulx, uly, lrx, lry, s0 / tw, t0 / th, s1 / tw, t1 / th);
    } else {
        /* flipped: s runs down, t runs across */
        f32 x0 = ulx * 0.5f, y0 = uly * 0.5f, x1 = lrx * 0.5f, y1 = lry * 0.5f;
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
    s32 lrx = (w0 >> 12) & 0xFFF, lry = w0 & 0xFFF;
    s32 ulx = (w1 >> 12) & 0xFFF, uly = w1 & 0xFFF;
    u32 cyc = (rdp.othH >> G_MDSFT_CYCLETYPE) & 3;
    GXColor c;
    u32 v;

    if (cyc >= 2) {
        lrx += 4;
        lry += 4;
    }
    if (lrx <= ulx || lry <= uly) {
        return;
    }
    if (cyc == (G_CYC_FILL >> G_MDSFT_CYCLETYPE)) {
        /* fill colour = two RGBA5551 pixels */
        v = rdp.fill >> 16;
        c.r = ((v >> 11) & 31) * 255 / 31;
        c.g = ((v >> 6) & 31) * 255 / 31;
        c.b = ((v >> 1) & 31) * 255 / 31;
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
    } else {
        GfxSetupPixel(0);
    }
    GfxQuad(ulx, uly, lrx, lry, 0.0f, 0.0f, 0.0f, 0.0f);
}

/* ======================================================================== interpreter */
static void *GfxAddr(uintptr_t a)
{
    if (a == 0) {
        return NULL;
    }
    if (a < 0x10000000ULL) {
        /* segmented address */
        return (void *)(rdp.seg[(a >> 24) & 15] + (a & 0xFFFFFFULL));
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
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_BACK);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_1);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
}

static s32 gfxWarned;

static void GfxDrawList(Gfx *dl, Gfx *end)
{
    Gfx *stack[10];
    s32 sp = 0, n = 0;
    u32 w0, op;
    uintptr_t w1;
    s32 began = 0;

    if (dl == NULL || end == NULL || end <= dl) {
        return;
    }
    while (n++ < 20000) {
        if (sp == 0 && dl >= end) {
            break;
        }
        w0 = dl->words.w0;
        w1 = dl->words.w1;
        dl++;
        op = w0 >> 24;
        switch (op) {
        case G_DL:
            if (!((w0 >> 16) & 1) && sp < 10) {
                stack[sp++] = dl;
            }
            dl = GfxAddr(w1);
            break;
        case G_ENDDL:
            if (sp == 0) {
                goto done;
            }
            dl = stack[--sp];
            break;
        case G_NOOP: case G_RDPLOADSYNC: case G_RDPPIPESYNC: case G_RDPTILESYNC: case G_RDPFULLSYNC:
        case G_SETZIMG: case G_SETCIMG: case G_SETPRIMDEPTH: case G_SPNOOP:
            break;
        case G_MOVEWORD:
            if (((w0 >> 16) & 0xFF) == G_MW_SEGMENT) {
                rdp.seg[((w0 & 0xFFFF) >> 2) & 15] = w1;
            }
            break;
        case G_SETOTHERMODE_H: {
            u32 len = (w0 & 0xFF) + 1, sft = 32 - ((w0 >> 8) & 0xFF) - len;
            u32 mask = ((1u << len) - 1) << sft;
            rdp.othH = (rdp.othH & ~mask) | (w1 & mask);
            break;
        }
        case G_SETOTHERMODE_L: {
            u32 len = (w0 & 0xFF) + 1, sft = 32 - ((w0 >> 8) & 0xFF) - len;
            u32 mask = ((1u << len) - 1) << sft;
            rdp.othL = (rdp.othL & ~mask) | (w1 & mask);
            break;
        }
        case G_RDPSETOTHERMODE:
            rdp.othH = w0 & 0xFFFFFF;
            rdp.othL = w1;
            break;
        case G_SETCOMBINE:
            rdp.cmb0 = w0 & 0xFFFFFF;
            rdp.cmb1 = w1;
            break;
        case G_SETPRIMCOLOR:
            rdp.primLod = w0 & 0xFF;
            rdp.prim.r = w1 >> 24; rdp.prim.g = w1 >> 16; rdp.prim.b = w1 >> 8; rdp.prim.a = w1;
            break;
        case G_SETENVCOLOR:
            rdp.env.r = w1 >> 24; rdp.env.g = w1 >> 16; rdp.env.b = w1 >> 8; rdp.env.a = w1;
            break;
        case G_SETBLENDCOLOR:
            rdp.blend.r = w1 >> 24; rdp.blend.g = w1 >> 16; rdp.blend.b = w1 >> 8; rdp.blend.a = w1;
            break;
        case G_SETFOGCOLOR:
            rdp.fog.r = w1 >> 24; rdp.fog.g = w1 >> 16; rdp.fog.b = w1 >> 8; rdp.fog.a = w1;
            break;
        case G_SETFILLCOLOR:
            rdp.fill = w1;
            break;
        case G_SETSCISSOR:
            rdp.scX0 = (w0 >> 12) & 0xFFF; rdp.scY0 = w0 & 0xFFF;
            rdp.scX1 = (w1 >> 12) & 0xFFF; rdp.scY1 = w1 & 0xFFF;
            if (began) {
                GfxScreenBegin();
            }
            break;
        case G_SETTIMG:
            rdp.timgFmt = (w0 >> 21) & 7;
            rdp.timgSiz = (w0 >> 19) & 3;
            rdp.timgWidth = (w0 & 0xFFF) + 1;
            rdp.timg = GfxAddr(w1);
            break;
        case G_SETTILE: {
            GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            tl->fmt = (w0 >> 21) & 7; tl->siz = (w0 >> 19) & 3;
            tl->line = (w0 >> 9) & 0x1FF; tl->tmem = w0 & 0x1FF;
            tl->pal = (w1 >> 20) & 15;
            tl->cmt = (w1 >> 18) & 3; tl->maskt = (w1 >> 14) & 15; tl->shiftt = (w1 >> 10) & 15;
            tl->cms = (w1 >> 8) & 3; tl->masks = (w1 >> 4) & 15; tl->shifts = w1 & 15;
            break;
        }
        case G_SETTILESIZE: {
            GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            tl->uls = (w0 >> 12) & 0xFFF; tl->ult = w0 & 0xFFF;
            tl->lrs = (w1 >> 12) & 0xFFF; tl->lrt = w1 & 0xFFF;
            break;
        }
        case G_LOADTILE: case G_LOADBLOCK: {
            GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            GfxLoad *l;
            u32 uls = ((w0 >> 12) & 0xFFF), ult = w0 & 0xFFF, lrs = (w1 >> 12) & 0xFFF, j;
            /* a load replaces whatever was at its TMEM address */
            for (j = 0; j < 8; j++) {
                if (rdp.load[j].used && rdp.load[j].tmem == tl->tmem) {
                    rdp.load[j].used = 0;
                }
            }
            l = &rdp.load[rdp.loadNext];
            rdp.loadNext = (rdp.loadNext + 1) & 7;
            l->used = 1;
            l->block = (op == G_LOADBLOCK);
            l->siz = rdp.timgSiz;
            l->tmem = tl->tmem;
            l->line = tl->line;
            l->addr = rdp.timg;
            l->width = rdp.timgWidth;
            if (op == G_LOADBLOCK) {
                l->uls = uls;
                l->ult = ult;
                l->bytes = ((lrs - uls) + 1) * GfxSizBits(rdp.timgSiz) / 8;
            } else {
                u32 lrt = w1 & 0xFFF;
                l->uls = uls >> 2;
                l->ult = ult >> 2;
                l->bytes = (((lrt >> 2) - (ult >> 2)) + 1) * tl->line * 8;
                if (l->line == 0) {
                    l->line = ((((lrs >> 2) - (uls >> 2)) + 1) * GfxSizBits(rdp.timgSiz) / 8 + 7) / 8;
                }
            }
            tl->uls = uls; tl->ult = ult; tl->lrs = lrs; tl->lrt = w1 & 0xFFF;
            break;
        }
        case G_LOADTLUT: {
            GfxTile *tl = &rdp.tile[(w1 >> 24) & 7];
            GfxTlut *t;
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
            break;
        }
        case G_RDPHALF_1:
            rdp.half1 = w1;
            break;
        case G_RDPHALF_2:
            rdp.half2 = w1;
            break;
        case G_TEXRECT: case G_TEXRECTFLIP:
            /* F3DEX2: the next two commands carry s,t and dsdx,dtdy */
            if (dl[0].words.w0 >> 24 == G_RDPHALF_1) {
                rdp.half1 = dl[0].words.w1;
                dl++;
            }
            if (dl[0].words.w0 >> 24 == G_RDPHALF_2) {
                rdp.half2 = dl[0].words.w1;
                dl++;
            }
            if (!began) {
                GfxScreenBegin();
                began = 1;
            }
            GfxTexRect(w0, w1, op == G_TEXRECTFLIP);
            break;
        case G_FILLRECT:
            if (!began) {
                GfxScreenBegin();
                began = 1;
            }
            GfxFillRect(w0, w1);
            break;
        case G_TEXTURE: case G_GEOMETRYMODE: case G_MTX: case G_POPMTX: case G_MOVEMEM:
        case G_VTX: case G_TRI1: case G_TRI2: case G_QUAD: case G_CULLDL:
            if (!(gfxWarned & 1)) {
                gfxWarned |= 1;
                OSReport("mp3gfx: 3D command %02X not drawn yet\n", op);
            }
            break;
        default:
            if (!(gfxWarned & 2)) {
                gfxWarned |= 2;
                OSReport("mp3gfx: unknown command %08X %08X\n", w0, w1);
            }
            break;
        }
    }
done:
    if (began) {
        GfxRestore();
    }
}
