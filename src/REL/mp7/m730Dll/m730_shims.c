/* 2v2 thread: stand-ins for MP7 main.dol functions that MP4 lacks (game m730, copied from m739). */
#include "game/hu3d.h"
#include "game/disp.h"
#include "dolphin.h"
#include "math.h"

static void m730_DrawVtxSet(void)
{
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
}

/* MP7 0x800A7FB0 = PSQUATNormalize: 4 floats; below the epsilon the result is all zero. */
void m730_QuatNormalize(f32 *src, f32 *dst)
{
    f32 mag;

    if (src == NULL || dst == NULL) {
        return;
    }
    mag = src[0] * src[0] + src[1] * src[1] + src[2] * src[2] + src[3] * src[3];
    if (mag < 0.00001f) {
        dst[0] = dst[1] = dst[2] = dst[3] = 0.0f;
    }
    else {
        mag = 1.0f / sqrtf(mag);
        dst[0] = src[0] * mag;
        dst[1] = src[1] * mag;
        dst[2] = src[2] * mag;
        dst[3] = src[3] * mag;
    }
}

/* Dolphin SDK GXDrawCylinder (MP4's SDK has no GXDraw.c): unit cylinder along z, radius 1. */
void m730_GXDrawCylinder(u8 numEdges)
{
    s32 i;
    f32 x[100], y[100];
    f32 angle;

    if (numEdges == 0) {
        return;
    }
    if (numEdges > 98) {
        numEdges = 98;
    }
    for (i = 0; i <= numEdges; i++) {
        angle = i * 2.0f * 3.1415927f / numEdges;
        x[i] = cosf(angle);
        y[i] = sinf(angle);
    }
    m730_DrawVtxSet();
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT3, (numEdges + 1) * 2);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], y[i], -1.0f);
        GXNormal3f32(x[i], y[i], 0.0f);
        GXPosition3f32(x[i], y[i], 1.0f);
        GXNormal3f32(x[i], y[i], 0.0f);
    }
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT3, numEdges + 2);
    GXPosition3f32(0.0f, 0.0f, 1.0f);
    GXNormal3f32(0.0f, 0.0f, 1.0f);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], -y[i], 1.0f);
        GXNormal3f32(0.0f, 0.0f, 1.0f);
    }
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT3, numEdges + 2);
    GXPosition3f32(0.0f, 0.0f, -1.0f);
    GXNormal3f32(0.0f, 0.0f, -1.0f);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], y[i], -1.0f);
        GXNormal3f32(0.0f, 0.0f, -1.0f);
    }
}

/* Dolphin SDK GXDrawSphere: unit sphere, numMajor rings of numMinor steps. */
void m730_GXDrawSphere(u8 numMajor, u8 numMinor)
{
    s32 i, j;
    f32 majorStep;
    f32 minorStep;
    f32 a, b, r0, r1, z0, z1, c, x, y;

    if (numMajor == 0 || numMinor == 0) {
        return;
    }
    majorStep = 3.1415927f / numMajor;
    minorStep = 2.0f * 3.1415927f / numMinor;

    m730_DrawVtxSet();
    for (i = 0; i < numMajor; i++) {
        a = i * majorStep;
        b = a + majorStep;
        r0 = sinf(a);
        r1 = sinf(b);
        z0 = cosf(a);
        z1 = cosf(b);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT3, (numMinor + 1) * 2);
        for (j = 0; j <= numMinor; j++) {
            c = j * minorStep;
            x = cosf(c);
            y = sinf(c);
            GXPosition3f32(x * r1, y * r1, z1);
            GXNormal3f32(x * r1, y * r1, z1);
            GXPosition3f32(x * r0, y * r0, z0);
            GXNormal3f32(x * r0, y * r0, z0);
        }
    }
}
