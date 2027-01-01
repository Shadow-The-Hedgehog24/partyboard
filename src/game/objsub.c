#include "game/objsub.h"
#include "game/data.h"
#include "game/disp.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/window.h"
#include "dolphin/dvd.h"
#include "string.h"
#include "mp6/mp6mg_list.h"
#include "mp5/mp5mg_text.h"
#include "mp6/mp6mg_text.h"
#include "mp7/mp7mg_text.h"


SHARED_SYM MgInfo mgInfoTbl[] = {
    {
        DLL_m401dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x01), // name_mess
        DATADIR_M401, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 0), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 0), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x00), // inst_mess[0]
        MAKE_MESSID(0x21, 0x01), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x03), // inst_mess[3]
    },
    {
        DLL_m402dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x02), // name_mess
        DATADIR_M402, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 1), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 1), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x04), // inst_mess[0]
        MAKE_MESSID(0x21, 0x05), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x07), // inst_mess[3]
    },
    {
        DLL_m403dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x03), // name_mess
        DATADIR_M403, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 2), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 2), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x08), // inst_mess[0]
        MAKE_MESSID(0x21, 0x09), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x0B), // inst_mess[3]
    },
    {
        DLL_m404dll, // ovl
        4, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x04), // name_mess
        DATADIR_M404, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 3), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 3), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x0C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x0D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x0F), // inst_mess[3]
    },
    {
        DLL_m405dll, // ovl
        0, // type
        2, // flag
        0, // record_idx
        MAKE_MESSID(0x17, 0x05), // name_mess
        DATADIR_M405, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 4), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 4), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x10), // inst_mess[0]
        MAKE_MESSID(0x21, 0x11), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x13), // inst_mess[3]
    },
    {
        DLL_m406dll, // ovl
        0, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x06), // name_mess
        DATADIR_M406, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 5), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 5), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x14), // inst_mess[0]
        MAKE_MESSID(0x21, 0x15), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x17), // inst_mess[3]
    },
    {
        DLL_m407dll, // ovl
        0, // type
        3, // flag
        1, // record_idx
        MAKE_MESSID(0x17, 0x07), // name_mess
        DATADIR_M407, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 6), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 6), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x18), // inst_mess[0]
        MAKE_MESSID(0x21, 0x19), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x1B), // inst_mess[3]
    },
    {
        DLL_m408dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x08), // name_mess
        DATADIR_M408, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 7), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 7), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x1C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x1D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x1F), // inst_mess[3]
    },
    {
        DLL_m409dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x09), // name_mess
        DATADIR_M409, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 8), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 8), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x20), // inst_mess[0]
        MAKE_MESSID(0x21, 0x21), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x23), // inst_mess[3]
    },
    {
        DLL_m410dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0A), // name_mess
        DATADIR_M410, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 9), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 9), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x24), // inst_mess[0]
        MAKE_MESSID(0x21, 0x25), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x27), // inst_mess[3]
    },
    {
        DLL_m411dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0B), // name_mess
        DATADIR_M411, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 10), // inst_pic[0]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 11), // inst_pic[1]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 12), // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 62), // mg_pic[0]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 11), // mg_pic[1]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 12), // mg_pic[2]
        MAKE_MESSID(0x21, 0x28), // inst_mess[0]
        MAKE_MESSID(0x21, 0x29), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x2B), // inst_mess[3]
    },
    {
        DLL_m412dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0C), // name_mess
        DATADIR_M412, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 13), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 13), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x2C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x2D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x2F), // inst_mess[3]
    },
    {
        DLL_m413dll, // ovl
        0, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0D), // name_mess
        DATADIR_M413, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 14), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 63), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x30), // inst_mess[0]
        MAKE_MESSID(0x21, 0x31), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x33), // inst_mess[3]
    },
    {
        DLL_m414dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0E), // name_mess
        DATADIR_M414, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 15), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 15), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x34), // inst_mess[0]
        MAKE_MESSID(0x21, 0x35), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x37), // inst_mess[3]
    },
    {
        DLL_m415dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x0F), // name_mess
        DATADIR_M415, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 16), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 16), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x38), // inst_mess[0]
        MAKE_MESSID(0x21, 0x39), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x3B), // inst_mess[3]
    },
    {
        DLL_m416dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x10), // name_mess
        DATADIR_M416, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 17), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 17), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x3C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x3D), // inst_mess[1]
        MAKE_MESSID(0x21, 0x3E), // inst_mess[2]
        MAKE_MESSID(0x21, 0x3F), // inst_mess[3]
    },
    {
        DLL_m417dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x11), // name_mess
        DATADIR_M417, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 18), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 18), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x40), // inst_mess[0]
        MAKE_MESSID(0x21, 0x41), // inst_mess[1]
        MAKE_MESSID(0x21, 0x42), // inst_mess[2]
        MAKE_MESSID(0x21, 0x43), // inst_mess[3]
    },
    {
        DLL_m418dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x12), // name_mess
        DATADIR_M418, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 19), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 19), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x44), // inst_mess[0]
        MAKE_MESSID(0x21, 0x45), // inst_mess[1]
        MAKE_MESSID(0x21, 0x46), // inst_mess[2]
        MAKE_MESSID(0x21, 0x47), // inst_mess[3]
    },
    {
        DLL_m419dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x13), // name_mess
        DATADIR_M419, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 20), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 20), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x48), // inst_mess[0]
        MAKE_MESSID(0x21, 0x49), // inst_mess[1]
        MAKE_MESSID(0x21, 0x4A), // inst_mess[2]
        MAKE_MESSID(0x21, 0x4B), // inst_mess[3]
    },
    {
        DLL_m420dll, // ovl
        1, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x14), // name_mess
        DATADIR_M420, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 21), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 21), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x4C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x4D), // inst_mess[1]
        MAKE_MESSID(0x21, 0x4E), // inst_mess[2]
        MAKE_MESSID(0x21, 0x4F), // inst_mess[3]
    },
    {
        DLL_m421dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x15), // name_mess
        DATADIR_M421, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 22), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 22), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x50), // inst_mess[0]
        MAKE_MESSID(0x21, 0x51), // inst_mess[1]
        MAKE_MESSID(0x21, 0x52), // inst_mess[2]
        MAKE_MESSID(0x21, 0x53), // inst_mess[3]
    },
    {
        DLL_m422dll, // ovl
        1, // type
        1, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x16), // name_mess
        DATADIR_M422, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 23), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 23), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x54), // inst_mess[0]
        MAKE_MESSID(0x21, 0x55), // inst_mess[1]
        MAKE_MESSID(0x21, 0x56), // inst_mess[2]
        MAKE_MESSID(0x21, 0x57), // inst_mess[3]
    },
    {
        DLL_m423dll, // ovl
        1, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x17), // name_mess
        DATADIR_M423, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 24), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 24), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x58), // inst_mess[0]
        MAKE_MESSID(0x21, 0x59), // inst_mess[1]
        MAKE_MESSID(0x21, 0x5A), // inst_mess[2]
        MAKE_MESSID(0x21, 0x5B), // inst_mess[3]
    },
    {
        DLL_m424dll, // ovl
        1, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x18), // name_mess
        DATADIR_M424, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 25), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 25), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x5C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x5D), // inst_mess[1]
        MAKE_MESSID(0x21, 0x5E), // inst_mess[2]
        MAKE_MESSID(0x21, 0x5F), // inst_mess[3]
    },
    {
        DLL_m425dll, // ovl
        2, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x19), // name_mess
        DATADIR_M425, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 26), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 26), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x60), // inst_mess[0]
        MAKE_MESSID(0x21, 0x61), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x63), // inst_mess[3]
    },
    {
        DLL_m426dll, // ovl
        2, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x1A), // name_mess
        DATADIR_M426, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 27), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 27), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x64), // inst_mess[0]
        MAKE_MESSID(0x21, 0x65), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x67), // inst_mess[3]
    },
    {
        DLL_m427dll, // ovl
        2, // type
        2, // flag
        2, // record_idx
        MAKE_MESSID(0x17, 0x1B), // name_mess
        DATADIR_M427, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 28), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 28), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x68), // inst_mess[0]
        MAKE_MESSID(0x21, 0x69), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x6B), // inst_mess[3]
    },
    {
        DLL_m428dll, // ovl
        2, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x1C), // name_mess
        DATADIR_M428, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 29), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 29), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x6C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x6D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x6F), // inst_mess[3]
    },
    {
        DLL_m429dll, // ovl
        2, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x1D), // name_mess
        DATADIR_M429, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 30), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 64), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x70), // inst_mess[0]
        MAKE_MESSID(0x21, 0x71), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x73), // inst_mess[3]
    },
    {
        DLL_m430dll, // ovl
        2, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x1E), // name_mess
        DATADIR_M430, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 31), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 31), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x74), // inst_mess[0]
        MAKE_MESSID(0x21, 0x75), // inst_mess[1]
        MAKE_MESSID(0x21, 0x76), // inst_mess[2]
        MAKE_MESSID(0x21, 0x77), // inst_mess[3]
    },
    {
        DLL_m431dll, // ovl
        2, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x1F), // name_mess
        DATADIR_M431, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 32), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 32), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x78), // inst_mess[0]
        MAKE_MESSID(0x21, 0x79), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x7B), // inst_mess[3]
    },
    {
        DLL_m432dll, // ovl
        2, // type
        3, // flag
        3, // record_idx
        MAKE_MESSID(0x17, 0x20), // name_mess
        DATADIR_M432, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 33), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 33), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x7C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x7D), // inst_mess[1]
        MAKE_MESSID(0x21, 0x7E), // inst_mess[2]
        MAKE_MESSID(0x21, 0x7F), // inst_mess[3]
    },
    {
        DLL_m433dll, // ovl
        7, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x21), // name_mess
        DATADIR_M433, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 34), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 34), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x80), // inst_mess[0]
        MAKE_MESSID(0x37, 0x1F), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x83), // inst_mess[3]
    },
    {
        DLL_m434dll, // ovl
        2, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x22), // name_mess
        DATADIR_M434, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 35), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 35), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x84), // inst_mess[0]
        MAKE_MESSID(0x21, 0x85), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x87), // inst_mess[3]
    },
    {
        DLL_m435dll, // ovl
        3, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x23), // name_mess
        DATADIR_M435, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 36), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 36), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x21, 0x89), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m436dll, // ovl
        3, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x24), // name_mess
        DATADIR_M436, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 37), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 37), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x21, 0x8D), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m437dll, // ovl
        3, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x25), // name_mess
        DATADIR_M437, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 38), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 38), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x21, 0x91), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m438dll, // ovl
        4, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x26), // name_mess
        DATADIR_M438, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 39), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 39), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x94), // inst_mess[0]
        MAKE_MESSID(0x21, 0x95), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x97), // inst_mess[3]
    },
    {
        DLL_m439dll, // ovl
        4, // type
        2, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x27), // name_mess
        DATADIR_M439, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 40), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 40), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x98), // inst_mess[0]
        MAKE_MESSID(0x21, 0x99), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x9B), // inst_mess[3]
    },
    {
        DLL_m440dll, // ovl
        4, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x28), // name_mess
        DATADIR_M440, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 41), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 41), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0x9C), // inst_mess[0]
        MAKE_MESSID(0x21, 0x9D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0x9F), // inst_mess[3]
    },
    {
        DLL_m441dll, // ovl
        4, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x29), // name_mess
        DATADIR_M441, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 42), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 42), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xA0), // inst_mess[0]
        MAKE_MESSID(0x21, 0xA1), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xA3), // inst_mess[3]
    },
    {
        DLL_m442dll, // ovl
        7, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x2A), // name_mess
        DATADIR_M442, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 43), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 65), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xA4), // inst_mess[0]
        MAKE_MESSID(0x37, 0x10), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xA7), // inst_mess[3]
    },
    {
        DLL_m443dll, // ovl
        0, // type
        2, // flag
        5, // record_idx
        MAKE_MESSID(0x17, 0x2B), // name_mess
        DATADIR_M443, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 44), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 44), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xA8), // inst_mess[0]
        MAKE_MESSID(0x21, 0xA9), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xAB), // inst_mess[3]
    },
    {
        DLL_m444dll, // ovl
        5, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x2C), // name_mess
        DATADIR_M444, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 45), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 45), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m445dll, // ovl
        6, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x2D), // name_mess
        DATADIR_M445, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 46), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 46), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xAC), // inst_mess[0]
        MAKE_MESSID(0x21, 0xAD), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xAF), // inst_mess[3]
    },
    {
        DLL_m446dll, // ovl
        6, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x2E), // name_mess
        DATADIR_M446, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 47), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 47), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xB0), // inst_mess[0]
        MAKE_MESSID(0x21, 0xB1), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xB3), // inst_mess[3]
    },
    {
        DLL_m447dll, // ovl
        6, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x2F), // name_mess
        DATADIR_M447, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 48), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 48), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xB4), // inst_mess[0]
        MAKE_MESSID(0x21, 0xB5), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xB7), // inst_mess[3]
    },
    {
        DLL_m448dll, // ovl
        6, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x30), // name_mess
        DATADIR_M448, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 49), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 49), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xB8), // inst_mess[0]
        MAKE_MESSID(0x21, 0xB9), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xBB), // inst_mess[3]
    },
    {
        DLL_m449dll, // ovl
        6, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x31), // name_mess
        DATADIR_M449, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xBC), // inst_mess[0]
        MAKE_MESSID(0x21, 0xBD), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xBF), // inst_mess[3]
    },
    {
        DLL_m450dll, // ovl
        8, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x32), // name_mess
        DATADIR_M450, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 51), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 51), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xC0), // inst_mess[0]
        MAKE_MESSID(0x21, 0xC1), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xC3), // inst_mess[3]
    },
    {
        DLL_m451dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x33), // name_mess
        DATADIR_M451, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 52), // inst_pic[0]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 53), // inst_pic[1]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 54), // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 52), // mg_pic[0]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 53), // mg_pic[1]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 54), // mg_pic[2]
        MAKE_MESSID(0x21, 0xC4), // inst_mess[0]
        MAKE_MESSID(0x37, 0x0D), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xC7), // inst_mess[3]
    },
    {
        DLL_m450dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x33), // name_mess
        DATADIR_M450, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 55), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 55), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m453dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x34), // name_mess
        DATADIR_M450, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xC8), // inst_mess[0]
        MAKE_MESSID(0x37, 0x0A), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xCB), // inst_mess[3]
    },
    {
        DLL_m450dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x33), // name_mess
        DATADIR_M450, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 55), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 55), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m455dll, // ovl
        4, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x35), // name_mess
        DATADIR_M455, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 56), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 56), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xCC), // inst_mess[0]
        MAKE_MESSID(0x21, 0xCD), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xCF), // inst_mess[3]
    },
    {
        DLL_m456dll, // ovl
        0, // type
        3, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x36), // name_mess
        DATADIR_M456, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 57), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 57), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        MAKE_MESSID(0x21, 0xD0), // inst_mess[0]
        MAKE_MESSID(0x21, 0xD1), // inst_mess[1]
        0, // inst_mess[2]
        MAKE_MESSID(0x21, 0xD3), // inst_mess[3]
    },
    {
        DLL_m457dll, // ovl
        8, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x37), // name_mess
        DATADIR_M457, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 58), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 58), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m458dll, // ovl
        8, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 59), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 59), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m459dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x37, 0x13), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m460dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x37, 0x16), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m461dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x37, 0x19), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m462dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x37, 0x1C), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    {
        DLL_m463dll, // ovl
        7, // type
        0, // flag
        255, // record_idx
        MAKE_MESSID(0x17, 0x38), // name_mess
        DATADIR_M458, // data_dir
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        DATA_MAKE_NUM(DATADIR_INSTPIC, 50), // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        MAKE_MESSID(0x37, 0x07), // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
    /* MP7 port: one row per entry of include/mp7/mp7mg_list.h (MP7MG_FIRST on). flag 0x80 = MP7 row,
     * bit 0 = allowed with every minigame-list setting. name_mess / inst_mess are filled by
     * Mp7MgInit (string pointers). A row is only offered when its REL is on the disc. */
#define MP7MG(no, type, pic, name) \
    { DLL_m##no##dll, type, 0x81, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP7INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP7INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
    MP7MG_LIST
#undef MP7MG
    /* MP3 port: one row per entry of include/mp3/mp3mg_list.h (MP3MG_FIRST on). flag 0x80 = ported
     * row (like MP7's), 0x40 = MP3 row, bit 0 = allowed with every minigame-list setting. */
#define MP3MG(no, type, pic, name) \
    { DLL_m##no##dll, type, 0xC1, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP3INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP3INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
#define MP3MG_N64(no, type, pic, name) \
    { DLL_m##no##_n64dll, type, 0xC1, 255, 0, DATADIR_M##no##_N64, \
      DATA_MAKE_NUM(DATADIR_MP3INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP3INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
    MP3MG_LIST
#undef MP3MG_N64
#undef MP3MG
    /* MP2 port: one row per entry of include/mp2/mp2mg_list.h (MP2MG_FIRST on). flag 0x80 = ported
     * row, 0x20 = MP2 row, bit 0 = allowed with every minigame-list setting. */
#define MP2MG(no, type, pic, name) \
    { DLL_m##no##dll, type, 0xA1, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP2INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP2INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
    MP2MG_LIST
#undef MP2MG
    /* MP1 port: one row per entry of include/mp1/mp1mg_list.h (MP1MG_FIRST on). flag 0x80 = ported
     * row, 0x10 = MP1 row, bit 0 = allowed with every minigame-list setting. */
#define MP1MG(no, type, pic, name) \
    { DLL_m##no##dll, type, 0x91, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP1INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP1INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
    MP1MG_LIST
#undef MP1MG
    /* MP5 port: one row per entry of include/mp5/mp5mg_list.h (MP5MG_FIRST on). flag 0x80 = ported
     * row, 0x08 = MP5 row, bit 0 = allowed with every minigame-list setting. */
#define MP5MG(no, type, pic, mp5type, name) \
    { DLL_m##no##dll, type, 0x89, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP5INSTPIC, pic), 0, 0, DATA_MAKE_NUM(DATADIR_MP5INSTPIC, pic), 0, 0, \
      0, 0, 0, 0 },
    MP5MG_LIST
#undef MP5MG
    /* MP6 port: one row per entry of include/mp6/mp6mg_list.h (MP6MG_FIRST on). flag 0x80 = ported
     * row, 0x04 = MP6 row, bit 0 = allowed with every minigame-list setting. */
#define MP6MG(no, type, day, night, mp6ovl, flags, name) \
    { DLL_m##no##dll, type, 0x85, 255, 0, DATADIR_M##no, \
      DATA_MAKE_NUM(DATADIR_MP6INSTPIC, day), 0, 0, DATA_MAKE_NUM(DATADIR_MP6INSTPIC, day), 0, 0, \
      0, 0, 0, 0 },
    MP6MG_LIST
#undef MP6MG
    {
        ((u16)DLL_NONE), // ovl
        0, // type
        0, // flag
        255, // record_idx
        0, // name_mess
        0, // data_dir
        0, // inst_pic[0]
        0, // inst_pic[1]
        0, // inst_pic[2]
        0, // mg_pic[0]
        0, // mg_pic[1]
        0, // mg_pic[2]
        0, // inst_mess[0]
        0, // inst_mess[1]
        0, // inst_mess[2]
        0, // inst_mess[3]
    },
};

void MGSeqPracticeExitCheck(omObjData *);

SHARED_SYM s16 mgTypeCurr;
SHARED_SYM s16 mgBattleStar[4];
SHARED_SYM s16 mgBattleStarMax;
SHARED_SYM u8 lbl_801D3E94;
SHARED_SYM u32 mgRecordExtra;
SHARED_SYM s32 mgQuitExtraF;
SHARED_SYM s32 mgPracticeEnableF;
SHARED_SYM s32 mgInstExitEnableF;
SHARED_SYM u8 mgBoardHostEnableF;

SHARED_SYM s16 mgTicTacToeGrid[3][3];
SHARED_SYM u8 mgIndexList[256];
SHARED_SYM GameStat mgGameStatBackup;

s32 omMgIndexGet(s16 overlay)
{
    s32 i;
    MgInfo *info;

    info = mgInfoTbl;

    for (i = 0; info->ovl != ((u16)DLL_NONE); i++) {
        if (info->ovl == overlay) {
            return (s16)i;
        }
        info++;
    }

    return -1;
}

void omGameSysInit(Process *objman)
{
    s32 i;
    omObjData *obj;

    omSystemKeyCheckSetup(objman);
    Hu3DCameraScissorSet(1, 0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
    omSysPauseEnable(0);

    for (i = 0; i < 4; i++) {
        GWPlayerCoinWinSet(i, 0);
        GWPlayerCoinCollectSet(i, 0);
    }

    if (mgPracticeEnableF != 0) {
        obj = omAddObjEx(objman, 0x7FDC, 0, 0, -1, MGSeqPracticeExitCheck);
        omSetStatBit(obj, 0xA0U);
    }
}

void omVibrate(s16 player, s16 duration, s16 off, s16 on)
{
    if (player < 0 || player >= 4) {
        return;
    }
    if (GWRumbleGet() != 0 && GWPlayerCfg[player].iscom == 0) {
        HuPadRumbleSet(GWPlayerCfg[player].pad_idx, duration, off, on);
    }
}

/* MP7 port (SHARED, see /mnt/project-files/mp7-minigames/SHARED.md) */
static const char *mp7MgName[MP7MG_COUNT] = {
#define MP7MG(no, type, pic, name) name,
    MP7MG_LIST
#undef MP7MG
};
static const s16 mp7MgNo[MP7MG_COUNT] = {
#define MP7MG(no, type, pic, name) no,
    MP7MG_LIST
#undef MP7MG
};
static const char *mp7MgText[MP7MG_COUNT][4] = {
#define MP7MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP7MG_TEXT_LIST
#undef MP7MGTEXT
};
static u8 mp7MgState[MP7MG_COUNT]; /* 0 not checked, 1 REL on the disc, 2 missing */
/* MP3 port (include/mp3/mp3mg_list.h) */
static const char *mp3MgName[MP3MG_COUNT] = {
#define MP3MG(no, type, pic, name) name,
#define MP3MG_N64(no, type, pic, name) name,
    MP3MG_LIST
#undef MP3MG_N64
#undef MP3MG
};
static const s16 mp3MgNo[MP3MG_COUNT] = {
#define MP3MG(no, type, pic, name) no,
#define MP3MG_N64(no, type, pic, name) no,
    MP3MG_LIST
#undef MP3MG_N64
#undef MP3MG
};
static const char *mp3MgText[MP3MG_COUNT][4] = {
#define MP3MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP3MG_TEXT_LIST
#undef MP3MGTEXT
};
static u8 mp3MgState[MP3MG_COUNT];
/* MP2 port (include/mp2/mp2mg_list.h) */
static const char *mp2MgName[MP2MG_COUNT > 0 ? MP2MG_COUNT : 1] = {
#define MP2MG(no, type, pic, name) name,
    MP2MG_LIST
#undef MP2MG
#if MP2MG_COUNT == 0
    NULL
#endif
};
static const s16 mp2MgNo[MP2MG_COUNT > 0 ? MP2MG_COUNT : 1] = {
#define MP2MG(no, type, pic, name) no,
    MP2MG_LIST
#undef MP2MG
#if MP2MG_COUNT == 0
    0
#endif
};
static const char *mp2MgText[MP2MG_COUNT > 0 ? MP2MG_COUNT : 1][4] = {
#define MP2MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP2MG_TEXT_LIST
#undef MP2MGTEXT
#if MP2MG_COUNT == 0
    { NULL, NULL, NULL, NULL }
#endif
};
static u8 mp2MgState[MP2MG_COUNT > 0 ? MP2MG_COUNT : 1];
/* MP1 port (include/mp1/mp1mg_list.h) */
static const char *mp1MgName[MP1MG_COUNT > 0 ? MP1MG_COUNT : 1] = {
#define MP1MG(no, type, pic, name) name,
    MP1MG_LIST
#undef MP1MG
#if MP1MG_COUNT == 0
    NULL
#endif
};
static const s16 mp1MgNo[MP1MG_COUNT > 0 ? MP1MG_COUNT : 1] = {
#define MP1MG(no, type, pic, name) no,
    MP1MG_LIST
#undef MP1MG
#if MP1MG_COUNT == 0
    0
#endif
};
static const char *mp1MgText[MP1MG_COUNT > 0 ? MP1MG_COUNT : 1][4] = {
#define MP1MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP1MG_TEXT_LIST
#undef MP1MGTEXT
#if MP1MG_COUNT == 0
    { NULL, NULL, NULL, NULL }
#endif
};
static u8 mp1MgState[MP1MG_COUNT > 0 ? MP1MG_COUNT : 1];
/* MP5 port (include/mp5/mp5mg_list.h) */
static const char *mp5MgName[MP5MG_COUNT] = {
#define MP5MG(no, type, pic, mp5type, name) name,
    MP5MG_LIST
#undef MP5MG
};
static const s16 mp5MgNo[MP5MG_COUNT] = {
#define MP5MG(no, type, pic, mp5type, name) no,
    MP5MG_LIST
#undef MP5MG
};
static const char *mp5MgText[MP5MG_COUNT][4] = {
#define MP5MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP5MG_TEXT_LIST
#undef MP5MGTEXT
};
static u8 mp5MgState[MP5MG_COUNT];
/* MP6 port (include/mp6/mp6mg_list.h) */
static const char *mp6MgName[MP6MG_COUNT] = {
#define MP6MG(no, type, day, night, mp6ovl, flags, name) name,
    MP6MG_LIST
#undef MP6MG
};
static const s16 mp6MgNo[MP6MG_COUNT] = {
#define MP6MG(no, type, day, night, mp6ovl, flags, name) no,
    MP6MG_LIST
#undef MP6MG
};
static const char *mp6MgText[MP6MG_COUNT][4] = {
#define MP6MGTEXT(no, t0, t1, t2, t3) { t0, t1, t2, t3 },
    MP6MG_TEXT_LIST
#undef MP6MGTEXT
};
static u8 mp6MgState[MP6MG_COUNT];
static s32 mp7MgInitDone;

static void Mp7MgInit(void)
{
    s32 i;
    s32 j;
    MgInfo *info;

    if (mp7MgInitDone) {
        return;
    }
    mp7MgInitDone = 1;
    for (i = 0; i < MP7MG_COUNT; i++) {
        info = &mgInfoTbl[MP7MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp7MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp7MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp7MgText[i][j]);
            }
        }
    }
    for (i = 0; i < MP3MG_COUNT; i++) {
        info = &mgInfoTbl[MP3MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp3MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp3MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp3MgText[i][j]);
            }
        }
    }
    for (i = 0; i < MP2MG_COUNT; i++) {
        info = &mgInfoTbl[MP2MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp2MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp2MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp2MgText[i][j]);
            }
        }
    }
    for (i = 0; i < MP1MG_COUNT; i++) {
        info = &mgInfoTbl[MP1MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp1MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp1MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp1MgText[i][j]);
            }
        }
    }
    for (i = 0; i < MP5MG_COUNT; i++) {
        info = &mgInfoTbl[MP5MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp5MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp5MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp5MgText[i][j]);
            }
        }
    }
    for (i = 0; i < MP6MG_COUNT; i++) {
        info = &mgInfoTbl[MP6MG_FIRST + i];
        if (info->name_mess == 0) {
            info->name_mess = PPC_INTERN_MES_PTR(mp6MgName[i]);
        }
        for (j = 0; j < 4; j++) {
            if (info->inst_mess[j] == 0 && mp6MgText[i][j] != NULL) {
                info->inst_mess[j] = PPC_INTERN_MES_PTR(mp6MgText[i][j]);
            }
        }
    }
}

