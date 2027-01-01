#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): La Bomba (m721), Bowser on the belts, four heroes below.
 *
 * Bowser stamps on the crates that ride the belts, and Bob-ombs fall on the heroes, as MP7's solo player does. Kyle's
 * design:
 *  - fight back: one crate in four holds a green dud. A hero who walks into it picks it up, B throws it at Bowser.
 *    Where it hits the belt Bowser is stunned for 2 seconds. A dud nobody throws within 7 seconds lights up and is
 *    a Bob-omb like the others;
 *  - crumbling floor: every blast cracks the floor under it (a tile rests 2 seconds between two cracks); the fifth
 *    blast on a tile breaks it away for good: a pit. Falling in = out.
 * Bowser wins when all four are out, the heroes win when one is left at the end of the time. With no controller
 * synced to the app the computer plays Bowser.
 *
 * MP7's solo player is one of the heroes (group 0). He is made like a team member and put on the floor as the fourth;
 * Bowser is a body of our own (bowser_body.h) and MP7's crate code reads his place and his stamp instead of the solo's.
 *
 * Read from the recompiled code (m721_recomp.c), g = m721_s6 + 8:
 *  a player's record g + 4 + 76 seat: +0 MGPLAYER, +4 seat, +6 character, +8 model, +28 what his jump code was, +32 the
 *   computer's work (+516 +520 its stick), +36 0 in, -1 hit, -2 out, +44 steps of flying out; g + 308 the solo's
 *   record, g + 312 + 4 n the team's three, so loops over the team that start at -1 have all four;
 *  Bob-ombs g + 324 + 40 i, 24 of them: +4 actor, +12 model, +16 blast, +20 crate, +24 0 free 1 falls (24 frames) 2
 *   wanders 3 chases 4 about to go off 5 blast 6 falls in the opening, +26 frames, +30 whom it chases (-1 nobody);
 *  belts g + 1284 + 84 n: +28 speed, +32 direction; middle at z 400, 0, -400, y 700; g + 4876 how many are out (3 =
 *   the solo has won; it starts at -1 here, so it takes four).
 * Hooks in m721_recomp.c: m721_BowserGroups (2EF4), m721_BowserSetup (2EF4, end), m721_BowserMain and m721_BowserSpot
 * (38C0), m721_BowserBomb and m721_BowserTarget (58A8), m721_BowserPads (8BCC), m721_BowserResult (C68), and
 * m721_BowserOn where a loop or a test changes (18C, 34E4, 5398, 58A8, C68, 15F4). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

#define REC(g, i) ((g) + 4 + (i) * 76)
#define BOMB(g, i) ((g) + 324 + (i) * 40)
#define BELT(g, i) ((g) + 1284 + (i) * 84)
#define MGP(rec) (PpcEraPlayerToNative(U32AT(rec, 0)))
#define BOMBS 24

/* tuning (Kyle can change these after playtesting) */
#define TILES 5
#define TILE 220.0f       /* the floor is 1100 wide */
#define CRACKS 4          /* the next blast after these breaks the tile */
#define CRACK_REST 120
#define DUD_LIGHTS 420
#define DUD_FLY 34
#define DUD_REACH 150.0f  /* round where it hits the belt */
#define STUN 120

#define DUD_NO 0
#define DUD_FALLS 1
#define DUD_LIES 2
#define DUD_HELD 3
#define DUD_FLIES 4

extern u8 m721_GwPlayer7[];

static s32 m721State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static s32 m721Four = -1;
static u32 m721G;
static s32 m721Crack[TILES * TILES];
static s32 m721Rest[TILES * TILES];
static s32 m721Dud[BOMBS];
static s32 m721DudT[BOMBS];
static s32 m721DudBy[BOMBS];
static HuVecF m721DudFrom[BOMBS];
static HuVecF m721DudTo[BOMBS];
static u32 m721Crate;      /* the crate whose Bob-ombs come out now */
static s32 m721Fall[4];    /* frames in a pit */
static s32 m721ComGo;
static s32 m721ComT;
static f32 m721ComX;
static f32 m721ComZ;
static s32 m721LogT;

