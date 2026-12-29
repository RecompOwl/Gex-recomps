/* Keyboard and gamepads */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000
#define GUID_TEXT_SIZE 33

static const uint auBindingBits[NUM_BINDINGS] = {
    [BIND_UP] = PADBIT_UP,   [BIND_DOWN] = PADBIT_DOWN,    [BIND_LEFT] = PADBIT_LEFT,     [BIND_RIGHT] = PADBIT_RIGHT,
    [BIND_A] = PADBIT_A,     [BIND_B] = PADBIT_B,          [BIND_C] = PADBIT_C,           [BIND_X] = PADBIT_X,
    [BIND_P] = PADBIT_START, [BIND_L] = PADBIT_LEFT_SHIFT, [BIND_R] = PADBIT_RIGHT_SHIFT,
};

static SDL_GameController *apGamepads[NUM_PADS];
static bool bStartFromMenu;
/* A gamepad was used last, not the keyboard */
static bool bGamepadUsed;

void PAD_Close(void)
{
    int pad;

    for (pad = 0; pad < NUM_PADS; pad++) {
        if (apGamepads[pad] != NULL) {
            SDL_GameControllerClose(apGamepads[pad]);
            apGamepads[pad] = NULL;
        }
    }
}

/* Which pad has this number of SDL. -1 = none */
static int PAD_Find(SDL_JoystickID instance)
{
    int pad;

    for (pad = 0; pad < NUM_PADS; pad++) {
        if (apGamepads[pad] != NULL &&
            SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(apGamepads[pad])) == instance) {
            return pad;
        }
    }
    return -1;
}

/* A connected gamepad for the settings and the options window. Two of the same model have the same number of SDL, so they are
   counted. false = this device is not a gamepad */
bool PAD_GetDevice(int device, PadDevice *info)
{
    char szModel[GUID_TEXT_SIZE];
    char szOther[GUID_TEXT_SIZE];
    const char *name;
    int number;
    int i;

    if (!SDL_IsGameController(device)) {
        return false;
    }
    SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(device), szModel, sizeof(szModel));
    number = 1;
    for (i = 0; i < device; i++) {
        SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(i), szOther, sizeof(szOther));
        if (strcmp(szModel, szOther) == 0) {
            number++;
        }
    }
    snprintf(info->pde_id, sizeof(info->pde_id), "%s-%d", szModel, number);
    name = SDL_GameControllerNameForIndex(device);
    if (name == NULL) {
        name = "Controller";
    }
    if (number > 1) {
        snprintf(info->pde_name, sizeof(info->pde_name), "%s (%d)", name, number);
    }
    else {
        snprintf(info->pde_name, sizeof(info->pde_name), "%s", name);
    }
    return true;
}

/* The gamepad that was chosen in the options. -1 = none was chosen, or it is not connected */
static int PAD_FindChosenDevice(void)
{
    PadDevice info;
    int i;

    for (i = 0; i < SDL_NumJoysticks(); i++) {
        if (PAD_GetDevice(i, &info) && strcmp(info.pde_id, oSettings.set_gamepadId) == 0) {
            return i;
        }
    }
    return -1;
}

/* This gamepad becomes the first pad, or the second one if there is a first one */
static void PAD_Take(int device)
{
    int pad;

    if (!SDL_IsGameController(device) || PAD_Find(SDL_JoystickGetDeviceInstanceID(device)) >= 0) {
        return;
    }
    for (pad = 0; pad < NUM_PADS; pad++) {
        if (apGamepads[pad] == NULL) {
            apGamepads[pad] = SDL_GameControllerOpen(device);
            return;
        }
    }
}

/* The gamepad that was chosen in the options becomes the first pad. If there is none, the first one that SDL knows. Call it
   again after another was chosen */
void PAD_Open(void)
{
    int chosen;
    int i;

    PAD_Close();
    chosen = PAD_FindChosenDevice();
    if (chosen >= 0) {
        PAD_Take(chosen);
    }
    for (i = 0; i < SDL_NumJoysticks(); i++) {
        PAD_Take(i);
    }
    if (apGamepads[0] == NULL) {
        bGamepadUsed = false;
    }
}

void PAD_DeviceAdded(int device)
{
    if (device == PAD_FindChosenDevice() && PAD_Find(SDL_JoystickGetDeviceInstanceID(device)) != 0) {
        PAD_Open();
    }
    else {
        /* SDL also reports the gamepads that PAD_Open has taken already. They stay as they are */
        PAD_Take(device);
    }
}

void PAD_DeviceRemoved(int instance)
{
    if (PAD_Find(instance) >= 0) {
        /* The other one becomes the first pad */
        PAD_Open();
    }
}

