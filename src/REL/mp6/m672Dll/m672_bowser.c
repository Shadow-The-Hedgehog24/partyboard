#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Dizzy Rotisserie (m672).
 *
 * The game has its own Bowser on the balcony: the player is him.
 *  - The left stick picks one of the five statues in the hall. A: its eyes glow for a second and it turns to the
 *    nearest hero, then it breathes fire. That fire only stuns, the hero stands still for a moment.
 *  - The hall, the scrambled controls and the big fire at the end are Mario Party 6's own. 45 seconds instead of 30.
 *  - Everybody has to get out: he wins when somebody is still in the hall at the end.
 *
 * Read from the recompiled code (m672_recomp.c), a statue: +20 place, +60 its turn, +96 its fire. The fire: +60 1 =
 *  on, +61 1 = no new flames, +40 where it comes out (from the statue's foot), +52 its direction, +72 15 flames of 68
 *  bytes (+0 place, +12 way, +28 turn, +32 / +36 size, +40 grown, +44 grows, +48 speed, +52 how clear, +56 waits,
 *  +60 what it does), +84 the 15 bodies that burn (+0 place, +28 1 = burns, +36 size).
 *  A hero: +16 model, +20 player, +24 MGPLAYER, +32 place, +72 1 = got out. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define M672_TIME 2700       /* frames for the hall (Mario Party 6: 1800) */
#define M672_GLOW 60         /* the eyes glow */
#define M672_LOCK 15         /* the last frames of that it no longer turns */
#define M672_TURN 1.6f       /* degrees a frame */
#define M672_FIRE 120        /* frames of fire */
#define M672_LAST 70         /* the last frames: no new flames, the others burn out */
#define M672_WAIT 90         /* and then a short wait */
#define M672_STUN 80         /* a hero stands still */
#define M672_SAFE 90         /* and can't be hit again for so long after it */
#define M672_FLAMES 15

typedef struct MgPlayer_s MGPLAYER;
extern void omVibrate(s16 playerNo, s16 duration, s16 off, s16 on);
extern int Mp6HuAudFXPlay(int seId);

static u32 m672Statue[5];
static s32 m672Num;
static u32 m672Hero[4];
static s32 m672Play;     /* 1 = the time runs */
static s32 m672Sel;
static s32 m672Held;     /* the stick is out */
static s32 m672Glow;
static s32 m672Fire;
static s32 m672Wait;
static s32 m672Stun[4];  /* > SAFE: stands still, > 0: can't be hit */
static s32 m672Time;
static s32 m672ComT;
static s32 m672Draws;

/* a circle that stands upright */
static void m672Ball(f32 x, f32 y, f32 z, f32 r)
{
    s32 i;

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 14);
    GXPosition3f32(x, y, z);
    for (i = 0; i <= 12; i++) {
        GXPosition3f32(x + r * bdCos(i, 12), y + r * bdSin(i, 12), z);
    }
    GXEnd();
}

/* the statue he has picked, and the glow of its eyes */
static void m672Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 a, x, y, z, s, c, r;
    u32 p, f;

    if (!m672Play || m672Sel >= m672Num) {
        return;
    }
    p = m672Statue[m672Sel];
    f = U32AT(p, 96);
    bdBegin(mtx, 0);
    bdColor(230, 40, 20, m672Wait > 0 ? 90 : 200);
    r = 130.0f + 8.0f * (f32)sin(m672Time * 0.15);
    bdRing(F32AT(p, 20), 6.0f, F32AT(p, 28), r, r + 16.0f);
    if (m672Glow > 0) {
        a = F32AT(p, 60) * 0.0174533f;
        s = (f32)sin(a);
        c = (f32)cos(a);
        x = F32AT(p, 20) + F32AT(f, 40) * c + F32AT(f, 48) * s;
        z = F32AT(p, 28) - F32AT(f, 40) * s + F32AT(f, 48) * c + 20.0f;
        y = F32AT(p, 24) + F32AT(f, 44) + 45.0f;
        bdBegin(mtx, 1);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        r = 10.0f + (M672_GLOW - m672Glow) * 0.25f;
        bdColor(255, 60, 20, 130);
        m672Ball(x - 24.0f * c, y, z + 24.0f * s, r * 1.8f);
        m672Ball(x + 24.0f * c, y, z - 24.0f * s, r * 1.8f);
        bdColor(255, 230, 120, 230);
        m672Ball(x - 24.0f * c, y, z + 24.0f * s, r * 0.7f);
        m672Ball(x + 24.0f * c, y, z - 24.0f * s, r * 0.7f);
    }
}

/* the setup: every statue as it is made */
void m672_BowserStatue(u32 p)
{
    if (!bpOn(672)) {
        return;
    }
    if (m672Num < 5) {
        m672Statue[m672Num++] = p;
    }
    if (!m672Draws) {
        m672Draws = 1;
        bdCreate(m672Draw, 5, 1);
    }
}

