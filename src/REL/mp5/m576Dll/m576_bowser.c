#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Frozen Frenzy (m576), four heroes against Bowser for five ice crystals.
 *
 * The cave, its two lifts, the crystals and the icicles are Mario Party 5's own, and so is what a hero can do.
 *  - B = Bowser's board punch: every hero in front of him drops all the crystals he has.
 *  - A = jump. A in the air = belly flop: heroes close to him drop everything. Both shake icicles loose. They fall
 *    where heroes stand, a dark circle shows it first, and never close to Bowser himself.
 *  - Touching a crystal picks it up, for him as for the heroes. A hero who hits him (punch, kick, stomp, or a jump on his
 *    head) makes him drop one. After that nobody can hit him for a moment.
 *  - The heroes are a team: they can't hurt each other.
 *  - The five lights at the top: his crystals are red and count from the left, the heroes' are blue and count from the right.
 *  - After 45 seconds: 3 or more of the 5 for Bowser and he wins. Otherwise the heroes win.
 *
 * Read from the recompiled code (m576_recomp.c, .bss = s6, .data = s5): s6+0x14 / +0x18 = the game is over, +0x28C the glow
 *  of each crystal, +0x2A0 who has it (-1 nobody, 0-3, here also 4 = Bowser), +0x2C8 the four icicles, +0x2D8 the five
 *  crystals, +0x2EC the computer players (+0 = the player), +0x2FC the players, +0x324 the floor everything stands on
 *  (0-3 players, 4-7 icicles, 8-12 crystals), +0x470 the score windows. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/objsub.h"

/* tuning (Kyle can change these after playtesting) */
#define M576_SCALE 0.82f     /* 200 high */
#define M576_SPEED 10.6f     /* a hero 12.9 */
#define M576_COM_SPEED 9.2f
#define M576_PUNCH_REACH 235.0f
#define M576_PUNCH_WAIT 55   /* frames from one punch to the next */
#define M576_FLOP_REACH 290.0f
#define M576_JUMP 2950.0f
#define M576_SAFE 80         /* frames after a hit in which nobody can hit him again */
#define M576_WARN 48         /* frames the circle on the floor shows before the icicle falls */
#define M576_AWAY 290.0f     /* no icicle closer to him than that */

#define M576_ME 4            /* he as the owner of a crystal */

typedef struct {
    f32 height;
    f32 radius;
    s32 param;
    s32 type;
    void *hook;
    u32 attr;
    s32 correctParam;
    void *correct;
} M576PARAM;

typedef struct {
    s32 paramA;
    s32 paramB;
    s32 type;
    HuVecF point;
    HuVecF move;
    s32 result;
} M576TOUCH;

typedef struct {
    HuVecF pos;
    u32 code;
    s32 mdl;
    void *obj;
    s32 tri;
} M576FLOOR;

extern u32 MgActorCreate(M576PARAM *param, s32 mdl);
extern void MgActorColAttrSet(u32 actor, u32 mask);
extern void MgActorColAttrReset(u32 actor, u32 mask);
extern void MgActorPosSet(u32 actor, HuVecF *pos);
extern void MgActorPosUpdate(u32 actor, HuVecF *pos);
extern void MgActorPosGet(u32 actor, HuVecF *pos);
extern BOOL MgActorColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, M576FLOOR *out);
extern void MgPlayerAttrSet(u32 player, u16 attr);
extern void MgPlayerAttrReset(u32 player, u16 attr);
extern BOOL MgPlayerStunSet(u32 player, s32 type, f32 angle, s32 time);
extern s16 MgSeqWinnerSet(s16 no1, s16 no2, s16 no3, s16 no4);
extern void Hu3DParManAttrSet(s16 id, s32 attr);
extern int Mp5HuAudFXPlay(int seId);

