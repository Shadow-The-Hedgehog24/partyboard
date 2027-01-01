/* Mario Party 5 minigame port: MP5 main.dol engine functions MP4 lacks, or has with another meaning, written on
 * MP4's engine inside each MP5 REL (include/mp5/mp5engine.h). Names, arguments and behaviour follow the MP5 decomp
 * (mariopartyrd/marioparty5 src/game/*.c); several bodies are the MP7 port's (src/REL/mp7/lib), MP7's engine being
 * MP5's. No main.dol change. */
#define MP5_NO_REDIRECT /* this file calls MP4's own functions */
#include "mp5/mp5compat.h"
#include "game/hsfman.h"
#include "game/hsfload.h"
#include "game/hu3dmp7.h"

/* main.dol hsfman.c (v17z219); game/hu3d.h, which MP5 headers include, lacks them */
void Hu3DShadowCamCreate(float fov, float nnear, float ffar, s32 camBit);
void Hu3DShadowCamPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s32 camBit);
void Hu3DShadowCamTPLvlSet(float tpLvl, s32 camBit);

/* ---- objects: MP5 code runs its objects on a 64 KB omMain stack ----
 * Translated MP5 code keeps every PowerPC register in a stack frame (550-1100 bytes a call), so the object
 * functions overflow omMain's 16 KB stack into its own HUPROCESS (the MP7 port's v17z188 Bubble Brawl freeze).
 * MP4's objmain.c gives MP7 overlays 64 KB; MP5 games call omInitObjMan through this copy of it (mp5recomp.h) that
 * does the same. Fields as objmain.c's omObjMan / omObjGroup. */
#define MP5_OM_MAX_GROUPS 10
typedef struct {
    u16 next_idx;
    u16 max_objs;
    u16 num_objs;
    u16 *next;
    OMOBJ **obj;
} MP5OMGROUP;

typedef struct {
    s16 max_objs;
    s16 num_objs;
    s16 next_idx;
    s16 obj_last;
    s16 obj_first;
    s16 unkA;
    OMOBJ *obj;
    MP5OMGROUP *group;
} MP5OMMAN;

HUPROCESS *Mp5InitObjMan(s16 maxObjs, s32 prio)
{
    MP5OMGROUP *groupAll;
    OMOBJ *objAll;
    OMOBJ *obj;
    MP5OMMAN *objman;
    HUPROCESS *process;
    s32 i;

    maxObjs += 2;
    omSysExitReq = FALSE;
    process = HuPrcChildCreate(omMain, prio, 0x10000, 0, omwatchproc);
    if (process == NULL) {
        process = HuPrcChildCreate(omMain, prio, 0x8000, 0, omwatchproc);
    }
    if (process == NULL) {
        process = HuPrcChildCreate(omMain, prio, 16384, 0, omwatchproc);
    }
    OSReport("objman>MP5 omMain stack %s\n", process ? "big" : "none");
    if (process == NULL) {
        return NULL;
    }
    HuPrcSetStat(process, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    objman = HuMemDirectMallocNum(HEAP_HEAP, sizeof(MP5OMMAN), HU_MEMNUM_OVL);
    objAll = HuMemDirectMallocNum(HEAP_HEAP, maxObjs * sizeof(OMOBJ), HU_MEMNUM_OVL);
    groupAll = HuMemDirectMallocNum(HEAP_HEAP, MP5_OM_MAX_GROUPS * sizeof(MP5OMGROUP), HU_MEMNUM_OVL);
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
    for (i = 0; i < MP5_OM_MAX_GROUPS; i++) {
        groupAll[i].max_objs = 0;
        groupAll[i].num_objs = 0;
        groupAll[i].next_idx = 0;
        groupAll[i].obj = NULL;
        groupAll[i].next = NULL;
    }
    omUPauseFlag = FALSE;
    HuPrcAllUPause(0);
    return process;
}

/* translated code keeps its registers on the process stack too: scale stack safely with OOM fallback */
static u32 Mp5PrcStackScale(u32 stackSize)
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

HUPROCESS *Mp5PrcChildCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra, HUPROCESS *parent)
{
    u32 scaled = Mp5PrcStackScale(stackSize);
    HUPROCESS *prc = HuPrcChildCreate(func, prio, scaled, extra, parent);

    if (prc == NULL && stackSize == 0 && scaled > 0x1000) {
        prc = HuPrcChildCreate(func, prio, 0x1000, extra, parent);
    }
    if (prc == NULL && scaled > stackSize) {
        prc = HuPrcChildCreate(func, prio, stackSize, extra, parent);
    }
    return prc;
}

