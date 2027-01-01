#include "ext_math.h"
#include "game/audio.h"
#include "game/chrman.h"
#include "game/esprite.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/objsub.h"
#include "game/pad.h"

#include "REL/m420dll.h"
#include "game/bowser_mode.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/EnvelopeExec.h"
#include "game/ClusterExec.h"
#include "game/ShapeExec.h"

/* ---- v17z29: Fish n' Drips, Bowser Mode ----------------------------------
 * Bowser's side (slot 0) needs a character for the game's character
 * motions, so it takes one no hero plays and keeps it hidden. Bowser's own
 * model stands in its place: he laughs at each pump and breathes fire when
 * he soaks the heroes. His 8 buttons come from his controller; with no
 * controller synced to the app the game's COM presses them (v17z40). */
#define M420_BOWSER_PRESSES 8
/* v17z91 (Kyle: the cloud is too narrow for his 8 buttons, and the first
 * button is half off the screen). The cloud behind the buttons is the solo
 * side's, drawn for 6; for Bowser it is stretched sideways to 8/6. And the
 * whole row with its cloud moves right until the first button's middle is
 * at least M420_PROMPT_LEFT from the screen's left edge. */
#define M420_CLOUD_WIDE (8.0f / 6.0f)
#define M420_PROMPT_LEFT 60.0f
/* v17z42 (Kyle): Bowser is the Beach Volley Folly Bowser now (m433 extra
 * character 0, model DATADIR_M433 97), so he has arm swings for the lever.
 * The m433 motions only fit this model (not BKOOPA's skeleton). */
#define M420_BOWSER_SCALE 1.45f /* heroes are 1.0; was 0.6 on the BKOOPA model */
#define M420_BOWSER_BACK 45.0f  /* steps back from the lever so the bigger body doesn't clip it */
#define M420_BMOT_IDLE 0 /* m433 slot 0: idle, loops */
#define M420_BMOT_GRAB 1 /* m433 slot 11: the overhead set; its first 0.4 s raises both hands = grab the handles */
#define M420_BMOT_TAUNT 2 /* m433 slot 13: point won (pump full, heroes soaked) */
#define M420_BMOT_WIN 3 /* m433 slot 15: match won */
#define M420_BMOT_LOSE 4 /* m433 slot 16: match lost */
#define M420_BMOT_SLIP 5 /* m433 slot 14: point lost (wrong button, the pump drains) */
#define M420_BMOT_MAX 6
/* v17z43 (Kyle): reach out and grab the handles, then the arms go up and
 * down with each pump. The grab plays slot 11 up to M420_GRAB_F and holds
 * there (m433 holds this same pose while waiting to set the ball). Each
 * press then scrubs the motion M420_STROKE frames on (into the set's arm
 * push) and back over M420_STROKE_T frames: arms up, then down on the pump. */
#define M420_GRAB_F 24.0f   /* 0.4 s, where m433's state 0xF stops slot 11 */
#define M420_STROKE 10.0f   /* v17z44 fallback: how far into the push the arms go on a press */
#define M420_STROKE_T 12    /* v17z44 fallback: frames for one up-and-down stroke */
static const s32 m420BowserMotFile[M420_BMOT_MAX] = {
    DATA_MAKE_NUM(DATADIR_M433, 0x67), DATA_MAKE_NUM(DATADIR_M433, 0xA9), DATA_MAKE_NUM(DATADIR_M433, 0xB5),
    DATA_MAKE_NUM(DATADIR_M433, 0xBB), DATA_MAKE_NUM(DATADIR_M433, 0xC7), DATA_MAKE_NUM(DATADIR_M433, 0xC1),
};
static s16 m420BowserMdl = -1;
static s16 m420BowserMot[M420_BMOT_MAX];
static s32 m420BowserMotCur;
static s32 m420BowserEndMot; /* the game-end pose we already started */
static s32 m420Idle;
static s32 m420Pumping; /* Bowser's pump turn is on: hold the handles */
static s32 m420GrabT;   /* frames since the grab started (fallback only) */
static s32 m420StrokeT; /* frames left in the current stroke (fallback only) */
/* ---- v17z77 (Kyle): hands ON the handles, pumping the way the heroes do ----
 * No motion the volleyball Bowser owns reaches the pump handle (measured
 * from the game's files: the handle starts at his thighs and the bar has
 * room for his hands only half a shoulder width apart). So his pump is a
 * set of poses solved from the handle's real path and compared with the
 * heroes' own pump motion (MARIOMOT 0x6A): he stands square behind the bar,
 * one foot forward like them, squats to the handle and stands up as he
 * pumps it higher, both hands on the bar with the elbows out and down.
 * m = 30 - the handle model's motion time (0 = handle down, 30 = up), so his
 * hands follow the handle itself: up a little on every press, down with it
 * on the push at the end or when it drains.
 * Each frame of his pump turn the game poses him itself: the motion he is
 * in, then by a weight that eases in and out the pump pose over it (the
 * table's joints from the table, every other joint as on frame 0 of his
 * idle, which is what the poses were solved against; his tail, jaw and
 * hair are left to the motion), then the skin, and the draw loop is told
 * it is done (HU3D_ATTR_MOT_EXEC), as Hu3DMotionCalc does. */
#define M420_POSE_STEP 5.0f /* pump frames between two keys */
#define M420_POSE_IN 16.0f  /* frames to get down to the handle */
#define M420_POSE_OUT 12.0f /* and to let go of it */
#define M420_POSE_OBJ_MAX 96
#define M420_POSE_HOLD -1   /* joint is held as on idle frame 0 */
#define M420_POSE_FREE -2   /* joint is left to the motion */
/* Generated on Kyle's Steam Deck from the game's files (~/bowser-anim-tools/
 * pump_pose). Key k = 0..6 is m = 5k (k = 0 handle down, 6 handle up).
 * Absolute local channel values for mesh.curr (rot in degrees, as the motion
 * tracks store them). Solved for the spot, facing and size below only: both
 * hand hooks on the bar 38 either side of its hub at every key (within 1.4
 * in between), soles on the floor, nothing through the lever or the pump
 * v17z86 (Kyle: look forward while the handle is up, turn toward the camera
 * on the way down so it doesn't clip): ns_hed level; straight ahead at
 * m25-m30, turned to his right (toward the camera) 10 deg at m20, 32.5 at
 * m15, 35 at m0-m10. Snout stays clear of the pump top at every frame (1.1
 * at worst, m23, with the linear blend). The thin lever arm still passes
 * through the snout like v17z85 (not visible in game per Kyle). */
#define M420_POSE_KEYS 7
#define M420_POSE_NBONES 14
#define M420_POSE_NPOS 1
static const char *const m420PoseBone[M420_POSE_NBONES] = { "jnt_body1", "ns_hed", "jnt_Lleg1", "jnt_Lleg2", "ns_Lft1", "jnt_Rleg1",
    "jnt_Rleg2", "ns_Rft1", "jnt_Larm1", "jnt_Larm2", "ns_Lhand", "jnt_Rarm1", "jnt_Rarm2", "ns_Rhand" };
