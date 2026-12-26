/* The two screens of the game: one is shown while the next picture is drawn into the other one */
#include "gex.h"

/* The video memory of the 3DO stores two lines at a time: a word has a pixel of the upper line in its high half and the
   pixel below it in the low half */
#define PAGE_WORDS (VRAM_PAGE_SIZE / 4)
#define UPPER_PIXEL(word) ((ushort)((word) >> 16))
#define LOWER_PIXEL(word) ((ushort)((word) & 0xffff))

static ushort aauScreens[2][SCREEN_HEIGHT * SCREEN_WIDTH];
/* Each screen has its own table for the 32 levels of red, green and blue on the way to the TV: 0xRRGGBB, a fade changes it */
static uint aauScreenColours[2][NUM_PAL_ENTRIES];
/* One page of the video memory: the background that GFX_DrawBackground copies all over the screen */
static uint auBackgroundPage[PAGE_WORDS];

/* 0x6D3D4
   Prepares both screens */
void GFX_OpenGraphics(void)
{
    int i;

    memset(aauScreens, 0, sizeof(aauScreens));
    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        aauScreenColours[0][i] = aauScreenColours[1][i] = (uint)(i << 3 | i >> 2) * 0x010101;
    }
    PAL_SetIdentity();
    pNextCel = aCels;
}

/* The next picture is drawn here */
ushort *GFX_GetBackScreen(void)
{
    return aauScreens[iBackScreen];
}

/* Sets the colour table of the screen that is shown, or of both */
void GFX_SetScreenColours(const uint *colours, bool bBoth)
{
    memcpy(aauScreenColours[iFrontScreen], colours, sizeof(aauScreenColours[0]));
    if (bBoth) {
        memcpy(aauScreenColours[iFrontScreen ^ 1], colours, sizeof(aauScreenColours[0]));
    }
}

/* The picture that is on TV now: 0xRRGGBB for each pixel */
const uint *GFX_GetPicture(void)
{
    static uint auPicture[SCREEN_HEIGHT * SCREEN_WIDTH];
    const ushort *pixels;
    const uint *colours;
    int i;

    pixels = aauScreens[iFrontScreen];
    colours = aauScreenColours[iFrontScreen];
    for (i = 0; i < COUNT_OF(auPicture); i++) {
        auPicture[i] = (colours[RGB555_RED(pixels[i])] & 0xff0000) | (colours[RGB555_GREEN(pixels[i])] & 0x00ff00) |
                       (colours[RGB555_BLUE(pixels[i])] & 0x0000ff);
    }
    return auPicture;
}

/* Brings the front screen into the window */
void GFX_UpdateWindow(void)
{
    if (bTrace == 0) {
        VID_ShowTrueColour(GFX_GetPicture(), SCREEN_WIDTH, SCREEN_HEIGHT);
    }
}

/* 0x6DFC4 */
void GFX_ShowScreen(int screen)
{
    iFrontScreen = screen;
    GFX_UpdateWindow();
}

/* 0x6E018
   Shows the finished picture. The next one is drawn into the other screen */
void GFX_PresentFrame(void)
{
    GFX_ShowScreen(iBackScreen);
    iBackScreen ^= 1;
}

/* Sets a pixel of the back screen, outside of it nothing happens */
void GFX_PutPixel(int x, int y, ushort rgb555)
{
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        aauScreens[iBackScreen][y * SCREEN_WIDTH + x] = rgb555;
    }
}

/* 0x6D5E0
   Draws all cels of the list into the back screen and starts a new list
   [OFFICIAL_RETAIL] retail tracer name */
void CEL_DrawCels(void)
{
    GexCel *cel;

    for (cel = aCels; cel < pNextCel; cel++) {
        CEL_DrawToScreen(cel, aauScreens[iBackScreen]);
    }
    pNextCel = aCels;
}

/* 0x12BAC
   Makes a new noise picture (TV static) for the background */
void GFX_InitStaticNoise(void)
{
    int i;

    for (i = 0; i < PAGE_WORDS; i++) {
        auBackgroundPage[i] = apStaticNoiseColours[iStaticPalette][uStaticNoiseSeed & 7];
        uStaticNoiseSeed = uStaticNoiseSeed * 125 % 0x2aaaab;
    }
}

/* 0x6DEAC
   Fills the back screen: with a colour, or again with the TV static when the colour is still the same */
void GFX_DrawBackground(uint rgb555)
{
    ushort *upper;
    uint word;
    int x;
    int y;
    int i;

    if (rgb555 != uLastClearColour) {
        uLastClearColour = rgb555;
        for (i = 0; i < PAGE_WORDS; i++) {
            auBackgroundPage[i] = rgb555 | rgb555 << 16;
        }
    }
    i = 0;
    for (y = 0; y < SCREEN_HEIGHT; y += 2) {
        upper = &aauScreens[iBackScreen][y * SCREEN_WIDTH];
        for (x = 0; x < SCREEN_WIDTH; x++) {
            word = auBackgroundPage[i % PAGE_WORDS];
            upper[x] = UPPER_PIXEL(word);
            upper[x + SCREEN_WIDTH] = LOWER_PIXEL(word);
            i++;
        }
    }
}

/* 0x6DDFC
   The next picture starts with the one that is shown */
void GFX_StartScreenCopy(void)
{
    memcpy(aauScreens[iBackScreen], aauScreens[iFrontScreen], sizeof(aauScreens[0]));
}

/* 0x6DC64
   Loads a picture for the whole screen. Free it with RIMP_Free */
byte *GFX_LoadBackImage(CDIO_Directory *dir, int fileNo)
{
    byte *image;
    uint size;

    image = CDIO_LoadPart(dir, fileNo, &size);
    if (image == NULL || size < sizeof(aauScreens[0])) {
        ERR_Fatal("Picture %d of the bigfile is damaged", fileNo);
    }
    return image;
}

/* 0x6DD9C
   Copies such a picture to the back screen */
void GFX_CopyImageToScreen(const byte *image)
{
    ushort *upper;
    int x;
    int y;

    for (y = 0; y < SCREEN_HEIGHT; y += 2) {
        upper = &aauScreens[iBackScreen][y * SCREEN_WIDTH];
        for (x = 0; x < SCREEN_WIDTH; x++) {
            upper[x] = UTL_ReadU16(image);
            upper[x + SCREEN_WIDTH] = UTL_ReadU16(image + 2);
            image += 4;
        }
    }
}

/* One step of a fade between black and the normal colours */
static void GFX_SetBrightness(int level, int maxLevel)
{
    uint auColours[NUM_PAL_ENTRIES];
    int i;

    for (i = 0; i < NUM_PAL_ENTRIES; i++) {
        auColours[i] = (uint)((i << 3 | i >> 2) * level / maxLevel) * 0x010101;
    }
    GFX_SetScreenColours(auColours, true);
    GFX_UpdateWindow();
    WIN_WaitVblanks(1);
}

/* 0x6E098 */
void GFX_FadeToBlack(int nVblanks)
{
    int i;

    for (i = nVblanks - 1; i >= 0; i--) {
        GFX_SetBrightness(i, nVblanks);
    }
}

/* 0x6E0C4 */
void GFX_FadeFromBlack(int nVblanks)
{
    int i;

    for (i = 1; i <= nVblanks; i++) {
        GFX_SetBrightness(i, nVblanks);
    }
}
