#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Balloonatic (m723), Bowser swims before the boat, four cannons on it.
 *
 * Kyle's design: Bowser is on a rail in front of the boat. Stick left / right swims along it, up / down farther away or
 * closer: close he is easy to hit and a hit counts for more, but his fireballs arrive fast.
 *  - A spits a fireball at the cannon he is lined up with; it knocks that hero out. Heroes can shoot it in the air;
 *  - B dives (3 seconds at most, B again = up): nobody can hit him, bubbles show where he is;
 *  - X swims around to the other side of the boat: the camera goes up over the boat and turns with him. The turn ends
 *    in a swap nobody sees: from straight above, the boat's cannons in the opposite order without the turn look the
 *    same as the turned boat. Heroes keep their cannon but find it on the other side of the screen;
 *  - every hit fills a bar over his head; when it is full he goes under for 3 seconds and it is empty again.
 * Bowser wins when all four are out, the heroes win when one is left after 45 seconds. With no controller synced to
 * the app the computer plays Bowser.
 *
 * MP7's solo player (group 0) is one of the heroes and gets the fourth cannon: links of the third cannon's models,
 * tinted light blue. MP7's balloon barrel stays hidden, and the camera is our own while the game runs.
 *
 * Read from the recompiled code (m723_recomp.c), s6 = its work: +4 timer, +8 the game (+28 the intro is over, +29 the
 *  team has won, +30 the ending's picture), +16 the solo (+36 model), +20 +24 +28 the team (+28 seat, +30 which cannon,
 *  +32 port, +34 character, +36 model, +38 the model he sits on, +56 +60 stick, +64 pressed, +106 .., +112 crosshair,
 *  +116 its place, +128 its speed, +140 computer, +142 how good), +32 the barrel (+28 ten models, +48 place, +128 it can
 *  be hit), +36 +40 +44 the cannons (+28 foot, +30 seat, +32 the gun, +34 smoke, +36 which, +40 place, +64 16 shots);
 *  a shot: +38 it flies, +52 place, +76 speed, +88 how fast it falls, +92 it is in the sea, +96 it can hit.
 *  Code that looks up "my cannon" / "my player" does it by number, so the fourth is number 2 as well and takes the
 *  third one's place in the lists while his code runs (m723_BowserIn, m723_BowserBack).
 * Hooks in m723_recomp.c: A0 (time), 888 (the fourth), 9554 97A8 9E1C 9A60 (the solo's model), BE38 E338 (the fourth's
 * place in the lists), C268 (sticks), BA10 (how far the crosshair goes), DFD0 (how a shot flies), 12A0 (end, winner). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

/* tuning (Kyle can change these after playtesting) */
#define GAME_TIME 2700
#define BIG 2.6f            /* Bowser's size */
#define SINK (-300.0f)      /* how deep his feet are */
#define SPEED_SIDE 15.0f
#define SPEED_DEPTH 9.0f
#define NEAR_X 1150.0f      /* from the cannons */
#define FAR_X 1950.0f
#define FIRE_COOL 120
#define DIVE_LONG 180
#define DIVE_COOL 480
#define ROUND_COOL 600
#define SUNK_LONG 180
#define HITS_FAR 0.09f      /* of the bar, for one hit */
#define HITS_NEAR 0.17f
#define SPREAD 1.1f         /* four cannons need more room than three */

#define ROUND_UP 30
#define ROUND_TURN 40
#define ROUND_LONG (ROUND_UP * 2 + ROUND_TURN)

#define BALLS 4
#define TRAIL 24

#define SWIM 0
#define DIVE 1
#define SUNK 2
#define ROUND 3

extern u8 m723_GwPlayer7[];

typedef struct {
    s32 on;
    s32 time;
    s32 last;
    s32 who;
    HuVecF from;
    HuVecF pos;
} M723BALL;

