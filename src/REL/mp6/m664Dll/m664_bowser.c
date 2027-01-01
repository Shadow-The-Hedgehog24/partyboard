#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Wrasslin' Rapids (m664), four heroes against Bowser on the raft.
 *
 * The raft, the river, the falling nuts and the train are Mario Party 6's own.
 *  - Bowser walks with the left stick, slower than the heroes. A grabs the hero next to him and lifts him, A again throws
 *    him the way he looks. Not far: he has to carry him to the edge first. After six seconds the hero gets free.
 *  - The heroes are a team: their punches and kicks do nothing to each other. Two hits make Bowser drop the one he
 *    holds. A hit while his hands are empty makes him stumble.
 *  - Bowser wins when all four are off the raft. The heroes win when somebody is still on it at the end.
 *
 * Read from the recompiled code (m664_recomp.c, .bss = s6): +0x18 the computers (44 bytes each: +0 level, +4 1 = plays),
 *  +0xC8 the players (96 bytes each: +0 MGPLAYER, +4 character, +6 model, +8 seven moves (0 stands, 1 dizzy, 3 flies),
 *  +24 the move it put away, +28 0 = fine, 1 / 2 dizzy for 90 frames, -1 flies away, -2 in the water, +32 his rank when he
 *  is out, +36 frames of that), +0x424 the raft's height at the end, +0x8BC how many are left, +0x8C0 frames,
 *  +0x8C4 step of the end (2 = the picture). MGPLAYER: +8 object, +12 what he can do (0x20 can be hit), +16 his move,
 *  +18 what hit him, +40 what he does (3 punches, 4 kicks), +60 actor (+80 place, +104 way, +112 speed up). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_grab.h"

/* tuning (Kyle can change these after playtesting) */
#define M664_SCALE 1.0f
#define M664_WALK 7.5f       /* a hero: up to 12.8 */
#define M664_CARRY 5.5f
#define M664_TURN 9.0f
#define M664_WIDE 65.0f      /* half of him */
#define M664_REACH 175.0f
#define M664_REACH_ANG 75.0f
#define M664_AHEAD 9.5f      /* the throw: about 280 far */
#define M664_UP 4.0f
#define M664_FALL 0.8f
#define M664_HOLD 360        /* longest time in his hands */
#define M664_HITS 2
#define M664_WAIT 40         /* between a throw and the next grab */
#define M664_FREE 100        /* he can't grab the same hero again for so long */
#define M664_STUN 45         /* after they made him drop somebody */
#define M664_SAFE 100        /* nothing can hit him for so long */
#define M664_BETWEEN 16      /* between the two hits */

typedef struct MgPlayer_s MGPLAYER;
extern void Mp6CharMotionShiftSet(s16 charNo, s16 motId, f32 start, f32 end, u32 attr);

static u32 m664S6;
static s32 m664T;
static s32 m664Mode;
static s32 m664Hold = -1;
static s32 m664Lift;
static s32 m664Hits;
static s32 m664Safe;
static s32 m664Stun;
static s32 m664Wait;
static s32 m664Free[4];
static s32 m664Hit[4];       /* frames since a hero began to punch */
static BOWSERPORTFLY m664Fly[4];

#define M664_P(i) (m664S6 + 0xC8 + (i) * 96)
#define M664_M(i) U32AT(M664_P(i), 0)
#define M664_A(i) U32AT(M664_M(i), 60)

s32 m664_BowserOn(void)
{
    return bpOn(664);
}

static s32 m664In(s32 i)
{
    return S32AT(M664_P(i), 28) >= 0 && S32AT(M664_P(i), 32) == 0;
}

/* the top of the raft here, or 0 = the river */
static s32 m664Ground(f32 x, f32 z, f32 *y)
{
    HuVecF a, b;
    u32 poly[16];

    a.x = b.x = x;
    a.z = b.z = z;
    a.y = 420.0f;
    b.y = 10.0f;
    if (!MgActorColMapPolyGet(&a, &b, 0xFFFF, poly)) {
        return 0;
    }
    if (y != NULL) {
        *y = (((const float *)poly)[1]);
    }
    return 1;
}

