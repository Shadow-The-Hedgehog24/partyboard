#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Sink or Swim (m625).
 *
 * Bowser stands in the lone player's place above the pool, the fourth hero swims too:
 *  - The left stick walks him along the top. A drops a mine, as in Mario Party 6.
 *  - B: he sets the surface of the water on fire for 3 seconds. The water glows for a second first. Only who is at
 *    the surface burns, so everybody has to dive in time. He drops no mines meanwhile, then it needs 10 seconds.
 *  - The mines, the air and the 30 seconds are Mario Party 6's own. He wins when all four are gone.
 *
 * Read from the recompiled code (m625_recomp.c), w = the game's memory: from 0x1D8 on the four players (184 bytes:
 *  +8 1 = the computer, +14 what he does: 14 to 16 = hit, +18 model, +48 place, +88 step, +108 / +109 stick,
 *  +112 buttons pressed, +120 air), from 0x4B8 on 13 mines of 60 bytes (+4 -1 = free, +12 height). The water's
 *  surface is at height 0, the floor at -550, the walls at -600 and 600.
 *  The game looks for the lone player to steer the computer's swimmers: we give it a ninth "player" (0x850), who is
 *  only a place. The score boxes moved to 0x920, where there is room for four. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/sprite.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

/* tuning (Kyle can change these after playtesting) */
#define M625_SCALE 0.7f
#define M625_SPEED 7.0f      /* as Mario Party 6 */
#define M625_MINE 45         /* frames between two mines */
#define M625_WARN 60         /* the water glows */
#define M625_FIRE 180        /* the surface burns */
#define M625_WAIT 600        /* and then he has to wait */
#define M625_SURFACE -70.0f  /* who is higher burns */
#define M625_TOP 100.0f      /* where he stands */

#define M625_P(i) (m625Work + 0x1D8 + (i) * 184)
#define M625_NOBODY 9


static u32 m625Work;
static s32 m625Mine;
static s32 m625Fire;         /* counts down from WARN + FIRE */
static s32 m625Wait;
static s32 m625Time;
static s32 m625End;
static s32 m625Smart;        /* computer heroes that see this fire coming */
static s32 m625ComT;
static f32 m625ComX;
static f32 m625Drop[3];

s32 m625_BowserOn(void)
{
    return bpOn(625);
}

/* the glow, then the flames all along the surface */
static void m625Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k;
    f32 x, h, z, a;

    if (m625Fire <= 0) {
        return;
    }
    bdBegin(mtx, 1);
    if (m625Fire > M625_FIRE) {
        a = 60.0f + 50.0f * (f32)sin(m625Time * 0.4);
        bdColor(255, 90, 20, (s32)a);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(-640.0f, 6.0f, 230.0f);
        GXPosition3f32(640.0f, 6.0f, 230.0f);
        GXPosition3f32(640.0f, M625_SURFACE, 230.0f);
        GXPosition3f32(-640.0f, M625_SURFACE, 230.0f);
        GXEnd();
        return;
    }
    a = m625Fire < 20 ? m625Fire / 20.0f : (m625Fire > M625_FIRE - 15 ? (M625_FIRE - m625Fire) / 15.0f : 1.0f);
    for (k = 0; k < 3; k++) {
        z = 60.0f + k * 85.0f;
        if (k == 0) {
            bdColor(255, 60, 10, (s32)(170.0f * a));
        }
        else if (k == 1) {
            bdColor(255, 120, 20, (s32)(150.0f * a));
        }
        else {
            bdColor(255, 200, 70, (s32)(120.0f * a));
        }
        GXBegin(GX_TRIANGLES, GX_VTXFMT0, 32 * 3);
        for (i = 0; i < 32; i++) {
            x = -620.0f + i * 40.0f + k * 13.0f;
            h = (100.0f - k * 26.0f + 28.0f * (f32)sin(m625Time * 0.31 + i * 2.1 + k)) * a;
            GXPosition3f32(x - 32.0f, -22.0f, z);
            GXPosition3f32(x + 32.0f, -22.0f, z);
            GXPosition3f32(x + 12.0f * (f32)sin(m625Time * 0.23 + i * 1.3), h, z);
        }
        GXEnd();
    }
}

