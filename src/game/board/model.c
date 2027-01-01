#include "game/board/model.h"
#include "game/board/boo_house.h"
#include "game/board/lottery.h"
#include "game/board/main.h"
#include "game/board/shop.h"
#include "game/board/star.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/object.h"

#include <string.h>

#define BOARD_MODEL_MAX 256
#define BOARD_MOT_MAX 32

typedef struct board_model {
    struct {
        u8 visible : 1;
        u8 visible_old : 1;
        u8 field00_bit2 : 1;
        u8 field00_bit3 : 1;
        u8 field00_bit4 : 1;
    };
    s8 mot_count;
    s8 character;
    u8 alpha;
    u8 layer;
    u16 camera;
    s16 index;
    s16 id;
    s16 mot_id[BOARD_MOT_MAX];
    s16 curr_mot;
    HSFDATA *data;
    HSFDATA *mot_data[BOARD_MOT_MAX];
    float unk_D4;
    s32 data_num;
    float mot_start;
    float mot_end;
    Vec pos;
    Vec rot;
    Vec scale;
} BoardModel;

static s16 modelDataNum;
static omObjData *modelMgrObj;
static BoardModel *modelDataList;

static void ModelMgrFunc(omObjData *object);

static BoardModel *SearchBoardModel(s16 id);
static void KillBoardModel(BoardModel *model);
static s32 CreateBoardModel(BoardModel *model, s32 data_num, s32 link);
static s32 boardModelDirectF;
static s32 CreateBoardModelMotion(BoardModel *model, s32 count, s32 *data_num);

void BoardModelDummyUpdate(void);
void BoardModelVisibilityUpdate(void);

typedef struct modelmgr_work {
    u8 kill : 1;
} ModelMgrWork;

void BoardModelInit(void)
{
    ModelMgrWork *work;
    s32 i;
    modelDataList = HuMemDirectMallocNum(HEAP_SYSTEM, BOARD_MODEL_MAX * sizeof(BoardModel), MEMORY_DEFAULT_NUM);
    reflectMapNo = 0;
    modelDataNum = 0;
    memset(modelDataList, 0, BOARD_MODEL_MAX * sizeof(BoardModel));
    for (i = 0; i < BOARD_MODEL_MAX; i++) {
        modelDataList[i].index = -1;
        modelDataList[i].visible = 0;
    }
    modelMgrObj = omAddObjEx(boardObjMan, 32258, 0, 0, -1, ModelMgrFunc);
    work = OM_GET_WORK_PTR(modelMgrObj, ModelMgrWork);
    work->kill = 0;
    omSetStatBit(modelMgrObj, OM_STAT_NOPAUSE | 0x80);
}

static s16 hostFitModel; /* v17z407, see BoardModelHostFitSet */

void BoardModelKillAll(void)
{
    hostFitModel = -1;
    if (modelMgrObj) {
        ModelMgrWork *work = OM_GET_WORK_PTR(modelMgrObj, ModelMgrWork);
        work->kill = 1;
    }
    if (modelDataList) {
        BoardModel *model;
        for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
            KillBoardModel(model);
        }
        if (modelDataList) {
            HuMemDirectFree(modelDataList);
            modelDataList = NULL;
        }
    }
}

static void ModelMgrFunc(omObjData *object)
{
    ModelMgrWork *work = OM_GET_WORK_PTR(modelMgrObj, ModelMgrWork);
    if (work->kill || BoardIsKill()) {
        modelMgrObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), object);
        return;
    }
    BoardModelDummyUpdate();
    BoardModelVisibilityUpdate();
}

void BoardModelDummyUpdate(void) { }

void BoardModelVisibilityUpdate(void)
{
    s32 i;
    BoardModel *model;
    u32 temp[2];
    Vec pos, target;
    temp[1] = temp[0] = 0;
    BoardCameraPosGet(&pos);
    BoardCameraTargetGet(&target);
    for (i = 0, model = modelDataList; i < BOARD_MODEL_MAX; i++, model++) {
        u32 attr;
        if (model->index == -1) {
            continue;
        }
        attr = Hu3DModelAttrGet(model->id);
        if (!model->visible) {
            if (!(attr & 0x1)) {
                Hu3DModelAttrSet(model->id, HU3D_ATTR_DISPOFF);
            }
        }
        else {
            if (attr & 0x1) {
                Hu3DModelAttrReset(model->id, HU3D_ATTR_DISPOFF);
            }
        }
    }
}

void BoardModelHideSetAll(s32 flag)
{
    BoardModel *model;
    if (!modelDataList) {
        return;
    }

    for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
        if (model->index == -1) {
            continue;
        }
        if (flag) {
            model->visible_old = model->visible;
            model->visible = 0;
        }
        else {
            model->visible = model->visible_old;
        }
    }
}

void BoardModelAmbSetAll(float r, float g, float b)
{
    BoardModel *model;
    for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
        if (model->index == -1) {
            continue;
        }
        BoardModelAmbSet(model->index, r, g, b);
    }
}

void BoardModelCameraSetAll(u16 camera)
{
    BoardModel *model;
    for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
        if (model->index == -1) {
            continue;
        }
        if (model->character != -1) {
            continue;
        }
        Hu3DModelCameraSet(model->id, camera);
        model->camera = camera;
    }
}

