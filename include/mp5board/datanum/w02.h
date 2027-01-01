#ifndef DATANUM_W02_H
#define DATANUM_W02_H

/* Rainbow Dream (MP5 w02.bin; the decomp has no names for this board's files, numbered by file) */
#include "mp5board/datadir_enum.h"

enum {
    W02_BIN_masuData = DATANUM(DATA_w02, 0),
    W02_HSF_map,
    W02_HSF_02,
    W02_HSF_03,
    W02_HSF_04,
    W02_HSF_05,
    W02_HSF_06,
    W02_HSF_07,
    W02_HSF_08,
    W02_HSF_09,
    W02_HSF_0A,
    W02_HSF_0B,
    W02_HSF_0C,
    W02_HSF_0D,
    W02_HSF_0E,
    W02_HSF_0F,
    W02_HSF_10,
    W02_HSF_11,
    W02_HSF_12,
    W02_HSF_13,
    W02_HSF_14,
    W02_HSF_15,
    W02_HSF_16,
    W02_HSF_17,
    W02_HSF_18,
    W02_HSF_19,
    W02_HSF_1A,
    W02_HSF_1B,
    W02_HSF_1C,
    W02_ANM_1D,
    W02_ANM_1E,
};

#define W02_HSF_scroll W02_HSF_1B
#define W02_HSF_capsuleCol W02_HSF_1C
#define W02_ANM_rainbow W02_ANM_1D
#define W02_ANM_splash W02_ANM_1E

#endif
