/* Shared N64 minigame player library on MP4 characters (heroes, N64 skins,
 * guests, customs) with per-game retargeted motion archives, cross-rig prop
 * hooks (via game/charhook.h), sprites, and billboards. */
#include "n64mg/n64lib.h"

#define N64_PLAYER_MAX 4
#define N64_SPR_MAX    192
#define N64_BILL_MAX   8

extern s32 N64VoiceFindInternal(s32 voiceId);

/* Expanded fallback map: N64 motion ID -> MP4 mariomot motion ID */
typedef struct {
    s16 n64;
    s16 mp4;
} N64MotMap;

static const N64MotMap n64MotMap[] = {
    { 0x00, 0x00 }, /* idle */
    { 0x01, 0x01 }, /* walk slow */
    { 0x02, 0x02 }, /* walk */
    { 0x03, 0x03 }, /* run */
    { 0x04, 0x05 }, /* jump */
    { 0x05, 0x06 }, /* jump peak / fall */
    { 0x06, 0x07 }, /* punch / swing */
    { 0x07, 0x08 }, /* kick / attack */
    { 0x08, 0x09 }, /* ground pound / slam */
    { 0x09, 0x0A }, /* push */
    { 0x0A, 0x0B }, /* pull / hold */
    { 0x0B, 0x0C }, /* throw */
    { 0x1A, 0x0D }, /* knocked / hurt */
    { 0x1B, 0x0E }, /* dizzy / stunned */
    { 0x1F, 0x06 }, /* land */
    { 0x2C, 0x00 }, /* think / wait */
    { 0x2F, 0x17 }, /* win */
    { 0x30, 0x17 }, /* win cheer */
    { 0x33, 0x17 }, /* happy / celebrate */
    { 0x36, 0x18 }, /* lose */
    { 0x3A, 0x18 }, /* fall / lose */
    { 0x63, 0x0D }, /* shock / knocked */
    { 0x6C, 0x00 }, /* watch / sit */
    { -1, -1 }
};

/* Per-game motion archive base directory (game 1, 2, 3) */
static s32 n64MotDirBase[4] = {
    -1,
#ifdef N64_HAS_MP12MOT_DIRS
    DATADIR_MP1MOT0,
    DATADIR_MP2MOT0,
#else
    -1,
    -1,
#endif
    DATADIR_MP3MOT0
};

/* Per-(game, charNo) disc presence cache: 0 unknown, 1 present, 2 missing */
static s8 n64MotArcState[4][8];

/* Authentic per-game 30 Hz character motion length tables (MTNX header +0x0A) */
static const s16 n64Mp1MotLenTbl[6][158] = {
#include "mp1motlen.inc"
};

static const s16 n64Mp2MotLenTbl[6][209] = {
#include "mp2motlen.inc"
};

static const s16 n64Mp3MotLenTbl[8][64] = {
#include "../mp3/lib/mp3motlen.inc"
};

static const s16 *n64MotLenTbl;
static s32 n64MotLenChars;
static s32 n64MotLenPerChar;

static s32 N64MotLenLookup(s32 game, s32 chrN64, s32 n64Mot)
{
    s16 tlen = 0;

    if (n64Mot < 0 || chrN64 < 0) {
        return 60;
    }
    if (n64MotLenTbl != NULL && chrN64 < n64MotLenChars && n64Mot < n64MotLenPerChar) {
        tlen = n64MotLenTbl[chrN64 * n64MotLenPerChar + n64Mot];
    } else if (game == N64_GAME_MP1 && chrN64 < 6 && n64Mot < 158) {
        tlen = n64Mp1MotLenTbl[chrN64][n64Mot];
    } else if (game == N64_GAME_MP2 && chrN64 < 6 && n64Mot < 209) {
        tlen = n64Mp2MotLenTbl[chrN64][n64Mot];
    } else if (game == N64_GAME_MP3 && chrN64 < 8 && n64Mot < 64) {
        tlen = n64Mp3MotLenTbl[chrN64][n64Mot];
    }
    return (tlen > 0) ? (s32)tlen : 60;
}