static s16 CreateInstance(s32 character, s32 data_num, s32 *mot_list, s32 link, s32 arg4)
{
    BoardModel *model;
    s32 i;
    model = NULL;
    for (i = 0; i < BOARD_MODEL_MAX; i++) {
        if (modelDataList[i].index == -1) {
            model = &modelDataList[i];
            break;
        }
    }
    if (!model) {
        return -1;
    }
    memset(model, 0, sizeof(BoardModel));
    /* Bowser Mode fix: memset left id 0, so a failed load made the cleanup
     * below Hu3DModelKill(0) = the first hero's model (round 1 pause bug) */
    model->id = -1;
    model->index = i + 1;
    model->character = character;
    modelDataNum++;
    if (CreateBoardModel(model, data_num, link) == 0) {
        s32 count;
        count = 0;
        if (mot_list) {
            for (count = 0; mot_list[count] >= 0; count++)
                ;
            if (count >= BOARD_MOT_MAX) {
                count = BOARD_MOT_MAX - 1;
            }
        }
        for (i = 0; i < BOARD_MOT_MAX; i++) {
            model->mot_id[i] = -1;
        }
        if (CreateBoardModelMotion(model, count, mot_list) == 0) {
            model->visible = 1;
            model->visible_old = model->visible;
            model->field00_bit2 = 0;
            model->field00_bit4 = 0;
            model->unk_D4 = 100.0f;
            model->scale.x = model->scale.y = model->scale.z = 1.0f;
            model->curr_mot = 0;
            Hu3DModelCameraSet(model->id, 1);
            Hu3DModelLayerSet(model->id, 0);
            model->field00_bit3 = 0;
            model->alpha = 255;
            BoardModelPosSet(model->index, 0.0f, 0.0f, 0.0f);
            BoardModelRotSet(model->index, 0.0f, 0.0f, 0.0f);
            BoardModelScaleSet(model->index, 1.0f, 1.0f, 1.0f);
            BoardModelAmbSet(model->index, 1.0f, 1.0f, 1.0f);
            return model->index;
        }
    }
    BoardModelKill(model->index);
    return -1;
}

s16 BoardModelCreate(s32 data_num, s32 *mot_list, s32 link)
{
    s32 n64_num = CharN64HostNum(data_num); /* v17z425: N64 hosts and Bowser while half or more players are N64 */

    if (n64_num != data_num) {
        s16 mdl;

        boardModelDirectF = 1; /* one file of data/n64host.bin, not the whole archive */
        mdl = CreateInstance(-1, n64_num, mot_list, link, 0);
        boardModelDirectF = 0;
        if (mdl != -1) {
            return mdl;
        }
    }
    return CreateInstance(-1, data_num, mot_list, link, 0);
}

/* v17z119: BoardModelCreate for a single file of a big archive (a guest's head for the Bowser Suit
 * lives in the guest's model archive, about 1 MB that must not be loaded whole on a board) */
s16 BoardModelCreateDirect(s32 data_num)
{
    s16 mdl;

    boardModelDirectF = 1;
    mdl = CreateInstance(-1, data_num, NULL, 0, 0);
    boardModelDirectF = 0;
    return mdl;
}

s16 BoardModelCreateCharacter(s32 character, s32 data_num, s32 *mot_list, s32 link)
{
    return CreateInstance(character, data_num, mot_list, link, 0);
}

s16 BoardModelCreateParam(BoardModelParam *param, Vec *pos, Vec *rot)
{
    float unk_param;
    s16 model = BoardModelCreate(param->data_num, NULL, param->unk4.link);
    if (model == -1) {
        return -1;
    }
    BoardModelMotionStart(model, 0, (param->unk4.pause) ? 0x40000001 : 0);
    if (!param->unk4.start_mot) {
        BoardModelMotionSpeedSet(model, 0.0f);
    }
    BoardModelExistDupe(model, param->unk4.field04_bit0);
    BoardModelVisibilitySet(model, param->unk4.visible);
    if (pos) {
        BoardModelPosSetV(model, pos);
    }
    if (rot) {
        BoardModelRotSetV(model, rot);
    }
    OSs16tof32(&param->unk6, &unk_param);
    fn_8006DDE8(model, unk_param);
    return model;
}

void BoardModelKill(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (model == hostFitModel) {
        hostFitModel = -1;
    }
    if (model_ptr) {
        KillBoardModel(model_ptr);
    }
}

s16 BoardModelIDGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        return model_ptr->id;
    }
}

s32 fn_8006DC1C(s16 model, s32 arg1)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->field00_bit3 = arg1;
        return 0;
    }
}

s32 BoardModelPassSet(s16 model, s32 pass)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (pass != 0) {
            Hu3DModelAttrSet(model_ptr->id, HU3D_ATTR_ZWRITE_OFF);
        }
        else {
            Hu3DModelAttrReset(model_ptr->id, HU3D_ATTR_ZWRITE_OFF);
        }
        return 0;
    }
}

s32 BoardModelAmbSet(s16 model, float r, float g, float b)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelAmbSet(model_ptr->id, r, g, b);
        return 0;
    }
}

s32 BoardModelExistCheck(s16 model, s32 arg1)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        return 0;
    }
}

s32 BoardModelExistDupe(s16 model, s32 arg1)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        return 0;
    }
}

