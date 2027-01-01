#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Frightmare (m562), Mario Party 5's final battle, as Bowser's finale.
 *
 * The four phases, the arena and every move are Mario Party 5's own. One hero fights at a time:
 *  - Relay: the hero in 4th place plays phase 1, 3rd place phase 2, 2nd place phase 3 and 1st place phase 4 (stars, then
 *    coins). The four share 10 hearts.
 *  - Phase 1, Mechakoopas (60 s): stick = a marker on the floor, the Mechakoopas march to it. A = the one nearest the
 *    marker breathes fire. B = all of them, after the second they need to charge.
 *  - Phase 2, fire rings (30 s): L / R = which ring he holds (it glows), stick = move it, right stick up / down = its size.
 *    The other two do what they do in MP5; one he lets go of glides back into the pattern.
 *  - Phase 3: stick = walk, A = fire breath (the stick turns him), B = charge, X = jump. 8 seconds after his last jump he
 *    jumps by himself. A jump always goes to the tile the hero stood on.
 *  - Phase 4, giant Bowser (5 minutes, 5 hits): MP5's own order: orbs, fire breath, shock orb. Stick = the target, A = go.
 *    He goes by himself when Bowser waits too long. The shock orb comes 6 seconds after the fire breath at the earliest.
 *  - Bowser wins when the hearts are gone, or the time in phase 1 or 4. The heroes win with the 5th hit.
 *
 * With no controller for Bowser all four phases are MP5's own. Computer heroes play too (MP5 never had one here).
 *
 * Read from the recompiled code (m562_recomp.c): W = the work of the game: +12 4 while a phase is on, +14 phase, +32 level,
 *  +40 the hero P, +780 Bowser B, +964 giant Bowser G, +1980 the rings R, +2188 the Mechakoopas M, +8732 the hearts on the
 *  screen, +8828 the floor. P: +4 state, +6 step, +12 seen, +24 character, +104 height, +108 controller (+8 held, +12
 *  pressed, +16 stick), +140 hearts, +144 / +148 turned to, +152 move, +160 place, +196 speed up, +308 the orb he holds. A
 *  Mechakoopa K (M + 12 + 124 * n): +16 state (3 walks to a place), +20 frames left, +60 / +62 move, +68 place, +108 fire
 *  (0 none, 1 start, 2 charge, 3 burns), +112 frames since the last. A ring (R + 24 + 52 * n): +28 place, +44 radius. B: +6
 *  what he does (3 walks, 4 fire, 5 charge, 6 jump), +8 its step, +14 its frames, +64 / +68 turned to, +74 move, +84 place,
 *  +120 speed, +128 where he charges, +140 to where, +176 the tile he jumps to. A tile (W + 8836 + 72 * n): +4 state
 *  (over 2 = gone), +16 place. G: +4 what he does (1 3 5 wait, 2 orbs, 4 fire, 6 shock orb, 7 hurt), +8 frames left, +14 how
 *  long he waits, +24 hits left, +88 place, +120 / +124 turned to, +292 the shock orb (3 flies, 4 the ring), +336 orbs. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/gamework.h"
#include "game/window.h"
#include "game/wipe.h"

/* tuning (Kyle can change these after playtesting) */
#define M562_HEARTS 10
#define M562_LEVEL 1            /* 0 hardest: 35 Mechakoopas, 1: 30, 2: 25, 3: 20 */
#define M562_TALK 240           /* frames until a speech goes on by itself */
#define M562_MARK_SPEED 14.0f
#define M562_FIRE_NUM 1         /* how many Mechakoopas A sets off */
#define M562_FIRE_CD 120
#define M562_ALL_CD 600
#define M562_RING_SPEED 8.0f
#define M562_RING_GROW 3.0f
#define M562_RING_MIN 190.0f
#define M562_RING_MAX 480.0f
#define M562_RING_CAP 10.0f     /* a ring he let go of moves (and grows) no faster than this */
#define M562_JUMP_AUTO 480      /* frames from his last jump to the one he does by himself */
#define M562_BREATH_CD 180
#define M562_CHARGE_CD 180
#define M562_AIM_SPEED 16.0f
#define M562_GIANT_AUTO 300     /* frames until giant Bowser goes by himself */
#define M562_SHOCK_WAIT 360     /* the shock orb: at least this long after the fire breath */

#define M562_KOOPAS 35
#define M562_FLAMES 30          /* flames besides MP5's own six */
#define M562_ON 4               /* W+12: the phase is on */

#define M562P (m562W + 40)
#define M562B (m562W + 780)
#define M562G (m562W + 964)
#define M562R (m562W + 1980)
#define M562M (m562W + 2188)
#define M562K(i) (M562M + 12 + 124 * (i))
#define M562RING(i) (M562R + 24 + 52 * (i))
#define M562TILE(i) (m562W + 8836 + 72 * (i))
#define M562ORB(i) (M562G + 336 + 120 * (i))

extern int Mp5HuAudFXPlay(int seId);
SHARED_SYM extern u32 GlobalCounter;

