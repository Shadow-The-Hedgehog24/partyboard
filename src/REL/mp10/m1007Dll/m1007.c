/* Hammer Slammer (mg0k07 of Mario Party 10): the heroes ride four mine carts on a round rail, Bowser stands in the middle with a
 * giant hammer. He turns and slams it on the rail; a cart under it is pressed flat with its rider. Twenty seconds.
 * Numbers are those of MP10's own code unless a line says "guess". Angles: 0 = towards the camera, up = towards the right. */
#include "mp10/mp10mg.h"
#include "mp10/m1007_data.h"
#define Sleep Mp10Sleep

#define SECONDS 20
#define DAMAGE 1
#define RAIL_R 650.0f
#define CART_TOP 75.0f             /* a hero stands this high */
#define CART_X 90.0f               /* half a cart, across the rail and along it */
#define CART_Z 94.0f
#define CART_STEP 1.3222f          /* 9 metres a second, in degrees a frame */
#define CART_NEAR 19.0f            /* two carts touch, degrees */
#define HAMMER_R 660.0f            /* where the hammer comes down */
#define HAMMER_BESIDE (-2.15f)     /* beside his nose */
#define HIT_R 133.5f
#define BOWSER_LOW (-2850.0f)
#define BOWSER_Y (-300.0f)
#define BOWSER_SCALE (3.5f * 1.06f)
#define HEAD_START 3.2f
#define RISE 274                   /* frames he comes up */
#define PRESS_DOWN 5
#define PRESS_UP 35                /* they spring back from here on ... */
#define PRESS_END 55               /* ... and are whole again */
#define FLAT_LIE 42                /* who is out lies this long before he flies off */
#define WRECK 240                  /* his cart stays this long */
#define FLAT 0.05f
#define IMMUNE 20
#define BLINK 60
#define LEVER_Y 80.8f
#define WHEEL_R 20.0f
#define TILT_STEPS 7
#define RAD 0.01745329f

enum { H_IDLE, H_LOOK, H_PANIC, H_SURPRISE, H_STOOP, H_RIDE, H_L_A, H_L_B, H_R_A, H_R_B, H_FLAT, H_THROWN, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE00, 0, 8, 1 },
    { MP10MOT_LOOK00, 0, 15, 1 },
    { MP10MOT_PANIC00, 0, 10, 1 },
    { MP10MOT_SURPRISE00, 0, 6, 0 },
    { MP10MOT_STOOP00, 0, 10, 1 },
    { MP10MOT_TRUCK_IDLE00, 0, 10, 1 },
    { MP10MOT_TRUCK_L_00A, 0, 4, 0 },
    { MP10MOT_TRUCK_L_00B, 0, 4, 1 },
    { MP10MOT_TRUCK_R_00A, 0, 4, 0 },
    { MP10MOT_TRUCK_R_00B, 0, 4, 1 },
    { MP10MOT_FLAT00, 0, 0, 0 },
    { MP10MOT_WRIGGLE01, 4, 4, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_HAM_IDLE00, MP10BK_HAM_WHOOP00, MP10BK_HAM_ATTACK00A, MP10BK_HAM_ATTACK00C, MP10BK_HAM_LAUGH00 };
static const s16 cues[] = M1007_CUES;

enum { ST_RIDE, ST_PRESSED, ST_FLAT, ST_THROWN, ST_GONE, ST_END };

enum { SLAM_NO, SLAM_DOWN, SLAM_UP };

/* what a hero keeps: n[0] the computer's wish, wait = frames it lasts, f[0] the angle it wants to reach, n[1] frames it still
 * makes room, n[2] the way it makes room; f[1] f[2] the stick when the way was chosen */

typedef struct {
    s16 mdl;
    s16 dir;                       /* -1 to the hero's left, 1 to his right, 0 stands */
    s16 before;
    s16 immune;                    /* frames no hammer hurts him */
    s16 gone;
    s32 roll;                      /* the sound of the wheels */
    s32 bump;                      /* frames until the next bump is heard */
    f32 a;                         /* where it is on the rail */
    f32 moved;                     /* degrees in the last frame */
    f32 lever;                     /* degrees */
    f32 wheel;
    f32 high;                      /* 1 = whole, FLAT = pressed */
    HSFOBJECT *stick;
    HSFOBJECT *axle[2];
} CART;

static struct {
    s16 play;
    s16 disc;
    s16 hammer;
    s16 mark;
    s16 markOn;
    s16 slam;
    s16 landed;
    s16 dir;                       /* Bowser turns: 1, -1, 0 */
    s16 comDir;
    s16 comTarget;
    s16 comLost;                   /* frames without anybody before him */
    s32 comHunt;                   /* frames he hunts this one */
    s32 comWait;                   /* frames until he slams, -1 = he is not there yet */
    s32 hold;                      /* frames he turns this way */
    s32 still;
    s32 loop;                      /* the sound of the turning disc */
    f32 head;                      /* where he looks */
    f32 askX;
    f32 askZ;
    CART cart[4];
    MG10FX *smoke;
    MG10FX *fire;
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

static f32 Round(f32 a)
{
    a = fmodf(a, 360.0f);
    return a < 0.0f ? a + 360.0f : a;
}

static f32 HammerAt(void)
{
    return g.head + HAMMER_BESIDE;
}

/* only computers are left */
static s32 AllCom(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out && !mg10Hero[i].com) {
            return 0;
        }
    }
    return 1;
}

