#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Flashfright (m726), Bowser and a Koopa Kid hunt four heroes in the dark.
 *
 * Kyle's design:
 *  - left stick: Bowser, a little slower than the heroes. A hero he walks into is caught;
 *  - right stick: the Koopa Kid, a little faster. He carries the flashlight. A hero in the light cannot move for 3
 *    seconds, mashing A makes it shorter. After that the light does nothing to him for 2 seconds;
 *  - light on a hero who is stunned or safe runs the battery down: it flickers after 1 second and is out after 3. It
 *    is dark for 5 seconds then. It charges again in 3 seconds when it shines on nobody like that;
 *  - Bowser wins when all four are caught, the heroes win when one of them is left after 30 seconds.
 * With no controller synced to the app the computer plays both.
 *
 * MP7's hunter object stays for its rules and the light, but his body is hidden: he is moved from here and the Kid is
 * drawn in his place. MP7 can make four players only, so the hunter gets a stand-in made here (m726Fake) with a
 * character nobody plays, and the hero of group 0 is the fourth real player. He is not on MP7's list (it has room for
 * four), so his start, his end and his computer are here. MP7's ghosts carry the other three off, he just fades.
 *
 * Read from the recompiled code (m726_recomp.c), s6 = its work: +0 the list the computer looks at (+28 places, +76
 *  turns, +92 which one: 0 = the hunter), +16 the flashlight (+28 place, +40 turn, +96 the 17 points it reaches, 24
 *  bytes each), s4 + 0x58 = 22 places to walk between, s4 + 0x160 = which ones are connected;
 *  a player: +16 model, +18 character, +20 seat, +24 which one, +36 MGPLAYER, +44 place, +56 turn, +68 not caught yet
 *  (1), +88 the light's cone.
 * Hooks in m726_recomp.c: 6448 (the fourth), CAD4 (the stand-in), D620 (every frame), DB70 (who is caught), 6E94 and
 * 7138 (how many), 6BF0 (start and end), E514 + EB80 + EF7C + 90A4 (the picture at the end), 9B60 (what the computer
 * is afraid of). */
#include "mp7/actman.h"
#include "mp7/mp7charmap.h"
#include "../m757Dll/bowser_body.h"
#define KID_MAX 1
#include "../m757Dll/bowser_kid.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_seat.h"

/* tuning (Kyle can change these after playtesting) */
#define BOWSER_SPEED 11.4f  /* a hero runs 12.9 */
#define KID_SPEED 14.2f
#define CATCH 135.0f
#define STUN 180
#define SAFE 120
#define MASH 9              /* frames an A press takes off */
#define BATTERY 180
#define FLICKER 60
#define DARK 300
#define LIGHT_LONG 300.0f
#define FOUR_X -470.0f
#define FOUR_Z -500.0f
#define NODES 22

typedef struct {
    MGPLAYER *player;
    s32 seat;
    s32 stun;
    s32 safe;
    s32 out;        /* 1 = caught, the fourth counts on */
    s32 lit;
    HuVecF pos;
} M726HERO;

typedef struct {
    s32 at;         /* the place he walks to, -1 = none yet */
    s32 last;
} M726WAY;

static s32 m726State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m726S4, m726S6;
static u32 m726Hunter;
static MGPLAYER m726Fake;
static M726HERO m726Hero[4];    /* 0 = the fourth, 1 to 3 as MP7 has them */
static M726WAY m726Way[3];      /* Bowser, the Kid, the fourth hero */
static MGACTOR *m726Body;
static s16 m726Mot[4];
static s32 m726Play;            /* 1 the game runs, 2 it is over, 3 the picture at the end */
static s32 m726Won;             /* Bowser */
static s32 m726Drain;
static s32 m726Off;
static s32 m726T;

s32 m726_BowserOn(void)
{
    if (m726State == 0) {
        m726State = BowserModeMp7Take(726) ? 1 : -1;
        if (m726State > 0) {
            bsInit();
        }
    }
    return m726State > 0;
}

s32 m726_BowserHunter(u32 player)
{
    return m726_BowserOn() && U32AT(player, 24) == 0;
}

/* only bodies like a player's own push */
static int m726Narrow(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    return b->type == 0;
}

