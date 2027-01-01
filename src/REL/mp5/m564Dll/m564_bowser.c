#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Dodge Bomb (m564), four heroes against Bowser in the square.
 *
 * Bowser walks with the left stick, bigger and a bit slower than the heroes. A lifts a Bob-omb that is in front of him,
 * A again throws it. He has no fire breath.
 *  - One explosion takes a hero out. Bowser stands five, and nothing can hit him for a moment after each one.
 *  - What a hero throws hurts only Bowser. What Bowser throws hurts only the heroes. A Bob-omb that explodes by itself
 *    hurts everybody near it, also Bowser when he holds it for too long.
 *  - Bowser wins when all four heroes are out within 60 seconds. The heroes win when time runs out or he has had five.
 *
 * Grab, carry and throw are the bpc functions below, written so that Wrasslin' Rapids can use them too.
 *
 * Read from the recompiled code (m564_recomp.c, .bss = s6): +0x24 the step of the game (2 = it runs), +0x100 the four
 *  players (+16 place, +44 MGPLAYER; MGPLAYER +40 mode 3 = out, +60 actor), +0x1E8 the 15 Bob-ombs: +0 actor, +26 who
 *  holds or threw it, +28 way it looks, +32 state (1 comes, 2 walks, 3 stands, 4 / 5 a hero lifts / holds it, 6 thrown,
 *  7 explodes, 8 does nothing), +34 fuse, +38 frames since the explosion, +44 frames in the air, +52 where it exploded,
 *  +64 place. Actor +80 place, +104 rotation, +112 speed up. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M564_SCALE 1.1f
#define M564_SPEED 7.0f     /* a hero walks about 8.3 */
#define M564_TURN 9.0f      /* degrees a frame */
#define M564_HITS 5
#define M564_SAFE_TIME 90   /* frames nothing can hit him after a hit */
#define M564_STUN_TIME 30   /* of these he can't move */
#define M564_REACH 190.0f   /* how far away he can lift one */
#define M564_REACH_ANG 60.0f
#define M564_THROW_UP 400.0f /* a hero's is 789, but Bowser throws from higher up */
#define M564_WAIT 20        /* frames between a throw and the next grab */
#define M564_AREA 445.0f    /* from the middle */
#define M564_WIDE 80.0f     /* half of him */

#define M564_BOMBS 15

extern s32 Mp5HuAudFXPlay(s32 seId);
extern void MgActorPosSet(u32 actor, HuVecF *pos);
extern void MgActorColMaskSet(u32 actor, u32 mask);

static u32 m564S6;
static s32 m564Hits;
static s32 m564Safe;
static s32 m564Stun;
static s32 m564Wait;
static s32 m564Hold = -1;
static s32 m564Lift;
static s32 m564End;
static s32 m564Think;
static s8 m564From[M564_BOMBS]; /* 0 nobody, 1 a hero threw it, 2 Bowser */

#define M564_B(i) U32AT(m564S6, 0x1E8 + (i) * 4)
#define M564_P(i) U32AT(m564S6, 0x100 + (i) * 4)

s32 m564_BowserOn(void)
{
    return bpOn(564);
}

static s32 m564Alive(s32 i)
{
    return S32AT(U32AT(M564_P(i), 44), 40) != 3;
}

/* everything of the game is there */
void m564_BowserMake(u32 s6)
{
    if (!bpOn(564)) {
        return;
    }
    m564S6 = s6;
    m564Hits = M564_HITS;
    m564Hold = -1;
    m564Safe = m564Stun = m564Wait = m564End = 0;
    memset(m564From, 0, sizeof(m564From));
    pbCreate(M564_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 2);
        Hu3DModelShadowSet(pb.mdl);
    }
}

/* the round ends: four heroes out, or Bowser has had enough. out = heroes that are out */
s32 m564_BowserOver(s32 out)
{
    if (!bpOn(564)) {
        return out >= 3;
    }
    return out >= 4 || m564Hits <= 0;
}

