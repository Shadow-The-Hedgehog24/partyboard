/* MP7 character number wrappers for 64-bit PPC static recompilation */
#include "dolphin.h"
#include "mp7/mp7charmap.h"
#include "port/ppc_thunks.h"
#include "game/charhook.h"
#include "game/msm.h"
#include "game/object.h"

#define MP7G_CHR(a) ((uint32_t)(int32_t)Mp7ChrToEngine((s16)(a)))

#define MP7G_WRAP_DOL(fn) \
    uint32_t Mp7G_##fn(RARGS) { \
        return PpcThunk_##fn(MP7G_CHR(a3), a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8); \
    }

#define MP7G_WRAP_ERA(fn) \
    extern uint32_t Mp7Thunk_##fn(RARGS); \
    uint32_t Mp7G_##fn(RARGS) { \
        return Mp7Thunk_##fn(MP7G_CHR(a3), a4, a5, a6, a7, a8, a9, a10, b1, b2, b3, b4, b5, b6, b7, b8); \
    }

MP7G_WRAP_ERA(CharAttrGet)
MP7G_WRAP_ERA(CharModelAttrReset)
MP7G_WRAP_ERA(CharModelAttrSet)
MP7G_WRAP_ERA(CharModelCryCreate)
MP7G_WRAP_ERA(CharModelHeightGet)
extern void CharModelHitCreate(s16 charNo);
uint32_t Mp7G_CharModelHitCreate(RARGS)
{
    CharModelHitCreate(Mp7ChrToEngine((s16)a3));
    return 0u;
}

extern void CharModelHookDustCreate(s16 charNo, char *objName);
uint32_t Mp7G_CharModelHookDustCreate(RARGS)
{
    CharModelHookDustCreate(Mp7ChrToEngine((s16)a3), a4 ? (char *)PpcMemPtr(a4, 4) : NULL);
    return 0u;
}

MP7G_WRAP_DOL(CharModelKill)
MP7G_WRAP_DOL(CharMotionKill)
MP7G_WRAP_ERA(CharModelLandDustCreate)
MP7G_WRAP_ERA(CharModelLandDustCreateStep)
MP7G_WRAP_ERA(CharModelMotListCreate)
MP7G_WRAP_ERA(CharModelStepSet)
MP7G_WRAP_ERA(CharModelVoiceFlagSet)

extern void CharModelVoicePanSet(s16 charNo, s16 pan);
uint32_t Mp7G_CharModelVoicePanSet(RARGS)
{
    CharModelVoicePanSet(Mp7ChrToEngine((s16)a3), (s16)a4);
    return 0u;
}

extern void CharModelVoiceVolSet(s16 charNo, s16 vol);
uint32_t Mp7G_CharModelVoiceVolSet(RARGS)
{
    CharModelVoiceVolSet(Mp7ChrToEngine((s16)a3), (s16)a4);
    return 0u;
}
MP7G_WRAP_DOL(CharMotionDataClose)
MP7G_WRAP_DOL(CharMotionMaxTimeGet)
MP7G_WRAP_DOL(CharMotionSet)
MP7G_WRAP_DOL(CharMotionShiftIDGet)
MP7G_WRAP_DOL(CharMotionShiftSet)
MP7G_WRAP_DOL(CharMotionShiftTimeGet)
MP7G_WRAP_DOL(CharMotionSpeedSet)
MP7G_WRAP_DOL(CharMotionTimeGet)
MP7G_WRAP_DOL(CharMotionTimeSet)
MP7G_WRAP_ERA(CharMotionUpdateSet)
MP7G_WRAP_DOL(CharMotionVoiceOnSet)
MP7G_WRAP_ERA(Mp7CharModelCreate)
MP7G_WRAP_ERA(Mp7CharMotionCreate)

extern char *CharModelItemHookGet(s16 charNo, s16 model, s16 hookNo);
uint32_t Mp7G_CharModelItemHookGet(RARGS)
{
    s16 slot = Mp7ChrToEngine((s16)a3);
    s16 model = (s16)a4;
    s16 hookNo = (s16)a5;
    const char *hookName;

    if (slot >= 0 && slot < 8 && hookNo >= 0 && hookNo < CHAR_HOOK_MAX) {
        hookName = CharHookNameGet(slot, hookNo);
        if (hookName != NULL && hookName[0] != '\0') {
            return PPC_INTERN_MES_PTR(hookName);
        }
    }
    if (slot < 0 || slot >= 8) slot = 0;
    if (hookNo < 0 || hookNo >= 5) hookNo = 0;
    hookName = CharModelItemHookGet(slot, model, hookNo);
    return hookName ? PPC_INTERN_MES_PTR(hookName) : 0u;
}

