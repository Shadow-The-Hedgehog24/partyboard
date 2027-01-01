/* Mario Party 6 minigame port: MP6 main.dol engine functions MP4 lacks, or has with another meaning, written on
 * MP4's engine inside each MP6 REL (include/mp6/mp6engine.h). Names, arguments and behaviour follow the MP6 decomp
 * (mariopartyrd/marioparty5 src/game/*.c); several bodies are the MP7 port's (src/REL/mp7/lib), MP7's engine being
 * MP6's. No main.dol change. */
#include "mp6/mp6compat.h"
#include "game/hsfman.h"
#include "game/hsfload.h"
#include "game/hu3dmp7.h"
#include "game/disp.h"
#include "game/msm.h"

/* main.dol hsfman.c (v17z219); game/hu3d.h lacks them */
void Hu3DShadowCamCreate(float fov, float nnear, float ffar, s32 camBit);
void Hu3DShadowCamPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s32 camBit);
void Hu3DShadowCamTPLvlSet(float tpLvl, s32 camBit);

/* ---- objects: MP6 code runs its objects on a 64 KB omMain stack ----
 * Translated MP6 code keeps every PowerPC register in a stack frame (550-1100 bytes a call), so the object
 * functions overflow omMain's 16 KB stack into its own HUPROCESS (the MP7 port's v17z188 Bubble Brawl freeze).
 * MP4's objmain.c gives MP7 overlays 64 KB; MP6 games call omInitObjMan through this copy of it (mp6recomp.h) that
 * does the same. Fields as objmain.c's omObjMan / omObjGroup. */
#define MP6_OM_MAX_GROUPS 10
typedef struct {
    u16 next_idx;
    u16 max_objs;
    u16 num_objs;
    u16 *next;
    OMOBJ **obj;
} MP6OMGROUP;

typedef struct {
    s16 max_objs;
    s16 num_objs;
    s16 next_idx;
    s16 obj_last;
    s16 obj_first;
    s16 unkA;
    OMOBJ *obj;
    MP6OMGROUP *group;
} MP6OMMAN;

static void Mp6CameraViewInit(void);
extern void MgScoreBoxInit(void); /* m6_mgscore.c */

HUPROCESS *Mp6InitObjMan(s16 maxObjs, s32 prio)
{
    MP6OMGROUP *groupAll;
    OMOBJ *objAll;
    OMOBJ *obj;
    MP6OMMAN *objman;
    HUPROCESS *process;
    s32 i;

    maxObjs += 5;
    omSysExitReq = FALSE;
    process = HuPrcChildCreate(omMain, prio, 0x10000, 0, omwatchproc);
    if (process == NULL) {
        process = HuPrcChildCreate(omMain, prio, 0x8000, 0, omwatchproc);
    }
    if (process == NULL) {
        process = HuPrcChildCreate(omMain, prio, 16384, 0, omwatchproc);
    }
    OSReport("objman>MP6 omMain stack %s\n", process ? "big" : "none");
    if (process == NULL) {
        return NULL;
    }
    HuPrcSetStat(process, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    objman = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MP6OMMAN), HU_MEMNUM_OVL);
    objAll = HuMemDirectMallocNum(HEAP_HEAP, maxObjs * sizeof(OMOBJ), HU_MEMNUM_OVL);
    groupAll = HuMemDirectMallocNum(HEAP_HEAP, MP6_OM_MAX_GROUPS * sizeof(MP6OMGROUP), HU_MEMNUM_OVL);
    if (objman == NULL || objAll == NULL || groupAll == NULL) {
        if (groupAll != NULL) {
            HuMemDirectFree(groupAll);
        }
        if (objAll != NULL) {
            HuMemDirectFree(objAll);
        }
        if (objman != NULL) {
            HuMemDirectFree(objman);
        }
        HuPrcKill(process);
        return NULL;
    }
    objman->max_objs = maxObjs;
    process->user_data = objman;
    process->dtor = omDestroyObjMan;
    objman->num_objs = 0;
    objman->next_idx = 0;
    objman->obj_last = -1;
    objman->obj_first = -1;
    objman->obj = objAll;
    objman->group = groupAll;
    for (i = 0; i < maxObjs; i++) {
        obj = &objAll[i];
        obj->stat = 1;
        obj->prio = obj->prev = obj->next = -1;
        obj->mode = 0;
        obj->trans.x = obj->trans.y = obj->trans.z = obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
        obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
        obj->mdlId = obj->mtnId = NULL;
        obj->objFunc = obj->data = NULL;
        obj->nextNo = i + 1;
        obj->mtncnt = 0;
        obj->mtnId = NULL;
    }
    for (i = 0; i < MP6_OM_MAX_GROUPS; i++) {
        groupAll[i].max_objs = 0;
        groupAll[i].num_objs = 0;
        groupAll[i].next_idx = 0;
        groupAll[i].obj = NULL;
        groupAll[i].next = NULL;
    }
    omUPauseFlag = FALSE;
    HuPrcAllUPause(0);
    Mp6CameraViewInit();
    Mp6Nat_MgScoreBoxInit();
    return process;
}

/* translated code keeps its registers on the process stack too: scale stack safely with OOM fallback */
static u32 Mp6PrcStackScale(u32 stackSize)
{
    u32 scaled;

    if (stackSize == 0) {
        return 0x2000;
    }
    if (stackSize <= 0x1000) {
        return stackSize * 2;
    }
    if (stackSize >= 0x4000) {
        return stackSize;
    }
    scaled = stackSize + 0x1800;
    if (scaled > 0x4000) {
        scaled = 0x4000;
    }
    return scaled;
}

HUPROCESS *Mp6PrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra, HUPROCESS *parent)
{
    u32 scaled = Mp6PrcStackScale(stackSize);
    HUPROCESS *prc = HuPrcChildCreate(func, prio, scaled, extra, parent);

    if (prc == NULL && stackSize == 0 && scaled > 0x1000) {
        prc = HuPrcChildCreate(func, prio, 0x1000, extra, parent);
    }
    if (prc == NULL && scaled > stackSize) {
        prc = HuPrcChildCreate(func, prio, stackSize, extra, parent);
    }
    return prc;
}

HUPROCESS *Mp6PrcCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra)
{
    u32 scaled = Mp6PrcStackScale(stackSize);
    HUPROCESS *prc = HuPrcCreate(func, prio, scaled, extra);

    if (prc == NULL && stackSize == 0 && scaled > 0x1000) {
        prc = HuPrcCreate(func, prio, 0x1000, extra);
    }
    if (prc == NULL && scaled > stackSize) {
        prc = HuPrcCreate(func, prio, stackSize, extra);
    }
    return prc;
}

/* ---- run func on another stack (m6NN_rt.c: the game's setup on a 64 KB stack of its own, MP7 port v17z184) ---- */
#ifdef __MWERKS__
asm void Mp6CallOnStack(register void (*func)(void), register void *stackTop)
{
    // clang-format off
    nofralloc
    mflr r0
    stw r0, -4(r4)
    stw r1, -8(r4)
    stw r1, -16(r4)
    addi r1, r4, -16
    mtctr r3
    bctrl
    lwz r0, 12(r1)
    lwz r1, 8(r1)
    mtlr r0
    blr
    // clang-format on
}
#else
void Mp6CallOnStack(void (*func)(void), void *stackTop)
{
    func();
}
#endif

/* ---- camera view moves (MP6 objsysobj.c; the MP7 port's copy) ---- */

typedef struct {
    s16 no;
    s16 single;
    s16 moveType;
    HuVecF centerEnd;
    HuVecF rotEnd;
    float zoomEnd;
    u32 maxTime;
    HUPROCESS *process;
} MP6CAMVIEWWORK;

static MP6CAMVIEWWORK mp6CamView[16] = {
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 },
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }
};

static void Mp6CameraViewInit(void)
{
    s16 i;

    for (i = 0; i < 16; i++) {
        mp6CamView[i].no = -1;
    }
}

void omCameraViewSetMulti(s16 cameraBit, OMCAMERAVIEW *view)
{
    s16 i;

    if (view == NULL) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if (cameraBit & (1 << i)) {
            CRotM[i] = view->rot;
            CenterM[i] = view->center;
            CZoomM[i] = view->zoom;
            if (mp6CamView[i].no != -1) {
                HuPrcKill(mp6CamView[i].process);
                mp6CamView[i].no = -1;
            }
        }
    }
}

