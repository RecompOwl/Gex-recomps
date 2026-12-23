#include "gex.h"

/* 0x406FE0
   Options window with four pages (0 display, 1 sound, 2 controller, 3 keyboard) */
int WIN_ShowSettingsDialog(uint startPage)
{
    INT_PTR result;
    PROPSHEETHEADERA_V1 header;
    PROPSHEETPAGEA_V1 aPages[4];
    JOYCAPSA joyCaps;

    bDlgWindowSizeShown = 0;
    iDlgOldDisplayMode = 0;
    iDlgDisplayMode = 0;
    bDlgSfx = bOptionSfx;
    bDlgVoice = bOptionVoice;
    bDlgMusic = bOptionMusic;
    nDlgSfxVolume = nOptionSfxVolume;
    nDlgVoiceVolume = nOptionVoiceVolume;
    nDlgMusicVolume = nOptionMusicVolume;
    iDlgJoystickId = iJoystickId;

    aPages[0].dwSize = sizeof(PROPSHEETPAGEA_V1);
    aPages[0].dwFlags = PSP_USETITLE | PSP_HASHELP;
    aPages[0].hInstance = hAppInstance;
    aPages[0].pszTemplate = MAKEINTRESOURCEA(IDD_DISPLAY_PAGE);
    aPages[0].hIcon = NULL;
    aPages[0].pszTitle = szDisplayPageTitle;
    aPages[0].pfnDlgProc = (DLGPROC)WIN_DisplaySettingsDlgProc;
    aPages[0].lParam = 0;

    aPages[1].dwSize = sizeof(PROPSHEETPAGEA_V1);
    aPages[1].dwFlags = PSP_USETITLE | PSP_HASHELP;
    aPages[1].hInstance = hAppInstance;
    aPages[1].pszTemplate = MAKEINTRESOURCEA(IDD_SOUND_PAGE);
    aPages[1].hIcon = NULL;
    aPages[1].pszTitle = szSoundPageTitle;
    aPages[1].pfnDlgProc = (DLGPROC)WIN_SoundSettingsDlgProc;
    aPages[1].lParam = 0;

    aPages[2].dwSize = sizeof(PROPSHEETPAGEA_V1);
    aPages[2].dwFlags = PSP_USETITLE | PSP_HASHELP;
    aPages[2].hInstance = hAppInstance;
    aPages[2].pszTemplate = MAKEINTRESOURCEA(IDD_CONTROLLER_PAGE);
    aPages[2].hIcon = NULL;
    aPages[2].pszTitle = szControllerPageTitle;
    aPages[2].pfnDlgProc = (DLGPROC)WIN_ControllerSettingsDlgProc;
    aPages[2].lParam = 0;

    aPages[3].dwSize = sizeof(PROPSHEETPAGEA_V1);
    aPages[3].dwFlags = PSP_USETITLE | PSP_HASHELP;
    aPages[3].hInstance = hAppInstance;
    aPages[3].pszTemplate = MAKEINTRESOURCEA(IDD_KEYBOARD_PAGE);
    aPages[3].hIcon = NULL;
    aPages[3].pszTitle = szKeyboardPageTitle;
    aPages[3].pfnDlgProc = (DLGPROC)WIN_KeyboardSettingsDlgProc;
    aPages[3].lParam = 0;

    header.dwSize = sizeof(PROPSHEETHEADERA_V1);
    header.dwFlags = PSH_PROPSHEETPAGE | PSH_NOAPPLYNOW | PSH_HASHELP;
    header.hwndParent = hMainWindow;
    header.hInstance = hAppInstance;
    header.hIcon = NULL;
    header.pszCaption = szOptionsTitle;
    header.nPages = 4;
    header.nStartPage = startPage;
    header.ppsp = (LPCPROPSHEETPAGEA)aPages;
    result = PropertySheetA((LPCPROPSHEETHEADERA)&header);

    if (iDlgDisplayMode == 1 && iDlgOldDisplayMode != 1) {
        GFX_ChangeResolution(320, 224);
    }
    if (iDlgDisplayMode == 2 && iDlgOldDisplayMode != 2) {
        GFX_ChangeResolution(640, 448);
    }
    if (iDlgDisplayMode == 3 && iDlgOldDisplayMode != 3) {
        GFX_SetScreenMode(bGameActive == 0 ? 1 : 2);
    }
    bOptionSfx = bDlgSfx;
    bOptionVoice = bDlgVoice;
    bOptionMusic = bDlgMusic;
    nOptionSfxVolume = nDlgSfxVolume;
    nOptionVoiceVolume = nDlgVoiceVolume;
    nOptionMusicVolume = nDlgMusicVolume;
    iJoystickId = iDlgJoystickId;
    if (bJoystickPresent != 0) {
        joyGetDevCapsA(iDlgJoystickId, &joyCaps, sizeof(joyCaps));
        nJoyCenterX = (joyCaps.wXmax - joyCaps.wXmin) >> 1;
        nJoyCenterY = (joyCaps.wYmax - joyCaps.wYmin) >> 1;
        nJoyDeadZoneX = (joyCaps.wXmax - joyCaps.wXmin) / 5;
        /* (Bug: subtracts the minimum of X, not of Y) */
        nJoyDeadZoneY = (joyCaps.wYmax - joyCaps.wXmin) / 5;
    }
    SND_SetSfxVolume(bOptionSfx == 0 ? 0 : nOptionSfxVolume, 0);
    SND_SetVoiceVolume(bOptionVoice == 0 ? 0 : nOptionVoiceVolume, 0);
    SND_SetMusicVolume(bOptionMusic == 0 ? 0 : nOptionMusicVolume, 0);
    return result;
}

