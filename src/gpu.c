#include "gex.h"

/* 0x444C90
   PS1 SDK function, done in software on PC: clears the 1024x512 VRAM, resets the shaded-CLUT cache and builds
   aColorModTable */
int ResetGraph(void)
{
    int n;
    uint i;
    ushort *vram;
    ushort *clut;

    vram = pVram;
    for (n = 0x40000; n != 0; n--) {
        vram[0] = 0;
        vram[1] = 0;
        vram += 2;
    }
    iShadedClutB = -1;
    iShadedClutG = -1;
    iShadedClutR = -1;
    iShadedClutId = -1;
    clut = aShadedClut;
    for (n = 0x100; n != 0; n--) {
        clut[0] = 0;
        clut[1] = 0;
        clut += 2;
    }
    i = 0;
    do {
        n = (i & 0x1f) * ((int)i >> 5);
        n = (int)(n + (n >> 0x1f & 0xfU)) >> 4;
        if (0x1f < n) {
            n = 0x1f;
        }
        if (n < 0) {
            n = 0;
        }
        aColorModTable[i] = (uchar)n;
        i++;
    } while (i != 0x400);
    return 1;
}

/* 0x444D10
   PS1 SDK function, done in software on PC: fills a VRAM rectangle with an RGB colour (BGR555) */
int ClearImage(RectT *rect, uchar r, uchar g, uchar b)
{
    int lines;
    ushort color;
    uint pairs;
    uint w;
    ushort *row;
    ushort *p;
    uint odd;
    short width;

    color = ((b & 0xf8) << 5 | g & 0xf8) << 2 | (ushort)(r >> 3);
    width = rect->width;
    row = pVram + rect->y * 0x400 + (int)rect->x;
    lines = (int)rect->height;
    if (rect->height != 0) {
        do {
            w = (uint)rect->width;
            if (w != 0) {
                p = row;
                for (pairs = w >> 1; pairs != 0; pairs--) {
                    *(uint *)p = CONCAT22(color,color);
                    p += 2;
                }
                for (odd = (uint)((w & 1) != 0); odd != 0; odd--) {
                    *p = color;
                    p++;
                }
                row += w;
            }
            row += (0x400 - width);
            lines--;
        } while (lines != 0);
    }
    return 1;
}

/* 0x444DC0
   PS1 SDK function, done in software on PC: draws one primitive by its code: POLY_FT4 0x2c, TILE 0x60, SPRT
   0x64, TILE_1/8/16 0x68/0x70/0x78, DR_MODE 0xe1 (code | 2 = semi-transparent 50/50) */
void DrawPrim(P_TAG *prim)
{
    uint bSemi;
    uint mode;
    uint mode2;
    int pfnBreak;
    ushort tpage;
    short w;
    short h;
    byte code;

    code = prim->code;
    bSemi = code & 2;
    switch(code) {
    case 0x2c:
    case 0x2e:
        BYTE_AT(tpage, 0) = prim[2].b0;
        BYTE_AT(tpage, 1) = prim[2].code;
        /* POLY_FT4: texture page from its tpage word */
        pTexPage = pVram + (tpage & 0xf) * 0x40;
        if ((tpage & 0x10) != 0) {
            pTexPage += 0x40000;
        }
        iTexDepth = (byte)(tpage >> 7) & 3;
        switch(iTexDepth) {
        case '\0':
            GPU_DrawPolyFT4_4bpp((POLY_FT4 *)prim,bSemi);
            return;
        case '\x01':
            GPU_DrawPolyFT4_8bpp((POLY_FT4 *)prim,bSemi);
            return;
        case '\x02':
            GPU_DrawPolyFT4_16bpp((POLY_FT4 *)prim,bSemi);
            return;
        case '\x03':
            /* Breakpoint (int 3): stops in the debugger, else the program ends */
            __debugbreak();
            return;
        }
        break;
    case 0x60:
    case 0x62:
        BYTE_AT(w, 0) = prim[1].r0;
        BYTE_AT(w, 1) = prim[1].g0;
        /* TILE: x,y = prim[1].tag, then width and height */
        BYTE_AT(h, 0) = prim[1].b0;
        BYTE_AT(h, 1) = prim[1].code;
        GPU_DrawTile((int)(short)prim[1].tag,(int)*(short *)((int)&prim[1].tag + 2),(int)w,(int)h, ((prim->b0 & 0xf8) << 5 | prim->g0 & 0xf8) << 2 | (ushort)(prim->r0 >> 3),bSemi);
        return;
    case 100:
    case 0x66:
        if ((code & 2) == 0) {
            (*apfnDrawSprt[iTexDepth])((SPRT *)prim);
            return;
        }
        (*apfnDrawSprtSemi[iTexDepth])((SPRT *)prim);
        return;
    case 0x68:
    case 0x6a:
        /* TILE_1: x,y = prim[1].tag, colour 24 to 15 bit */
        GPU_DrawTile((int)(short)prim[1].tag,(int)*(short *)((int)&prim[1].tag + 2),1,1, ((prim->b0 & 0xf8) << 5 | prim->g0 & 0xf8) << 2 | (ushort)(prim->r0 >> 3),bSemi);
        return;
    case 0x70:
    case 0x72:
        GPU_DrawTile((int)(short)prim[1].tag,(int)*(short *)((int)&prim[1].tag + 2),8,8, ((prim->b0 & 0xf8) << 5 | prim->g0 & 0xf8) << 2 | (ushort)(prim->r0 >> 3),bSemi);
        return;
    case 0x78:
    case 0x7a:
        GPU_DrawTile((int)(short)prim[1].tag,(int)*(short *)((int)&prim[1].tag + 2),0x10,0x10, ((prim->b0 & 0xf8) << 5 | prim->g0 & 0xf8) << 2 | (ushort)(prim->r0 >> 3),bSemi);
        return;
    case 0xe1:
        /* DR_MODE: select texture page and depth */
        BYTE_AT(mode, 0) = prim->r0;
        BYTE_AT(mode, 1) = prim->g0;
        BYTE_AT(mode, 2) = prim->b0;
        BYTE_AT(mode, 3) = prim->code;
        pTexPage = pVram + (mode & 0xf) * 0x40;
        if ((mode & 0x10) != 0) {
            pTexPage += 0x40000;
        }
        iTexDepth = (uchar)((mode & 0x1ff) >> 7);
        BYTE_AT(mode2, 0) = prim->r0;
        BYTE_AT(mode2, 1) = prim->g0;
        BYTE_AT(mode2, 2) = prim->b0;
        BYTE_AT(mode2, 3) = prim->code;
        BYTE_AT(uUnusedBlendMode, 0) = ((mode2 & 0x30) == 0) - 1U & 0x30;
    }
}

