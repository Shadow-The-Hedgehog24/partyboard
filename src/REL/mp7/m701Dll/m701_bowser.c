#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-16): Catchy Tunes (m701, 4 players), Bowser sits on the music.
 *
 * The heroes collect the five symbols that fall from the sky, as in MP7, but for the team: when one hero has all five,
 * all heroes win. The five symbols also hang at the top of the picture. Bowser picks one with the stick (left and right;
 * up and down moves the spot where he will land to the back or the front) and drops with A. A shadow shows the spot
 * first. A hero under him is out. While he is down, five seconds, that symbol does not fall, and B or the triggers
 * breathe fire where the stick points: two seconds of stun. Then he jumps back up, and two seconds later he can drop
 * again, but not on the same symbol. The game lasts 60 seconds (MP7: 30); when the time is over Bowser wins. With no
 * controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m701_recomp.c, C++):
 *  G = the word at m701_s6 + 8: hero i at G + 32 + 28 i: place, +16 the symbols he has (all five = 0x11111), +26 he won;
 *   G + 148 how many won;
 *  a falling symbol: +20 its model (the number is the s16 there), +36 place, +80 where it began to fall, +96 its kind
 *   1-5, +108 the model of its shadow;
 *  a hero's object: +24 the player, +92 his MGPLAYER.
 * Hooks in m701_recomp.c: m701_BowserHero (B564), m701_BowserNote (512C), m701_BowserOver (7B7C), m701_BowserTime (D184),
 * m701_BowserSetup (77E4), m701_BowserMain (7894), m701_BowserResult (78D0). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 1.0f
#define KINDS 5
#define COLUMN 150.0f    /* between the columns of two symbols */
#define BACK -200.0f
#define FRONT 230.0f
#define WARN 45          /* frames of shadow before he falls */
#define FALL 18
#define DOWN 300
#define RISE 30
#define PERCH 120        /* until the next drop */
#define SQUASH 105.0f
#define BODY 85.0f
#define FIRE_FRAMES 36
#define FIRE_COOL 120
#define FIRE_FAR 340.0f
#define FIRE_WIDE 28.0f
#define FIRE_STUN 120
#define NOTES 16

#define ST_PERCH 0
#define ST_WARN 1
#define ST_FALL 2
#define ST_DOWN 3
#define ST_RISE 4
#define ST_END 5

extern u8 m701_GwPlayer7[];

static s32 m701State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m701S6;
static s32 m701Step;
static s32 m701T;
static s32 m701Pick;     /* the symbol he hangs at, 0-4 */
static s32 m701Last;     /* the symbol of his last drop, -1 none */
static s32 m701Stop;     /* the symbol that does not fall now, -1 none */
static s32 m701Rep;
static s32 m701Fire;     /* frames left of the fire */
static s32 m701FireCool;
static s32 m701FireHit;
static s32 m701Out;      /* bits: the heroes that are out */
static s32 m701Won;
static s32 m701Play;
static s32 m701Clock;
static s32 m701Wait;     /* the computer */
static f32 m701Z;        /* where he lands */
static f32 m701Floor;
static f32 m701Top;      /* how high the symbols hang */
static MGPLAYER *m701Hero[4];
static s16 m701Icon[KINDS];
static u32 m701Note[NOTES];
static u8 m701Kept[NOTES]; /* 0 falls, 1 kept back, +2 its model was to be seen, +4 its shadow was */

s32 m701_BowserOn(void)
{
    if (m701State == 0) {
        m701State = BowserModeMp7Take(701) ? 1 : -1;
    }
    return m701State > 0;
}

/* B564: a hero is made */
void m701_BowserHero(s32 no, u32 hero)
{
    if (m701_BowserOn() && no >= 0 && no < 4) {
        m701Hero[no] = PpcEraPlayerToNative(hero);
    }
}

static f32 m701Column(s32 pick)
{
    return (pick - 2) * COLUMN;
}

static f32 m701Ground(f32 x, f32 z)
{
    HuVecF top, bottom;
    MGACTOR_COLMAP_POLY poly;

    top.x = bottom.x = x;
    top.z = bottom.z = z;
    top.y = 600.0f;
    bottom.y = -200.0f;
    if (MgActorColMapPolyGet(&top, &bottom, 0xFFFFFFFF, &poly)) {
        return poly.pos.y;
    }
    return 70.0f;
}