/* ---- the carts ----------------------------------------------------------------------------------------------- */
static void RollStop(CART *c)
{
    Mg10SeStop(c->roll);
    c->roll = -1;
}

/* the rider pulls the lever: dir -1, 0 or 1 */
static void CartPull(s32 no, s32 dir)
{
    CART *c = &g.cart[no];
    MG10HERO *h = &mg10Hero[no];

    if (dir != c->dir && dir != 0) {
        Mg10Se(M1007_SE_LEVER);
    }
    if (dir != c->dir || h->now < H_RIDE || h->now > H_R_B) {
        if (dir == 0) {
            Mg10HeroMot(h, H_RIDE, -1, 1.0f);
        }
        else {
            Mg10HeroMot(h, dir < 0 ? H_L_A : H_R_A, dir < 0 ? H_L_B : H_R_B, 1.0f);
        }
    }
    c->dir = dir;
}

/* two carts cannot be in one place: the one that comes pushes the other along, both at half the speed */
static void CartsPush(void)
{
    static const GXColor hot = { 255, 210, 110, 255 };
    GXColor col = hot;
    HuVecF p, v;
    CART *a, *b;
    f32 d, deep;
    s32 i, k, n, pass;

    for (pass = 0; pass < 3; pass++) {
        for (i = 0; i < 4; i++) {
            for (k = i + 1; k < 4; k++) {
                a = &g.cart[i];
                b = &g.cart[k];
                d = Mg10Diff(b->a, a->a);
                deep = CART_NEAR - fabsf(d);
                if (a->gone || b->gone || deep <= 0.0f) {
                    continue;
                }
                deep = d < 0.0f ? -deep * 0.5f : deep * 0.5f;
                a->a = Round(a->a - deep);
                b->a = Round(b->a + deep);
                a->moved -= deep;
                b->moved += deep;
                if (pass == 0 && a->bump <= 0 && b->bump <= 0) {
                    Mg10Se(M1007_SE_BUMP);
                    d = (a->a + Mg10Diff(b->a, a->a) * 0.5f) * RAD;
                    p.x = sinf(d) * RAIL_R;
                    p.y = 55.0f;
                    p.z = cosf(d) * RAIL_R;
                    for (n = 0; n < 7; n++) {
                        v.x = Between(-7.0f, 7.0f);
                        v.y = Between(2.0f, 11.0f);
                        v.z = Between(-7.0f, 7.0f);
                        Mg10FxEmit(g.spark, &p, &v, 26.0f, -1.0f, 16, &col);
                    }
                }
                a->bump = b->bump = 12; /* while they touch it is one bump */
            }
        }
    }
}

static void CartsMove(void)
{
    static const s16 roll[4] = { M1007_SE_ROLL1, M1007_SE_ROLL2, M1007_SE_ROLL3, M1007_SE_ROLL4 };
    CART *c;
    s32 i;

    for (i = 0; i < 4; i++) {
        c = &g.cart[i];
        c->moved = 0.0f;
        c->immune -= c->immune > 0;
        c->bump -= c->bump > 0;
        if (mg10Hero[i].state != ST_RIDE) {
            c->dir = 0;
        }
        if (!c->gone && c->dir != 0) {
            c->moved = c->dir * CART_STEP;
            c->a = Round(c->a + c->moved);
        }
    }
    CartsPush();
    for (i = 0; i < 4; i++) {
        c = &g.cart[i];
        if (!c->gone && fabsf(c->moved) > 0.1f) {
            if (c->roll < 0) {
                c->roll = Mg10Se(roll[i]);
            }
        }
        else if (c->roll >= 0) {
            RollStop(c);
        }
    }
}

static void CartsShow(void)
{
    CART *c;
    MG10HERO *h;
    f32 r, s, to;
    s32 i, k;

    for (i = 0; i < 4; i++) {
        c = &g.cart[i];
        h = &mg10Hero[i];
        s = sinf(c->a * RAD) * RAIL_R;
        r = cosf(c->a * RAD) * RAIL_R;
        if (h->state != ST_THROWN && h->state != ST_GONE) {
            h->pos.x = s;
            h->pos.y = CART_TOP * c->high < 5.0f ? 5.0f : CART_TOP * c->high;
            h->pos.z = r;
            if (h->mdl >= 0) {
                Hu3DData[h->mdl].mtx[1][1] = c->high;
            }
            if (h->state != ST_END) {
                h->rot.y = h->yaw = c->a + 180.0f;
            }
        }
        to = c->dir * -45.0f; /* his left is the cart's front */
        c->lever += Mg10Clamp(to - c->lever, -45.0f / 16.0f, 45.0f / 16.0f);
        c->wheel -= c->moved * RAD * RAIL_R / WHEEL_R * 57.29578f;
        c->wheel = fmodf(c->wheel, 360.0f);
        if (c->mdl < 0 || c->gone) {
            continue;
        }
        Hu3DModelPosSet(c->mdl, s, 0.0f, r);
        Hu3DModelRotSet(c->mdl, 0.0f, c->a - 90.0f, 0.0f);
        Hu3DModelScaleSet(c->mdl, 1.0f, c->high, 1.0f);
        if (c->stick != NULL) { /* it turns about the slot in the floor */
            c->stick->mesh.base.rot.x = c->lever;
            c->stick->mesh.base.pos.y = LEVER_Y * (1.0f - cosf(c->lever * RAD));
            c->stick->mesh.base.pos.z = -LEVER_Y * sinf(c->lever * RAD);
        }
        for (k = 0; k < 2; k++) {
            if (c->axle[k] != NULL) {
                c->axle[k]->mesh.base.pos.y = 18.64f;
                c->axle[k]->mesh.base.pos.z = k ? -51.47f : 50.95f;
                c->axle[k]->mesh.base.rot.x = c->wheel;
            }
        }
    }
}

