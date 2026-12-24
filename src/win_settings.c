#include "gex.h"

/* Windows NT: HKEY_CURRENT_USER, Windows 95: HKEY_LOCAL_MACHINE */
#define SETTINGS_ROOT_KEY() (IS_WINDOWS_NT() ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE)
#define SETTINGS_KEY "Software\\Microsoft\\Games\\GEX"

/* In percent */
#define DEFAULT_SFX_VOLUME 100
#define DEFAULT_VOICE_VOLUME 100
#define DEFAULT_MUSIC_VOLUME 80

static const uint auDefaultKeys[NUM_KEY_BINDINGS] = {DEFAULT_KEY(KF_EXTENDED | 0x48, VK_UP),
                                                     DEFAULT_KEY(KF_EXTENDED | 0x50, VK_DOWN),
                                                     DEFAULT_KEY(KF_EXTENDED | 0x4b, VK_LEFT),
                                                     DEFAULT_KEY(KF_EXTENDED | 0x4d, VK_RIGHT),
                                                     DEFAULT_KEY(0x2d, 'X'),
                                                     DEFAULT_KEY(0x2c, 'Z'),
                                                     DEFAULT_KEY(0x2e, 'C'),
                                                     DEFAULT_KEY(0x2f, 'V')};

static void WIN_InitSettingsPage(PROPSHEETPAGEA_V1 *page, int idTemplate, char *title, DLGPROC proc)
{
    page->dwSize = sizeof(PROPSHEETPAGEA_V1);
    page->dwFlags = PSP_USETITLE | PSP_HASHELP;
    page->hInstance = hAppInstance;
    page->pszTemplate = MAKEINTRESOURCEA(idTemplate);
    page->hIcon = NULL;
    page->pszTitle = title;
    page->pfnDlgProc = proc;
    page->lParam = 0;
}

/* 0x406FE0
   Options window with four pages */
int WIN_ShowSettingsDialog(uint startPage)
{
    INT_PTR result;
    PROPSHEETHEADERA_V1 header;
    PROPSHEETPAGEA_V1 aPages[NUM_SETTINGS_PAGES];
    JOYCAPSA joyCaps;

    bDlgWindowSizeShown = 0;
    iDlgOldDisplayMode = SIZE_CURRENT;
    iDlgDisplayMode = SIZE_CURRENT;
    bDlgSfx = bOptionSfx;
    bDlgVoice = bOptionVoice;
    bDlgMusic = bOptionMusic;
    nDlgSfxVolume = nOptionSfxVolume;
    nDlgVoiceVolume = nOptionVoiceVolume;
    nDlgMusicVolume = nOptionMusicVolume;
    iDlgJoystickId = iJoystickId;

    WIN_InitSettingsPage(&aPages[PAGE_DISPLAY], IDD_DISPLAY_PAGE, szDisplayPageTitle, WIN_DisplaySettingsDlgProc);
    WIN_InitSettingsPage(&aPages[PAGE_SOUND], IDD_SOUND_PAGE, szSoundPageTitle, WIN_SoundSettingsDlgProc);
    WIN_InitSettingsPage(&aPages[PAGE_CONTROLLER], IDD_CONTROLLER_PAGE, szControllerPageTitle,
                         WIN_ControllerSettingsDlgProc);
    WIN_InitSettingsPage(&aPages[PAGE_KEYBOARD], IDD_KEYBOARD_PAGE, szKeyboardPageTitle, WIN_KeyboardSettingsDlgProc);

    header.dwSize = sizeof(PROPSHEETHEADERA_V1);
    header.dwFlags = PSH_PROPSHEETPAGE | PSH_NOAPPLYNOW | PSH_HASHELP;
    header.hwndParent = hMainWindow;
    header.hInstance = hAppInstance;
    header.hIcon = NULL;
    header.pszCaption = szOptionsTitle;
    header.nPages = NUM_SETTINGS_PAGES;
    header.nStartPage = startPage;
    header.ppsp = (LPCPROPSHEETPAGEA)aPages;
    result = PropertySheetA((LPCPROPSHEETHEADERA)&header);

    if (iDlgDisplayMode != iDlgOldDisplayMode) {
        switch (iDlgDisplayMode) {
        case SIZE_SMALL:
            GFX_ChangeResolution(SCREEN_WIDTH, PICTURE_HEIGHT);
            break;
        case SIZE_LARGE:
            GFX_ChangeResolution(SCREEN_WIDTH * 2, PICTURE_HEIGHT * 2);
            break;
        case SIZE_FULLSCREEN:
            GFX_SetScreenMode(bGameActive == 0 ? SCM_FULLSCREEN_MENU : SCM_FULLSCREEN);
            break;
        }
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
        WIN_SetJoystickRange(&joyCaps);
    }
    SND_SetSfxVolume(bOptionSfx != 0 ? nOptionSfxVolume : 0, 0);
    SND_SetVoiceVolume(bOptionVoice != 0 ? nOptionVoiceVolume : 0, 0);
    SND_SetMusicVolume(bOptionMusic != 0 ? nOptionMusicVolume : 0, 0);
    return (int)result;
}

