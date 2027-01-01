/* MP7 games in Bowser Mode: flat shapes on the ground (shadows, puddles, targets), for the m7NN_bowser.c
 * files. bdBegin once in a Hu3DHookFuncCreate function, then any of the shapes. Colours have their own alpha. */
#ifndef BOWSER_DRAW_H
#define BOWSER_DRAW_H

#include "dolphin.h"
#include "ext_math.h"
#include "game/hu3d.h"

static void bdBegin(Mtx mtx, s32 add)
{
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, add ? GX_BL_ONE : GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
}

static void bdColor(s32 r, s32 g, s32 b, s32 a)
{
    GXColor col;

    col.r = (u8)r;
    col.g = (u8)g;
    col.b = (u8)b;
    col.a = (u8)a;
    GXSetChanMatColor(GX_COLOR0A0, col);
}

static f32 bdSin(s32 i, s32 n)
{
    return (f32)sin(i * 6.2831853 / n);
}

static f32 bdCos(s32 i, s32 n)
{
    return (f32)cos(i * 6.2831853 / n);
}

/* a filled circle; wave makes its edge uneven (a puddle), 0 = round */
static void bdDisc(f32 x, f32 y, f32 z, f32 r, f32 wave)
{
    s32 i;

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 26);
    GXPosition3f32(x, y, z);
    for (i = 0; i <= 24; i++) {
        f32 d = r * (1.0f + wave * bdSin(i * 5, 24) + wave * 0.6f * bdCos(i * 3, 24));
        GXPosition3f32(x + d * bdCos(i, 24), y, z + d * bdSin(i, 24));
    }
    GXEnd();
}

/* a flat ring from r0 to r1 */
static void bdRing(f32 x, f32 y, f32 z, f32 r0, f32 r1)
{
    s32 i;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 66);
    for (i = 0; i <= 32; i++) {
        GXPosition3f32(x + r0 * bdCos(i, 32), y, z + r0 * bdSin(i, 32));
        GXPosition3f32(x + r1 * bdCos(i, 32), y, z + r1 * bdSin(i, 32));
    }
    GXEnd();
}

/* a flat rectangle, turned by angle (degrees, 0 = its length runs along z) */
static void bdRect(f32 x, f32 y, f32 z, f32 halfW, f32 halfL, f32 angle)
{
    f32 s = (f32)sin(angle * 0.01745329), c = (f32)cos(angle * 0.01745329);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x - halfW * c - halfL * s, y, z + halfW * s - halfL * c);
    GXPosition3f32(x + halfW * c - halfL * s, y, z - halfW * s - halfL * c);
    GXPosition3f32(x + halfW * c + halfL * s, y, z - halfW * s + halfL * c);
    GXPosition3f32(x - halfW * c + halfL * s, y, z + halfW * s + halfL * c);
    GXEnd();
}

/* flames that stand on a disc of radius r, h high, t = a counter that runs (additive drawing looks best) */
static void bdFlames(f32 x, f32 y, f32 z, f32 r, f32 h, s32 t)
{
    s32 i, k, n = 34;
    f32 a, d, w, top;

    for (k = 0; k < 2; k++) {
        bdColor(255, k ? 190 : 80, k ? 60 : 10, k ? 130 : 150);
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, n * 3);
        for (i = 0; i < n; i++) {
            a = i * 2.39996f;
            d = r * sqrtf((i + 0.5f) / n);
            w = k ? 14.0f : 26.0f;
            top = h * (k ? 0.55f : 1.0f) * (0.55f + 0.45f * (f32)sin(t * 0.35 + i * 1.7));
            GXPosition3f32(x + d * (f32)cos(a) - w, y, z + d * (f32)sin(a));
            GXPosition3f32(x + d * (f32)cos(a) + w, y, z + d * (f32)sin(a));
            GXPosition3f32(x + d * (f32)cos(a) + 10.0f * (f32)sin(t * 0.21 + i), y + top, z + d * (f32)sin(a));
        }
        GXEnd();
    }
}

/* a ball that glows (a disc that faces the camera, mtx = the one the drawing function got) */
static void bdBall(Mtx mtx, f32 x, f32 y, f32 z, f32 r)
{
    s32 i;
    f32 c, s;

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 18);
    GXPosition3f32(x, y, z);
    for (i = 0; i <= 16; i++) {
        c = r * bdCos(i, 16);
        s = r * bdSin(i, 16);
        GXPosition3f32(x + mtx[0][0] * c + mtx[1][0] * s, y + mtx[0][1] * c + mtx[1][1] * s, z + mtx[0][2] * c + mtx[1][2] * s);
    }
    GXEnd();
}

/* a fireball: three of them; use additive drawing */
static void bdFireball(Mtx mtx, f32 x, f32 y, f32 z, f32 r, s32 t)
{
    f32 k = 1.0f + 0.12f * (f32)sin(t * 0.9);

    bdColor(255, 50, 0, 120);
    bdBall(mtx, x, y, z, r * 1.5f * k);
    bdColor(255, 130, 10, 200);
    bdBall(mtx, x, y, z, r * k);
    bdColor(255, 240, 150, 255);
    bdBall(mtx, x, y, z, r * 0.5f);
}

static void bdBarPart(Mtx mtx, f32 x, f32 y, f32 z, f32 x0, f32 x1, f32 h)
{
    s32 i;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    for (i = 0; i < 4; i++) {
        f32 a = (i == 0 || i == 3) ? x0 : x1;
        f32 b = i < 2 ? h : -h;

        GXPosition3f32(x + mtx[0][0] * a + mtx[1][0] * b, y + mtx[0][1] * a + mtx[1][1] * b, z + mtx[0][2] * a + mtx[1][2] * b);
    }
    GXEnd();
}

/* a bar that faces the camera, w wide and h high, full = 0..1; set the colour of the full part before */
static void bdBar(Mtx mtx, f32 x, f32 y, f32 z, f32 w, f32 h, f32 full, s32 r, s32 g, s32 b)
{
    full = full < 0.0f ? 0.0f : (full > 1.0f ? 1.0f : full);
    bdColor(0, 0, 0, 200);
    bdBarPart(mtx, x, y, z, -w * 0.5f - h * 0.25f, w * 0.5f + h * 0.25f, h * 0.75f);
    bdColor(r, g, b, 255);
    bdBarPart(mtx, x, y, z, -w * 0.5f, -w * 0.5f + w * full, h * 0.5f);
}

/* the model of a drawing function, over the 3D things and seen by camera cam */
static s16 bdCreate(void (*func)(HU3DMODEL *, Mtx), s32 layer, s32 cam)
{
    s16 mdl = Hu3DHookFuncCreate(func);

    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, layer);
        Hu3DModelCameraSet(mdl, cam);
    }
    return mdl;
}

#endif