/* Something was pressed on a gamepad or on the keyboard */
void PAD_SetGamepadUsed(bool bUsed)
{
    bGamepadUsed = bUsed;
}

/* A stick or trigger was moved. Near the middle it does not count: a stick that nobody touches is never quite still */
void PAD_AxisMoved(int position)
{
    if (position < -STICK_DEAD_ZONE || position > STICK_DEAD_ZONE) {
        bGamepadUsed = true;
    }
}

/* Do the screens show the buttons of the gamepad? Otherwise the keys. It is the device that was used last */
bool PAD_IsGamepadUsed(void)
{
    return bGamepadUsed && oSettings.set_bGamepad != 0;
}

/* Do the screens show the pad of the 3DO, as in the original? */
bool PAD_Is3doPadShown(void)
{
    return PAD_IsGamepadUsed() && oSettings.set_eButtonLayout == LAYOUT_3DO;
}

/* Gives the new key or button to an action. The action that had it gets the old one of this action */
static void PAD_Bind(int *aBindings, int first, int binding, int key)
{
    int i;

    for (i = first; i < NUM_BINDINGS; i++) {
        if (aBindings[i] == key) {
            aBindings[i] = aBindings[binding];
        }
    }
    aBindings[binding] = key;
}

/* Keys that do something else already: the function keys, Esc and Tab */
bool PAD_CanBindKey(int scancode)
{
    return scancode != SDL_SCANCODE_UNKNOWN && scancode != SDL_SCANCODE_ESCAPE && scancode != SDL_SCANCODE_TAB &&
           !(scancode >= SDL_SCANCODE_F1 && scancode <= SDL_SCANCODE_F12);
}

void PAD_BindKey(int binding, int scancode)
{
    PAD_Bind(oSettings.set_aKeys, 0, binding, scancode);
}

void PAD_BindButton(int binding, int button)
{
    PAD_Bind(oSettings.set_aPadButtons, FIRST_PAD_BINDING, binding, button);
}

/* A button that is held now, -1 = none. Not the directions, they are fixed */
int PAD_GetHeldButton(void)
{
    int pad;
    int button;

    SDL_GameControllerUpdate();
    for (pad = 0; pad < NUM_PADS; pad++) {
        for (button = 0; button < SDL_CONTROLLER_BUTTON_MAX; button++) {
            if (apGamepads[pad] != NULL && button != SDL_CONTROLLER_BUTTON_GUIDE &&
                !(button >= SDL_CONTROLLER_BUTTON_DPAD_UP && button <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT) &&
                SDL_GameControllerGetButton(apGamepads[pad], (SDL_GameControllerButton)button)) {
                return button;
            }
        }
    }
    return SDL_CONTROLLER_BUTTON_INVALID;
}

/* Colours of the buttons on the controllers, 0xRRGGBB */
#define XBOX_GREEN 0x30d030
#define XBOX_RED 0xf83020
#define XBOX_BLUE 0x2880ff
#define XBOX_YELLOW 0xffd010
#define PLAYSTATION_BLUE 0x78a8f8
#define PLAYSTATION_RED 0xff5050
#define PLAYSTATION_PINK 0xf880d8
#define PLAYSTATION_GREEN 0x30e0b0
/* The other buttons have white or grey signs */
#define BUTTON_GREY 0xd0d0d8

/* What is written on the buttons of the controllers. SDL names all of them like those of the Xbox, by their place: the lower
   one is always A. On Nintendo controllers all signs are grey */
typedef struct ButtonName {
    int bna_button; /* SDL_GameControllerButton */
    const char *bna_xbox;
    uint bna_xboxColour;
    const char *bna_playStation;
    uint bna_playStationColour;
    const char *bna_nintendo;
} ButtonName;

static const ButtonName aButtonNames[] = {
    {SDL_CONTROLLER_BUTTON_A, "A", XBOX_GREEN, "Cross", PLAYSTATION_BLUE, "B"},
    {SDL_CONTROLLER_BUTTON_B, "B", XBOX_RED, "Circle", PLAYSTATION_RED, "A"},
    {SDL_CONTROLLER_BUTTON_X, "X", XBOX_BLUE, "Square", PLAYSTATION_PINK, "Y"},
    {SDL_CONTROLLER_BUTTON_Y, "Y", XBOX_YELLOW, "Triangle", PLAYSTATION_GREEN, "X"},
    {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, "LB", BUTTON_GREY, "L1", BUTTON_GREY, "L"},
    {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, "RB", BUTTON_GREY, "R1", BUTTON_GREY, "R"},
    {SDL_CONTROLLER_BUTTON_LEFTSTICK, "LS", BUTTON_GREY, "L3", BUTTON_GREY, "LS"},
    {SDL_CONTROLLER_BUTTON_RIGHTSTICK, "RS", BUTTON_GREY, "R3", BUTTON_GREY, "RS"},
    {SDL_CONTROLLER_BUTTON_BACK, "Back", BUTTON_GREY, "Share", BUTTON_GREY, "Minus"},
    {SDL_CONTROLLER_BUTTON_START, "Start", BUTTON_GREY, "Options", BUTTON_GREY, "Plus"},
};

