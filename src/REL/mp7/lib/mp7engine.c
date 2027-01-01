/* MP7 port (SHARED): engine functions MP7's main.dol has and Mario Party 4's lacks, written on
 * MP4's own engine inside the helper library (no main.dol change). Names and argument order
 * follow MP7 so code translated from MP7's RELs links against them. */
#define MP7_NO_REDIRECT
#include "mp7/mp7compat.h"
#include "game/charhook.h"
#include "game/msm.h"
#include "dolphin/gx.h"

/* ---- characters ---- */

static s16 mp7ChrVoicePan[8] = {
    MSM_PAN_CENTER, MSM_PAN_CENTER, MSM_PAN_CENTER, MSM_PAN_CENTER,
    MSM_PAN_CENTER, MSM_PAN_CENTER, MSM_PAN_CENTER, MSM_PAN_CENTER
};
static s16 mp7ChrVoiceVol[8] = {
    MSM_VOL_MAX, MSM_VOL_MAX, MSM_VOL_MAX, MSM_VOL_MAX,
    MSM_VOL_MAX, MSM_VOL_MAX, MSM_VOL_MAX, MSM_VOL_MAX
};

HU3DMODELID Mp7CharModelCreate(s16 charNo, s16 model)
{
    return CharModelCreate(charNo, model);
}

HU3DMODELID Mp7CharModelGet(s16 charNo)
{
    return CharModelIdGet(charNo);
}

void CharModelAttrSet(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp7CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrSet(mdlId, attr);
    }
}

void CharModelAttrReset(s16 charNo, u32 attr)
{
    HU3DMODELID mdlId = Mp7CharModelGet(charNo);

    if (mdlId >= 0) {
        Hu3DModelAttrReset(mdlId, attr);
    }
}

/* MP4 has one smoke size */
void CharEffectSmokeCreateScale(s16 cameraBit, HuVecF *pos, float scale)
{
    (void)scale;
    if (pos != NULL) {
        CharEffectSmokeCreate(cameraBit, pos);
    }
}

/* Per-character effect/voice controls */
void CharModelVoiceFlagSet(s16 charNo, BOOL flag)
{
    if (charNo >= 0 && charNo < 8) {
        CharModelFxFlagSet(charNo, flag);
    }
}

void CharModelVoicePanSet(s16 charNo, s16 pan)
{
    if (charNo < 0 || charNo >= 8) {
        return;
    }
    if (pan < 0) {
        pan = 0;
    }
    else if (pan > 127) {
        pan = 127;
    }
    mp7ChrVoicePan[charNo] = pan;
}

void CharModelVoiceVolSet(s16 charNo, s16 vol)
{
    if (charNo < 0 || charNo >= 8) {
        return;
    }
    if (vol < 0) {
        vol = 0;
    }
    else if (vol > MSM_VOL_MAX) {
        vol = MSM_VOL_MAX;
    }
    mp7ChrVoiceVol[charNo] = vol;
}

s16 Mp7CharVoicePanGet(s16 charNo)
{
    if (charNo < 0 || charNo >= 8) {
        return MSM_PAN_CENTER;
    }
    return mp7ChrVoicePan[charNo];
}

s16 Mp7CharVoiceVolGet(s16 charNo)
{
    if (charNo < 0 || charNo >= 8) {
        return MSM_VOL_MAX;
    }
    return mp7ChrVoiceVol[charNo];
}

s32 Mp7CharVoicePlayEx(s16 slot, s32 mp4SeId, s16 vol, s16 pan)
{
    s32 handle;
    MSM_SEPARAM param;

    if (slot < 0 || slot >= 8 || mp4SeId < 0) {
        return -1;
    }
    if (vol <= 0) {
        return -1;
    }
    if (vol > MSM_VOL_MAX) {
        vol = MSM_VOL_MAX;
    }
    if (pan < 0) {
        pan = 0;
    }
    else if (pan > 127) {
        pan = 127;
    }
    handle = CharFXPlay(slot, (s16)mp4SeId);
    if (handle >= 0 && !omSysExitReq && (vol != MSM_VOL_MAX || pan != MSM_PAN_CENTER)) {
        param.flag = MSM_SEPARAM_VOL | MSM_SEPARAM_PAN;
        param.vol = (s8)vol;
        param.pan = (s8)pan;
        msmSeSetParam(handle, &param);
    }
    return handle;
}

