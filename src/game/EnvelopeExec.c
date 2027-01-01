#include "game/EnvelopeExec.h"
#include "game/hsfex.h"

#include "string.h"

static void SetEnvelopMtx(HSFOBJECT *arg0, HSFOBJECT *arg1, Mtx arg2);
static void SetEnvelopMain(HSFDATA *arg0);
static void SetEnvelop(HSFCENV *arg0);
static void SetMtx(HSFOBJECT *arg0, Mtx arg1);
static void SetRevMtx(void);
static HSFSKELETON *SearchSklenton(char *arg0);

Vec *Vertextop;
Mtx *MtxTop;
static u32 nObj;
static u32 nMesh;
static HSFOBJECT *objtop;
static HSFDATA *CurHsf;
static Vec *vtxenv;
static Vec *normenv;
static Vec *normtop;
static s32 Meshcnt;
static s32 Meshno;

/* v17z329 (frame rate audit 12-16): a multi-weight vertex (3-4 bones) built its bone's skin matrix and
   that matrix's inverse-transpose again for every vertex and every weight: 2 PSMTXConcat + PSMTXInvXpose
   each time. Mario Party 4's heroes have 0-18 such vertices; Pangoro's body has 1877 of them with 6345
   weights, so his skinning alone took about a quarter of a frame's CPU. Within one SetEnvelop call
   (one mesh) the matrix depends only on the bone, so each bone's pair is now made once per call. */
#define ENV_MULTI_CACHE_MAX 128
static Mtx envMultiMtx[ENV_MULTI_CACHE_MAX];
static Mtx envMultiInv[ENV_MULTI_CACHE_MAX];
static u32 envMultiStamp[ENV_MULTI_CACHE_MAX];
static u32 envMultiNow;

static void EnvBoneNrmBuild(Mtx srcMtx, Mtx dstNrm) {
    Vec scale;
    Mtx scaleMtx;

    Hu3DMtxScaleGet(&srcMtx[0], &scale);
    if (scale.x != 1.0f || scale.y != 1.0f || scale.z != 1.0f) {
        if (scale.x != 0.0f && scale.y != 0.0f && scale.z != 0.0f) {
            PSMTXScale(scaleMtx, 1.0f / scale.x, 1.0f / scale.y, 1.0f / scale.z);
            PSMTXConcat(scaleMtx, srcMtx, dstNrm);
            PSMTXInvXpose(dstNrm, dstNrm);
        } else {
            PSMTXIdentity(dstNrm);
        }
    } else {
        PSMTXInvXpose(srcMtx, dstNrm);
    }
}

static void EnvBoneGet(u32 bone, MtxPtr *outMtx, MtxPtr *outInv, Mtx fbMtx, Mtx fbInv) {
    Mtx tmp;
    if (bone < ENV_MULTI_CACHE_MAX) {
        if (envMultiStamp[bone] != envMultiNow) {
            PSMTXConcat(MtxTop[nMesh + bone], MtxTop[nMesh + nObj + nObj * Meshno + bone], tmp);
            PSMTXConcat(MtxTop[Meshno], tmp, envMultiMtx[bone]);
            EnvBoneNrmBuild(envMultiMtx[bone], envMultiInv[bone]);
            envMultiStamp[bone] = envMultiNow;
        }
        *outMtx = envMultiMtx[bone];
        *outInv = envMultiInv[bone];
    } else {
        PSMTXConcat(MtxTop[nMesh + bone], MtxTop[nMesh + nObj + nObj * Meshno + bone], tmp);
        PSMTXConcat(MtxTop[Meshno], tmp, fbMtx);
        EnvBoneNrmBuild(fbMtx, fbInv);
        *outMtx = fbMtx;
        *outInv = fbInv;
    }
}

