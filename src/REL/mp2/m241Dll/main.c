/* MP2 port: Totem Pole Pound (Mario Party 2 overlay 0x29, "m241", 4-Player).
 *
 * Complete 1-to-1 port of MP2 USA overlay 0x29:
 *  - All 9 assets from data/m241.bin (DATADIR_M241):
 *    sky backdrop with zoom/rotation parallax, mp2_151 stage, 4 totem poles (c171_000)
 *    with 4-frame face expression texture animation (c171t000_DEF -> "m241_07_tex7"),
 *    4 tiers of 16-frame ground-pound & rise dust bursts, and dynamic player shadows.
 *  - Exact MP2 jump/ground-pound physics, 3-tier pound power (40/80/120 units -> 15 total),
 *    1080-degree spinning intro rise, earthquake intro camera shake, dynamic gameplay
 *    camera tracking highest remaining totem, and winner close-up zoom.
 *  - Exact MP2 CPU AI probability tables across Easy, Normal, and Hard/Very Hard.
 *  - Full 24-character compatibility (MP4 heroes, N64 skins, guests, customs).
 */
#include "m241.h"

/* Allow direct MP4 fallback audio calls alongside n64lib */
#undef HuAudFXPlay
#undef HuAudSeqPlay
#undef HuAudSeqFadeOut

static const s32 m241_mp2Data[9] = { M241_MP2_DATA };

/* System SFX map for N64GMes START / FINISH / DRAW / TIMER banners (populated from MP2 bank 241) */
static N64SndMap m241_sysFxMap[] = {
    { 0x251, -1 }, /* START whistle (MP2 0x0CE) */
    { 0x253, -1 }, /* FINISH whistle (MP2 0x0D8) */
    { 0x255, -1 }, /* DRAW buzzer (MP2 0x0CF) */
    { 0x008, -1 }, /* Countdown tick (MP2 0x008) */
    { -1, -1 }
};

/* ---- Exact MP2 ovl 0x29 .data tables (0x80106CA0..0x8010702C) ---- */

/* 0x80106CA0: totem pole start positions */
static const Vec m241_totemStartPos[M241_PLAYERS] = {
    { -375.0f, -600.0f, 0.0f },
    { -125.0f, -600.0f, 0.0f },
    {  125.0f, -600.0f, 0.0f },
    {  375.0f, -600.0f, 0.0f }
};

/* 0x80106DF8: player start positions */
static const Vec m241_playerStartPos[M241_PLAYERS] = {
    { -375.0f, 0.0f, 0.0f },
    { -125.0f, 0.0f, 0.0f },
    {  125.0f, 0.0f, 0.0f },
    {  375.0f, 0.0f, 0.0f }
};

/* 0x80106CD0: totem intro rise velY / accelY */
#define M241_RISE_VEL_Y     3.0f
#define M241_RISE_ACCEL_Y   0.5f

/* 0x80106CF0: totem intro spinVel / spinAccel */
#define M241_RISE_SPIN_VEL  5.0f
#define M241_RISE_SPIN_ACC  0.7f

/* 0x80106D10 & 0x80106D1C: totem horizontal shake amplitude & period */
static const float m241_shakeAmp[3] = { 1.0f, 3.0f, 6.0f };
static const u32 m241_shakePeriod[3] = { 0, 0, 0 };

/* 0x80106E28: jump curve parameters (identical for all 6 N64 chars) */
#define M241_JUMP_INIT_T   -1.47f
#define M241_JUMP_STEP      0.15f
#define M241_POUND_STEP     0.30f
#define M241_JUMP_MAX_T     1.70f
#define M241_JUMP_GRAV_K    35.0f

/* 0x80106E74 & 0x80106E78: jump height % thresholds for medium / strong pound */
#define M241_THRESH_MED     45.0f
#define M241_THRESH_HIGH    95.0f

/* 0x80106EB8: totem depth delta per pound tier */
static const float m241_poundDepth[3] = { 40.0f, 80.0f, 120.0f };

/* 0x80106EC4..0x80106F50: totem pound descent velY / accelY */
#define M241_POUND_VEL_Y   -3.0f
#define M241_POUND_ACCEL_Y -0.6f

/* 0x80106F54: ground-pound recovery animation speed per pound tier */
static const float m241_recoverSpeed[3] = { 2.0f, 1.6f, 1.2f };

/* 0x80106F9C / 0x80106FC0 / 0x80106FE4: CPU pound probabilities [diff][style][poundLevel] */
static const u32 m241_cpuPoundProb[3][3][3] = {
    { /* Easy (diff 0) */
        { 102,  25,  25 },
        {  51,  76,  25 },
        {  25,  51,  76 }
    },
    { /* Normal (diff 1) */
        { 128,  25,  25 },
        {  51, 102,  25 },
        {  25,  51, 102 }
    },
    { /* Hard / Very Hard (diff 2+) */
        {  25,  51, 102 },
        {  25,  51, 128 },
        {  12,  25, 153 }
    }
};

/* 0x80107008 & 0x80107014: CPU hold-A & early-release probabilities [diff] */
static const u32 m241_cpuHoldAProb[3] = { 76, 51, 25 };
static const u32 m241_cpuEarlyRelProb[3] = { 40, 20, 5 };

/* Dust sprite scales per tier (0 = intro rise, 1 = weak, 2 = med, 3 = strong) */
static const float m241_dustScale[M241_DUST_TIERS] = { 220.0f, 180.0f, 230.0f, 290.0f };

/* Single game state struct - completely zeroed in ObjectSetup() for clean replays */
static M241Game m241;

/* Forward declarations */
static void m241_StageInit(omObjData *obj);
static void m241_StageUpdate(omObjData *obj);
static void m241_DustInit(omObjData *obj);
static void m241_DustUpdate(omObjData *obj);
static void m241_TotemInit(omObjData *obj);
static void m241_TotemUpdate(omObjData *obj);
static void m241_PlayerInit(omObjData *obj);
static void m241_PlayerUpdate(omObjData *obj);
static void m241_CtrlInit(omObjData *obj);
static void m241_CtrlUpdate(omObjData *obj);
static void m241_ExitWait(omObjData *obj);

/* ---- Audio helpers (try MP2 bank/stream first, seamless MP4 native fallback) ---- */

static void m241_PlaySe(s32 mp2Se, s32 mp4Fallback)
{
    s32 id = Mp7SndSeGet(mp2Se);

    (void)mp4Fallback;
    if (id >= 0) {
        HuAudFXPlayVol(id, 127);
    }
}

