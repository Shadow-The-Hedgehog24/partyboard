/* MP7 games in Bowser Mode: a Bowser who walks about in the game himself, for the m7NN_bowser.c files.
 * One Bowser per game, so everything here is static. Include it once in a game's glue file.
 *
 * Model: the board's Bowser (bkoopa 7, 245 high, a hero is 150). Moves, measured on the model:
 *  bkoopa 8 stands, 0xB laughs; bkoopasuit 0x1A walks (45 frames), 0x1E rears up (60-72, arms high, feet on the
 *  ground: also his pose in the air), tips over (85-105), flat (117), up again (214); 0x1F is hit; m458 42 =
 *  uppercut, fist highest at 24-36 of 64 (the board's dice hit). bkoopasuit 0x1B and bkoopa 0xA jump by
 *  themselves (290 / 700 high), so they are no use with a height of our own. */
#ifndef BOWSER_BODY_H
#define BOWSER_BODY_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "dolphin.h"
#include "ext_math.h"
#include "game/audio.h"
#include "game/bowser_mode.h"
#include "game/data.h"
#include "game/hu3d.h"
#include "mp7/mp7compat.h"
#include "mp7/actman.h"
#include "../m757Dll/bowser_out.h"
#ifdef __cplusplus
}
#endif

#include "port/ppc_thunks.h"

#ifdef __cplusplus
extern "C" {
#endif
extern int Mp7HuAudFXPlay(int seId);
extern MGPLAYER *PpcEraPlayerToNative(uint32_t addr);
extern uint32_t  PpcEraPlayerFromNative(MGPLAYER *p);
extern MGACTOR  *PpcEraActorToNative(uint32_t addr);
extern uint32_t  PpcEraActorFromNative(MGACTOR *a);
extern MGSCORE  *PpcEraScoreToNative(uint32_t addr);
extern uint32_t  PpcEraScoreFromNative(MGSCORE *s);
#ifdef __cplusplus
}
#define S32AT(p, o) (PpcBeS32{ PpcChkAddr((p), (int32_t)(o)) })
#define U32AT(p, o) (PpcBeU32{ PpcChkAddr((p), (int32_t)(o)) })
#define S16AT(p, o) (PpcBeS16{ PpcChkAddr((p), (int32_t)(o)) })
#define U16AT(p, o) (PpcBeU16{ PpcChkAddr((p), (int32_t)(o)) })
#define U8AT(p, o)  (PpcBeU8{  PpcChkAddr((p), (int32_t)(o)) })
#define S8AT(p, o)  (PpcBeS8{  PpcChkAddr((p), (int32_t)(o)) })
#define F32AT(p, o) (PpcBeF32{ PpcChkAddr((p), (int32_t)(o)) })
#define VECAT(p, o) (PpcBeVec{ PpcChkAddr((p), (int32_t)(o)) })
#else
#define S32AT(p, o) ((s32)PpcLwz((uint32_t)(p) + (uint32_t)(o)))
#define U32AT(p, o) (PpcLwz((uint32_t)(p) + (uint32_t)(o)))
#define S16AT(p, o) ((s16)PpcLha((uint32_t)(p) + (uint32_t)(o)))
#define U16AT(p, o) ((u16)PpcLhz((uint32_t)(p) + (uint32_t)(o)))
#define U8AT(p, o)  ((u8)PpcLbz((uint32_t)(p) + (uint32_t)(o)))
#define S8AT(p, o)  ((s8)PpcLbz((uint32_t)(p) + (uint32_t)(o)))
#define F32AT(p, o) ((f32)PpcLfs((uint32_t)(p) + (uint32_t)(o)))
#endif

#define BBS_WALK 0
#define BBS_JUMP 1
#define BBS_FLOPWAIT 2
#define BBS_FLOP 3
#define BBS_DOWN 4
#define BBS_PUNCH 5
#define BBS_STUN 6
#define BBS_OFF 7 /* the game moves him */

