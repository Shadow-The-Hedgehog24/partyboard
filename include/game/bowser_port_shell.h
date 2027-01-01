/* MP1 to MP6 games in Bowser Mode: Bowser rolled up in his shell, as a big ball. Include it after bowser_port.h.
 *
 * The shell is the mesh "koura" of MP4's own Bowser (bkoopa 7), so no new art is needed. It is only his back, open in
 * front, so the ball is two of them, rim to rim: the second one is the first turned round by half a turn. Together they
 * are 172 wide, 207 high and 230 long at scale 1; PS_WIDE and PS_LONG make that a ball with a radius of PS_RADIUS.
 *
 *   psCreate(radius, layer, cam)  0 = no memory, the game goes on without the picture
 *   psMtxPut(mtx)                 where it is and how it is turned (a game that rolls its own ball: hand over that matrix)
 *   psRollPut(pos, radius)        rolls it to pos without a slip, for a game that has no ball of its own
 *   psShow(on)
 * For Granite Getaway, Ice-Rink Risk, Bowl Over, Bumper Balls and Bumper Ball Maze. */
#ifndef BOWSER_PORT_SHELL_H
#define BOWSER_PORT_SHELL_H

#include "game/data.h"

#define PS_RADIUS 103.0f
#define PS_LEAN -0.558505f /* the rim leans by 32 degrees on his back */
#define PS_MIDDLE 150.0f   /* the middle of the rim over his feet */
#define PS_WIDE 1.17f      /* so much wider and shorter: a real ball, which does not sink into the floor when it rolls */
#define PS_LONG 0.9f

typedef struct {
    s16 mdl[2];
    f32 scale;
    Mtx turn; /* psRollPut */
    HuVecF last;
    s32 used;
} BOWSERPORTSHELL;

static BOWSERPORTSHELL ps = { { -1, -1 } };

static void psShow(s32 on)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (ps.mdl[i] < 0) {
            continue;
        }
        if (on) {
            Hu3DModelAttrReset(ps.mdl[i], HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(ps.mdl[i], HU3D_ATTR_DISPOFF);
        }
    }
}

static s32 psCreate(f32 radius, s32 layer, s32 cam)
{
    s32 i, found = 0;
    void *data;
    HSFDATA *hsf;

    memset(&ps, 0, sizeof(ps));
    ps.mdl[0] = ps.mdl[1] = -1;
    ps.scale = radius / PS_RADIUS;
    PSMTXIdentity(ps.turn);
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data != NULL) {
        ps.mdl[0] = Hu3DModelCreate(data);
    }
    HuDataDirClose(DATADIR_BKOOPA);
    if (ps.mdl[0] < 0) {
        OSReport("bowser shell: no model\n");
        return 0;
    }
    /* everything but the shell becomes an empty node: it is this model's own copy */
    hsf = Hu3DData[ps.mdl[0]].hsf;
    for (i = 0; i < hsf->objectNum; i++) {
        if (hsf->object[i].type != HSF_OBJ_MESH) {
            continue;
        }
        if (strcmp(hsf->object[i].name, "koura") == 0) {
            found = 1;
        }
        else {
            hsf->object[i].type = HSF_OBJ_NULL1;
        }
    }
    if (!found) {
        OSReport("bowser shell: no koura in the model\n");
    }
    ps.mdl[1] = Hu3DModelLink(ps.mdl[0]);
    for (i = 0; i < 2; i++) {
        if (ps.mdl[i] >= 0) {
            Hu3DModelCameraSet(ps.mdl[i], cam);
            Hu3DModelLayerSet(ps.mdl[i], layer);
        }
    }
    return 1;
}

static void psMtxPut(Mtx mtx)
{
    s32 i;
    Mtx a, b;

    for (i = 0; i < 2; i++) {
        if (ps.mdl[i] < 0) {
            continue;
        }
        PSMTXTrans(a, 0.0f, -PS_MIDDLE, 0.0f);
        PSMTXRotRad(b, 'x', PS_LEAN + i * 3.1415927f);
        PSMTXConcat(b, a, a);
        PSMTXScale(b, ps.scale * PS_WIDE, ps.scale, ps.scale * PS_LONG);
        PSMTXConcat(b, a, a);
        PSMTXConcat(mtx, a, Hu3DData[ps.mdl[i]].mtx);
    }
}

static void psRollPut(HuVecF *pos, f32 radius)
{
    f32 x = pos->x - ps.last.x, z = pos->z - ps.last.z, d = sqrtf(x * x + z * z);
    HuVecF axis;
    Mtx m;

    if (ps.used && d > 0.01f) {
        axis.x = z / d;
        axis.y = 0.0f;
        axis.z = -x / d;
        PSMTXRotAxisRad(m, &axis, d / radius);
        PSMTXConcat(m, ps.turn, ps.turn);
    }
    ps.used = 1;
    ps.last = *pos;
    PSMTXCopy(ps.turn, m);
    m[0][3] = pos->x;
    m[1][3] = pos->y;
    m[2][3] = pos->z;
    psMtxPut(m);
}

#endif
