/* Game Guy's Roulette (ovl 0x42): bet on a field, then the shell runs round the wheel. */
#include "gameguy.h"

#define WHEEL_Y 100.0f
#define TILT 15.0f
#define FIELDS 6

/* D_8010AB38: where the chip lies on each field: Koopa, Bob-omb, Goomba, Boo, Toad, Game Guy */
#define POCKET(p) (270.0f + 17.142857f * (p)) /* 21 pockets */
static const float chipAngle[FIELDS] = { POCKET(9) + 8.57f, POCKET(18), POCKET(2) + 8.57f, POCKET(14),
    POCKET(5) + 8.57f, POCKET(0) };
/* the first pocket of each field going round, from pocket 0 */
static const s8 pocketField[21] = { 5, 2, 2, 2, 2, 4, 4, 0, 0, 0, 0, 0, 0, 3, 3, 3, 1, 1, 1, 1, 1 };

static GGACT *cover[FIELDS]; /* dark plates; the field in question has none */

static void Light(s32 field)
{
    s32 i;

    for (i = 0; i < FIELDS; i++) {
        GGShow(cover[i], i != field);
    }
}

/* a point on the tilted wheel: r out at an angle, h above its middle */
static void OnWheel(GGACT *a, float angle, float r, float h)
{
    float x = cosd(angle) * r, z = sind(angle) * r;

    GGPos(a, x, WHEEL_Y + h * cosd(TILT) - z * sind(TILT), h * sind(TILT) + z * cosd(TILT));
}

/* func_80107B20: the field under an angle */
static s32 FieldAt(float a)
{
    if (a >= 261.43f && a < 278.57f) {
        return 5;
    }
    if (a >= 278.57f && a < 347.14f) {
        return 2;
    }
    if (a >= 347.14f || a < 21.43f) {
        return 4;
    }
    if (a < 124.29f) {
        return 0;
    }
    return (a < 175.71f) ? 3 : 1;
}

static s32 Choose(GGACT *chip)
{
    s16 icon[FIELDS];
    s32 i, sel = 0, wait = 0, up = 1;
    float s = 1.1f;

    for (i = 0; i < FIELDS; i++) {
        icon[i] = GGSpr(MP3D_FILE_GR_ICON, i, 700, 257, i * 22 + 33, FALSE);
        GGSprShow(icon[i], FALSE);
    }
    GGButton();
    GGTimerOn();
    while (TRUE) {
        s32 y = (wait > 0) ? 0 : GGStickY();

        if (wait > 0) {
            wait--;
        }
        if ((y > 0 && sel > 0) || (y < 0 && sel < FIELDS - 1)) {
            sel -= y;
            wait = 5;
            s = 1.1f;
            up = 1;
            DuelFX(1, 0);
        }
        for (i = 0; i < FIELDS; i++) {
            GGSprShow(icon[i], i == sel);
        }
        GGSprScale(icon[sel], s);
        GGHand(229, 24 + sel * 22);
        Light(sel);
        s += up ? 0.1f : -0.1f;
        if (s >= 1.5f) {
            up = 0;
        } else if (s <= 1.1f) {
            up = 1;
        }
        if (GGTimerStep() || GGButton()) {
            break;
        }
        GGFrame();
    }
    GGTimerOff();
    GGHandOff();
    DuelFX(3, 2);
    GGSprScale(icon[sel], 1.5f);
    Light(-1);
    OnWheel(chip, chipAngle[sel], 40.0f, 102.5f);
    GGSnap(chip);
    GGShow(chip, TRUE);
    return sel;
}

