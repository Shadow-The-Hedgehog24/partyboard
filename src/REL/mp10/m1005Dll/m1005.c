/* Bogus Bingo (mg0k05 of Mario Party 10): every hero takes one of six bingo sheets. Bowser throws a die with six of his
 * friends on it five times, and all squares with that friend get his stamp. At the end every full line of a sheet is a ball
 * of fire for its owner: one heart each.
 * Numbers are those of MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1005_data.h"
#define Sleep Mp10Sleep

#define ROUNDS 5
#define SHEETS 6
#define CELLS 9
#define LINES 8
#define KINDS 6
#define CHOOSE_TIME 15
#define THROW_TIME 10
#define FLOOR_Y (-35.0f)
#define TABLE_Y (-100.0f)
#define TABLE_Z (-625.0f)
#define FELT_Y (TABLE_Y + 264.0f)
#define DIE_SCALE 1.5f
#define DIE_HALF 75.0f
#define FALL (980.0f / 3600.0f)    /* 9.8 m/s2 */
#define FLY_TIME 96                /* until it lies still; a guess: MP10 leaves it to its physics */
#define BALL_SPEED (3500.0f / 60.0f)
#define BALL_HIGH 2000.0f
#define BALLS 14
#define SKY_ROUND 480              /* guess */
#define HAND_SPEED 7.0f            /* guess, in dots of the screen */
#define CARD 128.0f
#define CELL 41.0f
#define RAD 0.01745329f

#define CAM_OPENING 0
#define CAM_CHOICE 1
#define CAM_STAMP 6
#define CAM_RESULT 7
#define CAM_SPIT 8
#define CAM_LINES 9
#define CAM_NONE 10
#define CAM_HIT 11

enum { H_LOOK, H_THINK, H_IDLE, H_HIT, H_GROGGY, H_SORROW, H_SORROW_L, H_GLAD, H_GLAD_L, H_TREMBLE, H_WRIGGLE, H_RELIEF, H_RELIEF_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_LOOK00, 0, 10, 1 },
    { MP10MOT_THINK00, 0, 10, 1 },
    { MP10MOT_BINGO_IDLE00, 0, 10, 1 },
    { MP10MOT_DAMAGE04, 4, 4, 0 },
    { MP10MOT_GROGGY00, 0, 10, 1 },
    { MP10MOT_BINGO_SORROW00A, 24, 10, 0 },
    { MP10MOT_BINGO_SORROW00B, 24, 10, 1 },
    { MP10MOT_BINGO_RELIEF00A, 0, 10, 0 },
    { MP10MOT_BINGO_RELIEF00B, 0, 10, 1 },
    { MP10MOT_BINGO_TREMBLE, 0, 10, 1 },
    { MP10MOT_WRIGGLE00, 4, 6, 1 },
    { MP10MOT_RELIEF00, 0, 10, 0 },
    { MP10MOT_RELIEF01, 0, 10, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_BNG_READY00A, MP10BK_BNG_READY00B, MP10BK_BNG_READY00C, MP10BK_BNG_READY00D, MP10BK_BNG_THROW00, MP10BK_BNG_ATTACK00,
    MP10BK_WHOOP00, MP10BK_CHAGRINED00 };
static const s16 cues[] = M1005_CUES;

/* the sounds in the moves with the die: move, frame, sound */
static const s16 dieCue[][3] = {
    { MP10BK_BNG_READY00B, 1, M1005_SE_READY_B }, { MP10BK_BNG_READY00B, 25, M1005_SE_READY_B }, { MP10BK_BNG_READY00C, 10, M1005_SE_READY_C },
    { MP10BK_BNG_READY00C, 19, M1005_SE_READY_V }, { MP10BK_BNG_THROW00, 7, M1005_SE_THROW }, { MP10BK_BNG_THROW00, 19, M1005_SE_THROW_V },
};

static const s8 lineCell[LINES][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };

enum { ST_STAND, ST_TREMBLE, ST_HURT, ST_GROGGY, ST_THROWN, ST_GONE };
enum { PH_NONE, PH_CHOOSE, PH_THROW };
enum { DIE_OFF, DIE_HAND, DIE_FLY, DIE_STILL, DIE_SLIDE, DIE_SHOWN };

/* what a hero keeps: n[0] his sheet, -1 none; n[1] full lines; n[2] balls that are still to come; n[3] a computer: the sheet
 * its hand goes to; f[0] f[1] his hand on the screen; f[2] frames until the computer looks at another sheet; wait = frames
 * until it takes one */

typedef struct {
    s8 kind[CELLS];
    s8 mark[CELLS];                /* 1 = stamped, 2 = this throw's, not stamped yet */
    s8 full[CELLS];                /* part of a full line */
    s8 near[CELLS];                /* the last one missing in a line */
    s16 owner;
    s16 on;
    s16 lines;
    f32 x;
    f32 y;
    f32 toX;
    f32 toY;
    f32 level;                     /* 1 = there, 0 = gone */
} SHEET;

typedef struct {
    s16 mdl;
    s16 on;
    s16 target;                    /* hero, -1 nobody */
    s16 heard;
    f32 floor;
    HuVecF pos;
    HuVecF vel;
} BALL;

