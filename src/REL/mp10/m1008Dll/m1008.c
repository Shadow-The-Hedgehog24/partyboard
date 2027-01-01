/* Roulette Rage (mg0k08 of Mario Party 10): Bowser puts three marks on the ring of his roulette table, spins it and stops it.
 * Fences come up between the six pockets, and a bomb falls into a pocket for every mark on its spot of the ring. Three
 * rounds. Numbers are those of MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1008_data.h"
#define Sleep Mp10Sleep

#define ROUNDS 3
#define MARKS 3
#define DAMAGE 3
#define PICK_TIME 600              /* for the marks and the push together */
#define SPIN_TIME 600
#define SPIN_LAST 10               /* in the last frames it can't be stopped any more */
#define STOP_TIME 30
#define FENCE_WAIT 30
#define FENCE_TIME 30
#define FENCE_LOW 75.0f
#define RING_IN 150.0f
#define RING_OUT 465.0f
#define POCKET_R 300.0f            /* the middle of a pocket */
#define HERO_R 45.0f               /* guess */
#define RUN_SPEED (600.0f / 60.0f)
#define GRAVITY (4900.0f / 3600.0f)
#define BOMB_HIGH 825.0f
#define BOMB_FALL (2500.0f / 3600.0f)
#define BOMB_R 100.0f
#define GROGGY_TIME 150
#define HOME_TIME 84
#define RAD 0.01745329f

enum { H_IDLE, H_READY, H_READY_L, H_SURPRISE, H_COLLIDE0, H_COLLIDE1, H_RUN, H_LOOK, H_HIT, H_GROGGY, H_GETUP, H_RELIEF, H_RELIEF_L, H_WRIGGLE, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_IDLE00, 0, 10, 1 },
    { MP10MOT_READY00A, 0, 15, 0 },
    { MP10MOT_READY00B, 0, 15, 1 },
    { MP10MOT_SURPRISE00, 0, 15, 0 },
    { MP10MOT_COLLIDE00, 4, 15, 0 },
    { MP10MOT_COLLIDE01, 4, 15, 0 },
    { MP10MOT_RUN00, 3, 4, 1 },
    { MP10MOT_LOOK00, 0, 15, 1 },
    { MP10MOT_HMR_DMG00, 4, 6, 0 },
    { MP10MOT_GROGGY01, 0, 15, 1 },
    { MP10MOT_GROGGY03, 0, 15, 0 },
    { MP10MOT_RELIEF00, 0, 15, 0 },
    { MP10MOT_RELIEF01, 0, 15, 1 },
    { MP10MOT_WRIGGLE00, 4, 15, 1 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_WHOOP01, MP10BK_LAUGH00, MP10BK_CHAGRINED00, MP10BK_RLT_READY00A, MP10BK_RLT_READY00B, MP10BK_RLT_ROT00,
    MP10BK_RLT_ROT01, MP10BK_RLT_STOP00A, MP10BK_RLT_STOP00B, MP10BK_RLT_LOOK00 };
static const s16 cues[] = M1008_CUES;

/* the sounds in the moves at the wheel: move, frame, sound */
static const s16 wheelCue[][3] = {
    { MP10BK_RLT_READY00A, 2, M1008_SE_GRAB1 }, { MP10BK_RLT_READY00A, 18, M1008_SE_GRAB_V }, { MP10BK_RLT_READY00A, 24, M1008_SE_GRAB2 },
    { MP10BK_RLT_ROT00, 14, M1008_SE_SPIN }, { MP10BK_RLT_ROT00, 15, M1008_SE_SPIN_V }, { MP10BK_RLT_ROT01, 15, M1008_SE_SPIN }, { MP10BK_RLT_ROT01, 15, M1008_SE_SPIN_V },
    { MP10BK_RLT_STOP00A, 3, M1008_SE_STOP_V }, { MP10BK_RLT_STOP00A, 10, M1008_SE_STOP },
};

enum { ST_OPENING, ST_SURPRISE, ST_BUMP, ST_GO, ST_WAIT, ST_FREE, ST_LOOK, ST_HIT, ST_GROGGY, ST_GETUP, ST_RELIEF, ST_THROWN, ST_GONE, ST_END };
enum { PH_NONE, PH_PICK, PH_PUSH, PH_SPIN };
enum { RING_STILL, RING_START, RING_TURN, RING_STOP };
enum { BOMB_OFF, BOMB_FALLS, BOMB_DONE };

/* what a hero keeps: f[2] speed up and down, to = speed while he flies or where he runs to.
 * A computer: (f[0], f[1]) angle and distance he runs to, n[0] he runs now, n[1] frames until he stops or goes on, wait
 * until he looks again where the marks are */

typedef struct {
    s16 mdl;
    s16 state;
    s16 pocket;
    s16 last;                      /* the last one of its pocket: the hard one */
    s32 delay;
    s32 no;
    f32 speed;
    HuVecF pos;
    HuVecF rot;
    HuVecF spin;
} BOMB;

