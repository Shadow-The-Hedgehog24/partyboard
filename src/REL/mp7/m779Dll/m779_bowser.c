#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Hammer Spammer (m779), an 8-player game of MP7.
 *
 * The four heroes dodge the hammers on the round floor as in Mario Party 7. Kyle's design: Bowser and three Koopa
 * Kids stand on the clouds in place of the four Hammer Bros.
 *  - Bowser's cloud slides along the far side (stick). A throws a hammer straight ahead: the longer A is held, the
 *    farther it flies. A ring on the floor shows the spot;
 *  - B calls a giant hammer over the hero nearest to that ring. It takes a second to come and ten to be ready again;
 *  - the Koopa Kids throw by themselves, as the Hammer Bros do;
 *  - a hero who still stands when the time is up wins, Bowser wins when all four are out.
 * With no controller synced to the app the computer plays Bowser as MP7 plays a Hammer Bro.
 *
 * Read from the recompiled code (m779_recomp.c), s6 = m779_s6:
 *  a Bro (4B4C, his frame 5380): +36 model, +42 cloud model, +48 number (0 1 the near corners, 2 3 the far ones),
 *   +64 his place, +76 where he is now, +92 turn, +116 step of his throw;
 *  a hammer (2720): +24 x y z, +36 speed, falls 0.27241 a frame faster;  s6 +0x4E4 what the game does (2 = play);
 *  a player: +8 x y z, +32 seat, +104 model, +106 out, +107 lies still, +108 winner, +148 moves.
 * Hooks in m779_recomp.c: m779_BowserSpot (4B4C), m779_BowserBro (5380), m779_BowserHammer (2720), m779_BowserGiant
 * (43B4, the four Bros' common work), m779_BowserPlayer (C03C, a player's frame), m779_BowserGhost (C094, his model),
 * m779_BowserOver (2238), m779_BowserEnd (2174).
 * The board gives the heroes the seats 0, 2, 4, 6 of Mp7PlayerConf8; Bowser has 1, the Koopa Kids 3, 5 and 7. Their
 * own bodies are used on the clouds, Bowser has the big one (bowser_body.h). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "mp7/mp7deluxe.h"

/* tuning (Kyle can change these after playtesting) */
#define M779_WAIT 48         /* between two throws */
#define M779_GIANT 600       /* the giant hammer is ready again after this */
#define M779_NEAR 230.0f     /* how far a hammer flies: tapped, and held as long as it counts */
#define M779_FAR 1330.0f
#define M779_HOLD 70.0f
#define M779_BACK -700.0f    /* Bowser's line */
#define M779_SIDE 540.0f
#define M779_SLIDE 9.0f
#define M779_FEET -62.0f     /* the villains' feet on the clouds */

static s32 m779State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m779Made;
static s32 m779Wait, m779Hold, m779GiantT, m779Charge;
static s32 m779Pend;   /* a hammer of Bowser's is being made */
static s32 m779Left;   /* heroes left, a mask */
static f32 m779Range;
static f32 m779From[3], m779Drop[3];
static u32 m779Bro[4];
static u32 m779Hero[4];
static s32 m779KidStep[3];
static s32 m779LogT;

static s32 m779BowserOn(void)
{
    if (m779State == 0) {
        m779State = BowserModeMp7Take(779) ? 1 : -1;
        m779Left = 0xF;
    }
    return m779State > 0;
}

static void m779Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 x, z, r;

    if (m779Range <= 0.0f || m779Bro[3] == 0) {
        return;
    }
    x = F32AT(m779Bro[3], 64);
    z = M779_BACK + m779Range;
    r = m779Wait > 0 ? 26.0f : 44.0f;
    bdBegin(mtx, 0);
    if (m779Hold > 0) {
        bdColor(255, 70, 20, 230);
    }
    else {
        bdColor(255, 200, 40, m779Wait > 0 ? 90 : 170);
    }
    bdRing(x, 3.0f, z, r, r + 9.0f);
    if (m779Charge > 0) {
        bdColor(255, 40, 20, 150);
        bdRing(m779Drop[0], 3.0f, m779Drop[2], 60.0f, 90.0f);
    }
}

/* a Bro's place, when he is made */
void m779_BowserSpot(u32 bro)
{
    s32 no = S32AT(bro, 48);

    if (!m779BowserOn()) {
        return;
    }
    m779Bro[no] = bro;
    if (no == 3) {
        F32AT(bro, 64) = 0.0f;
        F32AT(bro, 72) = M779_BACK;
    }
    else if (no == 2) {
        F32AT(bro, 64) = -800.0f; /* the third Koopa Kid leaves the far side to Bowser */
        F32AT(bro, 72) = -60.0f;
    }
}

