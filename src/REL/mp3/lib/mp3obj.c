/* MP3 port: MP3's object manager, pads, camera and maths on MP4 (see include/mp3/mp3lib.h).
 * MP3 game logic runs at 30 Hz: one MP4 object calls Mp3ObjMain on every second frame. */
#include "mp3/mp3lib.h"
#include "game/objsub.h"
#include "game/frand.h"

#define MP3_OBJ_MAX 64

static Mp3Obj mp3Obj[MP3_OBJ_MAX];
static s16 mp3ObjMax;
static s16 mp3ObjFirst = -1; /* highest priority */
static s16 mp3ObjLast = -1;  /* lowest priority, runs first */
static s16 mp3ObjNum;
u32 Mp3FrameCount;

u16 Mp3PadBtn[4];
u16 Mp3PadBtnDown[4];
s8 Mp3PadStkX[4];
s8 Mp3PadStkY[4];

/* MP3 CenterM / CRotM / CZoomM: one set per camera (Center / CRot / CZoom = camera 0) */
Vec Mp3CenterM[MP3_CAM_MAX];
Vec Mp3CRotM[MP3_CAM_MAX];
float Mp3CZoomM[MP3_CAM_MAX] = { 1000.0f, 1000.0f, 1000.0f, 1000.0f };
static s32 mp3CamNum = 1;
static s32 mp3CamMade; /* cameras created (bit per camera) */

