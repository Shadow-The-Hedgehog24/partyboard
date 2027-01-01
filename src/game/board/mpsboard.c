#include "game/board/ally.h"
/* Mario Party Superstars boards, the part in main.dol. See include/game/board/mpsboard.h. */
#include "game/board/mpsboard.h"
#include "game/board/player.h"
#include "game/board/orb.h"
#include "game/board/window.h"
#include "ext_math.h"
#include "string.h"

s32 (*mpsPickHook)(s32 player, s32 to);
BOOL (*mpsMoveStartHook)(s32 player);
s32 (*mpsStarNextHook)(void);
void (*mpsLast5Hook)(void);
s32 (*mpsMusHook)(s32 kind, s32 no);
s16 mpsVsResult[4];
s8 mpsVsState;
BOOL (*mpsStarShowHook)(s32 player);

/* MEASURED in Superstars (camera solved from its own pictures, 0.3 and 1.7 pixels off): turn view = field of view 25,
   pitch 35, 15 m away, looking 2 m over the player; map view = pitch 42, 102 m away.
   GUESS: walking uses the turn view; the two close-ups (rows 2 and 3) keep MP4's proportions; map scroll borders. */
static const MpsCamera mpsCamera[GW_BOARD_CUSTOM_MPS_LAST - GW_BOARD_CUSTOM_MPS_FIRST + 1] = {
    { { { 0, 0, 25 }, { -35, 1500, 25 }, { -35, 1300, 25 }, { -35, 1150, 25 }, { -42, 10200, 25 }, { -35, 1500, 25 } },
        200.0f, -3600.0f, 3450.0f, -1550.0f, 2450.0f, -42.0f, 10200.0f, 225.0f }, /* Yoshi's Tropical Island */
    { { { 0, 0, 25 }, { -35, 1500, 25 }, { -35, 1300, 25 }, { -35, 1150, 25 }, { -42, 10200, 25 }, { -35, 1500, 25 } },
        200.0f, -1900.0f, 4000.0f, -2100.0f, 2600.0f, -42.0f, 10200.0f, 0.0f }, /* Peach's Birthday Cake */
    { { { 0, 0, 25 }, { -35, 1500, 25 }, { -35, 1300, 25 }, { -35, 1150, 25 }, { -42, 10200, 25 }, { -35, 1500, 25 } },
        200.0f, -2750.0f, 2750.0f, -2450.0f, 2700.0f, -42.0f, 10200.0f, 0.0f }, /* Space Land */
    { { { 0, 0, 25 }, { -35, 1500, 25 }, { -35, 1300, 25 }, { -35, 1150, 25 }, { -42, 10200, 25 }, { -35, 1500, 25 } },
        200.0f, -2350.0f, 3150.0f, -2250.0f, 2300.0f, -42.0f, 10200.0f, 0.0f }, /* Horror Land */
    { { { 0, 0, 25 }, { -35, 1500, 25 }, { -35, 1300, 25 }, { -35, 1150, 25 }, { -42, 10200, 25 }, { -35, 1500, 25 } },
        200.0f, -2900.0f, 2700.0f, -2150.0f, 2150.0f, -42.0f, 10200.0f, 0.0f }, /* Woody Woods */
};

/* spaces where the board itself stands between the turn camera and the player (conv/sight.py works them out from the
   board model): there the camera looks down more steeply, by this many degrees, less towards the rim (OURS) */
typedef struct {
    s16 board;
    float x, z, r, deg;
} MpsClear;
static const MpsClear mpsClear[] = {
    { GW_BOARD_CUSTOM_MPS_YOSHI, 798.0f, -1626.0f, 330.0f, 6.0f }, /* behind the melon and the star fruit */
};

static float MpsClearGet(const Vec *at)
{
    s32 i;
    float dx, dz, d;

    for (i = 0; i < (s32)(sizeof(mpsClear) / sizeof(mpsClear[0])); i++) {
        dx = at->x - mpsClear[i].x;
        dz = at->z - mpsClear[i].z;
        d = 1.0f - (dx * dx + dz * dz) / (mpsClear[i].r * mpsClear[i].r);
        if (mpsClear[i].board == GWBoardCustomGet() && d > 0.0f) {
            return mpsClear[i].deg * ((d > 0.5f) ? 1.0f : d * 2.0f);
        }
    }
    return 0.0f;
}

/* main.c's own table, kept while a Superstars board plays */
static MpsView viewKeep[6];
static s32 viewKept;

