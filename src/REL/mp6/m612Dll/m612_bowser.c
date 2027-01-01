#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MP6 games in Bowser Mode: Memory Lane (m612).
 *
 * Bowser takes the Shy Guy's place and walks the secret path over the glass himself, live on the TV:
 *  - Left stick = one field at a time. He can't step off the glass, on a field he has used, or into a dead end.
 *  - He has about 10 seconds, then he walks the shortest way to the castle by himself.
 *  - Then the four heroes repeat his path, all at once, as in Mario Party 6. They have 60 seconds.
 *  - He wins when no hero reaches the castle.
 *
 * Read from the recompiled code (m612_recomp.c), s6 = the game's memory: +0x48 the path (1 left, 2 right, 3 up,
 *  4 down, 0 the end), +0x14 a frame counter, +0x300 the Shy Guy's model, +0x308 what he does (2 next step, 6 done),
 *  +0x4B0 the game's step (3 = he walks, 6 = the heroes' screens, 16 and 17 = the winner's picture), +0x4B6 the
 *  first player's 7 x 7 glass fields (row 0 at the castle). A field is 200 wide, field (x, z) stands at
 *  x * 200 - 600, z * 200 - 1400. Everybody starts at (3, 7) and the castle's door is above (3, 0). */
#include "game/bowser_port.h"
#include "../../mp7/m757Dll/bowser_draw.h"
#include "game/bowser_port_body.h"

/* tuning (Kyle can change these after playtesting) */
#define M612_WALK 600      /* frames to walk by himself */
#define M612_STEP 11       /* frames a step takes (the Shy Guy's: 11) */
#define M612_TIME 60       /* seconds for the heroes */
#define M612_SCALE 0.7f

extern int Mp6HuAudFXPlayVolPan(int seId, s16 vol, s16 pan);

static s32 m612X = 3;
static s32 m612Z = 7;
static s32 m612Count;
static s32 m612Left = M612_WALK;
static s32 m612Move;    /* frames left of this step */
static s32 m612Dir;
static s32 m612Done;
static s32 m612Path[64]; /* Mario Party 6's own path, for the computer */
static u8 m612Used[49];
static u8 m612Far[49];   /* steps to the castle over free fields, 255 = no way */

static const s8 m612Dx[5] = { 0, -1, 1, 0, 0 };
static const s8 m612Dz[5] = { 0, 0, 0, -1, 1 };
static const f32 m612Rot[5] = { 0.0f, 270.0f, 90.0f, 180.0f, 0.0f };

/* the start of the setup, before the game's clock is made. s5 + 0x90 = the clock's seconds */
void m612_BowserMake(u32 s6, u32 s5)
{
    s32 i;

    if (!bpOn(612)) {
        return;
    }
    S16AT(s5, 0x90) = M612_TIME;
    for (i = 0; i < 63; i++) {
        m612Path[i] = S32AT(s6, 0x48 + i * 4);
    }
    pbCreate(M612_SCALE, 0, 1);
    pb.rot = 180.0f;
    pbPut();
}

/* how far each free field is from the door */
static void m612Look(void)
{
    s32 i, d, x, z, more = 1, old;

    for (i = 0; i < 49; i++) {
        m612Far[i] = 255;
    }
    if (!m612Used[3]) {
        m612Far[3] = 0;
    }
    while (more) {
        more = 0;
        for (i = 0; i < 49; i++) {
            if (m612Far[i] == 255) {
                continue;
            }
            for (d = 1; d < 5; d++) {
                x = i % 7 + m612Dx[d];
                z = i / 7 + m612Dz[d];
                if (x < 0 || x > 6 || z < 0 || z > 6 || m612Used[z * 7 + x]) {
                    continue;
                }
                old = m612Far[z * 7 + x];
                if (old > m612Far[i] + 1) {
                    m612Far[z * 7 + x] = (u8)(m612Far[i] + 1);
                    more = 1;
                }
            }
        }
    }
}

/* steps left when he goes that way, -1 = he can't, 0 = the door */
static s32 m612Can(s32 d)
{
    s32 x = m612X + m612Dx[d], z = m612Z + m612Dz[d];

    if (d <= 0) {
        return -1;
    }
    if (z < 0) {
        return x == 3 ? 0 : -1;
    }
    if (x < 0 || x > 6 || z > 6 || (m612Z == 7 && d != 3)) {
        return -1;
    }
    return m612Far[z * 7 + x] == 255 ? -1 : m612Far[z * 7 + x] + 1;
}

