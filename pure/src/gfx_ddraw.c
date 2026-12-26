#include "gex.h"

/* Old and new iScreenMode in one number */
#define SCREEN_MODE_CHANGE(from, to) (((from) << 4) | (to))

/* 0x401000
   Colour mode of the desktop */
E_ColorMode GFX_DetectColorMode(void)
{
    DDSURFACEDESC ddsd;
    DDPIXELFORMAT *format;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    if (pDirectDraw->lpVtbl->GetDisplayMode(pDirectDraw, &ddsd) == DD_OK) {
        format = &ddsd.ddpfPixelFormat;
        if ((format->dwFlags & DDPF_RGB) != 0 && format->dwRGBBitCount == 16) {
            if (format->dwRBitMask == WIN565_RED && format->dwGBitMask == WIN565_GREEN) {
                return ColorMode_RGB565;
            }
            if (format->dwRBitMask == WIN555_RED && format->dwGBitMask == WIN555_GREEN) {
                return ColorMode_RGB555;
            }
        }
        if ((format->dwFlags & DDPF_PALETTEINDEXED8) != 0) {
            return ColorMode_Palette8;
        }
    }
    /* Also used for every other depth */
    return ColorMode_RGB555;
}

/* 0x4010A0
   Creates the DirectDraw object (normal cooperative level) and notes the colour mode of the desktop; 1 = ok */
int GFX_MakeDirectDrawInterface(void)
{
    if (DirectDrawCreate(NULL, &pDirectDraw, NULL) != DD_OK) {
        return 0;
    }
    pDirectDraw->lpVtbl->SetCooperativeLevel(pDirectDraw, hMainWindow, DDSCL_NORMAL);
    iVideoMode = GFX_DetectColorMode();
    eDesktopColorMode = iVideoMode;
    return 1;
}

/* 0x4010E0
   Releases the DirectDraw object if there is one (the old name says the opposite) */
int GFX_FreeDirectDrawIfNull(void)
{
    int refCount;

    refCount = 0;
    if (pDirectDraw != NULL) {
        refCount = pDirectDraw->lpVtbl->Release(pDirectDraw);
        pDirectDraw = NULL;
    }
    return refCount;
}

/* 0x401100
   Changes the resolution of the monitor (DISPLAY_*), 8 or 16 bits; selects the bitmap that has the format of
   the new mode */
int GFX_SetDisplayMode(int modeCode, int want16bit)
{
    E_ColorMode oldMode;
    HBITMAP hBitmap;
    int hr;

    /* Already there */
    if (modeCode == iDisplayModeCode &&
        (want16bit != 0 ? iVideoMode > ColorMode_Palette8 : iVideoMode == ColorMode_Palette8)) {
        return 1;
    }
    hr = pDirectDraw->lpVtbl->SetCooperativeLevel(pDirectDraw, hMainWindow,
                                                  DDSCL_EXCLUSIVE | DDSCL_ALLOWREBOOT | DDSCL_FULLSCREEN);
    if (hr != DD_OK) {
        return 0;
    }
    if (want16bit != 0) {
        if (modeCode == DISPLAY_320X240 && iDisplayModeCode != DISPLAY_320X240) {
            hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 320, 240, 16);
            if (hr != DD_OK) {
                /* The monitor cannot do it */
                modeCode = DISPLAY_640X480;
            }
        }
        if (modeCode == DISPLAY_640X480) {
            hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 640, 480, 16);
        }
    }
    else if (modeCode == DISPLAY_640X480 || modeCode == DISPLAY_320X240) {
        /* No 320 x 240 in 8 bits */
        modeCode = DISPLAY_640X480;
        hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 640, 480, 8);
    }
    if (modeCode == DISPLAY_DESKTOP) {
        hr = pDirectDraw->lpVtbl->RestoreDisplayMode(pDirectDraw);
    }
    pDirectDraw->lpVtbl->SetCooperativeLevel(pDirectDraw, hMainWindow, DDSCL_NORMAL);
    oldMode = iVideoMode;
    iVideoMode = GFX_DetectColorMode();
    if (iVideoMode != oldMode) {
        /* Picture buffer in the format of the new mode */
        if (iVideoMode == ColorMode_RGB565) {
            hBitmap = hDispBitmap16bit565;
        }
        else if (iVideoMode == ColorMode_Palette8) {
            hBitmap = hDispBitmap8bit;
        }
        else {
            hBitmap = hDispBitmap16bit555;
        }
        hSelectedDispBitmap = SelectObject(hMemoryDC, hBitmap);
    }
    if (modeCode == DISPLAY_DESKTOP) {
        eDesktopColorMode = iVideoMode;
    }
    if (hr != DD_OK) {
        return 0;
    }
    iDisplayModeCode = modeCode;
    return 1;
}

/* 0x401270
   Strips the window frame (and menu), then GFX_SetDisplayMode; restores the window on failure */
int GFX_EnterFullscreen(int modeCode, int hideMenu, int want16bit)
{
    /* Remember the window */
    wndplBeforeFullscreen.length = sizeof(wndplBeforeFullscreen);
    GetWindowPlacement(hMainWindow, &wndplBeforeFullscreen);
    /* No frame, title or buttons */
    SetWindowLongA(hMainWindow, GWL_STYLE, GetWindowLongA(hMainWindow, GWL_STYLE) & ~WS_OVERLAPPEDWINDOW);
    if (hideMenu != 0) {
        SetMenu(hMainWindow, NULL);
    }
    if (GFX_SetDisplayMode(modeCode, want16bit) == 0) {
        /* Failed: put the window back */
        SetWindowLongA(hMainWindow, GWL_STYLE, GetWindowLongA(hMainWindow, GWL_STYLE) | WS_OVERLAPPEDWINDOW);
        SetMenu(hMainWindow, hMainMenu);
        SetWindowPlacement(hMainWindow, &wndplBeforeFullscreen);
        return 0;
    }
    return 1;
}

