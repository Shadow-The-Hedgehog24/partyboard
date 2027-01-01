/* Shared N64 minigame object manager, pads, cameras, math, and overlay return.
 * Supports configurable tick divisor (1 = 60 Hz, 2 = 30 Hz default). */
#include "n64mg/n64lib.h"
#include "game/objsub.h"
#include "game/frand.h"

static N64Obj n64Obj[N64_OBJ_MAX];
static s16 n64ObjMax;
static s16 n64ObjFirst = -1; /* highest priority */
static s16 n64ObjLast = -1;  /* lowest priority, runs first */
static s16 n64ObjNum;
static s32 n64TickDiv = 2;   /* default 30 Hz (every 2nd 60 Hz frame) */
static s32 n64TickAcc;
static s32 n64PadCBtnOn = 1;
u32 N64FrameCount;

u16 N64PadBtn[4];
u16 N64PadBtnDown[4];
s8 N64PadStkX[4];
s8 N64PadStkY[4];

static u16 n64PadPrev60[4];
static u16 n64PadDownLatch[4];
static u8 n64PadTrigLHeld[4];
static u8 n64PadTrigRHeld[4];

Vec N64CenterM[N64_CAM_MAX];
Vec N64CRotM[N64_CAM_MAX];
float N64CZoomM[N64_CAM_MAX] = {
    1000.0f, 1000.0f, 1000.0f, 1000.0f,
    1000.0f, 1000.0f, 1000.0f, 1000.0f
};
static s32 n64CamNum = 1;
static s32 n64CamMade;
static u8 n64CamDirectMask;
static Vec n64CamPrevCenter[N64_CAM_MAX];
static Vec n64CamPrevRot[N64_CAM_MAX];
static float n64CamPrevZoom[N64_CAM_MAX];

static HUPROCESS *n64ObjMan;
static OMOBJ *n64TickObj;

HUPROCESS *N64ObjManGet(void)
{
    return n64ObjMan;
}

