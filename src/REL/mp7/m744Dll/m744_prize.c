/* v17z251: this game ends through the MP7 MgSeq library (lib/seqman.c, omOvlReturn(1)) and never
 * calls m744_OvlReturnEx, so the prize it writes into m744_GwPlayer7 (s16 at +0x32, 10 coins for
 * each winner) never reached MP4's coin_win: no coins after winning (Kyle 2026-12-12). The REL's
 * _epilog (REL/executor.c) runs every .dtors entry when the overlay is unlinked, before the result
 * screen loads, while m744_GwPlayer7 is still there, so the prize is paid from here, the same way
 * m744_OvlReturnEx pays it in the other MP7 games (same fix as m750_result.c, v17z209). */
#include "dolphin.h"
#include "port/ppc_thunks.h"

extern u8 m744_GwPlayer7[];
extern void Mp7CoinWinAdd(s32 player, s32 coins);
extern s32 m744_BowserOn(void);

static void m744_PrizeDtor(void)
{
    s32 i;
    s32 ofs;

    /* Normal play (m744_recomp.c) writes collected coins to +0x30; Bowser Mode (m744_bowser.c) writes +0x32. */
    ofs = m744_BowserOn() ? 0x32 : 0x30;
    for (i = 0; i < 4; i++) {
        s16 coins = *(s16 *)&m744_GwPlayer7[i * 0x110 + ofs];
        if (coins) {
            OSReport("m744 prize: player %d coins %d\n", i, coins);
            Mp7CoinWinAdd(i, coins);
        }
    }
}

#ifdef __MWERKS__
/* clang-format off */
/* v17z251: global + FORCEACTIVE in mp7_rel.lcf; as a static, -m _prolog -strip_partial dead-stripped it */
__declspec(section ".dtors")
void *const Mp7ResultDtorRef = m744_PrizeDtor;
/* clang-format on */
#endif

#ifndef __MWERKS__
REL_EXPORT void ModuleEpilog(void)
{
    m744_PrizeDtor();
}
#endif
