#include "gex.h"

/* 0x402FA0
   Number of vertical blanks (timer ticks) since the start */
uint WIN_GetVblankCount(void)
{
    return uVblankCount;
}

/* 0x402FB0
   Starts "write gex.wri" */
int WIN_OpenReadme(void)
{
    BOOL bStarted;
    BOOL bClosed;
    int answer;
    PROCESS_INFORMATION ProcessInformation;
    STARTUPINFOA StartupInfo;

    memset(&StartupInfo, 0, sizeof(StartupInfo));
    StartupInfo.cb = 68;
    bStarted = CreateProcessA(NULL, "write gex.wri", NULL, NULL, 0, 0, NULL, NULL, &StartupInfo, &ProcessInformation);
    if (bStarted == 0) {
        answer = MessageBoxA(NULL, szReadmeError, szWindowTitle, 48);
        return answer;
    }
    CloseHandle(ProcessInformation.hThread);
    bClosed = CloseHandle(ProcessInformation.hProcess);
    return bClosed;
}

/* 0x403030
   Menu "Gex on the web": looks up the program for .htm files in the registry and starts it with the address.
   bOnlyCheck = 1: only tells if there is one */
int WIN_OpenGexWebPage(int bOnlyCheck)
{
    LSTATUS status;
    char *pRest;
    BOOL bOk;
    uint len;
    int i;
    char *src;
    BYTE *pSrc;
    BYTE *pDst;
    HKEY phkResult;
    DWORD cbData;
    DWORD Type;
    PROCESS_INFORMATION ProcessInformation;
    STARTUPINFOA StartupInfo;
    BYTE Data[256];
    BYTE CommandLine[256];
    BYTE b;
    char c;

    /* Which program opens .htm files (HKEY_CLASSES_ROOT) */
    cbData = 0x100;
    phkResult = (HKEY)0;
    status = RegOpenKeyA((HKEY)0x80000000, szHtmExtension, &phkResult);
    if (status == 0) {
        status = RegQueryValueExA(phkResult, szEmpty, NULL, &Type, Data, &cbData);
        if (status == 0) {
            RegCloseKey(phkResult);
            len = 0xffffffff;
            phkResult = (HKEY)0;
            pRest = "\\shell\\open\\command";
            do {
                src = pRest;
                if (len == 0) {
                    break;
                }
                len--;
                src = pRest + 1;
                c = *pRest;
                pRest = src;
            } while (c != '\0');
            len = ~len;
            i = -1;
            pSrc = Data;
            do {
                pDst = pSrc;
                if (i == 0) {
                    break;
                }
                i--;
                pDst = pSrc + 1;
                b = *pSrc;
                pSrc = pDst;
            } while (b != '\0');
            pSrc = (BYTE *)(src - len);
            pDst--;
            /* Type name + "shell open command" key (inlined strcat) */
            memcpy(pDst, pSrc, len);
            cbData = 0x100;
            status = RegOpenKeyA((HKEY)0x80000000, (LPCSTR)Data, &phkResult);
            if (status == 0) {
                status = RegQueryValueExA(phkResult, szEmpty, NULL, &Type, Data, &cbData);
                if (status == 0) {
                    RegCloseKey(phkResult);
                    /* Put the web address where %1 is, or at the end */
                    phkResult = (HKEY)0;
                    pRest = strstr((char *)Data, szPercentOne);
                    if (pRest == NULL) {
                        len = 0xffffffff;
                        pSrc = Data;
                        do {
                            pDst = pSrc;
                            if (len == 0) {
                                break;
                            }
                            len--;
                            pDst = pSrc + 1;
                            b = *pSrc;
                            pSrc = pDst;
                        } while (b != '\0');
                        len = ~len;
                        pSrc = pDst - len;
                        pDst = CommandLine;
                        memcpy(pDst, pSrc, len);
                        pRest = "http://www.microsoft.com/games/gex/";
                    }
                    else {
                        strncpy((char *)CommandLine, (char *)Data, (int)pRest - (int)Data);
                        memcpy(CommandLine + ((int)pRest - (int)Data), "http://www.microsoft.com/games/gex/", 36);
                        pRest += 2;
                    }
                    len = 0xffffffff;
                    do {
                        src = pRest;
                        if (len == 0) {
                            break;
                        }
                        len--;
                        src = pRest + 1;
                        c = *pRest;
                        pRest = src;
                    } while (c != '\0');
                    len = ~len;
                    i = -1;
                    pSrc = CommandLine;
                    do {
                        pDst = pSrc;
                        if (i == 0) {
                            break;
                        }
                        i--;
                        pDst = pSrc + 1;
                        b = *pSrc;
                        pSrc = pDst;
                    } while (b != '\0');
                    pSrc = (BYTE *)(src - len);
                    pDst--;
                    memcpy(pDst, pSrc, len);
                    /* Only the question if it would work */
                    if (bOnlyCheck != 0) {
                        return 1;
                    }
                    memset(&StartupInfo, 0, sizeof(StartupInfo));
                    StartupInfo.cb = 68;
                    /* Start the browser */
                    bOk = CreateProcessA(NULL, (LPSTR)CommandLine, NULL, NULL, 0, 0, NULL, NULL, &StartupInfo,
                                         &ProcessInformation);
                    if (bOk != 0) {
                        CloseHandle(ProcessInformation.hThread);
                        CloseHandle(ProcessInformation.hProcess);
                        return 1;
                    }
                }
            }
        }
    }
    if (phkResult != (HKEY)0) {
        RegCloseKey(phkResult);
    }
    if (bOnlyCheck == 0) {
        MessageBoxA(hMainWindow, szErrNoBrowser, szWindowTitle, 48);
    }
    return 0;
}

/* 0x4032A0
   WM_COMMAND of the main window: runs a menu bar item. The deleted items "Show VRAM" and "Show Debug Info"
   still work */
int WIN_HandleMenuBarItems(HWND hWnd, int notifyCode, E_Menu commandId)
{
    INT_PTR dlgResult;
    bool bOn;

    switch (commandId) {
    case IDM_EXIT:
        PostMessageA(hWnd, 16, 0, 0);
        return 0;
    case IDM_SHOW_VRAM:
        if (bIsVramWndOpen == 0) {
            /* "Show VRAM" (deleted menu item, still works) */
            DEBUG_CreateVRAMWindow();
            return 0;
        }
        DEBUG_DestroyVRAMWindow();
        return 0;
    case IDM_SHOW_DEBUG_INFO:
        /* "Show Debug Info" (deleted menu item): messages go to OutputDebugString */
        bOn = bDebuggerEnabled == 0;
        bDebuggerEnabled = (int)bOn;
        if (bOn) {
            CheckMenuItem(hMainMenu, 0x9c45, 8);
            return 0;
        }
        CheckMenuItem(hMainMenu, 0x9c45, 0);
        return 0;
    case IDM_NEW_GAME:
        if (bPlayingLoadScene == 0 && iPlayingLevel != LV_TITLE && bPlayerAutoWalk == 0) {
            if (bPlayingDemo != 0) {
                bNewGameRequested = 1;
                WIN_ResumeGame();
                return 0;
            }
            if (hAviWindow != NULL) {
                bNewGameRequested = 1;
                WIN_ResumeGame();
                WIN_StopAvi();
                return 0;
            }
            WIN_PauseGame();
            if (WIN_NewGameConfirm() != 0) {
                bNewGameRequested = 1;
                WIN_ResumeGame();
                return 0;
            }
        }
        break;
    case IDM_SHOW_FRAMERATE:
        nFramesPresented = 0;
        uLaunchTime = timeGetTime();
        /* "Show Framerate" (deleted menu item) */
        bOn = bShowFps == 0;
        bShowFps = (int)bOn;
        if (bOn) {
            CheckMenuItem(hMainMenu, 0x9c47, 8);
            return 0;
        }
        CheckMenuItem(hMainMenu, 0x9c47, 0);
        return 0;
    case IDM_SHOW_FUNCTIONS:
        /* "Show Functions" (deleted menu item): does nothing */
        iShowFunctions = 2;
        return 0;
    case IDM_SETTINGS_PAGE0:
        WIN_ShowSettingsDialog(0);
        return 0;
    case IDM_HELP_CONTENTS:
        WinHelpA(hMainWindow, szHelpFilePath, 3, 100);
        return 0;
    case IDM_HELP_SEARCH:
        WinHelpA(hMainWindow, szHelpFilePath, 261, (ULONG_PTR) "");
        return 0;
    case IDM_HELP_ON_HELP:
        WinHelpA(hMainWindow, NULL, 4, 0);
        return 0;
    case IDM_SETTINGS_PAGE1:
        WIN_ShowSettingsDialog(1);
        return 0;
    case IDM_SETTINGS_PAGE2:
        WIN_ShowSettingsDialog(2);
        return 0;
    case IDM_SETTINGS_PAGE3:
        WIN_ShowSettingsDialog(3);
        return 0;
    case IDM_PAUSE:
        if (bGameActive == 0) {
            WIN_ResumeGame();
            return 0;
        }
        WIN_PauseGame();
        return 0;
    case IDM_GEX_ON_WEB:
        WIN_OpenGexWebPage(0);
        return 0;
    case IDM_README:
        WIN_OpenReadme();
        return 0;
    case IDM_ABOUT:
        dlgResult = DialogBoxParamA(hAppInstance, (LPCSTR)109, hMainWindow, (DLGPROC)WIN_AboutDlgProc, 0);
        if (dlgResult != 0) {
            DialogBoxParamA(hAppInstance, (LPCSTR)126, hMainWindow, (DLGPROC)WIN_CreditsDlgProc, 0);
        }
    }
    return 0;
}

/* 0x403590
   About box: version, product id; button 3 opens the credits */
int __stdcall WIN_AboutDlgProc(HWND hDlg, UINT msg, short command, LPARAM lParam)
{
    HWND hLogo;
    CHAR format[128];
    CHAR productId[128];
    int index;
    void *newProc;

    if (msg == WM_DESTROY) {
        if (hDlgLogoBitmap != NULL) {
            DeleteObject(hDlgLogoBitmap);
            hDlgLogoBitmap = NULL;
        }
        if (hDlgLogoPalette != NULL) {
            DeleteObject(hDlgLogoPalette);
            hDlgLogoPalette = NULL;
        }
    }
    else {
        if (msg == WM_INITDIALOG) {
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, (char *)123, &hDlgLogoPalette);
            newProc = WIN_AboutLogoWndProc;
            index = -4;
            hLogo = GetDlgItem(hDlg, 1047);
            pfnOldDlgLogoProc = (WNDPROC)SetWindowLongA(hLogo, index, (LONG)newProc);
            SetDlgItemTextA(hDlg, 1040, "Version: 1.00");
            GetDlgItemTextA(hDlg, 1041, format, 128);
            wsprintfA(productId, format, szProductID);
            SetDlgItemTextA(hDlg, 1041, productId);
            return 1;
        }
        if (msg == WM_COMMAND) {
            if (command == 1 || command == 2) {
                EndDialog(hDlg, 0);
            }
            if (command == 3) {
                EndDialog(hDlg, 1);
            }
            return 1;
        }
    }
    return 0;
}

/* 0x4036F0
   Credits box: only a picture, stretched to the window */
