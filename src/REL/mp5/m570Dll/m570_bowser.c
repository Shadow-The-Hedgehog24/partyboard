#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Fight Cards (m570).
 *
 * Bowser plays the lone fighter, all four heroes stand against him. Everything else is Mario Party 5's own game:
 *  - Three seconds to pick a card: A = punch, B = chop, X = kick, the last one counts. Who does not press gets a
 *    random card.
 *  - All cards are shown at once. A hero with Bowser's card is out.
 *  - 5 rounds. He wins when all four are out.
 *
 * Read from the recompiled code (m570_recomp.c), w = the game's memory: w + 0x50 the part of the game, + 0x4E rounds
 *  played, + 0x1B4 the team, + 0x1C0 the lone one, + 0x1C4 everybody. A fighter (84 bytes): +0 number, +2 character,
 *  +4 pad, +6 side, +8 level, +12 1 = computer, +16 where he is, +28 his turn, +40 what he does, +44 his object, +52 his
 *  place (0 = the lone one), +54 his move, +72 1 = out, +76 his card (0-2). The object: [64] his model and his three
 *  cards, [72] ten moves.
 *  In Bowser Mode everybody is on the team's side, and Bowser is a fifth fighter with character -1 (the hook lines keep
 *  him away from the calls for characters). The lists had room for three and four: they moved to w + 0x1D4 and
 *  w + 0x1E4, at the end of the game's memory. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M570_SCALE 0.9f
#define M570_CARD 1.6f       /* how big his card is */
#define M570_HIGH 285.0f     /* and how high it floats */

#define M570_ALL 0x1E4       /* everybody, Bowser is the fifth */

static u32 m570W;
static u32 m570Me;           /* Bowser's fighter */
static s32 m570Card;         /* his card's model + 1, 0 = not shown */
static s32 m570Pop;
static s16 m570Mots[10];

/* a fighter's ten moves with Bowser's own */
static const u8 m570Move[10] = {
    BPM_IDLE, BPM_WALK, BPM_WALK, BPM_LAUGH, BPM_IDLE, BPM_PUNCH, BPM_HIT, BPM_HIT, BPM_LAUGH, BPM_HIT,
};

/* places for five: where they come from, their turn, where they fight, where they stand as winners */
static const f32 m570Place[4][5][3] = {
    { { -320.0f, 0.0f, 50.0f }, { 215.0f, 0.0f, -130.0f }, { 260.0f, 0.0f, -20.0f }, { 300.0f, 0.0f, 90.0f },
        { 340.0f, 0.0f, 200.0f } },
    { { 0.0f, 90.0f, 0.0f }, { 0.0f, -90.0f, 0.0f }, { 0.0f, -90.0f, 0.0f }, { 0.0f, -90.0f, 0.0f },
        { 0.0f, -90.0f, 0.0f } },
    { { -230.0f, 0.0f, 50.0f }, { 145.0f, 0.0f, -130.0f }, { 163.0f, 0.0f, -20.0f }, { 182.0f, 0.0f, 90.0f },
        { 200.0f, 0.0f, 200.0f } },
    { { 0.0f, 0.0f, 250.0f }, { -225.0f, 0.0f, 300.0f }, { -75.0f, 0.0f, 300.0f }, { 75.0f, 0.0f, 300.0f },
        { 225.0f, 0.0f, 300.0f } },
};

s32 m570_BowserOn(void)
{
    return bpOn(570);
}

u32 m570_BowserPlace(s32 no, u32 tbl)
{
    { static u32 s_[4]; return bpOn(570) ? PpcSyncF32Array(&s_[no & 3], &m570Place[no][0][0], sizeof(m570Place[0]) / sizeof(float)) : tbl; }
}

/* the fifth fighter; 0 = one of the players */
s32 m570_BowserPlayer(u32 w, u32 p, s32 no)
{
    if (!bpOn(570) || no != 4) {
        return 0;
    }
    m570W = w;
    m570Me = p;
    S16AT(p, 0) = 4;
    S16AT(p, 2) = -1;
    S16AT(p, 4) = 0;
    S16AT(p, 6) = 0;
    S16AT(p, 8) = 0;
    S32AT(p, 12) = 0;
    return 1;
}

/* the heroes are one team, whatever the board said */
void m570_BowserSide(u32 p)
{
    if (bpOn(570) && p != m570Me) {
        S16AT(p, 6) = 1;
    }
}

static void m570Nothing(HU3DMODEL *model, Mtx mtx)
{
}