/* 1 for an MP3 row of mgInfoTbl */
s32 Mp3MgIs(s32 idx)
{
    return idx >= MP3MG_FIRST && idx < MP3MG_FIRST + MP3MG_COUNT;
}

/* MP3 minigame number (3NN) whose REL is overlay ovl, or -1.
 * Note: MP7X bank ids 300..302 are reserved for MP3/MP2/MP1 board item SFX,
 * so MP3 minigames 301 and 302 use MP7X bank ids 391 and 392. */
s32 Mp3MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP3MG_COUNT; i++) {
        if (mgInfoTbl[MP3MG_FIRST + i].ovl == ovl) {
            s32 no = mp3MgNo[i];
            if (no == 301) {
                return 391;
            }
            if (no == 302) {
                return 392;
            }
            return no;
        }
    }
    return -1;
}

/* 1 for an MP2 row of mgInfoTbl */
s32 Mp2MgIs(s32 idx)
{
    return idx >= MP2MG_FIRST && idx < MP2MG_FIRST + MP2MG_COUNT;
}

/* MP2 minigame number (2NN) whose REL is overlay ovl, or -1 */
s32 Mp2MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP2MG_COUNT; i++) {
        if (mgInfoTbl[MP2MG_FIRST + i].ovl == ovl) {
            return mp2MgNo[i];
        }
    }
    return -1;
}

