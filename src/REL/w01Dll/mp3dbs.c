/* Deep Bloober Sea (Mario Party 3 board 2, ROM overlay 0x49 = decomp src/overlays/w02, nearly all asm) in Toad's
 * Midway Madness' slot (Kyle 2026-12-16). The picture, camera, space icons and walking rules are main.dol's
 * (board/mp3board.c); the Bowser space and Chance Time are every MP3 board's (mp3cw.c, Mp3BowserExec /
 * Mp3ChanceExec); this file is the board's own part. Data: data/w32.bin (mp3-port/deep-bloober-sea/tools/make_w32.py,
 * files 46-66 = w31.bin's shared MP3 event files).
 *
 * Read from the overlay (w02 asm, Deep Bloober Sea thread 12-16):
 *  - func_80107830 (MB2_ObjectSetup): star spots D_8011C690 { 30 40 21 7 65 92 76 86 }, Toad's spots D_8011C6A0
 *    { 94-101 }, star shuffle tables D_8011C660 / D_8011C670, arrows at 0x69 / 0x73;
 *  - common events D_8011D688: stars, Koopa Bank 33 / 75 (func_8010A3C4), Item Shops 105 / 115 (func_8010B1C8),
 *    gate doors 106 / 107 (func_80108620); Boo D_8011D700 121 (func_8010D9E4); bank coins at 0x6F / 0x71;
 *  - walking events D_8011D9CC (forks, merges, gates 133-136, the torpedo crossing 125): run in a MIPS emulator
 *    over the board's chains (deep-bloober-sea/tools/nav2.py) -> include/mp3board/dbs_nav.inc;
 *  - the torpedo crossing (func_80118480 + func_80117E70): walking past the submarine at 125 from 0x0A / 0x57 you
 *    pick a way on (the fork), "Hey! Hold it!" (0x600), then press one of four torpedo buttons (MP3's button panel,
 *    w32 files 70-75); GwSystem+0x3E =
 *    buttons already pressed, +0x40 = the real one. The real one fires: "You've been blown off course." (0x601),
 *    you go the other way, the buttons reset and a new real one is drawn (MBRand(4)).
 *  - Happening (MBHatenaFuncSet func_8011B8A0): on 0x50-0x55 func_80119DB0 (0x400, DbsBlowExec), elsewhere
 *    func_8011B038: Baby Bloober (0x500) calls his mommy, whose tentacle (0x13/0x16A = w32 file 67) comes down,
 *    lifts the player over to the paired space D_8011D9A4 and goes back up.
 */
#include "game/board/main.h"
#include "game/board/model.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/star.h"
#include "game/board/shop.h"
#include "game/board/lottery.h"
#include "game/board/boo_house.h"
#include "game/board/window.h"
#include "game/board/audio.h"
#include "game/board/mp3board.h"
#include "game/board/item3.h"
#include "game/board/com.h"
#include "game/audio.h"
#include "game/data.h"
#include "game/gamework_data.h"
#include "game/gamework.h"
#include "game/process.h"
#include "game/hu3d.h"
#include "game/bowser_mode.h"
#include "game/hsfex.h"
#include "game/objsub.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/pad.h"
#include "game/sprite.h"
#include "game/chrman.h"
#include "dolphin/dvd.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "stdio.h"

void DeepBlooberCreate(void);
void DeepBlooberDestroy(void);

#define DBS_FILE(n) DATA_MAKE_NUM(DATADIR_W01, (n))
#define MP4(mp3) ((mp3) + 1) /* MP4 space id of an MP3 space index */
#define DBS_U MP3_BOARD_UNIT
#define DBS_MDL (0.1f * DBS_U) /* MBBackMdlScaleGet (0.1) in MP4 units */
#define DBS_SLEEP(mp3Frames) HuPrcSleep((mp3Frames) * 2)
static void DbsMasuPos(s32 mp3, Vec *out);
static void DbsVoicePlay(s32 player, s32 mp3Se);
static s32 DbsMotCreate(s32 player, s32 mp3Mot, s32 mp4Mot);
/* MP3 board moves (func_80017BB8 numbers = data/mp3mot_<hero>.bin files) and the MP4 mariomot move a guest or a
 * disc without the MP3 moves gets instead */
#define DBS_MOT_SWIM 0x3D, 0x03      /* swimming against the current (then 0x3B while A is mashed) */
#define DBS_MOT_SWIM_HARD 0x3B, 0x03
#define DBS_MOT_BLOWN 0x3C, 0x0A     /* blown out of the current */
#define DBS_MOT_LAND 0x07, 0x09      /* landing from it */
#define DBS_MOT_TORP_HIT 0x1A, 0x0A  /* thrown by the torpedo */
#define DBS_MOT_TORP_UP 0x0F, 0x09   /* getting up after it */

/* ---- MP3 text (dir 0x06 the board's events, 0x12 the Koopa Bank, 0x41 the Skeleton Key; mk_item3_mes.py) ---- */
typedef struct {
    u16 id;
    const char *text;
} DbsMes;

static const DbsMes dbsMesTbl[] = {
#include "mp3board/dbs_mes.inc"
};

static u32 DbsMesGet(s32 id)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(dbsMesTbl) / sizeof(dbsMesTbl[0])); i++) {
        if (dbsMesTbl[i].id == id) {
            return PPC_INTERN_MES_PTR(dbsMesTbl[i].text);
        }
    }
    return PPC_INTERN_MES_PTR("\x0B?\xFF");
}

static char dbsNumText[2][8];

static void DbsSay(s32 id, s32 num0, s32 num1)
{
    BoardWinCreate(2, DbsMesGet(id), -1);
    if (num0 >= 0) {
        sprintf(dbsNumText[0], "%d", num0);
        BoardWinInsertMesSet(PPC_MES_PTR(dbsNumText[0]), 0);
    }
    if (num1 >= 0) {
        sprintf(dbsNumText[1], "%d", num1);
        BoardWinInsertMesSet(PPC_MES_PTR(dbsNumText[1]), 1);
    }
    BoardWinWait();
    BoardWinKill();
    HuPrcVSleep();
}

/* ---- paths ---- */
#include "mp3board/dbs_nav.inc"

/* ---- board_data (32 bytes, cleared for a new game): 0-3 back spaces (mp3board.c), 4-5 bank coins, 6 star index,
   7 flags, 8-15 star order, 16 torpedo buttons pressed (GwSystem+0x3E), 17 the real button (GwSystem+0x40) ---- */
#define DBS_BANK_HI (GWSystem.board_data[4])
#define DBS_BANK_LO (GWSystem.board_data[5])
#define DBS_STAR_CUR (GWSystem.board_data[6])
#define DBS_FLAGS (GWSystem.board_data[7])
#define DBS_STAR_ORDER(i) (GWSystem.board_data[8 + (i)])
#define DBS_TORP_PRESSED (GWSystem.board_data[16])
#define DBS_TORP_REAL (GWSystem.board_data[17])
#define DBS_FLAG_SHUFFLED 0x01
#define DBS_FLAG_ROUND2 0x02
#define DBS_FLAG_TORP 0x04 /* the real button was drawn */

static const u8 dbsStarInit[8] = { 0, 1, 2, 3, 5, 4, 6, 7 };     /* D_8011C660 */
static const u8 dbsStarEarliest[8] = { 0, 0, 0, 0, 0, 1, 1, 1 }; /* D_8011C670 */

static void DbsStarShuffle(void)
{
    u8 order[8];
    u8 cons[8];
    s32 i, a, b, t;

    for (i = 0; i < 8; i++) {
        order[i] = dbsStarInit[i];
        cons[i] = dbsStarEarliest[i];
    }
    for (i = 0; i < 60; i++) {
        a = BoardRandMod(8);
        b = BoardRandMod(8);
        if (a != b && a >= cons[b] && b >= cons[a]) {
            t = order[a];
            order[a] = order[b];
            order[b] = t;
            t = cons[a];
            cons[a] = cons[b];
            cons[b] = t;
        }
    }
    for (i = 0; i < 8; i++) {
        DBS_STAR_ORDER(i) = order[i];
    }
}

static s32 DbsStarNext(s32 placed)
{
    s32 last;

    if (!(DBS_FLAGS & DBS_FLAG_SHUFFLED)) {
        DbsStarShuffle();
        DBS_STAR_CUR = 0;
        DBS_FLAGS |= DBS_FLAG_SHUFFLED;
        return DBS_STAR_ORDER(0);
    }
    if (placed) {
        if (++DBS_STAR_CUR >= 8) {
            last = DBS_STAR_ORDER(7);
            DBS_STAR_CUR = 0;
            DBS_FLAGS |= DBS_FLAG_ROUND2;
            DbsStarShuffle();
            if (last == DBS_STAR_ORDER(0)) {
                DBS_STAR_ORDER(0) = DBS_STAR_ORDER(7);
                DBS_STAR_ORDER(7) = last;
            }
        }
    }
    return DBS_STAR_ORDER(DBS_STAR_CUR & 7);
}

/* ---- Koopa Bank (func_8010A3C4 at 33 / 75) + its coin pile (MP3 model 0x1E = w32 file 57 at 0x6F / 0x71,
   offsets D_8011C774, the same as Chilly Waters') ---- */
