#include "game/audio.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/window.h"
#include "game/wipe.h"
#include "game/bowser_mode.h"
#include "game/board/mp1mg.h"

#include "REL/modeseldll.h"
#include "ext_math.h"

#ifndef __MWERKS__
#include "game/esprite.h"
#include "game/thpmain.h"
#endif

/* Deluxe Cruise: a 7th ticket (model 24) and Duel Mode (MP3's Duel Maps): an 8th ticket (model 25) sit just
 * before the last ticket (Whomp & Thwomp, model 21). Ticket position 5 is Deluxe Cruise, 6 Duel Mode and 7 the
 * extra mode. */
#define MSEL_TICKET_NUM 8
#define MSEL_TICKET_DX 5
#define MSEL_TICKET_DUEL 6

s16 lbl_1_data_80[] = { 16, 17, 18, 19, 20, 24, 25, 21 };

s32 lbl_1_data_8C[] = { DATA_MAKE_NUM(DATADIR_MODESEL, 0x30), DATA_MAKE_NUM(DATADIR_MODESEL, 0x32), DATA_MAKE_NUM(DATADIR_MODESEL, 0x34),
    DATA_MAKE_NUM(DATADIR_MODESEL, 0x36), DATA_MAKE_NUM(DATADIR_MODESEL, 0x38), DATA_MAKE_NUM(DATADIR_MODESEL, 0x3E), DATA_MAKE_NUM(DATADIR_MODESEL, 0x42),
    DATA_MAKE_NUM(DATADIR_MODESEL, 0x3A) };

s32 lbl_1_data_A4[] = { DATA_MAKE_NUM(DATADIR_MODESEL, 0x31), DATA_MAKE_NUM(DATADIR_MODESEL, 0x33), DATA_MAKE_NUM(DATADIR_MODESEL, 0x35),
    DATA_MAKE_NUM(DATADIR_MODESEL, 0x37), DATA_MAKE_NUM(DATADIR_MODESEL, 0x39), DATA_MAKE_NUM(DATADIR_MODESEL, 0x3F), DATA_MAKE_NUM(DATADIR_MODESEL, 0x43),
    DATA_MAKE_NUM(DATADIR_MODESEL, 0x3B) };

/* Deluxe Cruise description: MP4 window text (0x85 is the period).
 * Kept short so it fits the window sized for the game's own lines. */
static char mselDeluxeText[] = "Eight players play team Mini\x3DGames\x85\n"
                                     "Two players share each controller\x85";

/* Duel Mode description */
static char mselDuelText[] = "Two players battle on Duel Maps\x85\n"
                                   "Partners fight at their side\x85";

/* entry 5 (Deluxe Cruise) is set to the text above when the menu opens:
 * MWCC does not take a pointer cast in a static initializer */
u32 lbl_1_data_BC[] = { MAKE_MESSID(17, 1), MAKE_MESSID(17, 2), MAKE_MESSID(17, 3), MAKE_MESSID(17, 4), MAKE_MESSID(17, 5),
    0, 0, MAKE_MESSID(17, 6) };

/* Mode name banner: positions 0-4 use banks 0-4 of the game's banner
 * (sprite 10), the extra mode uses bank 5, Deluxe Cruise shows its own
 * banner (sprite 11) and Duel Mode its own (sprite 12). */
static void MselBannerSet(s16 pos)
{
    s32 spr = (pos == MSEL_TICKET_DX) ? 11 : (pos == MSEL_TICKET_DUEL) ? 12 : 10;
    s32 k;

    for (k = 10; k <= 12; k++) {
        if (k == spr) {
            espAttrReset(lbl_1_bss_152[k], HUSPR_ATTR_DISPOFF);
        }
        else {
            espAttrSet(lbl_1_bss_152[k], HUSPR_ATTR_DISPOFF);
        }
    }
    if (spr == 10) {
        espBankSet(lbl_1_bss_152[10], (pos > MSEL_TICKET_DUEL) ? pos - 2 : pos);
    }
}