void N64MotDirBaseSet(s32 game, s32 dataDirBase)
{
    if (game >= N64_GAME_MP1 && game <= N64_GAME_MP3) {
        n64MotDirBase[game] = dataDirBase;
        memset(n64MotArcState[game], 0, sizeof(n64MotArcState[game]));
    }
}

void N64MotLenTableSet(const s16 *tbl, s32 chars, s32 motsPerChar)
{
    n64MotLenTbl = tbl;
    n64MotLenChars = chars;
    n64MotLenPerChar = motsPerChar;
}

/* MP4 character -> N64 character index:
 *  - MP1 / MP2 (6 chars): 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 DK (others -> 0)
 *  - MP3 (8 chars):       0..5 same, 6 MP4 Daisy -> 7, 7 MP4 Waluigi -> 6 (guests -> 0)
 */
s32 N64CharOf(s32 mp4Char, s32 game)
{
    static const s8 mp3Tbl[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    if (mp4Char < 0 || mp4Char >= 8 || CharGuestGet((s16)mp4Char) >= 0) {
        return 0;
    }
    if (game == N64_GAME_MP3) {
        return mp3Tbl[mp4Char];
    }
    if (mp4Char < 6) {
        return mp4Char;
    }
    return 0;
}

static BOOL N64MotArcPresent(s16 chr, s32 game)
{
    const char *path;

    if (chr < 0 || chr >= 8 || game < N64_GAME_MP1 || game > N64_GAME_MP3) {
        return FALSE;
    }
    if (n64MotDirBase[game] < 0) {
        return FALSE;
    }
    if (n64MotArcState[game][chr] == 0) {
        path = CharN64MotFileGet(chr, game);
        if (path != NULL && DVDConvertPathToEntrynum((char *)path) >= 0) {
            n64MotArcState[game][chr] = 1;
        } else {
            n64MotArcState[game][chr] = 2;
        }
    }
    return n64MotArcState[game][chr] == 1;
}

typedef struct {
    N64Obj *obj;
    N64Player p;
} N64PlayerSlot;

static N64PlayerSlot n64Players[N64_PLAYER_MAX];
static s32 n64PlayerNum;

static N64Player *N64PlayerGet(N64Obj *obj)
{
    s32 i;

    for (i = 0; i < n64PlayerNum; i++) {
        if (n64Players[i].obj == obj) {
            return &n64Players[i].p;
        }
    }
    return NULL;
}

float N64CharBaseScaleGet(s32 chr);

N64Player *N64PlayerCreate(N64Obj *obj, s32 player, s32 shadowNum)
{
    N64Player *p;
    float bs;
    s32 i;

    if (obj == NULL || player < 0 || player >= 4 || n64PlayerNum >= N64_PLAYER_MAX) {
        return NULL;
    }
    n64Players[n64PlayerNum].obj = obj;
    p = &n64Players[n64PlayerNum].p;
    n64PlayerNum++;
    memset(p, 0, sizeof(N64Player));
    p->player = (s16)player;
    p->chr = GWPlayerCfg[player].character;
    p->mdlId = CharModelCreate(p->chr, 2);
    if (p->mdlId >= 0) {
        Hu3DModelAmbSet(p->mdlId, 1.0f, 1.0f, 1.0f);
        bs = N64CharBaseScaleGet(p->chr);
        Hu3DModelScaleSet(p->mdlId, bs, bs, bs);
    }
    CharModelFxFlagSet(p->chr, FALSE);
    p->shadowId = (shadowNum >= 0) ? N64ModelCreate(shadowNum) : -1;
    for (i = 0; i < N64_PLAYER_MOT_MAX; i++) {
        p->mot[i] = -1;
    }
    for (i = 0; i < N64_HOOK_MAX; i++) {
        p->propMdl[i] = -1;
    }
    p->state = -1;
    p->speed = 1.0f;
    if (obj->model != NULL) {
        if (obj->mdlcnt > 0) {
            obj->model[0] = p->mdlId;
        }
        if (obj->mdlcnt > 1) {
            obj->model[1] = p->shadowId;
        }
    }
    obj->data = p;
    return p;
}

void N64ChrMp4MotNormalizeScale(s32 chr, s16 mot)
{
    f32 bs = N64CharBaseScaleGet(chr);
    HSFMOTION *m;
    s32 i, j;

    if (bs >= 0.95f || bs <= 0.1f || mot < 0 || mot >= HU3D_MOTION_MAX) {
        return;
    }
    if (Hu3DMotion[mot].hsf == NULL || Hu3DMotion[mot].hsf->motion == NULL ||
        Hu3DMotion[mot].hsf->motion->track == NULL) {
        return;
    }
    m = Hu3DMotion[mot].hsf->motion;
    for (i = 0; i < m->numTracks; i++) {
        HSFTRACK *t = &m->track[i];
        if (t->type != HSF_TRACK_TRANSFORM || t->channel < 31U || t->channel > 33U) {
            continue;
        }
        if (t->curveType == HSF_CURVE_CONST) {
            if (t->value > bs - 0.05f && t->value < bs + 0.05f) {
                t->value = 1.0f;
            }
        } else if ((t->curveType == HSF_CURVE_STEP || t->curveType == HSF_CURVE_LINEAR) &&
                   t->data != NULL && t->numKeyframes > 0U) {
            f32 *kv = (f32 *)t->data;
            if (kv[1] > bs - 0.05f && kv[1] < bs + 0.05f) {
                for (j = 0; j < (s32)t->numKeyframes; j++) {
                    kv[j * 2 + 1] /= bs;
                }
            }
        } else if (t->curveType == HSF_CURVE_BEZIER &&
                   t->data != NULL && t->numKeyframes > 0U) {
            f32 *kv = (f32 *)t->data;
            if (kv[1] > bs - 0.05f && kv[1] < bs + 0.05f) {
                for (j = 0; j < (s32)t->numKeyframes; j++) {
                    kv[j * 4 + 1] /= bs;
                    kv[j * 4 + 2] /= bs;
                    kv[j * 4 + 3] /= bs;
                }
            }
        }
    }
}

s16 N64ChrMotionCreate(s32 chr, s32 n64Mot)
{
    const N64MotMap *m;
    s32 game = N64GameGet();
    s16 mot = -1;

    if (N64MotArcPresent((s16)chr, game)) {
        mot = CharMotionCreate((s16)chr, DATA_MAKE_NUM(n64MotDirBase[game], n64Mot) + (chr << 16));
    }
    if (mot < 0) {
        for (m = n64MotMap; m->n64 >= 0; m++) {
            if (m->n64 == n64Mot) {
                break;
            }
        }
        if (m->n64 < 0) {
            m = n64MotMap; /* fallback to idle */
        }
        mot = CharMotionCreate((s16)chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, m->mp4));
        if (mot >= 0) {
            N64ChrMp4MotNormalizeScale(chr, mot);
        }
    }
    if (mot >= 0) {
        CharMotionVoiceOnSet((s16)chr, mot, FALSE);
    }
    return mot;
}

