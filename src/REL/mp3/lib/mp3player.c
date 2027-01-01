/* MP3 port: MP3's minigame player library (overlay 0x82) on MP4 characters, plus MP3
 * models, sprites and billboards. See include/mp3/mp3lib.h. */
#include "mp3/mp3lib.h"
#include "game/charhook.h"
void msmSeStopAll(BOOL checkGrp, s32 speed); /* game/msm.h */

#define MP3_FLAG_MG_PRACTICE FLAG_ID_MAKE(1, 12)
#define MP3_PLAYER_MAX 4

static const s16 mp3MotLenTbl[8][0x40] = {
#include "mp3motlen.inc"
};

/* MP3 move -> MP4 move (mariomot numbers; chrman gives each character its own). MP3 motion numbers
   are the files of each character's MainFS folder (func_80017BB8(chr, n)). */
typedef struct {
    s16 mp3;
    s16 mp4;
} Mp3MotMap;
static const Mp3MotMap mp3MotMap[] = {
    { 0x00, 0x00 }, /* idle */
    { 0x01, 0x01 }, /* walk */
    { 0x02, 0x02 }, /* run */
    { 0x03, 0x03 },
    { 0x04, 0x05 }, /* jump */
    { 0x05, 0x06 }, /* fall */
    { 0x06, 0x07 }, /* punch / swing */
    { 0x1A, 0x0D }, /* knocked down */
    { 0x1F, 0x06 }, /* land */
    { 0x2F, 0x17 }, /* win */
    { 0x30, 0x17 }, /* win */
    { 0x36, 0x18 }, /* lose */
    { 0x3A, 0x18 }, /* fall / lose */
    { -1, -1 },
};