/* 0x401340
   Size of the shown picture: the whole monitor in fullscreen, without the menu bar if it is there; else the
   inside of the window */
void GFX_GetOutputRect(RECT *rect)
{
    rect->left = 0;
    rect->top = 0;
    if (iScreenMode != SCM_FULLSCREEN_MENU && iScreenMode != SCM_FULLSCREEN) {
        rect->right = iWindowClientW;
        rect->bottom = iWindowClientH;
        return;
    }
    if (iDisplayModeCode == DISPLAY_320X240) {
        rect->right = 320;
        rect->bottom = 240;
    }
    else {
        rect->right = 640;
        rect->bottom = 480;
    }
    if (iScreenMode == SCM_FULLSCREEN_MENU) {
        rect->bottom -= ROUND_UP(GetSystemMetrics(SM_CYMENU), 2);
    }
}

/* 0x4013E0
   Switches iScreenMode: SCM_WINDOW, SCM_FULLSCREEN_MENU (640 x 480) or SCM_FULLSCREEN (320 x 240).
   During a video on an 8-bit desktop the screen stays in 256 colours */
void GFX_SetScreenMode(uint mode)
{
    HWND hForeground;
    RECT rect;
    uint newMode;
    int want16bit;

    /* Always a window while an error box is open */
    newMode = bShowingErrorBox == 0 ? mode : SCM_WINDOW;
    want16bit = bAviPlaying == 0 || eDesktopColorMode != ColorMode_Palette8;
    if (newMode == iScreenMode) {
        /* Only the number of colours can be wrong */
        if (newMode != SCM_WINDOW && (want16bit != 0) == (iVideoMode == ColorMode_Palette8)) {
            if (hAviWindow != NULL) {
                ShowWindow(hAviWindow, SW_HIDE);
            }
            GFX_SetDisplayMode(iDisplayModeCode, want16bit);
            if (hAviWindow != NULL) {
                ShowWindow(hAviWindow, SW_SHOW);
            }
        }
        return;
    }
    hForeground = GetForegroundWindow();
    if (hAviWindow != NULL) {
        ShowWindow(hAviWindow, SW_HIDE);
    }
    bChangingScreenMode = 1;
    switch (SCREEN_MODE_CHANGE(iScreenMode, newMode)) {
    case SCREEN_MODE_CHANGE(SCM_WINDOW, SCM_FULLSCREEN_MENU):
        if (GFX_EnterFullscreen(DISPLAY_640X480, 0, want16bit) == 0) {
            newMode = SCM_WINDOW;
        }
        break;
    case SCREEN_MODE_CHANGE(SCM_WINDOW, SCM_FULLSCREEN):
        if (GFX_EnterFullscreen(DISPLAY_320X240, 1, want16bit) == 0) {
            newMode = SCM_WINDOW;
        }
        break;
    case SCREEN_MODE_CHANGE(SCM_FULLSCREEN_MENU, SCM_WINDOW):
    case SCREEN_MODE_CHANGE(SCM_FULLSCREEN, SCM_WINDOW):
        GFX_SetDisplayMode(DISPLAY_DESKTOP, 1);
        SetWindowLongA(hMainWindow, GWL_STYLE, GetWindowLongA(hMainWindow, GWL_STYLE) | WS_OVERLAPPEDWINDOW);
        SetMenu(hMainWindow, hMainMenu);
        if (IsIconic(hMainWindow)) {
            wndplBeforeFullscreen.showCmd = SW_SHOWMINNOACTIVE;
        }
        SetWindowPlacement(hMainWindow, &wndplBeforeFullscreen);
        if (iVideoMode == ColorMode_Palette8 && hMainWindowDC != NULL && hPalette != NULL) {
            SelectPalette(hMainWindowDC, hPalette, FALSE);
            RealizePalette(hMainWindowDC);
        }
        break;
    case SCREEN_MODE_CHANGE(SCM_FULLSCREEN_MENU, SCM_FULLSCREEN):
        SetMenu(hMainWindow, NULL);
        if (GFX_SetDisplayMode(DISPLAY_320X240, want16bit) == 0) {
            SetMenu(hMainWindow, hMainMenu);
            newMode = iScreenMode;
        }
        break;
    case SCREEN_MODE_CHANGE(SCM_FULLSCREEN, SCM_FULLSCREEN_MENU):
        if (GFX_SetDisplayMode(DISPLAY_640X480, want16bit) == 0) {
            newMode = iScreenMode;
        }
        else {
            SetMenu(hMainWindow, hMainMenu);
        }
    }
    bChangingScreenMode = 0;
    iScreenMode = newMode;
    if (hAviWindow != NULL) {
        WIN_RealizeAviPalette();
        GFX_GetOutputRect(&rect);
        MoveWindow(hAviWindow, rect.left, rect.top, rect.right, rect.bottom, FALSE);
        ShowWindow(hAviWindow, SW_SHOW);
    }
    /* The mode change may have moved another window to the front */
    SetForegroundWindow(hForeground);
}