void omCameraViewSet(OMCAMERAVIEW *view)
{
    if (view == NULL) {
        return;
    }
    CRot = view->rot;
    Center = view->center;
    CZoom = view->zoom;
    if (mp6CamView[0].no != -1) {
        HuPrcKill(mp6CamView[0].process);
        mp6CamView[0].no = -1;
    }
}

static float Mp6AngleDiff(float end, float orig)
{
    float angle = end - orig;

    if (angle > 180.0f || angle < -180.0f) {
        return (end < orig) ? (360 + angle) : (angle - 360);
    }
    return angle;
}

static void Mp6CameraMoveProc(void)
{
    s16 no = (s16)(uintptr_t)HuPrcCurrentGet()->user_data;
    MP6CAMVIEWWORK *work = &mp6CamView[no];
    HuVecF rotOrig, centerOrig, diff;
    float zoomOrig, weight, t;
    u32 i;

    if (work->single) {
        rotOrig = CRot;
        centerOrig = Center;
        zoomOrig = CZoom;
    }
    else {
        rotOrig = CRotM[no];
        centerOrig = CenterM[no];
        zoomOrig = CZoomM[no];
    }
    diff.x = Mp6AngleDiff(work->rotEnd.x, rotOrig.x);
    diff.y = Mp6AngleDiff(work->rotEnd.y, rotOrig.y);
    diff.z = Mp6AngleDiff(work->rotEnd.z, rotOrig.z);
    for (i = 1; i <= work->maxTime; i++) {
        if (work->moveType == OM_CAMERAMOVE_SIMPLE) {
            t = HuSin(90.0f * ((float)i / (float)work->maxTime));
            weight = HuSin(90.0f * t);
        }
        else if (work->moveType == OM_CAMERAMOVE_COS) {
            weight = 1 - HuCos(90.0f * ((float)i / (float)work->maxTime));
        }
        else if (work->moveType == OM_CAMERAMOVE_LINEAR) {
            weight = (float)i / (float)work->maxTime;
        }
        else if (work->maxTime / 2 > i) {
            t = (float)i / (float)(work->maxTime / 2.0);
            weight = 0.5 * (1 - HuCos(90.0f * t));
        }
        else {
            t = (float)(i - (work->maxTime / 2)) / (float)(work->maxTime / 2.0);
            weight = 0.5 + (0.5 * HuSin(90.0 * HuSin(90.0f * t)));
        }
        if (work->single) {
            CZoom = zoomOrig + weight * (work->zoomEnd - zoomOrig);
            CRot.x = rotOrig.x + weight * diff.x;
            CRot.y = rotOrig.y + weight * diff.y;
            CRot.z = rotOrig.z + weight * diff.z;
            Center.x = centerOrig.x + weight * (work->centerEnd.x - centerOrig.x);
            Center.y = centerOrig.y + weight * (work->centerEnd.y - centerOrig.y);
            Center.z = centerOrig.z + weight * (work->centerEnd.z - centerOrig.z);
        }
        else {
            CZoomM[no] = zoomOrig + weight * (work->zoomEnd - zoomOrig);
            CRotM[no].x = rotOrig.x + weight * diff.x;
            CRotM[no].y = rotOrig.y + weight * diff.y;
            CRotM[no].z = rotOrig.z + weight * diff.z;
            CenterM[no].x = centerOrig.x + weight * (work->centerEnd.x - centerOrig.x);
            CenterM[no].y = centerOrig.y + weight * (work->centerEnd.y - centerOrig.y);
            CenterM[no].z = centerOrig.z + weight * (work->centerEnd.z - centerOrig.z);
        }
        HuPrcVSleep();
    }
    work->no = -1;
    HuPrcEnd();
}

s16 omCameraViewMoveMulti(u32 camera, OMCAMERAVIEW *view, s32 time, s16 moveType)
{
    s16 cameraBit = (camera == OM_CAMERA_SINGLE) ? 1 : (s16)camera;
    s16 i, num;

    if (view == NULL) {
        return 0;
    }
    if (time <= 0) {
        if (camera == OM_CAMERA_SINGLE) {
            omCameraViewSet(view);
        }
        else {
            omCameraViewSetMulti(cameraBit, view);
        }
        return 0;
    }
    for (i = num = 0; i < 16; i++) {
        if (cameraBit & (1 << i)) {
            MP6CAMVIEWWORK *work = &mp6CamView[i];
            HUPROCESS *process;

            if (work->no != -1) {
                HuPrcKill(work->process);
                work->no = -1;
            }
            process = HuPrcChildCreate(Mp6CameraMoveProc, 100, 4096, 0, HuPrcCurrentGet());
            if (process == NULL) {
                if (camera == OM_CAMERA_SINGLE) {
                    CRot = view->rot;
                    Center = view->center;
                    CZoom = view->zoom;
                }
                else {
                    CRotM[i] = view->rot;
                    CenterM[i] = view->center;
                    CZoomM[i] = view->zoom;
                }
                continue;
            }
            process->user_data = (void *)(uintptr_t)i;
            work->process = process;
            work->no = i;
            work->single = (camera == OM_CAMERA_SINGLE);
            work->centerEnd = view->center;
            work->rotEnd = view->rot;
            work->zoomEnd = view->zoom;
            work->maxTime = time;
            work->moveType = moveType;
            num++;
        }
    }
    return num;
}

s16 omCameraViewMove(OMCAMERAVIEW *view, s32 time, s16 moveType)
{
    return omCameraViewMoveMulti(OM_CAMERA_SINGLE, view, time, moveType);
}

s16 omCameraViewMoveSimple(OMCAMERAVIEW *view, s32 time)
{
    return omCameraViewMove(view, time, OM_CAMERAMOVE_SIMPLE);
}

s16 omCameraViewMoveSimpleMulti(u32 camera, OMCAMERAVIEW *view, s32 time)
{
    return omCameraViewMoveMulti(camera, view, time, OM_CAMERAMOVE_SIMPLE);
}

BOOL omCameraViewCheck(u32 cameraBit)
{
    s16 i;

    for (i = 0; i < 16; i++) {
        if ((cameraBit & (1 << i)) && mp6CamView[i].no != -1) {
            return FALSE;
        }
    }
    return TRUE;
}

/* ---- wipes ---- */

/* What MP6's wipe.c does and MP4's does not:
 * - MP4 needs one frame more to end a fade. MP6 games count the 60 frames themselves and ask for the fade in on the
 *   next one: MP4 still called the fade out running, dropped the request and the screen stayed covered for good
 *   (the MP7 port's v17z219 has the same rule in main.dol, for MP7 overlays only).
 * - A cross fade out is over at once: it only takes the picture the fade in then dissolves.
 * - The colour goes back to black when a fade in ends, so only the fades MP6 wants white are white.
 * - A game being quit may cover the screen while a fade in still runs. */
static void Mp6WipeSettle(void)
{
    if (wipeData.mode == WIPE_MODE_IN) {
        if (wipeData.copy_data != NULL) {
            HuMemDirectFree(wipeData.copy_data);
            wipeData.copy_data = NULL;
        }
        wipeData.mode = 0;
    }
    else {
        wipeData.mode = WIPE_MODE_BLANK;
    }
    wipeData.time = 0.0f;
    wipeData.stat = 0;
}

/* room for the picture? MP4's cross fade does not check */
static BOOL Mp6WipeCopyRoom(void)
{
    void *buf;

    if (wipeData.copy_data != NULL) {
        return TRUE;
    }
    buf = HuMemDirectMallocNum(HEAP_MODEL, GXGetTexBufferSize(wipeData.w, wipeData.h, GX_TF_RGB565, GX_FALSE, 0), HU_MEMNUM_OVL);
    if (buf == NULL) {
        return FALSE;
    }
    HuMemDirectFree(buf);
    return TRUE;
}

/* last in every frame */
static u8 mp6WipePrevMode;

void Mp6WipeFrame(void)
{
    if (mp6WipePrevMode == WIPE_MODE_IN && wipeData.mode == 0) {
        WipeColorSet(0, 0, 0);
    }
    mp6WipePrevMode = wipeData.mode;
}

