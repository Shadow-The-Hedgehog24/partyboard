/* v17z233: Number Crunchers (m720), CPU on the team of 1 never drops a Thwomp (Kyle 12-09).
 *
 * The solo CPU is its own small class (built in m720_f1_DCB8 when GWPlayerCfg.iscom, ctor
 * m720_f1_504C, vtable s5+0x2B4). It sits in an idle state (m720_f1_52E4, does nothing) until the
 * game's "start" message (channel 0, message 1, sent by the game flow m720_f1_6D54 when the 30 s
 * timer starts) runs m720_f1_54B0, which arms a random delay and switches to m720_f1_52E8: count
 * down, call a random number/shape (the same message the controller answer sends), and re-arm once
 * all nine Thwomps are back up.
 *
 * Kyle's CPU stayed idle the whole round, so the start message never reached it (MP4's object
 * order runs the flow before the player objects exist). The game flow now records the phase here,
 * and the CPU's per-frame update (m720_f1_5294) asks m720_ComWatch: while the round runs and the
 * CPU is still idle, the start handler is run once by hand. Logs "m720 com: ..." lines. */
#include "dolphin.h"
#include "port/ppc_thunks.h"

static s32 m720ComPhase;   /* 0 before the start, 1 round running, 3 round over */
static s32 m720ComLogs;

void m720_ComPhase(s32 phase)
{
    m720ComPhase = phase;
    if (m720ComLogs < 40) {
        m720ComLogs++;
        OSReport("m720 com: game message %d\n", phase);
    }
}

/* obj = the solo CPU, stateFn = function of its current state (ptmf at +52, function word +60),
   idleFn = m720_f1_52E4. Returns 1 when the caller should run the start handler now. */
s32 m720_ComWatch(u32 obj, u32 stateFn, u32 idleFn)
{
    static u32 lastObj;
    static s32 kicked;

    if (obj != lastObj) {
        lastObj = obj;
        kicked = 0;
        if (m720ComLogs < 40) {
            m720ComLogs++;
            OSReport("m720 com: solo CPU %08x, state %08x, phase %d\n", obj, stateFn, m720ComPhase);
        }
    }
    {
        /* v17z239: which state the CPU is in, every 120 frames */
        static s32 watchCalls;
        if ((watchCalls++ % 120) == 0 && m720ComLogs < 40) {
            m720ComLogs++;
            OSReport("m720 com: solo CPU state %08x (idle %08x), phase %d\n", stateFn, idleFn, m720ComPhase);
        }
    }
    if (m720ComPhase == 1 && stateFn == idleFn && !kicked) {
        kicked = 1;
        if (m720ComLogs < 40) {
            m720ComLogs++;
            OSReport("m720 com: solo CPU missed the start, starting it\n");
        }
        return 1;
    }
    return 0;
}

void m720_ComFire(u32 obj, s32 item)
{
    if (m720ComLogs < 40) {
        m720ComLogs++;
        OSReport("m720 com: solo CPU calls %d\n", item);
    }
}

/* v17z239: Kyle's v17z237 log: the CPU left the idle state but never called a number. The
   countdown state (m720_f1_52E8) counts obj+32 down to 0, then calls; it re-arms only when all
   nine Thwomps (*(s6+0x14) + 228 + 4*i) are up and the timer is below 0. Logs timer, mode +36,
   last call +40 and Thwomps up every 60 frames. */
void m720_ComTick(u32 obj, u32 s6)
{
    static s32 ticks;
    static s32 tickLogs;
    u32 game;
    s32 up = 0;
    s32 i;

    /* batch-1214: Kyle's 12-14 log: mode (obj+36, the CPU's difficulty from GWPlayerCfg) was 5, so
       the delay tables (4 entries at s4+0x3F4/0x404) were read past their end and the first delay
       was ~227 million frames: the CPU never called. Keep the mode 0-3 and the delay sane. */
    if ((s32)PpcLwz(obj + 36u) < 0 || (s32)PpcLwz(obj + 36u) > 3) {
        OSReport("m720 com: bad CPU level %d, using %d\n", (s32)PpcLwz(obj + 36u), (s32)PpcLwz(obj + 36u) & 3);
        PpcStw(obj + 36u, PpcLwz(obj + 36u) & 3u);
    }
    if ((s32)PpcLwz(obj + 32u) > 400) {
        OSReport("m720 com: bad delay %d, calling in 60 frames\n", (s32)PpcLwz(obj + 32u));
        PpcStw(obj + 32u, 60u);
    }
    if ((ticks++ % 60) != 0 || tickLogs >= 40) {
        return;
    }
    tickLogs++;
    game = PpcLwz(s6 + 0x14u);
    if (game >= 0x80000000 && game < 0x94000000u) {
        for (i = 0; i < 9; i++) {
            if ((s32)PpcLwz(game + 228u + (uint32_t)i * 4u) != 0) {
                up++;
            }
        }
    }
    OSReport("m720 com: countdown timer %d mode %d last %d, Thwomps up %d (game %08x)\n",
        (s32)PpcLwz(obj + 32u), (s32)PpcLwz(obj + 36u), (s32)PpcLwz(obj + 40u), up, game);
}
