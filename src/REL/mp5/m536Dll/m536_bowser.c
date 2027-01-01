#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Bill Blasters (m536), four heroes with their cannons around Bowser.
 *
 * The turning cannons, the Bullet Bills and the lava are Mario Party 5's own.
 *  - Bowser stands on a big gear in the middle. The four platforms are farther apart than in the original game, and the
 *    camera is higher.
 *  - The left stick turns him, A spits a fireball (1.5 s from one to the next). It takes one of a hero's three lives. A
 *    cannon that points at Bowser stops it. A Bullet Bill and a fireball that meet are both gone.
 *  - The heroes shoot with A as in the original game. Each Bullet Bill takes one of Bowser's 8 lives, then nothing can hurt
 *    him for a second: four at once count as one.
 *  - A Bullet Bill that hits a friend only stuns him.
 *  - All four out within 45 seconds: Bowser wins. Otherwise, or when he has no lives left, the heroes win.
 *
 * Read from the recompiled code (m536_recomp.c, .bss = s6): +0x14 step of the game (2 = it runs), +0xA04 the platforms (+16
 *  cannon, +18 base, +20 gear: the models all four are linked to), +0xA14 the camera (+16 place), +0xA98 list of the
 *  players: +24 number, +32 pad (-1 = the computer), +40 level, +48 place, +84 1 = out, +100 where the cannon looks, +104 how
 *  fast it turns, +112 lives, +116 frames he is hurt. A bullet: +28 whose, +36 place. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M536_WIDE 1.28f      /* how much farther apart the platforms are (1 = the original game) */
#define M536_TIME 2700       /* 45 seconds */
#define M536_HP 8
#define M536_COOL 90         /* 1.5 seconds */
#define M536_SAFE 65         /* frames after a hit in which nothing hurts him */
#define M536_BALL_SPEED 17.0f
#define M536_BLOCK 40.0f     /* degrees to each side in which a cannon stops a fireball */
#define M536_SCALE 0.8f
#define M536_GEAR 1.3f
#define M536_BALLS 4

typedef struct {
    s32 on;
    f32 x, z, vx, vz;
} M536BALL;

extern int Mp5HuAudFXPlay(int seId);

static u32 m536S6;
static s16 m536Gear = -1, m536Base = -1;
static M536BALL m536Ball[M536_BALLS];
static s32 m536T;
static s32 m536Step;
static s32 m536Hp;
static s32 m536Cool;
static s32 m536Safe;
static f32 m536Cam;
static s32 m536Won;          /* 1 the heroes, 2 Bowser */
static f32 m536Fall, m536FallV, m536FallR;
static s32 m536Aim = -1;
static s32 m536Pop[4];
static f32 m536PopX[4], m536PopZ[4];

s32 m536_BowserOn(void)
{
    return bpOn(536);
}

s32 m536_BowserTime(s32 frames)
{
    return bpOn(536) ? M536_TIME : frames;
}

/* 9E0C: how far a platform is from the middle */
f64 m536_BowserWide(f64 v)
{
    return bpOn(536) ? v * M536_WIDE : v;
}

/* the hero i, 0 = there is none */
static u32 m536Man(s32 i)
{
    u32 p;

    for (p = U32AT(m536S6, 0xA98); p != 0 && p != m536S6 + 0xA98; p = U32AT(p, 0)) {
        if (S32AT(p, 24) == i) {
            return p;
        }
    }
    return 0;
}

static f32 m536SpotX(s32 i)
{
    return (i & 1 ? 418.0f : -418.0f) * M536_WIDE;
}

static f32 m536SpotZ(s32 i)
{
    return (i & 2 ? 418.0f : -418.0f) * M536_WIDE;
}

static void m536PopAt(f32 x, f32 z)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m536Pop[i] == 0) {
            m536Pop[i] = 20;
            m536PopX[i] = x;
            m536PopZ[i] = z;
            return;
        }
    }
}

