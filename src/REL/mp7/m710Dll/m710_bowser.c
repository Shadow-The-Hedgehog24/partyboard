#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Big Dripper (m710) with Bowser after the honey jars.
 *
 * The heroes catch honey as in Mario Party 7 and duck (A) from the bees. Kyle's design:
 *  - Bowser starts in the middle with no jar. He punches a hero (B): the hero is stunned and Bowser takes the
 *    jar with all its honey. With a jar he catches honey himself;
 *  - a hero without a jar punches (B) Bowser or another hero to take a jar the same way;
 *  - Bowser ducks from the bees too (hold A). If they get him he is out twice as long as a hero;
 *  - Bowser wins when his jar is the fullest at the end. If not, the heroes win.
 * With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m710_recomp.c), s5 / s6 = m710_s5 / m710_s6:
 *  players: P = *( *(s6 +224 + 4 i) + 92): +0 number, +4 character, +12 pad, +16 model, +18 nine motions (0 stand,
 *   1 walk, 2 run, 3 duck, 4 stung, 5 dizzy), +36 the motion now, +40 x y z, +64 turn, +88 step this frame, +100
 *   push this frame, +130 jar model, +132 splash model, +136 honey, +144 the number on the TV, +148 computer,
 *   +192 what he does (0-2 stand, walk, run; 3-5 duck; 6-8 stung). The field is round, 662 wide;
 *  bees: M = *( *(s6 +244) + 92): +16 phase (4 = they strike), +8 of +10 frames of it;
 *  s6 +84 how many have the most, s5 +532 + 4 i who has it.
 * Hooks in m710_recomp.c: m710_BowserMain once a frame (m710_f1_EBC), m710_BowserHero at the start of a player's
 * frame (m710_f1_2528, TRUE = we moved him), m710_BowserState and m710_BowserHoney where a drop of honey looks for
 * a jar (m710_f1_7544), m710_BowserResult before the winners are called (m710_f1_16EC). */
#include "../m757Dll/bowser_body.h"
#include "mp7/mgscore.h"

#define PLAYER(s6, i) U32AT(U32AT(s6, 224 + (i) * 4), 92)
#define BEES(s6) U32AT(U32AT(s6, 244), 92)

/* tuning (Kyle can change these after playtesting) */
#define M710_SCALE 0.85f
#define M710_SPEED 8.5f
#define M710_FIELD 600.0f
#define M710_BODY 130.0f
#define M710_REACH 190.0f       /* Bowser's punch */
#define M710_HERO_REACH 200.0f  /* a hero's */
#define M710_STUN 90            /* 1.5 seconds */
#define M710_GRACE 60           /* a new jar is safe for a second */
#define M710_BEES 260           /* Bowser and the bees (a hero: 130) */

extern void *m710_DataSelHeapReadNum(s32 num, s32 mallocNo, HeapID heap);

static s32 m710State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m710S6;
static s32 m710Made;
static s32 m710Jar;      /* Bowser has one */
static s32 m710Honey;
static s16 m710JarMdl;
static MGSCORE *m710Score;
static s32 m710NoJar[4]; /* a hero without one */
static s32 m710Stun[4];
static s32 m710Punch[4]; /* frames into a punch, 0 none */
static s32 m710Cool[4];
static s32 m710Grace[5]; /* 4 = Bowser */
static s16 m710PunchMot[4];
static s32 m710Duck;
static s32 m710ComT;
static s32 m710Over;
static s32 m710LogT;

static s32 m710BowserOn(void)
{
    if (m710State == 0) {
        m710State = BowserModeMp7Take(710) ? 1 : -1;
    }
    return m710State > 0;
}

/* the honey in a jar's model: 5 frames a drop, full at 60 */
static void m710JarFill(s16 mdl, s32 honey)
{
    Hu3DMotionTimeSet(mdl, honey * 5 > 60 ? 60.0f : honey * 5.0f);
}