int __stdcall WIN_CreditsDlgProc(HWND hWnd, UINT msg, HWND wParam, LPARAM lParam)
{
    HDC hdc;
    int oldMapMode;
    HPALETTE oldPalette;
    HDC dcImage;
    HGDIOBJ oldBitmap;
    RECT Rect;
    BITMAP bitmap;
    PAINTSTRUCT Paint;

    if (msg < WM_SETFOCUS) {
        if (msg == WM_ACTIVATE) {
            InvalidateRect(hWnd, NULL, 0);
            return 0;
        }
        if (msg == WM_DESTROY) {
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
        }
    }
    else if (msg < 21) {
        if (msg == WM_ERASEBKGND) {
            InvalidateRect(hWnd, NULL, 0);
            return 1;
        }
        if (msg == WM_PAINT) {
            GetObjectA(hDlgLogoBitmap, 24, &bitmap);
            GetClientRect(hWnd, &Rect);
            hdc = BeginPaint(hWnd, &Paint);
            oldMapMode = SetMapMode(hdc, 1);
            oldPalette = SelectPalette(hdc, hDlgLogoPalette, 0);
            RealizePalette(hdc);
            dcImage = CreateCompatibleDC(hdc);
            oldBitmap = SelectObject(dcImage, hDlgLogoBitmap);
            /* Stretched to the size of the window */
            StretchBlt(hdc, 0, 0, Rect.right, Rect.bottom, dcImage, 0, 0, bitmap.bmWidth, bitmap.bmHeight, 0xcc0020);
            SelectObject(dcImage, oldBitmap);
            SelectObject(hdc, oldPalette);
            DeleteDC(dcImage);
            SetMapMode(hdc, oldMapMode);
            EndPaint(hWnd, &Paint);
            return 0;
        }
    }
    else if (msg < WM_PALETTEISCHANGING) {
        if (msg == WM_QUERYNEWPALETTE) {
            InvalidateRect(hWnd, NULL, 0);
            return 1;
        }
        if (msg == WM_INITDIALOG) {
            /* The credits are one picture */
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, (char *)125, &hDlgLogoPalette);
            return 1;
        }
        if (msg == WM_COMMAND) {
            if ((short)wParam == 1 || (short)wParam == 2) {
                EndDialog(hWnd, 0);
            }
            return 1;
        }
    }
    else if (msg == WM_PALETTECHANGED) {
        if (wParam == hWnd) {
            return 0;
        }
        InvalidateRect(hWnd, NULL, 0);
        return 1;
    }
    return 0;
}

/* 0x403960
   F1 help, F2 new game, F3 or Pause: pause, F4 fullscreen, F5 window 320 x 224, F6 window 640 x 448, Esc quit.
   Esc, Enter and Space end a video */
int __stdcall WIN_MainWindowProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    HWND hActive;
    UINT uEnable;
    int bPageFound;
    LRESULT result2;
    char key;
    PAINTSTRUCT Paint;

    if (msg < WM_ACTIVATE) {
        if (msg == WM_SIZE) {
            iWindowClientW = lParam & 0xffff;
            iWindowClientH = (uint)lParam >> 16;
            WIN_PlaceAviWindow();
        }
        else if (msg == WM_DESTROY) {
            WinHelpA(hMainWindow, szHelpFilePath, 2, 0);
            WIN_KillGameThreads();
            WIN_SaveSettingsToRegistry();
            PostQuitMessage(0);
            hMainWindow = NULL;
            return 0;
        }
    }
    else if (msg < WM_CLOSE) {
        if (msg == WM_PAINT) {
            BeginPaint(hWnd, &Paint);
            if (hMainWindowDC != NULL && hMemoryDC != NULL && bChangingScreenMode == 0 && hAviWindow == NULL &&
                bGameActive == 0) {
                GFX_BlitToWindow();
            }
            EndPaint(hWnd, &Paint);
            if (bGameActive == 0 && bChangingScreenMode == 0 && hAviWindow != NULL) {
                InvalidateRect(hAviWindow, NULL, 0);
            }
            return 1;
        }
        if (msg != WM_SETFOCUS) {
            if (msg == WM_KILLFOCUS && hMainWindow != (HWND)wParam) {
                bInputActive = 0;
            }
            result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
            return result2;
        }
        if (hMainWindow == hWnd) {
            bInputActive = 1;
        }
    }
    else if (msg < 21) {
        if (msg == WM_ERASEBKGND) {
            if (hGameThread != NULL) {
                hActive = GetActiveWindow();
                if (hActive == hWnd) {
                    return 1;
                }
            }
        }
        else if (msg == WM_CLOSE) {
            if (WIN_ExitGameConfirm() == 0) {
                return 0;
            }
            bStartFullScreen = iScreenMode != 0;
            GFX_SetScreenMode(0);
            DestroyWindow(hWnd);
        }
    }
    else if (msg <= 32) {
        if (msg != WM_SETCURSOR) {
            if (msg == WM_ACTIVATEAPP) {
                if (wParam == 0) {
                    WIN_PauseGame();
                }
                if (wParam != bAppActive) {
                    SND_SetAppActive(wParam);
                }
                bAppActive = wParam;
            }
            result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
            return result2;
        }
        if (iScreenMode == 2) {
            SetCursor((HCURSOR)0);
            return 1;
        }
    }
    else {
        key = (char)wParam;
        if (msg < WM_KEYUP) {
            if (msg == WM_KEYDOWN) {
                /* F1: help */
                if (wParam == 112) {
                    WIN_PauseGame();
                    WinHelpA(hMainWindow, szHelpFilePath, 3, 100);
                    return 0;
                }
                /* F2: new game */
                if (wParam == 113) {
                    if (bPlayingLoadScene == 0 && iPlayingLevel != LV_TITLE && bPlayerAutoWalk == 0) {
                        if (bPlayingDemo != 0) {
                            bNewGameRequested = 1;
                            WIN_ResumeGame();
                            return 0;
                        }
                        if (hAviWindow != NULL) {
                            bNewGameRequested = 1;
                            WIN_ResumeGame();
                            WIN_StopAvi();
                            return 0;
                        }
                        WIN_PauseGame();
                        if (WIN_NewGameConfirm() != 0) {
                            bNewGameRequested = 1;
                            WIN_ResumeGame();
                        }
                    }
                    return 0;
                }
                /* Pause or F3 */
                if (key == VK_PAUSE || key == VK_F3) {
                    if (bGameActive == 0) {
                        WIN_ResumeGame();
                        return 0;
                    }
                    WIN_PauseGame();
                    return 0;
                }
                /* F4: fullscreen on / off */
                if (wParam == 115) {
                    if (iScreenMode == 2) {
                        GFX_SetScreenMode(0);
                        return 0;
                    }
                    if (iScreenMode == 1) {
                        if (bGameActive == 0) {
                            GFX_SetScreenMode(0);
                            return 0;
                        }
                        GFX_SetScreenMode(2);
                        return 0;
                    }
                    if (iScreenMode != 0) {
                        return 0;
                    }
                    if (bGameActive == 0) {
                        GFX_SetScreenMode(1);
                        return 0;
                    }
                    GFX_SetScreenMode(2);
                    return 0;
                }
                if (wParam == 116) {
                    /* F5: small window */
                    GFX_ChangeResolution(320, 224);
                    return 0;
                }
                if (wParam == 117) {
                    /* F6: large window */
                    GFX_ChangeResolution(640, 448);
                    return 0;
                }
                /* Esc: end the video, else quit */
                if (wParam == 27) {
                    if (bPassScreenDrawn == 0 || iPlayingLevel != LV_TITLE) {
                        if (hAviWindow != NULL && bGameActive != 0) {
                            WIN_StopAvi();
                            return 0;
                        }
                        PostMessageA(hWnd, 16, 0, 0);
                    }
                    else if (bGameActive == 0) {
                        WIN_ResumeGame();
                        return 0;
                    }
                    return 0;
                }
                /* Enter or Space: end the video */
                if (wParam == 13 && hAviWindow != NULL && bGameActive != 0) {
                    WIN_StopAvi();
                    return 0;
                }
                if (wParam == 32 && hAviWindow != NULL && bGameActive != 0) {
                    WIN_StopAvi();
                    return 0;
                }
                result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
                return result2;
            }
            if (msg == WM_WINDOWPOSCHANGING && iScreenMode == 0 && bChangingScreenMode == 0) {
                /* WINDOWPOS: +8 = x, +0x10 = width. Keeps the picture at a multiple of 4 pixels */
                *(uint *)(lParam + 8) = ((*(int *)(lParam + 8) + nWindowFrameWidth) & 0xfffffffcU) - nWindowFrameWidth;
                *(uint *)(lParam + 0x10) =
                    ((*(int *)(lParam + 0x10) + nWindowFrameWidth * -2 + 3U) & 0xfffffffc) + nWindowFrameWidth * 2;
                return 0;
            }
        }
        else {
            if (msg < WM_SYSCOMMAND) {
                if (msg == WM_COMMAND) {
                    return WIN_HandleMenuBarItems(hWnd, 273, (E_Menu)wParam);
                }
                switch (msg) {
                case WM_KEYUP:
                    /* Letters of the cheat codes */
                    M1_CheatKeyTyped(key);
                    break;
                case WM_CHAR:
                    cQueuedKey = key;
                    break;
                default:
                    result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
                    return result2;
                case WM_SYSKEYDOWN:
                case WM_SYSKEYUP:
                case WM_SYSCHAR:
                    /* F10 does not open the menu */
                    if (wParam == 121) {
                        return 0;
                    }
                }
                result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
                return result2;
            }
            if (msg < WM_EXITMENULOOP) {
                if (msg == WM_ENTERMENULOOP) {
                    WIN_PauseGame();
                    uEnable = 0;
                    bInputActive = 0;
                    if (bPlayingLoadScene != 0 || iPlayingLevel == LV_TITLE) {
                        /* (1 = grey) */
                        uEnable = 1;
                    }
                    /* New Game off during loading scenes and on the title */
                    EnableMenuItem(hMainMenu, 0x9c46, uEnable);
                    bPageFound = WIN_OpenGexWebPage(1);
                    EnableMenuItem(hMainMenu, 0x9c54, (uint)(bPageFound == 0));
                    CheckMenuItem(hMainMenu, 0x9c53, bGameActive == 0 ? 8 : 0);
                    return 0;
                }
                if (msg == WM_SYSCOMMAND) {
                    /* No screen saver, no monitor standby */
                    if (wParam == 0xf140) {
                        return 0;
                    }
                    if (wParam == 0xf170) {
                        return 0;
                    }
                }
                result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
                return result2;
            }
            if (msg < WM_PALETTEISCHANGING) {
                if (msg == WM_QUERYNEWPALETTE) {
                LAB_00404146:
                    if (hMainWindowDC == NULL || hPalette == NULL || iVideoMode == ColorMode_RGB555 ||
                        iVideoMode == ColorMode_RGB565) {
                        return 0;
                    }
                    if (hAviWindow == NULL) {
                        SelectPalette(hMainWindowDC, hPalette, 0);
                        RealizePalette(hMainWindowDC);
                        if (bGameActive == 0) {
                            InvalidateRect(hWnd, NULL, 1);
                            return 1;
                        }
                    }
                    else {
                        WIN_RealizeAviPalette();
                    }
                    return 1;
                }
                if (msg == WM_EXITMENULOOP) {
                    if (hMainWindow == hWnd) {
                        bInputActive = 1;
                    }
                    return 0;
                }
            }
            else {
                if (msg < 954) {
                    if (msg == MM_MCINOTIFY) {
                        if (wParam == 1 || wParam == 8) {
                            WIN_StopAvi();
                        }
                        return 0;
                    }
                    if (msg == WM_PALETTECHANGED) {
                        if (hMainWindow == (HWND)wParam) {
                            return 0;
                        }
                        goto LAB_00404146;
                    }
                    result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
                    return result2;
                }
                switch (msg) {
                case WM_GEX_HIDE_CURSOR:
                    if (bInputActive != 0 && bGameActive != 0) {
                        SetCursor((HCURSOR)0);
                    }
                    return 0;
                case WM_GEX_PLAY_AVI:
                    WIN_PlayAvi((char *)wParam, (int *)lParam);
                    return 1;
                case WM_GEX_FULLSCREEN:
                    GFX_SetScreenMode(2);
                    return 1;
                case WM_GEX_STOP_AVI:
                    WIN_StopAvi();
                    return 1;
                }
            }
        }
    }
    result2 = DefWindowProcA(hWnd, msg, wParam, lParam);
    return result2;
}

