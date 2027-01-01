#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Snow Brawl (m626).
 *
 * Bowser and three Koopa Kids, each in another color, against all four heroes:
 *  - The left stick walks, B packs a snowball, A throws it. The Kids play by themselves.
 *  - Bowser freezes only at the third hit and can't be hit again for a moment after each one. Everybody else freezes
 *    at the first, as in Mario Party 6.
 *  - He wins when all four heroes are frozen. The heroes win when he is frozen or when the time is up.
 *
 * Read from the recompiled code (m626_recomp.c): the solo player has four Shy Guys. The first one is Bowser now, the
 *  other three are the Kids: the game moves them, their own models are not to be seen. A fighter = a: +104 side (0 =
 *  Bowser's), +112 which start place, +184 1 = the ice is closed, +188 place, +200 step, +216 where he looks, +228
 *  buttons pressed, +236 / +240 stick (angle, 0..1), +244 move, +288 1 = the computer, +368 1 = the game leads him,
 *  +372 in the air, +412 / +416 frames of packing / throwing left, +424 1 = hit, +444 1 = has a snowball, +448 its
 *  model, +464 / +468 how big the ice is, +548 which player (a Shy Guy: his list), +552 character (a Shy Guy: 0..3). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/bowser_port_kid.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */
SHARED_SYM extern HuVecF CRotM[];

/* tuning (Kyle can change these after playtesting) */
#define M626_SCALE 0.9f
#define M626_HITS 3
#define M626_SAFE 90       /* frames he can't be hit after a hit */
#define M626_SPEED 7.6f    /* the others walk 8.3 */

extern int Mp6HuAudFXPlay(int seId);

static u32 m626Hero[4];
static u32 m626Boss;
static u32 m626Help[4];
static s32 m626Hits = M626_HITS;
static s32 m626Safe;
static s32 m626In;         /* the Shy Guys have landed: Bowser is where his fighter is */
static s32 m626Time;
static s32 m626End;
static s32 m626Froze;

s32 m626_BowserOn(void)
{
    return bpOn(626);
}

/* while the game makes its players: every hero is on the team side (side[4], 1 = the team) */
void m626_BowserSide(u32 side)
{
    s32 i;

    if (!bpOn(626)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
        S32AT(side, i * 4) = 1;
    }
}

/* a hero has been made: four places in a row */
void m626_BowserHero(u32 a)
{
    s32 no = S32AT(a, 548) & 3;

    if (!bpOn(626)) {
        return;
    }
    m626Hero[no] = a;
    F32AT(a, 188) = (no == 0 || no == 3) ? 300.0f : 400.0f;
    F32AT(a, 196) = -330.0f + no * 220.0f;
    F32AT(a, 216) = 270.0f;
    F32AT(a, 388) = F32AT(a, 188);
    F32AT(a, 396) = F32AT(a, 196);
}

/* a Shy Guy has been made (obj + 64 = his models) */
void m626_BowserHelper(u32 a, s16 mdl)
{
    s32 no = S32AT(a, 552);

    if (!bpOn(626) || no < 0 || no > 3) {
        return;
    }
    if (no == 0) {
        m626Boss = a;
        pbCreate(M626_SCALE, 0, 1);
        if (pb.mdl >= 0) {
            Hu3DModelLayerSet(pb.mdl, 5);
            Hu3DModelShadowSet(pb.mdl);
        }
        pb.pos.x = -300.0f;
        pb.rot = 90.0f;
        pbPut();
        pkCreate(3, 1.0f, 5, 1);
        F32AT(a, 456) = 90.0f;  /* a ball starts so far in front of him */
        F32AT(a, 96) = 75.0f;   /* he is wider */
        F32AT(a, 464) = 2.0f;
        F32AT(a, 468) = 1.35f;
        F32AT(a, 472) = M626_SPEED;
    }
    m626Help[no] = a;
    if (no == 0 ? pb.mdl >= 0 : pk[no - 1].mdl >= 0) {
        Hu3DModelHookReset(mdl); /* the snowball in the hand is shown by itself, see m626Ball */
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        if (no > 0) {
            pkShow(no - 1, 1);
        }
    }
}

/* the snowball he carries */
static void m626Ball(u32 a, f32 x, f32 y, f32 z, f32 rot, f32 side, f32 up)
{
    f32 r = rot * 3.14159265f / 180.0f;
    f32 s = (f32)sin(r), c = (f32)cos(r);

    Hu3DModelPosSet(S16AT(a, 450), x - c * side + s * 30.0f, y + up, z + s * side + c * 30.0f);
}

/* Bowser's fighter reads the controller. 0 = the game's own computer plays him */
s32 m626_BowserPad(u32 a)
{
    f32 r;

    if (!bpOn(626) || a != m626Boss || bp.com) {
        return 0;
    }
    r = bpDist(bp.sx, bp.sz);
    S32AT(a, 368) = 0;
    U32AT(a, 232) = bp.btn;
    U32AT(a, 228) = bp.down;
    F32AT(a, 240) = r > 1.0f ? 1.0f : r;
    if (r > 0.0f) {
        F32AT(a, 236) = bpAngle(bp.sx, bp.sz) + CRotM[0].y;
    }
    return 1;
}

/* a snowball of the other side hits a. 1 = it does nothing more: Bowser is not down yet */
s32 m626_BowserHit(u32 a)
{
    if (!bpOn(626) || a != m626Boss) {
        return 0;
    }
    if (m626Safe > 0) {
        return 1;
    }
    m626Hits--;
    m626Safe = M626_SAFE;
    if (m626Hits <= 0) {
        return 0;
    }
    pbAct(BPM_HIT, 40, 0.0f, 1.2f);
    HuAudFXPitchSet(HuAudFXPlay(BOWSER_SE_ROAR), -300);
    return 1;
}

static s32 m626Alive(s32 closed)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        if (m626Hero[i] != 0 && S32AT(m626Hero[i], closed) == 0) {
            n++;
        }
    }
    return n;
}