static int m726NoBody(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    return 0;
}

/* CAD4, in place of MgPlayerCreate for the hunter */
u32 m726_BowserKid(u32 hunter, u32 param)
{
    MGACTOR_PARAM own;
    s32 i, j;
    s16 mdl;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 4 && GWPlayerCfg[j].character != i; j++) {
        }
        if (j == 4) {
            break;
        }
    }
    m726Hunter = hunter;
    memset(&own, 0, sizeof(own));
    own.height = F32AT(param, 0);
    own.radius = F32AT(param, 4);
    own.param = S32AT(param, 8);
    own.type = S32AT(param, 12);
    own.attr = U32AT(param, 20);
    own.correctHookParam = S32AT(param, 24);
    own.type = 5;
    own.narrowHook = m726NoBody;
    own.correctHook = NULL;
    memset(&m726Fake, 0, sizeof(m726Fake));
    m726Fake.charNo = Mp7ChrToGame((s16)i);
    mdl = CharModelCreate(m726Fake.charNo, 8);
    m726Fake.actor = MgActorCreate(&own, mdl);
    return PpcEraPlayerFromNative(&m726Fake);
}

/* E514 and EB80: MgPlayerDespawn, which is not for the stand-in */
void m726_BowserGone(u32 player)
{
    if (PpcEraPlayerToNative(player) == &m726Fake) {
        MgPlayerDespawnSet(m726Fake.actor);
    }
    else {
        MgPlayerDespawn(PpcEraPlayerToNative(player));
    }
}

static void m726Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i, k;
    f32 a;

    if (m726Play != 1) {
        return;
    }
    bdBegin(mtx, 0);
    if (m726Drain > 0 || m726Off > 0) {
        if (m726Off > 0) {
            bdBar(mtx, kid[0].pos.x, 190.0f, kid[0].pos.z, 120.0f, 15.0f, 1.0f - m726Off / (f32)DARK, 120, 120, 130);
        }
        else {
            bdBar(mtx, kid[0].pos.x, 190.0f, kid[0].pos.z, 120.0f, 15.0f, 1.0f - m726Drain / (f32)BATTERY, 255, 220, 60);
        }
    }
    bdBegin(mtx, 1);
    for (i = 0; i < 4; i++) {
        if (m726Hero[i].out) {
            if (i == 0 && m726Hero[0].out < 60) {
                bdColor(190, 210, 255, 180 - m726Hero[0].out * 3);
                bdBall(mtx, m726Hero[0].pos.x, m726Hero[0].pos.y + 60.0f + m726Hero[0].out * 5.0f, m726Hero[0].pos.z, 45.0f);
            }
            continue;
        }
        if (m726Hero[i].stun > 0) {
            bdColor(255, 235, 90, 230);
            for (k = 0; k < 5; k++) {
                a = m726T * 0.12f + k * 1.2566f;
                bdBall(mtx, m726Hero[i].pos.x + 48.0f * (f32)sin(a), m726Hero[i].pos.y + 165.0f, m726Hero[i].pos.z + 48.0f * (f32)cos(a), 9.0f);
            }
        }
        else if (m726Hero[i].safe > 0) {
            bdColor(90, 190, 255, 60 + (m726Hero[i].safe & 8) * 8);
            bdRing(m726Hero[i].pos.x, m726Hero[i].pos.y + 4.0f, m726Hero[i].pos.z, 62.0f, 76.0f);
        }
    }
}