HUPROCESS *Mp5PrcCreate(void (*func)(void), u16 prio, u32 stackSize, s32 extra)
{
    u32 scaled = Mp5PrcStackScale(stackSize);
    HUPROCESS *prc = HuPrcCreate(func, prio, scaled, extra);

    if (prc == NULL && stackSize == 0 && scaled > 0x1000) {
        prc = HuPrcCreate(func, prio, 0x1000, extra);
    }
    if (prc == NULL && scaled > stackSize) {
        prc = HuPrcCreate(func, prio, stackSize, extra);
    }
    return prc;
}

/* ---- run func on another stack (m5NN_rt.c: the game's setup on a 64 KB stack of its own, MP7 port v17z184) ---- */
#ifdef __MWERKS__
asm void Mp5CallOnStack(register void (*func)(void), register void *stackTop)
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
void Mp5CallOnStack(void (*func)(void), void *stackTop)
{
    func();
}
#endif

/* ---- camera view moves (MP5 objsysobj.c; the MP7 port's copy) ---- */

typedef struct {
    s16 no;
    s16 single;
    s16 moveType;
    HuVecF centerEnd;
    HuVecF rotEnd;
    float zoomEnd;
    u32 maxTime;
    HUPROCESS *process;
} MP5CAMVIEWWORK;

static MP5CAMVIEWWORK mp5CamView[16] = {
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 },
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }
};

