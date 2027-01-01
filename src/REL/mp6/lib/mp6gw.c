/* Mario Party 6 minigame port: MP6's game work (include/mp6/mp6gw.h) and the start and end of an MP6 game.
 *
 * MP6 code reads GwPlayerConf / GwPlayer / GwSystem / GwCommon with MP6's layouts (0x28 / 0x420 / 0x2C0 / 0x5D0
 * bytes, the sizes of MP6's main.dol). They live in each MP6 REL and are filled from MP4's GWPlayerCfg/GWPlayer when
 * the game starts (Mp6GameStart, from the game's ObjectSetup in m6NN_rt.c). At the end (omOvlReturnEx) the coins MP6
 * gave out (GwPlayer[].mgCoin + mgCoinBonus) go to MP4's minigame prize (GWPlayer[].coin_win), except in practice.
 * MP6 flags are kept here; practice is MP4's own practice flag. */
#include "mp6/mp6compat.h"
#include "mp6/mp6mg_list.h"
#include "game/bowser_mode.h"

extern u32 MgSeqModeGet(u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, u32); /* m6_seqman.c */

GW_PLAYER_CONF GwPlayerConf[GW_PLAYER_MAX];
GW_PLAYER GwPlayer[GW_PLAYER_MAX];
GW_SYSTEM GwSystem;
GW_COMMON GwCommon;
s16 GwMgTime;

/* MP6 has these two as pointers; translated code uses them under these names (tools/mp6mg/make_m6.py RENAME) */
HU3DMODEL *Mp6Hu3DData = Hu3DData;
HUSPRITE *Mp6HuSprData = HuSprData;
s32 Mp6OvlNo; /* omcurovl: the running game's number in MP6's overlay list */

/* the translated library files' float return values (mp6recomp.h rc_f1): one name each, as every game has its own */
double m6_mgtimer_RecompF1;
double m6_mgscore_RecompF1;
double m6_seqman_RecompF1;
double m6_colman_RecompF1;
double m6_actman_RecompF1;
double m6_mggamemes_RecompF1;
double m6_gamemes_RecompF1;
double m6_mgdata_RecompF1;

static s32 mp6GameNo;

typedef struct {
    s16 no;
    s16 ovl;
    s16 flags;
    s16 type;
} MP6MGINFO;

#define MP6MG(no, mp4Type, dayPic, nightPic, mp6Ovl, flags, name) { no, mp6Ovl, flags, mp4Type },
static const MP6MGINFO mp6MgInfo[] = { MP6MG_LIST };
#undef MP6MG

/* m6_*.c: MP6's own library (via Mp6Nat_* wrappers on 64-bit PC) */
extern const char *Mp6ChrCustomNameGet(s16 charNo);

static char mp6WinNameBuf[GW_PLAYER_MAX][24];

/* Patch MP6's WinnerMesNameTbl (m6_mggamemes_s2 + 0xD0) so Donkey Kong and guests show their real names */
static void Mp6WinnerNamesPatch(void)
{
    s32 i, k;

    if (m6_mggamemes_s2_addr == 0) {
        return;
    }
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        s16 charNo = GwPlayerConf[i].charNo;
        const char *custom;
        char *dst;

        if (charNo < 0 || charNo >= 15) {
            continue;
        }
        custom = Mp6ChrCustomNameGet(charNo);
        if (custom == NULL) {
            continue;
        }
        dst = mp6WinNameBuf[i];
        if (strcmp(custom, "Donkey Kong") == 0) {
            strcpy(dst, "DK");
        }
        else {
            for (k = 0; custom[k] != '\0' && k < 23; k++) {
                char c = custom[k];
                if (c >= 'a' && c <= 'z') {
                    c = (char)(c - 'a' + 'A');
                }
                dst[k] = c;
            }
            dst[k] = '\0';
        }
        PpcStw(m6_mggamemes_s2_addr + 0xD0u + (uint32_t)(charNo * 6 + 1) * 4u, PPC_INTERN_MES_PTR(dst));
    }
}

s32 Mp6GameNoGet(void)
{
    return mp6GameNo;
}

/* ---- flags ----
 * MP6's library and games only read flags: practice (1, 15) -> MP4's practice flag, pause off (1, 11), circuit (1, 16),
 * decathlon (3, 2) and minigame-mode rules (3, 1) stay off: those are MP6's own menus. */
s32 Mp6FlagCheck(u32 flag)
{
    if (flag == MP6_FLAG_MG_PRACTICE) {
        return _CheckFlag(FLAG_ID_MAKE(1, 12)); /* MP4's practice flag (objmain.c, minigame_seq.c) */
    }
    return 0;
}

/* ---- records (MP6 GwCommon.record, one per record game) ----
 * Kept in main.dol and in the save file (src/game/objsub.c); GwCommon.record is this game's copy. */

u32 GWRecordGet(s32 recordNo)
{
    if (recordNo < 0 || recordNo >= GW_RECORD_MAX) {
        return 0;
    }
    return GwCommon.record[recordNo];
}