static void Mp3CamEnsure(s32 cam)
{
    if (cam < 0 || cam >= MP3_CAM_MAX) {
        return;
    }
    if (!(mp3CamMade & (1 << cam))) {
        mp3CamMade |= 1 << cam;
        Hu3DCameraCreate(1 << cam);
        Hu3DCameraPerspectiveSet(1 << cam, 60.0f, 80.0f, 4000.0f, 4.0f / 3.0f);
        Hu3DCameraViewportSet(1 << cam, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    }
    if (cam >= mp3CamNum) {
        mp3CamNum = cam + 1;
    }
}


static HUPROCESS *mp3ObjMan;
static OMOBJ *mp3TickObj;

static void Mp3InsertObj(Mp3Obj *obj)
{
    s16 idx = obj->idx;
    s16 i, prevIdx = -1;
    Mp3Obj *o = NULL;

    if (mp3ObjFirst == -1) {
        obj->prev = obj->next = -1;
        mp3ObjFirst = mp3ObjLast = idx;
        return;
    }
    /* MP3 omInsertObj: sorted by priority, highest first, a new object goes before equals */
    for (i = mp3ObjFirst; i != -1; i = o->next) {
        o = &mp3Obj[i];
        if (o->prio <= obj->prio) {
            break;
        }
        prevIdx = i;
    }
    if (i != -1) {
        obj->prev = o->prev;
        obj->next = i;
        if (o->prev != -1) {
            mp3Obj[o->prev].next = idx;
        } else {
            mp3ObjFirst = idx;
        }
        o->prev = idx;
    } else {
        obj->next = -1;
        obj->prev = prevIdx;
        mp3Obj[prevIdx].next = idx;
        mp3ObjLast = idx;
    }
}

Mp3Obj *Mp3AddObj(s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, Mp3ObjFunc func)
{
    Mp3Obj *obj;
    s32 i;

    for (i = 0; i < mp3ObjMax; i++) {
        if (mp3Obj[i].stat == 0) {
            break;
        }
    }
    if (i >= mp3ObjMax) {
        OSReport("mp3: object list full\n");
        return NULL;
    }
    obj = &mp3Obj[i];
    memset(obj, 0, sizeof(Mp3Obj));
    obj->idx = i;
    obj->prio = prio;
    Mp3InsertObj(obj);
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
    mp3ObjNum++;
    return obj;
}

void Mp3DelObj(Mp3Obj *obj)
{
    if (obj == NULL || obj->stat == 0) {
        return;
    }
    if (obj->next >= 0) {
        mp3Obj[obj->next].prev = obj->prev;
    } else {
        mp3ObjLast = obj->prev;
    }
    if (obj->prev >= 0) {
        mp3Obj[obj->prev].next = obj->next;
    } else {
        mp3ObjFirst = obj->next;
    }
    obj->stat = 0;
    mp3ObjNum--;
}

void Mp3SetStatBit(Mp3Obj *obj, u16 bit)
{
    if (obj != NULL) {
        obj->stat |= bit;
    }
}

/* MP3 reads the controllers once per frame. CPU players' pads start empty: the game writes
   them itself (MP3 CPU code runs before the code that reads them). */
static void Mp3PadRead(void)
{
    s32 i, p;
    u16 btn;
    s32 x, y;
    u16 old[4];

    for (p = 0; p < 4; p++) {
        old[p] = Mp3PadBtn[p];
        Mp3PadBtn[p] = 0;
        Mp3PadStkX[p] = Mp3PadStkY[p] = 0;
    }
    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].iscom) {
            continue;
        }
        p = GWPlayerCfg[i].pad_idx & 3;
        btn = 0;
        /* N64 pad on a GameCube pad: A, B, Z, Start; C buttons on the C stick */
        if (HuPadBtn[p] & PAD_BUTTON_A) {
            btn |= MP3_A_BUTTON;
        }
        if (HuPadBtn[p] & PAD_BUTTON_B) {
            btn |= MP3_B_BUTTON;
        }
        if (HuPadBtn[p] & (PAD_TRIGGER_Z | PAD_TRIGGER_L)) {
            btn |= MP3_Z_TRIG;
        }
        if (HuPadBtn[p] & PAD_BUTTON_START) {
            btn |= MP3_START_BUTTON;
        }
        if (HuPadBtn[p] & PAD_TRIGGER_R) {
            btn |= 0x0010;
        }
        if (HuPadBtn[p] & PAD_BUTTON_UP) {
            btn |= 0x0800;
        }
        if (HuPadBtn[p] & PAD_BUTTON_DOWN) {
            btn |= 0x0400;
        }
        if (HuPadBtn[p] & PAD_BUTTON_LEFT) {
            btn |= 0x0200;
        }
        if (HuPadBtn[p] & PAD_BUTTON_RIGHT) {
            btn |= 0x0100;
        }
        /* N64 C buttons on the C stick (U 0x8, D 0x4, L 0x2, R 0x1) */
        if (HuPadSubStkY[p] > 40) {
            btn |= 0x0008;
        } else if (HuPadSubStkY[p] < -40) {
            btn |= 0x0004;
        }
        if (HuPadSubStkX[p] < -40) {
            btn |= 0x0002;
        } else if (HuPadSubStkX[p] > 40) {
            btn |= 0x0001;
        }
        Mp3PadBtn[p] = btn;
        Mp3PadBtnDown[p] = btn & ~old[p];
        /* GameCube stick reaches about 72, an N64 stick about 80 */
        x = HuPadStkX[p] * 80 / 72;
        y = HuPadStkY[p] * 80 / 72;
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
        Mp3PadStkX[p] = x;
        Mp3PadStkY[p] = y;
    }
}

void Mp3CameraUpdate(void);
void Mp3PlayerFrameEnd(void);
void Mp3SeqUpdate(void);
void Mp3SeqStopAll(void);
float Mp3PlayerBaseScaleGet(Mp3Obj *obj);
float Mp3ChrMdlBaseScaleGet(s16 mdlId);

/* MP3 omMain: lowest priority first; after an object runs, its first model gets its position */
static void Mp3ObjMain(void)
{
    s16 i, prev;
    Mp3Obj *obj;

    Mp3PadRead();
    Mp3GfxTickBegin();
    for (i = mp3ObjLast; i != -1; i = prev) {
        obj = &mp3Obj[i];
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
        if (obj->model != NULL && obj->model[0] != -1 && !(obj->stat & MP3_OBJ_STAT_NOMODELSYNC)) {
            float bs = Mp3PlayerBaseScaleGet(obj);
            if (bs == 1.0f) {
                bs = Mp3ChrMdlBaseScaleGet(obj->model[0]);
            }
            Hu3DModelPosSet(obj->model[0], obj->trans.x, obj->trans.y, obj->trans.z);
            Hu3DModelRotSet(obj->model[0], obj->rot.x, obj->rot.y, obj->rot.z);
            Hu3DModelScaleSet(obj->model[0], obj->scale.x * bs, obj->scale.y * bs, obj->scale.z * bs);
        }
    }
    Mp3GfxTickEnd();
    Mp3GMesExec();
    Mp3PlayerFrameEnd();
    Mp3FrameCount++;
}

