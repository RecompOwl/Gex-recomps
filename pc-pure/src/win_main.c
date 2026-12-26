#include "gex.h"

#define GEX_WEB_PAGE "http://www.microsoft.com/games/gex/"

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
    PROCESS_INFORMATION processInfo;
    STARTUPINFOA startupInfo;

    memset(&startupInfo, 0, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);
    if (CreateProcessA(NULL, "write gex.wri", NULL, NULL, 0, 0, NULL, NULL, &startupInfo, &processInfo) == 0) {
        return MessageBoxA(NULL, szReadmeError, szWindowTitle, MB_ICONEXCLAMATION);
    }
    CloseHandle(processInfo.hThread);
    return CloseHandle(processInfo.hProcess);
}

/* 0x403030
   Menu "Gex on the web": looks up the program for .htm files in the registry and starts it with the address.
   bOnlyCheck = 1: only tells if there is one */
int WIN_OpenGexWebPage(int bOnlyCheck)
{
    HKEY hKey;
    DWORD type;
    DWORD cbData;
    char *percentOne;
    PROCESS_INFORMATION processInfo;
    STARTUPINFOA startupInfo;
    char data[256];
    char commandLine[256];

    /* Which program opens .htm files */
    cbData = sizeof(data);
    hKey = NULL;
    if (RegOpenKeyA(HKEY_CLASSES_ROOT, ".htm", &hKey) == ERROR_SUCCESS &&
        RegQueryValueExA(hKey, "", NULL, &type, (LPBYTE)data, &cbData) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        hKey = NULL;
        strcat(data, "\\shell\\open\\command");
        cbData = sizeof(data);
        if (RegOpenKeyA(HKEY_CLASSES_ROOT, data, &hKey) == ERROR_SUCCESS &&
            RegQueryValueExA(hKey, "", NULL, &type, (LPBYTE)data, &cbData) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            hKey = NULL;
            /* Put the web address where %1 is, or at the end */
            percentOne = strstr(data, "%1");
            if (percentOne == NULL) {
                strcpy(commandLine, data);
                strcat(commandLine, GEX_WEB_PAGE);
            }
            else {
                strncpy(commandLine, data, percentOne - data);
                strcpy(commandLine + (percentOne - data), GEX_WEB_PAGE);
                strcat(commandLine, percentOne + 2);
            }
            /* Only the question if it would work */
            if (bOnlyCheck != 0) {
                return 1;
            }
            /* Start the browser */
            memset(&startupInfo, 0, sizeof(startupInfo));
            startupInfo.cb = sizeof(startupInfo);
            if (CreateProcessA(NULL, commandLine, NULL, NULL, 0, 0, NULL, NULL, &startupInfo, &processInfo) != 0) {
                CloseHandle(processInfo.hThread);
                CloseHandle(processInfo.hProcess);
                return 1;
            }
        }
    }
    if (hKey != NULL) {
        RegCloseKey(hKey);
    }
    if (bOnlyCheck == 0) {
        MessageBoxA(hMainWindow, szErrNoBrowser, szWindowTitle, MB_ICONEXCLAMATION);
    }
    return 0;
}

/* F2, menu "New Game": ask, unless only a demo or a video runs. Not during a load scene and on the title */
static void WIN_NewGameCommand(void)
{
    if (bPlayingLoadScene != 0 || iPlayingLevel == LV_TITLE || bPlayerAutoWalk != 0) {
        return;
    }
    if (bPlayingDemo != 0) {
        bNewGameRequested = 1;
        WIN_ResumeGame();
    }
    else if (hAviWindow != NULL) {
        bNewGameRequested = 1;
        WIN_ResumeGame();
        WIN_StopAvi();
    }
    else {
        WIN_PauseGame();
        if (WIN_NewGameConfirm() != 0) {
            bNewGameRequested = 1;
            WIN_ResumeGame();
        }
    }
}

/* F3, Pause key, menu "Pause" */
static void WIN_TogglePause(void)
{
    if (bGameActive == 0) {
        WIN_ResumeGame();
    }
    else {
        WIN_PauseGame();
    }
}

/* 0x4032A0
   WM_COMMAND of the main window: runs a menu bar item. The deleted items "Show VRAM", "Show Debug Info", "Show
   Framerate" and "Show Functions" still work */
int WIN_HandleMenuBarItems(HWND hWnd, int msg, E_Menu commandId)
{
    switch (commandId) {
    case IDM_EXIT:
        PostMessageA(hWnd, WM_CLOSE, 0, 0);
        break;
    case IDM_SHOW_VRAM:
        if (bIsVramWndOpen == 0) {
            DEBUG_CreateVRAMWindow();
        }
        else {
            DEBUG_DestroyVRAMWindow();
        }
        break;
    case IDM_SHOW_DEBUG_INFO:
        /* Messages go to OutputDebugString */
        bDebuggerEnabled = bDebuggerEnabled == 0;
        CheckMenuItem(hMainMenu, IDM_SHOW_DEBUG_INFO, bDebuggerEnabled != 0 ? MF_CHECKED : MF_UNCHECKED);
        break;
    case IDM_NEW_GAME:
        WIN_NewGameCommand();
        break;
    case IDM_SHOW_FRAMERATE:
        nFramesPresented = 0;
        uLaunchTime = timeGetTime();
        bShowFps = bShowFps == 0;
        CheckMenuItem(hMainMenu, IDM_SHOW_FRAMERATE, bShowFps != 0 ? MF_CHECKED : MF_UNCHECKED);
        break;
    case IDM_SHOW_FUNCTIONS:
        /* Nothing reads this variable */
        iShowFunctions = 2;
        break;
    case IDM_DISPLAY_SETTINGS:
        WIN_ShowSettingsDialog(PAGE_DISPLAY);
        break;
    case IDM_SOUND_SETTINGS:
        WIN_ShowSettingsDialog(PAGE_SOUND);
        break;
    case IDM_CONTROLLER_SETTINGS:
        WIN_ShowSettingsDialog(PAGE_CONTROLLER);
        break;
    case IDM_KEYBOARD_SETTINGS:
        WIN_ShowSettingsDialog(PAGE_KEYBOARD);
        break;
    case IDM_HELP_CONTENTS:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTENTS, HELP_TOPIC_CONTENTS);
        break;
    case IDM_HELP_SEARCH:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_PARTIALKEY, (ULONG_PTR) "");
        break;
    case IDM_HELP_ON_HELP:
        WinHelpA(hMainWindow, NULL, HELP_HELPONHELP, 0);
        break;
    case IDM_PAUSE:
        WIN_TogglePause();
        break;
    case IDM_GEX_ON_WEB:
        WIN_OpenGexWebPage(0);
        break;
    case IDM_README:
        WIN_OpenReadme();
        break;
    case IDM_ABOUT:
        if (DialogBoxParamA(hAppInstance, MAKEINTRESOURCEA(IDD_ABOUT), hMainWindow, WIN_AboutDlgProc, 0) != 0) {
            DialogBoxParamA(hAppInstance, MAKEINTRESOURCEA(IDD_CREDITS), hMainWindow, WIN_CreditsDlgProc, 0);
        }
    }
    return 0;
}

/* 0x403590
   About box: version, product id; the third button opens the credits */
INT_PTR __stdcall WIN_AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CHAR format[128];
    CHAR productId[128];

    switch (msg) {
    case WM_DESTROY:
        WIN_FreeDlgLogo();
        break;
    case WM_INITDIALOG:
        hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_ABOUT), &hDlgLogoPalette);
        pfnOldDlgLogoProc =
            (WNDPROC)SetWindowLongPtrA(GetDlgItem(hDlg, IDC_ABOUT_LOGO), GWLP_WNDPROC, (LONG_PTR)WIN_AboutLogoWndProc);
        SetDlgItemTextA(hDlg, IDC_ABOUT_VERSION, "Version: 1.00");
        GetDlgItemTextA(hDlg, IDC_ABOUT_PRODUCT_ID, format, sizeof(format));
        wsprintfA(productId, format, szProductID);
        SetDlgItemTextA(hDlg, IDC_ABOUT_PRODUCT_ID, productId);
        return 1;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, 0);
        }
        if (LOWORD(wParam) == IDC_ABOUT_CREDITS) {
            EndDialog(hDlg, 1);
        }
        return 1;
    }
    return 0;
}

/* 0x4036F0
   Credits box: only a picture, stretched to the window */