/* 0x445140
   PS1 SDK function, done in software on PC: DrawOTag: walks a primitive list (tag low 24 bits = next, 0xffffff
   ends) and calls DrawPrim */
void GFX_DrawCelList(P_TAG *list)
{
    for (; ((uint)list & 0xffffff) != 0xffffff; list = (P_TAG *)list->tag) {
        DrawPrim(list);
    }
}

/* 0x445170
   PS1 SDK function: empty on PC, drawing is always finished */
int DrawSync(int mode)
{
    return 0;
}

/* 0x445180
   PS1 SDK function, done in software on PC: CLUT id of a palette at VRAM (x, y) */
ushort GetClut(int x, int y)
{
    return (ushort)((uint)x >> 4) & 0x3f | (short)y << 6;
}

/* 0x4451A0
   PS1 SDK function, done in software on PC: texture page id: depth tp (0 4bpp, 1 8bpp, 2 16bpp), blend abr,
   VRAM x/y */
ushort GetTPage(int tp, int abr, int x, int y)
{
    return (((ushort)tp & 3) << 2 | (ushort)abr & 3) << 5 | (ushort)((uint)y >> 4) & 0x10 | (ushort)((uint)x >> 6) & 0xf;
}

/* 0x4451E0
   PS1 SDK function, done in software on PC: LoadImage: copies 16-bit pixels into a VRAM rectangle (stride
   1024) */
void GFX_CopyBlockToVram(RectT *rect, ushort *srcPixels)
{
    int x;
    int rows;
    ushort *vramPtr;
    short width;
    ushort pixel;

    width = rect->width;
    vramPtr = pVram + rect->y * 0x400 + (int)rect->x;
    for (rows = (int)rect->height; rows != 0; rows--) {
        for (x = (int)rect->width; x != 0; x--) {
            pixel = *srcPixels;
            srcPixels++;
            *vramPtr = pixel;
            vramPtr++;
        }
        vramPtr += (0x400 - width);
    }
}

/* 0x445240
   PS1 SDK function, done in software on PC: resets the shaded-CLUT cache and presents the frame
   (GFX_BlitToWindow) */
DISPENV *PutDispEnv(DISPENV *env)
{
    uUnusedGpuValue = 0;
    iShadedClutB = -1;
    iShadedClutG = -1;
    iShadedClutR = -1;
    iShadedClutId = -1;
    GFX_BlitToWindow();
    return env;
}

/* 0x445270
   PS1 SDK function, done in software on PC: stub on PC (drawing always goes to VRAM (0,0), clipped by
   clipRect) */
DRAWENV *PutDrawEnv(DRAWENV *env)
{
    return env;
}

/* 0x445280
   PS1 SDK function, done in software on PC: display area (x, y, w, h), screen 256x240 */
void SetDefDispEnv(DISPENV *env, short x, short y, short w, short h)
{
    (env->disp).x = 0;
    (env->disp).y = 0;
    (env->disp).width = 0;
    (env->disp).height = 0;
    (env->screen).x = 0;
    (env->screen).y = 0;
    (env->screen).width = 0;
    (env->screen).height = 0;
    env->isinter = '\0';
    env->isrgb24 = '\0';
    env->pad0 = '\0';
    env->pad1 = '\0';
    (env->disp).x = x & 0x3ff;
    (env->disp).width = w;
    (env->screen).width = 0x100;
    (env->screen).height = 0xf0;
    (env->disp).y = y & 0x1ff;
    (env->disp).height = h;
}

/* 0x4452D0
   PS1 SDK function, done in software on PC: clip rect, offset, tpage, dtd = dfe = 1 */
DRAWENV *SetDefDrawEnv(DRAWENV *env, short x, short y, short w, short h)
{
    ushort tpage;
    int n;
    DRAWENV *p;

    p = env;
    for (n = 0x17; n != 0; n--) {
        (p->clip).x = 0;
        (p->clip).y = 0;
        p = (DRAWENV *)&(p->clip).width;
    }
    (env->clip).x = x & 0x3ffU;
    (env->clip).y = y & 0x1ffU;
    (env->clip).width = w;
    (env->clip).height = h;
    env->ofs[0] = x & 0x3ffU;
    env->ofs[1] = y & 0x1ffU;
    tpage = GetTPage(0,0,0x280,0);
    env->tpage = tpage;
    env->dtd = '\x01';
    env->dfe = '\x01';
    return env;
}

/* 0x445340
   Sets bGfxOpen */
void GFX_SetGfxOpen(bool open)
{
    BYTE_AT(bGfxOpen, 0) = open;
}