/* A page is shown: its picture, and no "?" button in the title bar of the window */
static void WIN_ShowSettingsPage(HWND hPage, int idBitmap)
{
    HWND hSheet;
    uint style;

    hDlgLogoBitmap = WIN_LoadBitmapResource(hAppInstance, MAKEINTRESOURCEA(idBitmap), &hDlgLogoPalette);
    hSheet = GetParent(hPage);
    style = GetWindowLongA(hSheet, GWL_EXSTYLE);
    hSheet = GetParent(hPage);
    SetWindowLongA(hSheet, GWL_EXSTYLE, style & ~WS_EX_CONTEXTHELP);
}

/* The game draws the picture and the triangles of the dialogs itself. Returns the old window procedure */
static WNDPROC WIN_SubclassDlgItem(HWND hDlg, int idItem, WNDPROC newProc)
{
    return (WNDPROC)SetWindowLongPtrA(GetDlgItem(hDlg, idItem), GWLP_WNDPROC, (LONG_PTR)newProc);
}

/* 0x407330
   "Display" page of the options */
INT_PTR __stdcall WIN_DisplaySettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CHAR text[128];
    char newText[128];
    char fullscreenText[128];

    switch (msg) {
    case WM_NOTIFY:
        /* Property sheet messages */
        switch (((NMHDR *)lParam)->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_DISPLAY);
            break;
        case PSN_RESET:
            /* Cancel */
            iDlgDisplayMode = SIZE_CURRENT;
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            /* Page left or OK */
            WIN_FreeDlgLogo();
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_CURRENT) != 0) {
                iDlgDisplayMode = SIZE_CURRENT;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_SMALL) != 0) {
                iDlgDisplayMode = SIZE_SMALL;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_LARGE) != 0) {
                iDlgDisplayMode = SIZE_LARGE;
            }
            if (IsDlgButtonChecked(hWnd, IDC_SIZE_FULLSCREEN) != 0) {
                iDlgDisplayMode = SIZE_FULLSCREEN;
            }
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, ((NMHDR *)lParam)->code == PSN_APPLY);
            return ((NMHDR *)lParam)->code != PSN_APPLY;
        case PSN_SETACTIVE:
            WIN_ShowSettingsPage(hWnd, IDB_DISPLAY_PAGE);
            if (bDlgWindowSizeShown == 0) {
                /* Adds the current size to the first choice */
                bDlgWindowSizeShown = 1;
                GetDlgItemTextA(hWnd, IDC_SIZE_CURRENT, text, sizeof(text));
                if (iScreenMode == SCM_WINDOW) {
                    wsprintfA(newText, "%s (%d x %d)", text, iWindowClientW, iWindowClientH);
                }
                else {
                    GetDlgItemTextA(hWnd, IDC_SIZE_FULLSCREEN, fullscreenText, sizeof(fullscreenText));
                    wsprintfA(newText, "%s (%s)", text, fullscreenText);
                }
                SetDlgItemTextA(hWnd, IDC_SIZE_CURRENT, newText);
            }
            CheckRadioButton(hWnd, IDC_SIZE_CURRENT, IDC_SIZE_FULLSCREEN, IDC_SIZE_CURRENT + iDlgDisplayMode);
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_DISPLAY);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc = WIN_SubclassDlgItem(hWnd, IDC_DISPLAY_LOGO, WIN_AboutLogoWndProc);
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED && LOWORD(wParam) == IDC_FULLSCREEN_PICTURE) {
            iDlgDisplayMode = SIZE_FULLSCREEN;
            CheckRadioButton(hWnd, IDC_SIZE_CURRENT, IDC_SIZE_FULLSCREEN, IDC_SIZE_FULLSCREEN);
        }
    }
    return 0;
}