BOOL MpsVsResultTake(void)
{
    s32 i;

    if (mpsVsState != 1 || !GWBoardCustomIsMPS() || !_CheckFlag(FLAG_ID_MAKE(1, 4))) {
        return FALSE;
    }
    for (i = 0; i < 4; i++) {
        mpsVsResult[i] = GWPlayer[i].coin_win + GWPlayer[i].coin_collect; /* coin games count what was picked up */
        GWPlayer[i].coin_win = 0;
        GWPlayer[i].coin_collect = 0;
    }
    mpsVsState = 2;
    return TRUE;
}

/* Superstars' own words when a board opens (hs_bd00 - hs_bd05.msbt). In the game another host says the first line and
   lets Toad go on; here Toad says all of it */
#define MPS_OPEN_PAGES 7
#define MPS_FACE_ROOM "\x0C\x0C\x0C\x0C" /* four tabs: the face stands there */
static const char *const mpsOpenText[GW_BOARD_CUSTOM_MPS_LAST - GW_BOARD_CUSTOM_MPS_FIRST + 1][MPS_OPEN_PAGES] = {
    { /* Yoshi's Tropical Island */
        "We've made it!\nThis is Yoshi's Tropical Island!",
        "Long ago, a passing Super Star met some\nYoshis stranded on these very islands.",
        "The Super Star stepped up and saved\nthose Yoshis. What a hero!",
        "The kindness of the Super Star\nmeant a lot to the Yoshis.",
        "It meant so much that they stayed here,\nhoping for another Super Star to appear...",
        "They've been waiting a very long time,\nbut today's their lucky day.",
        "It's time to find out who's the next Super\nStar. Let's get to it!",
    },
    { /* Peach's Birthday Cake */
        "We've made it!\nThis is Peach's Birthday Cake!",
        "This enormous cake was made for the\nbirthday of a very special princess.",
        "Even the candles are huge. Lighting\nthem all was quite the task!",
        "But what are we celebrating today, you\nask? A natural question!",
        "Isn't it obvious? A new Super Star\nis going to be born! Today, in fact!",
        "Do you understand what that means?\nWe want you to become Super Stars!",
        "Looks like you're all fired up! Good. Off\nyou march!",
    },
    { /* Space Land */
        "We've made it!\nThis is Space Land!",
        "A while ago, on this space station, which\nis kinda far away, a battle commenced...",
        "A brave Super Star vanquished an evil\nking and restored peace to the galaxy.",
        "Though the galaxy is at peace,\nsigns of trouble lurk just over the horizon.",
        "That's why, now more than ever, the\npeople of this galaxy need a savior.",
        "Will you step up and become the\nSuper Star that the people need?",
        "Excellent. I can see you're\njust the person for the job.",
    },
    { /* Horror Land */
        "We've made it!\nThis is Horror Land!",
        "A sinister magician once made a\nhome of these spooky woods...",
        "But when the Super Star drove them\naway, the forest returned to normal.",
        "Since then, some spooky spirits arrived\nand made everything, well, spooky again.",
        "If only a new Super Star would rise and\nsave the forest from its frightening fate...",
        "Now... Where oh where might we find a\nnew Super Star?",
        "Do I have to spell it out for you? Become\nthe Super Star and save our forest!",
    },
    { /* Woody Woods */
        "We've made it!\nThis is Woody Woods!",
        "If you don't watch your step, this forest\nwill send you around in circles!",
        "You see, long ago, these woods were the\nsite of a battle for the title of Super Star.",
        "But it ended without\na clear victor...",
        "And that brings us to today!",
        "It's a once-in-a-lifetime chance! No-\nonce in a millennium!",
        "Chart a course through this twisty forest.\nShow us what it means to be a Super Star!",
    },
};

/* start.c ExecStartRoll: TRUE = said, instead of Toad's welcome to his Midway Madness */

