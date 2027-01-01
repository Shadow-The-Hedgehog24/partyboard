#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Fish Upon a Star (m565).
 *
 * Bowser circles the star on a hover platform and sends the Cheep Cheeps; the game's own random ones stay away.
 *  - Left stick moves his target over the star.
 *  - A: a Cheep Cheep breaks one piece. It is ready again at the pace of Mario Party 5's own fish (1.5 seconds at the
 *    start, 0.5 at the end).
 *  - B: a big red Cheep Cheep breaks several. 8 seconds.
 *  - When he waits too long the game sends one by itself.
 *  - Every fish shows a shadow on its piece first, and the ground shakes before a big one.
 *  - The heroes can't punch or kick each other here. Bowser wins when all four have fallen within 60 seconds.
 *
 * Read from the recompiled code (m565_recomp.c): work = the game's block (s6+0 points to it, +24), and in it
 *  +8 + 172 i the heroes: +116 -> position, +144 he fell; +740 the star: pieces at +4, 10 x 10, 124 bytes each:
 *  +4 state (100 solid, 101 shakes, 102 falls), +24 position; +12484 / +12488 the next targets, +12524 pieces left;
 *  +13896 the fish: 5 of 92 bytes from +4: +4 used, +40 big, +52 its piece, +84 time, +48 wait, +50 flight;
 *  +14404 .. the camera's shake; s6+0x7810 frames since the last fish.
 * Hooks in m565_recomp.c: m565_BowserActs (f1_78BC, what a hero can do), m565_BowserAlive and m565_BowserRun
 * (f1_2B20, each frame), m565_BowserBig (f1_2B20, the size of the fish). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M565_BIG 480     /* B: 8 seconds */
#define M565_LATE 150    /* so long after A is ready the game sends one itself */
#define M565_AIM 15.0f   /* the target's speed */

static s32 m565Ready;    /* made */
static u32 m565Work;
static f32 m565MinX;
static f32 m565MaxX;
static f32 m565MinZ;
static f32 m565MaxZ;
static f32 m565X;       /* the target */
static f32 m565Z;
static f32 m565Turn;     /* where he is on his round, degrees */
static s32 m565Cool;     /* frames until A is ready */
static s32 m565CoolMax = 90;
static s32 m565BigCool;
static s32 m565Idle;
static s32 m565Big;      /* the fish just sent is a big one */
static s32 m565Time;
static s32 m565ComT;

/* the start of a hero: MP5's own actions without punch (4) and kick (8) */
u32 m565_BowserActs(u32 flags)
{
    return bpOn(565) ? (flags & ~0xCu) : flags;
}

/* how many still stand; Mario Party 5 stops at one, Bowser has to get them all */
u32 m565_BowserAlive(u32 num)
{
    return bpOn(565) && num == 1 ? 2 : num;
}

static u32 m565Piece(s32 row, s32 col)
{
    return m565Work + 740 + 4 + row * 1240 + col * 124;
}

static u32 m565Hero(s32 i)
{
    return m565Work + 8 + i * 172;
}

/* the solid piece nearest to a spot */
static u32 m565Nearest(f32 x, f32 z)
{
    s32 i, k;
    u32 best = 0, p;
    f32 d, near = 260.0f;

    for (i = 0; i < 10; i++) {
        for (k = 0; k < 10; k++) {
            p = m565Piece(i, k);
            if (U16AT(p, 4) != 100) {
                continue;
            }
            d = bpDist(F32AT(p, 24) - x, F32AT(p, 32) - z);
            if (d < near) {
                near = d;
                best = p;
            }
        }
    }
    return best;
}

