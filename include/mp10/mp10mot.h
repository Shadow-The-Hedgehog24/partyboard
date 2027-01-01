/* Mario Party 10 moves on this mod's characters (src/REL/mp10/lib/mp10mot.c, data/mp10mot_<who>.bin).
 *
 *     s16 mot = Mp10CharMotionCreate(charNo, model, MP10MOT_LOOK00, 0);
 *     Hu3DMotionSet(model, mot);
 *     Hu3DModelAttrSet(model, HU3D_MOTATTR_LOOP);
 *
 * The motion belongs to the caller, like one made with Hu3DJointMotion: Hu3DMotionKill it, or leave it to
 * Hu3DAllKill at the end of the scene. Do not give it to CharMotionKill, CharMotionNoSet or CharMotionVoiceOnSet:
 * it is not in the character's own list, so it plays no MP4 voice or footstep by itself. One read costs two disc
 * reads and the memory of that one move (20 to 150 KB); the archive is never loaded whole.
 *
 * The moves fit the bodies of CHAR_MODEL0 and CHAR_MODEL1 (all bones). CHAR_MODEL2 and 3 lack fingers: the rest of
 * the body still moves. The N64 bodies use the same bones and work too. */
#ifndef MP10MOT_H
#define MP10MOT_H

#include "dolphin.h"
#include "game/hu3d.h"
#include "mp10/mp10mot_id.h"

/* MP10WHO_... of the body a character number wears in this game, -1 when MP10 has no moves for it (Boo, Birdo, Dry
 * Bones, Koopa Troopa, Koopa Kid, Lancelot, Shadow, Pangoro). Playable Bowser gives MP10WHO_BOWSER, whose moves are
 * MP10BK_..., not MP10MOT_.... */
s16 Mp10MotWho(s16 charNo);

/* the character has this move and its archive is on the disc */
BOOL Mp10MotHave(s16 who, s16 move);

/* the move is meant to repeat (set HU3D_MOTATTR_LOOP yourself) */
BOOL Mp10MotLoops(s16 who, s16 move);

/* "load MP10 move N for character C as a motion" for any model with C's bones; HU3D_MOTID_NONE if there is none */
HU3DMOTID Mp10MotCreate(HU3DMODELID model, s16 who, s16 move);

/* The same for a player's character: the MP10 move, or MP4's own move mp4No of that character (its number in
 * mariomot.bin; 0 = standing) for a guest without MP10 moves, so nobody ever stands in a T-pose. */
HU3DMOTID Mp10CharMotionCreate(s16 charNo, HU3DMODELID model, s16 move, s16 mp4No);

#endif