static struct {
    SHEET sheet[SHEETS];
    s16 card[SHEETS];
    s16 hand;
    s16 strip;
    s16 phase;
    s16 round;                     /* 0-4 */
    s16 drawn[ROUNDS];
    s16 drawnNum;
    s16 blink;                     /* full lines blink */
    s32 stamp;                     /* frames since the stamps came up, -1 = none */
    /* the die */
    s16 die;
    s16 dieState;
    s16 face;                      /* the friend on top, -1 = not known yet */
    s32 dieTime;
    f32 dieSize;
    f32 dieTurn;                   /* degrees it still has to turn */
    f32 dieTurnSpeed;
    f32 dieFull;
    f32 dieUp;                     /* speed up */
    f32 spin;                      /* how fast it turns in his hand, 0.2-2 */
    s32 spinSe;
    s32 bounceWait;
    HuVecF diePos;
    HuVecF dieFrom;
    HuVecF dieTo;
    HuVecF dieAxis;
    Mtx dieMtx;                    /* how it is turned */
    Mtx dieEnd;                    /* how it will be */
    s16 thrown;
    s32 shake;
    s32 comTime;
    s32 comShake;
    /* the hall */
    s16 beams;
    s16 lights;
    s16 bolt[2];
    s16 ring[4];
    s16 ringOn;                    /* bit i: a ring of light around hero i */
    s32 ringTime;
    s16 band[3];
    s16 bandNow;
    s16 markScroll;
    s16 dark;
    f32 lightLevel;
    BALL ball[BALLS];
    s16 cueMove;
    f32 cueTime;
    MG10FX *smoke;
    MG10FX *fire;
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

static void Sleep(s32 frames)
{
    while (frames-- > 0) {
        HuPrcVSleep();
    }
}

static void Shuffle(s16 *v, s32 num)
{
    s32 i, k;
    s16 t;

    for (i = num - 1; i > 0; i--) {
        k = Dice(i + 1);
        t = v[i];
        v[i] = v[k];
        v[k] = t;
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

/* a quick dark moment before the camera stands somewhere else (MP10 fades one picture into the other) */
static void CutOut(void)
{
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 10);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void CutIn(void)
{
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 10);
}

/* ---- the sheets ---------------------------------------------------------------------------------------------- */
static void SheetsDeal(void)
{
    /* three of the six sheets are one of these, with the friends that are rare so far */
    static const s8 preset[6][CELLS] = {
        { 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 1, 0, 1, 0, 1, 0, 1, 0, 1 }, { 0, 0, 0, 1, 1, 1, 0, 0, 0 },
        { 1, 0, 1, 0, 0, 0, 1, 0, 1 }, { 0, 0, 0, 1, 1, 1, 2, 2, 2 }, { 0, 1, 2, 0, 1, 2, 0, 1, 2 },
    };
    s16 place[SHEETS], which[6], kind[KINDS], cell[CELLS], count[KINDS], t;
    s32 i, k, n, a;
    SHEET *s;

    for (i = 0; i < 6; i++) {
        place[i] = which[i] = i;
        count[i] = 0;
    }
    Shuffle(place, SHEETS);
    Shuffle(which, 6);
    for (i = 0; i < SHEETS; i++) {
        s = &g.sheet[place[i]];
        for (k = 0; k < KINDS; k++) {
            kind[k] = k;
        }
        Shuffle(kind, KINDS);
        if (i < 3) {
            for (k = 1; k < KINDS; k++) { /* the rare ones first */
                for (a = k; a > 0 && count[kind[a]] < count[kind[a - 1]]; a--) {
                    t = kind[a];
                    kind[a] = kind[a - 1];
                    kind[a - 1] = t;
                }
            }
            for (k = 0; k < CELLS; k++) {
                cell[k] = kind[preset[which[i]][k]];
            }
        }
        else {
            n = Dice(100) == 0 ? 1 : 3 + Dice(4);
            for (k = 0; k < CELLS; k++) {
                cell[k] = kind[k < n ? k : Dice(n)];
            }
            Shuffle(cell, CELLS);
        }
        for (k = 0; k < CELLS; k++) {
            s->kind[k] = cell[k];
            count[cell[k]]++;
        }
        s->owner = -1;
        s->x = s->toX = 170.0f + 150.0f * (place[i] % 3);
        s->y = s->toY = 188.0f + 134.0f * (place[i] / 3);
    }
}

static void SheetCount(SHEET *s)
{
    s32 i, k, n, miss;

    s->lines = 0;
    memset(s->full, 0, sizeof(s->full));
    memset(s->near, 0, sizeof(s->near));
    for (i = 0; i < LINES; i++) {
        for (k = n = miss = 0; k < 3; k++) {
            if (s->mark[lineCell[i][k]] == 1) {
                n++;
            }
            else {
                miss = lineCell[i][k];
            }
        }
        if (n == 3) {
            s->lines++;
            for (k = 0; k < 3; k++) {
                s->full[lineCell[i][k]] = 1;
            }
        }
        else if (n == 2) {
            s->near[miss] = 1;
        }
    }
}

static void SprShow(s16 grp, s32 no, s32 on)
{
    if (on) {
        HuSprAttrReset(grp, no, HUSPR_ATTR_DISPOFF);
    }
    else {
        HuSprAttrSet(grp, no, HUSPR_ATTR_DISPOFF);
    }
}

static void SheetFrame(void)
{
    SHEET *s;
    f32 size;
    s32 i, k, over, on;
    s16 grp;

    if (g.stamp >= 0) {
        g.stamp++;
    }
    for (i = 0; i < SHEETS; i++) {
        s = &g.sheet[i];
        grp = g.card[i];
        s->x += (s->toX - s->x) * 5.0f / 60.0f;
        s->y += (s->toY - s->y) * 5.0f / 60.0f;
        s->level = Mg10Clamp(s->level + (s->on ? 0.1f : -0.05f), 0.0f, 1.0f);
        if (grp < 0) {
            continue;
        }
        on = s->level > 0.0f;
        HuSprGrpPosSet(grp, s->x, s->y);
        HuSprGrpTPLvlSet(grp, s->level);
        SprShow(grp, 0, on);
        HuSprBankSet(grp, 0, s->owner + 1);
        for (k = 0; k < CELLS; k++) {
            SprShow(grp, 1 + k, on);
            HuSprBankSet(grp, 1 + k, s->mark[k] == 1 ? 6 : s->kind[k]);
            over = -1;
            size = 1.0f;
            if (s->mark[k] == 2 && g.stamp >= 0) { /* his stamp hangs over it, then it comes down */
                over = 6;
                size = g.stamp < 30 ? 1.8f * g.stamp / 30.0f : (g.stamp < 72 ? 1.8f : 1.8f - 0.1f * (g.stamp - 72));
            }
            else if (s->full[k]) {
                over = !g.blink || (mg10.count & 8) ? 7 : -1;
            }
            else if (s->near[k]) {
                over = (mg10.count & 63) < 20 ? 7 : -1;
            }
            SprShow(grp, 10 + k, on && over >= 0);
            if (over >= 0) {
                HuSprBankSet(grp, 10 + k, over);
                HuSprScaleSet(grp, 10 + k, size, size);
            }
        }
    }
    if (g.strip >= 0) { /* what was thrown so far */
        on = g.phase != PH_CHOOSE && g.round >= 0;
        SprShow(g.strip, 0, on);
        for (i = 0; i < ROUNDS; i++) {
            SprShow(g.strip, 1 + i, on && i >= g.drawnNum);
            SprShow(g.strip, 6 + i, on && i < g.drawnNum);
            if (i < g.drawnNum) {
                HuSprBankSet(g.strip, 6 + i, g.drawn[i]);
            }
        }
    }
    if (g.hand >= 0) {
        for (i = 0; i < 4; i++) {
            SprShow(g.hand, i, g.phase == PH_CHOOSE && mg10Hero[i].n[0] < 0);
            HuSprPosSet(g.hand, i, mg10Hero[i].f[0] + 6.0f, mg10Hero[i].f[1] + 26.0f); /* the finger points at the place */
        }
    }
}

static s32 Taken(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += mg10Hero[i].n[0] >= 0;
    }
    return n;
}

static void Take(MG10HERO *h, s32 no)
{
    g.sheet[no].owner = h->no;
    h->n[0] = no;
    Mg10Se(M1005_SE_TAKE);
    omVibrate(h->no, 12, 6, 6);
    Mg10HeroMot(h, H_IDLE, -1, 1.0f);
}

static s32 FreeSheet(void)
{
    s32 i, n = 0, k = Dice(SHEETS - Taken());

    for (i = 0; i < SHEETS; i++) {
        if (g.sheet[i].owner < 0 && n++ == k) {
            return i;
        }
    }
    return 0;
}

static void ChooseFrame(void)
{
    MG10HERO *h;
    f32 x, y, d;
    s32 i, k, human = 0;

    for (i = 0; i < 4; i++) {
        human |= !mg10Hero[i].com && mg10Hero[i].n[0] < 0;
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->n[0] >= 0) {
            continue;
        }
        if (h->com) {
            if (!human && h->wait > 90) {
                h->wait = MG10_SEC(Between(0.5f, 1.5f)); /* it need not wait for the players any more */
                h->f[2] = 0.0f;
            }
            if (h->n[3] < 0 || g.sheet[h->n[3]].owner >= 0 || --h->f[2] <= 0.0f) {
                h->n[3] = FreeSheet();
                h->f[2] = 60.0f * Between(0.5f, 1.5f);
                if (h->wait < 40) {
                    h->f[2] = 90.0f; /* it stays with this one */
                }
            }
            x = g.sheet[h->n[3]].x - h->f[0];
            y = g.sheet[h->n[3]].y - h->f[1];
            d = sqrtf(x * x + y * y);
            if (d > HAND_SPEED) {
                x *= HAND_SPEED / d;
                y *= HAND_SPEED / d;
            }
            h->f[0] += x;
            h->f[1] += y;
            if (--h->wait <= 0 && d < 20.0f) {
                Take(h, h->n[3]);
            }
            continue;
        }
        Mg10HeroStick(h, &x, &y);
        h->f[0] = Mg10Clamp(h->f[0] + x * HAND_SPEED, 30.0f, 610.0f);
        h->f[1] = Mg10Clamp(h->f[1] - y * HAND_SPEED, 40.0f, 430.0f);
        if (!(Mg10HeroDown(h) & PAD_BUTTON_A)) {
            continue;
        }
        for (k = 0; k < SHEETS; k++) {
            if (fabsf(h->f[0] - g.sheet[k].x) < CARD * 0.5f && fabsf(h->f[1] - g.sheet[k].y) < CARD * 0.5f) {
                if (g.sheet[k].owner < 0) {
                    Take(h, k);
                }
                else {
                    Mg10Se(M1005_SE_TAKEN);
                }
                break;
            }
        }
    }
}

