/* MP4: func_801087BC_vine_with_me is asm in the decomp (nonmatching). This is a hand-cleaned C version of
 * the m2c output, checked against func_801087BC_vine_with_me.s: it scrolls and draws the jungle
 * background layers of both screens (two copies of layer 0 alternating column by column, then layers
 * 1-3), the start/goal signs on layer 3 and the goal strip. The asm's layer == 0x14 branch (4-bit
 * textures) can never run (layers are 0..3) and is left out. Rodata D_80111FA0..D_80112040 are the
 * local tables below. */

/* screen-space helpers, MP3 formula: (s32)(value * scale + offset) */
#define VWM_X(v) ((s32)((f32)(v) * D_80115604_vine_with_me + D_80115608_vine_with_me))
#define VWM_Y(v) ((s32)((f32)(v) * D_80115604_vine_with_me + D_80115638_vine_with_me))

void func_801087BC_vine_with_me(void) {
    s32 width[4] = { 150, 150, 150, 80 };         /* D_80111FA0 */
    s32 height[4] = { 100, 100, 119, 119 };       /* D_80111FB0 */
    s32 step[4] = { 150, 150, 150, 144 };         /* D_80111FC0 */
    s32 posIdx[4] = { 0, 0, 1, 2 };               /* D_80111FD0 */
    s32 top[4] = { 19, 19, 0, 0 };                /* D_80111FE0 */
    s32 strip[4] = { 12, 12, 12, 15 };            /* D_80111FF0 */
    s32 strips[4] = { 9, 9, 10, 8 };              /* D_80112000 */
    s32 sign[2];
    f32 scroll[2][4] = { { 0.0f, 0.0f, 0.0f, 12.0f }, { 0.0f, 0.0f, 0.0f, 12.0f } }; /* D_80112010 */
    f32 speed[4] = { 0.05f, 0.05f, 0.1f, 0.16f }; /* D_80112030 */
    s32 sprNo[4] = { 2, 4, 1, 0 };                /* D_80112040 */
    HuSprite *spr;
    Mp3SprPic *pic;
    s16 layer, pass, row, scr, col;
    s32 lo, hi, c, x0, bx, xoff, tex;
    s32 tile = (s32)(D_80115558_vine_with_me * 1024.0f);

    if (m349_exiting) {
        return;
    }
    sign[0] = sign[1] = 0;

    /* scroll positions */
    for (layer = 0; layer < 4; layer++) {
        for (scr = 0; scr < 2; scr++) {
            if (layer != 1) {
                f32 *pos = &D_801155D8_vine_with_me[scr][posIdx[layer]];
                f32 w = (f32)step[layer] / speed[layer];

                if (w < *pos) {
                    *pos = *pos - w;
                    D_801155A4_vine_with_me[scr] += (layer == 3);
                    D_8011554C_vine_with_me[scr] += (layer == 0);
                }
                if (*pos < 0.0) {
                    *pos = (f32)step[layer] / speed[layer] + *pos;
                    D_801155A4_vine_with_me[scr] -= (layer == 3);
                    D_8011554C_vine_with_me[scr] -= (layer == 0);
                }
            }
            scroll[scr][layer] = scroll[scr][layer] - D_801155D8_vine_with_me[scr][posIdx[layer]] * speed[layer];
        }
    }

    gSPDisplayList(gMainGfxPos++, D_80111B98_vine_with_me);
    gDPSetTextureLUT(gMainGfxPos++, G_TT_RGBA16);
    for (layer = 0, pass = 0; layer < 4; layer++, pass++) {
        if (layer == 0 && pass == 1) {
            spr = HuSprGet(D_800CD1DC_main[D_80115640_vine_with_me.unk00[3]].unk04, 0);
        } else {
            spr = HuSprGet(D_800CD1DC_main[D_80115640_vine_with_me.unk00[sprNo[layer]]].unk04, 0);
        }
        pic = &spr->unk_84->unk00[spr->unk_90];
        gDPLoadTLUT_pal256(gMainGfxPos++, spr->unk_84->unk0C);
        for (row = 0; row < strips[layer]; row++) {
            gDPLoadTextureTile(gMainGfxPos++, pic->unk00, G_IM_FMT_CI, G_IM_SIZ_8b, width[layer], 0,
                               0, row * strip[layer], width[layer], row * strip[layer] + strip[layer], 0,
                               G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            for (scr = 0; scr < 2; scr++) {
                lo = row * strip[layer];
                if (height[layer] < lo) {
                    continue;
                }
                hi = lo + strip[layer] + 1;
                if (height[layer] < hi) {
                    hi = height[layer];
                }
                for (col = 0; col < 4; col++) {
                    c = col + D_8011554C_vine_with_me[scr];
                    if (layer == 0) {
                        /* the two copies of layer 0 alternate column by column, first three columns only */
                        if (c >= 3 || !((col + pass + D_8011554C_vine_with_me[scr] + 16) & 1)) {
                            continue;
                        }
                    } else if (layer == 1) {
                        if (c < 3) {
                            continue;
                        }
                    } else if (layer == 3) {
                        c = col + D_801155A4_vine_with_me[scr];
                        if (c == 0 || c == 8) {
                            sign[scr] = (c == 8) ? 2 : 1;
                            continue;
                        }
                    }
                    xoff = (s32)(scroll[scr][layer] * 4.0f);
                    if (VWM_X(col * step[layer] * 4 + xoff) < 0xA00) {
                        if (VWM_Y((lo + top[layer] + scr * 0x79) * 4) < 0x780) {
                            gSPScisTextureRectangle(gMainGfxPos++,
                                VWM_X(col * step[layer] * 4 + xoff),
                                VWM_Y((lo + top[layer] + scr * 0x79) * 4),
                                VWM_X((col * step[layer] + width[layer]) * 4 + xoff),
                                VWM_Y((hi + top[layer] + scr * 0x79) * 4),
                                0, 0, (row * strip[layer]) << 5, tile, tile);
                        }
                    }
                }
            }
        }
        if (layer == 0 && pass == 0) {
            layer--;
        } else if (layer == 1) {
            gDPSetAlphaCompare(gMainGfxPos++, G_AC_THRESHOLD);
            gDPSetBlendColor(gMainGfxPos++, 0, 0, 0, 0xE0);
        }
    }

    /* signs on layer 3 columns 0 (start, sign 1) and 8 (goal, sign 2, drawn mirrored) */
    if (sign[0] != 0 || sign[1] != 0) {
        spr = HuSprGet(D_800CD1DC_main[D_80115640_vine_with_me.unk00[14]].unk04, 0);
        pic = &spr->unk_84->unk00[spr->unk_90];
        gDPLoadTLUT_pal256(gMainGfxPos++, spr->unk_84->unk0C);
        for (row = 0; row < strips[3]; row++) {
            gDPLoadTextureTile(gMainGfxPos++, pic->unk00, G_IM_FMT_CI, G_IM_SIZ_8b, 54, 0,
                               0, row * strip[3], 54, row * strip[3] + strip[3], 0,
                               G_TX_MIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            for (scr = 0; scr < 2; scr++) {
                s32 dsdx;

                lo = row * strip[3];
                if (height[3] < lo) {
                    continue;
                }
                hi = lo + strip[3] + 1;
                if (height[3] < hi) {
                    hi = height[3];
                }
                for (col = 0; col < 4; col++) {
                    c = col + D_801155A4_vine_with_me[scr];
                    if (c != 0 && c != 8) {
                        continue;
                    }
                    if (sign[scr] == 1) {
                        x0 = 0;
                        dsdx = 0x400;
                    } else {
                        x0 = 0x36;
                        dsdx = -0x400;
                    }
                    xoff = (s32)(scroll[scr][3] * 4.0f);
                    bx = col * step[3] + 10;
                    if (sign[scr] == 1) {
                        bx -= 12;
                    }
                    if (VWM_X(bx * 4 + xoff) >= 0xA00) {
                        continue;
                    }
                    if (VWM_Y((lo + top[3] + scr * 0x7D - 2) * 4) >= 0x780) {
                        continue;
                    }
                    if (sign[scr] == 1) {
                        gSPScisTextureRectangle(gMainGfxPos++,
                            VWM_X(bx * 4 + xoff),
                            VWM_Y((lo + top[3] + scr * 0x7D - 2) * 4),
                            VWM_X((bx + 0x36) * 4 + xoff),
                            VWM_Y((hi + top[3] + scr * 0x7D - 2) * 4),
                            0, x0 << 5, (row * strip[3]) << 5,
                            (s32)((f32)dsdx * D_80115558_vine_with_me), tile);
                    } else {
                        gSPScisTextureRectangle(gMainGfxPos++,
                            VWM_X((bx + 1) * 4 + xoff),
                            VWM_Y((lo + top[3] + scr * 0x7D - 2) * 4),
                            VWM_X((bx + 0x37) * 4 + xoff),
                            VWM_Y((hi + top[3] + scr * 0x7D - 2) * 4),
                            0, x0 << 5, (row * strip[3]) << 5,
                            (s32)((f32)dsdx * D_80115558_vine_with_me), tile);
                    }
                }
            }
        }
    }

    /* goal strip (RGBA16, 64 x 32) once a screen's layer 3 reaches column 5 */
    if (D_8011563C_vine_with_me < 3 || D_8011558C_vine_with_me >= 2) {
        spr = HuSprGet(D_800CD1DC_main[D_80115640_vine_with_me.unk00[15]].unk04, 0);
        pic = &spr->unk_84->unk00[spr->unk_90];
        gDPSetTextureLUT(gMainGfxPos++, G_TT_NONE);
        for (row = 0; row < 4; row++) {
            gDPLoadTextureTile(gMainGfxPos++, pic->unk00, G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0,
                               0, row * 8, 64, (row != 3) ? row * 8 + 9 : row * 8 + 8, 0,
                               G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            for (scr = 0; scr < 2; scr++) {
                s32 y0;

                if (D_801155A4_vine_with_me[scr] < 5) {
                    continue;
                }
                tex = ((7 - D_801155A4_vine_with_me[scr]) * step[3] + 0x79) * 4 + (s32)(scroll[scr][3] * 4.0);
                if (VWM_X(tex) >= 0xA00) {
                    continue;
                }
                y0 = scr * 0x7D + 0x39 + row * 8 - 2;
                if (VWM_Y(y0 * 4) >= 0x780) {
                    continue;
                }
                gSPScisTextureRectangle(gMainGfxPos++,
                    VWM_X(tex), VWM_Y(y0 * 4),
                    VWM_X(tex + 0xFC), VWM_Y(((row != 3) ? y0 + 8 : y0 + 7) * 4),
                    0, 0, row << 8, tile, tile);
            }
        }
    }
}

#undef VWM_X
#undef VWM_Y
