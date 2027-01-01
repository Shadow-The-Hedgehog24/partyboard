/* v17z223 diagnostic helper for MP7 games that get stuck with no crash (Picture This, Big Dripper,
 * Target Tag, Be My Chum, Bumper Crop). A game's m7NN_Prolog calls Mp7DbgWatch once after its setup.
 * A small process (child of the overlay watcher, so it dies with the game) then logs, every 60
 * frames, each word of the watched state areas that changed and looks like a small whole number
 * (floats and pointers are skipped), plus which pad buttons are held. The first report lists every
 * nonzero small word. Lines start with the tag ("m710 dbg ..."), capped at 500 per game. */
#include "dolphin.h"
#include "string.h"
#include "stdio.h"
#include "game/process.h"
#include "game/memory.h"
#include "game/pad.h"

#include "game/object.h" /* omwatchproc */

#define MP7DBG_LINES 500

static const char *mp7DbgTag;
static u32 *mp7DbgArea[2];
static u32 *mp7DbgOld[2];
static u32 mp7DbgWords[2];
static s32 mp7DbgLines;
static s32 mp7DbgFrame;

static void Mp7DbgArea(s32 n, BOOL all)
{
    char buf[160];
    s32 cnt = 0;
    u32 i;
    s32 v;
    u32 *now = mp7DbgArea[n];
    u32 *old = mp7DbgOld[n];

    buf[0] = 0;
    for (i = 0; i < mp7DbgWords[n]; i++) {
        v = (s32)now[i];
        if ((all ? v != 0 : now[i] != old[i]) && v > -100000 && v < 100000) {
            sprintf(buf + strlen(buf), " %X=%d", i * 4, v);
            if (++cnt == 8) {
                if (mp7DbgLines < MP7DBG_LINES) {
                    OSReport("%s dbg s%d:%s\n", mp7DbgTag, n, buf);
                    mp7DbgLines++;
                }
                buf[0] = 0;
                cnt = 0;
            }
        }
        old[i] = now[i];
    }
    if (cnt != 0 && mp7DbgLines < MP7DBG_LINES) {
        OSReport("%s dbg s%d:%s\n", mp7DbgTag, n, buf);
        mp7DbgLines++;
    }
}

static void Mp7DbgProc(void)
{
    s32 n;

    while (1) {
        if (mp7DbgFrame % 60 == 0 && mp7DbgLines < MP7DBG_LINES) {
            OSReport("%s dbg frame %d pads %04X %04X %04X %04X\n", mp7DbgTag, mp7DbgFrame, Mp7PadBtn[0],
                Mp7PadBtn[1], Mp7PadBtn[2], Mp7PadBtn[3]);
            mp7DbgLines++;
            for (n = 0; n < 2; n++) {
                if (mp7DbgArea[n] != NULL) {
                    Mp7DbgArea(n, mp7DbgFrame == 0);
                }
            }
        }
        mp7DbgFrame++;
        HuPrcVSleep();
    }
}

void Mp7DbgWatch(const char *tag, void *a, u32 aSize, void *b, u32 bSize)
{
    HUPROCESS *proc;

    mp7DbgTag = tag;
    mp7DbgArea[0] = (u32 *)a;
    mp7DbgArea[1] = (u32 *)b;
    mp7DbgWords[0] = aSize / 4;
    mp7DbgWords[1] = bSize / 4;
    mp7DbgOld[0] = (aSize >= 4) ? HuMemDirectMallocNum(HEAP_HEAP, aSize, HU_MEMNUM_OVL) : NULL;
    mp7DbgOld[1] = (bSize >= 4) ? HuMemDirectMallocNum(HEAP_HEAP, bSize, HU_MEMNUM_OVL) : NULL;
    if (mp7DbgOld[0] == NULL) {
        mp7DbgArea[0] = NULL;
    }
    if (mp7DbgOld[1] == NULL) {
        mp7DbgArea[1] = NULL;
    }
    mp7DbgLines = 0;
    mp7DbgFrame = 0;
    if (omwatchproc == NULL) {
        return;
    }
    proc = HuPrcChildCreate(Mp7DbgProc, 50, 0x2000, 0, omwatchproc);
    if (proc != NULL) {
        HuPrcSetStat(proc, PROCESS_STAT_PAUSE_EN | PROCESS_STAT_UPAUSE_EN);
    }
    OSReport("%s dbg watch on (%d + %d bytes)\n", tag, aSize, bSize);
}
