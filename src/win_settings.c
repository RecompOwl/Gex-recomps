#include "gex.h"

/* 0x406FE0
   Options window with four pages (0 display, 1 sound, 2 controller, 3 keyboard) */
int WIN_ShowSettingsDialog(uint startPage)
{
    INT_PTR result;
    uint mode;
    PROPSHEETHEADERA_V1 header;
    PROPSHEETPAGEA_V1 aPages[4];
    JOYCAPSA pjc;
    int percent;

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
    aPages[0].hInstance = hAppInstance;
    aPages[0].hIcon = NULL;
    aPages[0].dwSize = 40;
    aPages[0].dwFlags = 0x28;
    aPages[0].lParam = 0;
    aPages[1].dwSize = 40;
    aPages[1].dwFlags = 0x28;
    aPages[1].hInstance = hAppInstance;
    aPages[0].pszTemplate = MAKEINTRESOURCEA(111);
    aPages[0].pfnDlgProc = (DLGPROC)WIN_DisplaySettingsDlgProc;
    aPages[0].pszTitle = szDisplayPageTitle;
    aPages[1].hIcon = NULL;
    aPages[1].lParam = 0;
    aPages[2].dwSize = 40;
    aPages[2].dwFlags = 0x28;
    aPages[1].pszTemplate = MAKEINTRESOURCEA(110);
    aPages[2].hInstance = hAppInstance;
    aPages[2].hIcon = NULL;
    aPages[1].pfnDlgProc = (DLGPROC)WIN_SoundSettingsDlgProc;
    aPages[1].pszTitle = szSoundPageTitle;
    aPages[2].lParam = 0;
    aPages[3].dwSize = 40;
    aPages[3].dwFlags = 0x28;
    aPages[3].hInstance = hAppInstance;
    aPages[2].pszTemplate = MAKEINTRESOURCEA(113);
    aPages[2].pfnDlgProc = (DLGPROC)WIN_ControllerSettingsDlgProc;
    aPages[2].pszTitle = szControllerPageTitle;
    aPages[3].hIcon = NULL;
    aPages[3].lParam = 0;
    aPages[3].pszTemplate = MAKEINTRESOURCEA(112);
    header.dwSize = 40;
    aPages[3].pfnDlgProc = (DLGPROC)WIN_KeyboardSettingsDlgProc;
    aPages[3].pszTitle = szKeyboardPageTitle;
    header.dwFlags = 0x288;
    header.hwndParent = hMainWindow;
    header.hInstance = hAppInstance;
    header.ppsp = (LPCPROPSHEETPAGEA)aPages;
    header.hIcon = NULL;
    header.pszCaption = szOptionsTitle;
    header.nPages = 4;
    header.nStartPage = startPage;
    result = PropertySheetA((LPCPROPSHEETHEADERA)&header);
    if (iDlgDisplayMode == 1 && iDlgOldDisplayMode != 1) {
        GFX_ChangeResolution(320, 224);
    }
    if (iDlgDisplayMode == 2 && iDlgOldDisplayMode != 2) {
        GFX_ChangeResolution(640, 448);
    }
    if (iDlgDisplayMode == 3 && iDlgOldDisplayMode != 3) {
        if (bGameActive == 0) {
            mode = 1;
        }
        else {
            mode = 2;
        }
        GFX_SetScreenMode(mode);
    }
    bOptionSfx = bDlgSfx;
    bOptionVoice = bDlgVoice;
    bOptionMusic = bDlgMusic;
    nOptionSfxVolume = nDlgSfxVolume;
    nOptionVoiceVolume = nDlgVoiceVolume;
    nOptionMusicVolume = nDlgMusicVolume;
    iJoystickId = iDlgJoystickId;
    if (bJoystickPresent != 0) {
        joyGetDevCapsA(iDlgJoystickId, &pjc, 404);
        nJoyCenterX = (pjc.wXmax - pjc.wXmin) >> 1;
        nJoyCenterY = (pjc.wYmax - pjc.wYmin) >> 1;
        nJoyDeadZoneX = (pjc.wXmax - pjc.wXmin) / 5;
        /* (Bug: subtracts the minimum of X, not of Y) */
        nJoyDeadZoneY = (pjc.wYmax - pjc.wXmin) / 5;
    }
    if (bOptionSfx == 0) {
        percent = 0;
    }
    else {
        percent = nOptionSfxVolume;
    }
    SND_SetSfxVolume(percent, 0);
    if (bOptionVoice == 0) {
        percent = 0;
    }
    else {
        percent = nOptionVoiceVolume;
    }
    SND_SetVoiceVolume(percent, 0);
    if (bOptionMusic == 0) {
        percent = 0;
    }
    else {
        percent = nOptionMusicVolume;
    }
    SND_SetMusicVolume(percent, 0);
    return result;
}

/* 0x407330
   "Display" page of the options */
