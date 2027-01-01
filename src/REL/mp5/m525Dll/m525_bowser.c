#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Big Top Drop (m525).
 *
 * Bowser sits on the circus swing and drops the balls on the heroes on the tightrope. The swing moves by itself.
 *  - A lets a ball fall, B tosses it up so that it lands later. The timing is Mario Party 5's; a press that comes a
 *    little too early (M525_EARLY) still counts when he has the next ball.
 *  - Four heroes, so the tightrope and the tents are M525_LONG times as wide and the swing goes further out.
 *  - He wins when all four are down within 30 seconds.
 *
 * Bowser's model and moves are put into the game's own solo object, so the game moves him, hides and shows the ball in
 * his hand and lets him jump off when he wins. The fourth hero is a fifth object; its place in the game's list
 * (s6 +0x9C) held a pointer the game never reads.
 *
 * Read from the recompiled code (m525_recomp.c, .bss = s6): s6 +0 time of the state, +0x80 the state (1005 = the game),
 *  +0x88 the stage object, +0x8C the players: 0 the solo, 1-3 (now 4) the heroes; s5 +0xFC who won (0 solo, 1 team).
 *  A player's work (object +92): +0 which one, +4 number in GwPlayerConf, +12 character, +16 pad, +24 move, +40 state,
 *  +48 hit, +64 frames since the last ball, +76 / +80 where he was, +140 place in the winners' row. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M525_SCALE 0.9f
#define M525_LONG 1.15f    /* the tightrope, 1 = Mario Party 5's */
#define M525_SWING (-41.0f) /* how far the swing goes, degrees (Mario Party 5: -35) */
#define M525_ZOOM 3200.0f  /* the camera (Mario Party 5: 2900) */
#define M525_EARLY 10      /* frames a press is remembered */
#define M525_READY 11      /* the game's own pause between two balls */
#define M525_THROW 22      /* frames of the throw */
#define M525_SIT 8.0f      /* this much of the sitting move goes with the swing, frames */

/* what the motions of the solo are for the game: 0 stand, 1 on the swing, 2 jump, 3 land, 4 -, 5 won */
#define M525_MOT_SIT 1
#define M525_MOT_THROW 6

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

static u32 m525S4;
static u32 m525S5;
static u32 m525S6;
static u32 m525Fifth;
static s32 m525Want; /* 1 drop, 2 toss */
static s32 m525WantTime;
static s32 m525Throw;
static s32 m525Out;
static s32 m525Said;
static s32 m525Wait;
static s16 m525Pad;
static s16 m525Spot;
static f32 m525Start[4];

#define M525_OBJ(i) U32AT(m525S6, 0x8C + (i) * 4)
#define M525_WORK(i) U32AT(M525_OBJ(i), 92)
#define M525_STAGE S32AT(m525S6, 0x80)

s32 m525_BowserOn(void)
{
    return bpOn(525);
}

/* the solo and his heroes */
s32 m525_BowserObjs(void)
{
    return bpOn(525) ? 5 : 4;
}

/* heroes: 3 in Mario Party 5 */
s32 m525_BowserHeroes(void)
{
    return bpOn(525) ? 4 : 3;
}

/* the place of the fifth object belongs to somebody else for a moment */
void m525_BowserKeep(u32 obj)
{
    m525Fifth = obj;
}

static void m525Wide(u32 p)
{
    F32AT(p, 0) *= M525_LONG;
}