/* 1 for an MP1 row of mgInfoTbl */
s32 Mp1MgIs(s32 idx)
{
    return idx >= MP1MG_FIRST && idx < MP1MG_FIRST + MP1MG_COUNT;
}

/* MP1 minigame number (1NN) whose REL is overlay ovl, or -1 */
s32 Mp1MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP1MG_COUNT; i++) {
        if (mgInfoTbl[MP1MG_FIRST + i].ovl == ovl) {
            return mp1MgNo[i];
        }
    }
    return -1;
}

/* 1 for an MP5 row of mgInfoTbl */
s32 Mp5MgIs(s32 idx)
{
    return idx >= MP5MG_FIRST && idx < MP5MG_FIRST + MP5MG_COUNT;
}

/* MP5 minigame number (5NN) whose REL is overlay ovl, or -1 */
s32 Mp5MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP5MG_COUNT; i++) {
        if (mgInfoTbl[MP5MG_FIRST + i].ovl == ovl) {
            return mp5MgNo[i];
        }
    }
    return -1;
}

/* 1 for an MP6 row of mgInfoTbl */
s32 Mp6MgIs(s32 idx)
{
    return idx >= MP6MG_FIRST && idx < MP6MG_FIRST + MP6MG_COUNT;
}

/* MP6 minigame number (6NN) whose REL is overlay ovl, or -1 */
s32 Mp6MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP6MG_COUNT; i++) {
        if (mgInfoTbl[MP6MG_FIRST + i].ovl == ovl) {
            return mp6MgNo[i];
        }
    }
    return -1;
}

