/* Game Guy's Magic Boxes (ovl 0x44): which chest is Toad in? Up to three times, twice the coins each time. */
#include "gameguy.h"

#define SIDE 150.0f
#define FIG_Z -1500.0f
#define CLOSE_KEY 59.0f

static struct {
    GGACT *fig[2], *figShadow[2]; /* Toad, Baby Bowser */
    GGACT *chest[2], *plinth[2];  /* go with them */
    s16 figMot[2][5];
    GGACT *curtain[4];
    s32 curtainGo;                /* 1 = closing, 2 = opening */
    float curtainX, curtainW;
    float y;
    s32 pick;                     /* the figure whose chest is pointed at, -1 = none */
    float big[2];
} w;

static void Tick(void)
{
    s32 i;

    if (w.curtainGo == 1) {
        w.curtainX -= 12.0f;
        w.curtainW += 0.2f;
        if (w.curtainX <= 200.0f) {
            w.curtainX = 200.0f;
            w.curtainW = 1.0f;
            w.curtainGo = 0;
        }
    } else if (w.curtainGo == 2) {
        w.curtainX += 9.0f;
        w.curtainW -= 0.03f;
        if (w.curtainW <= 0.0f) {
            w.curtainX = 260.0f;
            w.curtainW = 0.0f;
            w.curtainGo = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        w.curtain[i]->pos.x = (i & 1) ? w.curtainX : -w.curtainX;
        w.curtain[i]->scl.x = w.curtainW;
        GGShow(w.curtain[i], w.curtainW > 0.0f);
    }
    for (i = 0; i < 2; i++) {
        w.big[i] += (w.pick == i) ? 0.05f : -0.05f;
        if (w.big[i] > 1.1f) {
            w.big[i] = 1.1f;
        }
        if (w.big[i] < 1.0f) {
            w.big[i] = 1.0f;
        }
        w.fig[i]->pos.y = w.chest[i]->pos.y = w.plinth[i]->pos.y = w.y;
        w.chest[i]->pos.x = w.plinth[i]->pos.x = w.fig[i]->pos.x;
        GGScale(w.chest[i], w.big[i]);
        GGScale(w.plinth[i], w.big[i]);
    }
}

static void FigMot(s32 k, BOOL loop)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        GGMot(w.fig[i], w.figMot[i][k], 10, loop);
    }
}

static void Chests(float speed)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        GGMotSpeed(w.chest[i], speed);
    }
}

/* func_801071B8: both sink onto the stage (the first time), the chests close */
static void Hide(BOOL first, BOOL cheer)
{
    float v = 0.0f;
    s32 t;

    if (first) {
        GGFrames(16);
        for (v = 8.0f; v > 0.0f;) {
            w.y -= v;
            if (w.y == -128.0f) {
                DuelFX(0x535, 0x318);
            }
            if (w.y <= -450.0f) {
                if (v == 8.0f) {
                    DuelFX(0x531, -1);
                    DuelFX(0x530, -1);
                }
                v -= 0.4f;
            }
            GGFrame();
        }
        GGFrames(16);
    }
    if (cheer) {
        DuelFX(0x531, -1);
        DuelFX(0x530, -1);
    }
    DuelFX(0x52E, 0x32D);
    for (t = 0; t < 2; t++) {
        GGMotTime(w.chest[t], CLOSE_KEY - 1.0f);
    }
    Chests(-1.2f);
    for (t = 0; t < 25; t++) {
        if (t == 13) {
            FigMot(0, TRUE);
        }
        GGFrame();
    }
    for (t = 0; t < 2; t++) {
        GGMotTime(w.chest[t], 0.0f);
        GGShow(w.fig[t], FALSE);
        GGShow(w.figShadow[t], FALSE);
    }
    Chests(0.0f);
}

/* func_80107834: Game Guy's magic behind the curtains. toad = the side Toad ends up on */
static void Shuffle(s32 toad)
{
    s32 t;

    GGGuyMot(GGM_68, 4, FALSE);
    for (t = 1; t <= 0x8C; t++) {
        switch (t) {
            case 0x0A:
                DuelFX(0x532, 0x307);
                break;
            case 0x12:
                w.curtainGo = 1;
                break;
            case 0x1B:
            case 0x5E:
                DuelFX(0x52D, 0x360);
                if (t == 0x5E) { /* the same move backward */
                    GGMotTime(gg.guy, 88.0f);
                    GGMotSpeed(gg.guy, -1.0f);
                }
                break;
            case 0x1E:
                w.fig[0]->pos.x = toad ? SIDE : -SIDE;
                w.fig[1]->pos.x = -w.fig[0]->pos.x;
                break;
            case 0x2B:
                GGGuyMot(GGM_6C, 4, FALSE);
                break;
            case 0x2D:
                GGMotSpeed(gg.guy, 0.0f);
                break;
            case 0x30:
                GGMotSpeed(gg.guy, 1.0f);
                break;
            case 0x5B:
                GGGuyMot(GGM_68, 0, FALSE);
                GGMotTime(gg.guy, 88.0f);
                GGMotSpeed(gg.guy, 0.0f);
                break;
            case 0x7A:
                DuelFX(0x533, 0x307);
                w.curtainGo = 2;
                break;
            case 0x8A:
                GGGuyMot(GGM_IDLE, 4, TRUE);
                break;
        }
        GGFrame();
    }
}