int __stdcall WIN_DisplaySettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    UINT bCurrent;
    UINT bSmall;
    UINT bLarge;
    UINT bFull;
    HWND hSheet;
    uint style;
    uint newStyle;
    HWND hSheet2;
    HWND hLogo;
    CHAR String[128];
    char newText[128];
    char fullscreenText[128];
    int button;
    int index;
    int index2;
    int index3;
    void *pfnNewProc;

    switch (msg) {
    case WM_NOTIFY:
        /* Property sheet messages */
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, 1, 101);
            break;
        case PSN_RESET:
            /* Cancel */
            iDlgDisplayMode = 0;
            SetWindowLongA(hWnd, 0, 1);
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
            bCurrent = IsDlgButtonChecked(hWnd, 1017);
            if (bCurrent != 0) {
                iDlgDisplayMode = 0;
            }
            bSmall = IsDlgButtonChecked(hWnd, 1018);
            if (bSmall != 0) {
                iDlgDisplayMode = 1;
            }
            bLarge = IsDlgButtonChecked(hWnd, 1019);
            if (bLarge != 0) {
                iDlgDisplayMode = 2;
            }
            bFull = IsDlgButtonChecked(hWnd, 1020);
            if (bFull != 0) {
                iDlgDisplayMode = 3;
            }
            SetWindowLongA(hWnd, 0, (uint)(lParam->code == PSN_APPLY));
            return (uint)(lParam->code != PSN_APPLY);
        case PSN_SETACTIVE:
            /* Page shown: picture, no help button in the title bar */
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, (char *)119, &hDlgLogoPalette);
            index3 = -20;
            hSheet = GetParent(hWnd);
            style = GetWindowLongA(hSheet, index3);
            newStyle = style & 0xfffffbff;
            index2 = -20;
            hSheet2 = GetParent(hWnd);
            SetWindowLongA(hSheet2, index2, newStyle);
            if (bDlgWindowSizeShown == 0) {
                /* Adds the current size to the first choice */
                bDlgWindowSizeShown = 1;
                GetDlgItemTextA(hWnd, 1017, String, 128);
                if (iScreenMode == 0) {
                    wsprintfA(newText, "%s (%d x %d)", String, iWindowClientW, iWindowClientH);
                }
                else {
                    GetDlgItemTextA(hWnd, 1020, fullscreenText, 128);
                    wsprintfA(newText, "%s (%s)", String, fullscreenText);
                }
                SetDlgItemTextA(hWnd, 1017, newText);
            }
            button = iDlgDisplayMode + 1017;
            goto LAB_004075ff;
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, 1, 101);
        break;
    case WM_INITDIALOG:
        pfnNewProc = WIN_AboutLogoWndProc;
        index = -4;
        hLogo = GetDlgItem(hWnd, 1045);
        pfnOldDlgLogoProc = (WNDPROC)SetWindowLongA(hLogo, index, (LONG)pfnNewProc);
        return 1;
    case WM_COMMAND:
        if ((short)(wParam >> 16) != 0) {
            return 0;
        }
        if ((short)wParam != 1052) {
            return 0;
        }
        /* Click on the fullscreen picture */
        button = 1020;
        iDlgDisplayMode = 3;
    LAB_004075ff:
        CheckRadioButton(hWnd, 1017, 1020, button);
    }
    return 0;
}

/* 0x407710
   "Sound" page: changes can be heard at once, Cancel brings the old values back */