static const float m420PoseRot[M420_POSE_KEYS][M420_POSE_NBONES][3] = {
    { /* m = 0 */
        { 0.000f, 0.000f, 5.000f }, { -26.141f, 24.149f, -10.686f },
        { 16.196f, 5.321f, 127.263f }, { 0.000f, 0.000f, -140.985f }, { -0.812f, -9.587f, 13.320f },
        { -6.317f, -48.076f, 21.494f }, { 0.000f, 0.000f, -138.627f }, { 1.087f, 47.317f, 113.956f },
        { -36.260f, -22.954f, 100.371f }, { 0.000f, 0.000f, 34.291f }, { 63.338f, 54.009f, 12.654f },
        { 36.122f, 22.925f, 100.348f }, { 0.000f, 0.000f, 34.291f }, { -63.144f, -54.079f, 12.497f },
    },
    { /* m = 5 */
        { 0.000f, 0.000f, 5.000f }, { -26.141f, 24.149f, -10.686f },
        { 12.741f, 9.400f, 117.462f }, { 0.000f, 0.000f, -136.427f }, { -0.710f, -6.933f, 19.181f },
        { -4.398f, -39.713f, 24.173f }, { 0.000f, 0.000f, -134.279f }, { 1.318f, 38.341f, 107.056f },
        { -35.278f, -27.105f, 99.853f }, { 0.000f, 0.000f, 36.096f }, { 76.522f, 58.689f, 28.067f },
        { 35.394f, 27.131f, 99.873f }, { 0.000f, 0.000f, 36.096f }, { -76.665f, -58.606f, 28.189f },
    },
    { /* m = 10 */
        { 0.000f, 0.000f, 5.000f }, { -26.141f, 24.149f, -10.686f },
        { 8.436f, 12.263f, 103.955f }, { 0.000f, 0.000f, -128.000f }, { -0.981f, -5.174f, 24.349f },
        { -1.651f, -31.786f, 26.614f }, { 0.000f, 0.000f, -126.132f }, { 1.377f, 29.488f, 96.539f },
        { -34.579f, -31.611f, 100.246f }, { 0.000f, 0.000f, 35.490f }, { 88.465f, 61.191f, 42.804f },
        { 34.391f, 31.570f, 100.214f }, { 0.000f, 0.000f, 35.490f }, { -88.292f, -61.348f, 42.652f },
    },
    { /* m = 15 */
        { 0.000f, 0.000f, 5.000f }, { -24.062f, 22.534f, -9.862f },
        { 4.586f, 13.759f, 92.047f }, { 0.000f, 0.000f, -118.079f }, { -0.975f, -4.008f, 26.122f },
        { 1.110f, -26.998f, 26.899f }, { 0.000f, 0.000f, -116.422f }, { 1.219f, 23.893f, 86.487f },
        { -33.003f, -36.365f, 99.264f }, { 0.000f, 0.000f, 38.670f }, { 88.606f, 62.764f, 41.379f },
        { 32.922f, 36.346f, 99.249f }, { 0.000f, 0.000f, 38.670f }, { -88.530f, -62.830f, 41.312f },
    },
    { /* m = 20 */
        { 0.000f, 0.000f, 5.000f }, { -7.045f, 7.115f, -5.439f },
        { 2.153f, 14.365f, 84.719f }, { 0.000f, 0.000f, -110.729f }, { -0.770f, -3.365f, 25.891f },
        { 2.995f, -24.789f, 26.017f }, { 0.000f, 0.000f, -109.175f }, { 0.971f, 21.258f, 80.018f },
        { -31.932f, -39.461f, 98.848f }, { 0.000f, 0.000f, 40.076f }, { 111.563f, 61.788f, 66.481f },
        { 32.148f, 39.513f, 98.890f }, { 0.000f, 0.000f, 40.076f }, { -111.575f, -61.589f, 66.491f },
    },
    { /* m = 25 */
        { 0.000f, 0.000f, 2.500f }, { 0.000f, 0.000f, -2.500f },
        { 2.153f, 14.365f, 84.719f }, { 0.000f, 0.000f, -110.729f }, { -0.770f, -3.365f, 25.891f },
        { 2.995f, -24.789f, 26.017f }, { 0.000f, 0.000f, -109.175f }, { 0.971f, 21.258f, 80.018f },
        { -31.817f, -41.558f, 97.259f }, { 0.000f, 0.000f, 44.918f }, { 123.579f, 57.164f, 77.311f },
        { 31.503f, 41.473f, 97.190f }, { 0.000f, 0.000f, 44.918f }, { -123.689f, -57.443f, 77.404f },
    },
    { /* m = 30 */
        { 0.000f, 0.000f, 0.000f }, { 0.000f, 0.000f, 0.000f },
        { 2.153f, 14.365f, 84.719f }, { 0.000f, 0.000f, -110.729f }, { -0.770f, -3.365f, 25.891f },
        { 2.995f, -24.789f, 26.017f }, { 0.000f, 0.000f, -109.175f }, { 0.971f, 21.258f, 80.018f },
        { -29.650f, -44.294f, 93.326f }, { 0.000f, 0.000f, 55.809f }, { 120.186f, 57.953f, 65.972f },
        { 29.532f, 44.255f, 93.295f }, { 0.000f, 0.000f, 55.809f }, { -120.209f, -58.059f, 65.992f },
    },
};
/* joints whose local position changes too (model units): his hips drop */
static const char *const m420PosePosBone[M420_POSE_NPOS] = { "chn_body" };
static const float m420PosePos[M420_POSE_KEYS][M420_POSE_NPOS][3] = {
    { { 0.000f, 19.239f, -8.745f } }, { { 0.000f, 24.239f, -8.745f } }, { { 0.000f, 31.739f, -8.745f } },
    { { 0.000f, 39.239f, -8.745f } }, { { 0.000f, 44.239f, -8.745f } }, { { 0.000f, 44.239f, -8.745f } },
    { { 0.000f, 44.239f, -8.745f } },
};
#define M420_POSE_X -390.40f /* where he stands: square behind the bar */
#define M420_POSE_Y 300.00f
#define M420_POSE_Z -296.27f
#define M420_POSE_YAW 40.00f
#define M420_POSE_SCALE 1.45f /* the poses fit this size only */
static s8 m420PoseMap[M420_POSE_OBJ_MAX];    /* per object: row of m420PoseRot, or HOLD / FREE */
static s8 m420PosePMap[M420_POSE_OBJ_MAX];   /* per object: row of m420PosePos, or HOLD */
static Vec m420PoseBaseRot[M420_POSE_OBJ_MAX]; /* idle frame 0 */
static Vec m420PoseBasePos[M420_POSE_OBJ_MAX];
static s32 m420PoseOk;   /* the table fits this model and stage */
static float m420PoseW;  /* how much of the pump pose he is in, 0..1 */
static float m420Yaw;    /* the way he faces */
static Vec m420HomePos;  /* his spot */

s32 M420Role(s32 slot)
{
    if (!m420Bowser) {
        return slot;
    }
    if (slot == 4) {
        return 3;
    }
    if (slot == 3) {
        return 2;
    }
    return slot;
}

static s32 M420Presses(s32 slot)
{
    if (slot == 0) {
        return m420Bowser ? M420_BOWSER_PRESSES : 6;
    }
    return 1;
}

/* one m433 file, read straight off the disc so the whole m433 archive
 * never has to sit in memory (same as GOOOOOOOAL!! and Tree Stomp) */
static void *M420BowserRead(s32 file)
{
    return HuDataReadNumHeapShortForce(file, HU_MEMNUM_OVL, HEAP_MODEL);
}

static void M420BowserMotion(s32 n)
{
    s32 loop;

    if (m420BowserMdl == -1 || m420BowserMot[n] == -1) {
        return;
    }
    if (m420BowserMotCur == n) {
        return;
    }
    m420BowserMotCur = n;
    loop = (n == M420_BMOT_IDLE);
    Hu3DModelAttrReset(m420BowserMdl, HU3D_MOTATTR_PAUSE); /* the grab hold pauses it */
    Hu3DMotionShiftSet(m420BowserMdl, m420BowserMot[n], 0.0f, n == M420_BMOT_GRAB ? 6.0f : 8.0f,
        loop ? HU3D_MOTATTR_LOOP : HU3D_MOTATTR_NONE);
    if (n == M420_BMOT_GRAB) {
        m420GrabT = 0;
        m420StrokeT = 0;
    }
    if (n == M420_BMOT_TAUNT || n == M420_BMOT_WIN) {
        HuAudFXPlay(0x3A); /* Bowser's happy voice (m433's) */
    }
    else if (n == M420_BMOT_LOSE || n == M420_BMOT_SLIP) {
        HuAudFXPlay(0x3B); /* and his upset one */
    }
}

/* the short way round from one angle to another, by a weight */
static float M420AngTo(float cur, float to, float w)
{
    float d = to - cur;

    while (d > 180.0f) {
        d -= 360.0f;
    }
    while (d < -180.0f) {
        d += 360.0f;
    }
    return cur + d * w;
}