static s32 Choose(s32 toad)
{
    static const s16 handX[2] = { 0x37 + 23, 0x8C + 23 };
    s32 side = 0;

    GGButton();
    GGTimerOn();
    while (TRUE) {
        s32 x = GGStickX();

        if ((x > 0 && side == 0) || (x < 0 && side == 1)) {
            side ^= 1;
            DuelFX(1, 0);
        }
        w.pick = (side == toad) ? 0 : 1;
        GGHand(handX[side], 0x46 + 23);
        if (GGTimerStep() || GGButton()) {
            break;
        }
        GGFrame();
    }
    GGTimerOff();
    GGHandOff();
    DuelFX(3, 2);
    w.pick = -1;
    return side;
}

/* func_8010861C */
static void Open(BOOL right)
{
    s32 t;

    GGFrames(30);
    DuelFX(0x52F, 0x32D);
    for (t = 0; t < 2; t++) {
        GGShow(w.fig[t], TRUE);
        GGShow(w.figShadow[t], TRUE);
    }
    Chests(1.0f);
    FigMot(2, FALSE);
    for (t = 1; t <= 45; t++) {
        if (t == 0x17) {
            FigMot(right ? 4 : 3, TRUE);
        } else if (t == 0x19) {
            DuelFX(right ? 0x531 : 0x530, -1);
        }
        GGFrame();
    }
    if (right) {
        DuelFX(0x535, 0x338);
    } else {
        DuelFX(0x534, 4);
    }
}

s32 GGMagicBoxes(void)
{
    s32 i, k, round, toad;
    BOOL right;

    memset(&w, 0, sizeof(w));
    w.pick = -1;
    w.curtainX = 260.0f;
    w.big[0] = w.big[1] = 1.0f;
    GGCamera(19.03f, 80.0f, 8000.0f, 1498.69f, 334.75f, 0.0f, 10.82f, -505.55f);
    GGSpr(MP3D_FILE_GM_BG, 0, 1000, 160, 120, TRUE);
    GGSpr(MP3D_FILE_GM_FRAME, 0, 910, 160, 93, FALSE);
    GGLights(MP3D_FILE_GM_LIGHT, 160, 93, FALSE, 5);
    GGSpr(MP3D_FILE_GM_TABLE, 0, 800, 269, 43, FALSE);
    GGGuyCreate(0.0f, 0.0f, -150.0f, GGM_IDLE);
    gg.guy->rot.x = -10.0f;
    GGModel(MP3D_FILE_SHADOW, 0.0f, 0.0f, -150.0f, 1.0f, 0);
    for (i = 0; i < 2; i++) {
        float x = i ? SIDE : -SIDE;

        w.fig[i] = GGModel(i ? MP3D_FILE_GM_BBOW : MP3D_FILE_GM_TOAD, x, 0.0f, FIG_Z, 1.0f, 1);
        for (k = 0; k < 5; k++) {
            w.figMot[i][k] = GGMotLoad(i ? MP3D_FILE_GM_BBOW_MOT(k) : MP3D_FILE_GM_TOAD_MOT(k));
        }
        GGMot(w.fig[i], w.figMot[i][1], 0, TRUE);
        w.figShadow[i] = GGModel(MP3D_FILE_SHADOW, x, -700.0f, FIG_Z, 1.0f, 0);
        w.figShadow[i]->rot.x = -15.0f;
        w.chest[i] = i ? GGLink(w.chest[0], x, 0.0f, FIG_Z, 1.0f, 1)
                       : GGModel(MP3D_FILE_GM_CHEST, x, 0.0f, FIG_Z, 1.0f, 1);
        w.plinth[i] = i ? GGLink(w.plinth[0], x, 0.0f, FIG_Z, 1.0f, 1)
                        : GGModel(MP3D_FILE_GM_PLINTH, x, 0.0f, FIG_Z, 1.0f, 1);
        if (w.chest[i]->mdl >= 0) {
            Hu3DModelAttrReset(w.chest[i]->mdl, HU3D_MOTATTR_LOOP);
        }
        GGMotTime(w.chest[i], CLOSE_KEY);
    }
    for (i = 0; i < 4; i++) {
        s32 file = (i < 2) ? MP3D_FILE_GM_CURTAIN : MP3D_FILE_GM_CURTAIN2;
        float z = (i < 2) ? -1000.0f : -999.0f;

        w.curtain[i] = (i & 1) ? GGLink(w.curtain[i - 1], w.curtainX, -440.0f, z, 1.0f, 2)
                               : GGModel(file, -w.curtainX, -440.0f, z, 1.0f, 2);
    }
    gg.tick = Tick;
    Tick();
    GGOpen();

    GGIntro(0x2C00, 0x2C01, 0x2C02, 0x2C03);
    for (round = 0; TRUE; round++) {
        Hide(round == 0, round > 0);
        toad = GGRand(2);
        Shuffle(toad);
        DuelFX(0x11D, -1);
        GGMes(0x2C04, NULL);
        GGStart();
        right = Choose(toad) == toad;
        GGFinish();
        Open(right);
        if (!right) {
            return 0;
        }
        if (round == 2) {
            break;
        }
        GGFrames(50);
        DuelSeqPlay(0x43, 44);
        DuelFX(0x11D, -1);
        DuelMesId(gg.player, 0x2C05, NULL, NULL);
        if (!GGYes(0x2C06)) {
            DuelWinClose();
            break;
        }
        GGMes(0x2C07, NULL);
        gg.coin *= 2;
    }
    GGFrames(15);
    return 2 << round;
}
