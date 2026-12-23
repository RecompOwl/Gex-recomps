#include "gex.h"

/* 0x429200
   Packs the progress into a password */
void M1_MakePassword(char *password)
{
    uint mapIndex;
    uint nPlanetX;
    int bMapOpen;
    int level8State;
    uint levelIndex;
    uint highestLevel;
    uint bossIndex;
    int mapBits;
    int bitPos;
    int nextBitPos;

    mapBits = 0;
    highestLevel = 0;
    abPasswordBits[0] = 0;
    abPasswordBits[1] = 0;
    abPasswordBits[2] = 0;
    abPasswordBits[3] = 0;
    abPasswordBits[4] = 0;
    abPasswordBits[5] = 0;
    abPasswordBits[6] = 0;
    abPasswordBits[7] = 0;
    abPasswordBits[8] = 0;
    abPasswordBits[9] = 0;
    for (mapIndex = 0; mapIndex < 7; mapIndex++) {
        /* 3 bits: map level */
        if ((uint)abPasswordMapLevels[mapIndex] == iCurrentLevel) {
            mapBits = 3;
            PASS_PutBits(abPasswordBits, mapIndex, 0, 3);
            break;
        }
    }
    for (levelIndex = 0; levelIndex < 19; levelIndex++) {
        /* 5 bits: highest open main level */
        if ((abLevelProgress[abPasswordLevels[levelIndex]] & LVP_OPEN) != 0 ||
            abBarRemote[abPasswordLevels[levelIndex]] != 0) {
            highestLevel = levelIndex;
        }
    }
    PASS_PutBits(abPasswordBits, highestLevel, mapBits, 5);
    for (nPlanetX = 0; nPlanetX < 8; nPlanetX++) {
        /* 4 bits: finished Planet X levels */
        if ((abLevelProgress[abPasswordPlanetX[nPlanetX]] & LVP_FINISHED) == 0) {
            break;
        }
    }
    PASS_PutBits(abPasswordBits, nPlanetX, mapBits + 5, 4);
    nextBitPos = mapBits + 9;
    for (bossIndex = 0; bossIndex < 4; bossIndex++) {
        bitPos = nextBitPos;
        /* 4 x 1 bit: map levels opened */
        if ((abLevelProgress[abPasswordBossLevels[bossIndex]] & LVP_FINISHED) != 0 ||
            (bMapOpen = 0, abBarRemote[abPasswordMapLevels[bossIndex + 1]] != 0)) {
            bMapOpen = 1;
        }
        PASS_PutBits(abPasswordBits, bMapOpen, bitPos, 1);
        nextBitPos = bitPos + 1;
    }
    PASS_PutBits(abPasswordBits, uRemotePieces, bitPos + 1, 5);
    /* 2 bits: level 8 (cartoon2) */
    if ((abLevelProgress[LV_CARTOON2] & LVP_FINISHED) == 0) {
        if (abBarRemote[8] != 0 || (level8State = 0, (abLevelProgress[LV_CARTOON2] & LVP_OPEN) != 0)) {
            level8State = 2;
        }
    }
    else {
        level8State = 1;
    }
    PASS_PutBits(abPasswordBits, level8State, bitPos + 6, 2);
    PASS_Encode(password + 2, abPasswordBits, bitPos + 8);
    PASS_SetChecksum(password);
    DEBUG_Printf("Got password %s\n", password);
}

/* 0x429390
   Unpacks a password into the progress tables; 0 if invalid */