INT_PTR __stdcall WIN_CreditsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HDC hdc;
    int oldMapMode;
    HPALETTE oldPalette;
    HDC dcImage;
    HGDIOBJ oldBitmap;
    RECT rect;
    BITMAP bitmap;
    PAINTSTRUCT paint;

    switch (msg) {
    case WM_INITDIALOG:
        /* The credits are one picture */
        hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_CREDITS), &hDlgLogoPalette);
        return 1;
    case WM_DESTROY:
        WIN_FreeDlgLogo();
        break;
    case WM_ACTIVATE:
        InvalidateRect(hWnd, NULL, 0);
        break;
    case WM_ERASEBKGND:
        InvalidateRect(hWnd, NULL, 0);
        return 1;
    case WM_PAINT:
        GetObjectA(hDlgLogoBitmap, sizeof(bitmap), &bitmap);
        GetClientRect(hWnd, &rect);
        hdc = BeginPaint(hWnd, &paint);
        oldMapMode = SetMapMode(hdc, MM_TEXT);
        oldPalette = SelectPalette(hdc, hDlgLogoPalette, 0);
        RealizePalette(hdc);
        dcImage = CreateCompatibleDC(hdc);
        oldBitmap = SelectObject(dcImage, hDlgLogoBitmap);
        /* Stretched to the size of the window */
        StretchBlt(hdc, 0, 0, rect.right, rect.bottom, dcImage, 0, 0, bitmap.bmWidth, bitmap.bmHeight, SRCCOPY);
        SelectObject(dcImage, oldBitmap);
        SelectObject(hdc, oldPalette);
        DeleteDC(dcImage);
        SetMapMode(hdc, oldMapMode);
        EndPaint(hWnd, &paint);
        break;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
            EndDialog(hWnd, 0);
        }
        return 1;
    case WM_QUERYNEWPALETTE:
        InvalidateRect(hWnd, NULL, 0);
        return 1;
    case WM_PALETTECHANGED:
        if ((HWND)wParam == hWnd) {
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
LRESULT __stdcall WIN_MainWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT paint;
    WINDOWPOS *pos;

    switch (msg) {
    case WM_DESTROY:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_QUIT, 0);
        WIN_KillGameThreads();
        WIN_SaveSettingsToRegistry();
        PostQuitMessage(0);
        hMainWindow = NULL;
        return 0;
    case WM_SIZE:
        iWindowClientW = LOWORD(lParam);
        iWindowClientH = HIWORD(lParam);
        WIN_PlaceAviWindow();
        break;
    case WM_SETFOCUS:
        if (hMainWindow == hWnd) {
            bInputActive = 1;
        }
        break;
    case WM_KILLFOCUS:
        if (hMainWindow != (HWND)wParam) {
            bInputActive = 0;
        }
        break;
    case WM_PAINT:
        BeginPaint(hWnd, &paint);
        if (hMainWindowDC != NULL && hMemoryDC != NULL && bChangingScreenMode == 0 && hAviWindow == NULL &&
            bGameActive == 0) {
            GFX_BlitToWindow();
        }
        EndPaint(hWnd, &paint);
        if (bGameActive == 0 && bChangingScreenMode == 0 && hAviWindow != NULL) {
            InvalidateRect(hAviWindow, NULL, 0);
        }
        return 1;
    case WM_CLOSE:
        if (WIN_ExitGameConfirm() == 0) {
            return 0;
        }
        bStartFullScreen = iScreenMode != SCM_WINDOW;
        GFX_SetScreenMode(SCM_WINDOW);
        DestroyWindow(hWnd);
        break;
    case WM_ERASEBKGND:
        if (hGameThread != NULL && GetActiveWindow() == hWnd) {
            return 1;
        }
        break;
    case WM_ACTIVATEAPP:
        if (wParam == 0) {
            WIN_PauseGame();
        }
        if (wParam != bAppActive) {
            SND_SetAppActive((int)wParam);
        }
        bAppActive = (int)wParam;
        break;
    case WM_SETCURSOR:
        if (iScreenMode == SCM_FULLSCREEN) {
            SetCursor(NULL);
            return 1;
        }
        break;
    case WM_WINDOWPOSCHANGING:
        if (iScreenMode == SCM_WINDOW && bChangingScreenMode == 0) {
            /* Keeps the picture at a multiple of 4 pixels */
            pos = (WINDOWPOS *)lParam;
            pos->x = ROUND_DOWN(pos->x + nWindowFrameWidth, 4) - nWindowFrameWidth;
            pos->cx = ROUND_UP(pos->cx - nWindowFrameWidth * 2, 4) + nWindowFrameWidth * 2;
            return 0;
        }
        break;
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_F1:
            WIN_PauseGame();
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTENTS, HELP_TOPIC_CONTENTS);
            return 0;
        case VK_F2:
            WIN_NewGameCommand();
            return 0;
        case VK_F3:
        case VK_PAUSE:
            WIN_TogglePause();
            return 0;
        case VK_F4:
            /* Fullscreen on / off; with menu bar while the game is paused */
            if (iScreenMode == SCM_FULLSCREEN) {
                GFX_SetScreenMode(SCM_WINDOW);
            }
            else if (iScreenMode == SCM_FULLSCREEN_MENU) {
                GFX_SetScreenMode(bGameActive == 0 ? SCM_WINDOW : SCM_FULLSCREEN);
            }
            else if (iScreenMode == SCM_WINDOW) {
                GFX_SetScreenMode(bGameActive == 0 ? SCM_FULLSCREEN_MENU : SCM_FULLSCREEN);
            }
            return 0;
        case VK_F5:
            /* Small window */
            GFX_ChangeResolution(SCREEN_WIDTH, PICTURE_HEIGHT);
            return 0;
        case VK_F6:
            /* Large window */
            GFX_ChangeResolution(SCREEN_WIDTH * 2, PICTURE_HEIGHT * 2);
            return 0;
        case VK_ESCAPE:
            /* On the password screen Esc goes back; else it ends the video or the game */
            if (bPassScreenDrawn == 0 || iPlayingLevel != LV_TITLE) {
                if (hAviWindow != NULL && bGameActive != 0) {
                    WIN_StopAvi();
                }
                else {
                    PostMessageA(hWnd, WM_CLOSE, 0, 0);
                }
            }
            else if (bGameActive == 0) {
                WIN_ResumeGame();
            }
            return 0;
        case VK_RETURN:
        case VK_SPACE:
            /* End the video */
            if (hAviWindow != NULL && bGameActive != 0) {
                WIN_StopAvi();
                return 0;
            }
        }
        break;
    case WM_KEYUP:
        /* Letters of the cheat codes */
        M1_CheatKeyTyped((char)wParam);
        break;
    case WM_CHAR:
        cQueuedKey = (char)wParam;
        break;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
        /* F10 does not open the menu */
        if (wParam == VK_F10) {
            return 0;
        }
        break;
    case WM_COMMAND:
        return WIN_HandleMenuBarItems(hWnd, msg, (E_Menu)wParam);
    case WM_SYSCOMMAND:
        /* No screen saver, no monitor standby */
        if (wParam == SC_SCREENSAVE || wParam == SC_MONITORPOWER) {
            return 0;
        }
        break;
    case WM_ENTERMENULOOP:
        WIN_PauseGame();
        bInputActive = 0;
        /* New Game off during loading scenes and on the title */
        EnableMenuItem(hMainMenu, IDM_NEW_GAME,
                       bPlayingLoadScene != 0 || iPlayingLevel == LV_TITLE ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(hMainMenu, IDM_GEX_ON_WEB, WIN_OpenGexWebPage(1) == 0 ? MF_GRAYED : MF_ENABLED);
        CheckMenuItem(hMainMenu, IDM_PAUSE, bGameActive == 0 ? MF_CHECKED : MF_UNCHECKED);
        return 0;
    case WM_EXITMENULOOP:
        if (hMainWindow == hWnd) {
            bInputActive = 1;
        }
        return 0;
    case WM_PALETTECHANGED:
        if (hMainWindow == (HWND)wParam) {
            return 0;
        }
        /* Fall through */
    case WM_QUERYNEWPALETTE:
        if (hMainWindowDC == NULL || hPalette == NULL || iVideoMode == ColorMode_RGB555 ||
            iVideoMode == ColorMode_RGB565) {
            return 0;
        }
        if (hAviWindow != NULL) {
            WIN_RealizeAviPalette();
            return 1;
        }
        SelectPalette(hMainWindowDC, hPalette, 0);
        RealizePalette(hMainWindowDC);
        if (bGameActive == 0) {
            InvalidateRect(hWnd, NULL, 1);
        }
        return 1;
    case MM_MCINOTIFY:
        if (wParam == MCI_NOTIFY_SUCCESSFUL || wParam == MCI_NOTIFY_FAILURE) {
            WIN_StopAvi();
        }
        return 0;
    case WM_GEX_HIDE_CURSOR:
        if (bInputActive != 0 && bGameActive != 0) {
            SetCursor(NULL);
        }
        return 0;
    case WM_GEX_PLAY_AVI:
        WIN_PlayAvi((char *)wParam, (int *)lParam);
        return 1;
    case WM_GEX_FULLSCREEN:
        GFX_SetScreenMode(SCM_FULLSCREEN);
        return 1;
    case WM_GEX_STOP_AVI:
        WIN_StopAvi();
        return 1;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

/* 0x404230
   Debug window with the emulated VRAM; can be dragged at any point */
LRESULT __stdcall DEBUG_VramWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rect;
    POINT point;
    PAINTSTRUCT paint;
    MINMAXINFO *minMax;

    switch (msg) {
    case WM_PAINT:
        BeginPaint(hWnd, &paint);
        EndPaint(hWnd, &paint);
        return 0;
    case WM_CLOSE:
        DEBUG_DestroyVRAMWindow();
        return 0;
    case WM_ERASEBKGND:
        if (bGameActive != 0) {
            return 1;
        }
        break;
    case WM_GETMINMAXINFO:
        rect.left = 0;
        rect.top = 0;
        rect.right = VRAM_WIDTH;
        rect.bottom = VRAM_HEIGHT;
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 0);
        /* At most the whole VRAM */
        minMax = (MINMAXINFO *)lParam;
        minMax->ptMaxSize.x = rect.right - rect.left;
        minMax->ptMaxSize.y = rect.bottom - rect.top;
        minMax->ptMaxTrackSize.x = rect.right - rect.left;
        minMax->ptMaxTrackSize.y = rect.bottom - rect.top;
        return 1;
    case WM_WINDOWPOSCHANGING:
        /* Snaps the picture to a multiple of 8 pixels */
        ((WINDOWPOS *)lParam)->x = ROUND_DOWN(((WINDOWPOS *)lParam)->x + 4, 8) - nWindowFrameWidth;
        return 0;
    case WM_NCHITTEST:
        GetClientRect(hVramWnd, &rect);
        point.x = LOWORD(lParam);
        point.y = HIWORD(lParam);
        ScreenToClient(hVramWnd, &point);
        if (PtInRect(&rect, point) != 0) {
            /* The window can be dragged anywhere */
            return HTCAPTION;
        }
        break;
    case WM_QUERYNEWPALETTE:
    case WM_PALETTECHANGED:
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

/* 0x404410
   Game thread: lets the window thread play a video */
void WIN_PostPlayAvi(char *file, int *pDone)
{
    bAviPlaying = 1;
    PostMessageA(hMainWindow, WM_GEX_PLAY_AVI, (WPARAM)file, (LPARAM)pDone);
}

/* 0x404440
   Game thread: lets the window thread stop the video */
void WIN_PostStopAvi(void)
{
    PostMessageA(hMainWindow, WM_GEX_STOP_AVI, 0, 0);
}

/* 0x404460
   60 Hz: stops a video that runs 2 seconds longer than its length */
void WIN_TickAviTimeout(void)
{
    if (hAviWindow != NULL && nAviTimeLeftMs != 0 && bAviPaused == 0) {
        nAviTimeLeftMs -= TIMER_TICK_MS;
        if (nAviTimeLeftMs <= 0) {
            nAviTimeLeftMs = 0;
            PostMessageA(hMainWindow, WM_GEX_STOP_AVI, 0, 0);
        }
    }
}

/* 0x4044B0
   Plays an AVI with MCI (avivideo) in a child window sized by GFX_GetOutputRect; *pDone set when it ends or
   fails */
void WIN_PlayAvi(char *file, int *pDone)
{
    MCIERROR err;
    RECT rect;
    MCI_DGV_OPEN_PARMS openParms;
    MCI_DGV_STATUS_PARMS statusParms;
    MCI_DGV_SET_PARMS setParms;
    MCI_GENERIC_PARMS realizeParms;
    MCI_DGV_WINDOW_PARMS windowParms;
    MCI_DGV_PLAY_PARMS playParms;

    bAviPlaying = 1;
    bAviPaused = 0;
    GFX_SetScreenMode(iScreenMode);
    /* Open it as a child of the game window */
    openParms.dwCallback = 0;
    openParms.wDeviceID = 0;
    openParms.lpstrDeviceType = "avivideo";
    openParms.lpstrElementName = file;
    openParms.lpstrAlias = NULL;
    openParms.dwStyle = WS_CHILD;
    openParms.hWndParent = hMainWindow;
    err = mciSendCommandA(0, MCI_OPEN, MCI_OPEN_ELEMENT | MCI_OPEN_TYPE | MCI_DGV_OPEN_WS | MCI_DGV_OPEN_PARENT,
                          (DWORD_PTR)&openParms);
    if (err == 0) {
        uAviDeviceId = openParms.wDeviceID;
        /* Window handle of the video */
        statusParms.dwItem = MCI_DGV_STATUS_HWND;
        err = mciSendCommandA(uAviDeviceId, MCI_STATUS, MCI_STATUS_ITEM, (DWORD_PTR)&statusParms);
    }
    if (err == 0) {
        hAviWindow = (HWND)statusParms.dwReturn;
        /* Times in milliseconds */
        setParms.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
        err = mciSendCommandA(uAviDeviceId, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD_PTR)&setParms);
    }
    if (err == 0) {
        statusParms.dwItem = MCI_STATUS_LENGTH;
        err = mciSendCommandA(uAviDeviceId, MCI_STATUS, MCI_STATUS_ITEM, (DWORD_PTR)&statusParms);
    }
    if (err == 0) {
        /* WIN_TickAviTimeout ends the video 2 seconds after its length */
        nAviTimeLeftMs = (int)statusParms.dwReturn + 2000;
        err = mciSendCommandA(uAviDeviceId, MCI_REALIZE, MCI_DGV_REALIZE_NORM, (DWORD_PTR)&realizeParms);
    }
    if (err == 0) {
        GFX_GetOutputRect(&rect);
        MoveWindow(hAviWindow, rect.left, rect.top, rect.right, rect.bottom, 0);
        windowParms.dwCallback = 0;
        windowParms.hWnd = NULL;
        windowParms.nCmdShow = SW_SHOW;
        windowParms.lpstrText = NULL;
        err = mciSendCommandA(uAviDeviceId, MCI_WINDOW, MCI_DGV_WINDOW_STATE, (DWORD_PTR)&windowParms);
    }
    if (err == 0) {
        /* The window gets MM_MCINOTIFY at the end */
        playParms.dwCallback = (DWORD_PTR)hMainWindow;
        playParms.dwFrom = 0;
        playParms.dwTo = 0;
        err = mciSendCommandA(uAviDeviceId, MCI_PLAY, MCI_NOTIFY | MCI_MCIAVI_PLAY_WINDOW, (DWORD_PTR)&playParms);
    }
    if (err == 0) {
        pAviDone = pDone;
        if (GetForegroundWindow() != hMainWindow) {
            WIN_PauseGame();
        }
        return;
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

    GetCurrentDirectoryA(sizeof(directory), directory);
    mciGetErrorStringA(err, message, sizeof(message));
    ERR_SpawnErrorBox(ERB_MESSAGE, "AVI ERROR: %s %s", message, directory);
}

/* 0x404710
   Closes the AVI device and window, restores palette and screen mode, sets *pAviDone */
void WIN_StopAvi(void)
{
    MCIERROR err;
    RECT rect;
    MCI_GENERIC_PARMS closeParms;
    HWND hOldAvi;

    if (hAviWindow != NULL) {
        while (bChangingScreenMode != 0) {
            Sleep(0);
        }
        ShowWindow(hAviWindow, SW_HIDE);
        GetClientRect(hMainWindow, &rect);
        /* Black window */
        BitBlt(hMainWindowDC, 0, 0, rect.right, rect.bottom, hMainWindowDC, 0, 0, BLACKNESS);
        if (iScreenMode != SCM_WINDOW) {
            pDirectDraw->lpVtbl->SetCooperativeLevel(pDirectDraw, hMainWindow,
                                                     DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE);
        }
        err = mciSendCommandA(uAviDeviceId, MCI_CLOSE, MCI_WAIT, (DWORD_PTR)&closeParms);
        hOldAvi = hAviWindow;
        uAviDeviceId = 0;
        hAviWindow = NULL;
        if (iScreenMode != SCM_WINDOW) {
            pDirectDraw->lpVtbl->SetCooperativeLevel(pDirectDraw, hMainWindow, DDSCL_NORMAL);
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
    MCI_GENERIC_PARMS pauseParms;

    if (hAviWindow != NULL) {
        err = mciSendCommandA(uAviDeviceId, MCI_PAUSE, MCI_WAIT, (DWORD_PTR)&pauseParms);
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
    int nTries;
    RECT rect;
    MCI_DGV_STATUS_PARMS statusParms;
    MCI_DGV_RECT_PARMS putParms;
    MCI_GENERIC_PARMS resumeParms;

    if (hAviWindow != NULL && bAviPaused != 0) {
        /* Position of the window */
        GFX_GetOutputRect(&rect);
        putParms.dwCallback = 0;
        putParms.rc = rect;
        err =
            mciSendCommandA(uAviDeviceId, MCI_PUT, MCI_DGV_PUT_WINDOW | MCI_DGV_RECT | MCI_WAIT, (DWORD_PTR)&putParms);
        /* Try for 5 seconds until it is not paused any more */
        for (nTries = 0; nTries < 20; nTries++) {
            if (err != 0) {
                break;
            }
            mciSendCommandA(uAviDeviceId, MCI_RESUME, 0, (DWORD_PTR)&resumeParms);
            memset(&statusParms, 0, sizeof(statusParms));
            statusParms.dwItem = MCI_STATUS_MODE;
            err = mciSendCommandA(uAviDeviceId, MCI_STATUS, MCI_STATUS_ITEM | MCI_WAIT, (DWORD_PTR)&statusParms);
            if (statusParms.dwReturn != MCI_MODE_PAUSE) {
                break;
            }
            Sleep(250);
        }
        if (nTries == 20) {
            WIN_StopAvi();
        }
        if (err != 0) {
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
    RECT rect;

    if (hAviWindow != NULL && iScreenMode == SCM_WINDOW && bChangingScreenMode == 0) {
        GFX_GetOutputRect(&rect);
        MoveWindow(hAviWindow, rect.left, rect.top, rect.right, rect.bottom, 0);
    }
}

/* 0x404A80
   MCI realize of the AVI palette (8-bit desktop) */
void WIN_RealizeAviPalette(void)
{
    MCI_GENERIC_PARMS realizeParms;

    if (iVideoMode <= ColorMode_Palette8) {
        mciSendCommandA(uAviDeviceId, MCI_REALIZE, MCI_DGV_REALIZE_NORM, (DWORD_PTR)&realizeParms);
    }
}

/* 0x404AB0
   60 Hz multimedia timer: counts uVblankCount, updates the FPS text once a second, polls the joystick buttons
   while the Controller page is open and watches the length of a video */
void __stdcall WIN_VblankTimerProc(UINT uTimerID, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2)
{
    JOYINFOEX joyInfo;

    nFpsTicks++;
    uVblankCount++;
    if (bShowFps != 0 && nFpsTicks >= 60) {
        /* Frames of the last second */
        nFpsTextLen = wsprintfA(szFpsText, szFormatFps, nFramesPresented);
        nFramesPresented = 0;
        nFpsTicks = 0;
    }
    if (hJoyPollWindow != NULL && iDlgJoystickId != NO_JOYSTICK) {
        nJoyPollTicks++;
        if (nJoyPollTicks >= 10) {
            /* Controller page open: look for a joystick button 6 times a second */
            nJoyPollTicks = 0;
            memset(&joyInfo, 0, sizeof(joyInfo));
            joyInfo.dwSize = sizeof(joyInfo);
            joyInfo.dwFlags = JOY_RETURNBUTTONS;
            joyGetPosEx(iDlgJoystickId, &joyInfo);
            if (joyInfo.dwButtons != 0) {
                PostMessageA(hJoyPollWindow, WM_GEX_JOY_BUTTON, UTL_LowestBit(joyInfo.dwButtons) + 1, 0);
            }
        }
    }
    if (hAviWindow != NULL) {
        WIN_TickAviTimeout();
    }
}

/* 0x404BA0
   Pad bits (PSP_*) of keyboard and joystick. Also sets cLastKey (typed character or arrow key) */
int WIN_PollKeyboardAndJoystick(int nPad)
{
    static const int aKeyPadBits[NUM_KEY_BINDINGS] = {PSP_UP,    PSP_DOWN,   PSP_LEFT,   PSP_RIGHT,
                                                      PSP_CROSS, PSP_CIRCLE, PSP_SQUARE, PSP_L1};
    /* The tongue button also counts as "select", the X (stop) button of the 3DO pad */
    static const int aJoyPadBits[NUM_JOY_BINDINGS] = {PSP_CROSS, PSP_CIRCLE, PSP_SQUARE | PSP_SELECT, PSP_L1};
    int pad;
    int i;
    JOYINFOEX joyInfo;

    pad = 0;
    /* Game window has no focus, or its menu bar is open */
    if (bInputActive == 0) {
        return 0;
    }
    cLastKey = cQueuedKey;
    if (cQueuedKey != 0) {
        cQueuedKey = 0;
    }
    else if (KEY_WAS_PRESSED(VK_LEFT)) {
        /* No character typed: arrow keys */
        cLastKey = VK_LEFT;
    }
    else if (KEY_WAS_PRESSED(VK_RIGHT)) {
        cLastKey = VK_RIGHT;
    }
    else if (KEY_WAS_PRESSED(VK_UP)) {
        cLastKey = VK_UP;
    }
    else if (KEY_WAS_PRESSED(VK_DOWN)) {
        cLastKey = VK_DOWN;
    }
    /* No pad while a password is typed, so letters do not move the menu */
    if (bTypingPassword == 0) {
        for (i = 0; i < NUM_KEY_BINDINGS; i++) {
            if (KEY_IS_DOWN(LOBYTE(aKeyBindings[i].kb_uKey))) {
                pad += aKeyPadBits[i];
            }
        }
    }
    /* Bug in the game: added, not combined with |. The same direction or button on keyboard and joystick together
       gives another one: up + up = right */
    if (iJoystickId != -1) {
        memset(&joyInfo, 0, sizeof(joyInfo));
        joyInfo.dwSize = sizeof(joyInfo);
        joyInfo.dwFlags = JOY_RETURNX | JOY_RETURNY | JOY_RETURNBUTTONS;
        joyGetPosEx(iJoystickId, &joyInfo);
        for (i = 0; i < NUM_JOY_BINDINGS; i++) {
            if ((joyInfo.dwButtons & aJoyBindings[i].kb_uKey) != 0) {
                pad += aJoyPadBits[i];
            }
        }
        if (joyInfo.dwYpos < nJoyCenterY - nJoyDeadZoneY) {
            pad += PSP_UP;
        }
        if (joyInfo.dwYpos > nJoyCenterY + nJoyDeadZoneY) {
            pad += PSP_DOWN;
        }
        if (joyInfo.dwXpos < nJoyCenterX - nJoyDeadZoneX) {
            pad += PSP_LEFT;
        }
        if (joyInfo.dwXpos > nJoyCenterX + nJoyDeadZoneX) {
            pad += PSP_RIGHT;
        }
    }
    return pad;
}

/* 0x404E00
   Loads string uID from the exe and keeps it in acResStrings */
char *WIN_GetResourceString(uint uID)
{
    char *text;
    int size;

    text = pResStringCursor;
    LoadStringA(hAppInstance, uID, text, nResStringSpace);
    size = (int)strlen(text) + 1;
    pResStringCursor += size;
    nResStringSpace -= size;
    return text;
}

/* 0x404E40
   Loads the menu and message texts from the string table of the exe */
void WIN_LoadGameStrings(void)
{
    pResStringCursor = acResStrings;
    nResStringSpace = sizeof(acResStrings);
    pszUpDown = WIN_GetResourceString(IDS_UP_DOWN);
    pszEnterPassword = WIN_GetResourceString(IDS_ENTER_PASSWORD);
    pszEnter = WIN_GetResourceString(IDS_ENTER);
    pszUsePassword = WIN_GetResourceString(IDS_USE_PASSWORD);
    pszEsc = WIN_GetResourceString(IDS_ESC);
    pszCancel = WIN_GetResourceString(IDS_CANCEL);
    pszWRONG = WIN_GetResourceString(IDS_WRONG);
    pszStart = WIN_GetResourceString(IDS_START);
    pszPassword = WIN_GetResourceString(IDS_PASSWORD);
    pszExit = WIN_GetResourceString(IDS_EXIT);
    pszDemo = WIN_GetResourceString(IDS_DEMO);
    pszPressJump = WIN_GetResourceString(IDS_PRESS_JUMP);
    pszGuideTurnOnTV = WIN_GetResourceString(IDS_GUIDE_TURN_ON_TV);
    pszGuideControls = WIN_GetResourceString(IDS_GUIDE_CONTROLS);
    pszGuideEnterLevel = WIN_GetResourceString(IDS_GUIDE_ENTER_LEVEL);
    pszPressAnyKey = WIN_GetResourceString(IDS_PRESS_ANY_KEY);
    pszExitConfirmation = WIN_GetResourceString(IDS_EXIT_CONFIRMATION);
    pszRestartConfirmation = WIN_GetResourceString(IDS_RESTART_CONFIRMATION);
}

/* 0x404F70
   "Exit": sends WM_CLOSE to the game window */
void WIN_RequestClose(void)
{
    PostMessageA(hMainWindow, WM_CLOSE, 0, 0);
}

/* Waits until a thread has ended. After 2 seconds it is killed */
static void WIN_EndThread(HANDLE *phThread, char *killedMessage)
{
    DWORD tStart;
    DWORD exitCode;

    tStart = GetTickCount();
    while (GetExitCodeThread(*phThread, &exitCode) != 0 && exitCode == STILL_ACTIVE) {
        Sleep(0);
        if (GetTickCount() - tStart > 2000) {
            TerminateThread(*phThread, 0);
            OutputDebugStringA(killedMessage);
        }
    }
    CloseHandle(*phThread);
    *phThread = NULL;
}

/* 0x404F90
   Ends the sound and game threads */
void WIN_KillGameThreads(void)
{
    WIN_StopAvi();
    if (hSoundThread != NULL) {
        bStreamThreadQuit = 1;
        WIN_EndThread(&hSoundThread, "Ended MusicThread by termination\n");
    }
    if (hGameThread != NULL) {
        bQuitGame = 2;
        WIN_EndThread(&hGameThread, "Ended GameThread by termination\n");
    }
}

/* 0x4050E0
   Thread proc: waits for startup, then runs GAME_Main */
uint __stdcall WIN_GameThreadProc(LPVOID lpThreadParameter)
{
    while (bGameActive == 0 && bQuitGame == 0) {
        Sleep(0);
    }
    return GAME_Main(bJoystickRequested);
}

/* 0x405120
   30 frames per second. 0 = this frame is late, do not draw it */
BOOL WIN_FrameLimiter(void)
{
    DWORD now;
    int late;

    now = timeGetTime();
    if (uNextFrameTime == 0) {
        uNextFrameTime = now;
        return 1;
    }
    uNextFrameTime += FRAME_TIME_MS;
    late = now - uNextFrameTime;
    /* More than 10 frames late: start counting again */
    if (late > 332) {
        uNextFrameTime = now;
        return 1;
    }
    /* More than one frame late: skip drawing */
    if (late >= 0) {
        return late < FRAME_TIME_MS;
    }
    /* Too early: wait */
    while ((int)now < (int)uNextFrameTime) {
        Sleep(0);
        now = timeGetTime();
    }
    return 1;
}

/* 0x4051A0
   Draws the window again when Windows asks for it while the game waits */
void WIN_RepaintIfNeeded(void)
{
    if (GetUpdateRect(hMainWindow, NULL, 0) != 0) {
        UpdateWindow(hMainWindow);
        GFX_DrawBanner();
        GFX_BlitToWindow();
    }
}

/* The user must be able to reach the menu bar */
static void WIN_ShowMenuInFullscreen(void)
{
    if (iScreenMode == SCM_FULLSCREEN) {
        GFX_SetScreenMode(SCM_FULLSCREEN_MENU);
    }
}

/* 0x4051D0
   Pauses game, sound and video; leaves fullscreen without menu */
void WIN_PauseGame(void)
{
    if (bGameActive == 0 || bShowingErrorBox != 0) {
        return;
    }
    if (hAviWindow != NULL) {
        WIN_PauseAvi();
    }
    else if (GAME_RequestPause() != 0) {
        SND_PauseStreamThread();
    }
    else {
        return;
    }
    WIN_ShowMenuInFullscreen();
    bGameActive = 0;
}

/* 0x405240
   Ends the pause: sound, video or game go on. (Was RestartGame, but nothing is restarted) */
void WIN_ResumeGame(void)
{
    if (bGameActive != 0) {
        return;
    }
    if (hAviWindow != NULL) {
        /* Paused during a video */
        if (iScreenMode == SCM_FULLSCREEN_MENU) {
            GFX_SetScreenMode(SCM_FULLSCREEN);
        }
        WIN_ResumeAvi();
    }
    else {
        GFX_FillFrameBlack();
        if (iScreenMode == SCM_FULLSCREEN_MENU) {
            GFX_SetScreenMode(SCM_FULLSCREEN);
        }
        SND_ResumeStreamThread();
        GAME_ClearPause();
    }
    bGameActive = 1;
}

/* 0x4052D0
   "Really exit?" box (pauses, leaves fullscreen); 1 = OK */
int WIN_ExitGameConfirm(void)
{
    WIN_PauseGame();
    WIN_ShowMenuInFullscreen();
    return MessageBoxA(hMainWindow, pszExitConfirmation, szSoundErrorTitle, MB_OKCANCEL | MB_ICONEXCLAMATION) == IDOK;
}

/* 0x405310
   "Really restart?" box (pauses, leaves fullscreen); 1 = OK */
int WIN_NewGameConfirm(void)
{
    WIN_PauseGame();
    WIN_ShowMenuInFullscreen();
    return MessageBoxA(hMainWindow, pszRestartConfirmation, szSoundErrorTitle, MB_OKCANCEL | MB_ICONEXCLAMATION) ==
           IDOK;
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

/* Copies a picture to the frame. The colour of its first pixel is transparent */
static void GFX_CopyKeyedImage(ushort *dest, ushort *image, int width, int height)
{
    int x;
    int y;
    ushort pixel;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            pixel = image[y * width + x];
            if (pixel != image[0]) {
                dest[y * VRAM_WIDTH + x] = pixel;
            }
        }
    }
}

/* 0x4053A0
   Pause picture: saves the frame, darkens the copy and puts the big PAUSED picture in its middle */
void GFX_DrawPauseOverlay(void)
{
    int x;
    int y;
    ushort *line;

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        memcpy(SAVED_FRAME_LINE(y), FRAME_LINE(y), SCREEN_WIDTH * sizeof(ushort));
    }
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        line = SAVED_FRAME_LINE(y);
        for (x = 0; x < SCREEN_WIDTH; x++) {
            line[x] = RGB555_HALF(line[x]);
        }
    }
    GFX_CopyKeyedImage(SAVED_FRAME_LINE((SCREEN_HEIGHT - PAUSED_IMAGE_HEIGHT) / 2) +
                           (SCREEN_WIDTH - PAUSED_IMAGE_WIDTH) / 2,
                       aPausedImage, PAUSED_IMAGE_WIDTH, PAUSED_IMAGE_HEIGHT);
}

/* 0x405450
   Black screen with the "loading" picture in the middle */
void GFX_DrawBanner(void)
{
    GFX_FillFrameBlack();
    GFX_CopyKeyedImage(FRAME_LINE((SCREEN_HEIGHT - BANNER_IMAGE_HEIGHT) / 2) + (SCREEN_WIDTH - BANNER_IMAGE_WIDTH) / 2,
                       aBannerImage, BANNER_IMAGE_WIDTH, BANNER_IMAGE_HEIGHT);
}

/* 0x4054C0
   Leaves fullscreen and gives the window a client area of width x height, centred on the desktop */
void GFX_ChangeResolution(int width, int height)
{
    int w;
    int h;
    RECT rect;
    WINDOWPLACEMENT placement;

    if (iScreenMode != SCM_WINDOW) {
        GFX_SetScreenMode(SCM_WINDOW);
    }
    rect.left = 0;
    rect.top = 0;
    rect.right = width;
    rect.bottom = height;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 1);
    w = rect.right - rect.left;
    h = rect.bottom - rect.top;
    memset(&placement, 0, sizeof(placement));
    placement.length = sizeof(placement);
    GetWindowPlacement(hMainWindow, &placement);
    placement.rcNormalPosition.left = ROUND_DOWN((GetSystemMetrics(SM_CXSCREEN) - w) / 2 + 2, 4) - nWindowFrameWidth;
    placement.rcNormalPosition.top = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    placement.rcNormalPosition.right = w + placement.rcNormalPosition.left;
    placement.rcNormalPosition.bottom = h + placement.rcNormalPosition.top;
    placement.showCmd = SW_SHOWNORMAL;
    SetWindowPlacement(hMainWindow, &placement);
}

/* 0x4055B0
   HPALETTE from a DIB colour table */
HPALETTE WIN_CreateDibPalette(BITMAPINFOHEADER *header, int *pnColors)
{
    HGLOBAL hMem;
    LOGPALETTE *palette;
    RGBQUAD *colors;
    HPALETTE hPal;
    int i;

    hPal = NULL;
    /* No palette above 8 bits per pixel */
    if (header->biBitCount <= 8) {
        *pnColors = 1 << header->biBitCount;
    }
    else {
        *pnColors = 0;
    }
    if (*pnColors != 0) {
        hMem = GlobalAlloc(GHND, sizeof(LOGPALETTE) + *pnColors * sizeof(PALETTEENTRY));
        palette = GlobalLock(hMem);
        palette->palVersion = 0x300;
        palette->palNumEntries = (WORD)*pnColors;
        colors = (RGBQUAD *)(header + 1);
        for (i = 0; i < *pnColors; i++) {
            palette->palPalEntry[i].peRed = colors[i].rgbRed;
            palette->palPalEntry[i].peGreen = colors[i].rgbGreen;
            palette->palPalEntry[i].peBlue = colors[i].rgbBlue;
            palette->palPalEntry[i].peFlags = 0;
        }
        hPal = CreatePalette(palette);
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
    BITMAPINFOHEADER *header;
    HDC hdc;
    HPALETTE hPal;
    HBITMAP hBitmap;
    int nColors;

    hBitmap = NULL;
    hResInfo = FindResourceA(hModule, lpName, (LPCSTR)RT_BITMAP);
    if (hResInfo != NULL) {
        hResData = LoadResource(hModule, hResInfo);
        header = LockResource(hResData);
        hdc = GetDC(NULL);
        hPal = WIN_CreateDibPalette(header, &nColors);
        *pPalette = hPal;
        if (hPal != NULL) {
            SelectPalette(hdc, hPal, 0);
            RealizePalette(hdc);
        }
        /* The pixels follow the header and the colour table */
        hBitmap = CreateDIBitmap(hdc, header, CBM_INIT, (byte *)header + header->biSize + nColors * sizeof(RGBQUAD),
                                 (BITMAPINFO *)header, DIB_RGB_COLORS);
        ReleaseDC(NULL, hdc);
        FreeResource(hResData);
    }
    return hBitmap;
}

/* 0x405700
   Opens the "Debug Vram" window: the whole video memory */
int DEBUG_CreateVRAMWindow(void)
{
    int x;
    DWORD style;
    RECT rect;

    rect.left = 0;
    rect.top = 0;
    rect.right = VRAM_WIDTH;
    rect.bottom = VRAM_HEIGHT;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 0);
    if (GetSystemMetrics(SM_CXSCREEN) <= VRAM_WIDTH) {
        x = -nWindowFrameWidth;
    }
    else {
        x = (GetSystemMetrics(SM_CXSCREEN) - VRAM_WIDTH) / 2;
    }
    style = WS_OVERLAPPEDWINDOW;
    if (bIsVramWndOpen == 0) {
        style |= WS_POPUP | WS_CHILD | WS_MINIMIZE | WS_VISIBLE;
    }
    hVramWnd = CreateWindowExA(0, "Debug Vram", "Debug Vram", style, x, 384, rect.right - rect.left,
                               rect.bottom - rect.top, NULL, NULL, hAppInstance, NULL);
    ShowWindow(hVramWnd, SW_SHOWDEFAULT);
    UpdateWindow(hVramWnd);
    hVramWndDC = GetDC(hVramWnd);
    SetStretchBltMode(hVramWndDC, COLORONCOLOR);
    bIsVramWndOpen = 1;
    return CheckMenuItem(hMainMenu, IDM_SHOW_VRAM, MF_CHECKED);
}

/* 0x405810
   Closes the "Debug Vram" window */
int DEBUG_DestroyVRAMWindow(void)
{
    DWORD oldState;

    oldState = 0;
    if (bIsVramWndOpen != 0) {
        DestroyWindow(hVramWnd);
        oldState = CheckMenuItem(hMainMenu, IDM_SHOW_VRAM, MF_UNCHECKED);
        hVramWnd = NULL;
        bIsVramWndOpen = 0;
    }
    return oldState;
}

/* 0x405850
   Picture of the dialogs, drawn with a transparent colour (that of its top left pixel) */
LRESULT __stdcall WIN_AboutLogoWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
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
    BITMAP bitmap;
    PAINTSTRUCT paint;

    switch (msg) {
    case WM_ACTIVATE:
    case WM_ERASEBKGND:
        InvalidateRect(hWnd, NULL, 0);
        return 0;
    case WM_PALETTECHANGED:
        if ((HWND)wParam == hWnd) {
            return 0;
        }
        InvalidateRect(hWnd, NULL, 0);
        return 1;
    case WM_QUERYNEWPALETTE:
        InvalidateRect(hWnd, NULL, 0);
        return 1;
    case WM_PAINT:
        hdc = BeginPaint(hWnd, &paint);
        if (GetObjectA(hDlgLogoBitmap, sizeof(bitmap), &bitmap) != 0) {
            oldMapMode = SetMapMode(hdc, MM_TEXT);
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
            SetBkColor(dcImage, GetPixel(dcImage, 0, 0));
            /* dcBack = window behind the picture, dcFront = picture */
            BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, hdc, 0, 0, SRCCOPY);
            BitBlt(dcFront, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, SRCCOPY);
            /* Mask: 1 where the picture is transparent; dcInvMask is the opposite */
            BitBlt(dcMask, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, SRCCOPY);
            BitBlt(dcInvMask, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcImage, 0, 0, NOTSRCCOPY);
            /* Cut the picture out of the background, the background out of the picture */
            BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcMask, 0, 0, SRCAND);
            BitBlt(dcFront, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcInvMask, 0, 0, SRCAND);
            /* Put both together */
            BitBlt(dcBack, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcFront, 0, 0, SRCPAINT);
            SelectPalette(hdc, hDlgLogoPalette, 1);
            RealizePalette(hdc);
            BitBlt(hdc, 0, 0, bitmap.bmWidth, bitmap.bmHeight, dcBack, 0, 0, SRCCOPY);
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
        EndPaint(hWnd, &paint);
        return 0;
    }
    return CallWindowProcA(pfnOldDlgLogoProc, hWnd, msg, wParam, lParam);
}

