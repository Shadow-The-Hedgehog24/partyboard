#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15/16): Wheel of Woe (m729), Bowser on the perch, four heroes on the cog.
 *
 * MP7's calls stay: Bullet Bill (A), Chain Chomp (B), Shy Guy (now Y). Kyle's design for Bowser:
 *  - X = he jumps down on the cog. He has 2 seconds to say with the stick where his fire goes (else it is random): up
 *    means he lands on the near part and breathes toward the top. A shadow shows the spot for 1 second; he breathes
 *    fire for 3 seconds and jumps back in 1. Whoever he lands on, touches or burns is out. The cog stands still from
 *    his landing until he jumps off, and he can't call anything meanwhile. 12 seconds until the next jump;
 *  - the game takes 35 seconds. Bowser wins when all four are out, else all four heroes win. With no controller
 *    synced to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). MP7 makes its records with a character nobody plays in his seat;
 * then the solo's record moves to m729Solo here (never shown) and the seat's own record becomes a team member's.
 *
 * Read from the recompiled code (m729_recomp.c), g = m729_s6 + 16:
 *  a player's record g + 164 + 80 seat: +0 MGPLAYER, +4 seat, +6 character, +8 pad, +12 model, +16 its six moves
 *   (g + 96 + 12 seat), +20 the call, +24 0 plays 1 flies off 2 falls 5 lands, +36 +48 the way out, +60 its gravity,
 *   +72 out, +76 the computer's work (g + 500 + 424 seat: +0 computer, +4 how good, +8 the record);
 *  g + 484 the solo's record, g + 488 + 4 n the team's: the fourth hero's is put at g + 484, so loops over the team
 *   that start at -1 have all four, and code for the solo gets m729Solo (m729_BowserDummy);
 *  g + 2204 the motor (2 = the cog turns), + 2220 the cog's angle, + 2228 its speed; the cog's middle is 0 0 0, its
 *   edge about 480 out; the perch -570 570 0.
 * Hooks in m729_recomp.c: the time (54), m729_BowserSeat and m729_BowserSetup (6B00), m729_BowserMain and
 * m729_BowserStop (2398), m729_BowserDrop (16C), m729_BowserAway (6FE8), m729_BowserCall (735C), m729_BowserFear
 * (7824), m729_BowserResult (B28), the words (18C8), m729_BowserDummy wherever MP7 takes the solo's record, and -1
 * where a loop over the team starts (16C, 8D8, 9D4, B28, DE4, 2398, 7824, A5DC). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"
#include "../m757Dll/bowser_mic.h"
#include "mp7/mp7mic.h"

#define REC(g, i) ((g) + 164 + (i) * 80)
#define MGP(rec) (PpcEraPlayerToNative(U32AT(rec, 0)))

/* tuning (Kyle can change these after playtesting) */
#define PICK 120
#define FALL 60
#define BREATHE 180
#define BACK 60
#define COOL 720
#define LAND_OUT 280.0f  /* how far from the middle he lands */
#define LAND_HIT 135.0f
#define TOUCH 118.0f
#define FIRE_LONG 780.0f
#define FIRE_NEAR 65.0f  /* half as wide as the flames near him ... */
#define FIRE_FAR 145.0f  /* ... and at their end */
#define PERCH_X -570.0f
#define PERCH_Y 570.0f

#define ON_PERCH 0
#define PICKS 1
#define JUMPS 2
#define BREATHES 3
#define GOES 4

static const f32 m729Way[4][2] = { { 0.0f, -1.0f }, { 0.0f, 1.0f }, { -1.0f, 0.0f }, { 1.0f, 0.0f } }; /* where the fire goes */

static s32 m729State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m729G;
static u8 m729Solo[80];
static u8 m729SoloCom[424];
static s16 m729SoloMot[6];
static s32 m729Do;
static s32 m729Time;
static s32 m729Cool;
static s32 m729Fire; /* m729Way */
static s32 m729T;
static f32 m729Rot;
static s16 m729Mot;

extern void m729_BowserWords(void);