s32 fn_8006DDE8(s16 model, float arg1)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (arg1 < 0) {
            arg1 = -1;
        }
        model_ptr->unk_D4 = arg1;
        return 0;
    }
}

/* Grand Canal (v17z93): the board's host is Toadsworth, at the star and in the shops, the lottery
   and the Boo house. The game gives a host his motions by file number, from tables that have a row
   per board (star.c, last5.c, shop.c, lottery.c, boo_house.c), and Grand Canal plays in the row
   of Toad's Midway Madness: the files are Toad's, made for Toad's skeleton. On Grand Canal each of
   them is swapped here for one of Toadsworth's eight motions in the board's own data (w71.bin
   20 to 27: idle, walk, talk, small gesture, point, jump, hand over, cheer). Only for the host
   models: Bowser Mode's Toad at the vendor stand is a model of its own and keeps Toad's files.
   The star host's three motions that the game reads from the board's data (files 30 to 33) are
   Toadsworth's in w71.bin itself. */
static const s32 gcanalHostMotTbl[][2] = {
    { DATA_MAKE_NUM(DATADIR_BGUEST, 1), 20 }, /* shop, lottery, Boo house: idle */
    { DATA_MAKE_NUM(DATADIR_BGUEST, 2), 23 }, /* lottery: short gesture */
    { DATA_MAKE_NUM(DATADIR_BGUEST, 3), 22 }, /* talking, a loop */
    { DATA_MAKE_NUM(DATADIR_BGUEST, 4), 26 }, /* greets the customer, played once */
    { DATA_MAKE_NUM(DATADIR_BOARD, 157), 21 }, /* star: turns to the player, a loop */
    { DATA_MAKE_NUM(DATADIR_BLAST5, 23), 21 }, /* last five turns: walks in */
    { DATA_MAKE_NUM(DATADIR_BLAST5, 24), 26 },
    { DATA_MAKE_NUM(DATADIR_BLAST5, 25), 20 },
    { DATA_MAKE_NUM(DATADIR_BLAST5, 26), 27 }, /* cheers */
    { DATA_MAKE_NUM(DATADIR_BLAST5, 27), 24 },
    { DATA_MAKE_NUM(DATADIR_BLAST5, 28), 23 },
    { DATA_MAKE_NUM(DATADIR_BLAST5, 29), 22 },
    { DATA_MAKE_NUM(DATADIR_BLAST5, 30), 24 }, /* points at the wheel: the game waits for its frame 26, this one has 46 */
};

/* v17z104: on Bowser's Enchanted Inferno the host is a (red) Koopa Kid, Mario Party 4's host of
   Bowser's Gnarly Party, so each of Toad's files is swapped for the one in Koopa Kid's row of the
   same table (star.c, shop.c, lottery.c, boo_house.c, last5.c): bguest.bin 1-4 for 34-37, the
   star's board.bin 157 for 162, the last five turns' blast5.bin 23-30 for 63-70. */
static s32 InfernoHostMotGet(s32 data_num)
{
    s32 dir = data_num & 0xFFFF0000;
    s32 num = data_num & 0xFFFF;

    if (dir == DATA_MAKE_NUM(DATADIR_BGUEST, 0) && num >= 1 && num <= 4) {
        return DATA_MAKE_NUM(DATADIR_BGUEST, num + 33);
    }
    if (data_num == DATA_MAKE_NUM(DATADIR_BOARD, 157)) {
        return DATA_MAKE_NUM(DATADIR_BOARD, 162);
    }
    if (dir == DATA_MAKE_NUM(DATADIR_BLAST5, 0) && num >= 23 && num <= 30) {
        return DATA_MAKE_NUM(DATADIR_BLAST5, num + 40);
    }
    return data_num;
}

/* v17z110: on Pagoda Peak the star host is Mario Party 7's Master Koopa (w72.bin 29; his motions
   30 idle, 31 walk, 32 talk, 33 big gesture, 34 small gesture are Mario Party 7's w02.bin 54 to 58).
   Only the star host: the shops, the lottery and the Boo house keep Toad, the host of the slot.
   Toad's files the game asks for at the star (board.bin 157) and in the last five turns (blast5.bin
   23 to 30, same order as gcanalHostMotTbl) become Master Koopa's. */
static s32 PagodaHostMotGet(s32 data_num)
{
    static const u8 last5Tbl[8] = { 31, 34, 30, 33, 34, 32, 32, 34 };
    s32 dir = data_num & 0xFFFF0000;
    s32 num = data_num & 0xFFFF;

    if (data_num == DATA_MAKE_NUM(DATADIR_BOARD, 157)) {
        return DATA_MAKE_NUM(DATADIR_W01, 31);
    }
    if (dir == DATA_MAKE_NUM(DATADIR_BLAST5, 0) && num >= 23 && num <= 30) {
        return DATA_MAKE_NUM(DATADIR_W01, last5Tbl[num - 23]);
    }
    return data_num;
}

/* v17z407 (Kyle 12-19): a Mario Party 3 board's own host (the board select's: Mr. Blizzard, Blooper, Pokey,
   Monty Mole, Whomp, the Millennium Star) gives the Stars on its board. add_mp3select.py puts it in the
   board's files 29 (model), 30 idle, 31 walk, 32 talk, 33 big gesture; the scale and lift that make it
   Toad's height with its feet on the ground ride on top of every matrix the game gives the model. */