static void m241_PlayPlayerVoice(s32 player, s32 mp2SeOffset, s32 mp4CharSe)
{
    s32 id;
    s32 n64Chr;

    if (player < 0 || player >= M241_PLAYERS) {
        return;
    }
    n64Chr = N64CharOf(GwPlayer[player].chr, N64_GAME_MP2);
    id = Mp7SndSeGet(n64Chr + mp2SeOffset);
    if (id >= 0) {
        HuAudFXPlayVol(id, 127);
    } else if (mp4CharSe >= 0) {
        PlayerFXPlay((s16)player, (s16)mp4CharSe);
    }
}

static void m241_PlayBgm(void)
{
    if (m241.bgmStarted) {
        return;
    }
    m241.bgmStarted = TRUE;
    m241.bgmIsStream = TRUE;
    m241.bgmHandle = -1;
    N64SeqPlay(M241_SEQ_BGM);
}

static void m241_FadeBgm(s32 frames30)
{
    N64SeqFadeOut(frames30 * 2);
    if (m241.bgmHandle >= 0) {
        s32 ms = (frames30 * 1000) / M241_FPS;
        if (m241.bgmIsStream) {
            HuAudSStreamFadeOut(m241.bgmHandle, ms);
        } else {
            HuAudSeqFadeOut(m241.bgmHandle, ms);
        }
        m241.bgmHandle = -1;
    }
}

static void m241_PlayJingle(s32 mp2Seq, s32 mp4Stream)
{
    (void)mp4Stream;
    N64JinglePlay(mp2Seq);
}

/* ---- Rumble helper (matches MP2 func_80102B0C) ---- */

static void m241_Vibrate(s32 player, u32 kind)
{
    if (player < 0 || player >= M241_PLAYERS) {
        return;
    }
    if (m241.player[player].isCpu) {
        return;
    }
    if (kind == 0) {
        omVibrate((s16)player, 10, 3, 2);
    } else if (kind == 1) {
        omVibrate((s16)player, 20, 2, 2);
    } else {
        omVibrate((s16)player, 30, 1, 30);
    }
}

/* ---- Math helper (matches MP2 func_80102B78) ---- */

static float m241_WrapDeg(float deg, float add)
{
    double v = (double)(deg + add);

    if (v < 0.0) {
        v += 360.0;
    }
    if (v >= 360.0) {
        v -= 360.0;
    }
    return (float)v;
}

/* ---- Camera helpers (matches MP2 func_801052C8, 57DC, 58DC, 5A64, 5C64) ---- */

static void m241_CameraReset(void)
{
    Center.x = 0.0f;
    Center.y = 280.0f;
    Center.z = 0.0f;
    CRot.x = 350.0f;
    CRot.y = 0.0f;
    CRot.z = 0.0f;
    CZoom = 2100.0f;
}

static void m241_CameraShake(u32 timer)
{
    /* 0x80107020 = 3.0f (period 1), 0x80107024 = 2.0f (period 2) */
    if ((timer % 1) == 0) {
        if (Center.x < 0.0f) {
            Center.x = 3.0f;
        } else {
            Center.x = -3.0f;
        }
    }
    if ((timer % 2) == 0) {
        if (Center.y < 280.0f) {
            Center.y = 282.0f;
        } else {
            Center.y = 278.0f;
        }
    }
}

static void m241_CameraZoomOutIntro(void)
{
    float diffY = Center.y - 500.0f;
    float diffZ = CZoom - 3300.0f;

    if (ABS(diffY) > 1.0f) {
        Center.y = (float)((double)Center.y - (double)diffY * 0.15);
    } else {
        Center.y = 500.0f;
    }
    if (ABS(diffZ) > 1.0f) {
        CZoom = (float)((double)CZoom - (double)diffZ * 0.15);
    } else {
        CZoom = 3300.0f;
    }
}

static void m241_CameraTrackTotems(void)
{
    s32 i;
    float maxTop = 0.0f;
    float progress;
    float targetY;
    float targetZ;
    float diffY;
    float diffZ;

    for (i = 0; i < M241_PLAYERS; i++) {
        if (m241.totem[i].obj != NULL) {
            float top = m241.totem[i].obj->trans.y + M241_TOTEM_HEIGHT;
            if (top > maxTop) {
                maxTop = top;
            }
        }
    }
    progress = M241_TOTEM_HEIGHT - maxTop;
    targetY = 500.0f - (progress * 200.0f) / M241_TOTEM_HEIGHT;
    targetZ = 3300.0f - (progress * 1200.0f) / M241_TOTEM_HEIGHT;
    diffY = Center.y - targetY;
    diffZ = CZoom - targetZ;
    if (ABS(diffY) > 20.0f) {
        Center.y = (float)((double)Center.y - (double)diffY * 0.07);
    }
    if (ABS(diffZ) > 20.0f) {
        CZoom = (float)((double)CZoom - (double)diffZ * 0.07);
    }
}

static void m241_CameraFocusWinner(void)
{
    s32 winIdx;
    omObjData *winObj;
    float diffX;
    float diffY;
    float diffZ;

    if (m241.winnerCount == 0) {
        return;
    }
    winIdx = (s32)m241.winners[0];
    if (winIdx < 0 || winIdx >= M241_PLAYERS) {
        return;
    }
    winObj = m241.player[winIdx].obj;
    if (winObj == NULL) {
        return;
    }
    diffX = Center.x - winObj->trans.x;
    diffY = Center.y - (winObj->trans.y + 30.0f);
    diffZ = CZoom - 700.0f;
    if (ABS(diffX) > 20.0f) {
        Center.x = (float)((double)Center.x - (double)diffX * 0.07);
    }
    if (ABS(diffY) > 50.0f) {
        Center.y = (float)((double)Center.y - (double)diffY * 0.07);
    }
    if (ABS(diffZ) > 100.0f) {
        CZoom = (float)((double)CZoom - (double)diffZ * 0.07);
    }
}

/* ---- Stage & Sky Parallax (matches MP2 func_80105558, func_80105368) ---- */

