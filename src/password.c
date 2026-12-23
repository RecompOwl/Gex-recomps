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
    mapIndex = 0;
    do {
        /* 3 bits: map level */
        if ((uint)abPasswordMapLevels[mapIndex] == iCurrentLevel) {
            mapBits = 3;
            PASS_PutBits(abPasswordBits,mapIndex,0,3);
            break;
        }
        mapIndex++;
    } while (mapIndex < 7);
    levelIndex = 0;
    do {
        /* 5 bits: highest open main level */
        if (((abLevelProgress[abPasswordLevels[levelIndex]] & LVP_OPEN) != 0) || (abBarRemote[abPasswordLevels[levelIndex]] != 0)) {
            highestLevel = levelIndex;
        }
        levelIndex++;
    } while (levelIndex < 0x13);
    PASS_PutBits(abPasswordBits,highestLevel,mapBits,5);
    nPlanetX = 0;
    do {
        /* 4 bits: finished Planet X levels */
        if ((abLevelProgress[abPasswordPlanetX[nPlanetX]] & LVP_FINISHED) == 0) break;
        nPlanetX++;
    } while (nPlanetX < 8);
    bossIndex = 0;
    PASS_PutBits(abPasswordBits,nPlanetX,mapBits + 5,4);
    nextBitPos = mapBits + 9;
    do {
        bitPos = nextBitPos;
        /* 4 x 1 bit: map levels opened */
        if (((abLevelProgress[abPasswordBossLevels[bossIndex]] & LVP_FINISHED) != 0) || (bMapOpen = 0, abBarRemote[abPasswordMapLevels[bossIndex + 1]] != 0)) {
            bMapOpen = 1;
        }
        bossIndex++;
        PASS_PutBits(abPasswordBits,bMapOpen,bitPos,1);
        nextBitPos = bitPos + 1;
    } while (bossIndex < 4);
    PASS_PutBits(abPasswordBits,uRemotePieces,bitPos + 1,5);
    /* 2 bits: level 8 (cartoon2) */
    if ((abLevelProgress[8] & LVP_FINISHED) == 0) {
        if ((abBarRemote[8] != 0) || (level8State = 0, (abLevelProgress[8] & LVP_OPEN) != 0)) {
            level8State = 2;
        }
    }
    else {
        level8State = 1;
    }
    PASS_PutBits(abPasswordBits,level8State,bitPos + 6,2);
    PASS_Encode(password + 2,abPasswordBits,bitPos + 8);
    PASS_SetChecksum(password);
    DEBUG_Printf("Got password %s\n",password);
}

/* 0x429390
   Unpacks a password into the progress tables; 0 if invalid */
int M1_ApplyPassword(char *password)
{
    int bValid;
    int mapIndex;
    uint highestLevel;
    int levelIndex;
    uint nPlanetX;
    int bMapOpen;
    uint level8State;
    uint nLevels;
    int bitPos;
    int planetXIndex;
    uint bossIndex;
    int nextBitPos;
    byte mapLevel;
    byte *pLevel;

    /* Checksum wrong: reject */
    bValid = PASS_Check(password);
    if (bValid == 0) {
        return 0;
    }
    PASS_Decode(abPasswordBits,password + 2);
    DEBUG_Printf("sizeof main_map = %d\n",7);
    mapIndex = PASS_GetBits(abPasswordBits,0,3);
    iCurrentLevel = (E_LEVEL)abPasswordMapLevels[mapIndex];
    DEBUG_Printf("Found level number %d\n",iCurrentLevel);
    highestLevel = PASS_GetBits(abPasswordBits,3,5);
    nLevels = highestLevel & 0xff;
    DEBUG_Printf("Got level number %d\n",nLevels);
    /* All levels before it are finished */
    levelIndex = 0;
    if ((byte)highestLevel != 0) {
        do {
            pLevel = abPasswordLevels + levelIndex;
            levelIndex++;
            abLevelProgress[*pLevel] = abLevelProgress[*pLevel] | (LVP_FINISHED|LVP_OPEN);
        } while (levelIndex < (int)nLevels);
    }
    if ((byte)highestLevel < 0x13) {
        abLevelProgress[abPasswordLevels[nLevels]] = abLevelProgress[abPasswordLevels[nLevels]] | LVP_OPEN;
    }
    planetXIndex = 0;
    nPlanetX = PASS_GetBits(abPasswordBits,8,4);
    if ((char)nPlanetX != '\0') {
        do {
            pLevel = abPasswordPlanetX + planetXIndex;
            planetXIndex++;
            abLevelProgress[*pLevel] = abLevelProgress[*pLevel] | (LVP_FINISHED|LVP_OPEN);
        } while (planetXIndex < (int)(nPlanetX & 0xff));
        nPlanetX &= 0xff;
    }
    if ((byte)nPlanetX < 8) {
        abLevelProgress[abPasswordPlanetX[nPlanetX & 0xff]] = abLevelProgress[abPasswordPlanetX[nPlanetX & 0xff]] | LVP_OPEN;
    }
    bossIndex = 0;
    nextBitPos = 0xc;
    do {
        bitPos = nextBitPos;
        bMapOpen = PASS_GetBits(abPasswordBits,bitPos,1);
        if (bMapOpen == 0) {
            abLevelProgress[abPasswordBossLevels[bossIndex]] = abLevelProgress[abPasswordBossLevels[bossIndex]] & ~LVP_FINISHED;
        }
        else {
            mapLevel = abPasswordMapLevels[bossIndex + 1];
            abLevelProgress[mapLevel] |= LVP_OPEN;
            if (mapLevel != 0x34) {
                abBarRemote[mapLevel] = 2;
            }
        }
        bossIndex++;
        nextBitPos = bitPos + 1;
    } while (bossIndex < 4);
    uRemotePieces = PASS_GetBits(abPasswordBits,bitPos + 1,5);
    level8State = PASS_GetBits(abPasswordBits,bitPos + 6,2);
    if ((level8State & 0xff) == 1) {
        abLevelProgress[8] = LVP_FINISHED|LVP_OPEN;
    }
    else if ((level8State & 0xff) == 2) {
        abLevelProgress[8] = LVP_OPEN;
    }
    else {
        abLevelProgress[8] = 0;
    }
    if (abLevelProgress[8] == 0) {
        abLevelProgress[9] &= ~LVP_FINISHED;
    }
    abLevelProgress[0x31] = LVP_OPEN;
    if (iCurrentLevel == LV_MAP_DOME) {
        iPrevLevel = LV_MAP_KUNGFU;
        return 1;
    }
    iPrevLevel = LV_MAP_DOME;
    return 1;
}