/* 0x407330
   "Display" page of the options */
int __stdcall WIN_DisplaySettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    HWND hSheet;
    uint style;
    CHAR text[128];
    char newText[128];
    char fullscreenText[128];

    switch (msg) {
    case WM_NOTIFY:
        /* Property sheet messages */
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 101);
            break;
        case PSN_RESET:
            /* Cancel */
            iDlgDisplayMode = 0;
            SetWindowLongA(hWnd, DWL_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
            /* Page left or OK: 0 as now, 1 320 x 224, 2 640 x 448, 3 fullscreen */
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_CURRENT) != 0) {
                iDlgDisplayMode = 0;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_SMALL) != 0) {
                iDlgDisplayMode = 1;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_LARGE) != 0) {
                iDlgDisplayMode = 2;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_FULLSCREEN) != 0) {
                iDlgDisplayMode = 3;
            }
            SetWindowLongA(hWnd, DWL_MSGRESULT, lParam->code == PSN_APPLY);
            return lParam->code != PSN_APPLY;
        case PSN_SETACTIVE:
            /* Page shown: picture, no "?" button in the title bar */
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_DISPLAY_PAGE), &hDlgLogoPalette);
            hSheet = GetParent(hWnd);
            style = GetWindowLongA(hSheet, GWL_EXSTYLE);
            hSheet = GetParent(hWnd);
            SetWindowLongA(hSheet, GWL_EXSTYLE, style & ~WS_EX_CONTEXTHELP);
            if (bDlgWindowSizeShown == 0) {
                /* Adds the current size to the first choice */
                bDlgWindowSizeShown = 1;
                GetDlgItemTextA(hWnd, IDC_SIZE_CURRENT, text, 128);
                if (iScreenMode == 0) {
                    wsprintfA(newText, "%s (%d x %d)", text, iWindowClientW, iWindowClientH);
                }
                else {
                    GetDlgItemTextA(hWnd, IDC_SIZE_FULLSCREEN, fullscreenText, 128);
                    wsprintfA(newText, "%s (%s)", text, fullscreenText);
                }
                SetDlgItemTextA(hWnd, IDC_SIZE_CURRENT, newText);
            }
            CheckRadioButton(hWnd, IDC_SIZE_CURRENT, IDC_SIZE_FULLSCREEN, IDC_SIZE_CURRENT + iDlgDisplayMode);
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 101);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hWnd, IDC_DISPLAY_LOGO), GWL_WNDPROC, (LONG)WIN_AboutLogoWndProc);
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == 0 && LOWORD(wParam) == IDC_FULLSCREEN_PICTURE) {
            /* Click on the fullscreen picture */
            iDlgDisplayMode = 3;
            CheckRadioButton(hWnd, IDC_SIZE_CURRENT, IDC_SIZE_FULLSCREEN, IDC_SIZE_FULLSCREEN);
        }
    }
    return 0;
}

/* 0x407710
   "Sound" page: changes can be heard at once, Cancel brings the old values back */