s32 m721_BowserOn(void)
{
    if (m721State == 0) {
        s32 i;

        m721State = BowserModeMp7Take(721) ? 1 : -1;
        for (i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].group == 0) {
                m721Four = i;
                break;
            }
        }
        if (m721Four < 0) {
            m721State = -1;
        }
    }
    return m721State > 0;
}

/* on: the solo is made like the other three; off: MP7 finds him as the solo again */
void m721_BowserGroups(s32 on)
{
    if (m721_BowserOn()) {
        GWPlayerCfg[m721Four].group = on ? 1 : 0;
    }
}

static s32 m721Tile(f32 x, f32 z)
{
    s32 a = (s32)((x + TILE * TILES * 0.5f) / TILE);
    s32 b = (s32)((z + TILE * TILES * 0.5f) / TILE);

    if (x < -TILE * TILES * 0.5f || z < -TILE * TILES * 0.5f || a >= TILES || b >= TILES) {
        return -1;
    }
    return a + b * TILES;
}

static f32 m721TileMid(s32 n)
{
    return (n + 0.5f) * TILE - TILE * TILES * 0.5f;
}

/* TRUE = no floor here (more = a little beyond the edge of the pit) */
static s32 m721Pit(f32 x, f32 z, f32 in)
{
    s32 n = m721Tile(x, z);

    if (n < 0 || m721Crack[n] <= CRACKS) {
        return 0;
    }
    x -= m721TileMid(n % TILES);
    z -= m721TileMid(n / TILES);
    x = x < 0.0f ? -x : x;
    z = z < 0.0f ? -z : z;
    return x < TILE * 0.5f - in && z < TILE * 0.5f - in;
}

static void m721Draw(HU3DMODEL *model, Mtx mtx)
{
    static const s16 line[CRACKS][3][4] = { /* x, z from the middle, half its length, turn */
        { { -30, 10, 45, 35 }, { 25, -20, 40, 70 }, { 10, 40, 30, -20 } },
        { { 50, 45, 40, -40 }, { -55, -40, 40, 80 }, { -10, -65, 35, 15 } },
        { { -70, 45, 35, -10 }, { 70, -25, 40, 20 }, { 25, 75, 35, 85 } },
        { { -80, -80, 30, 45 }, { 80, -80, 30, -45 }, { -40, 85, 40, 60 } },
    };
    s32 i, k, n;
    f32 x, z;

    bdBegin(mtx, 0);
    for (i = 0; i < TILES * TILES; i++) {
        if (m721Crack[i] == 0) {
            continue;
        }
        x = m721TileMid(i % TILES);
        z = m721TileMid(i / TILES);
        if (m721Crack[i] > CRACKS) {
            bdColor(60, 40, 25, 255);
            bdRect(x, 2.0f, z, TILE * 0.5f, TILE * 0.5f, 0.0f);
            bdColor(8, 4, 4, 255);
            bdRect(x, 3.0f, z + 6.0f, TILE * 0.5f - 7.0f, TILE * 0.5f - 13.0f, 0.0f);
            continue;
        }
        bdColor(30, 15, 5, 26 * m721Crack[i]);
        bdRect(x, 2.0f, z, TILE * 0.5f - 3.0f, TILE * 0.5f - 3.0f, 0.0f);
        bdColor(20, 10, 5, 235);
        for (n = 0; n < m721Crack[i]; n++) {
            for (k = 0; k < 3; k++) {
                bdRect(x + line[n][k][0], 3.0f, z + line[n][k][1], 2.5f + m721Crack[i] * 0.7f, line[n][k][2], line[n][k][3]);
            }
        }
    }
    for (i = 0; i < BOMBS; i++) {
        if (m721Dud[i] >= DUD_LIES) {
            HuVecF *pos = &Hu3DData[S16AT(BOMB(m721G, i), 12)].pos;

            /* it blinks red when it is about to light up */
            if (m721Dud[i] != DUD_FLIES && m721DudT[i] < 90 && (m721DudT[i] & 8)) {
                bdColor(255, 60, 30, 190);
            }
            else {
                bdColor(60, 255, 90, 190);
            }
            if (m721Dud[i] == DUD_FLIES) {
                bdDisc(pos->x, pos->y + 30.0f, pos->z, 60.0f, 0.0f);
                bdColor(60, 255, 90, 120);
                bdRing(m721DudTo[i].x, 706.0f, m721DudTo[i].z, DUD_REACH - 14.0f, DUD_REACH);
            }
            else {
                bdRing(pos->x, pos->y + 4.0f, pos->z, 52.0f, 66.0f);
            }
        }
    }
}