static void m664Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, near = -1;
    f32 d, turn, best = M664_REACH;

    if (m664Mode != BP_SEQ_MAIN) {
        return;
    }
    bdBegin(mtx, 0);
    if (m664Hold >= 0) {
        bdBar(mtx, pb.pos.x, pb.pos.y + 430.0f * M664_SCALE, pb.pos.z, 130.0f, 15.0f, 1.0f - m664Lift / (f32)M664_HOLD, 255, 150, 40);
        return;
    }
    if (m664Stun > 0 || m664Wait > 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (m664In(i) && m664Free[i] == 0 && m664Fly[i].time == 0) {
            d = bpcFind(F32AT(M664_A(i), 80), F32AT(M664_A(i), 88), &turn);
            if (d < best && turn < M664_REACH_ANG && turn > -M664_REACH_ANG) {
                best = d;
                near = i;
            }
        }
    }
    if (near >= 0) {
        bdColor(255, 70, 20, (m664T & 8) ? 230 : 130);
        bdRing(F32AT(M664_A(near), 80), pb.pos.y + 4.0f, F32AT(M664_A(near), 88), 58.0f, 72.0f);
    }
}

/* 3C0, everything is there */
void m664_BowserMake(u32 s6)
{
    if (!bpOn(664)) {
        return;
    }
    m664S6 = s6;
    pbCreate(M664_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 1);
        Hu3DModelShadowSet(pb.mdl);
    }
    pb.pos.x = 0.0f;
    pb.pos.y = 0.0f;
    pb.pos.z = -170.0f;
    bdCreate(m664Draw, 5, 1);
}

/* 4C0: 1 = the game is over */
s32 m664_BowserOver(void)
{
    s32 i, fly = 0;

    for (i = 0; i < 4; i++) {
        fly |= m664Fly[i].time > 0;
    }
    return S32AT(m664S6, 0x8BC) < 1 || (S32AT(m664S6, 0x8C0) > 4888 && !fly);
}

/* the result: whoever is out has lost, whoever is on the raft gets the coins */
void m664_BowserRank(s32 i)
{
    if (bpOn(664) && !m664In(i)) {
        S32AT(M664_P(i), 32) = 4;
    }
}

s32 m664_BowserCoins(s32 i, s32 old)
{
    if (!bpOn(664)) {
        return old;
    }
    return S32AT(M664_P(i), 32) == 0 ? 10 : 0;
}

/* ---- the heroes the computer plays ---- */
void m664_BowserHeroCom(s32 i)
{
    u32 hero = (uint32_t)(M664_M(i));
    u32 a = M664_A(i);
    f32 x = F32AT(a, 80), z = F32AT(a, 88), dx = pb.pos.x - x, dz = pb.pos.z - z, d = bpDist(dx, dz), gx = 0.0f, gz = 0.0f, r;
    s32 level = S32AT(m664S6, 0x18 + i * 44), btn = 0;

    if (S32AT(M664_P(i), 28) != 0 || S32AT(M664_P(i), 32) != 0 || m664Hold == i || m664Fly[i].time) {
        MgPlayerPadSet(hero, 0, 0, 0, 0);
        return;
    }
    if (m664Hold >= 0 && (m664Lift > 50 - level * 14 || d < 200.0f)) {
        /* help him */
        if (d > 1.0f) {
            gx = dx / d;
            gz = dz / d;
        }
        if (d < 135.0f) {
            gx *= 0.3f;
            gz *= 0.3f;
            if (frandmod(26 - level * 6) == 0) {
                btn = PAD_BUTTON_B;
            }
        }
    }
    else if (d < 270.0f + level * 25.0f && m664Hold < 0) {
        /* away from him, around the middle and not over the edge */
        r = d > 1.0f ? d : 1.0f;
        gx = -dx / r - x / 420.0f + dz / r * ((i & 1) ? 0.5f : -0.5f);
        gz = -dz / r - z / 420.0f - dx / r * ((i & 1) ? 0.5f : -0.5f);
    }
    else if ((m664T + i * 37) % 150 < 45) {
        r = (m664T / 150 * 97 + i * 90) * 0.0174533f;
        gx = 0.5f * (f32)sin(r) - x / 500.0f;
        gz = 0.5f * (f32)cos(r) - z / 500.0f;
    }
    r = bpDist(gx, gz);
    if (r > 1.0f) {
        gx /= r;
        gz /= r;
    }
    if (r > 0.1f && !m664Ground(x + gx * 130.0f, z + gz * 130.0f, NULL)) {
        r = bpDist(x, z);
        if (r > 1.0f) {
            gx = -x / r;
            gz = -z / r;
        }
    }
    r = 44.0f + level * 9.0f;
    MgPlayerPadSet(hero, (int)(gx * r), (int)(-gz * r), btn, 0);
}

