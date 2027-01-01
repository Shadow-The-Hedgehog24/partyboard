/* Mario Party 3 Skeleton Key gates on Mario Party 4's boards (Kyle 2026-12-16: "On mp4 boards we can remove
 * the mini mushroom pipe and put a gate there for the skeleton key"), see item3.h.
 *
 * MP4's Mini Mushroom pipes are spaces with flag 0x20000000: a junction offers the link into one only to a
 * mini player (player.c), and stepping on it hops the player to its link[0] (space.c ExecPipeSpace).
 * With MP3 items on MP4's own boards each such space is an MP3 gate instead:
 *   reaching the space before a gate with a Skeleton Key, the key asks (MP3 0x4103: Open It / Don't Open It /
 *   View Map); "Open It" (0x4104) spends the key and the gate space loses its pipe flag for this move, so
 *   the junction offers it like any path; "Don't" (0x4105) keeps the key and the gate closed.
 *   stepping on the open gate takes the player through to the far side (the pipe's own hop).
 *   at the end of the move every gate is closed again (MP3's gates lock again too).
 * Without a key nothing changes: the path stays shut. */
#include "game/board/item3.h"
#include "game/board/mp3board.h"
#include "game/board/item2.h"
#include "game/audio.h"
#include "game/board/model.h"
#include "game/hsfman.h"
#include "ext_math.h"
#include "game/board/com.h"
#include "game/board/main.h"
#include "game/board/player.h"
#include "game/board/space.h"
#include "game/board/view.h"
#include "game/board/window.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "dolphin/os.h"
#include "string.h"

#define ITEM3_GATE_MAX 16
#define ITEM3_PIPE_FLAG 0x20000000

static s16 item3GateOpen[ITEM3_GATE_MAX]; /* gate spaces opened this move (their pipe flag is off) */
static s32 item3GateOpenNum;

/* ---- the gate models -------------------------------------------------------------------------
 * MP3 has one gate design per board (shared_board model table entries 38-43, ROM dir 0x13): a frame with
 * two doors that swing open about Y (data/mp3item.bin files ITEM3_FILE_GATE.., make_mp3item.py: frame,
 * door 0, door 1, each door at its pivot and closed). MP4's boards get the MP3 gate closest in theme.
 * Opening swings both doors away from the walker over 15 frames (MP3 motion length), like MP3's. */
#define ITEM3_GATE_SCALE 0.5f /* MP3's gates are 690 wide; MP4's pipes 200: the path stays a path */
#define ITEM3_GATE_MDL_MAX 4
#define ITEM3_GATE_OPEN_TIME 15
#define ITEM3_GATE_CLOSE_TIME 10

typedef struct {
    float open;     /* degrees each door swings (MP3 FORM rest pose: 75 or 120) */
    float doorX[2]; /* door pivots in the gate's own space (MP3 units) */
    float doorY[2];
} ITEM3GATEKIND;

static const ITEM3GATEKIND item3GateKind[6] = {
    { 75.0f, { -175.0f, 175.0f }, { 202.6f, 202.6f } }, /* Chilly Waters 0x162 */
    { 75.0f, { 175.0f, -175.0f }, { 200.0f, 200.0f } }, /* Deep Bloober Sea 0x167 */
    { 120.0f, { 175.0f, -175.0f }, { 300.0f, 300.0f } }, /* Spiny Desert 0x16E */
    { 120.0f, { 175.0f, -175.0f }, { 300.0f, 300.0f } }, /* Woody Woods 0x175 */
    { 75.0f, { -175.0f, 175.0f }, { 0.0f, 0.0f } }, /* Creepy Cavern 0x17F */
    { 120.0f, { 175.0f, -175.0f }, { 300.0f, 300.0f } }, /* Waluigi's Island 0x183 */
};

/* MP4 board -> MP3 gate: Toad's Midway Madness: Waluigi's Island (the machine), Goomba's Greedy Gala: Chilly
   Waters (the jewel), Shy Guy's Jungle Jam: Woody Woods, Boo's Haunted Bash: Spiny Desert (bones),
   Koopa's Seaside Soiree: Deep Bloober Sea (the shell), Bowser's Gnarly Party: Creepy Cavern */
static const s8 item3GateKindOfBoard[6] = { 5, 0, 3, 2, 1, 4 };

typedef struct {
    s16 space;
    s16 frame;
    s16 door[2];
    float yaw;
    float ang; /* how far open, 0..1 */
    Vec pos;
} ITEM3GATEMDL;

static ITEM3GATEMDL item3GateMdl[ITEM3_GATE_MDL_MAX];
static s32 item3GateMdlNum;
static s32 item3GateKindNow = -1;

