/* MP7 mic library (controller version) for this game: see src/REL/mp7/mic/mp7mic.c */
/* Bowser Mode: the words are Bowser's */
#define BOWSER_MIC_LIB
#include "../m757Dll/bowser_mic.h"
#include "../mic/mp7mic.c"

/* Bowser Mode (m729_bowser.c): X jumps down on the cog, so Shy Guy's call moves to Y; four free words are the way he
 * lands and breathes */
static void m729_MicWord(s32 word, const char *text, s32 key)
{
    ((const char **)mp7MicWordText)[word] = text;
    ((u8 *)mp7MicWordKey[word])[0] = key;
    ((u8 *)mp7MicWordKey[word])[1] = MP7MIC_KEY_NONE;
}

void m729_BowserWords(void)
{
    m729_MicWord(0x0F, "Shy\x10" "Guy", MP7MIC_KEY_Y);
    m729_MicWord(0x10, "Jump\x10" "down", MP7MIC_KEY_X);
    m729_MicWord(0x1C, "Fire\x10" "up", MP7MIC_KEY_SU);
    m729_MicWord(0x1D, "Fire\x10" "down", MP7MIC_KEY_SD);
    m729_MicWord(0x1E, "Fire\x10" "left", MP7MIC_KEY_SL);
    m729_MicWord(0x1F, "Fire\x10" "right", MP7MIC_KEY_SR);
}
