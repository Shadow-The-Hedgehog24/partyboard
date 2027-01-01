#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Daft Rafts (m609), four heroes against Bowser over the waterfall.
 *
 * The river, the rafts and what rides on them are Mario Party 6's own.
 *  - Bowser floats on a platform over the waterfall. The left stick moves a big target, everybody sees it.
 *  - A throws a Spiny: it lands on the raft under the target and walks to and fro on it for some seconds.
 *  - B spits a fireball: where it lands on a raft it turns into a Podoboo, which hops there until the raft goes over.
 *    Both only float away when they miss a raft. Both need a short time before the next one.
 *  - A hero who touches one is thrown off, the way MP6's own obstacles do it. They can be jumped over.
 *  - In MP6 the safe raft comes when one player is left. Here it comes after 35 seconds, for everybody who is left: they
 *    win when they get on it. Bowser wins when all four are out before that.
 *
 * Read from the recompiled code (m609_recomp.c, .bss = s6): +0x24C the players (304 bytes each: +24 1 = the computer,
 *  +25 level, +27 0 = plays, 1 = on the safe raft, -1 = out, +36 place, +72 the way he is thrown, +76 up, +84 fall,
 *  +109 0 = fine, 1 in the water, 2 thrown away, 4 over the fall, +110 1 = things hit him, +114 the raft under him,
 *  +168 / +172 the computer's buttons), +0x8BC models (164 bytes each: +2 step, +8 -1 = not in use, +14 the raft it belongs
 *  to, +36 place, +108 middle; 32-45 the collision of the rafts, 50 the safe raft), +0x98 1 = over, +0x99 1 = nobody
 *  is left, +0x1BE 1 = send the safe raft, +0x1A0 the river's speed. The rafts tip over at z 100, the fall is at 400. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M609_SCALE 0.95f
#define M609_Y -20.0f        /* where he floats */
#define M609_Z 600.0f
#define M609_SIDE 380.0f     /* how far to the side he goes with the target */
#define M609_AIM 17.0f       /* speed of the target */
#define M609_AIM_X 540.0f
#define M609_AIM_BACK -1050.0f
#define M609_AIM_FRONT 90.0f
#define M609_RING 66.0f
#define M609_SPINY_COOL 80
#define M609_FIRE_COOL 150
#define M609_SPINY_TIME 300
#define M609_SPINY_WALK 2.2f
#define M609_PODO_TIME 480
#define M609_PODO_HOP 72     /* frames of one hop */
#define M609_PODO_HIGH 150.0f
#define M609_NEAR 58.0f      /* it touches a hero */
#define M609_LAST 2100       /* the safe raft starts (35 s); it needs about 15 s more */
#define M609_LATE 600        /* the safe raft waits so long for those who are left */
#define M609_THINGS 7

#define M609_SPINY 1
#define M609_PODO 2

typedef struct {
    s32 kind;    /* 0 = free */
    s32 time;    /* < 0: it is still in the air */
    s32 fly;     /* length of the flight */
    s32 raft;    /* the raft it is on, -1 = the river */
    s32 near[4]; /* a computer hero has already thought about it */
    HuVecF from;
    HuVecF pos;  /* on the raft, or where it will land */
    HuVecF last; /* the raft's place in the last frame */
    f32 walk;    /* how far it is from where it landed */
    f32 dir;
    f32 up;      /* how high it is */
} M609THING;


static u32 m609S6;
static s32 m609T;
static s32 m609Play;         /* the game ran in this frame */
static s32 m609Show;         /* ... so the target is shown */
static s32 m609Time;
static s32 m609Late;
static s32 m609End;
static s32 m609Cool[2];
static f32 m609AimX, m609AimY, m609AimZ = -450.0f;
static s32 m609Prey = -1;
static s32 m609ComWait = 60;
static f32 m609ComX, m609ComZ;
static f32 m609Stand[4];     /* a hero's height over the raft when he stands on it */
static M609THING m609Thing[M609_THINGS];

#define M609_P(i) (m609S6 + 0x24C + (i) * 304)
#define M609_M(n) (m609S6 + 0x8BC + (n) * 164)

s32 m609_BowserOn(void)
{
    return bpOn(609);
}

static s32 m609In(s32 i)
{
    return S8AT(M609_P(i), 27) == 0 && S8AT(M609_P(i), 109) == 0;
}