static s32 m723State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m723S6;
static u32 m723Four;       /* the fourth hero */
static u32 m723FourGun;
static s16 m723FourId[3];
static HuVecF m723FourPos;
static u32 m723Keep[2];
static s32 m723Swapped;
static s32 m723Ready;
static s32 m723Flip;       /* he is on the other side: the cannons the other way round */
static HuVecF m723Mid;     /* the middle of the four cannons */
static f32 m723Gap;
static s32 m723Do;         /* SWIM .. ROUND */
static s32 m723Time;
static s32 m723Cool[3];    /* fire, dive, swim around */
static f32 m723Bar;
static s32 m723HitShow;
static f32 m723VelZ;
static M723BALL m723Ball[BALLS];
static HuVecF m723Trail[TRAIL];
static s32 m723TrailNo;
static s32 m723Out[4];     /* frames since a hero was knocked out */
static HuVecF m723OutPos[4];
static f32 m723Err[4][2];
static s32 m723CamT;
static HuVecF m723CamPos;
static HuVecF m723CamTo;
static s32 m723T;
static f32 m723ComZ;
static f32 m723ComX;

s32 m723_BowserOn(void)
{
    if (m723State == 0) {
        m723State = BowserModeMp7Take(723) ? 1 : -1;
        if (m723State > 0) {
            bsInit();
        }
    }
    return m723State > 0;
}

s32 m723_BowserTime(void)
{
    return m723_BowserOn() ? GAME_TIME : 1800;
}

static u32 m723Hero(s32 i)
{
    return i == 3 ? m723Four : U32AT(m723S6, 20 + i * 4);
}

static u32 m723Gun(s32 i)
{
    return i == 3 ? m723FourGun : U32AT(m723S6, 36 + i * 4);
}

static f32 m723GunZ(s32 i)
{
    s32 k = m723Flip ? 3 - i : i;

    return m723Mid.z + (k - 1.5f) * m723Gap;
}

static s32 m723AnyIn(void)
{
    return !m723Out[0] || !m723Out[1] || !m723Out[2] || !m723Out[3];
}

/* ---- the fourth cannon and its hero ---- */
s32 m723_BowserSeat(void)
{
    return bs.seat;
}

u32 m723_BowserGunIds(u32 s6)
{
    u32 gun = U32AT(s6, 44);
    s32 i;

    for (i = 0; i < 3; i++) {
        m723FourId[i] = Hu3DModelLink(S16AT(gun, 28 + i * 2));
        Hu3DModelLayerSet(m723FourId[i], Hu3DData[S16AT(gun, 28 + i * 2)].layerNo);
        Hu3DModelAmbSet(m723FourId[i], 0.7f, 1.1f, 1.7f);
    }
    { static u32 s_; return PpcSyncS16Array(&s_, m723FourId, 3u); }
}

u32 m723_BowserGunPos(u32 s6)
{
    m723FourPos.x = F32AT(U32AT(s6, 44), 40);
    m723FourPos.y = F32AT(U32AT(s6, 44), 44);
    m723FourPos.z = F32AT(U32AT(s6, 44), 48);
    { static u32 s_; return PpcSyncVec(&s_, &m723FourPos); }
}

void m723_BowserFourth(u32 s6, u32 gun, u32 hero)
{
    m723S6 = s6;
    m723FourGun = gun;
    m723Four = hero;
    if (hero) {
        S16AT(hero, 38) = m723FourId[1];
        U8AT(hero, 140) = bs.com ? 1 : 0;
        S16AT(hero, 142) = GWPlayerCfg[bs.seat].diff;
    }
    OSReport("m723 bowser: hero %d has the fourth cannon\n", bs.seat);
}

/* BE38, E338: the fourth is number 2 while his code runs */
void m723_BowserIn(u32 self)
{
    if (m723_BowserOn() && self != 0 && (self == m723Four || self == m723FourGun)) {
        m723Keep[0] = U32AT(m723S6, 28);
        m723Keep[1] = U32AT(m723S6, 44);
        U32AT(m723S6, 28) = m723Four;
        U32AT(m723S6, 44) = m723FourGun;
        m723Swapped = 1;
    }
}

void m723_BowserBack(void)
{
    if (m723Swapped) {
        U32AT(m723S6, 28) = m723Keep[0];
        U32AT(m723S6, 44) = m723Keep[1];
        m723Swapped = 0;
    }
}