void InitEnvelope(HSFDATA *arg0) {
    HSFBUFFER *spC;
    HSFBUFFER *sp8;
    HSFMATRIX *temp_r28;
    HSFOBJECT *var_r31;
    HSFSKELETON *var_r30;
    Mtx sp10;
    s32 i;
    s32 j;

    if (arg0 == NULL) {
        return;
    }
    if (arg0->cenvNum != 0) {
        var_r31 = arg0->object;
        for (Meshcnt = i = 0; i < arg0->objectNum; i++, var_r31++) {
            if (var_r31->type == 2) {
                if (var_r31->mesh.vtxtop) {
                    spC = var_r31->mesh.vertex;
                    sp8 = var_r31->mesh.normal;
                    Meshcnt++;
                } else {
                    continue;
                }
            }
            var_r30 = arg0->skeleton;
            for (j = 0; j < arg0->skeletonNum; j++, var_r30++) {
                if (strcmp(var_r31->name, var_r30->name) == 0) {
                    var_r31->mesh.base.pos.x = var_r30->transform.pos.x;
                    var_r31->mesh.base.pos.y = var_r30->transform.pos.y;
                    var_r31->mesh.base.pos.z = var_r30->transform.pos.z;
                    var_r31->mesh.base.rot.x = var_r30->transform.rot.x;
                    var_r31->mesh.base.rot.y = var_r30->transform.rot.y;
                    var_r31->mesh.base.rot.z = var_r30->transform.rot.z;
                    var_r31->mesh.base.scale.x = var_r30->transform.scale.x;
                    var_r31->mesh.base.scale.y = var_r30->transform.scale.y;
                    var_r31->mesh.base.scale.z = var_r30->transform.scale.z;
                }
            }
            var_r31->mesh.curr.pos.x = var_r31->mesh.base.pos.x;
            var_r31->mesh.curr.pos.y = var_r31->mesh.base.pos.y;
            var_r31->mesh.curr.pos.z = var_r31->mesh.base.pos.z;
            var_r31->mesh.curr.rot.x = var_r31->mesh.base.rot.x;
            var_r31->mesh.curr.rot.y = var_r31->mesh.base.rot.y;
            var_r31->mesh.curr.rot.z = var_r31->mesh.base.rot.z;
            var_r31->mesh.curr.scale.x = var_r31->mesh.base.scale.x;
            var_r31->mesh.curr.scale.y = var_r31->mesh.base.scale.y;
            var_r31->mesh.curr.scale.z = var_r31->mesh.base.scale.z;
        }
        CurHsf = arg0;
        objtop = arg0->object;
        temp_r28 = CurHsf->matrix;
        if (temp_r28 == NULL || temp_r28->data == NULL || arg0->root == NULL) {
            return;
        }
        MtxTop = temp_r28->data;
        nObj = temp_r28->count;
        nMesh = temp_r28->base_idx;
        PSMTXIdentity(sp10);
        SetMtx(arg0->root, sp10);
        SetRevMtx();
    }
}

static void SetEnvelopMtx(HSFOBJECT *arg0, HSFOBJECT *arg1, Mtx arg2) {
    Mtx sp6C;
    Mtx sp3C;
    Mtx spC;
    s32 var_r29;
    s32 i;

    MTXTrans(spC, arg1->mesh.curr.pos.x, arg1->mesh.curr.pos.y, arg1->mesh.curr.pos.z);
    MTXConcat(arg2, spC, sp3C);
    if (arg1->mesh.curr.rot.z) {
        MTXRotRad(sp6C, 'z', MTXDegToRad(arg1->mesh.curr.rot.z));
        MTXConcat(sp3C, sp6C, sp3C);
    }
    if (arg1->mesh.curr.rot.y) {
        MTXRotRad(sp6C, 'y', MTXDegToRad(arg1->mesh.curr.rot.y));
        MTXConcat(sp3C, sp6C, sp3C);
    }
    if (arg1->mesh.curr.rot.x) {
        MTXRotRad(sp6C, 'x', MTXDegToRad(arg1->mesh.curr.rot.x));
        MTXConcat(sp3C, sp6C, sp3C);
    }
    if (arg1->mesh.curr.scale.x != 1.0f) {
        sp3C[0][0] *= arg1->mesh.curr.scale.x;
        sp3C[1][0] *= arg1->mesh.curr.scale.x;
        sp3C[2][0] *= arg1->mesh.curr.scale.x;
    }
    if (arg1->mesh.curr.scale.y != 1.0f) {
        sp3C[0][1] *= arg1->mesh.curr.scale.y;
        sp3C[1][1] *= arg1->mesh.curr.scale.y;
        sp3C[2][1] *= arg1->mesh.curr.scale.y;
    }
    if (arg1->mesh.curr.scale.z != 1.0f) {
        sp3C[0][2] *= arg1->mesh.curr.scale.z;
        sp3C[1][2] *= arg1->mesh.curr.scale.z;
        sp3C[2][2] *= arg1->mesh.curr.scale.z;
    }
    var_r29 = arg1 - arg0;
    MTXCopy(sp3C, MtxTop[nMesh + var_r29]);
    for (i = 0; i < arg1->mesh.childrenCount; i++) {
        SetEnvelopMtx(arg0, arg1->mesh.children[i], sp3C);
    }
}