/* 0x445350
   PS1 SDK function, done in software on PC: builds a DR_MODE (0xe1) primitive */
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage)
{
    p->code[0] = (dtd + -0xf8000 + dfe * 2) * 0x200 + (tpage & 0x1ffU);
}

/* 0x445380
   PS1 SDK function, done in software on PC: stub, returns 1 */
int SetGraphDebug(void)
{
    return 1;
}

/* 0x445390
   Software SPRT rasterizer, 4-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   GPU_GetShadedClut. Called via apfnDrawSprt */
void GPU_DrawSprt_4bpp(SPRT *prim)
{
    ushort *clut;
    int visibleW;
    uint pix0;
    uint nibble2;
    uint pix2;
    uint texels;
    int visibleH;
    uint quads;
    uint entry;
    byte *src;
    uint *line;
    uint *dst;
    uint entryD;
    uint entryC;
    uint entryB;
    uint entryA;
    int minusWidth;
    byte *src1;
    byte texelPair;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    /* Palette with the brightness of the primitive already applied */
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x10);
    pDrawClut = clut;
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            iDrawSrcSkip = 0x800 - ((uint)nDrawW >> 1);
            minusWidth = nDrawW * -2;
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = minusWidth + 0x800;
            line = (uint *)(pVram + iDrawX + iDrawY * 0x400);
            src = (byte *)((int)pTexPage + ((uint)iDrawU >> 1) + iDrawV * 0x800);
            /* Even start and width: whole bytes, 4 pixels per loop */
            if (((nDrawW | iDrawU) & 1U) == 0) {
                do {
                    quads = (uint)nDrawW >> 2;
                    dst = line;
                    if (((uint)nDrawW >> 1 & 1) == 0) {
LAB_00445592:
                        texels = (uint)*src;
                        src1 = src + 2;
                        line = dst;
                        do {
                            while (true) {
                                src = src1;
                                dst = line + 2;
                                texelPair = src[-1];
                                entry = *(uint *)(clut + ((texels >> 4) - 1));
                                pix0 = *(uint *)(clut + ((texels & 0xf) - 1)) >> 0x10;
                                if (pix0 == 0) {
                                    nibble2 = texelPair & 0xf;
                                    if (entry >> 0x10 != 0) {
                                        *(ushort *)((int)line + 2) = (ushort)(entry >> 0x10);
                                    }
                                }
                                else if ((entry & 0xffff0000) == 0) {
                                    *(ushort *)line = (ushort)(*(uint *)(clut + ((texels & 0xf) - 1)) >> 0x10);
                                    nibble2 = texelPair & 0xf;
                                }
                                else {
                                    *line = entry & 0xffff0000 | pix0;
                                    nibble2 = texelPair & 0xf;
                                }
                                texels = (uint)*src;
                                pix2 = *(uint *)(clut + (nibble2 - 1)) >> 0x10;
                                entry = *(uint *)(clut + ((texelPair >> 4) - 1));
                                src1 = src + 2;
                                if (pix2 == 0) break;
                                if ((entry & 0xffff0000) == 0) {
                                    *(ushort *)(line + 1) = (ushort)(*(uint *)(clut + (nibble2 - 1)) >> 0x10);
                                }
                                else {
                                    line[1] = entry & 0xffff0000 | pix2;
                                }
                                quads--;
                                line = dst;
                                if (quads == 0) goto LAB_004455f4;
                            }
                            if (entry >> 0x10 != 0) {
                                *(ushort *)((int)line + 6) = (ushort)(entry >> 0x10);
                            }
                            quads--;
                            line = dst;
                        } while (quads != 0);
                    }
                    else {
                        texelPair = *src;
                        src++;
                        dst = line + 1;
                        entryA = *(uint *)(clut + ((texelPair >> 4) - 1));
                        if (*(uint *)(clut + ((texelPair & 0xf) - 1)) >> 0x10 != 0) {
                            *(ushort *)line = (ushort)(*(uint *)(clut + ((texelPair & 0xf) - 1)) >> 0x10);
                        }
                        if (entryA >> 0x10 != 0) {
                            *(ushort *)((int)line + 2) = (ushort)(entryA >> 0x10);
                        }
                        if (quads != 0) goto LAB_00445592;
                    }
LAB_004455f4:
                    nDrawH--;
                    line = (uint *)((int)dst + iDrawDstSkip);
                    src += iDrawSrcSkip;
                } while (nDrawH != 0);
                nDrawH = 0;
            }
            else {
                /* Even start, odd width: half a byte is left at the end */
                if ((iDrawU & 1U) == 0) {
                    iDrawDstSkip = minusWidth + 0x802;
                    entry = nDrawW;
                    do {
                        while (dst = line, 1 < entry) {
                            entry -= 2;
                            texelPair = *src;
                            src++;
                            entryB = *(uint *)(clut + ((texelPair >> 4) - 1));
                            if (*(uint *)(clut + ((texelPair & 0xf) - 1)) >> 0x10 != 0) {
                                *(ushort *)dst = (ushort)(*(uint *)(clut + ((texelPair & 0xf) - 1)) >> 0x10);
                            }
                            line = dst + 1;
                            if (entryB >> 0x10 != 0) {
                                *(ushort *)((int)dst + 2) = (ushort)(entryB >> 0x10);
                            }
                        }
                        if (*(uint *)(clut + ((*src & 0xf) - 1)) >> 0x10 != 0) {
                            *(ushort *)dst = (ushort)(*(uint *)(clut + ((*src & 0xf) - 1)) >> 0x10);
                        }
                        src += iDrawSrcSkip;
                        nDrawH--;
                        line = (uint *)((int)dst + iDrawDstSkip);
                        entry = nDrawW;
                    } while (nDrawH != 0);
                }
                else {
                    /* Odd start: each pair of pixels comes from two neighbouring bytes */
                    entry = nDrawW;
                    if ((nDrawW & 1U) == 0) {
                        do {
                            while (dst = line, 1 < entry) {
                                entry -= 2;
                                src1 = src + 1;
                                texelPair = *src;
                                src++;
                                entryC = *(uint *)(clut + ((texelPair >> 4) - 1));
                                if (*(uint *)(clut + ((*src1 & 0xf) - 1)) >> 0x10 != 0) {
                                    *(ushort *)((int)dst + 2) = (ushort)(*(uint *)(clut + ((*src1 & 0xf) - 1)) >> 0x10);
                                }
                                line = dst + 1;
                                if (entryC >> 0x10 != 0) {
                                    *(ushort *)dst = (ushort)(entryC >> 0x10);
                                }
                            }
                            src += iDrawSrcSkip;
                            nDrawH--;
                            line = (uint *)((int)dst + iDrawDstSkip);
                            entry = nDrawW;
                        } while (nDrawH != 0);
                    }
                    else {
                        iDrawDstSkip = minusWidth + 0x802;
                        do {
                            while (dst = line, 1 < entry) {
                                entry -= 2;
                                src1 = src + 1;
                                texelPair = *src;
                                src++;
                                entryD = *(uint *)(clut + ((texelPair >> 4) - 1));
                                if (*(uint *)(clut + ((*src1 & 0xf) - 1)) >> 0x10 != 0) {
                                    *(ushort *)((int)dst + 2) = (ushort)(*(uint *)(clut + ((*src1 & 0xf) - 1)) >> 0x10);
                                }
                                line = dst + 1;
                                if (entryD >> 0x10 != 0) {
                                    *(ushort *)dst = (ushort)(entryD >> 0x10);
                                }
                            }
                            if (*(uint *)(clut + ((*src >> 4) - 1)) >> 0x10 != 0) {
                                *(ushort *)dst = (ushort)(*(uint *)(clut + ((*src >> 4) - 1)) >> 0x10);
                            }
                            src += iDrawSrcSkip;
                            nDrawH--;
                            line = (uint *)((int)dst + iDrawDstSkip);
                            entry = nDrawW;
                        } while (nDrawH != 0);
                    }
                }
            }
        }
    }
}