/* 0x4295C0
   1 = valid: 8 letters of the 16 allowed ones, and the first 2 fit the sum of the other 6 */
int PASS_Check(char *password)
{
    int i;
    uint n;
    uint pos;
    uint next;
    uint sum;
    char *p;
    char c;

    i = 0;
    do {
        n = 0;
        do {
            if (acPasswordLetters[n] == password[i]) break;
            n++;
        } while (n < 0x10);
        /* Not one of the 16 password letters */
        if (n == 0x10) {
            return 0;
        }
        i++;
    } while (i < 8);
    n = 0xffffffff;
    p = password;
    do {
        if (n == 0) break;
        n--;
        c = *p;
        p++;
    } while (c != '\0');
    /* Too short (inlined strlen) */
    if (~n - 1 < 8) {
        return 0;
    }
    sum = 0;
    n = 0xffffffff;
    p = password;
    do {
        if (n == 0) break;
        n--;
        c = *p;
        p++;
    } while (c != '\0');
    pos = 2;
    if (2 < ~n - 1) {
        do {
            next = pos + 1;
            n = 0xffffffff;
            sum += (byte)password[pos];
            p = password;
            do {
                if (n == 0) break;
                n--;
                c = *p;
                p++;
            } while (c != '\0');
            pos = next;
        } while (next < ~n - 1);
    }
    /* Letters 1 and 2 are the sum of the others */
    if ((acPasswordLetters[sum & 0xf] == *password) && (acPasswordLetters[(sum & 0xf0) >> 4] == password[1])) {
        return 1;
    }
    return 0;
}

/* 0x429690
   First 2 letters = low byte of the sum of the other letters */
void PASS_SetChecksum(char *password)
{
    byte *p;
    uint sum;
    byte c;

    sum = 0;
    p = (byte *)(password + 2);
    c = password[2];
    while (c != 0) {
        c = *p;
        p++;
        sum += c;
        c = *p;
    }
    *password = acPasswordLetters[sum & 0xf];
    password[1] = acPasswordLetters[(sum & 0xf0) >> 4];
}

/* 0x4296D0
   Writes a number into the bit buffer */
void PASS_PutBits(byte *pBits, int value, int bitPos, int nBits)
{
    int nHere;
    int shift;
    byte *pByte;

    pByte = pBits + ((int)(bitPos + (bitPos >> 0x1f & 7U)) >> 3);
    DEBUG_Printf("Put value %d %d %d %2x (addr = %x)\n",value,bitPos,nBits,(uint)*pByte,pByte);
    if (1 << ((byte)nBits & 0x1f) <= value) {
        DEBUG_Printf("Error: numbits %d too small for value %d\n",nBits,value);
    }
    for (; nBits != 0; nBits = nBits - nHere) {
        nHere = 8 - (bitPos & 7U);
        shift = nHere - nBits;
        if (shift < 0) {
            shift = 0;
        }
        else {
            nHere = nBits;
        }
        bitPos += nHere;
        *pByte = *pByte | (('\x01' << ((byte)nHere & 0x1f)) - 1U & (byte)value) << ((byte)shift & 0x1f);
        value = value >> ((byte)nHere & 0x1f);
        pByte++;
    }
    DEBUG_Printf("stream value now = %2x\n",(uint)pByte[-1]);
}

