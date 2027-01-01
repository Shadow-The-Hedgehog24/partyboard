/* The Game Guy games, played by hand: which one (ovl 0x81 func_800FD6F4) and what the four share. */
#include "gameguy.h"
#include "game/minigame_seq.h"

#define ACT_MAX 48
#define MOT_MAX 32
#define SPR_MAX 32

GGWORK gg;

static GGACT act[ACT_MAX];
static s32 actNum;
static s16 mot[MOT_MAX];
static s32 motNum;
static s16 spr[SPR_MAX];
static s32 sprNum;
static s16 guyMot[GGM_NUM];

static s16 lightGrp[2];
static s32 lightPeriod;
static s16 digit[3];
static s16 hand;
static float handX, handY, handTo;
static s16 timerId;
static s32 timerCnt, timerSub;

/* ---- models ---------------------------------------------------------------------------------------------- */

static GGACT *ActNew(s16 m, float x, float y, float z, float scale, s32 layer)
{
    GGACT *a = &act[actNum];

    if (actNum < ACT_MAX - 1) {
        actNum++;
    }
    a->mdl = m;
    a->rot.x = a->rot.y = a->rot.z = 0.0f;
    GGPos(a, x, y, z);
    GGScale(a, scale);
    if (m >= 0) {
        Hu3DModelCameraSet(m, GG_CAM);
        Hu3DModelLayerSet(m, layer);
        Hu3DModelPosSet(m, x, y, z);
        Hu3DModelScaleSet(m, scale, scale, scale);
        Hu3DMotionSpeedSet(m, GG_MOT_SPEED);
    }
    GGSnap(a);
    return a;
}

GGACT *GGModel(s32 file, float x, float y, float z, float scale, s32 layer)
{
    return ActNew(Hu3DModelCreateFile(file), x, y, z, scale, layer);
}

GGACT *GGLink(GGACT *of, float x, float y, float z, float scale, s32 layer)
{
    return ActNew((of->mdl >= 0) ? Hu3DModelLink(of->mdl) : -1, x, y, z, scale, layer);
}

void GGPos(GGACT *a, float x, float y, float z)
{
    a->pos.x = x;
    a->pos.y = y;
    a->pos.z = z;
}

void GGRot(GGACT *a, float x, float y, float z)
{
    a->rot.x = x;
    a->rot.y = y;
    a->rot.z = z;
}

void GGScale(GGACT *a, float s)
{
    a->scl.x = a->scl.y = a->scl.z = s;
}

void GGSnap(GGACT *a)
{
    a->pos0 = a->pos;
    a->rot0 = a->rot;
    a->scl0 = a->scl;
}

void GGShow(GGACT *a, BOOL on)
{
    if (a->mdl < 0) {
        return;
    }
    if (on) {
        Hu3DModelAttrReset(a->mdl, HU3D_ATTR_DISPOFF);
    } else {
        Hu3DModelAttrSet(a->mdl, HU3D_ATTR_DISPOFF);
    }
}

s16 GGMotLoad(s32 file)
{
    s16 m = Hu3DMotionCreateFile(file);

    if (m >= 0 && motNum < MOT_MAX) {
        mot[motNum++] = m;
    }
    return m;
}

void GGMot(GGACT *a, s16 m, s32 shift, BOOL loop)
{
    if (a->mdl < 0 || m < 0) {
        return;
    }
    DuelMotStart(a->mdl, m, shift * 2.0f, loop);
}

void GGMotSpeed(GGACT *a, float speed)
{
    if (a->mdl < 0) {
        return;
    }
    Hu3DModelAttrReset(a->mdl, HU3D_MOTATTR_REV | HU3D_MOTATTR_PAUSE);
    if (speed == 0.0f) {
        Hu3DModelAttrSet(a->mdl, HU3D_MOTATTR_PAUSE);
        return;
    }
    if (speed < 0.0f) {
        Hu3DModelAttrSet(a->mdl, HU3D_MOTATTR_REV);
        speed = -speed;
    }
    Hu3DMotionSpeedSet(a->mdl, speed * GG_MOT_SPEED);
}

void GGMotTime(GGACT *a, float key)
{
    if (a->mdl >= 0) {
        Hu3DMotionTimeSet(a->mdl, GG_TIME(key));
    }
}