/* game number (1, 2, 3, 4, 5, 6, 7) for mgInfoTbl row idx, or 0 if out of range */
s32 MpPortGameOf(s32 idx)
{
    if (idx < 0) {
        return 0;
    }
    if (idx < MP7MG_FIRST) {
        return 4;
    }
    if (idx < MP7MG_FIRST + MP7MG_COUNT) {
        return 7;
    }
    if (idx < MP3MG_FIRST + MP3MG_COUNT) {
        return 3;
    }
    if (idx < MP2MG_FIRST + MP2MG_COUNT) {
        return 2;
    }
    if (idx < MP1MG_FIRST + MP1MG_COUNT) {
        return 1;
    }
    if (idx < MP5MG_FIRST + MP5MG_COUNT) {
        return 5;
    }
    if (idx < MP6MG_FIRST + MP6MG_COUNT) {
        return 6;
    }
    return 0;
}

/* an MP3 row is usable when dll/m3NNdll.rel, data/m3NN.bin, data/mp3sys.bin and
 * data/mp3instpic.bin are on the disc (302/303/330/333 use _n64 suffix to avoid vanilla MP4 files) */
static s32 Mp3MgUsable(s32 i)
{
    char path[28];
    s32 no;

    if (i < 0 || i >= MP3MG_COUNT) {
        return 0;
    }
    no = mp3MgNo[i];

    if (mp3MgState[i] == 0) {
        if (no == 302 || no == 303 || no == 330 || no == 333) {
            strcpy(path, "dll/m000_n64dll.rel");
        } else {
            strcpy(path, "dll/m000dll.rel");
        }
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        mp3MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        if (no == 302 || no == 303 || no == 330 || no == 333) {
            strcpy(path, "data/m000_n64.bin");
        } else {
            strcpy(path, "data/m000.bin");
        }
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp3instpic.bin") < 0
            || DVDConvertPathToEntrynum("data/mp3sys.bin") < 0) {
            mp3MgState[i] = 2;
        }
    }
    return mp3MgState[i] == 1;
}