/* 6448, after MP7 made its four */
void m726_BowserSetup(u32 s4, u32 s6)
{
    MGACTOR_PARAM own;
    MGPLAYER *hero;
    HuVecF pos;
    s16 mdl;

    m726S4 = s4;
    m726S6 = s6;
    memset(&own, 0, sizeof(own));
    own.height = 150.0f;
    own.radius = 60.0f;
    own.param = bs.seat;
    own.narrowHook = m726Narrow;
    hero = MgPlayerCreate(bs.seat, &own, 8, 1, MGPLAYER_ACTFLAG_WALK, NULL);
    m726Hero[0].player = hero;
    m726Hero[0].seat = bs.seat;
    if (hero != NULL) {
        mdl = hero->actor->mdlId;
        Hu3DModelShadowSet(mdl);
        Hu3DModelLayerSet(mdl, 4);
        MgActorColMaskSet(hero->actor, 1);
        MgPlayerAttrSet(hero, MGPLAYER_ATTR_COMSTK | MGPLAYER_ATTR_MOVEOFF);
        m726Mot[0] = Mp7CharMotionCreate(hero->charNo, 0xB00000);
        m726Mot[1] = Mp7CharMotionCreate(hero->charNo, 0xB00022);
        m726Mot[2] = Mp7CharMotionCreate(hero->charNo, 0xB00006);
        pos.x = FOUR_X;
        pos.y = 0.0f;
        pos.z = FOUR_Z;
        MgActorPosSet(hero->actor, &pos);
        m726Hero[0].pos = pos;
    }
    bbCreate(0.8f, BOWSER_SPEED, 0);
    bbStepSet(BBS_OFF);
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    Hu3DModelLayerSet(bb.mdl, 4);
    own.height = 200.0f;
    own.radius = 72.0f;
    own.param = 9;
    own.type = 5;
    own.narrowHook = m726NoBody;
    m726Body = MgActorCreate(&own, bb.mdl);
    MgActorColMaskSet(m726Body, 1);
    pos.x = 190.0f;
    pos.y = 0.0f;
    pos.z = 600.0f;
    MgActorPosSet(m726Body, &pos);
    MgActorRotYSet(m726Body, 180.0f);
    bb.pos = pos;
    bb.rot = 180.0f;
    kidCreate(1, 0.8f);
    if (kid[0].mdl >= 0) {
        Hu3DModelLayerSet(kid[0].mdl, 4);
        kidShow(0, 1);
    }
    kid[0].rot = 180.0f;
    bdCreate(m726Draw, 5, 1);
    m726Way[0].at = m726Way[1].at = m726Way[2].at = -1;
    OSReport("m726 bowser: hero %d is the fourth\n", bs.seat);
}

/* 6BF0: 1 = the game starts, 2 = it is over */
void m726_BowserPlay(s32 on)
{
    s32 i;

    m726Play = on;
    for (i = 0; i < 4; i++) {
        if (m726Hero[i].player == NULL || m726Hero[i].out) {
            continue;
        }
        if (on == 1) {
            MgPlayerAttrReset(m726Hero[i].player, MGPLAYER_ATTR_COMSTK | MGPLAYER_ATTR_MOVEOFF);
        }
        else {
            MgPlayerAttrSet(m726Hero[i].player, MGPLAYER_ATTR_COMSTK | MGPLAYER_ATTR_MOVEOFF);
        }
    }
}

/* ---- the places to walk between ---- */

static void m726Node(s32 i, HuVecF *pos)
{
    *pos = VECAT(m726S4, 0x58 + i * 12);
}

static s32 m726Next(s32 i, s32 k)
{
    return k < 7 ? S32AT(m726S4, 0x160 + i * 28 + k * 4) : -1;
}

static s32 m726Near(f32 x, f32 z)
{
    s32 i, best = 0;
    f32 d, dist = 100000.0f;
    HuVecF pos;

    for (i = 0; i < NODES; i++) {
        m726Node(i, &pos);
        d = bbDist(pos.x - x, pos.z - z);
        if (d < dist) {
            dist = d;
            best = i;
        }
    }
    return best;
}