/* MP6 wipe types: 0 normal, 1 cross, 2/3 dissolve, 4 view shift, 5 previous, 6 white fade, 7 star, 8 wave, 9 Bowser,
   10 moon, 11 sun, 12 sun and moon, 0x80 = keep the frame buffer. MP4 has normal and cross (and -1 = previous). */
void Mp6WipeCreate(s16 mode, s16 type, s16 maxTime)
{
    s16 mp4Type;
    BOOL cross;

    if (omSysExitReq) {
        if (wipeData.mode == WIPE_MODE_OUT || wipeData.mode == WIPE_MODE_BLANK) {
            return;
        }
        if (wipeData.mode == WIPE_MODE_IN && mode == WIPE_MODE_OUT) {
            Mp6WipeSettle();
        }
    }
    if (wipeData.stat != 0 && wipeData.time >= wipeData.duration
        && !(wipeData.mode == WIPE_MODE_OUT && wipeData.type == WIPE_TYPE_CROSS)) {
        Mp6WipeSettle(); /* all its frames were shown */
    }
    if (wipeData.stat != 0) {
        return; /* one is running */
    }
    if (mode == WIPE_MODE_OUT && wipeData.mode == WIPE_MODE_BLANK) {
        return; /* MP6: the screen is covered already */
    }
    if (type < 0 || type == 5) {
        mp4Type = WIPE_TYPE_PREV;
        cross = (wipeData.type == WIPE_TYPE_CROSS);
    }
    else {
        cross = ((type & 0x7F) == 1);
        mp4Type = cross ? WIPE_TYPE_CROSS : WIPE_TYPE_NORMAL;
        if (type == 6) {
            WipeColorSet(255, 255, 255);
        }
    }
    if (cross) {
        if ((mode == WIPE_MODE_IN && wipeData.copy_data == NULL) || (mode == WIPE_MODE_OUT && !Mp6WipeCopyRoom())) {
            mp4Type = WIPE_TYPE_NORMAL; /* no picture: a plain fade, as in MP6 */
        }
        else {
            WipeColorSet(255, 255, 255); /* MP4 multiplies the picture with the colour */
        }
    }
    WipeCreate(mode, mp4Type, maxTime);
    if (cross && mode == WIPE_MODE_OUT && wipeData.mode == WIPE_MODE_OUT) {
        wipeData.time = wipeData.duration; /* this frame takes the picture, the next one may fade in */
    }
}

/* MP6 wipe modes: 0 none, 1 in, 2 out, 3 done (screen covered). MP4's are the same. */
u8 WipeCheckIn(void)
{
    return wipeData.mode != 0;
}

u8 Mp6WipeCheck(void)
{
    return wipeData.mode != 0 && wipeData.mode != 3;
}

/* HuSysVWaitGet: main.dol main.c has it (same as MP6) */

/* ---- cameras ---- */

/* MP6's default camera has aspect 1.2 (MP4's 0: no 3D in games that never set the perspective) */
void Mp6CameraCreate(int cameraBit)
{
    s16 i;

    Hu3DCameraCreate(cameraBit);
    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & (1 << i)) {
            Hu3DCamera[i].aspect = 1.2f;
            Hu3DCamera[i].upRot = 0.0f;
        }
    }
}

void Hu3DCameraPosGet(int cameraBit, Vec *pos, Vec *up, Vec *target)
{
    s16 i;

    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & (1 << i)) {
            if (pos != NULL) {
                *pos = Hu3DCamera[i].pos;
            }
            if (up != NULL) {
                *up = Hu3DCamera[i].up;
            }
            if (target != NULL) {
                *target = Hu3DCamera[i].target;
            }
            return;
        }
    }
}

void Hu3DCameraPerspectiveGet(int cameraBit, float *fov, float *nearZ, float *farZ)
{
    s16 i;

    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & (1 << i)) {
            if (fov) {
                *fov = Hu3DCamera[i].fov;
            }
            if (nearZ) {
                *nearZ = Hu3DCamera[i].nnear;
            }
            if (farZ) {
                *farZ = Hu3DCamera[i].ffar;
            }
            return;
        }
    }
}

/* ---- shadows (MP6 keeps one per camera; main.dol hsfman.c Hu3DShadowCam*, the MP7 port's v17z219) ----
 * Twelve games also write the shadow camera (far, position, target, up) straight into MP6's Hu3DShadowBuf every frame,
 * so it exists here with MP6's layout, and Mp6ShadowUpdate hands what changed to MP4 once a frame. MP4 has four
 * shadow cameras; MP6 minigames use no more. */
typedef struct {
    GXColor color; /* 0x00, a = darkness */
    u16 size;      /* 0x04 */
    void *buf;     /* 0x08 */
    float fov;     /* 0x0C */
    float nearZ;   /* 0x10 */
    float farZ;    /* 0x14 */
    HuVecF camPos;    /* 0x18 */
    HuVecF camTarget; /* 0x24 */
    HuVecF camUp;     /* 0x30 */
    Mtx lookAtMtx; /* 0x3C */
    Mtx projMtx;   /* 0x6C */
} MP6SHADOW; /* 0x9C */

#define MP6_SHADOW_CAM_MAX 4

MP6SHADOW Hu3DShadowBuf[HU3D_CAM_MAX];
static MP6SHADOW mp6ShadowPrev[MP6_SHADOW_CAM_MAX];
static u16 mp6ShadowBit;
static u16 mp6ShadowSize;

static void Mp6ShadowSend(s16 no, BOOL all)
{
    MP6SHADOW *shadowP = &Hu3DShadowBuf[no];
    MP6SHADOW *prevP = &mp6ShadowPrev[no];

    if (all || shadowP->fov != prevP->fov || shadowP->nearZ != prevP->nearZ || shadowP->farZ != prevP->farZ) {
        Hu3DShadowCamCreate(shadowP->fov, shadowP->nearZ, shadowP->farZ, 1 << no);
        all = TRUE;
    }
    if (all || memcmp(&shadowP->camPos, &prevP->camPos, 3 * sizeof(HuVecF)) != 0) {
        Hu3DShadowCamPosSet(&shadowP->camPos, &shadowP->camUp, &shadowP->camTarget, 1 << no);
    }
    if (all || shadowP->color.a != prevP->color.a) {
        Hu3DShadowCamTPLvlSet(shadowP->color.a / 255.0f, 1 << no);
    }
    *prevP = *shadowP;
}

void Mp6ShadowUpdate(void)
{
    s16 i;

    for (i = 0; i < MP6_SHADOW_CAM_MAX; i++) {
        if (mp6ShadowBit & (1 << i)) {
            Mp6ShadowSend(i, FALSE);
        }
    }
}

void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s16 cameraBit)
{
    MP6SHADOW *shadowP;
    s16 i;

    mp6ShadowBit = cameraBit; /* MP6: the cameras of the last call have shadows */
    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if ((cameraBit & (1 << i)) == 0) {
            continue;
        }
        shadowP = &Hu3DShadowBuf[i];
        shadowP->size = 192;
        shadowP->fov = fov;
        shadowP->nearZ = nearZ;
        shadowP->farZ = farZ;
        shadowP->camPos.x = shadowP->camPos.y = 300.0f;
        shadowP->camPos.z = 0.0f;
        shadowP->camTarget.x = shadowP->camTarget.y = shadowP->camTarget.z = 0.0f;
        shadowP->camUp.x = -0.70710677f;
        shadowP->camUp.y = 0.70710677f;
        shadowP->camUp.z = 0.0f;
        shadowP->color.r = shadowP->color.g = shadowP->color.b = 0;
        shadowP->color.a = 128;
        if (i < MP6_SHADOW_CAM_MAX) {
            Mp6ShadowSend(i, TRUE);
        }
    }
}

void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit)
{
    s16 i;

    if (pos == NULL || up == NULL || target == NULL) {
        return;
    }
    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & mp6ShadowBit & (1 << i)) {
            Hu3DShadowBuf[i].camPos = *pos;
            Hu3DShadowBuf[i].camTarget = *target;
            Hu3DShadowBuf[i].camUp = *up;
            if (i < MP6_SHADOW_CAM_MAX) {
                Mp6ShadowSend(i, FALSE);
            }
        }
    }
}