/* the cannons in their places */
static void m723GunsPut(void)
{
    s32 i, k;
    u32 gun;

    for (i = 0; i < 4; i++) {
        gun = m723Gun(i);
        F32AT(gun, 40) = m723Mid.x;
        F32AT(gun, 44) = m723Mid.y;
        F32AT(gun, 48) = m723GunZ(i);
        for (k = 0; k < 2; k++) {
            { HuVecF gv_ = VECAT(gun, 40); Hu3DModelPosSetV(S16AT(gun, 28 + k * 2), &gv_); }
        }
    }
}

static void m723Setup(void)
{
    s32 i;
    f32 z, lo = 100000.0f, hi = -100000.0f;

    m723Ready = 1;
    m723Mid.x = m723Mid.y = 0.0f;
    for (i = 0; i < 3; i++) {
        z = F32AT(m723Gun(i), 48);
        lo = z < lo ? z : lo;
        hi = z > hi ? z : hi;
        m723Mid.x += F32AT(m723Gun(i), 40) / 3.0f;
        m723Mid.y += F32AT(m723Gun(i), 44) / 3.0f;
    }
    m723Mid.z = (lo + hi) * 0.5f;
    m723Gap = (hi - lo) * SPREAD / 3.0f;
    m723GunsPut();
    for (i = 0; i < 10; i++) {
        Hu3DModelAttrSet(S16AT(U32AT(m723S6, 32), 28 + i * 2), HU3D_ATTR_DISPOFF);
    }
    bb.pos.x = m723Mid.x + (NEAR_X + FAR_X) * 0.5f;
    bb.pos.y = SINK;
    bb.pos.z = m723Mid.z;
    bb.rot = -90.0f;
    m723ComX = bb.pos.x;
    m723ComZ = bb.pos.z;
    OSReport("m723 bowser: cannons at %d %d, z %d to %d\n", (s32)m723Mid.x, (s32)m723Mid.y, (s32)lo, (s32)hi);
}

/* ---- pictures ---- */
static void m723Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, age;
    f32 r;

    if (!m723Ready || MgSeqModeGet() >= 7) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < TRAIL; i++) {
        age = (m723TrailNo - 1 - i) % TRAIL;
        age = age < 0 ? age + TRAIL : age;
        if (m723Trail[i].y > 0.0f) {
            bdColor(235, 250, 255, 200 - age * 7);
            r = 34.0f + age * 5.0f;
            bdRing(m723Trail[i].x, 6.0f, m723Trail[i].z, r * 0.6f, r);
            bdColor(235, 250, 255, 120 - age * 4);
            bdDisc(m723Trail[i].x + (i % 3 - 1) * 40.0f, 5.0f, m723Trail[i].z + (i % 5 - 2) * 25.0f, r * 0.4f, 0.0f);
        }
    }
    if (m723Do == SWIM) {
        bdColor(255, 255, 255, 110);
        r = 260.0f + 14.0f * bdSin(m723T % 60, 60);
        bdRing(bb.pos.x, 6.0f, bb.pos.z, r - 30.0f, r);
        bdBar(mtx, bb.pos.x, SINK + 245.0f * BIG + 90.0f, bb.pos.z, 330.0f, 36.0f, m723Bar, 60, 170, 255);
    }
    bdBegin(mtx, 1);
    for (i = 0; i < BALLS; i++) {
        if (m723Ball[i].on) {
            u32 gun = m723Gun(m723Ball[i].who);

            bdFireball(mtx, m723Ball[i].pos.x, m723Ball[i].pos.y, m723Ball[i].pos.z, 60.0f, m723T);
            bdColor(255, 60, 20, (m723T & 8) ? 200 : 90);
            bdRing(F32AT(gun, 40), F32AT(gun, 44) + 6.0f, F32AT(gun, 48), 100.0f, 125.0f);
        }
    }
}