/* MP4 character -> MP3 character (MP4: Mario Luigi Peach Yoshi Wario DK Daisy Waluigi) */
s32 Mp3Mp3CharOf(s32 mp4Char)
{
    static const s8 tbl[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    if (mp4Char >= 0 && mp4Char < 8 && CharGuestGet(mp4Char) < 0) {
        return tbl[mp4Char];
    }
    return 0;
}

typedef struct {
    Mp3Obj *obj;
    Mp3Player p;
} Mp3PlayerSlot;
static Mp3PlayerSlot mp3Players[MP3_PLAYER_MAX];
static s32 mp3PlayerNum;

static Mp3Player *Mp3PlayerGet(Mp3Obj *obj)
{
    s32 i;

    for (i = 0; i < mp3PlayerNum; i++) {
        if (mp3Players[i].obj == obj) {
            return &mp3Players[i].p;
        }
    }
    return NULL;
}

float Mp3CharBaseScaleGet(s32 chr);

Mp3Player *Mp3PlayerCreate(Mp3Obj *obj, s32 player, s32 shadowNum)
{
    Mp3Player *p;
    float bs;
    s32 i;

    if (mp3PlayerNum >= MP3_PLAYER_MAX) {
        return NULL;
    }
    mp3Players[mp3PlayerNum].obj = obj;
    p = &mp3Players[mp3PlayerNum].p;
    mp3PlayerNum++;
    memset(p, 0, sizeof(Mp3Player));
    p->player = player;
    p->chr = GWPlayerCfg[player].character;
    p->mdlId = CharModelCreate(p->chr, 2);
    Hu3DModelAmbSet(p->mdlId, 1.0f, 1.0f, 1.0f);
    bs = Mp3CharBaseScaleGet(p->chr);
    Hu3DModelScaleSet(p->mdlId, bs, bs, bs);
    /* MP3 characters raise no dust or step sounds of their own: the game plays what it wants */
    CharModelFxFlagSet(p->chr, FALSE);
    p->shadowId = Mp3ModelCreate(shadowNum);
    for (i = 0; i < 48; i++) {
        p->mot[i] = -1;
    }
    p->state = -1;
    p->speed = 1.0f;
    obj->model[0] = p->mdlId;
    obj->model[1] = p->shadowId;
    obj->data = p;
    return p;
}

/* data/mp3mot_<hero|guest>.bin: file N = MP3 move N fitted to the character (DATADIR_MP3MOT0 + chr<<16).
   CharGuestSync aliases DATADIR_MP3MOT0 + (chr<<16) to data/mp3mot_<guest>.bin when present; check via
   CharN64MotFileGet(chr, 3) and reset the cache on every overlay entry because guest slots can change. */
static const char *mp3MotArcName[8] = {
    "data/mp3mot_mario.bin", "data/mp3mot_luigi.bin", "data/mp3mot_peach.bin", "data/mp3mot_yoshi.bin",
    "data/mp3mot_wario.bin", "data/mp3mot_donkey.bin", "data/mp3mot_daisy.bin", "data/mp3mot_waluigi.bin",
};
static s8 mp3MotArcState[8]; /* 0 unknown, 1 on the disc, 2 missing */

static BOOL Mp3MotArcPresent(s16 chr)
{
    const char *path;

    if (chr < 0 || chr >= 8) {
        return FALSE;
    }
    if (mp3MotArcState[chr] == 0) {
        path = CharN64MotFileGet(chr, 3);
        if (path == NULL && CharGuestGet(chr) < 0) {
            path = mp3MotArcName[chr];
        }
        mp3MotArcState[chr] = (path != NULL && DVDConvertPathToEntrynum((char *)path) >= 0) ? 1 : 2;
    }
    return mp3MotArcState[chr] == 1;
}

/* MP3 move mp3Mot of MP4 character chr: MP3's own move when the hero has its archive, else the MP4
   stand-in (-1 when there is none) */
s16 Mp3ChrMotionCreate(s32 chr, s32 mp3Mot)
{
    const Mp3MotMap *m;
    s16 mot = -1;

    if (Mp3MotArcPresent(chr)) {
        mot = CharMotionCreate(chr, DATA_MAKE_NUM(DATADIR_MP3MOT0, mp3Mot) + (chr << 16));
    }
    if (mot < 0) {
        for (m = mp3MotMap; m->mp3 >= 0; m++) {
            if (m->mp3 == mp3Mot) {
                break;
            }
        }
        if (m->mp3 < 0) {
            OSReport("mp3: no MP4 move for MP3 move %x, idle\n", mp3Mot);
            m = mp3MotMap;
        }
        mot = CharMotionCreate(chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, m->mp4));
    }
    if (mot >= 0) {
        CharMotionVoiceOnSet(chr, mot, FALSE); /* MP3 plays its voices from the game code */
    }
    return mot;
}

void Mp3PlayerMotionRegister(Mp3Obj *obj, s32 state, s32 mp3Mot, s32 loopStart)
{
    Mp3Player *p = Mp3PlayerGet(obj);
    const Mp3MotMap *m;
    s32 chr3;

    if (p == NULL || state < 0 || state >= 48) {
        return;
    }
    for (m = mp3MotMap; m->mp3 >= 0; m++) {
        if (m->mp3 == mp3Mot) {
            break;
        }
    }
    if (m->mp3 < 0 && !Mp3MotArcPresent(p->chr)) {
        OSReport("mp3: no MP4 move for MP3 move %x\n", mp3Mot);
        return;
    }
    chr3 = Mp3Mp3CharOf(p->chr);
    p->mot[state] = -1;
    p->motMp3[state] = 0;
    if (Mp3MotArcPresent(p->chr)) {
        /* MP3's own move refitted to this MP4 character (mp3-port tools/make_mp3mot.py): keys at 2x the
           MP3 frame, so one MP4 frame = half an MP3 tick, like MP3's 30 Hz motion clock */
        p->mot[state] = CharMotionCreate(p->chr, DATA_MAKE_NUM(DATADIR_MP3MOT0, mp3Mot) + (p->chr << 16));
        if (p->mot[state] >= 0) {
            p->motMp3[state] = 1;
        }
    }
    if (p->mot[state] < 0) {
        s16 mp4Mot = (m->mp3 >= 0) ? m->mp4 : mp3MotMap[0].mp4;
        p->mot[state] = CharMotionCreate(p->chr, DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4Mot));
        p->motMp3[state] = 0;
    }
    if (p->mot[state] >= 0) {
        CharMotionVoiceOnSet(p->chr, p->mot[state], FALSE); /* MP3 plays its voices from the game code */
    }
    p->motLen[state] = (mp3Mot < 0x40 && mp3MotLenTbl[chr3][mp3Mot] > 0) ? mp3MotLenTbl[chr3][mp3Mot] : 60;
    /* MP3: after the end the motion goes on from loopStart; a loopStart past the end holds it */
    p->motLoopStart[state] = loopStart < p->motLen[state] ? loopStart : -1;
    p->motLoop[state] = loopStart < p->motLen[state];
    if (obj->motion != NULL && state < obj->mtncnt) {
        obj->motion[state] = p->mot[state];
    }
}

