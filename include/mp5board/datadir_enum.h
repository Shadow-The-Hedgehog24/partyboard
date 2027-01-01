#ifndef MB5_DATADIR_ENUM
#define MB5_DATADIR_ENUM

#define DATADIR(name) _MB5_##name,

enum {
    #include "mp5board/datadir_table.h"
};

#undef DATADIR

#define DATADIR(name) DATA_##name = (_MB5_##name) << 16,

enum {
    #include "mp5board/datadir_table.h"
};

#undef DATADIR

#define DATANUM(dir, file) ((dir)|(file))

#define FILENUM(dataNum) ((dataNum) & 0xFFFF)
#define DIRNUM(dataNum) ((dataNum) & 0xFFFF0000)

#endif