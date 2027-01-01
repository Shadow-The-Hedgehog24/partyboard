#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Stage Fright (m630), with the sides flipped.
 *
 * All four heroes dodge on the stage for 30 seconds. Bowser commands three Koopa Kids, each in another color, one on each
 * of the three cannons that slide in front of it:
 *  - A fires the nearest cannon (the fast one), B the middle one, X the far one (the slow one).
 *  - The cannons slide on their own, at Mario Party 6's speeds, and each needs its half second to reload.
 *  - A shot that hits a cannon in front of it stuns that Kid for a moment, as in Mario Party 6.
 *  - He wins when all four heroes are knocked off the stage.
 *
 * Read from the recompiled code (m630_recomp.c, .bss = s6): +0x754 four players of 52 bytes: +0 character, +2 model,
 *  +4 nine moves (0 stand, 1 walk, 2 run, 3 win, 8 fall), +22 the move now, +24 place, +36 where he looks, +40 pad, +44 0 =
 *  fine, below 0 = hit, 1 = he blinks. The first is the one on the stage, the others stand at the cannons. +0x174 four
 *  computer players of 24 bytes (+0 level, +4 1 = the computer), +0x168 / +0x16C where the computer dodges to,
 *  +0x1D4 three cannons of 432 bytes: +32 the 15 balls' places, +272 their states (0 free, 1 flies, -1 hit somebody, -2 hit
 *  the wall), +332 frames since the shot, +372 whom it hit. +0x824 1 = the cannons won.
 * The game knows one player on the stage. We keep four of them and put one after the other into that first place. The
 * Kids take the other three places, with character -1. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_kid.h"

/* tuning (Kyle can change these after playtesting) */
#define M630_SCALE 1.1f
#define M630_KID_SCALE 1.05f
#define M630_X (-590.0f)   /* where Bowser hovers */
#define M630_Y 40.0f
#define M630_Z (-250.0f)
#define M630_GAP 150.0f    /* between the heroes at the start */
#define M630_AI_WAIT 14    /* the computer as Bowser: frames between two shots at least */

#define M630_FLY 150       /* frames a hero bounces away */
#define M630_LOOP 0x40000001

extern void Mp6CharMotionShiftSet(s16 charNo, s16 motId, f32 start, f32 end, u32 attr);
extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */
extern u8 GwPlayer[]; /* 264 bytes each, +40 = the coins he wins */

typedef struct {
    u8 p[52];
    u8 com[24];
    u8 dodge[8];
    s32 port;
    s32 out; /* 0 = on the stage, else frames since he was hit */
    f32 vx;
} M630HERO;

static M630HERO m630H[4];
static u32 m630HPpc;
#define M630_HP(i) (PpcBufAddr(&m630HPpc, 4u * 52u) + (uint32_t)(i) * 52u)
static u32 m630S6;
static s32 m630Over;
static s32 m630Won;
static s32 m630Wait;
static s32 m630Pose;

#define M630_P(i) (m630S6 + 0x754 + (i) * 52)
#define M630_C(i) (m630S6 + 0x1D4 + (i) * 432)

s32 m630_BowserOn(void)
{
    return bpOn(630);
}

/* the game's own calls, for the Kids there is no character */
void m630_BowserShift(s16 charNo, s16 motId, f32 start, f32 end, u32 attr)
{
    if (charNo >= 0) {
        Mp6CharMotionShiftSet(charNo, motId, start, end, attr);
    }
}

void m630_BowserSpeed(s16 no, f32 speed)
{
    if (no >= 0) {
        Hu3DMotionSpeedSet(no, speed);
    }
}

static void m630Load(s32 i)
{
    memcpy(PpcMemPtr(M630_P(0), 52u), PpcMemPtr(M630_HP(i), 52u), 52u);
    memcpy(PpcMemPtr(m630S6 + 0x174u, 24u), m630H[i].com, 24u);
    memcpy(PpcMemPtr(m630S6 + 0x168u, 8u), m630H[i].dodge, 8u);
}