s32 m729_BowserOn(void)
{
    if (m729State == 0) {
        m729State = BowserModeMp7Take(729) ? 1 : -1;
        if (m729State > 0) {
            bsInit();
        }
    }
    return m729State > 0;
}

static u32 m729SoloPpc, m729SoloComPpc, m729SoloMotPpc;
u32 m729_BowserDummy(void)
{
    return PpcBufAddr(&m729SoloPpc, sizeof(m729Solo));
}

/* 6B00, before and after MP7 makes the four */
void m729_BowserSeat(s32 on)
{
    if (m729_BowserOn()) {
        bmSeat(on);
    }
}

static void m729Words(s32 pick)
{
    if (!bb.com) {
        HuMCSelWinItemSet(pick ? 0x2D001C : 0x2D000D, 4, 0);
    }
}

static void m729Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 dx = m729Way[m729Fire][0], dz = m729Way[m729Fire][1];
    f32 x = -dx * LAND_OUT, z = -dz * LAND_OUT;
    f32 t, k, w;
    s32 i;

    if (m729Do == JUMPS) {
        bdBegin(mtx, 0);
        t = m729Time / (f32)FALL;
        bdColor(10, 5, 5, 90 + (s32)(120.0f * t));
        bdDisc(x, 4.0f, z, LAND_HIT * (0.35f + 0.65f * t), 0.0f);
        bdColor(255, 40, 20, 200);
        bdRing(x, 5.0f, z, LAND_HIT - 10.0f, LAND_HIT);
        return;
    }
    if (m729Do != BREATHES) {
        return;
    }
    t = (m729Time - 8) / 22.0f;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    bdBegin(mtx, 1);
    for (i = 0; i < 8 && i < t * 8.0f; i++) {
        k = (i + 0.5f) / 8.0f;
        w = FIRE_NEAR + (FIRE_FAR - FIRE_NEAR) * k;
        bdFlames(x + dx * (90.0f + k * (FIRE_LONG - 90.0f)), 3.0f, z + dz * (90.0f + k * (FIRE_LONG - 90.0f)), w,
            90.0f + 60.0f * k, m729T + i * 11);
    }
    for (i = 0; i < 5; i++) {
        k = ((m729T * 5 + i * 24) % 120) / 120.0f;
        bdFireball(mtx, x + dx * (70.0f + 260.0f * k), 160.0f - 110.0f * k, z + dz * (70.0f + 260.0f * k), 20.0f + 36.0f * k, m729T + i);
    }
}