/* an MP2 row is usable when dll/m2NNdll.rel, data/m2NN.bin and data/mp2instpic.bin are on the disc */
static s32 Mp2MgUsable(s32 i)
{
    char path[20];
    s32 no;

    if (i < 0 || i >= MP2MG_COUNT) {
        return 0;
    }
    no = mp2MgNo[i];
    if (mp2MgState[i] == 0) {
        strcpy(path, "dll/m000dll.rel");
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        mp2MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        strcpy(path, "data/m000.bin");
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp2instpic.bin") < 0) {
            mp2MgState[i] = 2;
        }
    }
    return mp2MgState[i] == 1;
}

/* an MP1 row is usable when dll/m1NNdll.rel, data/m1NN.bin and data/mp1instpic.bin are on the disc */
static s32 Mp1MgUsable(s32 i)
{
    char path[20];
    s32 no;

    if (i < 0 || i >= MP1MG_COUNT) {
        return 0;
    }
    no = mp1MgNo[i];
    if (mp1MgState[i] == 0) {
        strcpy(path, "dll/m000dll.rel");
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        mp1MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        strcpy(path, "data/m000.bin");
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp1instpic.bin") < 0) {
            mp1MgState[i] = 2;
        }
    }
    return mp1MgState[i] == 1;
}

