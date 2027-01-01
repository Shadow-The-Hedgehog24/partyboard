/* Mario Party 5 capsules (Items rule 5): the player roulette wheel and the Capsule Machine as they look in MP5
 * (Kyle 2026-12-22: "visual Capsule Machine roulette wheel"). Ported from the MP5 decomp, src/game/board/roulette.c
 * (MBRouletteCreate / Wait / ResultGet) and capmachine.c (MBCapMachineObjCreate, CapMachineExec,
 * CapMachineKakimazeMove). MP5's own boards run their own copies; this one serves every other board.
 * Pictures: data/mp5cap.bin files 80-82 (machine, open mouth, stirrer), 28-32 (the balls) and, from the 12-22
 * make_mp5cap.py on, 227-230 (the wheel). An older mp5cap.bin has no wheel: MP4's own wheel (char_wheel.c) spins. */
#include "game/board/item5.h"
#include "game/board/orb.h"
#include "game/board/mp3board.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/com.h"
#include "game/board/ui.h"
#include "game/board/pause.h"
#include "game/board/char_wheel.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/frand.h"
#include "game/hsfman.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "ext_math.h"
#include "string.h"

void BoardPlayerMoveBetween(s32 player, s32 from, s32 to); /* player.h hides it from MWCC */

/* ---- the wheel (roulette.c) ------------------------------------------------------------------------------
 * The other three players (team mates too, like MP5). It opens in 30 frames, the needle speeds up by 0.7 a frame
 * to 18 degrees; A (a CPU: when the needle is at its aim; anybody after 3600 frames, a CPU after 180) lets it
 * run out by 0.92 a frame, the picked face blinks for 90 frames and the wheel closes. MP5 keeps angle and speed
 * in 1/16 degree steps, which is what brings the needle to a stop. */
#define WHEEL_MODE_INIT 0
#define WHEEL_MODE_OPEN 1
#define WHEEL_MODE_SPIN 2
#define WHEEL_MODE_RESULT 3
#define WHEEL_MODE_CLOSE 4

#define WHEEL_SPR_BORDER 0
#define WHEEL_SPR_SEG 1
#define WHEEL_SPR_CURSOR 4
#define WHEEL_SPR_SHADOW 5
#define WHEEL_SPR_FACE 6
#define WHEEL_SPR_MAX 9

#define WHEEL_SPEED 18.0f
#define WHEEL_SE_SPIN 0x30A /* MP4 char_wheel.c: the same two sounds MP5 has as BOARD_09 / BOARD_11 */
#define WHEEL_SE_STOP 0x30B

typedef struct {
    s8 mode;
    s8 player;
    s8 stopF;
    s8 killF;
    s16 time;  /* open / close: 0-90 */
    s16 blink;
    s16 count;
    s16 maxCount;
    s16 angle; /* x 16 */
    s16 speed; /* x 16 */
    s16 comAngle;
    s8 choice[3];
    s8 result;
} ITEM5WHEEL;

static ITEM5WHEEL wheel;
static OMOBJ *wheelObj;
static s16 wheelGrp = -1;
static s32 wheelSe = -1;

static void WheelShuffle(void)
{
    s32 i;

    for (i = 0; i < 255; i++) {
        s32 a = BoardRandMod(3);
        s32 b = BoardRandMod(3);
        s8 temp = wheel.choice[a];

        wheel.choice[a] = wheel.choice[b];
        wheel.choice[b] = temp;
    }
}

/* RouletteComDelayGet: a CPU aims at whoever is nearest to the star, a little off by its strength */
static s16 WheelComAngleGet(s32 player)
{
    static const s16 spread[4] = { 80, 60, 30, 10 };
    s32 diff = GWPlayer[player].diff;
    s32 target = BoardComFarPlayerFind(); /* MP4's wheel aims with the same call */
    s32 angle = 0;
    s32 i;

    while (target < 0 || target == player) {
        target = BoardRandMod(4);
    }
    for (i = 0; i < 3; i++) {
        if (wheel.choice[i] == target) {
            angle = (i * 120 + 45 - 180 + 360) % 360;
        }
    }
    if (diff < 0 || diff > 3) {
        diff = 3;
    }
    angle += BoardRandMod(spread[diff]) - BoardRandMod(20);
    return (angle + 360) % 360;
}