#define DBS_FILE_BANK_COIN 57
static const s16 dbsBankMasu[2] = { 0x6F, 0x71 };
static const float dbsBankCoinOfs[5][3] = {
    { -3.0f, 0.0f, -2.0f }, { 0.0f, 2.0f, 2.0f }, { 1.0f, 5.5f, -3.0f }, { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f }
};
static const float dbsBankCoinRot[5][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { -15.0f, 0.0f }, { 20.0f, -30.0f }, { 45.0f, 45.0f } };
static s16 dbsBankCoinMdl[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

static s32 DbsBankGet(void)
{
    return (DBS_BANK_HI << 8) | DBS_BANK_LO;
}

static void DbsBankCoinHide(void)
{
    s32 count = (DbsBankGet() + 9) / 10;
    s32 i;

    if (count > 5) {
        count = 5;
    }
    for (i = 0; i < 10; i++) {
        if (dbsBankCoinMdl[i] >= 0) {
            BoardModelVisibilitySet(dbsBankCoinMdl[i], (i % 5) < count);
        }
    }
}

static void DbsBankCoinCreate(void)
{
    Vec pos;
    s32 i, slot;

    for (i = 0; i < 10; i++) {
        slot = i % 5;
        dbsBankCoinMdl[i] = BoardModelCreate(DBS_FILE(DBS_FILE_BANK_COIN), NULL, 1);
        BoardSpacePosGet(0, MP4(dbsBankMasu[i / 5]), &pos);
        BoardModelPosSet(dbsBankCoinMdl[i], pos.x + dbsBankCoinOfs[slot][0] * DBS_U, pos.y + dbsBankCoinOfs[slot][1] * DBS_U,
            pos.z + dbsBankCoinOfs[slot][2] * DBS_U);
        BoardModelRotSet(dbsBankCoinMdl[i], dbsBankCoinRot[slot][0], 0.0f, dbsBankCoinRot[slot][1]);
        BoardModelScaleSet(dbsBankCoinMdl[i], DBS_MDL, DBS_MDL, DBS_MDL);
    }
    DbsBankCoinHide();
}

static void DbsBankCoinKill(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        if (dbsBankCoinMdl[i] >= 0) {
            BoardModelKill(dbsBankCoinMdl[i]);
            dbsBankCoinMdl[i] = -1;
        }
    }
}

static void DbsBankSet(s32 coins)
{
    if (coins < 0) {
        coins = 0;
    }
    if (coins > 9999) {
        coins = 9999;
    }
    DBS_BANK_HI = (u8)(coins >> 8);
    DBS_BANK_LO = (u8)coins;
    DbsBankCoinHide();
}

static void DbsBankExec(s32 player, BOOL landing)
{
    s32 coins = BoardPlayerCoinsGet(player);
    s32 bank = DbsBankGet();
    s16 stand;

    /* Kyle 12-17: the player stops and the Koopa Bank stand springs up beside the space (MP3 model 0x32) */
    stand = Mp3StandUp(player, MP3_STAND_BANK);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    if (!landing) {
        if (coins > 0 && coins < 5) {
            DbsSay(0x1201, coins, bank + coins);
            DbsBankSet(bank + coins);
            BoardPlayerCoinsAdd(player, -coins);
            HuAudFXPlay(14);
        }
        else if (coins == 0) {
            DbsSay(0x1202, bank, -1);
        }
        else {
            DbsSay(0x1200, bank + 5, -1);
            DbsBankSet(bank + 5);
            BoardPlayerCoinsAdd(player, -5);
            HuAudFXPlay(14);
        }
    }
    else if (bank != 0) {
        DbsSay(0x1203, bank, -1);
        BoardPlayerCoinsAdd(player, bank);
        HuAudFXPlay(7);
        DbsBankSet(0);
        BoardPlayerMotionShiftSet(player, 12, 0.0f, 8.0f, HU3D_MOTATTR_NONE); /* MP3 motion 5: happy */
        HuPrcSleep(30);
    }
    else {
        DbsSay(0x1204, -1, -1);
    }
    BoardPlayerIdleSet(player);
    Mp3StandDown(stand);
}

/* ---- Skeleton Key gates (func_8010985C at 133 / 135 walking forward, 134 / 136 walking back; the gate itself is
   0x6A / 0x6B). Without a key, or keeping it, the player turns round (MP3: MBMoveNextMasuSet back + reverse) ---- */
static BOOL DbsHasKey(s32 player)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (GWPlayer[player].items[i] == ITEM3_ITEM(ITEM3_SKELETON_KEY)) {
            return TRUE;
        }
    }
    return FALSE;
}

static void DbsGateExec(s32 player, s32 space)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 gate = -1;
    s32 back = -1;
    s32 i;
    s32 next;

    for (i = 0; i < sp->link_cnt; i++) {
        if (sp->link[i] == MP4(0x6A) || sp->link[i] == MP4(0x6B)) {
            gate = sp->link[i];
        }
        else if (!(BoardSpaceFlagGet(0, sp->link[i]) & 0x06000000)) {
            back = sp->link[i];
        }
    }
    if (gate < 0 || back < 0) {
        return; /* coming out through the gate: nothing to open */
    }
    if (DbsHasKey(player)) {
        next = Item3GateKeyAsk(player) ? gate : back;
    }
    else {
        DbsSay(0x4106, -1, -1); /* "You don't have a Skeleton Key, so you can't open the gate." */
        next = back;
    }
    Mp3NavLinksSet(space, 1, &next);
}

/* ---- the torpedo crossing at 125 (func_80118480 / func_80117E70) ---- */
#define DBS_FILE_TORP 70 /* 70 button panel (0x13/0x1E1), 71-74 buttons 1-4 (0x1E2-0x1E5), 75 pointing hand (0x1E6) */

static void DbsSprPos(s16 grp, s32 m, float x, float y)
{
    HuSprPosSet(grp, m, 288.0f + (x - 160.0f) * 2.0f, y * 2.0f); /* MP3's 320 x 240 screen */
}

static s16 DbsHelpCreate(const char *mes, float y)
{
    float size[2];
    s16 win;

    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(mes));
    win = HuWinCreate(288.0f - size[0] / 2, y * 2.0f - size[1] / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(mes));
    return win;
}

/* func_80117E70: the panel at (160, 120), the buttons still up at x 160 + (-68 -23 23 68), the hand above the
 * picked one; stick left / right skip pressed buttons, A presses (0x18E). The COM waits 10 MP3 frames, every 3rd
 * maybe steps left (MBRand(5) == 0) or right (MBRand(5) == 0), then presses. */
static s32 DbsTorpPick(s32 player)
{
    static const float bx[4] = { -68.0f, -23.0f, 23.0f, 68.0f }; /* D_8011EB34 */
    static const char helpSel[] = M3G_STICK "\x85\x85\x85" "Select"; /* MP3 help 0x3000 */
    static const char helpOk[] = M3G_A "\x85\x85\x85" "Decide";      /* MP3 help 0x3001 */
    s16 grp, spr, win[2];
    s32 i, cur, last, timer = 10, port = GWPlayer[player].port;
    u32 btn;
    BOOL go = FALSE;

    if ((DBS_TORP_PRESSED & 0xF) == 0xF) {
        DBS_TORP_PRESSED = 0;
    }
    grp = HuSprGrpCreate(6);
    for (i = 0; i < 6; i++) {
        BoardSpriteCreate(DBS_FILE(DBS_FILE_TORP + i), (i == 0) ? 0x5DC : (i < 5) ? 0x5DA : 0x5D8, NULL, &spr);
        HuSprGrpMemberSet(grp, i, spr);
        HuSprAttrSet(grp, i, HUSPR_ATTR_LINEAR);
    }
    DbsSprPos(grp, 0, 160.0f, 120.0f);
    for (i = 0; i < 4; i++) {
        DbsSprPos(grp, 1 + i, 160.0f + bx[i], 112.0f);
        if (DBS_TORP_PRESSED & (1 << i)) {
            HuSprAttrSet(grp, 1 + i, HUSPR_ATTR_DISPOFF);
        }
    }
    for (cur = 0; cur < 3 && (DBS_TORP_PRESSED & (1 << cur)); cur++) { }
    DbsSprPos(grp, 5, 160.0f + bx[cur], 112.0f - 36.0f);
    win[0] = DbsHelpCreate(helpSel, 180.0f);
    win[1] = DbsHelpCreate(helpOk, 194.0f);
    while (!go) {
        HuPrcVSleep();
        btn = HuPadBtnDown[port] | HuPadDStkRep[port];
        HuPrcVSleep();
        btn |= HuPadBtnDown[port] | HuPadDStkRep[port];
        last = cur;
        if (GWPlayer[player].com) {
            if (--timer == 0) {
                go = TRUE;
            }
            else if (timer % 3 == 0) {
                btn = (BoardRandMod(5) == 0) ? PAD_BUTTON_LEFT : (BoardRandMod(5) == 0) ? PAD_BUTTON_RIGHT : 0;
            }
            else {
                btn = 0;
            }
        }
        else if (btn & PAD_BUTTON_A) {
            go = TRUE;
        }
        if (go) {
            Item3SePlay(0x18E, -1);
            break;
        }
        if (btn & PAD_BUTTON_LEFT) {
            do {
                if (--cur < 0) {
                    cur = 3;
                }
            } while (DBS_TORP_PRESSED & (1 << cur));
        }
        else if (btn & PAD_BUTTON_RIGHT) {
            do {
                if (++cur > 3) {
                    cur = 0;
                }
            } while (DBS_TORP_PRESSED & (1 << cur));
        }
        if (cur != last) {
            DbsSprPos(grp, 5, 160.0f + bx[cur], 112.0f - 36.0f);
        }
    }
    DbsSprPos(grp, 5, 160.0f + bx[cur], 112.0f - 16.0f); /* the hand presses it down */
    HuSprAttrSet(grp, 1 + cur, HUSPR_ATTR_DISPOFF);
    DBS_SLEEP(20);
    HuWinKill(win[0]);
    HuWinKill(win[1]);
    HuSprGrpKill(grp);
    return cur;
}