/* the game counts who is left of each side: side 0 is Bowser. end = for the winner: the time is up, he has lost */
void m626_BowserCount(u32 num, s32 end)
{
    if (!bpOn(626)) {
        return;
    }
    if (end) {
        S32AT(num, 0) = m626Alive(424) > 0 ? 0 : 1;
    }
    else {
        S32AT(num, 0) = m626Boss != 0 && S32AT(m626Boss, 184) == 0;
    }
}

static void m626BossPut(u32 a)
{
    s32 mode = MgSeqModeGet();
    f32 v = bpDist(F32AT(a, 200), F32AT(a, 208));

    if (!m626In) {
        /* until the Shy Guys have landed he is where the solo player was, and backs off as that one did */
        if (mode >= BP_SEQ_START && m626Time++ > 108 && pb.pos.x > -520.0f) {
            pb.pos.x -= 5.0f;
            pbMotSet(BPM_WALK, 1, 0.0f, 1.0f);
        }
        else {
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
        if (S32AT(a, 0) & 1) {
            m626In = 1;
            F32AT(a, 188) = F32AT(a, 388) = pb.pos.x;
            F32AT(a, 192) = F32AT(a, 392) = 0.0f;
            F32AT(a, 196) = F32AT(a, 396) = pb.pos.z;
            F32AT(a, 216) = 90.0f;
        }
        return;
    }
    pb.pos = VECAT(a, 188);
    pb.rot = F32AT(a, 216);
    if (S32AT(a, 424) != 0) {
        if (!m626Froze) {
            m626Froze = 1;
            pbAct(BPM_HIT, 0, 12.0f, 0.0f);
            HuAudFXPitchSet(HuAudFXPlay(BOWSER_SE_ROAR), -700);
        }
        return;
    }
    if (S32AT(a, 412) == 29) {
        pbAct(BPM_PUNCH, 24, 4.0f, 0.9f);
    }
    if (S32AT(a, 416) == 29) {
        pbAct(BPM_PUNCH, 28, 12.0f, 1.2f);
    }
    if (pb.once == 0) {
        if (v > 0.5f) {
            pbMotSet(BPM_WALK, 1, 0.0f, 0.7f + v * 0.08f);
        }
        else {
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
        }
    }
    if (mode >= BP_SEQ_FINISH && !m626End) {
        m626End = 1;
        pbAct(m626Alive(424) == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
}

/* every frame, each of Bowser's fighters, after the game has moved him */
void m626_BowserFrame(u32 a)
{
    s32 i, k, no = S32AT(a, 552), kids = 0, alive = 0;
    f32 v;

    if (!bpOn(626) || no < 0 || no > 3) {
        return;
    }
    if (no > 0) {
        k = no - 1;
        if (pk[k].mdl < 0) {
            return;
        }
        v = bpDist(F32AT(a, 200), F32AT(a, 208));
        pk[k].pos = VECAT(a, 188);
        pk[k].rot = F32AT(a, 216);
        if (S32AT(a, 424) != 0) {
            Hu3DMotionSpeedSet(pk[k].mdl, 0.0f);
            pk[k].hop = 0.0f;
        }
        else {
            if (S32AT(a, 412) == 29 || S32AT(a, 416) == 29) {
                pkAct(k, PKM_THROW, 28, 20.0f, 2.2f);
            }
            if (MgSeqModeGet() >= BP_SEQ_FINISH && pk[k].now != PKM_CHEER && m626Alive(424) == 0) {
                pkMotSet(k, PKM_CHEER, 1, 0.0f, 1.0f);
                pk[k].once = 0;
            }
        }
        pkPut(k, v > 0.5f && S32AT(a, 372) == 0 && S32AT(a, 424) == 0);
        m626Ball(a, pk[k].pos.x, pk[k].pos.y, pk[k].pos.z, pk[k].rot, 45.0f, 75.0f);
        return;
    }
    bpPad();
    if (m626Safe > 0) {
        m626Safe--;
    }
    m626BossPut(a);
    pbPut();
    /* he blinks while nothing can hit him */
    pbShow(S32AT(a, 424) != 0 || m626Safe <= 0 || (m626Safe & 4) == 0);
    m626Ball(a, pb.pos.x, pb.pos.y, pb.pos.z, pb.rot, 85.0f, 130.0f);
    for (i = 0; i < 4; i++) {
        if (m626Hero[i] != 0 && S32AT(m626Hero[i], 424) == 0) {
            alive |= 1 << i;
        }
        else if (m626Hero[i] != 0) {
            BowserModeHeroOut(i);
        }
        if (i > 0 && m626Help[i] != 0 && S32AT(m626Help[i], 424) == 0) {
            kids |= 1 << (i - 1);
        }
    }
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, m626Hits < 0 ? 0 : m626Hits);
    BowserModeLiveInfo(2, kids);
    BowserModeLiveInfo(3, S32AT(a, 444) != 0);
}

#ifdef __cplusplus
}
#endif
