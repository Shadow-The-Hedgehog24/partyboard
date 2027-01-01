#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Ice Hockey (m580), four heroes against Bowser and his Koopa Kids.
 *
 * The rink, the puck, the face-off and everything a hero can do are Mario Party 5's own.
 *  - Left: all four heroes, and nobody in their goal. The one who is free has to guard it (a computer hero does it
 *    alone, when there is one).
 *  - Right: Bowser, two Koopa Kids who skate and a third Koopa Kid in the goal (he does what the Shy Guy did).
 *  - B = Bowser's board punch: with the puck a hard shot, without it a check that sends heroes flying.
 *  - A = with the puck a pass to a Kid. Without it he calls for the puck: the Kid who has it passes to him.
 *  - Face-off: mash A, as the heroes do. The heroes take turns at it.
 *  - 60 seconds, most goals win. As many goals for both = the heroes win.
 *
 * Read from the recompiled code (m580_recomp.c, .bss = s6): s6+0x44 the camera (+92: +12 how many places it looks at, +16
 *  the places), +0x48 the object list, +0x9C the players' objects, +0x240 the puck, +0x250 the score (+92: +36 / +48 goals of
 *  the left / right team), +0x258 who can bump into whom. The work of a skater (object +92, 328 bytes): +0 player, +4 team,
 *  +8 where he stands, +24 / +28 buttons pressed / held, +32 / +36 stick (degrees, how far), +44 level, +116 place, +128
 *  speed, +140 where he looks, +148 a move plays, +156 he takes the face-off, +168 he passes, +172 a pass comes to him,
 *  +180 he checks, +184 he can't take the puck, +264 his circle for bumping. The puck (+92): +8 dead, +16 who scored, +36
 *  place, +48 speed, +60 who has it, +64 since when, +68 face-off, +76 how often who pressed. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_kid.h"
#include "game/object.h"

/* tuning (Kyle can change these after playtesting) */
#define M580_SCALE 0.8f      /* 196 high, a hero 150 */
#define M580_SPEED 0.96f     /* 1 = a hero */
#define M580_KID_SPEED 0.86f
#define M580_COM_SPEED 0.88f
#define M580_SHOT 66.0f      /* a hero's shot 66.7 */
#define M580_KID_SHOT 52.0f
#define M580_PASS 36.0f
#define M580_CHECK 27.0f     /* a hero's check 25 */
#define M580_CHECK_WAIT 55   /* frames from one check to the next */
#define M580_TIME 3600       /* 60 seconds */
#define M580_MASH 5          /* presses that win the face-off, as for a hero */

/* how they skate: degrees */
#define M580_LEAN 13.0f      /* forward at full speed */
#define M580_BANK 15.0f      /* into a turn */
#define M580_SWAY 6.0f       /* left and right with every stride, Bowser */
#define M580_KID_SWAY 11.0f  /* a Kid has no walk, so he shows it with his whole body */

#define M580_MINE 3          /* 0 Bowser, 1 and 2 the Kids who skate */
#define M580_WORK 328

extern int Mp5HuAudFXPlay(int seId);
extern s16 GwPlayerConf[];

static u32 m580S6;
static u32 m580ObjPpc;
static u32 m580WorkPpc;
static s32 m580Shoot[M580_MINE];   /* frames until the puck leaves, 0 = no shot */
static s32 m580Wait[M580_MINE];    /* frames until the next check */
static s32 m580Mash;
static s32 m580Call;
static s32 m580Free;               /* frames since the face-off is over */
static s32 m580Dead;
static s32 m580Won;                /* 1 the heroes, 2 Bowser */
static s32 m580Time;
static s32 m580Mate[4];
static s32 m580Tick[4 + M580_MINE]; /* the computer's: face-off presses, checks */
static f32 m580AimZ[4 + M580_MINE];
static u32 m580Goalie;

static const f32 m580Home[4][2] = { { -260.0f, 0.0f }, { -430.0f, -330.0f }, { -430.0f, 330.0f }, { -640.0f, 0.0f } };
static const f32 m580MyHome[M580_MINE][2] = { { 260.0f, 0.0f }, { 430.0f, -330.0f }, { 430.0f, 330.0f } };

s32 m580_BowserOn(void)
{
    return bpOn(580);
}

s32 m580_BowserTime(s32 frames)
{
    return bpOn(580) ? M580_TIME : frames;
}

/* which place a hero takes this time (0 = the face-off), another one after each goal */
s32 m580_BowserSpot(s32 slot)
{
    return (slot + S32AT(m580S6, 0x50)) & 3;
}

static u32 m580W(s32 i)
{
    return i < 4 ? U32AT(U32AT(m580S6, 0x9C + i * 4), 92) : (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(i - 4) * M580_WORK);
}

static u32 m580O(s32 i)
{
    return i < 4 ? U32AT(m580S6, 0x9C + i * 4) : (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(i - 4) * 96u);
}

static u32 m580Puck(void)
{
    return U32AT(U32AT(m580S6, 0x240), 92);
}

/* who has the puck: 0-3 heroes, 4-6 Bowser and the Kids, 7 the goalie, -1 nobody */
static s32 m580Owner(void)
{
    u32 p = m580Puck(), o = U32AT(p, 60);
    s32 i;

    if (S32AT(p, 8) != 0 || o == 0) {
        return -1;
    }
    for (i = 0; i < 4 + M580_MINE; i++) {
        if (o == m580O(i)) {
            return i;
        }
    }
    return 7;
}

