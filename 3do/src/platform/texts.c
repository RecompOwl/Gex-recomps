/* The texts of the three help boxes. They are in the program of the 3DO, the file LaunchMe */
#include "gex.h"

#define NUM_TEXTS 3
#define MAX_TEXT_LENGTH 200

static char aszTexts[NUM_TEXTS][MAX_TEXT_LENGTH];
/* The same texts with the names of other buttons */
static char aszNamedTexts[NUM_TEXTS][MAX_TEXT_LENGTH];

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

/* Puts another word in place of the first one that is found */
static void TXT_ReplaceWord(char *text, const char *oldWord, const char *newWord)
{
    char szRest[MAX_TEXT_LENGTH];
    char *place;

    place = strstr(text, oldWord);
    if (place != NULL) {
        snprintf(szRest, sizeof(szRest), "%s", place + strlen(oldWord));
        snprintf(place, MAX_TEXT_LENGTH - (size_t)(place - text), "%s%s", newWord, szRest);
    }
}

/* The help boxes tell the player to press 'A' or Start of the 3DO pad. Gives the text with the keys, or the buttons of the
   gamepad, that do the same */
char *SYS_NameButtons(char *text)
{
    char szButton[16];
    char *namedText;
    int i;

    for (i = 0; i < NUM_TEXTS && text != aszTexts[i]; i++) {
    }
    if (i == NUM_TEXTS || PAD_Is3doPadShown()) {
        return text;
    }
    namedText = aszNamedTexts[i];
    memcpy(namedText, text, MAX_TEXT_LENGTH);
    TXT_ReplaceWord(namedText, "Start", PAD_GetBindingName(BIND_P));
    snprintf(szButton, sizeof(szButton), "'%s'", PAD_GetBindingName(BIND_A));
    TXT_ReplaceWord(namedText, "'A'", szButton);
    if (!PAD_IsGamepadUsed()) {
        TXT_ReplaceWord(namedText, "D-Pad", "Direction Keys");
        TXT_ReplaceWord(namedText, "button", "key");
    }
    return namedText;
}