/* 0x405BF0
   Program entry: strings, registry, launcher check, windows, threads, message loop */
int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, char *lpCmdLine, int nShowCmd)
{
    HWND hOtherWnd;
    HKEY hKey;
    WNDCLASSA vramClass;
    WNDCLASSA mainClass;
    MSG msg;
    WINDOWPLACEMENT placement;
    int length;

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
    LoadStringA(hAppInstance, IDS_WINDOW_TITLE, szWindowTitle, 128);
    LoadStringA(hAppInstance, IDS_WINDOW_CLASS, szWindowClass, 128);
    /* Help file: current directory + name from the resources */
    GetCurrentDirectoryA(MAX_PATH, szHelpFilePath);
    length = (int)strlen(szHelpFilePath);
    if (szHelpFilePath[length - 1] != '\\') {
        szHelpFilePath[length] = '\\';
        length++;
        szHelpFilePath[length] = '\0';
    }
    LoadStringA(hAppInstance, IDS_HELP_FILE, szHelpFilePath + length, MAX_PATH - length);
    LoadStringA(hAppInstance, IDS_60HZ_TIMER_ERROR, sz60HzTimerErr, 128);
    LoadStringA(hAppInstance, IDS_UNUSED_12, szUnusedString12, 128);
    LoadStringA(hAppInstance, IDS_DIRECTDRAW_REQUIRED, szDirectDrawRequired, 128);
    LoadStringA(hAppInstance, IDS_NO_MEMORY, szErrMsgBuffer, 128);
    LoadStringA(hAppInstance, IDS_FILE_ERROR, szErrGexCouldNotOpenFile, 128);
    LoadStringA(hAppInstance, IDS_NO_BROWSER, szErrNoBrowser, 128);
    LoadStringA(hAppInstance, IDS_README_ERROR, szReadmeError, 128);
    LoadStringA(hAppInstance, IDS_RUN_LOADER, szRunLOADERErr, 128);
    LoadStringA(hAppInstance, IDS_SOUND_DEVICE_IN_USE, szSoundDeviceInUse, 256);
    LoadStringA(hAppInstance, IDS_DISPLAY_PAGE, szDisplayPageTitle, 32);
    LoadStringA(hAppInstance, IDS_SOUND_PAGE, szSoundPageTitle, 32);
    LoadStringA(hAppInstance, IDS_CONTROLLER_PAGE, szControllerPageTitle, 32);
    LoadStringA(hAppInstance, IDS_KEYBOARD_PAGE, szKeyboardPageTitle, 32);
    LoadStringA(hAppInstance, IDS_OPTIONS_TITLE, szOptionsTitle, 32);
    LoadStringA(hAppInstance, IDS_BUTTON_NAME, szButtonNameFormat, 32);

    bIsWinNT = IS_WINDOWS_NT();
    WIN_LoadSettingsFromRegistry();

    /* Already running: bring that window to the front and quit */
    hOtherWnd = FindWindowA(szWindowClass, szWindowTitle);
    if (hOtherWnd != NULL) {
        placement.length = sizeof(placement);
        GetWindowPlacement(hOtherWnd, &placement);
        SetForegroundWindow(hOtherWnd);
        if (placement.showCmd == SW_SHOWMINIMIZED) {
            ShowWindow(hOtherWnd, SW_RESTORE);
        }
        return 0;
    }

    /* The launcher must pass this text; its first character is not compared */
    if (strlen(lpCmdLine) != LAUNCHER_ARG_LENGTH || strcmp(lpCmdLine + 1, szLauncherCmdlineArg + 1) != 0) {
        ERR_SpawnErrorBox(ERB_FATAL, szRunLOADERErr);
        GAME_Exit();
    }
    if (lpCmdLine[0] == LAUNCHER_USE_JOYSTICK) {
        bJoystickRequested = 1;
    }

    /* Screen saver low-power and power-off are switched off while the game runs */
    if (RegOpenKeyA(HKEY_CURRENT_USER, "Control Panel\\desktop", &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, "ScreenSaveLowPowerActive", NULL, NULL, (LPBYTE)szSavedLowPowerActive,
                         &nPowerSettingSize);
        RegQueryValueExA(hKey, "ScreenSavePowerOffActive", NULL, NULL, (LPBYTE)szSavedPowerOffActive,
                         &nPowerSettingSize);
        RegSetValueExA(hKey, "ScreenSaveLowPowerActive", 0, REG_SZ, (BYTE *)"0", nPowerSettingSize);
        RegSetValueExA(hKey, "ScreenSavePowerOffActive", 0, REG_SZ, (BYTE *)"0", nPowerSettingSize);
        RegFlushKey(HKEY_CURRENT_USER);
        RegCloseKey(hKey);
        bPowerSettingsChanged = 1;
    }
    /* Remember the screen saver, then switch it off */
    SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0, &bSavedScreenSaverOn, 0);
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 0, NULL, SPIF_SENDCHANGE);

    vramClass.style = CS_VREDRAW | CS_HREDRAW | CS_OWNDC | CS_BYTEALIGNCLIENT;
    vramClass.lpfnWndProc = DEBUG_VramWindowProc;
    vramClass.cbClsExtra = 0;
    vramClass.cbWndExtra = 0;
    vramClass.hInstance = hAppInstance;
    vramClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    vramClass.hIcon = LoadIconA(hAppInstance, MAKEINTRESOURCEA(IDI_GEX));
    vramClass.lpszMenuName = NULL;
    vramClass.lpszClassName = "Debug Vram";
    vramClass.hbrBackground = GetStockObject(BLACK_BRUSH);
    if (RegisterClassA(&vramClass) == 0) {
        GAME_Exit();
    }

    mainClass.style = CS_VREDRAW | CS_HREDRAW | CS_OWNDC | CS_BYTEALIGNCLIENT;
    mainClass.lpfnWndProc = WIN_MainWindowProc;
    mainClass.cbClsExtra = 0;
    mainClass.cbWndExtra = 0;
    mainClass.hInstance = hAppInstance;
    mainClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    mainClass.hIcon = LoadIconA(hAppInstance, MAKEINTRESOURCEA(IDI_GEX));
    mainClass.lpszMenuName = MAKEINTRESOURCEA(IDR_MAIN_MENU);
    mainClass.lpszClassName = szWindowClass;
    mainClass.hbrBackground = GetStockObject(BLACK_BRUSH);
    if (RegisterClassA(&mainClass) == 0) {
        GAME_Exit();
    }

    if (bIsVramWndOpen != 0) {
        DEBUG_CreateVRAMWindow();
    }
    /* Size and place from the registry */
    hMainWindow = CreateWindowExA(0, szWindowClass, szWindowTitle, WS_OVERLAPPEDWINDOW, iWindowLeft, iWindowTop,
                                  iWindowClientW, iWindowClientH, NULL, NULL, hAppInstance, NULL);
    ShowWindow(hMainWindow, SW_SHOWDEFAULT);
    UpdateWindow(hMainWindow);
    hMainMenu = GetMenu(hMainWindow);
    if (GFX_MakeDirectDrawInterface() == 0) {
        ERR_SpawnErrorBox(ERB_FATAL, szDirectDrawRequired);
        GAME_Exit();
    }
    GFX_CreateDisplayBuffers();
    nFramesPresented = 0;
    uLaunchTime = timeGetTime();
    bShowFps = 1;
    /* The debug menu items are deleted here; their commands still work */
    DeleteMenu(hMainMenu, IDM_HELP_SEARCH, MF_BYCOMMAND);
    DeleteMenu(hMainMenu, IDM_SHOW_FUNCTIONS, MF_BYCOMMAND);
    DeleteMenu(hMainMenu, IDM_SHOW_DEBUG_INFO, MF_BYCOMMAND);
    DeleteMenu(hMainMenu, IDM_SHOW_VRAM, MF_BYCOMMAND);
    DeleteMenu(hMainMenu, IDM_SHOW_FRAMERATE, MF_BYCOMMAND);
    bShowFps = 0;
    SND_LoadSfxFile();
    InitializeCriticalSection(&csUnused);

    WIN_FindJoystick();
    if (bJoystickPresent == 0) {
        iJoystickId = NO_JOYSTICK;
    }
    else if (bJoystickRequested != 0) {
        iJoystickId = JOYSTICKID1;
    }
    WIN_SaveSettingsToRegistry();
    WIN_LoadGameStrings();

    if (timeBeginPeriod(TIMER_TICK_MS) == TIMERR_NOERROR) {
        idVblankTimer = timeSetEvent(TIMER_TICK_MS, TIMER_TICK_MS, WIN_VblankTimerProc, 0, TIME_PERIODIC);
    }
    if (idVblankTimer == 0) {
        ERR_SpawnErrorBox(ERB_FATAL, sz60HzTimerErr);
        GAME_Exit();
    }
    /* The game runs in its own thread */
    hGameThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)WIN_GameThreadProc, NULL, 0, &uGameThreadId);
    hSoundThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SND_StreamThreadProc, NULL, 0, &uSoundThreadId);
    PostMessageA(hMainWindow, WM_GEX_HIDE_CURSOR, 0, 0);
    if (bStartFullScreen != 0) {
        PostMessageA(hMainWindow, WM_GEX_FULLSCREEN, 0, 0);
    }
    bGameActive = 1;

    while (GetMessageA(&msg, NULL, 0, 0) != 0) {
        TranslateMessage(&msg);
        if (msg.message == WM_SYSKEYUP || msg.message == WM_SYSKEYDOWN) {
            if (bChangingScreenMode != 0) {
                continue;
            }
            /* Alt or F10: the menu bar */
            if (iScreenMode == SCM_FULLSCREEN && msg.message == WM_SYSKEYDOWN) {
                WIN_PauseGame();
                GFX_SetScreenMode(SCM_FULLSCREEN_MENU);
            }
        }
        DispatchMessageA(&msg);
    }
    GAME_Exit();
    return 0;
}

