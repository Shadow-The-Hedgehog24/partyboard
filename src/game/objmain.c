#include <stdio.h>
#include "game/audio.h"
#include "game/msm.h"
#include "game/wipe.h"
#include "mp7/mp7charmap.h"
#include "game/chrman.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/dvd.h"
#include <game/sprite.h>
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/minigame_seq.h"
#include "game/window.h"

static BOOL
omMp7OvlCheck(OMOVL ovl); /* v17z223 */
static const char*
omLoadingLabelGet(OMOVL ovl);
static BOOL
omAudioActiveCheck(void);

#define OM_OVL_HIS_MAX 16
#define OM_MAX_GROUPS 10

typedef struct om_obj_group {
    u16 next_idx;
    u16 max_objs;
    u16 num_objs;
    u16* next;
    OMOBJ** obj;
} omObjGroup;

typedef struct om_obj_man {
    s16 max_objs;
    s16 num_objs;
    s16 next_idx;
    s16 obj_last;
    s16 obj_first;
    s16 unkA;
    OMOBJ* obj;
    omObjGroup* group;
} omObjMan;

OMOBJ* omDBGSysKeyObj;
HUPROCESS* omwatchproc;
OMOVL omnextovl;
SHARED_SYM OMOVL omcurovl;
s32 omcurdll;
SHARED_SYM s32 omovlhisidx;
SHARED_SYM s32 omovlevtno;
s32 omnextovlevtno;
SHARED_SYM u32 omovlstat;
static s32 omnextovlstat;
char omUPauseFlag;
SHARED_SYM s16 omSysExitReq;
s16 omdispinfo;

#ifdef TARGET_PC
OMOVL pcOvlToKill = DLL_NONE;
s16 pcOvlKillArg = 0;
#endif

static omOvlHisData omovlhis[OM_OVL_HIS_MAX];

u8 omSysPauseEnableFlag = TRUE;
OMOVL omprevovl = DLL_NONE;

static void
omWatchOverlayProc(void);
static void
omInsertObj(HUPROCESS* objman_process, OMOBJ* object);

void
omMasterInit(s32 prio, FileListEntry* ovl_list, s32 ovl_count, OMOVL start_ovl)
{
    omDLLInit(ovl_list);
    omwatchproc = HuPrcCreate(omWatchOverlayProc, prio, 8192, 0);
    HuPrcSetStat(omwatchproc, 12);
    omcurovl = DLL_NONE;
    omovlhisidx = -1;
    omOvlCallEx(start_ovl, 1, 0, 0);
    omDBGSysKeyObj = NULL;
    omSysPauseEnable(TRUE);
}

static void
omWatchOverlayProc(void)
{
    while (1) {
        if (omcurovl == DLL_NONE) {
#ifdef TARGET_PC
            if (pcOvlToKill >= 0) {
                omDLLNumEnd(pcOvlToKill, pcOvlKillArg);
                pcOvlToKill = DLL_NONE;
            }
#endif
            if (omnextovl >= 0 && fadeStat == 0) {
                HuPrcSleep(0);
                OSReport("++++++++++++++++++++ Start New OVL %d (EVT:%d STAT:0x%08x) ++++++++++++++++++\n", omnextovl, omnextovlevtno, omnextovlstat);
#ifdef DEBUG_MEM_AUDIT
                HuMemHeapDump(HuMemHeapPtrGet(HEAP_HEAP), -1);
                HuMemHeapDump(HuMemHeapPtrGet(HEAP_MODEL), -1);
                HuMemHeapDump(HuMemHeapPtrGet(HEAP_DVD), -1);
                OSReport("objman>Used Memory Size:%08x\n", HuMemUsedMallocSizeGet(HEAP_HEAP));
                OSReport("objman>Used Memory Cnt:%d\n", HuMemUsedMallocBlockGet(HEAP_HEAP));
                {
                    char tag[16];

                    sprintf(tag, "ovl%d", omnextovl);
                    HuMemReport(tag); /* v17z411 */
                }
#endif
                {
                    const char* loadLabel = omLoadingLabelGet(omnextovl);
                    if (loadLabel != NULL) {
                        BOOL keepInstMus = (omprevovl == DLL_instdll);
                        WipeLoadingSet(1, loadLabel);
                        if (!keepInstMus && omAudioActiveCheck()) {
                            s32 waitF;
                            HuAudFadeOut(150);
                            msmStreamStopAll(150);
                            for (waitF = 0; waitF < 9; waitF++) {
                                HuPrcVSleep();
                            }
                        }
                        else {
                            HuPrcVSleep();
                            HuPrcVSleep();
                        }
                    }
                }
                OSReport("objman>Init esp\n");
                espInit();
                OSReport("objman>Call objectsetup\n");
                HuAudSndCharGrpSet(omnextovl);
                HuAudDllSndGrpSet(omnextovl);
                omcurovl = omnextovl;
                omovlevtno = omnextovlevtno;
                omovlstat = omnextovlstat;
                omnextovl = DLL_NONE;
                if (_CheckFlag(FLAG_ID_MAKE(1, 12))) {
                    MGSeqPracticeInit();
                }
                omSysPauseEnable(TRUE);
                Mp7CharMapInit(omcurovl, omMp7OvlCheck(omcurovl)); /* v17z223 */
                omcurdll = omDLLStart(omcurovl, 0);
                OSReport("objman>ObjectSetup end\n");
                if (omcurovl != DLL_NONE) {
                    goto watch_child;
                }
                else {
                    continue;
                }
            }
            else {
                HuPrcVSleep();
            }
        }
        else {
        watch_child:
            HuPrcChildWatch();
        }
    }
}

