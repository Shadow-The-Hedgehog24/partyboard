/* The board code every Mario Party 2 board shares (MP2 boards thread 12-20). In MP2 each board overlay carries its
 * own copy of it (about 100 of each overlay's ~120 functions are the same code, tools/dups.py); the addresses named
 * here are Western Land's (overlay 0x3E, decomp asm/nonmatchings/overlays/ovl_3E_name). See mp2board.h. */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/window.h"
#include "game/board/com.h"
#include "game/board/view.h"
#include "game/board/mp2board.h"
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/bowser_mode.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/chrman.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "dolphin/os.h"
#include "game/board/star.h"
#include "game/board/audio.h"
#include "game/msm.h"
#include "stdio.h"

#define MP4(mp2) ((mp2) + 1) /* MP4 space id of an MP2 space index */
#define MP2_MDL_SCALE (0.1f * MP3_BOARD_UNIT) /* the picture camera's scale 0.1 (HVQ meta), in MP4 units */
#define MP2_SLEEP(mp2Frames) HuPrcSleep((mp2Frames) * 2) /* MP2 runs at 30 frames a second */

/* ---- text ---- */
typedef struct {
    u16 id;
    const char *text;
} Mp2Mes;

static const Mp2Mes mp2MesTbl[] = {
#include "mp2board/mes.inc"
};

u32 Mp2MesGet(s32 mp2Mes)
{
    s32 lo = 0;
    s32 hi = (s32)(sizeof(mp2MesTbl) / sizeof(mp2MesTbl[0])) - 1;
    s32 mid;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (mp2MesTbl[mid].id == mp2Mes) {
            return PPC_INTERN_MES_PTR(mp2MesTbl[mid].text);
        }
        if (mp2MesTbl[mid].id < mp2Mes) {
            lo = mid + 1;
        }
        else {
            hi = mid - 1;
        }
    }
    OSReport("mp2: message 0x%x is not in mes.inc\n", mp2Mes);
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char mp2NumText[2][8];