#define SMJ_OPEN_PAGES 4
static const MpsCamera smjCamera[7] = {
    { { { 0, 0, 25 }, { -35, 1650, 25 }, { -35, 1400, 25 }, { -35, 1200, 25 }, { -44, 21000, 25 }, { -35, 1650, 25 } }, 200.0f, -9500.0f, 6700.0f, -4200.0f, 4900.0f, -44.0f, 21000.0f, 350.0f, -1350.0f },
    { { { 0, 0, 25 }, { -35, 1650, 25 }, { -35, 1400, 25 }, { -35, 1200, 25 }, { -44, 17500, 25 }, { -35, 1650, 25 } }, 200.0f, -10500.0f, 200.0f, -8600.0f, -700.0f, -44.0f, 17500.0f, -4650.0f, -5200.0f },
    { { { 0, 0, 25 }, { -35, 1600, 25 }, { -35, 1380, 25 }, { -35, 1200, 25 }, { -42, 14500, 25 }, { -35, 1600, 25 } }, 200.0f, -5400.0f, 3900.0f, -3500.0f, 2900.0f, -42.0f, 14500.0f, -250.0f, -700.0f },
    { { { 0, 0, 25 }, { -35, 1750, 25 }, { -35, 1450, 25 }, { -35, 1250, 25 }, { -46, 32000, 25 }, { -35, 1750, 25 } }, 200.0f, -12800.0f, 13200.0f, -17100.0f, -300.0f, -46.0f, 32000.0f, -8670.0f, 200.0f },
    { { { 0, 0, 25 }, { -35, 1550, 25 }, { -35, 1350, 25 }, { -35, 1180, 25 }, { -42, 13500, 25 }, { -35, 1550, 25 } }, 200.0f, -3700.0f, 4200.0f, -4400.0f, 3500.0f, -42.0f, 13500.0f, -400.0f, 250.0f },
    { { { 0, 0, 25 }, { -35, 1700, 25 }, { -35, 1420, 25 }, { -35, 1220, 25 }, { -45, 24000, 25 }, { -35, 1700, 25 } }, 200.0f, -7800.0f, 8700.0f, -9000.0f, 7900.0f, -45.0f, 24000.0f, -550.0f, 450.0f },
    { { { 0, 0, 25 }, { -35, 1650, 25 }, { -35, 1400, 25 }, { -35, 1200, 25 }, { -44, 18500, 25 }, { -35, 1650, 25 } }, 200.0f, -6600.0f, 5400.0f, -6400.0f, 4700.0f, -44.0f, 18500.0f, -830.0f, -600.0f },
};

static const char *const smjOpenText[7][SMJ_OPEN_PAGES] = {
    {
        "Welcome to Goomba Lagoon!\nSun, sand, pirate ships, and a giant Goomba volcano!",
        "Watch the ocean tides! High Tide floods the\nbeach routes, while Low Tide opens them right up!",
        "And when the volcano erupts, Golden Goombas\nor fiery Lava Bubbles rain onto the island!",
        "Now let's roll the dice and see who becomes\nour Jamboree Super Star!",
    },
    {
        "Howdy, pardners! Welcome back to Western Land!",
        "Steamer the train is chugging between three\nstations -- hop aboard to ride or clear the tracks!",
        "Stop by Wiggler's Milk Saloon to call everyone\nover for a Hootenanny!",
        "Saddle up and let's find out who's the fastest\nSuper Star in the West!",
    },
    {
        "Welcome to the sky-high clouds of\nMario's Rainbow Castle!",
        "Climb the fluffy cloud paths to reach the\nrotating Castle Tower at the summit!",
        "Meet Toad at the top for a Star -- or watch out\nwhen Impostor Bowser spins around with a Ztar!",
        "Let the skyward Jamboree begin!",
    },
    {
        "Start your engines! Welcome to\nRoll 'em Raceway!",
        "Lap the high-speed circuit to collect escalating\nlap bonuses and grab Stars at the Finish Line!",
        "Fire up a Turbo Charge at the Pit Lane to blast\ndown the straightaway!",
        "3... 2... 1... GO for Super Stardom!",
    },
    {
        "Welcome to the grand three-story shopping mall,\nRainbow Galleria!",
        "Collect all four Stamps around the floors for\na 50-coin Stamp Rally bonus!",
        "And every 5th turn is a FLASH SALE -- half-price\nshops AND 10-coin Stars!",
        "Shop smart, race hard, and claim the most Stars!",
    },
    {
        "Tremble before the fiery fortress of\nKing Bowser's Keep!",
        "Watch your step on the central Bowser Byway\nas Impostor Bowser shifts the conveyor!",
        "Crack the secret passcode on Bowser's Giant Vault\nto claim every stolen coin and Star inside!",
        "Brace yourselves -- the ultimate challenge begins!",
    },
    {
        "Welcome to the cozy forest clearing of\nMega Wiggler's Tree Party!",
        "Mega Wiggler is snoozing right across the middle,\nbridging the forest paths!",
        "Ring the Wiggler Bell to move Mega Wiggler --\njust don't make him angry!",
        "Let's party under the trees and crown our Super Star!",
    },
};