static void MselBannerPos(float x, float y)
{
    espPosSet(lbl_1_bss_152[10], x, y);
    espPosSet(lbl_1_bss_152[11], x, y);
    espPosSet(lbl_1_bss_152[12], x, y);
}

s16 lbl_1_bss_82;
s16 lbl_1_bss_80;

/* Bowser Mode: after Party Mode is picked (before the party setup and
 * character select), ask whether to play with Bowser Mode. The answer goes
 * into the mailbox (bowserModeWork.wanted) and the board turns Bowser Mode
 * on only when it is set. Text is letters, digits and spaces only (see
 * bowser_mode_board.c); byte 15 marks a choice. Returns 0 to go on, -1 if
 * B was pressed (stay on the mode list). */
#define BOWSER_LAUGH_FX 58

static const char bowserModeAskText[] = "Play with Bowser Mode\n\x0FYes      \x0FNo";

static s32 BowserModeAsk(s16 mode)
{
    s16 choice;

    if (mode != 0) {
        BowserModeWantedSet(0);
        return 0;
    }
    HuWinMesSet(lbl_1_bss_82, PPC_MES_PTR(bowserModeAskText));
    HuWinMesWait(lbl_1_bss_82);
    choice = HuWinChoiceGet(lbl_1_bss_82, 0);
    if (choice < 0) {
        return -1;
    }
    BowserModeWantedSet(choice == 0);
    if (choice == 0) {
        /* Yes: Bowser laughs. Sound 58 (0x3A) is the game's own Bowser laugh,
         * the one the board's Bowser and several minigames play (m457 names
         * it MSM_SE_BOWSER_LAUGH). It sits in the low, always loaded sound
         * range, next to the menu's cursor/decide sounds 0-3. */
        HuAudFXPlay(BOWSER_LAUGH_FX);
        HuPrcSleep(45); /* let the laugh start before the menu fades out */
    }
    return 0;
}

void fn_1_3668(void);

/* Deluxe Cruise and Duel Mode tickets out of the envelope. The envelope's ticket model
 * (model 15) holds only the game's six tickets, so while its motion plays the
 * Deluxe Cruise ticket (model 24) and the Duel Mode ticket (model 25) follow at 1/3 and 2/3
 * between the two tickets they sit between in the fan: Present Room ("present") and the extra mode
 * ("star_room"). Their own motions are paused at time 0, where they stand at
 * their fan poses (MSEL_xx_FAN_*, motion keys in modesel.bin files 0x3D / 0x41), so
 * the model transform is the wanted pose times the inverse of that fan pose.
 * modesel-duel-test1.bin (mp3-port/duel/modesel/build_modesel3.py) moves the envelope tickets' end keys
 * onto the 8-ticket fan, so no ticket jumps when the separate ticket models take over. */
#define MSEL_DX_SHOW_TIME 72.0f /* the envelope tickets are dimmed before this */
/* the fan is not quite straight: at the end the point between the two neighbours is this far from the
 * ticket's own spot, so the offset is blended in while the tickets fan out (envelope motion frames 130-190) */
typedef struct {
    s16 model;      /* lbl_1_bss_19A index */
    float f;        /* 0 = present, 1 = star_room */
    float fanX, fanY, fanZ, fanRot;
    float endDX, endDY;
} MSELFOLLOW;

static const MSELFOLLOW mselFollow[2] = {
    { 24, 1.0f / 3.0f, 11.851289f, -22.792600f, -0.27f, -21.428572f, 1.1162f, 0.7177f },
    { 25, 2.0f / 3.0f, 16.072700f, -29.010600f, -0.49f, -35.714287f, -0.6344f, -0.1544f },
};

static s32 mselDxFollow;

static void MselObjPose(s16 model, char *obj, Vec *pos, float *rot)
{
    Mtx mtx;

    Hu3DModelObjMtxGet(model, obj, mtx);
    pos->x = mtx[0][3];
    pos->y = mtx[1][3];
    pos->z = mtx[2][3];
    *rot = atan2d(mtx[1][0], mtx[0][0]);
}

