/* Deluxe Cruise (MP7 8-player mode) state that lives through overlay changes. See
 * include/mp7/mp7deluxe.h. Added to main.dol by configure.py (link order after
 * bowser_work.c); the symbols are in config.yml force_active because only RELs use them. */
#include "mp7/mp7deluxe.h"
#include "game/object.h"

/* the twelve 8-player games, by overlay. They are not in mgInfoTbl (so they
 * never show up outside Deluxe Cruise); the sound loader asks here instead. */
static const s16 mp7DxOvl[][2] = {
    { DLL_m707dll, 707 }, { DLL_m777dll, 777 }, { DLL_m778dll, 778 }, { DLL_m779dll, 779 },
    { DLL_m780dll, 780 }, { DLL_m781dll, 781 }, { DLL_m782dll, 782 }, { DLL_m783dll, 783 },
    { DLL_m784dll, 784 }, { DLL_m789dll, 789 }, { DLL_m790dll, 790 }, { DLL_m791dll, 791 },
};

s32 Mp7DeluxeOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < (s32)(sizeof(mp7DxOvl) / sizeof(mp7DxOvl[0])); i++) {
        if (mp7DxOvl[i][0] == ovl) {
            return mp7DxOvl[i][1];
        }
    }
    return -1;
}

PlayerConfig Mp7PlayerConf8[MP7DX_PLAYERS];
MP7DELUXEWORK Mp7DeluxeWork;

void Mp7DeluxeGameStart(void)
{
    s32 i;

    for (i = 0; i < MP7DX_PLAYERS; i++) {
        Mp7DeluxeWork.won[i] = 0;
    }
    Mp7DeluxeWork.gameDone = 0;
}

void Mp7DeluxeWinRecord(s16 *charNo, s32 num)
{
    s32 i, j;

    for (i = 0; i < num; i++) {
        if (charNo[i] < 0) {
            continue;
        }
        for (j = 0; j < MP7DX_PLAYERS; j++) {
            if (Mp7PlayerConf8[j].character == charNo[i]) {
                Mp7DeluxeWork.won[j] = 1;
            }
        }
    }
}

void Mp7DeluxeGameEnd(void)
{
    Mp7DeluxeWork.gameDone = 1;
}

/* ---- v17z223: MP7 character numbers (include/mp7/mp7charmap.h) ---- */
#include "mp7/mp7charmap.h"
#include "game/chrman.h"
#include "game/bowser_mode.h"

PlayerConfig Mp7GwPlayerCfg[4];
static s8 mp7ChrGame[8];             /* MP4 number -> MP7 code number */
static s8 mp7ChrEngine[MP7_CHAR_NUM]; /* MP7 code number -> MP4 number, -1 nobody */
static BOOL mp7ChrMapOn;

/* hand-written MP7 games keep MP4 numbers (Buzzstormer, Battery Ram, Hop-O-Matic, Bumper Crop?) */
static const s16 mp7ChrMapOffOvl[] = { DLL_m734dll, DLL_m736dll, DLL_m740dll, DLL_m743dll };

/* MP4 number -> its own MP7 number, -1 for Donkey Kong, Bowser and anything else MP7 lacks */
static s16 Mp7ChrOwn(s16 mp4CharNo)
{
    /* v17z227: MP7 has twelve characters (0-11); Koopa Kid is not one of them. Every per-character
       table in MP7's minigames has 12 rows, so number 12 read past the end (Oil Crisis read the next
       data words 0x01020407 as a motion file number and crashed; Target Tag, Clock Watchers, Wingin'
       It and Picture This crashed on other rows past the end). Koopa Kid now takes a free number,
       like Donkey Kong and Bowser. */
    static const s8 guestTbl[CHAR_GUEST_MAX] = { 7, 9, 8, 10, 11, -1, -1 }; /* Toad Toadette Boo Birdo Dry Bones Koopa Kid Bowser */
    static const s8 heroTbl[8] = { 0, 1, 2, 3, 4, -1, 5, 6 };
    s16 guest;

    if (mp4CharNo < 0 || mp4CharNo >= 8) {
        return -1;
    }
    guest = CharGuestGet(mp4CharNo);
    if (guest >= 0 && guest < CHAR_GUEST_MAX) {
        return guestTbl[guest];
    }
    return heroTbl[mp4CharNo];
}

