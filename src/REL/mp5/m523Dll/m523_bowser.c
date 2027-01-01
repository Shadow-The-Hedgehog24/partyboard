#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Beam Team (m523), with the sides flipped.
 *
 * In MP5 three UFOs hunt one player on foot. Here one big UFO with Bowser in it hunts all four heroes for 30 seconds.
 *  - The left stick flies the UFO, A fires the beam straight down. It is wide enough for several heroes. The ring on the
 *    floor shows where it goes; it needs a quarter of a second to get there, and he can't fly while it is on.
 *  - Who is in the beam is lifted up, shrinks and is gone. The game goes on for the others.
 *  - He wins when all four are gone. The heroes win when somebody is left.
 *
 * Read from the recompiled code (m523_recomp.c, .bss = s6): +0x13C the one on foot, +0x140 four players. A player: +2
 *  character, +4 his controller, +6 side, +12 1 = the computer, +16 place, +32 where he looks, +40 what he does (14 to 18
 *  the start, 1 plays, 2 caught), +44 his object (+64 models, +72 moves), +48 0 = on foot, +50 the move now, +52 how
 *  wide, +56 / +57 stick, +60 speed, +72 where he goes at the start, +84 1 = ready for the picture. +0x14 step of the
 *  start (1 they look up, 2 they get scared, 3 they stand), +0x18 step of the game (2 = it is over, 4 = the picture),
 *  +0x1C who has won (0 on foot, 1 the UFO). The floor is a circle of 800 with three things in the way. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/chrman.h"

/* tuning (Kyle can change these after playtesting) */
#define M523_UFO 1.45f       /* the UFO, 1 = MP5's */
#define M523_SCALE 0.72f     /* Bowser */
#define M523_SPEED 21.0f     /* a hero runs 15 */
#define M523_EASE 0.13f      /* how fast he gets there */
#define M523_BEAM 190.0f     /* half of the beam on the floor (MP5: 100) */
#define M523_WARN 15         /* the beam comes down */
#define M523_ON 40           /* it catches */
#define M523_COOL 60         /* frames until the next one */
#define M523_LIFT 480.0f     /* the UFO's belly */
#define M523_RISE 45         /* frames for a hero's way up */

extern s16 GwPlayerConf[]; /* 5 each: character, port, ..., side, computer */
extern void *Mp5DataSelHeapReadNum(s32 dataNum, s32 memNum, HeapID heap);
extern int Mp5HuAudFXPlay(int seId);

static u32 m523S6;
static s16 m523Ufo = -1;
static s32 m523T;
static s32 m523Beam;         /* > 0: frames since A */
static s32 m523Cool;
static s32 m523Caught;       /* a bit for each */
static s32 m523Up[4];
static f32 m523UpX[4], m523UpZ[4];
static s32 m523Back[4];      /* the heroes have won: he comes back out of the UFO */
static HuVecF m523Pos;
static f32 m523VX, m523VZ;
static f32 m523Tilt, m523Roll;
static s32 m523Prey = -1;
static f32 m523Run[4];       /* a computer hero's way */
static s32 m523RunTime[4];
static f32 m523EndPos[3];
static s32 m523Said;

#define M523_P(i) U32AT(m523S6, 0x140 + (i) * 4)

s32 m523_BowserOn(void)
{
    return bpOn(523);
}

s32 m523_BowserOver(void)
{
    return m523Caught == 15;
}

/* A0, before anything is made: nobody is in a UFO of the game's own */
void m523_BowserSides(void)
{
    s32 i;

    if (bpOn(523)) {
        for (i = 0; i < 4; i++) {
            GwPlayerConf[i * 5 + 3] = 0;
        }
    }
}

