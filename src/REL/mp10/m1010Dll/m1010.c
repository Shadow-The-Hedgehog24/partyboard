/* Clawful Climb (mg0k10 of Mario Party 10): the heroes climb the net of an endless tower, A and B in turn, and Bowser climbs
 * after them. Five presses of the button for his next hand, and it smashes the part of the net above him. Ten seconds.
 * Numbers are those of MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1010_data.h"
#define Sleep Mp10Sleep

#define DAMAGE 3
#define PLAY_TIME 10
#define PART 500.0f                /* the tower is built of parts, 5 m high each */
#define PARTS 12                   /* so many of them are there at once, an even number: two kinds in turn */
#define PART_MAX 48
#define TORN_TIME 30               /* so long a smashed part hits heroes */
#define NET_Z 500.0f
#define START_Y 2250.0f
#define STEP_TIME 3
#define STEP_HIGH 30.0f
#define FLY_TIME 60
#define FLY_HIGH 1350.0f
#define PRESSES 5
#define CLIMB_UP 10
#define CLIMB_BURST 12
#define CLIMB_TIME 20
#define HAND_HIGH 1890.0f          /* 2.7 m, he is 7 times as big */
#define GRAVITY (4900.0f / 3600.0f)
#define BRIDGE_Y (-487.0f)
#define FAR_SCALE 0.45f            /* the sky is pulled in towards the camera: MP10 sees farther than we do */
#define ROAR 330                   /* frame of the opening he roars in */
#define BITS 12
#define RAD 0.01745329f

enum { H_RUN, H_JUMP, H_FALL, H_LAND, H_LADDER, H_NET, H_LEFT, H_LEFT_L, H_RIGHT, H_RIGHT_L, H_WRIGGLE, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_JUMP00A, 4, 4, 0 },
    { MP10MOT_JUMP00B, 4, 6, 1 },
    { MP10MOT_JUMP00C, 0, 3, 0 },
    { MP10MOT_LADDER_UP00, MG10_WALL_CLIMB, 6, 1 },
    { MP10MOT_NET_IDLE00, MG10_WALL_HANG, 10, 1 },
    { MP10MOT_NET_L_UP00A, 0, 3, 0 },
    { MP10MOT_NET_L_UP00B, 0, 3, 1 },
    { MP10MOT_NET_R_UP00A, 0, 3, 0 },
    { MP10MOT_NET_R_UP00B, 0, 3, 1 },
    { MP10MOT_WRIGGLE01, 4, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_WALK00, MP10BK_TOW_WHOOP00, MP10BK_TOW_CLING00, MP10BK_TOW_CLIMB00A, MP10BK_TOW_CLIMB00B, MP10BK_TOW_CLIMB01A,
    MP10BK_TOW_CLIMB01B };
static const s16 cues[] = M1010_CUES;

/* the sounds in the moves at the tower: move, frame, sound */
static const s16 towerCue[][3] = {
    { MP10BK_TOW_WHOOP00, 64, M1010_SE_B_V_WHOOP1 }, { MP10BK_TOW_CLING00, 18, M1010_SE_CLING1 }, { MP10BK_TOW_CLING00, 18, M1010_SE_CLING_V },
    { MP10BK_TOW_CLING00, 51, M1010_SE_CLING2 }, { MP10BK_TOW_CLIMB00A, 3, M1010_SE_CLIMB_V }, { MP10BK_TOW_CLIMB00A, 8, M1010_SE_CLIMB },
    { MP10BK_TOW_CLIMB01A, 3, M1010_SE_CLIMB_V }, { MP10BK_TOW_CLIMB01A, 8, M1010_SE_CLIMB },
};

/* lightning: frame, place in metres. Guess: it starts again every 480 frames */
#define BOLT_ROUND 480
static const f32 bolt[][4] = {
    { 33.0f, 69.9f, 35.7f, -156.4f }, { 49.0f, 159.1f, 49.7f, -177.1f }, { 55.0f, -109.9f, 21.1f, -313.8f }, { 121.0f, -90.0f, 72.0f, -196.2f },
    { 133.0f, -157.1f, 33.5f, -74.0f }, { 230.0f, 77.7f, 22.7f, -71.0f }, { 240.0f, -95.2f, 33.0f, -78.3f }, { 260.0f, 159.1f, 46.0f, -175.8f },
    { 319.0f, -95.2f, 33.0f, -160.9f }, { 350.0f, 68.6f, 33.0f, -157.4f }, { 383.0f, -156.6f, 28.3f, -75.2f }, { 404.0f, 79.1f, 18.5f, -73.8f }, { 451.0f, -89.0f, 33.5f, -74.0f },
};

enum { ST_RUN, ST_JUMP1, ST_STAND, ST_JUMP2, ST_LADDER, ST_HANG, ST_PANIC, ST_NET, ST_FLY, ST_FALL, ST_GONE };