/* MP2 items (item2.h) use the same gates: MP2's own key and lines (MP2 0x13 Open It / Don't Open It / View Map,
   0x14 opened, 0x15 kept) beside the key's face */
static s8 Item3GateKeyItem(void)
{
    return Item2On() ? ITEM2_ITEM(ITEM2_SKELETON_KEY) : ITEM3_ITEM(ITEM3_SKELETON_KEY);
}

static u32 Item3GateMes(s32 n)
{
    return Item2On() ? Item2MesGet(0x13 + n) : Item3MesGet(0x4103 + n);
}

static s32 Item3GatePortrait(u32 mes)
{
    return Item2On() ? Item2WinPortrait(ITEM2_PORTRAIT_GATE) : Item3WinPortrait(mes);
}

static BOOL Item3GatesHere(void)
{
    return (Item3On() || Item2On()) && GWBoardCustomGet() == GW_BOARD_CUSTOM_NONE
        && GWBoardGet() != BOARD_ID_EXTRA1 && GWBoardGet() != BOARD_ID_EXTRA2;
}

BOOL Item3GateOpenIs(s32 space)
{
    s32 i;

    for (i = 0; i < item3GateOpenNum; i++) {
        if (item3GateOpen[i] == space) {
            return TRUE;
        }
    }
    return FALSE;
}

static ITEM3GATEMDL *Item3GateMdlGet(s32 space)
{
    s32 i;

    for (i = 0; i < item3GateMdlNum; i++) {
        if (item3GateMdl[i].space == space) {
            return &item3GateMdl[i];
        }
    }
    return NULL;
}

static void Item3GateDoorsSet(ITEM3GATEMDL *g)
{
    const ITEM3GATEKIND *k = &item3GateKind[item3GateKindNow];
    float s = sind(g->yaw);
    float c = cosd(g->yaw);
    float x;
    float y;
    float sign;
    s32 d;

    for (d = 0; d < 2; d++) {
        if (g->door[d] < 0) {
            continue;
        }
        x = k->doorX[d] * ITEM3_GATE_SCALE;
        y = k->doorY[d] * ITEM3_GATE_SCALE;
        /* the gate's +z points along the shortcut: both doors swing that way (away from the walker) */
        sign = (k->doorX[d] < 0.0f) ? -1.0f : 1.0f;
        BoardModelPosSet(g->door[d], g->pos.x + x * c, g->pos.y + y, g->pos.z - x * s);
        BoardModelRotSet(g->door[d], 0.0f, g->yaw + sign * k->open * g->ang, 0.0f);
    }
}

/* swing a gate's doors from where they are to 'to' (0 shut, 1 open) */
static void Item3GateSwing(ITEM3GATEMDL *g, float to, s32 time)
{
    float from = g->ang;
    s32 t;

    for (t = 1; t <= time; t++) {
        g->ang = from + (to - from) * t / time;
        Item3GateDoorsSet(g);
        HuPrcVSleep();
    }
}

/* MP4's pipe at a pipe space: the meshes named like the boards' pipes (w01-w03 "obj1", w04-w06 "dokaA"/"dokaB",
   found on the Deck 12-16) whose middle stands on the space. Hidden while the MP3 gate is there. */
static void Item3GatePipeHide(Vec *at)
{
    HU3DMODEL *m;
    HSFOBJECT *o;
    HSFOBJECT *p;
    HuVecF *v;
    Vec c;
    s32 i;
    s32 j;
    s32 n;

    for (i = 0; i < HU3D_MODEL_MAX; i++) {
        m = &Hu3DData[i];
        if (m->hsf == NULL || (m->attr & HU3D_ATTR_HOOKFUNC)) {
            continue;
        }
        for (j = 0; j < m->hsf->objectNum; j++) {
            o = &m->hsf->object[j];
            if (o->type != HSF_OBJ_MESH || o->name == NULL || o->constData == NULL || o->mesh.vertex == NULL
                || (strcmp(o->name, "obj1") != 0 && strcmp(o->name, "dokaA") != 0 && strcmp(o->name, "dokaB") != 0)) {
                continue;
            }
            v = o->mesh.vertex->data;
            c.x = c.y = c.z = 0.0f;
            for (n = 0; n < o->mesh.vertex->count; n++) {
                c.x += v[n].x;
                c.z += v[n].z;
            }
            if (n == 0) {
                continue;
            }
            c.x /= n;
            c.z /= n;
            for (p = o; p != NULL; p = p->mesh.parent) {
                c.x += p->mesh.base.pos.x;
                c.z += p->mesh.base.pos.z;
                if (p->mesh.parent == p) {
                    break;
                }
            }
            c.x += m->pos.x;
            c.z += m->pos.z;
            if ((c.x - at->x) * (c.x - at->x) + (c.z - at->z) * (c.z - at->z) < 160.0f * 160.0f) {
                ((HSFCONSTDATA *)o->constData)->attr |= HU3D_CONST_DISPOFF;
                OSReport("item3: pipe '%s' of model %d hidden for the MP3 gate\n", o->name, i);
            }
        }
    }
}

