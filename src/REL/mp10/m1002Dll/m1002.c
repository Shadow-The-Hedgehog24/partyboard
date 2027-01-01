/* High Dive (mg0k02 of Mario Party 10): Bowser jumps out of sight and comes down on one of two platforms, three times.
 * Whoever stands on it loses two hearts. Numbers are those of MP10's own code unless a line says "guess". */
#include "mp10/mp10mg.h"
#include "mp10/m1002_data.h"

#define ROUNDS 3
#define DAMAGE 2
#define SIDE_X 550.0f            /* middle of a platform */
#define RUN_SPEED (1200.0f / 60.0f)
#define ZONE 320.0f              /* the hero runs so far from the middle, then he jumps over */
#define JUMP_TO 300.0f
#define HIT 420.0f
#define FLY_TIME 342             /* 5.7 s */
#define FLY_HIGH 10000.0f
#define FLY_SEE 1500.0f          /* over this he is not on the TV */
#define INTRO_TIME 154
#define SINK -20.0f

#define CAM_OP 0
#define CAM_ZOOM 1
#define CAM_STAMP 2
#define CAM_QUAKE 3

enum { H_LOOK, H_IDLE1, H_IDLE, H_RUN, H_JUMP_A, H_JUMP_B, H_JUMP_C, H_SURPRISE, H_RELIEF, H_RELIEF_L, H_FLAT, H_FLAT_UP, H_WIN, H_WIN_L, H_NUM };

static const MG10MOVE heroMove[H_NUM] = {
    { MP10MOT_LOOK00, 0, 6, 1 },
    { MP10MOT_IDLE01, 0, 15, 1 },
    { MP10MOT_IDLE00, 0, 3, 1 },
    { MP10MOT_RUN00, 3, 3, 1 },
    { MP10MOT_JUMP00A, 4, 0, 0 },
    { MP10MOT_JUMP00B, 4, 20, 1 },
    { MP10MOT_JUMP00C, 0, 0, 0 },
    { MP10MOT_SURPRISE00, 0, 15, 0 },
    { MP10MOT_RELIEF00, 0, 6, 0 },
    { MP10MOT_RELIEF01, 0, 6, 1 },
    { MP10MOT_FLAT00, 0, 0, 0 },
    { MP10MOT_FLAT01, 0, 6, 0 },
    { MP10MOT_VICTORY00A, 23, 6, 0 },
    { MP10MOT_VICTORY00B, 23, 6, 1 },
};

static const s16 bowserMove[] = { MP10BK_IDLE00, MP10BK_JUMP03, MP10BK_JUMP01A, MP10BK_JUMP01B, MP10BK_HIPDROP00A, MP10BK_HIPDROP00B, MP10BK_LAUGH00, MP10BK_CHAGRINED00 };
static const s16 cues[] = M1002_CUES;

enum { ST_OPENING, ST_IDLE, ST_RUN, ST_JUMP, ST_RELIEF, ST_PRESSED, ST_STANDUP, ST_RETIRE, ST_GONE, ST_END };

#define PH_WAIT 0
#define PH_FLY 1
#define PH_LAND 2

static struct {
    s16 base[2];
    s16 thunder[3];
    f32 high[2];     /* the platforms */
    f32 highTo[2];
    s16 input;       /* heroes may run */
    s16 phase;
    s16 round;
    s16 pick;        /* the platform he comes down on: 0 left, 1 right */
    s16 comWait;
    s32 left;        /* frames until he lands */
    s32 *path;       /* how a flat hero sails away */
    MG10FX *smoke;
    MG10FX *dust[4];
} g;

static f32 HomeX(MG10HERO *h, s32 side)
{
    return (side ? SIDE_X : -SIDE_X) + (h->no - 1.5f) * 150.0f;
}

static f32 HomeZ(MG10HERO *h)
{
    return (h->no - 1.5f) * -120.0f;
}

