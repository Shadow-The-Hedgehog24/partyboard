#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Verbal Assault (m665).
 *
 * Bowser sits in the cockpit of the craft, the fourth hero gets a walker too:
 *  - A flamethrower, B missiles, X bombs, Y lasers, L a Bullet Bill that follows, R rolling Goombas: the attacks of
 *    Mario Party 6's shouted words. He raises his fist first, as the shout was, and one attack follows the other.
 *  - The street, the 3 hits a walker takes and the 5 minutes are Mario Party 6's own. The craft takes more hits.
 *  - He wins when all four walkers are down. When the time runs out, the heroes that still stand win.
 *
 * Read from the recompiled code (m665_recomp.c), w = the game's memory: the players (144 bytes each: +0 model, +16
 *  walker or craft, +78 hits the craft took (300 = down), +80 hits a walker took, +82 waits, +84 what the attack does,
 *  +88 which attack, +96 a walker: 1 = drives, 2 and 3 = was hit, 5 and 6 = down, +130 player, +132 number in the team,
 *  +134 character, +136 team, +138 controller, +140 the computer's level or -1). They moved from 0x10 to 0xED0, where
 *  there is room for a fifth: Bowser. 0x250 = who flies the craft, then the four walkers' players (the fourth
 *  number's place was the day or night flag, which moved to 0x11B0), + 10 how it ended. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/sprite.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

/* tuning (Kyle can change these after playtesting) */
#define M665_SCALE 0.75f     /* in the cockpit; a hero is 1.2 there */
#define M665_ARMOR 4         /* one of so many hits does nothing: 300 hits become 400 */
#define M665_SHOUT 40        /* frames from the button to the attack (the shout) */
#define M665_COM 2           /* how well the computer attacks, 0 to 3 */

#define M665_P(i) (m665Work + 0xED0 + (i) * 144)
#define M665_BOWSER 4


static u32 m665Work;
static s32 m665Shout;
static s32 m665Hits;
static s32 m665Word;
static s32 m665Wait;

s32 m665_BowserOn(void)
{
    return bpOn(665);
}

/* the setup, after the four heroes and before the craft: s6 = the game's memory */
void m665_BowserMake(u32 w)
{
    u32 p;

    if (!bpOn(665)) {
        return;
    }
    m665Work = w;
    p = M665_P(M665_BOWSER);
    memset(PpcMemPtr(p, 144u), 0, 144u);
    pbCreate(M665_SCALE, 0, 1);
    S16AT(p, 0) = pb.mdl >= 0 ? pb.mdl : pbEmpty();
    S16AT(p, 130) = M665_BOWSER;
    S16AT(p, 134) = -1;
    S16AT(p, 138) = 0;
    S16AT(p, 140) = M665_COM;
    S32AT(p, 92) = -1;
    S16AT(w, 0x250) = M665_BOWSER;
}

/* before the game makes its players: all four heroes are one team */
void m665_BowserSide(void)
{
    s32 i;

    if (!bpOn(665)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* after the walkers and the score boxes: four side by side */
void m665_BowserWalkers(void)
{
    s32 i, mdl;
    u32 p;

    if (!bpOn(665)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        p = M665_P(S16AT(m665Work, 0x252 + i * 2));
        mdl = S16AT(p, 16);
        Hu3DModelPosSet(mdl, -600.0f + i * 400.0f, Hu3DData[mdl].pos.y, Hu3DData[mdl].pos.z);
        MgScoreBoxPosSet(S16AT(p, 88), 78.0f + i * 140.0f, 420.0f);
        HuSprGrpPosSet(S16AT(p, 90), 78.0f + i * 140.0f, 420.0f);
    }
}

/* the winners' picture: four heroes in the middle */
void m665_BowserPicture(void)
{
    s32 i, mdl;

    if (!bpOn(665)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        mdl = S16AT(M665_P(S16AT(m665Work, 0x252 + i * 2)), 0);
        Hu3DModelPosSet(mdl, Hu3DData[mdl].pos.x - 120.0f, Hu3DData[mdl].pos.y, Hu3DData[mdl].pos.z);
    }
}

/* the time ran out: does this hero still stand? */
s32 m665_BowserStands(s32 no)
{
    return bpOn(665) && S16AT(M665_P(no), 96) < 5;
}

/* the number in the team, for the tables that only have three */
s32 m665_BowserTeam(s32 no)
{
    return no > 2 ? 2 : no;
}

/* a hit on the craft */
s32 m665_BowserArmor(s32 hits)
{
    if (!bpOn(665)) {
        return hits;
    }
    m665Hits++;
    return m665Hits % M665_ARMOR == 0 ? 0 : hits;
}

/* a move of the game's for a player. 1 = it was Bowser, who has his own moves */
s32 m665_BowserMove(s32 no, s32 mot)
{
    if (no != M665_BOWSER || !bpOn(665)) {
        return 0;
    }
    switch (mot) {
        case 2:
            m665Shout = 0;
            pbMotSet(BPM_PUNCH, 0, 0.0f, 1.0f);
            break;
        case 4:
            pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
            break;
        case 3:
        case 5:
        case 6:
            pbMotSet(BPM_HIT, 0, 0.0f, 1.0f);
            break;
        default:
            pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
            break;
    }
    return 1;
}

/* how long his shout lasts and how far it is */
f32 m665_BowserShoutMax(void)
{
    return M665_SHOUT;
}

f32 m665_BowserShout(void)
{
    return m665Shout;
}

/* every frame of the game: the attack he calls for, in the numbers of Mario Party 6's words. word = what the
 * computer has chosen */
u32 m665_BowserWord(u32 word)
{
    s32 i, alive = 0, hits = 0, life;
    u32 p;

    if (!bpOn(665)) {
        return word;
    }
    bpPad();
    p = M665_P(M665_BOWSER);
    m665Shout++;
    S16AT(p, 140) = bp.com ? M665_COM : -1;
    for (i = 0; i < 4; i++) {
        life = S16AT(M665_P(i), 96);
        if (life < 5) {
            alive |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
        hits |= (S16AT(M665_P(i), 80) > 2 || life >= 5 ? 3 : S16AT(M665_P(i), 80)) << (i * 2);
    }
    life = 100 - S16AT(p, 78) / 3;
    BowserModeLiveInfo(0, alive);
    BowserModeLiveInfo(1, life < 0 ? 0 : life);
    BowserModeLiveInfo(2, S16AT(p, 84) != 0 ? S16AT(p, 88) : 0);
    BowserModeLiveInfo(3, hits);
    if (bp.com) {
        return word;
    }
    /* pressed a little early counts too */
    if (bp.down & PAD_BUTTON_A) {
        m665Word = 0x100;
    }
    else if (bp.down & PAD_BUTTON_B) {
        m665Word = 0x200;
    }
    else if (bp.down & PAD_BUTTON_X) {
        m665Word = 0x400;
    }
    else if (bp.down & PAD_BUTTON_Y) {
        m665Word = 0x800;
    }
    else if (bp.down & PAD_TRIGGER_L) {
        m665Word = 1;
    }
    else if (bp.down & PAD_TRIGGER_R) {
        m665Word = 0x4000;
    }
    if (bp.down & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_TRIGGER_L | PAD_TRIGGER_R)) {
        m665Wait = 15;
    }
    if (m665Wait > 0) {
        m665Wait--;
        if (S16AT(p, 84) == 0 && S16AT(p, 82) == 0) {
            m665Wait = 0;
            return m665Word;
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
