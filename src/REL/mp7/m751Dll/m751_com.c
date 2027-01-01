/* v17z233: Mad Props (m751), "the game plays now but the CPUs just sit there" (Kyle 12-09).
 *
 * A CPU's controller is a small class (ctor m751_f1_3D8, vtable s5+0x48, per-frame update
 * m751_f1_6C4) that runs the state held as a member pointer at +64 (function word +72). It is built
 * idle (m751_f1_714) and listens on event channel 0: message 2, sent by the game flow when START
 * is over, switches it to the AI state m751_f1_7BC (handler m751_f1_B9C); message 3 at the end
 * switches it back. Number Crunchers' CPU shows the same idle-forever pattern in MP4, so here the
 * CPU's update checks: while the game loop runs (m751_Stage 3) and the CPU is still idle, the
 * message-2 handler is run once by hand. Logs "m751 com: ..." (capped at 40 lines). */
#include "dolphin.h"

s32 m751ComStage = -1; /* set by m751_Stage (m751_dbg.c) */
static s32 m751ComLogs;
static u32 m751ComObj[8];
static u8 m751ComKicked[8];

static s32 m751ComSlot(u32 obj, u32 stateFn)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (m751ComObj[i] == obj) {
            return i;
        }
    }
    for (i = 0; i < 8; i++) {
        if (m751ComObj[i] == 0) {
            m751ComObj[i] = obj;
            m751ComKicked[i] = 0;
            if (m751ComLogs < 40) {
                m751ComLogs++;
                OSReport("m751 com: CPU %08x, state %08x, stage %d\n", obj, stateFn, m751ComStage);
            }
            return i;
        }
    }
    return -1;
}

/* the game flow starts again: forget the CPUs of the last round */
void m751_ComReset(void)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        m751ComObj[i] = 0;
        m751ComKicked[i] = 0;
    }
    m751ComLogs = 0;
}

/* returns 1 when the caller should run the start handler (m751_f1_B9C) for obj now */
s32 m751_ComWatch(u32 obj, u32 stateFn, u32 idleFn)
{
    s32 slot = m751ComSlot(obj, stateFn);

    if (slot < 0 || m751ComStage != 3 || stateFn != idleFn || m751ComKicked[slot]) {
        return 0;
    }
    m751ComKicked[slot] = 1;
    if (m751ComLogs < 40) {
        m751ComLogs++;
        OSReport("m751 com: CPU %08x missed the start message, starting it\n", obj);
    }
    return 1;
}
