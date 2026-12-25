/* The texts of the three help boxes. They are in the program of the 3DO, the file LaunchMe */
#include "gex.h"

#define MAX_TEXT_LENGTH 200

static char aszTexts[3][MAX_TEXT_LENGTH];

/* Copies the text that begins like this. Stays empty when the program has no such text */
static char *EXE_FindText(const byte *program, uint size, const char *start, char *text)
{
    uint length;
    uint pos;
    uint i;

    length = (uint)strlen(start);
    text[0] = '\0';
    for (pos = 0; size >= length && pos <= size - length; pos++) {
        if (memcmp(program + pos, start, length) == 0) {
            for (i = 0; i < MAX_TEXT_LENGTH - 1 && pos + i < size && program[pos + i] != '\0'; i++) {
                text[i] = (char)program[pos + i];
            }
            text[i] = '\0';
            break;
        }
    }
    return text;
}

void SYS_LoadGameTexts(void)
{
    byte *program;
    uint size;

    size = 0;
    program = SYS_LoadFile("LaunchMe", &size);
    if (program == NULL) {
        size = 0;
    }
    pszGuideTurnOnTV = EXE_FindText(program, size, "To turn on a TV", aszTexts[0]);
    pszGuideControls = EXE_FindText(program, size, "Use The D-Pad", aszTexts[1]);
    pszGuideEnterLevel = EXE_FindText(program, size, "To enter a level", aszTexts[2]);
    free(program);
}