/* ---- 3D ---- */

static s32 Mp7CamNo(s16 camBit)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (camBit & (1 << i)) {
            return i;
        }
    }
    return 0;
}

void Hu3DCameraPerspectiveGet(s16 camBit, float *fov, float *nearZ, float *farZ)
{
    HU3DCAMERA *cam = &Hu3DCamera[Mp7CamNo(camBit)];

    if (fov) {
        *fov = cam->fov;
    }
    if (nearZ) {
        *nearZ = cam->nnear;
    }
    if (farZ) {
        *farZ = cam->ffar;
    }
}

void Hu3DModelMtxSet(s16 mdlId, Mtx mtx)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || mtx == NULL) {
        return;
    }
    MTXCopy(mtx, Hu3DData[mdlId].mtx);
}

void Hu3DModelShadowMapReset(s16 mdlId)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    s16 i;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return;
    }
    hsf = Hu3DData[mdlId].hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return;
    }
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->constData) {
            ((HSFCONSTDATA *)obj->constData)->attr &= ~8;
        }
    }
}

/* MP7: (u16 size, s16 camBit), size = shadow texture size */
void Hu3DShadowMultiSizeSet(u16 size, s16 camBit)
{
    Hu3DShadowSizeSet(size);
}

/* ---- camera view moves (MP5 objsysobj.c) ---- */


typedef struct Mp7CameraViewWork_s {
    s16 no;
    s16 single;
    s16 moveType;
    HuVecF centerEnd;
    HuVecF rotEnd;
    float zoomEnd;
    u32 maxTime;
    HUPROCESS *process;
} MP7CAMERAVIEWWORK;

static MP7CAMERAVIEWWORK mp7CamView[16] = {
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 },
    { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }, { -1 }
};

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
            if (mp7CamView[i].no != -1) {
                HuPrcKill(mp7CamView[i].process);
                mp7CamView[i].no = -1;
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
    if (mp7CamView[0].no != -1) {
        HuPrcKill(mp7CamView[0].process);
        mp7CamView[0].no = -1;
    }
}

static float Mp7AngleDiff(float end, float orig)
{
    float angle = end - orig;

    if (angle > 180.0f || angle < -180.0f) {
        return (end < orig) ? (360 + angle) : (angle - 360);
    }
    return angle;
}

