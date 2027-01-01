#include "dolphin.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/wipe.h"

/* v17z220 diagnostic for Oil Crisis (m719): Kyle sees only a white screen, the game does not
   freeze. Called once per frame by the camera object m719_f1_11E4. Every 60 frames (10 reports)
   it logs the wipe state, the camera globals and camera 0; on reports 1, 2 and 5 it also lists
   every live model (attr, camera bits, layer, position, scale). Look for "m719 dbg". */
static s32 m719DbgFrame;
static s32 m719DbgReports;

void m719_Dbg(void)
{
    HU3DCAMERA *cam = &Hu3DCamera[0];
    s32 i;

    if ((m719DbgFrame++ % 60) != 0 || m719DbgReports >= 10) {
        return;
    }
    m719DbgReports++;
    OSReport("m719 dbg frame %d wipe mode %d type %d stat %d col %d,%d,%d,%d shadowF %d\n",
        m719DbgFrame - 1, wipeData.mode, wipeData.type, wipeData.stat, wipeData.color.r,
        wipeData.color.g, wipeData.color.b, wipeData.color.a, Hu3DShadowF);
    OSReport("m719 dbg zoom %d center %d %d %d rot %d %d %d\n", (s32)CZoom, (s32)Center.x,
        (s32)Center.y, (s32)Center.z, (s32)CRot.x, (s32)CRot.y, (s32)CRot.z);
    OSReport("m719 dbg cam0 fov %d near %d far %d asp100 %d pos %d %d %d tgt %d %d %d vp %d %d %d %d\n",
        (s32)cam->fov, (s32)cam->nnear, (s32)cam->ffar, (s32)(cam->aspect * 100.0f), (s32)cam->pos.x,
        (s32)cam->pos.y, (s32)cam->pos.z, (s32)cam->target.x, (s32)cam->target.y, (s32)cam->target.z,
        (s32)cam->viewportX, (s32)cam->viewportY, (s32)cam->viewportW, (s32)cam->viewportH);
    if (m719DbgReports != 1 && m719DbgReports != 2 && m719DbgReports != 5) {
        return;
    }
    for (i = 0; i < 0x200; i++) {
        HU3DMODEL *m = &Hu3DData[i];
        if (m->hsf == NULL) {
            continue;
        }
        OSReport("m719 dbg mdl %d attr %08x cam %x layer %d pos %d %d %d scl100 %d %d %d\n", i,
            m->attr, m->cameraBit, m->layerNo, (s32)m->pos.x, (s32)m->pos.y, (s32)m->pos.z,
            (s32)(m->scale.x * 100.0f), (s32)(m->scale.y * 100.0f), (s32)(m->scale.z * 100.0f));
    }
}