/* func_801087F8 / func_801088EC / func_80108870: the torpedo (0x13/0x16B, w32 file 76) lies at 0x7B; a pressed-in
 * button (0x13/0x16C, file 77) shows at 0x7C / 0x7E / 0x7F / 0x80 (x - 4, z - 2) for each button already pressed */
#define DBS_FILE_TORPEDO 76
#define DBS_FILE_TORP_CAP 77
static const s16 dbsTorpCapMasu[4] = { 0x7C, 0x7E, 0x7F, 0x80 }; /* D_8011C8E4 */
static s16 dbsTorpedoMdl = -1;
static s16 dbsTorpCapMdl[4] = { -1, -1, -1, -1 };

static void DbsTorpCapUpdate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (dbsTorpCapMdl[i] >= 0) {
            BoardModelVisibilitySet(dbsTorpCapMdl[i], (DBS_TORP_PRESSED >> i) & 1);
        }
    }
}

static void DbsTorpModelCreate(void)
{
    Vec pos;
    s32 i;

    dbsTorpedoMdl = BoardModelCreate(DBS_FILE(DBS_FILE_TORPEDO), NULL, 0);
    DbsMasuPos(0x7B, &pos);
    BoardModelPosSet(dbsTorpedoMdl, pos.x, pos.y, pos.z);
    BoardModelScaleSet(dbsTorpedoMdl, DBS_MDL, DBS_MDL, DBS_MDL);
    for (i = 0; i < 4; i++) {
        dbsTorpCapMdl[i] = BoardModelCreate(DBS_FILE(DBS_FILE_TORP_CAP), NULL, 0);
        DbsMasuPos(dbsTorpCapMasu[i], &pos);
        BoardModelPosSet(dbsTorpCapMdl[i], pos.x - 4.0f * DBS_U, pos.y, pos.z - 2.0f * DBS_U);
        BoardModelScaleSet(dbsTorpCapMdl[i], DBS_MDL, DBS_MDL, DBS_MDL);
    }
    DbsTorpCapUpdate();
}

static void DbsTorpModelKill(void)
{
    s32 i;

    if (dbsTorpedoMdl >= 0) {
        BoardModelKill(dbsTorpedoMdl);
        dbsTorpedoMdl = -1;
    }
    for (i = 0; i < 4; i++) {
        if (dbsTorpCapMdl[i] >= 0) {
            BoardModelKill(dbsTorpCapMdl[i]);
            dbsTorpCapMdl[i] = -1;
        }
    }
}

#define DBS_FILE_BLAST 79
#include "mp3board/dbs_blast.inc"
static s16 dbsBlastMdl = -1;

/* the blast's MP3 material colours at the model's motion time (MTN1 'cI' tracks: linear keys, MP3 frames) */
static void DbsBlastStep(void)
{
    HSFDATA *hsf;
    const u8 *a, *b;
    float t, f;
    s32 i, j, k, end;
    u8 c[4];

    if (dbsBlastMdl < 0 || BoardModelIDGet(dbsBlastMdl) < 0) {
        return;
    }
    hsf = Hu3DData[BoardModelIDGet(dbsBlastMdl)].hsf;
    if (hsf == NULL) {
        return;
    }
    for (i = 0; i < DBS_BLAST_MATS && i < hsf->materialNum; i++) {
        t = BoardModelMotionTimeGet(dbsBlastMdl) / 2.0f; /* keys at 2x the MP3 frame */
        k = dbsBlastStart[i];
        end = dbsBlastStart[i + 1] - 1;
        while (k < end && t >= dbsBlastKey[k][4]) {
            t -= dbsBlastKey[k][4];
            k++;
        }
        a = dbsBlastKey[k];
        b = (k < end) ? dbsBlastKey[k + 1] : a;
        f = (a[4] != 0) ? t / a[4] : 0.0f;
        if (f > 1.0f) {
            f = 1.0f;
        }
        for (j = 0; j < 4; j++) {
            c[j] = a[j] + (b[j] - a[j]) * f;
        }
        hsf->material[i].color[0] = c[0];
        hsf->material[i].color[1] = c[1];
        hsf->material[i].color[2] = c[2];
        hsf->material[i].invAlpha = 1.0f - c[3] / 255.0f;
    }
}

/* func_80118480: MBModelFileCreate(0x0B0013, -1, 10.0) at the player; func_8001C814(2, 0) takes the loop bit off,
 * func_8001C92C(0.5) = half speed; it stays there until the torpedo is back by the submarine */
static void DbsBlastCreate(Vec *pos)
{
    dbsBlastMdl = BoardModelCreate(DBS_FILE(DBS_FILE_BLAST), NULL, 0);
    if (dbsBlastMdl < 0) {
        dbsBlastMdl = -1;
        return;
    }
    BoardModelPosSetV(dbsBlastMdl, pos);
    BoardModelScaleSet(dbsBlastMdl, 10.0f * DBS_MDL, 10.0f * DBS_MDL, 10.0f * DBS_MDL);
    BoardModelMotionStart(dbsBlastMdl, 0, HU3D_MOTATTR_NONE);
    BoardModelMotionSpeedSet(dbsBlastMdl, 0.5f);
    DbsBlastStep();
}

static void DbsBlastKill(void)
{
    if (dbsBlastMdl >= 0) {
        BoardModelKill(dbsBlastMdl);
        dbsBlastMdl = -1;
    }
}

/* func_80118480 after the buttons: the player steps onto the way picked (0x82 towards 0x2A, 0x83 towards 0x0C) in 20
 * MP3 frames. The real button: the torpedo (0x18F) shoots from 0x7B at the player in 10 frames, blows up (0x190), and
 * the player is thrown over to the other way's point in 60 frames: 100 sin up and forward, 10 sin across, up to 3.25
 * times the size at the top ("Waaah!" 0x286 + character), lands, "You've been blown off course." (0x601). */