/* 6B00, at its end; param = what MP7 gave MgPlayerCreate for the last hero, mot = its table of moves */
void m729_BowserSetup(u32 g, u32 param, u32 mot)
{
    MGACTOR_PARAM own;
    HuVecF pos;
    MGPLAYER *hero;
    u32 rec, com;
    s32 i, seat;

    if (!m729_BowserOn()) {
        return;
    }
    m729G = g;
    seat = bs.seat;
    rec = REC(g, seat);
    com = g + 500 + seat * 424;
    /* the solo's record goes away with its moves */
    PpcBufAddr(&m729SoloPpc, sizeof(m729Solo));
    PpcBufAddr(&m729SoloComPpc, sizeof(m729SoloCom));
    PpcBufAddr(&m729SoloMotPpc, sizeof(m729SoloMot));
    memcpy(PpcMemPtr(m729SoloPpc, sizeof(m729Solo)), PpcMemPtr(rec, sizeof(m729Solo)), sizeof(m729Solo));
    memcpy(PpcMemPtr(m729SoloComPpc, sizeof(m729SoloCom)), PpcMemPtr(com, sizeof(m729SoloCom)), sizeof(m729SoloCom));
    memcpy(PpcMemPtr(m729SoloMotPpc, sizeof(m729SoloMot)), PpcMemPtr(g + 96u + (uint32_t)seat * 12u, sizeof(m729SoloMot)), sizeof(m729SoloMot));
    U32AT(m729SoloPpc, 16) = m729SoloMotPpc;
    U32AT(m729SoloPpc, 76) = m729SoloComPpc;
    U32AT(m729SoloComPpc, 8) = m729SoloPpc;
    Hu3DModelAttrSet(S16AT(m729SoloPpc, 12), HU3D_ATTR_DISPOFF);
    memset(&own, 0, sizeof(own));
    own.height = F32AT(param, 0); own.radius = F32AT(param, 4); own.param = seat; own.type = S32AT(param, 12); own.attr = U32AT(param, 20); own.correctHookParam = S32AT(param, 24);
    memset(PpcMemPtr(rec, 80u), 0, 80u);
    memset(PpcMemPtr(com, 424u), 0, 424u);
    S16AT(rec, 4) = (s16)seat;
    S16AT(rec, 6) = GWPlayerCfg[seat].character;
    S32AT(rec, 8) = GWPlayerCfg[seat].pad_idx;
    U32AT(rec, 16) = g + 96 + seat * 12;
    U32AT(rec, 76) = com;
    S32AT(com, 0) = GWPlayerCfg[seat].iscom;
    S32AT(com, 4) = GWPlayerCfg[seat].diff;
    U32AT(com, 8) = rec;
    S32AT(com, 36) = 30;
    hero = MgPlayerCreate((s16)seat, &own, 2, 1, 35, 0);
    U32AT(rec, 0) = PpcEraPlayerFromNative(hero);
    S16AT(rec, 12) = hero->actor->mdlId;
    for (i = 0; i < 6; i++) {
        S16AT(g, 96 + seat * 12 + i * 2) = Mp7CharMotionCreate(S16AT(rec, 6), U32AT(mot, i * 4));
    }
    CharMotionDataClose(S16AT(rec, 6));
    pos.x = 0.0f;
    pos.y = 1500.0f;
    pos.z = 200.0f;
    MgActorPosSet(hero->actor, &pos);
    MgActorRotYSet(hero->actor, 0.0f);
    MgPlayerAttrSet(hero, 1);
    F32AT(rec, 60) = hero->actor->gravity;
    hero->actor->gravity = 0.0f;
    U32AT(g, 484) = rec;

    bmPut(0, 0, 0);
    m729_BowserWords();
    bbCreate(0.85f, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bb.pos.x = PERCH_X;
    bb.pos.y = PERCH_Y;
    bb.pos.z = 0.0f;
    bb.rot = 90.0f;
    bbPut();
    Hu3DModelLayerSet(bb.mdl, 2);
    bdCreate(m729Draw, 5, 1);
    m729Cool = 240;
    OSReport("m729 bowser: hero %d is the fourth\n", seat);
}

/* 16C, the heroes come down on the cog: 0 = they are down, 1 = they stand up; t = MP7's timer of 30. MP7 keeps this
 * in tables for three */
void m729_BowserDrop(s32 step, s32 t)
{
    u32 rec, list;
    MGACTOR *actor;

    if (!m729_BowserOn()) {
        return;
    }
    rec = U32AT(m729G, 484);
    actor = MGP(rec)->actor;
    list = U32AT(U32AT(U32AT(rec, 0), 8), 72);
    if (step == 0) {
        m729Rot = actor->rotY;
        m729Mot = S16AT(list, 0);
        S16AT(list, 0) = S16AT(list, 2);
        CharMotionShiftSet(S16AT(rec, 6), S16AT(U32AT(rec, 16), 10), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        return;
    }
    actor->rotY = m729Rot * t / 30.0f;
    if (t == 0) {
        S16AT(list, 0) = m729Mot;
        CharMotionShiftSet(S16AT(rec, 6), S16AT(U32AT(rec, 16), 0), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
}

s32 m729_BowserAway(void)
{
    return m729_BowserOn() && m729Do != ON_PERCH;
}

s32 m729_BowserStop(void)
{
    return m729_BowserOn() && m729Do == BREATHES;
}

/* 735C: he calls something */
void m729_BowserCall(void)
{
    if (m729_BowserOn()) {
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.3f);
    }
}

/* the same way out as from a Bullet Bill (76F4) */
static void m729Out(u32 rec, s32 why)
{
    HuVecF *pos = &MGP(rec)->actor->pos;

    S32AT(rec, 24) = 1;
    S32AT(rec, 28) = 0;
    S32AT(rec, 32) = 0;
    VECAT(rec, 36) = *pos;
    F32AT(rec, 48) = pos->x * 1.5f;
    F32AT(rec, 52) = pos->y;
    F32AT(rec, 56) = 1200.0f;
    S32AT(rec, 72) = 1;
    Mp7HuAudFXPlay(1430);
    OSReport("m729 bowser: seat %d out (%d)\n", S16AT(rec, 4), why);
}

/* along the fire (0 = where he stands) and beside it */
static f32 m729Along(HuVecF *pos, f32 *side)
{
    f32 dx = m729Way[m729Fire][0], dz = m729Way[m729Fire][1];
    f32 x = pos->x + dx * LAND_OUT, z = pos->z + dz * LAND_OUT;

    *side = x * dz - z * dx;
    return x * dx + z * dz;
}

static void m729Hits(u32 g)
{
    s32 i;
    u32 rec;
    HuVecF *pos;
    f32 a, side, wide;

    for (i = 0; i < 4; i++) {
        rec = REC(g, i);
        if (S32AT(rec, 72) || S32AT(rec, 24) != 0) {
            continue;
        }
        pos = &MGP(rec)->actor->pos;
        a = m729Along(pos, &side);
        if (pos->y > 260.0f || pos->y < -60.0f) {
            continue;
        }
        if (bbDist(a, side) < (m729Time < 4 ? LAND_HIT : TOUCH)) {
            m729Out(rec, 1);
            continue;
        }
        wide = FIRE_NEAR + (FIRE_FAR - FIRE_NEAR) * a / FIRE_LONG;
        if (a > 40.0f && a < FIRE_LONG * (m729Time - 8) / 22.0f && a < FIRE_LONG && side < wide && side > -wide && pos->y < 170.0f) {
            m729Out(rec, 2);
        }
    }
}

/* the computer's Bowser: jump at the biggest crowd */
static s32 m729ComPick(u32 g)
{
    s32 i, k, n, best = frandmod(4), most = 0;
    f32 a, side;

    for (k = 0; k < 4; k++) {
        m729Fire = k;
        for (i = n = 0; i < 4; i++) {
            if (S32AT(REC(g, i), 72) == 0) {
                a = m729Along(&MGP(REC(g, i))->actor->pos, &side);
                n += a > 0.0f && side < 130.0f && side > -130.0f;
            }
        }
        if (n > most) {
            most = n;
            best = k;
        }
    }
    return best;
}

static void m729Air(f32 t, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 up)
{
    bb.pos.x = x0 + (x1 - x0) * t;
    bb.pos.y = y0 + (y1 - y0) * t + up * 4.0f * t * (1.0f - t);
    bb.pos.z = z0 + (z1 - z0) * t;
}

/* 2398: every frame of the game and after it */
void m729_BowserMain(u32 g)
{
    s32 i, k, play = MgSeqModeGet() == 5;
    f32 x, z;

    if (!m729_BowserOn()) {
        return;
    }
    m729T++;
    m729Time++;
    bbPadRead();
    if (play) {
        bmPlay();
    }
    else {
        bmPut(0, 0, 0);
    }
    x = -m729Way[m729Fire][0] * LAND_OUT;
    z = -m729Way[m729Fire][1] * LAND_OUT;
    switch (m729Do) {
        case ON_PERCH:
            if (m729Cool > 0) {
                m729Cool--;
            }
            if (bb.motNow == BBM_PUNCH && Hu3DMotionTimeGet(bb.mdl) > 56.0f) {
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
            if (play && m729Cool == 0 && (bb.com ? frandmod(150) == 0 : (bb.btn & PAD_BUTTON_X) != 0)) {
                m729Do = PICKS;
                m729Time = 0;
                m729Words(1);
                bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 30.0f, 0.25f);
                Mp7HuAudFXPlay(1430);
            }
            break;
        case PICKS:
            k = -1;
            if (bb.com) {
                if (m729Time >= 40) {
                    k = m729ComPick(g);
                }
            }
            else if (bb.sz < -0.6f) {
                k = 0;
            }
            else if (bb.sz > 0.6f) {
                k = 1;
            }
            else if (bb.sx < -0.6f) {
                k = 2;
            }
            else if (bb.sx > 0.6f) {
                k = 3;
            }
            else if (m729Time >= PICK) {
                k = frandmod(4);
            }
            if (!play) {
                m729Do = ON_PERCH;
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            }
            else if (k >= 0) {
                m729Fire = k;
                m729Do = JUMPS;
                m729Time = 0;
                bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.2f);
            }
            break;
        case JUMPS:
            m729Air(m729Time / (f32)FALL, PERCH_X, PERCH_Y, 0.0f, x, 0.0f, z, 420.0f);
            bb.rot += bbDiff(bbAngle(m729Way[m729Fire][0], m729Way[m729Fire][1]), bb.rot) * 0.12f;
            if (m729Time >= FALL) {
                m729Do = BREATHES;
                m729Time = 0;
                bb.rot = bbAngle(m729Way[m729Fire][0], m729Way[m729Fire][1]);
                bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 20.0f, 1.0f);
                HuAudFXPlay(1455);
            }
            break;
        case BREATHES:
            if (play) {
                m729Hits(g);
            }
            if (m729Time >= BREATHE || !play) {
                m729Do = GOES;
                m729Time = 0;
                bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.2f);
            }
            break;
        case GOES:
            m729Air(m729Time / (f32)BACK, x, 0.0f, z, PERCH_X, PERCH_Y, 0.0f, 420.0f);
            bb.rot += bbDiff(90.0f, bb.rot) * 0.12f;
            if (m729Time >= BACK) {
                m729Do = ON_PERCH;
                m729Cool = COOL;
                bb.rot = 90.0f;
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
                if (play) {
                    m729Words(0);
                }
            }
            break;
    }
    bbPut();
    for (i = k = 0; i < 4; i++) {
        k |= S32AT(REC(g, i), 72) ? 0 : 1 << i;
    }
    BowserModeLiveInfo(0, m729Do == ON_PERCH ? (m729Cool + 59) / 60 : 100 + m729Do);
    boOut(~k);
    BowserModeLiveInfo(1, k);
    BowserModeLiveInfo(2, m729Do == PICKS ? (PICK - m729Time) * 100 / PICK : 0);
    BowserModeLiveInfo(3, m729Do == BREATHES);
    if (m729T % 120 == 0) {
        OSReport("m729 bowser: does %d, in %x\n", m729Do, k);
    }
}

