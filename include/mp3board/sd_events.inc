/* Spiny Desert (MP3 overlay w03, ovl 0x4A): the sand pits (Happening) and the cactus Action Time.
   Included at the end of src/REL/w01Dll/mp3sd.c. MP3 frames are 2 MP4 frames (SD_SLEEP); MP3 runtime units
   = board-file units, MP4 = x5 (SD_U); a board-file (x, y, z) is MP4 (x, z, y) * 5, a runtime (x, y, z) is
   MP4 (x, y, z) * 5. */

#define SD_FILE_PIT_LO 67   /* MP3 model 0x47 (0x13/0x172) */
#define SD_FILE_PIT_UP 68   /* 0x48 (0x13/0x173) */
#define SD_FILE_PIT_MON 69  /* 0x49 (0x13/0x174) */
#define SD_FILE_PIT_EYE 70  /* 0x13/0x205: "f_heleye_I8", 5 frames */
#define SD_FILE_SPLASH 71   /* 0x36 (0x33/0x08) */
#define SD_FILE_CACTUS1 72  /* 0x4A (0x13/0x170) at space 133 */
#define SD_FILE_CACTUS2 73  /* 0x4B (0x13/0x171) at space 135 */
#define SD_FILE_AT_LOGO 40  /* Action Time sprites, as Chilly Waters' 40-45 */
#define SD_FILE_AT_FRAME 45
#define SD_MOT_RUN 0x03
#define SD_MOT_SLIP 0x0A
#define SD_MOT_GETUP 0x09
#define SD_MOT_SCARE 28

static s32 SpinyVoicePlay(s32 player, s32 mp3Se)
{
    static const u8 mp3Chr[8] = { 0, 1, 2, 3, 4, 5, 7, 6 };

    return Item3SePlay(mp3Se + mp3Chr[GWPlayer[player].character & 7] + 1, -1);
}

static void SpinyVibrate(s32 player, s32 kind)
{
    static const s16 len[6] = { 0, 6, 12, 18, 24, 30 };

    omVibrate(GWPlayer[player].port, len[kind < 6 ? kind : 5], 4, 2);
}

static void SpinyMasuPos(s32 mp3, Vec *out)
{
    BoardSpacePosGet(0, MP4(mp3), out);
}

static void SpinyWipe(s32 mode)
{
    WipeCreate(mode, WIPE_TYPE_NORMAL, 0x20); /* MP3 WipeCreateOut/In(.., 0x10): 16 MP3 frames */
}

static void SpinyWipeWait(void)
{
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
}

/* MBComTreeExec (shared_board EDDB0.c): 3 words a node, type / data / result (bit 28 + a percentage per CPU
   level, 7 bits each) or a subtree address (resolved here to an index into the same table) */
typedef struct {
    u8 type;
    u32 data;
    u32 res; /* 0x80000000 | node index = subtree */
} SpinyComNode;

static s32 SpinyRank(s32 player)
{
    s32 i, rank = 0;

    for (i = 0; i < 4; i++) {
        if (i == player) {
            continue;
        }
        if (GWPlayer[i].stars > GWPlayer[player].stars
            || (GWPlayer[i].stars == GWPlayer[player].stars && BoardPlayerCoinsGet(i) > BoardPlayerCoinsGet(player))) {
            rank++;
        }
    }
    return rank;
}

static s32 SpinyComTree(const SpinyComNode *tbl, s32 start)
{
    s32 turn = GWSystem.player_curr;
    s32 star = (SD_FLAGS & SD_FLAG_SHUFFLED) ? SD_STAR_ORDER(SD_STAR_CUR & 7) : -1;
    s32 walk = GWPlayer[turn].roll;
    const SpinyComNode *node = &tbl[start];
    s32 pct, take;

    for (;; node++) {
        switch (node->type) {
            case 0:
                take = TRUE;
                break;
            case 2: /* the star is at one of these spots */
                take = star >= 0 && (node->data & (1 << star));
                break;
            case 3: /* steps left */
                take = walk >= 1 && ((1 << (walk - 1)) & node->data);
                break;
            case 5: /* the turn player's rank */
                take = ((1 << SpinyRank(turn)) & node->data) != 0;
                break;
            case 9: /* at least this many steps left */
                take = walk >= (s32)node->data;
                break;
            case 12: /* fewer coins than this */
                take = BoardPlayerCoinsGet(turn) < (s32)node->data;
                break;
            default: /* 6: func_801089AC (always 0) */
                take = FALSE;
                break;
        }
        if (!take) {
            continue;
        }
        if (node->res & 0x80000000) {
            node = &tbl[node->res & 0xFF] - 1;
            continue;
        }
        pct = (node->res >> (7 * GWPlayer[turn].diff)) & 0x7F;
        if (BoardRandMod(100) < pct) {
            return (node->res >> 28) & 1;
        }
        return ((node->res >> 28) ^ 1) & 1;
    }
}