static void m536Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 f, s, c;

    if (!m536S6) {
        return;
    }
    bdBegin(mtx, 0);
    if (m536Step == 2) {
        /* where he looks, and when he can spit again */
        s = (f32)sin(pb.rot * 0.0174533f);
        c = (f32)cos(pb.rot * 0.0174533f);
        for (i = 0; i < 4; i++) {
            bdColor(255, 110 + i * 30, 30, m536Cool ? 60 : 200 - i * 35);
            bdDisc(s * (190.0f + 45.0f * i), 24.0f, c * (190.0f + 45.0f * i), 13.0f - 1.5f * i, 0.0f);
        }
        if (m536Cool > 0) {
            bdBar(mtx, 0.0f, 250.0f, -40.0f, 90.0f, 8.0f, 1.0f - m536Cool / (f32)M536_COOL, 255, 160, 40);
        }
        bdBar(mtx, 0.0f, 285.0f, -40.0f, 120.0f, 13.0f, m536Hp / (f32)M536_HP, 255, 60, 40);
        for (i = 1; i < M536_HP; i++) {
            bdBar(mtx, -120.0f + 240.0f * i / M536_HP, 286.0f, -39.0f, 1.5f, 13.0f, 1.0f, 20, 20, 20);
        }
    }
    bdBegin(mtx, 1);
    for (i = 0; i < M536_BALLS; i++) {
        if (m536Ball[i].on) {
            bdFireball(mtx, m536Ball[i].x, 85.0f, m536Ball[i].z, 40.0f, m536T);
        }
    }
    for (i = 0; i < 4; i++) {
        if (m536Pop[i] > 0) {
            f = 1.0f - m536Pop[i] / 20.0f;
            bdColor(255, 200, 80, (s32)(230.0f * (1.0f - f)));
            bdBall(mtx, m536PopX[i], 85.0f, m536PopZ[i], 40.0f + 90.0f * f);
        }
    }
}

static s16 m536Link(s16 from, f32 y, f32 scale, s32 layer)
{
    s16 mdl = Hu3DModelLink(from);

    if (mdl >= 0) {
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelLayerSet(mdl, layer);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelScaleSet(mdl, scale, scale, scale);
        Hu3DModelPosSet(mdl, 0.0f, y, 0.0f);
    }
    return mdl;
}

/* 6184, everything is there */
void m536_BowserMake(u32 s6)
{
    u32 lift;

    if (!bpOn(536)) {
        return;
    }
    m536S6 = s6;
    m536Hp = M536_HP;
    lift = U32AT(s6, 0xA04);
    if (lift) {
        m536Gear = m536Link(S16AT(lift, 20), 7.0f, M536_GEAR, 4);
        m536Base = m536Link(S16AT(lift, 18), -53.0f, M536_GEAR, 3);
    }
    pbCreate(M536_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 4);
    }
    pb.pos.y = 14.0f;
    bdCreate(m536Draw, 5, 1);
}

/* B4B0: this shot comes from a hero, so it only stuns a hero */
s32 m536_BowserFriend(s32 from)
{
    return bpOn(536) && from < 4;
}

static void m536Hurt(void)
{
    if (m536Safe > 0 || m536Hp <= 0 || m536Step != 2) {
        return;
    }
    m536Safe = M536_SAFE;
    m536Hp--;
    pbAct(BPM_HIT, 40, 0.0f, 1.2f);
    HuAudFXPlay(BOWSER_SE_UPSET);
}

/* EF4C, a Bullet Bill has moved. 1 = it hit something of Bowser's */
s32 m536_BowserShot(u32 bullet)
{
    s32 i;
    f32 x, z;

    if (!bpOn(536) || !m536S6 || m536Hp <= 0) {
        return 0;
    }
    x = F32AT(bullet, 36);
    z = F32AT(bullet, 44);
    for (i = 0; i < M536_BALLS; i++) {
        if (m536Ball[i].on && bpDist(m536Ball[i].x - x, m536Ball[i].z - z) < 85.0f) {
            m536Ball[i].on = 0;
            m536PopAt(x, z);
            return 1;
        }
    }
    if (bpDist(x, z) < 105.0f) {
        m536Hurt();
        return 1;
    }
    return 0;
}

/* does this hero's cannon stop what comes from the middle? ahead = in so many frames */
static s32 m536Block(u32 p, f32 ahead)
{
    s32 i = S32AT(p, 24);
    f32 to = bpAngle(-m536SpotX(i), -m536SpotZ(i));

    to = bpDiff(F32AT(p, 100) + F32AT(p, 104) * ahead, to);
    return to < M536_BLOCK && to > -M536_BLOCK;
}

/* C6DC, a computer hero: 1 = he shoots now */
s32 m536_BowserCpu(u32 p)
{
    static const s32 wait[4] = { 60, 26, 14, 5 };
    static const f32 wide[4] = { 11.0f, 9.0f, 8.0f, 7.0f };
    s32 i = S32AT(p, 24), level = S32AT(p, 40) & 3;
    f32 to = bpDiff(F32AT(p, 100) + F32AT(p, 104) * 6.0f, bpAngle(-m536SpotX(i), -m536SpotZ(i)));

    if (m536Safe > 40 || to > wide[level] || to < -wide[level]) {
        return 0;
    }
    return frandmod(100) >= wait[level];
}