static s32 M420NameIs(char *name, char *prefix)
{
    if (name == NULL) {
        return 0;
    }
    while (*prefix != 0) {
        if (*name++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

/* once, at load, standing on frame 0 of his idle: note every joint as it is
 * there and find the table's joints. Leaves m420PoseOk 0 (the old reach and
 * pump) if the table doesn't fit. */
static void M420BowserPoseInit(void)
{
    HSFDATA *hsf;
    HSFOBJECT *obj;
    s32 i, j;

    m420PoseOk = 0;
    m420PoseW = 0.0f;
    if (m420BowserMdl == -1 || m420BowserMot[M420_BMOT_IDLE] == -1) {
        return;
    }
    hsf = Hu3DData[m420BowserMdl].hsf;
    if (hsf->objectNum > M420_POSE_OBJ_MAX) {
        return;
    }
    Hu3DMotionExec(m420BowserMdl, m420BowserMot[M420_BMOT_IDLE], 0.0f, 0);
    for (j = 0, obj = hsf->object; j < hsf->objectNum; j++, obj++) {
        m420PoseMap[j] = M420_POSE_HOLD;
        m420PosePMap[j] = M420_POSE_HOLD;
        if (obj->type == HSF_OBJ_CAMERA || obj->type == HSF_OBJ_LIGHT) {
            m420PoseMap[j] = M420_POSE_FREE;
            continue;
        }
        m420PoseBaseRot[j] = obj->mesh.curr.rot;
        m420PoseBasePos[j] = obj->mesh.curr.pos;
        if (M420NameIs(obj->name, "ns_sippo") || M420NameIs(obj->name, "ns_ago") || M420NameIs(obj->name, "ns_kami")) {
            m420PoseMap[j] = M420_POSE_FREE; /* tail, jaw, hair: nothing hangs off them */
        }
    }
    for (i = 0; i < M420_POSE_NBONES; i++) {
        obj = Hu3DModelObjPtrGet(m420BowserMdl, (char *)m420PoseBone[i]);
        if (obj == NULL) {
            OSReport("m420 Bowser: joint %s not on the model, old pump\n", m420PoseBone[i]);
            return;
        }
        m420PoseMap[obj - hsf->object] = i;
    }
    for (i = 0; i < M420_POSE_NPOS; i++) {
        obj = Hu3DModelObjPtrGet(m420BowserMdl, (char *)m420PosePosBone[i]);
        if (obj == NULL) {
            OSReport("m420 Bowser: joint %s not on the model, old pump\n", m420PosePosBone[i]);
            return;
        }
        m420PosePMap[obj - hsf->object] = i;
    }
    m420PoseOk = 1;
}

/* one frame of his body: the motion he is in, the pump pose over it by
 * weight w at handle height m, then the skin */
static void M420BowserPoseExec(float m, float w)
{
    HU3DMODEL *md = &Hu3DData[m420BowserMdl];
    HSFDATA *hsf = md->hsf;
    HSFOBJECT *obj;
    Vec to;
    float t;
    s32 k, j, r;

    k = (s32)(m / M420_POSE_STEP);
    if (k > M420_POSE_KEYS - 2) {
        k = M420_POSE_KEYS - 2;
    }
    if (k < 0) {
        k = 0;
    }
    t = m / M420_POSE_STEP - k;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    md->motAttr &= ~HU3D_MOTATTR;
    if (md->motId != -1) {
        Hu3DMotionExec(m420BowserMdl, md->motId, md->motWork.time, 0);
    }
    if (md->motIdShift != -1) {
        Hu3DSubMotionExec(m420BowserMdl);
    }
    if (md->motIdOvl != -1) {
        Hu3DMotionExec(m420BowserMdl, md->motIdOvl, md->motOvlWork.time, 1);
    }
    if (md->attr & HU3D_ATTR_CLUSTER_ON) {
        ClusterMotionExec(md);
    }
    if (md->motIdShape != -1) {
        Hu3DMotionExec(m420BowserMdl, md->motIdShape, md->motShapeWork.time, md->motId == -1 ? 0 : 1);
    }
    for (j = 0, obj = hsf->object; j < hsf->objectNum; j++, obj++) {
        r = m420PoseMap[j];
        if (r == M420_POSE_FREE) {
            continue;
        }
        if (r >= 0) {
            to.x = m420PoseRot[k][r][0] + t * (m420PoseRot[k + 1][r][0] - m420PoseRot[k][r][0]);
            to.y = m420PoseRot[k][r][1] + t * (m420PoseRot[k + 1][r][1] - m420PoseRot[k][r][1]);
            to.z = m420PoseRot[k][r][2] + t * (m420PoseRot[k + 1][r][2] - m420PoseRot[k][r][2]);
        }
        else {
            to = m420PoseBaseRot[j];
        }
        obj->mesh.curr.rot.x = M420AngTo(obj->mesh.curr.rot.x, to.x, w);
        obj->mesh.curr.rot.y = M420AngTo(obj->mesh.curr.rot.y, to.y, w);
        obj->mesh.curr.rot.z = M420AngTo(obj->mesh.curr.rot.z, to.z, w);
        r = m420PosePMap[j];
        if (r >= 0) {
            to.x = m420PosePos[k][r][0] + t * (m420PosePos[k + 1][r][0] - m420PosePos[k][r][0]);
            to.y = m420PosePos[k][r][1] + t * (m420PosePos[k + 1][r][1] - m420PosePos[k][r][1]);
            to.z = m420PosePos[k][r][2] + t * (m420PosePos[k + 1][r][2] - m420PosePos[k][r][2]);
        }
        else {
            to = m420PoseBasePos[j];
        }
        obj->mesh.curr.pos.x += (to.x - obj->mesh.curr.pos.x) * w;
        obj->mesh.curr.pos.y += (to.y - obj->mesh.curr.pos.y) * w;
        obj->mesh.curr.pos.z += (to.z - obj->mesh.curr.pos.z) * w;
    }
    /* the skin, as the draw loop does it (hsfman.c Hu3DExec) */
    InitVtxParm(hsf);
    if (md->motIdShape != -1) {
        ShapeProc(hsf);
    }
    if (md->attr & HU3D_ATTR_CLUSTER_ON) {
        ClusterProc(md);
    }
    if (hsf->cenvNum != 0) {
        EnvelopeProc(hsf);
    }
    PPCSync();
    GXInvalidateVtxCache();
    md->attr |= HU3D_ATTR_MOT_EXEC;
}

/* every frame: ease into the pump pose while his pump turn is on and he is
 * in his idle (not in the middle of a laugh or the end pose), out of it
 * otherwise */
static void M420BowserPoseFrame(void)
{
    float w, m;

    if (!m420PoseOk) {
        return;
    }
    if (m420Pumping && m420BowserEndMot == -1 && m420BowserMotCur == M420_BMOT_IDLE) {
        m420PoseW += 1.0f / M420_POSE_IN;
        if (m420PoseW > 1.0f) {
            m420PoseW = 1.0f;
        }
    }
    else if (m420PoseW > 0.0f) {
        m420PoseW -= 1.0f / M420_POSE_OUT;
        if (m420PoseW < 0.0f) {
            m420PoseW = 0.0f;
        }
    }
    if (m420PoseW <= 0.0f) {
        return; /* the draw loop poses him as usual */
    }
    w = m420PoseW * m420PoseW * (3.0f - 2.0f * m420PoseW); /* ease in and out */
    m = 30.0f - Hu3DMotionTimeGet(M420PumpMdl());
    if (m < 0.0f) {
        m = 0.0f;
    }
    if (m > 30.0f) {
        m = 30.0f;
    }
    M420BowserPoseExec(m, w);
}

static void M420BowserCreate(M420DllPlayerStruct *p)
{
    void *data;
    s32 i;
    float s, c;

    m420BowserMdl = -1;
    for (i = 0; i < M420_BMOT_MAX; i++) {
        m420BowserMot[i] = -1;
    }
    data = M420BowserRead(DATA_MAKE_NUM(DATADIR_M433, 97));
    if (data == NULL) {
        return;
    }
    m420BowserMdl = Hu3DModelCreate(data);
    if (m420BowserMdl == -1) {
        return;
    }
    for (i = 0; i < M420_BMOT_MAX; i++) {
        data = M420BowserRead(m420BowserMotFile[i]);
        if (data != NULL) {
            m420BowserMot[i] = Hu3DJointMotion(m420BowserMdl, data);
        }
    }
    if (m420BowserMot[M420_BMOT_IDLE] != -1) {
        Hu3DMotionSet(m420BowserMdl, m420BowserMot[M420_BMOT_IDLE]);
        Hu3DModelAttrSet(m420BowserMdl, HU3D_MOTATTR_LOOP);
    }
    m420BowserMotCur = M420_BMOT_IDLE;
    m420BowserEndMot = -1;
    /* stand where the hidden pumper stands, a step back from the lever */
    s = sind(p->unk_1C.y);
    c = cosd(p->unk_1C.y);
    Hu3DModelPosSet(m420BowserMdl, p->unk_10.x - s * M420_BOWSER_BACK, p->unk_10.y, p->unk_10.z - c * M420_BOWSER_BACK);
    Hu3DModelRotSet(m420BowserMdl, p->unk_1C.x, p->unk_1C.y, p->unk_1C.z);
    Hu3DModelScaleSet(m420BowserMdl, M420_BOWSER_SCALE, M420_BOWSER_SCALE, M420_BOWSER_SCALE);
    Hu3DModelShadowSet(m420BowserMdl);
    m420HomePos.x = p->unk_10.x - s * M420_BOWSER_BACK;
    m420HomePos.y = p->unk_10.y;
    m420HomePos.z = p->unk_10.z - c * M420_BOWSER_BACK;
    m420Yaw = p->unk_1C.y;
    M420BowserPoseInit(); /* v17z77 */
    if (m420PoseOk) {
        /* the poses were solved for one spot, facing and size. It is a
         * little further back than his old spot and square to the bar; he
         * stands there from the start, so he never has to slide to it. If
         * the stage ever has him somewhere else entirely, keep the old pump. */
        float dx = M420_POSE_X - m420HomePos.x;
        float dy = M420_POSE_Y - m420HomePos.y;
        float dz = M420_POSE_Z - m420HomePos.z;

        OSReport("m420 Bowser: pump spot is %.1f %.1f %.1f from his old one\n", dx, dy, dz);
        if (dx * dx + dz * dz > 150.0f * 150.0f || dy > 30.0f || dy < -30.0f) {
            m420PoseOk = 0;
        }
        else {
            m420HomePos.x = M420_POSE_X;
            m420HomePos.y = M420_POSE_Y;
            m420HomePos.z = M420_POSE_Z;
            m420Yaw = M420_POSE_YAW;
            Hu3DModelPosSet(m420BowserMdl, m420HomePos.x, m420HomePos.y, m420HomePos.z);
            Hu3DModelRotSet(m420BowserMdl, 0.0f, m420Yaw, 0.0f);
            Hu3DModelScaleSet(m420BowserMdl, M420_POSE_SCALE, M420_POSE_SCALE, M420_POSE_SCALE);
        }
    }
}

/* every frame, from fn_1_355C: keeps the stand-in pumper hidden, puts on
 * the end-of-game pose and drops back to idle after a one-shot motion */
static void M420BowserFrameSub(M420DllPlayerStruct *p);

static void M420BowserFrame(M420DllPlayerStruct *p)
{
    Hu3DModelAttrSet(p->unk_AC, HU3D_ATTR_DISPOFF);
    if (m420BowserMdl == -1) {
        return;
    }
    M420BowserFrameSub(p);
    M420BowserPoseFrame(); /* v17z77: after this frame's motion changes */
}

static void M420BowserFrameSub(M420DllPlayerStruct *p)
{
    if ((p->unk_48 == 7 || p->unk_48 == 8) && m420BowserEndMot != p->unk_48) {
        m420BowserEndMot = p->unk_48;
        M420BowserMotion(p->unk_48 == 7 ? M420_BMOT_WIN : M420_BMOT_LOSE);
        return;
    }
    if (m420BowserEndMot != -1) {
        return; /* hold the final pose */
    }
    if (m420BowserMotCur == M420_BMOT_GRAB) {
        float t, f;

        if (!m420Pumping) {
            M420BowserMotion(M420_BMOT_IDLE);
            return;
        }
        if (m420GrabT < (s32)M420_GRAB_F) {
            m420GrabT++; /* still reaching out */
            return;
        }
        if (m420GrabT == (s32)M420_GRAB_F) {
            m420GrabT++;
            Hu3DModelAttrSet(m420BowserMdl, HU3D_MOTATTR_PAUSE); /* hands on the handles */
        }
        f = M420_GRAB_F;
        if (m420StrokeT > 0) {
            t = (float)(M420_STROKE_T - m420StrokeT) / M420_STROKE_T; /* 0 -> 1 */
            f += M420_STROKE * sind(180.0f * t);                       /* up, then back down */
            m420StrokeT--;
        }
        Hu3DMotionTimeSet(m420BowserMdl, f);
        return;
    }
    if (m420BowserMotCur != M420_BMOT_IDLE && Hu3DMotionEndCheck(m420BowserMdl)) {
        /* after a one-shot (the drained-pump grumble), grab the handles again */
        M420BowserMotion((m420Pumping && !m420PoseOk) ? M420_BMOT_GRAB : M420_BMOT_IDLE);
    }
}

/* a correct press: one up-and-down stroke on the handles */
static void M420BowserStroke(void)
{
    if (m420BowserMdl == -1 || m420PoseOk) {
        return; /* v17z77: his hands are on the handle and rise with it */
    }
    if (m420BowserMotCur != M420_BMOT_GRAB) {
        M420BowserMotion(M420_BMOT_GRAB); /* grab first; the stroke follows */
    }
    m420StrokeT = M420_STROKE_T;
}

/* every frame Bowser's side waits for a button: his controller, or the COM
 * when nobody is at it. Returns 1 for the COM. */
static s32 M420BowserIdle(M420DllPlayerStruct *p)
{
    BowserModePadUpdate();
    if (bowserPadBtn != 0) {
        m420Idle = 0;
    }
    else if (m420Idle < 1000) {
        m420Idle++;
    }
    /* v17z40 (Kyle): with a controller synced to the app the computer never plays Bowser */
    return !BowserModePadSynced();
}

static s32 M420FreeChar(void)
{
    s32 c, i, used;

    for (c = 0; c < 8; c++) {
        for (used = 0, i = 0; i < 4; i++) {
            if (GWPlayerCfg[i].character == c) {
                used = 1;
            }
        }
        if (!used) {
            return c;
        }
    }
    return 0;
}

typedef void (*M420DllUnkFunc)(M420DllPlayerStruct *);

typedef struct M420DllUnkStruct2 {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 unk_04;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s32 unk_10;
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
} M420DllUnkStruct2; /* size = 0x20 */

void fn_1_1F14(void);
void fn_1_1F54(M420DllPlayerStruct *arg0);
void fn_1_1F94(M420DllPlayerStruct *arg0);
void fn_1_200C(M420DllPlayerStruct *arg0);
void fn_1_20EC(M420DllPlayerStruct *arg0);
void fn_1_211C(M420DllPlayerStruct *arg0);
void fn_1_2174(M420DllPlayerStruct *arg0);
void fn_1_2260(M420DllPlayerStruct *arg0);
void fn_1_22CC(M420DllPlayerStruct *arg0);
void fn_1_276C(M420DllPlayerStruct *arg0);
void fn_1_2CE0(M420DllPlayerStruct *arg0);
void fn_1_2D7C(M420DllPlayerStruct *arg0);
void fn_1_2EA8(M420DllPlayerStruct *arg0);
void fn_1_3098(M420DllPlayerStruct *arg0);
void fn_1_326C(M420DllPlayerStruct *arg0);
void fn_1_3450(M420DllPlayerStruct *arg0);
s32 fn_1_34AC(M420DllPlayerStruct *arg0);
void fn_1_355C(M420DllPlayerStruct *arg0);
void fn_1_36E4(M420DllPlayerStruct *arg0);
void fn_1_374C(M420DllPlayerStruct *arg0);
void fn_1_378C(M420DllPlayerStruct *arg0);
void fn_1_3854(void);
void fn_1_3970(M420DllPlayerStruct *arg0);
void fn_1_3F94(M420DllPlayerStruct *arg0);
void fn_1_4294(M420DllPlayerStruct *arg0);
void fn_1_4574(M420DllPlayerStruct *arg0);
void fn_1_476C(M420DllPlayerStruct *arg0);

M420DllUnkStruct2 lbl_1_data_50[4] = {
    { 0x19, 0x01, 0x2A, 0x08, 0x2D, 0x10, 0x01, 0x01 },
    { 0x19, 0x01, 0x22, 0x06, 0x22, 0x0C, 0x01, 0x01 },
    { 0x19, 0x01, 0x1B, 0x05, 0x14, 0x0A, 0x01, 0x01 },
    { 0x19, 0x01, 0x14, 0x04, 0x0A, 0x08, 0x01, 0x01 },
};

static const s32 lbl_1_rodata_F8[8][0xB] = {
    {
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_MARIOMOT, 0x49),
        0x33001B,
    },
    {
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_LUIGIMOT, 0x49),
        0x33001C,
    },
    {
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_PEACHMOT, 0x49),
        0x33001D,
    },
    {
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_YOSHIMOT, 0x49),
        0x33001E,
    },
    {
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_WARIOMOT, 0x49),
        0x33001F,
    },
    {
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_DONKEYMOT, 0x49),
        0x330020,
    },
    {
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_DAISYMOT, 0x49),
        0x330021,
    },
    {
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x00),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x17),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x18),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x68),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x69),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x6A),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x35),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x6B),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x6E),
        DATA_MAKE_NUM(DATADIR_WALUIGIMOT, 0x49),
        0x330022,
    },
};
static const Vec lbl_1_rodata_258[4][2] = {
    { { -372.0f, 300.0f, -220.0f }, { 0.0f, 50.0f, 0.0f } },
    { { 435.0f, 300.0f, -260.0f }, { 0.0f, 140.0f, 0.0f } },
    { { 315.0f, 300.0f, -153.0f }, { 0.0f, 140.0f, 0.0f } },
    { { 195.0f, 300.0f, -46.0f }, { 0.0f, 140.0f, 0.0f } },
};
/* v17z29: 4 heroes in the same line, the last one at the same spot */
static const Vec m420Line[5][2] = {
    { { -372.0f, 300.0f, -220.0f }, { 0.0f, 50.0f, 0.0f } },
    { { 435.0f, 300.0f, -260.0f }, { 0.0f, 140.0f, 0.0f } },
    { { 355.0f, 300.0f, -188.7f }, { 0.0f, 140.0f, 0.0f } },
    { { 275.0f, 300.0f, -117.3f }, { 0.0f, 140.0f, 0.0f } },
    { { 195.0f, 300.0f, -46.0f }, { 0.0f, 140.0f, 0.0f } },
};
#define M420POS(slot) (m420Bowser ? m420Line[slot] : lbl_1_rodata_258[slot])