#define M576_P(i) U32AT(m576S6, 0x2FC + (i) * 4)
#define M576_OWNER(c) S32AT(m576S6, 0x2A0 + (c) * 4)
#define M576_GEM(c) U32AT(m576S6, 0x2D8 + (c) * 4)
#define M576_ICE(n) U32AT(m576S6, 0x2C8 + (n) * 4)

static u32 m576S5;
static u32 m576S6;
static u32 m576Body;
static s32 m576T;
static s32 m576Step;         /* 0 the game has not started, 1 it runs, 2 over, 3 the picture */
static s32 m576Won;
static s32 m576Safe;
static s32 m576Stun;
static s32 m576PunchT;
static s32 m576PunchWait;
static s32 m576Air;          /* 0 on the floor, 1 jumps, 2 stops in the air, 3 falls flat, 4 lies there */
static s32 m576AirT;
static s32 m576ShakeWait;
static s32 m576NoPick;
static s32 m576Face = -1;
static s32 m576Ice[4];       /* 0 hangs there, then frames */
static HuVecF m576IceTo[4];
static s32 m576Wave;
static HuVecF m576WaveAt;
static f32 m576OldX, m576OldZ;
static s32 m576Stuck;
static s32 m576KeepOwner[5];
static s32 m576KeepFace[4];
static u32 m576KeepPlayer[4];
static u32 m576FakePpc; enum { M576_FAKE_SZ = 160 };

s32 m576_BowserOn(void)
{
    return bpOn(576);
}

static f32 m576Abs(f32 v)
{
    return v < 0.0f ? -v : v;
}

static s32 m576Count(s32 who)
{
    s32 i, n = 0;

    for (i = 0; i < 5; i++) {
        if (M576_OWNER(i) == who) {
            n++;
        }
    }
    return n;
}

/* let go of so many crystals: they fly up and roll away, as in the original game */
static s32 m576Drop(s32 who, s32 num)
{
    s32 i, n = 0;
    u32 gem;
    HuVecF pos;

    MgActorPosGet(who == M576_ME ? m576Body : U32AT(M576_P(who), 60), &pos);
    for (i = 0; i < 5 && n < num; i++) {
        if (M576_OWNER(i) != who) {
            continue;
        }
        n++;
        Hu3DParManAttrSet((s16)S32AT(m576S6, 0x28C + i * 4), 1);
        M576_OWNER(i) = -1;
        gem = M576_GEM(i);
        Hu3DModelAttrReset(S32AT(gem, 4), HU3D_ATTR_DISPOFF);
        MgActorColAttrReset(gem, 2);
        MgActorColAttrSet(gem, 0x1000004);
        F32AT(gem, 108) = 100.0f;
        MgActorPosSet(gem, &pos);
        F32AT(gem, 112) = 2879.0f;
        F32AT(gem, 80) = frandmod(200) / 10.0f - 10.0f;
        F32AT(gem, 84) = 0.0f;
        F32AT(gem, 88) = frandmod(200) / 10.0f - 10.0f;
        if (who != M576_ME && U32AT(m576S6, 0x470)) {
            S32AT(U32AT(U32AT(m576S6, 0x470), 92), who * 12 + 8)--;
        }
    }
    if (n) {
        Mp5HuAudFXPlay(2361);
    }
    return n;
}

static void m576Take(s32 gem)
{
    HuVecF pos;
    s16 mdl;

    if (gem < 0 || gem > 4 || M576_OWNER(gem) != -1) {
        return;
    }
    M576_OWNER(gem) = M576_ME;
    S32AT(m576S6, 0x324 + (gem + 8) * 4) = -1;
    MgActorColAttrSet(M576_GEM(gem), 6);
    Hu3DModelAttrSet(S32AT(M576_GEM(gem), 4), HU3D_ATTR_DISPOFF);
    MgActorPosGet(M576_GEM(gem), &pos);
    mdl = S16AT(U32AT(U32AT(m576S6, 0), 64), (gem + 15) * 2);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelPosSet(mdl, pos.x, pos.y + 115.0f, pos.z);
    Mp5HuAudFXPlay(2360);
}