void N64PlayerMotionRegister(N64Obj *obj, s32 state, s32 n64Mot, s32 loopStart)
{
    N64Player *p = N64PlayerGet(obj);
    const N64MotMap *m;
    s32 game = N64GameGet();
    s32 chrN64;
    s32 len = 60;

    if (p == NULL || state < 0 || state >= N64_PLAYER_MOT_MAX) {
        return;
    }
    for (m = n64MotMap; m->n64 >= 0; m++) {
        if (m->n64 == n64Mot) {
            break;
        }
    }
    chrN64 = N64CharOf(p->chr, game);
    p->mot[state] = -1;
    p->motN64[state] = 0;
    if (N64MotArcPresent(p->chr, game)) {
        p->mot[state] = CharMotionCreate(p->chr, DATA_MAKE_NUM(n64MotDirBase[game], n64Mot) + (p->chr << 16));
        if (p->mot[state] >= 0) {
            p->motN64[state] = 1;
        }
    }
    if (p->mot[state] < 0) {
        s16 mp4Mot;
        if (game == N64_GAME_MP1 && n64Mot == 0x04) {
            mp4Mot = 0x07; /* MP1 Ground Punch -> MP4 punch */
        } else if (game == N64_GAME_MP1 && n64Mot == 0x06) {
            mp4Mot = 0x08; /* MP1 Air Kick -> MP4 kick */
        } else if (game == N64_GAME_MP1 && n64Mot == 0x09) {
            mp4Mot = 0x09; /* MP1 Ground Pound -> MP4 ground pound */
        } else if (game == N64_GAME_MP1 && (n64Mot == 0x63 || n64Mot == 0x64)) {
            mp4Mot = 0x0D; /* MP1 Hurt front/back -> MP4 hurt */
        } else if (game == N64_GAME_MP2 && n64Mot == 0x03) {
            mp4Mot = 0x07; /* MP2 Ground Punch -> MP4 punch */
        } else if (game == N64_GAME_MP2 && (n64Mot == 0x1E || n64Mot == 0x1F)) {
            mp4Mot = 0x0D; /* MP2 Hurt front/back -> MP4 hurt */
        } else if (game == N64_GAME_MP2 && n64Mot == 0x31) {
            mp4Mot = 0x08; /* MP2 Air Kick -> MP4 kick */
        } else if (game == N64_GAME_MP3 && n64Mot == 0x06) {
            mp4Mot = 0x09; /* MP3 Ground Pound dive -> MP4 ground pound */
        } else if (game == N64_GAME_MP3 && (n64Mot == 0x03 || n64Mot == 0x0E)) {
            mp4Mot = 0x07; /* MP3 Ground Punch -> MP4 punch */
        } else if (game == N64_GAME_MP3 && n64Mot == 0x0F) {
            mp4Mot = 0x09; /* MP3 Ground Pound impact -> MP4 ground pound */
        } else if (game == N64_GAME_MP3 && (n64Mot == 0x20 || n64Mot == 0x21)) {
            mp4Mot = 0x0D; /* MP3 Hurt front/back -> MP4 hurt */
        } else if (game == N64_GAME_MP3 && n64Mot == 0x22) {
            mp4Mot = 0x08; /* MP3 Air Kick -> MP4 kick */
        } else {
            if (m->n64 < 0) {
                m = n64MotMap; /* graceful fallback to idle */
            }
            mp4Mot = m->mp4;
        }
        p->mot[state] = CharMotionCreate(p->chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4Mot));
        p->motN64[state] = 0;
    }
    if (p->mot[state] >= 0) {
        CharMotionVoiceOnSet(p->chr, p->mot[state], FALSE);
    }
    len = N64MotLenLookup(game, chrN64, n64Mot);
    p->motLen[state] = (s16)len;
    if (loopStart < p->motLen[state]) {
        p->motLoopStart[state] = (s16)loopStart;
        p->motLoop[state] = 1;
    } else if (loopStart <= p->motLen[state] + 4) {
        /* Hold-at-end looping motion (e.g. m250 Sneak 'n' Snore 0x84 duck/hide with loopStart==motLen==60):
         * clamp at end frame without wrapping to 0 and never mark mot_done (0xFFFF). */
        p->motLoopStart[state] = -1;
        p->motLoop[state] = 2;
    } else {
        p->motLoopStart[state] = -1;
        p->motLoop[state] = 0;
    }
    if (obj->motion != NULL && state < obj->mtncnt) {
        obj->motion[state] = p->mot[state];
    }
    if (state == 0 && p->state < 0 && p->mot[0] >= 0) {
        N64PlayerMotionSet(obj, 0);
    }
}

