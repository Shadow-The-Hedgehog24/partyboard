/* Game Guy's Sweet Surprise (ovl 0x45): the Big Chomp and the Little Chomp race to eat a cake; bet on one. */
#include "gameguy.h"

#define BIG 0
#define LITTLE 1
#define CAKE_X 80.0f
#define CAKE_Z -400.0f
#define BITES 6
#define V_CAKE 1.47f

#define CM_IDLE 0
#define CM_LOSE 1
#define CM_EAT 2
#define CM_GULP 3

typedef struct {
    GGACT *body, *shadow, *link[4];
    s16 mot[4];
    s32 now;
    s32 go;          /* 0 = racing, 1 = the winner's turn, 2 = leave it, 3 = turn back */
    float sway, swayStep;
    float bob, bobStep;
    s32 step, t;     /* the winner's turn */
    float x0;
    s16 cake;
    s32 bite;
} CHOMP;

static struct {
    CHOMP chomp[2];
    float cakeY, cakeV;
    BOOL cakeFall;
    GGACT *gong, *gongShadow, *crumb[2];
    float ring;      /* the gong shakes: 1.5 going down to 1 */
    BOOL ringOdd;
    GGACT *chip;
    s32 chipGo, sel;
    float chipV;
    s32 race, raceT, winner;
} w;

static void ChompMot(CHOMP *c, s32 m)
{
    if (c->now != m) {
        c->now = m;
        GGMot(c->body, c->mot[m], 30, TRUE);
    }
}

/* func_801092F0 / func_80109DE4: the same for both, mirrored */
static void ChompTick(s32 side)
{
    CHOMP *c = &w.chomp[side];
    GGACT *b = c->body;
    float dir = (side == BIG) ? 1.0f : -1.0f;       /* it looks along +x or -x */
    float at = (side == BIG) ? -190.0f : 175.0f;
    float face = (side == BIG) ? 90.0f : 270.0f;
    float amp = (side == BIG) ? 10.0f : 6.6666665f;
    float dx, d, s;
    s32 i;

    if (c->go == 0 && c->now >= CM_EAT) {
        if ((b->pos.x - at) * dir < 0.0f) {
            b->pos.x += 5.0f * dir;
        } else {
            c->sway += c->swayStep;
            if (c->sway <= -20.0f || c->sway >= 20.0f) {
                c->swayStep = -c->swayStep;
            }
            b->rot.y = face + c->sway;
            b->pos.x = at + dir * 0.5f * ((c->sway > 0.0f) ? c->sway : -c->sway);
        }
    } else if (c->go == 1) {
        /* turns to the front and dances */
        if (c->step == 0) {
            c->x0 = b->pos.x;
            c->t = 0;
            c->step = 1;
        } else if (c->step == 1) {
            b->pos.x = c->x0 + dir * sind(c->t * 4.5f) * 100.0f;
            if (++c->t >= 21) {
                c->t = 0;
                c->step = 2;
            }
        } else if (c->step == 2) {
            b->rot.y = face - dir * sind(c->t * 9.0f) * 90.0f;
            if (++c->t >= 11) {
                c->step = 3;
                b->rot.y = b->rot0.y = 0.0f;
                DuelFX((side == BIG) ? 0x53E : 0x53F, 0x338);
                ChompMot(c, CM_EAT);
            }
        }
    } else if (c->go == 3) {
        if (b->rot.y > face + 0.5f) {
            b->rot.y -= 1.0f;
        } else if (b->rot.y < face - 0.5f) {
            b->rot.y += 1.0f;
        } else {
            b->rot.y = face;
        }
    }
    GGPos(c->shadow, b->pos.x, 0.0f, b->pos.z);

    /* the chain hangs from its post to the Chomp */
    dx = (b->pos.x + ((side == BIG) ? -90.0f : 60.0f) - c->link[0]->pos.x) / 3.0f;
    d = dx * 3.0f * ((side == BIG) ? 0.45f : -0.225f);
    c->bob += c->bobStep;
    if (c->bob >= ((side == BIG) ? 4.0f : 2.0f)) {
        c->bobStep = -1.0f;
    } else if (c->bob <= ((side == BIG) ? -4.0f : -2.0f)) {
        c->bobStep = 1.0f;
    }
    for (i = 1; i < 4; i++) {
        s = sind(d) * 30.0f * i;
        c->link[i]->pos.x = c->link[0]->pos.x + dx * i;
        c->link[i]->pos.y = sind(s) * amp * i + ((i == 2) ? -c->bob : c->bob);
    }
}