void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit)
{
    s16 i;

    if (tpLvl < 0.0f) {
        tpLvl = 0.0f;
    }
    else if (tpLvl > 1.0f) {
        tpLvl = 1.0f;
    }
    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & mp6ShadowBit & (1 << i)) {
            Hu3DShadowBuf[i].color.a = (u8)(tpLvl * 255.0f);
            if (i < MP6_SHADOW_CAM_MAX) {
                Mp6ShadowSend(i, FALSE);
            }
        }
    }
}

/* MP4 draws every shadow black */
void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit)
{
}

void Hu3DShadowColSet(u8 r, u8 g, u8 b)
{
}

/* MP4 has one shadow picture size for all cameras; the buffer is only made again when the size changes */
void Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit)
{
    s16 i;

    for (i = 0; i < HU3D_CAM_MAX; i++) {
        if (cameraBit & mp6ShadowBit & (1 << i)) {
            Hu3DShadowBuf[i].size = size;
        }
    }
    if (size != mp6ShadowSize) {
        mp6ShadowSize = size;
        Hu3DShadowSizeSet(size);
    }
}

static HSFCONSTDATA *Mp6ConstNext(HU3DMODELID modelId, s32 *no)
{
    HSFDATA *hsf;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return NULL;
    }
    hsf = Hu3DData[modelId].hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return NULL;
    }
    while (*no < hsf->objectNum) {
        HSFOBJECT *obj = &hsf->object[(*no)++];

        if (obj->constData) {
            return obj->constData;
        }
    }
    return NULL;
}

void Hu3DModelShadowMapReset(HU3DMODELID modelId)
{
    HSFCONSTDATA *constP;
    s32 no = 0;

    while ((constP = Mp6ConstNext(modelId, &no)) != NULL) {
        constP->attr &= ~HU3D_CONST_SHADOW_MAP;
    }
}

/* MP6 gives the model its own shadow darkness; MP4 has the camera's only */
void Hu3DModelShadowMapTPLvlSet(HU3DMODELID modelId, float tpLvl)
{
    Hu3DModelShadowMapSet(modelId);
}

/* ---- lights ---- */

/* MP6 has one global ambient colour that is multiplied with every model's own (Hu3DModelAmbSet), and a shine mode
 * (m619 and m650, both by day) that doubles the light on every lit surface. MP4 draws with the model's own ambient
 * colour and the lights' colours only, so both are worked into those numbers here: no GX state is touched and nothing
 * is left over, because models and lights end with the game. Doubled values stop at full light, where MP6 can still
 * make a picture brighter than its texture.
 * Mp6LightUpdate runs once a frame, last. A value that is not the one written here was set by the game (or belongs to
 * a new model or light) and becomes the new base. */
static float mp6AmbCol[3] = { 1.0f, 1.0f, 1.0f };
static BOOL mp6ShineF;
typedef struct {
    float base[3];
    float set[3];
} MP6AMB;
static MP6AMB *mp6Amb; /* one per model; made by the first call, most games never call either */
static GXColor mp6LightBase[HU3D_GLIGHT_MAX];
static GXColor mp6LightSet[HU3D_GLIGHT_MAX];

static u8 Mp6ShineCol(u8 col)
{
    return (mp6ShineF && col > 127) ? 255 : (mp6ShineF ? col * 2 : col);
}

void Mp6LightUpdate(void)
{
    HU3DMODEL *modelP;
    HU3DLIGHT *lightP;
    MP6AMB *ambP;
    float *amb[3];
    float value;
    s32 i, j;

    if (mp6Amb == NULL) {
        return;
    }
    for (i = 0, modelP = Hu3DData, ambP = mp6Amb; i < HU3D_MODEL_MAX; i++, modelP++, ambP++) {
        if (modelP->hsf == NULL || (modelP->attr & HU3D_ATTR_HOOKFUNC)) {
            ambP->set[0] = ambP->set[1] = ambP->set[2] = -1.0f; /* free: whatever comes next is new */
            continue;
        }
        amb[0] = &modelP->ambR;
        amb[1] = &modelP->ambG;
        amb[2] = &modelP->ambB;
        for (j = 0; j < 3; j++) {
            if (*amb[j] != ambP->set[j]) {
                ambP->base[j] = *amb[j];
            }
            value = ambP->base[j] * mp6AmbCol[j] * (mp6ShineF ? 2.0f : 1.0f);
            if (value > 1.0f) {
                value = 1.0f; /* hsfdraw.c turns color x value into a byte */
            }
            *amb[j] = ambP->set[j] = value;
        }
    }
    for (i = 0, lightP = Hu3DGlobalLight; i < HU3D_GLIGHT_MAX; i++, lightP++) {
        if (lightP->type == -1) {
            mp6LightSet[i].a = 0;
            continue;
        }
        if (mp6LightSet[i].a == 0 || lightP->color.r != mp6LightSet[i].r || lightP->color.g != mp6LightSet[i].g
            || lightP->color.b != mp6LightSet[i].b) {
            mp6LightBase[i] = lightP->color;
        }
        lightP->color.r = mp6LightSet[i].r = Mp6ShineCol(mp6LightBase[i].r);
        lightP->color.g = mp6LightSet[i].g = Mp6ShineCol(mp6LightBase[i].g);
        lightP->color.b = mp6LightSet[i].b = Mp6ShineCol(mp6LightBase[i].b);
        mp6LightSet[i].a = 1; /* in use */
    }
}

static void Mp6LightUse(void)
{
    s32 i;

    if (mp6Amb == NULL) {
        mp6Amb = HuMemDirectMallocNum(HEAP_HEAP, HU3D_MODEL_MAX * sizeof(MP6AMB), HU_MEMNUM_OVL);
        if (mp6Amb == NULL) {
            return; /* the game keeps MP4's light */
        }
        for (i = 0; i < HU3D_MODEL_MAX; i++) {
            mp6Amb[i].set[0] = mp6Amb[i].set[1] = mp6Amb[i].set[2] = -1.0f;
        }
    }
}

void Hu3DAmbColorSet(float r, float g, float b)
{
    Mp6LightUse();
    mp6AmbCol[0] = r;
    mp6AmbCol[1] = g;
    mp6AmbCol[2] = b;
}

void Hu3DShineSet(BOOL shineF)
{
    Mp6LightUse();
    mp6ShineF = shineF;
}

/* MP6 (light, spot function, cutoff); MP4 (light, cutoff, spot function) */
void Mp6GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff)
{
    Hu3DGLightSpotSet(lightId, cutoff, spotFn);
}

void Mp6LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff)
{
    Hu3DLLightSpotSet(modelId, lightId, cutoff, spotFn);
}

/* MP6 and MP4 HU3DLIGHT have the same layout (0x44) */
s16 Hu3DGLightParamGet(HU3DLIGHTID lightId, Vec *pos, Vec *dir, GXColor *color)
{
    HU3DLIGHT *lightP;

    if (lightId < 0 || lightId >= 8) {
        return -1;
    }
    lightP = &Hu3DGlobalLight[lightId];
    if (pos != NULL) {
        *pos = lightP->pos;
    }
    if (dir != NULL) {
        *dir = lightP->dir;
    }
    if (color != NULL) {
        *color = lightP->color;
    }
    return lightP->type;
}

/* the global light made from the model's HSF light object objName (MP7 port's copy) */
HU3DLIGHTID Hu3DModelLightIdGet(HU3DMODELID modelId, const char *objName)
{
    HU3DMODEL *modelP;
    HSFDATA *hsf;
    HSFOBJECT *objP;
    char name[0x100];
    s16 i, lightNo;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || objName == NULL) {
        return -1;
    }
    modelP = &Hu3DData[modelId];
    hsf = modelP->hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return -1;
    }
    objP = hsf->object;
    strcpy(name, MakeObjectName((char *)objName));
    for (i = lightNo = 0; i < hsf->objectNum; i++, objP++) {
        if (objP->type != 8) {
            continue;
        }
        if (objP->name != NULL && strcmp(name, objP->name) == 0) {
            if (lightNo < 8) {
                return modelP->lightId[lightNo];
            }
            return -1;
        }
        lightNo++;
    }
    OSReport("Hu3DModelLightIdGet: no light %s\n", objName);
    return -1;
}

/* ---- motions ---- */

void Hu3DMotionAttrSet(HU3DMOTID motId, u16 attr)
{
    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    Hu3DMotion[motId].attr |= attr;
}