/* one of the heroes got him */
static void m576Hurt(void)
{
    if (m576Safe > 0 || m576Step != 1) {
        return;
    }
    m576Safe = M576_SAFE;
    m576Stun = 22;
    m576PunchT = 0;
    m576NoPick = 40;
    m576Drop(M576_ME, 1);
    pbAct(BPM_HIT, 30, 0.0f, 1.3f);
    HuAudFXPlay(BOWSER_SE_UPSET);
}

/* something touches his body. 1 = he is pushed */
static s32 m576Touch(M576TOUCH *me, M576TOUCH *it)
{
    u32 p;

    switch (it->type) {
        case 0:
        case 1:
            if (it->paramA < 0 || it->paramA > 3 || m576Step != 1) {
                return 1;
            }
            p = U32AT(M576_P(it->paramA), 60);
            if (it->point.y - me->point.y > 90.0f && F32AT(p, 112) < -300.0f) {
                /* on his head: up again */
                F32AT(p, 112) = 2200.0f;
                m576Hurt();
            }
            return 0;

        case 2:
        case 3:
        case 4:
            m576Hurt();
            return 0;

        case 5:
            if (m576Step == 1 && m576NoPick == 0 && m576Stun == 0) {
                m576Take(it->paramB - 8);
            }
            return 0;
    }
    return 0;
}

static void m576Floor(u32 actor, s32 param)
{
    if (S32AT(actor, 132) & 0x407F) {
        m576Face = U16AT(actor, 120) == 0 ? S16AT(actor, 128) : -1;
    }
}

/* 1550, a hero touches something. 1 = it was Bowser */
s32 m576_BowserTouch(u32 it)
{
    return bpOn(576) && S32AT(it, 8) == 8;
}

/* 1550, an icicle: the only thing of the game itself that hurts a hero here */
void m576_BowserOpen(u32 player, s32 on)
{
    if (bpOn(576)) {
        if (on) {
            MgPlayerAttrReset(player, 4);
        }
        else {
            MgPlayerAttrSet(player, 4);
        }
    }
}

/* he hits a hero: everything falls */
static s32 m576Hit(s32 i, s32 type)
{
    u32 p = M576_P(i);
    s32 ok;

    MgPlayerAttrReset(p, 4);
    ok = MgPlayerStunSet(p, type, bpAngle(F32AT(U32AT(p, 60), 44) - pb.pos.x, F32AT(U32AT(p, 60), 52) - pb.pos.z), -1);
    MgPlayerAttrSet(p, 4);
    if (ok) {
        m576Drop(i, 5);
        omVibrate((s16)i, 12, 6, 6);
    }
    return ok;
}

