#include "gex.h"

/* 0x444C90
   PS1 SDK function, done in software on PC: clears the 1024x512 VRAM, resets the shaded-CLUT cache and builds
   aColorModTable */
int ResetGraph(void)
{
    int brightness;
    int colour;

    memset(pVram, 0, VRAM_WIDTH * VRAM_HEIGHT * sizeof(ushort));
    iShadedClutB = -1;
    iShadedClutG = -1;
    iShadedClutR = -1;
    iShadedClutId = -1;
    memset(aShadedClut, 0, sizeof(aShadedClut));
    /* A brightness of 16 changes nothing, 31 is almost twice as bright */
    for (brightness = 0; brightness < 32; brightness++) {
        for (colour = 0; colour < 32; colour++) {
            aColorModTable[brightness * 32 + colour] = min(colour * brightness / 16, 31);
        }
    }
    return 1;
}

/* 0x444D10
   PS1 SDK function, done in software on PC: fills a VRAM rectangle with an RGB colour (BGR555) */
int ClearImage(RectT *rect, uchar r, uchar g, uchar b)
{
    ushort color;
    ushort *row;
    int x;
    int y;

    color = MAKE_RGB555(r >> 3, g >> 3, b >> 3);
    row = pVram + rect->y * VRAM_WIDTH + rect->x;
    for (y = 0; y < rect->height; y++) {
        for (x = 0; x < rect->width; x++) {
            row[x] = color;
        }
        row += VRAM_WIDTH;
    }
    return 1;
}

/* Texture page and depth for the following primitives. tpage: see TPAGE */
static void GPU_SelectTexturePage(uint tpage)
{
    pTexPage = pVram + TPAGE_X(tpage);
    if ((tpage & TPAGE_LOWER_HALF) != 0) {
        pTexPage += 256 * VRAM_WIDTH;
    }
    iTexDepth = TPAGE_DEPTH(tpage);
}

/* 0x444DC0
   PS1 SDK function, done in software on PC: draws one primitive by its code. With PRIM_TRANSPARENT it is mixed
   half and half with the background */
void DrawPrim(P_TAG *prim)
{
    TILE *tile;
    uint mode;
    ushort colour;
    int bSemi;

    bSemi = prim->code & PRIM_TRANSPARENT;
    switch (prim->code) {
    case PRIM_POLY_FT4:
    case PRIM_POLY_FT4 | PRIM_TRANSPARENT:
        /* With its own texture page and depth */
        GPU_SelectTexturePage(((POLY_FT4 *)prim)->tpage);
        switch (iTexDepth) {
        case TEX_4BIT:
            GPU_DrawPolyFT4_4bpp((POLY_FT4 *)prim, bSemi);
            break;
        case TEX_8BIT:
            GPU_DrawPolyFT4_8bpp((POLY_FT4 *)prim, bSemi);
            break;
        case TEX_16BIT:
            GPU_DrawPolyFT4_16bpp((POLY_FT4 *)prim, bSemi);
            break;
        default:
            /* Breakpoint (int 3): stops in the debugger, else the program ends */
            __debugbreak();
        }
        break;
    case PRIM_SPRT:
    case PRIM_SPRT | PRIM_TRANSPARENT:
        if (bSemi == 0) {
            apfnDrawSprt[iTexDepth]((SPRT *)prim);
        }
        else {
            apfnDrawSprtSemi[iTexDepth]((SPRT *)prim);
        }
        break;
    case PRIM_TILE:
    case PRIM_TILE | PRIM_TRANSPARENT:
    case PRIM_TILE_1:
    case PRIM_TILE_1 | PRIM_TRANSPARENT:
    case PRIM_TILE_8:
    case PRIM_TILE_8 | PRIM_TRANSPARENT:
    case PRIM_TILE_16:
    case PRIM_TILE_16 | PRIM_TRANSPARENT:
        /* Rectangle in one colour */
        tile = (TILE *)prim;
        colour = MAKE_RGB555(tile->r0 >> 3, tile->g0 >> 3, tile->b0 >> 3);
        switch (prim->code & ~PRIM_TRANSPARENT) {
        case PRIM_TILE:
            GPU_DrawTile(tile->x0, tile->y0, tile->w, tile->h, colour, bSemi);
            break;
        case PRIM_TILE_1:
            GPU_DrawTile(tile->x0, tile->y0, 1, 1, colour, bSemi);
            break;
        case PRIM_TILE_8:
            GPU_DrawTile(tile->x0, tile->y0, 8, 8, colour, bSemi);
            break;
        case PRIM_TILE_16:
            GPU_DrawTile(tile->x0, tile->y0, 16, 16, colour, bSemi);
        }
        break;
    case PRIM_DR_MODE:
        mode = ((DR_MODE *)prim)->code[0];
        GPU_SelectTexturePage(mode);
        uUnusedBlendMode = (mode & (TPAGE_ADD | TPAGE_LOWER_HALF)) == 0 ? 0 : 48;
    }
}

/* 0x445140
   PS1 SDK function, done in software on PC: DrawOTag: walks a primitive list (tag low 24 bits = next) and calls
   DrawPrim */
