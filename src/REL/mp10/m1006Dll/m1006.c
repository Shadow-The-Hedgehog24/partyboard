/* Painball (mg0k06 of Mario Party 10): the heroes stand on Bowser's pinball table. He works the two flippers and hits two spiked
 * balls up to them for 30 seconds; every hit costs a heart. He may shake the table too: the heroes stumble, but his flippers
 * are dead for a second. Numbers are those of MP10's own code unless a line says "guess". MP10 leaves the balls to a physics
 * engine; here a small one of our own rolls them: circles on a plane, in metres, four steps a frame. */
#include "mp10/mp10mg.h"
#include "mp10/m1006_data.h"

#define SECONDS 30
#define DAMAGE 1
#define BALLS 2
#define BALL_R 1.0f
#define HIT_R 1.8f                 /* hero and ball */
#define HERO_R 0.5f
#define RUN_SPEED (600.0f / 60.0f)
#define BLINK MG10_SEC(2.0f)       /* guess: MP10 keeps this in its main program */
#define STEPS 4
#define DT (1.0f / 60.0f / STEPS)
#define DOWNHILL (12.0f * 5.0f / 7.0f) /* towards us, a rolling ball */
#define FALL 55.0f
#define CEILING 2.8f
#define BOUNCE 0.4f                /* guess: the engine's own standard */
#define SLOW 0.1f                  /* guess: a little less speed every second */
#define SLING_KICK 12.0f
#define BUMPER_KICK 3.0f
#define BUMPER_R 1.36f
#define BUMPER_WAY 2.4f
#define BUMPER_LEG 120
#define HERO_BUMPER 2.03f
#define HOLE_Z 10.0f
#define HOLE_X 2.0f
#define FLIP_X 3.655f
#define FLIP_Z 8.156f
#define FLIP_LONG 2.3f
#define FLIP_THICK 0.3f
#define FLIP_MASS 1.79f            /* its resistance to turning */
#define FLIP_REST 20.0f            /* degrees, the free end towards us */
#define FLIP_UP (-45.0f)
#define FLIP_FAST (20.0f * 57.29578f / 60.0f)
#define FLIP_BACK (10.0f * 57.29578f / 60.0f)
#define TILT_LOCK 60
#define STUMBLE 45
#define ARM_REST 63.0f             /* these two pictures stand behind the arms' move in the file */
#define ARM_PRESS 66.0f
#define ARM_IN 59.0f
#define RAD 0.01745329f

enum { H_IDLE, H_WALK, H_RUN, H_FRONT, H_BACK, H_THROWN, H_STUMBLE, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE00, 0, 8, 1 },
    { MP10MOT_WALK00, 2, 6, 1 },
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_DAMAGE00, 24, 3, 0 },
    { MP10MOT_DAMAGE01, 24, 3, 0 },
    { MP10MOT_WRIGGLE01, 4, 4, 1 },
    { MP10MOT_SURPRISE00, 0, 4, 0 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_LAUGH00, MP10BK_IDLE00, MP10BK_PIN_RAISE00A, MP10BK_PIN_RAISE00B, MP10BK_PIN_HOLD00A, MP10BK_PIN_HOLD00B };
static const s16 cues[] = M1006_CUES;

enum { ST_FREE, ST_HIT, ST_STUMBLE, ST_THROWN, ST_GONE, ST_END };

/* a hero: f[0] f[1] the computer's way, f[3] the slide after a hit; n[0] what the computer does (1 walks, 2 runs from a ball) */

/* the lights whose colour changes: the converter wrote their kind and phase where the colour stood, with alpha 254 */
enum { LIGHT_NONE, LIGHT_FLOOR, LIGHT_DOTS, LIGHT_CRYSTAL, LIGHT_HOLE, LIGHT_LAMPS, LIGHT_SLING, LIGHT_FLIP, LIGHT_BUMPER, LIGHT_FLASH, LIGHT_NUM };

typedef struct {
    GXColor *col;
    u8 bright;
    u8 kind;
    u8 phase;
    u8 side;                       /* which of two like things: 0 left, 1 right */
} LIGHT;

typedef struct {
    void *data;
    s32 size;
} LIGHTBUF;

#define LIGHTBUF_MAX 32

enum { BALL_LOST, BALL_LIFT, BALL_ROLLS, BALL_OVER };

typedef struct {
    s16 mdl;
    s16 state;
    s16 alone;                     /* the gate is open for this one */
    f32 x, y, z;
    f32 vx, vy, vz;
    f32 fromX, fromZ;              /* where it was a frame ago */
    f32 rolled;                    /* degrees since the last sound */
    s32 lies;                      /* frames it hardly moves */
    s32 quiet[6];                  /* frames a kind of knock keeps still */
    Mtx turn;
} BALL;

typedef struct {                   /* a wall: a bar seen from above */
    f32 x, z;                      /* its middle */
    f32 lng, thick;                /* half of both */
    f32 ax, az;                    /* the way it lies */
} WALL;

typedef struct {
    f32 deg;
    f32 speed;                     /* degrees this frame */
    s16 want;                      /* he presses */
    s16 up;
    s32 lamp;                      /* frames since the press */
    s16 mdl;
    MG10MORPH *arm;
    f32 armTime;
    f32 push;                      /* 0 rest .. 1 pressed */
} FLIP;

typedef struct {
    s16 active;
    f32 lead;
    s32 hold;
    s32 miss;
} COM;

enum { SUP_IDLE, SUP_UP, SUP_WAIT, SUP_DOOR, SUP_OPEN, SUP_SINK };

static struct {
    s16 play;
    s16 table;
    s16 display;
    s16 screen;
    s16 back;
    s16 flash;
    s16 door;
    s16 gate;
    s16 lift;
    s16 bumper;
    s16 beams;
    s16 sling[2];
    HSFOBJECT *bar[2];
    HSFOBJECT *doorPart;
    HSFOBJECT *beam[4];
    HuVecF beamAt[4];
    s32 slingTime[2];              /* frames since it was hit, large = long ago */
    FLIP flip[2];
    COM com[2];
    BALL ball[BALLS];
    WALL wall[12];
    s16 supply;
    s16 supplyBall;
    s32 supplyTime;
    s32 lostTime;                  /* frames since a ball was lost */
    f32 doorAt;                    /* 0 back .. 1 it has pushed the ball out */
    f32 gateAt;                    /* 0 open .. 1 shut */
    s16 gateTo;
    f32 bumpX, bumpZ;
    f32 bumpVx, bumpVz;            /* metres a second */
    s32 bumpTime;
    s16 bumpDir;
    s32 bumpHit;                   /* frames since a ball touched it */
    s32 loop;
    s32 lock;                      /* the flippers are dead */
    s32 shake;                     /* frames the table still shakes */
    f32 shakeX, shakeZ;
    f32 shakeOldX, shakeOldZ;
    s32 alarm;                     /* a hero was hit: the lights run wild */
    s32 holeFlash;
    s32 blinkFloor;
    f32 flashNow;
    LIGHT *light;
    s32 lightNum;
    LIGHTBUF buf[LIGHTBUF_MAX];
    s32 bufNum;
    MG10FX *smoke;
    MG10FX *spark;
    MG10FX *glow;
} g;

static f32 Between(f32 a, f32 b)
{
    return a + (b - a) * Mg10Rand();
}

static s32 Dice(s32 n)
{
    return (s32)(Mg10Rand() * n) % n;
}

static void ModelShow(s16 mdl, s32 on)
{
    if (mdl < 0) {
        return;
    }
    if (on) {
        Hu3DModelDispOn(mdl);
    }
    else {
        Hu3DModelDispOff(mdl);
    }
}

static void Put(s16 mdl, f32 x, f32 y, f32 z)
{
    if (mdl >= 0) {
        Hu3DModelPosSet(mdl, x * MG10_M, y * MG10_M, z * MG10_M);
    }
}

static void SeLoud(s32 id, f32 speed, f32 most)
{
    s32 se = Mg10Se(id);

    if (se >= 0) {
        HuAudFXVolSet(se, (s16)Mg10Clamp(127.0f * speed / most, 1.0f, 127.0f));
    }
}