/* 0x404230
   Debug window with the emulated VRAM, 1024 x 512; can be dragged at any point */
int __stdcall DEBUG_VramWindowProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    POINT pt;
    LRESULT result;
    BOOL bInside;
    RECT Rect;
    POINT Point;
    PAINTSTRUCT Paint;

    if (msg < 21) {
        if (msg == WM_ERASEBKGND) {
            if (bGameActive != 0) {
                return 1;
            }
        }
        else {
            if (msg == WM_PAINT) {
                BeginPaint(hWnd, &Paint);
                EndPaint(hWnd, &Paint);
                return 0;
            }
            if (msg == WM_CLOSE) {
                DEBUG_DestroyVRAMWindow();
                return 0;
            }
        }
    }
    else if (msg < 71) {
        if (msg == WM_WINDOWPOSCHANGING) {
            /* WINDOWPOS.x: snaps the picture to a multiple of 8 pixels */
            *(uint *)(lParam + 8) = ((*(int *)(lParam + 8) + 4U) & 0xfffffff8) - nWindowFrameWidth;
            return 0;
        }
        if (msg == WM_GETMINMAXINFO) {
            Rect.left = 0;
            Rect.top = 0;
            Rect.right = 0x400;
            Rect.bottom = 0x200;
            AdjustWindowRect(&Rect, 0xcf0000, 0);
            /* MINMAXINFO: ptMaxSize (+8) and ptMaxTrackSize (+0x20) = the whole VRAM */
            *(LONG *)(lParam + 8) = Rect.right - Rect.left;
            *(LONG *)(lParam + 0xc) = Rect.bottom - Rect.top;
            *(LONG *)(lParam + 0x20) = Rect.right - Rect.left;
            *(LONG *)(lParam + 0x24) = Rect.bottom - Rect.top;
            return 1;
        }
    }
    else if (msg == WM_NCHITTEST) {
        GetClientRect(hVramWnd, &Rect);
        Point.x = lParam & 0xffff;
        Point.y = (uint)lParam >> 16;
        ScreenToClient(hVramWnd, &Point);
        pt.y = Point.y;
        pt.x = Point.x;
        bInside = PtInRect(&Rect, pt);
        if (bInside != 0) {
            /* 2 = HTCAPTION: the window can be dragged anywhere */
            return 2;
        }
    }
    else {
        if (msg == WM_QUERYNEWPALETTE) {
            return 0;
        }
        if (msg == WM_PALETTECHANGED) {
            return 0;
        }
    }
    result = DefWindowProcA(hWnd, msg, wParam, lParam);
    return result;
}

/* 0x404410
   Game thread: lets the window thread play a video */
void WIN_PostPlayAvi(char *file, int *pDone)
{
    bAviPlaying = 1;
    PostMessageA(hMainWindow, 1625, (WPARAM)file, (LPARAM)pDone);
}

/* 0x404440
   Game thread: lets the window thread stop the video */
void WIN_PostStopAvi(void)
{
    PostMessageA(hMainWindow, 1627, 0, 0);
}

/* 0x404460
   60 Hz: stops a video that runs 2 seconds longer than its length */
void WIN_TickAviTimeout(void)
{
    if (hAviWindow != NULL && nAviTimeLeftMs != 0 && bAviPaused == 0) {
        nAviTimeLeftMs -= 17;
        if (nAviTimeLeftMs <= 0) {
            nAviTimeLeftMs = 0;
            PostMessageA(hMainWindow, 1627, 0, 0);
        }
    }
}

/* 0x4044B0
   Plays an AVI with MCI (avivideo) in a child window sized by GFX_GetOutputRect; *pDone set when it ends or
   fails */
void WIN_PlayAvi(char *file, int *pDone)
{
    MCIERROR err;
    HWND hForeground;
    MCI_DGV_PLAY_PARMS playParms;
    MCI_DGV_OPEN_PARMS openParms;
    RECT rect;
    MCI_DGV_WINDOW_PARMS windowParms;
    int whereParms;
    MCI_DGV_STATUS_PARMS statusParms;
    MCI_DGV_SET_PARMS setParms;

    bAviPlaying = 1;
    bAviPaused = 0;
    GFX_SetScreenMode(iScreenMode);
    openParms.dwCallback = 0;
    openParms.wDeviceID = 0;
    openParms.lpstrElementName = file;
    openParms.lpstrAlias = NULL;
    /* MCI_OPEN as a child of the game window */
    openParms.hWndParent = hMainWindow;
    openParms.lpstrDeviceType = "avivideo";
    openParms.dwStyle = 0x40000000;
    err = mciSendCommandA(0, 2051, 0x32200, (DWORD_PTR)&openParms);
    if (err == 0) {
        uAviDeviceId = openParms.wDeviceID;
        /* MCI_STATUS: window handle of the video */
        statusParms.dwItem = 0x4001;
        err = mciSendCommandA(openParms.wDeviceID, 2068, 0x100, (DWORD_PTR)&statusParms);
        if (err == 0) {
            hAviWindow = (HWND)statusParms.dwReturn;
            /* MCI_SET: times in milliseconds */
            setParms.dwTimeFormat = 0;
            err = mciSendCommandA(uAviDeviceId, 2061, 0x400, (DWORD_PTR)&setParms);
            if (err == 0) {
                /* MCI_STATUS: length. Watchdog time = length + 2 s */
                statusParms.dwItem = 1;
                err = mciSendCommandA(uAviDeviceId, 2068, 0x100, (DWORD_PTR)&statusParms);
                if (err == 0) {
                    /* MCI_WHERE, the result is not used */
                    nAviTimeLeftMs = statusParms.dwReturn + 2000;
                    err = mciSendCommandA(uAviDeviceId, 2112, 0x10000, (DWORD_PTR)&whereParms);
                    if (err == 0) {
                        GFX_GetOutputRect(&rect);
                        MoveWindow(hAviWindow, rect.left, rect.top, rect.right, rect.bottom, 0);
                        /* MCI_WINDOW: show it */
                        windowParms.dwCallback = 0;
                        windowParms.hWnd = NULL;
                        windowParms.lpstrText = NULL;
                        windowParms.nCmdShow = 5;
                        err = mciSendCommandA(uAviDeviceId, 2113, 0x40000, (DWORD_PTR)&windowParms);
                        if (err == 0) {
                            /* MCI_PLAY, MM_MCINOTIFY at the end */
                            playParms.dwFrom = 0;
                            playParms.dwCallback = (uint)hMainWindow;
                            playParms.dwTo = 0;
                            err = mciSendCommandA(uAviDeviceId, 2054, 0x1000001, (DWORD_PTR)&playParms);
                            if (err == 0) {
                                pAviDone = pDone;
                                hForeground = GetForegroundWindow();
                                if (hForeground == hMainWindow) {
                                    return;
                                }
                                WIN_PauseGame();
                                return;
                            }
                        }
                    }
                }
            }
        }
    }
    /* On any error the video counts as finished */
    WIN_ShowAviError(err);
    hAviWindow = NULL;
    *pDone = 1;
}

/* 0x4046B0
   Error box with the MCI error text */
void WIN_ShowAviError(MCIERROR err)
{
    char directory[512];
    char message[512];

    GetCurrentDirectoryA(0x200, directory);
    mciGetErrorStringA(err, message, 0x200);
    ERR_SpawnErrorBox(0, "AVI ERROR: %s %s", message, directory);
}

/* 0x404710
   Closes the AVI device and window, restores palette and screen mode, sets *pAviDone */
void WIN_StopAvi(void)
{
    MCIERROR err;
    int closeParms;
    RECT rect;
    HWND hOldAvi;

    if (hAviWindow != NULL) {
        while (bChangingScreenMode != 0) {
            Sleep(0);
        }
        ShowWindow(hAviWindow, 0);
        GetClientRect(hMainWindow, &rect);
        /* Black window */
        BitBlt(hMainWindowDC, 0, 0, rect.right, rect.bottom, hMainWindowDC, 0, 0, 66);
        if (iScreenMode != 0) {
            (*pDirectDraw->lpVtbl->SetCooperativeLevel)(pDirectDraw, hMainWindow, 19);
        }
        /* MCI_CLOSE */
        err = mciSendCommandA(uAviDeviceId, 2052, 2, (DWORD_PTR)&closeParms);
        hOldAvi = hAviWindow;
        uAviDeviceId = 0;
        hAviWindow = NULL;
        if (iScreenMode != 0) {
            (*pDirectDraw->lpVtbl->SetCooperativeLevel)(pDirectDraw, hMainWindow, 8);
        }
        if (err != 0) {
            WIN_ShowAviError(err);
        }
        while (IsWindow(hOldAvi) != 0) {
            OutputDebugStringA("Waiting for VideoWindow to go away\n");
            Sleep(0);
        }
        bAviPaused = 0;
        if (hMainWindowDC != NULL && hPalette != NULL) {
            SelectPalette(hMainWindowDC, hPalette, 0);
            RealizePalette(hMainWindowDC);
        }
    }
    if (pAviDone != NULL) {
        /* Tells the waiting game thread */
        *pAviDone = 1;
        pAviDone = NULL;
    }
    bAviPlaying = 0;
    GFX_SetScreenMode(iScreenMode);
}

/* 0x404890
   MCI pause of the playing AVI */
void WIN_PauseAvi(void)
{
    MCIERROR err;
    int pauseParms;

    /* MCI_PAUSE */
    if (hAviWindow != NULL) {
        err = mciSendCommandA(uAviDeviceId, 2057, 2, (DWORD_PTR)&pauseParms);
        if (err != 0) {
            WIN_ShowAviError(err);
            WIN_StopAvi();
            return;
        }
        bAviPaused = 1;
    }
}

/* 0x4048E0
   Resumes a paused AVI and repositions its window */
void WIN_ResumeAvi(void)
{
    MCIERROR err;
    int triesLeft;
    RECT rect;
    MCI_DGV_STATUS_PARMS statusParms;
    MCI_DGV_RECT_PARMS putParms;
    int resumeParms;

    if (hAviWindow != NULL && bAviPaused != 0) {
        GFX_GetOutputRect(&rect);
        putParms.dwCallback = 0;
        putParms.rc.left = rect.left;
        putParms.rc.top = rect.top;
        /* MCI_PUT: position of the window */
        putParms.rc.right = rect.right;
        putParms.rc.bottom = rect.bottom;
        err = mciSendCommandA(uAviDeviceId, 2114, 0x210002, (DWORD_PTR)&putParms);
        for (triesLeft = 0; triesLeft < 20; triesLeft++) {
            if (err != 0) {
                goto LAB_004049cf;
            }
            /* MCI_RESUME */
            mciSendCommandA(uAviDeviceId, 2133, 0, (DWORD_PTR)&resumeParms);
            statusParms.dwCallback = 0;
            statusParms.dwReturn = 0;
            statusParms.dwTrack = 0;
            statusParms.lpstrDrive = NULL;
            /* MCI_STATUS: mode, 0x211 = still paused */
            statusParms.dwItem = 4;
            statusParms.dwReference = 0;
            err = mciSendCommandA(uAviDeviceId, 2068, 258, (DWORD_PTR)&statusParms);
            if (statusParms.dwReturn != 529) {
                goto LAB_004049cb;
            }
            /* Try again for 5 seconds */
            Sleep(250);
        }
        WIN_StopAvi();
    LAB_004049cb:
        if (err != 0) {
        LAB_004049cf:
            WIN_ShowAviError(err);
            WIN_StopAvi();
        }
        GFX_GetOutputRect(&rect);
        MoveWindow(hAviWindow, rect.left, rect.top, rect.right, rect.bottom, 0);
        bAviPaused = 0;
    }
}

/* 0x404A20
   Keeps the AVI window over the client area in windowed mode */