static f32 m580Far(u32 w, f32 x, f32 z)
{
    return bpDist(x - F32AT(w, 116), z - F32AT(w, 124));
}

static f32 m580To(u32 w, f32 x, f32 z)
{
    return bpAngle(x - F32AT(w, 116), z - F32AT(w, 124));
}

static f32 m580Sin(f32 deg)
{
    return (f32)sin(deg * 0.0174533f);
}

static f32 m580Cos(f32 deg)
{
    return (f32)cos(deg * 0.0174533f);
}

/* ---- the heroes: four in one team ---- */

/* 7818: the friend a hero works with. He keeps him while he passes. */
u32 m580_BowserMate(u32 obj)
{
    u32 w = U32AT(obj, 92), p = m580Puck(), m;
    s32 me = S32AT(w, 0) & 3, own = m580Owner(), i, best = -1;
    f32 v, low = 1000000.0f;

    if (S32AT(w, 168) != 0 && m580Mate[me] != me) {
        return m580O(m580Mate[me]);
    }
    for (i = 0; i < 4; i++) {
        if (i == me || m580O(i) == 0 || U32AT(m580O(i), 92) == 0) {
            continue;
        }
        m = m580W(i);
        if (own == me) {
            /* the one he looks at, rather a close one */
            v = bpDiff(m580To(w, F32AT(m, 116), F32AT(m, 124)), F32AT(w, 140));
            v = (v < 0.0f ? -v : v) * 6.0f + m580Far(w, F32AT(m, 116), F32AT(m, 124)) * 0.3f;
        }
        else {
            v = own == i ? 0.0f : m580Far(m, F32AT(p, 36), F32AT(p, 44));
        }
        if (v < low) {
            low = v;
            best = i;
        }
    }
    if (best < 0) {
        best = (me + 1) & 3;
    }
    m580Mate[me] = best;
    return m580O(best);
}

/* 4488: may a hero take the puck from the one who has it? Not from a friend, and not in the first moment. */
s32 m580_BowserTake(u32 owner)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (owner == m580O(i)) {
            return 0;
        }
    }
    return S32AT(m580Puck(), 64) > 24;
}

/* 7E48: the player of a team who is nearest (or farthest) in that direction; the goalie looks for his friends with it */
u32 m580_BowserFind(s32 team, u32 notWho, u32 pos, s32 near, f64 rot, f64 half, f64 dist)
{
    s32 i, from = team == 0 ? 0 : 4, to = team == 0 ? 4 : 4 + M580_MINE;
    u32 w, best = 0;
    f32 x, z, d, a, low = 1000000.0f;

    for (i = from; i < to; i++) {
        if (m580O(i) == notWho || m580O(i) == 0) {
            continue;
        }
        w = m580W(i);
        x = F32AT(w, 116) - F32AT(pos, 0);
        z = F32AT(w, 124) - F32AT(pos, 8);
        d = bpDist(x, z);
        a = bpDiff(bpAngle(x, z), (f32)rot);
        a = a < 0.0f ? -a : a;
        if (d > (f32)dist || (half < 180.0 && a > (f32)half)) {
            continue;
        }
        if ((near ? d : -d) < low) {
            low = near ? d : -d;
            best = m580O(i);
        }
    }
    return best;
}

/* 89A8: how a hero comes in. The original has only two on each side. -1 = the original (goalies), 1 = he still moves */
s32 m580_BowserIntro(s32 slot, u32 pos, u32 rot)
{
    f32 t;

    if (slot >= 4) {
        return -1;
    }
    t = bpClamp(1.0f - (m580Time - slot * 6) / 100.0f, 0.0f, 1.0f);
    F32AT(pos, 0) = m580Home[slot][0] - 420.0f * t * t;
    F32AT(pos, 4) = 0.0f;
    F32AT(pos, 8) = m580Home[slot][1];
    F32AT(rot, 0) = 90.0f;
    return t > 0.0f;
}

/* ---- the computer ---- */

static s32 m580Mine(s32 i)
{
    return i >= 4;
}

/* the computer hero who guards the goal, -1 = a human does it (or there is no computer hero) */
static s32 m580Guard(void)
{
    s32 i, best = -1;
    u32 w;
    f32 d, low = 1000000.0f;

    for (i = 0; i < 4; i++) {
        w = m580W(i);
        d = m580Far(w, -900.0f, 0.0f);
        if (S32AT(w, 40) == 0) {
            if (d < 260.0f) {
                return -1;
            }
        }
        else if (d < low) {
            low = d;
            best = i;
        }
    }
    return best;
}