/* who = the hero who loses his jar: honey and all */
static s32 m710JarLose(s32 who)
{
    u32 p = PLAYER(m710S6, who);
    s32 honey = S32AT(p, 136);

    S32AT(p, 136) = 0;
    m710NoJar[who] = 1;
    Hu3DModelAttrSet(S16AT(p, 130), HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(S16AT(p, 132), HU3D_ATTR_DISPOFF);
    return honey;
}

static void m710JarGet(s32 who, s32 honey)
{
    u32 p = PLAYER(m710S6, who);

    S32AT(p, 136) = honey;
    m710NoJar[who] = 0;
    m710Grace[who] = M710_GRACE;
    Hu3DModelAttrReset(S16AT(p, 130), HU3D_ATTR_DISPOFF);
    m710JarFill(S16AT(p, 130), honey);
}

static void m710HeroStun(s32 who)
{
    u32 p = PLAYER(m710S6, who);

    if (S32AT(p, 192) >= 6) {
        return; /* the bees have him already */
    }
    m710Stun[who] = M710_STUN;
    m710Punch[who] = 0;
    CharMotionShiftSet(S32AT(p, 4), S16AT(p, 26), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    S16AT(p, 36) = S16AT(p, 26);
    omVibrate((s16)who, 20, 4, 4);
}

/* a hero's fist: the closest one with a jar in front of him, 4 = Bowser, -1 none */
static s32 m710HeroHits(s32 who)
{
    u32 p = PLAYER(m710S6, who), q;
    s32 i, hit = -1;
    f32 dx, dz, d, diff, best = M710_HERO_REACH;

    for (i = 0; i < 5; i++) {
        if (i == who || m710Grace[i] > 0) {
            continue;
        }
        if (i == 4) {
            if (!m710Jar) {
                continue;
            }
            dx = bb.pos.x - F32AT(p, 40);
            dz = bb.pos.z - F32AT(p, 48);
        }
        else {
            if (m710NoJar[i]) {
                continue;
            }
            q = PLAYER(m710S6, i);
            dx = F32AT(q, 40) - F32AT(p, 40);
            dz = F32AT(q, 48) - F32AT(p, 48);
        }
        d = bbDist(dx, dz);
        diff = bbDiff(bbAngle(dx, dz), F32AT(p, 68));
        if (d < best && (d < 90.0f || (diff < 70.0f && diff > -70.0f))) {
            best = d;
            hit = i;
        }
    }
    return hit;
}

/* the computer's hero without a jar: after the closest one */
static s32 m710HeroCom(s32 who, u32 p)
{
    f32 dx, dz, d, best = 100000.0f, bx = 0.0f, bz = 0.0f;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (i == who || (i == 4 ? !m710Jar : m710NoJar[i])) {
            continue;
        }
        dx = (i == 4 ? bb.pos.x : F32AT(PLAYER(m710S6, i), 40)) - F32AT(p, 40);
        dz = (i == 4 ? bb.pos.z : F32AT(PLAYER(m710S6, i), 48)) - F32AT(p, 48);
        d = bbDist(dx, dz);
        if (d < best) {
            best = d;
            bx = dx / (d + 0.01f);
            bz = dz / (d + 0.01f);
        }
    }
    if (best > 90000.0f) {
        return 0;
    }
    F32AT(p, 88) = bx * 8.0f;
    F32AT(p, 96) = bz * 8.0f;
    F32AT(p, 68) = bbAngle(bx, bz);
    Hu3DModelRotSet(S16AT(p, 16), 0.0f, F32AT(p, 68), 0.0f);
    if (S16AT(p, 36) != S16AT(p, 22)) {
        CharMotionShiftSet(S32AT(p, 4), S16AT(p, 22), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        S16AT(p, 36) = S16AT(p, 22);
    }
    return best < 150.0f && frandmod(12 - S32AT(p, 152) * 2) == 0;
}

/* m710_f1_2528, a player's frame: TRUE = he is stunned or punching, or the computer goes for a jar */
s32 m710_BowserHero(u32 obj)
{
    u32 p = U32AT(obj, 92);
    s32 who, hit, honey, go, own = 0;

    if (!m710BowserOn() || !m710Made || MgSeqModeGet() != 5) {
        return 0;
    }
    who = S32AT(p, 0) & 3;
    if (m710Cool[who] > 0) {
        m710Cool[who]--;
    }
    MgScoreValueIntSet(PpcEraScoreToNative(U32AT(p, 144)), S32AT(p, 136));
    if (m710Stun[who] > 0) {
        if (--m710Stun[who] == 0) {
            S16AT(p, 36) = -1; /* the game picks his motion again */
            S32AT(p, 192) = 0;
        }
        return 1;
    }
    if (m710Punch[who] > 0) {
        m710Punch[who]++;
        if (m710Punch[who] == 9 && (hit = m710HeroHits(who)) >= 0) {
            if (hit == 4) {
                honey = m710Honey;
                m710Honey = 0;
                m710Jar = 0;
                bbStun(M710_STUN);
            }
            else {
                honey = m710JarLose(hit);
                m710HeroStun(hit);
            }
            m710JarGet(who, honey);
            m710Grace[hit] = 0;
            OSReport("m710 bowser: player %d takes the jar of %d, honey %d\n", who, hit, honey);
        }
        if (m710Punch[who] > 28) {
            m710Punch[who] = 0;
            m710Cool[who] = 20;
            S16AT(p, 36) = -1;
        }
        return 1;
    }
    if (!m710NoJar[who] || S32AT(p, 192) >= 3) {
        return 0;
    }
    if (S32AT(p, 148)) {
        if (S32AT(BEES(m710S6), 16) >= 2) {
            return 0; /* he watches the bees */
        }
        go = m710HeroCom(who, p);
        own = 1;
    }
    else {
        go = HuPadBtnDown[S32AT(p, 12)] & PAD_BUTTON_B;
    }
    if (go && m710Cool[who] == 0) {
        m710Punch[who] = 1;
        F32AT(p, 88) = F32AT(p, 96) = 0.0f;
        CharMotionShiftSet(S32AT(p, 4), m710PunchMot[who], 0.0f, 3.0f, HU3D_MOTATTR_NONE);
        S16AT(p, 36) = m710PunchMot[who];
        own = 1;
    }
    return own;
}

/* m710_f1_7544: may he catch honey (7 = no, the game's "stung") */
u32 m710_BowserState(u32 player)
{
    if (m710BowserOn() && (m710NoJar[S32AT(player, 0) & 3] || m710Stun[S32AT(player, 0) & 3] > 0)) {
        return 7;
    }
    return U32AT(player, 192);
}

/* m710_f1_7544: a drop at x z (as bits) that takers heroes stand under. Nobody: Bowser may have it */
u32 m710_BowserHoney(u32 drop, u32 takers, u32 x, u32 z)
{
    if (!m710BowserOn() || !m710Jar || takers != 0 || bb.step == BBS_STUN || MgSeqModeGet() != 5) {
        return takers;
    }
    if (bbDist(*(f32 *)&x - bb.pos.x, *(f32 *)&z - bb.pos.z) < 100.0f) {
        if (m710Honey < 99) {
            m710Honey++;
        }
        Hu3DModelAttrSet(S16AT(drop, 0), HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(S16AT(drop, 2), HU3D_ATTR_DISPOFF);
    }
    return takers;
}

static void m710ComPlay(void)
{
    u32 bees = BEES(m710S6), p;
    s32 i, who = -1;
    f32 d, best = 100000.0f;

    if (m710ComT > 0) {
        m710ComT--;
    }
    if (S32AT(bees, 16) == 3 || S32AT(bees, 16) == 4) {
        return; /* m710Play ducks for him */
    }
    if (m710Jar) {
        /* stay away from the closest hero and under the honey in the middle */
        for (i = 0; i < 4; i++) {
            p = PLAYER(m710S6, i);
            d = bbDist(F32AT(p, 40) - bb.pos.x, F32AT(p, 48) - bb.pos.z);
            if (d < best) {
                best = d;
                who = i;
            }
        }
        p = PLAYER(m710S6, who);
        if (best < 330.0f) {
            bb.sx = (bb.pos.x - F32AT(p, 40)) / (best + 1.0f) - bb.pos.x / 700.0f;
            bb.sz = (bb.pos.z - F32AT(p, 48)) / (best + 1.0f) - bb.pos.z / 700.0f;
        }
        else {
            bbComGo(0.0f, 0.0f, 150.0f);
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        p = PLAYER(m710S6, i);
        d = bbDist(F32AT(p, 40) - bb.pos.x, F32AT(p, 48) - bb.pos.z) - S32AT(p, 136) * 40.0f;
        if (!m710NoJar[i] && d < best) {
            best = d;
            who = i;
        }
    }
    if (who >= 0) {
        p = PLAYER(m710S6, who);
        d = bbComGo(F32AT(p, 40), F32AT(p, 48), 60.0f);
        if (d < M710_REACH - 30.0f && m710ComT == 0) {
            bb.btn |= PAD_BUTTON_B;
            m710ComT = 70;
        }
    }
}

static void m710Play(void)
{
    u32 bees = BEES(m710S6), p;
    s32 i, ev, hold;
    f32 d, dx, dz;

    for (i = 0; i < 5; i++) {
        if (m710Grace[i] > 0) {
            m710Grace[i]--;
        }
    }
    bbPadRead();
    if (bb.com) {
        m710ComPlay();
        hold = S32AT(bees, 16) == 4 || (S32AT(bees, 16) == 3 && S16AT(bees, 8) > 18);
    }
    else {
        hold = bowserPadBtn & PAD_BUTTON_A;
    }
    bb.can = m710Jar ? 0 : BB_CAN_PUNCH;
    if (m710Duck > 0) {
        /* down on his belly while A is held, then up again */
        if (hold && m710Duck < 1000) {
            m710Duck = 16;
        }
        if (--m710Duck == 0) {
            bbStepSet(BBS_WALK);
        }
        else if (m710Duck == 15) {
            Hu3DMotionSpeedSet(bb.mdl, hold ? 0.0f : 3.5f);
        }
    }
    else if (hold && bb.step == BBS_WALK) {
        m710Duck = 16;
        bbStepSet(BBS_OFF);
        bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 117.0f, 0.0f);
    }
    if (S32AT(bees, 16) == 4 && S16AT(bees, 8) + 20 < S16AT(bees, 10) && bb.step != BBS_OFF && bb.step != BBS_STUN) {
        bbStun(M710_BEES);
        OSReport("m710 bowser: the bees got him\n");
    }
    ev = bbPlay(0.0f, 1);
    d = bbDist(bb.pos.x, bb.pos.z);
    if (d > M710_FIELD) {
        bb.pos.x *= M710_FIELD / d;
        bb.pos.z *= M710_FIELD / d;
    }
    for (i = 0; i < 4; i++) {
        p = PLAYER(m710S6, i);
        dx = F32AT(p, 40) - bb.pos.x;
        dz = F32AT(p, 48) - bb.pos.z;
        d = bbDist(dx, dz);
        if ((ev & BBE_PUNCH) && !m710Jar && !m710NoJar[i] && m710Grace[i] == 0
            && bbFistHits(F32AT(p, 40), 0.0f, F32AT(p, 48), M710_REACH)) {
            m710Honey = m710JarLose(i);
            m710HeroStun(i);
            m710Jar = 1;
            m710Grace[4] = M710_GRACE;
            OSReport("m710 bowser: Bowser takes the jar of %d, honey %d\n", i, m710Honey);
        }
        if (d < M710_BODY) {
            if (d < 1.0f) {
                dx = d = 1.0f;
            }
            F32AT(p, 100) += dx / d * (M710_BODY - d) * 0.3f; /* he can't be walked through */
            F32AT(p, 108) += dz / d * (M710_BODY - d) * 0.3f;
        }
    }
    MgScoreValueIntSet(m710Score, m710Honey);
}

static s32 m710Best(void)
{
    s32 i, best = 0;

    for (i = 0; i < 4; i++) {
        if (S32AT(PLAYER(m710S6, i), 136) > best) {
            best = S32AT(PLAYER(m710S6, i), 136);
        }
    }
    return best;
}

/* m710_f1_16EC, when the winners are called: MP7 calls a draw when s6 +84 is 0 */
void m710_BowserResult(u32 s5, u32 s6)
{
    s32 i, best;

    if (!m710BowserOn() || !m710Made) {
        return;
    }
    best = m710Best();
    if (m710Jar && m710Honey > best) {
        S32AT(s6, 84) = 0;
    }
    else {
        S32AT(s6, 84) = 1;
        for (i = 0; i < 4; i++) {
            S32AT(s5, 532 + i * 4) = 1;
        }
    }
    OSReport("m710 bowser: Bowser %d, the best hero %d\n", m710Honey, best);
}

static void m710Create(u32 s5)
{
    s32 i;
    void *data;

    bbCreate(M710_SCALE, M710_SPEED, BB_CAN_PUNCH);
    bb.pos.z = -60.0f;
    for (i = 0; i < 4; i++) {
        m710PunchMot[i] = Mp7CharMotionCreate(S32AT(PLAYER(m710S6, i), 4), MP7_MARIOMOT(0x05));
    }
    data = m710_DataSelHeapReadNum(5832709, 0x10000000, (HeapID)2);
    m710JarMdl = data ? Hu3DModelCreate(data) : -1;
    if (m710JarMdl >= 0) {
        Hu3DModelAttrSet(m710JarMdl, HU3D_MOTATTR_PAUSE | HU3D_ATTR_DISPOFF);
        Hu3DModelRotSet(m710JarMdl, -90.0f, 0.0f, 0.0f);
    }
    m710Score = MgScoreCreate(12189722, -1, 1);
    MgScoreDigitNumSet(m710Score, 2);
    MgScorePosSet(m710Score, 292.0f, 420.0f);
    MgScoreColorSet(m710Score, 255, 60, 40);
    MgScoreDispOff(m710Score);
    m710ComT = 60;
}

/* m710_f1_EBC, once a frame */
void m710_BowserMain(u32 s5, u32 s6)
{
    s32 i, mode, stun = 0, jars = 0;

    if (!m710BowserOn()) {
        return;
    }
    m710S6 = s6;
    if (!m710Made) {
        for (i = 0; i < 4; i++) {
            if (S32AT(PLAYER(s6, i), 144) == 0) {
                return; /* the players come first */
            }
        }
        m710Made = 1;
        m710Create(s5);
    }
    if (bb.mdl < 0) {
        return;
    }
    mode = MgSeqModeGet();
    if (mode == 5) {
        m710Play();
        if (m710Jar) {
            MgScoreDispOn(m710Score);
        }
        else {
            MgScoreDispOff(m710Score);
        }
        for (i = 0; i < 4; i++) {
            jars |= m710NoJar[i] ? 0 : 1 << i;
        }
        stun = S32AT(BEES(s6), 16);
        BowserModeLiveInfo(0, m710Jar ? m710Honey : 255);
        BowserModeLiveInfo(1, m710Best());
        BowserModeLiveInfo(2, jars);
        BowserModeLiveInfo(3, (bb.step == BBS_STUN ? 1 : 0) | (stun == 3 || stun == 4 ? 2 : 0) | (stun == 2 ? 4 : 0));
        if (++m710LogT >= 120) {
            m710LogT = 0;
            OSReport("m710 bowser: pos %d %d step %d jar %d honey %d jars %x bees %d\n", (s32)bb.pos.x, (s32)bb.pos.z, bb.step,
                m710Jar, m710Honey, jars, stun);
        }
    }
    else if (mode == 7 && MgSeqFrameNoGet() >= 60 && !m710Over) {
        /* MP7 lines the heroes up in front: he stands behind them */
        m710Over = 1;
        MgScoreDispOff(m710Score);
        bb.pos.x = 0.0f;
        bb.pos.z = -330.0f;
        bb.rot = 0.0f;
        bbMotSet((m710Jar && m710Honey > m710Best()) ? BBM_LAUGH : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    bbPut();
    if (m710JarMdl >= 0) {
        if (m710Jar) {
            m710JarFill(m710JarMdl, m710Honey);
            Hu3DModelAttrReset(m710JarMdl, HU3D_ATTR_DISPOFF);
            Hu3DModelPosSet(m710JarMdl, bb.pos.x, bb.pos.y + (bb.step == BBS_OFF ? 110.0f : 255.0f) * M710_SCALE, bb.pos.z);
        }
        else {
            Hu3DModelAttrSet(m710JarMdl, HU3D_ATTR_DISPOFF);
        }
    }
}

#ifdef __cplusplus
}
#endif
