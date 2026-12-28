/* The window with the options, and on Windows the menu bar, as in the PC version. Made with wxWidgets.

   The window of the game belongs to SDL. wxWidgets only runs while one of its own windows is open; the game waits then.
   The options work on oSettings directly, so that a change can be seen and heard at once. Cancel brings the old ones back */
#include <wx/wx.h>
#include <wx/filepicker.h>
#include <wx/notebook.h>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#include <commctrl.h>
#endif

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_syswm.h>

/* wxWidgets has functions with these names, gex_base.h has macros for C */
#include "gex_base.h"
#undef min
#undef max
#include "gex_draw.h"
#include "gex_units.h"
#include "gex_platform.h"

#define BORDER 8
#define MAX_WINDOW_SCALE 6
/* While a window is open: how often SDL looks at the gamepad and draws the picture again */
#define TIMER_MS 30

class GexApp : public wxApp {
  public:
    bool OnInit() override
    {
        SetExitOnFrameDelete(false);
        return true;
    }
};

wxIMPLEMENT_APP_NO_MAIN(GexApp);

static bool bWxStarted;

/* false = no window can be opened, for example without a desktop */
static bool UI_Start()
{
    static int argc = 1;
    static char szName[] = "gex";
    static char *argv[] = {szName, NULL};

    if (!bWxStarted) {
        bWxStarted = wxEntryStart(argc, argv) && wxTheApp != NULL && wxTheApp->CallOnInit();
    }
    return bWxStarted;
}

static wxIcon UI_GetIcon()
{
    const uint *pixels;
    int size;
    wxIcon icon;

    pixels = VID_GetIcon(&size);
#ifdef __WXMSW__
    if (pixels == auProgramIcon) {
        /* The one of the program file, see gex.rc in CMakeLists.txt */
        return wxIcon("AAA_GEX", wxBITMAP_TYPE_ICO_RESOURCE);
    }
#endif
    wxImage image(size, size);
    image.InitAlpha();
    for (int i = 0; i < size * size; i++) {
        image.SetRGB(i % size, i / size, pixels[i] >> 16 & 0xff, pixels[i] >> 8 & 0xff, pixels[i] & 0xff);
        image.SetAlpha(i % size, i / size, pixels[i] >> 24);
    }
    icon.CopyFromBitmap(wxBitmap(image));
    return icon;
}

/* The window of the game takes no clicks while another one is open, and stays behind it */
class GameWindowLock {
  public:
    explicit GameWindowLock(void *pSdlWindow)
    {
#ifdef __WXMSW__
        SDL_SysWMinfo info;

        SDL_VERSION(&info.version);
        if (pSdlWindow != NULL && SDL_GetWindowWMInfo((SDL_Window *)pSdlWindow, &info)) {
            hGame = info.info.win.window;
            EnableWindow(hGame, FALSE);
        }
#endif
    }

    ~GameWindowLock()
    {
        Release();
    }

    void Own(wxWindow *window)
    {
#ifdef __WXMSW__
        if (hGame != NULL) {
            SetWindowLongPtr((HWND)window->GetHandle(), GWLP_HWNDPARENT, (LONG_PTR)hGame);
        }
#endif
    }

    /* Before the other window closes, else Windows brings the window of another program to the front */
    void Release()
    {
#ifdef __WXMSW__
        if (hGame != NULL) {
            EnableWindow(hGame, TRUE);
            hGame = NULL;
        }
#endif
    }

  private:
#ifdef __WXMSW__
    HWND hGame = NULL;
#endif
};

