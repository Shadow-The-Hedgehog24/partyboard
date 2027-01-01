/* v17z208 (duel/battle thread): this game ends through the MP7 MgSeq library (lib/seqman.c,
 * omOvlReturn(1)), not through m772_OvlReturnEx, so its result never reached the board (Kyle
 * 2026-12-06: no reward after beating Donkey Kong). The REL's _epilog runs every .dtors entry
 * when the overlay is unlinked, before the next overlay loads, while m772_GwPlayer7 is still
 * there, so the result is handed over from here. */
#include "game/gamework_data.h"
#include "game/objsub.h"
#include "game/flag.h"
#include "port/ppc_thunks.h"

extern u8 m772_GwPlayer7[];

static void m772_ResultDtor(void)
{
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        Mp7DkResultSet(m772_GwPlayer7);
    }
}

#ifdef __MWERKS__
/* clang-format off */
/* v17z251: global + FORCEACTIVE in mp7_rel.lcf; as a static, -m _prolog -strip_partial dead-stripped it */
__declspec(section ".dtors")
void *const Mp7ResultDtorRef = m772_ResultDtor;
/* clang-format on */
#endif

#ifndef __MWERKS__
REL_EXPORT void ModuleEpilog(void)
{
    m772_ResultDtor();
}
#endif