/* everything is made, nobody has run yet */
void m525_BowserSetup(u32 s4, u32 s5, u32 s6)
{
    static const s16 edge[] = { 0x270, 0x274, 0x358, 0x35C, 0x360, 0x368, 0x3DC, 0x3E0 };
    s32 i, j;
    f32 t;

    if (!bpOn(525)) {
        return;
    }
    m525S4 = s4;
    m525S5 = s5;
    m525S6 = s6;
    U32AT(s6, 0x9C) = m525Fifth;
    m525Want = m525WantTime = m525Throw = m525Out = m525Said = 0;
    m525Wait = 40;
    m525Pad = m525Spot = -1;
    for (i = 0; i < 8; i++) {
        m525Wide(s4 + edge[i]);
    }
    m525Wide(s5 + 0x108);
    m525Wide(s5 + 0x10C);
    F32AT(s4, 0x614) = M525_SWING;
    F32AT(s4, 0x458) = M525_ZOOM;
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
        m525Start[i] = (i - 1.5f) * 250.0f;
    }
    for (i = 3; i > 0; i--) {
        j = frandmod(i + 1);
        t = m525Start[i];
        m525Start[i] = m525Start[j];
        m525Start[j] = t;
    }
    for (i = 0; i < 3; i++) {
        F32AT(s5, 0x170 + i * 16) = m525Start[i];
    }
}

/* the tents and the floor get wider with the rope. models = the stage's models */
void m525_BowserStage(u32 models)
{
    static const s16 part[] = { 0, 1, 8, 10, 11, 12 };
    s32 i;

    if (!bpOn(525)) {
        return;
    }
    for (i = 0; i < 6; i++) {
        Hu3DModelScaleSet(S16AT(models, part[i] * 2), M525_LONG, 1.0f, 1.0f);
    }
    /* what the game shows at three heroes, at the fourth, too */
    m525Pad = Hu3DModelLink(S16AT(models, 34));
    if (m525Pad >= 0) {
        Hu3DModelLayerSet(m525Pad, 3);
        Hu3DModelCameraSet(m525Pad, 2);
        Hu3DModelPosSet(m525Pad, m525Start[3], 0.0f, 0.0f);
    }
    m525Spot = Hu3DModelLink(S16AT(models, 40));
    if (m525Spot >= 0) {
        Hu3DModelLayerSet(m525Spot, 7);
        Hu3DModelCameraSet(m525Spot, 1);
        Hu3DModelAttrSet(m525Spot, HU3D_ATTR_DISPOFF);
    }
}

/* the number in GwPlayerConf of object no */
u32 m525_BowserConf(s32 no, u32 old)
{
    if (!bpOn(525)) {
        return old;
    }
    return no == 0 ? 0 : no - 1;
}

/* the solo's character: nobody */
s32 m525_BowserChar(s32 no, s32 old)
{
    return bpOn(525) && no == 0 ? -1 : old;
}

/* the solo never thinks for himself, this file does it */
s32 m525_BowserPadNo(s32 no, s32 old)
{
    return bpOn(525) && no == 0 ? 0 : old;
}

/* is this the work of the solo object with Bowser in it? */
s32 m525_BowserIs(u32 work)
{
    return bpOn(525) && S32AT(work, 0) == 0;
}

s32 m525_BowserBody(void)
{
    pbCreate(M525_SCALE, 0, 2);
    return pb.mdl >= 0 ? pb.mdl : pbEmpty();
}

static s16 m525MotRead(s32 file, s32 def)
{
    void *data = HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
    s16 mot = data == NULL || pb.mdl < 0 ? -1 : Hu3DJointMotion(pb.mdl, data);

    HuDataDirClose(DATADIR_BKOOPASUIT);
    return mot >= 0 ? mot : pb.mot[def];
}

s32 m525_BowserMove(s32 no)
{
    switch (no) {
        case M525_MOT_SIT:
            /* the Bowser Suit's squashed sit, the frames before it gets up */
            return m525MotRead(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1D), BPM_IDLE);
        case 2:
            return m525MotRead(DATA_MAKE_NUM(DATADIR_BKOOPASUIT, 0x1B), BPM_PUNCH);
        case 4:
            return pb.mot[BPM_HIT];
        case 5:
            return pb.mot[BPM_LAUGH];
    }
    return pb.mot[BPM_IDLE];
}