/* The sliders stand upright: 0 = top = full volume */
static void WIN_InitVolumeSlider(HWND hDlg, int idSlider, int percent)
{
    SendMessageA(GetDlgItem(hDlg, idSlider), TBM_SETRANGE, 1, MAKELONG(0, 100));
    SendMessageA(GetDlgItem(hDlg, idSlider), TBM_SETPOS, 1, 100 - percent);
}

/* 0x407710
   "Sound" page: changes can be heard at once, Cancel brings the old values back */
INT_PTR __stdcall WIN_SoundSettingsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int id;
    int percent;

    switch (msg) {
    case WM_NOTIFY:
        switch (((NMHDR *)lParam)->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_SOUND);
            break;
        case PSN_RESET:
            bDlgSfx = bOptionSfx;
            bDlgVoice = bOptionVoice;
            bDlgMusic = bOptionMusic;
            nDlgSfxVolume = nOptionSfxVolume;
            nDlgVoiceVolume = nOptionVoiceVolume;
            nDlgMusicVolume = nOptionMusicVolume;
            SetWindowLongPtrA(hDlg, DWLP_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            WIN_FreeDlgLogo();
            SetWindowLongPtrA(hDlg, DWLP_MSGRESULT, ((NMHDR *)lParam)->code == PSN_APPLY);
            return ((NMHDR *)lParam)->code != PSN_APPLY;
        case PSN_SETACTIVE:
            WIN_ShowSettingsPage(hDlg, IDB_SOUND_PAGE);
            WIN_InitVolumeSlider(hDlg, IDC_SFX_SLIDER, nDlgSfxVolume);
            WIN_InitVolumeSlider(hDlg, IDC_VOICE_SLIDER, nDlgVoiceVolume);
            WIN_InitVolumeSlider(hDlg, IDC_MUSIC_SLIDER, nDlgMusicVolume);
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
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_SOUND);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc = WIN_SubclassDlgItem(hDlg, IDC_SOUND_LOGO, WIN_AboutLogoWndProc);
        /* The triangles next to the sliders */
        pfnOldVolumeWedgeProc = WIN_SubclassDlgItem(hDlg, IDC_VOLUME_WEDGE1, WIN_VolumeWedgeWndProc);
        pfnOldVolumeWedgeProc = WIN_SubclassDlgItem(hDlg, IDC_VOLUME_WEDGE2, WIN_VolumeWedgeWndProc);
        pfnOldVolumeWedgeProc = WIN_SubclassDlgItem(hDlg, IDC_VOLUME_WEDGE3, WIN_VolumeWedgeWndProc);
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) != BN_CLICKED) {
            break;
        }
        switch (LOWORD(wParam)) {
        case IDC_SFX_CHECK:
            bDlgSfx = IsDlgButtonChecked(hDlg, IDC_SFX_CHECK);
            SND_SetSfxVolume(bDlgSfx != 0 ? nDlgSfxVolume : 0, 1);
            break;
        case IDC_VOICE_CHECK:
            bDlgVoice = IsDlgButtonChecked(hDlg, IDC_VOICE_CHECK);
            SND_SetVoiceVolume(bDlgVoice != 0 ? nDlgVoiceVolume : 0, 1);
            break;
        case IDC_MUSIC_CHECK:
            bDlgMusic = IsDlgButtonChecked(hDlg, IDC_MUSIC_CHECK);
            SND_SetMusicVolume(bDlgMusic != 0 ? nDlgMusicVolume : 0, 1);
            break;
        case IDC_DEFAULTS:
            bDlgSfx = 1;
            bDlgVoice = 1;
            bDlgMusic = 1;
            nDlgSfxVolume = DEFAULT_SFX_VOLUME;
            nDlgVoiceVolume = DEFAULT_VOICE_VOLUME;
            nDlgMusicVolume = DEFAULT_MUSIC_VOLUME;
            CheckDlgButton(hDlg, IDC_SFX_CHECK, 1);
            CheckDlgButton(hDlg, IDC_VOICE_CHECK, 1);
            CheckDlgButton(hDlg, IDC_MUSIC_CHECK, 1);
            SendMessageA(GetDlgItem(hDlg, IDC_SFX_SLIDER), TBM_SETPOS, 1, 100 - DEFAULT_SFX_VOLUME);
            SendMessageA(GetDlgItem(hDlg, IDC_VOICE_SLIDER), TBM_SETPOS, 1, 100 - DEFAULT_VOICE_VOLUME);
            SendMessageA(GetDlgItem(hDlg, IDC_MUSIC_SLIDER), TBM_SETPOS, 1, 100 - DEFAULT_MUSIC_VOLUME);
            SND_SetSfxVolume(DEFAULT_SFX_VOLUME, 0);
            SND_SetVoiceVolume(DEFAULT_VOICE_VOLUME, 0);
            SND_SetMusicVolume(DEFAULT_MUSIC_VOLUME, 0);
        }
        break;
    case WM_VSCROLL:
        /* You hear the new volume at once */
        percent = 100 - (int)SendMessageA((HWND)lParam, TBM_GETPOS, 0, 0);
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
LRESULT __stdcall WIN_KeyEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    KeyBinding *line;
    int nLine;
    uint uKey;
    int i;

    if (msg == WM_CHAR) {
        return 0;
    }
    if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN) {
        return CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
    }
    /* Not together with Alt */
    if ((HIWORD(lParam) & KF_ALTDOWN) != 0) {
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
    nLine = (int)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
    line = &aKeyBindings[nLine];
    uKey = (uint)wParam | KEY_SCAN_CODE((uint)lParam);
    for (i = 0; i < NUM_KEY_BINDINGS; i++) {
        if (i != nLine && aKeyBindings[i].kb_uKey == uKey) {
            /* Another line has this key: it gets the old one */
            aKeyBindings[i].kb_uKey = line->kb_uKey;
            strcpy(aKeyBindings[i].kb_szName, line->kb_szName);
            SetDlgItemTextA(hSettingsPage, aKeyBindings[i].kb_dlgItem, aKeyBindings[i].kb_szName);
        }
    }
    GetKeyNameTextA(KEY_SCAN_CODE((uint)lParam), line->kb_szName, sizeof(line->kb_szName) - 1);
    line->kb_uKey = uKey;
    SetWindowTextA(hWnd, line->kb_szName);
    return 0;
}