/* ---- in his hands ---- */
static void m664Pose(s32 i, HuVecF *pos)
{
    u32 a = M664_A(i);

    F32AT(a, 80) = pos->x;
    F32AT(a, 84) = pos->y + 75.0f;
    F32AT(a, 88) = pos->z;
    F32AT(a, 112) = 0.0f;
    Hu3DModelPosSet(S16AT(M664_P(i), 6), pos->x, pos->y, pos->z);
    Hu3DModelRotSet(S16AT(M664_P(i), 6), 0.0f, F32AT(a, 104), 0.0f);
}

static void m664Grab(s32 i)
{
    u32 p = M664_P(i);

    if (S32AT(p, 28) > 0) {
        /* he was dizzy: the game's own way out of that */
        S16AT(U32AT(U32AT(M664_M(i), 8), 72), 0) = S16AT(p, 24);
        S32AT(p, 28) = 0;
        S16AT(p, 22) = 0;
    }
    MgPlayerModeSet((uint32_t)(M664_M(i)), 0);
    MgPlayerDespawn((uint32_t)(M664_M(i)));
    MgPlayerAttrSet((uint32_t)(M664_M(i)), 1);
    Hu3DModelAttrReset(S16AT(p, 6), HU3D_ATTR_DISPOFF);
    Mp6CharMotionShiftSet(S16AT(p, 4), S16AT(p, 14), 0.0f, 6.0f, HU3D_MOTATTR_LOOP);
    m664Hold = i;
    m664Lift = 0;
    m664Hits = 0;
    pbAct(BPM_PUNCH, 26, 14.0f, 1.5f);
    HuAudFXPlay(BOWSER_SE_GRUNT);
}

/* he stands on the raft again; dizzy = frames before he can walk */
static void m664Down(s32 i, HuVecF *pos, s32 dizzy)
{
    u32 p = M664_P(i), m = M664_M(i), list = U32AT(U32AT(m, 8), 72);

    MgPlayerSpawn((uint32_t)(m), pos);
    Hu3DModelAttrReset(S16AT(p, 6), HU3D_ATTR_DISPOFF);
    F32AT(U32AT(m, 60), 112) = 0.0f;
    S8AT(m, 18) = 0;
    U16AT(m, 16) = 0xFF; /* so that the game sets his move again */
    MgPlayerModeSet((uint32_t)(m), 0);
    S32AT(p, 28) = 2;
    S32AT(p, 36) = 90 - dizzy;
    S16AT(p, 22) = 0;
    S16AT(p, 24) = S16AT(list, 0);
    S16AT(list, 0) = S16AT(p, 10);
    m664Free[i] = M664_FREE;
}