/* ---- the die ------------------------------------------------------------------------------------------------- */
/* every friend's side of the die, and where his head is */
static const HuVecF faceOut[KINDS] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, -1.0f, 0.0f } };
static const HuVecF faceUp[KINDS] = { { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

static void Cross(const HuVecF *a, const HuVecF *b, HuVecF *c)
{
    c->x = a->y * b->z - a->z * b->y;
    c->y = a->z * b->x - a->x * b->z;
    c->z = a->x * b->y - a->y * b->x;
}

static void TurnMtx(Mtx m, const HuVecF *a, f32 deg)
{
    f32 s = sinf(deg * RAD), c = cosf(deg * RAD), k = 1.0f - c;

    m[0][0] = c + k * a->x * a->x;
    m[0][1] = k * a->x * a->y - s * a->z;
    m[0][2] = k * a->x * a->z + s * a->y;
    m[1][0] = k * a->x * a->y + s * a->z;
    m[1][1] = c + k * a->y * a->y;
    m[1][2] = k * a->y * a->z - s * a->x;
    m[2][0] = k * a->x * a->z - s * a->y;
    m[2][1] = k * a->y * a->z + s * a->x;
    m[2][2] = c + k * a->z * a->z;
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
}

/* m = a * b, only the turning */
static void MulMtx(Mtx a, Mtx b, Mtx m)
{
    Mtx t;
    s32 i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            t[i][k] = a[i][0] * b[0][k] + a[i][1] * b[1][k] + a[i][2] * b[2][k];
        }
        t[i][3] = 0.0f;
    }
    memcpy(m, t, sizeof(Mtx));
}

/* the side of friend no looks along out, his head is at up */
static void FaceMtx(Mtx m, s32 no, const HuVecF *out, const HuVecF *up)
{
    HuVecF a, b;
    const f32 *l[3], *w[3];
    s32 i, k;

    Cross(&faceUp[no], &faceOut[no], &a);
    Cross(up, out, &b);
    l[0] = &a.x;
    l[1] = &faceUp[no].x;
    l[2] = &faceOut[no].x;
    w[0] = &b.x;
    w[1] = &up->x;
    w[2] = &out->x;
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            m[i][k] = w[0][i] * l[0][k] + w[1][i] * l[1][k] + w[2][i] * l[2][k];
        }
        m[i][3] = 0.0f;
    }
}

/* the one turn that brings to into from: around which axis, how far (0-180) */
static f32 TurnBetween(Mtx from, Mtx to, HuVecF *axis)
{
    Mtx back, d;
    f32 s, c, l;
    s32 i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            back[i][k] = to[k][i];
        }
        back[i][3] = 0.0f;
    }
    MulMtx(from, back, d);
    axis->x = d[2][1] - d[1][2];
    axis->y = d[0][2] - d[2][0];
    axis->z = d[1][0] - d[0][1];
    s = 0.5f * sqrtf(axis->x * axis->x + axis->y * axis->y + axis->z * axis->z);
    c = 0.5f * (d[0][0] + d[1][1] + d[2][2] - 1.0f);
    if (s < 0.01f) { /* no turn, or half a one */
        k = d[0][0] > d[1][1] ? (d[0][0] > d[2][2] ? 0 : 2) : (d[1][1] > d[2][2] ? 1 : 2);
        axis->x = d[0][k] + (k == 0 ? 1.0f : 0.0f);
        axis->y = d[1][k] + (k == 1 ? 1.0f : 0.0f);
        axis->z = d[2][k] + (k == 2 ? 1.0f : 0.0f);
    }
    l = sqrtf(axis->x * axis->x + axis->y * axis->y + axis->z * axis->z);
    if (l < 0.001f) {
        axis->x = 1.0f;
        axis->y = axis->z = 0.0f;
        return 0.0f;
    }
    axis->x /= l;
    axis->y /= l;
    axis->z /= l;
    return atan2f(s, c) * 57.29578f;
}

/* how high its middle is over the table when it touches it */
static f32 DieHigh(void)
{
    return DIE_HALF * (fabsf(g.dieMtx[1][0]) + fabsf(g.dieMtx[1][1]) + fabsf(g.dieMtx[1][2]));
}

static void DieSmoke(void)
{
    GXColor col = { 215, 205, 225, 210 };
    HuVecF p, v;
    s32 i;

    for (i = 0; i < 16; i++) {
        v.x = Between(-6.0f, 6.0f);
        v.y = Between(-4.0f, 7.0f);
        v.z = Between(-6.0f, 6.0f);
        p.x = g.diePos.x + 6.0f * v.x;
        p.y = g.diePos.y + 6.0f * v.y;
        p.z = g.diePos.z + 6.0f * v.z;
        Mg10FxEmit(g.smoke, &p, &v, Between(80.0f, 130.0f), 2.0f, 26 + (frand() & 15), &col);
    }
}

static void HandPos(HuVecF *p)
{
    Mtx m;

    if (mg10Bk.mdl < 0) {
        p->x = -170.0f;
        p->y = 610.0f;
        p->z = -940.0f;
    }
    else {
        Hu3DModelObjMtxGet(mg10Bk.mdl, "itemhook_R", m);
        p->x = m[0][3];
        p->y = m[1][3];
        p->z = m[2][3];
    }
    p->y += DIE_HALF * g.dieSize + 5.0f; /* it lies on his hand */
}

/* it leaves his hand. Which side will be up is drawn now, every one with the same chance; the way there is made to fit */
static void DieLeave(void)
{
    static const HuVecF top = { 0.0f, 1.0f, 0.0f };
    HuVecF up, axis;
    Mtx end;
    f32 best = 2.0f, a = 360.0f * Mg10Rand(), deg;
    s32 i;

    g.face = Dice(KINDS);
    for (i = 0; i < 12; i++) {
        up.x = sinf((a + 30.0f * i) * RAD);
        up.y = 0.0f;
        up.z = cosf((a + 30.0f * i) * RAD);
        FaceMtx(end, g.face, &top, &up);
        deg = TurnBetween(g.dieMtx, end, &axis);
        if (fabsf(axis.y) < best) { /* it rolls rather than turns like a top */
            best = fabsf(axis.y);
            memcpy(g.dieEnd, end, sizeof(Mtx));
            g.dieAxis = axis;
            g.dieFull = deg + 720.0f;
        }
    }
    g.dieTurn = g.dieFull;
    g.dieTurnSpeed = 0.0f;
    g.dieFrom = g.diePos;
    g.dieTo.x = Between(-40.0f, 40.0f);
    g.dieTo.z = TABLE_Z + Between(-35.0f, 35.0f);
    g.dieUp = 2.0f; /* MP10 throws it a little downwards; so it clears the edge of the table */
    g.dieTime = 0;
    g.bounceWait = 0;
    g.dieState = DIE_FLY;
}