void
omOvlCallEx(OMOVL overlay, s16 arg2, s32 event, s32 stat)
{
    OSReport("objman>Call New Ovl %d(%d)\n", overlay, arg2);
    if (omovlhisidx >= OM_OVL_HIS_MAX - 1) {
        OSReport("objman>OVL Call over error\n");
        return;
    }
    omovlhis[++omovlhisidx].ovl = overlay;
    omovlhis[omovlhisidx].evtno = event;
    omovlhis[omovlhisidx].stat = stat;

    omOvlGotoEx(overlay, arg2, event, stat);
}

void
omOvlGotoEx(OMOVL overlay, s16 arg2, s32 event, s32 stat)
{
    omprevovl = omcurovl;
    if (omcurovl >= 0) {
        omOvlKill(arg2);
    }
    omnextovl = overlay;
    omnextovlevtno = event;
    omnextovlstat = stat;
}

void
omOvlReturnEx(s16 level, s16 arg2)
{
    omovlhisidx -= level;
    OSReport("objman>Ovl Return %d=%d(%d)\n", level, omovlhisidx, arg2);
    if (omovlhisidx < 0) {
        OSReport("objman>OVL under error\n");
        omovlhisidx = 0;
    }
    omOvlGotoEx(omovlhis[omovlhisidx].ovl, arg2, omovlhis[omovlhisidx].evtno, omovlhis[omovlhisidx].stat);
}

void
omOvlKill(s16 arg)
{
    CharModelKill(-1);
    MGSeqKillAll();
    Hu3DAllKill();
    HuWinAllKill();
    HuSprClose();
    HuPrcChildKill(omwatchproc);
    HuMemDirectFreeNum(HEAP_HEAP, HU_MEMNUM_OVL);
    HuDataDirCloseNum(HU_MEMNUM_OVL);
    HuDataMp7CacheClear(); /* v17z219 */
    HuMemDirectFreeNum(HEAP_DVD, HU_MEMNUM_OVL);
    HuMemDirectFreeNum(HEAP_MODEL, HU_MEMNUM_OVL);
    HuPadRumbleAllStop();
    HuAudFXListnerKill();
    OSReport("OvlKill %d\n", arg);
    omSysExitReq = FALSE;
#ifdef TARGET_PC
    // this function is called from the DLL, we can't kill it directly here
    pcOvlToKill = omcurovl;
    pcOvlKillArg = arg;
#else
    omDLLNumEnd(omcurovl, arg);
#endif
    omcurovl = DLL_NONE;
    omDBGSysKeyObj = NULL;
}

void
omOvlHisChg(s32 level, OMOVL overlay, s32 event, s32 stat)
{
    OMOVLHIS* history;
    if (omovlhisidx - level < 0 || omovlhisidx - level >= OM_OVL_HIS_MAX) {
        OSReport("objman> omOvlHisChg: overlay 実行履歴の範囲外を変更しようとしました\n");
        return;
    }
    history = &omovlhis[omovlhisidx - level];
    history->ovl = overlay;
    history->evtno = event;
    history->stat = stat;
}

