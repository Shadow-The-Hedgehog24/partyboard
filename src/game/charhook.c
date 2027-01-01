#include "game/charhook.h"
#include "game/chrman.h"
#include "game/hu3d.h"
#include "ext_math.h"
#include <string.h>

extern char *MakeObjectName(char *name);

static const char *charHookHandRTbl[] = {
    "a-itemhook-r",
    "itemhook_R",
    "Sword_Point_R",
    "ske_R_hand",
    "ske_r_hand",
    "ske_R_hand1",
    "ns_Rhand",
    "Hand_R",
    "RHand",
    "ske_R_arm2",
    NULL
};

static const char *charHookHandLTbl[] = {
    "a-itemhook-l",
    "itemhook_L",
    "Sword_Point_L",
    "ske_L_hand",
    "ske_l_hand",
    "ske_L_hand1",
    "ns_Lhand",
    "Hand_L",
    "LHand",
    "ske_L_arm2",
    NULL
};

static const char *charHookFootRTbl[] = {
    "a-itemhook-fr",
    "ske_R_shoe1",
    "ske_r_shoe1",
    "ske_R_shoe2",
    "ske_R_foot2",
    "Foot_R",
    "RFoot",
    "eff_Rleg",
    NULL
};

static const char *charHookFootLTbl[] = {
    "a-itemhook-fl",
    "ske_L_shoe1",
    "ske_l_shoe1",
    "ske_L_shoe2",
    "ske_L_foot2",
    "Foot_L",
    "LFoot",
    "eff_Lleg",
    NULL
};

static const char *charHookBodyTbl[] = {
    "a-itemhook-body",
    "itemhook_C",
    "ske_body",
    "ske_body1",
    "eff_body",
    "root_body",
    "Spine",
    "Spine2",
    "ske_hip",
    NULL
};

static const char *charHookHeadTbl[] = {
    "ske_head",
    "obj_head1",
    "null_sp_head1",
    "Head",
    "root_head",
    NULL
};

static const char *charHookMouthTbl[] = {
    "itemhook_M",
    "ske_mouth",
    "mouth_bottom",
    "mouth_up",
    "root_mouse",
    "ShadowMouth",
    "ske_head",
    "obj_head1",
    NULL
};

static const char **charHookSlotTbl[CHAR_HOOK_MAX] = {
    charHookHandRTbl,
    charHookHandLTbl,
    charHookFootRTbl,
    charHookFootLTbl,
    charHookBodyTbl,
    charHookHeadTbl,
    charHookMouthTbl
};

static BOOL CharHookObjIsHookable(HSFOBJECT *obj)
{
    if (obj == NULL) {
        return FALSE;
    }
    if (obj->constData != NULL) {
        return TRUE;
    }
    if (obj->type == HSF_OBJ_NULL1 || obj->type == HSF_OBJ_JOINT || obj->type == HSF_OBJ_NULL2 || obj->type == HSF_OBJ_NULL3) {
        return TRUE;
    }
    return FALSE;
}

static HSFOBJECT *CharHookFindObjQuiet(HSFDATA *hsf, const char *cand)
{
    char targetName[0x100];
    HSFOBJECT *obj;
    s16 i;

    if (hsf == NULL || hsf->object == NULL || cand == NULL) {
        return NULL;
    }
    strcpy(targetName, MakeObjectName((char *)cand));
    obj = hsf->object;
    for (i = 0; i < hsf->objectNum; i++, obj++) {
        if (obj->name != NULL && strcmp(targetName, obj->name) == 0) {
            return obj;
        }
    }
    return NULL;
}

static void CharHookMtxToEulerZYX(Mtx m, Vec *outRot)
{
    float sy;
    float rx;
    float ry;
    float rz;

    sy = -m[2][0];
    if (sy > 1.0f) {
        sy = 1.0f;
    } else if (sy < -1.0f) {
        sy = -1.0f;
    }
    ry = (float)asind(sy);
    if (ABS(ABS(sy) - 1.0f) < 0.0001f) {
        rx = 0.0f;
        rz = (float)atan2d(-m[0][1], m[1][1]);
    } else {
        rx = (float)atan2d(m[2][1], m[2][2]);
        rz = (float)atan2d(m[1][0], m[0][0]);
    }
    outRot->x = rx;
    outRot->y = ry;
    outRot->z = rz;
}

