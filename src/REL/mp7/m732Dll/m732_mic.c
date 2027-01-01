/* MP7 mic library (controller version) for this game: see src/REL/mp7/mic/mp7mic.c */
/* Bowser Mode: the words are Bowser's */
#define BOWSER_MIC_LIB
#include "../m757Dll/bowser_mic.h"
#include "../mic/mp7mic.c"

/* Bowser Mode (m732_bowser.c): the free word 0x1C is his new call */
void m732_BowserMicWords(void)
{
    ((const char **)mp7MicWordText)[0x1C] = "Fire\x10" "ball";
    ((u8 *)mp7MicWordKey[0x1C])[0] = MP7MIC_KEY_A;
    ((u8 *)mp7MicWordKey[0x1C])[1] = MP7MIC_KEY_NONE;
}
