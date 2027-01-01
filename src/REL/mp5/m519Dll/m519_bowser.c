#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Mario Mechs (m519), giant Bowser instead of the mech against four heroes on scooters.
 *
 * The arena, the scooters, the walls that break and all the damage are Mario Party 5's own.
 *  - Five views: Bowser top left, the 4th hero under him, the other three on the right. The lower left and the lower right
 *    view have the same size.
 *  - Bowser is the whole mech: the mech still walks and fights in the game's memory, but only he is drawn. The left stick
 *    walks and turns, L or R held = sidestep. A = fireball, held for 1.5 s = a big one that goes through walls. B = stomp
 *    with a shockwave, held for 1.5 s = a much wider one.
 *  - He has more health than the mech had, because there is one more hero.
 *  - All four scooters out within 60 seconds: Bowser wins. Otherwise, or when he has no health left, the heroes win.
 *
 * Read from the recompiled code (m519_recomp.c, .bss = s6). Four lists were made longer or moved by the hooks, so that a
 * fifth machine and a fifth view fit: +0xF8 the machines ([0] the mech, [1..4] scooters), +0x180 the riders, +0x1A0 the
 * gauges on the screen, +0x200 the cameras. Also +0x0 the mech is out, +0x4 all scooters are out, +0x38 the 44 shots.
 *  A machine: +0 state (0 waits, 1 plays, 2 out, 3 fades, 4 arrives), +8 its rider, +10 its nine models, +46 wait after a
 *  shot, +48 health, +50 what the gauge shows, +52 full health, +54 / +56 how long A / B is held, +80 speed, +132 place,
 *  +148 angle, +200 pressed, +202 held, +204 stick, +208 L and R. A shot: +4 it flies, +14 kind (0 small, 1 big, 2 wave,
 *  3 wide wave, 4 a scooter's), +20 its models, +36 place, +68 radius. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/esprite.h"
#include "game/process.h"

/* tuning (Kyle can change these after playtesting) */
#define M519_HP 140          /* the mech has 80, a scooter 40; a scooter's shot takes 1 */
#define M519_SIZE 0.95f      /* Bowser's height, 1 = as high as the mech */
#define M519_SPLIT 306.66f   /* the line between Bowser's view and the 4th hero's (= the one on the right) */

#define M519_VIEWS 0x1F
#define M519_SHOTS 44

extern void MgSeqWinnerSet(s16 char1, s16 char2, s16 char3, s16 char4);
extern s16 GwPlayerConf[];

s32 m519BowserN = 4;
u32 m519BowserCamsPpc;
u32 m519BowserStartPpc;
u32 m519BowserHudsPpc;
u32 m519BowserLinePpc;
u32 m519BowserPanPpc;         /* machines and views: 5 in Bowser Mode */
const u16 m519BowserCams[6] = { 1, 2, 4, 8, 16, 0 };
/* how far from the middle, where, looking where */
const f32 m519BowserStart[15] = {
    0.0f, 0.0f, 0.0f,
    1800.0f, 45.0f, 45.0f,
    1800.0f, 315.0f, 315.0f,
    1800.0f, 225.0f, 225.0f,
    1800.0f, 135.0f, 135.0f
};
/* the gauges: kind, x, y */
const struct {
    s16 kind, pad;
    f32 x, y;
} m519BowserHuds[5] = {
    { 0, 0, 128.0f, 346.0f },
    { 1, 0, 640.0f, 87.0f },
    { 2, 0, 640.0f, 240.5f },
    { 3, 0, 640.0f, 394.0f },
    { 3, 0, 352.0f, 394.0f }
};
/* the line-up at the end: nobody (Bowser is no rider), then the heroes */
const f32 m519BowserLine[5] = { 0.0f, -195.0f, -65.0f, 65.0f, 195.0f };
const s16 m519BowserPan[6] = { 64, 40, 56, 72, 88, 0 };

static u32 m519S6;
static u32 m519RiderPpc;    /* the rider of the mech: nobody */
static s16 m519Line = -1;    /* the line over the 4th hero's view */
static s16 m519Dot = -1;     /* the 4th hero on Bowser's radar */
static s32 m519T;
static s32 m519Hp;
static s32 m519Hurt;
static s32 m519Voice;
static s32 m519Slam;
static f32 m519SlamH;
static s32 m519Won;          /* 1 the heroes, 2 Bowser */
static s32 m519Stage;        /* the line-up at the end */
static s32 m519Out;
static s32 m519Aim = 1;
static s32 m519Down;

static u32 m519Mech(s32 i)
{
    return U32AT(m519S6, 0xF8 + i * 4);
}

/* A0, before anything is made */
s32 m519_BowserInit(void)
{
    s32 i;

    m519BowserN = 4;
    if (bpOn(519)) {
        m519BowserN = 5;
        PpcSyncS16Array(&m519BowserCamsPpc, (const int16_t *)m519BowserCams, 6u);
        PpcSyncF32Array(&m519BowserStartPpc, m519BowserStart, 15u);
        if (!m519BowserHudsPpc) { PpcSectionInit(&m519BowserHudsPpc, NULL, 5u * 12u); for (i = 0; i < 5; i++) { PpcSth(m519BowserHudsPpc + (uint32_t)i * 12u + 0u, (uint16_t)m519BowserHuds[i].kind); PpcSth(m519BowserHudsPpc + (uint32_t)i * 12u + 2u, 0u); PpcStfs(m519BowserHudsPpc + (uint32_t)i * 12u + 4u, m519BowserHuds[i].x); PpcStfs(m519BowserHudsPpc + (uint32_t)i * 12u + 8u, m519BowserHuds[i].y); } }
        PpcSyncF32Array(&m519BowserLinePpc, m519BowserLine, 5u);
        PpcSyncS16Array(&m519BowserPanPpc, m519BowserPan, 6u);
        for (i = 0; i < 4; i++) {
            GwPlayerConf[i * 5 + 3] = 1;
        }
    }
    return m519BowserN;
}

/* 28C: two more pictures of the game's own. which 0 = a line between two views, 1 = a dot for the radar */
void m519_BowserSprite(s32 which, s32 id)
{
    if (which == 0) {
        m519Line = (s16)id;
        espPriSet(m519Line, 500);
        espPosSet(m519Line, 128.0f, -100.0f);
    }
    else {
        m519Dot = (s16)id;
        espPriSet(m519Dot, 980);
        espDispOff(m519Dot);
    }
}

static f32 m519Mix(f32 a, f32 b, f32 t)
{
    return a + (b - a) * t;
}

/* D64: the views part. step 0 = not yet, 1..60 */
void m519_BowserView(s32 step)
{
    f32 t = (f32)sin(step * 1.5 * 0.01745329), w, h;

    if (m519BowserN != 5) {
        return;
    }
    if (step > 0) {
        w = m519Mix(640.0f, 320.0f, t);
        h = m519Mix(480.0f, M519_SPLIT, t);
        Hu3DCameraPerspectiveSet(1, 50.0f, 100.0f, 24000.0f, 1.2f * (w / 640.0f) / (h / 480.0f));
        Hu3DCameraViewportSet(1, 0.0f, 0.0f, w, h, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, 0, 0, (u32)w, (u32)h);
        espPosSet(m519Line, 128.0f, m519Mix(481.0f, M519_SPLIT - 1.0f, t));
    }
    Hu3DCameraPerspectiveSet(16, 50.0f, 100.0f, 24000.0f, 1.76253f);
    Hu3DCameraViewportSet(16, -44.0f - 320.0f * (1.0f - t), 286.66f, 364.0f, 193.33f, 0.0f, 1.0f);
    if (step > 0) {
        w = 320.0f * t;
        Hu3DCameraScissorSet(16, 0, (u32)M519_SPLIT, w < 8.0f ? 8 : (u32)w, 173);
    }
    else {
        Hu3DCameraScissorSet(16, 640, (u32)M519_SPLIT, 320, 173);
    }
}

/* the gauges of the two views on the left don't slide in: they would come across another view.
 * phase 0 it starts to slide in, 1 it is there, 2 it starts to slide out */
void m519_BowserHud(u32 hud, s32 phase)
{
    s32 i;

    if (m519BowserN != 5 || (S16AT(hud, 8) != 0 && S16AT(hud, 8) != 4)) {
        return;
    }
    if (phase == 1) {
        espDispOn(S16AT(hud, 10));
        return;
    }
    for (i = 0; i < 18; i++) {
        if (S16AT(hud, 10 + i * 2) != -1) {
            espDispOff(S16AT(hud, 10 + i * 2));
        }
    }
    if (S16AT(hud, 8) == 0 && m519Dot >= 0) {
        espDispOff(m519Dot);
    }
}

/* E2D4, every frame: the 4th hero on Bowser's radar, like the game does it for the other three */
void m519_BowserRadar(u32 hud)
{
    u32 a, b;
    f32 x, z, d, r, px, py;

    if (m519BowserN != 5 || m519Dot < 0 || !m519S6) {
        return;
    }
    a = m519Mech(0);
    b = m519Mech(4);
    x = F32AT(b, 132) - F32AT(a, 132);
    z = F32AT(b, 140) - F32AT(a, 140);
    d = bpDist(x, z) * 0.015f;
    r = (180.0f + bpAngle(x, z) - F32AT(a, 148)) * 0.0174533f;
    px = d * (f32)sin(r);
    py = d * (f32)cos(r);
    if (S16AT(b, 48) != 0 && d < 34.0f) {
        espPosSet(m519Dot, F32AT(hud, 48) + px - 84.0f, F32AT(hud, 52) + py - 16.0f);
        espZRotSet(m519Dot, F32AT(a, 148) - F32AT(b, 148));
        espDispOn(m519Dot);
    }
    else {
        espDispOff(m519Dot);
    }
}

static void m519NilDraw(HU3DMODEL *model, Mtx mtx)
{
}

static void m519Draw(HU3DMODEL *model, Mtx mtx)
{
    u32 a, p;
    s32 i, k;
    f32 s, c, r, d, y, mouth;

    if (!m519S6 || m519Stage) {
        return;
    }
    a = m519Mech(0);
    s = (f32)sin(F32AT(a, 148) * 0.0174533f);
    c = (f32)cos(F32AT(a, 148) * 0.0174533f);
    mouth = 185.0f * pb.scale;
    if (S16AT(a, 0) != 3) {
        bdBegin(mtx, 0);
        bdColor(0, 0, 0, 110);
        bdDisc(F32AT(a, 132), 6.0f, F32AT(a, 140), 85.0f * pb.scale, 0.0f);
    }
    bdBegin(mtx, 1);
    for (i = 0; i < M519_SHOTS; i++) {
        p = U32AT(m519S6, 0x38 + i * 4);
        if (!p || S32AT(p, 4) == 0) {
            continue;
        }
        k = S16AT(p, 14);
        if (k < 2) {
            /* out of his mouth, then down to where a scooter gets hit */
            d = bpDist(F32AT(p, 36) - F32AT(a, 132), F32AT(p, 44) - F32AT(a, 140));
            y = F32AT(p, 40) + (mouth - F32AT(p, 40)) * bpClamp(1.0f - d / 900.0f, 0.0f, 1.0f);
            bdFireball(mtx, F32AT(p, 36), y, F32AT(p, 44), k ? 105.0f : 48.0f, m519T + i * 3);
        }
        else if (k < 4) {
            r = F32AT(p, 68);
            bdColor(255, k == 3 ? 120 : 190, 40, 150);
            bdRing(F32AT(p, 36), 10.0f, F32AT(p, 44), r * 0.86f, r);
            bdColor(255, 230, 140, 90);
            bdRing(F32AT(p, 36), 11.0f, F32AT(p, 44), r * 0.7f, r * 0.8f);
        }
    }
    if (S16AT(a, 0) != 1) {
        return;
    }
    if (S16AT(a, 54) > 10) {
        r = bpClamp(S16AT(a, 54) / 90.0f, 0.0f, 1.0f);
        bdFireball(mtx, F32AT(a, 132) + s * 95.0f * pb.scale, mouth, F32AT(a, 140) + c * 95.0f * pb.scale,
            (r >= 1.0f ? 72.0f + 8.0f * (f32)sin(m519T * 0.6) : 18.0f + 46.0f * r), m519T);
    }
    if (S16AT(a, 56) > 10) {
        r = bpClamp(S16AT(a, 56) / 90.0f, 0.0f, 1.0f);
        bdColor(255, r >= 1.0f ? 90 : 190, 30, 90 + (s32)(100.0f * r));
        d = r >= 1.0f && (m519T & 4) ? 1.06f : 1.0f;
        bdRing(F32AT(a, 132), 9.0f, F32AT(a, 140), 185.0f * d, (190.0f + 90.0f * r) * d);
    }
}

/* the computer: walks up to the nearest scooter */
static void m519Com(u32 a)
{
    s32 i, near = 0;
    f32 x, z, d, to, best = 100000.0f;
    u32 m;

    for (i = 1; i < 5; i++) {
        m = m519Mech(i);
        if (S16AT(m, 48) <= 0 || S16AT(m, 0) != 1) {
            continue;
        }
        d = bpDist(F32AT(m, 132) - F32AT(a, 132), F32AT(m, 140) - F32AT(a, 140));
        if (i == m519Aim) {
            d -= 350.0f;
        }
        if (d < best) {
            best = d;
            near = i;
        }
    }
    if (near == 0) {
        return;
    }
    m519Aim = near;
    m = m519Mech(near);
    /* a little ahead of it */
    x = F32AT(m, 132) + (F32AT(m, 132) - F32AT(m, 156)) * 8.0f - F32AT(a, 132);
    z = F32AT(m, 140) + (F32AT(m, 140) - F32AT(m, 164)) * 8.0f - F32AT(a, 140);
    d = bpDist(x, z);
    to = bpDiff(bpAngle(x, z), F32AT(a, 148));
    S16AT(a, 204) = (s16)bpClamp(-to * 3.0f, -60.0f, 60.0f);
    S16AT(a, 206) = d > 600.0f && to < 60.0f && to > -60.0f ? 60 : 0;
    if (S16AT(a, 46) > 0) {
        return;
    }
    if (d < 430.0f && frandmod(24) == 0) {
        S16AT(a, 200) = PAD_BUTTON_B;
    }
    else if (to < 9.0f && to > -9.0f && frandmod(16) == 0) {
        S16AT(a, 200) = PAD_BUTTON_A;
    }
}

/* 4D40: Bowser's controller for the mech */
void m519_BowserPad(u32 a)
{
    s32 i, live = 0; /* 2 bits a hero: 0 out, 3 = nearly full health */
    u32 m;

    bpPad();
    S16AT(a, 200) = bp.down & (PAD_BUTTON_A | PAD_BUTTON_B);
    S16AT(a, 202) = bp.btn & (PAD_BUTTON_A | PAD_BUTTON_B);
    S16AT(a, 204) = bp.stk[0];
    S16AT(a, 206) = bp.stk[1];
    S16AT(a, 208) = (bp.btn & PAD_TRIGGER_L) ? 255 : 0;
    S16AT(a, 210) = (bp.btn & PAD_TRIGGER_R) ? 255 : 0;
    if (bp.com) {
        m519Com(a);
    }
    for (i = 1; i < 5; i++) {
        m = m519Mech(i);
        live |= (S16AT(m, 48) <= 0 ? 0 : (S16AT(m, 48) + 13) / 14) << ((i - 1) * 2);
        if (S16AT(m, 48) <= 0 && !(m519Out & (1 << i))) {
            m519Out |= 1 << i;
            BowserModeHeroOut(i - 1);
        }
    }
    BowserModeLiveInfo(0, S16AT(a, 48));
    BowserModeLiveInfo(1, live);
}

/* A9F0: somebody shoots */
void m519_BowserFired(s32 kind, s32 who)
{
    if (m519BowserN != 5 || who != 0) {
        return;
    }
    if (kind < 2) {
        if (kind == 1 || pb.once < 10) {
            pbAct(BPM_PUNCH, 26, 16.0f, 1.7f);
        }
        if (kind == 1) {
            HuAudFXPlay(BOWSER_SE_ROAR);
        }
        else if (m519Voice == 0) {
            m519Voice = 50;
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
    }
    else {
        m519SlamH = kind == 3 ? 150.0f : 70.0f;
        m519Slam = 10;
        pbAct(BPM_PUNCH, 24, 30.0f, 1.6f);
        HuAudFXPlay(kind == 3 ? BOWSER_SE_ROAR : BOWSER_SE_GRUNT);
    }
}

/* once a frame */
static void m519Frame(void)
{
    u32 a = m519Mech(0);
    s32 st = S16AT(a, 0), hp = S16AT(a, 48);
    f32 v, up = 0.0f;

    m519T++;
    if (m519Voice > 0) {
        m519Voice--;
    }
    if (m519Stage) {
        /* the line-up: he stands behind the heroes when he has won */
        pbShow(m519Won == 2);
        pb.pos.x = 0.0f;
        pb.pos.y = 0.0f;
        pb.pos.z = -260.0f;
        pb.rot = 0.0f;
        pbPut();
        return;
    }
    pb.pos.x = F32AT(a, 132);
    pb.pos.z = F32AT(a, 140);
    pb.rot = F32AT(a, 148);
    if (st == 4) {
        pbShow(1);
    }
    if (st == 1) {
        if (m519Hurt > 0) {
            m519Hurt--;
        }
        if (hp < m519Hp && hp > 0 && m519Hurt == 0 && pb.once == 0) {
            m519Hurt = 45;
            pbAct(BPM_HIT, 22, 0.0f, 1.8f);
            if (m519Voice == 0) {
                m519Voice = 70;
                HuAudFXPlay(BOWSER_SE_UPSET);
            }
        }
        m519Hp = hp;
        if (m519Slam > 0) {
            m519Slam--;
            up = m519SlamH * m519Slam / 10.0f;
        }
        else {
            up = 60.0f * bpClamp(S16AT(a, 56) / 90.0f, 0.0f, 1.0f);
        }
        if (pb.once == 0) {
            v = F32AT(a, 80);
            v = v < 0.0f ? -v : v;
            if (v < 0.5f && F32AT(a, 84) != 0.0f) {
                v = 4.0f;
            }
            pbMotSet(v > 0.5f ? BPM_WALK : BPM_IDLE, 1, 0.0f, v > 0.5f ? 1.0f + v * 0.04f : 1.0f);
        }
    }
    else if (st == 2 || st == 3) {
        if (m519Down++ == 0) {
            pbAct(BPM_HIT, 600, 0.0f, 0.8f);
            HuAudFXPlay(BOWSER_SE_UPSET);
        }
        if (st == 3) {
            pbShow(m519Down < 100 && (m519Down & 2));
        }
    }
    pb.pos.y = F32AT(a, 136) + up;
    pbPut();
}

static void m519Proc(void)
{
    while (1) {
        m519Frame();
        HuPrcVSleep();
    }
}

/* the end of 28C, everything is there */
void m519_BowserMake(u32 s6)
{
    s32 i;
    u32 a, p;
    s16 nil;

    if (m519BowserN != 5) {
        return;
    }
    m519S6 = s6;
    a = m519Mech(0);
    nil = bdCreate(m519NilDraw, 0, 1);
    PpcBufAddr(&m519RiderPpc, 64u);
    S16AT(m519RiderPpc, 6) = 4;
    S16AT(m519RiderPpc, 20) = nil;
    S16AT(m519RiderPpc, 22) = nil;
    U32AT(s6, 0x180 + 4 * 4) = m519RiderPpc;
    S16AT(a, 8) = 4;
    S16AT(a, 48) = S16AT(a, 50) = S16AT(a, 52) = m519Hp = M519_HP;
    pbCreate(1.0f, 0, M519_VIEWS);
    pb.scale = bpClamp(pbTopGet(S16AT(a, 10), 430.0f) / 245.0f * M519_SIZE, 1.5f, 2.4f);
    if (pb.mdl >= 0) {
        Hu3DModelScaleSet(pb.mdl, pb.scale, pb.scale, pb.scale);
        Hu3DModelLayerSet(pb.mdl, 2);
        /* the mech is only there to walk; its big explosion (+26) stays */
        for (i = 0; i < 8; i++) {
            if (S16AT(a, 10 + i * 2) != -1) {
                Hu3DModelCameraSet(S16AT(a, 10 + i * 2), 0);
            }
        }
        for (i = 0; i < M519_SHOTS; i++) {
            p = U32AT(s6, 0x38 + i * 4);
            if (p && S16AT(p, 14) < 2) {
                Hu3DModelCameraSet(S16AT(p, 20), 0);
            }
        }
    }
    pbShow(0);
    bdCreate(m519Draw, 5, M519_VIEWS);
    Hu3DCameraCreate(16);
    m519_BowserView(0);
    HuPrcChildCreate(m519Proc, 1000, 8192, 0, HuPrcCurrentGet());
}

/* 1628, the game is over: nobody out in time = the heroes win; both at once = the heroes, too */
void m519_BowserEnd(void)
{
    if (m519BowserN != 5) {
        return;
    }
    if (S32AT(m519S6, 4) == 0 || S32AT(m519S6, 0) != 0) {
        S32AT(m519S6, 0) = 1;
        S32AT(m519S6, 4) = 0;
        m519Won = 1;
    }
    else {
        m519Won = 2;
        pb.once = 0;
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_LAUGH);
    }
}

/* 1628, half a second later: 1 = the heroes get the prize */
s32 m519_BowserHeroes(void)
{
    if (m519Won != 1) {
        return 0;
    }
    MgSeqWinnerSet(GwPlayerConf[0], GwPlayerConf[5], GwPlayerConf[10], GwPlayerConf[15]);
    return 1;
}

/* 19C4: the screen is white, the line-up is made now */
void m519_BowserStage(void)
{
    if (m519BowserN != 5) {
        return;
    }
    m519Stage = 1;
    pb.once = 0;
    if (pb.mdl >= 0) {
        Hu3DModelScaleSet(pb.mdl, 1.5f, 1.5f, 1.5f);
    }
    pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
    if (m519Line >= 0) {
        espDispOff(m519Line);
    }
    if (m519Dot >= 0) {
        espDispOff(m519Dot);
    }
}

#ifdef __cplusplus
}
#endif
