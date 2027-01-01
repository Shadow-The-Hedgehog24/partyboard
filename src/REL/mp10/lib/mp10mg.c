/* Shared code of the converted Mario Party 10 Bowser minigames, see include/mp10/mp10mg.h. */
#include "mp10/mp10mg.h"

#define HUD_PLATE 0
#define HUD_HEART 4
#define HUD_NOHEART 5
#define HUD_DIGIT 6
#define HUD_MINUS 16
#define HUD_PLUS 17
#define HUD_Y 438.0f
#define TAP_KEEP MG10_SEC(30.0f) /* so long after a tap in the app the computer leaves Bowser alone */

MG10WORK mg10;
MG10HERO mg10Hero[4];
MG10BOWSER mg10Bk;

static const MG10MOVE *heroMoves;
static s32 heroMoveNum;

/* the players' colours, as the companion app shows them: red, green, yellow, blue (MP10 has blue, red, green, yellow) */
static const GXColor playerCol[4] = { { 255, 90, 90, 255 }, { 90, 220, 90, 255 }, { 255, 210, 60, 255 }, { 70, 170, 255, 255 } };

/* ---- helpers ----------------------------------------------------------------------------------------------- */
f32 Mg10Rand(void)
{
    return (frand() & 0x7FFF) / 32768.0f;
}

