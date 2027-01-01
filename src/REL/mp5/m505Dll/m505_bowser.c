#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Pushy Penguins (m505).
 *
 * Bowser stands at the right edge of the ice, where the penguins come from, all four heroes run in front of them:
 *  - Stick up / down = he walks along the edge.
 *  - A = roar: the penguins in the three rows in front of him bunch up for half a second and then sprint. Nobody is
 *    added, and nobody new walks into those rows for a second after that. Again after 2 seconds.
 *  - B = deep roar: one second later a big penguin slides along his row on its belly, straight and fast. Again after
 *    8 seconds. It is one of the game's eight big ones, so it has to wait when all of them are on the ice.
 *  - The penguins he does not call come as in Mario Party 5. The camera stands a little farther back.
 *  - 30 seconds. He wins when all four are in the water.
 *
 * Read from the recompiled code (m505_recomp.c), w = the game's memory: w + 0x2ED2C the part of the game (1002 rules,
 *  1003 it runs, 1004 over), + 0x2ED20 frames left, + 0x2ED38 the four heroes' objects ([92] = the hero: +36 1 = runs,
 *  2 = in the water, 3 = made it), + 0x9D1C 64 penguins of 2368 bytes: +0 x y z, +12 step x y z, +24 / +32 first x and
 *  z, +36 turn, +40 age (-1 = free), +44 1 = big, +45 random, +46 0 = walks, +48 and +50 clock and speed of its move
 *  (16 = one frame), +54 the big one's model, +55 1 = in a hurry, +2364 how solid. Twelve rows: z = row * 100 - 550.
 *  t = the game's data: t + 0xD0 eight big models (0 = free, else penguin + 10000).
 *  The stage's object: [64] models, a big one is 18 + its number, [72] moves, 1 = a big one walks. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M505_SCALE 1.1f
#define M505_X 860.0f        /* where he stands: a hero gets as far as 700 */
#define M505_ZMAX 450.0f
#define M505_WALK 9.0f
#define M505_ZOOM 4650.0f    /* the camera, 4300 in Mario Party 5 */
#define M505_ROAR 120        /* frames between two roars with A */
#define M505_BUNCH 30        /* frames the rows bunch up */
#define M505_PAUSE 60        /* frames nobody new comes in those rows after that */
#define M505_RUN 12.5f       /* the sprint, about 6.7 is normal */
#define M505_RUNBIG 14.0f    /* and a big one's, about 10 is normal */
#define M505_SLIDE 480       /* frames between two belly slides with B */
#define M505_WARN 60         /* frames from the roar to the big penguin */
#define M505_SLIDES 19.0f    /* how fast it slides */
#define M505_BELLY 85.0f     /* how high its middle is when it lies on its belly */

#define M505_NUM 64
#define M505_BIGS 8

SHARED_SYM extern f32 CZoomM[];

static u32 m505W;
static u32 m505T;
static u32 m505Obj;
static s32 m505Time;
static s32 m505RoarT;        /* frames until he can roar again */
static s32 m505SlideT;
static s32 m505Run;          /* frames since the roar, 0 = none */
static s32 m505Row;          /* its middle row */
static s32 m505Warn;         /* frames until the big one comes, 0 = none asked for */
static s32 m505WarnRow;
static s32 m505Big;          /* the penguin on its belly, -1 = none */
static s32 m505BigT;
static s32 m505End;
static u8 m505Hurry[M505_NUM]; /* it runs because of him */
static s8 m505Side[M505_NUM];  /* which way round him it goes */
static f32 m505Bend[M505_NUM]; /* how far that moved it */
static s32 m505ComT;
static f32 m505ComZ;

static u32 m505Pen(s32 i)
{
    return m505W + 0x9D1C + i * 2368;
}

static s32 m505RowGet(u32 p)
{
    return (s32)((600.0f + F32AT(p, 8)) / 100.0f);
}

/* the heroes who are still on the ice, a bit each */
static s32 m505Alive(void)
{
    s32 i, on = 0;

    for (i = 0; i < 4; i++) {
        if (S32AT(U32AT(U32AT(m505W, 0x2ED38 + i * 4), 92), 36) != 2) {
            on |= 1 << i;
        }
    }
    return on;
}