void GGOnce(GGACT *a)
{
    if (a->mdl < 0) {
        return;
    }
    GGShow(a, TRUE);
    Hu3DModelAttrReset(a->mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(a->mdl, 0.0f);
}

void GGGuyCreate(float x, float y, float z, s32 m)
{
    gg.guy = GGModel(MP3D_FILE_GG, x, y, z, 1.0f, 1);
    GGGuyMot(m, 0, TRUE);
}

void GGGuyMot(s32 m, s32 shift, BOOL loop)
{
    if (guyMot[m] < 0) {
        guyMot[m] = GGMotLoad(MP3D_FILE_GG_MOT(m));
    }
    GGMot(gg.guy, guyMot[m], shift, loop);
}

/* the duelist's own model steps into the scene; DuelPlayerMot goes on moving it */
GGACT *GGHero(float x, float y, float z, s32 layer)
{
    s16 m = duelPlayerMdl[gg.player];
    GGACT *a = ActNew(-1, x, y, z, 1.0f, layer);

    a->mdl = m;
    if (m >= 0) {
        Hu3DModelCameraSet(m, GG_CAM);
    }
    return a;
}

static float Between(float from, float to, BOOL angle)
{
    float d = to - from;

    if (angle && (d > 180.0f || d < -180.0f)) {
        return to;
    }
    return from + d * 0.5f;
}

/* the models halfway to where they are now, or there */
static void ActDraw(BOOL half)
{
    s32 i;

    for (i = 0; i < actNum; i++) {
        GGACT *a = &act[i];
        Vec p = a->pos, r = a->rot, s = a->scl;

        if (a->mdl < 0) {
            continue;
        }
        if (half) {
            p.x = Between(a->pos0.x, p.x, FALSE);
            p.y = Between(a->pos0.y, p.y, FALSE);
            p.z = Between(a->pos0.z, p.z, FALSE);
            r.x = Between(a->rot0.x, r.x, TRUE);
            r.y = Between(a->rot0.y, r.y, TRUE);
            r.z = Between(a->rot0.z, r.z, TRUE);
            s.x = Between(a->scl0.x, s.x, FALSE);
            s.y = Between(a->scl0.y, s.y, FALSE);
            s.z = Between(a->scl0.z, s.z, FALSE);
        }
        Hu3DModelPosSet(a->mdl, p.x, p.y, p.z);
        Hu3DModelRotSet(a->mdl, r.x, r.y, r.z);
        Hu3DModelScaleSet(a->mdl, s.x, s.y, s.z);
        if (!half) {
            GGSnap(a);
        }
    }
}

/* ---- pictures -------------------------------------------------------------------------------------------- */

s16 GGSpr(s32 file, s32 bank, s32 prio, float x, float y, BOOL behind)
{
    void *data = HuDataSelHeapReadNum(file, HU_MEMNUM_OVL, HEAP_MODEL);
    s16 grp;

    if (data == NULL) {
        return -1; /* no room or no such file: play on without it */
    }
    grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(grp, 0, HuSprCreate(HuSprAnimRead(data), prio, bank)); /* freed with its sprite */
    HuSprAttrSet(grp, 0, HUSPR_ATTR_NOANIM);
    if (behind) {
        HuSprGrpDrawNoSet(grp, 0x7F);
    }
    GGSprScale(grp, 1.0f);
    GGSprPos(grp, x, y);
    if (sprNum < SPR_MAX) {
        spr[sprNum++] = grp;
    }
    return grp;
}

void GGSprShow(s16 grp, BOOL on)
{
    if (grp < 0) {
        return;
    }
    if (on) {
        HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrSet(grp, 0, HUSPR_ATTR_DISPOFF);
    }
}

void GGSprPos(s16 grp, float x, float y)
{
    if (grp < 0) {
        return;
    }
    HuSprPosSet(grp, 0, GGX(x), GGY(y));
}

void GGSprScale(s16 grp, float s)
{
    if (grp < 0) {
        return;
    }
    HuSprScaleSet(grp, 0, 1.8f * s, 2.0f * s);
}

void GGLights(s32 file, float x, float y, BOOL behind, s32 period)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        lightGrp[i] = GGSpr(file, i, 900, x, y, behind);
        GGSprShow(lightGrp[i], FALSE);
    }
    lightPeriod = period * 2;
}

void GGHand(float x, float y)
{
    handX = x;
    handY = y;
    handTo = 1.0f;
}

void GGHandOff(void)
{
    handTo = 0.0f;
}

/* the count: a coin, x, up to three digits from the left */
static void CountDraw(void)
{
    s32 n = gg.coin, i, d[3], num;

    if (n > 999) {
        n = 999;
    }
    if (n < 0) {
        n = 0;
    }
    num = (n >= 100) ? 3 : (n >= 10) ? 2 : 1;
    d[2] = n % 10;
    d[1] = (n / 10) % 10;
    d[0] = n / 100;
    for (i = 0; i < 3; i++) {
        GGSprShow(digit[i], i < num);
        if (i < num && digit[i] >= 0) {
            HuSprBankSet(digit[i], 0, d[3 - num + i]);
        }
    }
}