int M1_ApplyPassword(char *password)
{
    int nLevels;
    int nPlanetX;
    int level8State;
    int mapLevel;
    int i;

    /* Checksum wrong: reject */
    if (PASS_Check(password) == 0) {
        return 0;
    }
    PASS_Decode(abPasswordBits, password + 2);
    DEBUG_Printf("sizeof main_map = %d\n", 7);
    iCurrentLevel = abPasswordMapLevels[PASS_GetBits(abPasswordBits, 0, 3)];
    DEBUG_Printf("Found level number %d\n", iCurrentLevel);
    nLevels = PASS_GetBits(abPasswordBits, 3, 5) & 0xff;
    DEBUG_Printf("Got level number %d\n", nLevels);
    /* All levels before it are finished */
    for (i = 0; i < nLevels; i++) {
        abLevelProgress[abPasswordLevels[i]] |= LVP_FINISHED | LVP_OPEN;
    }
    if (nLevels < 19) {
        abLevelProgress[abPasswordLevels[nLevels]] |= LVP_OPEN;
    }
    nPlanetX = PASS_GetBits(abPasswordBits, 8, 4) & 0xff;
    for (i = 0; i < nPlanetX; i++) {
        abLevelProgress[abPasswordPlanetX[i]] |= LVP_FINISHED | LVP_OPEN;
    }
    if (nPlanetX < 8) {
        abLevelProgress[abPasswordPlanetX[nPlanetX]] |= LVP_OPEN;
    }
    /* Bosses: a won one opens the map of the next world */
    for (i = 0; i < 4; i++) {
        if (PASS_GetBits(abPasswordBits, 12 + i, 1) == 0) {
            abLevelProgress[abPasswordBossLevels[i]] &= ~LVP_FINISHED;
        }
        else {
            mapLevel = abPasswordMapLevels[i + 1];
            abLevelProgress[mapLevel] |= LVP_OPEN;
            if (mapLevel != 52) {
                abBarRemote[mapLevel] = 2;
            }
        }
    }
    uRemotePieces = PASS_GetBits(abPasswordBits, 16, 5);
    level8State = PASS_GetBits(abPasswordBits, 21, 2) & 0xff;
    if (level8State == 1) {
        abLevelProgress[LV_CARTOON2] = LVP_FINISHED | LVP_OPEN;
    }
    else if (level8State == 2) {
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

    for (i = 0; i < 8; i++) {
        for (n = 0; n < 16; n++) {
            if (acPasswordLetters[n] == password[i]) {
                break;
            }
        }
        /* Not one of the 16 password letters */
        if (n == 16) {
            return 0;
        }
    }
    if (strlen(password) < 8) {
        return 0;
    }
    sum = 0;
    for (pos = 2; pos < strlen(password); pos++) {
        sum += (byte)password[pos];
    }
    /* Letters 1 and 2 are the sum of the others */
    if (acPasswordLetters[sum & 0xf] == password[0] && acPasswordLetters[(sum & 0xf0) >> 4] == password[1]) {
        return 1;
    }
    return 0;
}

/* 0x429690
   First 2 letters = low byte of the sum of the other letters */
void PASS_SetChecksum(char *password)
{
    int i;
    uint sum;

    sum = 0;
    for (i = 2; password[i] != '\0'; i++) {
        sum += (byte)password[i];
    }
    password[0] = acPasswordLetters[sum & 0xf];
    password[1] = acPasswordLetters[(sum & 0xf0) >> 4];
}

/* 0x4296D0
   Writes a number into the bit buffer */
void PASS_PutBits(byte *pBits, int value, int bitPos, int nBits)
{
    int nFree;
    int nHere;

    DEBUG_Printf("Put value %d %d %d %2x (addr = %x)\n", value, bitPos, nBits, pBits[bitPos / 8], &pBits[bitPos / 8]);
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
        bits = abPasswordKey[i & 3] ^ pBits[i];
        text[i * 2] = acPasswordLetters[bits & 0xf];
        text[i * 2 + 1] = acPasswordLetters[bits >> 4];
    }
    text[i * 2] = '\0';
}

/* 0x4298C0
   Text to bit buffer; returns the number of bits */
int PASS_Decode(byte *pBits, char *text)
{
    int n;
    uint value;

    for (n = 0; *text != '\0'; n++) {
        /* Look both letters up in the list of the password letters */
        value = 0;
        while (acPasswordLetters[value] != text[0]) {
            value++;
        }
        while (acPasswordLetters[value >> 4] != text[1]) {
            value += 0x10;
        }
        pBits[n] = abPasswordKey[n & 3] ^ (byte)value;
        text += 2;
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
    /* Bad password: new game; level 3, bonus level 0x3E and the maps are open */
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