/* where the big one will come from */
static void m505Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 x, z;
    s32 i;

    if (m505W == 0 || m505Warn <= 0) {
        return;
    }
    z = m505WarnRow * 100.0f - 550.0f;
    bdBegin(mtx, 1);
    for (i = 0; i < 3; i++) {
        bdColor(255, 60, 20, ((m505Warn / 5 + i) % 3) == 0 ? 170 : 70);
        x = 720.0f - i * 70.0f;
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x, 6.0f, z - 80.0f);
        GXPosition3f32(x - 40.0f, 6.0f, z);
        GXPosition3f32(x - 80.0f, 6.0f, z);
        GXPosition3f32(x - 40.0f, 6.0f, z - 80.0f);
        GXEnd();
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x - 40.0f, 6.0f, z);
        GXPosition3f32(x, 6.0f, z + 80.0f);
        GXPosition3f32(x - 40.0f, 6.0f, z + 80.0f);
        GXPosition3f32(x - 80.0f, 6.0f, z);
        GXEnd();
    }
}

/* the end of the stage's setup */
void m505_BowserMake(u32 w, u32 t, u32 obj)
{
    if (!bpOn(505)) {
        return;
    }
    m505W = w;
    m505T = t;
    m505Obj = obj;
    m505Big = -1;
    if (pbCreate(M505_SCALE, 0, 2)) {
        Hu3DModelLayerSet(pb.mdl, 1);
        Hu3DModelShadowSet(pb.mdl);
    }
    pb.pos.x = M505_X;
    pb.pos.y = 0.0f;
    pb.pos.z = 0.0f;
    pb.rot = -90.0f;
    pbPut();
    bdCreate(m505Draw, 1, 2);
}

/* how many heroes may be left when the game ends before its time */
u32 m505_BowserLast(void)
{
    return bpOn(505) ? 0 : 1;
}

/* 1 = no new penguin in this row now */
s32 m505_BowserBlock(s32 row, s32 big)
{
    s32 mid, d;

    if (!bpOn(505) || m505W == 0) {
        return 0;
    }
    if (m505Run > 0) {
        d = row - m505Row;
        if (d >= -1 - big && d <= 1 + big) {
            return 1;
        }
    }
    if (m505Warn > 0 || (m505Big >= 0 && F32AT(m505Pen(m505Big), 0) > 700.0f)) {
        mid = row - m505WarnRow;
        if (mid >= -1 - big && mid <= 1 + big) {
            return 1;
        }
    }
    return 0;
}

/* a big penguin on its belly in his row; 0 = none is free */
static s32 m505Slide(void)
{
    u32 p;
    s32 i, slot;
    s16 mdl;

    for (slot = 0; slot < M505_BIGS && S32AT(m505T, 0xD0 + slot * 4) != 0; slot++) {
    }
    for (i = M505_NUM - 1; i >= 0 && S32AT(m505Pen(i), 40) != -1; i--) {
    }
    if (slot >= M505_BIGS || i < 0) {
        return 0;
    }
    p = m505Pen(i);
    S32AT(p, 40) = 0;
    U8AT(p, 45) = frandmod(256);
    U8AT(p, 44) = 1;
    F32AT(p, 0) = F32AT(p, 24) = 1400.0f;
    F32AT(p, 4) = 0.0f;
    F32AT(p, 8) = F32AT(p, 32) = m505WarnRow * 100.0f - 550.0f;
    F32AT(p, 12) = -M505_SLIDES;
    F32AT(p, 16) = F32AT(p, 20) = 0.0f;
    U8AT(p, 46) = 0;
    S16AT(p, 48) = 256;
    S16AT(p, 50) = 0;
    S8AT(p, 54) = slot;
    U8AT(p, 55) = 1;
    U8AT(p, 2364) = 255;
    S32AT(m505T, 0xD0 + slot * 4) = i + 10000;
    mdl = S16AT(U32AT(m505Obj, 64), (18 + slot) * 2);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionSet(mdl, S16AT(U32AT(m505Obj, 72), 2));
    Hu3DMotionTimeSet(mdl, 16.0f);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    m505Hurry[i] = 0;
    m505Side[i] = 0;
    m505Bend[i] = 0.0f;
    m505Big = i;
    m505BigT = 0;
    return 1;
}

