#include "gex.h"

/* 0x402400
   CLUT for a primitive colour: (r,g,b) = 0x80 returns the VRAM CLUT itself, otherwise a copy tinted through
   aColorModTable (cached by CLUT id and colour) */
ushort *GPU_GetShadedClut(uchar r, uchar g, uchar b, int clut, int count)
{
    int v;
    ushort *src;
    ushort *dst;
    ushort c;

    if (((r == 0x80) && (g == 0x80)) && (b == 0x80)) {
        return pVram + clut * 0x10;
    }
    if (((iShadedClutId != clut) || ((uint)(r >> 3) != iShadedClutR)) || (((uint)(g >> 3) != iShadedClutG || ((uint)(b >> 3) != iShadedClutB)))) {
        /* Row of aColorModTable (32 entries) for the colour while the CLUT is converted */
        iShadedClutId = clut;
        iShadedClutR = (uint)(r >> 3) << 5;
        iShadedClutG = (uint)(g >> 3) << 5;
        iShadedClutB = (uint)(b >> 3) << 5;
        src = pVram + clut * 0x10;
        dst = aShadedClut;
        do {
            /* Two colours per round, each new colour is stored as 32 bit; the next one overwrites the upper
               half */
            c = *src;
            v = (uint)(byte)((byte)((c & 0x8000) >> 10) | aColorModTable[(c & 0x7c00) >> 10 | iShadedClutB]) << 5;
            v = CONCAT31(((uint)v >> 8),(byte)v | aColorModTable[(c & 0x3e0) >> 5 | iShadedClutG]) << 5;
            *(uint *)dst = CONCAT31(((uint)v >> 8),(byte)v | aColorModTable[c & 0x1f | iShadedClutR] );
            c = src[1];
            src += 2;
            v = (uint)(byte)((byte)((c & 0x8000) >> 10) | aColorModTable[(c & 0x7c00) >> 10 | iShadedClutB]) << 5;
            v = CONCAT31(((uint)v >> 8),(byte)v | aColorModTable[(c & 0x3e0) >> 5 | iShadedClutG]) << 5;
            *(uint *)(dst + 1) = CONCAT31(((uint)v >> 8),(byte)v | aColorModTable[c & 0x1f | iShadedClutR]);
            dst += 2;
        } while (dst != aShadedClut + count);
        iShadedClutR = (uint)iShadedClutR >> 5;
        iShadedClutG = (uint)iShadedClutG >> 5;
        iShadedClutB = (uint)iShadedClutB >> 5;
    }
    return aShadedClut;
}