static f32 Floor(f32 x)
{
    return g.high[x > 0.0f];
}

static s32 IsFlat(MG10HERO *h)
{
    return h->state == ST_PRESSED || h->state == ST_RETIRE || h->state == ST_GONE;
}

/* ---- the stage ----------------------------------------------------------------------------------------------- */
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

static void StageFrame(void)
{
    static const s16 flash[3][4][2] = {
        { { 4, 6 }, { 10, 13 }, { 17, 20 }, { 24, 28 } },
        { { 195, 197 }, { 201, 204 }, { 208, 211 }, { 215, 219 } },
        { { 425, 427 }, { 431, 434 }, { 438, 441 }, { 0, -1 } },
    };
    s32 i, k, on, t = mg10.count % 500;

    for (i = 0; i < 3; i++) {
        on = 0;
        for (k = 0; k < 4; k++) {
            on |= t >= flash[i][k][0] && t <= flash[i][k][1];
        }
        if (g.thunder[i] >= 0) {
            if (on) {
                Hu3DModelDispOn(g.thunder[i]);
            }
            else {
                Hu3DModelDispOff(g.thunder[i]);
            }
        }
        if (t == flash[i][0][0]) {
            Mg10Se((i & 1) ? M1002_SE_THUNDER2 : M1002_SE_THUNDER1);
        }
    }
    for (i = 0; i < 2; i++) {
        g.high[i] += Mg10Clamp(g.highTo[i] - g.high[i], -100.0f / 60.0f, 100.0f / 60.0f);
        if (g.base[i] >= 0) {
            Hu3DModelPosSet(g.base[i], 0.0f, g.high[i], 0.0f);
        }
    }
}

/* Bowser's shadow while he is in the air: soft from high up, dark when he is near. Each platform is drawn as a net of
 * its own, so nothing hangs over its edge. */
#define NET_R 5
#define NET_A 24

static u8 ShadowAt(f32 x, f32 z)
{
    f32 dx = x - mg10Bk.pos.x, dz = z - mg10Bk.pos.z;
    f32 high = Mg10Clamp(mg10Bk.pos.y / FLY_HIGH, 0.0f, 1.0f);
    f32 r = sqrtf(dx * dx + dz * dz);
    f32 in = 380.0f - 330.0f * high, out = 440.0f + 110.0f * high;

    r = 1.0f - Mg10Clamp((r - in) / (out - in), 0.0f, 1.0f);
    return (u8)(255.0f * (0.62f - 0.45f * high) * r * r);
}

static void ShadowVtx(s32 side, s32 ring, s32 k)
{
    f32 a = k * 6.2831853f / NET_A, r = 425.0f * ring / NET_R;
    f32 x = (side ? SIDE_X : -SIDE_X) + r * cosf(a), z = r * sinf(a);

    GXPosition3f32(x, g.high[side] + 16.0f, z);
    GXColor4u8(16, 0, 8, ShadowAt(x, z));
}

static void ShadowDraw(HU3DMODEL *model, Mtx mtx)
{
    s32 side, ring, k;

    if (g.phase != PH_FLY && mg10.step != MG10_STEP_OPENING) {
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
    for (side = 0; side < 2; side++) {
        for (ring = 0; ring < NET_R; ring++) {
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (NET_A + 1) * 2);
            for (k = 0; k <= NET_A; k++) {
                ShadowVtx(side, ring, k);
                ShadowVtx(side, ring + 1, k);
            }
            GXEnd();
        }
    }
}