static void Mp7CameraMoveProc(void)
{
    s16 no = (s16)(uintptr_t)HuPrcCurrentGet()->user_data;
    MP7CAMERAVIEWWORK *work = &mp7CamView[no];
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
    diff.x = Mp7AngleDiff(work->rotEnd.x, rotOrig.x);
    diff.y = Mp7AngleDiff(work->rotEnd.y, rotOrig.y);
    diff.z = Mp7AngleDiff(work->rotEnd.z, rotOrig.z);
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
            MP7CAMERAVIEWWORK *work = &mp7CamView[i];
            HUPROCESS *process;

            if (work->no != -1) {
                HuPrcKill(work->process);
                work->no = -1;
            }
            process = HuPrcChildCreate(Mp7CameraMoveProc, 100, 4096, 0, HuPrcCurrentGet());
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

BOOL omCameraViewCheck(u32 cameraBit)
{
    s16 i;

    for (i = 0; i < 16; i++) {
        if ((cameraBit & (1 << i)) && mp7CamView[i].no != -1) {
            return FALSE;
        }
    }
    return TRUE;
}

/* ---- sprites, windows, wipe, sound ---- */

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

/* MP7 WipeCheckEnd is TRUE while a wipe is still running (main.dol 0x800... checks mode != 0/3):
 * MP7 code waits with while (WipeCheckEnd()) HuPrcVSleep(); */
s32 Mp7WipeCheckEnd(void)
{
    return WipeStatGet() != 0;
}

s32 Mp7HuAudJinglePlay(s32 streamNo)
{
    return HuAudSStreamPlay(streamNo);
}

void HuAudSStreamPauseFadeOut(s32 streamId, s32 speed)
{
    HuAudSStreamFadeOut(streamId, speed);
}

/* ---- MP7 float pads (MP7 HuPadStkXf[] etc.) ---- */

float Mp7PadSubStkXf(s32 pad)
{
    return HuPadSubStkX[pad & 3] / 72.0f;
}

float Mp7PadSubStkYf(s32 pad)
{
    return HuPadSubStkY[pad & 3] / 72.0f;
}

float Mp7PadTrigLf(s32 pad)
{
    return HuPadTrigL[pad & 3] / 150.0f;
}

float Mp7PadTrigRf(s32 pad)
{
    return HuPadTrigR[pad & 3] / 150.0f;
}

/* ---- Dolphin SDK pieces MP4's SDK lacks ---- */

void PSMTXTransApply(const Mtx src, Mtx dst, float x, float y, float z)
{
    if (src != dst) {
        MTXCopy(src, dst);
    }
    dst[0][3] += x;
    dst[1][3] += y;
    dst[2][3] += z;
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

/* p[0] = projection type, p[1..6] = the six matrix values (as GXGetProjectionv returns) */
void GXSetProjectionv(const f32 *p)
{
    f32 m[4][4];

    if (p == NULL) {
        return;
    }
    memset(m, 0, sizeof(m));
    m[0][0] = p[1];
    m[1][1] = p[3];
    m[2][2] = p[5];
    m[2][3] = p[6];
    if (p[0] == (f32)GX_ORTHOGRAPHIC) {
        m[0][3] = p[2];
        m[1][3] = p[4];
        m[3][3] = 1;
        GXSetProjection(m, GX_ORTHOGRAPHIC);
    }
    else {
        m[0][2] = p[2];
        m[1][2] = p[4];
        m[3][2] = -1;
        GXSetProjection(m, GX_PERSPECTIVE);
    }
}

/* ---- C++ runtime (MSL __construct_array / __destroy_arr) for MP7's C++ minigames ---- */

typedef void *(*Mp7CtorFunc)(void *, s16);
typedef void *(*Mp7DtorFunc)(void *, s16);

void __construct_array(void *block, Mp7CtorFunc ctor, Mp7DtorFunc dtor, u32 size, u32 n)
{
    u8 *p = block;
    u32 i;

    (void)dtor;
    if (block == NULL || ctor == NULL) {
        return;
    }
    for (i = 0; i < n; i++, p += size) {
        ctor(p, 1);
    }
}

void __destroy_arr(void *block, Mp7DtorFunc dtor, u32 size, u32 n)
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

/* ---- MP7 globals MP4 has under other names ---- */

/* MP7 GwCommon (0xB48 bytes). Only what MP7 minigames read is kept in step with MP4:
 * byte 6 bit 2 = rumble on. Mp7GwCommonSync runs from MgSeqCreate and ObjectSetup glue. */
u8 GwCommon[0xB48] ATTRIBUTE_ALIGN(32);

void Mp7GwCommonSync(void)
{
    if (GWRumbleGet()) {
        GwCommon[6] |= 0x4;
    }
    else {
        GwCommon[6] &= ~0x4;
    }
}

/* MP7 character heights (main.dol 0x802593E0, by MP7 id) plus MP4/custom guest heights.
 * Callers pass MP4 character slots (Mp7G_CharModelHeightGet converts MP7 -> MP4 first). */
float CharModelHeightGet(s16 charNo)
{
    static const float heightTbl[13] = { 150, 170, 188, 169, 164, 180, 210, 120, 150, 120, 169, 169, 150 };
    s16 guest;
    s16 mp7CharNo;

    if (charNo >= 0 && charNo < CHARNO_MAX) {
        guest = CharGuestGet(charNo);
        if (guest >= 0) {
            if (CharGuestIsPangoro(charNo)) {
                return 200.0f;
            }
            if (CharGuestIsShadow(charNo) || CharGuestIsLancelot(charNo)) {
                return 165.0f;
            }
            if (guest == CHAR_GUEST_BOWSER) {
                return 210.0f;
            }
        }
        else if (charNo == 5) {
            return 190.0f; /* Donkey Kong */
        }
    }
    mp7CharNo = Mp7CharNo(charNo);
    if (mp7CharNo < 0 || mp7CharNo >= 13) {
        return 150.0f;
    }
    return heightTbl[mp7CharNo];
}

void Hu3DParManLayerSet(s16 parManId, s16 layer)
{
    s16 mdlId = Hu3DParManModelIDGet(parManId);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX) {
        Hu3DModelLayerSet(mdlId, layer);
    }
}