/* ---- the lights ---------------------------------------------------------------------------------------------- */
static void LightsFind(s16 mdl, s32 side, s32 count)
{
    HSFDATA *hsf;
    GXColor *c;
    LIGHT *l;
    s32 i, k, n;

    if (mdl < 0) {
        return;
    }
    hsf = Hu3DData[mdl].hsf;
    for (i = 0; i < hsf->colorNum; i++) {
        c = hsf->color[i].data;
        for (n = 0, k = 0; k < hsf->color[i].count; k++, c++) {
            if (c->a != 254) {
                continue;
            }
            if (!count && g.light != NULL) {
                l = &g.light[g.lightNum];
                l->col = c;
                l->bright = c->r;
                l->kind = c->g < LIGHT_NUM ? c->g : LIGHT_NONE;
                l->phase = c->b;
                l->side = side;
                c->a = 255;
            }
            g.lightNum++;
            n++;
        }
        if (n > 0 && !count && g.bufNum < LIGHTBUF_MAX) {
            g.buf[g.bufNum].data = hsf->color[i].data;
            g.buf[g.bufNum++].size = hsf->color[i].count * sizeof(GXColor);
        }
    }
}

static void Mix(f32 *out, const f32 *a, const f32 *b, f32 t)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = a[i] + (b[i] - a[i]) * t;
    }
}

/* t 0..1 through num colours, round and round */
static void Round(f32 *out, const f32 (*key)[3], s32 num, f32 t)
{
    s32 k;

    t = fmodf(t + 4.0f, 1.0f) * num;
    k = (s32)t;
    if (k >= num) {
        k = num - 1;
    }
    Mix(out, key[k], key[(k + 1) % num], t - k);
}

static void LightColor(s32 kind, s32 phase, s32 side, f32 *out)
{
    static const f32 floor_[8][3] = { { .56f, .07f, .82f }, { .72f, .2f, .5f }, { .9f, .36f, .2f }, { .78f, .47f, .15f }, { .4f, .66f, .18f }, { .18f, .84f, .24f },
        { .2f, .66f, .34f }, { .38f, .24f, .66f } };
    static const f32 crystal[7][3] = { { 1.0f, .27f, 0.0f }, { .84f, .53f, 0.0f }, { .68f, .68f, 0.0f }, { 0.0f, .67f, .5f }, { .19f, .68f, .68f }, { .38f, .34f, 1.0f }, { .56f, 0.0f, .6f } };
    static const f32 hole[3][3] = { { 1.0f, .05f, .02f }, { 1.0f, .5f, .02f }, { .3f, .9f, .1f } };
    static const f32 dots[3][3] = { { .424f, .1f, .135f }, { .796f, .096f, .423f }, { 1.0f, .515f, .707f } };
    static const f32 red[3] = { 1.0f, .06f, .06f }, dark[3] = { .2f, .02f, .02f };
    s32 t = mg10.count, k;
    f32 v;

    switch (kind) {
        case LIGHT_FLOOR:
            Round(out, floor_, 8, phase / 255.0f + t / 1024.0f);
            v = 1.15f;
            if (g.blinkFloor > 0) { /* the table is shaken: the floor goes dim twice */
                k = g.blinkFloor % 20;
                v *= 0.49f + 0.51f * (k < 10 ? 1.0f - k * 0.1f : (k - 10) * 0.1f);
            }
            for (k = 0; k < 3; k++) {
                out[k] *= v;
            }
            break;
        case LIGHT_DOTS:
            v = 0.5f - 0.5f * cosf(t * (g.alarm ? 10.0f : 1.0f) * 360.0f / 300.0f * RAD);
            Mix(out, dots[0], dots[g.alarm ? 2 : 1], v);
            break;
        case LIGHT_CRYSTAL:
            if (g.alarm) {
                Mix(out, red, dark, (t / 5 + phase) & 1);
            }
            else {
                Round(out, crystal, 7, (t + 30 * phase) / 210.0f);
            }
            break;
        case LIGHT_HOLE:
            Round(out, hole, 3, t / 1024.0f);
            if (g.holeFlash > 0 && (g.holeFlash / 4) & 1) {
                out[0] = out[1] = out[2] = 0.1f;
            }
            break;
        case LIGHT_LAMPS:
            k = (t / 26 + phase) & 1;
            out[0] = k ? 1.0f : .802f;
            out[1] = k ? .467f : 0.0f;
            out[2] = 0.0f;
            break;
        case LIGHT_SLING:
            k = g.slingTime[side];
            v = k < 10 ? 1.0f : (k < 40 ? 1.0f - (k - 10) / 30.0f * 0.55f : 0.45f);
            out[0] = .7f * v;
            out[1] = v;
            out[2] = .45f * v;
            break;
        case LIGHT_FLIP:
            k = g.flip[side].lamp;
            v = g.lock > 0 ? 0.1f : (k < 60 ? 1.0f : (k < 90 ? 1.0f - (k - 60) / 30.0f * 0.6f : 0.4f));
            out[0] = v;
            out[1] = phase ? v : .92f * v;
            out[2] = phase ? v : .35f * v;
            break;
        case LIGHT_BUMPER:
            k = g.bumpHit;
            v = k < 9 ? ((k / 3) & 1 ? 0.3f : 1.0f) : (k < 40 ? 1.0f - (k - 9) / 31.0f * 0.4f : 0.6f + 0.2f * sinf(t * 0.05f));
            out[0] = v;
            out[1] = .22f * v;
            out[2] = .06f * v;
            break;
        case LIGHT_FLASH:
            out[0] = .75f * g.flashNow;
            out[1] = g.flashNow;
            out[2] = g.flashNow;
            break;
        default:
            out[0] = out[1] = out[2] = 0.5f;
            break;
    }
}

static void LightsFrame(void)
{
    f32 v[3];
    GXColor now = { 0, 0, 0, 255 };
    s32 i, old = -1, key;
    LIGHT *l = g.light;

    if (l == NULL) {
        return;
    }
    for (i = 0; i < g.lightNum; i++, l++) {
        key = l->kind | (l->phase << 8) | (l->side << 16);
        if (key != old) {
            old = key;
            LightColor(l->kind, l->phase, l->side, v);
            now.r = (u8)Mg10Clamp(v[0] * 255.0f, 0.0f, 255.0f);
            now.g = (u8)Mg10Clamp(v[1] * 255.0f, 0.0f, 255.0f);
            now.b = (u8)Mg10Clamp(v[2] * 255.0f, 0.0f, 255.0f);
        }
        l->col->r = (now.r * l->bright) >> 8;
        l->col->g = (now.g * l->bright) >> 8;
        l->col->b = (now.b * l->bright) >> 8;
    }
    for (i = 0; i < g.bufNum; i++) {
        DCFlushRange(g.buf[i].data, g.buf[i].size);
    }
}

/* ---- knocks -------------------------------------------------------------------------------------------------- */
enum { KNOCK_WALL, KNOCK_SLING, KNOCK_BUMPER, KNOCK_BALL, KNOCK_ARM };

static void Knock(BALL *b, s32 kind, f32 speed, f32 nx, f32 nz)
{
    static const s16 se[5] = { M1006_SE_HIT_WALL, M1006_SE_HIT_SLING, M1006_SE_HIT_BUMPER, M1006_SE_HIT_BALL, M1006_SE_HIT_ARM };
    static const GXColor yellow = { 255, 220, 120, 255 };
    GXColor col = yellow;
    HuVecF p, v;
    s32 i;

    if (speed < 1.0f || b->quiet[kind] > 0 || mg10.step != MG10_STEP_PLAY || (b->z > 8.0f && b->y <= -1.0f)) {
        return;
    }
    if (kind == KNOCK_ARM && b->vz > 0.0f) {
        return; /* only when it flies up */
    }
    b->quiet[kind] = kind == KNOCK_ARM ? 30 : 6;
    SeLoud(se[kind], speed, 30.0f);
    if (speed < 5.0f) {
        return;
    }
    if (b->y < 1.05f && kind != KNOCK_BALL) { /* a hard knock lifts it a little; how much is a guess */
        b->vy = Mg10Clamp(speed * 0.18f, 0.0f, 5.0f);
    }
    p.x = (b->x - nx * BALL_R) * MG10_M;
    p.y = b->y * MG10_M;
    p.z = (b->z - nz * BALL_R) * MG10_M;
    for (i = 0; i < 6; i++) {
        v.x = nx * 5.0f + Between(-6.0f, 6.0f);
        v.y = Between(2.0f, 9.0f);
        v.z = nz * 5.0f + Between(-6.0f, 6.0f);
        Mg10FxEmit(g.spark, &p, &v, 26.0f, -0.8f, 18, &col);
    }
    v.x = v.y = v.z = 0.0f;
    col.a = 200;
    Mg10FxEmit(g.glow, &p, &v, 90.0f, 14.0f, 9, &col);
}

