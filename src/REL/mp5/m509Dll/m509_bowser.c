#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Mazed & Confused (m509), four heroes against Bowser in the electric maze.
 *
 * The maze, its walls (they change every two seconds) and the star are Mario Party 5's own.
 *  - Bowser is hardly bigger than a hero and a little slower. He hunts them with the left stick. Whom he touches goes
 *    back to his corner. Not through a wall. The walls stun him too, for as long as a hero.
 *  - He can't get close to the star: the red ring keeps him out.
 *  - The camera looks at the whole maze from above and stays there.
 *  - All four heroes have to get to the star in 60 seconds. If one is missing, Bowser wins.
 *
 * Read from the recompiled code (m509_recomp.c, .bss = s6): +0x24 step of the game (2 = it runs), +0x34 the maze, +0x48
 *  the camera, +0xA4 the list of the players. A player: +20 number, +24 character, +28 controller (-1 = the computer), +40
 *  level, +44 where he looks, +60 frames he is shocked, +68 place, +92 the field he thought about, +104 model, +106 1 = at
 *  the star. The maze has 15 x 11 fields of 220; byte 56 + x * 60 + z * 5 has the walls: 0x80 on its left side, 0x40 on its
 *  upper side. Who comes nearer to a wall than 22 is shocked for 60 frames. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M509_TIME 3600       /* 60 seconds */
#define M509_SCALE 0.72f     /* 176 high, a hero is 150 */
#define M509_SPEED 10.0f     /* a hero 11.25 */
#define M509_COM_SPEED 8.6f
#define M509_REACH 112.0f
#define M509_STAR 300.0f     /* he has to stay so far away from it */
#define M509_SHOCK 60
#define M509_SAFE 90         /* frames nobody can catch a hero who was sent back */
#define M509_CAMERA 3560.0f

extern int Mp5HuAudFXPlay(int seId);

static u32 m509S6;
static s32 m509T;
static u32 m509Man[4];
static f32 m509HomeX[4], m509HomeZ[4];
static s32 m509Safe[4];
static s32 m509In[4];        /* > 0: he is at the star, frames since then */
static f32 m509InX[4], m509InZ[4];
static s32 m509Puff[4];      /* he was sent back: a ring where it was */
static f32 m509PuffX[4], m509PuffZ[4];
static s32 m509Shock;
static s32 m509Over;         /* 1 the heroes have won, 2 Bowser */
static s32 m509Go = -1;      /* the computer: the field it goes to */
static s32 m509Flee[4];
static f32 m509FleeX[4], m509FleeZ[4];
static f32 m509OutX, m509OutZ;

s32 m509_BowserOn(void)
{
    return bpOn(509);
}

s32 m509_BowserWon(void)
{
    return bpOn(509) && m509Over == 2;
}

s32 m509_BowserTime(void)
{
    return bpOn(509) ? M509_TIME : 2700;
}

/* all four are at the star */
s32 m509_BowserDone(void)
{
    return m509In[0] && m509In[1] && m509In[2] && m509In[3];
}

static s32 m509CellX(f32 x)
{
    return (s32)bpClamp((x + 1650.0f) / 220.0f, 0.0f, 14.0f);
}

static s32 m509CellZ(f32 z)
{
    return (s32)bpClamp((z + 1210.0f) / 220.0f, 0.0f, 10.0f);
}

static f32 m509MidX(s32 x)
{
    return -1540.0f + 220.0f * x;
}

static f32 m509MidZ(s32 z)
{
    return -1100.0f + 220.0f * z;
}

/* a wall between this field and the next one (dir 0 right, 1 left, 2 down, 3 up)? */
static s32 m509Wall(s32 x, s32 z, s32 dir)
{
    u32 maze = U32AT(m509S6, 0x34);
    s32 up = dir >= 2;

    if (dir == 0) {
        x++;
    }
    if (dir == 2) {
        z++;
    }
    if (maze == 0) {
        return 0;
    }
    if (x < 0 || z < 0 || x > 15 || z > 11 || (!up && (x < 1 || x > 14)) || (up && (z < 1 || z > 10))) {
        return 1;
    }
    return (U8AT(maze, 56 + x * 60 + z * 5) & (up ? 0x40 : 0x80)) != 0;
}