static void m523Cone(f32 r0, f32 y0, f32 r1, f32 y1)
{
    s32 i;
    f32 s, c;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 50);
    for (i = 0; i <= 24; i++) {
        s = bdSin(i % 24, 24);
        c = bdCos(i % 24, 24);
        GXPosition3f32(m523Pos.x + r0 * s, y0, m523Pos.z + r0 * c);
        GXPosition3f32(m523Pos.x + r1 * s, y1, m523Pos.z + r1 * c);
    }
    GXEnd();
}

static void m523Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k;
    f32 f, y;

    if (!m523S6 || MgSeqModeGet() != BP_SEQ_MAIN) {
        return;
    }
    /* where it goes */
    bdBegin(mtx, 0);
    bdColor(0, 0, 0, 70);
    bdDisc(m523Pos.x, 3.0f, m523Pos.z, M523_BEAM, 0.0f);
    if (m523Beam > 0) {
        bdColor(255, 230, 60, 240);
    }
    else if (m523Cool == 0) {
        bdColor(255, 90, 30, (m523T & 16) ? 230 : 150);
    }
    else {
        bdColor(170, 170, 180, 120);
    }
    bdRing(m523Pos.x, 5.0f, m523Pos.z, M523_BEAM - 12.0f, M523_BEAM);
    if (m523Cool > 0) {
        bdBar(mtx, m523Pos.x, 860.0f, m523Pos.z, 200.0f, 18.0f, 1.0f - m523Cool / (f32)M523_COOL, 255, 220, 60);
    }
    if (m523Beam > 0) {
        bdBegin(mtx, 1);
        f = bpClamp(m523Beam / (f32)M523_WARN, 0.0f, 1.0f);
        y = M523_LIFT * (1.0f - f);
        k = m523Beam < M523_WARN ? 60 : 95 + (s32)(25.0f * (f32)sin(m523T * 0.7));
        bdColor(255, 240, 90, k);
        m523Cone(70.0f, M523_LIFT, 70.0f + (M523_BEAM - 70.0f) * f, y + 4.0f);
        bdColor(255, 255, 220, k);
        m523Cone(40.0f, M523_LIFT, 40.0f + (M523_BEAM * 0.6f - 40.0f) * f, y + 4.0f);
        if (f >= 1.0f) {
            bdColor(255, 240, 120, 90);
            bdDisc(m523Pos.x, 6.0f, m523Pos.z, M523_BEAM, 0.0f);
            /* rings that go up in it */
            bdColor(255, 255, 255, 120);
            for (i = 0; i < 3; i++) {
                f = ((m523T * 2 + i * 33) % 100) / 100.0f;
                bdRing(m523Pos.x, M523_LIFT * f, m523Pos.z, (M523_BEAM + (70.0f - M523_BEAM) * f) * 0.9f, M523_BEAM + (70.0f - M523_BEAM) * f);
            }
        }
    }
}

/* 12C, everything is there */
void m523_BowserMake(u32 s6)
{
    s32 i;
    void *data;

    if (!bpOn(523)) {
        return;
    }
    m523S6 = s6;
    m523Pos.x = 0.0f;
    m523Pos.y = 900.0f;
    m523Pos.z = -1500.0f;
    data = Mp5DataSelHeapReadNum(0x510008, HU_MEMNUM_OVL, HEAP_MODEL); /* the UFO for the big characters */
    if (data != NULL) {
        m523Ufo = Hu3DModelCreate(data);
    }
    if (m523Ufo >= 0) {
        Hu3DModelScaleSet(m523Ufo, M523_UFO, M523_UFO, M523_UFO);
        Hu3DModelLayerSet(m523Ufo, 4);
        Hu3DModelShadowSet(m523Ufo);
        Hu3DModelAttrSet(m523Ufo, HU3D_MOTATTR_LOOP);
    }
    pbCreate(M523_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 4);
    }
    bdCreate(m523Draw, 5, 1);
    /* MP5 has one place for the one on foot: put them side by side */
    for (i = 0; i < 4; i++) {
        F32AT(M523_P(i), 16) = -225.0f + 150.0f * i;
        F32AT(M523_P(i), 24) = -300.0f;
        m523Run[i] = i * 90.0f;
    }
}