static void WheelInit(void)
{
    static const s16 file[WHEEL_SPR_FACE] = {
        ITEM5_FILE_WHEEL_BORDER, ITEM5_FILE_WHEEL_SEG, ITEM5_FILE_WHEEL_SEG, ITEM5_FILE_WHEEL_SEG,
        ITEM5_FILE_WHEEL_CURSOR, ITEM5_FILE_WHEEL_SHADOW
    };
    static const s16 prio[WHEEL_SPR_FACE] = { 60, 80, 80, 80, 20, 30 };
    static const float facePos[3][2] = { { 50.0f, -35.0f }, { 0.0f, 57.0f }, { -50.0f, -35.0f } };
    GXColor color;
    s32 i;

    WheelShuffle();
    wheel.comAngle = GWPlayer[wheel.player].com ? WheelComAngleGet(wheel.player) : 0;
    wheelGrp = HuSprGrpCreate(WHEEL_SPR_MAX);
    for (i = 0; i < WHEEL_SPR_FACE; i++) {
        HuSprGrpMemberSet(wheelGrp, i, HuSprCreate(HuSprAnimReadFile(Item5DataNum(file[i])), prio[i], 0));
        HuSprAttrSet(wheelGrp, i, HUSPR_ATTR_LINEAR);
    }
    for (i = 0; i < 3; i++) {
        s32 character = GWPlayer[wheel.choice[i]].character;

        /* MP4's outlined heads are MP5's wheel heads; guests read their own through the same numbers */
        HuSprGrpMemberSet(wheelGrp, WHEEL_SPR_FACE + i,
            HuSprCreate(HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x3B + character)), 70, 0));
        HuSprAttrSet(wheelGrp, WHEEL_SPR_FACE + i, HUSPR_ATTR_LINEAR);
        HuSprPosSet(wheelGrp, WHEEL_SPR_FACE + i, facePos[i][0], facePos[i][1]);
        HuSprZRotSet(wheelGrp, WHEEL_SPR_SEG + i, 120.0f * i);
        GWCharColorGet(character, &color);
        HuSprColorSet(wheelGrp, WHEEL_SPR_SEG + i, color.r, color.g, color.b);
    }
    HuSprPosSet(wheelGrp, WHEEL_SPR_SHADOW, 3.0f, 3.0f);
    HuSprColorSet(wheelGrp, WHEEL_SPR_SHADOW, 64, 64, 64);
    HuSprGrpPosSet(wheelGrp, 288.0f, 240.0f);
    HuSprGrpScaleSet(wheelGrp, 0.01f, 0.01f);
    wheel.mode = WHEEL_MODE_OPEN;
}

static BOOL WheelPressed(void)
{
    s32 angle = wheel.angle >> 4;

    if (wheel.count >= wheel.maxCount) {
        return TRUE;
    }
    if (BoardPauseActiveCheck()) {
        return FALSE;
    }
    if (!GWPlayer[wheel.player].com) {
        return (HuPadBtnDown[GWPlayer[wheel.player].port] & PAD_BUTTON_A) != 0;
    }
    return angle >= wheel.comAngle && angle < wheel.comAngle + 120;
}