/* an MP5 row is usable when dll/m5NNdll.rel, data/m5NN.bin and data/mp5instpic.bin are on the disc */
static s32 Mp5MgUsable(s32 i)
{
    char path[24];
    s32 no;

    if (i < 0 || i >= MP5MG_COUNT) {
        return 0;
    }
    no = mp5MgNo[i];
    if (mp5MgState[i] == 0) {
        strcpy(path, "dll/m000dll.rel");
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        mp5MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        strcpy(path, "data/m000.bin");
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp5instpic.bin") < 0) {
            mp5MgState[i] = 2;
        }
    }
    return mp5MgState[i] == 1;
}

/* an MP6 row is usable when dll/m6NNdll.rel, data/m6NN.bin and data/mp6instpic.bin are on the disc */
static s32 Mp6MgUsable(s32 i)
{
    char path[24];
    s32 no;

    if (i < 0 || i >= MP6MG_COUNT) {
        return 0;
    }
    no = mp6MgNo[i];
    if (mp6MgState[i] == 0) {
        strcpy(path, "dll/m000dll.rel");
        path[5] = '0' + no / 100;
        path[6] = '0' + (no / 10) % 10;
        path[7] = '0' + no % 10;
        mp6MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        strcpy(path, "data/m000.bin");
        path[6] = '0' + no / 100;
        path[7] = '0' + (no / 10) % 10;
        path[8] = '0' + no % 10;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp6instpic.bin") < 0) {
            mp6MgState[i] = 2;
        }
    }
    return mp6MgState[i] == 1;
}

/* MP7 minigame number (7NN) whose REL is overlay ovl, or -1 */
s32 Mp7MgOvlNo(s32 ovl)
{
    s32 i;

    for (i = 0; i < MP7MG_COUNT; i++) {
        if (mgInfoTbl[MP7MG_FIRST + i].ovl == ovl) {
            return mp7MgNo[i];
        }
    }
    return -1;
}

/* mgInfoTbl index of MP7 minigame 7NN, or -1 */
s32 Mp7MgIndex(s32 no)
{
    s32 i;

    for (i = 0; i < MP7MG_COUNT; i++) {
        if (mp7MgNo[i] == no) {
            return MP7MG_FIRST + i;
        }
    }
    return -1;
}

/* 1 for every MP4 row; for a ported row 1 only when its REL, data archive and instpic are on the disc */
s32 Mp7MgUsable(s32 idx)
{
    s32 i;
    char path[20];

    Mp7MgInit();
    if (idx < 0) {
        return 0;
    }
    if (idx < MP7MG_FIRST) {
        return 1;
    }
    i = idx - MP7MG_FIRST;
    if (i >= MP7MG_COUNT) {
        if (Mp3MgIs(idx)) {
            return Mp3MgUsable(idx - MP3MG_FIRST);
        }
        if (Mp2MgIs(idx)) {
            return Mp2MgUsable(idx - MP2MG_FIRST);
        }
        if (Mp1MgIs(idx)) {
            return Mp1MgUsable(idx - MP1MG_FIRST);
        }
        if (Mp5MgIs(idx)) {
            return Mp5MgUsable(idx - MP5MG_FIRST);
        }
        if (Mp6MgIs(idx)) {
            return Mp6MgUsable(idx - MP6MG_FIRST);
        }
        return 0;
    }
    if (mp7MgState[i] == 0) {
        path[0] = 'd'; path[1] = 'l'; path[2] = 'l'; path[3] = '/'; path[4] = 'm';
        path[5] = '0' + mp7MgNo[i] / 100;
        path[6] = '0' + (mp7MgNo[i] / 10) % 10;
        path[7] = '0' + mp7MgNo[i] % 10;
        path[8] = 'd'; path[9] = 'l'; path[10] = 'l'; path[11] = '.'; path[12] = 'r'; path[13] = 'e'; path[14] = 'l';
        path[15] = 0;
        mp7MgState[i] = (DVDConvertPathToEntrynum(path) >= 0) ? 1 : 2;
        /* the build copies every REL, so the game's data (made from the MP7 disc) decides */
        path[0] = 'd'; path[1] = 'a'; path[2] = 't'; path[3] = 'a'; path[4] = '/'; path[5] = 'm';
        path[6] = '0' + mp7MgNo[i] / 100;
        path[7] = '0' + (mp7MgNo[i] / 10) % 10;
        path[8] = '0' + mp7MgNo[i] % 10;
        path[9] = '.'; path[10] = 'b'; path[11] = 'i'; path[12] = 'n'; path[13] = 0;
        if (DVDConvertPathToEntrynum(path) < 0 || DVDConvertPathToEntrynum("data/mp7instpic.bin") < 0) {
            mp7MgState[i] = 2;
        }
    }
    return mp7MgState[i] == 1;
}

