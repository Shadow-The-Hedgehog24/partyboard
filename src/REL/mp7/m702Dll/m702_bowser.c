#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP7 games in Bowser Mode (Kyle 2026-12-15): Bubble Brawl (m702, 4 players), a big Bowser stands behind the bubble.
 *
 * The heroes float in the water bubble and are one team: their punches do nothing to each other, only to Bob-ombs.
 * Bowser wins when all four are out of the bubble, the heroes when one is still in after 45 seconds. The stick moves
 * his crosshair, which everyone sees. A: his fist comes through the bubble there, whoever it meets flies out. B (or L,
 * R): he breathes fire as long as it is held, three seconds at most, and the bubble shrinks to 85 percent. Y: Koopa
 * Kids drop three Bob-ombs that sink to some depth and blow up after three seconds, the last one flashing red; a hero
 * can punch one out of the bubble before it flashes, and one that leaves at the top hits Bowser and stuns him. X: he
 * roars and the heroes drift to the edge. With no controller synced to the app the computer plays Bowser.
 *
 * Read from the recompiled code (m702_recomp.c, C++), m702_s6 = the game's numbers:
 *  +0x40 the bubble's maker; +0x54 the time; +0x98 the bubble's radius (500), its middle is at 0, 680, 0;
 *  +0xC0 the four heroes (a table), +0xC4 how many are in; +0xE0 and +0xEC the radius for the water;
 *  a hero: +0 the player, +72 flags (0x80 out, 0x40 was hit), +76 place (z stays 0), +92 speed, +116 his fist, +128 how
 *   big it is (0 = he does not punch), +132 frames left of a hit;
 *  the bubble (caught in 79E8): +60 how high its middle is, +68 the radius it is drawn with;
 *  the computer's hero: +4 the hero, +24 whom he goes for.
 * Hooks in m702_recomp.c: m702_BowserSetup (2DA8), m702_BowserBubble (79E8), m702_BowserMain + m702_BowserHit (2E34),
 * m702_BowserOn (445C), m702_BowserAim (D50, FB8), m702_BowserIn (30A0), m702_BowserTime (2E68), m702_BowserResult
 * (2E68). */
#include "../m757Dll/bowser_body.h"
#include "../m757Dll/bowser_draw.h"
#include "../m757Dll/bowser_kid.h"

/* tuning (Kyle can change these after playtesting) */
#define SCALE 3.2f
#define BEHIND -760.0f
#define RADIUS 500.0f
#define MIDDLE 680.0f
#define SECONDS 45
#define CROSS_SPEED 13.0f
#define PUNCH_WAIT 16    /* from A to the hit */
#define PUNCH_SHOW 30
#define PUNCH_COOL 90
#define PUNCH_SIZE 95.0f
#define HERO_SIZE 60.0f
#define FIRE_MAX 180
#define FIRE_COOL 480
#define FIRE_SMALL 0.85f
#define BOMBS 3
#define BOMB_COOL 600
#define BOMB_FUSE 180
#define BOMB_RED 60
#define BOMB_SIZE 50.0f
#define BOMB_SCALE 0.5f
#define BLAST 185.0f
#define ROAR 90
#define ROAR_COOL 600
#define DRIFT 5.5f
#define STUN 120
#define THROWN 30.0f     /* how fast a hero flies out */

#define BS_NONE 0
#define BS_FALL 1
#define BS_SINK 2
#define BS_AWAY 3        /* punched out */
#define BS_BOWSER 4      /* on its way to Bowser */
#define BS_BLAST 5

typedef struct {
    s32 step;
    s32 time;
    s32 fuse;
    f32 depth; /* how far down it sinks */
    HuVecF pos;
    f32 vx, vy;
    s16 mdl;
} BOMB;

extern u8 m702_GwPlayer7[];