static s32 m509Near(s32 x, s32 z)
{
    return bpDist(m509MidX(x), m509MidZ(z)) < M509_STAR;
}

static void m509Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 f;

    if (!m509S6 || U32AT(m509S6, 0x24) != 2) {
        return;
    }
    bdBegin(mtx, 0);
    f = bpDist(pb.pos.x, pb.pos.z) < M509_STAR + 180.0f ? 230.0f : 90.0f;
    bdColor(255, 50, 30, (s32)f);
    bdRing(0.0f, 8.0f, 0.0f, M509_STAR - 72.0f, M509_STAR - 60.0f);
    /* him, so that everybody finds him from up here */
    bdColor(255, 90, 20, m509Shock ? 90 : 200);
    bdRing(pb.pos.x, 8.0f, pb.pos.z, 86.0f, 98.0f);
    for (i = 0; i < 4; i++) {
        if (m509Puff[i] > 0) {
            f = m509Puff[i] / 30.0f;
            bdColor(255, 240, 120, (s32)(230.0f * f));
            bdRing(m509PuffX[i], 130.0f, m509PuffZ[i], 130.0f - 90.0f * f, 160.0f - 90.0f * f);
            bdRing(m509HomeX[i], 8.0f, m509HomeZ[i], 60.0f + 60.0f * f, 80.0f + 60.0f * f);
        }
        if (m509In[i]) { /* a light for each who is there */
            bdColor(120, 255, 120, 255);
            bdDisc(-60.0f + 40.0f * i, 220.0f, 115.0f, 15.0f, 0.0f);
        }
    }
}

/* C3E8, everything is there */
void m509_BowserMake(u32 s6)
{
    if (!bpOn(509)) {
        return;
    }
    m509S6 = s6;
    pbCreate(M509_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 3);
    }
    pb.pos.x = 0.0f;
    pb.pos.y = 0.0f;
    pb.pos.z = -1100.0f;
    bdCreate(m509Draw, 5, 1);
}

/* E724: the camera's place (+16) instead of the one that follows the players */
void m509_BowserCamera(u32 cam)
{
    if (bpOn(509)) {
        F32AT(cam, 16) = 0.0f;
        F32AT(cam, 20) = M509_CAMERA;
        F32AT(cam, 24) = 0.0f;
    }
}

/* 101E4 and 102D4: this one is at the star, leave him alone */
s32 m509_BowserParked(u32 p)
{
    return m509S6 && m509Over == 0 && m509In[U32AT(p, 20) & 3];
}

/* 11394: a computer hero runs away from Bowser (1), or goes on to the star (0) */
s32 m509_BowserFlee(u32 p)
{
    static const s8 dx[4] = { 1, -1, 0, 0 };
    static const s8 dz[4] = { 0, 0, 1, -1 };
    s32 i = U32AT(p, 20) & 3, x, z, k, best = -1;
    f32 px = F32AT(p, 68), pz = F32AT(p, 76), d, far = 0.0f;

    if (!m509S6 || m509Over || S32AT(p, 28) >= 0 || S32AT(p, 60) > 0) {
        m509Flee[i] = 0;
        return 0;
    }
    if (m509Flee[i] == 0) {
        d = bpDist(px - pb.pos.x, pz - pb.pos.z);
        if (d > 330.0f + 40.0f * S32AT(p, 40) || m509Shock || m509Safe[i] > 30 || (s32)frandmod(100) > 12 + S32AT(p, 40) * 22) {
            return 0;
        }
        x = m509CellX(px);
        z = m509CellZ(pz);
        for (k = 0; k < 4; k++) {
            if (m509Wall(x, z, k)) {
                continue;
            }
            d = bpDist(m509MidX(x + dx[k]) - pb.pos.x, m509MidZ(z + dz[k]) - pb.pos.z) + frandmod(60);
            if (d > far) {
                far = d;
                best = k;
            }
        }
        if (best < 0 || far < 260.0f) {
            return 0;
        }
        m509Flee[i] = 24;
        m509FleeX[i] = m509MidX(x + dx[best]);
        m509FleeZ[i] = m509MidZ(z + dz[best]);
    }
    m509Flee[i]--;
    px = m509FleeX[i] - px;
    pz = m509FleeZ[i] - pz;
    d = bpDist(px, pz);
    if (d < 20.0f) {
        m509Flee[i] = 0;
        S32AT(p, 92) = -1;
        return 0;
    }
    if (m509Flee[i] == 0) {
        S32AT(p, 92) = -1;
    }
    m509OutX = px / d;
    m509OutZ = pz / d;
    return 1;
}

