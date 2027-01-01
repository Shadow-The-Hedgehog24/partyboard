/* Fire Bar Fury (mg0k03 of Mario Party 10): Bowser holds a big tray over the lava and tilts it. Two bars of fire slide on
 * it; the heroes run and jump for 20 seconds. Every touch costs a heart. Numbers are those of MP10's own code unless a
 * line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1003_data.h"

#define SECONDS 20
#define DAMAGE 1
#define TABLE_Y 100.0f            /* the middle of the tray */
#define BAR_UP 66.0f              /* the bars' middle over it */
#define TILT_MAX 10.0f
#define TILT_SPEED (120.0f / 60.0f)
#define FALL (9.8f / 60.0f * 0.5f * MG10_M)
#define FRICTION 0.99f
#define BAR_FAST (6.0f * MG10_M / 60.0f)
#define BAR_LIMIT_X 652.0f
#define BAR_LIMIT_Z 507.0f
#define BAR_STILL 0.5f            /* slower than this it makes no sound */
#define BAR_R 70.0f
#define HERO_R 40.0f
#define HERO_LIMIT_X 830.0f
#define HERO_LIMIT_Z 685.0f
#define RUN_SPEED (600.0f / 60.0f)
#define JUMP_SPEED (1250.0f / 60.0f)
#define GRAVITY (4900.0f / 3600.0f)
#define HIT_SPEED (2000.0f / 60.0f)
#define BOUNCE_SPEED (1000.0f / 60.0f)
#define BLINK MG10_SEC(2.0f)      /* guess: MP10 keeps this in its main program */
#define LIT_AT MG10_SEC(5.7f)
#define ARMS_AT 330
#define TILT_STEPS 7              /* the app's tilt field: -7..7 both ways in one number */

enum { H_LOOK, H_SURPRISE, H_IDLE, H_RUN, H_JUMP_A, H_JUMP_B, H_JUMP_C, H_BURN, H_FALL, H_LAND, H_THROWN, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_LOOK00, 0, 6, 1 },
    { MP10MOT_SURPRISE00, 0, 10, 0 },
    { MP10MOT_IDLE00, 0, 8, 1 },
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_JUMP00A, 4, 2, 0 },
    { MP10MOT_JUMP00B, 4, 8, 1 },
    { MP10MOT_JUMP00C, 0, 0, 0 },
    { MP10MOT_WRIGGLE01, 4, 0, 1 },
    { MP10MOT_JUMP00B, 4, 6, 1 },
    { MP10MOT_JUMP00C, 0, 0, 0 },
    { MP10MOT_WRIGGLE01, 4, 0, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_JUMP01B, MP10BK_JUMP01C, MP10BK_IDLE00, MP10BK_WHOOP01 };
static const s16 cues[] = M1003_CUES;

enum { ST_OPENING, ST_WALK, ST_WAIT, ST_FREE, ST_AIR, ST_BURN, ST_DROP, ST_THROWN, ST_GONE, ST_END };

typedef struct {
    s16 mdl;
    s16 num;
    HSFOBJECT *ball[7];
    HuVecF base[7];               /* how each ball is turned in the file */
    HuVecF size[7];
    f32 at[7];                    /* its place along the bar */
    HuVecF pos;                   /* from the tray's middle, not turned with it */
    HuVecF vel;
    s16 moving;
    s16 end;                      /* it lies at an end of the tray */
    s32 loop;
} BAR;

static struct {
    s16 table;
    s16 back;
    s16 sky;
    HuVecF up;                    /* which way the tray looks */
    HuVecF rot;
    Mtx mtx;
    BAR bar[2];                   /* 0 slides left and right, 1 towards us and away */
    f32 lit;                      /* 0 = out, 1 = burning */
    s16 lightOn;
    s16 play;
    s32 loop;
    MG10MORPH *arms;
    f32 armTime;
    s16 glow;
    HU3DPARTICLE *glowPar;
    MG10FX *fire;
    MG10FX *smoke;
    s32 *path;
    s32 bowserTime;
    s16 bowserStep;
    HuVecF comTilt;               /* where a computer Bowser wants it */
    f32 comDir;
    s32 comWait;
    f32 askX;
    f32 askZ;
} g;

/* ---- the tray ------------------------------------------------------------------------------------------------ */
static f32 Height(f32 x, f32 z)
{
    return TABLE_Y - (g.up.x * x + g.up.z * z) / g.up.y;
}

static void OnTable(f32 x, f32 y, f32 z, HuVecF *out)
{
    out->x = g.mtx[0][0] * x + g.mtx[0][1] * y + g.mtx[0][2] * z;
    out->y = g.mtx[1][0] * x + g.mtx[1][1] * y + g.mtx[1][2] * z + TABLE_Y;
    out->z = g.mtx[2][0] * x + g.mtx[2][1] * y + g.mtx[2][2] * z;
}