/* the top of a raft here, 0 = the river */
static s32 m609Ground(f32 x, f32 z, f32 *y)
{
    HuVecF a, b;
    u32 poly[16];

    a.x = b.x = x;
    a.z = b.z = z;
    a.y = 420.0f;
    b.y = -40.0f;
    if (!MgActorColMapPolyGet(&a, &b, 0xFFFF, poly)) {
        return 0;
    }
    *y = (((const float *)poly)[1]);
    return 1;
}

/* the raft that is the nearest to this place */
static s32 m609Raft(f32 x, f32 z)
{
    s32 k, n, best = -1;
    f32 d, near = 100000.0f;

    for (k = 32; k <= 45; k++) {
        n = S16AT(M609_M(k), 14);
        if (n < 46 || n > 79 || S16AT(M609_M(n), 2) != 1) {
            continue;
        }
        d = bpDist(F32AT(M609_M(n), 108) - x, F32AT(M609_M(n), 116) - z);
        if (d < near) {
            near = d;
            best = n;
        }
    }
    return best;
}

/* a corner of something flat that faces the camera */
static void m609Pt(Mtx mtx, HuVecF *p, f32 a, f32 b)
{
    GXPosition3f32(p->x + mtx[0][0] * a + mtx[1][0] * b, p->y + mtx[0][1] * a + mtx[1][1] * b, p->z + mtx[0][2] * a + mtx[1][2] * b);
}

static void m609SpinyDraw(Mtx mtx, HuVecF *p, f32 spin, f32 dir)
{
    s32 i;
    f32 s, c;

    bdColor(250, 245, 225, 255);
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 27);
    for (i = 0; i < 9; i++) {
        s = (f32)sin(spin + i * 0.6981317);
        c = (f32)cos(spin + i * 0.6981317);
        m609Pt(mtx, p, 58.0f * s, 58.0f * c);
        m609Pt(mtx, p, 30.0f * s + 12.0f * c, 30.0f * c - 12.0f * s);
        m609Pt(mtx, p, 30.0f * s - 12.0f * c, 30.0f * c + 12.0f * s);
    }
    GXEnd();
    bdColor(120, 10, 10, 255);
    bdBall(mtx, p->x, p->y, p->z, 39.0f);
    bdColor(220, 35, 25, 255);
    bdBall(mtx, p->x + mtx[2][0], p->y + mtx[2][1], p->z + mtx[2][2], 34.0f);
    bdColor(250, 245, 225, 255);
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, 9);
    for (i = 0; i < 3; i++) {
        HuVecF q;

        q.x = p->x + mtx[2][0] * 3.0f;
        q.y = p->y + mtx[2][1] * 3.0f;
        q.z = p->z + mtx[2][2] * 3.0f;
        s = 17.0f * (f32)sin(spin + i * 2.0943951);
        c = 17.0f * (f32)cos(spin + i * 2.0943951);
        m609Pt(mtx, &q, s, c + 13.0f);
        m609Pt(mtx, &q, s + 7.0f, c - 5.0f);
        m609Pt(mtx, &q, s - 7.0f, c - 5.0f);
    }
    GXEnd();
    if (dir != 0.0f) { /* it walks: its face looks out in front */
        HuVecF q;

        q.x = p->x + mtx[2][0] * 5.0f + dir * 32.0f;
        q.y = p->y + mtx[2][1] * 5.0f - 14.0f;
        q.z = p->z + mtx[2][2] * 5.0f;
        bdColor(250, 200, 70, 255);
        bdBall(mtx, q.x, q.y, q.z, 17.0f);
        bdColor(20, 20, 20, 255);
        bdBall(mtx, q.x + dir * 5.0f + mtx[2][0] * 2.0f, q.y + 5.0f + mtx[2][1] * 2.0f, q.z + mtx[2][2] * 2.0f, 4.5f);
    }
}