#define MOTLEN(p, s) ((p)->motLen[(s)])
#define MOTLOOP(p, s) ((p)->motLoopStart[(s)])

void Mp3PlayerMotionSet(Mp3Obj *obj, s32 state)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p == NULL || state < 0 || state >= 48 || p->mot[state] < 0) {
        return;
    }
    if (p->state == state) {
        return; /* MP3 keeps a motion that is already playing */
    }
    p->state = state;
    p->time = 0.0f;
    CharMotionShiftSet(p->chr, p->mot[state], 0.0f, 8.0f, p->motLoop[state] ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
}

void Mp3PlayerUpdate(Mp3Obj *obj)
{
    (void)obj;
}

/* MP3 motions advance after the objects ran (HMF update at the end of the frame) */
void Mp3PlayerFrameEnd(void)
{
    s32 i, len, loop;
    Mp3Player *p;

    for (i = 0; i < mp3PlayerNum; i++) {
        p = &mp3Players[i].p;
        if (p->state < 0) {
            continue;
        }
        len = MOTLEN(p, p->state);
        loop = MOTLOOP(p, p->state);
        p->time += p->speed;
        if (p->time >= len) {
            if (loop >= 0) {
                p->time -= len - loop;
                if (p->motMp3[p->state] && loop > 0) {
                    /* MP4's loop goes back to 0: MP3 goes on from loopStart */
                    CharMotionTimeSet(p->chr, 2.0f * p->time);
                }
            } else {
                p->time = len - 1;
            }
        }
    }
}

float Mp3PlayerMotionTime(Mp3Obj *obj)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    return p != NULL ? p->time : 0.0f;
}

s32 Mp3PlayerMotionLen(Mp3Obj *obj)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p == NULL || p->state < 0) {
        return 1;
    }
    return MOTLEN(p, p->state);
}

/* ---- models ---- */
s16 Mp3ModelCreate(s32 dataNum)
{
    s16 mdlId = Hu3DModelCreateFile(dataNum);

    Mp3ModelLightSet(mdlId);
    return mdlId;
}

void Mp3ModelLightSet(s16 mdlId)
{
    /* MP3 minigames set the ambient and the sun to white: N64 light sums saturate, so every
       surface shows its own colour at full strength */
    if (mdlId >= 0) {
        Hu3DModelAmbSet(mdlId, 1.0f, 1.0f, 1.0f);
    }
}

void Mp3ModelDispSet(s16 mdlId, s32 on)
{
    if (mdlId < 0) {
        return;
    }
    if (on) {
        Hu3DModelAttrReset(mdlId, HU3D_ATTR_DISPOFF);
    } else {
        Hu3DModelAttrSet(mdlId, HU3D_ATTR_DISPOFF);
    }
}

