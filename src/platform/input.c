/* Keyboard and gamepad */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000

static const uint auBindingBits[NUM_BINDINGS] = {
    [BIND_UP] = PADBIT_UP,       [BIND_DOWN] = PADBIT_DOWN, [BIND_LEFT] = PADBIT_LEFT,
    [BIND_RIGHT] = PADBIT_RIGHT, [BIND_A] = PADBIT_A,       [BIND_B] = PADBIT_B,
    [BIND_C] = PADBIT_C,         [BIND_X] = PADBIT_X,       [BIND_P] = PADBIT_START,
    [BIND_L] = PADBIT_LEFT_SHIFT, [BIND_R] = PADBIT_RIGHT_SHIFT,
};

static SDL_GameController *pGamepad;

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

/* Buttons (E_PADBIT) of keyboard and gamepad together */
uint WIN_PollKeyboardAndJoystick(void)
{
    const Uint8 *keys;
    uint bits;
    int i;

    if (bTrace != 0) {
        return 0;
    }
    SYS_PumpEvents();
    if (bInputActive == 0) {
        return 0;
    }
    bits = 0;
    keys = SDL_GetKeyboardState(NULL);
    /* Alt+Enter is not a button */
    if ((SDL_GetModState() & KMOD_ALT) == 0) {
        for (i = 0; i < NUM_BINDINGS; i++) {
            if (keys[oSettings.set_aKeys[i]]) {
                bits |= auBindingBits[i];
            }
        }
    }
    if (pGamepad != NULL) {
        bits |= PAD_Read();
    }
    return bits;
}