static s16 hostFitModel = -1;
static Mtx hostFitMtx;

void BoardModelHostFitSet(s16 model, float scale, float lift)
{
    BoardModel *model_ptr;

    hostFitModel = -1;
    if (model < 0 || !(scale > 0.01f && scale < 100.0f)) {
        return;
    }
    model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return;
    }
    MTXScale(hostFitMtx, scale, scale, scale);
    hostFitMtx[1][3] = lift; /* model units after the scale: lift = -bottom * scale */
    hostFitModel = model;
    MTXCopy(hostFitMtx, Hu3DData[model_ptr->id].mtx);
    OSReport("board: MP3 host model %d scale %.3f lift %.1f\n", model, scale, lift);
}

s16 BoardModelHostFitGet(void)
{
    return hostFitModel;
}

/* the board's star host motions asked for by Toad's file numbers -> the MP3 host's (see above) */
static s32 Mp3HostMotGet(s32 data_num)
{
    static const u8 last5Tbl[8] = { 31, 33, 30, 33, 33, 32, 32, 33 };
    s32 dir = data_num & 0xFFFF0000;
    s32 num = data_num & 0xFFFF;

    if (data_num == DATA_MAKE_NUM(DATADIR_BOARD, 157)) {
        return DATA_MAKE_NUM(DATADIR_W01, 31);
    }
    if (dir == DATA_MAKE_NUM(DATADIR_BLAST5, 0) && num >= 23 && num <= 30) {
        return DATA_MAKE_NUM(DATADIR_W01, last5Tbl[num - 23]);
    }
    if (dir == DATA_MAKE_NUM(DATADIR_BGUEST, 0) && num >= 1 && num <= 4) {
        return DATA_MAKE_NUM(DATADIR_W01, 29 + num); /* shop / lottery / Boo house rows: idle, walk, talk, big */
    }
    return data_num;
}

static s32 GCanalHostMotGet(s16 model, s32 data_num)
{
    s32 i;

    if (hostFitModel >= 0 && model == hostFitModel) {
        return Mp3HostMotGet(data_num);
    }

    if (GWBoardCustomIsSMP() && model >= 0 && model == BoardStarHostMdlGet()) {
        return Mp3HostMotGet(data_num); /* Super Mario Party boards: files 30 to 33 */
    }
    if (GWBoardCustomHostIsMP7() && model >= 0 && model == BoardStarHostMdlGet()) {
        return PagodaHostMotGet(data_num);
    }
    if (GWBoardCustomIsMP6() && model >= 0 && model == BoardStarHostMdlGet()) {
        /* v17z289: a Mario Party 6 board's star host (w8N.bin 29, placeholder Orb Hut Koopa) has two motions,
           30 and 31 (32/33 are copies): the star's motion (board.bin 157) and the last five turns' get them */
        s32 dir = data_num & 0xFFFF0000;
        s32 num = data_num & 0xFFFF;

        if (data_num == DATA_MAKE_NUM(DATADIR_BOARD, 157)) {
            return DATA_MAKE_NUM(DATADIR_W01, 31);
        }
        if (dir == DATA_MAKE_NUM(DATADIR_BLAST5, 0) && num >= 23 && num <= 30) {
            return DATA_MAKE_NUM(DATADIR_W01, 30 + (num & 1));
        }
        return data_num;
    }
    if ((GWBoardCustomGet() != GW_BOARD_CUSTOM_GCANAL && GWBoardCustomGet() != GW_BOARD_CUSTOM_INFERNO) || model < 0) {
        return data_num;
    }
    if (model != BoardStarHostMdlGet() && model != BoardShopHostGet() && model != BoardLotteryHostGet() && model != BoardBooHouseHostGet()) {
        return data_num;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO) {
        return InfernoHostMotGet(data_num);
    }
    for (i = 0; i < (s32)(sizeof(gcanalHostMotTbl) / sizeof(gcanalHostMotTbl[0])); i++) {
        if (gcanalHostMotTbl[i][0] == data_num) {
            return DATA_MAKE_NUM(DATADIR_W01, gcanalHostMotTbl[i][1]);
        }
    }
    return data_num;
}

s32 BoardModelMotionCreate(s16 model, s32 data_num)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    s32 i;
    if (!model_ptr) {
        return -1;
    }
    else {
        s16 id;
        if (model_ptr->mot_count >= BOARD_MOT_MAX) {
            return -1;
        }
        data_num = GCanalHostMotGet(model, data_num);
        for (i = 1; i < BOARD_MOT_MAX; i++) {
            if (model_ptr->mot_id[i] == -1) {
                break;
            }
        }
        if (i >= BOARD_MOT_MAX) {
            return -1;
        }
        if (model_ptr->character == -1) {
            model_ptr->mot_data[i] = HuDataSelHeapReadNum(data_num, MEMORY_DEFAULT_NUM, HEAP_DATA);
            if (!model_ptr->mot_data[i]) {
                return -1;
            }
            model = Hu3DJointMotion(model_ptr->id, model_ptr->mot_data[i]);
        }
        else {
            model = CharMotionCreate(model_ptr->character, data_num);
            CharMotionDataClose(model_ptr->character);
        }
        if (model < 0) {
            if (model_ptr->character == -1 && model_ptr->mot_data[i]) {
                HuMemDirectFree(model_ptr->mot_data[i]);
            }
            model_ptr->mot_data[i] = NULL;
            return -1;
        }
        model_ptr->mot_id[i] = model;
        model_ptr->mot_count++;
        return i;
    }
}

