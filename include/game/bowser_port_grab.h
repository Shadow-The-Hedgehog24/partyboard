/* MP5 and MP6 games in Bowser Mode: Bowser lifts something, carries it and throws it. Made for Dodge Bomb (m564, which
 * has its own older copy) and Wrasslin' Rapids (m664). Include it after bowser_port_body.h; pb.rot is where he looks.
 *
 *   bpcFind()   the angle he has to turn to something, and how far away it is
 *   bpcHand()   where he holds it: up over his head within BPC_LIFT frames
 *   bpcThrow() / bpcFly()   what flies after the throw: the start, and one frame of it */
#ifndef BOWSER_PORT_GRAB_H
#define BOWSER_PORT_GRAB_H

#define BPC_LIFT 12

typedef struct {
    HuVecF pos;
    HuVecF vel;
    s32 time; /* 0 = nothing flies */
} BOWSERPORTFLY;

static f32 bpcFind(f32 x, f32 z, f32 *turn)
{
    f32 dx = x - pb.pos.x, dz = z - pb.pos.z;

    *turn = bpDiff(bpAngle(dx, dz), pb.rot);
    return bpDist(dx, dz);
}

/* from in front of him up to over his head */
static void bpcHand(s32 lift, HuVecF *pos)
{
    f32 t = bpClamp(lift / (f32)BPC_LIFT, 0.0f, 1.0f), out = 95.0f * pb.scale * (1.0f - t) + 10.0f, a = pb.rot * 0.017453292f;

    pos->x = pb.pos.x + (f32)sin(a) * out;
    pos->z = pb.pos.z + (f32)cos(a) * out;
    pos->y = pb.pos.y + 250.0f * pb.scale * t;
}

static void bpcThrow(BOWSERPORTFLY *fly, HuVecF *from, f32 ahead, f32 up)
{
    f32 a = pb.rot * 0.017453292f;

    fly->pos = *from;
    fly->vel.x = (f32)sin(a) * ahead;
    fly->vel.y = up;
    fly->vel.z = (f32)cos(a) * ahead;
    fly->time = 1;
}

static void bpcFly(BOWSERPORTFLY *fly, f32 gravity)
{
    fly->time++;
    fly->vel.y -= gravity;
    fly->pos.x += fly->vel.x;
    fly->pos.y += fly->vel.y;
    fly->pos.z += fly->vel.z;
}

#endif
