/* Mario Party 1 (N64) port: Balloon Burst (MP1 USA ovl 0x13 -> m119Dll).
 *
 * Function mapping to MP1 ovl 0x13 (tools/n64mg/_work/m119/disasm.txt):
 *   ObjectSetup / M119_InitEnv     <- func_800F65E0 (init, camera, lights, models, objs)
 *   M119_CameraSet                 <- func_800F6BAC (initial Center/CRot/CZoom)
 *   M119_StageInit / Update        <- func_800F6C44 / func_800F6D14 (stage + sky scroll)
 *   M119_PlayerInit                <- func_800F6DB8 + 70E0..7140 (4 players + AI params)
 *   M119_ExitCheck                 <- func_800F7160 (pause quit -> fade out -> return)
 *   M119_MainInit / Update         <- func_800F71D8 / func_800F7298 (timer, burst, winner)
 *   M119_RigInit                   <- func_800F77D0 (pump, 5 hose segs, balloon, shadow)
 *   M119_RigHide                   <- func_800F7D9C (hide pump/hose/balloon on pop)
 *   M119_PlayerPoseInit            <- func_800F7E38 (initial pump pose + gauge bank)
 *   M119_PlayerUpdate              <- func_800F7F94 (A + Z/B pumping + air vol formula)
 *   M119_RigUpdate                 <- func_800F8670 (hose pulses, zoom, wobble, burst)
 *   M119_HoseAndBalloonUpdate      <- func_800F8D6C (sway + hose kinematics + positioning)
 *   M119_HoseCurveCalc             <- func_800F9368 (5-segment curved hose solver)
 *   M119_BalloonFaceSet            <- func_800F94E0 (Bowser face/teeth texture swap)
 *   M119_IntroUpdate               <- func_800F9520 (wipe in, BGM, START!, timer start)
 *   M119_EndSeqUpdate              <- func_800F95F8 (pop, 9 smoke puffs, zoom-in, bounce, result)
 *   M119_PopBalloonSwap            <- func_800FA8A4 (switch balloon to 1.5x pop model)
 *   M119_FloatSwayCalc             <- func_800FA9C4 (figure-8 balloon sway vector)
 *   M119_CpuInputUpdate            <- func_800FAA6C (difficulty-tuned CPU A/Z pump AI)
 */
#include "m119.h"

/* Undefine mp1game.h sound aliases so we can call MP4 HuAud* directly as fallback */
#undef HuAudFXPlay
#undef HuAudFXStop
#undef HuAudFXPitchSet
#undef HuAudSeqPlay
#undef HuAudSeqFadeOut
#undef CharFXPlay

/* ---- Static constant tables (bit-exact from MP1 ovl 0x13 .data dump) ---- */

static const s32 m119_mp1Data[] = { M119_MP1_DATA };

/* Player floor spawn positions (0x800FAEE0): staggered -37.5 Z per player */
static const Vec m119_playerSpawn[M119_PLAYER_COUNT] = {
    { -450.0f, 0.0f, 825.0f },
    { -150.0f, 0.0f, 787.5f },
    {  150.0f, 0.0f, 750.0f },
    {  450.0f, 0.0f, 712.5f }
};

/* Per-character pump Z offset from player (0x800FAF20 for MP1 0..5, extended for MP4) */
static const float m119_charPumpOfsZ[8] = {
    35.0f,  /* 0: Mario */
    40.0f,  /* 1: Luigi */
    40.0f,  /* 2: Peach */
    50.0f,  /* 3: Yoshi */
    65.0f,  /* 4: Wario */
    100.0f, /* 5: Donkey Kong */
    40.0f,  /* 6: Daisy */
    45.0f   /* 7: Waluigi */
};

/* Stereo pan per player 0..3 (0x800FAF10) */
static const s16 m119_playerPan[M119_PLAYER_COUNT] = {
    32, 48, 80, 96
};

/* Pump gauge ATB bank lookup (0x800FAF78: 9 entries)
 * Pull up (charge 0..5 -> idx 0..3): banks 3, 2, 1, 0
 * Push down (charge 5..0 -> idx 4..7): banks 7, 6, 5, 4
 * Blink when ready (charge >= 5): toggles idx 3 (bank 0) and idx 8 (bank 8) */
static const u8 m119_pumpTexBank[9] = {
    3, 2, 1, 0, 7, 6, 5, 4, 8
};

/* Bowser balloon strain face flash stages & tick durations (0x800FACC8, 0x800FACD8) */
static const s16 m119_faceFlashStage[8] = {
    1, 2, 3, 4, 3, 2, 1, 0
};
static const s16 m119_faceFlashDur[8] = {
    1, 1, 1, 3, 1, 1, 1, -1
};

/* Initial templates for the 9 explosion smoke particles (0x800FACE8..0x800FAEDC) */
typedef struct {
    float angleDeg;
    float speed;
    float scaleX;
    float scaleY;
    float dScaleX;
    float dScaleY;
    float duration;
    s16 alpha;
} M119BoomInit;