/* the computer: somebody whose cannon will look away when the fireball gets there */
static void m536Com(void)
{
    s32 i, k;
    f32 to, d, best = 1000.0f, fly = bpDist(m536SpotX(0), m536SpotZ(0)) / M536_BALL_SPEED;
    u32 p;

    if (m536Cool > 30) {
        return;
    }
    if ((m536T & 15) == 0 || m536Aim < 0) {
        m536Aim = -1;
        for (i = 0; i < 4; i++) {
            p = m536Man(i);
            if (!p || U8AT(p, 84) || S32AT(p, 116) > (s32)fly) {
                continue;
            }
            to = bpAngle(m536SpotX(i), m536SpotZ(i));
            d = bpDiff(to, pb.rot);
            d = d < 0.0f ? -d : d;
            if (m536Block(p, fly + m536Cool + d / 9.0f)) {
                d += 200.0f;
            }
            if (d < best) {
                best = d;
                m536Aim = i;
            }
        }
    }
    if (m536Aim < 0) {
        return;
    }
    i = m536Aim;
    d = bpDist(m536SpotX(i), m536SpotZ(i));
    bp.sx = m536SpotX(i) / d;
    bp.sz = m536SpotZ(i) / d;
    to = bpDiff(bpAngle(bp.sx, bp.sz), pb.rot);
    p = m536Man(i);
    k = p != 0 && m536Block(p, fly);
    if (to < 5.0f && to > -5.0f && m536Cool == 0 && frandmod(k ? 90 : 9) == 0) {
        bp.down = PAD_BUTTON_A;
    }
}