int __stdcall WIN_SoundSettingsDlgProc(HWND hDlg, UINT msg, uint wParam, NMHDR *lParam)
{
    uint style;
    HWND hCtrl;
    LRESULT pos;
    int value;
    int percent;
    BOOL bEnable;
    WPARAM bRedraw;
    LPARAM lPos;
    void *pfnWndProc;
    UINT uMsg;

    switch (msg) {
    case WM_NOTIFY:
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, 1, 102);
            break;
        case PSN_RESET:
            bDlgSfx = bOptionSfx;
            bDlgVoice = bOptionVoice;
            bDlgMusic = bOptionMusic;
            nDlgSfxVolume = nOptionSfxVolume;
            nDlgVoiceVolume = nOptionVoiceVolume;
            nDlgMusicVolume = nOptionMusicVolume;
            SetWindowLongA(hDlg, 0, 1);
            return 0;
        case PSN_KILLACTIVE:
            if (hDlgLogoBitmap != NULL) {
                DeleteObject(hDlgLogoBitmap);
                hDlgLogoBitmap = NULL;
            }
            if (hDlgLogoPalette != NULL) {
                DeleteObject(hDlgLogoPalette);
                hDlgLogoPalette = NULL;
            }
            SetWindowLongA(hDlg, 0, (uint)(lParam->code == PSN_APPLY));
            return (uint)(lParam->code != PSN_APPLY);
        case PSN_SETACTIVE:
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, (char *)120, &hDlgLogoPalette);
            value = -20;
            hCtrl = GetParent(hDlg);
            style = GetWindowLongA(hCtrl, value);
            /* No "?" button in the title bar (WS_EX_CONTEXTHELP) */
            style &= 0xfffffbff;
            value = -20;
            hCtrl = GetParent(hDlg);
            SetWindowLongA(hCtrl, value, style);
            lPos = 0x640000;
            bRedraw = 1;
            uMsg = TBM_SETRANGE;
            hCtrl = GetDlgItem(hDlg, IDC_SFX_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, lPos);
            /* The sliders stand upright: 0 = top = full volume */
            value = 100 - nDlgSfxVolume;
            bRedraw = 1;
            uMsg = TBM_SETPOS;
            hCtrl = GetDlgItem(hDlg, IDC_SFX_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, value);
            lPos = 0x640000;
            bRedraw = 1;
            uMsg = TBM_SETRANGE;
            hCtrl = GetDlgItem(hDlg, IDC_VOICE_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, lPos);
            value = 100 - nDlgVoiceVolume;
            bRedraw = 1;
            uMsg = TBM_SETPOS;
            hCtrl = GetDlgItem(hDlg, IDC_VOICE_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, value);
            lPos = 0x640000;
            bRedraw = 1;
            uMsg = TBM_SETRANGE;
            hCtrl = GetDlgItem(hDlg, IDC_MUSIC_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, lPos);
            value = 100 - nDlgMusicVolume;
            bRedraw = 1;
            uMsg = TBM_SETPOS;
            hCtrl = GetDlgItem(hDlg, IDC_MUSIC_SLIDER);
            SendMessageA(hCtrl, uMsg, bRedraw, value);
            CheckDlgButton(hDlg, IDC_SFX_CHECK, bDlgSfx);
            CheckDlgButton(hDlg, IDC_VOICE_CHECK, bDlgVoice);
            CheckDlgButton(hDlg, IDC_MUSIC_CHECK, bDlgMusic);
            /* No sound: everything on the page is grey */
            if (pDirectSound == NULL) {
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_SFX_SLIDER);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_VOICE_SLIDER);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_MUSIC_SLIDER);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_SFX_CHECK);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_VOICE_CHECK);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_MUSIC_CHECK);
                EnableWindow(hCtrl, bEnable);
                bEnable = 0;
                hCtrl = GetDlgItem(hDlg, IDC_DEFAULTS);
                EnableWindow(hCtrl, bEnable);
                return 0;
            }
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, 1, 102);
        return 0;
    case WM_INITDIALOG:
        pfnWndProc = WIN_AboutLogoWndProc;
        value = -4;
        hCtrl = GetDlgItem(hDlg, 1046);
        pfnOldDlgLogoProc = (WNDPROC)SetWindowLongA(hCtrl, value, (LONG)pfnWndProc);
        pfnWndProc = WIN_VolumeWedgeWndProc;
        value = -4;
        hCtrl = GetDlgItem(hDlg, 1049);
        pfnOldVolumeWedgeProc = (WNDPROC)SetWindowLongA(hCtrl, value, (LONG)pfnWndProc);
        pfnWndProc = WIN_VolumeWedgeWndProc;
        value = -4;
        hCtrl = GetDlgItem(hDlg, 1050);
        pfnOldVolumeWedgeProc = (WNDPROC)SetWindowLongA(hCtrl, value, (LONG)pfnWndProc);
        pfnWndProc = WIN_VolumeWedgeWndProc;
        value = -4;
        hCtrl = GetDlgItem(hDlg, 1051);
        pfnOldVolumeWedgeProc = (WNDPROC)SetWindowLongA(hCtrl, value, (LONG)pfnWndProc);
        return 1;
    case WM_COMMAND:
        if ((short)(wParam >> 16) == 0) {
            switch (wParam & 0xffff) {
            case 0x3fd:
                goto sw_caseD_3fd;
            case 0x3fe:
                bDlgVoice = IsDlgButtonChecked(hDlg, IDC_VOICE_CHECK);
                if (bDlgVoice == 0) {
                    SND_SetVoiceVolume(0, 1);
                    return 0;
                }
                SND_SetVoiceVolume(nDlgVoiceVolume, 1);
                return 0;
            case 0x3ff:
                bDlgMusic = IsDlgButtonChecked(hDlg, IDC_MUSIC_CHECK);
                if (bDlgMusic == 0) {
                    SND_SetMusicVolume(0, 1);
                    return 0;
                }
                SND_SetMusicVolume(nDlgMusicVolume, 1);
                return 0;
            default:
                return 0;
            case 0x403:
                bDlgSfx = 1;
                bDlgVoice = 1;
                bDlgMusic = 1;
                nDlgSfxVolume = 100;
                /* Defaults: 100, 100, music 80 */
                nDlgVoiceVolume = 100;
                nDlgMusicVolume = 80;
                CheckDlgButton(hDlg, IDC_SFX_CHECK, 1);
                CheckDlgButton(hDlg, IDC_VOICE_CHECK, 1);
                CheckDlgButton(hDlg, IDC_MUSIC_CHECK, 1);
                lPos = 0;
                bRedraw = 1;
                uMsg = TBM_SETPOS;
                hCtrl = GetDlgItem(hDlg, IDC_SFX_SLIDER);
                SendMessageA(hCtrl, uMsg, bRedraw, lPos);
                lPos = 0;
                bRedraw = 1;
                uMsg = TBM_SETPOS;
                hCtrl = GetDlgItem(hDlg, IDC_VOICE_SLIDER);
                SendMessageA(hCtrl, uMsg, bRedraw, lPos);
                lPos = 20;
                bRedraw = 1;
                uMsg = TBM_SETPOS;
                hCtrl = GetDlgItem(hDlg, IDC_MUSIC_SLIDER);
                SendMessageA(hCtrl, uMsg, bRedraw, lPos);
                SND_SetSfxVolume(100, 0);
                SND_SetVoiceVolume(100, 0);
                SND_SetMusicVolume(80, 0);
                return 0;
            }
        }
        break;
    case WM_VSCROLL:
        pos = SendMessageA((HWND)lParam, TBM_GETPOS, 0, 0);
        /* You hear the new volume at once */
        percent = 100 - pos;
        value = GetDlgCtrlID((HWND)lParam);
        if (value == IDC_MUSIC_SLIDER) {
            nDlgMusicVolume = percent;
            if (bDlgMusic != 0) {
                SND_SetMusicVolume(percent, 1);
                return 0;
            }
        }
        else if (value == IDC_SFX_SLIDER) {
            nDlgSfxVolume = percent;
            if (bDlgSfx != 0) {
                SND_SetSfxVolume(percent, 1);
                return 0;
            }
        }
        else {
            if (value != IDC_VOICE_SLIDER) {
                return 0;
            }
            nDlgVoiceVolume = percent;
            if (bDlgVoice != 0) {
                SND_SetVoiceVolume(percent, 1);
            }
        }
        return 0;
    }
    return 0;
sw_caseD_3fd:
    bDlgSfx = IsDlgButtonChecked(hDlg, IDC_SFX_CHECK);
    if (bDlgSfx == 0) {
        SND_SetSfxVolume(0, 1);
        return 0;
    }
    SND_SetSfxVolume(nDlgSfxVolume, 1);
    return 0;
}

/* 0x407DE0
   Edit field of the Keyboard page: the next key becomes the binding. If another line has this key, that line
   gets the old key */