static void m664Drop(void)
{
    HuVecF pos;
    s32 i = m664Hold, k;
    f32 a, y;

    m664Hold = -1;
    m664Wait = M664_WAIT;
    /* beside him, where there is raft */
    for (k = 0; k < 8; k++) {
        a = (pb.rot + k * 45.0f) * 0.0174533f;
        pos.x = pb.pos.x + (M664_WIDE + 60.0f) * (f32)sin(a);
        pos.z = pb.pos.z + (M664_WIDE + 60.0f) * (f32)cos(a);
        if (m664Ground(pos.x * 1.06f, pos.z * 1.06f, &y)) {
            pos.y = y + 5.0f;
            m664Down(i, &pos, 20);
            return;
        }
    }
    pos = pb.pos;
    m664Down(i, &pos, 20);
}

static void m664Flight(s32 i)
{
    BOWSERPORTFLY *fly = &m664Fly[i];
    f32 y;
    u32 p = M664_P(i);

    if (S32AT(p, 28) == -1) {
        fly->time = 0; /* a nut hit him in the air: the game throws him now */
        return;
    }
    bpcFly(fly, M664_FALL);
    F32AT(M664_A(i), 104) += 8.0f;
    m664Pose(i, &fly->pos);
    if (fly->vel.y < 0.0f && S32AT(p, 28) == 0 && m664Ground(fly->pos.x, fly->pos.z, &y) && fly->pos.y <= y && fly->pos.y > y - 60.0f) {
        fly->pos.y = y + 5.0f;
        fly->time = 0;
        m664Down(i, &fly->pos, 45);
        return;
    }
    if (fly->pos.y < -350.0f) {
        fly->time = 0;
        Hu3DModelAttrSet(S16AT(p, 6), HU3D_ATTR_DISPOFF);
    }
}

/* ---- Bowser ---- */
static void m664Hurt(void)
{
    m664Hits++;
    HuAudFXPlay(BOWSER_SE_UPSET);
    if (m664Hold >= 0) {
        if (m664Hits < M664_HITS) {
            m664Safe = M664_BETWEEN;
            return;
        }
        m664Drop();
        m664Stun = M664_STUN;
        m664Safe = M664_SAFE;
    }
    else {
        m664Stun = 24;
        m664Safe = 80;
    }
    pbAct(BPM_HIT, m664Stun, 0.0f, 1.4f);
}

/* the punches and kicks of the heroes */
static void m664Punches(void)
{
    s32 i, mode;
    u32 m, a;
    f32 dx, dz;

    for (i = 0; i < 4; i++) {
        m = M664_M(i);
        a = M664_A(i);
        /* a team: nothing they do hits another hero */
        U32AT(m, 12) &= ~0x20;
        S8AT(m, 18) = 0;
        mode = S32AT(m, 40);
        if ((mode != 3 && mode != 4) || !m664In(i) || i == m664Hold || m664Fly[i].time) {
            m664Hit[i] = 0;
            continue;
        }
        if (m664Hit[i] < 0) {
            continue;
        }
        m664Hit[i]++;
        if (m664Hit[i] < 6 || m664Hit[i] > 18 || m664Safe > 0) {
            continue;
        }
        dx = pb.pos.x - F32AT(a, 80);
        dz = pb.pos.z - F32AT(a, 88);
        if (bpDist(dx, dz) < M664_WIDE + 95.0f && fabsf(bpDiff(bpAngle(dx, dz), F32AT(a, 104))) < 70.0f) {
            m664Hit[i] = -1;
            m664Hurt();
        }
    }
}

static s32 m664Near(f32 reach)
{
    f32 d, turn;
    s32 i, no = -1;

    for (i = 0; i < 4; i++) {
        if (!m664In(i) || m664Free[i] > 0 || m664Fly[i].time || F32AT(M664_A(i), 84) > pb.pos.y + 230.0f) {
            continue;
        }
        d = bpcFind(F32AT(M664_A(i), 80), F32AT(M664_A(i), 88), &turn);
        if (d < reach && (d < M664_WIDE || (turn < M664_REACH_ANG && turn > -M664_REACH_ANG))) {
            reach = d;
            no = i;
        }
    }
    return no;
}

