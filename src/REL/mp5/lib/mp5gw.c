/* Mario Party 5 minigame port: MP5's game work (include/mp5/mp5gw.h) and the start and end of an MP5 game.
 *
 * MP5 code reads GwPlayerConf / GwPlayer / GwSystem / GwCommon with MP5's layouts (0x28 / 0x420 / 0x2BC / 0x558
 * bytes, the sizes of MP5's main.dol). They live in each MP5 REL and are filled from MP4's GWPlayerCfg/GWPlayer when
 * the game starts (Mp5GameStart, from the game's ObjectSetup in m5NN_rt.c). At the end (omOvlReturn/omOvlReturnEx)
 * the coins MP5 gave out (GwPlayer[].mgCoin + mgCoinBonus) go to MP4's minigame prize (GWPlayer[].coin_win), except
 * in practice. MP5 flags are kept here; practice is MP4's own practice flag. */
#include "mp5/mp5compat.h"
#include "mp5/mp5mg_list.h"
#include "game/bowser_mode.h"
#include "game/init.h"
#include "game/hu3dmp7.h"
#undef omOvlReturnEx /* this file calls MP4's own */
#undef omGameSysInit
#undef _CheckFlag

GWPLAYERCONF GwPlayerConf[GW_PLAYER_MAX];
GWPLAYER GwPlayer[GW_PLAYER_MAX];
GWSYSTEM GwSystem;
GWCOMMON GwCommon;

static u32 mp5Flag[4]; /* MP5 flag groups 0-3, 32 flags each (only what the minigames set and read) */
static s32 mp5GameNo;

typedef struct {
    s16 no;
    s16 type;
} MP5MGINFO;

#define MP5MG(no, mp4Type, instPic, mp5Type, name) { no, mp4Type },
static const MP5MGINFO mp5MgInfo[] = { MP5MG_LIST };
#undef MP5MG

/* ---- flags ---- */

s32 Mp5FlagCheck(u32 flag)
{
    u32 group = flag >> 16;
    u32 no = flag & 0xFFFF;

    if (flag == FLAG_MG_PRACTICE) {
        return _CheckFlag(FLAG_ID_MAKE(1, 12)); /* MP4's practice flag (objmain.c, minigame_seq.c) */
    }
    if (group >= 4 || no >= 32) {
        return 0;
    }
    return (mp5Flag[group] >> no) & 1;
}

void Mp5FlagSet(u32 flag)
{
    u32 group = flag >> 16;
    u32 no = flag & 0xFFFF;

    if (flag == FLAG_MG_PRACTICE || group >= 4 || no >= 32) {
        return; /* MP4 owns its practice flag */
    }
    mp5Flag[group] |= 1 << no;
}

void Mp5FlagClear(u32 flag)
{
    u32 group = flag >> 16;
    u32 no = flag & 0xFFFF;

    if (flag == FLAG_MG_PRACTICE || group >= 4 || no >= 32) {
        return;
    }
    mp5Flag[group] &= ~(1 << no);
}

/* ---- records (MP5 GwCommon.mgRecord): kept in main.dol and in the save file (src/game/objsub.c) ---- */

u32 GWMgRecordGet(s32 recordNo)
{
    return Mp5MgRecordGet(recordNo);
}

void GWMgRecordSet(s32 recordNo, u32 value)
{
    if (recordNo < 0 || recordNo >= 12 || Mp5FlagCheck(FLAG_MG_PRACTICE)) {
        return;
    }
    Mp5MgRecordSet(recordNo, value);
    GwCommon.mgRecord[recordNo] = value;
}

/* ---- start ---- */

/* QA4: a Bowser duel's own step (game/bowser_duel.h, set by mNNN_RecompInit). Not once the duel is decided: the
 * seats are the game's then. */
void (*bowserDuelTick)(s32 human);