static void Mp2InsSet(s32 num0, s32 num1)
{
    if (num0 >= 0) {
        sprintf(mp2NumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(mp2NumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(mp2NumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(mp2NumText[1]), 1);
    }
}

void Mp2Say(s32 portrait, s32 mp2Mes, s32 num0, s32 num1)
{
    BoardWinCreate(2, Mp2MesGet(mp2Mes), portrait);
    Mp2InsSet(num0, num1);
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

void Mp2SayIns(s32 portrait, s32 mp2Mes, u32 ins0, u32 ins1)
{
    BoardWinCreate(2, Mp2MesGet(mp2Mes), portrait);
    if (ins0) {
        BoardWinInsertMesSet(ins0, 0);
    }
    if (ins1) {
        BoardWinInsertMesSet(ins1, 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* a CPU in a choice window: 'mp2ComDowns' presses of down, then A (MP2 func_8008CFD0 key list) */
static s32 mp2ComDowns;

static void Mp2ComKey(void)
{
    s32 comkey[4];
    s32 port = GWPlayer[GWSystem.player_curr].port;
    s16 delay = GWMessDelayGet();

    comkey[0] = comkey[1] = comkey[2] = comkey[3] = 0;
    while (mp2ComDowns-- > 0) {
        comkey[port] = PAD_BUTTON_DOWN;
        HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
    }
    comkey[port] = PAD_BUTTON_A;
    HuWinComKeyWait(comkey[0], comkey[1], comkey[2], comkey[3], delay);
}

/* com: the choice a CPU picks (MP2: decision tree + 1 key presses) */
s32 Mp2Choose(s32 portrait, s32 mp2Mes, s32 com, s32 num0)
{
    BoardWinCreateChoice(2, Mp2MesGet(mp2Mes), portrait, 0);
    Mp2InsSet(num0, -1);
    if (GWPlayer[GWSystem.player_curr].com) {
        mp2ComDowns = com < 0 ? 0 : com;
        BoardWinComKeyFuncSet(Mp2ComKey);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
    return BoardWinChoiceGet();
}

static s32 Mp2Get16(u8 *hi, u8 *lo)
{
    return (*hi << 8) | *lo;
}

static void Mp2Set16(u8 *hi, u8 *lo, s32 v)
{
    if (v < 0) {
        v = 0;
    }
    if (v > 9999) {
        v = 9999;
    }
    *hi = (u8)(v >> 8);
    *lo = (u8)v;
}

static void Mp2CoinsAdd(s32 player, s32 coins)
{
    if (coins == 0) {
        return;
    }
    BoardPlayerCoinsAdd(player, coins);
    HuAudFXPlay(coins > 0 ? 7 : 14);
}

/* ---- star spots: func_8010285C (shuffle), func_80102AB0 (next), func_80102B54 (icons), func_80102C3C ---- */
static const Mp2StarDef *mp2Star;
static s16 mp2BabyMdl = -1;
static s32 mp2BabyShown = -1;

/* Bowser Mode's Star Shuffle: Bowser put the Star on another spot. That spot trades places with the one the
   order was at; if Baby Bowser stood there he takes the Star's old spot. */
static void Mp2StarMoved(s32 slot)
{
    s32 i;
    s32 old = MP2_STAR_ORDER(MP2_STAR_CUR);

    if (!(MP2_FLAGS & MP2_FLAG_SHUFFLED)) {
        return;
    }
    for (i = 0; i < MP2_STAR_NUM; i++) {
        if (MP2_STAR_ORDER(i) == slot) {
            MP2_STAR_ORDER(i) = old;
            MP2_STAR_ORDER(MP2_STAR_CUR) = slot;
            break;
        }
    }
    if (MP2_BABY_SPOT == slot) {
        MP2_BABY_SPOT = old;
    }
    Mp2StarTypesApply();
}

void Mp2StarInit(const Mp2StarDef *def)
{
    mp2Star = def;
    BowserModeStarMovedHookSet(def ? Mp2StarMoved : NULL);
    if (MP2_FLAGS & MP2_FLAG_INIT) {
        return;
    }
    MP2_FLAGS = MP2_FLAG_INIT;
    MP2_STAR_CUR = 0;
    MP2_BABY_SPOT = 0xFF;
    Mp2Set16(&MP2_BANK_HI, &MP2_BANK_LO, 0);
    Mp2Set16(&MP2_POT_HI, &MP2_POT_LO, 0);
}

static BOOL Mp2NoBaby(s32 spot)
{
    s32 i;

    for (i = 0; i < 4 && mp2Star->noBaby[i] >= 0; i++) {
        if (mp2Star->noBaby[i] == spot) {
            return TRUE;
        }
    }
    return FALSE;
}

/* func_8010285C: 60 random swaps of the board's table, a spot never moving before the place its 'keep' value names;
   Baby Bowser (none yet) takes the last spot of the order that is not on the board's no-Baby-Bowser list */
static void Mp2StarShuffle(void)
{
    u8 order[MP2_STAR_NUM];
    u8 keep[MP2_STAR_NUM];
    s32 i, a, b, t;

    for (i = 0; i < MP2_STAR_NUM; i++) {
        order[i] = mp2Star->order[i];
        keep[i] = mp2Star->keep[i];
    }
    for (i = 0; i < 60; i++) {
        a = BoardRandMod(MP2_STAR_NUM);
        b = BoardRandMod(MP2_STAR_NUM);
        if (a != b && a >= keep[b] && b >= keep[a]) {
            t = order[a];
            order[a] = order[b];
            order[b] = t;
            t = keep[a];
            keep[a] = keep[b];
            keep[b] = t;
        }
    }
    for (i = 0; i < MP2_STAR_NUM; i++) {
        MP2_STAR_ORDER(i) = order[i];
    }
    if (MP2_BABY_SPOT == 0xFF) {
        for (i = 0; i < MP2_STAR_NUM; i++) {
            if (!Mp2NoBaby(MP2_STAR_ORDER(6 - i))) {
                MP2_BABY_SPOT = MP2_STAR_ORDER(6 - i);
                break;
            }
        }
    }
}

s32 Mp2StarNext(s32 placed)
{
    s32 last;

    if (mp2Star == NULL) {
        return 0;
    }
    if (!(MP2_FLAGS & MP2_FLAG_SHUFFLED)) {
        Mp2StarShuffle();
        MP2_STAR_CUR = 0;
        MP2_FLAGS |= MP2_FLAG_SHUFFLED;
    }
    else if (placed) {
        /* func_80102AB0: Baby Bowser moves onto the spot the star just left */
        MP2_BABY_SPOT = MP2_STAR_ORDER(MP2_STAR_CUR);
        if (++MP2_STAR_CUR >= MP2_STAR_NUM) {
            last = MP2_STAR_ORDER(6);
            MP2_STAR_CUR = 0;
            MP2_FLAGS |= MP2_FLAG_ALLUSED;
            Mp2StarShuffle();
            if (last == MP2_STAR_ORDER(0)) {
                MP2_STAR_ORDER(0) = MP2_STAR_ORDER(6);
                MP2_STAR_ORDER(6) = last;
            }
        }
        MP2_FLAGS &= ~MP2_FLAG_FAKE; /* func_800573AC: a real Star was bought */
    }
    Mp2StarTypesApply();
    return MP2_STAR_ORDER(MP2_STAR_CUR);
}

/* func_80057448 (D_800F8D12 = 1) + the board's func_80102A44 when it comes back: a random order of the seven
   spots (func_8004B224), its first has the star, Baby Bowser (dressed as Toad) the last */
void Mp2ToadsMultiply(void)
{
    u8 pool[MP2_STAR_NUM];
    s32 i, k, n;

    if (mp2Star == NULL) {
        return;
    }
    for (i = 0; i < MP2_STAR_NUM; i++) {
        pool[i] = i;
    }
    for (i = 0, n = MP2_STAR_NUM; i < MP2_STAR_NUM; i++, n--) {
        k = BoardRandMod(n);
        MP2_STAR_ORDER(i) = pool[k];
        for (; k < n - 1; k++) {
            pool[k] = pool[k + 1];
        }
    }
    MP2_STAR_CUR = 0;
    MP2_BABY_SPOT = MP2_STAR_ORDER(6);
    MP2_FLAGS |= MP2_FLAG_SHUFFLED | MP2_FLAG_FAKE;
    BoardSpaceStarSetIndex(MP2_STAR_ORDER(0));
    Mp2StarTypesApply();
    OSReport("mp2: Multiplying Toads, star at spot %d, Baby Bowser at %d\n", MP2_STAR_ORDER(0), MP2_BABY_SPOT);
}

void Mp2BabyBowserFocus(void)
{
    if (mp2Star == NULL || MP2_BABY_SPOT >= MP2_STAR_NUM) {
        return;
    }
    BoardCameraTargetSpaceSet(MP4(mp2Star->toad[MP2_BABY_SPOT]));
    BoardCameraMotionWait();
}

/* func_8004E94C: Bowser is on his way already (Appearing Act this turn) or someone holds a Bowser Bomb */
BOOL Mp2BombAround(void)
{
    s32 i;

    if (MP2_FLAGS & MP2_FLAG_BOMB) {
        return TRUE;
    }
    if (Item2On()) {
        for (i = 0; i < 4; i++) {
            if (GWPlayer[i].items[0] == ITEM2_ITEM(ITEM2_BOWSER_BOMB)) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void Mp2BabyMdlPlace(void)
{
    Vec pos;
    s32 spot = (MP2_BABY_SPOT < MP2_STAR_NUM) ? MP2_BABY_SPOT : -1;

    if (mp2BabyMdl == -1 || spot == mp2BabyShown) {
        return;
    }
    mp2BabyShown = spot;
    if (spot < 0) {
        BoardModelVisibilitySet(mp2BabyMdl, 0);
        return;
    }
    BoardSpacePosGet(0, MP4(mp2Star->toad[spot]), &pos);
    BoardModelPosSetV(mp2BabyMdl, &pos);
    BoardModelVisibilitySet(mp2BabyMdl, 1);
}

/* func_80102B54: the star's spot is MP2 type 14 (MP4's star space), Baby Bowser's type 15 (a black star, passed
   like the star); the other spots are what their file says (blue) */
void Mp2StarTypesApply(void)
{
    s32 i, sp;

    if (mp2Star == NULL || !(MP2_FLAGS & MP2_FLAG_SHUFFLED)) {
        return;
    }
    for (i = 0; i < MP2_STAR_NUM; i++) {
        sp = MP4(mp2Star->space[i]);
        if (i == MP2_BABY_SPOT && i != MP2_STAR_ORDER(MP2_STAR_CUR)) {
            BoardSpaceTypeSet(0, sp, 0);
            Mp3SpaceTypeSet(sp, MP3_SPACE_ICON | MP2_SPACE_BLACKSTAR);
        }
        else if (Mp3SpaceTypeGet(sp) & MP3_SPACE_ICON) {
            if (BoardSpaceTypeGet(0, sp) == 0) {
                BoardSpaceTypeSet(0, sp, 1);
            }
            Mp3SpaceTypeSet(sp, MP2_SPACE_BLUE);
        }
    }
    Mp2BabyMdlPlace();
}

s32 Mp2StarSpotKind(s32 space)
{
    s32 i, j, n;

    if (mp2Star == NULL || !(MP2_FLAGS & MP2_FLAG_SHUFFLED)) {
        return 0;
    }
    for (i = 0; i < MP2_STAR_NUM; i++) {
        if (MP4(mp2Star->space[i]) != space) {
            continue;
        }
        if (i == MP2_STAR_ORDER(MP2_STAR_CUR)) {
            return 1;
        }
        if (i == MP2_BABY_SPOT) {
            return 2;
        }
        n = (MP2_FLAGS & MP2_FLAG_ALLUSED) ? MP2_STAR_NUM : MP2_STAR_CUR;
        for (j = 0; j < n; j++) {
            if (i == MP2_STAR_ORDER(j)) {
                return 3;
            }
        }
        return 0;
    }
    return 0;
}

void Mp2BabyBowserCreate(void)
{
    mp2BabyShown = -1;
    mp2BabyMdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_W01, MP2_FILE_BABY_BOWSER), NULL, 0);
    if (mp2BabyMdl != -1) {
        BoardModelScaleSet(mp2BabyMdl, 1.2f * MP2_MDL_SCALE, 1.2f * MP2_MDL_SCALE, 1.2f * MP2_MDL_SCALE); /* model 0x1D */
        BoardModelVisibilitySet(mp2BabyMdl, 0);
    }
    Mp2BabyMdlPlace();
}

s32 Mp2StarSpaceGet(s32 spot)
{
    if (mp2Star == NULL || spot < 0 || spot >= MP2_STAR_NUM) {
        return 1;
    }
    return MP4(mp2Star->space[spot]);
}

s16 Mp2BabyBowserMdlGet(void)
{
    return mp2BabyMdl;
}

void Mp2BabyBowserShow(BOOL on)
{
    if (mp2BabyMdl == -1) {
        return;
    }
    if (!on) {
        BoardModelVisibilitySet(mp2BabyMdl, 0);
        mp2BabyShown = -2;
        return;
    }
    mp2BabyShown = -2;
    Mp2BabyMdlPlace();
}

void Mp2BabyBowserKill(void)
{
    if (mp2BabyMdl != -1) {
        BoardModelKill(mp2BabyMdl);
        mp2BabyMdl = -1;
    }
}

/* the smoke (func_8010EB88 / func_8010F1FC / func_80108C0C): model 0x6F over a model, grows 1 -> 10 turning 20
   degrees an MP2 frame (D_80113678 steps 1.0), the swap happens, it shrinks back and goes */
void Mp2Puff(s16 at, s16 hide, s16 show, void (*swap)(void))
{
    s16 puff;
    Vec pos;
    float sc, rot = 0.0f;

    Item2SePlay(ITEM2_SE_SUIT);
    puff = BoardModelCreate(MP2_FILE_NUM(MP2_FILE_LB_PUFF), NULL, 0);
    BoardModelPosGet(at, &pos);
    pos.y += 30.0f * MP3_BOARD_UNIT;
    pos.z += 20.0f * MP3_BOARD_UNIT;
    if (puff != -1) {
        BoardModelPosSetV(puff, &pos);
        BoardModelLayerSet(puff, 2);
    }
    for (sc = 1.0f; sc < 10.0f; sc += 0.5f) {
        if (puff != -1) {
            BoardModelScaleSet(puff, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE);
            BoardModelRotSet(puff, 0.0f, 0.0f, rot); /* a flat 200 x 200 picture: it spins in its plane */
        }
        rot += 10.0f;
        HuPrcVSleep();
    }
    if (hide != -1) {
        BoardModelVisibilitySet(hide, 0);
    }
    if (show != -1) {
        BoardModelVisibilitySet(show, 1);
    }
    if (swap != NULL) {
        swap();
    }
    for (; sc >= 1.0f; sc -= 0.5f) {
        if (puff != -1) {
            BoardModelScaleSet(puff, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE);
            BoardModelRotSet(puff, 0.0f, 0.0f, rot); /* a flat 200 x 200 picture: it spins in its plane */
        }
        rot += 10.0f;
        HuPrcVSleep();
    }
    if (puff != -1) {
        BoardModelKill(puff);
    }
}

/* func_80108C0C: Multiplying Toads is over, the real Toads are back (func_80105EC4 / func_80105DDC) */
void Mp2ToadsBack(void)
{
    MP2_FLAGS &= ~MP2_FLAG_FAKE;
    Mp2StarTypesApply();
}

/* ---- the Star: Toad's half of func_80108E0C, the star scene func_80103548 ---- */
static s16 mp2ToadMdl = -1;

void Mp2ToadCreate(void)
{
    mp2ToadMdl = BoardModelCreate(MP2_FILE_NUM(MP2_FILE_TOAD), NULL, 0);
    if (mp2ToadMdl == -1) {
        return;
    }
    BoardModelScaleSet(mp2ToadMdl, 1.2f * MP2_MDL_SCALE, 1.2f * MP2_MDL_SCALE, 1.2f * MP2_MDL_SCALE); /* model 0x17 */
    BoardModelMotionStart(mp2ToadMdl, 0, HU3D_MOTATTR_LOOP); /* idle 8/2 baked in */
    BoardStarHostSet(mp2ToadMdl); /* stands on the star's Toad space (space.c BoardSpaceHostSet) */
}

void Mp2ToadKill(void)
{
    if (mp2ToadMdl != -1) {
        BoardModelKill(mp2ToadMdl);
        mp2ToadMdl = -1;
    }
}

/* an MP2 jingle: stream 0x200 + song (mk_mp2mus.py); the MP4 stream given when the disc lacks it (-1 none) */
static s32 Mp2JinglePlay(s32 song, s32 mp4)
{
    s32 st = HuAudSStreamPlay(0x200 + song);

    if (st < 0 && mp4 >= 0) {
        st = HuAudSStreamPlay(mp4);
    }
    return st;
}

/* func_80103548 (D_801136D4 0: the real Star from Toad, 1: Baby Bowser's fake one): it grows over the giver,
   flies to the player spinning and shrinking; the player cheers (stars + 1) or is let down */
static void Mp2StarScene(s32 player, s16 from, BOOL fake)
{
    s16 star;
    Vec pos, to;
    float sc = 0.0f, rot = 0.0f;
    s32 t, st;

    Item2SePlay(0x355, -1); /* D_801119D0 == 0 */
    star = BoardModelCreate(MP2_FILE_NUM(fake ? MP2_FILE_FAKE_STAR : MP2_FILE_CT_STAR), NULL, 0);
    BoardModelPosGet(from, &pos);
    pos.y += 10.0f * MP3_BOARD_UNIT;
    if (star != -1) {
        BoardModelLayerSet(star, 2);
        BoardModelPosSetV(star, &pos);
    }
    for (t = 0; t < 12; t++) {
        if (star != -1) {
            BoardModelScaleSet(star, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE);
        }
        sc += 0.25f;
        HuPrcVSleep();
    }
    for (t = 0; t < 6; t++) {
        if (star != -1) {
            BoardModelScaleSet(star, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE);
        }
        sc -= 0.2f;
        HuPrcVSleep();
    }
    MP2_SLEEP(20);
    Item2SePlay(0x32C, -1);
    BoardPlayerPosGet(player, &to);
    to.y -= 10.0f * MP3_BOARD_UNIT;
    for (t = 1; t <= 80; t++) {
        rot += 10.0f;
        sc -= 0.025f;
        if (sc < 0.0f) {
            sc = 0.0f;
        }
        if (star != -1) {
            BoardModelPosSet(star, pos.x + (to.x - pos.x) * t / 80.0f, pos.y + (to.y - pos.y) * t / 80.0f,
                pos.z + (to.z - pos.z) * t / 80.0f);
            BoardModelRotYSet(star, rot);
            BoardModelScaleSet(star, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE, sc * MP2_MDL_SCALE);
        }
        HuPrcVSleep();
    }
    if (star != -1) {
        BoardModelKill(star);
    }
    BoardPlayerMotBlendSet(player, 0, 15); /* func_8005670C: face the camera */
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!fake) {
        BoardAudSeqFadeOut(0, 1000);
        BoardPlayerMotionShiftSet(player, 7, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 5: the cheer */
        BoardPlayerStarsAdd(player, 1);
        HuAudFXPlay(8);
        st = Mp2JinglePlay(0x5C, 6); /* MP2 song 0x5C */
        BoardPlayerMotionEndWait(player);
        while (st >= 0 && msmStreamGetStatus(st) != 0) {
            HuPrcVSleep();
        }
    }
    else {
        BoardPlayerMotionShiftSet(player, 6, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP2 3: let down */
        st = Mp2JinglePlay(0x5D, -1);
        MP2_SLEEP(30);
        while (st >= 0 && msmStreamGetStatus(st) != 0) {
            HuPrcVSleep();
        }
    }
    MP2_SLEEP(60);
    BoardPlayerIdleSet(player);
}

/* func_80108E0C, the star's own spot (func_80102C3C == 1). TRUE = handled (MP4's star scene does not run) */
BOOL Mp2StarExec(s32 player, s32 space)
{
    s32 choice;
    s32 toad;
    s32 price;

    if (Mp2StarSpotKind(space) != 1) {
        return FALSE;
    }
    Mp3PlayerStop(player);
    toad = MP4(mp2Star->toad[MP2_STAR_ORDER(MP2_STAR_CUR)]);
    BoardPlayerMotBlendSet(player, 0, 15);
    BoardCameraViewSet(3);
    BoardCameraMotionWait();
    (void)toad;
    price = BowserModeStarTaxShow(); /* 20, or more under Bowser Mode's Star Tax */
    if (GWPlayer[player].bowser_suit) {
        Mp2SayIns(MP2_FACE_TOAD, 0x231, BoardPlayerGetCharMess(player), 0);
    }
    else if (MP2_FLAGS & MP2_FLAG_FAKE) {
        Mp2Say(MP2_FACE_TOAD, 0x22C, -1, -1);
    }
    if (GWStarsGet(player) >= 999) {
        Item2SePlay(0x120, -1);
        Mp2Say(MP2_FACE_TOAD, 0x22B, -1, -1);
    }
    else if (BoardPlayerCoinsGet(player) < price) {
        Item2SePlay(0x120, -1);
        Mp2Say(MP2_FACE_TOAD, 0x228, -1, -1);
    }
    else {
        Item2SePlay(0x11E, -1);
        while (1) {
            choice = Mp2Choose(MP2_FACE_TOAD, 0x227, 0, -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            Mp2CoinsAdd(player, -price);
            BowserModeStarBought();
            MP2_SLEEP(30);
            Mp2Say(MP2_FACE_TOAD, 0x229, -1, -1);
            Mp2StarScene(player, mp2ToadMdl != -1 ? mp2ToadMdl : BoardPlayerModelGet(player), FALSE);
            /* func_800573AC: the star moves on (Mp2StarNext through space.c), shown like every board */
            BoardStarShowNext(player);
            BoardMusStartBoard();
        }
        else {
            Mp2Say(MP2_FACE_TOAD, 0x22A, -1, -1);
        }
    }
    BoardCameraViewSet(1);
    BoardCameraTargetPlayerSet(player);
    BoardCameraMotionWait();
    return TRUE;
}

/* D_801122A4: the chance (of 100) that Baby Bowser hands 5 coins over instead, by rank */
static const u8 mp2BabyGiveTbl[4] = { 2, 5, 15, 20 };

/* func_80108E0C, Baby Bowser's spot (func_80102C3C == 2) */
BOOL Mp2BabyBowserExec(s32 player, s32 space)
{
    s32 coins;
    s32 pot;
    s32 choice;

    if (Mp2StarSpotKind(space) != 2) {
        return FALSE;
    }
    Mp3PlayerStop(player);
    coins = BoardPlayerCoinsGet(player);
    pot = Mp2Get16(&MP2_POT_HI, &MP2_POT_LO);
    if (!(MP2_FLAGS & MP2_FLAG_FAKE)) {
        Item2SePlay(0x363, -1);
    }
    if (GWPlayer[player].bowser_suit) {
        /* he takes Bowser for the real one */
        if (MP2_FLAGS & MP2_FLAG_FAKE) {
            Mp2Say(MP2_FACE_TOAD, 0x22F, -1, -1);
            Mp2Puff(mp2BabyMdl, -1, -1, Mp2ToadsBack); /* func_80108C0C */
            MP2_SLEEP(30);
            Mp2Say(MP2_FACE_BABY_BOWSER, 0x230, -1, -1);
            Mp2CoinsAdd(player, 20);
        }
        else if (pot == 0) {
            Mp2Say(MP2_FACE_BABY_BOWSER, 0x427, -1, -1);
            Mp2CoinsAdd(player, 20);
        }
        else {
            Mp2Say(MP2_FACE_BABY_BOWSER, 0x426, pot, -1);
            Mp2CoinsAdd(player, pot);
            Mp2Set16(&MP2_POT_HI, &MP2_POT_LO, 0);
        }
        MP2_SLEEP(30);
        return TRUE;
    }
    if (MP2_FLAGS & MP2_FLAG_FAKE) {
        /* Bowser's Multiplying Toads: Baby Bowser plays Toad and sells a Star that isn't one */
        if (GWPlayer[player].stars >= 999) {
            Item2SePlay(0x120, -1);
            Mp2Say(MP2_FACE_TOAD, 0x22B, -1, -1);
            return TRUE;
        }
        if (coins < 20) {
            Item2SePlay(0x120, -1);
            Mp2Say(MP2_FACE_TOAD, 0x228, -1, -1);
            return TRUE;
        }
        Item2SePlay(0x11E, -1);
        while (1) {
            choice = Mp2Choose(MP2_FACE_TOAD, 0x227, 0, -1);
            if (choice != 2) {
                break;
            }
            BoardViewMapExec(player);
        }
        if (choice == 0) {
            Mp2CoinsAdd(player, -20);
            MP2_SLEEP(30);
            Mp2Say(MP2_FACE_TOAD, 0x22D, -1, -1);
            Mp2Puff(mp2BabyMdl, -1, -1, Mp2ToadsBack); /* func_80108C0C */
            MP2_SLEEP(30);
            Mp2StarScene(player, mp2BabyMdl != -1 ? mp2BabyMdl : BoardPlayerModelGet(player), TRUE); /* func_801039E4 */
            Mp2Say(MP2_FACE_BABY_BOWSER, 0x22E, -1, -1);
        }
        else {
            Mp2Say(MP2_FACE_TOAD, 0x22A, -1, -1);
        }
        return TRUE;
    }
    if (coins == 0) {
        Mp2Say(MP2_FACE_BABY_BOWSER, 0x422, -1, -1);
        return TRUE;
    }
    Mp2Say(MP2_FACE_BABY_BOWSER, 0x421, -1, -1);
    if (BoardRandMod(100) < mp2BabyGiveTbl[BoardPlayerRankCalc(player) & 3]) {
        Mp2Say(MP2_FACE_BABY_BOWSER, 0x424, -1, -1);
        Mp2CoinsAdd(player, 5);
    }
    else if (coins >= 5) {
        Mp2Say(MP2_FACE_BABY_BOWSER, 0x423, -1, -1);
        Mp2Set16(&MP2_POT_HI, &MP2_POT_LO, pot + 5);
        Mp2CoinsAdd(player, -5);
    }
    else {
        Mp2Say(MP2_FACE_BABY_BOWSER, 0x425, coins, -1);
        Mp2Set16(&MP2_POT_HI, &MP2_POT_LO, pot + coins);
        Mp2CoinsAdd(player, -coins);
    }
    MP2_SLEEP(30);
    return TRUE;
}

/* ---- the coins piled by the bank (Western func_8010633C, Pirate func_8010633C ...): 5 coins (model 0x6C) at each
   of two spaces, one shown per 10 coins in the bank (rounded up) ---- */
static const float mp2BankCoinOfs[5][3] = { { 0.0f, 0.0f, 0.0f }, { -3.0f, 2.0f, -2.0f }, { 1.0f, 5.5f, -3.0f },
                                            { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f } };
static const float mp2BankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f },
                                            { 45.0f, 45.0f } };
static s16 mp2BankCoin[15] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static BOOL mp2BankDebt; /* Bowser Land's Bowser Bank (w49 func_801064C0): the piles shrink as the loans grow */

void Mp2BankCoinsShow(void)
{
    s32 bank = Mp2Get16(&MP2_BANK_HI, &MP2_BANK_LO);
    s32 n = mp2BankDebt ? 5 - (bank - 1) / 10 : (bank + 9) / 10;
    s32 i;

    if (mp2BankDebt && n <= 0) {
        n = 1;
    }
    if (n > 5) {
        n = 5;
    }
    for (i = 0; i < 15; i++) {
        if (mp2BankCoin[i] != -1) {
            BoardModelVisibilitySet(mp2BankCoin[i], i % 5 < n);
        }
    }
}

/* the bank's coin piles at up to three spaces (-1: none); debt: Bowser Land's Bowser Bank */
void Mp2BankCoinsCreate3(s32 mp2Space0, s32 mp2Space1, s32 mp2Space2, BOOL debt)
{
    s32 spaces[3];
    Vec pos;
    s32 i;

    spaces[0] = mp2Space0;
    spaces[1] = mp2Space1;
    spaces[2] = mp2Space2;
    mp2BankDebt = debt;
    for (i = 0; i < 15; i++) {
        mp2BankCoin[i] = -1;
        if (spaces[i / 5] < 0) {
            continue;
        }
        mp2BankCoin[i] = BoardModelCreate(MP2_FILE_NUM(MP2_FILE_CT_COIN), NULL, 0);
        if (mp2BankCoin[i] == -1) {
            continue;
        }
        BoardSpacePosGet(0, MP4(spaces[i / 5]), &pos);
        pos.x += mp2BankCoinOfs[i % 5][0] * MP3_BOARD_UNIT;
        pos.y += mp2BankCoinOfs[i % 5][1] * MP3_BOARD_UNIT;
        pos.z += mp2BankCoinOfs[i % 5][2] * MP3_BOARD_UNIT;
        BoardModelPosSetV(mp2BankCoin[i], &pos);
        BoardModelRotSet(mp2BankCoin[i], mp2BankCoinRot[i % 5][0], 0.0f, mp2BankCoinRot[i % 5][1]);
        BoardModelScaleSet(mp2BankCoin[i], MP2_MDL_SCALE, MP2_MDL_SCALE, MP2_MDL_SCALE);
    }
    Mp2BankCoinsShow();
}

void Mp2BankCoinsCreate(s32 mp2Space0, s32 mp2Space1)
{
    Mp2BankCoinsCreate3(mp2Space0, mp2Space1, -1, FALSE);
}

void Mp2BankCoinsKill(void)
{
    s32 i;

    for (i = 0; i < 15; i++) {
        if (mp2BankCoin[i] != -1) {
            BoardModelKill(mp2BankCoin[i]);
            mp2BankCoin[i] = -1;
        }
    }
    mp2BankDebt = FALSE;
}

s32 Mp2BankGet(void)
{
    return Mp2Get16(&MP2_BANK_HI, &MP2_BANK_LO);
}

void Mp2BankSet(s32 coins)
{
    Mp2Set16(&MP2_BANK_HI, &MP2_BANK_LO, coins);
}

/* ---- Koopa Bank (func_8010964C): passing pays 5 coins in (all, if less), landing takes the reserves ---- */
void Mp2BankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = Mp2Get16(&MP2_BANK_HI, &MP2_BANK_LO);

    Mp3PlayerStop(player);
    if (!landing) {
        if (coins == 0) {
            Mp2Say(MP2_FACE_KOOPA_BANK, 0x18, bank, -1);
        }
        else if (coins < 5) {
            Mp2Say(MP2_FACE_KOOPA_BANK, 0x17, coins, bank + coins);
            Mp2Set16(&MP2_BANK_HI, &MP2_BANK_LO, bank + coins);
            Mp2CoinsAdd(player, -coins);
        }
        else {
            Mp2Say(MP2_FACE_KOOPA_BANK, 0x16, bank + 5, -1);
            Mp2Set16(&MP2_BANK_HI, &MP2_BANK_LO, bank + 5);
            Mp2CoinsAdd(player, -5);
        }
    }
    else if (bank != 0) {
        Mp2Say(MP2_FACE_KOOPA_BANK, 0x19, bank, -1);
        Mp2CoinsAdd(player, bank);
        Mp2Set16(&MP2_BANK_HI, &MP2_BANK_LO, 0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* the joy pose */
        MP2_SLEEP(15);
    }
    else {
        Mp2Say(MP2_FACE_KOOPA_BANK, 0x1A, 0, -1);
    }
    Mp2BankCoinsShow();
    BoardPlayerIdleSet(player);
}

/* ---- Item Shop (func_80109B30): Koopa sells MP2's items; under another item rule, that rule's shop ---- */
void Mp2ShopExec(s32 player)
{
    if (Item1On()) {
        return; /* Mario Party 1 items: no shops */
    }
    Mp3PlayerStop(player);
    if (Item2On()) {
        Item2ShopFaceExec(player, MP2_FACE_KOOPA_SHOP);
    }
    else {
        Item3ShopExec(player, ITEM3_SHOP_TOAD, FALSE);
    }
    BoardPlayerIdleSet(player);
}

/* ---- Boo (func_8010BA48): steal coins (5) or a Star (50) ---- */
void Mp2BooExec(s32 player)
{
    Mp3PlayerStop(player);
    Item2BooExec(player, FALSE);
    BoardPlayerIdleSet(player);
}

/* ---- Keyed Gates (func_80108424 / func_8010871C): with a Skeleton Key the gate opens onto 'open', else the way
   goes on to 'shut' (MP4 space ids). Walking the other way past it nothing happens. ---- */
BOOL Mp2GateExec(s32 player, s32 space, s32 open, s32 shut)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    BOOL ahead = FALSE;
    BOOL opened = FALSE;
    s32 i, next;

    for (i = 0; i < sp->link_cnt; i++) {
        if (sp->link[i] == open) {
            ahead = TRUE;
        }
    }
    if (!ahead) {
        return FALSE;
    }
    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == (Item2On() ? ITEM2_ITEM(ITEM2_SKELETON_KEY) : ITEM3_ITEM(ITEM3_SKELETON_KEY))) {
            opened = Item3GateKeyAsk(player);
            break;
        }
    }
    next = opened ? open : shut;
    Mp3NavLinksSet(space, 1, &next);
    if (opened) {
        Item2SePlay(ITEM2_SE_GATE);
    }
    return opened;
}

/* ---- landing on the spaces every MP2 board has ---- */
BOOL Mp2LandExec(s32 player, s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3;
            Mp2BankExec(player, TRUE);
            return TRUE;

        case MP3_MP4TYPE_CHANCE:
            GWPlayer[player].color = 3;
            Mp2ChanceExec(player, FALSE);
            return TRUE;

        case 3: /* Bowser Space: MP2's Bowser (mp2bowser.c); Bowser Mode keeps its own Bowser */
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2; /* red, as the MP3 port (MP2's colour for it not checked) */
            Mp2BowserExec(player);
            return TRUE;
    }
    return FALSE;
}

/* func_80059FD0: how many players are ahead (stars x 1000 + coins) */
s32 Mp2RankGet(s32 player)
{
    s32 i, n = 0;
    s32 me = GWStarsGet(player) * 1000 + BoardPlayerCoinsGet(player);

    for (i = 0; i < 4; i++) {
        if (i != player && GWStarsGet(i) * 1000 + BoardPlayerCoinsGet(i) > me) {
            n++;
        }
    }
    return n;
}

/* an MP4 items[] entry as its MP2 item number (MP3 rule: the Skeleton Key counts as MP2's) */
static s32 Mp2ItemNoGet(s32 item)
{
    if (ITEM2_ITEM_IS(item)) {
        return ITEM2_OF_ITEM(item);
    }
    if (item == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
        return ITEM2_SKELETON_KEY;
    }
    return -1;
}

/* MP2 character numbers: Mario Luigi Peach Yoshi Wario DK; MP4's Daisy, Waluigi and the guests have none */
static s32 Mp2CharNoGet(s32 player)
{
    s32 c = GWPlayer[player].character;

    if (c < 0 || c > 5 || CharGuestGet(c) != CHAR_GUEST_NONE) {
        return -1;
    }
    return c;
}

/* ---- CPU decision trees (MP2 main func_80044800; tables from mp2-port/boards/tools/mk_mp2_tree.py) ---- */
static BOOL Mp2ComNodeTest(s32 player, const Mp2ComNode *n, s32 (*work)(s32 k))
{
    u32 d = n->data;
    s32 i, k, v, w;
    const s16 *sp;

    switch (n->type) {
        case 0:
            return TRUE;
        case 1: /* coins >= data */
            return BoardPlayerCoinsGet(player) >= (s32)d;
        case 2: /* the Star is at one of the masked spots (flags 0x46 + i clear) */
            return (MP2_FLAGS & MP2_FLAG_SHUFFLED) && MP2_STAR_ORDER(MP2_STAR_CUR) < MP2_STAR_NUM
                && (d & (1 << MP2_STAR_ORDER(MP2_STAR_CUR))) != 0;
        case 3: /* (1 << (steps left - 1)) & data */
            v = GWPlayer[player].roll - 1;
            return v >= 0 && v < 32 && (d & (1 << v)) != 0;
        case 4: /* board work word compare */
            k = (d >> 20) & 0xFF;
            v = (s16)(d & 0xFFFF);
            w = work ? work(k) : 0;
            switch ((d >> 16) & 0xF) {
                case 0: return w == v;
                case 1: return w != v;
                case 2: return w < v;
                case 3: return w <= v;
                case 4: return w > v;
                case 5: return w >= v;
            }
            return FALSE;
        case 5: /* (1 << rank) & data */
            return (d & (1 << Mp2RankGet(player))) != 0;
        case 6:
            return n->fn ? n->fn() : FALSE;
        case 7: /* turns gone >= data */
            return GWSystem.turn - 1 >= (s32)d;
        case 8: /* holds item data (MP2 item number) */
            for (i = 0; i < 3; i++) {
                if (GWPlayer[player].items[i] >= 0 && Mp2ItemNoGet(GWPlayer[player].items[i]) == (s32)d) {
                    return TRUE;
                }
            }
            return FALSE;
        case 9: /* Baby Bowser at one of the masked spots */
            return MP2_BABY_SPOT < MP2_STAR_NUM && (d & (1 << MP2_BABY_SPOT)) != 0;
        case 10: /* steps left >= data */
            return GWPlayer[player].roll >= (s32)d;
        case 11: /* on one of the spaces (chain place) */
        case 13:
            for (sp = n->spaces; sp && *sp >= 0; sp++) {
                if (GWPlayer[player].space_curr == *sp) {
                    return TRUE;
                }
            }
            return FALSE;
        case 12: /* another player is on one of them */
        case 14:
        case 17:
            for (i = 0; i < 4; i++) {
                if (n->type == 17 ? i != (s32)(d >> 24) : i == player) {
                    continue;
                }
                for (sp = n->spaces; sp && *sp >= 0; sp++) {
                    if (GWPlayer[i].space_curr == *sp) {
                        return TRUE;
                    }
                }
            }
            return FALSE;
        case 15: /* fewer than data coins */
            return BoardPlayerCoinsGet(player) < (s32)d;
        case 16: /* the character is data (MP2 character number) */
            return Mp2CharNoGet(player) == (s32)d;
    }
    return TRUE;
}

s32 Mp2ComTreeRun(s32 player, const Mp2ComNode *tree, s32 (*work)(s32 k))
{
    const Mp2ComNode *n = tree;
    s32 pct, answer;

    while (1) {
        if (Mp2ComNodeTest(player, n, work)) {
            if (n->sub >= 0) {
                n = &tree[n->sub];
                continue;
            }
            break;
        }
        n++;
    }
    pct = GWPlayer[player].diff == 0 ? (n->leaf & 0xFF) : ((n->leaf >> 8) & 0xFF);
    answer = (n->leaf >> 16) & 1;
    return BoardRandMod(100) < pct ? answer : answer ^ 1;
}