static void DieFly(void)
{
    f32 s, k, before, low;
    Mtx m;

    s = Mg10Clamp((f32)++g.dieTime / FLY_TIME, 0.0f, 1.0f);
    if (g.dieTurn > 0.0f) {
        before = g.dieTurn;
        if (g.dieTurnSpeed == 0.0f) {
            g.dieTurn = g.dieFull * (1.0f - s) * (1.0f - s);
            if (g.dieTurn < 45.0f) { /* over the last edge it falls by itself */
                g.dieTurnSpeed = before - g.dieTurn;
            }
        }
        else {
            g.dieTurnSpeed += 0.4f;
            g.dieTurn -= g.dieTurnSpeed;
        }
        g.dieTurn = g.dieTurn < 0.0f ? 0.0f : g.dieTurn;
    }
    TurnMtx(m, &g.dieAxis, g.dieTurn);
    MulMtx(m, g.dieEnd, g.dieMtx);
    k = 1.0f - (1.0f - s) * (1.0f - s) * (1.0f - s);
    g.diePos.x = g.dieFrom.x + (g.dieTo.x - g.dieFrom.x) * k;
    g.diePos.z = g.dieFrom.z + (g.dieTo.z - g.dieFrom.z) * k;
    g.dieUp -= FALL;
    g.diePos.y += g.dieUp;
    g.bounceWait -= g.bounceWait > 0;
    low = FELT_Y + DieHigh();
    if (g.diePos.y <= low) {
        if (g.dieUp < -1.0f && g.bounceWait == 0) { /* from 0.6 m/s on it is heard */
            Mg10Se(g.dieUp < -4.0f ? M1005_SE_BOUNCE : M1005_SE_BOUNCE_S);
            g.bounceWait = 6;
            if (g.dieUp < -4.0f) {
                Mg10Quake(8, 6.0f);
            }
        }
        g.dieUp = g.dieUp < -1.5f ? -0.4f * g.dieUp : 0.0f;
        g.diePos.y = low;
        if (g.dieTurn <= 0.0f && g.dieUp == 0.0f && s >= 0.9f) {
            g.dieState = DIE_STILL;
        }
    }
}

/* out of the table, its picture to the camera */
static void DieSlideStart(void)
{
    static const HuVecF out = { 0.0f, 0.889f, 0.457f }, up = { 0.0f, 0.457f, -0.889f };

    FaceMtx(g.dieEnd, g.face, &out, &up);
    g.dieFull = TurnBetween(g.dieMtx, g.dieEnd, &g.dieAxis);
    g.dieFrom = g.diePos;
    g.dieTo.x = 0.0f;
    g.dieTo.y = TABLE_Y + 360.0f;
    g.dieTo.z = TABLE_Z + 30.0f;
    g.dieTime = 0;
    g.dieState = DIE_SLIDE;
    Mg10Se(M1005_SE_SLIDE);
}

static void DieFrame(void)
{
    static const HuVecF ax = { 1.0f, 0.0f, 0.0f }, ay = { 0.0f, 1.0f, 0.0f }, az = { 0.0f, 0.0f, 1.0f };
    Mtx m;
    f32 t;

    switch (g.dieState) {
        case DIE_HAND:
            g.dieSize = Mg10Clamp(g.dieSize + 3.0f / 60.0f, 0.0f, 1.0f);
            g.spin = Mg10Clamp(g.spin + (g.shake > 0 ? 3.0f : -3.0f) / 60.0f, 0.2f, 2.0f);
            TurnMtx(m, &ay, (576.0f + 90.0f) / 60.0f * g.spin);
            MulMtx(m, g.dieMtx, g.dieMtx);
            TurnMtx(m, &ax, 1.0f * g.spin);
            MulMtx(m, g.dieMtx, g.dieMtx);
            TurnMtx(m, &az, 0.5f * g.spin);
            MulMtx(m, g.dieMtx, g.dieMtx);
            HandPos(&g.diePos);
            if (Mg10BowserIs(MP10BK_BNG_THROW00) && Mg10BowserFrame() >= 27.0f) {
                DieLeave();
            }
            break;
        case DIE_FLY:
            DieFly();
            break;
        case DIE_SLIDE:
            t = Mg10Clamp((f32)++g.dieTime / 24.0f, 0.0f, 1.0f) - 1.0f;
            t = 1.0f + 2.70158f * t * t * t + 1.70158f * t * t; /* a little too far, and back */
            g.diePos.x = g.dieFrom.x + (g.dieTo.x - g.dieFrom.x) * t;
            g.diePos.y = g.dieFrom.y + (g.dieTo.y - g.dieFrom.y) * t;
            g.diePos.z = g.dieFrom.z + (g.dieTo.z - g.dieFrom.z) * t;
            TurnMtx(m, &g.dieAxis, g.dieFull * (1.0f - t));
            MulMtx(m, g.dieEnd, g.dieMtx);
            if (g.dieTime >= 24) {
                g.dieState = DIE_SHOWN;
            }
            break;
    }
    ModelShow(g.die, g.dieState != DIE_OFF);
    if (g.die >= 0) {
        t = DIE_SCALE * g.dieSize;
        t = t < 0.01f ? 0.01f : t;
        Hu3DModelPosSetV(g.die, &g.diePos);
        Hu3DModelScaleSet(g.die, t, t, t);
        memcpy(Hu3DData[g.die].mtx, g.dieMtx, sizeof(Mtx));
    }
}

/* ---- Bowser -------------------------------------------------------------------------------------------------- */
static void DieCues(void)
{
    s32 i;
    f32 t = Mg10BowserFrame();

    if (g.cueMove != mg10Bk.now || t < g.cueTime) {
        g.cueMove = mg10Bk.now;
        g.cueTime = -1.0f;
    }
    for (i = 0; i < (s32)(sizeof(dieCue) / sizeof(dieCue[0])); i++) {
        if (dieCue[i][0] == g.cueMove && g.cueTime < dieCue[i][1] && t >= dieCue[i][1]) {
            Mg10Se(dieCue[i][2]);
        }
    }
    g.cueTime = t;
}

/* his player. The app: a finger that moves over the die turns it faster (slot 0), a swipe throws it (slot 1). A controller:
 * L or R held turn it faster, A throws */
static void BowserPlay(void)
{
    g.shake -= g.shake > 0;
    if (mg10Bk.com) {
        g.comTime--;
        if (g.comTime <= g.comShake) {
            g.shake = 2;
        }
        if (g.comTime <= 0) {
            g.thrown = 1;
        }
        return;
    }
    if (Mg10BowserTap(0) >= 0) {
        g.shake = 20;
    }
    if (mg10Bk.btn & (PAD_TRIGGER_L | PAD_TRIGGER_R)) {
        g.shake = g.shake < 2 ? 2 : g.shake;
    }
    if (mg10Bk.down & PAD_BUTTON_A) {
        g.thrown = 1;
    }
    if (Mg10BowserTap(1) >= 0) {
        Mg10Se(M1005_SE_FLICK);
        g.thrown = 1;
    }
}

