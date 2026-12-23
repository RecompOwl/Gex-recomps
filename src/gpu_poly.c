#include "gex.h"

/* 0x446890
   Software POLY_FT4 rasterizer, 8-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_8bpp */
void GPU_DrawPolyFT4_8bpp(POLY_FT4 *prim, int bSemi)
{
    uint widthSigned;
    uint heightSigned;
    int uStep;
    uint vStep;
    ushort *clut;
    uint pixel;
    uint nextB0;
    uint nextA3;
    uint nextA4;
    uint nextA5;
    uint nextB1;
    uint nextB2;
    uint nextB3;
    uint nextB4;
    uint endB;
    uint nextA6;
    uint nextA7;
    uint nextA8;
    uint nextA9;
    uint nextA10;
    uint iB;
    uint nextB5;
    uint nextB6;
    uint nextB7;
    uint nextB8;
    uint nextB9;
    uint signW;
    uint signH;
    int cut;
    uint nextA2;
    int clipU;
    uint nextA0;
    uint nextA1;
    uint spanY;
    int clipV;
    byte *src2;
    uint iA;
    uint *dst2;
    ushort *dst;
    bool uCarry2;
    bool vCarry2;
    bool uCarry;
    bool vCarry;
    QuadVertex corners [4];
    int xStepA;
    int uStepA;
    int vStepA;
    int xStepB;
    int uStepB;
    int vStepB;
    uint uStart;
    int uA;
    uint vA;
    int uB;
    uint vB;
    int xA;
    int xB;
    int offsetA;
    int offsetB;
    int rowsB;
    int rowsA;
    int rightU;
    uint leftV;
    int minY;
    int leftX;
    int n;
    int n2;
    int rightX;
    int xStep;
    int xStep2;
    byte *src;
    uint uEnd;
    uint vEnd;
    int leftU;
    int newW2;
    int newW;
    int newH;
    byte texel;
    byte texel2;
    uint rightV;
    int yA;
    int yA2;

    clipU = 0;
    clipV = 0;
    widthSigned = (int)prim->x3 - (int)prim->x0;
    signW = (int)widthSigned >> 0x1f;
    nDrawW = (widthSigned ^ signW) - signW;
    heightSigned = (int)prim->y3 - (int)prim->y0;
    signH = (int)heightSigned >> 0x1f;
    nDrawH = (heightSigned ^ signH) - signH;
    /* Not an upright rectangle: draw it row by row between two edges */
    if (((((nDrawW < 1) || (nDrawH < 1)) || (prim->x2 != prim->x0)) || ((prim->x1 != prim->x3 || (prim->y1 != prim->y0)))) || (prim->y2 != prim->y3)) {
        corners[0].qv_y = (int)prim->y0;
        corners[0].qv_x = (int)prim->x0;
        corners[1].qv_x = (int)prim->x1;
        corners[1].qv_y = (int)prim->y1;
        corners[0].qv_u = (uint)prim->u0;
        corners[0].qv_v = (uint)prim->v0;
        if (prim->u1 == 0) {
            /* u and v are bytes: 0 on the right or bottom side means 256 */
            corners[1].qv_u = 0x100;
        }
        else {
            corners[1].qv_u = (uint)prim->u1;
        }
        corners[2].qv_y = (int)prim->y2;
        corners[2].qv_x = (int)prim->x2;
        corners[1].qv_v = (uint)prim->v1;
        corners[2].qv_u = (uint)prim->u2;
        if (prim->v2 == 0) {
            corners[2].qv_v = 0x100;
        }
        else {
            corners[2].qv_v = (uint)prim->v2;
        }
        corners[3].qv_x = (int)prim->x3;
        corners[3].qv_y = (int)prim->y3;
        if (prim->u3 == 0) {
            corners[3].qv_u = 0x100;
        }
        else {
            corners[3].qv_u = (uint)prim->u3;
        }
        if (prim->v3 == 0) {
            corners[3].qv_v = 0x100;
        }
        else {
            corners[3].qv_v = (uint)prim->v3;
        }
        /* Topmost corner */
        minY = corners[0].qv_y;
        if (corners[1].qv_y < corners[0].qv_y) {
            minY = corners[1].qv_y;
        }
        iB = (uint)(corners[1].qv_y < corners[0].qv_y);
        if (corners[2].qv_y < minY) {
            iB = 2;
            minY = corners[2].qv_y;
        }
        if (prim->y3 < minY) {
            iB = 3;
        }
        if (iB == 0) {
            /* Edge A goes through the corners 0, 1, 3, 2 .. */
            nextA0 = 1;
        }
        else {
            nextA0 = 3;
            if (iB != 1) {
                nextA0 = -(uint)(iB == 3) & 2;
            }
        }
        iA = iB;
        if (corners[nextA0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iA = 1;
            }
            else if (iB == 1) {
                iA = 3;
            }
            else {
                iA = -(uint)(iB == 3) & 2;
            }
        }
        if (iB == 0) {
            /* Edge B goes the other way: 0, 2, 3, 1 .. */
            nextB0 = 2;
        }
        else {
            nextB0 = 3;
            if (iB != 2) {
                nextB0 = (uint)(iB == 3);
            }
        }
        if (corners[nextB0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iB = 2;
            }
            else if (iB == 2) {
                iB = 3;
            }
            else {
                iB = (uint)(iB == 3);
            }
        }
        if (iA == 0) {
            nextA1 = 1;
        }
        else {
            nextA1 = 3;
            if (iA != 1) {
                nextA1 = -(uint)(iA == 3) & 2;
            }
        }
        yA = corners[iA].qv_y;
        if (corners[nextA1].qv_y == yA) {
            return;
        }
        spanY = yA << 0x10;
        xA = corners[iA].qv_x << 0x10;
        uA = corners[iA].qv_u << 0x10;
        vA = corners[iA].qv_v << 0x10;
        if (iA == 0) {
            nextA2 = 1;
        }
        else {
            nextA2 = 3;
            if (iA != 1) {
                nextA2 = -(uint)(iA == 3) & 2;
            }
        }
        rowsA = corners[nextA2].qv_y - yA;
        if (iA == 0) {
            nextA3 = 1;
        }
        else {
            nextA3 = 3;
            if (iA != 1) {
                nextA3 = -(uint)(iA == 3) & 2;
            }
        }
        /* Change per row, 16.16 */
        xStepA = ((corners[nextA3].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA4 = 1;
        }
        else {
            nextA4 = 3;
            if (iA != 1) {
                nextA4 = -(uint)(iA == 3) & 2;
            }
        }
        uStepA = ((corners[nextA4].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA5 = 1;
        }
        else {
            nextA5 = 3;
            if (iA != 1) {
                nextA5 = -(uint)(iA == 3) & 2;
            }
        }
        vStepA = ((corners[nextA5].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
        xB = corners[iB].qv_x << 0x10;
        uB = corners[iB].qv_u << 0x10;
        vB = corners[iB].qv_v << 0x10;
        if (iB == 0) {
            nextB1 = 2;
        }
        else {
            nextB1 = 3;
            if (iB != 2) {
                nextB1 = (uint)(iB == 3);
            }
        }
        rowsB = corners[nextB1].qv_y - corners[iB].qv_y;
        if (iB == 0) {
            nextB2 = 2;
        }
        else {
            nextB2 = 3;
            if (iB != 2) {
                nextB2 = (uint)(iB == 3);
            }
        }
        xStepB = ((corners[nextB2].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB3 = 2;
        }
        else {
            nextB3 = 3;
            if (iB != 2) {
                nextB3 = (uint)(iB == 3);
            }
        }
        uStepB = ((corners[nextB3].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB4 = 2;
        }
        else {
            nextB4 = 3;
            if (iB != 2) {
                nextB4 = (uint)(iB == 3);
            }
        }
        vStepB = ((corners[nextB4].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
        pDrawClut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x100);
        do {
            if (iB == 0) {
                endB = 2;
            }
            else {
                endB = 3;
                if (iB != 2) {
                    endB = (uint)(iB == 3);
                }
            }
            /* A has reached the corner B ends at: done */
            if (iA == endB) {
                return;
            }
            /* Edge A is used up: take the next one */
            if (rowsA == 0) {
LAB_004473b8:
                if (iA == 0) {
                    iA = 1;
                }
                else if (iA == 1) {
                    iA = 3;
                }
                else {
                    iA = -(uint)(iA == 3) & 2;
                }
                if (iA == 0) {
                    nextA6 = 1;
                }
                else {
                    nextA6 = 3;
                    if (iA != 1) {
                        nextA6 = -(uint)(iA == 3) & 2;
                    }
                }
                yA2 = corners[iA].qv_y;
                if (corners[nextA6].qv_y == yA2) {
                    return;
                }
                xA = corners[iA].qv_x << 0x10;
                spanY = yA2 << 0x10;
                uA = corners[iA].qv_u << 0x10;
                vA = corners[iA].qv_v << 0x10;
                if (iA == 0) {
                    nextA7 = 1;
                }
                else {
                    nextA7 = 3;
                    if (iA != 1) {
                        nextA7 = -(uint)(iA == 3) & 2;
                    }
                }
                rowsA = corners[nextA7].qv_y - yA2;
                if (iA == 0) {
                    nextA8 = 1;
                }
                else {
                    nextA8 = 3;
                    if (iA != 1) {
                        nextA8 = -(uint)(iA == 3) & 2;
                    }
                }
                xStepA = ((corners[nextA8].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA9 = 1;
                }
                else {
                    nextA9 = 3;
                    if (iA != 1) {
                        nextA9 = -(uint)(iA == 3) & 2;
                    }
                }
                uStepA = ((corners[nextA9].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA10 = 1;
                }
                else {
                    nextA10 = 3;
                    if (iA != 1) {
                        nextA10 = -(uint)(iA == 3) & 2;
                    }
                }
                vStepA = ((corners[nextA10].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
            }
            else {
                do {
                    if (rowsB == 0) break;
                    if ((clipRect.cr_y0 <= (int)spanY >> 0x10) && ((int)spanY >> 0x10 < clipRect.cr_y1)) {
                        /* Always draw from left to right */
                        if (xB < xA) {
                            leftX = xB;
                            rightX = xA;
                            leftU = uB;
                            leftV = vB;
                            rightU = uA;
                            rightV = vA;
                        }
                        else {
                            leftX = xA;
                            rightX = xB;
                            leftU = uA;
                            leftV = vA;
                            rightU = uB;
                            rightV = vB;
                        }
                        GPU_DrawTexSpan_8bpp(leftX,rightX,leftU,leftV,rightU,rightV,spanY,bSemi);
                    }
                    xA += xStepA;
                    spanY += 0x10000;
                    xB += xStepB;
                    uA += uStepA;
                    vA += vStepA;
                    uB += uStepB;
                    rowsB--;
                    vB += vStepB;
                    rowsA--;
                } while (rowsA != 0);
                if (rowsA == 0) goto LAB_004473b8;
            }
            /* Edge B is used up: take the next one */
            if (rowsB == 0) {
                if (iB == 0) {
                    iB = 2;
                }
                else if (iB == 2) {
                    iB = 3;
                }
                else {
                    iB = (uint)(iB == 3);
                }
                if (iB == 0) {
                    nextB5 = 2;
                }
                else {
                    nextB5 = 3;
                    if (iB != 2) {
                        nextB5 = (uint)(iB == 3);
                    }
                }
                if (corners[nextB5].qv_y == corners[iB].qv_y) {
                    return;
                }
                xB = corners[iB].qv_x << 0x10;
                uB = corners[iB].qv_u << 0x10;
                vB = corners[iB].qv_v << 0x10;
                if (iB == 0) {
                    nextB6 = 2;
                }
                else {
                    nextB6 = 3;
                    if (iB != 2) {
                        nextB6 = (uint)(iB == 3);
                    }
                }
                rowsB = corners[nextB6].qv_y - corners[iB].qv_y;
                if (iB == 0) {
                    nextB7 = 2;
                }
                else {
                    nextB7 = 3;
                    if (iB != 2) {
                        nextB7 = (uint)(iB == 3);
                    }
                }
                xStepB = ((corners[nextB7].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB8 = 2;
                }
                else {
                    nextB8 = 3;
                    if (iB != 2) {
                        nextB8 = (uint)(iB == 3);
                    }
                }
                uStepB = ((corners[nextB8].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB9 = 2;
                }
                else {
                    nextB9 = 3;
                    if (iB != 2) {
                        nextB9 = (uint)(iB == 3);
                    }
                }
                vStepB = ((corners[nextB9].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
            }
            if (iB == iA) {
                return;
            }
        } while (true);
    }
    /* Upright rectangle: copy it directly, scaled and maybe mirrored */
    uEnd = 0x100;
    if (prim->u3 != 0) {
        uEnd = (uint)prim->u3;
    }
    iDrawU = (int)prim->u0;
    uStep = (int)((uEnd - iDrawU) * 0x10000) / nDrawW;
    vEnd = 0x100;
    if (prim->v3 != 0) {
        vEnd = (uint)prim->v3;
    }
    vStep = (int)((vEnd - prim->v0) * 0x10000) / nDrawH;
    if (prim->x3 < prim->x0) {
        /* Mirrored left to right: start on the right, 2 bytes back per pixel */
        iDrawU++;
        iDrawX = (int)prim->x3;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            cut = iDrawX - clipRect.cr_x0;
            iDrawX = clipRect.cr_x0;
            nDrawW += cut;
            newW = clipRect.cr_w;
            if (clipRect.cr_w < nDrawW) {
LAB_004469f5:
                nDrawW = newW;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            clipU = (iDrawX - clipRect.cr_x1) + nDrawW;
            newW = nDrawW - clipU;
            goto LAB_004469f5;
        }
        iDrawXStep = -2;
        iDrawX = iDrawX + nDrawW + -1;
    }
    else {
        iDrawX = (int)prim->x0;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            clipU = clipRect.cr_x0 - iDrawX;
            iDrawX += clipU;
            nDrawW -= clipU;
            newW2 = clipRect.cr_w;
            if (clipRect.cr_w < nDrawW) {
LAB_00446aa3:
                nDrawW = newW2;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            newW2 = clipRect.cr_x1 - iDrawX;
            goto LAB_00446aa3;
        }
        iDrawXStep = 2;
    }
    /* Mirrored top to bottom: start with the bottom row */
    if (prim->y3 < prim->y0) {
        iDrawV = prim->v0 + 1;
        iDrawY = (int)prim->y3;
        if (clipRect.cr_y1 <= iDrawY) {
            return;
        }
        if (iDrawY < clipRect.cr_y0) {
            if (iDrawY + nDrawH <= clipRect.cr_y0) {
                return;
            }
            nDrawH += (iDrawY - clipRect.cr_y0);
            iDrawY = clipRect.cr_y0;
            if (clipRect.cr_h < nDrawH) {
                nDrawH = clipRect.cr_h;
            }
        }
        else if (clipRect.cr_y1 < iDrawY + nDrawH) {
            clipV = (iDrawY - clipRect.cr_y1) + nDrawH;
            nDrawH -= clipV;
        }
        iDrawDstSkip = -0x800;
        iDrawY = iDrawY + nDrawH + -1;
        goto LAB_00446c30;
    }
    iDrawV = (int)prim->v0;
    iDrawY = (int)prim->y0;
    if (clipRect.cr_y1 <= iDrawY) {
        return;
    }
    if (iDrawY < clipRect.cr_y0) {
        if (nDrawH + iDrawY <= clipRect.cr_y0) {
            return;
        }
        clipV = clipRect.cr_y0 - iDrawY;
        nDrawH -= clipV;
        iDrawY += clipV;
        newH = clipRect.cr_h;
        if (clipRect.cr_h < nDrawH) {
LAB_00446c20:
            nDrawH = newH;
        }
    }
    else if (clipRect.cr_y1 < iDrawY + nDrawH) {
        newH = clipRect.cr_y1 - iDrawY;
        goto LAB_00446c20;
    }
    iDrawDstSkip = 0x800;
LAB_00446c30:
    iDrawDstSkip -= iDrawXStep * nDrawW;
    /* Texture step: whole texels + 16-bit fraction */
    uTexUStepFrac = uStep << 0x10;
    iTexUStep = uStep >> 0x10;
    uTexVStepFrac = vStep << 0x10;
    iTexVStep = (int)(vStep & 0xffff001f) >> 5;
    uTexUStartFrac = clipU * uStep * 0x10000;
    pTexRow = (byte *)((int)pTexPage + (clipU * uStep + iDrawU * 0x10000 >> 0x10) + ((int)(clipV * vStep + iDrawV * 0x10000 & 0xffff001f) >> 5));
    uTexVFrac = clipV * vStep * 0x10000;
    pDrawDst = pVram + iDrawY * 0x400 + iDrawX;
    uTexUFrac = uTexUStartFrac;
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x100);
    pDrawClut = clut;
    if (bSemi == 0) {
        n = nDrawW;
        src = pTexRow;
        dst = pDrawDst;
        do {
            do {
                xStep = iDrawXStep;
                texel = *src;
                /* Fraction overflowed: one texel further */
                uCarry = CARRY4(uTexUFrac,uTexUStepFrac);
                uTexUFrac += uTexUStepFrac;
                src = src + (uint)uCarry + iTexUStep;
                if (*(int *)(clut + (texel - 1)) >> 0x10 != 0) {
                    *dst = (ushort)((uint)*(int *)(clut + (texel - 1)) >> 0x10);
                }
                dst = (ushort *)((int)dst + xStep);
                n--;
            } while (n != 0);
            /* Fraction overflowed: one texture row further */
            vCarry = CARRY4(uTexVFrac,uTexVStepFrac);
            uTexVFrac += uTexVStepFrac;
            uTexUFrac = uTexUStartFrac;
            src = pTexRow + aiRowCarry[!vCarry] + iTexVStep;
            dst = (ushort *)((int)dst + iDrawDstSkip);
            pTexRow = src;
            nDrawH--;
            n = nDrawW;
        } while (nDrawH != 0);
        return;
    }
    n2 = nDrawW;
    src2 = pTexRow;
    dst2 = (uint *)pDrawDst;
    do {
        do {
            xStep2 = iDrawXStep;
            texel2 = *src2;
            uCarry2 = CARRY4(uTexUFrac,uTexUStepFrac);
            uTexUFrac += uTexUStepFrac;
            src2 = src2 + (uint)uCarry2 + iTexUStep;
            /* Bit 15 set: half and half with the background */
            pixel = *(int *)(clut + (texel2 - 1)) >> 0x10;
            if (pixel != 0) {
                if ((int)pixel < 0) {
                    pixel = (pixel >> 1 & 0x3def) + ((*dst2 & 0x7bde) >> 1);
                }
                *(ushort *)dst2 = (ushort)pixel;
            }
            dst2 = (uint *)((int)dst2 + xStep2);
            n2--;
        } while (n2 != 0);
        vCarry2 = CARRY4(uTexVFrac,uTexVStepFrac);
        uTexVFrac += uTexVStepFrac;
        uTexUFrac = uTexUStartFrac;
        src2 = pTexRow + aiRowCarry[!vCarry2] + iTexVStep;
        dst2 = (uint *)((int)dst2 + iDrawDstSkip);
        pTexRow = src2;
        nDrawH--;
        n2 = nDrawW;
    } while (nDrawH != 0);
}

/* 0x447680
   One scanline of a rotated/scaled POLY_FT4 (8-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_8bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    int x1;
    int uStep;
    int vStep;
    int x0;
    int width;
    int n2;
    int n;
    int offset;
    ushort pixel;
    ushort pixel2;

    x1 = xTo >> 0x10;
    if (clipRect.cr_x0 < x1) {
        x0 = xFrom >> 0x10;
        if ((x0 < clipRect.cr_x1) && (width = xTo - xFrom >> 0x10, width != 0)) {
            uStep = (uTo - u) / width;
            vStep = (vTo - v) / width;
            /* Starts left of the clip area: move u and v along */
            if (x0 < clipRect.cr_x0) {
                u += (clipRect.cr_x0 - x0) * uStep;
                v += (clipRect.cr_x0 - x0) * vStep;
                width = (width - clipRect.cr_x0) + x0;
                offset = ((int)(y & 0xffff001fU) >> 5) + clipRect.cr_x0 * 2;
            }
            else {
                offset = ((int)(y & 0xffff001fU) >> 5) + x0 * 2;
            }
            pDrawDst = (ushort *)(offset + (int)pVram);
            /* Cut off on the right */
            if (clipRect.cr_x1 + -1 < x1) {
                width = width + (clipRect.cr_x1 - x1) + -1;
            }
            /* Opaque, colour 0 = transparent */
            if (bSemi == 0) {
                /* Both ends are drawn */
                n = width + 1;
                if (0 < n) {
                    do {
                        pixel = pDrawClut[*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x10) + (int)pTexPage) ];
                        if (pixel != 0) {
                            *pDrawDst = pixel;
                        }
                        pDrawDst++;
                        u += uStep;
                        v += vStep;
                        n--;
                    } while (n != 0);
                }
            }
            else {
                n2 = width + 1;
                if (0 < n2) {
                    do {
                        pixel2 = pDrawClut[*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x10) + (int)pTexPage )];
                        if (pixel2 != 0) {
                            /* Bit 15 set: half and half with the background */
                            if (pixel2 < 0x8000) {
                                *pDrawDst = pixel2;
                            }
                            else {
                                *pDrawDst = ((*pDrawDst & 0x7bde) >> 1) + ((pixel2 & 0x7bde) >> 1);
                            }
                        }
                        pDrawDst++;
                        u += uStep;
                        v += vStep;
                        n2--;
                    } while (n2 != 0);
                    return;
                }
            }
        }
    }
}

/* 0x447850
   Software POLY_FT4 rasterizer, 16-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_16bpp */
void GPU_DrawPolyFT4_16bpp(POLY_FT4 *prim, int bSemi)
{
    uint widthSigned;
    uint heightSigned;
    uint uEnd;
    int uStep;
    uint vStep;
    uint pixel;
    uint nextA1;
    uint nextA2;
    uint nextA3;
    uint nextA4;
    uint nextA5;
    uint nextB1;
    uint nextB2;
    uint nextB3;
    uint nextB4;
    uint endB;
    uint nextA6;
    uint nextA7;
    uint nextA8;
    uint nextA9;
    uint nextA10;
    uint iB;
    uint nextB5;
    uint nextB6;
    uint nextB7;
    uint nextB8;
    uint nextB9;
    int clipU;
    byte *src;
    uint nextA0;
    uint nextB0;
    uint signW;
    uint signH;
    int cutV;
    int rowStep;
    int cut;
    uint spanY;
    uint iA;
    int clipV;
    uint *dst2;
    bool uCarry2;
    bool vCarry2;
    bool uCarry;
    bool vCarry;
    QuadVertex corners [4];
    int xStepA;
    int uStepA;
    int vStepA;
    int xStepB;
    int uStepB;
    int vStepB;
    int uA;
    uint vA;
    int uB;
    uint vB;
    int xA;
    int xB;
    int rowsB;
    int rowsA;
    int *pTexel;
    uint vEnd;
    int leftU;
    int xStep;
    int xStep2;
    uint leftV;
    int rightX;
    int n;
    int n2;
    uint rightV;
    int minY;
    int leftX;
    int rightU;
    int newW;
    int newH;
    int yA;
    int yA2;
    int *pTexel2;

    clipU = 0;
    clipV = 0;
    widthSigned = (int)prim->x3 - (int)prim->x0;
    signW = (int)widthSigned >> 0x1f;
    nDrawW = (widthSigned ^ signW) - signW;
    heightSigned = (int)prim->y3 - (int)prim->y0;
    signH = (int)heightSigned >> 0x1f;
    nDrawH = (heightSigned ^ signH) - signH;
    /* Not an upright rectangle: draw it row by row between two edges */
    if (((((nDrawW < 1) || (nDrawH < 1)) || (prim->x2 != prim->x0)) || ((prim->x1 != prim->x3 || (prim->y1 != prim->y0)))) || (prim->y2 != prim->y3)) {
        corners[0].qv_y = (int)prim->y0;
        corners[0].qv_x = (int)prim->x0;
        corners[1].qv_x = (int)prim->x1;
        corners[1].qv_y = (int)prim->y1;
        corners[0].qv_u = (uint)prim->u0;
        corners[0].qv_v = (uint)prim->v0;
        if (prim->u1 == 0) {
            /* u and v are bytes: 0 on the right or bottom side means 256 */
            corners[1].qv_u = 0x100;
        }
        else {
            corners[1].qv_u = (uint)prim->u1;
        }
        corners[2].qv_y = (int)prim->y2;
        corners[2].qv_x = (int)prim->x2;
        corners[1].qv_v = (uint)prim->v1;
        corners[2].qv_u = (uint)prim->u2;
        if (prim->v2 == 0) {
            corners[2].qv_v = 0x100;
        }
        else {
            corners[2].qv_v = (uint)prim->v2;
        }
        corners[3].qv_x = (int)prim->x3;
        corners[3].qv_y = (int)prim->y3;
        if (prim->u3 == 0) {
            corners[3].qv_u = 0x100;
        }
        else {
            corners[3].qv_u = (uint)prim->u3;
        }
        if (prim->v3 == 0) {
            corners[3].qv_v = 0x100;
        }
        else {
            corners[3].qv_v = (uint)prim->v3;
        }
        /* Topmost corner */
        minY = corners[0].qv_y;
        if (corners[1].qv_y < corners[0].qv_y) {
            minY = corners[1].qv_y;
        }
        iB = (uint)(corners[1].qv_y < corners[0].qv_y);
        if (corners[2].qv_y < minY) {
            iB = 2;
            minY = corners[2].qv_y;
        }
        if (prim->y3 < minY) {
            iB = 3;
        }
        if (iB == 0) {
            /* Edge A goes through the corners 0, 1, 3, 2 .. */
            nextA0 = 1;
        }
        else {
            nextA0 = 3;
            if (iB != 1) {
                nextA0 = -(uint)(iB == 3) & 2;
            }
        }
        iA = iB;
        if (corners[nextA0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iA = 1;
            }
            else if (iB == 1) {
                iA = 3;
            }
            else {
                iA = -(uint)(iB == 3) & 2;
            }
        }
        if (iB == 0) {
            /* Edge B goes the other way: 0, 2, 3, 1 .. */
            nextB0 = 2;
        }
        else {
            nextB0 = 3;
            if (iB != 2) {
                nextB0 = (uint)(iB == 3);
            }
        }
        if (corners[nextB0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iB = 2;
            }
            else if (iB == 2) {
                iB = 3;
            }
            else {
                iB = (uint)(iB == 3);
            }
        }
        if (iA == 0) {
            nextA1 = 1;
        }
        else {
            nextA1 = 3;
            if (iA != 1) {
                nextA1 = -(uint)(iA == 3) & 2;
            }
        }
        yA = corners[iA].qv_y;
        if (corners[nextA1].qv_y == yA) {
            return;
        }
        xA = corners[iA].qv_x << 0x10;
        spanY = yA << 0x10;
        uA = corners[iA].qv_u << 0x10;
        vA = corners[iA].qv_v << 0x10;
        if (iA == 0) {
            nextA2 = 1;
        }
        else {
            nextA2 = 3;
            if (iA != 1) {
                nextA2 = -(uint)(iA == 3) & 2;
            }
        }
        rowsA = corners[nextA2].qv_y - yA;
        if (iA == 0) {
            nextA3 = 1;
        }
        else {
            nextA3 = 3;
            if (iA != 1) {
                nextA3 = -(uint)(iA == 3) & 2;
            }
        }
        /* Change per row, 16.16 */
        xStepA = ((corners[nextA3].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA4 = 1;
        }
        else {
            nextA4 = 3;
            if (iA != 1) {
                nextA4 = -(uint)(iA == 3) & 2;
            }
        }
        uStepA = ((corners[nextA4].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA5 = 1;
        }
        else {
            nextA5 = 3;
            if (iA != 1) {
                nextA5 = -(uint)(iA == 3) & 2;
            }
        }
        vStepA = ((corners[nextA5].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
        xB = corners[iB].qv_x << 0x10;
        uB = corners[iB].qv_u << 0x10;
        vB = corners[iB].qv_v << 0x10;
        if (iB == 0) {
            nextB1 = 2;
        }
        else {
            nextB1 = 3;
            if (iB != 2) {
                nextB1 = (uint)(iB == 3);
            }
        }
        rowsB = corners[nextB1].qv_y - corners[iB].qv_y;
        if (iB == 0) {
            nextB2 = 2;
        }
        else {
            nextB2 = 3;
            if (iB != 2) {
                nextB2 = (uint)(iB == 3);
            }
        }
        xStepB = ((corners[nextB2].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB3 = 2;
        }
        else {
            nextB3 = 3;
            if (iB != 2) {
                nextB3 = (uint)(iB == 3);
            }
        }
        uStepB = ((corners[nextB3].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB4 = 2;
        }
        else {
            nextB4 = 3;
            if (iB != 2) {
                nextB4 = (uint)(iB == 3);
            }
        }
        vStepB = ((corners[nextB4].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
        do {
            if (iB == 0) {
                endB = 2;
            }
            else {
                endB = 3;
                if (iB != 2) {
                    endB = (uint)(iB == 3);
                }
            }
            /* A has reached the corner B ends at: done */
            if (endB == iA) {
                return;
            }
            /* Edge A is used up: take the next one */
            if (rowsA == 0) {
LAB_004482bd:
                if (iA == 0) {
                    iA = 1;
                }
                else if (iA == 1) {
                    iA = 3;
                }
                else {
                    iA = -(uint)(iA == 3) & 2;
                }
                if (iA == 0) {
                    nextA6 = 1;
                }
                else {
                    nextA6 = 3;
                    if (iA != 1) {
                        nextA6 = -(uint)(iA == 3) & 2;
                    }
                }
                yA2 = corners[iA].qv_y;
                if (corners[nextA6].qv_y == yA2) {
                    return;
                }
                xA = corners[iA].qv_x << 0x10;
                spanY = yA2 << 0x10;
                uA = corners[iA].qv_u << 0x10;
                vA = corners[iA].qv_v << 0x10;
                if (iA == 0) {
                    nextA7 = 1;
                }
                else {
                    nextA7 = 3;
                    if (iA != 1) {
                        nextA7 = -(uint)(iA == 3) & 2;
                    }
                }
                rowsA = corners[nextA7].qv_y - yA2;
                if (iA == 0) {
                    nextA8 = 1;
                }
                else {
                    nextA8 = 3;
                    if (iA != 1) {
                        nextA8 = -(uint)(iA == 3) & 2;
                    }
                }
                xStepA = ((corners[nextA8].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA9 = 1;
                }
                else {
                    nextA9 = 3;
                    if (iA != 1) {
                        nextA9 = -(uint)(iA == 3) & 2;
                    }
                }
                uStepA = ((corners[nextA9].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA10 = 1;
                }
                else {
                    nextA10 = 3;
                    if (iA != 1) {
                        nextA10 = -(uint)(iA == 3) & 2;
                    }
                }
                vStepA = ((corners[nextA10].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
            }
            else {
                do {
                    if (rowsB == 0) break;
                    if ((clipRect.cr_y0 <= (int)spanY >> 0x10) && ((int)spanY >> 0x10 < clipRect.cr_y1)) {
                        /* Always draw from left to right */
                        if (xB < xA) {
                            leftX = xB;
                            rightX = xA;
                            leftU = uB;
                            leftV = vB;
                            rightU = uA;
                            rightV = vA;
                        }
                        else {
                            leftX = xA;
                            rightX = xB;
                            leftU = uA;
                            leftV = vA;
                            rightU = uB;
                            rightV = vB;
                        }
                        GPU_DrawTexSpan_16bpp(leftX,rightX,leftU,leftV,rightU,rightV,spanY,bSemi);
                    }
                    xA += xStepA;
                    spanY += 0x10000;
                    xB += xStepB;
                    uA += uStepA;
                    vA += vStepA;
                    uB += uStepB;
                    rowsB--;
                    vB += vStepB;
                    rowsA--;
                } while (rowsA != 0);
                if (rowsA == 0) goto LAB_004482bd;
            }
            /* Edge B is used up: take the next one */
            if (rowsB == 0) {
                if (iB == 0) {
                    iB = 2;
                }
                else if (iB == 2) {
                    iB = 3;
                }
                else {
                    iB = (uint)(iB == 3);
                }
                if (iB == 0) {
                    nextB5 = 2;
                }
                else {
                    nextB5 = 3;
                    if (iB != 2) {
                        nextB5 = (uint)(iB == 3);
                    }
                }
                if (corners[nextB5].qv_y == corners[iB].qv_y) {
                    return;
                }
                xB = corners[iB].qv_x << 0x10;
                uB = corners[iB].qv_u << 0x10;
                vB = corners[iB].qv_v << 0x10;
                if (iB == 0) {
                    nextB6 = 2;
                }
                else {
                    nextB6 = 3;
                    if (iB != 2) {
                        nextB6 = (uint)(iB == 3);
                    }
                }
                rowsB = corners[nextB6].qv_y - corners[iB].qv_y;
                if (iB == 0) {
                    nextB7 = 2;
                }
                else {
                    nextB7 = 3;
                    if (iB != 2) {
                        nextB7 = (uint)(iB == 3);
                    }
                }
                xStepB = ((corners[nextB7].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB8 = 2;
                }
                else {
                    nextB8 = 3;
                    if (iB != 2) {
                        nextB8 = (uint)(iB == 3);
                    }
                }
                uStepB = ((corners[nextB8].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB9 = 2;
                }
                else {
                    nextB9 = 3;
                    if (iB != 2) {
                        nextB9 = (uint)(iB == 3);
                    }
                }
                vStepB = ((corners[nextB9].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
            }
            if (iB == iA) {
                return;
            }
        } while (true);
    }
    /* Upright rectangle: copy it directly, scaled and maybe mirrored */
    uEnd = 0x100;
    if (prim->u3 != 0) {
        uEnd = (uint)prim->u3;
    }
    iDrawU = (int)prim->u0;
    uStep = (int)((uEnd - iDrawU) * 0x10000) / nDrawW;
    vEnd = 0x100;
    if (prim->v3 != 0) {
        vEnd = (uint)prim->v3;
    }
    vStep = (int)((vEnd - prim->v0) * 0x10000) / nDrawH;
    /* Mirrored left to right: start on the right, 2 bytes back per pixel */
    if (prim->x3 < prim->x0) {
        iDrawU++;
        iDrawX = (int)prim->x1;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            cut = iDrawX - clipRect.cr_x0;
            iDrawX = clipRect.cr_x0;
            nDrawW += cut;
            newW = clipRect.cr_w;
            if (clipRect.cr_w < nDrawW) {
LAB_004479b0:
                nDrawW = newW;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            clipU = (iDrawX - clipRect.cr_x1) + nDrawW;
            newW = nDrawW - clipU;
            goto LAB_004479b0;
        }
        iDrawXStep = -2;
        iDrawX = iDrawX + nDrawW + -1;
    }
    else {
        iDrawX = (int)prim->x0;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            clipU = clipRect.cr_x0 - iDrawX;
            nDrawW -= clipU;
            iDrawX += clipU;
            if (clipRect.cr_w < nDrawW) {
                nDrawW = clipRect.cr_w;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            nDrawW = clipRect.cr_x1 - iDrawX;
        }
        iDrawXStep = 2;
    }
    /* Mirrored top to bottom: start with the bottom row */
    if (prim->y3 < prim->y0) {
        iDrawV = prim->v0 + 1;
        iDrawY = (int)prim->y3;
        if (clipRect.cr_y1 <= iDrawY) {
            return;
        }
        if (iDrawY < clipRect.cr_y0) {
            if (iDrawY + nDrawH <= clipRect.cr_y0) {
                return;
            }
            cutV = iDrawY - clipRect.cr_y0;
            iDrawY = clipRect.cr_y0;
            nDrawH += cutV;
            if (clipRect.cr_h < nDrawH) {
                nDrawH = clipRect.cr_h;
            }
        }
        else if (clipRect.cr_y1 < iDrawY + nDrawH) {
            clipV = (iDrawY - clipRect.cr_y1) + nDrawH;
            nDrawH -= clipV;
        }
        iDrawY = iDrawY + nDrawH + -1;
        rowStep = -0x800;
        goto LAB_00447bdf;
    }
    iDrawV = (int)prim->v0;
    iDrawY = (int)prim->y0;
    if (clipRect.cr_y1 <= iDrawY) {
        return;
    }
    if (iDrawY < clipRect.cr_y0) {
        if (iDrawY + nDrawH <= clipRect.cr_y0) {
            return;
        }
        clipV = clipRect.cr_y0 - iDrawY;
        nDrawH -= clipV;
        iDrawY += clipV;
        newH = clipRect.cr_h;
        if (clipRect.cr_h < nDrawH) {
LAB_00447bd4:
            nDrawH = newH;
        }
    }
    else if (clipRect.cr_y1 < iDrawY + nDrawH) {
        newH = clipRect.cr_y1 - iDrawY;
        goto LAB_00447bd4;
    }
    rowStep = 0x800;
LAB_00447bdf:
    iDrawDstSkip = rowStep - iDrawXStep * nDrawW;
    /* Texture step: whole texels + 16-bit fraction */
    uTexUStepFrac = uStep << 0x10;
    iTexUStep = (uStep >> 0x10) * 2;
    uTexVStepFrac = vStep << 0x10;
    iTexVStep = (int)(vStep & 0xffff001f) >> 5;
    uTexUStartFrac = clipU * uStep * 0x10000;
    src = (byte *)((int)pTexPage + (clipU * uStep + iDrawU * 0x10000 >> 0x10) * 2 + ((int)(clipV * vStep + iDrawV * 0x10000 & 0xffff001f) >> 5));
    uTexVFrac = clipV * vStep * 0x10000;
    dst2 = (uint *)(pVram + iDrawY * 0x400 + iDrawX);
    pTexRow = src;
    pDrawDst = (ushort *)dst2;
    uTexUFrac = uTexUStartFrac;
    if (bSemi == 0) {
        n = nDrawW;
        do {
            do {
                xStep = iDrawXStep;
                pTexel = (int *)(src + -2);
                /* Fraction overflowed: one texel further */
                uCarry = CARRY4(uTexUFrac,uTexUStepFrac);
                uTexUFrac += uTexUStepFrac;
                src = src + (uint)uCarry * 2 + iTexUStep;
                if (*pTexel >> 0x10 != 0) {
                    *(short *)dst2 = (short)((uint)*pTexel >> 0x10);
                }
                dst2 = (uint *)((int)dst2 + xStep);
                n--;
            } while (n != 0);
            /* Fraction overflowed: one texture row further */
            vCarry = CARRY4(uTexVFrac,uTexVStepFrac);
            uTexVFrac += uTexVStepFrac;
            uTexUFrac = uTexUStartFrac;
            src = pTexRow + aiRowCarry[!vCarry] + iTexVStep;
            pTexRow = src;
            dst2 = (uint *)((int)dst2 + iDrawDstSkip);
            nDrawH--;
            n = nDrawW;
        } while (nDrawH != 0);
        return;
    }
    n2 = nDrawW;
    do {
        do {
            xStep2 = iDrawXStep;
            pTexel2 = (int *)(src + -2);
            uCarry2 = CARRY4(uTexUFrac,uTexUStepFrac);
            uTexUFrac += uTexUStepFrac;
            src = src + (uint)uCarry2 * 2 + iTexUStep;
            /* Bit 15 set: half and half with the background */
            pixel = *pTexel2 >> 0x10;
            if (pixel != 0) {
                if ((int)pixel < 0) {
                    pixel = (pixel >> 1 & 0x3def) + ((*dst2 & 0x7bde) >> 1);
                }
                *(ushort *)dst2 = (ushort)pixel;
            }
            dst2 = (uint *)((int)dst2 + xStep2);
            n2--;
        } while (n2 != 0);
        vCarry2 = CARRY4(uTexVFrac,uTexVStepFrac);
        uTexVFrac += uTexVStepFrac;
        uTexUFrac = uTexUStartFrac;
        src = pTexRow + aiRowCarry[!vCarry2] + iTexVStep;
        dst2 = (uint *)((int)dst2 + iDrawDstSkip);
        pTexRow = src;
        nDrawH--;
        n2 = nDrawW;
    } while (nDrawH != 0);
}

/* 0x448560
   One scanline of a rotated/scaled POLY_FT4 (16-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_16bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    int x1;
    int uStep;
    int vStep;
    int x0;
    int width;
    int n2;
    int n;
    ushort pixel;
    ushort pixel2;

    x1 = xTo >> 0x10;
    if (((clipRect.cr_x0 < x1) && (x0 = xFrom >> 0x10, x0 < clipRect.cr_x1)) && (width = xTo - xFrom >> 0x10, width != 0)) {
        uStep = (uTo - u) / width;
        vStep = (vTo - v) / width;
        /* Starts left of the clip area: move u and v along */
        if (x0 < clipRect.cr_x0) {
            u += uStep * (clipRect.cr_x0 - x0);
            v += vStep * (clipRect.cr_x0 - x0);
            width = (width - clipRect.cr_x0) + x0;
            x0 = clipRect.cr_x0;
        }
        else {
        }
        pDrawDst = (ushort *)(((int)(y & 0xffff001fU) >> 5) + x0 * 2 + (int)pVram);
        /* Cut off on the right */
        if (clipRect.cr_x1 + -1 < x1) {
            width = width + (clipRect.cr_x1 - x1) + -1;
        }
        /* Opaque, colour 0 = transparent */
        if (bSemi == 0) {
            /* Both ends are drawn */
            n = width + 1;
            if (0 < n) {
                do {
                    pixel = *(ushort *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x10) * 2 + (int)pTexPage);
                    if (pixel != 0) {
                        *pDrawDst = pixel;
                    }
                    pDrawDst++;
                    u += uStep;
                    v += vStep;
                    n--;
                } while (n != 0);
            }
        }
        else {
            n2 = width + 1;
            if (0 < n2) {
                do {
                    pixel2 = *(ushort *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x10) * 2 + (int)pTexPage);
                    if (pixel2 != 0) {
                        /* Bit 15 set: half and half with the background */
                        if (pixel2 < 0x8000) {
                            *pDrawDst = pixel2;
                        }
                        else {
                            *pDrawDst = ((*pDrawDst & 0x7bde) >> 1) + ((pixel2 & 0x7bde) >> 1);
                        }
                    }
                    pDrawDst++;
                    u += uStep;
                    v += vStep;
                    n2--;
                } while (n2 != 0);
                return;
            }
        }
    }
}

/* 0x448710
   Software POLY_FT4 rasterizer, 4-bit texture: axis-aligned (also mirrored) quads take a fast blit path,
   others are edge-walked into GPU_DrawTexSpan_4bpp */
void GPU_DrawPolyFT4_4bpp(POLY_FT4 *prim, int bSemi)
{
    uint widthSigned;
    uint heightSigned;
    int uStep;
    uint vStep;
    ushort *clut;
    uint pixel;
    uint nextB0;
    uint nextA3;
    uint nextA4;
    uint nextA5;
    uint nextB1;
    uint nextB2;
    uint nextB3;
    uint nextB4;
    uint endB;
    uint nextA6;
    uint nextA7;
    uint nextA8;
    uint nextA9;
    uint nextA10;
    uint iB;
    uint nextB5;
    uint nextB6;
    uint nextB7;
    uint nextB8;
    uint nextB9;
    uint signW;
    uint signH;
    int cut;
    int rowStep;
    uint nextA2;
    int clipU;
    uint nextA0;
    uint nextA1;
    uint spanY;
    int clipV;
    uint src2;
    uint src;
    uint iA;
    uint *dst2;
    ushort *dst;
    bool uCarry2;
    bool vCarry2;
    bool uCarry;
    bool vCarry;
    QuadVertex corners [4];
    int xStepA;
    int uStepA;
    int vStepA;
    int xStepB;
    int uStepB;
    int vStepB;
    uint uStart;
    int uA_2;
    uint uA;
    uint vA;
    uint uB;
    uint vB;
    int xA;
    int xB;
    int rowsB;
    int rowsA;
    uint leftV;
    uint rightU;
    uint leftU;
    int minY;
    int leftX;
    int n;
    int n2;
    int rightX;
    int xStep;
    int xStep2;
    uint uEnd;
    uint vEnd;
    int newW2;
    int newW;
    int newH;
    byte texel;
    byte texel2;
    uint rightV;
    int yA;
    int yA2;

    clipU = 0;
    clipV = 0;
    widthSigned = (int)prim->x3 - (int)prim->x0;
    signW = (int)widthSigned >> 0x1f;
    nDrawW = (widthSigned ^ signW) - signW;
    heightSigned = (int)prim->y3 - (int)prim->y0;
    signH = (int)heightSigned >> 0x1f;
    nDrawH = (heightSigned ^ signH) - signH;
    /* Not an upright rectangle: draw it row by row between two edges */
    if (((((nDrawW < 1) || (nDrawH < 1)) || (prim->x2 != prim->x0)) || ((prim->x1 != prim->x3 || (prim->y1 != prim->y0)))) || (prim->y2 != prim->y3)) {
        corners[0].qv_y = (int)prim->y0;
        corners[0].qv_x = (int)prim->x0;
        corners[1].qv_x = (int)prim->x1;
        corners[1].qv_y = (int)prim->y1;
        corners[0].qv_u = (uint)prim->u0;
        corners[0].qv_v = (uint)prim->v0;
        if (prim->u1 == 0) {
            /* u and v are bytes: 0 on the right or bottom side means 256 */
            corners[1].qv_u = 0x100;
        }
        else {
            corners[1].qv_u = (uint)prim->u1;
        }
        corners[2].qv_y = (int)prim->y2;
        corners[2].qv_x = (int)prim->x2;
        corners[1].qv_v = (uint)prim->v1;
        corners[2].qv_u = (uint)prim->u2;
        if (prim->v2 == 0) {
            corners[2].qv_v = 0x100;
        }
        else {
            corners[2].qv_v = (uint)prim->v2;
        }
        corners[3].qv_x = (int)prim->x3;
        corners[3].qv_y = (int)prim->y3;
        if (prim->u3 == 0) {
            corners[3].qv_u = 0x100;
        }
        else {
            corners[3].qv_u = (uint)prim->u3;
        }
        if (prim->v3 == 0) {
            corners[3].qv_v = 0x100;
        }
        else {
            corners[3].qv_v = (uint)prim->v3;
        }
        /* Topmost corner */
        minY = corners[0].qv_y;
        if (corners[1].qv_y < corners[0].qv_y) {
            minY = corners[1].qv_y;
        }
        iB = (uint)(corners[1].qv_y < corners[0].qv_y);
        if (corners[2].qv_y < minY) {
            iB = 2;
            minY = corners[2].qv_y;
        }
        if (prim->y3 < minY) {
            iB = 3;
        }
        if (iB == 0) {
            /* Edge A goes through the corners 0, 1, 3, 2 .. */
            nextA0 = 1;
        }
        else {
            nextA0 = 3;
            if (iB != 1) {
                nextA0 = -(uint)(iB == 3) & 2;
            }
        }
        iA = iB;
        if (corners[nextA0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iA = 1;
            }
            else if (iB == 1) {
                iA = 3;
            }
            else {
                iA = -(uint)(iB == 3) & 2;
            }
        }
        if (iB == 0) {
            /* Edge B goes the other way: 0, 2, 3, 1 .. */
            nextB0 = 2;
        }
        else {
            nextB0 = 3;
            if (iB != 2) {
                nextB0 = (uint)(iB == 3);
            }
        }
        if (corners[nextB0].qv_y == corners[iB].qv_y) {
            if (iB == 0) {
                iB = 2;
            }
            else if (iB == 2) {
                iB = 3;
            }
            else {
                iB = (uint)(iB == 3);
            }
        }
        if (iA == 0) {
            nextA1 = 1;
        }
        else {
            nextA1 = 3;
            if (iA != 1) {
                nextA1 = -(uint)(iA == 3) & 2;
            }
        }
        yA = corners[iA].qv_y;
        if (corners[nextA1].qv_y == yA) {
            return;
        }
        spanY = yA << 0x10;
        xA = corners[iA].qv_x << 0x10;
        uA = corners[iA].qv_u << 0x10;
        vA = corners[iA].qv_v << 0x10;
        if (iA == 0) {
            nextA2 = 1;
        }
        else {
            nextA2 = 3;
            if (iA != 1) {
                nextA2 = -(uint)(iA == 3) & 2;
            }
        }
        rowsA = corners[nextA2].qv_y - yA;
        if (iA == 0) {
            nextA3 = 1;
        }
        else {
            nextA3 = 3;
            if (iA != 1) {
                nextA3 = -(uint)(iA == 3) & 2;
            }
        }
        /* Change per row, 16.16 */
        xStepA = ((corners[nextA3].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA4 = 1;
        }
        else {
            nextA4 = 3;
            if (iA != 1) {
                nextA4 = -(uint)(iA == 3) & 2;
            }
        }
        uStepA = ((corners[nextA4].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
        if (iA == 0) {
            nextA5 = 1;
        }
        else {
            nextA5 = 3;
            if (iA != 1) {
                nextA5 = -(uint)(iA == 3) & 2;
            }
        }
        vStepA = ((corners[nextA5].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
        xB = corners[iB].qv_x << 0x10;
        uB = corners[iB].qv_u << 0x10;
        vB = corners[iB].qv_v << 0x10;
        if (iB == 0) {
            nextB1 = 2;
        }
        else {
            nextB1 = 3;
            if (iB != 2) {
                nextB1 = (uint)(iB == 3);
            }
        }
        rowsB = corners[nextB1].qv_y - corners[iB].qv_y;
        if (iB == 0) {
            nextB2 = 2;
        }
        else {
            nextB2 = 3;
            if (iB != 2) {
                nextB2 = (uint)(iB == 3);
            }
        }
        xStepB = ((corners[nextB2].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB3 = 2;
        }
        else {
            nextB3 = 3;
            if (iB != 2) {
                nextB3 = (uint)(iB == 3);
            }
        }
        uStepB = ((corners[nextB3].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
        if (iB == 0) {
            nextB4 = 2;
        }
        else {
            nextB4 = 3;
            if (iB != 2) {
                nextB4 = (uint)(iB == 3);
            }
        }
        vStepB = ((corners[nextB4].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
        pDrawClut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x10);
        do {
            if (iB == 0) {
                endB = 2;
            }
            else {
                endB = 3;
                if (iB != 2) {
                    endB = (uint)(iB == 3);
                }
            }
            /* A has reached the corner B ends at: done */
            if (iA == endB) {
                return;
            }
            /* Edge A is used up: take the next one */
            if (rowsA == 0) {
LAB_00449232:
                if (iA == 0) {
                    iA = 1;
                }
                else if (iA == 1) {
                    iA = 3;
                }
                else {
                    iA = -(uint)(iA == 3) & 2;
                }
                if (iA == 0) {
                    nextA6 = 1;
                }
                else {
                    nextA6 = 3;
                    if (iA != 1) {
                        nextA6 = -(uint)(iA == 3) & 2;
                    }
                }
                yA2 = corners[iA].qv_y;
                if (corners[nextA6].qv_y == yA2) {
                    return;
                }
                xA = corners[iA].qv_x << 0x10;
                spanY = yA2 << 0x10;
                uA = corners[iA].qv_u << 0x10;
                vA = corners[iA].qv_v << 0x10;
                if (iA == 0) {
                    nextA7 = 1;
                }
                else {
                    nextA7 = 3;
                    if (iA != 1) {
                        nextA7 = -(uint)(iA == 3) & 2;
                    }
                }
                rowsA = corners[nextA7].qv_y - yA2;
                if (iA == 0) {
                    nextA8 = 1;
                }
                else {
                    nextA8 = 3;
                    if (iA != 1) {
                        nextA8 = -(uint)(iA == 3) & 2;
                    }
                }
                xStepA = ((corners[nextA8].qv_x - corners[iA].qv_x) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA9 = 1;
                }
                else {
                    nextA9 = 3;
                    if (iA != 1) {
                        nextA9 = -(uint)(iA == 3) & 2;
                    }
                }
                uStepA = ((corners[nextA9].qv_u - corners[iA].qv_u) * 0x10000) / rowsA;
                if (iA == 0) {
                    nextA10 = 1;
                }
                else {
                    nextA10 = 3;
                    if (iA != 1) {
                        nextA10 = -(uint)(iA == 3) & 2;
                    }
                }
                vStepA = ((corners[nextA10].qv_v - corners[iA].qv_v) * 0x10000) / rowsA;
            }
            else {
                do {
                    if (rowsB == 0) break;
                    if ((clipRect.cr_y0 <= (int)spanY >> 0x10) && ((int)spanY >> 0x10 < clipRect.cr_y1)) {
                        /* Always draw from left to right */
                        if (xB < xA) {
                            leftX = xB;
                            rightX = xA;
                            leftU = uB;
                            leftV = vB;
                            rightU = uA;
                            rightV = vA;
                        }
                        else {
                            leftX = xA;
                            rightX = xB;
                            leftU = uA;
                            leftV = vA;
                            rightU = uB;
                            rightV = vB;
                        }
                        GPU_DrawTexSpan_4bpp(leftX,rightX,leftU,leftV,rightU,rightV,spanY,bSemi);
                    }
                    xA += xStepA;
                    spanY += 0x10000;
                    xB += xStepB;
                    uA += uStepA;
                    vA += vStepA;
                    uB += uStepB;
                    rowsB--;
                    vB += vStepB;
                    rowsA--;
                } while (rowsA != 0);
                if (rowsA == 0) goto LAB_00449232;
            }
            /* Edge B is used up: take the next one */
            if (rowsB == 0) {
                if (iB == 0) {
                    iB = 2;
                }
                else if (iB == 2) {
                    iB = 3;
                }
                else {
                    iB = (uint)(iB == 3);
                }
                if (iB == 0) {
                    nextB5 = 2;
                }
                else {
                    nextB5 = 3;
                    if (iB != 2) {
                        nextB5 = (uint)(iB == 3);
                    }
                }
                if (corners[nextB5].qv_y == corners[iB].qv_y) {
                    return;
                }
                xB = corners[iB].qv_x << 0x10;
                uB = corners[iB].qv_u << 0x10;
                vB = corners[iB].qv_v << 0x10;
                if (iB == 0) {
                    nextB6 = 2;
                }
                else {
                    nextB6 = 3;
                    if (iB != 2) {
                        nextB6 = (uint)(iB == 3);
                    }
                }
                rowsB = corners[nextB6].qv_y - corners[iB].qv_y;
                if (iB == 0) {
                    nextB7 = 2;
                }
                else {
                    nextB7 = 3;
                    if (iB != 2) {
                        nextB7 = (uint)(iB == 3);
                    }
                }
                xStepB = ((corners[nextB7].qv_x - corners[iB].qv_x) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB8 = 2;
                }
                else {
                    nextB8 = 3;
                    if (iB != 2) {
                        nextB8 = (uint)(iB == 3);
                    }
                }
                uStepB = ((corners[nextB8].qv_u - corners[iB].qv_u) * 0x10000) / rowsB;
                if (iB == 0) {
                    nextB9 = 2;
                }
                else {
                    nextB9 = 3;
                    if (iB != 2) {
                        nextB9 = (uint)(iB == 3);
                    }
                }
                vStepB = ((corners[nextB9].qv_v - corners[iB].qv_v) * 0x10000) / rowsB;
            }
            if (iB == iA) {
                return;
            }
        } while (true);
    }
    /* Upright rectangle: copy it directly, scaled and maybe mirrored */
    uEnd = 0x100;
    if (prim->u3 != 0) {
        uEnd = (uint)prim->u3;
    }
    iDrawU = (int)prim->u0;
    uStep = (int)((uEnd - iDrawU) * 0x10000) / nDrawW;
    vEnd = 0x100;
    if (prim->v3 != 0) {
        vEnd = (uint)prim->v3;
    }
    vStep = (int)((vEnd - prim->v0) * 0x10000) / nDrawH;
    if (prim->x3 < prim->x0) {
        /* Mirrored left to right: start on the right, 2 bytes back per pixel */
        iDrawU++;
        iDrawX = (int)prim->x1;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            cut = iDrawX - clipRect.cr_x0;
            iDrawX = clipRect.cr_x0;
            nDrawW += cut;
            newW = clipRect.cr_w;
            if (clipRect.cr_w < nDrawW) {
LAB_00448875:
                nDrawW = newW;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            clipU = (iDrawX - clipRect.cr_x1) + nDrawW;
            newW = nDrawW - clipU;
            goto LAB_00448875;
        }
        iDrawXStep = -2;
        iDrawX = iDrawX + nDrawW + -1;
    }
    else {
        iDrawX = (int)prim->x0;
        if (clipRect.cr_x1 <= iDrawX) {
            return;
        }
        if (iDrawX < clipRect.cr_x0) {
            if (iDrawX + nDrawW <= clipRect.cr_x0) {
                return;
            }
            clipU = clipRect.cr_x0 - iDrawX;
            iDrawX += clipU;
            nDrawW -= clipU;
            newW2 = clipRect.cr_w;
            if (clipRect.cr_w < nDrawW) {
LAB_00448923:
                nDrawW = newW2;
            }
        }
        else if (clipRect.cr_x1 < iDrawX + nDrawW) {
            newW2 = clipRect.cr_x1 - iDrawX;
            goto LAB_00448923;
        }
        iDrawXStep = 2;
    }
    /* Mirrored top to bottom: start with the bottom row */
    if (prim->y3 < prim->y0) {
        iDrawV = prim->v0 + 1;
        iDrawY = (int)prim->y3;
        if (clipRect.cr_y1 <= iDrawY) {
            return;
        }
        if (iDrawY < clipRect.cr_y0) {
            if (iDrawY + nDrawH <= clipRect.cr_y0) {
                return;
            }
            nDrawH += (iDrawY - clipRect.cr_y0);
            iDrawY = clipRect.cr_y0;
            if (clipRect.cr_h < nDrawH) {
                nDrawH = clipRect.cr_h;
            }
        }
        else if (clipRect.cr_y1 < iDrawY + nDrawH) {
            clipV = (iDrawY - clipRect.cr_y1) + nDrawH;
            nDrawH -= clipV;
        }
        iDrawY = iDrawY + nDrawH + -1;
        rowStep = -0x800;
        goto LAB_00448aa6;
    }
    iDrawV = (int)prim->v0;
    iDrawY = (int)prim->y0;
    if (clipRect.cr_y1 <= iDrawY) {
        return;
    }
    if (iDrawY < clipRect.cr_y0) {
        if (nDrawH + iDrawY <= clipRect.cr_y0) {
            return;
        }
        clipV = clipRect.cr_y0 - iDrawY;
        nDrawH -= clipV;
        iDrawY += clipV;
        newH = clipRect.cr_h;
        if (clipRect.cr_h < nDrawH) {
LAB_00448a9b:
            nDrawH = newH;
        }
    }
    else if (clipRect.cr_y1 < iDrawY + nDrawH) {
        newH = clipRect.cr_y1 - iDrawY;
        goto LAB_00448a9b;
    }
    rowStep = 0x800;
LAB_00448aa6:
    iDrawDstSkip = rowStep - iDrawXStep * nDrawW;
    /* Texture step: whole texels + 16-bit fraction */
    uTexUStepFrac = uStep << 0x10;
    iTexUStep = uStep >> 0x10;
    uTexVStepFrac = vStep << 0x10;
    iTexVStep = (int)(vStep & 0xffff000f) >> 4;
    uTexUStartFrac = clipU * uStep * 0x10000;
    pTexRow = (byte *)((clipU * uStep + iDrawU * 0x10000 >> 0x10) + ((int)(clipV * vStep + iDrawV * 0x10000 & 0xffff000f) >> 4));
    uTexVFrac = clipV * vStep * 0x10000;
    pDrawDst = pVram + iDrawY * 0x400 + iDrawX;
    uTexUFrac = uTexUStartFrac;
    clut = GPU_GetShadedClut(prim->r0,prim->g0,prim->b0,(uint)prim->clut,0x10);
    pDrawClut = clut;
    if (bSemi == 0) {
        n = nDrawW;
        src = (uint)pTexRow;
        dst = pDrawDst;
        do {
            do {
                xStep = iDrawXStep;
                texel = *(byte *)((src >> 1) + (int)pTexPage);
                if ((src & 1) != 0) {
                    texel = texel >> 4;
                }
                /* Fraction overflowed: one texel further */
                uCarry = CARRY4(uTexUFrac,uTexUStepFrac);
                uTexUFrac += uTexUStepFrac;
                src = src + iTexUStep + (uint)uCarry;
                if (*(int *)(clut + ((texel & 0xf) - 1)) >> 0x10 != 0) {
                    *dst = (ushort)((uint)*(int *)(clut + ((texel & 0xf) - 1)) >> 0x10);
                }
                dst = (ushort *)((int)dst + xStep);
                n--;
            } while (n != 0);
            /* Fraction overflowed: one texture row further */
            vCarry = CARRY4(uTexVFrac,uTexVStepFrac);
            uTexVFrac += uTexVStepFrac;
            uTexUFrac = uTexUStartFrac;
            src = (uint)(pTexRow + aiRowCarry4bpp[!vCarry] + iTexVStep);
            dst = (ushort *)((int)dst + iDrawDstSkip);
            pTexRow = (byte *)src;
            nDrawH--;
            n = nDrawW;
        } while (nDrawH != 0);
        return;
    }
    n2 = nDrawW;
    src2 = (uint)pTexRow;
    dst2 = (uint *)pDrawDst;
    do {
        do {
            xStep2 = iDrawXStep;
            texel2 = *(byte *)((src2 >> 1) + (int)pTexPage);
            if ((src2 & 1) != 0) {
                texel2 = texel2 >> 4;
            }
            uCarry2 = CARRY4(uTexUFrac,uTexUStepFrac);
            uTexUFrac += uTexUStepFrac;
            src2 = src2 + iTexUStep + (uint)uCarry2;
            /* Bit 15 set: half and half with the background */
            pixel = *(int *)(clut + ((texel2 & 0xf) - 1)) >> 0x10;
            if (pixel != 0) {
                if ((int)pixel < 0) {
                    pixel = (pixel >> 1 & 0x3def) + ((*dst2 & 0x7bde) >> 1);
                }
                *(ushort *)dst2 = (ushort)pixel;
            }
            dst2 = (uint *)((int)dst2 + xStep2);
            n2--;
        } while (n2 != 0);
        vCarry2 = CARRY4(uTexVFrac,uTexVStepFrac);
        uTexVFrac += uTexVStepFrac;
        uTexUFrac = uTexUStartFrac;
        src2 = (uint)(pTexRow + aiRowCarry4bpp[!vCarry2] + iTexVStep);
        dst2 = (uint *)((int)dst2 + iDrawDstSkip);
        pTexRow = (byte *)src2;
        nDrawH--;
        n2 = nDrawW;
    } while (nDrawH != 0);
}

/* 0x449500
   One scanline of a rotated/scaled POLY_FT4 (4-bit texture): 16.16 x from/to and u/v steps; clipped to
   clipRect */
void GPU_DrawTexSpan_4bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi)
{
    int x1;
    int uStep;
    int vStep;
    ushort pixel2;
    int x0;
    int width;
    int n2;
    int n;
    int offset;
    ushort pixel;

    x1 = xTo >> 0x10;
    if (((clipRect.cr_x0 < x1) && (x0 = xFrom >> 0x10, x0 < clipRect.cr_x1)) && (width = xTo - xFrom >> 0x10, width != 0)) {
        uStep = (uTo - u) / width;
        vStep = (vTo - v) / width;
        /* Starts left of the clip area: move u and v along */
        if (x0 < clipRect.cr_x0) {
            u += uStep * (clipRect.cr_x0 - x0);
            v += vStep * (clipRect.cr_x0 - x0);
            width = (width - clipRect.cr_x0) + x0;
            offset = ((int)(y & 0xffff001fU) >> 5) + clipRect.cr_x0 * 2;
        }
        else {
            offset = ((int)(y & 0xffff001fU) >> 5) + x0 * 2;
        }
        pDrawDst = (ushort *)(offset + (int)pVram);
        /* Cut off on the right */
        if (clipRect.cr_x1 + -1 < x1) {
            width = width + (clipRect.cr_x1 - x1) + -1;
        }
        /* Opaque, colour 0 = transparent */
        if (bSemi == 0) {
            /* Both ends are drawn */
            n = width + 1;
            if (0 < n) {
                do {
                    /* Even u: lower half of the byte, odd u: upper half */
                    if ((u & 0x10000U) == 0) {
                        pixel = pDrawClut[*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x11) + (int)pTexPage) & 0xf];
                    }
                    else {
                        pixel = *(ushort *) ((uint)((*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x11) + (int)pTexPage) & 0xf7) >> 3) + (int)pDrawClut);
                    }
                    if (pixel != 0) {
                        *pDrawDst = pixel;
                    }
                    pDrawDst++;
                    u += uStep;
                    v += vStep;
                    n--;
                } while (n != 0);
            }
        }
        else {
            n2 = width + 1;
            if (0 < n2) {
                do {
                    if ((u & 0x10000U) == 0) {
                        pixel2 = pDrawClut[*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x11) + (int)pTexPage ) & 0xf];
                    }
                    else {
                        pixel2 = *(ushort *) ((uint)((*(byte *)(((int)(v & 0xffff001fU) >> 5) + (u >> 0x11) + (int)pTexPage ) & 0xf7) >> 3) + (int)pDrawClut);
                    }
                    if (pixel2 != 0) {
                        /* Bit 15 set: half and half with the background */
                        if (0x7fff < pixel2) {
                            pixel2 = ((pixel2 & 0x7bde) >> 1) + ((*pDrawDst & 0x7bde) >> 1);
                        }
                        *pDrawDst = pixel2;
                    }
                    pDrawDst++;
                    u += uStep;
                    v += vStep;
                    n2--;
                } while (n2 != 0);
                return;
            }
        }
    }
}