static void Mp5RestorePixFmt(void)
{
    if (mp5GameNo == 505) {
        Hu3DCameraLayerHookReset(HU3D_CAM0, 4);
        GXSetDstAlpha(GX_DISABLE, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        if (RenderMode != NULL && RenderMode->aa) {
            GXSetPixelFmt(GX_PF_RGB565_Z16, GX_ZC_LINEAR);
        }
        else {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }
    }
}

static void Mp5FrameLastDtor(void)
{
    Mp5RestorePixFmt();
}

static void Mp5FrameLast(void)
{
    while (TRUE) {
        if (bowserDuelTick != NULL && BowserModeDuelSeat() != BOWSER_SEAT_NONE && MgSeqModeGet() <= MGSEQ_MODE_MAIN) {
            bowserDuelTick(BowserModeDuelSeat() == BOWSER_SEAT_PLAYER);
        }
        Mp5TimingHookExec();
        Mp5CharTimingUpdate();
        Mp5WipeFrame();
        GameMesExec();
        HuPrcVSleep();
    }
}

void Mp5GameStart(s32 mgNo)
{
    s32 i;
    PlayerConfig *cfg;
    HUPROCESS *frameProc;

    mp5GameNo = mgNo;
    Mp5EngineReset();
    Mp5MesReset();
    Mp5CharMapInit();
    memset(GwPlayerConf, 0, sizeof(GwPlayerConf));
    memset(GwPlayer, 0, sizeof(GwPlayer));
    memset(&GwSystem, 0, sizeof(GwSystem));
    memset(&GwCommon, 0, sizeof(GwCommon));
    for (i = 0; i < 4; i++) {
        mp5Flag[i] = 0;
    }
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        cfg = &GWPlayerCfg[i];
        GwPlayerConf[i].charNo = Mp5ChrToGame(cfg->character);
        GwPlayerConf[i].padNo = cfg->pad_idx;
        GwPlayerConf[i].dif = cfg->diff & 3; /* MP5 tables have 4 levels */
        GwPlayerConf[i].grp = cfg->group;
        GwPlayerConf[i].type = (cfg->iscom || (i == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE)) ? GW_TYPE_COM : GW_TYPE_MAN;
        GwPlayer[i].dif = GwPlayerConf[i].dif;
        GwPlayer[i].comF = cfg->iscom ? 1 : 0;
        GwPlayer[i].charNo = GwPlayerConf[i].charNo;
        GwPlayer[i].grp = cfg->group & 1;
        GwPlayer[i].padNo = cfg->pad_idx;
        GwPlayer[i].playerNo = i;
        GwPlayer[i].coin = GWPlayer[i].coins;
        GwPlayer[i].star = GWPlayer[i].stars;
    }
    GwSystem.partyF = GWPartyGet() ? 1 : 0;
    GwSystem.teamF = GWTeamGet() ? 1 : 0;
    GwSystem.mgNo = MgNoGet(omcurovl);
    if (GwSystem.mgNo == (u16)-1) {
        GwSystem.mgNo = GW_MGNO_NONE;
    }
    if (GwSystem.mgNo != GW_MGNO_NONE && (mgDataTbl[GwSystem.mgNo].flag & MG_FLAG_GRPORDER)) {
        /* 2v2 games with MG_FLAG_GRPORDER (m529 Handy Hoppers, m530 Berry Basket) expect
         * GwPlayerConf[p].grp in {0, 1} for team 0 (roles 0 and 1) and {2, 3} for team 1. */
        s16 t0[2];
        s16 t1[2];
        s32 n0 = 0;
        s32 n1 = 0;
        s32 flip0;
        s32 flip1;

        for (i = 0; i < GW_PLAYER_MAX; i++) {
            if ((GWPlayerCfg[i].group & 1) == 0) {
                if (n0 < 2) {
                    t0[n0++] = (s16)i;
                }
            }
            else {
                if (n1 < 2) {
                    t1[n1++] = (s16)i;
                }
            }
        }
        if (n0 == 2 && n1 == 2) {
            flip0 = frandBool() ? 1 : 0;
            flip1 = frandBool() ? 1 : 0;
            GwPlayerConf[t0[0]].grp = (s16)flip0;
            GwPlayerConf[t0[1]].grp = (s16)(1 - flip0);
            GwPlayerConf[t1[0]].grp = (s16)(2 + flip1);
            GwPlayerConf[t1[1]].grp = (s16)(3 - flip1);
        }
    }
    GwSystem.messSpeed = GWMessSpeedGet() & 3;
    GwSystem.turnNo = GWSystem.turn;
    GwSystem.turnMax = GWSystem.max_turn;
    GwCommon.rumbleF = GWRumbleGet() ? 1 : 0;
    GwCommon.languageNo = 1; /* English */
    for (i = 0; i < 12; i++) {
        GwCommon.mgRecord[i] = Mp5MgRecordGet(i);
    }
    mgPauseExitF = FALSE;
    mgExitStartF = FALSE;
    mgSubMode = 0;
    {
        extern void Mp5PpcRuntimeStart(void);
        Mp5PpcRuntimeStart();
    }
    GameMesInit();
    frameProc = HuPrcChildCreate(Mp5FrameLast, 0, 0x4000, 0, omwatchproc);
    if (frameProc == NULL) {
        frameProc = HuPrcChildCreate(Mp5FrameLast, 0, 0x2000, 0, omwatchproc);
    }
    if (frameProc != NULL) {
        frameProc->dtor = Mp5FrameLastDtor;
    }
    OSReport("mp5 game m%d start (mgDataTbl row %d)\n", mgNo, GwSystem.mgNo);
}