/* all flames of a statue from the start, one every step frames */
static void m672Flames(u32 f, s32 step)
{
    s32 i;
    u32 q, b;

    for (i = 0; i < M672_FLAMES; i++) {
        q = U32AT(f, 72) + i * 68;
        F32AT(q, 0) = (s32)frandmod(61) - 30.0f;
        F32AT(q, 4) = (s32)frandmod(61) - 30.0f;
        F32AT(q, 8) = 0.0f;
        F32AT(q, 12) = 0.0f;
        F32AT(q, 16) = 0.01f;
        F32AT(q, 20) = 1.0f;
        F32AT(q, 28) = frandmod(360);
        F32AT(q, 32) = 150.0f;
        F32AT(q, 36) = 150.0f;
        F32AT(q, 40) = 0.2f;
        F32AT(q, 44) = 0.02f;
        F32AT(q, 48) = 20.0f;
        F32AT(q, 52) = 0.0f;
        S32AT(q, 56) = i * step;
        S32AT(q, 60) = 0;
        U8AT(q, 64) = 0;
        b = U32AT(U32AT(f, 84), i * 4);
        F32AT(b, 0) = F32AT(f, 24);
        F32AT(b, 4) = F32AT(f, 28);
        F32AT(b, 8) = F32AT(f, 32);
        F32AT(b, 36) = 0.0f;
    }
    U8AT(f, 61) = 0;
}

static void m672FireStop(u32 f)
{
    s32 i;

    for (i = 0; i < M672_FLAMES; i++) {
        S32AT(U32AT(f, 72) + i * 68, 60) = 3;
        U8AT(U32AT(f, 72) + i * 68, 64) = 0;
        U8AT(U32AT(U32AT(f, 84), i * 4), 28) = 0;
    }
    U8AT(f, 60) = 0;
}

/* the big fire at the end: a statue he has used starts fresh */
void m672_BowserFinale(u32 p)
{
    if (bpOn(672)) {
        m672Flames(U32AT(p, 96), 8);
    }
}

/* how long the hall lasts; the time runs from now on */
s32 m672_BowserTime(s32 time)
{
    if (!bpOn(672)) {
        return time;
    }
    m672Play = 1;
    return M672_TIME;
}

/* the time is over: how many are still inside. 4 is what Mario Party 6 takes for "nobody made it" */
s32 m672_BowserResult(s32 inside)
{
    s32 i;

    if (!bpOn(672)) {
        return inside;
    }
    m672Play = 0;
    for (i = 0; i < m672Num; i++) {
        m672FireStop(U32AT(m672Statue[i], 96));
    }
    for (i = 0; i < 4; i++) {
        if (m672Hero[i] != 0 && U8AT(m672Hero[i], 72) == 0) {
            Hu3DModelAttrReset(S16AT(m672Hero[i], 16), HU3D_ATTR_DISPOFF);
            BowserModeHeroOut(i);
        }
    }
    return inside > 0 ? 4 : 0;
}