void Mp5CameraViewInit(void)
{
    s16 i;

    for (i = 0; i < 16; i++) {
        mp5CamView[i].no = -1;
        mp5CamView[i].process = NULL;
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
            if (mp5CamView[i].no != -1) {
                HuPrcKill(mp5CamView[i].process);
                mp5CamView[i].no = -1;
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
    if (mp5CamView[0].no != -1) {
        HuPrcKill(mp5CamView[0].process);
        mp5CamView[0].no = -1;
    }
}

static float Mp5AngleDiff(float end, float orig)
{
    float angle = end - orig;

    if (angle > 180.0f || angle < -180.0f) {
        return (end < orig) ? (360 + angle) : (angle - 360);
    }
    return angle;
}

static void Mp5CameraMoveProc(void)
{
    s16 no = (s16)(uintptr_t)HuPrcCurrentGet()->user_data;
    MP5CAMVIEWWORK *work = &mp5CamView[no];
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
    diff.x = Mp5AngleDiff(work->rotEnd.x, rotOrig.x);
    diff.y = Mp5AngleDiff(work->rotEnd.y, rotOrig.y);
    diff.z = Mp5AngleDiff(work->rotEnd.z, rotOrig.z);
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
            MP5CAMVIEWWORK *work = &mp5CamView[i];
            HUPROCESS *process;

            if (work->no != -1) {
                HuPrcKill(work->process);
                work->no = -1;
            }
            process = HuPrcChildCreate(Mp5CameraMoveProc, 100, 4096, 0, HuPrcCurrentGet());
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
        if ((cameraBit & (1 << i)) && mp5CamView[i].no != -1) {
            return FALSE;
        }
    }
    return TRUE;
}

/* ---- wipes ---- */

/* What MP5's wipe.c does and MP4's does not:
 * - MP4 needs one frame more to end a fade. MP5 games count the 60 frames themselves and ask for the fade in on the
 *   next one: MP4 still called the fade out running, dropped the request and the screen stayed covered for good
 *   (the MP7 port's v17z219 has the same rule in main.dol, for MP7 overlays only).
 * - A cross fade out is over at once: it only takes the picture the fade in then dissolves.
 * - The colour goes back to black when a fade in ends, so only the fades MP5 wants white are white.
 * - A game being quit may cover the screen while a fade in still runs. */
static void Mp5WipeSettle(void)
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
static BOOL Mp5WipeCopyRoom(void)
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
static u8 mp5WipePrevMode;

void Mp5WipeFrame(void)
{
    if (mp5WipePrevMode == WIPE_MODE_IN && wipeData.mode == 0) {
        WipeColorSet(0, 0, 0);
    }
    mp5WipePrevMode = wipeData.mode;
}

/* MP5 wipe types: 0 normal, 1 cross, 2/3 dissolve, 4 view shift, 5 previous, 6 white fade, 7 star, 8 wave,
   9 Bowser, 0x80 = keep the frame buffer. MP4 has normal and cross (and -1 = previous) */
void Mp5WipeCreate(s16 mode, s16 type, s16 maxTime)
{
    s16 mp4Type;
    BOOL cross;

    if (omSysExitReq) {
        if (wipeData.mode == WIPE_MODE_OUT || wipeData.mode == WIPE_MODE_BLANK) {
            return;
        }
        if (wipeData.mode == WIPE_MODE_IN && mode == WIPE_MODE_OUT) {
            Mp5WipeSettle();
        }
    }
    if (wipeData.stat != 0 && wipeData.time >= wipeData.duration
        && !(wipeData.mode == WIPE_MODE_OUT && wipeData.type == WIPE_TYPE_CROSS)) {
        Mp5WipeSettle(); /* all its frames were shown */
    }
    if (wipeData.stat != 0) {
        return; /* one is running */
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
        if ((mode == WIPE_MODE_IN && wipeData.copy_data == NULL) || (mode == WIPE_MODE_OUT && !Mp5WipeCopyRoom())) {
            mp4Type = WIPE_TYPE_NORMAL; /* no picture: a plain fade, as in MP5 */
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

/* MP5 WipeCheckEnd is TRUE while a wipe still runs (MP5 waits with while (WipeCheckEnd()) HuPrcVSleep();) */
u8 Mp5WipeCheckEnd(void)
{
    return WipeStatGet() != 0;
}

u8 Mp5WipeCheck(void)
{
    return wipeData.mode != 0;
}

/* HuSysVWaitGet: main.dol main.c has it (same as MP5) */

/* ---- cameras ---- */

/* MP5's default camera has aspect 1.2 (MP4's 0: no 3D in games that never set the perspective) */
void Mp5CameraCreate(int cameraBit)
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

/* ---- shadows (MP5 keeps one per camera; main.dol hsfman.c Hu3DShadowCam*, the MP7 port's v17z219) ---- */

void Hu3DShadowMultiCreate(float fov, float nearZ, float farZ, s16 cameraBit)
{
    Hu3DShadowCamCreate(fov, nearZ, farZ, cameraBit);
}

void Hu3DShadowMultiPosSet(HuVecF *pos, HuVecF *up, HuVecF *target, s16 cameraBit)
{
    if (pos == NULL || up == NULL || target == NULL) {
        return;
    }
    Hu3DShadowCamPosSet(pos, up, target, cameraBit);
}

void Hu3DShadowMultiTPLvlSet(float tpLvl, s16 cameraBit)
{
    Hu3DShadowCamTPLvlSet(tpLvl, cameraBit);
}

/* MP4 draws its shadow in one colour and size */
void Hu3DShadowMultiColSet(u8 r, u8 g, u8 b, s16 cameraBit)
{
}

void Hu3DShadowMultiSizeSet(u16 size, s16 cameraBit)
{
    Hu3DShadowSizeSet(size);
}

void Hu3DShadowColSet(u8 r, u8 g, u8 b)
{
}

void Hu3DModelShadowMapObjReset(HU3DMODELID modelId)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    s32 i;

    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[modelId].hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return;
    }
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->constData) {
            ((HSFCONSTDATA *)obj->constData)->attr &= ~8; /* HU3D_CONST_SHADOW_MAP */
        }
    }
}

/* ---- lights ---- */

/* MP5 sets one global ambient colour; MP4 models keep their own (Hu3DModelAmbSet) */
void Hu3DAmbColorSet(float r, float g, float b)
{
}

/* MP5 (light, spot function, cutoff); MP4 (light, cutoff, spot function) */
void Mp5GLightSpotSet(HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff)
{
    Hu3DGLightSpotSet(lightId, cutoff, spotFn);
}

void Mp5LLightSpotSet(HU3DMODELID modelId, HU3DLIGHTID lightId, GXSpotFn spotFn, float cutoff)
{
    Hu3DLLightSpotSet(modelId, lightId, cutoff, spotFn);
}

/* MP5 and MP4 HU3DLIGHT have the same layout (0x44) */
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

void Hu3DSubMotionSet(HU3DMODELID modelId, HU3DMOTID motId, float time)
{
    /* MP5 blends a second motion on top (HU3D_MOTATTR_EXECSHIFT); MP4 has no such blend, so the
       sub motion is left out (m530 only, see MERGE-MANIFEST.md) */
    (void)modelId; (void)motId; (void)time;
}