static void m609Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, ready, busy;
    f32 r, f;
    HuVecF p;
    M609THING *t;

    if (!m609S6 || m609End) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < M609_THINGS; i++) {
        t = &m609Thing[i];
        if (t->kind == 0) {
            continue;
        }
        if (t->time < 0) { /* where it comes down */
            f = -t->time / (f32)t->fly;
            bdColor(255, 40, 10, 210);
            bdRing(t->pos.x, t->pos.y + 5.0f, t->pos.z, 44.0f, 54.0f);
            bdRing(t->pos.x, t->pos.y + 5.0f, t->pos.z, 54.0f + 90.0f * f, 60.0f + 90.0f * f);
        }
        else {
            bdColor(0, 0, 0, 90);
            bdDisc(t->pos.x + t->walk, t->pos.y + 3.0f, t->pos.z, 38.0f, 0.0f);
        }
        if (t->kind == M609_SPINY) {
            p.x = t->pos.x + t->walk;
            p.y = t->pos.y + 38.0f + t->up;
            p.z = t->pos.z;
            if (t->time < 0) {
                f = 1.0f + t->time / (f32)t->fly;
                p.x = t->from.x + (t->pos.x - t->from.x) * f;
                p.z = t->from.z + (t->pos.z - t->from.z) * f;
                p.y = t->from.y + (t->pos.y + 38.0f - t->from.y) * f + t->up;
            }
            if (t->time > M609_SPINY_TIME - 60 && (t->time & 4)) {
                continue;
            }
            m609SpinyDraw(mtx, &p, t->time < 0 ? m609T * 0.35f : (f32)sin(m609T * 0.3) * 0.12f, t->time < 0 ? 0.0f : t->dir);
        }
    }
    bdBegin(mtx, 1);
    for (i = 0; i < M609_THINGS; i++) {
        t = &m609Thing[i];
        if (t->kind != M609_PODO) {
            continue;
        }
        if (t->time < 0) {
            f = 1.0f + t->time / (f32)t->fly;
            bdFireball(mtx, t->from.x + (t->pos.x - t->from.x) * f, t->from.y + (t->pos.y + 30.0f - t->from.y) * f + t->up,
                t->from.z + (t->pos.z - t->from.z) * f, 38.0f, m609T);
            continue;
        }
        bdFlames(t->pos.x, t->pos.y + 2.0f, t->pos.z, 36.0f, 40.0f, m609T);
        if (t->time > M609_PODO_TIME - 60 && (t->time & 4)) {
            continue;
        }
        bdFireball(mtx, t->pos.x, t->pos.y + 36.0f + t->up, t->pos.z, 36.0f, m609T);
        bdColor(255, 120, 20, 110);
        bdBall(mtx, t->pos.x, t->pos.y + 12.0f + t->up * 0.8f, t->pos.z, 22.0f);
    }
    /* his eyes, so that nobody takes him for a shot */
    bdBegin(mtx, 0);
    for (i = 0; i < M609_THINGS; i++) {
        t = &m609Thing[i];
        if (t->kind == M609_PODO && t->time >= 0) {
            p.x = t->pos.x + mtx[2][0] * 4.0f;
            p.y = t->pos.y + 44.0f + t->up + mtx[2][1] * 4.0f;
            p.z = t->pos.z + mtx[2][2] * 4.0f;
            bdColor(30, 10, 0, 255);
            bdBall(mtx, p.x - 11.0f, p.y, p.z, 7.0f);
            bdBall(mtx, p.x + 11.0f, p.y, p.z, 7.0f);
        }
    }
    if (!m609Show) {
        return;
    }
    /* the target: over everything */
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    ready = m609Cool[0] == 0 || m609Cool[1] == 0;
    busy = m609T & 8;
    bdColor(0, 0, 0, 150);
    bdRing(m609AimX, m609AimY, m609AimZ, M609_RING - 5.0f, M609_RING + 17.0f);
    if (ready) {
        bdColor(255, busy ? 90 : 170, 20, 240);
    }
    else {
        bdColor(170, 170, 180, 200);
    }
    bdRing(m609AimX, m609AimY, m609AimZ, M609_RING, M609_RING + 12.0f);
    r = M609_RING;
    bdRect(m609AimX - r, m609AimY, m609AimZ, 5.0f, 28.0f, 90.0f);
    bdRect(m609AimX + r, m609AimY, m609AimZ, 5.0f, 28.0f, 90.0f);
    bdRect(m609AimX, m609AimY, m609AimZ - r, 5.0f, 28.0f, 0.0f);
    bdRect(m609AimX, m609AimY, m609AimZ + r, 5.0f, 28.0f, 0.0f);
    bdDisc(m609AimX, m609AimY, m609AimZ, 9.0f, 0.0f);
    /* his two shots: red the Spiny (A), orange the fireball (B) */
    f = pb.pos.y + 292.0f * M609_SCALE;
    bdBar(mtx, pb.pos.x, f + 24.0f, pb.pos.z, 110.0f, 13.0f, 1.0f - m609Cool[0] / (f32)M609_SPINY_COOL, 230, 40, 40);
    bdBar(mtx, pb.pos.x, f, pb.pos.z, 110.0f, 13.0f, 1.0f - m609Cool[1] / (f32)M609_FIRE_COOL, 255, 160, 30);
}

