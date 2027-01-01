#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Spinner Cell (m724), Bowser at the controls, four heroes in the cell.
 *
 * As in MP7 the player at the controls steers both spinners: left stick the spiked one (touch = out), right stick the
 * other one (touch = knocked down). Kyle's two powers, 3 seconds each, 8 seconds until the next:
 *  - L: the spiked spinner stands in fire, half as wide again as the spinner. The fire drawn is the fire that hits;
 *  - R: the other spinner is electric, whoever it hits stays down for longer.
 * Bowser wins when all four are out. With no controller synced to the app MP7's own computer player steers.
 *
 * MP7's solo player (group 0) is one of the heroes: a fourth team object is made for him, and Bowser stands at the
 * controls in his place (his controller is swapped into the solo's port while MP7 reads it, bowser_seat.h).
 *
 * Read from the recompiled code (m724_recomp.c), s6 = its work: +20 the solo's object (+34 character, +36 model, +38
 *  +40 the controls, +124 computer, +132 how good), +24 +28 +32 the team's three objects (+28 MGPLAYER, +32 seat, +36
 *  1..3, +48 out, +56 place, +100 hit this frame: 0x100 the spikes, 0x200 the other one), +36 the spiked spinner and
 *  +40 the other one (+44 place).
 * Hooks in m724_recomp.c: 70C (the fourth object), 7CD4 and 87E8 (Bowser's model), 8410 (his controller), ABD4 (who
 * touches whom), C200 (how hard), E9C (out, survivors, winner). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

/* tuning (Kyle can change these after playtesting) */
#define POWER_ON 180
#define POWER_REST 480
#define FIRE_REACH 225.0f /* the spiked spinner is 150 */

extern u8 m724_GwPlayer7[];

static s32 m724State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m724S6;
static u32 m724Four;     /* the fourth team object */
static s32 m724Power[2]; /* fire, electric: > 0 frames on, < 0 frames until the next */
static s32 m724T;

s32 m724_BowserOn(void)
{
    if (m724State == 0) {
        m724State = BowserModeMp7Take(724) ? 1 : -1;
        if (m724State > 0) {
            bsInit();
        }
    }
    return m724State > 0;
}

static u32 m724Hero(s32 i)
{
    return i == 3 ? m724Four : U32AT(m724S6, 24 + i * 4);
}

static void m724Draw(HU3DMODEL *model, Mtx mtx)
{
    u32 fire = m724S6 ? U32AT(m724S6, 36) : 0;

    if (fire && m724Power[0] > 0) {
        f32 x = F32AT(fire, 44), y = F32AT(fire, 48), z = F32AT(fire, 52);

        bdBegin(mtx, 1);
        bdColor(255, 70, 10, 110);
        bdDisc(x, y + 4.0f, z, FIRE_REACH, 0.0f);
        bdColor(255, 160, 30, 200);
        bdRing(x, y + 6.0f, z, FIRE_REACH - 12.0f, FIRE_REACH);
        bdFlames(x, y + 4.0f, z, FIRE_REACH, 170.0f, m724T);
    }
}