int __stdcall WIN_SoundSettingsDlgProc(HWND hDlg, UINT msg, uint wParam, NMHDR *lParam)
{
    HWND hSheet;
    uint style;
    int id;
    int percent;

    switch (msg) {
    case WM_NOTIFY:
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 102);
            break;
        case PSN_RESET:
            bDlgSfx = bOptionSfx;
            bDlgVoice = bOptionVoice;
            bDlgMusic = bOptionMusic;
            nDlgSfxVolume = nOptionSfxVolume;
            nDlgVoiceVolume = nOptionVoiceVolume;
            nDlgMusicVolume = nOptionMusicVolume;
            SetWindowLongA(hDlg, DWL_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
            SetWindowLongA(hDlg, DWL_MSGRESULT, lParam->code == PSN_APPLY);
            return lParam->code != PSN_APPLY;
        case PSN_SETACTIVE:
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_SOUND_PAGE), &hDlgLogoPalette);
            /* No "?" button in the title bar */
            hSheet = GetParent(hDlg);
            style = GetWindowLongA(hSheet, GWL_EXSTYLE);
            hSheet = GetParent(hDlg);
            SetWindowLongA(hSheet, GWL_EXSTYLE, style & ~WS_EX_CONTEXTHELP);
            /* The sliders stand upright: 0 = top = full volume */
            SendMessageA(GetDlgItem(hDlg, IDC_SFX_SLIDER), TBM_SETRANGE, 1, MAKELONG(0, 100));
            SendMessageA(GetDlgItem(hDlg, IDC_SFX_SLIDER), TBM_SETPOS, 1, 100 - nDlgSfxVolume);
            SendMessageA(GetDlgItem(hDlg, IDC_VOICE_SLIDER), TBM_SETRANGE, 1, MAKELONG(0, 100));
            SendMessageA(GetDlgItem(hDlg, IDC_VOICE_SLIDER), TBM_SETPOS, 1, 100 - nDlgVoiceVolume);
            SendMessageA(GetDlgItem(hDlg, IDC_MUSIC_SLIDER), TBM_SETRANGE, 1, MAKELONG(0, 100));
            SendMessageA(GetDlgItem(hDlg, IDC_MUSIC_SLIDER), TBM_SETPOS, 1, 100 - nDlgMusicVolume);
            CheckDlgButton(hDlg, IDC_SFX_CHECK, bDlgSfx);
            CheckDlgButton(hDlg, IDC_VOICE_CHECK, bDlgVoice);
            CheckDlgButton(hDlg, IDC_MUSIC_CHECK, bDlgMusic);
            /* No sound: everything on the page is grey */
            if (pDirectSound == NULL) {
                EnableWindow(GetDlgItem(hDlg, IDC_SFX_SLIDER), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_VOICE_SLIDER), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_MUSIC_SLIDER), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_SFX_CHECK), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_VOICE_CHECK), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_MUSIC_CHECK), 0);
                EnableWindow(GetDlgItem(hDlg, IDC_DEFAULTS), 0);
            }
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 102);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hDlg, IDC_SOUND_LOGO), GWL_WNDPROC, (LONG)WIN_AboutLogoWndProc);
        /* The triangles next to the sliders */
        pfnOldVolumeWedgeProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hDlg, IDC_VOLUME_WEDGE1), GWL_WNDPROC, (LONG)WIN_VolumeWedgeWndProc);
        pfnOldVolumeWedgeProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hDlg, IDC_VOLUME_WEDGE2), GWL_WNDPROC, (LONG)WIN_VolumeWedgeWndProc);
        pfnOldVolumeWedgeProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hDlg, IDC_VOLUME_WEDGE3), GWL_WNDPROC, (LONG)WIN_VolumeWedgeWndProc);
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) != 0) {
            break;
        }
        switch (LOWORD(wParam)) {
        case IDC_SFX_CHECK:
            bDlgSfx = IsDlgButtonChecked(hDlg, IDC_SFX_CHECK);
            SND_SetSfxVolume(bDlgSfx == 0 ? 0 : nDlgSfxVolume, 1);
            break;
        case IDC_VOICE_CHECK:
            bDlgVoice = IsDlgButtonChecked(hDlg, IDC_VOICE_CHECK);
            SND_SetVoiceVolume(bDlgVoice == 0 ? 0 : nDlgVoiceVolume, 1);
            break;
        case IDC_MUSIC_CHECK:
            bDlgMusic = IsDlgButtonChecked(hDlg, IDC_MUSIC_CHECK);
            SND_SetMusicVolume(bDlgMusic == 0 ? 0 : nDlgMusicVolume, 1);
            break;
        case IDC_DEFAULTS:
            /* Defaults: 100, 100, music 80 */
            bDlgSfx = 1;
            bDlgVoice = 1;
            bDlgMusic = 1;
            nDlgSfxVolume = 100;
            nDlgVoiceVolume = 100;
            nDlgMusicVolume = 80;
            CheckDlgButton(hDlg, IDC_SFX_CHECK, 1);
            CheckDlgButton(hDlg, IDC_VOICE_CHECK, 1);
            CheckDlgButton(hDlg, IDC_MUSIC_CHECK, 1);
            SendMessageA(GetDlgItem(hDlg, IDC_SFX_SLIDER), TBM_SETPOS, 1, 0);
            SendMessageA(GetDlgItem(hDlg, IDC_VOICE_SLIDER), TBM_SETPOS, 1, 0);
            SendMessageA(GetDlgItem(hDlg, IDC_MUSIC_SLIDER), TBM_SETPOS, 1, 20);
            SND_SetSfxVolume(100, 0);
            SND_SetVoiceVolume(100, 0);
            SND_SetMusicVolume(80, 0);
        }
        break;
    case WM_VSCROLL:
        /* You hear the new volume at once */
        percent = 100 - SendMessageA((HWND)lParam, TBM_GETPOS, 0, 0);
        id = GetDlgCtrlID((HWND)lParam);
        if (id == IDC_MUSIC_SLIDER) {
            nDlgMusicVolume = percent;
            if (bDlgMusic != 0) {
                SND_SetMusicVolume(percent, 1);
            }
        }
        else if (id == IDC_SFX_SLIDER) {
            nDlgSfxVolume = percent;
            if (bDlgSfx != 0) {
                SND_SetSfxVolume(percent, 1);
            }
        }
        else if (id == IDC_VOICE_SLIDER) {
            nDlgVoiceVolume = percent;
            if (bDlgVoice != 0) {
                SND_SetVoiceVolume(percent, 1);
            }
        }
    }
    return 0;
}

