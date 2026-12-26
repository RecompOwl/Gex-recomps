/* Without wxWidgets there is no options window. The settings can still be changed in the ini file */
#include "gex.h"

#ifndef GEX_WX

void UI_AttachMenu(void *pSdlWindow)
{
}

void UI_ShowMenu(bool bShow)
{
}

int UI_TakeCommand(void)
{
    return CMD_NONE;
}

void UI_ShowOptions(void *pSdlWindow, int page)
{
}

void UI_ShowAbout(void *pSdlWindow)
{
}

bool UI_ChooseGame(char *path, size_t size)
{
    return false;
}

void UI_Close(void)
{
}

#endif
