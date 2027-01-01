#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP5 games in Bowser Mode: Cage-in Cookin' (m560), played as a race like MP4's Fish 'n' Drips.
 *
 * Mario Party 5's own Bowser walks up to the four cages, and the player steps him forward:
 *  - Every hero has his 8 buttons as in Mario Party 5. 10 buttons appear above Bowser's head, one after the other.
 *  - Every right one brings him closer. A wrong one costs him half a second, like the heroes.
 *  - With the 10th he stands in front of the cages and breathes fire: whoever is still locked in is burned.
 *  - No time limit. All four heroes have to get out: one that stays makes it Bowser's win.
 *
 * Read from the recompiled code (m560_recomp.c), w = the game's memory: w + 0x300 -> Bowser's object, w + 0x304 ->
 *  the four heroes' objects. An object's own data is at +92. Bowser: +0 frames in what he does, +8 place, +40 step,
 *  +52 what he does (1 walks, 5 breathes fire, 6 after it, 7 the end). A hero: +100 buttons done, +104 1 = out.
 *  Buttons: 0 to 5 = L, R, Y, X, A, B. */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M560_BUTTONS 10
#define M560_WRONG 30        /* frames a wrong button costs, as the heroes' */
#define M560_END -600.0f     /* where he breathes fire */
#define M560_SPEED 9.0f
#define M560_HIGH 330.0f     /* where the button hangs, above his feet, when his model does not say how high he is */
#define M560_SIZE 2.2f

extern int Mp5HuAudFXPlay(int seId);

static const u16 m560Pad[6] = { PAD_TRIGGER_L, PAD_TRIGGER_R, PAD_BUTTON_Y, PAD_BUTTON_X, PAD_BUTTON_A, PAD_BUTTON_B };

static u32 m560W;
static s16 m560Mdl[6];
static s32 m560List[M560_BUTTONS];
static s32 m560Done;
static s32 m560Wait;         /* after a wrong button */
static s32 m560Pop;          /* a new button jumps out */
static s32 m560ComT;
static s32 m560Moving;
static s32 m560Fired;
static f32 m560From;
static f32 m560Top;
static s32 m560Time;
static f32 m560X, m560Y, m560Z;

s32 m560_BowserOn(void)
{
    return bpOn(560);
}

/* his button models have been read */
void m560_BowserButton(s32 no, u32 mdl)
{
    if (no < 6) {
        m560Mdl[no] = (s16)mdl;
        Hu3DModelAttrSet((s16)mdl, HU3D_ATTR_DISPOFF);
        Hu3DModelScaleSet((s16)mdl, M560_SIZE, M560_SIZE, M560_SIZE);
        Hu3DModelLayerSet((s16)mdl, 3);
    }
}

/* ten small marks over the button: how many are done */
static void m560Draw(HU3DMODEL *model, Mtx mtx)
{
    s32 i;
    f32 x;

    if (m560X == 0.0f && m560Y == 0.0f) {
        return;
    }
    bdBegin(mtx, 0);
    for (i = 0; i < M560_BUTTONS; i++) {
        x = m560X + (i - (M560_BUTTONS - 1) * 0.5f) * 30.0f;
        if (i < m560Done) {
            bdColor(255, 140, 20, 255);
        }
        else {
            bdColor(40, 30, 30, 200);
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x - 11.0f, m560Y + 111.0f, m560Z);
        GXPosition3f32(x + 11.0f, m560Y + 111.0f, m560Z);
        GXPosition3f32(x + 11.0f, m560Y + 89.0f, m560Z);
        GXPosition3f32(x - 11.0f, m560Y + 89.0f, m560Z);
        GXEnd();
    }
}

/* the end of Bowser's setup */
void m560_BowserMake(u32 w, u32 obj)
{
    s32 i;

    if (!bpOn(560)) {
        return;
    }
    m560W = w;
    for (i = 0; i < M560_BUTTONS; i++) {
        do {
            m560List[i] = frandmod(6);
        } while (i > 0 && m560List[i] == m560List[i - 1]);
    }
    m560Top = 1.5f * pbTopGet(S16AT(U32AT(obj, 64), 0), M560_HIGH / 1.5f) + 70.0f;
    bdCreate(m560Draw, 5, 1);
}

static u32 m560Hero(s32 i)
{
    return U32AT(U32AT(U32AT(m560W, 0x304), i * 4), 92);
}

/* how many are out; in Bowser Mode only all four together count */
u32 m560_BowserOut(u32 any)
{
    s32 i, n = 0;

    if (!bpOn(560)) {
        return any;
    }
    for (i = 0; i < 4; i++) {
        n += S32AT(m560Hero(i), 104) != 0;
    }
    return n == 4;
}