/* 0x407F80
   "Keyboard" page of the options */
INT_PTR __stdcall WIN_KeyboardSettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    KeyBinding *line;
    int i;

    hSettingsPage = hWnd;
    switch (msg) {
    case WM_NOTIFY:
        switch (((NMHDR *)lParam)->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_KEYBOARD);
            break;
        case PSN_RESET:
            /* Cancel: old names and keys back */
            for (i = 0; i < NUM_KEY_BINDINGS; i++) {
                strcpy(aKeyBindings[i].kb_szName, aKeyBindings[i].kb_szOldName);
                aKeyBindings[i].kb_uKey = aKeyBindings[i].kb_uOldKey;
            }
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            WIN_FreeDlgLogo();
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, 0);
            return 1;
        case PSN_SETACTIVE:
            WIN_ShowSettingsPage(hWnd, IDB_KEYBOARD_PAGE);
        }
        break;
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_KEYBOARD);
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc = WIN_SubclassDlgItem(hWnd, IDC_KEYBOARD_LOGO, WIN_AboutLogoWndProc);
        for (i = 0; i < NUM_KEY_BINDINGS; i++) {
            line = &aKeyBindings[i];
            /* Remember names and keys for Cancel */
            strcpy(line->kb_szOldName, line->kb_szName);
            line->kb_uOldKey = line->kb_uKey;
            SendDlgItemMessageA(hWnd, line->kb_dlgItem, WM_SETTEXT, 0, (LPARAM)line->kb_szName);
            /* The game reads the keys of the edit field itself */
            pfnOldEditProc = WIN_SubclassDlgItem(hWnd, line->kb_dlgItem, WIN_KeyEditWndProc);
            SetWindowLongPtrA(GetDlgItem(hWnd, line->kb_dlgItem), GWLP_USERDATA, i);
        }
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED && LOWORD(wParam) == IDC_KEY_DEFAULTS) {
            for (i = 0; i < NUM_KEY_BINDINGS; i++) {
                line = &aKeyBindings[i];
                line->kb_uKey = auDefaultKeys[i];
                GetKeyNameTextA(KEY_SCAN_CODE(line->kb_uKey), line->kb_szName, sizeof(line->kb_szName) - 1);
                SetDlgItemTextA(hWnd, line->kb_dlgItem, line->kb_szName);
            }
        }
    }
    return 0;
}