static s32 m702State; /* 0 not checked yet, 1 Bowser Mode, -1 the MP7 game */
static u32 m702S6;
static u32 m702Bub;
static s32 m702Play;
static s32 m702Clock;
static f32 m702X, m702Y;     /* the crosshair */
static f32 m702PX, m702PY;   /* where the fist goes */
static s32 m702Punch;        /* frames since A, 0 = none */
static s32 m702PunchCool;
static s32 m702Fire;         /* frames of fire so far, 0 = off */
static s32 m702FireCool;
static s32 m702BombCool;
static s32 m702Roar;
static s32 m702RoarCool;
static s32 m702Stun;
static f32 m702Size = 1.0f;
static s32 m702Fly[4];       /* a hero on his way out: frames */
static f32 m702FlyX[4], m702FlyY[4];
static s32 m702Hits;         /* bits: heroes to hit this frame */
static HuVecF m702From[4];
static BOMB m702Bomb[BOMBS];
static f32 m702GoalR[4][4];   /* where the computer's heroes go: x, y, z, radius */
static s32 m702Com;

s32 m702_BowserOn(void)
{
    if (m702State == 0) {
        m702State = BowserModeMp7Take(702) ? 1 : -1;
    }
    return m702State > 0;
}

/* 79E8: the bubble */
void m702_BowserBubble(u32 bubble)
{
    m702Bub = bubble;
}

static u32 m702Hero(s32 no)
{
    u32 table = U32AT(m702S6, 0xC0);

    return table ? U32AT(table, no * 4) : 0;
}

/* he is in the bubble and not on his way out */
static u32 m702HeroIn(s32 no)
{
    u32 hero = m702Hero(no);

    return hero && !(U8AT(hero, 72) & 0x80) && m702Fly[no] == 0 ? hero : 0;
}

static f32 m702Radius(void)
{
    return RADIUS * m702Size;
}

static void m702Line(Mtx mtx, f32 x0, f32 y0, f32 x1, f32 y1, f32 z)
{
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(x0, y0, z);
    GXPosition3f32(x1, y0, z);
    GXPosition3f32(x1, y1, z);
    GXPosition3f32(x0, y1, z);
    GXEnd();
}

/* a ring that stands up, like the bubble */
static void m702Ring(f32 x, f32 y, f32 z, f32 r0, f32 r1)
{
    s32 i;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 66);
    for (i = 0; i <= 32; i++) {
        GXPosition3f32(x + r0 * bdCos(i, 32), y + r0 * bdSin(i, 32), z);
        GXPosition3f32(x + r1 * bdCos(i, 32), y + r1 * bdSin(i, 32), z);
    }
    GXEnd();
}

