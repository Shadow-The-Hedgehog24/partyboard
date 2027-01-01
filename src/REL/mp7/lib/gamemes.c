/* MP7 port (SHARED): MP7's GMes banners on top of Mario Party 4's MGSeq, so the START,
 * FINISH, WINNER, DRAW and RECORD banners and the countdown are MP4's own art. */
#include "mp7/gamemes.h"
#include "mp7/mp7charmap.h"

static s16 GMesSeqType(s16 mesNo)
{
    switch (mesNo) {
        case GAMEMES_MES_TIMER:
            return MG_SEQ_TYPE_TIMER;
        case GAMEMES_MES_MG_2VS2:
            return MG_SEQ_TYPE_2VS2;
        case GAMEMES_MES_MG_WINNER:
            return MG_SEQ_TYPE_WIN;
        case GAMEMES_MES_MG_1VS3:
            return MG_SEQ_TYPE_1VS3;
        case GAMEMES_MES_MG_BATTLE:
            return MG_SEQ_TYPE_BATTLE;
        case GAMEMES_MES_MG_KUPA:
            return MG_SEQ_TYPE_BOWSER;
        case GAMEMES_MES_MG_DRAW:
            return MG_SEQ_TYPE_DRAW;
        case GAMEMES_MES_MG_RECORD:
            return MG_SEQ_TYPE_RECORD;
        case GAMEMES_MES_MG:
        case GAMEMES_MES_MG_4P:
        case GAMEMES_MES_MG_LAST:
        case GAMEMES_MES_MG_KETTOU:
        case GAMEMES_MES_MG_SD:
        case GAMEMES_MES_MG_DONKEY:
        default:
            return MG_SEQ_TYPE_4P;
    }
}

GAMEMESID GMesCreate(s16 mesNo, ...)
{
    va_list args;
    s32 a[6];
    s32 i;
    s16 type;

    va_start(args, mesNo);
    for (i = 0; i < 6; i++) {
        a[i] = va_arg(args, s32);
    }
    va_end(args);
    type = GMesSeqType(mesNo);
    switch (mesNo) {
        case GAMEMES_MES_TIMER:
            return MGSeqCreate(type, a[0], a[1], a[2]);
        case GAMEMES_MES_MG_WINNER:
            if (a[0] == GAMEMES_MG_TYPE_DRAW) {
                return MGSeqCreate(MG_SEQ_TYPE_DRAW, MG_SEQ_WORD_DRAW);
            }
            return MGSeqCreate(type, a[0], Mp7ChrToEngine((s16)a[1]), Mp7ChrToEngine((s16)a[2]),
                Mp7ChrToEngine((s16)a[3]), Mp7ChrToEngine((s16)a[4]));
        case GAMEMES_MES_MG_RECORD:
            return MGSeqCreate(type, a[0]);
        case GAMEMES_MES_MG_DRAW:
            return MGSeqCreate(type, MG_SEQ_WORD_DRAW);
        default:
            if (a[0] == GAMEMES_MG_TYPE_DRAW) {
                return MGSeqCreate(MG_SEQ_TYPE_DRAW, MG_SEQ_WORD_DRAW);
            }
            return MGSeqCreate(type, a[0]);
    }
}

u8 GMesStatGet(GAMEMESID id)
{
    return MGSeqStatGet(id);
}

void GMesPosSet(GAMEMESID id, float posX, float posY)
{
    MGSeqPosSet(id, posX, posY);
}

void GMesDispSet(GAMEMESID id, s16 mode, s16 value)
{
    MGSeqParamSet(id, mode, value);
}

void GMesKill(GAMEMESID id)
{
    MGSeqKill(id);
}

void GMesClose(void)
{
    MGSeqKillAll();
}

BOOL GMesKillCheck(void)
{
    return MGSeqDoneCheck();
}

void GMesPauseEnable(BOOL enable)
{
    MGSeqPauseEnableCtrl(enable);
}

/* Score boxes: a dark translucent rectangle like the panels behind MP4's own minigame scores */
static ANIMDATA *scoreBoxAnim;