/* m562_recomp.c, at its end */
extern void m562_BowserHeroKill(u32 p);
extern void m562_BowserHeroMake(u32 p, s32 player, u32 w);
extern void m562_BowserGaugeKill(u32 g);
extern void m562_BowserGaugeMake(u32 g, u32 chr, s32 hearts, u32 w);
extern void m562_BowserFlameMake(u32 f, u32 m);
extern void m562_BowserFlameKill(u32 f);
extern void m562_BowserFlameStep(u32 f, u32 m);

static u32 m562W, m562S5, m562S6;
static s32 m562Order[4];   /* who plays phase 1-4 */
static s32 m562Turn;       /* the phase whose hero is on the floor */
static s32 m562Fade;       /* the change: 0 nothing, 1 gets dark */
static s32 m562Phase;      /* what the values below belong to */
static s32 m562Cool[2];
static f32 m562X, m562Z;   /* the marker (phase 1), the target (phase 4) */
static s32 m562Pick;       /* phase 2: his ring */
static s32 m562RingOn;
static s32 m562Away[3];   /* a ring he had: not back in the pattern yet */
static f32 m562Ring[3][4]; /* what MP5 would do with the rings: x, y, z, radius */
static f32 m562Seen[3][4]; /* where they are */
static s32 m562Jump;       /* phase 3: frames since the last jump */
static s32 m562Wait;       /* phase 4: frames in this wait */
static s32 m562GState;
static u32 m562TalkAt;
static s32 m562TalkT;
static u32 m562FlamePpc;
static s32 m562FlameOn;
static s32 m562Think;      /* the computer hero: frames until he looks again */
static s32 m562Act;        /* and until he acts again */
static s32 m562See;        /* 1 = this time he reacts */
static f32 m562GoX, m562GoZ;

static f32 m562Sin(f32 deg)
{
    return (f32)sin(deg * 0.0174533f);
}

static f32 m562Cos(f32 deg)
{
    return (f32)cos(deg * 0.0174533f);
}

static f32 m562Abs(f32 v)
{
    return v < 0.0f ? -v : v;
}

s32 m562_BowserOn(void)
{
    return bpOn(562);
}

/* Bowser's player has the controller and the phase is on */
static s32 m562Hand(void)
{
    return bp.state > 0 && !bp.com && U16AT(m562W, 12) == M562_ON;
}

/* AC4: before anything is made. 1 = Bowser Mode */
s32 m562_BowserInit(u32 w, u32 s5, u32 s6)
{
    s32 i, j, t;

    m562W = w;
    m562S5 = s5;
    m562S6 = s6;
    if (!bpOn(562)) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        m562Order[i] = i;
    }
    /* worst first; with equal stars and coins the later player first */
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3 - i; j++) {
            s32 a = m562Order[j], b = m562Order[j + 1];

            if (GWPlayer[a].stars > GWPlayer[b].stars
                || (GWPlayer[a].stars == GWPlayer[b].stars
                    && (GWPlayer[a].coins > GWPlayer[b].coins || (GWPlayer[a].coins == GWPlayer[b].coins && a < b)))) {
                t = m562Order[j];
                m562Order[j] = m562Order[j + 1];
                m562Order[j + 1] = t;
            }
        }
    }
    m562Turn = 1;
    OSReport("m562 bowser: relay %d %d %d %d\n", m562Order[0], m562Order[1], m562Order[2], m562Order[3]);
    return 1;
}

s32 m562_BowserLevel(s32 level)
{
    return bp.state > 0 ? M562_LEVEL : level;
}

/* AC4: which player is the hero */
s32 m562_BowserHero(void)
{
    return bp.state > 0 ? m562Order[0] : 0;
}

void m562_BowserHearts(void)
{
    if (bp.state > 0) {
        S16AT(M562P, 140) = M562_HEARTS;
    }
}

/* ---- the relay ---- */

static void m562Change(void)
{
    u32 p = M562P, gauge = m562W + 8732;
    s16 hearts = S16AT(p, 140), move = S16AT(p, 154);
    s32 loop = S32AT(p, 156), show = S32AT(gauge, 4), i;
    f32 pos[6], turn[2];

    for (i = 0; i < 6; i++) {
        pos[i] = F32AT(p, 160 + i * 4);
    }
    turn[0] = F32AT(p, 144);
    turn[1] = F32AT(p, 148);
    m562Turn = U16AT(m562W, 14);
    m562_BowserHeroKill(p);
    m562_BowserHeroMake(p, m562Order[(m562Turn - 1) & 3], m562W);
    S16AT(p, 140) = hearts;
    S16AT(p, 154) = move;
    S32AT(p, 156) = loop;
    for (i = 0; i < 6; i++) {
        F32AT(p, 160 + i * 4) = pos[i];
    }
    F32AT(p, 144) = turn[0];
    F32AT(p, 148) = turn[1];
    m562_BowserGaugeKill(gauge);
    m562_BowserGaugeMake(gauge, U32AT(p, 24), hearts, m562W);
    S32AT(gauge, 4) = show;
}

/* 20C, before the scene in front of a phase: the next hero takes over in the dark. 1 = the scene has to wait */
s32 m562_BowserSwap(void)
{
    s32 phase = U16AT(m562W, 14);

    if (bp.state <= 0 || phase == m562Turn || phase < 2 || phase > 4) {
        return 0;
    }
    if (phase == 4) {
        m562Change(); /* it is dark already, and the scene opens by itself */
        return 0;
    }
    if (m562Fade == 0) {
        WipeColorSet(0, 0, 0);
        WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
        m562Fade = 1;
        return 1;
    }
    if (WipeStatGet() != 0) {
        return 1;
    }
    m562Change();
    WipeColorSet(0, 0, 0);
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    m562Fade = 0;
    return 0;
}

