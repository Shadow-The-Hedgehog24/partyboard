#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Fruit Talktail (m670), one of the microphone games.
 *
 * Bowser stands on the tower and calls the fruit with the controller: A Strawberry, B Apple, X Melon, Y Orange,
 * L Grape, R Banana. The window in the corner tells everybody which button is which fruit.
 *  - Every other fruit sinks, just like in Mario Party 6, and the game gets faster in the same way.
 *  - He has about two seconds. After that the game picks one, so nobody can stop the round.
 *  - All four heroes stand on the fruit (Mario Party 6 has three). He wins when all four have fallen within 60 seconds.
 *
 * Read from the recompiled code (m670_recomp.c, .bss = s6): +0x2C the fruit bowl's model (point P00 = the tower's top),
 *  +0x150 the 24 fruits' places, 12 bytes each, +0x2AA the four characters, +0x2BC the four MGPLAYERs, +0x2DC the fruit
 *  that was called, +0x2E4 / +0x2E6 / +0x2E8 the caller's number, pad and character, +0x2F0 what each player does,
 *  +0x314 one bit for each hero who still stands. All lists have four places, so Bowser is number 4 and everything
 *  the game wants to know or to do about number 4 comes here instead. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"
#include "game/window.h"

/* tuning (Kyle can change these after playtesting) */
#define M670_SCALE 0.8f
#define M670_AUTO_TIME 120 /* frames until the game picks for him */
#define M670_CALL_TIME 26  /* frames from his button to the sinking */
#define M670_AI_MIN 30
#define M670_AI_MAX 80

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

static u32 m670S6;
static s32 m670State; /* 1 he may call, 2 he calls, 3 the fruit sinks, 4 he lost */
static s32 m670Time;
static s32 m670Ai;
static s32 m670Last;
static s32 m670End;
static s16 m670Win = -1;
static HuVecF m670Sum;
static HuVecF m670Spot[3];

static const u16 m670Btn[6] = { PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_L, PAD_TRIGGER_R };

/* the same button pictures as in lib/mp6mic.c */
static char m670Text[] = "\x0E\x03" "\x10" "Strawberry" "\x0A" "\x0E\x04" "\x10" "Apple" "\x0A" "\x0E\x05" "\x10" "Melon" "\x0A"
    "\x0E\x06" "\x10" "Orange" "\x0A" "\x0E\x09" "\x10" "Grape" "\x0A" "\x0E\x07" "\x10" "Banana";

s32 m670_BowserOn(void)
{
    return bpOn(670);
}

static void m670WinMake(void)
{
    f32 size[2];

    HuWinMesMaxSizeGet(1, size, PPC_INTERN_MES_PTR(m670Text));
    m670Win = HuWinCreate(16.0f, 40.0f, size[0], size[1], 0);
    if (m670Win >= 0) {
        HuWinScaleSet(m670Win, 0.8f, 0.8f);
        HuWinMesSpeedSet(m670Win, 0);
        HuWinMesSet(m670Win, PPC_INTERN_MES_PTR(m670Text));
    }
}

/* before the players are made: all four are on the heroes' side (the board gives each hero his own side) */
void m670_BowserSides(void)
{
    s32 i;

    if (!bpOn(670)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        GwPlayerConf[i * 5 + 3] = 1;
    }
}

/* the players are there */
void m670_BowserMake(u32 s6)
{
    if (!bpOn(670)) {
        return;
    }
    m670S6 = s6;
    S16AT(s6, 0x2E4) = 4;
    S16AT(s6, 0x2E6) = -1;
    S16AT(s6, 0x2E8) = -1;
    pbCreate(M670_SCALE, 0, 1);
    if (pb.mdl >= 0) {
        Hu3DModelLayerSet(pb.mdl, 2);
        Hu3DModelShadowSet(pb.mdl);
    }
}

/* a hero's fruit: the first three have Mario Party 6's own places, the fourth gets the free fruit nearest to them */
void m670_BowserSpot(u32 s6, s32 no, u32 pos)
{
        f32 x, z, d, close, best = 1000000.0f;
    s32 i, k;

    if (no < 3) {
        m670Spot[no] = VECAT(pos, 0);
        m670Sum.x += F32AT(pos, 0) / 3.0f;
        m670Sum.z += F32AT(pos, 8) / 3.0f;
        return;
    }
    VECAT(pos, 0) = m670Spot[1];
    for (i = 0; i < 24; i++) {
        x = F32AT(s6, 0x150 + i * 12);
        z = F32AT(s6, 0x158 + i * 12);
        close = 100000.0f;
        for (k = 0; k < 3; k++) {
            d = bpDist(x - m670Spot[k].x, z - m670Spot[k].z);
            if (d < close) {
                close = d;
            }
        }
        d = bpDist(x - m670Sum.x, z - m670Sum.z);
        if (close > 150.0f && d < best) {
            best = d;
            F32AT(pos, 0) = x;
            F32AT(pos, 8) = z;
        }
    }
}