void Hu3DMotionAttrReset(HU3DMOTID motId, u16 attr)
{
    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    Hu3DMotion[motId].attr &= ~attr;
}

void Hu3DMotionClusterSpeedSet(HU3DMODELID modelId, s16 clusterNo, float speed)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || clusterNo < 0 || clusterNo >= HU3D_CLUSTER_MAX) {
        return;
    }
    Hu3DData[modelId].clusterSpeed[clusterNo] = speed;
}

void Hu3DMotionClusterTimeSet(HU3DMODELID modelId, s16 clusterNo, float time)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || clusterNo < 0 || clusterNo >= HU3D_CLUSTER_MAX) {
        return;
    }
    Hu3DData[modelId].clusterTime[clusterNo] = time;
}

float Hu3DMotionOverlayMaxTimeGet(HU3DMODELID modelId)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return 0.0f;
    }
    return Hu3DMotionMotionMaxTimeGet(Hu3DData[modelId].motIdOvl);
}

void Hu3DMotionShiftTimeSet(HU3DMODELID modelId, float time)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    Hu3DData[modelId].motShiftWork.time = time;
}

#define MP6_SUBMOT_SCALE 10000000.0f

void Hu3DSubMotionSet(HU3DMODELID modelId, HU3DMOTID motId, float time)
{
    HU3DMODEL *m;
    float w;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    w = time;
    if (w < 0.0f) {
        w = 0.0f;
    }
    else if (w > 0.999f) {
        w = 0.999f;
    }
    m = &Hu3DData[modelId];
    m->motIdShift = motId;
    m->motShiftWork.time = 0.0f;
    m->motShiftWork.speed = 1.0f;
    m->motShiftWork.start = 0.0f;
    m->motShiftWork.end = Hu3DMotionShiftMaxTimeGet(modelId);
    m->motOvlWork.end = MP6_SUBMOT_SCALE;
    m->motOvlWork.start = w * MP6_SUBMOT_SCALE;
}

void Hu3DSubMotionReset(HU3DMODELID modelId)
{
    HU3DMODEL *m;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    m = &Hu3DData[modelId];
    m->motIdShift = -1;
    m->motAttr &= ~(HU3D_MOTATTR_SHIFT_LOOP | HU3D_MOTATTR_SHIFT_PAUSE | HU3D_MOTATTR_SHIFT_REV);
}

void Hu3DSubMotionTimeSet(HU3DMODELID modelId, float time)
{
    HU3DMODEL *m;
    float w;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    m = &Hu3DData[modelId];
    if (m->motIdShift == -1) {
        return;
    }
    w = time;
    if (w < 0.0f) {
        w = 0.0f;
    }
    else if (w > 0.999f) {
        w = 0.999f;
    }
    m->motOvlWork.end = MP6_SUBMOT_SCALE;
    m->motOvlWork.start = w * MP6_SUBMOT_SCALE;
}

/* ---- timing hooks (MP6 hsfmotion.c): MP6 calls the model's hook in every frame its motion holds the lock channel of
   the object with "NOW" in its name at 1. MP4's Hu3DMotionExec has no such call, so the same track is read here once
   a frame. lagF is FALSE while the mark goes on from the frame before. ---- */
#define MP6_CHANNEL_LOCK 0x18
#define MP6_TIMING_MAX 32

typedef struct {
    HU3DMODELID modelId;
    HSFDATA *hsf;
    s16 objNo;
    u32 lastTime;
    void (*hook)(HU3DMODELID, HU3DMOTID, BOOL);
} MP6TIMING;

static MP6TIMING mp6Timing[MP6_TIMING_MAX];

void Hu3DMotionTimingHookReset(HU3DMODELID modelId)
{
    s32 i;

    for (i = 0; i < MP6_TIMING_MAX; i++) {
        if (mp6Timing[i].hook != NULL && mp6Timing[i].modelId == modelId) {
            mp6Timing[i].hook = NULL;
        }
    }
}

static BOOL Mp6NowCheck(char *name)
{
    for (; *name; name++) {
        if (name[0] == 'N' && name[1] == 'O' && name[2] == 'W') {
            return TRUE;
        }
    }
    return FALSE;
}

void Hu3DMotionTimingHookSet(HU3DMODELID modelId, void (*timingHook)(HU3DMODELID, HU3DMOTID, BOOL))
{
    HSFDATA *hsf;
    MP6TIMING *work;
    s32 i, no;

    Hu3DMotionTimingHookReset(modelId);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || timingHook == NULL || (hsf = Hu3DData[modelId].hsf) == NULL) {
        return;
    }
    for (no = 0; no < hsf->objectNum; no++) {
        if (hsf->object[no].name != NULL && Mp6NowCheck(hsf->object[no].name)) {
            break;
        }
    }
    if (no == hsf->objectNum) {
        return; /* no such object: MP6 would never call it either */
    }
    for (i = 0; i < MP6_TIMING_MAX; i++) {
        work = &mp6Timing[i];
        if (work->hook == NULL || Hu3DData[work->modelId].hsf != work->hsf) {
            work->modelId = modelId;
            work->hsf = hsf;
            work->objNo = no;
            work->lastTime = 0;
            work->hook = timingHook;
            return;
        }
    }
    OSReport("mp6: more than %d timing hooks\n", MP6_TIMING_MAX);
}

static BOOL Mp6TimingTrackCheck(HU3DMOTID motId, s16 objNo, float time)
{
    HSFMOTION *motP;
    HSFTRACK *trackP;
    s32 i;

    if (motId < 0 || motId >= HU3D_MOTION_MAX || Hu3DMotion[motId].hsf == NULL
        || (motP = Hu3DMotion[motId].hsf->motion) == NULL) {
        return FALSE;
    }
    for (i = 0, trackP = motP->track; i < motP->numTracks; i++, trackP++) {
        if (trackP->type == 2 && trackP->channel == MP6_CHANNEL_LOCK && trackP->target == objNo) {
            return GetCurve(trackP, time) == 1.0f;
        }
    }
    return FALSE;
}

void Mp6TimingHookExec(void)
{
    MP6TIMING *work;
    HU3DMODEL *modelP;
    HU3DMOTID motId;
    s32 i;

    if (Hu3DPauseF) {
        return;
    }
    for (i = 0, work = mp6Timing; i < MP6_TIMING_MAX; i++, work++) {
        if (work->hook == NULL) {
            continue;
        }
        modelP = &Hu3DData[work->modelId];
        if (modelP->hsf != work->hsf) {
            work->hook = NULL; /* the model is gone */
            continue;
        }
        if ((modelP->attr & HU3D_ATTR_MOTION_OFF) != 0) {
            continue;
        }
        if (Mp6TimingTrackCheck(modelP->motId, work->objNo, modelP->motWork.time)) {
            motId = modelP->motId;
        }
        else if (Mp6TimingTrackCheck(modelP->motIdShift, work->objNo, modelP->motShiftWork.time)) {
            motId = modelP->motIdShift;
        }
        else {
            continue;
        }
        work->hook(work->modelId, motId, GlobalCounter - work->lastTime != 1);
        work->lastTime = GlobalCounter;
    }
}

/* MP6's (MP7's) Hu3DMotionKill keeps a motion any model still uses as main, overlay, shift, shape or cluster motion;
   MP4's only checks the main motion (the MP7 port's v17z192 Picture This crash) */
void Mp6MotionKill(HU3DMOTID motId)
{
    HU3DMOTION *motion;
    HU3DMODEL *model;
    s16 i, j;

    if (motId < 0 || motId >= HU3D_MOTION_MAX) {
        return;
    }
    motion = &Hu3DMotion[motId];
    if (motion->hsf == NULL) {
        return;
    }
    model = Hu3DData;
    for (i = 0; i < HU3D_MODEL_MAX; i++, model++) {
        if (model->hsf == NULL || motion->modelId == i) {
            continue;
        }
        if (model->motId == motId || model->motIdOvl == motId || model->motIdShift == motId || model->motIdShape == motId) {
            return;
        }
        for (j = 0; j < HU3D_CLUSTER_MAX; j++) {
            if (model->motIdCluster[j] == motId) {
                return;
            }
        }
    }
    if (motion->modelId == -1) {
        HuMemDirectFree(motion->hsf);
    }
    else if (motion->modelId >= 0 && motion->modelId < HU3D_MODEL_MAX) {
        Hu3DData[motion->modelId].motIdSrc = -1;
    }
    motion->hsf = NULL;
}

