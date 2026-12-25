/* The texts of the menus. They are in the resources of the original program, GEX.exe */
#include "gex.h"

#define RESOURCE_STRINGS 6 /* RT_STRING */
#define STRINGS_PER_BLOCK 16
#define SUBFOLDER 0x80000000u

static byte *pExe;
static uint nExeSize;
static char acTexts[8192];
static uint nTextsUsed;

static uint EXE_GetU16(uint pos)
{
    return nExeSize >= 2 && pos <= nExeSize - 2 ? UTL_ReadU16(pExe + pos) : 0;
}

static uint EXE_GetU32(uint pos)
{
    return nExeSize >= 4 && pos <= nExeSize - 4 ? UTL_ReadU32(pExe + pos) : 0;
}

/* Address in the running program -> place in the file */
static uint EXE_FindAddress(uint address)
{
    uint header;
    uint section;
    uint start;
    uint n;
    uint i;

    header = EXE_GetU32(0x3c);
    n = EXE_GetU16(header + 6);
    section = header + 24 + EXE_GetU16(header + 20);
    for (i = 0; i < n; i++, section += 40) {
        start = EXE_GetU32(section + 12);
        if (address >= start && address - start < EXE_GetU32(section + 16)) {
            return address - start + EXE_GetU32(section + 20);
        }
    }
    return 0;
}

/* Entry with this number in a folder of the resources, or its first one (number 0). 0 = there is none */
static uint EXE_FindEntry(uint folder, uint number)
{
    uint n;
    uint i;
    uint entry;

    n = EXE_GetU16(folder + 12) + EXE_GetU16(folder + 14);
    for (i = 0; i < n; i++) {
        entry = folder + 16 + i * 8;
        if (number == 0 || EXE_GetU32(entry) == number) {
            return EXE_GetU32(entry + 4);
        }
    }
    return 0;
}

/* Copies a text of the string table. Blocks of 16 texts: length, letters with 16 bits each */
static char *EXE_GetText(uint number)
{
    uint resources;
    uint entry;
    uint pos;
    uint i;
    char *text;

    /* The third table of the program: its resources, in folders for kind, number and language */
    resources = EXE_FindAddress(EXE_GetU32(EXE_GetU32(0x3c) + 24 + 96 + 2 * 8));
    entry = EXE_FindEntry(resources, RESOURCE_STRINGS);
    if (resources != 0 && (entry & SUBFOLDER) != 0) {
        entry = EXE_FindEntry(resources + (entry & ~SUBFOLDER), number / STRINGS_PER_BLOCK + 1);
    }
    if ((entry & SUBFOLDER) != 0) {
        entry = EXE_FindEntry(resources + (entry & ~SUBFOLDER), 0);
    }
    pos = entry != 0 && (entry & SUBFOLDER) == 0 ? EXE_FindAddress(EXE_GetU32(resources + entry)) : 0;
    if (pos == 0) {
        ERR_Fatal("GEX.exe does not have the texts of the game");
    }
    for (i = 0; i < number % STRINGS_PER_BLOCK; i++) {
        pos += 2 + EXE_GetU16(pos) * 2;
    }
    text = &acTexts[nTextsUsed];
    for (i = 0; i < EXE_GetU16(pos) && nTextsUsed < sizeof(acTexts) - 1; i++) {
        acTexts[nTextsUsed] = (char)EXE_GetU16(pos + 2 + i * 2);
        nTextsUsed++;
    }
    /* The rest of acTexts is 0 */
    if (nTextsUsed < sizeof(acTexts) - 1) {
        nTextsUsed++;
    }
    return text;
}

/* 0x404E40
   Loads the menu and message texts from the string table of the exe */
void WIN_LoadGameStrings(void)
{
    pExe = SYS_LoadFile("GEX.exe", &nExeSize);
    if (pExe == NULL) {
        ERR_Fatal("GEX.exe is missing in the folder of the game: the texts of the menus are in it");
    }
    pszUpDown = EXE_GetText(IDS_UP_DOWN);
    pszEnterPassword = EXE_GetText(IDS_ENTER_PASSWORD);
    pszEnter = EXE_GetText(IDS_ENTER);
    pszUsePassword = EXE_GetText(IDS_USE_PASSWORD);
    pszEsc = EXE_GetText(IDS_ESC);
    pszCancel = EXE_GetText(IDS_CANCEL);
    pszWRONG = EXE_GetText(IDS_WRONG);
    pszStart = EXE_GetText(IDS_START);
    pszPassword = EXE_GetText(IDS_PASSWORD);
    pszExit = EXE_GetText(IDS_EXIT);
    pszDemo = EXE_GetText(IDS_DEMO);
    pszPressJump = EXE_GetText(IDS_PRESS_JUMP);
    pszGuideTurnOnTV = EXE_GetText(IDS_GUIDE_TURN_ON_TV);
    pszGuideControls = EXE_GetText(IDS_GUIDE_CONTROLS);
    pszGuideEnterLevel = EXE_GetText(IDS_GUIDE_ENTER_LEVEL);
    pszPressAnyKey = EXE_GetText(IDS_PRESS_ANY_KEY);
    pszExitConfirmation = EXE_GetText(IDS_EXIT_CONFIRMATION);
    pszRestartConfirmation = EXE_GetText(IDS_RESTART_CONFIRMATION);
    free(pExe);
    pExe = NULL;
}