static void N64CamEnsure(s32 cam)
{
    if (cam < 0 || cam >= N64_CAM_MAX) {
        return;
    }
    if (!(n64CamMade & (1 << cam))) {
        n64CamMade |= 1 << cam;
        Hu3DCameraCreate(1 << cam);
        Hu3DCameraPerspectiveSet(1 << cam, 60.0f, 80.0f, 4000.0f, 4.0f / 3.0f);
        Hu3DCameraViewportSet(1 << cam, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    }
    if (cam >= n64CamNum) {
        n64CamNum = cam + 1;
    }
}

static void N64InsertObj(N64Obj *obj)
{
    s16 idx = obj->idx;
    s16 i, prevIdx = -1;
    N64Obj *o = NULL;

    if (n64ObjFirst == -1) {
        obj->prev = obj->next = -1;
        n64ObjFirst = n64ObjLast = idx;
        return;
    }
    for (i = n64ObjFirst; i != -1; i = o->next) {
        o = &n64Obj[i];
        if (o->prio <= obj->prio) {
            break;
        }
        prevIdx = i;
    }
    if (i != -1) {
        obj->prev = o->prev;
        obj->next = i;
        if (o->prev != -1) {
            n64Obj[o->prev].next = idx;
        } else {
            n64ObjFirst = idx;
        }
        o->prev = idx;
    } else {
        obj->next = -1;
        obj->prev = prevIdx;
        n64Obj[prevIdx].next = idx;
        n64ObjLast = idx;
    }
}

void N64TickDivSet(s32 div)
{
    if (div < 1) {
        div = 1;
    } else if (div > 4) {
        div = 4;
    }
    n64TickDiv = div;
    n64TickAcc = 0;
    N64HmfFrameScaleSet((float)div);
}

s32 N64TickDivGet(void)
{
    return n64TickDiv;
}

void N64PadCButtonsEnable(s32 enable)
{
    n64PadCBtnOn = enable ? 1 : 0;
}

N64Obj *N64AddObj(s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, N64ObjFunc func)
{
    N64Obj *obj;
    s32 i;

    (void)group;
    for (i = 0; i < n64ObjMax; i++) {
        if (n64Obj[i].stat == 0) {
            break;
        }
    }
    if (i >= n64ObjMax) {
        OSReport("n64lib: object list full\n");
        return NULL;
    }
    obj = &n64Obj[i];
    memset(obj, 0, sizeof(N64Obj));
    obj->idx = (s16)i;
    obj->prio = prio;
    N64InsertObj(obj);
    if (mdlcnt != 0) {
        obj->model = HuMemDirectMallocNum(HEAP_HEAP, mdlcnt * sizeof(s16), HU_MEMNUM_OVL);
        if (obj->model != NULL) {
            obj->mdlcnt = mdlcnt;
            for (i = 0; i < mdlcnt; i++) {
                obj->model[i] = -1;
            }
        }
    }
    if (mtncnt != 0) {
        obj->motion = HuMemDirectMallocNum(HEAP_HEAP, mtncnt * sizeof(s16), HU_MEMNUM_OVL);
        if (obj->motion != NULL) {
            obj->mtncnt = mtncnt;
            for (i = 0; i < mtncnt; i++) {
                obj->motion[i] = -1;
            }
        }
    }
    obj->stat = 4;
    obj->func = func;
    obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
    n64ObjNum++;
    return obj;
}

void N64DelObj(N64Obj *obj)
{
    if (obj == NULL || obj->stat == 0) {
        return;
    }
    if (obj->next >= 0) {
        n64Obj[obj->next].prev = obj->prev;
    } else {
        n64ObjLast = obj->prev;
    }
    if (obj->prev >= 0) {
        n64Obj[obj->prev].next = obj->next;
    } else {
        n64ObjFirst = obj->next;
    }
    obj->stat = 0;
    n64ObjNum--;
}

void N64SetStatBit(N64Obj *obj, u16 bit)
{
    if (obj != NULL) {
        obj->stat |= bit;
    }
}

void N64ResetStatBit(N64Obj *obj, u16 bit)
{
    if (obj != NULL) {
        obj->stat &= (u16)(~bit);
    }
}

static u16 N64PadBuildBtn(s32 p)
{
    u16 btn = 0;

    if (HuPadBtn[p] & PAD_BUTTON_A) {
        btn |= N64_A_BUTTON;
    }
    if (HuPadBtn[p] & PAD_BUTTON_B) {
        btn |= N64_B_BUTTON;
    }
    /* Schmitt hysteresis on analog L/R triggers prevents chatter near threshold
     * while unifying analog pull and digital click into a single clean press. */
    if ((HuPadBtn[p] & PAD_TRIGGER_L) || HuPadTrigL[p] >= 105) {
        n64PadTrigLHeld[p] = 1;
    } else if (HuPadTrigL[p] <= 60) {
        n64PadTrigLHeld[p] = 0;
    }
    if ((HuPadBtn[p] & PAD_TRIGGER_R) || HuPadTrigR[p] >= 105) {
        n64PadTrigRHeld[p] = 1;
    } else if (HuPadTrigR[p] <= 60) {
        n64PadTrigRHeld[p] = 0;
    }
    if ((HuPadBtn[p] & PAD_TRIGGER_Z) || n64PadTrigLHeld[p]) {
        btn |= N64_Z_TRIG;
    }
    if (HuPadBtn[p] & PAD_BUTTON_START) {
        btn |= N64_START_BUTTON;
    }
    if (n64PadTrigRHeld[p]) {
        btn |= N64_R_TRIG;
    }
    if (HuPadBtn[p] & PAD_BUTTON_UP) {
        btn |= N64_U_JPAD;
    }
    if (HuPadBtn[p] & PAD_BUTTON_DOWN) {
        btn |= N64_D_JPAD;
    }
    if (HuPadBtn[p] & PAD_BUTTON_LEFT) {
        btn |= N64_L_JPAD;
    }
    if (HuPadBtn[p] & PAD_BUTTON_RIGHT) {
        btn |= N64_R_JPAD;
    }
    if (n64PadCBtnOn) {
        if (HuPadSubStkY[p] > 40) {
            btn |= N64_U_CBUTTONS;
        } else if (HuPadSubStkY[p] < -40) {
            btn |= N64_D_CBUTTONS;
        }
        if (HuPadSubStkX[p] < -40) {
            btn |= N64_L_CBUTTONS;
        } else if (HuPadSubStkX[p] > 40) {
            btn |= N64_R_CBUTTONS;
        }
    }
    return btn;
}

static void N64PadSample60(void)
{
    s32 i, p;
    u16 btn;

    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].iscom) {
            continue;
        }
        p = GWPlayerCfg[i].pad_idx & 3;
        btn = N64PadBuildBtn(p);
        n64PadDownLatch[p] |= (u16)(btn & ~n64PadPrev60[p]);
        n64PadPrev60[p] = btn;
    }
}

