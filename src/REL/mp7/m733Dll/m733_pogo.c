/* 64-bit little-endian PC port of m733_pogo.c (Pogo-a-Go-Go top spawn hole fix) */
#include "dolphin.h"
#include "game/hu3d.h"
#include "mp7/actman.h"
#include "port/ppc_thunks.h"

extern MGACTOR *PpcEraActorToNative(uint32_t addr);

static u32 m733S6;
static u32 m733PogoOrig[3];
static s32 m733PogoMoved;

#define M733_POGO_PULL 0.7f

static MGACTOR *m733PogoActor(s32 i)
{
    return PpcEraActorToNative(PpcLwz(m733S6 + 0x788u + (uint32_t)i * 4u));
}

static void m733PogoSpotGet(s32 i, HuVecF *out)
{
    uint32_t a = m733S6 + 0x144u + (uint32_t)i * 12u;
    out->x = (f32)PpcLfs(a + 0u);
    out->y = (f32)PpcLfs(a + 4u);
    out->z = (f32)PpcLfs(a + 8u);
}

static void m733PogoSpotSet(s32 i, const HuVecF *v)
{
    uint32_t a = m733S6 + 0x144u + (uint32_t)i * 12u;
    PpcStfs(a + 0u, v->x);
    PpcStfs(a + 4u, v->y);
    PpcStfs(a + 8u, v->z);
}

static void m733PogoMoveTop(void)
{
    HuVecF spot, pos;
    MGACTOR *actor;
    s32 i;

    if (m733PogoMoved) {
        return;
    }
    for (i = 0; i < 3; i++) {
        m733PogoSpotGet(i, &spot);
        if (spot.y == 0.0f) {
            return;
        }
    }
    m733PogoMoved = 1;
    for (i = 0; i < 3; i++) {
        m733PogoSpotGet(i, &spot);
        if (spot.z < -400.0f && spot.x > -100.0f && spot.x < 100.0f) {
            spot.x *= M733_POGO_PULL;
            spot.z *= M733_POGO_PULL;
            m733PogoSpotSet(i, &spot);
            actor = m733PogoActor(i);
            if (actor != NULL) {
                MgActorPosGet(actor, &pos);
                pos.x = spot.x;
                pos.z = spot.z;
                MgActorPosSet(actor, &pos);
            }
        }
    }
}

static uint32_t m733PogoRun(s32 step, uint32_t mode, uint32_t frame)
{
    if (m733PogoOrig[step] != 0) {
        PpcCallIndirect(m733PogoOrig[step], mode, frame, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    if (step <= 1) {
        m733PogoMoveTop();
    }
    return 0u;
}

static uint32_t m733PogoHook0(RARGS) { return m733PogoRun(0, a3, a4); }
static uint32_t m733PogoHook1(RARGS) { return m733PogoRun(1, a3, a4); }
static uint32_t m733PogoHook2(RARGS) { return m733PogoRun(2, a3, a4); }

void m733_PogoHook(u32 tbl, u32 s6)
{
    static RecompFn hooks[3] = { m733PogoHook0, m733PogoHook1, m733PogoHook2 };
    s32 i;

    m733S6 = s6;
    for (i = 0; i < 3; i++) {
        m733PogoOrig[i] = PpcLwz(tbl + (uint32_t)i * 4u);
        PpcStw(tbl + (uint32_t)i * 4u, PpcFnRegister(hooks[i], 0));
    }
    m733PogoMoved = 0;
}
