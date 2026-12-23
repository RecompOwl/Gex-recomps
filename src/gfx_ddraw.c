#include "gex.h"

/* 0x401000
   Colour mode of the desktop from DirectDraw GetDisplayMode: 8 = 256 colours, 0x555 or 0x565 */
E_ColorMode GFX_DetectColorMode(void)
{
    int hr;
    E_ColorMode mode;
    DDSURFACEDESC *p;
    DDSURFACEDESC ddsd;

    /* Also used for every other depth */
    mode = ColorMode_RGB555;
    p = &ddsd;
    for (hr = 0x1b; hr != 0; hr--) {
        p->dwSize = 0;
        p = (DDSURFACEDESC *)&p->dwFlags;
    }
    ddsd.dwSize = 0x6c;
    hr = (*pDirectDraw->lpVtbl->GetDisplayMode)(pDirectDraw,&ddsd);
    if (hr == 0) {
        /* DDPF_PALETTEINDEXED8 */
        if ((ddsd.ddpfPixelFormat.dwFlags & 0x20) != 0) {
            mode = ColorMode_Palette8;
        }
        /* DDPF_RGB */
        if (((ddsd.ddpfPixelFormat.dwFlags & 0x40) != 0) && (ddsd.ddpfPixelFormat.dwRGBBitCount == 0x10) ) {
            if ((ddsd.ddpfPixelFormat.dwRBitMask == 0xf800) && (ddsd.ddpfPixelFormat.dwGBitMask == 0x7e0))
            {
                mode = ColorMode_RGB565;
            }
            if ((ddsd.ddpfPixelFormat.dwRBitMask == 0x7c00) && (ddsd.ddpfPixelFormat.dwGBitMask == 0x3e0))
            {
                mode = ColorMode_RGB555;
            }
        }
    }
    return mode;
}

/* 0x4010A0
   Creates the DirectDraw object (normal cooperative level) and notes the colour mode of the desktop; 1 = ok */
int GFX_MakeDirectDrawInterface(void)
{
    int hr;

    hr = DirectDrawCreate(NULL,&pDirectDraw,NULL);
    if (hr == 0) {
        (*pDirectDraw->lpVtbl->SetCooperativeLevel)(pDirectDraw,hMainWindow,8);
        iVideoMode = GFX_DetectColorMode();
        eDesktopColorMode = iVideoMode;
        return 1;
    }
    return 0;
}

/* 0x4010E0
   Releases the DirectDraw object if there is one (the old name says the opposite) */
int GFX_FreeDirectDrawIfNull(void)
{
    int refCount;

    refCount = 0;
    if (pDirectDraw != NULL) {
        refCount = (*pDirectDraw->lpVtbl->Release)(pDirectDraw);
        pDirectDraw = NULL;
    }
    return refCount;
}

/* 0x401100
   DirectDraw exclusive mode and SetDisplayMode: modeCode 0x640480 / 0x320240 (0 restores the desktop), 8 or 16
   bits; reselects the DIB matching the colour mode */