/* what a hero keeps: n[0] steps he still has to climb, n[1] the button of his last step (1 = A, 2 = B, 0 = either comes next),
 * n[2] frames left of this step, n[3] his hand; from = where a jump, flight or fall began; wait = frames until a computer presses */

typedef struct {
    s16 mdl;
    s16 on;
    HuVecF pos;
    HuVecF vel;
    HuVecF rot;
    HuVecF spin;
} BIT;

static struct {
    s16 wall[PARTS];
    s16 torn[PARTS];
    u8 broken[PART_MAX];
    s16 active;                    /* the part that is being smashed, -1 none */
    s32 activeTime;
    s16 sky[3];
    s16 side[2];
    s32 shake;                     /* the towers beside tremble */
    BIT bit[BITS];
    s32 roar;                      /* frames since he began to roar, -1 = not yet */
    s16 play;
    s16 follow;                    /* the camera of the game */
    s32 playTime;
    HuVecF look;
    HuVecF eye;
    f32 dist;
    f32 turn;
    s16 hand;                      /* the hand he smashes with next, 0 = right */
    s16 left;                      /* presses until then */
    s32 climb;                     /* frames he climbs, 0 = he waits for the presses */
    s32 comTime;
    s32 tapCount;
    s16 cueMove;
    f32 cueTime;
    s16 glow;
    HU3DPARTICLE *glowPar;
    s32 burst;
    s16 boltMdl[2];
    s32 boltTime[2];
    HuVecF boltPos[2];
    s16 keys;
    MG10FX *fire;
    MG10FX *smoke;
    MG10FX *spark;
    MG10FX *wave;
} g;

static f32 Between(f32 a, f32 b)
{
    return a + (b - a) * Mg10Rand();
}

static void Sleep(s32 frames)
{
    while (frames-- > 0) {
        HuPrcVSleep();
    }
}

/* ---- the tower ----------------------------------------------------------------------------------------------- */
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

/* twelve parts around the picture: those that sink out of it are used again at the top */
static void TowerFrame(void)
{
    s32 first = (s32)floorf(g.look.y / PART) - 6, i, n;

    first = first < 0 ? 0 : first;
    for (i = 0; i < PARTS; i++) {
        n = first + (i - first % PARTS + PARTS) % PARTS;
        ModelShow(g.wall[i], n < PART_MAX && !g.broken[n]);
        ModelShow(g.torn[i], n < PART_MAX && g.broken[n]);
        if (g.wall[i] >= 0) {
            Hu3DModelPosSet(g.wall[i], 0.0f, n * PART, 0.0f);
        }
        if (g.torn[i] >= 0) {
            Hu3DModelPosSet(g.torn[i], 0.0f, n * PART, 0.0f);
        }
    }
    if (g.activeTime > 0 && --g.activeTime == 0) {
        g.active = -1;
    }
}

static void Smash(void)
{
    static const GXColor white = { 235, 235, 240, 220 };
    GXColor col = white;
    f32 y = mg10Bk.pos.y + HAND_HIGH;
    HuVecF p, v;
    BIT *b;
    s32 i;

    g.active = (s32)floorf(y / PART);
    g.activeTime = TORN_TIME;
    if (g.active >= 0 && g.active < PART_MAX) {
        g.broken[g.active] = 1;
    }
    g.shake = 18;
    Mg10Quake(18, 50.0f);
    Mg10RumbleAll(12);
    for (i = 0; i < BITS; i++) { /* stones: how they fly is a guess */
        b = &g.bit[i];
        b->on = 1;
        b->pos.x = Between(-600.0f, 600.0f);
        b->pos.y = y + Between(-200.0f, 200.0f);
        b->pos.z = NET_Z + 60.0f;
        b->vel.x = b->pos.x * 0.022f + Between(-4.0f, 4.0f);
        b->vel.y = Between(4.0f, 22.0f);
        b->vel.z = Between(5.0f, 17.0f);
        b->spin.x = Between(-8.0f, 8.0f);
        b->spin.y = Between(-8.0f, 8.0f);
        b->spin.z = Between(-8.0f, 8.0f);
        ModelShow(b->mdl, 1);
    }
    for (i = 0; i < 22; i++) {
        p.x = Between(-700.0f, 700.0f);
        p.y = y + Between(-150.0f, 150.0f);
        p.z = NET_Z + Between(20.0f, 120.0f);
        v.x = p.x * 0.012f;
        v.y = Between(-2.0f, 6.0f);
        v.z = Between(2.0f, 9.0f);
        Mg10FxEmit(g.smoke, &p, &v, Between(90.0f, 170.0f), 3.0f, 26 + (frand() & 15), &col);
    }
}