static void DbsTorpWalk(s32 player, s32 want, BOOL real)
{
    static const s16 dbsTorpWay[2] = { 0x82, 0x83 }; /* func_80118480 sp+0x38 */
    Vec from, stand, dest, tp, pos;
    s32 idx = (want == MP4(0x2A)) ? 0 : 1;
    s32 t, mot;
    float a, sc;

    BoardPlayerPosGet(player, &from);
    DbsMasuPos(dbsTorpWay[idx], &stand);
    BoardPlayerRotYSet(player, atan2d(stand.x - from.x, stand.z - from.z));
    BoardPlayerMotionShiftSet(player, 2, 0.0f, 4.0f, HU3D_MOTATTR_LOOP); /* MBPlayerMotionSet(0) walk at 0.5 */
    BoardPlayerMotionSpeedSet(player, 0.5f);
    for (t = 1; t <= 40; t++) {
        pos.x = from.x + (stand.x - from.x) * t / 40.0f;
        pos.y = from.y + (stand.y - from.y) * t / 40.0f;
        pos.z = from.z + (stand.z - from.z) * t / 40.0f;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    BoardPlayerMotionSpeedSet(player, 1.0f);
    if (!real) {
        BoardPlayerIdleSet(player);
        DBS_SLEEP(5);
        return;
    }
    Item3SePlay(0x18F, -1);
    DbsMasuPos(0x7B, &tp);
    for (t = 1; t <= 20; t++) { /* 10 MP3 frames */
        BoardModelPosSet(dbsTorpedoMdl, tp.x + (stand.x - tp.x) * t / 20.0f, tp.y + (stand.y - tp.y) * t / 20.0f,
            tp.z + (stand.z - tp.z) * t / 20.0f);
        if (t == 4) {
            BoardPlayerRotYSet(player, atan2d(tp.x - stand.x, tp.z - stand.z));
        }
        HuPrcVSleep();
    }
    BoardModelVisibilitySet(dbsTorpedoMdl, 0);
    Item3SePlay(0x190, -1);
    DbsBlastCreate(&stand);
    DbsMasuPos(dbsTorpWay[idx ^ 1], &dest);
    omVibrate(GWPlayer[player].port, 24, 4, 2); /* MBPlayerVibrate(4) */
    BoardPlayerRotYSet(player, 0.0f);
    mot = DbsMotCreate(player, DBS_MOT_TORP_HIT);
    BoardPlayerMotionShiftSet(player, mot, 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
    BoardPlayerMotionSpeedSet(player, 0.5f);
    DbsVoicePlay(player, 0x286);
    for (t = 0; t <= 120; t++) { /* angle 0..180 by 3 an MP3 frame; the camera follows over 60 frames */
        a = t * 1.5f;
        if (a < 90.0f) {
            pos.x = stand.x + (dest.x - stand.x) * a / 90.0f;
            pos.y = stand.y + (dest.y - stand.y) * a / 90.0f;
            pos.z = stand.z + (dest.z - stand.z) * a / 90.0f;
            sc = 1.0f + a / 40.0f;
        }
        else {
            pos = dest;
            sc = 1.0f + (180.0f - a) / 40.0f;
        }
        pos.x += 10.0f * sind(a) * DBS_U;
        pos.y += 100.0f * sind(a) * DBS_U;
        pos.z += 100.0f * sind(a) * DBS_U;
        BoardPlayerPosSetV(player, &pos);
        BoardPlayerScaleSet(player, sc, sc, sc);
        BoardCameraTargetSet(stand.x + (dest.x - stand.x) * t / 120.0f, stand.y + (dest.y - stand.y) * t / 120.0f,
            stand.z + (dest.z - stand.z) * t / 120.0f);
        DbsBlastStep();
        HuPrcVSleep();
    }
    BoardPlayerScaleSet(player, 1.0f, 1.0f, 1.0f);
    BoardPlayerPosSetV(player, &dest);
    BoardPlayerMotionSpeedSet(player, 1.0f);
    BoardPlayerIdleSet(player);
    BoardPlayerMotionKill(player, mot);
    BoardCameraTargetPlayerSet(player);
    for (t = 0; t < 40; t++) { /* HuPrcSleep(20) */
        DbsBlastStep();
        HuPrcVSleep();
    }
    BoardModelPosSet(dbsTorpedoMdl, tp.x, tp.y, tp.z); /* the torpedo is back by the submarine */
    BoardModelVisibilitySet(dbsTorpedoMdl, 1);
    DbsBlastKill(); /* MBModelKill(s7) */
    DbsSay(0x601, -1, -1); /* "You've been blown off course." */
    mot = DbsMotCreate(player, DBS_MOT_TORP_UP); /* MBPlayerMotionSet(6) + MBPlayerMotionWait */
    BoardPlayerMotionShiftSet(player, mot, 0.0f, 4.0f, HU3D_MOTATTR_NONE);
    HuPrcVSleep();
    while (!BoardPlayerMotionEndCheck(player)) {
        HuPrcVSleep();
    }
    BoardPlayerIdleSet(player);
    BoardPlayerMotionKill(player, mot);
}

static void DbsTorpedoExec(s32 player, s32 space)
{
    s32 back = Mp3NavBackGet(player);
    s32 want, other, pick, next;

    if (back != MP4(0x0A) && back != MP4(0x57)) {
        return; /* from the far side: the plain fork (D_8011D938 / D_8011D940) */
    }
    if (!(DBS_FLAGS & DBS_FLAG_TORP)) {
        DBS_TORP_REAL = BoardRandMod(4);
        DBS_FLAGS |= DBS_FLAG_TORP;
    }
    /* the way on first (func_80115FEC: the fork arrows), then "Hey! Hold it!" (0x600) and the buttons */
    want = BoardPlayerJunctionPick(player);
    if (want != MP4(0x0C) && want != MP4(0x2A)) {
        return;
    }
    other = (want == MP4(0x0C)) ? MP4(0x2A) : MP4(0x0C);
    BoardPlayerMotBlendSet(player, 0, 15);
    while (!BoardPlayerMotBlendCheck(player)) {
        HuPrcVSleep();
    }
    DbsSay(0x600, -1, -1);
    pick = DbsTorpPick(player);
    if (pick != DBS_TORP_REAL) {
        DBS_TORP_PRESSED |= (1 << pick);
        DbsTorpCapUpdate();
    }
    DbsTorpWalk(player, want, pick == DBS_TORP_REAL);
    if (pick == DBS_TORP_REAL) {
        DBS_TORP_PRESSED = 0; /* MBRand(4): a new real one */
        DBS_TORP_REAL = BoardRandMod(4);
        next = other;
    }
    else {
        next = want;
    }
    DbsTorpCapUpdate();
    Mp3NavLinksSet(space, 1, &next);
    BoardPlayerIdleSet(player);
}

/* ---- Happening (func_8011B8A0 -> func_8011B038): Mommy Bloober carries the player across ---- */
#define DBS_FILE_TENTACLE 67
#define DBS_CAM_MASU 0x72 /* MBMasuGet(0x72): where the camera looks first (Mommy Bloober) */
static const s16 dbsCarryTbl[10][2] = { /* D_8011D9A4: from, to */
    { 15, 46 }, { 47, 16 }, { 17, 49 }, { 18, 50 }, { 51, 19 }, { 52, 20 }, { 25, 58 }, { 59, 26 }, { 27, 60 }, { 61, 28 }
};

/* MP3's own move for a hero when its data/mp3mot_<hero>.bin is on the disc (v17z347), else the MP4 move */
static s32 DbsMotCreate(s32 player, s32 mp3Mot, s32 mp4Mot)
{
    static const char *arcName[8] = {
        "data/mp3mot_mario.bin", "data/mp3mot_luigi.bin", "data/mp3mot_peach.bin", "data/mp3mot_yoshi.bin",
        "data/mp3mot_wario.bin", "data/mp3mot_donkey.bin", "data/mp3mot_daisy.bin", "data/mp3mot_waluigi.bin",
    };
    static s8 arcState[8]; /* 0 unknown, 1 on the disc, 2 missing */
    s32 chr = GWPlayer[player].character;
    s32 mot;

    if (chr >= 0 && chr < 8 && CharGuestGet(chr) < 0) {
        if (arcState[chr] == 0) {
            arcState[chr] = (DVDConvertPathToEntrynum((char *)arcName[chr]) >= 0) ? 1 : 2;
        }
        if (arcState[chr] == 1) {
            mot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MP3MOT0, mp3Mot) + (chr << 16));
            if (mot >= 0) {
                return mot;
            }
        }
    }
    return BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4Mot));
}

static void DbsMasuPos(s32 mp3, Vec *out)
{
    BoardSpacePosGet(0, MP4(mp3), out);
}

static void DbsWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x20); /* MP3 WipeCreateOut/In(4, 0x10): 16 MP3 frames */
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* MBCameraFocusVecSet + MBPlayerPosMoveCreate(cam, to, 20): a 20 MP3 frame pan; a cut behind a wipe when 'cut' */
static void DbsCamMove(Vec *from, Vec *to, BOOL cut)
{
    s32 t;
    float f;

    if (cut) {
        DbsWipe(WIPE_MODE_OUT);
        BoardCameraTargetSet(to->x, to->y, to->z);
        BoardCameraMoveSet(0);
        HuPrcVSleep();
        BoardCameraMoveSet(1);
        DbsWipe(WIPE_MODE_IN);
        return;
    }
    for (t = 1; t <= 40; t++) {
        f = t / 40.0f;
        BoardCameraTargetSet(from->x + (to->x - from->x) * f, from->y + (to->y - from->y) * f, from->z + (to->z - from->z) * f);
        HuPrcVSleep();
    }
}

/* MBCamera3Dto2D: on MP3's 320 x 240 screen inside x 24..296, y 12..228 */
static BOOL DbsOnScreen(Vec *pos)
{
    Vec out;

    Hu3D3Dto2D(pos, 1, &out);
    out.x *= 320.0f / 576.0f;
    out.y *= 240.0f / 480.0f;
    return out.x >= 24.0f && out.x <= 296.0f && out.y >= 12.0f && out.y <= 228.0f;
}

static void DbsTentacleSet(s16 mdl, Vec *pos, float lift, float ang)
{
    BoardModelPosSet(mdl, pos->x, pos->y + lift * DBS_U, pos->z);
    BoardModelRotSet(mdl, 0.0f, 0.0f, ang); /* the model matrix rows (cos, sin) (-sin, cos): a turn about z */
}