M420DllPlayerStruct *fn_1_1B8C(s32 arg0, s32 arg1)
{
    M420DllPlayerStruct *var_r31;
    s32 var_r30;

    var_r31 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M420DllPlayerStruct), MEMORY_DEFAULT_NUM);
    if (!var_r31) {
        OSReport("M420PlayerCreate ERROR...\n");
        return NULL;
    }
    var_r31->unk_04 = arg0;
    var_r31->unk_4C = arg1;
    if (arg0 == M420_BOWSER_PLAYER) {
        /* v17z29: Bowser's side, on a character no hero plays */
        var_r31->unk_08 = 3;
        var_r31->unk_00_field0 = 0;
        var_r31->unk_0A = M420FreeChar();
        var_r31->unk_0C = 0;
        m420Idle = 0;
    }
    else {
        var_r31->unk_08 = GWPlayerCfg[arg0].diff;
        var_r31->unk_00_field0 = GWPlayerCfg[arg0].iscom;
        var_r31->unk_0A = GWPlayerCfg[arg0].character;
        var_r31->unk_0C = GWPlayerCfg[arg0].pad_idx;
    }
    var_r31->unk_10 = M420POS(arg1)[0];
    var_r31->unk_1C = M420POS(arg1)[1];
    var_r31->unk_48 = 0;
    var_r31->unk_50 = 0;
    var_r31->unk_00_field2 = 0;
    var_r31->unk_00_field1 = 0;
    var_r31->unk_E8 = NULL;
    for (var_r30 = 0; var_r30 < 0xA; var_r30++) {
        var_r31->unk_84[var_r30] = 7;
    }
    fn_1_1F54(var_r31);
    fn_1_1F94(var_r31);

    switch (arg1) {
        case 0:
            if (var_r31->unk_0A == 5) {
                CharMotionSet(var_r31->unk_0A, var_r31->unk_AE[0xA]);
                Hu3DMotionStartEndSet(var_r31->unk_AC, 0.0f, 1.0f);
                Hu3DMotionTimeSet(var_r31->unk_AC, 0.0f);
            }
            else {
                CharMotionSet(var_r31->unk_0A, var_r31->unk_AE[0]);
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            var_r31->unk_1C.y = 0.0f;
            CharMotionSet(var_r31->unk_0A, var_r31->unk_AE[0]);
            break;
        default:
            break;
    }

    CharMotionDataClose(var_r31->unk_0A);
    if (arg0 == M420_BOWSER_PLAYER) {
        M420BowserCreate(var_r31);
        if (m420BowserMdl != -1) {
            Hu3DModelAttrSet(var_r31->unk_AC, HU3D_ATTR_DISPOFF);
        }
    }
    fn_1_200C(var_r31);
    var_r31->unk_40 = HuPrcChildCreate(fn_1_1F14, 0x64, 0x5000, 0, lbl_1_bss_4);
    var_r31->unk_40->user_data = var_r31;
    return var_r31;
}