/* a hero in the hall, every frame, after its controller was read */
void m672_BowserHero(u32 h)
{
    s32 i, k, no;
    u32 b, f;
    f32 dx, dy, dz, r;

    if (!bpOn(672)) {
        return;
    }
    no = S32AT(h, 20) & 3;
    m672Hero[no] = h;
    if (m672Stun[no] > 0) {
        m672Stun[no]--;
        if (m672Stun[no] > M672_SAFE) {
            MgPlayerPadSet((uint32_t)(U32AT(h, 24)), 0, 0, 0, 0);
        }
        if (m672Stun[no] > 0 && (m672Stun[no] & 4)) {
            Hu3DModelAttrSet(S16AT(h, 16), HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(S16AT(h, 16), HU3D_ATTR_DISPOFF);
        }
        return;
    }
    if (m672Fire <= 0) {
        return;
    }
    for (k = 0; k < m672Num; k++) {
        f = U32AT(m672Statue[k], 96);
        if (U8AT(f, 60) == 0) {
            continue;
        }
        for (i = 0; i < M672_FLAMES; i++) {
            b = U32AT(U32AT(f, 84), i * 4);
            if (U8AT(b, 28) == 0 || F32AT(b, 36) < 5.0f) {
                continue;
            }
            dx = F32AT(h, 32) - F32AT(b, 0);
            dy = F32AT(h, 36) + 50.0f - F32AT(b, 4);
            dz = F32AT(h, 40) - F32AT(b, 8);
            r = 60.0f + F32AT(b, 36);
            /* the fire comes out higher than a hero is: it counts all the way down */
            if (dy < 0.0f) {
                dy = dy < -160.0f ? dy + 160.0f : 0.0f;
            }
            if (dx * dx + dy * dy + dz * dz < r * r) {
                m672Stun[no] = M672_STUN + M672_SAFE;
                MgPlayerPadSet((uint32_t)(U32AT(h, 24)), 0, 0, 0, 0);
                omVibrate((s16)no, 20, 7, 3);
                Mp6HuAudFXPlay(2213);
                return;
            }
        }
    }
}

/* the hero in the hall that is nearest to a statue, -1 = nobody */
static s32 m672Near(u32 p, f32 *dist)
{
    s32 i, best = -1;
    f32 d;

    for (i = 0; i < 4; i++) {
        if (m672Hero[i] == 0 || U8AT(m672Hero[i], 72) != 0) {
            continue;
        }
        d = bpDist(F32AT(m672Hero[i], 32) - F32AT(p, 20), F32AT(m672Hero[i], 40) - F32AT(p, 28));
        if (best < 0 || d < *dist) {
            best = i;
            *dist = d;
        }
    }
    return best;
}

static void m672Com(void)
{
    s32 i, best = -1;
    f32 d, bestD = 0.0f;

    if (--m672ComT > 0) {
        return;
    }
    m672ComT = 20 + frandmod(50);
    for (i = 0; i < m672Num; i++) {
        d = 0.0f;
        if (m672Near(m672Statue[i], &d) >= 0 && (best < 0 || d < bestD)) {
            best = i;
            bestD = d;
        }
    }
    if (best >= 0 && bestD < 800.0f) {
        m672Sel = best;
        if (frandmod(3) != 0) {
            bp.down |= PAD_BUTTON_A;
        }
    }
}

/* the statue that lies best in the stick's direction */
static void m672Pick(void)
{
    s32 i, best = -1;
    f32 x, z, d, v, bestV = 0.0f;
    u32 p = m672Statue[m672Sel];

    for (i = 0; i < m672Num; i++) {
        if (i == m672Sel) {
            continue;
        }
        x = F32AT(m672Statue[i], 20) - F32AT(p, 20);
        z = F32AT(m672Statue[i], 28) - F32AT(p, 28);
        d = bpDist(x, z);
        if (d < 1.0f) {
            continue;
        }
        v = (x * bp.sx + z * bp.sz) / d;
        if (v > 0.5f && (best < 0 || v / (d + 300.0f) > bestV)) {
            best = i;
            bestV = v / (d + 300.0f);
        }
    }
    if (best >= 0) {
        m672Sel = best;
    }
}

/* every frame of his. 1 = he raises his claw at the statue (the game's own move) */
s32 m672_BowserFrame(void)
{
    s32 i, stun = 0, out = 0, act = 0, near;
    u32 p, f;
    f32 d = 0.0f;

    if (!bpOn(672) || m672Num == 0) {
        return 0;
    }
    bpPad();
    m672Time++;
    if (!m672Play) {
        m672Glow = m672Fire = 0;
        return 0;
    }
    if (bp.com) {
        m672Com();
    }
    if (m672Glow == 0 && m672Fire == 0) {
        if (bpDist(bp.sx, bp.sz) > 0.5f) {
            if (!m672Held) {
                m672Pick();
            }
            m672Held = 1;
        }
        else {
            m672Held = 0;
        }
    }
    p = m672Statue[m672Sel];
    f = U32AT(p, 96);
    if (m672Wait > 0) {
        m672Wait--;
    }
    if (m672Glow > 0) {
        m672Glow--;
        near = m672Near(p, &d);
        if (near >= 0 && m672Glow > M672_LOCK) {
            d = bpAngle(F32AT(m672Hero[near], 32) - F32AT(p, 20), F32AT(m672Hero[near], 40) - F32AT(p, 28));
            F32AT(p, 60) += bpClamp(bpDiff(d, F32AT(p, 60)), -M672_TURN, M672_TURN);
        }
        Hu3DModelRotSet(S16AT(p, 0), 0.0f, F32AT(p, 60), 0.0f);
        F32AT(f, 52) = F32AT(f, 56) = F32AT(p, 60);
        if (m672Glow == 0) {
            m672Fire = M672_FIRE;
            m672Flames(f, 4);
            for (i = 0; i < M672_FLAMES; i++) {
                U8AT(U32AT(U32AT(f, 84), i * 4), 28) = 1;
            }
            U8AT(f, 60) = 1;
            Mp6HuAudFXPlay(2215);
        }
    }
    else if (m672Fire > 0) {
        m672Fire--;
        if (m672Fire == 0) {
            m672FireStop(f);
            m672Wait = M672_WAIT;
        }
        else if (m672Fire < M672_LAST) {
            U8AT(f, 61) = 1;
        }
    }
    else if ((bp.down & PAD_BUTTON_A) && m672Wait == 0) {
        m672Glow = M672_GLOW;
        act = 1;
    }
    for (i = 0; i < 4; i++) {
        if (m672Hero[i] != 0 && U8AT(m672Hero[i], 72) != 0) {
            out |= 1 << i;
        }
        if (m672Stun[i] > M672_SAFE) {
            stun |= 1 << i;
        }
    }
    BowserModeLiveInfo(0, out);
    BowserModeLiveInfo(1, m672Sel);
    BowserModeLiveInfo(2, m672Glow > 0 ? 101 : (m672Fire > 0 ? 102 : 100 - m672Wait * 100 / M672_WAIT));
    BowserModeLiveInfo(3, stun);
    return act;
}

#ifdef __cplusplus
}
#endif
