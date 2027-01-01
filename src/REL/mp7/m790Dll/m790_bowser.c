#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Unhappy Trails (m790), an 8-player game of MP7.
 *
 * A relay for the jewel at the end of the narrow path: the heroes on the upper half of the picture, Bowser and
 * three Koopa Kids on the lower half, one runner for each of the four legs. Kyle's design: Bowser's player
 * controls whichever villain is running, and the first side home with the jewel wins.
 *  leg 1 start to the middle, leg 2 middle to the jewel, leg 3 jewel to the middle, leg 4 middle to the start.
 * With no controller synced to the app the computer runs for the villains as MP7 does.
 *
 * MP7 has four pairs, each on a copy of the course with its own quarter of the picture, and each runner has two
 * legs. Here pair 0 (the heroes) and pair 1 (the villains) race with half a picture each, and the bodies of the
 * other two pairs wait beside the course for legs 3 and 4: they change places with the runner's body at the
 * jewel (m790Swap).
 *
 * Read from the recompiled code (m790_recomp.c), G = *(m790_s6 + 40):
 *  players at G +100 + 4 i, cameras at G +132 + 4 pair (+0 bit, +8 +12 size, +20 view angle, +28 +32 corner);
 *  player: +0 step of what he does, +4 camera bit, +12 partner, +16 next point of the course, +20 has the jewel, +24
 *   first home, +32 may run, +34 his leg, +36 model, +40 pair, +42 port, +44 character, +46 computer, +48 its level, +52
 *   plays with the C stick, +56 thirteen moves (0 stands, 1 runs, 3 wins), +84 +88 stick, +116 x y z, +156 turn, +168
 *   what he does;  the course: s5 +0x3A4 + 16 n, x y z at +4, 51 points.
 * Hooks in m790_recomp.c: m790_BowserCameras (end of A68), m790_BowserMain (5380, every frame), m790_BowserStick (3F18,
 * a runner's stick), m790_BowserLineup / m790_BowserWin (8B38).
 * The board gives the heroes the seats 0, 1, 4, 5 of Mp7PlayerConf8, the villains the others. */
#include "../m757Dll/bowser_body.h"
#include "mp7/mp7deluxe.h"

#define G(s6) U32AT(s6, 40)
#define PLAYER(s6, i) U32AT(G(s6), 100 + (i) * 4)
#define CAMERA(s6, i) U32AT(G(s6), 132 + (i) * 4)
#define M790_MOTS 13

static s32 m790State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m790Com;   /* the computer runs for the villains */
static s32 m790Made;
static s32 m790Parked;
static s32 m790Swapped[2];
static s32 m790First[2]; /* seat of the pair's first runner */
static s32 m790Winner = -1;
static s32 m790LogT;

static s32 m790BowserOn(void)
{
    if (m790State == 0) {
        m790State = BowserModeMp7Take(790) ? 1 : -1;
        m790Com = !BowserModePadSynced();
    }
    return m790State > 0;
}

/* two halves instead of four quarters */
void m790_BowserCameras(u32 s6)
{
    s32 i;
    u32 cam;

    if (!m790BowserOn()) {
        return;
    }
    for (i = 0; i < 2; i++) {
        cam = CAMERA(s6, i);
        F32AT(cam, 28) = 0.0f;
        F32AT(cam, 32) = i * 240.0f;
        F32AT(cam, 8) = 640.0f;
        F32AT(cam, 12) = 240.0f;
        Hu3DCameraPerspectiveSet(S32AT(cam, 0), F32AT(cam, 20), 20.0f, 10000.0f, 2.4f);
        Hu3DCameraViewportSet(S32AT(cam, 0), 0.0f, i * 240.0f, 640.0f, 240.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(S32AT(cam, 0), 0, i * 241, 640, 239);
    }
    Hu3DCameraKill(S32AT(CAMERA(s6, 2), 0));
    Hu3DCameraKill(S32AT(CAMERA(s6, 3), 0));
}

/* two players change bodies: model, character, moves and who plays them */
static void m790Swap(u32 a, u32 b, s32 place)
{
    s32 i;
    s16 t;

    for (i = 36; i < 56 + M790_MOTS * 2; i += 2) {
        if (i == 38 || i == 40 || i == 50 || i == 52 || i == 54) {
            continue; /* not of the body */
        }
        t = S16AT(a, i);
        S16AT(a, i) = S16AT(b, i);
        S16AT(b, i) = t;
    }
    if (place) {
        f32 f;

        for (i = 116; i <= 124; i += 4) {
            f = F32AT(a, i);
            F32AT(a, i) = F32AT(b, i);
            F32AT(b, i) = f;
        }
    }
}

/* the runners of legs 3 and 4 wait beside the course */
static void m790Park(u32 s5, u32 s6, s32 pair)
{
    s32 first = pair * 2 + (S16AT(PLAYER(s6, pair * 2), 34) ? 0 : 1);
    s32 k, n;
    u32 p, own;

    m790First[pair] = first;
    own = U32AT(PLAYER(s6, first), 4);
    for (k = 0; k < 2; k++) {
        p = PLAYER(s6, 4 + pair * 2 + k); /* k 0 = leg 3, at the jewel; 1 = leg 4, in the middle */
        S16AT(p, 32) = 0;
        S16AT(p, 34) = 0;
        U32AT(p, 168) = 0;
        U32AT(p, 0) = 0;
        U32AT(p, 4) = own;
        Hu3DModelCameraSet(S16AT(p, 36), (u16)own);
        if (k == 0) {
            n = 50;
            while (n > 40 && F32AT(s5, 0x3A4 + n * 16 + 4) < 5300.0f) {
                n--;
            }
            F32AT(p, 116) = 5440.0f;
            F32AT(p, 120) = F32AT(s5, 0x3A4 + n * 16 + 8) + 15.0f;
            F32AT(p, 124) = -95.0f;
            U32AT(p, 16) = n;
        }
        else {
            F32AT(p, 116) = 2860.0f;
            F32AT(p, 120) = 195.0f;
            F32AT(p, 124) = -95.0f;
            U32AT(p, 16) = U32AT(PLAYER(s6, first ^ 1), 16);
        }
        for (n = 0; n < 3; n++) {
            F32AT(p, 128 + n * 4) = F32AT(p, 116 + n * 4);
        }
        F32AT(p, 156) = 0.0f;
        CharMotionSet(S16AT(p, 44), S16AT(p, 56));
        Hu3DModelAttrSet(S16AT(p, 36), HU3D_MOTATTR_LOOP);
    }
}

/* the players' object, every frame. pickUp / home = the steps "reached the jewel" and "first home" */
void m790_BowserMain(u32 s5, u32 s6, u32 pickUp, u32 home)
{
    s32 i, pair, leg[2];
    u32 a, b, p;
    f32 x[2];

    if (!m790BowserOn()) {
        return;
    }
    if (!m790Made) {
        m790Made = 1;
        for (i = 0; i < 8; i++) {
            S16AT(PLAYER(s6, i), 52) = 0; /* everybody runs with the Control Stick */
            if ((i & 2) && !m790Com) {
                S16AT(PLAYER(s6, i), 46) = 0;
            }
        }
        m790Park(s5, s6, 0);
        m790Park(s5, s6, 1);
    }
    if (!m790Com) {
        BowserModePadUpdate();
    }
    for (pair = 0; pair < 2; pair++) {
        a = PLAYER(s6, m790First[pair]);
        b = PLAYER(s6, m790First[pair] ^ 1);
        if (U32AT(b, 168) == pickUp && !m790Swapped[pair]) {
            m790Swapped[pair] = 1;
            /* leg 3: who waits at the jewel goes for it, the one who came stays there. Leg 4's runner takes the
             * first one's place in the middle meanwhile */
            p = PLAYER(s6, 4 + pair * 2);
            m790Swap(b, p, 1);
            CharMotionShiftSet(S16AT(p, 44), S16AT(p, 56), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            CharMotionShiftSet(S16AT(b, 44), S16AT(b, 58), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            m790Swap(a, PLAYER(s6, 5 + pair * 2), 0);
            OSReport("m790 bowser: pair %d at the jewel, characters %d and %d run now\n", pair, S16AT(b, 44), S16AT(a, 44));
        }
        for (i = 0; i < 2; i++) {
            if (U32AT(PLAYER(s6, m790First[pair] ^ i), 168) == home) {
                m790Winner = pair;
            }
        }
        p = S16AT(a, 34) ? a : b;
        leg[pair] = p == a ? (S32AT(a, 20) ? 4 : 1) : (S32AT(b, 20) ? 3 : 2);
        x[pair] = F32AT(p, 116);
        if (x[pair] < 0.0f) {
            x[pair] = 0.0f;
        }
    }
    if (MgSeqModeGet() != 5) {
        return;
    }
    /* how far each side is, 0 to 200 there and back */
    for (pair = 0; pair < 2; pair++) {
        f32 t = x[pair] / 55.0f;

        t = leg[pair] >= 3 ? 200.0f - t : t;
        BowserModeLiveInfo(pair, (s32)t);
    }
    BowserModeLiveInfo(2, leg[0] | (leg[1] << 4));
    BowserModeLiveInfo(3, 0);
    if (++m790LogT >= 120) {
        m790LogT = 0;
        OSReport("m790 bowser: heroes leg %d x %d, villains leg %d x %d\n", leg[0], (s32)x[0], leg[1], (s32)x[1]);
    }
}

/* a runner's stick (+84 +88, 1 = full), after MP7 read it */
void m790_BowserStick(u32 p)
{
    if (!m790BowserOn() || m790Com || S16AT(p, 40) != 1 || !S16AT(p, 32)) {
        return;
    }
    bbPadRead();
    F32AT(p, 84) = bb.sx;
    F32AT(p, 88) = bb.sz;
}

/* 8B38, the winners' picture: all four of the side */
void m790_BowserLineup(u32 s6)
{
    s32 i, pair = m790Winner;
    u32 p;

    if (!m790BowserOn() || pair < 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p = PLAYER(s6, (i & 1) + pair * 2 + (i & 2) * 2);
        F32AT(p, 116) = -410.0f + 160.0f * i;
        F32AT(p, 120) = 0.0f;
        F32AT(p, 124) = 0.0f;
        F32AT(p, 156) = 0.0f;
        if (i >= 2) {
            CharMotionShiftSet(S16AT(p, 44), S16AT(p, 56), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        }
    }
}

/* 8B38, the winners' names: the heroes, or Bowser alone (0 = not Bowser Mode) */
s32 m790_BowserWin(u32 s6)
{
    extern u16 m790_8PWinSet(s16 c1, s16 c2, s16 c3, s16 c4, s16 c5, s16 c6, s16 c7, s16 c8);
    s16 c[4];
    s32 i;
    u32 p;

    if (!m790BowserOn() || m790Winner < 0) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        p = PLAYER(s6, (i & 1) + m790Winner * 2 + (i & 2) * 2);
        c[i] = S16AT(p, 44);
        if (i >= 2) {
            CharMotionShiftSet(c[i], S16AT(p, 62), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        }
        if (m790Winner == 0) {
            Mp7CoinWinAdd(i, 10);
        }
    }
    if (m790Winner == 0) {
        m790_8PWinSet(c[0], c[1], c[2], c[3], -1, -1, -1, -1);
    }
    else {
        m790_8PWinSet(Mp7PlayerConf8[2].character, -1, -1, -1, -1, -1, -1, -1); /* Bowser */
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