static struct {
    s16 pad[6][MARKS + 1];         /* every spot of the ring with 0-3 marks */
    s16 ring;
    s16 fence;
    s16 mark[6];                   /* marks on spot k, that lies at k * 60 + rot degrees (0 = to the camera) */
    s16 marks;
    f32 rot;
    f32 rotFrom;
    f32 rotTo;
    s16 ringState;
    s16 dir;                       /* 1 = the near side goes to the right on the TV, -1 */
    s32 ringTime;
    s32 spinTime;
    s32 startWait;
    s32 turnSe;
    f32 total;                     /* degrees it would turn in all */
    f32 fenceUp;                   /* 0-1 */
    f32 fenceTo;
    BOMB bomb[MARKS];
    s16 bombNum;
    s16 hit;                       /* somebody was hit in this round */
    s16 round;
    s16 phase;
    s16 play;                      /* the heroes can run */
    s32 pickTime;
    s32 comTime;
    s8 comPick[MARKS];
    s16 comNum;
    s16 pushed;
    s16 stopNow;
    s16 cursor;                    /* the spot under the stick, -1 = he uses the app */
    s16 stickHeld;
    s16 cueMove;
    f32 cueTime;
    s16 glow;
    s32 homeTime;
    HuVecF homeEye;                /* how far the camera was from the view of the game */
    HuVecF homeTurn;
    HU3DPARTICLE *glowPar;
    s32 flash[MARKS];
    HuVecF flashPos[MARKS];
    MG10FX *fire;
    MG10FX *smoke;
    MG10FX *dust;
    MG10FX *spark;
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

/* the camera goes from where it is to the view of the game */
static void HomeFrame(void)
{
    f32 k = Mg10Ease((f32)--g.homeTime / HOME_TIME);

    mg10CamAdd.x = g.homeEye.x * k;
    mg10CamAdd.y = g.homeEye.y * k;
    mg10CamAdd.z = g.homeEye.z * k;
    mg10CamTurn.x = g.homeTurn.x * k;
    mg10CamTurn.y = g.homeTurn.y * k;
    mg10CamTurn.z = g.homeTurn.z * k;
}

static void CameraHome(void)
{
    static const HuVecF eye = { 0.0f, 975.0f, 1569.0f }, look = { 0.0f, 300.0f, 400.0f }; /* the last picture of move 2 */
    HU3DCAMERA *c = &Hu3DCamera[0];

    g.homeEye.x = c->pos.x - eye.x;
    g.homeEye.y = c->pos.y - eye.y;
    g.homeEye.z = c->pos.z - eye.z;
    g.homeTurn.x = c->target.x - look.x - g.homeEye.x;
    g.homeTurn.y = c->target.y - look.y - g.homeEye.y;
    g.homeTurn.z = c->target.z - look.z - g.homeEye.z;
    Mg10CamHold(2, 1);
    g.homeTime = HOME_TIME + 1;
    HomeFrame();
}

static s32 Six(s32 v)
{
    v %= 6;
    return v < 0 ? v + 6 : v;
}

static f32 Angle(f32 x, f32 z)
{
    return atan2f(x, z) * 57.29578f;
}

static s32 PocketAt(HuVecF *p)
{
    return Six((s32)floorf((Angle(p->x, p->z) + 30.0f) / 60.0f));
}

/* ---- the ring ------------------------------------------------------------------------------------------------ */
static void PadShow(void)
{
    s32 i, k;

    for (i = 0; i < 6; i++) {
        for (k = 0; k <= MARKS; k++) {
            if (g.pad[i][k] < 0) {
                continue;
            }
            if (g.mark[i] == k) {
                Hu3DModelDispOn(g.pad[i][k]);
                Hu3DModelRotSet(g.pad[i][k], 0.0f, g.rot + i * 60.0f - 180.0f, 0.0f); /* the file has the spot at the back */
            }
            else {
                Hu3DModelDispOff(g.pad[i][k]);
            }
        }
    }
}

/* marks on the spot of the ring that would lie at this pocket if it were stopped now */
static s32 MarksAt(s32 pocket)
{
    f32 step = g.rot / 60.0f;

    if (g.ringState == RING_TURN) {
        step = g.dir > 0 ? -floorf(-step) : floorf(step);
    }
    else if (g.ringState == RING_STOP) {
        step = g.rotTo / 60.0f;
    }
    return g.mark[Six(pocket - (s32)floorf(step + 0.5f))];
}

static void Mark(s32 spot)
{
    if (g.marks >= MARKS) {
        return;
    }
    g.mark[spot]++;
    g.marks++;
    Mg10Se(M1008_SE_MARK);
}

/* degrees = what it turns in the time, if nobody stops it */
static void RingStart(f32 degrees, s32 time)
{
    g.startWait = g.dir > 0 ? 16 : 18; /* until his hand moves it */
    g.rotFrom = g.rot;
    g.total = degrees * g.dir;
    g.spinTime = time;
    g.ringTime = 0;
    g.ringState = RING_START;
    Mg10BowserMot(g.dir > 0 ? MP10BK_RLT_ROT01 : MP10BK_RLT_ROT00, MP10BK_RLT_LOOK00, 15, 0);
}

static void RingEnd(void)
{
    g.rot = fmodf(g.rot, 360.0f);
    if (g.rot < 0.0f) {
        g.rot += 360.0f;
    }
    g.rot = floorf(g.rot / 60.0f + 0.5f) * 60.0f;
    g.ringState = RING_STILL;
    Mg10SeStop(g.turnSe);
    g.turnSe = -1;
}

static void RingBrake(void)
{
    if (g.ringState == RING_TURN) {
        g.rotFrom = g.rot;
        g.rotTo = (g.dir > 0 ? floorf(g.rot / 60.0f) + 1.0f : -floorf(-g.rot / 60.0f) - 1.0f) * 60.0f;
        g.ringTime = 0;
        g.ringState = RING_STOP;
    }
}

static void RingFrame(void)
{
    GXColor gold = { 255, 210, 90, 255 };
    HuVecF p, v;
    f32 a, e;
    s32 i;

    switch (g.ringState) {
        case RING_START:
            if (++g.ringTime >= g.startWait) {
                g.ringTime = 0;
                g.ringState = RING_TURN;
                g.turnSe = Mg10Se(M1008_SE_TURN);
            }
            break;
        case RING_TURN:
            g.ringTime++;
            g.rot = g.rotFrom + g.total * g.ringTime / g.spinTime;
            if (g.ringTime >= g.spinTime) {
                RingEnd();
            }
            break;
        case RING_STOP:
            g.ringTime++;
            g.rot = g.rotFrom + (g.rotTo - g.rotFrom) * sinf(g.ringTime * 1.5707963f / STOP_TIME);
            if (g.ringTime >= STOP_TIME) {
                g.rot = g.rotTo;
                RingEnd();
            }
            break;
    }
    if (g.ringState >= RING_TURN) {
        for (i = 0; i < 2; i++) { /* sparks fly under its edge */
            a = Between(-80.0f, 80.0f) * RAD;
            p.x = 735.0f * sinf(a);
            p.y = -45.0f;
            p.z = 735.0f * cosf(a);
            v.x = g.dir * 9.0f * cosf(a) + 5.0f * sinf(a);
            v.y = Between(-2.0f, 7.0f);
            v.z = -g.dir * 9.0f * sinf(a) + 5.0f * cosf(a);
            Mg10FxEmit(g.spark, &p, &v, Between(14.0f, 26.0f), -0.6f, 14 + (frand() & 7), &gold);
        }
    }
    if (g.ring >= 0) {
        Hu3DModelRotSet(g.ring, 0.0f, g.rot, 0.0f);
    }
    PadShow();
    /* the fences between the pockets */
    if (g.fenceUp != g.fenceTo) {
        g.fenceUp = Mg10Clamp(g.fenceUp + (g.fenceTo > g.fenceUp ? 1.0f : -1.0f) / FENCE_TIME, 0.0f, 1.0f);
        if (g.fenceTo > 0.0f) {
            GXColor white = { 235, 235, 235, 170 };

            for (i = 0; i < 6; i++) {
                a = (30.0f + 60.0f * i) * RAD;
                e = Between(RING_IN, RING_OUT);
                p.x = e * sinf(a) + Between(-20.0f, 20.0f);
                p.y = 10.0f;
                p.z = e * cosf(a) + Between(-20.0f, 20.0f);
                v.x = Between(-2.0f, 2.0f);
                v.y = 1.5f;
                v.z = Between(-2.0f, 2.0f);
                Mg10FxEmit(g.dust, &p, &v, 50.0f, 1.5f, 24, &white);
            }
        }
    }
    if (g.fence >= 0) {
        Hu3DModelPosSet(g.fence, 0.0f, FENCE_LOW * (Mg10Ease(g.fenceUp) - 1.0f), 0.0f);
    }
}

/* ---- the bombs ----------------------------------------------------------------------------------------------- */
static void BombsStart(void)
{
    static const s32 wait[MARKS] = { 0, 6, 12 };
    static const s8 order[6] = { 0, 1, 5, 2, 4, 3 }; /* the pockets from the camera to the back */
    BOMB *b;
    f32 a;
    s32 i, k, n = 0, more = 0;

    for (i = 0; i < 6; i++) {
        for (k = 0; k < MarksAt(order[i]) && n < MARKS; k++) {
            b = &g.bomb[n];
            more += k > 0 ? 24 : 0; /* one after the other in the same pocket */
            a = order[i] * 60.0f * RAD;
            b->state = BOMB_FALLS;
            b->pocket = order[i];
            b->last = k == MarksAt(order[i]) - 1;
            b->delay = wait[n] + more;
            b->no = n;
            b->speed = 0.0f;
            b->pos.x = POCKET_R * sinf(a) + Between(-50.0f, 50.0f);
            b->pos.y = BOMB_HIGH;
            b->pos.z = POCKET_R * cosf(a) + Between(-50.0f, 50.0f);
            b->rot.x = b->rot.y = b->rot.z = 0.0f;
            b->spin.x = Between(-0.75f, 0.0f);
            b->spin.y = Between(-0.75f, 0.75f);
            b->spin.z = Between(-0.75f, 0.75f);
            n++;
        }
    }
    g.bombNum = n;
}

static void HeroBoom(MG10HERO *h, BOMB *b)
{
    HuVecF at = h->pos;
    s32 n = h->hearts < DAMAGE ? h->hearts : DAMAGE;
    f32 d;

    at.y += 180.0f;
    Mg10Popup(&at, h->no, -n);
    omVibrate(h->no, 20, 6, 6);
    g.hit = 1;
    if (Mg10HeroHurt(h, n)) { /* up and away */
        CharFXPlay(h->charNo, 0x121);
        h->to = h->pos;
        h->to.y += 500.0f;
        d = sqrtf(h->to.x * h->to.x + h->to.y * h->to.y + h->to.z * h->to.z);
        d = 2500.0f / 60.0f / (d < 1.0f ? 1.0f : d);
        h->to.x *= d;
        h->to.y *= d;
        h->to.z *= d;
        Mg10HeroMot(h, H_WRIGGLE, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    h->yaw = Angle(b->pos.x - h->pos.x, b->pos.z - h->pos.z);
    h->f[2] = (b->last ? 2000.0f : 1000.0f) / 60.0f;
    h->to.x = -sinf(h->yaw * RAD) * 2.0f; /* guess: a little to the side, the fences keep him in */
    h->to.z = -cosf(h->yaw * RAD) * 2.0f;
    h->now = -1;
    Mg10HeroMot(h, H_HIT, -1, 1.0f);
    Mg10HeroState(h, ST_HIT);
}

static void Boom(BOMB *b)
{
    GXColor col;
    HuVecF p, v;
    s32 i;

    b->state = BOMB_DONE;
    if (b->mdl >= 0) {
        Hu3DModelDispOff(b->mdl);
    }
    Mg10Se(M1008_SE_BOOM);
    Mg10Quake(27, 25.0f);
    g.flash[b->no] = 24;
    g.flashPos[b->no] = b->pos;
    for (i = 0; i < 26; i++) {
        f32 a = Between(0.0f, 6.2831853f), r = Mg10Rand();

        p.x = b->pos.x + 60.0f * r * sinf(a);
        p.y = Between(20.0f, 120.0f);
        p.z = b->pos.z + 60.0f * r * cosf(a);
        v.x = 9.0f * r * sinf(a);
        v.y = Between(2.0f, 15.0f);
        v.z = 9.0f * r * cosf(a);
        if (i < 14) {
            col.r = 255;
            col.g = 130 + (frand() & 63);
            col.b = 40;
            col.a = 230;
            Mg10FxEmit(g.fire, &p, &v, Between(90.0f, 170.0f), 5.0f, 20 + (frand() & 7), &col);
        }
        else {
            col.r = col.g = col.b = 70 + (frand() & 31);
            col.a = 190;
            v.y *= 0.6f;
            Mg10FxEmit(g.smoke, &p, &v, Between(90.0f, 150.0f), 4.0f, 40 + (frand() & 15), &col);
        }
    }
    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out && PocketAt(&mg10Hero[i].pos) == b->pocket) {
            HeroBoom(&mg10Hero[i], b);
        }
    }
}

static s32 BombsFrame(void)
{
    static const s16 drop[MARKS] = { M1008_SE_DROP1, M1008_SE_DROP2, M1008_SE_DROP3 };
    GXColor gold = { 255, 220, 120, 255 };
    HU3DPARTICLEDATA *d;
    BOMB *b;
    HuVecF p, v;
    s32 i, busy = 0;

    for (i = 0; i < MARKS; i++) {
        b = &g.bomb[i];
        if (g.glowPar != NULL) { /* the light of the explosion */
            d = &g.glowPar->data[i];
            d->scale = 0.0f;
            if (g.flash[i] > 0) {
                d->pos = g.flashPos[i];
                d->scale = 700.0f - 12.0f * g.flash[i];
                d->color.r = 255;
                d->color.g = 180;
                d->color.b = 90;
                d->color.a = g.flash[i] * 9;
                d->cameraBit = HU3D_CAM0;
                g.flash[i]--;
            }
        }
        if (b->state != BOMB_FALLS) {
            continue;
        }
        busy = 1;
        if (b->delay > 0) {
            b->delay--;
            continue;
        }
        if (b->speed == 0.0f) {
            Mg10Se(drop[b->no]);
            if (b->mdl >= 0) {
                Hu3DModelDispOn(b->mdl);
            }
        }
        b->speed += BOMB_FALL;
        b->pos.y -= b->speed;
        if (b->pos.y <= BOMB_R + b->speed) {
            b->pos.y = BOMB_R;
            Boom(b);
            continue;
        }
        b->rot.x += b->spin.x;
        b->rot.y += b->spin.y;
        b->rot.z += b->spin.z;
        if (b->mdl >= 0) {
            Hu3DModelPosSetV(b->mdl, &b->pos);
            Hu3DModelRotSetV(b->mdl, &b->rot);
        }
        p = b->pos; /* its fuse burns */
        p.y += 135.0f;
        v.x = Between(-3.0f, 3.0f);
        v.y = Between(1.0f, 6.0f);
        v.z = Between(-3.0f, 3.0f);
        Mg10FxEmit(g.spark, &p, &v, 30.0f, -1.5f, 12, &gold);
    }
    return busy;
}

/* ---- Bowser -------------------------------------------------------------------------------------------------- */
static void WheelCues(void)
{
    s32 i;
    f32 t = Mg10BowserFrame();

    if (g.cueMove != mg10Bk.now || t < g.cueTime) {
        g.cueMove = mg10Bk.now;
        g.cueTime = -1.0f;
    }
    for (i = 0; i < (s32)(sizeof(wheelCue) / sizeof(wheelCue[0])); i++) {
        if (wheelCue[i][0] == g.cueMove && g.cueTime < wheelCue[i][1] && t >= wheelCue[i][1]) {
            Mg10Se(wheelCue[i][2]);
        }
    }
    g.cueTime = t;
}

static void ComNew(void)
{
    static const s8 table[5][2][MARKS] = { { { 0, 2, 3 }, { 0, 2, 2 } }, { { 0, 2, 3 }, { 0, 2, 2 } }, { { 0, 2, 3 }, { 0, 2, 4 } }, { { 0, 2, 3 }, { 0, 2, 4 } }, { { 0, 1, 2 }, { 0, 1, 1 } } };
    const s8 *row = table[Mg10BowserLevel()][frand() & 1];
    s32 i, k;
    s8 t;

    for (i = 0; i < MARKS; i++) {
        g.comPick[i] = row[i];
    }
    for (i = 0; i < MARKS; i++) { /* in any order */
        k = i + (s32)((MARKS - i) * Mg10Rand());
        k = k >= MARKS ? MARKS - 1 : k;
        t = g.comPick[i];
        g.comPick[i] = g.comPick[k];
        g.comPick[k] = t;
    }
    g.comNum = 0;
    g.comTime = (s32)Between(30.0f, 60.0f);
}

/* the computer does the next thing every half to whole second */
static s32 ComNow(void)
{
    if (--g.comTime > 0) {
        return 0;
    }
    g.comTime = (s32)Between(30.0f, 60.0f);
    return 1;
}

/* his player: in the app he taps the spots, swipes and taps. With the stick: hold it to a spot and press A, push it to a
 * side (or L, R), press A */
static void BowserPlay(void)
{
    s32 a = (mg10Bk.down & PAD_BUTTON_A) != 0, v;

    v = mg10Bk.sx * mg10Bk.sx + mg10Bk.sy * mg10Bk.sy > 0.25f;
    switch (g.phase) {
        case PH_PICK:
            if (mg10Bk.com) {
                g.cursor = -1;
                if (ComNow()) {
                    Mark(g.comPick[g.comNum++ % MARKS]);
                }
                break;
            }
            if (mg10Bk.tapNew[0] && mg10Bk.tap[0] >= 0) {
                g.cursor = -1;
                Mark(mg10Bk.tap[0] % 6);
            }
            if (v) {
                g.cursor = Six((s32)floorf((Angle(mg10Bk.sx, -mg10Bk.sy) - g.rot) / 60.0f + 0.5f));
            }
            if (a) {
                if (g.cursor < 0) {
                    g.cursor = 0;
                }
                Mark(g.cursor);
            }
            break;
        case PH_PUSH:
            g.cursor = -1;
            if (mg10Bk.com) {
                g.pushed |= ComNow();
                break;
            }
            if (mg10Bk.tapNew[1] && mg10Bk.tap[1] >= 0) {
                g.dir = (mg10Bk.tap[1] & 1) ? 1 : -1;
                g.pushed = 1;
            }
            else if (fabsf(mg10Bk.sx) < 0.4f) {
                g.stickHeld = 0; /* he let go of it since the marks */
            }
            else if (!g.stickHeld && fabsf(mg10Bk.sx) > 0.7f) {
                g.dir = mg10Bk.sx > 0.0f ? 1 : -1;
                g.pushed = 1;
            }
            if (mg10Bk.down & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
                g.dir = (mg10Bk.down & PAD_TRIGGER_R) ? 1 : -1;
                g.pushed = 1;
            }
            if (a) {
                g.pushed = 1;
            }
            break;
        case PH_SPIN: /* after the first second it can be stopped */
            if (g.ringState != RING_TURN || g.ringTime < 60 || g.ringTime >= g.spinTime - SPIN_LAST) {
                break;
            }
            if (mg10Bk.com) {
                if (g.stopNow > 0 ? --g.stopNow == 1 : 0) {
                    RingBrake();
                }
                else if (g.stopNow == 0 && ComNow()) {
                    g.stopNow = 11;
                }
            }
            else if (a || (mg10Bk.tapNew[2] && mg10Bk.tap[2] >= 0)) {
                RingBrake();
            }
            if (g.ringState == RING_STOP) {
                Mg10Quake(15, 50.0f);
            }
            break;
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void Stay(MG10HERO *h)
{
    f32 r = sqrtf(h->pos.x * h->pos.x + h->pos.z * h->pos.z), a, d, w;
    s32 i;

    if (r < 1.0f) {
        h->pos.z = r = 1.0f;
    }
    if (g.fenceUp > 0.0f) { /* nobody stands in a fence */
        a = Angle(h->pos.x, h->pos.z);
        i = (s32)floorf(a / 60.0f);
        d = Mg10Diff(a, i * 60.0f + 30.0f) * RAD;
        w = (HERO_R + 10.0f) * g.fenceUp;
        if (fabsf(r * sinf(d)) < w) {
            d = asinf(Mg10Clamp(w / r, 0.0f, 0.9f)) * 57.29578f * (d < 0.0f ? -1.0f : 1.0f);
            a = (i * 60.0f + 30.0f + d) * RAD;
            h->pos.x = r * sinf(a);
            h->pos.z = r * cosf(a);
        }
    }
    d = Mg10Clamp(r, RING_IN + HERO_R, RING_OUT - HERO_R) / r;
    h->pos.x *= d;
    h->pos.z *= d;
}

static void ComLook(MG10HERO *h)
{
    f32 best = 1.0e6f, cost, a = Angle(h->pos.x, h->pos.z);
    s32 i, k, to = 0;

    for (i = 0; i < 6; i++) {
        cost = MarksAt(i) * 1000.0f + fabsf(Mg10Diff(i * 60.0f, a)) + 15.0f * Mg10Rand();
        for (k = 0; k < 4; k++) {
            if (k != h->no && !mg10Hero[k].out && PocketAt(&mg10Hero[k].pos) == i) {
                cost += 20.0f;
            }
        }
        if (cost < best) {
            best = cost;
            to = i;
        }
    }
    if (to == PocketAt(&h->pos) && fabsf(Mg10Diff(h->f[0], to * 60.0f)) < 30.0f) {
        return; /* he is on his way or there */
    }
    h->f[0] = to * 60.0f + Between(-17.0f, 17.0f);
    h->f[1] = Between(220.0f, 400.0f);
}

static void HeroCom(MG10HERO *h, f32 *x, f32 *z)
{
    static const f32 look[5][2] = { { 0.3f, 0.6f }, { 0.2f, 0.5f }, { 0.2f, 0.4f }, { 0.1f, 0.3f }, { 0.0f, 0.2f } };
    static const f32 turn[5][4] = { { 1.0f, 2.0f, 0.5f, 1.0f }, { 0.8f, 1.8f, 0.7f, 1.5f }, { 0.5f, 1.5f, 1.0f, 2.5f }, { 0.1f, 1.0f, 2.0f, 4.0f }, { 0.0f, 0.5f, 3.0f, 5.0f } };
    s32 level = Mg10HeroLevel(h);
    f32 a, r, d, u;

    if (--h->n[1] < 0) { /* he rests, he runs */
        h->n[0] ^= 1;
        h->n[1] = MG10_SEC(Between(turn[level][h->n[0] ? 2 : 0], turn[level][h->n[0] ? 3 : 1]));
    }
    if (--h->wait < 0) {
        h->wait = MG10_SEC(Between(look[level][0], look[level][1]));
        ComLook(h);
    }
    if (!h->n[0]) {
        return;
    }
    a = Angle(h->pos.x, h->pos.z);
    r = sqrtf(h->pos.x * h->pos.x + h->pos.z * h->pos.z);
    d = Mg10Diff(h->f[0], a) * RAD * r; /* around the shell */
    u = h->f[1] - r;
    if (fabsf(d) + fabsf(u) < 50.0f) {
        return;
    }
    r = sqrtf(d * d + u * u);
    d /= r;
    u /= r;
    a *= RAD;
    *x = cosf(a) * d + sinf(a) * u;
    *z = -sinf(a) * d + cosf(a) * u;
}

static void Run(MG10HERO *h, f32 x, f32 z)
{
    static const GXColor white = { 235, 235, 240, 150 };
    GXColor col = white;
    HuVecF at, vel;
    f32 d = sqrtf(x * x + z * z);

    if (d > 1.0f) {
        x /= d;
        z /= d;
        d = 1.0f;
    }
    if (d < 0.1f) {
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
        return;
    }
    h->pos.x += x * RUN_SPEED;
    h->pos.z += z * RUN_SPEED;
    h->yaw = Angle(x, z);
    Mg10HeroMot(h, H_RUN, -1, d < 0.4f ? 0.4f : d);
    if (d > 0.7f && ++h->n[3] % 7 == 0) {
        at = h->pos;
        at.y += 10.0f;
        vel.x = -x;
        vel.y = 1.0f;
        vel.z = -z;
        Mg10FxEmit(g.dust, &at, &vel, 30.0f, 1.0f, 18, &col);
    }
}

static void HeroFrame(MG10HERO *h)
{
    f32 x = 0.0f, z = 0.0f, d;

    switch (h->state) {
        case ST_OPENING:
            if (h->time == h->wait) {
                Mg10HeroMot(h, H_READY, H_READY_L, 1.0f);
            }
            break;
        case ST_SURPRISE:
            if (h->time == h->wait) {
                Mg10HeroMot(h, H_SURPRISE, H_READY_L, 1.0f);
                CharFXPlay(h->charNo, 0x123);
            }
            break;
        case ST_BUMP:
            if (h->time == h->wait) {
                Mg10HeroMot(h, (frand() & 1) ? H_COLLIDE0 : H_COLLIDE1, H_IDLE, 1.0f);
            }
            break;
        case ST_GO: /* around the shell to the camera's side */
            x = h->to.x - h->pos.x;
            z = h->to.z - h->pos.z;
            d = sqrtf(x * x + z * z);
            if (d < RUN_SPEED * 1.5f) {
                h->yaw = 180.0f;
                Mg10HeroMot(h, H_IDLE, -1, 1.0f);
                Mg10HeroState(h, ST_WAIT);
                break;
            }
            x /= d;
            z /= d;
            if (h->pos.z < 60.0f) { /* past the shell first */
                x = h->pos.x < 0.0f ? -0.25f : 0.25f;
                z = 1.0f;
            }
            Run(h, x, z);
            Stay(h);
            break;
        case ST_WAIT:
            break;
        case ST_FREE:
            if (g.play) {
                if (h->com) {
                    HeroCom(h, &x, &z);
                }
                else {
                    Mg10HeroStick(h, &x, &z);
                    z = -z;
                }
            }
            Run(h, x, z);
            break;
        case ST_LOOK:
            Mg10HeroMot(h, H_LOOK, -1, 2.0f);
            break;
        case ST_HIT:
            h->pos.x += h->to.x;
            h->pos.z += h->to.z;
            h->pos.y += h->f[2];
            h->f[2] -= GRAVITY;
            if (h->pos.y <= 0.0f && h->f[2] < 0.0f) {
                h->pos.y = 0.0f;
                CharFXPlay(h->charNo, 0x10A);
                Mg10HeroMot(h, H_GROGGY, -1, 1.0f);
                Mg10HeroState(h, ST_GROGGY);
            }
            break;
        case ST_GROGGY:
            if (h->time >= GROGGY_TIME) {
                Mg10HeroMot(h, H_GETUP, H_IDLE, 1.0f);
                Mg10HeroState(h, ST_GETUP);
            }
            break;
        case ST_GETUP:
            if (h->now == H_IDLE) {
                h->yaw = 180.0f;
                Mg10HeroState(h, ST_WAIT);
            }
            break;
        case ST_RELIEF:
            if (h->time == 30) {
                Mg10HeroMot(h, H_RELIEF, H_RELIEF_L, 1.0f);
            }
            break;
        case ST_THROWN:
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
            if (h->pos.y > 1000.0f) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            return;
        case ST_GONE:
            return;
        case ST_END:
            h->yaw = 0.0f;
            break;
    }
    if (h->state != ST_OPENING && h->state != ST_GO) {
        Stay(h);
    }
    h->rot.y = Mg10Turn(h->rot.y, h->yaw, h->state == ST_FREE || h->state == ST_GO ? 20.0f : 12.0f);
}

/* everybody who is still in and stands on his feet */
static void HeroesState(s32 state, s32 mot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        MG10HERO *h = &mg10Hero[i];

        if (h->out || (h->state >= ST_HIT && h->state <= ST_GETUP)) {
            continue;
        }
        if (mot >= 0) {
            Mg10HeroMot(h, mot, -1, 1.0f);
        }
        Mg10HeroState(h, state);
    }
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
/* a white frame around the spot under Bowser's stick: he sees it on the TV like the marks, that everybody may see */
static void CursorDraw(HU3DMODEL *model, Mtx mtx)
{
    static const f32 edge[4][2] = { { 480.0f, 505.0f }, { 660.0f, 685.0f }, { 480.0f, 685.0f }, { 480.0f, 685.0f } };
    f32 a, r;
    s32 i, k;
    u8 alpha = 170 + (s32)(80.0f * sinf(mg10.count * 0.2f));

    if (g.cursor < 0 || g.phase != PH_PICK) {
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
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    for (i = 0; i < 4; i++) {
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 18);
        for (k = 0; k < 9; k++) {
            f32 lo = -25.5f, hi = 25.5f;

            if (i >= 2) { /* the two short sides */
                lo = i == 2 ? -25.5f : 23.0f;
                hi = lo + 2.5f;
            }
            a = (g.rot + g.cursor * 60.0f + lo + (hi - lo) * k / 8.0f) * RAD;
            r = edge[i][0];
            GXPosition3f32(r * sinf(a), 70.0f, r * cosf(a));
            GXColor4u8(255, 255, 255, alpha);
            r = edge[i][1];
            GXPosition3f32(r * sinf(a), 70.0f, r * cosf(a));
            GXColor4u8(255, 255, 255, alpha);
        }
        GXEnd();
    }
}

/* for the app: what Bowser can do now, seconds and who plays him; the marks of the six spots; who is still in; how far the
 * ring has turned (128 = once around) */
static void Info(void)
{
    s32 sec = 0, v = 0, i;

    if (g.phase == PH_PICK || g.phase == PH_PUSH) {
        sec = (g.pickTime + 59) / 60;
    }
    else if (g.phase == PH_SPIN && g.ringState == RING_TURN) {
        sec = (g.spinTime - g.ringTime + 59) / 60;
    }
    for (i = 0; i < 6; i++) {
        v |= g.mark[i] << (i * 2);
    }
    i = (s32)(g.rot * 128.0f / 360.0f);
    BowserModeLiveInfo(0, g.phase | ((sec > 15 ? 15 : sec) << 2) | (mg10Bk.com ? 64 : 0) | (g.ringState == RING_TURN && g.ringTime >= 60 ? 128 : 0));
    BowserModeLiveInfo(1, v & 255);
    BowserModeLiveInfo(2, (v >> 8) | (Mg10HeroMask() << 4));
    BowserModeLiveInfo(3, (i & 127) | (g.dir > 0 ? 128 : 0));
}

static s16 busyBombs;

static void Frame(void)
{
    s32 i;

    if (g.phase != PH_NONE) {
        BowserPlay();
    }
    WheelCues();
    RingFrame();
    busyBombs = BombsFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    if (g.play) {
        Mg10HeroPush(HERO_R);
    }
    if (g.homeTime > 0) {
        HomeFrame();
    }
    if (mg10.mode) {
        Info();
    }
}

static void Setup(void)
{
    static HuVecF eye = { 200.0f, 2600.0f, 300.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, 0.0f };
    static const f32 from[4][2] = { { -100.0f, -200.0f }, { -300.0f, -200.0f }, { 300.0f, -200.0f }, { 100.0f, -200.0f } };
    static const f32 to[4][2] = { { -280.0f, 240.0f }, { -100.0f, 300.0f }, { 100.0f, 300.0f }, { 280.0f, 240.0f } };
    MG10HERO *h;
    s16 mdl;
    s32 i, k;

    memset(&g, 0, sizeof(g));
    g.turnSe = -1;
    g.cursor = -1;
    g.cueMove = -1;
    g.dir = (frand() & 1) ? 1 : -1;
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    Hu3DShadowCreate(30.0f, 500.0f, 4000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    Mg10Model(M1008_DATA_HALL);
    Mg10Model(M1008_DATA_FLOOR);
    mdl = Mg10Model(M1008_DATA_BEAM);
    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, 1);
        Hu3DModelTPLvlSet(mdl, 0.6f);
    }
    Hu3DModelShadowMapSet(Mg10Model(M1008_DATA_TABLE));
    g.fence = Mg10Model(M1008_DATA_FENCE);
    g.ring = Mg10Model(M1008_DATA_RING);
    for (k = 0; k <= MARKS; k++) {
        mdl = Mg10Model(M1008_DATA_PAD0 + k);
        for (i = 0; i < 6; i++) {
            g.pad[i][k] = i == 0 ? mdl : (mdl < 0 ? -1 : Hu3DModelLink(mdl));
            if (g.pad[i][k] >= 0) {
                Hu3DModelCameraSet(g.pad[i][k], HU3D_CAM0);
            }
        }
    }
    PadShow();
    for (i = 0; i < MARKS; i++) {
        mdl = i == 0 ? Mg10Model(M1008_DATA_BOMB) : (g.bomb[0].mdl < 0 ? -1 : Hu3DModelLink(g.bomb[0].mdl));
        g.bomb[i].mdl = mdl;
        if (mdl >= 0) {
            Hu3DModelCameraSet(mdl, HU3D_CAM0);
            Hu3DModelShadowSet(mdl);
            Hu3DModelLayerSet(mdl, 2);
            Hu3DModelDispOff(mdl);
        }
    }
    mdl = Hu3DHookFuncCreate(CursorDraw);
    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, 1);
        Hu3DModelCameraSet(mdl, HU3D_CAM0);
    }
    Mg10CamFile(M1008_DATA_CAMERA);
    Mg10CamHold(0, 0);
    g.glow = Hu3DParticleCreate(Mg10Anim(M1008_DATA_GLOW), MARKS);
    if (g.glow >= 0) {
        g.glowPar = Hu3DData[g.glow].hookData;
        for (i = 0; i < MARKS; i++) {
            g.glowPar->data[i].scale = 0.0f;
        }
        Hu3DParticleBlendModeSet(g.glow, HU3D_PARTICLE_BLEND_ADDCOL);
        Hu3DModelLayerSet(g.glow, 3);
        Hu3DModelCameraSet(g.glow, HU3D_CAM0);
    }
    g.fire = Mg10FxCreate(Mg10Anim(M1008_DATA_FIRE), 0, 60, 1);
    g.smoke = Mg10FxCreate(Mg10Anim(M1008_DATA_SMOKE), 0, 60, 0);
    g.dust = Mg10FxCreate(Mg10Anim(M1008_DATA_DUST), 0, 120, 0);
    g.spark = Mg10FxCreate(Mg10Anim(M1008_DATA_SPARK), 0, 80, 1);
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = from[i][0];
        h->pos.z = from[i][1];
        h->to.x = to[i][0];
        h->to.z = to[i][1];
        h->yaw = h->rot.y = 180.0f;
        h->f[1] = POCKET_R;
        Mg10HeroMot(h, H_IDLE, -1, 1.0f);
        Mg10HeroState(h, ST_OPENING);
        h->wait = MG10_SEC(Between(0.7f, 1.2f));
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 1.4f);
    mg10Bk.pos.y = -950.0f;
    mg10Bk.pos.z = -2100.0f;
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
}