/* 0x407DE0
   Edit field of the Keyboard page: the next key becomes the binding. If another line has this key, that line
   gets the old key */
int __stdcall WIN_KeyEditWndProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    LONG nLine;
    uint uKey;
    int i;

    if (msg == WM_CHAR) {
        return 0;
    }
    if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN) {
        return CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
    }
    /* Not together with Alt */
    if ((lParam & 0x20000000) != 0) {
        return 0;
    }
    for (i = 0; auBindableKeys[i] != 0; i++) {
        if (auBindableKeys[i] == wParam) {
            break;
        }
    }
    /* Key is not allowed */
    if (auBindableKeys[i] == 0) {
        return 0;
    }
    nLine = GetWindowLongA(hWnd, GWL_USERDATA);
    uKey = wParam | (lParam & 0xffff0000U);
    for (i = 0; i < 8; i++) {
        if (i != nLine && aKeyBindings[i].kb_uKey == uKey) {
            /* Another line has this key: it gets the old one */
            aKeyBindings[i].kb_uKey = aKeyBindings[nLine].kb_uKey;
            strcpy(aKeyBindings[i].kb_szName, aKeyBindings[nLine].kb_szName);
            SetDlgItemTextA(hSettingsPage, aKeyBindings[i].kb_dlgItem, aKeyBindings[i].kb_szName);
        }
    }
    GetKeyNameTextA(lParam & 0xffff0000U, aKeyBindings[nLine].kb_szName, 15);
    aKeyBindings[nLine].kb_uKey = uKey;
    SetWindowTextA(hWnd, aKeyBindings[nLine].kb_szName);
    return 0;
}

/* 0x407F80
   "Keyboard" page of the options */
int __stdcall WIN_KeyboardSettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    HWND hSheet;
    uint style;
    int i;

    hSettingsPage = hWnd;
    switch (msg) {
    case WM_NOTIFY:
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 104);
            break;
        case PSN_RESET:
            /* Cancel: old names and keys back */
            for (i = 0; i < 8; i++) {
                strcpy(aKeyBindings[i].kb_szName, aKeyBindings[i].kb_szOldName);
                aKeyBindings[i].kb_uKey = aKeyBindings[i].kb_uOldKey;
            }
            SetWindowLongA(hWnd, DWL_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
            SetWindowLongA(hWnd, DWL_MSGRESULT, 0);
            return 1;
        case PSN_SETACTIVE:
            /* Page shown: picture, no "?" button in the title bar */
            hDlgLogoBitmap =
                WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_KEYBOARD_PAGE), &hDlgLogoPalette);
            hSheet = GetParent(hWnd);
            style = GetWindowLongA(hSheet, GWL_EXSTYLE);
            hSheet = GetParent(hWnd);
            SetWindowLongA(hSheet, GWL_EXSTYLE, style & ~WS_EX_CONTEXTHELP);
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 104);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hWnd, IDC_KEYBOARD_LOGO), GWL_WNDPROC, (LONG)WIN_AboutLogoWndProc);
        for (i = 0; i < 8; i++) {
            /* Remember names and keys for Cancel */
            strcpy(aKeyBindings[i].kb_szOldName, aKeyBindings[i].kb_szName);
            aKeyBindings[i].kb_uOldKey = aKeyBindings[i].kb_uKey;
            SendDlgItemMessageA(hWnd, aKeyBindings[i].kb_dlgItem, WM_SETTEXT, 0, (LPARAM)aKeyBindings[i].kb_szName);
            /* The game reads the keys of the edit field itself */
            pfnOldEditProc = (WNDPROC)SetWindowLongA(GetDlgItem(hWnd, aKeyBindings[i].kb_dlgItem), GWL_WNDPROC,
                                                     (LONG)WIN_KeyEditWndProc);
            SetWindowLongA(GetDlgItem(hWnd, aKeyBindings[i].kb_dlgItem), GWL_USERDATA, i);
        }
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == 0 && LOWORD(wParam) == IDC_KEY_DEFAULTS) {
            /* Scan code (upper half) and key code: arrows, X, Z, C, V */
            aKeyBindings[0].kb_uKey = 0x9480000 | VK_UP;
            aKeyBindings[1].kb_uKey = 0x9500000 | VK_DOWN;
            aKeyBindings[2].kb_uKey = 0x94b0000 | VK_LEFT;
            aKeyBindings[3].kb_uKey = 0x94d0000 | VK_RIGHT;
            aKeyBindings[4].kb_uKey = 0x82d0000 | 'X';
            aKeyBindings[5].kb_uKey = 0x82c0000 | 'Z';
            aKeyBindings[6].kb_uKey = 0x82e0000 | 'C';
            aKeyBindings[7].kb_uKey = 0x82f0000 | 'V';
            for (i = 0; i < 8; i++) {
                GetKeyNameTextA(aKeyBindings[i].kb_uKey & 0xffff0000, aKeyBindings[i].kb_szName, 15);
                SetDlgItemTextA(hWnd, aKeyBindings[i].kb_dlgItem, aKeyBindings[i].kb_szName);
            }
        }
    }
    return 0;
}