f64 m509_BowserFleeX(void)
{
    return m509OutX;
}

f64 m509_BowserFleeZ(void)
{
    return -m509OutZ; /* the game's stick: up is 1 */
}

/* the computer: the open way to the nearest hero, field by field */
static void m509Com(void)
{
    static const s8 dx[4] = { 1, -1, 0, 0 };
    static const s8 dz[4] = { 0, 0, 1, -1 };
    static u8 from[15 * 11];
    static u8 list[15 * 11];
    s32 i, k, x, z, nx, nz, head = 0, tail = 0, start, goal = -1;
    f32 d, ex, ez;

    x = m509CellX(pb.pos.x);
    z = m509CellZ(pb.pos.z);
    start = x + z * 15;
    if (m509Go < 0 || m509Go == start || (m509T & 15) == 0) {
        m509Go = start;
        memset(from, 255, sizeof(from));
        from[start] = 9;
        list[tail++] = (u8)start;
        while (head < tail && goal < 0) {
            k = list[head++];
            x = k % 15;
            z = k / 15;
            for (i = 0; i < 4; i++) {
                if (m509Man[i] && !m509In[i] && m509Safe[i] == 0 && m509CellX(F32AT(m509Man[i], 68)) == x && m509CellZ(F32AT(m509Man[i], 76)) == z) {
                    goal = k;
                }
            }
            for (i = 0; i < 4 && goal < 0; i++) {
                nx = x + dx[i];
                nz = z + dz[i];
                if (m509Wall(x, z, i) || from[nx + nz * 15] != 255 || m509Near(nx, nz)) {
                    continue;
                }
                from[nx + nz * 15] = (u8)i;
                list[tail++] = (u8)(nx + nz * 15);
            }
        }
        /* back to the first field of the way */
        while (goal >= 0 && goal != start) {
            m509Go = goal;
            k = from[goal];
            goal -= dx[k] + dz[k] * 15;
        }
    }
    ex = m509MidX(m509Go % 15);
    ez = m509MidZ(m509Go / 15);
    if (m509Go == start) {
        for (i = 0; i < 4; i++) { /* he is in this field */
            if (m509Man[i] && !m509In[i] && m509Safe[i] == 0 && m509CellX(F32AT(m509Man[i], 68)) + m509CellZ(F32AT(m509Man[i], 76)) * 15 == start) {
                ex = F32AT(m509Man[i], 68);
                ez = F32AT(m509Man[i], 76);
            }
        }
        ex = bpClamp(ex, m509MidX(start % 15) - 60.0f, m509MidX(start % 15) + 60.0f);
        ez = bpClamp(ez, m509MidZ(start / 15) - 60.0f, m509MidZ(start / 15) + 60.0f);
    }
    ex -= pb.pos.x;
    ez -= pb.pos.z;
    d = bpDist(ex, ez);
    if (d > 8.0f) {
        bp.sx = ex / d;
        bp.sz = ez / d;
    }
}

/* can he touch this hero, or is there a wall between them? */
static s32 m509Open(f32 px, f32 pz)
{
    s32 x = m509CellX(pb.pos.x), z = m509CellZ(pb.pos.z), hx = m509CellX(px), hz = m509CellZ(pz);

    if (x == hx && z == hz) {
        return 1;
    }
    if (z == hz && (hx == x + 1 || hx == x - 1)) {
        return !m509Wall(x, z, hx > x ? 0 : 1);
    }
    if (x == hx && (hz == z + 1 || hz == z - 1)) {
        return !m509Wall(x, z, hz > z ? 2 : 3);
    }
    return 0;
}