/* an object got its first place and size */
void m525_BowserStart(u32 obj)
{
    s32 no;

    if (!bpOn(525)) {
        return;
    }
    no = S32AT(U32AT(obj, 92), 0);
    if (no == 0) {
        F32AT(obj, 48) = F32AT(obj, 52) = F32AT(obj, 56) = M525_SCALE;
        S16AT(U32AT(obj, 72), M525_MOT_THROW * 2) = pb.mot[BPM_PUNCH];
    }
    else if (no == 4) {
        F32AT(obj, 24) = m525Start[3];
        F32AT(obj, 28) = F32AT(obj, 32) = F32AT(obj, 40) = 0.0f;
    }
}

u32 m525_BowserHand(void)
{
    { static u32 s_; return PpcSectionInit(&s_, "itemhook_R", 11u); }
}

/* how much of the sitting move the swing plays */
f32 m525_BowserSit(u32 work, f32 max)
{
    return m525_BowserIs(work) && max > M525_SIT ? M525_SIT : max;
}

/* another hero than no: step 0, 1, 2 go through the other three */
u32 m525_BowserOther(s32 no, s32 step, u32 old)
{
    return bpOn(525) ? ((no + step + 4) & 3) + 1 : old;
}

/* the rope has room for eleven corners: no more of them now */
s32 m525_BowserFeet(s32 corner)
{
    return bpOn(525) && corner >= 9 ? 99 : 0;
}

s32 m525_BowserFeetNum(void)
{
    return bpOn(525) ? 12 : 9;
}

/* where he lands when he won */
s32 m525_BowserLand(s32 x)
{
    return bpOn(525) ? (s32)(x * M525_LONG) : x;
}

/* the game asks this when the first three are down */
s32 m525_BowserAllOut(void)
{
    return !bpOn(525) || S32AT(M525_WORK(4), 48) != 0;
}

/* 0 = wait with the winners' row, the fourth is still in the air */
u32 m525_BowserWait(u32 go)
{
    u32 w;

    if (!bpOn(525) || F32AT(m525S6, 0) != 60.0f) {
        return go;
    }
    w = M525_WORK(4);
    return S32AT(w, 48) == 0 && S32AT(w, 24) != 0 ? 0 : go;
}

/* the winners' row, from the left to the right */
void m525_BowserLine(void)
{
    s32 i, j, n = 0, left;

    if (!bpOn(525)) {
        return;
    }
    for (i = 1; i <= 4; i++) {
        n += S32AT(M525_WORK(i), 48) == 0;
    }
    for (i = 1; i <= 4; i++) {
        left = 0;
        for (j = 1; j <= 4; j++) {
            if (j != i && S32AT(M525_WORK(j), 48) == 0
                && (F32AT(M525_OBJ(j), 24) < F32AT(M525_OBJ(i), 24)
                    || (F32AT(M525_OBJ(j), 24) == F32AT(M525_OBJ(i), 24) && j < i))) {
                left++;
            }
        }
        F32AT(M525_WORK(i), 140) = left - (n - 1) * 0.5f;
    }
}

/* the computer's Bowser: a ball when somebody is under it, now and then just so */
static s32 m525Com(void)
{
    f32 d, x = F32AT(M525_OBJ(0), 24) * 0.9375f;
    s32 i, near = 0;

    if (m525Wait > 0) {
        m525Wait--;
        return 0;
    }
    for (i = 1; i <= 4; i++) {
        if (S32AT(M525_WORK(i), 48) == 0) {
            d = F32AT(M525_OBJ(i), 24) - x;
            near |= d > -110.0f && d < 110.0f;
        }
    }
    if (frandmod(100) >= (near ? 14 : 2)) {
        return 0;
    }
    m525Wait = 8 + frandmod(24);
    return frandmod(100) < 20 ? 2 : 1;
}