/* where a cake is on the screen */
static void CakeDraw(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        CHOMP *c = &w.chomp[i];
        Vec at, scr;

        at.x = (i == BIG) ? -CAKE_X : CAKE_X;
        at.y = w.cakeY;
        at.z = CAKE_Z;
        Hu3D3Dto2D(&at, GG_CAM, &scr);
        /* that takes the screen for 1.2 times as wide as high, camera 2 has 4 : 3 */
        GGSprPos(c->cake, 160.0f + (scr.x - 288.0f) * 0.9f / 1.8f, scr.y * 0.5f);
        if (c->cake < 0) {
            continue;
        }
        HuSprScaleSet(c->cake, 0, (i == BIG) ? 1.8f : -1.8f, 2.0f);
        GGSprShow(c->cake, c->bite < BITES);
        if (c->bite < BITES) {
            HuSprBankSet(c->cake, 0, c->bite);
        }
    }
}

static void Bite(s32 side)
{
    CHOMP *c = &w.chomp[side];

    c->bite += (GGRand(10) < 6) ? 1 : 2;
    if (c->bite > BITES) {
        c->bite = BITES;
    }
    ChompMot(c, CM_GULP);
    ChompMot(&w.chomp[side ^ 1], CM_EAT);
}

static void Crumbs(s32 side)
{
    GGScale(w.crumb[side], (GGRand(3) != 0) ? 1.0f : (side == BIG) ? 1.5f : 1.25f);
    GGSnap(w.crumb[side]);
    GGOnce(w.crumb[side]);
}

/* func_80106EE4: a bite every second */
static void RaceTick(void)
{
    static const s8 bigOdds[5] = { 5, 6, 7, 8, 9 };

    if (++w.raceT % 10 == 0) {
        DuelFX(0x53A + ((w.raceT / 10) & 1), -1);
    }
    if (w.raceT % 30 == 0) {
        s32 side = (GGRand(10) < bigOdds[w.race - 1]) ? BIG : LITTLE;

        Bite(side);
        Crumbs(side);
        if (w.chomp[side].bite == BITES) {
            w.winner = side;
        }
    } else if (w.raceT % 7 == 0) {
        Crumbs(GGRand(2));
    }
}

static void Tick(void)
{
    if (w.race != 0 && w.raceT >= 0 && w.winner < 0) {
        RaceTick();
    }
    ChompTick(BIG);
    ChompTick(LITTLE);
    if (w.cakeFall) {
        w.cakeY -= w.cakeV * w.cakeV * 17.5f;
        if (w.cakeV < V_CAKE) {
            w.cakeV += 0.22f;
        }
        if (w.cakeY <= 0.0f) {
            w.cakeY = 0.0f;
            w.cakeFall = FALSE;
        }
    }
    CakeDraw();
    if (w.ring > 1.0f) {
        w.ringOdd = !w.ringOdd;
        w.ring -= 0.05f;
        GGScale(w.gong, (w.ringOdd || w.ring < 1.0f) ? 1.0f : w.ring);
    }
    /* the chip drops onto the chosen side, bounces twice and lies spinning */
    if (w.chipGo > 0) {
        float to = (w.sel == BIG) ? 200.0f : 150.0f;

        if (w.chipGo < 4) {
            float a = (w.chipGo < 3) ? 17.5f : 8.75f;

            w.chip->pos.y += w.chipV * w.chipV * ((w.chipV >= 0.0f) ? -a : a);
            if (w.chipV < 1.7f) {
                w.chipV += 0.11f;
            }
            if (w.chip->pos.y < to && w.chipV >= 0.0f) {
                w.chip->pos.y = to;
                w.chipV = -1.47f;
                w.chipGo++;
            }
        }
        w.chip->rot.y += 10.0f;
        if (w.chip->rot.y >= 360.0f) {
            w.chip->rot.y -= 360.0f;
            w.chip->rot0.y -= 360.0f;
        }
    }
}

static void Ring(void)
{
    w.ring = 1.5f;
    w.ringOdd = FALSE;
    GGScale(w.gong, 1.5f);
}

/* the two Chomps' remarks, the one not pointed at faint */
static void Remarks(s16 *win)
{
    static const u8 col[2][3] = { { 0x00, 0x00, 0xC0 }, { 0xC0, 0x00, 0x00 } };
    s32 i, say[2];

    say[0] = GGRand(10);
    do {
        say[1] = GGRand(10);
    } while (say[1] == say[0]);
    for (i = 0; i < 2; i++) {
        GXColor bg;

        bg.r = col[i][0];
        bg.g = col[i][1];
        bg.b = col[i][2];
        bg.a = 0xFF;
        win[i] = HuWinCreate(i ? 292.0f : 12.0f, 372.0f, 272, 76, 0);
        HuWinBGColSet(win[i], &bg);
        HuWinMesSpeedSet(win[i], 0);
        HuWinMesSet(win[i], (uintptr_t)DuelMesGet(0x2E07 + say[i]));
    }
}

