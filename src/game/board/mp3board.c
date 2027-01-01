#include "game/board/ally.h"
#include "game/board/era_rules.h"
/* Mario Party 3 boards in Mario Party 4 (Kyle 2026-12-16): picture, camera, spaces and walking rules.
 * See include/game/board/mp3board.h. */
#include "game/board/mp3board.h"
#include "game/board/mpsboard.h" /* Mario Party Superstars boards */
#include "game/board/item2.h"
#include "game/board/item3.h"
#include "game/board/orb.h"
#include "game/board/main.h"
#include "game/board/space.h"
#include "game/board/player.h"
#include "game/board/audio.h"
#include "game/board/model.h"
#include "game/audio.h"
#include "game/gamework_data.h"
#include "game/data.h"
#include "game/memory.h"
#include "game/hsfman.h"
#include "game/hsfex.h"
#include "game/hu3dmp7.h"
#include "game/object.h"
#include "game/process.h"
#include "game/flag.h"
#include "game/disp.h"
#include "game/wipe.h"
#include "ext_math.h"
#include "dolphin/os.h"
#include "string.h"

/* picture size and camera are the board's (Kyle 12-20, MP3 tutorial board: 896 x 672, eye (0, 2100, 2100) board units;
   same 'CAM1' file 4 as the MP1 boards thread's engine change, whose code this is); Mario Party 3's six boards keep
   the defaults */
#define MP3_PIC_W (mp3View.picW)
#define MP3_PIC_H (mp3View.picH)
#define MP3_FOV (mp3View.fov)
#define MP3_EYE 15000.0f        /* Mario Party 3: (0, 3000, 3000) board units x 5 */
#define MP3_NEAR (mp3View.picNear) /* 100 / 40000 for Mario Party 3's camera, from the eye distance for a far one */
#define MP3_FAR (mp3View.picFar)
#define MP3_SPACE_MAX 256
#define MP3_LINK_SPECIAL 0x06000000 /* star host / entry nodes: never a way to walk (player.c ExecJunction) */
#define MP3_ZOOM_FULL 12640.0f   /* board camera view 4 (whole board) */
#define MP3_ZOOM_NORMAL 3200.0f

typedef struct {
    BOOL on;
    const Mp3BoardDef *def;
    void *picData;
    void *iconData;
    u8 *typeData;
    GXTexObj picTex[16];
    s32 picCols, picRows; /* v17z408: 2 x 2 RGB565 tiles ('MP3B'), or up to 16 CMPR tiles of an HD picture ('MP3C') */
    GXTexObj iconTex;
    OMOBJ *obj;
    float zoomForce;
    float zoomCur;     /* MBCameraZoom (D_80101250): 1.0 turn start, 1.3 dice and walking, 1.6 events */
    float zoomTarget;  /* MBCameraZoomMotStart's goal */
    s32 zoomTick;      /* Mario Party 3 runs at 30 frames a second: its zoom steps every second frame */
    BOOL spaceOff;     /* MBMasuDispOff (Chilly Waters' lake: until the next turn) */
    GXTexObj ovlTex;   /* a 2D picture over the board picture (I4, coloured): Chilly Waters' cracking ice */
    BOOL ovlOn;
    float ovlX, ovlY, ovlW, ovlH; /* picture pixels: top left and size */
    GXColor ovlColor;
    float scale;       /* screen pixels per picture pixel */
    float vx, vy;      /* screen position of picture pixel (0, 0) */
    float qx, qy;      /* quake */
    BOOL sceneOn;      /* a scene of its own (MP3's Bowser event hall): its picture fills the screen, fixed camera */
    GXTexObj sceneTex;
    float sceneFov, sceneNear, sceneFar;
    Vec sceneEye, sceneLook;
    float picW, picH, fov; /* the picture's size in pixels and its camera's vertical field of view */
    Vec eye, look;         /* the picture's camera (MP4 units, up = y) */
    float picNear, picFar; /* its clip planes */
    Vec camX, camY, camZ;  /* its basis: right, up, forward (from eye to look) */
    BOOL cerOn;        /* Kyle 12-20: the start / last-five-turns ceremony is on the board's ceremony picture */
    s32 cerKind;
    void *cerPic;
    BOOL mapOn;        /* Kyle 12-20: the overhead map view shows MP3's own board map (file MP3_FILE_MAP) */
    void *mapPic;
    GXTexObj mapTex;
    s32 spaceNum;
    u16 linkNum[MP3_SPACE_MAX];
    u16 link[MP3_SPACE_MAX][BOARD_SPACE_LINKMAX];
} Mp3View;

static Mp3View mp3View;

/* the space the player stepped from, kept with the game (board_data 0-3 of the board slot, + 1) */
#define MP3_BACK(player) (GWSystem.board_data[(player) & 3])

BOOL Mp3ViewOn(void)
{
    return mp3View.on;
}

s32 Mp3SpaceTypeGet(s32 space)
{
    if (!mp3View.on || mp3View.typeData == NULL || space <= 0 || space > mp3View.spaceNum) {
        return MP3_SPACE_NONE;
    }
    return mp3View.typeData[space - 1];
}

/* MBMasuTypeSet: a board changes a space's MP3 type (its icon); Waluigi's Island's colour-changing spaces */
void Mp3SpaceTypeSet(s32 space, s32 type)
{
    if (!mp3View.on || mp3View.typeData == NULL || space <= 0 || space > mp3View.spaceNum) {
        return;
    }
    mp3View.typeData[space - 1] = (u8)type;
}

void Mp3ViewZoomSet(float zoom)
{
    mp3View.zoomForce = zoom;
}

/* MBCameraZoomMotStart: ease to zoom, a quarter of the way each Mario Party 3 frame (at least 0.005) */
void Mp3ViewZoomMotStart(float zoom)
{
    mp3View.zoomTarget = zoom;
}

/* MBCameraZoomSet: at once */
void Mp3ViewZoomCurSet(float zoom)
{
    mp3View.zoomCur = mp3View.zoomTarget = zoom;
}

BOOL Mp3ViewZoomMotDone(void)
{
    return mp3View.zoomCur == mp3View.zoomTarget;
}

/* MBCameraZoomMotStart + HuPrcChildWait */
void Mp3ViewZoomMotWait(float zoom)
{
    Mp3ViewZoomMotStart(zoom);
    while (mp3View.on && !Mp3ViewZoomMotDone()) {
        HuPrcVSleep();
    }
}

static void ZoomUpdate(void)
{
    float diff, step;

    if ((mp3View.zoomTick++ & 1) || mp3View.zoomCur == mp3View.zoomTarget) {
        return;
    }
    diff = mp3View.zoomCur - mp3View.zoomTarget;
    step = (diff > 0.0f) ? diff : -diff;
    if (step <= 0.005f) {
        mp3View.zoomCur = mp3View.zoomTarget;
        return;
    }
    step /= 4.0f;
    if (step < 0.005f) {
        step = 0.005f;
    }
    mp3View.zoomCur += (diff > 0.0f) ? -step : step;
}

/* the picture camera's basis (gluLookAt with up y). Mario Party 3: eye (0, E, E) at the origin gives
   right (1, 0, 0), up (0, 0.7071, -0.7071), forward (0, -0.7071, -0.7071), as before */
static void PicCamSet(float picW, float picH, float fov, Vec *eye, Vec *look)
{
    Vec up = { 0.0f, 1.0f, 0.0f };

    mp3View.picW = picW;
    mp3View.picH = picH;
    mp3View.fov = fov;
    mp3View.eye = *eye;
    mp3View.look = *look;
    VECSubtract(look, eye, &mp3View.camZ);
    {
        /* MP2 boards thread 12-20: Mario Party 2's camera sits 111000 MP4 units away (fov 3), past Mario Party 3's
           far plane: a far camera clips around its look point, half to twice the eye distance */
        float d = VECMag(&mp3View.camZ);

        if (d > 30000.0f) {
            mp3View.picNear = d * 0.5f;
            mp3View.picFar = d * 2.0f;
        } else {
            mp3View.picNear = 100.0f;
            mp3View.picFar = 40000.0f;
        }
    }
    VECNormalize(&mp3View.camZ, &mp3View.camZ);
    VECCrossProduct(&mp3View.camZ, &up, &mp3View.camX);
    VECNormalize(&mp3View.camX, &mp3View.camX);
    VECCrossProduct(&mp3View.camX, &mp3View.camZ, &mp3View.camY);
}

