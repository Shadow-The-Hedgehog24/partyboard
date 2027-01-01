#include "game/board/audio.h"
#include "game/board/mpsboard.h" /* Mario Party Superstars boards */
#include "game/audio.h"
#include "game/gamework_data.h"
#include "game/msm.h"
#include "game/board/main.h"
#include "game/object.h"
#include "game/process.h"

static s16 boardSeq[2][2];

/* v17z104: Mario Party 7's music. The ported boards play Mario Party 7's own board music, which is
   streamed (Mario Party 7 streams all its music). Its tracks are appended to sound/mpgcstr.pdt by
   make_pdt.py; a music number from BOARD_MUS_STREAM up means stream (number - BOARD_MUS_STREAM).
   boardSeqStream[n] says channel n's handle is a stream channel, not a sequence. If the stream file
   does not have the track (the disc's own mpgcstr.pdt), the board's usual music plays instead. */
#define BOARD_MUS_STREAM 0x1000
#define BOARD_STREAM_GCANAL 23  /* Mario Party 7 stream 11, Grand Canal */
#define BOARD_STREAM_INFERNO 24 /* Mario Party 7 stream 16, Bowser's Enchanted Inferno */
#define BOARD_STREAM_PAGODA 26 /* v17z110: Mario Party 7 stream 12, Pagoda Peak (mpgcstr-mp7-test2.pdt) */
/* v17z128: the rebuild line adds MP7 streams 12 13 14 15 in that order: 27 Pyramid Park, 28 Neon Heights, 29 Windmillville */
#define BOARD_STREAM_NEON 28 /* Mario Party 7 stream 14, Neon Heights */
#define BOARD_STREAM_PYRAMID 27 /* Mario Party 7 stream 13, Pyramid Park */
#define BOARD_STREAM_WINDMILL 29 /* v17z130: Mario Party 7 stream 15, Windmillville */
static s8 boardSeqStream[2];
/* MP4's stream file (sound/mpgcstr.pdt) has only TWO stream channels, and a stereo stream takes both. On boards whose
   own song is a stream (MP3 boards) the paused board song held them, so an event's own stream (MP3 Bowser event,
   Chance Time) could never start and its MP4 fallback played. BoardMusStartFallback now stops the board stream for
   the event (MP3 also starts its board song over after an event) and BoardAudSeqPause(0, 0, ..) starts it again. */
static s16 boardMusStolen = -1;

static void BoardMusStreamChanWait(void)
{
    s32 t, i;

    for (t = 0; t < 120; t++) { /* the stream code frees a stopped channel a few frames later */
        for (i = 0; i < 2; i++) {
            if (msmStreamGetStatus(i) != MSM_STREAM_DONE) {
                break;
            }
        }
        if (i == 2) {
            return;
        }
        HuPrcVSleep();
    }
    OSReport("board music: stream channels still busy\n");
}
static s16 boardMusFallback = -1; /* BoardMusStartFallback: the music if the stream is not on the disc */

static s32 BoardMusStreamStatus(s32 handle) {
    switch (msmStreamGetStatus(handle)) {
        case MSM_STREAM_PLAY:
        case MSM_STREAM_PAUSEOUT:
            return MSM_MUS_PLAY;
        case MSM_STREAM_PAUSEIN:
            return MSM_MUS_PAUSE;
        case MSM_STREAM_STOP:
            return MSM_MUS_STOP;
        default:
            return MSM_MUS_DONE;
    }
}

/* Mario Party Superstars boards: a song of their own (streams 0x940-0x97F, sound/mk_mpssnd.py), seq = MP4's if the disc has no such stream */
void BoardMusMpsStart(s32 boardNo, s32 stream, s32 seq, s8 vol, u16 speed)
{
    if (boardSeq[boardNo][1] == BOARD_MUS_STREAM + stream) {
        return; /* it is playing */
    }
    if (boardSeq[boardNo][0] != -1) {
        BoardAudSeqFadeOutFast(boardNo);
    }
    if (boardNo == 0 || !boardSeqStream[0]) {
        BoardMusStreamChanWait(); /* one that fades out still holds both channels */
    }
    BoardMusStartFallback(boardNo, stream, seq, vol, speed);
}

static s32 boardFX = -1;

static s16 boardMusTbl[] = {
    0x000D, 0x0011, 0x0015,
    0x001C, 0x0021, 0x0025,
    0x0028, 0x0029, 0x002A
};