/* 1 = this explosion does not hurt the heroes */
s32 m564_BowserSpare(s32 no)
{
    return bpOn(564) && no >= 0 && no < M564_BOMBS && m564From[no] == 1;
}

/* the same for the Bob-omb itself (in the game's own collision call) */
s32 m564_BowserSpareHit(u32 bomb)
{
    return m564_BowserSpare(S16AT(bomb, 16));
}

/* the computer's heroes throw at Bowser */
void m564_BowserAim(u32 player)
{
    if (!bpOn(564)) {
        return;
    }
    F32AT(player, 64) = pb.pos.x;
    F32AT(player, 68) = 0.0f;
    F32AT(player, 72) = pb.pos.z;
}

/* ---- grab, carry, throw ---- */
/* the angle he has to turn to something, and how far away it is */
static f32 bpcFind(f32 x, f32 z, f32 *turn)
{
    f32 dx = x - pb.pos.x, dz = z - pb.pos.z;

    *turn = bpDiff(bpAngle(dx, dz), pb.rot);
    return bpDist(dx, dz);
}

/* where he holds things: from in front of him up to over his head in 12 frames */
static void bpcHand(s32 lift, HuVecF *pos)
{
    f32 t = bpClamp(lift / 12.0f, 0.0f, 1.0f), out = 95.0f * pb.scale * (1.0f - t) + 10.0f, a = pb.rot * 0.017453292f;

    pos->x = pb.pos.x + (f32)sin(a) * out;
    pos->z = pb.pos.z + (f32)cos(a) * out;
    pos->y = pb.pos.y + 250.0f * pb.scale * t;
}

static s32 m564Near(void)
{
    f32 d, turn, best = M564_REACH;
    s32 i, no = -1, st;
    u32 b;

    for (i = 0; i < M564_BOMBS; i++) {
        b = M564_B(i);
        st = S16AT(b, 32);
        if (st < 1 || st > 3) {
            continue;
        }
        d = bpcFind(F32AT(b, 64), F32AT(b, 72), &turn);
        if (d < best && (d < M564_WIDE || (turn < M564_REACH_ANG && turn > -M564_REACH_ANG))) {
            best = d;
            no = i;
        }
    }
    return no;
}

static void m564Grab(s32 no)
{
    u32 b = M564_B(no);

    m564Hold = no;
    m564Lift = 0;
    m564From[no] = 0;
    S16AT(b, 32) = 8; /* the game leaves it alone, the fuse goes on */
    S16AT(b, 26) = -1;
    MgActorColMaskSet(U32AT(b, 0), 0);
    pbAct(BPM_PUNCH, 26, 14.0f, 1.5f);
    Mp5HuAudFXPlay(2260);
}

static void m564Throw(s32 drop)
{
    u32 b = M564_B(m564Hold), a = U32AT(b, 0);

    if (drop) {
        F32AT(a, 112) = 0.0f;
        MgActorColMaskSet(a, 3);
        S16AT(b, 32) = 3;
        S16AT(b, 36) = 999;
    }
    else {
        m564From[m564Hold] = 2;
        S16AT(b, 26) = -1;
        S16AT(b, 32) = 6;
        S16AT(b, 44) = 0;
        S32AT(b, 88) = 0;
        F32AT(b, 28) = 0.0f;
        F32AT(b, 48) = pb.rot;
        F32AT(a, 104) = pb.rot;
        F32AT(a, 112) = M564_THROW_UP;
        MgActorColMaskSet(a, 6);
        pbAct(BPM_PUNCH, 34, 16.0f, 1.3f);
        Mp5HuAudFXPlay(2261);
        HuAudFXPlay(BOWSER_SE_GRUNT);
    }
    m564Hold = -1;
    m564Wait = M564_WAIT;
}