/* the tray's top follows where he wants it, 120 degrees a second at most and never more than 10 degrees from level */
static void Tilt(f32 x, f32 z)
{
    HuVecF want, v;
    f32 c, a, s, d;

    x *= TILT_MAX * 0.01745329f;
    z *= TILT_MAX * 0.01745329f;
    d = sqrtf(x * x + z * z);
    if (d > TILT_MAX * 0.01745329f) {
        s = TILT_MAX * 0.01745329f / d;
        x *= s;
        z *= s;
        d = TILT_MAX * 0.01745329f;
    }
    s = d > 0.0001f ? sinf(d) / d : 1.0f;
    want.x = x * s;
    want.y = cosf(d);
    want.z = z * s;
    c = want.x * g.up.x + want.y * g.up.y + want.z * g.up.z;
    a = acosf(Mg10Clamp(c, -1.0f, 1.0f)) * 57.29578f;
    s = a <= TILT_SPEED ? 1.0f : TILT_SPEED / a;
    v.x = g.up.x + (want.x - g.up.x) * s;
    v.y = g.up.y + (want.y - g.up.y) * s;
    v.z = g.up.z + (want.z - g.up.z) * s;
    d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    g.up.x = v.x / d;
    g.up.y = v.y / d;
    g.up.z = v.z / d;
    g.rot.x = asinf(g.up.z) * 57.29578f;
    g.rot.y = 0.0f;
    g.rot.z = atan2f(-g.up.x, g.up.y) * 57.29578f;
    mtxRot(g.mtx, g.rot.x, g.rot.y, g.rot.z);
}

static void ComTilt(void)
{
    static const f32 turn[5] = { 20.0f, 45.0f, 60.0f, 90.0f, 120.0f };
    static const f32 low[5] = { 1.5f, 1.0f, 0.5f, 0.5f, 0.5f };
    static const f32 high[5] = { 2.0f, 2.0f, 2.0f, 1.5f, 2.0f };
    s32 level = Mg10BowserLevel();
    f32 a;

    if (--g.comWait > 0) {
        return;
    }
    g.comWait = MG10_SEC(low[level] + (high[level] - low[level]) * Mg10Rand());
    g.comDir += turn[level] + (360.0f - 2.0f * turn[level]) * Mg10Rand();
    a = (1.0f + 89.0f * Mg10Rand()) / TILT_MAX;
    a = a > 1.0f ? 1.0f : a;
    g.comTilt.x = a * sinf(g.comDir * 0.01745329f);
    g.comTilt.z = a * cosf(g.comDir * 0.01745329f);
}