static void WheelSpin(void)
{
    float angle = 0.0625f * wheel.angle;
    float speed = 0.0625f * wheel.speed;

    if (!wheel.stopF) {
        if (speed < WHEEL_SPEED) {
            speed += 0.7f;
            if (speed > WHEEL_SPEED) {
                speed = WHEEL_SPEED;
            }
        }
        else if (WheelPressed()) {
            wheel.stopF = TRUE;
        }
    }
    else {
        s32 part = (s32)angle % 120;

        if (speed < 0.5f && (part < 2 || part >= 118)) {
            speed += speed / 2.0f; /* not on a border */
        }
        speed *= 0.92f;
    }
    if (wheelSe != -1) {
        HuAudFXPitchSet(wheelSe, -(s16)(8191.0f - 8191.0f * (speed / WHEEL_SPEED)));
    }
    if (speed < 0.0000001f) {
        wheel.mode = WHEEL_MODE_RESULT;
        if (wheelSe != -1) {
            HuAudFXStop(wheelSe);
            wheelSe = -1;
        }
        HuAudFXPlay(WHEEL_SE_STOP);
    }
    angle += speed;
    if (angle >= 360.0f) {
        angle -= 360.0f;
    }
    HuSprZRotSet(wheelGrp, WHEEL_SPR_CURSOR, angle);
    HuSprZRotSet(wheelGrp, WHEEL_SPR_SHADOW, angle);
    wheel.angle = (s16)(16.0f * angle);
    wheel.speed = (s16)(16.0f * speed);
    wheel.result = (wheel.angle >> 4) / 120;
    if (wheel.result < 0) {
        wheel.result = 0;
    }
    else if (wheel.result > 2) {
        wheel.result = 2;
    }
}