/* 0x4063D0
   Error box, code = ERB_*. Cancel and ERB_FATAL end the program */
void ERR_SpawnErrorBox(int code, char *format, ...)
{
    HWND hWnd;
    DWORD threadId;
    va_list args;
    int bContinue;

    bShowingErrorBox = code;
    if (code != ERB_MESSAGE) {
        /* Out of fullscreen, or the box is not visible */
        GFX_SetScreenMode(SCM_WINDOW);
    }
    va_start(args, format);
    wvsprintfA(szErrorText, format, args);
    va_end(args);
    hWnd = GetActiveWindow();
    if (hWnd == NULL) {
        hWnd = hMainWindow;
    }
    switch (bShowingErrorBox) {
    case ERB_MESSAGE:
        MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, MB_ICONEXCLAMATION);
        bContinue = 1;
        break;
    case ERB_RETRY:
        bContinue = MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, MB_RETRYCANCEL | MB_ICONSTOP) != IDCANCEL;
        break;
    case ERB_FATAL:
        MessageBoxA(hWnd, szErrorText, szSoundErrorTitle, MB_ICONSTOP);
        bContinue = 0;
        break;
    }
    if (bContinue <= 0) {
        if (hMainWindow != NULL) {
            PostMessageA(hMainWindow, WM_QUIT, 0, 0);
        }
        threadId = GetCurrentThreadId();
        if (threadId == uGameThreadId || threadId == uSoundThreadId) {
            /* A game thread stops here for ever */
            Sleep(INFINITE);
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
    WIN_SaveSettingsToRegistry();
    GFX_SetScreenMode(SCM_WINDOW);
    if (hMainWindow != NULL) {
        WinHelpA(hMainWindow, NULL, HELP_QUIT, 0);
    }
    if (hGameThread != NULL || hSoundThread != NULL) {
        WIN_KillGameThreads();
    }
    GFX_FreeDirectDrawIfNull();
    SND_FreeSfxFile();
    DEBUG_DestroyVRAMWindow();
    if (idVblankTimer != 0) {
        timeKillEvent(idVblankTimer);
        timeEndPeriod(TIMER_TICK_MS);
        DeleteCriticalSection(&csUnused);
        idVblankTimer = 0;
    }
    /* Font, picture buffers, shared memory, windows */
    if (hMemoryDC != NULL) {
        DeleteObject(SelectObject(hMemoryDC, hOldFont));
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
    if (bPowerSettingsChanged != 0 &&
        RegOpenKeyA(HKEY_CURRENT_USER, "Control Panel\\desktop", &hDesktopKey) == ERROR_SUCCESS) {
        RegSetValueExA(hDesktopKey, "ScreenSaveLowPowerActive", 0, REG_SZ, (BYTE *)szSavedLowPowerActive, 2);
        RegSetValueExA(hDesktopKey, "ScreenSavePowerOffActive", 0, REG_SZ, (BYTE *)szSavedPowerOffActive, 2);
        RegFlushKey(HKEY_CURRENT_USER);
        RegCloseKey(hDesktopKey);
    }
    /* And the screen saver */
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, bSavedScreenSaverOn, NULL, SPIF_SENDCHANGE);
    exit(0);
}

/* The palette of the window and that of the 8-bit picture have the same colours */
static void GFX_SetPaletteEntry(int entry, int red, int green, int blue, int flags)
{
    logicalPalette.palPalEntry[entry].peRed = red;
    logicalPalette.palPalEntry[entry].peGreen = green;
    logicalPalette.palPalEntry[entry].peBlue = blue;
    logicalPalette.palPalEntry[entry].peFlags = flags;
    bitmapInfo.bmiColors[entry].rgbRed = red;
    bitmapInfo.bmiColors[entry].rgbGreen = green;
    bitmapInfo.bmiColors[entry].rgbBlue = blue;
    bitmapInfo.bmiColors[entry].rgbReserved = flags;
}

/* Which of the levels in the palette is nearest to one part of a colour (0-31) */
static int GFX_GetPaletteLevel(int part, int nLevels)
{
    return max((part * nLevels - nLevels / 2) / 31, 0);
}

/* 256 colours: the 20 system colours at both ends, between them 6 x 9 x 4 levels of red, green and blue */
static void GFX_CreatePalette(void)
{
    PALETTEENTRY *colour;
    int i;
    int red;
    int green;
    int blue;

    /* Two calls to get the 20 system colours */
    SetSystemPaletteUse(hMainWindowDC, SYSPAL_NOSTATIC);
    SetSystemPaletteUse(hMainWindowDC, SYSPAL_STATIC);
    GetSystemPaletteEntries(hMainWindowDC, 0, SYSTEM_COLOURS, logicalPalette.palPalEntry);
    GetSystemPaletteEntries(hMainWindowDC, LAST_SYSTEM_COLOURS, SYSTEM_COLOURS,
                            logicalPalette.palPalEntry + LAST_SYSTEM_COLOURS);
    for (i = 0; i < SYSTEM_COLOURS; i++) {
        colour = &logicalPalette.palPalEntry[i];
        GFX_SetPaletteEntry(i, colour->peRed, colour->peGreen, colour->peBlue, 0);
        colour = &logicalPalette.palPalEntry[LAST_SYSTEM_COLOURS + i];
        GFX_SetPaletteEntry(LAST_SYSTEM_COLOURS + i, colour->peRed, colour->peGreen, colour->peBlue, 0);
    }
    i = SYSTEM_COLOURS;
    for (red = 0; red < RED_LEVELS; red++) {
        for (green = 0; green < GREEN_LEVELS; green++) {
            for (blue = 0; blue < BLUE_LEVELS; blue++) {
                GFX_SetPaletteEntry(i, red * 255 / (RED_LEVELS - 1), green * 255 / (GREEN_LEVELS - 1),
                                    blue * 255 / (BLUE_LEVELS - 1), PC_NOCOLLAPSE);
                i++;
            }
        }
    }
    /* The rest is black */
    for (; i < LAST_SYSTEM_COLOURS; i++) {
        GFX_SetPaletteEntry(i, 0, 0, 0, PC_NOCOLLAPSE);
    }
    for (i = 0; i < _countof(aRgb15To8Lut); i++) {
        red = GFX_GetPaletteLevel(RGB555_R(i), RED_LEVELS);
        green = GFX_GetPaletteLevel(RGB555_G(i), GREEN_LEVELS);
        blue = GFX_GetPaletteLevel(RGB555_B(i), BLUE_LEVELS);
        aRgb15To8Lut[i] = SYSTEM_COLOURS + (red * GREEN_LEVELS + green) * BLUE_LEVELS + blue;
    }
    hPalette = CreatePalette((LOGPALETTE *)&logicalPalette);
    hOldPalette = SelectPalette(hMainWindowDC, hPalette, 0);
    RealizePalette(hMainWindowDC);
}

/* The picture as a bitmap of Windows. All of them use the same memory */
static HBITMAP GFX_CreateFrameBitmap(void)
{
    HBITMAP hBitmap;

    hBitmap = CreateDIBSection(hMemoryDC, (BITMAPINFO *)&bitmapInfo, DIB_RGB_COLORS, (void **)&pDibBits,
                               hDisplayMemoryMapping, 0);
    pVram = pDibBits;
    return hBitmap;
}

/* 0x4066D0
   Sets up the memory DC, the palette, the frame buffer in a file mapping and the font */
void GFX_CreateDisplayBuffers(void)
{
    LOGFONTA logFont;
    DWORD *masks;

    hMainWindowDC = GetDC(hMainWindow);
    SetStretchBltMode(hMainWindowDC, COLORONCOLOR);
    hDisplayMemoryMapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE | SEC_COMMIT, 0,
                                               VRAM_WIDTH * VRAM_HEIGHT * sizeof(ushort), NULL);
    if (hDisplayMemoryMapping == NULL) {
        return;
    }
    memset(&bitmapInfo.bmiHeader, 0, sizeof(bitmapInfo.bmiHeader));
    GFX_CreatePalette();

    /* 8 bits. The lines are as long as those with 16 bits: twice as many pixels */
    bitmapInfo.bmiHeader.biSize = sizeof(bitmapInfo.bmiHeader);
    bitmapInfo.bmiHeader.biWidth = VRAM_WIDTH * 2;
    bitmapInfo.bmiHeader.biHeight = -VRAM_HEIGHT;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 8;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;
    bitmapInfo.bmiHeader.biSizeImage = 0;
    bitmapInfo.bmiHeader.biClrUsed = 0;
    bitmapInfo.bmiHeader.biClrImportant = 0;
    hMemoryDC = CreateCompatibleDC(hMainWindowDC);
    hDispBitmap8bit = GFX_CreateFrameBitmap();

    /* Font of the FPS text */
    memset(&logFont, 0, sizeof(logFont));
    logFont.lfHeight = 20;
    logFont.lfPitchAndFamily = FF_ROMAN;
    hGraphicInitFont = CreateFontIndirectA(&logFont);
    hOldFont = SelectObject(hMemoryDC, hGraphicInitFont);
    SetTextColor(hMemoryDC, RGB(255, 0, 0));
    SetBkMode(hMemoryDC, TRANSPARENT);

    /* 16 bits with 5 bits for each colour */
    memset(&bitmapInfo.bmiHeader, 0, sizeof(bitmapInfo.bmiHeader));
    bitmapInfo.bmiHeader.biSize = sizeof(bitmapInfo.bmiHeader);
    bitmapInfo.bmiHeader.biWidth = VRAM_WIDTH;
    bitmapInfo.bmiHeader.biHeight = -VRAM_HEIGHT;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 16;
    bitmapInfo.bmiHeader.biCompression = BI_BITFIELDS;
    masks = (DWORD *)bitmapInfo.bmiColors;
    masks[0] = WIN555_RED;
    masks[1] = WIN555_GREEN;
    masks[2] = WIN555_BLUE;
    hDispBitmap16bit555 = GFX_CreateFrameBitmap();

    /* 16 bits, 6 of them for green */
    masks[0] = WIN565_RED;
    masks[1] = WIN565_GREEN;
    hDispBitmap16bit565 = GFX_CreateFrameBitmap();

    /* Use the one of the current mode */
    if (iVideoMode == ColorMode_RGB565) {
        hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap16bit565);
    }
    else if (iVideoMode == ColorMode_RGB555) {
        hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap16bit555);
    }
    else {
        hSelectedDispBitmap = SelectObject(hMemoryDC, hDispBitmap8bit);
    }
}

