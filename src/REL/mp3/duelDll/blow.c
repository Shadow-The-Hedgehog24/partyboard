/* Blowhard (MP3 duel map 4, overlay 0x5E "duel04"; spaces MainFS 0x13 file 580, picture HVQ dir 27).
 * Thirteen short chains joined by four crossings (30 33 34 37: choose one of two ways, func_801173C8 ..
 * func_80117D38) and the centre (32): the whirlwind and the Belltop's event space. Passing the centre goes straight
 * on (func_80119840); after the bonus game the bell ringer is spun round by the whirlwind and picks one of the
 * other three ways (func_801198EC = func_80118D14 + func_80118850), the other player picks one of four on its next
 * turn (func_80119A30). Belltop at 31. Start: blue 27 (player 0), red 26 (player 1).
 * Event tables D_80119E9C and D_8011ADE8 (tools/dumpev.py). */
#include "duel.h"
#include "comlook.h"

#define BH_CENTRE 32

static s16 bhWhirlMdl = -1;


static const DTREE bh_80119F24[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80113D74 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_80119F3C[] = {
    { 21, 0x00000001, 0x00000000, bh_80119F24, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_80113F04 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_80119F60[] = {
    { 11, 0x00010005, 0x08D1A346, NULL, NULL },
    { 11, 0x00040005, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE bh_80119F84[] = {
    { 21, 0x00000001, 0x00000000, bh_80119F60, NULL },
    { 11, 0x00010005, 0x08D1A346, NULL, NULL },
    { 11, 0x00040005, 0x18D1A346, NULL, NULL },
    { 15, 0x00000003, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE bh_80119FC0[] = {
    { 22, 0x00000003, 0x00000000, bh_80119F3C, NULL },
    { 22, 0x00000002, 0x00000000, bh_80119F84, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_80119FE4[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_8011407C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_80119FFC[] = {
    { 21, 0x00000001, 0x00000000, bh_80119FE4, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_801141DC },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A020[] = {
    { 11, 0x00000005, 0x064C9932, NULL, NULL },
    { 11, 0x00010005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A044[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A020, NULL },
    { 11, 0x00000005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00010005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A074[] = {
    { 22, 0x00000003, 0x00000000, bh_80119FFC, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A044, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A098[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114294 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A0B0[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A098, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_801143F8 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A0D4[] = {
    { 11, 0x00000005, 0x064C9932, NULL, NULL },
    { 11, 0x00040005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A0F8[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A0D4, NULL },
    { 11, 0x00000005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00040005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A128[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A0B0, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A0F8, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A14C[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_801144E0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A164[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A14C, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_8011463C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A188[] = {
    { 11, 0x00020005, 0x064C9932, NULL, NULL },
    { 11, 0x00050005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A1AC[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A188, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00050005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A1DC[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A164, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A1AC, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A200[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114724 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A218[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A200, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114884 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A23C[] = {
    { 11, 0x00020005, 0x164C9932, NULL, NULL },
    { 11, 0x00010005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A260[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A23C, NULL },
    { 11, 0x00020005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00010005, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A290[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A218, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A260, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A2B4[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114950 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A2CC[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A2B4, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114AE4 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A2F0[] = {
    { 11, 0x00010005, 0x08D1A346, NULL, NULL },
    { 11, 0x00050005, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE bh_8011A314[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A2F0, NULL },
    { 11, 0x00010005, 0x08D1A346, NULL, NULL },
    { 11, 0x00050005, 0x18D1A346, NULL, NULL },
    { 15, 0x00000003, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE bh_8011A350[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A2CC, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A314, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A374[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114C60 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A38C[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A374, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114DF4 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A3B0[] = {
    { 11, 0x00030005, 0x08D1A346, NULL, NULL },
    { 11, 0x00060005, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE bh_8011A3D4[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A3B0, NULL },
    { 11, 0x00030005, 0x08D1A346, NULL, NULL },
    { 11, 0x00060005, 0x18D1A346, NULL, NULL },
    { 15, 0x00000003, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE bh_8011A410[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A38C, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A3D4, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A434[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80114F70 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A44C[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A434, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_801150D0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A470[] = {
    { 11, 0x00020005, 0x064C9932, NULL, NULL },
    { 11, 0x00030005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A494[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A470, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A4C4[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A44C, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A494, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A4E8[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115188 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A500[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A4E8, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_801152F0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A524[] = {
    { 11, 0x00020005, 0x064C9932, NULL, NULL },
    { 11, 0x00060005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A548[] = {
    { 21, 0x00000000, 0x00000000, bh_8011A524, NULL },
    { 11, 0x00020005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00060005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A578[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A500, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A548, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A59C[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_801153D8 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A5B4[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A59C, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_8011553C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A5D8[] = {
    { 11, 0x00000005, 0x064C9932, NULL, NULL },
    { 11, 0x00070005, 0x1B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A5FC[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A5D8, NULL },
    { 11, 0x00000005, 0x0B56AD5A, NULL, NULL },
    { 11, 0x00070005, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A62C[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A5B4, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A5FC, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A650[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115624 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A668[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A650, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115780 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A68C[] = {
    { 11, 0x00000005, 0x164C9932, NULL, NULL },
    { 11, 0x00030005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A6B0[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A68C, NULL },
    { 11, 0x00000005, 0x1B56AD5A, NULL, NULL },
    { 11, 0x00030005, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x1B56AD5A, NULL, NULL },
};
static const DTREE bh_8011A6E0[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A668, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A6B0, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A704[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115834 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A71C[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A704, NULL },
    {  5, 0x00000000, 0x0C993264, NULL, bh_801159C4 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A740[] = {
    { 11, 0x00030005, 0x08D1A346, NULL, NULL },
    { 11, 0x00070005, 0x18D1A346, NULL, NULL },
    {  0, 0x00000000, 0x164C9932, NULL, NULL },
};
static const DTREE bh_8011A764[] = {
    { 21, 0x00000001, 0x00000000, bh_8011A740, NULL },
    { 11, 0x00030005, 0x08D1A346, NULL, NULL },
    { 11, 0x00070005, 0x18D1A346, NULL, NULL },
    { 15, 0x00000003, 0x164C9932, NULL, NULL },
    {  0, 0x00000000, 0x18D1A346, NULL, NULL },
};
static const DTREE bh_8011A7A0[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A71C, NULL },
    { 22, 0x00000002, 0x00000000, bh_8011A764, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011A7C4[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115B3C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A7DC[] = {
    { 11, 0x00060005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x078F1E3C, NULL, NULL },
};
static const DTREE bh_8011A7F4[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A7C4, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011A7DC, NULL },
    { 11, 0x00060005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011A830[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80115DA8 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A848[] = {
    { 11, 0x00070005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011A86C[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A830, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011A848, NULL },
    { 11, 0x00070005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x08D1A346, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011A8A8[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80116168 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A8C0[] = {
    { 11, 0x00070005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011A8E4[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A8A8, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011A8C0, NULL },
    { 11, 0x00070005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011A914[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_801163C0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A92C[] = {
    { 11, 0x00040005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011A950[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A914, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011A92C, NULL },
    { 11, 0x00040005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011A980[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_8011678C },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011A998[] = {
    { 11, 0x00040005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011A9BC[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A980, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011A998, NULL },
    { 11, 0x00040005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011A9EC[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_801169EC },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011AA04[] = {
    { 11, 0x00050005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x0A142850, NULL, NULL },
};
static const DTREE bh_8011AA1C[] = {
    { 22, 0x00000003, 0x00000000, bh_8011A9EC, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011AA04, NULL },
    { 11, 0x00050005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011AA58[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80116DA0 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011AA70[] = {
    { 11, 0x00050005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011AA88[] = {
    { 22, 0x00000003, 0x00000000, bh_8011AA58, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011AA70, NULL },
    { 11, 0x00050005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011AAC4[] = {
    {  5, 0x00000000, 0x0C993264, NULL, bh_80117004 },
    {  0, 0x00000000, 0x1C993264, NULL, NULL },
};
static const DTREE bh_8011AADC[] = {
    { 11, 0x00060005, 0x0B56AD5A, NULL, NULL },
    {  0, 0x00000000, 0x08D1A346, NULL, NULL },
};
static const DTREE bh_8011AAF4[] = {
    { 22, 0x00000003, 0x00000000, bh_8011AAC4, NULL },
    { 21, 0x00000001, 0x00000000, bh_8011AADC, NULL },
    { 11, 0x00060005, 0x0B56AD5A, NULL, NULL },
    { 15, 0x00000003, 0x064C9932, NULL, NULL },
    {  0, 0x00000000, 0x0142850A, NULL, NULL },
};
static const DTREE bh_8011AB30[] = {
    { 21, 0x00000000, 0x078C941E, NULL, NULL },
    { 21, 0x00000001, 0x02879432, NULL, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011AB54[] = {
    { 21, 0x00000000, 0x02879432, NULL, NULL },
    { 21, 0x00000001, 0x078C941E, NULL, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};
static const DTREE bh_8011AB78[] = {
    { 21, 0x00000000, 0x02879432, NULL, NULL },
    { 21, 0x00000001, 0x078C941E, NULL, NULL },
    {  0, 0x00000000, 0x064C9932, NULL, NULL },
};

/* ---- the whirlwind (func_8010E964 create, func_8010EAF0 speeds up, func_8010EC0C slows down) ---- */

static void WhirlCreate(void)
{
    Vec pos;
    s16 m = Hu3DModelCreateFile(MP3D_FILE_OBJ(MP3D_OBJ_WHIRL));

    bhWhirlMdl = m;
    if (m < 0) {
        return;
    }
    Hu3DModelCameraSet(m, 1);
    Hu3DModelLayerSet(m, 1);
    Hu3DModelScaleSet(m, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f, MP3D_MDL_SCALE * 1.6666666f);
    DuelSpacePos(BH_CENTRE, &pos);
    Hu3DModelPosSet(m, pos.x, pos.y, pos.z);
    /* func_8001C814(2, 1): standing still */
    Hu3DMotionTimeSet(m, 0.0f);
    Hu3DModelAttrSet(m, HU3D_MOTATTR_PAUSE);
}

static void WhirlKill(void)
{
    if (bhWhirlMdl >= 0) {
        Hu3DModelKill(bhWhirlMdl);
    }
    bhWhirlMdl = -1;
}

static void WhirlSpeed(BOOL up)
{
    float f;
    s16 m = bhWhirlMdl;

    if (m < 0) {
        return;
    }
    if (up) {
        Hu3DModelAttrReset(m, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(m, HU3D_MOTATTR_LOOP);
    }
    for (f = up ? 0.0f : 1.0f; up ? (f <= 1.0f) : (f >= 0.0f); f += up ? 0.025f : -0.025f) {
        Hu3DMotionSpeedSet(m, f);
        HuPrcVSleep();
    }
    Hu3DMotionSpeedSet(m, up ? 1.0f : 0.0f);
    if (!up) {
        Hu3DMotionTimeSet(m, 0.0f);
        Hu3DModelAttrSet(m, HU3D_MOTATTR_PAUSE);
    }
}

/* ---- crossings ---- */

typedef struct {
    s16 from;        /* where the player came from (-1: any other) */
    s8 chain, idx;   /* the next space before choosing */
    s16 way[2];      /* the two ways (way[0] = the default) */
    const DTREE *tree;
    s8 revOn0;       /* way[0] walks its chain backward */
} BHCROSS;

static void Cross(const BHCROSS *c)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = DuelSpaceGet(p->blink, p->bidx);
    s16 w[2];
    s32 i;

    p->rev &= ~1; /* func_800ECE10 */
    for (i = 0; i < 2 && c[i].from != back; i++) {
    }
    c = &c[i];
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelNextSet(cur, c->chain, c->idx);
    HuPrcVSleep();
    w[0] = c->way[0];
    w[1] = c->way[1];
    DuelStepCountShow(cur, -1);
    if (DuelJunction(cur, 2, w, c->tree, FALSE) != 0) {
        DuelNextSpaceSet(cur, c->way[1]);
        DuelPlayerPlace(cur); /* func_800ED788 */
    } else if (c->revOn0) {
        p->rev |= 1; /* func_800ECDE8 */
    }
    DuelStepCountShow(cur, duelWalkNum);
}

/* func_801173C8 (30): D_8011AB9C / D_8011ABA4 / D_8011ABAC */
static const BHCROSS bhCross30[3] = {
    { 20, 1, 0, { 18, 22 }, bh_80119FC0, 0 },
    { 22, 0, 4, { 20, 18 }, bh_8011A074, 1 },
    { -1, 0, 4, { 20, 22 }, bh_8011A128, 1 },
};
/* func_801176F0 (37): D_8011ABC4 / D_8011ABCC / D_8011ABD4 */
static const BHCROSS bhCross37[3] = {
    { 14, 2, 0, { 11, 12 }, bh_8011A1DC, 0 },
    { 12, 1, 4, { 14, 11 }, bh_8011A290, 1 },
    { -1, 1, 4, { 14, 12 }, bh_8011A350, 1 },
};
/* func_80117A14 (34): D_8011ABEC / D_8011ABF4 / D_8011ABFC */
static const BHCROSS bhCross34[3] = {
    { 8, 3, 0, { 5, 6 }, bh_8011A410, 0 },
    { 6, 2, 4, { 8, 5 }, bh_8011A4C4, 1 },
    { -1, 2, 4, { 8, 6 }, bh_8011A578, 1 },
};
/* func_80117D38 (33): D_8011AC14 / D_8011AC1C / D_8011AC24 */
static const BHCROSS bhCross33[3] = {
    { 3, 0, 0, { 1, 24 }, bh_8011A62C, 0 },
    { 24, 3, 4, { 3, 1 }, bh_8011A6E0, 1 },
    { -1, 3, 4, { 3, 24 }, bh_8011A7A0, 1 },
};

static void Cross30(void)
{
    Cross(bhCross30);
}
static void Cross37(void)
{
    Cross(bhCross37);
}
static void Cross34(void)
{
    Cross(bhCross34);
}
static void Cross33(void)
{
    Cross(bhCross33);
}

/* ---- the chains' ends (func_80118060 .. func_80118774): which way on past the crossings / the centre ---- */

typedef struct {
    s16 space;
    s8 whenRev;          /* the rule applies when (rev & 1) == whenRev */
    s16 next, nn;        /* -1: unchanged */
    s16 elseNext, elseNn;
} BHEND;

static const BHEND bhEnd[] = {
    { 1, 1, 0x21, 3, -1, -1 },      /* 80118060 */
    { 20, 0, 0x1E, 0x12, -1, -1 },  /* 801180B4 */
    { 18, 1, 0x1E, 0x14, -1, -1 },  /* 80118108 */
    { 14, 0, 0x25, 0x0B, -1, -1 },  /* 8011815C */
    { 11, 1, 0x25, 0x0E, -1, -1 },  /* 801181B0 */
    { 8, 0, 0x22, 5, -1, -1 },      /* 80118204 */
    { 5, 1, 0x22, 8, -1, -1 },      /* 80118258 */
    { 3, 0, 0x21, 1, -1, -1 },      /* 801182AC */
    { 22, 0, -1, 0x20, 0x1E, 0x14 }, /* 80118300 */
    { 19, 1, -1, 0x1E, 0x20, 7 },   /* 8011835C */
    { 12, 0, -1, 0x20, 0x25, 0x0E }, /* 801183B4 */
    { 13, 1, -1, 0x25, 0x20, 0x19 }, /* 80118410 */
    { 6, 0, -1, 0x20, 0x22, 8 },    /* 80118468 */
    { 7, 1, -1, 0x22, 0x20, 0x13 }, /* 801184C4 */
    { 24, 0, -1, 0x20, 0x21, 3 },   /* 8011851C */
    { 25, 1, -1, 0x21, 0x20, 0x0D }, /* 80118578 */
    { 21, 0, -1, 0x1E, -1, -1 },    /* 801185D0 */
    { 23, 1, -1, 0x21, -1, -1 },    /* 8011860C */
    { 2, 0, -1, 0x21, -1, -1 },     /* 80118648 */
    { 4, 1, -1, 0x22, -1, -1 },     /* 80118684 */
    { 9, 0, -1, 0x22, -1, -1 },     /* 801186C0 */
    { 10, 1, -1, 0x25, -1, -1 },    /* 801186FC */
    { 15, 0, -1, 0x25, -1, -1 },    /* 80118738 */
    { 17, 1, -1, 0x1E, -1, -1 },    /* 80118774 */
};

static void ChainEnd(void)
{
    s32 cur = DCUR();
    s32 space = DuelPlayerSpace(cur);
    s32 rev = DP(cur)->rev & 1;
    u32 i;

    for (i = 0; i < sizeof(bhEnd) / sizeof(bhEnd[0]); i++) {
        const BHEND *e = &bhEnd[i];
        s16 n, nn;

        if (e->space != space) {
            continue;
        }
        if (rev == e->whenRev) {
            n = e->next;
            nn = e->nn;
        } else {
            n = e->elseNext;
            nn = e->elseNn;
        }
        if (n >= 0) {
            DuelNextSpaceSet(cur, n);
        }
        if (nn >= 0) {
            DuelNextNextSpaceSet(cur, nn);
        }
        return;
    }
}

/* ---- the centre ---- */

/* arrows to num ways; COM takes comPick (its trees), humans the stick */
static s32 PickWays(s32 player, s32 num, s16 *way, s32 comPick)
{
    Vec to[4];
    s32 i;

    for (i = 0; i < num; i++) {
        DuelSpacePos(way[i], &to[i]);
    }
    return DuelArrowPick(player, num, to, DuelIsCom(player) ? comPick : -1, FALSE);
}

/* func_80119840: straight on through the centre */
static void CentreStraight(void)
{
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = DuelSpaceGet(p->blink, p->bidx);
    s32 to = 0x19;

    if (back == 0x0D) {
        to = 0x19;
    } else if (back == 7) {
        to = 0x13;
    } else if (back == 0x13) {
        to = 7;
    } else if (back == 0x19) {
        to = 0x0D;
    }
    DuelNextSpaceSet(cur, to);
}

/* func_80118D14: the whirlwind spins the duelist and the partners (yaw = f * 10, f 0 -> 120 -> 0 by 5 a frame),
   the partners swap places; sound 0x1EB */
static void WhirlSpin(void)
{
    s32 cur = DCUR();
    float f, yaw0[3];
    s32 who;

    DuelFX(0x1EB, 0x31F);
    WhirlSpeed(TRUE);
    for (who = 0; who < 3; who++) {
        s16 m = (who == 1) ? duelPlayerMdl[cur] : DuelPartnerMdl(cur, who >> 1);

        yaw0[who] = (m >= 0) ? Hu3DData[m].rot.y : 0.0f;
    }
    for (f = 0.0f; f < 120.0f; f += 2.5f) {
        for (who = 0; who < 3; who++) {
            s16 m = (who == 1) ? duelPlayerMdl[cur] : DuelPartnerMdl(cur, who >> 1);

            if (m >= 0) {
                Hu3DModelRotSet(m, 0.0f, yaw0[who] + f * 10.0f, 0.0f);
            }
        }
        HuPrcVSleep();
    }
    DuelPartnersSwap(cur);
    DuelPartnersRefresh(cur);
    for (f = 120.0f; f > 0.0f; f -= 2.5f) {
        for (who = 0; who < 3; who++) {
            s16 m = (who == 1) ? duelPlayerMdl[cur] : DuelPartnerMdl(cur, who >> 1);

            if (m >= 0) {
                Hu3DModelRotSet(m, 0.0f, yaw0[who] + f * 10.0f, 0.0f);
            }
        }
        HuPrcVSleep();
    }
    WhirlSpeed(FALSE);
    DuelPlayerPlace(cur);
}

/* func_80118850: one of the other three ways from the centre (by where the player came from); every way out of
   the centre walks its chain backward */
static void CentreWay(void)
{
    static const s16 from[4] = { 19, 13, 7, 25 };
    static const s16 ways[4][3] = { { 7, 25, 13 }, { 25, 19, 7 }, { 19, 13, 25 }, { 13, 7, 19 } };
    static const DTREE *const tree[4][2] = {
        { bh_8011A7F4, bh_8011A86C }, { bh_8011A8E4, bh_8011A950 },
        { bh_8011A9BC, bh_8011AA1C }, { bh_8011AA88, bh_8011AAF4 },
    };
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s32 back = DuelSpaceGet(p->blink, p->bidx);
    s16 w[3];
    s32 k, pick, com = 0;

    p->rev &= ~1;
    for (k = 0; k < 4 && from[k] != back; k++) {
    }
    if (k == 4) {
        return;
    }
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    DuelNextSpaceSet(cur, ways[k][0]);
    HuPrcVSleep();
    w[0] = ways[k][0];
    w[1] = ways[k][1];
    w[2] = ways[k][2];
    if (DuelIsCom(cur) && DuelTreeRun(tree[k][0])) {
        com = DuelTreeRun(tree[k][1]) ? 2 : 1;
    }
    pick = PickWays(cur, 3, w, com);
    if (pick != 0) {
        DuelNextSpaceSet(cur, ways[k][pick]);
        DuelPlayerPlace(cur);
    }
    p->rev |= 1;
}

/* func_801198EC (ovl 0x81 D_80101A98) */
static void WhirlResume(void)
{
    WhirlSpin();
    CentreWay();
}

/* func_80119910: the other player waits at the centre, facing 19 */
static void WhirlBonusEnd(void)
{
    s32 other = DCUR() ^ 1;
    MP3DUELPLAYER *p = DP(other);
    Vec a, b, mid, f, r;
    s8 c, i;

    DuelSpaceFind(BH_CENTRE, &c, &i);
    p->clink = c;
    p->cidx = i;
    DuelSpaceFind(0x13, &c, &i);
    p->nlink = c;
    p->nidx = i;
    DuelSpaceFind(0x0D, &c, &i);
    p->blink = c;
    p->bidx = i;
    p->rev = 0;
    p->nnlink = -2;
    p->nnidx = -2;
    DuelSpacePos(BH_CENTRE, &a);
    DuelSpacePos(31, &b);
    mid.x = (a.x + b.x) * 0.5f;
    mid.y = (a.y + b.y) * 0.5f;
    mid.z = (a.z + b.z) * 0.5f;
    f = mid;
    r = mid;
    f.z -= 12.0f * MP3D_UNIT;
    r.x += 12.0f * MP3D_UNIT;
    DuelPlayerPosSet(other, &mid);
    DuelPartnerPosSet(other, 0, &f);
    DuelPartnerPosSet(other, 1, &r);
}

/* func_80119A30 (act 8 on the centre): the waiting player picks one of the four ways (D_8011ADDC) */
static void CentreFour(void)
{
    static const s16 ways[4] = { 19, 13, 7, 25 };
    s32 cur = DCUR();
    MP3DUELPLAYER *p = DP(cur);
    s16 w[4];
    s32 pick, com = 0, i;
    s8 c, x;

    if (p->nnlink != -2 || p->nnidx != -2) {
        return;
    }
    p->nnlink = -1;
    p->nnidx = -1;
    DuelPlayerMot(cur, DUEL_MOT_IDLE, TRUE);
    HuPrcVSleep();
    for (i = 0; i < 4; i++) {
        w[i] = ways[i];
    }
    if (DuelIsCom(cur) && DuelTreeRun(bh_8011AB30)) {
        com = 1;
        if (DuelTreeRun(bh_8011AB54)) {
            com = DuelTreeRun(bh_8011AB78) ? 3 : 2;
        }
    }
    pick = PickWays(cur, 4, w, com);
    if (pick == 1) {
        DuelNextSpaceSet(cur, 0x0D);
        DuelSpaceFind(0x13, &c, &x);
        p->blink = c;
        p->bidx = x;
    } else if (pick == 2) {
        DuelNextSpaceSet(cur, 7);
    } else if (pick == 3) {
        DuelNextSpaceSet(cur, 0x19);
    }
    DuelPlayerPlace(cur);
    p->rev |= 1;
}

/* func_801187B8: the opponent on my next space -> battle 3 when we walk the same way, else 0 */
static s32 WhirlBattle(void)
{
    MP3DUELPLAYER *me = DP(DCUR());
    MP3DUELPLAYER *opp = DP(DOPP());
    s32 same;

    if (me->nlink != opp->clink || me->nidx != opp->cidx) {
        return -1;
    }
    same = (me->rev & 1) ? ((opp->rev & 1) == 0) : (opp->rev & 1);
    return same ? 3 : 0;
}

static const DEVENT bhEvent[] = {
    /* D_80119E9C */
    { 27, EV_PASS, DuelLapEvent0 },
    { 26, EV_PASS, DuelLapEvent1 },
    { 32, EV_PASS, CentreStraight },
    { 32, EV_PASS, DuelBellPass },
    { 32, EV_STEP, CentreFour },
    /* D_8011ADE8 */
    { 30, EV_PASS, Cross30 },
    { 37, EV_PASS, Cross37 },
    { 34, EV_PASS, Cross34 },
    { 33, EV_PASS, Cross33 },
    { 1, EV_PASS, ChainEnd },
    { 20, EV_PASS, ChainEnd },
    { 18, EV_PASS, ChainEnd },
    { 14, EV_PASS, ChainEnd },
    { 11, EV_PASS, ChainEnd },
    { 8, EV_PASS, ChainEnd },
    { 5, EV_PASS, ChainEnd },
    { 3, EV_PASS, ChainEnd },
    { 22, EV_PASS, ChainEnd },
    { 19, EV_PASS, ChainEnd },
    { 12, EV_PASS, ChainEnd },
    { 13, EV_PASS, ChainEnd },
    { 6, EV_PASS, ChainEnd },
    { 7, EV_PASS, ChainEnd },
    { 24, EV_PASS, ChainEnd },
    { 25, EV_PASS, ChainEnd },
    { 21, EV_PASS, ChainEnd },
    { 23, EV_PASS, ChainEnd },
    { 2, EV_PASS, ChainEnd },
    { 4, EV_PASS, ChainEnd },
    { 9, EV_PASS, ChainEnd },
    { 10, EV_PASS, ChainEnd },
    { 15, EV_PASS, ChainEnd },
    { 17, EV_PASS, ChainEnd },
};

static const s8 bhHappen[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1 };

const DBOARD duelBoardBlowhard = {
    "Blowhard",
    bhEvent,
    sizeof(bhEvent) / sizeof(bhEvent[0]),
    WhirlCreate,
    WhirlKill,
    WhirlBattle,
    DuelHappenCommon,
    WhirlBonusEnd,
    26, /* red corner */
    27, /* blue corner */
    bhHappen,
    32, /* the Belltop's event space (the centre) */
    31, /* the Belltop */
    { -1, -1 },
    NULL,
    -2,
    { { 0.0f, -12.0f }, { 12.0f, 0.0f } },
    WhirlResume,
};