static s32 Choose(void)
{
    s16 icon[2], win[2];
    s32 i, wait = 0;
    float s = 1.1f, d = 0.1f;

    for (i = 0; i < 2; i++) {
        icon[i] = GGSpr(MP3D_FILE_GS_ICON, i, 700, 257, i ? 55 : 33, FALSE);
    }
    Remarks(win);
    w.sel = BIG;
    GGButton();
    GGTimerOn();
    while (TRUE) {
        s32 y = GGStickY();

        if (wait > 0) {
            wait--;
        } else if ((y < 0 && w.sel == BIG) || (y > 0 && w.sel == LITTLE)) {
            w.sel ^= 1;
            wait = 5;
            s = 1.0f;
            d = 0.1f;
            DuelFX(1, 0);
        }
        for (i = 0; i < 2; i++) {
            GGSprShow(icon[i], i == w.sel);
            HuWinBGTPLvlSet(win[i], (i == w.sel) ? 0.9f : 0.3f);
        }
        GGSprScale(icon[w.sel], s);
        GGHand(230, w.sel ? 46 : 23);
        s += d;
        if (s >= 1.5f) {
            d = -0.1f;
        } else if (s <= 1.1f) {
            d = 0.1f;
        }
        if (GGTimerStep() || GGButton()) {
            break;
        }
        GGFrame();
    }
    GGTimerOff();
    GGHandOff();
    DuelFX(3, 2);
    GGSprScale(icon[w.sel], 1.5f);
    for (i = 0; i < 2; i++) {
        HuWinKill(win[i]);
    }
    return w.sel;
}

/* func_80108CB8: Game Guy jumps back to the cakes, and there is the gong */
static void JumpBack(void)
{
    float v = -1.47f, s = 0.0f;
    s32 t;

    GGGuyMot(GGM_6E, 0, FALSE);
    DuelFX(0x53D, 0x31F);
    GGShow(w.gong, TRUE);
    GGShow(w.gongShadow, TRUE);
    for (t = 0; t < 26; t++) {
        s = (t < 2) ? s + 1.0f : (s > 1.0f) ? s - 0.5f : 1.0f;
        GGScale(w.gong, s);
        GGFrame();
    }
    do {
        gg.guy->pos.y += v * v * ((v >= 0.0f) ? -35.0f : 35.0f);
        gg.guy->pos.z -= 22.5f;
        v += 0.11f;
        if (gg.guy->pos.y <= 0.0f && v > 0.11f) {
            gg.guy->pos.y = 0.0f;
            GGFrame();
            break;
        }
        GGFrame();
    } while (TRUE);
    GGGuyMot(GGM_65, 15, TRUE);
}

static void ChompCreate(s32 side)
{
    static const float post[2][4] = { { -350.0f, -320.0f, -290.0f, -290.0f }, { 350.0f, 320.0f, 290.0f, 280.0f } };
    CHOMP *c = &w.chomp[side];
    float s = (side == BIG) ? 0.6f : 0.3f;
    s32 i;

    c->body = (side == BIG) ? GGModel(MP3D_FILE_GS_CHOMP, -210.0f, 0.0f, -50.0f, s, 1)
                            : GGLink(w.chomp[BIG].body, 195.0f, 0.0f, -100.0f, s, 1);
    c->body->rot.y = (side == BIG) ? 90.0f : 270.0f;
    c->shadow = GGModel(MP3D_FILE_SHADOW, c->body->pos.x, 0.0f, c->body->pos.z, (side == BIG) ? 2.0f : 1.0f, 0);
    for (i = 0; i < 4; i++) {
        c->mot[i] = (side == BIG) ? GGMotLoad(MP3D_FILE_GS_CHOMP_MOT(i)) : w.chomp[BIG].mot[i];
        c->link[i] = (side == BIG && i == 0)
            ? GGModel(MP3D_FILE_GS_LINK, post[side][i], 0.0f, -150.0f, 0.5f, 1)
            : GGLink(w.chomp[BIG].link[0], post[side][i], 0.0f, -150.0f, (side == BIG) ? 0.5f : 0.3f, 1);
    }
    c->now = CM_IDLE;
    GGMot(c->body, c->mot[CM_IDLE], 0, TRUE);
    c->swayStep = 2.0f;
    c->bobStep = 1.0f;
    c->cake = GGSpr(MP3D_FILE_GS_CAKE, 0, 650, 0, 0, FALSE);
}