int __stdcall WIN_KeyEditWndProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    LRESULT result;
    int i;
    LONG nLine;
    uint *pKey;
    uint len;
    uint uKey;
    uint *pLineKey;
    char *src;
    char *dst;
    int n;
    char c;
    int *pNext;

    if (msg != WM_KEYDOWN) {
        if (msg == WM_CHAR) {
            return 0;
        }
        if (msg != WM_SYSKEYDOWN) {
            result = CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
            return result;
        }
    }
    if ((lParam & 0x20000000) != 0) {
        return 0;
    }
    i = 0;
    if (auBindableKeys[0] != 0) {
        pKey = auBindableKeys;
        do {
            if (CONTAINER_OF(pKey, KeyBinding, kb_uKey)->kb_uKey == wParam) {
                break;
            }
            pNext = &CONTAINER_OF(pKey, KeyBinding, kb_uKey)->kb_dlgItem;
            pKey = (uint *)&CONTAINER_OF(pKey, KeyBinding, kb_uKey)->kb_dlgItem;
            i++;
        } while (*pNext != 0);
    }
    /* Key is not allowed */
    if (auBindableKeys[i] == 0) {
        return 0;
    }
    nLine = GetWindowLongA(hWnd, -21);
    pLineKey = &aKeyBindings[0].kb_uKey;
    uKey = wParam | (lParam & 0xffff0000U);
    n = 0;
    do {
        if (n != nLine && CONTAINER_OF(pLineKey, KeyBinding, kb_uKey)->kb_uKey == uKey) {
            /* Another line has this key: it gets the old one */
            CONTAINER_OF(pLineKey, KeyBinding, kb_uKey)->kb_uKey = aKeyBindings[nLine].kb_uKey;
            len = 0xffffffff;
            src = aKeyBindings[nLine].kb_szName;
            do {
                dst = src;
                if (len == 0) {
                    break;
                }
                len--;
                dst = src + 1;
                c = *src;
                src = dst;
            } while (c != '\0');
            len = ~len;
            src = dst - len;
            dst = CONTAINER_OF(pLineKey, KeyBinding, kb_uKey)->kb_szName;
            memcpy(dst, src, len);
            SetDlgItemTextA(hSettingsPage, CONTAINER_OF(pLineKey, KeyBinding, kb_uKey)->kb_dlgItem,
                            CONTAINER_OF(pLineKey, KeyBinding, kb_uKey)->kb_szName);
        }
        pLineKey += 15;
        n++;
    } while (pLineKey != &aKeyBindings[8].kb_uKey);
    GetKeyNameTextA(lParam & 0xffff0000U, aKeyBindings[nLine].kb_szName, 15);
    aKeyBindings[nLine].kb_uKey = uKey;
    SetWindowTextA(hWnd, aKeyBindings[nLine].kb_szName);
    return 0;
}

/* 0x407F80
   "Keyboard" page of the options */
int __stdcall WIN_KeyboardSettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    HWND hItem;
    uint len;
    uint nDwords;
    char *name;
    int *pItem;
    int *pNextItem;
    char *oldName;
    char *newName;
    KeyBinding *pSrc;
    char *dst;
    char *nameEnd;
    char *strEnd;
    KeyBinding *pDst;
    char *pDefault;
    int dwNewLong;
    int iWndProc;
    int lineNo;
    int iWndProc2;
    int iExStyle2;
    int iExStyle;
    int nextPos;
    char *oldChar;
    char c;
    int nTemp;
    void *pfn;

    hSettingsPage = hWnd;
    switch (msg) {
    case WM_NOTIFY:
        switch (lParam->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, 1, 104);
            break;
        case PSN_RESET:
            name = (char *)aKeyBindings[0].kb_szName;
            do {
                len = 0xffffffff;
                pDst = CONTAINER_OF(name, KeyBinding, kb_szName);
                do {
                    pSrc = pDst;
                    if (len == 0) {
                        break;
                    }
                    len--;
                    pSrc = (KeyBinding *)(pDst->kb_szOldName + 1);
                    oldChar = pDst->kb_szOldName;
                    pDst = pSrc;
                } while (*oldChar != '\0');
                len = ~len;
                oldName = (char *)((int)pSrc - len);
                dst = name;
                for (nDwords = len >> 2; nDwords != 0; nDwords--) {
                    *(uint *)CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName = *(uint *)oldName;
                    oldName += 4;
                    dst = (char *)(CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName + 4);
                }
                nextPos = (int)(name + 3);
                for (len &= 3; len != 0; len--) {
                    CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName[0] = *oldName;
                    oldName++;
                    dst = (char *)(CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName + 1);
                }
                /* Cancel: old names and keys back */
                CONTAINER_OF(name, KeyBinding, kb_szName)->kb_uKey =
                    CONTAINER_OF(name, KeyBinding, kb_szName)->kb_uOldKey;
                name = (char *)(nextPos + 12);
            } while ((char *)(nextPos + 12) != aJoyBindings[0].kb_szName);
            SetWindowLongA(hWnd, 0, 1);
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
            SetWindowLongA(hWnd, 0, 0);
            return 1;
        case PSN_SETACTIVE:
            /* Page shown: picture, no help button in the title bar */
            hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, (char *)122, &hDlgLogoPalette);
            iExStyle = -20;
            hItem = GetParent(hWnd);
            len = GetWindowLongA(hItem, iExStyle);
            len &= 0xfffffbff;
            iExStyle2 = -20;
            hItem = GetParent(hWnd);
            SetWindowLongA(hItem, iExStyle2, len);
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, 1, 104);
        break;
    case WM_INITDIALOG:
        pfn = WIN_AboutLogoWndProc;
        iWndProc = -4;
        pItem = &aKeyBindings[0].kb_dlgItem;
        hItem = GetDlgItem(hWnd, 1044);
        pfnOldDlgLogoProc = (WNDPROC)SetWindowLongA(hItem, iWndProc, (LONG)pfn);
        dwNewLong = 0;
        do {
            len = 0xffffffff;
            nameEnd = CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_szName;
            do {
                strEnd = nameEnd;
                if (len == 0) {
                    break;
                }
                len--;
                strEnd = nameEnd + 1;
                c = *nameEnd;
                nameEnd = strEnd;
            } while (c != '\0');
            pNextItem = pItem + 15;
            len = ~len;
            newName = strEnd - len;
            pDst = CONTAINER_OF(pItem, KeyBinding, kb_dlgItem);
            for (nDwords = len >> 2; nDwords != 0; nDwords--) {
                *(uint *)pDst->kb_szOldName = *(uint *)newName;
                newName += 4;
                pDst = (KeyBinding *)(pDst->kb_szOldName + 4);
            }
            for (len &= 3; len != 0; len--) {
                pDst->kb_szOldName[0] = *newName;
                newName++;
                pDst = (KeyBinding *)(pDst->kb_szOldName + 1);
            }
            /* Remember names and keys for Cancel */
            CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_uOldKey =
                CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_uKey;
            SendDlgItemMessageA(hWnd, CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_dlgItem, 12, 0,
                                (LPARAM)CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_szName);
            /* The game reads the keys of the edit field itself */
            pfn = WIN_KeyEditWndProc;
            iWndProc2 = -4;
            hItem = GetDlgItem(hWnd, CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_dlgItem);
            pfnOldEditProc = (WNDPROC)SetWindowLongA(hItem, iWndProc2, (LONG)pfn);
            nTemp = -21;
            lineNo = dwNewLong;
            hItem = GetDlgItem(hWnd, CONTAINER_OF(pItem, KeyBinding, kb_dlgItem)->kb_dlgItem);
            SetWindowLongA(hItem, nTemp, lineNo);
            dwNewLong++;
            pItem = pNextItem;
        } while (pNextItem != &aKeyBindings[8].kb_dlgItem);
        return 1;
    case WM_COMMAND:
        if ((short)(wParam >> 16) == 0 && (short)wParam == 1028) {
            /* Button "Default" */
            aKeyBindings[0].kb_uKey = 0x9480026;
            aKeyBindings[1].kb_uKey = 0x9500028;
            aKeyBindings[2].kb_uKey = 0x94b0025;
            aKeyBindings[3].kb_uKey = 0x94d0027;
            aKeyBindings[4].kb_uKey = 0x82d0058;
            aKeyBindings[5].kb_uKey = 0x82c005a;
            aKeyBindings[6].kb_uKey = 0x82e0043;
            aKeyBindings[7].kb_uKey = 0x82f0056;
            pDefault = (char *)aKeyBindings[0].kb_szName;
            do {
                GetKeyNameTextA(CONTAINER_OF(pDefault, KeyBinding, kb_szName)->kb_uKey & 0xffff0000,
                                CONTAINER_OF(pDefault, KeyBinding, kb_szName)->kb_szName, 15);
                nTemp = (int)(pDefault + 3);
                SetDlgItemTextA(hWnd, CONTAINER_OF(pDefault, KeyBinding, kb_szName)->kb_dlgItem,
                                CONTAINER_OF(pDefault, KeyBinding, kb_szName)->kb_szName);
                pDefault = (char *)(nTemp + 12);
            } while ((char *)(nTemp + 12) != aJoyBindings[0].kb_szName);
        }
    }
    return 0;
}

