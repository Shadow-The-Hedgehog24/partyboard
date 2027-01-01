/* MP3 port: Toadstool Titan (Mario Party 3 USA overlay 0x16, "m222").
 * Faithful 1-to-1 C89 port from MP3 USA ovl 0x16 disassembly (func_801059A0..func_8010BD2C).
 * Runs at 30 Hz via Mp3ObjMan on MP4, supports all 24 playable characters/skins/guests.
 */
#include "m322.h"

/* Allow direct MP4 native common SE fallback when MP3 bank entry is not yet in mpgcsnd.msm. */
#undef HuAudFXPlay

/* Exact 14-entry asset table matching data/m322.bin (DATADIR_M322). */
static const s32 m322_mp3Data[] = { M322_MP3_DATA };

/* Bit-exact 9-block layout from MP3 ovl 0x16 .data (0x8010EF10 / 0x8010EF34):
 * Center block (0, 0) surrounded by an 8-block octagonal ring,
 * scaled by 1.11 and shifted Z + 20.0 in func_801069DC.
 */
static const float m322_blockBaseX[M322_BLOCK_NUM] = {
       0.0f,  110.0f,  250.0f,  250.0f,  110.0f,
    -110.0f, -250.0f, -250.0f, -110.0f
};

static const float m322_blockBaseZ[M322_BLOCK_NUM] = {
       0.0f, -230.0f, -110.0f,  110.0f,  240.0f,
     240.0f,  110.0f, -110.0f, -230.0f
};

/* 4 player corner spawns (shuffled randomly each match, func_8010B99C). */
static const float m322_spawnX[M322_PLAYER_NUM] = { -400.0f,  400.0f, -400.0f,  400.0f };
static const float m322_spawnZ[M322_PLAYER_NUM] = { -350.0f, -350.0f,  350.0f,  350.0f };

/* 4 arena corners evaluated by runner evasion AI (func_8010BD2C). */
static const float m322_cornerX[4] = { -360.0f,  360.0f, -360.0f,  360.0f };
static const float m322_cornerZ[4] = { -310.0f, -310.0f,  310.0f,  310.0f };

/* Bit-exact growth/shrink scale blink pattern from MP3 .data (0x8010EF80..0x8010EF8F). */
static const u8 m322_blinkTbl[16] = {
    0, 0, 1, 0, 1, 1, 0, 1,
    0, 1, 0, 1, 0, 1, 0, 1
};

/* CPU AI parameters per difficulty (0=Easy, 1=Normal, 2=Hard, 3=Very Hard)
 * derived from MP3 .data tables at 0x8010F280..0x8010F2E4:
 * reactDelay=(11,9,6,3), jitter=(35,25,12,8), stickScale=(36,46,56,66).
 */
typedef struct {
    s16 reactDelay;
    s16 dodgeChance;    /* percent 0..100 */
    s16 jumpBlockChance;/* percent 0..100 */
    float targetJitter;
    float speedScale;
} M322AiParam;

static const M322AiParam m322_aiParams[4] = {
    { 11, 35, 62, 35.0f, 0.72f },
    {  9, 60, 78, 25.0f, 0.84f },
    {  6, 82, 92, 12.0f, 0.94f },
    {  3, 96, 99,  8.0f, 1.00f }
};

/* Debris piece state (14 active pieces cycling bx_1..bx_6). */
typedef struct {
    s16 mdlId;
    s16 shadowId;
    s16 timer;
    Vec pos;
    Vec vel;
    Vec rot;
    Vec rotVel;
} M322Debris;

/* Puff (0x37000A) and shatter burst (0x37000B) effect slots. */
typedef struct {
    s16 mdlId;
    s16 timer;
    s16 maxFrames;
    float motScale;
    Vec pos;
} M322Effect;

/* Orbiting & flash star particles (0x370003). */
typedef struct {
    s16 mdlId;
    float angle;
    float radius;
    float height;
    float scale;
} M322Star;

/* Per-block state. */
typedef struct {
    Mp3Obj *obj;
    s16 mdlId;
    s16 shadowId;
    s8 state;
    s8 collActive;
    Vec basePos;
    Vec pos;
} M322Block;

/* Per-player runtime state (stored outside obj->data so Mp3PlayerCreate owns obj->data). */
typedef struct {
    Mp3Obj *obj;
    s16 playerId;
    s16 padId;
    s8 isCpu;
    s8 cpuDiff;
    s8 knockedOut;
    s8 koDir;
    s16 koTimer;
    s16 stunTimer;
    s16 landTimer;
    s16 stompTimer;
    s8 grounded;
    s8 dropIn;
    s8 charging;
    s8 hitBlockId;      /* 1..9 when player punches underside of a block */
    float yaw;
    float speed;
    float velY;
    float chargeAngle;
    float scaleVal;
    /* CPU AI state */
    s8 aiState;
    s8 aiTargetIdx;
    s16 aiTimer;
    float aiGoalX;
    float aiGoalZ;
} M322Player;

/* Consolidated game state (zeroed cleanly in ObjectSetup so replays never leak state). */
typedef struct {
    Mp3MgFlow flow;
    s16 mainState;
    s16 mainTimer;
    s16 subState;
    s16 subTimer;
    s16 winner;         /* 0..3 player index, 4 draw, 5 undecided */
    s16 titanPlayer;    /* 0..3 or -1 */
    s16 mushBlock;      /* 0..8 or -1 */
    s16 mushOwner;      /* 0..3 or -1 */
    s16 koCount;
    s16 bgSpr;
    s16 shakeTimer;
    s16 zoomTimer;
    s16 exitRequested;
    s16 exitTimer;
    s16 bgmStarted;
    s16 titanBgmActive;
    /* Mushroom runtime */
    s16 mushMdlId;
    s16 mushShadowId;
    s8 mushVisible;
    s8 mushMoving;
    Vec mushPos;
    Vec mushVel;
    /* Debris ring cursor */
    s16 debrisCursor;
    /* Camera base & live values */
    Vec camBaseCenter;
    Vec camBaseRot;
    float camBaseZoom;
    float camBaseFov;
    /* Entities */
    M322Block blocks[M322_BLOCK_NUM];
    M322Player players[M322_PLAYER_NUM];
    M322Debris debris[M322_DEBRIS_NUM];
    M322Star stars[M322_STAR_NUM];
    M322Effect puffs[M322_PUFF_NUM];
    M322Effect bursts[M322_BURST_NUM];
} M322State;

static M322State gM322;

/* ---- Forward declarations ---- */
static void M322MainObjFunc(Mp3Obj *obj);
static void M322StageObjFunc(Mp3Obj *obj);
static void M322BlockObjFunc(Mp3Obj *obj);
static void M322PlayerObjFunc(Mp3Obj *obj);
static void M322InitBlocks(void);
static void M322InitStageEffects(void);
static void M322InitPlayers(void);

/* ---- Utility helpers ---- */
static s32 M322FxPlay(s32 mp3Se, s32 mp4Fallback)
{
    (void)mp4Fallback;
    return Mp3FXPlay(mp3Se);
}

static float M322RandFloat(float lo, float hi)
{
    float t;

    t = (float)(Mp3Rand16() & 0x7FFF) / 32767.0f;
    return lo + (hi - lo) * t;
}

static float M322WrapAngle(float deg)
{
    while (deg > 180.0f) {
        deg -= 360.0f;
    }
    while (deg < -180.0f) {
        deg += 360.0f;
    }
    return deg;
}

static float M322TurnToward(float cur, float target, float maxStep)
{
    float diff;

    diff = M322WrapAngle(target - cur);
    if (diff > maxStep) {
        diff = maxStep;
    } else if (diff < -maxStep) {
        diff = -maxStep;
    }
    return M322WrapAngle(cur + diff);
}

static void M322VibrateAll(s16 titanDur, s16 otherDur)
{
    s32 i;
    s16 dur;

    for (i = 0; i < M322_PLAYER_NUM; i++) {
        if (gM322.players[i].isCpu) {
            continue;
        }
        dur = (i == gM322.titanPlayer) ? titanDur : otherDur;
        if (dur > 0) {
            omVibrate(i, dur, 4, 2);
        }
    }
}

