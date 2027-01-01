/* MP5 boards thread 12-21, Rainbow Dream: MP5 engine calls the shared layer does not have yet
   (move them into mp5engine.c / mp5eng_core.c when the shared layer takes them). */
#include "mp5board/mb5.h"
#include "mp5board/gamemes.h"
#include "game/minigame_seq.h"

/* MP5 gamemes.c GameMesCreate / GameMesDispSet: the minigame timer and its updates. MP5's GameMes system is MP4's
   MGSeq one (MP4 type 1 = timer, param 1 = new value, param 2 = end), so these are MP4's. Only the timer form
   (type, value, x, y) is used by the boards. */
s16 GameMesCreate(s16 type, int value, int posX, int posY)
{
    return MGSeqCreate(type, value, posX, posY);
}

void GameMesDispSet(s16 id, s16 mode, s16 value)
{
    if (id < 0) {
        return;
    }
    MGSeqParamSet(id, mode, value);
}

/* MP5 port: MP5 guide.c MBGuideMdlPosSetV (vector form of MBGuideMdlPosSet) */
void MBGuideMdlPosSetV(MBMODELID modelId, const HuVecF *pos)
{
    MBGuideMdlPosSet(modelId, pos->x, pos->y, pos->z);
}