static void MselDxFollowProc(void)
{
    s16 env = lbl_1_bss_19A[15];
    Vec a, b, p;
    float ra, rb, r, c, s, k, f;
    s32 i;

    while (mselDxFollow) {
        if (Hu3DMotionTimeGet(env) >= MSEL_DX_SHOW_TIME) {
            MselObjPose(env, "present", &a, &ra);
            MselObjPose(env, "star_room", &b, &rb);
            k = (Hu3DMotionTimeGet(env) - 130.0f) / 60.0f;
            if (k < 0.0f) {
                k = 0.0f;
            }
            else if (k > 1.0f) {
                k = 1.0f;
            }
            for (i = 0; i < 2; i++) {
                const MSELFOLLOW *fw = &mselFollow[i];
                s16 mdl = lbl_1_bss_19A[fw->model];

                if (mdl < 0) {
                    continue;
                }
                f = fw->f;
                p.x = a.x + (b.x - a.x) * f + k * fw->endDX;
                p.y = a.y + (b.y - a.y) * f + k * fw->endDY;
                p.z = a.z + (b.z - a.z) * f;
                r = ra + (rb - ra) * f - fw->fanRot;
                c = cosd(r);
                s = sind(r);
                Hu3DModelRotSet(mdl, 0, 0, r);
                Hu3DModelPosSet(mdl, p.x - (c * fw->fanX - s * fw->fanY), p.y - (s * fw->fanX + c * fw->fanY),
                    p.z - fw->fanZ);
                Hu3DModelAttrReset(mdl, HU3D_ATTR_DISPOFF);
            }
        }
        HuPrcVSleep();
    }
    HuPrcEnd();
}

