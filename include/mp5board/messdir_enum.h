#ifndef MB5_MESSDIR_ENUM
#define MB5_MESSDIR_ENUM

#include "dolphin/types.h"

#define MESSDIR(id) MESS_##id,

enum {
    #include "mp5board/messdir_table.h"
};

#undef MESSDIR

#define MESSNUM(dir, file) (u32)(((dir) << 16)|(file))

#endif