static void DbsCarryExec(s32 player, s32 mp3Space)
{
    Vec camPos, plPos, destPos, mid, cur, start;
    s32 dest = -1;
    s32 i, t;
    BOOL cut;
    s16 mdl;
    float a;

    for (i = 0; i < 10; i++) {
        if (dbsCarryTbl[i][0] == mp3Space) {
            dest = dbsCarryTbl[i][1];
        }
    }
    if (dest < 0) {
        return;
    }
    BoardPlayerPosGet(player, &plPos);
    DbsMasuPos(DBS_CAM_MASU, &camPos);
    DbsMasuPos(dest, &destPos);
    cut = !DbsOnScreen(&camPos);
    DbsCamMove(&plPos, &camPos, cut);
    DbsSay(0x500, -1, -1); /* Baby Bloober: "I'm gonna get my mommy to move you ..." */
    mid.x = (plPos.x + destPos.x) * 0.5f;
    mid.y = (plPos.y + destPos.y) * 0.5f;
    mid.z = (plPos.z + destPos.z) * 0.5f;
    DbsCamMove(&camPos, &mid, cut);

    /* the tentacle comes down onto the player: lift 150 sin(a), turn 180 - a, a = 90..180 by 3 an MP3 frame */
    mdl = BoardModelCreate(DBS_FILE(DBS_FILE_TENTACLE), NULL, 0);
    BoardModelScaleSet(mdl, DBS_MDL, DBS_MDL, DBS_MDL);
    for (t = 0; t <= 60; t++) {
        a = 90.0f + t * 1.5f;
        DbsTentacleSet(mdl, &plPos, 150.0f * sind(a), 180.0f - a);
        HuPrcVSleep();
    }
    /* MBMoveMasuSet: the player now stands on the far space; others there step aside (MBPlayerPosFixSet) */
    GWPlayer[player].space_curr = MP4(dest);
    Mp3NavBackSet(player, 0);
    BoardPlayerMoveAwayStartCurr(MP4(dest), 1);
    Item3SePlay(0x191, -1);
    omVibrate(GWPlayer[player].port, 36, 4, 2); /* MBPlayerVibrateObjCreate(-1, 2, 5) for the flight */
    /* both fly over in 18 MP3 frames: the player hops 50 sin(a), the tentacle swings -30 sin(a), a = 0..180 by 10 */
    start = plPos;
    for (t = 0; t <= 36; t++) {
        a = t * 5.0f;
        cur.x = start.x + (destPos.x - start.x) * (t / 36.0f);
        cur.y = start.y + (destPos.y - start.y) * (t / 36.0f);
        cur.z = start.z + (destPos.z - start.z) * (t / 36.0f);
        DbsTentacleSet(mdl, &cur, 50.0f * sind(a), -30.0f * sind(a));
        cur.y += 50.0f * DBS_U * sind(a);
        BoardPlayerPosSetV(player, &cur);
        HuPrcVSleep();
    }
    BoardPlayerPosSetV(player, &destPos);
    /* and goes back up: lift 150 sin(a), turn a, a = 0..90 by 10 */
    for (t = 0; t <= 18; t++) {
        a = t * 5.0f;
        DbsTentacleSet(mdl, &destPos, 150.0f * sind(a), a);
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
    while (!BoardPlayerMoveAwayIsDone()) {
        HuPrcVSleep();
    }
    BoardCameraTargetPlayerSet(player);
    DBS_SLEEP(5);
}

/* func_80119DB0, the Happening on the current 0x50-0x55: the fish blows the swimmers away.
 * The red arrow at 0x81 (0x13/0x16D, func_80108754, w32 file 68) spins and stops on one of three ways; the current
 * (0x13/0x169, w32 file 69) pulls everyone on 0x50-0x55 towards 0x78 for 120 MP3 frames; who presses A 25 times
 * ("A (Repeatedly)...Swim", MP3 help 0x3016) swims back, the rest are shot out past the arrow's way and drop in from
 * the board's edge (0x75 / 0x76 / 0x74) onto 0x04 / 0x44 / 0x67. */
#define DBS_FILE_ARROW 68
#define DBS_FILE_CURRENT 69
#define DBS_ARROW_REST -138.0f
static const s16 dbsBlowAim[3] = { 0x55, 0x50, 0x52 };       /* D_8011D960 */
static const s16 dbsBlowEnd[3] = { 0x04, 0x44, 0x67 };       /* D_8011D96C */
static const s16 dbsBlowEdge[3] = { 0x75, 0x76, 0x74 };      /* D_8011D978 */
static const s32 dbsBlowArrow[3] = { -180, -90, -135 };      /* func_80119DB0 stop angles */
static const float dbsBlowSpeed[3] = { 20.0f, 20.0f, 30.0f }; /* D_8011EB68, MP3 units an MP3 frame */
static const float dbsBlowOfs[4][2] = { { 0.0f, 0.0f }, { 0.0f, 14.0f }, { 7.0f, 7.0f }, { -7.0f, 7.0f } }; /* D_8011D984 */
static s16 dbsArrowMdl = -1;

typedef struct {
    BOOL on;
    Vec from, to;
    s32 t, n;
} DbsMove;
static DbsMove dbsMove[4];

static void DbsArrowSet(float yaw, float stretch)
{
    if (dbsArrowMdl < 0) {
        return;
    }
    BoardModelRotSet(dbsArrowMdl, 0.0f, yaw, 0.0f); /* MP3 keeps (sin, cos) of the turn at obj+0x18 / +0x20 */
    BoardModelScaleSet(dbsArrowMdl, 0.8f * DBS_MDL, 0.8f * DBS_MDL, 0.8f * DBS_MDL * stretch);
}

static void DbsArrowCreate(void)
{
    Vec pos;

    dbsArrowMdl = BoardModelCreate(DBS_FILE(DBS_FILE_ARROW), NULL, 0);
    DbsMasuPos(0x81, &pos);
    BoardModelPosSet(dbsArrowMdl, pos.x, pos.y, pos.z);
    DbsArrowSet(DBS_ARROW_REST, 1.0f);
}

/* MBPlayerPosMoveCreate(player coords, to, n): a straight move in n MP3 frames, run beside the event */
static void DbsMoveStart(s32 player, Vec *to, s32 mp3Frames)
{
    DbsMove *m = &dbsMove[player];

    BoardPlayerPosGet(player, &m->from);
    m->to = *to;
    m->t = 0;
    m->n = mp3Frames * 2;
    m->on = TRUE;
}

static void DbsFrame(void)
{
    DbsMove *m;
    Vec pos;
    float f;
    s32 i;

    for (i = 0; i < 4; i++) {
        m = &dbsMove[i];
        if (!m->on) {
            continue;
        }
        m->t++;
        f = (float)m->t / m->n;
        pos.x = m->from.x + (m->to.x - m->from.x) * f;
        pos.y = m->from.y + (m->to.y - m->from.y) * f;
        pos.z = m->from.z + (m->to.z - m->from.z) * f;
        BoardPlayerPosSetV(i, &pos);
        if (m->t >= m->n) {
            m->on = FALSE;
        }
    }
    HuPrcVSleep();
}

static void DbsWait(s32 mp3Frames)
{
    s32 i;

    for (i = 0; i < mp3Frames * 2; i++) {
        DbsFrame();
    }
}

static void DbsMoveWait(void)
{
    while (dbsMove[0].on || dbsMove[1].on || dbsMove[2].on || dbsMove[3].on) {
        DbsFrame();
    }
}

static void DbsCamPan(Vec *from, Vec *to, s32 mp3Frames)
{
    s32 t, n = mp3Frames * 2;
    float f;

    for (t = 1; t <= n; t++) {
        f = (float)t / n;
        BoardCameraTargetSet(from->x + (to->x - from->x) * f, from->y + (to->y - from->y) * f, from->z + (to->z - from->z) * f);
        DbsFrame();
    }
}

static void DbsFace(s32 player, Vec *at)
{
    Vec pos;

    BoardPlayerPosGet(player, &pos);
    BoardPlayerRotYSet(player, atan2d(at->x - pos.x, at->z - pos.z)); /* MBVecDirGet */
}

/* func_8004ACE0: a character's call, MP3 id + MP3 character + 1 */
static void DbsVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

/* func_80119244 / func_8011946C / func_80119680: the bubbles of the current. MP3 draws them from 0x0B/0x33 (a 32 x 32
 * I4 bubble in colour B5 FF FE, w32 file 78) around 0x78 + 142 up. Sucking (speed > 0): each MP3 frame 1 bubble starts
 * 300-325 out at 15-64 degrees (towards 0x50-0x55) on the ground and is pulled in at ((1000 - d) / d, min 0.05) x speed,
 * size d / 1000 x 3, gone under d 100 or size 0.1. Blowing (speed -40): 2 a frame from the centre outwards, x 0.98 a
 * frame, life -0.001. */
#define DBS_FILE_BUBBLE 78
#define DBS_BUBBLE_MAX 128
/* MP3's particle engine (func_80013390 / func_800139AC) draws each bubble as one triangle of 0x0B/0x33: corner = (vertex -
 * triangle centre) x size, facing the camera. The bubble picture (UV 0..1) spans 11.05 x 11.59 of those vertex units,
 * x the model's vertex scale 1.9533 = 21.6 x 22.6 MP3 units at size 1; MP4's particle quad shows the picture at scale. */
#define DBS_BUBBLE_SIZE (22.1f * DBS_U)
typedef struct {
    float life;
    Vec pos, vel;
} DbsBubble;
static DbsBubble dbsBubble[DBS_BUBBLE_MAX];
static struct {
    s16 mdl;
    BOOL on;
    s32 spawn;
    float speed;
    Vec center;
    ANIMDATA *anim;
    u32 tick;
} dbsVortex = { -1 };

static void DbsBubbleSpawn(void)
{
    DbsBubble *b;
    float r, a, d;
    s32 i;

    for (i = 0, b = dbsBubble; i < DBS_BUBBLE_MAX; i++, b++) {
        if (b->life > 0.0f) {
            continue;
        }
        r = (BoardRandMod(256) / 10 + 300) * DBS_U;
        a = BoardRandMod(256) * 25 / 128 + 15;
        b->pos.x = dbsVortex.center.x + sind(a) * r;
        b->pos.y = 0.0f;
        b->pos.z = dbsVortex.center.z + cosd(a) * r;
        b->vel.x = b->vel.y = b->vel.z = 0.0f;
        if (!(dbsVortex.speed > 0.0f)) {
            b->vel.x = dbsVortex.center.x - b->pos.x;
            b->vel.y = dbsVortex.center.y - b->pos.y;
            b->vel.z = dbsVortex.center.z - b->pos.z;
            d = sqrtf(b->vel.x * b->vel.x + b->vel.y * b->vel.y + b->vel.z * b->vel.z);
            b->vel.x = b->vel.x / d * dbsVortex.speed * DBS_U;
            b->vel.y = b->vel.y / d * dbsVortex.speed * DBS_U;
            b->vel.z = b->vel.z / d * dbsVortex.speed * DBS_U;
            b->pos = dbsVortex.center;
        }
        b->life = 1.0f;
        return;
    }
}

static void DbsVortexHook(HU3DMODEL *model, HU3DPARTICLE *particle, Mtx matrix)
{
    HU3DPARTICLEDATA *p = particle->data;
    DbsBubble *b;
    Vec to;
    float d, k;
    s32 i;

    if ((dbsVortex.tick++ & 1) == 0) { /* MP3 moves them each 30 Hz frame */
        if (dbsVortex.on) {
            for (i = 0; i < dbsVortex.spawn; i++) {
                DbsBubbleSpawn();
            }
        }
        for (i = 0, b = dbsBubble; i < DBS_BUBBLE_MAX; i++, b++) {
            if (!(b->life > 0.0f)) {
                b->life = 0.0f;
                continue;
            }
            b->pos.x += b->vel.x;
            b->pos.y += b->vel.y;
            b->pos.z += b->vel.z;
            if (dbsVortex.speed > 0.0f) {
                to.x = (dbsVortex.center.x - b->pos.x) / DBS_U;
                to.y = (dbsVortex.center.y - b->pos.y) / DBS_U;
                to.z = (dbsVortex.center.z - b->pos.z) / DBS_U;
                d = sqrtf(to.x * to.x + to.y * to.y + to.z * to.z);
                k = d / 1000.0f * 3.0f;
                if (d < 100.0f || k < 0.1f) {
                    b->life = 0.0f;
                    continue;
                }
                b->life = k;
                k = (1000.0f - d) / d;
                if (k < 0.05f) {
                    k = 0.05f;
                }
                k *= dbsVortex.speed * DBS_U;
                b->vel.x = to.x / d * k;
                b->vel.y = to.y / d * k;
                b->vel.z = to.z / d * k;
            }
            else {
                b->vel.x *= 0.98f;
                b->vel.y *= 0.98f;
                b->vel.z *= 0.98f;
                b->life -= 0.001f;
                if (b->life < 0.0f) {
                    b->life = 0.0f;
                }
            }
        }
    }
    for (i = 0, b = dbsBubble; i < particle->maxCnt && i < DBS_BUBBLE_MAX; i++, b++, p++) {
        p->pos = b->pos;
        p->scale = (b->life > 0.0f) ? b->life * DBS_BUBBLE_SIZE : 0.0f;
        p->color.r = 0xB5;
        p->color.g = 0xFF;
        p->color.b = 0xFE;
        p->color.a = 0xFF;
    }
}

static void DbsVortexCreate(void)
{
    void *data;
    s32 i;

    for (i = 0; i < DBS_BUBBLE_MAX; i++) {
        dbsBubble[i].life = 0.0f;
    }
    DbsMasuPos(0x78, &dbsVortex.center);
    dbsVortex.center.y += 142.0f * DBS_U;
    dbsVortex.on = FALSE;
    dbsVortex.spawn = 1;
    dbsVortex.speed = 1.0f;
    dbsVortex.tick = 0;
    dbsVortex.mdl = -1;
    dbsVortex.anim = NULL;
    data = HuDataSelHeapReadNum(DBS_FILE(DBS_FILE_BUBBLE), HU_MEMNUM_OVL, HEAP_MODEL);
    if (data == NULL) { /* (HuSprAnimRead never checks) */
        return;
    }
    dbsVortex.anim = HuSprAnimRead(data);
    HuSprAnimLock(dbsVortex.anim); /* like the lamp genie's particles: killed by us after the model */
    dbsVortex.mdl = Hu3DParticleCreate(dbsVortex.anim, DBS_BUBBLE_MAX);
    Hu3DParticleHookSet(dbsVortex.mdl, DbsVortexHook);
    Hu3DParticleBlendModeSet(dbsVortex.mdl, 0);
    Hu3DParticleAnimModeSet(dbsVortex.mdl, 0);
    Hu3DModelPosSet(dbsVortex.mdl, 0.0f, 0.0f, 0.0f);
}

static void DbsVortexKill(void)
{
    if (dbsVortex.mdl >= 0) {
        Hu3DModelKill(dbsVortex.mdl);
        dbsVortex.mdl = -1;
    }
    if (dbsVortex.anim != NULL) {
        HuSprAnimKill(dbsVortex.anim);
        dbsVortex.anim = NULL;
    }
    dbsVortex.on = FALSE;
}

static void DbsBlowExec(s32 player)
{
    static const char help[] = M3G_A "\x10\x5D" "Repeatedly" "\x5E\x85\x85\x85" "Swim";
    Vec a, b, cam, mid, p78, base[4], pull[4], pos, to;
    float power[4], size[2], ang, step, d, pulse;
    s32 count[4], mot[4];
    s32 i, k, t, way, laps, target, mask = 0, blown = 0, btn[4];
    s16 cur, win;
    BOOL se;

    BoardStatusShowSetAll(0);
    DbsMasuPos(0x78, &p78);
    DbsMasuPos(0x52, &b);
    mid.x = (p78.x + b.x) * 0.5f;
    mid.y = (p78.y + b.y) * 0.5f;
    mid.z = (p78.z + b.z) * 0.5f - 40.0f * DBS_U;
    BoardPlayerPosGet(player, &cam);
    DbsCamPan(&cam, &mid, 40);
    DbsSay(0x400, -1, -1); /* "Oh, pardon me, but I think I'm going to blow you away. ..." */

    way = BoardRandMod(7); /* MBRand(7): 0 -> 0, 1-3 -> 1, 4-6 -> 2 */
    way = (way == 0) ? 0 : (way < 4) ? 1 : 2;
    Item3SePlay(0x192, -1);
    target = dbsBlowArrow[way];
    for (ang = -138.0f, step = 0.0f, laps = 0;;) { /* faster and faster, 5 turns, then stops on the way */
        DbsArrowSet(ang, 1.0f);
        if (laps >= 5 && ang >= target && ang + step < target + 1) {
            ang = target;
            break;
        }
        ang += step;
        if (ang < -360.0f) {
            laps++;
            ang += 360.0f;
        }
        step -= 2.0f;
        if (step < -50.0f) {
            step = -50.0f;
        }
        DbsFrame();
        DbsFrame();
    }
    Item3SePlay(0x193, -1);
    DbsArrowSet(ang, 1.0f);
    for (t = 0, pulse = 0.0f; t < 30; t++) { /* it throbs: scale z 1 + 0.3 cos, 39 degrees an MP3 frame */
        pulse += 39.0f;
        if (pulse > 360.0f) {
            pulse -= 360.0f;
        }
        DbsArrowSet(ang, 1.0f + 0.3f * cosd(pulse));
        DbsWait(1);
    }

    DbsVortexCreate(); /* D_8011D95C = 1, func_80119244 */
    DbsMasuPos(0x53, &a);
    a.z -= 20.0f * DBS_U;
    DbsCamPan(&mid, &a, 30);
    cur = BoardModelCreate(DBS_FILE(DBS_FILE_CURRENT), NULL, 0); /* built in place (MP3 board coordinates) */
    BoardModelPosSet(cur, 0.0f, 0.0f, 0.0f);
    BoardModelScaleSet(cur, DBS_MDL, DBS_MDL, DBS_MDL);
    for (i = 0; i < 4; i++) {
        mot[i] = -1;
        k = GWPlayer[i].space_curr - 1;
        if (k >= 0x50 && k < 0x56) {
            mask |= 1 << i;
            omVibrate(GWPlayer[i].port, 300, 4, 2); /* MBPlayerVibrateObjCreate(i, 1, 5) until the end */
        }
    }
    dbsVortex.on = TRUE; /* func_801193C0 */
    Item3SePlay(0x194, -1);
    for (i = 0; i < 4; i++) { /* pulled a tenth of the way to 0x78 */
        if (!(mask & (1 << i))) {
            continue;
        }
        mot[i] = DbsMotCreate(i, DBS_MOT_SWIM);
        BoardPlayerMotionShiftSet(i, mot[i], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
        DbsFace(i, &p78);
        BoardPlayerPosGet(i, &base[i]);
        to.x = base[i].x + (p78.x - base[i].x) * 0.1f;
        to.y = base[i].y + (p78.y - base[i].y) * 0.1f + 7.0f * (i - 1) * DBS_U;
        to.z = base[i].z + (p78.z - base[i].z) * 0.1f;
        DbsMoveStart(i, &to, 20);
    }
    DbsMoveWait();
    DbsWait(30);
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help)); /* func_800E210C(0x16, 180): "A (Repeatedly)...Swim" */
    win = HuWinCreate(288.0f - size[0] / 2, 360.0f - size[1] / 2, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    for (i = 0; i < 4; i++) { /* MBMotionSet(6): 0x3B */
        if (mask & (1 << i)) {
            k = mot[i];
            mot[i] = DbsMotCreate(i, DBS_MOT_SWIM_HARD);
            BoardPlayerMotionShiftSet(i, mot[i], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            if (k >= 0 && k != mot[i]) {
                BoardPlayerMotionKill(i, k);
            }
        }
    }
    DbsWait(10);
    for (i = 0; i < 4; i++) {
        count[i] = 0;
        power[i] = 1.0f;
        if (mask & (1 << i)) {
            BoardPlayerPosGet(i, &pos);
            pull[i].x = (p78.x - pos.x) * 0.002f;
            pull[i].y = (p78.y - pos.y) * 0.002f;
            pull[i].z = (p78.z - pos.z) * 0.002f;
        }
    }
    for (t = 0; t < 120; t++) { /* 120 MP3 frames: an A press a frame counts, power +0.3 (max 3), -0.1 a frame */
        dbsVortex.speed = t / 24.0f + 1.0f; /* func_80119408: the pull grows */
        for (i = 0; i < 4; i++) {
            btn[i] = 0;
        }
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 4; i++) {
                if (!(mask & (1 << i))) {
                    continue;
                }
                if (k == 0) {
                    if (GWPlayer[i].com ? (BoardRandMod(5) == 0) : btn[i]) {
                        count[i]++;
                        if (power[i] == 0.0f) {
                            power[i] = 1.0f;
                        }
                        else {
                            power[i] += 0.3f;
                        }
                        if (power[i] > 3.0f) {
                            power[i] = 3.0f;
                        }
                    }
                    BoardPlayerMotionSpeedSet(i, power[i]);
                }
                d = (power[i] < 1.0f) ? (1.0f - power[i] / 2.0f) : 0.3f;
                BoardPlayerPosGet(i, &pos);
                pos.x += pull[i].x * d * 0.5f;
                pos.y += pull[i].y * d * 0.5f;
                pos.z += pull[i].z * d * 0.5f;
                BoardPlayerPosSetV(i, &pos);
                if (k == 1) {
                    power[i] -= 0.1f;
                    if (power[i] < 0.0f) {
                        power[i] = 0.0f;
                    }
                }
            }
            DbsFrame();
            for (i = 0; i < 4; i++) {
                if (!GWPlayer[i].com && (HuPadBtnDown[GWPlayer[i].port] & PAD_BUTTON_A)) {
                    btn[i] = 1;
                }
            }
        }
    }
    HuWinKill(win);
    dbsVortex.on = FALSE; /* func_801193D0 */
    for (i = 0, se = FALSE; i < 4; i++) {
        if (!(mask & (1 << i))) {
            continue;
        }
        omVibrate(GWPlayer[i].port, 0, 0, 0);
        BoardPlayerMotionSpeedSet(i, 2.0f);
        if (count[i] >= 25) { /* swims back */
            DbsMoveStart(i, &base[i], 20);
        }
        else { /* sucked in */
            DbsMoveStart(i, &p78, 10);
            blown |= 1 << i;
            if (!se) {
                se = TRUE;
                Item3SePlay(0x195, -1);
            }
        }
    }
    DbsWait(20);
    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            BoardPlayerMotionSpeedSet(i, 1.0f);
            BoardPlayerIdleSet(i);
            BoardPlayerRotYSet(i, 0.0f); /* MBVecForwardSet */
        }
    }

    if (blown == 0) {
        BoardPlayerPosGet(player, &pos);
        DbsCamPan(&a, &pos, 20);
        DbsMoveWait();
        BoardStatusShowSetAll(1);
        DbsVortexKill();
        BoardModelKill(cur);
    }
    else {
        DbsMasuPos(0x7A, &a);
        DbsMasuPos(dbsBlowAim[way], &b);
        dbsVortex.spawn = 2; /* D_8011D95C = 2, func_80119408(-40), func_801193C0: the bubbles burst out */
        dbsVortex.speed = -40.0f;
        dbsVortex.on = TRUE;
        Item3SePlay(0x196, -1);
        DbsWait(30);
        for (i = 0; i < 4; i++) { /* shot out of 0x7A, 2.5 times the way to the arrow's space */
            if (!(blown & (1 << i))) {
                continue;
            }
            if (mot[i] >= 0) {
                BoardPlayerMotionKill(i, mot[i]);
            }
            mot[i] = DbsMotCreate(i, DBS_MOT_BLOWN);
            BoardPlayerMotionShiftSet(i, mot[i], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
            BoardPlayerPosSetV(i, &a);
            to.x = a.x + (b.x - a.x) * 2.5f;
            to.y = a.y + (b.y - a.y) * 2.5f;
            to.z = a.z + (b.z - a.z) * 2.5f;
            DbsMoveStart(i, &to, 15);
            DbsFace(i, &to);
            Item3SePlay(0x197, -1);
            DbsWait(5);
        }
        DbsWait(5);
        DbsWipe(WIPE_MODE_OUT);
        DbsMoveWait();
        DbsVortexKill(); /* func_801193DC */
        BoardModelKill(cur);
        DbsMasuPos(dbsBlowEdge[way], &a);
        DbsMasuPos(dbsBlowEnd[way], &b);
        BoardCameraTargetSet(b.x, b.y, b.z);
        BoardCameraMoveSet(0);
        for (i = 0; i < 4; i++) { /* func_800EB24C: they now stand on the way's space */
            if (blown & (1 << i)) {
                GWPlayer[i].space_curr = MP4(dbsBlowEnd[way]);
                Mp3NavBackSet(i, 0);
            }
        }
        HuPrcVSleep();
        BoardCameraMoveSet(1);
        DbsWipe(WIPE_MODE_IN);
        for (i = 0, k = 0; i < 4; i++) {
            if (!(blown & (1 << i))) {
                continue;
            }
            /* func_800ED5E0: in from the edge at a steady 20 / 20 / 30 MP3 units an MP3 frame */
            DbsFace(i, &a);
            for (;;) {
                BoardPlayerPosGet(i, &pos);
                to.x = a.x - pos.x;
                to.y = a.y - pos.y;
                to.z = a.z - pos.z;
                d = sqrtf(to.x * to.x + to.y * to.y + to.z * to.z);
                if (d < dbsBlowSpeed[way] * DBS_U) {
                    break;
                }
                d = dbsBlowSpeed[way] * DBS_U * 0.5f / d;
                pos.x += to.x * d;
                pos.y += to.y * d;
                pos.z += to.z * d;
                BoardPlayerPosSetV(i, &pos);
                HuPrcVSleep();
            }
            BoardPlayerPosSetV(i, &a);
            DbsVoicePlay(i, 0x287);
            omVibrate(GWPlayer[i].port, 12, 4, 2); /* MBPlayerVibrate(i, 3) */
            t = mot[i];
            mot[i] = DbsMotCreate(i, DBS_MOT_LAND);
            BoardPlayerMotionShiftSet(i, mot[i], 0.0f, 4.0f, HU3D_MOTATTR_NONE);
            if (t >= 0 && t != mot[i]) {
                BoardPlayerMotionKill(i, t);
            }
            BoardPlayerRotYSet(i, 0.0f);
            /* a hop onto the space (+ D_8011D984 so they don't overlap): 16 MP3 frames, y speed 15, gravity -1.875 */
            to.x = b.x + dbsBlowOfs[k & 3][0] * DBS_U;
            to.y = b.y;
            to.z = b.z + dbsBlowOfs[k & 3][1] * DBS_U;
            k++;
            for (t = 1; t <= 34; t++) {
                float n = t * 0.5f, f = (t >= 32) ? 1.0f : t / 32.0f, h = 15.0f * n - 1.875f * n * (n - 1.0f) * 0.5f;

                pos.x = a.x + (to.x - a.x) * f;
                pos.y = a.y + (to.y - a.y) * f + ((h > 0.0f) ? h * DBS_U : 0.0f);
                pos.z = a.z + (to.z - a.z) * f;
                BoardPlayerPosSetV(i, &pos);
                HuPrcVSleep();
            }
            BoardPlayerPosSetV(i, &to);
            BoardPlayerMotionStart(i, 4, 0); /* MBMotionSet(4) */
        }
        DbsWait(20);
        for (i = 0; i < 4; i++) {
            if (blown & (1 << i)) {
                BoardPlayerIdleSet(i);
            }
        }
        BoardStatusShowSetAll(1);
    }
    for (i = 0; i < 4; i++) {
        if (mot[i] >= 0) {
            BoardPlayerMotionKill(i, mot[i]);
        }
    }
    DbsArrowSet(DBS_ARROW_REST, 1.0f);
    BoardCameraTargetPlayerSet(player);
}