/* big = he landed, else he stamps his foot. How many and how fast is MP10's, the sizes are matched by eye (guess). */
static void Smoke(f32 x, f32 y, f32 z, s32 big)
{
    static const s16 dustNum[4] = { 40, 30, 16, 8 };
    static GXColor grey = { 204, 168, 166, 90 };
    static GXColor brown = { 230, 200, 190, 255 };
    HuVecF pos, vel;
    f32 a, s, c, r, v;
    s32 i, k, n = big ? 50 : 16;

    for (i = 0; i < n; i++) {
        a = Mg10Rand() * 6.2831853f;
        s = sinf(a);
        c = cosf(a);
        r = (big ? 200.0f : 60.0f) * (0.8f + 0.4f * Mg10Rand());
        v = (big ? 14.0f : 6.0f) * (0.6f + 0.8f * Mg10Rand());
        pos.x = x + r * c;
        pos.y = y + 40.0f * Mg10Rand();
        pos.z = z + r * s;
        vel.x = v * c;
        vel.y = 1.5f * Mg10Rand();
        vel.z = v * s;
        Mg10FxEmit(g.smoke, &pos, &vel, big ? 120.0f : 70.0f, 1.2f, 70 + (s32)(30.0f * Mg10Rand()), &grey);
    }
    for (k = 0; k < 4; k++) {
        n = big ? dustNum[k] : dustNum[k] / 4;
        for (i = 0; i < n; i++) {
            a = Mg10Rand() * 6.2831853f;
            r = (big ? 300.0f : 80.0f) * Mg10Rand();
            v = 3.0f + 12.0f * Mg10Rand();
            pos.x = x + r * cosf(a);
            pos.y = y + 10.0f;
            pos.z = z + r * sinf(a);
            vel.x = v * cosf(a);
            vel.y = 6.0f + 14.0f * Mg10Rand();
            vel.z = v * sinf(a);
            Mg10FxEmit(g.dust[k], &pos, &vel, 14.0f + 10.0f * Mg10Rand(), 0.0f, 60 + (s32)(40.0f * Mg10Rand()), &brown);
        }
    }
}

/* ---- heroes -------------------------------------------------------------------------------------------------- */
static void HeroRun(MG10HERO *h, s32 side)
{
    h->n[0] = side;
    h->to.x = HomeX(h, side);
    h->to.z = HomeZ(h);
    Mg10HeroMot(h, H_RUN, -1, 1.5f);
    Mg10HeroState(h, ST_RUN);
}

static void HeroRelief(MG10HERO *h)
{
    h->n[1] = 0;
    h->n[2] = 0;
    h->wait = MG10_SEC(0.8f + 0.4f * Mg10Rand());
    omVibrate(h->no, 10, 6, 6);
    Mg10HeroMot(h, H_SURPRISE, -1, 1.0f);
    Mg10HeroState(h, ST_RELIEF);
}

static void HeroPressed(MG10HERO *h)
{
    HuVecF at;
    s32 dead = Mg10HeroHurt(h, DAMAGE);

    at = h->pos;
    at.y += 350.0f;
    Mg10Popup(&at, h->no, -DAMAGE);
    Mg10Se(M1002_SE_HEART);
    Mg10Se(M1002_SE_FLAT);
    CharFXPlay(h->charNo, dead ? 0x123 : 0x119);
    omVibrate(h->no, 20, 6, 6);
    h->pos.y = Floor(h->pos.x);
    h->squash = 0.08f;
    if (dead) {
        h->rot.x = h->rot.z = 0.0f;
        h->rot.y = h->yaw = -10.0f + 20.0f * Mg10Rand();
    }
    Mg10HeroMot(h, H_FLAT, -1, 1.0f);
    Mg10HeroState(h, ST_PRESSED);
}

static void HeroStandUp(MG10HERO *h)
{
    Mg10Se(M1002_SE_FLAT_RETURN);
    Mg10HeroMot(h, H_FLAT_UP, -1, 1.0f);
    Mg10HeroState(h, ST_STANDUP);
}

