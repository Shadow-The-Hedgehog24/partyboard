#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Squared Away (m518), four heroes against Bowser and two Koopa Kids.
 *
 * The board, the cubes, how they roll and how they squash are Mario Party 5's own. There the solo player runs away in
 * the small cube and three big ones hunt; here there are four small cubes and three big ones.
 *  - Bowser stands on his big cube and rolls it with the left stick.
 *  - Two Koopa Kids in different colors stand on the other two. They hunt with Mario Party 5's own computer hunter,
 *    and both go for the same hero, so they drive him into a corner.
 *  - Bowser wins when all four are squashed. The heroes win when somebody is left after 45 seconds.
 *
 * Read from the recompiled code (m518_recomp.c, .bss = s6): +0x18 the music, +0x1C one is squashed, +0x20 1 = the small
 * cube has won, +0x24 stop the input, +0x28 the game is over, +0x2C 1 = the cubes may roll, +0x34 the camera (center,
 * angle, zoom), +0x390 three stands for the end, +0x39C four characters, +0x4DC the board, +0x4E0 four cubes. A cube
 * (240 bytes): +0 step (0 waits, 1 plays, 2 is squashed, 4 falls), +4 its number, +6 player, +8 1 = big, +18 1 = hunter,
 * +20 way (4 none), +26 frames of a roll, +28 frames after it, +32 place, +44 turned, +92 way as a vector, +128 turned
 * before the roll, +156 / +157 the field it is on (12 x 12), +160 how many fields wide, +164 it squashes somebody,
 * +180 the computer rolls it, +192 how well, +206 its port, +208 / +210 its stick. A character: +24 place.
 * The computer's code knows cube 0 as the small one and 1 to 3 as the hunters. So ours are 0, 4, 5, 6 = the heroes,
 * 1 = Bowser, 2 and 3 = the Kids, and only who is hunted comes from here. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_kid.h"
#include "game/process.h"

/* tuning (Kyle can change these after playtesting) */
#define M518_TIME 45
#define M518_ROLL 34         /* frames for one roll of Bowser's cube (two fields); a Kid 40, a hero 8 for one field */
#define M518_REST 10         /* and after it; a Kid 20, a hero 1 */
#define M518_KID_LEVEL 2     /* 0 easy .. 3; from 2 on they work together */
#define M518_PREY_TIME 150   /* so long they stay with the same hero */
#define M518_SCALE 1.15f
#define M518_KID_SCALE 1.45f
#define M518_CUBES 7
#define M518_HALF 200.0f     /* half of a big cube */

extern u8 GwPlayer[]; /* 264 bytes each */

typedef void (*M518FN)(u32 a, u32 b, u32 c, u32 d);
typedef u32 (*M518MAKE)(u32 a, u32 b, u32 c);

static u32 m518S6;
static u32 m518Cube[M518_CUBES];
static u32 m518CubePpc;
static u32 m518CellPpc;
static u32 m518PosPpc;
static u32 m518VecPpc;
static u32 m518Fn[12];
static u32 m518Stand;       /* the fourth stand */
static s32 m518Out[4];      /* 0 plays, else frames since he was squashed */
static s32 m518Prey = -1;
static s32 m518PreyTime;
static s32 m518End;
static f32 m518Pos[4][6];
static u8 m518Cell[M518_CUBES * 2] = { 0, 0, 4, 4, 8, 4, 4, 8, 11, 0, 0, 11, 11, 11 };

#define FN_CUBE 0
#define FN_CHAR 1
#define FN_STAND 2
#define FN_STANDPUT 3
#define FN_STANDSHOW 4
#define FN_STANDHIDE 5
#define FN_PUT 6
#define FN_TURN 7
#define FN_SHOW 8
#define FN_WAIT 9
#define FN_LEAVE 10
#define FN_HIDE 11
#undef CALL
#define CALL(f, a, b, c, d) (PpcRunToPpcSync(), PpcCallIndirect(m518Fn[f], (uint32_t)(a), (uint32_t)(b), (uint32_t)(c), (uint32_t)(d), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0), PpcRunFromPpcSync())
#define M518_MAKE_CALL(fn, a, b, c) (PpcRunToPpcSync(), m518MakeTmp_ = PpcCallIndirect((fn), (uint32_t)(a), (uint32_t)(b), (uint32_t)(c), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0), PpcRunFromPpcSync(), m518MakeTmp_)
static u32 m518MakeTmp_;

#define M518_CHAR(i) U32AT(m518S6, 0x39C + (i) * 4)
#define M518_HERO(i) m518Cube[(i) == 0 ? 0 : (i) + 3]

s32 m518_BowserOn(void)
{
    return bpOn(518);
}