static void WaitMove(s32 move)
{
    s32 t;

    for (t = 0; t < 400 && Mg10BowserIs(move) && !Mg10BowserEnd(); t++) {
        HuPrcVSleep();
    }
}

/* ---- the balls of fire --------------------------------------------------------------------------------------- */
static void BallStart(HuVecF *from, HuVecF *to, s32 target, f32 floor)
{
    BALL *b;
    HuVecF d;
    f32 l;
    s32 i;

    for (i = 0; i < BALLS && g.ball[i].on; i++) {
    }
    if (i == BALLS) {
        return;
    }
    b = &g.ball[i];
    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    l = BALL_SPEED / (l < 1.0f ? 1.0f : l);
    b->on = 1;
    b->target = target;
    b->heard = 0;
    b->floor = floor;
    b->pos = *from;
    b->vel.x = d.x * l;
    b->vel.y = d.y * l;
    b->vel.z = d.z * l;
}

static void Explode(HuVecF *at)
{
    GXColor col;
    HuVecF v;
    s32 i;

    for (i = 0; i < 12; i++) {
        v.x = Between(-8.0f, 8.0f);
        v.y = Between(-2.0f, 11.0f);
        v.z = Between(-8.0f, 8.0f);
        col.r = 255;
        col.g = 110 + (frand() & 127);
        col.b = 40;
        col.a = 230;
        Mg10FxEmit(g.fire, at, &v, Between(70.0f, 130.0f), 4.0f, 18 + (frand() & 7), &col);
        if (i < 6) {
            v.y += 1.0f;
            col.r = col.g = col.b = 60 + (frand() & 63);
            col.a = 180;
            Mg10FxEmit(g.smoke, at, &v, 90.0f, 3.0f, 30 + (frand() & 15), &col);
        }
    }
    col.r = 255;
    col.g = 200;
    col.b = 110;
    col.a = 255;
    v.x = v.y = v.z = 0.0f;
    Mg10FxEmit(g.glow, at, &v, 420.0f, 14.0f, 14, &col);
}

static void HeroBurn(MG10HERO *h)
{
    HuVecF at = h->pos;

    at.y += 180.0f;
    h->n[2]--;
    Mg10Popup(&at, h->no, -1);
    Mg10Se(M1005_SE_HEART);
    omVibrate(h->no, 20, 6, 6);
    if (Mg10HeroHurt(h, 1)) {
        CharFXPlay(h->charNo, 0x121);
        h->n[2] = 0;
        h->to.x = (h->pos.x < -200.0f ? -0.2f : (h->pos.x > 200.0f ? 0.2f : 0.0f)) * 400.0f / 60.0f;
        h->to.y = h->to.z = 400.0f / 60.0f;
        Mg10HeroMot(h, H_WRIGGLE, -1, 1.0f);
        Mg10HeroState(h, ST_THROWN);
        return;
    }
    CharFXPlay(h->charNo, 0x123);
    h->now = -1;
    Mg10HeroMot(h, H_HIT, -1, 1.0f);
    Mg10HeroState(h, ST_HURT);
}

static s32 BallsFlying(void)
{
    s32 i, n = 0;

    for (i = 0; i < BALLS; i++) {
        n += g.ball[i].on;
    }
    return n;
}

static void BallsFrame(void)
{
    GXColor col = { 255, 140, 40, 200 };
    HuVecF v;
    MG10HERO *h;
    BALL *b;
    s32 i;

    v.x = v.y = v.z = 0.0f;
    for (i = 0; i < BALLS; i++) {
        b = &g.ball[i];
        ModelShow(b->mdl, b->on);
        if (!b->on) {
            continue;
        }
        VECAdd(&b->pos, &b->vel, &b->pos);
        if (b->mdl >= 0) {
            Hu3DModelPosSetV(b->mdl, &b->pos);
            Hu3DModelRotSet(b->mdl, b->vel.y < 0.0f ? 90.0f : -90.0f, 0.0f, 0.0f);
        }
        if ((mg10.count + i) & 1) {
            Mg10FxEmit(g.fire, &b->pos, &v, Between(70.0f, 110.0f), -3.0f, 14, &col);
        }
        if (b->vel.y > 0.0f) {
            b->on = b->pos.y < 2200.0f;
            continue;
        }
        if (!b->heard && b->pos.y < b->floor + 700.0f) { /* a little before it is there */
            b->heard = 1;
            Mg10Se(M1005_SE_NEAR);
        }
        if (b->pos.y > b->floor + 80.0f) {
            continue;
        }
        b->on = 0;
        Mg10Se(M1005_SE_HIT);
        Explode(&b->pos);
        if (b->target >= 0) {
            h = &mg10Hero[b->target];
            Mg10CamPlay(CAM_HIT, 0);
            if (!h->out) {
                HeroBurn(h);
            }
        }
        else {
            Mg10Quake(12, 10.0f);
        }
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void HeroFrame(MG10HERO *h)
{
    switch (h->state) {
        case ST_TREMBLE:
            if (h->time == h->wait) {
                Mg10HeroMot(h, H_TREMBLE, -1, 1.0f);
            }
            break;
        case ST_HURT:
            if (Mg10HeroMotEnd(h) || h->time > 90) {
                Mg10HeroMot(h, H_GROGGY, -1, 1.0f);
                Mg10HeroState(h, ST_GROGGY);
            }
            break;
        case ST_THROWN: /* off his pedestal, towards the camera */
            h->pos.x += h->to.x;
            h->pos.y += h->to.y;
            h->pos.z += h->to.z;
            h->to.y -= FALL;
            h->rot.x = Mg10Clamp(h->rot.x + 1.5f, 0.0f, 30.0f);
            if (h->pos.z > 1500.0f || h->time > 300) {
                h->rot.x = 0.0f;
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
            }
            break;
    }
}

/* everybody who is in */
static void HeroesMot(s32 mot, s32 next)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out) {
            Mg10HeroMot(&mg10Hero[i], mot, next, 1.0f);
        }
    }
}

/* ---- every frame --------------------------------------------------------------------------------------------- */
static void HallFrame(void)
{
    s32 i, t = mg10.count % SKY_ROUND;
    f32 to = g.dark ? 0.15f : 1.0f, level;

    if (t == 171) {
        Mg10Se(M1005_SE_THUNDER);
    }
    ModelShow(g.bolt[0], t >= 171 && t < 189 && (t - 171) % 6 < 4);
    ModelShow(g.bolt[1], t >= 330 && t < 344 && (t - 330) % 6 < 4); /* guess */
    g.lightLevel += Mg10Clamp(to - g.lightLevel, -0.03f, 0.03f);
    if (g.beams >= 0) { /* in the opening the six beams go on one after the other, then the lamps */
        level = mg10.step == MG10_STEP_OPENING ? Mg10Clamp((mg10.count - 215) / 49.0f, 0.0f, 1.0f) : 1.0f;
        ModelShow(g.beams, level > 0.0f);
        Hu3DModelTPLvlSet(g.beams, level * g.lightLevel);
    }
    if (g.lights >= 0) {
        level = mg10.step == MG10_STEP_OPENING ? Mg10Clamp((mg10.count - 273) / 20.0f, 0.0f, 1.0f) : 1.0f;
        ModelShow(g.lights, level > 0.0f);
        Hu3DModelTPLvlSet(g.lights, level * g.lightLevel);
    }
    g.ringTime = g.ringOn ? g.ringTime + 1 : 0;
    for (i = 0; i < 4; i++) {
        ModelShow(g.ring[i], g.ringOn >> i & 1);
        if (g.ring[i] >= 0) { /* it is flat in the file; it rises to a fifth of its height in 57 frames */
            Hu3DModelScaleSet(g.ring[i], 1.0f, 1.0f + 199.0f * sinf(Mg10Clamp(g.ringTime / 57.0f, 0.0f, 1.0f) * 1.5707963f), 1.0f);
        }
    }
    for (i = 0; i < 3; i++) {
        ModelShow(g.band[i], i == g.bandNow);
    }
}