void GWRecordSet(s32 recordNo, u32 value)
{
    if (recordNo < 0 || recordNo >= GW_RECORD_MAX || Mp6FlagCheck(MP6_FLAG_MG_PRACTICE)) {
        return;
    }
    GwCommon.record[recordNo] = value;
    Mp6MgRecordSet(recordNo, value);
}

u32 GWMikeActRecordGet(s16 recordNo)
{
    return 0;
}

/* MP6 board rank 0-3 (stars, then coins; equal players share a rank) */
s32 mbPlayerRankGet(s32 playerNo)
{
    s32 i, own, other;
    s32 rank = 0;

    if (playerNo < 0 || playerNo >= GW_PLAYER_MAX) {
        return 0;
    }
    own = GwPlayer[playerNo].star * 1000 + GwPlayer[playerNo].coin;
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        other = GwPlayer[i].star * 1000 + GwPlayer[i].coin;
        if (other > own) {
            rank++;
        }
    }
    return rank;
}

/* ---- MP6 library pieces that belong to MP6's main loop (make_m6lib.py OVERRIDE) ---- */

void *GameMesDataRead(u32 dataNum)
{
    return Mp6DataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_MODEL);
}

void GameMesPauseEnable(BOOL enable)
{
    omSysPauseEnable(enable);
}

/* ---- day and night ----
 * GwMgTime is what 46 games look at. On a Mario Party 6 board it is the board's own time of day, as in MP6; on every
 * other board, in Mini-Game mode and in Free Play it is day. Games MP6 plays only at night (its Battle Bridge night
 * games) are always night, games only made for the day always day. */
static s16 Mp6TimeOfDay(s32 flags)
{
    if (flags & MP6MG_DISABLE_DAY) {
        return GW_MG_TIME_NIGHT;
    }
    if ((flags & MP6MG_DISABLE_NIGHT) || !(flags & MP6MG_HAS_NIGHT)) {
        return GW_MG_TIME_DAY;
    }
    if (GWPartyGet() && GWBoardCustomIsMP6() && GWMp6NightGet()) {
        return GW_MG_TIME_NIGHT;
    }
    return GW_MG_TIME_DAY;
}

/* ---- the frame ----
 * MP6's main loop reads the pads into its extra pad variables, runs the processes and then GameMesExec (START, FINISH,
 * timer, winner messages). MP4's main loop knows none of that, so two processes do it, children of the overlay
 * watcher that go away with the game: one first in the frame, one last (priority 0). */
static void Mp6FrameFirst(void)
{
    while (TRUE) {
        Mp6PadUpdate();
        Mp6WinDataUpdate();
        HuPrcVSleep();
    }
}

/* QA4: a Bowser duel's own step (game/bowser_duel.h, set by mNNN_RecompInit). Not once the duel is decided: the
 * seats are the game's then. */
void (*bowserDuelTick)(s32 human);

static void Mp6BowserDuelStep(void)
{
    s32 seat = BowserModeDuelSeat();

    if (bowserDuelTick != NULL && seat != BOWSER_SEAT_NONE
        && Mp6Nat_MgSeqModeGet() <= 5) { /* 5 = the game is on, as in MP5 and MP7 */
        bowserDuelTick(seat == BOWSER_SEAT_PLAYER);
    }
}

static void Mp6FrameLast(void)
{
    while (TRUE) {
        Mp6BowserDuelStep();
        Mp6TimingHookExec();
        Mp6CharTimingUpdate();
        Mp6WipeFrame();
        Mp6Nat_GameMesExec();
        Mp6ShadowUpdate();
        Mp6LightUpdate();
        HuPrcVSleep();
    }
}

/* ---- start ---- */