// Scratch is at https://decomp.me/scratch/iirXp
// Register allocation issues at line 180 with load of 1.0 double constant
s32 fn_1_2490(void)
{
    float sp10[2];
    float sp8[2];
    float temp_f31;
    float temp_f30;
    s16 temp_r31;
    s16 temp_r30;
    s16 temp_r29;
    s16 temp_r28;
    s16 temp_r27;
    s16 temp_r26;
    s32 temp_r25;
    WindowData *temp_r24;
    ANIMDATA *temp_r23;
    ANIMDATA *temp_r22;
    s16 temp_r21;
    if (mp1MgState.active) {
        mp1MgState.done = 1;
        Mp1MgResultTake(NULL);
        mp1MgState.active = 0;
        mp1MgState.done = 0;
    }
    lbl_1_data_BC[MSEL_TICKET_DX] = PPC_INTERN_MES_PTR(mselDeluxeText);
    lbl_1_data_BC[MSEL_TICKET_DUEL] = PPC_INTERN_MES_PTR(mselDuelText);
    fn_1_3668();
    fn_1_1EC0(1);
    temp_r25 = HuAudFXPlay(2094);
    if (omovlevtno) {
        WipeCreate(WIPE_MODE_IN, WIPE_TYPE_NORMAL, 30);
    }
    for (temp_r31 = 0; temp_r31 <= 20; temp_r31++) {
        temp_f31 = 1.0 - sind(90.0 * (temp_r31 / 20.0));
        Hu3DModelPosSet(lbl_1_bss_19A[14], 0, -50.0f + (200.0f * temp_f31), 0);
        Hu3DModelPosSet(lbl_1_bss_19A[15], 0, -50.0f + (200.0f * temp_f31), 0);
        HuPrcVSleep();
    }
    HuPrcSleep(20);
    Hu3DModelAttrSet(lbl_1_bss_19A[24], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_19A[24], HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(lbl_1_bss_19A[24], 0);
    Hu3DModelAttrSet(lbl_1_bss_19A[25], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_19A[25], HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(lbl_1_bss_19A[25], 0);
    mselDxFollow = 1;
    HuPrcChildCreate(MselDxFollowProc, 100, 0x2000, 0, HuPrcCurrentGet());
    Hu3DModelAttrReset(lbl_1_bss_19A[14], HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(lbl_1_bss_19A[15], HU3D_MOTATTR_PAUSE);
    HuAudFXPlay(2093);
    HuPrcSleep(120);
    HuAudFXPlay(2095);
    for (temp_r31 = 0; temp_r31 <= 30; temp_r31++) {
        temp_f31 = temp_r31 / 30.0;
        Hu3DModelPosSet(lbl_1_bss_19A[14], 0, -50.0f - (20.0f * temp_f31), 0);
        HuPrcVSleep();
    }
    HuWinMesMaxSizeBetGet(sp10, MAKE_MESSID(0x11, 0x00), MAKE_MESSID(0x11, 0x06));
    {
        /* make room for the Deluxe Cruise description too */
        float dxSize[2];
        HuWinMesMaxSizeGet(1, dxSize, PPC_MES_PTR(mselDeluxeText));
        if (dxSize[0] > sp10[0]) {
            sp10[0] = dxSize[0];
        }
        if (dxSize[1] > sp10[1]) {
            sp10[1] = dxSize[1];
        }
        HuWinMesMaxSizeGet(1, dxSize, PPC_MES_PTR(mselDuelText));
        if (dxSize[0] > sp10[0]) {
            sp10[0] = dxSize[0];
        }
        if (dxSize[1] > sp10[1]) {
            sp10[1] = dxSize[1];
        }
    }
    lbl_1_bss_82 = HuWinExCreateStyled(-10000, 432 - sp10[1], sp10[0], sp10[1], -1, 0);
    HuWinMesSpeedSet(lbl_1_bss_82, 0);
    temp_r24 = &winData[lbl_1_bss_82];
    temp_r24->active_pad = 1;
    HuWinExAnimIn(lbl_1_bss_82);
    HuWinMesSet(lbl_1_bss_82, MAKE_MESSID(0x11, 0x00));
    HuWinMesMaxSizeGet(1, sp8, MAKE_MESSID(0x1A, 0x20));
    temp_r29 = HuWinCreate(-10000, 8 + (432 - sp10[1] - sp8[1]), sp8[0], sp8[1], 0);
    HuWinMesSpeedSet(temp_r29, 0);
    HuWinBGTPLvlSet(temp_r29, 0);
    HuWinMesSet(temp_r29, MAKE_MESSID(0x1A, 0x20));
    HuWinDispOff(temp_r29);
    while (!Hu3DMotionEndCheck(lbl_1_bss_19A[15])) {
        HuPrcVSleep();
    }
    mselDxFollow = 0;
    Hu3DModelAttrSet(lbl_1_bss_19A[15], HU3D_ATTR_DISPOFF);
    Hu3DModelRotSet(lbl_1_bss_19A[24], 0, 0, 0);
    Hu3DModelRotSet(lbl_1_bss_19A[25], 0, 0, 0);
    for (temp_r31 = 0; temp_r31 < MSEL_TICKET_NUM; temp_r31++) {
        Hu3DModelAttrReset(lbl_1_bss_19A[lbl_1_data_80[temp_r31]], HU3D_ATTR_DISPOFF);
        Hu3DModelAttrSet(lbl_1_bss_19A[lbl_1_data_80[temp_r31]], HU3D_MOTATTR_PAUSE);
        Hu3DMotionTimeSet(lbl_1_bss_19A[lbl_1_data_80[temp_r31]], 0);
        Hu3DModelPosSet(lbl_1_bss_19A[lbl_1_data_80[temp_r31]], 0, -50, 0);
    }
    HuWinMesWait(lbl_1_bss_82);

    temp_r26 = lbl_1_bss_80 = 0;
    MselBannerSet(0);
    for (temp_r31 = 0; temp_r31 <= 10; temp_r31++) {
        temp_f31 = temp_r31 / 10.0f;
        Hu3DModelPosSet(lbl_1_bss_19A[lbl_1_data_80[lbl_1_bss_80]], 0, -50, 50.0 * sind(90.0f * temp_f31));
        MselBannerPos(288.0, -50.0 + (106.0 * sind(90.0f * temp_f31)));
        HuPrcVSleep();
    }
    HuWinMesSet(lbl_1_bss_82, lbl_1_data_BC[lbl_1_bss_80]);
    HuWinDispOn(temp_r29);
    while (1) {
        temp_r30 = 0;
        if (HuPadDStkRep[0] & PAD_BUTTON_LEFT) {
            temp_r30 = -1;
        }
        else if (HuPadDStkRep[0] & PAD_BUTTON_RIGHT) {
            temp_r30 = 1;
        }
        if (temp_r30) {
            if (lbl_1_bss_80 + temp_r30 < 0) {
                lbl_1_bss_80 = 0;
            }
            else if (lbl_1_bss_80 + temp_r30 >= MSEL_TICKET_NUM) {
                lbl_1_bss_80 = MSEL_TICKET_NUM - 1;
            }
            else {
                lbl_1_bss_80 += temp_r30;
            }
            if (temp_r26 != lbl_1_bss_80) {
                HuAudFXPlay(0);
                for (temp_r31 = 0; temp_r31 <= 10; temp_r31++) {
                    temp_f31 = temp_r31 / 10.0f;
                    Hu3DModelPosSet(lbl_1_bss_19A[lbl_1_data_80[temp_r26]], 0, -50, 50.0 * cosd(90.0f * temp_f31));
                    Hu3DModelPosSet(lbl_1_bss_19A[lbl_1_data_80[lbl_1_bss_80]], 0, -50, 50.0 * sind(90.0f * temp_f31));
                    MselBannerPos(288.0, -50.0 + (106.0 * (1.0 - sind(180.0f * temp_f31))));
                    if (temp_r31 == 5) {
                        MselBannerSet(lbl_1_bss_80);
                    }
                    HuPrcVSleep();
                }
                temp_r26 = lbl_1_bss_80;
                HuWinMesSet(lbl_1_bss_82, lbl_1_data_BC[lbl_1_bss_80]);
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            HuAudFXPlay(2);
            if (BowserModeAsk(lbl_1_bss_80) < 0) {
                /* B on the Bowser Mode question: back to the mode list */
                HuWinMesSet(lbl_1_bss_82, lbl_1_data_BC[lbl_1_bss_80]);
                HuPrcVSleep();
                continue;
            }
            break;
        }
        else if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            HuAudFXPlay(3);
            HuAudFXStop(temp_r25);
            return -1;
        }
        else {
            HuPrcVSleep();
            continue;
        }
    }
    Hu3DModelAttrReset(lbl_1_bss_19A[lbl_1_data_80[lbl_1_bss_80]], HU3D_MOTATTR_PAUSE);
    HuAudSeqAllFadeOut(1000);
    for (temp_r31 = 0; temp_r31 <= 20; temp_r31++) {
        temp_f31 = temp_r31 / 20.0f;
        for (temp_r28 = 0; temp_r28 < MSEL_TICKET_NUM; temp_r28++) {
            if (temp_r28 != lbl_1_bss_80) {
                Hu3DModelPosSet(lbl_1_bss_19A[lbl_1_data_80[temp_r28]], 0, -50 - (300.0 * (1.0 - cosd(90.0f * temp_f31))), 0);
                MselBannerPos(288.0, -50.0 + (106.0 * (cosd(90.0f * temp_f31))));
            }
        }
        HuPrcVSleep();
    }
    HuWinKill(temp_r29);
    HuWinExAnimOut(lbl_1_bss_82);
    HuAudFXStop(temp_r25);
    temp_r27 = HuSprGrpCreate(1);
#ifdef __MWERKS__
    // TODO PC
    temp_r21 = HuTHPSprCreateVol("movie/opmov_c00.thp", 0, 3000, 90.0);
    HuSprGrpMemberSet(temp_r27, 0, temp_r21);
    HuSprPosSet(temp_r27, 0, 288.0f, 240.0f);
    HuSprDrawNoSet(temp_r27, 0, 127);
#endif
    HuPrcSleep(2);
    espAttrSet(lbl_1_bss_152[9], HUSPR_ATTR_DISPOFF);
    for (temp_r31 = 0; temp_r31 <= 10; temp_r31++) {
        temp_f31 = temp_r31 / 10.0;
        Hu3DModelPosSet(lbl_1_bss_19A[14], 0, -70.0f - (100.0f * temp_f31), 0);
        HuPrcVSleep();
    }
    temp_r23 = HuSprAnimRead(HuDataReadNum(lbl_1_data_8C[lbl_1_bss_80], MEMORY_DEFAULT_NUM));
    temp_r22 = HuSprAnimRead(HuDataReadNum(lbl_1_data_A4[lbl_1_bss_80], MEMORY_DEFAULT_NUM));
    Hu3DAnimCreate(temp_r23, lbl_1_bss_19A[22], "ys002_a1");
    Hu3DAnimCreate(temp_r22, lbl_1_bss_19A[22], "ys002_a2");
    Hu3DModelAttrSet(lbl_1_bss_19A[lbl_1_data_80[lbl_1_bss_80]], HU3D_ATTR_DISPOFF);
    Hu3DMotionTimeSet(lbl_1_bss_19A[22], 0);
    Hu3DModelAttrReset(lbl_1_bss_19A[22], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_19A[22], HU3D_MOTATTR_PAUSE);
    Hu3DModelPosSet(lbl_1_bss_19A[22], 0, 27, 50);
    Hu3DModelScaleSet(lbl_1_bss_19A[22], 1.0f, 1.063f, 1.0f);
    for (temp_r31 = 1; temp_r31 <= 20; temp_r31++) {
        temp_f31 = temp_r31 / 20.0;
        Hu3DModelPosSet(lbl_1_bss_19A[22], 0, 27.0 - (60.0 * sind(90.0f * temp_f31)), 50);
        HuPrcVSleep();
    }
    HuPrcSleep(90);
    Hu3DFogSet(3000, 8000, 255, 255, 255);
    Hu3DModelAttrReset(lbl_1_bss_19A[22], HU3D_MOTATTR_PAUSE);
    HuPrcSleep(60);
    temp_f31 = 0;
    temp_f30 = 5;
    while (!HuTHPEndCheck()) {
        Hu3DModelPosSet(lbl_1_bss_19A[22], 0, -33.0f + (temp_f31 / 30.0f), 50.0f - temp_f31);
        temp_f31 += temp_f30;
        temp_f30 += 5.0f;
        HuPrcVSleep();
    }
    _ClearFlag(FLAG_ID_MAKE(1, 11));
    WipeColorSet(255, 255, 255);
    #if VERSION_PAL
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 30);
    #else
    WipeCreate(WIPE_MODE_OUT, WIPE_TYPE_NORMAL, 10);
    #endif
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
    HuTHPClose();
    HuSprGrpKill(temp_r27);
    return lbl_1_bss_80;
}

void fn_1_3668(void)
{
    Vec sp20;
    Vec sp14;
    Vec sp8;
    Hu3DShadowCreate(20, 100, 5000);
    Hu3DShadowTPLvlSet(0.3f);
    Hu3DShadowSizeSet(192);
    sp14.x = sp14.y = sp14.z = 0;
    sp20.x = 0;
    sp20.z = 300;
    sp20.y = 400;
    sp8.x = 0;
    sp8.y = 1;
    sp8.z = 0;
    Hu3DShadowPosSet(&sp20, &sp8, &sp14);
    Hu3DModelAttrReset(lbl_1_bss_19A[15], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_19A[15], HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(lbl_1_bss_19A[15], 0);
    Hu3DModelAttrReset(lbl_1_bss_19A[14], HU3D_ATTR_DISPOFF);
    Hu3DModelAttrSet(lbl_1_bss_19A[14], HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(lbl_1_bss_19A[14], 0);
}