void WIN_PlaceAviWindow(void)
{
    RECT X;

    if (hAviWindow != NULL && iScreenMode == 0 && bChangingScreenMode == 0) {
        GFX_GetOutputRect(&X);
        MoveWindow(hAviWindow, X.left, X.top, X.right, X.bottom, 0);
    }
}

/* 0x404A80
   MCI realize of the AVI palette (8-bit desktop) */
void WIN_RealizeAviPalette(void)
{
    int realizeParms;

    if (iVideoMode < 9) {
        mciSendCommandA(uAviDeviceId, 2112, 0x10000, (DWORD_PTR)&realizeParms);
    }
}

/* 0x404AB0
   60 Hz multimedia timer: counts uVblankCount, updates the FPS text once a second, polls joystick buttons into
   WM 0x590 messages, keeps the AVI window placed
   [AUTO] */
void __stdcall WIN_VblankTimerProc(UINT uTimerID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
    int button;
    LPARAM lParam;
    JOYINFOEX pji;

    /* 60 times a second */
    nFpsTicks++;
    uVblankCount++;
    if (bShowFps != 0 && nFpsTicks > 59) {
        /* Frames of the last second */
        nFpsTextLen = wsprintfA(szFpsText, szFormatFps, nFramesPresented);
        nFramesPresented = 0;
        nFpsTicks = 0;
    }
    if (hJoyPollWindow != NULL && iDlgJoystickId != -1 && (nJoyPollTicks++, nJoyPollTicks > 9)) {
        /* Settings dialog open: look for a joystick button 6 times a second */
        nJoyPollTicks = 0;
        memset(&pji, 0, sizeof(pji));
        pji.dwSize = 52;
        pji.dwFlags = 0x80;
        joyGetPosEx(iDlgJoystickId, &pji);
        if (pji.dwButtons != 0) {
            lParam = 0;
            button = UTL_LowestBit(pji.dwButtons);
            PostMessageA(hJoyPollWindow, 1424, button + 1, lParam);
        }
    }
    if (hAviWindow != NULL) {
        /* Closes a video that does not end */
        WIN_TickAviTimeout();
    }
}

/* 0x404BA0
   Pad bits of keyboard and joystick in the order of the PlayStation pad: 0x1000 up, 0x4000 down, 0x8000 left,
   0x2000 right, 0x40 jump, 0x20 whip, 0x80 tongue, 4 run.
   Also sets cLastKey (typed character or arrow key) */
int WIN_PollKeyboardAndJoystick(int nPad)
{
    ushort uKeyState;
    SHORT keyState;
    int uPad;
    JOYINFOEX pji;

    uPad = 0;
    /* Game window has no focus, or its menu bar is open */
    if (bInputActive == 0) {
        return 0;
    }
    cLastKey = cQueuedKey;
    if (cQueuedKey == 0) {
        /* No character typed: arrow keys, as their key codes 0x25 to 0x28 */
        uKeyState = GetAsyncKeyState(37);
        if ((uKeyState & 1) == 0) {
            uKeyState = GetAsyncKeyState(39);
            if ((uKeyState & 1) == 0) {
                uKeyState = GetAsyncKeyState(38);
                if ((uKeyState & 1) == 0) {
                    uKeyState = GetAsyncKeyState(40);
                    if ((uKeyState & 1) != 0) {
                        cLastKey = VK_DOWN;
                    }
                }
                else {
                    cLastKey = VK_UP;
                }
            }
            else {
                cLastKey = VK_RIGHT;
            }
        }
        else {
            cLastKey = VK_LEFT;
        }
    }
    else {
        cQueuedKey = 0;
    }
    /* No pad while a password is typed, so letters do not move the menu */
    if (bTypingPassword == 0) {
        keyState = GetAsyncKeyState(aKeyBindings[0].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad = 0x1000;
        }
        keyState = GetAsyncKeyState(aKeyBindings[1].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 0x4000;
        }
        keyState = GetAsyncKeyState(aKeyBindings[2].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 0x8000;
        }
        keyState = GetAsyncKeyState(aKeyBindings[3].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 0x2000;
        }
        keyState = GetAsyncKeyState(aKeyBindings[4].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 64;
        }
        keyState = GetAsyncKeyState(aKeyBindings[5].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 32;
        }
        keyState = GetAsyncKeyState(aKeyBindings[6].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 128;
        }
        keyState = GetAsyncKeyState(aKeyBindings[7].kb_uKey & 0xff);
        if (((int)keyState & 0x8000000) != 0) {
            uPad += 4;
        }
    }
    if (iJoystickId != -1) {
        memset(&pji, 0, sizeof(pji));
        pji.dwSize = 52;
        pji.dwFlags = 0x83;
        /* Button "Lash" also sets 0x100, the X (stop) button of the 3DO pad */
        joyGetPosEx(iJoystickId, &pji);
        if ((pji.dwButtons & aJoyBindings[0].kb_uKey) != 0) {
            uPad += 64;
        }
        if ((pji.dwButtons & aJoyBindings[1].kb_uKey) != 0) {
            uPad += 32;
        }
        if ((pji.dwButtons & aJoyBindings[2].kb_uKey) != 0) {
            uPad += 0x180;
        }
        if ((pji.dwButtons & aJoyBindings[3].kb_uKey) != 0) {
            uPad += 4;
        }
        if (pji.dwYpos < nJoyCenterY - nJoyDeadZoneY) {
            uPad += 0x1000;
        }
        if (nJoyCenterY + nJoyDeadZoneY < pji.dwYpos) {
            uPad += 0x4000;
        }
        if (pji.dwXpos < nJoyCenterX - nJoyDeadZoneX) {
            uPad += 0x8000;
        }
        if (nJoyCenterX + nJoyDeadZoneX < pji.dwXpos) {
            uPad += 0x2000;
        }
    }
    return uPad;
}

/* 0x404E00
   Loads string uID from the exe and keeps it in acResStrings */
char *WIN_GetResourceString(uint uID)
{
    uint n;
    char *p;
    char c;
    char *text;

    text = pResStringCursor;
    LoadStringA(hAppInstance, uID, pResStringCursor, nResStringSpace);
    /* strlen + 1 */
    n = 0xffffffff;
    p = text;
    do {
        if (n == 0) {
            break;
        }
        n--;
        c = *p;
        p++;
    } while (c != '\0');
    pResStringCursor += ~n;
    nResStringSpace -= ~n;
    return text;
}

/* 0x404E40
   Loads the menu and message texts from the string table of the exe */
void WIN_LoadGameStrings(void)
{
    pResStringCursor = acResStrings;
    nResStringSpace = 0x2000;
    pszUpDown = WIN_GetResourceString(20);
    pszEnterPassword = WIN_GetResourceString(21);
    pszEnter = WIN_GetResourceString(22);
    pszUsePassword = WIN_GetResourceString(23);
    pszEsc = WIN_GetResourceString(24);
    pszCancel = WIN_GetResourceString(25);
    pszWRONG = WIN_GetResourceString(26);
    pszStart = WIN_GetResourceString(27);
    pszPassword = WIN_GetResourceString(28);
    pszExit = WIN_GetResourceString(29);
    pszDemo = WIN_GetResourceString(30);
    pszPressJump = WIN_GetResourceString(31);
    pszGuideTurnOnTV = WIN_GetResourceString(32);
    pszGuideControls = WIN_GetResourceString(33);
    pszGuideEnterLevel = WIN_GetResourceString(34);
    pszPressAnyKey = WIN_GetResourceString(35);
    pszExitConfirmation = WIN_GetResourceString(41);
    pszRestartConfirmation = WIN_GetResourceString(42);
}

/* 0x404F70
   "Exit": sends WM_CLOSE to the game window */
void WIN_RequestClose(void)
{
    PostMessageA(hMainWindow, 16, 0, 0);
}

/* 0x404F90
   Ends the sound and game threads: asks them to stop, kills them after 2 seconds */
void WIN_KillGameThreads(void)
{
    DWORD tStart;
    DWORD exitCode;

    WIN_StopAvi();
    if (hSoundThread == NULL) {
    }
    else {
        bStreamThreadQuit = 1;
        tStart = GetTickCount();
        /* STILL_ACTIVE: give the thread 2 seconds, then kill it */
        while (GetExitCodeThread(hSoundThread, &exitCode) != 0 && exitCode == 259) {
            Sleep(0);
            if (GetTickCount() - tStart > 2000) {
                TerminateThread(hSoundThread, 0);
                OutputDebugStringA("Ended MusicThread by termination\n");
            }
        }
        CloseHandle(hSoundThread);
        hSoundThread = NULL;
    }
    if (hGameThread != NULL) {
        bQuitGame = 2;
        tStart = GetTickCount();
        while (GetExitCodeThread(hGameThread, &exitCode) != 0 && exitCode == 259) {
            Sleep(0);
            if (GetTickCount() - tStart > 2000) {
                TerminateThread(hGameThread, 0);
                OutputDebugStringA("Ended GameThread by termination\n");
            }
        }
        CloseHandle(hGameThread);
        hGameThread = NULL;
    }
}

/* 0x4050E0
   Thread proc: waits for startup, then runs GAME_Main */
uint __stdcall WIN_GameThreadProc(LPVOID lpThreadParameter)
{
    uint exitCode;

    while (bGameActive == 0 && bQuitGame == 0) {
        Sleep(0);
    }
    exitCode = GAME_Main(bJoystickRequested);
    return exitCode;
}

/* 0x405120
   30 frames per second. 0 = this frame is late, do not draw it */
BOOL WIN_FrameLimiter(void)
{
    DWORD now;
    DWORD now2;
    int late;

    now = timeGetTime();
    if (uNextFrameTime == 0) {
        uNextFrameTime = now;
        return 1;
    }
    /* 33 ms per frame */
    uNextFrameTime += 33;
    late = now - uNextFrameTime;
    /* More than 10 frames late: start counting again */
    if (late > 332) {
        uNextFrameTime = now;
        return 1;
    }
    if (late >= 0) {
        /* More than one frame late: skip drawing */
        return (uint)(late <= 32);
    }
    if ((int)now < (int)uNextFrameTime) {
        do {
            /* Too early: wait */
            Sleep(0);
            now2 = timeGetTime();
        } while ((int)now2 < (int)uNextFrameTime);
    }
    return 1;
}

/* 0x4051A0
   Draws the window again when Windows asks for it while the game waits */
void WIN_RepaintIfNeeded(void)
{
    BOOL bUpdate;

    bUpdate = GetUpdateRect(hMainWindow, NULL, 0);
    if (bUpdate != 0) {
        UpdateWindow(hMainWindow);
        GFX_DrawBanner();
        GFX_BlitToWindow();
    }
}

/* 0x4051D0
   Pauses game, sound and video; leaves fullscreen without menu */
void WIN_PauseGame(void)
{
    if (bGameActive != 0 && bShowingErrorBox == 0) {
        if (hAviWindow != NULL) {
            WIN_PauseAvi();
            if (iScreenMode == 2) {
                GFX_SetScreenMode(1);
            }
            bGameActive = 0;
            return;
        }
        if (GAME_RequestPause() != 0) {
            SND_PauseStreamThread();
            if (iScreenMode == 2) {
                GFX_SetScreenMode(1);
            }
            bGameActive = 0;
        }
    }
}

/* 0x405240
   Ends the pause: sound, video or game go on. (Was RestartGame, but nothing is restarted) */
void WIN_ResumeGame(void)
{
    int n;
    int line;
    uint *dst;
    ushort *dib;

    dib = pDibBits;
    if (bGameActive == 0) {
        if (hAviWindow != NULL) {
            if (iScreenMode == 1) {
                GFX_SetScreenMode(2);
            }
            /* Paused during a video */
            WIN_ResumeAvi();
            bGameActive = 1;
            return;
        }
        /* Black 320 x 240 picture */
        for (line = 0; line != 0x78000; line += 0x800) {
            dst = (uint *)((int)dib + line);
            for (n = 0; n < 160; n++) {
                dst[n] = 0;
            }
        }
        if (iScreenMode == 1) {
            GFX_SetScreenMode(2);
        }
        SND_ResumeStreamThread();
        GAME_ClearPause();
        bGameActive = 1;
    }
}