/* Bowser Mode: add a motion from data the caller already read (one file
 * straight off the disc, so its archive never has to load). The model owns
 * the data from here on: it is freed with the motion, like the table's.
 * Returns the motion slot, -1 if it could not be added (data untouched). */
s32 BoardModelMotionCreateData(s16 model, void *data)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    s32 i;
    s16 id;

    if (!model_ptr || !data || model_ptr->character != -1 || model_ptr->id < 0 || model_ptr->mot_count >= BOARD_MOT_MAX) {
        return -1;
    }
    for (i = 1; i < BOARD_MOT_MAX; i++) {
        if (model_ptr->mot_id[i] == -1) {
            break;
        }
    }
    if (i >= BOARD_MOT_MAX) {
        return -1;
    }
    id = Hu3DMotionCreate(data);
    if (id < 0) {
        return -1;
    }
    if (Hu3DMotion[id].hsf != NULL && Hu3DMotion[id].hsf->motion != NULL) {
        /* only the joint tracks are borrowed: a material, texture, cluster
         * or morph track indexes the model the motion was made for */
        HSFMOTION *mot = Hu3DMotion[id].hsf->motion;
        HSFTRACK *track = mot->track;
        s32 n;

        for (n = 0; n < mot->numTracks; n++, track++) {
            if (track->type != HSF_TRACK_TRANSFORM) {
                track->type = 0;
            }
        }
    }
    JointModel_Motion(model_ptr->id, id);
    model_ptr->mot_data[i] = data;
    model_ptr->mot_id[i] = id;
    model_ptr->mot_count++;
    return i;
}

s32 BoardModelMotionKill(s16 model, s32 motion)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (motion >= BOARD_MOT_MAX || motion <= 0) {
            return -1;
        }
        if (motion == model_ptr->curr_mot && model_ptr->curr_mot != 0) {
            BoardModelMotionStart(model, 0, 0);
        }
        if (model_ptr->mot_id[motion] >= 0) {
            if (model_ptr->character == -1) {
                Hu3DMotionKill(model_ptr->mot_id[motion]);
            }
            else {
                CharMotionKill(model_ptr->character, model_ptr->mot_id[motion]);
            }
            model_ptr->mot_id[motion] = -1;
            model_ptr->mot_data[motion] = NULL;
            if (model_ptr->mot_count > 0) {
                model_ptr->mot_count--;
            }
        }
        return 0;
    }
}

s32 BoardModelMotionStartEndSet(s16 model, s16 start, s16 end)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (start >= 0) {
            OSs16tof32(&start, &model_ptr->mot_start);
        }
        if (end >= 0) {
            OSs16tof32(&end, &model_ptr->mot_end);
        }
        Hu3DMotionStartEndSet(model_ptr->id, model_ptr->mot_start, model_ptr->mot_end);
        return 0;
    }
}

s32 BoardModelMotionUpdateSet(s16 model, s32 flag)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (flag) {
            Hu3DModelAttrSet(model_ptr->id, HU3D_MOTATTR_LOOP);
        }
        else {
            Hu3DModelAttrReset(model_ptr->id, HU3D_MOTATTR_LOOP);
        }
        return 0;
    }
}

s32 BoardModelVoiceEnableSet(s16 model, s32 motion, s32 flag)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (motion >= BOARD_MOT_MAX || motion < 0) {
            return 0;
        }
        if (model_ptr->character == -1) {
            return 0;
        }
        CharMotionVoiceOnSet(model_ptr->character, model_ptr->mot_id[motion], flag);
        return 0;
    }
}

s32 BoardModelMotionStart(s16 model, s32 motion, u32 attr)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (motion >= BOARD_MOT_MAX || motion < 0) {
            return 0;
        }
        Hu3DMotionSpeedSet(model_ptr->id, 1.0f);
        if (model_ptr->character == -1) {
            Hu3DMotionSet(model_ptr->id, model_ptr->mot_id[motion]);
        }
        else {
            CharMotionSet(model_ptr->character, model_ptr->mot_id[motion]);
        }
        model_ptr->mot_start = 0.0f;
        if (model_ptr->character == -1) {
            model_ptr->mot_end = Hu3DMotionMaxTimeGet(model_ptr->id);
        }
        else {
            model_ptr->mot_end = CharMotionMaxTimeGet(model_ptr->character);
        }
        model_ptr->field00_bit4 = 0;
        if (attr & 0x40000024) {
            if (model_ptr->character == -1) {
                Hu3DMotionTimeSet(model_ptr->id, model_ptr->mot_end);
            }
            else {
                CharMotionTimeSet(model_ptr->character, model_ptr->mot_end);
            }
        }
        Hu3DModelAttrReset(model_ptr->id, HU3D_MOTATTR_LOOP | HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(model_ptr->id, attr);
        model_ptr->curr_mot = motion;
        return 0;
    }
}

s32 BoardModelMotionShiftIDGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        return Hu3DMotionShiftIDGet(model_ptr->id);
    }
}

