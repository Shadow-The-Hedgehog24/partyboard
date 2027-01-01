#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Surge and Destroy (m628).
 *
 * Bowser stands at the solo player's levers and rolls the electric ball, all four heroes are in the field.
 *  - Left stick = the ball left and right, right stick = up and down, as in Mario Party 6 (each at the full
 *    4.67 a frame, so both together go diagonally).
 *  - The field, its sparks, the 30 seconds and the ball's speed are Mario Party 6's own.
 *  - He wins when all four are out.
 *
 * Read from the recompiled code (m628_recomp.c). A hero's object: +56 place, +88 whose, +116 1-3 which of the team (here
 *  1-4), +120 1 = out, +172 stunned. The game talks in messages (f1_1B968 with data, f1_1BC2C without): 0,0 = the ball
 *  rolls by a vector; 1,0 opening, 1,1 START, 1,2 play, 1,3 FINISH, 1,4 winners (data: 1 = the solo player).
 *  s6+0x14 = who is where, for the computer players: +16 the ball, +28 three heroes, +64 the ball's speed, +77 out.
 * In Bowser Mode every hero is on the team side, so the game makes no lever man; this file does what he does. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/hsfman.h"

/* tuning (Kyle can change these after playtesting) */
#define M628_SPEED 4.6666665f /* Mario Party 6's own: a frame at full stick */
#define M628_SCALE 0.8f
#define M628_TIME 1800

extern s16 GwPlayerConf[]; /* 5 numbers each, the 4th is the side */
extern int Mp6HuAudFXPlay(int seId);
extern void Mp6HuAudFXStop(int seNo);
extern s32 Mp6HuAudFXVolSet(int seNo, s16 vol);

static u32 m628Hero[4];
static f32 *m628LeverL;
static f32 *m628LeverR;
static HuVecF m628Ball;
static HuVecF m628Vel;
static s32 m628Phase;   /* 0 nothing yet, 1 opening, 2 play, 3 over */
static s32 m628Frame;
static s32 m628Left;
static s32 m628Se = -1;
static s32 m628ComWho;
static s32 m628ComT;

u32 m628_BowserOn(void)
{
    return bpOn(628);
}