/* 0x4297B0
   Reads a number from the bit buffer */
int PASS_GetBits(byte *pBits, int bitPos, int nBits)
{
    int nHere;
    int shift;
    int value;
    int nDone;
    byte *pByte;

    value = 0;
    nDone = 0;
    pByte = pBits + ((int)(bitPos + (bitPos >> 0x1f & 7U)) >> 3);
    for (; nBits != 0; nBits = nBits - nHere) {
        nHere = 8 - (bitPos & 7U);
        shift = nHere - nBits;
        if (shift < 0) {
            shift = 0;
        }
        else {
            nHere = nBits;
        }
        bitPos += nHere;
        value = value + (((uint)(*pByte >> ((byte)shift & 0x1f)) & (1 << ((byte)nHere & 0x1f)) - 1U) << ((byte)nDone & 0x1f));
        nDone += nHere;
        pByte++;
    }
    DEBUG_Printf("Found value %d\n",value);
    return value;
}

/* 0x429850
   Bit buffer to text: XOR with abPasswordKey, 2 letters per byte, low half first */
void PASS_Encode(char *text, byte *pBits, int nBits)
{
    char *end;
    uint nKey;
    uint nBytes;
    uint n;
    byte bits;
    byte key;

    n = 0;
    if (nBits < 1) {
        *text = '\0';
        return;
    }
    nBytes = nBits + 7U >> 3;
    do {
        nKey = n & 3;
        end = text + 2;
        n++;
        key = abPasswordKey[nKey];
        bits = *pBits;
        nBytes--;
        *text = acPasswordLetters[(key ^ bits) & 0xf];
        text[1] = acPasswordLetters[(byte)((key ^ bits) >> 4)];
        text = end;
        pBits++;
    } while (nBytes != 0);
    *end = '\0';
}

/* 0x4298C0
   Text to bit buffer; returns the number of bits */
int PASS_Decode(byte *pBits, char *text)
{
    uint nKey;
    uint value;
    uint n;
    char c;
    int next;

    n = 0;
    if (*text != '\0') {
        do {
            value = 0;
            c = acPasswordLetters[0];
            while (c != *text) {
                next = value + 1;
                value++;
                c = acPasswordLetters[next];
            }
            c = acPasswordLetters[value >> 4];
            while (c != text[1]) {
                value += 0x10;
                c = acPasswordLetters[value >> 4];
            }
            text += 2;
            nKey = n & 3;
            n++;
            *pBits = abPasswordKey[nKey] ^ (byte)value;
            pBits++;
        } while (*text != '\0');
    }
    return n * 8;
}

/* 0x429940
   Clears the progress, applies the typed password and goes to the map */
void M1_StartFromPassword(void)
{
    int value;
    byte *local_EDI_61;
    E_LVPROGRESS *pClear;

    SND_VoicePlay(1);
    eExitTransition = ET_FADE;
    MNU_RestorePadMap();
    iGameMode = GM_LOAD_SCENE;
    local_EDI_61 = abLevelRemotes;
    for (value = 0x24; value != 0; value--) {
        local_EDI_61[0] = 0;
        local_EDI_61[1] = 0;
        local_EDI_61[2] = 0;
        local_EDI_61[3] = 0;
        local_EDI_61 += 4;
    }
    local_EDI_61 = abBarRemote;
    for (value = 0x24; value != 0; value--) {
        local_EDI_61[0] = 0;
        local_EDI_61[1] = 0;
        local_EDI_61[2] = 0;
        local_EDI_61[3] = 0;
        local_EDI_61 += 4;
    }
    pClear = abLevelProgress;
    for (value = 0x24; value != 0; value--) {
        pClear[0] = 0;
        pClear[1] = 0;
        pClear[2] = 0;
        pClear[3] = 0;
        pClear += 4;
    }
    PlayerClearHeldRemotes();
    /* Bad password: new game; level 3, bonus level 0x3E and the maps are open */
    value = M1_ApplyPassword(szPasswordEntry);
    if (value == 0) {
        abLevelProgress[0x31] = LVP_OPEN;
        abLevelProgress[3] = LVP_OPEN;
        abLevelProgress[0x3e] = LVP_OPEN;
        bShowGuideBoxes = 1;
        iCurrentLevel = LV_MAP_DOME;
        iPrevLevel = LV_MAP_GRAVE;
        uRemotePieces = 0;
        abLevelProgress[0x37] = LVP_OPEN;
        return;
    }
    bShowGuideBoxes = 0;
    abLevelProgress[0x37] = LVP_OPEN;
    abPadPressed.right = '\0';
}