static void m702Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 p, x, y, z, hx, hy, hz;
    BOMB *b;

    if (!m702Play) {
        return;
    }
    hx = bb.pos.x;
    hy = bb.pos.y + 185.0f * SCALE;
    hz = bb.pos.z + 60.0f * SCALE;
    if (m702Fire > 0) {
        bdBegin(mtx, 1);
        for (i = 0; i < 14; i++) {
            p = ((i * 5 + m702Fire * 2) % 70) / 70.0f;
            bdFireball(mtx, hx + bdSin(i * 5, 14) * 420.0f * p, hy + (MIDDLE - hy) * p + bdCos(i * 5, 14) * 420.0f * p,
                hz + (-120.0f - hz) * p, 40.0f + 90.0f * p, m702Clock + i * 3);
        }
    }
    bdBegin(mtx, 0);
    if (m702Punch > 0) {
        /* his arm: from behind through the bubble, and back */
        p = m702Punch <= PUNCH_WAIT ? m702Punch / (f32)PUNCH_WAIT : 1.0f - (m702Punch - PUNCH_WAIT) / (f32)(PUNCH_SHOW - PUNCH_WAIT);
        p = p * p;
        for (i = 0; i < 9; i++) {
            f32 q = p * i / 8.0f;

            x = hx + 200.0f + (m702PX - hx - 200.0f) * q;
            y = hy - 120.0f + (m702PY - hy + 120.0f) * q;
            z = hz + (20.0f - hz) * q;
            if (i == 8) {
                bdColor(120, 70, 10, 255);
                bdBall(mtx, x, y, z, PUNCH_SIZE + 12.0f);
                bdColor(255, 200, 60, 255);
                bdBall(mtx, x, y, z + 4.0f, PUNCH_SIZE);
            }
            else {
                bdColor(235, 165, 40, 255);
                bdBall(mtx, x, y, z, 58.0f);
            }
        }
    }
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    /* the crosshair */
    if (m702Stun == 0) {
        if (m702Punch > 0 && m702Punch <= PUNCH_WAIT) {
            bdColor(255, 30, 10, 255);
            x = m702PX;
            y = m702PY;
        }
        else {
            i = m702PunchCool == 0;
            bdColor(255, i ? 120 : 200, i ? 30 : 180, i ? 230 : 120);
            x = m702X;
            y = m702Y;
        }
        m702Ring(x, y, 40.0f, PUNCH_SIZE - 10.0f, PUNCH_SIZE);
        m702Line(mtx, x - 130.0f, y - 4.0f, x - 40.0f, y + 4.0f, 40.0f);
        m702Line(mtx, x + 40.0f, y - 4.0f, x + 130.0f, y + 4.0f, 40.0f);
        m702Line(mtx, x - 4.0f, y - 130.0f, x + 4.0f, y - 40.0f, 40.0f);
        m702Line(mtx, x - 4.0f, y + 40.0f, x + 4.0f, y + 130.0f, 40.0f);
    }
    if (m702Roar > 0) {
        bdBegin(mtx, 1);
        for (i = 0; i < 4; i++) {
            p = ((ROAR - m702Roar) * 2 + i * 22) % 88 / 88.0f;
            bdColor(160, 210, 255, (s32)(150.0f * (1.0f - p)));
            m702Ring(0.0f, MIDDLE, -40.0f, m702Radius() * p, m702Radius() * p + 26.0f);
        }
    }
    for (i = 0; i < BOMBS; i++) {
        b = &m702Bomb[i];
        if (b->step == BS_SINK && b->fuse < BOMB_RED && (b->fuse & 7) < 4) {
            bdBegin(mtx, 1);
            bdColor(255, 20, 0, 170);
            bdBall(mtx, b->pos.x, b->pos.y, b->pos.z + 30.0f, BOMB_SIZE * 1.7f);
            bdColor(255, 40, 10, 90);
            m702Ring(b->pos.x, b->pos.y, 30.0f, BLAST - 8.0f, BLAST);
        }
        else if (b->step == BS_BLAST) {
            p = b->time / 24.0f;
            bdBegin(mtx, 1);
            bdFireball(mtx, b->pos.x, b->pos.y, b->pos.z, BLAST * (0.4f + 0.6f * p) * (1.2f - p * 0.6f), m702Clock);
        }
    }
}

/* 2DA8, when everything is made */
void m702_BowserSetup(u32 s6)
{
    s32 i;
    void *data;

    if (!m702_BowserOn()) {
        return;
    }
    m702S6 = s6;
    m702Y = MIDDLE;
    m702Com = 100;
    bbCreate(SCALE, 0.0f, 0);
    bbStepSet(BBS_OFF);
    bb.pos.x = 0.0f;
    bb.pos.y = 0.0f;
    bb.pos.z = BEHIND;
    bb.rot = 0.0f;
    bbPut();
    kidCreate(3, 1.0f);
    for (i = 0; i < BOMBS; i++) {
        if (i == 0) {
            data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_M461, 0x02), HU_MEMNUM_OVL, HEAP_MODEL);
            m702Bomb[0].mdl = data == NULL ? -1 : Hu3DModelCreate(data);
        }
        else {
            m702Bomb[i].mdl = m702Bomb[0].mdl < 0 ? -1 : Hu3DModelLink(m702Bomb[0].mdl);
        }
        if (m702Bomb[i].mdl >= 0) {
            Hu3DModelScaleSet(m702Bomb[i].mdl, BOMB_SCALE, BOMB_SCALE, BOMB_SCALE);
            Hu3DModelAttrSet(m702Bomb[i].mdl, HU3D_ATTR_DISPOFF);
        }
    }
    bdCreate(m702Draw, 6, 3);
}