/* 0x406C00
   Clears the frame, but not in the tick in which the game is paused */
void GFX_ClearFrameBuffer(void)
{
    if (iPaused != PAUSE_REQUESTED) {
        GFX_FillFrameBlack();
    }
}

/* Converts the visible part of the frame to the format of the desktop, in the same memory */
static void GFX_ConvertFrame(void)
{
    int x;
    int y;
    ushort *line;

    for (y = PICTURE_TOP; y < PICTURE_BOTTOM; y++) {
        line = FRAME_LINE(y);
        for (x = 0; x < SCREEN_WIDTH; x++) {
            switch (iVideoMode) {
            case ColorMode_Palette8:
                ((byte *)line)[x] = aRgb15To8Lut[line[x] & ~RGB555_TRANSPARENT];
                break;
            case ColorMode_RGB555:
                line[x] = MAKE_WIN555(RGB555_R(line[x]), RGB555_G(line[x]), RGB555_B(line[x]));
                break;
            case ColorMode_RGB565:
                line[x] = MAKE_WIN565(RGB555_R(line[x]), RGB555_G(line[x]), RGB555_B(line[x]));
                break;
            }
        }
    }
}

/* 0x406C30
   Shows the frame: converts it to the format of the desktop, draws the FPS text, stretches the picture to the
   window and clears it. When paused the saved frame is copied first */
