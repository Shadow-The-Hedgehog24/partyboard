/* Bowser games thread (2026-12-08): MP7 games can end through the MP7 MgSeq library (lib/seqman.c,
 * omOvlReturn(1)) instead of m765_OvlReturnEx, and then the result never reaches the board (the DK games'
 * v17z208 problem). The REL's _epilog runs every .dtors entry when the overlay is unlinked, before the next
 * overlay loads, while m765_GwPlayer7 is still there, so the result is handed over from here too.
 * Mp7BowserResultSet takes only the first report. */
#include "game/gamework_data.h"
#include "game/objsub.h"
#include "game/flag.h"
#include "port/ppc_thunks.h"

extern u8 m765_GwPlayer7[];

static void m765_ResultDtor(void)
{
    if (!_CheckFlag(FLAG_ID_MAKE(1, 12))) {
        Mp7BowserResultSet(m765_GwPlayer7);
    }
}

#ifdef __MWERKS__
/* clang-format off */
/* v17z251: global + FORCEACTIVE in mp7_rel.lcf; as a static, -m _prolog -strip_partial dead-stripped it */
__declspec(section ".dtors")
void *const Mp7ResultDtorRef = m765_ResultDtor;
/* clang-format on */
#endif

#ifndef __MWERKS__
REL_EXPORT void ModuleEpilog(void)
{
    m765_ResultDtor();
}
#endif