/* a hero is hit from a place and leaves the bubble */
static void m702Out(s32 no, f32 x, f32 y)
{
    u32 hero = m702Hero(no);
    f32 dx = F32AT(hero, 76) - x;
    f32 dy = F32AT(hero, 80) - y;
    f32 cx = F32AT(hero, 76);
    f32 cy = F32AT(hero, 80) - MIDDLE;
    f32 d = bbDist(dx, dy);

    if (d < 20.0f) {
        dx = cx + 1.0f;
        dy = cy;
        d = bbDist(dx, dy);
        d = d < 1.0f ? 1.0f : d;
    }
    dx /= d;
    dy /= d;
    m702FlyX[no] = dx * THROWN;
    m702FlyY[no] = dy * THROWN;
    m702Fly[no] = 1;
    m702From[no].x = x;
    m702From[no].y = y;
    m702From[no].z = 0.0f;
    m702Hits |= 1 << no;
    omVibrate((s16)S32AT(hero, 0), 20, 12, 0);
    BowserModeHeroOut(S32AT(hero, 0));
    OSReport("bubble brawl: hero %d is hit out\n", no);
}

static void m702BombDrop(void)
{
    s32 i;
    f32 r = m702Radius();

    m702BombCool = BOMB_COOL;
    for (i = 0; i < BOMBS; i++) {
        BOMB *b = &m702Bomb[i];

        if (b->step != BS_NONE) {
            continue;
        }
        b->pos.x = (i - 1) * r * 0.55f + (frandmod(120) - 60);
        b->pos.y = MIDDLE + RADIUS + 260.0f;
        b->pos.z = 0.0f;
        b->depth = MIDDLE + r * (0.55f - frandmod(110) * 0.01f);
        b->fuse = BOMB_FUSE;
        b->vx = 0.0f;
        b->vy = 0.0f;
        b->time = 0;
        b->step = BS_FALL;
        kid[i].pos.x = b->pos.x;
        kid[i].pos.y = b->pos.y + 60.0f;
        kid[i].pos.z = -40.0f;
        kid[i].rot = 0.0f;
        kid[i].time = 70;
        kidShow(i, 1);
    }
    Mp7HuAudFXPlay(28);
}

