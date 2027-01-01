/* MP7 port (SHARED): more main.dol functions and globals MP7's minigames import that Mario
 * Party 4 lacks, under MP7's own names so recompiled game code links against them.
 * Semantics follow MP7's main.dol (GP7E01); see SHARED.md. */
#define MP7_NO_REDIRECT
#include "mp7/mp7compat.h"
#include "mp7/mp7charmap.h"
#include "game/hsfload.h"
#include "game/process.h"
#include "game/object.h"
#include "dolphin/os.h"
#include "string.h"
#include "stdarg.h"
#include "math.h"
#include "game/bowser_mode.h"

int vsprintf(char *s, const char *format, va_list arg);

/* ---- per-game start: MP7 globals the games read, refreshed every frame ---- */

/* MP7 HuPadStkXf/Yf/SubStkXf/SubStkYf/TrigLf/TrigRf: float pad arrays, -1..1 (triggers 0..1) */
float HuPadStkXf[4];
float HuPadStkYf[4];
float HuPadSubStkXf[4];
float HuPadSubStkYf[4];
float HuPadTrigLf[4];
float HuPadTrigRf[4];

/* MP7 GwSystem: games read +0x40 (u16, current minigame index into MgDataTbl). Kept at 0. */
u8 ATTRIBUTE_ALIGN(32) GwSystem[0x100];
/* MP7 MgDataTbl (0x7C bytes per game): games read entry +2 (type; 3 = 8-player). Entry 0 is
 * all zero, which reads as a 4-player game. */
u8 ATTRIBUTE_ALIGN(32) MgDataTbl[0x7C * 2];
/* MP7 Hu3DShadowBuf (0x9C per camera): MP7's multi-shadow buffers. MP4 has one shadow, so
 * writes land here and change nothing. */
u8 ATTRIBUTE_ALIGN(32) Hu3DShadowBuf[0x9C * 4];
/* MP7 .sdata float constants: NaN and +infinity */
u32 lbl_802F2830 = 0x7FFFFFFF;
u32 lbl_802F2834 = 0x7F800000;

static HUPROCESS *mp7FrameProc;

static void Mp7PadFloatUpdate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        HuPadStkXf[i] = Mp7PadStkXf(i);
        HuPadStkYf[i] = Mp7PadStkYf(i);
        HuPadSubStkXf[i] = Mp7PadSubStkXf(i);
        HuPadSubStkYf[i] = Mp7PadSubStkYf(i);
        HuPadTrigLf[i] = Mp7PadTrigLf(i);
        HuPadTrigRf[i] = Mp7PadTrigRf(i);
        /* v17z223: MP7 code reads Mp7GwPlayerCfg (mp7charmap.h); keep it in step with GWPlayerCfg */
        Mp7GwPlayerCfg[i] = GWPlayerCfg[i];
        Mp7GwPlayerCfg[i].character = Mp7ChrToGame(GWPlayerCfg[i].character);
        Mp7GwPlayerCfg[i].diff &= 3; /* batch-1214: MP7 tables have 4 levels (Number Crunchers read level 5) */
        if (i == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE) {
            Mp7GwPlayerCfg[i].iscom = 1; /* QA4: his seat is set up as a COM's (game/bowser_duel.h) */
        }
    }
}

/* QA4: a Bowser duel's own step (game/bowser_duel.h, set by mNNN_RecompInit). Not once the duel is decided: the
 * seats are the game's then. */
void (*bowserDuelTick)(s32 human);

static void Mp7FrameProc(void)
{
    while (TRUE) {
        Mp7PadFloatUpdate();
        if (bowserDuelTick != NULL && BowserModeDuelSeat() != BOWSER_SEAT_NONE && MgSeqModeGet() <= MGSEQ_MODE_MAIN) {
            bowserDuelTick(BowserModeDuelSeat() == BOWSER_SEAT_PLAYER);
        }
        HuPrcVSleep();
    }
}

/* Called once per game from ObjectSetup (Mp7SndMapSet and MgSeqCreate call it too, so every
 * game gets it). The library is linked into each game, so the static resets with each load;
 * the process is a child of the overlay watcher and dies with the game. */
