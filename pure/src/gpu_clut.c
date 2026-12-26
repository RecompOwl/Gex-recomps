#include "gex.h"

/* 0x402400
   CLUT for a primitive colour: the normal one returns the VRAM CLUT itself, otherwise a copy tinted through
   aColorModTable (cached by CLUT id and colour) */
ushort *GPU_GetShadedClut(uchar r, uchar g, uchar b, int clut, int count)
{
    ushort *src;
    int n;

    src = CLUT_COLOURS(clut);
    if (r == PRIM_COLOUR_NORMAL && g == PRIM_COLOUR_NORMAL && b == PRIM_COLOUR_NORMAL) {
        return src;
    }
    r >>= 3;
    g >>= 3;
    b >>= 3;
    if (iShadedClutId != clut || iShadedClutR != r || iShadedClutG != g || iShadedClutB != b) {
        iShadedClutId = clut;
        iShadedClutR = r;
        iShadedClutG = g;
        iShadedClutB = b;
        for (n = 0; n < count; n++) {
            aShadedClut[n] = (src[n] & RGB555_TRANSPARENT) | GPU_TintColour(src[n], r * 32, g * 32, b * 32);
        }
    }
    return aShadedClut;
}
