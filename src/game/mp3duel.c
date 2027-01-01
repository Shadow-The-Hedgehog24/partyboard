/* Mario Party 3 Duel Mode: the state that lives through overlay changes, and the Mini-Game pick.
 * See include/mp3/mp3duel.h. Added to main.dol by configure.py (link order after mp7deluxe.c); the symbols are
 * in config.yml force_active because only dll/mp3dueldll.rel uses them. */
#include "mp3/mp3duel.h"
#include "mp6/mp6mg_list.h"
#include "game/objsub.h"
#include "game/gamework_data.h"
#include "game/frand.h"
#include "game/object.h"

MP3DUELWORK Mp3DuelWork;

s32 Mp7DuelResultGet(void); /* board/battle.c */

/* MP3's EASY Mini-Game setting: MP3's minigame table (ROM 0xA7944) byte 2 bit 0x80 marks the games EASY leaves
   out (Tick Tock Hop 0xD8; Silly Screws, Vine With Me 0x00). The MP4 / MP7 games are always in. */
static BOOL MgEasyOk(s32 idx)
{
    if (!Mp3MgIs(idx)) {
        return TRUE;
    }
    return mgInfoTbl[idx].ovl != DLL_m357dll;
}

/* MP4's duel games: the Story Mode duels (mgInfoTbl type 6, m445-m449, play GWPlayerCfg slots 0 and 1);
   MP7 and MP3 duel games: type 9. Mp7MgAllowed applies the Minigames setting (MP4 / MP7 / MP3 / All). */
static BOOL MgDuelRow(s32 idx)
{
    if (idx < MP7MG_FIRST) {
        return mgInfoTbl[idx].type == 6 && Mp7MgAllowed(idx, 9);
    }
    return mgInfoTbl[idx].type == 9 && Mp7MgAllowed(idx, 9);
}

s32 Mp3DuelMgPick(BOOL easy)
{
    s16 list[PORTMG_END];
    s32 n = 0;
    s32 i;

    for (i = 0; i < PORTMG_END; i++) {
        if (MgDuelRow(i) && (!easy || MgEasyOk(i))) {
            list[n++] = i;
        }
    }
    if (n == 0 && easy) {
        return Mp3DuelMgPick(FALSE);
    }
    if (n == 0) {
        return -1;
    }
    return list[frandmod(n)];
}

s32 Mp3DuelMgWinnerGet(s32 mgIdx)
{
    s32 winner;

    if (mgIdx >= 0 && mgIdx < MP7MG_FIRST) {
        /* MP4 Story duels: the winner's coin_win reached 10 (battle.c Mp7DuelCfgRestore) */
        if (GWPlayer[0].coin_win >= 10 && GWPlayer[1].coin_win < 10) {
            return 0;
        }
        if (GWPlayer[1].coin_win >= 10 && GWPlayer[0].coin_win < 10) {
            return 1;
        }
        return -1;
    }
    winner = Mp7DuelResultGet();
    if (winner == 0 || winner == 1) {
        return winner;
    }
    return -1;
}