/* 0x408350
   Edit field of the Controller page: ignores the keyboard */
LRESULT __stdcall WIN_JoyEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_SYSKEYDOWN) {
        return 0;
    }
    return CallWindowProcA(pfnOldEditProc, hWnd, msg, wParam, lParam);
}

/* 0x4083A0
   "Controller" page of the options */
INT_PTR __stdcall WIN_ControllerSettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    KeyBinding *line;
    int nLine;
    uint uButton;
    int i;

    hSettingsPage = hWnd;
    switch (msg) {
    case WM_HELP:
        WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_CONTROLLER);
        break;
    case WM_NOTIFY:
        switch (((NMHDR *)lParam)->code) {
        case PSN_HELP:
            WinHelpA(hMainWindow, szHelpFilePath, HELP_CONTEXT, HELP_TOPIC_CONTROLLER);
            break;
        case PSN_RESET:
            /* Cancel: old names and buttons back */
            for (i = 0; i < NUM_JOY_BINDINGS; i++) {
                strcpy(aJoyBindings[i].kb_szName, aJoyBindings[i].kb_szOldName);
                aJoyBindings[i].kb_uKey = aJoyBindings[i].kb_uOldKey;
            }
            iDlgJoystickId = iJoystickId;
            hJoyPollWindow = NULL;
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, 1);
            break;
        case PSN_KILLACTIVE:
            WIN_FreeDlgLogo();
            SetWindowLongPtrA(hWnd, DWLP_MSGRESULT, 0);
            hJoyPollWindow = NULL;
            return 1;
        case PSN_SETACTIVE:
            WIN_ShowSettingsPage(hWnd, IDB_CONTROLLER_PAGE);
            WIN_FindJoystick();
            if (bJoystickPresent == 0) {
                iDlgJoystickId = NO_JOYSTICK;
                CheckDlgButton(hWnd, IDC_USE_JOYSTICK, 0);
                EnableWindow(GetDlgItem(hWnd, IDC_USE_JOYSTICK), 0);
            }
            else {
                hJoyPollWindow = hWnd;
                EnableWindow(GetDlgItem(hWnd, IDC_USE_JOYSTICK), 1);
                CheckDlgButton(hWnd, IDC_USE_JOYSTICK, iDlgJoystickId != NO_JOYSTICK);
            }
        }
        break;
    case WM_INITDIALOG:
        pfnOldDlgLogoProc = WIN_SubclassDlgItem(hWnd, IDC_CONTROLLER_LOGO, WIN_AboutLogoWndProc);
        for (i = 0; i < NUM_JOY_BINDINGS; i++) {
            line = &aJoyBindings[i];
            if (line->kb_uKey == 0) {
                line->kb_szName[0] = '\0';
            }
            else {
                wsprintfA(line->kb_szName, szButtonNameFormat, UTL_LowestBit(line->kb_uKey) + 1);
            }
            strcpy(line->kb_szOldName, line->kb_szName);
            line->kb_uOldKey = line->kb_uKey;
            SetDlgItemTextA(hWnd, line->kb_dlgItem, line->kb_szName);
            /* Edit fields ignore the keyboard */
            pfnOldEditProc = WIN_SubclassDlgItem(hWnd, line->kb_dlgItem, WIN_JoyEditWndProc);
            SetWindowLongPtrA(GetDlgItem(hWnd, line->kb_dlgItem), GWLP_USERDATA, i);
        }
        return 1;
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED) {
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
                for (i = 0; i < NUM_JOY_BINDINGS; i++) {
                    wsprintfA(aJoyBindings[i].kb_szName, szButtonNameFormat,
                              UTL_LowestBit(aJoyBindings[i].kb_uKey) + 1);
                }
                for (i = 0; i < NUM_JOY_BINDINGS; i++) {
                    SetDlgItemTextA(hWnd, aJoyBindings[i].kb_dlgItem, aJoyBindings[i].kb_szName);
                }
            }
        }
        if (wParam == IDC_USE_JOYSTICK) {
            iDlgJoystickId = iDlgJoystickId == NO_JOYSTICK ? JOYSTICKID1 : NO_JOYSTICK;
        }
        break;
    case WM_GEX_JOY_BUTTON:
        /* From WIN_VblankTimerProc: the button goes to the line with the focus */
        if (GetFocus() != NULL && (WNDPROC)GetWindowLongPtrA(GetFocus(), GWLP_WNDPROC) == WIN_JoyEditWndProc) {
            nLine = (int)GetWindowLongPtrA(GetFocus(), GWLP_USERDATA);
            line = &aJoyBindings[nLine];
            uButton = 1 << ((wParam - 1) & 31);
            for (i = 0; i < NUM_JOY_BINDINGS; i++) {
                if (i != nLine && aJoyBindings[i].kb_uKey == uButton) {
                    /* Another line has this button: it gets the old one */
                    strcpy(aJoyBindings[i].kb_szName, line->kb_szName);
                    aJoyBindings[i].kb_uKey = line->kb_uKey;
                    SetDlgItemTextA(hWnd, aJoyBindings[i].kb_dlgItem, aJoyBindings[i].kb_szName);
                }
            }
            wsprintfA(line->kb_szName, szButtonNameFormat, (int)wParam);
            SetDlgItemTextA(hWnd, line->kb_dlgItem, line->kb_szName);
            line->kb_uKey = uButton;
        }
    }
    return 0;
}