/* D1CC, everything is there */
void m609_BowserMake(u32 s6)
{
    if (!bpOn(609)) {
        return;
    }
    m609S6 = s6;
    pbCreate(M609_SCALE, 1, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 7);
        if (pb.plate >= 0) {
            Hu3DModelLayerSet(pb.plate, 7);
        }
    }
    pb.pos.x = 0.0f;
    pb.pos.y = M609_Y - 500.0f;
    pb.pos.z = M609_Z;
    pb.rot = 180.0f;
    bdCreate(m609Draw, 7, 1);
}

/* 4FC0: send the safe raft now? */
s32 m609_BowserLast(void)
{
    return m609Time >= M609_LAST;
}

static void m609Throw(s32 kind)
{
    s32 i;
    f32 d;
    M609THING *t = NULL;

    for (i = 0; i < M609_THINGS; i++) {
        if (m609Thing[i].kind == 0) {
            t = &m609Thing[i];
        }
    }
    if (t == NULL) {
        return;
    }
    memset(t, 0, sizeof(*t));
    t->kind = kind;
    t->from.x = pb.pos.x;
    t->from.y = pb.pos.y + 185.0f * M609_SCALE;
    t->from.z = pb.pos.z - 70.0f;
    t->pos.x = m609AimX;
    t->pos.z = m609AimZ;
    t->raft = -1;
    if (m609Ground(m609AimX, m609AimZ, &t->pos.y)) {
        t->raft = m609Raft(m609AimX, m609AimZ);
    }
    if (t->raft >= 0) {
        t->last.x = F32AT(M609_M(t->raft), 36);
        t->last.y = F32AT(M609_M(t->raft), 40);
        t->last.z = F32AT(M609_M(t->raft), 44);
    }
    else {
        t->pos.y = 0.0f;
    }
    t->dir = m609AimX > 0.0f ? -1.0f : 1.0f;
    d = bpDist(t->pos.x - t->from.x, t->pos.z - t->from.z);
    if (kind == M609_SPINY) {
        t->fly = 30 + (s32)(d / 75.0f);
        m609Cool[0] = M609_SPINY_COOL;
        pbAct(BPM_PUNCH, 34, 16.0f, 1.3f);
        HuAudFXPlay(BOWSER_SE_GRUNT);
    }
    else {
        t->fly = 26 + (s32)(d / 80.0f);
        m609Cool[1] = M609_FIRE_COOL;
        pbAct(BPM_LAUGH, 40, 6.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_ROAR);
    }
    t->time = -t->fly;
}

/* a hero is thrown off, like MP6's own obstacles do it */
static void m609Hit(s32 i, f32 x, f32 z)
{
    u32 p = M609_P(i);
    f32 d = bpDist(x, z);

    if (d < 1.0f) {
        x = i & 1 ? 1.0f : -1.0f;
        z = 0.0f;
        d = 1.0f;
    }
    F32AT(p, 72) = x / d * 20.0f;
    F32AT(p, 76) = 15.0f;
    F32AT(p, 80) = z / d * 20.0f;
    F32AT(p, 84) = 0.0f;
    S8AT(p, 109) = 2;
    HuAudFXPlay(BOWSER_SE_LAUGH);
}

/* how high a hero has jumped */
static f32 m609Jump(s32 i)
{
    u32 p = M609_P(i);
    f32 y;

    if (!m609Ground(F32AT(p, 36), F32AT(p, 44), &y)) {
        return 200.0f; /* over the water: out of reach */
    }
    if (S8AT(p, 114) >= 0) {
        m609Stand[i] = F32AT(p, 40) - y;
        return 0.0f;
    }
    return F32AT(p, 40) - y - m609Stand[i];
}