/* The number of SDL for a key, 0 = not known */
static int UI_GetScancode(const wxKeyEvent &event)
{
    static const struct {
        int wxKey;
        SDL_Scancode scancode;
    } aKeys[] = {
        {WXK_UP, SDL_SCANCODE_UP},
        {WXK_DOWN, SDL_SCANCODE_DOWN},
        {WXK_LEFT, SDL_SCANCODE_LEFT},
        {WXK_RIGHT, SDL_SCANCODE_RIGHT},
        {WXK_BACK, SDL_SCANCODE_BACKSPACE},
        {WXK_TAB, SDL_SCANCODE_TAB},
        {WXK_RETURN, SDL_SCANCODE_RETURN},
        {WXK_ESCAPE, SDL_SCANCODE_ESCAPE},
        {WXK_SPACE, SDL_SCANCODE_SPACE},
        {WXK_DELETE, SDL_SCANCODE_DELETE},
        {WXK_INSERT, SDL_SCANCODE_INSERT},
        {WXK_HOME, SDL_SCANCODE_HOME},
        {WXK_END, SDL_SCANCODE_END},
        {WXK_PAGEUP, SDL_SCANCODE_PAGEUP},
        {WXK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN},
        {WXK_CAPITAL, SDL_SCANCODE_CAPSLOCK},
        {WXK_NUMPAD_ENTER, SDL_SCANCODE_KP_ENTER},
        {WXK_NUMPAD_ADD, SDL_SCANCODE_KP_PLUS},
        {WXK_NUMPAD_SUBTRACT, SDL_SCANCODE_KP_MINUS},
        {WXK_NUMPAD_MULTIPLY, SDL_SCANCODE_KP_MULTIPLY},
        {WXK_NUMPAD_DIVIDE, SDL_SCANCODE_KP_DIVIDE},
        {WXK_NUMPAD_DECIMAL, SDL_SCANCODE_KP_PERIOD},
        {WXK_NUMPAD0, SDL_SCANCODE_KP_0},
    };
    int key;
    bool bRight;

    key = event.GetKeyCode();
    /* wxWidgets does not tell left from right */
#ifdef __WXMSW__
    if (key == WXK_SHIFT) {
        bRight = MapVirtualKey(event.GetRawKeyFlags() >> 16 & 0xff, MAPVK_VSC_TO_VK_EX) == VK_RSHIFT;
    }
    else {
        bRight = (HIWORD(event.GetRawKeyFlags()) & KF_EXTENDED) != 0;
    }
#else
    /* GDK_KEY_Shift_R, GDK_KEY_Control_R, GDK_KEY_Alt_R */
    bRight = event.GetRawKeyCode() == 0xffe2 || event.GetRawKeyCode() == 0xffe4 || event.GetRawKeyCode() == 0xffea;
#endif
    switch (key) {
    case WXK_SHIFT:
        return bRight ? SDL_SCANCODE_RSHIFT : SDL_SCANCODE_LSHIFT;
    case WXK_CONTROL:
        return bRight ? SDL_SCANCODE_RCTRL : SDL_SCANCODE_LCTRL;
    case WXK_ALT:
        return bRight ? SDL_SCANCODE_RALT : SDL_SCANCODE_LALT;
    }
    if (key >= WXK_NUMPAD1 && key <= WXK_NUMPAD9) {
        return SDL_SCANCODE_KP_1 + (key - WXK_NUMPAD1);
    }
    for (size_t i = 0; i < WXSIZEOF(aKeys); i++) {
        if (aKeys[i].wxKey == key) {
            return aKeys[i].scancode;
        }
    }
    if (key > WXK_SPACE && key < WXK_DELETE) {
        return SDL_GetScancodeFromKey(wxTolower(key));
    }
    return SDL_SCANCODE_UNKNOWN;
}

class OptionsDialog : public wxDialog {
  public:
    OptionsDialog(void *pSdlWindow, int page);

  private:
    wxPanel *AddPage(const wxString &title, wxSizer **pContent, int page);
    void MakeDisplayPage();
    void MakeSoundPage();
    void MakeBindingPage(int page);
    void AddControllerChoices(wxPanel *panel, wxSizer *sizer);
    void MakeGamePage();
    void MakeExtraPage();
    wxCheckBox *AddCheckBox(wxPanel *panel, wxSizer *sizer, const wxString &label, int *value);
    void ShowSettings();
    bool ShowControllers();
    void ShowBindings();
    void Listen(int page, int binding);
    void StopListening();
    void OnKey(wxKeyEvent &event);
    void OnTimer(wxTimerEvent &event);
    void OnPageChanged();
    void OnClose(wxCommandEvent &event);

    struct Check {
        wxCheckBox *box;
        int *value;
    };
    struct Volume {
        wxSlider *slider;
        wxStaticText *number;
        int *value;
    };

    void *pGameWindow;
    Settings oOldSettings;
    wxNotebook *book;
    wxTimer timer;
    std::vector<Check> checks;
    std::vector<Volume> volumes;
    wxChoice *sizeChoice;
    wxChoice *controllerChoice;
    std::vector<PadDevice> controllers; /* those in its list, without the first line */
    wxChoice *layoutChoice;
    wxStaticText *aBindLabels[2][NUM_BINDINGS]; /* gamepad, keyboard */
    wxButton *aBindButtons[2][NUM_BINDINGS];
    int iListenPage; /* the page that waits for a key or a button, -1 = none */
    int iListenBinding;
    bool bButtonsReleased; /* the button that is held at the start does not count */
};