#define BBM_IDLE 0
#define BBM_WALK 1
#define BBM_LAUGH 2
#define BBM_FLOP 3
#define BBM_HIT 4
#define BBM_PUNCH 5
#define BBM_NUM 6

#define BBE_LAND 1  /* came down from a jump */
#define BBE_FLOP 2  /* came down on his belly */
#define BBE_PUNCH 4 /* his fist is out this frame */
#define BBE_SWING 8 /* a punch starts */

#define BB_CAN_JUMP 1
#define BB_CAN_PUNCH 2

typedef struct {
    s16 mdl;
    s16 mot[BBM_NUM];
    s16 motNow;
    s16 boltMdl;
    s32 com;    /* the computer plays Bowser */
    s32 can;    /* BB_CAN_* */
    f32 scale;
    f32 speed;  /* a hero runs 12.9 */
    f32 jump;
    HuVecF pos;
    f32 rot;
    f32 velY;
    f32 shoveX;
    f32 shoveZ;
    s32 step;
    s32 time;
    s32 stun;      /* frames of STUN left */
    s32 punchCool;
    s32 punchHit;  /* heroes this punch already hit */
    s32 shoveCool;
    f32 sx;        /* the stick, -1..1, z = down the screen */
    f32 sz;
    u16 btn;       /* pressed this frame */
    s32 bolts;     /* lightning around him */
    f32 ring;      /* an electric ring this far out, 0 = none */
    HuVecF ringPos;
} BOWSERBODY;

/* -1 until bbCreate: a game that has not made him yet must not touch model 0 */
static BOWSERBODY bb = { -1 };

static const s32 bbMotFile[BBM_NUM] = {
    DATA_MAKE_NUM(DATADIR_BKOOPA, 8),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1A),
    DATA_MAKE_NUM(DATADIR_BKOOPA, 0xB),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1E),
    DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1F),
    DATA_MAKE_NUM(DATADIR_M458, 42),
};

static f32 bbAngle(f32 x, f32 z)
{
    return (f32)(atan2(x, z) * 180.0 / 3.14159265);
}

static f32 bbDist(f32 x, f32 z)
{
    return sqrtf(x * x + z * z);
}