static void WheelObjMain(OMOBJ *obj)
{
    if (wheel.killF || BoardIsKill()) {
        if (wheelSe != -1) {
            HuAudFXStop(wheelSe);
            wheelSe = -1;
        }
        if (wheelGrp != -1) {
            HuSprGrpKill(wheelGrp);
            wheelGrp = -1;
        }
        wheelObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (wheel.count < wheel.maxCount) {
        wheel.count++;
    }
    switch (wheel.mode) {
        case WHEEL_MODE_INIT:
            WheelInit();
            break;
        case WHEEL_MODE_OPEN:
            wheel.time += 3;
            if (wheel.time >= 90) {
                wheel.time = 90;
                wheel.mode = WHEEL_MODE_SPIN;
                wheelSe = HuAudFXPlay(WHEEL_SE_SPIN);
            }
            HuSprGrpScaleSet(wheelGrp, sind(wheel.time), sind(wheel.time));
            break;
        case WHEEL_MODE_SPIN:
            WheelSpin();
            break;
        case WHEEL_MODE_RESULT:
            if (wheel.blink < 90 && wheel.blink % 6 < 3) {
                HuSprAttrSet(wheelGrp, WHEEL_SPR_FACE + wheel.result, HUSPR_ATTR_DISPOFF);
            }
            else {
                HuSprAttrReset(wheelGrp, WHEEL_SPR_FACE + wheel.result, HUSPR_ATTR_DISPOFF);
            }
            if (++wheel.blink > 90) {
                wheel.mode = WHEEL_MODE_CLOSE;
            }
            break;
        case WHEEL_MODE_CLOSE:
            wheel.time -= 3;
            if (wheel.time <= 0) {
                wheel.time = 0;
                wheel.killF = TRUE;
            }
            HuSprGrpScaleSet(wheelGrp, sind(wheel.time), sind(wheel.time));
            break;
    }
}

s32 Item5WheelExec(s32 player)
{
    s32 i;
    s32 n = 0;

    if (HuDataDirFileCountGet(Item5DataNum(0)) < ITEM5_FILE_NUM) {
        OSReport("item5: no wheel pictures in %s, MP4's wheel instead\n", ITEM5_DATA_FILE);
        BoardCharWheelInit(player, 3);
        BoardCharWheelWait();
        return BoardCharWheelResultGet();
    }
    memset(&wheel, 0, sizeof(wheel));
    for (i = 0; i < 4; i++) {
        if (i != player) {
            wheel.choice[n++] = i;
        }
    }
    wheel.player = player;
    wheel.maxCount = GWPlayer[player].com ? 180 : 3600;
    wheelObj = omAddObjEx(boardObjMan, 0x103, 0, 0, -1, WheelObjMain);
    while (wheelObj != NULL) {
        HuPrcVSleep();
    }
    return wheel.choice[wheel.result];
}

/* ---- the Capsule Machine (capmachine.c) ------------------------------------------------------------------
 * MP5 boards have it standing beside a space. Here it springs up where the board's Item Shop is (the shop is put
 * away meanwhile), or on MP1-MP3's picture boards where the shop stand pops up, and leaves with the player. */
#define MACHINE_BALL_MAX 16
#define MACHINE_RADIUS 90.0f     /* the balls' centres stay this near to the bowl's */
#define MACHINE_BALL_DIST 60.0f  /* two balls: this far apart */
#define MACHINE_BAR_DIST 40.0f   /* a ball and a stirrer bar */
#define MACHINE_BOWL_Y 245.0f
#define MACHINE_FAR 300.0f       /* furthest from where the player stands */
#define MACHINE_NEAR 220.0f

/* MP4 sounds for MP5's BOARD_17 (it starts), 18 (stirring), 19 (the ball drops), 16 (it bounces) */
#define MACHINE_SE_RISE 0x32D
#define MACHINE_SE_STIR 0x344
#define MACHINE_SE_DROP 0x34A
#define MACHINE_SE_BOUNCE 0x32E
#define MACHINE_SE_LEAVE 0x330

typedef struct {
    Vec pos; /* in the bowl */
    Vec ofs;
    Vec rot;
    s16 model;
} ITEM5BALL;

typedef struct {
    s16 model[3];  /* machine, machine with its mouth open, stirrer */
    s16 shopModel; /* the building it stands in for, -1 = none */
    Vec pos;
    float rotY;
    float scale;
    float grow;    /* 0-1: springing up */
    float stirRot;
    s16 stirTime;
    s8 stirF;      /* the balls move */
    s8 killF;
    ITEM5BALL ball[MACHINE_BALL_MAX];
} ITEM5MACHINE;

static ITEM5MACHINE machine;
static OMOBJ *machineObj;

static const Vec barTbl[3] = { { 0.0f, -69.3f, -70.7f }, { -61.2f, -69.3f, 35.3f }, { 61.2f, -69.3f, 35.3f } };
static const Vec barRoot = { 0.0f, -140.0f, 0.0f };

/* push v out of 'other' until they are dist apart: adds the push to ofs */
static BOOL MachinePush(Vec *pos, Vec *other, float dist, float share, Vec *ofs, Vec *otherOfs)
{
    Vec dir;
    float mag;

    VECSubtract(pos, other, &dir);
    mag = VECMag(&dir);
    if (mag >= dist) {
        return FALSE;
    }
    if (mag == 0.0f) {
        dir.y = 1.0f;
    }
    else {
        VECNormalize(&dir, &dir);
    }
    VECScale(&dir, &dir, share * (dist - mag) + 0.0001f);
    VECAdd(ofs, &dir, ofs);
    if (otherOfs != NULL) {
        VECSubtract(otherOfs, &dir, otherOfs);
    }
    return TRUE;
}

/* CapMachineKakimazeMove: one frame of the balls falling, pushed by the bowl, each other and the three bars */
static void MachineBallMove(ITEM5MACHINE *m)
{
    ITEM5BALL *ball;
    Vec barEnd[3];
    Vec barDir[3];
    Vec dir;
    Mtx rot;
    float mag;
    float t;
    s32 hit;
    s32 try;
    s32 i;
    s32 j;

    for (ball = m->ball, i = 0; i < MACHINE_BALL_MAX; i++, ball++) {
        ball->pos.y -= 4.0f;
    }
    MTXRotDeg(rot, 'y', m->rotY + m->stirRot);
    for (i = 0; i < 3; i++) {
        MTXMultVec(rot, (Vec *)&barTbl[i], &barEnd[i]);
        VECSubtract(&barEnd[i], (Vec *)&barRoot, &barDir[i]);
    }
    for (try = 0; try < 10; try++) {
        hit = 0;
        for (ball = m->ball, i = 0; i < MACHINE_BALL_MAX; i++, ball++) {
            ball->ofs.x = ball->ofs.y = ball->ofs.z = 0.0f;
            mag = VECMag(&ball->pos);
            if (mag > MACHINE_RADIUS) {
                VECNormalize(&ball->pos, &dir);
                VECScale(&dir, &dir, mag - MACHINE_RADIUS + 0.0001f);
                VECSubtract(&ball->ofs, &dir, &ball->ofs);
            }
        }
        for (i = 0; i < MACHINE_BALL_MAX; i++) {
            for (j = 0; j < MACHINE_BALL_MAX; j++) {
                if (i != j) {
                    hit += MachinePush(&m->ball[i].pos, &m->ball[j].pos, MACHINE_BALL_DIST, 0.5f, &m->ball[i].ofs, &m->ball[j].ofs);
                }
            }
        }
        for (i = 0; i < 3; i++) {
            for (ball = m->ball, j = 0; j < MACHINE_BALL_MAX; j++, ball++) {
                VECSubtract(&ball->pos, (Vec *)&barRoot, &dir);
                t = VECDotProduct(&dir, &barDir[i]) * 0.0001f; /* the bars are 100 long */
                if (t >= 0.0f && t < 1.0f) {
                    VECScale(&barDir[i], &dir, t);
                    VECAdd(&dir, (Vec *)&barRoot, &dir);
                    if (MachinePush(&ball->pos, &dir, MACHINE_BAR_DIST, 1.0f, &ball->ofs, NULL)) {
                        hit++;
                        continue;
                    }
                }
                hit += MachinePush(&ball->pos, &barEnd[i], MACHINE_BAR_DIST, 1.0f, &ball->ofs, NULL);
            }
        }
        for (ball = m->ball, i = 0; i < MACHINE_BALL_MAX; i++, ball++) {
            VECAdd(&ball->pos, &ball->ofs, &ball->pos);
        }
        if (hit == 0) {
            break;
        }
    }
}

static void MachineDraw(ITEM5MACHINE *m)
{
    float wide = m->scale * ((m->grow <= 0.0f) ? 0.0f : 0.8f + 0.2f * m->grow);
    float tall = m->scale * m->grow;
    ITEM5BALL *ball;
    s32 i;

    for (i = 0; i < 3; i++) {
        BoardModelScaleSet(m->model[i], wide, tall, wide);
    }
    BoardModelRotYSet(m->model[2], m->rotY + m->stirRot);
    for (ball = m->ball, i = 0; i < MACHINE_BALL_MAX; i++, ball++) {
        if (ball->model == -1) {
            continue;
        }
        BoardModelPosSet(ball->model, m->pos.x + wide * ball->pos.x, m->pos.y + tall * (MACHINE_BOWL_Y + ball->pos.y),
            m->pos.z + wide * ball->pos.z);
        BoardModelRotSetV(ball->model, &ball->rot);
        BoardModelScaleSet(ball->model, 0.6f * wide, 0.6f * tall, 0.6f * wide);
    }
}

static void MachineObjMain(OMOBJ *obj)
{
    ITEM5MACHINE *m = &machine;
    s32 i;

    if (m->killF || BoardIsKill()) {
        for (i = 0; i < 3; i++) {
            BoardModelKill(m->model[i]);
        }
        for (i = 0; i < MACHINE_BALL_MAX; i++) {
            if (m->ball[i].model != -1) {
                BoardModelKill(m->ball[i].model);
            }
        }
        machineObj = NULL;
        omDelObjEx(HuPrcCurrentGet(), obj);
        return;
    }
    if (m->stirTime > 0) {
        m->stirTime--;
        m->stirRot += 4.0f;
        m->stirF = TRUE;
    }
    if (m->stirF) {
        MachineBallMove(m);
    }
    MachineDraw(m);
}

/* a machine model; its lamps and mouth are a shape motion, which MP4 (unlike MP5) doesn't start by itself */
static s16 MachineModelCreate(s32 file, s32 link)
{
    s16 model = BoardModelCreate(Item5DataNum(file), NULL, link);
    s16 id;

    if (model == -1) {
        return -1;
    }
    id = BoardModelIDGet(model);
    if (file != ITEM5_FILE_MACHINE + 2 && Hu3DData[id].motIdSrc != -1) {
        Hu3DMotionShapeSet(id, Hu3DData[id].motIdSrc);
        Hu3DModelAttrSet(id, HU3D_MOTATTR_SHAPE_PAUSE);
    }
    if (Hu3DData[id].motIdSrc != -1) {
        Hu3DModelAttrSet(id, HU3D_MOTATTR_PAUSE);
    }
    return model;
}

static void MachineLampSet(s32 no, BOOL onF, BOOL loopF)
{
    s16 id = BoardModelIDGet(machine.model[no]);

    Hu3DMotionShapeTimeSet(id, 0.0f);
    Hu3DModelAttrReset(id, HU3D_MOTATTR_SHAPE_PAUSE | HU3D_MOTATTR_SHAPE_LOOP);
    Hu3DModelAttrSet(id, onF ? loopF ? HU3D_MOTATTR_SHAPE_LOOP : HU3D_MOTATTR_NONE : HU3D_MOTATTR_SHAPE_PAUSE);
}

static BOOL MachineMouthDone(void)
{
    s16 id = BoardModelIDGet(machine.model[1]);

    if (id < 0 || Hu3DMotionShapeIDGet(id) == -1) {
        return TRUE;
    }
    return Hu3DData[id].motShapeWork.time >= Hu3DMotionShapeMaxTimeGet(id);
}

/* where it stands and looks; FALSE: no room for it here (the capsule is handed over without a machine) */
static BOOL MachinePlaceGet(s32 player, s16 shopModel, Vec *pos, float *rotY, s32 *entry)
{
    s32 space = GWPlayer[player].space_curr;
    Vec from;
    Vec dir;
    float dist;

    *entry = -1;
    if (shopModel != -1) {
        BoardModelPosGet(shopModel, pos);
        *entry = BoardSpaceLinkFlagSearch(0, space, 0x02000000);
        BoardSpacePosGet(0, (*entry != -1) ? *entry : space, &from);
    }
    else {
        s32 stand = Mp3StandSpaceGet(space);

        if (stand < 0) {
            return FALSE;
        }
        BoardSpacePosGet(0, stand, pos);
        BoardSpacePosGet(0, space, &from);
    }
    dir.x = pos->x - from.x;
    dir.y = 0.0f;
    dir.z = pos->z - from.z;
    dist = VECMag(&dir);
    if (dist < 1.0f) {
        BoardSpacePosGet(0, space, &from);
        dir.x = pos->x - from.x;
        dir.z = pos->z - from.z;
        dist = VECMag(&dir);
        if (dist < 1.0f) {
            return FALSE;
        }
    }
    VECScale(&dir, &dir, 1.0f / dist);
    if (shopModel != -1) {
        /* the shop is deeper than the machine: bring it up to where the player stops */
        if (dist > MACHINE_FAR) {
            dist = MACHINE_FAR;
        }
        if (dist < MACHINE_NEAR) {
            dist = MACHINE_NEAR;
        }
        pos->x = from.x + dir.x * dist;
        pos->z = from.z + dir.z * dist;
    }
    *rotY = atan2d(-dir.x, -dir.z);
    return TRUE;
}

static BOOL MachineCreate(Vec *pos, float rotY, float scale)
{
    static const s16 file[3] = { ITEM5_FILE_MACHINE, ITEM5_FILE_MACHINE + 1, ITEM5_FILE_MACHINE + 2 };
    ITEM5MACHINE *m = &machine;
    ITEM5BALL *ball;
    float radius;
    s32 i;

    memset(m, 0, sizeof(ITEM5MACHINE));
    m->pos = *pos;
    m->rotY = rotY;
    m->scale = scale;
    for (i = 0; i < 3; i++) {
        m->model[i] = MachineModelCreate(file[i], 0);
        if (m->model[i] == -1) {
            while (--i >= 0) {
                BoardModelKill(m->model[i]);
            }
            return FALSE;
        }
        BoardModelPosSetV(m->model[i], pos);
        BoardModelRotYSet(m->model[i], rotY);
        if (i < 2) {
            BoardModelLayerSet(m->model[i], 2);
        }
    }
    BoardModelVisibilitySet(m->model[1], 0);
    for (ball = m->ball, i = 0; i < MACHINE_BALL_MAX; i++, ball++) {
        ball->pos.x = 2.0f * frandf() - 1.0f;
        ball->pos.y = 2.0f * frandf() - 1.0f;
        ball->pos.z = 2.0f * frandf() - 1.0f;
        if (VECMag(&ball->pos) == 0.0f) {
            ball->pos.y = 1.0f;
        }
        VECNormalize(&ball->pos, &ball->pos);
        radius = MACHINE_RADIUS * frandf();
        VECScale(&ball->pos, &ball->pos, radius);
        ball->rot.x = 360.0f * frandf();
        ball->rot.y = 360.0f * frandf();
        ball->rot.z = 360.0f * frandf();
        ball->model = BoardModelCreate(OrbDataNum(Item5ShellFile(Item5NextGet(-1))), NULL, 1);
        if (ball->model != -1) {
            BoardModelAttrSet(ball->model, HU3D_ATTR_ZWRITE_OFF);
        }
    }
    for (i = 0; i < 500; i++) {
        MachineBallMove(m); /* MP5: they have settled before anybody sees them */
    }
    MachineDraw(m);
    machineObj = omAddObjEx(boardObjMan, 0x104, 0, 0, -1, MachineObjMain);
    return TRUE;
}

/* the spring of MP3's shop stands (mp3board.c StandScale): up past full height and back */
static void MachineGrow(BOOL upF)
{
    float t;

    if (upF) {
        for (t = 0.0f; t < 90.0f; t += 6.0f) {
            machine.grow = sind(t) / sind(50.0f);
            HuPrcVSleep();
        }
        for (; t > 50.0f; t -= 6.0f) {
            machine.grow = sind(t) / sind(50.0f);
            HuPrcVSleep();
        }
        machine.grow = 1.0f;
        return;
    }
    for (t = 50.0f; t > 0.0f; t -= 5.0f) {
        machine.grow = sind(t) / sind(50.0f);
        HuPrcVSleep();
    }
    machine.grow = 0.0f;
}

/* CapMachineExec up to the ball in the player's hands. FALSE: there is no machine here, nothing was shown. */
BOOL Item5MachineOpen(s32 player, s16 shopModel, float scale)
{
    Vec pos;
    Vec rot;
    Vec ofs;
    float rotY;
    s32 entry;

    if (!MachinePlaceGet(player, shopModel, &pos, &rotY, &entry)) {
        OSReport("item5: no place for the Capsule Machine at space %d\n", GWPlayer[player].space_curr);
        return FALSE;
    }
    if (!MachineCreate(&pos, rotY, scale)) {
        OSReport("item5: the Capsule Machine did not load\n");
        return FALSE;
    }
    machine.shopModel = shopModel;
    BoardStatusShowSetAll(0);
    BoardPlayerIdleSet(player);
    if (shopModel != -1) {
        BoardModelVisibilitySet(shopModel, 0);
        rot.x = -10.0f;
        rot.y = rotY;
        rot.z = 0.0f;
        ofs.x = 0.0f;
        ofs.y = 200.0f * scale;
        ofs.z = 0.0f;
        BoardCameraMotionStartEx(machine.model[0], &rot, &ofs, 1500.0f * scale, -1.0f, 27);
    }
    omVibrate(player, 12, 6, 6);
    HuAudFXPlay(MACHINE_SE_RISE);
    MachineGrow(TRUE);
    if (entry != -1) {
        BoardPlayerRotYSet(player, 180.0f + rotY);
        BoardPlayerMoveBetween(player, GWPlayer[player].space_curr, entry);
        BoardPlayerIdleSet(player);
    }
    BoardPlayerRotYSet(player, 180.0f + rotY);
    BoardCameraMotionWait();
    BoardStatusShowSetForce(player);
    BoardStatusShowSet(player, 1);
    MachineLampSet(0, TRUE, TRUE);
    Item5Say("OK! I'll give you a capsule.\nI wonder what it will be?\nHere it comes...", ITEM5_NOINS, ITEM5_NOINS);
    return TRUE;
}

void Item5MachineBallGive(s32 player, s32 capsule)
{
    ITEM5MACHINE *m = &machine;
    Vec from;
    Vec to;
    Vec pos;
    float t;
    s16 model;
    s32 i;

    m->stirTime = 60;
    HuAudFXPlay(MACHINE_SE_STIR);
    while (m->stirTime > 0) {
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(m->model[0], 0);
    BoardModelVisibilitySet(m->model[1], 1);
    MachineLampSet(1, TRUE, FALSE);
    HuPrcSleep(30);
    model = BoardModelCreate(OrbDataNum(Item5ShellFile(capsule)), NULL, 0);
    HuAudFXPlay(MACHINE_SE_DROP);
    if (model != -1) {
        BoardModelScaleSet(model, 0.5f, 0.5f, 0.5f);
        BoardModelAttrSet(model, HU3D_ATTR_ZWRITE_OFF);
        BoardModelLayerSet(model, 3);
        BoardPlayerPosGet(player, &to);
        from.x = m->pos.x + 90.0f * m->scale * sind(m->rotY);
        from.y = m->pos.y;
        from.z = m->pos.z + 90.0f * m->scale * cosd(m->rotY);
        for (i = 0; i < 32; i++) {
            t = i / 32.0f;
            pos.x = from.x + t * (to.x - from.x);
            pos.y = 20.0f + from.y + t * (to.y - from.y) + 30.0f * fabs(cosd(315.0f * t - 45.0f));
            pos.z = from.z + t * (to.z - from.z);
            BoardModelPosSetV(model, &pos);
            if (i == 12) {
                HuAudFXPlay(MACHINE_SE_BOUNCE);
            }
            HuPrcVSleep();
        }
        BoardModelKill(model);
    }
    while (!MachineMouthDone()) {
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(m->model[0], 1);
    BoardModelVisibilitySet(m->model[1], 0);
    MachineLampSet(0, FALSE, FALSE);
    omVibrate(player, 12, 4, 2);
}

/* the machine goes, the shop is back. walkF: the player walks back to the space (FALSE: the capsule moved them) */
void Item5MachineClose(s32 player, BOOL walkF)
{
    s16 shopModel = machine.shopModel;
    s32 entry = -1;

    if (shopModel != -1) {
        entry = BoardSpaceLinkFlagSearch(0, GWPlayer[player].space_curr, 0x02000000);
    }
    if (walkF && entry != -1) {
        BoardPlayerRotYSet(player, machine.rotY);
        BoardPlayerMoveBetween(player, entry, GWPlayer[player].space_curr);
        BoardPlayerIdleSet(player);
    }
    HuAudFXPlay(MACHINE_SE_LEAVE);
    MachineGrow(FALSE);
    machine.killF = TRUE;
    while (machineObj != NULL) {
        HuPrcVSleep();
    }
    if (shopModel != -1) {
        BoardModelVisibilitySet(shopModel, 1);
    }
    BoardStatusShowSet(player, 0);
    if (shopModel != -1) {
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
        BoardCameraViewSet(1);
        BoardCameraMotionWait();
    }
    BoardStatusShowSetAll(1);
}