static void m779Status(s32 play)
{
    if (!play) {
        return;
    }
    BowserModeLiveInfo(0, (s32)((m779Range - M779_NEAR) * 100.0f / (M779_FAR - M779_NEAR)));
    BowserModeLiveInfo(1, (m779GiantT + 59) / 60);
    BowserModeLiveInfo(2, m779Left);
    BowserModeLiveInfo(3, (m779Wait > 0 ? 1 : 0) | (m779Charge > 0 ? 2 : 0));
    if (++m779LogT >= 120) {
        m779LogT = 0;
        OSReport("m779 bowser: x %d range %d giant %d heroes %x\n", (s32)F32AT(m779Bro[3], 64), (s32)m779Range, m779GiantT,
            m779Left);
    }
}

/* the start of a Bro's frame. 0 = MP7 plays him, 1 = done, else the place (x y z) of a new hammer, thrown straight
 * ahead (m779_BowserHammer gives it its speed) */
u32 m779_BowserBro(u32 s6, u32 bro)
{
    s32 no = S32AT(bro, 48);
    s32 play = S32AT(s6, 0x4E4) == 2;
    f32 x;

    if (!m779BowserOn()) {
        return 0;
    }
    Hu3DModelAttrSet(S16AT(bro, 36), HU3D_ATTR_DISPOFF);
    if (no != 3) {
        return 0;
    }
    if (!m779Made) {
        m779Made = 1;
        bbCreate(1.0f, 0.0f, 0);
        bbStepSet(BBS_OFF);
        bdCreate(m779Draw, 6, 1);
        m779GiantT = 180;
    }
    bb.pos.x = F32AT(bro, 76);
    bb.pos.y = F32AT(bro, 80) + M779_FEET;
    bb.pos.z = F32AT(bro, 84);
    bb.rot = F32AT(bro, 92);
    bbPut();
    if (bb.motNow == BBM_PUNCH && Hu3DMotionTimeGet(bb.mdl) > 50.0f) {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    if (bb.com) {
        if (play && S32AT(bro, 116) == 1 && bb.motNow != BBM_PUNCH) {
            bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 6.0f, 1.4f);
        }
        m779Status(play);
        return 0;
    }
    if (!play) {
        return 0;
    }
    bbPadRead();
    F32AT(bro, 92) = 0.0f;
    F32AT(bro, 100) = 0.0f;
    if (m779Hold == 0) {
        x = F32AT(bro, 64) + bb.sx * M779_SLIDE;
    }
    else {
        x = F32AT(bro, 64) + bb.sx * M779_SLIDE * 0.5f;
    }
    F32AT(bro, 64) = x > M779_SIDE ? M779_SIDE : (x < -M779_SIDE ? -M779_SIDE : x);
    if (m779GiantT > 0) {
        m779GiantT--;
    }
    if (m779Wait > 0) {
        m779Wait--;
    }
    if (m779Wait == 0 && m779Hold == 0 && (bb.btn & PAD_BUTTON_A)) {
        m779Hold = 1;
        m779Range = M779_NEAR;
    }
    else if (m779Hold > 0) {
        if (bowserPadBtn & PAD_BUTTON_A) {
            if (m779Hold < (s32)M779_HOLD) {
                m779Hold++;
            }
            m779Range = M779_NEAR + (M779_FAR - M779_NEAR) * (m779Hold - 1) / (M779_HOLD - 1.0f);
        }
        else {
            m779Hold = 0;
            m779Wait = M779_WAIT;
            m779Pend = 1;
            bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 18.0f, 1.8f);
            m779From[0] = F32AT(bro, 76);
            m779From[1] = F32AT(bro, 80) + 150.0f;
            m779From[2] = F32AT(bro, 84) + 40.0f;
            m779Status(play);
            { static u32 s_; return PpcSyncF32Array(&s_, m779From, 3u); }
        }
    }
    else if (m779Range <= 0.0f) {
        m779Range = M779_NEAR;
    }
    m779Status(play);
    return 1;
}

/* a new hammer: Bowser's flies to the ring */
void m779_BowserHammer(u32 hammer)
{
    f32 up, t, h;

    if (!m779Pend) {
        return;
    }
    m779Pend = 0;
    h = F32AT(hammer, 28);
    up = 7.0f + m779Range * 0.006f;
    t = (up + (f32)sqrtf(up * up + 2.0f * 0.27241f * h)) / 0.27241f;
    F32AT(hammer, 36) = 0.0f;
    F32AT(hammer, 40) = up;
    F32AT(hammer, 44) = (M779_BACK + m779Range - F32AT(hammer, 32)) / t;
}