/* before the game makes its players: all four heroes are one team */
void m625_BowserSide(void)
{
    s32 i;

    if (!bpOn(625)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* the end of the setup: s6 = the game's memory */
void m625_BowserMake(u32 w)
{
    s32 i;
    u32 p;

    if (!bpOn(625)) {
        return;
    }
    m625Work = w;
    for (i = 0; i < 4; i++) {
        p = M625_P(i);
        F32AT(p, 48) = -225.0f + i * 150.0f;
        F32AT(p, 52) = -350.0f;
        F32AT(p, 56) = 200.0f;
        Hu3DModelPosSet(S16AT(p, 18), F32AT(p, 48), F32AT(p, 52), F32AT(p, 56));
    }
    pbCreate(M625_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 1);
    }
    pb.pos.y = M625_TOP;
    bdCreate(m625Draw, 4, 1);
}

/* the fourth score box: beside the other three */
void m625_BowserBox(s32 no, u32 box)
{
    if (no == 3 && bpOn(625)) {
        MgScoreBoxPosSet(S16AT(box, 10), 406.0f, 58.0f);
        HuSprGrpPosSet(S16AT(box, 0), 406.0f, 58.0f);
    }
}

/* which player is the lone one */
u32 m625_BowserSolo(u32 no)
{
    return bpOn(625) ? M625_NOBODY : no;
}

static s32 m625In(s32 i)
{
    return S16AT(M625_P(i), 14) < 14;
}

/* after the computer's heroes have chosen: they dive when the water glows */
void m625_BowserHeroes(void)
{
    s32 i;
    u32 p;

    if (!bpOn(625) || m625Fire <= 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p = M625_P(i);
        if (S32AT(p, 8) != 0 && m625In(i) && (m625Smart & (1 << i)) && F32AT(p, 52) > M625_SURFACE - 90.0f) {
            S8AT(p, 108) = 0;
            S8AT(p, 109) = -56;
            U16AT(p, 112) = PAD_BUTTON_A;
        }
    }
}

/* the computer: walks over somebody, drops mines, and lights the water when somebody is up for air */
static void m625Com(void)
{
    s32 i, high = 0;

    for (i = 0; i < 4; i++) {
        if (m625In(i) && F32AT(M625_P(i), 52) > -170.0f) {
            high = 1;
        }
    }
    if (--m625ComT <= 0) {
        m625ComT = 50 + frandmod(60);
        i = frandmod(4);
        m625ComX = m625In(i) ? F32AT(M625_P(i), 48) + (s32)frandmod(161) - 80.0f : (s32)frandmod(1000) - 500.0f;
    }
    if (m625ComX - pb.pos.x > 12.0f || m625ComX - pb.pos.x < -12.0f) {
        bp.sx = m625ComX > pb.pos.x ? 0.9f : -0.9f;
    }
    else if (frandmod(12) == 0) {
        bp.down |= PAD_BUTTON_A;
    }
    if (high && m625Wait == 0 && frandmod(100) == 0) {
        bp.down |= PAD_BUTTON_B;
    }
}

/* every frame, before the mines move. Returns the place of a new mine or 0 */
u32 m625_BowserFrame(void)
{
    s32 i, alive = 0, mode = MgSeqModeGet();
    f32 v = 0.0f;
    u32 p, mine = 0;

    if (!bpOn(625)) {
        return 0;
    }
    bpPad();
    m625Time++;
    for (i = 0; i < 4; i++) {
        if (m625In(i)) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    if (mode == BP_SEQ_MAIN) {
        if (bp.com) {
            m625Com();
        }
        if (m625Mine > 0) {
            m625Mine--;
        }
        if (m625Wait > 0) {
            m625Wait--;
        }
        if (m625Fire > 0) {
            m625Fire--;
            if (m625Fire == M625_FIRE) {
                HuAudFXPlay(BOWSER_SE_ROAR);
            }
            if (m625Fire < M625_FIRE - 8 && m625Fire > 12) {
                for (i = 0; i < 4; i++) {
                    p = M625_P(i);
                    if (m625In(i) && F32AT(p, 52) > M625_SURFACE) {
                        S16AT(p, 14) = 14;
                        BowserModeHeroOut(i);
                    }
                }
            }
        }
        else {
            v = bpClamp(bp.sx, -1.0f, 1.0f) * M625_SPEED;
            if (pb.now == BPM_PUNCH && pb.once > 0) {
                v = 0.0f;
            }
            if ((bp.down & PAD_BUTTON_B) && m625Wait == 0) {
                m625Fire = M625_WARN + M625_FIRE;
                m625Wait = m625Fire + M625_WAIT;
                m625Smart = frandmod(5) == 0 ? frandmod(16) : 15;
                v = 0.0f;
                pbAct(BPM_LAUGH, M625_WARN + 90, 0.0f, 1.0f);
            }
            else if ((bp.down & PAD_BUTTON_A) && m625Mine == 0) {
                m625Mine = M625_MINE;
                v = 0.0f;
                pbAct(BPM_PUNCH, 22, 22.0f, 1.4f);
                m625Drop[0] = pb.pos.x;
                m625Drop[1] = M625_TOP + 20.0f;
                m625Drop[2] = 45.0f;
                { static u32 s_; mine = PpcSyncF32Array(&s_, m625Drop, 3u); }
            }
        }
    }
    else {
        m625Fire = 0;
    }
    pb.pos.x = bpClamp(pb.pos.x + v, -560.0f, 560.0f);
    F32AT(M625_P(M625_NOBODY), 48) = pb.pos.x;
    F32AT(M625_P(M625_NOBODY), 52) = M625_TOP;
    if (pb.once == 0) {
        if (v != 0.0f) {
            pbMotSet(BPM_WALK, 1, 0.0f, 1.2f);
        }
        else {
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
    pb.rot += bpDiff(v > 0.0f ? 90.0f : (v < 0.0f ? -90.0f : 0.0f), pb.rot) * 0.2f;
    if (mode >= BP_SEQ_FINISH && !m625End) {
        m625End = 1;
        pbAct(alive == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
    pbPut();
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, 100 - bpClamp(m625Wait, 0, M625_WAIT) * 100 / M625_WAIT);
    BowserModeLiveInfo(2, m625Fire > M625_FIRE ? 1 : (m625Fire > 0 ? 2 : 0));
    BowserModeLiveInfo(3, (s32)((pb.pos.x + 600.0f) * 255.0f / 1200.0f));
    return mine;
}

#ifdef __cplusplus
}
#endif
