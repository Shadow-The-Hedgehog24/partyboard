#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Word Herd (m669), one of the microphone games.
 *
 * Bowser stands on the hut and leads his Goombas with the controller:
 *  - The left stick moves the herd: up, down, left or right, for as long as he holds it.
 *  - A scatters the herd (it needs a moment before he can do it again), B calls an Ukiki that throws a fruit at the
 *    nearest hero and stuns them. There are three Ukikis and each helps once.
 *  - Four heroes punch the Goombas away (Mario Party 6 has three), so there are a few more Goombas.
 *  - He wins when at least one Goomba is left after 30 seconds.
 *
 * Read from the recompiled code (m669_recomp.c, .bss = s6): +0x0A how many heroes are ready for the end, +0x0C the four
 *  players, +0x28 the one who gives the orders (o + 12 = the order: 0 up, 1 down, 2 left, 3 right, 5 scatter, 6 Ukiki,
 *  -1 none; the Goombas and the Ukikis read it every frame), +0xCC what is known about the herd (h + 32 / + 34 how many
 *  are near / far, + 36 / + 38 behind / in front, + 40 / + 42 left / right, + 44 the middle of the herd).
 *  Moved by us to make room: +0x100 the Goombas (g + 2: 2 falls, 3 gone, + 16 place), +0x1C0 the punchers (p + 8
 *  MGPLAYER, + 12 1 = stunned). Bowser is an order giver of our own without a character. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M669_SCALE 0.75f
#define M669_GOOMBAS 42     /* Mario Party 6 has 36; the lists have room for 48 */
#define M669_SCATTER 30     /* frames a scatter lasts */
#define M669_SCATTER_WAIT 120
#define M669_UKIKIS 3
#define M669_UKIKI_WAIT 90  /* frames between two Ukikis */
#define M669_AI_TIME 35     /* the computer as Bowser: frames between two thoughts */

#define M669_LIST 0x100
#define M669_PUNCH 0x1C0

u8 m669_push[48 * 12]; /* how far the Goombas push each other, 12 bytes each (Mario Party 6: on the stack, room for 36) */

static u32 m669S6;
static u32 m669OrderPpc;
static s32 m669Hold; /* frames the order stays, whatever the stick does */
static s32 m669Scatter;
static s32 m669Ukiki;
static s32 m669Left = M669_UKIKIS;
static s32 m669Ai;
static s32 m669AiDir = -1;
static s32 m669Count = M669_GOOMBAS;
static s32 m669End;

s32 m669_BowserOn(void)
{
    return bpOn(669);
}

s32 m669_BowserGoombas(void)
{
    return bpOn(669) ? M669_GOOMBAS : 36;
}

s32 m669_BowserPunchers(void)
{
    return bpOn(669) ? 4 : 3;
}

/* before the players are made. side = four numbers, 0 gives the orders, 1 punches */
void m669_BowserMake(u32 s6, u32 side)
{
    s32 i;

    if (!bpOn(669)) {
        return;
    }
    m669S6 = s6;
    for (i = 0; i < 4; i++) {
        S16AT(side, i * 2) = 1;
    }
    S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) = -1;
    U32AT(s6, 0x28) = PpcBufAddr(&m669OrderPpc, 64u);
    pbCreate(M669_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
    }
    pb.pos.x = 0.0f;
    pb.pos.y = 300.0f;
    pb.pos.z = -680.0f;
}

/* the fourth puncher comes from the corner the other three leave free. own = the game's place, table 1 = he runs there */
u32 m669_BowserSpot(s32 no, s32 table, u32 own)
{
    static HuVecF from = { -850.0f, 0.0f, 850.0f };
    static HuVecF to = { -389.0f, 0.0f, 389.0f };

    if (no < 3) {
        return own;
    }
    { static u32 st_, sf_; return table ? PpcSyncVec(&st_, &to) : PpcSyncVec(&sf_, &from); }
}