/* Bowser Mode (taunt): the motion slot last started on a board model, -1 = no model */
s32 BoardModelMotionCurrGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    return model_ptr->curr_mot;
}

s32 BoardModelMotionShiftSet(s16 model, s32 motion, float time, float shift_time, u32 attr)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (motion >= BOARD_MOT_MAX || motion < 0) {
            return -1;
        }
        model_ptr->mot_start = 0.0f;
        if (model_ptr->character == -1) {
            model_ptr->mot_end = Hu3DMotionMaxTimeGet(model_ptr->id);
        }
        else {
            model_ptr->mot_end = CharMotionMaxTimeGet(model_ptr->character);
        }
        model_ptr->field00_bit4 = 0;
        if (model_ptr->character == -1) {
            Hu3DMotionShiftSet(model_ptr->id, model_ptr->mot_id[motion], time, shift_time, attr);
        }
        else {
            CharMotionShiftSet(model_ptr->character, model_ptr->mot_id[motion], time, shift_time, attr);
        }
        model_ptr->curr_mot = motion;
        return 0;
    }
}

s32 BoardModelAttrSet(s16 model, u32 attr)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelAttrSet(model_ptr->id, attr);
        return 0;
    }
}

s32 BoardModelAttrReset(s16 model, u32 attr)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelAttrReset(model_ptr->id, attr);
        return 0;
    }
}

s32 BoardModelMotionTimeSet(s16 model, float time)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (model_ptr->character == -1) {
            Hu3DMotionTimeSet(model_ptr->id, time);
        }
        else {
            CharMotionTimeSet(model_ptr->character, time);
        }
        return 0;
    }
}

float BoardModelMotionTimeGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        float time;
        if (model_ptr->character == -1) {
            time = Hu3DData[model_ptr->id].motWork.time;
        }
        else {
            time = CharMotionTimeGet(model_ptr->character);
        }
        return time;
    }
}

float BoardModelMotionMaxTimeGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        float time;
        if (model_ptr->character == -1) {
            time = Hu3DMotionMaxTimeGet(model_ptr->id);
        }
        else {
            time = CharMotionMaxTimeGet(model_ptr->character);
        }
        return time;
    }
}

float BoardModelMotionSpeedGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model = &Hu3DData[model_ptr->id];
        return hsf_model->motWork.speed;
    }
}

s32 BoardModelMotionSpeedSet(s16 model, float speed)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (model_ptr->character == -1) {
            Hu3DMotionSpeedSet(model_ptr->id, speed);
        }
        else {
            CharMotionSpeedSet(model_ptr->character, speed);
        }
        hsf_model = &Hu3DData[model_ptr->id];
        hsf_model->motShiftWork.speed = speed;
        return 0;
    }
}

s32 BoardModelMotionEndCheck(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return 1;
    }
    else {
        s32 result;
        if (model_ptr->character == -1) {
            result = Hu3DMotionEndCheck(model_ptr->id);
        }
        else {
            result = CharMotionEndCheck(model_ptr->character);
        }
        return result;
    }
}

s32 BoardModelMotionShapeSet(s16 model, s32 motion, u32 attr)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (model_ptr->character != -1) {
            return -1;
        }
        if (motion >= BOARD_MOT_MAX || motion < 0) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        hsf_model->motShapeWork.speed = 1.0f;
        Hu3DMotionShapeSet(model_ptr->id, model_ptr->mot_id[motion]);
        if (attr & 0x40000100) {
            float max_time = Hu3DMotionMaxTimeGet(model_ptr->id);
            hsf_model->motShapeWork.time = max_time;
        }
        Hu3DModelAttrSet(model_ptr->id, attr);
        return 0;
    }
}

float BoardModelMotionShapeTimeGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (model_ptr->character != -1) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        return hsf_model->motShapeWork.time;
    }
}

float BoardModelMotionShapeMaxTimeGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        HU3DMOTION *motion;
        HSFMOTION *motion_hsf;
        if (model_ptr->character != -1) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        if (hsf_model->motIdShape == -1) {
            return 0;
        }
        motion = &Hu3DMotion[hsf_model->motIdShape];
        if (!motion->hsf || !motion->hsf->motion) {
            return 0;
        }
        motion_hsf = motion->hsf->motion;
        return motion_hsf->maxTime;
    }
}

s32 BoardModelMotionShapeSpeedSet(s16 model, float speed)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (model_ptr->character != -1) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        hsf_model->motShapeWork.speed = speed;
        return 0;
    }
}

float BoardModelMotionShapeSpeedGet(s16 model, float speed)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        hsf_model = &Hu3DData[model_ptr->id];
        return hsf_model->motShapeWork.speed;
    }
}

s32 BoardModelMotionShapeEndCheck(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return 1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (model_ptr->character != -1) {
            return 1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        if (hsf_model->motIdShape == -1) {
            return 1;
        }
        if ((hsf_model->motAttr & (HU3D_MOTATTR_SHAPE_REV & ~HU3D_MOTATTR)) != 0) {
            return hsf_model->motShapeWork.time <= hsf_model->motShapeWork.start;
        }
        return hsf_model->motShapeWork.end <= hsf_model->motShapeWork.time;
    }
}