/* 9554: the model of MP7's solo player */
s32 m723_BowserModel(void)
{
    bbCreate(BIG, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bdCreate(m723Draw, 2, 1);
    return bb.mdl;
}

/* 9A60: TRUE = MP7 puts him where he belongs (the ending) */
s32 m723_BowserSolo(void)
{
    if (!m723_BowserOn()) {
        return 1;
    }
    if (m723S6 && U8AT(U32AT(m723S6, 8), 30) == 0) {
        return 0;
    }
    if (bb.scale > 1.0f) {
        bb.scale = 1.0f;
        Hu3DModelScaleSet(bb.mdl, 1.0f, 1.0f, 1.0f);
        bbShow(1);
        bbMotSet(m723AnyIn() ? BBM_IDLE : BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    return 1;
}

/* ---- the heroes ---- */
/* BA10: where the crosshair may go; its place is on the screen's far side, at Bowser's distance */
s32 m723_BowserAim(u32 pos)
{
    if (!m723_BowserOn()) {
        return 0;
    }
    F32AT(pos, 0) = bb.pos.x;
    F32AT(pos, 4) = F32AT(pos, 4) < 40.0f ? 40.0f : (F32AT(pos, 4) > 900.0f ? 900.0f : F32AT(pos, 4));
    F32AT(pos, 8) = F32AT(pos, 8) < m723Mid.z - 1000.0f ? m723Mid.z - 1000.0f
        : (F32AT(pos, 8) > m723Mid.z + 1000.0f ? m723Mid.z + 1000.0f : F32AT(pos, 8));
    return 1;
}

static f32 m723Clamp(f32 v, f32 max)
{
    return v > max ? max : (v < -max ? -max : v);
}

/* C268: the sticks of a hero, after MP7 read them */
void m723_BowserPads(u32 hero)
{
    s32 i, k, n = 0;
    f32 y, z, dy, dz;

    if (!m723_BowserOn() || !m723Ready) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (m723Hero(i) == hero) {
            n = i;
        }
    }
    if (m723Do == ROUND) {
        F32AT(hero, 56) = F32AT(hero, 60) = 0.0f;
        U16AT(hero, 64) = U16AT(hero, 66) = 0;
        return;
    }
    if (U8AT(hero, 140) != 1) {
        return;
    }
    /* the computer: the fireball that comes to him, else Bowser; it aims worse the easier it is */
    U16AT(hero, 64) = U16AT(hero, 66) = 0;
    if ((m723T + n * 11) % 45 == 0) {
        s32 miss = 190 - S16AT(hero, 142) * 45;

        m723Err[n][0] = frandmod(miss * 2) - miss;
        m723Err[n][1] = (frandmod(miss * 2) - miss) * 0.6f;
    }
    z = bb.pos.z + m723VelZ * 30.0f;
    y = 170.0f;
    k = m723Do == SWIM;
    for (i = 0; i < BALLS; i++) {
        if (m723Ball[i].on && m723Ball[i].who == n) {
            z = m723Ball[i].pos.z;
            y = m723Ball[i].pos.y;
            k = 1;
        }
    }
    dz = z + m723Err[n][0] - F32AT(hero, 124);
    dy = y + m723Err[n][1] - F32AT(hero, 120);
    F32AT(hero, 56) = m723Clamp((dz * 0.02f - F32AT(hero, 136) * 0.25f) * 22.4f, 56.0f);
    F32AT(hero, 60) = m723Clamp((dy * 0.02f - F32AT(hero, 132) * 0.25f) * 22.4f, 56.0f);
    if (k && dz < 90.0f && dz > -90.0f && dy < 90.0f && dy > -90.0f && frandmod(12) == 0) {
        U16AT(hero, 64) = PAD_BUTTON_A;
    }
}

/* DFD0: MP7's shots only fly well upward */
void m723_BowserShot(u32 shot)
{
    if (m723_BowserOn()) {
        F32AT(shot, 88) = 1.2f;
        F32AT(shot, 80) = (F32AT(shot, 44) - F32AT(shot, 56) + 435.0f * 1.2f) / 30.0f;
    }
}

/* BE38: TRUE = this hero is out and MP7 leaves him alone */
s32 m723_BowserHeroOut(u32 hero)
{
    s32 i;

    if (!m723_BowserOn() || !m723Ready || MgSeqModeGet() >= 7) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (m723Hero(i) == hero && m723Out[i]) {
            return 1;
        }
    }
    return 0;
}

static void m723KnockOut(s32 i)
{
    u32 hero = m723Hero(i), gun = m723Gun(i);

    if (m723Out[i]) {
        return;
    }
    m723Out[i] = 1;
    boOut(1 << S16AT(hero, 28));
    m723OutPos[i] = Hu3DData[S16AT(hero, 36)].pos;
    Hu3DModelAttrSet(S16AT(hero, 112), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(S16AT(gun, 32), HU3D_ATTR_DISPOFF);
    CharFXPlay(S16AT(hero, 34), 0x123);
    omVibrate(S16AT(hero, 28), 20, 12, 0);
    Mp7HuAudFXPlay(1445);
    OSReport("m723 bowser: hero %d is out\n", S16AT(hero, 28));
}

/* he flies off the boat behind him; at the end everybody is back for the picture */
static void m723OutRun(s32 mode)
{
    s32 i;
    f32 t;
    u32 hero;

    for (i = 0; i < 4; i++) {
        if (m723Out[i] == 0) {
            continue;
        }
        hero = m723Hero(i);
        if (mode >= 7) {
            Hu3DModelAttrReset(S16AT(hero, 36), HU3D_ATTR_DISPOFF);
            continue;
        }
        t = m723Out[i];
        if (m723Out[i] < 90) {
            m723Out[i]++;
            Hu3DModelPosSet(S16AT(hero, 36), m723OutPos[i].x - 7.0f * t, m723OutPos[i].y + 26.0f * t - 0.6f * t * t,
                m723OutPos[i].z + ((i & 1) ? 5.0f : -5.0f) * t);
            Hu3DModelRotSet(S16AT(hero, 36), t * 17.0f, 90.0f, t * 6.0f);
        }
        else {
            Hu3DModelAttrSet(S16AT(hero, 36), HU3D_ATTR_DISPOFF);
        }
    }
}

/* ---- the camera ---- */
static f32 m723Ease(f32 t)
{
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

static void m723Camera(s32 mode)
{
    HuVecF pos, to, up;
    f32 k, a;

    if (mode < 3 || U8AT(U32AT(m723S6, 8), 30) != 0) {
        m723CamPos = Hu3DCamera[0].pos;
        m723CamTo = Hu3DCamera[0].target;
        return;
    }
    if (m723CamT < 60) {
        m723CamT++;
    }
    pos.x = m723Mid.x - 1050.0f;
    pos.y = m723Mid.y + 850.0f;
    pos.z = m723Mid.z;
    to.x = m723Mid.x + 1300.0f;
    to.y = 80.0f;
    to.z = m723Mid.z;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    k = m723Ease(m723CamT / 60.0f);
    pos.x = m723CamPos.x + (pos.x - m723CamPos.x) * k;
    pos.y = m723CamPos.y + (pos.y - m723CamPos.y) * k;
    pos.z = m723CamPos.z + (pos.z - m723CamPos.z) * k;
    to.x = m723CamTo.x + (to.x - m723CamTo.x) * k;
    to.y = m723CamTo.y + (to.y - m723CamTo.y) * k;
    to.z = m723CamTo.z + (to.z - m723CamTo.z) * k;
    if (m723Do == ROUND) {
        a = 0.0f;
        if (m723Time < ROUND_UP) {
            k = m723Ease((f32)m723Time / ROUND_UP);
        }
        else if (m723Time < ROUND_UP + ROUND_TURN) {
            k = 1.0f;
            a = 3.14159265f * m723Ease((f32)(m723Time - ROUND_UP) / ROUND_TURN);
        }
        else {
            k = m723Ease((f32)(ROUND_LONG - m723Time) / ROUND_UP);
        }
        pos.x += (m723Mid.x - pos.x) * k;
        pos.y += (m723Mid.y + 3600.0f - pos.y) * k;
        to.x += (m723Mid.x - to.x) * k;
        to.y += (m723Mid.y - to.y) * k;
        up.y = 1.0f - k;
        up.x = k * (f32)cos(a);
        up.z = k * (f32)sin(a);
    }
    Hu3DCameraPerspectiveSet(1, 42.0f, 20.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSetV(1, &pos, &up, &to);
}

/* ---- Bowser ---- */
static void m723TrailAdd(f32 x, f32 z)
{
    m723Trail[m723TrailNo].x = x;
    m723Trail[m723TrailNo].y = 1.0f;
    m723Trail[m723TrailNo].z = z;
    m723TrailNo = (m723TrailNo + 1) % TRAIL;
}

static void m723Splash(void)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        m723TrailAdd(bb.pos.x + 190.0f * bdCos(i, 8), bb.pos.z + 190.0f * bdSin(i, 8));
    }
    Mp7HuAudFXPlay(1447);
}

static void m723DoSet(s32 what)
{
    m723Do = what;
    m723Time = 0;
}

/* the cannon he is lined up with, -1 = none that still has a hero */
static s32 m723Lined(void)
{
    s32 i, best = -1;
    f32 d, near = m723Gap * 0.8f;

    for (i = 0; i < 4; i++) {
        d = bb.pos.z - m723GunZ(i);
        d = d < 0.0f ? -d : d;
        if (!m723Out[i] && d < near) {
            near = d;
            best = i;
        }
    }
    return best;
}

static void m723Spit(void)
{
    s32 i, who = m723Lined();

    if (who < 0) {
        return;
    }
    for (i = 0; i < BALLS; i++) {
        M723BALL *ball = &m723Ball[i];

        if (!ball->on) {
            ball->on = 1;
            ball->time = 0;
            ball->last = 50 + (s32)(45.0f * (bb.pos.x - m723Mid.x - NEAR_X) / (FAR_X - NEAR_X));
            ball->who = who;
            ball->from.x = bb.pos.x - 130.0f;
            ball->from.y = SINK + 190.0f * BIG;
            ball->from.z = bb.pos.z;
            ball->pos = ball->from;
            m723Cool[0] = FIRE_COOL;
            bb.motNow = -1;
            bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 0.0f, 1.5f);
            m723HitShow = 45;
            Mp7HuAudFXPlay(1443);
            break;
        }
    }
}

static void m723BallRun(void)
{
    s32 i;
    f32 t;
    M723BALL *ball;
    u32 gun;

    for (i = 0; i < BALLS; i++) {
        ball = &m723Ball[i];
        if (!ball->on) {
            continue;
        }
        gun = m723Gun(ball->who);
        t = (f32)++ball->time / ball->last;
        ball->pos.x = ball->from.x + (F32AT(gun, 40) - ball->from.x) * t;
        ball->pos.z = ball->from.z + (F32AT(gun, 48) - ball->from.z) * t;
        ball->pos.y = ball->from.y + (F32AT(gun, 44) + 70.0f - ball->from.y) * t + ball->last * 14.0f * t * (1.0f - t);
        if (ball->time >= ball->last) {
            ball->on = 0;
            m723KnockOut(ball->who);
        }
    }
}

/* what the cannonballs hit */
static void m723ShotRun(void)
{
    s32 i, k, n;
    u32 gun, shot;
    f32 x, y, z;

    for (i = 0; i < 4; i++) {
        gun = m723Gun(i);
        for (k = 0; k < 16; k++) {
            shot = U32AT(gun, 64 + k * 4);
            if (shot == 0 || U8AT(shot, 38) == 0 || U8AT(shot, 92) != 0) {
                continue;
            }
            x = F32AT(shot, 52);
            y = F32AT(shot, 56);
            z = F32AT(shot, 60);
            if (m723Do == ROUND) {
                F32AT(shot, 56) = -20.0f;
                continue;
            }
            for (n = 0; n < BALLS; n++) {
                if (m723Ball[n].on && bbDist(bbDist(x - m723Ball[n].pos.x, y - m723Ball[n].pos.y), z - m723Ball[n].pos.z) < 130.0f) {
                    m723Ball[n].on = 0;
                    F32AT(shot, 56) = -20.0f;
                    Mp7HuAudFXPlay(1444);
                    break;
                }
            }
            if (m723Do == SWIM && y < SINK + 245.0f * BIG && y > 0.0f && x > bb.pos.x - 200.0f && x < bb.pos.x + 200.0f
                && z > bb.pos.z - 210.0f && z < bb.pos.z + 210.0f) {
                F32AT(shot, 56) = -20.0f;
                m723Bar += HITS_NEAR + (HITS_FAR - HITS_NEAR) * (bb.pos.x - m723Mid.x - NEAR_X) / (FAR_X - NEAR_X);
                bb.motNow = -1;
                bbMotSet(BBM_HIT, HU3D_MOTATTR_NONE, 0.0f, 1.6f);
                m723HitShow = 26;
                HuAudFXPlay(1469);
                if (m723Bar >= 1.0f) {
                    m723Splash();
                    m723DoSet(SUNK);
                }
            }
        }
    }
}

static void m723ComPlay(void)
{
    s32 i, n;

    if (m723T % 50 == 0 || (m723T % 10 == 0 && m723HitShow > 20)) {
        n = frandmod(4);
        for (i = 0; i < 4 && m723Out[n]; i++) {
            n = (n + 1) & 3;
        }
        m723ComZ = m723GunZ(n) + frandmod(160) - 80.0f;
        m723ComX = m723Mid.x + NEAR_X + frandmod((s32)(FAR_X - NEAR_X));
    }
    bb.sx = m723Clamp((m723ComZ - bb.pos.z) * 0.02f, 1.0f);
    bb.sz = m723Clamp((bb.pos.x - m723ComX) * 0.02f, 1.0f);
    if (m723Do == SWIM && bb.sx < 0.6f && bb.sx > -0.6f && frandmod(25) == 0) {
        bb.btn = PAD_BUTTON_A;
    }
    else if (m723Do == SWIM && m723Bar > 0.6f && frandmod(40) == 0) {
        bb.btn = PAD_BUTTON_B;
    }
    else if (frandmod(900) == 0) {
        bb.btn = PAD_BUTTON_X;
    }
}

static void m723Swim(void)
{
    f32 a, dx, dz, rate = m723Do == DIVE ? 1.4f : 1.0f;
    s32 i;

    m723Time++;
    for (i = 0; i < 3; i++) {
        if (m723Cool[i] > 0) {
            m723Cool[i]--;
        }
    }
    if (m723Do == ROUND) {
        /* around the back of the boat, only his shell above the water */
        a = 3.14159265f * m723Ease((f32)(m723Time - ROUND_UP / 2) / (ROUND_UP / 2 + ROUND_TURN));
        dx = bb.pos.x - m723Mid.x;
        dz = bb.pos.z - m723Mid.z;
        if (m723Time < ROUND_UP + ROUND_TURN) {
            f32 x = m723Mid.x + dx * (f32)cos(a) - dz * (f32)sin(a);
            f32 z = m723Mid.z + dx * (f32)sin(a) + dz * (f32)cos(a);

            if (m723Time % 3 == 0) {
                m723TrailAdd(x, z);
            }
            Hu3DModelPosSet(bb.mdl, x, -160.0f * BIG, z);
            Hu3DModelRotSet(bb.mdl, 50.0f, -90.0f - a * 57.29578f - 90.0f, 0.0f);
        }
        else if (m723Time == ROUND_UP + ROUND_TURN) {
            m723Flip ^= 1;
            m723GunsPut();
            for (i = 0; i < TRAIL; i++) {
                m723Trail[i].x = 2.0f * m723Mid.x - m723Trail[i].x;
                m723Trail[i].z = 2.0f * m723Mid.z - m723Trail[i].z;
            }
            bbPut();
        }
        if (m723Time >= ROUND_LONG) {
            m723Splash();
            m723DoSet(SWIM);
            m723Cool[2] = ROUND_COOL;
        }
        return;
    }
    dz = m723Clamp(bb.sx, 1.0f) * SPEED_SIDE * rate;
    m723VelZ += (dz - m723VelZ) * 0.15f;
    if (m723Do == SUNK) {
        m723VelZ = 0.0f;
        if (m723Time >= SUNK_LONG) {
            m723Bar = 0.0f;
            m723Splash();
            m723DoSet(SWIM);
        }
    }
    else {
        bb.pos.z += m723VelZ;
        bb.pos.x -= m723Clamp(bb.sz, 1.0f) * SPEED_DEPTH * rate;
        a = m723Gap * 2.0f;
        bb.pos.z = bb.pos.z < m723Mid.z - a ? m723Mid.z - a : (bb.pos.z > m723Mid.z + a ? m723Mid.z + a : bb.pos.z);
        bb.pos.x = bb.pos.x < m723Mid.x + NEAR_X ? m723Mid.x + NEAR_X : (bb.pos.x > m723Mid.x + FAR_X ? m723Mid.x + FAR_X : bb.pos.x);
    }
    if (m723Do == DIVE) {
        if (m723Time % 5 == 0) {
            m723TrailAdd(bb.pos.x, bb.pos.z);
        }
        if (m723Time >= DIVE_LONG || (m723Time > 25 && (bb.btn & PAD_BUTTON_B))) {
            m723Splash();
            m723DoSet(SWIM);
            m723Cool[1] = DIVE_COOL;
        }
    }
    else if (m723Do == SWIM) {
        if ((bb.btn & PAD_BUTTON_X) && m723Cool[2] == 0) {
            m723Splash();
            m723DoSet(ROUND);
            for (i = 0; i < BALLS; i++) {
                m723Ball[i].on = 0;
            }
        }
        else if ((bb.btn & PAD_BUTTON_B) && m723Cool[1] == 0) {
            m723Splash();
            m723DoSet(DIVE);
        }
        else if ((bb.btn & PAD_BUTTON_A) && m723Cool[0] == 0) {
            m723Spit();
        }
    }
    /* up and down in the water */
    dx = m723Do == SWIM ? SINK + 14.0f * bdSin(m723T % 90, 90) : -260.0f * BIG;
    bb.pos.y += (dx - bb.pos.y) * 0.16f;
    bb.rot = -90.0f + m723VelZ * 2.0f;
    if (m723HitShow > 0) {
        m723HitShow--;
    }
    else {
        bbMotSet(m723VelZ > 3.0f || m723VelZ < -3.0f ? BBM_WALK : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    bbPut();
}

/* 12A0, every frame; TRUE = the game is over */
s32 m723_BowserMain(u32 s6)
{
    s32 i, k, mode = MgSeqModeGet();
    u32 barrel;

    if (!m723_BowserOn() || m723Four == 0 || U32AT(s6, 32) == 0) {
        return 0;
    }
    m723S6 = s6;
    m723T++;
    if (!m723Ready) {
        m723Setup();
    }
    barrel = U32AT(s6, 32);
    U8AT(barrel, 128) = U8AT(barrel, 324) = U8AT(barrel, 436) = U8AT(barrel, 548) = 0;
    m723OutRun(mode);
    if (mode >= 7) {
        return 0;
    }
    bbPadRead();
    if (mode != 5) {
        bb.sx = bb.sz = 0.0f;
        bb.btn = 0;
    }
    else if (bb.com) {
        m723ComPlay();
    }
    m723Swim();
    m723Camera(mode);
    for (i = 0; i < 4; i++) {
        F32AT(m723Hero(i), 116) = bb.pos.x;
    }
    if (mode != 5) {
        return 0;
    }
    m723BallRun();
    m723ShotRun();
    k = 0;
    for (i = 0; i < 4; i++) {
        if (!m723Out[i]) {
            k |= 1 << S16AT(m723Hero(i), 28);
        }
    }
    BowserModeLiveInfo(0, (s32)(m723Bar * 100.0f));
    BowserModeLiveInfo(1, m723Do == DIVE ? 100 : (m723Cool[1] + 59) / 60);
    BowserModeLiveInfo(2, k);
    BowserModeLiveInfo(3, m723Do == SUNK ? 100 : (m723Cool[2] + 59) / 60);
    if (m723T % 120 == 0) {
        OSReport("m723 bowser: at %d %d, bar %d, in %x\n", (s32)bb.pos.x, (s32)bb.pos.z, (s32)(m723Bar * 100.0f), k);
    }
    return !m723AnyIn();
}

/* 12A0: who has won, for MP7's ending */
s32 m723_BowserTeamWon(s32 mp7)
{
    return m723_BowserOn() ? m723AnyIn() : mp7;
}

/* 12A0, in place of MP7's winner */
s32 m723_BowserResult(void)
{
    s32 i, won;

    if (!m723_BowserOn()) {
        return 0;
    }
    won = m723AnyIn();
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = won ? 10 : 0;
    }
    if (won) {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
    }
    else {
        MgSeqDrawSet();
    }
    OSReport("m723 bowser: %s\n", won ? "the heroes win" : "Bowser wins");
    return 1;
}

#ifdef __cplusplus
}
#endif