static void m241_StageInit(omObjData *obj)
{
    m241.bgSprGrp = N64SprCreate(M241_SPR_BG, 100, TRUE);
    if (m241.bgSprGrp >= 0) {
        N64SprPosSet(m241.bgSprGrp, 160.0f, 120.0f);
        N64SprDispSet(m241.bgSprGrp, TRUE);
    }
    m241.stageMdlId = N64ModelCreate(M241_MDL_STAGE);
    if (m241.stageMdlId >= 0) {
        Hu3DModelPosSet(m241.stageMdlId, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(m241.stageMdlId, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(m241.stageMdlId, 1.0f, 1.0f, 1.0f);
        N64ModelDispSet(m241.stageMdlId, TRUE);
    }
    obj->model[0] = m241.stageMdlId;
    obj->func = m241_StageUpdate;
}

static void m241_StageUpdate(omObjData *obj)
{
    float dz;
    float absDz;
    float scale;
    float ry;
    float rx;
    float xOfs;
    float yOfs;

    (void)obj;
    if (m241.bgSprGrp < 0) {
        return;
    }
    dz = CZoom - 3300.0f;
    scale = (float)(1.0 + (double)dz * (-0.0004));
    if (scale < 1.0f) {
        scale = 1.0f;
    }
    absDz = (dz < 0.0f) ? -dz : dz;
    yOfs = (float)((double)absDz * (-0.02));
    ry = CRot.y;
    if (ry >= 180.0f) {
        ry -= 360.0f;
    }
    xOfs = (float)((double)ry * 3.5555555555555554);
    rx = CRot.x - 350.0f;
    if (rx < 0.0f) {
        rx += 360.0f;
    }
    if (rx >= 180.0f) {
        rx -= 360.0f;
    }
    yOfs += (float)((double)rx * 2.6666666666666665);
    HuSprScaleSet(m241.bgSprGrp, 0, scale * 1.8f, scale * 2.0f);
    N64SprPosSet(m241.bgSprGrp, 160.0f + xOfs, 120.0f + yOfs);
}

/* ---- Dust Burst Particle Pool (matches MP2 func_80102CB4, 2BF4, 2E4C) ---- */

static void m241_DustInit(omObjData *obj)
{
    static const s32 dustData[M241_DUST_TIERS] = {
        M241_SPR_DUST0, M241_SPR_DUST1, M241_SPR_DUST2, M241_SPR_DUST3
    };
    s32 tier;
    s32 p;

    for (tier = 0; tier < M241_DUST_TIERS; tier++) {
        m241.dustAnim[tier] = HuSprAnimReadFile(dustData[tier]);
        for (p = 0; p < M241_PLAYERS; p++) {
            s32 idx = tier * M241_PLAYERS + p;
            M241DustSlot *slot = &m241.dust[idx];
            slot->active = 0;
            slot->frame = 0;
            slot->scale = m241_dustScale[tier];
            slot->mdlId = -1;
            if (m241.dustAnim[tier] != NULL) {
                HU3DPARTICLE *part;
                HU3DPARTICLEDATA *pdata;
                slot->mdlId = Hu3DParticleCreate(m241.dustAnim[tier], 1);
                if (slot->mdlId >= 0) {
                    Hu3DParticleAnimModeSet(slot->mdlId, 0);
                    part = (HU3DPARTICLE *)Hu3DData[slot->mdlId].hookData;
                    part->animSpeed = 0.0f;
                    part->animBank = 0;
                    part->animNo = 0;
                    Hu3DParticleBlendModeSet(slot->mdlId, HU3D_PARTICLE_BLEND_NORMAL);
                    Hu3DParticleColSet(slot->mdlId, 0xF0, 0xC8, 0x64);
                    pdata = part->data;
                    pdata->scale = slot->scale;
                    pdata->zRot = 0.0f;
                    pdata->color.a = 0xFF;
                    pdata->cameraBit = HU3D_CAM_ALL;
                    Hu3DModelAttrSet(slot->mdlId, HU3D_ATTR_DISPOFF);
                }
            }
        }
    }
    obj->func = m241_DustUpdate;
}

static void m241_DustSpawn(s32 playerIdx, s32 tier, s32 zMode)
{
    s32 idx;
    M241DustSlot *slot;
    omObjData *totemObj;
    HU3DPARTICLE *part;
    HU3DPARTICLEDATA *pdata;

    if (playerIdx < 0 || playerIdx >= M241_PLAYERS) {
        return;
    }
    if (tier < 0 || tier >= M241_DUST_TIERS) {
        return;
    }
    totemObj = m241.totem[playerIdx].obj;
    if (totemObj == NULL) {
        return;
    }
    idx = tier * M241_PLAYERS + playerIdx;
    slot = &m241.dust[idx];
    if (slot->mdlId < 0) {
        return;
    }
    slot->pos.x = totemObj->trans.x;
    slot->pos.y = 30.0f;
    slot->pos.z = totemObj->trans.z + ((zMode == 0) ? 130.0f : 100.0f);
    slot->frame = 0;
    slot->active = 1;
    part = (HU3DPARTICLE *)Hu3DData[slot->mdlId].hookData;
    part->animBank = 0;
    part->animNo = 0;
    part->animTime = 0.0f;
    pdata = part->data;
    pdata->pos = slot->pos;
    pdata->scale = slot->scale;
    pdata->color.r = 0xF0;
    pdata->color.g = 0xC8;
    pdata->color.b = 0x64;
    pdata->color.a = 0xFF;
    Hu3DModelAttrReset(slot->mdlId, HU3D_ATTR_DISPOFF);
}

static void m241_DustUpdate(omObjData *obj)
{
    s32 i;

    (void)obj;
    for (i = 0; i < M241_DUST_SLOTS; i++) {
        M241DustSlot *slot = &m241.dust[i];
        if (!slot->active || slot->mdlId < 0) {
            continue;
        }
        if (slot->frame >= M241_DUST_FRAMES) {
            slot->active = 0;
            Hu3DModelAttrSet(slot->mdlId, HU3D_ATTR_DISPOFF);
        } else {
            HU3DPARTICLE *part = (HU3DPARTICLE *)Hu3DData[slot->mdlId].hookData;
            s32 maxBanks = part->anim->bankNum;
            s32 bank = slot->frame;
            if (bank >= maxBanks) {
                bank = maxBanks - 1;
            }
            part->animBank = (s16)bank;
            part->animNo = 0;
            part->animTime = 0.0f;
            slot->frame++;
        }
    }
}

/* ---- Totem Pole Objects (matches MP2 func_80102FBC, 3078, 326C, 3424, 34A4) ---- */

static void m241_TotemFaceSet(M241Totem *t, s32 bank)
{
    if (t->texAnimId >= 0) {
        Hu3DAnimBankSet(t->texAnimId, bank);
    }
}

static void m241_TotemShake(s32 idx, M241Totem *t)
{
    omObjData *obj = t->obj;
    float baseX = m241_totemStartPos[idx].x;
    float amp;

    t->shakeTimer++;
    if (t->shakeTimer > m241_shakePeriod[t->shakeIdx]) {
        t->shakeTimer = 0;
        amp = m241_shakeAmp[t->shakeIdx];
        if (obj->trans.x < baseX) {
            obj->trans.x = baseX + amp;
        } else {
            obj->trans.x = baseX - amp;
        }
    }
}

static u32 m241_TotemRiseStep(s32 idx, M241Totem *t)
{
    omObjData *obj = t->obj;

    if (obj->trans.y == m241_totemStartPos[idx].y) {
        t->velY = M241_RISE_VEL_Y;
        t->accelY = M241_RISE_ACCEL_Y;
        t->shakeIdx = 2;
        t->spinTotal = 0.0f;
        t->spinVel = M241_RISE_SPIN_VEL;
        t->spinAccel = M241_RISE_SPIN_ACC;
        m241_DustSpawn(idx, 0, 0);
    }
    obj->trans.y += t->velY;
    t->velY += t->accelY;
    if (obj->trans.y >= 0.0f) {
        obj->trans.y = 0.0f;
    }
    obj->rot.y = m241_WrapDeg(obj->rot.y, t->spinVel);
    t->spinTotal += t->spinVel;
    t->spinVel += t->spinAccel;
    if (t->spinTotal >= 1080.0f) {
        obj->rot.y = 0.0f;
    }
    m241_TotemShake(idx, t);
    if (obj->trans.y >= 0.0f && t->spinTotal >= 1080.0f) {
        obj->trans.x = m241_totemStartPos[idx].x;
        obj->rot.y = 0.0f;
        return M241_TOTEM_READY;
    }
    return 0;
}

static u32 m241_TotemPoundStep(s32 idx, M241Totem *t)
{
    omObjData *obj = t->obj;

    obj->trans.y += t->velY;
    t->velY += t->accelY;
    if (obj->trans.y <= t->targetY) {
        m241_TotemFaceSet(t, 0);
        obj->trans.y = t->targetY;
        obj->trans.x = m241_totemStartPos[idx].x;
        obj->rot.y = 0.0f;
        t->totalDepth += t->hitPower;
        if (t->totalDepth > M241_TOTEM_DEPTH_MAX) {
            t->totalDepth = M241_TOTEM_DEPTH_MAX;
        }
        return M241_TOTEM_READY;
    }
    if (obj->trans.y <= -M241_TOTEM_HEIGHT) {
        m241_TotemFaceSet(t, 0);
        obj->trans.y = -M241_TOTEM_HEIGHT;
        obj->trans.x = m241_totemStartPos[idx].x;
        obj->rot.y = 0.0f;
        t->totalDepth = M241_TOTEM_DEPTH_MAX;
        return M241_TOTEM_READY;
    }
    m241_TotemShake(idx, t);
    if (obj->trans.y > t->targetY + (float)t->hitPower * 20.0f) {
        m241_Vibrate(idx, t->shakeIdx);
    }
    return 0;
}

static void m241_TotemInit(omObjData *obj)
{
    s32 idx = obj->work[0];
    M241Totem *t = &m241.totem[idx];
    s16 mdlId;

    mdlId = N64ModelCreate(M241_MDL_TOTEM);
    obj->model[0] = mdlId;
    t->texAnimId = HU3D_ANIMID_NONE;
    if (mdlId >= 0) {
        /* Freeze embedded static MTN1 on c171_000 (matches MP2 func_801034A4 0x80029A8C/0x80029AFC) */
        Hu3DMotionSpeedSet(mdlId, 0.0f);
        Hu3DMotionTimeSet(mdlId, 0.0f);
        Hu3DModelAttrSet(mdlId, HU3D_MOTATTR_PAUSE);
        if (m241.totemTexAnim0 < 0) {
            void *texRaw = HuDataSelHeapReadNum(M241_TEX_TOTEM_FACE, HU_MEMNUM_OVL, HEAP_MODEL);
            if (texRaw != NULL) {
                m241.totemTexAnim0 = Hu3DAnimCreate(texRaw, mdlId, "m241_07_tex7");
                t->texAnimId = m241.totemTexAnim0;
            }
        } else {
            t->texAnimId = Hu3DAnimLink(m241.totemTexAnim0, mdlId, "m241_07_tex7");
        }
        if (t->texAnimId >= 0) {
            Hu3DAnimSpeedSet(t->texAnimId, 0.0f);
            Hu3DAnimBankSet(t->texAnimId, 0);
        }
        N64ModelDispSet(mdlId, TRUE);
    }
    t->state = M241_TOTEM_BURIED;
    t->totalDepth = 0;
    t->hitPower = 0;
    t->targetY = -M241_TOTEM_HEIGHT;
    t->velY = 0.0f;
    t->accelY = 0.0f;
    t->shakeIdx = 0;
    t->shakeTimer = 0;
    t->spinTotal = 0.0f;
    t->spinVel = 0.0f;
    t->spinAccel = 0.0f;
    t->obj = obj;
    obj->trans = m241_totemStartPos[idx];
    obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
    obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
    obj->func = m241_TotemUpdate;
}

static void m241_TotemUpdate(omObjData *obj)
{
    s32 idx = obj->work[0];
    M241Totem *t = &m241.totem[idx];
    u32 nextState = 0;

    if (t->state == M241_TOTEM_RISING) {
        nextState = m241_TotemRiseStep(idx, t);
    } else if (t->state == M241_TOTEM_POUNDED) {
        nextState = m241_TotemPoundStep(idx, t);
    }
    if (nextState != 0) {
        t->state = nextState;
    }
}

static float m241_TotemTopY(s32 idx)
{
    float top;

    if (m241.totem[idx].obj == NULL) {
        return 0.0f;
    }
    top = m241.totem[idx].obj->trans.y + M241_TOTEM_HEIGHT;
    if (top < 0.0f) {
        top = 0.0f;
    }
    return top;
}

static float m241_TotemRotY(s32 idx)
{
    if (m241.totem[idx].obj == NULL) {
        return 0.0f;
    }
    return m241.totem[idx].obj->rot.y;
}

static void m241_TotemStartPound(s32 idx, u32 poundLevel)
{
    M241Totem *t = &m241.totem[idx];
    s32 faceBank;

    if (poundLevel > 2) {
        poundLevel = 2;
    }
    t->hitPower = poundLevel + 1;
    t->targetY = t->obj->trans.y - m241_poundDepth[poundLevel];
    t->velY = M241_POUND_VEL_Y;
    t->accelY = M241_POUND_ACCEL_Y;
    t->shakeIdx = poundLevel;
    t->shakeTimer = 0;
    t->state = M241_TOTEM_POUNDED;

    m241_PlaySe(M241_SE_POUND_HIT, 9);
    faceBank = (s32)poundLevel + 1;
    m241_TotemFaceSet(t, faceBank);
    m241_DustSpawn(idx, (s32)poundLevel + 1, 2);
}

/* ---- Winner Registration & Tie-Break (matches MP2 func_801036DC, func_80105FC8) ---- */

static void m241_RecordWinner(s32 playerIdx)
{
    if (m241.winnerCount < M241_PLAYERS && m241.gameOver == 0) {
        m241.winners[m241.winnerCount] = (u32)playerIdx;
        m241.winnerCount++;
    }
}

static void m241_ShuffleTieWinners(void)
{
    s32 i;

    if (m241.winnerCount <= 1) {
        return;
    }
    for (i = 0; i < 30; i++) {
        u32 a = ((u32)N64Rand8() * m241.winnerCount) >> 8;
        u32 b = ((u32)N64Rand8() * m241.winnerCount) >> 8;
        u32 tmp = m241.winners[a];
        m241.winners[a] = m241.winners[b];
        m241.winners[b] = tmp;
    }
}

/* ---- Player Physics & CPU AI (matches MP2 func_80103734..func_80104D18) ---- */

static void m241_CpuInit(M241Player *p)
{
    u32 style = ((u32)N64Rand8() * 3) >> 8;
    u32 diff = p->cpuDiff;

    if (diff > 2) {
        diff = 2;
        p->cpuDiff = 2;
    }
    if (style > 2) {
        style = 2;
    }
    p->cpuPoundProb[0] = m241_cpuPoundProb[diff][style][0];
    p->cpuPoundProb[1] = m241_cpuPoundProb[diff][style][1];
    p->cpuPoundProb[2] = m241_cpuPoundProb[diff][style][2];
    p->cpuHoldAProb = m241_cpuHoldAProb[diff];
    p->cpuEarlyRelProb = m241_cpuEarlyRelProb[diff];
    p->cpuHoldAFull = 0;
    p->cpuJumpWait = 0;
}

static void m241_JumpReset(M241Player *p)
{
    p->jumpHeight = 0.0f;
    p->jumpT = M241_JUMP_INIT_T;
    p->jumpStep = M241_JUMP_STEP;
    p->poundStep = M241_POUND_STEP;
    p->releasedA = 0;
    p->cpuHoldAFull = 0;
    p->cpuJumpWait = 0;
}

static float m241_JumpDeltaY(const M241Player *p)
{
    float t = p->jumpT;

    if (t > M241_JUMP_MAX_T) {
        t = M241_JUMP_MAX_T;
    }
    if (t < 0.0f) {
        return M241_JUMP_GRAV_K * t * t;
    }
    return -M241_JUMP_GRAV_K * t * t;
}

static void m241_JumpIntegrate(M241Player *p, float step)
{
    float dy = m241_JumpDeltaY(p);

    p->obj->trans.y += dy;
    p->jumpHeight += dy;
    p->jumpT += step;
}

static float m241_ComputeMaxJumpHeight(M241Player *p)
{
    float total = 0.0f;
    s32 i;

    m241_JumpReset(p);
    for (i = 0; i <= 100; i++) {
        total += m241_JumpDeltaY(p);
        p->jumpT += p->jumpStep;
        if (p->jumpT > 0.0f) {
            return total;
        }
    }
    return 1.0f;
}

static u32 m241_PoundLevelGet(const M241Player *p)
{
    float pct = (float)(((double)p->jumpHeight * 100.0) / (double)p->maxJumpHeight);

    if (pct > M241_THRESH_HIGH) {
        return 2;
    }
    if (pct > M241_THRESH_MED) {
        return 1;
    }
    return 0;
}

static void m241_PlayerMotionPlay(omObjData *obj, s32 motSlot)
{
    N64Player *np = (N64Player *)obj->data;

    if (np != NULL && np->state == motSlot) {
        /* Force restart of non-looping action motion */
        np->state = -1;
    }
    N64PlayerMotionSet(obj, motSlot);
}

static void m241_PlayerShadowUpdate(s32 idx, M241Player *p)
{
    omObjData *obj = p->obj;
    float topY = m241_TotemTopY(idx);
    float h = obj->trans.y - topY;
    float scale;
    float shadowY;
    s16 shadowMdl = obj->model[1];

    if (shadowMdl < 0) {
        return;
    }
    if (h > 0.0f) {
        float frac = (float)((double)h / (2.0 * (double)p->maxJumpHeight));
        if (frac > 0.5f) {
            frac = 0.5f;
        }
        scale = 1.0f - frac;
        shadowY = topY + 1.5f;
    } else {
        scale = 1.0f;
        shadowY = topY + 1.5f;
    }
    Hu3DModelPosSet(shadowMdl, obj->trans.x, shadowY, obj->trans.z);
    Hu3DModelScaleSet(shadowMdl, scale, scale, scale);
}

static void m241_PlayerReadInput(s32 idx, M241Player *p)
{
    u16 prevHeld = p->btnHeld;
    u16 held = 0;

    if (m241.gameOver) {
        p->btnHeld = 0;
        p->btnDown = 0;
        return;
    }
    if (!p->isCpu) {
        s32 pad = GwPlayer[idx].pad & 3;
        p->btnHeld = N64PadBtn[pad];
        p->btnDown = N64PadBtnDown[pad];
        return;
    }
    /* CPU input generator (matches MP2 func_80104094, 4124, 4218) */
    if (p->state == M241_PL_READY || (p->state == M241_PL_TRANSITION && p->transSub == M241_TRANS_LAND_BLEND)) {
        p->cpuJumpWait++;
        if (p->cpuJumpWait > (u32)(M241_FPS * 2) || (N64Rand8() % 5) == 0) {
            p->cpuJumpWait = 0;
            held = A_BUTTON;
        }
    } else if (p->state == M241_PL_JUMP) {
        held = A_BUTTON;
        if (p->cpuHoldAFull) {
            if (p->jumpT >= 0.0f) {
                p->cpuHoldAFull = 0;
            }
        } else {
            u32 lvl = m241_PoundLevelGet(p);
            if ((u32)N64Rand8() < p->cpuPoundProb[lvl]) {
                held = Z_TRIG;
            } else {
                if ((u32)N64Rand8() < p->cpuHoldAProb && p->jumpT < 0.0f) {
                    p->cpuHoldAFull = 1;
                }
                if ((u32)N64Rand8() < p->cpuEarlyRelProb && !p->cpuHoldAFull) {
                    held = 0;
                }
            }
        }
    }
    p->btnHeld = held;
    p->btnDown = (u16)(held & ~prevHeld);
}

static void m241_PlayerHandleButtons(s32 idx, M241Player *p)
{
    omObjData *obj = p->obj;

    if (p->state == M241_PL_READY || (p->state == M241_PL_TRANSITION && p->transSub == M241_TRANS_LAND_BLEND)) {
        if (p->btnDown & A_BUTTON) {
            m241_JumpReset(p);
            m241_PlayPlayerVoice(idx, 0x42, 0x115);
            m241_PlayerMotionPlay(obj, M241_MOT_JUMP);
            p->state = M241_PL_JUMP;
        }
    } else if (p->state == M241_PL_JUMP) {
        if (p->btnDown & (A_BUTTON | Z_TRIG)) {
            p->poundLevel = m241_PoundLevelGet(p);
            p->jumpT = M241_JUMP_INIT_T * 0.1f;
            p->flipTimer = 0;
            m241_PlayPlayerVoice(idx, 0x65, 0x118);
            m241_PlayerMotionPlay(obj, M241_MOT_POUND);
            p->state = M241_PL_POUND_DIVE;
        } else if (!p->releasedA && !(p->btnHeld & A_BUTTON) && p->jumpT < 0.0f) {
            p->releasedA = 1;
            p->jumpT = M241_JUMP_INIT_T * 0.2f;
        }
    }
}

static void m241_PlayerStateExec(s32 idx, M241Player *p)
{
    omObjData *obj = p->obj;
    float topY;
    u32 nextState = 0;

    switch (p->state) {
    case M241_PL_RUMBLE_START:
        m241_PlayerMotionPlay(obj, M241_MOT_RUMBLE);
        nextState = M241_PL_RUMBLE_HOLD;
        break;
    case M241_PL_RUMBLE_HOLD:
        m241_Vibrate(idx, 2);
        break;
    case M241_PL_RIDE_TOTEM:
        obj->trans.y = m241_TotemTopY(idx);
        obj->rot.y = m241_TotemRotY(idx);
        break;
    case M241_PL_SETTLE_START:
        obj->rot.x = 0.0f;
        obj->rot.y = 0.0f;
        N64PlayerMotionSet(obj, M241_MOT_IDLE);
        p->transSub = M241_TRANS_SETTLE;
        p->transTimer = 0;
        nextState = M241_PL_TRANSITION;
        break;
    case M241_PL_JUMP:
        m241_JumpIntegrate(p, p->jumpStep);
        topY = m241_TotemTopY(idx);
        if (obj->trans.y <= topY) {
            obj->trans.y = topY;
            obj->rot.x = 0.0f;
            m241_PlayPlayerVoice(idx, 0x50, 0x100);
            m241_PlayerMotionPlay(obj, M241_MOT_LAND);
            p->transSub = M241_TRANS_LAND_WAIT;
            p->transTimer = 0;
            nextState = M241_PL_TRANSITION;
        }
        break;
    case M241_PL_POUND_DIVE:
        /* Midair somersault (26 60Hz frames = 13 30Hz ticks) before plunging */
        if (p->flipTimer < 13) {
            p->flipTimer++;
            obj->rot.x = (float)p->flipTimer * (360.0f / 13.0f);
        } else {
            obj->rot.x = 0.0f;
            m241_JumpIntegrate(p, p->poundStep);
            topY = m241_TotemTopY(idx);
            if (obj->trans.y <= topY) {
                obj->trans.y = topY;
                m241_TotemStartPound(idx, p->poundLevel);
                m241_PlayPlayerVoice(idx, 0x6C, 0x122);
                p->jumpT = M241_JUMP_INIT_T * 0.6f;
                nextState = M241_PL_POUND_REBOUND;
            }
        }
        break;
    case M241_PL_POUND_REBOUND:
        m241_JumpIntegrate(p, p->poundStep);
        topY = m241_TotemTopY(idx);
        if (obj->trans.y <= topY) {
            obj->trans.y = topY;
            if (m241.totem[idx].state == M241_TOTEM_READY) {
                if (m241.totem[idx].totalDepth >= M241_TOTEM_DEPTH_MAX) {
                    m241_RecordWinner(idx);
                    m241_PlaySe(M241_SE_TOTEM_DONE, 7);
                }
                p->recoverTime = 0.0f;
                p->recoverSpeed = m241_recoverSpeed[p->poundLevel];
                m241_PlayerMotionPlay(obj, M241_MOT_POUND_LAND);
                p->transSub = M241_TRANS_POUND_RECOVER;
                p->transTimer = 0;
                nextState = M241_PL_TRANSITION;
            }
        }
        break;
    case M241_PL_TRANSITION:
        if (p->transSub == M241_TRANS_SETTLE) {
            p->transTimer++;
            if (p->transTimer >= 15) {
                N64PlayerMotionSet(obj, M241_MOT_IDLE);
                p->transSub = M241_TRANS_NONE;
                nextState = M241_PL_IDLE_WAIT;
            }
        } else if (p->transSub == M241_TRANS_LAND_WAIT) {
            p->transTimer++;
            if (p->transTimer >= 6) {
                N64PlayerMotionSet(obj, M241_MOT_IDLE);
                p->transSub = M241_TRANS_LAND_BLEND;
                p->transTimer = 0;
            }
        } else if (p->transSub == M241_TRANS_LAND_BLEND) {
            p->transTimer++;
            if (p->transTimer >= 8) {
                N64PlayerMotionSet(obj, M241_MOT_IDLE);
                p->transSub = M241_TRANS_NONE;
                nextState = M241_PL_READY;
            }
        } else if (p->transSub == M241_TRANS_POUND_RECOVER) {
            p->recoverTime += p->recoverSpeed;
            if (p->recoverTime >= 24.0f) {
                p->recoverTime = 0.0f;
                p->recoverSpeed = 0.0f;
                N64PlayerMotionSet(obj, M241_MOT_IDLE);
                p->transSub = M241_TRANS_NONE;
                nextState = M241_PL_READY;
            }
        } else {
            nextState = M241_PL_READY;
        }
        break;
    case M241_PL_RESULT_START:
        obj->rot.x = 0.0f;
        obj->rot.y = 0.0f;
        if (p->isWinner) {
            m241_PlayerMotionPlay(obj, M241_MOT_WIN);
            PlayerFXPlay((s16)idx, 0x124);
        } else {
            m241_PlayerMotionPlay(obj, M241_MOT_LOSE);
            PlayerFXPlay((s16)idx, 0x121);
        }
        nextState = M241_PL_IDLE_WAIT;
        break;
    default:
        break;
    }

    if (nextState != 0) {
        p->state = nextState;
    }
    m241_PlayerShadowUpdate(idx, p);
}

static void m241_PlayerInit(omObjData *obj)
{
    s32 idx = obj->work[0];
    M241Player *p = &m241.player[idx];

    N64PlayerCreate(obj, idx, M241_MDL_SHADOW);
    /* Register canonical n64lib motions (works across all 24 MP4/N64/guest/custom rigs) */
    N64PlayerMotionRegister(obj, M241_MOT_IDLE,       N64_MOT_IDLE, 0);
    N64PlayerMotionRegister(obj, M241_MOT_JUMP,       N64_MOT_JUMP, 999);
    N64PlayerMotionRegister(obj, M241_MOT_POUND,      0x08,         999);
    N64PlayerMotionRegister(obj, M241_MOT_POUND_LAND, N64_MOT_LAND, 999);
    N64PlayerMotionRegister(obj, M241_MOT_LAND,       N64_MOT_LAND, 999);
    N64PlayerMotionRegister(obj, M241_MOT_WIN,        N64_MOT_WIN,  999);
    N64PlayerMotionRegister(obj, M241_MOT_LOSE,       N64_MOT_LOSE, 999);
    N64PlayerMotionRegister(obj, M241_MOT_RUMBLE,     0x1B,         0);

    p->state = M241_PL_WAIT;
    p->chr = GwPlayer[idx].chr;
    p->isWinner = 0;
    p->obj = obj;
    p->maxJumpHeight = m241_ComputeMaxJumpHeight(p);
    p->transSub = M241_TRANS_NONE;
    p->transTimer = 0;
    p->flipTimer = 0;
    p->recoverTime = 0.0f;
    p->recoverSpeed = 0.0f;
    p->btnHeld = 0;
    p->btnDown = 0;

    if (GwPlayer[idx].stat & PLAYER_IS_CPU) {
        p->isCpu = 1;
        p->cpuDiff = GwPlayer[idx].cpu_difficulty;
        m241_CpuInit(p);
    } else {
        p->isCpu = 0;
        p->cpuDiff = 0;
    }

    obj->trans = m241_playerStartPos[idx];
    obj->rot.x = obj->rot.y = obj->rot.z = 0.0f;
    obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
    N64PlayerMotionSet(obj, M241_MOT_IDLE);
    if (obj->model[1] >= 0) {
        N64ModelDispSet(obj->model[1], TRUE);
    }
    m241_PlayerShadowUpdate(idx, p);
    obj->func = m241_PlayerUpdate;
}

static void m241_PlayerUpdate(omObjData *obj)
{
    s32 idx = obj->work[0];
    M241Player *p = &m241.player[idx];

    m241_PlayerReadInput(idx, p);
    m241_PlayerHandleButtons(idx, p);
    m241_PlayerStateExec(idx, p);
    N64PlayerUpdate(obj);
}

/* ---- Group State Helpers (matches MP2 func_80105EEC..func_80105FC7) ---- */

static void m241_SetAllTotemState(u32 state)
{
    s32 i;

    for (i = 0; i < M241_PLAYERS; i++) {
        m241.totem[i].state = state;
    }
}

static void m241_SetAllPlayerState(u32 state)
{
    s32 i;

    for (i = 0; i < M241_PLAYERS; i++) {
        m241.player[i].state = state;
    }
}

static s32 m241_AllTotemsReady(void)
{
    s32 i;

    for (i = 0; i < M241_PLAYERS; i++) {
        if (m241.totem[i].state != M241_TOTEM_READY) {
            return FALSE;
        }
    }
    return TRUE;
}

static s32 m241_AllPlayersInState(u32 state)
{
    s32 i;

    for (i = 0; i < M241_PLAYERS; i++) {
        if (m241.player[i].state != state) {
            return FALSE;
        }
    }
    return TRUE;
}

/* ---- Main Controller (matches MP2 func_80106064..func_801068B0) ---- */

static void m241_ExitWait(omObjData *obj)
{
    if (WipeStatGet() == 0) {
        obj->func = NULL;
        Mp2OvlReturnEx();
    }
}

static void m241_BeginExit(omObjData *obj)
{
    if (m241.exiting) {
        return;
    }
    m241.exiting = TRUE;
    m241_FadeBgm(40);
    HuAudFXAllStop();
    WipeCreateOut(0, 20);
    obj->func = m241_ExitWait;
}

static void m241_IntroUpdate(void)
{
    if (WipeStatGet() != 0) {
        return;
    }
    switch (m241.introState) {
    case M241_INTRO_WAIT:
        if (!m241.bgmStarted) {
            m241_PlaySe(M241_SE_AMBIENT, -1);
            m241_PlayBgm();
        }
        m241.frameTimer++;
        if (m241.frameTimer > (u32)(M241_FPS * 3 / 2)) {
            m241.frameTimer = 0;
            m241_PlaySe(M241_SE_RUMBLE, 8);
            m241.introState = M241_INTRO_RUMBLE;
        }
        break;
    case M241_INTRO_RUMBLE:
        m241.frameTimer++;
        if (m241.frameTimer > (u32)(M241_FPS * 5 / 2)) {
            m241.frameTimer = 0;
            m241_SetAllTotemState(M241_TOTEM_RISING);
            m241_SetAllPlayerState(M241_PL_RIDE_TOTEM);
            m241_CameraReset();
            m241_PlaySe(M241_SE_TOTEM_RISE, 9);
            m241.introState = M241_INTRO_RISE;
        } else {
            if (m241.frameTimer == (u32)(M241_FPS / 2)) {
                m241_SetAllPlayerState(M241_PL_RUMBLE_START);
            }
            m241_CameraShake(m241.frameTimer);
        }
        break;
    case M241_INTRO_RISE:
        m241_CameraZoomOutIntro();
        if (CZoom == 3300.0f && Center.y == 500.0f && m241_AllTotemsReady()) {
            HuAudFXAllStop();
            m241_PlaySe(M241_SE_TOTEM_LOCK, -1);
            m241.frameTimer = 0;
            m241.introState = M241_INTRO_SETTLE;
        }
        break;
    case M241_INTRO_SETTLE:
        m241.frameTimer++;
        if (m241.frameTimer == 6) {
            m241_SetAllPlayerState(M241_PL_SETTLE_START);
        }
        if (m241.frameTimer > (u32)(M241_FPS / 2) && m241_AllPlayersInState(M241_PL_IDLE_WAIT)) {
            m241.frameTimer = 0;
            m241.introState = M241_INTRO_DONE;
            Mp2MgFlowNext(); /* -> MP2_FLOW_START */
        }
        break;
    default:
        break;
    }
}

static void m241_CtrlUpdate(omObjData *obj)
{
    u8 flowState = Mp2MgFlowMain();

    switch (flowState) {
    case MP2_FLOW_WIPE:
        m241_IntroUpdate();
        break;
    case MP2_FLOW_START:
        break;
    case MP2_FLOW_PLAY:
        if (!m241.playStarted) {
            m241.playStarted = TRUE;
            m241_SetAllPlayerState(M241_PL_READY);
        }
        m241_CameraTrackTotems();
        if (m241.winnerCount != 0) {
            s32 winIdx;
            if (m241.winnerCount > 1) {
                m241_ShuffleTieWinners();
            }
            winIdx = (s32)m241.winners[0];
            m241.player[winIdx].isWinner = 1;
            m241.gameOver = 1;
            m241.flow.result = MP2_RESULT_WIN1;
            m241.flow.winners[0] = (s8)winIdx;
            GwPlayer[winIdx].bonusCoin = 10;
            m241_FadeBgm(40);
            m241.finishTriggered = TRUE;
            Mp2MgFlowNext(); /* -> MP2_FLOW_FINISH */
        }
        break;
    case MP2_FLOW_FINISH:
        if (!m241.finishTriggered) {
            m241.finishTriggered = TRUE;
            m241.gameOver = 1;
            if (m241.winnerCount != 0) {
                s32 winIdx;
                if (m241.winnerCount > 1) {
                    m241_ShuffleTieWinners();
                }
                winIdx = (s32)m241.winners[0];
                m241.player[winIdx].isWinner = 1;
                m241.flow.result = MP2_RESULT_WIN1;
                m241.flow.winners[0] = (s8)winIdx;
                GwPlayer[winIdx].bonusCoin = 10;
            } else {
                /* Time expired with no finisher -> DRAW */
                m241.flow.result = MP2_RESULT_DRAW;
            }
            m241_FadeBgm(40);
        }
        m241_CameraTrackTotems();
        if (N64GMesStatGet() == N64_GMES_STAT_NONE && m241_AllPlayersInState(M241_PL_READY)) {
            Mp2MgFlowNext(); /* -> MP2_FLOW_RESULT */
        }
        break;
    case MP2_FLOW_RESULT:
        if (!m241.resultShown) {
            m241.resultShown = TRUE;
            if (m241.winnerCount != 0) {
                m241_PlayJingle(M241_SEQ_WIN, 1);
            } else {
                m241_PlayJingle(M241_SEQ_DRAW, 4);
            }
            m241_SetAllPlayerState(M241_PL_RESULT_START);
        }
        m241_CameraFocusWinner();
        break;
    case MP2_FLOW_END:
    default:
        m241_BeginExit(obj);
        break;
    }
}

static void m241_CtrlInit(omObjData *obj)
{
    s32 i;
    omObjData *child;

    /* Spawn stage + parallax sky backdrop */
    omAddObj(10, 4, 0, -1, m241_StageInit);

    /* Spawn 4x4 dust particle pool */
    omAddObj(300, 0, 0, -1, m241_DustInit);

    /* Spawn 4 totem poles */
    for (i = 0; i < M241_PLAYERS; i++) {
        child = omAddObj(100, 1, 0, -1, m241_TotemInit);
        if (child != NULL) {
            child->work[0] = i;
        }
    }

    /* Spawn 4 playable characters */
    for (i = 0; i < M241_PLAYERS; i++) {
        child = omAddObj(200, 2, 16, -1, m241_PlayerInit);
        if (child != NULL) {
            child->work[0] = i;
        }
    }

    /* Configure shared MP2 minigame flow */
    memset(&m241.flow, 0, sizeof(m241.flow));
    m241.flow.kind = MP2_KIND_4P;
    m241.flow.timeDir = 1;
    m241.flow.timeMode = 2;
    m241.flow.time = (s16)(M241_TIME_SEC * M241_FPS - 1);
    m241.flow.timeMax = 0;
    m241.flow.startWait = -1;  /* Intro cutscene advances flow via Mp2MgFlowNext */
    m241.flow.finishWait = -1; /* Wait for FINISH banner + players landing */
    m241.flow.endWait = (s16)(4 * M241_FPS);
    m241.flow.startSeq = -1;
    m241.flow.startSeqDelay = -1;
    m241.flow.winJingle = -1;
    m241.flow.drawJingle = -1;
    m241.flow.result = MP2_RESULT_DRAW;
    Mp2MgFlowInit(&m241.flow);

    m241_CameraReset();
    WipeCreateIn(0, 16);
    obj->func = m241_CtrlUpdate;
}

/* ---- REL Entry Point ---- */

void ObjectSetup(void)
{
    memset(&m241, 0, sizeof(m241));
    m241.bgmHandle = -1;
    m241.bgSprGrp = -1;
    m241.stageMdlId = -1;
    m241.totemTexAnim0 = HU3D_ANIMID_NONE;

    Mp2GameSetup(MP2_KIND_4P, DATADIR_M241, m241_mp2Data,
        (s32)(sizeof(m241_mp2Data) / sizeof(m241_mp2Data[0])));
    m241_sysFxMap[0].mp4 = (s16)Mp7SndSeGet(0x0CE);
    m241_sysFxMap[1].mp4 = (s16)Mp7SndSeGet(0x0D8);
    m241_sysFxMap[2].mp4 = (s16)Mp7SndSeGet(0x0CF);
    m241_sysFxMap[3].mp4 = (s16)Mp7SndSeGet(0x008);
    N64SysSndMapSet(m241_sysFxMap);

    omInitObjMan(50, 0);
    /* MP2 ovl 0x29 camera & light setup: FOV 22.386, near 80, far 8000 */
    N64LightSet(-20.0f, 64.0f, 99.0f);
    N64CameraInit(22.386f, 80.0f, 8000.0f);
    m241_CameraReset();

    omAddObj(1000, 0, 0, -1, m241_CtrlInit);
}