/* the stick toward a spot, around the walls */
static void m726Walk(M726WAY *way, HuVecF *from, f32 x, f32 z, f32 *sx, f32 *sz)
{
    s8 far[NODES], list[NODES];
    s32 i, k, n, num, goal;
    HuVecF pos;
    f32 d;

    *sx = *sz = 0.0f;
    d = bbDist(x - from->x, z - from->z);
    if (d < 240.0f) {
        way->at = -1;
        if (d > 5.0f) {
            *sx = (x - from->x) / d;
            *sz = (z - from->z) / d;
        }
        return;
    }
    goal = m726Near(x, z);
    if (way->at < 0) {
        way->at = m726Near(from->x, from->z);
    }
    m726Node(way->at, &pos);
    if (bbDist(pos.x - from->x, pos.z - from->z) < 70.0f && way->at != goal) {
        for (i = 0; i < NODES; i++) {
            far[i] = 99;
        }
        far[goal] = 0;
        list[0] = goal;
        for (i = 0, num = 1; i < num; i++) {
            for (k = 0; (n = m726Next(list[i], k)) >= 0; k++) {
                if (far[n] == 99) {
                    far[n] = far[list[i]] + 1;
                    list[num++] = n;
                }
            }
        }
        goal = way->at;
        for (k = 0; (n = m726Next(way->at, k)) >= 0; k++) {
            if (far[n] < far[goal]) {
                goal = n;
            }
        }
        way->at = goal;
        m726Node(way->at, &pos);
    }
    d = bbDist(pos.x - from->x, pos.z - from->z);
    if (d > 5.0f) {
        *sx = (pos.x - from->x) / d;
        *sz = (pos.z - from->z) / d;
    }
}

/* the fourth hero by himself: away from both */
static void m726FourCom(void)
{
    M726WAY *way = &m726Way[2];
    M726HERO *hero = &m726Hero[0];
    s32 k, n, best;
    HuVecF pos;
    f32 d, e, most = -1.0f;

    if (way->at < 0) {
        way->at = m726Near(hero->pos.x, hero->pos.z);
    }
    m726Node(way->at, &pos);
    if (bbDist(pos.x - hero->pos.x, pos.z - hero->pos.z) < 75.0f || m726T % 45 == 0) {
        best = way->at;
        n = way->at;
        for (k = -1; n >= 0; n = m726Next(way->at, ++k)) {
            m726Node(n, &pos);
            d = bbDist(pos.x - bb.pos.x, pos.z - bb.pos.z);
            e = bbDist(pos.x - kid[0].pos.x, pos.z - kid[0].pos.z);
            d = (d < e ? d : e) + frandmod(160);
            if (d > most) {
                most = d;
                best = n;
            }
        }
        way->at = best;
        m726Node(way->at, &pos);
    }
    d = bbDist(pos.x - hero->pos.x, pos.z - hero->pos.z);
    if (d < 40.0f) {
        MgPlayerPadSet(hero->player, 0, 0, 0, 0);
    }
    else {
        MgPlayerPadSet(hero->player, (s32)((pos.x - hero->pos.x) / d * 60.0f), (s32)((hero->pos.z - pos.z) / d * 60.0f), 0, 0);
    }
}

/* ---- the two hunters ---- */

static s32 m726Aim(HuVecF *from, s32 light)
{
    s32 i, best = -1;
    f32 d, dist = 100000.0f;

    for (i = 0; i < 4; i++) {
        if (m726Hero[i].out || m726Hero[i].player == NULL) {
            continue;
        }
        d = bbDist(m726Hero[i].pos.x - from->x, m726Hero[i].pos.z - from->z);
        if (light && (m726Hero[i].stun || m726Hero[i].safe)) {
            d += 5000.0f;
        }
        if (!light && m726Hero[i].stun > 30) {
            d *= 0.35f;
        }
        if (d < dist) {
            dist = d;
            best = i;
        }
    }
    return best;
}

/* the light's test is MP7's: near, in front, and not behind a wall */
static s32 m726InLight(HuVecF *pos)
{
    u32 flash = U32AT(m726S6, 16);
    f32 px = F32AT(flash, 28), pz = F32AT(flash, 36), a, vx, vz, x, z, t;
    s32 i;

    x = pos->x - px;
    z = pos->z - pz;
    a = bbDiff(bbAngle(x, z), F32AT(flash, 40));
    if (bbDist(x, z) >= LIGHT_LONG || a > 20.0f || a < -20.0f) {
        return 0;
    }
    for (i = 0; i < 17; i++) {
        vx = F32AT(U32AT(flash, 96), i * 24);
        vz = F32AT(U32AT(flash, 96), i * 24 + 8);
        t = vx * vx + vz * vz;
        if (t < 1.0f) {
            continue;
        }
        t = (x * vx + z * vz) / t;
        if (t >= 0.0f && t <= 1.0f && bbDist(x - vx * t, z - vz * t) <= 60.0f) {
            return 1;
        }
    }
    return 0;
}