void Mp7GameStart(void)
{
    extern void Mp7PpcRuntimeStart(void);
    if (mp7FrameProc != NULL) {
        return;
    }
    memset(GwSystem, 0, sizeof(GwSystem));
    memset(MgDataTbl, 0, sizeof(MgDataTbl));
    Mp7GwCommonSync();
    Mp7PadFloatUpdate();
    Mp7PpcRuntimeStart();
    if (omwatchproc != NULL) {
        mp7FrameProc = HuPrcChildCreate(Mp7FrameProc, 10, 0x1000, 0, omwatchproc);
    }
}

/* ---- records: real functions under MP7's names ---- */

u32 GWMgRecordGet(s32 recordNo)
{
    return Mp7MgRecordGet(recordNo);
}

void GWMgRecordSet(s32 recordNo, u32 value)
{
    if (!_CheckFlag(FLAG_MG_PRACTICE)) {
        Mp7MgRecordSet(recordNo, value);
    }
}

/* ---- sprites ---- */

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

/* ---- sound ---- */

extern s32 Mp7CharFxMapResolve(s32 seId);
extern s16 Mp7CharVoiceVolGet(s16 charNo);
extern s32 Mp7CharVoicePlayEx(s16 slot, s32 mp4SeId, s16 vol, s16 pan);

int HuAudFXPlayPan(int seId, s16 pan)
{
    return Mp7HuAudFXPlayVolPan(seId, 127, pan);
}

/* MP7 CharFXPlayPan (and m7NN_CharFXPlayVolPan glue): resolves MP7 character id and voice line,
 * and applies stored volume + caller pan via msmSeSetParam. */
s32 CharFXPlayPan(s16 charNo, s32 seId, s16 pan)
{
    s16 slot = Mp7ChrToEngine(charNo);
    s32 id = Mp7CharFxMapResolve(seId);

    if (id < 0) {
        return -1;
    }
    return Mp7CharVoicePlayEx(slot, id, Mp7CharVoiceVolGet(slot), pan);
}

/* ---- 3D models, motions, lights ---- */

void Hu3DMotionClusterSpeedSet(s16 mdlId, s16 clusterNo, float speed)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || clusterNo < 0 || clusterNo >= HU3D_CLUSTER_MAX) {
        return;
    }
    Hu3DData[mdlId].clusterSpeed[clusterNo] = speed;
}

float Hu3DMotionShapeTimeGet(s16 mdlId)
{
    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX) {
        return 0.0f;
    }
    return Hu3DData[mdlId].motShapeWork.time;
}

/* MP7 keeps a per-model light mask byte MP4 does not have; MP4 lights every model with all
 * global lights, so turning one off is ignored. */
u8 Hu3DModelLightBitReset(s16 mdlId, s16 bit)
{
    return 0;
}