static void m576Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k, me, team;
    f32 f;

    if (!m576Body || m576Step >= 3) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < 4; i++) {
        if (m576Ice[i] > 0 && m576Ice[i] <= M576_WARN + 45) {
            f = bpClamp(m576Ice[i] / (f32)M576_WARN, 0.0f, 1.0f);
            bdColor(10, 20, 60, 60 + (s32)(110.0f * f));
            bdDisc(m576IceTo[i].x, m576IceTo[i].y + 6.0f, m576IceTo[i].z, 40.0f + 60.0f * f, 0.0f);
            bdColor(150, 220, 255, 220);
            bdRing(m576IceTo[i].x, m576IceTo[i].y + 8.0f, m576IceTo[i].z, 98.0f, 106.0f);
        }
    }
    if (m576Wave > 0) {
        f = 1.0f - m576Wave / 20.0f;
        bdColor(230, 245, 255, (s32)(220.0f * (1.0f - f)));
        bdRing(m576WaveAt.x, m576WaveAt.y + 10.0f, m576WaveAt.z, M576_FLOP_REACH * f * 0.85f, M576_FLOP_REACH * f);
    }
    bdColor(255, 90, 20, m576PunchWait ? 110 : 220);
    bdRing(pb.pos.x, pb.pos.y + 6.0f, pb.pos.z, 88.0f, 98.0f);
    if (m576Step == 0) {
        return;
    }
    /* who has how many: the camera never moves, so these lights stay at the top of the screen */
    me = m576Count(M576_ME);
    team = 5 - me - m576Count(-1);
    for (i = 0; i < 5; i++) {
        k = i < me ? 0 : (i >= 5 - team ? 1 : 2);
        bdColor(20, 24, 40, 230);
        bdDisc(-140.0f + 70.0f * i, 1300.0f, -510.0f, 31.0f, 0.0f);
        if (k == 0) {
            bdColor(255, 60, 30, 255);
        }
        else if (k == 1) {
            bdColor(60, 160, 255, 255);
        }
        else {
            bdColor(120, 125, 140, 255);
        }
        bdDisc(-140.0f + 70.0f * i, 1304.0f, -510.0f, k == 2 ? 12.0f : 25.0f, 0.0f);
    }
    if (me >= 3) {
        bdColor(255, 220, 60, (m576T & 16) ? 255 : 120);
        bdRing(0.0f, 1306.0f, -510.0f, 31.0f, 36.0f);
    }
}

/* 32CC, everything is there */
void m576_BowserMake(u32 s5, u32 s6)
{
    M576PARAM own;
    HuVecF pos;

    if (!bpOn(576)) {
        return;
    }
    m576S5 = s5;
    m576S6 = s6;
    pbCreate(M576_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 2);
        Hu3DModelShadowSet(pb.mdl);
    }
    memset(&own, 0, sizeof(own));
    own.height = 190.0f;
    own.radius = 72.0f;
    own.param = 99;
    own.type = 8;
    own.hook = (void *)m576Touch;
    own.correct = (void *)m576Floor;
    m576Body = MgActorCreate(&own, -1);
    if (!m576Body) {
        return;
    }
    pos.x = 200.0f;
    pos.y = 620.0f;
    pos.z = -120.0f;
    MgActorPosUpdate(m576Body, &pos);
    pb.pos = pos;
    bdCreate(m576Draw, 5, 1);
}

/* 4100: a crystal that Bowser has needs no glow. 1 = done with it */
s32 m576_BowserGem(s32 gem)
{
    if (!bpOn(576) || !m576S6 || M576_OWNER(gem) != M576_ME) {
        return 0;
    }
    Hu3DParManAttrSet((s16)S32AT(m576S6, 0x28C + gem * 4), 1);
    return 1;
}

/* C31C, a computer hero thinks: for him Bowser is the only opponent. The game's own thinking looks at all the others, so
 * they are Bowser as long as it runs, and what his friends hold doesn't count */
void m576_BowserAiIn(u32 ai)
{
    s32 i, me;

    if (!bpOn(576) || !m576Body) {
        return;
    }
    me = S16AT(U32AT(ai, 0), 0);
    PpcBufAddr(&m576FakePpc, M576_FAKE_SZ);
    memcpy(PpcMemPtr(m576FakePpc, M576_FAKE_SZ), PpcMemPtr(U32AT(ai, 0), M576_FAKE_SZ), M576_FAKE_SZ);
    U32AT(m576FakePpc, 60) = m576Body;
    S8AT(m576FakePpc, 18) = (s8)(m576Safe > 0 ? 5 : 0);
    for (i = 0; i < 4; i++) {
        m576KeepPlayer[i] = M576_P(i);
        m576KeepFace[i] = S32AT(m576S6, 0x324 + i * 4);
        if (i != me) {
            M576_P(i) = m576FakePpc;
            S32AT(m576S6, 0x324 + i * 4) = m576Face;
        }
    }
    for (i = 0; i < 5; i++) {
        m576KeepOwner[i] = M576_OWNER(i);
        if (m576KeepOwner[i] == M576_ME) {
            M576_OWNER(i) = me ? 0 : 1;
        }
        else if (m576KeepOwner[i] >= 0 && m576KeepOwner[i] != me) {
            M576_OWNER(i) = 7;
        }
    }
}