static s32 m612Pick(void)
{
    s32 d, a, b, best = -1, now, dir = 0;

    if (m612Left <= 0) {
        for (d = 1; d < 5; d++) {
            now = m612Can(d);
            if (now >= 0 && (best < 0 || now < best)) {
                best = now;
                dir = d;
            }
        }
        return dir;
    }
    if (bp.com) {
        return m612Path[m612Count];
    }
    a = bp.sx < -0.4f ? 1 : (bp.sx > 0.4f ? 2 : 0);
    b = bp.sz < -0.4f ? 3 : (bp.sz > 0.4f ? 4 : 0);
    if (bp.sz * bp.sz > bp.sx * bp.sx) {
        d = a;
        a = b;
        b = d;
    }
    return m612Can(a) >= 0 ? a : (m612Can(b) >= 0 ? b : 0);
}

/* a step begins on the frame it is picked */
static void m612Walk(u32 s6)
{
    s32 d;

    if (m612Left > 0) {
        m612Left--;
    }
    if (m612Move == 0) {
        m612Look();
        d = m612Pick();
        if (m612Can(d) < 0) {
            if (pb.now == BPM_WALK) {
                pbMotSet(BPM_IDLE, 1, 0.0f, 1.0f);
            }
            return;
        }
        m612Dir = d;
        m612Move = M612_STEP;
        S32AT(s6, 0x48 + m612Count * 4) = d;
        m612Count++;
        S32AT(s6, 0x48 + m612Count * 4) = 0;
        pb.rot = m612Rot[d];
        pbMotSet(BPM_WALK, 1, 0.0f, 2.0f);
    }
    pb.pos.x += m612Dx[m612Dir] * 200.0f / M612_STEP;
    pb.pos.z += m612Dz[m612Dir] * 200.0f / M612_STEP;
    if (--m612Move > 0) {
        return;
    }
    m612X += m612Dx[m612Dir];
    m612Z += m612Dz[m612Dir];
    pb.pos.x = m612X * 200.0f - 600.0f;
    pb.pos.z = m612Z * 200.0f - 1400.0f;
    if (m612Z < 0) {
        m612Done = 1;
        pb.rot = 0.0f;
        pbAct(BPM_LAUGH, 100, 0.0f, 1.0f);
        S32AT(s6, 0x14) = 0;
        S32AT(s6, 0x308) = 6;
        return;
    }
    m612Used[m612Z * 7 + m612X] = 1;
    Hu3DModelAttrReset(S16AT(s6, 0x4B6 + (m612X + m612Z * 7) * 2), HU3D_MOTATTR_PAUSE);
    Mp6HuAudFXPlayVolPan(1702, 100, (s16)(40 + m612X * 8));
}

/* every frame, in the Shy Guy's place. 0 = the normal game: he moves as he always did */
s32 m612_BowserWalk(u32 s6)
{
    s32 step = S32AT(s6, 0x4B0), i, best = 0;

    if (!bpOn(612)) {
        return 0;
    }
    bpPad();
    Hu3DModelAttrSet((s16)S32AT(s6, 0x300), HU3D_ATTR_DISPOFF);
    if (step == 3 && S32AT(s6, 0x308) != 6 && !m612Done) {
        m612Walk(s6);
    }
    if (step >= 16 && step < 18 && S32AT(s6, 0) >= 0) {
        pb.pos.x = 150.0f; /* beside the winner */
        pb.pos.y = 1519.67f;
        pb.pos.z = -2800.8f;
        pb.rot = 0.0f;
        if (m612Done == 1) {
            m612Done = 2;
            pbAct(BPM_HIT, 90, 0.0f, 1.0f);
        }
        pbShow(1);
    }
    else {
        pbShow(step < 6);
    }
    pbPut();
    if (step >= 6) {
        for (i = 0; i < 4; i++) {
            if (S32AT(s6, 0x3AC + i * 4) > best) {
                best = S32AT(s6, 0x3AC + i * 4);
            }
        }
    }
    BowserModeLiveInfo(0, m612Done ? 0 : (m612Left + 59) / 60);
    BowserModeLiveInfo(1, m612Count);
    BowserModeLiveInfo(2, m612Done ? 255 : m612X + m612Z * 7); /* where he stands */
    BowserModeLiveInfo(3, best);                                /* how far the best hero is */
    return 1;
}

#ifdef __cplusplus
}
#endif