f32 Mg10Clamp(f32 v, f32 lo, f32 hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

f32 Mg10Diff(f32 a, f32 b)
{
    f32 d = a - b;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

f32 Mg10Ease(f32 t)
{
    t = Mg10Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

f32 Mg10Arc(f32 t, f32 high)
{
    t = Mg10Clamp(t, 0.0f, 1.0f) * 2.0f - 1.0f;
    return high * (1.0f - t * t);
}

f32 Mg10Turn(f32 yaw, f32 to, f32 step)
{
    f32 d = Mg10Diff(to, yaw);

    return yaw + Mg10Clamp(d, -step, step);
}

static void *DataRead(s32 dataNum)
{
    void *data = HuDataReadNumHeapShortForce(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);

    if (data == NULL) {
        OSReport("m10%02d: could not read file %d\n", mg10.def->no, dataNum & 0xFFFF);
    }
    return data;
}

s16 Mg10Model(s32 dataNum)
{
    void *data = DataRead(dataNum);
    s16 mdl;

    if (data == NULL) {
        return -1;
    }
    mdl = Hu3DModelCreate(data);
    Hu3DModelCameraSet(mdl, HU3D_CAM0);
    return mdl;
}

ANIMDATA *Mg10Anim(s32 dataNum)
{
    void *data = DataRead(dataNum);

    return data == NULL ? NULL : HuSprAnimRead(data);
}

s32 Mg10Se(s32 id)
{
    s32 se = id < 0 ? -1 : Mp7SndSeGet(id);

    return se < 0 ? -1 : HuAudFXPlay(se);
}

void Mg10SeStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void Mg10RumbleAll(s32 frames)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        omVibrate(i, frames, 6, 6);
    }
}

/* ---- camera ------------------------------------------------------------------------------------------------- */
typedef struct {
    HuVecF pos;
    HuVecF target;
    HuVecF up;
    f32 fov;
} CAMFRAME;

static u8 *camData;
static s32 camMove, camTime, camBack, camPlaying;
static s32 quakeTime, quakeMax;
static f32 quakePower;
HuVecF mg10CamTurn;               /* only what it looks at is moved */
HuVecF mg10CamAdd;                /* moved out of the way of the camera's file, for games that follow something */

static CAMFRAME *CamMove(s32 move, s32 *num)
{
    s32 *head = (s32 *)(camData + 4) + move * 2;

    *num = head[0];
    return (CAMFRAME *)(camData + head[1]);
}

static void CamUpdate(void)
{
    CAMFRAME *f;
    HuVecF pos, target;
    f32 p;
    s32 num;

    if (camData == NULL) {
        return;
    }
    f = CamMove(camMove, &num);
    if (camPlaying && ++camTime >= num) {
        camTime = num - 1;
        camPlaying = 0;
    }
    camTime = camTime < 0 ? 0 : (camTime >= num ? num - 1 : camTime);
    f += camBack ? num - 1 - camTime : camTime;
    pos = f->pos;
    target = f->target;
    pos.x += mg10CamAdd.x;
    pos.y += mg10CamAdd.y;
    pos.z += mg10CamAdd.z;
    target.x += mg10CamAdd.x;
    target.y += mg10CamAdd.y;
    target.z += mg10CamAdd.z;
    target.x += mg10CamTurn.x;
    target.y += mg10CamTurn.y;
    target.z += mg10CamTurn.z;
    if (quakeTime > 0) {
        p = quakePower * quakeTime / quakeMax;
        quakeTime--;
        p = (quakeTime & 2) ? p : -p;
        pos.y += p;
        target.y += p;
        p *= (quakeTime & 1) ? 0.5f : -0.5f;
        pos.x += p;
        target.x += p;
    }
    Hu3DCameraPerspectiveSet(HU3D_CAM0, f->fov, 50.0f, 25000.0f, 1.2f);
    Hu3DCameraPosSetV(HU3D_CAM0, &pos, &f->up, &target);
}


static inline void Mg10Swap16(s16 *v) {
#ifdef BYTESWAPPING
    u16 u = (u16)*v;
    *v = (s16)((u >> 8) | (u << 8));
#else
    (void)v;
#endif
}
static inline void Mg10Swap32(void *p) {
#ifdef BYTESWAPPING
    u8 *b = (u8 *)p;
    u32 u = ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | (u32)b[3];
    memcpy(p, &u, 4);
#else
    (void)p;
#endif
}
void *Mg10ReadWords32(s32 dataNum) {
    s32 sz;
    u32 *p = (u32 *)HuDataReadNumHeapShortForce(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    if (p != NULL) {
        s32 i;
        sz = HuDataGetSize(dataNum);
        for (i = 0; i < sz / 4; i++) {
            Mg10Swap32(&p[i]);
        }
    }
    return p;
}

void Mg10CamFile(s32 dataNum)
{
    camData = Mg10ReadWords32(dataNum);
}

void Mg10CamPlay(s32 move, s32 back)
{
    camMove = move;
    camBack = back;
    camTime = -1;
    camPlaying = 1;
}

void Mg10CamHold(s32 move, s32 last)
{
    camMove = move;
    camBack = last;
    camTime = 0;
    camPlaying = 0;
}

s32 Mg10CamEnd(void)
{
    return !camPlaying;
}

void Mg10Quake(s32 frames, f32 power)
{
    quakeTime = quakeMax = frames;
    quakePower = power;
}

/* ---- light: every character has a lamp of his own, so one of them can stand in the dark ---------------------- */
static s16 LightCreate(s16 mdl)
{
    s16 no;

    if (mdl < 0) {
        return -1;
    }
    no = Hu3DLLightCreate(mdl, 0.0f, 0.0f, 0.0f, -0.313f, -0.939f, -0.341f, 255, 255, 255);
    if (no >= 0) {
        Hu3DLLightInfinitytSet(mdl, no);
        Hu3DLLightStaticSet(mdl, no, 1); /* it stays where it is when the camera moves */
    }
    return no;
}

static void LightLevel(s16 mdl, s16 no, f32 level)
{
    u8 c = (u8)(255.0f * Mg10Clamp(level, 0.0f, 1.0f));

    if (mdl < 0) {
        return;
    }
    if (no >= 0) {
        Hu3DLLightColorSet(mdl, no, c, c, c, 255);
    }
    Hu3DModelAmbSet(mdl, 0.45f * level, 0.42f * level, 0.42f * level);
}

/* ---- heroes ------------------------------------------------------------------------------------------------- */
#define M428_CLIMB 0x11           /* climb, hang, hang and look up, slip: eight files each, one a character */
#define MP7_CLIMB 77              /* the wall climb in a character's MP7 moves */

s32 Mg10HeroHangs(MG10HERO *h)
{
    return !h->guest || HuDataRedirectHas(DATA_MAKE_NUM(DATADIR_M428, M428_CLIMB + 8 + h->charNo));
}

static HU3DMOTID WallMot(MG10HERO *h, s32 kind)
{
    s32 num = DATA_MAKE_NUM(DATADIR_M428, M428_CLIMB + kind * 8 + h->charNo), dir = DATADIR_MP7MOT0 + (h->charNo << 16);
    void *data;

    if (!HuDataRedirectHas(num)) { /* without it the hero's file would come, for another skeleton */
        if (!HuDataDirAliasCheck(dir)) {
            return HU3D_MOTID_NONE;
        }
        num = dir | MP7_CLIMB;
    }
    data = HuDataReadNumHeapShortForce(num, HU_MEMNUM_OVL, HEAP_MODEL);
    return data == NULL ? HU3D_MOTID_NONE : Hu3DJointMotion(h->mdl, data);
}

void Mg10HeroCreate(const MG10MOVE *moves, s32 num)
{
    MG10HERO *h;
    s32 i, k;

    heroMoves = moves;
    heroMoveNum = num;
    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        memset(h, 0, sizeof(*h));
        h->no = i;
        h->charNo = GWPlayerCfg[i].character;
        h->com = GWPlayerCfg[i].iscom != 0;
        h->level = GWPlayerCfg[i].diff;
        h->hearts = MG10_HEARTS;
        h->now = h->next = -1;
        h->squash = h->bright = h->motSpeed = 1.0f;
        h->mdl = CharModelCreate(h->charNo, CHAR_MODEL1);
        h->guest = Mp10MotWho(h->charNo) < 0 || Mp10MotWho(h->charNo) == MP10WHO_BOWSER;
        for (k = 0; k < MG10_HERO_MOT; k++) {
            h->mot[k] = -1;
        }
        for (k = 0; k < num; k++) {
            if (moves[k].mp4 >= MG10_WALL_CLIMB && h->guest) {
                h->mot[k] = WallMot(h, moves[k].mp4 - MG10_WALL_CLIMB);
            }
            if (h->mot[k] == HU3D_MOTID_NONE) {
                h->mot[k] = Mp10CharMotionCreate(h->charNo, h->mdl, moves[k].move, moves[k].mp4 >= MG10_WALL_CLIMB ? 0 : moves[k].mp4);
            }
        }
        CharModelDataClose(h->charNo);
        CharMotionDataClose(h->charNo);
        Hu3DModelCameraSet(h->mdl, HU3D_CAM0);
        Hu3DModelLayerSet(h->mdl, 2);
        Hu3DModelShadowSet(h->mdl);
        h->light = LightCreate(h->mdl);
        Mg10HeroMot(h, 0, -1, 1.0f);
    }
}

void Mg10HeroMot(MG10HERO *h, s32 mot, s32 next, f32 speed)
{
    const MG10MOVE *m = &heroMoves[mot];

    if (h->mdl < 0 || mot < 0 || mot >= heroMoveNum || h->mot[mot] < 0) {
        return;
    }
    h->next = next;
    if (h->now == mot && m->loop) {
        h->motSpeed = speed;
        Hu3DMotionSpeedSet(h->mdl, speed);
        return;
    }
    Hu3DModelAttrReset(h->mdl, HU3D_MOTATTR_LOOP);
    if (m->blend > 0 && h->now >= 0) {
        Hu3DMotionShiftSet(h->mdl, h->mot[mot], 0.0f, m->blend, m->loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
        Hu3DMotionShiftSpeedSet(h->mdl, speed);
    }
    else {
        Hu3DMotionSet(h->mdl, h->mot[mot]);
        if (m->loop) {
            Hu3DModelAttrSet(h->mdl, HU3D_MOTATTR_LOOP);
        }
    }
    Hu3DMotionSpeedSet(h->mdl, speed);
    h->now = mot;
    h->motTime = 0.0f;
    h->motSpeed = speed;
}

f32 Mg10HeroMotMax(MG10HERO *h)
{
    return h->now < 0 || h->mot[h->now] < 0 ? 0.0f : Hu3DMotionMotionMaxTimeGet(h->mot[h->now]);
}

s32 Mg10HeroMotEnd(MG10HERO *h)
{
    return h->now < 0 || (!heroMoves[h->now].loop && h->motTime >= Mg10HeroMotMax(h) - 1.0f);
}

void Mg10HeroState(MG10HERO *h, s32 state)
{
    h->state = state;
    h->time = 0;
}

void Mg10HeroShow(MG10HERO *h, s32 on)
{
    if (h->mdl < 0) {
        return;
    }
    if (on) {
        Hu3DModelDispOn(h->mdl);
    }
    else {
        Hu3DModelDispOff(h->mdl);
    }
}

s32 Mg10HeroHurt(MG10HERO *h, s32 hearts)
{
    if (h->out) {
        return 0;
    }
    h->hearts -= hearts;
    if (h->hearts <= 0) {
        h->hearts = 0;
        h->out = 1;
        if (mg10.mode) {
            BowserModeHeroOut(h->no);
        }
        return 1;
    }
    return 0;
}

static s32 HeroListens(MG10HERO *h)
{
    return !h->com && !h->out && mg10.step == MG10_STEP_PLAY;
}

u16 Mg10HeroDown(MG10HERO *h)
{
    return HeroListens(h) ? HuPadBtnDown[GWPlayerCfg[h->no].pad_idx] : 0;
}

u16 Mg10HeroBtn(MG10HERO *h)
{
    return HeroListens(h) ? HuPadBtn[GWPlayerCfg[h->no].pad_idx] : 0;
}

static f32 Stick(s8 v)
{
    return (v > 12 || v < -12) ? Mg10Clamp(v / 72.0f, -1.0f, 1.0f) : 0.0f;
}

void Mg10HeroStick(MG10HERO *h, f32 *x, f32 *y)
{
    s32 pad = GWPlayerCfg[h->no].pad_idx;

    *x = *y = 0.0f;
    if (HeroListens(h)) {
        *x = Stick(HuPadStkX[pad]);
        *y = Stick(HuPadStkY[pad]);
        if (*x == 0.0f && *y == 0.0f) {
            *x = (HuPadBtn[pad] & PAD_BUTTON_RIGHT) ? 1.0f : ((HuPadBtn[pad] & PAD_BUTTON_LEFT) ? -1.0f : 0.0f);
            *y = (HuPadBtn[pad] & PAD_BUTTON_UP) ? 1.0f : ((HuPadBtn[pad] & PAD_BUTTON_DOWN) ? -1.0f : 0.0f);
        }
    }
}

f32 Mg10ComCurve(MG10HERO *h)
{
    return Mg10Ease(Mg10Clamp(h->level / 3.0f, 0.0f, 1.0f));
}

/* MP4 has four computer levels, MP10 five: easy, normal, hard, very hard -> 0, 1, 3, 4 */
static s32 Level(s32 diff)
{
    return diff <= 0 ? 0 : (diff == 1 ? 1 : (diff == 2 ? 3 : 4));
}

s32 Mg10HeroLevel(MG10HERO *h)
{
    return Level(h->level);
}

s32 Mg10BowserLevel(void)
{
    s32 i, level = -1;

    for (i = 0; i < 4; i++) {
        if (mg10Hero[i].com && Level(mg10Hero[i].level) > level) {
            level = Level(mg10Hero[i].level);
        }
    }
    return level < 0 ? 2 : level;
}

void Mg10HeroPush(f32 radius)
{
    MG10HERO *a, *b;
    f32 x, z, d;
    s32 i, k;

    for (i = 0; i < 4; i++) {
        for (k = i + 1; k < 4; k++) {
            a = &mg10Hero[i];
            b = &mg10Hero[k];
            x = a->pos.x - b->pos.x;
            z = a->pos.z - b->pos.z;
            d = sqrtf(x * x + z * z);
            if (a->out || b->out || d >= radius * 2.0f || fabsf(a->pos.y - b->pos.y) > 120.0f) {
                continue;
            }
            if (d < 0.1f) {
                x = 1.0f;
                z = 0.0f;
                d = 1.0f;
            }
            d = 200.0f / 60.0f / d; /* two metres a second each, as in MP10 */
            a->pos.x += x * d;
            a->pos.z += z * d;
            b->pos.x -= x * d;
            b->pos.z -= z * d;
        }
    }
}

s32 Mg10HeroMask(void)
{
    s32 i, mask = 0;

    for (i = 0; i < 4; i++) {
        mask |= mg10Hero[i].out ? 0 : 1 << i;
    }
    return mask;
}

s32 Mg10HeroAlive(void)
{
    s32 i, n = 0;

    for (i = 0; i < 4; i++) {
        n += !mg10Hero[i].out;
    }
    return n;
}

/* footsteps: the MP10 run and walk bring no sound of their own, so the character's MP4 step comes twice a round */
static void HeroStep(MG10HERO *h, f32 before, f32 max)
{
    s16 move = heroMoves[h->now].move;
    f32 a = max * 0.25f, b = max * 0.75f;

    if (move != MP10MOT_RUN00 && move != MP10MOT_RUN01 && move != MP10MOT_WALK00) {
        return;
    }
    if ((before < a && h->motTime >= a) || (before < b && h->motTime >= b)) {
        CharFXPlay(h->charNo, move == MP10MOT_WALK00 ? 0x101 : 0x105);
    }
}

static void HeroUpdate(MG10HERO *h)
{
    f32 before, max;

    h->time++;
    if (h->mdl < 0) {
        return;
    }
    if (h->now >= 0) {
        before = h->motTime;
        max = Mg10HeroMotMax(h);
        h->motTime += h->motSpeed;
        HeroStep(h, before, max);
        if (heroMoves[h->now].loop) {
            while (max > 1.0f && h->motTime >= max) {
                h->motTime -= max;
            }
        }
        else if (h->next >= 0 && h->motTime >= max - 1.0f) {
            Mg10HeroMot(h, h->next, -1, 1.0f);
        }
    }
    if (h->blink > 0) {
        h->blink--;
        Mg10HeroShow(h, h->blink == 0 || (h->blink & 4));
    }
    Hu3DModelPosSetV(h->mdl, &h->pos);
    Hu3DModelRotSetV(h->mdl, &h->rot);
    Hu3DModelScaleSet(h->mdl, 1.0f, h->guest ? h->squash : 1.0f, 1.0f);
    LightLevel(h->mdl, h->light, h->bright);
}

/* ---- Bowser ------------------------------------------------------------------------------------------------- */
/* the sounds in his moves: move, frame, sound (MP10's own motion presets, middle of the range they allow) */
static const s16 bkCue[][3] = {
    { MP10BK_BNG_ATTACK00, 7, MP10CUE_BNG_ATTACK }, { MP10BK_BNG_ATTACK00, 15, MP10CUE_V_WHOOP2 },
    { MP10BK_BNG_READY00B, 1, MP10CUE_BNG_READY_B }, { MP10BK_BNG_READY00B, 25, MP10CUE_BNG_READY_B },
    { MP10BK_BNG_READY00C, 10, MP10CUE_BNG_READY_C }, { MP10BK_BNG_READY00C, 19, MP10CUE_V_POWER },
    { MP10BK_BNG_THROW00, 7, MP10CUE_BNG_THROW }, { MP10BK_BNG_THROW00, 19, MP10CUE_V_READY1 }, { MP10BK_BNG_THROW00, 27, MP10CUE_FT_L },
    { MP10BK_CHAGRINED00, 4, MP10CUE_V_CHAGRIN }, { MP10BK_CHAGRINED00, 16, MP10CUE_FT_L }, { MP10BK_CHAGRINED00, 46, MP10CUE_FT_L },
    { MP10BK_FIRE00A, 27, MP10CUE_V_WHOOP1 },
    { MP10BK_FIRE01A, 12, MP10CUE_V_WHOOP3 }, { MP10BK_FIRE01A, 103, MP10CUE_FT_L },
    { MP10BK_FIRE02, 6, MP10CUE_FT_L }, { MP10BK_FIRE02, 6, MP10CUE_V_FIRE },
    { MP10BK_HIPDROP00B, 4, MP10CUE_HIPDROP_LND }, { MP10BK_HIPDROP00B, 4, MP10CUE_V_POWER },
    { MP10BK_HIPDROP00B, 75, MP10CUE_FT_L }, { MP10BK_HIPDROP00B, 87, MP10CUE_FT_R },
    { MP10BK_JUMP00A, 1, MP10CUE_JP }, { MP10BK_JUMP00A, 8, MP10CUE_V_READY1 }, { MP10BK_JUMP00C, 2, MP10CUE_LAND },
    { MP10BK_JUMP01A, 1, MP10CUE_JP_BIG }, { MP10BK_JUMP01A, 19, MP10CUE_V_READY1 },
    { MP10BK_JUMP01B, 1, MP10CUE_JUMP01B }, { MP10BK_JUMP01C, 1, MP10CUE_LAND }, { MP10BK_JUMP03, 1, MP10CUE_JUMP03 },
    { MP10BK_LAUGH00, 22, MP10CUE_V_LAUGH }, { MP10BK_LAUGH01, 22, MP10CUE_V_LAUGH },
    { MP10BK_ROLL_OP00, 3, MP10CUE_ROLL_OP1 }, { MP10BK_ROLL_OP00, 26, MP10CUE_ROLL_OP2 }, { MP10BK_ROLL_OP00, 26, MP10CUE_V_READY1 },
    { MP10BK_ROLL_STOP00A, 3, MP10CUE_ROLL_STOP }, { MP10BK_ROLL_STOP00A, 4, MP10CUE_V_POWER },
    { MP10BK_TURN00, 15, MP10CUE_FT_L }, { MP10BK_TURN00, 42, MP10CUE_FT_R },
    { MP10BK_WALK00, 24, MP10CUE_FT_L }, { MP10BK_WALK00, 54, MP10CUE_FT_R },
    { MP10BK_WHOOP00, 12, MP10CUE_V_WHOOP0 }, { MP10BK_WHOOP01, 16, MP10CUE_V_WHOOP1 },
};

static s16 BkMot(s32 move)
{
    s32 i;

    for (i = 0; i < mg10Bk.num; i++) {
        if (mg10Bk.list[i] == move) {
            return mg10Bk.mot[i];
        }
    }
    return -1;
}

void Mg10BowserCreate(const s16 *list, s32 num, f32 scale)
{
    MG10BOWSER *b = &mg10Bk;
    void *data;
    s32 i;

    b->list = list;
    b->num = num;
    b->scale = scale;
    b->mdl = Mg10Model(DATA_MAKE_NUM(DATADIR_BKOOPA, 7));
    b->now = b->next = -1;
    for (i = 0; i < num; i++) {
        b->mot[i] = Mp10MotCreate(b->mdl, MP10WHO_BKOOPA, list[i]);
    }
    if (b->mdl >= 0) {
        Hu3DModelLayerSet(b->mdl, 2);
        Hu3DModelShadowSet(b->mdl);
        b->light = LightCreate(b->mdl);
        LightLevel(b->mdl, b->light, 1.0f);
    }
}

void Mg10BowserMot(s32 move, s32 next, s32 blend, s32 loop)
{
    MG10BOWSER *b = &mg10Bk;
    s16 mot = BkMot(move);

    b->next = next;
    if (b->mdl < 0 || (loop && b->now == move)) {
        return;
    }
    if (mot >= 0) {
        Hu3DModelAttrReset(b->mdl, HU3D_MOTATTR_LOOP);
        if (blend > 0 && b->now >= 0) {
            Hu3DMotionShiftSet(b->mdl, mot, 0.0f, blend, loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
            Hu3DMotionShiftSpeedSet(b->mdl, 1.0f);
        }
        else {
            Hu3DMotionSet(b->mdl, mot);
            if (loop) {
                Hu3DModelAttrSet(b->mdl, HU3D_MOTATTR_LOOP);
            }
        }
        Hu3DMotionSpeedSet(b->mdl, 1.0f);
    }
    b->now = move;
    b->loop = loop;
    b->motTime = 0.0f;
    b->motSpeed = 1.0f;
}

f32 Mg10BowserFrame(void)
{
    return mg10Bk.motTime;
}

s32 Mg10BowserIs(s32 move)
{
    return mg10Bk.now == move;
}

static f32 BkMax(void)
{
    s16 mot = BkMot(mg10Bk.now);

    return mot < 0 ? 60.0f : Hu3DMotionMotionMaxTimeGet(mot); /* the rules go on without the picture */
}

s32 Mg10BowserEnd(void)
{
    return !mg10Bk.loop && mg10Bk.motTime >= BkMax() - 1.0f;
}

void Mg10BowserShow(s32 on)
{
    if (mg10Bk.mdl < 0) {
        return;
    }
    if (on) {
        Hu3DModelDispOn(mg10Bk.mdl);
    }
    else {
        Hu3DModelDispOff(mg10Bk.mdl);
    }
}

static void BowserUpdate(void)
{
    MG10BOWSER *b = &mg10Bk;
    f32 before = b->motTime, max;
    s32 i;

    if (b->now < 0) {
        return;
    }
    max = BkMax();
    b->motTime += b->motSpeed;
    for (i = 0; i < sizeof(bkCue) / sizeof(bkCue[0]); i++) {
        if (bkCue[i][0] == b->now && before < bkCue[i][1] && b->motTime >= bkCue[i][1] && !b->mute && mg10.def->cues != NULL) {
            Mg10Se(mg10.def->cues[bkCue[i][2]]);
        }
    }
    if (b->loop) {
        while (max > 1.0f && b->motTime >= max) {
            b->motTime -= max;
        }
    }
    else if (b->next >= 0 && b->motTime >= max - 1.0f) {
        Mg10BowserMot(b->next, -1, 10, 1);
    }
    if (b->mdl >= 0) {
        Hu3DModelPosSetV(b->mdl, &b->pos);
        Hu3DModelRotSetV(b->mdl, &b->rot);
        Hu3DModelScaleSet(b->mdl, b->scale, b->scale, b->scale);
    }
}

/* His player: a controller (the app's or a real one), or taps in the app. Asked anew every frame: with neither, the
 * computer plays him, and it stops the moment somebody is there. */
static void BowserPad(void)
{
    MG10BOWSER *b = &mg10Bk;
    s32 i, v, synced = mg10.mode && BowserModePadSynced();

    if (b->tapAge < 100000) {
        b->tapAge++;
    }
    for (i = 0; i < 8; i++) {
        v = mg10.mode ? BowserModeLive(i, -1) : -1;
        b->tapNew[i] = v >= 0 && v != b->tap[i];
        b->tap[i] = v;
        if (b->tapNew[i]) {
            b->tapAge = 0;
        }
    }
    b->com = !synced && b->tapAge > TAP_KEEP;
    b->btn = b->down = 0;
    b->sx = b->sy = b->cx = b->cy = 0.0f;
    if (mg10.mode) {
        BowserModePadUpdate();
        if (synced) {
            b->btn = bowserPadBtn;
            b->down = bowserPadBtnDown;
            b->sx = Stick(bowserPadStkX);
            b->sy = Stick(bowserPadStkY);
            b->cx = Stick(bowserPadSubX);
            b->cy = Stick(bowserPadSubY);
        }
    }
}

s32 Mg10BowserTap(s32 slot)
{
    return mg10Bk.tapNew[slot] ? mg10Bk.tap[slot] : -1;
}

/* ---- effects ------------------------------------------------------------------------------------------------ */
#define FX_KIND_MAX 12
static MG10FX *fxList[FX_KIND_MAX];
static s32 fxNum;

MG10FX *Mg10FxCreate(ANIMDATA *anim, s32 bank, s32 max, s32 add)
{
    MG10FX *fx;
    s16 mdl;
    s32 i;

    if (anim == NULL || fxNum >= FX_KIND_MAX) {
        return NULL;
    }
    max = max > MG10_FX_MAX ? MG10_FX_MAX : max;
    mdl = Hu3DParticleCreate(anim, max);
    if (mdl < 0) {
        return NULL;
    }
    fx = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MG10FX), HU_MEMNUM_OVL);
    if (fx == NULL) {
        Hu3DModelKill(mdl);
        return NULL;
    }
    memset(fx, 0, sizeof(*fx));
    fx->mdl = mdl;
    fx->num = max;
    fx->drag = 1.0f;
    fx->par = Hu3DData[mdl].hookData;
    for (i = 0; i < max; i++) {
        fx->par->data[i].scale = 0.0f;
    }
    Hu3DParticleAnimModeSet(mdl, bank);
    Hu3DParticleBlendModeSet(mdl, add ? HU3D_PARTICLE_BLEND_ADDCOL : HU3D_PARTICLE_BLEND_NORMAL);
    Hu3DModelLayerSet(mdl, 4);
    Hu3DModelCameraSet(mdl, HU3D_CAM0);
    fxList[fxNum++] = fx;
    return fx;
}

void Mg10FxEmit(MG10FX *fx, HuVecF *pos, HuVecF *vel, f32 size, f32 grow, s32 life, GXColor *col)
{
    HU3DPARTICLEDATA *d;
    s32 i;

    if (fx == NULL) {
        return;
    }
    for (i = 0; i < fx->num && fx->life[i] != 0; i++) {
    }
    if (i == fx->num || life <= 0) {
        return;
    }
    d = &fx->par->data[i];
    fx->vel[i] = *vel;
    fx->life[i] = life;
    fx->age[i] = 0;
    fx->size[i] = size;
    fx->grow[i] = grow;
    fx->spin[i] = (Mg10Rand() - 0.5f) * 0.04f;
    fx->alpha[i] = col->a;
    d->pos = *pos;
    d->color = *col;
    d->scale = size;
    d->zRot = Mg10Rand() * 6.28f;
    d->cameraBit = HU3D_CAM0;
}

static void FxUpdate(void)
{
    HU3DPARTICLEDATA *d;
    MG10FX *fx;
    s32 k, i;

    for (k = 0; k < fxNum; k++) {
        fx = fxList[k];
        for (i = 0; i < fx->num; i++) {
            d = &fx->par->data[i];
            if (fx->life[i] == 0) {
                d->scale = 0.0f;
                continue;
            }
            if (++fx->age[i] >= fx->life[i]) {
                fx->life[i] = 0;
                d->scale = 0.0f;
                continue;
            }
            fx->vel[i].x *= fx->drag;
            fx->vel[i].y = fx->vel[i].y * fx->drag + fx->fall;
            fx->vel[i].z *= fx->drag;
            d->pos.x += fx->vel[i].x;
            d->pos.y += fx->vel[i].y;
            d->pos.z += fx->vel[i].z;
            d->zRot += fx->spin[i];
            d->scale = fx->size[i] + fx->grow[i] * fx->age[i];
            d->color.a = (u8)(fx->alpha[i] * (1.0f - (f32)fx->age[i] / fx->life[i]));
        }
    }
}

/* ---- models that bend: the corners' places are stored for every few frames, the ones between are worked out here ---- */
#define MORPH_MAX 4
static MG10MORPH morphList[MORPH_MAX];
static s32 morphNum;

typedef struct {
    s16 posNum;
    s16 frameNum;
    s16 groupNum;
    s16 step;
    s32 pos;
    s32 color;
    s32 st;
    s32 group;
} MORPHHEAD;

typedef struct {
    s32 list;
    s32 size;
    s32 tex;
} MORPHGROUP;

static void MorphDraw(HU3DMODEL *model, Mtx mtx)
{
    MG10MORPH *m = NULL;
    MORPHHEAD *head;
    MORPHGROUP *g;
    s32 i;

    for (i = 0; i < morphNum; i++) {
        if (morphList[i].mdl >= 0 && &Hu3DData[morphList[i].mdl] == model) {
            m = &morphList[i];
        }
    }
    if (m == NULL) {
        return;
    }
    head = (MORPHHEAD *)m->data;
    g = (MORPHGROUP *)(m->data + head->group);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 3);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 12);
    GXSETARRAY(GX_VA_POS, m->work, m->posNum * 6, 6, TRUE);
    GXSETARRAY(GX_VA_CLR0, m->data + head->color, 65536 * 4, 4, TRUE);
    GXSETARRAY(GX_VA_TEX0, m->data + head->st, 65536 * 4, 4, FALSE);
    GXInvalidateVtxCache();
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetCullMode(GX_CULL_FRONT); /* the lists run the other way round than the hardware's front */
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    for (i = 0; i < m->groupNum; i++, g++) {
        if (m->tex[g->tex & 3] != NULL) {
            HuSprTexLoad(m->tex[g->tex & 3], 0, GX_TEXMAP0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
            GXCallDisplayList(m->data + g->list, g->size);
        }
    }
    GXSetCullMode(GX_CULL_BACK);
}

