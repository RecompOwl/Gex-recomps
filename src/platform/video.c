/* The window. SDL only scales and shows the picture, the game draws it itself */
#include "gex.h"

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static SDL_Window *pWindow;
static SDL_Renderer *pRenderer;
static SDL_Texture *pTexture;
static int nTextureWidth;
static int nTextureHeight;
static Uint32 *puPicture;

/* A picture with this size from now on */
static bool VID_SetPictureSize(int width, int height)
{
    if (pTexture != NULL && width == nTextureWidth && height == nTextureHeight) {
        return true;
    }
    if (pTexture != NULL) {
        SDL_DestroyTexture(pTexture);
    }
    free(puPicture);
    nTextureWidth = width;
    nTextureHeight = height;
    puPicture = calloc((size_t)width * height, sizeof(*puPicture));
    pTexture = SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    return puPicture != NULL && pTexture != NULL;
}

void VID_Open(void)
{
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, oSettings.set_bSmooth != 0 ? "linear" : "nearest");
    pWindow = SDL_CreateWindow("Gex", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, oSettings.set_windowWidth,
                               oSettings.set_windowHeight, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (pWindow == NULL) {
        ERR_Fatal("No window: %s", SDL_GetError());
    }
    pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_PRESENTVSYNC);
    if (pRenderer == NULL) {
        pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_SOFTWARE);
    }
    if (pRenderer == NULL) {
        ERR_Fatal("Nothing can be drawn in the window: %s", SDL_GetError());
    }
    VID_SetFullscreen(oSettings.set_bFullscreen != 0);
}

void VID_Close(void)
{
    if (pWindow == NULL) {
        return;
    }
    if (pTexture != NULL) {
        SDL_DestroyTexture(pTexture);
        pTexture = NULL;
    }
    free(puPicture);
    puPicture = NULL;
    SDL_DestroyRenderer(pRenderer);
    pRenderer = NULL;
    SDL_DestroyWindow(pWindow);
    pWindow = NULL;
}

/* Fullscreen shows all 240 lines, the window leaves out 8 lines at the top and at the bottom, as in the original */
void VID_SetFullscreen(bool bFullscreen)
{
    if (pWindow == NULL) {
        return;
    }
    if (SDL_SetWindowFullscreen(pWindow, bFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) {
        return;
    }
    SDL_ShowCursor(bFullscreen ? SDL_DISABLE : SDL_ENABLE);
    oSettings.set_bFullscreen = bFullscreen;
}

/* A window with this size, in the middle of the screen */
void VID_SetWindowSize(int width, int height)
{
    if (pWindow != NULL) {
        VID_SetFullscreen(false);
        SDL_RestoreWindow(pWindow);
        SDL_SetWindowSize(pWindow, width, height);
        SDL_SetWindowPosition(pWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
}

/* The user changed the size of the window */
void VID_RememberWindow(void)
{
    if (pWindow != NULL &&
        (SDL_GetWindowFlags(pWindow) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) == 0) {
        SDL_GetWindowSize(pWindow, &oSettings.set_windowWidth, &oSettings.set_windowHeight);
    }
}

/* Shows the last picture again */
void VID_Repaint(void)
{
    if (pRenderer == NULL || pTexture == NULL) {
        return;
    }
    /* Keeps the proportions, with black bars at the sides */
    SDL_RenderSetLogicalSize(pRenderer, nTextureWidth, nTextureHeight);
    SDL_SetRenderDrawColor(pRenderer, 0, 0, 0, 255);
    SDL_RenderClear(pRenderer);
    SDL_RenderCopy(pRenderer, pTexture, NULL, NULL);
    SDL_RenderPresent(pRenderer);
}

/* Shows a picture with the colours of the game (RGB555, red in the lowest bits) */
void VID_Show(const ushort *pixels, int width, int height, int lineLength)
{
    ushort colour;
    int x;
    int y;

    if (pRenderer == NULL || !VID_SetPictureSize(width, height)) {
        return;
    }
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            colour = pixels[y * lineLength + x];
            /* 5 bits to 8: the highest bits again at the end, so that white stays white */
            puPicture[y * width + x] = 0xff000000u | (Uint32)(RGB555_R(colour) * 0x21 >> 2) << 16 |
                                       (Uint32)(RGB555_G(colour) * 0x21 >> 2) << 8 |
                                       (Uint32)(RGB555_B(colour) * 0x21 >> 2);
        }
    }
    SDL_UpdateTexture(pTexture, NULL, puPicture, width * (int)sizeof(*puPicture));
    VID_Repaint();
}

/* Shows a picture with the colours 0xRRGGBB */
void VID_ShowTrueColour(const uint *pixels, int width, int height)
{
    int i;

    if (pRenderer == NULL || !VID_SetPictureSize(width, height)) {
        return;
    }
    for (i = 0; i < width * height; i++) {
        puPicture[i] = 0xff000000u | pixels[i];
    }
    SDL_UpdateTexture(pTexture, NULL, puPicture, width * (int)sizeof(*puPicture));
    VID_Repaint();
}

/* Box with OK and Cancel; true = OK. Also when it cannot be shown */
bool VID_AskUser(const char *question)
{
#ifdef __EMSCRIPTEN__
    /* SDL has no message box with two buttons there */
    return EM_ASM_INT({ return window.confirm(UTF8ToString($0)); }, question) != 0;
#else
    static const SDL_MessageBoxButtonData aButtons[2] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"},
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "OK"},
    };
    SDL_MessageBoxData box;
    int button;

    memset(&box, 0, sizeof(box));
    box.flags = SDL_MESSAGEBOX_INFORMATION;
    box.window = pWindow;
    box.title = "Gex";
    box.message = question;
    box.numbuttons = COUNT_OF(aButtons);
    box.buttons = aButtons;
    button = 1;
    SDL_ShowCursor(SDL_ENABLE);
    if (SDL_ShowMessageBox(&box, &button) != 0) {
        button = 1;
    }
    SDL_ShowCursor(oSettings.set_bFullscreen != 0 ? SDL_DISABLE : SDL_ENABLE);
    return button == 1;
#endif
}

void VID_ShowError(const char *text)
{
    fprintf(stderr, "%s\n", text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gex", text, pWindow);
}