/* the way he wants to go this frame: 0 left, 1 right, -1 stays */
static s32 HeroWish(MG10HERO *h)
{
    f32 x, y;
    u16 btn;

    if (!g.input) {
        return -1;
    }
    if (h->com) {
        if (--h->wait > 0) {
            return -1;
        }
        h->wait = 1 + MG10_SEC((1.5f - Mg10ComCurve(h)) * Mg10Rand());
        return frandmod(2);
    }
    Mg10HeroStick(h, &x, &y);
    btn = Mg10HeroBtn(h);
    if (x < -0.4f || (btn & PAD_BUTTON_B)) {
        return 0;
    }
    if (x > 0.4f || (btn & PAD_BUTTON_A)) {
        return 1;
    }
    return -1;
}

static void HeroFrame(MG10HERO *h)
{
    f32 *way;
    f32 d, t, s;
    s32 wish = -1, side;

    if (h->state == ST_IDLE || h->state == ST_RUN) {
        wish = HeroWish(h);
    }
    switch (h->state) {
        case ST_OPENING:
            if (h->n[1] == 0 && h->time >= h->n[2]) {
                h->n[1] = 1;
                Mg10HeroMot(h, H_IDLE1, -1, 1.0f);
            }
            if (h->n[1] == 1 && h->time >= h->n[3]) {
                h->n[1] = 2;
                Mg10HeroMot(h, H_SURPRISE, -1, 1.0f);
            }
            else if (h->n[1] == 2 && Mg10HeroMotEnd(h)) {
                h->n[1] = 0;
                HeroRun(h, 1);
            }
            break;
        case ST_IDLE:
            h->yaw = 0.0f;
            h->pos.y = Floor(h->pos.x);
            if (h->rot.y == 0.0f) {
                Mg10HeroMot(h, H_IDLE, -1, 1.0f);
            }
            if ((wish == 0 && h->pos.x > HomeX(h, 0)) || (wish == 1 && h->pos.x < HomeX(h, 1))) {
                HeroRun(h, wish);
            }
            break;
        case ST_RUN:
            if (wish >= 0 && wish != h->n[0]) {
                HeroRun(h, wish);
            }
            d = h->to.x - h->pos.x;
            h->yaw = d < 0.0f ? -90.0f : 90.0f;
            if (fabsf(d) <= RUN_SPEED) {
                h->pos.x = h->to.x;
                Mg10HeroState(h, ST_IDLE);
                Mg10HeroMot(h, H_IDLE, -1, 1.0f);
                if (h->n[1]) {
                    HeroRelief(h);
                }
                break;
            }
            h->pos.x += d < 0.0f ? -RUN_SPEED : RUN_SPEED;
            h->pos.z += Mg10Clamp(h->to.z - h->pos.z, -RUN_SPEED * 0.3f, RUN_SPEED * 0.3f);
            h->pos.y = Floor(h->pos.x);
            if (fabsf(h->pos.x + SIDE_X) > ZONE && fabsf(h->pos.x - SIDE_X) > ZONE) {
                /* over the gap */
                side = h->n[0];
                h->from = h->pos;
                h->to.x = side ? SIDE_X - JUMP_TO : -SIDE_X + JUMP_TO;
                h->to.z = HomeZ(h);
                h->f[0] = fabsf(h->to.x - h->from.x) / RUN_SPEED;
                h->f[0] = h->f[0] < 1.0f ? 1.0f : h->f[0];
                Mg10HeroMot(h, H_JUMP_A, H_JUMP_B, 1.0f);
                CharFXPlay(h->charNo, 0x10D);
                Mg10HeroState(h, ST_JUMP);
            }
            break;
        case ST_JUMP:
            t = h->time / h->f[0];
            t = t > 1.0f ? 1.0f : t;
            h->pos.x = h->from.x + (h->to.x - h->from.x) * t;
            h->pos.z = h->from.z + (h->to.z - h->from.z) * t;
            h->pos.y = h->from.y + (Floor(h->to.x) - h->from.y) * t + Mg10Arc(t, 100.0f);
            if (t >= 1.0f) {
                CharFXPlay(h->charNo, 0x10A);
                HeroRun(h, h->n[0]);
            }
            break;
        case ST_RELIEF:
            h->pos.y = Floor(h->pos.x);
            h->yaw = 0.0f;
            if (h->n[2] == 0 && Mg10HeroMotEnd(h)) {
                h->n[2] = 1;
                h->time = 0;
            }
            else if (h->n[2] == 1 && h->time >= h->wait) {
                h->n[2] = 2;
                Mg10HeroMot(h, H_RELIEF, -1, 1.0f);
            }
            else if (h->n[2] == 2 && Mg10HeroMotEnd(h)) {
                h->wait = 0;
                Mg10HeroState(h, ST_IDLE);
            }
            break;
        case ST_PRESSED:
            h->pos.y = Floor(h->pos.x);
            break;
        case ST_STANDUP:
            h->pos.y = Floor(h->pos.x);
            h->squash = Mg10Clamp(0.08f + h->time * 0.17f, 0.08f, 1.0f);
            if (h->time >= 8) {
                h->squash = 1.0f;
                h->blink = MG10_SEC(1.5f);
                h->wait = 0;
                Mg10HeroState(h, ST_IDLE);
            }
            break;
        case ST_RETIRE:
            if (g.path == NULL || h->time >= g.path[0]) {
                Mg10HeroShow(h, 0);
                Mg10HeroState(h, ST_GONE);
                break;
            }
            way = (f32 *)(g.path + 1) + h->time * 6;
            s = h->from.x != 0.0f ? h->yaw * 0.01745329f : 0.0f;
            h->pos.x = h->from.x + way[0] * cosf(s) + way[2] * sinf(s);
            h->pos.y = h->from.y + way[1];
            h->pos.z = h->from.z - way[0] * sinf(s) + way[2] * cosf(s);
            h->rot.x = way[3];
            h->rot.z = way[5];
            break;
    }
    if (!IsFlat(h)) {
        h->rot.y = Mg10Turn(h->rot.y, h->yaw, 25.0f);
        if (fabsf(Mg10Diff(h->rot.y, h->yaw)) < 0.01f) {
            h->rot.y = h->yaw;
        }
    }
    /* he stands in Bowser's shadow; MP10 reads the height for full light from its data, 100 m is a guess */
    d = sqrtf((h->pos.x - mg10Bk.pos.x) * (h->pos.x - mg10Bk.pos.x) + (h->pos.z - mg10Bk.pos.z) * (h->pos.z - mg10Bk.pos.z));
    h->bright = 1.0f;
    if (d < 550.0f && h->state != ST_RETIRE) {
        t = Mg10Clamp((mg10Bk.pos.y - h->pos.y) / FLY_HIGH, 0.0f, 1.0f);
        if (d > 440.0f) {
            t += (1.0f - t) * (d - 440.0f) / 110.0f;
        }
        h->bright = 0.4f + 0.6f * t;
    }
}