static void m726Freeze(M726HERO *hero, s32 on)
{
    if (on) {
        MgPlayerAttrSet(hero->player, MGPLAYER_ATTR_COMSTK | MGPLAYER_ATTR_MOVEOFF);
    }
    else {
        MgPlayerAttrReset(hero->player, MGPLAYER_ATTR_COMSTK | MGPLAYER_ATTR_MOVEOFF);
    }
}

static void m726Heroes(s32 dark)
{
    s32 i, drain = 0;
    M726HERO *hero;

    for (i = 0; i < 4; i++) {
        hero = &m726Hero[i];
        if (hero->player == NULL) {
            continue;
        }
        if (hero->out) {
            if (i == 0) {
                hero->out++;
                if (hero->out == 50) {
                    Hu3DModelAttrSet(hero->player->actor->mdlId, HU3D_ATTR_DISPOFF);
                }
            }
            continue;
        }
        MgActorPosGet(hero->player->actor, &hero->pos);
        hero->lit = !dark && m726InLight(&hero->pos);
        if (hero->stun > 0) {
            hero->stun--;
            if (GWPlayerCfg[hero->seat].iscom) {
                hero->stun -= frandmod(9) == 0 ? MASH : 0;
            }
            else if (HuPadBtnDown[hero->player->padNo] & PAD_BUTTON_A) {
                hero->stun -= MASH;
            }
            if (hero->stun <= 0) {
                hero->stun = 0;
                hero->safe = SAFE;
                m726Freeze(hero, 0);
            }
            drain |= hero->lit;
        }
        else if (hero->safe > 0) {
            hero->safe--;
            drain |= hero->lit;
        }
        else if (hero->lit) {
            hero->stun = STUN;
            m726Freeze(hero, 1);
            Mp7HuAudFXPlay(1470);
            omVibrate((s16)hero->seat, 12, 6, 6);
        }
    }
    if (m726Off > 0) {
        if (--m726Off == 0) {
            m726Drain = 0;
        }
    }
    else if (drain) {
        if (++m726Drain >= BATTERY) {
            m726Off = DARK;
        }
    }
    else if (m726Drain > 0) {
        m726Drain--;
    }
}

/* DB70: one of MP7's three; TRUE = Bowser has him */
s32 m726_BowserTeam(u32 player)
{
    M726HERO *hero = &m726Hero[U32AT(player, 24) & 3];

    hero->player = PpcEraPlayerToNative(U32AT(player, 36));
    hero->seat = S32AT(player, 20);
    if (m726Play != 1 || hero->out || bbDist(F32AT(player, 44) - bb.pos.x, F32AT(player, 52) - bb.pos.z) > CATCH) {
        return 0;
    }
    hero->out = 1;
    boOut(1 << hero->seat);
    hero->stun = hero->safe = 0;
    OSReport("m726 bowser: hero %d is caught\n", hero->seat);
    return 1;
}

