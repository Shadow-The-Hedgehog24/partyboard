#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Crate and Peril (m632).
 *
 * Bowser holds the box himself (left half of the picture, in the solo player's place) and does the opening chase; all
 * four heroes land in the box.
 *  - Left stick tips the box, exactly as far and as fast as in Mario Party 6 (12 degrees at most).
 *  - The box, its four layouts, the shells and the 30 seconds are Mario Party 6's own.
 *  - He wins when all four have been hit.
 *
 * Read from the recompiled code (m632_recomp.c), s6 = the game's memory: +84 the shells' actors (+0x7C how many),
 *  +196 the players, +212 characters, +244 side (0 holds the box, 1 in it), +260 0 not hit yet, +416 the landing spots
 *  (three used, room for four), +0x1D0 / +0x1D8 the tilt the stick asks for, +0x1DC / +0x1E4 the tilt now,
 *  +0x1F0 who is in, +0x24.. the opening's paths (0 the box holder, 1-3 the team), +0xC0 the box in his hands,
 *  +0x2C the winners' places, +4 step of the opening.
 * In Bowser Mode every hero is on the team side: the game never finds a box holder and the hooks put Bowser there. */
#include "game/bowser_port.h"
extern void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit);

#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M632_TILT 12.0f    /* degrees at full stick, Mario Party 6's own */
#define M632_SCALE 0.8f
#define M632_BOX_Y 95.0f   /* the box in his hands: how high and how far in front of him */
#define M632_BOX_Z 85.0f

extern s16 GwPlayerConf[]; /* 5 numbers each, the 4th is the side */

static s32 m632Time;
static s32 m632ComT;
static f32 m632ComX;
static f32 m632ComZ;
static f32 m632OldZ;
static char *m632Names;    /* s5+0x108, the names in the opening's paths */

s32 m632_BowserOn(void)
{
    return bpOn(632);
}

