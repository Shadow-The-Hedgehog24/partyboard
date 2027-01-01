#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Bumper to Bumper (m781), an 8-player game of MP7.
 *
 * Eight hoverkarts on a round floor without walls, as in Mario Party 7. Kyle's design is a simple four against
 * four: the four heroes against Bowser and three Koopa Kids, with MP7's rules. Bowser's player drives Bowser, the
 * Koopa Kids drive themselves and go for the heroes. The last side on the floor wins, all four of it. When the
 * time runs out the side with more karts left wins, and nobody does with as many on both sides.
 * With no controller synced to the app the computer drives Bowser too.
 *
 * Read from the recompiled code (m781_recomp.c), s6 = m781_s6:
 *  s6 +70 every kart for itself (else pairs), s6 +68 the karts can drive, s6 +104 + 4 i the karts;
 *  a kart: +16 seat, +28 x y z, +212 speed, +236 +240 its stick (x, z, 1 = full), +248 out.
 * Hooks in m781_recomp.c: m781_BowserStick (3828, a kart's frame), m781_BowserFriend (5CA8, "is that one in my
 * team", which the computer's drivers ask), m781_BowserOver / m781_BowserEnd / m781_BowserNames (1CD0).
 * The board gives the heroes the seats 0, 2, 4, 6 of Mp7PlayerConf8; Bowser has 1, the Koopa Kids 3, 5 and 7. */
#include "../m757Dll/bowser_body.h"

#define KART(s6, i) U32AT(s6, 104 + (i) * 4)
#define VILLAIN(i) ((i) & 1)

static s32 m781State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m781Fallen; /* the winners who are not on the floor any more, a mask of seats */
static s32 m781LogT;

static s32 m781BowserOn(void)
{
    if (m781State == 0) {
        m781State = BowserModeMp7Take(781) ? 1 : -1;
        bb.com = !BowserModePadSynced();
    }
    return m781State > 0;
}

/* who is still on the floor, a mask of seats */
static s32 m781Left(u32 s6)
{
    s32 i, left = 0;

    for (i = 0; i < 8; i++) {
        if (KART(s6, i) && !U8AT(KART(s6, i), 248)) {
            left |= 1 << i;
        }
    }
    return left;
}

static s32 m781Count(s32 left, s32 villains)
{
    s32 i, n = 0;

    for (i = 0; i < 8; i++) {
        if ((left & (1 << i)) && VILLAIN(i) == villains) {
            n++;
        }
    }
    return n;
}

/* a kart's stick, after MP7 (or its computer) set it */
void m781_BowserStick(u32 s6, u32 kart)
{
    if (!m781BowserOn() || S32AT(kart, 16) != 1 || bb.com || !U8AT(s6, 68)) {
        return;
    }
    bbPadRead();
    F32AT(kart, 236) = bb.sx;
    F32AT(kart, 240) = bb.sz;
}

/* TRUE / FALSE = same side or not, -1 = MP7's answer */
s32 m781_BowserFriend(u32 a, u32 b)
{
    if (!m781BowserOn()) {
        return -1;
    }
    return VILLAIN(S32AT(a, 16)) == VILLAIN(S32AT(b, 16));
}

/* every frame of play: over when one side is gone */
s32 m781_BowserOver(u32 s6, s32 over)
{
    s32 i, left, out = 0;
    u32 bowser;

    if (!m781BowserOn()) {
        return over;
    }
    U8AT(s6, 70) = 1;
    left = m781Left(s6);
    for (i = 0; i < 4; i++) {
        out |= (KART(s6, i * 2) && !(left & (1 << (i * 2)))) << i; /* the heroes have the even seats */
    }
    bowser = KART(s6, 1);
    boOut(out);
    BowserModeLiveInfo(0, left);
    BowserModeLiveInfo(1, m781Count(left, 0));
    BowserModeLiveInfo(2, m781Count(left, 1));
    BowserModeLiveInfo(3, bowser ? (s32)bbDist(F32AT(bowser, 28), F32AT(bowser, 36)) / 8 : 0);
    if (++m781LogT >= 120) {
        m781LogT = 0;
        OSReport("m781 bowser: left %x\n", left);
    }
    return m781Count(left, 0) == 0 || m781Count(left, 1) == 0;
}

/* the end, before MP7 counts who is left: only the winning side counts */
void m781_BowserEnd(u32 s6)
{
    s32 i, left, heroes, villains, won;

    if (!m781BowserOn()) {
        return;
    }
    left = m781Left(s6);
    heroes = m781Count(left, 0);
    villains = m781Count(left, 1);
    won = heroes == villains ? -1 : (heroes > villains ? 0 : 1);
    OSReport("m781 bowser: over, left %x, %s\n", left, won < 0 ? "nobody wins" : (won ? "the villains win" : "the heroes win"));
    m781Fallen = 0;
    for (i = 0; i < 8; i++) {
        if (KART(s6, i) == 0) {
            continue;
        }
        if (VILLAIN(i) != won) {
            if (left & (1 << i)) {
                U8AT(KART(s6, i), 248) = 1;
                F32AT(KART(s6, i), 32) = -6000.0f;
            }
        }
        else if (!(left & (1 << i)) && won == 0) {
            m781Fallen |= 1 << i;
        }
    }
    if (won == 0) {
        for (i = 0; i < 4; i++) {
            Mp7CoinWinAdd(i, 10);
        }
    }
}

/* seat i belongs to the winners though its kart is gone: its name is called too */
s32 m781_BowserNames(s32 i)
{
    return m781State > 0 && (m781Fallen & (1 << i)) != 0;
}

#ifdef __cplusplus
}
#endif
