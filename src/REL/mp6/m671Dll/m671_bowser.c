#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Pit Boss (m671).
 *
 * Mario Party 6's own Bowser on his hover platform, steered by the Bowser player:
 *  - Left stick: he flies round the ring to where the stick points, always turned to the ring (his back to the camera
 *    at the bottom).
 *  - A throws the spike ball he holds, straight ahead. Waits he too long, he throws by himself.
 *  - Three balls as in Mario Party 6: the second comes 7 seconds after the first (A calls it from 3 seconds on), the
 *    third right after the second. How they fly, bounce and roll is Mario Party 6's.
 *  - He wins when all four are hit before the time is up. It stands still while he still has a ball.
 *
 * Read from the recompiled code (m671_recomp.c), bow = his object: +16 the model, +36 place, +48 turn (+52 = y),
 *  +76 the three balls, +92 which one, +96 / +100 the platform and its light, +104 seconds in this state,
 *  +140 the state's function; a hero's object: +20 his number, +80 still in; s6+0x54 seconds of play (25 = over),
 *  s6+0x58 play has begun.
 * Hooks in m671_recomp.c: m671_BowserRun (f1_93B8, each frame), m671_BowserAim (f1_9C7C, where a ball lands),
 * m671_BowserHero (f1_7D68, each hero each frame). */
#include "game/bowser_port.h"

/* tuning (Kyle can change these after playtesting) */
#define M671_SPEED 1.6f    /* degrees a frame round the ring */
#define M671_LATE 240      /* frames before he throws by himself */
#define M671_CALL 3.0f     /* seconds after the first ball before A calls the second */
#define M671_HOLD 15.0f    /* play seconds: the clock waits here for the third ball (10 are left then) */
#define M671_LAND 40.0f    /* a ball lands so far before the middle */

static f32 m671Turn = 111.0f; /* where he is on his circle, degrees */
static s32 m671Go;
static s32 m671Wait;
static s32 m671Alive = 15;
static f32 m671ComTurn;
static s32 m671ComT;

static void m671Put(s16 mdl, f32 x, f32 y, f32 z, f32 rot)
{
    HU3DMODEL *model = &Hu3DData[mdl];

    Hu3DModelPosSet(mdl, x, y > -9000.0f ? y : model->pos.y, z);
    Hu3DModelRotSet(mdl, model->rot.x, rot, model->rot.z);
}

/* the computer: flies about, throws when somebody stands in front of him or after a while */
static void m671Com(s32 ready)
{
    if (--m671ComT <= 0) {
        m671ComT = 60 + frandmod(80);
        m671ComTurn = (f32)frandmod(360);
    }
    bp.sx = (f32)sin(m671ComTurn * 0.0174533);
    bp.sz = (f32)cos(m671ComTurn * 0.0174533);
    if (ready && m671Wait > 60 && frandmod(100) < 3) {
        bp.down |= PAD_BUTTON_A;
    }
}

/* each frame, before the state's own function. The functions: intro = he flies to his place, aim = he holds a ball,
 * launch = it leaves his hand, wait = nothing in his hand */
void m671_BowserRun(u32 bow, u32 s6, u32 intro, u32 aim, u32 launch, u32 wait)
{
    u32 state = U32AT(bow, 140);
    s32 ball = S32AT(bow, 92), play = S8AT(s6, 0x58) != 0, ready;
    f32 a, x, y, z, r;

    if (!bpOn(671)) {
        return;
    }
    bpPad();
    if (play && ball < 3 && F32AT(s6, 0x54) > M671_HOLD) {
        F32AT(s6, 0x54) = M671_HOLD;
    }
    ready = play && state == aim && F32AT(bow, 104) >= 0.44f && !m671Go;
    if (bp.com) {
        m671Com(ready);
    }
    if (state == aim && !m671Go && F32AT(bow, 104) >= 0.44f) {
        F32AT(bow, 104) = 0.45f; /* the throw starts at 0.5 */
        if (ready) {
            m671Wait++;
            if ((bp.down & PAD_BUTTON_A) || m671Wait > M671_LATE) {
                m671Go = 1;
                F32AT(bow, 104) = ball == 0 ? 1.75f : 0.5f; /* the first one is thrown at 2 seconds */
            }
        }
    }
    else if (state != aim) {
        m671Wait = 0;
        if (state != launch) {
            m671Go = 0;
        }
    }
    if (state == wait && ball == 1 && F32AT(bow, 104) >= M671_CALL && (bp.down & PAD_BUTTON_A)) {
        F32AT(bow, 104) = 7.0f;
    }
    if (play && state != intro && state != launch && !m671Go && F32AT(s6, 0x54) < 25.0f && m671Alive != 0) {
        if (bpDist(bp.sx, bp.sz) > 0.4f) {
            r = bpDiff(bpAngle(bp.sx, bp.sz), m671Turn);
            m671Turn += bpClamp(r, -M671_SPEED, M671_SPEED);
        }
        a = m671Turn * 0.0174533f;
        r = 696.0f;
        x = r * (f32)sin(a);
        z = r * (f32)cos(a);
        F32AT(bow, 36) += (x - F32AT(bow, 36)) * 0.2f;
        F32AT(bow, 44) += (z - F32AT(bow, 44)) * 0.2f;
        F32AT(bow, 52) += bpDiff(m671Turn + 180.0f, F32AT(bow, 52)) * 0.12f;
        x = F32AT(bow, 36);
        y = F32AT(bow, 40);
        z = F32AT(bow, 44);
        r = F32AT(bow, 52);
        m671Put(S16AT(bow, 16), x, y, z, r);
        m671Put(S16AT(U32AT(bow, 96), 0), x, y - 50.0f, z, r);
        m671Put(S16AT(U32AT(bow, 100), 0), x, -10000.0f, z, r);
    }
    BowserModeLiveInfo(0, ball < 3 ? 3 - ball : 0);
    BowserModeLiveInfo(1, ready);
    BowserModeLiveInfo(2, m671Alive);
    BowserModeLiveInfo(3, F32AT(s6, 0x54) < 25.0f ? (s32)(25.0f - F32AT(s6, 0x54)) : 0);
}

/* where the ball comes down, from the middle of the ring: the game picks a random spot */
void m671_BowserAim(u32 spot)
{
    if (bpOn(671)) {
        F32AT(spot, 0) = M671_LAND * (f32)sin(m671Turn * 0.0174533);
        F32AT(spot, 8) = M671_LAND * (f32)cos(m671Turn * 0.0174533);
    }
}

void m671_BowserHero(u32 hero)
{
    s32 no = S32AT(hero, 20) & 3;

    if (!bpOn(671)) {
        return;
    }
    if (U8AT(hero, 80) != 0) {
        m671Alive |= 1 << no;
    }
    else {
        m671Alive &= ~(1 << no);
        BowserModeHeroOut(no);
    }
}

#ifdef __cplusplus
}
#endif