extern u16 MgSeqWinSet(s16 charNo1, s16 charNo2, s16 charNo3, s16 charNo4);
uint32_t Mp7G_MgSeqWinSet(RARGS)
{
    return (uint32_t)MgSeqWinSet(Mp7ChrToEngine((s16)a3), Mp7ChrToEngine((s16)a4),
        Mp7ChrToEngine((s16)a5), Mp7ChrToEngine((s16)a6));
}

extern s16 Mp7CharModelGet(s16 charNo);
extern s32 CharMotionEndCheck(s16 charNo);
extern s32 Mp7MotionEndCheck(s16 modelId);
uint32_t Mp7G_CharMotionEndCheck(RARGS)
{
    s16 charNo = Mp7ChrToEngine((s16)a3);
    s16 mdlId = Mp7CharModelGet(charNo);
    if (mdlId >= 0) return (uint32_t)Mp7MotionEndCheck(mdlId);
    return (uint32_t)CharMotionEndCheck(charNo);
}

extern s32 CharFXPlayPos(s16 charNo, s16 seId, void *pos);
extern s32 _CharFXPlay(s16 charNo, s32 seId, u8 flag);
extern s16 Mp7CharVoicePanGet(s16 charNo);
extern s16 Mp7CharVoiceVolGet(s16 charNo);
extern s32 Mp7CharVoicePlayEx(s16 slot, s32 mp4SeId, s16 vol, s16 pan);

s32 Mp7CharVoiceMp4(s32 seId)
{
    static const s16 lineTbl[24] = {
        0x120, 0x121, 0x122, 0x123, 0x124, -1, -1, 0x125, 0x127, 0x12A, -1, 0x12F,
        0x12C, 0x12E, 0x129, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    };
    if (seId >= 507 && seId < 507 + 24) return lineTbl[seId - 507];
    return -2;
}

uint32_t Mp7G_CharFXPlay(RARGS)
{
    s16 slot;
    s32 id = Mp7CharVoiceMp4((s16)a4);
    if (id < 0) return (uint32_t)-1;
    slot = Mp7ChrToEngine((s16)a3);
    return (uint32_t)Mp7CharVoicePlayEx(slot, id, Mp7CharVoiceVolGet(slot), Mp7CharVoicePanGet(slot));
}

uint32_t Mp7G_CharFXPlayPan(RARGS)
{
    s16 slot;
    s32 id = Mp7CharVoiceMp4((s16)a4);
    if (id < 0) return (uint32_t)-1;
    slot = Mp7ChrToEngine((s16)a3);
    return (uint32_t)Mp7CharVoicePlayEx(slot, id, Mp7CharVoiceVolGet(slot), (s16)a5);
}

uint32_t Mp7G_CharFXPlayPos(RARGS)
{
    s16 slot, vol;
    s32 handle;
    MSM_SEPARAM param;
    Vec pos;
    s32 id = Mp7CharVoiceMp4((s16)a4);
    if (id < 0) return (uint32_t)-1;
    slot = Mp7ChrToEngine((s16)a3);
    if (slot < 0 || slot >= 8) return (uint32_t)-1;
    vol = Mp7CharVoiceVolGet(slot);
    if (vol <= 0) return (uint32_t)-1;
    if (a5 == 0) return (uint32_t)Mp7CharVoicePlayEx(slot, id, vol, Mp7CharVoicePanGet(slot));
    pos.x = (float)PpcLfs(a5 + 0u);
    pos.y = (float)PpcLfs(a5 + 4u);
    pos.z = (float)PpcLfs(a5 + 8u);
    handle = CharFXPlayPos(slot, (s16)id, &pos);
    if (handle >= 0 && !omSysExitReq && vol != MSM_VOL_MAX) {
        memset(&param, 0, sizeof(param));
        param.flag = MSM_SEPARAM_VOL;
        param.vol = (s8)vol;
        msmSeSetParam(handle, &param);
    }
    return (uint32_t)handle;
}

uint32_t Mp7G__CharFXPlay(RARGS)
{
    s16 slot;
    s32 id;
    if (a5 & 1) return (uint32_t)-1;
    slot = Mp7ChrToEngine((s16)a3);
    id = Mp7CharVoiceMp4((s16)a4);
    if (id >= 0) return (uint32_t)Mp7CharVoicePlayEx(slot, id, Mp7CharVoiceVolGet(slot), Mp7CharVoicePanGet(slot));
    return (uint32_t)_CharFXPlay(slot, (s32)a4, (u8)a5);
}
