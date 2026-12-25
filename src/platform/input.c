/* Keyboard and gamepad */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000

/* The tongue button of the gamepad also counts as "select", the X (stop) button of the 3DO pad */
static const int aBindingPadBits[NUM_BINDINGS] = {PSP_UP,    PSP_DOWN,   PSP_LEFT,   PSP_RIGHT,
                                                  PSP_CROSS, PSP_CIRCLE, PSP_SQUARE, PSP_L1};

static SDL_GameController *pGamepad;
static int iQueuedKey;
/* The last key and the last button of the gamepad since the previous tick, for the options */
static int iQueuedScancode;
static int iNewScancode;
static int iQueuedButton = SDL_CONTROLLER_BUTTON_INVALID;
static int iNewButton = SDL_CONTROLLER_BUTTON_INVALID;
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
    }
}

/* A key was pressed, or repeats: E_KEY, a letter or a digit */
void KEY_Pressed(int key, int scancode)
{
    iQueuedKey = key;
    iQueuedScancode = scancode;
    bGamepadUsed = false;
}

void PAD_ButtonPressed(int button)
{
    iQueuedButton = button;
    bGamepadUsed = true;
}

/* Gives the new key or button to an action. The action that had it gets the old one of this action */
static void PAD_Bind(int *aBindings, int binding, int key)
{
    int i;

    for (i = FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        if (aBindings[i] == key) {
            aBindings[i] = aBindings[binding];
        }
    }
    aBindings[binding] = key;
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
        PAD_Bind(oSettings.set_aPadButtons, binding, iNewButton);
        return true;
    }
    if (iNewScancode == SDL_SCANCODE_UNKNOWN || iNewScancode == SDL_SCANCODE_RETURN || iNewScancode == SDL_SCANCODE_ESCAPE ||
        (iNewScancode >= SDL_SCANCODE_F1 && iNewScancode <= SDL_SCANCODE_F12)) {
        return false;
    }
    for (i = 0; i < FIRST_PAD_BINDING; i++) {
        if (iNewScancode == oSettings.set_aKeys[i]) {
            return false;
        }
    }
    PAD_Bind(oSettings.set_aKeys, binding, iNewScancode);
    return true;
}

/* Name of the key or button for the options screen, which has little room: "LShift" */
char *PAD_GetBindingName(int binding)
{
    static char aszNames[NUM_BINDINGS][8];
    const char *name;
    char *out;
    int i;

    if (bGamepadUsed) {
        name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)oSettings.set_aPadButtons[binding]);
    }
    else {
        name = SDL_GetScancodeName((SDL_Scancode)oSettings.set_aKeys[binding]);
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
    /* The buttons of a gamepad have names with small letters */
    aszNames[binding][0] = (char)toupper((byte)aszNames[binding][0]);
    return aszNames[binding];
}

static int PAD_Read(void)
{
    int bits;
    int x;
    int y;
    int i;

    bits = 0;
    for (i = FIRST_PAD_BINDING; i < NUM_BINDINGS; i++) {
        if (SDL_GameControllerGetButton(pGamepad, (SDL_GameControllerButton)oSettings.set_aPadButtons[i])) {
            bits |= aBindingPadBits[i];
        }
    }
    if ((bits & PSP_SQUARE) != 0) {
        bits |= PSP_SELECT;
    }
    x = SDL_GameControllerGetAxis(pGamepad, SDL_CONTROLLER_AXIS_LEFTX);
    y = SDL_GameControllerGetAxis(pGamepad, SDL_CONTROLLER_AXIS_LEFTY);
    if (y < -STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_UP)) {
        bits |= PSP_UP;
    }
    if (y > STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) {
        bits |= PSP_DOWN;
    }
    if (x < -STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) {
        bits |= PSP_LEFT;
    }
    if (x > STICK_DEAD_ZONE || SDL_GameControllerGetButton(pGamepad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
        bits |= PSP_RIGHT;
    }
    return bits;
}

/* 0x404BA0
   Pad bits (PSP_*) of keyboard and gamepad. Also sets iLastKey (typed letter or arrow key).
   The original adds the bits of both, so that up on keyboard and joystick together is right; here they are combined */
int WIN_PollKeyboardAndJoystick(int nPad)
{
    const Uint8 *keys;
    int bits;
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
                bits |= aBindingPadBits[i];
            }
        }
    }
    if (pGamepad != NULL) {
        bits |= PAD_Read();
    }
    return bits;
}