s32 BoardModelMotionShapeStartEndSet(s16 model, s16 start, s16 end)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        if (model_ptr->character != -1) {
            return -1;
        }
        if (start >= 0) {
            OSs16tof32(&start, &model_ptr->mot_start);
        }
        if (end >= 0) {
            OSs16tof32(&end, &model_ptr->mot_end);
        }
        Hu3DMotionShapeStartEndSet(model_ptr->id, model_ptr->mot_start, model_ptr->mot_end);
        return 0;
    }
}

s32 BoardModelAlphaSet(s16 model, u8 alpha)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        float tp_lvl;
        model_ptr->alpha = alpha;
        OSu8tof32(&alpha, &tp_lvl);
        tp_lvl = tp_lvl * (1.0f / 255.0f);
        Hu3DModelTPLvlSet(model_ptr->id, tp_lvl);
        return 0;
    }
}

s32 BoardModelMtxSet(s16 model, Mtx *src)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (!src) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        if (model == hostFitModel) {
            MTXConcat(*src, hostFitMtx, hsf_model->mtx); /* v17z407: the MP3 host keeps its size and lift */
            return 0;
        }
        MTXCopy(*src, hsf_model->mtx);
        return 0;
    }
}

s32 BoardModelMtxGet(s16 model, Mtx *dst)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        HU3DMODEL *hsf_model;
        if (!dst) {
            return -1;
        }
        hsf_model = &Hu3DData[model_ptr->id];
        MTXCopy(hsf_model->mtx, *dst);
        return 0;
    }
}

s32 BoardModelRotYSet(s16 model, float rot)
{
    Vec rot_orig;
    if (BoardModelRotGet(model, &rot_orig) < 0) {
        return -1;
    }
    return BoardModelRotSet(model, rot_orig.x, BoardDAngleCalc(rot), rot_orig.z);
}

float BoardModelRotYGet(s16 model)
{
    Vec rot;
    if (BoardModelRotGet(model, &rot) < 0) {
        return 0.0f;
    }
    return rot.y;
}

s32 BoardModelPosSetV(s16 model, Vec *pos)
{
    if (!pos) {
        return -1;
    }
    else {
        return BoardModelPosSet(model, pos->x, pos->y, pos->z);
    }
}

s32 BoardModelPosSet(s16 model, float x, float y, float z)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->pos.x = x;
        model_ptr->pos.y = y;
        model_ptr->pos.z = z;
        Hu3DModelPosSetV(model_ptr->id, &model_ptr->pos);
        return 0;
    }
}

s32 BoardModelRotSetV(s16 model, Vec *pos)
{
    if (!pos) {
        return -1;
    }
    else {
        return BoardModelRotSet(model, pos->x, pos->y, pos->z);
    }
}

s32 BoardModelRotSet(s16 model, float x, float y, float z)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->rot.x = x;
        model_ptr->rot.y = y;
        model_ptr->rot.z = z;
        Hu3DModelRotSetV(model_ptr->id, &model_ptr->rot);
        return 0;
    }
}

s32 BoardModelScaleSetV(s16 model, Vec *pos)
{
    if (!pos) {
        return -1;
    }
    else {
        return BoardModelScaleSet(model, pos->x, pos->y, pos->z);
    }
}

s32 BoardModelScaleSet(s16 model, float x, float y, float z)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->scale.x = x;
        model_ptr->scale.y = y;
        model_ptr->scale.z = z;
        Hu3DModelScaleSetV(model_ptr->id, &model_ptr->scale);
        return 0;
    }
}

s32 BoardModelPosGet(s16 model, Vec *dst)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr || !dst) {
        return -1;
    }
    else {
        *dst = model_ptr->pos;
        return 0;
    }
}

s32 BoardModelRotGet(s16 model, Vec *dst)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr || !dst) {
        return -1;
    }
    else {
        *dst = model_ptr->rot;
        return 0;
    }
}

s32 BoardModelScaleGet(s16 model, Vec *dst)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr || !dst) {
        return -1;
    }
    else {
        *dst = model_ptr->scale;
        return 0;
    }
}

s32 BoardModelVisibilitySet(s16 model, s32 visible)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->visible = visible;
        return 0;
    }
}

s32 BoardModelVisibilityGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return 0;
    }
    else {
        return model_ptr->visible;
    }
}

s32 BoardModelCameraSet(s16 model, u16 camera)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelCameraSet(model_ptr->id, camera);
        model_ptr->camera = camera;
        return 0;
    }
}

s32 BoardModelLayerSet(s16 model, u8 layer)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        model_ptr->layer = layer;
        Hu3DModelLayerSet(model_ptr->id, layer);
        return 0;
    }
}

s32 BoardModelLayerGet(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        return model_ptr->layer;
    }
}

void BoardModelLayerSetAll(s32 layer)
{
    BoardModel *model;
    for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
        if (model->index == -1 || model->character != -1) {
            continue;
        }
        Hu3DModelLayerSet(model->id, layer);
    }
}

s32 BoardModelHookSet(s16 model, char *name, s16 hook)
{
    BoardModel *model_ptr = SearchBoardModel(model);

    if (!model_ptr) {
        return -1;
    }
    else {
        BoardModel *hook_ptr = SearchBoardModel(hook);
        if (!hook_ptr || !name) {
            return -1;
        }
        Hu3DModelHookSet(model_ptr->id, name, hook_ptr->id);
        BoardModelPosSet(hook, 0, 0, 0);
        return 0;
    }
}

