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

static uint PAD_Read(SDL_GameController *pGamepad)
{
    uint bits;
    int x;
    int y;
    int i;

    bits = 0;
    if (pGamepad == NULL) {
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
