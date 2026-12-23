#include "gex.h"

/* 0x402400
   CLUT for a primitive colour: (r,g,b) = 0x80 returns the VRAM CLUT itself, otherwise a copy tinted through
   aColorModTable (cached by CLUT id and colour) */
ushort *GPU_GetShadedClut(uchar r, uchar g, uchar b, int clut, int count)
{
    ushort *src;
    int n;

    src = pVram + clut * 16;
    if (r == 0x80 && g == 0x80 && b == 0x80) {
        return src;
    }
    if (iShadedClutId != clut || iShadedClutR != r >> 3 || iShadedClutG != g >> 3 || iShadedClutB != b >> 3) {
        iShadedClutId = clut;
        iShadedClutR = r >> 3;
        iShadedClutG = g >> 3;
        iShadedClutB = b >> 3;
        for (n = 0; n < count; n++) {
            /* aColorModTable has a row of 32 entries for each brightness. Bit 15 stays */
            aShadedClut[n] = (src[n] & 0x8000) | (aColorModTable[iShadedClutB * 32 + ((src[n] >> 10) & 0x1f)] << 10) |
                             (aColorModTable[iShadedClutG * 32 + ((src[n] >> 5) & 0x1f)] << 5) |
                             aColorModTable[iShadedClutR * 32 + (src[n] & 0x1f)];
        }
    }
    return aShadedClut;
}