/* wherever a scene waits for a speech: Bowser's A closes it too, and it goes on by itself after a while */
void m562_BowserTalk(void)
{
    if (bp.state <= 0 || m562TalkAt == GlobalCounter) {
        return;
    }
    if (m562TalkAt + 1 != GlobalCounter) {
        m562TalkT = 0;
    }
    m562TalkAt = GlobalCounter;
    if (++m562TalkT >= M562_TALK || (bp.down & PAD_BUTTON_A)) {
        HuWinComKeySet(PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A, PAD_BUTTON_A);
        m562TalkT = 0;
    }
}

/* ---- phase 1 ---- */

/* 170E0: to where a Mechakoopa marches */
u32 m562_BowserMarker(u32 pos)
{
    static f32 at[3];

    if (!m562Hand()) {
        return pos;
    }
    at[0] = m562X;
    at[1] = 0.0f;
    at[2] = m562Z;
    { static u32 s_; return PpcSyncF32Array(&s_, at, 3u); }
}

/* how close he goes: they stand around the marker, not all on it */
f32 m562_BowserStop(u32 k, f32 d)
{
    return m562Hand() ? 40.0f + ((k - M562K(0)) / 124 % 6) * 45.0f : d;
}

/* 16350: a Mechakoopa, before he does something */
void m562_BowserKoopa(u32 k)
{
    if (!m562Hand() || S32AT(M562M, 8) == 0 || U16AT(k, 16) > 3) {
        return;
    }
    U16AT(k, 16) = 3;
    S16AT(k, 20) = 60;
    S16AT(k, 112) = 0; /* no fire of his own */
}

/* 16AC0: MP5's six flames are in use */
u32 m562_BowserFlame(u32 k)
{
    s32 i;
    u32 f;

    for (i = 0; m562FlameOn && i < M562_FLAMES; i++) {
        f = (PpcBufAddr(&m562FlamePpc, M562_FLAMES * 84u) + (uint32_t)i * 84u);
        if (S32AT(f, 12) == 0 && S32AT(f, 8) == 0) {
            S32AT(f, 8) = 1;
            F32AT(f, 32) = F32AT(k, 68);
            F32AT(f, 36) = F32AT(k, 72);
            F32AT(f, 40) = F32AT(k, 76);
            F32AT(f, 44) = F32AT(k, 52);
            return f;
        }
    }
    return 0;
}

/* 15554: 1 = one of ours, without a sound of its own (thirty of them would take every voice) */
s32 m562_BowserQuiet(u32 f)
{
    return m562FlamePpc != 0 && f >= m562FlamePpc && f < m562FlamePpc + M562_FLAMES * 84u;
}