/* 2EF4, after MP7 made and placed the players */
void m721_BowserSetup(u32 g)
{
    MGACTOR *actor;
    u32 rec;

    if (!m721_BowserOn()) {
        return;
    }
    m721G = g;
    rec = REC(g, m721Four);
    actor = MGP(rec)->actor;
    bbCreate(1.0f, 9.0f, BB_CAN_JUMP);
    bb.pos = actor->pos;
    bbPut();
    /* the solo goes down to the others, with his own jump back */
    U32AT(U32AT(rec, 0), 84) = U32AT(rec, 28);
    actor->pos.x = 0.0f;
    actor->pos.y = 0.0f;
    actor->pos.z = -60.0f;
    actor->rotY = 0.0f;
    U32AT(g, 4876) = (u32)-1;
    bdCreate(m721Draw, 1, 3);
    OSReport("m721 bowser: hero %d is the fourth\n", m721Four);
}

/* the computer's Bowser: over to a crate above a hero, then a stamp */
static void m721Com(u32 g)
{
    s32 i, n, belt;
    u32 crate, best = 0;
    f32 d, x, near = 100000.0f;

    if (bb.step == BBS_JUMP) {
        if (bb.velY < 3.0f) {
            bb.btn = PAD_BUTTON_A;
        }
        return;
    }
    if (bb.step != BBS_WALK) {
        return;
    }
    if (m721ComGo == 0) {
        n = frandmod(4);
        for (i = 0; i < 4 && S32AT(REC(g, n), 36) != 0; i++) {
            n = (n + 1) & 3;
        }
        m721ComX = MGP(REC(g, n))->actor->pos.x;
        x = MGP(REC(g, n))->actor->pos.z;
        m721ComZ = x > 200.0f ? 400.0f : (x > -200.0f ? 0.0f : -400.0f);
        m721ComGo = 1;
        m721ComT = 30 + frandmod(60);
    }
    belt = m721ComZ > 200.0f ? 0 : (m721ComZ > -200.0f ? 1 : 2);
    for (i = 0; i < 10; i++) {
        crate = U32AT(BELT(g, belt), 40 + i * 4);
        d = F32AT(crate, 20) + 100.0f - m721ComX;
        d = d < 0.0f ? -d : d;
        if ((U16AT(crate, 0) & 4) && !(U16AT(crate, 0) & 8) && F32AT(crate, 20) > -560.0f && F32AT(crate, 20) < 400.0f && d < near) {
            near = d;
            best = crate;
        }
    }
    if (best == 0) {
        return;
    }
    x = F32AT(best, 20) + 100.0f;
    d = bbComGo(x, m721ComZ, 25.0f);
    if (m721ComT > 0) {
        m721ComT--;
    }
    else if (d < 70.0f) {
        bb.btn = PAD_BUTTON_A;
        m721ComGo = 0;
    }
}