/* a quick black moment before the camera stands somewhere else */
static void CutOut(void)
{
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 20);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void CutIn(void)
{
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 20);
}

static void WaitMove(s32 move)
{
    s32 t;

    for (t = 0; t < 300 && Mg10BowserIs(move) && !Mg10BowserEnd(); t++) {
        HuPrcVSleep();
    }
}

static void HeroesNext(s32 state, s32 wait)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        mg10Hero[i].wait = wait;
        Mg10HeroState(&mg10Hero[i], state);
    }
}

static void Opening(void)
{
    Mg10CamPlay(0, 0);
    Sleep(60 + 138);
    CutOut();
    Mg10CamPlay(1, 0);
    CutIn();
    Sleep(20);
    Mg10BowserMot(MP10BK_WHOOP01, MP10BK_IDLE00, 15, 0); /* he roars, everything shakes */
    HeroesNext(ST_SURPRISE, 30);
    Sleep(24);
    Mg10Quake(93, 20.0f);
    Mg10RumbleAll(30);
    WaitMove(MP10BK_WHOOP01);
    Mg10BowserMot(MP10BK_RLT_READY00A, MP10BK_RLT_READY00B, 15, 0); /* he grabs the ring */
    HeroesNext(ST_BUMP, 24);
    Sleep(22);
    Mg10Quake(15, 50.0f);
    WaitMove(MP10BK_RLT_READY00A);
    RingStart(360.0f, 120); /* once around, to show it */
    HeroesNext(ST_GO, 0);
    while (g.ringState != RING_STILL) {
        HuPrcVSleep();
    }
    Mg10Quake(15, 50.0f);
    Sleep(60);
    Mg10BowserMot(MP10BK_LAUGH00, MP10BK_IDLE00, 15, 0);
    Mg10CamPlay(2, 0);
    Sleep(150);
}