/* the ball leaves something that moves with (sx, sz); kick is added; returns how hard it was */
static f32 Bounce(BALL *b, f32 nx, f32 nz, f32 deep, f32 sx, f32 sz, f32 kick)
{
    f32 v = (b->vx - sx) * nx + (b->vz - sz) * nz;

    b->x += nx * deep;
    b->z += nz * deep;
    if (v < 0.0f) {
        v = -v;
        b->vx += nx * (v * (1.0f + BOUNCE) + kick);
        b->vz += nz * (v * (1.0f + BOUNCE) + kick);
        return v + kick;
    }
    return 0.0f;
}

/* how deep a circle is in a wall, <= 0 = it does not touch; and the way out */
static f32 WallDeep(WALL *w, f32 x, f32 z, f32 r, f32 *nx, f32 *nz)
{
    f32 dx = x - w->x, dz = z - w->z, a, b, ca, cb, d;

    a = dx * w->ax + dz * w->az;
    b = -dx * w->az + dz * w->ax;
    ca = Mg10Clamp(a, -w->lng, w->lng);
    cb = Mg10Clamp(b, -w->thick, w->thick);
    a -= ca;
    b -= cb;
    d = sqrtf(a * a + b * b);
    if (d < 0.0001f) { /* its middle is inside: out over the long side */
        a = 0.0f;
        b = cb < 0.0f ? -1.0f : 1.0f;
        d = 1.0f;
        r += w->thick - fabsf(cb);
        *nx = -b * w->az;
        *nz = b * w->ax;
        return r;
    }
    a /= d;
    b /= d;
    *nx = a * w->ax - b * w->az;
    *nz = a * w->az + b * w->ax;
    return r - d;
}

static void WallSet(s32 no, f32 x, f32 z, f32 lng, f32 thick, f32 deg)
{
    WALL *w = &g.wall[no];

    w->x = x;
    w->z = z;
    w->lng = lng;
    w->thick = thick;
    w->ax = cosf(deg * RAD);
    w->az = -sinf(deg * RAD);
}

enum { W_LEFT, W_RIGHT, W_SLING_L, W_SLING_R, W_LOW_L, W_LOW_R, W_BACK, W_POST_L, W_POST_R, W_FRONT, W_NUM };

static void WallsCreate(void)
{
    WallSet(W_LEFT, -8.0f, 0.0f, 5.0f, 0.3f, 90.0f);
    WallSet(W_RIGHT, 8.0f, 0.0f, 5.0f, 0.3f, 90.0f);
    WallSet(W_SLING_L, -5.0f, -7.0f, 4.5f, 0.5f, 225.0f);
    WallSet(W_SLING_R, 5.0f, -7.0f, 4.5f, 0.5f, 135.0f);
    WallSet(W_LOW_L, -8.0f, 4.2f, 5.5f, 0.5f, 312.0f);
    WallSet(W_LOW_R, 8.0f, 4.2f, 5.5f, 0.5f, 47.0f);
    WallSet(W_BACK, 0.0f, -9.3f, 5.0f, 0.5f, 0.0f);
    WallSet(W_POST_L, -4.3f, 11.0f, 1.5f, 0.3f, 90.0f);
    WallSet(W_POST_R, 4.3f, 11.0f, 1.5f, 0.3f, 90.0f);
    WallSet(W_FRONT, 0.0f, 13.5f, 6.0f, 0.5f, 0.0f);
}

static void FlipWall(s32 side, WALL *w)
{
    f32 a = g.flip[side].deg * RAD, m = side ? -1.0f : 1.0f;

    w->x = side ? FLIP_X : -FLIP_X;
    w->z = FLIP_Z;
    w->lng = FLIP_LONG;
    w->thick = FLIP_THICK;
    w->ax = m * cosf(a);
    w->az = sinf(a);
}

/* ---- the balls ----------------------------------------------------------------------------------------------- */
static void BallFlip(BALL *b, s32 side)
{
    FLIP *f = &g.flip[side];
    WALL w;
    f32 deep, nx, nz, rx, rz, om, arm, v, j;

    FlipWall(side, &w);
    deep = WallDeep(&w, b->x, b->z, BALL_R, &nx, &nz);
    if (deep <= 0.0f || b->y > 2.4f) {
        return;
    }
    /* the point it touches runs round the pivot */
    rx = b->x - nx * BALL_R - w.x;
    rz = b->z - nz * BALL_R - w.z;
    om = f->speed * 60.0f * RAD * (side ? -1.0f : 1.0f); /* its angle grows from x to z on the left, the other way on the right */
    v = (b->vx + om * rz) * nx + (b->vz - om * rx) * nz;
    b->x += nx * deep;
    b->z += nz * deep;
    if (v >= 0.0f) {
        return;
    }
    arm = rx * nz - rz * nx;
    j = f->speed == 0.0f ? -(1.0f + BOUNCE) * v : -(1.0f + BOUNCE) * v / (1.0f + arm * arm / FLIP_MASS);
    b->vx += nx * j;
    b->vz += nz * j;
    Knock(b, f->speed == 0.0f ? KNOCK_WALL : KNOCK_ARM, -v, nx, nz);
}

static void BallStep(BALL *b, s32 no)
{
    BALL *o = &g.ball[1 - no];
    f32 nx, nz, deep, d, v, k;
    s32 i;

    d = 1.0f - SLOW * DT;
    b->vx *= d;
    b->vz = b->vz * d + DOWNHILL * DT;
    if (b->z > HOLE_Z && b->y > 0.5f && fabsf(b->x) > HOLE_X) { /* beside the hole the floor leans inwards */
        b->vx += (b->x > 0.0f ? -3.4f : 3.4f) * DT;
    }
    b->x += b->vx * DT;
    b->z += b->vz * DT;
    if (b->z > HOLE_Z && (fabsf(b->x) < HOLE_X || b->y < 0.9f)) {
        b->vy -= FALL * DT;
        b->y += b->vy * DT;
        if (b->y < 0.0f) {
            b->x = Mg10Clamp(b->x, -1.2f, 1.2f);
            b->z = Mg10Clamp(b->z, 10.6f, 12.4f);
        }
    }
    else if (b->y > BALL_R || b->vy > 0.0f) {
        b->vy -= FALL * DT;
        b->y += b->vy * DT;
        if (b->y > CEILING) {
            b->y = CEILING;
            b->vy = 0.0f;
        }
        if (b->y <= BALL_R) {
            if (b->vy <= -2.0f && b->x < 7.0f && b->z < 10.0f && mg10.step == MG10_STEP_PLAY) {
                SeLoud(M1006_SE_BOUNCE, -b->vy, 20.0f);
            }
            b->y = BALL_R;
            b->vy = 0.0f;
        }
    }
    if (b->y < 0.0f) {
        return;
    }
    for (i = 0; i < W_NUM; i++) {
        if (i == W_RIGHT && b->alone) {
            continue;
        }
        deep = WallDeep(&g.wall[i], b->x, b->z, BALL_R, &nx, &nz);
        if (deep <= 0.0f) {
            continue;
        }
        k = 0.0f;
        if ((i == W_SLING_L || i == W_SLING_R) && g.slingTime[i - W_SLING_L] > 10) {
            nx = i == W_SLING_L ? 0.7071f : -0.7071f; /* always into the field */
            nz = 0.7071f;
            if (b->vx * nx + b->vz * nz < -0.5f) {
                k = SLING_KICK;
                g.slingTime[i - W_SLING_L] = 0;
            }
        }
        v = Bounce(b, nx, nz, deep, 0.0f, 0.0f, k);
        Knock(b, k > 0.0f ? KNOCK_SLING : KNOCK_WALL, v, nx, nz);
    }
    for (i = 0; i < 2; i++) {
        BallFlip(b, i);
    }
    nx = b->x - g.bumpX;
    nz = b->z - g.bumpZ;
    d = sqrtf(nx * nx + nz * nz);
    if (d < BUMPER_R + BALL_R && d > 0.001f) {
        nx /= d;
        nz /= d;
        v = Bounce(b, nx, nz, BUMPER_R + BALL_R - d, g.bumpVx, g.bumpVz, BUMPER_KICK);
        if (v > 0.0f) {
            g.bumpHit = 0;
            Knock(b, KNOCK_BUMPER, v, nx, nz);
        }
    }
    if (no == 0 && o->state == BALL_ROLLS && !b->alone && !o->alone) {
        nx = b->x - o->x;
        nz = b->z - o->z;
        d = sqrtf(nx * nx + nz * nz);
        if (d < 2.0f * BALL_R && d > 0.001f && fabsf(b->y - o->y) < 1.0f) {
            nx /= d;
            nz /= d;
            d = 0.5f * (2.0f * BALL_R - d);
            b->x += nx * d;
            b->z += nz * d;
            o->x -= nx * d;
            o->z -= nz * d;
            v = (b->vx - o->vx) * nx + (b->vz - o->vz) * nz;
            if (v < 0.0f) {
                d = -0.5f * (1.0f + BOUNCE) * v;
                b->vx += nx * d;
                b->vz += nz * d;
                o->vx -= nx * d;
                o->vz -= nz * d;
                Knock(b, KNOCK_BALL, -v, nx, nz);
            }
        }
    }
}