void Mg10MorphFrame(MG10MORPH *m, f32 time)
{
    s16 *a, *b;
    f32 at;
    s32 i, k, n, w;

    if (m == NULL) {
        return;
    }
    n = m->posNum * 3;
    m->time = time;
    at = Mg10Clamp(time / m->step, 0.0f, m->frameNum - 1);
    k = (s32)at;
    if (k > m->frameNum - 2) {
        k = m->frameNum > 1 ? m->frameNum - 2 : 0;
    }
    w = (s32)((at - k) * 256.0f);
    a = (s16 *)(m->data + ((MORPHHEAD *)m->data)->pos) + k * n;
    b = m->frameNum > 1 ? a + n : a;
    for (i = 0; i < n; i++) {
        m->work[i] = a[i] + (((b[i] - a[i]) * w) >> 8);
    }
    DCFlushRange(m->work, n * sizeof(s16));
}

f32 Mg10MorphMax(MG10MORPH *m)
{
    return m == NULL ? 0.0f : (f32)(m->frameNum - 1) * m->step;
}

MG10MORPH *Mg10MorphCreate(s32 dataNum, s32 texNum)
{
    MORPHHEAD *head = DataRead(dataNum);
    MG10MORPH *m;
    s32 i;

    if (head == NULL || morphNum >= MORPH_MAX) {
        return NULL;
    }
#ifdef BYTESWAPPING
    {
        s32 gi, pi, totalPos;
        MORPHGROUP *grp;
        s16 *posArr;
        Mg10Swap16(&head->posNum);
        Mg10Swap16(&head->frameNum);
        Mg10Swap16(&head->groupNum);
        Mg10Swap16(&head->step);
        Mg10Swap32(&head->pos);
        Mg10Swap32(&head->color);
        Mg10Swap32(&head->st);
        Mg10Swap32(&head->group);
        grp = (MORPHGROUP *)((u8 *)head + head->group);
        for (gi = 0; gi < head->groupNum; gi++) {
            Mg10Swap32(&grp[gi].list);
            Mg10Swap32(&grp[gi].size);
            Mg10Swap32(&grp[gi].tex);
        }
        totalPos = (s32)head->posNum * (s32)head->frameNum * 3;
        posArr = (s16 *)((u8 *)head + head->pos);
        for (pi = 0; pi < totalPos; pi++) {
            Mg10Swap16(&posArr[pi]);
        }
    }
#endif
    m = &morphList[morphNum];
    memset(m, 0, sizeof(*m));
    m->data = (u8 *)head;
    m->posNum = head->posNum;
    m->frameNum = head->frameNum;
    m->groupNum = head->groupNum;
    m->step = head->step;
    m->work = HuMemDirectMallocNum(HEAP_MODEL, m->posNum * 6, HU_MEMNUM_OVL);
    m->mdl = m->work == NULL ? -1 : Hu3DHookFuncCreate(MorphDraw);
    if (m->mdl < 0) {
        return NULL;
    }
    for (i = 0; i < texNum && i < 4; i++) {
        m->tex[i] = Mg10Anim(dataNum + 1 + i);
        if (m->tex[i] != NULL) {
            HuSprAnimLock(m->tex[i]);
        }
    }
    morphNum++;
    Hu3DModelCameraSet(m->mdl, HU3D_CAM0);
    Mg10MorphFrame(m, 0.0f);
    return m;
}

