#ifndef _MP5BOARD_MB5_H
#define _MP5BOARD_MB5_H
/* MP5 port (MP5 boards thread 12-21): what a Mario Party 5 board file (MP5 decomp src/REL/w0NDll/world0N.c) needs
   to compile against Mario Party 4. MP5's library (Hu3D, sprites, objects, processes, audio) is MP4's with a few
   additions (mb5lib below); MP5's board engine (MB*) is declared by MP5's own board headers (copies in
   mp5board/board/) and implemented on the MP4 board engine in src/REL/w01Dll/mp5engine.c. */
#include "dolphin.h"
#include "math.h"
#include "string.h"
#include "ext_math.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework_data.h"
#include "game/hsfman.h"
#include "game/init.h"
#include "game/hu3d.h"
#include "game/humath.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/objsub.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/window.h"
#include "game/wipe.h"
#include "game/board/mp5board.h"

#include "game/msm.h"
#include "mp5board/msm_stream.h"
#include "mp5board/mb5lib.h"
#include "mp5board/board/main.h"
#include "mp5board/board/audio.h"
#include "mp5board/board/branch.h"
#include "mp5board/board/camera.h"
#include "mp5board/board/capsule.h"
#include "mp5board/board/coin.h"
#include "mp5board/board/com.h"
#include "mp5board/board/effect.h"
#include "mp5board/board/guide.h"
#include "mp5board/board/masu.h"
#include "mp5board/board/model.h"
#include "mp5board/board/opening.h"
#include "mp5board/board/player.h"
#include "mp5board/board/roulette.h"
#include "mp5board/board/scroll.h"
#include "mp5board/board/star.h"
#include "mp5board/board/status.h"
#include "mp5board/board/window.h"

/* the board program's entry for an MP5 board (mp5engine.c): MP5's MBObjectSetup + its create / kill */
void Mb5BoardCreate(int boardNo, MBCREATEHOOK create);
void Mb5BoardDestroy(MBKILLHOOK kill);
#endif