static void N64PadRead(void)
{
    s32 i, p;
    u16 btn, down;
    s32 x, y;
    u16 old[4];

    for (p = 0; p < 4; p++) {
        old[p] = N64PadBtn[p];
        N64PadBtn[p] = 0;
        N64PadBtnDown[p] = 0;
        N64PadStkX[p] = 0;
        N64PadStkY[p] = 0;
    }
    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].iscom) {
            continue;
        }
        p = GWPlayerCfg[i].pad_idx & 3;
        btn = N64PadBuildBtn(p);
        down = (u16)((btn & ~old[p]) | n64PadDownLatch[p]);
        n64PadDownLatch[p] = 0;
        n64PadPrev60[p] = btn;
        N64PadBtn[p] = (u16)(btn | down);
        N64PadBtnDown[p] = down;
        /* GameCube stick reaches ~72, N64 stick ~80 */
        x = (HuPadStkX[p] * 80) / 72;
        y = (HuPadStkY[p] * 80) / 72;
        if (x > 80) {
            x = 80;
        } else if (x < -80) {
            x = -80;
        }
        if (y > 80) {
            y = 80;
        } else if (y < -80) {
            y = -80;
        }
        N64PadStkX[p] = (s8)x;
        N64PadStkY[p] = (s8)y;
    }
}

extern void N64SeqUpdate(void);
extern void N64SeqStopAll(void);
extern float N64PlayerBaseScaleGet(N64Obj *obj);
extern float N64ChrMdlBaseScaleGet(s16 mdlId);

static void N64ObjMain(void)
{
    s16 i, prev;
    N64Obj *obj;

    N64PadRead();
    N64GfxTickBegin();
    for (i = n64ObjLast; i != -1; i = prev) {
        obj = &n64Obj[i];
        prev = obj->prev;
        if (obj->stat & 3) {
            continue;
        }
        if (obj->func != NULL && !(obj->stat & (0x40 | 0x10 | 0x08))) {
            obj->func(obj);
        }
        if (obj->stat == 0 || (obj->stat & 3)) {
            continue;
        }
        if (obj->model != NULL && obj->model[0] != -1 && !(obj->stat & N64_OBJ_STAT_NOMODELSYNC)) {
            float bs = N64PlayerBaseScaleGet(obj);
            if (bs == 1.0f) {
                bs = N64ChrMdlBaseScaleGet(obj->model[0]);
            }
            Hu3DModelPosSet(obj->model[0], obj->trans.x, obj->trans.y, obj->trans.z);
            Hu3DModelRotSet(obj->model[0], obj->rot.x, obj->rot.y, obj->rot.z);
            Hu3DModelScaleSet(obj->model[0], obj->scale.x * bs, obj->scale.y * bs, obj->scale.z * bs);
        }
    }
    N64GfxTickEnd();
    N64GMesExec();
    N64PlayerFrameEnd();
    N64FrameCount++;
}

static void N64TickObjFunc(OMOBJ *object)
{
    (void)object;
    N64SeqUpdate();
    N64PadSample60();
    n64TickAcc++;
    if (n64TickAcc >= n64TickDiv) {
        n64TickAcc = 0;
        N64ObjMain();
    }
    N64CameraUpdate();
}