OMOVLHIS*
omOvlHisGet(s32 level)
{
    if (omovlhisidx - level < 0 || omovlhisidx - level >= OM_OVL_HIS_MAX) {
        OSReport("objman> omOvlHisGet: overlay 実行履歴の範囲外を参照しようとしました\n");
        return NULL;
    }
    return &omovlhis[omovlhisidx - level];
}

/* v17z188: TRUE for the ported Mario Party 7 minigames (dll/m7NNdll.rel) */
extern FileListEntry _ovltbl[];
static BOOL
omMp7OvlCheck(OMOVL ovl)
{
    char* name;
    if (ovl < 0 || ovl >= DLL_MAX) {
        return FALSE;
    }
    name = _ovltbl[ovl].name;
    if (name == NULL) {
        return FALSE;
    }
    return name[0] == 'd' && name[1] == 'l' && name[2] == 'l' && name[3] == '/' && name[4] == 'm' && (name[5] == '7' || name[5] == '5' || name[5] == '6') && name[6] >= '0' && name[6] <= '9';
}

/* v17z204: TRUE while a ported Mario Party 7 minigame overlay runs (hsfmotion.c) */
BOOL
omMp7OvlNow(void)
{
    return omMp7OvlCheck(omcurovl);
}

/* Heavy overlays that show the zero-heap loading indicator during synchronous load */
static const char*
omLoadingLabelGet(OMOVL ovl)
{
    char* name;

    if (ovl < 0 || ovl >= DLL_MAX) {
        return NULL;
    }
    name = _ovltbl[ovl].name;
    if (name == NULL) {
        return NULL;
    }
    if (name[0] != 'd' || name[1] != 'l' || name[2] != 'l' || name[3] != '/') {
        return NULL;
    }
    if (name[4] == 'w' && name[5] == '0' && name[6] >= '1' && name[6] <= '6') {
        return "LOADING BOARD";
    }
    if (name[4] == 'm' && name[5] == 'e' && name[6] == 'n' && name[7] == 't') {
        return "LOADING MENU";
    }
    if (name[4] == 'm' && name[5] >= '1' && name[5] <= '7' && name[6] >= '0' && name[6] <= '9') {
        return "NOW LOADING...";
    }
    return NULL;
}