/* world -> picture pixel through the picture's camera */
static void PicProject(Vec *w, float *px, float *py, float *depth)
{
    float focal = (MP3_PIC_H * 0.5f) / tanf(MTXDegToRad(MP3_FOV * 0.5f));
    Vec d;
    float x, y, z;

    VECSubtract(w, &mp3View.eye, &d);
    x = VECDotProduct(&d, &mp3View.camX);
    y = VECDotProduct(&d, &mp3View.camY);
    z = VECDotProduct(&d, &mp3View.camZ);

    if (z < 1.0f) {
        z = 1.0f;
    }
    *px = (MP3_PIC_W * 0.5f) + focal * x / z;
    *py = (MP3_PIC_H * 0.5f) - focal * y / z;
    if (depth) {
        *depth = z;
    }
}

void Mp3ViewPicturePosGet(Vec *world, float *x, float *y)
{
    PicProject(world, x, y, NULL);
}

/* Mario Party 4's start ceremony (start.c: players drop onto the start space, camera 1500) and last-five-turns
   ceremony (last5.c: host at the start space 1480, wheel 700) bring the board camera much closer than a turn
   does. With MP3's 1.0 window the players hung in the sky over the start space until they dropped (Kyle 12-17),
   so during those two the picture zooms in by the board camera's own ratio. Turns, events and MP3's own zooms
   (1.3 / 1.6) stay as they are. */
#define MP3_CEREMONY_ZOOM_MAX 3.0f
#define MP3_LAST5_TURN() ((s32)(GWSystem.max_turn - GWSystem.turn) < 5) /* board/main.c CHECK_LAST5_TURN */

static BOOL CeremonyOn(void)
{
    if (!_CheckFlag(FLAG_ID_MAKE(1, 1))) {
        return TRUE; /* board/main.c sets it once BoardStartExec is over */
    }
    if (GWSystem.player_curr == -1 && MP3_LAST5_TURN() && !_CheckFlag(FLAG_ID_MAKE(0, 8))) {
        return TRUE; /* BoardLast5Exec runs; main.c sets 0/8 after it */
    }
    return FALSE;
}

/* the board camera's distance -> Mario Party 3's zoom: walking and events are 1.0 (MP3 never zooms for the
   dice), the whole-board view fits the picture on the screen */
static float ZoomGet(void)
{
    float zoom = boardCamera.zoom;
    float fit = (float)HU_FB_WIDTH / (MP3_PIC_W * 2.0f);
    float ratio;

    if (mp3View.mapOn) {
        return fit; /* the board map covers the whole picture */
    }
    if (mp3View.zoomForce > 0.0f) {
        return mp3View.zoomForce;
    }
    if (zoom < MP3_ZOOM_NORMAL && zoom > 1.0f && CeremonyOn()) {
        ratio = MP3_ZOOM_NORMAL / zoom;
        if (ratio > MP3_CEREMONY_ZOOM_MAX) {
            ratio = MP3_CEREMONY_ZOOM_MAX;
        }
        return mp3View.zoomCur * ratio;
    }
    if (zoom <= MP3_ZOOM_NORMAL) {
        return mp3View.zoomCur;
    }
    if (zoom >= MP3_ZOOM_FULL) {
        return fit;
    }
    return mp3View.zoomCur + (fit - mp3View.zoomCur) * (zoom - MP3_ZOOM_NORMAL) / (MP3_ZOOM_FULL - MP3_ZOOM_NORMAL);
}

static void ViewCalc(void)
{
    BoardCameraData *camera = &boardCamera;
    float px, py, half, s;
    float vw = camera->viewport_w;
    float vh = camera->viewport_h;

    if (vw < 1.0f || vh < 1.0f) {
        vw = HU_FB_WIDTH;
        vh = HU_FB_HEIGHT;
    }
    PicProject(&camera->target, &px, &py, NULL);
    s = 2.0f * ZoomGet() * (vw / HU_FB_WIDTH);
    half = (vw * 0.5f) / s;
    if (half * 2.0f >= MP3_PIC_W) {
        px = MP3_PIC_W * 0.5f;
    } else if (px < half) {
        px = half;
    } else if (px > MP3_PIC_W - half) {
        px = MP3_PIC_W - half;
    }
    half = (vh * 0.5f) / s;
    if (half * 2.0f >= MP3_PIC_H) {
        py = MP3_PIC_H * 0.5f;
    } else if (py < half) {
        py = half;
    } else if (py > MP3_PIC_H - half) {
        py = MP3_PIC_H - half;
    }
    mp3View.scale = s;
    mp3View.vx = camera->viewport_x + vw * 0.5f - px * s + mp3View.qx;
    mp3View.vy = camera->viewport_y + vh * 0.5f - py * s + mp3View.qy;
}

/* the board camera keeps Mario Party 4's target and zoom; its position looks down like Mario Party 3's
   camera (45 degrees) so BoardCameraCullCheck and BoardCameraDirGet agree with the picture */
static void CamPosCalc(BoardCameraData *camera)
{
    camera->pos.x = camera->target.x - mp3View.camZ.x * camera->zoom;
    camera->pos.y = camera->target.y - mp3View.camZ.y * camera->zoom;
    camera->pos.z = camera->target.z - mp3View.camZ.z * camera->zoom;
    camera->up = mp3View.camY;
    mp3View.qx = mp3View.qy = 0.0f;
    if (camera->quaking) {
        /* board/main.c UpdateCamera only shakes (and counts down) without a pos_calc */
        mp3View.qx = (BoardRandFloat() - 0.5f) * camera->quake_strength * 0.3f;
        mp3View.qy = (BoardRandFloat() - 0.5f) * camera->quake_strength * 0.3f;
        if (--camera->quake_timer <= 0) {
            camera->quaking = 0;
            camera->quake_timer = 0;
            camera->quake_strength = 0;
        }
    }
}

static void ViewUpdate(OMOBJ *object)
{
    BoardCameraData *camera = &boardCamera;

    if (BoardIsKill() || !mp3View.on) {
        mp3View.obj = NULL;
        omDelObjEx(HuPrcCurrentGet(), object);
        return;
    }
    if (camera->pos_calc == NULL) {
        camera->pos_calc = CamPosCalc;
    }
    ZoomUpdate();
    ViewCalc();
    if (!(camera->mask & 1)) {
        return;
    }
    if (mp3View.sceneOn) {
        Hu3DCameraPerspectiveSet(1, mp3View.sceneFov, mp3View.sceneNear, mp3View.sceneFar, 4.0f / 3.0f);
        Hu3DCameraViewportSet(1, 0.0f, 0.0f, HU_FB_WIDTH, HU_FB_HEIGHT, 0.0f, 1.0f);
        Hu3DCameraScissorSet(1, 0, 0, HU_FB_WIDTH, HU_FB_HEIGHT);
        Hu3DCameraPosSet(1, mp3View.sceneEye.x, mp3View.sceneEye.y, mp3View.sceneEye.z, 0.0f, 1.0f, 0.0f,
            mp3View.sceneLook.x, mp3View.sceneLook.y, mp3View.sceneLook.z);
        return;
    }
    Hu3DCameraPerspectiveSet(1, MP3_FOV, MP3_NEAR, MP3_FAR, (float)MP3_PIC_W / MP3_PIC_H);
    Hu3DCameraViewportSet(1, mp3View.vx, mp3View.vy, MP3_PIC_W * mp3View.scale, MP3_PIC_H * mp3View.scale, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, camera->viewport_x, camera->viewport_y, camera->viewport_w, camera->viewport_h);
    Hu3DCameraPosSet(1, mp3View.eye.x, mp3View.eye.y, mp3View.eye.z, 0.0f, 1.0f, 0.0f, mp3View.look.x, mp3View.look.y,
        mp3View.look.z);
}

