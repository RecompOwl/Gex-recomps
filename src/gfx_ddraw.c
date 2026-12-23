#include "gex.h"

/* 0x401000
   Colour mode of the desktop from DirectDraw GetDisplayMode: 8 = 256 colours, 0x555 or 0x565 */
E_ColorMode GFX_DetectColorMode(void)
{
    DDSURFACEDESC ddsd;
    DDPIXELFORMAT *format;

    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    if (pDirectDraw->lpVtbl->GetDisplayMode(pDirectDraw, &ddsd) == DD_OK) {
        format = &ddsd.ddpfPixelFormat;
        if ((format->dwFlags & DDPF_RGB) != 0 && format->dwRGBBitCount == 16) {
            if (format->dwRBitMask == 0xf800 && format->dwGBitMask == 0x7e0) {
                return ColorMode_RGB565;
            }
            if (format->dwRBitMask == 0x7c00 && format->dwGBitMask == 0x3e0) {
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
   DirectDraw exclusive mode and SetDisplayMode: modeCode 0x640480 / 0x320240 (0 restores the desktop), 8 or 16
   bits; reselects the DIB matching the colour mode */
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
        /* 320 x 240, else 640 x 480 */
        if (modeCode == 0x320240 && iDisplayModeCode != 0x320240) {
            hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 320, 240, 16);
            if (hr != DD_OK) {
                modeCode = 0x640480;
            }
        }
        if (modeCode == 0x640480) {
            hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 640, 480, 16);
        }
    }
    else if (modeCode == 0x640480 || modeCode == 0x320240) {
        /* No 320 x 240 in 8 bits */
        modeCode = 0x640480;
        hr = pDirectDraw->lpVtbl->SetDisplayMode(pDirectDraw, 640, 480, 8);
    }
    if (modeCode == 0) {
        /* Back to the desktop */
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
    if (modeCode == 0) {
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
   Output rectangle for the frame: 320x240 or 640x480 fullscreen (mode 1 minus the menu bar), else the window
   client size */
void GFX_GetOutputRect(RECT *rect)
{
    rect->left = 0;
    rect->top = 0;
    if (iScreenMode != 1 && iScreenMode != 2) {
        rect->right = iWindowClientW;
        rect->bottom = iWindowClientH;
        return;
    }
    if (iDisplayModeCode == 0x320240) {
        rect->right = 320;
        rect->bottom = 240;
    }
    else {
        rect->right = 640;
        rect->bottom = 480;
    }
    if (iScreenMode == 1) {
        rect->bottom -= (GetSystemMetrics(SM_CYMENU) + 1) & ~1;
    }
}

/* 0x4013E0
   Switches iScreenMode: 0 windowed, 1 fullscreen 640x480 with menu, 2 fullscreen 320x240
   During a video on an 8-bit desktop the screen stays in 256 colours */
void GFX_SetScreenMode(uint mode)
{
    HWND hForeground;
    RECT rect;
    uint newMode;
    int want16bit;

    /* Always a window while an error box is open */
    newMode = bShowingErrorBox == 0 ? mode : 0;
    want16bit = bAviPlaying == 0 || eDesktopColorMode != ColorMode_Palette8;
    if (newMode == iScreenMode) {
        /* Only the number of colours can be wrong */
        if (newMode != 0 && (want16bit != 0) == (iVideoMode == ColorMode_Palette8)) {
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
    /* Old mode << 4 | new mode */
    switch ((iScreenMode << 4) | newMode) {
    case 0x01:
        if (GFX_EnterFullscreen(0x640480, 0, want16bit) == 0) {
            newMode = 0;
        }
        break;
    case 0x02:
        if (GFX_EnterFullscreen(0x320240, 1, want16bit) == 0) {
            newMode = 0;
        }
        break;
    case 0x10:
    case 0x20:
        GFX_SetDisplayMode(0, 1);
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
    case 0x12:
        SetMenu(hMainWindow, NULL);
        if (GFX_SetDisplayMode(0x320240, want16bit) == 0) {
            SetMenu(hMainWindow, hMainMenu);
            newMode = iScreenMode;
        }
        break;
    case 0x21:
        if (GFX_SetDisplayMode(0x640480, want16bit) == 0) {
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