static void MusicStop(void)
{
    if (mg10.music >= 0) {
        HuAudSStreamFadeOut(mg10.music, 100);
        mg10.music = -1;
    }
}

static void Pick(void)
{
    s32 back = 0, cam;

    ComNew();
    g.pickTime = PICK_TIME;
    g.phase = PH_PICK;
    cam = frand() & 1; /* the camera goes from far to near and back, or along the table */
    Mg10CamPlay(3 + cam, 0);
    g.play = 1;
    HeroesState(ST_FREE, -1);
    while (g.marks < MARKS && g.pickTime > 0) {
        if (!cam && !back && Mg10CamEnd()) {
            back = 1;
            Mg10CamPlay(3, 1);
        }
        g.pickTime--;
        HuPrcVSleep();
    }
    g.phase = PH_NONE;
    g.cursor = -1;
    /* his hands on the ring */
    Mg10BowserMot(MP10BK_RLT_READY00A, MP10BK_RLT_READY00B, 15, 0);
    for (back = 0; Mg10BowserIs(MP10BK_RLT_READY00A) && !Mg10BowserEnd() && back < 200; back++) {
        if (back == 22) {
            Mg10Quake(15, 50.0f);
        }
        g.pickTime -= g.pickTime > 0;
        HuPrcVSleep();
    }
    if (g.marks == 0) {
        return;
    }
    g.pushed = 0;
    g.stickHeld = 1;
    g.comTime = (s32)Between(30.0f, 60.0f);
    g.phase = PH_PUSH;
    while (!g.pushed && g.pickTime > 0) {
        g.pickTime--;
        HuPrcVSleep();
    }
    g.phase = PH_NONE;
}

