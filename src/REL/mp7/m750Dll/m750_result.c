/* v17z208 (duel/battle thread): this game ends through the MP7 MgSeq library (lib/seqman.c,
 * omOvlReturn(1)), not through m750_OvlReturnEx, so its result never reached the board (Kyle
 * 2026-12-06: no reward after beating Donkey Kong). The REL's _epilog runs every .dtors entry
 * when the overlay is unlinked, before the next overlay loads, while m750_GwPlayer7 is still
 * there, so the result is handed over from here. */
#include "game/gamework_data.h"
#include "game/objsub.h"
#include "port/ppc_thunks.h"

extern u8 m750_GwPlayer7[];
extern void Mp7CoinWinSet(s32 player, s32 coins);

static void m750_ResultDtor(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        Mp7CoinWinSet(i, (s16)PpcLha(PPC_ADDR_Mp7GwPlayer7 + (uint32_t)i * 0x110u + 0x32u));
    }
}

#ifdef __MWERKS__
/* clang-format off */
/* v17z251: global + FORCEACTIVE in mp7_rel.lcf; as a static, -m _prolog -strip_partial dead-stripped it */
__declspec(section ".dtors")
void *const Mp7ResultDtorRef = m750_ResultDtor;
/* clang-format on */
#endif

#ifndef __MWERKS__
REL_EXPORT void ModuleEpilog(void)
{
    m750_ResultDtor();
}
#endif