/* the common work of the four. The computer lets them fly off and drop two giant hammers now and then, as in MP7;
 * Bowser's player calls his own: the place it falls on, 0 = none this frame */
u32 m779_BowserGiant(u32 s6, u32 work)
{
    s32 i, best = -1;
    f32 d, dist = 1.0e9f, x, z;

    if (!m779BowserOn() || bb.com || !m779Made || S32AT(s6, 0x4E4) != 2) {
        return 0;
    }
    U32AT(work, 24) = 0; /* their own never comes */
    if (m779Charge > 0) {
        if (--m779Charge == 0) {
            { static u32 s_; return PpcSyncF32Array(&s_, m779Drop, 3u); }
        }
        return 0;
    }
    if (m779GiantT > 0 || !(bb.btn & PAD_BUTTON_B)) {
        return 0;
    }
    x = F32AT(m779Bro[3], 64);
    z = M779_BACK + m779Range;
    for (i = 0; i < 4; i++) {
        if (m779Hero[i] && (m779Left & (1 << i))) {
            d = bbDist(F32AT(m779Hero[i], 8) - x, F32AT(m779Hero[i], 16) - z);
            if (d < dist) {
                dist = d;
                best = i;
            }
        }
    }
    if (best >= 0) {
        x = F32AT(m779Hero[best], 8);
        z = F32AT(m779Hero[best], 16);
    }
    m779Drop[0] = x;
    m779Drop[1] = 0.0f;
    m779Drop[2] = z;
    m779GiantT = M779_GIANT;
    m779Charge = 60;
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 0.0f, 1.5f);
    OSReport("m779 bowser: giant hammer on hero %d\n", best);
    return 0;
}

/* the start of a player's frame: TRUE = one of the villains, he doesn't play here */
s32 m779_BowserPlayer(u32 player)
{
    s32 seat = S32AT(player, 32);

    if (!m779BowserOn()) {
        return 0;
    }
    if (!(seat & 1)) {
        m779Hero[seat >> 1] = player;
        if (U8AT(player, 106)) {
            m779Left &= ~(1 << (seat >> 1));
            boOut(1 << (seat >> 1));
        }
        return 0;
    }
    U8AT(player, 106) = 1;
    U8AT(player, 107) = 1;
    F32AT(player, 8) = 0.0f;
    F32AT(player, 12) = -4000.0f;
    F32AT(player, 16) = 0.0f;
    return 1;
}

/* a player's model is put where he is: TRUE = done here (Bowser's is not shown, the Kids' are on the clouds) */
s32 m779_BowserGhost(u32 player)
{
    s32 seat = S32AT(player, 32);
    s16 mdl = S16AT(player, 104);
    s32 kid;
    u32 mot;
    u32 bro;

    if (!m779BowserOn() || !(seat & 1)) {
        return 0;
    }
    kid = (seat >> 1) - 1;
    if (kid < 0 || m779Bro[kid] == 0) {
        Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
        return 1;
    }
    bro = m779Bro[kid];
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelPosSet(mdl, F32AT(bro, 76), F32AT(bro, 80) + M779_FEET, F32AT(bro, 84));
    Hu3DModelRotSet(mdl, 0.0f, F32AT(bro, 92), 0.0f);
    mot = U32AT(player, 148 + 8);
    if (mot) {
        /* his arms go up while he throws */
        s32 step = S32AT(bro, 116) == 1 || S32AT(bro, 116) == 2;

        if (step != m779KidStep[kid]) {
            m779KidStep[kid] = step;
            Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
            CharMotionShiftSet((s16)S32AT(player, 36), S16AT(mot, (step ? 4 : 0) * 2), 0.0f, 6.0f, step ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP);
        }
    }
    return 1;
}

/* MP7's "one team left" (2238): over when no hero is left */
s32 m779_BowserOver(s32 over)
{
    if (!m779BowserOn()) {
        return over;
    }
    return m779Left == 0;
}

/* the end, before MP7 looks for the winners: every hero who still stands (its way without teams) */
void m779_BowserEnd(u32 game)
{
    s32 i;

    if (!m779BowserOn()) {
        return;
    }
    U8AT(game, 924) = 1;
    m779Range = 0.0f;
    m779Charge = 0;
    for (i = 0; i < 4; i++) {
        if (m779Hero[i] && !U8AT(m779Hero[i], 106)) {
            Mp7CoinWinAdd(i, 10);
        }
        else {
            m779Left &= ~(1 << i);
        }
    }
    OSReport("m779 bowser: over, heroes %x\n", m779Left);
    bbMotSet(m779Left ? BBM_HIT : BBM_LAUGH, m779Left ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

#ifdef __cplusplus
}
#endif