s32 GGSweetSurprise(void)
{
    s32 i, t, r;
    CHOMP *c;

    memset(&w, 0, sizeof(w));
    w.winner = -1;
    w.cakeY = 600.0f;
    w.raceT = -1;
    r = GGRand(5) + 1; /* the Little Chomp: x4 to x64, and as much slower */
    GGCamera(12.37f, 2000.0f, 8000.0f, 3275.61f, -8.7f, 0.0f, 187.6f, -16.89f);
    GGSpr(MP3D_FILE_GS_BG, 0, 1000, 160, 120, TRUE);
    GGLights(MP3D_FILE_GS_LIGHT, 160, 120, TRUE, 5);
    GGSpr(MP3D_FILE_GS_TABLE, 0, 900, 269, 44, FALSE);
    GGSpr(MP3D_FILE_GS_MUL, r - 1, 800, 280, 55, FALSE);
    GGGuyCreate(0.0f, 0.0f, 200.0f, GGM_65);
    ChompCreate(BIG);
    ChompCreate(LITTLE);
    w.gong = GGModel(MP3D_FILE_GS_GONG, 125.0f, 200.0f, -430.0f, 0.0f, 1);
    w.gongShadow = GGModel(MP3D_FILE_SHADOW, 125.0f, 0.0f, -430.0f, 1.0f, 0);
    GGShow(w.gong, FALSE);
    GGShow(w.gongShadow, FALSE);
    for (i = 0; i < 2; i++) {
        w.crumb[i] = GGModel(MP3D_FILE_GS_CRUMB, i ? CAKE_X : -CAKE_X, 0.0f, CAKE_Z, 2.0f, 3);
        GGShow(w.crumb[i], FALSE);
    }
    w.chip = GGModel(MP3D_FILE_CHIP(DP(gg.player)->mp3chr & 7), 0.0f, 600.0f, -150.0f, 2.0f, 2);
    w.chip->rot.x = 90.0f;
    GGShow(w.chip, FALSE);
    gg.tick = Tick;
    Tick();
    GGOpen();

    GGIntro(0x2E00, 0x2E01, 0x2E02, 0x2E03);
    Choose();
    GGPos(w.chip, (w.sel == BIG) ? -362.5f : 362.5f, 600.0f, -150.0f);
    GGSnap(w.chip);
    GGShow(w.chip, TRUE);
    w.chipGo = 1;
    DuelFX(0x11D, -1);
    GGMes(0x2E04, GGName(0x2E05 + w.sel));
    JumpBack();
    w.cakeFall = TRUE;
    DuelFX(0x53C, 0x318);
    while (w.cakeFall) {
        GGFrame();
    }
    GGStart();

    /* the gong, and they are off */
    GGGuyMot(GGM_6F, 0, FALSE);
    GGFrames(10);
    DuelFX(0x538, 0x307);
    Ring();
    ChompMot(&w.chomp[BIG], CM_EAT);
    ChompMot(&w.chomp[LITTLE], CM_EAT);
    GGFrames(19);
    GGGuyMot(GGM_6C, 15, TRUE);
    w.race = r;
    w.raceT = 0;
    while (w.winner < 0) {
        GGFrame();
    }
    ChompMot(&w.chomp[BIG], CM_IDLE);
    ChompMot(&w.chomp[LITTLE], CM_IDLE);
    GGGuyMot(GGM_71, 0, FALSE);
    for (t = 0; t < 35; t++) {
        if (t == 9) {
            DuelFX(0x539, 0x307);
        }
        if (t >= 9 && t < 29 && (t - 9) % 5 == 0) {
            Ring();
        }
        GGFrame();
    }
    GGGuyMot(GGM_65, 15, TRUE);
    w.chomp[BIG].go = w.chomp[LITTLE].go = 3;
    GGFinish();
    c = &w.chomp[w.winner];
    c->go = 1;
    w.chomp[w.winner ^ 1].go = 2;
    ChompMot(&w.chomp[w.winner ^ 1], CM_LOSE);
    if (w.winner == w.sel) {
        DuelFX(0x517, 0x338);
        return (w.sel == BIG) ? 2 : (2 << r);
    }
    DuelFX(0x518, 4);
    return 0;
}
