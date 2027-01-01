/* Bad Breath (mg0k01 of Mario Party 10): Bowser stands behind his castle's roof and breathes balls of fire over it for 20
 * seconds. They roll on and grow; every touch costs a heart. Numbers are those of MP10's own code unless a line says
 * "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1001_data.h"

#define SECONDS 20
#define DAMAGE 1
#define LIMIT_X 880.0f
#define LIMIT_Z 650.0f
#define RUN_SPEED (600.0f / 60.0f)
#define GRAVITY (4900.0f / 3600.0f)
#define HIT_SPEED (2000.0f / 60.0f)
#define BOUNCE_SPEED (1000.0f / 60.0f)
#define THROW_UP (2500.0f / 60.0f)
#define BLINK MG10_SEC(2.0f)       /* guess: MP10 keeps this in its main program */
#define HERO_MID 125.0f            /* the middle of a hero */
#define BOWSER_Y -950.0f
#define BOWSER_Z 2400.0f
#define AIM_WIDE 30.0f             /* degrees to each side */
#define DOWN_LOW 28.0f
#define DOWN_HIGH 33.0f
#define FIRE_SPEED (3000.0f / 60.0f)
#define FIRE_GROW (2.25f / 60.0f)  /* three times as fast until its size is 2 */
#define FIRE_FAR 5000.0f
#define FIRE_NUM 4
#define FIRE_WAIT 60               /* a second between two breaths */
#define MOUTH_AT 12                /* 0.2 seconds of the move, then the fire comes out */
#define TILT_STEPS 7               /* the app's aiming field: -7..7 both ways in one number */

enum { H_IDLE1, H_SURPRISE, H_IDLE, H_RUN, H_BURN, H_FALL, H_LAND, H_THROWN, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE01, 0, 6, 1 },
    { MP10MOT_SURPRISE00, 0, 6, 0 },
    { MP10MOT_IDLE00, 0, 8, 1 },
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_WRIGGLE01, 4, 0, 1 },
    { MP10MOT_JUMP00B, 4, 6, 1 },
    { MP10MOT_JUMP00C, 0, 0, 0 },
    { MP10MOT_WRIGGLE01, 4, 0, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_JUMP01B, MP10BK_JUMP01C, MP10BK_IDLE05, MP10BK_FIRE01A, MP10BK_FIRE02, MP10BK_TURN04, MP10BK_LAUGH01, MP10BK_CHAGRINED00, MP10BK_IDLE00 };
static const s16 cues[] = M1001_CUES;

enum { ST_OPENING, ST_LOOK, ST_WALK, ST_WAIT, ST_FREE, ST_BURN, ST_DROP, ST_THROWN, ST_GONE, ST_END };

/* what a hero keeps: f[2] speed up and down, to = speed while he flies or where he walks to.
 * A computer: n[0] he runs to (f[0], f[1]), n[1] that is away from a fire, n[2] he is clever, wait until he thinks again */

typedef struct {
    s16 mdl;
    s16 on;
    f32 size;
    HuVecF pos;
    HuVecF vel;
    HuVecF start;
} FIRE;

static struct {
    FIRE fire[FIRE_NUM];
    s32 last;
    s16 play;
    s32 *path;
    f32 yaw;                       /* where Bowser looks, 180 = to the camera */
    f32 yawTo;
    f32 down;                      /* how steep the fire goes */
    s32 sinceFire;
    s16 loaded;                    /* the breath is taken, no fire yet */
    s32 turnTime;
    s16 breath;                    /* the long flame of the opening */
    /* a player's Bowser */
    f32 askX;
    f32 askY;
    s16 stick;
    /* a computer's */
    s32 mode;
    s32 modeTime;
    s32 fireTime;
    s32 fireSpan;
    f32 comYaw;
    f32 comTo;
    f32 comTurn;
    s32 comHero;
    f32 lookX;                     /* the camera looks to the heroes */
    s16 follow;
    s16 glow;
    HU3DPARTICLE *glowPar;
    MG10FX *flame;
    MG10FX *smoke;
    MG10FX *dust;
} g;

static f32 Between(f32 a, f32 b)
{
    return a + (b - a) * Mg10Rand();
}

static f32 FireRadius(FIRE *f)
{
    f32 r = f->size * 90.0f - 50.0f;

    return r;
}

/* ---- the fire ------------------------------------------------------------------------------------------------ */
/* the mouth, seen from his feet: up and forward (measured in MP10's moves) */
static void Mouth(f32 up, f32 ahead, HuVecF *out)
{
    out->x = ahead * sinf(g.yaw * 0.01745329f);
    out->y = BOWSER_Y + up;
    out->z = BOWSER_Z + ahead * cosf(g.yaw * 0.01745329f);
}