/* m628_f1_10BD8, before the players are made: all four in the field, Bowser at the levers */
void m628_BowserSide(u32 stage)
{
    s16 mdl;
    s32 i;

    if (!bpOn(628)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
    mdl = S16AT(U32AT(U32AT(U32AT(stage, 24), 0), 12), 0);
    m628LeverL = &Hu3DModelObjPtrGet(mdl, (char *)"leverl")->mesh.base.rot.x;
    m628LeverR = &Hu3DModelObjPtrGet(mdl, (char *)"leverr")->mesh.base.rot.x;
    *m628LeverL = *m628LeverR = 20.0f;
    pbCreate(M628_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
        Hu3DModelLayerSet(pb.mdl, 5);
    }
    pb.pos.x = 541.0f;
    pb.pos.y = 200.0f;
    pb.pos.z = 571.0f;
    pb.rot = -135.0f;
    pbPut();
    m628Left = M628_TIME;
    m628Se = Mp6HuAudFXPlay(1820);
    Mp6HuAudFXVolSet(m628Se, 0);
}

/* m628_f1_C8, a hero is made: the fourth starts in the free corner */
void m628_BowserHero(u32 hero, u32 no, u32 pos)
{
    if (!bpOn(628)) {
        return;
    }
    m628Hero[no & 3] = hero;
    if (S32AT(hero, 116) > 3) {
        F32AT(pos, 0) = 200.0f;
        F32AT(pos, 4) = 0.0f;
        F32AT(pos, 8) = 200.0f;
    }
}

/* the row at the side where the ones who are out land: four in the room of three */
f32 m628_BowserRow(f32 at)
{
    return bpOn(628) ? at * 0.6666667f : at;
}

/* m628_f1_12934: the computer players' list has room for three heroes, and nobody told it where the ball is */
u32 m628_BowserSeen(u32 list, u32 heroes)
{
    if (!bpOn(628)) {
        return heroes;
    }
    VECAT(list, 16) = m628Ball;
    VECAT(list, 64) = m628Vel;
    return heroes > 3 ? 3 : heroes;
}

/* the game's messages */
void m628_BowserSaid(u32 to, u32 what, u32 data)
{
    if (to != 1 || !bpOn(628)) {
        return;
    }
    if (what == 0) {
        m628Phase = 1;
        m628Frame = 0;
    }
    else if (what == 2) {
        m628Phase = 2;
        m628Frame = 0;
    }
    else if (what == 3) {
        m628Phase = 3;
        m628Frame = 0;
        Mp6HuAudFXStop(m628Se);
        m628Se = -1;
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    else if (what == 4 && data != 0) {
        if (U8AT(data, 0) == 1) {
            pbAct(BPM_LAUGH, 100000, 0.0f, 1.0f);
            if (pb.mdl >= 0) {
                Hu3DModelAttrSet(pb.mdl, HU3D_MOTATTR_LOOP);
            }
        }
        else {
            pbAct(BPM_HIT, 60, 0.0f, 1.0f);
        }
    }
}

/* the computer: rolls to one hero for a while, then to another */
static void m628Com(s32 alive)
{
    f32 dx, dz;

    if (alive == 0) {
        return;
    }
    while (!(alive & (1 << m628ComWho)) || --m628ComT <= 0) {
        m628ComWho = frandmod(4);
        m628ComT = (alive & (1 << m628ComWho)) ? 60 + frandmod(90) : 0;
        if (m628ComT) {
            break;
        }
    }
    dx = F32AT(m628Hero[m628ComWho], 56) - m628Ball.x;
    dz = F32AT(m628Hero[m628ComWho], 64) - m628Ball.z;
    bp.sx = bpClamp(dx / 60.0f, -0.9f, 0.9f);
    bp.cz = bpClamp(dz / 60.0f, -0.9f, 0.9f);
}

/* m628_f1_11ADC, every frame. Gives the vector the ball rolls by, 0 = it stands */
u32 m628_BowserFrame(void)
{
    s32 i, alive = 0, vol;

    if (!bpOn(628)) {
        return 0;
    }
    m628Frame++;
    for (i = 0; i < 4; i++) {
        if (m628Hero[i] != 0 && U8AT(m628Hero[i], 120) == 0) {
            alive |= 1 << i;
        }
    }
    if (m628Phase == 1 && m628Frame == 60) {
        pbAct(BPM_LAUGH, 110, 0.0f, 1.0f);
    }
    if (m628Phase == 3 && m628Frame > 8) {
        pb.rot += 0.05f * -pb.rot; /* back to the picture */
    }
    pbPut();
    if (m628Phase != 2) {
        m628Vel.x = m628Vel.z = 0.0f;
        return 0;
    }
    if (m628Left > 0) {
        m628Left--;
    }
    bpPad();
    if (bp.com) {
        m628Com(alive);
    }
    bp.sx = bpClamp(bp.sx, -1.0f, 1.0f);
    bp.cz = bpClamp(bp.cz, -1.0f, 1.0f);
    m628Vel.x = M628_SPEED * bp.sx;
    m628Vel.y = 0.0f;
    m628Vel.z = M628_SPEED * bp.cz;
    /* the field's edge: he stops exactly on it, the game's own walls */
    m628Vel.x = bpClamp(m628Ball.x + m628Vel.x, -400.0f, 400.0f) - m628Ball.x;
    m628Vel.z = bpClamp(m628Ball.z + m628Vel.z, -360.0f, 360.0f) - m628Ball.z;
    m628Ball.x += m628Vel.x;
    m628Ball.z += m628Vel.z;
    *m628LeverL = 20.0f + 20.0f * bp.sx;
    *m628LeverR = 20.0f + 20.0f * bp.cz;
    vol = m628Vel.x != 0.0f || m628Vel.z != 0.0f ? 127 : 0;
    Mp6HuAudFXVolSet(m628Se, (s16)vol);
    for (i = 0; i < 4; i++) {
        if (!(alive & (1 << i))) {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, 128 + (s32)(m628Ball.x * 0.25f));
    BowserModeLiveInfo(2, 128 + (s32)(m628Ball.z * 0.25f));
    BowserModeLiveInfo(3, (m628Left + 59) / 60);
    { static u32 s_; return PpcSyncVec(&s_, &m628Vel); }
}

/* m628_f1_3254: only the heroes still in the field win coins */
u32 m628_BowserPaid(u32 hero)
{
    return !bpOn(628) || U8AT(hero, 120) == 0;
}

#ifdef __cplusplus
}
#endif