static void BallShow(BALL *b)
{
    static const s32 fix[3] = { 1, 2, 0 };
    Mtx m;
    Vec axis;
    f32 dx = b->x - b->fromX, dz = b->z - b->fromZ, d = sqrtf(dx * dx + dz * dz), n;
    s32 i, k;

    ModelShow(b->mdl, b->state == BALL_LIFT || b->state == BALL_ROLLS);
    if (b->mdl < 0) {
        return;
    }
    if (d > 0.0001f) { /* it rolls */
        axis.x = dz / d;
        axis.y = 0.0f;
        axis.z = -dx / d;
        MTXRotAxisRad(m, &axis, d / BALL_R);
        MTXConcat(m, b->turn, b->turn);
        for (i = 0; i < 3; i++) { /* the columns stay one long */
            n = 0.0f;
            for (k = 0; k < 3; k++) {
                n += b->turn[k][i] * b->turn[k][i];
            }
            n = 1.0f / sqrtf(n);
            for (k = 0; k < 3; k++) {
                b->turn[k][i] *= n;
            }
        }
        i = mg10.count % 3; /* and at right angles */
        k = fix[i];
        n = b->turn[0][i] * b->turn[0][k] + b->turn[1][i] * b->turn[1][k] + b->turn[2][i] * b->turn[2][k];
        b->turn[0][k] -= n * b->turn[0][i];
        b->turn[1][k] -= n * b->turn[1][i];
        b->turn[2][k] -= n * b->turn[2][i];
        MTXCopy(b->turn, Hu3DData[b->mdl].mtx);
        b->rolled += d / BALL_R * 57.29578f;
        if (b->rolled >= 40.0f) {
            b->rolled = 0.0f;
            if (b->y < 1.05f && b->y > 0.0f && b->state == BALL_ROLLS && mg10.step == MG10_STEP_PLAY) {
                SeLoud(M1006_SE_ROLL, d * 60.0f, 30.0f);
            }
        }
    }
    Put(b->mdl, b->x + g.shakeX, b->y, b->z + g.shakeZ);
}

static void BallsFrame(void)
{
    BALL *b;
    s32 i, k;
    f32 d;

    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        b->fromX = b->x;
        b->fromZ = b->z;
        for (k = 0; k < 6; k++) {
            b->quiet[k] -= b->quiet[k] > 0;
        }
    }
    for (k = 0; k < STEPS; k++) {
        for (i = 0; i < BALLS; i++) {
            if (g.ball[i].state == BALL_ROLLS) {
                BallStep(&g.ball[i], i);
            }
        }
    }
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        if (b->state != BALL_ROLLS) {
            continue;
        }
        d = sqrtf(b->vx * b->vx + b->vz * b->vz);
        if (d > 28.0f) { /* guess: about what a full swing of a flipper gives */
            b->vx *= 28.0f / d;
            b->vz *= 28.0f / d;
        }
        b->lies = d < 1.0f ? b->lies + 1 : 0;
        if (d < 0.3f && b->y > 0.0f) { /* it must not lie anywhere for ever */
            b->vx += (b->x > 0.0f ? -1.0f : 1.0f) * (b->z > 9.0f ? 5.0f : 0.05f);
        }
        if (b->y <= -5.0f && b->y - b->vy / 60.0f > -5.0f) {
            g.holeFlash = 60;
        }
        if (b->y <= -10.0f) {
            b->state = BALL_LOST;
            b->vx = b->vy = b->vz = 0.0f;
            g.lostTime = 0;
        }
    }
}

/* the lift brings a lost ball back, the door pushes it out onto the table */
static void SupplyFrame(void)
{
    BALL *b = &g.ball[g.supplyBall];
    s32 t = ++g.supplyTime, i;

    g.lostTime++;
    switch (g.supply) {
        case SUP_IDLE:
            if (!g.play || g.lostTime < 31) {
                break;
            }
            for (i = 0; i < BALLS; i++) {
                if (g.ball[i].state == BALL_LOST) {
                    g.supplyBall = i;
                    b = &g.ball[i];
                    b->state = BALL_LIFT;
                    b->x = b->fromX = 9.485f;
                    b->y = -1.0f;
                    b->z = b->fromZ = -1.069f;
                    b->vx = b->vy = b->vz = 0.0f;
                    g.supply = SUP_UP;
                    g.supplyTime = 0;
                    Mg10Se(M1006_SE_SUPPLY);
                    break;
                }
            }
            break;
        case SUP_UP:
            b->y = -1.0f + 2.0f * Mg10Clamp(t / 15.0f, 0.0f, 1.0f);
            if (t >= 15) {
                g.supply = SUP_WAIT;
                g.supplyTime = 0;
            }
            break;
        case SUP_WAIT:
            if (t >= 12) {
                g.supply = SUP_DOOR;
                g.supplyTime = 0;
                g.gateTo = 0;
                Mg10Se(M1006_SE_GATE);
            }
            break;
        case SUP_DOOR:
            g.doorAt = Mg10Clamp(t / 35.0f, 0.0f, 1.0f);
            b->x = 9.485f - 0.175f * g.doorAt;
            b->y = 1.04f - 0.04f * g.doorAt;
            if (-1.069f + 1.589f * g.doorAt > b->z) {
                b->z = -1.069f + 1.589f * g.doorAt;
            }
            if (t >= 35) {
                b->state = BALL_ROLLS;
                b->alone = 1;
                b->vx = -1.0f;
                b->vz = 0.5f;
                g.supply = SUP_OPEN;
                g.supplyTime = 0;
            }
            break;
        case SUP_OPEN:
            if (b->x > 8.5f && b->vx > -1.0f) {
                b->vx = -1.0f;
            }
            if (b->x < 6.6f) {
                b->alone = 0;
            }
            if (b->x < 2.4375f || b->state != BALL_ROLLS || t > 240) {
                b->alone = 0;
                g.gateTo = 1;
                g.supply = SUP_SINK;
                g.supplyTime = 0;
                Mg10Se(M1006_SE_GATE);
            }
            break;
        case SUP_SINK:
            g.doorAt = Mg10Clamp(1.0f - t / 35.0f, 0.0f, 1.0f);
            if (t >= 35) {
                g.supply = SUP_IDLE;
                g.supplyTime = 0;
            }
            break;
    }
    g.gateAt = Mg10Clamp(g.gateAt + (g.gateTo ? 1.0f : -1.0f) / 35.0f, 0.0f, 1.0f);
    if (g.doorPart != NULL) {
        g.doorPart->mesh.base.pos.z = 111.7f * g.doorAt;
    }
    Put(g.gate, g.shakeX, 0.0f, 3.77f * g.gateAt + g.shakeZ);
    Put(g.lift, 9.485f + g.shakeX, (g.supply == SUP_UP || g.supply == SUP_WAIT || g.supply == SUP_DOOR ? b->y - 1.0f : (g.supply == SUP_SINK ? -0.05f * (t > 30 ? 30 : t) : (g.supply == SUP_OPEN ? 0.0f : -1.5f))),
        -1.069f + g.shakeZ);
}