static u16 m560Com(void)
{
    if (++m560ComT < 20) {
        return 0;
    }
    if (frandmod(8) != 0) {
        return 0;
    }
    m560ComT = 0;
    return m560Pad[frandmod(14) == 0 ? frandmod(6) : m560List[m560Done]];
}

/* before the game moves Bowser: obj = his object */
void m560_BowserFrame(u32 obj)
{
    u32 d;
    s32 i, out = 0, best = 0, all;
    u16 down;
    f32 to, step;

    if (!bpOn(560) || m560W == 0) {
        return;
    }
    d = U32AT(obj, 92);
    m560Time++;
    m560Moving = 0;
    bpPad();
    for (i = 0; i < 4; i++) {
        if (S32AT(m560Hero(i), 104) != 0) {
            out |= 1 << i;
        }
        else if (S32AT(m560Hero(i), 100) > best) {
            best = S32AT(m560Hero(i), 100);
        }
    }
    all = out == 15;
    if (S32AT(d, 52) == 1) {
        if (S32AT(d, 0) == 0) {
            m560From = F32AT(d, 16);
            m560Pop = 10;
            S32AT(d, 0) = 1;
        }
        down = bp.com ? m560Com() : bp.down;
        down &= PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_TRIGGER_L | PAD_TRIGGER_R;
        if (m560Wait > 0) {
            m560Wait--;
        }
        else if (down != 0 && m560Done < M560_BUTTONS && !all) {
            if (down == m560Pad[m560List[m560Done]]) {
                m560Done++;
                m560Pop = 10;
                Mp5HuAudFXPlay(0x988);
            }
            else {
                m560Wait = M560_WRONG;
                Mp5HuAudFXPlay(0x98C);
            }
        }
        /* all four are out: he only finds that out when he gets there */
        to = all ? M560_END : m560From + (M560_END - m560From) * m560Done / M560_BUTTONS;
        step = bpClamp((to - F32AT(d, 16)) * 0.12f, 0.0f, M560_SPEED);
        m560Moving = step > 0.6f;
        F32AT(d, 40) = step;
        S32AT(d, 0) = (m560Done >= M560_BUTTONS || all) && F32AT(d, 16) > M560_END - 6.0f ? 343 : 1;
    }
    if (S32AT(d, 52) == 6 && !m560Fired) {
        m560Fired = 1;
        for (i = 0; i < 4; i++) {
            if (!(out & (1 << i))) {
                BowserModeHeroOut(i);
            }
        }
    }
    BowserModeLiveInfo(0, S32AT(d, 52) == 1 && m560Done < M560_BUTTONS && !all ? m560List[m560Done] + 1 : 0);
    BowserModeLiveInfo(1, m560Done + (m560Wait > 0 ? 16 : 0));
    BowserModeLiveInfo(2, out);
    BowserModeLiveInfo(3, best);
}

/* and after it */
void m560_BowserPost(u32 obj)
{
    u32 d;
    s32 i, now;
    f32 k;

    if (!bpOn(560) || m560W == 0) {
        return;
    }
    d = U32AT(obj, 92);
    now = -1;
    if (S32AT(d, 52) == 1) {
        /* he stamps on the spot while he waits for the next button */
        Hu3DMotionSpeedSet(S16AT(U32AT(obj, 64), 0), m560Moving ? 1.6f : 0.4f);
        if (m560Done < M560_BUTTONS && m560_BowserOut(0) == 0) {
            now = m560List[m560Done];
        }
    }
    if (m560Pop > 0) {
        m560Pop--;
    }
    m560X = m560Y = 0.0f;
    for (i = 0; i < 6; i++) {
        if (i != now) {
            Hu3DModelAttrSet(m560Mdl[i], HU3D_ATTR_DISPOFF);
        }
    }
    if (now < 0) {
        return;
    }
    m560X = F32AT(d, 8);
    m560Y = F32AT(d, 12) + m560Top;
    m560Z = F32AT(d, 16) + 60.0f;
    if (m560Wait > 0) {
        m560X += 14.0f * (f32)sin(m560Wait * 1.3);
    }
    k = M560_SIZE * (1.0f + 0.06f * m560Pop);
    Hu3DModelScaleSet(m560Mdl[now], k, k, k);
    Hu3DModelPosSet(m560Mdl[now], m560X, m560Y, m560Z);
    if (m560Wait > 0 && (m560Wait & 4)) {
        Hu3DModelAttrSet(m560Mdl[now], HU3D_ATTR_DISPOFF); /* it blinks: wrong */
    }
    else {
        Hu3DModelAttrReset(m560Mdl[now], HU3D_ATTR_DISPOFF);
    }
}

#ifdef __cplusplus
}
#endif
