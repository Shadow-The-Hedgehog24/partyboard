/* Wicked Wheel (mg0k04 of Mario Party 10): the heroes run in a big wheel that Bowser spins. Balls of lightning wait on both
 * sides and come closer for 15 seconds; whoever is carried into them, or runs into them, loses a heart. Numbers are those of
 * MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1004_data.h"

#define SECONDS 15
#define DAMAGE 1
#define WHEEL_Y 470.0f
#define WHEEL_R 460.0f                       /* where the feet are */
#define ROUND (2.0f * 3.14159265f * WHEEL_R) /* once around */
#define WHEEL_MAX (18.0f * MG10_M / 60.0f)
#define BACK_MAX 200.0f                      /* backwards it only gives this much */
#define HERO_MAX (24.0f * MG10_M / 60.0f)
#define HERO_RUN (6.0f * MG10_M / 60.0f)
#define HERO_WALK (3.0f * MG10_M / 60.0f)
#define HERO_LEAST (1.0f * MG10_M / 60.0f)   /* slower than this he stands */
#define HERO_WIDE (100.0f * 360.0f / ROUND)  /* degrees between a hero's middle and his edge */
#define PULL_FREE 120.0f                     /* so far from the bottom nothing pulls him down */
#define KNOCK_FWD (7.2f * MG10_M / 60.0f)
#define KNOCK_BACK (4.3f * MG10_M / 60.0f)
#define BALL_X 550.0f
#define BALL_R (WHEEL_R - 50.0f)
#define GRAVITY (980.0f / 3600.0f)
#define PRESS_FAST 7.5f                      /* guess: a press every so many frames is the hardest shake (8 a second) */
#define SPIN_FAST 12.0f                      /* guess: degrees a frame of Bowser's stick for the full speed (2 turns a second) */
#define LIVE_LOST 45                         /* guess: no word from the app for so long: his finger is off */

enum { H_IDLE1, H_SURPRISE, H_IDLE, H_WALK, H_RUN, H_FRONT, H_BEHIND, H_THROWN, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE01, 0, 6, 1 },
    { MP10MOT_SURPRISE00, 0, 6, 0 },
    { MP10MOT_IDLE00, 0, 6, 1 },
    { MP10MOT_WALK00, 2, 6, 1 },
    { MP10MOT_RUN00, 3, 6, 1 },
    { MP10MOT_DAMAGE00, 4, 6, 0 },
    { MP10MOT_DAMAGE01, 4, 6, 0 },
    { MP10MOT_WRIGGLE00, 4, 0, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_LAUGH01, MP10BK_ROLL_IDLE00, MP10BK_ROLL_IDLE01, MP10BK_ROLL_OP00, MP10BK_ROLL_ROT00, MP10BK_ROLL_ROT01,
    MP10BK_ROLL_STOP00A, MP10BK_ROLL_STOP00B, MP10BK_ROLL_STOP00C, MP10BK_CHAGRINED00 };
static const s16 cues[] = M1004_CUES;

enum { ST_OPENING, ST_LOOK, ST_CARRIED, ST_SLOW, ST_WAIT, ST_FREE, ST_KNOCK, ST_THROWN, ST_GONE, ST_END };

/* what a hero keeps: f[0] way he has run, f[1] how hard he runs 0-1, f[2] speed while he is knocked, f[3] a computer's wish;
 * n[0] frames since his last press, n[1] frames between the last two, n[2] side the stick was on, n[3] frames of dust */

static struct {
    s16 wheel;
    s16 front;
    s16 ball[4];                  /* right front, right back, left front, left back */
    s16 reflect[2];
    f32 way;                      /* how far the wheel has turned, along its floor */
    f32 step;                     /* the same in this frame */
    f32 power;                    /* -0.1..1 */
    f32 give;                     /* backwards: how much of BACK_MAX is used */
    f32 slow;                     /* how much of the slow running down counts */
    s16 pushed;
    s16 brake;                    /* 1 = it stops fast by itself */
    f32 angle;                    /* of the balls, from the bottom */
    s32 playTime;
    s16 spark;
    s16 play;
    s32 sparkSe;
    s32 rollSe;
    s32 quietSe;
    f32 look;                     /* the camera goes in while the wheel is fast */
    s16 fast;                     /* it was at full speed: a stop makes everything shake */
    s16 follow;
    /* Bowser's hand */
    s16 hold;
    f32 turn;
    s32 still;
    s32 lock;
    s32 rollTime;
    s32 lost;
    f32 dir[4];                   /* where his stick was */
    s16 dirNum;
    s32 comWait;
    s16 comHold;
    f32 comTurn;
    s16 bowserStep;
    s16 glow;
    HU3DPARTICLE *glowPar;
    MG10FX *sparkFx;
    MG10FX *dust;
} g;

static f32 WayAngle(f32 way)
{
    f32 a = fmodf((way - g.way) * 360.0f / ROUND, 360.0f);

    if (a < -180.0f) {
        a += 360.0f;
    }
    return a > 180.0f ? a - 360.0f : a;
}