static void m565Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, time, wait;
    u32 fish, p;
    f32 r, k;

    if (m565Work == 0 || MgSeqModeGet() != BP_SEQ_MAIN) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < 5; i++) {
        fish = m565Work + 13896 + 4 + i * 92;
        p = U32AT(fish, 52);
        if (S32AT(fish, 4) == 0 || p == 0) {
            continue;
        }
        time = S32AT(fish, 84);
        wait = S16AT(fish, 48) + S16AT(fish, 50) / 2;
        k = bpClamp(time / (f32)wait, 0.0f, 1.0f);
        if (time > wait + 6) {
            continue;
        }
        r = (S32AT(fish, 40) ? 150.0f : 70.0f) * (0.4f + 0.6f * k);
        bdColor(0, 0, 0, (s32)(70 + 90 * k));
        bdDisc(F32AT(p, 24), 6.0f, F32AT(p, 32), r, 0.0f);
    }
    /* his target: grey while nothing is ready */
    if (m565BigCool <= 0) {
        bdColor(255, 60, 40, 170);
        bdRing(m565X, 9.0f, m565Z, 128.0f, 138.0f);
    }
    if (m565Cool <= 0) {
        bdColor(255, 200, 40, 235);
    }
    else {
        bdColor(150, 150, 150, 190);
    }
    bdRing(m565X, 9.0f, m565Z, 52.0f, 66.0f);
    bdRect(m565X, 9.0f, m565Z, 4.0f, 84.0f, 0.0f);
    bdRect(m565X, 9.0f, m565Z, 4.0f, 84.0f, 90.0f);
}

static void m565Make(void)
{
    s32 i, k;
    u32 p;

    m565Ready = 1;
    m565MinX = m565MinZ = 100000.0f;
    m565MaxX = m565MaxZ = -100000.0f;
    for (i = 0; i < 10; i++) {
        for (k = 0; k < 10; k++) {
            p = m565Piece(i, k);
            if (U16AT(p, 4) != 100) {
                continue;
            }
            m565MinX = F32AT(p, 24) < m565MinX ? F32AT(p, 24) : m565MinX;
            m565MaxX = F32AT(p, 24) > m565MaxX ? F32AT(p, 24) : m565MaxX;
            m565MinZ = F32AT(p, 32) < m565MinZ ? F32AT(p, 32) : m565MinZ;
            m565MaxZ = F32AT(p, 32) > m565MaxZ ? F32AT(p, 32) : m565MaxZ;
        }
    }
    m565X = (m565MinX + m565MaxX) * 0.5f;
    m565Z = (m565MinZ + m565MaxZ) * 0.5f;
    pbCreate(0.9f, 1, 1);
    bdCreate(m565Draw, 6, 1);
    OSReport("m565 bowser: star %d..%d, %d..%d\n", (s32)m565MinX, (s32)m565MaxX, (s32)m565MinZ, (s32)m565MaxZ);
}

/* the computer: somewhere near a hero, never too exact */
static void m565Com(void)
{
    s32 i, n = 0, pick[4];
    f32 x, z, d;
    static f32 goX, goZ;

    if (--m565ComT <= 0) {
        for (i = 0; i < 4; i++) {
            if (S32AT(m565Hero(i), 144) == 0) {
                pick[n++] = i;
            }
        }
        if (n > 0) {
            i = pick[frandmod(n)];
            goX = F32AT(U32AT(m565Hero(i), 116), 0) + (f32)frandmod(300) - 150.0f;
            goZ = F32AT(U32AT(m565Hero(i), 116), 8) + (f32)frandmod(300) - 150.0f;
        }
        m565ComT = 40 + frandmod(60);
    }
    x = goX - m565X;
    z = goZ - m565Z;
    d = bpDist(x, z);
    if (d > 20.0f) {
        bp.sx = x / d * 0.7f;
        bp.sz = z / d * 0.7f;
    }
    else if (m565BigCool <= 0 && frandmod(100) < 30) {
        bp.down |= PAD_BUTTON_B;
    }
    else if (m565Cool <= 0) {
        bp.down |= PAD_BUTTON_A;
    }
}

/* m565_f1_2B20, before the game sends a fish; interval = the game's own pace now. Returns the frames since the last
 * fish the game shall see: 0 = none now, a big number = send one to the target set here */