void m576_BowserAiOut(void)
{
    s32 i;

    if (!bpOn(576) || !m576Body) {
        return;
    }
    for (i = 0; i < 4; i++) {
        M576_P(i) = m576KeepPlayer[i];
        S32AT(m576S6, 0x324 + i * 4) = m576KeepFace[i];
    }
    for (i = 0; i < 5; i++) {
        M576_OWNER(i) = m576KeepOwner[i];
    }
}

/* so many icicles get loose, each over a hero */
static void m576Shake(s32 num)
{
    s32 i, k, hero = frandmod(4);
    f32 x, z, d;
    HuVecF top, low;
    M576FLOOR hit;
    u32 a;

    for (i = 0; i < 4 && num > 0; i++) {
        if (m576Ice[i]) {
            continue;
        }
        for (k = 0; k < 4; k++, hero = (hero + 1) & 3) {
            a = U32AT(M576_P(hero), 60);
            x = bpClamp(F32AT(a, 44) + (f32)((s32)frandmod(141) - 70), -740.0f, 740.0f);
            z = bpClamp(F32AT(a, 52) + (f32)((s32)frandmod(141) - 70), -720.0f, 740.0f);
            d = bpDist(x - pb.pos.x, z - pb.pos.z);
            if (d < M576_AWAY) {
                continue; /* not on his own head */
            }
            top.x = low.x = x;
            top.z = low.z = z;
            top.y = 1250.0f;
            low.y = -400.0f;
            if (!MgActorColMapPolyGet(&top, &low, -1, &hit)) {
                continue;
            }
            m576IceTo[i] = hit.pos;
            m576Ice[i] = 1;
            num--;
            hero = (hero + 1) & 3;
            break;
        }
        if (k == 4) {
            return;
        }
    }
}

static void m576IceMove(void)
{
    s32 i;
    f32 f;
    u32 ice;
    HuVecF home, pos;
    s16 mdl;

    for (i = 0; i < 4; i++) {
        if (m576Ice[i] == 0) {
            continue;
        }
        ice = M576_ICE(i);
        mdl = (s16)S32AT(ice, 4);
        home.x = F32AT(m576S5, 0x58 + i * 12);
        home.y = F32AT(m576S5, 0x5C + i * 12);
        home.z = F32AT(m576S5, 0x60 + i * 12);
        m576Ice[i]++;
        if (m576Ice[i] <= M576_WARN) {
            /* it slides over its place */
            f = m576Ice[i] / (f32)M576_WARN;
            f = f * f * (3.0f - 2.0f * f);
            pos.x = home.x + (m576IceTo[i].x - home.x) * f + ((m576Ice[i] & 2) ? 5.0f : -5.0f);
            pos.y = home.y;
            pos.z = home.z + (m576IceTo[i].z - home.z) * f;
            MgActorPosUpdate(ice, &pos);
        }
        else if (m576Ice[i] == M576_WARN + 1) {
            /* Bowser is there now? Then it waits for him to go */
            if (bpDist(m576IceTo[i].x - pb.pos.x, m576IceTo[i].z - pb.pos.z) < 170.0f) {
                m576Ice[i]--;
                continue;
            }
            F32AT(ice, 112) = 0.0f;
            F32AT(ice, 108) = 160.0f;
            MgActorColAttrReset(ice, 6);
            S32AT(m576S6, 0x40 + i * 4) = Mp5HuAudFXPlay(2362);
        }
        else if (m576Ice[i] < 1000) {
            /* 0 = the game has stopped it on the floor */
            if (F32AT(ice, 108) == 0.0f) {
                m576Ice[i] = 1000;
            }
            else if (m576Ice[i] > M576_WARN + 120) {
                m576Ice[i] = 1070;
            }
        }
        else if (m576Ice[i] == 1012) {
            MgActorColAttrSet(ice, 4); /* broken: nobody hurts himself on what is left */
        }
        else if (m576Ice[i] > 1070) {
            F32AT(ice, 108) = 0.0f;
            F32AT(ice, 112) = 0.0f;
            MgActorColAttrReset(ice, 2);
            MgActorColAttrSet(ice, 4);
            MgActorPosUpdate(ice, &home);
            Hu3DMotionTimeSet(mdl, 0.0f);
            Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
            m576Ice[i] = 0;
        }
    }
}