#define SD_SUB(i) (0x80000000 | (i))
/* the trees as in the overlay's data (D_8011C930 .. D_8011CA68), subtrees by index */
static const SpinyComNode sdCom[] = {
    /* 0 D_8011C930 */ { 12, 20, 0x0BF6A33C }, { 0, 0, 0x1BF6A33C },
    /* 2 D_8011C948: at 114 from 74, 0 = the cacti (115), 1 = on (75) */
    { 6, 0, 0 }, { 2, 0x10, 0x1BF6A33C }, { 2, 0x20, SD_SUB(0) }, { 0, 0, 0x0BF6A33C },
    /* 6 D_8011C978 */ { 12, 5, 0x1BF6A33C }, { 9, 8, 0x0BF6A33C }, { 0, 0, 0x1BF6A33C },
    /* 9 D_8011C99C: at 114 from 75, 0 = the cacti, 1 = on (74) */
    { 2, 0x30, SD_SUB(6) }, { 0, 0, 0x0BF6A33C },
    /* 11 D_8011C9B4 */ { 12, 20, 0x1BF6A33C }, { 0, 0, 0x0BF6A33C },
    /* 13 D_8011C9CC */ { 12, 20, 0x1BF6A33C }, { 0, 0, 0x0BF6A33C },
    /* 15 D_8011C9E4 */ { 5, 0x0C, 0x0BF6A33C }, { 0, 0, 0x1BF6A33C },
    /* 17 D_8011C9FC: first cactus, 1 = jumps */
    { 2, 0xC5, 0x1BF6A33C }, { 2, 0x02, SD_SUB(11) }, { 3, 0x04, 0x0BF6A33C }, { 2, 0x08, SD_SUB(13) },
    { 3, 0x01, SD_SUB(15) }, { 0, 0, 0x1BF6A33C },
    /* 23 D_8011CA44: second cactus */
    { 2, 0x02, 0x0BF6A33C }, { 3, 0x01, SD_SUB(15) }, { 0, 0, 0x1BF6A33C },
    /* 26 D_8011CA68: past the cacti, 0 = 86, 1 = 87 */
    { 2, 0x05, 0x0BF6A33C }, { 0, 0, 0x1BF6A33C },
};
#define SD_COM_FORK74 2
#define SD_COM_FORK75 9
#define SD_COM_JUMP1 17
#define SD_COM_JUMP2 23
#define SD_COM_PAST 26

/* ======== the cacti (func_8011908C, func_8011B1FC, func_80119290) ======== */
static s16 sdCactusMdl[2] = { -1, -1 };
static const s16 sdCactusMasu[2] = { 133, 135 };
static s8 sdCactusLand[4]; /* after a bounce: the MP3 space the player landed on (111 / 25), 0 none */
static volatile s32 sdActState[4];
static volatile s32 sdActDone;

static void SpinyCactusCreate(void)
{
    static const s32 file[2] = { SD_FILE_CACTUS1, SD_FILE_CACTUS2 };
    Vec pos;
    s32 i;

    for (i = 0; i < 2; i++) {
        sdCactusMdl[i] = BoardModelCreate(SPINY_FILE(file[i]), NULL, 0);
        SpinyMasuPos(sdCactusMasu[i], &pos);
        BoardModelPosSetV(sdCactusMdl[i], &pos);
        BoardModelScaleSet(sdCactusMdl[i], 0.9f * SD_MDL, 0.9f * SD_MDL, 0.9f * SD_MDL);
    }
}

static void SpinyCactusKill(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (sdCactusMdl[i] != -1) {
            BoardModelKill(sdCactusMdl[i]);
            sdCactusMdl[i] = -1;
        }
    }
}

/* func_8011B1FC (space 114, activation 1): MP3 shows the way-choice arrows over {115, 75} (from 74) or
   {115, 74} (from 75); 115 = over the cacti. The MP4 junction shows the same arrows; a CPU follows the MP3 tree. */