/* ---- sprites ---- */
#define MP3_SPR_MAX 16
static ANIMDATA *mp3SprAnim[MP3_SPR_MAX];
static s16 mp3SprGrp[MP3_SPR_MAX];
static s16 mp3SprNum;

static s32 Mp3SprSlot(s16 grp)
{
    s32 i;

    for (i = 0; i < mp3SprNum; i++) {
        if (mp3SprGrp[i] == grp) {
            return i;
        }
    }
    return -1;
}

s16 Mp3SprCreate(s32 dataNum, s16 prio, s32 background)
{
    ANIMDATA *anim;
    s16 grp, spr;

    if (mp3SprNum >= MP3_SPR_MAX) {
        return -1;
    }
    anim = HuSprAnimReadFile(dataNum);
    grp = HuSprGrpCreate(1);
    spr = HuSprCreate(anim, prio, 0);
    HuSprGrpMemberSet(grp, 0, spr);
    HuSprScaleSet(grp, 0, 1.8f, 2.0f);
    HuSprSpeedSet(grp, 0, 0.0f);
    if (background) {
        HuSprGrpDrawNoSet(grp, 0x7F);
    }
    mp3SprAnim[mp3SprNum] = anim;
    mp3SprGrp[mp3SprNum] = grp;
    mp3SprNum++;
    return grp;
}

void Mp3SprPosSet(s16 grp, float x, float y)
{
    HuSprPosSet(grp, 0, MP3_SCR_X(x), MP3_SCR_Y(y));
}

void Mp3SprDispSet(s16 grp, s32 on)
{
    if (on) {
        HuSprAttrReset(grp, 0, HUSPR_ATTR_DISPOFF);
    } else {
        HuSprAttrSet(grp, 0, HUSPR_ATTR_DISPOFF);
    }
}

/* MP3 sprites keep one picture per frame in bank 0: frame n = bank 0, picture n */
void Mp3SprBankSet(s16 grp, s32 bank)
{
    HuSprBankSet(grp, 0, bank);
}

s32 Mp3SprFrameNum(s16 grp)
{
    s32 i = Mp3SprSlot(grp);

    if (i < 0) {
        return 0;
    }
    return mp3SprAnim[i]->bankNum;
}

/* ---- billboards: one MP4 particle each, frame set by hand ---- */
#define MP3_BILL_MAX 8
typedef struct {
    s16 mdlId;
    float w;
    float h;
} Mp3Bill;
static Mp3Bill mp3Bill[MP3_BILL_MAX];
static s16 mp3BillNum;

s16 Mp3BillCreate(s32 dataNum, s32 frames, float w, float h, s32 additive)
{
    ANIMDATA *anim;
    HU3DPARTICLE *particle;
    HU3DPARTICLEDATA *data;
    Mp3Bill *bill;
    s16 mdlId;

    if (mp3BillNum >= MP3_BILL_MAX) {
        return -1;
    }
    anim = HuSprAnimReadFile(dataNum);
    mdlId = Hu3DParticleCreate(anim, 1);
    Hu3DParticleAnimModeSet(mdlId, 0);
    particle = Hu3DData[mdlId].hookData;
    particle->animSpeed = 0.0f;
    Hu3DParticleBlendModeSet(mdlId, additive ? 1 : 0);
    data = particle->data;
    data->scale = w;
    data->zRot = 0.0f;
    data->color.r = data->color.g = data->color.b = data->color.a = 0xFF;
    data->pos.x = data->pos.y = data->pos.z = 0.0f;
    data->cameraBit = -1;
    Hu3DModelAttrSet(mdlId, HU3D_ATTR_DISPOFF);
    bill = &mp3Bill[mp3BillNum];
    bill->mdlId = mdlId;
    bill->w = w;
    bill->h = h;
    return mp3BillNum++;
}