static const M119BoomInit m119_boomInit[M119_BOOM_SPR_COUNT] = {
    {   0.0f, 0.0f, 1.5f, 1.5f, 1.1250f, 0.6250f, 3.5714285f, 163 },
    {  90.0f, 7.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       183 },
    { 180.0f, 7.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    { 270.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    {   0.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    {  45.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    { 135.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    { 225.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 },
    { 315.0f, 9.0f, 1.0f, 1.0f, 1.0625f, 0.6875f, 4.0f,       153 }
};

/* System HUD SFX map for N64GMes (populated from MP1 bank 119 at ObjectSetup) */
static N64SndMap m119_sysFxMap[] = {
    { 0x251, -1 }, /* START! (MP1 0x0F5) */
    { 0x253, -1 }, /* FINISH! (MP1 0x0F6) */
    { 0x255, -1 }, /* DRAW (MP1 0x0F8) */
    { 8,     -1 }, /* countdown tick (MP1 0x047) */
    { -1,    -1 }
};

/* ---- Mutable game state (ALL reset in ObjectSetup!) ---- */

typedef struct {
    u16 phase;          /* M119_PHASE_* */
    u16 introState;     /* 0: wait wipe, 1: START, 2: wait START */
    u16 endState;       /* 0..17 state machine (func_800F95F8) */
    s16 winner;         /* 0..3 or -1 on draw */
    u16 timeUpFlag;     /* 1 if 30s timer reached 0 */
    u16 isBowserSpace;  /* Mp1IsBoardSpaceLaunch() */
    u16 timerSec;       /* 30 -> 0 */
    u16 timerTick;      /* 30 -> 0 (30 Hz ticks per second) */
    u16 burstMask;      /* bitmask (1 << p) of players who reached 100% this tick */
    u16 popDelay;       /* 10-tick pause before pop explosion */
    u16 popCleanupWait; /* 1-tick wait in endState 4 */
    u16 endWaitTimer;   /* wait timer in endStates 10/13/14 */
    u16 endHideFlag;    /* set once pumps/balloons are hidden behind smoke */

    /* Camera dynamic zoom & winner zoom-in pan/bounce */
    float targetZoom;
    u16 zoomStage;      /* 0 -> 1 at infl>=33 -> 2 at infl>=66 */
    float camStartRotX;
    float camDeltaRotX;
    float camArcAngle;  /* 90 -> 0 by -6/tick */
    Vec camTargetCenter;
    Vec camStepCenter;
    float bounceMinZ;
    float bounceMaxZ;
    float bounceSettleZ;
    float bounceVelZ;
    u16 bounceCount;

    /* Stage & sky scroll */
    s16 stageMdl;
    s16 skyScrollId;
    float skyScrollU;

    /* Shared assets */
    s16 hoseBaseMdl;
    s16 pumpAnimBase;
    s16 faceTexMdl[4];
    void *faceTeethPtr[M119_FACE_STAGES];
    void *faceSkinPtr[M119_FACE_STAGES];
    ANIMDATA *boomAnim;

    /* Audio handles */
    s32 bgmSeqHandle;
    s32 bgmStreamHandle;
    s32 jingleHandle;

    /* Objects & actors */
    N64Obj *mainObj;
    N64Obj *introObj;
    N64Obj *endObj;
    N64Obj *exitObj;
    M119Player players[M119_PLAYER_COUNT];
    M119Rig rigs[M119_PLAYER_COUNT];
    M119BoomSpr boomSpr[M119_BOOM_SPR_COUNT];
    u8 exiting;
} M119State;

static M119State m119;

/* ---- Forward declarations ---- */

static void M119_StageUpdate(N64Obj *obj);
static void M119_MainUpdate(N64Obj *obj);
static void M119_IntroUpdate(N64Obj *obj);
static void M119_EndSeqUpdate(N64Obj *obj);
static void M119_PlayerUpdate(N64Obj *obj);
static void M119_RigUpdate(N64Obj *obj);
static void M119_ExitWatch(N64Obj *obj);
static void M119_ExitWaitWipe(N64Obj *obj);
static void M119_HoseAndBalloonUpdate(s32 pIdx, float liftWeight);

/* ---- Audio helpers (MP1 bank first, crisp MP4 native fallback) ---- */

static s32 M119_PlaySE(s32 mp1Se, s32 mp4Fallback, s16 pan, s16 pitchCents)
{
    s32 seId;
    s32 handle;

    (void)mp4Fallback;
    seId = Mp7SndSeGet(mp1Se);
    if (seId < 0) {
        return -1;
    }
    handle = HuAudFXPlay(seId);
    if (handle >= 0) {
        if (pan >= 0) {
            HuAudFXPanning(handle, pan);
        }
        if (pitchCents != 0) {
            N64FXPitchSet(handle, pitchCents);
        }
    }
    return handle;
}

static void M119_StartBGM(void)
{
    m119.bgmStreamHandle = -1;
    m119.bgmSeqHandle = -1;
    N64SeqPlay(M119_MUS_BGM);
}

static void M119_FadeOutBGM(s32 frames30Hz)
{
    N64SeqFadeOut(frames30Hz * 2);
    if (m119.bgmSeqHandle >= 0) {
        HuAudSeqFadeOut(m119.bgmSeqHandle, (frames30Hz * 1000) / 30);
        m119.bgmSeqHandle = -1;
    }
}

static void M119_PlayJingle(s32 mp1Song, s16 mp4StreamFallback)
{
    (void)mp4StreamFallback;
    if (m119.bgmSeqHandle >= 0) {
        HuAudSeqFadeOut(m119.bgmSeqHandle, 50);
        m119.bgmSeqHandle = -1;
    }
    N64JinglePlay(mp1Song);
    m119.jingleHandle = -1;
}

/* ---- Character & helper utilities ---- */

static float M119_CharPumpOfsZ(s16 chr)
{
    if (CharGuestGet(chr) >= 0) {
        return 45.0f;
    }
    if (chr >= 0 && chr < 8) {
        return m119_charPumpOfsZ[chr];
    }
    return 45.0f;
}

static s32 M119_HasMp1Mot(s16 chr)
{
    const char *path;

    if (chr < 0 || chr >= 8) {
        return FALSE;
    }
    path = CharN64MotFileGet(chr, N64_GAME_MP1);
    if (path != NULL && DVDConvertPathToEntrynum((char *)path) >= 0) {
        return TRUE;
    }
    return FALSE;
}

static void M119_PlayerPlayResultMot(s32 pIdx, s32 motState, s32 paused)
{
    M119Player *pl;
    N64Player *np;

    pl = &m119.players[pIdx];
    if (pl->obj == NULL || pl->obj->data == NULL) {
        return;
    }
    np = (N64Player *)pl->obj->data;
    /* Reset any fallback pumping tilt/dip */
    pl->obj->trans.x = m119_playerSpawn[pIdx].x;
    pl->obj->trans.y = m119_playerSpawn[pIdx].y;
    pl->obj->trans.z = m119_playerSpawn[pIdx].z;
    pl->obj->rot.x = 0.0f;
    pl->obj->rot.y = 0.0f;
    pl->obj->rot.z = 0.0f;

    Hu3DModelAttrReset(np->mdlId, HU3D_MOTATTR_PAUSE);
    CharMotionSpeedSet(np->chr, 1.0f);
    np->state = -1;
    N64PlayerMotionSet(pl->obj, motState);
    if (paused) {
        Hu3DModelAttrSet(np->mdlId, HU3D_MOTATTR_PAUSE);
        CharMotionSpeedSet(np->chr, 0.0f);
    }
}

/* Swap Bowser balloon face/teeth textures (func_800F94E0) */
static void M119_BalloonFaceSet(s32 pIdx, s32 stage)
{
    M119Rig *rig;
    HSFDATA *hsf;

    if (pIdx < 0 || pIdx >= M119_PLAYER_COUNT) {
        return;
    }
    if (stage < 0 || stage >= M119_FACE_STAGES) {
        stage = 0;
    }
    rig = &m119.rigs[pIdx];
    rig->faceStage = (s16)stage;
    if (rig->balloonMdl < 0) {
        return;
    }
    hsf = Hu3DData[rig->balloonMdl].hsf;
    if (hsf != NULL && hsf->bitmap != NULL && hsf->bitmapNum >= 4) {
        if (m119.faceSkinPtr[stage] != NULL) {
            hsf->bitmap[2].data = m119.faceSkinPtr[stage];
        }
        if (m119.faceTeethPtr[stage] != NULL) {
            hsf->bitmap[3].data = m119.faceTeethPtr[stage];
        }
    }
}

/* Set pump gauge ATB bank cleanly (0x800396B0 equivalent) */
static void M119_PumpTexSet(s32 pIdx, s32 bank)
{
    s16 animId;

    animId = m119.rigs[pIdx].seg[0].animId;
    if (animId >= 0) {
        Hu3DAnimBankSet(animId, bank);
    }
}

/* Hide pump, all 5 hose segments, balloon, and balloon shadow (func_800F7D9C) */
static void M119_RigHide(s32 pIdx)
{
    M119Rig *rig;
    s32 k;

    rig = &m119.rigs[pIdx];
    for (k = 0; k < M119_SEG_SLOTS; k++) {
        if (rig->seg[k].mdlId >= 0) {
            N64ModelDispSet(rig->seg[k].mdlId, FALSE);
        }
    }
    if (rig->balloonMdl >= 0) {
        N64ModelDispSet(rig->balloonMdl, FALSE);
    }
    if (rig->shadowMdl >= 0) {
        N64ModelDispSet(rig->shadowMdl, FALSE);
    }
}

/* Switch winning balloon to 1.5x pop-shatter duplicate (func_800FA8A4) */
static void M119_PopBalloonSwap(s32 pIdx)
{
    M119Rig *rig;
    HU3DMODEL *src;
    HSFDATA *dstHsf;
    float motT;

    rig = &m119.rigs[pIdx];
    if (rig->balloonMdl < 0 || rig->popBalloonMdl < 0) {
        return;
    }
    src = &Hu3DData[rig->balloonMdl];
    N64ModelDispSet(rig->balloonMdl, FALSE);

    /* Copy max strained face stage (4) onto pop balloon */
    dstHsf = Hu3DData[rig->popBalloonMdl].hsf;
    if (dstHsf != NULL && dstHsf->bitmap != NULL && dstHsf->bitmapNum >= 4) {
        if (m119.faceSkinPtr[4] != NULL) {
            dstHsf->bitmap[2].data = m119.faceSkinPtr[4];
        }
        if (m119.faceTeethPtr[4] != NULL) {
            dstHsf->bitmap[3].data = m119.faceTeethPtr[4];
        }
    }

    Hu3DModelPosSet(rig->popBalloonMdl, src->pos.x, src->pos.y, src->pos.z);
    Hu3DModelRotSet(rig->popBalloonMdl, src->rot.x, src->rot.y, src->rot.z);
    Hu3DModelScaleSet(rig->popBalloonMdl, 1.5f, 1.5f, 1.5f);
    Hu3DModelTPLvlSet(rig->popBalloonMdl, 1.0f);
    motT = Hu3DMotionTimeGet(rig->balloonMdl);
    Hu3DMotionTimeSet(rig->popBalloonMdl, motT);
    N64ModelDispSet(rig->popBalloonMdl, TRUE);
}

/* ---- Math & Kinematics (exact 1-to-1 from disasm.txt) ---- */

/* Figure-8 floating sway vector (func_800FA9C4) */
static void M119_FloatSwayCalc(float phaseDeg, Vec *out)
{
    float doubleDeg;

    doubleDeg = phaseDeg + phaseDeg;
    if (doubleDeg >= 360.0f) {
        doubleDeg -= 360.0f;
    }
    out->x = sindf(phaseDeg) * 160.0f;
    out->y = sindf(doubleDeg) * 50.0f;
    out->z = cosdf(phaseDeg) * 160.0f;
}

/* 5-segment curved hose solver from pump nozzle to balloon target (func_800F9368) */
static void M119_HoseCurveCalc(float segLen, Vec target, s32 count, float liftWeight, Vec *pts)
{
    float dy;
    float dx;
    float dyScaled;
    float dxSq;
    float lenSq;
    float vy;
    float dist;
    s32 k;

    dy = (target.y - pts[0].y) / (float)count;
    dx = (pts[0].x - target.x) / (float)count;
    if (count <= 1) {
        return;
    }
    dyScaled = dy * liftWeight;
    dxSq = dx * dx;
    lenSq = segLen * segLen;
    for (k = 1; k < count; k++) {
        vy = dyScaled * (float)k;
        dist = HuSqrtf(dxSq + vy * vy + lenSq);
        if (dist < 0.001f) {
            dist = 1.0f;
        }
        pts[k].x = pts[k - 1].x + (dx / dist) * segLen;
        pts[k].y = pts[k - 1].y + (vy / dist) * segLen;
        pts[k].z = pts[k - 1].z - (segLen / dist) * segLen;
    }
}

/* Update hose segment positions, balloon world position, and balloon shadow (func_800F8D6C) */
static void M119_HoseAndBalloonUpdate(s32 pIdx, float liftWeight)
{
    M119Rig *rig;
    M119Seg *bal;
    Vec sway;
    Vec target;
    Vec hosePts[6];
    s32 k;

    rig = &m119.rigs[pIdx];
    bal = &rig->seg[6];
    sway.x = 0.0f;
    sway.y = 0.0f;
    sway.z = 0.0f;

    if (m119.phase == M119_PHASE_END && !m119.timeUpFlag) {
        /* Keep hose/balloon anchored to final position during burst */
        hosePts[0] = rig->seg[1].pos;
        target = bal->pos;
        M119_HoseCurveCalc(55.0f, target, 6, liftWeight, hosePts);
    } else {
        if (bal->air >= 5.0f) {
            bal->floatPhase += bal->floatSpeed;
            if (bal->floatPhase >= 360.0f) {
                bal->floatPhase -= 360.0f;
            }
            if (bal->floatPhase < 0.0f) {
                bal->floatPhase += 360.0f;
            }
            M119_FloatSwayCalc(bal->floatPhase, &sway);
        }
        hosePts[0] = rig->seg[1].pos;
        target.x = bal->pos.x + sway.x;
        target.y = bal->pos.y - sway.y;
        target.z = bal->pos.z + sway.z;
        M119_HoseCurveCalc(55.0f, target, 6, liftWeight, hosePts);
    }

    /* Position hose segments 2..5 along the solved curve (seg[1] stays at hosePts[0]) */
    for (k = 2; k < 6; k++) {
        if (rig->seg[k].mdlId >= 0) {
            Hu3DModelPosSet(rig->seg[k].mdlId, hosePts[k - 1].x, hosePts[k - 1].y, hosePts[k - 1].z);
        }
        rig->seg[k].pos = hosePts[k];
    }

    /* Position Bowser balloon and its shadow at the end of the hose (+50 Z) */
    rig->balloonWorldPos.x = hosePts[5].x;
    rig->balloonWorldPos.y = hosePts[5].y;
    rig->balloonWorldPos.z = hosePts[5].z + 50.0f;
    if (rig->balloonMdl >= 0) {
        Hu3DModelPosSet(rig->balloonMdl,
            rig->balloonWorldPos.x,
            rig->balloonWorldPos.y,
            rig->balloonWorldPos.z);
    }
    if (rig->shadowMdl >= 0) {
        Hu3DModelPosSet(rig->shadowMdl,
            rig->balloonWorldPos.x,
            1.0f,
            rig->balloonWorldPos.z);
    }
}

/* ---- CPU AI (exact 1-to-1 from func_800FAA6C) ---- */

static void M119_CpuInputUpdate(M119Player *pl, u16 *outBtn)
{
    *outBtn = 0;

    if (pl->aiTargetHold == 0) {
        pl->aiTargetHold = (u16)(pl->aiMinHold + (rand8() % pl->aiHoldRand));
    }
    if (pl->aiFlags & 0x0004) {
        if (pl->aiPauseTimer == 0) {
            pl->aiFlags &= (u16)(~0x0004);
        } else {
            pl->aiPauseTimer--;
        }
        return;
    }
    if (pl->aiHoldCount < pl->aiTargetHold && !(pl->aiFlags & 0x0001)) {
        *outBtn |= Z_TRIG;
        pl->aiFlags |= 0x0002;
        pl->aiHoldCount++;
        return;
    }
    if (pl->aiHoldCount == pl->aiTargetHold && (pl->aiFlags & 0x0002)) {
        pl->aiFlags = (u16)((pl->aiFlags & ~0x0002) | 0x0001);
        if (pl->aiPauseMax >= 2) {
            pl->aiPauseTimer = (u16)(rand8() % pl->aiPauseMax);
            pl->aiFlags |= 0x0004;
        }
        return;
    }
    if (pl->aiHoldCount == 0 && (pl->aiFlags & 0x0001)) {
        pl->aiFlags &= (u16)(~0x0001);
        pl->aiTargetHold = (u16)(pl->aiMinHold + (rand8() % pl->aiHoldRand));
        if (pl->aiPauseMax >= 2) {
            pl->aiPauseTimer = (u16)(rand8() % pl->aiPauseMax);
            pl->aiFlags |= 0x0004;
        }
        return;
    }
    if (pl->aiHoldCount != 0 && (pl->aiFlags & 0x0001)) {
        *outBtn |= A_BUTTON;
        pl->aiHoldCount--;
    }
}

/* ---- Object Update Callbacks ---- */

/* Stage sky texture scroll (func_800F6D14) */
static void M119_StageUpdate(N64Obj *obj)
{
    (void)obj;
    if (m119.skyScrollId >= 0) {
        m119.skyScrollU -= 0.0015625f; /* 0.1 texels on 64px sora1_DEF */
        if (m119.skyScrollU < -1.0f) {
            m119.skyScrollU += 1.0f;
        }
        Hu3DTexScrollPosSet(m119.skyScrollId, m119.skyScrollU, 0.0f, 0.0f);
    }
}

/* Per-player A + Z/B pump input handler (func_800F7F94) */
static void M119_PlayerUpdate(N64Obj *obj)
{
    s32 pIdx;
    M119Player *pl;
    M119Rig *rig;
    M119Seg *pump;
    M119Seg *seg1;
    N64Player *np;
    u16 btn;
    s32 pitchRand;
    s32 texIdx;
    float airVol;

    pIdx = obj->work[0];
    pl = &m119.players[pIdx];
    rig = &m119.rigs[pIdx];
    pump = &rig->seg[0];
    seg1 = &rig->seg[1];
    np = (N64Player *)obj->data;

    if (GwPlayer[pIdx].stat & PLAYER_IS_CPU) {
        M119_CpuInputUpdate(pl, &btn);
    } else {
        btn = N64PadBtn[pl->padIdx];
    }

    if (m119.phase == M119_PHASE_PLAY) {
        /* Pull pump handle UP with Z or B (0x6000 = B_BUTTON | Z_TRIG) */
        if (btn & (Z_TRIG | B_BUTTON)) {
            pl->hasActed = 1;
            if (!(pump->flags & 0x0001)) {
                if (!(pump->flags & 0x0002)) {
                    pump->flags |= 0x0002;
                    if (pump->charge < 5.0f) {
                        pitchRand = ((s32)rand8() * 4 + (s32)rand8()) % 1001 - 600;
                        pl->seHandle = M119_PlaySE(M119_SE_PUMP_UP, 5, m119_playerPan[pIdx], (s16)pitchRand);
                    }
                }
                if (pump->charge < 5.0f) {
                    pump->charge += 1.0f;
                    pl->motTime -= pl->motMax / 5.0f;
                    pump->motTime -= pump->motMax / 5.0f;
                    texIdx = (s32)(pump->charge / 1.6666666f);
                    if (texIdx < 0) {
                        texIdx = 0;
                    } else if (texIdx > 3) {
                        texIdx = 3;
                    }
                    M119_PumpTexSet(pIdx, m119_pumpTexBank[texIdx]);
                    if (pl->motTime < 0.0f) {
                        pl->motTime = 0.0f;
                    }
                    if (pump->motTime < 0.0f) {
                        pump->motTime = 0.0f;
                    }
                    if (!pl->hasMp1Mot && pl->curFallbackMot != M119_MOT_PULL) {
                        pl->curFallbackMot = M119_MOT_PULL;
                        N64PlayerMotionSet(obj, M119_MOT_PULL);
                    }
                }
            }
        }

        /* Blink "PRESS A!" icon on pump gauge when handle is fully up */
        if (pump->charge >= 5.0f && pl->hasActed == 1) {
            pl->blinkToggle ^= 1;
            M119_PumpTexSet(pIdx, pl->blinkToggle ? m119_pumpTexBank[3] : m119_pumpTexBank[8]);
        }

        /* Push pump handle DOWN with A (0x8000 = A_BUTTON) */
        if (btn & A_BUTTON) {
            pl->hasActed = 1;
            if (!(pump->flags & 0x0002)) {
                if (!(pump->flags & 0x0001)) {
                    if (pump->charge != 0.0f) {
                        pitchRand = ((s32)rand8() * 4 + (s32)rand8()) % 1001 - 600;
                        pl->seHandle = M119_PlaySE(M119_SE_PUMP_DOWN, 6, m119_playerPan[pIdx], (s16)pitchRand);
                        pl->blinkToggle = 0;
                    }
                }
                pump->flags |= 0x0001;
                if (pump->charge > 0.0f) {
                    pump->pushFrames += 1.0f;
                    if (pump->pushFrames > 5.0f) {
                        pump->pushFrames = 5.0f;
                    }
                    /* Exact MP1 superlinear air-volume curve (lines 2088-2108):
                     * full 5-frame push = 2.6924 air, 1-frame tap = 0.1287 air */
                    airVol = (HuSqrtf(pump->pushFrames * pump->pushFrames + 25.0f) * 0.2f - 1.0f) * 6.5f;
                    seg1->air = airVol;

                    pump->charge -= 1.0f;
                    if (pump->charge < 0.0f) {
                        pump->charge = 0.0f;
                    }
                    pl->motTime += pl->motMax / 5.0f;
                    pump->motTime += pump->motMax / 5.0f;

                    texIdx = 7 - (s32)((pump->charge * 1.25f) / 1.6666666f);
                    if (texIdx < 4) {
                        texIdx = 4;
                    } else if (texIdx > 7) {
                        texIdx = 7;
                    }
                    M119_PumpTexSet(pIdx, m119_pumpTexBank[texIdx]);

                    if (pl->motTime > pl->motMax) {
                        pl->motTime = pl->motMax;
                    }
                    if (pump->motTime > pump->motMax) {
                        pump->motTime = pump->motMax;
                    }
                    if (!pl->hasMp1Mot && pl->curFallbackMot != M119_MOT_PUSH) {
                        pl->curFallbackMot = M119_MOT_PUSH;
                        N64PlayerMotionSet(obj, M119_MOT_PUSH);
                    }
                    if (pump->charge == 0.0f) {
                        seg1->flags |= 0x000C;
                        seg1->flowRate = seg1->air / 3.0f;
                        pl->motTime = pl->motMax;
                        pump->motTime = pump->motMax;
                        pump->pushFrames = 0.0f;
                    }
                }
            }
        }

        /* Release Z/B flag when button released */
        if ((pump->flags & 0x0002) && !(btn & (Z_TRIG | B_BUTTON))) {
            pump->flags &= (u16)(~0x0002);
        }

        /* Release A flag -> send partial air pulse into hose */
        if ((pump->flags & 0x0001) && !(btn & A_BUTTON)) {
            pump->flags &= (u16)(~0x0001);
            seg1->flags |= 0x000C;
            seg1->flowRate = seg1->air / 3.0f;
            pump->pushFrames = 0.0f;
        }
    } else if (m119.phase == M119_PHASE_END) {
        /* Flush any remaining air in seg[1] into the hose */
        if (seg1->air != 0.0f) {
            seg1->flags |= 0x000C;
            seg1->flowRate = seg1->air / 3.0f;
        }
    }

    /* Apply synchronized player & pump animations during active gameplay */
    if (m119.phase == M119_PHASE_PLAY) {
        if (pl->hasMp1Mot && np != NULL) {
            CharMotionTimeSet(np->chr, pl->motTime);
        } else {
            /* Graceful pumping posture for guests/customs without mp1mot archive */
            float downFrac;
            downFrac = (5.0f - pump->charge) * 0.2f; /* 0 = up, 1 = down */
            obj->trans.y = m119_playerSpawn[pIdx].y - downFrac * 8.0f;
            obj->rot.x = downFrac * 18.0f;
        }
        if (pump->mdlId >= 0) {
            Hu3DMotionTimeSet(pump->mdlId, pump->motTime);
        }
    }
}

/* Per-player hose air propagation, balloon inflation, wobble & burst (func_800F8670) */
static void M119_RigUpdate(N64Obj *obj)
{
    s32 pIdx;
    M119Rig *rig;
    M119Seg *seg;
    M119Seg *nextSeg;
    M119Seg *bal;
    s32 k;
    float s;
    float transfer;
    float baseY;
    float baseZ;
    float rotX;
    float rotZ;
    float motT;
    float maxT;

    pIdx = obj->work[0];
    rig = &m119.rigs[pIdx];
    bal = &rig->seg[6];

    /* 1. Scale each hose segment 1..5 to show the air bulge passing through */
    for (k = 1; k <= M119_HOSE_SEG_COUNT; k++) {
        seg = &rig->seg[k];
        s = 1.0f + seg->air / 5.0f;
        if (seg->mdlId >= 0) {
            Hu3DModelScaleSet(seg->mdlId, s, s, s);
        }
    }

    /* 2. Propagate air pulses along segments 1 -> 2 -> 3 -> 4 -> 5 -> balloon(6) */
    for (k = 1; k <= M119_HOSE_SEG_COUNT; k++) {
        seg = &rig->seg[k];
        nextSeg = &rig->seg[k + 1];
        if (!(seg->flags & 0x0004) || seg->air <= 0.0f) {
            continue;
        }
        transfer = seg->flowRate;
        if (seg->air - transfer < 0.0f) {
            transfer = seg->air;
        }
        if (seg->flags & 0x0008) {
            if (k == M119_HOSE_SEG_COUNT) {
                /* Air gulp just entered Bowser balloon: trigger wobble + strain flash */
                rig->wobbleAmp = seg->air * 3.0f * 0.6f;
                rig->wobbleOfs = 0.0f;
                rig->wobbleTimer = 5;
                rig->wobbleVel = rig->wobbleAmp / 1.25f;
                bal->flags |= 0x0010;
                if (rig->flashTimer < 0) {
                    rig->flashIdx = -1;
                    rig->flashTimer = 1;
                }
            }
            seg->flags &= (u16)(~0x0008);
        }
        nextSeg->air += transfer;
        seg->air -= transfer;
        if (seg->air <= 0.0f) {
            seg->air = 0.0f;
            nextSeg->flags |= 0x000C;
            nextSeg->flowRate = nextSeg->air / 3.0f;
            seg->flags &= (u16)(~0x0004);
            seg->flowRate = 0.0f;
        }
    }

    /* Stop updating balloon once burst win sequence is running */
    if (m119.phase == M119_PHASE_END && !m119.timeUpFlag) {
        return;
    }

    if (bal->flags & 0x0010) {
        bal->flags = (u16)((bal->flags | 0x0020) & ~0x0010);
    }

    /* 3. Dynamic camera zoom-out milestones at inflation >= 33 and >= 66 */
    if (m119.zoomStage == 0 && bal->air >= 33.0f) {
        m119.targetZoom += 217.5f;
        m119.zoomStage = 1;
    } else if (m119.zoomStage == 1 && bal->air >= 66.0f) {
        m119.targetZoom += 217.5f;
        m119.zoomStage = 2;
    }
    if (CZoom < m119.targetZoom) {
        CZoom += 5.0f;
        if (CZoom > m119.targetZoom) {
            CZoom = m119.targetZoom;
        }
    }

    /* 4. Bowser balloon straining red face flash when inflation >= 80 */
    if (bal->air >= 80.0f && rig->flashTimer >= 0) {
        rig->flashTimer--;
        if (rig->flashTimer == 0) {
            rig->flashIdx++;
            if (rig->flashIdx >= 0 && rig->flashIdx < 8) {
                M119_BalloonFaceSet(pIdx, m119_faceFlashStage[rig->flashIdx]);
                rig->flashTimer = m119_faceFlashDur[rig->flashIdx];
            } else {
                rig->flashTimer = -1;
            }
        }
    }

    /* 5. Scrub balloon inflation HSF animation (0..100 N64 -> 0..200 MP4 frames) */
    if (rig->balloonMdl >= 0) {
        maxT = Hu3DMotionMaxTimeGet(rig->balloonMdl);
        motT = bal->air * 2.0f;
        if (motT > maxT) {
            motT = maxT;
        }
        Hu3DMotionTimeSet(rig->balloonMdl, motT);
    }

    /* 6. Balloon floating height/depth arc + wobble rotation */
    rig->balloonBasePrev = bal->pos;
    baseY = sindf(bal->air) * 300.0f;
    baseZ = 850.0f - cosdf(bal->air) * 400.0f;

    if (bal->air >= 5.0f) {
        if (bal->flags & 0x0020) {
            bal->swayPhase += (float)rig->wobbleTimer * bal->swaySpeed;
            if (bal->swayPhase >= 360.0f) {
                bal->swayPhase -= 360.0f;
            }
            rotZ = sindf(bal->swayPhase) * 10.0f;
            rotX = cosdf(bal->swayPhase) * 10.0f;
            rig->wobbleOfs += rig->wobbleVel;
            if ((rig->wobbleOfs < 0.0f ? -rig->wobbleOfs : rig->wobbleOfs) >= rig->wobbleAmp) {
                rig->wobbleVel = -rig->wobbleVel;
            }
            rig->wobbleTimer--;
            if (rig->wobbleTimer == 0) {
                bal->flags &= (u16)(~0x0020);
            }
            rotZ += rig->wobbleOfs;
        } else {
            bal->swayPhase += bal->swaySpeed;
            if (bal->swayPhase >= 360.0f) {
                bal->swayPhase -= 360.0f;
            }
            rotZ = sindf(bal->swayPhase) * 10.0f;
            rotX = cosdf(bal->swayPhase) * 10.0f;
        }
        if (rig->balloonMdl >= 0) {
            Hu3DModelRotSet(rig->balloonMdl, rotX, 0.0f, rotZ);
        }
    }

    /* 7. Check burst threshold (inflation >= 100.0f) */
    if (m119.phase == M119_PHASE_PLAY && bal->air >= 100.0f) {
        m119.burstMask |= (u16)rig->eventBit;
        bal->flags &= (u16)(~0x0004);
    }

    bal->pos.y = baseY;
    bal->pos.z = baseZ;
    M119_HoseAndBalloonUpdate(pIdx, baseY / 90.0f);
}

/* Intro sequence object (func_800F9520) */
static void M119_IntroUpdate(N64Obj *obj)
{
    switch (m119.introState) {
    case 0:
        if (WipeStatGet() == 0) {
            m119.introState = 1;
            M119_StartBGM();
        }
        break;
    case 1:
        m119.introState = 2;
        GMesCreate(N64_GMES_MG_START);
        break;
    case 2:
        if (GMesStatGet() == 0) {
            m119.phase = M119_PHASE_PLAY;
            m119.introObj = NULL;
            omDelObj(obj);
            GMesCreate(N64_GMES_TIMER, (s32)m119.timerSec);
        }
        break;
    }
}

/* End / Pop / Winner Zoom-In / Result sequence (func_800F95F8, states 0..17) */
static void M119_EndSeqUpdate(N64Obj *obj)
{
    M119Rig *winRig;
    Vec worldPos;
    Vec scrPos;
    float baseX;
    float baseY;
    float deg;
    float sx;
    float sy;
    float popAlpha;
    float shrinkInfl;
    float arcVal;
    s32 i;
    s32 bank;
    s16 spr;

    switch (m119.endState) {
    case 0:
        /* 10-tick dramatic beat before balloon pops */
        if (m119.popDelay > 0) {
            m119.popDelay--;
        }
        if (m119.popDelay == 0) {
            m119.endState = 1;
        }
        break;

    case 1:
        /* Swap to 1.5x pop balloon, spawn 9 radial smoke puffs, play explosion SE */
        M119_PopBalloonSwap(m119.winner);
        winRig = &m119.rigs[m119.winner];
        winRig->popVel = 0.2f;
        winRig->popScale = 1.0f;
        winRig->popTime = 0.0f;

        worldPos = winRig->balloonWorldPos;
        Hu3D3Dto2D(&worldPos, HU3D_CAM0, &scrPos);
        baseX = scrPos.x / 1.8f;
        baseY = scrPos.y / 2.0f;

        for (i = 0; i < M119_BOOM_SPR_COUNT; i++) {
            M119BoomSpr *bs;
            bs = &m119.boomSpr[i];
            bs->frame = 1.0f;
            bs->angleDeg = m119_boomInit[i].angleDeg;
            bs->speed = m119_boomInit[i].speed;
            bs->scaleX = m119_boomInit[i].scaleX;
            bs->scaleY = m119_boomInit[i].scaleY;
            bs->dScaleX = m119_boomInit[i].dScaleX;
            bs->dScaleY = m119_boomInit[i].dScaleY;
            bs->duration = m119_boomInit[i].duration;
            bs->alpha = m119_boomInit[i].alpha;
            bs->hideDone = 0;

            bs->x = baseX;
            bs->y = baseY;
            if (i > 0) {
                bs->x += cosdf(bs->angleDeg) * 16.0f;
                bs->y += sindf(bs->angleDeg) * 16.0f;
            }
            bs->vx = cosdf(bs->angleDeg) * bs->speed;
            bs->vy = sindf(bs->angleDeg) * bs->speed;

            if (m119.boomAnim != NULL) {
                bs->sprGrp = HuSprGrpCreate(1);
                spr = HuSprCreate(m119.boomAnim, 10, 0);
                HuSprGrpMemberSet(bs->sprGrp, 0, spr);
                HuSprSpeedSet(bs->sprGrp, 0, 0.0f);
                HuSprColorSet(bs->sprGrp, 0, 0xF5, 0xF5, 0xFF);
                HuSprAttrSet(bs->sprGrp, 0, HUSPR_ATTR_LINEAR);
                HuSprGrpDrawNoSet(bs->sprGrp, 0);
            } else {
                bs->sprGrp = HUSPR_GRP_NONE;
            }
        }

        M119_PlaySE(M119_SE_BALLOON_POP, 3, 64, -300);
        for (i = 0; i < M119_PLAYER_COUNT; i++) {
            if (i == m119.winner) {
                omVibrate(i, 10, 0, 10);
            } else {
                omVibrate(i, 2, 2, 20);
            }
        }
        M119_FadeOutBGM(40);
        m119.endState = 2;
        break;

    case 2:
        /* Animate 9 smoke puffs + expanding/fading pop balloon */
        winRig = &m119.rigs[m119.winner];

        for (i = 0; i < M119_BOOM_SPR_COUNT; i++) {
            M119BoomSpr *bs;
            bs = &m119.boomSpr[i];
            if (bs->sprGrp != HUSPR_GRP_NONE) {
                bank = (s32)bs->frame;
                if (bank < 0) {
                    bank = 0;
                } else if (bank > 11) {
                    bank = 11;
                }
                HuSprBankSet(bs->sprGrp, 0, (s16)bank);
                sx = (float)(s16)bs->scaleX;
                sy = (float)(s16)bs->scaleY;
                if (sx < 1.0f) {
                    sx = 1.0f;
                }
                if (sy < 1.0f) {
                    sy = 1.0f;
                }
                HuSprScaleSet(bs->sprGrp, 0, sx * 1.8f, sy * 2.0f);
                HuSprPosSet(bs->sprGrp, 0, (float)(s16)bs->x * 1.8f, (float)(s16)bs->y * 2.0f);
                HuSprTPLvlSet(bs->sprGrp, 0, (float)bs->alpha / 255.0f);
            }

            if (bs->frame <= 7.0f) {
                bs->scaleX += bs->dScaleX;
                bs->scaleY += bs->dScaleY;
            } else if (i == 0 && !bs->hideDone) {
                /* Hide all pumps/hoses/balloons behind the smoke cloud and set win/lose poses */
                s32 p;
                for (p = 0; p < M119_PLAYER_COUNT; p++) {
                    M119_RigHide(p);
                }
                m119.endHideFlag = 1;
                for (p = 0; p < M119_PLAYER_COUNT; p++) {
                    if (p == m119.winner) {
                        /* Winner pauses until FINISH banner clears (endState 9) */
                        M119_PlayerPlayResultMot(p, M119_MOT_WIN, TRUE);
                    } else {
                        M119_PlayerPlayResultMot(p, M119_MOT_LOSE, FALSE);
                    }
                }
                bs->hideDone = 1;
            }

            bs->x += bs->vx;
            bs->y += bs->vy;
            bs->frame += 11.0f / bs->duration;
            if (bs->frame >= 11.0f) {
                bs->frame = 11.0f;
                bs->alpha = (s16)(bs->alpha - 4);
                if (bs->alpha < 0) {
                    bs->alpha = 0;
                }
            }
        }

        if (winRig->popTime <= 1.0f) {
            winRig->popTime += 0.1f;
            winRig->popVel -= 0.002f;
            winRig->popScale += winRig->popVel;
            if (winRig->popBalloonMdl >= 0) {
                float sc;
                sc = 1.5f * winRig->popScale;
                popAlpha = 1.0f - winRig->popTime;
                if (popAlpha < 0.0f) {
                    popAlpha = 0.0f;
                }
                Hu3DModelScaleSet(winRig->popBalloonMdl, sc, sc, sc);
                Hu3DModelTPLvlSet(winRig->popBalloonMdl, popAlpha);
                deg = winRig->popTime * 240.0f;
                Hu3DModelRotSet(winRig->popBalloonMdl, sindf(deg) * 12.0f, 0.0f, cosdf(deg) * 12.0f);
            }
            if (!m119.endHideFlag) {
                shrinkInfl = winRig->seg[6].air - winRig->popTime * 150.0f;
                if (shrinkInfl < 0.0f) {
                    shrinkInfl = 0.0f;
                }
                M119_HoseAndBalloonUpdate(m119.winner, (sindf(shrinkInfl) * 300.0f) / 90.0f);
            }
        } else {
            m119.endState = 4;
        }
        break;

    case 4:
        /* Cleanup pop balloon + smoke sprites, then jump to camera setup (state 3) */
        if (m119.popCleanupWait == 1) {
            winRig = &m119.rigs[m119.winner];
            if (winRig->popBalloonMdl >= 0) {
                N64ModelDispSet(winRig->popBalloonMdl, FALSE);
            }
            for (i = 0; i < M119_BOOM_SPR_COUNT; i++) {
                if (m119.boomSpr[i].sprGrp != HUSPR_GRP_NONE) {
                    HuSprGrpKill(m119.boomSpr[i].sprGrp);
                    m119.boomSpr[i].sprGrp = HUSPR_GRP_NONE;
                }
            }
        }
        if (m119.popCleanupWait > 0) {
            m119.popCleanupWait--;
        }
        if (m119.popCleanupWait == 0) {
            m119.endState = 3;
        }
        break;

    case 3:
        /* Set up 15-frame winner zoom-in camera pan (lines 3859-3934) */
        winRig = &m119.rigs[m119.winner];
        m119.camStartRotX = CRot.x;
        m119.camDeltaRotX = 359.0f - CRot.x;
        m119.camArcAngle = 90.0f;

        m119.camTargetCenter.x = winRig->seg[0].pos.x;
        m119.camStepCenter.x = (m119.camTargetCenter.x - Center.x) / 15.0f;

        m119.camTargetCenter.y = winRig->seg[0].pos.y + 50.0f;
        m119.camStepCenter.y = (m119.camTargetCenter.y - Center.y) / 15.0f;

        m119.camTargetCenter.z = winRig->seg[0].pos.z - 2302.5f;
        m119.camStepCenter.z = (m119.camTargetCenter.z - Center.z) / 15.0f;

        m119.endState = 5;
        break;

    case 5:
        /* Smooth circular-arc pitch + linear Center pan onto the winner */
        arcVal = 8100.0f - m119.camArcAngle * m119.camArcAngle;
        if (arcVal < 0.0f) {
            arcVal = 0.0f;
        }
        CRot.x = m119.camStartRotX + m119.camDeltaRotX * (HuSqrtf(arcVal) * 0.011111111f);
        if (m119.camArcAngle > 0.0f) {
            m119.camArcAngle -= 6.0f;
            if (m119.camArcAngle < 0.0f) {
                m119.camArcAngle = 0.0f;
            }
        } else {
            m119.camArcAngle = 0.0f;
            CRot.x = 359.0f;
        }

        if (Center.x != m119.camTargetCenter.x) {
            Center.x += m119.camStepCenter.x;
            if ((m119.camStepCenter.x < 0.0f && Center.x < m119.camTargetCenter.x)
                || (m119.camStepCenter.x >= 0.0f && Center.x > m119.camTargetCenter.x)) {
                Center.x = m119.camTargetCenter.x;
            }
        }
        if (Center.y != m119.camTargetCenter.y) {
            Center.y += m119.camStepCenter.y;
            if ((m119.camStepCenter.y < 0.0f && Center.y < m119.camTargetCenter.y)
                || (m119.camStepCenter.y >= 0.0f && Center.y > m119.camTargetCenter.y)) {
                Center.y = m119.camTargetCenter.y;
            }
        }
        if (Center.z != m119.camTargetCenter.z) {
            Center.z += m119.camStepCenter.z;
            if ((m119.camStepCenter.z < 0.0f && Center.z < m119.camTargetCenter.z)
                || (m119.camStepCenter.z >= 0.0f && Center.z > m119.camTargetCenter.z)) {
                Center.z = m119.camTargetCenter.z;
            }
        }

        if (Center.x == m119.camTargetCenter.x
            && Center.z == m119.camTargetCenter.z
            && m119.camArcAngle == 0.0f) {
            CRot.x = 359.0f;
            m119.bounceCount = 5;
            m119.bounceMinZ = Center.z - 52.5f;
            m119.bounceMaxZ = Center.z + 200.0f;
            m119.bounceSettleZ = Center.z + 75.0f;
            m119.bounceVelZ = (m119.bounceMaxZ - m119.bounceMinZ) * 0.5f;
            m119.endState = 7;
        }
        break;

    case 7:
        /* Camera Z spring bounce (5 oscillations settling at +75.0) */
        if (m119.bounceVelZ < 0.0f) {
            Center.z += m119.bounceVelZ;
            if (Center.z <= m119.bounceMinZ) {
                Center.z = m119.bounceMinZ;
                m119.bounceVelZ = -m119.bounceVelZ;
                if (m119.bounceCount > 0) {
                    m119.bounceCount--;
                }
            }
            if (m119.bounceCount == 0 && Center.z <= m119.bounceSettleZ) {
                Center.z = m119.bounceSettleZ;
                m119.endState = 8;
            }
        } else {
            Center.z += m119.bounceVelZ;
            if (Center.z >= m119.bounceMaxZ) {
                Center.z = m119.bounceMaxZ;
                m119.bounceVelZ = -m119.bounceVelZ;
                if (m119.bounceCount > 0) {
                    m119.bounceCount--;
                }
            }
            if (m119.bounceCount == 0 && Center.z >= m119.bounceSettleZ) {
                Center.z = m119.bounceSettleZ;
                m119.endState = 8;
            }
        }
        break;

    case 8:
        /* FINISH! banner + kill timer */
        GMesCreate(N64_GMES_MG_FINISH);
        N64GMesTimerKill();
        if (m119.isBowserSpace) {
            m119.endState = 17;
        } else {
            m119.endState = 9;
        }
        break;

    case 9:
        /* Wait for FINISH banner to settle, unpause winner cheer, play win fanfare */
        if ((GMesStatGet() & 2) || GMesStatGet() == 0) {
            M119_PlayerPlayResultMot(m119.winner, M119_MOT_WIN, FALSE);
            M119_PlayJingle(M119_MUS_WIN, 1);
            m119.endWaitTimer = 36;
            m119.endState = 10;
        }
        break;

    case 10:
        if (m119.endWaitTimer > 0) {
            m119.endWaitTimer--;
        }
        if (m119.endWaitTimer == 0) {
            if (m119.winner >= 0 && m119.winner < M119_PLAYER_COUNT) {
                GMesCreate(N64_GMES_MG_WINNER, (s32)GwPlayer[m119.winner].chr);
                N64PlayerVoice(m119.winner, 0x44B);
            } else {
                GMesCreate(N64_GMES_MG_DRAW);
            }
            m119.endWaitTimer = 72;
            m119.endState = 14;
        }
        break;

    case 11:
        /* Time Up (30s expired with no burst) */
        GMesCreate(N64_GMES_MG_FINISH);
        N64GMesTimerKill();
        if (m119.isBowserSpace) {
            m119.endState = 17;
        } else {
            m119.endState = 12;
        }
        break;

    case 12:
        if ((GMesStatGet() & 2) || GMesStatGet() == 0) {
            for (i = 0; i < M119_PLAYER_COUNT; i++) {
                M119_PlayerPlayResultMot(i, M119_MOT_DRAW, FALSE);
            }
            M119_PlayJingle(M119_MUS_DRAW, 4);
            m119.endWaitTimer = 18;
            m119.endState = 13;
        }
        break;

    case 13:
        if (m119.endWaitTimer > 0) {
            m119.endWaitTimer--;
        }
        if (m119.endWaitTimer == 0) {
            GMesCreate(N64_GMES_MG_DRAW);
            m119.endWaitTimer = 77;
            m119.endState = 14;
        }
        break;

    case 14:
        if (m119.endWaitTimer > 0) {
            m119.endWaitTimer--;
        }
        if (m119.endWaitTimer == 0) {
            m119.endState = 15;
        }
        break;

    case 15:
        WipeCreateOut(0, 20);
        m119.endState = 16;
        break;

    case 16:
        if (WipeStatGet() == 0) {
            M119_FadeOutBGM(40);
            m119.endObj = NULL;
            omDelObj(obj);
            omOvlReturnEx(1);
        }
        break;

    case 17:
        /* Bowser space: wait until FINISH banner clears, then fade out to board */
        if (GMesStatGet() == 0) {
            m119.endState = 15;
        }
        break;

    default:
        break;
    }
}

/* Main game coordinator (func_800F7298) */
static void M119_MainUpdate(N64Obj *obj)
{
    s32 i;
    s32 burstList[M119_PLAYER_COUNT];
    s32 burstCount;

    (void)obj;
    N64GMesTimerSet((s32)m119.timerSec);

    switch (m119.phase) {
    case M119_PHASE_INTRO:
        if (m119.introObj == NULL) {
            m119.introObj = omAddObj(1, 0, 0, -1, M119_IntroUpdate);
        }
        break;

    case M119_PHASE_PLAY:
        /* 30 Hz countdown timer */
        if (m119.timerTick > 0) {
            m119.timerTick--;
        }
        if (m119.timerTick == 0) {
            if (m119.timerSec > 0) {
                m119.timerSec--;
            }
            m119.timerTick = 30;
        }

        /* Check if any balloon reached 100% this tick */
        if (m119.burstMask != 0) {
            m119.phase = M119_PHASE_END;
            m119.endState = 0;
            burstCount = 0;
            for (i = 0; i < M119_PLAYER_COUNT; i++) {
                if (m119.burstMask & (1 << i)) {
                    burstList[burstCount++] = i;
                }
            }
            if (burstCount == 1) {
                m119.winner = (s16)burstList[0];
            } else {
                m119.winner = (s16)burstList[rand8() % (u8)burstCount];
            }

            /* Apply dual-mode rewards/penalties */
            if (m119.isBowserSpace) {
                for (i = 0; i < M119_PLAYER_COUNT; i++) {
                    if (i == m119.winner) {
                        Mp1CoinDeltaSet(i, 0);
                    } else {
                        Mp1CoinDeltaSet(i, M119_BOWSER_PENALTY);
                    }
                }
            } else {
                Mp1CoinDeltaSet(m119.winner, M119_WIN_COINS);
            }

            /* Lock winner's balloon to max strained face (stage 4) */
            M119_BalloonFaceSet(m119.winner, 4);

            /* Stop pump gauge blinking */
            for (i = 0; i < M119_PLAYER_COUNT; i++) {
                if (m119.rigs[i].seg[0].charge >= 5.0f) {
                    M119_PumpTexSet(i, m119_pumpTexBank[3]);
                }
            }
        } else if (m119.timerSec == 0) {
            /* Time Up: Draw */
            m119.phase = M119_PHASE_END;
            m119.endState = 11;
            m119.timeUpFlag = 1;
            m119.winner = -1;
            if (m119.isBowserSpace) {
                /* Everyone loses coins to Bowser on a tie */
                for (i = 0; i < M119_PLAYER_COUNT; i++) {
                    Mp1CoinDeltaSet(i, M119_BOWSER_PENALTY);
                }
            }
            M119_FadeOutBGM(40);
            N64GMesTimerKill();
            for (i = 0; i < M119_PLAYER_COUNT; i++) {
                if (m119.rigs[i].seg[0].charge >= 5.0f) {
                    M119_PumpTexSet(i, m119_pumpTexBank[3]);
                }
            }
        }
        break;

    case M119_PHASE_END:
        if (m119.endObj == NULL) {
            m119.endObj = omAddObj(1, 0, 0, -1, M119_EndSeqUpdate);
        }
        break;

    default:
        break;
    }
}

/* Pause-menu quit handler (func_800F7160) */
static void M119_ExitWatch(N64Obj *obj)
{
    if (!m119.exiting && N64ExitRequested()) {
        m119.exiting = 1;
        M119_FadeOutBGM(20);
        N64FXAllFadeOut(20);
        WipeCreateOut(0, 20);
        obj->func = M119_ExitWaitWipe;
    }
}

static void M119_ExitWaitWipe(N64Obj *obj)
{
    if (WipeStatGet() == 0) {
        obj->func = NULL;
        omOvlReturnEx(1);
    }
}

/* ---- Setup / Initialization ---- */

/* Initialize pump, 5 hose segments, Bowser balloon, pop duplicate & shadow (func_800F77D0) */
static void M119_RigInit(s32 pIdx, u16 eventBit, float pumpX, float pumpY, float pumpZ,
                         float balX, float balY, float balZ)
{
    M119Rig *rig;
    M119Seg *seg;
    N64Obj *rigObj;
    void *pumpAtbRaw;
    s32 k;
    float pumpMax;

    rig = &m119.rigs[pIdx];
    memset(rig, 0, sizeof(M119Rig));

    for (k = 0; k < M119_SEG_SLOTS; k++) {
        seg = &rig->seg[k];
        seg->scale.x = 1.0f;
        seg->scale.y = 1.0f;
        seg->scale.z = 1.0f;
        seg->swaySpeed = 0.5f;
        seg->floatSpeed = 0.5f;
        seg->mdlId = -1;
        seg->animId = -1;
    }
    rig->balloonMdl = -1;
    rig->popBalloonMdl = -1;
    rig->shadowMdl = -1;
    rig->flashIdx = -1;
    rig->flashTimer = -1;
    rig->eventBit = (s16)eventBit;

    rigObj = omAddObj(3, 0, 0, -1, M119_RigUpdate);
    if (rigObj != NULL) {
        rigObj->work[0] = pIdx;
    }

    /* 1. Air pump model (m119_02, independent copy per player for separate motion & gauge) */
    rig->seg[0].mdlId = N64ModelLoad(M119_DATA_PUMP);
    rig->seg[0].pos.x = pumpX;
    rig->seg[0].pos.y = pumpY;
    rig->seg[0].pos.z = pumpZ;
    if (rig->seg[0].mdlId >= 0) {
        Hu3DModelPosSet(rig->seg[0].mdlId, pumpX, pumpY, pumpZ);
        Hu3DModelAttrSet(rig->seg[0].mdlId, HU3D_MOTATTR_PAUSE);
        Hu3DMotionSpeedSet(rig->seg[0].mdlId, 0.0f);
        pumpMax = Hu3DMotionMaxTimeGet(rig->seg[0].mdlId);
        if (pumpMax <= 0.0f) {
            pumpMax = 33.0f;
        }
        rig->seg[0].motMax = pumpMax;
        rig->seg[0].motTime = 0.0f;
        Hu3DMotionTimeSet(rig->seg[0].mdlId, 0.0f);
    } else {
        rig->seg[0].motMax = 33.0f;
        rig->seg[0].motTime = 0.0f;
    }

    /* Attach 9-frame pump gauge texture animation (m119_02_tex0) */
    if (m119.pumpAnimBase < 0) {
        pumpAtbRaw = HuDataSelHeapReadNum(N64ModelDataNum(M119_DATA_PUMP_ATB), HU_MEMNUM_OVL, HEAP_MODEL);
        if (pumpAtbRaw != NULL) {
            m119.pumpAnimBase = Hu3DAnimCreate(pumpAtbRaw, rig->seg[0].mdlId, "m119_02_tex0");
            rig->seg[0].animId = m119.pumpAnimBase;
        }
    } else {
        rig->seg[0].animId = Hu3DAnimLink(m119.pumpAnimBase, rig->seg[0].mdlId, "m119_02_tex0");
    }
    if (rig->seg[0].animId >= 0) {
        Hu3DAnimSpeedSet(rig->seg[0].animId, 0.0f);
        Hu3DAnimBankSet(rig->seg[0].animId, 4);
    }

    /* 2. Five hose segment models (m119_03) */
    for (k = 1; k <= M119_HOSE_SEG_COUNT; k++) {
        if (m119.hoseBaseMdl < 0) {
            m119.hoseBaseMdl = N64ModelLoad(M119_DATA_HOSE);
            rig->seg[k].mdlId = m119.hoseBaseMdl;
        } else {
            rig->seg[k].mdlId = N64ModelLink(m119.hoseBaseMdl);
        }
        Hu3DModelAttrSet(rig->seg[k].mdlId, HU3D_ATTR_NOCULL);
    }
    rig->seg[1].pos.x = pumpX - 50.0f;
    rig->seg[1].pos.y = pumpY;
    rig->seg[1].pos.z = pumpZ;
    Hu3DModelPosSet(rig->seg[1].mdlId, rig->seg[1].pos.x, rig->seg[1].pos.y, rig->seg[1].pos.z);

    /* 3. Bowser balloon model (m119_01, independent copy per player for face swaps & motion) */
    rig->seg[6].air = 0.0f;
    rig->balloonMdl = N64ModelLoad(M119_DATA_BALLOON);
    rig->seg[6].mdlId = rig->balloonMdl;
    rig->seg[6].pos.x = balX;
    rig->seg[6].pos.y = balY;
    rig->seg[6].pos.z = balZ;
    rig->balloonBasePrev = rig->seg[6].pos;
    Hu3DModelPosSet(rig->balloonMdl, balX, balY, balZ);
    Hu3DModelAttrSet(rig->balloonMdl, HU3D_MOTATTR_PAUSE);
    Hu3DMotionSpeedSet(rig->balloonMdl, 0.0f);
    Hu3DMotionTimeSet(rig->balloonMdl, 0.0f);

    /* Capture original stage-0 face/teeth bitmap pointers from player 0's balloon */
    if (pIdx == 0) {
        HSFDATA *hsf;
        hsf = Hu3DData[rig->balloonMdl].hsf;
        if (hsf != NULL && hsf->bitmap != NULL && hsf->bitmapNum >= 4) {
            m119.faceSkinPtr[0] = hsf->bitmap[2].data;
            m119.faceTeethPtr[0] = hsf->bitmap[3].data;
        }
    }

    /* 4. Duplicate pop-shatter balloon model (hidden until burst) */
    rig->popBalloonMdl = N64ModelLoad(M119_DATA_BALLOON);
    Hu3DModelAttrSet(rig->popBalloonMdl, HU3D_MOTATTR_PAUSE);
    Hu3DMotionSpeedSet(rig->popBalloonMdl, 0.0f);
    N64ModelDispSet(rig->popBalloonMdl, FALSE);

    /* 5. Balloon round shadow */
    rig->shadowMdl = N64ModelLoad(M119_DATA_SHADOW);
    Hu3DModelPosSet(rig->shadowMdl, balX, 1.0f, balZ);
}

/* Initialize player character, motions, shadow, pump pose & CPU AI (func_800F6DB8 + 7E38) */
static void M119_PlayerInit(s32 pIdx)
{
    N64Obj *obj;
    N64Player *np;
    M119Player *pl;
    M119Rig *rig;
    s32 winMot;
    s32 texIdx;
    u8 diff;

    pl = &m119.players[pIdx];
    rig = &m119.rigs[pIdx];
    memset(pl, 0, sizeof(M119Player));

    obj = omAddObj(2, 2, 6, 1, M119_PlayerUpdate);
    obj->work[0] = pIdx;
    pl->obj = obj;
    pl->playerIdx = (s16)pIdx;
    pl->padIdx = GwPlayer[pIdx].pad & 3;
    pl->seHandle = -1;

    np = N64PlayerCreate(obj, pIdx, N64ModelDataNum(M119_DATA_SHADOW));
    omSetTra(obj, m119_playerSpawn[pIdx].x, m119_playerSpawn[pIdx].y, m119_playerSpawn[pIdx].z);
    omSetRot(obj, 0.0f, 0.0f, 0.0f);
    if (np == NULL) {
        return;
    }
    if (np->mdlId >= 0) {
        Hu3DModelPosSet(np->mdlId, obj->trans.x, obj->trans.y, obj->trans.z);
        Hu3DModelRotSet(np->mdlId, 0.0f, 0.0f, 0.0f);
    }

    pl->hasMp1Mot = (u8)M119_HasMp1Mot(np->chr);
    if (pl->hasMp1Mot) {
        /* Exact MP1 retargeted character motions */
        winMot = (rand8() & 1) ? 0x0F : 0x38;
        N64PlayerMotionRegister(obj, M119_MOT_PUMP, 0x2E, 9999);
        N64PlayerMotionRegister(obj, M119_MOT_WIN,  winMot, 9999);
        N64PlayerMotionRegister(obj, M119_MOT_LOSE, 0x2F, 9999);
        N64PlayerMotionRegister(obj, M119_MOT_DRAW, 0x27, 9999);

        if (np->mot[M119_MOT_PUMP] >= 0) {
            CharMotionSet(np->chr, np->mot[M119_MOT_PUMP]);
        }
        if (np->mdlId >= 0) {
            Hu3DModelAttrSet(np->mdlId, HU3D_MOTATTR_PAUSE);
        }
        CharMotionSpeedSet(np->chr, 0.0f);
        pl->motMax = CharMotionMaxTimeGet(np->chr);
        if (pl->motMax <= 0.0f) {
            pl->motMax = 33.0f;
        }
        pl->motTime = 0.0f;
        CharMotionTimeSet(np->chr, 0.0f);
    } else {
        /* Universal fallback for all 24 characters/guests when mp1mot archive is absent */
        N64PlayerMotionRegister(obj, M119_MOT_PUMP, N64_MOT_IDLE, 0);
        N64PlayerMotionRegister(obj, M119_MOT_WIN,  N64_MOT_WIN,  9999);
        N64PlayerMotionRegister(obj, M119_MOT_LOSE, N64_MOT_LOSE, 9999);
        N64PlayerMotionRegister(obj, M119_MOT_DRAW, N64_MOT_LOSE, 9999);
        N64PlayerMotionRegister(obj, M119_MOT_PULL, 0x0A,         0);
        N64PlayerMotionRegister(obj, M119_MOT_PUSH, 0x09,         0);

        pl->curFallbackMot = M119_MOT_PUMP;
        N64PlayerMotionSet(obj, M119_MOT_PUMP);
        pl->motMax = 33.0f;
        pl->motTime = 0.0f;
    }

    /* Player shadow (func_800F7E38: scale 0.5 at ground y=1.0) */
    if (np->shadowId >= 0) {
        Hu3DModelPosSet(np->shadowId, obj->trans.x, 1.0f, obj->trans.z);
        Hu3DModelScaleSet(np->shadowId, 0.5f, 0.5f, 0.5f);
    }

    /* Exact CPU AI difficulty tuning (func_800F6DB8 lines 753-801) */
    diff = GwPlayer[pIdx].cpu_difficulty;
    if (diff == 0) {
        pl->aiMinHold = 1;
        pl->aiHoldRand = 8;
        pl->aiPauseMax = (u16)((rand8() % 6) + 2);
    } else if (diff == 1) {
        pl->aiMinHold = 3;
        pl->aiHoldRand = 5;
        pl->aiPauseMax = 2;
    } else if (diff == 2) {
        pl->aiMinHold = 4;
        pl->aiHoldRand = 8;
        pl->aiPauseMax = 1;
    } else {
        pl->aiMinHold = 4;
        pl->aiHoldRand = 7;
        pl->aiPauseMax = 1;
    }

    /* Initial pump pose: handle fully UP (charge = 5.0, motTime = 0.0, gauge bank = 0) */
    rig->seg[0].charge = 5.0f;
    rig->seg[0].motTime = 0.0f;
    texIdx = (s32)(rig->seg[0].charge / 1.6666666f);
    if (texIdx > 3) {
        texIdx = 3;
    }
    M119_PumpTexSet(pIdx, m119_pumpTexBank[texIdx]);
}

/* Load the 4 alternate Bowser balloon face/teeth texture models (func_800F65E0 lines 371-460) */
static void M119_LoadFaceTextureSets(void)
{
    s32 k;
    s16 mdl;
    HSFDATA *hsf;

    for (k = 0; k < 4; k++) {
        mdl = N64ModelLoad(M119_DATA_FACE1 + k);
        m119.faceTexMdl[k] = mdl;
        if (mdl >= 0) {
            N64ModelDispSet(mdl, FALSE);
            hsf = Hu3DData[mdl].hsf;
            if (hsf != NULL && hsf->bitmap != NULL && hsf->bitmapNum >= 2) {
                /* bmp[0] = 24mt01[a-d] (teeth -> balloon bmp[3])
                 * bmp[1] = 24mt02[a-d] (face  -> balloon bmp[2]) */
                m119.faceTeethPtr[k + 1] = hsf->bitmap[0].data;
                m119.faceSkinPtr[k + 1] = hsf->bitmap[1].data;
            }
        }
    }
}

/* REL entry point (called by REL/executor.c _prolog) */
void ObjectSetup(void)
{
    s32 i;
    s32 kind;
    float ofsZ;
    float px;
    float py;
    float pz;

    /* Reset ALL mutable state so replays never leak stale values */
    memset(&m119, 0, sizeof(m119));
    m119.phase = M119_PHASE_INTRO;
    m119.winner = -1;
    m119.timerSec = 30;
    m119.timerTick = 30;
    m119.popDelay = 10;
    m119.popCleanupWait = 1;
    m119.targetZoom = 2200.07f;
    m119.stageMdl = -1;
    m119.skyScrollId = -1;
    m119.hoseBaseMdl = -1;
    m119.pumpAnimBase = -1;
    m119.bgmSeqHandle = -1;
    m119.bgmStreamHandle = -1;
    m119.jingleHandle = -1;
    for (i = 0; i < 4; i++) {
        m119.faceTexMdl[i] = -1;
    }
    for (i = 0; i < M119_BOOM_SPR_COUNT; i++) {
        m119.boomSpr[i].sprGrp = HUSPR_GRP_NONE;
    }

    kind = (Mp1IsBoardSpaceLaunch() && !_CheckFlag(FLAG_ID_MAKE(1, 12))) ? MP1_KIND_BOWSER : MP1_KIND_4P;
    Mp1GameSetup(kind, DATADIR_M119, m119_mp1Data, (s32)(sizeof(m119_mp1Data) / sizeof(m119_mp1Data[0])));
    m119.isBowserSpace = (u16)((kind == MP1_KIND_BOWSER) ? 1 : 0);
    m119_sysFxMap[0].mp4 = (s16)Mp7SndSeGet(0x0F5);
    m119_sysFxMap[1].mp4 = (s16)Mp7SndSeGet(0x0F6);
    m119_sysFxMap[2].mp4 = (s16)Mp7SndSeGet(0x0F8);
    m119_sysFxMap[3].mp4 = (s16)Mp7SndSeGet(0x047);
    N64SysSndMapSet(m119_sysFxMap);

    /* Object manager, lighting, and MP1 camera (FOV 45 frames all 4 players, room & close-up) */
    omInitObjMan(40, 0);
    N64LightSet(100.0f, 100.0f, 100.0f);
    N64CameraInit(45.0f, 100.0f, 13000.0f);

    /* Exact MP1 Balloon Burst camera (func_800F65E0 / func_800F6BAC) */
    Center.x = 0.0f;
    Center.y = 0.0f;
    Center.z = -235.0f;
    CRot.x = 343.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    CZoom = 2200.07f;

    /* Stage room + scrolling sky (func_800F6C44) */
    m119.stageMdl = N64ModelLoad(M119_DATA_STAGE);
    if (m119.stageMdl >= 0) {
        m119.skyScrollId = Hu3DTexScrollCreate(m119.stageMdl, "m119_00_tex4");
    }
    omAddObj(1, 0, 0, -1, M119_StageUpdate);

    /* Load 4 Bowser strain face/teeth texture sets & explosion smoke ATB */
    M119_LoadFaceTextureSets();
    m119.boomAnim = HuSprAnimReadFile(N64ModelDataNum(M119_DATA_BOOM_ATB));
    if (m119.boomAnim != NULL) {
        HuSprAnimLock(m119.boomAnim);
    }

    /* Spawn 4 pump/hose/balloon rigs + 4 players */
    for (i = 0; i < M119_PLAYER_COUNT; i++) {
        px = m119_playerSpawn[i].x;
        py = m119_playerSpawn[i].y;
        pz = m119_playerSpawn[i].z;
        ofsZ = M119_CharPumpOfsZ(GwPlayer[i].chr);
        M119_RigInit(i, (u16)(1 << i), px, py, pz + ofsZ, px - 50.0f, 0.0f, pz - 250.0f);
        M119_PlayerInit(i);
        M119_HoseAndBalloonUpdate(i, 0.0f);
    }

    /* Main game coordinator + pause-quit watcher */
    m119.mainObj = omAddObj(0, 0, 0, 0, M119_MainUpdate);
    m119.exitObj = omAddObj(1000, 0, 0, -1, M119_ExitWatch);

    /* Fade in from black (16 N64 frames = 32 MP4 frames, func_800F65E0 line 477) */
    WipeCreateIn(0, 16);
}