/* ---- on the screen ------------------------------------------------------------------------------------------ */
#define HUD_MEMBER 5 /* plate, face, heart, tens, ones */
#define POP_MAX 6
#define POP_TIME 75

static ANIMDATA *hudAnim;
static s16 hudGrp[4];
static s16 hudShown[4];
static s16 hudShake[4];
static s32 hudOn;
static s16 textWin = -1;
static char textBuf[64];

static struct {
    s16 grp;
    s16 time;
    HuVecF pos;
} pop[POP_MAX];

static void HudCreate(void)
{
    static const f32 at[HUD_MEMBER] = { 0.0f, -30.0f, 2.0f, 19.0f, 34.0f };
    ANIMDATA *face;
    s16 spr;
    s32 i, k;

    hudAnim = Mg10Anim(MP10MGCMN_DATA_HUD);
    for (i = 0; i < 4; i++) {
        hudGrp[i] = -1;
    }
    for (i = 0; i < POP_MAX; i++) {
        pop[i].grp = -1;
        pop[i].time = 0;
    }
    hudOn = 0;
    if (hudAnim == NULL) {
        return;
    }
    HuSprAnimLock(hudAnim); /* the popups come and go: it must not go with the last of them */
    for (i = 0; i < 4; i++) {
        hudGrp[i] = HuSprGrpCreate(HUD_MEMBER);
        face = Mg10Anim(DATA_MAKE_NUM(DATADIR_MGCONST, 56 + mg10Hero[i].charNo));
        for (k = 0; k < HUD_MEMBER; k++) {
            if (k == 1 && face == NULL) {
                continue;
            }
            spr = HuSprCreate(k == 1 ? face : hudAnim, 90 - k, k == 0 ? HUD_PLATE + (i + 1) % 4 : (k == 2 ? HUD_HEART : 0));
            HuSprGrpMemberSet(hudGrp[i], k, spr);
            HuSprPosSet(hudGrp[i], k, at[k], 0.0f);
            HuSprAttrSet(hudGrp[i], k, HUSPR_ATTR_NOANIM | HUSPR_ATTR_DISPOFF);
        }
        HuSprGrpPosSet(hudGrp[i], 104.0f + 144.0f * i, HUD_Y);
        hudShown[i] = -1;
        hudShake[i] = 0;
    }
}