static void m721PitOut(u32 g, s32 i)
{
    u32 rec = REC(g, i);
    MGPLAYER *mg = MGP(rec);
    HuVecF pos;

    if (m721Fall[i] == 0) {
        if (S32AT(rec, 36) != 0 || mg->actor->pos.y > 4.0f || !m721Pit(mg->actor->pos.x, mg->actor->pos.z, 12.0f)) {
            return;
        }
        m721Fall[i] = 1;
        S32AT(rec, 36) = -2;
        S32AT(g, 4876) += 1;
        MgPlayerColDisable(mg->actor);
        CharMotionShiftSet(S16AT(rec, 6), S16AT(rec, 18), 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        Mp7HuAudFXPlay(1469);
        OSReport("m721 bowser: hero %d fell into a pit\n", i);
    }
    if (m721Fall[i] < 40) {
        pos = Hu3DData[S16AT(rec, 8)].pos;
        pos.x += (m721TileMid(m721Tile(pos.x, pos.z) % TILES) - pos.x) * 0.15f;
        pos.y -= 6.0f + m721Fall[i];
        Hu3DModelPosSetV(S16AT(rec, 8), &pos);
        if (++m721Fall[i] == 40) {
            Hu3DModelAttrSet(S16AT(rec, 8), HU3D_ATTR_DISPOFF);
        }
    }
}

/* 38C0: every frame of the belts, before MP7 looks for a stamp */
void m721_BowserMain(u32 g)
{
    s32 i, k, ev, belt, mode = MgSeqModeGet();
    u32 mg;

    if (!m721_BowserOn()) {
        return;
    }
    mg = U32AT(REC(g, m721Four), 0);
    U16AT(mg, 56) = 0;
    for (i = 0; i < TILES * TILES; i++) {
        if (m721Rest[i] > 0) {
            m721Rest[i]--;
        }
    }
    bbPadRead();
    if (mode != 5) {
        /* the opening shows one stamp */
        bb.sx = bb.sz = 0.0f;
        bb.btn = 0;
        if (mode < 5 && m721ComT == 0 && bb.step == BBS_WALK) {
            m721ComT = 1;
            bb.btn = PAD_BUTTON_A;
        }
        else if (mode < 5 && bb.step == BBS_JUMP && bb.velY < 3.0f) {
            bb.btn = PAD_BUTTON_A;
        }
    }
    else if (bb.com) {
        m721Com(g);
    }
    ev = bbPlay(700.0f, 1);
    if (ev & BBE_FLOP) {
        U16AT(mg, 56) = 1;
        Mp7HuAudFXPlay(1489);
    }
    if (bb.pos.y <= 700.0f) {
        belt = bb.pos.z > 200.0f ? 0 : (bb.pos.z > -200.0f ? 1 : 2);
        bb.pos.x += belt == 1 ? -F32AT(BELT(g, belt), 28) : F32AT(BELT(g, belt), 28);
    }
    bb.pos.x = bb.pos.x < -540.0f ? -540.0f : (bb.pos.x > 540.0f ? 540.0f : bb.pos.x);
    bb.pos.z = bb.pos.z < -500.0f ? -500.0f : (bb.pos.z > 500.0f ? 500.0f : bb.pos.z);
    bbPut();
    if (mode != 5) {
        return;
    }
    k = 0;
    for (i = 0; i < 4; i++) {
        m721PitOut(g, i);
        if (S32AT(REC(g, i), 36) == 0) {
            k |= 1 << i;
        }
    }
    boOut(~k);
    BowserModeLiveInfo(0, k);
    BowserModeLiveInfo(1, bb.step == BBS_STUN ? (bb.stun + 59) / 60 : 0);
    for (i = k = 0; i < TILES * TILES; i++) {
        k += m721Crack[i] > CRACKS;
    }
    BowserModeLiveInfo(2, k);
    for (i = k = 0; i < BOMBS; i++) {
        k += m721Dud[i] >= DUD_LIES;
    }
    BowserModeLiveInfo(3, k);
    if (++m721LogT >= 120) {
        m721LogT = 0;
        OSReport("m721 bowser: at %d %d %d, out %d\n", (s32)bb.pos.x, (s32)bb.pos.y, (s32)bb.pos.z, S32AT(g, 4876) + 1);
    }
}

/* where the stamp is, in place of the solo player */
void m721_BowserSpot(u32 pos)
{
    if (m721_BowserOn()) {
        F32AT(pos, 0) = bb.pos.x;
        F32AT(pos, 4) = bb.pos.y;
        F32AT(pos, 8) = bb.pos.z;
    }
}

static void m721BombGone(u32 b)
{
    if (U32AT(b, 4)) {
        MgPlayerColDisable(PpcEraActorToNative(U32AT(b, 4)));
        U32AT(b, 4) = 0;
    }
    Hu3DModelAttrSet(S16AT(b, 12), HU3D_ATTR_DISPOFF);
    U16AT(b, 24) = 0;
}

/* a dud after it came down */
static void m721DudRun(u32 g, s32 i)
{
    s32 h;
    u32 b = BOMB(g, i), rec;
    MGPLAYER *mg;
    HuVecF pos = Hu3DData[S16AT(b, 12)].pos;
    f32 t;

    switch (m721Dud[i]) {
        case DUD_LIES:
            for (h = 0; h < 4; h++) {
                rec = REC(g, h);
                if (S32AT(rec, 36) == 0 && bbDist(MGP(rec)->actor->pos.x - pos.x, MGP(rec)->actor->pos.z - pos.z) < 95.0f
                    && MGP(rec)->actor->pos.y < 90.0f) {
                    s32 k, busy = 0;

                    for (k = 0; k < BOMBS; k++) {
                        busy |= m721Dud[k] == DUD_HELD && m721DudBy[k] == h;
                    }
                    if (!busy) {
                        m721Dud[i] = DUD_HELD;
                        m721DudBy[i] = h;
                        HuAudFXPlay(1469);
                        break;
                    }
                }
            }
            break;
        case DUD_HELD:
            rec = REC(g, m721DudBy[i]);
            mg = MGP(rec);
            pos = mg->actor->pos;
            if (S32AT(rec, 36) != 0) {
                pos.y = 1.0f;
                m721Dud[i] = DUD_LIES;
            }
            else {
                pos.y += 175.0f;
                h = GWPlayerCfg[m721DudBy[i]].iscom ? m721DudT[i] < DUD_LIGHTS - 200 || frandmod(50) == 0
                                                    : (HuPadBtnDown[GWPlayerCfg[m721DudBy[i]].pad_idx & 3] & PAD_BUTTON_B) != 0;
                if (h) {
                    m721Dud[i] = DUD_FLIES;
                    m721DudT[i] = 0;
                    m721DudFrom[i] = pos;
                    m721DudTo[i] = bb.pos;
                    m721DudTo[i].y = 700.0f;
                    Mp7HuAudFXPlay(1430);
                }
            }
            Hu3DModelPosSetV(S16AT(b, 12), &pos);
            break;
        case DUD_FLIES:
            m721DudT[i]++;
            t = m721DudT[i] / (f32)DUD_FLY;
            pos.x = m721DudFrom[i].x + (m721DudTo[i].x - m721DudFrom[i].x) * t;
            pos.z = m721DudFrom[i].z + (m721DudTo[i].z - m721DudFrom[i].z) * t;
            pos.y = m721DudFrom[i].y + (m721DudTo[i].y - m721DudFrom[i].y) * t + 1000.0f * t * (1.0f - t);
            Hu3DModelPosSetV(S16AT(b, 12), &pos);
            if (m721DudT[i] >= DUD_FLY) {
                HuVecF rot;

                rot.x = rot.y = rot.z = 0.0f;
                pos.y += 60.0f;
                CharEffectHitCreate(3, &pos, &rot);
                Mp7HuAudFXPlay(1491);
                if (bbDist(bb.pos.x - pos.x, bb.pos.z - pos.z) < DUD_REACH && bb.pos.y < 900.0f) {
                    bbStun(STUN);
                    OSReport("m721 bowser: a dud hit Bowser\n");
                }
                m721Dud[i] = DUD_NO;
                m721BombGone(b);
            }
            return;
    }
    if (--m721DudT[i] <= 0) {
        /* it lights up: MP7 takes over as if it had just landed */
        pos = Hu3DData[S16AT(b, 12)].pos;
        pos.y = 1.0f;
        Hu3DModelPosSetV(S16AT(b, 12), &pos);
        m721Dud[i] = DUD_NO;
    }
}

/* a Bob-omb's frame; TRUE = MP7 leaves it alone */
s32 m721_BowserBomb(u32 g, s32 i)
{
    u32 b = BOMB(g, i);
    s32 n, step = U16AT(b, 24);
    HuVecF pos;

    if (!m721_BowserOn()) {
        return 0;
    }
    if (step == 0) {
        m721Dud[i] = DUD_NO;
        return 0;
    }
    pos = Hu3DData[S16AT(b, 12)].pos;
    if (step == 1 && U16AT(b, 26) == 0) {
        /* just out of its crate: at most one of a crate's is a dud */
        m721Dud[i] = DUD_NO;
        if (U32AT(b, 20) != m721Crate) {
            m721Crate = U32AT(b, 20);
            m721Dud[i] = frandmod(4) == 0 ? DUD_FALLS : DUD_NO;
        }
        return 0;
    }
    if (step == 5 && U16AT(b, 26) == 0) {
        pos = Hu3DData[S16AT(b, 16)].pos;
        n = m721Tile(pos.x, pos.z);
        if (n >= 0 && m721Rest[n] == 0 && m721Crack[n] <= CRACKS && MgSeqModeGet() == 5) {
            m721Rest[n] = CRACK_REST;
            if (++m721Crack[n] > CRACKS) {
                OSReport("m721 bowser: tile %d is gone\n", n);
            }
        }
        return 0;
    }
    if (step >= 1 && step <= 4 && U16AT(b, 26) != 0 && m721Dud[i] < DUD_HELD && pos.y < 3.0f && m721Pit(pos.x, pos.z, 0.0f)) {
        m721Dud[i] = DUD_NO;
        m721BombGone(b);
        return 1;
    }
    if (m721Dud[i] == DUD_FALLS && step != 1) {
        m721Dud[i] = DUD_NO; /* it met somebody on its way down */
    }
    if (m721Dud[i] == DUD_FALLS && U16AT(b, 26) >= 24) {
        m721Dud[i] = DUD_LIES;
        m721DudT[i] = DUD_LIGHTS;
    }
    if (m721Dud[i] >= DUD_LIES) {
        m721DudRun(g, i);
        return 1;
    }
    return 0;
}

/* a Bob-omb picked whom to chase: the fourth hero has his share (3 = him) */
void m721_BowserTarget(u32 b)
{
    if (m721_BowserOn() && S32AT(REC(m721G, m721Four), 36) == 0 && (S16AT(b, 30) < 0 || frandmod(4) == 0)) {
        S16AT(b, 30) = 3;
    }
}

/* the computer's heroes keep off the pits */
void m721_BowserPads(u32 com)
{
    MGACTOR *actor;
    f32 x, z, d;

    if (!m721_BowserOn()) {
        return;
    }
    actor = MGP(U32AT(com, 8))->actor;
    x = S32AT(com, 516);
    z = -S32AT(com, 520);
    d = bbDist(x, z);
    if (d < 1.0f) {
        return;
    }
    if (m721Pit(actor->pos.x + x / d * 110.0f, actor->pos.z + z / d * 110.0f, -20.0f)) {
        /* along the edge instead, or back */
        if (!m721Pit(actor->pos.x - z / d * 110.0f, actor->pos.z + x / d * 110.0f, -20.0f)) {
            d = x;
            x = -z;
            z = d;
        }
        else {
            x = -x;
            z = -z;
        }
        S32AT(com, 516) = (s32)x;
        S32AT(com, 520) = -(s32)z;
    }
}

/* the end: names and coins; 0 = MP7's own */
s32 m721_BowserResult(u32 g)
{
    s32 i, won = S32AT(g, 4876) >= 3;

    if (!m721_BowserOn()) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = won ? 0 : 10;
    }
    bbStepSet(BBS_OFF);
    if (won) {
        bb.pos.x = 0.0f;
        bb.pos.y = 700.0f;
        bb.pos.z = 0.0f;
        bb.rot = 0.0f;
        bbPut();
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        MgSeqDrawSet();
    }
    else {
        MgSeqWinnerSet(GWPlayerCfg[0].character, GWPlayerCfg[1].character, GWPlayerCfg[2].character, GWPlayerCfg[3].character);
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