/* MBHatenaFuncSet(func_8011B8A0) */
static s32 DbsHappening(void)
{
    s32 player = GWSystem.player_curr;
    s32 mp3Space = GWPlayer[player].space_curr - 1;

    DBS_SLEEP(8);
    if (mp3Space >= 0x50 && mp3Space < 0x56) {
        DbsBlowExec(player);
    }
    else {
        DbsCarryExec(player, mp3Space);
    }
    return 0;
}

/* ---- the gates' models (func_801083EC / func_80108280: shared_board model 39 = MP3 0x13/0x167 with its open motion
   0x168 at 0x6A / 0x6B, facing from D_8011C744[g][0] to [1]; func_80108620 / func_80108570 plays the open motion
   5/10/15 MP3 frames after the player steps on it). The model is data/mp3item.bin's Deep Bloober Sea gate (item3gate.c
   kind 1: frame + two doors that swing 75 degrees), so it is there with MP3 items, like Chilly Waters'. ---- */
#define DBS_GATE_OPEN 75.0f
#define DBS_GATE_KIND 1 /* mp3item.bin files ITEM3_FILE_GATE + 3 * kind: frame, door at x 175, door at x -175 */
static const s16 dbsGateMasu[2] = { 0x6A, 0x6B };                  /* D_8011C7EC */
static const s16 dbsGateDir[2][2] = { { 0x85, 0x86 }, { 0x87, 0x88 } }; /* D_8011C744 */
static const float dbsGateDoorX[2] = { 175.0f, -175.0f };
#define DBS_GATE_DOOR_Y 200.0f
static s16 dbsGateMdl[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };
static float dbsGateYaw[2];
static float dbsGateAng[2];

