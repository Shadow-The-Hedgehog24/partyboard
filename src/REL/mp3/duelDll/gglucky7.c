/* Game Guy's Lucky 7 (ovl 0x43): roll the die and climb that many steps, once or twice; the seventh step wins ten
 * times the coins, the eighth is over the edge. */
#include "gameguy.h"

#define FALL 8           /* that many steps: over the edge */
#define V_JUMP -1.47f
#define V_MAX 1.7f

/* D_8010D1FC / D_8010D26C: the height of each step (the last: out in the air) */
static const float heroStep[FALL] = { 75.0f, 125.0f, 175.0f, 225.0f, 275.0f, 325.0f, 375.0f, 425.0f };
static const float guyStep[FALL] = { 100.0f, 150.0f, 200.0f, 250.0f, 300.0f, 350.0f, 375.0f, 425.0f };

static struct {
    s32 hero, guy;          /* the steps they are on, 0 = the ground */
    GGACT *heroShadow, *guyShadow;
    GGACT *dice, *roll[6], *puff, *dizzy;
    s32 diceTime;           /* -1 away, else frames since it came */
    s32 rollShown, rollTime;
    s16 num[7];
    float numScale[7];
    s32 front;              /* Game Guy comes to the front after his fall: 0 no, 1-3 */
    s32 guyUp;              /* frames until he has got up */
} w;

static void Fall(GGACT *a, float *v, float step, float up, float down)
{
    if (*v > V_MAX) {
        *v = V_MAX;
    }
    a->pos.y += *v * *v * ((*v >= 0.0f) ? -down : up);
    *v += step;
}

static void ShadowSet(GGACT *s, GGACT *of, float right, float z)
{
    BOOL on = of->pos.x >= right || of->pos.x <= -400.0f; /* on the steps there is none */

    GGPos(s, of->pos.x, 0.0f, z);
    GGScale(s, (1340.0f - of->pos.y) / 1340.0f);
    GGShow(s, on && of->pos.z < 1000.0f);
}

static void Tick(void)
{
    s32 i;

    ShadowSet(w.heroShadow, gg.hero, 300.0f, 10.0f);
    ShadowSet(w.guyShadow, gg.guy, 350.0f, (gg.guy->pos.z < 1000.0f) ? gg.guy->pos.z : -100.0f);
    /* the number of the step the player is on grows */
    for (i = 0; i < 7; i++) {
        if (i == w.hero - 1) {
            w.numScale[i] += 0.125f;
        } else {
            w.numScale[i] -= 0.1f;
        }
        if (w.numScale[i] > 1.0f) {
            w.numScale[i] = 1.0f;
        }
        if (w.numScale[i] < 0.5f) {
            w.numScale[i] = 0.5f;
        }
        GGSprScale(w.num[i], w.numScale[i]);
    }
    /* the die: grows, shows sides at random for ten frames, then spins; away after the hit */
    if (w.diceTime >= 0) {
        if (w.dice->scl.x < 1.0f) {
            w.dice->scl.x += 0.4f;
            w.dice->scl.y = w.dice->scl.z = w.dice->scl.y + 0.8f;
        }
        if (++w.diceTime == 10) {
            GGRot(w.dice, 0.0f, 0.0f, 0.0f);
            GGSnap(w.dice);
            DuelFX(0x51B, 0x302);
        } else if (w.diceTime > 10) {
            w.dice->rot.x += 36.0f;
            if (w.dice->rot.x >= 360.0f) {
                w.dice->rot.x -= 360.0f;
                w.dice->rot0.x -= 360.0f;
            }
        }
    } else {
        w.dice->scl.x -= 0.2f;
        if (w.dice->scl.x < 0.0f) {
            w.dice->scl.x = 0.0f;
        }
        w.dice->scl.y = w.dice->scl.z = w.dice->scl.x;
    }
    if (w.dice->scl.x > 1.0f) {
        w.dice->scl.x = 1.0f;
    }
    if (w.dice->scl.y > 1.0f) {
        w.dice->scl.y = w.dice->scl.z = 1.0f;
    }
    GGShow(w.dice, w.dice->scl.x > 0.0f);
    /* the number rolled: grows for ten frames, stays, shrinks */
    if (w.rollShown >= 0) {
        GGACT *r = w.roll[w.rollShown];
        s32 t = w.rollTime++;

        GGScale(r, (t < 10) ? (t + 1) * 0.1f : (t < 27) ? 1.0f : 1.0f - (t - 26) * 0.1f);
        if (t >= 36) {
            GGShow(r, FALSE);
            w.rollShown = -1;
        }
    }
    /* D_8010D800 5: Game Guy runs to the front of the steps */
    if (w.front == 1) {
        gg.guy->pos.z += 100.0f;
        if (gg.guy->pos.z >= 900.0f) {
            w.front = 2;
        }
    } else if (w.front == 2) {
        gg.guy->rot.y = 90.0f;
        gg.guy->pos.x += 15.0f;
        if (gg.guy->pos.x >= 0.0f) {
            w.front = 3;
        }
    } else if (w.front == 3) {
        gg.guy->rot.y -= 10.0f;
        if (gg.guy->rot.y <= 0.0f) {
            gg.guy->rot.y = 0.0f;
            GGGuyMot(GGM_65, 4, TRUE);
            w.front = 0;
        }
    }
}