static void m664Com(void)
{
    f32 d, turn, best = 100000.0f, x = pb.pos.x, z = pb.pos.z, a;
    s32 i, to = -1;

    if (m664Hold < 0) {
        for (i = 0; i < 4; i++) {
            if (m664In(i) && m664Free[i] == 0 && m664Fly[i].time == 0) {
                d = bpcFind(F32AT(M664_A(i), 80), F32AT(M664_A(i), 88), &turn);
                if (d < best) {
                    best = d;
                    to = i;
                }
            }
        }
        if (to < 0) {
            return;
        }
        d = best > 1.0f ? best : 1.0f;
        bp.sx = (F32AT(M664_A(to), 80) - x) / d * 0.85f;
        bp.sz = (F32AT(M664_A(to), 88) - z) / d * 0.85f;
        if (best < 150.0f && frandmod(14) == 0) {
            bp.down |= PAD_BUTTON_A;
        }
        return;
    }
    d = bpDist(x, z);
    if (d < 30.0f) {
        a = pb.rot * 0.0174533f;
        bp.sx = (f32)sin(a);
        bp.sz = (f32)cos(a);
        return;
    }
    bp.sx = x / d;
    bp.sz = z / d;
    a = pb.rot * 0.0174533f;
    if (m664Lift > 30 && !m664Ground(x + 190.0f * (f32)sin(a), z + 190.0f * (f32)cos(a), NULL) && frandmod(12) == 0) {
        bp.down |= PAD_BUTTON_A;
    }
}

static void m664Walk(void)
{
    f32 d = bpDist(bp.sx, bp.sz), speed = m664Hold >= 0 ? M664_CARRY : M664_WALK, x, z, r, y;
    s32 i;
    u32 a;

    if (d > 1.0f) {
        bp.sx /= d;
        bp.sz /= d;
        d = 1.0f;
    }
    if (d > 0.1f) {
        pb.rot += bpClamp(bpDiff(bpAngle(bp.sx, bp.sz), pb.rot), -M664_TURN, M664_TURN);
        x = pb.pos.x + bp.sx * speed;
        z = pb.pos.z + bp.sz * speed;
        /* he never falls: along the edge he slides */
        if (m664Ground(x + bp.sx / d * M664_WIDE, z + bp.sz / d * M664_WIDE, NULL)) {
            pb.pos.x = x;
            pb.pos.z = z;
        }
        else if (m664Ground(x + (bp.sx > 0.0f ? M664_WIDE : -M664_WIDE), pb.pos.z, NULL)) {
            pb.pos.x = x;
        }
        else if (m664Ground(pb.pos.x, z + (bp.sz > 0.0f ? M664_WIDE : -M664_WIDE), NULL)) {
            pb.pos.z = z;
        }
        if (pb.once <= 0) {
            pbMotSet(BPM_WALK, 1, 0.0f, 0.9f + d * 0.5f);
        }
    }
    else if (pb.once <= 0) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    /* nobody walks through him, and he pushes nobody into the river */
    for (i = 0; i < 4; i++) {
        if (!m664In(i) || i == m664Hold || m664Fly[i].time) {
            continue;
        }
        a = M664_A(i);
        x = F32AT(a, 80) - pb.pos.x;
        z = F32AT(a, 88) - pb.pos.z;
        d = bpDist(x, z);
        if (d < M664_WIDE + 38.0f && d > 1.0f && F32AT(a, 84) < pb.pos.y + 230.0f) {
            r = bpClamp(M664_WIDE + 38.0f - d, 0.0f, 13.0f) / d;
            x = F32AT(a, 80) + x * r;
            z = F32AT(a, 88) + z * r;
            if (m664Ground(x, z, &y)) {
                F32AT(a, 80) = x;
                F32AT(a, 88) = z;
            }
        }
    }
}