static void m536Play(void)
{
    s32 i, live = 0;
    f32 s, c;
    u32 p;

    bpPad();
    if (bp.com) {
        m536Com();
    }
    if (m536Cool > 0) {
        m536Cool--;
    }
    if (m536Safe > 0) {
        m536Safe--;
        pbShow(m536Safe == 0 || (m536Safe & 4));
    }
    if (bpDist(bp.sx, bp.sz) > 0.3f) {
        pb.rot += bpClamp(bpDiff(bpAngle(bp.sx, bp.sz), pb.rot), -9.0f, 9.0f);
    }
    s = (f32)sin(pb.rot * 0.0174533f);
    c = (f32)cos(pb.rot * 0.0174533f);
    if ((bp.down & PAD_BUTTON_A) && m536Cool == 0 && m536Hp > 0) {
        for (i = 0; i < M536_BALLS; i++) {
            if (m536Ball[i].on == 0) {
                m536Ball[i].on = 1;
                m536Ball[i].x = s * 100.0f;
                m536Ball[i].z = c * 100.0f;
                m536Ball[i].vx = s * M536_BALL_SPEED;
                m536Ball[i].vz = c * M536_BALL_SPEED;
                m536Cool = M536_COOL;
                pbAct(BPM_PUNCH, 26, 16.0f, 1.7f);
                HuAudFXPlay(BOWSER_SE_GRUNT);
                break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        p = m536Man(i);
        if (p) {
            if (U8AT(p, 84)) {
                BowserModeHeroOut(i);
            }
            live |= (U8AT(p, 84) ? 0 : S32AT(p, 112) & 3) << (i * 2);
        }
    }
    BowserModeLiveInfo(0, m536Hp);
    BowserModeLiveInfo(1, live);
}

/* 62D0, every frame. step: 2 = the game runs */
void m536_BowserFrame(s32 step)
{
    s32 i;
    f32 f;
    u32 cam;
    Point3d pos, up, at;

    if (!bpOn(536) || !m536S6) {
        return;
    }
    m536T++;
    m536Step = step;
    for (i = 0; i < 4; i++) {
        if (m536Pop[i] > 0) {
            m536Pop[i]--;
        }
    }
    for (i = 0; i < M536_BALLS; i++) {
        if (m536Ball[i].on) {
            m536Ball[i].x += m536Ball[i].vx;
            m536Ball[i].z += m536Ball[i].vz;
            if (bpDist(m536Ball[i].x, m536Ball[i].z) > 1300.0f || step > 3) {
                m536Ball[i].on = 0;
            }
        }
    }
    if (step == 2) {
        /* the camera goes up: the platforms are farther apart */
        cam = U32AT(m536S6, 0xA14);
        if (m536Cam < 1.0f && cam) {
            m536Cam += 1.0f / 50.0f;
            f = bpClamp(m536Cam, 0.0f, 1.0f);
            f = 1.0f + (M536_WIDE - 1.0f) * f * f * (3.0f - 2.0f * f);
            F32AT(cam, 16) = 0.0f;
            F32AT(cam, 20) = 1700.0f * f;
            F32AT(cam, 24) = 480.0f * f;
            pos.x = F32AT(cam, 16);
            pos.y = F32AT(cam, 20);
            pos.z = F32AT(cam, 24);
            up.x = F32AT(cam, 28);
            up.y = F32AT(cam, 32);
            up.z = F32AT(cam, 36);
            at.x = F32AT(cam, 40);
            at.y = F32AT(cam, 44);
            at.z = F32AT(cam, 48);
            Hu3DCameraPosSet(1, pos.x, pos.y, pos.z, up.x, up.y, up.z, at.x, at.y, at.z);
        }
        m536Play();
    }
    else if (m536Won == 0) {
        pbShow(1);
    }
    if (m536Won == 1) {
        /* off the gear, into the lava */
        m536FallV -= 0.9f;
        m536Fall += m536FallV;
        m536FallR += 9.0f;
        pb.pos.y = 14.0f + m536Fall;
        pb.pos.z += 7.0f;
        if (pb.pos.y < -900.0f) {
            m536FallV = 0.0f;
            pbShow(0);
        }
    }
    else if (m536Won == 2) {
        pb.rot += bpClamp(bpDiff(0.0f, pb.rot), -6.0f, 6.0f);
    }
    pbPut();
    if (m536Won == 1 && pb.mdl >= 0) {
        Hu3DModelRotSet(pb.mdl, m536FallR, pb.rot, 0.0f);
    }
    if (m536Gear >= 0) {
        Hu3DModelRotSet(m536Gear, 0.0f, pb.rot, 0.0f);
    }
}

/* 62D0: the place of the next hero a fireball gets, 0 = nobody (the game's own damage function does the rest) */
u32 m536_BowserBurn(void)
{
    s32 i, k;
    u32 p;

    if (!bpOn(536) || !m536S6 || m536Step != 2) {
        return 0;
    }
    for (k = 0; k < M536_BALLS; k++) {
        if (m536Ball[k].on == 0) {
            continue;
        }
        for (i = 0; i < 4; i++) {
            p = m536Man(i);
            if (!p || U8AT(p, 84) || S32AT(p, 112) <= 0) {
                continue;
            }
            if (bpDist(m536Ball[k].x - m536SpotX(i), m536Ball[k].z - m536SpotZ(i)) > 125.0f) {
                continue;
            }
            m536Ball[k].on = 0;
            m536PopAt(m536Ball[k].x, m536Ball[k].z);
            if (m536Block(p, 0.0f)) {
                Mp5HuAudFXPlay(2002);
                break;
            }
            return p + 48;
        }
    }
    return 0;
}

/* AC40: -1 = not this mode, 1 = the game is over */
s32 m536_BowserOver(void)
{
    s32 i, n = 0;
    u32 p;

    if (!bpOn(536) || !m536S6) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        p = m536Man(i);
        if (p && U8AT(p, 84) == 0) {
            n++;
        }
    }
    return n == 0 || m536Hp <= 0;
}

/* ACD4, the prizes: 10 for all four when Bowser hasn't got them. v = what the game would write */
s32 m536_BowserPay(s32 v)
{
    s32 i;
    u32 p;

    if (!bpOn(536)) {
        return v;
    }
    if (m536Won == 0) {
        m536Won = 2;
        for (i = 0; i < 4; i++) {
            p = m536Man(i);
            if (p && U8AT(p, 84) == 0) {
                m536Won = 1;
            }
        }
        m536Safe = 0;
        pbShow(1);
        pb.once = 0;
        if (m536Won == 1) {
            m536FallV = 21.0f;
            pbAct(BPM_HIT, 600, 0.0f, 1.0f);
            HuAudFXPlay(BOWSER_SE_UPSET);
        }
        else {
            pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
            HuAudFXPlay(BOWSER_SE_LAUGH);
        }
    }
    return m536Won == 1 ? 10 : 0;
}

/* ACD4 / AFF0: how many heroes are left. Here it doesn't matter if it is one or all of them */
s32 m536_BowserLeft(s32 n, s32 as)
{
    return bpOn(536) ? as : n;
}

#ifdef __cplusplus
}
#endif