static void PuffAt(float x, float y, float z)
{
    GGPos(w.puff, x, y, z);
    GGSnap(w.puff);
    GGOnce(w.puff);
}

static void DiceCome(GGACT *who, float z)
{
    GGPos(w.dice, who->pos.x, who->pos.y + 250.0f, z);
    GGRot(w.dice, GGRand(4) * 90.0f, GGRand(4) * 90.0f, 0.0f);
    GGScale(w.dice, 0.0f);
    GGSnap(w.dice);
    w.diceTime = 0;
}

/* five frames after the swing: the hit */
static s32 DiceHit(void)
{
    s32 n;

    GGFrames(5);
    DuelFX(0x51C, 0x303);
    PuffAt(w.dice->pos.x, w.dice->pos.y - 50.0f, w.dice->pos.z + 120.0f);
    n = GGRand(6);
    w.diceTime = -1;
    w.rollShown = n;
    w.rollTime = 0;
    GGPos(w.roll[n], w.dice->pos.x, w.dice->pos.y, w.dice->pos.z);
    GGScale(w.roll[n], 0.0f);
    GGSnap(w.roll[n]);
    GGShow(w.roll[n], TRUE);
    GGFrames(26);
    return n + 1;
}

static void TurnTo(GGACT *a, float to)
{
    while (a->rot.y != to) {
        a->rot.y += (a->rot.y > to) ? -10.0f : 10.0f;
        if (a->rot.y > to - 5.0f && a->rot.y < to + 5.0f) {
            a->rot.y = to;
        }
        GGFrame();
    }
}

/* func_80108B64: the player hops up a step */
static void HeroHop(void)
{
    s32 s = w.hero;
    float v = V_JUMP;
    BOOL landed = FALSE;

    TurnTo(gg.hero, 270.0f);
    DuelPlayerMot(gg.player, DUEL_MOT_JUMP, FALSE);
    GGFrames(4);
    while (!landed) {
        gg.hero->pos.x -= 7.14f;
        landed = v >= 0.0f;
        Fall(gg.hero, &v, 0.22f, 35.0f, 35.0f);
        landed = landed && gg.hero->pos.y < heroStep[s];
        if (landed) {
            gg.hero->pos.y = heroStep[s];
            w.hero++;
            if (s != FALL - 1) {
                DuelFX(0x524 + s, 1);
            }
        }
        GGFrame();
    }
    if (s != FALL - 1) {
        DuelPlayerMot(gg.player, DUEL_MOT_IDLE, TRUE);
    }
    GGFrames(2);
}