/* where the game finds its cubes */
u32 m518_BowserCubes(u32 s6)
{
    return bpOn(518) ? PpcSyncU32Array(&m518CubePpc, m518Cube, M518_CUBES) : (s6 + 0x4E0u);
}

static s32 m518Alive(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += m518Out[i] == 0;
    }
    return n;
}

/* the top of a cube under its middle, also while it rolls */
static f32 m518Top(u32 c)
{
    f32 a, s;

    a = ABS(F32AT(c, 44) - F32AT(c, 128)) + ABS(F32AT(c, 48) - F32AT(c, 132)) + ABS(F32AT(c, 52) - F32AT(c, 136));
    s = (f32)fabs(sin(a * 0.0174533));
    a = (f32)fabs(cos(a * 0.0174533));
    a = s > a ? s : a;
    return F32AT(c, 36) + M518_HALF / (a < 0.7f ? 0.7f : a);
}

static void m518Ride(u32 c, HuVecF *pos, f32 *rot)
{
    f32 to = *rot;

    pos->x = F32AT(c, 32);
    pos->y = m518Top(c);
    pos->z = F32AT(c, 40);
    if (S32AT(c, 20) < 4) {
        to = bpAngle(F32AT(c, 92), F32AT(c, 100));
    }
    *rot += bpClamp(bpDiff(to, *rot), -14.0f, 14.0f);
}

static void m518Frame(void)
{
    s32 i, live = 0;

    bpPad();
    for (i = 0; i < 4; i++) {
        if (m518Out[i] > 0 && m518Out[i] < 1000 && ++m518Out[i] == 75) {
            /* flat: off the board */
            CALL(FN_HIDE, M518_HERO(i), 0, 0, 0);
            m518Out[i] = 1000;
        }
        live |= (m518Out[i] == 0) << i;
    }
    BowserModeLiveInfo(0, live);
    if (m518PreyTime > 0) {
        m518PreyTime--;
    }
    if (m518End) {
        pbPut();
        pkPut(0, 0);
        pkPut(1, 0);
        return;
    }
    m518Ride(m518Cube[1], &pb.pos, &pb.rot);
    if (pb.once == 0) {
        pbMotSet(S32AT(m518Cube[1], 20) < 4 ? BPM_WALK : BPM_IDLE, 1, 0.0f, 1.0f);
    }
    pbPut();
    for (i = 0; i < 2; i++) {
        m518Ride(m518Cube[2 + i], &pk[i].pos, &pk[i].rot);
        pkPut(i, S32AT(m518Cube[2 + i], 20) < 4);
    }
}

static void m518Main(void)
{
    while (1) {
        m518Frame();
        HuPrcVSleep();
    }
}

void m518_BowserFns(u32 a, u32 b, u32 c, u32 d, u32 e, u32 f)
{
    static s32 n = 0;

    if (n >= 12) {
        n = 0;
    }
    m518Fn[n++] = a;
    m518Fn[n++] = b;
    m518Fn[n++] = c;
    m518Fn[n++] = d;
    m518Fn[n++] = e;
    m518Fn[n++] = f;
}

/* instead of the game's own cubes and characters */
void m518_BowserMake(u32 s6)
{
    s32 i;
    u32 c;

    m518S6 = s6;
    for (i = 0; i < 4; i++) {
        c = i == 0 ? 0 : i + 3;
        m518Cube[c] = M518_MAKE_CALL(m518Fn[FN_CUBE], i, c, 0);
        U32AT(s6, 0x39C + i * 4) = M518_MAKE_CALL(m518Fn[FN_CHAR], i, 0, 0);
        m518Out[i] = 0;
        m518Pos[i][0] = (i & 1) ? 1325.0f : -1325.0f;
        m518Pos[i][1] = 0.0f;
        m518Pos[i][2] = (i & 2) ? 1100.0f : -1100.0f;
        m518Pos[i][3] = 0.0f;
        m518Pos[i][4] = (i & 1) ? -90.0f : 90.0f;
        m518Pos[i][5] = 0.0f;
    }
    for (i = 1; i < 4; i++) {
        c = m518Cube[i] = M518_MAKE_CALL(m518Fn[FN_CUBE], 0, i, 1);
        S32AT(c, 180) = 1;
        S16AT(c, 192) = M518_KID_LEVEL;
    }
    S16AT(m518Cube[1], 26) = M518_ROLL;
    S16AT(m518Cube[1], 28) = M518_REST;
    m518Stand = M518_MAKE_CALL(m518Fn[FN_STAND], 0, 0, 0);
    CALL(FN_STANDHIDE, m518Stand, 0, 0, 0);
    pbCreate(M518_SCALE, 0, HU3D_CAM0);
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
    }
    pkCreate(2, M518_KID_SCALE, 2, HU3D_CAM0);
    pkShow(0, 1);
    pkShow(1, 1);
    m518End = 0;
    m518Prey = -1;
    HuPrcChildCreate(m518Main, 4090, 4096, 0, HuPrcCurrentGet());
}