/* 0x4457B0
   Software SPRT rasterizer, 8-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   GPU_GetShadedClut. Called via apfnDrawSprt */
void GPU_DrawSprt_8bpp(SPRT *prim)
{
    ushort *clut;
    uint visibleW;
    int visibleH;
    byte *src;
    byte *srcEnd;
    uint n;
    byte *src1;
    ushort *line;
    ushort *dstEnd;
    byte texel;
    uint left;
    uint pixel2;
    ushort *dst;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    /* Palette with the brightness of the primitive already applied */
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x100);
    pDrawClut = clut;
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < (int)visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            iDrawSrcSkip = 0x800 - nDrawW;
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = nDrawW * -2 + 0x800;
            src = (byte *)((int)pTexPage + iDrawU + iDrawV * 0x800);
            line = pVram + iDrawX + iDrawY * 0x400;
            n = nDrawW;
            do {
                while (dst = line, left = n - 2, 1 < n) {
                    /* Reads one entry early to get the colour into the upper half; colour 0 = transparent */
                    texel = *src;
                    src1 = src + 1;
                    src += 2;
                    pixel2 = *(uint *)(clut + (*src1 - 1));
                    if (*(uint *)(clut + (texel - 1)) >> 0x10 != 0) {
                        *dst = (ushort)(*(uint *)(clut + (texel - 1)) >> 0x10);
                    }
                    line = dst + 2;
                    n = left;
                    if (pixel2 >> 0x10 != 0) {
                        dst[1] = (ushort)(pixel2 >> 0x10);
                    }
                }
                srcEnd = src;
                dstEnd = dst;
                if (left != 0xfffffffe) {
                    srcEnd = src + 1;
                    dstEnd = dst + 1;
                    if (*(uint *)(clut + (*src - 1)) >> 0x10 != 0) {
                        *dst = (ushort)(*(uint *)(clut + (*src - 1)) >> 0x10);
                    }
                }
                src = srcEnd + iDrawSrcSkip;
                nDrawH--;
                line = (ushort *)((int)dstEnd + iDrawDstSkip);
                n = nDrawW;
            } while (nDrawH != 0);
        }
    }
}

/* 0x4459E0
   Software SPRT rasterizer, 16-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   aColorModTable (no palette). Called via apfnDrawSprt */