/* shop.c BoardShopInit (after the board's own models): an MP3 gate on every Mini Mushroom pipe */
void Item3GateBoardInit(void)
{
    ITEM3GATEMDL *g;
    BoardSpace *sp;
    Vec to;
    s32 file;
    s32 i;
    s32 d;

    item3GateMdlNum = 0;
    item3GateKindNow = -1;
    if (!Item3GatesHere() || GWBoardGet() < BOARD_ID_MAIN1 || GWBoardGet() > BOARD_ID_MAIN6
        || Item3FileCount() < ITEM3_FILE_GATE + 3 * 6) {
        return; /* no gate models in this data/mp3item.bin: the pipes stay (the gate rule still works) */
    }
    item3GateKindNow = item3GateKindOfBoard[GWBoardGet() - BOARD_ID_MAIN1];
    file = ITEM3_FILE_GATE + 3 * item3GateKindNow;
    for (i = 1; i <= BoardSpaceCountGet(0) && item3GateMdlNum < ITEM3_GATE_MDL_MAX; i++) {
        sp = BoardSpaceGet(0, i);
        if (!(sp->flag & ITEM3_PIPE_FLAG) || sp->link_cnt == 0) {
            continue;
        }
        g = &item3GateMdl[item3GateMdlNum++];
        g->space = i;
        g->pos = sp->pos;
        BoardSpacePosGet(0, sp->link[0], &to);
        g->yaw = 90.0f - atan2d(to.z - g->pos.z, to.x - g->pos.x);
        g->ang = 0.0f;
        g->frame = BoardModelCreate(Item3DataNum(file), NULL, 0);
        BoardModelPosSetV(g->frame, &g->pos);
        BoardModelRotSet(g->frame, 0.0f, g->yaw, 0.0f);
        BoardModelScaleSet(g->frame, ITEM3_GATE_SCALE, ITEM3_GATE_SCALE, ITEM3_GATE_SCALE);
        for (d = 0; d < 2; d++) {
            g->door[d] = BoardModelCreate(Item3DataNum(file + 1 + d), NULL, 0);
            BoardModelScaleSet(g->door[d], ITEM3_GATE_SCALE, ITEM3_GATE_SCALE, ITEM3_GATE_SCALE);
        }
        Item3GateDoorsSet(g);
        Item3GatePipeHide(&g->pos);
    }
}

/* shop.c BoardShopKill */
void Item3GateBoardKill(void)
{
    s32 i;
    s32 d;

    for (i = 0; i < item3GateMdlNum; i++) {
        if (item3GateMdl[i].frame >= 0) {
            BoardModelKill(item3GateMdl[i].frame);
        }
        for (d = 0; d < 2; d++) {
            if (item3GateMdl[i].door[d] >= 0) {
                BoardModelKill(item3GateMdl[i].door[d]);
            }
        }
    }
    item3GateMdlNum = 0;
    item3GateKindNow = -1;
}

/* the CPU opens a gate most of the time when the Star lies beyond (MP3 CPUs open the gates on the Star's side) */
static BOOL Item3GateComOpen(s32 player)
{
    (void)player;
    return BoardRandMod(100) < 70;
}