static void DbsGateDoorsSet(s32 g)
{
    float s = sind(dbsGateYaw[g]);
    float c = cosd(dbsGateYaw[g]);
    float x, y;
    Vec pos;
    s32 d;

    DbsMasuPos(dbsGateMasu[g], &pos);
    for (d = 0; d < 2; d++) {
        x = dbsGateDoorX[d] * DBS_MDL;
        y = DBS_GATE_DOOR_Y * DBS_MDL;
        BoardModelPosSet(dbsGateMdl[g][1 + d], pos.x + x * c, pos.y + y, pos.z - x * s);
        BoardModelRotSet(dbsGateMdl[g][1 + d], 0.0f,
            dbsGateYaw[g] + ((dbsGateDoorX[d] < 0.0f) ? -1.0f : 1.0f) * DBS_GATE_OPEN * dbsGateAng[g], 0.0f);
    }
}

static void DbsGateModelCreate(void)
{
    Vec pos, to;
    s32 g, d;

    if (!Item3On() || Item3FileCount() < ITEM3_FILE_GATE + 3 * DBS_GATE_KIND + 3) {
        return;
    }
    for (g = 0; g < 2; g++) {
        DbsMasuPos(dbsGateDir[g][0], &to);
        DbsMasuPos(dbsGateDir[g][1], &pos);
        dbsGateYaw[g] = 90.0f - atan2d(pos.z - to.z, pos.x - to.x); /* +z from [0] towards [1] */
        dbsGateAng[g] = 0.0f;
        DbsMasuPos(dbsGateMasu[g], &pos);
        for (d = 0; d < 3; d++) {
            dbsGateMdl[g][d] = BoardModelCreate(Item3DataNum(ITEM3_FILE_GATE + 3 * DBS_GATE_KIND + d), NULL, 0);
            BoardModelScaleSet(dbsGateMdl[g][d], DBS_MDL, DBS_MDL, DBS_MDL);
        }
        BoardModelPosSetV(dbsGateMdl[g][0], &pos);
        BoardModelRotSet(dbsGateMdl[g][0], 0.0f, dbsGateYaw[g], 0.0f);
        DbsGateDoorsSet(g);
    }
}