static void m702BombMain(void)
{
    s32 i, k;
    u32 hero;
    f32 dx, dy, d;
    BOMB *b;

    for (i = 0; i < BOMBS; i++) {
        b = &m702Bomb[i];
        if (kid[i].on) {
            /* he hangs in the air over the bubble, lets go and is gone */
            kid[i].time--;
            kid[i].pos.y += kid[i].time < 40 ? 14.0f : 0.0f;
            kidPut(i);
            if (kid[i].time <= 0) {
                kidShow(i, 0);
            }
        }
        b->time++;
        switch (b->step) {
            case BS_NONE:
                break;
            case BS_FALL:
                if (b->time < 20) {
                    break;
                }
                b->vy -= 1.0f;
                b->pos.y += b->vy;
                d = m702Radius();
                if (b->pos.y < MIDDLE + sqrtf(d * d - (b->pos.x * b->pos.x < d * d ? b->pos.x * b->pos.x : d * d))) {
                    b->step = BS_SINK;
                    b->vy = -9.0f;
                }
                else if (b->pos.y < 0.0f) {
                    b->step = BS_NONE;
                }
                break;
            case BS_SINK:
                b->pos.y += (b->depth - b->pos.y) * 0.05f + 3.0f * (f32)sin(m702Clock * 0.08 + i);
                b->fuse--;
                if (b->fuse >= BOMB_RED) {
                    for (k = 0; k < 4; k++) {
                        hero = m702HeroIn(k);
                        if (!hero || F32AT(hero, 128) <= 0.0f) {
                            continue;
                        }
                        dx = b->pos.x - F32AT(hero, 116);
                        dy = b->pos.y - F32AT(hero, 120);
                        if (bbDist(dx, dy) > F32AT(hero, 128) + BOMB_SIZE + 15.0f) {
                            continue;
                        }
                        dx = b->pos.x - F32AT(hero, 76);
                        dy = b->pos.y - F32AT(hero, 80);
                        d = bbDist(dx, dy);
                        d = d < 1.0f ? 1.0f : d;
                        b->vx = dx / d * 24.0f;
                        b->vy = dy / d * 24.0f;
                        b->step = BS_AWAY;
                        b->time = 0;
                        Mp7HuAudFXPlay(1256);
                        break;
                    }
                }
                if (b->fuse <= 0 && b->step == BS_SINK) {
                    b->step = BS_BLAST;
                    b->time = 0;
                    Mp7HuAudFXPlay(1271);
                    for (k = 0; k < 4; k++) {
                        hero = m702HeroIn(k);
                        if (hero && bbDist(F32AT(hero, 76) - b->pos.x, F32AT(hero, 80) - b->pos.y) < BLAST) {
                            m702Out(k, b->pos.x, b->pos.y);
                        }
                    }
                }
                break;
            case BS_AWAY:
                b->pos.x += b->vx;
                b->pos.y += b->vy;
                dy = b->pos.y - MIDDLE;
                if (bbDist(b->pos.x, dy) > m702Radius() + 40.0f) {
                    if (dy > 0.0f && dy > (b->pos.x < 0.0f ? -b->pos.x : b->pos.x)) {
                        b->step = BS_BOWSER; /* out at the top */
                        b->time = 0;
                    }
                    else {
                        b->vy -= 1.0f;
                        if (b->pos.y < -100.0f || b->time > 150) {
                            b->step = BS_NONE;
                        }
                    }
                }
                break;
            case BS_BOWSER:
                d = b->time / 30.0f;
                b->pos.x += (bb.pos.x - b->pos.x) * 0.12f;
                b->pos.z += (bb.pos.z + 120.0f - b->pos.z) * 0.12f;
                b->pos.y += (bb.pos.y + 200.0f * SCALE - b->pos.y) * 0.08f + 14.0f * (1.0f - d);
                if (b->time >= 30) {
                    b->step = BS_BLAST;
                    b->time = 0;
                    m702Stun = STUN;
                    m702Fire = 0;
                    m702Punch = 0;
                    m702Roar = 0;
                    bbMotSet(BBM_HIT, HU3D_MOTATTR_NONE, 0.0f, 0.8f);
                    Mp7HuAudFXPlay(1271);
                }
                break;
            case BS_BLAST:
                if (b->time >= 24) {
                    b->step = BS_NONE;
                }
                break;
        }
        if (b->mdl >= 0) {
            if (b->step == BS_NONE || b->step == BS_BLAST) {
                Hu3DModelAttrSet(b->mdl, HU3D_ATTR_DISPOFF);
            }
            else {
                Hu3DModelAttrReset(b->mdl, HU3D_ATTR_DISPOFF);
                Hu3DModelPosSet(b->mdl, b->pos.x, b->pos.y - 40.0f, b->pos.z);
                Hu3DModelRotSet(b->mdl, 0.0f, 0.0f, b->step == BS_AWAY || b->step == BS_BOWSER ? b->time * 17.0f : 0.0f);
            }
        }
    }
}

static void m702ComPlay(void)
{
    s32 i, best = -1;
    f32 d, near = 100000.0f;
    u32 hero;

    if (m702Com > 0) {
        m702Com--;
    }
    for (i = 0; i < 4; i++) {
        hero = m702HeroIn((i + m702Clock / 200) & 3);
        if (hero) {
            d = bbDist(F32AT(hero, 76) - m702X, F32AT(hero, 80) - m702Y);
            if (d < near) {
                near = d;
                best = (i + m702Clock / 200) & 3;
            }
        }
    }
    if (best < 0) {
        return;
    }
    hero = m702Hero(best);
    bb.sx = (F32AT(hero, 76) + F32AT(hero, 92) * 8.0f - m702X) / 60.0f;
    bb.sz = -(F32AT(hero, 80) + F32AT(hero, 96) * 8.0f - m702Y) / 60.0f;
    d = bbDist(bb.sx, bb.sz);
    if (d > 0.75f) {
        bb.sx *= 0.75f / d;
        bb.sz *= 0.75f / d;
    }
    if (m702Com == 0) {
        if (near < 70.0f && m702PunchCool == 0) {
            bb.btn = PAD_BUTTON_A;
            m702Com = 40 + frandmod(60);
        }
        else if (m702Clock % 420 == 200 && m702BombCool == 0) {
            bb.btn = PAD_BUTTON_Y;
        }
        else if (m702Clock % 660 == 500 && m702RoarCool == 0) {
            bb.btn = PAD_BUTTON_X;
        }
        else if (m702Clock % 700 == 330 && m702FireCool == 0) {
            bb.btn = PAD_BUTTON_B;
        }
    }
}