static void m509Move(void)
{
    s32 x = m509CellX(pb.pos.x), z = m509CellZ(pb.pos.z), nx, nz;
    f32 d, v, ox = pb.pos.x, oz = pb.pos.z, fx, fz;

    if (m509Shock > 0) {
        /* back to the middle of the field, as the heroes */
        m509Shock--;
        pb.pos.x += (m509MidX(x) - pb.pos.x) * 0.03f + (f32)((s32)frandmod(9) - 4);
        pb.pos.z += (m509MidZ(z) - pb.pos.z) * 0.03f;
        if (m509Shock == 0) {
            m509Go = -1;
        }
        return;
    }
    d = bpDist(bp.sx, bp.sz);
    if (d > 1.0f) {
        bp.sx /= d;
        bp.sz /= d;
        d = 1.0f;
    }
    if (d > 0.05f) {
        v = bp.com ? M509_COM_SPEED : M509_SPEED;
        pb.pos.x += bp.sx * v;
        pb.pos.z += bp.sz * v;
        pb.rot += bpClamp(bpDiff(bpAngle(bp.sx, bp.sz), pb.rot), -14.0f, 14.0f);
        if (pb.once == 0) {
            pbMotSet(BPM_WALK, 1, 0.0f, 0.6f + d);
        }
    }
    else if (pb.once == 0) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    pb.pos.x = bpClamp(pb.pos.x, -1610.0f, 1610.0f);
    pb.pos.z = bpClamp(pb.pos.z, -1170.0f, 1170.0f);
    d = bpDist(pb.pos.x, pb.pos.z);
    if (d < M509_STAR) {
        if (d < 1.0f) {
            d = 1.0f;
        }
        pb.pos.x *= M509_STAR / d;
        pb.pos.z *= M509_STAR / d;
    }
    /* the walls, as for the heroes */
    nx = m509CellX(pb.pos.x);
    nz = m509CellZ(pb.pos.z);
    fx = (pb.pos.x - m509MidX(nx)) / 220.0f;
    fz = (pb.pos.z - m509MidZ(nz)) / 220.0f;
    if ((fx < -0.4f && nx > 0 && m509Wall(nx, nz, 1)) || (fx > 0.4f && nx < 14 && m509Wall(nx, nz, 0))
        || (fz < -0.4f && nz > 0 && m509Wall(nx, nz, 3)) || (fz > 0.4f && nz < 10 && m509Wall(nx, nz, 2))) {
        if (nx != x || nz != z) {
            pb.pos.x = ox;
            pb.pos.z = oz;
        }
        m509Shock = M509_SHOCK;
        pbAct(BPM_HIT, M509_SHOCK, 0.0f, 1.0f);
        Mp5HuAudFXPlay(1681);
    }
}

static void m509Play(void)
{
    s32 i;
    f32 x, z;
    u32 p;

    bpPad();
    if (bp.com && m509Shock == 0) {
        m509Com();
    }
    m509Move();
    for (i = 0; i < 4; i++) {
        p = m509Man[i];
        if (p == 0) {
            continue;
        }
        if (m509Safe[i] > 0) {
            m509Safe[i]--;
        }
        if (m509Puff[i] > 0) {
            m509Puff[i]--;
        }
        if (m509In[i]) {
            continue;
        }
        x = F32AT(p, 68);
        z = F32AT(p, 76);
        if (U8AT(p, 106)) {
            m509In[i] = 1;
            m509InX[i] = x;
            m509InZ[i] = z;
            Hu3DModelAttrReset(S16AT(p, 104), HU3D_ATTR_DISPOFF);
            Mp5HuAudFXPlay(1679);
            continue;
        }
        if (m509Shock || m509Safe[i] || bpDist(x - pb.pos.x, z - pb.pos.z) > M509_REACH || !m509Open(x, z)) {
            continue;
        }
        pb.rot = bpAngle(x - pb.pos.x, z - pb.pos.z);
        pbAct(BPM_PUNCH, 34, 18.0f, 1.4f);
        HuAudFXPlay(BOWSER_SE_GRUNT);
        m509Puff[i] = 30;
        m509PuffX[i] = x;
        m509PuffZ[i] = z;
        F32AT(p, 68) = m509HomeX[i];
        F32AT(p, 76) = m509HomeZ[i];
        S32AT(p, 60) = 0;
        S32AT(p, 92) = -1;
        m509Safe[i] = M509_SAFE;
        m509Flee[i] = 0;
        m509Go = -1;
    }
    BowserModeLiveInfo(0, (m509In[0] != 0) | (m509In[1] != 0) << 1 | (m509In[2] != 0) << 2 | (m509In[3] != 0) << 3);
}