void GPU_DrawSprt_16bpp(SPRT *prim)
{
    uint visibleW;
    int tinted;
    int visibleH;
    uint n;
    int n2;
    uint *src;
    ushort *dst;
    ushort *line;
    uint *pTexel;
    uint texel;
    uint left;
    uint texels23;
    uint colourBits;
    uint texels01;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    bSprtTint = 0;
    /* 0x80 = neutral. Tints only when all three differ from it */
    if (((prim->r0 != 0x80) && (prim->g0 != 0x80)) && (prim->b0 != 0x80)) {
        iSprtTintR = (prim->r0 & 0xf8) << 2;
        iSprtTintG = (prim->g0 & 0xf8) << 2;
        bSprtTint = 1;
        iSprtTintB = (prim->b0 & 0xf8) << 2;
    }
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < (int)visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = nDrawW * -2 + 0x800;
            line = pVram + iDrawX + iDrawY * 0x400;
            src = (uint *)(pTexPage + iDrawV * 0x400 + iDrawU);
            /* Untinted: 4 pixels per loop, colour 0 = transparent */
            n2 = nDrawW;
            n = nDrawW;
            if ((char)bSprtTint == '\0') {
                do {
                    while (true) {
                        dst = line;
                        left = n - 4;
                        if (n < 4) break;
                        texels01 = *src;
                        texels23 = src[1];
                        src += 2;
                        if ((texels01 & 0xffff) != 0) {
                            *dst = (ushort)texels01;
                        }
                        if (texels01 >> 0x10 != 0) {
                            dst[1] = (ushort)(texels01 >> 0x10);
                        }
                        if ((texels23 & 0xffff) != 0) {
                            dst[2] = (ushort)texels23;
                        }
                        line = dst + 4;
                        n = left;
                        if (texels23 >> 0x10 != 0) {
                            dst[3] = (ushort)(texels23 >> 0x10);
                        }
                    }
                    for (; n != 0; n--) {
                        pTexel = (uint *)((int)src + -2);
                        src = (uint *)((int)src + 2);
                        if (*pTexel >> 0x10 != 0) {
                            *dst = (ushort)(*pTexel >> 0x10);
                        }
                        dst++;
                    }
                    src = (uint *)((int)src + iDrawDstSkip);
                    nDrawH--;
                    line = (ushort *)((int)dst + iDrawDstSkip);
                    n = nDrawW;
                } while (nDrawH != 0);
            }
            else {
                do {
                    do {
                        texel = *(uint *)((int)src + -2);
                        src = (uint *)((int)src + 2);
                        if (texel >> 0x10 != 0) {
                            /* iSprtTintR/G/B pick a row of aColorModTable */
                            tinted = CONCAT31((((uint)aColorModTable[texel >> 0x1a & 0x1f | iSprtTintB] << 5 ) >> 8), (byte)((uint)aColorModTable[texel >> 0x1a & 0x1f | iSprtTintB] << 5) | aColorModTable[texel >> 0x15 & 0x1f | iSprtTintG]) << 5;
                            *line = (ushort) CONCAT31(((uint)tinted >> 8), (byte)tinted | aColorModTable[texel >> 0x10 & 0x1f | iSprtTintR]);
                        }
                        line++;
                        n2--;
                    } while (n2 != 0);
                    line = (ushort *)((int)line + iDrawDstSkip);
                    src = (uint *)((int)src + iDrawDstSkip);
                    nDrawH--;
                    n2 = nDrawW;
                } while (nDrawH != 0);
            }
        }
    }
}

