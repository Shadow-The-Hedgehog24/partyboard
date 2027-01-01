/* MP4 Deluxe item tables, read from the Deluxe main.dol (0x80071C42.. 0x800720C0, mp4dx-port/items-part1.md) */
static const u8 itemDxPrice[ITEMDX_MAX] = { 5, 5, 10, 10, 10, 7, 15, 5, 15, 10, 12, 25, 30, 30, 10, 5, 12, 30, 5, 30, 30, 30, 70, 15, 20, 5, 5, 12, 10, 7, 10, 10, 3, 9, 12, 10, 7, 5, 40 };
static const u8 itemDxSpaceW[ITEMDX_MAX] = { 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 91, 5, 7, 10, 7, 5, 7, 7, 7, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 };
static const u8 itemDxCarry[ITEMDX_MAX] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 0, 0, 0, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 0, 0 };
static const u8 itemDxBlockW[ITEMDX_MAX] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 3, 0, 2, 5, 5, 5, 0, 0, 72, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
/* shop weights: [0] early, [1..4] mid rank 1-4, [5..8] late rank 1-4 */
static const u8 itemDxShopW[9][ITEMDX_MAX] = {
    { 0, 3, 3, 2, 5, 4, 3, 3, 0, 4, 0, 2, 5, 5, 4, 0, 7, 0, 5, 0, 0, 0, 0, 5, 4, 0, 5, 0, 4, 5, 4, 5, 5, 4, 0, 5, 4, 0, 0 },
    { 0, 3, 3, 2, 5, 4, 3, 3, 0, 4, 0, 2, 5, 5, 4, 0, 7, 0, 5, 0, 0, 0, 0, 5, 4, 0, 5, 0, 4, 5, 4, 5, 5, 4, 0, 5, 4, 0, 0 },
    { 0, 3, 3, 2, 3, 3, 3, 3, 0, 4, 0, 2, 4, 3, 4, 0, 7, 0, 5, 0, 0, 0, 0, 5, 4, 0, 5, 0, 4, 5, 4, 5, 5, 4, 0, 5, 3, 3, 0 },
    { 0, 2, 2, 2, 2, 2, 2, 0, 3, 2, 2, 2, 8, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 4, 2, 0, 4, 0, 4, 4, 4, 4, 5, 4, 2, 3, 3, 3, 0 },
    { 0, 1, 2, 2, 2, 3, 2, 0, 3, 2, 2, 2, 8, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 4, 2, 0, 4, 0, 4, 4, 4, 4, 5, 4, 2, 3, 3, 4, 0 },
    { 0, 2, 3, 2, 2, 4, 3, 0, 3, 2, 2, 2, 4, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 4, 2, 0, 4, 0, 4, 4, 4, 4, 5, 4, 2, 5, 0, 0, 0 },
    { 0, 2, 3, 2, 2, 4, 3, 0, 2, 2, 2, 2, 8, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 4, 2, 0, 4, 0, 3, 3, 3, 4, 5, 4, 2, 5, 2, 3, 0 },
    { 0, 1, 3, 2, 2, 4, 3, 0, 3, 2, 2, 2, 10, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 4, 2, 0, 4, 0, 4, 3, 3, 4, 5, 3, 2, 3, 2, 4, 0 },
    { 0, 2, 3, 2, 2, 4, 3, 0, 3, 2, 2, 2, 20, 10, 4, 0, 7, 0, 4, 0, 0, 0, 0, 2, 2, 0, 4, 0, 4, 4, 4, 4, 5, 4, 2, 5, 2, 5, 0 }
};
static const u8 itemDxRare[ITEMDX_MAX] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };
/* names: 0 Mini Mushroom; 1 Mega Mushroom; 2 Super Mini Mushroom; 3 Super Mega Mushroom; 4 MiniMega Hammer; 5 Warp Pipe; 6 Swap Card; 7 Sparky Sticker; 8 Gaddlight; 9 Chomp Call; 10 Bowser Suit; 11 Boo Crystal Ball; 12 Magic Lamp; 13 Item Bag; 14 Bowser Phone; 15 Mushroom; 16 Golden Mushroom; 17 Hidden Block Card; 18 Cellular Shopper; 19 Barter Box; 20 Super Warp Pipe; 21 Chance Charm; 22 Wacky Watch; 23 Plunder Chest; 24 Gaddbrush; 25 Skeleton Key; 26 Warp Block; 27 Fly Guy; 28 Plus Block; 29 Minus Block; 30 Speed Block; 31 Slow Block; 32 Poison Mushroom; 33 Poison Shroom Bunch; 34 Double Dip; 35 Reverse Mushroom; 36 Mystery Sphere; 37 Dueling Swords; 38 Double Star Card */