void GFX_BlitToWindow(void)
{
    int y;
    int menuHeight;
    int srcY;
    int srcH;
    int dstW;
    int dstH;

    if (bChangingScreenMode != 0) {
        return;
    }
    nFramesPresented++;
    if (iPaused == PAUSE_ACTIVE) {
        /* Take the saved darkened picture again */
        for (y = PICTURE_TOP; y < PICTURE_BOTTOM; y++) {
            memcpy(FRAME_LINE(y), SAVED_FRAME_LINE(y), SCREEN_WIDTH * sizeof(ushort));
        }
    }
    if (hVramWndDC != NULL && hMemoryDC != NULL && bIsVramWndOpen != 0 && bVramWndFrozen == 0) {
        /* Debug window: all of VRAM */
        BitBlt(hVramWndDC, 0, 0, VRAM_WIDTH, VRAM_HEIGHT, hMemoryDC, 0, 0, SRCCOPY);
        GdiFlush();
    }
    if (hMainWindowDC == NULL || hMemoryDC == NULL) {
        return;
    }
    GFX_ConvertFrame();
    if (bShowFps != 0) {
        TextOutA(hMemoryDC, 145, 4, szFpsText, nFpsTextLen);
    }
    if (iScreenMode == SCM_FULLSCREEN) {
        srcY = 0;
        srcH = SCREEN_HEIGHT;
        if (iDisplayModeCode == DISPLAY_320X240) {
            dstW = SCREEN_WIDTH;
            dstH = SCREEN_HEIGHT;
        }
        else {
            dstW = SCREEN_WIDTH * 2;
            dstH = SCREEN_HEIGHT * 2;
        }
    }
    else if (iScreenMode == SCM_FULLSCREEN_MENU) {
        /* The menu covers the top, leave out as many lines */
        menuHeight = ROUND_UP(GetSystemMetrics(SM_CYMENU), 2);
        if (iDisplayModeCode == DISPLAY_320X240) {
            srcY = menuHeight;
            srcH = SCREEN_HEIGHT - menuHeight;
            dstW = SCREEN_WIDTH;
            dstH = SCREEN_HEIGHT - menuHeight;
        }
        else {
            srcY = menuHeight / 2;
            srcH = SCREEN_HEIGHT - menuHeight / 2;
            dstW = SCREEN_WIDTH * 2;
            dstH = SCREEN_HEIGHT * 2 - menuHeight;
        }
    }
    else {
        srcY = PICTURE_TOP;
        srcH = PICTURE_HEIGHT;
        dstW = iWindowClientW;
        dstH = iWindowClientH;
    }
    StretchBlt(hMainWindowDC, 0, 0, dstW, dstH, hMemoryDC, 0, srcY, SCREEN_WIDTH, srcH, SRCCOPY);
    GdiFlush();
    GFX_ClearFrameBuffer();
}

/* 0x406FD0
   Number of the lowest set bit (0 for no bits) */
int UTL_LowestBit(uint bits)
{
    int bit;

    bit = 0;
    if (bits != 0) {
        while (((bits >> bit) & 1) == 0) {
            bit++;
        }
    }
    return bit;
}