/* 0x408350
   Edit field of the Controller page: ignores the keyboard */
int __stdcall WIN_JoyEditWndProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    if (msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_SYSKEYDOWN) {
        return 0;
    }
    return CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
}

/* 0x4083A0
   "Controller" page of the options */
int __stdcall WIN_ControllerSettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    HWND hSheet;
    uint style;
    LONG nLine;
    uint uButton;
    int i;
    JOYINFO joyPos;
    JOYCAPSA joyCaps;

    hSettingsPage = hWnd;
    switch (msg) {
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 103);
        break;
    case WM_NOTIFY:
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, 103);
            break;
        case PSN_RESET:
            /* Cancel: old names and buttons back */
            for (i = 0; i < 4; i++) {
                strcpy(aJoyBindings[i].kb_szName, aJoyBindings[i].kb_szOldName);
                aJoyBindings[i].kb_uKey = aJoyBindings[i].kb_uOldKey;
            }
            iDlgJoystickId = iJoystickId;
            hJoyPollWindow = NULL;
            SetWindowLongA(hWnd, DWL_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
            SetWindowLongA(hWnd, DWL_MSGRESULT, 0);
            hJoyPollWindow = NULL;
            return 1;
        case PSN_SETACTIVE:
            hDlgLogoBitmap =
                WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_CONTROLLER_PAGE), &hDlgLogoPalette);
            hSheet = GetParent(hWnd);
            style = GetWindowLongA(hSheet, GWL_EXSTYLE);
            hSheet = GetParent(hWnd);
            SetWindowLongA(hSheet, GWL_EXSTYLE, style & ~WS_EX_CONTEXTHELP);
            /* Page shown: look for joystick 1 */
            bJoystickPresent = 0;
            if (joyGetNumDevs() != 0 && joyGetDevCapsA(JOYSTICKID1, &joyCaps, sizeof(joyCaps)) == JOYERR_NOERROR &&
                joyGetPos(JOYSTICKID1, &joyPos) == JOYERR_NOERROR) {
                bJoystickPresent = 1;
                nJoyCenterX = (joyCaps.wXmax - joyCaps.wXmin) >> 1;
                nJoyDeadZoneX = (joyCaps.wXmax - joyCaps.wXmin) / 5;
                nJoyCenterY = (joyCaps.wYmax - joyCaps.wYmin) >> 1;
                /* (Bug: subtracts the minimum of X, not of Y) */
                nJoyDeadZoneY = (joyCaps.wYmax - joyCaps.wXmin) / 5;
            }
            if (bJoystickPresent == 0) {
                iDlgJoystickId = -1;
                CheckDlgButton(hWnd, IDC_USE_JOYSTICK, 0);
                EnableWindow(GetDlgItem(hWnd, IDC_USE_JOYSTICK), 0);
            }
            else {
                hJoyPollWindow = hWnd;
                EnableWindow(GetDlgItem(hWnd, IDC_USE_JOYSTICK), 1);
                CheckDlgButton(hWnd, IDC_USE_JOYSTICK, iDlgJoystickId != -1);
            }
        }
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc =
            (WNDPROC)SetWindowLongA(GetDlgItem(hWnd, IDC_CONTROLLER_LOGO), GWL_WNDPROC, (LONG)WIN_AboutLogoWndProc);
        for (i = 0; i < 4; i++) {
            if (aJoyBindings[i].kb_uKey == 0) {
                aJoyBindings[i].kb_szName[0] = '\0';
            }
            else {
                wsprintfA(aJoyBindings[i].kb_szName, szButtonNameFormat, UTL_LowestBit(aJoyBindings[i].kb_uKey) + 1);
            }
            strcpy(aJoyBindings[i].kb_szOldName, aJoyBindings[i].kb_szName);
            aJoyBindings[i].kb_uOldKey = aJoyBindings[i].kb_uKey;
            SetDlgItemTextA(hWnd, aJoyBindings[i].kb_dlgItem, aJoyBindings[i].kb_szName);
            /* Edit fields ignore the keyboard */
            pfnOldEditProc = (WNDPROC)SetWindowLongA(GetDlgItem(hWnd, aJoyBindings[i].kb_dlgItem), GWL_WNDPROC,
                                                     (LONG)WIN_JoyEditWndProc);
            SetWindowLongA(GetDlgItem(hWnd, aJoyBindings[i].kb_dlgItem), GWL_USERDATA, i);
        }
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == 0) {
            if (LOWORD(wParam) == IDC_JOY_CONTROL_PANEL) {
                memset(&oJoyCplStartup, 0, sizeof(oJoyCplStartup));
                oJoyCplStartup.cb = sizeof(oJoyCplStartup);
                if (CreateProcessA(NULL, "control joy.cpl", NULL, NULL, 0, 0, NULL, NULL, &oJoyCplStartup,
                                   &oJoyCplProcess) != 0) {
                    CloseHandle(oJoyCplProcess.hThread);
                    CloseHandle(oJoyCplProcess.hProcess);
                }
                return 0;
            }
            if (LOWORD(wParam) == IDC_JOY_DEFAULTS) {
                aJoyBindings[0].kb_uKey = JOY_BUTTON2;
                aJoyBindings[1].kb_uKey = JOY_BUTTON3;
                aJoyBindings[2].kb_uKey = JOY_BUTTON1;
                aJoyBindings[3].kb_uKey = JOY_BUTTON4;
                for (i = 0; i < 4; i++) {
                    wsprintfA(aJoyBindings[i].kb_szName, szButtonNameFormat,
                              UTL_LowestBit(aJoyBindings[i].kb_uKey) + 1);
                }
                for (i = 0; i < 4; i++) {
                    SetDlgItemTextA(hWnd, aJoyBindings[i].kb_dlgItem, aJoyBindings[i].kb_szName);
                }
            }
        }
        if (wParam == IDC_USE_JOYSTICK) {
            iDlgJoystickId = iDlgJoystickId == -1 ? 0 : -1;
        }
        break;
    case WM_GEX_JOY_BUTTON:
        /* From WIN_VblankTimerProc: the button goes to the line with the focus */
        if (GetFocus() != NULL && (void *)GetWindowLongA(GetFocus(), GWL_WNDPROC) == WIN_JoyEditWndProc) {
            nLine = GetWindowLongA(GetFocus(), GWL_USERDATA);
            uButton = 1 << ((wParam - 1) & 0x1f);
            for (i = 0; i < 4; i++) {
                if (i != nLine && aJoyBindings[i].kb_uKey == uButton) {
                    /* Another line has this button: it gets the old one */
                    strcpy(aJoyBindings[i].kb_szName, aJoyBindings[nLine].kb_szName);
                    aJoyBindings[i].kb_uKey = aJoyBindings[nLine].kb_uKey;
                    SetDlgItemTextA(hWnd, aJoyBindings[i].kb_dlgItem, aJoyBindings[i].kb_szName);
                }
            }
            wsprintfA(aJoyBindings[nLine].kb_szName, szButtonNameFormat, wParam);
            SetDlgItemTextA(hWnd, aJoyBindings[nLine].kb_dlgItem, aJoyBindings[nLine].kb_szName);
            aJoyBindings[nLine].kb_uKey = uButton;
        }
    }
    return 0;
}