static void Mp3TickObjFunc(OMOBJ *object)
{
    /* MP3 runs at 30 frames a second: every second MP4 frame */
    Mp3SeqUpdate();
    object->work[0] ^= 1;
    if (object->work[0]) {
        Mp3ObjMain();
    }
    Mp3CameraUpdate();
}

void Mp3InitObjMan(s16 maxObjs)
{
    s32 i;

    if (maxObjs > MP3_OBJ_MAX) {
        maxObjs = MP3_OBJ_MAX;
    }
    mp3ObjMax = maxObjs;
    for (i = 0; i < MP3_OBJ_MAX; i++) {
        mp3Obj[i].stat = 0;
    }
    mp3ObjFirst = mp3ObjLast = -1;
    mp3ObjNum = 0;
    Mp3FrameCount = 0;
    mp3CamMade = 0;
    mp3CamNum = 1;
    for (i = 0; i < MP3_CAM_MAX; i++) {
        Mp3CenterM[i].x = Mp3CenterM[i].y = Mp3CenterM[i].z = 0.0f;
        Mp3CRotM[i].x = Mp3CRotM[i].y = Mp3CRotM[i].z = 0.0f;
        Mp3CZoomM[i] = 1000.0f;
    }
    for (i = 0; i < 4; i++) {
        Mp3PadBtn[i] = Mp3PadBtnDown[i] = 0;
        Mp3PadStkX[i] = Mp3PadStkY[i] = 0;
    }
    mp3ObjMan = omInitObjMan(64, 8192);
    Mp3GfxInit();
    mp3TickObj = omAddObjEx(mp3ObjMan, 100, 0, 0, -1, Mp3TickObjFunc);
    mp3TickObj->work[0] = 0;
    /* MP4: reset key / pause off / coin win reset / practice exit, like every MP4 game */
    omGameSysInit(mp3ObjMan);
}