/* 54A8: where a hero stands for the picture */
u32 m523_BowserStand(u32 p)
{
    m523EndPos[0] = -225.0f + 150.0f * S16AT(p, 0);
    m523EndPos[1] = 0.0f;
    m523EndPos[2] = 150.0f;
    { static u32 s_; return PpcSyncF32Array(&s_, m523EndPos, 3u); }
}

/* a hero's move out of the game's list */
static void m523Move(u32 p, s32 no)
{
    if (S16AT(p, 50) != no) {
        S16AT(p, 50) = no;
        CharMotionShiftSet(S16AT(p, 2), S16AT(U32AT(U32AT(p, 44), 72), no * 2), 0.0f, 10.0f, HU3D_MOTATTR_LOOP);
    }
}

static void m523Size(u32 p, f32 k)
{
    s16 mdl = S16AT(U32AT(U32AT(p, 44), 64), 0);

    if (k < 0.02f) {
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        k = 0.02f;
    }
    else {
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    }
    Hu3DModelScaleSet(mdl, k, k, k);
}

/* 4CCC, a hero who is caught (what he does = 2) */
void m523_BowserCaught(u32 p)
{
    s32 i = S16AT(p, 0);
    f32 f, k;

    if (m523Back[i] == 0 && S32AT(m523S6, 0x18) == 2 && S32AT(m523S6, 0x1C) == 0) {
        m523Back[i] = 1; /* the heroes have won: the UFO lets him go for the picture */
        S32AT(p, 84) = 0;
        m523Move(p, 2);
    }
    if (m523Back[i]) {
        m523_BowserStand(p);
        f = bpClamp(m523Back[i]++ / 40.0f, 0.0f, 1.0f);
        F32AT(p, 16) = m523EndPos[0];
        F32AT(p, 20) = 500.0f * (1.0f - f * f);
        F32AT(p, 24) = m523EndPos[2];
        F32AT(p, 32) = 0.0f;
        m523Size(p, f);
        if (f >= 1.0f && S32AT(m523S6, 0x18) == 2) {
            S32AT(p, 40) = 1;
        }
        return;
    }
    S32AT(p, 84) = 1;
    if (m523Up[i] <= M523_RISE) {
        f = m523Up[i]++ / (f32)M523_RISE;
        k = f * f;
        F32AT(p, 16) = m523UpX[i] + (m523Pos.x - m523UpX[i]) * f;
        F32AT(p, 20) = (M523_LIFT - 20.0f) * k;
        F32AT(p, 24) = m523UpZ[i] + (m523Pos.z - m523UpZ[i]) * f;
        F32AT(p, 32) += 11.0f;
        m523Size(p, 1.0f - f * f * f);
        if (m523Up[i] > M523_RISE) {
            m523Size(p, 0.0f);
        }
    }
}

/* 4ED4, a computer hero: his stick */
f64 m523_BowserCpu(u32 p)
{
    s32 i = S16AT(p, 0);
    f32 x, z, d, s, c, to, near;

    x = F32AT(p, 16) - m523Pos.x - m523VX * 12.0f;
    z = F32AT(p, 24) - m523Pos.z - m523VZ * 12.0f;
    d = bpDist(x, z);
    near = 330.0f + 40.0f * S16AT(p, 8);
    if (--m523RunTime[i] <= 0) {
        m523RunTime[i] = 14 + frandmod(16) - S16AT(p, 8) * 3;
        if (d < near) {
            to = bpAngle(x, z) + (f32)((s32)frandmod(91) - 45);
        }
        else {
            to = m523Run[i] + (f32)((s32)frandmod(121) - 60);
        }
        /* not against the edge */
        if (bpDist(F32AT(p, 16), F32AT(p, 24)) > 600.0f) {
            c = bpAngle(-F32AT(p, 16), -F32AT(p, 24));
            to = c + bpClamp(bpDiff(to, c), -80.0f, 80.0f);
        }
        m523Run[i] = to;
    }
    if (d > near + 120.0f) {
        s = 0.0f; /* he looks at it from far away */
        c = 0.0f;
    }
    else {
        s = 56.0f * (f32)sin(m523Run[i] * 0.0174533);
        c = 56.0f * (f32)cos(m523Run[i] * 0.0174533);
    }
    S8AT(p, 56) = (s8)s;
    S8AT(p, 57) = (s8)c;
    return s == 0.0f && c == 0.0f ? 0.0 : 56.0;
}