/* MP5 omGameSysInit: MP4's (system keys, scissor, pause off, MP4 practice exit) + MP5's prize counters */
void Mp5GameSysInit(HUPROCESS *objman)
{
    s32 i;

    omGameSysInit(objman);
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        GwPlayer[i].mgCoin = 0;
        GwPlayer[i].mgCoinBonus = 0;
        GwPlayer[i].mgScore = 0;
    }
}

/* MP5 omVibrate reads GwPlayerConf (same pads and com flags as MP4's GWPlayerCfg) */

/* ---- end ---- */

extern void Mp7DuelResultSet(s32 player);
extern void Mp7DkResultSet(u8 *gwPlayer7);
extern void Mp7BowserResultSet(u8 *gwPlayer7);

static void Mp5GamePrize(void)
{
    s32 i, coins;
    s32 mgType = -1;
    s32 bestCoin = 0;
    s32 bestPlayer = -1;
    s32 ties = 0;
    u8 fakePlayer7[4 * 0x110];

    for (i = 0; i < (s32)(sizeof(mp5MgInfo) / sizeof(mp5MgInfo[0])); i++) {
        if (mp5MgInfo[i].no == mp5GameNo) {
            mgType = mp5MgInfo[i].type;
            break;
        }
    }
    memset(fakePlayer7, 0, sizeof(fakePlayer7));
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        coins = GwPlayer[i].mgCoin + GwPlayer[i].mgCoinBonus;
        *(s16 *)&fakePlayer7[i * 0x110 + 0x32] = (s16)coins;
        if (coins > bestCoin) {
            bestCoin = coins;
            bestPlayer = i;
            ties = 0;
        }
        else if (coins > 0 && coins == bestCoin) {
            ties = 1;
        }
        if (coins != 0 && !Mp5FlagCheck(FLAG_MG_PRACTICE)) {
            GWPlayerCoinWinAdd(i, coins);
        }
        GwPlayer[i].mgCoin = GwPlayer[i].mgCoinBonus = 0; /* paid once even if the game returns twice */
    }
    if (!Mp5FlagCheck(FLAG_MG_PRACTICE)) {
        if (mgType == 9) {
            Mp7DuelResultSet((bestPlayer >= 0 && !ties) ? bestPlayer : -1);
        }
        else if (mgType == 10 || mgType == 11) {
            Mp7DkResultSet(fakePlayer7);
        }
        else if (mgType == 12 || mgType == 13) {
            Mp7BowserResultSet(fakePlayer7);
        }
    }
}

extern void HuAudSStreamAllStop(void);
extern void HuAudSeqAllStop(void);

void Mp5OvlReturnEx(s16 level, s16 changeHis)
{
    Mp5RestorePixFmt();
    Mp5GamePrize();
    HuAudSStreamAllStop();
    HuAudSeqAllStop();
    omOvlReturnEx(level, changeHis);
}

void Mp5OvlReturn(s16 level)
{
    Mp5OvlReturnEx(level, 1);
}
