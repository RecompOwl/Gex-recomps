#include "gex.h"

typedef void TexSpanFunc(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi);

/* Edge of a quad: values of the current row in 16.16 and their change per row */
typedef struct QuadEdge {
    int rows; /* rows that are left */
    int x;
    int u;
    int v;
    int xStep;
    int uStep;
    int vStep;
} QuadEdge;

/* The corner that comes after each corner. Edge A goes through the corners 0, 1, 3, 2, edge B through 0, 2, 3, 1 */
static const int aiNextCornerA[4] = {1, 3, 0, 2};
static const int aiNextCornerB[4] = {2, 0, 3, 1};

static void GPU_StartEdge(QuadEdge *edge, QuadVertex *from, QuadVertex *to)
{
    edge->rows = to->qv_y - from->qv_y;
    edge->x = FIXED(from->qv_x);
    edge->u = FIXED(from->qv_u);
    edge->v = FIXED(from->qv_v);
    edge->xStep = FIXED(to->qv_x - from->qv_x) / edge->rows;
    edge->uStep = FIXED(to->qv_u - from->qv_u) / edge->rows;
    edge->vStep = FIXED(to->qv_v - from->qv_v) / edge->rows;
}

static void GPU_StepEdge(QuadEdge *edge)
{
    edge->x += edge->xStep;
    edge->u += edge->uStep;
    edge->v += edge->vStep;
    edge->rows--;
}

/* Draws a quad row by row between two edges that start at its topmost corner */
static void GPU_DrawQuadRows(POLY_FT4 *prim, int bSemi, int nColours, TexSpanFunc *drawSpan)
{
    QuadVertex corners[4];
    QuadEdge edgeA;
    QuadEdge edgeB;
    int iA;
    int iB;
    int top;
    int n;
    int y;

    /* u and v are bytes: 0 on the right or bottom side means 256 */
    corners[0].qv_x = prim->x0;
    corners[0].qv_y = prim->y0;
    corners[0].qv_u = prim->u0;
    corners[0].qv_v = prim->v0;
    corners[1].qv_x = prim->x1;
    corners[1].qv_y = prim->y1;
    corners[1].qv_u = prim->u1 != 0 ? prim->u1 : 256;
    corners[1].qv_v = prim->v1;
    corners[2].qv_x = prim->x2;
    corners[2].qv_y = prim->y2;
    corners[2].qv_u = prim->u2;
    corners[2].qv_v = prim->v2 != 0 ? prim->v2 : 256;
    corners[3].qv_x = prim->x3;
    corners[3].qv_y = prim->y3;
    corners[3].qv_u = prim->u3 != 0 ? prim->u3 : 256;
    corners[3].qv_v = prim->v3 != 0 ? prim->v3 : 256;
    top = 0;
    for (n = 1; n < 4; n++) {
        if (corners[n].qv_y < corners[top].qv_y) {
            top = n;
        }
    }
    /* A level side at the top: start at its other end */
    iA = top;
    if (corners[aiNextCornerA[iA]].qv_y == corners[iA].qv_y) {
        iA = aiNextCornerA[iA];
    }
    iB = top;
    if (corners[aiNextCornerB[iB]].qv_y == corners[iB].qv_y) {
        iB = aiNextCornerB[iB];
    }
    if (corners[aiNextCornerA[iA]].qv_y == corners[iA].qv_y) {
        return;
    }
    y = FIXED(corners[iA].qv_y);
    GPU_StartEdge(&edgeA, &corners[iA], &corners[aiNextCornerA[iA]]);
    GPU_StartEdge(&edgeB, &corners[iB], &corners[aiNextCornerB[iB]]);
    if (nColours != 0) {
        pDrawClut = GPU_GetShadedClut(prim->tag.r0, prim->tag.g0, prim->tag.b0, prim->clut, nColours);
    }
    do {
        /* A has reached the corner B ends at: done */
        if (iA == aiNextCornerB[iB]) {
            return;
        }
        while (edgeA.rows != 0 && edgeB.rows != 0) {
            if (FIXED_INT(y) >= clipRect.cr_y0 && FIXED_INT(y) < clipRect.cr_y1) {
                /* Always draw from left to right */
                if (edgeB.x < edgeA.x) {
                    drawSpan(edgeB.x, edgeA.x, edgeB.u, edgeB.v, edgeA.u, edgeA.v, y, bSemi);
                }
                else {
                    drawSpan(edgeA.x, edgeB.x, edgeA.u, edgeA.v, edgeB.u, edgeB.v, y, bSemi);
                }
            }
            y += FIXED(1);
            GPU_StepEdge(&edgeA);
            GPU_StepEdge(&edgeB);
        }
        if (edgeA.rows == 0) {
            /* Edge A is used up: take the next one */
            iA = aiNextCornerA[iA];
            if (corners[aiNextCornerA[iA]].qv_y == corners[iA].qv_y) {
                return;
            }
            y = FIXED(corners[iA].qv_y);
            GPU_StartEdge(&edgeA, &corners[iA], &corners[aiNextCornerA[iA]]);
        }
        if (edgeB.rows == 0) {
            iB = aiNextCornerB[iB];
            if (corners[aiNextCornerB[iB]].qv_y == corners[iB].qv_y) {
                return;
            }
            GPU_StartEdge(&edgeB, &corners[iB], &corners[aiNextCornerB[iB]]);
        }
    } while (iA != iB);
}

