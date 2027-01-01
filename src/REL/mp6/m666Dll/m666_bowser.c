#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Shoot Yer Mouth Off (m666), one of the microphone games.
 *
 * Bowser stands on the caller's platform and gives the orders with the controller:
 *  - The left stick points at one of the nine levers around the square (a ring shows which), A sends a free Shy Guy
 *    there. The levers at 4, 8 and 9 fire the giant Bullet Bills, the other six send the Bob-ombs, as in Mario Party 6.
 *  - A Shy Guy who still has work to do takes no new order, and a lever somebody holds is refused with a buzz. So
 *    nobody can be confused by a wrong word any more.
 *  - B drops three Thwomps into the square, about every 15 seconds (Mario Party 6's own hidden word).
 *  - All four heroes run in the square (Mario Party 6 has three). He wins when all four are hit within 60 seconds.
 *
 * Read from the recompiled code (m666_recomp.c, .bss = s6):
 *  +0x98 the caller: +0 model, +14 player, +16 the computer's level, +20 character
 *  +0xEC0 the runners (Mario Party 6 had them at +8 with room for three, we moved the list for a fourth), 48 bytes
 *         each: +0 MGPLAYER, +4 player, +8 character, +16 0 = in, else hit
 *  +0xDC the nine levers, 12 bytes: +2 1 = taken; +0xD84 three Shy Guys, 36 bytes: +18 what he does, 0 = free
 *  +0xE38 1 = the Thwomps are falling */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */
extern int Mp6HuAudFXPlay(int seId);

/* tuning (Kyle can change these after playtesting) */
#define M666_SCALE 0.85f
#define M666_THWOMP_TIME 900 /* frames between two Thwomp drops */
#define M666_THWOMP_FIRST 300 /* the first ones not before this */
#define M666_ORDER_TIME 20   /* frames between two orders */
#define M666_AI_MIN 40       /* the computer as Bowser: frames between two orders */
#define M666_AI_MAX 90
#define M666_START 280.0f    /* the heroes' places, from the middle */

#define M666_RUNNER 0xEC0

/* the levers, as in the game's own table */
static const s16 m666Lever[9][2] = {
    { -300, -680 }, { 0, -680 }, { 300, -680 }, { 680, 0 }, { 300, 680 }, { 0, 680 }, { -300, 680 }, { -680, 300 },
    { -680, -300 },
};

static u32 m666S6;
static s32 m666Aim = 4;
static s32 m666Cool;
static s32 m666Thwomp = M666_THWOMP_FIRST;
static s32 m666Ai = 60;
static s32 m666End;
static s32 m666Tick;

s32 m666_BowserOn(void)
{
    return bpOn(666);
}

/* loops over the runners */
s32 m666_BowserRunners(void)
{
    return bpOn(666) ? 4 : 3;
}

static s32 m666Free(void)
{
    s32 i, n = 0;

    for (i = 0; i < 3; i++) {
        if (S16AT(m666S6, 0xD84 + i * 36 + 18) == 0) {
            n++;
        }
    }
    return n;
}

static void m666Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 x, z, k;

    if (MgSeqModeGet() != BP_SEQ_MAIN) {
        return;
    }
    x = m666Lever[m666Aim][0];
    z = m666Lever[m666Aim][1];
    k = 6.0f * (f32)sin(m666Tick++ * 0.15);
    bdBegin(mtx, 0);
    if (m666Free() > 0 && S16AT(m666S6, 0xE38) == 0) {
        bdColor(255, 60, 20, 230);
    }
    else {
        bdColor(150, 150, 150, 160);
    }
    bdRing(x, -92.0f, z, 78.0f + k, 100.0f + k);
}

/* where the caller is made: he is nobody's character. Returns the model for the game's list */
s32 m666_BowserMake(u32 s6)
{
    m666S6 = s6;
    pbCreate(M666_SCALE, 0, 1);
    if (pb.mdl < 0) {
        pb.mdl = pbEmpty();
    }
    Hu3DModelShadowSet(pb.mdl);
    pb.pos.x = 960.0f;
    pb.pos.y = 0.0f;
    pb.pos.z = 460.0f;
    pb.rot = -135.0f;
    pbPut();
    S16AT(s6, 0x98) = pb.mdl;
    S16AT(s6, 0x98 + 14) = 9;
    S16AT(s6, 0x98 + 16) = -1;
    S16AT(s6, 0x98 + 20) = -1;
    bdCreate(m666Draw, 2, 1);
    return pb.mdl;
}