static void BitsFrame(void)
{
    BIT *b;
    s32 i;

    for (i = 0; i < BITS; i++) {
        b = &g.bit[i];
        if (!b->on) {
            continue;
        }
        b->vel.y -= GRAVITY;
        VECAdd(&b->pos, &b->vel, &b->pos);
        VECAdd(&b->rot, &b->spin, &b->rot);
        if (b->pos.y < g.look.y - 2500.0f) {
            b->on = 0;
            ModelShow(b->mdl, 0);
        }
        else if (b->mdl >= 0) {
            Hu3DModelPosSetV(b->mdl, &b->pos);
            Hu3DModelRotSetV(b->mdl, &b->rot);
        }
    }
}

/* ---- the camera and what is far away ------------------------------------------------------------------------- */
static void CameraFrame(s32 now)
{
    f32 k = 1.0f - 2.0f * Mg10Clamp(g.playTime / (PLAY_TIME * 60.0f), 0.0f, 1.0f);
    f32 hi = mg10Bk.pos.y + 1750.0f, lo = hi, y, d, a;
    HuVecF to;
    MG10HERO *h;
    s32 i;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->state == ST_GONE) {
            continue;
        }
        y = h->state == ST_FLY ? h->from.y + FLY_HIGH : (h->state == ST_FALL ? h->from.y + 600.0f : h->pos.y);
        hi = y > hi ? y : hi;
        lo = y < lo ? y : lo;
    }
    to.x = -400.0f * k;
    to.y = (hi + lo) * 0.5f + 300.0f;
    to.z = 950.0f;
    d = Mg10Clamp(1.95f * (hi - lo) + 600.0f, 900.0f, 2500.0f);
    a = -40.0f * k;
    if (now) {
        g.look = to;
        g.dist = d;
        g.turn = a;
    }
    g.look.x += (to.x - g.look.x) * 0.04f;
    g.look.y += (to.y - g.look.y) * 0.04f;
    g.look.z += (to.z - g.look.z) * 0.04f;
    g.dist += (d - g.dist) * (d > g.dist ? 0.04f : 0.008f);
    g.turn += (a - g.turn) * 0.1f;
    g.eye.x = g.look.x + g.dist * 0.857167f * sinf(g.turn * RAD); /* 31 degrees from above */
    g.eye.y = g.look.y + g.dist * 0.515038f;
    g.eye.z = g.look.z + g.dist * 0.857167f * cosf(g.turn * RAD);
    mg10CamAdd = g.eye; /* move 2 of the file stands in the middle and looks 1 m along -z */
    mg10CamTurn.x = g.look.x - g.eye.x;
    mg10CamTurn.y = g.look.y - g.eye.y;
    mg10CamTurn.z = g.look.z - g.eye.z + 100.0f;
}