/* ---- the wheel ----------------------------------------------------------------------------------------------- */
static void WheelPush(f32 power)
{
    g.power = power < -0.1f ? -0.1f : power;
    g.pushed = 1;
}

static f32 Toward(f32 v, f32 to, f32 step)
{
    if (fabsf(to - v) <= step) {
        return to;
    }
    return v < to ? v + step : v - step;
}

static void WheelTurn(void)
{
    f32 p;

    if (!g.pushed) {
        g.power = Toward(g.power, 0.0f, g.brake ? 2.0f / 60.0f : g.slow / 300.0f);
    }
    g.pushed = 0;
    p = Mg10Clamp(g.power, -1.0f, 1.0f);
    g.step = p * WHEEL_MAX;
    g.give = Mg10Clamp(g.give + g.step, -BACK_MAX, 0.0f);
    g.step *= (BACK_MAX + g.give) / BACK_MAX;
    g.way += g.step;
    if (g.way > ROUND * 64.0f) { /* keep the numbers small */
        s32 i;

        g.way -= ROUND * 64.0f;
        for (i = 0; i < 4; i++) {
            mg10Hero[i].f[0] -= ROUND * 64.0f;
        }
    }
    p = fabsf(p);
    if (p > 0.0f && g.rollSe < 0) {
        g.rollSe = Mg10Se(M1004_SE_ROLL);
    }
    if (g.rollSe >= 0) {
        HuAudFXVolSet(g.rollSe, (s16)(1.0f + 126.0f * p));
    }
    if (g.wheel >= 0) {
        Hu3DModelRotSet(g.wheel, -fmodf(g.way * 360.0f / ROUND, 360.0f), 0.0f, 0.0f);
    }
}

/* the camera goes in while the wheel is fast, and bobs with its beams. MP10 goes 2.2 m to the side; here it is half of
 * that, or Bowser would leave a 4:3 picture */
static void CameraFollow(void)
{
    f32 v = Mg10Clamp(fabsf(g.step) / WHEEL_MAX, 0.0f, 1.0f), b;

    if (!g.follow) {
        return;
    }
    g.look = Toward(g.look, v, 0.5f / 60.0f);
    b = sinf(g.way / WHEEL_R * 16.0f);
    mg10CamAdd.x = -200.0f * g.look;
    mg10CamAdd.y = -50.0f * g.look + (b > 0.0f ? 8.0f * v * b : 0.0f);
    mg10CamAdd.z = 110.0f * g.look;
    if (g.look >= 1.0f) {
        g.fast = 1;
    }
    else if (g.look < 0.5f) {
        g.fast = 0;
    }
}

/* ---- the balls of lightning ----------------------------------------------------------------------------------- */
static void BallPlace(s32 no, HuVecF *out)
{
    f32 a = ((no & 2) ? -g.angle : g.angle) * 0.01745329f;

    out->x = (no & 1) ? -BALL_X : BALL_X;
    out->y = WHEEL_Y - BALL_R * cosf(a);
    out->z = -BALL_R * sinf(a);
}

static void BallFrame(void)
{
    HU3DPARTICLEDATA *d;
    HuVecF p;
    f32 t, k, s;
    s32 i;

    if (g.play) {
        /* 100 degrees at first, 87.5 after 5 seconds, 75 at the end; they swing once a second */
        t = g.playTime++ / 60.0f;
        if (t > 5.0f) {
            k = 0.5f + 0.5f * (t - 5.0f) / (SECONDS - 5.0f);
            s = 2.0f;
        }
        else {
            k = 0.5f * t / 5.0f;
            s = 4.0f * k;
        }
        g.angle = 100.0f - 25.0f * k + s * sinf(t * 6.2831853f);
    }
    for (i = 0; i < 4; i++) {
        BallPlace(i, &p);
        t = 1.0f + 0.04f * sinf(mg10.count * 0.15f + i * 1.6f);
        if (g.ball[i] >= 0) {
            Hu3DModelPosSetV(g.ball[i], &p);
            Hu3DModelRotSet(g.ball[i], 0.0f, 90.0f, (i & 2) ? 90.0f - g.angle : g.angle - 90.0f);
            Hu3DModelScaleSet(g.ball[i], t, t, t);
        }
        if (g.glowPar != NULL) {
            d = &g.glowPar->data[i];
            d->pos = p;
            d->scale = g.spark ? 210.0f + 60.0f * Mg10Rand() : 0.0f;
            d->color.r = 255;
            d->color.g = 190;
            d->color.b = 60;
            d->color.a = 150;
            d->cameraBit = HU3D_CAM0;
        }
    }
    for (i = 0; i < 2; i++) {
        if (g.reflect[i] >= 0) {
            Hu3DModelRotSet(g.reflect[i], i ? g.angle : -g.angle, 0.0f, 0.0f);
            Hu3DModelTPLvlSet(g.reflect[i], 0.35f + 0.5f * Mg10Rand());
        }
    }
    if (g.glowPar != NULL) { /* the lamps of the three towers */
        for (i = 0; i < 3; i++) {
            static const HuVecF lamp[3] = { { 0.0f, 800.0f, 3550.0f }, { -3074.0f, 800.0f, 1775.0f }, { -3074.0f, 800.0f, -1775.0f } };

            d = &g.glowPar->data[4 + i];
            d->pos = lamp[i];
            d->scale = 900.0f + 250.0f * Mg10Rand();
            d->color.r = 90;
            d->color.g = 170;
            d->color.b = 255;
            d->color.a = 170;
            d->cameraBit = HU3D_CAM0;
        }
    }
}