void Mp3BillFrameSet(s16 bill, s32 frame)
{
    HU3DPARTICLE *particle;

    if (bill < 0 || bill >= mp3BillNum) {
        return;
    }
    particle = Hu3DData[mp3Bill[bill].mdlId].hookData;
    particle->animNo = frame;
    particle->animTime = 0.0f;
}

s16 Mp3BillModel(s16 bill)
{
    if (bill < 0 || bill >= mp3BillNum) {
        return -1;
    }
    return mp3Bill[bill].mdlId;
}

HU3DPARTICLEDATA *Mp3BillData(s16 bill)
{
    HU3DPARTICLE *particle;

    if (bill < 0 || bill >= mp3BillNum) {
        return NULL;
    }
    particle = Hu3DData[mp3Bill[bill].mdlId].hookData;
    return particle->data;
}

/* ---- sound ---- */
static const Mp3SndMap *mp3FxMap;

void Mp3SndMapSet(const Mp3SndMap *fx)
{
    mp3FxMap = fx;
}

/* sounds every MP3 game shares (messages, system): mp3sysfx.inc from tools/make_mp3snd.py */
static const Mp3SndMap mp3SysFxMap[] = {
#include "mp3sysfx.inc"
    { -1, -1 }
};

static s32 Mp3FxFind(s32 mp3Se)
{
    const Mp3SndMap *m;

    for (m = mp3FxMap; m != NULL && m->mp3 >= 0; m++) {
        if (m->mp3 == mp3Se) {
            return m->mp4;
        }
    }
    for (m = mp3SysFxMap; m->mp3 >= 0; m++) {
        if (m->mp3 == mp3Se) {
            return m->mp4;
        }
    }
    /* the game's MP3 bank (mpgcsnd.msm entry 3NN, loaded by audio.c for this overlay) keeps the MP3 ids */
    return Mp7SndSeGet(mp3Se);
}

s32 Mp3FXPlay(s32 mp3Se)
{
    s32 id = Mp3FxFind(mp3Se);

    if (id < 0) {
        return -1;
    }
    return HuAudFXPlay(id);
}

/* MP3 func_8004AEF0(handle, frames): the sound fades out over frames (30 Hz) and stops */
void Mp3FXFadeOut(s32 handle, s32 frames)
{
    if (handle >= 0) {
        HuAudFXFadeOut(handle, frames * 1000 / 30);
    }
}

/* MP3 func_8004AB0C(frames): every sound playing fades out */
void Mp3FXAllFadeOut(s32 frames)
{
    msmSeStopAll(FALSE, frames * 1000 / 30);
}

/* MP3 func_8004AC5C(se, player) / func_8004AC98: a sound tagged with its player (flag 0x200, slot player + 1) */
s32 Mp3FXPlayerPlay(s32 mp3Se, s32 player)
{
    return Mp3FXPlay(mp3Se);
}

/* MP3 func_8004AAD0(handle, vol): volume 0..127 like MP4's */
void Mp3FXVolSet(s32 handle, s32 vol)
{
    if (handle >= 0) {
        HuAudFXVolSet(handle, vol > 127 ? 127 : vol);
    }
}

void Mp3FXStop(s32 handle)
{
    if (handle >= 0) {
        HuAudFXStop(handle);
    }
}

void Mp3FXPitchSet(s32 handle, s32 pitch)
{
    if (handle >= 0) {
        /* MP3 pitch is cents; MP3 sound macros set a +-12 semitone wheel, MP4 takes the wheel -8191..8191 */
        HuAudFXPitchSet(handle, (s16)(pitch * 8191 / 1200));
    }
}

/* MP3 voice ids: 0x287 + chr hurt, 0x290 + chr cheer. MP4 characters keep their own voices. */
/* MP3 character voices (HuAudPlayerVoicePlay ids) -> the MP4 voice each character has for the same moment
 * (chrman.c: 0x124 win cheer, 0x123 blown-away scream). Every MP4 character and guest has these. */