/* everything of the game is there */
void m630_BowserMake(u32 s6)
{
    s32 i, k;
    u32 p;

    if (!bpOn(630)) {
        return;
    }
    m630S6 = s6;
    m630Over = m630Won = m630Wait = m630Pose = 0;
    memset(m630H, 0, sizeof(m630H));
    memset(PpcMemPtr(PpcBufAddr(&m630HPpc, 4u * 52u), 4u * 52u), 0, 4u * 52u);
    pbCreate(M630_SCALE, 1, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 1);
    }
    pb.pos.x = M630_X;
    pb.pos.y = M630_Y;
    pb.pos.z = M630_Z;
    pb.rot = 150.0f;
    pkCreate(3, M630_KID_SCALE, 1, 1);
    for (i = 0; i < 4; i++) {
        p = M630_P(i);
        F32AT(p, 24) = (i - 1.5f) * M630_GAP;
        if (i > 0) {
            F32AT(p, 28) = F32AT(M630_P(0), 28);
            F32AT(p, 32) = F32AT(M630_P(0), 32);
            Hu3DModelShadowSet(S16AT(p, 2));
        }
        F32AT(p, 36) = 0.0f;
        S16AT(p, 22) = 0;
        S32AT(p, 44) = S32AT(p, 48) = 0;
        Mp6CharMotionShiftSet(S16AT(p, 0), S16AT(p, 4), 0.0f, 0.0f, M630_LOOP);
        memcpy(PpcMemPtr(M630_HP(i), 52u), PpcMemPtr(p, 52u), 52u);
        memcpy(m630H[i].com, PpcMemPtr(s6 + 0x174u + (uint32_t)i * 24u, 24u), 24u);
        for (k = 0; k < 4; k++) {
            if (GwPlayerConf[k * 5] == S16AT(p, 0)) {
                m630H[i].port = k;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        p = M630_P(i + 1);
        S16AT(p, 0) = -1;
        S16AT(p, 2) = pk[i].mdl >= 0 ? pk[i].mdl : pbEmpty();
        F32AT(p, 24) = F32AT(s6, 0x6FC + i * 24 + 8);
        F32AT(p, 28) = F32AT(s6, 0x6FC + i * 24 + 12);
        F32AT(p, 32) = F32AT(s6, 0x6FC + i * 24 + 16);
        F32AT(p, 36) = 180.0f;
        S32AT(s6, 0x174 + (i + 1) * 24 + 4) = 0;
        pk[i].pos = VECAT(p, 24);
        pk[i].rot = 180.0f;
        pkShow(i, 1);
    }
    m630Load(0);
}

/* the next hero on the stage. 0 = he is out */
s32 m630_BowserIn(s32 i)
{
    if (i == 0) {
        bpPad();
    }
    if (m630H[i].out) {
        return 0;
    }
    m630Load(i);
    return 1;
}

/* his turn is over, hit = a ball has knocked him off */
void m630_BowserSave(s32 i, s32 hit)
{
    s32 k, n;
    u32 c;

    memcpy(PpcMemPtr(M630_HP(i), 52u), PpcMemPtr(M630_P(0), 52u), 52u);
    memcpy(m630H[i].com, PpcMemPtr(m630S6 + 0x174u, 24u), 24u);
    memcpy(m630H[i].dodge, PpcMemPtr(m630S6 + 0x168u, 8u), 8u);
    F32AT(M630_HP(i), 24) = bpClamp(F32AT(M630_HP(i), 24), -368.0f, 368.0f);
    F32AT(M630_HP(i), 32) = -2360.0f;
    /* the cloud of a ball that hit stays where the ball was: the first place belongs to the next hero now */
    for (k = 0; k < 3; k++) {
        c = M630_C(k);
        for (n = 0; n < 15; n++) {
            if (S32AT(c, 272 + n * 4) == -1 && S32AT(c, 372 + n * 4) == 0) {
                S32AT(c, 272 + n * 4) = -2;
            }
        }
    }
    if (hit) {
        m630H[i].out = 1;
        m630H[i].vx = F32AT(M630_HP(i), 24) > 0.0f ? 15.0f : -15.0f;
        S32AT(M630_HP(i), 44) = 0;
        Mp6CharMotionShiftSet(S16AT(M630_HP(i), 0), S16AT(M630_HP(i), 20), 0.0f, 8.0f, M630_LOOP);
        Hu3DModelShadowReset(S16AT(M630_HP(i), 2));
        BowserModeHeroOut(m630H[i].port);
    }
}

/* after the last hero: the first place looks like the first hero again */
void m630_BowserBack(void)
{
    m630Load(0);
}

s32 m630_BowserOver(void)
{
    s32 i, out = 0;

    for (i = 0; i < 4; i++) {
        out += m630H[i].out != 0;
    }
    return out >= 4;
}

/* the computer's Bowser: would a shot of cannon k hit somebody who stays where he is? */
static s32 m630Aim(s32 k)
{
    s32 i;
    f32 d;

    if (m630Wait > 0) {
        return 0;
    }
    if (frandmod(90) == 0) {
        return 1;
    }
    for (i = 0; i < 4; i++) {
        d = F32AT(M630_HP(i), 24) - F32AT(M630_P(k + 1), 24);
        if (m630H[i].out == 0 && d < 45.0f && d > -45.0f && frandmod(5) == 0) {
            return 1;
        }
    }
    return 0;
}

/* the game asks: does the one at cannon no press A? */
u32 m630_BowserFire(s32 no, u32 old)
{
    static const u16 btn[3] = { PAD_BUTTON_X, PAD_BUTTON_B, PAD_BUTTON_A }; /* the game's first cannon is the far one */
    s32 k = no - 1, fire;

    if (!bpOn(630)) {
        return old;
    }
    if (MgSeqModeGet() != BP_SEQ_MAIN) {
        return 0;
    }
    fire = bp.com ? m630Aim(k) : (bp.down & btn[k]) != 0;
    if (fire) {
        m630Wait = M630_AI_WAIT;
        pkAct(k, PKM_THROW, 26, 26.0f, 2.0f);
        if (pb.once <= 0) {
            pbAct(BPM_PUNCH, 30, 14.0f, 1.6f);
        }
    }
    return fire ? 0x100 : 0;
}

/* the round is over: coins for everybody who still stands. 1 = done */
s32 m630_BowserResult(void)
{
    s16 no[4];
    s32 i, n = 0;

    if (!bpOn(630)) {
        return 0;
    }
    no[0] = no[1] = no[2] = no[3] = -1;
    for (i = 0; i < 4; i++) {
        if (m630H[i].out == 0) {
            no[n++] = S16AT(M630_HP(i), 0);
            if (!_CheckFlag(FLAG_ID_MAKE(1, 15))) {
                (*(s16 *)((u8 *)GwPlayer + (m630H[i].port * 264 + 40))) = 10;
            }
        }
    }
    MgSeqWinnerSet(no[0], no[1], no[2], no[3]);
    return 1;
}

/* the end scene: nobody walks to the middle, the heroes cheer where they stand */
void m630_BowserStay(void)
{
    if (bpOn(630) && S32AT(m630S6, 0x824) == 0) {
        S32AT(m630S6, 0x824) = 2;
    }
}

/* every frame in every part of the game, last */
void m630_BowserFrame(void)
{
    s32 i, n, alive = 0, ready = 0, stun = 0, mode = MgSeqModeGet();
    u32 p;
    f32 y;

    if (!bpOn(630) || m630S6 == 0) {
        return;
    }
    if (m630Wait > 0) {
        m630Wait--;
    }
    for (i = 0; i < 4; i++) {
        p = M630_HP(i);
        if (m630H[i].out) {
            y = -5000.0f;
            if (m630H[i].out < M630_FLY) {
                n = m630H[i].out++;
                y = 300.0f / (1 + n / 30) * (f32)sin((n % 30) * 6 * 0.017453292);
                F32AT(p, 24) += m630H[i].vx;
                F32AT(p, 36) -= m630H[i].vx * 0.2f;
            }
            F32AT(p, 28) = y;
        }
        else {
            alive |= 1 << m630H[i].port;
            if (mode >= BP_SEQ_FINISH) {
                F32AT(p, 36) -= bpClamp(bpDiff(F32AT(p, 36), 0.0f), -9.0f, 9.0f);
                if (m630Over == 0) {
                    Mp6CharMotionShiftSet(S16AT(p, 0), S16AT(p, 4), 0.0f, 8.0f, M630_LOOP);
                }
                if (mode >= BP_SEQ_WINNER && m630Won == 0 && i > 0) {
                    Mp6CharMotionShiftSet(S16AT(p, 0), S16AT(p, 12), 0.0f, 8.0f, 0);
                }
            }
        }
        Hu3DModelPosSet(S16AT(p, 2), F32AT(p, 24), F32AT(p, 28), F32AT(p, 32));
        Hu3DModelRotSet(S16AT(p, 2), 0.0f, F32AT(p, 36), 0.0f);
    }
    if (mode >= BP_SEQ_WINNER) {
        m630Won = 1;
    }
    if (mode >= BP_SEQ_FINISH && m630Over == 0) {
        m630Over = 1;
        pb.rot = 20.0f;
        pbAct(alive ? BPM_HIT : BPM_LAUGH, 110, 0.0f, 1.0f);
        HuAudFXPlay(alive ? BOWSER_SE_UPSET : BOWSER_SE_LAUGH);
        for (i = 0; !alive && i < 3; i++) {
            pkMotSet(i, PKM_CHEER, 1, 0.0f, 1.0f);
        }
    }
    for (i = 0; i < 3; i++) {
        p = M630_P(i + 1);
        pk[i].pos = VECAT(p, 24);
        pk[i].rot = F32AT(p, 36);
        if (S32AT(p, 44) < 0) {
            stun |= 4 >> i;
            pk[i].rot += 14.0f * (f32)sin(S32AT(p, 48) * 0.5);
        }
        else if (S32AT(M630_C(i), 332) == 0) {
            ready |= 4 >> i;
        }
        pkPut(i, 0);
    }
    pbPut();
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, mode == BP_SEQ_MAIN ? ready : 0);
    BowserModeLiveInfo(2, stun);
    BowserModeLiveInfo(3, 0);
}

#ifdef __cplusplus
}
#endif