static BOOL SpinyCactusExec(s32 player, s32 space, s32 back)
{
    s32 next[2];
    s32 other;

    if (space == MP4(115) && sdCactusLand[player]) {
        /* bounced off a cactus (func_80119290): MP4 entered 115, the player is really on 111 / 25 */
        s32 land = sdCactusLand[player];

        sdCactusLand[player] = 0;
        GWPlayer[player].space_curr = MP4(land);
        Mp3NavBackSet(player, MP4(land == 111 ? 57 : 24));
        Mp3NavApply(MP4(land), MP4(land == 111 ? 57 : 24));
        return TRUE;
    }
    if (space == MP4(115) && back == MP4(114)) {
        /* over the cacti: D_8011D3F0 {86, 87} */
        next[0] = MP4(86);
        next[1] = MP4(87);
        if (GWPlayer[player].com) {
            Mp3NavLinksSet(space, 1, &next[SpinyComTree(sdCom, SD_COM_PAST)]);
        }
        else {
            Mp3NavLinksSet(space, 2, next);
        }
        return TRUE;
    }
    if (space != MP4(114) || (back != MP4(74) && back != MP4(75))) {
        return FALSE;
    }
    other = (back == MP4(74)) ? MP4(75) : MP4(74);
    next[0] = MP4(115);
    next[1] = other;
    if (GWPlayer[player].com) {
        Mp3NavLinksSet(space, 1, &next[SpinyComTree(sdCom, back == MP4(74) ? SD_COM_FORK74 : SD_COM_FORK75)]);
    }
    else {
        Mp3NavLinksSet(space, 2, next);
    }
    return TRUE;
}

/* func_801183E0: "ACTION TIME" flips in, the A help and the turn player's frame */
static void SpinyActSprPos(s16 grp, float x, float y)
{
    HuSprGrpPosSet(grp, 288.0f + (x - 160.0f) * 2.0f, y * 2.0f); /* MP3's 320 x 240 screen */
}