/* a flash of lightning from a to b that turns to the camera: a wide weak light and a narrow strong one */
#define JAG 9

static void Flash(const HuVecF *a, const HuVecF *b, f32 jag, f32 wide, const GXColor *col, u32 seed)
{
    static const f32 breadth[2] = { 1.0f, 0.22f };
    HuVecF at[JAG + 1], way, eye, side;
    f32 t, d, w;
    s32 i, k, n;
    u8 alpha;

    way.x = b->x - a->x;
    way.y = b->y - a->y;
    way.z = b->z - a->z;
    for (i = 0; i <= JAG; i++) {
        t = (f32)i / JAG;
        d = jag * ((i == 0 || i == JAG) ? 0.0f : 1.0f);
        seed = seed * 1103515245 + 12345;
        at[i].x = a->x + way.x * t + d * ((s32)((seed >> 16) & 255) - 128) / 128.0f * (fabsf(way.x) > 0.7f * (fabsf(way.y) + fabsf(way.z)) ? 0.0f : 1.0f);
        seed = seed * 1103515245 + 12345;
        at[i].y = a->y + way.y * t + d * ((s32)((seed >> 16) & 255) - 128) / 128.0f;
        seed = seed * 1103515245 + 12345;
        at[i].z = a->z + way.z * t + d * ((s32)((seed >> 16) & 255) - 128) / 128.0f;
    }
    for (k = 0; k < 2; k++) {
        for (n = 0; n < 2; n++) { /* both halves: from nothing at the edge to all in the middle */
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (JAG + 1) * 2);
            for (i = 0; i <= JAG; i++) {
                eye.x = Hu3DCamera[0].pos.x - at[i].x;
                eye.y = Hu3DCamera[0].pos.y - at[i].y;
                eye.z = Hu3DCamera[0].pos.z - at[i].z;
                side.x = way.y * eye.z - way.z * eye.y;
                side.y = way.z * eye.x - way.x * eye.z;
                side.z = way.x * eye.y - way.y * eye.x;
                d = sqrtf(side.x * side.x + side.y * side.y + side.z * side.z);
                w = wide * breadth[k] * (n ? -1.0f : 1.0f) / (d < 0.001f ? 1.0f : d);
                alpha = k ? 255 : col->a;
                GXPosition3f32(at[i].x + side.x * w, at[i].y + side.y * w, at[i].z + side.z * w);
                GXColor4u8(col->r, col->g, col->b, 0);
                GXPosition3f32(at[i].x, at[i].y, at[i].z);
                if (k) {
                    GXColor4u8(255, 250, 215, alpha);
                }
                else {
                    GXColor4u8(col->r, col->g, col->b, alpha);
                }
            }
            GXEnd();
        }
    }
}

static void DrawBegin(Mtx mtx, s32 add)
{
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
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, add ? GX_BL_ONE : GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
}

static void FlashDraw(HU3DMODEL *model, Mtx mtx)
{
    static const HuVecF from[4] = { { 2898.0f, -22.0f, 2081.0f }, { -353.0f, -22.0f, 3550.0f }, { -3251.0f, -22.0f, 1469.0f }, { -2898.0f, -22.0f, -2081.0f } };
    static const HuVecF to[4] = { { 353.0f, -22.0f, 3550.0f }, { -2898.0f, -22.0f, 2081.0f }, { -3251.0f, -22.0f, -1469.0f }, { -353.0f, -22.0f, -3550.0f } };
    static const GXColor blue = { 60, 130, 255, 120 }, gold = { 255, 170, 30, 140 };
    HuVecF a, b;
    u32 seed = mg10.count / 3 * 7919 + 17;
    s32 i;

    DrawBegin(mtx, 1);
    for (i = 0; i < 4; i++) {
        Flash(&from[i], &to[i], 90.0f, 60.0f, &blue, seed + i * 101);
    }
    if (g.spark) {
        for (i = 0; i < 4; i++) {
            BallPlace(i & 2, &a);
            BallPlace((i & 2) + 1, &b);
            Flash(&a, &b, 34.0f, (i & 1) ? 34.0f : 60.0f, &gold, seed + i * 977 + 5);
        }
    }
}