/* for the app. 0: seconds, bit 5 he can throw, bit 6 the computer plays him, bit 7 the heroes choose. 1: round 1-5 (0 = not
 * yet), the friend of the last throw (7 = none) from bit 3 on. 2 and 3: full lines of every hero, four bits each, 15 = out */
static void Info(void)
{
    s32 v[4], i, sec = Mg10TimerSec();

    for (i = 0; i < 4; i++) {
        v[i] = mg10Hero[i].out ? 15 : mg10Hero[i].n[1];
    }
    BowserModeLiveInfo(0, (sec > 15 ? 15 : sec) | (g.phase == PH_THROW ? 32 : 0) | (mg10Bk.com ? 64 : 0) | (g.phase == PH_CHOOSE ? 128 : 0));
    BowserModeLiveInfo(1, (g.round + 1) | ((g.drawnNum > 0 ? g.drawn[g.drawnNum - 1] : 7) << 3));
    BowserModeLiveInfo(2, v[0] | (v[1] << 4));
    BowserModeLiveInfo(3, v[2] | (v[3] << 4));
}

static void Frame(void)
{
    s32 i;

    if (g.phase == PH_CHOOSE) {
        ChooseFrame();
    }
    else if (g.phase == PH_THROW) {
        BowserPlay();
    }
    DieCues();
    DieFrame();
    SheetFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    BallsFrame();
    HallFrame();
    if (mg10.mode) {
        Info();
    }
}