void Mp6GameStart(s32 mgNo)
{
    HUPROCESS *process;
    PlayerConfig *cfg;
    s32 i;
    s32 flags = 0;

    mp6GameNo = mgNo;
    Mp6OvlNo = -1;
    for (i = 0; i < (s32)(sizeof(mp6MgInfo) / sizeof(mp6MgInfo[0])); i++) {
        if (mp6MgInfo[i].no == mgNo) {
            Mp6OvlNo = mp6MgInfo[i].ovl;
            flags = mp6MgInfo[i].flags;
            break;
        }
    }
    Mp6Hu3DData = Hu3DData;
    Mp6HuSprData = HuSprData;
    {
        extern void Mp6PpcRuntimeStart(void);
        Mp6PpcRuntimeStart();
    }
    MP6MGLIB_INIT();
    Mp6EngineReset();
    Mp6MesReset();
    Mp6CharMapInit();
    memset(GwPlayerConf, 0, sizeof(GwPlayerConf));
    memset(GwPlayer, 0, sizeof(GwPlayer));
    memset(&GwSystem, 0, sizeof(GwSystem));
    memset(&GwCommon, 0, sizeof(GwCommon));
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        cfg = &GWPlayerCfg[i];
        GwPlayerConf[i].charNo = Mp6ChrToGame(cfg->character);
        GwPlayerConf[i].padNo = cfg->pad_idx;
        GwPlayerConf[i].comDif = cfg->diff & 3; /* MP6 tables have 4 levels */
        GwPlayerConf[i].grpNo = cfg->group;
        GwPlayerConf[i].type = (cfg->iscom || (i == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE)) ? 1 : 0;
        GwPlayer[i].comDif = GwPlayerConf[i].comDif;
        GwPlayer[i].comF = cfg->iscom ? 1 : 0;
        GwPlayer[i].charNo = GwPlayerConf[i].charNo;
        GwPlayer[i].team = cfg->group & 1;
        GwPlayer[i].padNo = cfg->pad_idx;
        GwPlayer[i].coin = GWPlayer[i].coins;
        GwPlayer[i].star = GWPlayer[i].stars;
    }
    Mp6WinnerNamesPatch();
    GwMgTime = Mp6TimeOfDay(flags);
    GwSystem.curTime = GwSystem.nextTime = GwMgTime;
    GwSystem.partyF = GWPartyGet() ? 1 : 0;
    GwSystem.tagF = GWTeamGet() ? 1 : 0;
    i = Mp6Nat_MgNoGet(Mp6OvlNo);
    GwSystem.mgNo = i < 0 ? GW_MGNO_NONE : i;
    GwSystem.subGameNo = -1;
    GwSystem.messSpeed = GWMessSpeedGet() & 3;
    GwSystem.comKeyDelay = 32;
    GwSystem.turnNo = GWSystem.turn;
    GwSystem.turnMax = GWSystem.max_turn;
    GwCommon.vibrateF = GWRumbleGet() ? 1 : 0;
    GwCommon.languageNo = 1; /* English */
    GwCommon.mic = 2;        /* MP6's own "no microphone" setting: words are picked with buttons (lib/mp6mic.c) */
    for (i = 0; i < GW_RECORD_MAX; i++) {
        GwCommon.record[i] = Mp6MgRecordGet(i);
    }
    MgPauseExitFSet(FALSE);
    MgInstExitFSet(FALSE);
    MgExitReqSet(FALSE);
    MgBoardE3FSet(FALSE);
    MgSubModeSet(0);
    MgModeSubModeSet(0);
    MgGameNoSet(GwSystem.mgNo);
    Mp6Nat_GameMesInit();
    process = HuPrcChildCreate(Mp6FrameFirst, 65000, 0x2000, 0, omwatchproc);
    if (process != NULL) {
        HuPrcSetStat(process, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    }
    process = HuPrcChildCreate(Mp6FrameLast, 0, 0x4000, 0, omwatchproc);
    if (process == NULL) {
        HuPrcChildCreate(Mp6FrameLast, 0, 0x2000, 0, omwatchproc);
    }
    OSReport("mp6 game m%d start (overlay %d, table row %d, %s)\n", mgNo, Mp6OvlNo, GwSystem.mgNo,
        GwMgTime ? "night" : "day");
}

/* MP6 omGameSysInit: MP4's (system keys, scissor, pause off, MP4 practice exit) + MP6's prize counters */
void Mp6GameSysInit(HUPROCESS *objman)
{
    s32 i;

    omGameSysInit(objman);
    for (i = 0; i < GW_PLAYER_MAX; i++) {
        GwPlayer[i].mgCoin = 0;
        GwPlayer[i].mgCoinBonus = 0;
        GwPlayer[i].mgScore = 0;
    }
}

/* ---- end ---- */

extern void Mp7DuelResultSet(s32 player);
extern void Mp7DkResultSet(u8 *gwPlayer7);
extern void Mp7BowserResultSet(u8 *gwPlayer7);
extern void HuAudSStreamAllStop(void);
extern void HuAudSeqAllStop(void);

void Mp6OvlReturnEx(s16 level, s16 changeHis)
{
    s32 i, coins;
    s32 mgType = -1;
    s32 bestCoin = 0;
    s32 bestPlayer = -1;
    s32 ties = 0;
    u8 fakePlayer7[4 * 0x110];

    for (i = 0; i < (s32)(sizeof(mp6MgInfo) / sizeof(mp6MgInfo[0])); i++) {
        if (mp6MgInfo[i].no == mp6GameNo) {
            mgType = mp6MgInfo[i].type;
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
        if (coins != 0 && !Mp6FlagCheck(MP6_FLAG_MG_PRACTICE)) {
            GWPlayerCoinWinAdd(i, coins);
        }
        GwPlayer[i].mgCoin = GwPlayer[i].mgCoinBonus = 0; /* paid once even if the game returns twice */
    }
    if (!Mp6FlagCheck(MP6_FLAG_MG_PRACTICE)) {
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
    HuMCClose();
    HuAudSStreamAllStop();
    HuAudSeqAllStop();
    omOvlReturnEx(level, changeHis);
}

void Mp6OvlReturn(s16 level)
{
    Mp6OvlReturnEx(level, 1);
}