/* the bulbs, the count and the hand go on by themselves, also while Game Guy talks */
static void ScreenProc(void)
{
    static float scale, x, y;
    s32 t = 0, k = 0;

    scale = 0.0f;
    while (TRUE) {
        if (lightPeriod > 0 && ++t >= lightPeriod) {
            t = 0;
            k = (k + 1) % 3;
            GGSprShow(lightGrp[0], k == 1);
            GGSprShow(lightGrp[1], k == 2);
        }
        CountDraw();
        if (scale == 0.0f) {
            x = handX;
            y = handY;
        } else {
            /* 22 pixels in five frames */
            x += (handX - x) * 0.3f;
            y += (handY - y) * 0.3f;
        }
        if (scale < handTo) {
            scale += 0.125f;
        } else if (scale > handTo) {
            scale -= 0.125f;
        }
        GGSprShow(hand, scale > 0.0f);
        GGSprScale(hand, scale);
        GGSprPos(hand, x, y);
        HuPrcVSleep();
    }
}

/* ---- the scene --------------------------------------------------------------------------------------------- */

void GGCamera(float fov, float nearZ, float farZ, float zoom, float rotX, float x, float y, float z)
{
    float s = sind(rotX), c = cosd(rotX);

    Hu3DCameraCreate(GG_CAM);
    Hu3DCameraPerspectiveSet(GG_CAM, fov, nearZ, farZ, 4.0f / 3.0f);
    Hu3DCameraViewportSet(GG_CAM, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(GG_CAM, 0, 0, 640, 480);
    Hu3DCameraPosSet(GG_CAM, x, y - s * zoom, z + c * zoom, 0.0f, c, s, x, y, z); /* omOutView */
}

void GGFrame(void)
{
    if (gg.tick != NULL) {
        gg.tick();
    }
    ActDraw(TRUE);
    HuPrcVSleep();
    ActDraw(FALSE);
    HuPrcVSleep();
}

void GGFrames(s32 n)
{
    while (n-- > 0) {
        GGFrame();
    }
}

static void Fade(s32 mode, s32 time)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(mode, WIPE_TYPE_NORMAL, time);
    while (WipeStatGet()) {
        HuPrcVSleep();
    }
}

void GGOpen(void)
{
    ActDraw(FALSE);
    Fade(WIPE_MODE_IN, 32);
}

static void Banner(s16 id, s32 limit)
{
    s32 t;

    for (t = 0; MGSeqStatGet(id) && t < limit; t++) {
        GGFrame();
    }
}

void GGStart(void)
{
    Banner(MGSeqCreate(MG_SEQ_TYPE_4P, MG_SEQ_WORD_START), 300);
    MGSeqPauseEnableCtrl(0); /* START lets the Mini-Game pause menu open; this is still the map */
}

void GGFinish(void)
{
    DuelSeqStop();
    Banner(MGSeqCreate(MG_SEQ_TYPE_4P, MG_SEQ_WORD_FINISH), 300);
}

void GGTimerOn(void)
{
    timerCnt = 10;
    timerSub = 0;
    timerId = MGSeqTimerCreateXY(10, 281, 112);
}

BOOL GGTimerStep(void)
{
    if (++timerSub >= 30) {
        timerSub = 0;
        timerCnt--;
        MGSeqParamSet(timerId, 1, (timerCnt > 0) ? timerCnt : 0);
    }
    return timerCnt <= 0;
}

void GGTimerOff(void)
{
    if (timerId >= 0) {
        MGSeqParamSet(timerId, 1, -1);
    }
    timerId = -1;
}

/* GGFrame lasts two of the pad's frames: a press in either counts */
static BOOL pressed;

static void PadProc(void)
{
    while (TRUE) {
        if (HuPadBtnDown[DP(gg.player)->pad] & PAD_BUTTON_A) {
            pressed = TRUE;
        }
        HuPrcVSleep();
    }
}

BOOL GGButton(void)
{
    BOOL p = pressed;

    pressed = FALSE;
    return p;
}

s32 GGStickX(void)
{
    s32 x = HuPadStkX[DP(gg.player)->pad];

    return (x > 40) ? 1 : (x < -40) ? -1 : 0;
}

s32 GGStickY(void)
{
    s32 y = HuPadStkY[DP(gg.player)->pad];

    return (y > 40) ? 1 : (y < -40) ? -1 : 0;
}

/* ---- Game Guy's lines ------------------------------------------------------------------------------------- */

const char *GGName(s32 id)
{
    const char *s = DuelMesGet(id);

    return (s[0] == 0x0B) ? s + 1 : s;
}

void GGMes(s32 id, const char *a0)
{
    DuelMesId(gg.player, id, a0, NULL);
    DuelWinClose();
}