void N64PlayerMotionSet(N64Obj *obj, s32 state)
{
    N64Player *p = N64PlayerGet(obj);
    s16 prev;
    f32 shift;

    if (p == NULL || state < 0 || state >= N64_PLAYER_MOT_MAX || p->mot[state] < 0) {
        return;
    }
    /* Allow hurt/knockback states (0x1E/0x1F) to re-trigger cleanly on consecutive hits */
    if (p->state == state && state != 0x1E && state != 0x1F) {
        return;
    }
    prev = p->state;
    p->state = (s16)state;
    p->time = 0.0f;
    if (prev < 0) {
        shift = 0.0f;
    } else if (state == 0x1E || state == 0x1F) {
        shift = 1.0f;
    } else if (state == 5 || state == 6 || state == 8 ||
               state == 0x11 || state == 0x12 || state == 0x20 ||
               (state == 0 && (prev == 5 || prev == 6 || prev == 8 || prev == 0x11 || prev == 0x12))) {
        shift = 2.0f;
    } else {
        shift = 8.0f;
    }
    CharMotionShiftSet(p->chr, p->mot[state], 0.0f, shift,
        (p->motLoop[state] == 1) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

void N64PlayerMotionRestart(N64Obj *obj, s32 state, s32 force)
{
    N64Player *p = N64PlayerGet(obj);
    if (p != NULL && state >= 0 && state < N64_PLAYER_MOT_MAX &&
        p->state == state &&
        (force || (!p->motLoop[state] && N64PlayerMotionFinished(obj)))) {
        p->state = -1;
    }
    N64PlayerMotionSet(obj, state);
}

s32 N64PlayerMotionFinished(N64Obj *obj)
{
    N64Player *p = N64PlayerGet(obj);
    f32 end_t;
    if (p == NULL || p->state < 0 || p->state >= N64_PLAYER_MOT_MAX) {
        return 0;
    }
    if (p->motLoop[p->state]) {
        return 0;
    }
    end_t = (f32)(p->motLen[p->state] > 1 ? (p->motLen[p->state] - 1) : 1);
    return (p->time >= end_t) ? 1 : 0;
}

void N64PlayerMotionSwap(N64Obj *obj, s32 idxA, s32 idxB)
{
    N64Player *p = N64PlayerGet(obj);
    s16 tmp_s16;
    u8 tmp_u8;

    if (p == NULL || idxA < 0 || idxA >= N64_PLAYER_MOT_MAX ||
        idxB < 0 || idxB >= N64_PLAYER_MOT_MAX || idxA == idxB) {
        return;
    }
    tmp_s16 = p->mot[idxA]; p->mot[idxA] = p->mot[idxB]; p->mot[idxB] = tmp_s16;
    tmp_s16 = p->motLen[idxA]; p->motLen[idxA] = p->motLen[idxB]; p->motLen[idxB] = tmp_s16;
    tmp_s16 = p->motLoopStart[idxA]; p->motLoopStart[idxA] = p->motLoopStart[idxB]; p->motLoopStart[idxB] = tmp_s16;
    tmp_u8 = p->motLoop[idxA]; p->motLoop[idxA] = p->motLoop[idxB]; p->motLoop[idxB] = tmp_u8;
    tmp_u8 = p->motN64[idxA]; p->motN64[idxA] = p->motN64[idxB]; p->motN64[idxB] = tmp_u8;
    if (obj->motion != NULL && idxA < obj->mtncnt && idxB < obj->mtncnt) {
        tmp_s16 = obj->motion[idxA];
        obj->motion[idxA] = obj->motion[idxB];
        obj->motion[idxB] = tmp_s16;
    }
    if (p->state == idxA || p->state == idxB) {
        s32 st = p->state;
        if (p->mot[st] >= 0) {
            p->time = 0.0f;
            CharMotionShiftSet(p->chr, p->mot[st], 0.0f, 4.0f,
                (p->motLoop[st] == 1) ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
        }
    }
}

void N64PlayerUpdate(N64Obj *obj)
{
    (void)obj;
}

void N64PlayerFrameEnd(void)
{
    s32 i, len, loop;
    float scale = N64HmfFrameScaleGet();
    N64Player *p;

    for (i = 0; i < n64PlayerNum; i++) {
        p = &n64Players[i].p;
        if (p->state < 0) {
            continue;
        }
        len = p->motLen[p->state];
        loop = p->motLoopStart[p->state];
        p->time += p->speed;
        if (p->time >= len) {
            if (loop >= 0) {
                p->time -= (float)(len - loop);
                if (p->motN64[p->state] && loop > 0) {
                    CharMotionTimeSet(p->chr, scale * p->time);
                }
            } else {
                p->time = (float)(len - 1);
            }
        }
    }
}

float N64PlayerMotionTime(N64Obj *obj)
{
    N64Player *p = N64PlayerGet(obj);

    return p != NULL ? p->time : 0.0f;
}

s32 N64PlayerMotionLen(N64Obj *obj)
{
    N64Player *p = N64PlayerGet(obj);

    if (p == NULL || p->state < 0) {
        return 1;
    }
    return p->motLen[p->state];
}

/* ---- cross-rig held-item helpers (wraps game/charhook.h) ---- */
s32 N64PlayerPropAttach(N64Obj *obj, s32 slot, s16 propMdlId, const Vec *posOfs, const Vec *rotOfs)
{
    N64Player *p = N64PlayerGet(obj);
    Vec posCopy, rotCopy;
    Vec *pPos = NULL;
    Vec *pRot = NULL;
    s32 ok;

    if (p == NULL || slot < 0 || slot >= N64_HOOK_MAX || propMdlId < 0) {
        return FALSE;
    }
    if (posOfs != NULL) {
        posCopy = *posOfs;
        pPos = &posCopy;
    }
    if (rotOfs != NULL) {
        rotCopy = *rotOfs;
        pRot = &rotCopy;
    }
    ok = CharHookAttach(p->chr, slot, propMdlId, pPos, pRot);
    if (ok) {
        p->propMdl[slot] = propMdlId;
    }
    return ok;
}

void N64PlayerPropDetach(N64Obj *obj, s32 slot)
{
    N64Player *p = N64PlayerGet(obj);

    if (p == NULL || slot < 0 || slot >= N64_HOOK_MAX) {
        return;
    }
    CharHookDetach(p->chr, slot);
    p->propMdl[slot] = -1;
}

s32 N64PlayerBonePosGet(N64Obj *obj, s32 slot, Vec *outPos)
{
    N64Player *p = N64PlayerGet(obj);

    if (p == NULL || outPos == NULL || slot < 0 || slot >= N64_HOOK_MAX) {
        return FALSE;
    }
    return CharHookPosGet(p->chr, slot, outPos);
}

s32 N64PlayerBoneMtxGet(N64Obj *obj, s32 slot, Mtx outMtx)
{
    N64Player *p = N64PlayerGet(obj);

    if (p == NULL || slot < 0 || slot >= N64_HOOK_MAX) {
        return FALSE;
    }
    return CharHookMtxGet(p->chr, slot, outMtx);
}

/* ---- character voices & SFX ---- */
void N64PlayerVoice(s32 player, s32 voiceId)
{
    s32 chr;
    s32 id;

    if (player < 0 || player >= 4) {
        return;
    }
    chr = GWPlayerCfg[player].character;
    id = N64VoiceFindInternal(voiceId);
    if (id >= 0) {
        CharFXPlay((s16)chr, (s16)id);
    }
}

s32 N64CharFX(s32 player, s32 fxId)
{
    s32 chr;
    s32 id;

    if (player < 0 || player >= 4) {
        return -1;
    }
    chr = GWPlayerCfg[player].character;
    {
        s32 game = N64GameGet();
        s32 n64Se = fxId + N64CharOf(chr, game) + 1;
        /* MP1 scripted swim/dive/drown SFX 0x164..0x18C and 0x145 were rendered as 8s looping
         * pure-tone whines in mpgcsnd.msm; 0x462 is a 2498 Hz whine (map to 0x45F). */
        if (game == N64_GAME_MP1) {
            if (n64Se == 0x145 || (n64Se >= 0x164 && n64Se <= 0x18C)) {
                return -1;
            }
            if (n64Se == 0x462) {
                n64Se = 0x45F;
            }
        }
        id = N64FXFind(n64Se);
    }
    if (id < 0) {
        id = N64FXFind(fxId);
    }
    if (id >= 0) {
        return HuAudFXPlay(id);
    }
    return -1;
}

s16 N64CharFXChr(s32 fxId, s32 mp4Chr)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GWPlayerCfg[i].character == mp4Chr) {
            return (s16)N64CharFX(i, fxId);
        }
    }
    return -1;
}