s32 BoardModelHookReset(s16 model)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelHookReset(model_ptr->id);
        return 0;
    }
}

s32 BoardModelHookObjReset(s16 model, char *name)
{
    BoardModel *model_ptr = SearchBoardModel(model);
    if (!model_ptr) {
        return -1;
    }
    else {
        Hu3DModelHookObjReset(model_ptr->id, name);
        return 0;
    }
}

static BoardModel *SearchBoardModel(s16 id)
{
    BoardModel *model;
    if (id <= 0 || id > BOARD_MODEL_MAX || !modelDataList || BoardIsKill()) {
        return NULL;
    }
    model = &modelDataList[id - 1];
    if (model->index != id) {
        return NULL;
    }
    return model;
}

static void KillBoardModel(BoardModel *model)
{
    s32 i;
    if (model->index == -1) {
        return;
    }
    if (model->character == -1) {
        model->mot_id[0] = -1;
        if (model->id >= 0) {
            Hu3DModelKill(model->id);
            model->id = -1;
        }
        for (i = 1; i < BOARD_MOT_MAX; i++) {
            if (model->mot_id[i] >= 0) {
                if (i != 0) {
                    Hu3DMotionKill(model->mot_id[i]);
                }
                model->mot_id[i] = -1;
            }
            model->mot_data[i] = NULL;
        }
        model->data = NULL;
        model->data_num = 0;
    }
    else {
        for (i = 0; i < BOARD_MOT_MAX; i++) {
            model->mot_id[i] = -1;
            model->mot_data[i] = NULL;
        }
        if (model->data) {
            if (model->id >= 0) {
                model->id = -1;
            }
            model->data = NULL;
        }
        CharModelKill(model->character);
        model->character = -1;
    }
    modelDataNum--;
    model->index = -1;
    model->visible = 0;
}

static BoardModel *FindLinkModel(s32 data_num)
{
    BoardModel *model;
    for (model = modelDataList; model < &modelDataList[BOARD_MODEL_MAX]; model++) {
        if (model->data_num == data_num) {
            return model;
        }
    }
    return NULL;
}

static s32 CreateBoardModel(BoardModel *model, s32 data_num, s32 link)
{
    BoardModel *linked_mdl = NULL;
    if (link && model->character == -1) {
        linked_mdl = FindLinkModel(data_num);
        if (linked_mdl) {
            model->id = Hu3DModelLink(linked_mdl->id);
            model->data = NULL;
            model->data_num = 0;
            return 0;
        }
    }
    if (model->character == -1) {
        if (boardModelDirectF) {
            /* v17z119: one file straight off the disc, without loading its whole archive */
            model->data = HuDataReadNumHeapShortForce(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
        }
        else {
            model->data = HuDataSelHeapReadNum(data_num, HU_MEMNUM_OVL, HEAP_MODEL);
        }
        if (!model->data) {
            size_t size_data, size_dvd;
            size_data = HuMemHeapSizeGet(HEAP_DATA) - HuMemUsedMallocSizeGet(HEAP_DATA);
            size_dvd = HuMemHeapSizeGet(HEAP_DVD) - HuMemUsedMallocSizeGet(HEAP_DVD);
            return -1;
        }
    }
    else {
        model->data = NULL;
    }
    if (model->character == -1) {
        model->id = Hu3DModelCreate(model->data);
    }
    else {
        model->id = CharModelCreate(model->character, 2);
    }
    if (model->id < 0) {
        if (model->character == -1 && model->data) {
            HuMemDirectFree(model->data);
            model->data = NULL;
        }
        return -1;
    }
    Hu3DModelAttrSet(model->id, HU3D_ATTR_NOCULL); /* Bowser Mode fix: only on a real model */
    model->data_num = data_num;
    /* Koopa Kid colours (Kyle 2026-12-11): bkoopa.bin's Koopa Kid is only ever a Bowser-side Koopa Kid on the
     * boards (Mini Bowser balloon, Bowser Mode's Thwomp toll and Gnarly Party sidekick, Neon Heights' chest),
     * never a host, so he wears a random colour that is not the Koopa Kid player's */
    if (data_num == DATA_MAKE_NUM(DATADIR_BKOOPA, 14)) {
        KoopaKidColorHu3DSet(model->id, KoopaKidColorRandom());
    }
    return 0;
}

static s32 CreateBoardModelMotion(BoardModel *model, s32 count, s32 *data_num)
{
    void *data;
    s32 i;
    model->mot_id[0] = Hu3DData[model->id].motId;
    if (!data_num) {
        model->mot_count = 1;
        return 0;
    }
    data = NULL;
    for (i = 0; i < count; i++) {
        s16 index;
        if (model->character == -1) {
            data = HuDataSelHeapReadNum(data_num[i], MEMORY_DEFAULT_NUM, HEAP_DATA);
            if (!data) {
                return -1;
            }
            index = Hu3DJointMotion(model->id, data);
        }
        else {
            index = CharMotionCreate(model->character, data_num[i]);
        }
        if (index < 0) {
            if (model->character == -1 && data) {
                HuMemDirectFree(data);
            }
            return -1;
        }
        model->mot_id[i + 1] = index;
        model->mot_data[i + 1] = data;
    }
    model->mot_count = count + 1;
    return 0;
}