/* MP6 Hu3DMotionSet with motion -1 stops the model's motions; MP4 would read Hu3DMotion[-1] */
void Mp6MotionSet(HU3DMODELID modelId, HU3DMOTID motId)
{
    HU3DMODEL *model;
    s16 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    if (motId != -1) {
        Hu3DMotionSet(modelId, motId);
        return;
    }
    model = &Hu3DData[modelId];
    if (model->motId == model->motIdSrc) {
        return;
    }
    model->motWork.speed = 1.0f;
    for (i = 0; i < HU3D_CLUSTER_MAX; i++) {
        model->motIdCluster[i] = -1;
    }
    model->motIdOvl = -1;
    model->motIdShift = -1;
    model->motIdShape = -1;
    model->motWork.time = 0.0f;
    model->motId = -1;
}

/* MP6 Hu3DMotionEndCheck: the motion's END FRAME (motWork.end, or start when reversed), not its full length; MP6
   games play part of a motion (Hu3DMotionStartEndSet) and wait for it (the MP7 port's v17z228) */
s32 Mp6MotionEndCheck(HU3DMODELID modelId)
{
    HU3DMODEL *modelP;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return 1;
    }
    modelP = &Hu3DData[modelId];
    if (modelP->hsf == NULL) {
        return 1;
    }
    if (modelP->motId == HU3D_MOTID_NONE) {
        return Hu3DMotionEndCheck(modelId);
    }
    if (!(modelP->motAttr & HU3D_MOTATTR_REV)) {
        return modelP->motWork.end <= modelP->motWork.time + 0.0001f;
    }
    return modelP->motWork.time <= modelP->motWork.start + 0.0001f;
}

/* ---- depth clear before a layer (MP6 hsfman.c Hu3DZClearLayerSet; main.dol has Hu3DZClear) ---- */
void Hu3DZClearLayerSet(s16 layerNo)
{
    Hu3DLayerHookSet(layerNo, (void (*)(s16))Hu3DZClear);
}

/* ---- models (MP6 hsfman.c / hsfanim.c / hsfdraw.c) ---- */

void Hu3DModelPosGet(HU3DMODELID modelId, HuVecF *pos)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || pos == NULL) {
        return;
    }
    *pos = Hu3DData[modelId].pos;
}

void Hu3DModelRotGet(HU3DMODELID modelId, HuVecF *rot)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || rot == NULL) {
        return;
    }
    *rot = Hu3DData[modelId].rot;
}

void Hu3DModelScaleGet(HU3DMODELID modelId, HuVecF *scale)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || scale == NULL) {
        return;
    }
    *scale = Hu3DData[modelId].scale;
}

void Hu3DModelMtxGet(HU3DMODELID modelId, Mtx *mtx)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || mtx == NULL) {
        return;
    }
    MTXCopy(Hu3DData[modelId].mtx, *mtx);
}

void Hu3DModelMtxSet(HU3DMODELID modelId, Mtx *mtx)
{
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || mtx == NULL) {
        return;
    }
    MTXCopy(*mtx, Hu3DData[modelId].mtx);
}

/* MP6 can switch single global lights off per model (the model's light mask); MP4 lights every model with all */
u8 Hu3DModelLightBitReset(HU3DMODELID modelId, HU3DLIGHTID lightId)
{
    return 0;
}

/* a model that kills itself when its motion is over */
static void Mp6ModelDieProc(void)
{
    HU3DMODELID modelId = (HU3DMODELID)(uintptr_t)HuPrcCurrentGet()->user_data;
    HSFDATA *hsf = Hu3DData[modelId].hsf;

    /* Wait one frame so the caller can finish setting up the model/motion before end checks run */
    HuPrcVSleep();
    while (Hu3DData[modelId].hsf == hsf) {
        if (Mp6MotionEndCheck(modelId)) {
            Hu3DModelKill(modelId);
            break;
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

static HU3DMODELID Mp6ModelDie(HU3DMODELID modelId)
{
    HUPROCESS *process;

    if (modelId >= 0 && modelId < HU3D_MODEL_MAX && Hu3DData[modelId].hsf != NULL) {
        process = HuPrcChildCreate(Mp6ModelDieProc, 100, 0x1000, 0, omwatchproc);
        if (process != NULL) {
            process->user_data = (void *)(uintptr_t)modelId;
        }
    }
    return modelId;
}

HU3DMODELID Hu3DModelDieCreate(void *data)
{
    return Mp6ModelDie(Hu3DModelCreate(data));
}

HU3DMODELID Hu3DModelLinkDieCreate(HU3DMODELID linkMdlId)
{
    return Mp6ModelDie(Hu3DModelLink(linkMdlId));
}

/* one object of a model, drawn with the caller's matrix */
void Hu3DModelObjPtrDraw(HU3DMODELID modelId, HSFOBJECT *objPtr, Mtx mtx)
{
    if (objPtr == NULL || objPtr->name == NULL) {
        return;
    }
    Hu3DModelObjDraw(modelId, objPtr->name, mtx);
}

/* MP6 asks the hook for the named object's matrix; MP4's objects have no such field. Only m608 uses it, and its two hooks
   build the same matrix as the normal way (parent x move x turn x size), so nothing is missing without them */
void Hu3DObjHookSet(HU3DMODELID modelId, char *objName, void *hook)
{
}

/* ---- layers, screen copies, textures ---- */

void Hu3DLayerHookReset(s16 layerNo)
{
    Hu3DCameraLayerHookReset(-1, layerNo); /* all cameras */
    if (layerNo >= 0 && layerNo < 16) {
        Hu3DLayerHookSet(layerNo, NULL);
    }
}

void Hu3DFbCopyExec(s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf)
{
    if (buf == NULL || w <= 0 || h <= 0) {
        return;
    }
    GXSetTexCopySrc(x, y, w, h);
    if (mipmapF) {
        GXSetTexCopyDst(w / 2, h / 2, texFmt, mipmapF);
    }
    else {
        GXSetTexCopyDst(w, h, texFmt, mipmapF);
    }
    GXCopyTex(buf, GX_FALSE);
}

typedef struct {
    s16 x, y, w, h;
    GXTexFmt texFmt;
    s16 mipmapF;
    void *buf;
} MP6FBCOPY;

static MP6FBCOPY mp6FbCopy[16];

static void Mp6FbCopyHook(s16 layerNo)
{
    MP6FBCOPY *copyP = &mp6FbCopy[layerNo & 15];

    Hu3DFbCopyExec(copyP->x, copyP->y, copyP->w, copyP->h, copyP->texFmt, copyP->mipmapF, copyP->buf);
}

void Hu3DFbCopyLayerSet(s16 layerNo, s16 x, s16 y, s16 w, s16 h, GXTexFmt texFmt, s16 mipmapF, void *buf)
{
    MP6FBCOPY *copyP;

    if (layerNo < 0 || layerNo >= 16) {
        return;
    }
    copyP = &mp6FbCopy[layerNo];
    copyP->x = x;
    copyP->y = y;
    copyP->w = w;
    copyP->h = h;
    copyP->texFmt = texFmt;
    copyP->mipmapF = mipmapF;
    copyP->buf = buf;
    Hu3DLayerHookSet(layerNo, Mp6FbCopyHook);
}

void Hu3DTexLoad(void *buf, s16 w, s16 h, u32 format, GXTexWrapMode wrapS, GXTexWrapMode wrapT, BOOL filterF, GXTexMapID texMapId)
{
    GXTexObj texObj;

    GXInitTexObj(&texObj, buf, w, h, format, wrapS, wrapT, GX_FALSE);
    GXInitTexObjLOD(&texObj, filterF ? GX_LINEAR : GX_NEAR, filterF ? GX_LINEAR : GX_NEAR, 0, 0, 0, GX_FALSE, GX_FALSE,
        GX_ANISO_1);
    GXLoadTexObj(&texObj, texMapId);
}

/* ---- pads: MP6 also keeps the sticks and triggers as floats (MP6 pad.c) ---- */
float HuPadStkXf[4];
float HuPadStkYf[4];
float HuPadSubStkXf[4];
float HuPadSubStkYf[4];
float HuPadTrigLf[4];
float HuPadTrigRf[4];
u8 HuPadDStkDown[4];
u16 HuPadBtnMask = PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT;
static u8 mp6DStkPrev[4];

void Mp6PadUpdate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        HuPadStkXf[i] = HuPadStkX[i] / 56.0f;
        HuPadStkYf[i] = HuPadStkY[i] / 56.0f;
        HuPadSubStkXf[i] = HuPadSubStkX[i] / 44.0f;
        HuPadSubStkYf[i] = HuPadSubStkY[i] / 44.0f;
        HuPadTrigLf[i] = HuPadTrigL[i] / 150.0f;
        HuPadTrigRf[i] = HuPadTrigR[i] / 150.0f;
        HuPadDStkDown[i] = HuPadDStk[i] & (HuPadDStk[i] ^ mp6DStkPrev[i]);
        mp6DStkPrev[i] = HuPadDStk[i];
    }
}

static u16 Mp6StkDir(float stkX, float stkY)
{
    u16 btn = 0;

    if (stkY > 0.3f) {
        btn = PAD_BUTTON_UP;
    }
    else if (stkY < -0.3f) {
        btn = PAD_BUTTON_DOWN;
    }
    if (stkX > 0.4f) {
        btn |= PAD_BUTTON_RIGHT;
    }
    else if (stkX < -0.4f) {
        btn |= PAD_BUTTON_LEFT;
    }
    return btn;
}

u16 HuPadStkDirGet(s16 padNo)
{
    if (padNo < 0 || padNo >= 4) {
        return 0;
    }
    return Mp6StkDir(HuPadStkX[padNo] / 56.0f, HuPadStkY[padNo] / 56.0f);
}

u16 HuPadSubStkDirGet(s16 padNo)
{
    if (padNo < 0 || padNo >= 4) {
        return 0;
    }
    return Mp6StkDir(HuPadSubStkX[padNo] / 44.0f, HuPadSubStkY[padNo] / 44.0f);
}

/* ---- windows (MP6 window.c HuWinEx*) ----
 * MP6 speakers are MP6's guide faces: MP4 has no such portraits, so the window opens without one. m677 looks into
 * MP6's window records (sprite group, frame sprites, frame art) while it swings a window open itself: Mp6WinData has
 * those fields at MP6's offsets (mp6recomp.h gives translated code this array for winData). */
#define MP6_WIN_MAX 32

typedef struct {
    u8 stat;           /* 0x000 */
    u8 unk01[3];
    s16 grpId;         /* 0x004 */
    s16 sprId[31];     /* 0x006 */
    u8 unk44[0x10];
    ANIMDATA *animFrame[2]; /* 0x054 */
    u8 unk5C[0x200 - 0x5C];
} MP6WINDATA; /* 0x200 */

MP6WINDATA Mp6WinData[MP6_WIN_MAX];

static void Mp6WinDataCopy(s16 winId)
{
    MP6WINDATA *dstP = &Mp6WinData[winId];
    WindowData *srcP = &winData[winId];
    s32 i;

    dstP->stat = srcP->stat;
    dstP->grpId = srcP->group;
    /* MP6: 0 and 1 the two frame layers, 2 the text, 3 and up extras; MP4: 0 the frame, 1 the text, 2 and up extras */
    dstP->sprId[0] = srcP->sprite_id[0];
    dstP->sprId[1] = -1;
    for (i = 2; i < 31; i++) {
        dstP->sprId[i] = srcP->sprite_id[i - 1];
    }
    dstP->animFrame[0] = srcP->frame;
    dstP->animFrame[1] = NULL; /* MP6's second frame layer: MP4 windows have one */
}

void Mp6WinDataUpdate(void)
{
    s16 i;

    for (i = 0; i < MP6_WIN_MAX; i++) {
        Mp6WinDataCopy(i);
    }
}

static BOOL Mp6WinLive(HUWINID winId)
{
    s16 grpId;

    if (winId < 0 || winId >= MP6_WIN_MAX) {
        return FALSE;
    }
    grpId = winData[winId].group;
    return grpId >= 0 && grpId < HUSPR_GRP_MAX && HuSprGrpData[grpId].members != NULL;
}

HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame)
{
    HUWINID winId;

    HuWinInit(0);
    if (speakerNo >= 0 && h < 84) {
        h = 84;
    }
    winId = HuWinExCreateStyled(x, y, w, h, -1, frame);
    if (winId >= 0 && winId < MP6_WIN_MAX) {
        Mp6WinDataCopy(winId);
    }
    return winId;
}