/* the heroes' shadows on the round floor */
static void ShadowDraw(HU3DMODEL *model, Mtx mtx)
{
    MG10HERO *h;
    f32 a, r, y, z, wide = 62.0f;
    s32 i, k;

    DrawBegin(mtx, 0);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->state == ST_THROWN || h->state == ST_GONE) {
            continue;
        }
        a = WayAngle(h->f[0]) * 0.01745329f;
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 14);
        for (k = -1; k <= 12; k++) {
            r = k < 0 ? 0.0f : wide;
            y = r * sinf(k * 0.5235988f) / WHEEL_R + a;
            z = WHEEL_R + 6.0f;
            GXPosition3f32(h->pos.x + r * cosf(k * 0.5235988f), WHEEL_Y - z * cosf(y), -z * sinf(y));
            GXColor4u8(0, 0, 0, k < 0 ? 170 : 0);
        }
        GXEnd();
    }
}

/* ---- Bowser: he spins the wheel with his hand ------------------------------------------------------------------ */
static void ComHand(void)
{
    static const f32 table[5][6] = { { 0.7f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f }, { 0.75f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f }, { 0.8f, 0.2f, 0.2f, 0.1f, 0.3f, 0.2f },
        { 0.9f, 0.3f, 0.1f, 0.0f, 0.5f, 0.1f }, { 1.0f, 0.2f, 0.1f, 0.0f, 0.6f, 0.1f } };
    const f32 *row = table[Mg10BowserLevel()];
    f32 r = Mg10Rand(), sum = 0.0f, t;
    s32 i;

    if (--g.comWait >= 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        sum += row[1 + i];
        if (r < sum) {
            break;
        }
    }
    g.comHold = 1;
    switch (i) {
        case 0:
            g.comTurn = 1.0f;
            t = 0.8f + 2.4f * Mg10Rand();
            break;
        case 1:
            g.comTurn = 0.6f + Mg10Rand();
            t = 0.5f + 0.7f * Mg10Rand();
            break;
        case 2:
            g.comTurn = 0.2f + 0.2f * Mg10Rand();
            t = 0.4f + 0.4f * Mg10Rand();
            break;
        case 3: /* stop and go */
            if (g.comTurn < row[0]) {
                g.comTurn = 0.9f + 0.2f * Mg10Rand();
                t = 0.1f + 0.1f * Mg10Rand();
            }
            else {
                g.comTurn = 0.0f;
                t = 0.4f + 0.4f * Mg10Rand();
            }
            break;
        default:
            g.comTurn = 0.0f;
            g.comHold = 0;
            t = 0.1f + 0.5f * Mg10Rand();
            break;
    }
    g.comTurn *= row[0];
    g.comWait = MG10_SEC(t);
}

/* his finger or his stick: g.hold = it is on the wheel, g.turn = how fast it goes round, 1 = as fast as the wheel can */
static void BowserHand(void)
{
    f32 a, sum;
    s32 v, i;

    if (mg10Bk.com) {
        ComHand();
        g.hold = g.comHold;
        g.turn = g.comTurn;
        return;
    }
    if (mg10Bk.tapNew[0] && mg10Bk.tap[0] >= 0) {
        /* the app: 1-45 = -0.1..1 (0 = still), 64 = the finger is on it */
        v = mg10Bk.tap[0];
        g.hold = (v & 64) != 0;
        g.turn = (v & 63) == 0 ? 0.0f : ((v & 63) - 1) / 40.0f - 0.1f;
        if (!g.hold && g.turn != 0.0f) {
            WheelPush(g.turn); /* the last of a quick swipe */
        }
        g.lost = 0;
        g.dirNum = 0;
        return;
    }
    if (mg10Bk.sx * mg10Bk.sx + mg10Bk.sy * mg10Bk.sy > 0.36f) {
        a = atan2f(mg10Bk.sx, mg10Bk.sy) * 57.29578f; /* clockwise = the way the wheel turns */
        for (i = 3; i > 0; i--) {
            g.dir[i] = g.dir[i - 1];
        }
        g.dir[0] = a;
        g.dirNum = g.dirNum < 4 ? g.dirNum + 1 : 4;
        sum = 0.0f;
        for (i = 1; i < g.dirNum; i++) {
            sum += Mg10Diff(g.dir[i - 1], g.dir[i]);
        }
        g.turn = g.dirNum < 2 ? 0.0f : Mg10Clamp(sum / (g.dirNum - 1) / SPIN_FAST, -2.0f, 2.0f);
        g.turn = fabsf(g.turn) < 0.04f ? 0.0f : g.turn;
        g.hold = 1;
        g.lost = LIVE_LOST;
        return;
    }
    if (g.dirNum > 0) {
        g.dirNum = 0;
        g.hold = 0;
    }
    if (mg10Bk.btn & PAD_BUTTON_B) { /* without a stick that turns: B holds it, A pushes */
        g.hold = 1;
        g.turn = 0.0f;
        g.lost = LIVE_LOST;
    }
    else if (mg10Bk.btn & PAD_BUTTON_A) {
        g.hold = 1;
        g.turn = 0.75f;
        g.lost = LIVE_LOST;
    }
    else if (++g.lost > LIVE_LOST) {
        g.hold = 0;
        g.turn = 0.0f;
    }
}