static void m726FourCatch(void)
{
    M726HERO *hero = &m726Hero[0];

    if (hero->player == NULL || hero->out || bbDist(hero->pos.x - bb.pos.x, hero->pos.z - bb.pos.z) > CATCH) {
        return;
    }
    hero->out = 1;
    boOut(1 << hero->seat);
    hero->stun = hero->safe = 0;
    MgPlayerDespawn(hero->player);
    CharMotionShiftSet(hero->player->charNo, m726Mot[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    CharFXPlay(hero->player->charNo, 0x123);
    omVibrate((s16)hero->seat, 24, 12, 0);
    OSReport("m726 bowser: hero %d is caught\n", hero->seat);
}

/* one frame of a hunter: his actor goes, the walls stop it */
static void m726Go(MGACTOR *actor, HuVecF *pos, f32 *rot, f32 sx, f32 sz, f32 speed)
{
    f32 mag = bbDist(sx, sz);
    HuVecF vel;

    if (mag > 1.0f) {
        sx /= mag;
        sz /= mag;
    }
    if (mag > 0.05f) {
        *rot += bbDiff(bbAngle(sx, sz), *rot) * 0.3f;
    }
    vel.x = sx * speed;
    vel.y = 0.0f;
    vel.z = sz * speed;
    MgActorVelSet(actor, &vel);
    MgActorRotYSet(actor, *rot);
    MgActorPosGet(actor, pos);
}

/* D620 for the hunter, every frame, in place of his controller */
void m726_BowserMain(void)
{
    u32 flash = U32AT(m726S6, 16), cone = U32AT(m726Hunter, 88);
    s32 i, k, dark;
    f32 kx = 0.0f, kz = 0.0f;

    m726T++;
    Hu3DModelAttrSet(S16AT(m726Hunter, 16), HU3D_ATTR_DISPOFF);
    if (m726Play == 1) {
        bbPadRead();
        if (bb.com) {
            i = m726Aim(&bb.pos, 0);
            if (i >= 0) {
                m726Walk(&m726Way[0], &bb.pos, m726Hero[i].pos.x, m726Hero[i].pos.z, &bb.sx, &bb.sz);
            }
            i = m726Aim(&kid[0].pos, 1);
            if (i >= 0) {
                m726Walk(&m726Way[1], &kid[0].pos, m726Hero[i].pos.x, m726Hero[i].pos.z, &kx, &kz);
            }
        }
        else if (bowserPadSubX > 12 || bowserPadSubX < -12 || bowserPadSubY > 12 || bowserPadSubY < -12) {
            kx = bowserPadSubX / 60.0f;
            kz = -bowserPadSubY / 60.0f;
        }
        m726Go(m726Body, &bb.pos, &bb.rot, bb.sx, bb.sz, BOWSER_SPEED);
        bbMotSet(bbDist(bb.sx, bb.sz) > 0.05f ? BBM_WALK : BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.5f);
        m726Go(m726Fake.actor, &kid[0].pos, &kid[0].rot, kx, kz, KID_SPEED);
        if (bbDist(kx, kz) > 0.05f || kid[0].hop > 0.0f) {
            kid[0].hop += 0.07f;
            if (kid[0].hop >= 1.0f) {
                kid[0].hop = 0.0f;
            }
        }
        if (GWPlayerCfg[bs.seat].iscom && m726Hero[0].player != NULL && !m726Hero[0].out) {
            m726FourCom();
        }
        dark = m726Off > 0 || (m726Drain > FLICKER && (m726T / 3 & 1));
        m726Heroes(m726Off > 0);
        m726FourCatch();
    }
    else if (m726Play < 3) {
        bb.sx = bb.sz = 0.0f;
        m726Go(m726Body, &bb.pos, &bb.rot, 0.0f, 0.0f, 0.0f);
        m726Go(m726Fake.actor, &kid[0].pos, &kid[0].rot, 0.0f, 0.0f, 0.0f);
        if (m726Play == 0) {
            /* MP7 walks him in */
            kid[0].pos.x = F32AT(m726Hunter, 44);
            kid[0].pos.y = F32AT(m726Hunter, 48);
            kid[0].pos.z = F32AT(m726Hunter, 52);
            kid[0].rot = F32AT(m726Hunter, 60);
        }
        else {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        dark = 0;
    }
    else {
        dark = 1;
    }
    kidPut(0);
    if (cone != 0) {
        if (dark || m726Play == 0) {
            Hu3DModelAttrSet(S16AT(cone, 0), HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrReset(S16AT(cone, 0), HU3D_ATTR_DISPOFF);
        }
    }
    if (dark && flash != 0) {
        F32AT(flash, 28) = 0.0f;
        F32AT(flash, 32) = -6000.0f;
        F32AT(flash, 36) = 0.0f;
    }
    for (i = k = 0; i < 4; i++) {
        k |= m726Hero[i].out ? 0 : 1 << m726Hero[i].seat;
    }
    BowserModeLiveInfo(0, m726Off > 0 ? 0 : 100 - m726Drain * 100 / BATTERY);
    BowserModeLiveInfo(1, (m726Off + 59) / 60);
    BowserModeLiveInfo(2, k);
    BowserModeLiveInfo(3, (m726Hero[0].stun > 0) + (m726Hero[1].stun > 0) + (m726Hero[2].stun > 0) + (m726Hero[3].stun > 0));
    if (m726T % 120 == 0) {
        OSReport("m726 bowser: at %d %d, kid %d %d, battery %d, in %x\n", (s32)bb.pos.x, (s32)bb.pos.z, (s32)kid[0].pos.x, (s32)kid[0].pos.z, m726Drain, k);
    }
}

/* the light is off now: D620 has just put it into the Kid's hand */
void m726_BowserLight(void)
{
    u32 flash = U32AT(m726S6, 16);

    if (flash != 0 && m726Play == 1 && (m726Off > 0 || (m726Drain > FLICKER && (m726T / 3 & 1)))) {
        F32AT(flash, 32) = -6000.0f;
    }
}

/* 6E94 and 7138: MP7's three count as caught only when the fourth is too */
s32 m726_BowserAll(s32 three)
{
    if (three >= 3 && (m726Hero[0].out || m726Hero[0].player == NULL)) {
        return 3;
    }
    return three > 2 ? 2 : three;
}

/* EB80 for the hunter: the picture at the end */
void m726_BowserPose(s32 caught)
{
    HuVecF pos;
    MGPLAYER *hero = m726Hero[0].player;

    m726Play = 3;
    m726Won = caught == 3;
    MgPlayerDespawnSet(m726Body);
    bb.pos.x = 0.0f;
    bb.pos.y = 0.0f;
    bb.pos.z = 300.0f;
    bb.rot = 0.0f;
    bbPut();
    bbShow(m726Won);
    bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    kid[0].pos.x = m726Won ? 210.0f : 0.0f;
    kid[0].pos.y = 0.0f;
    kid[0].pos.z = 330.0f;
    kid[0].rot = 0.0f;
    kid[0].hop = 0.0f;
    if (hero != NULL) {
        MgPlayerDespawnSet(hero->actor);
        MgPlayerAttrSet(hero, MGPLAYER_ATTR_PAUSE);
        pos.x = 300.0f;
        pos.y = 0.0f;
        pos.z = -300.0f;
        Hu3DModelAttrReset(hero->actor->mdlId, HU3D_ATTR_DISPOFF);
        Hu3DModelPosSetV(hero->actor->mdlId, &pos);
        Hu3DModelRotSet(hero->actor->mdlId, 0.0f, 0.0f, 0.0f);
        CharMotionSet(hero->charNo, m726Mot[m726Won ? 1 : 0]);
        Hu3DModelAttrSet(hero->actor->mdlId, HU3D_MOTATTR_LOOP);
    }
}

/* EF7C for the hunter: the heroes cheer. TRUE = the fourth has won too */
s32 m726_BowserCheer(void)
{
    if (m726Won || m726Hero[0].player == NULL) {
        return 0;
    }
    CharMotionShiftSet(m726Hero[0].player->charNo, m726Mot[2], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    return 1;
}

s32 m726_BowserSeat(void)
{
    return m726Hero[0].seat;
}

/* EB80 and 90A4: the three stand a step to the left, there are four now */
f32 m726_BowserShift(f32 x)
{
    return x - 100.0f;
}

/* 9B60: MP7's computer runs from the hunter; that is whoever of the two is nearer to a hero */
void m726_BowserDanger(u32 list)
{
    s32 i;
    f32 a, b, bowser = 100000.0f, helper = 100000.0f;

    if (m726Play != 1) {
        return;
    }
    for (i = 1; i < 4; i++) {
        if (m726Hero[i].out || !GWPlayerCfg[m726Hero[i].seat].iscom) {
            continue;
        }
        a = bbDist(m726Hero[i].pos.x - bb.pos.x, m726Hero[i].pos.z - bb.pos.z);
        b = bbDist(m726Hero[i].pos.x - kid[0].pos.x, m726Hero[i].pos.z - kid[0].pos.z);
        bowser = a < bowser ? a : bowser;
        helper = b < helper ? b : helper;
    }
    if (bowser < helper) {
        F32AT(list, 28) = bb.pos.x;
        F32AT(list, 36) = bb.pos.z;
        F32AT(list, 76) = bb.rot;
    }
}

#ifdef __cplusplus
}
#endif