/* ---- Effects helpers ---- */
static void M322SpawnPuff(s32 slot, float x, float y, float z, float scale)
{
    M322Effect *fx;

    if (slot < 0 || slot >= M322_PUFF_NUM) {
        return;
    }
    fx = &gM322.puffs[slot];
    fx->pos.x = x;
    fx->pos.y = y;
    fx->pos.z = z;
    fx->timer = 1;
    fx->maxFrames = 26;
    fx->motScale = 3.0f;
    if (fx->mdlId >= 0) {
        Hu3DModelPosSet(fx->mdlId, x, y, z);
        Hu3DModelRotSet(fx->mdlId, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(fx->mdlId, scale, scale, scale);
        Hu3DMotionSpeedSet(fx->mdlId, 0.0f);
        Hu3DMotionTimeSet(fx->mdlId, 0.0f);
        Mp3ModelDispSet(fx->mdlId, TRUE);
    }
}

static void M322SpawnBurst(s32 slot, float x, float y, float z)
{
    M322Effect *fx;

    if (slot < 0 || slot >= M322_BURST_NUM) {
        return;
    }
    fx = &gM322.bursts[slot];
    fx->pos.x = x;
    fx->pos.y = y;
    fx->pos.z = z;
    fx->timer = 1;
    fx->maxFrames = 45;
    fx->motScale = 3.8f;
    if (fx->mdlId >= 0) {
        Hu3DModelPosSet(fx->mdlId, x, y, z);
        Hu3DModelRotSet(fx->mdlId, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(fx->mdlId, 1.0f, 1.0f, 1.0f);
        Hu3DMotionSpeedSet(fx->mdlId, 0.0f);
        Hu3DMotionTimeSet(fx->mdlId, 0.0f);
        Mp3ModelDispSet(fx->mdlId, TRUE);
    }
}

static void M322SpawnBlockDebris(float x, float y, float z)
{
    s32 k;
    s32 idx;
    float ang;
    float spd;
    M322Debris *d;

    for (k = 0; k < 4; k++) {
        idx = gM322.debrisCursor;
        gM322.debrisCursor = (s16)((gM322.debrisCursor + 1) % M322_DEBRIS_NUM);
        d = &gM322.debris[idx];
        ang = (float)k * 90.0f + M322RandFloat(-30.0f, 30.0f);
        spd = M322RandFloat(9.0f, 17.0f);
        d->pos.x = x + Mp3Sind(ang) * 18.0f;
        d->pos.y = y + M322RandFloat(-10.0f, 20.0f);
        d->pos.z = z + Mp3Cosd(ang) * 18.0f;
        d->vel.x = Mp3Sind(ang) * spd;
        d->vel.y = M322RandFloat(14.0f, 28.0f);
        d->vel.z = Mp3Cosd(ang) * spd;
        d->rot.x = M322RandFloat(0.0f, 360.0f);
        d->rot.y = M322RandFloat(0.0f, 360.0f);
        d->rot.z = M322RandFloat(0.0f, 360.0f);
        d->rotVel.x = M322RandFloat(-24.0f, 24.0f);
        d->rotVel.y = M322RandFloat(-24.0f, 24.0f);
        d->rotVel.z = M322RandFloat(-24.0f, 24.0f);
        d->timer = 13;
        if (d->mdlId >= 0) {
            Hu3DModelPosSet(d->mdlId, d->pos.x, d->pos.y, d->pos.z);
            Hu3DModelScaleSet(d->mdlId, 0.75f, 0.75f, 0.75f);
            Mp3ModelDispSet(d->mdlId, TRUE);
        }
        if (d->shadowId >= 0) {
            Hu3DModelPosSet(d->shadowId, d->pos.x, 1.5f, d->pos.z);
            Hu3DModelScaleSet(d->shadowId, 0.45f, 0.45f, 0.45f);
            Mp3ModelDispSet(d->shadowId, TRUE);
        }
    }
}

static void M322UpdateEffects(void)
{
    s32 i;
    M322Debris *d;
    M322Effect *fx;
    float s;

    /* Update flying block debris (gravity -5.0, floor bounce * -0.3, 13-frame life). */
    for (i = 0; i < M322_DEBRIS_NUM; i++) {
        d = &gM322.debris[i];
        if (d->timer <= 0) {
            continue;
        }
        d->pos.x += d->vel.x;
        d->pos.y += d->vel.y;
        d->pos.z += d->vel.z;
        d->vel.y -= 5.0f;
        if (d->pos.y < 15.0f) {
            d->pos.y = 15.0f;
            d->vel.y = -d->vel.y * 0.3f;
            d->vel.x *= 0.75f;
            d->vel.z *= 0.75f;
        }
        d->rot.x += d->rotVel.x;
        d->rot.y += d->rotVel.y;
        d->rot.z += d->rotVel.z;
        d->timer--;
        if (d->timer <= 0) {
            if (d->mdlId >= 0) {
                Mp3ModelDispSet(d->mdlId, FALSE);
            }
            if (d->shadowId >= 0) {
                Mp3ModelDispSet(d->shadowId, FALSE);
            }
        } else {
            s = (d->timer < 4) ? ((float)d->timer * 0.18f) : 0.75f;
            if (d->mdlId >= 0) {
                Hu3DModelPosSet(d->mdlId, d->pos.x, d->pos.y, d->pos.z);
                Hu3DModelRotSet(d->mdlId, d->rot.x, d->rot.y, d->rot.z);
                Hu3DModelScaleSet(d->mdlId, s, s, s);
            }
            if (d->shadowId >= 0) {
                Hu3DModelPosSet(d->shadowId, d->pos.x, 1.5f, d->pos.z);
                Hu3DModelScaleSet(d->shadowId, s * 0.6f, s * 0.6f, s * 0.6f);
            }
        }
    }

    /* Update puff animations (0x37000A, mot_max_time = 78). */
    for (i = 0; i < M322_PUFF_NUM; i++) {
        fx = &gM322.puffs[i];
        if (fx->timer <= 0) {
            continue;
        }
        if (fx->mdlId >= 0) {
            float t = (float)(fx->timer - 1) * fx->motScale;
            if (t > 77.0f) {
                t = 77.0f;
            }
            Hu3DMotionTimeSet(fx->mdlId, t);
        }
        fx->timer++;
        if (fx->timer > fx->maxFrames) {
            fx->timer = 0;
            if (fx->mdlId >= 0) {
                Mp3ModelDispSet(fx->mdlId, FALSE);
            }
        }
    }

    /* Update shatter burst animations (0x37000B, mot_max_time = 178). */
    for (i = 0; i < M322_BURST_NUM; i++) {
        fx = &gM322.bursts[i];
        if (fx->timer <= 0) {
            continue;
        }
        if (fx->mdlId >= 0) {
            float t = (float)(fx->timer - 1) * fx->motScale;
            if (t > 177.0f) {
                t = 177.0f;
            }
            Hu3DMotionTimeSet(fx->mdlId, t);
        }
        fx->timer++;
        if (fx->timer > fx->maxFrames) {
            fx->timer = 0;
            if (fx->mdlId >= 0) {
                Mp3ModelDispSet(fx->mdlId, FALSE);
            }
        }
    }
}

static void M322HideStars(void)
{
    s32 i;

    for (i = 0; i < M322_STAR_NUM; i++) {
        if (gM322.stars[i].mdlId >= 0) {
            Mp3ModelDispSet(gM322.stars[i].mdlId, FALSE);
        }
    }
}

/* ---- Block helpers ---- */
static void M322SetBlockVisible(s32 b, s32 visible)
{
    if (b < 0 || b >= M322_BLOCK_NUM) {
        return;
    }
    if (gM322.blocks[b].mdlId >= 0) {
        Mp3ModelDispSet(gM322.blocks[b].mdlId, visible);
    }
    if (gM322.blocks[b].shadowId >= 0) {
        Mp3ModelDispSet(gM322.blocks[b].shadowId, visible);
    }
}

static void M322SpawnAllBlocks(void)
{
    s32 i;
    s32 firstMush;
    s32 secondMush;

    for (i = 0; i < M322_BLOCK_NUM; i++) {
        gM322.blocks[i].state = M322_BLK_EMPTY;
        gM322.blocks[i].collActive = 1;
        gM322.blocks[i].pos = gM322.blocks[i].basePos;
        if (gM322.blocks[i].obj != NULL) {
            gM322.blocks[i].obj->trans = gM322.blocks[i].pos;
        }
        M322SetBlockVisible(i, TRUE);
    }

    /* MP3 Toadstool Titan marks TWO distinct random blocks as mushroom holders
     * (re-rolling if hit in first 3 frames; hitting either reveals the mushroom).
     */
    firstMush = Mp3Rand16() % M322_BLOCK_NUM;
    secondMush = (firstMush + 1 + (Mp3Rand16() % (M322_BLOCK_NUM - 1))) % M322_BLOCK_NUM;
    gM322.blocks[firstMush].state = M322_BLK_MUSHROOM;
    gM322.blocks[secondMush].state = M322_BLK_MUSHROOM;
    gM322.mushBlock = -1;
    gM322.mushOwner = -1;
}

static void M322HideAllBlocks(void)
{
    s32 i;

    for (i = 0; i < M322_BLOCK_NUM; i++) {
        gM322.blocks[i].state = M322_BLK_GONE;
        gM322.blocks[i].collActive = 0;
        M322SetBlockVisible(i, FALSE);
    }
}

/* ---- Camera & 2D ATB Background (exact N64 eye/target + shake + winner zoom) ---- */
static void M322UpdateCamera(void)
{
    Vec center;
    float fov;
    float bgX;
    float bgY;
    float bgZoom;
    float ang;
    float mag;
    float shakeX;
    float shakeY;

    center = gM322.camBaseCenter;
    fov = gM322.camBaseFov;
    bgX = 160.0f;
    bgY = 120.0f;
    bgZoom = 1.0f;

    /* Winner zoom-in during celebration (mainState == 4, frames 30..49). */
    if (gM322.mainState == M322_MAIN_WIN_CELEB && gM322.winner >= 0 && gM322.winner < M322_PLAYER_NUM) {
        if (gM322.zoomTimer > 0) {
            float t;
            float ease;
            M322Player *wp;

            wp = &gM322.players[gM322.winner];
            t = (float)gM322.zoomTimer / 20.0f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            ease = t * t * (3.0f - 2.0f * t);
            center.x = gM322.camBaseCenter.x + (wp->obj->trans.x - gM322.camBaseCenter.x) * (0.55f * ease);
            center.y = gM322.camBaseCenter.y + ((wp->obj->trans.y + 65.0f) - gM322.camBaseCenter.y) * (0.45f * ease);
            center.z = gM322.camBaseCenter.z + (wp->obj->trans.z - gM322.camBaseCenter.z) * (0.55f * ease);
            fov = gM322.camBaseFov - 11.5f * ease;
            bgZoom = 1.0f + 0.35f * ease;
            bgX = 160.0f - (wp->obj->trans.x * 0.08f) * ease;
            bgY = 120.0f - (wp->obj->trans.z * 0.05f) * ease;
        }
    }

    /* Titan wall-crash screen shake (13-frame countdown from func_8010BD2C / func_8010B510). */
    if (gM322.shakeTimer > 0) {
        ang = (float)(gM322.shakeTimer * 95) + M322RandFloat(-15.0f, 15.0f);
        mag = (float)gM322.shakeTimer * 0.55f;
        shakeX = Mp3Cosd(ang) * mag;
        shakeY = Mp3Sind(ang) * mag;
        center.x += shakeX * 3.5f;
        center.y += shakeY * 3.5f;
        bgX += shakeX;
        bgY += shakeY;
        gM322.shakeTimer--;
    }

    Mp3Center = center;
    Mp3CRot = gM322.camBaseRot;
    Mp3CZoom = gM322.camBaseZoom;
    Mp3CamPerspectiveSet(0, fov, 800.0f, 2750.0f);

    if (gM322.bgSpr >= 0) {
        Mp3SprPosSet(gM322.bgSpr, bgX, bgY);
        HuSprScaleSet(gM322.bgSpr, 0, 1.8f * bgZoom, 2.0f * bgZoom);
    }
}

/* ---- CPU AI (faithful 4-difficulty AI from func_8010BD2C) ---- */
static float M322PointToRayDistSq(float px, float pz, float ox, float oz, float dx, float dz)
{
    float rx;
    float rz;
    float proj;
    float cx;
    float cz;

    rx = px - ox;
    rz = pz - oz;
    proj = rx * dx + rz * dz;
    if (proj < 0.0f) {
        proj = 0.0f;
    }
    cx = ox + dx * proj;
    cz = oz + dz * proj;
    rx = px - cx;
    rz = pz - cz;
    return rx * rx + rz * rz;
}

static void M322RunCpuAi(M322Player *p)
{
    const M322AiParam *prm;
    float gx;
    float gz;
    float dx;
    float dz;
    float dist;
    float stkMag;
    s8 sx;
    s8 sy;
    u16 btn;
    s32 i;
    s32 bestIdx;
    float bestScore;

    prm = &m322_aiParams[p->cpuDiff & 3];
    btn = 0;
    sx = 0;
    sy = 0;

    if (p->knockedOut || p->dropIn || gM322.mainState != M322_MAIN_PLAY) {
        Mp3PadStkX[p->padId] = 0;
        Mp3PadStkY[p->padId] = 0;
        Mp3PadBtn[p->padId] = 0;
        Mp3PadBtnDown[p->padId] = 0;
        return;
    }

    if (p->aiTimer > 0) {
        p->aiTimer--;
    }

    /* Mode 1: Block Hunt (subState == 1) */
    if (gM322.subState == M322_SUB_BLOCK_HUNT) {
        if (p->aiTargetIdx < 0 || p->aiTargetIdx >= M322_BLOCK_NUM ||
            gM322.blocks[p->aiTargetIdx].state == M322_BLK_GONE || p->aiTimer <= 0) {
            bestIdx = -1;
            bestScore = 1e12f;
            for (i = 0; i < M322_BLOCK_NUM; i++) {
                float bdx;
                float bdz;
                float d2;

                if (gM322.blocks[i].state == M322_BLK_GONE) {
                    continue;
                }
                bdx = gM322.blocks[i].basePos.x - p->obj->trans.x;
                bdz = gM322.blocks[i].basePos.z - p->obj->trans.z;
                d2 = bdx * bdx + bdz * bdz + M322RandFloat(0.0f, prm->targetJitter * prm->targetJitter * 4.0f);
                if (d2 < bestScore) {
                    bestScore = d2;
                    bestIdx = i;
                }
            }
            p->aiTargetIdx = (s8)bestIdx;
            p->aiTimer = (s16)(15 + prm->reactDelay * 2 + (Mp3Rand16() % 18));
            if (bestIdx >= 0) {
                p->aiGoalX = gM322.blocks[bestIdx].basePos.x + M322RandFloat(-prm->targetJitter * 0.4f, prm->targetJitter * 0.4f);
                p->aiGoalZ = gM322.blocks[bestIdx].basePos.z + M322RandFloat(-prm->targetJitter * 0.4f, prm->targetJitter * 0.4f);
            }
        }
        if (p->aiTargetIdx >= 0 && gM322.blocks[p->aiTargetIdx].state != M322_BLK_GONE) {
            gx = p->aiGoalX;
            gz = p->aiGoalZ;
            dx = gx - p->obj->trans.x;
            dz = gz - p->obj->trans.z;
            dist = sqrtf(dx * dx + dz * dz);
            if (dist > 18.0f) {
                stkMag = 80.0f * prm->speedScale;
                sx = (s8)((dx / dist) * stkMag);
                sy = (s8)((-dz / dist) * stkMag);
            }
            /* Jump under the block when aligned. */
            if (dist < 48.0f && p->grounded) {
                if ((Mp3Rand16() % 100) < prm->jumpBlockChance) {
                    btn |= MP3_A_BUTTON;
                }
            }
        }
    }
    /* Mode 2: Mushroom Chase (subState == 2) */
    else if (gM322.subState == M322_SUB_MUSHROOM) {
        if (gM322.mushVisible) {
            dx = gM322.mushPos.x - p->obj->trans.x;
            dz = gM322.mushPos.z - p->obj->trans.z;
            dist = sqrtf(dx * dx + dz * dz);
            if (dist > 10.0f) {
                stkMag = 80.0f * prm->speedScale;
                sx = (s8)((dx / dist) * stkMag);
                sy = (s8)((-dz / dist) * stkMag);
            }
            if (dist < 110.0f && gM322.mushPos.y > 110.0f && p->grounded) {
                if ((Mp3Rand16() % 100) < prm->jumpBlockChance) {
                    btn |= MP3_A_BUTTON;
                }
            }
        }
    }
    /* Mode 3: Titan Rampage (subState == 5) */
    else if (gM322.subState == M322_SUB_RAMPAGE) {
        if (p->playerId == gM322.titanPlayer) {
            /* Titan AI: pick closest active survivor and charge straight at them. */
            if (p->stunTimer > 0) {
                sx = 0;
                sy = 0;
            } else {
                bestIdx = -1;
                bestScore = 1e12f;
                for (i = 0; i < M322_PLAYER_NUM; i++) {
                    float tdx;
                    float tdz;
                    float d2;

                    if (i == p->playerId || gM322.players[i].knockedOut) {
                        continue;
                    }
                    tdx = gM322.players[i].obj->trans.x - p->obj->trans.x;
                    tdz = gM322.players[i].obj->trans.z - p->obj->trans.z;
                    d2 = tdx * tdx + tdz * tdz;
                    if (d2 < bestScore) {
                        bestScore = d2;
                        bestIdx = i;
                    }
                }
                if (bestIdx >= 0) {
                    M322Player *tgt = &gM322.players[bestIdx];
                    float lead = (p->cpuDiff >= 2) ? 6.0f : 0.0f;
                    gx = tgt->obj->trans.x + Mp3Sind(tgt->yaw) * tgt->speed * lead;
                    gz = tgt->obj->trans.z + Mp3Cosd(tgt->yaw) * tgt->speed * lead;
                    dx = gx - p->obj->trans.x;
                    dz = gz - p->obj->trans.z;
                    dist = sqrtf(dx * dx + dz * dz);
                    if (dist > 5.0f) {
                        stkMag = 80.0f * prm->speedScale;
                        sx = (s8)((dx / dist) * stkMag);
                        sy = (s8)((-dz / dist) * stkMag);
                    }
                }
            }
        } else if (gM322.titanPlayer >= 0) {
            /* Evade Titan AI: score 4 arena corners away from Titan & Titan's charge ray,
             * plus 6-frame forward collision lookahead jump-dodge!
             */
            M322Player *titan = &gM322.players[gM322.titanPlayer];
            float tdx = Mp3Sind(titan->charging ? titan->chargeAngle : titan->yaw);
            float tdz = Mp3Cosd(titan->charging ? titan->chargeAngle : titan->yaw);
            s32 frame;

            if (p->aiTimer <= 0) {
                bestIdx = 0;
                bestScore = -1e12f;
                for (i = 0; i < 4; i++) {
                    float cdx = m322_cornerX[i] - titan->obj->trans.x;
                    float cdz = m322_cornerZ[i] - titan->obj->trans.z;
                    float distTitan = sqrtf(cdx * cdx + cdz * cdz);
                    float rayDist = sqrtf(M322PointToRayDistSq(
                        m322_cornerX[i], m322_cornerZ[i],
                        titan->obj->trans.x, titan->obj->trans.z,
                        tdx, tdz));
                    float selfDx = m322_cornerX[i] - p->obj->trans.x;
                    float selfDz = m322_cornerZ[i] - p->obj->trans.z;
                    float selfDist = sqrtf(selfDx * selfDx + selfDz * selfDz);
                    float score = distTitan * 0.7f + rayDist * 1.4f - selfDist * 0.25f + M322RandFloat(0.0f, prm->targetJitter);

                    if (score > bestScore) {
                        bestScore = score;
                        bestIdx = i;
                    }
                }
                p->aiGoalX = m322_cornerX[bestIdx];
                p->aiGoalZ = m322_cornerZ[bestIdx];
                p->aiTimer = (s16)(6 + prm->reactDelay * 2);
            }

            dx = p->aiGoalX - p->obj->trans.x;
            dz = p->aiGoalZ - p->obj->trans.z;
            dist = sqrtf(dx * dx + dz * dz);
            if (dist > 20.0f) {
                stkMag = 80.0f * prm->speedScale;
                sx = (s8)((dx / dist) * stkMag);
                sy = (s8)((-dz / dist) * stkMag);
            }

            /* 6-frame forward collision lookahead jump-dodge (func_8010BD2C). */
            if (p->grounded && titan->stunTimer <= 0) {
                for (frame = 1; frame <= 6; frame++) {
                    float fpx = p->obj->trans.x + Mp3Sind(p->yaw) * p->speed * (float)frame;
                    float fpz = p->obj->trans.z + Mp3Cosd(p->yaw) * p->speed * (float)frame;
                    float ftx = titan->obj->trans.x + tdx * titan->speed * (float)frame;
                    float ftz = titan->obj->trans.z + tdz * titan->speed * (float)frame;
                    float ldx = fpx - ftx;
                    float ldz = fpz - ftz;

                    if ((ldx * ldx + ldz * ldz) < M322_TITAN_HIT_DSQ) {
                        if ((Mp3Rand16() % 100) < prm->dodgeChance) {
                            btn |= MP3_A_BUTTON;
                        }
                        break;
                    }
                }
            }
        }
    }

    Mp3PadStkX[p->padId] = sx;
    Mp3PadStkY[p->padId] = sy;
    Mp3PadBtnDown[p->padId] = (u16)(btn & ~Mp3PadBtn[p->padId]);
    Mp3PadBtn[p->padId] = btn;
}

/* ---- Player update (physics, Titan charge, block punch, KO launch) ---- */
static void M322PlayerObjFunc(Mp3Obj *obj)
{
    M322Player *p;
    s32 i;
    s32 b;
    s32 isTitan;
    s32 canControl;
    float stkX;
    float stkY;
    float mag;
    float targetYaw;
    float maxSpd;
    float grav;
    float moveX;
    float moveZ;
    float shScale;
    u16 btnDown;

    p = &gM322.players[obj->work[0]];
    isTitan = (p->playerId == gM322.titanPlayer && gM322.subState == M322_SUB_RAMPAGE) ? 1 : 0;

    /* Knocked-out spinout trajectory (func_80107360 lines 4423-4571). */
    if (p->knockedOut) {
        if (p->koTimer > 0 && p->koTimer <= 60) {
            float rise;

            if (p->koTimer == 15) {
                Mp3PlayerVoice(p->playerId, 0x287);
            }
            if (p->koTimer <= 13) {
                rise = 15.0f + (1.0f - (float)p->koTimer / 13.0f) * 65.0f;
            } else {
                rise = 15.0f;
            }
            obj->trans.x += (p->koDir < 0) ? -30.0f : 30.0f;
            obj->trans.y += rise;
            obj->rot.y = M322WrapAngle(obj->rot.y + 33.0f);
            obj->rot.z = M322WrapAngle(obj->rot.z + 33.0f);
            Mp3PlayerMotionSet(obj, M322_MOT_KNOCKED);
            if (obj->model[1] >= 0) {
                Mp3ModelDispSet(obj->model[1], FALSE);
            }
            p->koTimer++;
            if (p->koTimer > 60) {
                Mp3ModelDispSet(obj->model[0], FALSE);
            }
        }
        Mp3PlayerUpdate(obj);
        return;
    }

    /* Initial corner drop-in from y = 800 -> y = 0. */
    if (p->dropIn) {
        p->velY -= M322_GRAV_NORMAL;
        obj->trans.y += p->velY;
        if (obj->trans.y <= 0.0f) {
            obj->trans.y = 0.0f;
            p->velY = 0.0f;
            p->dropIn = 0;
            p->grounded = 1;
            p->landTimer = 8;
            Mp3PlayerMotionSet(obj, M322_MOT_LAND);
            Mp3CharFX(p->playerId, M322_SE_CHAR_LAND);
        } else {
            Mp3PlayerMotionSet(obj, M322_MOT_JUMP);
        }
        obj->rot.y = p->yaw;
        obj->scale.x = obj->scale.y = obj->scale.z = p->scaleVal;
        if (obj->model[1] >= 0) {
            shScale = 1.0f - (obj->trans.y / 1200.0f);
            if (shScale < 0.35f) {
                shScale = 0.35f;
            }
            Hu3DModelPosSet(obj->model[1], obj->trans.x, 1.0f, obj->trans.z);
            Hu3DModelScaleSet(obj->model[1], shScale, shScale, shScale);
        }
        Mp3PlayerUpdate(obj);
        return;
    }

    /* Run CPU AI before reading pads. */
    if (p->isCpu) {
        M322RunCpuAi(p);
    }

    /* Freeze controls during pre-start, taunt/grow/shrink (for Titan), and endgame. */
    canControl = 0;
    if (gM322.mainState == M322_MAIN_PLAY) {
        if (gM322.subState == M322_SUB_BLOCK_HUNT || gM322.subState == M322_SUB_MUSHROOM ||
            gM322.subState == M322_SUB_RAMPAGE || gM322.subState == M322_SUB_RESPAWN) {
            canControl = 1;
        } else if ((gM322.subState == M322_SUB_TAUNT || gM322.subState == M322_SUB_GROW ||
                    gM322.subState == M322_SUB_SHRINK) && p->playerId != gM322.titanPlayer) {
            canControl = 1;
        }
    }

    stkX = 0.0f;
    stkY = 0.0f;
    btnDown = 0;
    if (canControl) {
        stkX = (float)Mp3PadStkX[p->padId];
        stkY = (float)Mp3PadStkY[p->padId];
        btnDown = Mp3PadBtnDown[p->padId];
        if (isTitan) {
            /* Titan cannot jump. */
            btnDown = 0;
        }
    }

    maxSpd = isTitan ? M322_SPEED_TITAN : M322_SPEED_NORMAL;
    grav = isTitan ? M322_GRAV_TITAN : M322_GRAV_NORMAL;

    /* Titan wall-crash recoil stun. */
    if (p->stunTimer > 0) {
        p->stunTimer--;
        p->speed *= 0.85f;
        obj->trans.x += Mp3Sind(p->chargeAngle) * p->speed;
        obj->trans.z += Mp3Cosd(p->chargeAngle) * p->speed;
        Mp3PlayerMotionSet(obj, M322_MOT_RECOIL);
    } else if (isTitan) {
        /* Exact Toadstool Titan charge-lock mechanic (func_8010BD2C lines 8912-9540):
         * Once Titan exceeds speed > 9.0f, locks into a straight-line charge with very
         * slight steering until crashing into an arena wall (+-400, +-350).
         */
        mag = sqrtf(stkX * stkX + stkY * stkY);
        if (!p->charging) {
            if (mag > 12.0f) {
                targetYaw = Mp3Atan2d(stkX, -stkY);
                p->yaw = M322TurnToward(p->yaw, targetYaw, 26.0f);
                p->speed += 3.5f;
                if (p->speed > maxSpd) {
                    p->speed = maxSpd;
                }
                if (p->speed > 9.0f) {
                    p->charging = 1;
                    p->chargeAngle = p->yaw;
                    p->stompTimer = 0;
                }
            } else {
                p->speed *= 0.72f;
                if (p->speed < 0.5f) {
                    p->speed = 0.0f;
                }
            }
        } else {
            /* Locked charge with slight steering (approx +-2.2 deg/frame). */
            if (mag > 15.0f) {
                targetYaw = Mp3Atan2d(stkX, -stkY);
                p->chargeAngle = M322TurnToward(p->chargeAngle, targetYaw, 2.2f);
            }
            p->yaw = p->chargeAngle;
            p->speed += 3.0f;
            if (p->speed > maxSpd) {
                p->speed = maxSpd;
            }
            p->stompTimer++;
            if (p->stompTimer >= 17) {
                p->stompTimer = 0;
                Mp3CharFX(p->playerId, M322_SE_CHAR_LAND);
            }
        }

        moveX = Mp3Sind(p->yaw) * p->speed;
        moveZ = Mp3Cosd(p->yaw) * p->speed;
        obj->trans.x += moveX;
        obj->trans.z += moveZ;

        /* Wall impact detection while charging! */
        if (obj->trans.x <= -M322_WALL_X || obj->trans.x >= M322_WALL_X ||
            obj->trans.z <= -M322_WALL_Z || obj->trans.z >= M322_WALL_Z) {
            if (obj->trans.x < -M322_WALL_X) {
                obj->trans.x = -M322_WALL_X;
            } else if (obj->trans.x > M322_WALL_X) {
                obj->trans.x = M322_WALL_X;
            }
            if (obj->trans.z < -M322_WALL_Z) {
                obj->trans.z = -M322_WALL_Z;
            } else if (obj->trans.z > M322_WALL_Z) {
                obj->trans.z = M322_WALL_Z;
            }
            if (p->charging) {
                p->charging = 0;
                p->speed = -9.0f;
                p->stunTimer = 18;
                gM322.shakeTimer = 13;
                M322FxPlay(M322_SE_WALL_CRASH, 37);
                M322VibrateAll(20, 10);
                Mp3PlayerMotionSet(obj, M322_MOT_RECOIL);
            }
        }
    } else {
        /* Normal small-player movement and jumping. */
        mag = sqrtf(stkX * stkX + stkY * stkY);
        if (mag > 10.0f) {
            float desiredSpd;

            if (mag > 80.0f) {
                mag = 80.0f;
            }
            targetYaw = Mp3Atan2d(stkX, -stkY);
            p->yaw = M322TurnToward(p->yaw, targetYaw, 32.0f);
            desiredSpd = (mag / 80.0f) * maxSpd;
            if (p->speed < desiredSpd) {
                p->speed += 3.5f;
                if (p->speed > desiredSpd) {
                    p->speed = desiredSpd;
                }
            } else {
                p->speed -= 3.5f;
                if (p->speed < desiredSpd) {
                    p->speed = desiredSpd;
                }
            }
        } else {
            p->speed *= 0.65f;
            if (p->speed < 0.4f) {
                p->speed = 0.0f;
            }
        }

        moveX = Mp3Sind(p->yaw) * p->speed;
        moveZ = Mp3Cosd(p->yaw) * p->speed;
        obj->trans.x += moveX;
        obj->trans.z += moveZ;

        /* Clamp inside arena walls. */
        if (obj->trans.x < -M322_WALL_X) {
            obj->trans.x = -M322_WALL_X;
        } else if (obj->trans.x > M322_WALL_X) {
            obj->trans.x = M322_WALL_X;
        }
        if (obj->trans.z < -M322_WALL_Z) {
            obj->trans.z = -M322_WALL_Z;
        } else if (obj->trans.z > M322_WALL_Z) {
            obj->trans.z = M322_WALL_Z;
        }

        /* Jump on A button press. */
        if ((btnDown & MP3_A_BUTTON) && p->grounded) {
            p->velY = M322_JUMP_VEL;
            p->grounded = 0;
            p->landTimer = 0;
            Mp3PlayerMotionSet(obj, M322_MOT_JUMP);
            Mp3CharFX(p->playerId, M322_SE_CHAR_JUMP);
        }
    }

    /* Vertical gravity and floor collision. */
    if (!p->grounded || p->velY != 0.0f) {
        float prevY = obj->trans.y;

        obj->trans.y += p->velY;
        p->velY -= grav;

        /* Check overhead ? block underside punch when rising. */
        if (p->velY > -8.0f && !isTitan && gM322.subState == M322_SUB_BLOCK_HUNT) {
            for (b = 0; b < M322_BLOCK_NUM; b++) {
                float bdx;
                float bdz;
                float zMax;

                if (!gM322.blocks[b].collActive || gM322.blocks[b].state == M322_BLK_GONE) {
                    continue;
                }
                bdx = obj->trans.x - gM322.blocks[b].pos.x;
                bdz = obj->trans.z - gM322.blocks[b].pos.z;
                if (bdx < 0.0f) {
                    bdx = -bdx;
                }
                zMax = (b == 4 || b == 5) ? 120.0f : M322_BLOCK_HALF;
                if (bdx < (M322_BLOCK_HALF + 22.0f) &&
                    bdz > -(M322_BLOCK_HALF + 22.0f) && bdz < (zMax + 22.0f)) {
                    if (prevY < 260.0f && obj->trans.y >= 225.0f) {
                        p->hitBlockId = (s8)(b + 1);
                        p->velY = -10.0f;
                        obj->trans.y = 225.0f;
                        break;
                    }
                }
            }
        }

        if (obj->trans.y <= 0.0f) {
            obj->trans.y = 0.0f;
            p->velY = 0.0f;
            p->grounded = 1;
            p->landTimer = 5;
            Mp3CharFX(p->playerId, M322_SE_CHAR_LAND);
        }
    }

    /* Soft player-to-player push apart (small players only). */
    if (!isTitan && gM322.mainState == M322_MAIN_PLAY) {
        for (i = 0; i < M322_PLAYER_NUM; i++) {
            float pdx;
            float pdz;
            float pdist;
            float push;
            M322Player *other;

            if (i == p->playerId) {
                continue;
            }
            other = &gM322.players[i];
            if (other->knockedOut || other->dropIn) {
                continue;
            }
            if (i == gM322.titanPlayer && gM322.subState == M322_SUB_RAMPAGE) {
                continue;
            }
            if (ABS((s32)(obj->trans.y - other->obj->trans.y)) > 90) {
                continue;
            }
            pdx = obj->trans.x - other->obj->trans.x;
            pdz = obj->trans.z - other->obj->trans.z;
            pdist = sqrtf(pdx * pdx + pdz * pdz);
            if (pdist > 0.1f && pdist < 76.0f) {
                push = (76.0f - pdist) * 0.25f;
                obj->trans.x += (pdx / pdist) * push;
                obj->trans.z += (pdz / pdist) * push;
            }
        }
    }

    /* Animation state selection during active play. */
    if (gM322.mainState == M322_MAIN_PLAY) {
        if (p->playerId == gM322.titanPlayer && gM322.subState == M322_SUB_TAUNT) {
            if (gM322.subTimer < 46) {
                Mp3PlayerMotionSet(obj, M322_MOT_TAUNT);
            } else {
                Mp3PlayerMotionSet(obj, M322_MOT_IDLE);
            }
        } else if (p->stunTimer > 0) {
            Mp3PlayerMotionSet(obj, M322_MOT_RECOIL);
        } else if (!p->grounded) {
            Mp3PlayerMotionSet(obj, M322_MOT_JUMP);
        } else if (p->landTimer > 0) {
            p->landTimer--;
            Mp3PlayerMotionSet(obj, M322_MOT_LAND);
        } else if (p->speed > 7.0f) {
            Mp3PlayerMotionSet(obj, M322_MOT_RUN);
        } else if (p->speed > 1.0f) {
            Mp3PlayerMotionSet(obj, M322_MOT_WALK);
        } else {
            Mp3PlayerMotionSet(obj, M322_MOT_IDLE);
        }
    } else if (gM322.mainState == M322_MAIN_WIN_CELEB && gM322.subState == M322_SUB_END) {
        /* Smoothly turn winner to face camera. */
        if (p->playerId == gM322.winner) {
            p->yaw = M322TurnToward(p->yaw, 0.0f, 12.0f);
        }
    } else if (gM322.mainState < M322_MAIN_PLAY) {
        Mp3PlayerMotionSet(obj, M322_MOT_IDLE);
    }

    obj->rot.y = p->yaw;
    obj->scale.x = obj->scale.y = obj->scale.z = p->scaleVal;

    /* Ground shadow tracks player on floor y = 1.0f and scales with Titan size & jump height. */
    if (obj->model[1] >= 0) {
        shScale = p->scaleVal * (1.0f - obj->trans.y / 900.0f);
        if (shScale < 0.35f) {
            shScale = 0.35f;
        }
        Hu3DModelPosSet(obj->model[1], obj->trans.x, 1.0f, obj->trans.z);
        Hu3DModelScaleSet(obj->model[1], shScale, shScale, shScale);
        Mp3ModelDispSet(obj->model[1], TRUE);
    }

    Mp3PlayerUpdate(obj);
}

/* ---- Block object tick (keeps model & floor shadow synchronized) ---- */
static void M322BlockObjFunc(Mp3Obj *obj)
{
    M322Block *blk;

    blk = &gM322.blocks[obj->work[0]];
    obj->trans = blk->pos;
    if (blk->shadowId >= 0) {
        Hu3DModelPosSet(blk->shadowId, blk->pos.x, 1.0f, blk->pos.z);
    }
}

/* ---- Stage & Game Logic State Machine (faithful func_80107360) ---- */
static void M322StageObjFunc(Mp3Obj *obj)
{
    s32 i;
    s32 startP;
    s32 b;
    s32 bestP;
    float bestDist;
    M322Player *p;
    M322Player *titan;

    (void)obj;
    M322UpdateEffects();

    switch (gM322.subState) {
        case M322_SUB_INTRO:
            /* Wait 47 frames during drop-in & START before spawning the first 9 blocks. */
            if (gM322.mainState == M322_MAIN_PLAY || gM322.subTimer >= 47) {
                gM322.subState = M322_SUB_RESPAWN;
                gM322.subTimer = 0;
            } else {
                gM322.subTimer++;
            }
            break;

        case M322_SUB_BLOCK_HUNT:
            /* Check players in randomized start order for hitting a block from underneath. */
            startP = Mp3Rand16() & 3;
            for (i = 0; i < M322_PLAYER_NUM; i++) {
                s32 pi = (startP + i) & 3;
                p = &gM322.players[pi];
                if (p->knockedOut || p->hitBlockId == 0) {
                    continue;
                }
                b = p->hitBlockId - 1;
                p->hitBlockId = 0;
                if (b < 0 || b >= M322_BLOCK_NUM || gM322.blocks[b].state == M322_BLK_GONE) {
                    continue;
                }

                /* Anti-frame-0-luck check (func_80107360 lines 2616-2664):
                 * if a mushroom block is hit in the first 3 frames, relocate it to another empty block.
                 */
                if (gM322.blocks[b].state == M322_BLK_MUSHROOM && gM322.subTimer < 4) {
                    s32 k;
                    for (k = 0; k < M322_BLOCK_NUM; k++) {
                        s32 alt = (b + 1 + k) % M322_BLOCK_NUM;
                        if (gM322.blocks[alt].state == M322_BLK_EMPTY) {
                            gM322.blocks[alt].state = M322_BLK_MUSHROOM;
                            gM322.blocks[b].state = M322_BLK_EMPTY;
                            break;
                        }
                    }
                }

                if (gM322.blocks[b].state == M322_BLK_EMPTY) {
                    /* Empty block shatters into 4 debris pieces + impact burst. */
                    gM322.blocks[b].state = M322_BLK_GONE;
                    gM322.blocks[b].collActive = 0;
                    M322SetBlockVisible(b, FALSE);
                    M322FxPlay(M322_SE_SHATTER, 38);
                    M322SpawnBurst(b, gM322.blocks[b].pos.x, gM322.blocks[b].pos.y, gM322.blocks[b].pos.z);
                    M322SpawnBlockDebris(gM322.blocks[b].pos.x, gM322.blocks[b].pos.y, gM322.blocks[b].pos.z);
                } else if (gM322.blocks[b].state == M322_BLK_MUSHROOM) {
                    /* Mushroom found! Clear the backup mushroom marker and advance to subState 2. */
                    s32 k;
                    for (k = 0; k < M322_BLOCK_NUM; k++) {
                        if (gM322.blocks[k].state == M322_BLK_MUSHROOM) {
                            gM322.blocks[k].state = M322_BLK_EMPTY;
                        }
                    }
                    gM322.blocks[b].state = M322_BLK_HIT_MUSH;
                    gM322.mushBlock = (s16)b;
                    gM322.mushOwner = (s16)pi;
                    gM322.subState = M322_SUB_MUSHROOM;
                    gM322.subTimer = 0;
                    M322FxPlay(M322_SE_SHATTER, 6);
                    break;
                }
            }
            if (gM322.subState == M322_SUB_BLOCK_HUNT) {
                gM322.subTimer++;
            }
            break;

        case M322_SUB_MUSHROOM:
            /* 0..6: hit block bounces up 25 units. */
            if (gM322.mushBlock >= 0 && gM322.subTimer <= 6) {
                float t = (float)gM322.subTimer / 6.0f;
                float u = 2.0f * t - 1.0f;
                gM322.blocks[gM322.mushBlock].pos.y = M322_BLOCK_Y + (1.0f - u * u) * 25.0f;
            } else if (gM322.mushBlock >= 0 && gM322.subTimer == 7) {
                gM322.blocks[gM322.mushBlock].pos.y = M322_BLOCK_Y;
            }

            /* 12..34: Power Mushroom rises smoothly out of the hit block. */
            if (gM322.subTimer == 12 && gM322.mushBlock >= 0) {
                gM322.mushVisible = 1;
                gM322.mushMoving = 0;
                gM322.mushPos.x = gM322.blocks[gM322.mushBlock].basePos.x;
                gM322.mushPos.y = M322_BLOCK_Y + 12.5f;
                gM322.mushPos.z = gM322.blocks[gM322.mushBlock].basePos.z - 25.0f;
                if (gM322.mushMdlId >= 0) {
                    Hu3DModelScaleSet(gM322.mushMdlId, M322_BLOCK_SCALE, M322_BLOCK_SCALE, M322_BLOCK_SCALE);
                    Hu3DModelRotSet(gM322.mushMdlId, -23.0f, 0.0f, 0.0f);
                    Mp3ModelDispSet(gM322.mushMdlId, TRUE);
                }
                if (gM322.mushShadowId >= 0) {
                    Mp3ModelDispSet(gM322.mushShadowId, TRUE);
                }
                M322FxPlay(M322_SE_MUSH_POP, 6);
            }
            if (gM322.subTimer >= 12 && gM322.subTimer <= 34 && gM322.mushBlock >= 0) {
                float t = (float)(gM322.subTimer - 12) / 22.0f;
                gM322.mushPos.y = M322_BLOCK_Y + 12.5f + 75.0f * t;
            }

            /* Frame 35: Puff out all remaining blocks. */
            if (gM322.subTimer == 35) {
                for (b = 0; b < M322_BLOCK_NUM; b++) {
                    if (gM322.blocks[b].state != M322_BLK_GONE) {
                        M322SpawnPuff(b, gM322.blocks[b].pos.x, gM322.blocks[b].pos.y, gM322.blocks[b].pos.z, 1.0f);
                    }
                }
                M322FxPlay(M322_SE_PUFF, 3);
            }
            if (gM322.subTimer == 42) {
                for (b = 0; b < M322_BLOCK_NUM; b++) {
                    gM322.blocks[b].collActive = 0;
                }
            }
            if (gM322.subTimer == 45) {
                float ang;

                M322HideAllBlocks();
                ang = M322RandFloat(0.0f, 360.0f);
                gM322.mushMoving = 1;
                gM322.mushVel.x = Mp3Sind(ang) * 7.0f;
                gM322.mushVel.y = 6.0f;
                gM322.mushVel.z = Mp3Cosd(ang) * 7.0f;
            }

            /* Bouncing mushroom movement and pickup check (frame 45+). */
            if (gM322.mushMoving) {
                gM322.mushPos.x += gM322.mushVel.x;
                gM322.mushPos.y += gM322.mushVel.y;
                gM322.mushPos.z += gM322.mushVel.z;
                gM322.mushVel.y -= 3.0f;

                if (gM322.mushPos.y <= 50.0f) {
                    gM322.mushPos.y = 50.0f;
                    gM322.mushVel.y = 22.0f;
                }
                if (gM322.mushPos.x < -M322_MUSH_WALL_X) {
                    gM322.mushPos.x = -M322_MUSH_WALL_X;
                    gM322.mushVel.x = -gM322.mushVel.x;
                } else if (gM322.mushPos.x > M322_MUSH_WALL_X) {
                    gM322.mushPos.x = M322_MUSH_WALL_X;
                    gM322.mushVel.x = -gM322.mushVel.x;
                }
                if (gM322.mushPos.z < -M322_MUSH_WALL_Z) {
                    gM322.mushPos.z = -M322_MUSH_WALL_Z;
                    gM322.mushVel.z = -gM322.mushVel.z;
                } else if (gM322.mushPos.z > M322_MUSH_WALL_Z) {
                    gM322.mushPos.z = M322_MUSH_WALL_Z;
                    gM322.mushVel.z = -gM322.mushVel.z;
                }

                /* Nearest active player within 100 units grabs the mushroom! */
                if (gM322.mainState == M322_MAIN_PLAY) {
                    bestP = -1;
                    bestDist = 100.0f;
                    for (i = 0; i < M322_PLAYER_NUM; i++) {
                        float dx;
                        float dy;
                        float dz;
                        float d;

                        p = &gM322.players[i];
                        if (p->knockedOut) {
                            continue;
                        }
                        dx = p->obj->trans.x - gM322.mushPos.x;
                        dy = (p->obj->trans.y + 75.0f - gM322.mushPos.y) / 1.75f;
                        dz = p->obj->trans.z - gM322.mushPos.z;
                        d = sqrtf(dx * dx + dy * dy + dz * dz);
                        if (d <= bestDist) {
                            bestDist = d;
                            bestP = i;
                        }
                    }
                    if (bestP >= 0) {
                        gM322.titanPlayer = (s16)bestP;
                        gM322.mushVisible = 0;
                        gM322.mushMoving = 0;
                        if (gM322.mushMdlId >= 0) {
                            Mp3ModelDispSet(gM322.mushMdlId, FALSE);
                        }
                        if (gM322.mushShadowId >= 0) {
                            Mp3ModelDispSet(gM322.mushShadowId, FALSE);
                        }
                        M322SpawnPuff(9, gM322.mushPos.x, gM322.mushPos.y, gM322.mushPos.z, 0.85f);
                        gM322.subState = M322_SUB_TAUNT;
                        gM322.subTimer = 0;
                        break;
                    }
                }
            }

            /* Sync mushroom model & shadow. */
            if (gM322.mushVisible) {
                if (gM322.mushMdlId >= 0) {
                    Hu3DModelPosSet(gM322.mushMdlId, gM322.mushPos.x, gM322.mushPos.y, gM322.mushPos.z);
                }
                if (gM322.mushShadowId >= 0) {
                    float sh = 0.9f - (gM322.mushPos.y / 900.0f);
                    if (sh < 0.35f) {
                        sh = 0.35f;
                    }
                    Hu3DModelPosSet(gM322.mushShadowId, gM322.mushPos.x, 1.0f, gM322.mushPos.z);
                    Hu3DModelScaleSet(gM322.mushShadowId, sh, sh, sh);
                }
            }

            gM322.subTimer++;
            if (gM322.subTimer > 46 && gM322.subState == M322_SUB_MUSHROOM) {
                /* Hold at 46 while mushroom keeps bouncing until grabbed. */
                gM322.subTimer = 46;
            }
            break;

        case M322_SUB_TAUNT:
            /* 55-frame power-up taunt with 5 swirling stars + 1 big star flash (0x370003). */
            titan = &gM322.players[gM322.titanPlayer];
            if (gM322.subTimer == 0) {
                titan->speed = 0.0f;
                titan->charging = 0;
                titan->stunTimer = 0;
                titan->yaw = 0.0f;
                if (gM322.mainState == M322_MAIN_PLAY) {
                    Mp3JinglePlay(M322_BGM_MUSH_GRAB);
                    gM322.titanBgmActive = 1;
                }
                M322FxPlay(M322_SE_MUSH_GRAB, 40);
                for (i = 0; i < 5; i++) {
                    gM322.stars[i].angle = (float)i * 72.0f;
                    gM322.stars[i].radius = 120.0f;
                    gM322.stars[i].height = 40.0f + (float)i * 18.0f;
                    gM322.stars[i].scale = 0.65f;
                    if (gM322.stars[i].mdlId >= 0) {
                        Mp3ModelDispSet(gM322.stars[i].mdlId, TRUE);
                    }
                }
                if (gM322.stars[5].mdlId >= 0) {
                    Mp3ModelDispSet(gM322.stars[5].mdlId, FALSE);
                }
            }

            if (gM322.subTimer < 38) {
                float t = (float)gM322.subTimer / 38.0f;
                for (i = 0; i < 5; i++) {
                    float a = gM322.stars[i].angle + (float)gM322.subTimer * 18.0f;
                    float r = 120.0f * (1.0f - t);
                    float y = titan->obj->trans.y + 45.0f + (float)i * 15.0f + t * 55.0f;
                    float s = 0.65f * (1.0f - 0.5f * t);
                    if (gM322.stars[i].mdlId >= 0) {
                        Hu3DModelPosSet(gM322.stars[i].mdlId,
                            titan->obj->trans.x + Mp3Sind(a) * r, y,
                            titan->obj->trans.z + Mp3Cosd(a) * r);
                        Hu3DModelRotSet(gM322.stars[i].mdlId, -23.0f, 0.0f, a * 2.0f);
                        Hu3DModelScaleSet(gM322.stars[i].mdlId, s, s, s);
                    }
                }
            } else {
                float t = (float)(gM322.subTimer - 38) / 17.0f;
                float s = (1.0f - t) * 2.0f;
                for (i = 0; i < 5; i++) {
                    if (gM322.stars[i].mdlId >= 0) {
                        Mp3ModelDispSet(gM322.stars[i].mdlId, FALSE);
                    }
                }
                if (gM322.stars[5].mdlId >= 0) {
                    if (s > 0.05f) {
                        Hu3DModelPosSet(gM322.stars[5].mdlId,
                            titan->obj->trans.x, titan->obj->trans.y + 95.0f, titan->obj->trans.z + 25.0f);
                        Hu3DModelRotSet(gM322.stars[5].mdlId, -23.0f, 0.0f, (float)gM322.subTimer * 15.0f);
                        Hu3DModelScaleSet(gM322.stars[5].mdlId, s, s, s);
                        Mp3ModelDispSet(gM322.stars[5].mdlId, TRUE);
                    } else {
                        Mp3ModelDispSet(gM322.stars[5].mdlId, FALSE);
                    }
                }
            }

            gM322.subTimer++;
            if (gM322.subTimer >= 55) {
                M322HideStars();
                gM322.subState = M322_SUB_GROW;
                gM322.subTimer = 0;
            }
            break;

        case M322_SUB_GROW:
            /* 35-frame growth blink (1.0..1.5 then 1.5..2.0, locks at 2.0). */
            titan = &gM322.players[gM322.titanPlayer];
            if (gM322.subTimer == 3) {
                M322FxPlay(M322_SE_GROW, 36);
                M322VibrateAll(16, 0);
            }
            if (gM322.subTimer < 12) {
                titan->scaleVal = m322_blinkTbl[gM322.subTimer & 15] ? 1.5f : 1.0f;
            } else if (gM322.subTimer < 24) {
                titan->scaleVal = m322_blinkTbl[gM322.subTimer & 15] ? 2.0f : 1.5f;
            } else {
                titan->scaleVal = 2.0f;
            }
            gM322.subTimer++;
            if (gM322.subTimer >= 35) {
                titan->scaleVal = 2.0f;
                titan->charging = 0;
                titan->stunTimer = 0;
                gM322.subState = M322_SUB_RAMPAGE;
                gM322.subTimer = 0;
                /* Play Titan chase BGM if match is still in active play (matches ovl 0x16 disasm). */
                if (gM322.mainState == M322_MAIN_PLAY) {
                    Mp3SeqPlay(M322_BGM_TITAN);
                    gM322.titanBgmActive = 1;
                }
            }
            break;

        case M322_SUB_RAMPAGE:
            /* 150-frame (5.0 sec) Titan Rampage! Knock out small players within 150 units & py < 270. */
            titan = &gM322.players[gM322.titanPlayer];
            if (gM322.mainState == M322_MAIN_PLAY) {
                for (i = 0; i < M322_PLAYER_NUM; i++) {
                    float dx;
                    float dy;
                    float dz;
                    float dsq;

                    if (i == gM322.titanPlayer) {
                        continue;
                    }
                    p = &gM322.players[i];
                    if (p->knockedOut) {
                        continue;
                    }
                    dx = p->obj->trans.x - titan->obj->trans.x;
                    dy = (p->obj->trans.y - titan->obj->trans.y) * 0.5f;
                    dz = p->obj->trans.z - titan->obj->trans.z;
                    dsq = dx * dx + dy * dy + dz * dz;
                    if (dsq < M322_TITAN_HIT_DSQ && p->obj->trans.y < M322_TITAN_DODGE_Y) {
                        p->knockedOut = 1;
                        p->koTimer = 1;
                        p->koDir = (p->obj->trans.x < titan->obj->trans.x) ? -1 : 1;
                        p->speed = 0.0f;
                        p->velY = 0.0f;
                        gM322.koCount++;
                        M322FxPlay(M322_SE_KO_HIT, 38);
                        if (!p->isCpu) {
                            omVibrate(i, 20, 4, 2);
                        }
                        if (!titan->isCpu) {
                            omVibrate(gM322.titanPlayer, 10, 4, 2);
                        }
                        if (gM322.koCount >= (M322_PLAYER_NUM - 1)) {
                            gM322.winner = gM322.titanPlayer;
                            if (gM322.subTimer < 120) {
                                gM322.subTimer = 120;
                            }
                        }
                    }
                }
            }

            gM322.subTimer++;
            if (gM322.subTimer >= 150) {
                titan->charging = 0;
                titan->stunTimer = 0;
                titan->speed = 0.0f;
                if (gM322.mainState == M322_MAIN_PLAY) {
                    Mp3SeqFadeOut(20);
                }
                gM322.subState = M322_SUB_SHRINK;
                gM322.subTimer = 0;
            }
            break;

        case M322_SUB_SHRINK:
            /* 13-frame shrink blink (2.0..1.5 then 1.5..1.0 -> 1.0). */
            titan = &gM322.players[gM322.titanPlayer];
            if (gM322.subTimer == 1) {
                M322FxPlay(M322_SE_SHRINK, 5);
            }
            if (gM322.subTimer < 6) {
                titan->scaleVal = m322_blinkTbl[gM322.subTimer & 15] ? 1.5f : 2.0f;
            } else if (gM322.subTimer < 12) {
                titan->scaleVal = m322_blinkTbl[gM322.subTimer & 15] ? 1.0f : 1.5f;
            } else {
                titan->scaleVal = 1.0f;
            }
            gM322.subTimer++;
            if (gM322.subTimer >= 13) {
                titan->scaleVal = 1.0f;
                gM322.titanPlayer = -1;
                if (gM322.mainState == M322_MAIN_PLAY) {
                    gM322.subState = M322_SUB_RESPAWN;
                    gM322.subTimer = 0;
                } else {
                    gM322.subState = M322_SUB_END;
                    gM322.subTimer = 0;
                }
            }
            break;

        case M322_SUB_RESPAWN:
            /* 10-frame block respawn wave with puffs on all 9 block slots. */
            if (gM322.subTimer == 1) {
                for (b = 0; b < M322_BLOCK_NUM; b++) {
                    M322SpawnPuff(b, gM322.blocks[b].basePos.x, M322_BLOCK_Y, gM322.blocks[b].basePos.z, 1.0f);
                }
                M322FxPlay(M322_SE_PUFF, 3);
                if (gM322.titanBgmActive && gM322.mainState == M322_MAIN_PLAY) {
                    Mp3SeqPlay(M322_BGM_NORMAL);
                    gM322.titanBgmActive = 0;
                }
            }
            gM322.subTimer++;
            if (gM322.subTimer >= 10) {
                M322SpawnAllBlocks();
                gM322.subState = M322_SUB_BLOCK_HUNT;
                gM322.subTimer = 0;
            }
            break;

        case M322_SUB_END:
        default:
            break;
    }
}

/* ---- Main flow & exit controller (faithful func_80105E50 & func_801060AC) ---- */
static void M322MainObjFunc(Mp3Obj *obj)
{
    u8 flowState;
    s32 i;

    (void)obj;

    /* Pause-menu quit request handling. */
    if (Mp3ExitRequested() && !gM322.exitRequested) {
        gM322.exitRequested = 1;
        gM322.exitTimer = 0;
        Mp3SeqFadeOut(20);
        Mp3FXAllFadeOut(20);
        WipeCreateOut(0, 20);
    }
    if (gM322.exitRequested) {
        gM322.exitTimer++;
        if (gM322.exitTimer >= 22 && WipeStatGet() == 0) {
            Mp3OvlReturnEx();
        }
        M322UpdateCamera();
        return;
    }

    flowState = Mp3MgFlowMain();

    switch (gM322.mainState) {
        case M322_MAIN_WAIT_WIPE:
            if (flowState == 1) {
                gM322.mainState = M322_MAIN_START;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_START:
            if (gM322.mainTimer == 61 && !gM322.bgmStarted) {
                Mp3SeqPlay(M322_BGM_NORMAL);
                gM322.bgmStarted = 1;
            }
            gM322.mainTimer++;
            if (flowState == 2) {
                if (!gM322.bgmStarted) {
                    Mp3SeqPlay(M322_BGM_NORMAL);
                    gM322.bgmStarted = 1;
                }
                gM322.mainState = M322_MAIN_PLAY;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_PLAY:
            if (gM322.winner != 5) {
                /* Last survivor won! */
                gM322.mainState = M322_MAIN_WIN_TRANS;
                gM322.mainTimer = 0;
            } else if (flowState == 3) {
                /* 60-second timer expired -> DRAW! */
                gM322.winner = 4;
                if (gM322.subState == M322_SUB_RAMPAGE) {
                    gM322.subTimer = 150;
                } else if (gM322.subState != M322_SUB_SHRINK) {
                    M322HideStars();
                    if (gM322.titanPlayer >= 0 && gM322.titanPlayer < M322_PLAYER_NUM) {
                        gM322.players[gM322.titanPlayer].scaleVal = 1.0f;
                        gM322.titanPlayer = -1;
                    }
                    gM322.subState = M322_SUB_END;
                }
                gM322.mainState = M322_MAIN_DRAW_TRANS;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_WIN_TRANS:
            if (gM322.mainTimer == 0) {
                gM322.flow.unk06 = 0; /* single winner */
                gM322.flow.unk18 = (s8)gM322.winner;
                if (gM322.winner >= 0 && gM322.winner < M322_PLAYER_NUM) {
                    GwPlayer[gM322.winner].bonusCoin = 10;
                }
                if (flowState != 3) {
                    Mp3MgFlowNext();
                }
            }
            if (gM322.mainTimer == 2) {
                Mp3MgFlowResultDelaySet(30);
            }
            gM322.mainTimer++;
            if (flowState == 4) {
                gM322.mainState = M322_MAIN_WIN_CELEB;
                gM322.mainTimer = 0;
                gM322.zoomTimer = 0;
            }
            break;

        case M322_MAIN_WIN_CELEB:
            if (gM322.subState == M322_SUB_END) {
                if (gM322.mainTimer == 29 && gM322.winner >= 0 && gM322.winner < M322_PLAYER_NUM) {
                    s32 winMot = (Mp3Rand16() & 1) ? M322_MOT_WIN1 : M322_MOT_WIN2;
                    Mp3PlayerMotionSet(gM322.players[gM322.winner].obj, winMot);
                    Mp3PlayerVoice(gM322.winner, 0x290);
                }
                if (gM322.mainTimer >= 30 && gM322.zoomTimer < 20) {
                    gM322.zoomTimer++;
                }
                gM322.mainTimer++;
            }
            if (flowState == 5) {
                gM322.mainState = M322_MAIN_EXIT;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_DRAW_TRANS:
            if (gM322.mainTimer == 0) {
                gM322.flow.unk06 = 4;  /* DRAW */
                gM322.flow.unk22 = 90; /* finishWait */
                gM322.flow.unk24 = 144;/* endWait */
                Mp3SeqFadeOut(40);
            }
            gM322.mainTimer++;
            if (flowState == 4) {
                for (i = 0; i < M322_PLAYER_NUM; i++) {
                    if (!gM322.players[i].knockedOut) {
                        gM322.players[i].yaw = 0.0f;
                        Mp3PlayerMotionSet(gM322.players[i].obj, M322_MOT_LOSE);
                    }
                }
                gM322.mainState = M322_MAIN_DRAW_CELEB;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_DRAW_CELEB:
            gM322.mainTimer++;
            if (flowState == 5) {
                gM322.mainState = M322_MAIN_EXIT;
                gM322.mainTimer = 0;
            }
            break;

        case M322_MAIN_EXIT:
            if (gM322.mainTimer == 1) {
                Mp3SeqFadeOut(20);
                Mp3FXAllFadeOut(20);
                WipeCreateOut(0, 20);
            }
            gM322.mainTimer++;
            if (gM322.mainTimer >= 32 && WipeStatGet() == 0) {
                Mp3OvlReturnEx();
            }
            break;
    }

    M322UpdateCamera();
}

/* ---- Entity creation ---- */
static void M322InitBlocks(void)
{
    s32 i;
    s16 baseBlockMdl;
    s16 baseShadowMdl;
    Mp3Obj *obj;

    baseBlockMdl = Mp3ModelLoad(0x370000);
    baseShadowMdl = Mp3ModelLoad(0x370001);

    for (i = 0; i < M322_BLOCK_NUM; i++) {
        obj = Mp3AddObj(200, 2, 0, -1, M322BlockObjFunc);
        obj->work[0] = i;
        gM322.blocks[i].obj = obj;
        gM322.blocks[i].basePos.x = m322_blockBaseX[i] * 1.11f;
        gM322.blocks[i].basePos.y = M322_BLOCK_Y;
        gM322.blocks[i].basePos.z = m322_blockBaseZ[i] * 1.11f + 20.0f;
        gM322.blocks[i].pos = gM322.blocks[i].basePos;
        gM322.blocks[i].state = M322_BLK_GONE;
        gM322.blocks[i].collActive = 0;

        gM322.blocks[i].mdlId = (i == 0) ? baseBlockMdl : Mp3ModelLink(baseBlockMdl);
        gM322.blocks[i].shadowId = (i == 0) ? baseShadowMdl : Mp3ModelLink(baseShadowMdl);

        obj->model[0] = gM322.blocks[i].mdlId;
        obj->model[1] = gM322.blocks[i].shadowId;
        obj->trans = gM322.blocks[i].pos;
        obj->scale.x = obj->scale.y = obj->scale.z = M322_BLOCK_SCALE;

        if (gM322.blocks[i].shadowId >= 0) {
            Hu3DModelPosSet(gM322.blocks[i].shadowId, gM322.blocks[i].pos.x, 1.0f, gM322.blocks[i].pos.z);
            Hu3DModelScaleSet(gM322.blocks[i].shadowId, M322_BLOCK_SCALE, M322_BLOCK_SCALE, M322_BLOCK_SCALE);
        }
        M322SetBlockVisible(i, FALSE);
    }
}

static void M322InitStageEffects(void)
{
    s32 i;
    s16 baseStarMdl;
    s16 basePuffMdl;
    s16 baseBurstMdl;
    s16 baseShadowMdl;
    s16 debrisBaseMdls[6];

    /* Power Mushroom (0x370002) + ground shadow (0x000000). */
    gM322.mushMdlId = Mp3ModelLoad(0x370002);
    baseShadowMdl = Mp3ModelLoad(0x000000);
    gM322.mushShadowId = baseShadowMdl;
    if (gM322.mushMdlId >= 0) {
        Mp3ModelDispSet(gM322.mushMdlId, FALSE);
    }
    if (gM322.mushShadowId >= 0) {
        Mp3ModelDispSet(gM322.mushShadowId, FALSE);
    }

    /* 6 growth stars (0x370003). */
    baseStarMdl = Mp3ModelLoad(0x370003);
    for (i = 0; i < M322_STAR_NUM; i++) {
        gM322.stars[i].mdlId = (i == 0) ? baseStarMdl : Mp3ModelLink(baseStarMdl);
        if (gM322.stars[i].mdlId >= 0) {
            Mp3ModelDispSet(gM322.stars[i].mdlId, FALSE);
        }
    }

    /* 6 block debris variants (0x370004..0x370009) across 14 pool slots + ground shadows. */
    for (i = 0; i < 6; i++) {
        debrisBaseMdls[i] = Mp3ModelLoad(0x370004 + i);
    }
    for (i = 0; i < M322_DEBRIS_NUM; i++) {
        s32 variant = i % 6;
        gM322.debris[i].mdlId = (i < 6) ? debrisBaseMdls[variant] : Mp3ModelLink(debrisBaseMdls[variant]);
        gM322.debris[i].shadowId = Mp3ModelLink(baseShadowMdl);
        gM322.debris[i].timer = 0;
        if (gM322.debris[i].mdlId >= 0) {
            Mp3ModelDispSet(gM322.debris[i].mdlId, FALSE);
        }
        if (gM322.debris[i].shadowId >= 0) {
            Mp3ModelDispSet(gM322.debris[i].shadowId, FALSE);
        }
    }

    /* 10 puff effects (0x37000A). */
    basePuffMdl = Mp3ModelLoad(0x37000A);
    for (i = 0; i < M322_PUFF_NUM; i++) {
        gM322.puffs[i].mdlId = (i == 0) ? basePuffMdl : Mp3ModelLink(basePuffMdl);
        gM322.puffs[i].timer = 0;
        if (gM322.puffs[i].mdlId >= 0) {
            Hu3DMotionSpeedSet(gM322.puffs[i].mdlId, 0.0f);
            Mp3ModelDispSet(gM322.puffs[i].mdlId, FALSE);
        }
    }

    /* 9 block shatter burst effects (0x37000B). */
    baseBurstMdl = Mp3ModelLoad(0x37000B);
    for (i = 0; i < M322_BURST_NUM; i++) {
        gM322.bursts[i].mdlId = (i == 0) ? baseBurstMdl : Mp3ModelLink(baseBurstMdl);
        gM322.bursts[i].timer = 0;
        if (gM322.bursts[i].mdlId >= 0) {
            Hu3DMotionSpeedSet(gM322.bursts[i].mdlId, 0.0f);
            Mp3ModelDispSet(gM322.bursts[i].mdlId, FALSE);
        }
    }

    Mp3AddObj(150, 0, 0, -1, M322StageObjFunc);
}

static void M322InitPlayers(void)
{
    s32 i;
    s32 j;
    s32 tmp;
    s32 perm[M322_PLAYER_NUM];
    Mp3Obj *obj;
    M322Player *p;

    /* Fisher-Yates shuffle of corner spawns (func_8010B99C). */
    for (i = 0; i < M322_PLAYER_NUM; i++) {
        perm[i] = i;
    }
    for (i = M322_PLAYER_NUM - 1; i > 0; i--) {
        j = Mp3Rand16() % (i + 1);
        tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }

    for (i = 0; i < M322_PLAYER_NUM; i++) {
        obj = Mp3AddObj(300, 2, 40, -1, M322PlayerObjFunc);
        obj->work[0] = i;
        D_800EC598_minigame[i] = obj;
        Mp3PlayerCreate(obj, i, Mp3ModelDataNum(0x000000));

        /* Register motions (loopStart = 0 loops, 999 holds last frame).
         * Register fallback MP4-mapped moves first for 0x20/0x25 so every rig always has a valid pose.
         */
        Mp3PlayerMotionRegister(obj, M322_MOT_IDLE,    0x00, 0);
        Mp3PlayerMotionRegister(obj, M322_MOT_WALK,    0x01, 0);
        Mp3PlayerMotionRegister(obj, M322_MOT_RUN,     0x02, 0);
        Mp3PlayerMotionRegister(obj, M322_MOT_JUMP,    0x04, 19);
        Mp3PlayerMotionRegister(obj, M322_MOT_PUNCH,   0x06, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_TAUNT,   0x30, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_TAUNT,   0x25, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_WIN1,    0x2F, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_WIN2,    0x30, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_LOSE,    0x3A, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_KNOCKED, 0x1A, 0);
        Mp3PlayerMotionRegister(obj, M322_MOT_LAND,    0x1F, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_RECOIL,  0x1A, 999);
        Mp3PlayerMotionRegister(obj, M322_MOT_RECOIL,  0x20, 999);

        p = &gM322.players[i];
        p->obj = obj;
        p->playerId = (s16)i;
        p->padId = (s16)(GwPlayer[i].pad & 3);
        p->isCpu = (s8)((GwPlayer[i].stat & PLAYER_IS_CPU) ? 1 : 0);
        p->cpuDiff = (s8)(GwPlayer[i].cpu_difficulty & 3);
        p->knockedOut = 0;
        p->koDir = 1;
        p->koTimer = 0;
        p->stunTimer = 0;
        p->landTimer = 0;
        p->stompTimer = 0;
        p->grounded = 0;
        p->dropIn = 1;
        p->charging = 0;
        p->hitBlockId = 0;
        p->yaw = 0.0f;
        p->speed = 0.0f;
        p->velY = 0.0f;
        p->chargeAngle = 0.0f;
        p->scaleVal = 1.0f;
        p->aiState = 0;
        p->aiTargetIdx = -1;
        p->aiTimer = (s16)(i * 3);
        p->aiGoalX = 0.0f;
        p->aiGoalZ = 0.0f;

        obj->trans.x = m322_spawnX[perm[i]];
        obj->trans.y = 800.0f;
        obj->trans.z = m322_spawnZ[perm[i]];
        obj->rot.x = 0.0f;
        obj->rot.y = 0.0f;
        obj->rot.z = 0.0f;
        obj->scale.x = obj->scale.y = obj->scale.z = 1.0f;
        Mp3PlayerMotionSet(obj, M322_MOT_JUMP);
    }
}

/* ---- REL Entry Point (MP3 ovl_16 ObjectSetup) ---- */
void ObjectSetup(void)
{
    Mp3GameSetup(MP3_KIND_4P, DATADIR_M322, m322_mp3Data,
        (s32)(sizeof(m322_mp3Data) / sizeof(m322_mp3Data[0])));

    /* Reset ALL static globals cleanly so replays never carry stale state. */
    memset(&gM322, 0, sizeof(gM322));
    gM322.winner = 5;
    gM322.titanPlayer = -1;
    gM322.mushBlock = -1;
    gM322.mushOwner = -1;
    gM322.bgSpr = -1;
    gM322.mushMdlId = -1;
    gM322.mushShadowId = -1;

    /* Exact N64 camera (func_8010B510):
     * eye = (0, 868, 1561), target = (0, -100, -485), fov = 32.5, near = 800, far = 2750.
     * CZoom = sqrt(968^2 + 2046^2) = 2263.4354, CRot.x = -atan2d(968, 2046) = -25.3193.
     */
    gM322.camBaseCenter.x = 0.0f;
    gM322.camBaseCenter.y = -100.0f;
    gM322.camBaseCenter.z = -485.0f;
    gM322.camBaseRot.x = -25.3193f;
    gM322.camBaseRot.y = 0.0f;
    gM322.camBaseRot.z = 0.0f;
    gM322.camBaseZoom = 2263.4354f;
    gM322.camBaseFov = 32.5f;

    Mp3InitObjMan(48);
    Mp3LightSet(0.0f, 73.0f, 95.0f);
    Mp3CameraInit(gM322.camBaseFov, 800.0f, 2750.0f);
    Mp3Center = gM322.camBaseCenter;
    Mp3CRot = gM322.camBaseRot;
    Mp3CZoom = gM322.camBaseZoom;

    /* 2D pre-rendered 320x240 arena background (0x37000C, packed as ATB). */
    gM322.bgSpr = Mp3SprCreate(Mp3ModelDataNum(0x37000C), 0x7FFF, TRUE);
    if (gM322.bgSpr >= 0) {
        Mp3SprPosSet(gM322.bgSpr, 160.0f, 120.0f);
        Mp3SprDispSet(gM322.bgSpr, TRUE);
    }

    M322InitBlocks();
    M322InitStageEffects();
    M322InitPlayers();

    /* Exact Mp3MgFlow settings from func_801059A0 (4P, 60-second countdown, timer shown from start). */
    gM322.flow.unk01 = MP3_KIND_4P; /* kind = 0 (4-Player) */
    gM322.flow.unk02 = 1;           /* timeDir = count down */
    gM322.flow.unk03 = 2;           /* timeMode = timer shown from start */
    gM322.flow.unk04 = 0;           /* newRecord = 0 */
    gM322.flow.unk05 = 0;           /* scoreBox = 0 */
    gM322.flow.unk1C = 45;          /* startWait = 45 (0x2D) */
    gM322.flow.unk1E = 1800;        /* time = 1800 (60 sec @ 30 Hz) */
    gM322.flow.unk20 = -1;          /* timeMax = -1 */
    gM322.flow.unk22 = 60;          /* finishWait = 60 (0x3C) */
    gM322.flow.unk24 = 165;         /* endWait = 165 (0xA5) */
    Mp3MgFlowInit(&gM322.flow);

    Mp3AddObj(100, 0, 0, -1, M322MainObjFunc);
    WipeCreateIn(0xFF, 20);
}