/* the computer: after the hero who is the nearest, a little ahead of him */
static void m523Com(void)
{
    s32 i;
    f32 x, z, d, best = 100000.0f;
    u32 p;

    if (m523Prey < 0 || (m523Caught & (1 << m523Prey)) || frandmod(200) == 0) {
        m523Prey = -1;
        for (i = 0; i < 4; i++) {
            if (!(m523Caught & (1 << i))) {
                d = bpDist(F32AT(M523_P(i), 16) - m523Pos.x, F32AT(M523_P(i), 24) - m523Pos.z) + frandmod(300);
                if (d < best) {
                    best = d;
                    m523Prey = i;
                }
            }
        }
    }
    if (m523Prey < 0) {
        return;
    }
    p = M523_P(m523Prey);
    x = F32AT(p, 16) + F32AT(p, 60) * 14.0f - m523Pos.x;
    z = F32AT(p, 24) + F32AT(p, 68) * 14.0f - m523Pos.z;
    d = bpDist(x, z);
    if (d > 10.0f) {
        bp.sx = x / d * bpClamp(d / 200.0f, 0.2f, 0.8f);
        bp.sz = z / d * bpClamp(d / 200.0f, 0.2f, 0.8f);
    }
    if (d < 90.0f && frandmod(12) == 0) {
        bp.down = PAD_BUTTON_A;
    }
}

static void m523Play(void)
{
    s32 i;
    f32 x, z, d;
    u32 p;

    bpPad();
    if (bp.com) {
        m523Com();
    }
    d = bpDist(bp.sx, bp.sz);
    if (d > 1.0f) {
        bp.sx /= d;
        bp.sz /= d;
    }
    if (m523Cool > 0) {
        m523Cool--;
    }
    if (m523Beam == 0 && m523Cool == 0 && (bp.down & PAD_BUTTON_A)) {
        m523Beam = 1;
        Mp5HuAudFXPlay(1868);
        pbAct(BPM_LAUGH, 60, 6.0f, 1.0f);
    }
    if (m523Beam > 0) {
        bp.sx = bp.sz = 0.0f;
        if (++m523Beam > M523_WARN + M523_ON) {
            m523Beam = 0;
            m523Cool = M523_COOL;
        }
    }
    m523VX += (bp.sx * M523_SPEED - m523VX) * M523_EASE;
    m523VZ += (bp.sz * M523_SPEED - m523VZ) * M523_EASE;
    m523Pos.x += m523VX;
    m523Pos.z += m523VZ;
    d = bpDist(m523Pos.x, m523Pos.z);
    if (d > 760.0f) {
        m523Pos.x *= 760.0f / d;
        m523Pos.z *= 760.0f / d;
    }
    for (i = 0; i < 4 && m523Beam > M523_WARN; i++) {
        p = M523_P(i);
        x = F32AT(p, 16) - m523Pos.x;
        z = F32AT(p, 24) - m523Pos.z;
        if ((m523Caught & (1 << i)) || S32AT(p, 40) != 1 || bpDist(x, z) > M523_BEAM) {
            continue;
        }
        m523Caught |= 1 << i;
        m523Up[i] = 0;
        m523UpX[i] = F32AT(p, 16);
        m523UpZ[i] = F32AT(p, 24);
        S32AT(p, 40) = 2;
        m523Move(p, 5);
        Mp5HuAudFXPlay(1870);
        BowserModeHeroOut(i);
    }
    BowserModeLiveInfo(1, m523Beam ? 0 : 100 - m523Cool * 100 / M523_COOL);
}