static void FireStart(f32 down, f32 up, f32 ahead, s32 se)
{
    FIRE *f;
    f32 a = g.yaw * 0.01745329f, b = down * 0.01745329f;
    s32 i;

    Mg10Se(se);
    Mg10Quake(21, 25.0f);
    for (i = 0; i < FIRE_NUM; i++) {
        g.last = (g.last + 1) % FIRE_NUM;
        if (!g.fire[g.last].on) {
            break;
        }
    }
    f = &g.fire[g.last];
    if (f->on) {
        return;
    }
    f->on = 1;
    f->size = 0.0f;
    Mouth(up, ahead, &f->pos);
    f->start = f->pos;
    f->vel.x = FIRE_SPEED * cosf(b) * sinf(a);
    f->vel.y = -FIRE_SPEED * sinf(b);
    f->vel.z = FIRE_SPEED * cosf(b) * cosf(a);
    if (f->mdl >= 0) {
        Hu3DModelRotSet(f->mdl, 0.0f, g.yaw, 0.0f);
        Hu3DModelDispOn(f->mdl);
    }
}

static void Puff(MG10FX *fx, const HuVecF *pos, f32 wide, f32 up, f32 size, s32 life, s32 orange)
{
    GXColor col;
    HuVecF at, vel;

    at.x = pos->x + wide * (Mg10Rand() - 0.5f);
    at.y = pos->y + wide * (Mg10Rand() - 0.5f);
    at.z = pos->z + wide * (Mg10Rand() - 0.5f);
    if (at.y < 10.0f && at.y > -200.0f) {
        at.y = 10.0f;
    }
    vel.x = 6.0f * (Mg10Rand() - 0.5f);
    vel.y = up;
    vel.z = 6.0f * (Mg10Rand() - 0.5f);
    col.r = 255;
    col.g = orange ? 110 + (frand() & 63) : 190 + (frand() & 31);
    col.b = orange ? 20 : 60;
    col.a = orange ? 190 : 220;
    Mg10FxEmit(fx, &at, &vel, size, size * 0.02f, life, &col);
}

static void FireFrame(void)
{
    HU3DPARTICLEDATA *d;
    HuVecF p;
    FIRE *f;
    f32 r, x, y, z;
    s32 i;

    for (i = 0; i < FIRE_NUM; i++) {
        f = &g.fire[i];
        d = g.glowPar != NULL ? &g.glowPar->data[i] : NULL;
        if (d != NULL) {
            d->scale = 0.0f;
        }
        if (!f->on) {
            continue;
        }
        f->size += f->size < 2.0f ? FIRE_GROW * 3.0f : FIRE_GROW;
        r = FireRadius(f);
        f->pos.x += f->vel.x;
        f->pos.y += f->vel.y;
        f->pos.z += f->vel.z;
        if (f->pos.y < r) { /* it rolls on the floor */
            f->pos.y = r;
            f->vel.y = 0.0f;
        }
        x = f->pos.x - f->start.x;
        y = f->pos.y - f->start.y;
        z = f->pos.z - f->start.z;
        if (x * x + y * y + z * z > FIRE_FAR * FIRE_FAR) {
            f->on = 0;
            if (f->mdl >= 0) {
                Hu3DModelDispOff(f->mdl);
            }
            continue;
        }
        if (f->mdl >= 0) {
            x = f->size * (0.96f + 0.08f * Mg10Rand());
            Hu3DModelPosSetV(f->mdl, &f->pos);
            Hu3DModelScaleSet(f->mdl, x, x, x);
        }
        if (d != NULL) {
            d->pos = f->pos;
            d->scale = f->size * (260.0f + 40.0f * Mg10Rand());
            d->color.r = 255;
            d->color.g = 140;
            d->color.b = 40;
            d->color.a = 130;
            d->cameraBit = HU3D_CAM0;
        }
        if (f->pos.z > -1500.0f) { /* flames on it, orange smoke behind it */
            Puff(g.flame, &f->pos, f->size * 110.0f, 5.0f, f->size * 75.0f, 12, 0);
            p = f->pos;
            p.x -= f->vel.x * 2.5f;
            p.z -= f->vel.z * 2.5f;
            if ((mg10.count + i) & 1) {
                Puff(g.smoke, &p, f->size * 90.0f, 3.0f, f->size * 55.0f, 26, 1);
            }
        }
    }
    if (g.breath) { /* straight up while he takes his breath */
        Mouth(1738.0f, 400.0f, &p);
        for (i = 0; i < 3; i++) {
            GXColor col = { 255, 200, 70, 220 };
            HuVecF vel;

            vel.x = 14.0f * (Mg10Rand() - 0.5f);
            vel.y = 26.0f + 10.0f * Mg10Rand();
            vel.z = -16.0f + 14.0f * (Mg10Rand() - 0.5f);
            Mg10FxEmit(g.flame, &p, &vel, 110.0f, 9.0f, 22, &col);
        }
    }
}

