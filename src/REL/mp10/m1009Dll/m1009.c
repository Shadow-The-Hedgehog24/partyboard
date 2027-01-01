/* Sinister Slots (mg0k09 of Mario Party 10): the heroes stand on a railway carriage, beside it runs Bowser's train with a slot
 * machine of three reels, their faces on them. Bowser stops the reels one by one; every stopped reel sends a Bullet Bill after
 * the hero it shows. Three equal faces: three times three of them for one hero. Thirty seconds.
 * Numbers are those of MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1009_data.h"

#define SECONDS 30
#define DAMAGE 1
#define FLOOR_Y (-30.0f)
#define LIMIT_X 820.0f
#define LIMIT_Z 250.0f
#define RUN_SPEED (600.0f / 60.0f)
#define HERO_R 50.0f
#define HIT_R 100.0f               /* a hero and a bill, or two bills */
#define SIDE_X 850.0f              /* the posts at both ends of the carriage */
#define SIDE_Z 320.0f
#define GONE 1500.0f
#define BILL_SPEED 16.0f
#define BILL_Y 60.0f
#define BILL_Z (-1300.0f)
#define BILLS 12
#define TURN_MAX 1.2f
#define TURN_FEVER 4.0f
#define REELS 3
#define FACES 4
#define SLOT_Y 360.0f
#define SLOT_Z (-1591.0f)
#define REEL_X 410.0f
#define REEL_Y 220.0f
#define FRAME_Z (-1470.0f)
#define DRUM_Z (-1950.0f)
#define PITCH 2.4f                 /* metres from face to face */
#define SPIN 0.25f                 /* metres a frame */
#define FEVER_EVERY 40
#define START_X (-4721.0f)
#define CARRY 0.2f                 /* sway of a carriage, a frame */
#define SWAY 30.0f
#define BRIDGE_SPEED 33.6f
#define FAR_SCALE 0.45f            /* the far things are pulled in towards the camera: MP10 sees farther than we do */
#define OPENING_END 492
#define RAD 0.01745329f

enum { H_IDLE, H_WALK, H_RUN, H_FRONT, H_BACK, H_THROWN, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE00, 0, 8, 1 },
    { MP10MOT_WALK00, 2, 6, 1 },
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_DAMAGE00, 24, 3, 0 },
    { MP10MOT_DAMAGE01, 24, 3, 0 },
    { MP10MOT_WRIGGLE01, 4, 4, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_SLT_LEVER00 };
static const s16 cues[] = M1009_CUES;

enum { ST_FREE, ST_HIT, ST_THROWN, ST_GONE, ST_END };

/* what a hero keeps: n[0] frames he stands still, n[1] frames his mark stays, n[2] frames it is lit, n[3] dust; f[0] how far a side
 * bill aims beside him, f[1] f[2] the computer's way, f[3] the slide after a hit; wait = frames until the computer thinks again */

typedef struct {
    s16 mdl;
    s16 on;
    s16 gun;
    s16 target;                    /* hero, 4 = nobody */
    s16 fever;                     /* 0 no; 1 it flies out, 2 it swings to the side, 3 it hunts */
    s16 round;
    HuVecF pos;
    f32 yaw;
} BILL;

typedef struct {
    s16 turning;
    s16 order[FACES];              /* the hero in each place */
    s16 face;                      /* where it stopped */
    s16 target;
    s16 tile[FACES];
    s16 frame;
    s16 shutter;
    s16 gun;
    s16 wait;                      /* frames until it starts again, 0 = nothing */
    s16 kick;                      /* frames the gun still jumps back */
    f32 at;                        /* metres the reel has run, 0 = place 0 in the middle */
} REEL;