/* ---- 2D sprites ---- */
static ANIMDATA *n64SprAnim[N64_SPR_MAX];
static s16 n64SprGrp[N64_SPR_MAX];
static s16 n64SprNum;

static s32 N64SprSlot(s16 grp)
{
    s32 i;

    for (i = 0; i < n64SprNum; i++) {
        if (n64SprGrp[i] == grp) {
            return i;
        }
    }
    return -1;
}

s16 N64SprCreate(s32 dataNum, s16 prio, s32 background)
{
    void *raw;
    ANIMDATA *anim;
    s16 grp, spr;

    if (dataNum < 0 || n64SprNum >= N64_SPR_MAX) {
        return -1;
    }
    raw = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw == NULL) {
        return -1;
    }
    anim = HuSprAnimRead(raw);
    if (anim == NULL) {
        return -1;
    }
    grp = HuSprGrpCreate(1);
    if (grp < 0) {
        return -1;
    }
    spr = HuSprCreate(anim, prio, 0);
    if (spr < 0) {
        return -1;
    }
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprScaleSet(grp, 0, 1.8f, 2.0f);
    HuSprSpeedSet(grp, 0, 0.0f);
    if (background) {
        HuSprGrpDrawNoSet(grp, 0x7F);
    }
    n64SprAnim[n64SprNum] = anim;
    n64SprGrp[n64SprNum] = grp;
    n64SprNum++;
    return grp;
}