/* ---- the table ----------------------------------------------------------------------------------------------- */
static void BumperFrame(void)
{
    f32 t, x0, z0, x1, z1, a;
    s32 leg;

    if (mg10.step == MG10_STEP_PLAY) {
        g.bumpTime += g.bumpDir;
        g.bumpTime = (g.bumpTime + 6 * BUMPER_LEG) % (6 * BUMPER_LEG);
    }
    leg = g.bumpTime / BUMPER_LEG;
    t = (f32)(g.bumpTime % BUMPER_LEG) / BUMPER_LEG;
    a = (-30.0f + 60.0f * leg) * RAD;
    x0 = BUMPER_WAY * sinf(a);
    z0 = BUMPER_WAY * cosf(a);
    a += 60.0f * RAD;
    x1 = BUMPER_WAY * sinf(a);
    z1 = BUMPER_WAY * cosf(a);
    g.bumpX = x0 + (x1 - x0) * t;
    g.bumpZ = z0 + (z1 - z0) * t;
    g.bumpVx = (x1 - x0) * g.bumpDir * 60.0f / BUMPER_LEG;
    g.bumpVz = (z1 - z0) * g.bumpDir * 60.0f / BUMPER_LEG;
    g.bumpHit++;
    Put(g.bumper, g.bumpX + g.shakeX, 0.0f, g.bumpZ + g.shakeZ);
}

#define SHAKE_LEG 3
#define SHAKE_ALL (SHAKE_LEG * 4 * 3 + SHAKE_LEG)

static void ShakeStart(void)
{
    g.shake = SHAKE_ALL;
    g.blinkFloor = 40;
    Mg10Se(M1006_SE_SHAKE);
    Mg10RumbleAll(30);
}

static void ShakeFrame(void)
{
    static const s8 side[4][2] = { { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } }; /* the corners' order is a guess */
    f32 x = 0.0f, z = 0.0f;
    s32 k, i;

    g.shakeOldX = g.shakeX;
    g.shakeOldZ = g.shakeZ;
    if (g.shake > 0) {
        g.shake--;
        if (g.shake >= SHAKE_LEG) {
            k = ((g.shake - SHAKE_LEG) / SHAKE_LEG) & 3;
            x = 0.2f * side[k][0];
            z = 0.16f * side[k][1];
        }
        k = g.shake % SHAKE_LEG + 1;
        g.shakeX += (x - g.shakeX) / k;
        g.shakeZ += (z - g.shakeZ) / k;
    }
    else {
        g.shakeX = g.shakeZ = 0.0f;
    }
    g.blinkFloor -= g.blinkFloor > 0;
    if (g.shakeX != g.shakeOldX || g.shakeZ != g.shakeOldZ) {
        Put(g.table, g.shakeX, 0.0f, g.shakeZ);
        Put(g.door, g.shakeX, 0.0f, g.shakeZ);
        for (i = 0; i < 2; i++) {
            Put(g.sling[i], g.shakeX, 0.0f, g.shakeZ);
        }
    }
}

static void SlingFrame(void)
{
    /* the bar jumps forward, two frames each */
    static const f32 at[10] = { 0.03f, -0.03f, -0.1f, 0.12f, 0.52f, 0.73f, 0.14f, -0.05f, 0.02f, 0.03f };
    s32 i, k;
    f32 t;

    for (i = 0; i < 2; i++) {
        t = ++g.slingTime[i] * 0.5f;
        k = (s32)t;
        t -= k;
        if (g.bar[i] != NULL) {
            g.bar[i]->mesh.base.pos.z = MG10_M * (k >= 9 ? at[0] : at[k] + (at[k + 1] - at[k]) * t);
        }
    }
}

static void BeamsFrame(void)
{
    /* two of the four beams, eight keys in 400 frames: x, y in metres, degrees; the other two are their mirror pictures */
    static const f32 key[2][8][3] = {
        { { 0.0f, -0.61f, 0.0f }, { 3.68f, 1.3f, -13.33f }, { 5.66f, 1.92f, -20.0f }, { 3.44f, 1.21f, -12.5f }, { 0.0f, -0.61f, 0.0f }, { -2.96f, -3.12f, 12.5f }, { -4.45f, -4.92f, 20.0f }, { -3.14f, -3.31f, 13.33f } },
        { { 0.0f, -0.61f, 0.0f }, { 2.94f, -5.04f, -13.33f }, { 4.0f, -7.48f, -20.0f }, { 2.78f, -4.74f, -12.5f }, { 0.0f, -0.61f, 0.0f }, { -3.61f, 2.83f, 12.5f }, { -6.11f, 4.49f, 20.0f }, { -3.88f, 3.03f, 13.33f } },
    };
    s32 i, k = mg10.count % 400;
    f32 t = (k % 50) / 50.0f, m;
    const f32 *a, *b;

    k /= 50;
    for (i = 0; i < 4; i++) {
        if (g.beam[i] == NULL) {
            continue;
        }
        a = key[i / 2][k];
        b = key[i / 2][(k + 1) % 8];
        m = i & 1 ? -1.0f : 1.0f;
        g.beam[i]->mesh.base.pos.x = m * MG10_M * (a[0] + (b[0] - a[0]) * t);
        g.beam[i]->mesh.base.pos.y = MG10_M * (a[1] + (b[1] - a[1]) * t);
        g.beam[i]->mesh.base.rot.z = m * (a[2] + (b[2] - a[2]) * t);
    }
}

/* ---- Bowser's player ----------------------------------------------------------------------------------------- */
static s32 HeroesSide(void)
{
    s32 i;
    f32 x = 0.0f;

    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out && fabsf(mg10Hero[i].pos.x) >= 4.0f * MG10_M) {
            x += mg10Hero[i].pos.x;
        }
    }
    return x > 0.0f ? 1 : (x < 0.0f ? -1 : 0);
}

static void ComSide(s32 side, s32 level)
{
    static const f32 lead[5] = { 1.5f, 0.75f, 0.25f, 0.05f, 0.05f };
    static const s16 miss[5] = { 90, 70, 45, 30, 4 };
    COM *c = &g.com[side];
    BALL *b;
    f32 front = -100.0f, line, h;
    s32 i, press = 0;

    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        if (b->state == BALL_ROLLS && (b->x > 0.0f) == side && b->y > -1.0f && b->z > front) {
            front = b->z;
        }
    }
    if (!c->active && front >= 3.0f && front <= 4.0f) {
        c->active = 1;
        c->lead = Between(-lead[level], lead[level]);
        if (level >= 3) {
            c->lead += (g.bumpX > 0.0f) == side ? -0.2f : 0.3f;
        }
    }
    else if (front < 3.0f) {
        c->active = 0;
    }
    if (c->hold > 0) {
        if (--c->hold == 0) {
            c->miss = miss[level];
        }
        g.flip[side].want = c->hold > 0;
        return;
    }
    line = 7.0f + c->lead;
    if (c->miss > 0) {
        c->miss--;
        line = 8.02f;
    }
    if (level == 4) { /* a little sooner or later and the ball flies to the side where most of them are */
        i = HeroesSide() * (side ? 1 : -1);
        line += i > 0 ? 0.5f : (i < 0 ? -0.5f : 0.0f);
    }
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        if (b->state != BALL_ROLLS || (b->x > 0.0f) != side || b->y <= -1.0f || b->z >= 9.0f) {
            continue;
        }
        if (fabsf(b->x) >= 5.5f && b->x * b->vx >= 0.0f) {
            continue;
        }
        h = level == 4 ? Mg10Clamp(0.3f - 0.3f * b->vz / 6.0f, -0.5f, 0.25f) : 0.0f;
        press |= b->z >= line + h || (b->z >= 8.0f && b->z <= 8.5f) || (b->lies > 60 && b->z > 6.5f && b->z < 8.0f);
    }
    if (press && g.lock == 0) {
        c->hold = 16;
        g.flip[side].want = 1;
        if (level < 2 && g.com[1 - side].miss < 60) {
            g.com[1 - side].miss = 60;
        }
    }
}

/* the app: two buttons to hold, one to shake (or shake the phone). A controller: L and R, or left and right on the D-pad or
 * the stick; A shakes */