/* ---- camera: MP3 omOutView / omOutViewMulti (same formula as MP4's) ---- */
void Mp3CameraInit(float fov, float near, float far)
{
    mp3CamNum = 1;
    mp3CamMade |= 1;
    Hu3DCameraCreate(1);
    /* MP3 draws 320x240 at 4:3; the MP4 screen is 4:3 as well */
    Hu3DCameraPerspectiveSet(1, fov, near, far, 4.0f / 3.0f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
}

/* MP3 omOutViewMulti with work[0] = n cameras; each gets Hu3DCamSetPerspective / ScissorSet / ViewportSet */
void Mp3CameraMultiInit(s32 n)
{
    s32 i;

    if (n > MP3_CAM_MAX) {
        n = MP3_CAM_MAX;
    }
    mp3CamNum = n;
    mp3CamMade |= (1 << n) - 1;
    Hu3DCameraCreate((1 << n) - 1);
    for (i = 0; i < n; i++) {
        Hu3DCameraPerspectiveSet(1 << i, 60.0f, 80.0f, 4000.0f, 4.0f / 3.0f);
        Hu3DCameraViewportSet(1 << i, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    }
}

/* MP3 Hu3DCamSetPerspective(cam, fov, near, far) */
void Mp3CamPerspectiveSet(s32 cam, float fov, float near, float far)
{
    if (cam < 0 || cam >= MP3_CAM_MAX) {
        return;
    }
    Mp3CamEnsure(cam);
    Hu3DCameraPerspectiveSet(1 << cam, fov, near, far, 4.0f / 3.0f);
}

/* MP3 ScissorSet(cam, x0, y0, x1, y1) on the 320x240 screen */
void Mp3ScissorSet(s32 cam, float x0, float y0, float x1, float y1)
{
    s32 sx0, sy0, sx1, sy1;

    if (cam < 0 || cam >= MP3_CAM_MAX) {
        return;
    }
    Mp3CamEnsure(cam);
    sx0 = (s32)(x0 * 2.0f);
    sy0 = (s32)(y0 * 2.0f);
    sx1 = (s32)(x1 * 2.0f);
    sy1 = (s32)(y1 * 2.0f);
    if (sx0 < 0) {
        sx0 = 0;
    }
    if (sy0 < 0) {
        sy0 = 0;
    }
    if (sx1 > 640) {
        sx1 = 640;
    }
    if (sy1 > 480) {
        sy1 = 480;
    }
    if (sx1 <= sx0 || sy1 <= sy0) {
        sx0 = sy0 = 0;
        sx1 = sy1 = 1;
    }
    Hu3DCameraScissorSet(1 << cam, (u32)sx0, (u32)sy0, (u32)(sx1 - sx0), (u32)(sy1 - sy0));
}

/* MP3 ViewportSet(cam, scale x, y, z, translate x, y, z): N64 Vp in quarter pixels of the 320x240
   screen (scale = half size, translate = centre). MP4: the same rectangle on 640x480. */
void Mp3ViewportSet(s32 cam, float sx, float sy, float sz, float tx, float ty, float tz)
{
    float hw = sx / 4.0f, hh = sy / 4.0f, cx = tx / 4.0f, cy = ty / 4.0f;

    (void)sz;
    (void)tz;
    if (cam < 0 || cam >= MP3_CAM_MAX) {
        return;
    }
    Mp3CamEnsure(cam);
    Hu3DCameraViewportSet(1 << cam, (cx - hw) * 2.0f, (cy - hh) * 2.0f, hw * 4.0f, hh * 4.0f, 0.0f, 1.0f);
}

/* MP3 func_8001C8A8(model, mask): cameras that draw the model (bit 0 = camera 0) */
void Mp3ModelCamSet(s16 mdlId, s32 mask)
{
    if (mdlId >= 0) {
        Hu3DModelCameraSet(mdlId, mask);
    }
}

void Mp3CameraUpdate(void)
{
    s32 i;

    for (i = 0; i < mp3CamNum; i++) {
        float sx = Mp3Sind(Mp3CRotM[i].x), cx = Mp3Cosd(Mp3CRotM[i].x);
        float sy = Mp3Sind(Mp3CRotM[i].y), cy = Mp3Cosd(Mp3CRotM[i].y);
        Vec eye, up;

        eye.x = Mp3CenterM[i].x + sy * cx * Mp3CZoomM[i];
        eye.y = Mp3CenterM[i].y - sx * Mp3CZoomM[i];
        eye.z = Mp3CenterM[i].z + cy * cx * Mp3CZoomM[i];
        up.x = sy * sx;
        up.y = cx;
        up.z = cy * sx;
        Hu3DCameraPosSet(1 << i, eye.x, eye.y, eye.z, up.x, up.y, up.z, Mp3CenterM[i].x, Mp3CenterM[i].y, Mp3CenterM[i].z);
    }
}

/* ---- MP3 maths (degrees) ---- */
float Mp3Sind(float deg)
{
    return sin(M_PI * deg / 180.0);
}

float Mp3Cosd(float deg)
{
    return cos(M_PI * deg / 180.0);
}

float Mp3Atan2d(float y, float x)
{
    return atan2(y, x) * 180.0 / M_PI;
}

/* MP3 rand16() = (rand8() << 8) | rand8() */
s32 Mp3Rand16(void)
{
    s32 hi = frandu8();
    s32 lo = frandu8();

    return (hi << 8) | lo;
}

/* ---- overlay ---- */
s32 Mp3ExitRequested(void)
{
    return omSysExitReq == 1;
}

void Mp3OvlReturn(void)
{
    Mp3SeqStopAll();
    Mp3GfxClose();
    omOvlReturnEx(1, 1);
}

void Mp3BonusCoinAdd(s32 player, s32 coins)
{
    if (player < 0 || player >= 4) {
        return;
    }
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        GWPlayerCoinWinAdd(player, coins);
    }
}

void Mp3DuelResultSet(s32 player)
{
    Mp7DuelResultSet(player);
}

/* 1 when MP3 camera cam is in use (made by the game's camera calls) */
s32 Mp3CamUsed(s32 cam)
{
    if (cam < 0 || cam >= MP3_CAM_MAX) {
        return 0;
    }
    return (mp3CamMade >> cam) & 1;
}