/* ---- the hammer ---------------------------------------------------------------------------------------------- */
/* from the hammer to the middle of the nearest side of a cart */
static f32 HammerFar(CART *c)
{
    f32 a = Mg10Diff(HammerAt(), c->a) * RAD, x, z;

    x = fabsf(HAMMER_R * cosf(a) - RAIL_R) - CART_X;
    z = fabsf(HAMMER_R * sinf(a)) - CART_Z;
    if (cosf(a) < 0.0f) {
        return 1000.0f;
    }
    x = x < 0.0f ? 0.0f : x;
    z = z < 0.0f ? 0.0f : z;
    return sqrtf(x * x + z * z);
}

static void HeroHit(MG10HERO *h)
{
    CART *c = &g.cart[h->no];
    HuVecF at = h->pos;

    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1007_SE_HEART);
    omVibrate(h->no, 20, 6, 6);
    RollStop(c);
    c->dir = 0;
    c->immune = IMMUNE;
    h->wait = 0;
    h->n[1] = 0;
    if (Mg10HeroHurt(h, DAMAGE)) {
        CharFXPlay(h->charNo, 0x121);
        Mg10HeroMot(h, H_FLAT, -1, 1.0f);
        Mg10HeroState(h, ST_FLAT);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    Mg10HeroMot(h, H_RIDE, -1, 1.0f);
    Mg10HeroState(h, ST_PRESSED);
}

static void Land(void)
{
    static const GXColor grey = { 200, 195, 210, 170 };
    GXColor col = grey;
    MG10HERO *h;
    HuVecF p, v;
    s32 i, hit = 0;
    f32 a = HammerAt() * RAD;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (g.play && !h->out && h->state == ST_RIDE && h->blink <= 0 && g.cart[i].immune <= 0 && HammerFar(&g.cart[i]) < HIT_R) {
            HeroHit(h);
            hit = 1;
        }
    }
    Mg10Se(hit ? M1007_SE_HIT : M1007_SE_LAND);
    Mg10Quake(20, 14.0f); /* MP10's camera file jumps a little for a third of a second; how far is a guess */
    p.x = sinf(a) * HAMMER_R;
    p.y = 20.0f;
    p.z = cosf(a) * HAMMER_R;
    for (i = 0; i < 16; i++) { /* a ring of dust */
        v.x = 11.0f * sinf(i * 22.5f * RAD);
        v.y = Between(0.5f, 2.5f);
        v.z = 11.0f * cosf(i * 22.5f * RAD);
        Mg10FxEmit(g.smoke, &p, &v, 60.0f, 3.0f, 24, &col);
    }
    if (hit) {
        col.r = 255;
        col.g = 220;
        col.b = 120;
        col.a = 255;
        for (i = 0; i < 12; i++) {
            v.x = Between(-15.0f, 15.0f);
            v.y = Between(5.0f, 20.0f);
            v.z = Between(-15.0f, 15.0f);
            Mg10FxEmit(g.spark, &p, &v, 40.0f, -1.2f, 22, &col);
        }
    }
}

static void Slam(void)
{
    if (!g.play || g.slam != SLAM_NO) {
        return;
    }
    g.slam = SLAM_DOWN;
    g.landed = 0;
    Mg10BowserMot(MP10BK_HAM_ATTACK00A, -1, 0, 0);
    if (mg10Bk.mdl >= 0) {
        Hu3DMotionSpeedSet(mg10Bk.mdl, 2.6f);
    }
    mg10Bk.motSpeed = 2.6f;
    Mg10Se(M1007_SE_SWING_V);
    Mg10Se(M1007_SE_SWING);
}

static void SlamFrame(void)
{
    f32 t = Mg10BowserFrame();

    if (g.slam == SLAM_DOWN) {
        if (t >= 11.0f) {
            g.markOn = 0;
        }
        if (t > 12.0f && !g.landed) {
            g.landed = 1;
            Land();
        }
        if (Mg10BowserEnd()) {
            g.slam = SLAM_UP;
            Mg10BowserMot(MP10BK_HAM_ATTACK00C, -1, 0, 0);
            if (mg10Bk.mdl >= 0) {
                Hu3DMotionSpeedSet(mg10Bk.mdl, 3.0f);
            }
            mg10Bk.motSpeed = 3.0f;
        }
    }
    else if (g.slam == SLAM_UP) {
        if (t >= 9.0f && g.play) {
            g.markOn = 1;
        }
        if (Mg10BowserEnd()) {
            g.slam = SLAM_NO;
            Mg10BowserMot(MP10BK_HAM_IDLE00, -1, 6, 1);
        }
    }
}

/* The hammer goes with his right hand. MP4's Bowser is built a little differently from MP10's, so when it hits the rail its
 * place is a fixed one before him, and it changes over from the hand on the way. */