/* TRUE if at least 1 usable game from that era (1, 2, 3, 4, 7) is on the disc */
s32 MpPortHasUsableGame(s32 game)
{
    s32 i;
    s32 first;
    s32 end;

    if (game == 4) {
        return 1;
    }
    if (game == 7) {
        first = MP7MG_FIRST;
        end = MP7MG_FIRST + MP7MG_COUNT;
    } else if (game == 3) {
        first = MP3MG_FIRST;
        end = MP3MG_FIRST + MP3MG_COUNT;
    } else if (game == 2) {
        first = MP2MG_FIRST;
        end = MP2MG_FIRST + MP2MG_COUNT;
    } else if (game == 1) {
        first = MP1MG_FIRST;
        end = MP1MG_FIRST + MP1MG_COUNT;
    } else if (game == 5) {
        first = MP5MG_FIRST;
        end = MP5MG_FIRST + MP5MG_COUNT;
    } else if (game == 6) {
        first = MP6MG_FIRST;
        end = MP6MG_FIRST + MP6MG_COUNT;
    } else {
        return 0;
    }
    for (i = first; i < end; i++) {
        if (Mp7MgUsable(i) && !Mp7MgIsMic(i)) {
            return 1;
        }
    }
    return 0;
}


/* MP7 mic minigames (played with buttons, src/REL/mp7/mic/mp7mic.c): Kyle 2026-12-01, never in the
 * roulette or the Duel/DK pools, only on the Mic Spaces of MP7 rules (board/battle.c) and in free play */
s32 Mp7MgIsMic(s32 idx)
{
    s32 no;

    if (idx < MP7MG_FIRST || idx >= MP7MG_FIRST + MP7MG_COUNT) {
        return 0;
    }
    no = mp7MgNo[idx - MP7MG_FIRST];
    return no == 715 || no == 716 || no == 717 || no == 719 || no == 720 || no == 729 || no == 730 || no == 731
        || no == 732 || no == 788;
}

/* Minigame filter: 0 = MP4, 1 = MP7, 2 = All (default), 3 = MP3, 4 = MP1, 5 = MP2.
 * The game settings screen (filter thread) sets it; it decides where it is saved. */
static s8 mp7MgFilter = MP7MG_FILTER_ALL;

s32 Mp7MgFilterGet(void)
{
    return mp7MgFilter;
}

void Mp7MgFilterSet(s32 filter)
{
    if (filter < MP7MG_FILTER_MP4 || filter > MP7MG_FILTER_MP6) {
        filter = MP7MG_FILTER_ALL;
    }
    mp7MgFilter = filter;
}

/* 1 when the roulette may offer mgInfoTbl row idx for a minigame of MP4 type `type`: the REL is
 * on the disc and the filter allows it. If the filter picks a single ported game (MP1/MP2/MP3/MP7)
 * and no usable non-mic game of that type is installed for that game, MP4 games are offered instead
 * so the roulette never ends up empty. */
s32 Mp7MgAllowed(s32 idx, s32 type)
{
    s32 i;
    s32 targetGame;
    s32 rowGame;
    s32 first;
    s32 end;

    if (!Mp7MgUsable(idx) || Mp7MgIsMic(idx)) {
        return 0; /* mic games: Mic Spaces only */
    }
    if (mp7MgFilter == MP7MG_FILTER_ALL) {
        return 1;
    }
    if (mp7MgFilter == MP7MG_FILTER_MP4) {
        return idx < MP7MG_FIRST;
    }
    if (mp7MgFilter == MP7MG_FILTER_MP7) {
        targetGame = 7;
        first = MP7MG_FIRST;
        end = MP7MG_FIRST + MP7MG_COUNT;
    } else if (mp7MgFilter == MP7MG_FILTER_MP3) {
        targetGame = 3;
        first = MP3MG_FIRST;
        end = MP3MG_FIRST + MP3MG_COUNT;
    } else if (mp7MgFilter == MP7MG_FILTER_MP2) {
        targetGame = 2;
        first = MP2MG_FIRST;
        end = MP2MG_FIRST + MP2MG_COUNT;
    } else if (mp7MgFilter == MP7MG_FILTER_MP1) {
        targetGame = 1;
        first = MP1MG_FIRST;
        end = MP1MG_FIRST + MP1MG_COUNT;
    } else if (mp7MgFilter == MP7MG_FILTER_MP5) {
        targetGame = 5;
        first = MP5MG_FIRST;
        end = MP5MG_FIRST + MP5MG_COUNT;
    } else if (mp7MgFilter == MP7MG_FILTER_MP6) {
        targetGame = 6;
        first = MP6MG_FIRST;
        end = MP6MG_FIRST + MP6MG_COUNT;
    } else {
        return 1;
    }
    rowGame = MpPortGameOf(idx);
    if (rowGame == targetGame) {
        return 1;
    }
    if (rowGame != 4) {
        return 0;
    }
    for (i = first; i < end; i++) {
        if (mgInfoTbl[i].type == type && Mp7MgUsable(i) && !Mp7MgIsMic(i)) {
            return 0;
        }
    }
    return 1;
}

/* ---- records of the MP5, MP6 and MP7 minigames ----
 * MP4's GameStat has no room for them. The three tables live here, in main.dol, so they stay while minigame overlays
 * come and go, and saveload.c keeps them in the save file as one block of their own (MG_RECORD_SAVE_SIZE bytes in front
 * of the Bowser Mode block): MgRecordSaveWrite puts them there with every save, MgRecordSaveRead takes them back when a
 * file is loaded. A file without the block (an older save) or with a damaged one gives the starting records.
 * Times are in frames. */
#define MG_RECORD_MP5_MAX 12
#define MG_RECORD_MP6_MAX 8
#define MG_RECORD_MP7_MAX 64
#define MG_RECORD_ALL (MG_RECORD_MP5_MAX + MG_RECORD_MP6_MAX + MG_RECORD_MP7_MAX)

#define MG_RECORD_MAGIC 0x4D473536 /* "MG56" */
#define MG_RECORD_VERSION 1
#define MG_RECORD_HEAD 12 /* magic, version, sum */

typedef char mgRecordSaveCheck[(MG_RECORD_HEAD + MG_RECORD_ALL * 4 <= MG_RECORD_SAVE_SIZE) ? 1 : -1];

/* a new MP5 save file */
static const u32 mp5MgRecordNew[MG_RECORD_MP5_MAX] = { 90, 15, 3600, 2700, 900, 9000, 30, 200, 5000, 5000, 5000, 5000 };
/* a new MP6 save file: m606 m608 m618 m638 m648 m650 m652 (times), m678 (score) */
static const u32 mp6MgRecordNew[MG_RECORD_MP6_MAX] = { 3600, 1080, 7200, 3600, 3600, 3600, 3600, 0 };
/* MP7: the time games (m704 706 712 714 734 736 740, 742 751 755) take a new record only when it is BELOW the old one,
 * so they start at the longest time their clock can show. 11 (m756) and 13 (m776) are scores, 7 and 12 are not used. */