int GFX_SetDisplayMode(int modeCode, int want16bit)
{
    int hr;
    HBITMAP hBitmap;
    uint bpp;
    E_ColorMode oldMode;

    /* Already there */
    if (modeCode == iDisplayModeCode) {
        if (want16bit == 0) {
            if (iVideoMode == ColorMode_Palette8) {
                return 1;
            }
        }
        else if (8 < (int)iVideoMode) {
            return 1;
        }
    }
    /* Exclusive + fullscreen + ModeX */
    hr = (*pDirectDraw->lpVtbl->SetCooperativeLevel)(pDirectDraw,hMainWindow,0x13);
    if (hr != 0) {
        return 0;
    }
    hr = 0;
    if (want16bit == 0) {
        if ((modeCode != 0x640480) && (modeCode != 0x320240)) goto LAB_004011d1;
        /* No 320 x 240 in 8 bits */
        modeCode = 0x640480;
        bpp = 8;
    }
    else {
        /* 320 x 240, else 640 x 480 */
        if (((modeCode == 0x320240) && (iDisplayModeCode != 0x320240)) && (hr = (*pDirectDraw->lpVtbl->SetDisplayMode)(pDirectDraw,0x140,0xf0,0x10), hr != 0)) {
            modeCode = 0x640480;
        }
        if (modeCode != 0x640480) goto LAB_004011d1;
        bpp = 0x10;
    }
    hr = (*pDirectDraw->lpVtbl->SetDisplayMode)(pDirectDraw,0x280,0x1e0,bpp);
LAB_004011d1:
    if (modeCode == 0) {
        /* Back to the desktop */
        hr = (*pDirectDraw->lpVtbl->RestoreDisplayMode)(pDirectDraw);
    }
    /* DDSCL_NORMAL */
    (*pDirectDraw->lpVtbl->SetCooperativeLevel)(pDirectDraw,hMainWindow,8);
    oldMode = iVideoMode;
    iVideoMode = GFX_DetectColorMode();
    if (iVideoMode != oldMode) {
        if (iVideoMode == ColorMode_RGB565) {
            hBitmap = hDispBitmap16bit565;
            /* Picture buffer in the format of the new mode */
        }
        else if (iVideoMode == ColorMode_Palette8) {
            hBitmap = hDispBitmap8bit;
        }
        else {
            hBitmap = hDispBitmap16bit555;
        }
        hSelectedDispBitmap = SelectObject(hMemoryDC,hBitmap);
    }
    if (modeCode == 0) {
        eDesktopColorMode = iVideoMode;
    }
    if (hr == 0) {
        iDisplayModeCode = modeCode;
        return 1;
    }
    return 0;
}

/* 0x401270
   Strips the window frame (and menu), then GFX_SetDisplayMode; restores the window on failure */
int GFX_EnterFullscreen(int modeCode, int hideMenu, int want16bit)
{
    uint style;
    int ok;

    wndplBeforeFullscreen.length = 0x2c;
    /* Remember the window */
    GetWindowPlacement(hMainWindow,&wndplBeforeFullscreen);
    style = GetWindowLongA(hMainWindow,-0x10);
    /* No frame, title or buttons */
    SetWindowLongA(hMainWindow,-0x10,style & 0xff30ffff);
    if (hideMenu != 0) {
        SetMenu(hMainWindow,NULL);
    }
    ok = GFX_SetDisplayMode(modeCode,want16bit);
    if (ok == 0) {
        style = GetWindowLongA(hMainWindow,-0x10);
        /* Failed: put the window back */
        SetWindowLongA(hMainWindow,-0x10,style | 0xcf0000);
        SetMenu(hMainWindow,hMainMenu);
        SetWindowPlacement(hMainWindow,&wndplBeforeFullscreen);
        return 0;
    }
    return 1;
}

/* 0x401340
   Output rectangle for the frame: 320x240 or 640x480 fullscreen (mode 1 minus the menu bar), else the window
   client size */
void GFX_GetOutputRect(RECT *rect)
{
    int cyMenu;
    uint menuH;

    rect->left = 0;
    rect->top = 0;
    rect->right = 0;
    rect->bottom = 0;
    if (iScreenMode == 1) {
        cyMenu = GetSystemMetrics(0xf);
        menuH = cyMenu + 1U & 0xfffffffe;
        if (iDisplayModeCode == 0x320240) {
            rect->right = 0x140;
            rect->bottom = 0xf0 - menuH;
            return;
        }
        rect->right = 0x280;
        rect->bottom = 0x1e0 - menuH;
        return;
    }
    if (iScreenMode != 2) {
        rect->right = iWindowClientW;
        rect->bottom = iWindowClientH;
        return;
    }
    if (iDisplayModeCode == 0x320240) {
        rect->bottom = 0xf0;
        rect->right = 0x140;
        return;
    }
    rect->bottom = 0x1e0;
    rect->right = 0x280;
}