/* ---- Bowser -------------------------------------------------------------------------------------------------- */
static void Land(s32 side)
{
    mg10Bk.pos.y = 0.0f;
    g.highTo[side] = SINK;
    g.high[side] = SINK;
    Mg10BowserMot(MP10BK_HIPDROP00B, MP10BK_IDLE00, 2, 0);
    Mg10CamPlay(CAM_STAMP, 0);
    Smoke(mg10Bk.pos.x, SINK, mg10Bk.pos.z, 1);
}

static void BowserPick(void)
{
    s32 v = Mg10BowserTap(0);

    if (mg10Bk.com) {
        if (--g.comWait <= 0) {
            g.comWait = 1 + MG10_SEC(Mg10Rand());
            g.pick = frandmod(2);
        }
        return;
    }
    if (v >= 0) {
        g.pick = v & 1; /* the rest counts the taps */
    }
    if (mg10Bk.sx < -0.2f || (mg10Bk.btn & (PAD_BUTTON_LEFT | PAD_TRIGGER_L | PAD_BUTTON_B))) {
        g.pick = 0;
    }
    else if (mg10Bk.sx > 0.2f || (mg10Bk.btn & (PAD_BUTTON_RIGHT | PAD_TRIGGER_R | PAD_BUTTON_A))) {
        g.pick = 1;
    }
}