/* fills in the buttons and the stick of a computer skater, as if he had a controller */
static void m580Think(s32 me)
{
    u32 w = m580W(me), p = m580Puck(), e, m;
    s32 mine = m580Mine(me), own, team, i, from, to, lvl = S32AT(w, 44) & 3, guard, chase, act = -1;
    f32 s = mine ? -1.0f : 1.0f, px = F32AT(p, 36), pz = F32AT(p, 44), x, z, d, a, low, go = 1.0f;

    S32AT(w, 152) = 0;
    if (S32AT(p, 8) != 0) {
        return;
    }
    if (m580Tick[me] > 0) {
        m580Tick[me]--;
    }
    if (S32AT(p, 68) != 0) {
        if (S32AT(w, 156) != 0 && m580Tick[me] == 0) {
            S32AT(w, 24) |= PAD_BUTTON_A;
            S32AT(w, 28) |= PAD_BUTTON_A;
            m580Tick[me] = 10 - lvl + frandmod(7 - lvl);
        }
        return;
    }
    own = m580Owner();
    team = own < 0 ? -1 : (own >= 4);
    from = mine ? 4 : 0;
    to = mine ? 4 + M580_MINE : 4;
    x = F32AT(w, 116);
    z = F32AT(w, 124);

    if (own == me) {
        /* to the goal, around who is in the way */
        d = m580Far(w, s * 1040.0f, m580AimZ[me]);
        a = m580To(w, s * 1040.0f, m580AimZ[me]);
        if (x * s > 930.0f) {
            a = m580To(w, s * 600.0f, 0.0f);
        }
        else if (d < 640.0f + lvl * 40.0f && bpDiff(a, F32AT(w, 140)) < 9.0f && bpDiff(a, F32AT(w, 140)) > -9.0f) {
            act = PAD_BUTTON_B;
        }
        else {
            for (i = mine ? 0 : 4; i < (mine ? 4 : 4 + M580_MINE); i++) {
                e = m580W(i);
                low = bpDiff(m580To(w, F32AT(e, 116), F32AT(e, 124)), a);
                if (m580Far(w, F32AT(e, 116), F32AT(e, 124)) < 330.0f && low > -45.0f && low < 45.0f) {
                    a += low > 0.0f ? -45.0f : 45.0f;
                    if (frandmod(100) < (u32)(3 + lvl * 2)) {
                        act = PAD_BUTTON_A;
                    }
                    break;
                }
            }
        }
        if (S32AT(w, 16) == 2 && !mine) {
            a = m580To(w, s * 1040.0f, m580AimZ[me]);
            go = 0.4f;
        }
    }
    else {
        m580AimZ[me] = (f32)frandmod(170) - 85.0f;
        guard = mine ? -1 : m580Guard();
        chase = -1;
        low = 1000000.0f;
        for (i = from; i < to; i++) {
            m = m580W(i);
            if (i == guard || S32AT(m, 40) == 0) {
                continue;
            }
            d = m580Far(m, px, pz);
            if (d < low) {
                low = d;
                chase = i;
            }
        }
        d = m580Far(w, px, pz);
        if (me == guard) {
            /* between the puck and the goal; out only when it is close */
            if (d < 330.0f && px < -560.0f && team != 0) {
                x = px;
                z = pz;
            }
            else {
                x = -890.0f;
                z = bpClamp(pz * 0.4f, -130.0f, 130.0f);
            }
        }
        else if (S32AT(w, 172) != 0) {
            x = px;
            z = pz;
        }
        else if (team == mine) {
            /* a friend has it: be free in front of him */
            x = bpClamp(px + s * (150.0f + 120.0f * (me & 1)), -780.0f, 780.0f);
            z = (me & 1) ? 330.0f : -330.0f;
        }
        else if (me == chase && own != 7) {
            x = px + F32AT(p, 48) * 9.0f;
            z = pz + F32AT(p, 56) * 9.0f;
            a = bpDiff(m580To(w, px, pz), F32AT(w, 140));
            if (team >= 0 && d < 300.0f && a > -25.0f && a < 25.0f && m580Tick[me] == 0) {
                act = PAD_BUTTON_B;
                m580Tick[me] = 150 - lvl * 20 + frandmod(40);
            }
        }
        else {
            /* on the way from the puck to the own goal */
            x = px + (-s * 900.0f - px) * 0.45f;
            z = pz * 0.6f + ((me & 1) ? 170.0f : -170.0f);
        }
        /* not through the net */
        if ((px > 1000.0f || px < -1000.0f) && x == px && F32AT(w, 124) > -260.0f && F32AT(w, 124) < 260.0f
            && F32AT(w, 116) * px > 0.0f && (F32AT(w, 116) > 780.0f || F32AT(w, 116) < -780.0f)) {
            x = px > 0.0f ? 800.0f : -800.0f;
            z = F32AT(w, 124) > 0.0f ? 420.0f : -420.0f;
        }
        d = m580Far(w, x, z);
        a = m580To(w, x, z);
        go = d < 45.0f ? 0.0f : (d < 170.0f && own != -1 ? 0.5f : 1.0f);
        if (go == 0.0f && !mine) {
            /* he waits: turned to the puck */
            F32AT(w, 140) += bpDiff(m580To(w, px, pz), F32AT(w, 140)) * 0.15f;
        }
    }
    F32AT(w, 32) = a;
    F32AT(w, 36) = go * (mine ? 1.0f : 0.79f + lvl * 0.07f);
    if (act >= 0) {
        S32AT(w, 24) |= act;
        S32AT(w, 28) |= act;
    }
}

/* 5B94: a computer hero */
void m580_BowserHeroThink(u32 obj)
{
    m580Think(S32AT(U32AT(obj, 92), 0) & 3);
}

/* ---- Bowser and the Kids ---- */

/* the puck leaves n in that direction */
static void m580Hit(s32 n, f32 deg, f32 speed, f32 up)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), p = m580Puck();

    F32AT(p, 48) = speed * m580Sin(deg);
    F32AT(p, 52) = up;
    F32AT(p, 56) = speed * m580Cos(deg);
    U32AT(p, 60) = 0;
    S32AT(p, 64) = 0;
    S32AT(w, 184) = 14;
    Mp5HuAudFXPlay(2402);
}