static void BowserPlay(void)
{
    s32 i;

    g.flip[0].want = g.flip[1].want = 0;
    if (mg10Bk.com) {
        for (i = 0; i < 2; i++) {
            ComSide(i, Mg10BowserLevel());
        }
        return;
    }
    g.flip[0].want = mg10Bk.tap[0] == 1 || (mg10Bk.btn & (PAD_TRIGGER_L | PAD_BUTTON_LEFT)) || mg10Bk.sx < -0.6f;
    g.flip[1].want = mg10Bk.tap[1] == 1 || (mg10Bk.btn & (PAD_TRIGGER_R | PAD_BUTTON_RIGHT)) || mg10Bk.sx > 0.6f;
    if ((Mg10BowserTap(2) >= 0 || (mg10Bk.down & PAD_BUTTON_A)) && g.lock == 0) {
        ShakeStart();
        g.lock = TILT_LOCK;
        for (i = 0; i < 4; i++) {
            if (mg10Hero[i].state == ST_FREE) {
                Mg10HeroMot(&mg10Hero[i], H_STUMBLE, -1, 1.0f);
                Mg10HeroState(&mg10Hero[i], ST_STUMBLE);
            }
        }
    }
}

static void FlipsFrame(void)
{
    static const s16 up[2] = { M1006_SE_ARM_L_UP, M1006_SE_ARM_R_UP };
    static const s16 down[2] = { M1006_SE_ARM_L_DOWN, M1006_SE_ARM_R_DOWN };
    FLIP *f;
    f32 old;
    s32 i, press;

    g.lock -= g.lock > 0;
    for (i = 0; i < 2; i++) {
        f = &g.flip[i];
        press = g.play && f->want && g.lock == 0;
        if (press != f->up) {
            f->up = press;
            if (press) {
                f->lamp = 0;
            }
            if (g.play) {
                Mg10Se(press ? up[i] : down[i]);
            }
        }
        f->lamp++;
        if (press && f->lamp > 1) {
            f->lamp = 1;
        }
        old = f->deg;
        f->deg = Mg10Clamp(f->deg + (press ? -FLIP_FAST : FLIP_BACK), FLIP_UP, FLIP_REST);
        f->speed = f->deg - old;
        if (f->mdl >= 0) {
            Put(f->mdl, (i ? FLIP_X : -FLIP_X) + g.shakeX, 0.0f, FLIP_Z + g.shakeZ);
            Hu3DModelRotSet(f->mdl, 0.0f, i ? f->deg : 180.0f - f->deg, 0.0f);
        }
        if (f->arm == NULL) {
            continue;
        }
        Hu3DModelPosSet(f->arm->mdl, g.shakeX * MG10_M, 24.0f, 250.0f + g.shakeZ * MG10_M);
        if (f->armTime > ARM_IN) { /* he is there: his hand presses and lets go */
            f->push = Mg10Clamp(f->push + (press || g.shake > 0 ? 0.5f : -0.125f), 0.0f, 1.0f);
            Mg10MorphFrame(f->arm, ARM_REST + (ARM_PRESS - ARM_REST) * f->push);
        }
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void HeroHit(MG10HERO *h, BALL *b)
{
    HuVecF at = h->pos;
    f32 dx = h->pos.x - b->fromX * MG10_M, dz = h->pos.z - b->fromZ * MG10_M, a;

    a = atan2f(dx, dz) * 57.29578f;
    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1006_SE_HEART);
    omVibrate(h->no, 20, 6, 6);
    g.alarm = 60;
    h->n[0] = 0;
    h->wait = 0;
    if (Mg10HeroHurt(h, DAMAGE)) {
        CharFXPlay(h->charNo, 0x121);
        Mg10Se(M1006_SE_THROWN);
        h->to.x = dx < 0.0f ? -25.0f : 25.0f;
        h->to.y = 54.0f;
        h->to.z = 0.0f;
        h->yaw = h->rot.y = dx < 0.0f ? 90.0f : -90.0f;
        Mg10HeroMot(h, H_THROWN, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    h->to.x = sinf(a * RAD);
    h->to.z = cosf(a * RAD);
    h->f[3] = 8.0f; /* how far it pushes him is a guess: about 80 */
    if (fabsf(Mg10Diff(a, h->rot.y)) < 90.0f) { /* it came from behind */
        h->yaw = h->rot.y = a;
        Mg10HeroMot(h, H_BACK, -1, 1.0f);
    }
    else {
        h->yaw = h->rot.y = a + 180.0f;
        Mg10HeroMot(h, H_FRONT, -1, 1.0f);
    }
    Mg10HeroState(h, ST_HIT);
}

static void HeroTouch(MG10HERO *h)
{
    BALL *b;
    f32 dx, dz;
    s32 i;

    if (!g.play || h->out || h->blink > 0 || (h->state != ST_FREE && h->state != ST_STUMBLE)) {
        return;
    }
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        dx = h->pos.x / MG10_M - b->x;
        dz = h->pos.z / MG10_M - b->z;
        if (b->state == BALL_ROLLS && b->y > 0.0f && dx * dx + dz * dz < HIT_R * HIT_R) {
            HeroHit(h, b);
            return;
        }
    }
}

/* walls, flippers and the bumper keep him out */
static void HeroLimit(MG10HERO *h)
{
    f32 x = h->pos.x / MG10_M, z = h->pos.z / MG10_M, nx, nz, d;
    WALL w;
    s32 i;

    nx = x - g.bumpX;
    nz = z - g.bumpZ;
    d = sqrtf(nx * nx + nz * nz);
    if (d < HERO_BUMPER && d > 0.001f) {
        x = g.bumpX + nx / d * HERO_BUMPER;
        z = g.bumpZ + nz / d * HERO_BUMPER;
    }
    for (i = 0; i <= W_BACK; i++) {
        d = WallDeep(&g.wall[i], x, z, HERO_R, &nx, &nz);
        if (d > 0.0f) {
            x += nx * d;
            z += nz * d;
        }
    }
    for (i = 0; i < 2; i++) {
        FlipWall(i, &w);
        d = WallDeep(&w, x, z, HERO_R, &nx, &nz);
        if (d > 0.0f) {
            x += nx * d;
            z += nz * d;
        }
    }
    x = Mg10Clamp(x, -7.2f, 7.2f);
    z = Mg10Clamp(z, -8.3f, 8.8f); /* the front: a guess */
    h->pos.x = x * MG10_M;
    h->pos.y = 0.0f;
    h->pos.z = z * MG10_M;
}

static void ComWay(MG10HERO *h, f32 x, f32 z, s32 frames)
{
    h->f[0] = x;
    h->f[1] = z;
    h->wait = frames;
}

/* the computer: it walks about, stands, and steps out of the line of a ball that comes near */
static void HeroCom(MG10HERO *h, f32 *x, f32 *z)
{
    static const s16 walk[5][2] = { { 30, 12 }, { 26, 11 }, { 24, 10 }, { 20, 9 }, { 16, 8 } };
    static const s16 stand[5][2] = { { 25, 10 }, { 20, 5 }, { 10, 5 }, { 3, 3 }, { 3, 3 } };
    static const s16 dodge[5] = { 12, 10, 8, 6, 4 };
    static const f32 sees[5] = { 2.0f, 2.5f, 2.9f, 3.3f, 4.0f };
    static const s16 ahead[5] = { 0, 0, 0, 5, 40 };
    s32 l = Mg10HeroLevel(h), i, k;
    f32 hx = h->pos.x / MG10_M, hz = h->pos.z / MG10_M, dx, dz, d, v, side, near = 100.0f, vx = 0.0f, vz = 0.0f, px = 0.0f, pz = 0.0f, bx, bz;
    BALL *b;

    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        if (b->state != BALL_ROLLS || b->y < 0.0f) {
            continue;
        }
        for (k = 0; k <= ahead[l]; k += 5) { /* the best ones see where it will be */
            bx = b->x + b->vx * k / 60.0f;
            bz = b->z + b->vz * k / 60.0f;
            dx = hx - bx;
            dz = hz - bz;
            d = sqrtf(dx * dx + dz * dz);
            if (d < sees[l] && d + k * 0.02f < near) {
                near = d + k * 0.02f;
                vx = b->vx;
                vz = b->vz;
                px = bx;
                pz = bz;
            }
        }
    }
    h->wait--;
    if (near < 100.0f && (l >= 3 || mg10.count % 3 == 0 || h->n[0] == 2)) {
        if (h->n[0] != 2 || h->wait <= 0) {
            dx = hx - px;
            dz = hz - pz;
            v = sqrtf(vx * vx + vz * vz);
            if (v < 1.0f) { /* it hardly moves: straight away from it */
                d = sqrtf(dx * dx + dz * dz) + 0.001f;
                ComWay(h, dx / d, dz / d, dodge[l] + Dice(dodge[l]));
            }
            else {
                side = dx * vz - dz * vx < 0.0f ? -1.0f : 1.0f;
                bx = side * vz / v;
                bz = -side * vx / v;
                if (fabsf(hx + bx * 1.5f) > 7.0f || hz + bz * 1.5f < -8.0f) { /* a wall is there */
                    bx = -bx;
                    bz = -bz;
                }
                ComWay(h, bx, bz, dodge[l] + Dice(dodge[l]));
            }
            h->n[0] = 2;
        }
    }
    else if (l == 4) { /* he keeps the bumper between himself and the flippers */
        if (h->wait <= 0) {
            dx = Mg10Clamp(g.bumpX * 1.6f, -6.0f, 6.0f) - hx;
            dz = -4.5f - hz;
            d = sqrtf(dx * dx + dz * dz);
            if (d < 0.6f) {
                ComWay(h, 0.0f, 0.0f, 4);
            }
            else {
                ComWay(h, dx / d, dz / d, 6);
            }
            h->n[0] = 1;
        }
    }
    else if (h->wait <= 0) {
        if (h->n[0] != 1) {
            dx = Between(-6.0f, 6.0f) - hx;
            dz = Between(-7.5f, 3.0f) - hz;
            d = sqrtf(dx * dx + dz * dz) + 0.01f;
            ComWay(h, 0.6f * dx / d, 0.6f * dz / d, walk[l][0] + Dice(walk[l][1] + 1));
            h->n[0] = 1;
        }
        else {
            ComWay(h, 0.0f, 0.0f, stand[l][0] + Dice(stand[l][1] + 1));
            h->n[0] = 0;
        }
    }
    *x = h->f[0];
    *z = h->f[1];
}

static void HeroFree(MG10HERO *h)
{
    static const GXColor grey = { 210, 210, 220, 110 };
    GXColor col = grey;
    HuVecF at, v;
    f32 x = 0.0f, z = 0.0f, d;

    if (g.play) {
        if (h->com) {
            HeroCom(h, &x, &z);
        }
        else {
            Mg10HeroStick(h, &x, &z);
            z = -z;
        }
    }
    d = sqrtf(x * x + z * z);
    if (d > 1.0f) {
        x /= d;
        z /= d;
        d = 1.0f;
    }
    if (d > 0.05f) {
        h->yaw = atan2f(x, z) * 57.29578f;
        h->pos.x += x * RUN_SPEED;
        h->pos.z += z * RUN_SPEED;
        if (d <= 0.55f) {
            Mg10HeroMot(h, H_WALK, -1, 2.0f * d);
        }
        else {
            Mg10HeroMot(h, H_RUN, -1, 0.4f + 0.8f * d);
        }
        if (d > 0.7f && (mg10.count + h->no * 3) % 10 == 0) {
            at = h->pos;
            at.y += 10.0f;
            v.x = -x;
            v.y = 1.0f;
            v.z = -z;
            Mg10FxEmit(g.smoke, &at, &v, 34.0f, 1.0f, 16, &col);
        }
    }
    else if (h->now != H_IDLE) {
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
    }
}

static void HeroFrame(MG10HERO *h)
{
    switch (h->state) {
        case ST_FREE:
            HeroFree(h);
            break;
        case ST_HIT:
            h->pos.x += h->to.x * h->f[3];
            h->pos.z += h->to.z * h->f[3];
            h->f[3] *= 0.9f;
            if (Mg10HeroMotEnd(h) || h->time > 45) {
                h->blink = BLINK;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_STUMBLE:
            if (h->time >= STUMBLE) {
                h->wait = 0;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_THROWN: /* off the table, to the side */
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->to.y -= 1.36f;
            h->to.y = h->to.y < -18.0f ? -18.0f : h->to.y;
            h->rot.x += 9.0f;
            if (h->pos.y < -900.0f || h->time > 240) {
                h->rot.x = 0.0f;
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            break;
    }
    if (h->state != ST_THROWN && h->state != ST_GONE) {
        HeroLimit(h);
        HeroTouch(h);
    }
}

/* for the app. 0: seconds, bit 5 the game runs, bit 6 the computer plays him. 1: bits 0-3 the heroes who are in, bit 4 the
 * flippers are dead, bits 5 and 6 a flipper is up. 2 and 3: where each ball is, 4 bits x and 4 bits z, 255 = nowhere */
static void Info(void)
{
    BALL *b;
    s32 i, x, z;

    BowserModeLiveInfo(0, Mg10TimerSec() | (g.play ? 32 : 0) | (mg10Bk.com ? 64 : 0));
    BowserModeLiveInfo(1, Mg10HeroMask() | (g.lock > 0 ? 16 : 0) | (g.flip[0].up ? 32 : 0) | (g.flip[1].up ? 64 : 0));
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        x = (s32)Mg10Clamp((b->x + 8.0f), 0.0f, 15.0f);
        z = (s32)Mg10Clamp((b->z + 9.0f) * 0.75f, 0.0f, 14.0f);
        BowserModeLiveInfo(2 + i, b->state == BALL_ROLLS && b->y > 0.0f ? x | (z << 4) : 255);
    }
}

static void Frame(void)
{
    s32 i;

    ShakeFrame();
    if (g.play) {
        BowserPlay();
    }
    FlipsFrame();
    BumperFrame();
    SlingFrame();
    SupplyFrame();
    BallsFrame();
    for (i = 0; i < BALLS; i++) {
        BallShow(&g.ball[i]);
    }
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    if (g.play) {
        Mg10HeroPush(HERO_R * MG10_M);
    }
    BeamsFrame();
    g.alarm -= g.alarm > 0;
    g.holeFlash -= g.holeFlash > 0;
    LightsFrame();
    if (mg10.mode) {
        Info();
    }
}

/* ---- setup --------------------------------------------------------------------------------------------------- */
static void LightsCreate(void)
{
    s32 pass;

    for (pass = 1; pass >= 0; pass--) { /* count them, then note them */
        g.lightNum = 0;
        LightsFind(g.table, 0, pass);
        LightsFind(g.display, 0, pass);
        LightsFind(g.flash, 0, pass);
        LightsFind(g.bumper, 0, pass);
        LightsFind(g.sling[0], 0, pass);
        LightsFind(g.sling[1], 1, pass);
        LightsFind(g.flip[0].mdl, 0, pass);
        LightsFind(g.flip[1].mdl, 1, pass);
        if (pass && g.lightNum > 0) {
            g.light = HuMemDirectMallocNum(HEAP_MODEL, g.lightNum * sizeof(LIGHT), HU_MEMNUM_OVL);
        }
    }
}

static void BallsCreate(void)
{
    HSFDATA *hsf;
    GXColor *c;
    BALL *b;
    s32 i, k, n;

    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        b->mdl = Mg10Model(M1006_DATA_BALL);
        b->x = i ? -2.0f : 2.0f;
        b->y = -10.0f;
        b->z = 10.0f;
        MTXIdentity(b->turn);
        ModelShow(b->mdl, 0);
        if (i == 0 || b->mdl < 0) {
            continue;
        }
        hsf = Hu3DData[b->mdl].hsf; /* the second one is a little green; the tone is matched by eye */
        for (k = 0; k < hsf->colorNum; k++) {
            c = hsf->color[k].data;
            for (n = 0; n < hsf->color[k].count; n++, c++) {
                c->r = c->r * 5 / 8;
                c->b = c->b * 6 / 8;
            }
            DCFlushRange(hsf->color[k].data, hsf->color[k].count * sizeof(GXColor));
        }
    }
}

static void Setup(void)
{
    static HuVecF eye = { 0.0f, 4000.0f, 1.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, 0.0f };
    static const f32 place[4][2] = { { -350.0f, -450.0f }, { -125.0f, -550.0f }, { 125.0f, -550.0f }, { 350.0f, -450.0f } };
    static char *beam[4] = { "pPlane14", "pPlane15", "pPlane16", "pPlane17" };
    MG10HERO *h;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.loop = -1;
    g.gateAt = 1.0f;
    g.gateTo = 1;
    g.bumpHit = 1000;
    g.bumpDir = Dice(2) ? 1 : -1;
    g.slingTime[0] = g.slingTime[1] = 1000;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    WallsCreate();
    Hu3DShadowCreate(30.0f, 500.0f, 6000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Mg10Model(M1006_DATA_SKY);
    Mg10Model(M1006_DATA_CASTLE);
    g.beams = Mg10Model(M1006_DATA_BEAMS);
    for (i = 0; i < 4; i++) {
        g.beam[i] = g.beams < 0 ? NULL : Hu3DModelObjPtrGet(g.beams, beam[i]);
    }
    g.table = Mg10Model(M1006_DATA_TABLE);
    if (g.table >= 0) {
        Hu3DModelShadowMapSet(g.table);
    }
    g.display = Mg10Model(M1006_DATA_DISPLAY);
    g.screen = Mg10Model(M1006_DATA_SCREEN);
    g.back = Mg10Model(M1006_DATA_BACK);
    g.flash = Mg10Model(M1006_DATA_FLASH);
    ModelShow(g.back, 0);
    ModelShow(g.flash, 0);
    g.sling[0] = Mg10Model(M1006_DATA_SLING_L);
    g.sling[1] = Mg10Model(M1006_DATA_SLING_R);
    for (i = 0; i < 2; i++) {
        g.bar[i] = g.sling[i] < 0 ? NULL : Hu3DModelObjPtrGet(g.sling[i], "polySurface610");
        g.flip[i].mdl = Mg10Model(M1006_DATA_FLIP);
        g.flip[i].deg = FLIP_REST;
        g.flip[i].lamp = 1000;
        g.flip[i].arm = Mg10MorphCreate(i ? M1006_DATA_ARM_R : M1006_DATA_ARM_L, 3);
        if (g.flip[i].arm != NULL) {
            Hu3DModelScaleSet(g.flip[i].arm->mdl, 0.8f, 0.8f, 0.8f);
            Hu3DModelDispOff(g.flip[i].arm->mdl);
        }
    }
    g.door = Mg10Model(M1006_DATA_DOOR);
    g.doorPart = g.door < 0 ? NULL : Hu3DModelObjPtrGet(g.door, "polySurface898");
    g.gate = Mg10Model(M1006_DATA_GATE);
    g.lift = Mg10Model(M1006_DATA_LIFT);
    g.bumper = Mg10Model(M1006_DATA_BUMPER);
    BallsCreate();
    LightsCreate();
    Mg10CamFile(M1006_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.smoke = Mg10FxCreate(Mg10Anim(M1006_DATA_SMOKE), 0, 80, 0);
    g.spark = Mg10FxCreate(Mg10Anim(M1006_DATA_SPARK), 0, 60, 1);
    g.glow = Mg10FxCreate(Mg10Anim(M1006_DATA_GLOW), 0, 16, 1);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = place[i][0];
        h->pos.y = 0.0f;
        h->pos.z = place[i][1];
        h->yaw = h->rot.y = 180.0f; /* they look at the big screen */
        Mg10HeroState(h, ST_FREE);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 0.9f);
    mg10Bk.pos.y = -490.0f;
    mg10Bk.pos.z = -2800.0f;
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
    Mg10BowserShow(0);
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
static void Burst(f32 x, f32 y, f32 z, f32 size)
{
    static const GXColor blue = { 150, 230, 255, 230 };
    GXColor col = blue;
    HuVecF p, v;
    s32 i;

    p.x = x * MG10_M;
    p.y = y * MG10_M;
    p.z = z * MG10_M;
    v.x = v.y = v.z = 0.0f;
    Mg10FxEmit(g.glow, &p, &v, size, 12.0f, 14, &col);
    for (i = 0; i < 12; i++) {
        v.x = Between(-9.0f, 9.0f);
        v.y = Between(-4.0f, 10.0f);
        v.z = Between(-6.0f, 9.0f);
        Mg10FxEmit(g.spark, &p, &v, 34.0f, -0.8f, 26, &col);
    }
}

static void Opening(void)
{
    s32 i, c;
    f32 t;

    for (c = 0; c < 400; c++) {
        switch (c) {
            case 80: /* the sign on the screen goes, he is there */
                ModelShow(g.screen, 0);
                ModelShow(g.back, 1);
                ModelShow(g.flash, 1);
                Mg10BowserShow(1);
                Mg10Se(M1006_SE_OP_TV);
                Burst(0.0f, 4.7f, -11.0f, 500.0f);
                break;
            case 120:
                Mg10BowserMot(MP10BK_LAUGH00, MP10BK_IDLE00, 8, 0);
                break;
            case 165:
                Mg10CamPlay(0, 0);
                break;
            case 242:
                Mg10BowserMot(MP10BK_PIN_RAISE00A, MP10BK_PIN_RAISE00B, 8, 0);
                break;
            case 285:
                Mg10BowserMot(MP10BK_PIN_HOLD00A, MP10BK_PIN_HOLD00B, 4, 0);
                Mg10Se(M1006_SE_OP_ARM);
                break;
            case 290:
                Mg10Se(M1006_SE_OP);
                ShakeStart();
                break;
        }
        if (c >= 80 && c <= 90) {
            g.flashNow = (90 - c) * 0.1f;
            ModelShow(g.flash, c < 90);
        }
        if (c >= 171 && c <= 291) { /* the table comes up before him */
            t = (c - 171) / 120.0f;
            mg10Bk.pos.y = -490.0f - 477.0f * Mg10Ease(t);
            mg10Bk.rot.x = -14.6f * Mg10Ease(t);
        }
        if (c >= 285) {
            for (i = 0; i < 2; i++) {
                if (g.flip[i].arm != NULL && c - 285 <= (s32)ARM_IN) {
                    Hu3DModelDispOn(g.flip[i].arm->mdl);
                    Mg10MorphFrame(g.flip[i].arm, c - 285);
                }
            }
        }
        if (c == 380) {
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
        }
        HuPrcVSleep();
    }
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    Mg10BowserShow(0); /* from here on he is behind his screen, out of the picture */
    Mg10CamHold(0, 1);
    for (i = 0; i < 2; i++) {
        g.flip[i].armTime = ARM_REST;
    }
    for (i = 0; i < 4; i++) {
        mg10Hero[i].yaw = mg10Hero[i].rot.y = 0.0f;
    }
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void Play(void)
{
    BALL *b = &g.ball[0];

    g.loop = Mg10Se(M1006_SE_BUMPER_LOOP);
    Mg10TimerSet(SECONDS);
    /* the first ball lies on the lift already */
    g.supplyBall = 0;
    b->state = BALL_LIFT;
    b->x = b->fromX = 9.349f;
    b->y = 1.048f;
    b->z = b->fromZ = 0.481f;
    g.supply = SUP_WAIT;
    g.supplyTime = 11;
    g.play = 1;
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
}

static void Ending(void)
{
    MG10HERO *h;
    BALL *b;
    s32 i, k;

    Mg10SeStop(g.loop);
    g.loop = -1;
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        if ((b->state == BALL_ROLLS || b->state == BALL_LIFT) && b->z <= 14.0f && b->y > 0.0f) {
            Burst(b->x, b->y, b->z, 260.0f);
        }
        b->state = BALL_OVER;
    }
    if (Mg10HeroAlive() == 0) {
        Mg10Se(M1006_SE_B_V_LAUGH);
        for (i = 0; i < 90; i++) {
            HuPrcVSleep();
        }
        return;
    }
    Mg10Se(M1006_SE_B_V_CHAGRIN);
    for (k = 1, i = 0; k && i < 90; i++) { /* until nobody reels any more */
        k = mg10Hero[0].state == ST_HIT || mg10Hero[1].state == ST_HIT || mg10Hero[2].state == ST_HIT || mg10Hero[3].state == ST_HIT;
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            h->yaw = 0.0f; /* to the camera */
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
}

static const MG10DEF def = { 6, MP10MUS_K_002, M1006_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
