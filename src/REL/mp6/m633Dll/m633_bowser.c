#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Ray of Fright (m633).
 *
 * Bowser sits in the laser cannon in the middle, all four heroes run around him.
 *  - L / R turn the cannon, 2 degrees a frame as in Mario Party 6 (the left stick does the same).
 *  - A fires out of both ends when the cannon is charged; the rays bounce off the walls.
 *  - A charged cannon's glowing ends zap whoever touches them.
 *  - He wins when all four are zapped within 30 seconds.
 *
 * Read from the recompiled code (m633_recomp.c), s6 = the game's memory: +64 the players, +80 characters, +112 side
 *  (0 cannon, 1 on foot), +128 zapped, +0xE0 how many still run, +228 the players' objects (+76 whose, +80 step,
 *  +20 what they do), +0x108 rays under way, +0x10C the cannon: 0 charges, 1 fires, 2 ready, 3 empty, +0x110 / +0x112
 *  the cannon's models, +0x114 its still move, +0x194 its angle, +0x3E the model with the places.
 * In Bowser Mode every hero is on foot. An object of our own runs the game's cannon player code with hero 1's number;
 * the hooks take his buttons from Bowser's controller and leave hero 1's body alone. */
#include "game/bowser_port.h"
#include "game/object.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M633_SCALE 0.7f

extern s16 GwPlayerConf[]; /* 5 numbers each, the 4th is the side */

static OMOBJ *m633Obj;
static s32 m633Down;
static s32 m633ComT;
static s32 m633ComWho;
static s32 m633ComWait;

s32 m633_BowserOn(void)
{
    return bpOn(633);
}