/* a pass from n to the friend k, to where he will be */
static void m580PassTo(s32 n, s32 k)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), m = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(k) * M580_WORK);
    f32 t = m580Far(w, F32AT(m, 116), F32AT(m, 124)) / M580_PASS, a;

    a = m580To(w, F32AT(m, 116) + F32AT(m, 128) * t, F32AT(m, 124) + F32AT(m, 136) * t);
    F32AT(w, 140) = a;
    m580Hit(n, a, M580_PASS, 0.0f);
    S32AT(m, 172) = 90;
    if (n == 0) {
        pbAct(BPM_PUNCH, 30, 14.0f, 1.5f);
    }
    else {
        pkAct(n - 1, PKM_THROW, 40, 20.0f, 2.0f);
    }
}

/* he loses the puck and can't take it for a moment */
static void m580Lose(s32 n, s32 frames)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), p = m580Puck();

    if (U32AT(p, 60) == (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(n) * 96u)) {
        U32AT(p, 60) = 0;
        S32AT(p, 64) = 0;
    }
    S32AT(w, 184) = frames;
    m580Shoot[n] = 0;
}

/* somebody bumped into n (called by the game): r3 = his circle, r4 = the other one's */
u32 m580_BowserBump(u32 me, u32 other)
{
    s32 n = S32AT(me, 12);

    if (n >= 0 && n < M580_MINE && (U32AT(other, 0) & 4) && S32AT(other, 8) == 0 && S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 188) == 0) {
        m580Lose(n, 30);
        S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 188) = 50; /* not again at once */
        if (n == 0) {
            pbAct(BPM_HIT, 36, 0.0f, 1.0f);
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
    }
    return 1;
}

typedef struct {
    s32 used;
    s32 push;   /* frames he still strides; 0 = he glides */
    f32 x, z;   /* where he was */
    f32 rot;
    f32 v;
    f32 turn;
    f32 step;   /* where in the stride he is */
    f32 pitch;
    f32 roll;
} M580SKATER;

static M580SKATER m580Skt[M580_MINE + 1]; /* the last one is the goalie */

/* Leans a skater the way he moves. Only the model's own matrix is turned (about his feet), so every move he has can play
 * under it. act: 1 = he checks or shoots, -1 = he was hit, 2 = he only shuffles sideways (the goalie). Returns his speed. */
static f32 m580Tilt(s32 k, s16 mdl, f32 x, f32 z, f32 rot, s32 act)
{
    M580SKATER *s = &m580Skt[k];
    f32 vx, vz, v, turn, go, side, pitch, roll, sway;
    Mtx a, b;

    if (!s->used) {
        s->used = 1;
        s->x = x;
        s->z = z;
        s->rot = rot;
    }
    vx = x - s->x;
    vz = z - s->z;
    turn = bpClamp(bpDiff(rot, s->rot), -12.0f, 12.0f);
    s->x = x;
    s->z = z;
    s->rot = rot;
    v = bpDist(vx, vz);
    if (v > 60.0f) {
        /* he was put somewhere else */
        v = vx = vz = 0.0f;
    }
    /* he loses speed when nobody pushes, so then he glides */
    if (v > 1.5f && v > s->v * 0.992f) {
        s->push = 14;
    }
    else if (s->push > 0) {
        s->push--;
    }
    s->v = v;
    s->turn += (turn - s->turn) * 0.2f;
    go = vx * m580Sin(rot) + vz * m580Cos(rot);
    side = vx * m580Cos(rot) - vz * m580Sin(rot);

    s->step += 4.0f + v * 0.35f;
    if (s->step >= 360.0f) {
        s->step -= 360.0f;
    }
    sway = (k == 0 ? M580_SWAY : M580_KID_SWAY) * bpClamp(v / 8.0f, 0.0f, 1.0f);
    if (s->push == 0) {
        sway *= 0.25f;
    }
    pitch = bpClamp(go * (M580_LEAN / 14.0f), -M580_LEAN * 0.6f, M580_LEAN);
    /* the top goes to the inside of the turn */
    roll = -bpClamp(s->turn * bpClamp(v / 10.0f, 0.0f, 1.0f) * 4.0f, -M580_BANK, M580_BANK);
    if (act == 1) {
        pitch += 7.0f;
    }
    else if (act == -1) {
        pitch = -12.0f;
    }
    else if (act == 2) {
        pitch = 4.0f;
        roll = -bpClamp(side * 3.0f, -M580_BANK, M580_BANK);
        sway = 0.0f;
    }
    s->pitch += (pitch - s->pitch) * 0.12f;
    s->roll += (roll - s->roll) * 0.14f;
    if (mdl >= 0) {
        PSMTXRotRad(a, 'x', s->pitch * 0.0174533f);
        PSMTXRotRad(b, 'z', (s->roll + sway * m580Sin(s->step)) * 0.0174533f);
        PSMTXConcat(b, a, Hu3DData[mdl].mtx);
    }
    return v;
}