/* camera 0, before layer 0: the picture, as four 576 x 432 tiles */
static void PictureDraw(s16 layer)
{
    Mtx44 proj;
    Mtx ident;
    GXColor white = { 0xFF, 0xFF, 0xFF, 0xFF };
    float s = mp3View.scale;
    s32 i;

    if (!mp3View.on || mp3View.picData == NULL || Hu3DCameraNo != 0) {
        return;
    }
    MTXOrtho(proj, 0.0f, HU_FB_HEIGHT, 0.0f, HU_FB_WIDTH, 0.0f, 10.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    GXSetViewport(0.0f, 0.0f, HU_FB_WIDTH, HU_FB_HEIGHT, 0.0f, 1.0f);
    MTXIdentity(ident);
    GXLoadPosMtxImm(ident, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetCullMode(GX_CULL_NONE);
    if (mp3View.sceneOn) {
        GXLoadTexObj(&mp3View.sceneTex, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(0.0f, 0.0f, -1.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(HU_FB_WIDTH, 0.0f, -1.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(HU_FB_WIDTH, HU_FB_HEIGHT, -1.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(0.0f, HU_FB_HEIGHT, -1.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXEnd();
        Hu3DCameraSet(Hu3DCameraNo, Hu3DCameraMtx);
        return;
    }
    if (mp3View.mapOn) {
        /* the board map is the whole board picture seen through the same camera (HVQ dir file 0 is the board's):
           one quad over the picture's place, so spaces, players and the view's arrows stay on it */
        float x1 = mp3View.vx + MP3_PIC_W * s;
        float y1 = mp3View.vy + MP3_PIC_H * s;

        GXLoadTexObj(&mp3View.mapTex, GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(mp3View.vx, mp3View.vy, -1.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(x1, mp3View.vy, -1.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(x1, y1, -1.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(mp3View.vx, y1, -1.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXEnd();
        Hu3DCameraSet(Hu3DCameraNo, Hu3DCameraMtx);
        return;
    }
    for (i = 0; i < mp3View.picCols * mp3View.picRows + (mp3View.ovlOn ? 1 : 0); i++) {
        if (i == mp3View.picCols * mp3View.picRows) {
            /* the overlay: texture intensity = alpha, colour from ovlColor (MP3 sprite colour) */
            float x0 = mp3View.vx + mp3View.ovlX * s;
            float y0 = mp3View.vy + mp3View.ovlY * s;
            float x1 = x0 + mp3View.ovlW * s;
            float y1 = y0 + mp3View.ovlH * s;

            GXSetChanMatColor(GX_COLOR0A0, mp3View.ovlColor);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            GXLoadTexObj(&mp3View.ovlTex, GX_TEXMAP0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(x0, y0, -1.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(x1, y0, -1.0f);
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(x1, y1, -1.0f);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(x0, y1, -1.0f);
            GXTexCoord2f32(0.0f, 1.0f);
            GXEnd();
            GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
            break;
        }
        {
        float tw = (float)MP3_PIC_W / mp3View.picCols * s;
        float th = (float)MP3_PIC_H / mp3View.picRows * s;
        float x0 = mp3View.vx + (i % mp3View.picCols) * tw;
        float y0 = mp3View.vy + (i / mp3View.picCols) * th;
        float x1 = x0 + tw;
        float y1 = y0 + th;

        GXLoadTexObj(&mp3View.picTex[i], GX_TEXMAP0);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition3f32(x0, y0, -1.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(x1, y0, -1.0f);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(x1, y1, -1.0f);
        GXTexCoord2f32(1.0f, 1.0f);
        GXPosition3f32(x0, y1, -1.0f);
        GXTexCoord2f32(0.0f, 1.0f);
        GXEnd();
        }
    }
    Hu3DCameraSet(Hu3DCameraNo, Hu3DCameraMtx);
}

/* space.c DrawSpaces: Mario Party 3's space icons (shared_board MBMasuDraw: a 200 x 200 quad on the ground,
   icon by space type, arrows turned to their target) */
/* MP1 boards thread 12-20: Mario Party 1 boards use the same atlas slots for their own icons, plus slot 6 (MP3's
   Item Space) for MP4 type 4 (MP1's Mushroom Space; MP3 boards have no type 4) and slot 3 (unused by MP3) for
   MP1's Mini-Game Space (MP4 type 15, MP1_MP4TYPE_MINIGAME) */
static s8 mp3IconOfMp4Type[] = { -1, MP3_SPACE_BLUE, MP3_SPACE_RED, MP3_SPACE_BOWSER, MP3_SPACE_ITEM, MP3_SPACE_BATTLE,
    MP3_SPACE_HAPPENING, -1, MP3_SPACE_STAR, -1, -1, MP3_SPACE_CHANCE, MP3_SPACE_ITEM, MP3_SPACE_BANK,
    MP3_SPACE_GAMEGUY, MP3_SPACE_INVISIBLE };

BOOL Mp3SpaceDraw(void)
{
    HU3DCAMERA *cam = &Hu3DCamera[0];
    GXColor white = { 0xFF, 0xFF, 0xFF, 0xFF };
    Mtx44 proj;
    Mtx lookat, mtx, rot;
    Vec playerPos;
    BOOL iconTexOff = FALSE;
    s32 i;

    if (mp3View.on && (mp3View.spaceOff || mp3View.sceneOn || mp3View.mapOn)) {
        return TRUE; /* MBMasuDispOff, a scene of its own, or the board map (MP3 draws no spaces on it) */
    }
    if (!mp3View.on || mp3View.iconData == NULL) {
        return FALSE;
    }
    MTXPerspective(proj, MP3_FOV, (float)MP3_PIC_W / MP3_PIC_H, MP3_NEAR, MP3_FAR);
    GXSetProjection(proj, GX_PERSPECTIVE);
    MTXLookAt(lookat, &cam->pos, &cam->up, &cam->target);
    GXSetViewport(mp3View.vx, mp3View.vy, MP3_PIC_W * mp3View.scale, MP3_PIC_H * mp3View.scale, 0.0f, 1.0f);
    GXSetScissor(boardCamera.viewport_x, boardCamera.viewport_y, boardCamera.viewport_w, boardCamera.viewport_h);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXLoadTexObj(&mp3View.iconTex, GX_TEXMAP0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    BoardPlayerPosGet(GWSystem.player_curr, &playerPos);
    for (i = 1; i <= mp3View.spaceNum; i++) {
        BoardSpace *space = BoardSpaceGet(0, i);
        s32 icon;
        s32 orbImg;
        s32 orbRow;
        float u, v, uw, vh;

        if (space == NULL) {
            continue;
        }
        icon = (space->type < sizeof(mp3IconOfMp4Type)) ? mp3IconOfMp4Type[space->type] : -1;
        if (space->type == 0 && Mp3SpaceTypeGet(i) == MP3_SPACE_ARROW) {
            icon = MP3_SPACE_ARROW;
        }
        if (space->type == 0 && (Mp3SpaceTypeGet(i) & 0xF0) == MP3_SPACE_ICON) {
            icon = Mp3SpaceTypeGet(i) & 0x0F; /* MP2: Baby Bowser's black star spot */
        }
        if (icon < 0) {
            continue;
        }
        u = (icon & 3) * 0.25f;
        v = (icon >> 2) * 0.25f;
        uw = vh = 0.25f;
        /* Kyle 12-18: MP6/MP7 orbs thrown onto a Blue/Red Space, like space.c DrawSpaces (orbuse.c, MP7 MasuDraw):
           a Space orb turns it into the owner's character space, a roadblock adds the owner's crest + glow
           (MP6: the owner's panel standing on it) */
        orbImg = OrbMasuImageGet(i, &orbRow);
        if (orbImg == 1) {
            OrbMasuSpaceTexSet();
            OrbMasuUvGet(orbRow, &u, &uw, &v, &vh);
            iconTexOff = TRUE;
        } else if (iconTexOff) {
            GXLoadTexObj(&mp3View.iconTex, GX_TEXMAP0);
            iconTexOff = FALSE;
        }
        /* MP1 and MP2 space icon atlases (file 2) are stored vertically flipped relative to MP3's;
           flip only the board's own icon atlas (leave MP6/MP7 orb spaces upright). */
        if (orbImg != 1 && (GWBoardCustomIsMP1() || GWBoardCustomIsMP2())) {
            v += vh;
            vh = -vh;
        }
        MTXTrans(mtx, space->pos.x, space->pos.y + 1.0f, space->pos.z);
        if (icon == MP3_SPACE_ARROW) {
            MTXRotDeg(rot, 'y', space->rot.y);
            MTXConcat(mtx, rot, mtx);
        }
        MTXConcat(lookat, mtx, mtx);
        GXLoadPosMtxImm(mtx, GX_PNMTX0);
        {
            /* MP1 boards use ~60% the inter-space distance of MP2/MP3 (150-186 vs 251-301):
               scale the space quad to match so neighboring spaces never overlap. */
            float half = GWBoardCustomIsMP1() ? 60.0f : 100.0f;
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(-half, 0.0f, -half);
            GXTexCoord2f32(u, v);
            GXPosition3f32(half, 0.0f, -half);
            GXTexCoord2f32(u + uw, v);
            GXPosition3f32(half, 0.0f, half);
            GXTexCoord2f32(u + uw, v + vh);
            GXPosition3f32(-half, 0.0f, half);
            GXTexCoord2f32(u, v + vh);
            GXEnd();
        }
        if (orbImg == 2) {
            /* MP4's space quad lies in its local x/y (turned 90 about x, local -z up): give the crest that frame */
            MTXRotDeg(rot, 'x', 90.0f);
            MTXConcat(mtx, rot, rot);
            GXLoadPosMtxImm(rot, GX_PNMTX0); /* the crest is drawn with the loaded matrix */
            OrbMasuCrestDraw(orbRow, rot, &space->pos);
            GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
            iconTexOff = TRUE; /* the crest picture is loaded now */
        }
    }
    OrbMasuTrapDraw(&playerPos); /* the roadblocks' glow (MP6: panels), after all spaces */
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetCullMode(GX_CULL_NONE);
    return TRUE;
}

/* hsfex.c Hu3D3Dto2D, camera 0 */
BOOL Mp3View3Dto2D(Vec *in, s16 mask, Vec *out)
{
    float px, py;

    if (!mp3View.on || !(mask & 1) || mp3View.cerOn) {
        return FALSE; /* a ceremony scene: camera 0 is a plain perspective camera, Mario Party 4's own sums fit */
    }
    PicProject(in, &px, &py, NULL);
    /* Mario Party 4's 2D space is 576 x 480 over the 640 x 480 frame buffer */
    out->x = (mp3View.vx + px * mp3View.scale) * ((float)HU_DISP_WIDTH / HU_FB_WIDTH);
    out->y = mp3View.vy + py * mp3View.scale;
    out->z = 0.0f;
    return TRUE;
}

/* hsfex.c Hu3D2Dto3D, camera 0: Mario Party 4 places 3D things on the screen (dice, coins on the status)
   at a depth meant for its own 25 degree camera; the depth grows by the ratio of the two cameras' pixel
   sizes so they keep their size on the screen */
BOOL Mp3View2Dto3D(Vec *in, s16 mask, Vec *out)
{
    HU3DCAMERA *cam = &Hu3DCamera[0];
    float focal = (MP3_PIC_H * 0.5f) / tanf(MTXDegToRad(MP3_FOV * 0.5f));
    float boardFov = (boardCamera.fov > 1.0f) ? boardCamera.fov : 25.0f;
    float focal4 = (HU_FB_HEIGHT * 0.5f) / tanf(MTXDegToRad(boardFov * 0.5f));
    float px, py, d;
    Vec v;
    Mtx m;

    if (!mp3View.on || !(mask & 1) || mp3View.cerOn) {
        return FALSE;
    }
    px = (in->x * ((float)HU_FB_WIDTH / HU_DISP_WIDTH) - mp3View.vx) / mp3View.scale;
    py = (in->y - mp3View.vy) / mp3View.scale;
    d = in->z * (focal * mp3View.scale) / focal4;
    v.x = (px - MP3_PIC_W * 0.5f) / focal * d;
    v.y = -(py - MP3_PIC_H * 0.5f) / focal * d;
    v.z = -d;
    MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    MTXInverse(m, m);
    MTXMultVec(m, &v, out);
    return TRUE;
}

/* ---- walking: Mario Party 3's chains and branch events as links ---- */

void Mp3NavLinksSet(s32 space, s32 num, s32 *next)
{
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 i, n = 0;

    if (sp == NULL || space > mp3View.spaceNum) {
        return;
    }
    for (i = 0; i < num && n < BOARD_SPACE_LINKMAX; i++) {
        if (next[i] > 0) {
            sp->link[n++] = next[i];
        }
    }
    for (i = 0; i < mp3View.linkNum[space - 1] && n < BOARD_SPACE_LINKMAX; i++) {
        s32 to = mp3View.link[space - 1][i];

        if (BoardSpaceFlagGet(0, to) & MP3_LINK_SPECIAL) {
            sp->link[n++] = to;
        }
    }
    if (n == 0) { /* never leave a space without a way on: MP3's own links */
        for (i = 0; i < mp3View.linkNum[space - 1] && n < BOARD_SPACE_LINKMAX; i++) {
            sp->link[n++] = mp3View.link[space - 1][i];
        }
    }
    sp->link_cnt = n;
}

void Mp3NavApply(s32 space, s32 back)
{
    const Mp3NavRow *row;
    BoardSpace *sp = BoardSpaceGet(0, space);
    s32 next[3];
    s32 i;

    if (!mp3View.on || sp == NULL || space > mp3View.spaceNum) {
        return;
    }
    if (mp3View.def && mp3View.def->nav) {
        for (row = mp3View.def->nav; row->space != 0; row++) {
            if (row->space == space && row->back == back) {
                for (i = 0; i < 3; i++) {
                    next[i] = (i < row->num) ? row->next[i] : 0;
                }
                Mp3NavLinksSet(space, row->num, next);
                return;
            }
        }
    }
    sp->link_cnt = mp3View.linkNum[space - 1];
    for (i = 0; i < sp->link_cnt; i++) {
        sp->link[i] = mp3View.link[space - 1][i];
    }
}

s32 Mp3NavBackGet(s32 player)
{
    return MP3_BACK(player);
}

void Mp3NavBackSet(s32 player, s32 back)
{
    MP3_BACK(player) = (u8)back;
}

static s32 WalkEvent(void)
{
    s32 player = GWSystem.player_curr;
    s32 space = GWPlayer[player].space_curr;
    s32 back = GWPlayer[player].space_prev;

    if (!mp3View.on) {
        return 0;
    }
    Mp3NavBackSet(player, back);
    Mp3NavApply(space, back);
    if (mp3View.def && mp3View.def->walkFunc) {
        return mp3View.def->walkFunc(player, space, back);
    }
    return 0;
}

static void (*mp3TurnHook)(s32 player);
static s8 mp3Again[4];

void Mp3TurnHookSet(void (*func)(s32 player))
{
    mp3TurnHook = func;
}

/* MP2 boards 12-21 (Mystery Land's Slow Curse): the board caps a player's roll (0 = no cap) */
static s32 (*mp3RollMaxHook)(s32 player);

void Mp3RollMaxHookSet(s32 (*func)(s32 player))
{
    mp3RollMaxHook = func;
}

s32 Mp3RollMaxGet(s32 player)
{
    return (mp3View.on && mp3RollMaxHook) ? mp3RollMaxHook(player) : 0;
}

static void (*mp3RoundEndHook)(void);

void Mp3RoundEndHookSet(void (*func)(void))
{
    mp3RoundEndHook = func;
}

/* board main.c, after the 4th player's turn, before the minigame (MP2: Bowser's turn, GwSystem.unk1E 4) */
void Mp3RoundEndExec(void)
{
    if (mp3View.on && mp3RoundEndHook != NULL) {
        mp3RoundEndHook();
    }
}

void Mp3AgainSet(s32 player, BOOL on)
{
    mp3Again[player & 3] = on ? 1 : 0;
}

BOOL Mp3AgainTake(s32 player)
{
    if ((GWBoardCustomIsMPS() || GWBoardCustomIsSMJ()) && mp3Again[player & 3]) {
        mp3Again[player & 3] = 0; /* Superstars boards: the dice fruit */
        return TRUE;
    }
    if (!mp3View.on || !mp3Again[player & 3]) {
        mp3Again[player & 3] = 0;
        return FALSE;
    }
    mp3Again[player & 3] = 0;
    return TRUE;
}

/* a turn starts: the player's space gets the links for where they came from (another player may have
   walked over it since) */
static s32 PreTurn(void)
{
    s32 player = GWSystem.player_curr;

    if (mp3TurnHook != NULL) {
        mp3TurnHook(player); /* player 0: MBMasuEventCall(-2, 7) before the first turn of the round */
    }
    Mp3NavApply(GWPlayer[player].space_curr, Mp3NavBackGet(player));
    Mp3ViewZoomMotStart(GWBoardCustomIsMP1() ? 1.05f : 1.3f); /* MP3 turn state 10: 1.3 (MP1 960x720 zoomed out slightly) */
    return 0;
}

/* MBMasuDispOn / Off */
void Mp3SpaceDispSet(BOOL on)
{
    mp3View.spaceOff = !on;
}

/* a picture drawn over the board picture: data = GX I4 texture (w x h, w a multiple of 8, h of 8), its
   intensity the alpha, drawn in color; x, y = top left in board picture pixels. NULL turns it off. */
void Mp3OverlaySet(void *data, s32 w, s32 h, float x, float y, GXColor color)
{
    if (data == NULL) {
        mp3View.ovlOn = FALSE;
        return;
    }
    GXInitTexObj(&mp3View.ovlTex, data, w, h, GX_TF_I4, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&mp3View.ovlTex, GX_NEAR, GX_NEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    mp3View.ovlX = x;
    mp3View.ovlY = y;
    mp3View.ovlW = w;
    mp3View.ovlH = h;
    mp3View.ovlColor = color;
    mp3View.ovlOn = TRUE;
}

/* the turn is over: the next turn's telop at 1.0 (MP3 turn start); spaces back on (10C230.c, Chilly Waters) */
static s32 PostTurn(void)
{
    mp3View.spaceOff = FALSE;
    Mp3ViewZoomMotStart(GWBoardCustomIsMP1() ? 0.85f : 1.0f);
    return 0;
}

/* player.c, after the dice and before the walk (MP3 event activation 9, MBMasuEventCall(space, 9)).
   TRUE = the board stopped the walk (mbWalkNum = 0): the player lands where he stands. */
BOOL Mp3MoveStartExec(s32 player)
{
    BoardAllyRollAdd(player);
    if ((GWBoardCustomIsMPS() || GWBoardCustomIsSMJ()) && mpsMoveStartHook != NULL) {
        return mpsMoveStartHook(player); /* Superstars boards: a move the board makes itself */
    }
    if (!mp3View.on || mp3View.def == NULL || mp3View.def->moveStartFunc == NULL) {
        return FALSE;
    }
    return mp3View.def->moveStartFunc(player);
}

/* player.c BoardPlayerTurnMoveExec: the next space is picked, the player has not walked yet.
   TRUE = the board moved the player itself (the walk to 'to' is skipped; 'to' is still entered). */
BOOL Mp3StepExec(s32 player, s32 to)
{
    if (!mp3View.on || mp3View.def == NULL || mp3View.def->stepFunc == NULL) {
        return FALSE;
    }
    return mp3View.def->stepFunc(player, to);
}

s32 Mp3PickExec(s32 player, s32 to)
{
    if ((GWBoardCustomIsMPS() || GWBoardCustomIsSMJ()) && mpsPickHook != NULL && to > 0) {
        return mpsPickHook(player, to); /* Superstars boards: the Thwomps' toll */
    }
    if (!mp3View.on || mp3View.def == NULL || mp3View.def->pickFunc == NULL || to <= 0) {
        return to;
    }
    return mp3View.def->pickFunc(player, to);
}

BOOL Mp3StarShowExec(s32 player)
{
    if ((GWBoardCustomIsMPS() || GWBoardCustomIsSMJ()) && mpsStarShowHook != NULL) {
        return mpsStarShowHook(player); /* Superstars boards whose Star stays */
    }
    if (!mp3View.on || mp3View.def == NULL || mp3View.def->starShowFunc == NULL) {
        return FALSE;
    }
    return mp3View.def->starShowFunc(player);
}

/* the end of BoardPlayerTurnMoveExec for a walk of no steps */
void Mp3MoveSkipExec(s32 player)
{
    GWPlayer[player].roll = 0;
    BoardRollUpdateSet(player);
    BoardPlayerIdleSet(player);
    BoardSpaceLandExec(player, GWPlayer[player].space_curr);
    _SetFlag(FLAG_ID_MAKE(1, 14));
    if (GWSystem.bowser_event != 1) {
        BoardCameraViewSet(2);
        BoardCameraMotionWait();
    }
    else {
        GWSystem.bowser_event = 0xF;
    }
    BoardPlayerZoomRestore(player);
}

extern void *mp3BoardKeep[];

extern void BoardMushroomExec(s32 player, s32 space); /* as space.c declares it */

BOOL Mp3LandExec(s32 player, s32 space)
{
    if (mp3BoardKeep[0] == NULL || !mp3View.on || mp3View.def == NULL || mp3View.def->landFunc == NULL) {
        return FALSE;
    }
    /* Kyle 12-17: an MP3 Item Space (its icon is a Mushroom) did nothing: MP3's item minigame is not ported. Under
       any Rules but Mario Party 3's it is Mario Party 4's Mushroom Space (mushroom.c, which also hands out MP1/MP3/MP7
       items and runs MP7's DK Space under MP7 rules), like the Mushroom Spaces of MP4's own boards. */
    if (BoardSpaceTypeGet(0, space) == MP3_MP4TYPE_ITEM) {
        if (BoardEraItemOrGameGuyExec(player)) {
            GWPlayer[player].color = 3;
            return TRUE;
        }
    }
    if (BoardSpaceTypeGet(0, space) == MP3_MP4TYPE_ITEM && GWRulesGet() != 3) {
        if (++GWPlayer[player].mushroom_count > 99) {
            GWPlayer[player].mushroom_count = 99;
        }
        BoardMushroomExec(player, space);
        return TRUE;
    }
    return mp3View.def->landFunc(player, space);
}

/* ---- the player stops at an event on the way (Kyle 12-17: they kept their run going at shops, banks, gates and
   Boo). MP3's events start with MBPlayerMotionSet(-1, -1, 2) = the stand-still loop; the next step's walk
   (player.c BoardPlayerPosLerpStart) starts the run again. The Bowser Suit keeps its own moves. ---- */
void Mp3PlayerStop(s32 player)
{
    if (player < 0 || player > 3 || GWPlayer[player].bowser_suit) {
        return;
    }
    BoardPlayerIdleSet(player);
}

/* ---- Item Shop and Koopa Bank stands (Kyle 12-17: "the store and bank buildings don't pop up"). MP3 (w06
   func_8010C9EC shop, func_8010C1xx bank): the stand (model 0x30 Toad's shop, 0x31 Baby Bowser's, 0x32 Koopa Bank)
   springs out of the ground at an invisible space beside the event space (shop 0x6C -> 0x90 on Waluigi's Island),
   faces the event space, and sinks back when the player goes on: scale y = sin(a) / sin(50), x and z 0.8 + 0.2 of
   that, a 0..90 then back to 50 at 11.25 a frame (MP3 runs at 30, MP4 at 60: two frames a step here would be MP3's
   speed; MP3's look is kept one frame a step like Item3ShopExec's host). The stand space is not stored anywhere in
   MP3's data, only in each board's code: it is the nearest space of MP3 type 3 that is on no path (no links in or
   out), which gives every space of w06's code (0x90 0x8C 0x8E 0x8F) and one per shop / bank on the other boards.
   Models: board archive files MP3_FILE_STAND + kind (mp3-port/mp3-board-spaces, add_mp3stands.py). ---- */
#define MP3_STAND_NEAR (100.0f * MP3_BOARD_UNIT) /* the w06 stands are 61-65 MP3 units from their spaces */
#define MP3_STAND_SCALE (0.1f * MP3_BOARD_UNIT)  /* MBBackMdlScaleGet 0.1 in MP4 units; table scale 1.0 */
#define MP3_STAND_SE_UP 0x114
#define MP3_STAND_SE_DOWN 0x115

static s32 StandSpaceFind(s32 space)
{
    BoardSpace *at = BoardSpaceGet(0, space);
    BoardSpace *sp;
    float d;
    float best = MP3_STAND_NEAR;
    s32 found = -1;
    s32 i, j, k;

    if (at == NULL) {
        return -1;
    }
    for (i = 1; i <= mp3View.spaceNum; i++) {
        sp = BoardSpaceGet(0, i);
        if (i == space || sp == NULL || Mp3SpaceTypeGet(i) != MP3_SPACE_INVISIBLE || sp->link_cnt != 0
            || (sp->flag & MP3_LINK_SPECIAL)) {
            continue;
        }
        d = VECDistance(&sp->pos, &at->pos);
        if (d >= best) {
            continue;
        }
        for (j = 1; j <= mp3View.spaceNum; j++) {
            BoardSpace *o = BoardSpaceGet(0, j);

            if (o == NULL) {
                continue;
            }
            for (k = 0; k < o->link_cnt; k++) {
                if (o->link[k] == i) {
                    break;
                }
            }
            if (k < o->link_cnt) {
                break;
            }
        }
        if (j <= mp3View.spaceNum) {
            continue; /* a path leads to it */
        }
        best = d;
        found = i;
    }
    return found;
}

static BOOL StandFileHas(s32 file)
{
    /* v17z412: was HuDataDirRead = the whole 3.5 MB board file (1.5 s, no room in the disc heap).
       MP1/MP2 archives padded to file 111 hold 4-byte empty placeholders at 96-98, so require MP3 and real data. */
    return GWBoardCustomIsMP3() && HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) > file
        && HuDataPackedSizeGet(DATA_MAKE_NUM(DATADIR_W01, file)) > 16;
}

static void StandScale(s16 mdl, float angle)
{
    float s = sind(angle) / sind(50.0f);

    BoardModelScaleSet(mdl, MP3_STAND_SCALE * (0.8f + 0.2f * s), MP3_STAND_SCALE * s, MP3_STAND_SCALE * (0.8f + 0.2f * s));
}

/* the stand space of an event space, for the Capsule Machine (item5scene.c); -1 = none or not a picture board */
s32 Mp3StandSpaceGet(s32 space)
{
    return mp3View.on ? StandSpaceFind(space) : -1;
}

/* kind MP3_STAND_TOAD / BABY_BOWSER / BANK at the player's space; the player stops. -1: no stand here (no stand
   space, an older board archive without the models, or not an MP3 board). */
s16 Mp3StandUp(s32 player, s32 kind)
{
    s32 space = GWPlayer[player].space_curr;
    s32 at;
    s16 mdl;
    float t;
    Vec a, b;

    Mp3PlayerStop(player);
    if (!mp3View.on || kind < 0 || kind > MP3_STAND_BANK) {
        return -1;
    }
    {
        OSTime t0 = OSGetTime(), t1, t2; /* v17z411: Kyle 12-19 "shops take a long time to appear" */

        at = StandSpaceFind(space);
        t1 = OSGetTime();
        if (at < 0 || !StandFileHas(MP3_FILE_STAND + kind)) {
            OSReport("mp3board: no stand %d at space %d (stand space %d)\n", kind, space, at);
            return -1;
        }
        t2 = OSGetTime();
        mdl = BoardModelCreate(DATA_MAKE_NUM(DATADIR_W01, MP3_FILE_STAND + kind), NULL, 0);
        OSReport("mp3board: stand %d: space search %dms, board file check %dms, model %dms\n", kind,
            (s32)OSTicksToMilliseconds(t1 - t0), (s32)OSTicksToMilliseconds(t2 - t1), (s32)OSTicksToMilliseconds(OSGetTime() - t2));
#ifdef DEBUG_MEM_AUDIT
        HuMemReport("shop");
#endif
    }
    if (mdl < 0) {
        return -1;
    }
    BoardSpacePosGet(0, at, &a);
    BoardSpacePosGet(0, space, &b);
    BoardModelPosSetV(mdl, &a);
    BoardModelRotSet(mdl, 0.0f, atan2d(b.x - a.x, b.z - a.z), 0.0f); /* MP3 rot = the way from a to b */
    StandScale(mdl, 0.0f);
    BoardModelVisibilitySet(mdl, 1);
    Item3SePlay(MP3_STAND_SE_UP, 0x330);
    for (t = 0.0f; t < 90.0f; t += 11.25f) {
        StandScale(mdl, t);
        HuPrcVSleep();
    }
    for (; t > 50.0f; t -= 11.25f) {
        StandScale(mdl, t);
        HuPrcVSleep();
    }
    BoardModelScaleSet(mdl, MP3_STAND_SCALE, MP3_STAND_SCALE, MP3_STAND_SCALE);
    return mdl;
}

void Mp3StandDown(s16 mdl)
{
    float t;

    if (mdl < 0) {
        return;
    }
    Item3SePlay(MP3_STAND_SE_DOWN, 0x330);
    for (t = 50.0f; t < 90.0f; t += 11.25f) {
        StandScale(mdl, t);
        HuPrcVSleep();
    }
    for (t = 90.0f; t > 0.0f; t -= 11.25f) {
        StandScale(mdl, t);
        HuPrcVSleep();
    }
    BoardModelKill(mdl);
}

s32 Mp3StarNextGet(void)
{
    if ((GWBoardCustomIsMPS() || GWBoardCustomIsSMJ()) && mpsStarNextHook != NULL) {
        return mpsStarNextHook();
    }
    if (!mp3View.on || mp3View.def == NULL || mp3View.def->starNextFunc == NULL) {
        return -1;
    }
    return mp3View.def->starNextFunc(_CheckFlag(FLAG_ID_MAKE(1, 1)) ? 1 : 0) & 7;
}

/* ---- create / kill ---- */

/* the board picture from w01 alias file 'file' (1 = the board's; MP2 boards thread 12-21: Horror Land swaps in its
   night picture) */
static void PictureLoad(s32 file)
{
    u8 *pic;
    s32 i;

    pic = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, file), HU_MEMNUM_OVL, HEAP_MODEL);
    if (pic != NULL && pic[0] == 'M' && pic[1] == 'P' && pic[2] == '3' && pic[3] == 'C') {
        /* v17z408 (Kyle 12-19): an upscaled picture (mp3_board_hd.py): u16 cols, rows, tile w, tile h at 4,
           then cols x rows CMPR tiles row by row from 32 (2304 x 1728 = 4 x 4 tiles of 576 x 432, same memory) */
        u16 hd0 = PpcLoadBe16(pic + 4);
        u16 hd1 = PpcLoadBe16(pic + 6);
        u16 hd2 = PpcLoadBe16(pic + 8);
        u16 hd3 = PpcLoadBe16(pic + 10);
        u32 size = (u32)hd2 * hd3 / 2;

        if (hd0 > 0 && hd1 > 0 && hd0 * hd1 <= 16 && hd2 <= 1024 && hd3 <= 1024) {
            mp3View.picData = pic;
            mp3View.picCols = hd0;
            mp3View.picRows = hd1;
            DCFlushRange(pic, 32 + hd0 * hd1 * size);
            for (i = 0; i < hd0 * hd1; i++) {
                GXInitTexObj(&mp3View.picTex[i], pic + 32 + i * size, hd2, hd3, GX_TF_CMPR, GX_CLAMP, GX_CLAMP, GX_FALSE);
                GXInitTexObjLOD(&mp3View.picTex[i], GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
            }
            OSReport("mp3board: HD picture %d x %d tiles of %d x %d\n", hd0, hd1, hd2, hd3);
        } else {
            OSReport("mp3board: HD picture header bad\n");
            HuMemDirectFree(pic);
        }
    } else if (pic == NULL || pic[0] != 'M' || pic[1] != 'P' || pic[2] != '3' || pic[3] != 'B') {
        OSReport("mp3board: no board picture (w01 alias file %d)\n", file);
        if (pic != NULL) {
            HuMemDirectFree(pic);
        }
    } else {
        /* u16 w, h, tile w, tile h at 4 (Mario Party 3: 1152 x 864 in 576 x 432 tiles, Mario Party 1: 960 x 720 in
           480 x 360), the tiles row by row from 32 */
        u16 hdr0 = PpcLoadBe16(pic + 4);
        u16 hdr1 = PpcLoadBe16(pic + 6);
        s32 tw = PpcLoadBe16(pic + 8), th = PpcLoadBe16(pic + 10);
        u32 size = (u32)tw * th * 2;

        mp3View.picData = pic;
        mp3View.picCols = (tw > 0) ? hdr0 / tw : 0;
        mp3View.picRows = (th > 0) ? hdr1 / th : 0;
        if (mp3View.picCols * mp3View.picRows > 16) {
            mp3View.picCols = mp3View.picRows = 0;
        }
        DCFlushRange(pic, 32 + mp3View.picCols * mp3View.picRows * size);
        for (i = 0; i < mp3View.picCols * mp3View.picRows; i++) {
            GXInitTexObj(&mp3View.picTex[i], pic + 32 + i * size, tw, th, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
            GXInitTexObjLOD(&mp3View.picTex[i], GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
    }
}

/* MP2 boards thread 12-21 (Horror Land day / night): the picture changes while the board runs */
void Mp3BoardPictureSwap(s32 file)
{
    if (mp3View.picData) {
        HuDataClose(mp3View.picData);
        mp3View.picData = NULL;
    }
    mp3View.picCols = mp3View.picRows = 0;
    PictureLoad(file);
}

void Mp3BoardCreate(const Mp3BoardDef *def)
{
    u8 *pic;
    s32 i, j;

    memset(&mp3View, 0, sizeof(mp3View));
    mp3View.def = def;
    {
        /* file 4: 'CAM1' f32 picture w, h, fov, eye xyz, look xyz (MP4 units): the MP3 tutorial board (make_w37.py),
           the MP1 boards (make_w4N.py); the six MP3 boards carry a 4-byte placeholder there: Mario Party 3's camera */
        Vec eye = { 0.0f, MP3_EYE, MP3_EYE };
        Vec look = { 0.0f, 0.0f, 0.0f };
        float *cam = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, 4), HU_MEMNUM_OVL, HEAP_MODEL);

        if (cam != NULL && ((u8 *)cam)[0] == 'C' && ((u8 *)cam)[1] == 'A' && ((u8 *)cam)[2] == 'M' && ((u8 *)cam)[3] == '1') {
            float cw = PpcLoadBeF32(&cam[1]);
            float ch = PpcLoadBeF32(&cam[2]);
            float cfov = PpcLoadBeF32(&cam[3]);
            eye.x = PpcLoadBeF32(&cam[4]);
            eye.y = PpcLoadBeF32(&cam[5]);
            eye.z = PpcLoadBeF32(&cam[6]);
            look.x = PpcLoadBeF32(&cam[7]);
            look.y = PpcLoadBeF32(&cam[8]);
            look.z = PpcLoadBeF32(&cam[9]);
            PicCamSet(cw, ch, cfov, &eye, &look);
            OSReport("mp3board: picture %d x %d, camera fov %d eye (%d %d %d)\n", (s32)cw, (s32)ch, (s32)cfov,
                (s32)eye.x, (s32)eye.y, (s32)eye.z);
        } else {
            PicCamSet(1152.0f, 864.0f, 15.0f, &eye, &look);
        }
        if (cam != NULL) {
            HuDataClose(cam);
        }
    }
    mp3View.spaceNum = BoardSpaceCountGet(0);
    if (mp3View.spaceNum > MP3_SPACE_MAX) {
        mp3View.spaceNum = MP3_SPACE_MAX;
    }
    for (i = 0; i < mp3View.spaceNum; i++) {
        BoardSpace *sp = BoardSpaceGet(0, i + 1);

        if (sp == NULL) {
            continue;
        }
        /* the start space is a chain of its own in MP3: every board's start event (MBMoveNextMasuSet in
           w01-w06) sends the players on to space 0 = MP4 space 1. Chilly, Deep Bloober, Spiny and Woody data
           left the start without links (the first walk crashed going to space 0). */
        if ((sp->flag & 0x80000000) && sp->link_cnt == 0) {
            sp->link[0] = 1;
            sp->link_cnt = 1;
        }
        {
            s32 k, dup, out = 0;

            for (j = 0; j < sp->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
                dup = 0;
                for (k = 0; k < out; k++) {
                    if (sp->link[k] == sp->link[j]) {
                        dup = 1;
                        break;
                    }
                }
                if (!dup) {
                    sp->link[out] = sp->link[j];
                    mp3View.link[i][out] = sp->link[j];
                    out++;
                }
            }
            sp->link_cnt = out;
            mp3View.linkNum[i] = out;
        }
    }
    PictureLoad(1);
    mp3View.iconData = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, 2), HU_MEMNUM_OVL, HEAP_MODEL);
    if (mp3View.iconData) {
        DCFlushRange(mp3View.iconData, 128 * 128 * 4);
        GXInitTexObj(&mp3View.iconTex, mp3View.iconData, 128, 128, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&mp3View.iconTex, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInvalidateTexAll();
    }
    mp3View.typeData = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, 3), HU_MEMNUM_OVL, HEAP_MODEL);
    mp3View.zoomCur = mp3View.zoomTarget = GWBoardCustomIsMP1() ? 0.85f : 1.0f;
    mp3View.on = TRUE;
    ViewCalc();
    mp3View.obj = omAddObjEx(boardObjMan, 32300, 0, 0, -1, ViewUpdate); /* after the board camera (32258) */
    Hu3DCameraLayerHookSet(1, 0, PictureDraw);
    BoardSpaceWalkEventFuncSet(WalkEvent);
    for (i = 0; i < 4; i++) {
        BoardPlayerPreTurnHookSet(i, PreTurn);
        BoardPlayerPostTurnHookSet(i, PostTurn);
        Mp3NavApply(GWPlayer[i].space_curr, Mp3NavBackGet(i));
    }
    OSReport("mp3board: %d spaces, picture %s\n", mp3View.spaceNum, mp3View.picData ? "on" : "missing");
}

void Mp3BoardKill(void)
{
    if (!mp3View.on && mp3View.picData == NULL) {
        return;
    }
    Hu3DCameraLayerHookReset(1, 0);
    if (boardCamera.pos_calc == CamPosCalc) {
        boardCamera.pos_calc = NULL;
    }
    mp3View.on = FALSE;
    mp3View.sceneOn = FALSE;
    mp3View.cerOn = FALSE;
    if (mp3View.cerPic) {
        HuDataClose(mp3View.cerPic);
        mp3View.cerPic = NULL;
    }
    Mp3MapViewSet(FALSE);
    if (mp3View.obj) {
        omDelObjEx(boardObjMan, mp3View.obj);
        mp3View.obj = NULL;
    }
    if (mp3View.picData) {
        HuDataClose(mp3View.picData);
    }
    if (mp3View.iconData) {
        HuDataClose(mp3View.iconData);
    }
    if (mp3View.typeData) {
        HuDataClose(mp3View.typeData);
    }
    mp3View.picData = mp3View.iconData = NULL;
    mp3View.typeData = NULL;
    mp3View.def = NULL;
    mp3TurnHook = NULL;
    mp3RoundEndHook = NULL;
    mp3RollMaxHook = NULL;
    mp3Again[0] = mp3Again[1] = mp3Again[2] = mp3Again[3] = 0;
}

/* MBBackLoad of a scene picture (MP3 overlays that leave the board, e.g. koopa: Bowser's hall, HVQ dir 2): data =
   'MP3S', u16 w, u16 h at 4, GX RGB565 at 32 (it stays the caller's), drawn over the whole screen; the camera looks
   from eye to look with a vertical fov at 4:3 like MP3's 320 x 240 screen. NULL: back to the board.
   v17z417: 'MP3T' = the same with GX CMPR at 32 (upscaled ceremony pictures, 1024 x 768). */
static BOOL ScenePicOk(u8 *pic)
{
    return pic != NULL && pic[0] == 'M' && pic[1] == 'P' && pic[2] == '3' && (pic[3] == 'S' || pic[3] == 'T')
        && PpcLoadBe16(pic + 4) >= 8 && PpcLoadBe16(pic + 4) <= 1024 && PpcLoadBe16(pic + 6) >= 8 && PpcLoadBe16(pic + 6) <= 1024;
}

void Mp3SceneSet(void *data, float fov, Vec *eye, Vec *look, float nnear, float ffar)
{
    u8 *pic = data;
    u32 w, h;

    if (!ScenePicOk(pic)) {
        mp3View.sceneOn = FALSE;
        return;
    }
    w = PpcLoadBe16(pic + 4);
    h = PpcLoadBe16(pic + 6);
    DCFlushRange(pic + 32, (pic[3] == 'T') ? w * h / 2 : w * h * 2);
    GXInitTexObj(&mp3View.sceneTex, pic + 32, w, h, (pic[3] == 'T') ? GX_TF_CMPR : GX_TF_RGB565, GX_CLAMP, GX_CLAMP,
        GX_FALSE);
    GXInitTexObjLOD(&mp3View.sceneTex, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    mp3View.sceneFov = fov;
    mp3View.sceneEye = *eye;
    mp3View.sceneLook = *look;
    mp3View.sceneNear = nnear;
    mp3View.sceneFar = ffar;
    mp3View.sceneOn = TRUE;
}

/* ---- Kyle 12-20: the start and last-five-turns ceremonies on the board's ceremony picture ----
   Mario Party 3 plays both ceremonies away from the board, on a picture of their own (HVQ-FS dirs 4, 7, 10, 13, 16,
   19: the board's people on a stand behind a white arrow path; overlays opboard func_80107E58 and last5
   func_801073B0 MBBackLoad it with near/far 1000/10000). Its camera is the picture's (dir file 0: eye (0, 82, 820)
   x 5 = (0, 410, 4100), looking at (0, 0, 0), fov 20, 4:3). opboard puts the players in a row at x -300..300,
   z 2000 and walks them on to z 2250-2450; the Millennium Star comes down behind them at z 1750.
   Here Mario Party 4's own ceremony (start.c / last5.c: the drop, the host, the dice, the Lottery wheel and roulette)
   runs where it always does, at the start space, and only the view changes: the picture fills the screen and
   camera 0 is MP3's ceremony camera placed so the players' row lands where MP3's stands (MP3 z 2250 at the start,
   2000 for the last five turns, whose host and wheel stand further apart). MP3 characters are about as tall in
   MP3 units (Mario 150) as MP4's in MP4 units, so one MP3 unit = MP3_CER_U MP4 units. Near/far keep only a slab
   around the ceremony, so board things near the start space stay out of the picture.
   Picture: file MP3_FILE_CEREMONY of the board's archive (add_mp3ceremony.py). Without it nothing changes. */
#define MP3_CER_U 1.0f
#define MP3_CER_EYE_Y 410.0f
#define MP3_CER_EYE_Z 4100.0f
#define MP3_CER_FOV 20.0f
#define MP3_CER_NEAR 1300.0f
#define MP3_CER_FAR 2900.0f
#define MP3_CER_WIPE 32 /* MP3: white WipeCreateIn(11, 16) at 30 frames a second */

static void CerWipe(s32 mode)
{
    WipeColorSet(255, 255, 255);
    WipeCreate(mode, WIPE_TYPE_NORMAL, MP3_CER_WIPE);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

BOOL Mp3CeremonyOn(void)
{
    return mp3View.on && mp3View.cerOn;
}

BOOL Mp3CeremonyBegin(s32 kind, Vec *startPos, BOOL wipe)
{
    u8 *pic;
    Vec eye, look;
    float mp3z;

    if (!mp3View.on || mp3View.cerOn || startPos == NULL) {
        return FALSE;
    }
    if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) <= MP3_FILE_CEREMONY) {
        OSReport("mp3board: no ceremony picture (board file has no file %d), board view kept\n", MP3_FILE_CEREMONY);
        return FALSE;
    }
    pic = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP3_FILE_CEREMONY), HU_MEMNUM_OVL, HEAP_MODEL);
    if (!ScenePicOk(pic)) {
        OSReport("mp3board: ceremony picture (file %d) missing or bad, board view kept\n", MP3_FILE_CEREMONY);
        if (pic != NULL) {
            HuDataClose(pic);
        }
        return FALSE;
    }
    if (wipe) {
        CerWipe(WIPE_MODE_OUT);
    }
    if (kind == MP3_CEREMONY_LAST5) {
        /* last5.c: host at start + (150, 0, 100), Lottery wheel at (-300, 0, -50), the drawn player beside the host */
        look.x = startPos->x - 75.0f;
        look.y = startPos->y;
        look.z = startPos->z + 25.0f;
        mp3z = 2000.0f;
    }
    else {
        /* start.c: the players drop in a row at start + (150 +- 202, 0, 250), the host at (150, 0, -50) */
        look.x = startPos->x + 150.0f;
        look.y = startPos->y;
        look.z = startPos->z + 250.0f;
        mp3z = 2250.0f;
    }
    look.z -= mp3z * MP3_CER_U;
    eye.x = look.x;
    eye.y = look.y + MP3_CER_EYE_Y * MP3_CER_U;
    eye.z = look.z + MP3_CER_EYE_Z * MP3_CER_U;
    Mp3SceneSet(pic, MP3_CER_FOV, &eye, &look, MP3_CER_NEAR * MP3_CER_U, MP3_CER_FAR * MP3_CER_U);
    mp3View.cerPic = pic;
    mp3View.cerKind = kind;
    mp3View.cerOn = TRUE;
    OSReport("mp3board: ceremony %d on the ceremony picture (%c %d x %d)\n", kind, pic[3], PpcLoadBe16(pic + 4), PpcLoadBe16(pic + 6));
    if (wipe) {
        CerWipe(WIPE_MODE_IN);
    }
    return TRUE;
}

void Mp3CeremonyEnd(BOOL wipe)
{
    s32 i;

    if (!mp3View.cerOn) {
        return;
    }
    if (wipe) {
        CerWipe(WIPE_MODE_OUT);
    }
    Mp3SceneSet(NULL, 0.0f, NULL, NULL, 0.0f, 0.0f);
    mp3View.cerOn = FALSE;
    if (mp3View.cerPic) {
        HuDataClose(mp3View.cerPic);
        mp3View.cerPic = NULL;
    }
    if (mp3View.cerKind == MP3_CEREMONY_START) {
        /* back on the board picture: everyone stands on the start space (MP3 MBPlayerPosRestoreAll) */
        for (i = 0; i < 4; i++) {
            BoardPlayerCornerPosSet(i);
        }
    }
    if (wipe) {
        CerWipe(WIPE_MODE_IN);
    }
}

/* ---- Kyle 12-20: Mario Party 3's board map in the overhead map view ----
   MP3's pause map (HVQ-FS dirs 5, 8, 11, 14, 17, 20) is the whole board picture darkened, with the paths in white
   and the way arrows in yellow, 320 x 240, rendered with the board picture's own camera (its dir file 0 = the
   board's: fov 15, eye (0, 300, 300) x 10). view.c ExecOverheadView (R on the dice) turns it on once the camera
   is out over the whole board and off before the camera goes back: the view fits the whole picture and the map
   is drawn in its place, so player arrows and the Star arrow still point at the right spots. No spaces are drawn
   on it, like MP3. Picture = file MP3_FILE_MAP of the board's archive ('MP3S' 640 x 480 RGB565 or 'MP3T'
   1024 x 768 CMPR, add_mp3map.py), read only while the map is shown. Without it the board picture stays. */
BOOL Mp3MapViewOn(void)
{
    return mp3View.on && mp3View.mapOn;
}

void Mp3MapViewSet(BOOL on)
{
    u8 *pic;
    u32 w, h;

    if (!on) {
        mp3View.mapOn = FALSE;
        if (mp3View.mapPic) {
            HuDataClose(mp3View.mapPic);
            mp3View.mapPic = NULL;
        }
        return;
    }
    if (!mp3View.on || mp3View.mapOn || mp3View.sceneOn) {
        return;
    }
    if (HuDataDirFileCountGet(DATA_MAKE_NUM(DATADIR_W01, 0)) <= MP3_FILE_MAP) {
        OSReport("mp3board: no board map (board file has no file %d)\n", MP3_FILE_MAP);
        return;
    }
    pic = HuDataSelHeapReadNum(DATA_MAKE_NUM(DATADIR_W01, MP3_FILE_MAP), HU_MEMNUM_OVL, HEAP_MODEL);
    if (!ScenePicOk(pic)) {
        OSReport("mp3board: board map (file %d) missing or bad\n", MP3_FILE_MAP);
        if (pic != NULL) {
            HuDataClose(pic);
        }
        return;
    }
    w = PpcLoadBe16(pic + 4);
    h = PpcLoadBe16(pic + 6);
    DCFlushRange(pic + 32, (pic[3] == 'T') ? w * h / 2 : w * h * 2);
    GXInitTexObj(&mp3View.mapTex, pic + 32, w, h, (pic[3] == 'T') ? GX_TF_CMPR : GX_TF_RGB565, GX_CLAMP, GX_CLAMP,
        GX_FALSE);
    GXInitTexObjLOD(&mp3View.mapTex, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
    mp3View.mapPic = pic;
    mp3View.mapOn = TRUE;
    ViewCalc();
    OSReport("mp3board: board map on (%c %d x %d)\n", pic[3], w, h);
}

/* called only from REL code: listed here so the linker keeps them (no config.yml force_active line) */
void *mp3BoardKeep[] = {
    (void *)Mp3BoardCreate, (void *)Mp3BoardKill, (void *)Mp3ViewZoomSet, (void *)Mp3ViewPicturePosGet,
    (void *)Mp3NavLinksSet, (void *)Mp3SpaceTypeSet, (void *)Mp3NavBackGet, (void *)Mp3NavBackSet, (void *)Mp3NavApply,
    (void *)Mp3ViewZoomMotStart, (void *)Mp3ViewZoomCurSet, (void *)Mp3ViewZoomMotDone, (void *)Mp3ViewZoomMotWait,
    (void *)Mp3SpaceDispSet, (void *)Mp3OverlaySet, (void *)Mp3SceneSet,
    (void *)BoardMusStartFallback, (void *)HuAudMp3BoardBankSet,
    (void *)Mp3TurnHookSet, (void *)Mp3AgainSet, (void *)Item3MesGet,
    (void *)Mp3RoundEndHookSet, (void *)Item2BombDice,
    (void *)Mp3PlayerStop, (void *)Mp3StandUp, (void *)Mp3StandDown,
};
