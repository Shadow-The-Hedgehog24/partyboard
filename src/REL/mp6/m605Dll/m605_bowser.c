#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Granite Getaway (m605), four heroes run away from Bowser.
 *
 * The cave, what lies in it, the way down and the wooden floor at the end are Mario Party 6's own. The boulder is Bowser,
 * rolled up in his giant shell.
 *  - Bowser mashes A: the faster he presses, the faster he rolls, up to a top speed a little over the heroes'. When he
 *    stops pressing he falls back.
 *  - B bounces him once: a rock breaks loose and falls in front of the first hero (the left stick says on which side). It
 *    costs him most of his speed, and it takes some seconds until he can do it again.
 *  - The heroes all run at the same speed, only left, right and jump count. A clean jump over something gives a short push
 *    (a tenth of the lead), a fall costs a fifth of it.
 *  - After he has rolled over somebody he is slow for a second.
 *  - He wins when all four are flat before the wooden floor. The heroes win when somebody gets there.
 *
 * Read from the recompiled code (m605_recomp.c, .bss = s6): +0x30 the boulder (+20 model (s16), +44 place, +56 radius 450,
 *  +176 speed, +188 what it does now (three words, the last one is a function), +200 1 = on the floor), +0x34 its z,
 *  +0x3C seconds, +0x48 the camera, +0xD4 step of the game (2 = it runs). A hero: +20 bits (0x20 flat, 0x08 jump now,
 *  0xC0 on the floor), +40 place, +52 radius, +124 speed, +168 what he does (+4: 3 jumps, 4 falls, 5 runs, 8
 *  trips, 9 lies there), +172 (first word: his number), +176 the walls and logs around him (+16 of it: 0 = he trips).
 *  The game never lets a hero be more than 1200 in front of the boulder's middle. The cave is 46000 long. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_shell.h"

/* tuning (Kyle can change these after playtesting) */
#define M605_RUN 17.0f        /* the heroes, a frame: about 45 seconds for the cave */
#define M605_BACK -1.0f       /* he doesn't press: so much slower than they are */
#define M605_TOP 0.5f         /* he mashes as fast as he can: so much faster */
#define M605_PRESS 0.13f      /* one press, 1 = top speed */
#define M605_LOSE 0.0115f     /* and what he loses in a frame: about 5 presses a second keep it */
#define M605_PUSH 70.0f       /* a clean jump */
#define M605_PUSH_TIME 30
#define M605_LIE 12.0f        /* a hero who has tripped still slides so fast: about 140 lost */
#define M605_SLOW -1.6f       /* after a bounce and after somebody was squashed */
#define M605_SLOW_TIME 60
#define M605_BOUNCE 22.0f     /* speed up */
#define M605_BOUNCE_COOL 300
#define M605_ROCKS 3
#define M605_ROCK_FALL 45     /* frames from the ceiling */
#define M605_ROCK_AHEAD 520.0f /* he has so much way left when it is down */
#define M605_ROCK_WIDE 88.0f
#define M605_CAVE 46000.0f

typedef struct {
    s16 mdl[2]; /* the game's own model class writes the first one */
    s32 time;   /* 0 = free, then frames since it broke loose */
    HuVecF pos;
} M605ROCK;

typedef void (*M605MDL)(void *model, u32 data);
typedef u32 (*M605LINE)(u32 mesh, void *out, HuVecF *from, HuVecF *to);
typedef u32 (*M605BALL)(f32 *ball);
typedef void (*M605SHAKE)(u32 cam, f64 much, f64 seconds);

static u32 m605S6;
static u32 m605Roll;          /* the boulder's function for "it rolls" */
static u32 m605MdlMake;
static u32 m605Line;
static u32 m605Ball;
static u32 m605Shake;
static u32 m605ScratchPpc;
static s32 m605T;
static f32 m605Mash;          /* 0..1 */
static s32 m605Slow;
static s32 m605Cool;
static s32 m605InAir;
static s32 m605Flat;          /* how many are flat, a bit each */
static s32 m605Won;
static s32 m605Rolls;
static u32 m605Man[4];
static s32 m605Over[4];       /* in this jump there was something under him */
static s32 m605Was[4];        /* what he did in the last frame */
static s32 m605Push[4];
static M605ROCK m605Rock[M605_ROCKS];