static void m580Place(s32 n)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
    s32 act = S32AT(w, 180) > 0 || m580Shoot[n] > 0 ? 1 : (S32AT(w, 188) > 25 ? -1 : 0);
    f32 v;

    F32AT(w, 304) = F32AT(w, 116);
    F32AT(w, 308) = F32AT(w, 120);
    F32AT(w, 312) = F32AT(w, 124);
    if (n == 0) {
        pb.pos.x = F32AT(w, 116);
        pb.pos.y = 0.0f;
        pb.pos.z = F32AT(w, 124);
        pb.rot = F32AT(w, 140);
        v = m580Tilt(0, pb.mdl, pb.pos.x, pb.pos.z, pb.rot, act);
        if (pb.once == 0 && m580Won == 0) {
            /* long slow strides; without a push he stands on his skates and glides */
            if (m580Skt[0].push > 0) {
                pbMotSet(BPM_WALK, 1, 0.0f, 0.8f);
                if (pb.mdl >= 0 && pb.now == BPM_WALK) {
                    Hu3DMotionSpeedSet(pb.mdl, 0.55f + bpClamp(v, 0.0f, 16.0f) * 0.03f);
                }
            }
            else {
                pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
            }
        }
        pbPut();
    }
    else {
        pk[n - 1].pos.x = F32AT(w, 116);
        pk[n - 1].pos.y = 0.0f;
        pk[n - 1].pos.z = F32AT(w, 124);
        pk[n - 1].rot = F32AT(w, 140);
        m580Tilt(n, pk[n - 1].mdl, pk[n - 1].pos.x, pk[n - 1].pos.z, pk[n - 1].rot, act);
        pkPut(n - 1, 0);
    }
}

/* after the game has moved everybody who bumped: r3 = the object */
u32 m580_BowserSettle(u32 obj)
{
    u32 cam = U32AT(U32AT(m580S6, 0x44), 92), w = U32AT(obj, 92);
    s32 n = (s32)((obj - (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(0) * 96u)) / 96u);

    if (n < 0 || n >= M580_MINE) {
        return 0;
    }
    m580Place(n);
    if (n == 0 && S32AT(cam, 12) < 8) {
        /* the camera keeps him in view, as the heroes */
        U32AT(cam, 16 + S32AT(cam, 12) * 12) = U32AT(w, 116);
        U32AT(cam, 20 + S32AT(cam, 12) * 12) = U32AT(w, 120);
        U32AT(cam, 24 + S32AT(cam, 12) * 12) = U32AT(w, 124);
        S32AT(cam, 12)++;
    }
    return 0;
}

/* glides to a place by himself; 1 = he is there */
static s32 m580Walk(s32 n, f32 x, f32 z, f32 rot)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
    f32 dx = x - F32AT(w, 116), dz = z - F32AT(w, 124), d = bpDist(dx, dz), v;

    v = d * 0.06f > 13.0f ? 13.0f : d * 0.06f;
    if (d > 1.0f) {
        F32AT(w, 128) += (dx / d * v - F32AT(w, 128)) * 0.2f;
        F32AT(w, 136) += (dz / d * v - F32AT(w, 136)) * 0.2f;
    }
    else {
        F32AT(w, 128) = F32AT(w, 136) = 0.0f;
    }
    F32AT(w, 140) += bpDiff(d > 90.0f ? bpAngle(dx, dz) : rot, F32AT(w, 140)) * 0.15f;
    return d < 12.0f;
}