void EnvelopeProc(HSFDATA *arg0) {
    HSFMATRIX *temp_r31;
    HSFOBJECT *temp_r29;
    Mtx sp8;

    if (arg0 == NULL || arg0->matrix == NULL || arg0->matrix->data == NULL || arg0->root == NULL || arg0->object == NULL) {
        return;
    }
    CurHsf = arg0;
    temp_r31 = CurHsf->matrix;
    MtxTop = temp_r31->data;
    nObj = temp_r31->count;
    nMesh = temp_r31->base_idx;
    temp_r29 = arg0->root;
    MTXIdentity(sp8);
    SetEnvelopMtx(arg0->object, temp_r29, sp8);
    SetEnvelopMain(arg0);
}

void InitVtxParm(HSFDATA *arg0) {
    HSFOBJECT *var_r31;
    s32 i;

    if (arg0 == NULL || arg0->object == NULL) {
        return;
    }
    var_r31 = arg0->object;
    for (i = 0; i < arg0->objectNum; i++, var_r31++) {
        if (var_r31->type == 2) {
            var_r31->mesh.writeNum = 0;
        }
    }
}

static void SetEnvelopMain(HSFDATA *arg0) {
    void *sp10;
    void *spC;
    void *sp8;
    HSFBUFFER *temp_r28;
    HSFBUFFER *temp_r30;
    HSFOBJECT *var_r31;
    s32 i;
    s32 j;
    HSFCENV *var_r25;

    var_r31 = arg0->object;
    for (Meshno = i = 0; i < arg0->objectNum; i++, var_r31++) {
        if (var_r31->type == 2) {
            MTXInverse(MtxTop[&var_r31[nMesh] - arg0->object], MtxTop[Meshno]);
            temp_r30 = var_r31->mesh.vertex;
            temp_r28 = var_r31->mesh.normal;
            if (var_r31->mesh.cenvNum != 0 && var_r31->mesh.cenv != NULL
                && temp_r30 != NULL && temp_r30->data != NULL
                && temp_r28 != NULL && temp_r28->data != NULL) {
                if (var_r31->mesh.writeNum != 0) {
                    Vertextop = temp_r30->data;
                } else {
                    Vertextop = (Vec*)var_r31->mesh.vtxtop;
                }
                vtxenv = temp_r30->data;
                normtop = (Vec*)var_r31->mesh.normtop;
                normenv = temp_r28->data;
                if (Vertextop != NULL && normtop != NULL) {
                    var_r25 = var_r31->mesh.cenv;
                    for (j = 0; j < var_r31->mesh.cenvNum; j++, var_r25++) {
                        SetEnvelop(var_r25);
                    }
                    sp10 = temp_r30->data;
                    spC = (Vec*)var_r31->mesh.vtxtop;
                    sp8 = temp_r30->data;
                    DCStoreRangeNoSync(normenv, temp_r28->count * sizeof(Vec));
                    DCStoreRangeNoSync(vtxenv, temp_r30->count * sizeof(Vec));
                }
            }
            Meshno++;
        }
    }
}

