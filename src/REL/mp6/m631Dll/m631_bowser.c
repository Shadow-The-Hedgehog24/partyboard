#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Conveyor Bolt (m631), both of its versions.
 *
 * All four heroes run on the belt, Bowser flies the cloud above them:
 *  - The left stick flies, A drops a bolt. Nothing else: the belt keeps its way.
 *  - Day: Bowser alone against the four, with the moving belt, the spikes and Mario Party 6's big bolts.
 *  - Night: three Koopa Kids, each in another color, ride clouds of their own beside him. The belt stands still, there
 *    are no spikes and the bolts are smaller, all as in Mario Party 6's own night. (There the lone player was the one
 *    who runs. Here the heroes always are.)
 *  - A Mario Party 6 board's own time of day decides, everywhere else it is random.
 *  - He wins when all four are hit before the time is up.
 *
 * Read from the recompiled code (m631_recomp.c), w = the game's memory: +0 the four players, +16 those who fly, +28
 *  how many, +32 those who run, +44 how many, +9126 the end scene's step, +9132 1 = night, +9134 how many are hit,
 *  +9136 who won (0 fly, 1 run). Both lists have room for three. We put a fourth into the counter behind the list and
 *  answer the question "how many" ourselves.
 *  A player = p (356 bytes): +4 place, +20 where he looks, +112 / +114 the cloud and its flash, +232 which computer,
 *  +288 1 = he plays, +292 where he wants to look, +304 model, +322 number, +324 character, +330 pad, +336 1 = the
 *  computer, +338 its level, +340 1 = he runs, +342 1 = he is hit, +344 frames since his bolt, +346 the bolt starts,
 *  +352 1 = A, +354 1 = small bolts. Bowser and the Kids are four players of our own without a character. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_kid.h"
#include "game/gamework.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */
extern s16 GwMgTime;       /* 0 day, 1 night */

/* tuning (Kyle can change these after playtesting) */
#define M631_SCALE 0.62f
#define M631_KID_LEVEL 1     /* how well the Kids aim, 0..3 */
#define M631_BOSS_LEVEL 2    /* Bowser, when the computer plays him */

static u32 m631Work;
static u32 m631DataPpc;
static u32 m631ObjPpc;      /* stands in for a player's object: only its + 92 is used */
static s32 m631Num;          /* how many fly */
static f32 m631Seat = 40.0f; /* how high above the cloud's middle he stands */
static s32 m631Pose;         /* the end scene */
static s32 m631End;

#define M631_P(i) (PpcBufAddr(&m631DataPpc, 4u * 400u) + (uint32_t)(i) * 400u)

s32 m631_BowserOn(void)
{
    return bpOn(631);
}

/* before the game looks whether it is day or night */
void m631_BowserTime(void)
{
    if (bpOn(631) && !(GWPartyGet() && GWBoardCustomIsMP6())) {
        GwMgTime = (s16)frandmod(2);
    }
}

/* where the game deals out the roles: those who run are the same by night as by day */
s32 m631_BowserRole(s32 night)
{
    return bpOn(631) ? 0 : night;
}

s32 m631_BowserFliers(s32 n)
{
    return bpOn(631) ? m631Num : n;
}

s32 m631_BowserRunners(s32 n)
{
    return bpOn(631) ? 4 : n;
}

/* tying a rider to his cloud: ours are put there by hand */
s32 m631_BowserHooks(s32 n)
{
    return bpOn(631) ? 0 : n;
}

s32 m631_BowserNum(void)
{
    return bpOn(631) ? m631Num : 0;
}

u32 m631_BowserFlier(s32 i)
{
    return M631_P(i);
}

/* the winners' list and the losers': there is nobody to pay or to cheer among those who fly */
s32 m631_BowserList(s32 side, s32 n)
{
    if (!bpOn(631)) {
        return n;
    }
    return side == 0 ? 0 : 4;
}

/* before the roles are dealt: Bowser and the Kids */
void m631_BowserMake(u32 w)
{
    s32 i;
    u32 p;

    if (!bpOn(631)) {
        return;
    }
    m631Work = w;
    m631Num = S16AT(w, 9132) != 0 ? 4 : 1;
    pbCreate(M631_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 3);
        Hu3DModelShadowSet(pb.mdl);
    }
    if (m631Num > 1) {
        pkCreate(3, 0.9f, 3, 1);
    }
    for (i = 0; i < 4; i++) {
        S16AT(U32AT(w, i * 4), 326) = 1;
    }
    for (i = 0; i < m631Num; i++) {
        p = M631_P(i);
        memset(PpcMemPtr(p, 400u), 0, 400u);
        S16AT(p, 304) = i == 0 ? pb.mdl : pk[i - 1].mdl;
        if (S16AT(p, 304) < 0) {
            S16AT(p, 304) = pbEmpty(); /* no memory for the picture: an empty model */
        }
        S16AT(p, 322) = 9;
        S16AT(p, 324) = -1;
        S16AT(p, 336) = 1;
        S16AT(p, 338) = i == 0 ? M631_BOSS_LEVEL : M631_KID_LEVEL;
        S16AT(p, 354) = S16AT(w, 9132);
        U32AT(p, 0) = PpcBufAddr(&m631ObjPpc, 96u);
    }
    U32AT(w, 16) = M631_P(0);
}