/* the four runners are there: a corner for each */
void m666_BowserPlace(void)
{
    static const f32 rot[4] = { -135.0f, 135.0f, -45.0f, 45.0f };
    s32 i;
    u32 a;

    if (!bpOn(666)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        a = U32AT(U32AT(m666S6, M666_RUNNER + i * 48), 60);
        F32AT(a, 80) = (i == 0 || i == 2) ? M666_START : -M666_START;
        F32AT(a, 84) = 0.0f;
        F32AT(a, 88) = (i == 0 || i == 1) ? M666_START : -M666_START;
        F32AT(a, 104) = rot[i];
    }
}

/* the fourth winner's character */
s32 m666_BowserFourth(void)
{
    return bpOn(666) ? S16AT(m666S6, M666_RUNNER + 3 * 48 + 8) : -1;
}

/* once a frame while the game runs. 0 nothing, 1-9 a lever, 10 the Thwomps */
s32 m666_BowserOrder(void)
{
    f32 x, z, d, best = -10.0f;
    s32 i, fire = m666Aim, drop, falling = S16AT(m666S6, 0xE38) != 0;

    bpPad();
    if (m666Cool > 0) {
        m666Cool--;
    }
    if (m666Thwomp > 0) {
        m666Thwomp--;
    }
    if (bp.com) {
        fire = drop = 0;
        if (--m666Ai <= 0) {
            m666Ai = M666_AI_MIN + frandmod(M666_AI_MAX - M666_AI_MIN);
            m666Aim = frandmod(9);
            fire = S16AT(m666S6, 0xDC + m666Aim * 12 + 2) == 0 && m666Free() > 0;
            drop = m666Thwomp == 0 && frandmod(4) == 0;
        }
    }
    else {
        if (bp.sx * bp.sx + bp.sz * bp.sz > 0.2f) {
            /* the camera looks from the corner */
            x = 0.7071f * (bp.sx + bp.sz);
            z = 0.7071f * (bp.sz - bp.sx);
            for (i = 0; i < 9; i++) {
                d = (x * m666Lever[i][0] + z * m666Lever[i][1]) / bpDist(m666Lever[i][0], m666Lever[i][1]);
                if (d > best) {
                    best = d;
                    fire = i;
                }
            }
            if (fire != m666Aim) {
                m666Aim = fire;
                Mp6HuAudFXPlay(0);
            }
        }
        fire = (bp.down & PAD_BUTTON_A) != 0;
        drop = (bp.down & PAD_BUTTON_B) != 0;
    }
    if (falling) {
        return 0;
    }
    if (drop && m666Thwomp == 0) {
        m666Thwomp = M666_THWOMP_TIME;
        pbAct(BPM_LAUGH, 70, 0.0f, 1.0f);
        HuAudFXPlay(BOWSER_SE_ROAR);
        return 10;
    }
    if (fire && m666Cool == 0) {
        if (m666Free() == 0 || S16AT(m666S6, 0xDC + m666Aim * 12 + 2) != 0) {
            Mp6HuAudFXPlay(4);
            return 0;
        }
        m666Cool = M666_ORDER_TIME;
        pbAct(BPM_PUNCH, 36, 12.0f, 1.3f);
        HuAudFXPlay(BOWSER_SE_GRUNT);
        return m666Aim + 1;
    }
    return 0;
}

/* every frame */
void m666_BowserFrame(void)
{
    s32 i, alive = 0, mode = MgSeqModeGet();

    if (!bpOn(666)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (S16AT(m666S6, M666_RUNNER + i * 48 + 16) == 0) {
            alive |= 1 << S16AT(m666S6, M666_RUNNER + i * 48 + 4);
        }
        else {
            BowserModeHeroOut(S16AT(m666S6, M666_RUNNER + i * 48 + 4));
        }
    }
    if (mode >= BP_SEQ_FINISH && !m666End) {
        m666End = 1;
        pbAct(alive == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
    pb.rot = Hu3DData[pb.mdl].rot.y; /* the game turns him for the end picture */
    pbPut();
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, 255 - m666Thwomp * 255 / M666_THWOMP_TIME);
    BowserModeLiveInfo(2, m666Aim + 1);
    BowserModeLiveInfo(3, m666Free());
}

#ifdef __cplusplus
}
#endif