/* for the app: phase and round, time left, his pick, where the heroes are */
static void Info(void)
{
    s32 i, mask = Mg10HeroMask();

    for (i = 0; i < 4; i++) {
        mask |= (mg10Hero[i].pos.x > 0.0f) << (4 + i);
    }
    BowserModeLiveInfo(0, g.phase | (g.round << 2));
    BowserModeLiveInfo(1, g.left / 2);
    BowserModeLiveInfo(2, g.pick | (mg10Bk.com ? 2 : 0));
    BowserModeLiveInfo(3, mask);
}

static void Frame(void)
{
    s32 i;

    StageFrame();
    for (i = 0; i < 4; i++) {
        HeroFrame(&mg10Hero[i]);
    }
    mg10Bk.rot.y = -2.4f * mg10Bk.pos.x / MG10_M;
    if (mg10.mode) {
        Info();
    }
}

/* ---- the run of the game ------------------------------------------------------------------------------------- */
static void Setup(void)
{
    static const s16 base[2] = { 0, 1 };
    static HuVecF eye = { 0.0f, 4000.0f, 1.0f }, up = { 0.0f, 0.0f, -1.0f }, at = { 0.0f, 0.0f, 0.0f };
    ANIMDATA *anim;
    MG10HERO *h;
    s32 i;
    s16 sky, magma, no;

    memset(&g, 0, sizeof(g));
    Hu3DShadowCreate(30.0f, 500.0f, 6000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowPosSet(&eye, &up, &at);
    for (i = 0; i < 2; i++) {
        g.base[i] = Mg10Model(M1002_DATA_BASE_L + base[i]);
        if (g.base[i] >= 0) {
            Hu3DModelShadowMapSet(g.base[i]);
        }
    }
    Mg10Model(M1002_DATA_WALL);
    sky = Mg10Model(M1002_DATA_SKY);
    for (i = 0; i < 3; i++) {
        g.thunder[i] = Mg10Model(M1002_DATA_THUNDER_A + i);
    }
    magma = Mg10Model(M1002_DATA_MAGMA);
    Scroll(sky, "mg0k02_cloud", 1.0f / 5000.0f, 0.0f);
    Scroll(sky, "mg0k02_cloud03", 1.0f / 5000.0f, 0.0f);
    Scroll(magma, "magma01", 1.0f / 8000.0f, 1.0f / 8000.0f);
    no = Hu3DHookFuncCreate(ShadowDraw);
    if (no >= 0) {
        Hu3DModelLayerSet(no, 1);
        Hu3DModelCameraSet(no, HU3D_CAM0);
    }
    Mg10CamFile(M1002_DATA_CAMERA);
    Mg10CamHold(CAM_OP, 0);
    g.path = Mg10ReadWords32(M1002_DATA_RETIRE);
    g.smoke = Mg10FxCreate(Mg10Anim(M1002_DATA_SMOKE), 0, 100, 0);
    if (g.smoke != NULL) {
        g.smoke->drag = 0.94f;
    }
    anim = Mg10Anim(M1002_DATA_DUST);
    for (i = 0; i < 4; i++) {
        g.dust[i] = Mg10FxCreate(anim, i, 48, 0);
        if (g.dust[i] != NULL) {
            g.dust[i]->drag = 0.98f;
            g.dust[i]->fall = -0.6f;
        }
    }
    Mg10HeroCreate(heroMove, H_NUM);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        h->pos.x = HomeX(h, 0);
        h->pos.z = HomeZ(h);
        h->rot.y = h->yaw = 135.0f;
        h->n[2] = MG10_SEC(1.0f - 0.2f * Mg10Rand());
        h->n[3] = MG10_SEC(1.8f - 0.1f * Mg10Rand());
        Mg10HeroState(h, ST_OPENING);
    }
    Mg10BowserCreate(bowserMove, sizeof(bowserMove) / sizeof(bowserMove[0]), MG10_SCALE_GIANT);
    mg10Bk.pos.x = 900.0f;
    mg10Bk.pos.z = -12000.0f;
    Mg10BowserMot(MP10BK_IDLE00, -1, 0, 1);
}