/* the winners' picture: the fourth in front of the other three */
void m670_BowserPose(s32 no, u32 pos)
{
    
    if (!bpOn(670)) {
        return;
    }
    if (no < 3) {
        m670Spot[no] = VECAT(pos, 0);
        return;
    }
    F32AT(pos, 0) = (m670Spot[0].x + m670Spot[1].x + m670Spot[2].x) / 3.0f;
    F32AT(pos, 4) = m670Spot[0].y;
    F32AT(pos, 8) = (m670Spot[0].z + m670Spot[1].z + m670Spot[2].z) / 3.0f + 130.0f;
}

/* the game tells player no what to do. 1 = that was Bowser */
s32 m670_BowserDo(s32 no, s32 what)
{
    if (no != 4 || !bpOn(670)) {
        return 0;
    }
    m670State = what;
    if (what == 1) {
        m670Time = M670_AUTO_TIME;
        m670Ai = M670_AI_MIN + frandmod(M670_AI_MAX - M670_AI_MIN);
    }
    return 1;
}

/* what the caller does, for the computer's heroes */
s32 m670_BowserState(s32 what)
{
    return bpOn(670) ? m670State : what;
}

/* every frame. 1 = now the fruit sinks */
s32 m670_BowserFrame(void)
{
    s32 i, pick = -1, sink = 0, mode = MgSeqModeGet();

    if (!bpOn(670)) {
        return 0;
    }
    bpPad();
    if (mode == BP_SEQ_START && m670Win < 0) {
        m670WinMake();
    }
    if (mode == BP_SEQ_MAIN && m670State == 1) {
        if (bp.com) {
            if (--m670Ai <= 0) {
                pick = frandmod(6);
            }
        }
        else {
            for (i = 0; i < 6; i++) {
                if (bp.down & m670Btn[i]) {
                    pick = i;
                    break;
                }
            }
        }
        if (--m670Time <= 0 && pick < 0) {
            pick = frandmod(6);
        }
        if (pick >= 0) {
            S32AT(m670S6, 0x2DC) = pick;
            m670Last = pick + 1;
            m670State = 2;
            m670Time = M670_CALL_TIME;
            pbAct(BPM_PUNCH, 40, 10.0f, 1.2f);
            HuAudFXPlay(BOWSER_SE_GRUNT);
        }
    }
    else if (m670State == 2 && --m670Time <= 0) {
        m670State = 3;
        sink = mode == BP_SEQ_MAIN;
    }
    if (mode >= BP_SEQ_FINISH && !m670End) {
        m670End = 1;
        if (m670Win >= 0) {
            HuWinKill(m670Win);
        }
        pbAct(S32AT(m670S6, 0x314) == 0 ? BPM_LAUGH : BPM_HIT, 100, 0.0f, 1.0f);
    }
    if (m670State == 4) {
        Hu3DData[S16AT(m670S6, 0x2C)].pos.y -= 4.0f; /* the tower sinks with him, as in Mario Party 6 */
    }
    Hu3DModelObjPosGet(S16AT(m670S6, 0x2C), (char *)"P00", &pb.pos);
    pb.rot = 0.0f;
    pbPut();
    if (mode >= BP_SEQ_MAIN) {
        for (i = 0; i < 4; i++) {
            if (!(S32AT(m670S6, 0x314) & (1 << i))) {
                BowserModeHeroOut(i);
            }
        }
    }
    BowserModeLiveInfo(0, mode < BP_SEQ_MAIN ? 15 : S32AT(m670S6, 0x314) & 15);
    BowserModeLiveInfo(1, m670State == 1);
    BowserModeLiveInfo(2, m670State == 1 ? m670Time * 255 / M670_AUTO_TIME : 0);
    BowserModeLiveInfo(3, m670Last);
    return sink;
}

#ifdef __cplusplus
}
#endif