/* func_80109570: ... and so does Game Guy */
static void GuyHop(void)
{
    s32 s = w.guy;
    float v = V_JUMP;
    BOOL landed = FALSE;

    if (gg.guy->rot.y != 270.0f) {
        GGGuyMot(GGM_65, 4, TRUE);
        TurnTo(gg.guy, 270.0f);
    }
    GGFrames(4);
    DuelFX(0x519, -1);
    GGGuyMot(GGM_67, 4, TRUE);
    while (!landed) {
        if (s == FALL - 1 && v >= 0.8f) {
            break;
        }
        gg.guy->pos.x -= (s == 0) ? 11.5f : (s == FALL - 1) ? 17.0f : 7.14f;
        if (s == FALL - 1) {
            gg.guy->rot.y += 5.0f;
        }
        landed = v >= 0.0f;
        Fall(gg.guy, &v, 0.22f, 35.0f, 35.0f);
        landed = landed && gg.guy->pos.y < guyStep[s];
        if (landed) {
            gg.guy->pos.y = guyStep[s];
            DuelFX(0x51A, 1);
        }
        GGFrame();
    }
    w.guy++;
    if (s == FALL - 1) {
        return;
    }
    GGGuyMot(GGM_70, 10, FALSE);
    GGFrames(3);
    GGGuyMot(GGM_65, 4, TRUE);
}

/* func_8010783C: Game Guy over the edge: down, a bounce, and up again */
static void GuyFall(void)
{
    float v = 0.0f;
    s32 t = 0;

    GGGuyMot(GGM_74, 15, FALSE);
    DuelFX(0x51D, 0x318);
    while (gg.guy->pos.y > 0.0f) {
        v += 0.11f;
        Fall(gg.guy, &v, 0.0f, 0.0f, 17.75f);
        if (++t == 15) {
            GGMotSpeed(gg.guy, 0.0f);
        }
        GGFrame();
    }
    DuelFX(0x520, 0x316);
    PuffAt(gg.guy->pos.x, 0.0f, -50.0f);
    GGMotSpeed(gg.guy, 0.0f);
    v = V_JUMP;
    do {
        v += 0.22f;
        Fall(gg.guy, &v, 0.0f, 17.5f, 17.5f);
        if (gg.guy->rot.y < 360.0f) {
            gg.guy->rot.y += 10.0f;
        }
        GGFrame();
    } while (gg.guy->pos.y > 0.0f || v < 0.0f);
    gg.guy->pos.y = 0.0f;
    GGMotSpeed(gg.guy, 1.0f);
    while (gg.guy->rot.y < 360.0f) {
        gg.guy->rot.y += 10.0f;
        GGFrame();
    }
    gg.guy->rot.y = gg.guy->rot0.y = 0.0f;
    GGFrames(18);
    GGGuyMot(GGM_65, 4, TRUE);
}

/* func_80107AC4: the player over the edge */
static void HeroFall(void)
{
    float v = 0.0f;

    DuelFX(0x51D, 0x318);
    DuelPlayerMot(gg.player, DUEL_MOT_LOSE, FALSE);
    while (gg.hero->pos.y > 0.0f) {
        v += 0.11f;
        Fall(gg.hero, &v, 0.0f, 0.0f, 17.5f);
        GGFrame();
    }
    DuelFX(0x520, 0x316);
    gg.hero->pos.y = 0.0f;
    PuffAt(gg.hero->pos.x, 0.0f, 50.0f);
    v = V_JUMP;
    do {
        v += 0.15f;
        Fall(gg.hero, &v, 0.0f, 17.5f, 17.5f);
        if (gg.hero->rot.y < 360.0f) {
            gg.hero->rot.y += 10.0f;
        }
        GGFrame();
    } while (gg.hero->pos.y > 0.0f || v < 0.0f);
    gg.hero->pos.y = 0.0f;
    DuelFX(0x51E, 0x363);
    GGPos(w.dizzy, gg.hero->pos.x, 125.0f, 0.0f);
    GGSnap(w.dizzy);
    GGShow(w.dizzy, TRUE);
    TurnTo(gg.hero, 360.0f);
}