/* the start of the setup: all four on foot, so four are left */
void m633_BowserSide(u32 s6)
{
    s32 i;

    if (!bpOn(633)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
    S32AT(s6, 0xE0) = 4;
}

/* a place for number no (from first on) of four, when the game has three: names = the three places' names. On foot
 * they stand around the cannon: the fourth in the widest gap; the winners in a row */
void m633_BowserPlace(u32 s6, u32 names, u32 no, u32 out, u32 row)
{
    HuVecF pos[3];
    f32 lo = 100000.0f, hi = -100000.0f, a[3], gap, best = -1.0f, at = 0.0f, r = 0.0f, d;
    s32 i, k;

    for (i = 0; i < 3; i++) {
        Hu3DModelObjPosGet(S16AT(s6, 0x3E), (char *)PpcMemPtr(U32AT(names, i * 4), 1u), &pos[i]);
        lo = pos[i].x < lo ? pos[i].x : lo;
        hi = pos[i].x > hi ? pos[i].x : hi;
        a[i] = bpAngle(pos[i].x, pos[i].z);
        r += bpDist(pos[i].x, pos[i].z) / 3.0f;
    }
    if (row) {
        lo -= 50.0f;
        hi += 50.0f;
        F32AT(out, 0) = lo + (hi - lo) * (s32)no / 3.0f;
        F32AT(out, 4) = pos[0].y;
        F32AT(out, 8) = pos[0].z;
        return;
    }
    if (no < 3) {
        VECAT(out, 0) = pos[no];
        return;
    }
    for (i = 0; i < 3; i++) {
        gap = 360.0f;
        for (k = 0; k < 3; k++) {
            if (k != i) {
                d = bpDiff(a[k], a[i]);
                d += d < 0.0f ? 360.0f : 0.0f;
                gap = d < gap ? d : gap;
            }
        }
        if (gap > best) {
            best = gap;
            at = (a[i] + gap * 0.5f) * 0.0174533f;
        }
    }
    F32AT(out, 0) = r * (f32)sin(at);
    F32AT(out, 4) = pos[0].y;
    F32AT(out, 8) = r * (f32)cos(at);
}

static u32 m633PpcFunc;
static void m633ObjBridge(OMOBJ *obj)
{
    if (m633PpcFunc != 0) {
        uint32_t oa = PpcOmObjFromNative(obj);
        PpcRunToPpcSync();
        PpcCallIndirect(m633PpcFunc, oa, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        PpcRunFromPpcSync();
    }
}
void m633_BowserMake(u32 s6, u32 s5, u32 idle)
{
    if (!bpOn(633)) {
        return;
    }
    pbCreate(M633_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelHookSet(S16AT(s6, 0x110), (char *)PpcMemPtr(s5 + 0x14Fu, 1u), pb.mdl);
        Hu3DModelShadowSet(pb.mdl);
    }
    m633PpcFunc = idle;
    m633Obj = omAddObjEx(PpcProcToNative(U32AT(s6, 0)), 32730, 0, 0, -1, m633ObjBridge);
    m633Obj->work[0] = 0;
    m633Obj->work[1] = 0;
}

/* what his object does from now on */
void m633_BowserDo(u32 func)
{
    if (bpOn(633) && m633Obj != NULL) {
        m633PpcFunc = func;
        m633Obj->work[0] = 0;
    }
}

void m633_BowserFrame(void)
{
    if (bpOn(633)) {
        pbPut();
    }
}

/* the computer: turns one of the two ends to a hero, waits a moment, fires */
static void m633Com(u32 s6)
{
    u32 act;
    f32 d;

    if (S32AT(s6, 0xE0) <= 0) {
        return;
    }
    while (S32AT(s6, 128 + m633ComWho * 4) != 0 || --m633ComT <= 0) {
        m633ComWho = frandmod(4);
        m633ComT = S32AT(s6, 128 + m633ComWho * 4) != 0 ? 0 : 90 + frandmod(90);
    }
    act = U32AT(U32AT(s6, 64 + m633ComWho * 4), 60);
    d = bpDiff(bpAngle(F32AT(act, 80), F32AT(act, 88)), F32AT(s6, 0x194));
    d = d > 90.0f ? d - 180.0f : (d < -90.0f ? d + 180.0f : d); /* the other end is nearer */
    if (d > 6.0f) {
        bp.btn |= PAD_TRIGGER_L;
    }
    else if (d < -6.0f) {
        bp.btn |= PAD_TRIGGER_R;
    }
    if (S32AT(s6, 0x10C) != 2) {
        m633ComWait = 20 + frandmod(50);
    }
    else if (--m633ComWait < 0 && d < 12.0f && d > -12.0f) {
        bp.down |= PAD_BUTTON_A;
    }
}

/* m633_f1_28A4, every frame of play: the held buttons as the game wants them (0x4000 L, 0x2000 R) */
u32 m633_BowserHeld(u32 s6)
{
    s32 i, alive = 0;
    u32 held = 0;

    bpPad();
    if (bp.com) {
        m633Com(s6);
    }
    if ((bp.btn & PAD_TRIGGER_L) || bp.sx < -0.4f) {
        held |= 0x4000;
    }
    if ((bp.btn & PAD_TRIGGER_R) || bp.sx > 0.4f) {
        held |= 0x2000;
    }
    m633Down = bp.down & PAD_BUTTON_A;
    if (m633Down && S32AT(s6, 0x10C) == 2 && S32AT(s6, 0x108) == 0) {
        pbAct(BPM_LAUGH, 50, 0.0f, 1.3f);
    }
    pbPut();
    for (i = 0; i < 4; i++) {
        if (S32AT(s6, 128 + i * 4) == 0) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, S32AT(s6, 0x10C) == 2 && S32AT(s6, 0x108) == 0);
    BowserModeLiveInfo(1, alive);
    BowserModeLiveInfo(2, (s32)(F32AT(s6, 0x194) * 0.5f));
    return held;
}

u32 m633_BowserFire(void)
{
    return m633Down;
}

/* the cannon comes to rest */
void m633_BowserStill(u32 s6)
{
    Hu3DMotionShiftSet(S16AT(s6, 0x110), S16AT(s6, 0x114), 0.0f, 6.0f, HU3D_MOTATTR_NONE);
}

/* only the heroes who were not zapped get the coins */
u32 m633_BowserPay(u32 s6, u32 hero, u32 coins)
{
    return bpOn(633) && S32AT(s6, 128 + hero * 4) != 0 ? 0 : coins;
}

/* the winners' picture: the cannon looks to the front */
void m633_BowserWin(u32 s6)
{
    if (!bpOn(633)) {
        return;
    }
    Hu3DModelRotSet(S16AT(s6, 0x110), 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(S16AT(s6, 0x112), 0.0f, 0.0f, 0.0f);
    Hu3DMotionSet(S16AT(s6, 0x110), S16AT(s6, 0x114));
    if (S32AT(s6, 0xE0) == 0) {
        pbAct(BPM_LAUGH, 100000, 0.0f, 1.0f);
        if (pb.mdl >= 0) {
            Hu3DModelAttrSet(pb.mdl, HU3D_MOTATTR_LOOP);
        }
    }
}

#ifdef __cplusplus
}
#endif
