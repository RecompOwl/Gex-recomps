#include "gex.h"

/* 0x429200
   Packs the progress into a password */
void M1_MakePassword(char *password)
{
    int highestLevel;
    int nPlanetX;
    int cartoon2;
    int bitPos;
    int i;

    for (i = 0; i < COUNT_OF(abPasswordBits); i++) {
        abPasswordBits[i] = 0;
    }
    bitPos = 0;
    /* The map where Gex is */
    for (i = 0; i < COUNT_OF(abPasswordMapLevels); i++) {
        if (abPasswordMapLevels[i] == iCurrentLevel) {
            PASS_PutBits(abPasswordBits, i, 0, PWB_MAP);
            bitPos = PWB_MAP;
            break;
        }
    }
    /* Highest open level */
    highestLevel = 0;
    for (i = 0; i < COUNT_OF(abPasswordLevels); i++) {
        if ((abLevelProgress[abPasswordLevels[i]] & LVP_OPEN) != 0 || abBarRemote[abPasswordLevels[i]] != 0) {
            highestLevel = i;
        }
    }
    PASS_PutBits(abPasswordBits, highestLevel, bitPos, PWB_LEVEL);
    bitPos += PWB_LEVEL;
    /* Number of finished Planet X levels */
    for (nPlanetX = 0; nPlanetX < COUNT_OF(abPasswordPlanetX); nPlanetX++) {
        if ((abLevelProgress[abPasswordPlanetX[nPlanetX]] & LVP_FINISHED) == 0) {
            break;
        }
    }
    PASS_PutBits(abPasswordBits, nPlanetX, bitPos, PWB_PLANET_X);
    bitPos += PWB_PLANET_X;
    /* Boss won, or the map behind it opened */
    for (i = 0; i < COUNT_OF(abPasswordBossLevels); i++) {
        PASS_PutBits(abPasswordBits,
                     (abLevelProgress[abPasswordBossLevels[i]] & LVP_FINISHED) != 0 ||
                         abBarRemote[abPasswordMapLevels[i + 1]] != 0,
                     bitPos, 1);
        bitPos++;
    }
    PASS_PutBits(abPasswordBits, uRemotePieces, bitPos, PWB_REMOTE_PIECES);
    bitPos += PWB_REMOTE_PIECES;
    if ((abLevelProgress[LV_CARTOON2] & LVP_FINISHED) != 0) {
        cartoon2 = PWC_FINISHED;
    }
    else if (abBarRemote[LV_CARTOON2] != 0 || (abLevelProgress[LV_CARTOON2] & LVP_OPEN) != 0) {
        cartoon2 = PWC_OPEN;
    }
    else {
        cartoon2 = PWC_CLOSED;
    }
    PASS_PutBits(abPasswordBits, cartoon2, bitPos, PWB_CARTOON2);
    bitPos += PWB_CARTOON2;
    PASS_Encode(password + PASSWORD_CHECK_LETTERS, abPasswordBits, bitPos);
    PASS_SetChecksum(password);
    DEBUG_Printf("Got password %s\n", password);
}

/* 0x429390
   Unpacks a password into the progress tables; 0 if invalid */