/* 0x408350
   Edit field of the Controller page: ignores the keyboard */
int __stdcall WIN_JoyEditWndProc(HWND hWnd, UINT msg, uint wParam, int lParam)
{
    LRESULT result;

    if (msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_SYSKEYDOWN) {
        return 0;
    }
    result = CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
    return result;
}

/* 0x4083A0
   "Controller" page of the options */
int __stdcall WIN_ControllerSettingsDlgProc(HWND hWnd, UINT msg, uint wParam, NMHDR *lParam)
{
    UINT nDevices;
    MMRESULT mmResult;
    int button;
    BOOL bOk;
    int button1;
    int button2;
    int button3;
    int button4;
    HWND hItem;
    LONG nLine;
    uint uButton;
    uint len;
    char *name;
    char *pJoy;
    uint *pButton;
    char *oldName;
    char *str;
    char *newName;
    KeyBinding *pSrc;
    char *dst;
    char *strEnd;
    KeyBinding *pDst;
    char *nameEnd;
    int nIndex;
    int dwNewLong;
    int n;
    JOYINFO pji;
    JOYCAPSA pjc;
    int iWndProc;
    int iUserData;
    int iExStyle;
    int iWndProc2;
    int iExStyle2;
    int nextPos;
    char *oldChar;
    int nextJoy;
    char c;
    void *pfn;
    int value2;

    hSettingsPage = hWnd;
    if (msg < 84) {
        if (msg == WM_HELP) {
            WinHelpA(hMainWindow, szHelpFilePath, 1, 103);
        }
        else if (msg == WM_NOTIFY) {
            switch (lParam->code) {
            case PSN_HELP:
                WinHelpA(hMainWindow, szHelpFilePath, 1, 103);
                break;
            case PSN_RESET:
                name = (char *)aJoyBindings[0].kb_szName;
                do {
                    uButton = 0xffffffff;
                    pDst = CONTAINER_OF(name, KeyBinding, kb_szName);
                    do {
                        pSrc = pDst;
                        if (uButton == 0) {
                            break;
                        }
                        uButton--;
                        pSrc = (KeyBinding *)(pDst->kb_szOldName + 1);
                        oldChar = pDst->kb_szOldName;
                        pDst = pSrc;
                    } while (*oldChar != '\0');
                    uButton = ~uButton;
                    oldName = (char *)((int)pSrc - uButton);
                    dst = name;
                    for (len = uButton >> 2; len != 0; len--) {
                        *(uint *)CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName = *(uint *)oldName;
                        oldName += 4;
                        dst = (char *)(CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName + 4);
                    }
                    nextPos = (int)(name + 3);
                    for (uButton &= 3; uButton != 0; uButton--) {
                        CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName[0] = *oldName;
                        oldName++;
                        dst = (char *)(CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName + 1);
                    }
                    /* Cancel: old names and buttons back */
                    CONTAINER_OF(name, KeyBinding, kb_szName)->kb_uKey =
                        CONTAINER_OF(name, KeyBinding, kb_szName)->kb_uOldKey;
                    name = (char *)(nextPos + 12);
                } while ((uint *)(nextPos + 12) != (uint *)&aJoyBindings[4].kb_szName);
                iDlgJoystickId = iJoystickId;
                hJoyPollWindow = NULL;
                SetWindowLongA(hWnd, 0, 1);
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
                SetWindowLongA(hWnd, 0, 0);
                hJoyPollWindow = NULL;
                return 1;
            case PSN_SETACTIVE:
                hDlgLogoBitmap =
                    WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(IDB_CONTROLLER_PAGE), &hDlgLogoPalette);
                iExStyle2 = -20;
                hItem = GetParent(hWnd);
                uButton = GetWindowLongA(hItem, iExStyle2);
                uButton &= 0xfffffbff;
                iExStyle = -20;
                hItem = GetParent(hWnd);
                SetWindowLongA(hItem, iExStyle, uButton);
                bJoystickPresent = 0;
                nDevices = joyGetNumDevs();
                /* Page shown: look for joystick 1 */
                if (nDevices != 0) {
                    mmResult = joyGetDevCapsA(0, &pjc, 404);
                    if (mmResult == 0) {
                        mmResult = joyGetPos(0, &pji);
                        if (mmResult == 0) {
                            bJoystickPresent = 1;
                            nJoyCenterX = (pjc.wXmax - pjc.wXmin) >> 1;
                            nJoyDeadZoneX = (pjc.wXmax - pjc.wXmin) / 5;
                            nJoyCenterY = (pjc.wYmax - pjc.wYmin) >> 1;
                            /* (Bug: subtracts the minimum of X, not of Y) */
                            nJoyDeadZoneY = (pjc.wYmax - pjc.wXmin) / 5;
                        }
                    }
                }
                if (bJoystickPresent == 0) {
                    iDlgJoystickId = -1;
                    CheckDlgButton(hWnd, 1048, 0);
                    bOk = 0;
                    hItem = GetDlgItem(hWnd, 1048);
                    EnableWindow(hItem, bOk);
                }
                else {
                    bOk = 1;
                    hJoyPollWindow = hWnd;
                    hItem = GetDlgItem(hWnd, 1048);
                    EnableWindow(hItem, bOk);
                    CheckDlgButton(hWnd, 1048, (uint)(iDlgJoystickId != -1));
                }
            }
        }
    }
    else {
        if (msg == WM_INITDIALOG) {
            pfn = WIN_AboutLogoWndProc;
            iWndProc = -4;
            hItem = GetDlgItem(hWnd, 1043);
            pfnOldDlgLogoProc = (WNDPROC)SetWindowLongA(hItem, iWndProc, (LONG)pfn);
            dwNewLong = 0;
            pJoy = (char *)aJoyBindings[0].kb_szName;
            do {
                if (CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_uKey == 0) {
                    CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_szName[0] = 0;
                }
                else {
                    button = UTL_LowestBit(CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_uKey);
                    wsprintfA(CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_szName, szButtonNameFormat, button + 1);
                }
                uButton = 0xffffffff;
                dst = pJoy;
                do {
                    strEnd = dst;
                    if (uButton == 0) {
                        break;
                    }
                    uButton--;
                    strEnd = (char *)(CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName + 1);
                    str = CONTAINER_OF(dst, KeyBinding, kb_szName)->kb_szName;
                    dst = strEnd;
                } while (*str != '\0');
                uButton = ~uButton;
                nextJoy = (int)(pJoy + 3);
                str = (char *)((int)strEnd - uButton);
                pDst = CONTAINER_OF(pJoy, KeyBinding, kb_szName);
                for (len = uButton >> 2; len != 0; len--) {
                    *(uint *)pDst->kb_szOldName = *(uint *)str;
                    str += 4;
                    pDst = (KeyBinding *)(pDst->kb_szOldName + 4);
                }
                for (uButton &= 3; uButton != 0; uButton--) {
                    pDst->kb_szOldName[0] = *str;
                    str++;
                    pDst = (KeyBinding *)(pDst->kb_szOldName + 1);
                }
                CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_uOldKey =
                    CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_uKey;
                SetDlgItemTextA(hWnd, CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_dlgItem,
                                CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_szName);
                /* Edit fields ignore the keyboard */
                pfn = WIN_JoyEditWndProc;
                value2 = -4;
                hItem = GetDlgItem(hWnd, CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_dlgItem);
                pfnOldEditProc = (WNDPROC)SetWindowLongA(hItem, value2, (LONG)pfn);
                nIndex = -21;
                value2 = dwNewLong;
                hItem = GetDlgItem(hWnd, CONTAINER_OF(pJoy, KeyBinding, kb_szName)->kb_dlgItem);
                SetWindowLongA(hItem, nIndex, value2);
                dwNewLong++;
                pJoy = (char *)(nextJoy + 12);
            } while ((uint *)(nextJoy + 12) != (uint *)&aJoyBindings[4].kb_szName);
            return 1;
        }
        if (msg == WM_COMMAND) {
            if ((short)(wParam >> 16) == 0) {
                if ((short)wParam == 1026) {
                    memset(&oJoyCplStartup, 0, sizeof(oJoyCplStartup));
                    oJoyCplStartup.cb = 68;
                    bOk = CreateProcessA(NULL, "control joy.cpl", NULL, NULL, 0, 0, NULL, NULL, &oJoyCplStartup,
                                         &oJoyCplProcess);
                    if (bOk == 0) {
                        return 0;
                    }
                    CloseHandle(oJoyCplProcess.hThread);
                    CloseHandle(oJoyCplProcess.hProcess);
                    return 0;
                }
                if ((short)wParam == 1016) {
                    /* Button "Default" */
                    aJoyBindings[0].kb_uKey = 2;
                    aJoyBindings[1].kb_uKey = 4;
                    aJoyBindings[2].kb_uKey = 1;
                    aJoyBindings[3].kb_uKey = 8;
                    button1 = UTL_LowestBit(2);
                    wsprintfA(aJoyBindings[0].kb_szName, szButtonNameFormat, button1 + 1);
                    button2 = UTL_LowestBit(aJoyBindings[1].kb_uKey);
                    wsprintfA(aJoyBindings[1].kb_szName, szButtonNameFormat, button2 + 1);
                    button3 = UTL_LowestBit(aJoyBindings[2].kb_uKey);
                    wsprintfA(aJoyBindings[2].kb_szName, szButtonNameFormat, button3 + 1);
                    button4 = UTL_LowestBit(aJoyBindings[3].kb_uKey);
                    wsprintfA(aJoyBindings[3].kb_szName, szButtonNameFormat, button4 + 1);
                    SetDlgItemTextA(hWnd, aJoyBindings[0].kb_dlgItem, aJoyBindings[0].kb_szName);
                    SetDlgItemTextA(hWnd, aJoyBindings[1].kb_dlgItem, aJoyBindings[1].kb_szName);
                    SetDlgItemTextA(hWnd, aJoyBindings[2].kb_dlgItem, aJoyBindings[2].kb_szName);
                    SetDlgItemTextA(hWnd, aJoyBindings[3].kb_dlgItem, aJoyBindings[3].kb_szName);
                }
            }
            if (wParam == 1048) {
                iDlgJoystickId = (iDlgJoystickId == -1) - 1;
            }
        }
        else if (msg == WM_GEX_JOY_BUTTON) {
            hItem = GetFocus();
            if (hItem != NULL) {
                iWndProc2 = -4;
                hItem = GetFocus();
                if ((void *)GetWindowLongA(hItem, iWndProc2) == WIN_JoyEditWndProc) {
                    iUserData = -21;
                    hItem = GetFocus();
                    nLine = GetWindowLongA(hItem, iUserData);
                    /* WM_GEX_JOY_BUTTON from WIN_VblankTimerProc: the button goes to the line with the focus */
                    uButton = 1 << (((char)wParam - 1U) & 0x1f);
                    pButton = &aJoyBindings[0].kb_uKey;
                    n = 0;
                    do {
                        if (n != nLine && CONTAINER_OF(pButton, KeyBinding, kb_uKey)->kb_uKey == uButton) {
                            len = 0xffffffff;
                            nameEnd = aJoyBindings[nLine].kb_szName;
                            do {
                                str = nameEnd;
                                if (len == 0) {
                                    break;
                                }
                                len--;
                                str = nameEnd + 1;
                                c = *nameEnd;
                                nameEnd = str;
                            } while (c != '\0');
                            len = ~len;
                            newName = str - len;
                            str = CONTAINER_OF(pButton, KeyBinding, kb_uKey)->kb_szName;
                            memcpy(str, newName, len);
                            /* Another line has this button: it gets the old one */
                            CONTAINER_OF(pButton, KeyBinding, kb_uKey)->kb_uKey = aJoyBindings[nLine].kb_uKey;
                            SetDlgItemTextA(hWnd, CONTAINER_OF(pButton, KeyBinding, kb_uKey)->kb_dlgItem,
                                            CONTAINER_OF(pButton, KeyBinding, kb_uKey)->kb_szName);
                        }
                        pButton += 15;
                        n++;
                    } while (pButton != &aJoyBindings[4].kb_uKey);
                    wsprintfA(aJoyBindings[nLine].kb_szName, szButtonNameFormat, wParam);
                    SetDlgItemTextA(hWnd, aJoyBindings[nLine].kb_dlgItem, aJoyBindings[nLine].kb_szName);
                    aJoyBindings[nLine].kb_uKey = uButton;
                }
            }
        }
    }
    return 0;
}