static struct {
    s16 play;
    s16 car;
    s16 slot;
    s16 engine;
    s16 handle;
    s16 rail[6];
    s16 land[8];
    s16 tower;
    s16 volcano;
    s16 sky;
    s16 mark[4];
    s16 dead[4];                   /* his picture is dark by now */
    HU3DANIMID face[4];
    s16 mp10Face[4];               /* bank of his picture, -1 = a guest's own */
    REEL reel[REELS];
    BILL bill[BILLS];
    s16 round;                     /* counts the salvos */
    s16 pressed;                   /* reels stopped in this one */
    s16 press[REELS];              /* in this order */
    s32 salvo;                     /* frames since the third stopped, 0 = not yet */
    s16 fever;                     /* the hero all three show, -1 none */
    s16 fevers;
    s32 loop;                      /* the sound of the reels */
    s32 comTime;
    s16 comFever;
    s16 comFirst;
    s16 tapBefore;
    f32 train;                     /* the slot train's place in the opening */
    f32 sway[2];                   /* our carriage, the train */
    f32 swayTo[2];
    f32 lever;
    f32 railX;
    f32 landX;
    f32 land2X;
    f32 towerX;
    f32 up;
    s32 jolt;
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

static void Put(s16 mdl, f32 x, f32 y, f32 z)
{
    if (mdl >= 0) {
        Hu3DModelPosSet(mdl, x, y, z);
    }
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

static s16 Again(s16 mdl)
{
    s16 no = mdl < 0 ? -1 : Hu3DModelLink(mdl);

    if (no >= 0) {
        Hu3DModelCameraSet(no, HU3D_CAM0);
    }
    return no;
}

static f32 TrainX(void)
{
    return g.train + g.sway[1];
}

/* ---- the reels ----------------------------------------------------------------------------------------------- */
/* metres that place k of a reel is above the middle, -4.8..4.8: a face runs down, out of the picture and in again at the top */
static f32 FaceUp(REEL *r, s32 k)
{
    f32 y = fmodf(k * PITCH - r->at + 4.0f * FACES * PITCH, FACES * PITCH);

    return y > 2.0f * PITCH ? y - FACES * PITCH : y;
}

/* the face that is in the middle next */
static s32 FaceNext(REEL *r)
{
    s32 k, best = 0;
    f32 y, d = 100.0f;

    for (k = 0; k < FACES; k++) {
        y = FaceUp(r, k);
        if (y >= 0.0f && y < d) {
            d = y;
            best = k;
        }
    }
    return best;
}

static void ReelStop(s32 no, s32 k)
{
    REEL *r = &g.reel[no];
    MG10HERO *h = &mg10Hero[r->order[k]];

    r->turning = 0;
    r->face = k;
    r->at = k * PITCH;
    r->target = h->out ? 4 : h->no;
    Mg10Se(M1009_SE_STOP);
    if (!h->out) {
        h->n[1] = 30;
    }
}

static s32 Equal(void)
{
    s32 a = g.reel[0].target, b = g.reel[1].target, c = g.reel[2].target;

    return a == b && b == c ? 3 : (a == b || b == c || a == c ? 2 : 1);
}

static void BillStart(s32 gun, s32 target, s32 fever);

/* Bowser stops reel no */
static void Press(s32 no)
{
    REEL *r = &g.reel[no];

    if (!g.play || r->turning != 1 || g.pressed >= REELS || g.salvo) {
        return;
    }
    r->turning = 2; /* it runs on to the next face */
    g.press[g.pressed++] = no;
}

static void ComFirstWait(void)
{
    static const s16 wait[5][2] = { { 100, 30 }, { 80, 25 }, { 40, 20 }, { 20, 20 }, { 5, 5 } };
    static const s8 most[5] = { 0, 0, 1, 1, 2 };
    static const s8 chance[5] = { 0, 0, 5, 10, 15 };
    s32 l = Mg10BowserLevel();

    g.comTime = wait[l][0] + Dice(wait[l][1] + 1);
    g.comFever = g.fevers < most[l] && Dice(100) < chance[l];
    g.comFirst = Dice(REELS);
}

static void ReelsStart(s32 no)
{
    REEL *r = &g.reel[no];

    r->turning = 1;
    r->target = 4;
}

static void ReelFrame(void)
{
    REEL *r;
    f32 before, y;
    s32 i, k, n = 0, dark;

    for (i = 0; i < REELS; i++) {
        r = &g.reel[i];
        if (r->wait > 0 && --r->wait == 0) {
            ReelsStart(i);
        }
        n += r->turning != 0;
        if (r->turning) {
            k = FaceNext(r);
            before = FaceUp(r, k);
            r->at = fmodf(r->at + SPIN, FACES * PITCH);
            if (r->turning == 2 && before <= SPIN) {
                ReelStop(i, k);
            }
        }
        for (k = 0; k < FACES; k++) {
            y = FaceUp(r, k);
            if (r->tile[k] < 0) {
                continue;
            }
            ModelShow(r->tile[k], y > -1.6f * PITCH && y < 1.6f * PITCH);
            Hu3DModelPosSet(r->tile[k], (i - 1) * REEL_X + TrainX(), REEL_Y, DRUM_Z);
            Hu3DModelRotSet(r->tile[k], -30.0f * y / PITCH, 0.0f, 0.0f); /* the faces sit on a drum, 30 degrees each */
        }
        if (r->frame >= 0) {
            Hu3DModelPosSet(r->frame, (i - 1) * REEL_X + TrainX(), REEL_Y, FRAME_Z);
        }
        if (r->shutter >= 0) { /* up it goes in 40 frames, faster and faster */
            y = Mg10Clamp((mg10.count - 140) / 39.0f, 0.0f, 1.0f);
            ModelShow(r->shutter, y < 1.0f);
            Hu3DModelPosSet(r->shutter, (i - 1) * REEL_X + TrainX(), REEL_Y + 260.0f * y * y * y * y, FRAME_Z - 15.0f);
        }
        if (r->kick > 0) {
            r->kick--;
        }
        Put(r->gun, (i - 1) * 400.0f + TrainX(), BILL_Y, BILL_Z - 5.0f * r->kick); /* how far it jumps back is a guess */
    }
    if (n > 0 && g.loop < 0) {
        g.loop = Mg10Se(M1009_SE_TURN);
    }
    else if (n == 0 && g.loop >= 0) {
        Mg10SeStop(g.loop);
        g.loop = -1;
    }
    for (i = 0; i < 4; i++) { /* who is out gets a dark picture */
        dark = mg10Hero[i].out;
        if (dark == g.dead[i] || g.reel[0].tile[0] < 0) {
            continue;
        }
        g.dead[i] = dark;
        if (g.mp10Face[i] >= 0) {
            Hu3DAnimBankSet(g.face[i], g.mp10Face[i] + (dark ? 12 : 0));
            continue;
        }
        for (k = 0; k < REELS * FACES; k++) { /* a guest's picture fades into the grey behind it */
            if (g.reel[k / FACES].order[k % FACES] == i && g.reel[k / FACES].tile[k % FACES] >= 0) {
                Hu3DModelTPLvlSet(g.reel[k / FACES].tile[k % FACES], dark ? 0.3f : 1.0f);
            }
        }
    }
}

/* the salvo after the third reel, and when the reels start again */
static void SalvoFrame(void)
{
    static const s16 voice[3] = { M1009_SE_READY_V, M1009_SE_READY2_V, M1009_SE_JOY_V };
    s32 i, k, n;

    if (!g.play || g.pressed < REELS) {
        return;
    }
    for (i = 0; i < REELS; i++) {
        if (g.reel[i].turning && !g.salvo) {
            return; /* the last one still runs to its face */
        }
    }
    if (g.salvo == 0) {
        g.round++;
        n = Equal();
        g.fever = n == 3 && g.reel[0].target < 4 ? g.reel[0].target : -1;
        Mg10Se(n == 3 ? M1009_SE_B_V_LAUGH : voice[Dice(3)]);
        if (g.fever >= 0) {
            g.fevers++;
            Mg10Se(M1009_SE_SAME);
        }
    }
    g.salvo++;
    k = g.fever >= 0 ? 4 * FEVER_EVERY : 0;
    if (g.fever >= 0) {
        if (g.salvo < k && g.salvo % FEVER_EVERY == 0) {
            for (i = 0; i < REELS; i++) {
                BillStart(i, g.fever, 1);
            }
        }
        if (g.salvo < k) {
            return;
        }
    }
    else {
        for (i = 0; i < REELS; i++) {
            if (g.salvo == 1 + 30 * i) {
                BillStart(g.press[i], g.reel[g.press[i]].target, 0);
            }
        }
    }
    k = g.salvo - k;
    if (k == 110) {
        Mg10Se(M1009_SE_LEVER_DOWN);
    }
    if (k == 120) { /* one after another they turn again, and each can be stopped at once */
        Mg10Se(M1009_SE_START);
        for (i = 0; i < REELS; i++) {
            g.reel[g.press[i]].wait = 1 + 20 * i;
        }
        g.salvo = 0;
        g.pressed = 0;
        g.fever = -1;
        ComFirstWait();
    }
}

/* ---- Bowser's player ----------------------------------------------------------------------------------------- */
static void ComPlay(void)
{
    static const s16 wait[5][2] = { { 75, 25 }, { 65, 15 }, { 45, 10 }, { 35, 10 }, { 10, 5 } };
    s32 l = Mg10BowserLevel(), i, no, who, a, b, ok;

    if (g.pressed >= REELS || g.salvo) {
        return;
    }
    if (g.comTime > 0) {
        g.comTime--;
        return;
    }
    no = g.comFirst;
    for (i = 0; i < REELS && g.reel[no].turning != 1; i++) {
        no = (no + 1) % REELS;
    }
    if (g.reel[no].turning != 1) {
        return;
    }
    who = g.reel[no].order[FaceNext(&g.reel[no])];
    ok = !mg10Hero[who].out;
    if (g.pressed == 1 && l < 2) {
        ok = 1; /* a weak one takes what comes */
    }
    if (g.pressed > 0) {
        a = g.reel[g.press[0]].order[g.reel[g.press[0]].turning ? FaceNext(&g.reel[g.press[0]]) : g.reel[g.press[0]].face];
        if (g.comFever) {
            ok = who == a || mg10Hero[a].out;
        }
        else if (g.pressed == 2 && Mg10HeroAlive() > 1) {
            b = g.reel[g.press[1]].order[g.reel[g.press[1]].turning ? FaceNext(&g.reel[g.press[1]]) : g.reel[g.press[1]].face];
            ok = ok && !(a == b && who == a);
        }
    }
    if (!ok) {
        return;
    }
    Press(no);
    g.comFirst = (no + 1 + Dice(2)) % REELS;
    g.comTime = wait[l][0] + Dice(wait[l][1] + 1);
}

/* the app: a button under every reel. A controller: left, up or down, right on the D-pad or the stick, or L, A, R */
static void BowserPlay(void)
{
    s32 i, stick;

    if (mg10Bk.com) {
        ComPlay();
    }
    else {
        for (i = 0; i < REELS; i++) { /* a slot for every reel, so three quick taps all count */
            if (Mg10BowserTap(i) >= 0) {
                Press(i);
            }
        }
        stick = mg10Bk.sx < -0.6f ? 1 : (mg10Bk.sx > 0.6f ? 3 : (fabsf(mg10Bk.sy) > 0.6f ? 2 : 0));
        if (stick != g.tapBefore && stick != 0) {
            Press(stick - 1);
        }
        g.tapBefore = stick;
        if (mg10Bk.down & (PAD_BUTTON_LEFT | PAD_TRIGGER_L)) {
            Press(0);
        }
        if (mg10Bk.down & (PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_A)) {
            Press(1);
        }
        if (mg10Bk.down & (PAD_BUTTON_RIGHT | PAD_TRIGGER_R)) {
            Press(2);
        }
    }
}

/* ---- Bullet Bills -------------------------------------------------------------------------------------------- */
static void Burst(HuVecF *at, s32 num, f32 size)
{
    GXColor col;
    HuVecF v;
    s32 i;

    for (i = 0; i < num; i++) {
        v.x = Between(-7.0f, 7.0f);
        v.y = Between(-3.0f, 8.0f);
        v.z = Between(-7.0f, 7.0f);
        col.r = 255;
        col.g = 110 + (frand() & 127);
        col.b = 40;
        col.a = 230;
        Mg10FxEmit(g.fire, at, &v, size * Between(0.7f, 1.2f), 3.0f, 14 + (frand() & 7), &col);
        v.x *= 0.5f;
        v.z *= 0.5f;
        v.y += 1.0f;
        col.r = col.g = col.b = 70 + (frand() & 63);
        col.a = 190;
        Mg10FxEmit(g.smoke, at, &v, size, 3.0f, 26 + (frand() & 15), &col);
    }
    col.r = 255;
    col.g = 220;
    col.b = 150;
    col.a = 255;
    v.x = v.y = v.z = 0.0f;
    Mg10FxEmit(g.glow, at, &v, size * 2.5f, 12.0f, 10, &col);
}

static void BillEnd(BILL *b, s32 se)
{
    HuVecF at = b->pos;

    b->on = 0;
    ModelShow(b->mdl, 0);
    if (se < 0) {
        return;
    }
    Mg10Se(se);
    Burst(&at, 7, 90.0f);
}

static void BillStart(s32 gun, s32 target, s32 fever)
{
    GXColor col = { 200, 200, 205, 200 };
    HuVecF p, v;
    BILL *b;
    s32 i;

    for (i = 0; i < BILLS && g.bill[i].on; i++) {
    }
    if (i == BILLS) {
        return;
    }
    b = &g.bill[i];
    b->on = 1;
    b->gun = gun;
    b->target = target;
    b->fever = fever;
    b->round = g.round;
    b->pos.x = (gun - 1) * 400.0f;
    b->pos.y = BILL_Y;
    b->pos.z = BILL_Z;
    b->yaw = 0.0f;
    ModelShow(b->mdl, 1);
    g.reel[gun].kick = 12;
    if (!fever || gun == 1) {
        Mg10Se(M1009_SE_SHOT1 + Dice(3));
    }
    p = b->pos;
    p.x += TrainX();
    p.y += 40.0f;
    p.z += 130.0f;
    for (i = 0; i < 9; i++) {
        v.x = Between(-5.0f, 5.0f);
        v.y = Between(-2.0f, 5.0f);
        v.z = Between(3.0f, 12.0f);
        Mg10FxEmit(g.smoke, &p, &v, Between(70.0f, 120.0f), 3.0f, 24 + (frand() & 15), &col);
    }
    v.x = v.y = v.z = 0.0f;
    col.r = 255;
    col.b = 90;
    Mg10FxEmit(g.glow, &p, &v, 260.0f, 10.0f, 9, &col);
}

/* the way it wants to fly: at its hero, a little beside him from the outer guns, ahead of him when he runs */
static f32 BillAim(BILL *b)
{
    MG10HERO *h = &mg10Hero[b->target];
    f32 dx = (1 - b->gun) * h->f[0], lead = 0.0f;

    if (h->f[0] < 50.0f) {
        lead = (h->pos.z - b->pos.z) * 0.5f;
        lead = lead < 0.0f ? 0.0f : lead;
    }
    return atan2f(h->pos.x - (b->pos.x + dx), h->pos.z - (b->pos.z - lead)) * 57.29578f;
}

static void BillTurn(BILL *b)
{
    static s16 middle; /* the middle one of a fever salvo hunts when the left one does */
    f32 to, side;

    if (b->target > 3 || mg10Hero[b->target].out) {
        return;
    }
    if (!b->fever) {
        if (b->pos.z >= -1100.0f) {
            b->yaw = Mg10Clamp(Mg10Turn(b->yaw, BillAim(b), TURN_MAX), -75.0f, 75.0f);
        }
        return;
    }
    if (b->gun == 0 && b->fever < 3) {
        middle = 0;
    }
    if (b->pos.z < -1200.0f) {
        return;
    }
    if (b->fever == 1) {
        b->fever = 2;
    }
    if (b->fever == 2) {
        if (b->gun == 1) {
            b->fever = middle ? 3 : 2;
            return;
        }
        side = 10.0f + 20.0f * Mg10Clamp((mg10Hero[b->target].pos.z + 250.0f) / 500.0f, 0.0f, 1.0f);
        to = b->gun == 0 ? -side : side;
        b->yaw = Mg10Turn(b->yaw, to, TURN_FEVER);
        if (fabsf(b->yaw - to) < 0.1f) {
            b->fever = 3;
            middle |= b->gun == 0;
        }
        return;
    }
    b->yaw = Mg10Clamp(Mg10Turn(b->yaw, BillAim(b), TURN_FEVER), -75.0f, 75.0f);
}

static void HeroHit(MG10HERO *h, BILL *b);

static void BillsFrame(void)
{
    GXColor col = { 190, 190, 195, 150 };
    HuVecF p, v;
    MG10HERO *h;
    BILL *b, *c;
    s32 i, k;
    f32 x, z;

    for (i = 0; i < BILLS; i++) {
        b = &g.bill[i];
        if (!b->on) {
            continue;
        }
        BillTurn(b);
        b->pos.x += sinf(b->yaw * RAD) * BILL_SPEED;
        b->pos.z += cosf(b->yaw * RAD) * BILL_SPEED;
        if (b->mdl >= 0) {
            Hu3DModelPosSetV(b->mdl, &b->pos);
            Hu3DModelRotSet(b->mdl, 0.0f, b->yaw, 6.0f * sinf(mg10.count * 0.3f + i));
        }
        if ((mg10.count + i) % 3 == 0) {
            p.x = b->pos.x - sinf(b->yaw * RAD) * 60.0f;
            p.y = b->pos.y + 10.0f;
            p.z = b->pos.z - cosf(b->yaw * RAD) * 60.0f;
            v.x = v.z = 0.0f;
            v.y = 0.6f;
            Mg10FxEmit(g.smoke, &p, &v, 34.0f, 1.2f, 20, &col);
        }
        if (fabsf(b->pos.x) > GONE || fabsf(b->pos.z) > GONE) {
            BillEnd(b, -1);
        }
        else if (fabsf(b->pos.x) >= SIDE_X && fabsf(b->pos.z) <= SIDE_Z) {
            BillEnd(b, M1009_SE_HIT_FENCE);
        }
    }
    for (i = 0; i < BILLS; i++) {
        b = &g.bill[i];
        for (k = i + 1; b->on && k < BILLS; k++) {
            c = &g.bill[k];
            x = b->pos.x - c->pos.x;
            z = b->pos.z - c->pos.z;
            if (c->on && x * x + z * z < HIT_R * HIT_R) {
                BillEnd(c, -1);
                BillEnd(b, M1009_SE_HIT_BULLET);
            }
        }
        for (k = 0; b->on && k < 4; k++) {
            h = &mg10Hero[k];
            x = b->pos.x - h->pos.x;
            z = b->pos.z - h->pos.z;
            if (!h->out && x * x + z * z < HIT_R * HIT_R) {
                HeroHit(h, b);
                BillEnd(b, M1009_SE_HIT);
            }
        }
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void HeroHit(MG10HERO *h, BILL *b)
{
    HuVecF at = h->pos;
    f32 dx = h->pos.x - b->pos.x, dz = h->pos.z - b->pos.z, a;

    if (!g.play || h->state != ST_FREE) {
        return; /* he is still reeling from the last one */
    }
    a = atan2f(dx, dz) * 57.29578f;
    at.y += 200.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1009_SE_HEART);
    omVibrate(h->no, 20, 6, 6);
    h->n[0] = 0;
    h->f[0] = 0.0f;
    h->wait = 0;
    if (Mg10HeroHurt(h, DAMAGE)) {
        CharFXPlay(h->charNo, 0x121);
        Mg10Se(M1009_SE_THROWN);
        h->to.x = 0.0f;
        h->to.y = 54.0f;
        h->to.z = 25.0f;
        Mg10HeroMot(h, H_THROWN, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    h->to.x = sinf(a * RAD);
    h->to.z = cosf(a * RAD);
    h->f[3] = 6.0f; /* how far it pushes him is a guess: about 60 */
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

/* is a bill after him, or does a reel show him? */
static s32 Hunted(MG10HERO *h)
{
    s32 i;

    for (i = 0; i < REELS; i++) {
        if (!g.reel[i].turning && g.reel[i].target == h->no && (g.salvo == 0 || g.fever >= 0)) {
            return 1;
        }
    }
    for (i = 0; i < BILLS; i++) {
        if (g.bill[i].on && g.bill[i].target == h->no && g.bill[i].pos.z < h->pos.z) {
            return 1;
        }
    }
    return 0;
}

static void ComWay(MG10HERO *h, f32 x, f32 z, s32 frames)
{
    h->f[1] = x;
    h->f[2] = z;
    h->wait = frames;
}

/* the computer: it strolls about, stands, and runs from a bill it sees; the better ones run as soon as they are marked */
static void HeroCom(MG10HERO *h, f32 *x, f32 *z)
{
    static const s16 walk[5] = { 80, 75, 70, 65, 50 };
    static const s16 stand[5][2] = { { 90, 30 }, { 70, 20 }, { 40, 10 }, { 20, 10 }, { 10, 10 } };
    static const s8 flee[5][2] = { { 15, 5 }, { 10, 3 }, { 7, 3 }, { 4, 2 }, { 3, 1 } };
    static const f32 sees[5] = { 150.0f, 200.0f, 250.0f, 350.0f, 400.0f };
    static const f32 share[5] = { 0.9f, 0.8f, 0.75f, 0.7f, 0.6f };
    s32 l = Mg10HeroLevel(h), i;
    f32 dx, dz, d, near = sees[l], side;
    BILL *b, *worst = NULL;

    for (i = 0; i < BILLS; i++) {
        b = &g.bill[i];
        dx = h->pos.x - b->pos.x;
        dz = h->pos.z - b->pos.z;
        d = sqrtf(dx * dx + dz * dz);
        if (b->on && d < near && dx * sinf(b->yaw * RAD) + dz * cosf(b->yaw * RAD) > -30.0f) {
            near = d;
            worst = b;
        }
    }
    h->wait--;
    if (l >= 3 && g.fever == h->no) { /* into the far corner, and out of it when they are close */
        side = h->pos.x < 0.0f ? -1.0f : 1.0f;
        if (worst != NULL) {
            side = -side;
        }
        if (h->wait <= 0) {
            ComWay(h, side, h->pos.z > -240.0f ? -0.5f : 0.0f, 6);
        }
    }
    else if (worst != NULL && l >= 1) {
        if (h->wait <= 0 || h->n[3] != 2) { /* across its way, to the side he is on already */
            dx = h->pos.x - worst->pos.x;
            dz = h->pos.z - worst->pos.z;
            d = dx * cosf(worst->yaw * RAD) - dz * sinf(worst->yaw * RAD);
            side = d < 0.0f ? -1.0f : 1.0f;
            if (h->pos.x * side > LIMIT_X - 100.0f) {
                side = -side;
            }
            ComWay(h, side * cosf(worst->yaw * RAD), -side * sinf(worst->yaw * RAD), flee[l][0] + Dice(flee[l][1] + 1));
            h->n[3] = 2;
        }
    }
    else if (l >= 3 && Hunted(h)) {
        if (h->wait <= 0 || h->n[3] != 3) {
            side = h->pos.x < 0.0f ? 1.0f : -1.0f;
            if (fabsf(h->pos.x) < 500.0f && h->n[3] == 3) {
                side = h->f[1] < 0.0f ? -1.0f : 1.0f;
            }
            ComWay(h, side, h->pos.z > -200.0f ? -0.4f : 0.0f, 20);
            h->n[3] = 3;
        }
    }
    else if (h->wait <= 0) {
        if (h->n[3] != 1) {
            dx = Between(-1.0f, 1.0f) * LIMIT_X * share[l] - h->pos.x;
            dz = Between(-1.0f, 1.0f) * LIMIT_Z * share[l] - h->pos.z;
            d = sqrtf(dx * dx + dz * dz) + 1.0f;
            ComWay(h, 0.5f * dx / d, 0.5f * dz / d, (s32)Mg10Clamp(d / 5.0f, 1.0f, walk[l] + Dice(21)));
            h->n[3] = 1;
        }
        else {
            ComWay(h, 0.0f, 0.0f, stand[l][0] + Dice(stand[l][1] + 1));
            h->n[3] = 0;
        }
    }
    *x = h->f[1];
    *z = h->f[2];
}

static void HeroFree(MG10HERO *h)
{
    static const GXColor grey = { 200, 200, 215, 110 };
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
        h->n[0] = 0;
        h->f[0] = 0.0f;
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
    else {
        h->n[0]++;
        h->f[0] = Mg10Clamp(h->f[0] + 0.7f, 0.0f, 50.0f);
        if (h->now == H_RUN || h->now == H_WALK || h->now == H_FRONT || h->now == H_BACK) {
            Mg10HeroMot(h, H_IDLE, -1, 1.0f);
        }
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
                h->n[3] = 0;
                h->wait = 0;
                Mg10HeroState(h, ST_FREE);
            }
            break;
        case ST_THROWN: /* off the train, towards the camera */
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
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
    if (h->state == ST_FREE || h->state == ST_HIT || h->state == ST_END) {
        h->pos.x = Mg10Clamp(h->pos.x, -LIMIT_X, LIMIT_X);
        h->pos.z = Mg10Clamp(h->pos.z, -LIMIT_Z, LIMIT_Z);
        h->pos.y = FLOOR_Y;
    }
}

/* the red ring under who is hunted */
static void MarkFrame(void)
{
    MG10HERO *h;
    s32 i, k, on;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        on = 0;
        for (k = 0; k < BILLS; k++) {
            on |= g.bill[k].on && g.bill[k].target == i && g.bill[k].round == g.round;
        }
        for (k = 0; k < REELS; k++) {
            on |= g.play && !g.reel[k].turning && g.reel[k].target == i && (g.salvo < 60 || g.fever >= 0);
        }
        h->n[1] = on ? 30 : h->n[1] - (h->n[1] > 0);
        if (h->out) {
            h->n[1] = 0;
        }
        if (h->n[1] > 0) {
            if (h->n[2] == 0) {
                Mg10Se(M1009_SE_LOCK);
            }
            h->n[2] = h->n[2] < 10 ? h->n[2] + 1 : 10;
        }
        else if (h->n[2] > 0) {
            h->n[2]--;
        }
        if (g.mark[i] < 0) {
            continue;
        }
        ModelShow(g.mark[i], h->n[2] > 0);
        Hu3DModelTPLvlSet(g.mark[i], h->n[2] * 0.1f);
        Hu3DModelPosSet(g.mark[i], h->pos.x, FLOOR_Y + 3.0f, h->pos.z);
        Hu3DModelRotSet(g.mark[i], 0.0f, 2.0f * mg10.count, 0.0f);
    }
}

/* ---- the train and the land ---------------------------------------------------------------------------------- */
static f32 Wrap(f32 v, f32 low, f32 round)
{
    return v < low ? v + round : v;
}

static void LandFrame(void)
{
    s32 i, opening = mg10.count < 340;
    f32 a = 1.0f - FAR_SCALE, x, ex, ey, ez;
    HuVecF eye;

    eye = Hu3DCamera[0].pos;
    ex = eye.x * a;
    ey = eye.y * a + g.up * FAR_SCALE;
    ez = eye.z * a;
    g.railX -= BRIDGE_SPEED;
    g.railX = Wrap(g.railX, -4000.0f, 4000.0f);
    for (i = 0; i < 6; i++) {
        Put(g.rail[i], -4000.0f + g.railX + 4000.0f * (i % 3), -1140.0f, i < 3 ? -1700.0f : 0.0f);
    }
    g.landX = Wrap(g.landX - (opening ? 90.0f : 30.0f), -20000.0f, 20000.0f);
    g.land2X = Wrap(g.land2X - (opening ? 45.0f : 15.0f), -20000.0f, 20000.0f);
    for (i = 0; i < 5; i++) {
        x = -40000.0f + g.landX + 20000.0f * i;
        Put(g.land[i], ex + x * FAR_SCALE, ey - 12000.0f * FAR_SCALE, ez - 50000.0f * FAR_SCALE);
    }
    for (i = 0; i < 3; i++) {
        x = -20000.0f + g.land2X + 20000.0f * i;
        Put(g.land[5 + i], ex + x * FAR_SCALE, ey - 13500.0f * FAR_SCALE, ez - 60000.0f * FAR_SCALE);
    }
    Put(g.volcano, ex + (g.play || mg10.count > OPENING_END ? -25800.0f : -25500.0f) * FAR_SCALE, ey - 8500.0f * FAR_SCALE, ez - 38200.0f * FAR_SCALE);
    Put(g.sky, ex, eye.y * a, ez);
    if (mg10.count > 360) {
        g.towerX -= 2.5f * BRIDGE_SPEED;
        g.towerX = Wrap(g.towerX, -8000.0f, 16000.0f);
        Put(g.tower, g.towerX, -3200.0f, -15000.0f);
    }
}

static void TrainFrame(void)
{
    HuVecF p, v;
    GXColor col = { 160, 150, 170, 170 };
    f32 step;
    s32 i, t;

    for (i = 0; i < 2; i++) { /* the carriages sway beside each other */
        step = Mg10Clamp(g.swayTo[i] - g.sway[i], -CARRY, CARRY);
        g.sway[i] += step;
        if (i == 0) {
            for (t = 0; t < 4; t++) {
                mg10Hero[t].pos.x += mg10Hero[t].out ? 0.0f : step;
            }
        }
        if (fabsf(g.swayTo[i] - g.sway[i]) < 0.01f) {
            g.swayTo[i] = g.swayTo[i] > 0.0f ? -Between(0.0f, SWAY) : Between(0.0f, SWAY);
        }
    }
    Put(g.car, g.sway[0], 0.0f, 0.0f);
    Put(g.slot, TrainX(), SLOT_Y, SLOT_Z);
    Put(g.engine, TrainX(), SLOT_Y, SLOT_Z);
    if (g.handle >= 0) {
        Hu3DModelPosSet(g.handle, TrainX() + 2476.0f, SLOT_Y + 105.0f, SLOT_Z + 316.0f);
        Hu3DModelRotSet(g.handle, 0.0f, 0.0f, g.lever);
    }
    ModelShow(g.engine, mg10.count < OPENING_END); /* later it is out of the picture */
    ModelShow(g.handle, mg10.count < OPENING_END);
    if (mg10.count < OPENING_END && mg10.count % 5 == 0) { /* its chimney; place and look are a guess */
        p.x = TrainX() + 3750.0f;
        p.y = SLOT_Y + 640.0f;
        p.z = SLOT_Z;
        v.x = -9.0f;
        v.y = Between(5.0f, 9.0f);
        v.z = 0.0f;
        Mg10FxEmit(g.smoke, &p, &v, 160.0f, 5.0f, 40, &col);
    }
    if (mg10.count % 6 == 0) { /* sparks from the wheels */
        p.x = TrainX() + (Dice(2) ? -1100.0f : 1100.0f);
        p.y = -560.0f;
        p.z = SLOT_Z + 380.0f;
        for (i = 0; i < 3; i++) {
            v.x = Between(-26.0f, -10.0f);
            v.y = Between(2.0f, 12.0f);
            v.z = Between(-2.0f, 5.0f);
            col.r = 255;
            col.g = 190;
            col.b = 80;
            col.a = 255;
            Mg10FxEmit(g.spark, &p, &v, 26.0f, -0.8f, 20, &col);
        }
    }
    /* the camera jumps with the rails */
    t = ++g.jolt % 90;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    if (t < 6) {
        step = (t < 3 ? t : 6 - t) / 3.0f;
        mg10CamAdd.x = -3.0f * step;
        mg10CamAdd.y = 6.0f * step;
        mg10CamAdd.z = -8.0f * step;
    }
    else if (t >= 45 && t < 49) {
        step = (t < 47 ? t - 45 : 49 - t) / 2.0f;
        mg10CamAdd.x = -step;
        mg10CamAdd.y = 3.0f * step;
        mg10CamAdd.z = -4.0f * step;
    }
}

/* three hot lights over the machine while all reels are equal */
static void FeverFrame(void)
{
    GXColor col = { 255, 40, 30, 200 };
    HuVecF p, v;

    if (g.fever < 0 || g.salvo % 8 != 1) {
        return;
    }
    v.x = v.y = v.z = 0.0f;
    p.x = TrainX() + (g.salvo / 8 % 3 - 1) * REEL_X;
    p.y = REEL_Y + 40.0f;
    p.z = FRAME_Z + 60.0f;
    Mg10FxEmit(g.glow, &p, &v, 420.0f, 4.0f, 16, &col);
}

/* for the app. 0: seconds, bit 6 the computer plays him. 1: bits 0-2 the reels that can be stopped, bits 4-7 the heroes who are
 * in. 2 and 3: the face in the middle of each reel, three bits each, 7 = none; bit 7 of 3: all equal */
static void Info(void)
{
    s32 i, can = 0, face[REELS];
    REEL *r;

    for (i = 0; i < REELS; i++) {
        r = &g.reel[i];
        can |= g.play && r->turning == 1 && g.salvo == 0 ? 1 << i : 0;
        face[i] = r->turning ? 7 : r->order[r->face];
    }
    BowserModeLiveInfo(0, Mg10TimerSec() | (mg10Bk.com ? 64 : 0));
    BowserModeLiveInfo(1, can | (Mg10HeroMask() << 4));
    BowserModeLiveInfo(2, face[0] | (face[1] << 3));
    BowserModeLiveInfo(3, face[2] | (g.fever >= 0 ? 128 : 0));
}

static void Frame(void)
{
    s32 i;

    TrainFrame();
    if (g.play) {
        BowserPlay();
    }
    ReelFrame();
    SalvoFrame();
    FeverFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    Mg10HeroPush(HERO_R);
    BillsFrame();
    MarkFrame();
    LandFrame();
    if (mg10.mode) {
        Info();
    }
}

/* ---- setup --------------------------------------------------------------------------------------------------- */
static void ReelsCreate(void)
{
    /* who is where on the second and third reel: one of four ways */
    static const u8 order[4][FACES] = { { 0, 1, 3, 2 }, { 0, 2, 1, 3 }, { 0, 2, 3, 1 }, { 0, 3, 1, 2 } };
    static const u8 last[FACES] = { 0, 3, 2, 1 };
    static const s8 face[10] = { 0, 1, 2, 6, 4, 11, 3, 5, 8, 7 }; /* MP10WHO_ -> picture */
    s16 tile[4], frame, gun, shutter, who;
    ANIMDATA *faces = Mg10Anim(M1009_DATA_FACES), *own;
    s32 i, k, way = Dice(4);
    REEL *r;

    for (i = 0; i < 4; i++) {
        tile[i] = Mg10Model(M1009_DATA_TILE);
        who = Mp10MotWho(mg10Hero[i].charNo);
        g.face[i] = -1;
        g.mp10Face[i] = who >= 0 && who < 10 && faces != NULL ? face[who] : -1;
        if (tile[i] < 0) {
            continue;
        }
        if (g.mp10Face[i] >= 0) {
            g.face[i] = Hu3DAnimCreate(faces, tile[i], "face");
            Hu3DAnimBankSet(g.face[i], g.mp10Face[i]);
        }
        else {
            own = Mg10Anim(DATA_MAKE_NUM(DATADIR_MGCONST, 56 + mg10Hero[i].charNo)); /* the guest's own, as in the hearts' plate */
            if (own != NULL) {
                g.face[i] = Hu3DAnimCreate(own, tile[i], "face");
            }
        }
        Hu3DModelLayerSet(tile[i], 2);
    }
    frame = Mg10Model(M1009_DATA_FRAME);
    gun = Mg10Model(M1009_DATA_GUN);
    shutter = Mg10Model(M1009_DATA_SHUTTER);
    for (i = 0; i < REELS; i++) {
        r = &g.reel[i];
        r->frame = i ? Again(frame) : frame;
        r->gun = i ? Again(gun) : gun;
        r->shutter = i ? Again(shutter) : shutter;
        r->target = 4;
        for (k = 0; k < FACES; k++) {
            r->order[k] = i == 0 ? k : (i == 1 ? order[way][k] : last[k]);
            r->tile[k] = i ? Again(tile[r->order[k]]) : tile[k];
            if (r->tile[k] >= 0) {
                Hu3DModelLayerSet(r->tile[k], 2);
            }
        }
    }
}

static void Setup(void)
{
    static const f32 x[4] = { -300.0f, -100.0f, 100.0f, 300.0f };
    s16 mdl, rail, land, land2;
    MG10HERO *h;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.loop = -1;
    g.fever = -1;
    g.train = START_X;
    g.lever = -60.0f;
    g.towerX = 8000.0f;
    g.up = 5000.0f;
    g.swayTo[0] = 12.0f;
    g.swayTo[1] = -12.0f;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    g.sky = Mg10Model(M1009_DATA_SKY);
    land = Mg10Model(M1009_DATA_LAND);
    land2 = Mg10Model(M1009_DATA_LAND2);
    for (i = 0; i < 8; i++) {
        g.land[i] = i == 0 ? land : (i == 5 ? land2 : Again(i < 5 ? land : land2));
        if (g.land[i] >= 0) {
            Hu3DModelScaleSet(g.land[i], FAR_SCALE, FAR_SCALE, FAR_SCALE);
            Hu3DModelLayerSet(g.land[i], 0);
        }
    }
    g.volcano = Mg10Model(M1009_DATA_VOLCANO);
    if (g.volcano >= 0) {
        Hu3DModelScaleSet(g.volcano, 1.2f * FAR_SCALE, 1.2f * FAR_SCALE, 1.2f * FAR_SCALE);
        Hu3DModelLayerSet(g.volcano, 0);
    }
    if (g.sky >= 0) {
        Hu3DModelScaleSet(g.sky, FAR_SCALE, FAR_SCALE, FAR_SCALE);
        Hu3DModelLayerSet(g.sky, 0);
    }
    g.tower = Mg10Model(M1009_DATA_TOWER);
    if (g.tower >= 0) {
        Hu3DModelRotSet(g.tower, -8.0f, 0.0f, 0.0f);
        Hu3DModelPosSet(g.tower, 0.0f, -20000.0f, 0.0f);
    }
    rail = Mg10Model(M1009_DATA_RAIL);
    for (i = 0; i < 6; i++) {
        g.rail[i] = i ? Again(rail) : rail;
    }
    g.car = Mg10Model(M1009_DATA_CAR);
    g.slot = Mg10Model(M1009_DATA_SLOT);
    g.engine = Mg10Model(M1009_DATA_ENGINE);
    g.handle = Mg10Model(M1009_DATA_HANDLE);
    mdl = Mg10Model(M1009_DATA_BULLET);
    for (i = 0; i < BILLS; i++) {
        g.bill[i].mdl = i ? Again(mdl) : mdl;
        ModelShow(g.bill[i].mdl, 0);
    }
    mdl = Mg10Model(M1009_DATA_MARK);
    for (i = 0; i < 4; i++) {
        g.mark[i] = i ? Again(mdl) : mdl;
        ModelShow(g.mark[i], 0);
        if (g.mark[i] >= 0) {
            Hu3DModelLayerSet(g.mark[i], 3);
        }
    }
    Mg10CamFile(M1009_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.smoke = Mg10FxCreate(Mg10Anim(M1009_DATA_SMOKE), 0, 120, 0);
    g.fire = Mg10FxCreate(Mg10Anim(M1009_DATA_FIRE), 0, 60, 1);
    g.spark = Mg10FxCreate(Mg10Anim(M1009_DATA_SPARK), 0, 50, 1);
    g.glow = Mg10FxCreate(Mg10Anim(M1009_DATA_GLOW), 0, 16, 1);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = x[i];
        h->pos.y = FLOOR_Y;
        h->yaw = h->rot.y = 180.0f;
        Mg10HeroState(h, ST_FREE);
    }
    ReelsCreate();
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 0.9f);
    mg10Bk.pos.x = START_X + 1784.0f;
    mg10Bk.pos.y = SLOT_Y - 258.0f;
    mg10Bk.pos.z = SLOT_Z - 100.0f;
    mg10Bk.rot.y = 90.0f; /* he looks at the lever; a guess */
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
    TrainFrame();
    ReelFrame();
    LandFrame();
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
/* the train's place every ten frames, metres */
static const f32 trainKey[33] = { -47.21f, -45.83f, -44.28f, -42.59f, -40.82f, -39.01f, -37.2f, -35.45f, -33.8f, -32.29f, -30.98f, -29.91f, -29.03f, -28.3f, -27.69f, -27.18f,
    -26.75f, -26.4f, -26.09f, -25.81f, -25.54f, -25.27f, -24.97f, -23.89f, -21.75f, -18.83f, -15.4f, -11.75f, -8.16f, -4.91f, -2.28f, -0.55f, 0.0f };

static void Opening(void)
{
    s32 i, k;
    f32 t;

    Mg10CamPlay(0, 0);
    for (i = 0; i <= OPENING_END; i++) {
        k = i / 10;
        t = (i % 10) * 0.1f;
        g.train = k >= 32 ? 0.0f : MG10_M * (trainKey[k] + (trainKey[k + 1] - trainKey[k]) * t);
        mg10Bk.pos.x = TrainX() + 1784.0f + (i > 319 ? 5.0f * (i - 319) : 0.0f);
        g.up = i < 360 ? 5000.0f : 5000.0f * (1.0f - Mg10Clamp((i - 360) / 90.0f, 0.0f, 1.0f));
        if (i >= 105 && i < 111) {
            g.lever += 10.0f; /* he pulls it, and it goes back */
        }
        if (i >= 115 && i < 121) {
            g.lever -= 10.0f;
        }
        switch (i) {
            case 4:
                Mg10Se(M1009_SE_TRAIN_OP);
                break;
            case 70:
                Mg10BowserMot(MP10BK_SLT_LEVER00, MP10BK_IDLE00, 30, 0);
                break;
            case 96:
                Mg10Se(M1009_SE_READY_V);
                break;
            case 105:
                Mg10Se(M1009_SE_LEVER_DOWN);
                break;
            case 115:
                Mg10Se(M1009_SE_LEVER_UP);
                break;
            case 156:
                Mg10Se(M1009_SE_OPEN);
                break;
            case 190:
                Mg10Se(M1009_SE_START);
                ReelsStart(0);
                break;
            case 200:
                ReelsStart(1);
                break;
            case 210:
                ReelsStart(2);
                break;
            case 400:
                Mg10BowserShow(0);
                break;
        }
        HuPrcVSleep();
    }
}

static void Play(void)
{
    ComFirstWait();
    g.comTime += 50;
    Mg10TimerSet(SECONDS);
    g.play = 1;
    while (mg10.timer != 0 && Mg10HeroAlive() > 0) {
        HuPrcVSleep();
    }
    g.play = 0;
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i, k, se = M1009_SE_HIT_BULLET;

    for (i = 0; i < BILLS; i++) {
        if (g.bill[i].on) {
            BillEnd(&g.bill[i], se);
            se = M1009_SE_HIT_FENCE;
        }
    }
    if (g.loop >= 0) {
        for (i = 0; i < REELS; i++) {
            g.reel[i].turning = 0;
        }
    }
    if (Mg10HeroAlive() == 0) {
        Mg10Se(M1009_SE_B_V_LAUGH);
        for (i = 0; i < 90; i++) {
            HuPrcVSleep();
        }
        return;
    }
    Mg10Se(M1009_SE_B_V_CHAGRIN);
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

static const MG10DEF def = { 9, MP10MUS_K_004_RND_2, M1009_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