/* 0x445CA0
   Software SPRT rasterizer, 4-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; tinted
   through GPU_GetShadedClut. Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_4bpp(SPRT *prim)
{
    ushort *clut;
    uint visibleW;
    uint pixA0;
    uint pix0;
    uint pix3;
    uint pixB0;
    uint pixB2;
    uint pixC0;
    uint pixD0;
    uint pixD2;
    uint pix2;
    uint pixA1;
    uint pix1;
    uint pixB1;
    uint pixC1;
    uint pixD1;
    int visibleH;
    uint quads;
    uint n;
    byte *src;
    uint *dst;
    byte *srcD;
    byte *srcC;
    byte texels1;
    byte texelsD;
    byte texelsC;
    byte texelsB;
    byte texels0;
    byte texelsA;
    uint *dstD;
    uint *dstC;
    uint *dstB;
    uint *next;
    int minusWidth;
    int entry3;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    /* Palette with the brightness of the primitive already applied */
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x10);
    pDrawClut = clut;
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < (int)visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            iDrawSrcSkip = 0x800 - ((uint)nDrawW >> 1);
            minusWidth = nDrawW * -2;
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = minusWidth + 0x800;
            dst = (uint *)(pVram + iDrawX + iDrawY * 0x400);
            src = (byte *)((int)pTexPage + ((uint)iDrawU >> 1) + iDrawV * 0x800);
            /* Even start and width: whole bytes, 4 pixels per loop */
            if (((nDrawW | iDrawU) & 1U) == 0) {
                do {
                    quads = (uint)nDrawW >> 2;
                    if (((uint)nDrawW >> 1 & 1) == 0) goto LAB_00445ed2;
                    texelsA = *src;
                    src++;
                    /* Bit 15 set: half and half with the background, otherwise opaque */
                    pixA0 = *(int *)(clut + ((texelsA & 0xf) - 1)) >> 0x10;
                    if (pixA0 != 0) {
                        if ((int)pixA0 < 0) {
                            pixA0 = (pixA0 >> 1 & 0x3def) + ((*dst & 0x7bde) >> 1);
                        }
                        *(short *)dst = (short)pixA0;
                    }
                    pixA1 = *(int *)(clut + ((texelsA >> 4) - 1)) >> 0x10;
                    next = dst + 1;
                    if (pixA1 != 0) {
                        if ((int)pixA1 < 0) {
                            pixA1 = (pixA1 >> 1 & 0x3def) + ((*(uint *)((int)dst + 2) & 0x7bde) >> 1);
                        }
                        *(ushort *)((int)dst + 2) = (ushort)pixA1;
                    }
                    for (; dst = next, quads != 0; quads--) {
LAB_00445ed2:
                        texels0 = *src;
                        pix0 = *(int *)(clut + ((texels0 & 0xf) - 1)) >> 0x10;
                        if (pix0 != 0) {
                            if ((int)pix0 < 0) {
                                pix0 = (pix0 >> 1 & 0x3def) + ((*dst & 0x7bde) >> 1);
                            }
                            *(ushort *)dst = (ushort)pix0;
                        }
                        texels1 = src[1];
                        pix1 = *(int *)(clut + ((texels0 >> 4) - 1)) >> 0x10;
                        if (pix1 != 0) {
                            if ((int)pix1 < 0) {
                                pix1 = (pix1 >> 1 & 0x3def) + ((*(uint *)((int)dst + 2) & 0x7bde) >> 1);
                            }
                            *(ushort *)((int)dst + 2) = (ushort)pix1;
                        }
                        pix2 = *(int *)(clut + ((texels1 & 0xf) - 1)) >> 0x10;
                        entry3 = *(int *)(clut + ((texels1 >> 4) - 1));
                        if (pix2 != 0) {
                            if ((int)pix2 < 0) {
                                pix2 = (pix2 >> 1 & 0x3def) + ((dst[1] & 0x7bde) >> 1);
                            }
                            *(ushort *)(dst + 1) = (ushort)pix2;
                        }
                        pix3 = entry3 >> 0x10;
                        if (pix3 != 0) {
                            if ((int)pix3 < 0) {
                                pix3 = (pix3 >> 1 & 0x3def) + ((*(uint *)((int)dst + 6) & 0x7bde) >> 1);
                            }
                            *(ushort *)((int)dst + 6) = (ushort)pix3;
                        }
                        src += 2;
                        next = dst + 2;
                    }
                    dst = (uint *)((int)dst + iDrawDstSkip);
                    src += iDrawSrcSkip;
                    nDrawH--;
                } while (nDrawH != 0);
            }
            else {
                /* Even start, odd width: half a byte is left at the end */
                if ((iDrawU & 1U) == 0) {
                    iDrawDstSkip = minusWidth + 0x802;
                    n = nDrawW;
                    do {
                        while (dstB = dst, 1 < n) {
                            n -= 2;
                            texelsB = *src;
                            src++;
                            pixB0 = *(int *)(clut + ((texelsB & 0xf) - 1)) >> 0x10;
                            if (pixB0 != 0) {
                                if ((int)pixB0 < 0) {
                                    pixB0 = (pixB0 >> 1 & 0x3def) + ((*dstB & 0x7bde) >> 1);
                                }
                                *(ushort *)dstB = (ushort)pixB0;
                            }
                            pixB1 = *(int *)(clut + ((texelsB >> 4) - 1)) >> 0x10;
                            dst = dstB + 1;
                            if (pixB1 != 0) {
                                if ((int)pixB1 < 0) {
                                    pixB1 = (pixB1 >> 1 & 0x3def) + ((*(uint *)((int)dstB + 2) & 0x7bde) >> 1);
                                }
                                *(ushort *)((int)dstB + 2) = (ushort)pixB1;
                            }
                        }
                        pixB2 = *(int *)(clut + ((*src & 0xf) - 1)) >> 0x10;
                        if (pixB2 != 0) {
                            if ((int)pixB2 < 0) {
                                pixB2 = (pixB2 >> 1 & 0x3def) + ((*dstB & 0x7bde) >> 1);
                            }
                            *(ushort *)dstB = (ushort)pixB2;
                        }
                        src += iDrawSrcSkip;
                        nDrawH--;
                        dst = (uint *)((int)dstB + iDrawDstSkip);
                        n = nDrawW;
                    } while (nDrawH != 0);
                }
                else {
                    /* Odd start: each pair of pixels comes from two neighbouring bytes */
                    n = nDrawW;
                    if ((nDrawW & 1U) == 0) {
                        do {
                            while (dstC = dst, 1 < n) {
                                n -= 2;
                                srcC = src + 1;
                                texelsC = *src;
                                src++;
                                pixC0 = *(int *)(clut + ((*srcC & 0xf) - 1)) >> 0x10;
                                if (pixC0 != 0) {
                                    if ((int)pixC0 < 0) {
                                        pixC0 = (pixC0 >> 1 & 0x3def) + ((*(uint *)((int)dstC + 2) & 0x7bde) >> 1);
                                    }
                                    *(ushort *)((int)dstC + 2) = (ushort)pixC0;
                                }
                                pixC1 = *(int *)(clut + ((texelsC >> 4) - 1)) >> 0x10;
                                dst = dstC + 1;
                                if (pixC1 != 0) {
                                    if ((int)pixC1 < 0) {
                                        pixC1 = (pixC1 >> 1 & 0x3def) + ((*dstC & 0x7bde) >> 1);
                                    }
                                    *(ushort *)dstC = (ushort)pixC1;
                                }
                            }
                            src += iDrawSrcSkip;
                            nDrawH--;
                            dst = (uint *)((int)dstC + iDrawDstSkip);
                            n = nDrawW;
                        } while (nDrawH != 0);
                    }
                    else {
                        iDrawDstSkip = minusWidth + 0x802;
                        do {
                            while (dstD = dst, 1 < n) {
                                n -= 2;
                                srcD = src + 1;
                                texelsD = *src;
                                src++;
                                pixD0 = *(int *)(clut + ((*srcD & 0xf) - 1)) >> 0x10;
                                if (pixD0 != 0) {
                                    if ((int)pixD0 < 0) {
                                        pixD0 = (pixD0 >> 1 & 0x3def) + ((*(uint *)((int)dstD + 2) & 0x7bde) >> 1);
                                    }
                                    *(ushort *)((int)dstD + 2) = (ushort)pixD0;
                                }
                                pixD1 = *(int *)(clut + ((texelsD >> 4) - 1)) >> 0x10;
                                dst = dstD + 1;
                                if (pixD1 != 0) {
                                    if ((int)pixD1 < 0) {
                                        pixD1 = (pixD1 >> 1 & 0x3def) + ((*dstD & 0x7bde) >> 1);
                                    }
                                    *(ushort *)dstD = (ushort)pixD1;
                                }
                            }
                            pixD2 = *(int *)(clut + ((*src >> 4) - 1)) >> 0x10;
                            if (pixD2 != 0) {
                                if ((int)pixD2 < 0) {
                                    pixD2 = (pixD2 >> 1 & 0x3def) + ((*dstD & 0x7bde) >> 1);
                                }
                                *(ushort *)dstD = (ushort)pixD2;
                            }
                            src += iDrawSrcSkip;
                            nDrawH--;
                            dst = (uint *)((int)dstD + iDrawDstSkip);
                            n = nDrawW;
                        } while (nDrawH != 0);
                    }
                }
            }
        }
    }
}

