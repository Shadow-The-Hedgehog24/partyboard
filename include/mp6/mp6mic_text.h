/* Mario Party 6 minigame port: what MP6's microphone words (message dir 0x45) are called in the word window and which
 * button says them (lib/mp6mic.c): m665 0-3, m666 4-12 (aim the numbers with the Control Stick like a number pad, A
 * fires), m667 13-16, m669 17-21, m670 23-28. */
#ifndef MP6MIC_TEXT_H
#define MP6MIC_TEXT_H

#define MP6MIC_WORD_NUM 29
static const char *mp6MicWordText[MP6MIC_WORD_NUM] = {
    "Fire", /* 00 */
    "Missile", /* 01 */
    "Laser", /* 02 */
    "Drop\x10""bombs", /* 03 */
    "1", /* 04 */
    "2", /* 05 */
    "3", /* 06 */
    "4", /* 07 */
    "5", /* 08 */
    "6", /* 09 */
    "7", /* 10 */
    "8", /* 11 */
    "9", /* 12 */
    "Forward", /* 13 */
    "Move\x10""back", /* 14 */
    "Right", /* 15 */
    "Left", /* 16 */
    "Up", /* 17 */
    "Down", /* 18 */
    "Right", /* 19 */
    "Left", /* 20 */
    "Scramble", /* 21 */
    "Ukiki", /* 22 */
    "Strawberry", /* 23 */
    "Apple", /* 24 */
    "Melon", /* 25 */
    "Orange", /* 26 */
    "Grape", /* 27 */
    "Banana", /* 28 */
};

/* button(s) for each word: MP6MIC_KEY_* */
static const u8 mp6MicWordKey[MP6MIC_WORD_NUM][2] = {
    { MP6MIC_KEY_A, MP6MIC_KEY_NONE }, /* 00 Fire */
    { MP6MIC_KEY_B, MP6MIC_KEY_NONE }, /* 01 Missile */
    { MP6MIC_KEY_X, MP6MIC_KEY_NONE }, /* 02 Laser */
    { MP6MIC_KEY_Y, MP6MIC_KEY_NONE }, /* 03 Drop bombs */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 04 1 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 05 2 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 06 3 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 07 4 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 08 5 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 09 6 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 10 7 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 11 8 */
    { MP6MIC_KEY_AIM, MP6MIC_KEY_NONE }, /* 12 9 */
    { MP6MIC_KEY_SU, MP6MIC_KEY_NONE }, /* 13 Forward */
    { MP6MIC_KEY_SD, MP6MIC_KEY_NONE }, /* 14 Move back */
    { MP6MIC_KEY_SR, MP6MIC_KEY_NONE }, /* 15 Right */
    { MP6MIC_KEY_SL, MP6MIC_KEY_NONE }, /* 16 Left */
    { MP6MIC_KEY_SU, MP6MIC_KEY_NONE }, /* 17 Up */
    { MP6MIC_KEY_SD, MP6MIC_KEY_NONE }, /* 18 Down */
    { MP6MIC_KEY_SR, MP6MIC_KEY_NONE }, /* 19 Right */
    { MP6MIC_KEY_SL, MP6MIC_KEY_NONE }, /* 20 Left */
    { MP6MIC_KEY_A, MP6MIC_KEY_NONE }, /* 21 Scramble */
    { MP6MIC_KEY_A, MP6MIC_KEY_NONE }, /* 22 Ukiki */
    { MP6MIC_KEY_A, MP6MIC_KEY_NONE }, /* 23 Strawberry */
    { MP6MIC_KEY_B, MP6MIC_KEY_NONE }, /* 24 Apple */
    { MP6MIC_KEY_X, MP6MIC_KEY_NONE }, /* 25 Melon */
    { MP6MIC_KEY_Y, MP6MIC_KEY_NONE }, /* 26 Orange */
    { MP6MIC_KEY_L, MP6MIC_KEY_NONE }, /* 27 Grape */
    { MP6MIC_KEY_R, MP6MIC_KEY_NONE }, /* 28 Banana */
};

#endif
