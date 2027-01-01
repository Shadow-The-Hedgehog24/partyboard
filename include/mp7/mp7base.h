/* MP7 port (SHARED, owned by the 4-player thread): Mario Party 4 engine headers plus the
 * small differences between MP5/MP7's engine API and MP4's that the helper library
 * (src/REL/mp7/lib) needs. Game code includes mp7/mp7compat.h, which includes this. */
#ifndef MP7_BASE_H
#define MP7_BASE_H

#include "dolphin.h"
#include "version.h"
#include "math.h"
#include "string.h"
#include "ext_math.h"
#include "game/humath.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/minigame_seq.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
/* v17z219: since v17z195 recompiled MP7 code reads and writes Mp7PadBtn/Mp7PadBtnDown (mp7recomp.h), but the
   shared library (actman MgPlayerPadSet and the player's jump/punch checks), the mic button play and the
   hand-written games still used MP4's HuPadBtn/HuPadBtnDown. A CPU's buttons, set with MgPlayerPadSet, never
   reached the game code that reads them, and buttons the game code set for a CPU never reached the player
   library: CPUs walked but never jumped or pressed A (Fun Run, Cointagious, Easy Pickings, Weight for It,
   Number Crunchers, Flashfright...). All MP7 code now uses the MP7 arrays. */
#ifndef MP7_PAD_MP4
#define HuPadBtn Mp7PadBtn
#define HuPadBtnDown Mp7PadBtnDown
#endif
/* v17z228: MP7 ends a motion at its end frame (Hu3DMotionStartEndSet), MP4 at its full length: MP7
   games waiting for a part of a motion waited forever (Bumper Crop, Wheel of Woe). lib/mp7motend.c */
#ifndef MP7_MOTEND_MP4
s32 Mp7MotionEndCheck(s16 modelId);
#define Hu3DMotionEndCheck Mp7MotionEndCheck
#endif
#include "game/printfunc.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"

/* humath.h in MP4 has these commented out */
#ifndef HuSetVecF
#define HuSetVecF(vec, _x, _y, _z) \
    do { (vec)->x = (_x); (vec)->y = (_y); (vec)->z = (_z); } while (0)

#endif
#ifndef HuSubVecF
#define HuSubVecF(dst, src1, src2) VECSubtract(src1, src2, dst)

#endif
#ifndef HuSin
#define HuSin(x) sin(M_PI * (x) / 180.0)
#define HuCos(x) cos(M_PI * (x) / 180.0)
#define HuTan(x) tan(M_PI * (x) / 180.0)
#define HuAtan(y, x) (180.0 * (atan2((y), (x)) / M_PI))

#endif
#ifndef HuSquare
#define HuSquare(x) ((x) * (x))

#endif
#ifndef HuMag2Point2D
#define HuMag2Point2D(x, y) (HuSquare(x) + HuSquare(y))
#define HuMag2Point3D(x, y, z) (HuSquare(x) + HuSquare(y) + HuSquare(z))

#endif

/* MP5/MP7 engine names on MP4 */
#ifndef CHARNO_NONE
#define CHARNO_NONE -1

#endif
s32 Mp7WipeCheckEnd(void); /* MP7: TRUE while the wipe is still running */
#define WipeCheckEnd() Mp7WipeCheckEnd()
#define omOvlReturn(level) omOvlReturnEx((level), 1)
#define HuSprDispOn(gid, mid) HuSprAttrReset((gid), (mid), HUSPR_ATTR_DISPOFF)
#define HuSprDispOff(gid, mid) HuSprAttrSet((gid), (mid), HUSPR_ATTR_DISPOFF)
#define HuSprAnimDataRead(dataNum) HuSprAnimRead(HuDataReadNum((dataNum), HU_MEMNUM_OVL))
#ifndef MTXMultVec
#define MTXMultVec PSMTXMultVec

#endif

/* omAddObj in MP5/MP7 is MP4's omAddObjEx with group -1 */
#define omAddObj(objman, prio, mdlcnt, mtncnt, func) omAddObjEx((objman), (prio), (mdlcnt), (mtncnt), -1, (func))

typedef HUPROCESS OMOBJMAN;
SHARED_SYM extern u32 GlobalCounter;

/* Jingles are streams in both games; MP4's numbers: 1 minigame win, 4 draw. Played straight
 * (MP4 stream numbers), not through a game's sound map. */
s32 Mp7HuAudJinglePlay(s32 streamNo);
#define HuAudJinglePlay(streamNo) Mp7HuAudJinglePlay(streamNo)
#define MSM_STREAM_JNGL_MG_WIN 1
#define MSM_STREAM_JNGL_MG_DRAW 4
#define MSM_STREAM_JNGL_SD_WIN 1

/* MP5/MP7 names of things MP4 has under other names */
#define HEAP_DATA HEAP_HEAP
#define WIPE_TYPE_PREVTYPE WIPE_TYPE_NORMAL
#define FLAG_MG_PRACTICE FLAG_ID_MAKE(1, 12)
#define FLAG_INST_DECA FLAG_ID_MAKE(1, 12)

/* Hu3DCameraPosGet exists in MP5+; MP4 keeps the camera in Hu3DCamera[] */
void Mp7CameraPosGet(s16 camBit, HuVecF *pos, HuVecF *up, HuVecF *target);
#define Hu3DCameraPosGet Mp7CameraPosGet

/* MP7 data numbers (dir << 16 | file, MP7's alphabetical dir ids) of shared archives MP4 also
 * has (mgconst, effect, ...) -> the MP4 file; MP4 data numbers pass through unchanged. */
u32 Mp7DataNum(u32 dataNum);


#endif