/* 0x408A30
   Draws the triangle next to a volume slider */
LRESULT __stdcall WIN_VolumeWedgeWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    HDC hdc;
    int oldMapMode;
    HPEN hLightPen;
    HPEN hShadowPen;
    HGDIOBJ hOldPen;
    RECT rect;
    PAINTSTRUCT paint;

    if (Msg == WM_PAINT) {
        hdc = BeginPaint(hWnd, &paint);
        oldMapMode = SetMapMode(hdc, MM_TEXT);
        GetClientRect(hWnd, &rect);
        hLightPen = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNHIGHLIGHT));
        hShadowPen = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNSHADOW));
        hOldPen = SelectObject(hdc, hShadowPen);
        MoveToEx(hdc, rect.right, 0, NULL);
        LineTo(hdc, rect.right, rect.bottom);
        SelectObject(hdc, hLightPen);
        LineTo(hdc, 0, 0);
        LineTo(hdc, rect.right, 0);
        SelectObject(hdc, hOldPen);
        DeleteObject(hLightPen);
        DeleteObject(hShadowPen);
        SetMapMode(hdc, oldMapMode);
        EndPaint(hWnd, &paint);
        return 0;
    }
    if (Msg == WM_ERASEBKGND) {
        return 0;
    }
    return CallWindowProcA(pfnOldVolumeWedgeProc, hWnd, Msg, wParam, lParam);
}

