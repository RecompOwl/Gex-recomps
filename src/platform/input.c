/* Keyboard and gamepads */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000

static const uint auBindingBits[NUM_BINDINGS] = {
    [BIND_UP] = PADBIT_UP,   [BIND_DOWN] = PADBIT_DOWN,    [BIND_LEFT] = PADBIT_LEFT,     [BIND_RIGHT] = PADBIT_RIGHT,
    [BIND_A] = PADBIT_A,     [BIND_B] = PADBIT_B,          [BIND_C] = PADBIT_C,           [BIND_X] = PADBIT_X,
    [BIND_P] = PADBIT_START, [BIND_L] = PADBIT_LEFT_SHIFT, [BIND_R] = PADBIT_RIGHT_SHIFT,
};

static SDL_GameController *apGamepads[NUM_PADS];
static bool bStartFromMenu;

/* Takes the first gamepads that are there */
void PAD_Open(void)
{
    int i;

    for (i = 0; i < SDL_NumJoysticks(); i++) {
        PAD_DeviceAdded(i);
    }
}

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

void PAD_DeviceAdded(int device)
{
    int pad;

    /* SDL also reports the gamepads that PAD_Open has taken already */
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

void PAD_DeviceRemoved(int instance)
{
    if (PAD_Find(instance) >= 0) {
        /* The other one becomes the first pad */
        PAD_Close();
        PAD_Open();
    }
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

/* What is written on the buttons of the controllers. SDL names all of them like those of the Xbox */
typedef struct ButtonName {
    int bna_button; /* SDL_GameControllerButton */
    const char *bna_xbox;
    const char *bna_playStation;
} ButtonName;

static const ButtonName aButtonNames[] = {
    {SDL_CONTROLLER_BUTTON_A, "A", "Cross"},          {SDL_CONTROLLER_BUTTON_B, "B", "Circle"},
    {SDL_CONTROLLER_BUTTON_X, "X", "Square"},         {SDL_CONTROLLER_BUTTON_Y, "Y", "Triangle"},
    {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, "LB", "L1"}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, "RB", "R1"},
    {SDL_CONTROLLER_BUTTON_LEFTSTICK, "LS", "L3"},    {SDL_CONTROLLER_BUTTON_RIGHTSTICK, "RS", "R3"},
    {SDL_CONTROLLER_BUTTON_BACK, "Back", "Share"},    {SDL_CONTROLLER_BUTTON_START, "Start", "Options"},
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

/* The name of a button in the chosen layout. No gamepad has the names of the 3DO pad, that layout shows both: "A / Cross" */
const char *PAD_GetButtonName(int button)
{
    static char szBothNames[32];
    const ButtonName *entry;
    const char *name;

    entry = PAD_FindButtonName(button);
    if (entry == NULL) {
        /* The name that SDL gives it */
        name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)button);
        return name != NULL ? name : "?";
    }
    switch (oSettings.set_eButtonLayout) {
    case LAYOUT_PLAYSTATION:
        return entry->bna_playStation;
    case LAYOUT_XBOX:
        return entry->bna_xbox;
    default:
        snprintf(szBothNames, sizeof(szBothNames), "%s / %s", entry->bna_xbox, entry->bna_playStation);
        return szBothNames;
    }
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
    SYS_PumpEvents();
    if (bInputActive == 0) {
        return 0;
    }
    bits = PAD_Read(apGamepads[0]);
    if (bStartFromMenu) {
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