static void HammerShow(void)
{
    /* hammer to hand, measured from MP10's moves */
    static const f32 off[3][3] = { { -0.02f, 0.31f, -0.95f }, { -0.11f, 0.94f, 0.31f }, { 0.99f, 0.11f, 0.01f } };
    /* the hammer on the rail as Bowser sees it: its three axes, its place above his feet */
    static const f32 rail[3][4] = { { -0.951f, 0.32f, -0.02f, -140.0f }, { -0.009f, 0.03f, 1.0f, 512.0f }, { 0.3206f, 0.95f, -0.03f, 307.0f } };
    Mtx hand, m, turn;
    f32 t = Mg10BowserFrame(), w = 0.0f, n, d;
    s32 i, k, j;

    if (g.hammer < 0) {
        return;
    }
    if (g.slam == SLAM_DOWN) {
        w = Mg10Clamp((t - 7.0f) / 5.0f, 0.0f, 1.0f);
    }
    else if (g.slam == SLAM_UP) {
        w = Mg10Clamp((21.0f - t) / 14.0f, 0.0f, 1.0f);
    }
    if (mg10Bk.mdl < 0) {
        w = 1.0f;
    }
    MTXRotRad(turn, 'Y', g.head * RAD);
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 4; k++) {
            m[i][k] = turn[i][0] * rail[0][k] + turn[i][1] * rail[1][k] + turn[i][2] * rail[2][k];
        }
    }
    m[1][3] += mg10Bk.pos.y;
    if (w < 1.0f) {
        Hu3DModelPosSetV(mg10Bk.mdl, &mg10Bk.pos);
        Hu3DModelRotSetV(mg10Bk.mdl, &mg10Bk.rot);
        Hu3DModelObjMtxGet(mg10Bk.mdl, "itemhook_R", hand);
        for (k = 0; k < 3; k++) { /* without his size */
            n = sqrtf(hand[0][k] * hand[0][k] + hand[1][k] * hand[1][k] + hand[2][k] * hand[2][k]) + 0.0001f;
            for (i = 0; i < 3; i++) {
                hand[i][k] /= n;
            }
        }
        for (i = 0; i < 3; i++) {
            for (k = 0; k < 4; k++) {
                d = k == 3 ? hand[i][3] : hand[i][0] * off[0][k] + hand[i][1] * off[1][k] + hand[i][2] * off[2][k];
                m[i][k] = d + (m[i][k] - d) * w;
            }
        }
        for (k = 0; k < 3; k++) { /* at right angles again, as long as they should be */
            for (j = 0; j < k; j++) {
                d = m[0][k] * m[0][j] + m[1][k] * m[1][j] + m[2][k] * m[2][j];
                for (i = 0; i < 3; i++) {
                    m[i][k] -= d * m[i][j];
                }
            }
            n = sqrtf(m[0][k] * m[0][k] + m[1][k] * m[1][k] + m[2][k] * m[2][k]) + 0.0001f;
            for (i = 0; i < 3; i++) {
                m[i][k] /= n;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            m[i][k] *= 3.5f;
        }
    }
    MTXCopy(m, Hu3DData[g.hammer].mtx);
}

/* ---- Bowser's player ----------------------------------------------------------------------------------------- */
static s32 BowserLevel(void)
{
    return AllCom() ? 4 : Mg10BowserLevel();
}

static f32 ComFar(s32 no)
{
    return Mg10Diff(g.cart[no].a, HammerAt());
}

static void ComTarget(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += !mg10Hero[i].out;
    }
    if (n == 0) {
        return;
    }
    n = Dice(n);
    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out && n-- == 0) {
            g.comTarget = i;
        }
    }
    g.comHunt = 0;
    g.comLost = 0;
    g.comWait = -1;
    g.comDir = ComFar(g.comTarget) < 0.0f ? -1 : 1;
}

/* the computer: hunts somebody, takes the one who is nearest when he comes before him, stops, waits a moment and slams */
static f32 ComTurn(void)
{
    static const f32 speed[5] = { 110.0f, 130.0f, 150.0f, 210.0f, 250.0f };
    static const f32 ramp[5] = { 300.0f, 210.0f, 90.0f, 30.0f, 6.0f };
    static const f32 patience[5] = { 480.0f, 240.0f, 360.0f, 6.0f, 6.0f };
    static const f32 view[5] = { 30.0f, 40.0f, 50.0f, 50.0f, 60.0f };
    static const f32 aim[5] = { 6.5f, 6.0f, 5.5f, 5.0f, 4.0f };
    static const s16 wait[5][2] = { { 6, 12 }, { 3, 9 }, { 3, 6 }, { 3, 3 }, { 3, 3 } };
    s32 l = BowserLevel(), i, seen = 0;
    f32 d, near, v, t;

    if (g.slam != SLAM_NO) {
        return 0.0f;
    }
    if (g.comTarget < 0 || mg10Hero[g.comTarget].out) {
        ComTarget();
    }
    if (g.comWait >= 0) {
        if (g.comWait-- == 0) {
            Slam();
            ComTarget();
        }
        return 0.0f;
    }
    near = view[l];
    for (i = 0; i < 4; i++) {
        d = fabsf(ComFar(i));
        if (!mg10Hero[i].out && d < near) {
            near = d;
            g.comTarget = i;
            seen = 1;
        }
    }
    g.comHunt++;
    g.comLost = seen ? 0 : g.comLost + 1;
    d = ComFar(g.comTarget);
    if (fabsf(d) < aim[l]) {
        g.comWait = wait[l][0] + Dice(wait[l][1] + 1);
        return 0.0f;
    }
    if (l >= 3 && g.comLost > 60) { /* only the best ones turn back */
        g.comDir = d < 0.0f ? -1 : 1;
        g.comLost = 0;
    }
    t = g.comHunt;
    v = 0.3f + 0.4f * sinf(Mg10Clamp(t / (0.4f * ramp[l]), 0.0f, 1.0f) * 90.0f * RAD) + 0.3f * sinf(Mg10Clamp(t / ramp[l], 0.0f, 1.0f) * 90.0f * RAD);
    if (t > patience[l]) {
        v *= 1.0f + 0.5f * sinf(Mg10Clamp((t - patience[l]) / 120.0f, 0.0f, 1.0f) * 90.0f * RAD);
    }
    v *= speed[l] / 60.0f;
    return g.comDir * v;
}