void fn_1_1E14(M420DllPlayerStruct *arg0)
{
    fn_1_2174(arg0);
    fn_1_211C(arg0);
    fn_1_20EC(arg0);
    HuPrcKill(arg0->unk_40);
    HuMemDirectFree(arg0);
}

void fn_1_1E64(M420DllPlayerStruct *arg0, s32 arg1, s32 arg2)
{
    if (arg0->unk_04 >= 4) {
        return; /* v17z29: Bowser has no rumble */
    }
    switch (arg1) {
        case 0:
            omVibrate(arg0->unk_04, arg2, 6, 6);
            break;
        case 1:
            omVibrate(arg0->unk_04, arg2, 4, 2);
            break;
        case 2:
            omVibrate(arg0->unk_04, arg2, 0xC, 0);
            break;
    }
}

M420DllUnkFunc lbl_1_data_EC[0xC] = {
    fn_1_2260,
    fn_1_22CC,
    fn_1_2D7C,
    fn_1_276C,
    fn_1_2CE0,
    fn_1_2EA8,
    fn_1_2260,
    fn_1_4574,
    fn_1_476C,
    fn_1_3F94,
    fn_1_4294,
    fn_1_3970,
};

void fn_1_1F14(void)
{
    M420DllPlayerStruct *var_r31 = HuPrcCurrentGet()->user_data;
    while (TRUE) {
        lbl_1_data_EC[var_r31->unk_48](var_r31);
    }
}

void fn_1_1F54(M420DllPlayerStruct *arg0)
{
    arg0->unk_AC = CharModelCreate(arg0->unk_0A, 2);
    Hu3DModelShadowSet(arg0->unk_AC);
}

void fn_1_1F94(M420DllPlayerStruct *arg0)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        arg0->unk_AE[var_r31] = CharMotionCreate(arg0->unk_0A, lbl_1_rodata_F8[arg0->unk_0A][var_r31]);
    }
}

void fn_1_200C(M420DllPlayerStruct *arg0)
{
    s32 var_r30;

    for (var_r30 = 0; var_r30 <= 9; var_r30++) {
        arg0->unk_C4[var_r30] = espEntry(0x330018, 0, 0);
        espDispOff(arg0->unk_C4[var_r30]);
    }
    switch (arg0->unk_4C) {
        case 0:
            arg0->unk_D8 = espEntry(0x330019, 1, 0);
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            arg0->unk_D8 = espEntry(0x33001A, 1, 0);
            break;
        default:
            break;
    }
    espDispOff(arg0->unk_D8);
    espTPLvlSet(arg0->unk_D8, 0.8f);
}

void fn_1_20EC(M420DllPlayerStruct *arg0)
{
    CharModelKill(arg0->unk_0A);
}

void fn_1_211C(M420DllPlayerStruct *arg0)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        CharMotionKill(arg0->unk_0A, arg0->unk_AE[var_r31]);
    }
}

void fn_1_2174(M420DllPlayerStruct *arg0)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 0xB; var_r31++) {
        espKill(arg0->unk_C4[var_r31]);
    }
}

void fn_1_21C8(M420DllPlayerStruct *arg0, Vec *arg1, s32 arg2, s32 arg3)
{
    arg0->unk_34 = *arg1;
    arg0->unk_28 = arg0->unk_1C;
    arg0->unk_DC = 0.0f;
    arg0->unk_E0 = 1.0f / arg2;
    arg0->unk_E4 = arg3;
    arg0->unk_00_field2 = 1;
}

