/* The partner roulette booths, one per corner, the same on all six duel maps (duel01 func_8010DD3C / 8010E348
 * create, func_8010DDEC the rocking, func_8010E1B4 opening, func_8010F12C the roulette picture, func_8010F99C the
 * whole scene; duel02-06 the same code and the same numbers but for the spaces). The player walks to the front of
 * its booth and hits it, the booth rocks while the roulette turns, then the new partner hops out of the smoke. */
#include "duel.h"

/* D_8011887E: the corner's own space, the space in front of the booth, the booth: player 0 (blue), 1 (red) */
static const s16 boothSpace[MP3DUEL_BOARDS][2][3] = {
    { { 28, 36, 37 }, { 27, 31, 38 } }, /* Gate Guy */
    { { 30, 33, 34 }, { 29, 35, 36 } }, /* Arrowhead */
    { { 24, 28, 29 }, { 23, 30, 31 } }, /* Pipesqueak */
    { { 27, 28, 29 }, { 26, 36, 35 } }, /* Blowhard */
    { { 30, 33, 34 }, { 29, 41, 32 } }, /* Mr. Mover */
    { { 21, 26, 27 }, { 22, 29, 30 } }, /* Backtrack */
};
#define BS_START 0
#define BS_FRONT 1
#define BS_BOOTH 2

#define BOOTH_SCALE (MP3D_MDL_SCALE * 1.6666666f) /* ovl 0x81 D_80101C48 [0x32] [0x33] [0x35] [0x4E] */
#define WALK_SPEED(mp3) ((mp3) * MP3D_UNIT * 0.5f) /* MP3 units a 30 fps frame -> MP4 units a frame */

/* D_80118F84: each partner's voice (MP3 sound) */
static const s16 partnerVoice[MP3DUEL_PARTNERS] = { 602, 603, 664, 598, 599, 605, 675, 676, 674, 487, 677, 672 };

static s16 boothMdl[2] = { -1, -1 };
static HUPROCESS *rockProc;
static s32 rockPlayer;
static float rockAngle, rockAmp;

/* the new partner, between the booth and its place beside the player */
static s16 newMdl = -1;
static s16 newMot[2];
static s32 newId = -1;
static Vec newPos;
static float newRot;

static void SpacePos(s32 player, s32 which, Vec *pos)
{
    DuelSpacePos(boothSpace[DW->board][player][which], pos);
}