static f32 bbDiff(f32 a, f32 b)
{
    f32 d = a - b;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

static void bbMotSet(s32 mot, s32 attr, f32 time, f32 speed)
{
    if (bb.mdl < 0) {
        return;
    }
    if (bb.mot[mot] < 0) {
        mot = BBM_IDLE;
        attr = HU3D_MOTATTR_LOOP;
        time = 0.0f;
        speed = 1.0f;
    }
    if (bb.mot[mot] < 0 || (bb.motNow == mot && (attr & HU3D_MOTATTR_LOOP))) {
        return;
    }
    bb.motNow = (s16)mot;
    Hu3DModelAttrReset(bb.mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionShiftSet(bb.mdl, bb.mot[mot], time, 6.0f, attr);
    Hu3DMotionSpeedSet(bb.mdl, speed);
}

static void bbStepSet(s32 step)
{
    bb.step = step;
    bb.time = 0;
}

/* put the model where he is */
static void bbPut(void)
{
    if (bb.mdl >= 0) {
        Hu3DModelPosSet(bb.mdl, bb.pos.x, bb.pos.y, bb.pos.z);
        Hu3DModelRotSet(bb.mdl, 0.0f, bb.rot, 0.0f);
    }
}

static void bbShow(s32 on)
{
    if (bb.mdl >= 0) {
        if (on) {
            Hu3DModelAttrReset(bb.mdl, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(bb.mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

/* no memory for a model: a model that draws nothing takes its place, so the game's rules (and the code that moves, hides
 * or asks the model) go on without the picture. */
static void bbNoDraw(HU3DMODEL *model, Mtx mtx)
{
}

static s16 bbNoModel(void)
{
    return Hu3DHookFuncCreate(bbNoDraw);
}

/* the model and its moves; FALSE = no memory for him (bb.mdl is an empty model then) */
static s32 bbCreate(f32 scale, f32 speed, s32 can)
{
    s32 i, made;
    void *data;

    memset(&bb, 0, sizeof(bb));
    bb.scale = scale;
    bb.speed = speed;
    bb.jump = 21.0f;
    bb.can = can;
    bb.com = !BowserModePadSynced();
    bb.motNow = -1;
    bb.boltMdl = -1;
    for (i = 0; i < BBM_NUM; i++) {
        bb.mot[i] = -1;
    }
    data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BKOOPA, 7), HU_MEMNUM_OVL, HEAP_MODEL);
    bb.mdl = data == NULL ? -1 : Hu3DModelCreate(data);
    made = bb.mdl >= 0;
    if (made) {
        for (i = 0; i < BBM_NUM; i++) {
            data = HuDataReadNumHeapShortForce(bbMotFile[i], HU_MEMNUM_OVL, HEAP_MODEL);
            bb.mot[i] = data == NULL ? -1 : Hu3DJointMotion(bb.mdl, data);
            if (bb.mot[i] < 0) {
                OSReport("bowser body: motion %x not loaded\n", bbMotFile[i]);
            }
        }
        Hu3DModelScaleSet(bb.mdl, scale, scale, scale);
        Hu3DModelShadowSet(bb.mdl);
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    else {
        OSReport("bowser body: no memory for the model\n");
        bb.mdl = bbNoModel();
    }
    HuDataDirClose(DATADIR_BKOOPA);
    OSReport("bowser body: %s\n", bb.com ? "the computer plays Bowser" : "Bowser plays");
    return made;
}

/* his controller; the computer's Bowser fills bb.sx, bb.sz and bb.btn itself */
static void bbPadRead(void)
{
    bb.sx = bb.sz = 0.0f;
    bb.btn = 0;
    bb.com = !BowserModePadSynced();
    if (bb.com) {
        return;
    }
    BowserModePadUpdate();
    bb.btn = bowserPadBtnDown;
    if (bowserPadStkX > 12 || bowserPadStkX < -12 || bowserPadStkY > 12 || bowserPadStkY < -12) {
        bb.sx = bowserPadStkX / 72.0f;
        bb.sz = -bowserPadStkY / 72.0f;
    }
}

/* the computer's stick: toward a spot; the distance to it */
static f32 bbComGo(f32 x, f32 z, f32 near)
{
    f32 dx = x - bb.pos.x;
    f32 dz = z - bb.pos.z;
    f32 dist = bbDist(dx, dz);

    if (dist > near && dist > 1.0f) {
        bb.sx = dx / dist;
        bb.sz = dz / dist;
    }
    return dist;
}

static void bbMove(f32 rate)
{
    f32 sx = bb.sx, sz = bb.sz;
    f32 mag = bbDist(sx, sz);

    if (mag > 1.0f) {
        sx /= mag;
        sz /= mag;
    }
    if (mag > 0.05f) {
        bb.rot += bbDiff(bbAngle(sx, sz), bb.rot) * 0.25f;
        bb.pos.x += sx * bb.speed * rate;
        bb.pos.z += sz * bb.speed * rate;
    }
}

static void bbStun(s32 frames)
{
    if (bb.step == BBS_OFF) {
        return;
    }
    bb.stun = frames;
    bbStepSet(BBS_STUN);
    bbMotSet(BBM_HIT, HU3D_MOTATTR_NONE, 0.0f, 1.0f);
}

/* one frame of him on a floor at floorY (solid = there is one under him); BBE_* */
static s32 bbPlay(f32 floorY, s32 solid)
{
    s32 ev = 0;

    if (bb.punchCool > 0) {
        bb.punchCool--;
    }
    bb.time++;
    switch (bb.step) {
        case BBS_WALK:
            bbMove(1.0f);
            if (bbDist(bb.sx, bb.sz) > 0.05f) {
                bbMotSet(BBM_WALK, HU3D_MOTATTR_LOOP, 0.0f, 1.5f);
            }
            else {
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
            if ((bb.can & BB_CAN_JUMP) && (bb.btn & PAD_BUTTON_A)) {
                bb.velY = bb.jump;
                bbStepSet(BBS_JUMP);
                bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
            }
            else if ((bb.can & BB_CAN_PUNCH) && (bb.btn & PAD_BUTTON_B) && bb.punchCool == 0) {
                bb.punchHit = 0;
                bbStepSet(BBS_PUNCH);
                bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.6f);
                ev |= BBE_SWING;
            }
            break;
        case BBS_JUMP:
            bbMove(0.9f);
            bb.velY -= 1.0f;
            bb.pos.y += bb.velY;
            if ((bb.btn & PAD_BUTTON_A) && bb.pos.y > floorY + 40.0f) {
                bbStepSet(BBS_FLOPWAIT);
                bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 72.0f, 3.0f);
            }
            break;
        case BBS_FLOPWAIT:
            if (bb.time >= 10) {
                bb.velY = -34.0f;
                bbStepSet(BBS_FLOP);
            }
            break;
        case BBS_FLOP:
            bb.pos.y += bb.velY;
            break;
        case BBS_DOWN:
            if (bb.time >= 36) {
                bbStepSet(BBS_WALK);
            }
            break;
        case BBS_PUNCH:
            if (bb.time >= 7 && bb.time <= 15) {
                ev |= BBE_PUNCH;
            }
            if (bb.time >= 34) {
                bb.punchCool = 40;
                bbStepSet(BBS_WALK);
            }
            break;
        case BBS_STUN:
            if (bb.pos.y > floorY) {
                bb.velY -= 1.0f;
                bb.pos.y += bb.velY;
            }
            if (--bb.stun <= 0) {
                bbStepSet(BBS_WALK);
            }
            break;
    }
    if (bb.step == BBS_OFF) {
        return ev;
    }
    if (bb.shoveX != 0.0f || bb.shoveZ != 0.0f) {
        bb.pos.x += bb.shoveX;
        bb.pos.z += bb.shoveZ;
        bb.shoveX *= 0.88f;
        bb.shoveZ *= 0.88f;
        if (bbDist(bb.shoveX, bb.shoveZ) < 0.5f) {
            bb.shoveX = bb.shoveZ = 0.0f;
        }
    }
    if (solid && bb.pos.y <= floorY) {
        bb.pos.y = floorY;
        bb.velY = 0.0f;
        if (bb.step == BBS_FLOP) {
            bbStepSet(BBS_DOWN);
            bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 117.0f, 2.7f);
            ev |= BBE_FLOP;
        }
        else if (bb.step == BBS_JUMP) {
            bbStepSet(BBS_WALK);
            ev |= BBE_LAND;
        }
    }
    return ev;
}

/* a hero is in reach of his fist */
static s32 bbFistHits(f32 x, f32 y, f32 z, f32 reach)
{
    f32 dx = x - bb.pos.x;
    f32 dz = z - bb.pos.z;
    f32 dist = bbDist(dx, dz);
    f32 diff = bbDiff(bbAngle(dx, dz), bb.rot);

    if (y > bb.pos.y + 160.0f || y < bb.pos.y - 60.0f || dist > reach) {
        return 0;
    }
    return dist < 100.0f * bb.scale || (diff < 65.0f && diff > -65.0f);
}

/* heroes don't walk through him, and their punches and kicks shove him; TRUE = this hero shoved him now */
static s32 bbHeroTouch(MGPLAYER *hero, f32 body, f32 shove)
{
    f32 dx = hero->actor->pos.x - bb.pos.x;
    f32 dz = hero->actor->pos.z - bb.pos.z;
    f32 dist = bbDist(dx, dz);
    f32 diff;
    s32 hit = 0;

    if (hero->actor->pos.y > bb.pos.y + 200.0f || hero->actor->pos.y < bb.pos.y - 100.0f) {
        return 0;
    }
    if (dist < 1.0f) {
        dx = 1.0f;
        dz = 0.0f;
        dist = 1.0f;
    }
    diff = bbDiff(bbAngle(-dx, -dz), hero->actor->rotY);
    if (shove > 0.0f && dist < body + 85.0f && bb.shoveCool == 0 && diff < 60.0f && diff > -60.0f
        && (hero->mode == MGPLAYER_MODE_PUNCH || hero->mode == MGPLAYER_MODE_KICK)) {
        bb.shoveX = -dx / dist * shove;
        bb.shoveZ = -dz / dist * shove;
        bb.shoveCool = 30;
        hit = 1;
    }
    if (dist < body) {
        hero->actor->pos.x += dx / dist * (body - dist) * 0.5f; /* eased: pushed aside, not thrown */
        hero->actor->pos.z += dz / dist * (body - dist) * 0.5f;
    }
    return hit;
}

/* ---- lightning: jagged lines around him, and a ring that runs outward ---- */
static void bbBoltLine(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 jag)
{
    f32 t;
    s32 i;

    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 7);
    for (i = 0; i < 7; i++) {
        t = i / 6.0f;
        GXPosition3f32(x0 + (x1 - x0) * t + (frandmod(200) - 100) * 0.01f * jag, y0 + (y1 - y0) * t + (frandmod(200) - 100) * 0.01f * jag,
            z0 + (z1 - z0) * t + (frandmod(200) - 100) * 0.01f * jag);
    }
    GXEnd();
}

static void bbBoltDraw(HU3DMODEL *model, Mtx mtx)
{
    GXColor col;
    s32 i, pass;
    f32 a, b, r;

    if (!bb.bolts && bb.ring <= 0.0f) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    for (pass = 0; pass < 2; pass++) {
        col.r = pass ? 255 : 90;
        col.g = pass ? 255 : 170;
        col.b = 255;
        col.a = pass ? 220 : 130;
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetLineWidth(pass ? 12 : 36, GX_TO_ZERO);
        if (bb.bolts) {
            for (i = 0; i < 7; i++) {
                a = frandmod(360) * 0.0174533f;
                b = a + (frandmod(120) - 60) * 0.0174533f;
                r = 125.0f * bb.scale;
                bbBoltLine(bb.pos.x + (f32)sin(a) * r, bb.pos.y + frandmod(240) * bb.scale, bb.pos.z + (f32)cos(a) * r,
                    bb.pos.x + (f32)sin(b) * r, bb.pos.y + frandmod(240) * bb.scale, bb.pos.z + (f32)cos(b) * r, 22.0f);
            }
        }
        if (bb.ring > 0.0f) {
            for (i = 0; i < 20; i++) {
                a = i * 18.0f * 0.0174533f;
                b = (i + 1) * 18.0f * 0.0174533f;
                bbBoltLine(bb.ringPos.x + (f32)sin(a) * bb.ring, bb.ringPos.y + 25.0f, bb.ringPos.z + (f32)cos(a) * bb.ring,
                    bb.ringPos.x + (f32)sin(b) * bb.ring, bb.ringPos.y + 25.0f, bb.ringPos.z + (f32)cos(b) * bb.ring, 16.0f);
            }
        }
    }
}

static void bbBoltCreate(void)
{
    bb.boltMdl = Hu3DHookFuncCreate(bbBoltDraw);
    if (bb.boltMdl >= 0) {
        Hu3DModelLayerSet(bb.boltMdl, 2);
        Hu3DModelCameraSet(bb.boltMdl, 1);
    }
}

#endif