BOOL GGYes(s32 id)
{
    BOOL yes = DuelChoiceId(gg.player, id, 0, NULL, NULL) == 0;

    HuPrcVSleep();
    return yes;
}

/* hello, "want to hear the rules?", the rules, let's go */
void GGIntro(s32 hello, s32 ask, s32 rules, s32 go)
{
    DuelFX(0x11D, -1);
    DuelMesId(gg.player, hello, NULL, NULL);
    if (GGYes(ask)) {
        DuelMesId(gg.player, rules, NULL, NULL);
    }
    GGMes(go, NULL);
}

s32 GGRand(s32 range)
{
    return DuelRand(range);
}

/* ---- the whole visit -------------------------------------------------------------------------------------- */

/* the stream if the N64 song is there, else MP4's own jingle */
static s32 Jingle(s32 song, s32 stream)
{
    s32 no;

    DuelSeqStop();
    no = HuAudSStreamPlay(0x100 + song);
    if (no < 0) {
        no = HuAudSStreamPlay(stream);
    }
    return no;
}

s32 DuelGameGuyPlay(s32 player)
{
    HUPROCESS *screen, *pad;
    Vec heroPos;
    float heroRot;
    s32 i, r, mul, song;
    s16 id;

    DuelWinClose();
    DuelSeqStop();
    Fade(WIPE_MODE_OUT, 32);
    DuelPlayerPosGet(player, &heroPos);
    heroRot = DuelPlayerRotGet(player);
    DuelStatusShow(FALSE);
    DuelViewShow(FALSE);

    memset(&gg, 0, sizeof(gg));
    gg.player = player;
    gg.coin = DP(player)->gameCoin;
    actNum = motNum = sprNum = 0;
    lightPeriod = 0;
    handTo = 0.0f;
    timerId = -1;
    pressed = FALSE;
    for (i = 0; i < GGM_NUM; i++) {
        guyMot[i] = -1;
    }
    GGSpr(MP3D_FILE_GG_COIN, 0, 600, 30, 22, FALSE);
    GGSpr(MP3D_FILE_GG_COIN, 1, 600, 42, 22, FALSE);
    for (i = 0; i < 3; i++) {
        digit[i] = GGSpr(MP3D_FILE_GG_DIGIT, 0, 600, 54 + i * 12, 22, FALSE);
    }
    hand = GGSpr(MP3D_FILE_GG_HAND, DP(player)->mp3chr & 7, 500, 0, 0, FALSE);
    screen = HuPrcChildCreate(ScreenProc, 0x1000, 0x1000, 0, HuPrcCurrentGet());
    pad = HuPrcChildCreate(PadProc, 0x1000, 0x800, 0, HuPrcCurrentGet());
    DuelSeqPlay(0x43, 44);

    /* func_800FD6F4 */
    r = DuelRand(100);
    if (r < 5) {
        mul = GGRoulette();
    } else if (r < 30) {
        mul = GGLucky7();
    } else if (r < 65) {
        mul = GGMagicBoxes();
    } else {
        mul = GGSweetSurprise();
    }

    if (mul > 0) {
        song = Jingle(0x73, 1);
        id = MGSeqWinCreate(DP(player)->character, -1, -1, -1);
    } else {
        song = Jingle(0x71, 4);
        id = MGSeqLoseCreate(DP(player)->character, -1, -1, -1);
    }
    GGFrames(135);
    if (song >= 0) {
        HuAudSStreamFadeOut(song, 1000);
    }
    Fade(WIPE_MODE_OUT, 40);

    /* back to the map */
    MGSeqKill(id);
    HuPrcKill(screen);
    HuPrcKill(pad);
    HuPrcVSleep();
    for (i = 0; i < sprNum; i++) {
        HuSprGrpKill(spr[i]);
    }
    for (i = actNum - 1; i >= 0; i--) { /* links before what they are links of */
        if (act[i].mdl >= 0 && act[i].mdl != duelPlayerMdl[player]) {
            Hu3DModelKill(act[i].mdl);
        }
    }
    for (i = 0; i < motNum; i++) {
        Hu3DMotionKill(mot[i]);
    }
    actNum = motNum = sprNum = 0;
    Hu3DCameraKill(GG_CAM);
    if (gg.hero != NULL && duelPlayerMdl[player] >= 0) {
        Hu3DModelCameraSet(duelPlayerMdl[player], 1);
        DuelPlayerMot(player, DUEL_MOT_IDLE, TRUE);
        DuelPlayerPosSet(player, &heroPos);
        DuelPlayerRot(player, heroRot);
    }
    DuelViewShow(TRUE);
    DuelStatusShow(TRUE);
    DuelSeqPlay(0x1E, 0x0D);
    Fade(WIPE_MODE_IN, 32);
    return mul;
}