/* the start of the setup: all four in the box */
void m632_BowserSide(void)
{
    s32 i;

    if (!bpOn(632)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

static void m632Put(u32 s6)
{
    s16 box = S16AT(s6, 0xC0);

    pbPut();
    if (box >= 0) {
        Hu3DModelPosSet(box, pb.pos.x, pb.pos.y + M632_BOX_Y * pb.scale / 0.8f, pb.pos.z + M632_BOX_Z);
        Hu3DModelRotSet(box, F32AT(s6, 0x1DC), 0.0f, F32AT(s6, 0x1E4));
    }
}

/* the end of the setup */
void m632_BowserMake(u32 s6, u32 s5)
{
    uint32_t spotBase = s6 + 416u;
    f32 d, near, best = 0.0f;
    s8 *map;
    s32 i, k;

    if (!bpOn(632)) {
        return;
    }
    m632Names = (char *)PpcMemPtr(s5 + 0x108u, 64u);
    pbCreate(M632_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelShadowSet(pb.mdl);
    }
    Hu3DModelCameraSet(S16AT(s6, 0xC0), 1);
    /* the fourth landing spot: the empty field farthest from the other three, the shells and the blocks (the layout:
     * 8 x 8 fields of 100, 1 shell, 2-3 blocks, 4-6 landing spots) */
    map = (s8 *)PpcMemPtr(U32AT(s5, 0x2A8 + S32AT(s6, 0x19C) * 4), 64u);
    for (i = 0; i < 64; i++) {
        if (map[i] != 0) {
            continue;
        }
        near = 100000.0f;
        for (k = 0; k < 64; k++) {
            if (map[k] != 0) {
                d = bpDist((i % 8 - k % 8) * 100.0f, (i / 8 - k / 8) * 100.0f) + (map[k] == 2 || map[k] == 3 ? 100.0f : 0.0f);
                near = d < near ? d : near;
            }
        }
        if (near > best) {
            best = near;
            F32AT(spotBase, 36) = (i % 8) * 100.0f - 350.0f;
            F32AT(spotBase, 44) = (i / 8) * 100.0f - 350.0f;
        }
    }
    F32AT(spotBase, 40) = F32AT(spotBase, 4);
    m632Put(s6);
}

/* m632_f1_5A8, every frame of the opening: he chases them along the box holder's path */
void m632_BowserIntro(u32 s6)
{
    HuVecF pos, eye, up, at;
    s16 path = S16AT(s6, 36);

    if (!bpOn(632)) {
        return;
    }
    m632Time++;
    if (S16AT(s6, 4) == 1) {
        Hu3DModelObjPosGet(path, *(char **)m632Names, &pos);
        if (pos.z != m632OldZ || m632Time < 3) {
            pbMotSet(BPM_WALK, 1, 0.0f, 1.6f);
        }
        m632OldZ = pos.z;
        pb.pos = pos;
        /* his shadow, as the box holder has it */
        up.x = up.y = 0.0f;
        up.z = 1.0f;
        eye = at = pos;
        eye.y = -2600.0f;
        at.y = 100.0f;
        Hu3DShadowMultiPosSet(&eye, &up, &at, 1);
        if (Hu3DMotionEndCheck(path)) {
            S32AT(s6, 0x1F0) &= ~1;
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
    else if (S16AT(s6, 4) == 2 && pb.now == BPM_WALK) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    m632Put(s6);
}

/* m632_f1_240: the opening has three paths for the team; the fourth hero runs beside the third */
u32 m632_BowserPath(u32 no)
{
    return bpOn(632) && no > 3 ? 3 : no;
}

void m632_BowserBeside(u32 obj, u32 pos)
{
    if (bpOn(632) && U32AT(obj, 80) > 3) {
        F32AT(pos, 0) += 95.0f;
        F32AT(pos, 8) -= 40.0f;
    }
}

/* the computer: rolls the shells at somebody, as Mario Party 6's own box holder does */
static void m632Com(u32 s6)
{
    s32 i, n = 0, pick[4], num = S32AT(s6, 0x7C);
    f32 x = 0.0f, z = 0.0f, d;
    u32 act;

    if (--m632ComT <= 0) {
        m632ComT = 20 + frandmod(25);
        m632ComX = m632ComZ = 0.0f;
        if (frandmod(100) < 15) {
            return;
        }
        for (i = 0; i < 4; i++) {
            if (S32AT(s6, 260 + i * 4) == 0) {
                pick[n++] = i;
            }
        }
        if (n == 0 || num <= 0) {
            return;
        }
        for (i = 0; i < num; i++) {
            act = U32AT(s6, 84 + i * 4);
            x -= F32AT(act, 80) / num;
            z -= F32AT(act, 88) / num;
        }
        act = U32AT(U32AT(s6, 196 + pick[frandmod(n)] * 4), 60);
        x += F32AT(act, 80);
        z += F32AT(act, 88);
        d = bpDist(x, z);
        if (d > 1.0f) {
            m632ComX = x / d * 0.78f;
            m632ComZ = z / d * 0.78f;
        }
    }
    bp.sx = m632ComX;
    bp.sz = m632ComZ;
}

/* m632_f1_17C0, every frame of play: his stick is the tilt the box goes to. Returns a player for the game's own
 * lines about the box holder's body (they are skipped, it only reads from him) */
u32 m632_BowserPlay(u32 s6, u32 solo)
{
    s32 i, alive = 0;

    if (!bpOn(632)) {
        return solo;
    }
    bpPad();
    if (bp.com) {
        m632Com(s6);
    }
    F32AT(s6, 0x1D0) = bpClamp(bp.sz, -1.0f, 1.0f) * M632_TILT;
    F32AT(s6, 0x1D8) = -bpClamp(bp.sx, -1.0f, 1.0f) * M632_TILT;
    m632Put(s6);
    for (i = 0; i < 4; i++) {
        if (S32AT(s6, 260 + i * 4) == 0) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, (s32)(128.0f + F32AT(s6, 0x1E4) * -10.0f)); /* the tilt right, down: 128 = level */
    BowserModeLiveInfo(2, (s32)(128.0f + F32AT(s6, 0x1DC) * 10.0f));
    return U32AT(s6, 196);
}

/* m632_f1_2F90: a hit hero flies past the box holder. Without one (who = 4) the game shall read his own place */
u32 m632_BowserFly(u32 who, u32 hero)
{
    return bpOn(632) ? hero : who;
}

void m632_BowserFlyPos(s16 mdl)
{
    if (bpOn(632)) {
        Hu3DModelPosSet(mdl, pb.pos.x, pb.pos.y + 90.0f, pb.pos.z + 70.0f);
        if (pb.once <= 0) {
            pbAct(BPM_LAUGH, 60, 0.0f, 1.0f);
        }
    }
}

/* the frames after the time is up */
void m632_BowserEnd(u32 s6)
{
    if (bpOn(632)) {
        m632Put(s6);
    }
}

/* m632_f1_2574: only the heroes who were not hit get the coins */
u32 m632_BowserPay(u32 s6, u32 hero, u32 coins)
{
    return bpOn(632) && S32AT(s6, 260 + hero * 4) != 0 ? 0 : coins;
}

/* his winning picture: the game's own lines then set a player's body to standing, hero 1, who is hidden */
u32 m632_BowserWin(u32 s6, u32 player)
{
    if (!bpOn(632)) {
        return player;
    }
    pbAct(BPM_LAUGH, 100000, 0.0f, 1.0f);
    if (pb.mdl >= 0) {
        Hu3DModelAttrSet(pb.mdl, HU3D_MOTATTR_LOOP);
    }
    return U32AT(s6, 196);
}

/* the fourth winner's place: four of them spread over the room of three */
void m632_BowserPlace(u32 s6, u32 names, u32 no, u32 out)
{
    HuVecF pos[3];
    f32 lo = 100000.0f, hi = -100000.0f;
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DModelObjPosGet(S16AT(s6, 0x2C), (char *)PpcMemPtr(U32AT(names, i * 4), 1u), &pos[i]);
        lo = pos[i].x < lo ? pos[i].x : lo;
        hi = pos[i].x > hi ? pos[i].x : hi;
    }
    lo -= 50.0f;
    hi += 50.0f;
    F32AT(out, 0) = lo + (hi - lo) * (s32)no / 3.0f;
    F32AT(out, 4) = pos[0].y;
    F32AT(out, 8) = pos[0].z;
}

#ifdef __cplusplus
}
#endif