static void Wait(s32 frames)
{
    while (frames-- > 0) {
        HuPrcVSleep();
    }
}

/* the camera comes down to the castle, he jumps over and lands where the heroes stood */
static void Opening(void)
{
    f32 t;
    s32 i;

    Mg10CamPlay(CAM_OP, 0);
    Wait(MG10_SEC(1.6f));
    Mg10BowserMot(MP10BK_JUMP03, -1, 6, 0);
    for (i = 1; i <= INTRO_TIME; i++) {
        t = (f32)i / INTRO_TIME;
        mg10Bk.pos.x = 900.0f + (-SIDE_X - 900.0f) * t;
        mg10Bk.pos.y = Mg10Arc(t, 4000.0f);
        mg10Bk.pos.z = -12000.0f * (1.0f - t);
        if (Mg10BowserIs(MP10BK_JUMP03) && Mg10BowserEnd()) {
            Mg10BowserMot(MP10BK_HIPDROP00A, -1, 15, 1);
        }
        HuPrcVSleep();
    }
    Land(0);
    Mg10RumbleAll(20);
    for (i = 0; i < 4; i++) {
        if (mg10Hero[i].state == ST_IDLE) {
            HeroRelief(&mg10Hero[i]);
        }
        else {
            mg10Hero[i].n[1] = mg10Hero[i].state == ST_RUN || mg10Hero[i].state == ST_JUMP;
        }
    }
    Wait(MG10_SEC(0.5f));
    while (!Mg10BowserIs(MP10BK_IDLE00) || !Mg10CamEnd()) {
        HuPrcVSleep();
    }
}

static void TakeOff(void)
{
    MG10HERO *h;
    s32 i;

    Mg10CamPlay(CAM_ZOOM, 1);
    g.highTo[0] = g.highTo[1] = 0.0f;
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->state != ST_PRESSED) {
            continue;
        }
        if (h->out) {
            h->from = h->pos;
            Mg10Se(M1002_SE_FLAT);
            Mg10HeroState(h, ST_RETIRE);
        }
        else {
            HeroStandUp(h);
        }
    }
}

/* 1 = somebody was hit, 2 = and is out now */
static s32 HitAll(void)
{
    MG10HERO *h;
    s32 i, hit = 0;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (h->out) {
            continue;
        }
        if (fabsf(h->pos.x - mg10Bk.pos.x) < HIT) {
            HeroPressed(h);
            hit |= h->out ? 3 : 1;
        }
        else if (h->state == ST_JUMP || h->state == ST_RUN) {
            h->n[1] = 1; /* he breathes again when he has arrived */
        }
        else {
            HeroRelief(h);
        }
    }
    return hit;
}

static s32 Busy(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!mg10Hero[i].out && mg10Hero[i].state != ST_IDLE && mg10Hero[i].state != ST_PRESSED) {
            return 1;
        }
    }
    return 0;
}