void Mg10HudShow(s32 on)
{
    s32 i;

    hudOn = on;
    for (i = 0; i < 4; i++) {
        hudShown[i] = -1;
    }
}

static void HudUpdate(void)
{
    MG10HERO *h;
    s32 i, k;

    for (i = 0; i < 4; i++) {
        h = &mg10Hero[i];
        if (hudGrp[i] < 0) {
            continue;
        }
        if (hudShake[i] > 0) {
            hudShake[i]--;
            HuSprGrpPosSet(hudGrp[i], 104.0f + 144.0f * i + ((hudShake[i] & 2) ? 3.0f : -3.0f) * (hudShake[i] > 0), HUD_Y);
        }
        if (hudShown[i] == h->hearts) {
            continue;
        }
        if (hudShown[i] >= 0) {
            hudShake[i] = 20;
        }
        hudShown[i] = h->hearts;
        for (k = 0; k < HUD_MEMBER; k++) {
            if (hudOn && (k != 3 || h->hearts >= 10)) {
                HuSprAttrReset(hudGrp[i], k, HUSPR_ATTR_DISPOFF);
            }
            else {
                HuSprAttrSet(hudGrp[i], k, HUSPR_ATTR_DISPOFF);
            }
        }
        HuSprBankSet(hudGrp[i], 2, h->hearts > 0 ? HUD_HEART : HUD_NOHEART);
        HuSprBankSet(hudGrp[i], 3, HUD_DIGIT + h->hearts / 10 % 10);
        HuSprBankSet(hudGrp[i], 4, HUD_DIGIT + h->hearts % 10);
        HuSprPosSet(hudGrp[i], 4, h->hearts >= 10 ? 37.0f : 28.0f, 0.0f);
    }
}