/* the computer: away from the nearest hero, but not over the edge */
static s32 m669AiThink(void)
{
    u32 h = U32AT(m669S6, 0xCC), a;
    f32 x = F32AT(h, 44), z = F32AT(h, 52), dx, dz, d, best = 100000.0f, bx = 0.0f, bz = 0.0f;
    s32 i;

    for (i = 0; i < 4; i++) {
        a = U32AT(U32AT(U32AT(m669S6, M669_PUNCH + i * 4), 8), 60);
        dx = x - F32AT(a, 80);
        dz = z - F32AT(a, 88);
        d = bpDist(dx, dz);
        if (d < best) {
            best = d;
            bx = dx;
            bz = dz;
        }
    }
    if (best < 260.0f && frandmod(3) == 0) {
        return 5;
    }
    if (m669Left > 0 && best < 500.0f && frandmod(12) == 0) {
        return 6;
    }
    if (bpDist(x, z) > 330.0f) {
        bx = -x;
        bz = -z;
    }
    if (bx * bx > bz * bz) {
        return bx > 0.0f ? 3 : 2;
    }
    return bz > 0.0f ? 1 : 0;
}

/* every frame, before the Goombas move */
void m669_BowserFrame(void)
{
    s32 i, order = -1, scatter = 0, ukiki = 0, mode = MgSeqModeGet(), stun = 0, st;

    if (!bpOn(669)) {
        return;
    }
    bpPad();
    if (m669Scatter > 0) {
        m669Scatter--;
    }
    if (m669Ukiki > 0) {
        m669Ukiki--;
    }
    m669Count = 0;
    for (i = 0; i < M669_GOOMBAS; i++) {
        st = U16AT(U32AT(m669S6, M669_LIST + i * 4), 2);
        if (st != 2 && st != 3) {
            m669Count++;
        }
    }
    if (mode == BP_SEQ_MAIN) {
        if (bp.com) {
            if (--m669Ai <= 0) {
                m669Ai = M669_AI_TIME + frandmod(20);
                m669AiDir = m669AiThink();
                scatter = m669AiDir == 5;
                ukiki = m669AiDir == 6;
            }
            order = m669AiDir < 4 ? m669AiDir : -1;
        }
        else {
            if (bp.sx * bp.sx + bp.sz * bp.sz > 0.2f) {
                if (bp.sx * bp.sx > bp.sz * bp.sz) {
                    order = bp.sx > 0.0f ? 3 : 2;
                }
                else {
                    order = bp.sz > 0.0f ? 1 : 0;
                }
            }
            scatter = (bp.down & PAD_BUTTON_A) != 0;
            ukiki = (bp.down & PAD_BUTTON_B) != 0;
        }
        if (m669Hold > 0) {
            m669Hold--;
        }
        else {
            if (order >= 0 && order != S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) && pb.once == 0) {
                pbAct(BPM_PUNCH, 30, 14.0f, 1.3f);
            }
            S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) = order;
            if (scatter && m669Scatter == 0) {
                S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) = 5;
                m669Hold = M669_SCATTER;
                m669Scatter = M669_SCATTER_WAIT;
                pbAct(BPM_LAUGH, 45, 0.0f, 1.2f);
                HuAudFXPlay(BOWSER_SE_ROAR);
            }
            else if (ukiki && m669Ukiki == 0 && m669Left > 0) {
                S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) = 6;
                m669Hold = 3; /* the Ukikis look every frame and then not for a second */
                m669Ukiki = M669_UKIKI_WAIT;
                m669Left--;
                pbAct(BPM_PUNCH, 36, 12.0f, 1.2f);
                HuAudFXPlay(BOWSER_SE_GRUNT);
            }
        }
        for (i = 0; i < 4; i++) {
            if (S16AT(U32AT(m669S6, M669_PUNCH + i * 4), 12) == 1) {
                stun |= 1 << i;
            }
        }
    }
    else {
        S16AT(PpcBufAddr(&m669OrderPpc, 64u), 12) = -1;
    }
    if (mode >= BP_SEQ_FINISH && !m669End) {
        m669End = 1;
        pbAct(m669Count > 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
    pbPut();
    BowserModeLiveInfo(0, m669Count);
    BowserModeLiveInfo(1, m669Left);
    BowserModeLiveInfo(2, 255 - m669Scatter * 255 / M669_SCATTER_WAIT);
    BowserModeLiveInfo(3, stun);
}

#ifdef __cplusplus
}
#endif
