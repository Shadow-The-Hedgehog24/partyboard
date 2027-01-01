/* v17z234: Picture This (m708), "the CPUs make no progress" (Kyle's 12-11 log: CPU pads stay 0000
 * all game while player 1 turns pages).
 *
 * MP7 drives a CPU through a controller class (ctor m708_f1_1114, vtable s5+0x50): per-player
 * update m708_f1_3600 calls its update m708_f1_12AC only while the player's bit 0x80 at +80 is set
 * (set by the "controls on" step, which also calls the controller init m708_f1_11E8 = think timer
 * +12 = 60 * random(lo, hi) of the difficulty row, guess error +16). When the timer runs out the CPU
 * compares the picture under its cursor (m708_f1_5C90) with the answer (+16 added) and either
 * confirms (m708_f1_36DC) or turns one page (m708_f1_3698), then re-arms the timer.
 * A timer that is 0 or negative never counts down again, so the CPU would wait forever: it is
 * re-armed to 30 frames here. Everything is logged as "m708 com: ..." (capped) so the next log
 * shows which step stops. */
#include "dolphin.h"
#include "port/ppc_thunks.h"

static s32 m708ComLogs;
static u32 m708ComSeenObj[4];
static s32 m708ComSeenCnt[4];

#define M708_COM_LOG_MAX 80

static s32 m708ComSlot(u32 obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m708ComSeenObj[i] == obj) {
            return i;
        }
    }
    for (i = 0; i < 4; i++) {
        if (m708ComSeenObj[i] == 0) {
            m708ComSeenObj[i] = obj;
            m708ComSeenCnt[i] = 0;
            return i;
        }
    }
    return -1;
}

/* m708_f1_3600, every frame, every player: is a CPU controller there, and is it switched on? */
void m708_ComSeen(u32 player, u32 comVtbl)
{
    u32 ctrl;
    s32 slot;

    if (player == 0) {
        return;
    }
    ctrl = PpcLwz(player + 76u);
    if (ctrl == 0 || PpcLwz(ctrl) != comVtbl) {
        return;
    }
    slot = m708ComSlot(player);
    if (slot < 0) {
        return;
    }
    if ((m708ComSeenCnt[slot]++ % 300) == 0 && m708ComLogs < M708_COM_LOG_MAX) {
        m708ComLogs++;
        OSReport("m708 com: cpu %d frame %d on %d timer %d err %d diff %d\n", slot, m708ComSeenCnt[slot] - 1,
            ((u8)PpcLbz(player + 80u) >> 7) & 1, (s32)PpcLwz(ctrl + 12u), (s32)PpcLwz(ctrl + 16u), (s32)PpcLwz(ctrl + 8u));
    }
}

/* m708_f1_12AC entry: re-arm a dead think timer */
void m708_ComTick(u32 ctrl)
{
    s32 timer;

    if (ctrl == 0) {
        return;
    }
    timer = (s32)PpcLwz(ctrl + 12u);
    if (timer <= 0 || timer > 1200) {
        if (m708ComLogs < M708_COM_LOG_MAX) {
            m708ComLogs++;
            OSReport("m708 com: ctrl %08X timer %d re-armed\n", ctrl, timer);
        }
        PpcStw(ctrl + 12u, 30u);
    }
}

/* m708_f1_12AC when the timer runs out: picture under the cursor, answer + error */
void m708_ComAct(u32 ctrl, s32 cur, s32 target)
{
    if (m708ComLogs < M708_COM_LOG_MAX) {
        m708ComLogs++;
        OSReport("m708 com: ctrl %08X cursor %d target %d -> %s\n", ctrl, cur, target,
            (cur == target) ? "confirm" : "turn page");
    }
}

/* v17z234, the player side (Kyle 12-11: "you can't do anything, L and R don't turn pages", while
 * the 12-11 log shows L/R reaching Mp7PadBtn as 0x4040/0x2020). The game flow handler
 * m708_f1_3D18 gets the round events 0-8; event 3 runs m708_f1_3558 for every player, which
 * switches the controls on (bit 0x80 at +80). The pad controller m708_f1_F9C turns a page
 * (m708_f1_5B60) when L or R is held: first at once, then every "rate" frames. These logs show
 * which of those steps never happens. */