/* the fields where the cubes fall down, and the places of the characters */
u32 m518_BowserCells(void)
{
    return PpcSectionInit(&m518CellPpc, m518Cell, sizeof(m518Cell));
}

u32 m518_BowserPlaces(void)
{
    return PpcSyncF32Array(&m518PosPpc, &m518Pos[0][0], 24u);
}

/* 1 = this cube has its stick */
s32 m518_BowserStick(u32 c)
{
    if (!bpOn(518) || c != m518Cube[1] || bp.com) {
        return 0;
    }
    S16AT(c, 212) = S16AT(c, 208) = S16AT(c, 210) = 0;
    if (S32AT(m518S6, 0x2C) != 0) {
        S16AT(c, 208) = bp.stk[0];
        S16AT(c, 210) = bp.stk[1];
        if (ABS(bp.stk[0]) > ABS(bp.stk[1])) {
            S16AT(c, 210) = 0; /* a slanted stick: the longer way */
        }
        else {
            S16AT(c, 208) = 0;
        }
        if (bp.btn & PAD_BUTTON_LEFT) {
            S16AT(c, 208) = -72;
        }
        if (bp.btn & PAD_BUTTON_RIGHT) {
            S16AT(c, 208) = 72;
        }
        if (bp.btn & PAD_BUTTON_UP) {
            S16AT(c, 210) = 72;
        }
        if (bp.btn & PAD_BUTTON_DOWN) {
            S16AT(c, 210) = -72;
        }
    }
    return 1;
}

/* the hero all of them hunt: whoever is nearest to all three */
u32 m518_BowserPrey(void)
{
    s32 i, k, best = -1;
    f32 d, least = 1000000.0f;
    u32 h;

    if (m518Prey >= 0 && m518PreyTime > 0 && m518Out[m518Prey] == 0) {
        return M518_HERO(m518Prey);
    }
    for (i = 0; i < 4; i++) {
        if (m518Out[i] != 0) {
            continue;
        }
        h = M518_HERO(i);
        d = 0.0f;
        for (k = 1; k < 4; k++) {
            d += bpDist(F32AT(h, 32) - F32AT(m518Cube[k], 32), F32AT(h, 40) - F32AT(m518Cube[k], 40));
        }
        if (d < least) {
            least = d;
            best = i;
        }
    }
    if (best < 0) {
        best = m518Prey < 0 ? 0 : m518Prey;
    }
    m518Prey = best;
    m518PreyTime = M518_PREY_TIME;
    return M518_HERO(best);
}

/* a hero's cube is under a big one now; 1 = he was the last */
s32 m518_BowserSquash(u32 c)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (M518_HERO(i) == c && m518Out[i] == 0) {
            m518Out[i] = 1;
            m518PreyTime = 0;
            BowserModeHeroOut(i);
            HuAudFXPlay(BOWSER_SE_LAUGH);
            pbAct(BPM_LAUGH, 60, 0.0f, 1.0f);
        }
    }
    return m518Alive() == 0;
}

s32 m518_BowserLast(void)
{
    return !bpOn(518) || m518Alive() == 0;
}

/* this cube is off the board */
s32 m518_BowserGone(u32 c)
{
    s32 i;

    if (bpOn(518)) {
        for (i = 0; i < 4; i++) {
            if (M518_HERO(i) == c && m518Out[i] >= 1000) {
                return 1;
            }
        }
    }
    return 0;
}

/* the character of the n-th hero who is left, for the winner's message; -1 = nobody */
u32 m518_BowserChar(s32 n)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m518Out[i] == 0 && n-- == 0) {
            return (u32)(s32)S16AT(M518_CHAR(i), 66);
        }
    }
    return (u32)-1;
}

/* the hero stands / cheers at the end; the game's own function */
u32 m518_BowserWinner(s32 i)
{
    return m518Out[i] == 0 ? M518_CHAR(i) : 0;
}