s32 m605_BowserOn(void)
{
    return bpOn(605);
}

s32 m605_BowserWon(void)
{
    return bpOn(605) && m605Won;
}

/* the floor of the cave */
static f32 m605Floor(f32 z)
{
    f32 k = bpClamp((z - 35700.0f) / 1200.0f, 0.0f, 1.0f);

    return -700.0f * k;
}

/* the hero who is the farthest in front, -1 = nobody is left */
static s32 m605First(void)
{
    s32 i, best = -1;

    for (i = 0; i < 4; i++) {
        if (m605Man[i] && !(m605Flat & (1 << i)) && (best < 0 || F32AT(m605Man[i], 48) > F32AT(m605Man[best], 48))) {
            best = i;
        }
    }
    return best;
}

static void m605Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    u32 b;
    f32 f;

    if (!m605S6 || U32AT(m605S6, 0xD4) != 2) {
        return;
    }
    b = U32AT(m605S6, 0x30);
    bdBegin(mtx, 0);
    for (i = 0; i < M605_ROCKS; i++) {
        if (m605Rock[i].time > 0 && m605Rock[i].time < M605_ROCK_FALL) {
            /* it comes down here */
            f = m605Rock[i].time / (f32)M605_ROCK_FALL;
            bdColor(0, 0, 0, 60 + (s32)(110.0f * f));
            bdDisc(m605Rock[i].pos.x, m605Rock[i].pos.y + 4.0f, m605Rock[i].pos.z, 40.0f + 45.0f * f, 0.0f);
            bdColor(255, 50, 20, 220);
            bdRing(m605Rock[i].pos.x, m605Rock[i].pos.y + 5.0f, m605Rock[i].pos.z, 88.0f, 100.0f);
        }
    }
    for (i = 0; i < 4; i++) {
        if (m605Push[i] > 0 && m605Man[i]) {
            f = m605Push[i] / (f32)M605_PUSH_TIME;
            bdColor(120, 255, 120, (s32)(220.0f * f));
            bdRing(F32AT(m605Man[i], 40), m605Floor(F32AT(m605Man[i], 48)) + 5.0f, F32AT(m605Man[i], 48) - 30.0f, 60.0f + 40.0f * (1.0f - f),
                72.0f + 40.0f * (1.0f - f));
        }
    }
    if (m605Rolls) {
        /* over him: how fast he is, and the small one: the bounce */
        f = F32AT(b, 48) + 540.0f;
        bdBar(mtx, F32AT(b, 44), f, F32AT(b, 52), 330.0f, 34.0f, m605Mash, 255, 140 - (s32)(110.0f * m605Mash), 20);
        bdBar(mtx, F32AT(b, 44), f - 44.0f, F32AT(b, 52), 200.0f, 18.0f, 1.0f - m605Cool / (f32)M605_BOUNCE_COOL, 240, 220, 60);
    }
}

void m605_BowserFns(u32 roll, u32 mdl, u32 line, u32 ball, u32 shake)
{
    m605Roll = roll;
    m605MdlMake = mdl;
    m605Line = line;
    m605Ball = ball;
    m605Shake = shake;
}