void HuWinExOpen(HUWINID winId)
{
    if (Mp6WinLive(winId)) {
        HuWinExAnimIn(winId);
    }
}

void HuWinExClose(HUWINID winId)
{
    if (Mp6WinLive(winId)) {
        HuWinExAnimOut(winId);
    }
}

void HuWinExKill(HUWINID winId)
{
    if (Mp6WinLive(winId)) {
        HuWinKill(winId);
    }
}

/* MP6 can turn a sprite in depth (a window tipping open). MP4 sprites are flat: a turn about the X axis looks the same
   as squeezing the height by its cosine */
void HuSpr3DRotSet(s16 sprId, float x, float y, float z)
{
    HUSPRITE *spP;

    if (sprId < 0 || sprId >= HUSPR_MAX) {
        return;
    }
    spP = &HuSprData[sprId];
    spP->scale.y = HuCos(x);
    spP->dirty |= 2; /* SPRITE_DIRTY_XFORM */
}

/* MP4 kills winProc in HuWinAllKill() between overlays; ensure the window system is up (HuWinInit is idempotent). */
void Mp6WinInit(s32 messDataNo)
{
    (void)messDataNo;
    HuWinInit(0);
}

/* ---- memory: MP6's library keeps these two buffers for the whole program; here they belong to the game ---- */
void *Mp6MemDirectMalloc(HeapID heap, s32 size)
{
    return HuMemDirectMallocNum(heap, size, HU_MEMNUM_OVL);
}

/* MP6 keeps its message and digit art in ARAM; here it is read from the disc when used (lib/mp6gw.c) */
s32 Mp6ArNone(u32 dir)
{
    return 0;
}

/* ---- MP6 water (Hu3DWater*, MP6 hsfanim.c = MP5's code): Trap Ease Artist ---- */
static u8 ATTRIBUTE_ALIGN(32) mp6WaterData[0x684];

#define MPWATER_DATA mp6WaterData
#define MPWATER_NAME "mp6"
#define MPWATER_READ(num) Mp6DataSelHeapReadNum((num), HU_MEMNUM_OVL, HEAP_MODEL)
#define MPWATER_BUMP (MP6DATA_effect + 10)
#define MPWATER_SKY (MP6DATA_effect + 11)
#define MPWATER_SURFACE (MP6DATA_effect + 12)
#define MPWATER_WAVE (MP6DATA_effect + 13)
#include "mp5/mpwater_body.h"

/* ---- Dolphin SDK pieces MP4's main.dol lacks or dead-strips ---- */

void PSMTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z)
{
    if (src != dst) {
        MTXCopy(src, dst);
    }
    dst[0][3] += x;
    dst[1][3] += y;
    dst[2][3] += z;
}

void PSMTXScaleApply(const Mtx src, Mtx dst, f32 xS, f32 yS, f32 zS)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        dst[0][i] = src[0][i] * xS;
        dst[1][i] = src[1][i] * yS;
        dst[2][i] = src[2][i] * zS;
    }
}

void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, const GXVtxAttrFmtList *list)
{
    if (list == NULL) {
        return;
    }
    for (; list->attr != GX_VA_NULL; list++) {
        GXSetVtxAttrFmt(vtxfmt, list->attr, list->cnt, list->type, list->frac);
    }
}

void GXSetVtxDescv(GXVtxDescList *list)
{
    if (list == NULL) {
        return;
    }
    for (; list->attr != GX_VA_NULL; list++) {
        GXSetVtxDesc(list->attr, list->type);
    }
}

/* sqrt / fabs as real functions for translated code (MP4's math.h has them inline only) */
f64 Mp6Sqrt(f64 x)
{
    return sqrt(x);
}

f64 Mp6Fabs(f64 x)
{
    return fabs(x);
}