/* The first two lines of the list of window sizes, then 1 x, 2 x... */
enum E_SIZECHOICE { SIZE_KEEP, SIZE_FULLSCREEN, SIZE_FIRST_SCALE };

OptionsDialog::OptionsDialog(void *pSdlWindow, int page)
    : wxDialog(NULL, wxID_ANY, "Gex options", wxDefaultPosition, wxDefaultSize,
#ifdef __WXMSW__
               wxDEFAULT_DIALOG_STYLE),
#else
               wxDEFAULT_DIALOG_STYLE | wxSTAY_ON_TOP),
#endif
      pGameWindow(pSdlWindow), oOldSettings(oSettings), timer(this), iListenPage(-1), iListenBinding(0),
      bButtonsReleased(false)
{
    wxBoxSizer *sizer;

    memset(aBindLabels, 0, sizeof(aBindLabels));
    memset(aBindButtons, 0, sizeof(aBindButtons));
    SetIcon(UI_GetIcon());
    sizer = new wxBoxSizer(wxVERTICAL);
    book = new wxNotebook(this, wxID_ANY);
    MakeDisplayPage();
    MakeSoundPage();
    MakeBindingPage(PAGE_CONTROLLER);
    MakeBindingPage(PAGE_KEYBOARD);
    MakeGamePage();
    MakeExtraPage();
    sizer->Add(book, 1, wxEXPAND | wxALL, FromDIP(BORDER));
    sizer->Add(CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(BORDER));
    SetSizerAndFit(sizer);
    ShowSettings();
    book->ChangeSelection(page);
    CentreOnScreen();
    Bind(wxEVT_CHAR_HOOK, &OptionsDialog::OnKey, this);
    Bind(wxEVT_TIMER, &OptionsDialog::OnTimer, this);
    Bind(wxEVT_BUTTON, &OptionsDialog::OnClose, this, wxID_OK);
    Bind(wxEVT_BUTTON, &OptionsDialog::OnClose, this, wxID_CANCEL);
    book->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this](wxBookCtrlEvent &event) {
        event.Skip();
        OnPageChanged();
    });
    OnPageChanged();
    timer.Start(TIMER_MS);
}

/* A page with the button "Defaults" at the bottom */
wxPanel *OptionsDialog::AddPage(const wxString &title, wxSizer **pContent, int page)
{
    wxPanel *panel;
    wxBoxSizer *sizer;
    wxBoxSizer *content;
    wxButton *defaults;

    panel = new wxPanel(book);
    sizer = new wxBoxSizer(wxVERTICAL);
    content = new wxBoxSizer(wxVERTICAL);
    defaults = new wxButton(panel, wxID_ANY, "Set &defaults");
    defaults->Bind(wxEVT_BUTTON, [this, page](wxCommandEvent &) {
        StopListening();
        SYS_ResetSettings(page);
        ShowSettings();
        Fit();
        VID_Repaint();
        SND_ApplySettings();
    });
    sizer->Add(content, 1, wxEXPAND | wxALL, FromDIP(BORDER));
    sizer->Add(defaults, 0, wxALIGN_RIGHT | wxALL, FromDIP(BORDER));
    panel->SetSizer(sizer);
    book->AddPage(panel, title);
    *pContent = content;
    return panel;
}

/* A box for a setting with 0 or 1 */
wxCheckBox *OptionsDialog::AddCheckBox(wxPanel *panel, wxSizer *sizer, const wxString &label, int *value)
{
    wxCheckBox *box;

    box = new wxCheckBox(panel, wxID_ANY, label);
    box->Bind(wxEVT_CHECKBOX, [value](wxCommandEvent &event) {
        *value = event.IsChecked();
        VID_Repaint();
        SND_ApplySettings();
    });
    sizer->Add(box, 0, wxALL, FromDIP(BORDER / 2));
    checks.push_back({box, value});
    return box;
}