/* a skater of Bowser's team while the puck is in the game: the same rules as a hero's */
static void m580Skate(s32 n)
{
    u32 w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), p = m580Puck(), me = (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(n) * 96u), o;
    s32 down = S32AT(w, 24), k, best, have;
    f32 mag = F32AT(w, 36), f, a, d, low, reach = n == 0 ? 150.0f : 115.0f;
    f32 speed = n == 0 ? (bp.com ? M580_COM_SPEED : M580_SPEED) : M580_KID_SPEED;

    have = S32AT(p, 8) == 0 && U32AT(p, 60) == me;
    if (S32AT(w, 152) != 0 && !have) {
        /* a hero took it from him */
        if (U32AT(p, 60) != 0) {
            S32AT(w, 184) = 30;
        }
        m580Shoot[n] = 0;
    }
    if (have) {
        speed *= 0.72f;
    }
    if (S32AT(w, 180) > 0) {
        S32AT(w, 180)--;
        S32AT(w, 264) |= 4;
        F32AT(w, 128) *= 0.93f;
        F32AT(w, 136) *= 0.93f;
    }
    else {
        S32AT(w, 264) &= ~4;
        if (mag > 0.05f && m580Shoot[n] == 0) {
            F32AT(w, 140) += bpDiff(F32AT(w, 32), F32AT(w, 140)) * 0.25f;
            f = mag * speed * 16.6667f;
            F32AT(w, 128) += (f * m580Sin(F32AT(w, 32)) - F32AT(w, 128)) * 0.035f;
            F32AT(w, 136) += (f * m580Cos(F32AT(w, 32)) - F32AT(w, 136)) * 0.035f;
        }
        else {
            F32AT(w, 128) *= 0.985f;
            F32AT(w, 136) *= 0.985f;
        }
    }

    /* take it */
    o = U32AT(p, 60);
    if (!have && S32AT(p, 8) == 0 && S32AT(w, 184) == 0) {
        best = 1;
        for (k = 0; k < M580_MINE; k++) {
            if (o == (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(k) * 96u)) {
                best = 0;
            }
        }
        if (o == m580Goalie || (o != 0 && S32AT(p, 64) <= 24)) {
            best = 0;
        }
        a = bpDiff(m580To(w, F32AT(p, 36), F32AT(p, 44)), F32AT(w, 140));
        d = m580Far(w, F32AT(p, 36), F32AT(p, 44));
        if (best && d < reach + 15.0f && F32AT(p, 40) < 130.0f && (S32AT(w, 172) != 0 ? 130.0f : 50.0f) > (a < 0.0f ? -a : a)) {
            for (k = 0; k < 4; k++) {
                if (o == m580O(k)) {
                    S32AT(m580W(k), 184) = 30;
                }
            }
            U32AT(p, 60) = me;
            S32AT(p, 64) = 0;
            S32AT(w, 172) = 0;
            have = 1;
        }
    }

    if (have) {
        if (m580Shoot[n] > 0) {
            if (--m580Shoot[n] == 0) {
                m580Hit(n, F32AT(w, 140), n == 0 ? M580_SHOT : M580_KID_SHOT, n == 0 ? 20.0f : 12.0f);
                have = 0;
            }
        }
        else if (down & PAD_BUTTON_B) {
            if (n == 0) {
                m580Shoot[0] = 12;
                pbAct(BPM_PUNCH, 44, 8.0f, 1.4f);
                HuAudFXPlay(BOWSER_SE_GRUNT);
            }
            else {
                m580Shoot[n] = 22;
                pkAct(n - 1, PKM_THROW, 50, 10.0f, 1.8f);
            }
        }
        else if ((down & PAD_BUTTON_A) || (n != 0 && m580Call > 0)) {
            best = 0;
            if (n == 0) {
                low = 1000000.0f;
                for (k = 1; k < M580_MINE; k++) {
                    a = bpDiff(m580To(w, F32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(k) * M580_WORK), 116), F32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(k) * M580_WORK), 124)), F32AT(w, 140));
                    a = a < 0.0f ? -a : a;
                    if (a < low) {
                        low = a;
                        best = k;
                    }
                }
            }
            else if (m580Call == 0) {
                best = n == 1 ? 2 : 1;
            }
            m580Call = 0;
            m580PassTo(n, best);
            have = 0;
        }
    }
    else if ((down & PAD_BUTTON_B) && m580Wait[n] == 0) {
        m580Wait[n] = n == 0 ? M580_CHECK_WAIT : 120;
        S32AT(w, 180) = 18;
        f = n == 0 ? M580_CHECK : 22.0f;
        F32AT(w, 128) = f * m580Sin(F32AT(w, 140));
        F32AT(w, 136) = f * m580Cos(F32AT(w, 140));
        if (n == 0) {
            pbAct(BPM_PUNCH, 40, 12.0f, 1.5f);
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
        else {
            pkAct(n - 1, PKM_THROW, 40, 20.0f, 2.0f);
        }
    }
    if (have) {
        /* it stays in front of him */
        d = m580Far(w, F32AT(p, 36), F32AT(p, 44));
        if (d > reach + 110.0f) {
            m580Lose(n, 10);
            have = 0;
        }
        else {
            F32AT(p, 36) += (F32AT(w, 116) + reach * m580Sin(F32AT(w, 140)) - F32AT(p, 36)) * 0.3f;
            F32AT(p, 40) += -F32AT(p, 40) * 0.3f;
            F32AT(p, 44) += (F32AT(w, 124) + reach * m580Cos(F32AT(w, 140)) - F32AT(p, 44)) * 0.3f;
            F32AT(p, 48) = F32AT(p, 52) = F32AT(p, 56) = 0.0f;
        }
    }
    S32AT(w, 264) = have ? (S32AT(w, 264) | 0x10) : (S32AT(w, 264) & ~0x10);
    S32AT(w, 152) = have;
}

/* the third Kid stands where the Shy Guy with the goalie's stick would be */
static void m580GoalieFrame(void)
{
    u32 w;
    s32 state;
    static s32 last;

    if (m580Goalie == 0) {
        return;
    }
    w = U32AT(m580Goalie, 92);
    Hu3DModelAttrSet(S16AT(U32AT(m580Goalie, 64), 0), HU3D_ATTR_DISPOFF);
    if (S16AT(U32AT(m580Goalie, 64), 2) >= 0) {
        Hu3DModelAttrSet(S16AT(U32AT(m580Goalie, 64), 2), HU3D_ATTR_DISPOFF);
    }
    state = S32AT(w, 24);
    if (state == 4 && last != 4) {
        pkAct(2, PKM_THROW, 50, 20.0f, 2.0f);
    }
    last = state;
    pk[2].pos.x = F32AT(w, 40);
    pk[2].pos.y = 0.0f;
    pk[2].pos.z = F32AT(w, 48);
    pk[2].rot = F32AT(w, 68);
    m580Tilt(M580_MINE, pk[2].mdl, pk[2].pos.x, pk[2].pos.z, pk[2].rot, 2);
    pkPut(2, 0);
}

/* 9F44: a goalie is made. 1 = the heroes have none: he is not to be seen and does nothing */
s32 m580_BowserGoalie(u32 obj, s32 team)
{
    if (!bpOn(580)) {
        return 0;
    }
    if (team == 0) {
        Hu3DModelAttrSet(S16AT(U32AT(obj, 64), 0), HU3D_ATTR_DISPOFF);
        if (S16AT(U32AT(obj, 64), 2) >= 0) {
            Hu3DModelAttrSet(S16AT(U32AT(obj, 64), 2), HU3D_ATTR_DISPOFF);
        }
        return 1;
    }
    m580Goalie = obj;
    return 0;
}

u32 m580_BowserNothing(void)
{
    return 0;
}

