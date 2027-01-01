#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Dark 'n' Crispy (m673), as Mario Party 6 plays it, the Bowser player steers its Bowser.
 *
 *  - Left stick walks, at the speed of Mario Party 6's own Bowser.
 *  - A breathes fire where he looks (he stands still for it).
 *  - B: he roars for a second, then charges straight on to the edge.
 *  - The TV stays dark. Only the Bowser player's app shows where everybody is (m673Map).
 *  - He wins when all four are burned or have fallen within 30 seconds.
 *
 * Read from the recompiled code (m673_recomp.c), bow = his object: +16 the model, +36 place, +76 direction, +88 turn,
 *  +92 where he walks to, +108 what he does (1 walks, 2 stands, 3 charges, 4 breathes fire), +164 seconds left,
 *  +168 / +172 steps for the sound, +212 his move (0x840000 + 14 stands, 15 walks, 16 charges, 17 fire, 18 roar),
 *  +256 .. +264 the function of what he does (0, -1, function), +280 frames of the fire; a hero: +20 number, +36 place,
 *  +80 still in; s6+0x80 how long the fire takes.
 * Hooks in m673_recomp.c: m673_BowserRun and m673_BowserMot (f1_9EB0, each frame of play), m673_BowserHero (f1_7080). */
#include "game/bowser_port.h"

/* tuning (Kyle can change these after playtesting) */
#define M673_WALK 6.66667f  /* Mario Party 6's own */
#define M673_TURN 9.0f
#define M673_ROAR 60        /* frames of warning before the charge */
#define M673_FIRE_CD 90     /* frames after a fire until the next */
#define M673_CHARGE_CD 300  /* and after a charge */
#define M673_X 470.0f       /* his field: at 480 / 420 the charge ends */
#define M673_Z 410.0f

extern int Mp6HuAudFXPlay(int seId);

#define MOT(n) (0x840000 + (n))

static s32 m673Mot;
static s32 m673MotLoop;
static s32 m673Roar;
static s32 m673Fire;
static s32 m673Charge;
static s32 m673Doing; /* 0 mine, 1 the game's fire, 2 the game's charge */
static s32 m673Alive = 15;
static f32 m673Pos[4][2];
static s32 m673ComT;
static f32 m673ComX;
static f32 m673ComZ;

static u8 m673Byte(f32 v)
{
    return (u8)bpClamp(128.0f + v / 5.0f, 0.0f, 255.0f);
}

/* the app's map: mg_plan (no other use in this game) holds the heroes, two bytes each (128 + x / 5, 128 + z / 5);
 * mg_info: his own two, his turn (256 = a full round), bits 0-3 who is still in, 4 fire ready, 5 charge ready,
 * 6 breathes fire, 7 roars or charges */
static void m673Map(u32 bow)
{
    s32 i, bits = m673Alive;
    f32 rot = F32AT(bow, 88);

    for (i = 0; i < 4; i++) {
        bowserModeWork.mg_plan[i * 2] = m673Byte(m673Pos[i][0]);
        bowserModeWork.mg_plan[i * 2 + 1] = m673Byte(m673Pos[i][1]);
    }
    while (rot < 0.0f) {
        rot += 360.0f;
    }
    bits |= (m673Fire <= 0 && m673Doing == 0 && m673Roar <= 0) << 4;
    bits |= (m673Charge <= 0 && m673Doing == 0 && m673Roar <= 0) << 5;
    bits |= (m673Doing == 1) << 6;
    bits |= (m673Doing == 2 || m673Roar > 0) << 7;
    BowserModeLiveInfo(0, m673Byte(F32AT(bow, 36)));
    BowserModeLiveInfo(1, m673Byte(F32AT(bow, 44)));
    BowserModeLiveInfo(2, (s32)(rot * 256.0f / 360.0f) & 255);
    BowserModeLiveInfo(3, bits);
}

static void m673MotSet(s32 no, s32 loop)
{
    m673Mot = MOT(no);
    m673MotLoop = loop;
}

static void m673Do(u32 bow, u32 func)
{
    S32AT(bow, 256) = 0;
    S32AT(bow, 260) = -1;
    U32AT(bow, 264) = func;
}