int M1_ApplyPassword(char *password)
{
    int nLevels;
    int nPlanetX;
    int cartoon2;
    int mapLevel;
    int bitPos;
    int i;

    if (PASS_Check(password) == 0) {
        return 0;
    }
    PASS_Decode(abPasswordBits, password + PASSWORD_CHECK_LETTERS);
    DEBUG_Printf("sizeof main_map = %d\n", COUNT_OF(abPasswordMapLevels));
    iCurrentLevel = abPasswordMapLevels[PASS_GetBits(abPasswordBits, 0, PWB_MAP)];
    bitPos = PWB_MAP;
    DEBUG_Printf("Found level number %d\n", iCurrentLevel);
    nLevels = PASS_GetBits(abPasswordBits, bitPos, PWB_LEVEL) & 0xff;
    bitPos += PWB_LEVEL;
    DEBUG_Printf("Got level number %d\n", nLevels);
    /* All levels before it are finished */
    for (i = 0; i < nLevels; i++) {
        abLevelProgress[abPasswordLevels[i]] |= LVP_FINISHED | LVP_OPEN;
    }
    if (nLevels < COUNT_OF(abPasswordLevels)) {
        abLevelProgress[abPasswordLevels[nLevels]] |= LVP_OPEN;
    }
    nPlanetX = PASS_GetBits(abPasswordBits, bitPos, PWB_PLANET_X) & 0xff;
    bitPos += PWB_PLANET_X;
    for (i = 0; i < nPlanetX; i++) {
        abLevelProgress[abPasswordPlanetX[i]] |= LVP_FINISHED | LVP_OPEN;
    }
    if (nPlanetX < COUNT_OF(abPasswordPlanetX)) {
        abLevelProgress[abPasswordPlanetX[nPlanetX]] |= LVP_OPEN;
    }
    /* Bosses: a won one opens the map of the next world */
    for (i = 0; i < COUNT_OF(abPasswordBossLevels); i++) {
        if (PASS_GetBits(abPasswordBits, bitPos, 1) == 0) {
            abLevelProgress[abPasswordBossLevels[i]] &= ~LVP_FINISHED;
        }
        else {
            mapLevel = abPasswordMapLevels[i + 1];
            abLevelProgress[mapLevel] |= LVP_OPEN;
            if (mapLevel != LV_MAP_REZ) {
                abBarRemote[mapLevel] = 2;
            }
        }
        bitPos++;
    }
    uRemotePieces = PASS_GetBits(abPasswordBits, bitPos, PWB_REMOTE_PIECES);
    bitPos += PWB_REMOTE_PIECES;
    cartoon2 = PASS_GetBits(abPasswordBits, bitPos, PWB_CARTOON2) & 0xff;
    if (cartoon2 == PWC_FINISHED) {
        abLevelProgress[LV_CARTOON2] = LVP_FINISHED | LVP_OPEN;
    }
    else if (cartoon2 == PWC_OPEN) {
        abLevelProgress[LV_CARTOON2] = LVP_OPEN;
    }
    else {
        abLevelProgress[LV_CARTOON2] = 0;
        abLevelProgress[LV_CARTOON3] &= ~LVP_FINISHED;
    }
    abLevelProgress[LV_MAP_GRAVE] = LVP_OPEN;
    iPrevLevel = iCurrentLevel == LV_MAP_DOME ? LV_MAP_KUNGFU : LV_MAP_DOME;
    return 1;
}

/* 0x4295C0
   1 = valid: 8 letters of the 16 allowed ones, and the first 2 fit the sum of the other 6 */
int PASS_Check(char *password)
{
    int i;
    int n;
    uint pos;
    uint sum;

    for (i = 0; i < PASSWORD_LENGTH; i++) {
        for (n = 0; n < COUNT_OF(acPasswordLetters); n++) {
            if (acPasswordLetters[n] == password[i]) {
                break;
            }
        }
        if (n == COUNT_OF(acPasswordLetters)) {
            return 0;
        }
    }
    if (strlen(password) < PASSWORD_LENGTH) {
        return 0;
    }
    sum = 0;
    for (pos = PASSWORD_CHECK_LETTERS; pos < strlen(password); pos++) {
        sum += (byte)password[pos];
    }
    return acPasswordLetters[LOW_NIBBLE(sum)] == password[0] && acPasswordLetters[HIGH_NIBBLE(sum)] == password[1];
}

/* 0x429690
   First 2 letters = low byte of the sum of the other letters */
void PASS_SetChecksum(char *password)
{
    int i;
    uint sum;

    sum = 0;
    for (i = PASSWORD_CHECK_LETTERS; password[i] != '\0'; i++) {
        sum += (byte)password[i];
    }
    password[0] = acPasswordLetters[LOW_NIBBLE(sum)];
    password[1] = acPasswordLetters[HIGH_NIBBLE(sum)];
}

/* 0x4296D0
   Writes a number into the bit buffer */