static void SetEnvelop(HSFCENV *arg0) {
    Vec sp44;
    Vec sp38;
    Vec sp2C;
    Vec sp20;
    Vec p1;
    Vec p2;
    Vec n1;
    Vec n2;
    Vec nOut;
    u32 spC;
    u32 sp8;
    HSFCENVDUAL *var_r20;
    HSFCENVDUALWEIGHT *var_r30;
    HSFCENVMULTI *var_r19;
    HSFCENVMULTIWEIGHT *var_r25;
    HSFCENVSINGLE *var_r27;
    Vec *temp_r22;
    Vec *temp_r26;
    Vec *temp_r28;
    Vec *temp_r31;
    float w1;
    float w2;
    float lenSq;
    MtxPtr mtx1;
    MtxPtr inv1;
    MtxPtr mtx2;
    MtxPtr inv2;
    s32 temp_r18;
    s32 temp_r21;
    s32 i;
    s32 j;
    s32 k;
    Mtx sp1A0;
    Mtx sp170;
    Mtx sp140;
    Mtx sp110;
    Mtx spB0;
    Mtx sp80;

    if (++envMultiNow == 0) {
        memset(envMultiStamp, 0, sizeof(envMultiStamp));
        envMultiNow = 1;
    }
    var_r27 = arg0->singleData;
    for (i = 0; i < arg0->singleCount; i++, var_r27++) {
        temp_r18 = var_r27->normal;
        temp_r21 = var_r27->pos;
        temp_r28 = &vtxenv[temp_r21];
        temp_r31 = &Vertextop[temp_r21];
        temp_r22 = &normenv[temp_r18];
        temp_r26 = &normtop[temp_r18];
        EnvBoneGet(var_r27->target, &mtx1, &inv1, sp1A0, sp170);
        if (var_r27->posNum == 1) {
            PSMTXMultVec(mtx1, temp_r31, temp_r28);
            if (var_r27->normalNum != 0) {
                PSMTXMultVec(inv1, temp_r26, temp_r22);
            }
        } else if (var_r27->posNum <= 6) {
            if (var_r27->posNum != 0) {
                PSMTXMultVecArray(mtx1, temp_r31, temp_r28, var_r27->posNum);
            }
            if (var_r27->normalNum != 0) {
                PSMTXMultVecArray(inv1, temp_r26, temp_r22, var_r27->normalNum);
            }
        } else {
            PSMTXReorder(mtx1, (ROMtxPtr) sp140);
            PSMTXROMultVecArray((ROMtxPtr) sp140, temp_r31, temp_r28, var_r27->posNum);
            if (var_r27->normalNum != 0) {
                PSMTXReorder(inv1, (ROMtxPtr) sp110);
                PSMTXROMultVecArray((ROMtxPtr) sp110, temp_r26, temp_r22, var_r27->normalNum);
            }
        }
    }
    var_r20 = arg0->dualData;
    for (i = 0; i < arg0->dualCount; i++, var_r20++) {
        spC = var_r20->target1;
        sp8 = var_r20->target2;
        EnvBoneGet(spC, &mtx1, &inv1, sp1A0, sp170);
        EnvBoneGet(sp8, &mtx2, &inv2, spB0, sp80);
        var_r30 = var_r20->weight;
        for (j = 0; j < var_r20->weightNum; j++, var_r30++) {
            temp_r18 = var_r30->normal;
            temp_r21 = var_r30->pos;
            temp_r28 = &vtxenv[temp_r21];
            temp_r31 = &Vertextop[temp_r21];
            temp_r22 = &normenv[temp_r18];
            temp_r26 = &normtop[temp_r18];
            w1 = var_r30->weight;
            w2 = 1.0f - w1;
            for (k = 0; k < var_r30->posNum; k++) {
                PSMTXMultVec(mtx1, &temp_r31[k], &p1);
                PSMTXMultVec(mtx2, &temp_r31[k], &p2);
                temp_r28[k].x = p1.x * w1 + p2.x * w2;
                temp_r28[k].y = p1.y * w1 + p2.y * w2;
                temp_r28[k].z = p1.z * w1 + p2.z * w2;
            }
            for (k = 0; k < var_r30->normalNum; k++) {
                PSMTXMultVec(inv1, &temp_r26[k], &n1);
                PSMTXMultVec(inv2, &temp_r26[k], &n2);
                nOut.x = n1.x * w1 + n2.x * w2;
                nOut.y = n1.y * w1 + n2.y * w2;
                nOut.z = n1.z * w1 + n2.z * w2;
                lenSq = nOut.x * nOut.x + nOut.y * nOut.y + nOut.z * nOut.z;
                if (lenSq > 1e-8f) {
                    PSVECNormalize(&nOut, &temp_r22[k]);
                } else {
                    temp_r22[k] = nOut;
                }
            }
        }
    }
    var_r19 = arg0->multiData;
    for (i = 0; i < arg0->multiCount; i++, var_r19++) {
        var_r25 = var_r19->weight;
        temp_r18 = var_r19->normal;
        temp_r21 = var_r19->pos;
        temp_r28 = &vtxenv[temp_r21];
        temp_r31 = &Vertextop[temp_r21];
        temp_r22 = &normenv[temp_r18];
        temp_r26 = &normtop[temp_r18];
        sp38.x = sp38.y = sp38.z = 0.0f;
        sp20.x = sp20.y = sp20.z = 0.0f;
        for (j = 0; j < var_r19->weightNum; j++, var_r25++) {
            EnvBoneGet(var_r25->target, &mtx1, &inv1, sp1A0, sp170);
            PSMTXMultVec(mtx1, temp_r31, &sp44);
            PSMTXMultVec(inv1, temp_r26, &sp2C);
            sp44.x = var_r25->value * (sp44.x - temp_r31->x);
            sp44.y = var_r25->value * (sp44.y - temp_r31->y);
            sp44.z = var_r25->value * (sp44.z - temp_r31->z);
            VECAdd(&sp38, &sp44, &sp38);
            sp2C.x = var_r25->value * (sp2C.x - temp_r26->x);
            sp2C.y = var_r25->value * (sp2C.y - temp_r26->y);
            sp2C.z = var_r25->value * (sp2C.z - temp_r26->z);
            VECAdd(&sp20, &sp2C, &sp20);
        }
        temp_r28->x = temp_r31->x + sp38.x;
        temp_r28->y = temp_r31->y + sp38.y;
        temp_r28->z = temp_r31->z + sp38.z;
        temp_r22->x = temp_r26->x + sp20.x;
        temp_r22->y = temp_r26->y + sp20.y;
        temp_r22->z = temp_r26->z + sp20.z;
    }
    temp_r21 = arg0->vtxCount;
    temp_r28 = &vtxenv[temp_r21];
    temp_r31 = &Vertextop[temp_r21];
    for (i = 0; i < arg0->copyCount; i++, temp_r28++, temp_r31++) {
        temp_r28->x = temp_r31->x;
        temp_r28->y = temp_r31->y;
        temp_r28->z = temp_r31->z;
    }
}