void Mg10Popup(HuVecF *pos, s32 player, s32 value)
{
    static const f32 at[3] = { -22.0f, -4.0f, 20.0f };
    const GXColor *c = &playerCol[player & 3];
    s32 i, k;
    s16 spr;

    if (hudAnim == NULL) {
        return;
    }
    for (i = 0; i < POP_MAX && pop[i].time > 0; i++) {
    }
    if (i == POP_MAX) {
        return;
    }
    pop[i].grp = HuSprGrpCreate(3);
    for (k = 0; k < 3; k++) {
        spr = HuSprCreate(hudAnim, 60, k == 0 ? (value < 0 ? HUD_MINUS : HUD_PLUS)
                                              : (k == 1 ? HUD_DIGIT + (value < 0 ? -value : value) % 10 : HUD_HEART));
        HuSprGrpMemberSet(pop[i].grp, k, spr);
        HuSprPosSet(pop[i].grp, k, at[k], 0.0f);
        HuSprAttrSet(pop[i].grp, k, HUSPR_ATTR_NOANIM);
        if (k < 2) {
            HuSprColorSet(pop[i].grp, k, c->r, c->g, c->b);
        }
    }
    HuSprGrpPosSet(pop[i].grp, -200.0f, 0.0f);
    pop[i].pos = *pos;
    pop[i].time = POP_TIME;
}