/* 0x408A30
   Draws the triangle next to a volume slider */
LRESULT __stdcall WIN_VolumeWedgeWndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT result;
    HDC hdc;
    int oldMapMode;
    DWORD color;
    HPEN hLightPen;
    HPEN hShadowPen;
    HGDIOBJ hOldPen;
    RECT rect;
    PAINTSTRUCT paint;

    if (Msg == 15) {
        hdc = BeginPaint(hWnd, &paint);
        oldMapMode = SetMapMode(hdc, 1);
        GetClientRect(hWnd, &rect);
        color = GetSysColor(20);
        hLightPen = CreatePen(0, 1, color);
        color = GetSysColor(16);
        hShadowPen = CreatePen(0, 1, color);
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
    if (Msg == 20) {
        return 0;
    }
    result = CallWindowProcA(pfnOldVolumeWedgeProc, hWnd, Msg, wParam, lParam);
    return result;
}

/* 0x408B60
   Reads version, keys, joystick, volumes, screen mode and window position from Software\Microsoft\Games\GEX */
int WIN_LoadSettingsFromRegistry(void)
{
    DWORD version;
    int x;
    int y;
    LSTATUS result;
    uint *pKeyCode;
    uint *pNextKey;
    uint *pPadCode;
    HKEY phkResult;
    uint type;
    uint cbValue;
    RECT rect;
    DWORD cbData;
    BYTE Data[64];

    cbValue = 4;
    version = GetVersion();
    RegOpenKeyA((HKEY)(-0x7ffffffe - (uint)((version & 0x80000000) == 0)), "Software\\Microsoft\\Games\\GEX",
                &phkResult);
    Data[0] = '\0';
    /* Same place as in WIN_SaveSettingsToRegistry */
    dVersion = 1.0;
    cbData = 64;
    RegQueryValueExA(phkResult, "Version", NULL, &type, Data, &cbData);
    if (Data[0] != '\0') {
        dVersion = atof((char *)Data);
    }
    cbData = 24;
    pKeyCode = &aKeyBindings[0].kb_uKey;
    RegQueryValueExA(phkResult, "ProductID", NULL, &type, (LPBYTE)szProductID, &cbData);
    do {
        pNextKey = pKeyCode + 15;
        RegQueryValueExA(phkResult, CONTAINER_OF(pKeyCode, KeyBinding, kb_uKey)->kb_szRegName, NULL, &type,
                         (LPBYTE)pKeyCode, &cbValue);
        GetKeyNameTextA(CONTAINER_OF(pKeyCode, KeyBinding, kb_uKey)->kb_uKey & 0xffff0000,
                        CONTAINER_OF(pKeyCode, KeyBinding, kb_uKey)->kb_szName, 15);
        pKeyCode = pNextKey;
    } while (pNextKey != &aKeyBindings[8].kb_uKey);
    pPadCode = &aJoyBindings[0].kb_uKey;
    do {
        RegQueryValueExA(phkResult, (LPCSTR)(pPadCode + 2), NULL, &type, (LPBYTE)pPadCode, &cbValue);
        pPadCode += 15;
    } while (pPadCode != &aJoyBindings[4].kb_uKey);
    iJoystickId = 0;
    RegQueryValueExA(phkResult, "Joy_ID", NULL, &type, (LPBYTE)&iJoystickId, &cbValue);
    if (iJoystickId != 0 && iJoystickId != -1) {
        iJoystickId = -1;
    }
    /* Default: 320 x 224 in the middle of the screen */
    x = GetSystemMetrics(0);
    x = (x - 320) / 2;
    y = GetSystemMetrics(1);
    rect.right = x + 320;
    rect.top = (y - 240) / 2;
    rect.bottom = rect.top + 224;
    rect.left = x;
    AdjustWindowRect(&rect, 0xcf0000, 1);
    iWindowClientW = rect.right - rect.left;
    nWindowFrameWidth = (iWindowClientW - 320) / 2;
    iWindowLeft = rect.left - nWindowFrameWidth;
    iWindowTop = rect.top;
    iWindowClientH = rect.bottom - rect.top;
    RegQueryValueExA(phkResult, "Window_SizeX", NULL, &type, (LPBYTE)&iWindowClientW, &cbValue);
    RegQueryValueExA(phkResult, "Window_SizeY", NULL, &type, (LPBYTE)&iWindowClientH, &cbValue);
    RegQueryValueExA(phkResult, "Window_TopX", NULL, &type, (LPBYTE)&iWindowLeft, &cbValue);
    RegQueryValueExA(phkResult, "Window_TopY", NULL, &type, (LPBYTE)&iWindowTop, &cbValue);
    x = GetSystemMetrics(0);
    if (iWindowLeft + iWindowClientW <= x) {
        x = GetSystemMetrics(1);
        if (iWindowTop + iWindowClientH <= x) {
            goto LAB_00408e23;
        }
    }
    iWindowLeft = rect.left - nWindowFrameWidth;
    iWindowTop = rect.top;
    iWindowClientW = rect.right - rect.left;
    iWindowClientH = rect.bottom - rect.top;
LAB_00408e23:
    /* Defaults, kept when the value is missing */
    nOptionSfxVolume = 100;
    RegQueryValueExA(phkResult, "Volume_Effects", NULL, &type, (LPBYTE)&nOptionSfxVolume, &cbValue);
    nOptionVoiceVolume = 100;
    RegQueryValueExA(phkResult, "Volume_Voice", NULL, &type, (LPBYTE)&nOptionVoiceVolume, &cbValue);
    nOptionMusicVolume = 80;
    RegQueryValueExA(phkResult, "Volume_Music", NULL, &type, (LPBYTE)&nOptionMusicVolume, &cbValue);
    bOptionSfx = 1;
    bOptionVoice = 1;
    bOptionMusic = 1;
    RegQueryValueExA(phkResult, "Option_Effects", NULL, &type, (LPBYTE)&bOptionSfx, &cbValue);
    RegQueryValueExA(phkResult, "Option_Voice", NULL, &type, (LPBYTE)&bOptionVoice, &cbValue);
    RegQueryValueExA(phkResult, "Option_Music", NULL, &type, (LPBYTE)&bOptionMusic, &cbValue);
    bStartFullScreen = 1;
    RegQueryValueExA(phkResult, "Option_FullScreen", NULL, &type, (LPBYTE)&bStartFullScreen, &cbValue);
    result = RegCloseKey(phkResult);
    return result;
}