void DuelBoothCreate(void)
{
    Vec pos, front;
    s32 i;

    rockProc = NULL;
    newMdl = -1;
    newMot[0] = newMot[1] = -1;
    for (i = 0; i < 2; i++) {
        boothMdl[i] = Hu3DModelCreateFile(MP3D_FILE_BOOTH(i));
        if (boothMdl[i] < 0) {
            continue;
        }
        SpacePos(i, BS_BOOTH, &pos);
        SpacePos(i, BS_FRONT, &front);
        Hu3DModelCameraSet(boothMdl[i], 1);
        Hu3DModelLayerSet(boothMdl[i], 1);
        Hu3DModelScaleSet(boothMdl[i], BOOTH_SCALE, BOOTH_SCALE, BOOTH_SCALE);
        Hu3DModelPosSet(boothMdl[i], pos.x, pos.y, pos.z);
        Hu3DModelRotSet(boothMdl[i], 0.0f, DuelAngleTo(&pos, &front), 0.0f);
        Hu3DMotionTimeSet(boothMdl[i], 0.0f);
        Hu3DModelAttrReset(boothMdl[i], HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(boothMdl[i], HU3D_MOTATTR_PAUSE);
    }
}

/* ---- the booth's moves -------------------------------------------------------------------------------- */

/* func_8010DDEC: rolls about its own axis, sin(45 degrees a frame) x 10 degrees */
static void RockProc(void)
{
    while (TRUE) {
        if (boothMdl[rockPlayer] >= 0) {
            MTXRotRad(Hu3DData[boothMdl[rockPlayer]].mtx, 'z', MTXDegToRad(sind(rockAngle) * rockAmp));
        }
        rockAngle += 45.0f;
        if (rockAngle >= 360.0f) {
            rockAngle -= 360.0f;
        }
        DUEL_SLEEP(1);
    }
}

static void RockStart(s32 player)
{
    Vec pos, booth;

    DuelPlayerPosGet(player, &pos);
    SpacePos(player, BS_BOOTH, &booth);
    rockPlayer = player;
    rockAmp = 10.0f;
    rockAngle = (pos.x <= booth.x) ? 180.0f : 0.0f;
    rockProc = HuPrcChildCreate(RockProc, 0x1000, 0x800, 0, HuPrcCurrentGet());
}

static void RockStop(void)
{
    if (rockProc == NULL) {
        return;
    }
    while (rockAmp > 0.0f) {
        rockAmp -= 1.0f;
        DUEL_SLEEP(1);
    }
    HuPrcKill(rockProc);
    rockProc = NULL;
    if (boothMdl[rockPlayer] >= 0) {
        MTXIdentity(Hu3DData[boothMdl[rockPlayer]].mtx);
    }
}

/* func_8010E1B4: the door opens while the booth bounces, 36 frames */
static void OpenProc(void)
{
    s16 m = boothMdl[rockPlayer];
    float amp = 0.5f;
    s32 t;

    for (t = 0; t < 36; t++) {
        Hu3DModelScaleSet(m, BOOTH_SCALE, BOOTH_SCALE * (1.0f - cosd(t * 60.0f) * amp), BOOTH_SCALE);
        amp -= 1.0f / 72.0f;
        DUEL_SLEEP(1);
    }
    Hu3DModelScaleSet(m, BOOTH_SCALE, BOOTH_SCALE, BOOTH_SCALE);
    HuPrcEnd();
}

static void BoothOpen(s32 player)
{
    s16 m = boothMdl[player];

    if (m < 0) {
        return;
    }
    rockPlayer = player;
    Hu3DModelAttrReset(m, HU3D_MOTATTR_PAUSE | HU3D_MOTATTR_REV);
    Hu3DMotionTimeSet(m, 0.0f);
    Hu3DMotionSpeedSet(m, 3.0f); /* MP3's 1.5 */
    HuPrcChildCreate(OpenProc, 0x1000, 0x800, 0, HuPrcCurrentGet());
}

/* func_8010E2F8: the door shuts, the opening played backward */
static void BoothClose(s32 player)
{
    s16 m = boothMdl[player];

    if (m < 0) {
        return;
    }
    Hu3DMotionTimeSet(m, Hu3DMotionMaxTimeGet(m) - 1.0f);
    Hu3DMotionSpeedSet(m, 2.0f);
    Hu3DModelAttrSet(m, HU3D_MOTATTR_REV);
}

/* ---- walking ------------------------------------------------------------------------------------------ */

/* func_800EC1E4: the duelist alone (its partners wait), from where it stands */
static void Walk(s32 player, Vec *to, float speed, BOOL camera)
{
    Vec from, pos;
    float dx, dz;
    s32 t, time;

    DuelPlayerPosGet(player, &from);
    dx = to->x - from.x;
    dz = to->z - from.z;
    time = (s32)(sqrtf(dx * dx + dz * dz) / speed);
    if (time < 1) {
        time = 1;
    }
    DuelPlayerFace(player, to);
    DuelPlayerMot(player, DUEL_MOT_WALK, TRUE);
    for (t = 1; t <= time; t++) {
        VECSubtract(to, &from, &pos);
        VECScale(&pos, &pos, (float)t / time);
        VECAdd(&from, &pos, &pos);
        DuelPlayerPosSet(player, &pos);
        if (camera) {
            DuelViewTarget(&pos);
        }
        HuPrcVSleep();
    }
}

static void PlayerTurn(s32 player, float to, s32 time)
{
    float from = DuelPlayerRotGet(player);
    float d = to - from;
    s32 t;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    for (t = 1; t <= time; t++) {
        DuelPlayerRot(player, from + d * t / time);
        HuPrcVSleep();
    }
}

static void NewUpdate(void)
{
    if (newMdl >= 0) {
        Hu3DModelPosSet(newMdl, newPos.x, newPos.y, newPos.z);
        Hu3DModelRotSet(newMdl, 0.0f, newRot, 0.0f);
    }
}

/* ---- smoke ---------------------------------------------------------------------------------------------- */

static s16 PuffCreate(s32 file, Vec *at, float x, float y, float z, float speed)
{
    s16 m = Hu3DModelCreateFile(file);

    if (m < 0) {
        return -1;
    }
    Hu3DModelCameraSet(m, 1);
    Hu3DModelLayerSet(m, 2);
    Hu3DModelScaleSet(m, BOOTH_SCALE, BOOTH_SCALE, BOOTH_SCALE);
    Hu3DModelPosSet(m, at->x + x * MP3D_UNIT, at->y + y * MP3D_UNIT, at->z + z * MP3D_UNIT);
    Hu3DModelAttrReset(m, HU3D_MOTATTR_LOOP);
    Hu3DMotionSpeedSet(m, speed * 2.0f); /* MP3's two keys a frame (DuelMotStart) */
    return m;
}

/* func_80110068: the partner standing there goes, in three puffs of smoke */
void DuelBoothLeave(s32 player, s32 slot)
{
    static const float ofs[3][2] = { { 0.0f, 0.5f }, { -0.5f, 0.5f }, { 0.5f, 0.5f } };
    Vec pos;
    s16 puff[3];
    s32 i, t;

    if (DuelPartnerMdl(player, slot) < 0) {
        return;
    }
    DuelPartnerPosGet(player, slot, &pos);
    for (i = 0; i < 3; i++) {
        puff[i] = PuffCreate(MP3D_FILE_PUFF_GO, &pos, ofs[i][0], ofs[i][1] + 2.0f, 0.0f, 2.4f);
    }
    HuPrcVSleep();
    DuelFX(0x1CB, 0x363);
    DuelPartnerRemove(player, slot);
    DuelPartnerKill(player, slot);
    DuelStatusUpdate();
    for (t = 0; t < 120 && puff[0] >= 0 && !Hu3DMotionEndCheck(puff[0]); t++) {
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        if (puff[i] >= 0) {
            Hu3DModelKill(puff[i]);
        }
    }
}

/* ---- the roulette picture (func_8010F12C) ---------------------------------------------------------------- */

typedef struct {
    s16 win;
    s16 grp;
    ANIMDATA *anim[3];
} ROULPIC;

#define PIC_X(x) ((x) * 1.8f) /* MP3's 320 x 240 -> MP4's 576 x 480 sprite screen */
#define PIC_Y(y) ((y) * 2.0f)

static void PicPos(ROULPIC *r, float ofs)
{
    static const s16 base[3] = { -80, -160, -80 }; /* frame, name, face (D_80118F60) */
    s32 i;

    HuWinPosSet(r->win, PIC_X(60), PIC_Y(55.0f + ofs));
    for (i = 0; i < 3; i++) {
        HuSprPosSet(r->grp, i, PIC_X(160), PIC_Y(base[i] + 215 + ofs));
    }
}

static void PicCreate(ROULPIC *r, s32 player, s32 face)
{
    static const s32 file[3] = { 131, 132, 133 };
    GXColor bg = { 0x43, 0x05, 0x01, 0xFF };
    s32 i;

    r->win = HuWinCreate(PIC_X(60), PIC_Y(-145), 360, 320, 0);
    HuWinBGColSet(r->win, &bg);
    HuWinBGTPLvlSet(r->win, 0.75f);
    r->grp = HuSprGrpCreate(3);
    for (i = 0; i < 3; i++) {
        void *data = HuDataSelHeapReadNum(MP3D_FILE(file[i]), HU_MEMNUM_OVL, HEAP_MODEL);

        r->anim[i] = (data != NULL) ? HuSprAnimRead(data) : NULL;
        if (r->anim[i] != NULL) {
            HuSprGrpMemberSet(r->grp, i, HuSprCreate(r->anim[i], 100 + i, (i == 2) ? face : player));
            HuSprAttrSet(r->grp, i, HUSPR_ATTR_NOANIM);
            HuSprScaleSet(r->grp, i, 1.8f, 2.0f);
        }
    }
    PicPos(r, -200.0f);
}

static void PicKill(ROULPIC *r)
{
    s32 i;

    HuSprGrpKill(r->grp); /* frees each picture with its last sprite */
    HuWinKill(r->win);
    for (i = 0; i < 3; i++) {
        r->anim[i] = NULL;
    }
}

/* func_8010EDA0: the partner a Hard / Very Hard COM hopes for, else -1 */
static s32 ComWant(s32 player)
{
    /* D_80118760 (6 and 7 of 10 times), and one list per character: its own favourite, then this order */
    static const s8 list[12][2] = { { 7, 30 }, { 6, 30 }, { 4, 30 }, { 1, 30 }, { 11, 30 }, { 8, 20 }, { 3, 20 },
        { 10, 20 }, { 0, 20 }, { 2, 20 }, { 9, 20 }, { 5, 20 } };
    static const s8 own[8] = { 0, 1, 2, 4, 3, 5, 7, 6 }; /* MP3 character order */
    MP3DUELPLAYER *p = DP(player);
    s32 r = DuelRand(10);
    s32 i;

    if (p->diff < 2) {
        return -1;
    }
    if (p->p.id[0] >= 0 || p->p.id[1] >= 0) {
        if (r < 6) {
            return (p->p.id[1] >= 0) ? p->p.id[1] : p->p.id[0]; /* the same one twice: 1F08 / 1F09 */
        }
        if (r < 8) {
            for (i = 0; i < MP3DUEL_PARTNERS; i++) {
                if (DuelRand(100) < list[i][1]) {
                    return list[i][0];
                }
            }
            return -1;
        }
    }
    if (DuelRand(100) < 50) {
        return own[p->mp3chr & 7];
    }
    for (i = 0; i < MP3DUEL_PARTNERS; i++) {
        if (DuelRand(100) < list[i][1] - 10) {
            return list[i][0];
        }
    }
    return -1;
}

typedef struct {
    s32 player;
    BOOL lucky;
    s32 result; /* -1 while it turns */
} ROULWORK;

static ROULWORK roul;

static void RoulProc(void)
{
    ROULPIC pic;
    s8 order[MP3DUEL_PARTNERS];
    s32 player = roul.player;
    BOOL com = DuelIsCom(player);
    s32 comWait = -1, want = -1, last = -1;
    s32 i, k, t;
    float bgA = 0.0f, bgB = 90.0f;

    PicCreate(&pic, player, DuelRand(MP3DUEL_PARTNERS));
    for (i = 90; i < 180; i += 15) {
        PicPos(&pic, sind(i) * -200.0f);
        DUEL_SLEEP(1);
    }
    for (i = 0; i < 180; i += 20) {
        PicPos(&pic, sind(i) * -50.0f);
        DUEL_SLEEP(1);
    }
    for (i = 0; i < 180; i += 20) {
        PicPos(&pic, sind(i) * -30.0f);
        DUEL_SLEEP(1);
    }
    PicPos(&pic, 0.0f);
    if (com) {
        comWait = DuelRand(10) + 10;
        want = ComWant(player);
        if (roul.lucky && want >= 0) {
            comWait = 5; /* it counts only while its partner shows */
        }
    }
    for (i = 0; i < MP3DUEL_PARTNERS; i++) {
        order[i] = i;
    }
    while (roul.result < 0) {
        for (i = MP3DUEL_PARTNERS - 1; i > 0; i--) { /* func_800E0310: shuffled every round */
            s8 s = order[i];

            k = DuelRand(i + 1);
            order[i] = order[k];
            order[k] = s;
        }
        if (order[0] == last) {
            order[0] = order[MP3DUEL_PARTNERS - 1];
            order[MP3DUEL_PARTNERS - 1] = last;
        }
        for (i = 0; i < MP3DUEL_PARTNERS && roul.result < 0; i++) {
            DuelFX(0x1C8, 0);
            last = order[i];
            HuSprBankSet(pic.grp, 2, last);
            for (t = (roul.lucky ? 16 : 1) * 2; t > 0; t--) {
                if (com) {
                    if (!(t & 1) && (!roul.lucky || want < 0 || want == last) && --comWait <= 0) {
                        roul.result = last;
                        break;
                    }
                } else if (HuPadBtnDown[DP(player)->pad] & PAD_BUTTON_A) {
                    roul.result = last;
                    break;
                }
                if (roul.lucky && !(t & 1)) { /* func_8010EFBC: the Lucky Roulette glows */
                    GXColor bg;

                    bg.r = 0x43;
                    bg.g = fabs(sind(bgB)) * 128.0f;
                    bg.b = fabs(sind(bgA)) * 64.0f;
                    bg.a = 0xFF;
                    HuWinBGColSet(pic.win, &bg);
                    bgB += 6.0f;
                    bgA += 3.0f;
                }
                HuPrcVSleep();
            }
        }
    }
    DuelFX(partnerVoice[roul.result], 2);
    DUEL_SLEEP(30);
    PicKill(&pic);
    roul.player = -1;
    HuPrcEnd();
}

/* ---- the scene (func_8010F99C) ------------------------------------------------------------------------- */

s32 DuelPartnerRoulette(s32 player, BOOL lucky)
{
    static const float smoke[4][3] = { { 4.0f, 4.0f, -4.0f }, { -4.0f, -2.0f, -4.0f }, { 4.0f, 0.0f, 4.0f },
        { -4.0f, 2.0f, 4.0f } };
    Vec start, front, booth, at, pos;
    s16 puff[4];
    s32 i, t;
    float h;

    if (lucky) {
        DuelMesId(player, 0x1F07, NULL, NULL);
    }
    DuelWinClose();
    SpacePos(player, BS_START, &start);
    SpacePos(player, BS_FRONT, &front);
    SpacePos(player, BS_BOOTH, &booth);
    Walk(player, &front, WALK_SPEED(3.0f), TRUE);
    DuelPlayerFace(player, &booth);
    DuelPlayerMot(player, DUEL_MOT_JUMP, FALSE); /* MP3 motion 7: the hit */
    DUEL_SLEEP(8);
    DuelFX(0x1C9, 0x316);
    RockStart(player);
    DuelPlayerFaceCam(player);
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
    roul.player = player;
    roul.lucky = lucky;
    roul.result = -1;
    HuPrcChildCreate(RoulProc, 0x1000, 0x2000, 0, HuPrcCurrentGet());
    Walk(player, &start, WALK_SPEED(2.0f), FALSE);
    DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
    PlayerTurn(player, 0.0f, 16);
    while (roul.player >= 0) {
        HuPrcVSleep();
    }
    at = booth;
    at.y += 26.0f * MP3D_UNIT;
    DuelViewTarget(&at);
    DUEL_SLEEP(16);
    RockStop();
    DuelFX(0x1CA, 0x32D);
    BoothOpen(player);
    DUEL_SLEEP(20);
    newId = roul.result;
    newMdl = Hu3DModelCreateFile(MP3D_FILE_PARTNER(newId));
    newPos = at;
    newRot = DuelAngleTo(&booth, &front);
    if (newMdl >= 0) {
        Hu3DModelCameraSet(newMdl, 1);
        Hu3DModelLayerSet(newMdl, 1);
        h = DuelPartnerScale(newId);
        Hu3DModelScaleSet(newMdl, h, h, h);
        for (i = 0; i < 2; i++) {
            newMot[i] = Hu3DMotionCreateFile(MP3D_FILE_PMOT(newId, i));
        }
        if (newMot[0] >= 0) {
            DuelMotStart(newMdl, newMot[0], 0.0f, TRUE);
            Hu3DModelAttrSet(newMdl, HU3D_MOTATTR_LOOP);
        }
        Hu3DModelAttrSet(newMdl, HU3D_ATTR_DISPOFF);
        NewUpdate();
    }
    for (i = 0; i < 4; i++) {
        puff[i] = PuffCreate(MP3D_FILE_PUFF, &at, smoke[i][0], smoke[i][1], smoke[i][2], 1.0f);
        if (i == 3 && newMdl >= 0) {
            Hu3DModelAttrReset(newMdl, HU3D_ATTR_DISPOFF);
        }
        DUEL_SLEEP(4);
    }
    DUEL_SLEEP(25);
    for (i = 0; i < 4; i++) {
        if (puff[i] >= 0) {
            Hu3DModelKill(puff[i]);
        }
    }
    /* out of the booth: 20 frames, up and down to the space in front of it */
    for (t = 1; t <= 40; t++) {
        float f = t / 40.0f;

        newPos.x = booth.x + (front.x - booth.x) * f;
        newPos.z = booth.z + (front.z - booth.z) * f;
        newPos.y = front.y + (26.0f + 40.0f * f - 66.0f * f * f) * MP3D_UNIT;
        NewUpdate();
        DuelViewTarget(&newPos);
        HuPrcVSleep();
    }
    BoothClose(player);
    DuelPlayerPosGet(player, &pos);
    DuelViewTarget(&pos);
    DUEL_SLEEP(16);
    return newId;
}

/* func_80110068, the last part: the partner walks (on Pipesqueak it hops: the way crosses a step) to its place
   and turns the way the player looks; from here on it is the player's (DuelPartnersRefresh) */
void DuelBoothJoin(s32 player, s32 slot)
{
    Vec from = newPos, to;
    float dx, dz, rot, d;
    s32 t, time;

    if (newMdl < 0) {
        return;
    }
    DuelPartnerSpotGet(player, slot, &to);
    newRot = DuelAngleTo(&from, &to);
    if (newMot[1] >= 0) {
        DuelMotStart(newMdl, newMot[1], 6.0f, TRUE);
    }
    dx = to.x - from.x;
    dz = to.z - from.z;
    time = (s32)(sqrtf(dx * dx + dz * dz) / WALK_SPEED(3.0f));
    if (time < 1) {
        time = 1;
    }
    for (t = 1; t <= time; t++) {
        float f = (float)t / time;

        newPos.x = from.x + dx * f;
        newPos.z = from.z + dz * f;
        newPos.y = from.y + (to.y - from.y) * f;
        if (DW->board == 2) {
            newPos.y += sind(f * 180.0f) * 10.0f * MP3D_UNIT;
        }
        NewUpdate();
        HuPrcVSleep();
    }
    rot = newRot;
    d = DuelPlayerRotGet(player) - rot;
    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    for (t = 1; t <= 14; t++) {
        newRot = rot + d * t / 14.0f;
        NewUpdate();
        HuPrcVSleep();
    }
    Hu3DModelKill(newMdl);
    for (t = 0; t < 2; t++) {
        if (newMot[t] >= 0) {
            Hu3DMotionKill(newMot[t]);
        }
    }
    newMdl = -1;
}