/* 14190, after MP5's six */
void m562_BowserFlames(void)
{
    s32 i;
    u32 f;

    for (i = 0; m562FlameOn && i < M562_FLAMES; i++) {
        f = (PpcBufAddr(&m562FlamePpc, M562_FLAMES * 84u) + (uint32_t)i * 84u);
        S32AT(f, 20) = S32AT(M562M, 4);
        m562_BowserFlameStep(f, M562M);
        /* most of the thirty wait most of the time: those cost nothing to draw */
        if (S32AT(f, 12) == 0) {
            Hu3DModelAttrSet(S16AT(f, 28), HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(S16AT(f, 28), HU3D_ATTR_DISPOFF);
        }
    }
}

/* 140E4: the Mechakoopas go away */
void m562_BowserFlamesKill(void)
{
    s32 i;

    for (i = 0; m562FlameOn && i < M562_FLAMES; i++) {
        m562_BowserFlameKill((PpcBufAddr(&m562FlamePpc, M562_FLAMES * 84u) + (uint32_t)i * 84u));
    }
    m562FlameOn = 0;
}

static void m562Koopas(void)
{
    s32 i, n, best;
    u32 k;
    f32 d, low;

    m562X = bpClamp(m562X + bp.sx * M562_MARK_SPEED, -600.0f, 600.0f);
    m562Z = bpClamp(m562Z + bp.sz * M562_MARK_SPEED, -480.0f, 480.0f);
    if ((bp.down & PAD_BUTTON_A) && m562Cool[0] == 0) {
        for (n = 0; n < M562_FIRE_NUM; n++) {
            best = -1;
            low = 1000000.0f;
            for (i = 0; i < M562_KOOPAS; i++) {
                k = M562K(i);
                d = bpDist(F32AT(k, 68) - m562X, F32AT(k, 76) - m562Z);
                if (S32AT(k, 12) != 0 && U16AT(k, 16) <= 3 && S16AT(k, 108) == 0 && d < low) {
                    low = d;
                    best = i;
                }
            }
            if (best >= 0) {
                S16AT(M562K(best), 108) = 1;
                m562Cool[0] = M562_FIRE_CD;
            }
        }
    }
    if ((bp.down & PAD_BUTTON_B) && m562Cool[1] == 0) {
        for (i = 0; i < M562_KOOPAS; i++) {
            k = M562K(i);
            if (S32AT(k, 12) != 0 && U16AT(k, 16) <= 3 && S16AT(k, 108) == 0) {
                S16AT(k, 108) = 1;
            }
        }
        m562Cool[1] = M562_ALL_CD;
    }
}

/* ---- phase 2 ---- */

static void m562RingPut(s32 i, const f32 *v)
{
    u32 r = M562RING(i);

    F32AT(r, 28) = v[0];
    F32AT(r, 32) = v[1];
    F32AT(r, 36) = v[2];
    F32AT(r, 44) = v[3];
}

static void m562RingGet(s32 i, f32 *v)
{
    u32 r = M562RING(i);

    v[0] = F32AT(r, 28);
    v[1] = F32AT(r, 32);
    v[2] = F32AT(r, 36);
    v[3] = F32AT(r, 44);
}

/* 18FC8, before MP5 moves the rings: it finds them where it left them */
void m562_BowserRingIn(void)
{
    s32 i;

    if (bp.state <= 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (!m562RingOn) {
            m562RingGet(i, m562Ring[i]);
            m562RingGet(i, m562Seen[i]);
        }
        m562RingPut(i, m562Ring[i]);
    }
    m562RingOn = 1;
}

/* and after */
void m562_BowserRingOut(void)
{
    s32 i;
    f32 *v, *n, dx, dz, d;

    if (bp.state <= 0) {
        return;
    }
    if (m562Hand() && (bp.down & (PAD_TRIGGER_L | PAD_TRIGGER_R))) {
        m562Pick = (m562Pick + ((bp.down & PAD_TRIGGER_R) ? 1 : 2)) % 3;
        Mp5HuAudFXPlay(2);
    }
    for (i = 0; i < 3; i++) {
        v = m562Seen[i];
        n = m562Ring[i];
        m562RingGet(i, n);
        v[1] = n[1];
        if (m562Hand() && i == m562Pick) {
            m562Away[i] = 1;
            v[0] = bpClamp(v[0] + bp.sx * M562_RING_SPEED, -575.0f, 575.0f);
            v[2] = bpClamp(v[2] + bp.sz * M562_RING_SPEED, -450.0f, 450.0f);
            v[3] = v[3] - bpClamp(bp.cz, -1.0f, 1.0f) * M562_RING_GROW;
            v[3] = v[3] < M562_RING_MIN ? M562_RING_MIN : v[3];
            if (v[3] > M562_RING_MAX) {
                /* MP5 can leave him one as big as 800 */
                v[3] = v[3] - M562_RING_CAP > M562_RING_MAX ? v[3] - M562_RING_CAP : M562_RING_MAX;
            }
        }
        else if (!m562Away[i]) {
            m562RingGet(i, v); /* exactly MP5's */
        }
        else {
            dx = n[0] - v[0];
            dz = n[2] - v[2];
            d = bpDist(dx, dz);
            if (d > M562_RING_CAP) {
                dx *= M562_RING_CAP / d;
                dz *= M562_RING_CAP / d;
            }
            else if (m562Abs(n[3] - v[3]) <= M562_RING_CAP) {
                m562Away[i] = 0;
            }
            v[0] += dx;
            v[2] += dz;
            v[3] += bpClamp(n[3] - v[3], -M562_RING_CAP, M562_RING_CAP);
        }
        m562RingPut(i, v);
    }
}

/* ---- phase 3 ---- */

static void m562Attack(u32 b, s32 what)
{
    U16AT(b, 6) = what;
    U16AT(b, 8) = 0;
    S16AT(b, 12) = 0;
    S16AT(b, 14) = 0;
    if (what == 6) {
        m562Jump = 0;
    }
}

/* BDA4, instead of his walk to the hero. 1 = done here */
s32 m562_BowserWalk(u32 b)
{
    f32 mag, v = F32AT(b, 120);

    if (!m562Hand()) {
        return 0;
    }
    S16AT(b, 12) = 180;
    mag = bpDist(bp.sx, bp.sz);
    mag = mag > 1.0f ? 1.0f : mag;
    if (mag > 0.05f) {
        F32AT(b, 68) = bpAngle(bp.sx, bp.sz);
        F32AT(b, 64) += bpDiff(F32AT(b, 68), F32AT(b, 64)) * 0.1f;
        F32AT(b, 84) += v * mag * m562Sin(F32AT(b, 64));
        F32AT(b, 92) += v * mag * m562Cos(F32AT(b, 64));
        F32AT(b, 100) = F32AT(b, 64);
        S16AT(b, 74) = 12;
    }
    else {
        S16AT(b, 74) = 0;
    }
    S32AT(b, 76) = 1;
    Hu3DMotionSpeedSet(S16AT(b, 32), S16AT(b, 74) == 12 ? 0.6f + 0.7f * mag : 1.0f);
    if ((bp.down & PAD_BUTTON_X) || m562Jump >= M562_JUMP_AUTO) {
        m562Attack(b, 6);
    }
    else if ((bp.down & PAD_BUTTON_A) && m562Cool[0] == 0) {
        m562Attack(b, 4);
        m562Cool[0] = 180 + 60 + M562_BREATH_CD;
    }
    else if ((bp.down & PAD_BUTTON_B) && m562Cool[1] == 0) {
        m562Attack(b, 5);
        m562Cool[1] = 60 + M562_CHARGE_CD;
    }
    return 1;
}

/* D404: where the fire breath turns to */
void m562_BowserSteer(u32 b)
{
    if (m562Hand()) {
        F32AT(b, 68) = bpDist(bp.sx, bp.sz) > 0.1f ? bpAngle(bp.sx, bp.sz) : F32AT(b, 64);
    }
}

/* DCC4: where he charges to */
void m562_BowserCharge(u32 b)
{
    f32 deg = F32AT(b, 64);

    if (!m562Hand()) {
        return;
    }
    if (bpDist(bp.sx, bp.sz) > 0.1f) {
        deg = bpAngle(bp.sx, bp.sz);
    }
    F32AT(b, 140) = F32AT(b, 84) + 1500.0f * m562Sin(deg);
    F32AT(b, 144) = F32AT(b, 88);
    F32AT(b, 148) = F32AT(b, 92) + 1500.0f * m562Cos(deg);
}

/* ---- phase 4 ---- */

/* how long he has to wait before the next attack: as in MP5, but the shock orb leaves the hero time to throw one */
static s32 m562Least(s32 st)
{
    s32 least = S16AT(M562G, 14);

    if (st == 5 && least < M562_SHOCK_WAIT) {
        least = M562_SHOCK_WAIT;
    }
    return least > 0 ? least : 1;
}

/* 11054, before he does something */
void m562_BowserGiant(u32 g)
{
    s32 st = U16AT(g, 4), least, u;
    uint32_t landAddr = m562S5 + 0x8D8u;

    if (bp.state <= 0) {
        return;
    }
    if (st != 7 && st != m562GState) {
        m562GState = st;
        m562Wait = 0;
    }
    if (U16AT(m562W, 12) == M562_ON && (st == 1 || st == 3 || st == 5)) {
        m562Wait++;
        least = m562Least(st);
        u = m562Wait >= least;
        if (!bp.com) {
            u = u && ((bp.down & PAD_BUTTON_A) || m562Wait >= least + M562_GIANT_AUTO);
        }
        S16AT(g, 8) = u ? 1 : 1000;
    }
    if (!m562Hand()) {
        if (st != 6) {
            F32AT(landAddr, 0) = 0.0f;
            F32AT(landAddr, 8) = -100.0f;
        }
        return;
    }
    m562X = bpClamp(m562X + bp.sx * M562_AIM_SPEED, -1000.0f, 1000.0f);
    m562Z = bpClamp(m562Z + bp.sz * M562_AIM_SPEED, -300.0f, 500.0f);
    if (st == 6 && S16AT(g, 292) < 3) {
        /* he can still aim it while it grows */
        F32AT(landAddr, 0) = bpClamp(m562X, -700.0f, 700.0f);
        F32AT(landAddr, 8) = bpClamp(m562Z, -200.0f, 400.0f);
    }
    if (st == 4) {
        /* MP5 swings the fire 45 degrees to both sides of this direction */
        f32 deg = bpClamp(bpAngle(m562X - F32AT(g, 88), m562Z - F32AT(g, 96)), -60.0f, 60.0f);

        F32AT(m562S6, 0x7838) += bpDiff(deg, F32AT(m562S6, 0x7838)) * 0.03f;
    }
}

/* and after: he looks at his target, not at the hero */
void m562_BowserFace(u32 g)
{
    s32 st = U16AT(g, 4);

    if (m562Hand() && (st == 1 || st == 2 || st == 3 || st == 5)) {
        F32AT(g, 124) = bpClamp(bpAngle(m562X - F32AT(g, 88), m562Z - F32AT(g, 96)), -60.0f, 60.0f);
    }
}

/* 1183C: where an orb lands */
void m562_BowserOrb(u32 pos)
{
    if (m562Hand()) {
        F32AT(pos, 0) = m562X;
        F32AT(pos, 8) = m562Z;
    }
}

/* ---- the computer hero ---- */

static void m562Go(u32 pad, f32 x, f32 z, f32 v)
{
    f32 d = bpDist(x, z);

    if (d > 0.01f && v > 0.0f) {
        v = v > 1.0f ? 1.0f : v;
        S8AT(pad, 16) = (s8)(56.0f * v * x / d);
        S8AT(pad, 17) = (s8)(-56.0f * v * z / d);
    }
}

static void m562Press(u32 pad, s32 btn)
{
    U32AT(pad, 8) |= btn;
    U32AT(pad, 12) |= btn;
}

/* an incoming thing: does he react this time? The better he is, the more often */
static s32 m562React(s32 lvl)
{
    if (m562Think == 0) {
        m562Think = 40;
        m562See = frandmod(100) < (u32)(55 + lvl * 13);
    }
    return m562See;
}

static void m562Hero1(u32 pad, u32 p, s32 lvl)
{
    s32 i, best = -1;
    u32 k, f;
    f32 x = F32AT(p, 160), z = F32AT(p, 168), dx, dz, d, t, low = 1000000.0f, vy = F32AT(p, 196);

    for (i = 0; i < M562_KOOPAS; i++) {
        k = M562K(i);
        if (S32AT(k, 12) == 0 || U16AT(k, 16) > 3) {
            continue;
        }
        d = bpDist(F32AT(k, 68) - x, F32AT(k, 76) - z) + (S16AT(k, 108) >= 2 ? 500.0f : 0.0f);
        if (d < low) {
            low = d;
            best = i;
        }
    }
    if (best < 0) {
        return;
    }
    k = M562K(best);
    dx = F32AT(k, 68) - x;
    dz = F32AT(k, 76) - z;
    d = bpDist(dx, dz);
    if (F32AT(p, 164) > 1.0f) {
        /* in the air: come down on it */
        t = (vy + sqrtf(vy * vy + 3.0f * F32AT(p, 164))) / 1.5f;
        m562Go(pad, dx, dz, d / (t > 1.0f ? t : 1.0f) / 10.0f);
        if (vy > 0.0f && d > 60.0f) {
            U32AT(pad, 8) |= PAD_BUTTON_A;
        }
        return;
    }
    /* out of a flame's way */
    for (i = 0; i < 6 + M562_FLAMES; i++) {
        f = i < 6 ? M562M + 4360 + 84 * i : (PpcBufAddr(&m562FlamePpc, M562_FLAMES * 84u) + (uint32_t)(i - 6) * 84u);
        if ((i >= 6 && !m562FlameOn) || S32AT(f, 8) == 0) {
            continue;
        }
        t = bpDiff(bpAngle(x - F32AT(f, 32), z - F32AT(f, 40)), F32AT(f, 44));
        if (bpDist(x - F32AT(f, 32), z - F32AT(f, 40)) < 260.0f && m562Abs(t) < 40.0f && m562React(lvl)) {
            t = F32AT(f, 44) + (t >= 0.0f ? 90.0f : -90.0f);
            m562Go(pad, m562Sin(t), m562Cos(t), 1.0f);
            return;
        }
    }
    m562Go(pad, dx, dz, 1.0f);
    if (d < 230.0f && m562Act == 0) {
        m562Press(pad, PAD_BUTTON_A);
        m562Act = 12 + (3 - lvl) * 12;
    }
}

static void m562Hero2(u32 pad, u32 p, s32 lvl)
{
    static f32 last[3];
    s32 i, near = -1;
    u32 r;
    f32 x = F32AT(p, 160), z = F32AT(p, 168), s, v, low = 1000000.0f, dx = 0.0f, dz = 0.0f;

    if (F32AT(p, 164) > 0.0f && F32AT(p, 196) > 0.0f) {
        U32AT(pad, 8) |= PAD_BUTTON_A;
    }
    for (i = 0; i < 3; i++) {
        r = M562RING(i);
        s = bpDist(x - F32AT(r, 28), z - F32AT(r, 36)) - F32AT(r, 44);
        v = s - last[i];
        last[i] = s;
        if (F32AT(r, 32) > 90.0f || S32AT(r, 12) == 0) {
            continue;
        }
        if (m562Abs(s) < low) {
            low = m562Abs(s);
            near = i;
            dx = x - F32AT(r, 28);
            dz = z - F32AT(r, 36);
            if (s < 0.0f) {
                dx = -dx;
                dz = -dz;
            }
        }
        /* he needs five frames to be higher than the fire */
        if (F32AT(p, 164) <= 0.0f && m562Abs(s) < 200.0f && m562Abs(s) > 48.0f && s * v < 0.0f
            && m562Abs(s) - m562Abs(v) * 7.0f < 60.0f && m562React(lvl)) {
            m562Press(pad, PAD_BUTTON_A);
        }
    }
    if (near >= 0 && low < 170.0f) {
        m562Go(pad, dx, dz, 1.0f);
    }
    else if (bpDist(x, z) > 60.0f) {
        m562Go(pad, -x, -z, 0.6f);
    }
}

static void m562Hero3(u32 pad, u32 p, s32 lvl)
{
    u32 b = M562B, t, own = 0;
    s32 i, st = U16AT(b, 6), step = U16AT(b, 8);
    f32 x = F32AT(p, 160), z = F32AT(p, 168), bx = F32AT(b, 84), bz = F32AT(b, 92), d, v, high = -1000000.0f, a;

    d = bpDist(x - bx, z - bz);
    a = bpDiff(bpAngle(x - bx, z - bz), F32AT(b, 64));
    if (((st == 4 && step >= 1) || (st == 5 && step >= 2)) && m562Abs(a) < 45.0f && d < (st == 4 ? 520.0f : 1300.0f)
        && m562React(lvl)) {
        /* aside, to the side with more room */
        a = F32AT(b, 64) + (a >= 0.0f ? 90.0f : -90.0f);
        if (m562Abs(x + 200.0f * m562Sin(a)) > 560.0f || m562Abs(z + 200.0f * m562Cos(a)) > 440.0f) {
            a += 180.0f;
        }
        m562GoX = x + 250.0f * m562Sin(a);
        m562GoZ = z + 250.0f * m562Cos(a);
    }
    else if (m562Act == 0 || (st == 6 && step == 3 && S16AT(b, 14) == 16)) {
        m562Act = 24 + (3 - lvl) * 6;
        if (st == 6 && step == 3 && S16AT(b, 14) >= 16) {
            own = U32AT(b, 176); /* he comes down here */
        }
        for (i = 0; i < 20; i++) {
            t = M562TILE(i);
            if (U16AT(t, 4) > 2 || t == own) {
                continue;
            }
            /* a cracked tile, not too close to him. He has to jump on it once more */
            v = U16AT(t, 4) != 0 && own == 0 ? 900.0f : 0.0f;
            v -= bpDist(F32AT(t, 16) - x, F32AT(t, 24) - z) * (own ? 1.2f : 0.4f);
            d = bpDist(F32AT(t, 16) - bx, F32AT(t, 24) - bz);
            v -= d < 330.0f && own == 0 ? (330.0f - d) * 4.0f : 0.0f;
            v += frandmod(120);
            if (v > high) {
                high = v;
                m562GoX = F32AT(t, 16);
                m562GoZ = F32AT(t, 24);
            }
        }
    }
    d = bpDist(m562GoX - x, m562GoZ - z);
    if (d > 25.0f) {
        m562Go(pad, m562GoX - x, m562GoZ - z, d / 80.0f);
    }
}

static void m562Hero4(u32 pad, u32 p, s32 lvl)
{
    u32 g = M562G, o, hold = U32AT(p, 308);
    uint32_t landAddr = m562S5 + 0x8D8u;
    f32 x = F32AT(p, 160), z = F32AT(p, 168), dx, dz, d, a, ox, oz, low = 1000000.0f;
    s32 i, st, best = -1;

    if (F32AT(p, 164) > 0.0f && F32AT(p, 196) > 0.0f) {
        U32AT(pad, 8) |= PAD_BUTTON_A;
    }
    /* over the shock ring: it grows to 1400 in 60 frames */
    if (S16AT(g, 292) == 4) {
        d = bpDist(x - F32AT(landAddr, 0), z - F32AT(landAddr, 8)) - 1400.0f * S16AT(g, 294) / 60.0f;
        if (F32AT(p, 164) <= 0.0f && d < 260.0f && d > 0.0f && m562React(lvl)) {
            m562Press(pad, PAD_BUTTON_A);
        }
    }
    if (S16AT(g, 292) == 3 && bpDist(x - F32AT(landAddr, 0), z - F32AT(landAddr, 8)) < 320.0f) {
        m562Go(pad, x - F32AT(landAddr, 0) + 1.0f, z - F32AT(landAddr, 8), 1.0f);
        return;
    }
    /* out of the fire breath */
    if (U16AT(g, 4) == 4 && U16AT(g, 6) >= 1) {
        a = bpDiff(bpAngle(x - F32AT(g, 88), z - F32AT(g, 96)), F32AT(g, 120));
        if (m562Abs(a) < 26.0f && m562React(lvl)) {
            a = x > 850.0f ? -1.0f : (x < -850.0f ? 1.0f : (a >= 0.0f ? 1.0f : -1.0f));
            m562Go(pad, a, 0.25f, 1.0f);
            return;
        }
    }
    /* away from where an orb comes down, and from its blast */
    for (i = 0; i < 5; i++) {
        o = M562ORB(i);
        st = U16AT(o, 4);
        if (S32AT(o, 16) == 0 || o == hold) {
            continue;
        }
        if (st == 3 || st == 4) {
            ox = F32AT(o, st == 3 ? 92 : 56);
            oz = F32AT(o, st == 3 ? 100 : 64);
            if (bpDist(x - ox, z - oz) < 290.0f && m562React(lvl)) {
                m562Go(pad, x - ox + 1.0f, z - oz, 1.0f);
                return;
            }
        }
        else if (st >= 5 && st <= 7) {
            d = bpDist(F32AT(o, 56) - x, F32AT(o, 64) - z);
            if (d < low) {
                low = d;
                best = i;
            }
        }
    }
    if (U16AT(p, 4) == 2 && hold != 0) {
        /* to the edge in front of him, and throw */
        dx = F32AT(g, 88) - x;
        dz = -330.0f - z;
        if (bpDist(dx, dz) > 60.0f) {
            m562Go(pad, dx, dz, 1.0f);
        }
        else {
            m562Go(pad, F32AT(g, 88) - x, F32AT(g, 96) - z, 0.3f);
            if (m562Abs(bpDiff(F32AT(p, 144), 180.0f)) < 15.0f && m562Act == 0) {
                m562Press(pad, PAD_BUTTON_B);
                m562Act = 30;
            }
        }
        return;
    }
    if (best >= 0) {
        o = M562ORB(best);
        dx = F32AT(o, 56) - x;
        dz = F32AT(o, 64) - z;
        m562Go(pad, dx, dz, 1.0f);
        if (low < 120.0f && F32AT(p, 164) <= 0.0f && m562Act == 0
            && m562Abs(bpDiff(bpAngle(dx, dz), F32AT(p, 144))) < 40.0f) {
            m562Press(pad, PAD_BUTTON_B);
            m562Act = 20 + (3 - lvl) * 10;
        }
        return;
    }
    if (bpDist(x, z - 150.0f) > 80.0f) {
        m562Go(pad, -x, 150.0f - z, 0.6f);
    }
}

/* B110: the hero's controller was read; a computer hero has none */
void m562_BowserPad(u32 pad)
{
    u32 p = pad - 108;
    s32 who = S16AT(p, 20), lvl;

    if (bp.state <= 0 || who < 0 || who > 3 || !GWPlayerCfg[who].iscom) {
        return;
    }
    U32AT(pad, 8) = U32AT(pad, 12) = 0;
    S8AT(pad, 16) = S8AT(pad, 17) = 0;
    if (U16AT(m562W, 12) != M562_ON) {
        return;
    }
    lvl = GWPlayerCfg[who].diff;
    lvl = lvl < 0 ? 0 : (lvl > 3 ? 3 : lvl);
    if (m562Think > 0) {
        m562Think--;
    }
    if (m562Act > 0) {
        m562Act--;
    }
    switch (U16AT(m562W, 14)) {
        case 1: m562Hero1(pad, p, lvl); break;
        case 2: m562Hero2(pad, p, lvl); break;
        case 3: m562Hero3(pad, p, lvl); break;
        case 4: m562Hero4(pad, p, lvl); break;
    }
}

/* ---- every frame ---- */

/* 1330 */
void m562_BowserFrame(void)
{
    s32 phase = U16AT(m562W, 14), i;

    if (bp.state <= 0) {
        return;
    }
    bpPad();
    if (phase != m562Phase) {
        m562Phase = phase;
        m562Cool[0] = m562Cool[1] = 0;
        m562X = 0.0f;
        m562Z = 100.0f;
        m562Pick = 0;
        m562RingOn = 0;
        m562Away[0] = m562Away[1] = m562Away[2] = 0;
        m562Jump = 0;
        m562Wait = 0;
        m562GState = 0;
        m562Think = m562Act = 0;
        m562GoX = m562GoZ = 0.0f;
    }
    if (U16AT(m562W, 12) == M562_ON) {
        for (i = 0; i < 2; i++) {
            if (m562Cool[i] > 0) {
                m562Cool[i]--;
            }
        }
        if (phase == 3) {
            m562Jump++;
        }
        if (phase == 1 && m562Hand()) {
            m562Koopas();
        }
    }
    BowserModeLiveInfo(0, phase | (m562Pick << 3) | (m562Order[(phase - 1) & 3] << 5));
    BowserModeLiveInfo(1, (S16AT(M562P, 140) < 0 ? 0 : S16AT(M562P, 140)) | ((phase == 4 ? S16AT(M562G, 24) : 5) << 4));
    if (phase == 4) {
        i = U16AT(M562G, 4);
        BowserModeLiveInfo(2, i);
        BowserModeLiveInfo(3, i == 1 || i == 3 || i == 5 ? m562Wait >= m562Least(i) : 0);
    }
    else {
        BowserModeLiveInfo(2, (m562Cool[0] + 59) / 60);
        BowserModeLiveInfo(3, (m562Cool[1] + 59) / 60);
    }
}

/* the marker, the ring he holds, the target */
static void m562Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 phase = U16AT(m562W, 14);
    f32 v, w;

    if (!m562Hand()) {
        return;
    }
    v = 0.5f + 0.5f * m562Sin((GlobalCounter % 60) * 6.0f);
    bdBegin(mtx, 0);
    if (phase == 1) {
        bdColor(255, 60, 20, 70);
        bdDisc(m562X, 6.0f, m562Z, 80.0f, 0.0f);
        bdColor(255, 160, 40, 220);
        bdRing(m562X, 7.0f, m562Z, 74.0f + 8.0f * v, 90.0f + 8.0f * v);
        bdDisc(m562X, 7.0f, m562Z, 12.0f, 0.0f);
    }
    else if (phase == 2 && U16AT(M562R, 4) == 3) {
        w = m562Seen[m562Pick][3];
        bdBegin(mtx, 1);
        bdColor(255, 210, 60, 90 + (s32)(90.0f * v));
        bdRing(m562Seen[m562Pick][0], 6.0f, m562Seen[m562Pick][2], w - 46.0f, w + 46.0f);
        bdColor(255, 255, 200, 200);
        bdRing(m562Seen[m562Pick][0], 8.0f, m562Seen[m562Pick][2], w - 10.0f, w + 10.0f);
    }
    else if (phase == 4) {
        w = U16AT(M562G, 4) == 6 ? 130.0f : 90.0f;
        bdColor(255, 40, 40, 60);
        bdDisc(m562X, 6.0f, m562Z, w, 0.0f);
        bdColor(255, 90, 40, 230);
        bdRing(m562X, 8.0f, m562Z, w - 10.0f + 10.0f * v, w + 4.0f + 10.0f * v);
        bdDisc(m562X, 8.0f, m562Z, 14.0f, 0.0f);
    }
}

/* AC4, when everything is made */
void m562_BowserMake(void)
{
    s32 i;

    if (bp.state <= 0) {
        return;
    }
    for (i = 0; i < M562_FLAMES; i++) {
        m562_BowserFlameMake((PpcBufAddr(&m562FlamePpc, M562_FLAMES * 84u) + (uint32_t)i * 84u), M562M);
    }
    m562FlameOn = 1;
    bdCreate(m562Draw, 1, U32AT(m562W, 448) & 0xFFFF);
}

#ifdef __cplusplus
}
#endif
