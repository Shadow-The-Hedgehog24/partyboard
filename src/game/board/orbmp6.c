/* v17z316: the Mario Party 6 orbs (Items rule "Mario Party 6", Kyle 2026-12-14), rebuilt from MP6's own
 * board code (capmove.s, capevent.s, capsule.s). Data comes from data/orb6.bin (MP6 capsule.bin, same file
 * numbers), sounds are MP6 sound ids (HuAudMp6FXPlay). The effect engines are the MP7 ones in orbmp7.c,
 * which are the same code as MP6's (Orb7AnimRead finds MP6's pictures in orb6.bin). */
#include "game/board/orbmp7.h"
#include "game/board/orb.h"
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/window.h"
#include "game/board/space.h"
#include "game/board/basic_space.h"
#include "game/board/ui.h"
#include "game/board/star.h"
#include "game/board/pause.h"
#include "game/board/com.h"
#include "game/board/com_path.h"
#include "game/board/roll.h"
#include "game/esprite.h"
#include "game/window.h"
#include "game/frand.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "game/hsfman.h"
#include "game/hsfex.h"
#include "game/chrman.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/memory.h"
#include "game/process.h"
#include "game/object.h"
#include "game/objsub.h"
#include "ext_math.h"
#include "string.h"
#include "stdio.h"


static float Orb6Rand(void)
{
    return (float)BoardRandMod(0x10000000) * 3.7252903e-9f;
}

static s32 Orb6RankGet(s32 player)
{
    s32 rank = BoardPlayerRankCalc(player);

    return (rank < 0) ? 0 : (rank > 3) ? 3 : rank;
}

/* ---- bonus coins (capsule.s mbCapBonusCoinNumGet, capevent.s mbev_CapBonusCoin*) ------------------------ */

/* by the orb's kind (capsuleData +0x1E: 0 self, 1 space, 2 roadblock) and the user's rank (1st = 0) */
s32 Orb6BonusCoinGet(s32 player, s32 orb)
{
    s32 rank = Orb6RankGet(player);
    s32 coins = 0;

    switch (OrbKindGet(orb)) {
        case ORB_KIND_SELF:
            if (100.0f * Orb6Rand() < 20.0f + rank * 10) {
                coins = BoardRandMod(rank + 1) + 1;
            }
            break;
        case ORB_KIND_SPACE:
            if (100.0f * Orb6Rand() < 40.0f + rank * 10) {
                coins = BoardRandMod(rank + 3) + 5;
            }
            break;
        case ORB_KIND_ROADBLOCK:
            if (100.0f * Orb6Rand() < 40.0f + rank * 10) {
                coins = BoardRandMod(rank + 2) + 3;
            }
            break;
    }
    return coins;
}

/* MP6 boards hand in their coin counter (w01Dll Mp6CoinAddDispExec) at board start; elsewhere the coins go in
   one at a time with the coin sound */
static Orb6CoinAddFunc orb6CoinAddHook;

void Orb6CoinAddHookSet(Orb6CoinAddFunc func)
{
    orb6CoinAddHook = func;
}

static void Orb6CoinsAdd(s32 player, s32 coins)
{
    s32 i;

    if (orb6CoinAddHook != NULL) {
        orb6CoinAddHook(player, coins);
        return;
    }
    for (i = 0; i < coins; i++) {
        BoardPlayerCoinsAdd(player, 1);
        HuAudFXPlay(7);
        HuPrcSleep(3);
    }
}

typedef struct orb6_bonus_work {
    s32 player;
    s32 coins;
    s32 high; /* the coins start 600 over the player, else 300 */
} ORB6BONUSWORK;

static HUPROCESS *orb6BonusProc[4];
static char orb6BonusText[64];

/* ev_CapCoinAdd: the coins drop one by one out of the air onto the player (every 5 / 3 / 2 / 1 frames for
   up to 5 / 10 / 20 / more), then "You found N coin in the Orb!" (mess 0x370039) and the count */
static void Orb6BonusCoinMain(void)
{
    ORB6BONUSWORK *work = HuPrcCurrentGet()->user_data;
    ORB7EFF *eff = Orb7CoinEffCreate();
    s32 wait = (work->coins <= 5) ? 5 : (work->coins <= 10) ? 3 : (work->coins <= 20) ? 2 : 1;
    Vec pos;
    Vec ppos;
    Vec vel;
    s32 no;
    s32 i;
    char num[12];

    for (i = 0; i < work->coins; i++) {
        BoardPlayerPosGet(work->player, &ppos);
        pos = ppos;
        pos.y += work->high ? 600.0f : 300.0f;
        pos.x += 0.5f * (100.0f * (-0.5f + Orb6Rand()));
        vel.x = vel.y = vel.z = 0.0f;
        no = Orb7CoinEffAdd(eff, &pos, &vel, 30, 4, 0.75f, 4.9f);
        if (no >= 0) {
            Orb7CoinEffMaxYSet(eff, no, ppos.y + 150.0f);
        }
        HuPrcSleep(wait);
    }
    for (i = 0; i < 600 && Orb7CoinEffNumGet(eff) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7CoinEffKill(eff);
    sprintf(num, "%d", work->coins);
    orb6BonusText[0] = 0;
    OrbTextCat(orb6BonusText, sizeof(orb6BonusText), "You found ");
    OrbTextCat(orb6BonusText, sizeof(orb6BonusText), num);
    OrbTextCat(orb6BonusText, sizeof(orb6BonusText), " coin in the Orb!\xFF");
    BoardWinCreate(2, (uintptr_t)orb6BonusText, -1);
    Orb6CoinsAdd(work->player, work->coins);
    BoardWinWait();
    BoardWinKill();
    HuPrcEnd();
}

static void Orb6BonusCoinDestroy(void)
{
    ORB6BONUSWORK *work = HuPrcCurrentGet()->user_data;

    orb6BonusProc[work->player & 3] = NULL;
    HuMemDirectFree(work);
}

/* mbev_CapRandomBonusCoin: a child process, so the orb's own scene goes on meanwhile */
void Orb6BonusCoinStart(s32 player, s32 orb, s32 high)
{
    ORB6BONUSWORK *work;
    s32 coins = Orb6BonusCoinGet(player, orb);

    if (coins <= 0) {
        return;
    }
    orb6BonusProc[player & 3] = HuPrcChildCreate(Orb6BonusCoinMain, 0x2004, 0x6000, 0, boardMainProc);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6BONUSWORK), HU_MEMNUM_OVL);
    work->player = player;
    work->coins = coins;
    work->high = high;
    orb6BonusProc[player & 3]->user_data = work;
    HuPrcDestructorSet2(orb6BonusProc[player & 3], Orb6BonusCoinDestroy);
}

/* mbev_CapBonusCoin: 'coins' already counted (a thrown orb's, CapEffThrowMasu); 'wait' blocks until done */
void Orb6BonusCoinGive(s32 player, s32 coins, BOOL wait, s32 high)
{
    ORB6BONUSWORK *work;

    if (coins <= 0) {
        return;
    }
    orb6BonusProc[player & 3] = HuPrcChildCreate(Orb6BonusCoinMain, 0x2004, 0x6000, 0, boardMainProc);
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6BONUSWORK), HU_MEMNUM_OVL);
    work->player = player;
    work->coins = coins;
    work->high = high;
    orb6BonusProc[player & 3]->user_data = work;
    HuPrcDestructorSet2(orb6BonusProc[player & 3], Orb6BonusCoinDestroy);
    while (wait && orb6BonusProc[player & 3] != NULL) {
        HuPrcVSleep();
    }
}

/* mbev_CapBonusCoinCheck: TRUE once the bonus coins are done */
BOOL Orb6BonusCoinCheck(s32 player)
{
    return orb6BonusProc[player & 3] == NULL;
}

/* ---- Mushroom, Super / Sluggish / Metal / Cursed Mushroom (capmove.s mbev_CapKinoko .. NKinoko) ----------- */

typedef struct orb6_kinoko_work {
    s16 mdl;
    s16 pad;
    s32 orb;
    BOOL end;
    ORB7EFF *glow;
} ORB6KINOKOWORK;

/* ev_CapEffKinokoOMExec: a spark on the mushroom every frame, coloured by the orb, until it has shrunk to 0.2 */
static void Orb6KinokoEffUpdate(OMOBJ *obj)
{
    ORB6KINOKOWORK *work = obj->data;
    GXColor c;
    Vec pos;
    Vec scale;
    float s;
    float t;
    s32 no;

    if (BoardIsKill() || work->end) {
        omDelObjEx(boardObjMan, obj);
        return;
    }
    BoardModelPosGet(work->mdl, &pos);
    BoardModelScaleGet(work->mdl, &scale);
    s = scale.x;
    if (s > 1.0f) {
        s = 1.0f;
    }
    if (s <= 0.2f) {
        work->end = TRUE;
    }
    c.r = c.g = c.b = c.a = 255;
    switch (work->orb) {
        case ORB6_MUSHROOM:
            t = Orb6Rand();
            c.r = c.g = c.b = 192.0f + 63.0f * t;
            c.a = 192.0f + 63.0f * Orb6Rand();
            break;
        case ORB6_SUPER_SHROOM:
            t = Orb6Rand();
            c.r = 64.0f + 63.0f * t;
            c.g = c.b = 192.0f + 63.0f * t;
            c.a = 192.0f + 63.0f * Orb6Rand();
            break;
        case ORB6_SLUGGISH_SHROOM:
            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            c.a = 192.0f + 63.0f * Orb6Rand();
            break;
        case ORB6_METAL_MUSHROOM:
            t = Orb6Rand();
            c.r = c.g = c.b = 128.0f + 63.0f * t;
            c.a = 192.0f + 63.0f * Orb6Rand();
            break;
        case ORB6_CURSED_MUSHROOM:
            t = Orb6Rand();
            c.r = 128.0f + 32.0f * t;
            c.g = 32.0f + 32.0f * t;
            c.b = 128.0f + 32.0f * t;
            c.a = 128.0f + 63.0f * Orb6Rand();
            break;
    }
    t = 100.0f * s * (0.2f + 0.1f * Orb6Rand());
    no = Orb7KinokoGlowEffAdd(work->glow, &pos, 60.0f * (0.6f + 3.0f * (-0.5f + Orb6Rand())), 2, &c, t, 150.0f * s,
                              150.0f * s, 50.0f * s);
    if (no >= 0) {
        Orb7KinokoGlowEffTimeSet(work->glow, no, 1, 80.0f + 20.0f * (-0.5f + Orb6Rand()));
    }
}

/* the mushroom models (capsule.bin 0x44..0x48), MP6's status effect (GwPlayer byte 1: 1 two Dice Blocks, 2 three,
   3 slow, 4 metal, 6 cursed 1-5) and the sound as it goes into the player */
static void Orb6Kinoko(s32 player, s32 orb)
{
    ORB6KINOKOWORK *work;
    OMOBJ *eff;
    s32 file;
    s32 i;
    float t;
    float s;
    float h;
    float w;
    Vec ppos;
    Vec pos;

    switch (orb) {
        case ORB6_SUPER_SHROOM:
            file = 0x45;
            break;
        case ORB6_SLUGGISH_SHROOM:
            file = 0x47;
            break;
        case ORB6_METAL_MUSHROOM:
            file = 0x48;
            break;
        case ORB6_CURSED_MUSHROOM:
            file = 0x46;
            break;
        default:
            file = 0x44;
            break;
    }
    work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6KINOKOWORK), HU_MEMNUM_OVL);
    memset(work, 0, sizeof(ORB6KINOKOWORK));
    work->orb = orb;
    BoardCameraMotionWait(); /* mbev_CapWait */
    work->glow = Orb7GlowEffCreate2();
    if (orb == ORB6_CURSED_MUSHROOM) {
        Orb7GlowEffPatSet(work->glow, 0);
    }
    Orb7GlowEffBlendModeSet(work->glow, 1);
    BoardPlayerPosGet(player, &ppos);
    work->mdl = BoardModelCreate(OrbDataNum(file), NULL, 0);
    BoardModelPosSet(work->mdl, ppos.x, ppos.y + 250.0f, ppos.z);
    BoardModelScaleSet(work->mdl, 1.0f, 1.0f, 1.0f);
    BoardModelVisibilitySet(work->mdl, 0);
    Orb6UseEffCreate(player, orb);
    for (i = 0; i < 900 && Orb6UseEffModeGet(player) < 2; i++) {
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(work->mdl, 1);
    eff = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6KinokoEffUpdate);
    eff->data = work;
    for (i = 0; i < 30; i++) {
        s = 1.0f + sind(180.0f * (i / 30.0f));
        BoardModelScaleSet(work->mdl, s, s, s);
        HuPrcVSleep();
    }
    Orb6BonusCoinStart(player, orb, 0);
    for (i = 0; i < 60 || !Orb6BonusCoinCheck(player); i++) {
        BoardPlayerPosGet(player, &ppos);
        BoardModelPosSet(work->mdl, ppos.x, ppos.y + (250.0f + 0.1f * (100.0f * sind(360.0f * (i / 60.0f)))), ppos.z);
        HuPrcVSleep();
    }
    for (i = 1; i <= 10; i++) {
        t = i / 10.0f;
        BoardPlayerPosGet(player, &ppos);
        BoardModelPosGet(work->mdl, &pos);
        pos.y += t * ((ppos.y + 250.0f) - pos.y);
        BoardModelPosSetV(work->mdl, &pos);
        HuPrcVSleep();
    }
    HuAudMp6FXPlay((orb == ORB6_CURSED_MUSHROOM) ? 0x411 : 0x410);
    for (i = 0; i < 90; i++) {
        t = 1.0f - (i / 90.0f);
        h = 50.0f + 200.0f * (t * t);
        w = sind(180.0f * (t * t));
        BoardPlayerPosGet(player, &ppos);
        pos.x = ppos.x + 1.5f * (100.0f * (w * cosd(2.0f * (360.0f * t))));
        pos.z = ppos.z + 1.5f * (100.0f * (w * sind(2.0f * (360.0f * t))));
        pos.y = ppos.y + h;
        BoardModelPosSetV(work->mdl, &pos);
        BoardModelScaleSet(work->mdl, t, t, t);
        HuPrcVSleep();
    }
    switch (orb) {
        case ORB6_METAL_MUSHROOM:
            Orb7PlayerMetalSet(player, TRUE); /* mbPlayerMetalSet */
            OrbTurnFlagAdd(player, ORB_TURN_METAL); /* GwPlayer +2 bit 0x4, this move */
            break;
        case ORB6_CURSED_MUSHROOM:
            OrbEffectSet(player, ORB_EFFECT_CURSE, 1); /* status 6: dice type 3, 1 Dice Block of 1-5 */
            break;
    }
    omVibrate(player, 20, 4, 4);
    if (orb == ORB6_METAL_MUSHROOM) {
        HuAudMp6FXPlay(0x431);
    }
    else {
        HuPrcSleep(6);
    }
    for (i = 0; i < 600 && !work->end && Orb7GlowEffDispGet(work->glow) > 0; i++) {
        HuPrcVSleep();
    }
    work->end = TRUE;
    HuPrcVSleep();
    BoardModelKill(work->mdl);
    for (i = 0; i < 600 && Orb7GlowEffDispGet(work->glow) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(work->glow);
    HuMemDirectFree(work);
}

/* ==== the space orbs' events (capevent.s mbev_CapCall, capthrow.s mbev_Cap*) ================================
 * Landing on a rival's Space Orb: the pad rumbles, sound 0x40B, the space bursts open (ev_CapEffOpen) and the
 * orb leaves it, the camera goes to the lander (ev_CapsuleData +0x10), the lander turns to the front over 15
 * frames while the orb's character plays its scene (ev_CapsuleData +0, run after mbev_CapWait), then the
 * statuses come back and the camera returns to the lander (mbev_CapCameraViewSet). */

/* MP6 data numbers of the orb events: capsule.bin (dir 0xC) and capsulechar0/2/3, capsuleshop (0xD, 0xF, 0x10,
   0x13) are in data/orb6.bin (make_orb6.py) */
s32 Orb6DataNum(s32 mp6Num)
{
    s32 file = mp6Num & 0xFFFF;

    switch ((mp6Num >> 16) & 0xFF) {
        case 0x0D:
            return OrbDataNum(0x80 + file);
        case 0x0F:
            return OrbDataNum(0x88 + file);
        case 0x10:
            return OrbDataNum(0xA8 + file);
        case 0x13:
            return OrbDataNum(0xBC + file);
        default:
            return OrbDataNum(file);
    }
}

/* mbev_CapObjCreate: the model (a linked copy when 'link'), layer 3, visible */
static s16 Orb6ObjCreate(s32 mp6Num, BOOL link)
{
    s16 mdl = BoardModelCreate(Orb6DataNum(mp6Num), NULL, link);

    BoardModelLayerSet(mdl, 3);
    BoardModelVisibilitySet(mdl, 1);
    return mdl;
}

/* mbCoinAddDispExec(player, coins, dispF, instantF) / mbCoinDispCapsuleCreate / mbCoinDispKillCheck: MP6
   boards hand in their own (w01Dll), elsewhere MP4's coin counter stands in */
static const ORB6RTHOOKS *orb6RtHooks;

void Orb6RtHookSet(const ORB6RTHOOKS *hooks)
{
    orb6RtHooks = hooks;
}

static s32 Orb6CoinAddDispExec(s32 player, s32 coins, s32 dispF, s32 instantF)
{
    s32 have = BoardPlayerCoinsGet(player);
    s32 real = coins;
    s32 i;

    if (orb6RtHooks != NULL && orb6RtHooks->coinAddDispExec != NULL) {
        return orb6RtHooks->coinAddDispExec(player, coins, dispF, instantF);
    }
    if (have + real > 999) {
        real = 999 - have;
    }
    if (have + real < 0) {
        real = -have;
    }
    if (instantF) {
        BoardPlayerCoinsAdd(player, real);
    }
    else {
        for (i = 0; i < ((real < 0) ? -real : real); i++) {
            BoardPlayerCoinsAdd(player, (real < 0) ? -1 : 1);
            HuAudFXPlay((real < 0) ? 14 : 7);
            HuPrcSleep(6);
        }
    }
    if (real != 0) {
        HuAudFXPlay(15);
    }
    return real;
}

static s32 Orb6CoinDispCreate(Vec *pos, s32 coins)
{
    if (orb6RtHooks != NULL && orb6RtHooks->coinDispCapsuleCreate != NULL) {
        return orb6RtHooks->coinDispCapsuleCreate(pos, coins);
    }
    return BoardCoinChgCreate(pos, (s8)((coins < -99) ? -99 : (coins > 99) ? 99 : coins));
}

static BOOL Orb6CoinDispKillCheck(s32 id)
{
    if (orb6RtHooks != NULL && orb6RtHooks->coinDispKillCheck != NULL) {
        return orb6RtHooks->coinDispKillCheck(id);
    }
    return id < 0 || BoardCoinChgKillCheck(id) != 0;
}

static void Orb6MotShiftEndWait(s32 player)
{
    s16 mdl = BoardPlayerModelGet(player);
    s32 i;

    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionShiftIDGet(mdl) == -1) {
            break;
        }
    }
    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionEndCheck(mdl)) {
            break;
        }
    }
}

/* mbev_CapCoinDisp(player, coins, motF, waitF): the number over the player (+250); with motF the player is happy
   (MP6 standard move 12 with voice 0x243) or sad (13, voice 0x249) to the end of the move; with waitF it waits
   for the number and stands the player back to idle */
static s32 Orb6CapCoinDisp(s32 player, s32 coins, BOOL motF, BOOL waitF)
{
    s16 mdl = BoardPlayerModelGet(player);
    Vec pos;
    s32 id;
    s32 i;

    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    id = Orb6CoinDispCreate(&pos, coins);
    if (motF) {
        /* MP4's own happy / sad board moves: they carry the character's voice, as mbPlayerWinLoseVoicePlay */
        BoardPlayerMotionShiftSet(player, (coins > 0) ? 12 : 13, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb6MotShiftEndWait(player);
    }
    if (waitF) {
        for (i = 0; i < 900 && !Orb6CoinDispKillCheck(id); i++) {
            HuPrcVSleep();
        }
        if (motF) {
            BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            for (i = 0; i < 600 && BoardModelMotionShiftIDGet(mdl) != -1; i++) {
                HuPrcVSleep();
            }
        }
    }
    return id;
}

/* mbev_CapPlayerMotShiftWait(player, mot, attr, shiftF): shift (8 frames) or set; a looped move waits for the
   shift only, else for the move's end too */
static void Orb6PlayerMotShiftWait(s32 player, s32 mot, u32 attr, BOOL shiftF)
{
    s16 mdl = BoardPlayerModelGet(player);
    s32 i;

    if (shiftF) {
        BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, attr);
        if (attr & HU3D_MOTATTR_LOOP) {
            for (i = 0; i < 600; i++) {
                HuPrcVSleep();
                if (BoardModelMotionShiftIDGet(mdl) == -1) {
                    break;
                }
            }
        }
        else {
            Orb6MotShiftEndWait(player);
        }
    }
    else {
        BoardPlayerMotionStart(player, mot, attr);
        if (!(attr & HU3D_MOTATTR_LOOP)) {
            for (i = 0; i < 600; i++) {
                HuPrcVSleep();
                if (!BoardModelMotionEndCheck(mdl)) {
                    break;
                }
            }
        }
    }
}

/* ev_CapCoinAdd(eff, player, coins, high): the coins drop one by one out of the air onto the player (600 over
   with 'high', else 300; every 5 / 3 / 2 / 1 frames for up to 5 / 10 / 20 / more), caught 150 over the player;
   then the coins go in (mbCoinAddDispExec instant) and mbev_CapCoinDisp with the happy move */
static void Orb6CapCoinAdd(ORB7EFF *eff, s32 player, s32 coins, BOOL high)
{
    s32 wait = (coins <= 5) ? 5 : (coins <= 10) ? 3 : (coins <= 20) ? 2 : 1;
    Vec pos;
    Vec ppos;
    Vec vel;
    s32 no;
    s32 i;

    if (coins <= 0) {
        return;
    }
    for (i = 0; i < coins; i++) {
        BoardPlayerPosGet(player, &ppos);
        pos = ppos;
        pos.y += high ? 600.0f : 300.0f;
        pos.x += 0.5f * (100.0f * (-0.5f + Orb6Rand()));
        vel.x = vel.y = vel.z = 0.0f;
        no = Orb7CoinEffAdd(eff, &pos, &vel, 30, 4, 0.75f, 4.9f);
        if (no >= 0) {
            Orb7CoinEffMaxYSet(eff, no, 150.0f + ppos.y);
        }
        HuPrcSleep(wait);
    }
    for (i = 0; i < 900 && Orb7CoinEffNumGet(eff) > 0; i++) {
        HuPrcVSleep();
    }
    Orb6CoinAddDispExec(player, coins, 0, 1);
    Orb6CapCoinDisp(player, coins, TRUE, TRUE);
}

/* mbPlayerRotateStart(player, deg, time): the turn runs by itself (an object) */
typedef struct orb6_rot_work {
    s32 player;
    s32 t;
    s32 time;
    float from;
    float to;
} ORB6ROTWORK;

static void Orb6PlayerRotateUpdate(OMOBJ *obj)
{
    ORB6ROTWORK *w = obj->data;

    if (BoardIsKill() || w->t >= w->time) {
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    w->t++;
    BoardPlayerRotYSet(w->player, Orb7AngleSumLerp((float)w->t / w->time, w->from, w->to));
}

static void Orb6PlayerRotateStart(s32 player, float deg, s32 time)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb6PlayerRotateUpdate);
    ORB6ROTWORK *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6ROTWORK), HU_MEMNUM_OVL);
    Vec rot;

    BoardPlayerRotGet(player, &rot);
    w->player = player;
    w->t = 0;
    w->time = time;
    w->from = rot.y;
    w->to = deg;
    obj->data = w;
}

/* ---- ev_CapEffOpen: the space bursts open: two rings (in 1 / out 10, type 0, 1 x 2 x 100; in 3 / out 10, type 1,
   2 x 2.5 x 200, random colours), then for 25 frames three rays a frame (life 10-15, 200-250 long) and up to 5
   sparks (MasuHit) a frame fading with cos(90 t). Flat (work +8 = 1): on the space, rings lying down (-90),
   rays and sparks spread over half spheres. Standing (a roadblock, work +8 = 0): 100 up, rings facing the
   camera (mbCameraRotGet), rays and sparks all around ------------------------------------------------------ */
typedef struct orb6_open_work {
    s32 space;
    s32 time;
    BOOL flat;
    Vec offset;
} ORB6OPENWORK;

static void Orb6EffOpenMain(void)
{
    ORB6OPENWORK *work = HuPrcCurrentGet()->user_data;
    ORB7EFF *ray = Orb7StarEffCreate(1.0f, 0.0f);
    ORB7EFF *ring = Orb7RingEffCreate();
    ORB7EFF *hit = Orb7ShootEffCreate();
    GXColor color;
    Vec base;
    Vec pos;
    Vec rotA;
    Vec rotB;
    Vec scale;
    float fade;
    float size;
    s32 life;
    s32 i;
    s32 j;

    BoardSpacePosGet(0, work->space, &base);
    VECAdd(&base, &work->offset, &base);
    base.y += 5.0f;
    if (work->flat) {
        rotA.x = -90.0f;
        rotA.y = rotA.z = 0.0f;
    }
    else {
        BoardCameraRotGet(&rotA); /* mbCameraRotGet */
    }
    scale.x = 1.0f;
    scale.y = 2.0f;
    scale.z = 100.0f;
    Orb7EffColorSet(&color, BoardRandMod(0x8000));
    Orb7RingEffAdd(ring, &base, &rotA, &scale, 1, 10, 0, &color);
    scale.x = 2.0f;
    scale.y = 2.5f;
    scale.z = 200.0f;
    Orb7EffColorSet(&color, BoardRandMod(0x8000));
    Orb7RingEffAdd(ring, &base, &rotA, &scale, 3, 10, 1, &color);
    for (i = 0; i <= work->time; i++) {
        fade = cosd(90.0f * ((float)i / work->time));
        BoardSpacePosGet(0, work->space, &base);
        VECAdd(&base, &work->offset, &base);
        for (j = 0; j < 3; j++) {
            pos = base;
            if (work->flat) {
                rotA.x = 180.0f * (-0.5f + Orb6Rand());
                rotA.y = 360.0f * Orb6Rand();
                rotA.z = 180.0f * (-0.5f + Orb6Rand());
                rotB.x = 180.0f * (-0.5f + Orb6Rand());
                rotB.y = rotA.y + 60.0f * Orb6Rand();
                rotB.z = 180.0f * (-0.5f + Orb6Rand());
            }
            else {
                rotA.x = 360.0f * Orb6Rand();
                rotA.y = 360.0f * Orb6Rand();
                rotA.z = 360.0f * Orb6Rand();
                rotB.x = rotA.x + 60.0f * (-0.5f + Orb6Rand());
                rotB.y = rotA.y + 60.0f * (-0.5f + Orb6Rand());
                rotB.z = rotA.z + 60.0f * (-0.5f + Orb6Rand());
            }
            life = 10.0f + 5.0f * Orb6Rand();
            Orb7StarEffAdd(ray, &pos, &rotA, &rotB, life, 200.0f * (1.0f + 0.25f * Orb6Rand()));
        }
        Orb7StarEffAlphaSet(ray, fade);
        for (j = 0; j < 5.0f * fade; j++) {
            pos = base;
            if (work->flat) {
                rotA.x = 180.0f * (-0.5f + Orb6Rand());
                rotA.y = 360.0f * Orb6Rand();
                rotA.z = 180.0f * (-0.5f + Orb6Rand());
                rotB.x = 180.0f * (-0.5f + Orb6Rand());
                rotB.y = 360.0f * Orb6Rand();
                rotB.z = 180.0f * (-0.5f + Orb6Rand());
            }
            else {
                rotA.x = 360.0f * Orb6Rand();
                rotA.y = 360.0f * Orb6Rand();
                rotA.z = 360.0f * Orb6Rand();
                rotB.x = 360.0f * (-0.5f + Orb6Rand());
                rotB.y = 360.0f * (-0.5f + Orb6Rand());
                rotB.z = 360.0f * (-0.5f + Orb6Rand());
            }
            life = 10.0f + 5.0f * Orb6Rand();
            size = fade * (50.0f * (1.0f + 0.5f * Orb6Rand()));
            Orb7ShootEffAdd(hit, &pos, &rotA, &rotB, life, 100.0f * (2.0f + Orb6Rand()), size);
        }
        HuPrcVSleep();
    }
    Orb7StarEffKill(ray);
    Orb7RingEffKill(ring);
    Orb7ShootEffKill(hit);
    HuPrcEnd();
}

static void Orb6EffOpenDestroy(void)
{
    HuMemDirectFree(HuPrcCurrentGet()->user_data);
}

/* a roadblock opened at the start of a step (mbev_CapEffOpenCreate with flatF 0): what lay there, for the
   arrival (mbev_CapCall b = 1: capsuleMasuType / capsuleMasuId / capsulePlayer / capsuleMasuPlayer) */
static s32 orb6CapMasuType = -1;
static s32 orb6CapMasuId = -1;
static s32 orb6CapPlayer = -1;
static s32 orb6CapMasuPlayer = -1;

/* mbev_CapEffOpenCreate(player, space, burstF, flatF, keepF): the burst runs by itself (burstF). Flat with
   keepF 1 (a Space Orb landed on) leaves the orb where it is; flat with keepF 0 takes it off; standing (a
   roadblock passed) remembers it for the arrival and takes it off */
static void Orb6EffOpenCreateEx(s32 player, s32 space, BOOL burstF, BOOL flatF, BOOL keepF)
{
    if (burstF) {
        HUPROCESS *proc = HuPrcChildCreate(Orb6EffOpenMain, 0x2004, 0x6000, 0, boardMainProc);
        ORB6OPENWORK *work = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6OPENWORK), HU_MEMNUM_OVL);

        memset(work, 0, sizeof(ORB6OPENWORK));
        work->space = space;
        work->time = 0x19;
        work->flat = flatF;
        if (!flatF) {
            work->offset.y += 100.0f;
        }
        proc->user_data = work;
        HuPrcDestructorSet2(proc, Orb6EffOpenDestroy);
    }
    if (flatF) {
        if (!keepF) {
            OrbMasuClear(space);
        }
    }
    else {
        orb6CapMasuType = OrbMasuGet(space);
        orb6CapMasuId = space;
        orb6CapPlayer = player;
        orb6CapMasuPlayer = OrbMasuOwnerGet(space);
        OrbMasuClear(space);
    }
}

/* mbev_CapEffOpenCreate(player, space, 1, 1, 1): a Space Orb landed on bursts, the orb stays on the space */
static void Orb6EffOpenCreate(s32 space)
{
    Orb6EffOpenCreateEx(-1, space, TRUE, TRUE, TRUE);
}

typedef struct orb6_ev_work {
    s32 lander;
    s32 owner;
    s32 orb;
    s32 space;
} ORB6EVWORK;

/* ---- Spiny (capthrow.s mbev_CapTogezo, ev_CapTogezoOMExec) ---------------------------------------------
 * A Spiny (capsulechar2 0) drops spinning and growing from 350 over the lander (138 frames, sound 0x41F) while
 * the lander looks up (MP6 move 0x17), waits (0x19), and is pricked three times (sound 0x420, rumble 20/7/3,
 * coin sparks and a hit ring): first where they stand, then at two spots 100-250 away and 250-450 up that
 * they hop to (24 frames each) as a new Spiny falls there. Each prick loses 3 coins (the third: up to 10 in
 * all) that burst out; the Spinies bounce off. The lander tumbles back to the space (move 0x22, 36 frames,
 * 500 high) and shows the loss; the owner gets the coins dropped on them (dissolve to the owner). */
typedef struct orb6_togezo {
    s16 mdl;
    s16 pad;
    s32 state;
    BOOL spin;
    s32 t;
    s32 time;
    Vec pos;
    Vec vel;
    Vec rot;
    Vec target;
} ORB6TOGEZO;

static void Orb6TogezoUpdate(OMOBJ *obj)
{
    ORB6TOGEZO *w = obj->data;
    float t;
    float elev;
    float dir;
    Vec p;

    if (BoardIsKill()) {
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    switch (w->state) {
        case 0:
            t = (float)++w->t / w->time;
            w->rot.y = 720.0f * t;
            BoardModelPosSetV(w->mdl, &w->pos);
            BoardModelRotSetV(w->mdl, &w->rot);
            BoardModelScaleSet(w->mdl, t, t, t);
            BoardModelVisibilitySet(w->mdl, 1);
            if (t >= 1.0f) {
                w->state++;
                w->t = 0;
                w->time = 12;
            }
            break;
        case 1:
            t = (float)++w->t / w->time;
            w->rot.x = Orb7AngleSumLerp(t, w->rot.x, 90.0f);
            if (!w->spin) {
                w->rot.y = 360.0f * t;
            }
            Orb7VecChase(&w->pos, &w->target, &p, t * t);
            BoardModelPosSetV(w->mdl, &p);
            BoardModelRotSetV(w->mdl, &w->rot);
            BoardModelVisibilitySet(w->mdl, 1);
            if (t >= 1.0f) {
                /* it bounces off to the side: 90 or 270 +-15, 45-55 up, speed 35 */
                dir = (BoardRandMod(0x8000) & 1) ? 90.0f : 270.0f;
                dir += 30.0f * (0.5f - Orb6Rand());
                elev = 45.0f + 10.0f * Orb6Rand();
                w->vel.x = 35.0f * (cosd(elev) * sind(dir));
                w->vel.z = 35.0f * (cosd(elev) * cosd(dir));
                w->vel.y = t * sind(elev); /* MP6 multiplies by the step's t (1), not the speed */
                w->t = 0;
                w->time = 30;
                BoardModelPosGet(w->mdl, &w->pos);
                w->pos.y += 100.0f;
                w->state++;
            }
            break;
        default:
            t = (float)++w->t / w->time;
            VECAdd(&w->pos, &w->vel, &w->pos);
            w->vel.y -= 1.6333333;
            w->rot.z += 2.5f * Orb6Rand();
            BoardModelPosSetV(w->mdl, &w->pos);
            BoardModelRotSetV(w->mdl, &w->rot);
            if (t >= 1.0f) {
                BoardModelVisibilitySet(w->mdl, 0);
                HuMemDirectFree(w);
                omDelObjEx(boardObjMan, obj);
            }
            break;
    }
}

static ORB6TOGEZO *Orb6TogezoCreate(s16 mdl)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6TogezoUpdate);
    ORB6TOGEZO *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6TOGEZO), HU_MEMNUM_OVL);

    memset(w, 0, sizeof(ORB6TOGEZO));
    w->mdl = mdl;
    obj->data = w;
    return w;
}

static void Orb6Togezo(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 owner = ev->owner;
    s32 space = GWPlayer[lander].space_curr;
    ORB7EFF *glow = Orb7GlowEffCreate2();
    ORB7EFF *ring = Orb7RingHitEffCreate();
    ORB7EFF *coinEff = Orb7CoinEffCreate();
    static GXColor ringColor = { 0xFF, 0xFF, 0x7F, 0xFF }; /* capsuleRingColor */
    s32 motLook;
    s32 motWait;
    s32 motTumble;
    s16 mdls[3];
    s16 mdlFirst;
    ORB6TOGEZO *tg;
    Vec lpos;
    Vec spot[3];
    Vec cur;
    Vec p;
    Vec rot;
    Vec vel;
    Vec scale;
    float ang;
    float r;
    float elev;
    float speed;
    float t;
    s32 lost = 0;
    s32 taken = 0;
    s32 n = 0;
    s32 i;
    s32 j;

    BoardCameraMotionWait(); /* mbev_CapWait */
    Orb7CoinGlowSet(coinEff, glow);
    BoardPlayerPosGet(lander, &lpos);
    motLook = Orb6PlayerMotionCreate(lander, 0x930017, 0x14);
    motWait = Orb6PlayerMotionCreate(lander, 0x930019, 0x14);
    motTumble = Orb6PlayerMotionCreate(lander, 0x930022, 0x15);
    mdlFirst = Orb6ObjCreate(0xF0000, FALSE); /* the first copy only loads the model (MP6 keeps it hidden) */
    BoardModelVisibilitySet(mdlFirst, 0);
    mdls[0] = Orb6ObjCreate(0xF0000, TRUE);
    BoardModelVisibilitySet(mdls[0], 0);
    tg = Orb6TogezoCreate(mdls[0]);
    tg->state = 0;
    tg->spin = TRUE;
    tg->time = 0x8A;
    tg->pos = lpos;
    tg->pos.y += 350.0f;
    tg->target = lpos;
    tg->target.y += 150.0f;
    HuAudMp6FXPlay(0x41F);
    BoardPlayerMotionShiftSet(lander, motLook, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    Hu3DData[BoardModelIDGet(BoardPlayerModelGet(lander))].motShiftWork.time = 3.0f;
    HuPrcSleep(120);
    BoardPlayerMotionShiftSet(lander, motWait, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    /* the two spots the lander is pricked up to */
    ang = 360.0f * Orb6Rand();
    for (i = 0; i < 3; i++) {
        r = 100.0f * (1.0f + 1.5f * Orb6Rand());
        spot[i].x = lpos.x + r * sind(ang);
        spot[i].y = lpos.y + 100.0f * (2.5f + 2.0f * Orb6Rand());
        spot[i].z = lpos.z + r * cosd(ang);
        ang += 60.0f + 60.0f * Orb6Rand();
    }
    spot[0] = lpos;
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            HuPrcSleep(24);
            BoardPlayerMotionShiftSet(lander, Orb6StdMotion(lander, 9), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            BoardPlayerPosGet(lander, &cur);
        }
        else {
            mdls[i] = Orb6ObjCreate(0xF0000, TRUE);
            BoardModelVisibilitySet(mdls[i], 0);
            tg = Orb6TogezoCreate(mdls[i]);
            tg->state = 1;
            tg->spin = FALSE;
            tg->time = 0x18;
            tg->pos = spot[i];
            tg->pos.y += 500.0f;
            tg->rot.x = 90.0f;
            tg->rot.y = 0.0f;
            tg->rot.z = 60.0f * (-0.5f + Orb6Rand());
            tg->target = spot[i];
            tg->target.y += 150.0f;
            for (j = 0; j <= 24; j++) {
                t = j / 24.0f;
                rot.x = rot.z = 0.0f;
                rot.y = (i & 1) ? 360.0f * t : 360.0f * -t;
                Orb7VecChase(&cur, &spot[i], &p, t);
                p.y += 1.5 * (100.0 * sind(180.0f * t));
                BoardPlayerPosSetV(lander, &p);
                BoardPlayerRotSetV(lander, &rot);
                HuPrcVSleep();
            }
            BoardPlayerMotionStart(lander, Orb6StdMotion(lander, 1), 0);
            BoardPlayerMotionShiftSet(lander, Orb6StdMotion(lander, 9), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            BoardPlayerPosGet(lander, &cur);
        }
        HuAudMp6FXPlay(0x420);
        if (i < 2) {
            n = 3;
            lost += n;
        }
        else {
            n = 10 - lost;
        }
        if (BoardPlayerCoinsGet(lander) < n) {
            n = BoardPlayerCoinsGet(lander);
        }
        Orb6CoinAddDispExec(lander, -n, 0, 1);
        taken += n;
        ang = 360.0f * Orb6Rand();
        for (j = 0; j < n; j++) {
            ang += 360.0f / n;
            p = cur;
            p.y += 100.0f;
            elev = 70.0f + 15.0f * Orb6Rand();
            speed = 65.0f * (0.8f + 0.3f * Orb6Rand());
            vel.x = speed * (cosd(elev) * sind(ang));
            vel.z = speed * (cosd(elev) * cosd(ang));
            vel.y = speed * sind(elev);
            Orb7CoinEffAdd(coinEff, &p, &vel, 30, 0, 0.75f, 4.9f);
        }
        BoardPlayerPosGet(lander, &p);
        p.y += 150.0f;
        rot.x = 45.0f * Orb6Rand();
        rot.y = 360.0f * Orb6Rand();
        rot.z = 0.0f;
        Orb7CoinGlowEffAdd(glow, &p, &rot);
        scale.x = 0.5f;
        scale.y = 3.0f;
        scale.z = 100.0f * (1.0f + 0.25f * Orb6Rand());
        Orb7RingEffAdd(ring, &p, &rot, &scale, 1, 12, 2, &ringColor); /* mbev_CapEffRingHitAdd */
        omVibrate(lander, 20, 7, 3);
    }
    /* tumbling back to the space */
    BoardPlayerMotionShiftSet(lander, motTumble, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (j = 0; j <= 36; j++) {
        t = j / 36.0f;
        rot.x = 360.0f * t;
        rot.y = 360.0f * t;
        rot.z = 0.0f;
        BoardSpacePosGet(0, space, &lpos);
        Orb7VecChase(&cur, &lpos, &p, t);
        p.y += 5.0 * (100.0 * sind(180.0f * t));
        BoardPlayerPosSetV(lander, &p);
        BoardPlayerRotSetV(lander, &rot);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, Orb6StdMotion(lander, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (taken > 0) {
        Orb6CapCoinDisp(lander, -taken, FALSE, TRUE);
        Orb6DissolveOut();
        Orb7CameraPlayerSnap(owner);
        Orb6DissolveIn(30); /* mbWipeDissolveFadeIn: 30 frames */
        Orb6CapCoinAdd(coinEff, owner, taken, TRUE);
    }
    else {
        HuPrcSleep(60);
    }
    Orb6PlayerMotShiftWait(owner, Orb6StdMotion(owner, 1), HU3D_MOTATTR_LOOP, TRUE);
    Orb6PlayerMotShiftWait(lander, Orb6StdMotion(lander, 1), HU3D_MOTATTR_LOOP, TRUE);
    /* ev_CapWorkClose */
    for (i = 0; i < 900 && Orb7CoinEffNumGet(coinEff) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7CoinEffKill(coinEff);
    Orb7GlowEffKill(glow);
    Orb7RingEffKill(ring);
    BoardModelKill(mdlFirst);
    for (i = 0; i < 3; i++) {
        BoardModelKill(mdls[i]);
    }
    BoardPlayerMotionKill(lander, motLook);
    BoardPlayerMotionKill(lander, motWait);
    BoardPlayerMotionKill(lander, motTumble);
}

/* ---- the players' hop / eject movers (capevent.s mbev_CapPlayerMove*, mbev_CapPlayerMoveObjExec) ----------
 * state 0: the player flies (pos += vel, vel.y -= gravity) until down on the floor (their space's height, or a
 * set minimum), then shifts to the landing move (loop) or idle; 4 = done. */
typedef struct orb6_mover {
    s32 player;
    s32 state;
    s32 startMot; /* MP6 standard move, -1 none */
    s32 landMot;
    BOOL startF;
    BOOL landF;
    BOOL masuY;
    float minY;
    float gravity;
    Vec pos;
    Vec vel;
} ORB6MOVER;

static OMOBJ *orb6MoverObj[4];

static void Orb6MoverUpdate(OMOBJ *obj)
{
    ORB6MOVER *w = obj->data;
    float floor;
    Vec p;

    if (w->state == 0 && !BoardIsKill()) {
        VECAdd(&w->pos, &w->vel, &w->pos);
        w->vel.y -= w->gravity;
        if (w->masuY) {
            BoardSpacePosGet(0, GWPlayer[w->player].space_curr, &p);
            floor = p.y;
        }
        else {
            floor = w->minY;
        }
        if (w->pos.y <= floor) {
            w->pos.y = floor;
            w->state = 4;
            if (w->landF && w->landMot != -1) {
                BoardPlayerMotionShiftSet(w->player, Orb6StdMotion(w->player, w->landMot), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            else {
                BoardPlayerMotionShiftSet(w->player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
        }
        BoardPlayerPosSetV(w->player, &w->pos);
    }
    if (BoardIsKill() || w->state == 4 || orb6MoverObj[w->player & 3] != obj) {
        if (orb6MoverObj[w->player & 3] == obj) {
            orb6MoverObj[w->player & 3] = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
    }
}

static ORB6MOVER *Orb6MoverCreate(s32 player)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6MoverUpdate);
    ORB6MOVER *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6MOVER), HU_MEMNUM_OVL);

    orb6MoverObj[player & 3] = obj;
    memset(w, 0, sizeof(ORB6MOVER));
    obj->data = w;
    w->player = player;
    w->masuY = TRUE;
    BoardPlayerPosGet(player, &w->pos);
    w->minY = w->pos.y;
    w->gravity = 6.5333333f;
    return w;
}

/* mbev_CapPlayerMoveHitCreate(player, 1, landF): someone else on the space hops in surprise (standard move 9,
   up at 60) and lands on the space (move 6 with landF, else idle) */
static void Orb6PlayerMoveHitCreate(s32 player, BOOL landF)
{
    ORB6MOVER *w = Orb6MoverCreate(player);

    w->startMot = 9;
    w->landMot = landF ? 6 : -1;
    w->startF = TRUE;
    w->landF = landF;
    w->vel.y = 60.0f;
    w->state = 0;
    BoardPlayerMotionStart(player, Orb6StdMotion(player, 9), 0);
}

/* mbev_CapPlayerMoveEjectCreate(player, landF): thrown up at 80 from where they are, no start move */
static ORB6MOVER *Orb6PlayerMoveEjectCreate(s32 player, BOOL landF)
{
    ORB6MOVER *w = Orb6MoverCreate(player);

    w->startMot = -1;
    w->landMot = landF ? 6 : -1;
    w->startF = TRUE;
    w->landF = landF;
    w->vel.y = 80.0f;
    w->state = 0;
    return w;
}

/* mbev_CapPlayerMoveObjCheck: TRUE when the player is not flying */
static BOOL Orb6PlayerMoveDone(s32 player)
{
    OMOBJ *obj = orb6MoverObj[player & 3];

    return obj == NULL || ((ORB6MOVER *)obj->data)->state >= 1;
}

static void Orb6PlayerMoveWaitAll(void)
{
    s32 i;
    s32 guard;

    for (guard = 0; guard < 900; guard++) {
        for (i = 0; i < 4; i++) {
            if (!Orb6PlayerMoveDone(i)) {
                break;
            }
        }
        if (i >= 4) {
            break;
        }
        HuPrcVSleep();
    }
}

/* mbev_CapPlayerIdleWait: everyone back to idle (mbPlayerMotIdleSet), then the shifts done */
static void Orb6PlayerIdleWait(void)
{
    s32 i;
    s32 guard;

    for (i = 0; i < 4; i++) {
        BoardPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP); /* no-op when already idle */
    }
    for (guard = 0; guard < 600; guard++) {
        for (i = 0; i < 4; i++) {
            if (BoardModelMotionShiftIDGet(BoardPlayerModelGet(i)) != -1) {
                break;
            }
        }
        if (i >= 4) {
            break;
        }
        HuPrcVSleep();
    }
}

/* mbCameraMoveMasu(space, 0, offset, zoom, -1, time): the camera onto a space (time -1: at once) */
static s16 orb6CamMdl = -1;

static void Orb6CameraMasuSet(s32 space, Vec *offset, s32 time)
{
    Vec pos;

    if (orb6CamMdl < 0 || BoardModelIDGet(orb6CamMdl) < 0) {
        orb6CamMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_BOARD, 10), NULL, 1);
        BoardModelVisibilitySet(orb6CamMdl, 0);
    }
    BoardSpacePosGet(0, space, &pos);
    BoardModelPosSetV(orb6CamMdl, &pos);
    BoardCameraMotionStartEx(orb6CamMdl, NULL, offset, -1.0f, -1.0f, (time < 0) ? 1 : time);
}

static void Orb6CameraMasuEnd(void)
{
    if (orb6CamMdl >= 0) {
        BoardModelKill(orb6CamMdl);
    }
    orb6CamMdl = -1;
}

/* mbWinCreate(2, mess, -1) + mbWinTopWait with MP6's line (messdata bank 0x36 / 0x37) */
static char orb6WinText[256];

static void Orb6Say(const char *text)
{
    orb6WinText[0] = 0;
    OrbTextCat(orb6WinText, sizeof(orb6WinText), text);
    OrbTextCat(orb6WinText, sizeof(orb6WinText), "\xFF");
    BoardWinCreate(2, (uintptr_t)orb6WinText, -1);
    BoardWinWait();
    BoardWinKill();
}

static void Orb6HookPosGet(s16 mdl, char *name, Vec *out)
{
    Mtx mtx;
    s16 id = BoardModelIDGet(mdl);

    Hu3DMotionCalc(id);
    Hu3DModelObjMtxGet(id, name, mtx);
    out->x = mtx[0][3];
    out->y = mtx[1][3];
    out->z = mtx[2][3];
}

/* ---- Piranha Plant (capthrow.s mbev_CapPakkun) ------------------------------------------------------------
 * The camera goes onto the space (21 frames); the lander looks down (0x17), then is startled (0x48); dust
 * bursts out of the ground for 3 frames (32 a frame); Piranha Plant (capsulechar2 4, moves 5-7) grows out of
 * the space (sound 0x42D, 10 frames) and swallows the lander (0x44) into its mouth (itemhook_C); anyone else on
 * the space hops. It chews (sound 0x42E, 120 frames) when there are coins, spits the lander out (0x42F, 0x45)
 * high into the air with half their coins (rounded up) gone; the lander falls back (move 6). "Half of your coins
 * were stolen!" (0x360004) / "None of your coins were taken because you don't have any!" (0x360005); the owner
 * gets them dropped on them. */
static void Orb6PakkunDust(ORB7EFF *eff, Vec *at, BOOL first)
{
    GXColor color;
    Vec pos;
    Vec vel;
    float r;
    float ang;
    float sp;
    float c;
    float step;
    float rot;
    float size;

    r = 100.0f * Orb6Rand();
    ang = 360.0f * Orb6Rand();
    sp = 0.05f * (100.0f * Orb6Rand());
    pos.x = at->x + r * sind(ang);
    pos.y = first ? (at->y + 0.5f * (100.0f * Orb6Rand()) + 50.0f) : (at->y + 0.5f * (100.0f * Orb6Rand()));
    pos.z = at->z + r * cosd(ang);
    vel.x = sp * sind(ang);
    vel.y = 0.0f;
    vel.z = sp * cosd(ang);
    c = Orb6Rand();
    color.r = color.g = color.b = 192.0f + 63.0f * c;
    color.a = first ? (127.0f + 63.0f * Orb6Rand()) : (192.0f + 63.0f * Orb6Rand());
    step = 0.33f + 0.2f * Orb6Rand();
    rot = first ? (-0.5f + Orb6Rand()) : (2.0f * (-0.5f + Orb6Rand()));
    size = first ? (100.0f * (1.0f + 0.5f * Orb6Rand())) : (100.0f * (2.0f + Orb6Rand()));
    Orb7ExplodeEffAdd(eff, &pos, &vel, &color, size, rot, step);
}

static void Orb6Pakkun(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 owner = ev->owner;
    s32 space = GWPlayer[lander].space_curr;
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    ORB7EFF *coinEff = Orb7CoinEffCreate();
    s16 mdl;
    s16 lmdl;
    s32 motStartle;
    s32 motSwallow;
    s32 motSpit;
    s32 motLook;
    s32 coins;
    s32 se;
    s32 i;
    s32 j;
    float t;
    Vec lpos;
    Vec lpos0;
    Vec hook;
    Vec d;
    Vec p;
    Vec offset;
    ORB6MOVER *mv;

    BoardCameraMotionWait(); /* mbev_CapWait */
    BoardPlayerPosGet(lander, &lpos);
    lpos0 = lpos;
    mdl = Orb6ObjCreate(0xF0004, FALSE);
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0005));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0006));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0007));
    BoardSpacePosGet(0, space, &p);
    BoardModelPosSetV(mdl, &p); /* mbev_CapObjPosSet: kept on the space */
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_NONE);
    BoardModelVisibilitySet(mdl, 0);
    motStartle = Orb6PlayerMotionCreate(lander, 0x930048, 0x14);
    motSwallow = Orb6PlayerMotionCreate(lander, 0x930044, 0x15);
    motSpit = Orb6PlayerMotionCreate(lander, 0x930045, 0x16);
    motLook = Orb6PlayerMotionCreate(lander, 0x930017, 0x14);
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb6CameraMasuSet(space, &offset, 0x15);
    BoardPlayerMotionShiftSet(lander, motLook, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(60);
    Orb6PlayerMotShiftWait(lander, motStartle, HU3D_MOTATTR_NONE, TRUE);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 32; j++) {
            Orb6PakkunDust(explode, &lpos, TRUE);
        }
        HuPrcVSleep();
    }
    HuAudMp6FXPlay(0x42D);
    BoardModelVisibilitySet(mdl, 1);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_NONE);
    BoardModelMotionTimeSet(mdl, 0.0f);
    BoardModelMotionSpeedSet(mdl, 0.5f);
    BoardModelScaleSet(mdl, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        if (i != lander && GWPlayer[i].space_curr == space) {
            Orb6PlayerMoveHitCreate(i, FALSE);
        }
    }
    BoardPlayerMotionShiftSet(lander, motSwallow, 0.0f, 5.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 10; i++) {
        t = i / 9.0f;
        if (t > 1.0f) {
            t = 1.0f;
        }
        BoardModelScaleSet(mdl, t, t, t);
        Orb6HookPosGet(mdl, "itemhook_C", &hook);
        if (hook.y > lpos.y) {
            hook.y = lpos.y;
        }
        VECSubtract(&hook, &lpos, &d);
        VECScale(&d, &d, i / 9.0f);
        VECAdd(&lpos, &d, &p);
        BoardPlayerPosSetV(lander, &p);
        for (j = 0; j < 2; j++) {
            Orb6PakkunDust(explode, &lpos, FALSE);
        }
        HuPrcVSleep();
    }
    lmdl = BoardPlayerModelGet(lander);
    BoardModelVisibilitySet(lmdl, 0);
    omVibrate(lander, 20, 7, 3);
    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionEndCheck(mdl) && BoardModelMotionShiftIDGet(mdl) == -1) {
            break;
        }
    }
    coins = (BoardPlayerCoinsGet(lander) + 1) / 2;
    se = HuAudMp6FXPlay(0x42E);
    if (coins >= 1) {
        BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        HuPrcSleep(120);
    }
    if (se != -1) {
        HuAudFXStop(se);
    }
    HuAudMp6FXPlay(0x42F);
    BoardModelMotionShiftSet(mdl, 3, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    HuPrcSleep(38);
    Orb6HookPosGet(mdl, "itemhook_C", &hook);
    BoardPlayerMotionStart(lander, motSpit, 0);
    BoardModelVisibilitySet(lmdl, 1);
    p.x = lpos0.x;
    p.y = hook.y;
    p.z = lpos0.z;
    BoardPlayerPosSetV(lander, &p);
    mv = Orb6PlayerMoveEjectCreate(lander, TRUE);
    mv->minY = lpos0.y; /* mbev_CapPlayerMoveMinYSet */
    mv->masuY = FALSE;
    mv->gravity = 3.2666667f; /* mbev_CapPlayerMoveVelSet */
    mv->vel.x = 0.0f;
    mv->vel.y = 35.0f;
    mv->vel.z = 0.0f;
    Orb6CoinAddDispExec(lander, -coins, 0, 1);
    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionEndCheck(mdl) && BoardModelMotionShiftIDGet(mdl) == -1) {
            break;
        }
    }
    for (i = 0; i < 15; i++) {
        t = i / 15.0f;
        BoardModelScaleSet(mdl, 1.0f - t, 1.0f - t, 1.0f - t);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    Orb6PlayerMoveWaitAll();
    if (coins != 0) {
        Orb6CapCoinDisp(lander, -coins, FALSE, TRUE);
        Orb6Say("Half of your coins were stolen!"); /* 0x360004 */
    }
    else {
        Orb6Say("None of your coins were taken because\nyou don't have any!"); /* 0x360005 */
    }
    if (coins != 0) {
        Orb6DissolveOut();
        Orb7CameraPlayerSnap(owner); /* mbCameraMoveMasu(owner's space, 0, (0, 100, 0), 2000, -1, -1) */
        Orb6DissolveIn(30); /* mbWipeDissolveFadeIn: 30 frames */
        Orb6CapCoinAdd(coinEff, owner, coins, TRUE);
    }
    Orb6PlayerIdleWait();
    /* ev_CapWorkClose */
    Orb6CameraMasuEnd();
    for (i = 0; i < 900 && Orb7CoinEffNumGet(coinEff) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7CoinEffKill(coinEff);
    Orb7ExplodeEffKill(explode);
    BoardModelKill(mdl);
    BoardPlayerMotionKill(lander, motStartle);
    BoardPlayerMotionKill(lander, motSwallow);
    BoardPlayerMotionKill(lander, motSpit);
    BoardPlayerMotionKill(lander, motLook);
}

/* mbev_CapBezierGetV / mbev_CapBezierNormGetV (the tangent, normalised) / mbev_CapVecRotGet (a direction as
   x / y angles in degrees) */
static void Orb6BezierGet(Vec *a, Vec *b, Vec *c, float t, Vec *out)
{
    float u = 1.0f - t;

    out->x = c->x * (t * t) + a->x * (u * u) + 2.0f * (b->x * (u * t));
    out->y = c->y * (t * t) + a->y * (u * u) + 2.0f * (b->y * (u * t));
    out->z = c->z * (t * t) + a->z * (u * u) + 2.0f * (b->z * (u * t));
}

static void Orb6BezierNormGet(Vec *a, Vec *b, Vec *c, float t, Vec *out)
{
    float m;

    out->x = 2.0f * ((t - 1.0f) * a->x + (1.0f - 2.0f * t) * b->x + t * c->x);
    out->y = 2.0f * ((t - 1.0f) * a->y + (1.0f - 2.0f * t) * b->y + t * c->y);
    out->z = 2.0f * ((t - 1.0f) * a->z + (1.0f - 2.0f * t) * b->z + t * c->z);
    m = out->x * out->x + out->y * out->y + out->z * out->z;
    if (m > 0.0f) {
        m = sqrtf(m);
        out->x /= m;
        out->y /= m;
        out->z /= m;
    }
}

static void Orb6VecRotGet(Vec *v, Vec *out)
{
    float xz = v->x * v->x + v->z * v->z;
    float rx;
    float ry;

    if (xz > 0.0f) {
        xz = sqrtf(xz);
    }
    rx = atan2d(-v->y, xz);
    ry = atan2d(v->x, v->z);
    out->x = rx;
    out->y = ry;
    out->z = 0.0f;
}

/* ---- Klepto (capthrow.s mbev_CapJango) ---------------------------------------------------------------------
 * The camera goes onto the lander's space (30 frames); the lander looks up (0x17); Klepto (capsulechar2 8 at half
 * size, moves 9-10, sounds 0x415 and 0x416 while flying) spirals down round the lander for 120 frames, grabs them
 * (move 0x3F) by the claws (itemhook_oya, 120 under) in 18 frames and flies off (72 frames); dissolve; it comes
 * down to the Start space (2000 up) with them, drops them there (move 6 at frame 52) and flies away. */
static const Vec orb6JangoPlayerOfs = { 0.0f, -120.0f, 0.0f };

static void Orb6JangoHookGet(s16 mdl, Vec *out, BOOL calc)
{
    Mtx mtx;
    s16 id = BoardModelIDGet(mdl);

    if (calc) {
        Hu3DMotionCalc(id);
    }
    Hu3DModelObjMtxGet(id, "itemhook_oya", mtx);
    out->x = mtx[0][3] + orb6JangoPlayerOfs.x;
    out->y = mtx[1][3] + orb6JangoPlayerOfs.y;
    out->z = mtx[2][3] + orb6JangoPlayerOfs.z;
}

static void Orb6Jango(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 space = GWPlayer[lander].space_curr;
    s32 target = BoardSpaceFlagSearch(0, 0x80000000); /* MP6: the first space with attr 0x8000, the Start */
    s16 mdl;
    s32 motGrab;
    s32 motLook;
    s32 se;
    s32 i;
    float t;
    float r;
    float ang;
    float f;
    Vec lp;
    Vec p;
    Vec rot;
    Vec a;
    Vec b;
    Vec c;
    Vec hook0;
    Vec masu;
    Vec lrot0;
    Vec krot0;
    Vec offset;

    BoardCameraMotionWait(); /* mbev_CapWait */
    if (target <= 0) {
        target = space;
    }
    mdl = Orb6ObjCreate(0xF0008, FALSE);
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0009));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF000A));
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelScaleSet(mdl, 0.5f, 0.5f, 0.5f);
    BoardModelVisibilitySet(mdl, 0);
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb6CameraMasuSet(space, &offset, 0x1E);
    motGrab = Orb6PlayerMotionCreate(lander, 0x93003F, 0x15);
    motLook = Orb6PlayerMotionCreate(lander, 0x930017, 0x14);
    BoardPlayerMotionShiftSet(lander, motLook, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardModelVisibilitySet(mdl, 1);
    HuAudMp6FXPlay(0x415);
    se = HuAudMp6FXPlay(0x416);
    for (i = 1; i <= 120; i++) {
        t = i / 120.0f;
        r = 4.0 * (100.0 * cosd(90.0f * t));
        ang = 990.0f * t;
        BoardPlayerPosGet(lander, &lp);
        p.x = lp.x + r * sind(ang);
        p.y = 150.0f + lp.y + 8.0 * (100.0 * cosd(90.0f * t));
        p.z = lp.z + r * cosd(ang);
        rot.x = 0.0f;
        rot.y = 90.0f + ang;
        rot.z = 0.0f;
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSetV(mdl, &rot);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, motGrab, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    omVibrate(lander, 20, 7, 3);
    for (i = 0; i < 18; i++) {
        t = i / 18.0f;
        rot.x = rot.y = rot.z = 0.0f;
        BoardModelRotSetV(mdl, &rot);
        Orb6JangoHookGet(mdl, &c, FALSE);
        BoardPlayerPosGet(lander, &lp);
        Orb7VecChase(&lp, &c, &p, t);
        BoardPlayerPosSetV(lander, &p);
        HuPrcVSleep();
    }
    /* off it flies with them */
    BoardModelPosGet(mdl, &a);
    b = a;
    b.z += 500.0f;
    c = a;
    c.y += 1000.0f;
    c.z += 1000.0f;
    for (i = 1; i <= 72; i++) {
        t = i / 72.0f;
        Orb6BezierGet(&a, &b, &c, t, &p);
        Orb6BezierNormGet(&a, &b, &c, t, &rot); /* MP6 sets the raw tangent as the rotation here */
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSetV(mdl, &rot);
        Orb6JangoHookGet(mdl, &p, TRUE);
        BoardPlayerPosSetV(lander, &p);
        BoardPlayerRotSetV(lander, &rot);
        HuPrcVSleep();
    }
    Orb6DissolveOut();
    BoardSpacePosGet(0, target, &c);
    c.y += 2000.0f;
    BoardModelPosSetV(mdl, &c);
    BoardPlayerPosSetV(lander, &c);
    GWPlayer[lander].space_curr = target; /* mbev_PlayerColMasuSet */
    Orb6CameraMasuSet(target, &offset, -1);
    BoardCameraMotionWait();
    Orb6DissolveIn(30); /* mbWipeDissolveFadeIn: 30 frames */
    /* down to the Start */
    BoardSpacePosGet(0, target, &c);
    c.y += 150.0f;
    b.x = c.x + 200.0f;
    b.y = c.y + 300.0f;
    b.z = c.z + 200.0f;
    a.x = c.x - 200.0f;
    a.y = c.y + 800.0f;
    a.z = c.z + 600.0f;
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        Orb6BezierGet(&a, &b, &c, t, &p);
        Orb6BezierNormGet(&a, &b, &c, t, &rot);
        Orb6VecRotGet(&rot, &rot);
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSetV(mdl, &rot);
        Orb6JangoHookGet(mdl, &p, TRUE);
        BoardPlayerPosSetV(lander, &p);
        BoardPlayerRotSetV(lander, &rot);
        if (i == 52) {
            BoardPlayerMotionShiftSet(lander, Orb6StdMotion(lander, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        HuPrcVSleep();
    }
    Orb6JangoHookGet(mdl, &hook0, TRUE);
    BoardSpacePosGet(0, target, &masu);
    BoardPlayerRotGet(lander, &lrot0);
    BoardModelRotGet(mdl, &krot0);
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    /* it lets go and flies away */
    BoardSpacePosGet(0, target, &a);
    a.y += 150.0f;
    b.x = a.x - 200.0f;
    b.y = a.y;
    b.z = a.z + 200.0f;
    c.x = a.x + 200.0f;
    c.y = a.y + 800.0f;
    c.z = a.z + 800.0f;
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        Orb6BezierGet(&a, &b, &c, t, &p);
        Orb6BezierNormGet(&a, &b, &c, t, &rot);
        Orb6VecRotGet(&rot, &rot);
        f = 2.0f * t;
        if (f > 1.0f) {
            f = 1.0f;
        }
        rot.x = Orb7AngleSumLerp(f, krot0.x, rot.x);
        rot.y = Orb7AngleSumLerp(f, krot0.y, rot.y);
        rot.z = Orb7AngleSumLerp(f, krot0.z, rot.z);
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSetV(mdl, &rot);
        f = 5.0f * t;
        if (f > 1.0f) {
            f = 1.0f;
        }
        BoardSpacePosGet(0, target, &masu);
        Orb7VecChase(&hook0, &masu, &p, f);
        rot.x = Orb7AngleSumLerp(f, lrot0.x, 0.0f);
        rot.y = Orb7AngleSumLerp(f, lrot0.y, 0.0f);
        rot.z = Orb7AngleSumLerp(f, lrot0.z, 0.0f);
        BoardPlayerPosSetV(lander, &p);
        BoardPlayerRotSetV(lander, &rot);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    if (se != -1) {
        HuAudFXStop(se);
    }
    BoardSpacePosGet(0, target, &p);
    BoardPlayerPosSetV(lander, &p);
    BoardPlayerRotSet(lander, 0.0f, 0.0f, 0.0f);
    GWPlayer[lander].space_curr = target;
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(lander, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    /* ev_CapWorkClose */
    Orb6CameraMasuEnd();
    BoardModelKill(mdl);
    BoardPlayerMotionKill(lander, motGrab);
    BoardPlayerMotionKill(lander, motLook);
}

/* ev_CapsuleData: the space orbs' scenes (+0), camera view (+0x10: 1 the lander's view 0, 2 view 1) */
/* ---- Toady (capthrow.c mbev_CapKokamekku + KokamekkuObjUpdate) ------------------------------------ */

/* mbWinCreate + mbWinTopInsertMesSet + mbWinTopPlayerDisable + mbWinTopWait. MP6's own texts (bank 0x36);
   the 4-space portrait indent is left out like on every MP6 board here (no MP6 portraits in MP4) */
static void Orb6SayIns(const char *text, u32 ins0, u32 ins1, s32 player)
{
    orb6WinText[0] = 0;
    OrbTextCat(orb6WinText, sizeof(orb6WinText), text);
    OrbTextCat(orb6WinText, sizeof(orb6WinText), "\xFF");
    BoardWinCreate(2, (uintptr_t)orb6WinText, -1);
    if (ins0 != (u32)-1) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1 != (u32)-1) {
        BoardWinInsertMesSet(ins1, 1);
    }
    if (player >= 0) {
        BoardWinPlayerSet(player);
    }
    BoardWinWait();
    BoardWinKill();
}

static u32 Orb6OrbNameIns(s32 orb)
{
    static char name[2][24];
    static s32 next;
    char *dst = name[next];

    next ^= 1;
    dst[0] = 0;
    OrbTextCat(dst, sizeof(name[0]), OrbNameGet(orb));
    return PPC_MES_PTR(dst);
}

/* mbev_CapPlayerMotShiftSet on an event model: shift (8 frames) and wait for the shift, and for the end
   when it does not loop */
static void Orb6ObjMotShiftWait(s16 mdl, s32 mot, u32 attr)
{
    s32 i;

    BoardModelMotionShiftSet(mdl, mot, 0.0f, 8.0f, attr);
    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionShiftIDGet(mdl) == -1) {
            break;
        }
    }
    if (!(attr & HU3D_MOTATTR_LOOP)) {
        for (i = 0; i < 600; i++) {
            HuPrcVSleep();
            if (BoardModelMotionEndCheck(mdl)) {
                break;
            }
        }
    }
}

/* capselect.c mbCapCapsuleGet: the orb grows over the player's head (250 up, 15 frames), waits 15,
   sound 0x410, then spirals down into them over 33 frames while it shrinks (cos 90t); sound 0x479 */
void Orb6CapsuleGet(s32 player, s32 orb)
{
    s16 mdl = Orb7MdlCreate(orb);
    Vec ppos;
    Vec p;
    float t;
    float c;
    float s;
    float s2;
    s32 i;

    if (mdl < 0) {
        return;
    }
    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    BoardModelLayerSet(mdl, 4);
    BoardPlayerPosGet(player, &ppos);
    ppos.y += 250.0f;
    BoardModelPosSetV(mdl, &ppos);
    for (i = 0; i < 15; i++) {
        t = i / 15.0f;
        BoardModelScaleSet(mdl, t, t, t);
        HuPrcVSleep();
    }
    BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    HuPrcSleep(15);
    HuAudMp6FXPlay(0x410);
    for (i = 0; i < 33; i++) {
        t = i / 33.0f;
        c = cosd(90.0f * t);
        s = sind(90.0f * t);
        s2 = sind(180.0f * t);
        p.x = ppos.x + 2.0 * (100.0 * (s2 * sind(270.0f * s)));
        p.z = ppos.z + 2.0 * (100.0 * (s2 * cosd(270.0f * s)));
        p.y = ppos.y - 1.5 * (100.0 * sind(90.0f * t));
        BoardModelPosSetV(mdl, &p);
        BoardModelScaleSet(mdl, c, c, c);
        HuPrcVSleep();
    }
    HuAudMp6FXPlay(0x479);
    Orb7MdlKill(mdl);
}

static const GXColor orb6KokamekkuColor[2] = { { 0xFF, 0x7F, 0x7F, 0xFF }, { 0x7F, 0x7F, 0xFF, 0xFF } };

/* the rising glitter round Toady's spot while he appears (the 90-frame part) */
static void Orb6KokamekkuGlow(ORB7EFF *glow, Vec *at, const GXColor *color)
{
    Vec p;
    Vec vel;
    GXColor c = *color;
    float rot;
    float scale;
    s32 no;
    s32 peak;

    vel.x = vel.y = vel.z = 0.0f;
    p.x = at->x + 2.0f * (100.0f * (-0.5f + Orb6Rand()));
    p.y = at->y + 2.0f * (100.0f * Orb6Rand());
    p.z = at->z + 2.0f * (100.0f * (-0.5f + Orb6Rand()));
    rot = 0.05f + 0.02f * Orb6Rand();
    scale = 100.0f * (0.15f + 0.05f * Orb6Rand());
    no = Orb7GlowEffAdd(glow, &p, &vel, (s32)(60.0f * (1.0f + 0.3f * Orb6Rand())), &c, scale, rot, -0.0816667f);
    peak = (s32)(60.0f * (0.5f + 0.5f * Orb6Rand()));
    Orb7KinokoGlowEffTimeSet(glow, no, 2 + BoardRandMod(2), peak);
}

/* KokamekkuObjUpdate for one orb (MP6 always lifts exactly one): from the lander's spot to 125 in front
   of 'from' and 150 up, x/z straight, y on sin(90t); grows with t */
static void Orb6KokamekkuOrbUpdate(s16 mdl, float t, Vec *from, Vec *start)
{
    Vec to;
    Vec p;

    to.x = from->x + 125.0 * sind(360.0f);
    to.y = 150.0f + from->y;
    to.z = from->z + 125.0 * cosd(360.0f);
    if (t < 1.0f) {
        p.y = start->y + (to.y - start->y) * sind(90.0f * t);
        p.x = start->x + t * (to.x - start->x);
        p.z = start->z + t * (to.z - start->z);
    }
    else {
        p = to;
    }
    BoardModelScaleSet(mdl, t, t, t);
    BoardModelPosSetV(mdl, &p);
}

static void Orb6Kokamekku(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 owner = ev->owner;
    ORB7EFF *glow;
    s16 mdl;
    s16 orbMdl;
    s32 se;
    s32 count;
    s32 slot;
    s32 orb;
    s32 i;
    s32 j;
    float t;
    float s;
    float a;
    float r;
    float dist;
    Vec lpos;
    Vec home;
    Vec from;
    Vec p;
    Vec vel;
    Vec opos;
    Vec d;
    GXColor c;

    BoardCameraMotionWait(); /* mbev_CapWait */
    glow = Orb7GlowEffCreate2(); /* mbev_CapEffGlowCreate: capsule 0x29 */
    BoardPlayerPosGet(lander, &lpos);
    mdl = Orb6ObjCreate(0xF000F, FALSE);
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0010));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0011));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xF0012));
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    home = lpos;
    home.y += 300.0f;
    BoardModelPosSetV(mdl, &home);
    se = HuAudMp6FXPlay(0x432);
    omVibrate(lander, 90, 7, 3);
    /* Toady appears: glitter rises round the spot (more and more of it), he grows in turning from t 0.5 */
    for (i = 1; i <= 90; i++) {
        t = i / 90.0f;
        for (j = 0; j < 1.0f + 3.0f * t; j++) {
            Orb6KokamekkuGlow(glow, &home, &orb6KokamekkuColor[0]);
            Orb6KokamekkuGlow(glow, &home, &orb6KokamekkuColor[1]);
        }
        if (t > 0.5f && t <= 1.0f) {
            s = 2.0f * (t - 0.5f);
            if (s > 1.0f) {
                s = 1.0f;
            }
            BoardModelRotSet(mdl, 0.0f, 720.0 * sind(90.0f * (s * s)), 0.0f);
            BoardModelScaleSet(mdl, 0.0001f + s, 1.0f, 0.0001f + s);
            BoardModelVisibilitySet(mdl, 1);
        }
        HuPrcVSleep();
    }
    if (se != -1) {
        HuAudFXStop(se);
    }
    HuAudMp6FXPlay(0x433);
    /* the burst: 512 sparks out of his spot, falling */
    for (i = 0; i < 0x200; i++) {
        float ang;
        float pitch;
        float speed;

        p.x = home.x + 2.0f * (100.0f * (-0.5f + Orb6Rand()));
        p.y = home.y + 2.0f * (100.0f * (-0.5f + Orb6Rand()));
        p.z = home.z + 2.0f * (100.0f * (-0.5f + Orb6Rand()));
        ang = 360.0f * Orb6Rand();
        pitch = 30.0f * Orb6Rand();
        speed = 100.0f * (0.08f + 0.02f * Orb6Rand());
        vel.x = speed * (sind(pitch) * sind(ang));
        vel.y = speed * cosd(pitch);
        vel.z = speed * (sind(pitch) * cosd(ang));
        c = orb6KokamekkuColor[BoardRandMod(2)];
        {
            float rot = 0.05f + 0.02f * Orb6Rand();
            float scale = 100.0f * (0.15f + 0.05f * Orb6Rand());

            Orb7GlowEffAdd(glow, &p, &vel, (s32)(60.0f * (1.0f + 0.5f * Orb6Rand())), &c, scale, rot, 0.0816667f);
        }
    }
    BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    HuPrcSleep(30);
    HuAudMp6FXPlay(0x3A3);
    Orb6SayIns("What's up? Hey, listen...you\nneed to give one of your Orbs\nto \x1F\x01.", /* 0x36000A */
               (u32)GWPlayer[owner].character, (u32)-1, -1);
    count = OrbCount(lander);
    if (count <= 0) {
        Orb6SayIns("So...no Orbs, huh? I thought that\nmight happen. Ah well...no worries.", (u32)-1, (u32)-1, -1); /* 0x36000B */
        for (i = 1; i < 60; i++) {
            t = i / 60.0f;
            p.x = home.x;
            p.y = home.y + 500.0 * sind(90.0f * (t * t));
            p.z = home.z;
            BoardModelPosSetV(mdl, &p);
            HuPrcVSleep();
        }
        goto end;
    }
    slot = (count > 1) ? BoardRandMod(count) : 0;
    orbMdl = Orb7MdlCreate(OrbGetSlot(lander, slot)); /* mbCapObjCreate */
    if (orbMdl >= 0) {
        BoardModelAttrSet(orbMdl, HU3D_MOTATTR_LOOP);
        BoardModelMotionSpeedSet(orbMdl, 0.0f);
    }
    from.x = lpos.x;
    from.y = 100.0f + lpos.y;
    from.z = lpos.z - 125.0f;
    for (i = 1; i <= 12; i++) {
        t = i / 12.0f;
        if (orbMdl >= 0) {
            Orb6KokamekkuOrbUpdate(orbMdl, t, &from, &lpos);
        }
        HuPrcVSleep();
    }
    orb = OrbGetSlot(lander, slot);
    Orb6SayIns("Thanks for the Orb! Heh...", Orb6OrbNameIns(orb), (u32)-1, -1); /* 0x36000C */
    Orb6ObjMotShiftWait(mdl, 2, HU3D_MOTATTR_NONE);
    Orb6ObjMotShiftWait(mdl, 3, HU3D_MOTATTR_LOOP);
    /* the orb whirls into Toady's hands, shrinking away */
    if (orbMdl >= 0) {
        BoardModelPosGet(orbMdl, &opos);
    }
    else {
        opos = home;
    }
    VECSubtract(&opos, &home, &d);
    dist = VECMag(&d);
    HuAudMp6FXPlay(0x434);
    for (i = 1; i <= 45; i++) {
        t = i / 45.0f;
        a = 360.0 * sind(90.0f * (t * t));
        r = dist * (cosd(90.0f * t) + 2.0 * sind(180.0f * t));
        s = 1.0f - t;
        p.x = home.x + r * sind(a);
        p.z = home.z + r * cosd(a);
        p.y = opos.y + t * ((100.0f + home.y) - opos.y);
        if (t < 0.2f) {
            float k = 5.0f * t;

            if (k > 1.0f) {
                k = 1.0f;
            }
            p.x = opos.x + k * (p.x - opos.x);
            p.z = opos.z + k * (p.z - opos.z);
        }
        if (orbMdl >= 0) {
            BoardModelPosSetV(orbMdl, &p);
            BoardModelScaleSet(orbMdl, s, s, s);
        }
        HuPrcVSleep();
    }
    Orb6PlayerMotShiftWait(lander, Orb6StdMotion(lander, 13), HU3D_MOTATTR_NONE, TRUE);
    Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
    OrbRemoveSlot(lander, slot); /* mbPlayerCapsuleRemove */
    if (orbMdl >= 0) {
        Orb7MdlKill(orbMdl);
    }
    Orb7CameraPlayerSnap(owner); /* mbCameraMoveMasu(owner's space, 0, (0, 100, 0), -1, -1, -1) */
    BoardPlayerPosGet(owner, &home);
    home.y += 300.0f;
    BoardModelPosSetV(mdl, &home);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    Orb6DissolveIn(30); /* mbWipeDissolveFadeIn */
    HuAudMp6FXPlay(0x3A3);
    Orb6SayIns("I got a \x1F\x02 Orb from\n\x1F\x01! Nice!", (u32)GWPlayer[lander].character, Orb6OrbNameIns(orb), owner); /* 0x36000D */
    Orb6ObjMotShiftWait(mdl, 2, HU3D_MOTATTR_NONE);
    Orb6ObjMotShiftWait(mdl, 3, HU3D_MOTATTR_LOOP);
    if (OrbCount(owner) < ORB_HOLD_MAX) { /* mbPlayerCapsuleMaxGet = 3 */
        Orb6CapsuleGet(owner, orb);
        OrbAdd(owner, orb);
        /* mbPlayerWinLoseVoicePlay(owner, 12, 0x243) + std move 12: MP4's happy move carries the voice */
        BoardPlayerMotionShiftSet(owner, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb6SayIns("You got a \x1F\x01 Orb!", Orb6OrbNameIns(orb), (u32)-1, owner); /* 0x36000E */
        Orb6ObjMotShiftWait(mdl, 1, HU3D_MOTATTR_LOOP);
        BoardPlayerMotionShiftSet(owner, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    else {
        Orb6ObjMotShiftWait(mdl, 1, HU3D_MOTATTR_LOOP);
        HuAudMp6FXPlay(0x3A4);
        Orb6SayIns("Crazy! You've got more Orbs\nthan you can carry! I guess I'll\nkeep it for myself.", (u32)-1, (u32)-1, owner); /* 0x36000F */
        Orb6PlayerMotShiftWait(owner, Orb6StdMotion(owner, 13), HU3D_MOTATTR_NONE, TRUE);
        BoardPlayerMotionShiftSet(owner, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    HuAudMp6FXPlay(0x3A3);
    Orb6SayIns("Use Orbs wisely, but don't\nbe all miserly!", (u32)-1, (u32)-1, owner); /* 0x360010 */
    HuAudMp6FXPlay(0x41B);
    for (i = 1; i < 60; i++) {
        t = i / 60.0f;
        p.x = home.x;
        p.y = home.y + 500.0 * sind(90.0f * (t * t));
        p.z = home.z;
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
    Orb6PlayerMotShiftWait(lander, 1, HU3D_MOTATTR_LOOP, TRUE);
end:
    /* ev_CapWorkClose */
    for (i = 0; i < 600 && Orb7GlowEffDispGet(glow) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    BoardModelKill(mdl);
}

/* ---- Kamek (capthrow.c mbev_CapKamekku + ev_CapKamekkuOMExec) --------------------------------------- */

/* mbev_CapObjMotionSet / mbev_CapPlayerMotionSet (count 0): shift (8 frames) or set 'mot' now; once it has
   played out (a looping one: its last frame) the next one is shifted in or set, then the object goes */
typedef struct orb6_mot_chain {
    s16 mdl;
    s16 player;
    s32 mot;
    u32 attr;
    s32 next;
    u32 nextAttr;
    BOOL shift;
} ORB6MOTCHAIN;

static void Orb6MotChainUpdate(OMOBJ *obj)
{
    ORB6MOTCHAIN *w = obj->data;
    BOOL done = FALSE;

    if (BoardIsKill()) {
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (w->attr & HU3D_MOTATTR_LOOP) {
        if (BoardModelMotionShiftIDGet(w->mdl) == -1
            && BoardModelMotionTimeGet(w->mdl) + 1.0f >= BoardModelMotionMaxTimeGet(w->mdl)) {
            done = TRUE;
        }
    }
    else if (BoardModelMotionShiftIDGet(w->mdl) == -1 && BoardModelMotionEndCheck(w->mdl)) {
        done = TRUE;
    }
    if (!done) {
        return;
    }
    if (w->player >= 0) {
        if (w->shift) {
            BoardPlayerMotionShiftSet(w->player, w->next, 0.0f, 8.0f, w->nextAttr);
        }
        else {
            BoardPlayerMotionStart(w->player, w->next, w->nextAttr);
        }
    }
    else if (w->shift) {
        BoardModelMotionShiftSet(w->mdl, w->next, 0.0f, 8.0f, w->nextAttr);
    }
    else {
        BoardModelMotionStart(w->mdl, w->next, w->nextAttr);
    }
    HuMemDirectFree(w);
    omDelObjEx(boardObjMan, obj);
}

static void Orb6MotChainCreate(s16 mdl, s32 player, s32 mot, u32 attr, s32 next, u32 nextAttr, BOOL shift)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6MotChainUpdate);
    ORB6MOTCHAIN *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6MOTCHAIN), HU_MEMNUM_OVL);

    w->mdl = (player >= 0) ? BoardPlayerModelGet(player) : mdl;
    w->player = player;
    w->mot = mot;
    w->attr = attr;
    w->next = next;
    w->nextAttr = nextAttr;
    w->shift = shift;
    obj->data = w;
    if (player >= 0) {
        if (shift) {
            BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, attr);
        }
        else {
            BoardPlayerMotionStart(player, mot, attr);
        }
    }
    else if (shift) {
        BoardModelMotionShiftSet(mdl, mot, 0.0f, 8.0f, attr);
    }
    else {
        BoardModelMotionStart(mdl, mot, attr);
    }
}

/* mbCapMasuDispTypeGet: 1 a Space orb on a blue / red space, 2 a roadblock, 0 none */
static s32 Orb6MasuDispTypeGet(s32 space)
{
    s32 orb = OrbMasuGet(space);
    s32 type;

    if (orb == ORB_NONE) {
        return 0;
    }
    type = BoardSpaceTypeGet(0, space);
    if (type != 1 && type != 2) {
        return 0;
    }
    if (OrbKindGet(orb) == ORB_KIND_SPACE) {
        return 1;
    }
    return (OrbKindGet(orb) == ORB_KIND_ROADBLOCK) ? 2 : 0;
}

/* mbev_CapPlayerCheck: the same player, or (team play) the same team */
static BOOL Orb6PlayerCheck(s32 a, s32 b)
{
    if (!GWTeamGet()) {
        return a == b;
    }
    return GWPlayerTeamGet(a) == GWPlayerTeamGet(b);
}

static s32 Orb6KamekSpaceList(u8 *list, s32 type, s32 player)
{
    s32 n = 0;
    s32 space;

    for (space = 1; space <= BoardSpaceCountGet(0); space++) {
        if (Orb6MasuDispTypeGet(space) == type && OrbMasuOwnerGet(space) == player) {
            list[n++] = space;
        }
    }
    return n;
}

#define ORB6_KAMEK_TRAIL 16

typedef struct orb6_kamek_work {
    s16 mdl;                        /* +0 Kamek */
    s16 trail[ORB6_KAMEK_TRAIL];    /* the object's 16 models: his wand's sparkle trail (capsulechar2 0x1F) */
    s32 state;                      /* +4 */
    s32 idx;                        /* +8 */
    s32 count;                      /* +C */
    BOOL burstOn;                   /* +10 */
    BOOL burstDone;                 /* +14 */
    BOOL end;                       /* obj +58 */
    float tp[ORB6_KAMEK_TRAIL];     /* +1C */
    Vec pos[ORB6_KAMEK_TRAIL];      /* +5C */
    ORB7EFF *glow;
} ORB6KAMEKWORK;

static void Orb6KamekTrailPos(ORB6KAMEKWORK *w, BOOL fadeIn, float f, BOOL fadeOut)
{
    s32 cur;
    s32 k;
    s32 i;

    Orb6HookPosGet(w->mdl, "itemhook_T", &w->pos[w->idx]);
    cur = w->idx;
    if (++w->idx >= ORB6_KAMEK_TRAIL) {
        w->idx = 0;
    }
    for (i = 0; i < ORB6_KAMEK_TRAIL; i++) {
        k = cur - i;
        if (k < 0) {
            k += ORB6_KAMEK_TRAIL;
        }
        if (fadeOut) {
            w->tp[i] *= 0.9f;
            if (w->tp[i] < 0.01f) {
                w->tp[i] = 0.0f;
            }
        }
        Hu3DModelPosSet(BoardModelIDGet(w->trail[i]), w->pos[k].x, w->pos[k].y, w->pos[k].z);
        if (fadeIn) {
            Hu3DModelTPLvlSet(BoardModelIDGet(w->trail[i]), w->tp[i] * f);
        }
        else if (fadeOut) {
            Hu3DModelTPLvlSet(BoardModelIDGet(w->trail[i]), w->tp[i]);
        }
    }
}

static void Orb6KamekUpdate(OMOBJ *obj)
{
    ORB6KAMEKWORK *w = obj->data;
    s32 i;
    float f;

    if (w->state >= 5 || w->end || BoardIsKill()) {
        for (i = 0; i < ORB6_KAMEK_TRAIL; i++) {
            if (w->trail[i] >= 0) {
                BoardModelKill(w->trail[i]);
            }
            w->trail[i] = -1;
        }
        omDelObjEx(boardObjMan, obj);
        return;
    }
    /* the spell: 192 sparks out of the wand tip once the cast passes frame 29 */
    if (!w->burstDone && w->burstOn && BoardModelMotionShiftIDGet(w->mdl) == -1
        && BoardModelMotionTimeGet(w->mdl) > 29.0f) {
        Vec tip;
        Vec p;
        Vec vel;
        GXColor c;
        float a = 0.0f;
        float s;
        float scale;

        Orb6HookPosGet(w->mdl, "itemhook_T", &tip);
        for (i = 0; i < 0xC0; i++) {
            a += 10.0f * (1.0f + Orb6Rand());
            p.x = tip.x + 25.0f * (-0.5f + Orb6Rand());
            p.y = tip.y + 25.0f * (-0.5f + Orb6Rand());
            p.z = 25.0f + tip.z;
            s = 2.5f * (0.2f + 1.8f * Orb6Rand());
            vel.x = s * sind(a);
            vel.y = s * cosd(a);
            vel.z = 0.0f;
            (void)Orb6Rand();
            Orb7EffColorSet(&c, BoardRandMod(0x8000));
            scale = 60.0f * (0.5f + Orb6Rand());
            Orb7GlowEffAdd(w->glow, &p, &vel, (s32)(100.0f * (0.3f + 0.1f * Orb6Rand())), &c, scale, 0.0f, 0.0f);
        }
        w->burstDone = TRUE;
        w->state = 4;
    }
    switch (w->state) {
        case 1:
            Orb6HookPosGet(w->mdl, "itemhook_T", &w->pos[0]);
            for (i = 0; i < ORB6_KAMEK_TRAIL; i++) {
                w->pos[i] = w->pos[0];
                BoardModelVisibilitySet(w->trail[i], 1); /* Hu3DModelAttrReset(HU3D_ATTR_DISPOFF) */
            }
            w->state++;
            w->count = 0;
            /* fall through */
        case 2:
            f = ++w->count / 60.0f;
            if (f > 1.0f) {
                f = 1.0f;
            }
            Orb6KamekTrailPos(w, TRUE, f, FALSE);
            if (f >= 1.0f) {
                w->state++;
            }
            break;
        case 3:
            Orb6KamekTrailPos(w, FALSE, 1.0f, FALSE);
            break;
        case 4:
            Orb6KamekTrailPos(w, FALSE, 1.0f, TRUE);
            break;
        default:
            break;
    }
}

static const GXColor orb6KamekColor[6] = {
    { 0x7F, 0xFF, 0xFF, 0xFF }, { 0xFF, 0x7F, 0xFF, 0xFF }, { 0xFF, 0xFF, 0x7F, 0xFF },
    { 0x7F, 0x7F, 0xFF, 0xFF }, { 0x7F, 0xFF, 0x7F, 0xFF }, { 0xFF, 0x7F, 0x7F, 0xFF },
};

static void Orb6Kamekku(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 owner = ev->owner;
    s32 mate = -1;
    ORB7EFF *glow;
    OMOBJ *obj;
    ORB6KAMEKWORK *w;
    HSFDATA *hsf;
    s16 mdl;
    s16 id;
    s32 se;
    s32 nSpace;
    s32 nBlock;
    s32 space;
    s32 i;
    s32 j;
    float t;
    float r;
    float a;
    Vec lpos;
    Vec base;
    Vec p;
    Vec rot;
    Vec vel;
    Vec offset;
    GXColor c;
    u8 spaceList[0x100];
    u8 blockList[0x100];

    BoardCameraMotionWait(); /* mbev_CapWait */
    glow = Orb7GlowEffCreate2(); /* mbev_CapEffGlowCreate */
    /* (capsulechar2 0x1B ev_stage is made here too, hidden, and never shown: left out) */
    for (i = 0; i < 4; i++) {
        if (i != lander && Orb6PlayerCheck(i, lander)) {
            mate = i;
        }
    }
    BoardPlayerPosGet(lander, &lpos);
    mdl = Orb6ObjCreate(0xF0013, FALSE);
    for (i = 0x14; i <= 0x18; i++) {
        BoardModelMotionCreate(mdl, Orb6DataNum(0xF0000 + i));
    }
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    base = lpos;
    base.y += 200.0f;
    BoardModelPosSetV(mdl, &base);

    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6KamekUpdate);
    w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6KAMEKWORK), HU_MEMNUM_OVL);
    memset(w, 0, sizeof(ORB6KAMEKWORK));
    obj->data = w;
    w->mdl = mdl;
    w->glow = glow;
    for (i = 0; i < ORB6_KAMEK_TRAIL; i++) {
        w->trail[i] = BoardModelCreate(Orb6DataNum(0xF001F), NULL, 1);
        id = BoardModelIDGet(w->trail[i]);
        Hu3DModelCameraSet(id, 1);
        Hu3DModelAttrSet(id, HU3D_MOTATTR_LOOP);
        w->tp[i] = 0.25f * ((16 - i) * 0.0625f);
        Hu3DModelTPLvlSet(id, w->tp[i]);
        Hu3DModelLayerSet(id, 3);
        BoardModelVisibilitySet(w->trail[i], 0); /* Hu3DModelAttrSet(HU3D_ATTR_DISPOFF) */
        Hu3DModelScaleSet(id, 1.2f, 1.2f, 1.2f);
        Hu3DMotionTimeSet(id, Hu3DMotionMaxTimeGet(id) - 0.35f * i);
        hsf = Hu3DData[id].hsf;
        for (j = 0; j < hsf->materialNum; j++) {
            hsf->material[j].flags |= 0x10;
        }
    }

    /* Kamek spirals down onto the lander (180 frames), glittering */
    se = HuAudMp6FXPlay(0x428);
    for (i = 1; i <= 180; i++) {
        t = i / 180.0f;
        r = 4.0 * (100.0 * cosd(90.0f * t));
        a = 630.0f * t;
        BoardPlayerPosGet(lander, &lpos);
        p.x = base.x + r * sind(a);
        p.y = base.y + 4.5 * (100.0 * cosd(90.0f * t));
        p.z = base.z + r * cosd(a);
        rot.x = 0.0f;
        rot.y = 90.0f + a;
        rot.z = 0.0f;
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSetV(mdl, &rot);
        BoardModelVisibilitySet(mdl, 1);
        for (j = 0; j < 4; j++) {
            Vec g;
            s32 no;
            float spin;
            float scale;

            g.x = p.x + 0.75f * (100.0f * (-0.5f + Orb6Rand()));
            g.y = p.y + 0.75f * (100.0f * (-0.5f + Orb6Rand()));
            g.z = p.z + 0.75f * (100.0f * (-0.5f + Orb6Rand()));
            vel.x = vel.y = vel.z = 0.0f;
            c = orb6KamekColor[BoardRandMod(6)];
            spin = 0.05f + 0.02f * Orb6Rand();
            scale = 100.0f * (0.15f + 0.05f * Orb6Rand());
            no = Orb7GlowEffAdd(glow, &g, &vel, (s32)(60.0f * (1.0f + 0.3f * Orb6Rand())), &c, scale, spin, 0.0816667f);
            Orb7KinokoGlowEffTimeSet(glow, no, 1, 90);
        }
        HuPrcVSleep();
    }
    if (se != -1) {
        HuAudFXStop(se);
    }
    HuAudMp6FXPlay(0x3C7);
    Orb6SayIns("What's up? The name's Kamek, and\nI'm here to give all your Orbs placed\non the board to \x1F\x01!", /* 0x360011 */
               (u32)GWPlayer[owner].character, (u32)-1, -1);

    /* the lander's Space orbs, else (team play) the partner's; the same for roadblocks */
    nSpace = Orb6KamekSpaceList(spaceList, 1, lander);
    if (GWTeamGet() && nSpace <= 0 && mate >= 0) {
        nSpace = Orb6KamekSpaceList(spaceList, 1, mate);
    }
    nBlock = Orb6KamekSpaceList(blockList, 2, lander);
    if (GWTeamGet() && nBlock <= 0 && mate >= 0) {
        nBlock = Orb6KamekSpaceList(blockList, 2, mate);
    }
    if (nSpace <= 0 && nBlock <= 0) {
        HuAudMp6FXPlay(0x3C8);
        Orb6SayIns("That's weird. You haven't placed\nany Orbs on the board? Not a lot\nI can do, then...", (u32)-1, (u32)-1, -1); /* 0x360012 */
        for (i = 1; i < 60; i++) {
            t = i / 60.0f;
            p.x = base.x;
            p.y = base.y + 500.0 * sind(90.0f * (t * t));
            p.z = base.z;
            BoardModelPosSetV(mdl, &p);
            HuPrcVSleep();
        }
        goto end;
    }
    /* one of them (a Space orb before a roadblock) */
    space = (nSpace > 0) ? spaceList[BoardRandMod(nSpace)] : blockList[BoardRandMod(nBlock)];
    Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    Orb6CameraMasuSet(space, &offset, -1);
    BoardCameraMotionWait();
    BoardSpacePosGet(0, space, &p);
    base = p;
    base.y += 200.0f;
    BoardModelPosSetV(mdl, &base);
    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 0); /* mbPlayerDispSet */
    }
    Orb6DissolveIn(30); /* mbWipeDissolveFadeIn */
    HuAudMp6FXPlay(0x429);
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 600 && BoardModelMotionShiftIDGet(mdl) != -1; i++) {
        HuPrcVSleep();
    }
    w->state++; /* the wand trail comes in */
    for (i = 0; i < 600 && !BoardModelMotionEndCheck(mdl); i++) {
        HuPrcVSleep();
    }
    w->burstOn = TRUE;
    Orb6MotChainCreate(mdl, -1, 3, HU3D_MOTATTR_NONE, 1, HU3D_MOTATTR_LOOP, TRUE);
    for (i = 0; i < 600; i++) {
        HuPrcVSleep();
        if (BoardModelMotionTimeGet(mdl) >= 0.5f * BoardModelMotionMaxTimeGet(mdl)
            && BoardModelMotionShiftIDGet(mdl) == -1) {
            break;
        }
    }
    omVibrate(lander, 20, 7, 3);
    omVibrate(owner, 20, 7, 3);
    Orb6AutoThrowLand(owner, space, OrbMasuGet(space)); /* mbCapAutoThrow: the orb is now the owner's */
    HuPrcSleep(30);
    Orb6DissolveOut();
    Orb6CameraMasuSet(GWPlayer[lander].space_curr, &offset, -1);
    BoardCameraMotionWait();
    BoardPlayerPosGet(lander, &p);
    base = p;
    base.y += 200.0f;
    BoardModelPosSetV(mdl, &base);
    for (i = 0; i < 4; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(i), 1);
    }
    Orb6DissolveIn(30);
    BoardModelMotionShiftSet(mdl, 5, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb6MotChainCreate(-1, lander, Orb6StdMotion(lander, 13), HU3D_MOTATTR_NONE, 1, HU3D_MOTATTR_LOOP, TRUE);
    HuAudMp6FXPlay(0x3C7);
    Orb6SayIns("Well, all your Orbs on the board\nnow belong to \x1F\x01.\nTough luck!", /* 0x360013 */
               (u32)GWPlayer[owner].character, (u32)-1, -1);
    BoardModelMotionShiftSet(mdl, 1, 5.0f, 8.0f, HU3D_MOTATTR_LOOP);
    w->end = TRUE;
    BoardPlayerMotionStart(owner, 1, HU3D_MOTATTR_LOOP);
    BoardModelPosGet(mdl, &base);
    for (i = 1; i <= 60; i++) {
        t = i / 60.0f;
        p.x = base.x;
        p.y = base.y + 500.0 * sind(90.0f * (t * t));
        p.z = base.z;
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
end:
    /* ev_CapWorkClose */
    w->end = TRUE;
    HuPrcVSleep();
    for (i = 0; i < 600 && Orb7GlowEffDispGet(glow) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
    Orb6CameraMasuEnd();
    BoardModelKill(mdl);
    HuMemDirectFree(w);
}

/* ---- Mr. Blizzard (capthrow.c mbev_CapThrowman) ---------------------------------------------------- */

static void Orb6ThrowmanSnow(Vec *at)
{
    Vec p;

    p.x = at->x + 200.0f * (Orb6Rand() - 0.5f);
    p.y = at->y + 600.0f * (1.0f + 0.2f * Orb6Rand());
    p.z = at->z + 200.0f * (Orb6Rand() - 0.5f);
    Orb7SnowEffAdd(&p, (s32)(60.0f * (3.5f + Orb6Rand())));
}

static void Orb6Throwman(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 space = GWPlayer[lander].space_curr;
    ORB7EFF *explode;
    s32 motLook;
    s32 motBrace;
    s32 se;
    s32 i;
    s32 guard;
    s16 ball;
    s16 id;
    float t;
    float fade;
    Vec lpos;
    Vec pos;
    Vec vel;

    BoardCameraMotionWait(); /* mbev_CapWait */
    explode = Orb7ExplodeEffCreate();
    Orb7SnowEffCreate();
    /* mbev_CapEffCapLoseCreate: Orb7LoseEffAdd makes its own object */
    motLook = Orb6PlayerMotionCreate(lander, 0x930017, 0x14);
    motBrace = Orb6PlayerMotionCreate(lander, 0x930019, 0x1A);
    /* (0x93002E is loaded too and never played: left out) */
    BoardPlayerPosGet(lander, &lpos);
    se = HuAudMp6FXPlay(0x474);
    for (i = 0; i < 120; i++) {
        if ((i & 3) == 0) {
            Orb6ThrowmanSnow(&lpos);
        }
        HuPrcVSleep();
    }
    /* they look up (the shift starts 3 frames in) while it keeps snowing */
    BoardPlayerMotionShiftSet(lander, motLook, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    id = BoardModelIDGet(BoardPlayerModelGet(lander));
    if (id >= 0) {
        Hu3DData[id].motShiftWork.time = 3.0f;
    }
    i = 0;
    guard = 0;
    do {
        HuPrcVSleep();
        i++;
        if ((i & 3) == 0) {
            Orb6ThrowmanSnow(&lpos);
        }
    } while ((BoardModelMotionShiftIDGet(BoardPlayerModelGet(lander)) != -1 || !BoardPlayerMotionEndCheck(lander))
             && ++guard < 600);
    /* brace; the snowball (capsulechar2 0x19) drops from 800 up */
    BoardPlayerMotionShiftSet(lander, motBrace, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    ball = Orb6ObjCreate(0xF0019, FALSE);
    pos = lpos;
    pos.y += 800.0f;
    BoardModelPosSetV(ball, &pos);
    BoardModelLayerSet(ball, 5);
    vel.x = vel.y = vel.z = 0.0f;
    for (guard = 0; guard < 600; guard++) {
        HuPrcVSleep();
        BoardPlayerPosGet(lander, &lpos);
        VECAdd(&pos, &vel, &pos);
        vel.y -= 2.45f;
        BoardModelPosSetV(ball, &pos);
        if (!(pos.y > lpos.y)) {
            break;
        }
    }
    pos.y = 10.0f + lpos.y;
    BoardModelPosSetV(ball, &pos);
    if (se != -1) {
        HuAudFXStop(se);
    }
    HuAudMp6FXPlay(0x42B);
    Orb7DustHeavyAdd(explode, &lpos);
    BoardModelPosSetV(ball, &lpos);
    BoardPlayerMotionStart(lander, Orb6StdMotion(lander, 10), HU3D_MOTATTR_NONE);
    BoardPlayerMotionSpeedSet(lander, 0.0f);
    BoardPlayerMotionTimeSet(lander, 20.0f);
    for (i = 0; i < 4; i++) {
        if (i != lander && GWPlayer[i].space_curr == space) {
            BoardPlayerMotionShiftSet(i, Orb6StdMotion(i, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        if (GWPlayer[i].space_curr == space) {
            omVibrate(i, 20, 7, 3);
        }
    }
    if (OrbCount(lander) > 0) {
        Orb7LoseEffAdd(lander, 100.0f); /* mbev_CapEffCapLoseAdd(lander, 100, max) */
        OrbRemoveAll(lander);
        for (guard = 0; Orb7LoseEffBusy() && guard < 600; guard++) {
            HuPrcVSleep();
        }
        HuPrcSleep(60);
        Orb6Say("You lost all of your Orbs!"); /* 0x360014 */
    }
    else {
        HuPrcSleep(60);
    }
    omVibrate(lander, 120, 4, 4);
    HuAudMp6FXPlay(0x43A);
    /* the snowball squashes and melts */
    for (i = 0; i < 120; i++) {
        t = i / 120.0f;
        fade = (t < 0.5f) ? 0.0f : 2.0f * (t - 0.5f);
        BoardModelScaleSet(ball, 1.0f + t, 1.0f - t, 1.0f + t);
        BoardModelAlphaSet(ball, (u8)(255.0f * (1.0f - fade)));
        HuPrcVSleep();
    }
    BoardPlayerMotionSpeedSet(lander, 1.0f);
    for (guard = 0; !BoardPlayerMotionEndCheck(lander) && guard < 600; guard++) {
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(lander, Orb6StdMotion(lander, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    Orb6PlayerIdleWait();
    /* ev_CapWorkClose */
    Orb7ExplodeEffKill(explode);
    Orb7SnowEffKill();
    BoardModelKill(ball);
    BoardPlayerMotionKill(lander, motLook);
    BoardPlayerMotionKill(lander, motBrace);
}

/* ==== roadblocks: MP6 PlayerMove (player.s) around each step ===========================================
 * MP6 walks a step like this: playerWork +8 = -1, mbev_CapCallTrap(player, cur, next) (a rival's roadblock on
 * the next space rumbles open, standing, 100 up, is remembered and taken off, and its scene starts as a child
 * process that times itself on the step: ev_CapMasuNumGet = frames left of the step), then the move hook if a
 * roadblock set one (mbPlayerMoveHookSet: it replaces this one step), else mbPlayerMasuMove (20 frames, counting
 * playerWork +8 down), then at the space mbev_MasuMove -> mbev_CapCall(.., b = 1): rumble 20/4/4, sound 0x40B,
 * the roadblock's trap (ev_CapsuleData +8). MP4's player.c walks the steps (25 frames, BoardPlayerMoveTo), and is
 * not ours to change, so: the step start is seen here once a frame (OrbMasuDispUpdate), the arrival is
 * OrbWalkExec, and a move hook is an object run after PlayerPosLerpFunc (priority 0x100) that keeps
 * GWPlayer.moving up for its own length. */
#define ORB6_WALK_STEP 25 /* MP4 BoardPlayerMoveTo (MP6 mbPlayerWalkSpeedGet: 20) */

typedef struct orb6_hook_work ORB6HOOKWORK;
typedef BOOL (*ORB6MOVEHOOK)(ORB6HOOKWORK *w); /* TRUE when the step is over */

struct orb6_hook_work {
    s32 player;
    s32 to;
    s32 t;
    s32 len;
    s16 mdl;
    Vec start;
    Vec end;
    Vec rot;
    ORB6MOVEHOOK func;
};

static ORB6MOVEHOOK orb6MoveHook[4];
static OMOBJ *orb6HookObj[4];
static BOOL orb6StepOn[4];
static s16 orb6StepTo[4];
static s32 orb6StepTime[4];
static s32 orb6StepNum[4]; /* playerWork +8 */
static s32 orb6WalkPlayer = -1;
static s32 orb6TrapMoved = -1; /* a trap moved the walker here (orbuse.c orbMovedTo) */
static u8 orb6BiriQ[4];         /* zapped: GwPlayer +2 bit 0x8 (mbPlayerBiriQSet) */
static s32 orb6BiriQMasuNum;    /* biriQMasuNum: frames the shock on the space ahead still holds the walker */
static OMOBJ *orb6BiriQNumObj;

void Orb6WalkReset(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        orb6MoveHook[i] = NULL;
        orb6HookObj[i] = NULL;
        orb6StepOn[i] = FALSE;
        orb6StepTo[i] = -1;
        orb6StepNum[i] = 0;
    }
    orb6WalkPlayer = -1;
    for (i = 0; i < 4; i++) {
        orb6BiriQ[i] = 0;
    }
    orb6BiriQMasuNum = 0;
    orb6BiriQNumObj = NULL;
    orb6CapMasuType = orb6CapMasuId = orb6CapPlayer = orb6CapMasuPlayer = -1;
}

/* mbev_CapBiriQShockDelayGet */
static s32 Orb6BiriQShockDelayGet(s32 player)
{
    return orb6BiriQ[player & 3] ? orb6BiriQMasuNum : 0;
}

/* ev_CapMasuNumGet: frames left of the walker's step (0 once on the space), plus a Zap shock's hold */
static s32 Orb6CapMasuNumGet(s32 player)
{
    return orb6StepNum[player & 3] + Orb6BiriQShockDelayGet(player);
}

/* mbPlayerBiriQSet: the zapped look is MP7's port (MP6 player.s is the same flash: 1/3/2/3, 20/24 frames,
   then 0.1) */
static void Orb6PlayerBiriQSet(s32 player, BOOL on)
{
    orb6BiriQ[player & 3] = on;
    Orb7PlayerBiriQSet(player, on);
}

/* MP6 PlayerTurn after PlayerMoveCall: mbPlayerMetalSet(player, 0), mbPlayerBiriQSet(player, 0) */
void Orb6MoveEnd(s32 player)
{
    if (orb6BiriQ[player & 3]) {
        Orb6PlayerBiriQSet(player, FALSE);
    }
    orb6MoveHook[player & 3] = NULL;
}

/* mbPlayerMoveHookSet: the next step of this move is the hook's */
static void Orb6MoveHookSet(s32 player, ORB6MOVEHOOK func)
{
    orb6MoveHook[player & 3] = func;
}

static void Orb6MoveHookUpdate(OMOBJ *obj)
{
    ORB6HOOKWORK *w = obj->data;
    s32 player = w->player;

    if (BoardIsKill() || w->func(w)) {
        orb6HookObj[player] = NULL;
        orb6StepNum[player] = 0;
        if (!BoardIsKill()) {
            GWPlayer[player].moving = 0;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    GWPlayer[player].moving = 1; /* player.c waits for the hook's step, not for its own 25 frames */
}

static void Orb6MoveHookStart(s32 player, s32 from, s32 to, ORB6MOVEHOOK func)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, Orb6MoveHookUpdate);
    ORB6HOOKWORK *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6HOOKWORK), HU_MEMNUM_OVL);

    memset(w, 0, sizeof(ORB6HOOKWORK));
    w->player = player;
    w->to = to;
    w->func = func;
    w->mdl = -1;
    BoardSpacePosGet(0, from, &w->start); /* mbPlayerPosGet: where the step starts */
    BoardSpacePosGet(0, to, &w->end);
    obj->data = w;
    orb6HookObj[player] = obj;
}

/* the async scene of a roadblock, started as the step to it begins (ev_CapCall(work, 0)) */
typedef struct orb6_trap_proc {
    ORB6EVWORK ev;
    void (*func)(ORB6EVWORK *);
} ORB6TRAPPROC;

static void Orb6TrapMainProc(void)
{
    ORB6TRAPPROC *w = HuPrcCurrentGet()->user_data;

    w->func(&w->ev);
    HuPrcEnd();
}

static void Orb6TrapMainDestroy(void)
{
    HuMemDirectFree(HuPrcCurrentGet()->user_data);
}

static void Orb6TrapMainStart(void (*func)(ORB6EVWORK *), s32 player, s32 owner, s32 orb, s32 space)
{
    HUPROCESS *proc = HuPrcChildCreate(Orb6TrapMainProc, 0x2004, 0x6000, 0, boardMainProc);
    ORB6TRAPPROC *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6TRAPPROC), HU_MEMNUM_OVL);

    w->ev.lander = player;
    w->ev.owner = owner;
    w->ev.orb = orb;
    w->ev.space = space;
    w->func = func;
    proc->user_data = w;
    HuPrcDestructorSet2(proc, Orb6TrapMainDestroy);
}

static void Orb6Boble(ORB6EVWORK *ev);
static void Orb6BobleTrap(ORB6EVWORK *ev);
static void Orb6BiriQ(ORB6EVWORK *ev);
static void Orb6BiriQTrap(ORB6EVWORK *ev);
static void Orb6Dossun(ORB6EVWORK *ev);
static void Orb6DossunTrap(ORB6EVWORK *ev);
static void Orb6Tumujikun(ORB6EVWORK *ev);
static void Orb6TumujikunTrap(ORB6EVWORK *ev);
static void Orb6Bomhei(ORB6EVWORK *ev);
static void Orb6BomheiTrap(ORB6EVWORK *ev);
static void Orb6Patapata(ORB6EVWORK *ev);

/* ev_CapsuleData: main (+0), trap (+8), roadblock flag (+0x18) of the roadblocks that are in */
static BOOL Orb6TrapGet(s32 orb, void (**mainF)(ORB6EVWORK *), void (**trapF)(ORB6EVWORK *))
{
    *mainF = NULL;
    *trapF = NULL;
    switch (orb) {
        case ORB6_PODOBOO:
            *mainF = Orb6Boble;
            *trapF = Orb6BobleTrap;
            return TRUE;
        case ORB6_ZAP:
            *mainF = Orb6BiriQ;
            *trapF = Orb6BiriQTrap;
            return TRUE;
        case ORB6_THWOMP:
            *mainF = Orb6Dossun;
            *trapF = Orb6DossunTrap;
            return TRUE;
        case ORB6_TWEESTER:
            *mainF = Orb6Tumujikun;
            *trapF = Orb6TumujikunTrap;
            return TRUE;
        case ORB6_BOBOMB:
            *mainF = Orb6Bomhei;
            *trapF = Orb6BomheiTrap;
            return TRUE;
        case ORB6_KOOPA_TROOPA: /* no trap, flag 0: the scene runs at the space (Orb6WalkExec) */
            *mainF = Orb6Patapata;
            return TRUE;
        default:
            return FALSE;
    }
}

/* mbev_CapCallTrap(player, cur, next) */
static void Orb6CapCallTrap(s32 player, s32 next)
{
    void (*mainF)(ORB6EVWORK *);
    void (*trapF)(ORB6EVWORK *);
    s32 orb;
    s32 owner;

    if (Orb6MasuDispTypeGet(next) != 2) {
        return;
    }
    orb = OrbMasuGet(next);
    owner = OrbMasuOwnerGet(next);
    if (Orb6PlayerCheck(owner, player) || !Orb6TrapGet(orb, &mainF, &trapF)) {
        return;
    }
    HuAudMp6FXPlay(0x40B);
    if (orb6BiriQ[player & 3]) {
        orb6BiriQMasuNum = 60;
    }
    Orb6EffOpenCreateEx(player, next, TRUE, FALSE, FALSE);
    if (trapF != NULL && mainF != NULL) { /* ev_CapsuleData +0x18 */
        Orb6TrapMainStart(mainF, player, owner, orb, next);
    }
}

void Orb6WalkWatch(void)
{
    s32 p = GWSystem.player_curr;
    s32 cur;
    s32 next;
    s32 i;

    if (p < 0 || p > 3) {
        return;
    }
    if (p != orb6WalkPlayer) { /* a new move: PlayerMove clears the hook at its start (work +0x38 = 0) */
        for (i = 0; i < 4; i++) {
            orb6MoveHook[i] = NULL;
            orb6StepOn[i] = FALSE;
            orb6StepNum[i] = 0;
        }
        orb6WalkPlayer = p;
    }
    cur = GWPlayer[p].space_curr;
    next = GWPlayer[p].space_next;
    if (orb6StepOn[p]) {
        if (cur != orb6StepTo[p]) {
            if (orb6HookObj[p] == NULL) {
                orb6StepTime[p]++;
                orb6StepNum[p] = ORB6_WALK_STEP - orb6StepTime[p];
                if (orb6StepNum[p] < 0) {
                    orb6StepNum[p] = 0;
                }
            }
            return;
        }
        orb6StepOn[p] = FALSE; /* on the space */
        orb6StepNum[p] = 0;
    }
    if (!GWPlayer[p].moving || next < 0 || next == cur || orb6HookObj[p] != NULL) {
        return;
    }
    if (BoardPlayerSizeGet(p) == 2 || GWPlayer[p].bowser_suit) { /* space.c: no orbs for Mega / the Suit */
        return;
    }
    /* a step from cur to next has begun */
    orb6StepOn[p] = TRUE;
    orb6StepTo[p] = next;
    orb6StepTime[p] = 0;
    orb6StepNum[p] = ORB6_WALK_STEP;
    Orb6CapCallTrap(p, next);
    if (orb6MoveHook[p] != NULL) {
        Orb6MoveHookStart(p, cur, next, orb6MoveHook[p]);
        orb6MoveHook[p] = NULL;
    }
}

/* mbev_CapCall(player, value, 0, 1) at each space of the move */
static void Orb6BiriQShockCreate(s32 player);

s32 Orb6WalkExec(s32 player, s32 space, BOOL counts)
{
    void (*mainF)(ORB6EVWORK *);
    void (*trapF)(ORB6EVWORK *);
    ORB6EVWORK ev;
    s32 orb;
    s32 owner;
    s32 type;

    if (counts && orb6BiriQ[player & 3]) { /* PlayerBiriQFlashSet + mbev_CapBiriQShockCreate */
        Orb7PlayerBiriQSet(player, TRUE);
        Orb6BiriQShockCreate(player);
    }
    if (player == orb6CapPlayer && space == orb6CapMasuId) {
        orb = orb6CapMasuType;
        owner = orb6CapMasuPlayer;
    }
    else {
        orb = OrbMasuGet(space);
        owner = OrbMasuOwnerGet(space);
    }
    orb6CapMasuType = orb6CapMasuId = orb6CapPlayer = orb6CapMasuPlayer = -1;
    type = BoardSpaceTypeGet(0, space);
    if ((type != 1 && type != 2) || orb == ORB_NONE || OrbKindGet(orb) != ORB_KIND_ROADBLOCK) {
        return -1;
    }
    if (Orb6PlayerCheck(owner, player) || !Orb6TrapGet(orb, &mainF, &trapF)) {
        return -1;
    }
    omVibrate(player, 20, 4, 4);
    HuAudMp6FXPlay(0x40B);
    ev.lander = player;
    ev.owner = owner;
    ev.orb = orb;
    ev.space = space;
    if (trapF != NULL) {
        orb6TrapMoved = -1;
        trapF(&ev); /* ev_CapWorkInit / ev_CapWorkClose around it */
        return orb6TrapMoved; /* Tweester: the move goes on from there (mbev_CapMoveMasuSet on the last step) */
    }
    if (mainF != NULL) { /* flag 0 (Koopa Troopa): its scene runs here the way a Space Orb's does */
        orb6TrapMoved = -1;
        BoardCameraMoveSet(1); /* ev_CapsuleData +0x10 = 1: mbCameraPlayerViewSet(player, 0) */
        BoardCameraTargetPlayerSet(player);
        BoardStatusShowSetAll(1); /* +0xC = 1: mbev_CapStatusDispSetAll(1, 0) */
        Orb6PlayerRotateStart(player, 0.0f, 15);
        mainF(&ev); /* ev_CapCall(work, 1) */
        BoardStatusShowSetAll(1);
        BoardCameraTargetPlayerSet(player); /* mbCameraPlayerViewSet(player, roll > 1 ? 2 : 0) */
        return orb6TrapMoved; /* the walker now stands on the owner's space */
    }
    return -1;
}

/* ---- Podoboo (captrap.s mbev_CapBoble, ev_CapBobleOMExec, mbev_CapBobleTrap, mbev_CapBobleMove) -----------
 * As the step onto it starts, three fireballs (capsule.bin 0x3D, looping) stand in a ring around the space
 * (120 apart, 200-300 out, 100 up). Once the step has 60 frames or less to go they pop up one by one every
 * 2 frames (3 frames, sound 0x417); with 20 frames or less to go they leap one by one every 2 frames (15
 * frames, an arc 200-300 high) at the walker's feet. Fireball 0 grows on the walker (10 frames) and shrinks
 * away (30); the others go out. Metal walkers send them bouncing back to the ring, rolling (30 frames). As the
 * walker reaches the space 128 fire glows burst from it. The trap (not Metal): up to 10 coins are lost (shown
 * 250 over the walker), rumble 20/20; on the last space of the move a hop in place (move 15, 36 frames, 300
 * high, two turns), else the next step is a 300-high jump (1.75 steps, move 15, sound 0x400, the camera on a
 * mark 100 over the straight way). */
typedef struct orb6_boble {
    s32 player;
    s32 index;
    s16 mdl;
    s32 state;
    s32 t;
    float height;
    float angle;
    BOOL metal;
    BOOL done;
    Vec pos;
    Vec ring;
    Vec target;
    OMOBJ **slot;
} ORB6BOBLE;

static void Orb6BobleTargetGet(ORB6BOBLE *w)
{
    BoardPlayerPosGet(w->player, &w->target);
    w->target.x += 0.5 * (100.0 * sin(M_PI * w->angle / 180.0));
    w->target.z += 0.5 * (100.0 * cos(M_PI * w->angle / 180.0));
}

static void Orb6BobleUpdate(OMOBJ *obj)
{
    ORB6BOBLE *w = obj->data;
    float t;
    float s;
    Vec d;
    float dir;

    if (BoardIsKill() || w->done) {
        if (!BoardIsKill()) {
            *w->slot = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    switch (w->state) {
        case 1: /* up: sin(90 t) over 3 frames */
            t = (float)++w->t / 3.0f;
            s = sind(90.0f * t);
            BoardModelPosSetV(w->mdl, &w->pos);
            BoardModelScaleSet(w->mdl, s, s, s);
            BoardModelVisibilitySet(w->mdl, 1);
            if (t >= 1.0f) {
                BoardModelScaleSet(w->mdl, 1.0f, 1.0f, 1.0f);
                w->state++;
                w->t = 0;
            }
            break;
        case 3: /* the leap at the walker's feet, 15 frames */
            t = (float)++w->t / 15.0f;
            Orb6BobleTargetGet(w);
            w->pos.x = w->ring.x + t * (w->target.x - w->ring.x);
            s = sind(180.0f * t);
            w->pos.y = w->ring.y + t * (w->target.y - w->ring.y) + w->height * s;
            w->pos.z = w->ring.z + t * (w->target.z - w->ring.z);
            BoardModelPosSetV(w->mdl, &w->pos);
            BoardModelScaleSet(w->mdl, 1.0f, 1.0f, 1.0f);
            if (t >= 1.0f) {
                if (!w->metal) {
                    if (w->index == 0) {
                        w->state++;
                    }
                    else {
                        BoardModelVisibilitySet(w->mdl, 0);
                        w->state = 0x63;
                        w->t = 0;
                        w->done = TRUE;
                    }
                }
                else {
                    w->state = 10;
                }
                w->t = 0;
            }
            break;
        case 4: /* on the walker, growing to 2 over 10 frames */
            Orb6BobleTargetGet(w);
            BoardModelPosSetV(w->mdl, &w->target);
            t = (float)++w->t / 10.0f;
            s = 1.0f + sind(90.0f * t);
            BoardModelScaleSet(w->mdl, s, s, s);
            if (t >= 1.0f) {
                BoardModelScaleSet(w->mdl, 1.0f, 1.0f, 1.0f);
                w->state++;
                w->t = 0;
            }
            break;
        case 5: /* and shrinking away over 30 */
            Orb6BobleTargetGet(w);
            BoardModelPosSetV(w->mdl, &w->target);
            t = (float)++w->t / 30.0f;
            s = 2.0 * cos(M_PI * (90.0f * t) / 180.0);
            BoardModelScaleSet(w->mdl, s, s, s);
            if (t >= 1.0f) {
                BoardModelVisibilitySet(w->mdl, 0);
                w->state++;
                w->t = 0;
                w->done = TRUE;
            }
            break;
        case 10: /* Metal: bounced back to the ring, rolling, over 30 frames */
            t = (float)++w->t / 30.0f;
            w->pos.x = w->target.x + t * (w->ring.x - w->target.x);
            s = sind(180.0f * t);
            w->pos.y = w->target.y + t * (w->ring.y - w->target.y) + w->height * s;
            w->pos.z = w->target.z + t * (w->ring.z - w->target.z);
            BoardModelPosSetV(w->mdl, &w->pos);
            s = cos(M_PI * (90.0f * t) / 180.0);
            BoardModelScaleSet(w->mdl, s, s, s);
            VECSubtract(&w->ring, &w->target, &d);
            dir = 180.0 * (atan2(d.x, d.z) / M_PI);
            BoardModelRotSet(w->mdl, 180.0f * (sind(dir) * t), 0.0f, 180.0f * (cosd(dir) * t));
            if (t >= 1.0f) {
                BoardModelVisibilitySet(w->mdl, 0);
                w->state++;
                w->t = 0;
                w->done = TRUE;
            }
            break;
        default:
            break;
    }
}

static void Orb6Boble(ORB6EVWORK *ev)
{
    ORB7EFF *glow = Orb7GlowFireEffCreate();
    OMOBJ *objs[3];
    s16 mdls[3];
    ORB6BOBLE *w;
    OMOBJ *obj;
    GXColor c;
    Vec spos;
    Vec p;
    Vec vel;
    float angle = 0.0f;
    float total;
    float progress;
    float speed;
    float elev;
    float az;
    s32 count;
    s32 n;
    s32 num;
    s32 i;

    HuPrcVSleep();
    BoardSpacePosGet(0, ev->space, &spos);
    for (i = 0; i < 3; i++) {
        mdls[i] = Orb6ObjCreate(0xC003D, TRUE);
        BoardModelAttrSet(mdls[i], HU3D_MOTATTR_LOOP); /* mbObjAttrSet(0x40000001) */
        BoardModelVisibilitySet(mdls[i], 0);
        obj = omAddObjEx(boardObjMan, 0x101, 0, 0, -1, Orb6BobleUpdate);
        objs[i] = obj;
        w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6BOBLE), HU_MEMNUM_OVL);
        memset(w, 0, sizeof(ORB6BOBLE));
        w->player = ev->lander;
        w->index = i;
        w->mdl = mdls[i];
        w->metal = OrbTurnFlagCheck(ev->lander, ORB_TURN_METAL);
        w->height = 100.0f * (2.0f + Orb6Rand());
        w->angle = angle + 120.0f * i;
        w->pos.x = spos.x + 2.0 * (100.0 * sin(M_PI * w->angle / 180.0));
        w->pos.y = spos.y + 100.0f;
        w->pos.z = spos.z + 2.0 * (100.0 * cos(M_PI * w->angle / 180.0));
        w->ring = w->pos;
        w->target.x = spos.x + 50.0f * (-0.5f + Orb6Rand());
        w->target.y = spos.y + 100.0f;
        w->target.z = spos.z + 50.0f * (-0.5f + Orb6Rand());
        w->slot = &objs[i];
        obj->data = w;
        HuPrcVSleep();
    }
    while ((num = Orb6CapMasuNumGet(ev->lander)) < 0 || num > 60) {
        HuPrcVSleep();
    }
    count = n = 0;
    do { /* up, one every 2 frames */
        HuPrcVSleep();
        if (++count > 1 && n < 3) {
            HuAudMp6FXPlay(0x417);
            ((ORB6BOBLE *)objs[n]->data)->state++;
            count = 0;
            n++;
        }
        num = Orb6CapMasuNumGet(ev->lander);
    } while (num < 0 || num > 20 || n < 3);
    total = Orb6CapMasuNumGet(ev->lander);
    if (total <= 0.0f) {
        total = 1.0f;
    }
    count = n = 0;
    do { /* the leaps, one every 2 frames, until the walker is on the space */
        progress = 1.0f - (Orb6CapMasuNumGet(ev->lander) - 1) / total;
        num = Orb6CapMasuNumGet(ev->lander);
        if (++count > 1 && n < 3) {
            ((ORB6BOBLE *)objs[n]->data)->state++;
            count = 0;
            n++;
        }
        HuPrcVSleep();
    } while (progress < 1.0f && Orb6CapMasuNumGet(ev->lander) <= num);
    for (i = 0; i < 0x80; i++) { /* the fire burst */
        elev = 45.0f * Orb6Rand();
        az = 360.0f * Orb6Rand();
        speed = 100.0f * (0.21f * Orb6Rand());
        p.x = spos.x + 0.5f * (100.0f * (-0.5f + Orb6Rand()));
        p.y = spos.y + 100.0f + 0.5f * (100.0f * (-0.5f + Orb6Rand()));
        p.z = spos.z + 0.5f * (100.0f * (-0.5f + Orb6Rand()));
        vel.x = speed * sind(elev) * sind(az);
        vel.y = speed * cosd(elev);
        vel.z = speed * sind(elev) * cosd(az);
        c.r = 128.0f + 127.0f * Orb6Rand();
        c.g = 64.0f + 63.0f * Orb6Rand();
        c.b = 0x20;
        c.a = 192.0f + 63.0f * Orb6Rand();
        Orb7GlowEffAdd(glow, &p, &vel, (s32)(60.0f * (0.8f + 0.3f * Orb6Rand())), &c,
            100.0f * (0.2f + 0.1f * Orb6Rand()), 3.0f * (-0.5f + Orb6Rand()), 0.8166667f);
        if (i == 0x40) {
            HuPrcVSleep();
        }
    }
    while (n < 3) { /* the leaps not yet started */
        if (++count > 1 && n < 3) {
            ((ORB6BOBLE *)objs[n]->data)->state++;
            count = 0;
            n++;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 3;) {
        for (i = 0; i < 3 && objs[i] == NULL; i++) {
        }
        HuPrcVSleep();
    }
    /* ev_CapKill: the event's models; the glows are let burn out first (MP6 leaves its effect object) */
    for (i = 0; i < 3; i++) {
        BoardModelKill(mdls[i]);
    }
    for (i = 0; i < 300 && Orb7GlowEffDispGet(glow) > 0; i++) {
        HuPrcVSleep();
    }
    Orb7GlowEffKill(glow);
}

/* mbev_CapBobleMove: the step after a Podoboo, a 300-high jump over 1.75 steps */
static BOOL Orb6BobleMove(ORB6HOOKWORK *w)
{
    s32 player = w->player;
    Vec d;
    Vec pos;
    Vec mark;
    float t;

    if (w->len == 0) {
        w->len = 1.75f * ORB6_WALK_STEP;
        VECSubtract(&w->end, &w->start, &d);
        w->rot.x = w->rot.z = 0.0f;
        w->rot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
        w->mdl = Orb6ObjCreate(0xC0044, FALSE);
        mark = w->start;
        mark.y += 100.0f;
        BoardModelPosSetV(w->mdl, &mark);
        BoardModelVisibilitySet(w->mdl, 0);
        BoardCameraTargetModelSet(w->mdl); /* mbCameraFocusObjSet */
        BoardPlayerMotionStart(player, Orb6StdMotion(player, 15), HU3D_MOTATTR_LOOP);
        HuAudMp6FXPlay(0x400);
        w->t = 1;
    }
    if (w->t < w->len) {
        t = (float)w->t / w->len;
        pos.x = w->start.x + t * (w->end.x - w->start.x);
        pos.y = w->start.y + t * (w->end.y - w->start.y) + 300.0 * sin(M_PI * (180.0f * t) / 180.0);
        pos.z = w->start.z + t * (w->end.z - w->start.z);
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSetV(player, &w->rot);
        orb6StepNum[player] = w->len - w->t;
        mark.x = pos.x;
        mark.y = w->start.y + t * (w->end.y - w->start.y) + 100.0f;
        mark.z = pos.z;
        BoardModelPosSetV(w->mdl, &mark);
        w->t++;
        return FALSE;
    }
    BoardPlayerPosSetV(player, &w->end);
    BoardPlayerRotSetV(player, &w->rot);
    orb6StepNum[player] = 0;
    BoardCameraTargetPlayerSet(player); /* mbCameraFocusPlayerSet */
    BoardModelKill(w->mdl);
    return TRUE;
}

/* mbev_CapBobleTrap */
static void Orb6BobleTrap(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s32 coins;
    Vec pos;
    Vec rot;
    float t;
    s32 i;

    if (OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        return;
    }
    Orb6MoveHookSet(player, Orb6BobleMove);
    coins = BoardPlayerCoinsGet(player);
    if (coins > 10) {
        coins = 10;
    }
    Orb6CoinAddDispExec(player, -coins, 0, 1);
    BoardPlayerPosGet(player, &pos);
    pos.y += 250.0f;
    if (coins != 0) {
        Orb6CoinDispCreate(&pos, -coins);
    }
    omVibrate(player, 20, 20, 0);
    if (GWPlayer[player].roll > 1 || _CheckFlag(FLAG_ID_MAKE(2, 1))) {
        return;
    }
    /* the last space: a hop in place */
    Orb6MoveHookSet(player, NULL); /* PlayerMove ends here and clears it */
    BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 15), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
    BoardPlayerRotGet(player, &rot);
    for (i = 1; i <= 36; i++) {
        t = i / 36.0f;
        BoardSpacePosGet(0, GWPlayer[player].space_curr, &pos);
        pos.y += 3.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSet(player, 0.0f, rot.y + 720.0f * t, 0.0f);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}


/* ---- Zap (captrap.s mbev_CapBiriQ, mbev_CapBiriQTrap, mbev_CapBiriQMetalShock; capevent.s
 * mbev_CapBiriQShockCreate / MetalShockCreate) ----------------------------------------------------------------
 * As the step onto it starts, three Zap balls (capsule.bin 0x43, looping) wait; with 20 frames or less to go
 * they circle the space (6 deg a frame, 100 up), closing in from 300 to 100 and growing as the walker comes.
 * Not Metal: 30 frames circling the walker, then 20 closing in and shrinking. Metal: they fly off (16 out,
 * 20-35 up, gravity 0.408, x 0.98 up/down) for 60 frames, rolling and fading. The trap: the walker is zapped
 * (not Metal) and shocked: three ring hits turned 45-90 apart, three bolts riding the walker 100 up (12, 15,
 * 18 jumps), 128 blue sparks, sound 0x41D; not Metal: camera shake 18 / 50, rumble 20/7/3, up to 5 coins lost
 * (250 over), the shock move (0x1E from frame 50), idle; it holds the walk 60 frames. Each later space that
 * counts this move flashes and shocks again; no coins left ends the zap. */
static void Orb6BiriQNumUpdate(OMOBJ *obj)
{
    if (BoardIsKill() || --orb6BiriQMasuNum <= 0) {
        orb6BiriQMasuNum = 0;
        orb6BiriQNumObj = NULL;
        omDelObjEx(boardObjMan, obj);
    }
}

/* mbev_CapBiriQMetalShock: asyncF = the Metal walker's (MetalShockCreate), which never holds the walk */
static void Orb6BiriQShock(s32 player, BOOL asyncF)
{
    BOOL metal = OrbTurnFlagCheck(player, ORB_TURN_METAL);
    ORB7EFF *ring = Orb7RingHitEffCreate();
    ORB7EFF *glow;
    ORB7EFF *elec;
    s32 mot = -1;
    s32 coins;
    s32 no;
    s32 i;
    static const Vec ofs = { 0.0f, 100.0f, 0.0f }; /* biriQEffectOfs */
    Vec ppos;
    Vec pos;
    Vec rot;
    Vec scale;
    Vec vel;
    GXColor c;
    float elev;
    float az;
    float speed;

    HuPrcVSleep();
    glow = Orb7GlowFireEffCreate();
    HuPrcVSleep();
    elec = Orb6ElectricEffCreate();
    HuPrcVSleep();
    BoardPlayerPosGet(player, &ppos);
    HuPrcVSleep();
    rot.x = 360.0f * Orb6Rand();
    rot.y = 360.0f * Orb6Rand();
    rot.z = 360.0f * Orb6Rand();
    for (i = 0; i < 3; i++) {
        pos = ppos;
        pos.y += 100.0f;
        scale.x = 0.5f;
        scale.y = 2.5f;
        scale.z = 100.0f * (2.0f + 1.5f * Orb6Rand());
        Orb7EffColorSet(&c, BoardRandMod(0x8000));
        Orb7RingEffAdd(ring, &pos, &rot, &scale, 1, (s32)(60.0 * (0.3 + 0.15 * Orb6Rand())), i, &c);
        rot.x += 45.0f + 45.0f * Orb6Rand();
        rot.y += 45.0f + 45.0f * Orb6Rand();
        rot.z += 45.0f + 45.0f * Orb6Rand();
    }
    VECAdd(&ppos, &ofs, &pos);
    no = Orb6ElectricEffAdd(elec, &pos, 12, 1);
    Orb6ElectricEffModelSet(elec, BoardPlayerModelGet(player), no, (Vec *)&ofs);
    no = Orb6ElectricEffAdd(elec, &pos, 15, 1);
    Orb6ElectricEffModelSet(elec, BoardPlayerModelGet(player), no, (Vec *)&ofs);
    no = Orb6ElectricEffAdd(elec, &pos, 18, 1);
    Orb6ElectricEffModelSet(elec, BoardPlayerModelGet(player), no, (Vec *)&ofs);
    HuPrcVSleep();
    for (i = 0; i < 0x80; i++) {
        elev = 180.0f * Orb6Rand() - 90.0f;
        az = 360.0f * Orb6Rand();
        speed = 100.0f * (0.21f * Orb6Rand());
        pos.x = ppos.x + 0.5f * (100.0f * (Orb6Rand() - 0.5f));
        pos.y = ppos.y + 0.5f * (100.0f * (Orb6Rand() - 0.5f)) + 100.0f;
        pos.z = ppos.z + 0.5f * (100.0f * (Orb6Rand() - 0.5f));
        vel.x = speed * sind(elev) * sind(az);
        vel.y = speed * cosd(elev);
        vel.z = speed * sind(elev) * cosd(az);
        c.r = 64.0f + 63.0f * Orb6Rand();
        c.g = 127.0f + 63.0f * Orb6Rand();
        c.b = 192.0f + 63.0f * Orb6Rand();
        c.a = 192.0f + 63.0f * Orb6Rand();
        Orb7GlowEffAdd(glow, &pos, &vel, (s32)(60.0f * (0.4f + 0.2f * Orb6Rand())), &c, 100.0f * (0.2f + 0.1f * Orb6Rand()),
            3.0f * (-0.5f + Orb6Rand()), 0.0f);
        if (i == 0x40) {
            HuPrcVSleep();
        }
    }
    HuAudMp6FXPlay(0x41D);
    if (!metal) {
        BoardCameraQuakeSet(18, 50.0f); /* mbCameraShakeSet */
        HuPrcVSleep();
        omVibrate(player, 20, 7, 3);
        coins = BoardPlayerCoinsGet(player);
        if (coins > 5) {
            coins = 5;
        }
        BoardPlayerPosGet(player, &pos);
        pos.y += 250.0f;
        Orb6CoinAddDispExec(player, -coins, 0, 1);
        Orb6CoinDispCreate(&pos, -coins);
        HuPrcVSleep();
        mot = Orb6PlayerMotionCreate(player, 0x93001E, 0x1B);
        BoardPlayerMotionShiftSet(player, mot, 50.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (i = 0; i < 600 && BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) != -1; i++) {
            HuPrcVSleep();
        }
        for (i = 0; i < 600 && !BoardPlayerMotionEndCheck(player); i++) {
            HuPrcVSleep();
        }
        Orb6PlayerMotShiftWait(player, 1, HU3D_MOTATTR_LOOP, TRUE);
    }
    for (i = 0; i < 600 && Orb7RingEffDispGet(ring) != 0; i++) {
        HuPrcVSleep();
    }
    for (i = 0; i < 600 && Orb7GlowEffDispGet(glow) != 0; i++) {
        HuPrcVSleep();
    }
    if (!asyncF) {
        for (i = 0; i < 600 && Orb6BiriQShockDelayGet(player) > 0; i++) {
            HuPrcVSleep();
        }
    }
    if (BoardPlayerCoinsGet(player) <= 0 && orb6BiriQ[player & 3]) {
        Orb6PlayerBiriQSet(player, FALSE);
    }
    if (mot != -1) {
        BoardPlayerMotionKill(player, mot);
    }
    Orb7RingEffKill(ring);
    Orb7GlowEffKill(glow);
    Orb6ElectricEffKill(elec);
}

/* mbev_CapBiriQShockCreate: the shock holds the walk (biriQMasuNum 60, counted down) */
static void Orb6BiriQShockCreate(s32 player)
{
    orb6BiriQMasuNum = 60;
    if (orb6BiriQNumObj == NULL) {
        orb6BiriQNumObj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6BiriQNumUpdate);
    }
    Orb6BiriQShock(player, FALSE);
    orb6BiriQMasuNum = 0;
}

/* mbev_CapBiriQMetalShockCreate: a child process; the walk goes on */
static void Orb6BiriQMetalShockMain(void)
{
    Orb6BiriQShock((s32)(intptr_t)HuPrcCurrentGet()->user_data, TRUE);
    HuPrcEnd();
}

static void Orb6BiriQMetalShockCreate(s32 player)
{
    HUPROCESS *proc;

    orb6BiriQMasuNum = 0;
    proc = HuPrcChildCreate(Orb6BiriQMetalShockMain, 0x2004, 0x6000, 0, boardMainProc);
    proc->user_data = (void *)(intptr_t)player;
}

static void Orb6BiriQ(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s16 mdl[3];
    float ang[3];
    Vec spos;
    Vec ppos;
    Vec pos[3];
    Vec vel[3];
    Vec rot;
    float a0;
    float total;
    float p;
    float c;
    float elev;
    float speed;
    s32 num;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        mdl[i] = Orb6ObjCreate(0xC0043, TRUE);
        BoardModelVisibilitySet(mdl[i], 0);
        BoardModelAttrSet(mdl[i], HU3D_MOTATTR_LOOP);
    }
    BoardSpacePosGet(0, ev->space, &spos);
    do {
        HuPrcVSleep();
        num = Orb6CapMasuNumGet(player);
    } while (num < 0 || num > 20);
    a0 = 360.0f * Orb6Rand();
    for (i = 0; i < 3; i++) {
        ang[i] = a0 + 120.0f * i;
    }
    total = Orb6CapMasuNumGet(player);
    if (total <= 0.0f) {
        total = 1.0f;
    }
    do { /* round the space, closing in as the walker comes */
        p = 1.0f - (Orb6CapMasuNumGet(player) - 1) / total;
        num = Orb6CapMasuNumGet(player);
        for (i = 0; i < 3; i++) {
            ang[i] += 6.0f;
            pos[i].x = spos.x + (100.0f + 2.0f * (100.0f * (1.0f - p))) * sind(ang[i]);
            pos[i].y = spos.y + 100.0f + 2.0f * (100.0f * (1.0f - p));
            pos[i].z = spos.z + (100.0f + 2.0f * (100.0f * (1.0f - p))) * cosd(ang[i]);
            BoardModelPosSetV(mdl[i], &pos[i]);
            BoardModelScaleSet(mdl[i], p, p, p);
            BoardModelVisibilitySet(mdl[i], 1);
        }
        HuPrcVSleep();
    } while (p < 1.0f && Orb6CapMasuNumGet(player) <= num);
    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        for (j = 1; j <= 30; j++) { /* round the walker */
            BoardPlayerPosGet(player, &ppos);
            for (i = 0; i < 3; i++) {
                ang[i] += 6.0f;
                pos[i].x = ppos.x + 100.0 * sind(ang[i]);
                pos[i].y = ppos.y + 100.0f;
                pos[i].z = ppos.z + 100.0 * cosd(ang[i]);
                BoardModelPosSetV(mdl[i], &pos[i]);
            }
            HuPrcVSleep();
        }
        for (j = 1; j <= 20; j++) { /* into the walker */
            c = cos(M_PI * (90.0f * (j / 20.0f)) / 180.0);
            BoardPlayerPosGet(player, &ppos);
            for (i = 0; i < 3; i++) {
                ang[i] += 6.0f;
                pos[i].x = ppos.x + 100.0 * (sind(ang[i]) * cos(M_PI * (90.0f * (j / 20.0f)) / 180.0));
                pos[i].y = ppos.y + 100.0f;
                pos[i].z = ppos.z + 100.0 * (cosd(ang[i]) * cos(M_PI * (90.0f * (j / 20.0f)) / 180.0));
                BoardModelPosSetV(mdl[i], &pos[i]);
                BoardModelScaleSet(mdl[i], c, c, c);
            }
            HuPrcVSleep();
        }
    }
    else {
        for (i = 0; i < 3; i++) { /* knocked away by the Metal walker */
            elev = 20.0f + 15.0f * Orb6Rand();
            speed = 100.0f * (0.16f * Orb6Rand());
            vel[i].x = speed * sind(elev) * sind(ang[i]);
            vel[i].y = speed * cosd(elev);
            vel[i].z = speed * sind(elev) * cosd(ang[i]);
        }
        for (j = 0; j < 60; j++) {
            p = j / 60.0f;
            for (i = 0; i < 3; i++) {
                VECAdd(&pos[i], &vel[i], &pos[i]);
                vel[i].y -= 0.40833333f;
                vel[i].y *= 0.98f;
                BoardModelPosSetV(mdl[i], &pos[i]);
                BoardModelRotGet(mdl[i], &rot);
                rot.z = p * (180.0f * -(0.25f * vel[i].x));
                BoardModelRotSetV(mdl[i], &rot);
                BoardModelAlphaSet(mdl[i], (u8)(255.0f * (1.0f - p)));
            }
            HuPrcVSleep();
        }
    }
    for (i = 0; i < 3; i++) { /* ev_CapKill */
        BoardModelKill(mdl[i]);
    }
}

/* mbev_CapBiriQTrap */
static void Orb6BiriQTrap(ORB6EVWORK *ev)
{
    s32 player = ev->lander;

    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        Orb6PlayerBiriQSet(player, TRUE);
    }
    if (OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        Orb6BiriQMetalShockCreate(player);
    }
    else {
        Orb6BiriQShockCreate(player);
    }
}


/* mbev_CapPlayerSquishSet(list, space): everyone on the space flat (move 10 held at frame 20); how many */
static s32 Orb6PlayerSquishSet(s32 *list, s32 space)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == space) {
            list[n++] = i;
        }
    }
    for (i = 0; i < n; i++) {
        BoardPlayerMotionStart(list[i], Orb6StdMotion(list[i], 10), HU3D_MOTATTR_NONE); /* mbPlayerMotionSet */
        BoardPlayerMotionTimeSet(list[i], 20.0f);
        BoardPlayerMotionSpeedSet(list[i], 0.0f);
    }
    return n;
}

/* mbev_CapPlayerStunSet(list, n, 0): they get up (the rest of move 10), then stand dizzy (move 6) */
static void Orb6PlayerStunSet(s32 *list, s32 n)
{
    s32 i;
    s32 guard;

    for (i = 0; i < n; i++) {
        BoardPlayerMotionSpeedSet(list[i], 1.0f);
    }
    for (guard = 0; guard < 600; guard++) {
        HuPrcVSleep();
        for (i = 0; i < n && BoardPlayerMotionEndCheck(list[i]); i++) {
        }
        if (i >= n) {
            break;
        }
    }
    for (i = 0; i < n; i++) {
        BoardPlayerMotionShiftSet(list[i], Orb6StdMotion(list[i], 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
}

/* ---- Thwomp (captrap.s mbev_CapDossun, mbev_CapDossunTrap) -------------------------------------------------
 * A Thwomp (capsule.bin 0x3E, looping) comes down from 1000 over the space as the walker's last 20 frames go
 * by (sin(90 (1 - p)) of the way). Not Metal: sounds 0x41E and 0x3AB, heavy dust, it stays 60 frames and goes
 * back up over 120 (sin(90 t)). The trap: the move ends on the space, everyone on it is flattened (rumble
 * 20/7/3), 60 frames, the camera back on the walker, 60, they get up dizzy, 60, idle. Metal: it stops 150 up
 * on the walker, a yellow ring hit, and it is knocked away (300-500 out, 100-200 up, 500 high, turning) fading
 * over 60 frames; nothing happens to the walker. */
static void Orb6Dossun(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    BOOL metal = OrbTurnFlagCheck(player, ORB_TURN_METAL);
    ORB7EFF *explode = Orb7ExplodeEffCreate();
    ORB7EFF *ring = Orb7RingHitEffCreate();
    s16 mdl = Orb6ObjCreate(0xC003E, FALSE);
    Vec base;
    Vec top;
    Vec pos;
    Vec rot;
    Vec sc;
    GXColor c;
    float total;
    float p;
    float s;
    float d;
    float a;
    float rx;
    float rz;
    s32 num;
    s32 i;

    BoardModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    BoardSpacePosGet(0, ev->space, &base);
    top = base;
    top.y += 1000.0f;
    if (metal) {
        base.y += 150.0f;
    }
    do {
        HuPrcVSleep();
        num = Orb6CapMasuNumGet(player);
    } while (num < 0 || num > 20);
    total = Orb6CapMasuNumGet(player);
    if (total <= 0.0f) {
        total = 1.0f;
    }
    do {
        p = 1.0f - (Orb6CapMasuNumGet(player) - 1) / total;
        num = Orb6CapMasuNumGet(player);
        s = sin(M_PI * (90.0f * (1.0f - p)) / 180.0);
        BoardSpacePosGet(0, ev->space, &base);
        if (metal) {
            base.y += 150.0f;
        }
        pos.x = base.x + s * (top.x - base.x);
        pos.y = base.y + s * (top.y - base.y);
        pos.z = base.z + s * (top.z - base.z);
        BoardModelPosSetV(mdl, &pos);
        BoardModelVisibilitySet(mdl, 1);
        HuPrcVSleep();
    } while (p < 1.0f && Orb6CapMasuNumGet(player) <= num);
    if (!metal) {
        HuAudMp6FXPlay(0x41E);
        HuAudMp6FXPlay(0x3AB);
        Orb7DustHeavyAdd(explode, &base);
        BoardModelPosSetV(mdl, &base);
        for (i = 0; i < 60; i++) {
            BoardSpacePosGet(0, ev->space, &base);
            BoardModelPosSetV(mdl, &base);
            HuPrcVSleep();
        }
        for (i = 0; i < 120; i++) {
            s = sin(M_PI * (90.0f * (i / 120.0f)) / 180.0);
            BoardSpacePosGet(0, ev->space, &base);
            pos.x = base.x + s * (top.x - base.x);
            pos.y = base.y + s * (top.y - base.y);
            pos.z = base.z + s * (top.z - base.z);
            BoardModelPosSetV(mdl, &pos);
            BoardModelVisibilitySet(mdl, 1);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(mdl, 0);
    }
    else {
        BoardPlayerPosGet(player, &pos);
        pos.y += 150.0f;
        sc.x = 0.5f;
        sc.y = 3.0f;
        sc.z = 100.0f * (1.0f + 0.25f * Orb6Rand());
        rot.x = 90.0f + 20.0f * (-0.5f + Orb6Rand());
        rot.y = 0.0f;
        rot.z = 20.0f * (-0.5f + Orb6Rand());
        c.r = 0xFF;
        c.g = 0xFF;
        c.b = 0x7F;
        c.a = 0xFF;
        Orb7RingEffAdd(ring, &pos, &rot, &sc, 1, 12, 2, &c);
        d = 100.0f * (3.0f + 2.0f * Orb6Rand());
        a = 360.0f * Orb6Rand();
        rx = 180.0 * sin(M_PI * (90.0f * a) / 180.0);
        rz = 180.0 * cos(M_PI * (90.0f * a) / 180.0);
        top.x = base.x + d * sind(a);
        top.z = base.z + d * sind(a); /* MP6 uses sin for z too */
        top.y = base.y + 100.0f * (1.0f + Orb6Rand());
        for (i = 0; i < 60; i++) {
            s = sin(M_PI * (90.0f * (i / 60.0f)) / 180.0);
            pos.x = base.x + s * (top.x - base.x);
            pos.y = base.y + s * (top.y - base.y) + 5.0 * (100.0 * sin(M_PI * (180.0f * s) / 180.0));
            pos.z = base.z + s * (top.z - base.z);
            BoardModelPosSetV(mdl, &pos);
            BoardModelRotSet(mdl, rx * s, 0.0f, rz * s);
            BoardModelAlphaSet(mdl, (u8)(255.0f - 255.0f * s));
            HuPrcVSleep();
        }
    }
    /* ev_CapKill */
    BoardModelKill(mdl);
    for (i = 0; i < 300 && (Orb7RingEffDispGet(ring) != 0); i++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(explode);
    Orb7RingEffKill(ring);
}

/* mbev_CapDossunTrap */
static void Orb6DossunTrap(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s32 list[4];
    s32 n;
    s32 i;

    if (OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        return;
    }
    GWPlayer[player].roll = 1; /* GwPlayer +0xA = 0: player.c counts this space and stops */
    BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
    for (i = 0; i < 4; i++) {
        if (GWPlayer[i].space_curr == GWPlayer[player].space_curr) {
            omVibrate(i, 20, 7, 3);
        }
    }
    n = Orb6PlayerSquishSet(list, GWPlayer[player].space_curr);
    HuPrcSleep(60);
    BoardCameraTargetPlayerSet(player); /* mbCameraPlayerViewSet(player, 0) */
    HuPrcSleep(60);
    Orb6PlayerStunSet(list, n);
    HuPrcSleep(60);
    Orb6PlayerIdleWait();
}


/* ---- Tweester (captrap.s mbev_CapTumujikun, mbev_CapTumujikunTrap) ------------------------------------------
 * With 20 frames or less of the step to go its swirl (capsule.bin 0x42, at half speed, twice the size) opens on
 * the space (sound 0x437); as the walker arrives the Tweester (0x3F, moves 0x40 0x41) rises in 30 frames
 * (sound 0x437, held). Not Metal: 30 frames on, sound 0x439, it flies 1000 up fading over 60 and the wind
 * stops. Metal: it is crushed flat in 12 frames, the swirl fading, heavy dust, sound 0x43A.
 * The trap, not Metal: the camera on a mark 100 over the walker, the tumble move (0x22), rumble 20/4/4; the
 * walker is drawn into the Tweester 200 up (30 frames, turning), spun there (rumble 90/7/3, 30 frames, 20 bob)
 * and flung 1000 up (45). Hidden, dissolve out; another space is drawn (starting at a random one: a red or
 * blue space that is not this one, can be walked into and holds no roadblock; then their own roadblocks too;
 * then any red or blue); the mark goes there, dissolve in, and the walker drops from 2000 onto it in 60 frames,
 * turning 30 a frame; stands dizzy (move 6) 60 frames, idle; the move goes on from there. Metal: lifted 400 in
 * 30 frames (move 0x8E0021), held 9, dropped back in 12 (move 5 from frame 6). */
static void Orb6Tumujikun(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s16 mdl = Orb6ObjCreate(0xC003F, FALSE);
    s16 swirl;
    ORB7EFF *explode = NULL;
    Vec space;
    Vec top;
    Vec pos;
    float total;
    float p;
    float s;
    s32 num;
    s32 se;
    s32 i;

    BoardModelMotionCreate(mdl, Orb6DataNum(0xC0040));
    BoardModelMotionCreate(mdl, Orb6DataNum(0xC0041));
    BoardModelVisibilitySet(mdl, 0);
    swirl = Orb6ObjCreate(0xC0042, FALSE);
    BoardModelVisibilitySet(swirl, 0);
    BoardSpacePosGet(0, ev->space, &space);
    top = space;
    top.y += 1000.0f;
    do {
        HuPrcVSleep();
        num = Orb6CapMasuNumGet(player);
    } while (num < 0 || num > 20);
    HuAudMp6FXPlay(0x437);
    BoardModelMotionTimeSet(swirl, 0.0f);
    BoardModelMotionSpeedSet(swirl, 0.5f);
    BoardModelPosSetV(swirl, &space);
    BoardModelScaleSet(swirl, 2.0f, 2.0f, 2.0f);
    BoardModelVisibilitySet(swirl, 1);
    HuPrcSleep(15);
    total = Orb6CapMasuNumGet(player);
    if (total <= 0.0f) {
        total = 1.0f;
    }
    do {
        p = 1.0f - (Orb6CapMasuNumGet(player) - 1) / total;
        num = Orb6CapMasuNumGet(player);
        HuPrcVSleep();
    } while (p < 1.0f && Orb6CapMasuNumGet(player) <= num);
    se = HuAudMp6FXPlay(0x437);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelPosSetV(mdl, &space);
    BoardModelVisibilitySet(mdl, 1);
    for (i = 0; i < 30; i++) {
        BoardModelScaleSet(mdl, 1.5f, 1.5 * sin(M_PI * (90.0f * (i / 30.0f)) / 180.0), 1.5f);
        HuPrcVSleep();
    }
    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        HuPrcSleep(30);
        HuAudMp6FXPlay(0x439);
        for (i = 0; i < 60; i++) {
            s = sin(M_PI * (90.0f * (i / 60.0f)) / 180.0);
            pos.x = space.x + s * (top.x - space.x);
            pos.y = space.y + s * (top.y - space.y);
            pos.z = space.z + s * (top.z - space.z);
            BoardModelPosSetV(mdl, &pos);
            BoardModelAlphaSet(mdl, (u8)(255.0f * (1.0f - s)));
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(mdl, 0);
        if (se != -1) {
            HuAudFXStop(se);
        }
    }
    else {
        explode = Orb7ExplodeEffCreate();
        for (i = 0; i < 12; i++) {
            p = i / 12.0f;
            BoardModelScaleSet(mdl, 1.5f, 1.5 * cos(M_PI * (90.0f * p) / 180.0), 1.5f);
            BoardModelAlphaSet(swirl, (u8)(255.0f * (1.0f - p)));
            HuPrcVSleep();
        }
        BoardSpacePosGet(0, ev->space, &space);
        Orb7DustHeavyAdd(explode, &space);
        if (se != -1) {
            HuAudFXStop(se);
        }
        HuAudMp6FXPlay(0x43A);
        for (i = 0; i < 600 && Orb7ExplodeEffAnimGet(explode) > 0; i++) {
            HuPrcVSleep();
        }
    }
    /* ev_CapKill */
    BoardModelKill(mdl);
    BoardModelKill(swirl);
    if (explode != NULL) {
        Orb7ExplodeEffKill(explode);
    }
}

/* mbBranchAttrGet / mbMasuMAttrGet stand-in: a space no way leads into is not walked into */
static BOOL Orb6MasuWalkable(s32 space)
{
    s32 num = BoardSpaceCountGet(0);
    BoardSpace *sp;
    s32 i;
    s32 j;

    for (i = 1; i <= num; i++) {
        sp = BoardSpaceGet(0, i);
        if (sp == NULL) {
            continue;
        }
        for (j = 0; j < sp->link_cnt; j++) {
            if (sp->link[j] == space) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/* the Tweester's drop space (three passes from a random start, as mbev_CapTumujikunTrap) */
static s32 Orb6TumujikunMasuGet(s32 player, s32 cur)
{
    s32 n = BoardSpaceCountGet(0);
    s32 start;
    s32 pass;
    s32 type;
    s32 m = 1;
    s32 i;

    if (n <= 0) {
        return cur;
    }
    start = BoardRandMod(n);
    for (pass = 0; pass < 3; pass++) {
        for (i = 0; i < n; i++) {
            m = start + i;
            if (m >= n) {
                m -= n;
            }
            if (m == 0) {
                m++;
            }
            if (m == cur || !Orb6MasuWalkable(m)) {
                continue;
            }
            if (pass == 0 && Orb6MasuDispTypeGet(m) == 2) {
                continue;
            }
            if (pass == 1 && Orb6MasuDispTypeGet(m) == 2 && OrbMasuOwnerGet(m) != player) {
                continue;
            }
            type = BoardSpaceTypeGet(0, m);
            if (type == 1 || type == 2) {
                return m;
            }
        }
    }
    return m;
}


/* mbev_CapTumujikunTrap */
static void Orb6TumujikunTrap(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s32 cur = GWPlayer[player].space_curr;
    s32 dest;
    s32 mot;
    s16 mark;
    Vec ppos;
    Vec rot;
    Vec a;
    Vec b;
    Vec pos;
    Vec top;
    Vec m;
    float s;
    s32 i;

    BoardPlayerPosGet(player, &ppos);
    BoardPlayerRotGet(player, &rot);
    if (OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        mot = Orb6PlayerMotionCreate(player, 0x8E0021, 0x15);
        BoardRollDispSet(0);
        BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        for (i = 0; i < 30; i++) {
            s = sin(M_PI * (90.0f * (i / 30.0f)) / 180.0);
            BoardSpacePosGet(0, cur, &b);
            pos = b;
            pos.y = b.y + s * (b.y + 400.0f - b.y);
            BoardPlayerPosSetV(player, &pos);
            HuPrcVSleep();
        }
        for (i = 0; i < 9; i++) {
            BoardSpacePosGet(0, cur, &pos);
            pos.y += 400.0f;
            BoardPlayerPosSetV(player, &pos);
            HuPrcVSleep();
        }
        for (i = 0; i < 12; i++) {
            s = sin(M_PI * (90.0f * (i / 12.0f)) / 180.0);
            BoardSpacePosGet(0, cur, &b);
            pos = b;
            pos.y = (b.y + 400.0f) + s * (b.y - (b.y + 400.0f));
            BoardPlayerPosSetV(player, &pos);
            if (i == 6) {
                BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 5), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            }
            HuPrcVSleep();
        }
        for (i = 0; i < 600 && (!BoardPlayerMotionEndCheck(player)
            || BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) != -1); i++) {
            HuPrcVSleep();
        }
        BoardRollDispSet(1);
        BoardPlayerMotionKill(player, mot);
        return;
    }
    mark = Orb6ObjCreate(0xC0044, FALSE);
    m = ppos;
    m.y += 100.0f;
    BoardModelPosSetV(mark, &m);
    BoardModelVisibilitySet(mark, 0);
    BoardCameraTargetModelSet(mark); /* mbCameraFocusObjSet */
    mot = Orb6PlayerMotionCreate(player, 0x930022, 0x22);
    top = ppos;
    top.y += 1000.0f;
    BoardRollDispSet(0);
    BoardPlayerMotionShiftSet(player, mot, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    omVibrate(player, 20, 4, 4);
    for (i = 0; i < 30; i++) { /* drawn in */
        s = sin(M_PI * (90.0f * (i / 30.0f)) / 180.0);
        BoardSpacePosGet(0, cur, &b);
        a = b;
        a.y += 200.0f;
        pos.x = b.x + s * (a.x - b.x);
        pos.y = b.y + s * (a.y - b.y);
        pos.z = b.z + s * (a.z - b.z);
        rot.y += 10.0f * s;
        if (rot.y > 360.0f) {
            rot.y -= 360.0f;
        }
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    omVibrate(player, 90, 7, 3);
    for (i = 0; i < 30; i++) { /* spun */
        BoardSpacePosGet(0, cur, &a);
        a.y += 200.0f;
        pos = a;
        pos.y += 0.2 * (100.0 * sin(M_PI * (360.0f * (i / 30.0f)) / 180.0));
        rot.y += 10.0f;
        if (rot.y > 360.0f) {
            rot.y -= 360.0f;
        }
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    for (i = 0; i < 45; i++) { /* flung */
        s = sin(M_PI * (90.0f * (i / 45.0f)) / 180.0);
        BoardSpacePosGet(0, cur, &a);
        a.y += 200.0f;
        pos.x = a.x + s * (top.x - a.x);
        pos.y = a.y + s * (top.y - a.y);
        pos.z = a.z + s * (top.z - a.z);
        rot.y += 10.0f + 10.0f * s;
        if (rot.y > 360.0f) {
            rot.y -= 360.0f;
        }
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0); /* mbPlayerDispSet(player, 0) */
    Orb6DissolveOut();
    dest = Orb6TumujikunMasuGet(player, cur);
    BoardSpacePosGet(0, dest, &b);
    m = b;
    m.y += 100.0f;
    BoardModelPosSetV(mark, &m);
    BoardCameraMoveSet(0); /* mbCameraMoveOnSet(0), mbCameraMoveWait, mbCameraMoveOnSet(1) */
    BoardCameraMotionWait();
    BoardCameraMoveSet(1);
    BoardPlayerPosSetV(player, &b); /* mbev_PlayerColMasuSet(player, dest, 1) */
    Orb6DissolveIn(30);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    for (i = 0; i < 60; i++) { /* down onto the new space */
        s = sin(M_PI * (90.0f * (i / 60.0f)) / 180.0);
        BoardSpacePosGet(0, dest, &b);
        a = b;
        a.y += 2000.0f;
        pos.x = a.x + s * (b.x - a.x);
        pos.y = a.y + s * (b.y - a.y);
        pos.z = a.z + s * (b.z - a.z);
        rot.y += 30.0f;
        if (rot.y > 360.0f) {
            rot.y -= 360.0f;
        }
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSetV(player, &rot);
        HuPrcVSleep();
    }
    GWPlayer[player].space_curr = dest;
    GWPlayer[player].space_next = dest;
    orb6TrapMoved = dest;
    BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(60);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (GWPlayer[player].roll > 1) {
        BoardRollDispSet(1);
    }
    BoardCameraTargetPlayerSet(player); /* mbCameraFocusPlayerSet */
    BoardModelKill(mark);
    BoardPlayerMotionKill(player, mot);
}

/* ---- Bob-omb (captrap.s mbev_CapBomhei, mbev_CapBomheiTrap, mbev_CapBomheiMove) ---------------------------
 * As the step onto it starts the bomb (capsule.bin 0x3A, looping, layer 3) waits hidden with its lit fuse
 * (0x3C, looping, layer 5, on the bomb's itemhook_c) until the walker has arrived and turned to the front
 * (15 frames). Not Metal: the walker looks up (move 0x46); the bomb drops onto the walker's hand from 900
 * over (40 frames, 50 to the front), is held (scream, sound 0x3A1) until the move ends, then blows up on
 * the space (0x3B, 1.2 times, from frame 5, sound 0x430): rumble 20/20, the dice number goes, the roll is
 * halved (rounded up), and the next step is a 300-high spinning jump (1.75 steps, move 15, two turns either
 * way, the camera on a mark 100 over the walker); on the last space a hop in place (move 15, 36 frames, 300
 * high, two turns). Metal: the walker braces (0x19, 40 frames, then 0x0B 30 frames) and jumps 500 up and back
 * (26 + 30 frames, turning to a random side, moves 0x38 and 0x08 backwards); the bomb drops to 230 over the
 * walker after 26 frames, bounces off (ring hit, glows) 100 away in 22 frames turning once, bounces again 300
 * away in 20 turning twice, and blows up there. The roll is kept. */
static s32 orb6BomheiMode[4];
static float orb6BomheiRotY[4];

static void Orb6Bomhei(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    ORB7EFF *glow;
    ORB7EFF *ring;
    s16 bomb;
    s16 fuse;
    s16 blast;
    s16 playerMdl;
    char *hook;
    Vec space;
    Vec pos;
    Vec ppos;
    Vec p;
    Vec rot;
    Vec sc;
    float t;
    s32 i;
    static GXColor ringColor = { 0xFF, 0xFF, 0x7F, 0xFF }; /* capsuleRingColor */

    orb6BomheiMode[player] = 0;
    orb6BomheiRotY[player] = 180.0f * (-0.5f + Orb6Rand());
    glow = Orb7GlowEffCreate2(); /* mbev_CapEffGlowCreate */
    HuPrcVSleep();
    ring = Orb7RingHitEffCreate(); /* mbev_CapEffRingHitCreate */
    HuPrcVSleep();
    bomb = Orb6ObjCreate(0xC003A, FALSE);
    BoardModelLayerSet(bomb, 3);
    BoardModelAttrSet(bomb, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(bomb, 0);
    HuPrcVSleep();
    fuse = Orb6ObjCreate(0xC003C, FALSE);
    BoardModelAttrSet(fuse, HU3D_MOTATTR_LOOP);
    BoardModelLayerSet(fuse, 5);
    BoardModelHookSet(bomb, "itemhook_c", fuse);
    HuPrcVSleep();
    while (orb6BomheiMode[player] < 1) {
        HuPrcVSleep();
    }
    BoardSpacePosGet(0, ev->space, &space);
    space.y += 50.0f; /* where it blows up (not Metal) */
    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        BoardModelVisibilitySet(bomb, 1);
        BoardModelVisibilitySet(fuse, 1);
        for (i = 0; i < 40; i++) {
            t = i / 40.0f;
            BoardPlayerPosGet(player, &ppos);
            pos.x = ppos.x;
            pos.y = 100.0f + ppos.y + 8.0 * (100.0 * cos(M_PI * (90.0f * t) / 180.0));
            pos.z = 50.0f + ppos.z;
            BoardModelPosSetV(bomb, &pos);
            HuPrcVSleep();
        }
        BoardModelPosSet(bomb, 0.0f, 0.0f, 0.0f);
        playerMdl = BoardPlayerModelGet(player);
        hook = Orb6PlayerHandHookGet(player); /* CharModelItemHookGet(char, 4, 0) = the right hand */
        if (hook != NULL) {
            BoardModelHookSet(playerMdl, hook, bomb);
        }
        CharFXPlay(GWPlayer[player].character, 0x128); /* MP6 CharFXPlay 0x245, MP4's scream */
        HuAudMp6FXPlay(0x3A1);
        orb6BomheiMode[player] = 2;
        while (orb6BomheiMode[player] < 3) {
            HuPrcVSleep();
        }
        if (hook != NULL) {
            BoardModelHookObjReset(playerMdl, hook); /* mbObjHookReset(player model) */
        }
        BoardModelHookReset(bomb);
        BoardModelVisibilitySet(bomb, 0);
        BoardModelVisibilitySet(fuse, 0);
        p = space;
    }
    else {
        HuPrcSleep(26);
        BoardModelVisibilitySet(bomb, 1);
        BoardModelVisibilitySet(fuse, 1);
        for (i = 1; i <= 40; i++) {
            t = i / 40.0f;
            BoardPlayerPosGet(player, &ppos);
            pos.x = ppos.x;
            pos.y = 230.0f + ppos.y + 8.0 * (100.0 * cos(M_PI * (90.0f * t) / 180.0));
            pos.z = ppos.z;
            BoardModelPosSetV(bomb, &pos);
            HuPrcVSleep();
        }
        BoardModelPosGet(bomb, &p);
        pos = p;
        pos.y += 10.0f;
        rot.x = 90.0f;
        rot.y = rot.z = 0.0f;
        sc.x = 0.5f;
        sc.y = 3.0f;
        sc.z = 100.0f * (1.0f + 0.25f * Orb6Rand());
        Orb7RingEffAdd(ring, &pos, &rot, &sc, 1, 12, 2, &ringColor); /* mbev_CapEffRingHitAdd */
        pos = p;
        pos.y += 20.0f;
        rot.x = rot.y = rot.z = 0.0f;
        Orb7CoinGlowEffAdd(glow, &pos, &rot);
        Orb7CoinGlowEffAdd(glow, &pos, &rot);
        for (i = 1; i <= 22; i++) { /* bounced off */
            t = i / 22.0f;
            pos.x = p.x + t * (100.0 * sin(M_PI * orb6BomheiRotY[player] / 180.0));
            pos.y = p.y + 1.5 * (100.0 * sin(M_PI * (90.0f * t) / 180.0)) + 100.0 * sin(M_PI * (180.0f * t) / 180.0);
            pos.z = p.z + t * (100.0 * cos(M_PI * orb6BomheiRotY[player] / 180.0));
            BoardModelPosSetV(bomb, &pos);
            BoardModelRotSet(bomb, 0.0f, 360.0f * t, 0.0f);
            HuPrcVSleep();
        }
        BoardModelPosGet(bomb, &p);
        pos.x = p.x + 0.5 * (100.0 * sin(M_PI * (180.0f + orb6BomheiRotY[player]) / 180.0));
        pos.y = 100.0f + p.y;
        pos.z = p.z + 0.5 * (100.0 * cos(M_PI * (180.0f + orb6BomheiRotY[player]) / 180.0));
        rot.x = 0.0f;
        rot.y = orb6BomheiRotY[player];
        rot.z = 0.0f;
        sc.x = 0.5f;
        sc.y = 3.0f;
        sc.z = 100.0f * (1.0f + 0.25f * Orb6Rand());
        Orb7RingEffAdd(ring, &pos, &rot, &sc, 1, 12, 2, &ringColor);
        rot.x = 90.0f;
        rot.y = 0.0f;
        rot.z = orb6BomheiRotY[player];
        Orb7CoinGlowEffAdd(glow, &pos, &rot);
        Orb7CoinGlowEffAdd(glow, &pos, &rot);
        for (i = 1; i <= 20; i++) { /* and again */
            t = i / 20.0f;
            pos.x = p.x + t * (3.0 * (100.0 * sin(M_PI * orb6BomheiRotY[player] / 180.0)));
            pos.y = p.y + 100.0 * sin(M_PI * (90.0f * t) / 180.0) + 1.5 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
            pos.z = p.z + t * (3.0 * (100.0 * cos(M_PI * orb6BomheiRotY[player] / 180.0)));
            BoardModelPosSetV(bomb, &pos);
            BoardModelRotSet(bomb, 0.0f, 720.0f * t, 0.0f);
            HuPrcVSleep();
        }
        BoardModelPosGet(bomb, &p);
        BoardModelVisibilitySet(bomb, 0);
        BoardModelVisibilitySet(fuse, 0);
    }
    blast = Orb6ObjCreate(0xC003B, FALSE);
    BoardModelLayerSet(blast, 3);
    BoardModelScaleSet(blast, 1.2f, 1.2f, 1.2f);
    BoardModelMotionTimeSet(blast, 5.0f);
    BoardModelMotionSpeedSet(blast, 1.0f);
    BoardModelPosSetV(blast, &p);
    HuAudMp6FXPlay(0x430);
    HuPrcSleep(60);
    /* ev_CapKill */
    BoardModelKill(blast);
    BoardModelKill(fuse);
    BoardModelKill(bomb);
    for (i = 0; i < 300 && (Orb7RingEffDispGet(ring) != 0 || Orb7GlowEffDispGet(glow) != 0); i++) {
        HuPrcVSleep();
    }
    Orb7RingEffKill(ring);
    Orb7GlowEffKill(glow);
}

/* mbev_CapBomheiMove: the next step is a 300-high spinning jump */
static BOOL Orb6BomheiMove(ORB6HOOKWORK *w)
{
    s32 player = w->player;
    Vec d;
    Vec pos;
    Vec mark;
    float t;

    if (w->len == 0) {
        w->len = 1.75f * ORB6_WALK_STEP;
        VECSubtract(&w->end, &w->start, &d);
        w->rot.x = 0.0f;
        w->rot.y = 180.0 * (atan2(d.x, d.z) / M_PI);
        w->rot.z = (BoardRandMod(0x8000) & 1) ? 1.0f : -1.0f; /* the way it spins */
        w->mdl = Orb6ObjCreate(0xC0044, FALSE);
        mark = w->start;
        mark.y += 100.0f;
        BoardModelPosSetV(w->mdl, &mark);
        BoardModelVisibilitySet(w->mdl, 0);
        BoardCameraTargetModelSet(w->mdl); /* mbCameraFocusObjSet */
        BoardPlayerMotionStart(player, Orb6StdMotion(player, 15), HU3D_MOTATTR_LOOP);
        w->t = 1;
    }
    if (w->t < w->len) {
        t = (float)w->t / w->len;
        pos.x = w->start.x + t * (w->end.x - w->start.x);
        pos.y = w->start.y + t * (w->end.y - w->start.y) + 300.0 * sin(M_PI * (180.0f * t) / 180.0);
        pos.z = w->start.z + t * (w->end.z - w->start.z);
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerRotSet(player, 0.0f, w->rot.y + 720.0f * t * w->rot.z, 0.0f);
        orb6StepNum[player] = w->len - w->t;
        mark.x = pos.x;
        mark.y = w->start.y + t * (w->end.y - w->start.y) + 100.0f;
        mark.z = pos.z;
        BoardModelPosSetV(w->mdl, &mark);
        w->t++;
        return FALSE;
    }
    BoardPlayerPosSetV(player, &w->end); /* the turn stays where the last frame left it */
    orb6StepNum[player] = 0;
    if (GWPlayer[player].roll > 1 || _CheckFlag(FLAG_ID_MAKE(2, 1))) {
        BoardRollDispSet(1);
    }
    if (BoardSpaceTypeGet(0, w->to) == 0) { /* !mbMasuDispCheck: a space that is not shown */
        BoardRollDispSet(1);
    }
    BoardCameraTargetPlayerSet(player); /* mbCameraFocusPlayerSet */
    BoardModelKill(w->mdl);
    return TRUE;
}

/* mbev_CapBomheiTrap */
static void Orb6BomheiTrap(ORB6EVWORK *ev)
{
    s32 player = ev->lander;
    s32 space = GWPlayer[player].space_curr;
    s32 mot[4];
    s32 roll;
    Vec base;
    Vec top;
    Vec pos;
    Vec rot;
    float t;
    s32 i;

    Orb6PlayerRotateStart(player, 0.0f, 15); /* mbev_CapPlayerRotate(player, 0) */
    HuPrcSleep(15);
    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        mot[0] = Orb6PlayerMotionCreate(player, 0x930046, -1);
        mot[1] = Orb6PlayerMotionCreate(player, 0x930047, -1);
        BoardPlayerMotionShiftSet(player, mot[0], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        orb6BomheiMode[player] = 1;
        while (orb6BomheiMode[player] < 2) {
            HuPrcVSleep();
        }
        while (!BoardPlayerMotionEndCheck(player)) {
            HuPrcVSleep();
        }
        orb6BomheiMode[player] = 3;
        omVibrate(player, 20, 20, 0);
        BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
        mot[2] = mot[3] = -1;
    }
    else {
        mot[0] = Orb6PlayerMotionCreate(player, 0x930019, 0x19);
        HuPrcVSleep();
        mot[1] = Orb6PlayerMotionCreate(player, 0x93000B, 0x0B);
        HuPrcVSleep();
        HuPrcVSleep(); /* MP6 also loads 0x8E0025 here and never plays it */
        mot[2] = Orb6PlayerMotionCreate(player, 0x930038, -1);
        HuPrcVSleep();
        mot[3] = Orb6PlayerMotionCreate(player, 0x930008, 0x08);
        HuPrcVSleep();
        BoardRollDispSet(0);
        BoardPlayerMotionShiftSet(player, mot[0], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        orb6BomheiMode[player] = 1;
        HuPrcSleep(40);
        BoardPlayerMotionShiftSet(player, mot[1], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        HuPrcSleep(30);
        BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 4), 0.0f, 4.0f, HU3D_MOTATTR_NONE);
        BoardSpacePosGet(0, space, &base);
        top = base;
        top.y += 500.0f;
        for (i = 1; i <= 26; i++) { /* up */
            t = i / 26.0f;
            Orb7VecChase(&base, &top, &pos, t);
            pos.y += 100.0 * sin(M_PI * (180.0f * t) / 180.0);
            BoardPlayerPosSetV(player, &pos);
            BoardPlayerRotSet(player, 0.0f, orb6BomheiRotY[player] * sin(M_PI * (90.0f * t) / 180.0), 0.0f);
            if (i == 10) {
                BoardPlayerMotionShiftSet(player, mot[2], 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            }
            HuPrcVSleep();
        }
        BoardPlayerMotionShiftSet(player, mot[3], 999.0f, 8.0f, HU3D_MOTATTR_REV);
        for (i = 1; i <= 30; i++) { /* and back down */
            t = i / 30.0f;
            BoardSpacePosGet(0, space, &base);
            Orb7VecChase(&top, &base, &pos, t);
            pos.y += 100.0 * sin(M_PI * (180.0f * t) / 180.0);
            BoardPlayerPosSetV(player, &pos);
            BoardPlayerRotSet(player, 0.0f, orb6BomheiRotY[player] * cos(M_PI * (90.0f * t) / 180.0), 0.0f);
            if (i == 21) {
                BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 5), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            }
            HuPrcVSleep();
        }
        BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        if (GWPlayer[player].roll > 1 || _CheckFlag(FLAG_ID_MAKE(2, 1))) {
            BoardRollDispSet(1);
        }
    }
    if (!OrbTurnFlagCheck(player, ORB_TURN_METAL)) {
        Orb6MoveHookSet(player, Orb6BomheiMove);
        roll = GWPlayer[player].roll;
        roll = (roll & 1) + roll / 2; /* halved, rounded up */
        if (roll < 1) {
            roll = 1; /* MP6 keeps 0 without flag 0x20001; MP4's walk needs 1 to stop on this space */
        }
        GWPlayer[player].roll = roll;
        if (roll <= 1 && !_CheckFlag(FLAG_ID_MAKE(2, 1))) {
            /* the last space: a hop in place */
            Orb6MoveHookSet(player, NULL); /* PlayerMove ends here and clears it */
            BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 15), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            BoardRollDispSet(0);
            BoardPlayerRotGet(player, &rot);
            for (i = 1; i <= 36; i++) {
                t = i / 36.0f;
                BoardSpacePosGet(0, GWPlayer[player].space_curr, &pos);
                pos.y += 3.0 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
                BoardPlayerPosSetV(player, &pos);
                BoardPlayerRotSet(player, 0.0f, rot.y + 720.0f * t, 0.0f);
                HuPrcVSleep();
            }
            BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        }
        else {
            /* the hook's first frame (mbPlayerMotionSet 15): off the trap's own move before it is freed */
            BoardPlayerMotionStart(player, Orb6StdMotion(player, 15), HU3D_MOTATTR_LOOP);
        }
    }
    /* ev_CapWorkClose */
    for (i = 0; i < 4; i++) {
        if (mot[i] >= 0) {
            BoardPlayerMotionKill(player, mot[i]);
        }
    }
}

/* ---- Koopa Troopa (capthrow.s mbev_CapPatapata; ev_CapsuleData: no trap, flag 0) ---------------------------
 * As the step onto it starts the space bursts open; on arrival the scene runs like a Space Orb's (camera on
 * the walker, statuses shown, turned to the front). The camera goes to the walker's space (30 frames). A
 * Paratroopa (capsulechar2.bin 0x0B, moves 0x0C-0x0E, flapping, sound 0x421) flies down onto the walker and
 * one onto the orb's owner (only the walker's when Metal or both are on one space) from 750 to 150 over them
 * (90 frames); "Ten-hut! Paratroopa here! I'll swap your place with <owner> on the double!". Same space: "Wait...
 * that's a negative! You're already on the same space as <owner>. Abort mission!". Else they dip and pick them
 * up by the feet (itemhook_C, 30 frames, rumble 20/7/3, the hanging move 0x3F). Metal: lifted 200 (90 frames),
 * bobbing (60), dropped back (30, heavy dust), "Arggh... I'm sorry to report the load is too heavy! Mission
 * aborted!", and it flies off. Else both are flown 600 up (90 frames), dissolve, the camera goes to the owner's
 * space, dissolve in, each is flown down onto the other's space at the other's spot (90 + 18 frames) and
 * stays there; "Best of luck out there!" and they fly off (90). The walk goes on from the new space. */
static const float orb6PataOfsY[14] = { -140, -160, -140, -150, -140, -140, -160, -140, -140, -150, -140, -150, -150,
    -150 }; /* patapataPlayerOfs (y; x, z are 0) by MP6 character */
static const float orb6CharSize[14][2] = { { 100, 175 }, { 100, 200 }, { 110, 220 }, { 100, 175 }, { 175, 175 },
    { 110, 220 }, { 200, 260 }, { 100, 150 }, { 175, 175 }, { 150, 125 }, { 100, 150 }, { 150, 125 },
    { 150, 125 }, { 150, 125 } }; /* capevent.s charSize$7500 (half width, height) */

/* the player's MP6 character number (GwPlayer +0 >> 1 & 0xF), -1 when MP6 has none (DK, Birdo, Dry Bones,
   Bowser, Lancelot, Pangoro, Shadow: they take MP6's middle values) */
static s32 Orb6Mp6CharGet(s32 player)
{
    static const s8 heroes[8] = { 0, 1, 2, 3, 4, -1, 5, 6 }; /* Mario Luigi Peach Yoshi Wario DK Daisy Waluigi */
    s32 c = GWPlayer[player].character;
    s32 g;

    if (c < 0 || c >= 8) {
        return -1;
    }
    g = CharGuestGet(c);
    switch (g) {
        case CHAR_GUEST_NONE:
            return heroes[c];
        case CHAR_GUEST_TOAD:
            return 7;
        case CHAR_GUEST_BOO:
            return 8;
        case CHAR_GUEST_KOOPAKID:
            return 9;
        case CHAR_GUEST_TOADETTE:
            return 10;
        default:
            return -1;
    }
}

/* mbev_CapCullCheck(player, space): is any of five points round the player (or the space when > 0) on screen */
static BOOL Orb6CullCheck(s32 player, s32 space)
{
    static const Vec edge[5] = { { 0, 0, 0 }, { -1, 2, 0 }, { 1, 2, 0 }, { -1, -1, 0 }, { 1, -1, 0 } };
    s32 c = Orb6Mp6CharGet(player);
    float w = (c >= 0) ? orb6CharSize[c][0] : 150.0f;
    float h = (c >= 0) ? orb6CharSize[c][1] : 175.0f;
    Vec base;
    Vec p;
    Vec s;
    s32 i;

    if (space > 0) {
        BoardSpacePosGet(0, space, &base);
    }
    else {
        BoardPlayerPosGet(player, &base);
    }
    for (i = 0; i < 5; i++) {
        p.x = base.x + edge[i].x * w;
        p.y = base.y + edge[i].y * h;
        p.z = base.z + edge[i].z * w;
        Hu3D3Dto2D(&p, 1, &s); /* mbPos3DtoNorm: -1..1 across the screen */
        if (fabs((s.x - 288.0f) / 288.0f) <= 1.0f && fabs((s.y - 240.0f) / 240.0f) <= 1.0f) {
            return TRUE;
        }
    }
    return FALSE;
}

/* where a carried player hangs: the Paratroopa's itemhook_C plus patapataPlayerOfs */
static void Orb6PataHangPos(s16 mdl, s32 player, Vec *out)
{
    s32 c = Orb6Mp6CharGet(player);

    Orb6HookPosGet(mdl, "itemhook_C", out); /* Hu3DMotionCalc + Hu3DModelObjMtxGet */
    out->y += (c >= 0) ? orb6PataOfsY[c] : -150.0f;
}

static void Orb6Patapata(ORB6EVWORK *ev)
{
    s32 pl[2];
    s32 sp[2];
    s32 dest[2];
    s16 mdl[2];
    s32 mot[2];
    s32 se[2];
    Vec ofs[2];
    Vec mpos[2];
    Vec ppos[2];
    Vec p;
    Vec q;
    Vec lpos;
    Vec cam;
    ORB7EFF *explode;
    float t;
    float f;
    s32 count;
    s32 i;
    s32 j;

    memset(mpos, 0, sizeof(mpos));
    BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
    pl[0] = ev->lander;
    pl[1] = ev->owner;
    sp[0] = GWPlayer[pl[0]].space_curr;
    sp[1] = GWPlayer[pl[1]].space_curr;
    /* MP6 first waits for the owner to stand still and sets it on its spot of the space (mbev_PlayerColMasu);
       MP4 keeps its own spots on a space */
    BoardCameraMotionWait(); /* mbev_CapWait */
    dest[0] = sp[1];
    dest[1] = sp[0];
    for (i = 0; i < 2; i++) {
        BoardPlayerPosGet(pl[i], &ppos[i]);
        BoardSpacePosGet(0, sp[i], &p);
        VECSubtract(&ppos[i], &p, &ofs[i]);
        ofs[i].y = 0.0f;
    }
    cam.x = cam.z = 0.0f;
    cam.y = 100.0f;
    Orb6CameraMasuSet(sp[0], &cam, 30);
    for (i = 0; i < 2; i++) {
        mdl[i] = Orb6ObjCreate(0xF000B, FALSE);
        BoardModelVisibilitySet(mdl[i], 0);
        HuPrcSleep(5);
        for (j = 0; j < 3; j++) {
            BoardModelMotionCreate(mdl[i], Orb6DataNum(0xF000C + j));
            HuPrcVSleep();
        }
        BoardModelLayerSet(mdl[i], 3);
        BoardModelMotionStart(mdl[i], 1, HU3D_MOTATTR_LOOP);
        BoardModelMotionTimeSet(mdl[i], BoardModelMotionMaxTimeGet(mdl[i]) * Orb6Rand());
        BoardModelVisibilitySet(mdl[i], 0);
    }
    for (i = 0; i < 2; i++) {
        mot[i] = Orb6HangMotionCreate(pl[i]);
        se[i] = -1;
    }
    count = (OrbTurnFlagCheck(pl[0], ORB_TURN_METAL) || sp[0] == sp[1]) ? 1 : 2;
    for (i = 0; i < count; i++) {
        se[i] = HuAudMp6FXPlay(0x421);
        BoardModelVisibilitySet(mdl[i], 1);
    }
    if (!Orb6CullCheck(pl[1], sp[1])) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[1]), 0); /* mbPlayerDispSet(owner, 0) */
        BoardModelVisibilitySet(mdl[1], 0);
    }
    for (j = 0; j < 90; j++) { /* down onto them */
        t = j / 90.0f;
        for (i = 0; i < count; i++) {
            BoardPlayerPosGet(pl[i], &ppos[i]);
            mpos[i] = ppos[i];
            mpos[i].y += 150.0 + 6.0 * (100.0 * cos(M_PI * (90.0f * t) / 180.0));
            mpos[i].z -= 100.0f;
            BoardModelPosSetV(mdl[i], &mpos[i]);
        }
        HuPrcVSleep();
    }
    Orb6SayIns("Ten-hut! Paratroopa here!\nI'll swap your place with\n\x1F\x01 on the double!", /* 0x360006 */
               (u32)GWPlayer[pl[1]].character, (u32)-1, -1);
    if (GWPlayer[pl[0]].space_curr == GWPlayer[pl[1]].space_curr) {
        Orb6SayIns("Wait...that's a negative! You're\nalready on the same space as\n\x1F\x01. Abort mission!", /* 0x360008 */
                   (u32)GWPlayer[pl[1]].character, (u32)-1, -1);
        goto fly_off;
    }
    for (i = 0; i < count; i++) {
        BoardModelMotionShiftSet(mdl[i], 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        BoardModelPosGet(mdl[i], &mpos[i]);
        BoardPlayerPosGet(pl[i], &ppos[i]);
    }
    omVibrate(pl[0], 20, 7, 3);
    omVibrate(pl[1], 20, 7, 3);
    for (j = 0; j < 30; j++) { /* picked up */
        t = j / 30.0f;
        for (i = 0; i < count; i++) {
            p = mpos[i];
            p.y += -100.0 * sin(M_PI * (90.0f * t) / 180.0);
            BoardModelPosSetV(mdl[i], &p);
            Orb6PataHangPos(mdl[i], pl[i], &q);
            f = (t < 0.5f) ? 0.0f : 2.0f * (t - 0.5f);
            if (j == 15) {
                BoardPlayerMotionShiftSet(pl[i], mot[i], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            Orb7VecChase(&ppos[i], &q, &p, f);
            BoardPlayerPosSetV(pl[i], &p);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < count; i++) {
        BoardModelPosGet(mdl[i], &mpos[i]);
    }
    if (OrbTurnFlagCheck(pl[0], ORB_TURN_METAL)) {
        explode = Orb7ExplodeEffCreate();
        for (j = 0; j < 90; j++) { /* it tries */
            t = j / 90.0f;
            p = mpos[0];
            p.y += 2.0 * (100.0 * sin(M_PI * (90.0f * (t * t)) / 180.0));
            BoardModelPosSetV(mdl[0], &p);
            Orb6PataHangPos(mdl[0], pl[0], &q);
            BoardPlayerPosSetV(pl[0], &q);
            HuPrcVSleep();
        }
        for (j = 0; j < 60; j++) {
            t = j / 60.0f;
            p = mpos[0];
            p.y += 200.0 + 0.1 * (100.0 * sin(M_PI * (720.0f * t) / 180.0));
            BoardModelPosSetV(mdl[0], &p);
            Orb6PataHangPos(mdl[0], pl[0], &q);
            BoardPlayerPosSetV(pl[0], &q);
            HuPrcVSleep();
        }
        BoardModelPosGet(mdl[0], &mpos[0]);
        BoardPlayerPosGet(pl[0], &lpos);
        BoardModelMotionShiftSet(mdl[0], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        BoardPlayerMotionShiftSet(pl[0], Orb6StdMotion(pl[0], 4), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        for (j = 1; j <= 30; j++) { /* and drops it */
            f = cos(M_PI * (90.0f * (j / 30.0f)) / 180.0);
            BoardSpacePosGet(0, sp[0], &p);
            Orb7VecChase(&p, &lpos, &q, f);
            BoardPlayerPosSetV(pl[0], &q);
            /* MP6 checks the player index (0) against 10 here for move 5, so that move never plays */
            HuPrcVSleep();
        }
        BoardSpacePosGet(0, sp[0], &p);
        Orb7DustHeavyAdd(explode, &p);
        BoardPlayerMotionShiftSet(pl[0], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        Orb6SayIns("Arggh... I'm sorry to report\nthe load is too heavy! Mission\naborted! ", /* 0x360009 */
                   (u32)-1, (u32)-1, -1);
        for (j = 0; j < 60; j++) {
            t = j / 60.0f;
            p = mpos[0];
            p.y += 3.0 * (100.0 * sin(M_PI * (90.0f * (t * t)) / 180.0));
            BoardModelPosSetV(mdl[0], &p);
            HuPrcVSleep();
        }
        BoardModelVisibilitySet(mdl[0], 0);
        Orb7ExplodeEffKill(explode);
        goto end;
    }
    for (j = 0; j < 90; j++) { /* up and away */
        t = j / 90.0f;
        for (i = 0; i < count; i++) {
            p = mpos[i];
            p.y += 6.0 * (100.0 * sin(M_PI * (90.0f * (t * t)) / 180.0));
            BoardModelPosSetV(mdl[i], &p);
            Orb6PataHangPos(mdl[i], pl[i], &q);
            BoardPlayerPosSetV(pl[i], &q);
        }
        HuPrcVSleep();
    }
    Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
    for (i = 0; i < 2; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[i]), 0);
        BoardModelVisibilitySet(mdl[i], 0);
    }
    Orb6CameraMasuSet(dest[0], &cam, -1);
    BoardCameraMotionWait(); /* mbCameraMoveWait */
    Orb6DissolveIn(30);
    for (i = 0; i < 2; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[i]), 1);
        BoardModelVisibilitySet(mdl[i], 1);
    }
    if (!Orb6CullCheck(pl[1], dest[1])) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[1]), 0);
        BoardModelVisibilitySet(mdl[1], 0);
    }
    for (j = 0; j < 90; j++) { /* down onto the other's space */
        t = j / 90.0f;
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, dest[i], &mpos[i]);
            VECAdd(&mpos[i], &ofs[i ^ 1], &mpos[i]);
            mpos[i].y += 150.0f;
            mpos[i].z -= 100.0f;
            p = mpos[i];
            p.y += 6.0 * (100.0 * cos(M_PI * (90.0f * t) / 180.0));
            BoardModelPosSetV(mdl[i], &p);
            Orb6PataHangPos(mdl[i], pl[i], &q);
            BoardPlayerPosSetV(pl[i], &q);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        BoardModelMotionShiftSet(mdl[i], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        BoardPlayerMotionShiftSet(pl[i], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        BoardModelPosGet(mdl[i], &mpos[i]);
        BoardPlayerPosGet(pl[i], &ppos[i]);
    }
    for (j = 0; j < 18; j++) { /* let go */
        t = j / 18.0f;
        for (i = 0; i < 2; i++) {
            p = mpos[i];
            p.y += 0.5 * (-100.0 * sin(M_PI * (180.0f * t) / 180.0));
            BoardModelPosSetV(mdl[i], &p);
            BoardSpacePosGet(0, dest[i], &q);
            VECAdd(&q, &ofs[i ^ 1], &q);
            Orb7VecChase(&ppos[i], &q, &p, t);
            BoardPlayerPosSetV(pl[i], &p);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        BoardSpacePosGet(0, dest[i], &p);
        VECAdd(&p, &ofs[i ^ 1], &p);
        BoardPlayerPosSetV(pl[i], &p);
        GWPlayer[pl[i]].space_curr = dest[i]; /* GwPlayer +0xC */
        GWPlayer[pl[i]].space_next = dest[i]; /* +0x10 */
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[i]), 1);
    }
    orb6TrapMoved = dest[0];
fly_off:
    for (i = 0; i < 2; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[i]), 1);
    }
    Orb6SayIns("Best of luck out there!", (u32)-1, (u32)-1, -1); /* 0x360007 */
    for (j = 0; j < 90; j++) {
        t = j / 90.0f;
        for (i = 0; i < 2; i++) {
            p = mpos[i];
            p.y += 6.0 * (100.0 * sin(M_PI * (90.0f * t) / 180.0));
            BoardModelPosSetV(mdl[i], &p);
        }
        HuPrcVSleep();
    }
end:
    for (i = 0; i < 2; i++) {
        BoardModelVisibilitySet(BoardPlayerModelGet(pl[i]), 1);
    }
    for (i = 0; i < count; i++) {
        if (se[i] != -1) {
            HuAudFXStop(se[i]);
        }
    }
    if (GWPlayer[pl[0]].roll > 1) {
        BoardRollDispSet(1);
    }
    /* ev_CapWorkClose */
    Orb6CameraMasuEnd();
    for (i = 0; i < 2; i++) {
        BoardModelKill(mdl[i]);
        BoardPlayerMotionKill(pl[i], mot[i]);
    }
}


/* ---- the Orb Space (capselect.s mbCapMasuExec; capselect.s mbCapDelete) -------------------------------------------
 * The orb on the stand goes (orbuse.c OrbStandTake), the remaining-steps number goes off, the walker stops (std 1),
 * turns to the camera (15 frames) and the orb comes down into him (mbCapCapsuleGet). Room: it is his, happy move
 * with voice 0x243, "You got a <orb> Orb.". Full hands: "You got a <orb> Orb.", the camera back on him, "You can't
 * carry any more Orbs! Choose one you're willing to throw away." and the MP6 ring with the new orb (mbCapDelete):
 * "Are you sure you want to throw away a <orb> Orb? Yes / No" (No / B: the ring again; a CPU says Yes), sound
 * 0x3FD and a white dust burst, rumble 20/4/4; the new one picked: "You threw away a <new> Orb.", else that one
 * goes and the new one is added: "You threw away a <old> Orb, and picked up a <new> Orb." */
void Orb6CapMasuExec(s32 player, s32 orb, s32 comSlot)
{
    s32 slot;
    s32 old;
    s32 held;
    s32 i;

    BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb6PlayerRotateStart(player, 0.0f, 15);
    HuPrcSleep(15); /* mbPlayerRotateCheck */
    HuPrcVSleep();
    Orb6CapsuleGet(player, orb); /* mbCapCapsuleGet */
    held = OrbCount(player);
    if (held >= ORB_HOLD_MAX) { /* mbPlayerCapsuleMaxGet */
        Orb6SayIns("You got a \x1F\x01 Orb.", Orb6OrbNameIns(orb), (u32)-1, -1); /* 0x3A0000 */
        BoardCameraMoveSet(1); /* mbCameraPlayerViewSet(player, 0) */
        BoardCameraTargetPlayerSet(player);
        BoardCameraMotionWait();
        Orb6SayIns("You can't carry any more Orbs!\nChoose one you're willing to throw\naway.", (u32)-1, (u32)-1, -1); /* 0x3A0001 */
        slot = Orb6Remove(player, orb, comSlot); /* mbCapDelete(orb, 1) */
        if (slot < 0 || slot >= held) { /* the new one */
            Orb6SayIns("You threw away a \x1F\x01 Orb.", Orb6OrbNameIns(orb), (u32)-1, -1); /* 0x3A0004 */
        }
        else {
            old = OrbRemoveSlot(player, slot);
            OrbAdd(player, orb);
            /* mbPlayerWinLoseVoicePlay(player, 12, 0x243) + std move 12: MP4's happy move carries the voice */
            BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
            Orb6SayIns("You threw away a \x1F\x01 Orb,\nand picked up a \x1F\x02 Orb.", Orb6OrbNameIns(old), Orb6OrbNameIns(orb), -1); /* 0x3A0003 */
        }
    }
    else {
        OrbAdd(player, orb);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        Orb6SayIns("You got a \x1F\x01 Orb.", Orb6OrbNameIns(orb), (u32)-1, -1); /* 0x3A0000 */
        for (i = 0; i < 300; i++) {
            if (BoardPlayerMotionEndCheck(player) && BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) == -1) {
                break;
            }
            HuPrcVSleep();
        }
    }
    if (GWPlayer[player].roll > 1) {
        BoardRollDispSet(1); /* mbMoveNumDispSet(player, 1) */
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
}

/* ---- MP6 roulette (roulette.s mbRouletteCreate .. RoulettePauseHook) ----------------------------------------------
 * A sprite group in the middle of the screen (board.bin 0x75 frame, 0x77 three-way wheel, 0x78/0x76 needle) with the
 * faces of the other three players (board.bin 0x79 + MP6 character; MP4's own board.bin 0x3B + character outlined
 * heads for the characters MP6 doesn't have, the same art family). It opens in 30 frames (sin scale), the needle
 * spins up by 0.7 a frame to 18 (sound 0x3F5, its pitch following the speed); A (a CPU: at its aim, or after 180
 * frames; anybody after 3600) slows it by 0.92 a frame (a little push near a border), it stops (0x3F7), the face it
 * points at blinks for 90 frames, and it closes in 30. Angles are kept x16 in s16 like MP6. */
typedef struct orb6_roulette_work {
    u8 done; /* bit 7: kill next frame */
    u8 stop; /* bit 6: A pressed */
    u8 mode; /* 0 init, 1 open, 2 spin, 3 result, 4 close */
    u8 n; /* choices (3) */
    s8 player;
    s8 openT; /* +3 */
    u8 blink; /* +4 */
    u8 angNo; /* +5 */
    s16 limit; /* +6: frames until A is pressed for him */
    s16 ang16; /* +8 */
    s16 spd16; /* +0xA */
} ORB6ROULWORK;

static ORB6ROULWORK orb6Roul;
static OMOBJ *orb6RoulObj;
static s16 orb6RoulGrp = -1;
static s32 orb6RoulSe = -1;
static s8 orb6RoulChoice[4];
static s8 orb6RoulAngNo = -1;
static float orb6RoulDecel = 0.92f;
static float orb6RoulMaxSpeed;
static s16 orb6RoulCounter;
static s16 orb6RoulComDelay;
static s16 orb6RoulComValueF;
static s16 orb6RoulComValue;
static float orb6RoulOffset;

static s32 Orb6RoulAngleNoGet(ORB6ROULWORK *w)
{
    return (w->n == 3) ? (w->ang16 / 120) : (w->ang16 / 180);
}

static void Orb6RoulKill(void)
{
    if (orb6RoulGrp != -1) {
        HuSprGrpKill(orb6RoulGrp);
        orb6RoulGrp = -1;
    }
}

/* RouletteChoiceTblGet: 255 random swaps */
static void Orb6RoulShuffle(s32 n, s8 *tbl)
{
    s32 i;
    s32 a;
    s32 b;
    s8 t;

    for (i = 0; i < 255; i++) {
        a = (frand() & 0x7FFF) % n;
        b = (frand() & 0x7FFF) % n;
        if (a != b) {
            t = tbl[a];
            tbl[a] = tbl[b];
            tbl[b] = t;
        }
    }
}

/* RouletteComDelayGet: where a CPU aims (the slot of a random other player, 45 into it) */
static s16 Orb6RoulComDelayGet(s32 player, s32 n)
{
    s32 target;
    s32 i;
    float a;

    do {
        target = BoardRandMod(4); /* mbPlayerBestPathGet only in story mode (GwSystem bit 0x80) */
    } while (target == player);
    for (i = 0; i < n; i++) {
        if (orb6RoulChoice[i] == target) {
            a = (float)((360 / n) * i) + 45.0f - 180.0f;
            if (a < 0.0f) {
                a += 360.0f;
            }
            if (a >= 360.0f) {
                a -= 360.0f;
            }
            return (s16)a;
        }
    }
    return 0;
}

static u16 Orb6RoulPadGet(ORB6ROULWORK *w)
{
    s32 a;
    u16 btn;
    float ang;
    float spd;
    float stopAng;
    float d;

    if (orb6RoulCounter >= w->limit) {
        return PAD_BUTTON_A;
    }
    if (!GWPlayer[w->player].com) {
        return HuPadBtnDown[GWPlayer[w->player].port];
    }
    a = w->ang16 >> 4; /* RouletteComPadGet */
    btn = (a >= orb6RoulComDelay && a < orb6RoulComDelay + ((w->n == 3) ? 120 : 180)) ? PAD_BUTTON_A : 0;
    if (orb6RoulComValueF) { /* mbRouletteComValueSet: aim at one player, stops 46 frames' worth later */
        ang = 0.0625f * w->ang16;
        spd = 0.0625f * w->spd16;
        stopAng = (float)fmod(ang + 46.0f * spd, 360.0);
        if (stopAng > 180.0f) {
            stopAng -= 360.0f;
        }
        d = orb6RoulOffset - stopAng;
        if (d >= 360.0f) {
            d += 360.0f; /* sic */
        }
        btn = (d >= 0.0f && d < 120.0f - 2.0f * spd) ? PAD_BUTTON_A : 0;
    }
    return btn;
}

static void Orb6RoulInit(ORB6ROULWORK *w)
{
    static const s32 file[5] = { 0x75, 0x78, 0x77, 0x78, 0x76 };
    static const u8 prio[10] = { 0x3C, 0x50, 0x50, 0x50, 0x14, 0x1E, 0x46, 0x46, 0x46, 0x46 };
    static const s32 faceFile[14] = { 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x82, 0x82,
        0x82 }; /* charFileTbl */
    s16 spr;
    s32 n = 3;
    s32 i;
    s32 r;
    s32 c;
    s32 p;

    orb6RoulSe = -1;
    orb6RoulCounter = 0;
    if (w->n == 2) {
        n = 2;
    }
    orb6RoulGrp = HuSprGrpCreate(n + 9);
    Orb6RoulShuffle(w->n, orb6RoulChoice);
    if (GWPlayer[w->player].com) {
        orb6RoulComDelay = Orb6RoulComDelayGet(w->player, w->n);
        switch (GWPlayer[w->player].diff) {
            case 0:
                r = BoardRandMod(90);
                break;
            case 1:
                r = BoardRandMod(60);
                break;
            case 2:
                r = BoardRandMod(30);
                break;
            default:
                r = BoardRandMod(10);
                break;
        }
        r -= BoardRandMod(20);
        orb6RoulComDelay += r;
        if (orb6RoulComDelay > 360) {
            orb6RoulComDelay -= 360;
        }
        if (orb6RoulComDelay < 0) {
            orb6RoulComDelay += 360;
        }
    }
    else {
        orb6RoulComDelay = 0;
    }
    for (i = 0; i <= 4; i++) {
        spr = HuSprCreate(HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_MP6RT, file[i])), prio[i], 0);
        HuSprGrpMemberSet(orb6RoulGrp, i, spr);
        HuSprAttrSet(orb6RoulGrp, i, HUSPR_ATTR_LINEAR);
    }
    HuSprZRotSet(orb6RoulGrp, 4, 180.0f);
    for (i = 1; i < 4; i++) {
        HuSprAttrSet(orb6RoulGrp, i, HUSPR_ATTR_DISPOFF);
    }
    HuSprAttrReset(orb6RoulGrp, (w->n == 3) ? 2 : 1, HUSPR_ATTR_DISPOFF);
    for (i = 0; i < n; i++) {
        p = orb6RoulChoice[i];
        c = Orb6Mp6CharGet(p);
        if (c >= 0) {
            spr = HuSprCreate(HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_MP6RT, faceFile[c])), prio[5 + i], 0);
        }
        else { /* MP4's outlined head (110 x 110; guests read their own art through the board.bin redirect) */
            spr = HuSprCreate(HuSprAnimReadFile(DATA_MAKE_NUM(DATADIR_BOARD, 0x3B + GWPlayer[p].character)), prio[5 + i], 0);
        }
        HuSprGrpMemberSet(orb6RoulGrp, 5 + i, spr);
        HuSprAttrSet(orb6RoulGrp, 5 + i, HUSPR_ATTR_LINEAR);
        if (c < 0) {
            HuSprScaleSet(orb6RoulGrp, 5 + i, 84.0f / 110.0f, 84.0f / 110.0f);
        }
    }
    HuSprGrpPosSet(orb6RoulGrp, 288.0f, 240.0f);
    HuSprGrpScaleSet(orb6RoulGrp, 0.01f, 0.01f);
    for (i = 0; i < n; i++) {
        if (n == 3) {
            HuSprPosSet(orb6RoulGrp, 5 + i, (i == 0) ? 50.0f : (i == 1) ? 0.0f : -50.0f, (i == 1) ? 57.0f : -35.0f);
        }
        else {
            HuSprPosSet(orb6RoulGrp, 5 + i, (i == 0) ? 50.0f : -50.0f, 0.0f);
        }
    }
    for (i = 0; i < 3; i++) {
        if (orb6RoulChoice[i] == orb6RoulComValue) {
            break;
        }
    }
    orb6RoulOffset = 120.0f * i;
    if (orb6RoulOffset > 180.0f) {
        orb6RoulOffset -= 360.0f;
    }
    w->mode = 1;
}

static void Orb6RoulDispOn(ORB6ROULWORK *w)
{
    float s;

    if (w->openT < 90) {
        w->openT += 3;
    }
    else {
        w->openT = 90;
        w->mode = 2;
        orb6RoulSe = HuAudMp6FXPlay(0x3F5);
    }
    s = sind((float)w->openT);
    HuSprGrpScaleSet(orb6RoulGrp, s, s);
}

static void Orb6RoulDispOff(ORB6ROULWORK *w)
{
    float s;

    if (w->openT > 0) {
        w->openT -= 3;
    }
    else {
        w->openT = 0;
        w->done = 1;
        w->mode = 0xF;
        orb6RoulComValueF = 0;
    }
    s = sind((float)w->openT);
    HuSprGrpScaleSet(orb6RoulGrp, s, s);
}

static void Orb6RoulWait(ORB6ROULWORK *w)
{
    float ang = 0.0625f * w->ang16;
    float spd = 0.0625f * w->spd16;
    s16 a;
    s16 period;

    if (!w->stop) {
        if (spd < 18.0f) {
            spd += 0.7f;
            if (spd > orb6RoulMaxSpeed) {
                spd = orb6RoulMaxSpeed;
            }
        }
        else if (Orb6RoulPadGet(w) & PAD_BUTTON_A) {
            w->stop = 1;
        }
    }
    else {
        a = (s16)ang;
        period = (w->n == 3) ? 120 : 180;
        a = a % period;
        if (spd < 0.5f && (a < 2 || a >= period - 2)) {
            spd += 0.5f * spd; /* never stop right on a border */
        }
        spd *= orb6RoulDecel;
    }
    if (w->angNo != Orb6RoulAngleNoGet(w)) {
        w->angNo = Orb6RoulAngleNoGet(w);
    }
    if (orb6RoulSe >= 0) {
        HuAudFXPitchSet(orb6RoulSe, -(s16)(8191.0f - 8191.0f * (spd / orb6RoulMaxSpeed)));
    }
    if (spd > -1e-7f && spd < 1e-7f) {
        w->mode = 3;
        if (orb6RoulSe != -1) {
            HuAudFXStop(orb6RoulSe);
            orb6RoulSe = -1;
        }
        HuAudMp6FXPlay(0x3F7);
    }
    ang += spd;
    if (ang > 360.0f) {
        ang -= 360.0f;
    }
    HuSprZRotSet(orb6RoulGrp, 4, (float)fmod(180.0f + ang, 360.0));
    w->ang16 = (s16)(16.0f * ang);
    w->spd16 = (s16)(16.0f * spd);
}

static void Orb6RoulResultDisp(ORB6ROULWORK *w)
{
    if (w->blink == 0) {
        w->ang16 >>= 4;
        orb6RoulAngNo = Orb6RoulAngleNoGet(w);
    }
    if ((w->blink % 6) < 3) {
        HuSprAttrSet(orb6RoulGrp, 5 + orb6RoulAngNo, HUSPR_ATTR_DISPOFF);
    }
    else {
        HuSprAttrReset(orb6RoulGrp, 5 + orb6RoulAngNo, HUSPR_ATTR_DISPOFF);
    }
    if (w->blink < 90) {
        w->blink++;
    }
    else {
        HuSprAttrReset(orb6RoulGrp, 5 + orb6RoulAngNo, HUSPR_ATTR_DISPOFF);
        w->mode = 4;
    }
}

static void Orb6RoulUpdate(OMOBJ *obj)
{
    ORB6ROULWORK *w = &orb6Roul;

    if (w->done || BoardIsKill()) {
        if (orb6RoulSe != -1) {
            HuAudFXStop(orb6RoulSe);
            orb6RoulSe = -1;
        }
        Orb6RoulKill();
        orb6RoulObj = NULL;
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (orb6RoulGrp != -1) { /* RoulettePauseHook: off the screen while the pause menu is up */
        HuSprGrpPosSet(orb6RoulGrp, BoardPauseActiveCheck() ? 1024.0f : 288.0f, BoardPauseActiveCheck() ? 1024.0f : 240.0f);
    }
    if (orb6RoulCounter < w->limit) {
        orb6RoulCounter++;
    }
    switch (w->mode) {
        case 0:
            Orb6RoulInit(w);
            break;
        case 1:
            Orb6RoulDispOn(w);
            break;
        case 2:
            Orb6RoulWait(w);
            break;
        case 3:
            Orb6RoulResultDisp(w);
            break;
        case 4:
            Orb6RoulDispOff(w);
            break;
    }
}

/* mbRouletteCreate (RouletteCreate, capsule flag 0): the other three players; FALSE when there is nobody to pick
   from (one choice: taken at once) */
static BOOL Orb6RouletteCreate(s32 player)
{
    s32 i;
    s32 n;

    orb6RoulDecel = 0.92f;
    for (i = 0; i < 4; i++) {
        orb6RoulChoice[i] = -1;
    }
    for (i = 0, n = 0; i < 4; i++) {
        if (i != player) {
            orb6RoulChoice[n++] = i;
        }
    }
    if (n <= 1) {
        if (n == 0) {
            orb6RoulChoice[0] = player;
        }
        orb6RoulAngNo = 0;
        return FALSE;
    }
    memset(&orb6Roul, 0, sizeof(orb6Roul));
    orb6Roul.n = n;
    orb6Roul.player = player;
    orb6RoulMaxSpeed = 18.0f;
    orb6Roul.limit = GWPlayer[player].com ? 180 : 3600;
    orb6RoulObj = omAddObjEx(boardObjMan, 0x103, 0, 0, -1, Orb6RoulUpdate);
    return TRUE;
}

static void Orb6RouletteWait(void)
{
    while (orb6RoulObj != NULL) {
        HuPrcVSleep();
    }
}

static s32 Orb6RouletteResultGet(void)
{
    return orb6RoulChoice[orb6RoulAngNo];
}

/* ---- Warp Pipe (capmove.s mbev_CapDokan) -------------------------------------------------------------------------
 * The orb opens over the player (rumble 20/4/4) and gives its bonus coins; "Let's figure out who you're going to swap
 * places with." The MP6 roulette picks one of the other three. Same space: "Nothing happened...". Else a Warp Pipe
 * (capsulechar0.bin 4) grows under each of the two (30 frames, sound 0x413) lifting them 100, they jump in (move
 * 0x44, rumble 20/7/3, sound 0x414, spinning 720 for 30 frames), vanish and the pipes sink (30). Dissolve: they
 * have swapped places, the camera goes onto the other's space; the pipes grow again, each pops out of the other's
 * pipe (move 0x45 at 0.75, spinning back 720 over 30 frames), drops in as the pipes sink (30) and stays there.
 * MP4 keeps several players on one space at their own spots, so the pipes stand at the players' own spots and the
 * crowd moves (mbev_PlayerColCircleAdd / ColSnap / ColFirst) are not needed. */
static void Orb6Dokan(s32 player, s32 orb)
{
    s32 pl[2];
    s32 sp[2];
    s32 mot[2][2];
    s16 pipe[2];
    Vec ofs[2];
    Vec start[2];
    Vec m[2];
    Vec cam;
    s32 i;
    s32 j;
    float t;
    float s;

    Orb6UseEffCreate(player, orb); /* mbCapEffUseCreate */
    omVibrate(player, 20, 4, 4);
    HuPrcSleep(20);
    Orb6BonusCoinStart(player, orb, 1);
    for (i = 0; i < 900 && Orb6UseEffModeGet(player) >= 0; i++) {
        HuPrcVSleep();
    }
    Orb6Say("Let's figure out who you're going to\nswap places with."); /* 0x350001 */
    if (Orb6RouletteCreate(player)) {
        Orb6RouletteWait();
    }
    pl[0] = player;
    pl[1] = Orb6RouletteResultGet();
    sp[0] = GWPlayer[pl[0]].space_curr;
    sp[1] = GWPlayer[pl[1]].space_curr;
    if (sp[0] == sp[1]) {
        Orb6Say("Nothing happened..."); /* 0x350000 */
        return;
    }
    for (i = 0; i < 2; i++) {
        BoardPlayerPosGet(pl[i], &start[i]);
        BoardSpacePosGet(0, sp[i], &m[i]);
        VECSubtract(&start[i], &m[i], &ofs[i]);
        ofs[i].y = 0.0f;
    }
    for (i = 0; i < 2; i++) {
        mot[i][0] = Orb6PlayerMotionCreate(pl[i], 0x930044, 0x15);
        HuPrcVSleep();
        mot[i][1] = Orb6PlayerMotionCreate(pl[i], 0x930045, 0x15);
        HuPrcVSleep();
    }
    BoardCameraMotionWait(); /* mbev_CapWait */
    for (i = 0; i < 2; i++) {
        pipe[i] = Orb6ObjCreate(0xD0004, FALSE);
        HuPrcSleep(5);
        BoardSpacePosGet(0, sp[i], &m[i]);
        VECAdd(&m[i], &ofs[i], &m[i]);
        BoardModelPosSetV(pipe[i], &m[i]);
        BoardModelVisibilitySet(pipe[i], 0);
        HuPrcVSleep();
    }
    HuAudMp6FXPlay(0x413);
    for (j = 0; j < 30; j++) { /* the pipes come up under them */
        t = j / 30.0f;
        s = t + 0.5 * sin(M_PI * (180.0f * t) / 180.0);
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardModelScaleSet(pipe[i], s, s, s);
            BoardModelVisibilitySet(pipe[i], 1);
            BoardPlayerPosSet(pl[i], m[i].x, m[i].y + 100.0f * s, m[i].z);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        if (mot[i][0] != -1) {
            BoardPlayerMotionShiftSet(pl[i], mot[i][0], 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        }
        omVibrate(pl[i], 20, 7, 3);
    }
    HuAudMp6FXPlay(0x414);
    for (j = 0; j < 30; j++) { /* in they go, spinning */
        t = 1.0f - j / 30.0f;
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardPlayerPosSet(pl[i], m[i].x, m[i].y + 100.0f, m[i].z);
            BoardPlayerRotSet(pl[i], 0.0f, 720.0f * t, 0.0f);
        }
        HuPrcVSleep();
    }
    BoardPlayerScaleSet(pl[0], 0.0f, 0.0f, 0.0f);
    BoardPlayerScaleSet(pl[1], 0.0f, 0.0f, 0.0f);
    for (j = 0; j < 30; j++) { /* the pipes sink */
        t = j / 30.0f;
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardModelScaleSet(pipe[i], 1.0f, 1.0f - t, 1.0f);
        }
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(pipe[0], 0);
    BoardModelVisibilitySet(pipe[1], 0);
    Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
    BoardPlayerPosSetV(pl[0], &start[1]);
    GWPlayer[pl[0]].space_curr = sp[1];
    BoardPlayerPosSetV(pl[1], &start[0]);
    GWPlayer[pl[1]].space_curr = sp[0];
    cam.x = cam.z = 0.0f;
    cam.y = 100.0f; /* capsuleCameraOfs */
    Orb6CameraMasuSet(sp[1], &cam, -1); /* mbCameraMoveMasu */
    BoardCameraMotionWait();
    Orb6DissolveIn(30);
    HuAudMp6FXPlay(0x413);
    BoardModelVisibilitySet(pipe[0], 1);
    BoardModelVisibilitySet(pipe[1], 1);
    for (j = 0; j < 30; j++) { /* the pipes come up again */
        t = j / 30.0f;
        s = t + 0.5 * sin(M_PI * (180.0f * t) / 180.0);
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardModelScaleSet(pipe[i], s, s, s);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        if (mot[i][1] != -1) {
            BoardPlayerMotionStart(pl[i], mot[i][1], HU3D_MOTATTR_NONE);
            BoardPlayerMotionSpeedSet(pl[i], 0.75f);
            BoardPlayerScaleSet(pl[i], 1.0f, 1.0f, 1.0f);
        }
        omVibrate(pl[i], 20, 7, 3);
    }
    for (j = 0; j < 30; j++) { /* out of the other's pipe, spinning back */
        t = j / 30.0f;
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardSpacePosGet(0, sp[i ^ 1], &m[i ^ 1]);
            VECAdd(&m[i ^ 1], &ofs[i ^ 1], &m[i ^ 1]);
            BoardPlayerPosSet(pl[i], m[i ^ 1].x, m[i ^ 1].y + 100.0f, m[i ^ 1].z);
            BoardPlayerRotSet(pl[i], 0.0f, 720.0f * -t, 0.0f);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        BoardPlayerMotionShiftSet(pl[i], 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    }
    for (j = 0; j < 30; j++) { /* down they go as the pipes sink */
        t = j / 30.0f;
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i], &m[i]);
            VECAdd(&m[i], &ofs[i], &m[i]);
            BoardModelPosSetV(pipe[i], &m[i]);
            BoardModelScaleSet(pipe[i], 1.0f, 1.0f - t, 1.0f);
        }
        for (i = 0; i < 2; i++) {
            BoardSpacePosGet(0, sp[i ^ 1], &m[i ^ 1]);
            VECAdd(&m[i ^ 1], &ofs[i ^ 1], &m[i ^ 1]);
            BoardPlayerPosSet(pl[i], m[i ^ 1].x, m[i ^ 1].y + 100.0f * (1.0f - t), m[i ^ 1].z);
            BoardPlayerRotSet(pl[i], 0.0f, 0.0f, 0.0f);
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        BoardPlayerScaleSet(pl[i], 1.0f, 1.0f, 1.0f);
        BoardPlayerPosSetV(pl[i], &start[i ^ 1]);
        GWPlayer[pl[i]].space_next = sp[i ^ 1]; /* GwPlayer +0x10 */
    }
    /* ev_CapWorkClose */
    for (i = 0; i < 2; i++) {
        BoardModelKill(pipe[i]);
        for (j = 0; j < 2; j++) {
            if (mot[i][j] >= 0 && mot[i][j] != 1) {
                BoardPlayerMotionKill(pl[i], mot[i][j]);
            }
        }
    }
    Orb6CameraMasuEnd();
}

/* ---- Flutter (capmove.s mbev_CapHanachan, ev_CapHanachanOMExec) -----------------------------------------------
 * The camera goes onto the player (21 frames). Flutter (capsulechar0.bin 1, moves 2 hover / 3 carry, sound 0x41C
 * flapping) comes out of the orb along two curves (90 frames, turning 45 to -360) to 250 over and 100 behind the
 * player, sparkling every other frame; the orb's bonus coins (from 600 up); the player turns round (15) and
 * after 15 frames: "Hi! I'm Flutter! I'll take you to the Star Space!" (sound 0x3BC), "OK, here we go!". The
 * player jumps 200 up turning to face front (30 frames) while Flutter curves to just over him, grabs on (hang
 * move, rumble 20/7/3) and is pulled up to Flutter's itemhook_C (24 frames, MP6's per-character hang offsets);
 * rumble 180/4/4, they rise 550 swinging round (90 frames); dissolve; the camera on the Star space; dissolve in;
 * they come down 650 circling once (150 frames) and the player lets go onto the space (7 frames); Flutter lands
 * the player, "There you go! Have fun!", and flies off spiralling (120 frames). The player turns to the front
 * and is offered the Star (mbev_StarMasu), or told he can't carry any more Stars. */
static const float orb6HanaOfs[14][3] = {
    { 0, -130, 30 }, { 0, -135, 30 }, { -20, -120, 80 }, { 0, -130, 30 }, { 0, -120, 40 }, { -20, -130, 80 },
    { 0, -140, 30 }, { 0, -100, 50 }, { 0, -105, 70 }, { -10, -130, 30 }, { 0, -100, 50 }, { -10, -130, 30 },
    { -10, -130, 30 }, { -10, -130, 30 },
}; /* hanachanPlayerOfs: x turn, y, out (MP6 character order) */

typedef struct orb6_hana_work {
    s16 mdl;
    s32 mode; /* obj +0x4c: >0 ends it */
    s32 count; /* obj +0x50 */
    ORB7EFF *glow;
} ORB6HANAWORK;

/* ev_CapHanachanOMExec: every other frame a glow drifts off Flutter (50 up, 1.5 x / 1 y wide, 100-150 behind) */
static void Orb6HanachanObjUpdate(OMOBJ *obj)
{
    ORB6HANAWORK *w = obj->data;
    Vec pos;
    Vec rot;
    Vec off;
    Vec vel;
    Mtx m;
    GXColor c;
    float a;
    float s;
    s32 no;

    if (BoardIsKill() || w->mode != 0) {
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if ((++w->count & 1) == 0) {
        return;
    }
    BoardModelPosGet(w->mdl, &pos);
    BoardModelRotGet(w->mdl, &rot);
    pos.y += 50.0f;
    off.x = 100.0f * (1.5f * (-0.5f + Orb6Rand()));
    off.y = 100.0f * (-0.5f + Orb6Rand());
    off.z = -100.0f * (1.0f + 0.5f * Orb6Rand());
    mtxRot(m, rot.x, rot.y, rot.z);
    PSMTXMultVec(m, &off, &off);
    VECAdd(&pos, &off, &pos);
    vel.x = vel.y = vel.z = 0.0f;
    Orb7EffColorSet(&c, BoardRandMod(0x8000));
    a = 0.05f + 0.02f * Orb6Rand();
    s = 100.0f * (0.15f + 0.05f * Orb6Rand());
    no = Orb7GlowEffAdd(w->glow, &pos, &vel, 60.0f * (1.0f + 0.5f * Orb6Rand()), &c, s, a, 0.08166666f);
    if (no >= 0) {
        Orb7KinokoGlowEffTimeSet(w->glow, no, 1, 90); /* mbev_CapEffGlowKinokoTimeSet */
    }
}

static void Orb6BezierGetV(Vec *a, Vec *b, Vec *c, Vec *out, float t)
{
    float u = 1.0f - t;

    out->x = c->x * (t * t) + (a->x * (u * u) + 2.0f * (b->x * (u * t)));
    out->y = c->y * (t * t) + (a->y * (u * u) + 2.0f * (b->y * (u * t)));
    out->z = c->z * (t * t) + (a->z * (u * u) + 2.0f * (b->z * (u * t)));
}

/* Flutter's itemhook_C, the player hanging 'out' in front of it turned 'ang' */
static void Orb6HanaHangPos(s16 mdl, float ang, const float *ofs, Vec *out)
{
    Orb6HookPosGet(mdl, "itemhook_C", out);
    out->y += ofs[1];
    out->x += ofs[2] * sind(ang);
    out->z += ofs[2] * cosd(ang);
}

/* The glow's last sparkles keep fading while the scene goes on (MP6 never waits for them): kill it once empty */
static void Orb6GlowKillLaterUpdate(OMOBJ *obj)
{
    #ifdef TARGET_PC
    ORB7EFF *glow = (ORB7EFF *)PpcResolvePtrOrHost(obj->work[0]);
#else
    ORB7EFF *glow = (ORB7EFF *)obj->work[0];
#endif

    if (BoardIsKill()) {
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (Orb7GlowEffDispGet(glow) <= 0 || ++obj->work[1] >= 600) {
        Orb7GlowEffKill(glow);
        omDelObjEx(boardObjMan, obj);
    }
}

static void Orb6GlowKillLater(ORB7EFF *glow)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6GlowKillLaterUpdate);

    #ifdef TARGET_PC
    obj->work[0] = PpcHostToAddr(glow);
#else
    obj->work[0] = (u32)glow;
#endif
    obj->work[1] = 0;
}

static void Orb6Hanachan(s32 player, s32 orb)
{
    static const s32 flutterMot[2] = { 0xD0002, 0xD0003 };
    ORB6HANAWORK *w;
    OMOBJ *obj;
    ORB7EFF *glow;
    const float *ofs;
    s32 here = GWPlayer[player].space_curr;
    s32 star;
    s32 hangMot;
    s32 se;
    s32 c;
    s32 i;
    s16 mdl;
    s16 mark;
    float t;
    float s;
    float ang;
    float ang0;
    float r;
    float dist;
    float turn;
    Vec ppos;
    Vec start;
    Vec starPos;
    Vec fpos;
    Vec b[5];
    Vec q[3];
    Vec d;
    Vec p;
    Vec rot;
    Vec cam;
    Vec base;

    HuPrcVSleep(); /* mbev_CapEffExplodeCreate (only for a Flutter that can't fly) */
    glow = Orb7GlowEffCreate2();
    HuPrcVSleep();
    HuPrcVSleep(); /* mbev_CapEffRingCreate (not used) */
    HuPrcVSleep(); /* move 0x930022 (not used) */
    hangMot = Orb6HangMotionCreate(player);
    HuPrcVSleep();
    BoardCameraMotionWait(); /* mbev_CapWait */
    mdl = Orb6ObjCreate(0xD0001, FALSE);
    BoardModelVisibilitySet(mdl, 0);
    HuPrcSleep(5);
    for (i = 0; i < 2; i++) {
        BoardModelMotionCreate(mdl, Orb6DataNum(flutterMot[i]));
        HuPrcVSleep();
    }
    BoardModelLayerSet(mdl, 3);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    mark = Orb6ObjCreate(0xC0044, FALSE);
    BoardModelVisibilitySet(mark, 0);
    HuPrcSleep(5);
    HuPrcVSleep();
    BoardPlayerPosGet(player, &ppos);
    start = ppos;
    star = BoardSpaceStarGetCurr(); /* the first Star space (mbMasuTypeGet 7), else his own */
    if (star <= 0 || GWBoardStarHiddenCheck()) {
        star = here;
    }
    BoardSpacePosGet(0, star, &starPos);
    BoardModelPosSetV(mark, &ppos);
    cam.x = cam.z = 0.0f;
    cam.y = 100.0f; /* capsuleCameraOfs */
    BoardCameraMotionStartEx(mark, NULL, &cam, -1.0f, -1.0f, 21); /* mbCameraMoveObj */
    BoardCameraMotionWait();
    obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6HanachanObjUpdate);
    w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6HANAWORK), HU_MEMNUM_OVL);
    w->mdl = mdl;
    w->mode = 0;
    w->count = 0;
    w->glow = glow;
    obj->data = w;
    se = HuAudMp6FXPlay(0x41C);
    fpos = ppos;
    fpos.y += 250.0f;
    fpos.z -= 100.0f;
    b[0] = start;
    b[0].y += 250.0f;
    b[1] = b[0];
    b[1].y -= 200.0f;
    b[1].z += 500.0f;
    b[2] = b[0];
    b[2].y += 300.0f;
    b[3] = b[0];
    b[3].y += 200.0f;
    b[3].z -= 300.0f;
    b[4] = fpos;
    Orb6UseEffCreate(player, orb);
    omVibrate(player, 20, 4, 4);
    for (i = 0; i < 900 && Orb6UseEffModeGet(player) < 2; i++) {
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 1);
    for (i = 0; i <= 90; i++) { /* out of the orb */
        t = i / 90.0f;
        BoardModelRotSet(mdl, 45.0f - 405.0f * t, 0.0f, 0.0f);
        if (t < 0.5f) {
            Orb6BezierGetV(&b[0], &b[1], &b[2], &p, sind(90.0f * (2.0f * t)));
        }
        else {
            Orb6BezierGetV(&b[2], &b[3], &b[4], &p, cosd(90.0f - 90.0f * (2.0f * (t - 0.5f))));
        }
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
    Orb6BonusCoinStart(player, orb, 1); /* mbev_CapRandomBonusCoin(player, orb, 1) */
    Orb6PlayerRotateStart(player, 180.0f, 15);
    HuPrcSleep(15); /* mbPlayerRotateCheck */
    HuPrcSleep(15);
    HuAudMp6FXPlay(0x3BC);
    Orb6Say("Hi! I'm \x1E\x05" "Flutter\x1E\x08! I'll take\nyou to the \x1E\x07Star Space\x1E\x08!"); /* 0x350003 */
    /* mbev_CapBubbleHookCall(3, Flutter, 1): a board's own hook, none on MP4's boards */
    Orb6Say("OK, here we go!"); /* 0x350004 */
    q[0] = fpos;
    VECSubtract(&fpos, &ppos, &d);
    if (VECMag(&d) > 0.0f) {
        VECNormalize(&d, &d);
    }
    q[2].x = ppos.x + 50.0f * d.x;
    q[2].y = 200.0f + ppos.y;
    q[2].z = (ppos.z + 50.0f * d.z) - 100.0f;
    q[1] = fpos;
    q[1].y -= 200.0f;
    q[1].z += 50.0f;
    c = Orb6Mp6CharGet(player);
    ofs = orb6HanaOfs[(c >= 0) ? c : 0];
    ang = 0.0f;
    BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 4), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i <= 30; i++) { /* the jump */
        t = i / 30.0f;
        Orb6BezierGetV(&q[0], &q[1], &q[2], &fpos, t);
        BoardModelPosSetV(mdl, &fpos);
        p = start;
        p.y += 200.0 * sin(M_PI * (90.0f * t) / 180.0);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSet(player, 0.0f, 180.0f - 180.0f * t, 0.0f);
        HuPrcVSleep();
    }
    fpos = q[2];
    BoardModelPosSetV(mdl, &fpos);
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerMotionShiftSet(player, hangMot, 0.0f, 15.0f, HU3D_MOTATTR_LOOP);
    omVibrate(player, 20, 7, 3);
    BoardPlayerPosGet(player, &ppos);
    for (i = 0; i <= 24; i++) { /* pulled up */
        t = i / 24.0f;
        Orb6HanaHangPos(mdl, ang, ofs, &d);
        p.x = ppos.x + t * (d.x - ppos.x);
        p.y = ppos.y + t * (d.y - ppos.y);
        p.z = ppos.z + t * (d.z - ppos.z);
        p.y -= 0.25 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotGet(player, &rot);
        rot.x = t * ofs[0];
        BoardPlayerRotSetV(player, &rot);
        p = fpos;
        p.y -= 0.25 * (100.0 * sin(M_PI * (180.0f * t) / 180.0));
        BoardModelPosSetV(mdl, &p);
        HuPrcVSleep();
    }
    omVibrate(player, 180, 4, 4);
    base = fpos;
    ang0 = ang;
    for (i = 0; i < 90; i++) { /* up and away */
        t = i / 90.0f;
        ang = ang0 + 180.0f * t;
        s = sind(90.0f * t);
        p.x = base.x + 300.0 * (sind(ang) * s);
        p.z = base.z + 300.0 * (cosd(ang) * s);
        p.y = base.y + 550.0f * t;
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSet(mdl, 0.0f, ang, 0.0f);
        Orb6HanaHangPos(mdl, ang, ofs, &d);
        BoardPlayerPosSetV(player, &d);
        BoardPlayerRotSet(player, ofs[0], ang, 0.0f);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0); /* mbPlayerDispSet(player, 0) */
    Orb6DissolveOut();
    BoardPlayerPosSetV(player, &starPos); /* mbev_PlayerColMasuSet(player, star, 1) */
    GWPlayer[player].space_curr = star; /* GwPlayer +0xC */
    p = starPos;
    p.y += 750.0f;
    BoardModelPosSetV(mdl, &p);
    BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Orb6CameraMasuSet(star, &cam, -1); /* mbCameraMoveMasu(star, 0, (0, 100, 0), -1, -1, -1) */
    BoardCameraMotionWait();
    Orb6DissolveIn(30);
    omVibrate(player, 180, 4, 4);
    base = starPos;
    base.y += 100.0f;
    base.z -= 50.0f;
    BoardModelVisibilitySet(mdl, 1);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    for (i = 0; i < 150; i++) { /* down onto the Star space */
        t = i / 150.0f;
        ang = 180.0f + 360.0f * t;
        r = 200.0 * sin(M_PI * (180.0f * t) / 180.0);
        p.x = base.x + 2.0 * (r * sind(ang));
        p.z = base.z + r * cosd(ang);
        p.y = base.y + 650.0f * (1.0f - t);
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSet(mdl, 0.0f, 180.0f + ang, 0.0f);
        Orb6HanaHangPos(mdl, 180.0f + ang, ofs, &d);
        BoardPlayerPosSetV(player, &d);
        BoardPlayerRotSet(player, ofs[0], 180.0f + ang, 0.0f);
        HuPrcVSleep();
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 8; i++) { /* let go */
        s = 1.0f - i / 7.0f;
        Orb6HanaHangPos(mdl, 180.0f + ang, ofs, &d);
        p.x = starPos.x + s * (d.x - starPos.x);
        p.y = starPos.y + s * (d.y - starPos.y);
        p.z = starPos.z + s * (d.z - starPos.z);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSet(player, s * ofs[0], 180.0f + ang, 0.0f);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &starPos);
    BoardPlayerRotSet(player, 0.0f, 180.0f + ang, 0.0f);
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuPrcSleep(30);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb6Say("There you go! Have fun!"); /* 0x350005 */
    BoardPlayerPosGet(player, &ppos);
    base.x = ppos.x;
    BoardModelPosGet(mdl, &fpos);
    base.y = fpos.y;
    base.z = ppos.z;
    dist = fabs(ppos.z - fpos.z);
    turn = 0.0f;
    for (i = 0; i < 120; i++) { /* off it flies */
        t = i / 120.0f;
        ang = 180.0f + 360.0f * t;
        if (t < 0.2f) {
            turn = 5.0f * t;
        }
        p.x = base.x + (dist + 2.0f * (3.0f * (100.0f * t))) * sind(ang);
        p.z = base.z + (dist + 3.0f * (100.0f * t)) * cosd(ang);
        p.y = base.y + 650.0f * t;
        BoardModelPosSetV(mdl, &p);
        BoardModelRotSet(mdl, 0.0f, (180.0f + ang) - 90.0f * turn, 0.0f);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    w->mode++;
    if (se >= 0) {
        HuAudFXStop(se);
    }
    Orb6PlayerRotateStart(player, 0.0f, 15);
    HuPrcSleep(15);
    BoardCameraMotionWait();
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP); /* mbev_CapPlayerMotShiftWait */
    for (i = 0; i < 60 && BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) != -1; i++) {
        HuPrcVSleep();
    }
    Orb6CameraMasuEnd();
    BoardCameraMoveSet(1); /* mbCameraPlayerViewSet(player, 0) */
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    BoardModelKill(mark);
    BoardModelKill(mdl);
    BoardPlayerMotionKill(player, hangMot);
    Orb6GlowKillLater(glow); /* MP6 goes straight on; the last sparkles fade by themselves */
    if (GWStarsGet(player) >= 999) {
        Orb6Say("Sorry! You can't carry any\nmore Stars!"); /* 0x27000A */
    }
    else if (GWPlayer[player].space_curr == BoardSpaceStarGetCurr()) { /* no Star space: MP4 has no Star offer elsewhere */
        BoardStarExec(player, GWPlayer[player].space_curr); /* mbev_StarMasu(player, GwPlayer space) */
    }
}

/* ---- Goomba (capthrow.s mbev_CapKuribo; capevent.s mbev_CapCoinMan*; dice.s type 0xD) ------------------
 * A Goomba (capsulechar2 1, moves 2/3) on a cloud (0x1A) drops from 750 to 250 over the lander (60 frames,
 * sound 0x40C) and says "hit the block" (0x3D5, mess 0x360000). With coins, it steps aside and the lander hits
 * MP6's Goomba Dice Block (board.bin 0x21: faces 3/5/10/20 coins, rigged 20/30/30/20 %); the owner comes down
 * spinning beside the lander on a second cloud (0x1B), "gets N coins" (0x360001), and the coins fly over one
 * by one (mbev_CapCoinManAdd). Without coins: 0x3D6 + 0x360003. Then "That's a wrap!" (0x360002) and the Goomba
 * rises away. Kyle 12-14: the dice look may stay MP4's; only the Goomba die's faces and odds are MP6's. */

/* mbev_CapCoinMan: up to 64 coins (board.bin 3) flying from one spot to another in an arc; each one gives its
   coins to the player when it lands (mbPlayerCoinAdd), with the coin effect and sound 7 */
#define ORB6_COINMAN_MAX 64
typedef struct orb6_coinman_coin {
    BOOL on;
    s16 mdl;
    s32 player;
    s32 coins;
    s32 t;
    s32 time;
    float height;
    Vec from;
    Vec to;
} ORB6COINMANCOIN;

typedef struct orb6_coinman {
    ORB6COINMANCOIN coin[ORB6_COINMAN_MAX];
} ORB6COINMAN;

static void Orb6CoinManUpdate(OMOBJ *obj)
{
    ORB6COINMAN *w = obj->data;
    ORB6COINMANCOIN *c;
    float t;
    Vec p;
    s32 i;

    if (BoardIsKill() || obj->work[0] != 0) {
        for (i = 0; i < ORB6_COINMAN_MAX; i++) {
            if (w->coin[i].mdl != -1) {
                BoardModelKill(w->coin[i].mdl);
            }
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    for (i = 0; i < ORB6_COINMAN_MAX; i++) {
        c = &w->coin[i];
        if (!c->on) {
            continue;
        }
        t = (float)c->t / c->time;
        Orb7VecChase(&c->from, &c->to, &p, t);
        if (c->height != 0.0f) {
            p.y += c->height * sind(180.0f * t);
        }
        if (c->mdl != -1) {
            BoardModelPosSetV(c->mdl, &p);
        }
        if (++c->t >= c->time) {
            if (c->mdl != -1) {
                BoardModelKill(c->mdl);
                c->mdl = -1;
            }
            c->on = FALSE;
            if (c->player != -1 && c->coins > 0) {
                BoardPlayerCoinsAdd(c->player, c->coins); /* mbPlayerCoinAdd */
                BoardPlayerPosGet(c->player, &p);
                p.y += 50.0f;
                if (orb6RtHooks != NULL && orb6RtHooks->coinEffCreate != NULL) {
                    orb6RtHooks->coinEffCreate(&p); /* mbCoinEffCreate */
                }
                HuAudMp6FXPlay(7);
            }
        }
    }
}

static OMOBJ *Orb6CoinManCreate(void)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6CoinManUpdate);
    ORB6COINMAN *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6COINMAN), HU_MEMNUM_OVL);
    s32 i;

    memset(w, 0, sizeof(ORB6COINMAN));
    for (i = 0; i < ORB6_COINMAN_MAX; i++) {
        w->coin[i].mdl = -1;
        w->coin[i].player = -1;
    }
    obj->data = w;
    obj->work[0] = 0;
    return obj;
}

static void Orb6CoinManKill(OMOBJ *obj)
{
    if (obj != NULL) {
        obj->work[0] = 1;
    }
}

static s32 Orb6CoinManNumGet(OMOBJ *obj)
{
    ORB6COINMAN *w = obj->data;
    s32 n = 0;
    s32 i;

    for (i = 0; i < ORB6_COINMAN_MAX; i++) {
        if (w->coin[i].on) {
            n++;
        }
    }
    return n;
}

/* mbev_CapCoinManAdd(man, from, to, player, coins): 18-21 frames, 200-250 high; the coin is turned at random */
static s32 Orb6CoinManAdd(OMOBJ *obj, Vec *from, Vec *to, s32 player, s32 coins)
{
    ORB6COINMAN *w = obj->data;
    ORB6COINMANCOIN *c;
    s32 time = (s32)(60.0f * (0.3f + 0.05f * Orb6Rand()));
    float height = 100.0f * (2.0f + 0.5f * Orb6Rand());
    s32 i;

    for (i = 0; i < ORB6_COINMAN_MAX; i++) {
        if (!w->coin[i].on) {
            break;
        }
    }
    if (i >= ORB6_COINMAN_MAX) {
        return 0;
    }
    c = &w->coin[i];
    c->on = TRUE;
    c->player = player;
    c->coins = coins;
    c->t = 0;
    c->time = (time < 1) ? 1 : time;
    c->height = height;
    c->from = *from;
    c->to = *to;
    c->mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_MP6RT, 3), NULL, 1); /* mbCoinCreate2: the MP6 coin, layer 5 */
    if (c->mdl != -1) {
        BoardModelLayerSet(c->mdl, 5);
        BoardModelPosSetV(c->mdl, from);
        BoardModelRotSet(c->mdl, 50.0f * (-0.5f + Orb6Rand()), 360.0f * Orb6Rand(), 0.0f);
        BoardModelScaleSet(c->mdl, 1.0f, 1.0f, 1.0f);
        BoardModelVisibilitySet(c->mdl, 1);
    }
    return coins;
}

/* dice.s, type 0xD: diceKuriboNumTbl (the faces) and diceKuriboResultTbl (the number shown per face + 1);
   capthrow.s kuriboCoinTbl (the coins per result - 1) */
static const s8 orb6KuriboFaceTbl[4] = { 0, 1, 2, 3 };
static const s32 orb6KuriboCoinTbl[6] = { 3, 5, 10, 20, 30, 40 };
static s16 orb6KuriboDiceEff = -1;

/* mbDiceExec(player, 0xD, diceKuriboNumTbl, face, 1, 1, 0, 0): the Goomba Dice Block over the player shows a
   new random face every 5 frames (motion frame = face + 0.5); the player hits it (A, a CPU at once, as MP6's
   DicePlayerPadBtn) and it stops on the face asked for. The block's growing in / hit / number are MP4's own
   dice look (roll.c), the number is the coins (diceKuriboResultTbl). Returns the result, face + 1. */
static s32 Orb6KuriboDice(s32 player, s32 face)
{
    s16 mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_MP6RT, 0x21), NULL, 0);
    s32 faceNum = sizeof(orb6KuriboFaceTbl) / sizeof(orb6KuriboFaceTbl[0]);
    s32 cur = BoardRandMod(faceNum);
    s32 next;
    s32 wait = 0;
    s32 se;
    s32 i;
    float t;
    float s;
    Vec pos;
    Vec p;

    BoardPlayerPosGet(player, &pos);
    pos.y += (GWPlayer[player].bowser_suit != 0 || BoardPlayerSizeGet(player) == 2) ? 575.0f : 250.0f;
    if (mdl != -1) {
        BoardModelMotionStart(mdl, 0, 0);
        BoardModelMotionSpeedSet(mdl, 0.0f);
        BoardModelMotionTimeSet(mdl, orb6KuriboFaceTbl[cur] + 0.5f);
        BoardModelScaleSet(mdl, 0.001f, 0.001f, 0.001f);
        BoardModelPosSetV(mdl, &pos);
    }
    HuAudFXPlay(0x302);
    se = HuAudFXPlay(0x300);
    /* in: it spins and swells to 1.5 and back (MP4 DiceMain state 0, about 40 frames) */
    for (i = 0; i <= 40; i++) {
        t = i / 40.0f;
        s = (t < 0.5f) ? sind(180.0f * t) : 1.0f + 0.5f * sind(360.0f * (t - 0.5f));
        if (mdl != -1) {
            BoardModelScaleSet(mdl, s, s, s);
            BoardModelRotSet(mdl, 0.0f, 1080.0f * t, 0.0f);
        }
        if (++wait > 4) {
            wait = 0;
            do {
                next = BoardRandMod(faceNum);
            } while (next == cur);
            cur = next;
            if (mdl != -1) {
                BoardModelMotionTimeSet(mdl, orb6KuriboFaceTbl[cur] + 0.5f);
            }
        }
        HuPrcVSleep();
    }
    if (mdl != -1) {
        BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    }
    /* wait for the hit, the faces going round */
    i = 0;
    while (1) {
        if (++wait > 4) {
            wait = 0;
            do {
                next = BoardRandMod(faceNum);
            } while (next == cur);
            cur = next;
            if (mdl != -1) {
                BoardModelMotionTimeSet(mdl, orb6KuriboFaceTbl[cur] + 0.5f);
            }
        }
        i += 4;
        p = pos;
        p.y += 0.2f * sind((float)(i % 360)) * 10.0f;
        if (mdl != -1) {
            BoardModelPosSetV(mdl, &p);
        }
        if (GWPlayer[player].com) {
            break;
        }
        if (!BoardPauseActiveCheck() && (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A)) {
            break;
        }
        HuPrcVSleep();
    }
    BoardPlayerDiceJumpStart(player);
    while (!BoardPlayerDiceJumpCheck(player)) {
        HuPrcVSleep();
    }
    /* the hit (MP6 DiceObjHit: rumble 20/7/3, the face asked for) */
    omVibrate(player, 20, 7, 3);
    cur = face;
    if (mdl != -1) {
        BoardModelMotionTimeSet(mdl, orb6KuriboFaceTbl[cur] + 0.5f);
        BoardModelPosGet(mdl, &p);
    }
    for (i = 0; i < 8; i++) {
        if (mdl != -1) {
            if (i < 4) {
                p.y += 10.0f + 0.5f * i;
                s = 1.0f + 0.1f * sind(4.0f * i);
                BoardModelScaleSet(mdl, s, s, s);
            }
            else {
                BoardModelAlphaSet(mdl, 0xFF - (i << 5));
            }
            p.y += -0.49f * i * i;
            BoardModelPosSetV(mdl, &p);
        }
        HuPrcVSleep();
    }
    if (se != -1) {
        HuAudFXStop(se);
    }
    HuAudFXPlay(0x303);
    HuAudFXPlay(0x30C);
    BoardDiceValueSet(2, orb6KuriboCoinTbl[orb6KuriboFaceTbl[cur]]); /* diceKuriboResultTbl[face + 1] */
    orb6KuriboDiceEff = BoardDiceEffectCreate();
    if (orb6KuriboDiceEff != -1) {
        Hu3DParManPosSet(orb6KuriboDiceEff, p.x, p.y, p.z);
    }
    if (mdl != -1) {
        BoardModelKill(mdl);
    }
    while (GWPlayer[player].jump != 0) {
        HuPrcVSleep();
    }
    return orb6KuriboFaceTbl[cur] + 1;
}

/* mbDiceNumKill */
static void Orb6KuriboDiceNumKill(void)
{
    BoardDiceStop(2);
    if (orb6KuriboDiceEff != -1) {
        Hu3DParManKill(orb6KuriboDiceEff);
        orb6KuriboDiceEff = -1;
    }
}

static void Orb6Kuribo(ORB6EVWORK *ev)
{
    s32 lander = ev->lander;
    s32 owner = ev->owner;
    OMOBJ *man;
    s16 mdl;
    s16 cloud;
    s16 cloud2;
    s32 motTbl[3];
    s32 face;
    s32 r;
    s32 coins;
    s32 left;
    s32 pace;
    s32 step;
    s32 dispO;
    s32 dispL;
    s32 i;
    float t;
    Vec lpos;
    Vec opos;
    Vec p;
    Vec rot;
    Vec a;
    Vec b;
    char num[12];

    BoardCameraMotionWait(); /* mbev_CapWait */
    man = Orb6CoinManCreate();
    BoardPlayerPosGet(owner, &opos);
    BoardPlayerPosGet(lander, &lpos);
    motTbl[0] = Orb6DataNum(0xF0002);
    motTbl[1] = Orb6DataNum(0xF0003);
    motTbl[2] = -1;
    mdl = BoardModelCreate(Orb6DataNum(0xF0001), motTbl, 0);
    BoardModelLayerSet(mdl, 3);
    BoardModelMotionStart(mdl, 1, HU3D_MOTATTR_LOOP);
    BoardModelVisibilitySet(mdl, 0);
    cloud = Orb6ObjCreate(0xF001A, TRUE);
    BoardModelVisibilitySet(cloud, 0);
    cloud2 = Orb6ObjCreate(0xF001B, TRUE);
    BoardModelVisibilitySet(cloud2, 0);
    BoardModelVisibilitySet(mdl, 1);
    BoardModelVisibilitySet(cloud, 1);
    HuAudMp6FXPlay(0x40C);
    for (i = 0; i <= 60; i++) {
        t = i / 60.0f;
        p.x = lpos.x;
        p.y = 250.0f + lpos.y + 500.0 * cosd(90.0f * t);
        p.z = lpos.z;
        BoardModelPosSetV(mdl, &p);
        BoardModelPosSetV(cloud, &p);
        HuPrcVSleep();
    }
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuAudMp6FXPlay(0x3D5);
    Orb6SayIns("Goomba here! Give the block a\nhit to see how many coins\n\x1F\x01 will get!",
        (u32)GWPlayer[owner].character, (u32)-1, -1); /* 0x360000 */
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (BoardPlayerCoinsGet(lander) > 0) {
        for (i = 1; i < 60; i++) {
            t = i / 60.0f;
            p.x = lpos.x - 1.5f * (100.0f * sind(90.0f * t));
            p.y = 250.0f + lpos.y;
            p.z = lpos.z;
            BoardModelPosSetV(mdl, &p);
            BoardModelPosSetV(cloud, &p);
            HuPrcVSleep();
        }
        /* the rigged face: rand % 10 = 0-1 -> 0, 2-4 -> 1, 5-7 -> 2, 8-9 -> 3 */
        r = BoardRandMod(0x8000) % 10;
        face = (r < 2) ? 0 : (r < 5) ? 1 : (r < 8) ? 2 : 3;
        coins = orb6KuriboCoinTbl[Orb6KuriboDice(lander, face) - 1];
        HuPrcSleep(30);
        Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
        Orb6KuriboDiceNumKill();
        for (i = 0; i < 4; i++) {
            if (i != lander) {
                BoardModelVisibilitySet(BoardPlayerModelGet(i), 0); /* mbPlayerDispSet */
            }
        }
        p.x = lpos.x - 100.0f;
        p.y = 250.0f + lpos.y;
        p.z = lpos.z;
        BoardModelPosSetV(mdl, &p);
        BoardModelPosSetV(cloud, &p);
        Orb6DissolveIn(30); /* mbWipeDissolveFadeIn */
        HuAudMp6FXPlay(0x40C);
        BoardModelVisibilitySet(BoardPlayerModelGet(owner), 1);
        BoardModelVisibilitySet(cloud2, 1);
        for (i = 0; i <= 60; i++) {
            t = i / 60.0f;
            p.x = 100.0f + lpos.x;
            p.y = 250.0f + lpos.y + 500.0 * cosd(90.0f * t);
            p.z = lpos.z;
            rot.x = rot.z = 0.0f;
            rot.y = 720.0 * sind(90.0f * t);
            BoardPlayerPosSetV(owner, &p);
            BoardPlayerRotSetV(owner, &rot);
            BoardModelPosSetV(cloud2, &p);
            HuPrcVSleep();
        }
        BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        left = coins;
        if (left > BoardPlayerCoinsGet(lander)) {
            left = coins = BoardPlayerCoinsGet(lander);
        }
        sprintf(num, "%d", coins);
        Orb6SayIns((coins == 1) ? "\x1F\x02 gets \x1F\x01 coin!" : "\x1F\x02 gets \x1F\x01 coins!", PPC_MES_PTR(num),
            (u32)GWPlayer[owner].character, -1); /* 0x360001 */
        BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
        pace = (left > 30) ? 0 : (left > 20) ? 1 : (left > 10) ? 2 : 3;
        step = 0;
        while (left > 0 || Orb6CoinManNumGet(man) > 0) {
            if (left > 0 && ++step > pace) {
                BoardPlayerPosGet(lander, &a);
                BoardPlayerPosGet(owner, &b);
                a.y += 150.0f;
                b.y += 150.0f;
                if (Orb6CoinManAdd(man, &a, &b, owner, 1) != 0) {
                    BoardPlayerCoinsAdd(lander, -1); /* mbPlayerCoinAdd */
                    left--;
                    step = 0;
                }
            }
            HuPrcVSleep();
        }
        HuAudMp6FXPlay(0xF);
        /* mbPlayerWinLoseVoicePlay(owner, 12, 0x243) + std move 12: MP4's happy move carries the voice */
        BoardPlayerMotionShiftSet(owner, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        BoardPlayerPosGet(owner, &p);
        p.y += 250.0f;
        dispO = Orb6CoinDispCreate(&p, coins); /* mbCoinDispCapsuleCreate */
        BoardPlayerMotionShiftSet(lander, 13, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        BoardPlayerPosGet(lander, &p);
        p.y += 250.0f;
        dispL = Orb6CoinDispCreate(&p, -coins);
        for (i = 0; i < 900 && (!Orb6CoinDispKillCheck(dispO) || !Orb6CoinDispKillCheck(dispL)); i++) {
            HuPrcVSleep();
        }
        Orb6DissolveOut(); /* mbWipeDissolveFadeOutTime(1) */
        for (i = 0; i < 4; i++) {
            BoardPlayerMotionShiftSet(i, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            BoardModelVisibilitySet(BoardPlayerModelGet(i), 1);
        }
        BoardModelVisibilitySet(cloud2, 0);
        BoardPlayerPosSetV(owner, &opos);
        BoardPlayerRotSet(owner, 0.0f, 0.0f, 0.0f);
        p.x = lpos.x;
        p.y = 250.0f + lpos.y;
        p.z = lpos.z;
        BoardModelPosSetV(mdl, &p);
        BoardModelPosSetV(cloud, &p);
        Orb6DissolveIn(30); /* mbWipeDissolveFadeIn */
    }
    else {
        HuAudMp6FXPlay(0x3D6);
        Orb6SayIns("Er.........never mind... Nobody gets\nany coins after all... Sorry!", (u32)-1, (u32)-1, -1); /* 0x360003 */
    }
    BoardModelMotionShiftSet(mdl, 2, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuAudMp6FXPlay(0x3D5);
    Orb6SayIns("That's a wrap!", (u32)-1, (u32)-1, -1); /* 0x360002 */
    BoardModelMotionShiftSet(mdl, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    HuAudMp6FXPlay(0x40C);
    BoardModelPosGet(mdl, &a);
    for (i = 0; i <= 60; i++) {
        t = i / 60.0f;
        p = a;
        p.y = 250.0f + lpos.y + 500.0 * sind(90.0f * t);
        BoardModelPosSetV(mdl, &p);
        BoardModelPosSetV(cloud, &p);
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(mdl, 0);
    BoardModelVisibilitySet(cloud, 0);
    /* ev_CapWorkClose */
    Orb6CoinManKill(man);
    BoardModelKill(cloud2);
    BoardModelKill(cloud);
    BoardModelKill(mdl);
}

/* ---- Bullet Bill (capmove.s mbev_CapKiller, mbev_CapKillerMove, ev_CapEffKiller*; capevent.s helpers) --------
 * Use: the orb bursts over the player (mbCapEffUseCreate), rumble 20/4/4, 20 frames, the bonus coins; the player is
 * set to ride a Bullet Bill on the next move (GwPlayer +1 status 5). After the roll (MP4 roll.c OrbRollDone, before
 * player.c walks) the move is the Bullet Bill's own (player.s PlayerTurn: mbev_CapKillerMoveCall instead of the
 * walk): the rider jumps on (30 frames, sound 0x419, a dust cloud), it shakes and fires off (0x422) and flies the
 * roll space to space on a curve through the next spaces (20 units a frame, random way at forks, passing every
 * event by), rumbling every 20 frames. Each rival on the start space is blown away (mbev_CapPlayerMoveIdleCreate),
 * each rival it passes hops (mbev_CapPlayerMoveHitCreate); each of them loses up to 20 coins to the rider (sound
 * 0x423). At the end it is gone in a dust cloud (0x40F), the rider hops onto the last space (next to whoever is on
 * it) and shows the coins taken. MP4's walk then only lands the player there (one step on the spot). */

static BOOL orb6KillerOn[4];
static s16 orb6KillerLand[4];
static s16 orb6KillerLinkNum[4];
static s16 orb6KillerLink0[4];

/* mbev_CapHermiteGetV(t, p0, p1, p2, p3, out): from p1 to p2; the tangents are half of (p2 - p1) + (p1 - p0) and of
   (p2 - p1) + (p3 - p2), or p2 - p1 where the points meet (MP6 compares p1 with p3 for the second, kept) */
static float Orb6HermiteGet(float t, float p0, float p1, float p2, float p3)
{
    float d = p2 - p1;
    float m1 = (p1 == p2) ? d : 0.5f * (d + (p1 - p0));
    float m2 = (p1 == p3) ? d : 0.5f * (d + (p3 - p2));
    float t2 = t * t;
    float t3 = t * t2;
    float h01 = 3.0f * t2 - t3 - t3;

    return (1.0f - h01) * p1 + h01 * p2 + (t - t2 - t2 + t3) * m1 + (t3 - t2) * m2;
}

static void Orb6HermiteGetV(float t, Vec *p, Vec *out)
{
    out->x = Orb6HermiteGet(t, p[0].x, p[1].x, p[2].x, p[3].x);
    out->y = Orb6HermiteGet(t, p[0].y, p[1].y, p[2].y, p[3].y);
    out->z = Orb6HermiteGet(t, p[0].z, p[1].z, p[2].z, p[3].z);
}

/* mbev_CapMasuLinkNextGet / NextRandomGet: the first / a random way on from a space (the ways player.c's
   ExecJunction offers), its position; -1 at a dead end */
static s32 Orb6KillerLinkNext(s32 player, s32 space, Vec *pos, BOOL random)
{
    BoardSpace *sp;
    s16 list[16];
    u32 flag;
    s32 num = 0;
    s32 i;

    if (space <= 0 || (sp = BoardSpaceGet(0, space)) == NULL) {
        return -1;
    }
    for (i = 0; i < sp->link_cnt && num < 16; i++) {
        flag = BoardSpaceFlagGet(0, sp->link[i]);
        if (!(flag & 0x06000000) && (!(flag & 0x20000000) || BoardPlayerSizeGet(player) == 1)) {
            list[num++] = sp->link[i];
        }
    }
    if (num <= 0) {
        return -1;
    }
    i = (random && num > 1) ? BoardRandMod(num) : 0;
    if (pos != NULL) {
        BoardSpacePosGet(0, list[i], pos);
    }
    return list[i];
}

/* mbev_CapEffDustCloudAdd: a standing ring of 32 dark puff pairs (as MP7) and 32 more pairs at random around */
static void Orb6DustCloudAdd(ORB7EFF *eff, Vec *at)
{
    Vec pos;
    Vec vel;
    Vec dir;
    Vec p;
    GXColor c;
    float a;
    float r;
    float sp;
    float g;
    float step;
    float off;
    float rotSpeed;
    float scale;
    s32 pass;
    s32 i;

    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < 32; i++) {
            if (pass == 0) {
                a = 11.25f * i;
                r = 0.75f * (100.0f * (0.5f * Orb6Rand()));
                pos.x = at->x + r * cosd(a);
                pos.y = 100.0f + (at->y + r * sind(a));
                pos.z = 50.0f + at->z;
            }
            else {
                a = 360.0f * Orb6Rand();
                r = 0.33f * (100.0f * (0.5f * Orb6Rand()));
                pos.x = at->x + 1.25f * (100.0f * (-0.5f + Orb6Rand()));
                pos.y = at->y + 1.25f * (100.0f * (-0.5f + Orb6Rand()));
                pos.z = at->z + 50.0f * Orb6Rand();
            }
            sp = 100.0f * (0.005f + 0.04f * Orb6Rand());
            vel.x = sp * cosd(a);
            vel.y = sp * sind(a);
            vel.z = 0.0f;
            g = Orb6Rand();
            c.r = c.g = c.b = (u8)(32.0f + 32.0f * g);
            c.a = (u8)(128.0f + 63.0f * Orb6Rand());
            step = 0.33f + 0.66f * Orb6Rand();
            off = 100.0f * (0.5f + 0.5f * Orb6Rand());
            rotSpeed = -0.5f + Orb6Rand();
            scale = 100.0f * (1.5f + 0.5f * Orb6Rand());
            dir.x = vel.z;
            dir.y = 0.0f;
            dir.z = vel.x;
            if (VECMag(&dir) > 0.0f) {
                VECNormalize(&dir, &dir);
            }
            off *= 0.5f;
            p.x = pos.x + dir.x * off;
            p.y = pos.y + dir.y * off;
            p.z = pos.z + dir.z * off;
            Orb7ExplodeEffAdd(eff, &p, &vel, &c, scale, rotSpeed, step);
            p.x = pos.x - dir.x * off;
            p.y = pos.y - dir.y * off;
            p.z = pos.z - dir.z * off;
            Orb7ExplodeEffAdd(eff, &p, &vel, &c, scale, -rotSpeed, step);
        }
    }
}

/* mbev_CapEffExplodeKillerAdd: a pair of puffs, half 'offset' to each side of the way they go */
static void Orb6ExplodeKillerAdd(ORB7EFF *eff, Vec *pos, Vec *vel, float scale, float rotSpeed, float offset, float step,
    GXColor *color)
{
    Vec dir;
    Vec p;
    float h = 0.5f * offset;

    dir.x = vel->z;
    dir.y = 0.0f;
    dir.z = vel->x;
    if (VECMag(&dir) > 0.0f) {
        VECNormalize(&dir, &dir);
    }
    p.x = pos->x + dir.x * h;
    p.y = pos->y + dir.y * h;
    p.z = pos->z + dir.z * h;
    Orb7ExplodeEffAdd(eff, &p, vel, color, scale, rotSpeed, step);
    p.x = pos->x - dir.x * h;
    p.y = pos->y - dir.y * h;
    p.z = pos->z - dir.z * h;
    Orb7ExplodeEffAdd(eff, &p, vel, color, scale, -rotSpeed, step);
}

/* the way a Bullet Bill turned 'rot' points: (sin(180 + y) cos x, sin x, cos(180 + y) cos x), backwards */
static void Orb6KillerBackDir(float rx, float ry, float speed, Vec *out)
{
    out->x = speed * sind(180.0f + ry) * cosd(rx);
    out->y = speed * sind(rx);
    out->z = speed * cosd(180.0f + ry) * cosd(rx);
}

/* ev_CapEffKillerDustCreate: a smoke puff pair 180 behind it, blown back at 5-10 */
static void Orb6KillerDust(ORB7EFF *exhaust, Vec *pos, Vec *rot)
{
    Mtx m;
    Vec p;
    Vec vel;
    GXColor c;
    float g;

    mtxRot(m, rot->x, rot->y, rot->z);
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = -180.0f;
    MTXMultVec(m, &p, &p);
    VECAdd(pos, &p, &p);
    Orb6KillerBackDir(rot->x, rot->y, 10.0f * (0.5f + 0.5f * Orb6Rand()), &vel);
    g = Orb6Rand();
    c.r = c.g = c.b = (u8)(32.0f + 32.0f * g);
    c.a = (u8)(192.0f + 63.0f * Orb6Rand());
    Orb6ExplodeKillerAdd(exhaust, &p, &vel, 100.0f * (1.0f + 0.5f * Orb6Rand()), -0.5f + Orb6Rand(),
        100.0f * (0.25f + 0.25f * Orb6Rand()), 0.5f + 0.25f * Orb6Rand(), &c);
}

/* ev_CapEffKillerExplodeCreate: 'num' smoke puffs in a ring across its way (7.5 out, size 200) */
static void Orb6KillerExplode(ORB7EFF *exhaust, Vec *pos, Vec *rot, s32 num)
{
    Mtx m;
    Vec vel;
    GXColor c;
    float a;
    float k;
    s32 g;
    s32 i;

    mtxRot(m, rot->x, rot->y, rot->z);
    for (i = 0; i < num; i++) {
        a = (360.0f / num) * i;
        k = 0.9f + 0.1f * Orb6Rand();
        vel.x = 0.075f * (100.0f * sind(a)) * k;
        k = 0.9f + 0.1f * Orb6Rand();
        vel.y = 0.075f * (100.0f * cosd(a)) * k;
        vel.z = 0.0f;
        MTXMultVec(m, &vel, &vel);
        g = (s32)(63.0f * Orb6Rand());
        c.r = c.g = c.b = (u8)(g + 0x20);
        c.a = (u8)(192.0f + 63.0f * Orb6Rand());
        Orb7ExplodeEffAdd(exhaust, pos, &vel, &c, 200.0f, 0.1f, 0.33f);
    }
}

/* ev_CapEffKillerBoostCreate: a bright spark blown back at 30-45 */
static void Orb6KillerBoost(ORB7EFF *boost, Vec *pos, Vec *rot)
{
    Vec p;
    Vec vel;
    GXColor c;
    float speed;
    float rx;
    float ry;

    p.x = pos->x + 50.0f * (-0.5f + Orb6Rand());
    p.y = pos->y + 50.0f * (-0.5f + Orb6Rand());
    p.z = pos->z + 50.0f * (-0.5f + Orb6Rand());
    speed = 30.0f * (1.0f + 0.5f * Orb6Rand());
    rx = rot->x + 50.0f * (-0.5f + Orb6Rand());
    ry = rot->y + 50.0f * (-0.5f + Orb6Rand());
    Orb6KillerBackDir(rx, ry, speed, &vel);
    c.r = (u8)(64.0f + 192.0f * Orb6Rand());
    c.g = (u8)(64.0f + 192.0f * Orb6Rand());
    c.b = (u8)(64.0f + 192.0f * Orb6Rand());
    c.a = (u8)(128.0f + 64.0f * Orb6Rand());
    Orb6BoostEffAdd(boost, &p, &vel, 50.0f * (1.0f + 0.5f * Orb6Rand()), 2.0f * (-0.5f + Orb6Rand()),
        (s32)(60.0f * (1.0f + 0.5f * Orb6Rand())), &c);
}

/* mbev_CapPlayerMoveIdleCreate(player, wait): blown away. Start move 9; over 60 frames up 1000 and off (four times
   their distance from the space's middle), turning 720 * (-1..1); hidden 'wait' frames; then from 1000 over where
   they stood they drop back (80 up, 6.5333 down) onto the space and land with move 6. Counted done once flying (as
   mbev_CapPlayerMoveObjCheck: state 1 and on) */
typedef struct orb6_fling {
    s32 player;
    s32 state;
    s32 t;
    s32 wait;
    float spin;
    float vy;
    Vec start;
    Vec top;
    Vec far;
    Vec rot;
} ORB6FLING;

static OMOBJ *orb6FlingObj[4];

static void Orb6FlingUpdate(OMOBJ *obj)
{
    ORB6FLING *w = obj->data;
    float t;
    Vec p;

    if (!BoardIsKill() && orb6FlingObj[w->player & 3] == obj) {
        switch (w->state) {
            case 1:
                t = ++w->t / 60.0f;
                Orb6BezierGet(&w->start, &w->top, &w->far, t, &p);
                BoardPlayerPosSetV(w->player, &p);
                BoardPlayerRotSet(w->player, w->rot.x, w->rot.y + 720.0f * t * w->spin, w->rot.z);
                if (t >= 1.0f) {
                    BoardModelVisibilitySet(BoardPlayerModelGet(w->player), 0); /* mbPlayerDispSet */
                    w->state = 2;
                    w->t = 0;
                }
                break;
            case 2:
                if (++w->t >= w->wait) {
                    p = w->top;
                    BoardPlayerPosSetV(w->player, &p);
                    BoardPlayerRotSetV(w->player, &w->rot);
                    BoardModelVisibilitySet(BoardPlayerModelGet(w->player), 1);
                    w->vy = 80.0f;
                    w->state = 0;
                    w->t = 0;
                }
                break;
            case 0:
                BoardPlayerPosGet(w->player, &p);
                p.y += w->vy;
                w->vy -= 6.5333333f;
                BoardSpacePosGet(0, GWPlayer[w->player].space_curr, &w->far);
                if (p.y <= w->far.y) {
                    p.y = w->far.y;
                    w->state = 4;
                    BoardPlayerMotionShiftSet(w->player, Orb6StdMotion(w->player, 6), 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                }
                BoardPlayerPosSetV(w->player, &p);
                break;
        }
    }
    if (BoardIsKill() || w->state == 4 || orb6FlingObj[w->player & 3] != obj) {
        if (orb6FlingObj[w->player & 3] == obj) {
            orb6FlingObj[w->player & 3] = NULL;
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
    }
}

static void Orb6FlingCreate(s32 player, s32 wait)
{
    OMOBJ *obj = omAddObjEx(boardObjMan, -0x8000, 0, 0, -1, Orb6FlingUpdate);
    ORB6FLING *w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6FLING), HU_MEMNUM_OVL);
    Vec masu;
    Vec d;

    memset(w, 0, sizeof(ORB6FLING));
    obj->data = w;
    orb6FlingObj[player & 3] = obj;
    w->player = player;
    w->state = 1;
    w->wait = wait;
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &masu);
    BoardPlayerPosGet(player, &w->start);
    w->top = w->start;
    w->top.y += 1000.0f;
    VECSubtract(&w->start, &masu, &d);
    VECScale(&d, &d, 4.0f);
    VECAdd(&w->top, &d, &w->far);
    w->spin = 2.0f * (-0.5f + Orb6Rand());
    BoardPlayerRotGet(player, &w->rot);
    BoardPlayerMotionStart(player, Orb6StdMotion(player, 9), 0);
}

static BOOL Orb6FlingDone(s32 player)
{
    OMOBJ *obj = orb6FlingObj[player & 3];

    return obj == NULL || ((ORB6FLING *)obj->data)->state >= 1;
}

/* a rival hit by the Bullet Bill: sound 0x423, their "ouch", rumble on both, up to 20 coins to the rider */
static s32 Orb6KillerHit(s32 rider, s32 victim, BOOL fling)
{
    s32 coins = 20;
    Vec p;

    if (fling) {
        Orb6FlingCreate(victim, 12);
    }
    HuAudMp6FXPlay(0x423);
    if (!fling) {
        Orb6PlayerMoveHitCreate(victim, TRUE);
    }
    CharFXPlay(GWPlayer[victim].character, 0x123); /* MP6 CharFXPlay 0x246, MP4's "ouch" */
    omVibrate(victim, 20, 7, 3);
    omVibrate(rider, 20, 7, 3);
    if (BoardPlayerCoinsGet(victim) < coins) {
        coins = BoardPlayerCoinsGet(victim);
    }
    if (coins <= 0) {
        return 0;
    }
    BoardPlayerPosGet(victim, &p);
    p.y += 250.0f;
    Orb6CoinDispCreate(&p, -coins); /* mbCoinDispCapsuleCreate */
    Orb6CoinAddDispExec(victim, -coins, 0, 1);
    Orb6CoinAddDispExec(rider, coins, 0, 1);
    return coins;
}

/* the rider's seat on the Bullet Bill: (0, 60, -75) turned with it */
static void Orb6KillerSeat(s16 mdl, Vec *bpos, s32 player)
{
    Mtx m;
    Vec rot;
    Vec p;

    BoardModelRotGet(mdl, &rot);
    mtxRot(m, rot.x, rot.y, rot.z);
    p.x = 0.0f;
    p.y = 60.0f;
    p.z = -75.0f;
    MTXMultVec(m, &p, &p);
    VECAdd(bpos, &p, &p);
    BoardPlayerPosSetV(player, &p);
    BoardPlayerRotSetV(player, &rot);
}

/* killerOfsTbl: where the rider lands on the last space, the first not within 95 of someone else */
static const Vec orb6KillerOfsTbl[9] = {
    { 0.0f, 0.0f, 0.0f }, { 80.0f, 0.0f, 80.0f }, { -80.0f, 0.0f, 80.0f }, { 80.0f, 0.0f, -80.0f },
    { -80.0f, 0.0f, -80.0f }, { 100.0f, 0.0f, 0.0f }, { -100.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 100.0f },
    { 0.0f, 0.0f, -100.0f },
};

/* mbev_CapKillerMove: the whole move; returns the space it ends on */
/* mbMasuDispCheck: a space the walk counts, by MP4 player.c's own rule (BoardPlayerTurnMoveExec: types 0, 8 star,
   10 do not count unless a pipe 0x20000000), so the landing step there counts the same space */
static BOOL Orb6KillerCounts(s32 space)
{
    s32 type = BoardSpaceTypeGet(0, space);

    if ((type == 0 || type == 8 || type == 10) && !(BoardSpaceFlagGet(0, space) & 0x20000000)) {
        return FALSE;
    }
    return TRUE;
}

static s32 Orb6KillerMove(s32 player)
{
    ORB7EFF *exhaust = Orb7ExhaustEffCreate();
    ORB7EFF *boost = Orb6BoostEffCreate();
    s16 mdl;
    s32 motRide;
    s32 node[4];
    Vec pt[4];
    BOOL hit[4];
    s32 start;
    s32 left;
    s32 total = 0;
    s32 burst;
    s32 tick;
    s32 from;
    s32 to;
    s32 n;
    s32 lim;
    s32 i;
    s32 j;
    float t;
    float k;
    float s;
    float dist;
    Mtx m;
    Vec ppos0;
    Vec prot0;
    Vec bpos;
    Vec brot;
    Vec brotTo;
    Vec brot0;
    Vec bscale;
    Vec seat;
    Vec d;
    Vec p;
    Vec q;
    Vec h1;

    Orb6BoostEffBlendModeSet(boost, 1);
    BoardPlayerPosGet(player, &ppos0);
    BoardPlayerRotGet(player, &prot0);
    start = GWPlayer[player].space_curr;
    for (i = 0; i < 4; i++) {
        hit[i] = FALSE;
    }
    mdl = Orb6ObjCreate(0xD0000, FALSE); /* capsulechar0 0: the Bullet Bill */
    BoardModelLayerSet(mdl, 5);
    BoardModelVisibilitySet(mdl, 0);
    motRide = Orb6PlayerMotionCreate(player, 0x930043, -1);
    for (i = 0; i < 4; i++) {
        node[i] = GWPlayer[player].space_curr;
        BoardSpacePosGet(0, node[i], &pt[i]);
        pt[i].y += 120.0f;
    }
    node[2] = Orb6KillerLinkNext(player, node[1], &pt[2], TRUE);
    pt[2].y += 120.0f;
    node[3] = Orb6KillerLinkNext(player, node[2], &pt[3], TRUE);
    pt[3].y += 120.0f;
    left = GWPlayer[player].roll; /* mbDiceResultGet */
    BoardStatusShowSetAll(1); /* mbev_CapStatusDispSetAll(1, 0) */
    /* the way it points at the start */
    Orb6HermiteGetV(0.0f, pt, &bpos);
    Orb6HermiteGetV(1.0f, pt, &h1);
    VECSubtract(&h1, &bpos, &d);
    if (VECMag(&d) > 0.0f) {
        VECNormalize(&d, &d);
    }
    k = sqrtf(d.x * d.x + d.z * d.z);
    brot.x = atan2d(-d.y, k);
    brot.y = atan2d(d.x, d.z);
    brot.z = 0.0f;
    brotTo = brot;
    mtxRot(m, -brot.x, brot.y, brot.z);
    seat.x = 0.0f;
    seat.y = 60.0f;
    seat.z = -75.0f;
    MTXMultVec(m, &seat, &seat);
    VECAdd(&bpos, &seat, &seat);
    /* the rider jumps on */
    BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 4), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    for (i = 0; i < 30; i++) {
        t = i / 30.0f;
        VECSubtract(&seat, &ppos0, &d);
        VECScale(&d, &d, t);
        VECAdd(&ppos0, &d, &p);
        p.y += 200.0 * sind(180.0f * t);
        q.x = Orb7AngleSumLerp(t, prot0.x, brotTo.x);
        q.y = Orb7AngleSumLerp(t, prot0.y, brotTo.y);
        q.z = Orb7AngleSumLerp(t, prot0.z, brotTo.z);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &q);
        if (i == 15) {
            mtxRot(m, brot.x, brot.y, brot.z);
            q.x = 0.0f;
            q.y = 0.0f;
            q.z = -75.0f;
            MTXMultVec(m, &q, &q);
            VECAdd(&bpos, &q, &q);
            q.z += 50.0f;
            Orb6DustCloudAdd(exhaust, &q);
            HuAudMp6FXPlay(0x419);
            BoardModelPosSetV(mdl, &bpos);
            BoardModelRotSetV(mdl, &brot);
            BoardModelScaleSet(mdl, 0.0f, 0.0f, 0.0f);
            BoardModelVisibilitySet(mdl, 1);
            for (j = 0; j < 4; j++) {
                if (j != player && GWPlayer[j].space_curr == start) {
                    hit[j] = TRUE;
                    total += Orb6KillerHit(player, j, TRUE);
                }
            }
            BoardPlayerMotionShiftSet(player, motRide, 0.0f, 8.0f, HU3D_MOTATTR_NONE);
        }
        else if (i > 15) {
            k = (i - 15) / 10.0f;
            if (k > 1.0f) {
                k = 1.0f;
            }
            s = k + 0.25 * sind(180.0f * k);
            BoardModelScaleSet(mdl, s, s, s);
        }
        HuPrcVSleep();
    }
    /* it shakes */
    for (i = 0; i < 45; i++) {
        t = i / 45.0f;
        BoardModelPosSetV(mdl, &bpos);
        BoardModelRotSet(mdl, brot.x, brot.y + 30.0 * sind(540.0f * t), brot.z);
        Orb6KillerSeat(mdl, &bpos, player);
        for (j = 0; j < 3; j++) {
            q.x = brot.x;
            q.y = brot.y + 30.0 * sind(360.0f * t);
            q.z = brot.z;
            Orb6KillerDust(exhaust, &bpos, &q);
        }
        HuPrcVSleep();
    }
    BoardModelRotSet(mdl, -brot.x, brot.y, brot.z);
    BoardModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    /* it squashes */
    for (i = 0; i < 30; i++) {
        t = i / 60.0f;
        BoardModelPosSetV(mdl, &bpos);
        BoardModelRotSet(mdl, brot.x + 30.0 * sind(180.0f * t), brot.y, brot.z);
        k = 0.2 * sind(180.0f * t);
        BoardModelScaleSet(mdl, 1.0f + k, 1.0f + k, 1.0f - k);
        Orb6KillerSeat(mdl, &bpos, player);
        HuPrcVSleep();
    }
    /* and fires off */
    mtxRot(m, brot.x, brot.y, brot.z);
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = -120.0f;
    MTXMultVec(m, &q, &q);
    VECAdd(&bpos, &q, &q);
    Orb6KillerExplode(exhaust, &q, &brot, 32);
    for (i = 0; i < 32; i++) {
        Orb6KillerBoost(boost, &q, &brot);
    }
    burst = 12;
    BoardModelRotGet(mdl, &p);
    brot.x = Orb7AngleSumLerp(0.5f, brot.x, p.x);
    brot.y = Orb7AngleSumLerp(0.5f, brot.y, p.y);
    brot.z = Orb7AngleSumLerp(0.5f, brot.z, p.z);
    BoardModelScaleGet(mdl, &bscale);
    HuAudMp6FXPlay(0x422);
    tick = 0;
    do {
        from = node[1];
        to = node[2];
        if (++tick % 20 == 1) {
            omVibrate(player, 20, 4, 4);
        }
        if (to <= 0 || Orb6KillerLinkNext(player, to, NULL, FALSE) <= 0) {
            break;
        }
        VECSubtract(&pt[2], &pt[1], &d);
        dist = VECMag(&d);
        if (dist != 0.0f) {
            VECNormalize(&d, &d);
        }
        brot0 = brot;
        k = sqrtf(d.x * d.x + d.z * d.z);
        brotTo.x = atan2d(-d.y, k);
        brotTo.y = atan2d(d.x, d.z);
        brotTo.z = 0.0f;
        n = (s32)(dist / 20.0f);
        lim = (n > 20) ? 20 : n;
        for (i = 1; i <= n; i++) {
            t = (float)i / n;
            Orb6HermiteGetV(t, pt, &bpos);
            k = (lim > 0) ? (float)i / lim : 1.0f;
            if (k > 1.0f) {
                k = 1.0f;
            }
            brot.x = Orb7AngleSumLerp(k, brot0.x, brotTo.x);
            brot.y = Orb7AngleSumLerp(k, brot0.y, brotTo.y);
            brot.z = 0.0f;
            bscale.x = (bscale.x > 1.0f) ? bscale.x - 0.01f : 1.0f;
            bscale.y = (bscale.y > 1.0f) ? bscale.y - 0.01f : 1.0f;
            bscale.z = (bscale.z < 1.0f) ? bscale.z + 0.01f : 1.0f;
            BoardModelPosSetV(mdl, &bpos);
            BoardModelRotSetV(mdl, &brot);
            BoardModelScaleSetV(mdl, &bscale);
            Orb6KillerSeat(mdl, &bpos, player);
            if (i & 1) {
                Orb6KillerDust(exhaust, &bpos, &brot);
            }
            if (--burst > 0) {
                mtxRot(m, brot.x, brot.y, brot.z);
                q.x = 0.0f;
                q.y = 0.0f;
                q.z = -120.0f;
                MTXMultVec(m, &q, &q);
                VECAdd(&bpos, &q, &q);
                for (j = 0; j < 16; j++) {
                    Orb6KillerBoost(boost, &q, &brot);
                }
            }
            HuPrcVSleep();
        }
        if (Orb6KillerCounts(to)) {
            HuAudFXPlay(0x301); /* MP6 HuAudFXPlay(0x3EE): the count */
        }
        for (j = 0; j < 4; j++) {
            if (j != player && !hit[j] && GWPlayer[j].space_curr == to) {
                hit[j] = TRUE;
                total += Orb6KillerHit(player, j, FALSE);
            }
        }
        GWPlayer[player].space_prev = to;
        GWPlayer[player].space_curr = to;
        if (Orb6KillerCounts(to)) { /* mbMasuDispCheck */
            if (--GWPlayer[player].roll < 0) {
                GWPlayer[player].roll = 0;
            }
            left--;
        }
        for (i = 0; i < 3; i++) {
            node[i] = node[i + 1];
            pt[i] = pt[i + 1];
        }
        node[3] = Orb6KillerLinkNext(player, node[2], &pt[3], TRUE);
        pt[3].y += 120.0f;
    } while (left > 0);
    /* gone: the rider hops onto the space */
    BoardModelVisibilitySet(mdl, 0);
    BoardModelPosGet(mdl, &q);
    Orb6DustCloudAdd(exhaust, &q);
    HuAudMp6FXPlay(0x40F);
    BoardPlayerMotionShiftSet(player, Orb6StdMotion(player, 4), 0.0f, 8.0f, HU3D_MOTATTR_NONE);
    BoardPlayerPosGet(player, &ppos0);
    for (i = 0; i < 9; i++) {
        BoardSpacePosGet(0, GWPlayer[player].space_curr, &seat);
        VECAdd(&seat, &orb6KillerOfsTbl[i], &seat);
        for (j = 0; j < 4; j++) {
            if (j == player) {
                continue;
            }
            BoardPlayerPosGet(j, &p);
            VECSubtract(&seat, &p, &p);
            if (VECMag(&p) < 95.0f) {
                break;
            }
        }
        if (j >= 4) {
            break;
        }
    }
    BoardPlayerRotGet(player, &prot0);
    for (i = 0; i < 30; i++) {
        t = i / 30.0f;
        VECSubtract(&seat, &ppos0, &d);
        VECScale(&d, &d, t);
        VECAdd(&ppos0, &d, &p);
        p.y += 2.0 * (100.0 * sind(180.0f * t));
        q.x = Orb7AngleSumLerp(t, prot0.x, 0.0f);
        q.y = Orb7AngleSumLerp(t, prot0.y, 0.0f);
        q.z = Orb7AngleSumLerp(t, prot0.z, 0.0f);
        BoardPlayerPosSetV(player, &p);
        BoardPlayerRotSetV(player, &q);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &seat);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP); /* mbPlayerMotIdleSet */
    BoardCameraMotionWait(); /* mbCameraMoveWait */
    HuPrcSleep(60);
    if (total > 0) {
        Orb6CapCoinDisp(player, total, TRUE, TRUE); /* mbev_CapCoinDisp(player, total, 1, 1) */
    }
    for (i = 0; i < 900; i++) {
        for (j = 0; j < 4; j++) {
            if (!Orb6PlayerMoveDone(j) || !Orb6FlingDone(j)) {
                break;
            }
        }
        if (j >= 4) {
            break;
        }
        HuPrcVSleep();
    }
    Orb6PlayerIdleWait();
    /* onto the middle of the space (mbPlayerMoveExec, 30 frames) and turned to the front (15) */
    BoardSpacePosGet(0, GWPlayer[player].space_curr, &seat);
    BoardPlayerPosGet(player, &p);
    VECSubtract(&seat, &p, &d);
    if (VECMag(&d) > 25.0f) {
        BoardPlayerPosLerpStart(player, &p, &seat, 30);
        for (i = 0; i < 600 && GWPlayer[player].moving; i++) {
            HuPrcVSleep();
        }
        BoardPlayerIdleSet(player);
        Orb6PlayerRotateStart(player, 0.0f, 15);
        HuPrcSleep(15);
    }
    BoardPlayerPosSetV(player, &seat);
    /* ev_CapWorkClose */
    BoardModelKill(mdl);
    BoardPlayerMotionKill(player, motRide);
    for (i = 0; i < 4; i++) {
        orb6FlingObj[i] = NULL; /* mbev_CapPlayerMoveObjKill */
    }
    for (i = 0; i < 900 && (Orb7ExplodeEffAnimGet(exhaust) > 0); i++) {
        HuPrcVSleep();
    }
    Orb7ExplodeEffKill(exhaust);
    Orb6BoostEffKill(boost);
    return GWPlayer[player].space_curr;
}

/* mbev_CapKiller: the use scene */
static void Orb6Killer(s32 player, s32 orb)
{
    s32 i;

    BoardCameraMotionWait(); /* mbev_CapWait */
    Orb6UseEffCreate(player, orb);
    omVibrate(player, 20, 4, 4);
    HuPrcSleep(20);
    Orb6BonusCoinStart(player, orb, 1); /* mbev_CapRandomBonusCoin(player, orb, 1) */
    for (i = 0; i < 900 && Orb6UseEffModeGet(player) >= 0; i++) {
        HuPrcVSleep();
    }
    orb6KillerOn[player & 3] = TRUE; /* GwPlayer +1 status 5 */
}

/* orbuse.c OrbRollDone (MP4 roll.c, after the roll): the Bullet Bill flies the move. player.c then walks one step on
   the spot (the space links to itself for that step) and lands; Orb6KillerLandStep puts the links back. */
BOOL Orb6KillerMoveExec(s32 player)
{
    BoardSpace *sp;
    s32 space;

    if (!orb6KillerOn[player & 3]) {
        return FALSE;
    }
    orb6KillerOn[player & 3] = FALSE;
    if (GWPlayer[player].roll <= 0) {
        return FALSE;
    }
    BoardCameraMoveSet(1);
    BoardCameraTargetPlayerSet(player);
    space = Orb6KillerMove(player);
    sp = BoardSpaceGet(0, space);
    if (sp == NULL) {
        return TRUE;
    }
    orb6KillerLand[player & 3] = space;
    orb6KillerLinkNum[player & 3] = sp->link_cnt;
    orb6KillerLink0[player & 3] = sp->link[0];
    sp->link_cnt = 1;
    sp->link[0] = space;
    GWPlayer[player].space_prev = space;
    GWPlayer[player].space_curr = space;
    GWPlayer[player].roll = 1;
    return TRUE;
}

/* orbuse.c OrbWalkExec: TRUE on the landing step after a Bullet Bill flight (nothing on the way runs) */
BOOL Orb6KillerLandStep(s32 player, s32 space)
{
    BoardSpace *sp;

    if (orb6KillerLand[player & 3] <= 0 || orb6KillerLand[player & 3] != space) {
        return FALSE;
    }
    sp = BoardSpaceGet(0, space);
    if (sp != NULL) {
        sp->link_cnt = orb6KillerLinkNum[player & 3];
        sp->link[0] = orb6KillerLink0[player & 3];
    }
    orb6KillerLand[player & 3] = 0;
    return TRUE;
}


static void (*Orb6MasuFuncGet(s32 orb))(ORB6EVWORK *)
{
    switch (orb) {
        case ORB6_SPINY:
            return Orb6Togezo;
        case ORB6_GOOMBA:
            return Orb6Kuribo;
        case ORB6_PIRANHA_PLANT:
            return Orb6Pakkun;
        case ORB6_KLEPTO:
            return Orb6Jango;
        case ORB6_TOADY:
            return Orb6Kokamekku;
        case ORB6_KAMEK:
            return Orb6Kamekku;
        case ORB6_MR_BLIZZARD:
            return Orb6Throwman;
        default:
            return NULL;
    }
}

/* mbev_CapCall for a rival's Space Orb (orbuse.c OrbLandExec): TRUE when its scene ran */
BOOL Orb6MasuExec(s32 lander, s32 owner, s32 orb)
{
    void (*func)(ORB6EVWORK *) = Orb6MasuFuncGet(orb);
    ORB6EVWORK ev;
    Vec offset;

    if (func == NULL || lander < 0 || lander > 3 || owner < 0 || owner > 3) {
        return FALSE;
    }
    ev.lander = lander;
    ev.owner = owner;
    ev.orb = orb;
    ev.space = GWPlayer[lander].space_curr;
    omVibrate(lander, 20, 4, 4);
    HuAudMp6FXPlay(0x40B);
    Orb6EffOpenCreate(ev.space);
    BoardCameraMoveSet(1); /* mbCameraPlayerViewSet(player, 0) */
    BoardCameraTargetPlayerSet(lander);
    BoardStatusShowSetAll(1); /* ev_CapsuleData +0xC = 1: mbev_CapStatusDispSetAll(1, 0) */
    Orb6PlayerRotateStart(lander, 0.0f, 15);
    func(&ev);
    BoardStatusShowSetAll(1);
    /* mbev_CapCameraViewSet: back on the lander */
    offset.x = 0.0f;
    offset.y = 100.0f;
    offset.z = 0.0f;
    BoardCameraMotionStartEx(BoardPlayerModelGet(lander), NULL, &offset, -1.0f, -1.0f, 15);
    BoardCameraMotionWait();
    BoardCameraTargetPlayerSet(lander);
    return TRUE;
}

/* ---- use ---------------------------------------------------------------------------------------------- */

/* the orbs whose MP6 scene is in so far; the others are left out of MP6 Orb Huts and Orb Spaces until they are */
BOOL Orb6Ported(s32 orb)
{
    switch (orb) {
        case ORB6_MUSHROOM:
        case ORB6_SUPER_SHROOM:
        case ORB6_SLUGGISH_SHROOM:
        case ORB6_METAL_MUSHROOM:
        case ORB6_CURSED_MUSHROOM:
        case ORB6_SPINY:
        case ORB6_GOOMBA:
        case ORB6_PIRANHA_PLANT:
        case ORB6_KLEPTO:
        case ORB6_TOADY:
        case ORB6_KAMEK:
        case ORB6_MR_BLIZZARD:
        case ORB6_PODOBOO:
        case ORB6_ZAP:
        case ORB6_THWOMP:
        case ORB6_TWEESTER:
        case ORB6_BOBOMB:
        case ORB6_KOOPA_TROOPA:
        case ORB6_FLUTTER:
        case ORB6_WARP_PIPE:
        case ORB6_BULLET_BILL:
            return TRUE;
        default:
            return FALSE;
    }
}

/* orbuse.c OrbUseExec under the MP6 rule: TRUE when used */
BOOL Orb6UseExec(s32 player, s32 orb)
{
    switch (orb) {
        case ORB6_MUSHROOM:
        case ORB6_SUPER_SHROOM:
        case ORB6_SLUGGISH_SHROOM:
        case ORB6_METAL_MUSHROOM:
        case ORB6_CURSED_MUSHROOM:
            Orb6Kinoko(player, orb);
            return TRUE;
        case ORB6_FLUTTER:
            Orb6Hanachan(player, orb);
            return TRUE;
        case ORB6_WARP_PIPE:
            Orb6Dokan(player, orb);
            return TRUE;
        case ORB6_BULLET_BILL:
            Orb6Killer(player, orb);
            return TRUE;
        default:
            return FALSE;
    }
}

/* mbCoinAddProcExec(player, coins, signHint, instantF): the MP6 boards' own (the number over the player), else the plain
   counter */
static s32 Orb6CoinAddProcExec(s32 player, s32 coins, s32 signHint, s32 instantF)
{
    if (orb6RtHooks != NULL && orb6RtHooks->coinAddProcExec != NULL) {
        return orb6RtHooks->coinAddProcExec(player, coins, signHint, instantF);
    }
    return Orb6CoinAddDispExec(player, coins, 0, instantF);
}

/* ---- the Orb Hut (shopevent.s: mbev_ShopCreate / ExInit / BackMotCreate, ev_ShopOMExec, ev_ShopOpenSet, mbev_Shop,
 * ev_Shop, ev_ShopSelect), under the MP6 items rule on the MP6 boards ------------------------------------------------
 * The huts stand on the node-type-9 junctions (masu.s: passing one runs mbev_Shop). From the junction a chain of
 * word-0x20 nodes leads in: its last node is the hut (the model stands there, facing the node before it, the door),
 * the keeper 100 past the hut (30 higher at night). A one-node chain: the door is 100 in front of the hut.
 * ev_Shop: the stock (mbCapShopListGet = 3 picks, MP6 prices; one the buyer can't pay becomes a Mushroom, 64 random
 * swaps), last turn: "out of stock" (0x39000B); 5 coins or more: "Do you want to shop at the Orb hut?" (a CPU goes
 * in 70% of the time with room in its bag, unless it is saving: 20-24 coins with the Star 20 or fewer steps on or in
 * a team game, or the Star closer than its roll); else "strapped for cash" (0x390001). In: the stock floats in the
 * hut (shells at half size), the keeper (day Koopa capsuleshop 5 + 6/6/7, night Shy Guy 0 + 1/1/4, own light),
 * the hut opens (0x477), rumble 20/7/3, the buyer turns to the door (15 frames), status off, camera view 0
 * (-35 deg, 1600, 21 frames), walks the chain in, turns to the hut. A CPU buys the first orb it can pay. A human:
 * "Step into my Orb hut!", at night 3rd/4th also "It's a clearance sale!", then ev_ShopSelect (the panel
 * capsuleshop 12 flips in, hand 13, the orbs on camera 4 with coin x price under them, the descriptions slide by
 * 576, help "Choose / OK / Quit"); B leaves. Full bag: "You can't carry any more Orbs... Want to throw some away?"
 * (No: back to the orbs) and the MP6 ring (mbCapDelete, no quitting it). Paid, the orb comes down into the buyer,
 * happy move, "You bought a X Orb!" or "Throw out a X Orb and take a Y Orb?", the keeper bows (3), "Thanks for
 * shopping!". Out: the chain back, status on, the hut closes (0x478), camera view 2. Night lines are 0xE on. */
#define ORB6_SHOP_MAX 3
#define ORB6_SHOP_BACK_MAX 8
#define ORB6_SHOP_FILE(k) DATA_MAKE_NUM(DATADIR_W01, 300 + (k)) /* w8N 300 + k = MP6 capsuleshop.bin k */
#define ORB6_RT_FILE(k) DATA_MAKE_NUM(DATADIR_MP6RT, (k)) /* MP6 board.bin k */
#define ORB6_SHOP_WALK 20 /* mbPlayerWalkSpeedGet */

typedef struct orb6_shop {
    s16 mdl; /* +0x00 */
    s32 no; /* +0x04 */
    s32 entry; /* +0x08 the type-9 junction */
    s32 link; /* +0x0C its word-0x20 link */
    BOOL chain; /* +0x10 */
    s32 door; /* +0x14 the chain's node before the hut */
    BOOL motTbl; /* +0x20 */
    BOOL moving; /* +0x24 */
    BOOL open; /* +0x28 */
    s16 back[ORB6_SHOP_BACK_MAX]; /* +0x2C */
    s32 backType[ORB6_SHOP_BACK_MAX]; /* +0x4C */
    BOOL backShow[ORB6_SHOP_BACK_MAX]; /* +0x6C */
    Vec hutPos; /* +0x8C */
    Vec keeperPos; /* +0x98 */
    Vec doorPos; /* +0xA4 */
} ORB6SHOP;

typedef struct orb6_shop_item {
    s32 orb;
    s32 cost;
} ORB6SHOPITEM;

static OMOBJ *orb6ShopObj[ORB6_SHOP_MAX];
static s32 orb6ShopNum;
static BOOL orb6ShopEnable = TRUE;
static Orb6ShopHook orb6ShopExHook;

/* (angle, radius, 0) of the floating stock for 1, 2 or 3 orbs (ev_ShopCapsulePlayer) */
static const float orb6ShopCapPlayer[3][3][3] = { { { 0.0f, 0.0f, 0.0f } },
    { { 90.0f, 50.0f, 0.0f }, { -90.0f, 50.0f, 0.0f } },
    { { 0.0f, 0.0f, 0.0f }, { 90.0f, 50.0f, 0.0f }, { -90.0f, 50.0f, 0.0f } } };
/* the orbs on screen (ev_ShopCapsulePos), z = distance on camera 4 */
static const Vec orb6ShopCapPos[3][3] = { { { 288.0f, 170.0f, 1000.0f } },
    { { 214.0f, 170.0f, 1000.0f }, { 362.0f, 170.0f, 1000.0f } },
    { { 192.0f, 170.0f, 1000.0f }, { 288.0f, 170.0f, 1000.0f }, { 384.0f, 170.0f, 1000.0f } } };

static s32 Orb6ShopMasuType(s32 space)
{
    return (orb6RtHooks != NULL && orb6RtHooks->masuTypeGet != NULL) ? orb6RtHooks->masuTypeGet(space) : -1;
}

/* the MP6 node type of a space on an MP6 board, -1 elsewhere */
s32 Orb6MasuTypeGet(s32 space)
{
    return Orb6ShopMasuType(space);
}

/* mbMasuAttrFindLink: the first link whose node word has 'attr' (the MP6 links, before a board trims them) */
static s32 Orb6ShopAttrLink(s32 space, s32 attr)
{
    return (orb6RtHooks != NULL && orb6RtHooks->masuAttrFindLink != NULL) ? orb6RtHooks->masuAttrFindLink(space, attr) : -1;
}

static void Orb6ShopMasuPos(s32 space, Vec *pos)
{
    BoardSpacePosGet(0, space, pos);
}

static float Orb6ShopAngle(Vec *to, Vec *from)
{
    return atan2d(to->x - from->x, to->z - from->z);
}

static void Orb6ShopOMExec(OMOBJ *obj)
{
    ORB6SHOP *w = obj->data;
    s32 i;

    if (BoardIsKill() || orb6ShopObj[w->no] != obj) {
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, obj);
        return;
    }
    if (!w->moving || w->mdl == -1) {
        return;
    }
    if (w->open) {
        if (BoardModelMotionTimeGet(w->mdl) >= BoardModelMotionMaxTimeGet(w->mdl)) {
            w->moving = FALSE;
        }
        return;
    }
    if (w->motTbl) {
        if (BoardModelMotionTimeGet(w->mdl) >= BoardModelMotionMaxTimeGet(w->mdl)) {
            w->moving = FALSE;
        }
    }
    else if (BoardModelMotionTimeGet(w->mdl) <= 0.0f) {
        w->moving = FALSE;
    }
    if (!w->moving) {
        for (i = 0; i < ORB6_SHOP_BACK_MAX; i++) {
            if (w->back[i] != -1 && !w->backShow[i]) {
                BoardModelVisibilitySet(w->back[i], 0);
            }
        }
    }
}

static ORB6SHOP *Orb6ShopGet(s32 no)
{
    return (no >= 0 && no < ORB6_SHOP_MAX && orb6ShopObj[no] != NULL) ? orb6ShopObj[no]->data : NULL;
}

/* ev_ShopOpenSet */
static void Orb6ShopOpenSet(s32 no, BOOL open)
{
    ORB6SHOP *w = Orb6ShopGet(no);
    s32 i;

    if (w == NULL || w->mdl == -1) {
        return;
    }
    w->moving = TRUE;
    w->open = open;
    if (open) {
        HuAudMp6FXPlay(0x477);
        BoardModelMotionStart(w->mdl, 0, HU3D_MOTATTR_NONE);
        BoardModelMotionTimeSet(w->mdl, 0.0f);
        BoardModelMotionSpeedSet(w->mdl, 1.0f);
        for (i = 0; i < ORB6_SHOP_BACK_MAX; i++) {
            if (w->back[i] == -1) {
                continue;
            }
            if (w->backType[i] >= 0 && w->backType[i] < 4) {
                BoardModelMotionTimeSet(w->back[i], 0.0f);
                BoardModelMotionSpeedSet(w->back[i], 1.0f);
            }
            BoardModelVisibilitySet(w->back[i], 1);
        }
        return;
    }
    HuAudMp6FXPlay(0x478);
    if (w->motTbl) {
        BoardModelMotionStart(w->mdl, 1, HU3D_MOTATTR_NONE);
        BoardModelMotionSpeedSet(w->mdl, 1.0f);
    }
    else {
        BoardModelMotionSpeedSet(w->mdl, -1.0f);
    }
    for (i = 0; i < ORB6_SHOP_BACK_MAX; i++) {
        if (w->back[i] == -1) {
            continue;
        }
        if (w->backType[i] == 0 || w->backType[i] == 1) {
            BoardModelMotionSpeedSet(w->back[i], -1.0f);
        }
        else if (w->backType[i] == 2 || w->backType[i] == 3) {
            BoardModelMotionTimeSet(w->back[i], 0.0f);
            BoardModelMotionSpeedSet(w->back[i], 1.0f);
        }
    }
}

static void Orb6ShopKillAll(void)
{
    ORB6SHOP *w;
    s32 i;
    s32 j;

    for (i = 0; i < ORB6_SHOP_MAX; i++) {
        w = Orb6ShopGet(i);
        if (w == NULL) {
            continue;
        }
        for (j = 0; j < ORB6_SHOP_BACK_MAX; j++) {
            if (w->back[j] != -1) {
                BoardModelKill(w->back[j]);
            }
        }
        if (w->mdl != -1) {
            BoardModelKill(w->mdl);
        }
        HuMemDirectFree(w);
        omDelObjEx(boardObjMan, orb6ShopObj[i]);
        orb6ShopObj[i] = NULL;
    }
    orb6ShopNum = 0;
}

/* mbev_ShopCreate(dataNum, mot): dataNum <= 0 = no model (the shared runtime makes them so first, a board's own
   Orb6ShopInit / ExInit then puts the hut model in) */
static void Orb6ShopCreate(s32 dataNum, s32 mot)
{
    ORB6SHOP *w;
    OMOBJ *obj;
    s32 motTbl[2];
    s32 node[3];
    s32 next;
    s32 cnt = BoardSpaceCountGet(0);
    s32 no = 0;
    s32 i;
    s32 j;
    Vec posE;
    Vec posA;
    Vec d;

    Orb6ShopKillAll();
    orb6ShopEnable = TRUE;
    for (i = 1; i <= cnt && no < ORB6_SHOP_MAX; i++) {
        if (Orb6ShopMasuType(i) != 9) {
            continue;
        }
        node[1] = Orb6ShopAttrLink(i, 0x20);
        if (node[1] < 0) {
            break;
        }
        node[2] = Orb6ShopAttrLink(node[1], 0x20);
        w = HuMemDirectMallocNum(HEAP_HEAP, sizeof(ORB6SHOP), HU_MEMNUM_OVL);
        memset(w, 0, sizeof(ORB6SHOP));
        Orb6ShopMasuPos(i, &posE);
        Orb6ShopMasuPos(node[1], &posA);
        if (node[2] != -1) {
            w->chain = TRUE;
            node[0] = i;
            while ((next = Orb6ShopAttrLink(node[2], 0x20)) > 0) {
                node[0] = node[1];
                node[1] = node[2];
                node[2] = next;
            }
            Orb6ShopMasuPos(node[1], &w->doorPos);
            Orb6ShopMasuPos(node[2], &w->hutPos);
            posE = w->doorPos;
            posA = w->hutPos;
            w->door = node[1];
        }
        else {
            w->chain = FALSE;
            w->door = -1;
            VECSubtract(&posE, &posA, &d);
            if (VECMag(&d) > 0.0f) {
                VECNormalize(&d, &d);
            }
            VECScale(&d, &d, 100.0f);
            VECAdd(&posA, &d, &w->doorPos);
            w->doorPos.y = posA.y;
            Orb6ShopMasuPos(node[1], &w->hutPos);
        }
        VECSubtract(&posA, &posE, &d);
        if (VECMag(&d) > 0.0f) {
            VECNormalize(&d, &d);
        }
        VECScale(&d, &d, 100.0f);
        VECAdd(&posA, &d, &w->keeperPos);
        if (GWMp6NightGet()) {
            w->keeperPos.y += 30.0f;
        }
        obj = omAddObjEx(boardObjMan, 0x7FFF, 0, 0, -1, Orb6ShopOMExec);
        orb6ShopObj[no] = obj;
        obj->data = w;
        w->mdl = -1;
        if (dataNum > 0) {
            if (mot != -1) {
                motTbl[0] = mot;
                motTbl[1] = -1;
                w->mdl = BoardModelCreate(dataNum, motTbl, 0);
                w->motTbl = TRUE;
            }
            else {
                w->mdl = BoardModelCreate(dataNum, NULL, 0);
                w->motTbl = FALSE;
            }
        }
        VECSubtract(&posE, &posA, &d);
        if (w->mdl != -1) {
            BoardModelPosSetV(w->mdl, &posA);
            BoardModelRotSet(w->mdl, 0.0f, atan2d(d.x, d.z), 0.0f);
            BoardModelMotionSpeedSet(w->mdl, 0.0f);
        }
        w->no = no;
        w->entry = i;
        w->link = Orb6ShopAttrLink(i, 0x20);
        w->moving = FALSE;
        w->open = FALSE;
        if (orb6ShopExHook != NULL && w->mdl != -1) {
            orb6ShopExHook(w->mdl, no);
        }
        for (j = 0; j < ORB6_SHOP_BACK_MAX; j++) {
            w->back[j] = -1;
            w->backType[j] = 0;
            w->backShow[j] = FALSE;
        }
        no++;
    }
    orb6ShopNum = no;
}

/* mbev_ShopInit / mbev_ShopExInit (hook(model, hut no) for a board's own sign etc.) / mbev_ShopEnableSet */
void Orb6ShopInit(s32 dataNum)
{
    orb6ShopExHook = NULL;
    Orb6ShopCreate(dataNum, -1);
}

void Orb6ShopExInit(s32 dataNum, Orb6ShopHook hook)
{
    orb6ShopExHook = hook;
    Orb6ShopCreate(dataNum, -1);
}

void Orb6ShopEnableSet(BOOL enable)
{
    orb6ShopEnable = enable;
}

/* the entry spaces of the huts (the MP6 boards put an MP4 shop flag on them) */
s32 Orb6ShopEntryGet(s32 no)
{
    ORB6SHOP *w = Orb6ShopGet(no);

    return (w != NULL) ? w->entry : -1;
}

/* mbev_ShopBackMotCreate(dataNum, mot, type, link, hookName): a piece in every hut (types: 0/1 play with the door,
   2/3 play once on open and close, 4 loops; 1/3 stay when shut), on the hut's spot or hooked on its hookName */
void Orb6ShopBackMotCreate(s32 dataNum, s32 mot, s32 type, s32 link, char *hookName)
{
    ORB6SHOP *w;
    s32 motTbl[2];
    s32 i;
    s32 j;
    Vec pos;
    Vec rot;

    for (i = 0; i < ORB6_SHOP_MAX; i++) {
        w = Orb6ShopGet(i);
        if (w == NULL) {
            continue;
        }
        for (j = 0; j < ORB6_SHOP_BACK_MAX && w->back[j] != -1; j++) {
        }
        if (j >= ORB6_SHOP_BACK_MAX) {
            continue;
        }
        if (mot >= 0) {
            motTbl[0] = mot;
            motTbl[1] = -1;
            w->back[j] = BoardModelCreate(dataNum, motTbl, link);
        }
        else {
            w->back[j] = BoardModelCreate(dataNum, NULL, link);
        }
        if (w->mdl != -1) {
            BoardModelPosGet(w->mdl, &pos);
            BoardModelRotGet(w->mdl, &rot);
        }
        else {
            pos.x = pos.y = pos.z = 0.0f;
            rot.x = rot.y = rot.z = 0.0f;
        }
        if (hookName == NULL) {
            BoardModelPosSetV(w->back[j], &pos);
            BoardModelRotSetV(w->back[j], &rot);
        }
        else if (w->mdl != -1) {
            BoardModelHookSet(w->mdl, hookName, w->back[j]);
        }
        w->backType[j] = type;
        if (type == 0 || type == 1 || type == 2 || type == 3) {
            BoardModelMotionSpeedSet(w->back[j], 0.0f);
        }
        else if (type == 4) {
            BoardModelAttrSet(w->back[j], 0x40000001);
        }
        if (type == 1 || type == 3) {
            w->backShow[j] = TRUE;
        }
        if (!w->backShow[j]) {
            BoardModelVisibilitySet(w->back[j], 0);
        }
    }
}

void Orb6ShopBackCreate(s32 dataNum, s32 mot, s32 type, s32 link)
{
    Orb6ShopBackMotCreate(dataNum, mot, type, link, NULL);
}

/* ev_ShopMesGet: the night lines are 0xE on (Shy Guy's); the 4-space portrait indent is left out (no MP6 portraits) */
static const char *orb6ShopMes[2][14] = { {
    "Do you want to shop at the Orb hut?\n       \x0FYes   \x0FNo", /* 0x390000 */
    "Looks like you're strapped for\ncash, chum... Come again when\nyou're not broke!",
    "Step into my Orb hut!\nIf it's Orbs you're after, you've\ncome to the right place!",
    "You picked a hot seller! Too bad\nit's all sold out... Come again\nsoon!",
    NULL, NULL, NULL,
    "You bought a \x1F\x01 Orb!", /* 0x390007 */
    "Thanks for shopping! You know\nwhere to go for the hot deals on\nthe latest and greatest Orbs!",
    "You can't carry any more Orbs...\nWant to throw some away?\n  \x0FYes  \x0FNo",
    "Throw out a \x1F\x01 Orb and take\na \x1F\x02 Orb?", /* 0x39000A */
    "It's the last turn, so we're\ncompletely out of stock... Stop by\nnext game!",
    NULL,
    "It's a clearance sale! We're\nslashing prices! Everything must\ngo!" /* 0x39000D */
}, {
    "Shop at the Orb hut?\n       \x0FYes   \x0FNo", /* 0x39000E */
    "You're broke! Come back when\nyou've got some funds... Buh-bye!",
    "Welcome to your neighborhood\nOrb superstore!",
    "Our shelves are empty!\nWe're waiting on a fresh\nshipment... Come back later!",
    NULL, NULL, NULL,
    "You got a \x1F\x01 Orb...", /* 0x390015 */
    "We here at the Orb hut\nvalue your business... Come again\nsoon!",
    "You can't carry any more\nOrbs... Throw one away?\n  \x0FYes  \x0FNo",
    "You threw out a \x1F\x01 Orb\nand grabbed a \x1F\x02 Orb...", /* 0x390018 */
    "Sorry, but you can't buy Orbs on\nthe last turn... Stop by next game\nfor more unbelievable deals!",
    NULL,
    "It's a clearance sale! We're\nslashing prices! C'mon in\nfor some great deals!" /* 0x39001B */
} };

static void Orb6ShopSay(s32 mes, u32 ins0, u32 ins1)
{
    Orb6SayIns(orb6ShopMes[GWMp6NightGet() ? 1 : 0][mes], ins0, ins1, -1);
}

static BOOL Orb6ShopAsk(s32 mes, s32 com)
{
    orb6WinText[0] = 0;
    OrbTextCat(orb6WinText, sizeof(orb6WinText), orb6ShopMes[GWMp6NightGet() ? 1 : 0][mes]);
    BoardWinCreateChoice(2, (uintptr_t)orb6WinText, -1, 0);
    if (com == 1) {
        BoardComKeySetLeft();
    }
    else if (com == 2) {
        BoardComKeySetRight();
    }
    BoardWinWait();
    BoardWinKill();
    return BoardWinChoiceGet() == 0;
}

static void Orb6ShopKeeperSound(s32 day, s32 night)
{
    HuAudMp6FXPlay(GWMp6NightGet() ? night : day);
}

/* mbStatusOffCheckAll */
static void Orb6ShopStatusWait(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        while (!BoardStatusStopCheck(i)) {
            HuPrcVSleep();
        }
    }
}

/* mbCameraPlayerViewSet(player, view): MP6 viewData (-35, 1600 / 2000 / 2400, 30 up), fov 30, 21 frames */
static void Orb6ShopCameraView(s32 player, s32 view)
{
    static const float zoom[3] = { 1600.0f, 2000.0f, 2400.0f };
    Vec rot;
    Vec ofs;

    rot.x = -35.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    ofs.x = 0.0f;
    ofs.y = 30.0f;
    ofs.z = 0.0f;
    BoardCameraMotionStartEx(BoardPlayerModelGet(player), &rot, &ofs, zoom[view], 30.0f, 21);
}

/* mbPlayerMasuMovePos(player, pos, 1) */
static void Orb6ShopWalk(s32 player, Vec *to)
{
    Vec from;

    BoardPlayerPosGet(player, &from);
    BoardPlayerPosLerpStart(player, &from, to, ORB6_SHOP_WALK);
    while (GWPlayer[player].moving) {
        HuPrcVSleep();
    }
}

static void Orb6ShopTurn(s32 player, float deg)
{
    Orb6PlayerRotateStart(player, deg, 15);
    HuPrcSleep(15); /* mbPlayerRotateCheck */
    HuPrcVSleep();
}

static void Orb6ShopMotionWait(s32 player)
{
    s32 i;

    for (i = 0; i < 300; i++) {
        if (BoardPlayerMotionEndCheck(player) && BoardModelMotionShiftIDGet(BoardPlayerModelGet(player)) == -1) {
            break;
        }
        HuPrcVSleep();
    }
}

/* ev_ShopSelect: the orb picked (index), -1 B */
static s32 Orb6ShopSelect(s32 player, ORB6SHOPITEM *item, s32 num)
{
    static char desc[3][256];
    HU3DCAMERA camSave = Hu3DCamera[2];
    ANIMDATA *anim;
    s16 grp;
    s16 panel;
    s16 cursor;
    s16 mdl[3];
    s16 num_spr[3][4];
    s16 win[3];
    s16 help;
    float size[2];
    float winX[3];
    float winY[3];
    float slide;
    float from;
    float to;
    float t;
    float s;
    Vec pos;
    Vec a;
    Vec b;
    Vec c;
    s32 port = GWPlayer[player].port;
    s32 cur = 0;
    s32 sel = 0;
    s32 pulse = 0;
    s32 done = 0;
    u16 btn;
    u16 down;
    s32 i;
    s32 j;

    /* MP6 mbCameraInit's camera 4: fov 30, 100 - 20000 */
    Hu3DCameraPerspectiveSet(4, 30.0f, 100.0f, 20000.0f, 1.2f);
    grp = HuSprGrpCreate(1);
    HuSprGrpCenterSet(grp, 288.0f, 176.0f);
    HuSprGrpDrawNoSet(grp, 0x20);
    anim = HuSprAnimRead(HuDataSelHeapReadNum(ORB6_SHOP_FILE(12), HU_MEMNUM_OVL, HEAP_MODEL));
    panel = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grp, 0, panel);
    HuSprDrawNoSet(grp, 0, 0x20);
    HuSprAttrSet(grp, 0, 9);
    /* the panel turns in about its x axis (HuSpr3DRotSet 90 -> 0 in 10 frames): MP4 sprites are flat, the height
       follows cos */
    for (i = 0; i <= 10; i++) {
        HuSprScaleSet(grp, 0, 1.0f, cosd(90.0f - 9.0f * i));
        HuPrcVSleep();
    }
    HuSprScaleSet(grp, 0, 1.0f, 1.0f);
    cursor = espEntry(ORB6_SHOP_FILE(13), 90, 0);
    espDrawNoSet(cursor, 0);
    espPosSet(cursor, -32.0f + orb6ShopCapPos[num - 1][cur].x, -32.0f + orb6ShopCapPos[num - 1][cur].y);
    espAttrSet(cursor, 9);
    espDispOn(cursor);
    for (i = 0; i < num; i++) {
        mdl[i] = Orb7MdlCreate(item[i].orb);
        BoardModelLayerSet(mdl[i], 6);
        BoardModelCameraSet(mdl[i], 4);
        BoardModelAttrSet(mdl[i], 0x40000001);
        BoardModelMotionSpeedSet(mdl[i], 0.0f);
        pos = orb6ShopCapPos[num - 1][i];
        Hu3D2Dto3D(&pos, 4, &a);
        BoardModelPosSetV(mdl[i], &a);
        BoardModelRotSet(mdl[i], 30.0f, 0.0f, 0.0f);
        BoardModelScaleSet(mdl[i], 1.0f, 1.0f, 1.0f);
    }
    BoardModelMotionSpeedSet(mdl[0], 1.0f);
    for (i = 0; i < num; i++) {
        pos = orb6ShopCapPos[num - 1][i];
        pos.x -= (item[i].cost >= 10) ? 24.0f : 18.0f;
        for (j = 0; j < 4; j++) {
            num_spr[i][j] = espEntry(ORB6_RT_FILE((j == 0) ? 0x26 : 0x23), 90, 0);
            espDrawNoSet(num_spr[i][j], 0);
            espAttrSet(num_spr[i][j], 9);
            espPosSet(num_spr[i][j], pos.x + (j << 4), 32.0f + pos.y);
        }
        espBankSet(num_spr[i][1], 10);
        if (item[i].cost >= 10) {
            espBankSet(num_spr[i][2], item[i].cost / 10);
            espBankSet(num_spr[i][3], item[i].cost % 10);
        }
        else {
            espBankSet(num_spr[i][2], item[i].cost % 10);
            espDispOff(num_spr[i][3]);
        }
    }
    slide = 0.0f;
    for (i = 0; i < num; i++) {
        win[i] = Orb6DescWinMake(item[i].orb, desc[i], sizeof(desc[0]), &winX[i], &winY[i]);
        winX[i] += 576.0f * i;
        HuWinPosSet(win[i], winX[i] + slide, winY[i]);
    }
    /* mbWinCreateHelp(0x39001D): type 7 at 288 - (w / 2 - 16), 304 */
    HuWinMesMaxSizeGet(1, size, (uintptr_t)"\x0E\x0F Choose  \x0E\x03 OK  \x0E\x04 Quit");
    help = HuWinCreate(288.0f - (0.5f * size[0] - 16.0f), 304.0f, size[0], size[1], 0);
    HuWinDrawNoSet(help, 0x40);
    HuWinMesSpeedSet(help, 0);
    HuWinMesSet(help, (uintptr_t)"\x0E\x0F Choose  \x0E\x03 OK  \x0E\x04 Quit");
    while (!done) {
        btn = HuPadBtn[port];
        down = HuPadBtnDown[port];
        if (HuPadStkX[port] < -20) {
            btn |= PAD_BUTTON_LEFT;
        }
        else if (HuPadStkX[port] > 20) {
            btn |= PAD_BUTTON_RIGHT;
        }
        if (btn & PAD_BUTTON_LEFT) {
            sel--;
        }
        else if (btn & PAD_BUTTON_RIGHT) {
            sel++;
        }
        if (GWPlayer[player].com) {
            down = PAD_BUTTON_A;
            sel = cur;
        }
        if (sel < 0) {
            sel = 0;
        }
        if (sel >= num) {
            sel = num - 1;
        }
        if (sel != cur) {
            a = orb6ShopCapPos[num - 1][cur];
            b = orb6ShopCapPos[num - 1][sel];
            from = -576.0f * cur;
            to = -576.0f * sel;
            BoardModelMotionSpeedSet(mdl[cur], 0.0f);
            BoardModelMotionTimeSet(mdl[cur], 0.0f);
            BoardModelScaleSet(mdl[cur], 1.0f, 1.0f, 1.0f);
            HuAudFXPlay(0); /* MP6 sound 0, cursor */
            for (i = 1; i <= 20; i++) {
                t = sind(90.0f * (i / 20.0f));
                c.x = a.x + t * (b.x - a.x); /* mbev_CapVecChase */
                c.y = a.y + t * (b.y - a.y);
                espPosSet(cursor, -32.0f + c.x, -32.0f + c.y);
                slide = from + t * (to - from);
                for (j = 0; j < num; j++) {
                    HuWinPosSet(win[j], (s32)(winX[j] + slide), (s32)winY[j]);
                }
                HuPrcVSleep();
            }
            BoardModelMotionSpeedSet(mdl[sel], 1.0f);
            BoardModelMotionTimeSet(mdl[sel], 0.0f);
            BoardModelScaleSet(mdl[sel], 1.0f, 1.0f, 1.0f);
            cur = sel;
            pulse = 0;
        }
        s = 1.0 + 0.2 * fabs(sind(90.0f * pulse / 12.0f));
        BoardModelScaleSet(mdl[sel], s, s, s);
        pulse++;
        if (down & PAD_BUTTON_A) {
            HuAudFXPlay(2); /* MP6 sound 1, decide */
            done = 1;
        }
        else if (down & PAD_BUTTON_B) {
            HuAudFXPlay(3); /* MP6 sound 3, cancel */
            sel = -1;
            done = 1;
        }
        HuPrcVSleep();
    }
    espKill(cursor);
    for (i = 0; i < num; i++) {
        Orb7MdlKill(mdl[i]);
    }
    for (i = 0; i < num; i++) {
        for (j = 0; j < 4; j++) {
            espKill(num_spr[i][j]);
        }
    }
    for (i = 0; i < num; i++) {
        HuWinKill(win[i]);
    }
    HuWinKill(help);
    for (i = 1; i <= 10; i++) {
        HuSprScaleSet(grp, 0, 1.0f, cosd(9.0f * i));
        HuPrcVSleep();
    }
    HuSprGrpMemberKill(grp, 0);
    HuSprGrpKill(grp);
    HuSprAnimKill(anim);
    Hu3DCamera[2] = camSave;
    return sel;
}

/* ev_Shop (mbev_Shop: remaining-steps number off, pause off around it) */
static void Orb6Shop(s32 player, s32 space)
{
    static GXColor lightColor = { 0xFF, 0xFF, 0xFF, 0xFF };
    static Vec lightPos = { -10000.0f, 10000.0f, -10000.0f };
    static Vec lightDir = { 1.0f, -1.0f, -1.0f };
    ORB6SHOPITEM item[3];
    ORB6SHOPITEM tmp;
    ORB6SHOP *w = NULL;
    s32 stock[3];
    s32 keeperMot[4];
    s16 shell[3];
    s16 path[32];
    s16 keeper = -1;
    s16 light = -1;
    s32 no = -1;
    s32 num;
    s32 pathNum = 0;
    s32 cur;
    s32 next;
    s32 sel;
    s32 slot;
    s32 thrown;
    s32 steps;
    s32 coins;
    BOOL save;
    BOOL done;
    float base;
    Vec hut;
    Vec door;
    Vec entry;
    Vec d;
    Vec p;
    s32 i;
    s32 j;
    s32 k;

    if (!orb6ShopEnable) {
        return;
    }
    for (i = 0; i < 3; i++) {
        shell[i] = -1;
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    for (i = 0; i < orb6ShopNum; i++) {
        if (Orb6ShopGet(i) != NULL && Orb6ShopGet(i)->entry == space) {
            no = i;
            w = Orb6ShopGet(i);
            break;
        }
    }
    /* mbCapShopListGet + mbCapBuyCostGet; one the buyer can't pay becomes a Mushroom; 64 swaps */
    num = OrbHutStockGet(player, stock);
    if (num > 3) {
        num = 3;
    }
    for (i = 0; i < num; i++) {
        item[i].orb = stock[i];
        item[i].cost = OrbPriceGet(player, stock[i]);
    }
    for (i = 0; i < num; i++) {
        if (item[i].cost > BoardPlayerCoinsGet(player)) {
            item[i].orb = ORB6_MUSHROOM;
            item[i].cost = OrbPriceGet(player, ORB6_MUSHROOM);
        }
    }
    for (i = 0; i < 64 && num >= 2; i++) {
        j = frandmod(num);
        k = frandmod(num);
        if (j != k) {
            tmp = item[j];
            item[j] = item[k];
            item[k] = tmp;
        }
    }
    HuPrcVSleep();
    if (GWSystem.turn >= GWSystem.max_turn) {
        Orb6ShopKeeperSound(0x3DB, 0x3C1);
        Orb6ShopSay(0xB, (u32)-1, (u32)-1);
        return;
    }
    if (BoardPlayerCoinsGet(player) <= 4) {
        Orb6ShopKeeperSound(0x3DC, 0x3C2);
        Orb6ShopSay(1, (u32)-1, (u32)-1);
        return;
    }
    if (GWPlayer[player].com) {
        save = FALSE;
        coins = BoardPlayerCoinsGet(player);
        steps = (BoardSpaceStarGetCurr() == space) ? 0 : BoardComPathLenGet(space, BoardSpaceStarGetCurr());
        if (steps <= 0 && BoardSpaceStarGetCurr() != space) {
            steps = 999; /* no way found */
        }
        if (steps < GWPlayer[player].roll) {
            save = TRUE;
        }
        if (steps < 20 && coins < 25 && coins >= 20) {
            save = TRUE;
        }
        if (GWTeamGet() && coins < 25 && coins >= 20) {
            save = TRUE;
        }
        if (frandf() < 0.7f && !save && OrbCount(player) < ORB_HOLD_MAX) {
            if (!Orb6ShopAsk(0, 1)) {
                return;
            }
        }
        else if (!Orb6ShopAsk(0, 2)) {
            return;
        }
    }
    else if (!Orb6ShopAsk(0, 0)) {
        return;
    }
    if (w != NULL) {
        hut = w->hutPos;
        door = w->doorPos;
    }
    else { /* never: an MP4 shop flag on a junction with no hut chain */
        BoardPlayerPosGet(player, &hut);
        door = hut;
    }
    VECSubtract(&hut, &door, &d);
    base = atan2d(d.x, d.z);
    for (i = 0; i < num; i++) { /* mbCapObjColorCreate, layer 4, half size, over the counter */
        shell[i] = BoardModelCreate(OrbDataNum(OrbShellFile(item[i].orb)), NULL, 0);
        if (shell[i] == -1) {
            continue;
        }
        BoardModelLayerSet(shell[i], 4);
        p = hut;
        p.y += 100.0f;
        p.x += orb6ShopCapPlayer[num - 1][i][1] * sind(orb6ShopCapPlayer[num - 1][i][0] + base);
        p.z += orb6ShopCapPlayer[num - 1][i][1] * cosd(orb6ShopCapPlayer[num - 1][i][0] + base);
        BoardModelPosSetV(shell[i], &p);
        BoardModelScaleSet(shell[i], 0.5f, 0.5f, 0.5f);
        HuPrcVSleep();
    }
    if (!GWMp6NightGet()) { /* day: Koopa Troopa, night: Shy Guy */
        keeperMot[0] = ORB6_SHOP_FILE(6);
        keeperMot[1] = ORB6_SHOP_FILE(6);
        keeperMot[2] = ORB6_SHOP_FILE(7);
        keeperMot[3] = -1;
        keeper = BoardModelCreate(ORB6_SHOP_FILE(5), keeperMot, 0);
    }
    else {
        keeperMot[0] = ORB6_SHOP_FILE(1);
        keeperMot[1] = ORB6_SHOP_FILE(1);
        keeperMot[2] = ORB6_SHOP_FILE(4);
        keeperMot[3] = -1;
        keeper = BoardModelCreate(ORB6_SHOP_FILE(0), keeperMot, 0);
    }
    if (keeper != -1) {
        light = Hu3DLLightCreateV(BoardModelIDGet(keeper), &lightPos, &lightDir, &lightColor);
        Hu3DLLightStaticSet(BoardModelIDGet(keeper), light, 1);
        Hu3DLLightInfinitytSet(BoardModelIDGet(keeper), light);
        p = (w != NULL) ? w->keeperPos : hut;
        BoardModelPosSetV(keeper, &p);
        BoardModelRotSet(keeper, 0.0f, 180.0f + base, 0.0f);
        BoardModelMotionStart(keeper, 1, 0x40000001);
    }
    Orb6ShopOpenSet(no, TRUE);
    omVibrate(player, 20, 7, 3);
    Orb6ShopMasuPos(space, &entry);
    Orb6ShopTurn(player, Orb6ShopAngle(&door, &entry));
    while (w != NULL && w->moving) {
        HuPrcVSleep();
    }
    BoardStatusShowSetAll(0);
    Orb6ShopCameraView(player, 0);
    path[0] = GWPlayer[player].space_curr;
    pathNum = 1;
    if (w != NULL && w->chain) {
        cur = GWPlayer[player].space_curr;
        while (cur != w->door && pathNum < 32) {
            next = Orb6ShopAttrLink(cur, 0x20);
            if (next < 0) {
                break;
            }
            Orb6ShopMasuPos(next, &p);
            GWPlayer[player].space_next = next;
            Orb6ShopWalk(player, &p);
            GWPlayer[player].space_curr = next;
            cur = next;
            path[pathNum++] = next;
        }
    }
    else {
        Orb6ShopWalk(player, &door);
    }
    Orb6ShopTurn(player, base);
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    if (GWPlayer[player].com) {
        /* a CPU buys the first orb it can pay */
        for (sel = 0; sel < num; sel++) {
            if (item[sel].cost <= BoardPlayerCoinsGet(player)) {
                break;
            }
        }
        if (sel < num) {
            Orb6CoinAddProcExec(player, -item[sel].cost, -1, 1);
            Orb6CapsuleGet(player, item[sel].orb);
            OrbAdd(player, item[sel].orb);
            /* mbPlayerWinLoseVoicePlay(player, 12, 0x243) + happy move 12: MP4's happy move carries the voice */
            BoardPlayerMotionShiftSet(player, 12, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            Orb6SayIns(orb6ShopMes[GWMp6NightGet() ? 1 : 0][7], Orb6OrbNameIns(item[sel].orb), (u32)-1, -1);
            Orb6ShopMotionWait(player);
            BoardPlayerIdleSet(player);
            if (keeper != -1) {
                BoardModelMotionShiftSet(keeper, 3, 0.0f, 8.0f, 0x40000001);
            }
        }
    }
    else {
        Orb6ShopStatusWait();
        BoardStatusShowSetForce(player); /* mbStatusDispFocusSet(player, 1) */
        BoardStatusShowSet(player, 1);
        Orb6ShopKeeperSound(0x3DB, 0x3C1);
        Orb6ShopSay(2, (u32)-1, (u32)-1);
        if (GWMp6NightGet() && BoardPlayerRankCalc(player) >= 2) {
            Orb6ShopKeeperSound(0x3DA, 0x3C0);
            Orb6ShopSay(0xD, (u32)-1, (u32)-1);
        }
        done = FALSE;
        do {
            if (num >= 1 && num < 4) {
                sel = Orb6ShopSelect(player, item, num);
            }
            else {
                Orb6ShopKeeperSound(0x3DC, 0x3C2);
                Orb6ShopSay(3, (u32)-1, (u32)-1);
                done = TRUE;
                sel = -1;
            }
            if (sel >= num || sel == -1) {
                done = TRUE;
                continue;
            }
            thrown = -1;
            slot = -1;
            if (OrbCount(player) >= ORB_HOLD_MAX) {
                if (!Orb6ShopAsk(9, 0)) {
                    continue; /* back to the orbs */
                }
                /* mbCapDelete(no new orb, no quitting): the ring, "Are you sure...?" */
                orb6DeleteMode = TRUE;
                slot = Orb6Remove(player, -1, -1);
                orb6DeleteMode = FALSE;
                if (slot < 0) {
                    continue;
                }
                thrown = OrbRemoveSlot(player, slot);
            }
            Orb6CoinAddDispExec(player, -item[sel].cost, 0, 0); /* mbCoinAddExec */
            Orb6CapsuleGet(player, item[sel].orb);
            OrbAdd(player, item[sel].orb);
            BoardPlayerMotionShiftSet(player, 12, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            if (thrown == -1) {
                Orb6ShopSay(7, Orb6OrbNameIns(item[sel].orb), (u32)-1);
            }
            else {
                Orb6ShopSay(0xA, Orb6OrbNameIns(thrown), Orb6OrbNameIns(item[sel].orb));
            }
            Orb6ShopMotionWait(player);
            BoardPlayerIdleSet(player);
            if (keeper != -1) {
                BoardModelMotionShiftSet(keeper, 3, 0.0f, 8.0f, 0x40000001);
            }
            Orb6ShopKeeperSound(0x3DA, 0x3C0);
            Orb6ShopSay(8, (u32)-1, (u32)-1);
            done = TRUE;
        } while (!done);
        BoardStatusShowSet(player, 0); /* mbStatusDispFocusSet(player, 0) */
    }
    /* out: the chain back to the junction */
    if (w != NULL && w->chain) {
        for (i = 1; i < pathNum; i++) {
            cur = path[pathNum - 1 - i];
            GWPlayer[player].space_next = cur;
            Orb6ShopMasuPos(cur, &p);
            Orb6ShopWalk(player, &p);
            GWPlayer[player].space_curr = cur;
        }
    }
    else {
        Orb6ShopWalk(player, &entry);
    }
    BoardPlayerMotionShiftSet(player, 1, 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
    Orb6ShopStatusWait();
    BoardStatusShowSetAll(1);
    if (w != NULL && w->open) {
        Orb6ShopOpenSet(no, FALSE);
    }
    while (w != NULL && w->moving) {
        HuPrcVSleep();
    }
    /* mbCameraPlayerViewSet(player, 2): back to MP4's walking view (MP6's 2400 at fov 30 = MP4's 3200 at 25) */
    BoardCameraTargetPlayerSet(player);
    BoardCameraViewSet(1);
    BoardCameraMotionWait();
    if (keeper != -1) {
        if (light != -1) {
            Hu3DLLightKill(BoardModelIDGet(keeper), light);
        }
        BoardModelKill(keeper);
    }
    for (i = 0; i < num; i++) {
        if (shell[i] != -1) {
            BoardModelKill(shell[i]);
        }
    }
}

/* shop.c BoardShopExec: TRUE when it was an MP6 Orb Hut (MP6 items rule, an MP6 board, a hut on this junction) */
BOOL Orb6ShopExec(s32 player, s32 space)
{
    s32 i;

    if (!Orb6On() || !GWBoardCustomIsMP6()) {
        return FALSE;
    }
    for (i = 0; i < orb6ShopNum; i++) {
        if (Orb6ShopGet(i) != NULL && Orb6ShopGet(i)->entry == space) {
            break;
        }
    }
    if (i >= orb6ShopNum) {
        return FALSE;
    }
    BoardRollDispSet(0); /* mbMoveNumDispSet(player, 0) */
    BoardPauseDisableSet(1);
    Orb6Shop(player, space);
    BoardPauseDisableSet(0);
    BoardRollDispSet(1);
    return TRUE;
}

/* the board ends (w01Dll Mp6BoardDestroy) */
void Orb6ShopKill(void)
{
    Orb6ShopKillAll();
    orb6ShopExHook = NULL;
}

/* v17z427: as Orb7BoardReset, for the MP6 scenes and the Orb Huts (the new board makes its huts later) */
void Orb6BoardReset(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        orb6BonusProc[i] = NULL;
        orb6MoverObj[i] = NULL;
        orb6FlingObj[i] = NULL;
    }
    for (i = 0; i < ORB6_SHOP_MAX; i++) {
        orb6ShopObj[i] = NULL;
    }
    orb6ShopNum = 0;
    orb6CamMdl = -1;
    orb6RoulObj = NULL;
    orb6RoulGrp = -1;
    orb6RoulSe = -1;
    orb6KuriboDiceEff = -1;
}