static s32 m708FlowLogs;
static s32 m708PadLogs;
static s32 m708PadLastDir[4];
static u32 m708PadCtrl[4];

void m708_FlowEvent(u32 id)
{
    if (m708FlowLogs < 40) {
        m708FlowLogs++;
        OSReport("m708 flow: event %d\n", id);
    }
}

void m708_CtrlOn(u32 player)
{
    if (m708FlowLogs < 40) {
        m708FlowLogs++;
        OSReport("m708 flow: controls on for player obj %08X (no %d)\n", player, player ? (s32)PpcLwz(player) : -1);
    }
}

void m708_PadDir(u32 ctrl, s32 dir, s32 timer, s32 rate)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (m708PadCtrl[i] == ctrl || m708PadCtrl[i] == 0) {
            m708PadCtrl[i] = ctrl;
            break;
        }
    }
    if (i == 4 || dir == m708PadLastDir[i]) {
        return;
    }
    m708PadLastDir[i] = dir;
    if (m708PadLogs < 60) {
        m708PadLogs++;
        OSReport("m708 pad: player %d dir %d timer %d rate %d\n", i, dir, timer, rate);
    }
}

void m708_Move(u32 sel, s32 idx, s32 dir, s32 last)
{
    if (m708PadLogs < 60) {
        m708PadLogs++;
        OSReport("m708 pad: page %d %+d of 0..%d\n", idx, dir, last);
    }
}

/* v17z234 (Kyle's 12-10 video + log): in each round one or two picture books never turn (player 1's
 * and one CPU's, a different CPU each game), while the others do. A book only turns the next page
 * when its page-flip shape motion is over (m708_f1_1B578: shape time reached the end, or no shape
 * motion). The stuck books never report "over", so they wait forever, and the round never ends.
 * Here a book that still has pages to turn and has reported "not over" for 45 frames in a row is
 * treated as over; the shape motion state is logged once per book ("m708 book: ..."). */
#include "game/hu3d.h"

static u32 m708BookObj[8];
static s32 m708BookWait[8];
static u8 m708BookLogged[8];

u32 m708_BookDone(u32 book, u32 done)
{
    s32 i;
    s16 mdl;
    HU3DMODEL *model;

    for (i = 0; i < 8; i++) {
        if (m708BookObj[i] == book) {
            break;
        }
    }
    if (i == 8) {
        for (i = 0; i < 8; i++) {
            if (m708BookObj[i] == 0) {
                m708BookObj[i] = book;
                m708BookWait[i] = 0;
                m708BookLogged[i] = 0;
                break;
            }
        }
        if (i == 8) {
            return done;
        }
    }
    if ((done & 0xFF) != 0 || (s32)PpcLwz(book + 40u) == (s32)PpcLwz(book + 44u)) {
        m708BookWait[i] = 0;
        return done;
    }
    if (++m708BookWait[i] < 45) {
        return done;
    }
    m708BookWait[i] = 0;
    mdl = (s16)PpcLha(book + 16u);
    if (!m708BookLogged[i]) {
        m708BookLogged[i] = 1;
        if (mdl >= 0 && mdl < HU3D_MODEL_MAX) {
            model = &Hu3DData[mdl];
            OSReport("m708 book: %d stuck (page %d -> %d) mdl %d shape %d motAttr %08X time %d/%d..%d speed %d/100\n", i,
                (s32)PpcLwz(book + 40u), (s32)PpcLwz(book + 44u), mdl, model->motIdShape, model->motAttr,
                (s32)model->motShapeWork.time, (s32)model->motShapeWork.start, (s32)model->motShapeWork.end,
                (s32)(model->motShapeWork.speed * 100.0f));
        } else {
            OSReport("m708 book: %d stuck (page %d -> %d) mdl %d\n", i, (s32)PpcLwz(book + 40u), (s32)PpcLwz(book + 44u), mdl);
        }
    }
    return 1;
}