/* the key's question at a space that links to a closed gate */
static void Item3GateAsk(s32 player, s32 space)
{
    BoardSpace *s = BoardSpaceGet(0, space);
    s32 gate = -1;
    s32 slot;
    s32 choice;
    s32 i;

    if (s == NULL) {
        return;
    }
    for (i = 0; i < s->link_cnt; i++) {
        if (BoardSpaceFlagGet(0, s->link[i]) & ITEM3_PIPE_FLAG) {
            gate = s->link[i];
            break;
        }
    }
    if (gate < 0 || item3GateOpenNum >= ITEM3_GATE_MAX) {
        return;
    }
    for (slot = 0; slot < 3; slot++) {
        if (GWPlayer[player].items[slot] == Item3GateKeyItem()) {
            break;
        }
    }
    if (slot >= 3) {
        return;
    }
    Mp3PlayerStop(player); /* stand still while the key asks (MP4 boards' gates too) */
    while (1) {
        BoardWinCreateChoice(2, Item3GateMes(0), Item3GatePortrait(Item3GateMes(0)), GWPlayer[player].com ? (Item3GateComOpen(player) ? 0 : 1) : 0);
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == 2) {
            BoardViewMapExec(player);
            continue;
        }
        break;
    }
    if (choice != 0) {
        BoardWinCreate(2, Item3GateMes(2), Item3GatePortrait(Item3GateMes(2)));
        BoardWinWait();
        BoardWinKill();
        return;
    }
    BoardWinCreate(2, Item3GateMes(1), Item3GatePortrait(Item3GateMes(1)));
    BoardWinWait();
    BoardWinKill();
    BoardPlayerItemRemove(player, slot);
    BoardSpaceGet(0, gate)->flag &= ~ITEM3_PIPE_FLAG;
    item3GateOpen[item3GateOpenNum++] = gate;
    if (Item2On()) {
        Item2SePlay(ITEM2_SE_GATE);
    } else {
        Item3SePlay(ITEM3_SE_GATE);
    }
    if (Item3GateMdlGet(gate) != NULL) {
        Item3GateSwing(Item3GateMdlGet(gate), 1.0f, ITEM3_GATE_OPEN_TIME);
    }
}

/* space.c BoardSpaceWalkExec, every step: at the space before a closed gate the key asks. Always FALSE now
   (TRUE would make space.c hop the player like a pipe). */
BOOL Item3GateWalkExec(s32 player, s32 space)
{
    if (!Item3GatesHere()) {
        return FALSE;
    }
    if (Item3GateOpenIs(space)) {
        /* an open gate is a plain uncounted space (type 0, pipe flag off): the player walks on through it to
           its link like on any path (MP4's pipe hop would jump out of a pipe top that is not there) */
        return FALSE;
    }
    Item3GateAsk(player, space);
    return FALSE;
}

/* player.c BoardPlayerTurnExec, after the roll: the player may already stand before a gate */
void Item3GateMoveStart(s32 player)
{
    item3GateOpenNum = 0;
    if (Item3GatesHere()) {
        Item3GateAsk(player, GWPlayer[player].space_curr);
    }
}

/* ...and after the move: the gates lock again */
void Item3GateMoveEnd(void)
{
    s32 i;

    for (i = 0; i < item3GateOpenNum; i++) {
        BoardSpaceGet(0, item3GateOpen[i])->flag |= ITEM3_PIPE_FLAG;
        if (Item3GateMdlGet(item3GateOpen[i]) != NULL && Item3GateMdlGet(item3GateOpen[i])->ang > 0.0f) {
            if (Item2On()) {
                Item2SePlay(ITEM2_SE_GATE_SHUT);
            } else {
                Item3SePlay(ITEM3_SE_GATE);
            }
            Item3GateSwing(Item3GateMdlGet(item3GateOpen[i]), 0.0f, ITEM3_GATE_CLOSE_TIME);
        }
    }
    item3GateOpenNum = 0;
}

/* MP3 boards (Chilly Waters thread, Mp3GateKeyAsk): the key's question at one of the board's own gates.
   TRUE: the key opened it (and is gone). Without a key MP3 says so (0x4106). */
BOOL Item3GateKeyAsk(s32 player)
{
    s32 slot;
    s32 choice;

    Mp3PlayerStop(player); /* Kyle 12-17: he kept running at the gate doors while the key asked */
    for (slot = 0; slot < 3; slot++) {
        if (GWPlayer[player].items[slot] == Item3GateKeyItem()) {
            break;
        }
    }
    if (slot >= 3) {
        BoardWinCreate(2, Item3MesGet(0x4106), Item3WinPortrait(Item3MesGet(0x4106)));
        BoardWinWait();
        BoardWinKill();
        return FALSE;
    }
    while (1) {
        BoardWinCreateChoice(2, Item3GateMes(0), Item3GatePortrait(Item3GateMes(0)), GWPlayer[player].com ? (Item3GateComOpen(player) ? 0 : 1) : 0);
        if (GWPlayer[player].com) {
            BoardComKeySetUp();
        }
        BoardWinWait();
        BoardWinKill();
        HuPrcVSleep();
        choice = BoardWinChoiceGet();
        if (choice == 2) {
            BoardViewMapExec(player);
            continue;
        }
        break;
    }
    BoardWinCreate(2, Item3GateMes((choice == 0) ? 1 : 2), Item3GatePortrait(Item3GateMes((choice == 0) ? 1 : 2)));
    BoardWinWait();
    BoardWinKill();
    if (choice != 0) {
        return FALSE;
    }
    BoardPlayerItemRemove(player, slot);
    return TRUE;
}