void fn_1_2260(M420DllPlayerStruct *arg0)
{
    s32 var_r30;
    s32 var_r29;

    while (TRUE) {
        for (var_r30 = 0; var_r30 < 1; var_r30++) {
            fn_1_355C(arg0);
            var_r29 = arg0->unk_48;
            HuPrcVSleep();
            if (arg0->unk_48 != var_r29) {
                return;
            }
        }
    }
}

#define WAITMODECHG(player, maxTime)                                                                                                                 \
    do {                                                                                                                                             \
        s32 time;                                                                                                                                    \
        s32 mode;                                                                                                                                    \
        for (time = 0; time < maxTime; time++) {                                                                                                     \
            fn_1_355C(arg0);                                                                                                                         \
            mode = arg0->unk_48;                                                                                                                     \
            HuPrcVSleep();                                                                                                                           \
            if (arg0->unk_48 != mode) {                                                                                                              \
                return;                                                                                                                              \
            }                                                                                                                                        \
        }                                                                                                                                            \
    } while (0)

void fn_1_22CC(M420DllPlayerStruct *arg0)
{
    float var_f31;
    float var_f30;
    M420DllUnkStruct2 *var_r30;
    s32 var_r29;
    s32 var_r28;

    var_r30 = &lbl_1_data_50[arg0->unk_08];
    fn_1_3098(arg0);
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[8], 0.0f, 10.0f, 0x40000001);
    if (arg0->unk_04 == M420_BOWSER_PLAYER) {
        m420Pumping = 1; /* v17z43: reach out and grab the handles */
        M420BowserMotion(m420PoseOk ? M420_BMOT_IDLE : M420_BMOT_GRAB);
    }
    arg0->unk_50 = 0;
    arg0->unk_58 = var_r30->unk_00 + (fn_1_8944() % var_r30->unk_04);

    while (arg0->unk_50 < M420Presses(0)) {
        fn_1_326C(arg0);
        do {
            if (arg0->unk_04 == M420_BOWSER_PLAYER) {
                arg0->unk_00_field0 = M420BowserIdle(arg0);
            }
            if (arg0->unk_00_field0 == 0) {
                var_r29 = fn_1_34AC(arg0);
            }
            else if (arg0->unk_58 > 0) {
                arg0->unk_58--;
                var_r29 = 0;
            }
            else if ((fn_1_8944() % 30) != 0) {
                var_r29 = 1;
                arg0->unk_58 = (var_r30->unk_08 - (var_r30->unk_0C / 2)) + (fn_1_8944() % var_r30->unk_0C);
            }
            else {
                var_r29 = 2;
                arg0->unk_58 = (var_r30->unk_08 - (var_r30->unk_0C / 2)) + (fn_1_8944() % var_r30->unk_0C);
            }
            switch (var_r29) {
                case 0:
                    WAITMODECHG(arg0, 1);
                    break;
                case 1:
                    var_f31 = (30.0f / M420Presses(0)) * arg0->unk_50;
                    var_f30 = (30.0f / M420Presses(0)) + var_f31;
                    CharMotionSet(arg0->unk_0A, arg0->unk_AE[5]);
                    Hu3DMotionStartEndSet(arg0->unk_AC, var_f31, var_f30);
                    Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
                    Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
                    Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_LOOP);
                    Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_REV);
                    arg0->unk_5C[arg0->unk_50++] = 1;
                    HuAudFXPlay(0x5F4);
                    if (arg0->unk_04 == M420_BOWSER_PLAYER) {
                        M420BowserStroke(); /* v17z43: arms up and down on the handles */
                    }
                    /* v17z29: the pump has 6 steps; Bowser's 8 presses share them */
                    if (!m420Bowser) {
                        fn_1_60F0();
                    }
                    else {
                        M420PumpLift(arg0->unk_50, M420_BOWSER_PRESSES); /* v17z69: up a bit on every press */
                    }
                    WAITMODECHG(arg0, 5);
                    break;
                case 2:
                    if (arg0->unk_50 <= 0) {
                        WAITMODECHG(arg0, 1);
                    }
                    else {
                        Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_LOOP);
                        Hu3DModelAttrSet(arg0->unk_AC, HU3D_MOTATTR_REV);
                        if (arg0->unk_04 == M420_BOWSER_PLAYER) {
                            /* v17z69: wrong button, the pump drains: his hands
                             * ride the handle back down, and he grumbles */
                            if (m420PoseOk) {
                                HuAudFXPlay(0x3B);
                            }
                            else {
                                M420BowserMotion(M420_BMOT_SLIP);
                            }
                        }
                        fn_1_63EC();
                        while (!Hu3DMotionEndCheck(arg0->unk_AC))
                            WAITMODECHG(arg0, 1);
                        for (var_r28 = 0; var_r28 < 0xA; var_r28++) {
                            arg0->unk_5C[var_r28] = 0;
                        }
                        arg0->unk_50 = 0;
                        var_f31 = 0.0f;
                        var_f30 = 0.0f;
                        CharMotionSet(arg0->unk_0A, arg0->unk_AE[5]);
                        Hu3DMotionStartEndSet(arg0->unk_AC, var_f31, var_f30);
                        Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
                        Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_LOOP);
                    }
                    break;
                default:
                    break;
            }
        } while (var_r29 == 0);
    }
    fn_1_326C(arg0);
    WAITMODECHG(arg0, 5);
    fn_1_3450(arg0);
    if (arg0->unk_04 == M420_BOWSER_PLAYER && !m420PoseOk) {
        m420Pumping = 0;
        M420BowserMotion(M420_BMOT_TAUNT); /* v17z42: the pump is full, soak 'em! */
    }
    /* v17z69: with his hands on the handles he holds on and pushes it down
     * (fn_1_2D7C), and laughs once it's down */
    arg0->unk_48 = 2;
}

void fn_1_276C(M420DllPlayerStruct *arg0)
{
    float var_f31;
    float var_f30;

    s32 var_r30;
    M420DllUnkStruct2 *var_r29;
    s32 var_r28;
    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;
    s32 var_r23;
    s32 var_r22;
    s32 var_r21;
    s32 var_r20;
    s32 var_r19;
    s32 var_r18;
    s32 var_r17;

    var_r29 = &lbl_1_data_50[arg0->unk_08];
    if (M420Role(arg0->unk_4C) == 1) {
        HuAudFXPlay(0x5F1);
        fn_1_669C(1);
        fn_1_6554();
        WAITMODECHG(arg0, 15);
        CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[7], 0.0f, 6.0f, 0);
        WAITMODECHG(arg0, 6);
        fn_1_669C(0);
        fn_1_36E4(arg0);
        HuAudFXPlay(0x5F2);
    }
    fn_1_3098(arg0);
    arg0->unk_50 = 0;
    arg0->unk_58 = var_r29->unk_10 + (fn_1_8944() % var_r29->unk_14);
    while (arg0->unk_50 < 1) {
        fn_1_326C(arg0);
        do {
            if (arg0->unk_00_field0 == 0) {
                var_r30 = fn_1_34AC(arg0);
            }
            else if (arg0->unk_58 > 0) {
                arg0->unk_58--;
                var_r30 = 0;
            }
            else if (fn_1_8944() % 30) {
                var_r30 = 1;
            }
            else {
                var_r30 = 2;
            }
            switch (var_r30) {
                case 0:
                    WAITMODECHG(arg0, 1);
                    break;

                case 1:
                    if (M420Role(arg0->unk_4C) != 1) {
                        CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[7], 0.0f, 6.0f, 0);
                        WAITMODECHG(arg0, 6);
                        fn_1_374C(arg0->unk_E8);
                        fn_1_36E4(arg0);
                        HuAudFXPlay(0x5F2);
                    }
                    arg0->unk_5C[arg0->unk_50++] = 1;
                    switch (M420Role(arg0->unk_4C)) {
                        case 1:
                        case 2:
                            var_f31 = 0.0f;
                            var_f30 = 34.0f;
                            CharMotionSet(arg0->unk_0A, arg0->unk_AE[4]);
                            Hu3DMotionStartEndSet(arg0->unk_AC, var_f31, var_f30);
                            Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
                            Hu3DMotionSpeedSet(arg0->unk_AC, 2.0f);
                            break;

                        case 3:
                            arg0->unk_48 = 5;
                            return;
                    }
                    break;

                case 2:
                    switch (M420Role(arg0->unk_4C)) {
                        case 1:
                            var_f31 = 0.0f;
                            var_f30 = 10.0f;
                            CharMotionSet(arg0->unk_0A, arg0->unk_AE[4]);
                            Hu3DMotionStartEndSet(arg0->unk_AC, var_f31, var_f30);
                            Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
                            Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
                            WAITMODECHG(arg0, 30);
                            var_f31 = 60.0f;
                            var_f30 = 70.0f;
                            CharMotionSet(arg0->unk_0A, arg0->unk_AE[4]);
                            Hu3DMotionStartEndSet(arg0->unk_AC, var_f31, var_f30);
                            Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
                            Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
                            WAITMODECHG(arg0, 30);
                            break;

                        case 2:
                        case 3:
                            CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[9], 0.0f, 2.0f, 0);
                            WAITMODECHG(arg0, 60);
                            CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 8.0f, 0);
                            break;
                    }
                    break;
            }
        } while (var_r30 == 0);
    }
    fn_1_326C(arg0);
    WAITMODECHG(arg0, 18);
    fn_1_3450(arg0);
    arg0->unk_48 = 6;
}