/* 0x408F40
   Writes version, keys, joystick, volumes, screen mode and window position to Software\Microsoft\Games\GEX */
void WIN_SaveSettingsToRegistry(void)
{
    DWORD winVersion;
    int length;
    uint *pKey;
    uint *nextKey;
    uint *joyKey;
    uint *nextJoyKey;
    HKEY hKey;
    int sizeX;
    int sizeY;
    int topX;
    int topY;
    WINDOWPLACEMENT wndpl;
    char version[64];

    /* Windows NT: HKEY_CURRENT_USER, Windows 95: HKEY_LOCAL_MACHINE */
    winVersion = GetVersion();
    RegCreateKeyA((HKEY)(-0x7ffffffe - (uint)((winVersion & 0x80000000) == 0)), "Software\\Microsoft\\Games\\GEX",
                  &hKey);
    length = wsprintfA(version, "%d.%d", 1, 0);
    /* 8 keys, 4 joystick buttons */
    pKey = &aKeyBindings[0].kb_uKey;
    RegSetValueExA(hKey, "Version", 0, 1, (BYTE *)version, length + 1);
    do {
        nextKey = pKey + 15;
        RegSetValueExA(hKey, CONTAINER_OF(pKey, KeyBinding, kb_uKey)->kb_szRegName, 0, 4, (BYTE *)pKey, 4);
        pKey = nextKey;
    } while (nextKey != &aKeyBindings[8].kb_uKey);
    joyKey = &aJoyBindings[0].kb_uKey;
    do {
        nextJoyKey = joyKey + 15;
        RegSetValueExA(hKey, CONTAINER_OF(joyKey, KeyBinding, kb_uKey)->kb_szRegName, 0, 4, (BYTE *)joyKey, 4);
        joyKey = nextJoyKey;
    } while (nextJoyKey != &aJoyBindings[4].kb_uKey);
    RegSetValueExA(hKey, "Joy_ID", 0, 4, (BYTE *)&iJoystickId, 4);
    if (hMainWindow != NULL) {
        memset(&wndpl, 0, sizeof(wndpl));
        wndpl.length = 44;
        GetWindowPlacement(hMainWindow, &wndpl);
        /* Size and place of the window */
        sizeX = wndpl.rcNormalPosition.right - wndpl.rcNormalPosition.left;
        topX = wndpl.rcNormalPosition.left;
        sizeY = wndpl.rcNormalPosition.bottom - wndpl.rcNormalPosition.top;
        topY = wndpl.rcNormalPosition.top;
        RegSetValueExA(hKey, "Window_SizeX", 0, 4, (BYTE *)&sizeX, 4);
        RegSetValueExA(hKey, "Window_SizeY", 0, 4, (BYTE *)&sizeY, 4);
        RegSetValueExA(hKey, "Window_TopX", 0, 4, (BYTE *)&topX, 4);
        RegSetValueExA(hKey, "Window_TopY", 0, 4, (BYTE *)&topY, 4);
    }
    RegSetValueExA(hKey, "Volume_Effects", 0, 4, (BYTE *)&nOptionSfxVolume, 4);
    RegSetValueExA(hKey, "Volume_Voice", 0, 4, (BYTE *)&nOptionVoiceVolume, 4);
    RegSetValueExA(hKey, "Volume_Music", 0, 4, (BYTE *)&nOptionMusicVolume, 4);
    RegSetValueExA(hKey, "Option_Effects", 0, 4, (BYTE *)&bOptionSfx, 4);
    RegSetValueExA(hKey, "Option_Voice", 0, 4, (BYTE *)&bOptionVoice, 4);
    RegSetValueExA(hKey, "Option_Music", 0, 4, (BYTE *)&bOptionMusic, 4);
    RegSetValueExA(hKey, "Option_FullScreen", 0, 4, (BYTE *)&bStartFullScreen, 4);
    RegFlushKey(hKey);
    RegCloseKey(hKey);
}