/* where the computer's heroes go: to a Bob-omb that does not flash, away from one that does and from the crosshair */
static void m702Aims(void)
{
    s32 i, k, n;
    u32 hero;
    f32 x, y, d, near, gx, gy;
    BOMB *b;

    for (i = 0; i < 4; i++) {
        hero = m702HeroIn(i);
        if (!hero) {
            continue;
        }
        x = F32AT(hero, 76);
        y = F32AT(hero, 80);
        k = m702Clock / 120 + i * 5; /* else here and there, away from the edge */
        gx = 200.0f * bdSin(k * 3 + i, 8);
        gy = MIDDLE + 180.0f * bdCos(k * 5 + i, 8);
        near = 420.0f;
        n = 0;
        for (k = 0; k < BOMBS; k++) {
            b = &m702Bomb[k];
            if (b->step != BS_SINK) {
                continue;
            }
            d = bbDist(b->pos.x - x, b->pos.y - y);
            if (b->fuse < BOMB_RED + 15) {
                if (d < BLAST + 60.0f) {
                    gx = x + (x - b->pos.x) * 2.0f + 1.0f;
                    gy = y + (y - b->pos.y) * 2.0f;
                    n = 2;
                }
            }
            else if (d < near && n < 2) {
                near = d;
                gx = b->pos.x;
                gy = b->pos.y;
                n = 1;
            }
        }
        d = bbDist(m702X - x, m702Y - y);
        if (n == 0 && d < 170.0f) {
            gx = x + (x - m702X) * 2.0f + 1.0f;
            gy = y + (y - m702Y) * 2.0f;
        }
        m702GoalR[i][0] = gx;
        m702GoalR[i][1] = gy;
        m702GoalR[i][2] = 0.0f;
        m702GoalR[i][3] = n == 1 ? BOMB_SIZE : -400.0f; /* he punches only what he goes for */
    }
}

/* FB8: the computer's hero goes for this instead of a rival */
u32 m702_BowserAim(u32 ai, u32 goal)
{
    s32 no;

    if (m702State <= 0) {
        return goal;
    }
    no = S32AT(U32AT(ai, 4), 0);
    { static u32 s_[4]; return (no >= 0 && no < 4) ? PpcSyncF32Array(&s_[no], m702GoalR[no], 3u) : goal; }
}

static void m702Info(void)
{
    s32 i, mask = 0, n = 0;

    for (i = 0; i < 4; i++) {
        if (m702HeroIn(i)) {
            mask |= 1 << i;
        }
    }
    for (i = 0; i < BOMBS; i++) {
        n += m702Bomb[i].step == BS_FALL || m702Bomb[i].step == BS_SINK;
    }
    BowserModeLiveInfo(0, m702Fire > 0 ? 100 + (FIRE_MAX - m702Fire + 59) / 60 : (m702FireCool + 59) / 60);
    BowserModeLiveInfo(1, (m702BombCool + 59) / 60 | (n << 4));
    BowserModeLiveInfo(2, mask | ((m702Stun > 0) << 4) | ((m702PunchCool > 0) << 5));
    BowserModeLiveInfo(3, m702Roar > 0 ? 100 : (m702RoarCool + 59) / 60);
}