/* 7CD4: the model at the controls */
s32 m724_BowserModel(void)
{
    bbCreate(0.75f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bbBoltCreate();
    bdCreate(m724Draw, 2, 1);
    return bb.mdl;
}

/* 70C, for every seat: TRUE = make a team object for this one too */
s32 m724_BowserFourth(s32 seat)
{
    return m724_BowserOn() && seat == bs.seat && m724Four == 0;
}

s32 m724_BowserFourthCom(void)
{
    return bs.com;
}

void m724_BowserFourthSet(u32 s6, u32 obj)
{
    HuVecF pos;
    u32 solo = U32AT(s6, 20);

    m724Four = obj;
    m724S6 = s6;
    if (obj == 0) {
        return;
    }
    S16AT(obj, 242) = GWPlayerCfg[bs.seat].diff;
    pos.x = 0.0f;
    pos.y = F32AT(obj, 60);
    pos.z = 220.0f;
    MgActorPosSet((PpcEraPlayerToNative(U32AT(obj, 28)))->actor, &pos);
    F32AT(obj, 56) = F32AT(obj, 68) = pos.x;
    F32AT(obj, 64) = F32AT(obj, 76) = pos.z;
    if (solo) {
        U8AT(solo, 124) = bb.com ? 1 : 0;
        S16AT(solo, 132) = 2;
    }
    OSReport("m724 bowser: hero %d is the fourth\n", bs.seat);
}

/* 8410: MP7 reads the controls between these two */
void m724_BowserPad(s32 in)
{
    if (m724_BowserOn()) {
        if (in) {
            bsPadIn();
        }
        else {
            bsPadOut();
        }
    }
}

/* ABD4: one object touches another; -1 = MP7's own code decides, else its answer */
s32 m724_BowserTouch(u32 self, u32 other)
{
    if (!m724_BowserOn() || m724Four == 0) {
        return -1;
    }
    if (S32AT(self, 4) == S32AT(m724Four, 32)) {
        U8AT(m724Four, 300) = 1;
        if (S32AT(other, 8) == 5) {
            U16AT(m724Four, 100) |= 0x100;
        }
        else if (S32AT(other, 8) == 6) {
            U16AT(m724Four, 100) |= 0x200;
        }
        return 1;
    }
    if (S32AT(other, 8) == 0 && S32AT(other, 4) == S32AT(m724Four, 32)) {
        return 1;
    }
    return -1;
}

/* C200: how hard the other spinner knocks */
s32 m724_BowserKnock(s32 kind)
{
    return m724_BowserOn() && m724Power[1] > 0 ? MGPLAYER_STUN_KNOCKBACK : kind;
}

s32 m724_BowserFourIn(void)
{
    return m724_BowserOn() && m724Four && U8AT(m724Four, 48) == 0;
}

/* the computer uses a power when a hero is near the spinner */
static s32 m724ComPower(s32 n)
{
    u32 spin = U32AT(m724S6, 36 + n * 4), hero;
    s32 i;

    for (i = 0; i < 4; i++) {
        hero = m724Hero(i);
        if (hero && U8AT(hero, 48) == 0 && bbDist(F32AT(hero, 56) - F32AT(spin, 44), F32AT(hero, 64) - F32AT(spin, 52)) < 330.0f) {
            return frandmod(20) == 0;
        }
    }
    return 0;
}

/* E9C, every frame */
void m724_BowserMain(u32 s6)
{
    s32 i, alive = 0, out = 0, mode = MgSeqModeGet();
    u32 fire, elec, hero;

    if (!m724_BowserOn()) {
        return;
    }
    m724S6 = s6;
    m724T++;
    bsPadRead();
    bb.bolts = 0;
    fire = U32AT(s6, 36);
    elec = U32AT(s6, 40);
    if (mode == 8 && m724T > 0) {
        for (i = 0; i < 4; i++) {
            hero = m724Hero(i);
            alive |= hero && U8AT(hero, 48) == 0;
        }
        bbMotSet(alive ? BBM_HIT : BBM_LAUGH, alive ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        m724T = -100000;
    }
    if (mode != 5 || !fire || !elec) {
        m724Power[0] = m724Power[1] = 0;
        return;
    }
    for (i = 0; i < 2; i++) {
        s32 want = i ? (bs.btn & (0x2000 | PAD_TRIGGER_R)) : (bs.btn & (0x4000 | PAD_TRIGGER_L));

        if (bb.com) {
            want = m724T > 180 && m724ComPower(i);
        }
        if (m724Power[i] < 0) {
            m724Power[i]++;
        }
        else if (m724Power[i] > 0) {
            if (--m724Power[i] == 0) {
                m724Power[i] = -POWER_REST;
            }
        }
        else if (want) {
            m724Power[i] = POWER_ON;
            HuAudFXPlay(i ? 1454 : 1455);
        }
    }
    if (m724Power[1] > 0) {
        bb.bolts = 1;
        bb.pos.x = F32AT(elec, 44);
        bb.pos.y = F32AT(elec, 48);
        bb.pos.z = F32AT(elec, 52);
    }
    for (i = 0; i < 4; i++) {
        hero = m724Hero(i);
        if (hero == 0) {
            continue;
        }
        if (U8AT(hero, 48) != 0) {
            out |= 1 << S32AT(hero, 32);
            continue;
        }
        alive |= 1 << S32AT(hero, 32);
        if (m724Power[0] > 0 && bbDist(F32AT(hero, 56) - F32AT(fire, 44), F32AT(hero, 64) - F32AT(fire, 52)) < FIRE_REACH) {
            U16AT(hero, 100) |= 0x100;
        }
    }
    for (i = 0; i < 2; i++) {
        BowserModeLiveInfo(i, m724Power[i] > 0 ? 100 + (m724Power[i] + 59) / 60 : (59 - m724Power[i]) / 60);
    }
    boOut(out);
    BowserModeLiveInfo(2, alive);
    if (m724T % 120 == 0) {
        OSReport("m724 bowser: in %x, fire %d, electric %d\n", alive, m724Power[0], m724Power[1]);
    }
}

/* E9C, in place of MP7's winner */
s32 m724_BowserResult(void)
{
    s32 i, won = 0;

    if (!m724_BowserOn()) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        won |= m724Hero(i) && U8AT(m724Hero(i), 48) == 0;
    }
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = won ? 10 : 0;
    }
    if (won) {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
    }
    else {
        MgSeqDrawSet();
    }
    OSReport("m724 bowser: %s\n", won ? "the heroes win" : "Bowser wins");
    return 1;
}

#ifdef __cplusplus
}
#endif