static void SpinyActionTimeProc(void)
{
    static const char help[] = M3G_A "\x85\x85\x85Jump";
    s32 player = GWSystem.player_curr;
    s16 logo, panel, spr, win;
    ANIMDATA *anim;
    float ang, size[2], alpha;
    s32 i, k, st, shown;

    logo = HuSprGrpCreate(1);
    BoardSpriteCreate(SPINY_FILE(SD_FILE_AT_LOGO), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(logo, 0, spr);
    HuSprAttrSet(logo, 0, HUSPR_ATTR_LINEAR);
    SpinyActSprPos(logo, 160.0f, 90.0f);
    for (ang = 0.0f, i = 0; i < 2 * 12; i++) { /* 30 degrees an MP3 frame, two turns */
        HuSprScaleSet(logo, 0, 1.0f, fabs(cosd(ang)));
        HuPrcVSleep();
        ang += 15.0f;
    }
    HuSprScaleSet(logo, 0, 1.0f, 1.0f);
    HuWinMesMaxSizeGet(1, size, PPC_MES_PTR(help));
    win = HuWinCreate(288.0f - size[0] / 2, 320.0f, size[0], size[1], 0);
    HuWinMesSpeedSet(win, 0);
    HuWinMesSet(win, PPC_MES_PTR(help));
    panel = HuSprGrpCreate(6);
    BoardSpriteCreate(SPINY_FILE(SD_FILE_AT_FRAME), 0x5DC, NULL, &spr);
    HuSprGrpMemberSet(panel, 0, spr);
    BoardSpriteCreate(DATA_MAKE_NUM(DATADIR_BOARD, 0x2E + GWPlayer[player].character), 0x5D8, &anim, &spr);
    HuSprGrpMemberSet(panel, 1, spr);
    HuSprPosSet(panel, 1, 0.0f, -18.0f);
    if (anim && anim->bmp && anim->bmp->sizeX > 0) {
        HuSprScaleSet(panel, 1, 36.0f / anim->bmp->sizeX, 36.0f / anim->bmp->sizeX);
    }
    for (k = 0; k < 4; k++) {
        BoardSpriteCreate(SPINY_FILE(SD_FILE_AT_LOGO + 1 + k), 0x5D8, NULL, &spr);
        HuSprGrpMemberSet(panel, 2 + k, spr);
        HuSprPosSet(panel, 2 + k, 0.0f, 18.0f);
        HuSprAttrSet(panel, 2 + k, HUSPR_ATTR_DISPOFF);
    }
    for (k = 0; k < 6; k++) {
        HuSprAttrSet(panel, k, HUSPR_ATTR_LINEAR);
    }
    SpinyActSprPos(panel, 160.0f, 200.0f);
    SD_SLEEP(20);
    for (alpha = 255.0f; alpha > 0.0f; alpha -= 21.0f * 0.5f) {
        HuSprTPLvlSet(logo, 0, alpha / 255.0f);
        HuPrcVSleep();
    }
    HuSprAttrSet(logo, 0, HUSPR_ATTR_DISPOFF);
    sdActDone = 1;
    shown = -1;
    while (sdActState[player] >= 0) {
        st = sdActState[player];
        if (st != shown) {
            for (k = 0; k < 4; k++) {
                if (st == k + 1) {
                    HuSprAttrReset(panel, 2 + k, HUSPR_ATTR_DISPOFF);
                }
                else {
                    HuSprAttrSet(panel, 2 + k, HUSPR_ATTR_DISPOFF);
                }
            }
            shown = st;
        }
        HuPrcVSleep();
    }
    HuWinKill(win);
    HuSprGrpKill(panel);
    HuSprGrpKill(logo);
    HuPrcEnd();
}

/* MBPlayerJump (func_800EE688 + func_800EE694): vy, gravity in MP3 units an MP3 frame; moves (dx, dz) an
   MP3 frame too. Returns at the landing (y back to the start). */
static void SpinyJump(s32 player, float vy, float g, float dx, float dz)
{
    Vec pos;
    float y0, h = 0.0f;

    BoardPlayerPosGet(player, &pos);
    y0 = pos.y;
    while (1) {
        vy += g * 0.5f;
        h += vy * 0.5f;
        if (h <= 0.0f) {
            break;
        }
        pos.x += dx * 0.5f * SD_U;
        pos.z += dz * 0.5f * SD_U;
        pos.y = y0 + h * SD_U;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    pos.y = y0;
    BoardPlayerPosSetV(player, &pos);
}

/* func_80119120: the hit cactus bulges (1 + 0.3 sin) and then wobbles out */
static void SpinyCactusHitProc(void)
{
    s16 mdl = sdCactusMdl[(s32)(intptr_t)HuPrcCurrentGet()->user_data];
    float s, amp;
    s32 t;

    for (t = 0; t <= 36; t++) {
        s = (1.0f + 0.3f * sind(t * 10.0f)) * 0.9f * SD_MDL;
        BoardModelScaleSet(mdl, s, s, s);
        HuPrcVSleep();
    }
    BoardModelScaleSet(mdl, 0.9f * SD_MDL, 0.9f * SD_MDL, 0.9f * SD_MDL);
    for (amp = 5.0f, t = 0; amp > 0.0f; t++) {
        BoardModelRotSet(mdl, 0.0f, 0.0f, amp * sind(t * 30.0f));
        if (t & 1) {
            amp -= 0.25f;
        }
        HuPrcVSleep();
    }
    BoardModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    HuPrcEnd();
}

/* the step from 114 to 115 (func_80119290): run at the two cacti, A to jump each */
static BOOL SpinyStep(s32 player, s32 to)
{
    static const float startPos[2][3] = { { 113.0f, 0.0f, -30.0f }, { -153.0f, 0.0f, -5.0f } };
    Vec pos, cac, dir, dest, home;
    s32 runMot, scareMot, slipMot, upMot;
    s32 k, com[2], hit, pressed, n, land;
    float dist, d;
    HUPROCESS *proc;

    if (GWPlayer[player].space_curr != MP4(114) || to != MP4(115)) {
        return FALSE;
    }
    BoardStatusShowSetAll(0);
    com[0] = SpinyComTree(sdCom, SD_COM_JUMP1);
    com[1] = SpinyComTree(sdCom, SD_COM_JUMP2);
    runMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, SD_MOT_RUN));
    BoardPlayerPosGet(player, &home);
    SpinyMasuPos(133, &cac);
    BoardPlayerRotYSet(player, atan2d(cac.x - home.x, cac.z - home.z));
    BoardPlayerIdleSet(player);
    sdActState[player] = 1;
    sdActDone = 0;
    HuPrcChildCreate(SpinyActionTimeProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
    while (!sdActDone) {
        HuPrcVSleep();
    }
    hit = -1;
    BoardPlayerMotionStart(player, runMot, HU3D_MOTATTR_LOOP);
    for (k = 0; k < 2 && hit < 0; k++) {
        SpinyMasuPos(sdCactusMasu[k], &cac);
        SpinyMasuPos(k == 0 ? 135 : 115, &dest);
        BoardPlayerPosGet(player, &pos);
        VECSubtract(&dest, &pos, &dir);
        dir.y = 0.0f;
        VECNormalize(&dir, &dir);
        BoardPlayerRotYSet(player, atan2d(dir.x, dir.z));
        pressed = 0;
        sdActState[player] = 2; /* A */
        while (1) {
            BoardPlayerPosGet(player, &pos);
            d = (pos.x - cac.x) * (pos.x - cac.x) + (pos.z - cac.z) * (pos.z - cac.z);
            dist = sqrtf(d) / SD_U;
            if (GWPlayer[player].com) {
                if (dist < 40.0f && com[k]) {
                    pressed = 1;
                }
            }
            else if (HuPadBtnDown[GWPlayer[player].port] & PAD_BUTTON_A) {
                pressed = dist < 40.0f ? 1 : 2; /* too soon: MP3 jumps short and hits */
            }
            if (pressed || dist < 20.0f) {
                break;
            }
            pos.x += dir.x * 2.0f * SD_U * 0.5f;
            pos.z += dir.z * 2.0f * SD_U * 0.5f;
            BoardPlayerPosSetV(player, &pos);
            HuPrcVSleep();
        }
        if (pressed == 1) {
            sdActState[player] = 3; /* GOOD */
            SpinyVoicePlay(player, 0x3A);
            SpinyVoicePlay(player, 0x274);
            BoardPlayerMotionStart(player, 4, 0);
            SpinyJump(player, 7.0f, -0.5f, dir.x * 2.0f, dir.z * 2.0f);
            SpinyVoicePlay(player, 0x31);
            BoardPlayerMotionStart(player, runMot, HU3D_MOTATTR_LOOP);
        }
        else {
            sdActState[player] = 4; /* MISS */
            if (pressed == 2) {
                BoardPlayerMotionStart(player, 4, 0);
                SpinyJump(player, 7.0f, -0.5f, dir.x, dir.z);
            }
            hit = k;
        }
    }
    if (hit < 0) {
        /* both cleared: on to 115 */
        SpinyMasuPos(115, &dest);
        BoardPlayerPosGet(player, &pos);
        BoardPlayerRotYSet(player, atan2d(dest.x - pos.x, dest.z - pos.z));
        VECSubtract(&dest, &pos, &dir);
        dir.y = 0.0f;
        n = (s32)(VECMag(&dir) / SD_U); /* 2 MP3 units an MP3 frame = 1 an MP4 frame */
        for (k = 1; k <= n; k++) {
            Vec p = pos;

            p.x += dir.x * k / n;
            p.z += dir.z * k / n;
            BoardPlayerPosSetV(player, &p);
            HuPrcVSleep();
        }
        BoardPlayerPosSetV(player, &dest);
        BoardPlayerIdleSet(player);
        BoardPlayerMotionKill(player, runMot);
        SD_SLEEP(10);
        sdActState[player] = -1;
        BoardStatusShowSetAll(1);
        SD_SLEEP(10);
        return TRUE;
    }
    /* hit: "You got stuck by a cactus and bounced across the desert" */
    proc = HuPrcChildCreate(SpinyCactusHitProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
    proc->user_data = (void *)(intptr_t)(hit);
    SpinyVibrate(player, 2);
    SpinySePlay(0x19A);
    SpinyVoicePlay(player, 0x286);
    scareMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, SD_MOT_SCARE));
    BoardPlayerMotionStart(player, scareMot, HU3D_MOTATTR_LOOP);
    BoardPlayerMotionKill(player, runMot);
    land = hit == 0 ? 111 : 25;
    SpinyMasuPos(hit == 0 ? 113 : 25, &dest); /* flung off towards 113 / 25 */
    BoardPlayerPosGet(player, &pos);
    VECSubtract(&dest, &pos, &dir);
    dir.y = 0.0f;
    VECNormalize(&dir, &dir);
    SpinyWipe(WIPE_MODE_OUT);
    for (n = 0; n < 2; n++) {
        SpinyJump(player, 7.0f, -0.5f, dir.x * 2.0f, dir.z * 2.0f);
        SpinySePlay(0x19B);
    }
    SpinyWipeWait();
    sdActState[player] = -1;
    SpinyMasuPos(land, &dest);
    BoardCameraMoveSet(0);
    BoardCameraTargetSet(dest.x, dest.y, dest.z);
    pos.x = startPos[hit][0] * SD_U;
    pos.y = dest.y;
    pos.z = startPos[hit][2] * SD_U;
    BoardPlayerPosSetV(player, &pos);
    SD_SLEEP(5);
    BoardCameraMoveSet(1);
    SpinyWipe(WIPE_MODE_IN);
    /* the other players on the landing space step aside (MBPlayerPosFixSet) */
    GWPlayer[player].space_curr = MP4(land);
    BoardPlayerMoveAwayStartCurr(MP4(land), 1);
    for (n = 0; n < 2; n++) { /* two hops onto the landing space */
        BoardPlayerPosGet(player, &pos);
        VECSubtract(&dest, &pos, &dir);
        dir.y = 0.0f;
        BoardPlayerRotYSet(player, atan2d(dir.x, dir.z));
        /* 28 MP3 frames a hop (vy 7, gravity -0.5): half the way each */
        SpinyJump(player, 7.0f, -0.5f, dir.x / SD_U / (2 - n) / 28.0f, dir.z / SD_U / (2 - n) / 28.0f);
        SpinySePlay(0x19B);
    }
    BoardPlayerPosSetV(player, &dest);
    SpinyWipeWait();
    GWPlayer[player].space_curr = MP4(115); /* player.c enters 'to'; SpinyCactusExec puts the player on 'land' */
    sdCactusLand[player] = land;
    BoardCameraTargetPlayerSet(player);
    slipMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, SD_MOT_SLIP));
    upMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, SD_MOT_GETUP));
    BoardPlayerMotionStart(player, slipMot, HU3D_MOTATTR_NONE);
    BoardPlayerMotionEndWait(player);
    BoardPlayerMotionStart(player, upMot, HU3D_MOTATTR_NONE);
    BoardPlayerMotionEndWait(player);
    BoardPlayerIdleSet(player);
    BoardPlayerMotionKill(player, slipMot);
    BoardPlayerMotionKill(player, upMot);
    BoardPlayerMotionKill(player, scareMot);
    while (!BoardPlayerMoveAwayIsDone()) {
        HuPrcVSleep();
    }
    BoardStatusShowSetAll(1);
    SpinySay(0x0700, -1, -1);
    SD_SLEEP(10);
    return TRUE;
}