static void CharHookCalGet(s32 charNo, s32 slot, const char *hookName, Vec *outRot, BOOL *outUpright)
{
    s16 guest;
    BOOL isLancelot;
    BOOL isPangoro;
    const char *baseName;

    outRot->x = 0.0f;
    outRot->y = 0.0f;
    outRot->z = 0.0f;
    *outUpright = FALSE;

    guest = CharGuestGet((s16)charNo);
    isLancelot = CharGuestIsLancelot((s16)charNo);
    isPangoro = CharGuestIsPangoro((s16)charNo);
    baseName = MakeObjectName((char *)hookName);

    if (slot == CHAR_HOOK_BODY) {
        if (isLancelot || isPangoro) {
            return;
        }
        if (guest == CHAR_GUEST_BOWSER || guest == CHAR_GUEST_KOOPAKID || guest == CHAR_GUEST_TOAD
            || guest == CHAR_GUEST_TOADETTE || guest == CHAR_GUEST_BOO || guest == CHAR_GUEST_BIRDO) {
            *outUpright = TRUE;
        }
        return;
    }

    if (slot == CHAR_HOOK_HAND_R) {
        if (isLancelot) {
            if (strcmp(baseName, "Sword_Point_R") == 0) {
                outRot->x = -90.0f;
            }
            return;
        }
        if (isPangoro) {
            return;
        }
        if (guest == CHAR_GUEST_BOWSER) {
            outRot->x = 65.0f;
            outRot->z = 180.0f;
        } else if (guest == CHAR_GUEST_BIRDO) {
            outRot->x = 90.0f;
            outRot->z = -180.0f;
        } else if (guest == CHAR_GUEST_DRYBONES) {
            outRot->x = 180.0f;
            outRot->z = 180.0f;
        }
        return;
    }

    if (slot == CHAR_HOOK_HAND_L) {
        if (isLancelot || isPangoro) {
            return;
        }
        if (guest == CHAR_GUEST_BOWSER) {
            outRot->x = -115.0f;
        } else if (guest == CHAR_GUEST_BIRDO) {
            outRot->x = -90.0f;
        }
        return;
    }

    if (slot == CHAR_HOOK_FOOT_R || slot == CHAR_HOOK_FOOT_L) {
        if (isLancelot || isPangoro) {
            return;
        }
        if (guest == CHAR_GUEST_BOWSER) {
            outRot->y = 90.0f;
            outRot->z = 90.0f;
        } else if (guest == CHAR_GUEST_DRYBONES && slot == CHAR_HOOK_FOOT_L) {
            outRot->x = 180.0f;
            outRot->z = 180.0f;
        } else if (guest == CHAR_GUEST_BIRDO) {
            *outUpright = TRUE;
        }
        return;
    }

    if (slot == CHAR_HOOK_HEAD) {
        if (isLancelot || isPangoro) {
            return;
        }
        if (guest == CHAR_GUEST_DRYBONES) {
            return;
        }
        if (guest == CHAR_GUEST_BOWSER) {
            outRot->y = -90.0f;
            outRot->z = -135.5f;
        } else if (guest == CHAR_GUEST_BIRDO) {
            outRot->y = -90.0f;
            outRot->z = -90.0f;
        } else if (guest == CHAR_GUEST_NONE && (charNo == 2 || charNo == 6)) {
            outRot->y = -90.0f;
            outRot->z = -99.8f;
        } else if (guest == CHAR_GUEST_NONE && charNo == 5) {
            outRot->y = -90.0f;
            outRot->z = -132.6f;
        } else {
            outRot->y = -90.0f;
            outRot->z = 179.1f;
        }
        return;
    }
}

const char *CharHookNameGet(s32 charNo, s32 slot)
{
    HU3DMODELID modelId;
    HSFDATA *hsf;
    const char **cands;
    HSFOBJECT *obj;
    s32 i;

    if (charNo < 0 || charNo >= CHARNO_MAX || slot < 0 || slot >= CHAR_HOOK_MAX) {
        return NULL;
    }
    modelId = CharModelIdGet((s16)charNo);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return NULL;
    }
    hsf = Hu3DData[modelId].hsf;
    if (hsf == NULL) {
        return NULL;
    }
    cands = charHookSlotTbl[slot];
    for (i = 0; cands[i] != NULL; i++) {
        obj = CharHookFindObjQuiet(hsf, cands[i]);
        if (obj != NULL && CharHookObjIsHookable(obj)) {
            if (Hu3DModelObjPtrGet(modelId, (char *)cands[i]) != NULL) {
                return cands[i];
            }
        }
    }
    return NULL;
}