void N64SprPosSet(s16 grp, float x, float y)
{
    if (grp < 0) {
        return;
    }
    HuSprPosSet(grp, 0, N64_SCR_X(x), N64_SCR_Y(y));
}

void N64SprDispSet(s16 grp, s32 on)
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

void N64SprBankSet(s16 grp, s32 bank)
{
    if (grp < 0) {
        return;
    }
    HuSprBankSet(grp, 0, (s16)bank);
}

s32 N64SprFrameNum(s16 grp)
{
    s32 i = N64SprSlot(grp);

    if (i < 0) {
        return 0;
    }
    return n64SprAnim[i]->bankNum;
}

/* ---- billboards ---- */
typedef struct {
    s16 mdlId;
    float w;
    float h;
} N64Bill;

static N64Bill n64Bill[N64_BILL_MAX];
static s16 n64BillNum;

s16 N64BillCreate(s32 dataNum, s32 frames, float w, float h, s32 additive)
{
    void *raw;
    ANIMDATA *anim;
    HU3DPARTICLE *particle;
    HU3DPARTICLEDATA *data;
    N64Bill *bill;
    s16 mdlId;

    (void)frames;
    if (dataNum < 0 || n64BillNum >= N64_BILL_MAX) {
        return -1;
    }
    raw = HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
    if (raw == NULL) {
        return -1;
    }
    anim = HuSprAnimRead(raw);
    if (anim == NULL) {
        return -1;
    }
    mdlId = Hu3DParticleCreate(anim, 1);
    Hu3DParticleAnimModeSet(mdlId, 0);
    particle = (HU3DPARTICLE *)Hu3DData[mdlId].hookData;
    particle->animSpeed = 0.0f;
    Hu3DParticleBlendModeSet(mdlId, additive ? 1 : 0);
    data = particle->data;
    data->scale = w;
    data->zRot = 0.0f;
    data->color.r = data->color.g = data->color.b = data->color.a = 0xFF;
    data->pos.x = data->pos.y = data->pos.z = 0.0f;
    data->cameraBit = -1;
    Hu3DModelAttrSet(mdlId, HU3D_ATTR_DISPOFF);
    bill = &n64Bill[n64BillNum];
    bill->mdlId = mdlId;
    bill->w = w;
    bill->h = h;
    return n64BillNum++;
}