static void m702Bowser(void)
{
    s32 i;
    u32 hero;
    f32 d, r;

    if (m702PunchCool > 0) {
        m702PunchCool--;
    }
    if (m702FireCool > 0) {
        m702FireCool--;
    }
    if (m702BombCool > 0) {
        m702BombCool--;
    }
    if (m702RoarCool > 0) {
        m702RoarCool--;
    }
    if (m702Stun > 0) {
        if (--m702Stun == 0) {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
        return;
    }
    if (bb.com) {
        m702ComPlay();
    }
    m702X += bb.sx * CROSS_SPEED;
    m702Y -= bb.sz * CROSS_SPEED;
    r = m702Radius() - 30.0f;
    d = bbDist(m702X, m702Y - MIDDLE);
    if (d > r) {
        m702X *= r / d;
        m702Y = MIDDLE + (m702Y - MIDDLE) * r / d;
    }
    /* A: the fist */
    if (m702Punch > 0) {
        m702Punch++;
        if (m702Punch == PUNCH_WAIT) {
            Mp7HuAudFXPlay(1256);
        }
        if (m702Punch >= PUNCH_WAIT && m702Punch < PUNCH_WAIT + 4) {
            for (i = 0; i < 4; i++) {
                hero = m702HeroIn(i);
                if (hero && bbDist(F32AT(hero, 76) - m702PX, F32AT(hero, 80) - m702PY) < PUNCH_SIZE + HERO_SIZE) {
                    m702Out(i, m702PX, m702PY);
                }
            }
        }
        if (m702Punch > PUNCH_SHOW) {
            m702Punch = 0;
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    else if ((bb.btn & PAD_BUTTON_A) && m702PunchCool == 0 && m702Fire == 0 && m702Roar == 0) {
        m702Punch = 1;
        m702PunchCool = PUNCH_COOL;
        m702PX = m702X;
        m702PY = m702Y;
        bbMotSet(BBM_PUNCH, HU3D_MOTATTR_NONE, 10.0f, 1.2f);
    }
    /* B: fire, the bubble gets smaller */
    if (m702Fire > 0) {
        m702Fire++;
        if (m702Fire > FIRE_MAX || (!bb.com && m702Fire > 20 && !(bowserPadBtn & (PAD_BUTTON_B | PAD_TRIGGER_L | PAD_TRIGGER_R)))) {
            m702Fire = 0;
            m702FireCool = FIRE_COOL;
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    else if ((bb.btn & (PAD_BUTTON_B | PAD_TRIGGER_L | PAD_TRIGGER_R)) && m702FireCool == 0 && m702Punch == 0 && m702Roar == 0) {
        m702Fire = 1;
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.4f);
        Mp7HuAudFXPlay(28);
    }
    /* Y: Bob-ombs */
    if ((bb.btn & PAD_BUTTON_Y) && m702BombCool == 0) {
        m702BombDrop();
    }
    /* X: the roar */
    if (m702Roar > 0) {
        if (--m702Roar == 0) {
            bbMotSet(BBM_IDLE, HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
        }
    }
    else if ((bb.btn & PAD_BUTTON_X) && m702RoarCool == 0 && m702Punch == 0 && m702Fire == 0) {
        m702Roar = ROAR;
        m702RoarCool = ROAR + ROAR_COOL;
        bbMotSet(BBM_LAUGH, HU3D_MOTATTR_LOOP, 0.0f, 1.8f);
        Mp7HuAudFXPlay(28);
        for (i = 0; i < 4; i++) {
            hero = m702HeroIn(i);
            if (hero) {
                omVibrate((s16)S32AT(hero, 0), 60, 6, 6);
            }
        }
    }
}

/* 2E34, every frame before the heroes move */
void m702_BowserMain(void)
{
    s32 i;
    u32 hero;
    f32 d, dy;

    m702Hits = 0;
    if (m702State <= 0 || m702S6 == 0) {
        return;
    }
    m702Clock++;
    bbPadRead();
    if (m702Play) {
        m702Bowser();
    }
    m702BombMain();
    /* the bubble */
    d = m702Fire > 0 ? FIRE_SMALL : 1.0f;
    if (m702Size > d) {
        m702Size -= (1.0f - FIRE_SMALL) / 90.0f;
        m702Size = m702Size < d ? d : m702Size;
    }
    else if (m702Size < d) {
        m702Size += (1.0f - FIRE_SMALL) / 180.0f;
        m702Size = m702Size > d ? d : m702Size;
    }
    if (m702Play) {
        d = m702Size;
        if (m702Roar > 0) {
            d *= 1.0f + 0.02f * (f32)sin(m702Clock * 1.7);
        }
        F32AT(m702S6, 0x98) = m702Radius();
        if (m702Bub && F32AT(m702Bub, 68) > 300.0f) {
            F32AT(m702Bub, 68) = (RADIUS - 15.0f) * d;
        }
    }
    for (i = 0; i < 4; i++) {
        hero = m702Hero(i);
        if (!hero || (U8AT(hero, 72) & 0x80)) {
            continue;
        }
        if (m702Fly[i] > 0) {
            /* out in a straight line; the game counts him once he is through the edge */
            if (++m702Fly[i] > 2) {
                F32AT(hero, 92) = m702FlyX[i];
                F32AT(hero, 96) = m702FlyY[i];
                S32AT(hero, 132) = 30;
            }
        }
        else if (m702Roar > 0 && m702Play) {
            dy = F32AT(hero, 80) - MIDDLE;
            d = bbDist(F32AT(hero, 76), dy);
            if (d > 1.0f && d < m702Radius() - 20.0f) {
                F32AT(hero, 76) += F32AT(hero, 76) / d * DRIFT;
                F32AT(hero, 80) += dy / d * DRIFT;
            }
        }
    }
    m702Aims();
    m702Info();
    if (m702Clock % 120 == 0) {
        OSReport("bubble brawl: in %d cross %d %d size %d stun %d bombs %d %d %d\n", S32AT(m702S6, 0xC4), (s32)m702X, (s32)m702Y,
            (s32)(m702Size * 100.0f), m702Stun, m702Bomb[0].step, m702Bomb[1].step, m702Bomb[2].step);
    }
}

/* 2E34: the next hero that is hit in this frame (MP7's own hit), 0 = no more */
u32 m702_BowserHit(u32 *from)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m702Hits & (1 << i)) {
            m702Hits &= ~(1 << i);
            U8AT(m702Hero(i), 72) &= ~0x40;
            { static u32 s_[4]; *from = PpcSyncVec(&s_[i], &m702From[i]); }
            return m702Hero(i);
        }
    }
    return 0;
}

/* 2E68: the time; the game starts now */
u32 m702_BowserTime(u32 frames)
{
    if (m702State <= 0) {
        return frames;
    }
    m702Play = 1;
    return SECONDS * 60;
}

/* 30A0: how many are in, for "the game is over at 1" */
u32 m702_BowserIn(u32 in)
{
    if (m702State <= 0) {
        return in;
    }
    return (s32)in > 0 ? 4 : 0;
}

/* 2E68, when the game is over */
void m702_BowserResult(void)
{
    s32 i, win;

    if (m702State <= 0) {
        return;
    }
    win = S32AT(m702S6, 0xC4) > 0;
    m702Play = 0;
    m702Size = 1.0f;
    for (i = 0; i < BOMBS; i++) {
        m702Bomb[i].step = BS_NONE;
    }
    F32AT(m702S6, 0x98) = RADIUS;
    /* MP7 cheers for whoever is in when fewer than four are, and calls four a draw */
    S32AT(m702S6, 0xC4) = win ? (S32AT(m702S6, 0xC4) > 3 ? 3 : S32AT(m702S6, 0xC4)) : 4;
    for (i = 0; i < 4; i++) {
        S16AT(PPC_ADDR_Mp7GwPlayer7, i * 0x110 + 0x32) = win ? 10 : 0;
    }
    bbMotSet(win ? BBM_HIT : BBM_LAUGH, win ? HU3D_MOTATTR_NONE : HU3D_MOTATTR_LOOP, 0.0f, 1.0f);
    OSReport("bubble brawl: %s\n", win ? "the heroes win" : "Bowser wins");
}

#ifdef __cplusplus
}
#endif
