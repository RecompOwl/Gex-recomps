/* Keyboard and gamepad */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000

static const uint auBindingBits[NUM_BINDINGS] = {PADBIT_UP, PADBIT_DOWN, PADBIT_LEFT, PADBIT_RIGHT,
                                                 PADBIT_B,  PADBIT_C,    PADBIT_A,    PADBIT_LEFT_SHIFT};

static SDL_GameController *pGamepad;
static int iQueuedKey;
/* The last key and the last button of the gamepad since the previous tick, for the options */
static int iQueuedScancode;
static int iNewScancode;
static int iQueuedButton = SDL_CONTROLLER_BUTTON_INVALID;
static int iNewButton = SDL_CONTROLLER_BUTTON_INVALID;
/* The gamepad was used last, not the keyboard */
static bool bGamepadUsed;

/* Takes the first gamepad that is there */
void PAD_Open(void)
{
    int i;

    for (i = 0; i < SDL_NumJoysticks() && pGamepad == NULL; i++) {
        PAD_DeviceAdded(i);
    }
}

void PAD_Close(void)
{
    if (pGamepad != NULL) {
        SDL_GameControllerClose(pGamepad);
        pGamepad = NULL;
    }
}

void PAD_DeviceAdded(int device)
{
    if (pGamepad == NULL && SDL_IsGameController(device)) {
        pGamepad = SDL_GameControllerOpen(device);
    }
}

void PAD_DeviceRemoved(int instance)
{
    if (pGamepad != NULL && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pGamepad)) == instance) {
        PAD_Close();
        PAD_Open();
        if (pGamepad == NULL) {
            bGamepadUsed = false;
        }
    }
}

/* Something was pressed on the gamepad or on the keyboard */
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

/* A key was pressed, or repeats: E_KEY, a letter or a digit */
void KEY_Pressed(int key, int scancode)
{
    iQueuedKey = key;
    iQueuedScancode = scancode;
}