void OptionsDialog::MakeDisplayPage()
{
    wxPanel *panel;
    wxSizer *content;
    wxFlexGridSizer *grid;

    panel = AddPage("Display", &content, PAGE_DISPLAY);
    grid = new wxFlexGridSizer(2, FromDIP(BORDER), FromDIP(BORDER));
    grid->AddGrowableCol(1);
    grid->Add(new wxStaticText(panel, wxID_ANY, "Window size:"), 0, wxALIGN_CENTRE_VERTICAL);
    sizeChoice = new wxChoice(panel, wxID_ANY);
    if (oSettings.set_bFullscreen != 0) {
        sizeChoice->Append("Current settings (full screen)");
    }
    else {
        sizeChoice->Append(
            wxString::Format("Current settings (%d x %d)", oSettings.set_windowWidth, oSettings.set_windowHeight));
    }
    sizeChoice->Append("Full screen");
    for (int i = 1; i <= MAX_WINDOW_SCALE; i++) {
        sizeChoice->Append(wxString::Format("%d x %d (%dx)", SCREEN_WIDTH * i, WINDOW_HEIGHT * i, i));
    }
    sizeChoice->SetSelection(SIZE_KEEP);
    grid->Add(sizeChoice, 1, wxEXPAND);
    content->Add(grid, 0, wxEXPAND | wxALL, FromDIP(BORDER / 2));
    AddCheckBox(panel, content, "&Integer scaling (2x, 3x, 4x...)", &oSettings.set_bIntegerScale)
        ->SetToolTip("All pixels have the same size. The rest of the window stays black");
}

void OptionsDialog::MakeSoundPage()
{
    static const struct {
        const char *label;
        int *enabled;
        int *percent;
    } aSounds[] = {
        {"&Sound effects", &oSettings.set_bSfx, &oSettings.set_nSfxVolume},
        {"&Voice", &oSettings.set_bVoice, &oSettings.set_nVoiceVolume},
        {"&Music", &oSettings.set_bMusic, &oSettings.set_nMusicVolume},
    };
    wxPanel *panel;
    wxSizer *content;
    wxFlexGridSizer *grid;
    wxSlider *slider;
    wxStaticText *number;
    int *percent;

    panel = AddPage("Sound", &content, PAGE_SOUND);
    grid = new wxFlexGridSizer(3, FromDIP(BORDER), FromDIP(BORDER));
    grid->AddGrowableCol(1);
    for (size_t i = 0; i < WXSIZEOF(aSounds); i++) {
        percent = aSounds[i].percent;
        AddCheckBox(panel, grid, aSounds[i].label, aSounds[i].enabled);
        slider = new wxSlider(panel, wxID_ANY, 0, 0, 100, wxDefaultPosition, FromDIP(wxSize(220, -1)));
        number = new wxStaticText(panel, wxID_ANY, "100 %");
        slider->Bind(wxEVT_SLIDER, [percent, number](wxCommandEvent &event) {
            *percent = event.GetInt();
            number->SetLabel(wxString::Format("%d %%", *percent));
            SND_ApplySettings();
        });
        if (percent == &oSettings.set_nSfxVolume) {
            slider->Bind(wxEVT_SCROLL_CHANGED, [](wxScrollEvent &event) {
                event.Skip();
                SND_PlayTestSound();
            });
        }
        grid->Add(slider, 1, wxEXPAND);
        grid->Add(number, 0, wxALIGN_CENTRE_VERTICAL);
        volumes.push_back({slider, number, percent});
    }
    content->Add(grid, 0, wxEXPAND);
}

/* Which controller is used, and whose names its buttons have */
void OptionsDialog::AddControllerChoices(wxPanel *panel, wxSizer *sizer)
{
    wxFlexGridSizer *grid;

    grid = new wxFlexGridSizer(2, FromDIP(BORDER), FromDIP(BORDER));
    grid->AddGrowableCol(1);
    grid->Add(new wxStaticText(panel, wxID_ANY, "Controller:"), 0, wxALIGN_CENTRE_VERTICAL);
    controllerChoice = new wxChoice(panel, wxID_ANY);
    controllerChoice->Bind(wxEVT_CHOICE, [this](wxCommandEvent &event) {
        PadDevice chosen = {"", ""};

        if (event.GetSelection() > 0) {
            chosen = controllers[event.GetSelection() - 1];
        }
        snprintf(oSettings.set_gamepadId, PAD_ID_SIZE, "%s", chosen.pde_id);
        snprintf(oSettings.set_gamepadName, PAD_NAME_SIZE, "%s", chosen.pde_name);
        PAD_Open();
        StopListening();
        Fit();
    });
    grid->Add(controllerChoice, 1, wxEXPAND);
    grid->Add(new wxStaticText(panel, wxID_ANY, "Button layout:"), 0, wxALIGN_CENTRE_VERTICAL);
    layoutChoice = new wxChoice(panel, wxID_ANY);
    for (int i = 0; i < NUM_BUTTON_LAYOUTS; i++) {
        layoutChoice->Append(apszButtonLayouts[i]);
    }
    layoutChoice->SetToolTip("Names of the buttons, here and in the options screen of the game");
    layoutChoice->Bind(wxEVT_CHOICE, [this](wxCommandEvent &event) {
        oSettings.set_eButtonLayout = event.GetSelection();
        StopListening();
        /* The new names can need more room */
        Fit();
    });
    grid->Add(layoutChoice, 1, wxEXPAND);
    sizer->Add(grid, 0, wxEXPAND | wxALL, FromDIP(BORDER / 2));
}