/* ======== the sand pits (MBHatenaFuncSet func_8011A704) ======== */
static const s16 sdPitLowSide[4] = { 89, 3, 9, 10 }; /* D_8011D3F8: here = the lower pit */
static const s16 sdPitLow[11] = { 78, 89, 1, 3, 4, 5, 6, 7, 8, 9, 10 };               /* D_8011D404 */
static const s16 sdPitUp[12] = { 36, 37, 38, 39, 40, 41, 42, 43, 44, 46, 47, 48 };    /* D_8011D41C */
static const float sdPitOfs[4][2] = { { 0.0f, 0.0f }, { 0.0f, -10.0f }, { 0.0f, 0.0f }, { -10.0f, 10.0f } }; /* D_8011D438 */

typedef struct {
    s32 player;
    s32 idx;
    BOOL low;
} SpinyPitArg;
static SpinyPitArg sdPitArg[4];
static volatile s32 sdPitBusy;
static Vec sdPitPos;

/* func_8011A550: hop, then slide into the pit */
static void SpinyPitFallProc(void)
{
    SpinyPitArg *a = HuPrcCurrentGet()->user_data;
    s32 player = a->player;
    Vec pos, d;
    float f;
    s32 t, runMot;

    SpinyVoicePlay(player, 0x286);
    BoardPlayerMotionStart(player, 4, 0);
    SpinyJump(player, 15.0f, -2.5f, 0.0f, 0.0f);
    runMot = BoardPlayerMotionCreate(player, DATA_MAKE_NUM(DATADIR_MARIOMOT, SD_MOT_RUN));
    BoardPlayerMotionStart(player, runMot, HU3D_MOTATTR_LOOP);
    BoardPlayerMotionSpeedSet(player, 1.5f);
    BoardPlayerPosGet(player, &pos);
    VECSubtract(&pos, &sdPitPos, &d); /* runs away, but slides in */
    d.y = 0.0f;
    VECNormalize(&d, &d);
    BoardPlayerRotYSet(player, atan2d(d.x, d.z));
    for (f = 1.0f; f > 0.0f; f -= 0.05f) {
        pos.x += d.x * f * SD_U * 0.5f;
        pos.z += d.z * f * SD_U * 0.5f;
        BoardPlayerPosSetV(player, &pos);
        HuPrcVSleep();
    }
    d.x = sdPitPos.x - pos.x;
    d.z = sdPitPos.z - pos.z;
    for (t = 1; t <= 120; t++) { /* 60 MP3 frames to the middle */
        Vec p = pos;

        p.x += d.x * t / 120.0f;
        p.z += d.z * t / 120.0f;
        p.y = pos.y - 40.0f * SD_U * t / 120.0f; /* sinks */
        BoardPlayerPosSetV(player, &p);
        HuPrcVSleep();
    }
    BoardPlayerMotionSpeedSet(player, 1.0f);
    BoardPlayerMotionKill(player, runMot);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 0);
    sdPitBusy--;
    HuPrcEnd();
}