static ANIMDATA *ScoreBoxAnimGet(void)
{
    s32 i;
    u16 *pix;

    if (scoreBoxAnim == NULL) {
        scoreBoxAnim = HuSprAnimMake(8, 8, ANIM_BMP_RGB5A3);
        if (scoreBoxAnim == NULL || scoreBoxAnim->bmp == NULL) {
            scoreBoxAnim = NULL;
            return NULL;
        }
        pix = HuMemDirectMallocNum(HEAP_DATA, 8 * 8 * 2, HU_MEMNUM_OVL);
        if (pix == NULL) {
            HuSprAnimKill(scoreBoxAnim);
            scoreBoxAnim = NULL;
            return NULL;
        }
        scoreBoxAnim->bmp->data = pix;
        for (i = 0; i < 64; i++) {
            pix[i] = 0x8000; /* RGB5A3: opaque black; the box gets its see-through look from the TP level */
        }
        DCStoreRange(pix, 64 * 2);
    }
    return scoreBoxAnim;
}

HUSPRGRPID MgScoreBoxCreate(s16 sizeX, s16 sizeY)
{
    ANIMDATA *anim;
    HUSPRGRPID gid;
    HUSPRID sid;

    anim = ScoreBoxAnimGet();
    if (anim == NULL) {
        return HUSPR_GRP_NONE;
    }
    gid = HuSprGrpCreate(1);
    if (gid < 0) {
        return HUSPR_GRP_NONE;
    }
    sid = HuSprCreate(anim, 1000, 0);
    if (sid == HUSPR_NONE) {
        HuSprGrpKill(gid);
        return HUSPR_GRP_NONE;
    }
    HuSprGrpMemberSet(gid, 0, sid);
    HuSprScaleSet(gid, 0, sizeX / 8.0f, sizeY / 8.0f);
    HuSprTPLvlSet(gid, 0, 0.5f);
    return gid;
}

/* MP7 draws the character's face in the box; MP4 has no such art, plain box */
HUSPRGRPID MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo)
{
    return MgScoreBoxCreate(sizeX, sizeY);
}

HUSPRGRPID MgScoreBoxCreateRound(s16 sizeX, s16 sizeY, s16 round)
{
    return MgScoreBoxCreate(sizeX, sizeY);
}

HUSPRGRPID MgScoreBoxCreateCharMulti(s16 sizeX, s16 sizeY, s16 num, u8 *charNo)
{
    return MgScoreBoxCreate(sizeX, sizeY);
}

/* team colors: red, blue, green, yellow, else white (MP7 table 0x8023FA90) */
void MgScoreBoxCharColorSet(HUSPRGRPID gid, s16 team)
{
    static const u8 colTbl[5][4] = {
        { 255, 15, 20, 255 }, { 16, 151, 255, 255 }, { 0, 246, 12, 255 }, { 252, 228, 25, 255 }, { 255, 255, 255, 255 }
    };
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    if (team < 0 || team >= 4) {
        team = 4;
    }
    HuSprColorSet(gid, 0, colTbl[team][0], colTbl[team][1], colTbl[team][2]);
}

void MgScoreBoxKill(HUSPRGRPID gid)
{
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    HuSprGrpKill(gid);
}

void MgScoreBoxColorSet(HUSPRGRPID gid, u8 r, u8 g, u8 b)
{
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    HuSprColorSet(gid, 0, r, g, b);
}

void MgScoreBoxTPLvlSet(HUSPRGRPID gid, float tpLvl)
{
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    HuSprTPLvlSet(gid, 0, tpLvl * 0.5f);
}

void MgScoreBoxPosSet(HUSPRGRPID gid, float posX, float posY)
{
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    HuSprGrpPosSet(gid, posX, posY);
}

void MgScoreBoxDispSet(HUSPRGRPID gid, BOOL disp)
{
    if (gid < 0 || gid >= HUSPR_GRP_MAX) {
        return;
    }
    if (disp) {
        HuSprDispOn(gid, 0);
    }
    else {
        HuSprDispOff(gid, 0);
    }
}