static void PopupUpdate(void)
{
    HuVecF at;
    f32 s;
    s32 i, t;

    for (i = 0; i < POP_MAX; i++) {
        if (pop[i].time <= 0) {
            continue;
        }
        if (--pop[i].time == 0) {
            HuSprGrpKill(pop[i].grp);
            pop[i].grp = -1;
            continue;
        }
        t = POP_TIME - pop[i].time;
        Hu3D3Dto2D(&pop[i].pos, HU3D_CAM0, &at);
        s = t < 8 ? 0.4f + 0.1f * t : (t < 14 ? 1.2f - 0.033f * (t - 8) : 1.0f);
        HuSprGrpPosSet(pop[i].grp, Mg10Clamp(at.x, 40.0f, 600.0f), Mg10Clamp(at.y - 0.4f * t, 40.0f, 400.0f));
        HuSprGrpScaleSet(pop[i].grp, s, s);
        HuSprGrpTPLvlSet(pop[i].grp, Mg10Clamp(pop[i].time / 15.0f, 0.0f, 1.0f));
    }
}

void Mg10Text(const char *text)
{
    f32 size[2];

    if (textWin >= 0) {
        HuWinKill(textWin);
        textWin = -1;
    }
    if (text == NULL) {
        return;
    }
    BowserModeText(textBuf, text, sizeof(textBuf));
    HuWinMesMaxSizeGet(1, size, (uintptr_t)textBuf);
    textWin = HuWinCreate(-10000.0f, 180.0f, size[0], size[1], 0);
    if (textWin >= 0) {
        HuWinMesSpeedSet(textWin, 0);
        HuWinMesSet(textWin, (uintptr_t)textBuf);
    }
}

