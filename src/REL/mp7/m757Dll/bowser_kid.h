/* MP7 games in Bowser Mode: Koopa Kids who help Bowser, for the m7NN_bowser.c files (after bowser_body.h).
 * Model: the guests' Koopa Kid of the boards (bguest 0x29, standing move 0x2A). He has no walk there, so he hops
 * along. Without that file on the disc there are no Kids and kid[i].mdl stays -1: the game's rules go on. */
#ifndef BOWSER_KID_H
#define BOWSER_KID_H

#ifndef KID_MAX
#define KID_MAX 3
#endif

typedef struct {
    s16 mdl;
    s32 on;     /* he is in the game */
    HuVecF pos; /* where he stands; hops are only drawn */
    f32 rot;
    f32 hop;    /* where in the hop he is, 0..1 */
    s32 time;   /* free for the game */
    s32 work;
    s32 target;
} BOWSERKID;

/* -1 until kidCreate: a game that makes no Kids must not touch model 0 */
#if KID_MAX == 1
static BOWSERKID kid[KID_MAX] = { { -1 } };
#elif KID_MAX == 2
static BOWSERKID kid[KID_MAX] = { { -1 }, { -1 } };
#else
static BOWSERKID kid[KID_MAX] = { { -1 }, { -1 }, { -1 } };
#endif

static void kidShow(s32 i, s32 on)
{
    kid[i].on = on;
    if (kid[i].mdl >= 0) {
        if (on) {
            Hu3DModelAttrReset(kid[i].mdl, HU3D_ATTR_DISPOFF);
        }
        else {
            Hu3DModelAttrSet(kid[i].mdl, HU3D_ATTR_DISPOFF);
        }
    }
}

/* n Kids, not to be seen yet */
static void kidCreate(s32 n, f32 scale)
{
    s32 i;
    s16 mot;
    void *data;

    for (i = 0; i < KID_MAX; i++) {
        memset(&kid[i], 0, sizeof(kid[i]));
        kid[i].mdl = -1;
    }
    for (i = 0; i < n && i < KID_MAX; i++) {
        data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BGUEST, 0x29), HU_MEMNUM_OVL, HEAP_MODEL);
        if (data == NULL) {
            OSReport("bowser kid: no model\n");
            break;
        }
        kid[i].mdl = Hu3DModelCreate(data); /* and he gets a color of his own there (KoopaKidColorAuto) */
        if (kid[i].mdl < 0) {
            break;
        }
        data = HuDataReadNumHeapShortForce(DATA_MAKE_NUM(DATADIR_BGUEST, 0x2A), HU_MEMNUM_OVL, HEAP_MODEL);
        mot = data == NULL ? -1 : Hu3DJointMotion(kid[i].mdl, data);
        if (mot >= 0) {
            Hu3DMotionSet(kid[i].mdl, mot);
            Hu3DModelAttrSet(kid[i].mdl, HU3D_MOTATTR_LOOP);
        }
        Hu3DModelScaleSet(kid[i].mdl, scale, scale, scale);
        Hu3DModelShadowSet(kid[i].mdl);
        kidShow(i, 0);
    }
}

/* put the model where he is, up = the hop's height now */
static void kidPut(s32 i)
{
    f32 up = kid[i].hop * (1.0f - kid[i].hop) * 4.0f * 45.0f;

    if (kid[i].mdl >= 0) {
        Hu3DModelPosSet(kid[i].mdl, kid[i].pos.x, kid[i].pos.y + up, kid[i].pos.z);
        Hu3DModelRotSet(kid[i].mdl, 0.0f, kid[i].rot, 0.0f);
    }
}

/* one frame toward a spot; TRUE = he is there */
static s32 kidGo(s32 i, f32 x, f32 z, f32 speed, f32 near)
{
    f32 dx = x - kid[i].pos.x;
    f32 dz = z - kid[i].pos.z;
    f32 dist = bbDist(dx, dz);

    if (dist <= near || dist < 1.0f) {
        if (kid[i].hop > 0.0f) {
            kid[i].hop += 0.07f;
            if (kid[i].hop >= 1.0f) {
                kid[i].hop = 0.0f;
            }
        }
        return 1;
    }
    if (speed > dist) {
        speed = dist;
    }
    kid[i].rot += bbDiff(bbAngle(dx, dz), kid[i].rot) * 0.25f;
    kid[i].pos.x += dx / dist * speed;
    kid[i].pos.z += dz / dist * speed;
    kid[i].hop += 0.07f;
    if (kid[i].hop >= 1.0f) {
        kid[i].hop -= 1.0f;
    }
    return 0;
}

#endif
