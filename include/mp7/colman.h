#ifndef MP7_COLMAN_H
#define MP7_COLMAN_H

#include <dolphin.h>
#include "game/hu3d.h"

#define COLBODY_MAX 256
#define COLBODY_ATTR_ACTIVE (1 << 0)
#define COLBODY_ATTR_MESHCOL_OFF (1 << 1)
#define COLBODY_ATTR_BODYCOL_OFF (1 << 2)
#define COLBODY_ATTR_COL_OFF (1 << 4)

#define COLBODY_ATTR_RESET (1 << 24)

typedef struct ColNarrowParam_s {
    int paramA;
    int paramB;
    int type;
    HuVecF point;
    HuVecF normPos;
    int colResult;
} COL_NARROW_PARAM;

typedef struct ColBody_s COLBODY;

typedef int (*COL_NARROW_HOOK)(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
typedef void (*COL_CORRECT_HOOK)(COLBODY *body, void *user);


typedef struct ColAttrParam_s {
    int type;
    float speed;
    float yDeviate;
    float maxDot;
    u32 attr;
} COL_ATTRPARAM;


/* v17z220: COLBODY_PARAM and COLBODY now use MP6/MP7's layout (checked against MP7's
   ColMapActorParamSet/PosSet: param 0x30 bytes with bounce at +8, pos[] at +0x38, record 0x200
   bytes). The MP5 layout this port started from was 4 bytes shorter in the param and had no
   hitAttr, so every recompiled MP7 game that filled a param or wrote into the record put its hooks,
   user pointer and attr in the wrong fields (Fish and Cheeps, Mad Props, Sphere Factor...). */
typedef struct ColBodyParam_s {
    float height;
    float radius;
    float bounce;
    int paramA;
    int paramB;
    int type;
    u32 mask;
    COL_NARROW_HOOK narrowHook;
    COL_NARROW_HOOK narrowHook2;
    COL_CORRECT_HOOK colCorrectHook;
    void *user;
    u32 attr;
} COLBODY_PARAM;

typedef struct ColBodyPoint_s {
    HuVecF colOfs;
    HuVecF normal;
    u32 polyAttr;
    u16 meshNo;
    HSFOBJECT *obj;
    s16 faceNo;
} COLBODY_POINT;

struct ColBody_s {
    COLBODY_PARAM param;
    u32 groundAttr;
    u32 hitAttr;
    HuVecF pos[2];
    s16 colPointNum;
    COLBODY_POINT colPoint[9];
    HuVecF oldPos;
    HuVecF moveDir;
    u32 paramAttr;
    float colT;
    float oldColT;
    s32 colBit[(COLBODY_MAX+31)/32];
};

void ColInit(void);
void ColKill(void);
COLBODY *ColBodyGetRaw(int no);
void ColMapClear(void);
void ColMapInit(HU3DMODELID *mdlId, s16 mdlNum, int actorMax);
void ColMapMaskSet(int mdlNo, u32 mask);
u32 ColMapMaskGet(int mdlNo);
BOOL ColCylReset(void);
BOOL ColCylSet(void);
void ColMapKill(void);
BOOL ColMapInitCheck(void);
void ColDirtyClear(void);
void ColAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void ColAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
void ColBodyPosSet(HuVecF *pos, int no);
void ColBodyPosGet(HuVecF *pos, int no);
void ColBodyParamSet(COLBODY_PARAM *param, int no);
COLBODY *ColBodyGet(int no);
BOOL ColPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, HuVecF *outPos, u32 *outCode, int *outMdlNo, HSFOBJECT **outObj, int *outTriNo);
void ColBodyExec(void);

/* MP7 names (real functions in colman.c). Since v17z220 COLBODY is MP7's 0x200-byte record. */
COLBODY *ColMapActorGet(int no);
COLBODY *ColMapActorGetSafe(int no);
void ColMapActorParamSet(COLBODY_PARAM *param, int no);
void ColMapActorPosSet(HuVecF *pos, int no);
void ColMapActorPosGet(HuVecF *pos, int no);
void ColMapActorExec(void);
BOOL ColMapAltColSet(void);
BOOL ColMapAltColReset(void);
void ColMapAttrParamSet(COL_ATTRPARAM *param, u32 polyAttr);
void ColMapAttrParamGet(COL_ATTRPARAM *param, u32 polyAttr);
BOOL ColMapPolyGet(HuVecF *pos1, HuVecF *pos2, u32 mask, HuVecF *outPos, u32 *outCode, int *outMdlNo, HSFOBJECT **outObj, int *outTriNo);

#endif