static void HandSound(f32 power)
{
    f32 d = fabsf(Mg10Clamp(power, -1.0f, 1.0f) - g.step / WHEEL_MAX);
    s32 se = Mg10Se(M1004_SE_TOUCH);

    if (se >= 0) {
        HuAudFXVolSet(se, (s16)(63.0f + 64.0f * (d > 1.0f ? 1.0f : d)));
    }
}

static void BowserStop(void)
{
    Mg10BowserMot(MP10BK_ROLL_STOP00A, MP10BK_ROLL_STOP00B, 6, 0);
}

static void BowserSpeed(f32 speed)
{
    mg10Bk.motSpeed = speed;
    if (mg10Bk.mdl >= 0) {
        Hu3DMotionSpeedSet(mg10Bk.mdl, speed);
    }
}

static void BowserPlay(void)
{
    s32 rot = Mg10BowserIs(MP10BK_ROLL_ROT00) || Mg10BowserIs(MP10BK_ROLL_ROT01);
    s32 stop = Mg10BowserIs(MP10BK_ROLL_STOP00A) || Mg10BowserIs(MP10BK_ROLL_STOP00B), move;
    f32 v = g.turn, s = fabsf(v);

    if (g.lock > 0) {
        g.lock--;
        return;
    }
    if (g.hold) {
        if (s > 0.0f) {
            WheelPush(v);
            move = v > 0.0f ? MP10BK_ROLL_ROT00 : MP10BK_ROLL_ROT01;
            if (!Mg10BowserIs(move) || Mg10BowserEnd()) {
                Mg10BowserMot(move, -1, 4, 0);
                HandSound(v);
                g.still = 0;
            }
            BowserSpeed(s);
        }
        else if (!stop && ++g.still > 2) {
            WheelPush(0.0f);
            if (g.fast) {
                g.fast = 0;
                BowserStop();
                g.lock = 8;
                Mg10Quake(18, 20.0f);
            }
            else {
                Mg10BowserMot(MP10BK_ROLL_IDLE01, -1, 6, 1);
                BowserSpeed(1.0f);
            }
        }
        return;
    }
    if (rot && !Mg10BowserEnd()) {
        return;
    }
    g.still = 0;
    if (stop) {
        Mg10BowserMot(MP10BK_ROLL_STOP00C, MP10BK_ROLL_IDLE00, 6, 0);
        g.lock = 8;
    }
    else if (!Mg10BowserIs(MP10BK_ROLL_STOP00C)) {
        Mg10BowserMot(MP10BK_ROLL_IDLE00, -1, 8, 1);
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
/* roll: how he leans in the round, yaw: where he looks (180 = the way he runs) */
static void HeroTurn(MG10HERO *h, f32 roll, f32 yaw)
{
    f32 a = roll * 0.01745329f, b = yaw * 0.01745329f;
    f32 sa = sinf(a), ca = cosf(a), s = sinf(b), c = cosf(b);

    h->rot.x = atan2f(sa, ca * c) * 57.29578f;
    h->rot.y = asinf(Mg10Clamp(ca * s, -1.0f, 1.0f)) * 57.29578f;
    h->rot.z = atan2f(sa * s, c) * 57.29578f;
}

static void HeroPlace(MG10HERO *h)
{
    f32 a = WayAngle(h->f[0]), r = a * 0.01745329f;

    h->pos.y = WHEEL_Y - WHEEL_R * cosf(r);
    h->pos.z = -WHEEL_R * sinf(r);
    HeroTurn(h, a * 0.6f, h->yaw);
}

/* the round floor pulls him to the bottom, and the balls are as far as he gets */
static void HeroPull(MG10HERO *h)
{
    f32 d = g.way - h->f[0], lim = g.angle * ROUND / 360.0f + 20.0f;

    if (d > PULL_FREE) {
        h->f[0] += (d - PULL_FREE) / (1.2f * 60.0f);
    }
    else if (d < -PULL_FREE) {
        h->f[0] += (d + PULL_FREE) / (1.2f * 60.0f);
    }
    h->f[0] = Mg10Clamp(h->f[0], g.way - lim, g.way + lim);
}

static f32 HeroCom(MG10HERO *h)
{
    static const f32 table[5][4] = { { 0.64f, 0.02f, 0.08f, 0.4f }, { 0.62f, 0.03f, 0.12f, 0.35f }, { 0.6f, 0.04f, 0.16f, 0.3f }, { 0.5f, 0.06f, 0.2f, 0.25f },
        { 0.4f, 0.08f, 0.3f, 0.2f } };
    const f32 *row = table[Mg10HeroLevel(h)];
    f32 a = WayAngle(h->f[0]), edge = (g.angle - HERO_WIDE) * row[0], want = 0.0f;

    if (--h->wait < 0) {
        h->to.x = edge * (2.0f * Mg10Rand() - 1.0f); /* the angle he likes for the next moment */
        h->wait = MG10_SEC(row[3] * Mg10Rand());
    }
    if (h->to.x > a) {
        want = (h->to.x - a) / (HERO_MAX * 360.0f / ROUND);
    }
    h->f[3] += (want - h->f[3]) * row[1];
    return h->f[3] * row[2] * 0.5f;
}

/* MP10 shakes the remote. Here A and B in turn or one of them again and again, or the stick from side to side: the faster,
 * the harder he runs */
static f32 HeroShake(MG10HERO *h)
{
    f32 x, y;
    s32 hit = (Mg10HeroDown(h) & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0, side;

    Mg10HeroStick(h, &x, &y);
    side = x > 0.5f ? 1 : (x < -0.5f ? -1 : 0);
    if (side != 0 && side != h->n[2]) {
        h->n[2] = side;
        hit = 1;
    }
    h->n[0]++;
    if (hit) {
        h->n[1] = h->n[0] > 30 ? 20 : h->n[0];
        h->n[0] = 0;
    }
    side = h->n[0] > h->n[1] ? h->n[0] : h->n[1];
    if (side > 30 || side <= 0) {
        return 0.0f;
    }
    x = PRESS_FAST / side;
    return x > 1.0f ? 1.0f : x;
}

static void Sparks(MG10HERO *h, s32 num)
{
    static const GXColor yellow = { 255, 235, 90, 255 };
    GXColor col = yellow;
    HuVecF p, v;
    s32 i;

    for (i = 0; i < num; i++) {
        p = h->pos;
        p.x += 70.0f * (Mg10Rand() - 0.5f);
        p.y += 40.0f + 90.0f * Mg10Rand();
        p.z += 70.0f * (Mg10Rand() - 0.5f);
        v.x = 8.0f * (Mg10Rand() - 0.5f);
        v.y = 8.0f * (Mg10Rand() - 0.5f);
        v.z = 8.0f * (Mg10Rand() - 0.5f);
        Mg10FxEmit(g.sparkFx, &p, &v, 60.0f + 50.0f * Mg10Rand(), -2.0f, 12 + (frand() & 7), &col);
    }
}

static void HeroShock(MG10HERO *h, f32 a)
{
    HuVecF at = h->pos;

    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1004_SE_SHOCK);
    CharFXPlay(h->charNo, 0x123);
    omVibrate(h->no, 20, 6, 6);
    Sparks(h, 14);
    if (Mg10HeroHurt(h, DAMAGE)) {
        /* through the middle of the wheel and out of the front */
        h->to.x = 20.0f * MG10_M / 60.0f;
        h->to.y = 2.0f * (WHEEL_Y - h->pos.y) / 60.0f;
        h->to.z = -2.0f * h->pos.z / 60.0f;
        h->from.y = a * 0.6f;
        Mg10Se(M1004_SE_THROWN);
        Mg10HeroMot(h, H_THROWN, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    h->f[2] = a <= 0.0f ? KNOCK_FWD : -KNOCK_BACK;
    Mg10HeroMot(h, a <= 0.0f ? H_BEHIND : H_FRONT, -1, 1.0f);
    Mg10HeroState(h, ST_KNOCK);
}

static void HeroFree(MG10HERO *h)
{
    static const GXColor white = { 235, 235, 245, 150 };
    GXColor col = white;
    HuVecF at, vel;
    f32 want = 0.0f, v, a;

    if (g.play) {
        want = h->com ? HeroCom(h) : HeroShake(h);
        want = want > 1.0f ? 1.0f : want;
    }
    h->f[1] += (want - h->f[1]) / (want > h->f[1] ? 12.0f : 6.0f);
    v = h->f[1] * HERO_MAX;
    if (v < HERO_LEAST) {
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
    }
    else {
        h->f[0] += v;
        if (v < HERO_RUN) {
            Mg10HeroMot(h, H_WALK, -1, v / HERO_WALK);
        }
        else {
            Mg10HeroMot(h, H_RUN, -1, v / HERO_RUN);
            if (++h->n[3] % 5 == 0) {
                at = h->pos;
                at.y += 12.0f;
                vel.x = 1.0f - 2.0f * Mg10Rand();
                vel.y = 1.0f;
                vel.z = g.step * 0.5f;
                Mg10FxEmit(g.dust, &at, &vel, 34.0f, 1.0f, 18, &col);
            }
        }
    }
    a = WayAngle(h->f[0]);
    if (g.play && fabsf(a) > g.angle - HERO_WIDE) {
        HeroShock(h, a);
        if (h->state == ST_THROWN) {
            return;
        }
    }
    HeroPull(h);
}

static void HeroFrame(MG10HERO *h)
{
    f32 max;

    switch (h->state) {
        case ST_OPENING:
            if (mg10.count >= MG10_SEC(3.33333f)) {
                Mg10HeroMot(h, H_SURPRISE, H_IDLE1, 1.0f);
                CharFXPlay(h->charNo, 0x123);
                Mg10HeroState(h, ST_LOOK);
            }
            break;
        case ST_LOOK:
            if (g.step > 0.0f) {
                Mg10HeroMot(h, H_RUN, -1, 1.0f);
                Mg10HeroState(h, ST_CARRIED);
            }
            break;
        case ST_CARRIED: /* the wheel starts, they can only just follow */
            h->f[0] += WHEEL_MAX * 0.68f;
            Mg10HeroMot(h, H_RUN, -1, WHEEL_MAX * 0.68f / HERO_RUN);
            HeroPull(h);
            if (g.step <= 0.0f) {
                Mg10HeroState(h, ST_SLOW);
            }
            break;
        case ST_SLOW:
            max = WHEEL_MAX * (1.0f - powf(h->time / 30.0f, 1.3411f));
            h->f[0] += max;
            Mg10HeroMot(h, H_RUN, -1, max / HERO_RUN);
            HeroPull(h);
            if (h->time >= 30) {
                Mg10HeroMot(h, H_IDLE, -1, 1.0f);
                Mg10HeroState(h, ST_WAIT);
            }
            break;
        case ST_WAIT:
            HeroPull(h);
            if (g.play) {
                h->n[1] = 99;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_FREE:
            HeroFree(h);
            break;
        case ST_KNOCK: /* the blow gets weaker until the move is over; the wheel takes him along */
            max = Mg10HeroMotMax(h);
            h->f[0] += g.step + h->f[2] * (max > 1.0f ? Mg10Clamp(1.0f - h->motTime / max, 0.0f, 1.0f) : 0.0f);
            HeroPull(h);
            if (h->time < 24 && (h->time & 1)) {
                Sparks(h, 1);
            }
            if (Mg10HeroMotEnd(h) || h->time > 90) {
                h->f[1] = 0.0f;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_THROWN:
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
            h->to.y -= GRAVITY;
            h->yaw -= 3.0f;
            HeroTurn(h, h->from.y, h->yaw);
            if (h->time < 20) {
                Sparks(h, 1);
            }
            if (h->pos.x > 2000.0f) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            return;
        case ST_GONE:
            return;
        case ST_END: /* he turns to the camera */
            HeroPull(h);
            h->yaw = Mg10Turn(h->yaw, 90.0f, 8.0f);
            break;
    }
    HeroPlace(h);
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
/* for the app: time left and who plays him, the wheel's speed and the balls, where the heroes are (0-14 from left to
 * right, 15 = out) */
static void Info(void)
{
    s32 i, v[4];

    for (i = 0; i < 4; i++) {
        v[i] = mg10Hero[i].out ? 15 : (s32)(Mg10Clamp(WayAngle(mg10Hero[i].f[0]) / 15.0f, -7.0f, 7.0f) + 7.5f);
    }
    BowserModeLiveInfo(0, Mg10TimerSec() | (mg10Bk.com ? 32 : 0) | (g.play ? 64 : 0));
    BowserModeLiveInfo(1, (s32)(Mg10Clamp(g.step / WHEEL_MAX, 0.0f, 1.0f) * 15.0f + 0.5f) | ((s32)Mg10Clamp((g.angle - 71.0f) * 0.5f, 0.0f, 15.0f) << 4));
    BowserModeLiveInfo(2, v[0] | (v[1] << 4));
    BowserModeLiveInfo(3, v[2] | (v[3] << 4));
}

static void Frame(void)
{
    s32 i;

    if (mg10.step == MG10_STEP_PLAY && g.play) {
        BowserHand();
        BowserPlay();
    }
    WheelTurn();
    BallFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    CameraFollow();
    if (mg10.mode) {
        Info();
    }
}

static s16 HookCreate(HU3DMODELHOOK func, s16 layer)
{
    s16 mdl = Hu3DHookFuncCreate(func);

    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, layer);
        Hu3DModelCameraSet(mdl, HU3D_CAM0);
    }
    return mdl;
}

static void Setup(void)
{
    static HuVecF eye = { -350.0f, 5000.0f, -1449.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { -350.0f, -700.0f, -1450.0f };
    MG10HERO *h;
    s16 sky;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.angle = 100.0f;
    g.slow = 1.0f;
    g.brake = 1;
    g.rollSe = g.sparkSe = g.quietSe = -1;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    Hu3DShadowCreate(22.0f, 500.0f, 8000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Hu3DModelShadowMapSet(Mg10Model(M1004_DATA_STAGE));
    sky = Mg10Model(M1004_DATA_SKY);
    if (sky >= 0) {
        Hu3DModelScaleSet(sky, 0.55f, 0.55f, 0.55f); /* its corners are farther away than this camera sees */
    }
    g.wheel = Mg10Model(M1004_DATA_WHEEL);
    if (g.wheel >= 0) {
        Hu3DModelPosSet(g.wheel, 0.0f, WHEEL_Y, 0.0f);
    }
    g.front = Mg10Model(M1004_DATA_FRONT);
    for (i = 0; i < 4; i++) {
        g.ball[i] = i == 0 ? Mg10Model(M1004_DATA_BALL) : (g.ball[0] < 0 ? -1 : Hu3DModelLink(g.ball[0]));
        if (g.ball[i] >= 0) {
            Hu3DModelCameraSet(g.ball[i], HU3D_CAM0);
            Hu3DModelLayerSet(g.ball[i], 2);
        }
    }
    for (i = 0; i < 2; i++) {
        g.reflect[i] = Mg10Model(M1004_DATA_REFLECT);
        if (g.reflect[i] >= 0) {
            Hu3DModelPosSet(g.reflect[i], -400.0f, WHEEL_Y, 0.0f);
            Hu3DModelLayerSet(g.reflect[i], 1);
            Hu3DModelDispOff(g.reflect[i]);
        }
    }
    HookCreate(ShadowDraw, 1);
    HookCreate(FlashDraw, 3);
    Mg10CamFile(M1004_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.glow = Hu3DParticleCreate(Mg10Anim(M1004_DATA_GLOW), 7);
    if (g.glow >= 0) {
        g.glowPar = Hu3DData[g.glow].hookData;
        for (i = 0; i < 7; i++) {
            g.glowPar->data[i].scale = 0.0f;
        }
        Hu3DParticleBlendModeSet(g.glow, HU3D_PARTICLE_BLEND_ADDCOL);
        Hu3DModelLayerSet(g.glow, 3);
        Hu3DModelCameraSet(g.glow, HU3D_CAM0);
    }
    g.sparkFx = Mg10FxCreate(Mg10Anim(M1004_DATA_SPARK), 0, 80, 1);
    g.dust = Mg10FxCreate(Mg10Anim(M1004_DATA_DUST), 0, 60, 0);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = (1.5f - i) * 200.0f;
        h->yaw = 180.0f;
        Hu3DMotionTimeSet(h->mdl, 60.0f * Mg10Rand());
        Mg10HeroState(h, ST_OPENING);
        HeroPlace(h);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 1.3f);
    mg10Bk.pos.x = -350.0f;
    mg10Bk.pos.y = -670.0f;
    mg10Bk.pos.z = -1450.0f;
    mg10Bk.rot.y = 40.0f;
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
}

static void Until(f32 sec)
{
    while (mg10.count < MG10_SEC(sec)) {
        if (g.front >= 0 && mg10.count >= 140) { /* the wheel's front opens for the camera */
            Hu3DModelTPLvlSet(g.front, Mg10Clamp(1.0f - (mg10.count - 140) / 30.0f, 0.0f, 1.0f));
            if (mg10.count >= 170) {
                Hu3DModelDispOff(g.front);
                g.front = -1;
            }
        }
        HuPrcVSleep();
    }
}

static void Opening(void)
{
    s32 i;

    g.quietSe = Mg10Se(M1004_SE_QUIET);
    Mg10CamPlay(0, 0);
    Until(0.33333f);
    Mg10BowserMot(MP10BK_LAUGH01, MP10BK_IDLE00, 10, 0);
    Until(3.33333f);
    Mg10BowserMot(MP10BK_ROLL_IDLE00, -1, 48, 1);
    g.spark = 1;
    g.sparkSe = Mg10Se(M1004_SE_SPARK);
    for (i = 0; i < 2; i++) {
        if (g.reflect[i] >= 0) {
            Hu3DModelDispOn(g.reflect[i]);
        }
    }
    g.follow = 1;
    Until(4.33333f);
    Mg10BowserMot(MP10BK_ROLL_OP00, MP10BK_ROLL_IDLE00, 10, 0);
    for (i = 0; i < 29; i++) {
        HuPrcVSleep();
    }
    g.brake = 0; /* it runs on at full speed for one turn */
    g.slow = 0.0f;
    WheelPush(1.0f);
    HandSound(1.0f);
    Mg10Quake(36, 40.0f);
    Mg10RumbleAll(20);
    while (g.way < ROUND) {
        HuPrcVSleep();
    }
    BowserStop();
    WheelPush(0.0f);
    HandSound(1.0f);
    Mg10Quake(36, 32.0f);
    for (i = 0; i < MG10_SEC(1.2f); i++) {
        HuPrcVSleep();
    }
    g.brake = 1;
    g.slow = 1.0f;
    Mg10BowserMot(MP10BK_ROLL_STOP00C, MP10BK_ROLL_IDLE00, 6, 0);
}

static void Play(void)
{
    g.brake = 0;
    g.lost = LIVE_LOST;
    g.play = 1;
    Mg10TimerSet(SECONDS);
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
    g.brake = 1;
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i, t, alive = Mg10HeroAlive();

    if (alive == 0) {
        Mg10BowserMot(MP10BK_LAUGH01, MP10BK_IDLE00, 10, 0);
    }
    else {
        Mg10BowserMot(MP10BK_CHAGRINED00, MP10BK_IDLE00, 10, 0);
    }
    for (t = 0; t < 45; t++) { /* the wheel stops, the heroes come to the bottom */
        HuPrcVSleep();
    }
    Mg10SeStop(g.rollSe);
    g.rollSe = -1;
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
}

static const MG10DEF def = { 4, MP10MUS_K_002, M1004_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