/* 0x408B60
   Reads version, keys, joystick, volumes, screen mode and window position from Software\Microsoft\Games\GEX */
int WIN_LoadSettingsFromRegistry(void)
{
    HKEY hRoot;
    HKEY hKey;
    int i;
    int x;
    int y;
    DWORD type;
    DWORD cbValue;
    DWORD cbData;
    RECT rect;
    BYTE data[64];

    /* Same place as in WIN_SaveSettingsToRegistry */
    cbValue = 4;
    hRoot = (GetVersion() & 0x80000000) == 0 ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    RegOpenKeyA(hRoot, "Software\\Microsoft\\Games\\GEX", &hKey);
    data[0] = '\0';
    dVersion = 1.0;
    cbData = 64;
    RegQueryValueExA(hKey, "Version", NULL, &type, data, &cbData);
    if (data[0] != '\0') {
        dVersion = atof((char *)data);
    }
    cbData = 24;
    RegQueryValueExA(hKey, "ProductID", NULL, &type, (LPBYTE)szProductID, &cbData);
    for (i = 0; i < 8; i++) {
        RegQueryValueExA(hKey, aKeyBindings[i].kb_szRegName, NULL, &type, (LPBYTE)&aKeyBindings[i].kb_uKey, &cbValue);
        GetKeyNameTextA(aKeyBindings[i].kb_uKey & 0xffff0000, aKeyBindings[i].kb_szName, 15);
    }
    for (i = 0; i < 4; i++) {
        RegQueryValueExA(hKey, aJoyBindings[i].kb_szRegName, NULL, &type, (LPBYTE)&aJoyBindings[i].kb_uKey, &cbValue);
    }
    iJoystickId = 0;
    RegQueryValueExA(hKey, "Joy_ID", NULL, &type, (LPBYTE)&iJoystickId, &cbValue);
    if (iJoystickId != 0 && iJoystickId != -1) {
        iJoystickId = -1;
    }
    /* Default: 320 x 224 in the middle of the screen */
    x = GetSystemMetrics(SM_CXSCREEN);
    x = (x - 320) / 2;
    y = GetSystemMetrics(SM_CYSCREEN);
    rect.left = x;
    rect.right = x + 320;
    rect.top = (y - 240) / 2;
    rect.bottom = rect.top + 224;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 1);
    iWindowClientW = rect.right - rect.left;
    nWindowFrameWidth = (iWindowClientW - 320) / 2;
    iWindowLeft = rect.left - nWindowFrameWidth;
    iWindowTop = rect.top;
    iWindowClientH = rect.bottom - rect.top;
    RegQueryValueExA(hKey, "Window_SizeX", NULL, &type, (LPBYTE)&iWindowClientW, &cbValue);
    RegQueryValueExA(hKey, "Window_SizeY", NULL, &type, (LPBYTE)&iWindowClientH, &cbValue);
    RegQueryValueExA(hKey, "Window_TopX", NULL, &type, (LPBYTE)&iWindowLeft, &cbValue);
    RegQueryValueExA(hKey, "Window_TopY", NULL, &type, (LPBYTE)&iWindowTop, &cbValue);
    /* Default again if the window would not be on the screen */
    if (iWindowLeft + iWindowClientW > GetSystemMetrics(SM_CXSCREEN) ||
        iWindowTop + iWindowClientH > GetSystemMetrics(SM_CYSCREEN)) {
        iWindowLeft = rect.left - nWindowFrameWidth;
        iWindowTop = rect.top;
        iWindowClientW = rect.right - rect.left;
        iWindowClientH = rect.bottom - rect.top;
    }
    /* Defaults, kept when the value is missing */
    nOptionSfxVolume = 100;
    RegQueryValueExA(hKey, "Volume_Effects", NULL, &type, (LPBYTE)&nOptionSfxVolume, &cbValue);
    nOptionVoiceVolume = 100;
    RegQueryValueExA(hKey, "Volume_Voice", NULL, &type, (LPBYTE)&nOptionVoiceVolume, &cbValue);
    nOptionMusicVolume = 80;
    RegQueryValueExA(hKey, "Volume_Music", NULL, &type, (LPBYTE)&nOptionMusicVolume, &cbValue);
    bOptionSfx = 1;
    bOptionVoice = 1;
    bOptionMusic = 1;
    RegQueryValueExA(hKey, "Option_Effects", NULL, &type, (LPBYTE)&bOptionSfx, &cbValue);
    RegQueryValueExA(hKey, "Option_Voice", NULL, &type, (LPBYTE)&bOptionVoice, &cbValue);
    RegQueryValueExA(hKey, "Option_Music", NULL, &type, (LPBYTE)&bOptionMusic, &cbValue);
    bStartFullScreen = 1;
    RegQueryValueExA(hKey, "Option_FullScreen", NULL, &type, (LPBYTE)&bStartFullScreen, &cbValue);
    return RegCloseKey(hKey);
}

