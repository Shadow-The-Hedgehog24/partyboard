#ifndef DATANUM_W03_H
#define DATANUM_W03_H

#include "mp5board/datadir_enum.h"

/* MP5 data/w03.bin (Pirate Dream), names from how w03Dll uses each file (no MP5 decomp header exists) */
enum {
    W03_BIN_masuData = DATANUM(DATA_w03, 0),
    W03_HSF_map,
    W03_HSF_scrollCol,
    W03_HSF_capsuleCol,
    W03_HSF_yyHou,
    W03_HSF_rollRock,
    W03_HSF_bone,
    W03_HSF_unk07,
    W03_HSF_unk08,
    W03_HSF_yyBone,
    W03_HSF_ship,
    W03_HSF_turuhasi,
    W03_HSF_asibaUp,
    W03_HSF_asibaDown,
    W03_HSF_guide,
    W03_HSF_guideMot1,
    W03_HSF_guideMot2,
    W03_ANM_taki,
    W03_ANM_splash,
    W03_HSF_unk13,
    W03_ANM_dust,
    W03_ANM_smoke,
};

#endif