/* 8E8, every frame */
void m523_BowserFrame(void)
{
    s32 i, mode;
    f32 y = 0.0f, k;
    HuVecF pos;

    if (!bpOn(523) || !m523S6) {
        return;
    }
    m523T++;
    mode = MgSeqModeGet();
    BowserModeLiveInfo(0, ~m523Caught & 15);
    if (S32AT(m523S6, 0x18) >= 2) {
        /* it is over */
        if (!m523Said) {
            m523Said = 1;
            m523Beam = 0;
            HuAudFXPlay(m523Caught == 15 ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
            if (m523Caught == 15) {
                pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
                pb.once = 0;
            }
            else {
                pbAct(BPM_HIT, 200, 0.0f, 1.0f);
            }
        }
        m523VX = m523VZ = 0.0f;
        if (m523Caught == 15) {
            /* he comes to the camera and laughs */
            m523Pos.x += bpClamp(-m523Pos.x * 0.06f, -18.0f, 18.0f);
            m523Pos.z += bpClamp((100.0f - m523Pos.z) * 0.06f, -18.0f, 18.0f);
            y = -330.0f;
        }
        else {
            m523Pos.z -= 16.0f; /* he flies away */
            y = 500.0f;
        }
        m523Pos.y += bpClamp((y - m523Pos.y) * 0.05f, -9.0f, 9.0f);
    }
    else {
        if (mode == BP_SEQ_MAIN) {
            m523Play();
        }
        else {
            m523Pos.z += bpClamp((-300.0f - m523Pos.z) * 0.05f, -24.0f, 24.0f);
            /* the start: they look up when he is there, then they run apart */
            if (S32AT(m523S6, 0x14) == 0 && m523T == 75) {
                S32AT(m523S6, 0x14) = 1;
                HuAudFXPlay(BOWSER_SE_LAUGH);
                pbAct(BPM_LAUGH, 80, 0.0f, 1.0f);
            }
            if (S32AT(m523S6, 0x14) == 1 && m523T == 160) {
                S32AT(m523S6, 0x14) = 2;
            }
            for (i = 0; i < 4; i++) {
                if (S32AT(M523_P(i), 40) == 17) {
                    F32AT(M523_P(i), 72) = -480.0f + 320.0f * i;
                    F32AT(M523_P(i), 76) = 0.0f;
                    F32AT(M523_P(i), 80) = (i == 0 || i == 3) ? 60.0f : 350.0f;
                }
            }
        }
        m523Pos.y += (12.0f * (f32)sin(m523T * 0.06) - m523Pos.y) * 0.05f;
    }
    m523Tilt += (m523VZ * 0.7f - m523Tilt) * 0.2f;
    m523Roll += (-m523VX * 0.7f - m523Roll) * 0.2f;
    if (m523Ufo >= 0) {
        Hu3DModelPosSet(m523Ufo, m523Pos.x, m523Pos.y, m523Pos.z);
        Hu3DModelRotSet(m523Ufo, m523Tilt, 0.0f, m523Roll);
        /* he sits where MP5's players do */
        Hu3DModelObjPosGet(m523Ufo, (char *)"itemhook_ufo", &pos);
        k = bpDist(pos.x - m523Pos.x, pos.z - m523Pos.z);
        if (m523T < 3 || k > 300.0f) {
            pos.x = m523Pos.x;
            pos.y = m523Pos.y + 500.0f;
            pos.z = m523Pos.z;
        }
        pb.pos = pos;
    }
    pb.rot = 0.0f;
    pbPut();
    if (pb.mdl >= 0) {
        Hu3DModelRotSet(pb.mdl, m523Tilt, 0.0f, m523Roll);
    }
}

#ifdef __cplusplus
}
#endif