/* Global light made from the model's HSF light object objName (Hu3DModelLightInfoSet first) */
s16 Hu3DModelLightIdGet(s16 mdlId, char *objName)
{
    HU3DMODEL *modelP;
    HSFDATA *hsf;
    HSFOBJECT *objP;
    char name[0x100];
    s16 i, lightNo;

    if (mdlId < 0 || mdlId >= HU3D_MODEL_MAX || objName == NULL) {
        return -1;
    }
    modelP = &Hu3DData[mdlId];
    hsf = modelP->hsf;
    if (hsf == NULL || hsf->object == NULL) {
        return -1;
    }
    objP = hsf->object;
    strcpy(name, MakeObjectName(objName));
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

/* MP7 and MP4 HU3DLIGHT have the same layout (0x44): pos +0x1C, dir +0x28, color +0x40 */
s16 Hu3DGLightParamGet(s16 lightId, HuVecF *pos, HuVecF *dir, GXColor *color)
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

void Hu3DShadowColSet(u8 r, u8 g, u8 b)
{
}

/* MP7's bloom filter; MP4 has none */
void Hu3DBloomSet(s32 a, s32 b, s32 c)
{
}

void Hu3DBloomPowerSet(float power)
{
}

void Hu3DBloomFadeSet(float fade, s32 time)
{
}

/* ---- characters ---- */

/* MP7 charWork attr (+0xB0). Bit 0x10 = effects off, which MP7 games only read here; nothing
 * in the minigames sets it, so it reads 0. */
u32 CharAttrGet(s16 charNo)
{
    return 0;
}

/* MP7 step sound type (charWork +0xB4) = MP4's step effect */
void CharModelStepSet(s16 charNo, s8 step)
{
    if (charNo >= 0 && charNo < 8) {
        CharModelStepFxSet(charNo, step);
    }
}

/* MP7 lets a motion keep updating while hidden; MP4 always updates */
void CharMotionUpdateSet(s16 charNo, u32 dataNum, s32 flag)
{
}

/* Landing dust puff on step/land */
void CharModelLandDustCreateStep(s16 charNo, HuVecF *pos)
{
    HU3DMODELID mdlId = Mp7CharModelGet(charNo);

    if (mdlId >= 0 && mdlId < HU3D_MODEL_MAX && pos != NULL) {
        CharEffectSmokeCreate(Hu3DData[mdlId].cameraBit, pos);
    }
}

void CharModelCryCreate(s16 charNo, s32 flag)
{
}

/* Map MP7's collision flag word: clear bits 0x18 (fn_800821B0) */
void ColMapFlagClear(void);
void fn_800821B0(void)
{
    ColMapFlagClear();
}

/* ---- Dolphin SDK and C library pieces missing from MP4's main.dol ---- */

void PSMTXScaleApply(const Mtx src, Mtx dst, f32 xS, f32 yS, f32 zS)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        dst[0][i] = src[0][i] * xS;
        dst[1][i] = src[1][i] * yS;
        dst[2][i] = src[2][i] * zS;
    }
}

void PSMTXMultVecArraySR(const Mtx m, const Vec *srcBase, Vec *dstBase, u32 count)
{
    u32 i;
    Vec v;

    if (m == NULL || srcBase == NULL || dstBase == NULL) {
        return;
    }
    for (i = 0; i < count; i++) {
        v = srcBase[i];
        dstBase[i].x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
        dstBase[i].y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
        dstBase[i].z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    }
}

double exp(double x)
{
    return pow(2.718281828459045, x);
}

/* OSSemaphore = { s32 count; OSThreadQueue queue; } */
#ifndef TARGET_PC
typedef struct Mp7Semaphore_s {
    s32 count;
    OSThreadQueue queue;
} MP7SEMAPHORE;

void OSInitSemaphore(MP7SEMAPHORE *sem, s32 count)
{
    BOOL enabled = OSDisableInterrupts();

    OSInitThreadQueue(&sem->queue);
    sem->count = count;
    OSRestoreInterrupts(enabled);
}

s32 OSWaitSemaphore(MP7SEMAPHORE *sem)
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

s32 OSSignalSemaphore(MP7SEMAPHORE *sem)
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
    if (thread == NULL) {
        return 0;
    }
    return thread->priority;
}

BOOL OSIsThreadTerminated(OSThread *thread)
{
    if (thread == NULL) {
        return TRUE;
    }
    return (thread->state == OS_THREAD_STATE_MORIBUND || thread->state == 0) ? TRUE : FALSE;
}
#endif

/* MP7's C++ framework prints to stderr; here it goes to the OS log */
#ifndef TARGET_PC
int fprintf(void *file, const char *fmt, ...)
{
    char buf[256];
    va_list args;

    (void)file;
    if (fmt == NULL) {
        return 0;
    }
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    OSReport("%s", buf);
    return strlen(buf);
}
#endif

/* abort() */
void fn_800F6464(void)
{
    OSPanic(__FILE__, __LINE__, "MP7 abort");
}

void __msl_assertion_failed(const char *cond, const char *file, const char *func, int line)
{
    OSPanic(file, line, "Assertion (%s) failed in %s", cond, func);
}