static void SetMtx(HSFOBJECT *arg0, Mtx arg1) {
    HSFSKELETON *temp_r3;
    Mtx spFC;
    Mtx spCC;
    Mtx sp9C;
    s32 temp_r25;
    s32 i;

    temp_r3 = SearchSklenton(arg0->name);
    if (temp_r3) {
        arg0->mesh.base.pos.x = temp_r3->transform.pos.x;
        arg0->mesh.base.pos.y = temp_r3->transform.pos.y;
        arg0->mesh.base.pos.z = temp_r3->transform.pos.z;
        arg0->mesh.base.rot.x = temp_r3->transform.rot.x;
        arg0->mesh.base.rot.y = temp_r3->transform.rot.y;
        arg0->mesh.base.rot.z = temp_r3->transform.rot.z;
        arg0->mesh.base.scale.x = temp_r3->transform.scale.x;
        arg0->mesh.base.scale.y = temp_r3->transform.scale.y;
        arg0->mesh.base.scale.z = temp_r3->transform.scale.z;
    }
    MTXTrans(spFC, arg0->mesh.base.pos.x, arg0->mesh.base.pos.y, arg0->mesh.base.pos.z);
    MTXScale(spCC, arg0->mesh.base.scale.x, arg0->mesh.base.scale.y, arg0->mesh.base.scale.z);
    MTXConcat(arg1, spFC, spFC);
    MTXRotRad(sp9C, 'z', MTXDegToRad(arg0->mesh.base.rot.z));
    MTXConcat(spFC, sp9C, spFC);
    MTXRotRad(sp9C, 'y', MTXDegToRad(arg0->mesh.base.rot.y));
    MTXConcat(spFC, sp9C, spFC);
    MTXRotRad(sp9C, 'x', MTXDegToRad(arg0->mesh.base.rot.x));
    MTXConcat(spFC, sp9C, spFC);
    MTXConcat(spFC, spCC, spFC);
    temp_r25 = arg0 - objtop;
    MTXCopy(spFC, MtxTop[nMesh + temp_r25]);
    for (i = 0; i < arg0->mesh.childrenCount; i++) {
        SetMtx(arg0->mesh.children[i], spFC);
    }
}

static void SetRevMtx(void) {
    HSFOBJECT *var_r29;
    s32 var_r28;
    s32 i;
    s32 var_r30;
    Mtx sp38;
    Mtx sp8;

    var_r29 = CurHsf->object;
    for (var_r28 = i = 0; i < CurHsf->objectNum; i++, var_r29++) {
        if (var_r29->type == 2) {
            MTXCopy(MtxTop[nMesh + i], sp8);
            for (var_r30 = 0; var_r30 < CurHsf->objectNum; var_r30++) {
                MTXInverse(MtxTop[nMesh + var_r30], sp38);
                MTXConcat(sp38, sp8, MtxTop[nMesh + nObj + nObj * var_r28 + var_r30]);
            }
            MTXInverse(MtxTop[nMesh + i], sp8);
            var_r28++;
        }
    }
}

static HSFSKELETON *SearchSklenton(char *arg0) {
    HSFSKELETON *var_r31;
    s32 i;

    var_r31 = CurHsf->skeleton;
    for (i = 0; i < CurHsf->skeletonNum; i++, var_r31++) {
        if (strcmp(arg0, var_r31->name) == 0) {
            return var_r31;
        }
    }
    return NULL;
}
