/* Mario Party 6's microphone library as the MP6 microphone games (m665 m666 m667 m669 m670) call it, played with the
 * controller: each word has its own button or Control Stick direction (lib/mp6mic.c). */
#ifndef MP6MIC_H
#define MP6MIC_H

#include "dolphin/types.h"

/* MP6 HUMC_RESPONSE (0x60 bytes): what a listener gets */
typedef struct {
    s16 result;   /* 0 = a word was recognised */
    u16 conf;     /* confidence, games want >= 1000..3000 */
    s16 nbrWords; /* 1 */
    s16 pad6;
    s16 *itemP;   /* *itemP = word number in the game's list (0 = first) */
    s32 val;      /* word number + 1 */
    u8 words[0x50];
} MP6MCRESP;

typedef void (*MP6MCCALLBACK)(MP6MCRESP *resp);

s32 HuMCInit(s16 lang);
void HuMCClose(void);
s16 HuMCContextCreate(char *path);
void HuMCThresholdSet(s32 threshold);
s32 HuMCResponseResultGet(void);
s32 HuMCProbe(s32 chan);
void HuMCSelWinCreate(float posX, float posY);
void HuMCSelWinKill(void);
s16 HuMCSelWinItemSet(u32 mesBase, s16 numItem, s16 padNo);
void HuMCListenerCreate(s16 ctxId, MP6MCCALLBACK cb, u8 pad);
void HuMCListenerKill(void);

#endif