/* 0x4461C0
   Software SPRT rasterizer, 8-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; tinted
   through GPU_GetShadedClut. Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_8bpp(SPRT *prim)
{
    ushort *clut;
    uint visibleW;
    uint pixel;
    uint lastPixel;
    uint pixel2;
    int visibleH;
    byte *src;
    byte *srcEnd;
    uint *dstEnd;
    byte *src1;
    uint *line;
    byte texel;
    uint *dst;
    uint left;
    uint n;
    int entry2;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    /* Palette with the brightness of the primitive already applied */
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x100);
    pDrawClut = clut;
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < (int)visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            iDrawSrcSkip = 0x800 - nDrawW;
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = nDrawW * -2 + 0x800;
            src = (byte *)((int)pTexPage + iDrawU + iDrawV * 0x800);
            line = (uint *)(pVram + iDrawX + iDrawY * 0x400);
            n = nDrawW;
            do {
                while (dst = line, left = n - 2, 1 < n) {
                    texel = *src;
                    src1 = src + 1;
                    src += 2;
                    entry2 = *(int *)(clut + (*src1 - 1));
                    /* Bit 15 set: half and half with the background, otherwise opaque */
                    pixel = *(int *)(clut + (texel - 1)) >> 0x10;
                    if (pixel != 0) {
                        if ((int)pixel < 0) {
                            pixel = (pixel >> 1 & 0x3def) + ((*dst & 0x7bde) >> 1);
                        }
                        *(short *)dst = (short)pixel;
                    }
                    pixel2 = entry2 >> 0x10;
                    line = dst + 1;
                    n = left;
                    if (pixel2 != 0) {
                        if ((int)pixel2 < 0) {
                            pixel2 = (pixel2 >> 1 & 0x3def) + ((*(uint *)((int)dst + 2) & 0x7bde) >> 1);
                        }
                        *(short *)((int)dst + 2) = (short)pixel2;
                    }
                }
                srcEnd = src;
                dstEnd = dst;
                if (left != 0xfffffffe) {
                    srcEnd = src + 1;
                    dstEnd = (uint *)((int)dst + 2);
                    lastPixel = *(int *)(clut + (*src - 1)) >> 0x10;
                    if (lastPixel != 0) {
                        if ((int)lastPixel < 0) {
                            lastPixel = (lastPixel >> 1 & 0x3def) + ((*dst & 0x7bde) >> 1);
                        }
                        *(ushort *)dst = (ushort)lastPixel;
                    }
                }
                src = srcEnd + iDrawSrcSkip;
                nDrawH--;
                line = (uint *)((int)dstEnd + iDrawDstSkip);
                n = nDrawW;
            } while (nDrawH != 0);
        }
    }
}

/* 0x446430
   Software SPRT rasterizer, 16-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; never
   tinted (no palette). Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_16bpp(SPRT *prim)
{
    short lowTexel;
    uint visibleW;
    uint pix0;
    uint pixel;
    uint pix3;
    int visibleH;
    uint pix1;
    ushort *src;
    uint *dst;
    ushort *prev;
    uint *line;
    uint left;
    uint n;
    uint pix2;
    int texels01;
    uint texels23;

    iDrawU = (int)prim->u0;
    iDrawV = (int)prim->v0;
    iDrawX = (int)prim->x0;
    iDrawY = (int)prim->y0;
    nDrawW = (int)prim->w;
    nDrawH = (int)prim->h;
    if (((0 < nDrawW) && (0 < nDrawH)) && (iDrawX < clipRect.cr_x1)) {
        /* Cut off left or right */
        if (iDrawX < clipRect.cr_x0) {
            visibleW = (iDrawX + nDrawW) - clipRect.cr_x0;
            if (visibleW == 0 || iDrawX + nDrawW < clipRect.cr_x0) {
                return;
            }
            iDrawX += (nDrawW - visibleW);
            iDrawU += (nDrawW - visibleW);
            if (clipRect.cr_w < (int)visibleW) {
                nDrawW = clipRect.cr_w;
            }
            else {
                nDrawW = visibleW;
            }
        }
        else if ((uint)clipRect.cr_x1 <= (uint)(iDrawX + nDrawW)) {
            nDrawW -= ((iDrawX + nDrawW) - clipRect.cr_x1);
        }
        if (iDrawY < clipRect.cr_y1) {
            /* Cut off top or bottom */
            if (iDrawY < clipRect.cr_y0) {
                visibleH = (iDrawY + nDrawH) - clipRect.cr_y0;
                if (visibleH == 0 || iDrawY + nDrawH < clipRect.cr_y0) {
                    return;
                }
                iDrawY += (nDrawH - visibleH);
                iDrawV += (nDrawH - visibleH);
                if (clipRect.cr_h < visibleH) {
                    nDrawH = clipRect.cr_h;
                }
                else {
                    nDrawH = visibleH;
                }
            }
            else if ((uint)clipRect.cr_y1 <= (uint)(iDrawY + nDrawH)) {
                nDrawH -= ((iDrawY + nDrawH) - clipRect.cr_y1);
            }
            /* VRAM and texture page are both 0x800 bytes wide */
            iDrawDstSkip = nDrawW * -2 + 0x800;
            src = pTexPage + iDrawV * 0x400 + iDrawU;
            line = (uint *)(pVram + iDrawX + iDrawY * 0x400);
            n = nDrawW;
            do {
                while (true) {
                    dst = line;
                    left = n - 4;
                    if (n < 4) break;
                    texels01 = *(int *)src;
                    texels23 = *(uint *)(src + 2);
                    lowTexel = (short)texels01;
                    src += 4;
                    /* Bit 15 set: half and half with the background, otherwise opaque */
                    pix0 = (uint)lowTexel;
                    if (pix0 != 0) {
                        if ((int)pix0 < 0) {
                            lowTexel = ((ushort)(pix0 >> 1) & 0x3def) + (short)((*dst & 0x7bde) >> 1);
                        }
                        *(short *)dst = lowTexel;
                    }
                    pix1 = texels01 >> 0x10;
                    if (pix1 != 0) {
                        if ((int)pix1 < 0) {
                            pix1 = (pix1 >> 1 & 0x3def) + ((*(uint *)((int)dst + 2) & 0x7bde) >> 1);
                        }
                        *(ushort *)((int)dst + 2) = (ushort)pix1;
                    }
                    if ((short)texels23 != 0) {
                        pix2 = texels23;
                        if ((short)texels23 < 0) {
                            pix2 = (texels23 >> 1 & 0x3def) + ((dst[1] & 0x7bde) >> 1);
                        }
                        *(short *)(dst + 1) = (short)pix2;
                    }
                    pix3 = (int)texels23 >> 0x10;
                    line = dst + 2;
                    n = left;
                    if (pix3 != 0) {
                        if ((int)pix3 < 0) {
                            pix3 = (pix3 >> 1 & 0x3def) + ((*(uint *)((int)dst + 6) & 0x7bde) >> 1);
                        }
                        *(short *)((int)dst + 6) = (short)pix3;
                    }
                }
                for (; n != 0; n--) {
                    prev = src + -1;
                    src++;
                    pixel = *(int *)prev >> 0x10;
                    if (pixel != 0) {
                        if ((int)pixel < 0) {
                            pixel = (pixel >> 1 & 0x3def) + ((*dst & 0x7bde) >> 1);
                        }
                        *(short *)dst = (short)pixel;
                    }
                    dst = (uint *)((int)dst + 2);
                }
                src = (ushort *)((int)src + iDrawDstSkip);
                nDrawH--;
                line = (uint *)((int)dst + iDrawDstSkip);
                n = nDrawW;
            } while (nDrawH != 0);
        }
    }
}