void Hu3DSubMotionReset(HU3DMODELID modelId)
{
    (void)modelId;
}

void Hu3DSubMotionTimeSet(HU3DMODELID modelId, float time)
{
    (void)modelId; (void)time;
}

/* ---- timing hooks (MP5 hsfmotion.c): MP5 calls the model's hook in every frame its motion holds the lock channel of
   the object with "NOW" in its name at 1. MP4's Hu3DMotionExec has no such call, so the same track is read here once
   a frame. lagF is FALSE while the mark goes on from the frame before. ---- */
#define MP5_CHANNEL_LOCK 0x18
#define MP5_TIMING_MAX 32

typedef struct {
    HU3DMODELID modelId;
    HSFDATA *hsf;
    s16 objNo;
    u32 lastTime;
    void (*hook)(HU3DMODELID, HU3DMOTID, BOOL);
} MP5TIMING;

static MP5TIMING mp5Timing[MP5_TIMING_MAX];

void Hu3DMotionTimingHookReset(HU3DMODELID modelId)
{
    s32 i;

    for (i = 0; i < MP5_TIMING_MAX; i++) {
        if (mp5Timing[i].hook != NULL && mp5Timing[i].modelId == modelId) {
            mp5Timing[i].hook = NULL;
        }
    }
}

static BOOL Mp5NowCheck(char *name)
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
    MP5TIMING *work;
    s32 i, no;

    Hu3DMotionTimingHookReset(modelId);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || timingHook == NULL || (hsf = Hu3DData[modelId].hsf) == NULL) {
        return;
    }
    for (no = 0; no < hsf->objectNum; no++) {
        if (hsf->object[no].name != NULL && Mp5NowCheck(hsf->object[no].name)) {
            break;
        }
    }
    if (no == hsf->objectNum) {
        return;
    }
    for (i = 0; i < MP5_TIMING_MAX; i++) {
        work = &mp5Timing[i];
        if (work->hook == NULL || Hu3DData[work->modelId].hsf != work->hsf) {
            work->modelId = modelId;
            work->hsf = hsf;
            work->objNo = no;
            work->lastTime = 0;
            work->hook = timingHook;
            return;
        }
    }
    OSReport("mp5: more than %d timing hooks\n", MP5_TIMING_MAX);
}

static BOOL Mp5TimingTrackCheck(HU3DMOTID motId, s16 objNo, float time)
{
    HSFMOTION *motP;
    HSFTRACK *trackP;
    s32 i;

    if (motId < 0 || motId >= HU3D_MOTION_MAX || Hu3DMotion[motId].hsf == NULL
        || (motP = Hu3DMotion[motId].hsf->motion) == NULL) {
        return FALSE;
    }
    for (i = 0, trackP = motP->track; i < motP->numTracks; i++, trackP++) {
        if (trackP->type == 2 && trackP->channel == MP5_CHANNEL_LOCK && trackP->target == objNo) {
            return GetCurve(trackP, time) == 1.0f;
        }
    }
    return FALSE;
}

void Mp5TimingHookExec(void)
{
    MP5TIMING *work;
    HU3DMODEL *modelP;
    HU3DMOTID motId;
    s32 i;

    if (Hu3DPauseF) {
        return;
    }
    for (i = 0, work = mp5Timing; i < MP5_TIMING_MAX; i++, work++) {
        if (work->hook == NULL) {
            continue;
        }
        modelP = &Hu3DData[work->modelId];
        if (modelP->hsf != work->hsf) {
            work->hook = NULL;
            continue;
        }
        if ((modelP->attr & HU3D_ATTR_MOTION_OFF) != 0) {
            continue;
        }
        if (Mp5TimingTrackCheck(modelP->motId, work->objNo, modelP->motWork.time)) {
            motId = modelP->motId;
        }
        else if (Mp5TimingTrackCheck(modelP->motIdShift, work->objNo, modelP->motShiftWork.time)) {
            motId = modelP->motIdShift;
        }
        else {
            continue;
        }
        work->hook(work->modelId, motId, GlobalCounter - work->lastTime != 1);
        work->lastTime = GlobalCounter;
    }
}

void Mp5EngineReset(void)
{
    s32 i;

    Mp5CameraViewInit();
    mp5WipePrevMode = 0;
    for (i = 0; i < MP5_TIMING_MAX; i++) {
        mp5Timing[i].hook = NULL;
    }
}