/* once a frame while he swings. What the game would do is old; toss = 1 for the second question */
f32 m525_BowserBall(u32 work, s32 toss, f32 old)
{
    s32 now;

    if (!bpOn(525) || M525_STAGE != 1005) {
        return old; /* the balls of the opening are the game's */
    }
    if (!toss) {
        bpPad();
        if (bp.com) {
            now = m525Com();
        }
        else {
            now = (bp.down & PAD_BUTTON_A) ? 1 : (bp.down & PAD_BUTTON_B) ? 2 : 0;
        }
        if (now != 0) {
            m525Want = now;
            m525WantTime = M525_EARLY;
        }
        else if (m525Want != 0 && --m525WantTime < 0) {
            m525Want = 0;
        }
    }
    if (m525Want == 0 || S32AT(work, 64) < M525_READY || m525Want != (toss ? 2 : 1)) {
        return 0.0f;
    }
    /* he lets go: the arm comes down for a drop, goes up for a toss */
    if (S32AT(work, 24) == M525_MOT_SIT && pb.mdl >= 0 && pb.mot[BPM_PUNCH] >= 0) {
        m525Throw = M525_THROW;
        Hu3DModelAttrReset(pb.mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(pb.mdl, pb.mot[BPM_PUNCH], toss ? 14.0f : 38.0f, 4.0f, HU3D_MOTATTR_NONE);
        Hu3DMotionSpeedSet(pb.mdl, 1.2f);
    }
    m525Want = 0;
    return 1.0f;
}

/* the end of every frame of the solo object */
void m525_BowserFrame(u32 obj)
{
    u32 work = U32AT(obj, 92), stage;
    s32 i, out = 0, won;

    if (!m525_BowserIs(work) || m525S6 == 0) {
        return;
    }
    if (m525Throw > 0) {
        m525Throw--;
        if (S32AT(work, 24) != M525_MOT_SIT) {
            m525Throw = 0; /* the game gave him another move */
            Hu3DMotionSpeedSet(pb.mdl, 1.0f);
        }
        else if (m525Throw == 0) {
            Hu3DMotionShiftSet(pb.mdl, S16AT(U32AT(obj, 72), M525_MOT_SIT * 2), 0.0f, 6.0f, HU3D_MOTATTR_LOOP);
            Hu3DMotionSpeedSet(pb.mdl, 1.0f);
        }
    }
    for (i = 0; i < 4; i++) {
        if (S32AT(M525_WORK(i + 1), 48) != 0) {
            out |= 1 << i;
        }
    }
    if (M525_STAGE == 1005) {
        for (i = 0; i < 4; i++) {
            if ((out & ~m525Out) & (1 << i)) {
                BowserModeHeroOut(i);
                HuAudFXPlay(BOWSER_SE_GRUNT);
            }
        }
    }
    m525Out = out;
    won = S32AT(m525S5, 0xFC);
    if (M525_STAGE >= 1006 && won >= 0 && !m525Said) {
        m525Said = 1;
        HuAudFXPlay(won == 0 ? BOWSER_SE_LAUGH : BOWSER_SE_UPSET);
    }
    /* the fourth hero's share of what the game shows for three */
    stage = U32AT(U32AT(m525S6, 0x88), 64);
    if (m525Pad >= 0) {
        if (Hu3DData[S16AT(stage, 34)].attr & HU3D_ATTR_DISPOFF) {
            Hu3DModelAttrSet(m525Pad, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(m525Pad, HU3D_ATTR_DISPOFF);
        }
    }
    if (won == 1 && M525_STAGE == 1006 && F32AT(m525S6, 0) == 81.0f) {
        Hu3DModelShadowSet(S16AT(U32AT(M525_OBJ(4), 64), 0));
    }
    if (won == 1 && M525_STAGE == 1007 && m525Spot >= 0) {
        Hu3DModelAttrReset(m525Spot, HU3D_ATTR_DISPOFF);
        Hu3DModelPosSet(m525Spot, F32AT(M525_OBJ(4), 24), F32AT(M525_OBJ(4), 28), F32AT(M525_OBJ(4), 32));
    }
    BowserModeLiveInfo(0, 15 & ~m525Out);
    BowserModeLiveInfo(1, S32AT(work, 64) >= M525_READY);
    BowserModeLiveInfo(2, M525_STAGE == 1005);
    BowserModeLiveInfo(3, 0);
}

#ifdef __cplusplus
}
#endif