void fn_1_2CE0(M420DllPlayerStruct *arg0)
{
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 30.0f, 0x40000001);

    WAITMODECHG(arg0, 35);
    arg0->unk_48 = 0;
}

void fn_1_2D7C(M420DllPlayerStruct *arg0)
{
    float var_f31;
    float var_f30;
    s32 var_r30;
    s32 var_r29;

    var_f30 = 0.0f;
    var_f31 = 30.0f;
    Hu3DMotionStartEndSet(arg0->unk_AC, var_f30, var_f31);
    Hu3DMotionTimeSet(arg0->unk_AC, var_f31);
    Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(arg0->unk_AC, HU3D_MOTATTR_REV);
    HuAudFXPlay(0x5F6);
    fn_1_6268();
    fn_1_5AA8(0, 22.5f);
    fn_1_1E64(arg0, 1, 0x1E);
    // fn_1_2260?
    for (var_r30 = 0; var_r30 < 0x1E; var_r30++) {
        fn_1_355C(arg0);
        var_r29 = arg0->unk_48;
        HuPrcVSleep();
        if (arg0->unk_48 != var_r29) {
            return;
        }
    }
    if (arg0->unk_04 == M420_BOWSER_PLAYER && m420Pumping) {
        m420Pumping = 0; /* v17z69: handle's down, hands off, soak 'em! */
        M420BowserMotion(M420_BMOT_TAUNT);
    }
    arg0->unk_48 = 0;
}

void fn_1_2EA8(M420DllPlayerStruct *arg0)
{
    s16 var_r30;

    fn_1_326C(arg0);
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[3], 0.0f, 1.0f, 0);
    var_r30 = fn_1_6660();

    Hu3DModelAttrReset(var_r30, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(var_r30, 0.0f);
    {
        s32 var_r30;
        s32 var_r29;
        for (var_r30 = 0; var_r30 < 24; var_r30++) {
            fn_1_355C(arg0);
            var_r29 = arg0->unk_48;
            HuPrcVSleep();
            if (arg0->unk_48 != var_r29) {
                return;
            }
        }
    }
    HuAudFXPlay(0x5F7);
    fn_1_636C();
    fn_1_1E64(arg0, 1, 0x1E);
    Hu3DModelAttrSet(var_r30, HU3D_MOTATTR_PAUSE);
    fn_1_5AA8(1, 22.5f);
    {
        s32 var_r30;
        s32 var_r29;
        for (var_r30 = 0; var_r30 < 20; var_r30++) {
            fn_1_355C(arg0);
            var_r29 = arg0->unk_48;
            HuPrcVSleep();
            if (arg0->unk_48 != var_r29) {
                return;
            }
        }
    }
    HuAudFXPlay(0x5F8);
    fn_1_3450(arg0);
    fn_1_378C(arg0);
    {
        s32 var_r30;
        s32 var_r29;
        for (var_r30 = 0; var_r30 < 20; var_r30++) {
            fn_1_355C(arg0);
            var_r29 = arg0->unk_48;
            HuPrcVSleep();
            if (arg0->unk_48 != var_r29) {
                return;
            }
        }
    }
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 30.0f, 0x40000001);
    {
        s32 var_r30;
        s32 var_r29;
        for (var_r30 = 0; var_r30 < 25; var_r30++) {
            fn_1_355C(arg0);
            var_r29 = arg0->unk_48;
            HuPrcVSleep();
            if (arg0->unk_48 != var_r29) {
                return;
            }
        }
    }
    arg0->unk_48 = 6;
}