/* the computer: walks to a hero and roars at him */
static void m505Com(void)
{
    s32 i, on = m505Alive();

    if (--m505ComT <= 0) {
        m505ComT = 50 + frandmod(60);
        for (i = 0; i < 8; i++) {
            if (on & (1 << (i & 3)) && frandmod(3) == 0) {
                m505ComZ = F32AT(U32AT(m505W, 0x2ED38 + (i & 3) * 4), 32);
            }
        }
    }
    bp.sz = bpClamp((m505ComZ - pb.pos.z) / 60.0f, -0.9f, 0.9f);
    if (m505ComZ - pb.pos.z < 60.0f && m505ComZ - pb.pos.z > -60.0f) {
        if (frandmod(40) == 0) {
            bp.down |= PAD_BUTTON_A;
        }
        if (frandmod(120) == 0) {
            bp.down |= PAD_BUTTON_B;
        }
    }
}

/* he roars: the three rows bunch up and run */
static void m505Drive(void)
{
    f32 front[12], k;
    s32 i, row;
    u32 p;

    for (i = 0; i < 12; i++) {
        front[i] = 1200.0f;
    }
    for (i = 0; i < M505_NUM; i++) {
        p = m505Pen(i);
        if (S32AT(p, 40) < 0) {
            m505Hurry[i] = 0;
            continue;
        }
        row = m505RowGet(p);
        if (U8AT(p, 46) == 0 && row >= 0 && row < 12 && F32AT(p, 0) < front[row]) {
            front[row] = F32AT(p, 0);
        }
        if (m505Run == 1 && U8AT(p, 46) == 0 && i != m505Big && row >= m505Row - 1 && row <= m505Row + 1) {
            m505Hurry[i] = 1;
        }
    }
    for (i = 0; i < M505_NUM; i++) {
        p = m505Pen(i);
        if (!m505Hurry[i] || U8AT(p, 46) != 0) {
            continue;
        }
        row = m505RowGet(p);
        if (row < 0 || row > 11) {
            continue;
        }
        U8AT(p, 55) = 1;
        if (m505Run > 0 && m505Run <= M505_BUNCH) {
            /* the first ones wait, the last ones catch up */
            k = bpClamp((F32AT(p, 0) - front[row]) / 700.0f, 0.0f, 1.0f);
            F32AT(p, 12) = -(1.5f + 9.0f * k);
        }
        else {
            F32AT(p, 12) = U8AT(p, 44) ? -M505_RUNBIG : -M505_RUN;
        }
    }
    if (m505Run > 0 && ++m505Run > M505_BUNCH + M505_PAUSE) {
        m505Run = 0;
    }
}