static void GuyRoll(void)
{
    s32 n;

    DiceCome(gg.guy, -100.0f);
    GGFrames(41);
    GGGuyMot(GGM_69, 0, FALSE);
    for (n = DiceHit(); n > 0 && w.guy < FALL; n--) {
        GuyHop();
    }
    if (w.guy >= FALL) {
        GuyFall();
        return;
    }
    GGFrames(6);
    TurnTo(gg.guy, 360.0f);
}

static void HeroRoll(void)
{
    s32 n;

    DiceCome(gg.hero, 0.0f);
    GGTimerOn();
    GGFrames(10);
    GGButton();
    while (!GGTimerStep() && !GGButton()) {
        GGFrame();
    }
    GGTimerOff();
    DuelPlayerMot(gg.player, DUEL_MOT_JUMP, FALSE);
    n = DiceHit();
    DuelPlayerMot(gg.player, DUEL_MOT_IDLE, TRUE);
    while (n-- > 0 && w.hero < FALL) {
        HeroHop();
    }
    if (w.hero >= FALL) {
        HeroFall();
        return;
    }
    GGFrames(6);
    TurnTo(gg.hero, 360.0f);
}

/* func_80107090 */
static BOOL GuyWantsMore(void)
{
    static const s8 pct[FALL + 1] = { 100, 100, 100, 100, 30, 10, 0, 0, 0 };

    return w.hero >= w.guy || GGRand(100) < pct[w.guy];
}

/* func_80107270 */
static BOOL HeroWantsMore(void)
{
    DuelFX(0x11D, -1);
    if (w.hero < w.guy && w.guy < FALL) {
        return GGYes(0x2B06);
    }
    /* it has won already: ten times the coins, or nothing? */
    if (w.hero == 1) {
        DuelMesId(gg.player, 0x2B09, NULL, NULL);
        return GGYes(0x2B0A);
    }
    DuelMesId(gg.player, 0x2B07, GGName(0x2B09 + w.hero), NULL);
    return GGYes(0x2B08);
}

/* func_80106500: Game Guy jumps out of the picture and comes down by the steps; the player walks in */
static void WalkIn(void)
{
    float v = -V_MAX;
    s32 t = 0, wait = 0;
    BOOL down = FALSE;

    GGGuyMot(GGM_6E, 0, FALSE);
    DuelPlayerMot(gg.player, DUEL_MOT_WALK, TRUE);
    GGPos(gg.hero, 1000.0f, 0.0f, 0.0f);
    GGRot(gg.hero, 0.0f, 270.0f, 0.0f);
    GGSnap(gg.hero);
    while (!down || gg.hero->rot.y < 360.0f) {
        if (gg.hero->pos.x > 350.0f) {
            gg.hero->pos.x -= 10.0f;
        } else if (gg.hero->rot.y < 360.0f) {
            gg.hero->rot.y += 10.0f;
            if (gg.hero->rot.y >= 360.0f) {
                gg.hero->rot.y = 360.0f;
                DuelPlayerMot(gg.player, DUEL_MOT_IDLE, TRUE);
            }
        }
        if (t < 30) {
            if (t >= 25) {
                v += 0.11f;
                Fall(gg.guy, &v, 0.0f, 26.0f, 17.5f);
            }
            if (++t == 30) {
                GGPos(gg.guy, 450.0f, 800.0f, -100.0f);
                GGRot(gg.guy, 0.0f, 360.0f, 0.0f);
                GGSnap(gg.guy);
                GGMotSpeed(gg.guy, 0.0f);
                v = 0.0f;
            }
        } else if (wait < 30) {
            if (++wait == 30) {
                GGMotSpeed(gg.guy, 1.0f);
            }
        } else if (!down) {
            v += 0.11f;
            Fall(gg.guy, &v, 0.0f, 26.0f, 17.5f);
            if (gg.guy->pos.y <= 0.0f) {
                gg.guy->pos.y = 0.0f;
                GGGuyMot(GGM_65, 4, TRUE);
                PuffAt(450.0f, 0.0f, -50.0f);
                down = TRUE;
            }
        }
        GGFrame();
    }
}