void N64InitObjMan(s16 maxObjs)
{
    s32 i;

    if (maxObjs > N64_OBJ_MAX) {
        maxObjs = N64_OBJ_MAX;
    }
    if (maxObjs <= 0) {
        maxObjs = N64_OBJ_MAX;
    }
    n64ObjMax = maxObjs;
    for (i = 0; i < N64_OBJ_MAX; i++) {
        n64Obj[i].stat = 0;
    }
    n64ObjFirst = n64ObjLast = -1;
    n64ObjNum = 0;
    n64TickAcc = n64TickDiv - 1; /* run on first frame */
    N64FrameCount = 0;
    for (i = 0; i < 4; i++) {
        n64PadPrev60[i] = 0;
        n64PadDownLatch[i] = 0;
        n64PadTrigLHeld[i] = 0;
        n64PadTrigRHeld[i] = 0;
    }
    n64CamMade = 0;
    n64CamNum = 1;
    n64CamDirectMask = 0;
    for (i = 0; i < N64_CAM_MAX; i++) {
        N64CenterM[i].x = N64CenterM[i].y = N64CenterM[i].z = 0.0f;
        N64CRotM[i].x = N64CRotM[i].y = N64CRotM[i].z = 0.0f;
        N64CZoomM[i] = 1000.0f;
        n64CamPrevCenter[i].x = n64CamPrevCenter[i].y = n64CamPrevCenter[i].z = 0.0f;
        n64CamPrevRot[i].x = n64CamPrevRot[i].y = n64CamPrevRot[i].z = 0.0f;
        n64CamPrevZoom[i] = 1000.0f;
    }
    for (i = 0; i < 4; i++) {
        N64PadBtn[i] = N64PadBtnDown[i] = 0;
        N64PadStkX[i] = N64PadStkY[i] = 0;
    }
    n64ObjMan = omInitObjMan(64, 8192);
    N64GfxInit();
    n64TickObj = omAddObjEx(n64ObjMan, 100, 0, 0, -1, N64TickObjFunc);
    n64TickObj->work[0] = 0;
    omGameSysInit(n64ObjMan);
}

/* ---- cameras ---- */
void N64CameraInit(float fov, float near, float far)
{
    n64CamNum = 1;
    n64CamMade |= 1;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, fov, near, far, 4.0f / 3.0f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
}