void N64BillFrameSet(s16 bill, s32 frame)
{
    HU3DPARTICLE *particle;

    if (bill < 0 || bill >= n64BillNum) {
        return;
    }
    particle = (HU3DPARTICLE *)Hu3DData[n64Bill[bill].mdlId].hookData;
    particle->animNo = (s16)frame;
    particle->animTime = 0.0f;
}

s16 N64BillModel(s16 bill)
{
    if (bill < 0 || bill >= n64BillNum) {
        return -1;
    }
    return n64Bill[bill].mdlId;
}

HU3DPARTICLEDATA *N64BillData(s16 bill)
{
    HU3DPARTICLE *particle;

    if (bill < 0 || bill >= n64BillNum) {
        return NULL;
    }
    particle = (HU3DPARTICLE *)Hu3DData[n64Bill[bill].mdlId].hookData;
    return particle->data;
}

/* Bowser's model archives (bowsermdl*.bin / bowsern64mdl*.bin) have raw height ~262-273 with root
 * base.scale = 1.0; MP4 bowsermot.bin / bowsern64mot.bin apply a 0.6968 constant scale on the "root"
 * bone in every motion, while retargeted mp1/2/3mot_bowser.bin omit that root scale track. Normalize
 * plain and N64 Bowser (not Lancelot/Shadow, whose models are already 1:1) whenever N64 motions are active. */