void GFX_DrawCelList(P_TAG *list)
{
    /* The first entry is only the head: a tag without a primitive. The original also calls DrawPrim for it, which reads
       the code behind the variable and finds nothing to draw there */
    for (list = UIntToPtr(list->tag); (PtrToUint(list) & PRIM_LIST_END) != PRIM_LIST_END; list = UIntToPtr(list->tag)) {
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
    return CLUT_ID(x, y);
}

/* 0x4451A0
   PS1 SDK function, done in software on PC: texture page id: depth tp (E_TEXDEPTH), blend abr, VRAM x/y */
ushort GetTPage(int tp, int abr, int x, int y)
{
    return TPAGE(x, y, tp & 3) | ((abr & 3) << 5);
}

/* 0x4451E0
   PS1 SDK function, done in software on PC: LoadImage: copies 16-bit pixels into a VRAM rectangle */
void GFX_CopyBlockToVram(RectT *rect, ushort *srcPixels)
{
    ushort *row;
    int x;
    int y;

    row = pVram + rect->y * VRAM_WIDTH + rect->x;
    for (y = 0; y < rect->height; y++) {
        for (x = 0; x < rect->width; x++) {
            row[x] = *srcPixels++;
        }
        row += VRAM_WIDTH;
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
    memset(env, 0, sizeof(*env));
    env->disp.x = x & (VRAM_WIDTH - 1);
    env->disp.y = y & (VRAM_HEIGHT - 1);
    env->disp.width = w;
    env->disp.height = h;
    env->screen.width = 256;
    env->screen.height = 240;
}

/* 0x4452D0
   PS1 SDK function, done in software on PC: clip rect, offset, tpage, dtd = dfe = 1 */
DRAWENV *SetDefDrawEnv(DRAWENV *env, short x, short y, short w, short h)
{
    memset(env, 0, sizeof(*env));
    env->clip.x = x & (VRAM_WIDTH - 1);
    env->clip.y = y & (VRAM_HEIGHT - 1);
    env->clip.width = w;
    env->clip.height = h;
    env->ofs[0] = x & (VRAM_WIDTH - 1);
    env->ofs[1] = y & (VRAM_HEIGHT - 1);
    env->tpage = GetTPage(TEX_4BIT, 0, 640, 0);
    env->dtd = 1;
    env->dfe = 1;
    return env;
}

/* 0x445340
   Sets bGfxOpen */
void GFX_SetGfxOpen(bool open)
{
    bGfxOpen = open;
}

/* 0x445350
   PS1 SDK function, done in software on PC: builds a DR_MODE primitive */
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage)
{
    p->code[0] = ((uint)PRIM_DR_MODE << 24) + (dfe << 10) + (dtd << 9) + (tpage & 0x1ff);
}

/* 0x445380
   PS1 SDK function, done in software on PC: stub, returns 1 */
int SetGraphDebug(void)
{
    return 1;
}

/* Loads position, size, texture corner and palette of a sprite and cuts off what is outside clipRect; 0 = nothing
   is left. Part of each of the 6 functions below in the original */
static int GPU_ClipSprt(SPRT *prim, int nColours)
{
    int cut;

    iDrawU = prim->u0;
    iDrawV = prim->v0;
    iDrawX = prim->x0;
    iDrawY = prim->y0;
    nDrawW = prim->w;
    nDrawH = prim->h;
    if (nColours != 0) {
        /* Palette with the brightness of the primitive already applied */
        pDrawClut = GPU_GetShadedClut(prim->r0, prim->g0, prim->b0, prim->clut, nColours);
    }
    if (nDrawW <= 0 || nDrawH <= 0 || iDrawX >= clipRect.cr_x1) {
        return 0;
    }
    if (iDrawX < clipRect.cr_x0) {
        /* Cut off on the left */
        cut = clipRect.cr_x0 - iDrawX;
        if (nDrawW <= cut) {
            return 0;
        }
        iDrawX += cut;
        iDrawU += cut;
        nDrawW -= cut;
        if (nDrawW > clipRect.cr_w) {
            nDrawW = clipRect.cr_w;
        }
    }
    else if (iDrawX + nDrawW > clipRect.cr_x1) {
        nDrawW = clipRect.cr_x1 - iDrawX;
    }
    if (iDrawY >= clipRect.cr_y1) {
        return 0;
    }
    if (iDrawY < clipRect.cr_y0) {
        /* Cut off at the top */
        cut = clipRect.cr_y0 - iDrawY;
        if (nDrawH <= cut) {
            return 0;
        }
        iDrawY += cut;
        iDrawV += cut;
        nDrawH -= cut;
        if (nDrawH > clipRect.cr_h) {
            nDrawH = clipRect.cr_h;
        }
    }
    else if (iDrawY + nDrawH > clipRect.cr_y1) {
        nDrawH = clipRect.cr_y1 - iDrawY;
    }
    return 1;
}

/* Copies the sprite of GPU_ClipSprt. Colour 0 is transparent */
static void GPU_CopySprt(TexelFunc *getTexel, int bSemi)
{
    ushort *row;
    ushort pixel;
    int x;
    int y;

    row = pVram + iDrawY * VRAM_WIDTH + iDrawX;
    for (y = 0; y < nDrawH; y++) {
        for (x = 0; x < nDrawW; x++) {
            pixel = getTexel(iDrawU + x, iDrawV + y);
            if (pixel != 0) {
                row[x] = bSemi ? GPU_Blend(pixel, row[x]) : pixel;
            }
        }
        row += VRAM_WIDTH;
    }
}

/* 0x445390
   Software SPRT rasterizer, 4-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   GPU_GetShadedClut. Called via apfnDrawSprt */
void GPU_DrawSprt_4bpp(SPRT *prim)
{
    if (GPU_ClipSprt(prim, 16) != 0) {
        GPU_CopySprt(GPU_GetTexel4bpp, 0);
    }
}

/* 0x4457B0
   Software SPRT rasterizer, 8-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   GPU_GetShadedClut. Called via apfnDrawSprt */
void GPU_DrawSprt_8bpp(SPRT *prim)
{
    if (GPU_ClipSprt(prim, 256) != 0) {
        GPU_CopySprt(GPU_GetTexel8bpp, 0);
    }
}

/* 0x4459E0
   Software SPRT rasterizer, 16-bit texture; clipped to clipRect; texel 0 transparent; tinted through
   aColorModTable (no palette). Called via apfnDrawSprt */
void GPU_DrawSprt_16bpp(SPRT *prim)
{
    ushort *row;
    ushort pixel;
    int x;
    int y;

    bSprtTint = 0;
    /* Tints only when all three differ from the normal brightness */
    if (prim->r0 != PRIM_COLOUR_NORMAL && prim->g0 != PRIM_COLOUR_NORMAL && prim->b0 != PRIM_COLOUR_NORMAL) {
        iSprtTintR = (prim->r0 >> 3) * 32;
        iSprtTintG = (prim->g0 >> 3) * 32;
        iSprtTintB = (prim->b0 >> 3) * 32;
        bSprtTint = 1;
    }
    if (GPU_ClipSprt(prim, 0) == 0) {
        return;
    }
    if (bSprtTint == 0) {
        GPU_CopySprt(GPU_GetTexel16bpp, 0);
        return;
    }
    row = pVram + iDrawY * VRAM_WIDTH + iDrawX;
    for (y = 0; y < nDrawH; y++) {
        for (x = 0; x < nDrawW; x++) {
            pixel = GPU_GetTexel16bpp(iDrawU + x, iDrawV + y);
            if (pixel != 0) {
                row[x] = GPU_TintColour(pixel, iSprtTintR, iSprtTintG, iSprtTintB);
            }
        }
        row += VRAM_WIDTH;
    }
}

/* 0x445CA0
   Software SPRT rasterizer, 4-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; tinted
   through GPU_GetShadedClut. Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_4bpp(SPRT *prim)
{
    if (GPU_ClipSprt(prim, 16) != 0) {
        GPU_CopySprt(GPU_GetTexel4bpp, 1);
    }
}

/* 0x4461C0
   Software SPRT rasterizer, 8-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; tinted
   through GPU_GetShadedClut. Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_8bpp(SPRT *prim)
{
    if (GPU_ClipSprt(prim, 256) != 0) {
        GPU_CopySprt(GPU_GetTexel8bpp, 1);
    }
}

/* 0x446430
   Software SPRT rasterizer, 16-bit texture, 50/50 blend; clipped to clipRect; texel 0 transparent; never
   tinted (no palette). Called via apfnDrawSprtSemi */
void GPU_DrawSprtSemi_16bpp(SPRT *prim)
{
    if (GPU_ClipSprt(prim, 0) != 0) {
        GPU_CopySprt(GPU_GetTexel16bpp, 1);
    }
}

/* 0x4466A0
   Software TILE rasterizer: flat BGR555 rectangle, 50/50 blend when semi; clipped to clipRect */
void GPU_DrawTile(int x, int y, int w, int h, ushort colour, int bSemi)
{
    ushort *row;
    int n;

    if (x >= clipRect.cr_x1 || x + w <= clipRect.cr_x0 || y >= clipRect.cr_y1 || y + h <= clipRect.cr_y0) {
        return;
    }
    /* Cut off what is outside the clip area */
    if (x < clipRect.cr_x0) {
        w -= clipRect.cr_x0 - x;
        x = clipRect.cr_x0;
    }
    if (x + w > clipRect.cr_x1) {
        w = clipRect.cr_x1 - x;
    }
    if (y < clipRect.cr_y0) {
        h -= clipRect.cr_y0 - y;
        y = clipRect.cr_y0;
    }
    if (y + h > clipRect.cr_y1) {
        h = clipRect.cr_y1 - y;
    }
    row = pVram + y * VRAM_WIDTH + x;
    for (; h > 0; h--) {
        for (n = 0; n < w; n++) {
            if (bSemi == 0) {
                row[n] = colour;
            }
            else {
                /* Half of the colour + half of the background */
                row[n] = RGB555_HALF(colour) + RGB555_HALF(row[n]);
            }
        }
        row += VRAM_WIDTH;
    }
}