/* the fire's light on the floor */
static void LightDraw(HU3DMODEL *model, Mtx mtx)
{
    FIRE *f;
    f32 r, x, z;
    s32 i, k, a;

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
    for (i = 0; i < FIRE_NUM; i++) {
        f = &g.fire[i];
        if (!f->on || f->pos.z < -1800.0f) {
            continue;
        }
        r = f->size * 230.0f;
        a = (s32)(130.0f - f->pos.y * 0.15f);
        a = a < 0 ? 0 : a;
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 18);
        for (k = -1; k <= 16; k++) {
            x = f->pos.x + (k < 0 ? 0.0f : r * cosf(k * 0.3926991f));
            z = f->pos.z + (k < 0 ? 0.0f : r * sinf(k * 0.3926991f));
            GXPosition3f32(Mg10Clamp(x, -1000.0f, 1000.0f), 5.0f, Mg10Clamp(z, -800.0f, 800.0f));
            GXColor4u8(255, 150, 60, k < 0 ? a : 0);
        }
        GXEnd();
    }
}

/* ---- Bowser -------------------------------------------------------------------------------------------------- */
static void ComMode(void)
{
    static const u8 table[5][8] = { { 0, 0, 0, 0, 1, 1, 2, 3 }, { 0, 0, 1, 1, 1, 2, 2, 3 }, { 0, 0, 1, 1, 2, 2, 3, 3 }, { 0, 1, 1, 2, 2, 3, 3, 3 }, { 1, 2, 2, 2, 2, 2, 3, 3 } };
    s32 level = Mg10BowserLevel(), i, n;

    g.mode = table[level][frand() & 7];
    g.modeTime = MG10_SEC(Between(1.5f, 3.0f));
    if (g.mode == 2) { /* after one hero */
        n = Mg10HeroAlive();
        g.comHero = -1;
        if (n > 0) {
            n = (s32)(n * Mg10Rand());
            for (i = 0; i < 4; i++) {
                if (!mg10Hero[i].out && n-- <= 0) {
                    g.comHero = i;
                    break;
                }
            }
        }
        if (g.comHero < 0) {
            g.mode = 1;
        }
    }
    if (g.mode == 1) { /* somewhere else */
        g.comTo = Between(150.0f, 210.0f);
    }
    g.comTurn = 15.0f * (level + 2) * Between(1.0f, 1.5f) / 60.0f;
    if (g.mode == 3) { /* from one side to the other */
        g.comTurn = 30.0f / g.modeTime;
        if (g.comYaw > 180.0f) {
            g.comTurn = -g.comTurn;
        }
    }
}

static s32 ComFire(void)
{
    static const f32 table[5][2] = { { 2.0f, 3.0f }, { 1.5f, 2.5f }, { 1.25f, 2.0f }, { 1.1f, 1.5f }, { 1.0f, 1.25f } };
    s32 level = Mg10BowserLevel();
    MG10HERO *h;
    f32 d;

    if (g.fireSpan == 0) {
        g.comYaw = 180.0f;
        ComMode();
        g.fireSpan = g.fireTime = MG10_SEC(Between(table[level][0], table[level][1]));
    }
    if (--g.modeTime < 0 || (g.mode == 2 && mg10Hero[g.comHero].out)) {
        ComMode();
    }
    if (g.mode == 3) {
        g.comYaw += g.comTurn;
    }
    else if (g.mode != 0) {
        if (g.mode == 2) {
            h = &mg10Hero[g.comHero];
            g.comTo = 180.0f + Mg10Diff(atan2f(h->pos.x, h->pos.z - BOWSER_Z) * 57.29578f, 180.0f);
        }
        g.comTo = Mg10Clamp(g.comTo, 150.0f, 210.0f);
        d = g.comTo - g.comYaw;
        g.comYaw += Mg10Clamp(d, -g.comTurn, g.comTurn);
    }
    g.yawTo = g.comYaw;
    g.down = DOWN_HIGH;
    if (--g.fireTime >= 0) {
        return 0;
    }
    if (g.mode != 3) {
        g.fireSpan = MG10_SEC(Between(table[level][0], table[level][1]));
    }
    g.fireTime = g.fireSpan;
    return 1;
}

/* where he looks: the stick, the aiming field of the app or the leaning phone. MP10 blows into the microphone or presses A;
 * here it is A, or the button in the app. Right is right on the TV (MP10's own picture for Bowser looks the other way) */