void Mg10TimerSet(s32 sec)
{
    if (sec < 0) {
        if (mg10.timerId >= 0) {
            MGSeqParamSet(mg10.timerId, 2, -1);
            mg10.timerId = -1;
        }
        mg10.timer = -1;
        return;
    }
    mg10.timer = sec * 60;
    if (mg10.timerId < 0) {
        mg10.timerId = MGSeqTimerCreate(sec);
    }
    MGSeqParamSet(mg10.timerId, 1, sec);
}

s32 Mg10TimerSec(void)
{
    return mg10.timer < 0 ? 0 : (mg10.timer + 59) / 60;
}

/* ---- the run of a game --------------------------------------------------------------------------------------- */
static void Leave(void)
{
    MGSeqKillAll();
    Mg10Text(NULL);
    HuAudFadeOut(1);
    BowserModePadLive(0);
    omOvlReturnEx(1, 1);
}

static void WipeWait(void)
{
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

static void Results(void)
{
    s16 who[4];
    s32 i, id, alive = Mg10HeroAlive();

    for (i = 0; i < 4; i++) {
        who[i] = -1;
        if (!mg10Hero[i].out) {
            who[i] = mg10Hero[i].charNo;
            GWPlayerCoinWinAdd(i, 10);
        }
    }
    HuAudSStreamPlay(1);
    id = alive > 0 ? MGSeqWinCreate(who[0], who[1], who[2], who[3]) : MGSeqWinCreate(8, -1, -1, -1); /* 8 = Bowser */
    for (i = 0; i < 210 || MGSeqStatGet(id) != 0; i++) {
        HuPrcVSleep();
    }
}

static void GameProc(void)
{
    const MG10DEF *def = mg10.def;
    s16 id;

    mg10.step = MG10_STEP_OPENING;
    WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 60);
    mg10.amb = Mg10Se(def->amb);
    if (def->opening != NULL) {
        def->opening();
    }
    WipeWait();
    mg10.step = MG10_STEP_START;
    Mg10HudShow(1);
    id = MGSeqStartCreate();
    MGSeqPosSet(id, 320.0f, 240.0f);
    while (MGSeqStatGet(id) != 0) {
        if (mg10.music < 0 && def->music >= 0 && (MGSeqStatGet(id) & 0x10)) {
            mg10.music = HuAudSStreamPlay(def->music);
        }
        HuPrcVSleep();
    }
    if (mg10.music < 0 && def->music >= 0) {
        mg10.music = HuAudSStreamPlay(def->music);
    }
    mg10.step = MG10_STEP_PLAY;
    if (def->play != NULL) {
        def->play();
    }
    mg10.step = MG10_STEP_FINISH;
    Mg10TimerSet(-1);
    Mg10Text(NULL);
    if (mg10.music >= 0) {
        HuAudSStreamFadeOut(mg10.music, 100);
    }
    id = MGSeqFinishCreate();
    MGSeqPosSet(id, 320.0f, 240.0f);
    while (MGSeqStatGet(id) != 0) {
        HuPrcVSleep();
    }
    if (def->ending != NULL) {
        def->ending();
    }
    mg10.step = MG10_STEP_RESULT;
    Results();
    mg10.step = MG10_STEP_OUT;
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
    WipeWait();
    mg10.leave = 2;
    while (TRUE) {
        HuPrcVSleep();
    }
}

static void Frame(OMOBJ *obj)
{
    s32 i;

    if (mg10.leave == 2) {
        mg10.leave = 3;
        Leave();
        return;
    }
    if (mg10.leave == 3) {
        return;
    }
    if (mg10.leave == 1) {
        if (WipeStatGet() == 0) {
            mg10.leave = 2;
        }
        return;
    }
    if (omSysExitReq != 0 && mg10.step != MG10_STEP_OUT) {
        if (WipeStatGet() == 0) { /* the pause menu's "quit", or the end of a practice run */
            HuPrcKill(mg10.proc);
            WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 60);
            mg10.leave = 1;
        }
        return;
    }
    mg10.count++;
    BowserPad();
    if (mg10.timer > 0) {
        mg10.timer--;
        if (mg10.timerId >= 0) {
            MGSeqParamSet(mg10.timerId, 1, Mg10TimerSec());
        }
    }
    if (mg10.def->frame != NULL) {
        mg10.def->frame();
    }
    for (i = 0; i < 4; i++) {
        HeroUpdate(&mg10Hero[i]);
    }
    BowserUpdate();
    FxUpdate();
    CamUpdate();
    HudUpdate();
    PopupUpdate();
}

void Mg10Start(const MG10DEF *def)
{
    s32 i;

    memset(&mg10, 0, sizeof(mg10));
    memset(mg10Hero, 0, sizeof(mg10Hero));
    memset(&mg10Bk, 0, sizeof(mg10Bk));
    mg10.def = def;
    mg10.timer = mg10.music = mg10.amb = -1;
    mg10.timerId = -1;
    mg10Bk.mdl = -1;
    mg10Bk.now = -1;
    mg10Bk.tapAge = 100000;
    for (i = 0; i < 8; i++) {
        mg10Bk.tap[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        mg10Hero[i].mdl = -1;
    }
    camData = NULL;
    fxNum = morphNum = 0;
    quakeTime = 0;
    textWin = -1;
    mg10.mode = BowserModeMp7Take(1000 + def->no) != 0; /* it takes the games of all other Mario Parties, not only MP7 */
    if (mg10.mode) {
        BowserModePadLive(1);
        for (i = 0; i < 8; i++) {
            mg10Bk.tap[i] = BowserModeLive(i, -1); /* what is left from before is no tap */
        }
    }
    OSReport("m10%02d: Bowser Mode %d\n", def->no, mg10.mode);
    mg10.om = omInitObjMan(50, 8192);
    omGameSysInit(mg10.om);
    Hu3DCameraCreate(HU3D_CAM0);
    Hu3DCameraPerspectiveSet(HU3D_CAM0, 35.0f, 50.0f, 25000.0f, 1.2f);
    Hu3DCameraViewportSet(HU3D_CAM0, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(HU3D_CAM0, 0, 0, 640, 480);
    def->setup();
    HudCreate();
    CamUpdate();
    omAddObjEx(mg10.om, 100, 0, 0, OM_GRP_NONE, Frame);
    mg10.proc = HuPrcChildCreate(GameProc, 100, 0x4000, 0, mg10.om);
}