/* 0x408F40
   Writes version, keys, joystick, volumes, screen mode and window position to Software\Microsoft\Games\GEX */
void WIN_SaveSettingsToRegistry(void)
{
    HKEY hRoot;
    HKEY hKey;
    int length;
    int i;
    int sizeX;
    int sizeY;
    int topX;
    int topY;
    WINDOWPLACEMENT placement;
    char version[64];

    /* Windows NT: HKEY_CURRENT_USER, Windows 95: HKEY_LOCAL_MACHINE */
    hRoot = (GetVersion() & 0x80000000) == 0 ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    RegCreateKeyA(hRoot, "Software\\Microsoft\\Games\\GEX", &hKey);
    length = wsprintfA(version, "%d.%d", 1, 0);
    RegSetValueExA(hKey, "Version", 0, REG_SZ, (BYTE *)version, length + 1);
    for (i = 0; i < 8; i++) {
        RegSetValueExA(hKey, aKeyBindings[i].kb_szRegName, 0, REG_DWORD, (BYTE *)&aKeyBindings[i].kb_uKey, 4);
    }
    for (i = 0; i < 4; i++) {
        RegSetValueExA(hKey, aJoyBindings[i].kb_szRegName, 0, REG_DWORD, (BYTE *)&aJoyBindings[i].kb_uKey, 4);
    }
    RegSetValueExA(hKey, "Joy_ID", 0, REG_DWORD, (BYTE *)&iJoystickId, 4);
    if (hMainWindow != NULL) {
        memset(&placement, 0, sizeof(placement));
        placement.length = sizeof(placement);
        GetWindowPlacement(hMainWindow, &placement);
        /* Size and place of the window */
        sizeX = placement.rcNormalPosition.right - placement.rcNormalPosition.left;
        topX = placement.rcNormalPosition.left;
        sizeY = placement.rcNormalPosition.bottom - placement.rcNormalPosition.top;
        topY = placement.rcNormalPosition.top;
        RegSetValueExA(hKey, "Window_SizeX", 0, REG_DWORD, (BYTE *)&sizeX, 4);
        RegSetValueExA(hKey, "Window_SizeY", 0, REG_DWORD, (BYTE *)&sizeY, 4);
        RegSetValueExA(hKey, "Window_TopX", 0, REG_DWORD, (BYTE *)&topX, 4);
        RegSetValueExA(hKey, "Window_TopY", 0, REG_DWORD, (BYTE *)&topY, 4);
    }
    RegSetValueExA(hKey, "Volume_Effects", 0, REG_DWORD, (BYTE *)&nOptionSfxVolume, 4);
    RegSetValueExA(hKey, "Volume_Voice", 0, REG_DWORD, (BYTE *)&nOptionVoiceVolume, 4);
    RegSetValueExA(hKey, "Volume_Music", 0, REG_DWORD, (BYTE *)&nOptionMusicVolume, 4);
    RegSetValueExA(hKey, "Option_Effects", 0, REG_DWORD, (BYTE *)&bOptionSfx, 4);
    RegSetValueExA(hKey, "Option_Voice", 0, REG_DWORD, (BYTE *)&bOptionVoice, 4);
    RegSetValueExA(hKey, "Option_Music", 0, REG_DWORD, (BYTE *)&bOptionMusic, 4);
    RegSetValueExA(hKey, "Option_FullScreen", 0, REG_DWORD, (BYTE *)&bStartFullScreen, 4);
    RegFlushKey(hKey);
    RegCloseKey(hKey);
}