void PAD_ButtonPressed(int button)
{
    iQueuedButton = button;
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

/* Keys that do something else already: the function keys, Esc and Enter */
bool PAD_CanBindKey(int scancode)
{
    return scancode != SDL_SCANCODE_UNKNOWN && scancode != SDL_SCANCODE_ESCAPE && scancode != SDL_SCANCODE_RETURN &&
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
    int button;

    SDL_GameControllerUpdate();
    for (button = 0; button < SDL_CONTROLLER_BUTTON_MAX; button++) {
        if (pGamepad != NULL && button != SDL_CONTROLLER_BUTTON_GUIDE && button != SDL_CONTROLLER_BUTTON_START &&
            !(button >= SDL_CONTROLLER_BUTTON_DPAD_UP && button <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT) &&
            SDL_GameControllerGetButton(pGamepad, (SDL_GameControllerButton)button)) {
            return button;
        }
    }
    return SDL_CONTROLLER_BUTTON_INVALID;
}

/* Was a key or button pressed in this tick? Then it belongs to this action from now on. Not the ones for the directions and
   the menus */
bool PAD_BindPressed(int binding)
{
    int i;

    if (iNewButton != SDL_CONTROLLER_BUTTON_INVALID) {
        if (iNewButton == SDL_CONTROLLER_BUTTON_BACK || iNewButton == SDL_CONTROLLER_BUTTON_GUIDE ||
            (iNewButton >= SDL_CONTROLLER_BUTTON_DPAD_UP && iNewButton <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
            return false;
        }
        PAD_Bind(oSettings.set_aPadButtons, FIRST_PAD_BINDING, binding, iNewButton);
        return true;
    }
    if (iNewScancode == SDL_SCANCODE_UNKNOWN || iNewScancode == SDL_SCANCODE_RETURN ||
        iNewScancode == SDL_SCANCODE_ESCAPE || (iNewScancode >= SDL_SCANCODE_F1 && iNewScancode <= SDL_SCANCODE_F12)) {
        return false;
    }
    for (i = 0; i < FIRST_PAD_BINDING; i++) {
        if (iNewScancode == oSettings.set_aKeys[i]) {
            return false;
        }
    }
    PAD_Bind(oSettings.set_aKeys, FIRST_PAD_BINDING, binding, iNewScancode);
    return true;
}

/* Colours of the buttons on the controllers, 0xRRGGBB */
#define XBOX_GREEN 0x30d030
#define XBOX_RED 0xf83020
#define XBOX_BLUE 0x2880ff
#define XBOX_YELLOW 0xffd010
/* The other buttons have white or grey signs */
#define BUTTON_GREY 0xd0d0d8

/* What is written on the buttons of the controllers. SDL names all of them like those of the Xbox */
typedef struct ButtonName {
    int bna_button; /* SDL_GameControllerButton */
    const char *bna_xbox;
    uint bna_xboxColour;
    const char *bna_playStation;
    const char *bna_playStationInGame; /* The font of the game has the four shapes instead of % ^ $ # */
    uint bna_playStationColour; /* The shapes in the font have the right colours already */
} ButtonName;

static const ButtonName aButtonNames[] = {
    {SDL_CONTROLLER_BUTTON_A, "A", XBOX_GREEN, "Cross", "%", TEXT_COLOUR_NORMAL},
    {SDL_CONTROLLER_BUTTON_B, "B", XBOX_RED, "Circle", "^", TEXT_COLOUR_NORMAL},
    {SDL_CONTROLLER_BUTTON_X, "X", XBOX_BLUE, "Square", "$", TEXT_COLOUR_NORMAL},
    {SDL_CONTROLLER_BUTTON_Y, "Y", XBOX_YELLOW, "Triangle", "#", TEXT_COLOUR_NORMAL},
    {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, "LB", BUTTON_GREY, "L1", "L1", BUTTON_GREY},
    {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, "RB", BUTTON_GREY, "R1", "R1", BUTTON_GREY},
    {SDL_CONTROLLER_BUTTON_LEFTSTICK, "LS", BUTTON_GREY, "L3", "L3", BUTTON_GREY},
    {SDL_CONTROLLER_BUTTON_RIGHTSTICK, "RS", BUTTON_GREY, "R3", "R3", BUTTON_GREY},
    {SDL_CONTROLLER_BUTTON_BACK, "Back", BUTTON_GREY, "Share", "Share", BUTTON_GREY},
    {SDL_CONTROLLER_BUTTON_START, "Start", BUTTON_GREY, "Options", "Options", BUTTON_GREY},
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

/* The name of a button in the chosen layout. Buttons that are not in the list have the name that SDL gives them */
const char *PAD_GetButtonName(int button)
{
    const ButtonName *entry;
    const char *name;

    entry = PAD_FindButtonName(button);
    if (entry != NULL) {
        return oSettings.set_eButtonLayout == LAYOUT_PLAYSTATION ? entry->bna_playStation : entry->bna_xbox;
    }
    name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)button);
    return name != NULL ? name : "?";
}

/* The name in the options screen of the game. The PlayStation layout has the shapes of the original screen */
static const char *PAD_GetButtonNameInGame(int button)
{
    const ButtonName *entry;

    entry = PAD_FindButtonName(button);
    if (entry != NULL && oSettings.set_eButtonLayout == LAYOUT_PLAYSTATION) {
        return entry->bna_playStationInGame;
    }
    return PAD_GetButtonName(button);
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

/* Name of the key or button for the screens of the game, which have little room: "LShift" */
char *PAD_GetBindingName(int binding)
{
    static char aszNames[NUM_BINDINGS][8];
    const char *name;
    char *out;
    int i;

    if (PAD_IsGamepadUsed()) {
        name = PAD_GetButtonNameInGame(oSettings.set_aPadButtons[binding]);
    }
    else {
        name = PAD_GetKeyNameInGame(oSettings.set_aKeys[binding]);
    }
    if (name == NULL || name[0] == '\0') {
        name = "?";
    }
    out = aszNames[binding];
    if (strncmp(name, "Left ", 5) == 0) {
        *out++ = 'L';
        name += 5;
    }
    else if (strncmp(name, "Right ", 6) == 0) {
        *out++ = 'R';
        name += 6;
    }
    for (i = (int)(out - aszNames[binding]); *name != '\0' && i < (int)sizeof(aszNames[binding]) - 1; name++) {
        if (*name != ' ') {
            aszNames[binding][i] = *name;
            i++;
        }
    }
    aszNames[binding][i] = '\0';
    /* SDL writes its names of buttons with small letters */
    aszNames[binding][0] = (char)toupper((byte)aszNames[binding][0]);
    return aszNames[binding];
}

/* The colour of this name: that of the button, keys have the one of the font */
uint PAD_GetBindingColour(int binding)
{
    const ButtonName *entry;

    if (!PAD_IsGamepadUsed()) {
        return TEXT_COLOUR_NORMAL;
    }
    entry = PAD_FindButtonName(oSettings.set_aPadButtons[binding]);
    if (entry == NULL) {
        return BUTTON_GREY;
    }
    return oSettings.set_eButtonLayout == LAYOUT_PLAYSTATION ? entry->bna_playStationColour : entry->bna_xboxColour;
}

static uint PAD_Read(void)
{
    uint bits;
    int x;
    int y;
    int i;

    bits = 0;
    for (i = FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        if (SDL_GameControllerGetButton(pGamepad, (SDL_GameControllerButton)oSettings.set_aPadButtons[i])) {
            bits |= auBindingBits[i];
        }
    }
    if ((bits & PADBIT_A) != 0) {
        /* The tongue button of the gamepad is also the stop button */
        bits |= PADBIT_X;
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

/* 0x404BA0
   Buttons (E_PADBIT) of keyboard and gamepad. Also sets iLastKey (typed letter or arrow key).
   The original adds the bits of both, so that up on keyboard and joystick together is right; here they are combined */
uint WIN_PollKeyboardAndJoystick(void)
{
    const Uint8 *keys;
    uint bits;
    int i;

    if (bTrace != 0) {
        return 0;
    }
    SYS_PumpEvents();
    iLastKey = iQueuedKey;
    iQueuedKey = KEY_NONE;
    iNewScancode = iQueuedScancode;
    iQueuedScancode = SDL_SCANCODE_UNKNOWN;
    iNewButton = iQueuedButton;
    iQueuedButton = SDL_CONTROLLER_BUTTON_INVALID;
    if (bInputActive == 0) {
        iLastKey = KEY_NONE;
        return 0;
    }
    bits = 0;
    /* No keys while a password is typed, so letters do not move the menu */
    if (bTypingPassword == 0) {
        keys = SDL_GetKeyboardState(NULL);
        for (i = 0; i < NUM_BINDINGS; i++) {
            if (keys[oSettings.set_aKeys[i]]) {
                bits |= auBindingBits[i];
            }
        }
    }
    if (pGamepad != NULL && oSettings.set_bGamepad != 0) {
        bits |= PAD_Read();
    }
    return bits;
}