/* where the top of the picture is in the plane z = BACK */
static f32 m701TopGet(void)
{
    HU3DCAMERA *cam = &Hu3DCamera[0];
    f32 dy = cam->target.y - cam->pos.y;
    f32 dz = cam->target.z - cam->pos.z;
    f32 len = bbDist(dy, dz);
    f32 up, y, z;

    if (len < 1.0f) {
        return 700.0f;
    }
    dy /= len;
    dz /= len;
    up = 0.66f * (f32)(sin(cam->fov * 0.5 * 0.01745329) / cos(cam->fov * 0.5 * 0.01745329));
    y = dy - dz * up; /* the direction to a point near the top, the camera looks to -z */
    z = dz + dy * up;
    if (z > -0.05f) {
        return 700.0f;
    }
    y = cam->pos.y + y * (BACK - cam->pos.z) / z;
    return y < 350.0f ? 350.0f : (y > 1100.0f ? 1100.0f : y);
}

static void m701Draw(HU3DMODEL *model, Mtx mtx)
{
    f32 x, s, c, p;
    s32 i;

    if (!m701Play) {
        return;
    }
    x = m701Column(m701Pick);
    bdBegin(mtx, 0);
    if (m701Step == ST_WARN || m701Step == ST_FALL) {
        p = m701Step == ST_FALL ? 1.0f : 0.35f + 0.65f * m701T / WARN;
        bdColor(0, 0, 0, 150);
        bdDisc(x, m701Floor + 4.0f, m701Z, SQUASH * p, 0.0f);
        bdColor(255, 40, 20, (m701T & 7) < 4 ? 220 : 90);
        bdRing(x, m701Floor + 5.0f, m701Z, SQUASH, SQUASH + 14.0f);
    }
    if (m701Fire > 0) {
        bdBegin(mtx, 1);
        s = (f32)sin(bb.rot * 0.01745329);
        c = (f32)cos(bb.rot * 0.01745329);
        for (i = 0; i < 9; i++) {
            p = ((i * 4 + (FIRE_FRAMES - m701Fire) * 3) % 36) / 36.0f;
            bdFireball(mtx, bb.pos.x + s * (60.0f + p * (FIRE_FAR - 60.0f)), bb.pos.y + 130.0f - 70.0f * p,
                bb.pos.z + c * (60.0f + p * (FIRE_FAR - 60.0f)), 22.0f + 62.0f * p, m701Clock + i * 5);
        }
    }
}