/* A90, the boulder is made */
void m605_BowserMake(u32 s6)
{
    s32 i;

    if (!bpOn(605)) {
        return;
    }
    m605S6 = s6;
    if (psCreate(450.0f, 0, 1)) {
        Hu3DModelAttrSet(S16AT(U32AT(s6, 0x30), 20), HU3D_ATTR_DISPOFF);
        for (i = 0; i < 2; i++) {
            if (ps.mdl[i] >= 0) {
                Hu3DModelShadowSet(ps.mdl[i]);
            }
        }
    }
    for (i = 0; i < M605_ROCKS; i++) {
        /* the three rocks of the game */
        PpcBufAddr(&m605ScratchPpc, 96u);
        PpcSth(m605ScratchPpc + 0u, (uint16_t)m605Rock[i].mdl[0]);
        PpcSth(m605ScratchPpc + 2u, (uint16_t)m605Rock[i].mdl[1]);
        PpcRunToPpcSync();
        PpcCallIndirect(m605MdlMake, m605ScratchPpc, (uint32_t)(0x400002 + i), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        PpcRunFromPpcSync();
        m605Rock[i].mdl[0] = (s16)PpcLha(m605ScratchPpc + 0u);
        m605Rock[i].mdl[1] = (s16)PpcLha(m605ScratchPpc + 2u);
        if (m605Rock[i].mdl[0] >= 0) {
            Hu3DModelAttrSet(m605Rock[i].mdl[0], HU3D_ATTR_DISPOFF);
            Hu3DModelCameraSet(m605Rock[i].mdl[0], 1);
        }
    }
    bdCreate(m605Draw, 5, 1);
}

static void m605RockDrop(void)
{
    s32 i, first = m605First();
    f32 x, z;
    M605ROCK *r = NULL;

    if (first < 0) {
        return;
    }
    for (i = 0; i < M605_ROCKS; i++) {
        if (m605Rock[i].time == 0) {
            r = &m605Rock[i];
        }
    }
    z = F32AT(m605Man[first], 48) + M605_RUN * M605_ROCK_FALL + M605_ROCK_AHEAD;
    if (r == NULL || r->mdl[0] < 0 || (z > 34600.0f && z < 37900.0f) || z > 45200.0f) {
        return; /* not on the way down, not at the end */
    }
    if (bp.sx > 0.3f || bp.sx < -0.3f) {
        x = bp.sx * 330.0f;
    }
    else {
        x = F32AT(m605Man[first], 40) + (f32)((s32)frandmod(161) - 80);
    }
    r->time = 1;
    r->pos.x = bpClamp(x, -380.0f, 380.0f);
    r->pos.z = z;
    r->pos.y = m605Floor(z);
    Hu3DModelRotSet(r->mdl[0], 0.0f, (f32)frandmod(360), 0.0f);
}

static void m605Rocks(f32 behind)
{
    s32 i;
    f32 f;
    M605ROCK *r;

    for (i = 0; i < M605_ROCKS; i++) {
        r = &m605Rock[i];
        if (r->time == 0) {
            continue;
        }
        if (r->pos.z < behind) { /* he has rolled over it */
            r->time = 0;
            Hu3DModelAttrSet(r->mdl[0], HU3D_ATTR_DISPOFF);
            continue;
        }
        if (r->time < M605_ROCK_FALL) {
            f = 1.0f - r->time / (f32)M605_ROCK_FALL;
            r->time++;
            f = 1.0f - (1.0f - f) * (1.0f - f);
            Hu3DModelPosSet(r->mdl[0], r->pos.x, r->pos.y + 1100.0f * f, r->pos.z);
            Hu3DModelAttrReset(r->mdl[0], HU3D_ATTR_DISPOFF);
            if (r->time == M605_ROCK_FALL) {
                Hu3DModelPosSet(r->mdl[0], r->pos.x, r->pos.y, r->pos.z);
                (PpcRunToPpcSync(), PpcCallIndirect(m605Shake, U32AT(m605S6, 0x48), 0, 0, 0, 0, 0, 0, 0, 7.0, 0.3, 0, 0, 0, 0, 0, 0), PpcRunFromPpcSync());
            }
        }
    }
}

/* 16CC, before the boulder moves */
void m605_BowserRoll(u32 b)
{
    s32 i, first;
    f32 rel, v;

    if (!bpOn(605) || !m605S6) {
        return;
    }
    m605T++;
    bpPad();
    if (m605Cool > 0) {
        m605Cool--;
    }
    if (m605Slow > 0) {
        m605Slow--;
    }
    for (i = 0; i < 4; i++) {
        if (m605Man[i] && !(m605Flat & (1 << i)) && (U8AT(m605Man[i], 20) & 0x20)) {
            m605Flat |= 1 << i;
            m605Slow = M605_SLOW_TIME;
            m605Mash *= 0.3f;
            BowserModeHeroOut(i);
            HuAudFXPlay(BOWSER_SE_LAUGH);
        }
    }
    m605Rocks(F32AT(b, 52) - 100.0f);
    BowserModeLiveInfo(0, 15 & ~m605Flat);
    BowserModeLiveInfo(1, (s32)(m605Mash * 100.0f));
    BowserModeLiveInfo(2, (M605_BOUNCE_COOL - m605Cool) * 100 / M605_BOUNCE_COOL);
    BowserModeLiveInfo(3, 0);
    m605Rolls = U32AT(b, 196) == m605Roll && U32AT(m605S6, 0xD4) == 2;
    if (!m605Rolls) {
        return;
    }
    if (bp.com) {
        bp.down = frandmod(12) == 0 ? PAD_BUTTON_A : 0;
        if (m605Cool == 0 && frandmod(150) == 0) {
            bp.down |= PAD_BUTTON_B;
        }
    }
    if (bp.down & PAD_BUTTON_A) {
        m605Mash += M605_PRESS;
    }
    m605Mash = bpClamp(m605Mash - M605_LOSE, 0.0f, 1.0f);
    if (m605InAir && U8AT(b, 200)) { /* he comes down again */
        m605InAir = 0;
        (PpcRunToPpcSync(), PpcCallIndirect(m605Shake, U32AT(m605S6, 0x48), 0, 0, 0, 0, 0, 0, 0, 14.0, 0.5, 0, 0, 0, 0, 0, 0), PpcRunFromPpcSync());
        HuAudFXPlay(BOWSER_SE_GRUNT);
        m605RockDrop();
    }
    if ((bp.down & PAD_BUTTON_B) && m605Cool == 0 && U8AT(b, 200) && F32AT(b, 52) < 43000.0f) {
        F32AT(b, 180) = M605_BOUNCE;
        U8AT(b, 200) = 0;
        m605InAir = 1;
        m605Cool = M605_BOUNCE_COOL;
        m605Slow = M605_SLOW_TIME;
        m605Mash *= 0.3f;
        HuAudFXPlay(BOWSER_SE_ROAR);
    }
    rel = m605Slow > 0 ? M605_SLOW : M605_BACK + (M605_TOP - M605_BACK) * m605Mash;
    first = m605First();
    if (first >= 0 && rel < 0.0f && F32AT(m605Man[first], 48) > F32AT(b, 52) + 1185.0f) {
        rel = 0.0f; /* the first one is as far away as the game allows */
    }
    v = M605_RUN + rel;
    F32AT(b, 184) += bpClamp(v - F32AT(b, 184), -0.25f, 0.25f);
}

/* 16CC, after it has moved: the shell goes where the boulder is */
void m605_BowserShell(u32 b)
{
    if (bpOn(605) && m605S6 && ps.mdl[0] >= 0) {
        psMtxPut(Hu3DData[S16AT(b, 20)].mtx);
    }
}

/* one of Bowser's rocks in front of a hero? */
static s32 m605RockAt(u32 p, f32 behind, f32 ahead, f32 wide)
{
    s32 i;
    f32 x, z;

    for (i = 0; i < M605_ROCKS; i++) {
        if (m605Rock[i].time < M605_ROCK_FALL) {
            continue;
        }
        x = m605Rock[i].pos.x - F32AT(p, 40);
        z = m605Rock[i].pos.z - F32AT(p, 48);
        if (z > behind && z < ahead && x < wide && x > -wide) {
            return 1;
        }
    }
    return 0;
}

/* 5FD8: he runs into it */
s32 m605_BowserTrip(u32 p)
{
    return bpOn(605) && m605RockAt(p, 0.0f, 75.0f, M605_ROCK_WIDE);
}

/* AF80: a computer hero should jump now */
s32 m605_BowserAhead(u32 p)
{
    return bpOn(605) && m605RockAt(p, 0.0f, 190.0f, M605_ROCK_WIDE + 15.0f);
}

/* 7B20, every hero, after he has decided what he does and before he moves */
void m605_BowserHero(u32 p)
{
    s32 i, what;
    HuVecF a, b, out[2];
    f32 ball[4];

    if (!bpOn(605) || !m605S6) {
        return;
    }
    i = S32AT(U32AT(p, 172), 0);
    if (i < 0 || i > 3) {
        return;
    }
    m605Man[i] = p;
    if ((U8AT(p, 20) & 0x20) || F32AT(p, 48) > M605_CAVE || U32AT(m605S6, 0xD4) != 2) {
        m605Push[i] = 0;
        return;
    }
    what = S32AT(U32AT(p, 168), 4);
    if (what == 3 || what == 4) {
        /* he flies: is there something under him? */
        a.x = b.x = F32AT(p, 40);
        a.y = b.y = m605Floor(F32AT(p, 48)) + 20.0f;
        a.z = F32AT(p, 48) - 20.0f;
        b.z = F32AT(p, 48) + 60.0f;
        ball[0] = a.x;
        ball[1] = a.y;
        ball[2] = F32AT(p, 48);
        ball[3] = 40.0f;
        { u32 hitB_ = 0, hitL_ = 0;
          PpcBufAddr(&m605ScratchPpc, 96u);
          PpcStfs(m605ScratchPpc + 0u, ball[0]); PpcStfs(m605ScratchPpc + 4u, ball[1]); PpcStfs(m605ScratchPpc + 8u, ball[2]); PpcStfs(m605ScratchPpc + 12u, ball[3]);
          VECAT(m605ScratchPpc, 16) = a; VECAT(m605ScratchPpc, 28) = b;
          PpcRunToPpcSync();
          hitB_ = PpcCallIndirect(m605Ball, m605ScratchPpc, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
          hitL_ = PpcCallIndirect(m605Line, U32AT(p, 176), m605ScratchPpc + 40u, m605ScratchPpc + 16u, m605ScratchPpc + 28u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
          PpcRunFromPpcSync(); (void)out;
          if (m605RockAt(p, -50.0f, 50.0f, M605_ROCK_WIDE) || (hitB_ & 0xFFu) || ((hitL_ & 0xFFu) && U16AT(U32AT(p, 176), 16) == 0)) {
              m605Over[i] = 1;
          } }
        if (0) {
            m605Over[i] = 1;
        }
    }
    else {
        if (m605Over[i] && what != 8 && what != 9 && (m605Was[i] == 3 || m605Was[i] == 4)) {
            m605Push[i] = M605_PUSH_TIME;
        }
        m605Over[i] = 0;
    }
    m605Was[i] = what;
    if (what == 3 || what == 4 || what == 5 || what == 8) {
        F32AT(p, 132) = M605_RUN;
        if (m605Push[i] > 0) {
            m605Push[i]--;
            F32AT(p, 132) = M605_RUN + M605_PUSH / M605_PUSH_TIME;
        }
        if (what == 8) {
            m605Push[i] = 0;
        }
    }
    else if (what == 9) {
        F32AT(p, 132) = M605_LIE;
    }
}

/* C34, the game is over: draw = nobody is left (or the time is up) */
void m605_BowserEnd(s32 draw)
{
    if (!bpOn(605)) {
        return;
    }
    m605Won = draw;
    HuAudFXPlay(draw ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
}

#ifdef __cplusplus
}
#endif
