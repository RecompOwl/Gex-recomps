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
/* The icon of the original, from GEX.exe */
static const uint *puOriginalIcon;
static int nOriginalIconSize;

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

/* This icon instead of the one of the program. The pixels stay in memory */
void VID_SetIcon(const uint *pixels, int size)
{
    puOriginalIcon = pixels;
    nOriginalIconSize = size;
}

/* Colours as 0xAARRGGBB */
const uint *VID_GetIcon(int *pSize)
{
    if (puOriginalIcon != NULL) {
        *pSize = nOriginalIconSize;
        return puOriginalIcon;
    }
    *pSize = PROGRAM_ICON_SIZE;
    return auProgramIcon;
}

static void VID_ShowIcon(void)
{
    SDL_Surface *surface;
    const uint *pixels;
    int size;

    pixels = VID_GetIcon(&size);
#ifdef _WIN32
    /* SDL takes the icon of the program file by itself, in all its sizes */
    if (pixels == auProgramIcon) {
        return;
    }
#endif
    surface = SDL_CreateRGBSurfaceWithFormatFrom((void *)pixels, size, size, 32, size * (int)sizeof(*pixels),
                                                 SDL_PIXELFORMAT_ARGB8888);
    if (surface != NULL) {
        SDL_SetWindowIcon(pWindow, surface);
        SDL_FreeSurface(surface);
    }
}

/* A window that was made for the picture with 224 lines gets the height for 240 lines, and the other way round */
static void VID_FitWindowSize(void)
{
    int width;
    int otherHeight;

    width = oSettings.set_windowWidth;
    otherHeight = oSettings.set_bAllLines != 0 ? PICTURE_HEIGHT : SCREEN_HEIGHT;
    if (oSettings.set_windowHeight == width * otherHeight / SCREEN_WIDTH) {
        oSettings.set_windowHeight = width * WINDOW_HEIGHT / SCREEN_WIDTH;
    }
}

/* Call it when the number of lines has changed */
void VID_FitWindow(void)
{
    int height;

    height = oSettings.set_windowHeight;
    VID_FitWindowSize();
    if (pWindow != NULL && height != oSettings.set_windowHeight &&
        (SDL_GetWindowFlags(pWindow) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) == 0) {
        SDL_SetWindowSize(pWindow, oSettings.set_windowWidth, oSettings.set_windowHeight);
    }
}

void VID_Open(void)
{
    int width;
    int height;
    int newWidth;
    int newHeight;

    VID_FitWindowSize();
    width = oSettings.set_windowWidth;
    height = oSettings.set_windowHeight;
    /* The options window is in front of the full screen */
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    pWindow = SDL_CreateWindow("Gex", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, oSettings.set_windowWidth,
                               oSettings.set_windowHeight, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (pWindow == NULL) {
        ERR_Fatal("No window: %s", SDL_GetError());
    }
    VID_ShowIcon();
    UI_AttachMenu(pWindow);
#ifdef _WIN32
    /* The game keeps its own time. If the graphics driver waits for the screen too, both waits disturb each other and
       many pictures come too early or too late. Direct3D 11 shows whole pictures without waiting */
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");
    pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_ACCELERATED);
#else
    pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_PRESENTVSYNC);
#endif
    if (pRenderer == NULL) {
        pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_SOFTWARE);
    }
    if (pRenderer == NULL) {
        ERR_Fatal("Nothing can be drawn in the window: %s", SDL_GetError());
    }
    if (oSettings.set_bFullscreen != 0) {
        VID_SetFullscreen(true);
    }
    else {
        /* The menu bar takes some room from the picture */
        UI_ShowMenu(true);
        SDL_GetWindowSize(pWindow, &newWidth, &newHeight);
        if (newWidth != width || newHeight != height) {
            SDL_SetWindowSize(pWindow, width, height);
        }
    }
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
    if (!bFullscreen) {
        /* First the menu bar, so that SDL counts it in the size of the window */
        UI_ShowMenu(true);
    }
    if (SDL_SetWindowFullscreen(pWindow, bFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0) {
        return;
    }
    if (bFullscreen) {
        UI_ShowMenu(false);
    }
    else if ((SDL_GetWindowFlags(pWindow) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) == 0) {
        /* The number of lines can have changed in full screen */
        SDL_SetWindowSize(pWindow, oSettings.set_windowWidth, oSettings.set_windowHeight);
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

/* Integer scaling needs a window that is at least as large as the picture */
static bool VID_FitsWhole(void)
{
    int width;
    int height;

    return SDL_GetRendererOutputSize(pRenderer, &width, &height) == 0 && width >= nTextureWidth &&
           height >= nTextureHeight;
}

/* Shows the last picture again */
void VID_Repaint(void)
{
    if (pRenderer == NULL || pTexture == NULL) {
        return;
    }
    /* Keeps the proportions, with black bars at the sides */
    SDL_RenderSetIntegerScale(pRenderer, oSettings.set_bIntegerScale != 0 && VID_FitsWhole() ? SDL_TRUE : SDL_FALSE);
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

void VID_ShowOptions(int page)
{
    SDL_ShowCursor(SDL_ENABLE);
    UI_ShowOptions(pWindow, page);
    SDL_ShowCursor(oSettings.set_bFullscreen != 0 ? SDL_DISABLE : SDL_ENABLE);
    SDL_RaiseWindow(pWindow);
}

void VID_ShowAbout(void)
{
    SDL_ShowCursor(SDL_ENABLE);
    UI_ShowAbout(pWindow);
    SDL_ShowCursor(oSettings.set_bFullscreen != 0 ? SDL_DISABLE : SDL_ENABLE);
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