static const ButtonName *PAD_FindButtonName(int button)
{
    int i;

    for (i = 0; i < COUNT_OF(aButtonNames); i++) {
        if (aButtonNames[i].bna_button == button) {
            return &aButtonNames[i];
        }
    }
    return NULL;
}

/* The layout of the gamepad that is connected. Unknown ones mostly have the letters of the Xbox */
int PAD_DetectLayout(void)
{
    switch (SDL_GameControllerGetType(apGamepads[0])) {
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return LAYOUT_PLAYSTATION;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
#if SDL_VERSION_ATLEAST(2, 24, 0)
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
#endif
        return LAYOUT_NINTENDO;
    default:
        return LAYOUT_XBOX;
    }
}

/* The controller whose names the buttons have. No gamepad has those of the 3DO pad, so that layout does not change them */
static int PAD_GetLayout(void)
{
    if (oSettings.set_eButtonLayout == LAYOUT_AUTO || oSettings.set_eButtonLayout == LAYOUT_3DO) {
        return PAD_DetectLayout();
    }
    return oSettings.set_eButtonLayout;
}

/* The name of a button in the chosen layout */
const char *PAD_GetButtonName(int button)
{
    const ButtonName *entry;
    const char *name;

    entry = PAD_FindButtonName(button);
    if (entry == NULL) {
        /* The name that SDL gives it */
        name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)button);
        return name != NULL ? name : "?";
    }
    switch (PAD_GetLayout()) {
    case LAYOUT_PLAYSTATION:
        return entry->bna_playStation;
    case LAYOUT_NINTENDO:
        return entry->bna_nintendo;
    default:
        return entry->bna_xbox;
    }
}

/* Keys whose sign is not in the font of the game, or whose name is too long */
static const struct {
    SDL_Scancode key;
    const char *name;
} aKeyNames[] = {
    {SDL_SCANCODE_MINUS, "Minus"},         {SDL_SCANCODE_EQUALS, "Equals"},
    {SDL_SCANCODE_LEFTBRACKET, "LBrackt"}, {SDL_SCANCODE_RIGHTBRACKET, "RBrackt"},
    {SDL_SCANCODE_BACKSLASH, "BkSlash"},   {SDL_SCANCODE_NONUSBACKSLASH, "BkSlash"},
    {SDL_SCANCODE_NONUSHASH, "Hash"},      {SDL_SCANCODE_SEMICOLON, "Semicln"},
    {SDL_SCANCODE_APOSTROPHE, "Quote"},    {SDL_SCANCODE_GRAVE, "Grave"},
    {SDL_SCANCODE_COMMA, "Comma"},         {SDL_SCANCODE_PERIOD, "Period"},
    {SDL_SCANCODE_SLASH, "Slash"},         {SDL_SCANCODE_BACKSPACE, "BkSpace"},
};

/* The name of a key for the screens of the game */
static const char *PAD_GetKeyNameInGame(int scancode)
{
    int i;

    for (i = 0; i < COUNT_OF(aKeyNames); i++) {
        if ((int)aKeyNames[i].key == scancode) {
            return aKeyNames[i].name;
        }
    }
    return SDL_GetScancodeName((SDL_Scancode)scancode);
}

/* Names of keys for the screens of the game, which have little room: "LShift" */
static const char *PAD_GetShortKeyName(int scancode)
{
    static char szName[8];
    const char *name;
    int length;

    name = PAD_GetKeyNameInGame(scancode);
    length = 0;
    if (strncmp(name, "Left ", 5) == 0) {
        szName[length++] = 'L';
        name += 5;
    }
    else if (strncmp(name, "Right ", 6) == 0) {
        szName[length++] = 'R';
        name += 6;
    }
    for (; *name != '\0' && length < (int)sizeof(szName) - 1; name++) {
        if (*name != ' ') {
            szName[length++] = *name;
        }
    }
    szName[length] = '\0';
    return length > 0 ? szName : "?";
}

/* Name of the key or button for the screens of the game. Not for the directions, the gamepad has no names for them */
const char *PAD_GetBindingName(int binding)
{
    static const char *const apsz3doNames[NUM_BINDINGS] = {
        [BIND_A] = "A",     [BIND_B] = "B", [BIND_C] = "C", [BIND_X] = "X",
        [BIND_P] = "START", [BIND_L] = "L", [BIND_R] = "R",
    };

    if (!PAD_IsGamepadUsed()) {
        return PAD_GetShortKeyName(oSettings.set_aKeys[binding]);
    }
    if (PAD_Is3doPadShown()) {
        return apsz3doNames[binding];
    }
    return PAD_GetButtonName(oSettings.set_aPadButtons[binding]);
}

