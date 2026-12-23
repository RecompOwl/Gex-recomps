#include "gex.h"

/* 0x4097F0
   Called for every typed key: looks for a cheat word and sets u8CheatToActivate */
void M1_CheatKeyTyped(char key)
{
    char *word;
    char *typed;
    int n;
    uint cheat;
    char c;
    char *pNext;

    typed = acCheatKeys + 0x3f;
    word = acCheatKeys + 0x3e;
    n = 0x3f;
    do {
        /* Shift the typed keys by one; newest key first, so the words are stored backwards */
        c = *word;
        word--;
        *typed = c;
        typed--;
        n--;
    } while (n != 0);
    n = tolower((int)key);
    cheat = 0;
    u8CheatToActivate = CHEAT_NONE;
    acCheatKeys[0] = (char)n;
    do {
        /* Compare with all 11 words; 0xb = no cheat */
        typed = acCheatKeys;
        word = apszCheatWords[cheat];
        if (*word == '\0') {
LAB_0040985e:
            u8CheatToActivate = (E_CHEAT)cheat;
        }
        else {
            do {
                if (*word != *typed) break;
                pNext = word + 1;
                word++;
                typed++;
            } while (*pNext != '\0');
            if (*word == '\0') goto LAB_0040985e;
        }
        cheat++;
        if (10 < cheat) {
            return;
        }
    } while (true);
}