u32 m565_BowserRun(u32 work, u32 count, u32 interval)
{
    u32 star = work + 740, p, target = 0;
    s32 i, alive = 0, big = 0;
    f32 a, rx, rz;

    if (!bpOn(565)) {
        return count;
    }
    m565Work = work;
    if (!m565Ready) {
        m565Make();
    }
    m565Time++;
    bpPad();
    if (MgSeqModeGet() == BP_SEQ_MAIN) {
        if (bp.com) {
            m565Com();
        }
        m565X = bpClamp(m565X + bp.sx * M565_AIM, m565MinX - 40.0f, m565MaxX + 40.0f);
        m565Z = bpClamp(m565Z + bp.sz * M565_AIM, m565MinZ - 40.0f, m565MaxZ + 40.0f);
        m565Cool -= m565Cool > 0;
        m565BigCool -= m565BigCool > 0;
        m565Idle++;
        if ((bp.down & PAD_BUTTON_B) && m565BigCool <= 0) {
            big = 1;
            target = m565Nearest(m565X, m565Z);
        }
        else if ((bp.down & PAD_BUTTON_A) && m565Cool <= 0) {
            target = m565Nearest(m565X, m565Z);
        }
        else if (m565Idle > (s32)interval + M565_LATE) {
            do {
                p = m565Piece(frandmod(10), frandmod(10));
            } while (U16AT(p, 4) != 100 && S32AT(star, 12524) > 1 && frandmod(400) != 0);
            target = U16AT(p, 4) == 100 ? p : 0;
        }
    }
    if (target != 0) {
        m565Idle = 0;
        m565Cool = m565CoolMax = (s32)interval;
        if (big) {
            m565BigCool = M565_BIG;
            if (S32AT(work, 14404) == 0) {
                /* the ground shakes before it comes */
                S32AT(work, 14404) = 50;
                F32AT(work, 14408) = 6.0f;
                F32AT(work, 14412) = 0.97f;
                F32AT(work, 14416) = 80.0f;
                F32AT(work, 14420) = 0.0f;
            }
            HuAudFXPlay(BOWSER_SE_ROAR);
        }
        pbAct(BPM_PUNCH, 34, 10.0f, 1.5f);
    }
    m565Big = big;
    U32AT(star, 12484) = target;
    U32AT(star, 12488) = 0;

    /* his round about the star, slowly; he looks at his target */
    m565Turn += 0.35f;
    m565Turn -= m565Turn >= 360.0f ? 360.0f : 0.0f;
    a = m565Turn * 0.0174533f;
    rx = (m565MaxX - m565MinX) * 0.5f + 190.0f;
    rz = (m565MaxZ - m565MinZ) * 0.5f + 170.0f;
    pb.pos.x = (m565MaxX + m565MinX) * 0.5f + rx * (f32)sin(a);
    pb.pos.z = (m565MaxZ + m565MinZ) * 0.5f + rz * (f32)cos(a);
    pb.pos.y = 10.0f + 12.0f * (f32)sin(m565Time * 0.05);
    pb.rot += bpDiff(bpAngle(m565X - pb.pos.x, m565Z - pb.pos.z), pb.rot) * 0.15f;
    if (MgSeqModeGet() >= BP_SEQ_FINISH) {
        /* the winners' camera comes close: he stays out of the picture */
        pbShow(MgSeqModeGet() == BP_SEQ_FINISH);
        if (MgSeqModeGet() != BP_SEQ_FINISH && pb.plate >= 0) {
            Hu3DModelAttrSet(pb.plate, HU3D_ATTR_DISPOFF);
        }
    }
    pbPut();
    for (i = 0; i < 4; i++) {
        alive |= (S32AT(m565Hero(i), 144) == 0) << i;
        if (S32AT(m565Hero(i), 144) != 0) {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, 100 - m565Cool * 100 / (m565CoolMax > 0 ? m565CoolMax : 1));
    BowserModeLiveInfo(1, 100 - m565BigCool * 100 / M565_BIG);
    BowserModeLiveInfo(2, alive);
    BowserModeLiveInfo(3, S32AT(star, 12524));
    return target != 0 ? 10000 : 0;
}

/* m565_f1_2B20: 1 = the fish sent now is a big one */
u32 m565_BowserBig(u32 big)
{
    return bpOn(565) ? (u32)m565Big : big;
}

#ifdef __cplusplus
}
#endif