/* 0x4052D0
   "Really exit?" box (pauses, leaves fullscreen); 1 = OK */
int WIN_ExitGameConfirm(void)
{
    int answer;

    WIN_PauseGame();
    if (iScreenMode == 2) {
        GFX_SetScreenMode(1);
    }
    answer = MessageBoxA(hMainWindow, pszExitConfirmation, szSoundErrorTitle, 49);
    return (uint)(answer == 1);
}

/* 0x405310
   "Really restart?" box (pauses, leaves fullscreen); 1 = OK */
int WIN_NewGameConfirm(void)
{
    int answer;

    WIN_PauseGame();
    if (iScreenMode == 2) {
        GFX_SetScreenMode(1);
    }
    answer = MessageBoxA(hMainWindow, pszRestartConfirmation, szSoundErrorTitle, 49);
    return (uint)(answer == 1);
}

/* 0x405350
   Printf to OutputDebugString while "Show Debug Info" is on */
void DEBUG_PrintToDebugger(LPCSTR format, ...)
{
    va_list args;
    CHAR text[256];

    if (bDebuggerEnabled != 0) {
        va_start(args, format);
        wvsprintfA(text, format, args);
        va_end(args);
        OutputDebugStringA(text);
    }
}

/* 0x405390
   Empty in this build: 146 calls still pass their messages here, so a hook gets them all */
void DEBUG_Printf(char *format, ...)
{
}

/* 0x4053A0
   Pause picture: saves the frame, darkens it and copies the big PAUSED bitmap over it */
void GFX_DrawPauseOverlay(void)
{
    ushort *pixel;
    int x;
    ushort *src;
    uint *srcLine;
    ushort *dst;
    ushort *out;
    uint *savedLine;
    int y;
    ushort keyColour;

    /* Save the frame to VRAM row 240, darken it, add the PAUSED image */
    savedLine = (uint *)(pDibBits + 0x3c000);
    srcLine = (uint *)pDibBits;
    for (y = 0; y < 240; y++) {
        memcpy(savedLine, srcLine, 160 * sizeof(uint));
        savedLine += 0x200;
        srcLine += 0x200;
    }
    pixel = pDibBits + 0x3c000;
    for (y = 0; y < 240; y++) {
        for (x = 0; x < 320; x++) {
            out = pixel;
            /* Half brightness */
            *out = (*out & 0x7bde) >> 1;
            keyColour = aPausedImage[0];
            pixel = out + 1;
        }
        pixel = out + 705;
    }
    /* 138 x 27 picture, the first pixel is the transparent colour */
    src = aPausedImage;
    dst = pDibBits + 0x5685b;
    for (y = 0; y < 27; y++) {
        for (x = 0; x < 138; x++) {
            out = dst;
            if (keyColour != *src) {
                *out = *src;
            }
            src++;
            dst = out + 1;
        }
        dst = out + 887;
    }
}

/* 0x405450
   Clears VRAM rows 0-239 (x 0-319) and draws the 160x21 BGR555 image at 0x453510 at (80, 109); first pixel
   value = transparent key */
void GFX_DrawBanner(void)
{
    int x;
    int y;
    ushort *out;
    ushort *line;
    ushort *dst;
    ushort keyColour;

    line = pDibBits;
    for (y = 0; y < 240; y++) {
        dst = line;
        /* Clear 320 x 240 */
        for (x = 160; keyColour = aBannerImage[0], x != 0; x--) {
            dst[0] = 0;
            dst[1] = 0;
            dst += 2;
        }
        line += 0x400;
    }
    /* 160 x 21 picture, the first pixel is the transparent colour */
    dst = aBannerImage;
    line = pDibBits + 0x1b450;
    for (y = 0; y < 21; y++) {
        for (x = 0; x < 160; x++) {
            out = line;
            if (keyColour != *dst) {
                *out = *dst;
            }
            dst++;
            line = out + 1;
        }
        line = out + 865;
    }
}

/* 0x4054C0
   Leaves fullscreen and gives the window a client area of width x height, centred on the desktop */
void GFX_ChangeResolution(int width, int height)
{
    int screenW;
    int w;
    int h;
    RECT Rect;
    WINDOWPLACEMENT wndpl;

    if (iScreenMode != 0) {
        GFX_SetScreenMode(0);
    }
    Rect.left = 0;
    Rect.top = 0;
    Rect.right = width;
    Rect.bottom = height;
    AdjustWindowRect(&Rect, 0xcf0000, 1);
    w = Rect.right - Rect.left;
    h = Rect.bottom - Rect.top;
    memset(&wndpl, 0, sizeof(wndpl));
    wndpl.length = 44;
    GetWindowPlacement(hMainWindow, &wndpl);
    screenW = GetSystemMetrics(0);
    wndpl.rcNormalPosition.left = (((screenW - w) / 2 + 2U) & 0xfffffffc) - nWindowFrameWidth;
    screenW = GetSystemMetrics(1);
    wndpl.rcNormalPosition.right = w + wndpl.rcNormalPosition.left;
    wndpl.rcNormalPosition.top = (screenW - h) / 2;
    wndpl.rcNormalPosition.bottom = h + wndpl.rcNormalPosition.top;
    wndpl.showCmd = 1;
    SetWindowPlacement(hMainWindow, &wndpl);
}

/* 0x4055B0
   HPALETTE from a DIB colour table */
HPALETTE WIN_CreateDibPalette(BITMAPINFOHEADER *header, int *pnColors)
{
    HGLOBAL hMem;
    LOGPALETTE *plpal;
    BYTE *src;
    HPALETTE hPal;
    int i;
    LOGPALETTE *pEntry;

    /* No palette above 8 bits per pixel */
    hPal = NULL;
    if (header->biBitCount < 9) {
        *pnColors = 1 << ((byte)header->biBitCount & 0x1f);
    }
    else {
        *pnColors = 0;
    }
    if (*pnColors != 0) {
        hMem = GlobalAlloc(66, *pnColors * 4 + 8);
        i = 0;
        plpal = GlobalLock(hMem);
        plpal->palVersion = 0x300;
        plpal->palNumEntries = (WORD)*pnColors;
        if (*pnColors > 0) {
            /* Colour table is blue, green, red */
            src = (BYTE *)((int)&header[1].biSize + 2);
            pEntry = plpal;
            do {
                i++;
                pEntry->palPalEntry[0].peRed = *src;
                pEntry->palPalEntry[0].peGreen = src[-1];
                pEntry->palPalEntry[0].peBlue = src[-2];
                pEntry->palPalEntry[0].peFlags = 0;
                src += 4;
                pEntry = (LOGPALETTE *)pEntry->palPalEntry;
            } while (i < *pnColors);
        }
        hPal = CreatePalette(plpal);
        GlobalUnlock(hMem);
        GlobalFree(hMem);
    }
    return hPal;
}

/* 0x405660
   Loads a DIB resource as a device bitmap with its own palette */
HBITMAP WIN_LoadBitmapResource(HMODULE hModule, char *lpName, HPALETTE *pPalette)
{
    HRSRC hResInfo;
    HGLOBAL hResData;
    BITMAPINFOHEADER *pbmi;
    HDC hdc;
    HPALETTE hPal;
    HBITMAP hBitmap;
    int nColors;

    hBitmap = NULL;
    hResInfo = FindResourceA(hModule, lpName, (LPCSTR)2);
    if (hResInfo != (HRSRC)0) {
        hResData = LoadResource(hModule, hResInfo);
        pbmi = LockResource(hResData);
        hdc = GetDC(NULL);
        hPal = WIN_CreateDibPalette(pbmi, &nColors);
        *pPalette = hPal;
        if (hPal != NULL) {
            SelectPalette(hdc, hPal, 0);
            RealizePalette(hdc);
        }
        hBitmap = CreateDIBitmap(hdc, pbmi, 4, (void *)((int)&pbmi->biSize + pbmi->biSize + nColors * 4),
                                 (BITMAPINFO *)pbmi, 0);
        ReleaseDC(NULL, hdc);
        FreeResource(hResData);
    }
    return hBitmap;
}

/* 0x405700
   Opens the "Debug Vram" window: the whole 1024 x 512 video memory */
int DEBUG_CreateVRAMWindow(void)
{
    int x;
    DWORD oldState;
    RECT Rect;

    Rect.left = 0;
    Rect.top = 0;
    Rect.right = 0x400;
    Rect.bottom = 0x200;
    AdjustWindowRect(&Rect, 0xcf0000, 0);
    x = GetSystemMetrics(0);
    if (x <= 1024) {
        x = -nWindowFrameWidth;
    }
    else {
        x = GetSystemMetrics(0);
        x = (x - 0x400) / 2;
    }
    hVramWnd = CreateWindowExA(0, "Debug Vram", "Debug Vram", bIsVramWndOpen == 0 ? -0xf310000 : 0xcf0000, x, 0x180,
                               Rect.right - Rect.left, Rect.bottom - Rect.top, NULL, NULL, hAppInstance, NULL);
    ShowWindow(hVramWnd, 10);
    UpdateWindow(hVramWnd);
    hVramWndDC = GetDC(hVramWnd);
    SetStretchBltMode(hVramWndDC, 3);
    bIsVramWndOpen = 1;
    oldState = CheckMenuItem(hMainMenu, 0x9c43, 8);
    return oldState;
}

/* 0x405810
   Closes the "Debug Vram" window */
int DEBUG_DestroyVRAMWindow(void)
{
    DWORD oldState;

    oldState = 0;
    if (bIsVramWndOpen != 0) {
        DestroyWindow(hVramWnd);
        oldState = CheckMenuItem(hMainMenu, 0x9c43, 0);
        hVramWnd = NULL;
        bIsVramWndOpen = 0;
    }
    return oldState;
}

/* 0x405850
   Picture of the dialogs, drawn with a transparent colour (that of its top left pixel) */