static void m609ThingRun(M609THING *t)
{
    s32 i, k;
    f32 x, y, z, d, jump;
    u32 p, r;

    /* it goes where its raft goes */
    if (t->raft >= 0) {
        r = M609_M(t->raft);
        x = F32AT(r, 36) - t->last.x;
        y = F32AT(r, 40) - t->last.y;
        z = F32AT(r, 44) - t->last.z;
        if (S16AT(r, 2) != 1 || S16AT(r, 8) == -1 || z < -5.0f || z > 60.0f) {
            t->kind = 0; /* the raft goes over the fall */
            return;
        }
        t->pos.x += x;
        t->pos.y += y;
        t->pos.z += z;
        t->last.x += x;
        t->last.y += y;
        t->last.z += z;
    }
    else {
        t->pos.z += F32AT(m609S6, 0x1A0);
    }
    t->time++;
    if (t->time < 0) {
        k = -t->time;
        t->up = 4.0f * (t->kind == M609_SPINY ? 260.0f : 110.0f) * k * (t->fly - k) / (f32)(t->fly * t->fly);
    }
    else if (t->raft < 0) {
        t->kind = 0; /* into the river */
        return;
    }
    else if (t->kind == M609_SPINY) {
        t->up = 5.0f * (f32)sin(t->time * 0.5);
        x = t->walk + t->dir * M609_SPINY_WALK;
        /* it turns round at the edge */
        if (m609Ground(t->pos.x + x + t->dir * 34.0f, t->pos.z, &y) && y > t->pos.y - 30.0f && y < t->pos.y + 60.0f) {
            t->walk = x;
        }
        else {
            t->dir = -t->dir;
        }
        if (t->time > M609_SPINY_TIME) {
            t->kind = 0;
            return;
        }
    }
    else {
        k = t->time % M609_PODO_HOP;
        t->up = k < 14 ? 0.0f : M609_PODO_HIGH * (f32)sin((k - 14) * 3.1415927 / (M609_PODO_HOP - 14));
        if (t->time > M609_PODO_TIME) {
            t->kind = 0;
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        p = M609_P(i);
        if (!m609In(i) || S8AT(p, 110) == 0) {
            continue;
        }
        x = F32AT(p, 36) - t->pos.x - t->walk;
        z = F32AT(p, 44) - t->pos.z;
        d = bpDist(x, z);
        if (d > 200.0f) {
            t->near[i] = 0;
            continue;
        }
        jump = m609Jump(i);
        if (t->time >= 0 && d < M609_NEAR && jump < t->up + 52.0f && jump + 120.0f > t->up) {
            m609Hit(i, x, z);
            continue;
        }
        /* the computer heroes jump over it, the better ones more often */
        if (S8AT(p, 24) && t->near[i] == 0 && jump < 5.0f && ((t->time >= 0 && d < 118.0f && t->up < 70.0f) || (t->time > -12 && t->time < 0 && d < 80.0f))) {
            t->near[i] = 1;
            if ((s32)frandmod(100) < 45 + S8AT(p, 25) * 15) {
                S32AT(p, 168) |= PAD_BUTTON_A;
                S32AT(p, 172) |= PAD_BUTTON_A;
            }
        }
    }
}

/* the computer: after one of the heroes, sometimes a little beside him */
static void m609Com(void)
{
    s32 i, n = 0;
    f32 x, z, d;
    u32 p;

    if (m609Prey < 0 || !m609In(m609Prey)) {
        m609Prey = -1;
        for (i = 0; i < 4; i++) {
            if (m609In(i) && frandmod(++n) == 0) {
                m609Prey = i;
            }
        }
        if (m609Prey < 0) {
            return;
        }
        m609ComX = (f32)((s32)frandmod(161) - 80);
        m609ComZ = (f32)((s32)frandmod(161) - 80);
    }
    p = M609_P(m609Prey);
    x = F32AT(p, 36) + m609ComX - m609AimX;
    z = F32AT(p, 44) + m609ComZ - m609AimZ;
    d = bpDist(x, z);
    if (d > 1.0f) {
        n = d > 60.0f ? 1 : 0;
        bp.sx = x / d * (n ? 0.7f : 0.3f);
        bp.sz = z / d * (n ? 0.7f : 0.3f);
    }
    if (m609ComWait > 0) {
        m609ComWait--;
    }
    else if (d < 45.0f) {
        if (m609Cool[1] == 0 && frandmod(3) == 0) {
            bp.down = PAD_BUTTON_B;
        }
        else if (m609Cool[0] == 0) {
            bp.down = PAD_BUTTON_A;
        }
        else {
            return;
        }
        m609Prey = -1;
        m609ComWait = 50 + frandmod(60);
    }
}

/* 4EB0, every frame of the game, before the heroes move */
void m609_BowserPlay(void)
{
    s32 i, live = 0;
    f32 y;

    if (!bpOn(609) || !m609S6) {
        return;
    }
    m609Play = 1;
    m609Time++;
    bpPad();
    if (bp.com) {
        m609Com();
    }
    for (i = 0; i < 2; i++) {
        if (m609Cool[i] > 0) {
            m609Cool[i]--;
        }
    }
    m609AimX = bpClamp(m609AimX + bp.sx * M609_AIM, -M609_AIM_X, M609_AIM_X);
    m609AimZ = bpClamp(m609AimZ + bp.sz * M609_AIM * 1.2f, M609_AIM_BACK, M609_AIM_FRONT);
    y = 0.0f;
    m609Ground(m609AimX, m609AimZ, &y);
    m609AimY = y + 6.0f;
    if ((bp.down & PAD_BUTTON_A) && m609Cool[0] == 0) {
        m609Throw(M609_SPINY);
    }
    else if ((bp.down & PAD_BUTTON_B) && m609Cool[1] == 0) {
        m609Throw(M609_PODO);
    }
    for (i = 0; i < M609_THINGS; i++) {
        if (m609Thing[i].kind) {
            m609ThingRun(&m609Thing[i]);
        }
    }
    /* the safe raft is there and the river stands still: it doesn't wait for ever */
    if (S8AT(m609S6, 0x1BE) && F32AT(m609S6, 0x1A0) == 0.0f && ++m609Late > M609_LATE) {
        for (i = 0; i < 4; i++) {
            if (m609In(i)) {
                S8AT(M609_P(i), 109) = 1;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (S8AT(M609_P(i), 27) < 0 || S8AT(M609_P(i), 109) != 0) {
            BowserModeHeroOut(i);
        }
        else {
            live |= 1 << i;
        }
    }
    BowserModeLiveInfo(0, live);
    BowserModeLiveInfo(1, 100 - m609Cool[0] * 100 / M609_SPINY_COOL);
    BowserModeLiveInfo(2, 100 - m609Cool[1] * 100 / M609_FIRE_COOL);
}

/* 2780, every frame of the whole overlay: Bowser himself */
void m609_BowserFrame(void)
{
    s32 won;

    if (!bpOn(609) || !m609S6) {
        return;
    }
    m609T++;
    if (S8AT(m609S6, 0x98)) {
        won = S8AT(m609S6, 0x99);
        if (!m609End) {
            m609End = 1;
            HuAudFXPlay(won ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
            if (won) {
                pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
                pb.once = 0;
            }
            else {
                pbAct(BPM_HIT, 200, 0.0f, 1.0f);
            }
        }
        if (won) {
            pb.rot += bpClamp(bpDiff(0.0f, pb.rot), -8.0f, 8.0f); /* he laughs at everybody */
        }
        else if (pb.pos.y > M609_Y - 700.0f) {
            pb.pos.y -= 9.0f; /* he sinks out of the winners' picture */
            if (pb.pos.y <= M609_Y - 700.0f) {
                pbShow(0);
            }
        }
    }
    else {
        pb.pos.y += bpClamp(M609_Y + 7.0f * (f32)sin(m609T * 0.05) - pb.pos.y, -9.0f, 9.0f);
        pb.pos.x += bpClamp((m609AimX * (M609_SIDE / M609_AIM_X) - pb.pos.x) * 0.06f, -7.0f, 7.0f);
        pb.rot += bpClamp(bpDiff(bpAngle(m609AimX - pb.pos.x, m609AimZ - pb.pos.z), pb.rot), -6.0f, 6.0f);
    }
    m609Show = m609Play;
    m609Play = 0;
    pbPut();
}

#ifdef __cplusplus
}
#endif