/* 77E4, when everything is made */
void m701_BowserSetup(u32 s6)
{
    s32 i;

    if (!m701_BowserOn()) {
        return;
    }
    m701S6 = s6;
    m701Pick = 2;
    m701Last = m701Stop = -1;
    m701Wait = 90;
    for (i = 0; i < KINDS; i++) {
        m701Icon[i] = -1;
    }
    bbCreate(SCALE, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bbShow(0);
    bdCreate(m701Draw, 5, 1);
}

/* 512C, every frame for each symbol that falls: TRUE = it is kept back */
s32 m701_BowserNote(u32 note)
{
    s32 i, kind, mdl, shadow, free = -1;

    if (m701State <= 0) {
        return 0;
    }
    for (i = 0; i < NOTES; i++) {
        if (m701Note[i] == note) {
            break;
        }
        if (m701Note[i] == 0 && free < 0) {
            free = i;
        }
    }
    kind = S32AT(note, 96) - 1;
    mdl = S16AT(U32AT(note, 20), 0);
    shadow = S16AT(note, 108);
    if (i >= NOTES) {
        if (free < 0) {
            return 0;
        }
        i = free;
        m701Note[i] = note;
        m701Kept[i] = 0;
    }
    if (kind >= 0 && kind < KINDS && m701Icon[kind] < 0 && mdl >= 0 && m701Play) {
        /* the same symbol hangs at the top */
        m701Icon[kind] = Hu3DModelLink(mdl);
        if (m701Icon[kind] >= 0) {
            Hu3DModelAttrReset(m701Icon[kind], HU3D_ATTR_DISPOFF);
            Hu3DModelLayerSet(m701Icon[kind], 4);
        }
    }
    if (kind == m701Stop && m701Stop >= 0) {
        if (!m701Kept[i]) {
            m701Kept[i] = 1;
            if (mdl >= 0 && !(Hu3DData[mdl].attr & HU3D_ATTR_DISPOFF)) {
                m701Kept[i] |= 2;
                Hu3DModelAttrSet(mdl, HU3D_ATTR_DISPOFF);
            }
            if (shadow >= 0 && !(Hu3DData[shadow].attr & HU3D_ATTR_DISPOFF)) {
                m701Kept[i] |= 4;
                Hu3DModelAttrSet(shadow, HU3D_ATTR_DISPOFF);
            }
        }
        return 1;
    }
    if (m701Kept[i]) {
        /* it falls again, from the top */
        F32AT(note, 40) = 1200.0f + frandmod(250);
        F32AT(note, 80) = F32AT(note, 40);
        if (m701Kept[i] & 2) {
            Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
        }
        if (m701Kept[i] & 4) {
            Hu3DModelAttrReset(shadow, HU3D_ATTR_DISPOFF);
        }
        m701Kept[i] = 0;
    }
    return 0;
}

static s32 m701Has(s32 no)
{
    s32 i, n = 0;
    u32 mask = U32AT(U32AT(m701S6, 8), 32 + no * 28 + 16);

    for (i = 0; i < KINDS; i++) {
        n += (mask >> (i * 4)) & 1;
    }
    return n;
}

static void m701HeroOut(s32 no)
{
    MGPLAYER *hero = m701Hero[no];

    m701Out |= 1 << no;
    CharFXPlay(hero->charNo, 0x123);
    omVibrate(hero->playerNo, 20, 12, 0);
    Hu3DModelAttrSet(hero->actor->mdlId, HU3D_ATTR_DISPOFF);
    MgPlayerDespawn(hero);
    hero->actor->pos.y = -4000.0f; /* the symbols don't find him there */
    BowserModeHeroOut(no);
    OSReport("catchy tunes: hero %d is out\n", no);
}

static void m701Com(void)
{
    s32 i, best = -1, n, top = -1;
    f32 dx, dz, d;

    if (m701Step == ST_PERCH && m701T >= PERCH) {
        if (m701Wait > 0) {
            m701Wait--;
        }
        for (i = 0; i < 4; i++) {
            if (!(m701Out & (1 << i)) && m701Hero[i]) {
                n = m701Has(i) * 4 + ((m701Clock / 240 + i) & 3);
                if (n > top) {
                    top = n;
                    best = i;
                }
            }
        }
        if (best >= 0) {
            dx = m701Hero[best]->actor->pos.x - m701Column(m701Pick);
            dz = m701Hero[best]->actor->pos.z - m701Z;
            bb.sx = dx > COLUMN * 0.6f ? 1.0f : (dx < -COLUMN * 0.6f ? -1.0f : 0.0f);
            bb.sz = dz > 25.0f ? 1.0f : (dz < -25.0f ? -1.0f : 0.0f);
            if (m701Wait == 0 && bb.sx == 0.0f && bb.sz == 0.0f) {
                bb.btn = PAD_BUTTON_A;
                m701Wait = 30 + frandmod(90);
            }
        }
    }
    else if (m701Step == ST_DOWN) {
        for (i = 0; i < 4; i++) {
            if (!(m701Out & (1 << i)) && m701Hero[i]) {
                dx = m701Hero[i]->actor->pos.x - bb.pos.x;
                dz = m701Hero[i]->actor->pos.z - bb.pos.z;
                d = bbDist(dx, dz);
                if (d < FIRE_FAR && d > 1.0f && m701Hero[i]->actor->pos.y < bb.pos.y + 160.0f) {
                    bb.sx = dx / d;
                    bb.sz = dz / d;
                    if (m701T > 40 && frandmod(20) == 0) {
                        bb.btn = PAD_BUTTON_B;
                    }
                    break;
                }
            }
        }
    }
}

static void m701StepSet(s32 step)
{
    m701Step = step;
    m701T = 0;
}

static void m701Down(void)
{
    s32 i;
    f32 dx, dz, d, diff;
    HuVecF *pos;

    if (bbDist(bb.sx, bb.sz) > 0.3f && m701Fire == 0) {
        bb.rot += bbDiff(bbAngle(bb.sx, bb.sz), bb.rot) * 0.18f;
    }
    if (m701FireCool > 0) {
        m701FireCool--;
    }
    if (m701Fire > 0) {
        m701Fire--;
    }
    else if (m701FireCool == 0 && m701T > 24 && (bb.btn & (PAD_BUTTON_B | PAD_TRIGGER_L | PAD_TRIGGER_R))) {
        m701Fire = FIRE_FRAMES;
        m701FireCool = FIRE_FRAMES + FIRE_COOL;
        m701FireHit = 0;
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_NONE, 0.0f, 1.6f);
        Mp7HuAudFXPlay(28);
    }
    for (i = 0; i < 4; i++) {
        if ((m701Out & (1 << i)) || !m701Hero[i]) {
            continue;
        }
        bbHeroTouch(m701Hero[i], BODY, 0.0f);
        pos = &m701Hero[i]->actor->pos;
        dx = pos->x - bb.pos.x;
        dz = pos->z - bb.pos.z;
        d = bbDist(dx, dz);
        diff = bbDiff(bbAngle(dx, dz), bb.rot);
        if (m701Fire > 0 && m701Fire < FIRE_FRAMES - 6 && !(m701FireHit & (1 << i)) && d < FIRE_FAR && diff < FIRE_WIDE
            && diff > -FIRE_WIDE && pos->y < bb.pos.y + 150.0f && pos->y > bb.pos.y - 120.0f) {
            m701FireHit |= 1 << i;
            MgPlayerStunSet(m701Hero[i], MGPLAYER_STUN_HIT, bbAngle(dx, dz), FIRE_STUN);
            MgPlayerVibAttrSet(m701Hero[i], MGPLAYER_VIBATTR_KNOCKBACK);
        }
    }
    if (m701Fire == 0 && bb.motNow == BBM_LAUGH) {
        bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    if (m701T >= DOWN) {
        m701Fire = 0;
        m701StepSet(ST_RISE);
        bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
    }
}

static void m701Info(void)
{
    s32 i, best = 0, ready = 0;

    for (i = 0; i < 4; i++) {
        if (!(m701Out & (1 << i)) && m701Has(i) > best) {
            best = m701Has(i);
        }
    }
    if (m701Step == ST_PERCH) {
        ready = m701T < PERCH ? (PERCH - m701T + 5) / 6 : 0;
    }
    else if (m701Step == ST_DOWN) {
        ready = (DOWN - m701T + 5) / 6;
    }
    BowserModeLiveInfo(0, m701Pick | ((m701Last < 0 ? 15 : m701Last) << 4));
    BowserModeLiveInfo(1, ready);
    BowserModeLiveInfo(2, (~m701Out & 15) | (m701Step << 4));
    BowserModeLiveInfo(3, best | (m701Step == ST_DOWN && m701FireCool == 0 ? 0x10 : 0) | (m701Fire > 0 ? 0x20 : 0));
}

/* 7894, every frame */
void m701_BowserMain(void)
{
    s32 i, dir;
    f32 p, x, dx, dz;

    if (m701State <= 0 || m701S6 == 0) {
        return;
    }
    m701Clock++;
    bbPadRead();
    m701Top = m701TopGet();
    for (i = 0; i < KINDS; i++) {
        if (m701Icon[i] >= 0) {
            p = m701Won || !m701Play ? 0.0f : (i == m701Pick ? 1.15f : (i == m701Last ? 0.35f : 0.75f));
            Hu3DModelPosSet(m701Icon[i], m701Column(i), m701Top + (i == m701Pick ? 8.0f * (f32)sin(m701Clock * 0.12) : 0.0f), BACK);
            Hu3DModelScaleSet(m701Icon[i], p, p, p);
        }
    }
    if (!m701Play) {
        m701Info();
        return;
    }
    if (bb.com) {
        m701Com();
    }
    m701T++;
    x = m701Column(m701Pick);
    switch (m701Step) {
        case ST_PERCH:
            bbShow(1);
            dir = bb.sx > 0.5f ? 1 : (bb.sx < -0.5f ? -1 : 0);
            if (dir == 0) {
                m701Rep = 0;
            }
            else if (m701Rep > 0) {
                m701Rep--;
            }
            else {
                m701Rep = 14;
                if (m701Pick + dir >= 0 && m701Pick + dir < KINDS) {
                    m701Pick += dir;
                }
            }
            m701Z += bb.sz * 6.0f;
            m701Z = m701Z < BACK ? BACK : (m701Z > FRONT ? FRONT : m701Z);
            bb.pos.x += (m701Column(m701Pick) - bb.pos.x) * 0.25f;
            bb.pos.y = m701Top + 30.0f;
            bb.pos.z = BACK;
            bb.rot = 0.0f;
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
            if ((bb.btn & PAD_BUTTON_A) && m701T >= PERCH) {
                if (m701Pick == m701Last) {
                    Mp7HuAudFXPlay(4); /* not twice on the same one */
                }
                else {
                    m701Floor = m701Ground(m701Column(m701Pick), m701Z);
                    m701StepSet(ST_WARN);
                    bbMotSet(BBM_FLOP, HU3D_MOTATTR_NONE, 58.0f, 0.3f);
                }
            }
            break;
        case ST_WARN:
            p = m701T / (f32)WARN;
            bb.pos.x = x;
            bb.pos.y = m701Top + 30.0f + 240.0f * p;
            bb.pos.z = BACK + (m701Z - BACK) * p;
            if (m701T >= WARN) {
                m701StepSet(ST_FALL);
            }
            break;
        case ST_FALL:
            p = m701T / (f32)FALL;
            bb.pos.x = x;
            bb.pos.z = m701Z;
            bb.pos.y = m701Floor + (m701Top + 270.0f - m701Floor) * (1.0f - p);
            if (m701T >= FALL) {
                bb.pos.y = m701Floor;
                m701Last = m701Stop = m701Pick;
                m701FireCool = m701Fire = 0;
                m701StepSet(ST_DOWN);
                bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
                Mp7HuAudFXPlay(1256);
                for (i = 0; i < 4; i++) {
                    if ((m701Out & (1 << i)) || !m701Hero[i]) {
                        continue;
                    }
                    dx = m701Hero[i]->actor->pos.x - bb.pos.x;
                    dz = m701Hero[i]->actor->pos.z - bb.pos.z;
                    if (bbDist(dx, dz) < SQUASH && m701Hero[i]->actor->pos.y < bb.pos.y + 220.0f) {
                        m701HeroOut(i);
                    }
                }
            }
            break;
        case ST_DOWN:
            m701Down();
            break;
        case ST_RISE:
            p = m701T / (f32)RISE;
            bb.pos.y = m701Floor + (m701Top + 30.0f - m701Floor) * p;
            bb.pos.z = m701Z + (BACK - m701Z) * p;
            if (m701T >= RISE) {
                m701Stop = -1;
                m701StepSet(ST_PERCH);
            }
            break;
    }
    bbPut();
    m701Info();
    if (m701Clock % 120 == 0) {
        OSReport("catchy tunes: step %d pick %d stop %d at %d %d %d top %d out %x\n", m701Step, m701Pick, m701Stop, (s32)bb.pos.x,
            (s32)bb.pos.y, (s32)bb.pos.z, (s32)m701Top, m701Out);
    }
}

/* D184: the time on the clock; the game starts now */
u32 m701_BowserTime(u32 frames)
{
    if (m701State <= 0) {
        return frames;
    }
    m701Play = 1;
    m701Z = 0.0f;
    m701StepSet(ST_PERCH);
    return frames * 2;
}

/* 7B7C, every frame while the game runs: TRUE = Bowser has all four */
s32 m701_BowserOver(u32 g)
{
    s32 i, all = 0;

    if (m701State <= 0) {
        return 0;
    }
    if ((m701Out & 15) == 15) {
        return 1;
    }
    for (i = 0; i < 4; i++) {
        if ((U32AT(g, 32 + i * 28 + 16) & 0x11111) == 0x11111) {
            all = 1;
        }
    }
    if (all) {
        /* one hero wins for all */
        m701Won = 1;
        for (i = 0; i < 4; i++) {
            U32AT(g, 32 + i * 28 + 16) = 0x11111;
        }
    }
    return 0;
}

/* 78D0, when the game is over */
void m701_BowserResult(void)
{
    s32 i;

    if (m701State <= 0) {
        return;
    }
    m701Play = 0;
    m701Stop = -1;
    m701Fire = 0;
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = m701Won ? 10 : 0;
        if (m701Hero[i]) {
            Hu3DModelAttrReset(m701Hero[i]->actor->mdlId, HU3D_ATTR_DISPOFF);
        }
    }
    if (m701Won) {
        bbShow(0);
    }
    else {
        bb.pos.x = 0.0f;
        bb.pos.z = -120.0f;
        bb.pos.y = m701Ground(0.0f, -120.0f);
        bb.rot = 0.0f;
        bbPut();
        bbShow(1);
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    }
    OSReport("catchy tunes: %s, out %x\n", m701Won ? "the heroes win" : "Bowser wins", m701Out);
}

#ifdef __cplusplus
}
#endif