/* the computer: goes after somebody, not too exactly (it can't see much either) */
static void m673Com(u32 bow)
{
    s32 i, n = 0, pick[4];
    f32 x, z, d;

    if (--m673ComT <= 0) {
        m673ComT = 50 + frandmod(60);
        for (i = 0; i < 4; i++) {
            if (m673Alive & (1 << i)) {
                pick[n++] = i;
            }
        }
        if (n > 0) {
            i = pick[frandmod(n)];
            m673ComX = m673Pos[i][0] + (f32)frandmod(300) - 150.0f;
            m673ComZ = m673Pos[i][1] + (f32)frandmod(300) - 150.0f;
        }
    }
    x = m673ComX - F32AT(bow, 36);
    z = m673ComZ - F32AT(bow, 44);
    d = bpDist(x, z);
    if (d > 60.0f) {
        bp.sx = x / d;
        bp.sz = z / d;
    }
    d = bpDiff(bpAngle(x, z), F32AT(bow, 88));
    if (d < 25.0f && d > -25.0f) {
        d = bpDist(x, z);
        if (d < 330.0f && frandmod(100) < 3) {
            bp.down |= PAD_BUTTON_A;
        }
        else if (d > 330.0f && frandmod(300) < 3) {
            bp.down |= PAD_BUTTON_B;
        }
    }
}

/* each frame of play. pick = the function where the game's own Bowser decides what to do next: here the player does.
 * 1 = he is ours this frame, 0 = the game goes on with the fire or the charge */
s32 m673_BowserRun(u32 bow, u32 s6, u32 pick, u32 fire, u32 charge)
{
    f32 k, want, rad;

    m673Mot = 0;
    if (!bpOn(673)) {
        return 0;
    }
    bpPad();
    m673Fire -= m673Fire > 0;
    m673Charge -= m673Charge > 0;
    if (m673Doing != 0) {
        if (U32AT(bow, 264) == (m673Doing == 1 ? fire : charge)) {
            if (m673Doing == 1 && S32AT(bow, 280) > 130 && S32AT(bow, 212) == MOT(14)) {
                S32AT(bow, 280) = S32AT(s6, 0x80); /* his move is over: no need to stand about */
            }
            m673Map(bow);
            return 0;
        }
        if (m673Doing == 1) {
            m673Fire = M673_FIRE_CD;
        }
        else {
            m673Charge = M673_CHARGE_CD;
        }
        m673Doing = 0;
        m673Do(bow, pick);
    }
    if (m673Roar > 0) {
        if (--m673Roar == 0) {
            m673Doing = 2;
            S32AT(bow, 172) = 0;
            m673Do(bow, charge);
            m673MotSet(16, 1);
        }
        m673Map(bow);
        return 1;
    }
    if (bp.com) {
        m673Com(bow);
    }
    k = bpClamp(bpDist(bp.sx, bp.sz), 0.0f, 1.0f);
    if (k > 0.2f) {
        want = bpAngle(bp.sx, bp.sz);
        F32AT(bow, 88) += bpClamp(bpDiff(want, F32AT(bow, 88)), -M673_TURN, M673_TURN);
        F32AT(bow, 36) = bpClamp(F32AT(bow, 36) + bp.sx * M673_WALK, -M673_X, M673_X);
        F32AT(bow, 44) = bpClamp(F32AT(bow, 44) + bp.sz * M673_WALK, -M673_Z, M673_Z);
        m673MotSet(15, 1);
        S32AT(bow, 108) = 1;
        if (S32AT(bow, 168)++ % 30 == 0) {
            Mp6HuAudFXPlay(969); /* his step in this game */
        }
    }
    else {
        m673MotSet(14, 1);
        S32AT(bow, 108) = 2;
        S32AT(bow, 168) = 0;
    }
    rad = F32AT(bow, 88) * 0.0174533f;
    F32AT(bow, 76) = (f32)sin(rad);
    F32AT(bow, 80) = 0.0f;
    F32AT(bow, 84) = (f32)cos(rad);
    F32AT(bow, 92) = F32AT(bow, 36);
    F32AT(bow, 96) = F32AT(bow, 40);
    F32AT(bow, 100) = F32AT(bow, 44);
    if ((bp.down & PAD_BUTTON_A) && m673Fire <= 0) {
        m673Doing = 1;
        S32AT(bow, 280) = 0;
        m673Do(bow, fire);
        m673MotSet(17, 0);
    }
    else if ((bp.down & PAD_BUTTON_B) && m673Charge <= 0) {
        m673Roar = M673_ROAR;
        S32AT(bow, 108) = 2;
        m673MotSet(18, 0);
        HuAudFXPlay(BOWSER_SE_ROAR);
    }
    m673Map(bow);
    return 1;
}

/* the move he starts now, 0 = none */
u32 m673_BowserMot(void)
{
    return m673Mot;
}

u32 m673_BowserLoop(void)
{
    return m673MotLoop;
}

void m673_BowserHero(u32 hero)
{
    s32 no = S32AT(hero, 20) & 3;

    if (!bpOn(673)) {
        return;
    }
    m673Pos[no][0] = F32AT(hero, 36);
    m673Pos[no][1] = F32AT(hero, 44);
    if (U8AT(hero, 80) != 0) {
        m673Alive |= 1 << no;
    }
    else {
        m673Alive &= ~(1 << no);
        BowserModeHeroOut(no);
    }
}

#ifdef __cplusplus
}
#endif