/* Keyboard and gamepad: a click on a button, then the next key belongs to the action */
void OptionsDialog::MakeBindingPage(int page)
{
    wxPanel *panel;
    wxSizer *content;
    wxFlexGridSizer *grid;
    wxButton *button;
    bool bKeyboard;

    bKeyboard = page == PAGE_KEYBOARD;
    panel = AddPage(bKeyboard ? "Keyboard" : "Controller", &content, page);
    if (!bKeyboard) {
        AddCheckBox(panel, content, "&Enable controller", &oSettings.set_bGamepad);
        AddControllerChoices(panel, content);
    }
    content->Add(new wxStaticText(panel, wxID_ANY,
                                  bKeyboard ? "Click on a button, then press a key for the action. Esc cancels."
                                            : "Click on a button, then press one of the controller. Esc cancels."),
                 0, wxALL, FromDIP(BORDER / 2));
    grid = new wxFlexGridSizer(4, FromDIP(BORDER / 2), FromDIP(BORDER));
    grid->AddGrowableCol(1);
    grid->AddGrowableCol(3);
    for (int i = bKeyboard ? 0 : FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        aBindLabels[bKeyboard][i] = new wxStaticText(panel, wxID_ANY, PAD_GetBindingLabel(i));
        grid->Add(aBindLabels[bKeyboard][i], 0, wxALIGN_CENTRE_VERTICAL);
        button = new wxButton(panel, wxID_ANY, "", wxDefaultPosition, FromDIP(wxSize(120, -1)));
        button->Bind(wxEVT_BUTTON, [this, page, i](wxCommandEvent &) { Listen(page, i); });
        grid->Add(button, 1, wxEXPAND);
        aBindButtons[bKeyboard][i] = button;
    }
    content->Add(grid, 0, wxEXPAND | wxALL, FromDIP(BORDER / 2));
}

