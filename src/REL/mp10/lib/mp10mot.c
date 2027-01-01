/* Loader of the Mario Party 10 moves, see include/mp10/mp10mot.h. Needs no line in any shared file: like
 * CharGuestMgMotionRead (chrman.c) it lends the unused E3SETUP directory to the archive for the one read. */
#include "mp10/mp10mot.h"
#include "dolphin/dvd.h"
#include "game/chrman.h"
#include "game/data.h"
#include "game/memory.h"
#include "mp10mot_tbl.h"

static char *mp10MotFile[MP10WHO_NUM] = {
    "data/mp10mot_mario.bin", "data/mp10mot_luigi.bin", "data/mp10mot_peach.bin", "data/mp10mot_yoshi.bin",
    "data/mp10mot_wario.bin", "data/mp10mot_donkey.bin", "data/mp10mot_daisy.bin", "data/mp10mot_waluigi.bin",
    "data/mp10mot_toad.bin", "data/mp10mot_toadette.bin", "data/mp10mot_bkoopa.bin", "data/mp10mot_bowser.bin"
};

static BOOL MotBit(const u32 tbl[MP10WHO_NUM][MP10MOT_WORDS], s16 who, s16 move)
{
    if (who < 0 || who >= MP10WHO_NUM || move < 0 || move >= MP10MOT_WORDS * 32) {
        return FALSE;
    }
    return (tbl[who][move >> 5] >> (move & 31)) & 1;
}

s16 Mp10MotWho(s16 charNo)
{
    s16 guest;

    if (charNo < 0 || charNo >= CHARNO_MAX) {
        return -1;
    }
    guest = CharGuestGet(charNo);
    switch (guest) {
        case CHAR_GUEST_NONE:
            return charNo; /* same order, 0 Mario to 7 Waluigi */
        case CHAR_GUEST_TOAD:
            return MP10WHO_TOAD;
        case CHAR_GUEST_TOADETTE:
            return MP10WHO_TOADETTE;
        case CHAR_GUEST_BOWSER:
            return CharGuestIsLancelot(charNo) ? -1 : MP10WHO_BOWSER; /* Shadow is a Lancelot too */
        default:
            return -1;
    }
}

BOOL Mp10MotHave(s16 who, s16 move)
{
    return MotBit(mp10MotHave, who, move) && DVDConvertPathToEntrynum(mp10MotFile[who]) != -1;
}

BOOL Mp10MotLoops(s16 who, s16 move)
{
    return MotBit(mp10MotLoop, who, move);
}

HU3DMOTID Mp10MotCreate(HU3DMODELID model, s16 who, s16 move)
{
    void *data = NULL;

    if (model == HU3D_MODELID_NONE || !Mp10MotHave(who, move)) {
        return HU3D_MOTID_NONE;
    }
    if (!HuDataDirAliasCheck(DATADIR_E3SETUP) && HuDataDirAliasSet(DATADIR_E3SETUP, mp10MotFile[who])) {
        data = HuDataReadNumHeapShortForce(DATADIR_E3SETUP | move, HU_MEMNUM_OVL, HEAP_MODEL);
        HuDataDirAliasSet(DATADIR_E3SETUP, NULL);
    }
    if (data == NULL) {
        OSReport("mp10mot: could not read move %d of %s\n", move, mp10MotFile[who]);
        return HU3D_MOTID_NONE;
    }
    return Hu3DJointMotion(model, data);
}

HU3DMOTID Mp10CharMotionCreate(s16 charNo, HU3DMODELID model, s16 move, s16 mp4No)
{
    s16 who = Mp10MotWho(charNo);
    HU3DMOTID mot = HU3D_MOTID_NONE;

    if (who >= 0 && who != MP10WHO_BOWSER) { /* his list has other numbers */
        mot = Mp10MotCreate(model, who, move);
    }
    if (mot == HU3D_MOTID_NONE) {
        mot = CharMotionCreate(charNo, DATA_MAKE_NUM(DATADIR_MARIOMOT, mp4No));
    }
    return mot;
}