static void m580Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 n;
    u32 w;
    f32 x, z, s, c;

    if (m580S6 == 0) {
        return;
    }
    bdBegin(mtx, 0);
    for (n = 0; n <= M580_MINE; n++) {
        if (n < M580_MINE) {
            w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
            x = F32AT(w, 116);
            z = F32AT(w, 124);
            s = m580Sin(F32AT(w, 140));
            c = m580Cos(F32AT(w, 140));
        }
        else {
            if (m580Goalie == 0) {
                break;
            }
            x = pk[2].pos.x;
            z = pk[2].pos.z;
            s = m580Sin(pk[2].rot);
            c = m580Cos(pk[2].rot);
        }
        if (n == 0) {
            /* Bowser's ring, and the way he shoots */
            bdColor(255, 90, 20, 230);
            bdRing(x, 3.0f, z, 92.0f, 106.0f);
            bdDisc(x + s * 128.0f, 3.0f, z + c * 128.0f, 11.0f, 0.0f);
            bdDisc(x + s * 156.0f, 3.0f, z + c * 156.0f, 7.0f, 0.0f);
        }
        else {
            /* a Kid's ring and his stick on the ice */
            bdColor(255, 170, 40, 220);
            bdRing(x, 3.0f, z, 58.0f, 68.0f);
            bdColor(150, 95, 45, 255);
            bdRect(x + s * 72.0f + c * 8.0f, 9.0f, z + c * 72.0f - s * 8.0f, 5.0f, 42.0f, bpAngle(s, c));
            bdColor(35, 35, 40, 255);
            bdRect(x + s * 114.0f - c * 8.0f, 10.0f, z + c * 114.0f + s * 8.0f, 22.0f, 6.0f, bpAngle(s, c));
        }
    }
}

/* once a frame, before the game looks who bumps into whom */
static void m580Frame(OMOBJ *obj)
{
    u32 w, p = m580Puck();
    s32 n, i, seq = MgSeqModeGet(), own;
    f32 t, d;

    m580Time++;
    bpPad();
    for (n = 0; n < M580_MINE; n++) {
        w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
        S32AT(w, 24) = S32AT(w, 28) = 0;
        F32AT(w, 32) = F32AT(w, 36) = 0.0f;
        S32AT(w, 156) = n == 0;
        for (i = 172; i <= 188; i += 4) {
            if (i != 176 && i != 180 && S32AT(w, i) > 0) {
                S32AT(w, i)--;
            }
        }
        if (m580Wait[n] > 0) {
            m580Wait[n]--;
        }
    }
    if (m580Call > 0) {
        m580Call--;
    }
    if (m580Won != 0 || seq >= BP_SEQ_FINISH) {
        for (n = 0; n < M580_MINE; n++) {
            S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 264) &= ~(0x10 | 4);
            m580Walk(n, n == 0 ? 0.0f : (n == 1 ? -210.0f : 210.0f), n == 0 ? -330.0f : -300.0f, 0.0f);
        }
    }
    else if (m580Time < 130) {
        /* they glide in from the right */
        t = bpClamp(1.0f - (m580Time - 12) / 100.0f, 0.0f, 1.0f);
        for (n = 0; n < M580_MINE; n++) {
            w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
            F32AT(w, 116) = m580MyHome[n][0] + 420.0f * t * t;
            F32AT(w, 124) = m580MyHome[n][1];
            F32AT(w, 140) = 270.0f;
        }
    }
    else if (S32AT(p, 8) != 0 || (seq < BP_SEQ_MAIN && S32AT(p, 68) == 0)) {
        /* a goal, or the puck is not there yet: back to their places, Bowser to the face-off */
        if (!m580Dead) {
            m580Dead = 1;
            if (seq == BP_SEQ_MAIN && S32AT(p, 16) == 1) {
                pbAct(BPM_LAUGH, 110, 0.0f, 1.0f);
                pkAct(0, PKM_CHEER, 100, 0.0f, 1.0f);
                pkAct(1, PKM_CHEER, 100, 0.0f, 1.0f);
                HuAudFXPlay(BOWSER_SE_LAUGH);
            }
            else if (seq == BP_SEQ_MAIN) {
                HuAudFXPlay(BOWSER_SE_UPSET);
            }
        }
        m580Mash = m580Free = m580Call = 0;
        for (n = 0; n < M580_MINE; n++) {
            m580Shoot[n] = 0;
            S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 152) = 0;
            S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 180) = 0;
            S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK), 264) &= ~(0x10 | 4);
            m580Walk(n, n == 0 ? 160.0f : m580MyHome[n][0], m580MyHome[n][1], 270.0f);
        }
    }
    else if (S32AT(p, 68) != 0) {
        /* face-off */
        m580Dead = 0;
        for (n = 0; n < M580_MINE; n++) {
            m580Walk(n, n == 0 ? 160.0f : m580MyHome[n][0], m580MyHome[n][1], 270.0f);
        }
        if (bp.com) {
            m580Think(4);
        }
        else {
            S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(0) * M580_WORK), 24) = bp.down;
        }
        if (S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(0) * M580_WORK), 24) & PAD_BUTTON_A) {
            pbAct(BPM_PUNCH, 12, 20.0f, 1.5f);
            if (++m580Mash >= M580_MASH) {
                S32AT(p, 68) = 0;
                U32AT(p, 60) = (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(0) * 96u);
                S32AT(p, 64) = 0;
                S32AT((PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(0) * M580_WORK), 152) = 1;
            }
        }
    }
    else {
        m580Dead = 0;
        m580Free++;
        own = m580Owner();
        for (n = 0; n < M580_MINE; n++) {
            w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
            if (m580Free < 12) {
                /* the heroes can't move yet either */
                m580Skate(n);
                continue;
            }
            if (n == 0 && !bp.com) {
                S32AT(w, 24) = bp.down;
                S32AT(w, 28) = bp.btn;
                d = bpDist(bp.sx, bp.sz);
                F32AT(w, 32) = d > 0.01f ? bpAngle(bp.sx, bp.sz) : F32AT(w, 140);
                F32AT(w, 36) = d > 1.0f ? 1.0f : d;
                if ((bp.down & PAD_BUTTON_A) && own != 4) {
                    m580Call = 30;
                }
            }
            else {
                m580Think(4 + n);
                if (n == 0 && own != 4) {
                    S32AT(w, 24) &= ~PAD_BUTTON_A;
                }
            }
            m580Skate(n);
        }
    }
    for (n = 0; n < M580_MINE; n++) {
        w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
        F32AT(w, 116) += F32AT(w, 128);
        F32AT(w, 124) += F32AT(w, 136);
        F32AT(w, 116) = bpClamp(F32AT(w, 116), -1500.0f, 1500.0f);
        F32AT(w, 124) = bpClamp(F32AT(w, 124), -900.0f, 900.0f);
        F32AT(w, 140) = bpDiff(F32AT(w, 140), 180.0f) + 180.0f;
    }
    m580GoalieFrame();
    if (seq >= BP_SEQ_WINNER && m580Won > 0 && m580Won < 10) {
        if (m580Won == 2) {
            pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
            for (i = 0; i < PK_MAX; i++) {
                pkMotSet(i, PKM_CHEER, 1, 0.0f, 1.0f);
            }
            HuAudFXPlay(BOWSER_SE_LAUGH);
        }
        else {
            pbMotSet(BPM_HIT, 1, 0.0f, 0.5f);
            HuAudFXPlay(BOWSER_SE_UPSET);
        }
        m580Won += 10;
    }
    BowserModeLiveInfo(0, S32AT(U32AT(U32AT(m580S6, 0x250), 92), 48));
    BowserModeLiveInfo(1, S32AT(U32AT(U32AT(m580S6, 0x250), 92), 36));
    own = m580Owner();
    BowserModeLiveInfo(2, own == 4 ? 1 : (own > 4 ? 2 : (own >= 0 ? 3 : 0)));
}