static void m509Size(u32 p, f32 k)
{
    s16 mdl = S16AT(p, 104);

    if (k < 0.03f) {
        k = 0.03f;
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
    }
    else {
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    }
    Hu3DModelScaleSet(mdl, k, k, k);
}

/* F7E0, every frame, before the players move */
void m509_BowserFrame(void)
{
    s32 i;
    f32 f;
    u32 p;

    if (!bpOn(509) || !m509S6) {
        return;
    }
    m509T++;
    /* the players are a list: sort them by their number once */
    if (m509Man[0] == 0) {
        for (p = U32AT(m509S6, 0xA4); p != 0 && p != m509S6 + 0xA4; p = U32AT(p, 0)) {
            i = U32AT(p, 20) & 3;
            m509Man[i] = p;
            m509HomeX[i] = F32AT(p, 68);
            m509HomeZ[i] = F32AT(p, 76);
        }
    }
    if (U32AT(m509S6, 0x24) == 2) {
        m509Play();
    }
    for (i = 0; i < 4 && m509Over == 0; i++) {
        p = m509Man[i];
        if (p && m509In[i] && m509In[i] <= 26) {
            /* into the star */
            f = m509In[i]++ / 25.0f;
            F32AT(p, 68) = m509InX[i] * (1.0f - f);
            F32AT(p, 76) = m509InZ[i] * (1.0f - f);
            m509Size(p, 1.0f - f);
            Hu3DModelPosSet(S16AT(p, 104), F32AT(p, 68), F32AT(p, 72) + 160.0f * f, F32AT(p, 76));
            Hu3DModelRotSet(S16AT(p, 104), 0.0f, F32AT(p, 44) + 720.0f * f, 0.0f);
        }
    }
    if (m509Over == 2) {
        /* he laughs in the middle of the maze */
        pb.pos.x += bpClamp(-pb.pos.x * 0.08f, -40.0f, 40.0f);
        pb.pos.z += bpClamp((40.0f - pb.pos.z) * 0.08f, -40.0f, 40.0f);
        pb.rot += bpClamp(bpDiff(0.0f, pb.rot), -10.0f, 10.0f);
    }
    pbPut();
}

/* C4E0, the game is over. 1 = the heroes have won */
s32 m509_BowserEnd(void)
{
    s32 i;
    u32 p;

    m509Over = m509_BowserDone() ? 1 : 2;
    for (i = 0; i < 4; i++) {
        p = m509Man[i];
        if (p == 0) {
            continue;
        }
        m509Size(p, 1.0f);
        if (m509Over == 1) { /* side by side for the picture */
            F32AT(p, 68) = -225.0f + 150.0f * i;
            F32AT(p, 76) = 0.0f;
        }
        else {
            if (m509In[i]) {
                F32AT(p, 68) = i & 1 ? 260.0f : -260.0f;
                F32AT(p, 76) = i & 2 ? 130.0f : -130.0f;
            }
            U8AT(p, 106) = 0;
        }
    }
    if (m509Over == 1) {
        pbAct(BPM_HIT, 300, 0.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_UPSET);
        if (bpDist(pb.pos.x, pb.pos.z) < 500.0f) {
            pb.pos.z = -700.0f;
        }
    }
    else {
        pb.once = 0;
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_LAUGH);
    }
    return m509Over == 1;
}

#ifdef __cplusplus
}
#endif
