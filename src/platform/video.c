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

/* Saves a picture as screenNN.bmp with the next free number */
void VID_SavePicture(const uint *pixels, int width, int height)
{
    static int nPictures;
    SDL_Surface *surface;
    char name[32];
    char path[1100];
    FILE *file;

    if (bTrace != 0) {
        return;
    }
    do {
        nPictures++;
        snprintf(name, sizeof(name), "screen%02d.bmp", nPictures);
        if (!SYS_GetUserPath(name, path, sizeof(path))) {
            return;
        }
        file = SYS_OpenPath(path, "rb");
        if (file != NULL) {
            fclose(file);
        }
    } while (file != NULL);
    surface = SDL_CreateRGBSurfaceWithFormatFrom((void *)pixels, width, height, 32, width * (int)sizeof(*pixels),
                                                 SDL_PIXELFORMAT_RGB888);
    if (surface != NULL) {
        SDL_SaveBMP(surface, path);
        SDL_FreeSurface(surface);
        SYS_UserFilesChanged();
    }
}