/* func_8011A338: out of the other pit with a splash, onto the landing space */
static void SpinyPitOutProc(void)
{
    SpinyPitArg *a = HuPrcCurrentGet()->user_data;
    s32 player = a->player;
    s32 land = a->low ? 36 : 78;
    s16 splash;
    Vec pos, dest;

    SpinyVoicePlay(player, 0x199);
    splash = BoardModelCreate(SPINY_FILE(SD_FILE_SPLASH), NULL, 0);
    BoardModelPosSetV(splash, &sdPitPos);
    BoardModelScaleSet(splash, 5.0f * SD_MDL, 5.0f * SD_MDL, 5.0f * SD_MDL);
    pos = sdPitPos;
    BoardPlayerPosSetV(player, &pos);
    BoardModelVisibilitySet(BoardPlayerModelGet(player), 1);
    BoardPlayerMotionStart(player, 4, 0);
    SpinyJump(player, 15.0f, -2.5f, 0.0f, 0.0f);
    SD_SLEEP(10);
    SpinyMasuPos(land, &dest);
    dest.x += sdPitOfs[a->idx][0] * SD_U;
    dest.z += sdPitOfs[a->idx][1] * SD_U;
    BoardPlayerPosSetV(player, &dest);
    SpinyVibrate(player, 1);
    BoardPlayerIdleSet(player);
    BoardModelKill(splash);
    /* MP3 chain position: lower -> upper lands on 36 (5,20), upper -> lower on 78 (2,2) */
    GWPlayer[player].space_curr = MP4(land);
    Mp3NavBackSet(player, MP4(a->low ? 35 : 67)); /* back (5,19) / (2,1) */
    sdPitBusy--;
    HuPrcEnd();
}

