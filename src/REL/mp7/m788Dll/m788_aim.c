/* v17z233: Mathemortician (m788) aiming follows the grid on screen (Kyle 12-09).
 *
 * MP7 shuffles the numbers 1-9 over the 3 x 3 grid every turn. The game keeps one 32-byte cell per
 * number in its work block (work + 0x60 + (number - 1) * 0x20, position at +8/+12/+16: m788_f1_9650
 * sends the shot there). The controller mic library used to treat the stick as a phone keypad
 * (up = 1 2 3), so up could aim at a number drawn at the bottom. Here each number's cell is put
 * through camera 0 to the screen, sorted into rows by height and columns by x, and the library asks
 * which number sits in the aimed cell (centre by default, up/down/left/right/diagonals = the cell
 * next to it on screen). */
#include "dolphin.h"
#include "game/hsfex.h"
#include "port/ppc_thunks.h"

extern u32 m788_WorkGet(void);

static s32 m788AimMap[9];

static void m788_AimBuild(void)
{
    u32 work = m788_WorkGet();
    Vec pos, scr;
    float sx[9], sy[9];
    s32 order[9];
    s32 i, j, t, row;

    for (i = 0; i < 9; i++) {
        m788AimMap[i] = i;
    }
    if (work < 0x80000000 || work >= 0x94000000u) {
        return;
    }
    for (i = 0; i < 9; i++) {
        pos.x = (float)PpcLfs(work + 0x60u + (uint32_t)i * 0x20u + 8u);
        pos.y = (float)PpcLfs(work + 0x60u + (uint32_t)i * 0x20u + 12u);
        pos.z = (float)PpcLfs(work + 0x60u + (uint32_t)i * 0x20u + 16u);
        Hu3D3Dto2D(&pos, 1, &scr);
        sx[i] = scr.x;
        sy[i] = scr.y;
        order[i] = i;
    }
    /* rows: sort by screen y (top first) */
    for (i = 0; i < 9; i++) {
        for (j = i + 1; j < 9; j++) {
            if (sy[order[j]] < sy[order[i]]) {
                t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    }
    /* columns: within each row of three, sort by screen x (left first) */
    for (row = 0; row < 3; row++) {
        for (i = row * 3; i < row * 3 + 3; i++) {
            for (j = i + 1; j < row * 3 + 3; j++) {
                if (sx[order[j]] < sx[order[i]]) {
                    t = order[i];
                    order[i] = order[j];
                    order[j] = t;
                }
            }
        }
    }
    /* a grid that did not project (all cells on one spot) keeps the plain keypad order */
    if (sy[order[8]] - sy[order[0]] < 4.0f && sx[order[8]] - sx[order[0]] < 4.0f) {
        return;
    }
    for (i = 0; i < 9; i++) {
        m788AimMap[i] = order[i];
    }
}

/* cell 0..8 on screen (0 top left) -> word number (number - 1) */
s32 m788_AimCell(s32 cell)
{
    if (cell < 0 || cell > 8) {
        return -1;
    }
    if (cell == 0) {
        m788_AimBuild(); /* the window asks for cells 0..8 in order every frame */
    }
    return m788AimMap[cell];
}
