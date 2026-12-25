#include "gex.h"

/* 0x4097F0
   Called for every typed key: looks for a cheat word and sets u8CheatToActivate */
void M1_CheatKeyTyped(char key)
{
    char *word;
    char lowerKey;
    int cheat;

    /* The newest key comes first, so the cheat words are stored backwards */
    memmove(acCheatKeys + 1, acCheatKeys, sizeof(acCheatKeys) - 1);
    lowerKey = (char)tolower((int)key);
    u8CheatToActivate = CHEAT_NONE;
    acCheatKeys[0] = lowerKey;
    for (cheat = 0; cheat < (int)COUNT_OF(apszCheatWords); cheat++) {
        word = apszCheatWords[cheat];
        if (strncmp(word, acCheatKeys, strlen(word)) == 0) {
            u8CheatToActivate = (E_CHEAT)cheat;
        }
    }
}