static s32 PlayerFire(void)
{
    s32 v = mg10Bk.tap[0], fire = (mg10Bk.down & PAD_BUTTON_A) != 0;

    if (mg10Bk.tapNew[0] && v >= 0) {
        g.askX = (f32)(v % (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
        g.askY = (f32)(v / (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
    }
    if (mg10Bk.sx != 0.0f || mg10Bk.sy != 0.0f) {
        g.askX = mg10Bk.sx;
        g.askY = -mg10Bk.sy;
        g.stick = 1;
    }
    else if (g.stick) {
        g.stick = 0;
        g.askX = g.askY = 0.0f;
    }
    if (mg10Bk.tapNew[1]) {
        fire = 1;
    }
    g.yawTo = 180.0f + AIM_WIDE * Mg10Clamp(g.askX, -1.0f, 1.0f);
    g.down = (DOWN_LOW + DOWN_HIGH) * 0.5f + (DOWN_HIGH - DOWN_LOW) * 0.5f * Mg10Clamp(g.askY, -1.0f, 1.0f);
    g.comYaw = g.yaw; /* should a computer take over */
    return fire && g.sinceFire > FIRE_WAIT;
}

static void BowserPlay(void)
{
    f32 d;
    s32 fire;

    g.sinceFire++;
    fire = mg10Bk.com ? ComFire() : PlayerFire();
    if (Mg10BowserIs(MP10BK_FIRE02)) {
        if (g.loaded && g.sinceFire > MOUTH_AT) {
            g.loaded = 0;
            FireStart(g.down, 1108.0f, 986.0f, M1001_SE_FIRE);
        }
        if (!Mg10BowserEnd()) {
            return; /* he does not turn while he breathes */
        }
        Mg10BowserMot(MP10BK_IDLE05, -1, 10, 1);
    }
    d = Mg10Diff(g.yawTo, g.yaw);
    if (fabsf(d) > 1.0f) {
        Mg10BowserMot(MP10BK_TURN04, -1, 10, 1);
        g.turnTime = 6;
    }
    else if (--g.turnTime < 0) {
        g.turnTime = 0;
        Mg10BowserMot(MP10BK_IDLE05, -1, 10, 1);
    }
    g.yaw += d * 5.0f / 60.0f;
    mg10Bk.rot.y = g.yaw;
    if (fire) {
        Mg10BowserMot(MP10BK_FIRE02, -1, 4, 0);
        g.sinceFire = 0;
        g.loaded = 1;
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void ComBox(MG10HERO *h, f32 x0, f32 z0, f32 x1, f32 z1)
{
    h->f[0] = Mg10Clamp(Between(x0, x1), -LIMIT_X, LIMIT_X);
    h->f[1] = Mg10Clamp(Between(z0, z1), -LIMIT_Z, LIMIT_Z);
    h->n[0] = 1;
    h->n[1] = 1;
}

/* 1 = this fire is dangerous and he knows where to go */
static s32 ComFlee(MG10HERO *h, FIRE *f)
{
    static const f32 react[5] = { 800.0f, 1200.0f, 1600.0f, 2000.0f, 2400.0f };
    f32 r = FireRadius(f), wide = r + 100.0f, x, lo, hi, a, b;

    if (react[Mg10HeroLevel(h)] <= fabsf(f->pos.z - h->pos.z) - r) {
        return 0;
    }
    if (h->n[1]) {
        return 1;
    }
    if (!h->n[2]) { /* he only runs to the side the fire comes from */
        a = LIMIT_X - 600.0f;
        if (f->vel.x > 0.0f && h->pos.x > -a) {
            ComBox(h, -a, -LIMIT_Z, -LIMIT_X, f->pos.z);
            return 1;
        }
        if (f->vel.x < 0.0f && h->pos.x < a) {
            ComBox(h, a, -LIMIT_Z, LIMIT_X, f->pos.z);
            return 1;
        }
        return 0;
    }
    if (f->vel.z > -0.1f) {
        return 0;
    }
    /* where it will leave the roof */
    x = f->pos.x + f->vel.x * (-LIMIT_Z - f->pos.z) / f->vel.z;
    a = x - 600.0f;
    b = x + 600.0f;
    lo = f->pos.x - wide < a ? f->pos.x - wide : a;
    hi = f->pos.x + wide > b ? f->pos.x + wide : b;
    if (h->pos.x < lo || h->pos.x > hi || h->pos.z > f->pos.z + wide) {
        return 0;
    }
    if (a >= -LIMIT_X && b <= LIMIT_X) {
        if (h->pos.x <= x) {
            ComBox(h, lo, -LIMIT_Z, -LIMIT_X, f->pos.z);
        }
        else {
            ComBox(h, hi, -LIMIT_Z, LIMIT_X, f->pos.z);
        }
    }
    else if (a >= -LIMIT_X) { /* no room on the one side: away from it, or behind the fire */
        if (x > LIMIT_X || h->pos.x < x) {
            ComBox(h, f->pos.x - wide, -LIMIT_Z, -LIMIT_X, f->pos.z);
        }
        else {
            ComBox(h, x, LIMIT_Z * 0.5f, LIMIT_X, LIMIT_Z);
        }
    }
    else {
        if (x < -LIMIT_X || x < h->pos.x) {
            ComBox(h, f->pos.x + wide, -LIMIT_Z, LIMIT_X, f->pos.z);
        }
        else {
            ComBox(h, x, LIMIT_Z * 0.5f, -LIMIT_X, LIMIT_Z);
        }
    }
    return 1;
}

static void HeroCom(MG10HERO *h, f32 *x, f32 *z)
{
    static const u8 clever[5] = { 0, 2, 4, 6, 8 }; /* so many times in eight */
    static const f32 wait[5][2] = { { 0.25f, 0.5f }, { 0.2f, 0.4f }, { 0.15f, 0.3f }, { 0.1f, 0.2f }, { 0.05f, 0.1f } };
    static const f32 back[5] = { 1.0f, 1.0f, 0.75f, 0.5f, 0.0f };
    FIRE *near = NULL;
    f32 d, dx, dz;
    s32 i, level = Mg10HeroLevel(h);

    h->wait--;
    for (i = 0; i < FIRE_NUM; i++) { /* the first fire that has not passed him */
        if (g.fire[i].on && h->pos.z < g.fire[i].pos.z + FireRadius(&g.fire[i]) + 100.0f && (near == NULL || g.fire[i].pos.z < near->pos.z)) {
            near = &g.fire[i];
        }
    }
    if (near == NULL || !ComFlee(h, near)) {
        h->n[1] = 0;
        if (h->wait < 0) {
            h->n[2] = (frand() & 7) < clever[level];
            h->n[0] = 0;
            if ((frand() & 3) == 0) {
                h->f[0] = Between(-LIMIT_X, LIMIT_X);
                h->f[1] = Between(-LIMIT_Z, LIMIT_Z * back[level]);
                h->n[0] = 1;
            }
            h->wait = MG10_SEC(4.0f * Between(wait[level][0], wait[level][1]));
        }
    }
    if (h->n[0]) {
        dx = h->f[0] - h->pos.x;
        dz = h->f[1] - h->pos.z;
        d = sqrtf(dx * dx + dz * dz);
        if (d <= RUN_SPEED) {
            h->n[0] = 0;
        }
        else {
            *x = dx / d;
            *z = dz / d;
        }
    }
}

static void HeroFree(MG10HERO *h)
{
    static const GXColor white = { 235, 230, 220, 150 };
    GXColor col = white;
    HuVecF at, vel;
    f32 x = 0.0f, z = 0.0f, d;

    if (g.play) {
        if (h->com) {
            HeroCom(h, &x, &z);
        }
        else {
            Mg10HeroStick(h, &x, &z);
            x = -x; /* the camera looks along z */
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
        Mg10HeroMot(h, H_RUN, -1, 0.4f + 0.8f * d);
        if (d > 0.7f && ++h->n[3] % 6 == 0) {
            at = h->pos;
            at.y += 12.0f;
            vel.x = -x;
            vel.y = 1.0f;
            vel.z = -z;
            Mg10FxEmit(g.dust, &at, &vel, 34.0f, 1.0f, 18, &col);
        }
    }
    else if (h->now == H_RUN || (h->now != H_IDLE && Mg10HeroMotEnd(h))) {
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
    }
}

static void HeroSmoke(MG10HERO *h)
{
    static const GXColor grey = { 90, 80, 80, 200 };
    GXColor col = grey;
    HuVecF at = h->pos, vel;

    if (h->time & 1) {
        return;
    }
    at.y += 60.0f;
    vel.x = vel.z = 0.0f;
    vel.y = 1.0f;
    Mg10FxEmit(g.smoke, &at, &vel, 60.0f, 1.0f, 40, &col);
}

static void HeroBurn(MG10HERO *h, FIRE *f)
{
    HuVecF at = h->pos;
    f32 dx, dy, dz, d, s;

    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1001_SE_BURN);
    CharFXPlay(h->charNo, 0x123);
    omVibrate(h->no, 20, 6, 6);
    dx = h->pos.x - f->pos.x;
    dy = h->pos.y + HERO_MID - f->pos.y;
    dz = h->pos.z - f->pos.z;
    if (Mg10HeroHurt(h, DAMAGE)) { /* off the roof, always to the front */
        if (fabsf(dx) < 1.0f) {
            dx = 100.0f * (Mg10Rand() - 0.5f);
        }
        dz = dz > 0.0f ? -dz : dz;
        d = sqrtf(dx * dx + dy * dy + dz * dz);
        d = d < 1.0f ? 1.0f : d;
        h->to.x = dx / d * HIT_SPEED;
        h->to.y = THROW_UP;
        h->to.z = dz / d * HIT_SPEED;
        Mg10Se(M1001_SE_THROWN);
        Mg10HeroMot(h, H_THROWN, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    d = sqrtf(dx * dx + dz * dz);
    if (d < 1.0f) {
        dx = Mg10Rand() - 0.5f;
        dz = -1.0f;
        d = sqrtf(dx * dx + dz * dz);
    }
    /* the farther from the middle the fire is, the weaker */
    s = sqrtf(f->pos.x * f->pos.x + f->pos.y * f->pos.y + f->pos.z * f->pos.z) / 1094.0f;
    s = (500.0f * (1.0f - s) + 50.0f) / 60.0f;
    h->to.x = dx / d * s;
    h->to.z = dz / d * s;
    d = atan2f(h->to.x, h->to.z) * 57.29578f;
    h->yaw = fabsf(Mg10Diff(d, h->rot.y)) >= 90.0f ? d + 180.0f : d;
    h->f[2] = HIT_SPEED;
    h->n[0] = h->n[1] = 0;
    Mg10HeroMot(h, H_BURN, -1, 1.0f);
    Mg10HeroState(h, ST_BURN);
}

static void HeroTouch(MG10HERO *h)
{
    FIRE *f;
    f32 x, y, z, r;
    s32 i;

    if (!g.play || h->out || h->blink > 0 || h->state != ST_FREE) {
        return;
    }
    for (i = 0; i < FIRE_NUM; i++) {
        f = &g.fire[i];
        r = FireRadius(f);
        if (!f->on || r <= 0.0f) {
            continue;
        }
        x = h->pos.x - f->pos.x;
        y = h->pos.y + HERO_MID - f->pos.y;
        z = h->pos.z - f->pos.z;
        if (x * x + y * y + z * z < r * r) {
            HeroBurn(h, f);
            return;
        }
    }
}

/* he flies on, but not over the edge: there he comes back half as fast */
static void HeroFly(MG10HERO *h)
{
    s32 back = 0;

    h->pos.x += h->to.x;
    h->pos.z += h->to.z;
    if ((h->pos.x <= -LIMIT_X && h->to.x < 0.0f) || (h->pos.x >= LIMIT_X && h->to.x > 0.0f)) {
        h->to.x = -h->to.x;
        back = 1;
    }
    if ((h->pos.z <= -LIMIT_Z && h->to.z < 0.0f) || (h->pos.z >= LIMIT_Z && h->to.z > 0.0f)) {
        h->to.z = -h->to.z;
        back = 1;
    }
    if (back) {
        h->to.x *= 0.5f;
        h->to.z *= 0.5f;
    }
}

static void HeroFrame(MG10HERO *h)
{
    static const f32 place[4] = { 700.0f, 400.0f, -400.0f, -700.0f };
    f32 dx, dz, d;

    switch (h->state) {
        case ST_OPENING:
            if (mg10.count >= MG10_SEC(2.16667f)) {
                Mg10HeroMot(h, H_SURPRISE, H_IDLE, 1.0f);
                CharFXPlay(h->charNo, 0x123);
                Mg10HeroState(h, ST_LOOK);
            }
            break;
        case ST_LOOK: /* until the move is over and 1.67 seconds more */
            if (h->now == H_SURPRISE && !Mg10HeroMotEnd(h) && h->time < 120) {
                h->wait = MG10_SEC(1.66667f);
            }
            else if (--h->wait < 0) {
                h->to.x = place[h->no];
                h->to.z = -300.0f;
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
            break;
        case ST_WAIT:
            if (g.play) {
                h->wait = 0;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_FREE:
            HeroFree(h);
            HeroTouch(h);
            break;
        case ST_BURN: /* up with smoke behind him, then once more from the ground */
        case ST_DROP:
            HeroSmoke(h);
            HeroFly(h);
            h->pos.y += h->f[2];
            h->f[2] -= GRAVITY;
            if (h->f[2] < 0.0f && h->state == ST_DROP && h->now == H_BURN) {
                Mg10HeroMot(h, H_FALL, -1, 1.0f);
            }
            if (h->pos.y <= 0.0f && h->f[2] < 0.0f) {
                h->pos.y = 0.0f;
                if (h->state == ST_BURN) {
                    Mg10Se(M1001_SE_FALL);
                    h->f[2] = BOUNCE_SPEED;
                    Mg10HeroState(h, ST_DROP);
                }
                else {
                    h->blink = BLINK;
                    h->wait = 0;
                    Mg10HeroMot(h, H_LAND, H_IDLE, 1.0f);
                    Mg10HeroState(h, ST_FREE);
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
            if (h->pos.y < -5500.0f) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            return;
        case ST_GONE:
            return;
    }
    h->pos.x = Mg10Clamp(h->pos.x, -LIMIT_X, LIMIT_X);
    h->pos.z = Mg10Clamp(h->pos.z, -LIMIT_Z, LIMIT_Z);
    h->rot.y = Mg10Turn(h->rot.y, h->yaw, h->state == ST_WAIT ? 6.7f : 20.0f);
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
/* the camera looks to the middle of those who are left, a metre to each side at most */
static void CameraFollow(void)
{
    f32 lo = 0.0f, hi = 0.0f;
    s32 i;

    if (!g.follow) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out) {
            lo = mg10Hero[i].pos.x < lo ? mg10Hero[i].pos.x : lo;
            hi = mg10Hero[i].pos.x > hi ? mg10Hero[i].pos.x : hi;
        }
    }
    g.lookX = Mg10Clamp(g.lookX + ((lo + hi) * 0.5f - g.lookX) / 60.0f, -100.0f, 100.0f);
    mg10CamTurn.x = g.lookX;
}

/* for the app: time left and who plays him, where he looks (0-15 from left to right), where the heroes are on a field of
 * 5 x 3 as the TV shows it (15 = out) */
static void Info(void)
{
    MG10HERO *h;
    s32 i, v[4];

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        v[i] = h->out ? 15 : (s32)Mg10Clamp((LIMIT_X - h->pos.x) / (LIMIT_X * 2.0f) * 5.0f, 0.0f, 4.0f) +
            5 * (s32)Mg10Clamp((LIMIT_Z - h->pos.z) / (LIMIT_Z * 2.0f) * 3.0f, 0.0f, 2.0f);
    }
    BowserModeLiveInfo(0, Mg10TimerSec() | (mg10Bk.com ? 32 : 0) | (g.play ? 64 : 0));
    BowserModeLiveInfo(1, (s32)(Mg10Clamp((g.yaw - 180.0f) / AIM_WIDE, -1.0f, 1.0f) * 7.5f + 7.99f) | (g.sinceFire > FIRE_WAIT ? 16 : 0));
    BowserModeLiveInfo(2, v[0] | (v[1] << 4));
    BowserModeLiveInfo(3, v[2] | (v[3] << 4));
}

static void Frame(void)
{
    f32 *path;
    s32 i;

    if (mg10.step == MG10_STEP_OPENING && g.path != NULL && mg10.count < g.path[0]) {
        path = (f32 *)(g.path + 1) + 6 * mg10.count;
        mg10Bk.pos.y = path[1];
    }
    if (g.play) {
        BowserPlay();
    }
    FireFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    if (g.play) {
        Mg10HeroPush(35.0f);
    }
    CameraFollow();
    if (mg10.mode) {
        Info();
    }
}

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

static void Setup(void)
{
    static HuVecF eye = { 0.0f, 4000.0f, 1.0f }, up = { 0.0f, 0.0f, 1.0f }, at = { 0.0f, 0.0f, 0.0f };
    MG10HERO *h;
    s16 mdl;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.yaw = g.yawTo = 180.0f;
    g.down = DOWN_HIGH;
    g.sinceFire = FIRE_WAIT + 1;
    g.last = FIRE_NUM - 1;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    Hu3DShadowCreate(30.0f, 500.0f, 6000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Mg10Model(M1001_DATA_STAGE);
    mdl = Mg10Model(M1001_DATA_GROUND);
    if (mdl >= 0) {
        Hu3DModelShadowMapSet(mdl);
    }
    /* sky and lava reach farther than this camera sees: both are smaller, seen from the camera's place */
    mdl = Mg10Model(M1001_DATA_MAGMA);
    if (mdl >= 0) {
        Hu3DModelScaleSet(mdl, 0.7f, 0.7f, 0.7f);
        Hu3DModelPosSet(mdl, 0.0f, 336.0f, -720.0f);
    }
    Scroll(mdl, "mg0k01_magma01", 1.0f / 6000.0f, 1.0f / 8000.0f);
    mdl = Mg10Model(M1001_DATA_SKY);
    if (mdl >= 0) {
        Hu3DModelScaleSet(mdl, 0.45f, 0.45f, 0.45f);
        Hu3DModelPosSet(mdl, 0.0f, 616.0f, -1320.0f);
    }
    Scroll(mdl, "mg0k01_sky00", 1.0f / 5000.0f, 0.0f);
    for (i = 0; i < FIRE_NUM; i++) {
        g.fire[i].mdl = i == 0 ? Mg10Model(M1001_DATA_FIREBALL) : (g.fire[0].mdl < 0 ? -1 : Hu3DModelLink(g.fire[0].mdl));
        if (g.fire[i].mdl >= 0) {
            Hu3DModelCameraSet(g.fire[i].mdl, HU3D_CAM0);
            Hu3DModelLayerSet(g.fire[i].mdl, 2);
            Hu3DModelDispOff(g.fire[i].mdl);
        }
    }
    Scroll(g.fire[0].mdl, "mg0k01_fireball03", 1.0f / 60.0f, 0.0f); /* guess: how fast it turns */
    Scroll(g.fire[0].mdl, "mg0k01_fire_around_r", 0.0f, 1.0f / 40.0f);
    mdl = Hu3DHookFuncCreate(LightDraw);
    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, 1);
        Hu3DModelCameraSet(mdl, HU3D_CAM0);
    }
    Mg10CamFile(M1001_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.path = Mg10ReadWords32(M1001_DATA_KOOPA);
    g.glow = Hu3DParticleCreate(Mg10Anim(M1001_DATA_GLOW), FIRE_NUM);
    if (g.glow >= 0) {
        g.glowPar = Hu3DData[g.glow].hookData;
        for (i = 0; i < FIRE_NUM; i++) {
            g.glowPar->data[i].scale = 0.0f;
        }
        Hu3DParticleBlendModeSet(g.glow, HU3D_PARTICLE_BLEND_ADDCOL);
        Hu3DModelLayerSet(g.glow, 3);
        Hu3DModelCameraSet(g.glow, HU3D_CAM0);
    }
    g.flame = Mg10FxCreate(Mg10Anim(M1001_DATA_FIRE), 0, 100, 1);
    g.smoke = Mg10FxCreate(Mg10Anim(M1001_DATA_SMOKE), 0, 110, 0);
    g.dust = Mg10FxCreate(Mg10Anim(M1001_DATA_DUST), 0, 50, 0);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = (1.5f - i) * 200.0f;
        Hu3DMotionTimeSet(h->mdl, 60.0f * Mg10Rand());
        Mg10HeroState(h, ST_OPENING);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 1.6f);
    mg10Bk.rot.y = 180.0f;
    mg10Bk.pos.y = 2500.0f;
    mg10Bk.pos.z = BOWSER_Z;
    Mg10BowserMot(MP10BK_JUMP01B, -1, 0, 1);
}

static void Until(f32 sec)
{
    while (mg10.count < MG10_SEC(sec)) {
        HuPrcVSleep();
    }
}

static void Opening(void)
{
    s32 i, busy = 1;

    Mg10CamPlay(0, 0);
    Until(2.25f);
    Mg10BowserMot(MP10BK_JUMP01C, MP10BK_IDLE05, 0, 0);
    Mg10RumbleAll(20);
    Mg10Quake(24, 30.0f);
    Until(2.75f);
    Mg10BowserMot(MP10BK_FIRE01A, MP10BK_IDLE05, 6, 0);
    Until(3.08333f);
    g.breath = 1;
    Until(4.5f);
    g.breath = 0;
    FireStart(20.0f, 1090.0f, 1111.0f, M1001_SE_FIRE_OP);
    while (busy || !Mg10CamEnd()) {
        busy = 0;
        for (i = 0; i < 4; i++) {
            busy |= mg10Hero[i].state != ST_WAIT;
        }
        HuPrcVSleep();
    }
    g.follow = 1;
}

static void Play(void)
{
    g.play = 1;
    Mg10TimerSet(SECONDS);
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i, busy = 1;

    mg10Bk.motSpeed = 1.0f;
    if (Mg10HeroAlive() == 0) {
        Mg10BowserMot(MP10BK_LAUGH01, MP10BK_IDLE00, 10, 0);
        return;
    }
    Mg10BowserMot(MP10BK_CHAGRINED00, MP10BK_IDLE00, 10, 0);
    while (busy) {
        busy = 0;
        for (i = 0; i < 4; i++) {
            h = &mg10Hero[i];
            busy |= !h->out && (h->state == ST_BURN || h->state == ST_DROP);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            h->yaw = 180.0f; /* to the camera */
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
}

static const MG10DEF def = { 1, MP10MUS_K_001, M1001_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