BOOL MpsOpeningTalk(void)
{
    static char buf[256];
    char one[2];
    const char *src;
    s32 i;

    s32 pages;
    if (!GWBoardCustomIsMPS() && !GWBoardCustomIsSMJ()) {
        return FALSE;
    }
    pages = GWBoardCustomIsSMJ() ? SMJ_OPEN_PAGES : MPS_OPEN_PAGES;
    one[1] = 0;
    for (i = 0; i < pages; i++) {
        const char *line = GWBoardCustomIsSMJ() ? smjOpenText[GWBoardCustomSmjIndex()][i] : mpsOpenText[GWBoardCustomMpsIndex()][i];
        strcpy(buf, "\x0B" MPS_FACE_ROOM);
        for (src = line; *src != 0; src++) {
            one[0] = *src;
            OrbTextCat(buf, sizeof(buf) - 8, one); /* the game's own font codes */
            if (*src == '\n') {
                OrbTextCat(buf, sizeof(buf) - 8, MPS_FACE_ROOM);
            }
        }
        strcpy(buf + strlen(buf), "\xFF"); /* wait for A */
        BoardWinCreate(2, (uintptr_t)buf, MPS_FACE_TOAD);
        BoardWinWait();
    }
    return TRUE;
}

const MpsCamera *MpsCameraGet(void)
{
    if (GWBoardCustomIsSMJ()) {
        return &smjCamera[GWBoardCustomSmjIndex()];
    }
    if (!GWBoardCustomIsMPS()) {
        return NULL;
    }
    return &mpsCamera[GWBoardCustomMpsIndex()];
}

void MpsViewTblApply(void *tbl, s32 size)
{
    const MpsCamera *cam = MpsCameraGet();

    mpsPickHook = NULL;
    mpsMoveStartHook = NULL;
    mpsStarNextHook = NULL;
    mpsStarShowHook = NULL;
    mpsLast5Hook = NULL;
    mpsMusHook = NULL;
    BoardAllyInit();
    if (size != sizeof(viewKeep)) {
        return;
    }
    if (!viewKept) {
        memcpy(viewKeep, tbl, size);
        viewKept = 1;
    }
    memcpy(tbl, (cam != NULL && cam->lift > 0.0f) ? cam->view : viewKeep, size);
}

/* main.c UpdateCamera's own sums, and before them: the sky needs a longer view than MP4's 13000 (other board code
   sets that back at times, so it is set each frame), and the camera looks at cam->lift over the player instead of 100.
   The offset feeds CalcCameraTarget from the next frame on; a camera move under way ends at focus->target_end. */
void MpsCameraCalc(BoardCameraData *camera)
{
    static s16 lastTime = 9999;
    const MpsCamera *cam = MpsCameraGet();
    BoardFocusData *focus = &camera->focus;
    Vec *target = &camera->target;
    float x = camera->rot.x;
    float y = camera->rot.y;

    /* close views: what stands right in front of the lens (a blade of grass, a bush) is cut away (OURS) */
    camera->nnear = (camera->zoom > 1000.0f && camera->zoom < 1700.0f) ? camera->zoom * 0.45f : 50.0f;
    camera->ffar = 60000.0f;
    if (cam != NULL && GWSystem.player_curr >= 0 && camera->target_mdl == BoardPlayerModelGet(GWSystem.player_curr)
        && camera->offset.x == 0.0f && camera->offset.y == 100.0f && camera->offset.z == 0.0f) {
        camera->offset.y = cam->lift;
        if (focus->view_type >= 1 && focus->view_type <= 4 && focus->time <= lastTime) {
            focus->target_end.y += cam->lift - 100.0f;
        }
    }
    lastTime = focus->time;
    if (cam != NULL && x > -38.0f && x < -32.0f && camera->zoom > 1000.0f && camera->zoom < 1700.0f) {
        x -= MpsClearGet(target);
    }
    camera->pos.x = target->x + (sind(y) * cosd(x) * camera->zoom);
    camera->pos.y = target->y + (-sind(x) * camera->zoom);
    camera->pos.z = target->z + (cosd(y) * cosd(x) * camera->zoom);
    camera->up.x = sind(y) * sind(x);
    camera->up.y = cosd(x);
    camera->up.z = cosd(y) * sind(x);
    if (camera->quaking) {
        camera->pos.x += (BoardRandFloat() - 0.5f) * camera->quake_strength;
        camera->pos.y += (BoardRandFloat() - 0.5f) * camera->quake_strength;
        camera->pos.z += (BoardRandFloat() - 0.5f) * camera->quake_strength;
        if (--camera->quake_timer <= 0) {
            camera->quaking = 0;
            camera->quake_timer = 0;
            camera->quake_strength = 0;
        }
    }
}

s32 MpsSpaceCellGet(s32 type)
{
    if (type >= WS_TYPE_CHANCE && type <= WS_TYPE_BANK) {
        return type;
    }
    return 7;
}