/* The colour of this name. Keys and the 3DO pad have the one of the font */
uint PAD_GetBindingColour(int binding)
{
    const ButtonName *entry;

    if (!PAD_IsGamepadUsed() || PAD_Is3doPadShown()) {
        return TEXT_COLOUR_NORMAL;
    }
    entry = PAD_FindButtonName(oSettings.set_aPadButtons[binding]);
    if (entry == NULL || PAD_GetLayout() == LAYOUT_NINTENDO) {
        return BUTTON_GREY;
    }
    return PAD_GetLayout() == LAYOUT_PLAYSTATION ? entry->bna_playStationColour : entry->bna_xboxColour;
}

/* "Pause" of the menu bar: Start is pressed for one tick */
void PAD_PressStart(void)
{
    bStartFromMenu = true;
}

static uint PAD_Read(SDL_GameController *pGamepad)
{
    uint bits;
    int x;
    int y;
    int i;

    bits = 0;
    if (pGamepad == NULL || oSettings.set_bGamepad == 0) {
        return 0;
    }
    for (i = FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        if (SDL_GameControllerGetButton(pGamepad, (SDL_GameControllerButton)oSettings.set_aPadButtons[i])) {
            bits |= auBindingBits[i];
        }
    }
    x = SDL_GameControllerGetAxis(pGamepad, SDL_CONTROLLER_AXIS_LEFTX);
    y = SDL_GameControllerGetAxis(pGamepad, SDL_CONTROLLER_AXIS_LEFTY);
    if (y < -STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_UP)) {
        bits |= PADBIT_UP;
    }
    if (y > STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) {
        bits |= PADBIT_DOWN;
    }
    if (x < -STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) {
        bits |= PADBIT_LEFT;
    }
    if (x > STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
        bits |= PADBIT_RIGHT;
    }
    return bits;
}

/* Keys of the PC version that are always there, besides those of the settings */
static const struct {
    SDL_Scancode key;
    uint bits;
} aExtraKeys[] = {
    {SDL_SCANCODE_F3, PADBIT_START},
    {SDL_SCANCODE_PAUSE, PADBIT_START},
    {SDL_SCANCODE_KP_ENTER, PADBIT_START},
};

static uint WIN_PollKeyboard(void)
{
    const Uint8 *keys;
    uint bits;
    int i;

    bits = 0;
    keys = SDL_GetKeyboardState(NULL);
    /* Alt+Enter is not a button */
    if ((SDL_GetModState() & KMOD_ALT) == 0) {
        for (i = 0; i < NUM_BINDINGS; i++) {
            if (keys[oSettings.set_aKeys[i]]) {
                bits |= auBindingBits[i];
            }
        }
        for (i = 0; i < COUNT_OF(aExtraKeys); i++) {
            if (keys[aExtraKeys[i].key]) {
                bits |= aExtraKeys[i].bits;
            }
        }
    }
    /* Pause does nothing on the title screen, but Enter should choose there */
    if (iCurrentLevel == LV_TITLE && (bits & PADBIT_START) != 0) {
        bits |= PADBIT_A;
    }
    return bits;
}

/* While Tab is held the keyboard is the second pad */
static bool WIN_IsKeyboardSecondPad(void)
{
    return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB] != 0;
}

/* Buttons (E_PADBIT) of keyboard and gamepad together */
uint WIN_PollKeyboardAndJoystick(void)
{
    uint bits;

    if (bTrace != 0) {
        return TRACE_GetPad(0);
    }
    if (!bLookingAhead) {
        SYS_PumpEvents();
    }
    if (bInputActive == 0) {
        return 0;
    }
    bits = PAD_Read(apGamepads[0]);
    /* It waits for the real tick */
    if (bStartFromMenu && !bLookingAhead) {
        bStartFromMenu = false;
        bits |= PADBIT_START;
    }
    if (!WIN_IsKeyboardSecondPad()) {
        bits |= WIN_PollKeyboard();
    }
    return bits;
}

/* The second gamepad */
uint WIN_PollSecondPad(void)
{
    uint bits;

    if (bTrace != 0) {
        return TRACE_GetPad(1);
    }
    if (bInputActive == 0) {
        return 0;
    }
    bits = PAD_Read(apGamepads[1]);
    if (WIN_IsKeyboardSecondPad()) {
        bits |= WIN_PollKeyboard();
    }
    return bits;
}