int __stdcall WIN_AboutLogoWndProc(HWND hWnd, UINT msg, HWND wParam, int lParam)
{
    HDC hdc;
    int oldMapMode;
    HDC dcImage;
    HGDIOBJ oldImage;
    HDC dcBack;
    HBITMAP bmBack;
    HGDIOBJ oldBack;
    HDC dcFront;
    HBITMAP bmFront;
    HGDIOBJ oldFront;
    HDC dcMask;
    HBITMAP bmMask;
    HGDIOBJ oldMask;
    HDC dcInvMask;
    HBITMAP bmInvMask;
    HGDIOBJ oldInvMask;
    COLORREF transparent;
    BITMAP bitmap;
    PAINTSTRUCT Paint;

    if (msg < WM_CLOSE) {
        if (msg == WM_PAINT) {
            hdc = BeginPaint(hWnd, &Paint);
            oldMapMode = GetObjectA(hDlgLogoBitmap, 24, &bitmap);
            if (oldMapMode != 0) {
                oldMapMode = SetMapMode(hdc, 1);
                dcImage = CreateCompatibleDC(hdc);
                oldImage = SelectObject(dcImage, hDlgLogoBitmap);
                dcBack = CreateCompatibleDC(hdc);
                bmBack = CreateCompatibleBitmap(hdc, bitmap.bmWidth, bitmap.bmHeight);
                oldBack = SelectObject(dcBack, bmBack);
                dcFront = CreateCompatibleDC(hdc);
                bmFront = CreateCompatibleBitmap(hdc, bitmap.bmWidth, bitmap.bmHeight);
                oldFront = SelectObject(dcFront, bmFront);
                dcMask = CreateCompatibleDC(hdc);
                bmMask = CreateBitmap(bitmap.bmWidth, bitmap.bmHeight, 1, 1, NULL);
                oldMask = SelectObject(dcMask, bmMask);
                dcInvMask = CreateCompatibleDC(hdc);
                bmInvMask = CreateBitmap(bitmap.bmWidth, bitmap.bmHeight, 1, 1, NULL);
                oldInvMask = SelectObject(dcInvMask, bmInvMask);
                /* Colour of the top left pixel is transparent */
                transparent = GetPixel(dcImage, 0, 0);
                SetBkColor(dcImage, transparent);
                /* dcBack = window behind the picture, dcFront = picture */
                BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, hdc, 0, 0, 0xcc0020);
                BitBlt(dcFront, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, 0xcc0020);
                /* Mask: 1 where the picture is transparent; dcInvMask is the opposite */
                BitBlt(dcMask, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, 0xcc0020);
                BitBlt(dcInvMask, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, 0x330008);
                /* AND: cut the picture out of the background, the background out of the picture */
                BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcMask, 0, 0, 0x8800c6);
                BitBlt(dcFront, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcInvMask, 0, 0, 0x8800c6);
                /* OR both */
                BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcFront, 0, 0, 0xee0086);
                SelectPalette(hdc, hDlgLogoPalette, 1);
                RealizePalette(hdc);
                BitBlt(hdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcBack, 0, 0, 0xcc0020);
                SelectObject(dcImage, oldImage);
                SelectObject(dcBack, oldBack);
                SelectObject(dcFront, oldFront);
                SelectObject(dcMask, oldMask);
                SelectObject(dcInvMask, oldInvMask);
                DeleteObject(bmMask);
                DeleteObject(bmInvMask);
                DeleteObject(bmBack);
                DeleteObject(bmFront);
                DeleteDC(dcImage);
                DeleteDC(dcMask);
                DeleteDC(dcInvMask);
                DeleteDC(dcBack);
                DeleteDC(dcFront);
                SetMapMode(hdc, oldMapMode);
            }
            EndPaint(hWnd, &Paint);
            return 0;
        }
        if (msg == WM_ACTIVATE) {
            InvalidateRect(hWnd, NULL, 0);
            return 0;
        }
    LAB_0040588e:
        oldMapMode = CallWindowProcA(pfnOldDlgLogoProc, hWnd, msg, (WPARAM)wParam, lParam);
    }
    else {
        if (msg == WM_ERASEBKGND) {
            InvalidateRect(hWnd, NULL, 0);
            return 0;
        }
        if (msg != WM_QUERYNEWPALETTE) {
            if (msg != WM_PALETTECHANGED) {
                goto LAB_0040588e;
            }
            if (wParam == hWnd) {
                return 0;
            }
        }
        InvalidateRect(hWnd, NULL, 0);
        oldMapMode = 1;
    }
    return oldMapMode;
}

/* 0x405BF0
   Program entry: strings, registry, launcher check, windows, threads, message loop */
int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, char *lpCmdLine, int nShowCmd)
{
    ATOM atom;
    DWORD version;
    HWND hOtherWnd;
    LSTATUS status;
    UINT nJoysticks;
    MMRESULT mmResult;
    uint remaining;
    uint pathLen;
    int n;
    char *p;
    HKEY hKey;
    WNDCLASSA vramClass;
    WNDCLASSA mainClass;
    MSG msg;
    WINDOWPLACEMENT placement;
    JOYINFO joyPos;
    JOYCAPSA joyCaps;
    bool bLauncherOk;
    char c;

    hAppInstance = hInstance;
    bGameActive = 0;
    hSelectedDispBitmap = NULL;
    bPowerSettingsChanged = 0;
    hVramWnd = NULL;
    hMainWindow = NULL;
    hGameThread = NULL;
    idVblankTimer = 0;
    bShowFps = 0;
    iShowFunctions = 0;
    bDebuggerEnabled = 0;
    nFramesPresented = 0;
    uLaunchTime = timeGetTime();
    bIsVramWndOpen = 0;
    InitCommonControls();
    /* All texts of the window come from the string table */
    LoadStringA(hAppInstance, 1, szWindowTitle, 128);
    /* Help file: current directory + name from the resources */
    LoadStringA(hAppInstance, 2, szWindowClass, 128);
    GetCurrentDirectoryA(260, szHelpFilePath);
    remaining = 0xffffffff;
    p = szHelpFilePath;
    do {
        if (remaining == 0) {
            break;
        }
        remaining--;
        c = *p;
        p++;
    } while (c != '\0');
    remaining = ~remaining;
    /* Last character of the path */
    pathLen = remaining - 1;
    if (szHelpFilePath[remaining - 2] != '\\') {
        szHelpFilePath[remaining - 1] = 92;
        szHelpFilePath[remaining] = '\0';
        pathLen = remaining;
    }
    LoadStringA(hAppInstance, 3, szHelpFilePath + pathLen, 260 - pathLen);
    LoadStringA(hAppInstance, 6, sz60HzTimerErr, 128);
    LoadStringA(hAppInstance, 12, szUnusedString12, 128);
    LoadStringA(hAppInstance, 17, szDirectDrawRequired, 128);
    LoadStringA(hAppInstance, 19, szErrMsgBuffer, 128);
    LoadStringA(hAppInstance, 36, szErrGexCouldNotOpenFile, 128);
    LoadStringA(hAppInstance, 38, szErrNoBrowser, 128);
    LoadStringA(hAppInstance, 39, szReadmeError, 128);
    LoadStringA(hAppInstance, 40, szRunLOADERErr, 128);
    LoadStringA(hAppInstance, 43, szSoundDeviceInUse, 0x100);
    LoadStringA(hAppInstance, 7, szDisplayPageTitle, 32);
    LoadStringA(hAppInstance, 8, szSoundPageTitle, 32);
    LoadStringA(hAppInstance, 9, szControllerPageTitle, 32);
    LoadStringA(hAppInstance, 10, szKeyboardPageTitle, 32);
    LoadStringA(hAppInstance, 11, szOptionsTitle, 32);
    LoadStringA(hAppInstance, 13, szButtonNameFormat, 32);
    version = GetVersion();
    bIsWinNT = (version & 0x80000000) == 0;
    WIN_LoadSettingsFromRegistry();
    /* Already running: bring that window to the front and quit */
    hOtherWnd = FindWindowA(szWindowClass, szWindowTitle);
    if (hOtherWnd != NULL) {
        placement.length = 44;
        GetWindowPlacement(hOtherWnd, &placement);
        SetForegroundWindow(hOtherWnd);
        if (placement.showCmd == 2) {
            ShowWindow(hOtherWnd, 9);
        }
        return 0;
    }
    bLauncherOk = false;
    n = -1;
    p = lpCmdLine;
    do {
        if (n == 0) {
            break;
        }
        n--;
        c = *p;
        p++;
    } while (c != '\0');
    /* Exactly 23 characters */
    if (n == -25) {
        for (n = 1; n != 24; n++) {
            /* The launcher must pass this 23-character text; its first character is not compared */
            if (lpCmdLine[n] != szLauncherCmdlineArg[n]) {
                break;
            }
        }
        if (n == 24) {
            bLauncherOk = true;
        }
    }
    if (!bLauncherOk) {
        ERR_SpawnErrorBox(2, szRunLOADERErr);
        /* WARNING: Subroutine does not return */
        GAME_Exit();
    }
    if (*lpCmdLine == 'J') {
        /* First character 'J': use joystick 0 */
        bJoystickRequested = 1;
    }
    status = RegOpenKeyA((HKEY)HKEY_CURRENT_USER, "Control Panel\\desktop", &hKey);
    if (status == 0) {
        RegQueryValueExA(hKey, "ScreenSaveLowPowerActive", NULL, NULL, (LPBYTE)szSavedLowPowerActive,
                         &nPowerSettingSize);
        RegQueryValueExA(hKey, "ScreenSavePowerOffActive", NULL, NULL, (LPBYTE)szSavedPowerOffActive,
                         &nPowerSettingSize);
        /* Screen saver low-power and power-off are switched off while the game runs */
        RegSetValueExA(hKey, "ScreenSaveLowPowerActive", 0, 1, (BYTE *)"0", nPowerSettingSize);
        RegSetValueExA(hKey, "ScreenSavePowerOffActive", 0, 1, (BYTE *)"0", nPowerSettingSize);
        RegFlushKey((HKEY)HKEY_CURRENT_USER);
        RegCloseKey(hKey);
        bPowerSettingsChanged = 1;
    }
    /* Remember the screen saver, then switch it off */
    SystemParametersInfoA(16, 0, &bSavedScreenSaverOn, 0);
    SystemParametersInfoA(17, 0, (PVOID)0, 2);
    vramClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    vramClass.hIcon = LoadIconA(hAppInstance, MAKEINTRESOURCEA(IDI_GEX));
    vramClass.lpszMenuName = NULL;
    vramClass.lpszClassName = "Debug Vram";
    vramClass.hbrBackground = GetStockObject(4);
    vramClass.cbWndExtra = 0;
    vramClass.hInstance = hAppInstance;
    vramClass.style = 0x1023;
    vramClass.lpfnWndProc = (WNDPROC)DEBUG_VramWindowProc;
    vramClass.cbClsExtra = 0;
    atom = RegisterClassA(&vramClass);
    if (atom == 0) {
        /* WARNING: Subroutine does not return */
        GAME_Exit();
    }
    mainClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    mainClass.hIcon = LoadIconA(hAppInstance, MAKEINTRESOURCEA(IDI_GEX));
    mainClass.lpszMenuName = (LPCSTR)101;
    mainClass.lpszClassName = szWindowClass;
    mainClass.hbrBackground = GetStockObject(4);
    mainClass.style = 0x1023;
    mainClass.lpfnWndProc = (WNDPROC)WIN_MainWindowProc;
    mainClass.cbWndExtra = 0;
    mainClass.cbClsExtra = 0;
    mainClass.hInstance = hAppInstance;
    atom = RegisterClassA(&mainClass);
    if (atom == 0) {
        /* WARNING: Subroutine does not return */
        GAME_Exit();
    }
    if (bIsVramWndOpen != 0) {
        DEBUG_CreateVRAMWindow();
    }
    /* Size and place from the registry */
    hMainWindow = CreateWindowExA(0, szWindowClass, szWindowTitle, 0xcf0000, iWindowLeft, iWindowTop, iWindowClientW,
                                  iWindowClientH, NULL, NULL, hAppInstance, NULL);
    ShowWindow(hMainWindow, 10);
    UpdateWindow(hMainWindow);
    hMainMenu = GetMenu(hMainWindow);
    if (GFX_MakeDirectDrawInterface() == 0) {
        ERR_SpawnErrorBox(2, szDirectDrawRequired);
        /* WARNING: Subroutine does not return */
        GAME_Exit();
    }
    GFX_CreateDisplayBuffers();
    nFramesPresented = 0;
    uLaunchTime = timeGetTime();
    /* The debug menu items are deleted here; their commands still work */
    bShowFps = 1;
    DeleteMenu(hMainMenu, 0x9c4e, 0);
    DeleteMenu(hMainMenu, 0x9c4b, 0);
    DeleteMenu(hMainMenu, 0x9c45, 0);
    DeleteMenu(hMainMenu, 0x9c43, 0);
    DeleteMenu(hMainMenu, 0x9c47, 0);
    bShowFps = 0;
    /* All sound effects */
    SND_LoadSfxFile();
    InitializeCriticalSection(&csUnused);
    bJoystickPresent = 0;
    nJoysticks = joyGetNumDevs();
    if (nJoysticks != 0) {
        mmResult = joyGetDevCapsA(0, &joyCaps, 404);
        if (mmResult == 0) {
            mmResult = joyGetPos(0, &joyPos);
            if (mmResult == 0) {
                bJoystickPresent = 1;
                nJoyCenterX = (joyCaps.wXmax - joyCaps.wXmin) >> 1;
                nJoyDeadZoneX = (joyCaps.wXmax - joyCaps.wXmin) / 5;
                nJoyCenterY = (joyCaps.wYmax - joyCaps.wYmin) >> 1;
                /* Bug: takes away wXmin, not wYmin (both are normally 0) */
                nJoyDeadZoneY = (joyCaps.wYmax - joyCaps.wXmin) / 5;
            }
        }
    }
    if (bJoystickPresent == 0) {
        iJoystickId = -1;
    }
    else if (bJoystickRequested != 0) {
        iJoystickId = 0;
    }
    WIN_SaveSettingsToRegistry();
    WIN_LoadGameStrings();
    mmResult = timeBeginPeriod(17);
    /* 17 ms timer = uVblankCount */
    if (mmResult != 0 || (idVblankTimer = timeSetEvent(17, 17, WIN_VblankTimerProc, 0, 1), idVblankTimer == 0)) {
        ERR_SpawnErrorBox(2, sz60HzTimerErr);
        /* WARNING: Subroutine does not return */
        GAME_Exit();
    }
    /* The game runs in its own thread */
    hGameThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)WIN_GameThreadProc, NULL, 0, &uGameThreadId);
    hSoundThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SND_StreamThreadProc, NULL, 0, &uSoundThreadId);
    PostMessageA(hMainWindow, 1624, 0, 0);
    if (bStartFullScreen != 0) {
        PostMessageA(hMainWindow, 1626, 0, 0);
    }
    bGameActive = 1;
    n = GetMessageA(&msg, NULL, 0, 0);
    do {
        if (n == 0) {
            /* WARNING: Subroutine does not return */
            GAME_Exit();
        }
        TranslateMessage(&msg);
        /* Alt or F10: out of fullscreen */
        if (msg.message == 261 || msg.message == 260) {
            if (bChangingScreenMode == 0) {
                if (iScreenMode == 2 && msg.message == 260) {
                    WIN_PauseGame();
                    GFX_SetScreenMode(1);
                }
                DispatchMessageA(&msg);
            }
        }
        else {
            DispatchMessageA(&msg);
        }
        n = GetMessageA(&msg, NULL, 0, 0);
    } while (true);
}