/* degrees a frame for a stick pushed so far, after so many frames */
static f32 TurnSpeed(f32 push)
{
    static const f32 at[5] = { 0.001f, 0.2f, 0.6f, 0.8f, 1.0f };
    static const f32 most[5] = { 0.005f, 0.2f, 0.5f, 0.9f, 1.5f };
    f32 v = most[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        if (push < at[i + 1]) {
            v = most[i] + (most[i + 1] - most[i]) * Mg10Clamp((push - at[i]) / (at[i + 1] - at[i]), 0.0f, 1.0f);
            break;
        }
    }
    return v * Mg10Clamp(g.hold < 45 ? g.hold / 75.0f : 0.6f + (g.hold - 45) * 0.4f / 15.0f, 0.0f, 1.0f);
}

/* the app: push the pad to where the hammer should go, a button slams. A controller: the stick the same way, or L and R turn him
 * to his own left and right as MP10's GamePad did; A slams */
static f32 PlayerTurn(void)
{
    f32 x, z, push, d, v;
    s32 t = mg10Bk.tap[0], dir;

    if (mg10Bk.tapNew[0] && t >= 0) {
        g.askX = (f32)(t % (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
        g.askZ = (f32)(t / (TILT_STEPS * 2 + 1) - TILT_STEPS) / TILT_STEPS;
    }
    if (g.slam != SLAM_NO) {
        g.hold = 0;
        return 0.0f;
    }
    if (Mg10BowserTap(1) >= 0 || (mg10Bk.down & PAD_BUTTON_A)) {
        Slam();
        g.hold = 0;
        return 0.0f;
    }
    x = g.askX;
    z = g.askZ;
    if (mg10Bk.sx != 0.0f || mg10Bk.sy != 0.0f) {
        x = mg10Bk.sx;
        z = -mg10Bk.sy;
    }
    d = 180.0f;
    push = Mg10Clamp(sqrtf(x * x + z * z), 0.0f, 1.0f);
    dir = 0;
    if (mg10Bk.btn & PAD_TRIGGER_L) {
        dir = 1;
        push = 1.0f;
    }
    else if (mg10Bk.btn & PAD_TRIGGER_R) {
        dir = -1;
        push = 1.0f;
    }
    else if (push > 0.15f) {
        d = Mg10Diff(atan2f(x, z) * 57.29578f, HammerAt());
        dir = d < 0.0f ? -1 : 1;
        if (fabsf(d) > 150.0f && g.dir != 0) { /* it is behind him: he goes on the way he turns */
            dir = g.dir;
            d = 180.0f;
        }
    }
    if (dir == 0 || (dir != g.dir && g.dir != 0)) {
        g.hold = 0;
    }
    if (dir == 0) {
        return 0.0f;
    }
    g.hold++;
    v = TurnSpeed(push);
    d = fabsf(d);
    return dir * (v > d ? d : v);
}

static void BowserPlay(void)
{
    f32 v = 0.0f;

    if (g.play) {
        v = mg10Bk.com ? ComTurn() : PlayerTurn();
    }
    g.dir = v == 0.0f ? 0 : (v < 0.0f ? -1 : 1);
    g.head = Round(g.head + v);
    g.still = fabsf(v) > 0.05f ? 0 : g.still + 1;
    if (g.still == 0 && g.loop < 0) {
        g.loop = Mg10Se(M1007_SE_TURN);
    }
    else if (g.still > 8 && g.loop >= 0) {
        Mg10SeStop(g.loop);
        g.loop = -1;
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
/* the stick is pushed the way the cart shall go on the picture. While it stays there the cart goes on round the bend: it does not
 * turn back when the rail does */
static s32 HeroStick(MG10HERO *h)
{
    CART *c = &g.cart[h->no];
    u16 btn = Mg10HeroBtn(h);
    f32 x, y, d;

    if (btn & PAD_TRIGGER_L) { /* or his own left and right, as the remote was turned in MP10 */
        return -1;
    }
    if (btn & PAD_TRIGGER_R) {
        return 1;
    }
    Mg10HeroStick(h, &x, &y);
    d = sqrtf(x * x + y * y);
    if (d < 0.35f) {
        return 0;
    }
    x /= d;
    y /= d;
    if (c->dir != 0 && x * h->f[1] + y * h->f[2] > 0.77f) {
        return c->dir;
    }
    d = x * cosf(c->a * RAD) + y * sinf(c->a * RAD);
    if (fabsf(d) < 0.2f) {
        return 0;
    }
    h->f[1] = x;
    h->f[2] = y;
    return d < 0.0f ? -1 : 1;
}

/* the nearest cart on that side (dir 0: on any), degrees; who is out does not count */
static f32 Neighbour(s32 no, s32 dir)
{
    f32 d, near = 360.0f;
    s32 i;

    for (i = 0; i < 4; i++) {
        d = Mg10Diff(g.cart[i].a, g.cart[no].a);
        if (i == no || mg10Hero[i].out || (dir != 0 && d * dir < 0.0f)) {
            continue;
        }
        if (fabsf(d) < fabsf(near)) {
            near = d;
        }
    }
    return near;
}

/* the computer: it stays, or goes opposite the hammer, or anywhere; how often and how long is what makes it good or bad */
static s32 HeroCom(MG10HERO *h)
{
    static const s8 weight[5][3] = { { 40, 5, 55 }, { 50, 15, 35 }, { 20, 40, 40 }, { 0, 30, 70 }, { 0, 60, 40 } };
    static const f32 lasts[5][3][2] = {
        { { 60.0f, 90.0f }, { 30.0f, 60.0f }, { 12.0f, 30.0f } },
        { { 30.0f, 48.0f }, { 12.0f, 30.0f }, { 30.0f, 60.0f } },
        { { 6.0f, 30.0f }, { 30.0f, 60.0f }, { 30.0f, 60.0f } },
        { { 0.0f, 0.0f }, { 30.0f, 60.0f }, { 12.0f, 42.0f } },
        { { 0.0f, 0.0f }, { 6.0f, 24.0f }, { 12.0f, 42.0f } },
    };
    CART *c = &g.cart[h->no];
    s32 l = AllCom() ? 0 : Mg10HeroLevel(h), i, dir;
    f32 far = fabsf(Mg10Diff(c->a, HammerAt())), d;

    if (h->n[1] > 0) {
        h->n[1]--;
        return h->n[2];
    }
    if (h->wait <= 0) {
        i = Dice(100);
        h->n[0] = i < weight[l][0] ? 0 : (i < weight[l][0] + weight[l][1] ? 1 : 2);
        h->wait = 1 + (s32)Between(lasts[l][h->n[0]][0], lasts[l][h->n[0]][1]);
        h->f[0] = h->n[0] == 1 ? Round(HammerAt() + 180.0f) : Round(c->a + Between(-90.0f, 90.0f));
    }
    h->wait--;
    if (far > 90.0f) { /* he is safe here: not too close to the others */
        d = Neighbour(h->no, 0);
        if (fabsf(d) < 35.0f) {
            h->n[1] = 4;
            h->n[2] = d < 0.0f ? 1 : -1;
            if (fabsf(Neighbour(h->no, h->n[2])) < 35.0f) {
                h->n[2] = 0; /* one on either side */
            }
            return h->n[2];
        }
    }
    if (h->n[0] == 0) {
        return 0;
    }
    d = Mg10Diff(h->f[0], c->a);
    if (fabsf(d) < 1.0f) {
        h->wait = 0;
        return 0;
    }
    dir = d < 0.0f ? -1 : 1;
    if (far > 55.0f && fabsf(Neighbour(h->no, dir)) < 37.5f) {
        return 0;
    }
    return dir;
}

static void CartGone(CART *c)
{
    static const GXColor grey = { 220, 215, 225, 210 };
    GXColor col = grey;
    HuVecF p, v;
    s32 i;

    c->gone = 1;
    RollStop(c);
    ModelShow(c->mdl, 0);
    Mg10Se(M1007_SE_VANISH);
    p.x = sinf(c->a * RAD) * RAIL_R;
    p.y = 25.0f;
    p.z = cosf(c->a * RAD) * RAIL_R;
    for (i = 0; i < 12; i++) {
        v.x = Between(-5.0f, 5.0f);
        v.y = Between(0.0f, 5.0f);
        v.z = Between(-5.0f, 5.0f);
        Mg10FxEmit(g.smoke, &p, &v, 80.0f, 2.5f, 28, &col);
    }
}

static void HeroFrame(MG10HERO *h)
{
    CART *c = &g.cart[h->no];
    s32 t = h->time;

    switch (h->state) {
        case ST_RIDE:
            if (g.play) {
                CartPull(h->no, h->com ? HeroCom(h) : HeroStick(h));
            }
            break;
        case ST_PRESSED:
            c->high = t < PRESS_UP ? 1.0f - (1.0f - FLAT) * Mg10Clamp((f32)t / PRESS_DOWN, 0.0f, 1.0f) : FLAT + (1.0f - FLAT) * Mg10Clamp((f32)(t - PRESS_UP) / (PRESS_END - PRESS_UP), 0.0f, 1.0f);
            if (t >= PRESS_END) {
                c->high = 1.0f;
                h->blink = BLINK;
                Mg10HeroState(h, ST_RIDE);
            }
            break;
        case ST_FLAT:
            c->high = 1.0f - (1.0f - FLAT) * Mg10Clamp((f32)t / PRESS_DOWN, 0.0f, 1.0f);
            if (t >= FLAT_LIE) { /* off he flies, towards the camera; how fast is a guess */
                if (h->mdl >= 0) {
                    Hu3DData[h->mdl].mtx[1][1] = 1.0f;
                }
                h->to.x = h->pos.x < 0.0f ? -7.0f : 7.0f;
                h->to.y = 42.0f;
                h->to.z = 14.0f;
                Mg10Se(M1007_SE_THROWN);
                Mg10HeroMot(h, H_THROWN, -1, 1.0f);
                Mg10HeroState(h, ST_THROWN);
            }
            break;
        case ST_THROWN:
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
            h->to.y -= 0.3f;
            h->rot.x += 6.0f;
            if (t > 150) {
                h->rot.x = 0.0f;
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            break;
        case ST_END:
            h->rot.y = Mg10Turn(h->rot.y, h->yaw, 10.0f);
            break;
    }
    if (h->out && !c->gone && ++h->n[3] >= WRECK) {
        CartGone(c);
    }
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
static void Torches(void)
{
    static const HuVecF at[4] = { { -1120.0f, 80.0f, -330.0f }, { 560.0f, 30.0f, -810.0f }, { 990.0f, 30.0f, 880.0f }, { -400.0f, 200.0f, -1240.0f } };
    GXColor col = { 255, 170, 80, 210 };
    HuVecF p, v;

    if (mg10.count % 4 == 0) {
        p = at[mg10.count / 4 % 4];
        p.x += Between(-8.0f, 8.0f);
        v.x = v.z = 0.0f;
        v.y = Between(1.5f, 3.0f);
        Mg10FxEmit(g.fire, &p, &v, 70.0f, -1.5f, 26, &col);
    }
}

/* for the app. 0: seconds, bit 5 the game runs, bit 6 the computer plays him, bit 7 he can slam. 1-3: five bits for every hero, where
 * he is on the rail in steps of 12 degrees, 31 = out; then four bits for the hammer in steps of 22.5 */
static void Info(void)
{
    u32 bits = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        bits |= (mg10Hero[i].out ? 31 : (s32)(Round(g.cart[i].a) / 12.0f + 0.5f) % 30) << (i * 5);
    }
    bits |= ((s32)(Round(HammerAt()) / 22.5f + 0.5f) & 15) << 20;
    BowserModeLiveInfo(0, Mg10TimerSec() | (g.play ? 32 : 0) | (mg10Bk.com ? 64 : 0) | (g.play && g.slam == SLAM_NO ? 128 : 0));
    BowserModeLiveInfo(1, bits & 255);
    BowserModeLiveInfo(2, (bits >> 8) & 255);
    BowserModeLiveInfo(3, (bits >> 16) & 255);
}

static void Frame(void)
{
    f32 a;
    s32 i;

    BowserPlay();
    SlamFrame();
    mg10Bk.rot.y = g.head;
    if (g.disc >= 0) {
        Hu3DModelPosSetV(g.disc, &mg10Bk.pos);
        Hu3DModelRotSet(g.disc, 0.0f, g.head, 0.0f);
    }
    HammerShow();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    CartsMove();
    CartsShow();
    a = HammerAt() * RAD;
    ModelShow(g.mark, g.markOn);
    if (g.mark >= 0) {
        Hu3DModelPosSet(g.mark, sinf(a) * HAMMER_R, 11.0f, cosf(a) * HAMMER_R);
        Hu3DModelRotSet(g.mark, 0.0f, g.head, 0.0f);
    }
    Torches();
    if (mg10.mode) {
        Info();
    }
}

/* ---- setup --------------------------------------------------------------------------------------------------- */
static void Setup(void)
{
    static const f32 place[4] = { 327.0f, 349.0f, 11.0f, 33.0f };
    static HuVecF eye = { 0.0f, 4000.0f, 1.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, 0.0f };
    CART *c;
    s16 mdl;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.loop = -1;
    g.comTarget = -1;
    g.comWait = -1;
    g.still = 100;
    g.head = HEAD_START;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    Hu3DShadowCreate(30.0f, 500.0f, 6000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Mg10Model(M1007_DATA_HALL);
    mdl = Mg10Model(M1007_DATA_RING);
    if (mdl >= 0) {
        Hu3DModelShadowMapSet(mdl);
    }
    g.disc = Mg10Model(M1007_DATA_DISC);
    if (g.disc >= 0) {
        Hu3DModelShadowMapSet(g.disc);
    }
    for (i = 0; i < 4; i++) {
        c = &g.cart[i];
        c->roll = -1;
        c->a = place[i];
        c->high = 1.0f;
        c->mdl = Mg10Model(M1007_DATA_CART1 + i);
        if (c->mdl >= 0) {
            c->stick = Hu3DModelObjPtrGet(c->mdl, "lever");
            c->axle[0] = Hu3DModelObjPtrGet(c->mdl, "polySurface1066");
            c->axle[1] = Hu3DModelObjPtrGet(c->mdl, "polySurface1067");
        }
    }
    g.hammer = Mg10Model(M1007_DATA_HAMMER);
    if (g.hammer >= 0) {
        Hu3DModelLayerSet(g.hammer, 2);
        Hu3DModelShadowSet(g.hammer);
    }
    g.mark = Mg10Model(M1007_DATA_MARK);
    if (g.mark >= 0) {
        Hu3DModelScaleSet(g.mark, 3.5f, 3.5f, 3.5f);
        Hu3DModelLayerSet(g.mark, 1);
    }
    Mg10CamFile(M1007_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.smoke = Mg10FxCreate(Mg10Anim(M1007_DATA_SMOKE), 0, 80, 0);
    g.fire = Mg10FxCreate(Mg10Anim(M1007_DATA_FIRE), 0, 40, 1);
    g.spark = Mg10FxCreate(Mg10Anim(M1007_DATA_SPARK), 0, 60, 1);
    g.glow = Mg10FxCreate(Mg10Anim(M1007_DATA_GLOW), 0, 8, 1);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        Mg10HeroState(&mg10Hero[i], ST_RIDE);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), BOWSER_SCALE);
    mg10Bk.pos.y = BOWSER_LOW;
    Mg10BowserMot(MP10BK_HAM_IDLE00, -1, 0, 1);
    Frame();
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
static void Sleep(s32 frames)
{
    while (frames-- > 0) {
        HuPrcVSleep();
    }
}

static void AllMove(s32 mot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        Mg10HeroMot(&mg10Hero[i], mot, -1, 1.0f);
    }
}

static void Opening(void)
{
    /* how far he is up, every 45 frames */
    static const f32 rise[8] = { 0.0f, 0.0091f, 0.0732f, 0.2337f, 0.4525f, 0.7057f, 0.9758f, 1.0f };
    static const f32 place[4] = { 280.0f, 320.0f, 40.0f, 80.0f };
    static const s16 start[4] = { 0, 2, 2, 0 };
    s16 look[4], panic[4];
    s32 i, k, c, scared = -1, there;
    GXColor col = { 255, 160, 60, 200 };
    HuVecF p, v;
    f32 t, d;

    for (i = 0; i < 4; i++) {
        look[i] = Dice(31);
        panic[i] = Dice(7);
    }
    Mg10Se(M1007_SE_OP);
    for (c = 0; c <= RISE + 48; c++) {
        t = c / 45.0f;
        k = (s32)t;
        t = k >= 6 ? 0.9758f + 0.0242f * Mg10Clamp((c - 270) / 4.0f, 0.0f, 1.0f) : rise[k] + (rise[k + 1] - rise[k]) * (t - k);
        mg10Bk.pos.y = BOWSER_LOW + (BOWSER_Y - BOWSER_LOW) * t;
        if (scared < 0 && mg10Bk.pos.y >= -1400.0f) {
            scared = c;
        }
        for (i = 0; i < 4; i++) {
            if (c == look[i]) {
                Mg10HeroMot(&mg10Hero[i], H_LOOK, -1, 1.0f);
            }
            if (scared >= 0 && c == scared + panic[i]) {
                Mg10HeroMot(&mg10Hero[i], H_PANIC, -1, 1.0f);
            }
        }
        if (c == RISE) {
            AllMove(H_SURPRISE);
            Mg10RumbleAll(20);
        }
        HuPrcVSleep();
    }
    /* he roars */
    Mg10BowserMot(MP10BK_HAM_WHOOP00, MP10BK_HAM_IDLE00, 8, 0);
    AllMove(H_STOOP);
    Mg10CamPlay(2, 0);
    for (c = 0; c < 117; c++) {
        if (c == 11) {
            Mg10Se(M1007_SE_B_V_WHOOP1);
            Mg10RumbleAll(40);
            p.x = p.z = 0.0f;
            p.y = 600.0f;
            v.x = v.y = v.z = 0.0f;
            Mg10FxEmit(g.glow, &p, &v, 900.0f, 20.0f, 16, &col);
        }
        if (c == 107) {
            AllMove(H_RIDE);
        }
        HuPrcVSleep();
    }
    g.markOn = 1;
    Mg10CamHold(0, 1);
    /* everybody rides to his place */
    for (c = 0, there = 0; there < 4 && c < 120; c++) {
        for (i = 0, there = 0; i < 4; i++) {
            d = Mg10Diff(place[i], g.cart[i].a);
            if (c < start[i]) {
                continue;
            }
            if (fabsf(d) <= CART_STEP) {
                g.cart[i].a = place[i];
                CartPull(i, 0);
                there++;
            }
            else {
                CartPull(i, d < 0.0f ? -1 : 1);
            }
        }
        HuPrcVSleep();
    }
    Sleep(42);
    Mg10CamPlay(1, 0);
    while (!Mg10CamEnd()) {
        HuPrcVSleep();
    }
}

static void Play(void)
{
    Mg10TimerSet(SECONDS);
    g.play = 1;
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
    g.markOn = 0;
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i, k;

    for (i = 0; i < 4; i++) {
        if (mg10Hero[i].state == ST_RIDE) {
            CartPull(i, 0);
        }
    }
    for (i = 0; i < 60 && g.slam != SLAM_NO; i++) {
        HuPrcVSleep();
    }
    if (Mg10HeroAlive() == 0) {
        Mg10BowserMot(MP10BK_HAM_LAUGH00, MP10BK_HAM_IDLE00, 8, 0);
        Mg10Se(M1007_SE_B_V_LAUGH);
        Sleep(120);
        return;
    }
    for (k = 1, i = 0; k && i < 90; i++) { /* until nobody is pressed any more */
        k = mg10Hero[0].state == ST_PRESSED || mg10Hero[1].state == ST_PRESSED || mg10Hero[2].state == ST_PRESSED || mg10Hero[3].state == ST_PRESSED;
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

static const MG10DEF def = { 7, MP10MUS_K_005_2, M1007_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
