/* Keyboard and gamepad */
#include "gex.h"

#include <SDL.h>

#define STICK_DEAD_ZONE 12000

/* The tongue button of the gamepad also counts as "select", the X (stop) button of the 3DO pad */
static const int aBindingPadBits[NUM_BINDINGS] = {PSP_UP,    PSP_DOWN,   PSP_LEFT,   PSP_RIGHT,
                                                  PSP_CROSS, PSP_CIRCLE, PSP_SQUARE, PSP_L1};

static SDL_GameController *pGamepad;
static int iQueuedKey;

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
void KEY_Pressed(int key)
{
    iQueuedKey = key;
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