static void Round(void)
{
    f32 s, x;
    s32 t, fly = 0, hit;

    Wait(MG10_SEC(0.2f));
    g.phase = PH_FLY;
    g.left = FLY_TIME + 12;
    g.comWait = 0;
    TakeOff();
    Mg10TimerSet(5);
    g.input = 1;
    Mg10BowserMot(MP10BK_JUMP01A, -1, 6, 0);
    for (t = 1; fly < FLY_TIME; t++) {
        HuPrcVSleep();
        BowserPick();
        if (mg10.timer == 0) {
            Mg10TimerSet(-1);
            g.input = 0;
        }
        if (t < 12) {
            g.left--;
            continue;
        }
        fly++;
        g.left = FLY_TIME - fly;
        s = (f32)fly / FLY_TIME;
        x = g.pick ? SIDE_X : -SIDE_X;
        mg10Bk.pos.x += (x - mg10Bk.pos.x) / (g.left + 1);
        mg10Bk.pos.y = Mg10Arc(s, FLY_HIGH);
        mg10Bk.pos.z = 0.0f;
        Mg10BowserShow(mg10Bk.pos.y <= FLY_SEE);
        if (s >= 0.75f) {
            Mg10BowserMot(MP10BK_HIPDROP00A, -1, 15, 1);
        }
        else if (s >= 0.5f && !Mg10BowserIs(MP10BK_JUMP01B)) {
            Mg10BowserMot(MP10BK_JUMP01B, -1, 10, 0);
        }
        if (fly == FLY_TIME - 60) {
            Mg10CamPlay(CAM_ZOOM, 0);
        }
    }
    if (mg10.timer >= 0) {
        Mg10TimerSet(-1);
    }
    g.input = 0;
    mg10Bk.pos.x = g.pick ? SIDE_X : -SIDE_X;
    Mg10BowserShow(1);
    g.phase = PH_LAND;
    g.left = 0;
    Land(g.pick);
    hit = HitAll();
    while (!Mg10BowserIs(MP10BK_IDLE00)) {
        HuPrcVSleep();
    }
    if (hit & 2) {
        Mg10BowserMot(MP10BK_LAUGH00, MP10BK_IDLE00, 8, 0);
    }
    else if (hit == 0) {
        Mg10BowserMot(MP10BK_CHAGRINED00, MP10BK_IDLE00, 6, 0);
        for (t = 1; t <= 45; t++) {
            HuPrcVSleep();
            if (t == 15 || t == 45) {
                Smoke(mg10Bk.pos.x - 110.0f, SINK, mg10Bk.pos.z + 160.0f, 0); /* under his left foot */
                Mg10CamPlay(CAM_QUAKE, 0);
            }
        }
    }
    while (!Mg10BowserIs(MP10BK_IDLE00) || Busy()) {
        HuPrcVSleep();
    }
    g.phase = PH_WAIT;
}

static void Play(void)
{
    char text[24];

    for (g.round = 0; g.round < ROUNDS && Mg10HeroAlive() > 0; g.round++) {
        sprintf(text, "Turn %d of %d", g.round + 1, ROUNDS);
        Mg10Text(text);
        Wait(80);
        Mg10Text(NULL);
        Wait(15);
        Round();
    }
}

static void Ending(void)
{
    MG10HERO *h;
    s32 i;

    if (Mg10HeroAlive() == 0) {
        Mg10BowserMot(MP10BK_LAUGH00, MP10BK_IDLE00, 8, 0);
        return;
    }
    for (i = 0; i < 4; i++) {
        if (mg10Hero[i].state == ST_PRESSED && !mg10Hero[i].out) {
            HeroStandUp(&mg10Hero[i]);
        }
    }
    Wait(20);
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (!h->out) {
            h->yaw = 0.0f;
            Mg10HeroState(h, ST_END);
            Mg10HeroMot(h, H_WIN, H_WIN_L, 1.0f);
            CharFXPlay(h->charNo, 0x124);
        }
    }
    Mg10BowserMot(MP10BK_CHAGRINED00, MP10BK_IDLE00, 6, 0);
}

static const MG10DEF def = { 2, MP10MUS_K_001, M1002_SE_AMB, cues, Setup, Opening, Play, Ending, Frame };

void ObjectSetup(void)
{
    Mg10Start(&def);
}
