#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Tube It or Lose It (m568).
 *
 * Bowser drives the spiked machine, all four heroes float down the river in tubes:
 *  - The left stick steers, A = faster, B = slower: the lone player's own controls and speed.
 *  - The river, the spikes and the 30 seconds are Mario Party 5's. He wins when all four tubes have popped before
 *    the river ends; one tube at the end is enough for the heroes.
 *
 * Read from the recompiled code (m568_recomp.c): the game makes a player (88 bytes: +8 the controller, +24 port,
 *  +28 character, +40 1 = the lone player, +44 place, +80 model handle, +84 the tube) for each port. In Bowser Mode
 *  every port is on the team's side, so we have it make a fifth one for the machine. A tube: +12 its number for the
 *  sounds, +116 place, +184 1 = popped. A controller: +4 slower, +5 faster, +8 steering (-1..1). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

extern s16 GwPlayerConf[]; /* 5 numbers each: character, pad, level, side, computer */

/* tuning (Kyle can change these after playtesting) */
#define M568_SCALE 0.7f
#define M568_UP 0.0f         /* his feet above the middle of the machine */
#define M568_START -4000.0f  /* the river, for the progress in the app */
#define M568_END -39000.0f

#define M568_BOWSER 4        /* the fifth player */

static const f32 m568Places[4] = { -450.0f, -150.0f, 150.0f, 450.0f };

static u32 m568Pl[5];
static u8 m568Keep[10];      /* port 1's settings while the machine is made */
static s32 m568Out;
static s32 m568Wins;

s32 m568_BowserOn(void)
{
    return bpOn(568);
}

/* before the game makes player no: the port it should read */
u32 m568_BowserPre(u32 no)
{
    s16 *conf = GwPlayerConf;

    if (!bpOn(568)) {
        return no;
    }
    if (no != M568_BOWSER) {
        conf[no * 5 + 3] = 1; /* everybody is on the team's side */
        return no;
    }
    memcpy(m568Keep, conf, sizeof(m568Keep));
    conf[0] = -1; /* no character: we give it Bowser */
    conf[2] = 2;
    conf[3] = 0;  /* the lone player */
    conf[4] = 1;  /* always the computer's controller, m568_BowserDrive writes over it */
    return 0;
}

/* and after it */
void m568_BowserPost(u32 no, u32 pl)
{
    if (!bpOn(568) || no > M568_BOWSER) {
        return;
    }
    m568Pl[no] = pl;
    if (no == M568_BOWSER) {
        memcpy(GwPlayerConf, m568Keep, sizeof(m568Keep));
        S32AT(pl, 24) = M568_BOWSER;
    }
}

/* the machine's driver */
u32 m568_BowserModel(void)
{
    pbCreate(1.0f, 0, 1);
    return (u32)(pb.mdl >= 0 ? pb.mdl : pbEmpty());
}

/* the heroes start side by side */
u32 m568_BowserPlaces(u32 tbl)
{
    { static u32 s_; return bpOn(568) ? PpcSyncF32Array(&s_, (const float *)m568Places, sizeof(m568Places) / sizeof(float)) : tbl; }
}

/* the sound tables have room for three tubes */
u32 m568_BowserVoice(u32 no)
{
    return bpOn(568) && no > 3 ? 3 : no;
}

static u32 m568Tube(s32 i)
{
    return m568Pl[i] == 0 ? 0 : U32AT(m568Pl[i], 84);
}

/* a controller has been read (once a frame each while the game runs) */
void m568_BowserDrive(u32 ctl)
{
    s32 i, live = 0;
    f32 z = 0.0f;
    u32 tube;

    if (!bpOn(568) || m568Pl[M568_BOWSER] == 0 || U32AT(m568Pl[M568_BOWSER], 8) != ctl) {
        return;
    }
    bpPad();
    if (!bp.com) {
        U8AT(ctl, 4) = (bp.btn & PAD_BUTTON_B) != 0;
        U8AT(ctl, 5) = (bp.btn & PAD_BUTTON_A) != 0;
        F32AT(ctl, 8) = bpClamp(bp.sx, -1.0f, 1.0f);
    }
    for (i = 0; i < 4; i++) {
        tube = m568Tube(i);
        if (tube == 0) {
            continue;
        }
        if (U8AT(tube, 184) == 0) {
            live |= 1 << i;
            if (F32AT(tube, 124) < z) {
                z = F32AT(tube, 124);
            }
        }
        else if (!(m568Out & (1 << i))) {
            m568Out |= 1 << i;
            BowserModeHeroOut(i);
            pbAct(BPM_LAUGH, 70, 0.0f, 1.0f);
        }
    }
    BowserModeLiveInfo(0, live);
    if (live != 0) {
        BowserModeLiveInfo(1, (s32)bpClamp(100.0f * (z - M568_START) / (M568_END - M568_START), 0.0f, 100.0f));
    }
}

/* the driver has been put on his machine: the game's own matrix, only smaller. */
void m568_BowserSeat(u32 pl)
{
    Mtx s;
    HU3DMODEL *model;

    if (!bpOn(568) || pl != m568Pl[M568_BOWSER] || pb.mdl < 0) {
        return;
    }
    if (m568Out == 15 && !m568Wins) {
        m568Wins = 1;
        pbMotSet(BPM_LAUGH, 1, 0.0f, 1.0f);
        pb.once = 0;
    }
    pbPut();
    model = &Hu3DData[pb.mdl];
    PSMTXScale(s, M568_SCALE, M568_SCALE, M568_SCALE);
    s[1][3] = M568_UP;
    PSMTXConcat(model->mtx, s, model->mtx);
}

#ifdef __cplusplus
}
#endif