static BOOL
omAudioActiveCheck(void)
{
    s32 i;

    if (msmMusGetNumPlay(FALSE) != 0) {
        return TRUE;
    }
    for (i = 0; i < 4; i++) {
        if (msmStreamGetStatus(i) != MSM_STREAM_DONE) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Recompiled MP1/MP2/MP3/MP5/MP6/MP7 minigames use deep frames in omMain and need a 64 KB stack */
static BOOL
omBigStackOvlCheck(OMOVL ovl)
{
    char* name;
    if (ovl < 0 || ovl >= DLL_MAX) {
        return FALSE;
    }
    name = _ovltbl[ovl].name;
    if (name == NULL) {
        return FALSE;
    }
    return name[0] == 'd' && name[1] == 'l' && name[2] == 'l' && name[3] == '/' && name[4] == 'm' && (name[5] == '1' || name[5] == '2' || name[5] == '3' || name[5] == '5' || name[5] == '6' || name[5] == '7') && name[6] >= '0' && name[6] <= '9';
}

HUPROCESS*
omInitObjMan(s16 max_objs, s32 prio)
{
    omObjGroup* group_all;
    OMOBJ* obj_all;
    OMOBJ* obj;
    s32 i;
    omObjMan* objman;
    HUPROCESS* process;
    OSReport("objman>InitObjMan start\n");
    max_objs += 2;
    omSysExitReq = FALSE;
    process = NULL;
    if (omBigStackOvlCheck(omcurovl)) {
        /* v17z188: recompiled MP7 minigame code uses 550-1100 bytes of stack per call, so the
           object functions overflow omMain's 16 KB stack into its own HUPROCESS block, which
           sits right under the stack (Bubble Brawl: process list overwritten, freeze in
           HuPrcCall). MP7 minigames get 64 KB, falling back to smaller if memory is short. */
        process = HuPrcChildCreate(omMain, prio, 0x10000, 0, omwatchproc);
        if (!process) {
            process = HuPrcChildCreate(omMain, prio, 0x8000, 0, omwatchproc);
        }
        OSReport("objman>MP7 omMain stack %s\n", process ? "big" : "16 KB");
    }
    if (!process) {
        process = HuPrcChildCreate(omMain, prio, 16384, 0, omwatchproc);
    }
    if (!process) {
        OSReport("objman>InitObjMan process alloc failed\n");
        return NULL;
    }
    HuPrcSetStat(process, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    objman = HuMemDirectMallocNum(HEAP_HEAP, sizeof(omObjMan), HU_MEMNUM_OVL);
    obj_all = HuMemDirectMallocNum(HEAP_HEAP, max_objs * sizeof(OMOBJ), HU_MEMNUM_OVL);
    group_all = HuMemDirectMallocNum(HEAP_HEAP, OM_MAX_GROUPS * sizeof(omObjGroup), HU_MEMNUM_OVL);
    if (!objman || !obj_all || !group_all) {
        OSReport("objman>InitObjMan memory alloc failed\n");
        if (group_all) {
            HuMemDirectFree(group_all);
        }
        if (obj_all) {
            HuMemDirectFree(obj_all);
        }
        if (objman) {
            HuMemDirectFree(objman);
        }
        HuPrcKill(process);
        return NULL;
    }
    objman->max_objs = max_objs;
    process->user_data = objman;
    process->dtor = omDestroyObjMan;
    objman->num_objs = 0;
    objman->next_idx = 0;
    objman->obj_last = -1;
    objman->obj_first = -1;
    objman->obj = obj_all;
    objman->group = group_all;
    for (i = 0; i < max_objs; i++) {
        obj = &obj_all[i];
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
    for (i = 0; i < OM_MAX_GROUPS; i++) {
        group_all[i].max_objs = 0;
        group_all[i].num_objs = 0;
        group_all[i].next_idx = 0;
        group_all[i].obj = NULL;
        group_all[i].next = NULL;
    }
    OSReport("objman>InitObjMan end\n");
    omUPauseFlag = FALSE;
    HuPrcAllUPause(0);
    return process;
}

void
omDestroyObjMan(void)
{
    HUPROCESS* process = HuPrcCurrentGet();
    omObjMan* objman = process ? process->user_data : NULL;
    if (objman != NULL) {
        objman->obj_last = -1;
    }
    OSReport("objman>Destory ObjMan\n");
}

OMOBJ*
omAddObjEx(HUPROCESS* objman_process, s16 prio, u16 mdlcnt, u16 mtncnt, s16 group, OMOBJFUNC func)
{
    s32 i;
    OMOBJ* object;
    s16 next_idx;
    omObjMan* objman;
    OMOBJ* obj_base;
    s16* mdl_id = NULL;
    s16* mtn_id = NULL;
    if (objman_process == NULL || objman_process->user_data == NULL) {
        return NULL;
    }
    objman = objman_process->user_data;
    obj_base = objman->obj;
    if (obj_base == NULL || objman->num_objs >= objman->max_objs || objman->next_idx < 0 || objman->next_idx >= objman->max_objs) {
        return NULL;
    }
    if (mdlcnt) {
        mdl_id = HuMemDirectMallocNum(HEAP_HEAP, mdlcnt * sizeof(s16), HU_MEMNUM_OVL);
        if (mdl_id == NULL) {
            return NULL;
        }
    }
    if (mtncnt) {
        mtn_id = HuMemDirectMallocNum(HEAP_HEAP, mtncnt * sizeof(s16), HU_MEMNUM_OVL);
        if (mtn_id == NULL) {
            if (mdl_id != NULL) {
                HuMemDirectFree(mdl_id);
            }
            return NULL;
        }
    }
    next_idx = objman->next_idx;
    object = &obj_base[next_idx];
    object->objNext = next_idx;
    object->prio = prio;
    omInsertObj(objman_process, object);
    if (mdlcnt) {
        object->mdlId = mdl_id;
        object->mdlcnt = mdlcnt;
        for (i = 0; i < mdlcnt; i++) {
            object->mdlId[i] = -1;
        }
    }
    else {
        object->mdlId = NULL;
        object->mdlcnt = 0;
    }
    if (mtncnt) {
        object->mtnId = mtn_id;
        object->mtncnt = mtncnt;
    }
    else {
        object->mtnId = NULL;
        object->mtncnt = 0;
    }
    object->grpNo = OM_GRP_NONE;
    object->memberNo = 0;
    if (group >= 0 && group < OM_MAX_GROUPS) {
        omAddMember(objman_process, group, object);
    }
    object->stat = OM_STAT_ACTIVE;
    object->mode = 0;
    object->objFunc = func;
    object->work[0] = object->work[1] = object->work[2] = object->work[3] = 0;
    objman->next_idx = object->nextNo;
    objman->num_objs++;
    omSetTra(object, 0.0f, 0.0f, 0.0f);
    omSetRot(object, 0.0f, 0.0f, 0.0f);
    omSetSca(object, 1.0f, 1.0f, 1.0f);
    return object;
}

static void
omInsertObj(HUPROCESS* objman_process, OMOBJ* object)
{
    OMOBJ* obj_new;
    omObjMan* objman = objman_process->user_data;
    OMOBJ* obj_all = objman->obj;
    s16 next_idx_alloc = object->objNext;
    s16 prio = object->prio;
    s16 obj_idx;
    s16 prev_idx;
    if (objman->obj_first == -1) {
        object->prev = -1;
        object->next = -1;
        objman->obj_first = next_idx_alloc;
        objman->obj_last = next_idx_alloc;
        (void)objman; // HACK for matching
        return;
    }
    for (obj_idx = objman->obj_first; obj_idx != -1; obj_idx = obj_new->next) {
        obj_new = &obj_all[obj_idx];
        if (obj_new->prio <= prio) {
            break;
        }
        prev_idx = obj_idx;
    }
    if (obj_idx != -1) {
        object->prev = obj_new->prev;
        object->next = obj_idx;
        if (obj_new->prev != -1) {
            obj_all[obj_new->prev].next = next_idx_alloc;
        }
        else {
            objman->obj_first = next_idx_alloc;
        }
        obj_new->prev = next_idx_alloc;
    }
    else {
        object->next = -1;
        object->prev = prev_idx;
        obj_new->next = next_idx_alloc;
        objman->obj_last = next_idx_alloc;
    }
}

void
omAddMember(HUPROCESS* objman_process, u16 group, OMOBJ* object)
{
    omObjMan* objman;
    omObjGroup* group_ptr;
    if (objman_process == NULL || objman_process->user_data == NULL || object == NULL || group >= OM_MAX_GROUPS) {
        return;
    }
    objman = objman_process->user_data;
    group_ptr = &objman->group[group];
    if (group_ptr->obj != NULL && group_ptr->next != NULL && group_ptr->num_objs < group_ptr->max_objs && group_ptr->next_idx < group_ptr->max_objs) {
        object->grpNo = group;
        object->memberNo = group_ptr->next_idx;
        group_ptr->obj[group_ptr->next_idx] = object;
        group_ptr->next_idx = group_ptr->next[group_ptr->next_idx];
        group_ptr->num_objs++;
    }
}

void
omDelObjEx(HUPROCESS* objman_process, OMOBJ* object)
{
    omObjMan* objman;
    OMOBJ* obj_all;
    s16 next_idx_alloc;
    if (objman_process == NULL || objman_process->user_data == NULL || object == NULL) {
        return;
    }
    objman = objman_process->user_data;
    obj_all = objman->obj;
    next_idx_alloc = object->objNext;
    if (objman->num_objs == 0 || (object->stat & OM_STAT_DELETED)) {
        return;
    }
    objman->num_objs--;
    if (object->grpNo >= 0) {
        omDelMember(objman_process, object);
    }
    if (object->mtnId != NULL) {
        HuMemDirectFree(object->mtnId);
        object->mtnId = NULL;
    }
    if (object->mdlId != NULL) {
        HuMemDirectFree(object->mdlId);
        object->mdlId = NULL;
    }
    if (object->data != NULL) {
        HuMemDirectFree(object->data);
        object->data = NULL;
    }
    object->stat = OM_STAT_DELETED;
    if (object->next >= 0) {
        obj_all[object->next].prev = object->prev;
    }
    if (object->prev >= 0) {
        obj_all[object->prev].next = object->next;
    }
    if (objman->num_objs != 0) {
        if (object->prev < 0) {
            objman->obj_first = (object->next >= 0) ? obj_all[object->next].objNext : -1;
        }
        if (object->next < 0) {
            objman->obj_last = (object->prev >= 0) ? obj_all[object->prev].objNext : -1;
        }
    }
    else {
        objman->obj_first = objman->obj_last = -1;
    }
    object->nextNo = objman->next_idx;
    objman->next_idx = next_idx_alloc;
}

void
omDelMember(HUPROCESS* objman_process, OMOBJ* object)
{
    if (objman_process == NULL || objman_process->user_data == NULL || object == NULL) {
        return;
    }
    if (object->grpNo >= 0 && object->grpNo < OM_MAX_GROUPS) {
        omObjMan* objman = objman_process->user_data;
        omObjGroup* group = &objman->group[object->grpNo];
        if (group->obj != NULL && group->next != NULL && object->memberNo < group->max_objs && group->num_objs > 0) {
            group->obj[object->memberNo] = NULL;
            group->next[object->memberNo] = group->next_idx;
            group->next_idx = object->memberNo;
            group->num_objs--;
        }
        object->grpNo = -1;
    }
}

void
omMakeGroupEx(HUPROCESS* objman_process, u16 group, u16 max_objs)
{
    s32 i;
    omObjMan* objman;
    omObjGroup* group_ptr;
    if (objman_process == NULL || objman_process->user_data == NULL || group >= OM_MAX_GROUPS) {
        return;
    }
    objman = objman_process->user_data;
    group_ptr = &objman->group[group];
    if (group_ptr->obj != NULL) {
        HuMemDirectFree(group_ptr->obj);
        group_ptr->obj = NULL;
    }
    if (group_ptr->next != NULL) {
        HuMemDirectFree(group_ptr->next);
        group_ptr->next = NULL;
    }
    group_ptr->next_idx = 0;
    group_ptr->max_objs = 0;
    group_ptr->num_objs = 0;
    if (max_objs == 0) {
        return;
    }
    group_ptr->obj = HuMemDirectMallocNum(HEAP_HEAP, max_objs * sizeof(OMOBJ*), HU_MEMNUM_OVL);
    group_ptr->next = HuMemDirectMallocNum(HEAP_HEAP, max_objs * sizeof(u16), HU_MEMNUM_OVL);
    if (group_ptr->obj == NULL || group_ptr->next == NULL) {
        if (group_ptr->obj != NULL) {
            HuMemDirectFree(group_ptr->obj);
            group_ptr->obj = NULL;
        }
        if (group_ptr->next != NULL) {
            HuMemDirectFree(group_ptr->next);
            group_ptr->next = NULL;
        }
        return;
    }
    group_ptr->max_objs = max_objs;
    for (i = 0; i < max_objs; i++) {
        group_ptr->obj[i] = NULL;
        group_ptr->next[i] = i + 1;
    }
}

OMOBJ**
omGetGroupMemberListEx(HUPROCESS* objman_process, s16 group)
{
    omObjMan* objman;
    if (objman_process == NULL || objman_process->user_data == NULL || group < 0 || group >= OM_MAX_GROUPS) {
        return NULL;
    }
    objman = objman_process->user_data;
    return objman->group[group].obj;
}

void
omSetStatBit(OMOBJ* obj, u16 stat)
{
    if (obj == NULL) {
        return;
    }
    obj->stat |= stat;
}

void
omResetStatBit(OMOBJ* obj, u16 stat)
{
    if (obj == NULL) {
        return;
    }
    obj->stat &= ~stat;
}

void
omSetTra(OMOBJ* obj, float x, float y, float z)
{
    if (obj == NULL) {
        return;
    }
    obj->trans.x = x;
    obj->trans.y = y;
    obj->trans.z = z;
}

void
omSetRot(OMOBJ* obj, float x, float y, float z)
{
    if (obj == NULL) {
        return;
    }
    obj->rot.x = x;
    obj->rot.y = y;
    obj->rot.z = z;
}

void
omSetSca(OMOBJ* obj, float x, float y, float z)
{
    if (obj == NULL) {
        return;
    }
    obj->scale.x = x;
    obj->scale.y = y;
    obj->scale.z = z;
}

#ifdef DEBUG_MP7_PERF
/* v17z288: MP7 minigame speed log. Kyle 12-14: Bubble Brawl, Catchy Tunes and Snow Ride run below full
   speed. Every 120 frames of an MP7 overlay: how many TV frames (VI) they took (120 = full speed),
   the time omMain's objects took per frame and the three slowest object functions (name them with
   mp7-minigames/tools/rel2func.py). One line every 2 seconds, so it costs nothing. */
#define MP7PERF_SLOTS 16
static struct {
    void (*func)(OMOBJ*);
    u32 ticks;
} mp7PerfSlot[MP7PERF_SLOTS];
static u32 mp7PerfFrames;
static u32 mp7PerfVi;
static u32 mp7PerfObjTicks;

static void
Mp7PerfAdd(void (*func)(OMOBJ*), u32 ticks)
{
    s32 i;
    for (i = 0; i < MP7PERF_SLOTS; i++) {
        if (mp7PerfSlot[i].func == func || mp7PerfSlot[i].func == NULL) {
            mp7PerfSlot[i].func = func;
            mp7PerfSlot[i].ticks += ticks;
            return;
        }
    }
}

static u32
Mp7PerfUs(u32 ticks, u32 frames)
{
    return (u32)(((u64)ticks * 1000000 / OS_TIMER_CLOCK) / (frames ? frames : 1));
}

static void
Mp7PerfFrameEnd(u32 objTicks)
{
    u32 vi, top[3], n, i, j;
    mp7PerfObjTicks += objTicks;
    vi = VIGetRetraceCount();
    if (mp7PerfFrames == 0) {
        mp7PerfVi = vi;
    }
    if (++mp7PerfFrames < 121) {
        return;
    }
    n = 0;
    for (j = 0; j < 3; j++) {
        top[j] = MP7PERF_SLOTS;
        for (i = 0; i < MP7PERF_SLOTS; i++) {
            if (mp7PerfSlot[i].func == NULL || i == top[0] || (j > 1 && i == top[1])) {
                continue;
            }
            if (top[j] == MP7PERF_SLOTS || mp7PerfSlot[i].ticks > mp7PerfSlot[top[j]].ticks) {
                top[j] = i;
            }
        }
    }
    OSReport("mp7 perf: 120 frames in %d vi, objects %d us/frame", vi - mp7PerfVi, Mp7PerfUs(mp7PerfObjTicks, 120));
    for (j = 0; j < 3; j++) {
        if (top[j] < MP7PERF_SLOTS) {
            OSReport(", %08x %d us", (u32)mp7PerfSlot[top[j]].func, Mp7PerfUs(mp7PerfSlot[top[j]].ticks, 120));
        }
    }
    OSReport("\n");
    for (i = 0; i < MP7PERF_SLOTS; i++) {
        mp7PerfSlot[i].func = NULL;
        mp7PerfSlot[i].ticks = 0;
    }
    mp7PerfFrames = 0;
    mp7PerfObjTicks = 0;
}
#endif

void
omMain(void)
{
    HUPROCESS* process = HuPrcCurrentGet();
    omObjMan* objman = process->user_data;
    OMOBJ* obj_all = objman->obj;
    OMOBJ* object;
    s16 obj_index;
#ifdef DEBUG_MP7_PERF
    BOOL perf;
    u32 perfT0, perfT1, perfAll;
#endif
    omDLLDBGOut();
#ifdef DEBUG_MP7_PERF
    mp7PerfFrames = 0;
#endif
    while (1) {
#ifdef DEBUG_MP7_PERF
        perf = omMp7OvlNow();
        perfAll = 0;
#endif
        if (omdispinfo) {
            float scale = 1.5f;
            GXColor color;
            color.a = 96;
            color.r = 0;
            color.g = 0;
            color.b = 255;
            printWin(7, 23, 128 * scale, 40 * scale, &color);
            fontcolor = FONT_COLOR_YELLOW;
            print8(8, 24, scale, "\xFD\x01H:%08lX(%ld)", HuMemUsedMallocSizeGet(HEAP_HEAP), HuMemUsedMallocBlockGet(HEAP_HEAP));
            print8(8, 24 + (8 * scale), scale, "\xFD\x01M:%08lX(%ld)", HuMemUsedMallocSizeGet(HEAP_MODEL), HuMemUsedMallocBlockGet(HEAP_MODEL));
            print8(8, 24 + (16 * scale), scale, "\xFD\x01OBJ:%d/%d", objman->num_objs, objman->max_objs);
            print8(8, 24 + (24 * scale), scale, "\xFD\x01OVL:%ld(%ld<%ld)", omovlhisidx, omcurovl, omprevovl);
            print8(8, 24 + (32 * scale), scale, "\xFD\x01POL:%ld", totalPolyCnted);
        }
        obj_index = objman->obj_last;
        while (obj_index != -1) {
            object = &obj_all[obj_index];
            obj_index = object->prev;

            if ((object->stat & (OM_STAT_DELETED | OM_STAT_DISABLED)) == 0) {
                if (object->objFunc != NULL && (object->stat & (0x40 | 0x8 | OM_STAT_PAUSED)) == 0) {
#ifdef DEBUG_MP7_PERF
                    if (perf) {
                        void (*perfFunc)(OMOBJ*) = object->objFunc;
                        perfT0 = OSGetTick();
                        perfFunc(object);
                        perfT1 = OSGetTick() - perfT0;
                        perfAll += perfT1;
                        Mp7PerfAdd(perfFunc, perfT1);
                    }
                    else {
                        object->objFunc(object);
                    }
#else
                    object->objFunc(object);
#endif
                }
                if (omcurovl == -1 || objman->obj_last == -1) {
                    break;
                }
                if ((object->stat & (OM_STAT_DELETED | OM_STAT_DISABLED)) == 0) {
                    if (obj_index != -1 && (obj_all[obj_index].stat & (OM_STAT_DELETED | OM_STAT_DISABLED)) != 0) {
                        obj_index = object->prev;
                    }
                    if (object->mdlId != NULL && object->mdlId[0] != -1 && !(object->stat & OM_STAT_MODELPAUSE)) {
                        Hu3DModelPosSet(object->mdlId[0], object->trans.x, object->trans.y, object->trans.z);
                        Hu3DModelRotSet(object->mdlId[0], object->rot.x, object->rot.y, object->rot.z);
                        Hu3DModelScaleSet(object->mdlId[0], object->scale.x, object->scale.y, object->scale.z);
                    }
                }
            }
        }
#ifdef DEBUG_MP7_PERF
        if (perf) {
            Mp7PerfFrameEnd(perfAll);
        }
#endif
        HuPrcVSleep();
    }
}

// Dummy function to force string literals in binary
static void
omDumpObj(HUPROCESS* objman_process)
{
    omObjMan* objman = objman_process->user_data;
    OMOBJ* obj_all = objman->obj;
    s32 i;
    OSReport("=================== 現在登録されている OBJECT ==================\n");
    OSReport("STAT PRI GRPN MEMN PROG (TRA) (ROT) (SCA) mdlcnt mtncnt work[0] work[1] work[2] work[3] *data\n");
    for (i = 0; i < objman->max_objs; i++) {
        OMOBJ* object = &obj_all[i];
        OSReport("%04d:%04X %04X %d %d %08X (%.2f %.2f %.2f) (%.2f %.2f %.2f) (%.2f %.2f %.2f) %d %d %08X %08X %08X %08X %08X\n",
                 object->stat,
                 object->stat,
                 object->prio,
                 object->grpNo,
                 object->mode,
                 object->objFunc,
                 object->trans.x,
                 object->trans.y,
                 object->trans.z,
                 object->rot.x,
                 object->rot.y,
                 object->rot.z,
                 object->scale.x,
                 object->scale.y,
                 object->scale.z,
                 object->mdlcnt,
                 object->mtncnt,
                 object->work[0],
                 object->work[1],
                 object->work[2],
                 object->work[3],
                 object->data);
    }
    OSReport("================================================================\n");
}

void
omAllPause(BOOL pause)
{
    HUPROCESS* objman_process = HuPrcCurrentGet();
    omObjMan* objman;
    s32 i;
    if (objman_process == NULL || objman_process->user_data == NULL) {
        return;
    }
    objman = objman_process->user_data;
    if (pause) {
        for (i = 0; i < objman->max_objs; i++) {
            if ((objman->obj[i].stat & (OM_STAT_DELETED | OM_STAT_NOPAUSE)) == 0) {
                omSetStatBit(&objman->obj[i], OM_STAT_PAUSED);
            }
        }
    }
    else {
        for (i = 0; i < objman->max_objs; i++) {
            if ((objman->obj[i].stat & (OM_STAT_DELETED | OM_STAT_NOPAUSE)) == 0) {
                omResetStatBit(&objman->obj[i], OM_STAT_PAUSED);
            }
        }
    }
}

char
omPauseChk(void)
{
    if (omDBGSysKeyObj == NULL) {
        return 0;
    }
    else {
        return omDBGSysKeyObj->work[0] & 0x1;
    }
}

OMOVL
omCurrentOvlGet(void)
{
    return omcurovl;
}