void fn_1_3098(M420DllPlayerStruct *arg0)
{
    s32 var_r30;
    s32 var_r29;
    s32 var_r28;

    for (var_r30 = 0; var_r30 < 0xA; var_r30++) {
        arg0->unk_5C[var_r30] = 0;
    }
    arg0->unk_50 = 0;
    switch (arg0->unk_4C) {
        case 0:
            for (var_r29 = 0; var_r29 < M420Presses(0);) {
                arg0->unk_84[var_r29] = fn_1_8944() % 7;
                if (arg0->unk_84[var_r29] == 6) {
                    arg0->unk_84[var_r29] = 0;
                }
                if ((var_r29 <= 0) || (arg0->unk_84[var_r29] != arg0->unk_84[var_r29 - 1])) {
                    for (var_r30 = 0, var_r28 = 0; var_r30 < var_r29; var_r30++) {
                        if (arg0->unk_84[var_r29] == arg0->unk_84[var_r30]) {
                            var_r28++;
                        }
                    }
                    if (var_r28 < 2) {
                        var_r29++;
                    }
                }
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            for (var_r30 = 0; var_r30 < 0xA; var_r30++) {
                arg0->unk_84[1] = arg0->unk_84[0];
                arg0->unk_84[0] = fn_1_8944() % 7;
                if (arg0->unk_84[0] == 6) {
                    arg0->unk_84[0] = 0;
                }
                if (arg0->unk_84[0] != arg0->unk_84[1]) {
                    break;
                }
            }
            break;
        default:
            break;
    }
}

static const s32 lbl_1_rodata_2F8[4] = { 6, 1, 1, 1 };

void fn_1_326C(M420DllPlayerStruct *arg0)
{
    Vec sp14;
    Vec sp8;

    s32 var_r30;
    s16 var_r29;
    s32 var_r28;
    s32 var_r26;

    sp14 = arg0->unk_10;
    sp14.y += 300.0f;
    Hu3D3Dto2D(&sp14, 1, &sp8);

    var_r26 = arg0->unk_4C == 0 ? -6 : 0;
    var_r28 = M420Presses(arg0->unk_4C);
    if (m420Bowser && arg0->unk_4C == 0) {
        /* v17z91: wider cloud, and the row kept on the screen */
        if (sp8.x - (var_r28 / 2) * 0x1E < M420_PROMPT_LEFT) {
            sp8.x = M420_PROMPT_LEFT + (var_r28 / 2) * 0x1E;
        }
        var_r26 = -8; /* the middle of 8 buttons */
        espScaleSet(arg0->unk_D8, M420_CLOUD_WIDE, 1.0f);
    }
    espPosSet(arg0->unk_D8, sp8.x + var_r26, 6.0f + sp8.y);
    espDispOn(arg0->unk_D8);
    sp8.x -= (var_r28 / 2) * 0x1E;
    for (var_r30 = 0; var_r30 < var_r28; var_r30++) {
        var_r29 = arg0->unk_C4[var_r30];
        if (arg0->unk_5C[var_r30] != 0) {
            espBankSet(var_r29, arg0->unk_84[var_r30] + 7);
        }
        else {
            espBankSet(var_r29, arg0->unk_84[var_r30]);
        }
        espPosSet(var_r29, sp8.x + var_r30 * 0x20, sp8.y);
        espDispOn(var_r29);
    }
}

void fn_1_3450(M420DllPlayerStruct *arg0)
{
    s32 var_r31;

    for (var_r31 = 0; var_r31 < 0xA; var_r31++) {
        espDispOff(arg0->unk_C4[var_r31]);
    }
    espDispOff(arg0->unk_D8);
}

static const s32 lbl_1_rodata_30C[7] = { 0x100, 0x200, 0x40, 0x20, 0x800, 0x400, 0x10 };

s32 fn_1_34AC(M420DllPlayerStruct *arg0)
{
    s32 var_r31;
    u16 var_r30;
    u16 var_r29;

    var_r31 = 0;
    var_r30 = HuPadBtnDown[arg0->unk_0C] & 0xF60;
    if (arg0->unk_04 == M420_BOWSER_PLAYER) {
        var_r30 = bowserPadBtnDown & 0xF60; /* v17z29: Bowser's controller */
    }
    var_r29 = lbl_1_rodata_30C[arg0->unk_84[arg0->unk_50]];
    if (var_r30 != 0) {
        var_r31 = 2;
    }
    if (((var_r30 & var_r29) != 0) && ((var_r30 & ~var_r29) == 0)) {
        var_r31 = 1;
    }
    return var_r31;
}

void fn_1_355C(M420DllPlayerStruct *arg0)
{
    float var_f31;

    arg0 = HuPrcCurrentGet()->user_data;
    Hu3DModelPosSet(arg0->unk_AC, arg0->unk_10.x, arg0->unk_10.y, arg0->unk_10.z);
    if (arg0->unk_04 == M420_BOWSER_PLAYER) {
        M420BowserFrame(arg0); /* v17z42 */
    }
    if (arg0->unk_00_field2) {
        switch (arg0->unk_E4) {
            case 0:
                var_f31 = arg0->unk_DC;
                break;
            case 1:
                var_f31 = sind((90.0f * arg0->unk_DC));
                var_f31 *= var_f31;
                break;
        }
        arg0->unk_1C.x = arg0->unk_28.x + (var_f31 * (arg0->unk_34.x - arg0->unk_28.x));
        arg0->unk_1C.y = arg0->unk_28.y + (var_f31 * (arg0->unk_34.y - arg0->unk_28.y));
        arg0->unk_1C.z = arg0->unk_28.z + (var_f31 * (arg0->unk_34.z - arg0->unk_28.z));
        if ((arg0->unk_DC += arg0->unk_E0) >= 1.0f) {
            arg0->unk_1C = arg0->unk_34;
            arg0->unk_00_field2 = 0;
        }
    }
    Hu3DModelRotSet(arg0->unk_AC, arg0->unk_1C.x, arg0->unk_1C.y, arg0->unk_1C.z);
}

void fn_1_36E4(M420DllPlayerStruct *arg0)
{
    Hu3DModelHookSet(arg0->unk_AC, "test11_tex_we-itemhook-r", fn_1_6660());
    arg0->unk_00_field1 = 1;
    fn_1_1E64(arg0, 1, 0x14);
}

void fn_1_374C(M420DllPlayerStruct *arg0)
{
    Hu3DModelHookReset(arg0->unk_AC);
    arg0->unk_00_field1 = 0;
}

void fn_1_378C(M420DllPlayerStruct *arg0)
{
    Mtx sp20;
    Vec sp14;
    Vec sp8;

    if (arg0->unk_00_field1) {
        Hu3DModelObjMtxGet(arg0->unk_AC, "test11_tex_we-itemhook-r", sp20);
        Hu3DModelHookObjReset(arg0->unk_AC, "test11_tex_we-itemhook-r");
        Hu3DMtxTransGet(sp20, &sp14);
        Hu3DMtxRotGet(sp20, &sp8);
        Hu3DModelPosSetV(fn_1_6660(), &sp14);
        Hu3DModelRotSetV(fn_1_6660(), &sp8);
    }
    HuPrcChildCreate(fn_1_3854, 0x64, 0x2000, 0, lbl_1_bss_4);
    arg0->unk_00_field1 = 0;
}

char lbl_1_data_135[1] = { 0 };

void fn_1_3854(void)
{
    Mtx sp2C;
    Vec sp20;
    Vec sp14;
    Vec sp8;

    float var_f31;
    s16 var_r31;

    var_r31 = fn_1_6660();
    Hu3DModelObjMtxGet(var_r31, lbl_1_data_135, sp2C);
    Hu3DMtxRotGet(sp2C, &sp8);
    Hu3DMtxTransGet(sp2C, &sp20);
    var_f31 = 0.0f;

    while (var_f31 < 1.0f) {
        sp14.x = cosd((90.0f * var_f31));
        sp14.y = sp14.z = sp14.x;
        Hu3DModelScaleSet(var_r31, sp14.x, sp14.y, sp14.z);
        var_f31 += 0.05f;
        HuPrcVSleep();
    }
    fn_1_6728();
    sp14.x = sp14.y = sp14.z = 1.0f;
    Hu3DModelScaleSet(var_r31, sp14.x, sp14.y, sp14.z);
    HuPrcEnd();
    while (TRUE) {
        HuPrcVSleep();
    }
}

void fn_1_3970(M420DllPlayerStruct *arg0)
{
    Vec sp38;

    s32 var_r27;
    s32 var_r26;
    s32 var_r25;
    s32 var_r24;

    if (arg0->unk_00_field1) {
        fn_1_378C(arg0);
    }
    else if (M420Role(arg0->unk_4C) == 1) {
        fn_1_378C(arg0);
    }
    fn_1_3450(arg0);
    if (arg0->unk_4C == 0) {
        Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(arg0->unk_AC, HU3D_MOTATTR_LOOP);
        Hu3DModelAttrSet(arg0->unk_AC, HU3D_MOTATTR_REV);
        fn_1_63EC();
        CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[6], 0.0f, 32.0f, 0);
        Hu3DMotionShiftStartEndSet(arg0->unk_AC, 0.0f, 59.0f);
        sp38 = arg0->unk_1C;
        sp38.y = 0.0f;
        fn_1_21C8(arg0, &sp38, 60, 1);
    }
    for (var_r27 = 0; var_r27 < 0x3C; var_r27++) {
        fn_1_355C(arg0);
        var_r25 = arg0->unk_48;
        HuPrcVSleep();
        if (arg0->unk_48 != var_r25) {
            return;
        }
    }
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 16.0f, 0);
    for (var_r26 = 0; var_r26 < 0x3C; var_r26++) {
        fn_1_355C(arg0);
        var_r24 = arg0->unk_48;
        HuPrcVSleep();
        if (arg0->unk_48 != var_r24) {
            return;
        }
    }
    arg0->unk_48 = 0;
}

void fn_1_3F94(M420DllPlayerStruct *arg0)
{
    Vec sp8;
    s32 var_r29;
    s32 var_r28;

    if (arg0->unk_4C != 0) {
        CharMotionSet(arg0->unk_0A, arg0->unk_AE[6]);
        Hu3DMotionStartEndSet(arg0->unk_AC, 60.0f, 119.0f);
        Hu3DMotionTimeSet(arg0->unk_AC, 60.0f);
        sp8 = arg0->unk_1C;
        sp8.y = M420POS(arg0->unk_4C)[1].y;
        fn_1_21C8(arg0, &sp8, 60, 1);
        while (arg0->unk_00_field2 != 0) {
            for (var_r28 = 0; var_r28 < 1; var_r28++) {
                fn_1_355C(arg0);
                var_r29 = arg0->unk_48;
                HuPrcVSleep();
                if (arg0->unk_48 != var_r29) {
                    return;
                }
            }
        }
        CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 4.0f, 0);
    }
    arg0->unk_48 = 0;
}

void fn_1_4294(M420DllPlayerStruct *arg0)
{
    Vec sp8;
    s32 var_r29;
    s32 var_r28;

    if (arg0->unk_4C != 0) {
        CharMotionSet(arg0->unk_0A, arg0->unk_AE[6]);
        Hu3DMotionStartEndSet(arg0->unk_AC, 0.0f, 59.0f);
        sp8 = arg0->unk_1C;
        sp8.y = 0.0f;
        fn_1_21C8(arg0, &sp8, 60, 1);
        while (arg0->unk_00_field2 != 0) {
            for (var_r28 = 0; var_r28 < 1; var_r28++) {
                fn_1_355C(arg0);
                var_r29 = arg0->unk_48;
                HuPrcVSleep();
                if (arg0->unk_48 != var_r29) {
                    return;
                }
            }
        }
        CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[0], 0.0f, 8.0f, 0);
    }
    arg0->unk_48 = 0;
}

void fn_1_4574(M420DllPlayerStruct *arg0)
{
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[1], 0.0f, 4.0f, 0);
    fn_1_2260(arg0);
}

void fn_1_476C(M420DllPlayerStruct *arg0)
{
    CharMotionShiftSet(arg0->unk_0A, arg0->unk_AE[2], 0.0f, 4.0f, 0);
    fn_1_2260(arg0);
}