/* 0x4063D0
   Error box. code 0 = message, go on; 1 = Retry/Cancel; 2 = fatal. Cancel and fatal end the program */
void ERR_SpawnErrorBox(int code, char *format, ...)
{
    HWND hWnd;
    DWORD threadId;
    int answer;
    va_list args;
    uint bContinue;

    bShowingErrorBox = code;
    if (code != 0) {
        /* Out of fullscreen, or the box is not visible */
        GFX_SetScreenMode(0);
    }
    va_start(args, format);
    wvsprintfA(szErrorText, format, args);
    va_end(args);
    hWnd = GetActiveWindow();
    if (hWnd == NULL) {
        hWnd = hMainWindow;
    }
    if (bShowingErrorBox == 0) {
        /* 0: message, the game goes on */
        MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, 48);
        bContinue = 1;
    }
    else if (bShowingErrorBox == 1) {
        /* 1: Retry / Cancel */
        answer = MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, 21);
        bContinue = answer != 2;
    }
    else if (bShowingErrorBox == 2) {
        /* 2: fatal */
        MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, 16);
        bContinue = 0;
    }
    if ((int)bContinue <= 0) {
        if (hMainWindow != NULL) {
            /* WM_QUIT */
            PostMessageA(hMainWindow, 18, 0, 0);
        }
        threadId = GetCurrentThreadId();
        if (threadId == uGameThreadId || threadId == uSoundThreadId) {
            /* A game thread stops here for ever */
            Sleep(0xffffffff);
        }
    }
    else {
        bShowingErrorBox = 0;
    }
}

/* 0x4064D0
   Frees everything and ends the program: settings, threads, DirectDraw, sounds, windows, shared memory */
void GAME_Exit(void)
{
    HGDIOBJ ho;
    LSTATUS status;

    WIN_SaveSettingsToRegistry();
    GFX_SetScreenMode(0);
    if (hMainWindow != NULL) {
        WinHelpA(hMainWindow, NULL, 2, 0);
    }
    if (hGameThread != NULL || hSoundThread != NULL) {
        WIN_KillGameThreads();
    }
    GFX_FreeDirectDrawIfNull();
    SND_FreeSfxFile();
    DEBUG_DestroyVRAMWindow();
    if (idVblankTimer != 0) {
        timeKillEvent(idVblankTimer);
        timeEndPeriod(17);
        DeleteCriticalSection(&csUnused);
        idVblankTimer = 0;
    }
    if (hMemoryDC == NULL) {
    }
    else {
        /* Font, picture buffers, shared memory, windows */
        ho = SelectObject(hMemoryDC, hOldFont);
        DeleteObject(ho);
        SelectObject(hMemoryDC, hSelectedDispBitmap);
        DeleteDC(hMemoryDC);
        hMemoryDC = NULL;
    }
    if (hDispBitmap8bit != NULL) {
        DeleteObject(hDispBitmap8bit);
        hDispBitmap8bit = NULL;
    }
    if (hDispBitmap16bit555 != NULL) {
        DeleteObject(hDispBitmap16bit555);
        hDispBitmap16bit555 = NULL;
    }
    if (hDispBitmap16bit565 != NULL) {
        DeleteObject(hDispBitmap16bit565);
        hDispBitmap16bit565 = NULL;
    }
    if (hDisplayMemoryMapping != NULL) {
        CloseHandle(hDisplayMemoryMapping);
        hDisplayMemoryMapping = NULL;
    }
    if (hMainWindow != NULL) {
        DestroyWindow(hMainWindow);
        hMainWindow = NULL;
    }
    if (hVramWnd != NULL) {
        DestroyWindow(hVramWnd);
        hVramWnd = NULL;
    }
    /* Give the monitor power settings back */
    if (bPowerSettingsChanged != 0) {
        status = RegOpenKeyA((HKEY)HKEY_CURRENT_USER, "Control Panel\\desktop", &hDesktopKey);
        if (status == 0) {
            RegSetValueExA(hDesktopKey, "ScreenSaveLowPowerActive", 0, 1, (BYTE *)szSavedLowPowerActive, 2);
            RegSetValueExA(hDesktopKey, "ScreenSavePowerOffActive", 0, 1, (BYTE *)szSavedPowerOffActive, 2);
            RegFlushKey((HKEY)HKEY_CURRENT_USER);
            RegCloseKey(hDesktopKey);
        }
    }
    /* And the screen saver */
    SystemParametersInfoA(17, bSavedScreenSaverOn, (PVOID)0, 2);
    /* WARNING: Subroutine does not return */
    exit(0);
}

/* 0x4066D0
   Sets up the memory DC, the palette, the frame buffer in a file mapping and the font */
void GFX_CreateDisplayBuffers(void)
{
    BYTE red;
    BYTE blue;
    int entry2;
    int redLevel;
    int greenLevel;
    BYTE green;
    int n;
    int n3;
    int blueValue;
    uint lutIdx;
    uint *pInfo;
    int nextEntry;
    int entry3;
    BITMAPINFO *pInfo2;
    int greenStep;
    int redStep;
    LOGFONTA logFont;
    BYTE sysGreen;
    int entry;
    byte highGreen;
    byte highRed;
    BYTE sysBlue;
    BYTE highBlue;

    hMainWindowDC = GetDC(hMainWindow);
    SetStretchBltMode(hMainWindowDC, 3);
    /* 1 MB shared by all three picture formats: 1024 x 512 pixels, 16 bits */
    hDisplayMemoryMapping = CreateFileMappingA((HANDLE)0xffffffff, NULL, 0x8000004, 0, 0x100000, NULL);
    if (hDisplayMemoryMapping != NULL) {
        pInfo = (uint *)&bitmapInfo;
        for (n = 0; n < 10; n++) {
            pInfo[n] = 0;
        }
        /* Two calls to get the 20 system colours */
        SetSystemPaletteUse(hMainWindowDC, 2);
        SetSystemPaletteUse(hMainWindowDC, 1);
        GetSystemPaletteEntries(hMainWindowDC, 0, 10, logicalPalette.palPalEntry);
        GetSystemPaletteEntries(hMainWindowDC, 246, 10, logicalPalette.palPalEntry + 246);
        for (entry = 0; entry != 40; entry += 4) {
            /* Entries 0-9 and 246-255: system colours */
            sysGreen = (&logicalPalette.palPalEntry[0].peGreen)[entry];
            sysBlue = (&logicalPalette.palPalEntry[0].peBlue)[entry];
            (&bitmapInfo.bmiColors[0].rgbRed)[entry] = (&logicalPalette.palPalEntry[0].peRed)[entry];
            (&bitmapInfo.bmiColors[0].rgbGreen)[entry] = sysGreen;
            (&logicalPalette.palPalEntry[0].peFlags)[entry] = 0;
            highRed = (&logicalPalette.palPalEntry[246].peRed)[entry];
            highGreen = (&logicalPalette.palPalEntry[246].peGreen)[entry];
            (&bitmapInfo.bmiColors[0].rgbBlue)[entry] = sysBlue;
            (&bitmapInfo.bmiColors[0].rgbReserved)[entry] = 0;
            highBlue = (&logicalPalette.palPalEntry[246].peBlue)[entry];
            (&bitmapInfo.bmiColors[246].rgbRed)[entry] = highRed;
            (&logicalPalette.palPalEntry[246].peFlags)[entry] = 0;
            (&bitmapInfo.bmiColors[246].rgbGreen)[entry] = highGreen;
            (&bitmapInfo.bmiColors[246].rgbBlue)[entry] = highBlue;
            (&bitmapInfo.bmiColors[246].rgbReserved)[entry] = 0;
        }
        nextEntry = 40;
        for (redStep = 0; redStep != 1530; redStep += 255) {
            /* Entries 10-225: 6 x 9 x 4 levels of red, green, blue */
            red = (BYTE)(redStep / 5);
            for (greenStep = 0; greenStep != 2295; greenStep += 255) {
                entry3 = nextEntry;
                for (blueValue = 0; blueValue != 1020; blueValue += 255) {
                    (&logicalPalette.palPalEntry[0].peRed)[entry3] = red;
                    (&bitmapInfo.bmiColors[0].rgbRed)[entry3] = red;
                    green = (BYTE)(greenStep / 8);
                    (&logicalPalette.palPalEntry[0].peGreen)[entry3] = green;
                    (&bitmapInfo.bmiColors[0].rgbGreen)[entry3] = green;
                    nextEntry = entry3 + 4;
                    blue = (BYTE)(blueValue / 3);
                    (&logicalPalette.palPalEntry[0].peBlue)[entry3] = blue;
                    (&bitmapInfo.bmiColors[0].rgbBlue)[entry3] = blue;
                    (&logicalPalette.palPalEntry[0].peFlags)[entry3] = 4;
                    (&bitmapInfo.bmiColors[0].rgbReserved)[entry3] = 4;
                    entry3 = nextEntry;
                }
            }
        }
        /* Entries 226-245: black */
        for (entry2 = 904; entry2 != 984; entry2 += 4) {
            (&logicalPalette.palPalEntry[0].peRed)[entry2] = 0;
            (&bitmapInfo.bmiColors[0].rgbRed)[entry2] = 0;
            (&logicalPalette.palPalEntry[0].peGreen)[entry2] = 0;
            (&bitmapInfo.bmiColors[0].rgbGreen)[entry2] = 0;
            (&logicalPalette.palPalEntry[0].peBlue)[entry2] = 0;
            (&bitmapInfo.bmiColors[0].rgbBlue)[entry2] = 0;
            (&logicalPalette.palPalEntry[0].peFlags)[entry2] = 4;
            (&bitmapInfo.bmiColors[0].rgbReserved)[entry2] = 4;
        }
        for (lutIdx = 0; lutIdx != 0x8000; lutIdx++) {
            /* Table BGR555 -> palette entry */
            redLevel = (int)((lutIdx & 0x1f) * 6 - 3) / 31;
            if (redLevel < 0) {
                BYTE_AT(redLevel, 0) = 0;
            }
            else if (redLevel > 30) {
                redLevel = 31;
            }
            greenLevel = (int)(((lutIdx & 0x3e0) >> 5) * 9 - 4) / 31;
            if (greenLevel < 0) {
                greenLevel = 0;
            }
            else if (greenLevel > 30) {
                greenLevel = 31;
            }
            blueValue = (int)(((lutIdx & 0x7c00) >> 8) - 2) / 31;
            if (blueValue < 0) {
                blueValue = 0;
            }
            else if (blueValue > 30) {
                blueValue = 31;
            }
            aRgb15To8Lut[lutIdx] = (char)blueValue + ((char)redLevel * 9 + (char)greenLevel) * 4 + 10;
        }
        hPalette = CreatePalette((LOGPALETTE *)&logicalPalette);
        hOldPalette = SelectPalette(hMainWindowDC, hPalette, 0);
        RealizePalette(hMainWindowDC);
        bitmapInfo.bmiHeader.biCompression = 0;
        bitmapInfo.bmiHeader.biSizeImage = 0;
        bitmapInfo.bmiHeader.biClrUsed = 0;
        bitmapInfo.bmiHeader.biClrImportant = 0;
        bitmapInfo.bmiHeader.biSize = 40;
        /* 8 bits: 2048 x 512, the same memory */
        bitmapInfo.bmiHeader.biWidth = 0x800;
        bitmapInfo.bmiHeader.biHeight = -0x200;
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 8;
        hMemoryDC = CreateCompatibleDC(hMainWindowDC);
        hDispBitmap8bit =
            CreateDIBSection(hMemoryDC, (BITMAPINFO *)&bitmapInfo, 0, &pDibBits, hDisplayMemoryMapping, 0);
        pVram = pDibBits;
        memset(&logFont, 0, sizeof(logFont));
        /* Font of the FPS text */
        logFont.lfHeight = 20;
        logFont.lfPitchAndFamily = 16;
        hGraphicInitFont = CreateFontIndirectA(&logFont);
        hOldFont = SelectObject(hMemoryDC, hGraphicInitFont);
        SetTextColor(hMemoryDC, 255);
        SetBkMode(hMemoryDC, 1);
        pInfo2 = (BITMAPINFO *)&bitmapInfo;
        for (n3 = 0; n3 < 10; n3++) {
            pInfo2->bmiHeader.biSize = 0;
            pInfo2 = (BITMAPINFO *)&pInfo2->bmiHeader.biWidth;
        }
        /* 16 bits, masks 7C00 03E0 001F */
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biSize = 40;
        bitmapInfo.bmiHeader.biWidth = 0x400;
        bitmapInfo.bmiColors[2].rgbGreen = 0;
        bitmapInfo.bmiHeader.biCompression = 3;
        bitmapInfo.bmiColors[2].rgbRed = 0;
        bitmapInfo.bmiColors[2].rgbReserved = 0;
        bitmapInfo.bmiColors[0].rgbBlue = 0;
        bitmapInfo.bmiHeader.biHeight = -0x200;
        bitmapInfo.bmiColors[0].rgbRed = 0;
        bitmapInfo.bmiColors[0].rgbReserved = 0;
        bitmapInfo.bmiColors[2].rgbBlue = 0x1f;
        bitmapInfo.bmiColors[1].rgbGreen = 3;
        bitmapInfo.bmiColors[1].rgbRed = 0;
        bitmapInfo.bmiColors[1].rgbReserved = 0;
        bitmapInfo.bmiColors[0].rgbGreen = 0x7c;
        bitmapInfo.bmiColors[1].rgbBlue = 0xe0;
        bitmapInfo.bmiHeader.biBitCount = 16;
        hDispBitmap16bit555 =
            CreateDIBSection(hMemoryDC, (BITMAPINFO *)&bitmapInfo, 0, &pDibBits, hDisplayMemoryMapping, 0);
        bitmapInfo.bmiColors[0].rgbBlue = 0;
        bitmapInfo.bmiColors[0].rgbRed = 0;
        pVram = pDibBits;
        bitmapInfo.bmiColors[0].rgbReserved = 0;
        bitmapInfo.bmiColors[1].rgbRed = 0;
        bitmapInfo.bmiColors[1].rgbReserved = 0;
        /* 16 bits, masks F800 07E0 001F */
        bitmapInfo.bmiColors[0].rgbGreen = 0xf8;
        bitmapInfo.bmiColors[1].rgbBlue = 0xe0;
        bitmapInfo.bmiColors[1].rgbGreen = 7;
        hDispBitmap16bit565 =
            CreateDIBSection(hMemoryDC, (BITMAPINFO *)&bitmapInfo, 0, &pDibBits, hDisplayMemoryMapping, 0);
        pVram = pDibBits;
        /* Use the one of the current mode */
        if (iVideoMode == ColorMode_RGB565) {
            hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap16bit565);
            return;
        }
        if (iVideoMode == ColorMode_RGB555) {
            hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap16bit555);
            return;
        }
        hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap8bit);
    }
}