/* 0x408A30
   Draws the triangle next to a volume slider */
LRESULT __stdcall WIN_VolumeWedgeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HDC hdc;
    int oldMapMode;
    HPEN hLightPen;
    HPEN hShadowPen;
    HGDIOBJ hOldPen;
    RECT rect;
    PAINTSTRUCT paint;

    if (msg == WM_PAINT) {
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
    if (msg == WM_ERASEBKGND) {
        return 0;
    }
    return CallWindowProcA(pfnOldVolumeWedgeProc, hWnd, msg, wParam, lParam);
}

/* A missing value changes nothing. The caller sets the size only once, before the first value */
static void WIN_ReadRegInt(HKEY hKey, char *name, void *value, DWORD *pcbValue)
{
    DWORD type;

    RegQueryValueExA(hKey, name, NULL, &type, value, pcbValue);
}

static void WIN_WriteRegInt(HKEY hKey, char *name, void *value)
{
    RegSetValueExA(hKey, name, 0, REG_DWORD, value, sizeof(int));
}

/* 0x408B60
   Reads version, keys, joystick, volumes, screen mode and window position from Software\Microsoft\Games\GEX */
int WIN_LoadSettingsFromRegistry(void)
{
    HKEY hKey;
    int i;
    DWORD type;
    DWORD cbValue;
    DWORD cbData;
    RECT rect;
    BYTE data[64];

    cbValue = sizeof(int);
    RegOpenKeyA(SETTINGS_ROOT_KEY(), SETTINGS_KEY, &hKey);
    data[0] = '\0';
    dVersion = 1.0;
    cbData = sizeof(data);
    RegQueryValueExA(hKey, "Version", NULL, &type, data, &cbData);
    if (data[0] != '\0') {
        dVersion = atof((char *)data);
    }
    cbData = 24;
    RegQueryValueExA(hKey, "ProductID", NULL, &type, (LPBYTE)szProductID, &cbData);
    for (i = 0; i < NUM_KEY_BINDINGS; i++) {
        WIN_ReadRegInt(hKey, aKeyBindings[i].kb_szRegName, &aKeyBindings[i].kb_uKey, &cbValue);
        GetKeyNameTextA(KEY_SCAN_CODE(aKeyBindings[i].kb_uKey), aKeyBindings[i].kb_szName,
                        sizeof(aKeyBindings[i].kb_szName) - 1);
    }
    for (i = 0; i < NUM_JOY_BINDINGS; i++) {
        WIN_ReadRegInt(hKey, aJoyBindings[i].kb_szRegName, &aJoyBindings[i].kb_uKey, &cbValue);
    }
    iJoystickId = JOYSTICKID1;
    WIN_ReadRegInt(hKey, "Joy_ID", &iJoystickId, &cbValue);
    if (iJoystickId != JOYSTICKID1 && iJoystickId != NO_JOYSTICK) {
        iJoystickId = NO_JOYSTICK;
    }
    /* Default: small window in the middle of the screen */
    rect.left = (GetSystemMetrics(SM_CXSCREEN) - SCREEN_WIDTH) / 2;
    rect.right = rect.left + SCREEN_WIDTH;
    rect.top = (GetSystemMetrics(SM_CYSCREEN) - SCREEN_HEIGHT) / 2;
    rect.bottom = rect.top + PICTURE_HEIGHT;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, 1);
    iWindowClientW = rect.right - rect.left;
    nWindowFrameWidth = (iWindowClientW - SCREEN_WIDTH) / 2;
    iWindowLeft = rect.left - nWindowFrameWidth;
    iWindowTop = rect.top;
    iWindowClientH = rect.bottom - rect.top;
    WIN_ReadRegInt(hKey, "Window_SizeX", &iWindowClientW, &cbValue);
    WIN_ReadRegInt(hKey, "Window_SizeY", &iWindowClientH, &cbValue);
    WIN_ReadRegInt(hKey, "Window_TopX", &iWindowLeft, &cbValue);
    WIN_ReadRegInt(hKey, "Window_TopY", &iWindowTop, &cbValue);
    /* Default again if the window would not be on the screen */
    if (iWindowLeft + iWindowClientW > GetSystemMetrics(SM_CXSCREEN) ||
        iWindowTop + iWindowClientH > GetSystemMetrics(SM_CYSCREEN)) {
        iWindowLeft = rect.left - nWindowFrameWidth;
        iWindowTop = rect.top;
        iWindowClientW = rect.right - rect.left;
        iWindowClientH = rect.bottom - rect.top;
    }
    nOptionSfxVolume = DEFAULT_SFX_VOLUME;
    WIN_ReadRegInt(hKey, "Volume_Effects", &nOptionSfxVolume, &cbValue);
    nOptionVoiceVolume = DEFAULT_VOICE_VOLUME;
    WIN_ReadRegInt(hKey, "Volume_Voice", &nOptionVoiceVolume, &cbValue);
    nOptionMusicVolume = DEFAULT_MUSIC_VOLUME;
    WIN_ReadRegInt(hKey, "Volume_Music", &nOptionMusicVolume, &cbValue);
    bOptionSfx = 1;
    bOptionVoice = 1;
    bOptionMusic = 1;
    WIN_ReadRegInt(hKey, "Option_Effects", &bOptionSfx, &cbValue);
    WIN_ReadRegInt(hKey, "Option_Voice", &bOptionVoice, &cbValue);
    WIN_ReadRegInt(hKey, "Option_Music", &bOptionMusic, &cbValue);
    bStartFullScreen = 1;
    WIN_ReadRegInt(hKey, "Option_FullScreen", &bStartFullScreen, &cbValue);
    return RegCloseKey(hKey);
}