/* OSSemaphore = { s32 count; OSThreadQueue queue; } */
#ifndef TARGET_PC
typedef struct {
    s32 count;
    OSThreadQueue queue;
} MP6SEMAPHORE;

void OSInitSemaphore(MP6SEMAPHORE *sem, s32 count)
{
    BOOL enabled = OSDisableInterrupts();

    OSInitThreadQueue(&sem->queue);
    sem->count = count;
    OSRestoreInterrupts(enabled);
}

s32 OSWaitSemaphore(MP6SEMAPHORE *sem)
{
    BOOL enabled = OSDisableInterrupts();
    s32 count;

    while ((count = sem->count) <= 0) {
        OSSleepThread(&sem->queue);
    }
    sem->count--;
    OSRestoreInterrupts(enabled);
    return count;
}

s32 OSSignalSemaphore(MP6SEMAPHORE *sem)
{
    BOOL enabled = OSDisableInterrupts();
    s32 count = sem->count;

    sem->count = count + 1;
    OSWakeupThread(&sem->queue);
    OSRestoreInterrupts(enabled);
    return count;
}

OSPriority OSGetThreadPriority(OSThread *thread)
{
    return thread->priority;
}

BOOL OSIsThreadTerminated(OSThread *thread)
{
    return (thread->state == OS_THREAD_STATE_MORIBUND || thread->state == 0) ? TRUE : FALSE;
}

/* number of threads on the OS active list (OS globals: active queue head at 0x800000DC) */
long OSCheckActiveThreads(void)
{
    OSThread *thread;
    long num = 0;
    BOOL enabled = OSDisableInterrupts();

    for (thread = *(OSThread **)0x800000DC; thread != NULL && num < 64; thread = thread->linkActive.next) {
        num++;
    }
    OSRestoreInterrupts(enabled);
    return num;
}
#endif

/* C++ array helpers (MSL), for MP6's C++ minigame framework */
typedef void *(*MP6CTOR)(void *, s16);

void __construct_array(void *block, MP6CTOR ctor, MP6CTOR dtor, u32 size, u32 n)
{
    u8 *p = block;
    u32 i;

    if (ctor) {
        for (i = 0; i < n; i++, p += size) {
            ctor(p, 1);
        }
    }
}

void __destroy_arr(void *block, MP6CTOR dtor, u32 size, u32 n)
{
    u8 *p;

    if (block == NULL || dtor == NULL) {
        return;
    }
    p = (u8 *)block + size * n;
    while (n-- > 0) {
        p -= size;
        dtor(p, -1);
    }
}

static void Mp6DrawVtxSet(void)
{
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
}

/* Dolphin SDK GXDrawCylinder (MP4's SDK has no GXDraw.c): unit cylinder along z, radius 1. */
void GXDrawCylinder(u8 numEdges)
{
    s32 i;
    f32 x[100], y[100];
    f32 angle;

    if (numEdges == 0) {
        return;
    }
    if (numEdges > 98) {
        numEdges = 98;
    }
    for (i = 0; i <= numEdges; i++) {
        angle = i * 2.0f * 3.1415927f / numEdges;
        x[i] = cosf(angle);
        y[i] = sinf(angle);
    }
    Mp6DrawVtxSet();
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT3, (numEdges + 1) * 2);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], y[i], -1.0f);
        GXNormal3f32(x[i], y[i], 0.0f);
        GXPosition3f32(x[i], y[i], 1.0f);
        GXNormal3f32(x[i], y[i], 0.0f);
    }
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT3, numEdges + 2);
    GXPosition3f32(0.0f, 0.0f, 1.0f);
    GXNormal3f32(0.0f, 0.0f, 1.0f);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], -y[i], 1.0f);
        GXNormal3f32(0.0f, 0.0f, 1.0f);
    }
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT3, numEdges + 2);
    GXPosition3f32(0.0f, 0.0f, -1.0f);
    GXNormal3f32(0.0f, 0.0f, -1.0f);
    for (i = 0; i <= numEdges; i++) {
        GXPosition3f32(x[i], y[i], -1.0f);
        GXNormal3f32(0.0f, 0.0f, -1.0f);
    }
}

/* Dolphin SDK GXDrawSphere: unit sphere, numMajor rings of numMinor steps. */
void GXDrawSphere(u8 numMajor, u8 numMinor)
{
    s32 i, j;
    f32 majorStep;
    f32 minorStep;
    f32 a, b, r0, r1, z0, z1, c, x, y;

    if (numMajor == 0 || numMinor == 0) {
        return;
    }
    majorStep = 3.1415927f / numMajor;
    minorStep = 2.0f * 3.1415927f / numMinor;

    Mp6DrawVtxSet();
    for (i = 0; i < numMajor; i++) {
        a = i * majorStep;
        b = a + majorStep;
        r0 = sinf(a);
        r1 = sinf(b);
        z0 = cosf(a);
        z1 = cosf(b);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT3, (numMinor + 1) * 2);
        for (j = 0; j <= numMinor; j++) {
            c = j * minorStep;
            x = cosf(c);
            y = sinf(c);
            GXPosition3f32(x * r1, y * r1, z1);
            GXNormal3f32(x * r1, y * r1, z1);
            GXPosition3f32(x * r0, y * r0, z0);
            GXNormal3f32(x * r0, y * r0, z0);
        }
    }
}

/* the SDK's array multiply with the matrix's rotation and scale only */
void PSMTXMultVecArraySR(const Mtx mtx, const Vec *src, Vec *dst, u32 count)
{
    Vec v;

    if (mtx == NULL || src == NULL || dst == NULL) {
        return;
    }
    for (; count != 0; count--, src++, dst++) {
        v.x = mtx[0][0] * src->x + mtx[0][1] * src->y + mtx[0][2] * src->z;
        v.y = mtx[1][0] * src->x + mtx[1][1] * src->y + mtx[1][2] * src->z;
        v.z = mtx[2][0] * src->x + mtx[2][1] * src->y + mtx[2][2] * src->z;
        *dst = v;
    }
}

/* MSL assert parts of MP6's C++ helpers: say it on the console and go on */
#ifndef TARGET_PC
int fprintf(void *file, const char *fmt, ...)
{
    return 0;
}
#endif

void __msl_assertion_failed(const char *cond, const char *file, const char *func, int line)
{
    OSReport("mp6 assertion (%s) failed in %s, file %s, line %d\n", cond, func ? func : "?", file, line);
}

/* ---- Mp6GameStart: nothing of the game before is left ---- */
void Mp6EngineReset(void)
{
    s32 i;

    Mp6CameraViewInit();
    mp6WipePrevMode = 0;
    mp6ShadowBit = 0;
    mp6ShadowSize = 0;
    for (i = 0; i < MP6_TIMING_MAX; i++) {
        mp6Timing[i].hook = NULL;
    }
    for (i = 0; i < 4; i++) {
        mp6DStkPrev[i] = HuPadDStk[i];
    }
    HuPadBtnMask = PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT;
    Mp6PadUpdate();
    Mp6WinDataUpdate();
}

/* ---- frand.c ---- */
/* MP6 games step their own random seeds with this; MP4's copy is a static inline of frand.c. */
u32 frandom(u32 seed)
{
    s32 k, m;

    if (seed == 0) {
        seed = OSGetTime();
        seed ^= 0xD826BC89;
    }
    k = seed / (u32)0x1F31D;
    m = seed - (k * 0x1F31D);
    seed = k * 0xB14;
    seed = seed - m * 0x41A7;
    return seed;
}

/* ---- sprman.c ---- */
void HuSprGrpAttrSet(HUSPRGRPID gid, u32 attr)
{
    HUSPRGRP *grp;
    s16 i;

    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    grp = &HuSprGrpData[gid];
    if (grp->members == NULL) {
        return;
    }
    for (i = 0; i < grp->capacity; i++) {
        if (grp->members[i] != -1) {
            HuSprAttrSet(gid, i, attr);
        }
    }
}

void HuSprGrpAttrReset(HUSPRGRPID gid, u32 attr)
{
    HUSPRGRP *grp;
    s16 i;

    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    grp = &HuSprGrpData[gid];
    if (grp->members == NULL) {
        return;
    }
    for (i = 0; i < grp->capacity; i++) {
        if (grp->members[i] != -1) {
            HuSprAttrReset(gid, i, attr);
        }
    }
}