float N64CharBaseScaleGet(s32 chr)
{
    if (chr >= 0 && chr < 8 && CharGuestGet((s16)chr) == CHAR_GUEST_BOWSER && !CharGuestIsLancelot((s16)chr)) {
        if (N64MotArcPresent((s16)chr, N64GameGet())) {
            return 0.6968f;
        }
    }
    return 1.0f;
}

float N64PlayerBaseScaleGet(N64Obj *obj)
{
    N64Player *p = N64PlayerGet(obj);

    if (p != NULL && CharGuestGet(p->chr) == CHAR_GUEST_BOWSER && !CharGuestIsLancelot(p->chr)) {
        if (p->state < 0 ? N64MotArcPresent(p->chr, N64GameGet()) : (p->motN64[p->state] != 0)) {
            return 0.6968f;
        }
    }
    return 1.0f;
}

void N64PlayerLibReset(void)
{
    n64PlayerNum = 0;
    n64SprNum = 0;
    n64BillNum = 0;
    /* Guest slots can change between matches; re-probe disc archives on every overlay entry */
    memset(n64MotArcState, 0, sizeof(n64MotArcState));
    n64MotLenTbl = NULL;
    n64MotLenChars = 0;
    n64MotLenPerChar = 0;
    N64ChrMdlReset();
    N64EsprReset();
}