/* ---- setup --------------------------------------------------------------------------------------------------- */
static void SpritesCreate(void)
{
    ANIMDATA *card = Mg10Anim(M1005_DATA_CARD), *icon = Mg10Anim(M1005_DATA_ICON), *hand = Mg10Anim(M1005_DATA_HAND), *strip = Mg10Anim(M1005_DATA_STRIP);
    s32 i, k, c;

    for (i = 0; i < SHEETS; i++) {
        g.card[i] = -1;
    }
    g.hand = g.strip = -1;
    if (card == NULL || icon == NULL || hand == NULL || strip == NULL) {
        return;
    }
    for (i = 0; i < SHEETS; i++) {
        g.card[i] = HuSprGrpCreate(1 + 2 * CELLS);
        for (k = 0; k < 1 + 2 * CELLS; k++) {
            c = (k - 1) % CELLS;
            HuSprGrpMemberSet(g.card[i], k, HuSprCreate(k == 0 ? card : icon, k == 0 ? 76 : (k <= CELLS ? 75 : 74), 0));
            HuSprPosSet(g.card[i], k, k == 0 ? 0.0f : CELL * (c % 3 - 1) - 0.5f, k == 0 ? 0.0f : CELL * (c / 3 - 1) - 0.5f);
            HuSprAttrSet(g.card[i], k, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
        }
    }
    g.strip = HuSprGrpCreate(1 + 2 * ROUNDS);
    for (k = 0; k < 1 + 2 * ROUNDS; k++) {
        c = (k - 1) % ROUNDS;
        HuSprGrpMemberSet(g.strip, k, HuSprCreate(k <= ROUNDS ? strip : icon, k == 0 ? 78 : 77, k == 0 ? 0 : 1));
        HuSprPosSet(g.strip, k, k == 0 ? 320.0f : 320.0f + 37.0f * (c - 2), 402.0f);
        HuSprAttrSet(g.strip, k, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
    }
    g.hand = HuSprGrpCreate(4);
    for (k = 0; k < 4; k++) {
        HuSprGrpMemberSet(g.hand, k, HuSprCreate(hand, 50 + k, k));
        HuSprAttrSet(g.hand, k, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
    }
}

static void Setup(void)
{
    static HuVecF eye = { 150.0f, 2600.0f, 100.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, -300.0f };
    static const f32 x[4] = { -300.0f, -100.0f, 100.0f, 300.0f };
    MG10HERO *h;
    s16 mdl;
    s32 i;

    memset(&g, 0, sizeof(g));
    g.round = -1;
    g.stamp = -1;
    g.face = -1;
    g.spinSe = -1;
    g.cueMove = -1;
    g.lightLevel = 1.0f;
    g.spin = 0.2f;
    MTXIdentity(g.dieMtx);
    mg10CamAdd.x = mg10CamAdd.y = mg10CamAdd.z = 0.0f;
    mg10CamTurn.x = mg10CamTurn.y = mg10CamTurn.z = 0.0f;
    Hu3DShadowCreate(40.0f, 500.0f, 4000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    mdl = Mg10Model(M1005_DATA_SKY);
    if (mdl >= 0) {
        Hu3DModelLayerSet(mdl, 0);
    }
    for (i = 0; i < 2; i++) {
        g.bolt[i] = Mg10Model(M1005_DATA_BOLT1 + i);
        if (g.bolt[i] >= 0) {
            Hu3DModelLayerSet(g.bolt[i], 0);
        }
    }
    Mg10Model(M1005_DATA_HALL);
    g.beams = Mg10Model(M1005_DATA_BEAMS);
    g.lights = Mg10Model(M1005_DATA_LIGHTS);
    if (g.beams >= 0) {
        Hu3DModelLayerSet(g.beams, 1);
    }
    if (g.lights >= 0) {
        Hu3DModelLayerSet(g.lights, 1);
    }
    for (i = 0; i < 4; i++) {
        mdl = Mg10Model(M1005_DATA_PEDESTAL1 + i);
        if (mdl >= 0) {
            Hu3DModelPosSet(mdl, x[i], 0.0f, 0.0f);
            Hu3DModelShadowMapSet(mdl);
        }
        g.ring[i] = Mg10Model(M1005_DATA_RING1 + i);
        if (g.ring[i] >= 0) {
            Hu3DModelPosSet(g.ring[i], x[i], FLOOR_Y, 0.0f);
            Hu3DModelLayerSet(g.ring[i], 3);
        }
    }
    mdl = Mg10Model(M1005_DATA_TABLE);
    if (mdl >= 0) {
        Hu3DModelPosSet(mdl, 0.0f, TABLE_Y, TABLE_Z);
        Hu3DModelShadowMapSet(mdl);
    }
    for (i = 0; i < 3; i++) {
        g.band[i] = Mg10Model(M1005_DATA_BAND_KOOPA + i);
        if (g.band[i] >= 0) {
            Hu3DModelPosSet(g.band[i], 0.0f, TABLE_Y, TABLE_Z);
        }
    }
    g.markScroll = g.band[2] < 0 ? -1 : Hu3DTexScrollCreate(g.band[2], "mg0k05_1005_mark");
    g.die = Mg10Model(M1005_DATA_DICE);
    if (g.die >= 0) {
        Hu3DModelShadowSet(g.die);
        Hu3DModelLayerSet(g.die, 2);
        Hu3DModelDispOff(g.die);
    }
    for (i = 0; i < BALLS; i++) {
        g.ball[i].mdl = i ? Again(g.ball[0].mdl) : Mg10Model(M1005_DATA_FIREBALL);
        ModelShow(g.ball[i].mdl, 0);
    }
    Mg10CamFile(M1005_DATA_CAMERA);
    Mg10CamHold(CAM_OPENING, 0);
    g.smoke = Mg10FxCreate(Mg10Anim(M1005_DATA_SMOKE), 0, 100, 0);
    g.fire = Mg10FxCreate(Mg10Anim(M1005_DATA_FIRE), 0, 128, 1);
    g.glow = Mg10FxCreate(Mg10Anim(M1005_DATA_GLOW), 0, 16, 1);
    SpritesCreate();
    SheetsDeal();
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = x[i];
        h->pos.y = FLOOR_Y;
        h->n[0] = h->n[3] = -1;
        h->f[0] = 170.0f + 100.0f * i;
        h->f[1] = 400.0f;
        Mg10HeroMot(h, H_LOOK, -1, 1.0f);
        Mg10HeroState(h, ST_STAND);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT * 0.8f);
    mg10Bk.pos.y = -100.0f;
    mg10Bk.pos.z = -1450.0f;
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
    HallFrame();
    DieFrame();
    BallsFrame();
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
static void Opening(void)
{
    /* the lights of the hall go on: frame, sound */
    static const s16 on[][2] = {
        { 223, M1005_SE_LIGHT1 }, { 231, M1005_SE_LIGHT1 }, { 240, M1005_SE_LIGHT1 }, { 248, M1005_SE_LIGHT1 }, { 256, M1005_SE_LIGHT1 }, { 264, M1005_SE_LIGHT1 },
        { 273, M1005_SE_LIGHT2 }, { 305, M1005_SE_LIGHT1S }, { 324, M1005_SE_LIGHT1S }, { 338, M1005_SE_LIGHT1S }, { 350, M1005_SE_LIGHT1S }, { 355, M1005_SE_LIGHT1S },
        { 388, M1005_SE_LIGHT3 },
    };
    s32 i, k;

    Mg10CamPlay(CAM_OPENING, 0);
    for (i = 0; i <= 400; i++) {
        for (k = 0; k < (s32)(sizeof(on) / sizeof(on[0])); k++) {
            if (on[k][0] == i) {
                Mg10Se(on[k][1]);
            }
        }
        HuPrcVSleep();
    }
}

static void Choose(void)
{
    static const f32 at[4][2] = { { 80.0f, 112.0f }, { 560.0f, 112.0f }, { 80.0f, 246.0f }, { 560.0f, 246.0f } };
    MG10HERO *h;
    SHEET *s;
    s32 i;

    for (i = 0; i < SHEETS; i++) {
        g.sheet[i].on = 1;
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->wait = MG10_SEC(Between(8.0f, 10.0f));
        h->f[2] = 0.0f;
    }
    Mg10Se(M1005_SE_OPEN);
    HeroesMot(H_THINK, -1);
    Mg10TimerSet(CHOOSE_TIME);
    g.phase = PH_CHOOSE;
    while (Taken() < 4 && mg10.timer != 0) {
        HuPrcVSleep();
    }
    g.phase = PH_NONE;
    Mg10TimerSet(-1);
    for (i = 0; i < 4; i++) {
        if (mg10Hero[i].n[0] < 0) {
            Take(&mg10Hero[i], FreeSheet());
        }
    }
    Sleep(18);
    Mg10Se(M1005_SE_FLY);
    for (i = 0; i < SHEETS; i++) {
        s = &g.sheet[i];
        if (s->owner < 0) {
            s->on = 0;
        }
        else {
            s->toX = at[s->owner][0];
            s->toY = at[s->owner][1];
        }
    }
    Sleep(90);
}

static void Throw(s32 cam)
{
    char text[24];
    s32 i;

    Mg10BowserMot(MP10BK_BNG_READY00A, MP10BK_BNG_READY00B, 15, 0);
    sprintf(text, g.round == ROUNDS - 1 ? "Last round" : "Round %d", g.round + 1);
    Mg10Text(text);
    Sleep(90);
    Mg10Text(NULL);
    CutOut();
    Mg10CamPlay(CAM_CHOICE + cam, 0);
    CutIn();
    Mg10BowserMot(MP10BK_BNG_READY00C, MP10BK_BNG_READY00D, 10, 0);
    WaitMove(MP10BK_BNG_READY00C);
    g.dieSize = 0.0f;
    g.spin = 0.2f;
    g.shake = 0;
    g.thrown = 0;
    g.face = -1;
    g.dieState = DIE_HAND;
    g.spinSe = Mg10Se(M1005_SE_SPIN);
    g.comTime = MG10_SEC(Between(3.0f, 6.0f));
    g.comShake = MG10_SEC(Between(0.0f, 3.0f));
    g.bandNow = 1;
    Mg10TimerSet(THROW_TIME);
    g.phase = PH_THROW;
    while (!g.thrown && mg10.timer != 0) {
        HuPrcVSleep();
    }
    g.phase = PH_NONE;
    g.shake = 0;
    Mg10TimerSet(-1);
    Mg10BowserMot(MP10BK_BNG_THROW00, MP10BK_IDLE00, 6, 0);
    for (i = 0; i < 120 && g.dieState == DIE_HAND; i++) {
        HuPrcVSleep();
    }
    if (g.dieState == DIE_HAND) { /* without his model there is no move to wait for */
        DieLeave();
    }
    Mg10SeStop(g.spinSe);
    g.spinSe = -1;
    Sleep(6);
    CutOut();
    Mg10CamPlay(CAM_RESULT, 0);
    CutIn();
    while (g.dieState == DIE_FLY) {
        HuPrcVSleep();
    }
}

/* his friend is stamped on all sheets; 1 = somebody had one */
static s32 Stamp(void)
{
    SHEET *s;
    s32 i, k, n = 0;

    for (i = 0; i < SHEETS; i++) {
        s = &g.sheet[i];
        for (k = 0; k < CELLS; k++) {
            if (s->owner >= 0 && s->kind[k] == g.face && !s->mark[k]) {
                s->mark[k] = 2;
                n++;
            }
        }
    }
    if (n > 0) {
        Mg10Se(M1005_SE_STAMP_UP);
    }
    g.stamp = 0;
    Sleep(30);
    if (n > 0) {
        Mg10Se(M1005_SE_STAMP);
    }
    Sleep(50);
    for (i = 0; i < SHEETS; i++) {
        s = &g.sheet[i];
        for (k = 0; k < CELLS; k++) {
            if (s->mark[k] == 2) {
                s->mark[k] = 1;
                omVibrate(s->owner, 12, 6, 6);
            }
        }
        SheetCount(s);
    }
    g.stamp = -1;
    if (n > 0) {
        Mg10Se(M1005_SE_STAMP);
        Sleep(60);
    }
    return n > 0;
}

static void Lines(void)
{
    MG10HERO *h;
    HuVecF p, v;
    GXColor grey = { 190, 180, 200, 180 };
    s32 i, k, fresh = 0, lines[4];

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        lines[i] = g.sheet[h->n[0]].lines;
        if (lines[i] > h->n[1]) {
            fresh |= 1 << i;
        }
        h->n[1] = lines[i];
    }
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (fresh >> i & 1) {
            CharFXPlay(h->charNo, 0x123);
            Mg10HeroMot(h, H_SORROW, H_SORROW_L, 1.0f);
        }
        else if (lines[i] < h->hearts) {
            Mg10HeroMot(h, H_GLAD, H_GLAD_L, 1.0f);
        }
    }
    g.blink = 1;
    if (fresh) {
        g.ringOn = fresh;
        Mg10Se(M1005_SE_LINE);
        Mg10BowserMot(MP10BK_WHOOP00, MP10BK_IDLE00, 15, 0); /* which of his glad moves it is, is a guess */
        Sleep(60);
    }
    else { /* he stamps his foot */
        Mg10BowserMot(MP10BK_CHAGRINED00, MP10BK_IDLE00, 15, 0);
        for (i = 0; i < 60; i++) {
            if (i == 15 || i == 45) {
                Mg10CamPlay(CAM_STAMP, 0);
                for (k = 0; k < 8; k++) {
                    p.x = 270.0f + Between(-60.0f, 60.0f);
                    p.y = -90.0f;
                    p.z = -1310.0f + Between(-60.0f, 60.0f);
                    v.x = Between(-5.0f, 5.0f);
                    v.y = Between(1.0f, 4.0f);
                    v.z = Between(-2.0f, 6.0f);
                    Mg10FxEmit(g.smoke, &p, &v, 90.0f, 3.0f, 30, &grey);
                }
            }
            HuPrcVSleep();
        }
    }
    Sleep(90);
    g.ringOn = 0;
    g.blink = 0;
    Sleep(60);
    HeroesMot(H_IDLE, -1);
}

/* nothing can change any more: everybody has all lines, or more than he has hearts */
static s32 Settled(void)
{
    s32 i, full = 1, lost = 1;

    for (i = 0; i < 4; i++) {
        full &= mg10Hero[i].n[1] >= LINES;
        lost &= mg10Hero[i].n[1] >= mg10Hero[i].hearts;
    }
    return full || lost;
}

/* the bill */
static void Fire(void)
{
    /* where the balls fall when nobody has a line, metres: four groups of four, two of each */
    static const f32 hole[16][2] = {
        { -4.684f, 2.11f }, { -4.082f, 1.73f }, { -3.441f, 1.928f }, { -2.857f, 2.431f }, { -2.254f, 1.868f }, { -1.652f, 2.155f }, { -1.011f, 1.499f }, { -0.427f, 2.017f },
        { 0.479f, 1.912f }, { 1.081f, 1.833f }, { 1.722f, 1.523f }, { 2.306f, 1.947f }, { 2.833f, 1.649f }, { 3.435f, 1.911f }, { 4.076f, 1.534f }, { 4.66f, 1.176f },
    };
    static const s8 pair[6][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 2 }, { 1, 3 }, { 2, 3 } };
    GXColor flash = { 255, 190, 80, 255 };
    HuVecF from, to, v;
    MG10HERO *h;
    s16 order[8];
    s32 i, k, some = 0, more;

    g.dark = 1;
    Mg10Se(M1005_SE_DARK);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->n[2] = h->n[1];
        some |= h->n[1] > 0;
        h->wait = 1 + Dice(12);
        Mg10HeroState(h, ST_TREMBLE);
    }
    for (i = 0; i < SHEETS; i++) {
        g.sheet[i].on = 0;
    }
    g.round = -1; /* the strip goes, too */
    Sleep(60);
    Mg10CamPlay(CAM_SPIT, 0);
    Mg10BowserMot(MP10BK_BNG_ATTACK00, MP10BK_IDLE00, 15, 0);
    Sleep(90);
    for (i = 0; i < 10; i++) {
        from.x = 0.0f; /* his mouth in this part of the move */
        from.y = 830.0f;
        from.z = -1330.0f;
        to.x = Between(-200.0f, 200.0f);
        to.y = from.y + BALL_HIGH;
        to.z = from.z - Between(300.0f, 700.0f);
        BallStart(&from, &to, -1, 0.0f);
        Mg10Se(M1005_SE_SPIT);
        v.x = v.y = v.z = 0.0f;
        Mg10FxEmit(g.glow, &from, &v, 380.0f, 10.0f, 9, &flash);
        Sleep(6);
    }
    WaitMove(MP10BK_BNG_ATTACK00);
    CutOut();
    for (i = 0; i < BALLS; i++) {
        g.ball[i].on = 0;
    }
    Mg10CamPlay(some ? CAM_LINES : CAM_NONE, 0);
    CutIn();
    if (some) {
        Mg10BowserMot(MP10BK_WHOOP00, MP10BK_IDLE00, 15, 0);
        for (i = 0; i < 4; i++) {
            if (mg10Hero[i].n[1] == 0) {
                Mg10HeroMot(&mg10Hero[i], H_WRIGGLE, -1, 1.0f);
            }
        }
        for (k = 0, more = 1; more; k++) { /* every 0.4 seconds one for everybody who still has a line */
            more = 0;
            for (i = 0; i < 4; i++) {
                h = &mg10Hero[i];
                if (!h->out && k < h->n[1]) {
                    more = 1;
                    from = h->pos;
                    from.y += BALL_HIGH;
                    BallStart(&from, &h->pos, i, h->pos.y);
                }
            }
            Sleep(more ? 24 : 1);
        }
    }
    else {
        for (i = 0; i < 4; i++) {
            k = Dice(6);
            order[i * 2] = i * 4 + pair[k][0];
            order[i * 2 + 1] = i * 4 + pair[k][1];
        }
        Shuffle(order, 8);
        for (i = 0; i < 8; i++) {
            to.x = hole[order[i]][0] * MG10_M;
            to.y = -100.0f;
            to.z = hole[order[i]][1] * MG10_M;
            from = to;
            from.y += BALL_HIGH;
            BallStart(&from, &to, -1, to.y);
            Sleep(12);
        }
    }
    while (BallsFlying() > 0) {
        HuPrcVSleep();
    }
    Sleep(120);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->n[1] == 0) {
            CharFXPlay(h->charNo, 0x124);
            Mg10HeroMot(h, H_RELIEF, H_RELIEF_L, 1.0f);
        }
    }
    Sleep(90);
}

static void Play(void)
{
    s16 cam[ROUNDS];
    s32 i;

    for (i = 0; i < ROUNDS; i++) {
        cam[i] = i;
    }
    Shuffle(cam, ROUNDS);
    Choose();
    for (i = 0; i < ROUNDS && !Settled(); i++) {
        g.round = i;
        Throw(cam[i]);
        Sleep(12);
        DieSlideStart();
        Sleep(60);
        g.drawn[g.drawnNum++] = g.face;
        Mg10Se(M1005_SE_NOTE);
        if (g.markScroll >= 0) {
            Hu3DTexScrollPosSet(g.markScroll, 0.0f, g.face / 6.0f, 0.0f);
        }
        g.bandNow = 2;
        Stamp();
        Sleep(120);
        CutOut();
        Mg10CamHold(CAM_OPENING, 1);
        CutIn();
        Mg10Se(M1005_SE_SMOKE);
        DieSmoke();
        g.dieState = DIE_OFF;
        Lines();
        g.bandNow = 0;
    }
    Fire();
}

static const MG10DEF def = { 5, MP10MUS_K_003, M1005_SE_AMB, cues, Setup, Opening, Play, NULL, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