s32 GGLucky7(void)
{
    static const s16 numX[7] = { 225, 199, 173, 147, 121, 95, 68 };
    s32 i;
    BOOL won;

    memset(&w, 0, sizeof(w));
    w.diceTime = -1;
    w.rollShown = -1;
    GGCamera(6.57f, 2000.0f, 8500.0f, 8075.0f, 0.0f, 0.0f, 350.0f, 0.0f);
    GGSpr(MP3D_FILE_GL_BG, 0, 1000, 160, 120, TRUE);
    GGLights(MP3D_FILE_GL_LIGHT, 160, 57, TRUE, 10);
    for (i = 0; i < 7; i++) {
        w.num[i] = GGSpr(MP3D_FILE_GL_NUM, i, 700, numX[i], (i == 6) ? 200 : 202, i != 0);
        w.numScale[i] = 0.5f;
    }
    GGGuyCreate(0.0f, 190.0f, 5100.0f, GGM_65);
    /* the duelist from the map, borrowed for a while */
    gg.hero = GGHero(1000.0f, 0.0f, 0.0f, 1);
    w.heroShadow = GGModel(MP3D_FILE_SHADOW, 1000.0f, 0.0f, 10.0f, 1.0f, 0);
    w.heroShadow->rot.x = 15.0f;
    w.guyShadow = GGModel(MP3D_FILE_SHADOW, 0.0f, 5000.0f, -100.0f, 1.0f, 0);
    w.guyShadow->rot.x = 15.0f;
    w.dice = GGModel(MP3D_FILE_GL_DICE, 0.0f, 0.0f, 0.0f, 0.0f, 2);
    GGShow(w.dice, FALSE);
    for (i = 0; i < 6; i++) {
        w.roll[i] = GGModel(MP3D_FILE_GL_ROLL(i + 1), 0.0f, 0.0f, 0.0f, 1.0f, 3);
        GGShow(w.roll[i], FALSE);
    }
    w.puff = GGModel(MP3D_FILE_PUFF, 0.0f, 0.0f, 0.0f, 2.0f, 4);
    GGShow(w.puff, FALSE);
    w.dizzy = GGModel(MP3D_FILE_GL_DIZZY, 0.0f, 0.0f, 0.0f, 1.0f, 4);
    GGShow(w.dizzy, FALSE);
    gg.tick = Tick;
    Tick();
    GGShow(w.guyShadow, FALSE);
    GGOpen();

    GGIntro(0x2B00, 0x2B01, 0x2B02, 0x2B03);
    WalkIn();
    GGStart();
    GuyRoll();
    HeroRoll();
    if (w.hero < FALL) {
        BOOL more = GuyWantsMore();

        DuelFX(0x11D, -1);
        GGMes(more ? 0x2B04 : 0x2B05, NULL);
        if (more) {
            GuyRoll();
        }
        more = HeroWantsMore();
        DuelWinClose();
        if (more) {
            if (w.guy >= FALL) {
                GGGuyMot(GGM_73, 4, TRUE);
                w.front = 1;
            }
            GGFrames(15);
            HeroRoll();
        }
    }
    GGFinish();
    won = w.hero < FALL && (w.hero >= w.guy || w.guy >= FALL);
    if (won) {
        DuelFX((w.hero == 7) ? 0x522 : 0x535, 0x338);
        DuelPlayerMot(gg.player, DUEL_MOT_WIN, FALSE);
        GGGuyMot(GGM_6B, 0, TRUE);
    } else {
        DuelFX(0x518, 4);
        if (w.hero < FALL) {
            DuelPlayerMot(gg.player, DUEL_MOT_LOSE, FALSE);
        }
        GGGuyMot(GGM_67, 4, TRUE);
    }
    return !won ? 0 : (w.hero == 7) ? 10 : 2;
}
