/* v17z198 diagnostic for the Number Crunchers (m720) first-frame crash: HuSprTexLoad got the
   picture pointer 1 from the screen-copy object at +0x96040. Logs the pointer each screen-copy
   object is built with, and skips a picture that is not a real address instead of crashing. */
#include "dolphin.h"
#include "game/sprite.h"
#include "port/ppc_thunks.h"

/* v17z231: Kyle's 12-09 log: the first screen object (class f1_89EC) is built with picture 1, the
   second (f1_9334) a moment later with a real picture, and BOTH read it from the same place
   ([[game+12]+0]): the picture is filled in while the first object is being built. So the first
   screen (the CPU's) stayed blank. When a real picture arrives, every screen object that was built
   with a bad one gets it too. */
static u32 m720BadObj[4];
static s32 m720BadNum;

void m720_DbgCtor(u32 obj, u32 anim)
{
    s32 i;

    OSReport("m720 dbg: screen object %08x built with picture %08x\n", obj, anim);
    if (anim < 0x80000000 || anim >= 0x94000000u) {
        if (m720BadNum < 4) {
            m720BadObj[m720BadNum++] = obj;
        }
        return;
    }
    for (i = 0; i < m720BadNum; i++) {
        PpcStw(m720BadObj[i] + 0x96040u, anim);
        OSReport("m720 dbg: screen object %08x now uses picture %08x\n", m720BadObj[i], anim);
    }
    m720BadNum = 0;
}

u32 m720_SprTexLoad(u32 anim, u32 bmp, u32 slot, u32 wrapS, u32 wrapT, u32 filter, u32 obj)
{
    static s32 reported;
    if (anim < 0x80000000 || anim >= 0x94000000u) {
        if (reported < 10) {
            reported++;
            OSReport("m720 dbg: picture %08x in screen object %08x (field %08x) skipped\n", anim, obj,
                obj + 0x96040);
        }
        return 0;
    }
    HuSprTexLoad(PpcAnimToNative(anim), (s16)bmp, (s16)slot, (GXTexWrapMode)wrapS, (GXTexWrapMode)wrapT,
        (GXTexFilter)filter);
    return 0;
}