/* 2804: before the players are made. All heroes are on the left. */
static uint32_t m580SettleThunk(RARGS) { return (uint32_t)m580_BowserSettle(a3); }
static uint32_t m580BumpThunk(RARGS) { return (uint32_t)m580_BowserBump(a3, a4); }
void m580_BowserMake(u32 om, u32 s6)
{
    s32 n, i;
    u32 w, listAddr;

    if (!bpOn(580)) {
        return;
    }
    m580S6 = s6;
    memset(PpcMemPtr(PpcBufAddr(&m580ObjPpc, M580_MINE * 96u), M580_MINE * 96u), 0, M580_MINE * 96u);
    memset(PpcMemPtr(PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK), M580_MINE * M580_WORK), 0, M580_MINE * M580_WORK);
    memset(m580Skt, 0, sizeof(m580Skt));
    m580Won = m580Mash = m580Call = m580Free = m580Time = 0;
    m580Dead = 1;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 0;
        m580Mate[i] = i;
    }
    pbCreate(M580_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 5);
        Hu3DModelShadowSet(pb.mdl);
    }
    pkCreate(3, 0.95f, 5, 1);
    pbShow(1);
    for (i = 0; i < PK_MAX; i++) {
        pkShow(i, 1);
    }
    bdCreate(m580Draw, 5, 1);
    listAddr = U32AT(U32AT(s6, 0x258), 92);
    for (n = 0; n < M580_MINE; n++) {
        w = (PpcBufAddr(&m580WorkPpc, M580_MINE * M580_WORK) + (uint32_t)(n) * M580_WORK);
        U32AT((PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(n) * 96u), 92) = w;
        S32AT(w, 0) = 4 + n;
        S32AT(w, 4) = 1;
        S32AT(w, 40) = n == 0 ? 0 : 1;
        S32AT(w, 44) = n == 0 ? 2 : 1;
        F32AT(w, 116) = m580MyHome[n][0] + 420.0f;
        F32AT(w, 124) = m580MyHome[n][1];
        F32AT(w, 140) = 270.0f;
        /* the circle the game looks at for bumping */
        S32AT(w, 264) = 1;
        S32AT(w, 268) = 7;
        S32AT(w, 276) = n;
        U32AT(w, 284) = (PpcBufAddr(&m580ObjPpc, M580_MINE * 96u) + (uint32_t)(n) * 96u);
        U32AT(w, 288) = PpcFnRegister(m580SettleThunk, 0);
        U32AT(w, 292) = PpcFnRegister(m580BumpThunk, 0);
        U32AT(w, 296) = w + 116;
        U32AT(w, 300) = w + 128;
        F32AT(w, 304) = F32AT(w, 116);
        F32AT(w, 312) = F32AT(w, 124);
        F32AT(w, 316) = n == 0 ? 72.0f : 42.0f;
        F32AT(w, 320) = n == 0 ? 0.22f : 0.5f;
        for (i = 0; i < 20; i++) {
            if (U32AT(listAddr, i * 4) == 0) {
                U32AT(listAddr, i * 4) = w + 264u;
                break;
            }
        }
    }
    omAddObjEx(PpcProcToNative(om), 51, 0, 0, -1, m580Frame);
}

/* 574: the time is up. 1 = the heroes win (also when both have as many goals), 0 = Bowser */
s32 m580_BowserResult(s32 heroes, s32 bowser)
{
    m580Won = heroes >= bowser ? 1 : 2;
    return m580Won == 1;
}

#ifdef __cplusplus
}
#endif