s32 GGRoulette(void)
{
    GGACT *chip, *shell, *shadow;
    s32 sel, pocket, i, field, last = -1, snd = -1;
    float a = 0.0f, v = 0.0f, dec, target, yaw = 0.0f;
    s16 pitch = 0;

    GGCamera(19.03f, 80.0f, 8000.0f, 1498.69f, 334.75f, 0.0f, 10.82f, -505.55f);
    GGSpr(MP3D_FILE_GR_BG, 0, 1000, 160, 120, TRUE);
    GGLights(MP3D_FILE_GR_LIGHT, 160, 64, TRUE, 5);
    GGSpr(MP3D_FILE_GR_TABLE, 0, 800, 269, 88, FALSE);
    GGGuyCreate(0.0f, 193.0f, -117.0f, GGM_IDLE);
    GGModel(MP3D_FILE_GR_FLOOR, 0.0f, 0.0f, 0.0f, 1.0f, 0);
    GGModel(MP3D_FILE_GR_WHEEL, 0.0f, WHEEL_Y, 0.0f, 1.0f, 1)->rot.x = TILT;
    for (i = 0; i < FIELDS; i++) {
        cover[i] = GGModel(MP3D_FILE_GR_FIELD(i), 0.0f, WHEEL_Y, 0.0f, 1.0f, 2);
        cover[i]->rot.x = TILT;
    }
    chip = GGModel(MP3D_FILE_CHIP(DP(gg.player)->mp3chr & 7), 0.0f, WHEEL_Y, 0.0f, 1.0f, 3);
    chip->rot.x = TILT;
    GGShow(chip, FALSE);
    shadow = GGModel(MP3D_FILE_GR_SHELL_SHADOW, 0.0f, 0.0f, 0.0f, 1.0f, 3);
    shell = GGModel(MP3D_FILE_GR_SHELL, 0.0f, 0.0f, 0.0f, 1.0f, 4);
    OnWheel(shell, 0.0f, 85.0f, 100.0f);
    shadow->pos = shell->pos;
    GGOpen();

    GGIntro(0x2D00, 0x2D01, 0x2D02, 0x2D03);
    sel = Choose(chip);
    DuelFX(0x11D, -1);
    GGMes(0x2D04, GGName(0x2D05 + sel));
    GGStart();
    DuelSeqStop();
    GGFrames(31);

    /* Game Guy sets the shell off (motion 0x66), then watches it (0x67) */
    pocket = GGRand(21);
    target = POCKET(pocket);
    if (target >= 360.0f) {
        target -= 360.0f;
    }
    target += 7 * 360.0f;
    dec = 2.0f * target / (449.0f * 450.0f); /* 450 frames down to nothing */
    GGGuyMot(GGM_66, 0, FALSE);
    GGFrames(15);
    snd = DuelFX(0x512, -1);
    for (i = 0; TRUE; i++) {
        if (i == 17) {
            GGMotSpeed(gg.guy, 0.0f); /* its last key, held for 40 frames */
        } else if (i == 57) {
            DuelSeqPlay(0x48, 44);
            GGGuyMot(GGM_67, 15, TRUE);
        }
        /* faster to 10 degrees a frame, round once more to the start, then slower */
        if (v < 10.0f) {
            v += 2.0f;
        } else if (a == 0.0f) {
            break;
        }
        a += v;
        if (a >= 360.0f) {
            a -= 360.0f;
        }
        yaw -= (v - 0.5f) * 3.0f;
        field = FieldAt(a);
        if (field != last) {
            last = field;
            DuelFX(0x513, 0x30A);
        }
        Light(field);
        OnWheel(shell, a, 85.0f, 100.0f);
        shell->rot.y = yaw;
        shadow->pos = shell->pos;
        shadow->rot.y = yaw;
        GGFrame();
    }
    v = 450.0f * dec;
    for (; TRUE; i++) {
        if (i == 57) {
            DuelSeqPlay(0x48, 44);
            GGGuyMot(GGM_67, 15, TRUE);
        }
        v -= dec;
        if (snd >= 0) {
            pitch -= 10;
            HuAudFXPitchSet(snd, pitch);
        }
        if (v <= dec * 0.5f) {
            break;
        }
        a += v;
        if (a >= 360.0f) {
            a -= 360.0f;
        }
        if (v > 0.5f) {
            yaw -= (v - 0.5f) * 3.0f;
        }
        field = FieldAt(a);
        if (field != last) {
            last = field;
            DuelFX(0x513, 0x30A);
        }
        Light(field);
        OnWheel(shell, a, 85.0f, 100.0f);
        shell->rot.y = yaw;
        shadow->pos = shell->pos;
        shadow->rot.y = yaw;
        GGFrame();
    }
    if (snd >= 0) {
        HuAudFXStop(snd);
    }
    field = pocketField[pocket];
    Light(field);
    if (field == sel) {
        DuelFX(0x514, 0x338);
    } else {
        DuelFX(0x518, 4);
    }
    GGGuyMot(GGM_IDLE, 15, TRUE);
    GGFrames(15);
    GGFinish();
    return (field == sel) ? (2 << sel) : 0;
}