/* -1..1 both ways, z towards us: the stick, the tilt field of the app, or the computer */
static void BowserWish(void)
{
    s32 v;

    if (mg10Bk.com) {
        ComTilt();
        g.askX = g.comTilt.x;
        g.askZ = g.comTilt.z;
        return;
    }
    v = mg10Bk.tap[0];
    if (mg10Bk.tapNew[0] && v >= 0) {
        g.askX = (f32)(v % (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
        g.askZ = (f32)(v / (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
    }
    if (mg10Bk.sx != 0.0f || mg10Bk.sy != 0.0f) {
        g.askX = mg10Bk.sx;
        g.askZ = -mg10Bk.sy;
        g.comTilt.y = 1.0f; /* the stick has it: when he lets go the tray is level again */
    }
    else if (g.comTilt.y != 0.0f) {
        g.comTilt.y = 0.0f;
        g.askX = g.askZ = 0.0f;
    }
}

/* ---- the bars ------------------------------------------------------------------------------------------------ */
static void BarSound(BAR *b, s32 k, f32 before, f32 limit)
{
    static const s16 start[2] = { M1003_SE_U_START, M1003_SE_V_START };
    static const s16 move[2] = { M1003_SE_U_MOVE, M1003_SE_V_MOVE };
    static const s16 hit[2] = { M1003_SE_U_HIT, M1003_SE_V_HIT };
    f32 at = k ? b->pos.z : b->pos.x;
    f32 speed = fabsf(at - before);
    s32 end = fabsf(at) >= limit - 0.01f, se;

    if (speed > BAR_STILL) {
        if (!b->moving) {
            b->moving = 1;
            Mg10Se(start[k]);
            b->loop = Mg10Se(move[k]);
        }
        if (b->loop >= 0) {
            HuAudFXVolSet(b->loop, (s16)Mg10Clamp(127.0f * speed / BAR_FAST, 1.0f, 127.0f));
        }
    }
    else if (b->moving) {
        b->moving = 0;
        Mg10SeStop(b->loop);
        b->loop = -1;
    }
    if (end && !b->end) {
        se = Mg10Se(hit[k]);
        if (se >= 0) {
            HuAudFXVolSet(se, (s16)Mg10Clamp(127.0f * speed / 7.5f, 1.0f, 127.0f));
        }
    }
    b->end = end;
}

static void BarMove(BAR *b, s32 k)
{
    HuVecF p = b->pos;
    f32 before = k ? b->pos.z : b->pos.x, d;
    f32 limit = k ? BAR_LIMIT_Z : BAR_LIMIT_X;

    p.x += b->vel.x;
    p.y += b->vel.y - FALL;
    p.z += b->vel.z;
    d = p.x * g.up.x + p.y * g.up.y + p.z * g.up.z; /* back onto the tray */
    p.x -= d * g.up.x;
    p.y -= d * g.up.y;
    p.z -= d * g.up.z;
    if (k) {
        p.x = 0.0f;
        p.z = Mg10Clamp(p.z, -limit, limit);
    }
    else {
        p.z = 0.0f;
        p.x = Mg10Clamp(p.x, -limit, limit);
    }
    b->vel.x = (p.x - b->pos.x) * FRICTION;
    b->vel.y = (p.y - b->pos.y) * FRICTION;
    b->vel.z = (p.z - b->pos.z) * FRICTION;
    d = sqrtf(b->vel.x * b->vel.x + b->vel.y * b->vel.y + b->vel.z * b->vel.z);
    if (d > BAR_FAST) {
        d = BAR_FAST / d;
        b->vel.x *= d;
        b->vel.y *= d;
        b->vel.z *= d;
    }
    b->pos = p;
    BarSound(b, k, before, limit);
}

static void BarShow(BAR *b, s32 k)
{
    HU3DPARTICLEDATA *d;
    HuVecF p, vel;
    GXColor col = { 255, 150, 40, 200 };
    f32 s = g.lit, wave;
    s32 i;

    OnTable(b->pos.x, BAR_UP, b->pos.z, &p);
    if (b->mdl >= 0) {
        Hu3DModelPosSetV(b->mdl, &p);
        Hu3DModelRotSetV(b->mdl, &g.rot);
    }
    for (i = 0; i < b->num; i++) {
        wave = 1.0f + 0.05f * sinf(mg10.count * 0.21f + i * 1.7f + k);
        if (b->ball[i] != NULL) {
            b->ball[i]->mesh.base.rot.x = b->base[i].x + mg10.count * ((i & 1) ? 3.0f : -3.0f);
            b->ball[i]->mesh.base.scale.x = b->size[i].x * s * wave + 0.001f;
            b->ball[i]->mesh.base.scale.y = b->size[i].y * s * (2.0f - wave) + 0.001f;
            b->ball[i]->mesh.base.scale.z = b->size[i].z * s * (2.0f - wave) + 0.001f;
        }
        OnTable(b->pos.x + (k ? b->at[i] : 0.0f), BAR_UP + 10.0f, b->pos.z + (k ? 0.0f : b->at[i]), &p);
        if (g.glowPar != NULL) {
            d = &g.glowPar->data[k ? 6 + i : i];
            d->pos = p;
            d->scale = 290.0f * s * (2.0f - wave);
            d->color.r = d->color.g = d->color.b = 255;
            d->color.a = (u8)(127.0f * s);
            d->cameraBit = HU3D_CAM0;
        }
        if (s > 0.5f && (frand() & 7) == 0) {
            p.x += 120.0f * (Mg10Rand() - 0.5f);
            p.z += 120.0f * (Mg10Rand() - 0.5f);
            vel.x = vel.z = 0.0f;
            vel.y = 3.0f + 3.0f * Mg10Rand();
            Mg10FxEmit(g.fire, &p, &vel, 40.0f + 40.0f * Mg10Rand(), -1.0f, 24, &col);
        }
    }
}

/* the light of the fire on the tray: soft stripes that are added to the picture */
#define STRIPE 8

static void LightDraw(HU3DMODEL *model, Mtx mtx)
{
    s32 k, i, j;
    f32 at, v, wide, len, p, q;
    u8 c;

    if (g.lit <= 0.0f) {
        return;
    }
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    for (k = 0; k < 2; k++) {
        at = k ? g.bar[1].pos.z : g.bar[0].pos.x;
        wide = k ? 700.0f : 840.0f;
        len = k ? 840.0f : 700.0f;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (STRIPE * 2 + 1) * 2);
        for (i = -STRIPE; i <= STRIPE; i++) {
            p = at + i * 55.0f;
            v = 1.0f - (f32)(i < 0 ? -i : i) / STRIPE;
            v *= v;
            if (p < -wide) {
                p = -wide;
            }
            if (p > wide) {
                p = wide;
            }
            c = (u8)(150.0f * g.lit * v * (0.95f + 0.05f * sinf(mg10.count * 0.3f + k)));
            for (j = 0; j < 2; j++) {
                q = j ? len : -len;
                GXPosition3f32(k ? q : p, 3.0f, k ? p : q);
                GXColor4u8(255, 170, 70, c);
            }
        }
        GXEnd();
    }
}

static s16 lightHook;

static void TableFrame(void)
{
    HuVecF rot = g.rot;
    s32 k;

    if (mg10.step == MG10_STEP_PLAY && g.play) {
        BowserWish();
        Tilt(g.askX, g.askZ);
        for (k = 0; k < 2; k++) {
            BarMove(&g.bar[k], k);
        }
    }
    if (g.lightOn && g.lit < 1.0f) {
        g.lit += 1.0f / 20.0f;
        g.lit = g.lit > 1.0f ? 1.0f : g.lit;
    }
    rot = g.rot;
    if (g.table >= 0) {
        Hu3DModelRotSetV(g.table, &rot);
    }
    if (lightHook >= 0) {
        Hu3DModelRotSetV(lightHook, &rot);
    }
    if (g.arms != NULL) {
        Hu3DModelRotSetV(g.arms->mdl, &rot);
        if (mg10.count >= ARMS_AT && g.armTime < Mg10MorphMax(g.arms)) {
            Hu3DModelDispOn(g.arms->mdl);
            Mg10MorphFrame(g.arms, g.armTime);
            g.armTime += 1.0f;
            if (g.armTime == 7.0f) {
                Mg10Se(M1003_SE_ARM_CATCH);
                Mg10Quake(12, 12.0f);
                Mg10RumbleAll(12);
            }
            else if (g.armTime == 12.0f) {
                Mg10Se(M1003_SE_ARM_VOICE);
            }
        }
    }
    for (k = 0; k < 2; k++) {
        BarShow(&g.bar[k], k);
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void HeroBurn(MG10HERO *h, f32 dx, f32 dz)
{
    HuVecF at;
    f32 d;

    at = h->pos;
    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1003_SE_BURN);
    CharFXPlay(h->charNo, 0x123);
    omVibrate(h->no, 20, 6, 6);
    Mg10CamPlay(1, 0);
    if (Mg10HeroHurt(h, DAMAGE)) {
        /* over the edge, away from the middle */
        dx = h->pos.x;
        dz = h->pos.z * 0.6f;
        d = sqrtf(dx * dx + dz * dz);
        if (d < 1.0f) {
            dx = 1.0f;
            dz = 0.0f;
            d = 1.0f;
        }
        h->to.x = dx / d * HIT_SPEED;
        h->to.y = HIT_SPEED;
        h->to.z = dz / d * HIT_SPEED;
        Mg10Se(M1003_SE_THROWN);
        Mg10HeroMot(h, H_THROWN, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    if (dx != 0.0f || dz != 0.0f) {
        h->yaw = atan2f(dx, dz) * 57.29578f;
    }
    h->f[2] = HIT_SPEED;
    Mg10HeroMot(h, H_BURN, -1, 1.0f);
    Mg10HeroState(h, ST_BURN);
}

/* the fire is a line 40 m long, 0.7 m thick; a hero is a ball of 0.4 m that touches the ground */
static void HeroTouch(MG10HERO *h)
{
    HuVecF p, q, way;
    f32 d, t;
    s32 k;

    if (!g.play || h->out || h->blink > 0 || (h->state != ST_FREE && h->state != ST_AIR)) {
        return;
    }
    for (k = 0; k < 2; k++) {
        OnTable(g.bar[k].pos.x, BAR_UP, g.bar[k].pos.z, &p);
        way.x = g.mtx[0][k ? 0 : 2];
        way.y = g.mtx[1][k ? 0 : 2];
        way.z = g.mtx[2][k ? 0 : 2];
        q.x = h->pos.x - p.x;
        q.y = h->pos.y + HERO_R - p.y;
        q.z = h->pos.z - p.z;
        t = q.x * way.x + q.y * way.y + q.z * way.z;
        q.x -= way.x * t;
        q.y -= way.y * t;
        q.z -= way.z * t;
        d = q.x * q.x + q.y * q.y + q.z * q.z;
        if (d < (BAR_R + HERO_R) * (BAR_R + HERO_R)) {
            HeroBurn(h, q.x, q.z);
            return;
        }
    }
}

#define FAR 0
#define NEAR 1

/* What a computer does about one bar, along the way that bar slides: *go = which way (0 = no matter), returns 1 = jump.
 * MP10 has a function for each of its five levels; they differ in the two distances and in the lines marked below. */
static s32 ComAxis(MG10HERO *h, s32 level, f32 at, f32 bar, f32 vel, f32 *go)
{
    static const f32 dist[5][2] = { { 280.0f, 220.0f }, { 320.0f, 280.0f }, { 320.0f, 280.0f }, { 320.0f, 280.0f }, { 380.0f, 320.0f } };
    f32 d = at - bar, a = fabsf(d);
    s32 fast = fabsf(vel) > h->f[1];

    if (level >= 3 && fabsf(bar) > h->f[0] && at * bar > 0.0f && fast) {
        *go = -at; /* it is on my side: over to the other one */
        return a < dist[level][NEAR];
    }
    if (h->state == ST_AIR) {
        if (a < 100.0f && fast) {
            *go = -vel;
            return 0;
        }
    }
    else if (a < dist[level][NEAR]) {
        if (fast && d * vel > 0.0f) { /* it comes: jump over it */
            *go = -d;
            return 1;
        }
        if (level >= 1 && fabsf(bar) > 400.0f) {
            *go = -at;
            return 1;
        }
    }
    if (a < dist[level][FAR]) {
        *go = d;
    }
    return 0;
}

static s32 HeroCom(MG10HERO *h, f32 *x, f32 *z)
{
    s32 level = Mg10HeroLevel(h), jump = 0;
    f32 dx = 0.0f, dz = 0.0f, d;

    *x = *z = 0.0f;
    if (h->state == ST_AIR && level < 4) {
        *x = h->to.x; /* only the best of them steer in the air */
        *z = h->to.z;
        return 1;
    }
    jump = ComAxis(h, level, h->pos.x, g.bar[0].pos.x, g.bar[0].vel.x, &dx);
    jump |= ComAxis(h, level, h->pos.z, g.bar[1].pos.z, g.bar[1].vel.z, &dz);
    d = sqrtf(dx * dx + dz * dz);
    if (d > 0.001f) {
        d = (f32)((s32)(atan2f(dx, dz) * 57.29578f / 45.0f + (dx < 0.0f ? -0.5f : 0.5f))) * 45.0f * 0.01745329f;
        *x = sinf(d);
        *z = cosf(d);
        h->n[0] = 0;
    }
    else if (level < 2) {
        /* nothing to fear: the two weakest walk about */
        if (h->n[0] <= 0) {
            if (--h->wait <= 0) {
                h->from.x = (Mg10Rand() * 2.0f - 1.0f) * 570.0f;
                h->from.z = (Mg10Rand() * 2.0f - 1.0f) * 425.0f;
                h->n[0] = 1;
            }
        }
        else {
            dx = h->from.x - h->pos.x;
            dz = h->from.z - h->pos.z;
            d = sqrtf(dx * dx + dz * dz);
            if (d > RUN_SPEED * 2.0f) {
                *x = dx / d;
                *z = dz / d;
            }
            else {
                h->n[0] = 0;
                h->wait = MG10_SEC(0.5f + 0.5f * Mg10Rand());
            }
        }
    }
    h->to.x = *x;
    h->to.z = *z;
    return jump;
}

static void HeroFree(MG10HERO *h)
{
    f32 x = 0.0f, z = 0.0f, y, d;
    s32 jump = 0;

    if (g.play && mg10.step == MG10_STEP_PLAY) {
        if (h->com) {
            jump = HeroCom(h, &x, &z);
        }
        else {
            Mg10HeroStick(h, &x, &z);
            z = -z;
            jump = (Mg10HeroDown(h) & (PAD_BUTTON_A | PAD_BUTTON_B)) != 0;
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
    }
    h->pos.x = Mg10Clamp(h->pos.x, -HERO_LIMIT_X, HERO_LIMIT_X);
    h->pos.z = Mg10Clamp(h->pos.z, -HERO_LIMIT_Z, HERO_LIMIT_Z);
    y = Height(h->pos.x, h->pos.z);
    if (h->state == ST_AIR) {
        h->pos.y += h->f[2];
        h->f[2] -= GRAVITY;
        if (h->pos.y <= y && h->f[2] < 0.0f) {
            h->pos.y = y;
            CharFXPlay(h->charNo, 0x10A);
            Mg10HeroMot(h, H_JUMP_C, H_IDLE, 1.0f);
            Mg10HeroState(h, ST_FREE);
        }
        return;
    }
    h->pos.y = y;
    if (jump) {
        h->f[2] = JUMP_SPEED;
        CharFXPlay(h->charNo, 0x10D);
        Mg10HeroMot(h, H_JUMP_A, H_JUMP_B, 1.6f);
        Mg10HeroState(h, ST_AIR);
    }
    else if (d > 0.05f) {
        Mg10HeroMot(h, H_RUN, -1, 0.4f + 0.8f * d);
    }
    else if (h->now == H_RUN || (h->now != H_IDLE && Mg10HeroMotEnd(h))) {
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
    }
}

static void HeroSmoke(MG10HERO *h)
{
    static GXColor grey = { 90, 80, 80, 200 };
    HuVecF at = h->pos, vel;

    if (h->time & 1) {
        return;
    }
    at.y += 60.0f;
    vel.x = vel.z = 0.0f;
    vel.y = 1.0f;
    Mg10FxEmit(g.smoke, &at, &vel, 60.0f, 1.0f, 40, &grey);
}

static void HeroFrame(MG10HERO *h)
{
    f32 y, dx, dz, d;

    switch (h->state) {
        case ST_OPENING:
            h->pos.y = Height(h->pos.x, h->pos.z);
            if (h->time == MG10_SEC(1.3f)) {
                Mg10HeroMot(h, H_SURPRISE, H_IDLE, 1.0f);
            }
            else if (h->time >= MG10_SEC(2.8f)) {
                h->to.x = (h->no & 1) ? 400.0f : -400.0f;
                h->to.z = (h->no & 2) ? 400.0f : -400.0f;
                Mg10HeroMot(h, H_RUN, -1, 1.2f);
                Mg10HeroState(h, ST_WALK);
            }
            break;
        case ST_WALK:
            dx = h->to.x - h->pos.x;
            dz = h->to.z - h->pos.z;
            d = sqrtf(dx * dx + dz * dz);
            if (d <= RUN_SPEED) {
                h->pos.x = h->to.x;
                h->pos.z = h->to.z;
                h->yaw = 0.0f;
                Mg10HeroMot(h, H_IDLE, -1, 1.0f);
                Mg10HeroState(h, ST_WAIT);
            }
            else {
                h->pos.x += dx / d * RUN_SPEED;
                h->pos.z += dz / d * RUN_SPEED;
                h->yaw = atan2f(dx, dz) * 57.29578f;
            }
            h->pos.y = Height(h->pos.x, h->pos.z);
            break;
        case ST_WAIT:
            if (mg10.count == LIT_AT) {
                Mg10HeroMot(h, H_SURPRISE, H_IDLE, 1.0f);
            }
            if (mg10.step == MG10_STEP_PLAY) {
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_FREE:
        case ST_AIR:
            HeroFree(h);
            break;
        case ST_BURN: /* up with smoke behind him, then once more from the ground */
        case ST_DROP:
            HeroSmoke(h);
            h->pos.y += h->f[2];
            h->f[2] -= GRAVITY;
            y = Height(h->pos.x, h->pos.z);
            if (h->f[2] < 0.0f && h->state == ST_DROP && h->now == H_BURN) {
                Mg10HeroMot(h, H_FALL, -1, 1.0f);
            }
            if (h->pos.y <= y && h->f[2] < 0.0f) {
                h->pos.y = y;
                if (h->state == ST_BURN) {
                    Mg10Se(M1003_SE_FALL);
                    h->f[2] = BOUNCE_SPEED;
                    Mg10HeroState(h, ST_DROP);
                }
                else {
                    h->blink = BLINK;
                    h->wait = 0;
                    h->n[0] = 0;
                    Mg10HeroMot(h, H_LAND, H_IDLE, 1.0f);
                    Mg10HeroState(h, mg10.step == MG10_STEP_PLAY ? ST_FREE : ST_WAIT);
                }
            }
            break;
        case ST_THROWN:
            HeroSmoke(h);
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
            h->to.y -= GRAVITY;
            h->rot.x += 9.0f;
            if (h->pos.y < -3000.0f) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            break;
        case ST_END:
            h->pos.y = Height(h->pos.x, h->pos.z);
            break;
    }
    if (h->state != ST_THROWN && h->state != ST_GONE) {
        h->rot.y = Mg10Turn(h->rot.y, h->yaw, h->state == ST_WAIT ? 6.7f : 20.0f);
        HeroTouch(h);
    }
}

/* ---- Bowser: he jumps over the wall, roars, and is only his two hands from then on ---------------------------- */
static void BowserFrame(void)
{
    f32 *way;
    s32 num = g.path == NULL ? 1 : g.path[0];

    g.bowserTime++;
    switch (g.bowserStep) {
        case 0:
            if (g.path != NULL) {
                way = (f32 *)(g.path + 1) + (g.bowserTime < num ? g.bowserTime : num - 1) * 6;
                mg10Bk.pos.x = way[0];
                mg10Bk.pos.y = way[1];
                mg10Bk.pos.z = way[2];
            }
            if (g.bowserTime >= num) {
                g.bowserStep = 1;
                Mg10BowserMot(MP10BK_JUMP01C, MP10BK_IDLE00, 0, 0);
                Mg10Quake(16, 18.0f);
                Mg10RumbleAll(16);
            }
            break;
        case 1:
            if (Mg10BowserIs(MP10BK_IDLE00)) {
                g.bowserStep = 2;
                g.bowserTime = 0;
            }
            break;
        case 2:
            if (g.bowserTime >= MG10_SEC(0.7f)) {
                g.bowserStep = 3;
                g.bowserTime = 0;
                Mg10BowserMot(MP10BK_WHOOP01, -1, 10, 0);
                Mg10RumbleAll(60);
            }
            break;
        case 3:
            mg10Bk.pos.z += 5.0f * MG10_M / 60.0f;
            if (g.bowserTime >= MG10_SEC(2.5f)) {
                g.bowserStep = 4;
                Mg10BowserShow(0);
            }
            break;
    }
}

/* for the app: time left and who plays him, the bars, where the heroes are (5 x 3 fields, 15 = out) */
static void Info(void)
{
    s32 i, v[4], x, z;

    for (i = 0; i < 4; i++) {
        x = (s32)((mg10Hero[i].pos.x + HERO_LIMIT_X) * 5.0f / (2.0f * HERO_LIMIT_X));
        z = (s32)((mg10Hero[i].pos.z + HERO_LIMIT_Z) * 3.0f / (2.0f * HERO_LIMIT_Z));
        x = x < 0 ? 0 : (x > 4 ? 4 : x);
        z = z < 0 ? 0 : (z > 2 ? 2 : z);
        v[i] = mg10Hero[i].out ? 15 : z * 5 + x;
    }
    BowserModeLiveInfo(0, Mg10TimerSec() | (mg10Bk.com ? 32 : 0) | (g.play ? 64 : 0));
    x = (s32)((g.bar[0].pos.x / BAR_LIMIT_X + 1.0f) * 7.5f + 0.5f);
    z = (s32)((g.bar[1].pos.z / BAR_LIMIT_Z + 1.0f) * 7.5f + 0.5f);
    BowserModeLiveInfo(1, (x & 15) | ((z & 15) << 4));
    BowserModeLiveInfo(2, v[0] | (v[1] << 4));
    BowserModeLiveInfo(3, v[2] | (v[3] << 4));
}

static void Frame(void)
{
    s32 i;

    BowserFrame();
    TableFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    if (g.play) {
        Mg10HeroPush(HERO_R);
    }
    if (mg10.mode) {
        Info();
    }
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
static void Scroll(s16 mdl, char *name, f32 x, f32 y)
{
    s16 no;

    if (mdl < 0) {
        return;
    }
    no = Hu3DTexScrollCreate(mdl, name);
    if (no >= 0) {
        Hu3DTexScrollPosMoveSet(no, x, y, 0.0f);
    }
}

static void BarCreate(BAR *b, s32 k)
{
    static const f32 place[2][7] = { { -532.0f, -328.0f, -115.0f, 111.0f, 314.0f, 523.0f, 0.0f },
        { -653.0f, -435.0f, -219.0f, -2.0f, 215.0f, 436.0f, 657.0f } };
    char name[16];
    s32 i;

    b->mdl = Mg10Model(k ? M1003_DATA_BAR_V : M1003_DATA_BAR_U);
    b->num = k ? 7 : 6;
    b->loop = -1;
    for (i = 0; i < b->num; i++) {
        b->at[i] = place[k][i];
        sprintf(name, "ball%02d", i + (k ? 7 : 1));
        b->ball[i] = b->mdl < 0 ? NULL : Hu3DModelObjPtrGet(b->mdl, name);
        if (b->ball[i] != NULL) {
            b->base[i] = b->ball[i]->mesh.base.rot;
            b->size[i] = b->ball[i]->mesh.base.scale;
        }
    }
}

static void Setup(void)
{
    static HuVecF eye = { 0.0f, 4000.0f, 1.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, 0.0f };
    ANIMDATA *anim;
    MG10HERO *h;
    s16 magma;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.up.y = 1.0f;
    g.loop = -1;
    mtxRot(g.mtx, 0.0f, 0.0f, 0.0f);
    Hu3DShadowCreate(30.0f, 500.0f, 6000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Mg10Model(M1003_DATA_BG);
    g.back = Mg10Model(M1003_DATA_BG_BACK);
    g.sky = Mg10Model(M1003_DATA_SKY);
    if (g.sky >= 0) {
        Hu3DModelScaleSet(g.sky, 0.33f, 0.33f, 0.33f); /* its corners are farther away than this camera sees */
    }
    magma = Mg10Model(M1003_DATA_MAGMA);
    Scroll(g.sky, "mg0k01_sky00", 1.0f / 5000.0f, 0.0f);
    Scroll(magma, "magma01", 1.0f / 8000.0f, 1.0f / 8000.0f);
    g.table = Mg10Model(M1003_DATA_TABLE);
    if (g.table >= 0) {
        Hu3DModelPosSet(g.table, 0.0f, TABLE_Y, 0.0f);
        Hu3DModelShadowMapSet(g.table);
    }
    lightHook = Hu3DHookFuncCreate(LightDraw);
    if (lightHook >= 0) {
        Hu3DModelLayerSet(lightHook, 1);
        Hu3DModelCameraSet(lightHook, HU3D_CAM0);
        Hu3DModelPosSet(lightHook, 0.0f, TABLE_Y, 0.0f);
    }
    for (i = 0; i < 2; i++) {
        BarCreate(&g.bar[i], i);
    }
    g.arms = Mg10MorphCreate(M1003_DATA_ARMS, 3);
    if (g.arms != NULL) {
        Hu3DModelPosSet(g.arms->mdl, 0.0f, TABLE_Y, 0.0f);
        Hu3DModelDispOff(g.arms->mdl);
    }
    Mg10CamFile(M1003_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.path = Mg10ReadWords32(M1003_DATA_KOOPA);
    anim = Mg10Anim(M1003_DATA_GLOW);
    g.glow = anim == NULL ? -1 : Hu3DParticleCreate(anim, 13);
    if (g.glow >= 0) {
        g.glowPar = Hu3DData[g.glow].hookData;
        for (i = 0; i < 13; i++) {
            g.glowPar->data[i].scale = 0.0f;
        }
        Hu3DParticleBlendModeSet(g.glow, HU3D_PARTICLE_BLEND_ADDCOL);
        Hu3DModelLayerSet(g.glow, 3);
        Hu3DModelCameraSet(g.glow, HU3D_CAM0);
    }
    g.fire = Mg10FxCreate(Mg10Anim(M1003_DATA_FIRE), 0, 60, 1);
    g.smoke = Mg10FxCreate(Mg10Anim(M1003_DATA_SMOKE), 0, 80, 0);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = (i - 1.5f) * 220.0f;
        h->pos.y = TABLE_Y;
        h->f[0] = 300.0f * Mg10Rand();          /* how far a bar may be out before he changes sides */
        h->f[1] = 200.0f / 60.0f * Mg10Rand();  /* how slow a bar may be before he believes it stands still */
        h->motTime = 0.0f;
        Hu3DMotionTimeSet(h->mdl, 60.0f * Mg10Rand());
        Mg10HeroState(h, ST_OPENING);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 2.0f);
    mg10Bk.rot.y = 180.0f;
    mg10Bk.pos.y = 2000.0f;
    mg10Bk.pos.z = 2309.0f;
    Mg10BowserMot(MP10BK_JUMP01B, -1, 0, 1);
}

static void Opening(void)
{
    s32 t;

    Mg10CamPlay(0, 0);
    for (t = 0; mg10.count < LIT_AT; t++) {
        HuPrcVSleep();
    }
    g.lightOn = 1;
    g.loop = Mg10Se(M1003_SE_BAR_LOOP);
    while (!Mg10CamEnd()) {
        HuPrcVSleep();
    }
    /* what lies behind this camera is not drawn any more */
    if (g.back >= 0) {
        Hu3DModelDispOff(g.back);
    }
    if (g.sky >= 0) {
        Hu3DModelDispOff(g.sky);
    }
    for (t = 0; t < MG10_SEC(1.0f); t++) { /* MP10 waits 2 s here; MP4's START takes the other one */
        HuPrcVSleep();
    }
}

static void Play(void)
{
    s32 k;

    g.play = 1;
    Mg10TimerSet(SECONDS);
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
    for (k = 0; k < 2; k++) {
        Mg10SeStop(g.bar[k].loop);
        g.bar[k].loop = -1;
    }
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i, busy = 1;

    Mg10SeStop(g.loop);
    if (Mg10HeroAlive() == 0) {
        Mg10Se(M1003_SE_LAUGH);
        return;
    }
    Mg10Se(M1003_SE_CHAGRIN);
    while (busy) {
        busy = 0;
        for (i = 0; i < 4; i++) {
            h = &mg10Hero[i];
            busy |= !h->out && (h->state == ST_BURN || h->state == ST_DROP || h->state == ST_AIR);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            h->yaw = 0.0f;
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
}

static const MG10DEF def = { 3, MP10MUS_K_001, M1003_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