/* Draws an upright rectangle, scaled and maybe mirrored */
static void GPU_DrawUprightQuad(POLY_FT4 *prim, int bSemi, int nColours, TexelFunc *getTexel)
{
    ushort *dst;
    ushort pixel;
    int uStep;
    int vStep;
    int xStep;
    int yStep;
    int clipU;
    int clipV;
    int cut;
    int u;
    int v;
    int x;
    int y;

    /* u and v are bytes: 0 on the right or bottom side means 256 */
    uStep = FIXED((prim->u3 != 0 ? prim->u3 : 256) - prim->u0) / nDrawW;
    vStep = FIXED((prim->v3 != 0 ? prim->v3 : 256) - prim->v0) / nDrawH;
    clipU = 0;
    clipV = 0;
    xStep = 1;
    iDrawX = prim->x0;
    iDrawU = prim->u0;
    if (prim->x3 < prim->x0) {
        /* Mirrored left to right */
        xStep = -1;
        iDrawX = prim->x3;
        iDrawU++;
    }
    /* Cut off left or right. The first pixel drawn is the one on the left, or on the right if mirrored */
    if (iDrawX >= clipRect.cr_x1) {
        return;
    }
    if (iDrawX < clipRect.cr_x0) {
        cut = clipRect.cr_x0 - iDrawX;
        if (nDrawW <= cut) {
            return;
        }
        iDrawX = clipRect.cr_x0;
        nDrawW -= cut;
        if (nDrawW > clipRect.cr_w) {
            nDrawW = clipRect.cr_w;
        }
        if (xStep > 0) {
            clipU = cut;
        }
    }
    else if (iDrawX + nDrawW > clipRect.cr_x1) {
        cut = iDrawX + nDrawW - clipRect.cr_x1;
        nDrawW -= cut;
        if (xStep < 0) {
            clipU = cut;
        }
    }
    if (xStep < 0) {
        iDrawX += nDrawW - 1;
    }
    yStep = 1;
    iDrawY = prim->y0;
    iDrawV = prim->v0;
    if (prim->y3 < prim->y0) {
        /* Mirrored top to bottom */
        yStep = -1;
        iDrawY = prim->y3;
        iDrawV++;
    }
    if (iDrawY >= clipRect.cr_y1) {
        return;
    }
    if (iDrawY < clipRect.cr_y0) {
        cut = clipRect.cr_y0 - iDrawY;
        if (nDrawH <= cut) {
            return;
        }
        iDrawY = clipRect.cr_y0;
        nDrawH -= cut;
        if (nDrawH > clipRect.cr_h) {
            nDrawH = clipRect.cr_h;
        }
        if (yStep > 0) {
            clipV = cut;
        }
    }
    else if (iDrawY + nDrawH > clipRect.cr_y1) {
        cut = iDrawY + nDrawH - clipRect.cr_y1;
        nDrawH -= cut;
        if (yStep < 0) {
            clipV = cut;
        }
    }
    if (yStep < 0) {
        iDrawY += nDrawH - 1;
    }
    if (nColours != 0) {
        pDrawClut = GPU_GetShadedClut(prim->tag.r0, prim->tag.g0, prim->tag.b0, prim->clut, nColours);
    }
    v = FIXED(iDrawV) + clipV * vStep;
    for (y = 0; y < nDrawH; y++) {
        dst = pVram + (iDrawY + y * yStep) * VRAM_WIDTH + iDrawX;
        u = FIXED(iDrawU) + clipU * uStep;
        for (x = 0; x < nDrawW; x++) {
            pixel = getTexel(FIXED_INT(u), FIXED_INT(v));
            if (pixel != 0) {
                *dst = bSemi ? GPU_Blend(pixel, *dst) : pixel;
            }
            dst += xStep;
            u += uStep;
        }
        v += vStep;
    }
}