static void SkyFrame(void)
{
    HU3DPARTICLEDATA *d;
    f32 a = 1.0f - FAR_SCALE, x = 0.0f;
    s32 i, t = mg10.count % BOLT_ROUND;

    for (i = 0; i < 3; i++) {
        if (g.sky[i] >= 0) {
            Hu3DModelPosSet(g.sky[i], g.eye.x * a, g.eye.y * a, g.eye.z * a);
        }
    }
    for (i = 0; i < (s32)(sizeof(bolt) / sizeof(bolt[0])); i++) {
        if ((s32)bolt[i][0] == t) {
            g.boltTime[i & 1] = 20;
            g.boltPos[i & 1].x = bolt[i][1] * MG10_M;
            g.boltPos[i & 1].y = bolt[i][2] * MG10_M;
            g.boltPos[i & 1].z = bolt[i][3] * MG10_M;
            if (i % 3 == 0) { /* every third one is heard */
                Mg10Se(M1010_SE_THUNDER);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (g.boltMdl[i] < 0) {
            continue;
        }
        d = &((HU3DPARTICLE *)Hu3DData[g.boltMdl[i]].hookData)->data[0];
        d->scale = 0.0f;
        if (g.boltTime[i] > 0) {
            g.boltTime[i]--;
            d->pos.x = g.eye.x * a + g.boltPos[i].x * FAR_SCALE;
            d->pos.y = g.eye.y * a + g.boltPos[i].y * FAR_SCALE;
            d->pos.z = g.eye.z * a + g.boltPos[i].z * FAR_SCALE;
            d->scale = 6000.0f * FAR_SCALE; /* guess */
            d->zRot = 0.0f;
            d->color.r = 200;
            d->color.g = 225;
            d->color.b = 255;
            d->color.a = (g.boltTime[i] & 4) ? 60 : 12 * g.boltTime[i];
            d->cameraBit = HU3D_CAM0;
        }
    }
    if (g.shake > 0) {
        g.shake--;
        x = (g.shake & 2) ? 20.0f : -20.0f;
        x = g.shake == 0 ? 0.0f : x;
    }
    for (i = 0; i < 2; i++) {
        if (g.side[i] >= 0) {
            Hu3DModelPosSet(g.side[i], (i ? -5000.0f : 5000.0f) + x, 2000.0f, -3000.0f);
        }
    }
}

/* torches on both sides of the tower, every 20 m */
static void Torch(f32 x, f32 y, f32 z)
{
    GXColor col;
    HuVecF p, v;

    if (fabsf(y - g.look.y) > 2200.0f) {
        return;
    }
    p.x = x + Between(-14.0f, 14.0f);
    p.y = y + Between(0.0f, 20.0f);
    p.z = z + Between(-14.0f, 14.0f);
    v.x = v.z = 0.0f;
    v.y = Between(2.0f, 5.0f);
    col.r = 255;
    col.g = 120 + (frand() & 63);
    col.b = 40;
    col.a = 220;
    Mg10FxEmit(g.fire, &p, &v, Between(60.0f, 90.0f) + 2.0f * g.shake, -2.0f, 18, &col);
}

static void TorchFrame(void)
{
    s32 i, k = (s32)floorf((g.look.y - 2250.0f) / 2000.0f);
    f32 s;

    if (mg10.count & 3) {
        return;
    }
    for (i = -1; i <= 1; i += 2) {
        s = i;
        Torch(1400.0f * s, -120.0f, 1000.0f);
        if (k >= 0) {
            Torch(1160.0f * s, 2250.0f + 2000.0f * k, 0.0f);
        }
        Torch(1160.0f * s, 2250.0f + 2000.0f * (k + 1), 0.0f);
    }
}

/* ---- Bowser -------------------------------------------------------------------------------------------------- */
static void TowerCues(void)
{
    s32 i;
    f32 t = Mg10BowserFrame();

    if (g.cueMove != mg10Bk.now || t < g.cueTime) {
        g.cueMove = mg10Bk.now;
        g.cueTime = -1.0f;
    }
    for (i = 0; i < (s32)(sizeof(towerCue) / sizeof(towerCue[0])); i++) {
        if (towerCue[i][0] == g.cueMove && g.cueTime < towerCue[i][1] && t >= towerCue[i][1]) {
            Mg10Se(towerCue[i][2]);
        }
    }
    g.cueTime = t;
}

static void HandPos(HuVecF *p)
{
    Mtx m;

    if (mg10Bk.mdl < 0) {
        p->x = g.hand ? -250.0f : 250.0f;
        p->y = mg10Bk.pos.y + 1400.0f;
        p->z = 700.0f;
        return;
    }
    Hu3DModelObjMtxGet(mg10Bk.mdl, g.hand ? "itemhook_L" : "itemhook_R", m);
    p->x = m[0][3];
    p->y = m[1][3];
    p->z = m[2][3];
}

static void Press(void)
{
    static const s16 aura[PRESSES - 1] = { M1010_SE_AURA1, M1010_SE_AURA2, M1010_SE_AURA3, M1010_SE_AURA4 };
    GXColor gold = { 255, 200, 80, 255 };
    HuVecF p, v;
    s32 i;

    if (g.climb > 0 || g.left <= 0) {
        return;
    }
    g.left--;
    HandPos(&p);
    for (i = 0; i < 6; i++) {
        v.x = Between(-14.0f, 14.0f);
        v.y = Between(-6.0f, 18.0f);
        v.z = Between(0.0f, 12.0f);
        Mg10FxEmit(g.spark, &p, &v, 50.0f, -2.0f, 18, &gold);
    }
    if (g.left > 0) {
        Mg10Se(aura[PRESSES - 1 - g.left]);
        return;
    }
    g.climb = 1;
    Mg10BowserMot(g.hand ? MP10BK_TOW_CLIMB00A : MP10BK_TOW_CLIMB01A, g.hand ? MP10BK_TOW_CLIMB00B : MP10BK_TOW_CLIMB01B, 6, 0);
}

static void ComWait(void)
{
    static const s8 wait[5][2] = { { 14, 16 }, { 12, 14 }, { 10, 12 }, { 8, 10 }, { 6, 8 } };
    const s8 *w = wait[Mg10BowserLevel()];

    g.comTime = w[0] + (s32)(Mg10Rand() * (w[1] - w[0] + 1));
}

/* his player: the button of the hand that comes next, again and again. The app counts its taps, so none is lost on the way */
static void BowserPlay(void)
{
    s32 n, count = mg10Bk.tap[0] < 0 ? -1 : mg10Bk.tap[0] / 2;

    if (mg10Bk.com) {
        if (g.climb == 0 && --g.comTime <= 0) {
            ComWait();
            Press();
        }
    }
    else {
        if (mg10Bk.down & (g.hand ? PAD_TRIGGER_L | PAD_BUTTON_LEFT : PAD_TRIGGER_R | PAD_BUTTON_RIGHT)) {
            Press();
        }
        if (mg10Bk.tapNew[0] && count >= 0 && mg10Bk.tap[0] % 2 == g.hand) {
            n = g.tapCount < 0 ? 1 : (count - g.tapCount + 125) % 125;
            for (n = n > 10 ? 1 : n; n > 0; n--) {
                Press();
            }
        }
    }
    g.tapCount = count;
}

static void BowserFrame(void)
{
    static const GXColor hot = { 255, 170, 60, 255 };
    GXColor col = hot;
    HU3DPARTICLEDATA *d;
    HuVecF p, v;
    s32 i;

    if (g.climb > 0) {
        if (g.climb <= CLIMB_UP) {
            mg10Bk.pos.y += PART / CLIMB_UP;
        }
        if (g.climb == CLIMB_UP) {
            Smash();
        }
        if (g.climb == CLIMB_BURST) {
            HandPos(&p);
            for (i = 0; i < 14; i++) {
                v.x = Between(-22.0f, 22.0f);
                v.y = Between(-10.0f, 22.0f);
                v.z = Between(4.0f, 16.0f);
                Mg10FxEmit(g.spark, &p, &v, 80.0f, -2.5f, 22, &col);
            }
            g.burst = 14;
        }
        if (++g.climb > CLIMB_TIME) {
            g.climb = 0;
            g.hand ^= 1;
            g.left = PRESSES;
            ComWait();
        }
    }
    if (g.glowPar == NULL) {
        return;
    }
    d = &g.glowPar->data[0]; /* his hand glows more with every press */
    d->scale = 0.0f;
    if (g.left < PRESSES && g.follow) {
        HandPos(&d->pos);
        d->scale = 180.0f + 70.0f * (PRESSES - g.left) + 25.0f * g.burst;
        d->color.r = 255;
        d->color.g = 190;
        d->color.b = 70;
        d->color.a = g.climb > CLIMB_BURST ? 12 * g.burst : 90 + 30 * (PRESSES - g.left);
        d->cameraBit = HU3D_CAM0;
    }
    if (g.burst > 0) {
        g.burst--;
    }
}

/* the roar: rings run from his mouth to the camera. MP10 bends the picture with them, here they are light (a guess) */
static void RoarFrame(void)
{
    GXColor col = { 190, 210, 255, 150 };
    HuVecF p, v;

    if (g.roar < 0) {
        return;
    }
    g.roar++;
    if (g.roar >= 64 && g.roar < 144 && g.roar % 12 == 4) {
        p.x = 0.0f;
        p.y = 750.0f;
        p.z = 2250.0f;
        v.x = 0.0f;
        v.y = 26.0f;
        v.z = -14.0f;
        Mg10FxEmit(g.wave, &p, &v, 200.0f, 45.0f, 40, &col);
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void Hang(MG10HERO *h)
{
    Mg10HeroMot(h, H_NET, -1, Mg10HeroHangs(h) ? 1.0f : 0.0f);
}

static void Jump(MG10HERO *h, s32 state, f32 y, f32 z)
{
    h->from = h->pos;
    h->to.x = h->pos.x;
    h->to.y = y;
    h->to.z = z;
    Mg10HeroMot(h, H_JUMP, H_FALL, 1.6f);
    Mg10HeroState(h, state);
}

static s32 JumpFrame(MG10HERO *h, s32 time, f32 high)
{
    f32 t = (f32)h->time / time;

    h->pos.y = h->from.y + (h->to.y - h->from.y) * t + Mg10Arc(t, high);
    h->pos.z = h->from.z + (h->to.z - h->from.z) * t;
    if (h->time < time) {
        return 0;
    }
    h->pos = h->to;
    return 1;
}

static void Hit(MG10HERO *h)
{
    HuVecF at = h->pos;
    s32 n = h->hearts < DAMAGE ? h->hearts : DAMAGE;

    at.y += 180.0f;
    Mg10Popup(&at, h->no, -n);
    Mg10Se(M1010_SE_HEART);
    Mg10Se(M1010_SE_HIT);
    omVibrate(h->no, 20, 6, 6);
    h->from = h->pos;
    h->n[0] = h->n[1] = h->n[2] = 0;
    Mg10HeroMot(h, H_WRIGGLE, -1, 1.0f);
    if (Mg10HeroHurt(h, n)) {
        CharFXPlay(h->charNo, 0x121);
        Mg10Se(M1010_SE_FALL);
        Mg10HeroState(h, ST_FALL);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    Mg10HeroState(h, ST_FLY);
}

static void Keys(MG10HERO *h)
{
    static const s8 wait[5][2] = { { 10, 12 }, { 8, 10 }, { 6, 8 }, { 4, 6 }, { 3, 5 } };
    const s8 *w = wait[Mg10HeroLevel(h)];
    u16 down;

    if (h->com) {
        if (--h->wait <= 0) {
            h->wait = w[0] + (s32)(Mg10Rand() * (w[1] - w[0] + 1));
            h->n[0]++;
        }
        return;
    }
    down = Mg10HeroDown(h);
    if ((down & PAD_BUTTON_A) && h->n[1] != 1) {
        h->n[1] = 1;
        h->n[0]++;
    }
    else if ((down & PAD_BUTTON_B) && h->n[1] != 2) {
        h->n[1] = 2;
        h->n[0]++;
    }
}

static void HeroFrame(MG10HERO *h)
{
    f32 t;
    s32 part, top;

    switch (h->state) {
        case ST_RUN:
            h->pos.z -= 10.0f;
            if (h->pos.z <= 750.0f) {
                Jump(h, ST_JUMP1, -199.0f, 600.0f);
            }
            break;
        case ST_JUMP1:
            if (JumpFrame(h, 30, 200.0f)) {
                CharFXPlay(h->charNo, 0x10A);
                Mg10HeroMot(h, H_LAND, -1, 1.5f);
                Mg10HeroState(h, ST_STAND);
            }
            break;
        case ST_STAND:
            if (h->time >= 10) {
                Jump(h, ST_JUMP2, 100.0f, NET_Z);
            }
            break;
        case ST_JUMP2:
            if (JumpFrame(h, 15, 100.0f)) {
                Mg10Se(M1010_SE_CATCH);
                Mg10HeroMot(h, H_LADDER, -1, 1.5f);
                Mg10HeroState(h, ST_LADDER);
            }
            break;
        case ST_LADDER:
            h->pos.y += 10.08f;
            if (h->time % 12 == h->no * 3) {
                Mg10Se(M1010_SE_STEP);
            }
            if (g.roar > 20) {
                Hang(h);
                Mg10HeroState(h, ST_HANG);
            }
            break;
        case ST_HANG:
            if (g.roar >= 96) { /* he comes! */
                h->from = h->pos;
                CharFXPlay(h->charNo, 0x123);
                Mg10HeroMot(h, H_LADDER, -1, 2.0f);
                Mg10HeroState(h, ST_PANIC);
            }
            break;
        case ST_PANIC:
            t = Mg10Clamp(h->time / 70.0f, 0.0f, 1.0f);
            h->pos.y = h->from.y + (START_Y - h->from.y) * t;
            if (h->time % 8 == h->no * 2) {
                Mg10Se(M1010_SE_STEP);
            }
            if (t >= 1.0f) {
                Hang(h);
                Mg10HeroState(h, ST_NET);
            }
            break;
        case ST_NET:
            if (g.play) {
                Keys(h);
                if (h->n[2] == 0 && h->n[0] > 0) {
                    h->n[0]--;
                    h->n[2] = STEP_TIME;
                    h->n[3] ^= 1;
                    if (h->guest) { /* he has one move for both hands: it runs as long as presses come */
                        Mg10HeroMot(h, H_LADDER, -1, 2.5f);
                    }
                    else {
                        Mg10HeroMot(h, h->n[3] ? H_LEFT : H_RIGHT, h->n[3] ? H_LEFT_L : H_RIGHT_L, 1.0f);
                    }
                    h->time = 0;
                    Mg10Se(M1010_SE_STEP);
                }
            }
            if (h->n[2] > 0) {
                h->n[2]--;
                h->pos.y += STEP_HIGH / STEP_TIME;
            }
            else if (h->guest && h->time > 14) {
                Hang(h);
            }
            part = (s32)floorf(h->pos.y / PART);
            top = (s32)floorf((h->pos.y + 150.0f) / PART);
            if (g.activeTime > 0 && (part == g.active || top == g.active)) {
                Hit(h);
            }
            break;
        case ST_FLY:
            t = (f32)h->time / FLY_TIME;
            h->pos.y = h->from.y + FLY_HIGH * t;
            h->pos.z = NET_Z + 700.0f * sinf(180.0f * RAD * t);
            if (h->time >= FLY_TIME) {
                h->pos.z = NET_Z;
                Mg10Se(M1010_SE_CATCH);
                Hang(h);
                Mg10HeroState(h, ST_NET);
            }
            break;
        case ST_FALL:
            t = 2.0f * h->time / 60.0f;
            h->pos.y = h->from.y + MG10_M * (13.244f * t - 4.9f * t * t); /* 15 m/s, 62 degrees up */
            h->pos.z = h->from.z + MG10_M * 7.042f * t;
            if (h->pos.y < g.look.y - 2500.0f || h->time > 240) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            break;
    }
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
/* the two buttons of a Bowser with a controller, down at the sides */
static void KeysFrame(void)
{
    s32 i, on = g.play && !mg10Bk.com;

    if (g.keys < 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (on) {
            HuSprAttrReset(g.keys, i, HUSPR_ATTR_DISPOFF);
            HuSprBankSet(g.keys, i, i * 6 + ((i == 0) == (g.hand != 0) ? g.left : 0));
        }
        else {
            HuSprAttrSet(g.keys, i, HUSPR_ATTR_DISPOFF);
        }
    }
}

/* for the app: seconds, who plays him, his next hand; presses left, can he press, who is still in; how many metres every hero
 * is above the part he smashes next (15 = out) */
static void Info(void)
{
    f32 base = floorf((mg10Bk.pos.y + (g.climb > 0 && g.climb <= CLIMB_UP ? 0.0f : PART) + HAND_HIGH) / PART) * PART;
    s32 v[4], i;

    for (i = 0; i < 4; i++) {
        v[i] = mg10Hero[i].out ? 15 : (s32)Mg10Clamp((mg10Hero[i].pos.y - base) / MG10_M, 0.0f, 14.0f);
    }
    BowserModeLiveInfo(0, Mg10TimerSec() | (mg10Bk.com ? 64 : 0) | (g.hand << 7));
    BowserModeLiveInfo(1, g.left | (g.play && g.climb == 0 ? 8 : 0) | (Mg10HeroMask() << 4));
    BowserModeLiveInfo(2, v[0] | (v[1] << 4));
    BowserModeLiveInfo(3, v[2] | (v[3] << 4));
}

static void Frame(void)
{
    s32 i;

    if (g.play) {
        g.playTime++;
        BowserPlay();
    }
    BowserFrame();
    TowerCues();
    RoarFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    if (g.follow) {
        CameraFrame(0);
    }
    TowerFrame();
    BitsFrame();
    SkyFrame();
    TorchFrame();
    KeysFrame();
    if (mg10.mode) {
        Info();
    }
}

static s16 Again(s16 mdl)
{
    s16 no = mdl < 0 ? -1 : Hu3DModelLink(mdl);

    if (no >= 0) {
        Hu3DModelCameraSet(no, HU3D_CAM0);
    }
    return no;
}

static void Setup(void)
{
    static const f32 x[4] = { -300.0f, -100.0f, 100.0f, 300.0f };
    ANIMDATA *anim;
    MG10HERO *h;
    s16 bit[3], spr;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.active = -1;
    g.roar = -1;
    g.cueMove = -1;
    g.tapCount = -1;
    g.left = PRESSES;
    g.keys = -1;
    g.look.y = 1500.0f; /* the tower's parts for the opening */
    g.eye.y = 3450.0f;
    g.eye.z = 840.0f;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    g.sky[0] = Mg10Model(M1010_DATA_SKY);
    g.sky[1] = Mg10Model(M1010_DATA_MOON);
    g.sky[2] = Mg10Model(M1010_DATA_FAR);
    for (i = 0; i < 3; i++) {
        if (g.sky[i] >= 0) {
            Hu3DModelScaleSet(g.sky[i], FAR_SCALE, FAR_SCALE, FAR_SCALE);
            Hu3DModelLayerSet(g.sky[i], 0);
        }
    }
    anim = Mg10Anim(M1010_DATA_BOLT);
    for (i = 0; i < 2; i++) {
        g.boltMdl[i] = anim == NULL ? -1 : Hu3DParticleCreate(anim, 1);
        if (g.boltMdl[i] >= 0) {
            ((HU3DPARTICLE *)Hu3DData[g.boltMdl[i]].hookData)->data[0].scale = 0.0f;
            Hu3DParticleAnimModeSet(g.boltMdl[i], i);
            Hu3DParticleBlendModeSet(g.boltMdl[i], HU3D_PARTICLE_BLEND_ADDCOL);
            Hu3DModelLayerSet(g.boltMdl[i], 1);
            Hu3DModelCameraSet(g.boltMdl[i], HU3D_CAM0);
        }
    }
    Mg10Model(M1010_DATA_NEAR);
    g.side[0] = Mg10Model(M1010_DATA_SIDE);
    g.side[1] = Again(g.side[0]);
    for (i = 0; i < PARTS; i++) {
        g.wall[i] = i < 2 ? Mg10Model(i ? M1010_DATA_WALL1 : M1010_DATA_WALL0) : Again(g.wall[i & 1]);
        g.torn[i] = i < 2 ? Mg10Model(i ? M1010_DATA_TORN1 : M1010_DATA_TORN0) : Again(g.torn[i & 1]);
    }
    for (i = 0; i < 3; i++) {
        bit[i] = Mg10Model(M1010_DATA_BIT0 + i);
    }
    for (i = 0; i < BITS; i++) {
        g.bit[i].mdl = i < 3 ? bit[i] : Again(bit[i % 3]);
        ModelShow(g.bit[i].mdl, 0);
    }
    Mg10CamFile(M1010_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.glow = Hu3DParticleCreate(Mg10Anim(M1010_DATA_GLOW), 1);
    if (g.glow >= 0) {
        g.glowPar = Hu3DData[g.glow].hookData;
        g.glowPar->data[0].scale = 0.0f;
        Hu3DParticleBlendModeSet(g.glow, HU3D_PARTICLE_BLEND_ADDCOL);
        Hu3DModelLayerSet(g.glow, 3);
        Hu3DModelCameraSet(g.glow, HU3D_CAM0);
    }
    g.fire = Mg10FxCreate(Mg10Anim(M1010_DATA_FIRE), 0, 48, 1);
    g.smoke = Mg10FxCreate(Mg10Anim(M1010_DATA_SMOKE), 0, 60, 0);
    g.spark = Mg10FxCreate(Mg10Anim(M1010_DATA_SPARK), 0, 80, 1);
    g.wave = Mg10FxCreate(Mg10Anim(M1010_DATA_RING), 0, 10, 1);
    anim = Mg10Anim(M1010_DATA_KEYS);
    if (anim != NULL) {
        g.keys = HuSprGrpCreate(2);
        for (i = 0; i < 2; i++) {
            spr = HuSprCreate(anim, 80, 0);
            HuSprGrpMemberSet(g.keys, i, spr);
            HuSprPosSet(g.keys, i, i ? 584.0f : 56.0f, 350.0f);
            HuSprAttrSet(g.keys, i, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
        }
    }
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = x[i];
        h->pos.y = BRIDGE_Y;
        h->pos.z = 2100.0f - Between(0.0f, 200.0f);
        h->yaw = h->rot.y = 180.0f;
        h->wait = 5;
        Mg10HeroState(h, ST_RUN);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 1.1f);
    mg10Bk.pos.y = BRIDGE_Y;
    mg10Bk.pos.z = 5000.0f;
    mg10Bk.rot.y = 180.0f;
    Mg10BowserMot(MP10BK_WALK00, -1, 0, 1);
    TowerFrame();
    SkyFrame();
}

/* a quick black moment before the camera stands somewhere else (MP10 fades one picture into the other) */
static void CutOut(void)
{
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 15);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void Opening(void)
{
    static const HuVecF net = { 0.0f, -650.0f, 1200.0f };
    HuVecF from;
    f32 t, k;
    s32 i;

    for (i = 0; i < ROAR; i++) {
        if (i < 210) {
            mg10Bk.pos.z = 5000.0f - 3000.0f * i / 209.0f;
            t = Mg10BowserFrame();
            if ((t >= 22.0f && t < 23.0f) || (t >= 52.0f && t < 53.0f)) {
                Mg10Quake(18, 14.0f);
            }
        }
        else if (i == 210) {
            Mg10BowserMot(MP10BK_IDLE00, -1, 15, 1);
        }
        if (i == 180) {
            Mg10CamPlay(1, 0);
        }
        HuPrcVSleep();
    }
    g.roar = 0;
    Mg10BowserMot(MP10BK_TOW_WHOOP00, -1, 15, 0);
    Sleep(80);
    Mg10Quake(60, 25.0f);
    Mg10RumbleAll(40);
    Sleep(96);
    Mg10BowserMot(MP10BK_TOW_CLING00, MP10BK_TOW_CLIMB00B, 10, 0); /* he jumps to the tower */
    Sleep(18);
    from = mg10Bk.pos;
    for (i = 1; i <= 32; i++) {
        k = i / 32.0f;
        mg10Bk.pos.x = from.x + (net.x - from.x) * k;
        mg10Bk.pos.y = from.y + (net.y - from.y) * k;
        mg10Bk.pos.z = from.z + (net.z - from.z) * k;
        mg10Bk.scale = MG10_SCALE_GIANT * (1.1f + 0.3f * k);
        HuPrcVSleep();
    }
    Smash();
    Sleep(15);
    CutOut();
    g.roar = -1;
    Mg10CamHold(2, 0);
    CameraFrame(1);
    g.follow = 1;
    HuPrcVSleep();
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 15);
    Sleep(45);
}

static void Play(void)
{
    s32 i;

    g.activeTime = 0;
    g.active = -1;
    g.tapCount = mg10Bk.tap[0] < 0 ? -1 : mg10Bk.tap[0] / 2;
    ComWait();
    Mg10TimerSet(PLAY_TIME);
    g.play = 1;
    for (i = 0; i < PLAY_TIME * 60 && Mg10HeroAlive() > 0; i++) {
        HuPrcVSleep();
    }
    g.play = 0;
    if (Mg10HeroAlive() == 0) {
        Sleep(70); /* until they are down */
    }
}

static void Ending(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out) {
            CharFXPlay(mg10Hero[i].charNo, 0x124);
        }
    }
    if (Mg10HeroAlive() == 0) {
        Mg10Se(M1010_SE_B_V_LAUGH);
    }
    Sleep(60);
}

static const MG10DEF def = { 10, MP10MUS_K_005_1, M1010_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