void Mp7CharMapInit(s32 ovl, BOOL mp7Ovl)
{
    s32 i, j;
    s16 c, own;
    BOOL on;

    on = FALSE;
    if (mp7Ovl && Mp7DeluxeOvlNo(ovl) < 0) {
        on = TRUE;
        for (i = 0; i < (s32)(sizeof(mp7ChrMapOffOvl) / sizeof(mp7ChrMapOffOvl[0])); i++) {
            if (mp7ChrMapOffOvl[i] == ovl) {
                on = FALSE;
            }
        }
    }
    mp7ChrMapOn = on;
    for (i = 0; i < 8; i++) {
        mp7ChrGame[i] = -1;
    }
    for (i = 0; i < MP7_CHAR_NUM; i++) {
        mp7ChrEngine[i] = -1;
    }
    if (on) {
        /* first everyone MP7 has, then a free number for the rest (lowest first: Mario, Luigi, ...) */
        for (i = 0; i < 4; i++) {
            c = GWPlayerCfg[i].character;
            own = Mp7ChrOwn(c);
            if (own >= 0 && mp7ChrEngine[own] < 0) {
                mp7ChrEngine[own] = c;
                mp7ChrGame[c] = own;
            }
        }
        for (i = 0; i < 4; i++) {
            c = GWPlayerCfg[i].character;
            if (c < 0 || c >= 8 || mp7ChrGame[c] >= 0) {
                continue;
            }
            for (j = 0; j < MP7_CHAR_NUM; j++) {
                if (mp7ChrEngine[j] < 0) {
                    break;
                }
            }
            if (j < MP7_CHAR_NUM) {
                mp7ChrEngine[j] = c;
                mp7ChrGame[c] = j;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        Mp7GwPlayerCfg[i] = GWPlayerCfg[i];
        Mp7GwPlayerCfg[i].character = Mp7ChrToGame(GWPlayerCfg[i].character);
        Mp7GwPlayerCfg[i].diff &= 3; /* batch-1214: MP7 tables have 4 levels (Number Crunchers read level 5) */
        if (i == 1 && BowserModeDuelSeat() != BOWSER_SEAT_NONE) {
            Mp7GwPlayerCfg[i].iscom = 1; /* QA4: his seat is set up as a COM's (game/bowser_duel.h) */
        }
    }
    if (on) {
        OSReport("mp7 chars: %d>%d %d>%d %d>%d %d>%d\n", GWPlayerCfg[0].character, Mp7GwPlayerCfg[0].character,
            GWPlayerCfg[1].character, Mp7GwPlayerCfg[1].character, GWPlayerCfg[2].character, Mp7GwPlayerCfg[2].character,
            GWPlayerCfg[3].character, Mp7GwPlayerCfg[3].character);
        OSReport("mp7 levels: %d %d %d %d com %d %d %d %d\n", GWPlayerCfg[0].diff, GWPlayerCfg[1].diff,
            GWPlayerCfg[2].diff, GWPlayerCfg[3].diff, GWPlayerCfg[0].iscom, GWPlayerCfg[1].iscom,
            GWPlayerCfg[2].iscom, GWPlayerCfg[3].iscom);
    }
}

BOOL Mp7CharMapOn(void)
{
    return mp7ChrMapOn;
}

s16 Mp7ChrToGame(s16 mp4CharNo)
{
    if (!mp7ChrMapOn || mp4CharNo < 0 || mp4CharNo >= 8) {
        return mp4CharNo;
    }
    if (mp7ChrGame[mp4CharNo] >= 0) {
        return mp7ChrGame[mp4CharNo];
    }
    /* not playing: its own MP7 number when MP7 has one and no player took it */
    if (Mp7ChrOwn(mp4CharNo) >= 0 && mp7ChrEngine[Mp7ChrOwn(mp4CharNo)] < 0) {
        return Mp7ChrOwn(mp4CharNo);
    }
    return 0;
}

s16 Mp7ChrToEngine(s16 gameCharNo)
{
    static const s8 heroTbl[7] = { 0, 1, 2, 3, 4, 6, 7 };

    if (!mp7ChrMapOn || gameCharNo < 0 || gameCharNo >= MP7_CHAR_NUM) {
        return gameCharNo;
    }
    if (mp7ChrEngine[gameCharNo] >= 0) {
        return mp7ChrEngine[gameCharNo];
    }
    if (gameCharNo < 7) {
        return heroTbl[gameCharNo];
    }
    return 0; /* an MP7 character nobody plays: MP4 has no model for it */
}
