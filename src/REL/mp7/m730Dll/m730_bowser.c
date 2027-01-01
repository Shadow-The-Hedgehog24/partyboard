#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Boxing Day (m730), Bowser rides the boxing robot, four heroes below.
 *
 * The game is exactly MP7's: right and left punch, double punch, rotate and rocket punch on the mic library's buttons.
 * Only a fourth hero is added. Bowser wins when all four are out, else all four heroes win. With no controller synced
 * to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). His object on the robot is made with a character nobody plays and
 * never shown; Bowser's model takes its place. The hero himself is made by MP7's own code as a fourth of the team.
 *
 * Read from the recompiled code (m730_recomp.c):
 *  the solo's object (7A58): +0 seat, +4 model, +64 bits: 0x80 the robot won, 0x40 it lost;
 *  a hero's (8790): +0 seat, +64 bits: 0x80 out; +60 MGPLAYER;
 *  m730_s6 + 252 how many heroes are left (the computer's robot reads it for its table of three, so it stays at
 *   three until the second hero is out); m730_s6 + 56 the targets on the floor: +60 how many are left.
 * Hooks in m730_recomp.c: m730_BowserSeat and m730_BowserSolo (7A58), m730_BowserHero, m730_BowserSpot (8684),
 * m730_BowserFirst (98B4), m730_BowserRide (7E28), m730_BowserEnd (8320), m730_BowserOn (7D48). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_seat.h"
#include "../m757Dll/bowser_mic.h"

static s32 m730State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m730Hero[4];
static s32 m730Heroes;
static s32 m730Out;
static s32 m730Call;
static s32 m730T;
static f32 m730Spot[4][3] = { { -270.0f, 0.0f, 0.0f }, { -90.0f, 0.0f, 0.0f }, { 90.0f, 0.0f, 0.0f }, { 270.0f, 0.0f, 0.0f } };

s32 m730_BowserOn(void)
{
    if (m730State == 0) {
        m730State = BowserModeMp7Take(730) ? 1 : -1;
        if (m730State > 0) {
            bsInit();
        }
    }
    return m730State > 0;
}

void m730_BowserSeat(void)
{
    if (m730_BowserOn()) {
        bmSeat(1);
    }
}

/* 7A58, the solo's object is made */
void m730_BowserSolo(u32 solo)
{
    if (!m730_BowserOn()) {
        return;
    }
    bmSeat(0);
    bmPut(0, 0, 0);
    bbCreate(0.62f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    Hu3DModelLayerSet(bb.mdl, Hu3DData[S16AT(solo, 4)].layerNo);
    bmRide(S16AT(solo, 4));
}

/* 8684, a hero is made: his seat (the fourth is the solo's), his place on the line */
u32 m730_BowserHero(s32 i, u32 seat)
{
    return i == 3 ? bs.seat : seat;
}

u32 m730_BowserSpot(s32 i)
{
    { static u32 s_[4]; return PpcSyncF32Array(&s_[i & 3], m730Spot[i & 3], 3u); }
}

void m730_BowserMade(u32 obj)
{
    if (m730_BowserOn() && m730Heroes < 4) {
        m730Hero[m730Heroes++] = obj;
    }
}

/* 98B4, a hero is out, before MP7 counts him: TRUE = he is the first, so three are left */
s32 m730_BowserFirst(void)
{
    m730Out++;
    OSReport("m730 bowser: %d out\n", m730Out);
    return m730Out == 1;
}

/* 7E28, every frame: the solo's model just got its place on the robot */
void m730_BowserRide(u32 solo, u32 s6)
{
    s32 i, k, out = 0;
    u32 floor = U32AT(s6, 56);

    if (!m730_BowserOn()) {
        return;
    }
    bmRide(S16AT(solo, 4));
    bbPadRead();
    bmPlay();
    for (i = k = 0; i < m730Heroes; i++) {
        if (U8AT(m730Hero[i], 64) & 0x80) {
            out |= 1 << U32AT(m730Hero[i], 0);
        }
        else {
            k |= 1 << U32AT(m730Hero[i], 0);
        }
    }
    boOut(out);
    if (m730Call > 0) {
        m730Call--;
    }
    BowserModeLiveInfo(0, k);
    BowserModeLiveInfo(1, floor ? S32AT(floor, 60) : 0);
    BowserModeLiveInfo(2, m730Out);
    BowserModeLiveInfo(3, m730Call > 0);
    if (++m730T % 120 == 0) {
        OSReport("m730 bowser: alive %x, targets %d\n", k, floor ? S32AT(floor, 60) : -1);
    }
}

/* 7FCC: the robot starts a punch */
void m730_BowserCall(void)
{
    if (m730_BowserOn()) {
        m730Call = 60;
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.2f);
    }
}

/* 8320, the picture at the end */
void m730_BowserEnd(u32 solo)
{
    if (m730_BowserOn()) {
        if (U8AT(solo, 64) & 0x80) {
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        else {
            bbMotSet(BBM_HIT, HU3D_MOTATTR_NONE, 0.0f, 1.0f);
        }
    }
}

#ifdef __cplusplus
}
#endif