/* 0x4013E0
   Switches iScreenMode: 0 windowed, 1 fullscreen 640x480 with menu, 2 fullscreen 320x240
   During a video on an 8-bit desktop the screen stays in 256 colours */
void GFX_SetScreenMode(uint mode)
{
    HWND hForeground;
    int bOk;
    int bOk2;
    uint style;
    BOOL iconic;
    int bOk3;
    int bOk4;
    int want16bit;
    uint newMode;
    RECT rect;

                                        /* Old mode, new mode */
    /* Always a window while an error box is open */
    newMode = 0;
    if (bShowingErrorBox == 0) {
        newMode = mode;
    }
    if ((bAviPlaying == 0) || (want16bit = 0, eDesktopColorMode != ColorMode_Palette8)) {
        want16bit = 1;
    }
    if (newMode == iScreenMode) {
        if (newMode != 0) {
            if (want16bit == 0) {
                if (iVideoMode != ColorMode_Palette8) {
                    if (hAviWindow != NULL) {
                        ShowWindow(hAviWindow,0);
                    }
                    GFX_SetDisplayMode(iDisplayModeCode,0);
                    if (hAviWindow != NULL) {
                        ShowWindow(hAviWindow,5);
                        return;
                    }
                }
            }
            else if (iVideoMode == ColorMode_Palette8) {
                if (hAviWindow != NULL) {
                    ShowWindow(hAviWindow,0);
                }
                GFX_SetDisplayMode(iDisplayModeCode,want16bit);
                if (hAviWindow != NULL) {
                    ShowWindow(hAviWindow,5);
                    return;
                }
            }
        }
    }
    else {
        hForeground = GetForegroundWindow();
        if (hAviWindow != NULL) {
            ShowWindow(hAviWindow,0);
        }
        bChangingScreenMode = 1;
        switch(iScreenMode << 4 | newMode) {
        case 1:
            bOk = GFX_EnterFullscreen(0x640480,0,want16bit);
            if (bOk == 0) {
                newMode = 0;
            }
            break;
        case 2:
            bOk2 = GFX_EnterFullscreen(0x320240,1,want16bit);
            if (bOk2 == 0) {
                newMode = 0;
            }
            break;
        case 0x10:
        case 0x20:
            GFX_SetDisplayMode(0,1);
            style = GetWindowLongA(hMainWindow,-0x10);
            SetWindowLongA(hMainWindow,-0x10,style | 0xcf0000);
            SetMenu(hMainWindow,hMainMenu);
            iconic = IsIconic(hMainWindow);
            if (iconic != 0) {
                wndplBeforeFullscreen.showCmd = 7;
            }
            SetWindowPlacement(hMainWindow,&wndplBeforeFullscreen);
            if (((iVideoMode == ColorMode_Palette8) && (hMainWindowDC != NULL)) && (hPalette != NULL)) {
                SelectPalette(hMainWindowDC,hPalette,0);
                RealizePalette(hMainWindowDC);
            }
            break;
        case 0x12:
            SetMenu(hMainWindow,NULL);
            bOk3 = GFX_SetDisplayMode(0x320240,want16bit);
            if (bOk3 == 0) {
                SetMenu(hMainWindow,hMainMenu);
                newMode = iScreenMode;
            }
            break;
        case 0x21:
            bOk4 = GFX_SetDisplayMode(0x640480,want16bit);
            if (bOk4 == 0) {
                newMode = iScreenMode;
            }
            else {
                SetMenu(hMainWindow,hMainMenu);
            }
        }
        bChangingScreenMode = 0;
        iScreenMode = newMode;
        if (hAviWindow != NULL) {
            WIN_RealizeAviPalette();
            GFX_GetOutputRect(&rect);
            MoveWindow(hAviWindow,rect.left,rect.top,rect.right,rect.bottom,0);
            ShowWindow(hAviWindow,5);
        }
        /* The mode change may have moved another window to the front */
        SetForegroundWindow(hForeground);
    }
}