s32 CharHookAttach(s32 charNo, s32 slot, s16 propMdlId, Vec *posOfs, Vec *rotOfs)
{
    HU3DMODELID modelId;
    const char *hookName;
    HSFOBJECT *hookObj;
    HSFCONSTDATA *constData;
    Vec calRot;
    Vec finalPos;
    Vec finalRot;
    Vec srcPos;
    Vec srcRot;
    BOOL useUpright;
    BOOL hasCal;
    Mtx calMtx;
    Mtx userMtx;
    Mtx combMtx;

    if (propMdlId < 0 || propMdlId >= HU3D_MODEL_MAX) {
        return FALSE;
    }
    modelId = CharModelIdGet((s16)charNo);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || Hu3DData[modelId].hsf == NULL) {
        return FALSE;
    }
    hookName = CharHookNameGet(charNo, slot);
    if (hookName == NULL) {
        return FALSE;
    }
    Hu3DModelHookSet(modelId, (char *)hookName, propMdlId);

    CharHookCalGet(charNo, slot, hookName, &calRot, &useUpright);
    hookObj = Hu3DModelObjPtrGet(modelId, (char *)hookName);
    if (hookObj != NULL && hookObj->constData != NULL) {
        constData = (HSFCONSTDATA *)hookObj->constData;
        if (useUpright) {
            constData->attr |= HU3D_CONST_MP7_UPRIGHT;
        } else {
            constData->attr &= ~HU3D_CONST_MP7_UPRIGHT;
        }
    }

    if (posOfs != NULL) {
        srcPos = *posOfs;
    } else {
        srcPos.x = 0.0f;
        srcPos.y = 0.0f;
        srcPos.z = 0.0f;
    }
    if (rotOfs != NULL) {
        srcRot = *rotOfs;
    } else {
        srcRot.x = 0.0f;
        srcRot.y = 0.0f;
        srcRot.z = 0.0f;
    }

    hasCal = (!useUpright && (calRot.x != 0.0f || calRot.y != 0.0f || calRot.z != 0.0f)) ? TRUE : FALSE;
    if (hasCal) {
        mtxRot(calMtx, calRot.x, calRot.y, calRot.z);
        MTXMultVec(calMtx, &srcPos, &finalPos);
        if (srcRot.x != 0.0f || srcRot.y != 0.0f || srcRot.z != 0.0f) {
            mtxRot(userMtx, srcRot.x, srcRot.y, srcRot.z);
            MTXConcat(calMtx, userMtx, combMtx);
            CharHookMtxToEulerZYX(combMtx, &finalRot);
        } else {
            finalRot = calRot;
        }
    } else {
        finalPos = srcPos;
        finalRot = srcRot;
    }

    Hu3DModelPosSet(propMdlId, finalPos.x, finalPos.y, finalPos.z);
    Hu3DModelRotSet(propMdlId, finalRot.x, finalRot.y, finalRot.z);
    return TRUE;
}

void CharHookDetach(s32 charNo, s32 slot)
{
    HU3DMODELID modelId;
    const char *hookName;

    modelId = CharModelIdGet((s16)charNo);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX || Hu3DData[modelId].hsf == NULL) {
        return;
    }
    hookName = CharHookNameGet(charNo, slot);
    if (hookName == NULL) {
        return;
    }
    Hu3DModelHookObjReset(modelId, (char *)hookName);
}

s32 CharHookMtxGet(s32 charNo, s32 slot, Mtx outMtx)
{
    HU3DMODELID modelId;
    HU3DMODEL *modelP;
    const char *hookName;

    if (outMtx == NULL) {
        return FALSE;
    }
    MTXIdentity(outMtx);
    modelId = CharModelIdGet((s16)charNo);
    if (modelId < 0 || modelId >= HU3D_MODEL_MAX) {
        return FALSE;
    }
    modelP = &Hu3DData[modelId];
    if (modelP->hsf == NULL) {
        return FALSE;
    }
    hookName = CharHookNameGet(charNo, slot);
    if (hookName == NULL) {
        return FALSE;
    }
    if (modelP->motId != HU3D_MOTID_NONE || modelP->motIdShift != HU3D_MOTID_NONE) {
        Hu3DMotionCalc(modelId);
    }
    Hu3DModelObjMtxGet(modelId, (char *)hookName, outMtx);
    return TRUE;
}

s32 CharHookPosGet(s32 charNo, s32 slot, Vec *outPos)
{
    Mtx mtx;

    if (outPos == NULL) {
        return FALSE;
    }
    if (!CharHookMtxGet(charNo, slot, mtx)) {
        outPos->x = 0.0f;
        outPos->y = 0.0f;
        outPos->z = 0.0f;
        return FALSE;
    }
    outPos->x = mtx[0][3];
    outPos->y = mtx[1][3];
    outPos->z = mtx[2][3];
    return TRUE;
}