/* the computer's Bowser: the next Bob-omb, then the next hero */
static void m564Com(void)
{
    f32 d, turn, best = 100000.0f, x = 0.0f, z = 0.0f, r;
    s32 i, st, to = -1;
    u32 b;

    m564Think++;
    if (m564Hold < 0) {
        for (i = 0; i < M564_BOMBS; i++) {
            b = M564_B(i);
            st = S16AT(b, 32);
            if (st < 2 || st > 3 || S16AT(b, 34) < 110) {
                continue;
            }
            d = bpcFind(F32AT(b, 64), F32AT(b, 72), &turn);
            if (d < best) {
                best = d;
                to = i;
                x = F32AT(b, 64);
                z = F32AT(b, 72);
            }
        }
        if (to >= 0 && best < 130.0f && m564Think % 12 == 0) {
            bp.down |= PAD_BUTTON_A;
        }
    }
    else {
        for (i = 0; i < 4; i++) {
            if (!m564Alive(i)) {
                continue;
            }
            d = bpcFind(F32AT(M564_P(i), 16), F32AT(M564_P(i), 24), &turn);
            if (d < best) {
                best = d;
                to = i;
                x = F32AT(M564_P(i), 16);
                z = F32AT(M564_P(i), 24);
            }
        }
        if (to >= 0) {
            bpcFind(x, z, &turn);
            if ((best < 420.0f && best > 150.0f && turn < 12.0f && turn > -12.0f && m564Think % 20 == 0)
                || S16AT(M564_B(m564Hold), 34) < 50) {
                bp.down |= PAD_BUTTON_A;
            }
        }
    }
    if (to >= 0) {
        r = bpAngle(x - pb.pos.x, z - pb.pos.z) * 0.017453292f;
        d = best < 100.0f ? 0.3f : 0.85f;
        bp.sx = (f32)sin(r) * d;
        bp.sz = (f32)cos(r) * d;
    }
}

static void m564Move(void)
{
    f32 d = bpDist(bp.sx, bp.sz), turn, r, x, z;
    s32 i;
    u32 a;

    if (d > 1.0f) {
        bp.sx /= d;
        bp.sz /= d;
        d = 1.0f;
    }
    if (d > 0.1f && m564Stun == 0) {
        turn = bpDiff(bpAngle(bp.sx, bp.sz), pb.rot);
        pb.rot += bpClamp(turn, -M564_TURN, M564_TURN);
        pb.pos.x += bp.sx * M564_SPEED;
        pb.pos.z += bp.sz * M564_SPEED;
        if (pb.once <= 0) {
            pbMotSet(BPM_WALK, 1, 0.0f, 0.8f + d * 0.5f);
        }
    }
    else if (pb.once <= 0) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    r = bpDist(pb.pos.x, pb.pos.z);
    if (r > M564_AREA) {
        pb.pos.x *= M564_AREA / r;
        pb.pos.z *= M564_AREA / r;
    }
    /* nobody walks through him */
    for (i = 0; i < 4; i++) {
        if (!m564Alive(i)) {
            continue;
        }
        a = U32AT(U32AT(M564_P(i), 44), 60);
        x = F32AT(a, 80) - pb.pos.x;
        z = F32AT(a, 88) - pb.pos.z;
        d = bpDist(x, z);
        if (d < M564_WIDE + 25.0f && d > 1.0f && F32AT(a, 84) < 150.0f) {
            r = bpClamp(M564_WIDE + 25.0f - d, 0.0f, 9.0f) / d;
            x = F32AT(a, 80) + x * r;
            z = F32AT(a, 88) + z * r;
            if (bpDist(x, z) < 470.0f) {
                F32AT(a, 80) = x;
                F32AT(a, 88) = z;
            }
        }
    }
}

static void m564Hurt(void)
{
    m564Hits--;
    m564Safe = M564_SAFE_TIME;
    m564Stun = M564_STUN_TIME;
    pbAct(BPM_HIT, m564Hits > 0 ? 45 : 120, 0.0f, 1.3f);
    HuAudFXPlay(BOWSER_SE_UPSET);
    if (m564Hold >= 0 && S16AT(M564_B(m564Hold), 32) == 8) {
        m564Throw(1);
    }
}