/* 640C, every frame before the actors move */
void m664_BowserFrame(void)
{
    HuVecF pos;
    s32 i, mode, live = 0;
    f32 y;

    if (!bpOn(664) || !m664S6) {
        return;
    }
    m664T++;
    bpPad();
    mode = MgSeqModeGet();
    if (mode != m664Mode) {
        m664Mode = mode;
        if (mode == BP_SEQ_FINISH) {
            HuAudFXPlay(S32AT(m664S6, 0x8BC) < 1 ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
            pbAct(S32AT(m664S6, 0x8BC) < 1 ? BPM_LAUGH : BPM_HIT, 110, 0.0f, 1.0f);
            if (m664Hold >= 0) {
                m664Drop();
            }
        }
    }
    if (mode > BP_SEQ_FINISH && S32AT(m664S6, 0x8C4) >= 2) {
        /* the picture at the end: he is in it when he has won */
        if (S32AT(m664S6, 0x8BC) < 1) {
            pb.pos.x = 0.0f;
            pb.pos.y = 232.0f + F32AT(m664S6, 0x424);
            pb.pos.z = -190.0f;
            pb.rot = 0.0f;
            pbShow(1);
            pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        }
        else {
            pbShow(0);
        }
        pbPut();
        return;
    }
    if (m664Safe > 0) {
        m664Safe--;
    }
    if (m664Stun > 0) {
        m664Stun--;
    }
    if (m664Wait > 0) {
        m664Wait--;
    }
    if (m664Ground(pb.pos.x, pb.pos.z, &y)) {
        pb.pos.y = y;
    }
    if (mode >= BP_SEQ_PREMAIN) {
        m664Punches();
    }
    if (mode == BP_SEQ_MAIN) {
        if (m664Hold >= 0 && (S32AT(M664_P(m664Hold), 28) != 0 || S32AT(M664_P(m664Hold), 32) != 0)) {
            m664Hold = -1; /* a nut took him */
            m664Wait = M664_WAIT;
        }
        if (bp.com) {
            m664Com();
        }
        if (m664Stun == 0) {
            m664Walk();
            if (bp.down & PAD_BUTTON_A) {
                if (m664Hold >= 0) {
                    if (m664Lift >= BPC_LIFT) {
                        bpcHand(m664Lift, &pos);
                        bpcThrow(&m664Fly[m664Hold], &pos, M664_AHEAD, M664_UP);
                        m664Hold = -1;
                        m664Wait = M664_WAIT;
                        pbAct(BPM_PUNCH, 34, 16.0f, 1.3f);
                        HuAudFXPlay(BOWSER_SE_ROAR);
                    }
                }
                else if (m664Wait == 0) {
                    i = m664Near(M664_REACH);
                    if (i >= 0) {
                        m664Grab(i);
                    }
                }
            }
        }
        if (m664Hold >= 0 && ++m664Lift > M664_HOLD) {
            m664Drop();
            m664Stun = M664_STUN;
            pbAct(BPM_HIT, M664_STUN, 0.0f, 1.4f);
        }
    }
    if (m664Hold >= 0) {
        bpcHand(m664Lift, &pos);
        F32AT(M664_A(m664Hold), 104) = pb.rot + 90.0f;
        m664Pose(m664Hold, &pos);
    }
    for (i = 0; i < 4; i++) {
        if (m664Free[i] > 0) {
            m664Free[i]--;
        }
        if (m664Fly[i].time) {
            m664Flight(i);
        }
        if (m664In(i)) {
            live |= 1 << i;
        }
        else if (mode == BP_SEQ_MAIN) {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, live);
    BowserModeLiveInfo(1, m664Hold < 0 ? 0 : 1 + (M664_HOLD - m664Lift) * 99 / M664_HOLD);
    BowserModeLiveInfo(2, m664Hold < 0 ? 0 : M664_HITS - m664Hits);
    pbShow(m664Safe <= M664_BETWEEN || (m664Safe & 4) != 0);
    pbPut();
}

#ifdef __cplusplus
}
#endif