static void Spin(void)
{
    s32 clock = 0;

    RingStart(1800.0f + 60.0f * (s32)(6.0f * Mg10Rand()), SPIN_TIME);
    g.stopNow = 0;
    g.comTime = (s32)Between(30.0f, 60.0f);
    g.phase = PH_SPIN;
    while (g.ringState != RING_STILL) {
        if (g.ringState == RING_TURN && !clock && g.spinTime - g.ringTime <= 300) {
            clock = 1;
            Mg10TimerSet(5);
        }
        if (g.ringState == RING_STOP && !Mg10BowserIs(MP10BK_RLT_STOP00A) && !Mg10BowserIs(MP10BK_RLT_STOP00B)) {
            Mg10BowserMot(MP10BK_RLT_STOP00A, MP10BK_RLT_STOP00B, 15, 0);
        }
        HuPrcVSleep();
    }
    g.phase = PH_NONE;
    Mg10TimerSet(-1);
    if (!Mg10BowserIs(MP10BK_RLT_STOP00A) && !Mg10BowserIs(MP10BK_RLT_STOP00B)) { /* it ran out */
        Mg10BowserMot(MP10BK_RLT_STOP00A, MP10BK_RLT_STOP00B, 15, 0);
        Mg10Quake(15, 50.0f);
        Sleep(FENCE_WAIT);
    }
    MusicStop();
}