#define MP7_TIME_NEW 18000
static const u32 mp7MgRecordNew[14] = { MP7_TIME_NEW, MP7_TIME_NEW, MP7_TIME_NEW, MP7_TIME_NEW, MP7_TIME_NEW,
    MP7_TIME_NEW, MP7_TIME_NEW, 0, MP7_TIME_NEW, MP7_TIME_NEW, MP7_TIME_NEW, 0, 0, 0 };

static u32 mgRecordAll[MG_RECORD_ALL]; /* MP5, then MP6, then MP7 */
static u8 mgRecordReadyF;
static u8 mgRecordChangedF; /* a new record that is not in the save file yet */

#define MG_RECORD_MP5 (&mgRecordAll[0])
#define MG_RECORD_MP6 (&mgRecordAll[MG_RECORD_MP5_MAX])
#define MG_RECORD_MP7 (&mgRecordAll[MG_RECORD_MP5_MAX + MG_RECORD_MP6_MAX])

void MgRecordReset(void)
{
    s32 i;

    for (i = 0; i < MG_RECORD_MP5_MAX; i++) {
        MG_RECORD_MP5[i] = mp5MgRecordNew[i];
    }
    for (i = 0; i < MG_RECORD_MP6_MAX; i++) {
        MG_RECORD_MP6[i] = mp6MgRecordNew[i];
    }
    for (i = 0; i < MG_RECORD_MP7_MAX; i++) {
        MG_RECORD_MP7[i] = (i < 14) ? mp7MgRecordNew[i] : 0;
    }
    mgRecordReadyF = TRUE;
    mgRecordChangedF = FALSE;
}

/* the mini-game mode saves on the way out only when something changed (mgmode.c) */
BOOL MgRecordChangedGet(void)
{
    return mgRecordChangedF;
}

static u32 MgRecordGet(u32 *table, s32 max, s32 recordNo)
{
    if (!mgRecordReadyF) {
        MgRecordReset(); /* no save file loaded yet */
    }
    if (recordNo < 0 || recordNo >= max) {
        return 0;
    }
    return table[recordNo];
}

/* practice never counts, as in GWMGRecordSet */
static void MgRecordSet(u32 *table, s32 max, s32 recordNo, u32 value)
{
    if (!mgRecordReadyF) {
        MgRecordReset();
    }
    if (recordNo < 0 || recordNo >= max || _CheckFlag(FLAG_ID_MAKE(1, 12))) {
        return;
    }
    if (table[recordNo] != value) {
        table[recordNo] = value;
        mgRecordChangedF = TRUE;
    }
}

u32 Mp5MgRecordGet(s32 recordNo)
{
    return MgRecordGet(MG_RECORD_MP5, MG_RECORD_MP5_MAX, recordNo);
}

void Mp5MgRecordSet(s32 recordNo, u32 value)
{
    MgRecordSet(MG_RECORD_MP5, MG_RECORD_MP5_MAX, recordNo, value);
}

u32 Mp6MgRecordGet(s32 recordNo)
{
    return MgRecordGet(MG_RECORD_MP6, MG_RECORD_MP6_MAX, recordNo);
}

void Mp6MgRecordSet(s32 recordNo, u32 value)
{
    MgRecordSet(MG_RECORD_MP6, MG_RECORD_MP6_MAX, recordNo, value);
}

u32 Mp7MgRecordGet(s32 recordNo)
{
    return MgRecordGet(MG_RECORD_MP7, MG_RECORD_MP7_MAX, recordNo);
}

void Mp7MgRecordSet(s32 recordNo, u32 value)
{
    MgRecordSet(MG_RECORD_MP7, MG_RECORD_MP7_MAX, recordNo, value);
}

/* the block in the save file, big endian: magic, version, sum, then the 84 records */

static void MgRecordPut(u8 *buf, u32 value)
{
    buf[0] = value >> 24;
    buf[1] = value >> 16;
    buf[2] = value >> 8;
    buf[3] = value;
}

static u32 MgRecordTake(const u8 *buf)
{
    return ((u32)buf[0] << 24) | ((u32)buf[1] << 16) | ((u32)buf[2] << 8) | buf[3];
}

/* over the whole block except the sum itself; the place of every byte counts */
static u32 MgRecordSum(const u8 *buf)
{
    u32 sum = 0x5A17;
    s32 i;

    for (i = 0; i < MG_RECORD_SAVE_SIZE; i++) {
        if (i < 8 || i >= MG_RECORD_HEAD) {
            sum = sum * 31 + buf[i];
        }
    }
    return sum;
}

void MgRecordSaveWrite(u8 *buf)
{
    s32 i;

    if (!mgRecordReadyF) {
        MgRecordReset();
    }
    memset(buf, 0, MG_RECORD_SAVE_SIZE);
    MgRecordPut(&buf[0], MG_RECORD_MAGIC);
    MgRecordPut(&buf[4], MG_RECORD_VERSION);
    for (i = 0; i < MG_RECORD_ALL; i++) {
        MgRecordPut(&buf[MG_RECORD_HEAD + i * 4], mgRecordAll[i]);
    }
    MgRecordPut(&buf[8], MgRecordSum(buf));
    mgRecordChangedF = FALSE;
}

void MgRecordSaveRead(const u8 *buf)
{
    s32 i;

    MgRecordReset();
    if (MgRecordTake(&buf[0]) != MG_RECORD_MAGIC || MgRecordTake(&buf[4]) != MG_RECORD_VERSION
        || MgRecordTake(&buf[8]) != MgRecordSum(buf)) {
        return;
    }
    for (i = 0; i < MG_RECORD_ALL; i++) {
        mgRecordAll[i] = MgRecordTake(&buf[MG_RECORD_HEAD + i * 4]);
    }
}

/* MP10 minigame number (10NN) whose REL is overlay ovl, or -1 */
#include "mp10/mp10mg_list.h"
s32 Mp10MgOvlNo(s32 ovl)
{
    static const s16 tbl[][2] = {
#define MP10MG(no, pic, name) { DLL_m##no##dll, no },
        MP10MG_LIST
#undef MP10MG
    };
    s32 i;

    for (i = 0; i < (s32)(sizeof(tbl) / sizeof(tbl[0])); i++) {
        if (tbl[i][0] == ovl) {
            return tbl[i][1];
        }
    }
    return -1;
}