void OptionsDialog::MakeGamePage()
{
    wxPanel *panel;
    wxSizer *content;
    wxString path;

    panel = AddPage("Game", &content, PAGE_GAME);
    AddCheckBox(panel, content, "Play the &videos", &oSettings.set_bVideos);
    AddCheckBox(panel, content, "&Pause when another window is in front", &oSettings.set_bPauseInBackground);
    path = wxString::FromUTF8(SYS_GetGamePath());
#if GAME_IS_FOLDER
    wxDirPickerCtrl *picker;

    content->Add(new wxStaticText(panel, wxID_ANY, "Folder with the installed game (used at the next start):"), 0,
                 wxALL, FromDIP(BORDER / 2));
    picker = new wxDirPickerCtrl(panel, wxID_ANY, path, "Folder of Gex");
    picker->Bind(wxEVT_DIRPICKER_CHANGED, [](wxFileDirPickerEvent &event) {
#else
    wxFilePickerCtrl *picker;

    content->Add(new wxStaticText(panel, wxID_ANY, "Image of the 3DO disc (used at the next start):"), 0, wxALL,
                 FromDIP(BORDER / 2));
    picker = new wxFilePickerCtrl(panel, wxID_ANY, path, "Image of the disc",
                                  "Images (*.iso;*.bin;*.img)|*.iso;*.bin;*.img|All files|*");
    picker->Bind(wxEVT_FILEPICKER_CHANGED, [](wxFileDirPickerEvent &event) {
#endif
        snprintf(SYS_GetGamePath(), GAME_PATH_SIZE, "%s", (const char *)event.GetPath().utf8_str());
    });
    content->Add(picker, 0, wxEXPAND | wxALL, FromDIP(BORDER / 2));
}

/* Changes of the game itself */
void OptionsDialog::MakeExtraPage()
{
    wxPanel *panel;
    wxSizer *content;

    panel = AddPage("Extra", &content, PAGE_EXTRA);
    AddCheckBox(panel, content, "&Draw all 240 lines", &oSettings.set_bAllLines)
        ->SetToolTip("The original draws only 224. In full screen it has black bars at the top and at the bottom");
    AddCheckBox(panel, content, "&60fps rendering", &oSettings.set_b60FpsRendering)
        ->SetToolTip("The original has 30fps. The speed and the rules of the game stay the same");
}

/* oSettings -> what the window shows */
void OptionsDialog::ShowSettings()
{
    for (const Check &check : checks) {
        check.box->SetValue(*check.value != 0);
    }
    for (const Volume &volume : volumes) {
        volume.slider->SetValue(*volume.value);
        volume.number->SetLabel(wxString::Format("%d %%", *volume.value));
    }
    ShowControllers();
    ShowBindings();
}

/* The list of the connected controllers. A chosen one that is not connected stays in it. true = the list has changed */
bool OptionsDialog::ShowControllers()
{
    PadDevice device;
    wxArrayString names;
    int selection;

    controllers.clear();
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (PAD_GetDevice(i, &device)) {
            controllers.push_back(device);
        }
    }
    names.Add("Automatic (" +
              (controllers.empty() ? wxString("none is connected") : wxString::FromUTF8(controllers[0].pde_name)) +
              ")");
    selection = 0;
    for (const PadDevice &controller : controllers) {
        names.Add(wxString::FromUTF8(controller.pde_name));
        if (strcmp(controller.pde_id, oSettings.set_gamepadId) == 0) {
            selection = (int)names.size() - 1;
        }
    }
    if (selection == 0 && oSettings.set_gamepadId[0] != '\0') {
        memcpy(device.pde_id, oSettings.set_gamepadId, PAD_ID_SIZE);
        memcpy(device.pde_name, oSettings.set_gamepadName, PAD_NAME_SIZE);
        controllers.push_back(device);
        selection = (int)names.size();
        names.Add(wxString::FromUTF8(device.pde_name) + " (not connected)");
    }
    if (names == controllerChoice->GetStrings() && selection == controllerChoice->GetSelection()) {
        return false;
    }
    controllerChoice->Set(names);
    controllerChoice->SetSelection(selection);
    return true;
}

/* The names of the keys and buttons, and the layout that they come from */
void OptionsDialog::ShowBindings()
{
    layoutChoice->SetString(LAYOUT_AUTO, wxString::Format("%s (%s)", apszButtonLayouts[LAYOUT_AUTO],
                                                          apszButtonLayouts[PAD_DetectLayout()]));
    layoutChoice->SetSelection(oSettings.set_eButtonLayout);
    for (int i = 0; i < NUM_BINDINGS; i++) {
        aBindLabels[1][i]->SetLabel(PAD_GetBindingLabel(i));
        aBindButtons[1][i]->SetLabel(
            wxControl::EscapeMnemonics(wxString::FromUTF8(SDL_GetScancodeName((SDL_Scancode)oSettings.set_aKeys[i]))));
        if (i >= FIRST_PAD_BINDING) {
            aBindLabels[0][i]->SetLabel(PAD_GetBindingLabel(i));
            aBindButtons[0][i]->SetLabel(PAD_GetButtonName(oSettings.set_aPadButtons[i]));
        }
    }
}

void OptionsDialog::Listen(int page, int binding)
{
    StopListening();
    iListenPage = page;
    iListenBinding = binding;
    bButtonsReleased = false;
    aBindButtons[page == PAGE_KEYBOARD][binding]->SetLabel(page == PAGE_KEYBOARD ? "Press a key..."
                                                                                 : "Press a button...");
}

void OptionsDialog::StopListening()
{
    iListenPage = -1;
    ShowBindings();
}

/* All keys come here before the controls of the window get them */
void OptionsDialog::OnKey(wxKeyEvent &event)
{
    int scancode;

    if (iListenPage < 0) {
        event.Skip();
        return;
    }
    if (event.GetKeyCode() == WXK_ESCAPE) {
        StopListening();
        return;
    }
    if (iListenPage == PAGE_KEYBOARD) {
        scancode = UI_GetScancode(event);
        if (PAD_CanBindKey(scancode)) {
            PAD_BindKey(iListenBinding, scancode);
            StopListening();
        }
        else {
            wxBell();
        }
    }
}

void OptionsDialog::OnTimer(wxTimerEvent &)
{
    int button;

#ifndef __WXMSW__
    /* On Windows wxWidgets passes on the messages of the other window too */
    SDL_PumpEvents();
#endif
    if (SDL_HasEvent(SDL_WINDOWEVENT)) {
        SDL_FlushEvent(SDL_WINDOWEVENT);
        VID_Repaint();
    }
    button = PAD_GetHeldButton();
    if (button == SDL_CONTROLLER_BUTTON_INVALID) {
        bButtonsReleased = true;
    }
    else if (iListenPage == PAGE_CONTROLLER && bButtonsReleased) {
        PAD_BindButton(iListenBinding, button);
        StopListening();
    }
    if (ShowControllers()) {
        /* One was connected or disconnected */
        PAD_Open();
        StopListening();
        Fit();
    }
}

void OptionsDialog::OnPageChanged()
{
    StopListening();
    /* Only here the music plays, so that the volume can be heard */
    AUD_Pause(book->GetSelection() != PAGE_SOUND);
    /* The page Extra changes the height of the picture */
    for (int i = 1; i <= MAX_WINDOW_SCALE; i++) {
        sizeChoice->SetString(SIZE_FIRST_SCALE + i - 1,
                              wxString::Format("%d x %d (%dx)", SCREEN_WIDTH * i, WINDOW_HEIGHT * i, i));
    }
}

/* OK, Cancel, Esc or the button in the title */
void OptionsDialog::OnClose(wxCommandEvent &event)
{
    int choice;

    timer.Stop();
    if (event.GetId() != wxID_OK) {
        oSettings = oOldSettings;
        PAD_Open();
        VID_Repaint();
        SND_ApplySettings();
    }
    AUD_Pause(true);
    choice = sizeChoice->GetSelection();
    EndModal(event.GetId());
    VID_FitWindow();
    if (event.GetId() == wxID_OK && choice == SIZE_FULLSCREEN) {
        VID_SetFullscreen(true);
    }
    else if (event.GetId() == wxID_OK && choice >= SIZE_FIRST_SCALE) {
        VID_SetWindowSize(SCREEN_WIDTH * (choice - SIZE_FIRST_SCALE + 1),
                          WINDOW_HEIGHT * (choice - SIZE_FIRST_SCALE + 1));
    }
}

/* Returns when the window is closed. The settings are changed then */
void UI_ShowOptions(void *pSdlWindow, int page)
{
    if (!UI_Start()) {
        return;
    }
    GameWindowLock lock(pSdlWindow);
    OptionsDialog dialog(pSdlWindow, page);

    lock.Own(&dialog);
    /* The gamepad also works while the window of the game is not in front */
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    dialog.ShowModal();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    lock.Release();
}

void UI_ShowAbout(void *pSdlWindow)
{
    if (!UI_Start()) {
        return;
    }
    GameWindowLock lock(pSdlWindow);
    wxMessageDialog dialog(NULL,
                           wxString("Cross-platform port of the ") + (GAME_IS_FOLDER ? "PC" : "3DO") +
                               " version, based on SDL2.\n\nGex was made by Crystal Dynamics. This program is a "
                               "decompilation by fans and contains no files of the game.\n\n"
                               "Special thanks to keeganator, hydrolox and Longestboi",
                           "About Gex", wxOK | wxICON_INFORMATION);

    dialog.ShowModal();
}

/* The files of the game were not found: the user shows where they are. false = Cancel */
bool UI_ChooseGame(char *path, size_t size)
{
    wxString chosen;

    if (!UI_Start()) {
        return false;
    }
#if GAME_IS_FOLDER
    wxDirDialog dialog(NULL, "Where is Gex installed? Choose the folder with GEX.exe", wxEmptyString,
                       wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
#else
    wxFileDialog dialog(NULL, "Choose the image of your 3DO disc of Gex", wxEmptyString, wxEmptyString,
                        "Images (*.iso;*.bin;*.img)|*.iso;*.bin;*.img|All files|*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
#endif
    if (dialog.ShowModal() != wxID_OK) {
        return false;
    }
    chosen = dialog.GetPath();
    snprintf(path, size, "%s", (const char *)chosen.utf8_str());
    return true;
}

#ifdef __WXMSW__

static HWND hMenuWindow;
static wxMenuBar *pMenuBar;
static int iMenuCommand;

/* The menu bar sends its messages to the window of SDL. SYS_PumpEvents carries the command out */
static LRESULT CALLBACK UI_MenuProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    switch (msg) {
    case WM_COMMAND:
        if (HIWORD(wParam) == 0 && LOWORD(wParam) > CMD_NONE && LOWORD(wParam) < NUM_COMMANDS) {
            iMenuCommand = LOWORD(wParam);
            return 0;
        }
        break;
    case WM_ENTERMENULOOP:
        /* The game stands still while the menu is open */
        AUD_Pause(true);
        pMenuBar->Check(CMD_INTEGER_SCALE, oSettings.set_bIntegerScale != 0);
        break;
    case WM_EXITMENULOOP:
        AUD_Pause(WIN_IsPaused());
        break;
    }
    return DefSubclassProc(hWnd, msg, wParam, lParam);
}

static wxMenuBar *UI_MakeMenuBar()
{
    wxMenu *game;
    wxMenu *options;
    wxMenu *help;
    wxMenuBar *bar;

    game = new wxMenu;
#if HAS_NEW_GAME_COMMAND
    game->Append(CMD_NEW_GAME, "&New game\tF2");
#endif
    game->Append(CMD_PAUSE, "&Pause\tF3");
    game->AppendSeparator();
    game->Append(CMD_EXIT, "E&xit\tEsc");
    options = new wxMenu;
    options->Append(CMD_OPTIONS + PAGE_DISPLAY, "&Display...\tF1");
    options->Append(CMD_OPTIONS + PAGE_SOUND, "&Sound...");
    options->Append(CMD_OPTIONS + PAGE_CONTROLLER, "&Controller...");
    options->Append(CMD_OPTIONS + PAGE_KEYBOARD, "&Keyboard...");
    options->Append(CMD_OPTIONS + PAGE_GAME, "&Game...");
    options->Append(CMD_OPTIONS + PAGE_EXTRA, "&Extra...");
    options->AppendSeparator();
    options->Append(CMD_FULLSCREEN, "&Full screen\tF4");
    options->AppendCheckItem(CMD_INTEGER_SCALE, "&Integer scaling");
    help = new wxMenu;
    help->Append(CMD_ABOUT, "&About Gex...");
    bar = new wxMenuBar;
    bar->Append(game, "&Game");
    bar->Append(options, "&Options");
    bar->Append(help, "&Help");
    return bar;
}

void UI_AttachMenu(void *pSdlWindow)
{
    SDL_SysWMinfo info;

    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo((SDL_Window *)pSdlWindow, &info) || info.subsystem != SDL_SYSWM_WINDOWS || !UI_Start()) {
        return;
    }
    hMenuWindow = info.info.win.window;
    pMenuBar = UI_MakeMenuBar();
    pMenuBar->Create();
    SetWindowSubclass(hMenuWindow, UI_MenuProc, 1, 0);
}

void UI_ShowMenu(bool bShow)
{
    if (pMenuBar != NULL) {
        SetMenu(hMenuWindow, bShow ? (HMENU)pMenuBar->GetHMenu() : NULL);
    }
}

int UI_TakeCommand(void)
{
    int command;

    command = iMenuCommand;
    iMenuCommand = CMD_NONE;
    return command;
}

/* Before the window of the game is closed */
static void UI_DetachMenu()
{
    if (pMenuBar != NULL) {
        SetMenu(hMenuWindow, NULL);
        RemoveWindowSubclass(hMenuWindow, UI_MenuProc, 1);
        delete pMenuBar;
        pMenuBar = NULL;
    }
}

#else

/* Only Windows has menu bars that can be added to the window of another library. F1 opens the options everywhere */
void UI_AttachMenu(void *)
{
}

void UI_ShowMenu(bool)
{
}

int UI_TakeCommand(void)
{
    return CMD_NONE;
}

static void UI_DetachMenu()
{
}

#endif

void UI_Close(void)
{
    UI_DetachMenu();
    if (bWxStarted) {
        bWxStarted = false;
        wxEntryCleanup();
    }
}