void N64CameraMultiInit(s32 n)
{
    s32 i;

    if (n > N64_CAM_MAX) {
        n = N64_CAM_MAX;
    }
    if (n < 1) {
        n = 1;
    }
    n64CamNum = n;
    n64CamMade |= (1 << n) - 1;
    Hu3DCameraCreate((1 << n) - 1);
    for (i = 0; i < n; i++) {
        Hu3DCameraPerspectiveSet(1 << i, 60.0f, 80.0f, 4000.0f, 4.0f / 3.0f);
        Hu3DCameraViewportSet(1 << i, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    }
}

void N64CamPerspectiveSet(s32 cam, float fov, float near, float far)
{
    N64CamEnsure(cam);
    if (cam >= 0 && cam < N64_CAM_MAX) {
        if (near <= 0.01f) {
            near = 80.0f;
        }
        if (far <= near + 1.0f || (near >= 10.0f && far < 20000.0f)) {
            far = 20000.0f;
        }
        Hu3DCameraPerspectiveSet(1 << cam, fov, near, far, 4.0f / 3.0f);
    }
}

void N64ScissorSet(s32 cam, float x0, float y0, float x1, float y1)
{
    s32 sx0;
    s32 sy0;
    s32 sx1;
    s32 sy1;

    N64CamEnsure(cam);
    if (cam >= 0 && cam < N64_CAM_MAX) {
        sx0 = (s32)(x0 * 2.0f);
        sy0 = (s32)(y0 * 2.0f);
        sx1 = (s32)(x1 * 2.0f);
        sy1 = (s32)(y1 * 2.0f);
        if (sx0 < 0) {
            sx0 = 0;
        } else if (sx0 > 640) {
            sx0 = 640;
        }
        if (sy0 < 0) {
            sy0 = 0;
        } else if (sy0 > 480) {
            sy0 = 480;
        }
        if (sx1 < 0) {
            sx1 = 0;
        } else if (sx1 > 640) {
            sx1 = 640;
        }
        if (sy1 < 0) {
            sy1 = 0;
        } else if (sy1 > 480) {
            sy1 = 480;
        }
        if (sx1 > sx0 && sy1 > sy0) {
            Hu3DCameraScissorSet(1 << cam, (u32)sx0, (u32)sy0,
                (u32)(sx1 - sx0), (u32)(sy1 - sy0));
        } else {
            Hu3DCameraScissorSet(1 << cam, 0, 0, 0, 0);
        }
    }
}

void N64ViewportSet(s32 cam, float sx, float sy, float sz, float tx, float ty, float tz)
{
    float hw = sx / 4.0f;
    float hh = sy / 4.0f;
    float cx = tx / 4.0f;
    float cy = ty / 4.0f;

    (void)sz;
    (void)tz;
    N64CamEnsure(cam);
    if (cam >= 0 && cam < N64_CAM_MAX) {
        Hu3DCameraViewportSet(1 << cam, (cx - hw) * 2.0f, (cy - hh) * 2.0f,
            hw * 4.0f, hh * 4.0f, 0.0f, 1.0f);
    }
}

void N64ModelCamSet(s16 mdlId, s32 mask)
{
    if (mdlId >= 0) {
        Hu3DModelCameraSet(mdlId, mask);
    }
}

s32 N64CamUsed(s32 cam)
{
    if (cam < 0 || cam >= N64_CAM_MAX) {
        return 0;
    }
    return (n64CamMade >> cam) & 1;
}

void N64CamDirectPosSet(s32 cam, const Vec *eye, const Vec *up, const Vec *target)
{
    if (cam < 0 || cam >= N64_CAM_MAX || eye == NULL || up == NULL || target == NULL) {
        return;
    }
    N64CamEnsure(cam);
    n64CamDirectMask |= (u8)(1U << cam);
    n64CamPrevCenter[cam] = N64CenterM[cam];
    n64CamPrevRot[cam] = N64CRotM[cam];
    n64CamPrevZoom[cam] = N64CZoomM[cam];
    Hu3DCameraPosSet(1 << cam, eye->x, eye->y, eye->z, up->x, up->y, up->z,
        target->x, target->y, target->z);
}

void N64CameraUpdate(void)
{
    s32 i;

    for (i = 0; i < n64CamNum; i++) {
        float sx, cx, sy, cy;
        Vec eye, up;

        if (n64CamDirectMask & (u8)(1U << i)) {
            if (N64CenterM[i].x == n64CamPrevCenter[i].x &&
                N64CenterM[i].y == n64CamPrevCenter[i].y &&
                N64CenterM[i].z == n64CamPrevCenter[i].z &&
                N64CRotM[i].x == n64CamPrevRot[i].x &&
                N64CRotM[i].y == n64CamPrevRot[i].y &&
                N64CRotM[i].z == n64CamPrevRot[i].z &&
                N64CZoomM[i] == n64CamPrevZoom[i]) {
                continue;
            }
            n64CamDirectMask &= (u8)(~(1U << i));
        }
        sx = N64Sind(N64CRotM[i].x);
        cx = N64Cosd(N64CRotM[i].x);
        sy = N64Sind(N64CRotM[i].y);
        cy = N64Cosd(N64CRotM[i].y);

        eye.x = N64CenterM[i].x + sy * cx * N64CZoomM[i];
        eye.y = N64CenterM[i].y - sx * N64CZoomM[i];
        eye.z = N64CenterM[i].z + cy * cx * N64CZoomM[i];
        up.x = sy * sx;
        up.y = cx;
        up.z = cy * sx;
        Hu3DCameraPosSet(1 << i, eye.x, eye.y, eye.z, up.x, up.y, up.z,
            N64CenterM[i].x, N64CenterM[i].y, N64CenterM[i].z);
    }
}

/* ---- math & RNG ---- */
float N64Sind(float deg)
{
    return (float)sin(M_PI * (double)deg / 180.0);
}

float N64Cosd(float deg)
{
    return (float)cos(M_PI * (double)deg / 180.0);
}

float N64Atan2d(float y, float x)
{
    return (float)(atan2((double)y, (double)x) * 180.0 / M_PI);
}

s32 N64Rand16(void)
{
    s32 hi = frandu8();
    s32 lo = frandu8();

    return (hi << 8) | lo;
}

u8 N64Rand8(void)
{
    return frandu8();
}

/* ---- overlay ---- */
s32 N64ExitRequested(void)
{
    return omSysExitReq == 1;
}

void N64OvlReturn(void)
{
    N64SeqStopAll();
    N64GfxClose();
    omOvlReturnEx(1, 1);
}

void N64BonusCoinAdd(s32 player, s32 coins)
{
    if (player < 0 || player >= 4) {
        return;
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayerCoinWinAdd(player, coins);
    }
}

void N64DuelResultSet(s32 player)
{
    Mp7DuelResultSet(player);
}