static const Mp3SndMap mp3VoiceMap[] = {
    { 0x290, 0x124 }, /* win */
    { 0x287, 0x123 }, /* hit and knocked away */
    { -1, -1 }
};

void Mp3PlayerVoice(s32 player, s32 mp3Voice)
{
    s32 chr = GWPlayerCfg[player].character;
    s32 id = -1;
    const Mp3SndMap *m;

    for (m = mp3FxMap; m != NULL && m->mp3 >= 0; m++) {
        if (m->mp3 == mp3Voice && m->mp4 >= 0 && m->mp4 < 0x180) {
            id = m->mp4;
            break;
        }
    }
    for (m = mp3VoiceMap; id < 0 && m->mp3 >= 0; m++) {
        if (m->mp3 == mp3Voice) {
            id = m->mp4;
        }
    }

    if (id >= 0) {
        CharFXPlay(chr, id);
    }
}

void Mp3CharFX(s32 player, s32 mp3Fx)
{
    s32 chr = GWPlayerCfg[player].character;
    /* MP3 CharFXPlay(se, chr) plays sound se + chr + 1 (one per character, MP3's order; guests: Mario's) */
    s32 id = Mp3FxFind(mp3Fx + Mp3Mp3CharOf(chr) + 1);

    if (id >= 0) {
        HuAudFXPlay(id);
    }
}

/* Cross-rig prop attachment helpers wrapping game/charhook.h for MP3 minigames */
s32 Mp3PlayerPropAttach(Mp3Obj *obj, s32 slot, s16 propMdlId, Vec *posOfs, Vec *rotOfs)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p == NULL) {
        return FALSE;
    }
    return CharHookAttach(p->chr, slot, propMdlId, posOfs, rotOfs);
}

void Mp3PlayerPropDetach(Mp3Obj *obj, s32 slot)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p == NULL) {
        return;
    }
    CharHookDetach(p->chr, slot);
}

s32 Mp3PlayerBonePosGet(Mp3Obj *obj, s32 slot, Vec *outPos)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p == NULL || outPos == NULL) {
        return FALSE;
    }
    return CharHookPosGet(p->chr, slot, outPos);
}

/* Bowser's model archives (bowsermdl*.bin / bowsern64mdl*.bin) have raw height ~262-273 with root
 * base.scale = 1.0; MP4 bowsermot.bin / bowsern64mot.bin apply a 0.6968 constant scale on the "root"
 * bone in every motion, while retargeted mp3mot_bowser.bin omits that root scale track. Normalize
 * plain/N64 Bowser (not Lancelot/Shadow, whose models are already 1:1) whenever MP3 motions are active. */
float Mp3CharBaseScaleGet(s32 chr)
{
    if (chr >= 0 && chr < 8 && CharGuestGet((s16)chr) == CHAR_GUEST_BOWSER && !CharGuestIsLancelot((s16)chr)) {
        if (Mp3MotArcPresent((s16)chr)) {
            return 0.6968f;
        }
    }
    return 1.0f;
}

float Mp3PlayerBaseScaleGet(Mp3Obj *obj)
{
    Mp3Player *p = Mp3PlayerGet(obj);

    if (p != NULL && CharGuestGet(p->chr) == CHAR_GUEST_BOWSER && !CharGuestIsLancelot(p->chr)) {
        if (p->state < 0 ? Mp3MotArcPresent(p->chr) : (p->motMp3[p->state] != 0)) {
            return 0.6968f;
        }
    }
    return 1.0f;
}

/* a new play of the game: REL globals keep their values when the overlay is entered again */
void Mp3PlayerLibReset(void)
{
    mp3PlayerNum = 0;
    mp3SprNum = 0;
    mp3BillNum = 0;
    memset(mp3MotArcState, 0, sizeof(mp3MotArcState));
    Mp3ChrMdlReset();
    Mp3EsprReset();
}