static void DbsGateModelKill(void)
{
    s32 g, d;

    for (g = 0; g < 2; g++) {
        for (d = 0; d < 3; d++) {
            if (dbsGateMdl[g][d] >= 0) {
                BoardModelKill(dbsGateMdl[g][d]);
                dbsGateMdl[g][d] = -1;
            }
        }
    }
}

static void DbsGateOpenProc(void)
{
    s32 g = (s32)(intptr_t)HuPrcCurrentGet()->user_data;
    s32 t;

    DBS_SLEEP(10); /* MP3 waits 5/10/15 by its walk speed (GwSystem+0x15); MP4 has one = MP3 normal */
    for (t = 1; t <= 30; t++) { /* MP3's door motion: 15 MP3 frames */
        dbsGateAng[g] = t / 30.0f;
        DbsGateDoorsSet(g);
        HuPrcVSleep();
    }
    HuPrcEnd();
}

static void DbsGateOpen(s32 g)
{
    HUPROCESS *proc;

    if (dbsGateMdl[g][0] < 0) {
        return;
    }
    proc = HuPrcCreate(DbsGateOpenProc, 0x2004, 0x1000, 0);
    proc->user_data = (void *)(intptr_t)(g);
}

/* the next move: the gates are shut again */
static BOOL DbsWalkStart(s32 player)
{
    s32 g;

    for (g = 0; g < 2; g++) {
        if (dbsGateMdl[g][0] >= 0 && dbsGateAng[g] != 0.0f) {
            dbsGateAng[g] = 0.0f;
            DbsGateDoorsSet(g);
        }
    }
    return FALSE;
}

static s32 DbsWalk(s32 player, s32 space, s32 back)
{
    switch (space) {
        case MP4(33):
        case MP4(75):
            DbsBankExec(player, GWPlayer[player].roll <= 1);
            break;

        case MP4(105):
        case MP4(115):
            if (Item3ShopOpen()) { /* Kyle 12-18: every item rule (shop.c BoardShopMp3Buy) */
                Item3ShopExec(player, -1, FALSE); /* func_8010B1C8 */
            }
            break;

        case MP4(121):
            Item3BooStealExec(player, FALSE); /* func_8010D9E4 (Teresa) */
            break;

        case MP4(133):
        case MP4(135):
            if (!Item3ReverseIs(player)) {
                DbsGateExec(player, space);
            }
            break;

        case MP4(134):
        case MP4(136):
            if (Item3ReverseIs(player)) {
                DbsGateExec(player, space);
            }
            break;

        case MP4(125):
            if (!Item3ReverseIs(player)) {
                DbsTorpedoExec(player, space);
            }
            break;

        case MP4(0x6A):
            DbsGateOpen(0);
            break;

        case MP4(0x6B):
            DbsGateOpen(1);
            break;
    }
    return 0;
}

static BOOL DbsLand(s32 player, s32 space)
{
    switch (BoardSpaceTypeGet(0, space)) {
        case 3: /* Bowser space: MP3's own Bowser event (not in Bowser Mode, which has its own Bowser) */
            if (BowserModeIsActive()) {
                return FALSE;
            }
            GWPlayer[player].color = 2;
            Mp3BowserExec(player);
            return TRUE;

        case MP3_MP4TYPE_BANK:
            GWPlayer[player].color = 3;
            return TRUE;

        case MP3_MP4TYPE_CHANCE:
            GWPlayer[player].color = 3;
            Mp3ChanceExec(player);
            return TRUE;

        case MP3_MP4TYPE_ITEM:
        case MP3_MP4TYPE_GAMEGUY:
            GWPlayer[player].color = 3;
            return TRUE;
    }
    return FALSE;
}

static BOOL DbsItemHook(s32 kind, s32 player, s32 target)
{
    if (kind == ITEM3_HOOK_BOWSER) {
        Mp3BowserExec(target);
        return TRUE;
    }
    return FALSE;
}

static const Mp3BoardDef dbsDef = { dbsNavTbl, DbsWalk, DbsLand, DbsStarNext, DbsWalkStart };

static s16 dbsStarHostMdl = -1;
static s32 dbsStarHostMotTbl[] = { DBS_FILE(30), -1 };

void DeepBlooberCreate(void)
{
    BoardSpaceInit(DBS_FILE(0));
    Mp3BoardCreate(&dbsDef);
    dbsStarHostMdl = BoardModelCreate(DBS_FILE(29), dbsStarHostMotTbl, 0);
    BoardModelPosSet(dbsStarHostMdl, 0.0f, 0.0f, 0.0f);
    BoardModelMotionStart(dbsStarHostMdl, 1, HU3D_MOTATTR_LOOP);
    BoardSpaceLandEventFuncSet(DbsHappening);
    BoardStarHostSet(dbsStarHostMdl);
    BoardBooHouseHostSet(dbsStarHostMdl);
    BoardLotteryHostSet(dbsStarHostMdl);
    BoardShopHostSet(dbsStarHostMdl);
    HuAudMp3BoardSndSet();
    HuAudMp3BoardBankSet(372); /* the MP3 board-event sounds (Bowser, Chance Time) */
    Item3BoardHookSet(DbsItemHook);
    DbsBankCoinCreate();
    DbsArrowCreate();
    DbsTorpModelCreate();
    DbsGateModelCreate();
}

void DeepBlooberDestroy(void)
{
    Item3BoardHookSet(NULL);
    DbsBankCoinKill();
    DbsTorpModelKill();
    DbsBlastKill();
    DbsGateModelKill();
    DbsVortexKill();
    if (dbsArrowMdl != -1) {
        BoardModelKill(dbsArrowMdl);
        dbsArrowMdl = -1;
    }
    Mp3BoardKill();
    if (dbsStarHostMdl != -1) {
        BoardModelKill(dbsStarHostMdl);
        dbsStarHostMdl = -1;
    }
    BoardSpaceDestroy();
}