/* the computer: free crystals, then the heroes who have some */
static void m576Com(void)
{
    s32 i, mine = m576Count(M576_ME), ground = S32AT(m576Body, 132) & 0x407F;
    f32 x = pb.pos.x, z = pb.pos.z, d, dx, dy, dz, best = 1000000.0f;
    u32 a;

    for (i = 0; i < 5; i++) {
        if (M576_OWNER(i) == -1) {
            a = M576_GEM(i);
            d = bpDist(F32AT(a, 44) - pb.pos.x, F32AT(a, 52) - pb.pos.z) + m576Abs(F32AT(a, 48) - pb.pos.y);
            if (d < best) {
                best = d;
                x = F32AT(a, 44);
                z = F32AT(a, 52);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        a = U32AT(M576_P(i), 60);
        dx = F32AT(a, 44) - pb.pos.x;
        dy = F32AT(a, 48) - pb.pos.y;
        dz = F32AT(a, 52) - pb.pos.z;
        d = bpDist(dx, dz);
        if (d < 200.0f && m576Abs(dy) < 150.0f && S8AT(M576_P(i), 18) == 0) {
            if (m576PunchWait == 0 && frandmod(14) == 0) {
                bp.sx = dx / (d + 1.0f);
                bp.sz = dz / (d + 1.0f);
                bp.down = PAD_BUTTON_B;
                return;
            }
            if (m576Air == 1 && m576AirT > 12 && frandmod(8) == 0) {
                bp.down = PAD_BUTTON_A;
            }
        }
        d += m576Abs(dy) + (m576Count(i) ? 0.0f : 700.0f) + (mine >= 3 ? 0.0f : 150.0f);
        if (d < best) {
            best = d;
            x = F32AT(a, 44);
            z = F32AT(a, 52);
        }
    }
    dx = x - pb.pos.x;
    dz = z - pb.pos.z;
    d = bpDist(dx, dz);
    if (d > 12.0f) {
        bp.sx = dx / d;
        bp.sz = dz / d;
    }
    /* a wall: over it, or along it when that doesn't help */
    if (ground && d > 60.0f && bpDist(pb.pos.x - m576OldX, pb.pos.z - m576OldZ) < 2.5f) {
        if (++m576Stuck > 6 && (m576Stuck & 7) == 0) {
            bp.down = PAD_BUTTON_A;
        }
    }
    else if (ground && m576Stuck > 0 && (m576T & 3) == 0) {
        m576Stuck--;
    }
    if (m576Stuck > 40) {
        dx = bp.sx;
        bp.sx = -bp.sz;
        bp.sz = dx;
        if (m576Stuck > 90) {
            m576Stuck = 0;
        }
    }
    if (ground && frandmod(260) == 0) {
        bp.down = PAD_BUTTON_A;
    }
}

static void m576Play(void)
{
    s32 i, ground = S32AT(m576Body, 132) & 0x407F;
    f32 d, dx, dz, s, c;
    u32 a;

    bpPad();
    if (bp.com) {
        m576Com();
    }
    if (m576Safe > 0) {
        m576Safe--;
        pbShow(m576Safe == 0 || (m576Safe & 4));
    }
    if (m576PunchWait > 0) {
        m576PunchWait--;
    }
    if (m576ShakeWait > 0) {
        m576ShakeWait--;
    }
    if (m576NoPick > 0) {
        m576NoPick--;
    }
    for (i = 0; i < 4; i++) {
        MgPlayerAttrSet(M576_P(i), 4); /* a hero can't hurt a hero */
    }
    m576IceMove();
    d = bpDist(bp.sx, bp.sz);
    if (d > 1.0f) {
        bp.sx /= d;
        bp.sz /= d;
        d = 1.0f;
    }
    if (m576Stun > 0) {
        m576Stun--;
        d = 0.0f;
        bp.down = 0;
    }
    m576AirT++;
    if (m576Air == 0) {
        if (m576PunchT == 0 && (bp.down & PAD_BUTTON_B) && m576PunchWait == 0) {
            m576PunchT = 1;
            m576PunchWait = M576_PUNCH_WAIT;
            pbAct(BPM_PUNCH, 34, 16.0f, 1.5f);
            HuAudFXPlay(BOWSER_SE_GRUNT);
            if (d > 0.1f) {
                pb.rot = bpAngle(bp.sx, bp.sz);
            }
        }
        else if (m576PunchT == 0 && (bp.down & PAD_BUTTON_A) && ground) {
            m576Air = 1;
            m576AirT = 0;
            F32AT(m576Body, 112) = M576_JUMP;
            pbAct(BPM_PUNCH, 44, 14.0f, 1.0f);
        }
    }
    else if (m576Air == 1) {
        if ((bp.down & PAD_BUTTON_A) && m576AirT > 6) {
            m576Air = 2;
            m576AirT = 0;
        }
        else if (m576AirT > 6 && ground && F32AT(m576Body, 112) <= 0.0f) {
            m576Air = 0;
            omVibrate(0, 12, 4, 2);
            if (m576ShakeWait == 0) {
                m576ShakeWait = 100;
                m576Shake(1);
            }
        }
    }
    else if (m576Air == 2) {
        d = 0.0f;
        F32AT(m576Body, 112) = F32AT(m576Body, 108);
        if (m576AirT > 14) {
            m576Air = 3;
            m576AirT = 0;
            F32AT(m576Body, 112) = -1400.0f;
        }
    }
    else if (m576Air == 3) {
        d = 0.0f;
        if ((m576AirT > 1 && ground) || m576AirT > 90) {
            m576Air = 4;
            m576AirT = 0;
            m576Wave = 20;
            m576WaveAt = pb.pos;
            HuAudFXPlay(BOWSER_SE_ROAR);
            Mp5HuAudFXPlay(2363);
            for (i = 0; i < 4; i++) {
                a = U32AT(M576_P(i), 60);
                if (bpDist(F32AT(a, 44) - pb.pos.x, F32AT(a, 52) - pb.pos.z) < M576_FLOP_REACH && m576Abs(F32AT(a, 48) - 50.0f - pb.pos.y) < 130.0f) {
                    m576Hit(i, 2);
                }
            }
            m576ShakeWait = 100;
            m576Shake(3);
        }
    }
    else {
        d = 0.0f;
        if (m576AirT > 40) {
            m576Air = 0;
        }
    }
    if (m576PunchT > 0) {
        m576PunchT++;
        d = 0.0f;
        s = (f32)sin(pb.rot * 0.0174533f);
        c = (f32)cos(pb.rot * 0.0174533f);
        for (i = 0; i < 4 && m576PunchT > 7 && m576PunchT < 18; i++) {
            a = U32AT(M576_P(i), 60);
            dx = F32AT(a, 44) - pb.pos.x;
            dz = F32AT(a, 52) - pb.pos.z;
            if (bpDist(dx, dz) < M576_PUNCH_REACH && dx * s + dz * c > bpDist(dx, dz) * 0.5f && m576Abs(F32AT(a, 48) - 50.0f - pb.pos.y) < 170.0f) {
                m576Hit(i, 2);
            }
        }
        if (m576PunchT > 28) {
            m576PunchT = 0;
        }
    }
    if (d > 0.05f) {
        pb.rot += bpClamp(bpDiff(bpAngle(bp.sx, bp.sz), pb.rot), -16.0f, 16.0f);
        s = (bp.com ? M576_COM_SPEED : M576_SPEED) * (f32)sqrtf(d);
        dx = bpAngle(bp.sx, bp.sz);
        F32AT(m576Body, 104) = dx;
        F32AT(m576Body, 40) = s;
        if (pb.once == 0) {
            pbMotSet(BPM_WALK, 1, 0.0f, 0.6f + d);
        }
    }
    else if (pb.once == 0) {
        pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
    }
    m576OldX = pb.pos.x;
    m576OldZ = pb.pos.z;
    i = m576Count(M576_ME);
    BowserModeLiveInfo(0, i);
    BowserModeLiveInfo(1, 5 - i - m576Count(-1));
}

/* every frame, before the game moves its things. step: 0 before the start, 1 it runs, 2 it is over */
void m576_BowserFrame(s32 step)
{
    HuVecF pos;
    f32 tilt = 0.0f;

    if (!bpOn(576) || !m576Body) {
        return;
    }
    m576T++;
    if (m576Wave > 0) {
        m576Wave--;
    }
    if (m576Step < 3) {
        m576Step = step;
        MgActorPosGet(m576Body, &pos);
        if (pos.y < -900.0f) { /* he fell out of the cave: back in */
            pos.x = 0.0f;
            pos.y = 700.0f;
            pos.z = -560.0f;
            F32AT(m576Body, 112) = 0.0f;
            MgActorPosUpdate(m576Body, &pos);
        }
        pb.pos = pos;
        if (step == 1) {
            m576Play();
        }
        else if (step == 2) {
            pbShow(1);
        }
    }
    pbPut();
    if (m576Step < 3) {
        if (m576Air == 2) {
            tilt = 80.0f * bpClamp(m576AirT / 12.0f, 0.0f, 1.0f);
        }
        else if (m576Air == 3) {
            tilt = 80.0f;
        }
        else if (m576Air == 4) {
            tilt = 80.0f * bpClamp((40 - m576AirT) / 14.0f, 0.0f, 1.0f);
        }
        if (tilt > 0.0f && pb.mdl >= 0) {
            Hu3DModelRotSet(pb.mdl, tilt, pb.rot, 0.0f);
            Hu3DModelPosSet(pb.mdl, pb.pos.x, pb.pos.y + tilt * 0.6f, pb.pos.z);
        }
    }
}

/* 4448, the count: -1 = not this mode, 1 = the heroes have won, 0 = Bowser */
s32 m576_BowserResult(void)
{
    s32 i;

    if (!bpOn(576) || !m576Body) {
        return -1;
    }
    if (m576Step < 3) {
        m576Won = m576Count(M576_ME) >= 3;
        m576Step = 3;
        pb.once = 0;
        pb.rot = 0.0f;
        pb.pos.x = 0.0f;
        pb.pos.y = 0.0f;
        pb.pos.z = 130.0f;
        MgActorColAttrSet(m576Body, 6);
        if (m576Won) {
            pbShow(1);
            pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
            HuAudFXPlay(BOWSER_SE_LAUGH);
        }
        else {
            pbShow(0);
        }
    }
    for (i = 0; i < 4; i++) {
        U8AT(m576S6, 0x3C + i) = (u8)!m576Won;
    }
    if (!m576Won) {
        MgSeqWinnerSet(S16AT(M576_P(0), 2), S16AT(M576_P(1), 2), S16AT(M576_P(2), 2), S16AT(M576_P(3), 2));
    }
    return !m576Won;
}

#ifdef __cplusplus
}
#endif