/* his model instead of a character's; mot = the object's list of moves */
u32 m570_BowserModel(u32 obj, u32 mot)
{
    s32 i;
    u32 first = U32AT(m570W, M570_ALL);

    pbCreate(M570_SCALE, 0, 1);
    for (i = 0; i < 10; i++) {
        m570Mots[i] = pb.mot[m570Move[i]];
        if (pb.mdl < 0 || m570Mots[i] < 0) {
            m570Mots[i] = S16AT(U32AT(U32AT(first, 44), 72), i * 2); /* a real one, nobody plays it for him */
        }
        S16AT(mot, i * 2) = m570Mots[i];
    }
    F32AT(obj, 48) = F32AT(obj, 52) = F32AT(obj, 56) = M570_SCALE;
    if (pb.mdl < 0) {
        return bdCreate(m570Nothing, 5, 1); /* no memory for him: an empty model stands there */
    }
    return pb.mdl;
}

/* CharMotionShiftSet for him: the game asks for one of his ten moves */
void m570_BowserMotion(u32 mot)
{
    s32 i;

    for (i = 0; i < BPM_NUM && pb.mot[i] != (s16)mot; i++) {
    }
    if (pb.mdl < 0 || i == BPM_NUM) {
        return;
    }
    if (i == BPM_IDLE && pb.once > 0) {
        return; /* he shows his card, he stands still by himself after that */
    }
    pb.once = 0;
    if (i == BPM_PUNCH) {
        pbAct(BPM_PUNCH, 44, 0.0f, 1.5f);
    }
    else if (i == BPM_HIT) {
        if (pb.now != BPM_HIT) {
            pbMotSet(BPM_HIT, 0, 0.0f, 1.0f);
        }
    }
    else {
        pbMotSet(i, 1, 0.0f, i == BPM_WALK ? 1.4f : 1.0f);
    }
}

/* he picks his card; 0 = another fighter */
s32 m570_BowserPick(u32 p)
{
    s32 i;

    if (!bpOn(570) || p != m570Me) {
        return 0;
    }
    /* the computer keeps the random card the game gave him */
    for (i = 0; i < 3; i++) {
        if (bp.down & (i == 0 ? PAD_BUTTON_A : (i == 1 ? PAD_BUTTON_B : PAD_BUTTON_X))) {
            S16AT(p, 76) = i;
            break;
        }
    }
    return 1;
}

/* his card goes up over his head; 0 = another fighter */
s32 m570_BowserCard(u32 p)
{
    s16 mdl;

    if (!bpOn(570) || p != m570Me) {
        return 0;
    }
    if (m570Card == 0) {
        mdl = S16AT(U32AT(U32AT(p, 44), 64), (S16AT(p, 76) + 1) * 2);
        m570Card = mdl + 1;
        m570Pop = 10;
        Hu3DModelLayerSet(mdl, 3);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    }
    return 1;
}

/* and away again */
void m570_BowserCardOff(void)
{
    if (m570Card != 0) {
        Hu3DModelAttrSet(m570Card - 1, HU3D_ATTR_DISPOFF);
        m570Card = 0;
    }
}

/* once a frame, before his fighter moves */
void m570_BowserFrame(u32 p)
{
    s32 i, on = 0;
    f32 k;

    if (!bpOn(570) || p != m570Me || m570W == 0) {
        return;
    }
    bpPad();
    for (i = 0; i < 4; i++) {
        if (S32AT(U32AT(m570W, M570_ALL + i * 4), 72) == 0) {
            on |= 1 << i;
        }
        else {
            BowserModeHeroOut(i);
        }
    }
    pb.pos.x = F32AT(p, 16);
    pb.pos.y = F32AT(p, 20);
    pb.pos.z = F32AT(p, 24);
    pb.rot = F32AT(p, 32);
    pbPut();
    if (m570Card != 0) {
        if (m570Pop > 0) {
            m570Pop--;
        }
        k = M570_CARD * (1.0f - 0.1f * m570Pop);
        if (k < 0.1f) {
            k = 0.1f;
        }
        Hu3DModelScaleSet(m570Card - 1, k, k, k);
        Hu3DModelPosSet(m570Card - 1, pb.pos.x, pb.pos.y + M570_HIGH, pb.pos.z);
    }
    BowserModeLiveInfo(0, on);
    BowserModeLiveInfo(1, S16AT(m570W, 0x4E));
}

#ifdef __cplusplus
}
#endif