/* MP5's (MP7's) Hu3DMotionKill keeps a motion any model still uses as main, overlay, shift, shape or cluster motion;
   MP4's only checks the main motion (the MP7 port's v17z192 Picture This crash) */
void Mp5MotionKill(HU3DMOTID motId)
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

/* MP5 Hu3DMotionSet with motion -1 stops the model's motions; MP4 would read Hu3DMotion[-1] */
void Mp5MotionSet(HU3DMODELID modelId, HU3DMOTID motId)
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

/* MP5 Hu3DMotionEndCheck: the motion's END FRAME (motWork.end, or start when reversed), not its full length; MP5
   games play part of a motion (Hu3DMotionStartEndSet) and wait for it (the MP7 port's v17z228) */
s32 Mp5MotionEndCheck(HU3DMODELID modelId)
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

/* ---- depth clear before a layer (MP5 hsfman.c Hu3DZClearLayerSet; main.dol has Hu3DZClear) ---- */
void Hu3DZClearLayerSet(s16 layerNo)
{
    Hu3DLayerHookSet(layerNo, (void (*)(s16))Hu3DZClear);
}

/* ---- windows (MP5 window.c HuWinEx*) ---- */

static BOOL Mp5WinLive(HUWINID winId)
{
    s16 grpId;

    if (winId < 0 || winId >= 32) {
        return FALSE;
    }
    grpId = winData[winId].group;
    return grpId >= 0 && grpId < HUSPR_GRP_MAX && HuSprGrpData[grpId].members != NULL;
}

/* MP5 speakers are MP5's guide faces: MP4 has no such portraits, so the window opens without one */
HUWINID HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 speakerNo, s16 frame)
{
    if (speakerNo >= 0 && h < 84) {
        h = 84;
    }
    return HuWinExCreateStyled(x, y, w, h, -1, frame);
}

void HuWinExOpen(HUWINID winId)
{
    if (Mp5WinLive(winId)) {
        HuWinExAnimIn(winId);
    }
}

void HuWinExClose(HUWINID winId)
{
    if (Mp5WinLive(winId)) {
        HuWinExAnimOut(winId);
    }
}

void HuWinExKill(HUWINID winId)
{
    if (Mp5WinLive(winId)) {
        HuWinKill(winId);
    }
}

/* ---- MP5 water (Hu3DWater*, MP5 hsfanim.c): Pushy Penguins, Coin Cache, Flower Shower ----
   Hu3DWaterData = MP5's own 0x684-byte state, same fields (Ground Pound Down and Frightmare take its address). */
u8 ATTRIBUTE_ALIGN(32) Hu3DWaterData[0x684];

#define MPWATER_DATA Hu3DWaterData
#define MPWATER_NAME "mp5"
#define MPWATER_READ(num) Mp5DataSelHeapReadNum((num), HU_MEMNUM_OVL, HEAP_MODEL)
#define MPWATER_BUMP (DATA_effect + 10)
#define MPWATER_SKY (DATA_effect + 11)
#define MPWATER_SURFACE (DATA_effect + 12)
#define MPWATER_WAVE (DATA_effect + 13)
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
f64 Mp5Sqrt(f64 x)
{
    return sqrt(x);
}

f64 Mp5Fabs(f64 x)
{
    return fabs(x);
}

/* OSSemaphore = { s32 count; OSThreadQueue queue; } */
#ifndef TARGET_PC
typedef struct {
    s32 count;
    OSThreadQueue queue;
} MP5SEMAPHORE;

void OSInitSemaphore(MP5SEMAPHORE *sem, s32 count)
{
    BOOL enabled = OSDisableInterrupts();

    OSInitThreadQueue(&sem->queue);
    sem->count = count;
    OSRestoreInterrupts(enabled);
}

s32 OSWaitSemaphore(MP5SEMAPHORE *sem)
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

s32 OSSignalSemaphore(MP5SEMAPHORE *sem)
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

/* C++ array helpers (MSL), for MP5's C++ minigame framework */
typedef void *(*MP5CTOR)(void *, s16);

void __construct_array(void *block, MP5CTOR ctor, MP5CTOR dtor, u32 size, u32 n)
{
    u8 *p = block;
    u32 i;

    if (ctor) {
        for (i = 0; i < n; i++, p += size) {
            ctor(p, 1);
        }
    }
}

void __destroy_arr(void *block, MP5CTOR dtor, u32 size, u32 n)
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
