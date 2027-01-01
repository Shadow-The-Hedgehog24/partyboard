/* MP7 port: Mario Party 7's microphone library (HuMC*) for the MP7 mic minigames, played with the
 * controller instead of the microphone (Kyle, 2026-12-01).
 *
 * MP7's own mic library has a no-microphone mode (GwCommon mic setting 2): every mic game then
 * shows the words it listens for in a small window, and the answer comes from a controller. This
 * library is always in that mode, with one change: each word has its own button (or Control Stick
 * direction), so a word is "said" the moment its button is pressed, with no menu in between.
 *
 * Source: src/REL/mp7/mic/mp7mic.c, built into a game's REL by a one-line m7NN_mic.c in its folder
 * (each REL gets its own copy). Also has MP7's window calls these games use (HuWinEx*, MP7 texts). */
#ifndef MP7MIC_H
#define MP7MIC_H

#include "dolphin/types.h"

/* MP7 HUMC_RESPONSE (0x60 bytes): what a context callback gets */
typedef struct {
    s16 result;   /* 0 = a word was recognised */
    u16 conf;     /* confidence, games want >= 1000..3000 */
    s16 nbrWords; /* 1 */
    s16 pad6;
    s16 *itemP;   /* *itemP = word number in the game's list (0 = first) */
    s32 val;      /* word number + 1 */
    u8 words[0x50];
} MP7MCRESP;

typedef void (*MP7MCCALLBACK)(MP7MCRESP *resp);

/* MP7 main.dol mic API, as the recompiled games call it */
s32 HuMCInit(s16 lang);
void HuMCClose(void);
s16 HuMCContextCreate(char *path);
void HuMCContextKill(s16 ctxId);
void HuMCConfThresholdSet(s32 threshold);
s32 HuMCContextCallbackSet(s16 ctxId, MP7MCCALLBACK cb);
s32 HuMCResponseGet(void);
s32 HuMCButtonGet(void);
s32 HuMCProbe(s32 chan);
s32 HuMCMicGet(void);
s32 HuMCMicSaveGet(void);
void HuMCSelWinCreate(float posX, float posY);
void HuMCSelWinKill(void);
s16 HuMCSelWinItemSet(u32 mesBase, s16 numItem, s16 padNo);
void HuMCListenerCreate(s16 ctxId, MP7MCCALLBACK cb, u8 pad);
void HuMCListenerKill(void);
void HuMCSessionSet(s16 sessionId);
void HuMCSessionClose(void);
s32 HuMCThreadPriSet(s32 pri);

/* MP7 window calls MP4 lacks (MP4 equivalents underneath) */
s16 HuWinExCreateFrame(float x, float y, s16 w, s16 h, s16 portrait, s16 frame);
void HuWinExOpen(s16 win);
void HuWinExClose(s16 win);
void HuWinExKill(s16 win);
void HuWinActivePadSet(s16 win, s16 pad);
u32 HuWinMesMaxNumGet(u32 mess);

/* MP4 window calls that get MP7 message numbers from these games (renamed in the recompiled code) */
void Mp7MicWinInit(s32 messDataNo);
s16 Mp7MicWinExCreate(float x, float y, s16 w, s16 h, s16 portrait);
void Mp7MicWinMesSet(s16 win, u32 mess);
void Mp7MicWinInsertMesSet(s16 win, u32 mess, s16 index);
void Mp7MicWinMesMaxSizeGet(s16 num, float *size, u32 m0, u32 m1, u32 m2, u32 m3, u32 m4, u32 m5);

#endif