void PASS_PutBits(byte *pBits, int value, int bitPos, int nBits)
{
    int nFree;
    int nHere;

    DEBUG_Printf("Put value %d %d %d %2x (addr = %p)\n", value, bitPos, nBits, pBits[bitPos / 8],
                 (void *)&pBits[bitPos / 8]);
    if (1 << nBits <= value) {
        DEBUG_Printf("Error: numbits %d too small for value %d\n", nBits, value);
    }
    for (; nBits != 0; nBits -= nHere) {
        /* As many bits as still fit into this byte */
        nFree = 8 - (bitPos & 7);
        nHere = min(nFree, nBits);
        pBits[bitPos / 8] |= (value & ((1 << nHere) - 1)) << (nFree - nHere);
        value >>= nHere;
        bitPos += nHere;
    }
    DEBUG_Printf("stream value now = %2x\n", pBits[(bitPos - 1) / 8]);
}

/* 0x4297B0
   Reads a number from the bit buffer */
int PASS_GetBits(byte *pBits, int bitPos, int nBits)
{
    int nFree;
    int nHere;
    int nDone;
    int value;

    value = 0;
    nDone = 0;
    for (; nBits != 0; nBits -= nHere) {
        /* As many bits as this byte still has */
        nFree = 8 - (bitPos & 7);
        nHere = min(nFree, nBits);
        value += ((pBits[bitPos / 8] >> (nFree - nHere)) & ((1 << nHere) - 1)) << nDone;
        nDone += nHere;
        bitPos += nHere;
    }
    DEBUG_Printf("Found value %d\n", value);
    return value;
}

/* 0x429850
   Bit buffer to text: XOR with abPasswordKey, 2 letters per byte, low half first */
void PASS_Encode(char *text, byte *pBits, int nBits)
{
    int i;
    byte bits;

    for (i = 0; i * 8 < nBits; i++) {
        bits = abPasswordKey[i % 4] ^ pBits[i];
        text[i * 2] = acPasswordLetters[LOW_NIBBLE(bits)];
        text[i * 2 + 1] = acPasswordLetters[HIGH_NIBBLE(bits)];
    }
    text[i * 2] = '\0';
}

/* Number of a password letter */
static int PASS_FindLetter(char letter)
{
    int n;

    n = 0;
    while (acPasswordLetters[n] != letter) {
        n++;
    }
    return n;
}

/* 0x4298C0
   Text to bit buffer; returns the number of bits */
int PASS_Decode(byte *pBits, char *text)
{
    int n;

    for (n = 0; text[n * 2] != '\0'; n++) {
        pBits[n] = abPasswordKey[n % 4] ^ (byte)(PASS_FindLetter(text[n * 2]) | PASS_FindLetter(text[n * 2 + 1]) << 4);
    }
    return n * 8;
}

/* 0x429940
   Clears the progress, applies the typed password and goes to the map */
void M1_StartFromPassword(void)
{
    SND_VoicePlay(VS_TITLE);
    eExitTransition = ET_FADE;
    MNU_RestorePadMap();
    iGameMode = GM_LOAD_SCENE;
    memset(abLevelRemotes, 0, sizeof(abLevelRemotes));
    memset(abBarRemote, 0, sizeof(abBarRemote));
    memset(abLevelProgress, 0, sizeof(abLevelProgress));
    PlayerClearHeldRemotes();
    /* Bad password: new game; level 3, LV_BONUS_7 and the maps are open */
    if (M1_ApplyPassword(szPasswordEntry) == 0) {
        abLevelProgress[LV_MAP_GRAVE] = LVP_OPEN;
        abLevelProgress[LV_GRAVE4] = LVP_OPEN;
        abLevelProgress[LV_BONUS_7] = LVP_OPEN;
        bShowGuideBoxes = 1;
        iCurrentLevel = LV_MAP_DOME;
        iPrevLevel = LV_MAP_GRAVE;
        uRemotePieces = 0;
        abLevelProgress[LV_MAP_DOME] = LVP_OPEN;
        return;
    }
    bShowGuideBoxes = 0;
    abLevelProgress[LV_MAP_DOME] = LVP_OPEN;
    abPadPressed.right = 0;
}