/* Super Mario Party boards 12-23 (game/board/mp6hook.h): their own song in place of a sequence or a jingle of MP4's */
s32 (*boardMusSwapHook)(BOOL stream, s32 no) = NULL;

static void BoardMusSmpStart(s32 boardNo, s32 stream, s32 seq, s8 vol, u16 speed)
{
    if (boardSeq[boardNo][1] == BOARD_MUS_STREAM + stream) {
        return; /* it is playing */
    }
    if (boardSeq[boardNo][0] != -1) {
        BoardAudSeqFadeOutFast(boardNo);
    }
    if (boardNo == 0 || !boardSeqStream[0]) {
        BoardMusStreamChanWait(); /* one that fades out still holds both channels */
    }
    BoardMusStartFallback(boardNo, stream, seq, vol, speed);
}

void BoardMusStartBoard(void) {
    s16 musIdx = boardMusTbl[GWBoardGet()];

    boardMusStolen = -1;

    if (mpsMusHook != NULL) { /* Mario Party Superstars boards */
        BoardMusMpsStart(0, mpsMusHook(MPS_SND_BOARD, 0), musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    }
    if (GWBoardCustomGet() == GW_BOARD_CUSTOM_GCANAL) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_GCANAL;
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_INFERNO) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_INFERNO;
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PAGODA) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_PAGODA;
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_NEON) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_NEON;
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_PYRAMID) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_PYRAMID;
    } else if (GWBoardCustomGet() == GW_BOARD_CUSTOM_WINDMILL) {
        musIdx = BOARD_MUS_STREAM + BOARD_STREAM_WINDMILL;
    } else if (GWBoardCustomIsMP3()) {
        /* Mario Party 3 board songs 0x18-0x1D in board order (Chilly Waters 0x18 .. Waluigi's Island 0x1D,
           HuAudSeqPlay in each board overlay), streams 0x100 + song (mk_mp3mus.py) */
        /* Toad's Midway Madness' own song if this disc's stream file lacks the board's song */
        /* the tutorial board (index 6): song 0x0B, started by MP3's opboardtutorial overlay (0x54) and kept by the
           board overlay w10 (mp3mus 0x10B since tutorial-mp3mus-test7.bin) */
        BoardMusStartFallback(0, 0x100 + ((GWBoardCustomMp3Index() < 6) ? 0x18 + GWBoardCustomMp3Index() : 0x0B), musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    } else if (GWBoardCustomIsMP5()) {
        /* MP5 boards thread 12-21: Mario Party 5 board themes MSM_STREAM_W01-W07 (5-11, MP5 board order), streams
           0x400 + MP5 stream number (mp5-boards/tools/mk_mp5mus.py); MP4's own board song if the disc lacks it */
        BoardMusStartFallback(0, 0x400 + 5 + GWBoardCustomMp5Index(), musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    } else if (GWBoardCustomIsSMP()) {
        /* Super Mario Party board songs, streams 0x900 + 4 * board, + 1 in the last three turns
           (smp-boards/tools/mk_smpsnd.py); MP4's own board song if the disc lacks them */
        BoardMusSmpStart(0, 0x900 + 4 * GWBoardCustomSmpIndex() + ((GWSystem.max_turn - GWSystem.turn < 3) ? 1 : 0), musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    } else if (GWBoardCustomIsMP1()) {
        /* Mario Party 1 board songs 8-0xF in board order (DK's Jungle Adventure 8 .. Eternal Star 0xF),
           streams 0x300 + song (mp1-port/tools/mk_mp1mus.py); MP4's own board song if the disc lacks it */
        BoardMusStartFallback(0, 0x300 + 8 + (GWBoardCustomGet() - GW_BOARD_CUSTOM_MP1_FIRST), musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    } else if (GWBoardCustomIsMP2()) {
        /* Mario Party 2 board songs (PlayMusic in each board overlay's init): Western 8, Pirate 9, Horror 0xB,
           Space 0xA, Mystery 0xC, Bowser Land 0xD; streams 0x200 + song (mp2-port/boards/tools/mk_mp2mus.py) */
        static const u8 mp2BoardSong[6] = { 0x08, 0x09, 0x0B, 0x0A, 0x0C, 0x0D };

        BoardMusStartFallback(0, 0x200 + mp2BoardSong[GWBoardCustomGet() - GW_BOARD_CUSTOM_MP2_FIRST], musIdx, 0x7F, 0);
        BoardAudFXPlay();
        return;
    }

    BoardMusStart(0, musIdx, 0x7F, 0);
    BoardAudFXPlay();
}

void BoardMusStart(s32 boardNo, s32 musId, s8 vol, u16 speed) {
    s16 *board = boardSeq[boardNo];
    MSM_MUSPARAM param;

    if (mpsMusHook != NULL && musId < BOARD_MUS_STREAM && boardMusFallback < 0 && mpsMusHook(MPS_SND_SEQ, musId) > 0) {
        BoardMusMpsStart(boardNo, mpsMusHook(MPS_SND_SEQ, musId), musId, vol, speed); /* Mario Party Superstars boards */
        return;
    }
    if (musId == board[1]) {
        return;
    }
    if (boardMusSwapHook != NULL && musId < BOARD_MUS_STREAM && boardMusSwapHook(FALSE, musId) > 0) {
        BoardMusSmpStart(boardNo, boardMusSwapHook(FALSE, musId), musId, vol, speed);
        return;
    }
    if (board[0] != -1) {
        BoardAudSeqFadeOutFast(boardNo);
    }
    if (musId >= BOARD_MUS_STREAM) {
        MSM_STREAMPARAM sparam;
        s32 handle = -1;

        sparam.flag = MSM_STREAMPARAM_VOL;
        if (speed != 0) {
            sparam.flag |= MSM_STREAMPARAM_FADESPEED;
        }
        sparam.vol = (vol < 0) ? 0x7F : vol;
        sparam.fadeSpeed = speed;
        if (!musicOffF && !omSysExitReq) {
            handle = msmStreamPlay(musId - BOARD_MUS_STREAM, &sparam);
            if (handle < 0 && (msmStreamGetStatus(0) != MSM_STREAM_DONE || msmStreamGetStatus(1) != MSM_STREAM_DONE)) {
                /* Wait for a fading-out event stream (e.g. Turn 1 star show) to free the 2 stereo stream channels */
                if (boardNo == 0 && boardSeqStream[1] && boardSeq[1][0] != -1) {
                    HuAudSStreamFadeOut(boardSeq[1][0], 100);
                    boardSeq[1][0] = boardSeq[1][1] = -1;
                    boardSeqStream[1] = 0;
                }
                BoardMusStreamChanWait();
                handle = msmStreamPlay(musId - BOARD_MUS_STREAM, &sparam);
            }
        }
        if (handle >= 0) {
            board[0] = handle;
            board[1] = musId;
            boardSeqStream[boardNo] = 1;
            return;
        }
        musId = (boardMusFallback >= 0) ? boardMusFallback : boardMusTbl[GWBoardGet()]; /* no such track on the disc:
                                                                         the board's own music */
        if (musId == board[1]) {
            return;
        }
    }
    boardSeqStream[boardNo] = 0;
    param.flag = MSM_MUSPARAM_CHAN;
    if (speed != 0) {
        param.flag |= MSM_MUSPARAM_FADESPEED;
    }
    if (vol < 0) {
        param.flag |= MSM_MUSPARAM_VOL;
        vol = 0x7F;
    }
    param.fadeSpeed = speed;
    param.vol = vol;
    param.chan = boardNo;
    board[0] = msmMusPlay(musId, &param);
    board[1] = musId;
}

/* a stream with the sequence to play instead when this disc's mpgcstr.pdt does not have it (MP3 board events) */
void BoardMusStartFallback(s32 boardNo, s32 stream, s32 seq, s8 vol, u16 speed) {
    s16 *board0 = boardSeq[0];

    if (boardNo != 0 && boardSeqStream[0] && board0[0] != -1 && !musicOffF && !omSysExitReq) {
        boardMusStolen = board0[1];
        msmStreamStop(board0[0], 0);
        board0[0] = board0[1] = -1;
        boardSeqStream[0] = 0;
        BoardMusStreamChanWait();
        OSReport("board music: board stream 0x%X stopped for event stream 0x%X\n", boardMusStolen - BOARD_MUS_STREAM, stream);
    }
    boardMusFallback = seq;
    BoardMusStart(boardNo, BOARD_MUS_STREAM + stream, vol, speed);
    boardMusFallback = -1;
}

void BoardAudSeqFadeOutFast(s32 boardNo) {
    BoardAudSeqFadeOut(boardNo, 0x64);
}

void BoardAudSeqFadeOut(s32 boardNo, u16 speed) {
    s16 *board = boardSeq[boardNo];

    if (board[0] == -1) {
        return;
    }
    if (boardSeqStream[boardNo]) {
        HuAudSStreamFadeOut(board[0], speed);
        boardSeqStream[boardNo] = 0;
    } else {
        HuAudSeqFadeOut(board[0], speed);
    }
    board[1] = board[0] = -1;
}

void BoardMusLoudSet(s32 boardNo, s32 isQuieter) {
    if (isQuieter != 0) {
        BoardMusVolPanSet(boardNo, 0x60, 0x1F4);
    } else {
        BoardMusVolPanSet(boardNo, 0x7F, 0x1F4);
    }
}

void BoardMusVolPanSet(s32 boardNo, s8 vol, u16 fadeSpeed) {
    s16 *board = boardSeq[boardNo];
    MSM_MUSPARAM param;

    if (board[0] == -1) {
        return;
    }
    param.flag = MSM_MUSPARAM_CHAN;
    param.flag |= MSM_MUSPARAM_VOL;
    if (vol < 0) {
        vol = 0x7F;
    }
    param.fadeSpeed = fadeSpeed;
    param.vol = vol;
    if (boardSeqStream[boardNo]) {
        msmStreamSetVolume(board[0], vol);
        return;
    }
    msmMusSetParam(board[0], &param);
}

void BoardAudSeqPause(s32 boardNo, s32 pause, u16 speed) {
    s16 *board = boardSeq[boardNo];

    if (boardNo == 0 && pause == 0 && boardMusStolen >= 0) { /* the event took the board stream's channels */
        s16 musId = boardMusStolen;

        boardMusStolen = -1;
        if (boardSeq[1][0] != -1 && boardSeqStream[1]) {
            HuAudSStreamFadeOut(boardSeq[1][0], 100);
            boardSeq[1][0] = boardSeq[1][1] = -1;
            boardSeqStream[1] = 0;
        }
        BoardMusStreamChanWait();
        BoardMusStart(0, musId, 0x7F, speed);
        return;
    }

    if (board[0] == -1) {
        return;
    }
    if (pause != 0) {
        if (BoardMusStatusGet(boardNo) == 3) {
            return;
        }
    } else if (BoardMusStatusGet(boardNo) != 3) {
        return;
    }
    if (boardSeqStream[boardNo]) {
        if (!musicOffF && !omSysExitReq) {
            msmStreamPause(board[0], pause, speed);
        }
        return;
    }
    HuAudSeqPause(board[0], pause, speed);
}

s32 BoardMusStatusGet(s32 boardNo) {
    s16 *board = boardSeq[boardNo];

    if (board[0] == -1) {
        return 0;
    }
    if (boardSeqStream[boardNo]) {
        return BoardMusStreamStatus(board[0]);
    }
    return msmMusGetStatus(board[0]);
}

void BoardAudSeqClear(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        boardSeq[i][0] = boardSeq[i][1] = -1;
        boardSeqStream[i] = 0;
    }
    boardMusStolen = -1;
    boardFX = -1;
}

void BoardAudSeqFadeOutAll(void) {
    s16 *temp_r31;
    s32 i;

    for (i = 0; i < 2; i++) {
        temp_r31 = boardSeq[i];
        if (temp_r31[0] != -1) {
            if (boardSeqStream[i]) {
                HuAudSStreamFadeOut(temp_r31[0], 0x64);
                boardSeqStream[i] = 0;
            } else {
                HuAudSeqFadeOut(temp_r31[0], 0x64);
            }
            temp_r31[1] = temp_r31[0] = -1;
        }
    }
    boardMusStolen = -1;
    BoardAudFXStop();
}

void BoardAudFXPlay(void) {
    s32 seId;

    switch (GWBoardGet()) {
        case BOARD_ID_MAIN5:
            seId = 0x48D;
            break;
        case BOARD_ID_MAIN6:
            seId = 0x4A2;
            break;
        default:
            return;
    }
    if (boardFX == -1) {
        boardFX = HuAudFXPlay(seId);
    }
}

void BoardAudFXStop(void) {
    if (boardFX != -1) {
        HuAudFXStop(boardFX);
        boardFX = -1;
    }
}