static s32 SpinyHappening(void)
{
    s32 turn = GWSystem.player_curr;
    s32 mp3Space = GWPlayer[turn].space_curr - 1;
    BOOL low = FALSE;
    const s16 *list;
    s32 num, i, k, n, t;
    s16 pit, mon, scr;
    Vec from, pitOther;
    HUPROCESS *proc;
    void *eye;
    s16 eyeAnim = -1;
    s32 who[4];

    for (i = 0; i < 4; i++) {
        if (mp3Space == sdPitLowSide[i]) {
            low = TRUE;
        }
    }
    list = low ? sdPitLow : sdPitUp;
    num = low ? 11 : 12;
    BoardStatusShowSetAll(0);
    pit = BoardModelCreate(SPINY_FILE(low ? SD_FILE_PIT_LO : SD_FILE_PIT_UP), NULL, 0);
    SpinyMasuPos(low ? 128 : 127, &sdPitPos);
    SpinyMasuPos(low ? 127 : 128, &pitOther);
    BoardModelPosSetV(pit, &sdPitPos);
    BoardModelScaleSet(pit, 0.0f, 0.0f, 0.0f);
    /* the camera pans from the player to the pit (10 MP3 frames) */
    BoardPlayerPosGet(turn, &from);
    BoardCameraMoveSet(0);
    for (t = 1; t <= 20; t++) {
        BoardCameraTargetSet(from.x + (sdPitPos.x - from.x) * t / 20.0f, from.y + (sdPitPos.y - from.y) * t / 20.0f,
            from.z + (sdPitPos.z - from.z) * t / 20.0f);
        HuPrcVSleep();
    }
    SD_SLEEP(10);
    for (n = 0, i = 0; i < 4; i++) {
        for (k = 0; k < num; k++) {
            if (GWPlayer[i].space_curr == MP4(list[k])) {
                who[n++] = i;
                SpinyVibrate(i, 5);
                break;
            }
        }
    }
    SpinySePlay(0x198);
    /* v17z385: the texture name of the pit model just made (the upper pit was asked for "sdpitlo_tex0" first:
       not found, -1, and Hu3DTexScrollKill(-1) crashed) */
    scr = Hu3DTexScrollCreate(BoardModelIDGet(pit), low ? "sdpitlo_tex0" : "sdpitup_tex0");
    if (scr != HU3D_TEXSCRID_NONE) {
        Hu3DTexScrollPosMoveSet(scr, 1.0f / 128.0f, 1.0f / 128.0f, 0.0f); /* +1 texel of 64 an MP3 frame */
    }
    for (t = 1; t <= 20; t++) { /* scale 0 -> 1 by 0.1 an MP3 frame */
        float s = t / 20.0f * SD_MDL;

        BoardModelScaleSet(pit, s, s, s);
        HuPrcVSleep();
    }
    for (i = 0; i < n; i++) { /* they look at the pit (10 MP3 frames) */
        Vec p;

        BoardPlayerPosGet(who[i], &p);
        BoardPlayerRotYSet(who[i], atan2d(sdPitPos.x - p.x, sdPitPos.z - p.z));
    }
    SD_SLEEP(10);
    mon = BoardModelCreate(SPINY_FILE(SD_FILE_PIT_MON), NULL, 0);
    BoardModelPosSetV(mon, &sdPitPos);
    BoardModelScaleSet(mon, SD_MDL, SD_MDL, SD_MDL);
    eye = HuDataSelHeapReadNum(SPINY_FILE(SD_FILE_PIT_EYE), HU_MEMNUM_OVL, HEAP_HEAP);
    if (eye != NULL) {
        eyeAnim = Hu3DAnimCreate(eye, BoardModelIDGet(mon), "sdpitmon_tex0");
    }
    SD_SLEEP(12);
    sdPitBusy = n;
    for (i = 0; i < n; i++) {
        sdPitArg[i].player = who[i];
        sdPitArg[i].idx = i;
        sdPitArg[i].low = low;
        proc = HuPrcChildCreate(SpinyPitFallProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
        proc->user_data = &sdPitArg[i];
    }
    while (sdPitBusy > 0) {
        HuPrcVSleep();
    }
    SpinyWipe(WIPE_MODE_OUT);
    SpinyWipeWait();
    if (scr != HU3D_TEXSCRID_NONE) {
        Hu3DTexScrollKill(scr);
    }
    if (eyeAnim != -1) {
        Hu3DAnimKill(eyeAnim);
    }
    if (eye != NULL) {
        HuMemDirectFree(eye);
    }
    BoardModelKill(mon);
    BoardModelKill(pit);
    sdPitPos = pitOther;
    BoardCameraTargetSet(pitOther.x, pitOther.y, pitOther.z);
    Mp3ViewZoomCurSet(1.1f);
    SD_SLEEP(5);
    SpinyWipe(WIPE_MODE_IN);
    sdPitBusy = n;
    for (i = 0; i < n; i++) {
        proc = HuPrcChildCreate(SpinyPitOutProc, 0x2004, 0x2000, 0, HuPrcCurrentGet());
        proc->user_data = &sdPitArg[i];
        SD_SLEEP(10);
    }
    while (sdPitBusy > 0) {
        HuPrcVSleep();
    }
    SpinyWipeWait();
    BoardStatusShowSetAll(1);
    BoardCameraMoveSet(1);
    BoardCameraTargetPlayerSet(turn);
    Mp3ViewZoomMotWait(1.3f);
    return 0;
}

static void SpinyEvCreate(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        sdCactusLand[i] = 0;
        sdActState[i] = -1;
    }
    SpinyCactusCreate();
}

static void SpinyEvKill(void)
{
    SpinyCactusKill();
}
