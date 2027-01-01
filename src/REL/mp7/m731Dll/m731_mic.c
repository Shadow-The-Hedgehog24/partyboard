/* MP7 mic library (controller version) for this game: see src/REL/mp7/mic/mp7mic.c */
/* Bowser Mode: the words are Bowser's */
#define BOWSER_MIC_LIB
#include "../m757Dll/bowser_mic.h"
#include "../mic/mp7mic.c"

/* Bowser Mode (m731_bowser.c): the call that did nothing in MP7 ("Goomba", the fifth word) sends the Koopa Kids */
void m731_BowserWords(void)
{
    ((const char **)mp7MicWordText)[0x19] = "Koopa\x10" "Kids";
    ((u8 *)mp7MicWordKey[0x19])[0] = MP7MIC_KEY_L;
    ((u8 *)mp7MicWordKey[0x19])[1] = MP7MIC_KEY_R;
}