/* 0x408F40
   Writes version, keys, joystick, volumes, screen mode and window position to Software\Microsoft\Games\GEX */
void WIN_SaveSettingsToRegistry(void)
{
    HKEY hKey;
    int length;
    int i;
    int sizeX;
    int sizeY;
    int topX;
    int topY;
    WINDOWPLACEMENT placement;
    char version[64];

    RegCreateKeyA(SETTINGS_ROOT_KEY(), SETTINGS_KEY, &hKey);
    length = wsprintfA(version, "%d.%d", 1, 0);
    RegSetValueExA(hKey, "Version", 0, REG_SZ, (BYTE *)version, length + 1);
    for (i = 0; i < NUM_KEY_BINDINGS; i++) {
        WIN_WriteRegInt(hKey, aKeyBindings[i].kb_szRegName, &aKeyBindings[i].kb_uKey);
    }
    for (i = 0; i < NUM_JOY_BINDINGS; i++) {
        WIN_WriteRegInt(hKey, aJoyBindings[i].kb_szRegName, &aJoyBindings[i].kb_uKey);
    }
    WIN_WriteRegInt(hKey, "Joy_ID", &iJoystickId);
    if (hMainWindow != NULL) {
        memset(&placement, 0, sizeof(placement));
        placement.length = sizeof(placement);
        GetWindowPlacement(hMainWindow, &placement);
        sizeX = placement.rcNormalPosition.right - placement.rcNormalPosition.left;
        topX = placement.rcNormalPosition.left;
        sizeY = placement.rcNormalPosition.bottom - placement.rcNormalPosition.top;
        topY = placement.rcNormalPosition.top;
        WIN_WriteRegInt(hKey, "Window_SizeX", &sizeX);
        WIN_WriteRegInt(hKey, "Window_SizeY", &sizeY);
        WIN_WriteRegInt(hKey, "Window_TopX", &topX);
        WIN_WriteRegInt(hKey, "Window_TopY", &topY);
    }
    WIN_WriteRegInt(hKey, "Volume_Effects", &nOptionSfxVolume);
    WIN_WriteRegInt(hKey, "Volume_Voice", &nOptionVoiceVolume);
    WIN_WriteRegInt(hKey, "Volume_Music", &nOptionMusicVolume);
    WIN_WriteRegInt(hKey, "Option_Effects", &bOptionSfx);
    WIN_WriteRegInt(hKey, "Option_Voice", &bOptionVoice);
    WIN_WriteRegInt(hKey, "Option_Music", &bOptionMusic);
    WIN_WriteRegInt(hKey, "Option_FullScreen", &bStartFullScreen);
    RegFlushKey(hKey);
    RegCloseKey(hKey);
}