/* every frame, before the actors move */
void m564_BowserFrame(void)
{
    s32 i, st, play, mode = MgSeqModeGet(), alive = 0;
    HuVecF pos;
    u32 b;

    if (!bpOn(564) || m564S6 == 0) {
        return;
    }
    bpPad();
    play = S32AT(m564S6, 0x24) == 2 && mode == BP_SEQ_MAIN && m564Hits > 0;
    if (m564Safe > 0) {
        m564Safe--;
    }
    if (m564Stun > 0) {
        m564Stun--;
    }
    if (m564Wait > 0) {
        m564Wait--;
    }
    for (i = 0; i < M564_BOMBS; i++) {
        b = M564_B(i);
        st = S16AT(b, 32);
        if (st <= 1) {
            m564From[i] = 0;
        }
        else if (st == 6 && m564From[i] == 0) {
            m564From[i] = 1;
        }
        else if (st == 7 && S16AT(b, 38) <= 20 && m564From[i] != 2 && play && m564Safe == 0) {
            if (bpDist(F32AT(b, 52) - pb.pos.x, F32AT(b, 60) - pb.pos.z) < 70.0f + M564_WIDE && F32AT(b, 56) < 420.0f) {
                m564Hurt();
            }
        }
    }
    if (m564Hold >= 0 && S16AT(M564_B(m564Hold), 32) != 8) {
        m564Hold = -1; /* it exploded in his hands */
    }
    if (play && m564Hits > 0) {
        if (bp.com) {
            m564Com();
        }
        m564Move();
        if ((bp.down & PAD_BUTTON_A) && m564Stun == 0) {
            if (m564Hold >= 0) {
                if (m564Lift >= 12) {
                    m564Throw(0);
                }
            }
            else if (m564Wait == 0) {
                i = m564Near();
                if (i >= 0) {
                    m564Grab(i);
                }
            }
        }
    }
    if (m564Hold >= 0) {
        m564Lift++;
        b = M564_B(m564Hold);
        bpcHand(m564Lift, &pos);
        MgActorPosSet(U32AT(b, 0), &pos);
        F32AT(U32AT(b, 0), 112) = 0.0f;
        F32AT(U32AT(b, 0), 104) = pb.rot;
        F32AT(U32AT(b, 0), 40) = 0.0f;
        if (mode >= BP_SEQ_FINISH) {
            m564Throw(1);
            S16AT(b, 32) = 8;
        }
    }
    for (i = 0; i < 4; i++) {
        if (m564Alive(i)) {
            alive |= 1 << i;
        }
        else if (mode >= BP_SEQ_MAIN) {
            BowserModeHeroOut(i);
        }
    }
    if (mode >= BP_SEQ_FINISH && !m564End) {
        m564End = 1;
        m564Safe = 0;
        if (m564Hits > 0) {
            pbAct(alive ? BPM_HIT : BPM_LAUGH, 110, 0.0f, 1.0f);
            HuAudFXPlay(alive ? BOWSER_SE_UPSET : BOWSER_SE_LAUGH);
        }
    }
    pbShow(m564Safe == 0 || (m564Safe & 4) != 0);
    pbPut();
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, m564Hits > 0 ? m564Hits : 0);
    BowserModeLiveInfo(2, m564Hold >= 0 ? 1 + S16AT(M564_B(m564Hold), 34) * 254 / 600 : 0);
    BowserModeLiveInfo(3, m564Safe * 255 / M564_SAFE_TIME);
}

/* a hero's Bob-omb in the air that touches Bowser explodes: one of them, or 0 */
u32 m564_BowserBoom(void)
{
    s32 i;
    u32 b;

    if (!bpOn(564) || m564S6 == 0) {
        return 0;
    }
    for (i = 0; i < M564_BOMBS; i++) {
        b = M564_B(i);
        if (S16AT(b, 32) == 6 && m564From[i] == 1 && F32AT(b, 68) < 260.0f * M564_SCALE
            && bpDist(F32AT(b, 64) - pb.pos.x, F32AT(b, 72) - pb.pos.z) < M564_WIDE + 30.0f) {
            return b;
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