/* the picture at the end: the winners on their stands, the others walk by behind them */
void m518_BowserScene(s32 step)
{
    static const f32 zero[3] = { 0.0f, 0.0f, 0.0f };
    s32 i, n = m518Alive(), at = 0, lost = 0;
    uint32_t camBase = m518S6 + 0x34u;
    f32 pos[3], wide;
    PpcBufAddr(&m518VecPpc, 24u);
    PpcStfs(m518VecPpc + 12u, 0.0f); PpcStfs(m518VecPpc + 16u, 0.0f); PpcStfs(m518VecPpc + 20u, 0.0f);

    if (step) {
        F32AT(camBase, 24) = n == 1 ? 711.0f : (n == 4 ? 1500.0f : 1200.0f);
        return;
    }
    m518End = 1;
    F32AT(camBase, 0) = 0.0f;
    F32AT(camBase, 4) = n == 1 ? 239.0f : 334.0f;
    F32AT(camBase, 8) = 100.0f;
    F32AT(camBase, 12) = -18.8f;
    F32AT(camBase, 16) = F32AT(camBase, 20) = 0.0f;
    F32AT(camBase, 24) = n == 1 ? 1186.0f : (n == 4 ? 1900.0f : 1600.0f);
    wide = n == 2 ? 460.0f : 400.0f;
    for (i = 0; i < 4; i++) {
        CALL(FN_SHOW, M518_CHAR(i), 0, 0, 0);
        if (m518Out[i] == 0) {
            (*(s16 *)((u8 *)GwPlayer + (i * 264) + (42))) = 10;
            pos[0] = (at - (n - 1) * 0.5f) * wide;
            pos[1] = pos[2] = 0.0f;
            (PpcStfs(m518VecPpc + 0u, pos[0]), PpcStfs(m518VecPpc + 4u, pos[1]), PpcStfs(m518VecPpc + 8u, pos[2]), CALL(FN_STANDPUT, at < 3 ? U32AT(m518S6, 0x390 + at * 4) : m518Stand, m518VecPpc, 0, 0));
            CALL(FN_STANDSHOW, at < 3 ? U32AT(m518S6, 0x390 + at * 4) : m518Stand, 0, 0, 0);
            pos[1] = 200.0f;
            (PpcStfs(m518VecPpc + 0u, pos[0]), PpcStfs(m518VecPpc + 4u, pos[1]), PpcStfs(m518VecPpc + 8u, pos[2]), CALL(FN_PUT, M518_CHAR(i), m518VecPpc, 0, 0));
            CALL(FN_TURN, M518_CHAR(i), (m518VecPpc + 12u), 0, 0);
            CALL(FN_WAIT, M518_CHAR(i), 0, 0, 0);
            at++;
        }
        else {
            pos[0] = 2000.0f + 200.0f * lost;
            pos[1] = -200.0f;
            pos[2] = -2400.0f - 100.0f * lost;
            (PpcStfs(m518VecPpc + 0u, pos[0]), PpcStfs(m518VecPpc + 4u, pos[1]), PpcStfs(m518VecPpc + 8u, pos[2]), CALL(FN_PUT, M518_CHAR(i), m518VecPpc, 0, 0));
            pos[0] -= 3600.0f;
            (PpcStfs(m518VecPpc + 0u, pos[0]), PpcStfs(m518VecPpc + 4u, pos[1]), PpcStfs(m518VecPpc + 8u, pos[2]), CALL(FN_LEAVE, M518_CHAR(i), m518VecPpc, 240, 0));
            lost++;
        }
    }
    pbShow(n == 0);
    pkShow(0, n == 0);
    pkShow(1, n == 0);
    if (n == 0) {
        for (i = 0; i < 3; i++) {
            pos[0] = (i - 1) * 400.0f;
            pos[1] = pos[2] = 0.0f;
            (PpcStfs(m518VecPpc + 0u, pos[0]), PpcStfs(m518VecPpc + 4u, pos[1]), PpcStfs(m518VecPpc + 8u, pos[2]), CALL(FN_STANDPUT, U32AT(m518S6, 0x390 + i * 4), m518VecPpc, 0, 0));
            CALL(FN_STANDSHOW, U32AT(m518S6, 0x390 + i * 4), 0, 0, 0);
        }
        pb.pos.x = pb.pos.z = 0.0f;
        pb.pos.y = 200.0f;
        pb.rot = 0.0f;
        pb.once = 0;
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        for (i = 0; i < 2; i++) {
            pk[i].pos.x = i ? 400.0f : -400.0f;
            pk[i].pos.y = 200.0f;
            pk[i].pos.z = 0.0f;
            pk[i].rot = 0.0f;
            pkMotSet(i, PKM_CHEER, 1, i * 7.0f, 1.0f);
        }
        HuAudFXPlay(BOWSER_SE_LAUGH);
    }
    else {
        HuAudFXPlay(BOWSER_SE_UPSET);
    }
}

s32 m518_BowserTime(void)
{
    return bpOn(518) ? M518_TIME : 30;
}

#ifdef __cplusplus
}
#endif