/* the roles are dealt: the places */
void m631_BowserPlace(u32 w)
{
    s32 i;
    u32 p;

    if (!bpOn(631)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p = U32AT(w, i * 4);
        U32AT(w, 32 + i * 4) = p;
        F32AT(p, 4) = -350.0f;
        F32AT(p, 8) = 0.0f;
        F32AT(p, 12) = -330.0f + i * 220.0f;
    }
    for (i = 0; i < m631Num; i++) {
        p = M631_P(i);
        F32AT(p, 4) = i == 2 ? 100.0f : 350.0f;
        F32AT(p, 8) = 400.0f;
        F32AT(p, 12) = i == 1 ? -280.0f : (i == 3 ? 280.0f : 0.0f);
        F32AT(p, 20) = F32AT(p, 292) = -90.0f;
        F32AT(p, 300) = i * 80.0f;
        U32AT(w, 16 + i * 4) = p;
    }
}

/* the nearest one who still runs, 0 = nobody (for the computer's clouds) */
u32 m631_BowserNear(u32 pos)
{
    s32 i;
    u32 p, best = 0;
    f32 d, near = 0.0f;

    for (i = 0; i < 4; i++) {
        p = U32AT(m631Work, 32 + i * 4);
        if (S16AT(p, 342) == 0) {
            d = bpDist(F32AT(p, 4) - F32AT(pos, 0), F32AT(p, 12) - F32AT(pos, 8));
            if (best == 0 || d < near) {
                best = p;
                near = d;
            }
        }
    }
    return best;
}

/* the object of the one who flies, for the game's own player function. For Bowser his controller is put in port 0 */
u32 m631_BowserObj(s32 i)
{
    u32 p = M631_P(i);

    S32AT(p, 288) = S32AT(U32AT(m631Work, 0), 288);
    if (i == 0) {
        bpPad();
        S16AT(p, 336) = bp.com != 0;
        if (!bp.com) {
            bpSeatIn(0);
        }
    }
    PpcBufAddr(&m631ObjPpc, 96u); U32AT(m631ObjPpc, 92) = p;
    return m631ObjPpc;
}

void m631_BowserObjEnd(void)
{
    bpSeatOut();
}

/* the winner's message. 1 = done */
s32 m631_BowserWinner(u32 w)
{
    s16 no[4];
    s32 i;

    if (!bpOn(631)) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        no[i] = S16AT(w, 9136) != 0 ? S16AT(U32AT(w, 32 + i * 4), 324) : -1;
    }
    MgSeqWinnerSet(no[0], no[1], no[2], no[3]);
    return 1;
}

/* the end scene: the winners in front */
void m631_BowserPose(u32 w)
{
    s32 i, win = S16AT(w, 9136) != 0;
    u32 p;

    if (!bpOn(631)) {
        return;
    }
    m631Pose = 1;
    for (i = 0; i < 4; i++) {
        p = U32AT(w, 32 + i * 4);
        F32AT(p, 4) = win ? -390.0f + i * 260.0f : -560.0f + i * 220.0f;
        F32AT(p, 8) = 0.0f;
        F32AT(p, 12) = win ? 150.0f : -250.0f;
    }
    for (i = 0; i < m631Num; i++) {
        p = M631_P(i);
        Hu3DModelAttrSet(S16AT(p, 112), HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(S16AT(p, 114), HU3D_ATTR_DISPOFF);
    }
    pb.pos.x = win ? 0.0f : 300.0f;
    pb.pos.y = 0.0f;
    pb.pos.z = win ? -250.0f : 150.0f;
    pb.rot = 0.0f;
    for (i = 0; i < PK_MAX; i++) {
        pk[i].pos.x = win ? -330.0f + i * 330.0f + (i == 1 ? 480.0f : 0.0f) : 30.0f + i * 260.0f + (i == 2 ? -20.0f : 0.0f);
        pk[i].pos.y = 0.0f;
        pk[i].pos.z = win ? -280.0f : (i == 1 ? -60.0f : 150.0f);
        pk[i].rot = 0.0f;
        pkShow(i, i < m631Num - 1);
    }
}

/* every frame, after the clouds have moved */
void m631_BowserFrame(u32 w)
{
    s32 i, alive = 0, ready, mode = MgSeqModeGet();
    u32 p;

    if (!bpOn(631) || m631Num == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (S16AT(U32AT(w, i * 4), 342) == 0) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    if (!m631Pose) {
        for (i = 0; i < m631Num; i++) {
            p = M631_P(i);
            if (i == 0) {
                pb.pos.x = F32AT(p, 4);
                pb.pos.y = F32AT(p, 8) + m631Seat;
                pb.pos.z = F32AT(p, 12);
                pb.rot = F32AT(p, 20);
                if (S16AT(p, 346) == 1) {
                    pbAct(BPM_PUNCH, 36, 12.0f, 1.2f);
                }
            }
            else {
                pk[i - 1].pos.x = F32AT(p, 4);
                pk[i - 1].pos.y = F32AT(p, 8) + m631Seat;
                pk[i - 1].pos.z = F32AT(p, 12);
                pk[i - 1].rot = F32AT(p, 20);
                pkShow(i - 1, 1);
                if (S16AT(p, 346) == 1) {
                    pkAct(i - 1, PKM_THROW, 32, 20.0f, 2.0f);
                }
            }
        }
    }
    if (mode >= BP_SEQ_FINISH && !m631End) {
        m631End = 1;
        pbAct(alive == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
        for (i = 0; alive == 0 && i < m631Num - 1; i++) {
            pkMotSet(i, PKM_CHEER, 1, 0.0f, 1.0f);
        }
    }
    pbPut();
    for (i = 0; i < m631Num - 1; i++) {
        pkPut(i, 0);
    }
    ready = S16AT(M631_P(0), 344) == 0 && S16AT(M631_P(0), 346) == 0;
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, S16AT(w, 9132) != 0);
    BowserModeLiveInfo(2, ready);
    BowserModeLiveInfo(3, 0);
}

#ifdef __cplusplus
}
#endif