static void GPU_DrawPolyFT4(POLY_FT4 *prim, int bSemi, int nColours, TexelFunc *getTexel, TexSpanFunc *drawSpan)
{
    nDrawW = abs(prim->x3 - prim->x0);
    nDrawH = abs(prim->y3 - prim->y0);
    if (nDrawW > 0 && nDrawH > 0 && prim->x2 == prim->x0 && prim->x1 == prim->x3 && prim->y1 == prim->y0 &&
        prim->y2 == prim->y3) {
        GPU_DrawUprightQuad(prim, bSemi, nColours, getTexel);
    }
    else {
        GPU_DrawQuadRows(prim, bSemi, nColours, drawSpan);
    }
}

/* One row of a quad: x from/to and u/v from/to in 16.16. Clipped to clipRect */
static void GPU_DrawTexSpan(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi, TexelFunc *getTexel)
{
    ushort *dst;
    ushort pixel;
    int uStep;
    int vStep;
    int width;
    int x0;
    int x1;
    int n;

    x0 = FIXED_INT(xFrom);
    x1 = FIXED_INT(xTo);
    width = FIXED_INT(xTo - xFrom);
    if (x1 <= clipRect.cr_x0 || x0 >= clipRect.cr_x1 || width == 0) {
        return;
    }
    uStep = (uTo - u) / width;
    vStep = (vTo - v) / width;
    if (x0 < clipRect.cr_x0) {
        /* Starts left of the clip area: move u and v along */
        u += (clipRect.cr_x0 - x0) * uStep;
        v += (clipRect.cr_x0 - x0) * vStep;
        width -= clipRect.cr_x0 - x0;
        x0 = clipRect.cr_x0;
    }
    if (x1 >= clipRect.cr_x1) {
        /* Cut off on the right */
        width -= x1 - clipRect.cr_x1 + 1;
    }
    dst = pVram + FIXED_INT(y) * VRAM_WIDTH + x0;
    /* Both ends are drawn */
    for (n = 0; n <= width; n++) {
        pixel = getTexel(FIXED_INT(u), FIXED_INT(v));
        if (pixel != 0) {
            dst[n] = bSemi ? GPU_Blend(pixel, dst[n]) : pixel;
        }
        u += uStep;
        v += vStep;
    }
}

/* 0x446890
   Software POLY_FT4 rasterizer, 8-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_8bpp */
void GPU_DrawPolyFT4_8bpp(POLY_FT4 *prim, int bSemi)
{
    GPU_DrawPolyFT4(prim, bSemi, 256, GPU_GetTexel8bpp, GPU_DrawTexSpan_8bpp);
}

/* 0x447680
   One scanline of a rotated/scaled POLY_FT4 (8-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_8bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    GPU_DrawTexSpan(xFrom, xTo, u, v, uTo, vTo, y, bSemi, GPU_GetTexel8bpp);
}

/* 0x447850
   Software POLY_FT4 rasterizer, 16-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_16bpp */
void GPU_DrawPolyFT4_16bpp(POLY_FT4 *prim, int bSemi)
{
    GPU_DrawPolyFT4(prim, bSemi, 0, GPU_GetTexel16bpp, GPU_DrawTexSpan_16bpp);
}

/* 0x448560
   One scanline of a rotated/scaled POLY_FT4 (16-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_16bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    GPU_DrawTexSpan(xFrom, xTo, u, v, uTo, vTo, y, bSemi, GPU_GetTexel16bpp);
}

/* 0x448710
   Software POLY_FT4 rasterizer, 4-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_4bpp */
void GPU_DrawPolyFT4_4bpp(POLY_FT4 *prim, int bSemi)
{
    GPU_DrawPolyFT4(prim, bSemi, 16, GPU_GetTexel4bpp, GPU_DrawTexSpan_4bpp);
}

/* 0x449500
   One scanline of a rotated/scaled POLY_FT4 (4-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_4bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    GPU_DrawTexSpan(xFrom, xTo, u, v, uTo, vTo, y, bSemi, GPU_GetTexel4bpp);
}
