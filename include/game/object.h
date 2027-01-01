#ifndef _GAME_OBJECT_H
#define _GAME_OBJECT_H
#include "version.h"

#include "types.h"
#include "dolphin.h"
#include "game/process.h"
#include "game/dvd.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef near
#undef far
#undef small
#undef min
#undef max
#undef grp1
#undef grp2
#undef grp3
#undef grp4
#undef rad1
#undef rad2
#endif

#define OM_DLL_MAX 20

#define DLL(name) DLL_##name,

typedef enum omOvl_e {
    DLL_NONE = -1,
    #include "ovl_table.h"
    DLL_MAX
} OMOVL;

#undef DLL

#define OM_STAT_DELETED 0x1
#define OM_STAT_DISABLED 0x2
#define OM_STAT_ACTIVE 0x4
#define OM_STAT_PAUSED 0x10
#define OM_STAT_NOPAUSE 0x20
#define OM_STAT_MODEL_PAUSED 0x100
#define OM_STAT_MODELPAUSE OM_STAT_MODEL_PAUSED

#define OM_GRP_NONE (-1)

#define OM_GET_WORK_PTR(object, type) ((type *)(&((object)->work[0])))
#define OM_GET_DATA_PTR(object, type) ((type *)(((object)->data)))
#define omObjGetWork(object, type) OM_GET_WORK_PTR(object, type)
#define omObjGetDataAs(object, type) OM_GET_DATA_PTR(object, type)

struct om_obj_data;
typedef struct om_obj_data omObjData;
typedef struct om_obj_data OMOBJ;

typedef void (*omObjFunc)(struct om_obj_data *);
typedef omObjFunc OMOBJFUNC;

typedef struct om_ovl_his_data {
    union {
        OMOVL overlay;
        OMOVL ovl;
    };
    union {
        s32 event;
        s32 evtno;
    };
    s32 stat;
} omOvlHisData;
typedef omOvlHisData OMOVLHIS;

struct om_obj_data {
    u16 stat;
    union {
        s16 next_idx_alloc;
        s16 objNext;
    };
    s16 prio;
    s16 prev;
    s16 next;
    union {
        s16 next_idx;
        s16 nextNo;
    };
    union {
        s16 group;
        s16 grpNo;
    };
    union {
        u16 group_idx;
        u16 memberNo;
    };
    union {
        uintptr_t unk10;
        uintptr_t mode;
    };
    union {
        omObjFunc func;
        OMOBJFUNC objFunc;
    };
    Vec trans;
    Vec rot;
    Vec scale;
    u16 mdlcnt;
    union {
        s16 *model;
        s16 *mdlId;
    };
    u16 mtncnt;
    union {
        s16 *motion;
        s16 *mtnId;
    };
    uintptr_t work[4];
    void *data;
#ifdef TARGET_PC
    u32 ppc_obj_addr;
    u32 ppc_func_id;
#endif
};

typedef struct om_dll_data {
    char *name;
#ifdef _WIN32
    HMODULE hModule;
#elif defined(__linux__) || defined(__APPLE__) || defined(__ANDROID__)
    void *handle;
#else
    OSModuleHeader *module;
    void *bss;
    s32 ret;
#endif
} omDllData;

void omMasterInit(s32 prio, FileListEntry *ovl_list, s32 ovl_count, OMOVL start_ovl);
void omOvlCallEx(OMOVL overlay, s16 arg2, s32 event, s32 stat);
void omOvlGotoEx(OMOVL overlay, s16 arg2, s32 event, s32 stat);
void omOvlReturnEx(s16 level, s16 arg2);
void omOvlKill(s16 arg);
void omOvlHisChg(s32 level, OMOVL overlay, s32 event, s32 stat);
omOvlHisData *omOvlHisGet(s32 level);
Process *omInitObjMan(s16 max_objs, s32 prio);
void omDestroyObjMan(void);
omObjData *omAddObjEx(Process *objman_process, s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, omObjFunc func);
void omAddMember(Process *objman_process, u16 group, omObjData *object);
void omDelObjEx(Process *objman_process, omObjData *object);
void omDelMember(Process *objman_process, omObjData *object);
void omMakeGroupEx(Process *objman_process, u16 group, u16 max_objs);
omObjData **omGetGroupMemberListEx(Process *objman_process, s16 group);
void omSetStatBit(omObjData *obj, u16 stat);
void omResetStatBit(omObjData *obj, u16 stat);
void omSetTra(omObjData *obj, float x, float y, float z);
void omSetRot(omObjData *obj, float x, float y, float z);
void omSetSca(omObjData *obj, float x, float y, float z);
void omMain(void);
void omAllPause(BOOL pause);
char omPauseChk(void);
OMOVL omCurrentOvlGet(void);
BOOL omMp7OvlNow(void);

void omDLLDBGOut(void);
void omDLLInit(FileListEntry *ovl_list);
s32 omDLLStart(s16 overlay, s16 flag);
void omDLLNumEnd(s16 overlay, s16 flag);
void omDLLEnd(s16 dllno, s16 flag);
omDllData *omDLLLink(omDllData **dll_ptr, s16 overlay, s16 flag);
void omDLLUnlink(omDllData *dll_ptr, s16 flag);
s32 omDLLSearch(s16 overlay);
void omDLLInfoDump(OSModuleInfo *module);
void omDLLHeaderDump(OSModuleHeader *module);

void omOutView(omObjData *object);
void omOutViewMulti(omObjData *object);
void omSystemKeyCheckSetup(Process *objman);
void omSystemKeyCheck(omObjData *object);
void omSysPauseEnable(u8 flag);
void omSysPauseCtrl(s16 flag);

SHARED_SYM extern omObjData *omDBGSysKeyObj;
SHARED_SYM extern Process *omwatchproc;
SHARED_SYM extern OMOVL omnextovl;
SHARED_SYM extern OMOVL omcurovl;
SHARED_SYM extern s32 omcurdll;
SHARED_SYM extern s32 omovlhisidx;
SHARED_SYM extern s32 omovlevtno;
SHARED_SYM extern s32 omnextovlevtno;
SHARED_SYM extern u32 omovlstat;
SHARED_SYM extern char omUPauseFlag;
SHARED_SYM extern s16 omSysExitReq;
SHARED_SYM extern s16 omdispinfo;
SHARED_SYM extern u8 omSysPauseEnableFlag;
SHARED_SYM extern OMOVL omprevovl;

SHARED_SYM extern omDllData *omDLLinfoTbl[OM_DLL_MAX];

SHARED_SYM extern Vec CRot;
SHARED_SYM extern Vec Center;
SHARED_SYM extern float CZoom;
SHARED_SYM extern Vec CRotM[16];
SHARED_SYM extern Vec CenterM[16];
SHARED_SYM extern float CZoomM[16];
SHARED_SYM extern s16 omDBGMenuButton;

#endif