static void Play(void)
{
    static const s16 song[ROUNDS] = { MP10MUS_K_004_RND_1, MP10MUS_K_004_RND_2, MP10MUS_K_004_RND_3 };
    char text[24];
    s32 i;

    for (g.round = 0; g.round < ROUNDS && Mg10HeroAlive() > 0; g.round++) {
        for (i = 0; i < 6; i++) {
            g.mark[i] = 0;
        }
        g.marks = 0;
        g.hit = 0;
        if (g.fenceTo > 0.0f) {
            g.fenceTo = 0.0f;
            Mg10Se(M1008_SE_FENCE_DOWN);
        }
        sprintf(text, "Round %d", g.round + 1);
        Mg10Text(text);
        Sleep(90);
        Mg10Text(NULL);
        Sleep(15);
        mg10.music = HuAudSStreamPlay(song[g.round]);
        Pick();
        CameraHome();
        if (g.marks > 0) {
            Spin();
            g.fenceTo = 1.0f;
            Mg10Se(M1008_SE_FENCE_UP);
            Sleep(FENCE_TIME);
            g.play = 0;
            HeroesState(ST_LOOK, -1);
            Sleep(30);
            BombsStart();
            do {
                HuPrcVSleep();
            } while (busyBombs);
        }
        else { /* he marked nothing: nothing happens */
            MusicStop();
            g.play = 0;
            HeroesState(ST_WAIT, H_IDLE);
            Sleep(30);
        }
        Mg10BowserMot(g.hit ? MP10BK_LAUGH00 : MP10BK_CHAGRINED00, MP10BK_IDLE00, 15, 0);
        HeroesState(ST_RELIEF, -1);
        Sleep(120);
        if (g.round + 1 < ROUNDS && Mg10HeroAlive() > 0) {
            for (i = 0; i < 240; i++) { /* until everybody is on his feet again */
                MG10HERO *h = &mg10Hero[i & 3];

                if (!h->out && h->state >= ST_HIT && h->state <= ST_GETUP) {
                    HuPrcVSleep();
                }
            }
            HeroesState(ST_WAIT, H_IDLE);
        }
    }
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
}

static const MG10DEF def = { 8, -1, M1008_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