/* 7824: the computer's hero has just moved his stick; away from the fire comes first */
void m729_BowserFear(u32 rec)
{
    HuVecF *pos;
    f32 a, side, s, x, z, d;

    if (!m729_BowserOn() || (m729Do != JUMPS && m729Do != BREATHES) || S32AT(rec, 24) != 0) {
        return;
    }
    pos = &MGP(rec)->actor->pos;
    a = m729Along(pos, &side);
    s = side < 0.0f ? -side : side;
    if (a < -60.0f && s > 60.0f) {
        return;
    }
    if (s > 235.0f) {
        return;
    }
    /* a place beside the flames, not too near the edge */
    a = a < 120.0f ? 120.0f : (a > 440.0f ? 440.0f : a);
    s = side < 0.0f ? -260.0f : 260.0f;
    x = m729Way[m729Fire][0] * (a - LAND_OUT) + s * m729Way[m729Fire][1] - pos->x;
    z = m729Way[m729Fire][1] * (a - LAND_OUT) - s * m729Way[m729Fire][0] - pos->z;
    d = bbDist(x, z);
    if (d > 10.0f) {
        MgPlayerPadSet(MGP(rec), (s32)(x / d * 58.0f), (s32)(-z / d * 58.0f), 0, 0);
    }
}

/* B28: names and coins */
void m729_BowserResult(s32 won)
{
    extern u8 m729_GwPlayer7[];
    s32 i;

    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = won ? 10 : 0;
    }
    if (won) {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
    }
    else {
        MgSeqDrawSet();
    }
    bbMotSet(won ? BBM_HIT : BBM_LAUGH, won ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
}

#ifdef __cplusplus
}
#endif