/* 0x4466A0
   Software TILE rasterizer: flat BGR555 rectangle, 50/50 blend when semi; clipped to clipRect */
void GPU_DrawTile(int x, int y, int w, int h, ushort colour, int bSemi)
{
    uint halfColour;
    uint pairs2;
    uint pairs;
    uint *dst;
    uint *line;

    if ((((x < clipRect.cr_x1) && (clipRect.cr_x0 < w + x)) && (y < clipRect.cr_y1)) && (clipRect.cr_y0 < h + y)) {
        /* Cut off what is outside the clip area */
        if (x < clipRect.cr_x0) {
            w += (x - clipRect.cr_x0);
            x = clipRect.cr_x0;
        }
        if (clipRect.cr_x1 < w + x) {
            w = clipRect.cr_x1 - x;
        }
        if (y < clipRect.cr_y0) {
            h += (y - clipRect.cr_y0);
            y = clipRect.cr_y0;
        }
        if (clipRect.cr_y1 < h + y) {
            h = clipRect.cr_y1 - y;
        }
        if ((h != 0) && (w != 0)) {
            /* VRAM is 1024 pixels wide */
            line = (uint *)(pVram + y * 0x400 + x);
            /* Opaque: two pixels at a time, an odd one on its own */
            pDrawDst = (ushort *)line;
            if (bSemi == 0) {
                do {
                    while (true) {
                        pairs2 = (uint)w >> 1;
                        dst = line;
                        if (pairs2 == 0) break;
                        if ((w & 1U) != 0) {
                            if (((uint)line & 2) == 0) {
                                do {
                                    *dst = CONCAT22(colour,colour);
                                    dst++;
                                    pairs2--;
                                } while (pairs2 != 0);
                                break;
                            }
                            *(ushort *)line = colour;
                            dst = (uint *)((int)line + 2);
                        }
                        do {
                            *dst = CONCAT22(colour,colour);
                            dst++;
                            pairs2--;
                        } while (pairs2 != 0);
                        line += 0x200;
                        h--;
                        if (h == 0) {
                            return;
                        }
                    }
                    *(ushort *)dst = colour;
                    line += 0x200;
                    h--;
                } while (h != 0);
            }
            else {
                /* Half transparent: half of the colour + half of the background */
                halfColour = CONCAT22(colour,colour) >> 1 & 0x3def3def;
                do {
                    while (true) {
                        pairs = (uint)w >> 1;
                        dst = line;
                        if (pairs == 0) break;
                        if ((w & 1U) != 0) {
                            if (((uint)line & 2) == 0) {
                                do {
                                    *dst = halfColour + (*dst >> 1 & 0x3def3def);
                                    dst++;
                                    pairs--;
                                } while (pairs != 0);
                                break;
                            }
                            *(ushort *)line = (short)halfColour + ((ushort)(*line >> 1) & 0x3def);
                            dst = (uint *)((int)line + 2);
                        }
                        do {
                            *dst = halfColour + (*dst >> 1 & 0x3def3def);
                            dst++;
                            pairs--;
                        } while (pairs != 0);
                        line += 0x200;
                        h--;
                        if (h == 0) {
                            return;
                        }
                    }
                    *(ushort *)dst = (short)halfColour + ((ushort)(*dst >> 1) & 0x3def);
                    line += 0x200;
                    h--;
                } while (h != 0);
            }
        }
    }
}