/* 0x406C00
   Clears VRAM x 0-319, rows 0-239 to black unless iPaused == 1 */
void GFX_ClearFrameBuffer(void)
{
    int n;
    int line;
    int dst;

    if (iPaused != 1) {
        for (line = 0; line != 0x78000; line += 0x800) {
            dst = (int)pDibBits + line;
            for (n = 0; n < 160; n++) {
                *(uint *)dst = 0;
                dst += 4;
            }
        }
    }
}

/* 0x406C30
   Presents the frame: converts VRAM rows 8-231 (x 0-319) in place to the desktop format (8bpp LUT, 565, 555
   swap), draws the FPS text, StretchBlts it to the client area (size by display mode), then
   GFX_ClearFrameBuffer. When paused (2) the saved frame at row 248 is copied first
   Window: rows 8-231, fullscreen shows rows 0-239 (nothing is drawn in the outer 8) */
void GFX_BlitToWindow(void)
{
    uint *line;
    int menuHeight;
    uint halfMenu;
    int n8;
    uint srcY;
    uint *savedLine;
    int rows8;
    int rows555;
    int rows565;
    int rows;
    uint *src8;
    uint *pix555;
    uint *pix565;
    uint *dst8;
    int n555;
    int n565;
    int hSrc;
    uint *nextDst8;
    int dstH;
    int dstW;
    uint *nextSrc8;
    uint *next555;
    uint *next565;
    uint pair565b;
    uint pair555b;
    uint pair565a;
    uint pair555a;

    if (bChangingScreenMode == 0) {
        nFramesPresented++;
        /* Paused: take the saved darkened picture again */
        if (iPaused == 2) {
            line = (uint *)(pDibBits + 0x2000);
            savedLine = (uint *)(pDibBits + 0x3e000);
            for (rows = 0; rows < 224; rows++) {
                memcpy(line, savedLine, 160 * sizeof(uint));
                line += 0x200;
                savedLine += 0x200;
            }
        }
        if (hVramWndDC != NULL && hMemoryDC != NULL && bIsVramWndOpen != 0 && bVramWndFrozen == 0) {
            /* Debug window: all of VRAM */
            BitBlt(hVramWndDC, 0, 0, 0x400, 0x200, hMemoryDC, 0, 0, 0xcc0020);
            GdiFlush();
        }
        if (hMainWindowDC != NULL && hMemoryDC != NULL) {
            /* 8 bits: one byte per pixel through the table */
            if (iVideoMode == ColorMode_Palette8) {
                n8 = 160;
                nextSrc8 = (uint *)(pDibBits + 0x2000);
                nextDst8 = (uint *)(pDibBits + 0x2000);
                for (rows8 = 0; rows8 < 224; rows8++) {
                    do {
                        dst8 = nextDst8;
                        src8 = nextSrc8;
                        *(ushort *)dst8 = CONCAT11(aRgb15To8Lut[(*src8 >> 16) & 0x7fff], aRgb15To8Lut[*src8 & 0x7fff]);
                        n8--;
                        nextSrc8 = src8 + 1;
                        nextDst8 = (uint *)((int)dst8 + 2);
                    } while (n8 != 0);
                    n8 = 160;
                    nextSrc8 = src8 + 353;
                    nextDst8 = (uint *)((int)dst8 + 1730);
                }
            }
            /* 555: swap red and blue */
            if (iVideoMode == ColorMode_RGB555) {
                n555 = 80;
                next555 = (uint *)(pDibBits + 0x2000);
                for (rows555 = 0; rows555 < 224; rows555++) {
                    do {
                        pix555 = next555;
                        pair555a = *pix555;
                        pair555b = pix555[1];
                        *pix555 =
                            (pair555a & 0x3e003e0) | ((pair555a & 0x7c007c00) >> 10) | ((pair555a & 0x1f001f) << 10);
                        n555--;
                        pix555[1] =
                            (pair555b & 0x3e003e0) | ((pair555b & 0x7c007c00) >> 10) | ((pair555b & 0x1f001f) << 10);
                        next555 = pix555 + 2;
                    } while (n555 != 0);
                    n555 = 80;
                    next555 = pix555 + 354;
                }
            }
            /* 565: swap red and blue, green one bit up */
            if (iVideoMode == ColorMode_RGB565) {
                n565 = 80;
                next565 = (uint *)(pDibBits + 0x2000);
                for (rows565 = 0; rows565 < 224; rows565++) {
                    do {
                        pix565 = next565;
                        pair565a = *pix565;
                        pair565b = pix565[1];
                        *pix565 = ((pair565a * 2) & 0x7c007c0) | ((pair565a & 0x7c007c00) >> 10) |
                                  ((pair565a & 0x1f001f) << 11);
                        n565--;
                        pix565[1] = ((pair565b * 2) & 0x7c007c0) | ((pair565b & 0x7c007c00) >> 10) |
                                    ((pair565b & 0x1f001f) << 11);
                        next565 = pix565 + 2;
                    } while (n565 != 0);
                    n565 = 80;
                    next565 = pix565 + 354;
                }
            }
            if (bShowFps != 0) {
                /* FPS text */
                TextOutA(hMemoryDC, 145, 4, szFpsText, nFpsTextLen);
            }
            /* Fullscreen: rows 0-239, all 240 lines */
            if (iScreenMode == 2) {
                hSrc = 240;
                srcY = 0;
                if (iDisplayModeCode == 0x320240) {
                    dstW = 320;
                    dstH = 240;
                }
                else {
                    dstW = 640;
                    dstH = 480;
                }
            }
            else if (iScreenMode == 1) {
                /* Fullscreen with menu: the menu covers the top, leave out as many lines */
                menuHeight = GetSystemMetrics(15);
                srcY = (menuHeight + 1U) & 0xfffffffe;
                if (iDisplayModeCode == 0x320240) {
                    hSrc = 240 - srcY;
                    dstW = 320;
                    dstH = hSrc;
                }
                else {
                    halfMenu = (int)(srcY - ((int)(menuHeight + 1U) >> 31)) >> 1;
                    hSrc = 240 - halfMenu;
                    dstW = 640;
                    dstH = 480 - srcY;
                    srcY = halfMenu;
                }
            }
            else {
                /* Window: rows 8-231, only 224 lines */
                hSrc = 224;
                srcY = 8;
                dstW = iWindowClientW;
                dstH = iWindowClientH;
            }
            StretchBlt(hMainWindowDC, 0, 0, dstW, dstH, hMemoryDC, 0, srcY, 320, hSrc, 0xcc0020);
            GdiFlush();
            GFX_ClearFrameBuffer();
        }
    }
}

/* 0x406FD0
   Number of the lowest set bit (0 for no bits) */
int UTL_LowestBit(uint bits)
{
    int bit;

    bit = 0;
    if (bits != 0) {
        for (; ((bits >> bit) & 1) == 0; bit++) {
        }
    }
    return bit;
}