/* before the penguins move */
void m505_BowserFrame(void)
{
    s32 i, on, part, row;
    f32 move = 0.0f;
    u32 p;

    if (!bpOn(505) || m505W == 0) {
        return;
    }
    m505Time++;
    for (i = 0; i < M505_NUM; i++) {
        F32AT(m505Pen(i), 8) -= m505Bend[i];
        m505Bend[i] = 0.0f;
    }
    part = S32AT(m505W, 0x2ED2C);
    on = m505Alive();
    bpPad();
    if (part == 1003) {
        CZoomM[1] += (M505_ZOOM - CZoomM[1]) * 0.04f;
        if (bp.com) {
            m505Com();
        }
        if (m505RoarT > 0) {
            m505RoarT--;
        }
        if (m505SlideT > 0) {
            m505SlideT--;
        }
        if (pb.once == 0) {
            move = bp.sz * M505_WALK;
        }
        move = bpClamp(pb.pos.z + move, -M505_ZMAX, M505_ZMAX) - pb.pos.z;
        pb.pos.z += move;
        row = (s32)bpClamp((600.0f + pb.pos.z) / 100.0f, 1.0f, 10.0f);
        if ((bp.down & PAD_BUTTON_A) && m505RoarT == 0) {
            m505RoarT = M505_ROAR;
            m505Run = 1;
            m505Row = row;
            pbAct(BPM_LAUGH, 30, 0.0f, 1.6f);
            HuAudFXPlay(BOWSER_SE_ROAR);
        }
        else if ((bp.down & PAD_BUTTON_B) && m505SlideT == 0) {
            m505SlideT = M505_SLIDE;
            m505Warn = M505_WARN;
            m505WarnRow = row;
            pbAct(BPM_PUNCH, 50, 0.0f, 1.2f);
            HuAudFXPitchSet(HuAudFXPlay(BOWSER_SE_ROAR), -700);
        }
        if (m505Warn > 1) {
            m505Warn--;
        }
        else if (m505Warn == 1 && m505Slide()) {
            m505Warn = 0;
        }
        for (i = 0; i < 4; i++) {
            if (!(on & (1 << i))) {
                BowserModeHeroOut(i);
            }
        }
        m505Drive();
    }
    else if (part == 1004 && !m505End) {
        m505End = 1;
        m505Warn = 0;
        pb.once = 0;
        pbMotSet(on == 0 ? BPM_LAUGH : BPM_HIT, on == 0, 0.0f, 1.0f);
    }
    if (m505Big >= 0) {
        p = m505Pen(m505Big);
        m505BigT++;
        if (S32AT(p, 40) < 0 || U8AT(p, 46) != 0) {
            m505Big = -1; /* it reached the water, or the game is over: the game goes on with it */
        }
        else {
            F32AT(p, 12) = -M505_SLIDES;
            U8AT(p, 55) = 1;
            S16AT(p, 50) = 0;
        }
    }
    if (!m505End && pb.once == 0) {
        if (move > 1.0f || move < -1.0f) {
            pbMotSet(BPM_WALK, 1, 0.0f, 1.4f);
        }
        else {
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
    /* he looks where he walks, and over the ice when he stands */
    pb.rot += bpDiff(move > 1.0f ? -50.0f : (move < -1.0f ? -130.0f : -90.0f), pb.rot) * 0.15f;
    pbPut();
    BowserModeLiveInfo(0, on);
    BowserModeLiveInfo(1, 100 - m505RoarT * 100 / M505_ROAR);
    BowserModeLiveInfo(2, 100 - m505SlideT * 100 / M505_SLIDE);
    BowserModeLiveInfo(3, (s32)bpClamp((600.0f + pb.pos.z) / 100.0f, 1.0f, 10.0f));
}

/* and after it: they walk round him, and the big one lies down */
void m505_BowserPost(void)
{
    s32 i;
    u32 p;
    f32 x, d, r, w;
    s16 mdl;

    if (!bpOn(505) || m505W == 0) {
        return;
    }
    for (i = 0; i < M505_NUM; i++) {
        p = m505Pen(i);
        if (S32AT(p, 40) < 0) {
            m505Side[i] = 0;
            continue;
        }
        x = F32AT(p, 0) - M505_X;
        if (x < -220.0f || U8AT(p, 46) != 0) {
            continue;
        }
        d = F32AT(p, 8) - pb.pos.z;
        if (m505Side[i] == 0 && x < 330.0f) {
            if (d > -30.0f && d < 30.0f) {
                m505Side[i] = pb.pos.z > 0.0f ? -1 : 1;
            }
            else {
                m505Side[i] = d > 0.0f ? 1 : -1;
            }
        }
        r = U8AT(p, 44) ? 250.0f : 135.0f;
        d *= m505Side[i];
        if (m505Side[i] == 0 || d > r) {
            continue;
        }
        if (d < -r) {
            m505Side[i] = -m505Side[i];
            continue;
        }
        w = x > 0.0f ? x : -x;
        w = bpClamp((220.0f - w) / 130.0f, 0.0f, 1.0f);
        w = w * w * (3.0f - 2.0f * w);
        m505Bend[i] = (r - d) * w * m505Side[i];
        F32AT(p, 8) += m505Bend[i];
        if (U8AT(p, 44) && S8AT(p, 54) >= 0) {
            mdl = S16AT(U32AT(m505Obj, 64), (18 + S8AT(p, 54)) * 2);
            Hu3DModelPosSet(mdl, F32AT(p, 0), F32AT(p, 4), F32AT(p, 8));
        }
    }
    if (m505Big >= 0) {
        p = m505Pen(m505Big);
        if (S32AT(p, 40) >= 0 && U8AT(p, 46) == 0 && S8AT(p, 54) >= 0) {
            mdl = S16AT(U32AT(m505Obj, 64), (18 + S8AT(p, 54)) * 2);
            Hu3DMotionSpeedSet(mdl, 0.0f);
            Hu3DModelPosSet(mdl, F32AT(p, 0), F32AT(p, 4) + M505_BELLY, F32AT(p, 8));
            Hu3DModelRotSet(mdl, 90.0f, 270.0f, 0.0f);
        }
    }
}

#ifdef __cplusplus
}
#endif
