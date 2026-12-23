#include "gex.h"

/* 0x441130
   Primitive buffer = aPrimBuffer (0x46dc40..0x47edb0, ring: allocation wraps to the start) */
void DRAW_InitPrimBuffer(void)
{
    pPrimBufEnd = aPrimBuffer + 17500;
    pPrimBufStart = aPrimBuffer;
    pPrimBufCursor = aPrimBuffer;
}

/* 0x441150
   Draws an object scaled (gob_xScale/yScale) and rotated (gob_angle) as POLY_FT4 quads; angle 0 falls back to
   GOB_DisplayObjectScaled. Pre-cull: x -256..575, y -256..495 (screen + 256 px), then a 320x240 bounding box
   test. Widescreen: hard-coded 320x240 screen.
   [OFFICIAL_ALPHA] PlatformDraw calls it where alpha PlatformDraw calls GOB_DisplayObjectScaleAndRotate; big
   renderer, 35 callers (alpha 30)
   3DO alpha (gex_alpha) address: 0x17B94
   3DO retail (LaunchMe) address: 0x1D1B0 */
void GOB_DisplayObjectScaleAndRotate(GXObject *obj)
{
    uint angle;
    CD_UIMAGE *image;
    short maxXTop;
    short minYRight;
    short maxYRight;
    ushort tpage2;
    GXObFrame *frame;
    int objX;
    int objY;
    uint angleHi;
    int sinIdx2;
    int sinIdx1;
    int *sinTab1;
    int cosIdx2;
    int *cosTab1;
    int cosIdx1;
    uint absLeft;
    uint absCos;
    uint absTop;
    uint absSin;
    int sinIdx4;
    int *sinTab2;
    int sinIdx3;
    int cosIdx4;
    int cosIdx3;
    uint absRight;
    uint absCos2;
    int topSin2;
    int topCos2;
    int rightSin;
    uint trYRot;
    uint absTlX;
    uint absXScale;
    uint absTrX;
    uint absBlX;
    uint absBrX;
    uint absTlY;
    uint absYScale;
    uint yScaleLo;
    int absYScaleB;
    uint absTrY;
    uint absBlY;
    uint absBrY;
    int width16;
    int height16;
    uint rgb;
    ushort *plut;
    int offY;
    uint angle8;
    uint rightLo;
    uint xScaleLo;
    uint brXScaled;
    int yScaleHi;
    short maxX;
    uint rgbCode;
    int v0;
    int u1;
    int v1;
    int u2;
    int v2;
    int u3;
    int v3;
    int n;
    int moveX;
    uint signY;
    uint signX;
    uint flags;
    uint flip;
    uint angleSign;
    uint sinSign1;
    uint cosSign2;
    uint cosSign1;
    int absCosB;
    int leftHi;
    int leftCos;
    int absSinB;
    int topHi;
    uint sinSign3;
    uint cosSign4;
    int *cosTab3;
    uint cosSign3;
    int *cosTab2;
    int rightCos;
    int absXScaleB;
    uint trXLo;
    uint blXLo;
    uint blXScaled;
    uint brXLo;
    uint tlYLo;
    uint trYLo;
    uint blYLo;
    CD_IMAGEPART *part;
    short minXTop;
    uint trXRot;
    int xScaleHi;
    POLY_FT4 *poly;
    POLY_FT4 *polyB;
    int moveY;
    uint sin;
    int topCos;
    int u0;
    int u0top;
    int u2top;
    uint *src;
    int topSin;
    int negCos2;
    uint *dst;
    ushort clut;
    short interpDx;
    short interpDy;
    uint bottomLeft;
    uint topLeft;
    uint bottomRight;
    uint topRight;
    uint pixc;
    uint tlYRot;
    DrawCacheSlot *slot;
    DrawTexInfo *tex;
    short x0;
    short y0;
    short x1;
    short y1;
    short x2;
    short y2;
    short x3;
    short y3;
    uint tlX;
    uint tlY;
    uint blX;
    uint blY;
    uint brX;
    uint brY;
    uint tlXRot;
    GXObImage *img;
    uint from0;
    uint from1;
    uint from2;
    uint from3;
    GXObImage **ppImage;
    uint topLo;
    uint leftLo;
    uint topRel;
    uint rightRel;
    int *pHeight;
    uint bottomPt0;
    uint topPt0;
    uint lerp0;
    uint bottomPt1;
    uint topPt1;
    uint lerp1;
    uint bottomPt2;
    uint topPt2;
    uint lerp2;
    uint bottomPt3;
    uint topPt3;
    uint lerp3;
    uint cosLo;
    uint sinLo;
    uint xScale;
    uint yScale;
    uint flipY;
    uint bLeftPos;
    uint bSinPos;
    uint flipX;
    ushort *objPlut;
    byte dataFlags;
    bool bYScalePos;
    bool bXScalePos;
    short minY;
    short bottomY0;
    short bottomY2;
    short maxY;
    short minX;
    ushort dataOffset;
    ushort tpage;
    int top;
    int leftSin;
    short partX0;
    short topY0;
    short bottomY1;
    short topY1;
    short partX2;
    short topY2;
    short bottomY3;
    short topY3;
    int left;
    int offX;
    uint offset;
    uint sin2;
    uint negSin2;
    uint trX;
    uint cosAngle2;
    uint trY;
    uint point0;
    uint bottom1;
    uint imgFlags;
    uint cos2;
    uint blYScaled;
    uint bottom0;
    uint point3;
    int width;
    int bottom;
    uint cosAngle;
    uint point2;
    uint bottom3;
    uint cos;
    int right;
    int negCos;
    uint sinVal2;
    uint brYScaled;
    uint point1;
    uint bottom2;

    angle = obj->gob_angle;
    xScale = obj->gob_xScale;
    yScale = obj->gob_yScale;
    if (angle == 0) {
        GOB_DisplayObjectScaled(obj);
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    /* Interpolation: half the way since the last frame, only below 100 px */
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    /* Pre-cull: 256 px around the 320x240 screen */
    if (objX < -0xffffff) {
        return;
    }
    if (0x23fffff < objX) {
        return;
    }
    if (objY < -0xffffff) {
        return;
    }
    if (0x1efffff < objY) {
        return;
    }
    objPlut = obj->gob_plut;
    if (((obj->gob_flags2 & OB2_NO_INTERPOLATION) == 0) && (obj->gob_lastShown - uTimer == -1)) {
        moveX = obj->gob_xpos - obj->gob_last_x;
        if (moveX < 0) {
            moveX += 0x10000;
        }
        interpDx = (short)(moveX >> 0x11) - i16CamHalfDX;
        moveY = obj->gob_ypos - obj->gob_last_y;
        if (moveY < 0) {
            moveY += 0x10000;
        }
        interpDy = (short)(moveY >> 0x11) - i16CamHalfDY;
        signY = (int)interpDy >> 0x1f;
        signX = (int)interpDx >> 0x1f;
        if ((int)(((((int)interpDy ^ signY) - signY) - signX) + ((int)interpDx ^ signX)) < 0x65)
        goto LAB_004412c3;
    }
    interpDx = 0;
    interpDy = 0;
LAB_004412c3:
    ppImage = frame->gxfrm_images;
    if (ppImage != NULL) {
        img = *ppImage;
        while (img != NULL) {
            ppImage++;
            image = img->gximg_image;
            part = image->cdu_parts;
            if (part->cdp_dataOffset != 0) {
                offset = img->gximg_offset;
                imgFlags = img->gximg_flags;
                flags = obj->gob_flags >> 2 | imgFlags;
                if ((imgFlags & 0x80000000) == 0) {
                    /* Part of the frame: mirrored offsets, rectangle around the object position */
                    offX = (image->cdu_image).cdi_xOffset;
                }
                else {
                    offX = (image->cdu_image).cdi_width - (image->cdu_image).cdi_xOffset;
                }
                if ((imgFlags & 0x40000000) == 0) {
                    offY = (image->cdu_image).cdi_yOffset;
                }
                else {
                    offY = (image->cdu_image).cdi_height - (image->cdu_image).cdi_yOffset;
                }
                if ((flags & 0x20000000) == 0) {
                    left = offX + (offset & 0xffff0000) + objX;
                }
                else {
                    left = (objX - (offset & 0xffff0000)) - offX;
                }
                if ((flags & 0x10000000) == 0) {
                    top = offY + offset * 0x10000 + objY;
                }
                else {
                    top = (objY - offY) + offset * -0x10000;
                }
                flip = flags ^ flags * 4;
                /* Corners as x, y pairs, exchanged when mirrored */
                flipX = flip & 0x80000000;
                width = (image->cdu_image).cdi_width;
                if (flipX == 0) {
                    right = left + width;
                }
                else {
                    right = left;
                    left -= width;
                }
                flipY = flip & 0x40000000;
                if (flipY == 0) {
                    bottom = top + (image->cdu_image).cdi_height;
                }
                else {
                    bottom = top;
                    top -= (image->cdu_image).cdi_height;
                }
                pHeight = &(image->cdu_image).cdi_height;
                /* Rectangle relative to the turning point */
                blX = left - objX;
                brX = right - objX;
                topRel = top - objY;
                blY = bottom - objY;
                /* Inline sin(angle), 256 steps */
                angleHi = angle & 0xffff0000;
                angle8 = (int)angle >> 0x10;
                angleSign = (int)angle >> 0x1f;
                if ((int)angleHi < 0) {
                    if ((int)angleHi < -0x1000000) {
                        sinSign1 = (int)-angle8 >> 0x1f;
                        sinIdx1 = ((-angle8 ^ sinSign1) - sinSign1 & 0xff ^ sinSign1) - sinSign1;
                        if (sinIdx1 < 0x81) {
                            if (sinIdx1 < 0x41) {
                                sin = aiSinQuarter[sinIdx1];
                            }
                            else {
                                sin = aiSinQuarter[128 - sinIdx1];
                            }
                        }
                        else if (sinIdx1 + -0x80 < 0x41) {
                            sin = -aiSinQuarter[sinIdx1 - 128];
                        }
                        else {
                            sin = -aiSinQuarter[256 - sinIdx1];
                        }
                    }
                    else if ((int)angleHi < -0x800000) {
                        if ((int)(-0x80 - angle8) < 0x41) {
                            sin = -aiSinQuarter[-128 - angle8];
                        }
                        else {
                            sin = -aiSinQuarter[angle8 + 256];
                        }
                    }
                    else {
                        if (-0x400001 < (int)angleHi) {
                            sinTab1 = aiSinQuarter;
                            goto LAB_004415db;
                        }
                        sin = aiSinQuarter[angle8 + 128];
                    }
LAB_004415e6:
                    sin = -sin;
                }
                else if ((int)angleHi < 0x1000001) {
                    if (0x800000 < (int)angleHi) {
                        if ((int)(angle8 - 0x80) < 0x41) {
                            sin = aiSinQuarter[angle8 - 128];
                        }
                        else {
                            sinTab1 = (aiSinQuarter + 256);
LAB_004415db:
                            sin = sinTab1[-angle8];
                        }
                        goto LAB_004415e6;
                    }
                    if ((int)angleHi < 0x400001) {
                        sin = aiSinQuarter[angle8];
                    }
                    else {
                        sin = aiSinQuarter[128 - angle8];
                    }
                }
                else {
                    sinIdx2 = ((angle8 ^ angleSign) - angleSign & 0xff ^ angleSign) - angleSign;
                    if (0x80 < sinIdx2) {
                        if (sinIdx2 + -0x80 < 0x41) {
                            sin = aiSinQuarter[sinIdx2 - 128];
                        }
                        else {
                            sinVal2 = aiSinQuarter[256 - sinIdx2];
                            sin = sinVal2;
                        }
                        goto LAB_004415e6;
                    }
                    if (sinIdx2 < 0x41) {
                        sin = aiSinQuarter[sinIdx2];
                    }
                    else {
                        sin = aiSinQuarter[128 - sinIdx2];
                    }
                }
                /* Inline cos = sin(angle + 90 deg) */
                cosAngle = angle8 + 0x40;
                if ((int)cosAngle < 0) {
                    if ((int)(angle8 + 0x40) < -0x100) {
                        cosSign1 = (int)(-angle8 - 0x40) >> 0x1f;
                        cosIdx1 = ((-angle8 - 0x40 ^ cosSign1) - cosSign1 & 0xff ^ cosSign1) - cosSign1;
                        if (cosIdx1 < 0x81) {
                            if (cosIdx1 < 0x41) {
                                negCos = aiSinQuarter[cosIdx1];
                            }
                            else {
                                negCos = aiSinQuarter[128 - cosIdx1];
                            }
                        }
                        else if (cosIdx1 + -0x80 < 0x41) {
                            negCos = -aiSinQuarter[cosIdx1 - 128];
                        }
                        else {
                            negCos = -aiSinQuarter[256 - cosIdx1];
                        }
                    }
                    else if ((int)(angle8 + 0x40) < -0x80) {
                        if ((int)(-0xc0 - angle8) < 0x41) {
                            negCos = -aiSinQuarter[-192 - angle8];
                        }
                        else {
                            negCos = -aiSinQuarter[angle8 + 320];
                        }
                    }
                    else {
                        if (-0x41 < (int)(angle8 + 0x40)) {
                            cosTab1 = (int *)(aiSinQuarter - 64);
                            goto LAB_00441755;
                        }
                        negCos = aiSinQuarter[angle8 + 192];
                    }
LAB_00441760:
                    cos = -negCos;
                }
                else if ((int)cosAngle < 0x101) {
                    if (0x80 < (int)(angle8 + 0x40)) {
                        if ((int)(angle8 - 0x40) < 0x41) {
                            negCos = (int)aiSinQuarter[angle8 - 64];
                        }
                        else {
                            cosTab1 = (aiSinQuarter + 192);
LAB_00441755:
                            negCos = *(int *)((int)cosTab1 + angle8 * -4);
                        }
                        goto LAB_00441760;
                    }
                    if ((int)(angle8 + 0x40) < 0x41) {
                        cos = aiSinQuarter[angle8 + 0x40];
                    }
                    else {
                        cos = aiSinQuarter[0x40 - angle8];
                    }
                }
                else {
                    cosSign2 = (int)cosAngle >> 0x1f;
                    cosIdx2 = ((cosAngle ^ cosSign2) - cosSign2 & 0xff ^ cosSign2) - cosSign2;
                    if (0x80 < cosIdx2) {
                        if (cosIdx2 + -0x80 < 0x41) {
                            negCos = aiSinQuarter[cosIdx2 - 128];
                        }
                        else {
                            negCos = aiSinQuarter[256 - cosIdx2];
                        }
                        goto LAB_00441760;
                    }
                    if (cosIdx2 < 0x41) {
                        cos = aiSinQuarter[cosIdx2];
                    }
                    else {
                        cos = aiSinQuarter[128 - cosIdx2];
                    }
                }
                /* Inline fixed-point multiplications: upper left corner */
                absLeft = (blX ^ (int)blX >> 0x1f) - ((int)blX >> 0x1f);
                absCos = (cos ^ (int)cos >> 0x1f) - ((int)cos >> 0x1f);
                cosLo = absCos & 0xffff;
                absCosB = cosLo + (absCos & 0xffff0000);
                leftHi = (int)absLeft >> 0x10;
                leftLo = absLeft & 0xffff;
                leftCos = ((int)(cosLo * leftLo) >> 0x10) + absCosB * leftHi + ((int)absCos >> 0x10) * leftLo;
                bLeftPos = (uint)(0 < (int)blX);
                if (0 < (int)cos != bLeftPos) {
                    leftCos = -leftCos;
                }
                absTop = (topRel ^ (int)topRel >> 0x1f) - ((int)topRel >> 0x1f);
                absSin = (sin ^ (int)sin >> 0x1f) - ((int)sin >> 0x1f);
                sinLo = absSin & 0xffff;
                absSinB = sinLo + (absSin & 0xffff0000);
                topLo = absTop & 0xffff;
                topHi = (int)absTop >> 0x10;
                topSin = ((int)absSin >> 0x10) * topLo + ((int)(sinLo * topLo) >> 0x10) + absSinB * topHi;
                bSinPos = (uint)(0 < (int)sin);
                if (0 < (int)topRel == bSinPos) {
                    topSin = -topSin;
                }
                tlX = leftCos + topSin;
                topCos = ((int)(cosLo * topLo) >> 0x10) + absCosB * topHi + ((int)absCos >> 0x10) * topLo;
                if ((uint)(0 < (int)cos) != (uint)(0 < (int)topRel)) {
                    topCos = -topCos;
                }
                leftSin = ((int)absSin >> 0x10) * leftLo + ((int)(sinLo * leftLo) >> 0x10) + absSinB * leftHi;
                if (bSinPos != bLeftPos) {
                    leftSin = -leftSin;
                }
                tlYRot = topCos + leftSin;
                tlY = tlYRot;
                /* Same sine again for the upper right corner */
                if ((int)angleHi < 0) {
                    if ((int)angleHi < -0x1000000) {
                        sinSign3 = (int)-angle8 >> 0x1f;
                        sinIdx3 = ((-angle8 ^ sinSign3) - sinSign3 & 0xff ^ sinSign3) - sinSign3;
                        if (sinIdx3 < 0x81) {
                            if (sinIdx3 < 0x41) {
                                negSin2 = aiSinQuarter[sinIdx3];
                            }
                            else {
                                negSin2 = aiSinQuarter[128 - sinIdx3];
                            }
                        }
                        else if (sinIdx3 + -0x80 < 0x41) {
                            negSin2 = -aiSinQuarter[sinIdx3 - 128];
                        }
                        else {
                            negSin2 = -aiSinQuarter[256 - sinIdx3];
                        }
                    }
                    else if ((int)angleHi < -0x800000) {
                        if ((int)(-0x80 - angle8) < 0x41) {
                            negSin2 = -aiSinQuarter[-128 - angle8];
                        }
                        else {
                            negSin2 = -aiSinQuarter[angle8 + 256];
                        }
                    }
                    else {
                        if (-0x400001 < (int)angleHi) {
                            sinTab2 = aiSinQuarter;
                            goto LAB_00441ae5;
                        }
                        negSin2 = aiSinQuarter[angle8 + 128];
                    }
LAB_00441af0:
                    sin2 = -negSin2;
                }
                else if ((int)angleHi < 0x1000001) {
                    if (0x800000 < (int)angleHi) {
                        if ((int)(angle8 - 0x80) < 0x41) {
                            negSin2 = aiSinQuarter[angle8 - 128];
                        }
                        else {
                            sinTab2 = (aiSinQuarter + 256);
LAB_00441ae5:
                            negSin2 = sinTab2[-angle8];
                        }
                        goto LAB_00441af0;
                    }
                    if ((int)angleHi < 0x400001) {
                        sin2 = aiSinQuarter[angle8];
                    }
                    else {
                        sin2 = aiSinQuarter[128 - angle8];
                    }
                }
                else {
                    sinIdx4 = ((angle8 ^ angleSign) - angleSign & 0xff ^ angleSign) - angleSign;
                    if (0x80 < sinIdx4) {
                        if (sinIdx4 + -0x80 < 0x41) {
                            negSin2 = aiSinQuarter[sinIdx4 - 128];
                        }
                        else {
                            negSin2 = aiSinQuarter[256 - sinIdx4];
                        }
                        goto LAB_00441af0;
                    }
                    if (sinIdx4 < 0x41) {
                        sin2 = aiSinQuarter[sinIdx4];
                    }
                    else {
                        sin2 = aiSinQuarter[128 - sinIdx4];
                    }
                }
                cosAngle2 = angle8 + 0x40;
                if ((int)cosAngle2 < 0) {
                    if ((int)(angle8 + 0x40) < -0x100) {
                        cosSign3 = (int)(-angle8 - 0x40) >> 0x1f;
                        cosIdx3 = ((-angle8 - 0x40 ^ cosSign3) - cosSign3 & 0xff ^ cosSign3) - cosSign3;
                        if (cosIdx3 < 0x81) {
                            if (cosIdx3 < 0x41) {
                                negCos2 = aiSinQuarter[cosIdx3];
                            }
                            else {
                                negCos2 = aiSinQuarter[128 - cosIdx3];
                            }
                        }
                        else if (cosIdx3 + -0x80 < 0x41) {
                            negCos2 = -aiSinQuarter[cosIdx3 - 128];
                        }
                        else {
                            negCos2 = -aiSinQuarter[256 - cosIdx3];
                        }
                    }
                    else if ((int)(angle8 + 0x40) < -0x80) {
                        if ((int)(-0xc0 - angle8) < 0x41) {
                            negCos2 = -aiSinQuarter[-192 - angle8];
                        }
                        else {
                            negCos2 = -aiSinQuarter[angle8 + 320];
                        }
                    }
                    else {
                        if (-0x41 < (int)(angle8 + 0x40)) {
                            cosTab2 = (int *)(aiSinQuarter - 64);
                            goto LAB_00441c57;
                        }
                        negCos2 = aiSinQuarter[angle8 + 192];
                    }
LAB_00441c5e:
                    cos2 = -negCos2;
                }
                else if ((int)cosAngle2 < 0x101) {
                    if (0x80 < (int)(angle8 + 0x40)) {
                        if ((int)(angle8 - 0x40) < 0x41) {
                            negCos2 = (int)aiSinQuarter[angle8 - 64];
                        }
                        else {
                            cosTab3 = (aiSinQuarter + 192);
                            cosTab2 = cosTab3;
LAB_00441c57:
                            negCos2 = cosTab2[-angle8];
                        }
                        goto LAB_00441c5e;
                    }
                    if ((int)(angle8 + 0x40) < 0x41) {
                        cos2 = aiSinQuarter[angle8 + 0x40];
                    }
                    else {
                        cos2 = aiSinQuarter[0x40 - angle8];
                    }
                }
                else {
                    cosSign4 = (int)cosAngle2 >> 0x1f;
                    cosIdx4 = ((cosAngle2 ^ cosSign4) - cosSign4 & 0xff ^ cosSign4) - cosSign4;
                    if (0x80 < cosIdx4) {
                        if (cosIdx4 + -0x80 < 0x41) {
                            negCos2 = aiSinQuarter[cosIdx4 - 128];
                        }
                        else {
                            negCos2 = aiSinQuarter[256 - cosIdx4];
                        }
                        goto LAB_00441c5e;
                    }
                    if (cosIdx4 < 0x41) {
                        cos2 = aiSinQuarter[cosIdx4];
                    }
                    else {
                        cos2 = aiSinQuarter[128 - cosIdx4];
                    }
                }
                absRight = (brX ^ (int)brX >> 0x1f) - ((int)brX >> 0x1f);
                absCos2 = (cos2 ^ (int)cos2 >> 0x1f) - ((int)cos2 >> 0x1f);
                rightLo = absRight & 0xffff;
                rightCos = ((int)((absCos2 & 0xffff) * rightLo) >> 0x10) + ((absCos2 & 0xffff0000) + (absCos2 & 0xffff)) * ((int)absRight >> 0x10) + ((int)absCos2 >> 0x10) * rightLo;
                if (0 < (int)cos2 != 0 < (int)brX) {
                    rightCos = -rightCos;
                }
                brY = blY;
                tlXRot = tlX;
                rightRel = brX;
                topSin2 = UTL_FixedMul(topRel,sin2);
                trXRot = rightCos - topSin2;
                topCos2 = UTL_FixedMul(topRel,cos2);
                rightSin = UTL_FixedMul(rightRel,sin2);
                trYRot = rightSin + topCos2;
                /* Lower corners */
                UTL_RotatePoint((int *)&blX,(int *)&blY,angle);
                UTL_RotatePoint((int *)&brX,(int *)&brY,angle);
                /* Scale after turning */
                trX = trXRot;
                if (xScale != 0x10000) {
                    absTlX = (tlXRot ^ (int)tlXRot >> 0x1f) - ((int)tlXRot >> 0x1f);
                    absXScale = (xScale ^ (int)xScale >> 0x1f) - ((int)xScale >> 0x1f);
                    xScaleHi = (int)absXScale >> 0x10;
                    xScaleLo = absXScale & 0xffff;
                    tlX = ((int)(xScaleLo * (absTlX & 0xffff)) >> 0x10) + ((absTlX & 0xffff0000) + (absTlX & 0xffff)) * xScaleHi + ((int)absTlX >> 0x10) * xScaleLo;
                    bXScalePos = 0 < (int)xScale;
                    if (0 < (int)tlXRot != bXScalePos) {
                        tlX = -tlX;
                    }
                    absTrX = (trXRot ^ (int)trXRot >> 0x1f) - ((int)trXRot >> 0x1f);
                    absXScaleB = (absXScale & 0xffff0000) + xScaleLo;
                    trXLo = absTrX & 0xffff;
                    trX = xScaleHi * trXLo + ((int)absTrX >> 0x10) * absXScaleB + ((int)(xScaleLo * trXLo) >> 0x10);
                    if (0 < (int)trXRot != bXScalePos) {
                        trX = -trX;
                    }
                    absBlX = (blX ^ (int)blX >> 0x1f) - ((int)blX >> 0x1f);
                    blXLo = absBlX & 0xffff;
                    blXScaled = ((int)(blXLo * xScaleLo) >> 0x10) + ((int)absBlX >> 0x10) * absXScaleB + blXLo * xScaleHi;
                    if (0 < (int)blX != bXScalePos) {
                        blXScaled = -blXScaled;
                    }
                    absBrX = (brX ^ (int)brX >> 0x1f) - ((int)brX >> 0x1f);
                    brXLo = absBrX & 0xffff;
                    brXScaled = ((int)(xScaleLo * brXLo) >> 0x10) + ((int)absBrX >> 0x10) * absXScaleB + xScaleHi * brXLo;
                    if (0 < (int)brX != bXScalePos) {
                        brXScaled = -brXScaled;
                    }
                    blX = blXScaled;
                    brX = brXScaled;
                }
                /* Scale up and down */
                trY = trYRot;
                if (yScale != 0x10000) {
                    absTlY = (tlYRot ^ (int)tlYRot >> 0x1f) - ((int)tlYRot >> 0x1f);
                    absYScale = (yScale ^ (int)yScale >> 0x1f) - ((int)yScale >> 0x1f);
                    yScaleHi = (int)absYScale >> 0x10;
                    yScaleLo = absYScale & 0xffff;
                    absYScaleB = yScaleLo + (absYScale & 0xffff0000);
                    tlYLo = absTlY & 0xffff;
                    tlY = ((int)absTlY >> 0x10) * absYScaleB + ((int)(yScaleLo * tlYLo) >> 0x10) + yScaleHi * tlYLo;
                    bYScalePos = 0 < (int)yScale;
                    if (0 < (int)tlYRot != bYScalePos) {
                        tlY = -tlY;
                    }
                    absTrY = (trYRot ^ (int)trYRot >> 0x1f) - ((int)trYRot >> 0x1f);
                    trYLo = absTrY & 0xffff;
                    trY = ((int)(yScaleLo * trYLo) >> 0x10) + ((int)absTrY >> 0x10) * absYScaleB + yScaleHi * trYLo;
                    if (0 < (int)trYRot != bYScalePos) {
                        trY = -trY;
                    }
                    absBlY = (blY ^ (int)blY >> 0x1f) - ((int)blY >> 0x1f);
                    blYLo = absBlY & 0xffff;
                    blYScaled = ((int)(yScaleLo * blYLo) >> 0x10) + ((int)absBlY >> 0x10) * absYScaleB + yScaleHi * blYLo;
                    if (0 < (int)blY != bYScalePos) {
                        blYScaled = -blYScaled;
                    }
                    absBrY = (brY ^ (int)brY >> 0x1f) - ((int)brY >> 0x1f);
                    brYScaled = ((absBrY & 0xffff0000) + (absBrY & 0xffff)) * yScaleHi + ((int)absBrY >> 0x10) * yScaleLo + ((int)((absBrY & 0xffff) * yScaleLo) >> 0x10);
                    if (0 < (int)brY != bYScalePos) {
                        brYScaled = -brYScaled;
                    }
                    blY = blYScaled;
                    brY = brYScaled;
                }
                if (flipX == 0) {
                    if (flipY == 0) {
                        topRight = CONCAT22((short)(trY + objY >> 0x10),(short)(trX + objX >> 0x10));
                        topLeft = CONCAT22((short)(tlY + objY >> 0x10),(short)(tlX + objX >> 0x10));
                        bottomLeft = CONCAT22((short)(blY + objY >> 0x10),(short)(blX + objX >> 0x10));
                        bottomRight = CONCAT22((short)(brY + objY >> 0x10),(short)(objX + brX >> 0x10));
                    }
                    else {
                        bottomRight = CONCAT22((short)(trY + objY >> 0x10),(short)(trX + objX >> 0x10));
                        bottomLeft = CONCAT22((short)(tlY + objY >> 0x10),(short)(tlX + objX >> 0x10));
                        topLeft = CONCAT22((short)(blY + objY >> 0x10),(short)(blX + objX >> 0x10));
                        topRight = CONCAT22((short)(brY + objY >> 0x10),(short)(objX + brX >> 0x10));
                    }
                }
                else if (flipY == 0) {
                    topLeft = CONCAT22((short)(trY + objY >> 0x10),(short)(trX + objX >> 0x10));
                    topRight = CONCAT22((short)(tlY + objY >> 0x10),(short)(tlX + objX >> 0x10));
                    bottomRight = CONCAT22((short)(blY + objY >> 0x10),(short)(blX + objX >> 0x10));
                    bottomLeft = CONCAT22((short)(brY + objY >> 0x10),(short)(objX + brX >> 0x10));
                }
                else {
                    bottomLeft = CONCAT22((short)(trY + objY >> 0x10),(short)(trX + objX >> 0x10));
                    bottomRight = CONCAT22((short)(tlY + objY >> 0x10),(short)(tlX + objX >> 0x10));
                    topRight = CONCAT22((short)(blY + objY >> 0x10),(short)(blX + objX >> 0x10));
                    topLeft = CONCAT22((short)(brY + objY >> 0x10),(short)(objX + brX >> 0x10));
                }
                maxX = (short)bottomRight;
                if ((short)bottomRight <= (short)bottomLeft) {
                    maxX = (short)bottomLeft;
                }
                maxXTop = (short)topRight;
                if ((short)topRight <= (short)topLeft) {
                    maxXTop = (short)topLeft;
                }
                if (maxX <= maxXTop) {
                    maxX = maxXTop;
                }
                minY = WORD_AT(bottomRight, 2);
                if (WORD_AT(bottomLeft, 2) <= WORD_AT(bottomRight, 2)) {
                    minY = WORD_AT(bottomLeft, 2);
                }
                minYRight = WORD_AT(topRight, 2);
                if (WORD_AT(topLeft, 2) <= WORD_AT(topRight, 2)) {
                    minYRight = WORD_AT(topLeft, 2);
                }
                if (minYRight <= minY) {
                    minY = minYRight;
                }
                maxY = WORD_AT(bottomRight, 2);
                if (WORD_AT(bottomRight, 2) <= WORD_AT(bottomLeft, 2)) {
                    maxY = WORD_AT(bottomLeft, 2);
                }
                maxYRight = WORD_AT(topRight, 2);
                if (WORD_AT(topRight, 2) <= WORD_AT(topLeft, 2)) {
                    maxYRight = WORD_AT(topLeft, 2);
                }
                if (maxY <= maxYRight) {
                    maxY = maxYRight;
                }
                minX = (short)bottomRight;
                if ((short)bottomLeft <= (short)bottomRight) {
                    minX = (short)bottomLeft;
                }
                minXTop = (short)topRight;
                if ((short)topLeft <= (short)topRight) {
                    minXTop = (short)topLeft;
                }
                if (minXTop <= minX) {
                    minX = minXTop;
                }
                /* Quad bounding box against the 320x240 screen */
                if ((((minX < 0x140) && (-1 < maxX)) && (minY < 0xf0)) && (-1 < maxY)) {
                    /* On the screen: load texture and palette */
                    dataFlags = (image->cdu_image).cdi_flags;
                    width16 = (image->cdu_image).cdi_width >> 0x10;
                    height16 = *pHeight >> 0x10;
                    pixc = obj->gob_pixc;
                    if (pixc == 0) {
                        pixc = img->gximg_pixc;
                    }
                    rgb = DRAW_PixcToRGB(pixc);
                    if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                        if ((short)image[1].cdu_image.cdi_width == 0) {
                            slot = DRAW_CacheImage(image);
                        }
                        else {
                            slot = DRAW_CacheImageMulti(image);
                        }
                    }
                    else {
                        tex = pObjTexInfo + (image->cdu_image).cdi_cacheSlot;
                    }
                    if ((dataFlags & 3) != 2) {
                        plut = objPlut;
                        if (objPlut == NULL) {
                            plut = img->gximg_plut;
                        }
                        clut = DRAW_CacheClut(plut);
                    }
                    rgbCode = rgb | (-(uint)((pixc & 0x8080) == 0) & 0xfe000000) + 0x2e000000;
                    dataOffset = part->cdp_dataOffset;
                    poly = (POLY_FT4 *)pPrimBufCursor;
                    while (pPrimBufCursor = &poly->tag, dataOffset != 0) {
                        pPrimBufCursor = &poly[2].tag;
                        if (pPrimBufEnd < pPrimBufCursor) {
                            pPrimBufCursor = (uint *)((int)pPrimBufStart + 0x50);
                            poly = (POLY_FT4 *)pPrimBufStart;
                        }
                        poly->r0 = (char)rgbCode;
                        poly->g0 = (char)(rgbCode >> 8);
                        poly->b0 = (char)(rgbCode >> 0x10);
                        poly->code = (char)(rgbCode >> 0x18);
                        poly->clut = clut;
                        /* Large pictures have several parts: each corner is interpolated from the 4 corners of
                           the whole */
                        partX0 = part->cdp_x;
                        if (partX0 == 0) {
                            bottom0 = bottomLeft;
                        }
                        else {
                            u0 = (int)partX0;
                            if (width16 == u0) {
                                bottom0 = bottomRight;
                            }
                            else {
                                WORD_AT(bottomPt0, 0) = (short)bottomLeft;
                                if ((short)bottomRight != (short)bottomLeft) {
                                    WORD_AT(bottomPt0, 0) = (short)bottomLeft + (short)((((int)(short)bottomRight - (int)(short)bottomLeft) * u0) / width16);
                                }
                                bottomY0 = WORD_AT(bottomLeft, 2);
                                if (WORD_AT(bottomRight, 2) != WORD_AT(bottomLeft, 2)) {
                                    bottomY0 = WORD_AT(bottomLeft, 2) + (short)((((int)SHORT_AT(bottomRight, 2) - (int)SHORT_AT(bottomLeft, 2)) * u0) / width16);
                                }
                                bottomPt0 = CONCAT22(bottomY0,(short)bottomPt0);
                                bottom0 = bottomPt0;
                            }
                        }
                        if (partX0 == 0) {
                            point0 = topLeft;
                        }
                        else {
                            u0top = (int)partX0;
                            if (width16 == u0top) {
                                point0 = topRight;
                            }
                            else {
                                WORD_AT(topPt0, 0) = (short)topLeft;
                                if ((short)topRight != (short)topLeft) {
                                    WORD_AT(topPt0, 0) = (short)topLeft + (short)((((int)(short)topRight - (int)(short)topLeft) * u0top) / width16);
                                }
                                topY0 = WORD_AT(topLeft, 2);
                                if (WORD_AT(topRight, 2) != WORD_AT(topLeft, 2)) {
                                    topY0 = WORD_AT(topLeft, 2) + (short)((((int)SHORT_AT(topRight, 2) - (int)SHORT_AT(topLeft, 2)) * u0top) / width16);
                                }
                                topPt0 = CONCAT22(topY0,(short)topPt0);
                                point0 = topPt0;
                            }
                        }
                        if (part->cdp_y == 0) {
                        }
                        else {
                            v0 = (int)part->cdp_y;
                            if (height16 == v0) {
                                point0 = bottom0;
                            }
                            else {
                                WORD_AT(from0, 0) = (short)bottom0;
                                x0 = (short)point0;
                                WORD_AT(lerp0, 0) = x0;
                                if (x0 != (short)from0) {
                                    WORD_AT(lerp0, 0) = x0 + (short)((((int)(short)from0 - (int)x0) * v0) / height16);
                                }
                                WORD_AT(from0, 2) = (short)(bottom0 >> 0x10);
                                y0 = (short)(point0 >> 0x10);
                                if (y0 != WORD_AT(from0, 2)) {
                                    y0 += (short)((((int)SHORT_AT(from0, 2) - (int)y0) * v0) / height16);
                                }
                                lerp0 = CONCAT22(y0,(short)lerp0);
                                point0 = lerp0;
                            }
                        }
                        poly->x0 = (short)point0;
                        poly->y0 = (short)(point0 >> 0x10);
                        /* Upper right corner */
                        u1 = (uint)part->cdp_width + (int)part->cdp_x;
                        if (u1 == 0) {
                            bottom1 = bottomLeft;
                        }
                        else if (width16 == u1) {
                            bottom1 = bottomRight;
                        }
                        else {
                            WORD_AT(bottomPt1, 0) = (short)bottomLeft;
                            if ((short)bottomRight != (short)bottomLeft) {
                                WORD_AT(bottomPt1, 0) = (short)bottomLeft + (short)((((int)(short)bottomRight - (int)(short)bottomLeft) * u1) / width16);
                            }
                            bottomY1 = WORD_AT(bottomLeft, 2);
                            if (WORD_AT(bottomRight, 2) != WORD_AT(bottomLeft, 2)) {
                                bottomY1 = WORD_AT(bottomLeft, 2) + (short)((((int)SHORT_AT(bottomRight, 2) - (int)SHORT_AT(bottomLeft, 2)) * u1) / width16 );
                            }
                            bottomPt1 = CONCAT22(bottomY1,(short)bottomPt1);
                            bottom1 = bottomPt1;
                        }
                        if (u1 == 0) {
                            point1 = topLeft;
                        }
                        else if (width16 == u1) {
                            point1 = topRight;
                        }
                        else {
                            WORD_AT(topPt1, 0) = (short)topLeft;
                            if ((short)topRight != (short)topLeft) {
                                WORD_AT(topPt1, 0) = (short)topLeft + (short)((((int)(short)topRight - (int)(short)topLeft) * u1) / width16 );
                            }
                            topY1 = WORD_AT(topLeft, 2);
                            if (WORD_AT(topRight, 2) != WORD_AT(topLeft, 2)) {
                                topY1 = WORD_AT(topLeft, 2) + (short)((((int)SHORT_AT(topRight, 2) - (int)SHORT_AT(topLeft, 2)) * u1) / width16);
                            }
                            topPt1 = CONCAT22(topY1,(short)topPt1);
                            point1 = topPt1;
                        }
                        if (part->cdp_y == 0) {
                        }
                        else {
                            v1 = (int)part->cdp_y;
                            if (height16 == v1) {
                                point1 = bottom1;
                            }
                            else {
                                WORD_AT(from1, 0) = (short)bottom1;
                                x1 = (short)point1;
                                WORD_AT(lerp1, 0) = x1;
                                if (x1 != (short)from1) {
                                    WORD_AT(lerp1, 0) = x1 + (short)((((int)(short)from1 - (int)x1) * v1) / height16);
                                }
                                WORD_AT(from1, 2) = (short)(bottom1 >> 0x10);
                                y1 = (short)(point1 >> 0x10);
                                if (y1 != WORD_AT(from1, 2)) {
                                    y1 += (short)((((int)SHORT_AT(from1, 2) - (int)y1) * v1) / height16);
                                }
                                lerp1 = CONCAT22(y1,(short)lerp1);
                                point1 = lerp1;
                            }
                        }
                        poly->x1 = (short)point1;
                        poly->y1 = (short)(point1 >> 0x10);
                        /* Lower left corner */
                        partX2 = part->cdp_x;
                        if (partX2 == 0) {
                            bottom2 = bottomLeft;
                        }
                        else {
                            u2 = (int)partX2;
                            if (width16 == u2) {
                                bottom2 = bottomRight;
                            }
                            else {
                                WORD_AT(bottomPt2, 0) = (short)bottomLeft;
                                if ((short)bottomRight != (short)bottomLeft) {
                                    WORD_AT(bottomPt2, 0) = (short)bottomLeft + (short)((((int)(short)bottomRight - (int)(short)bottomLeft) * u2) / width16);
                                }
                                bottomY2 = WORD_AT(bottomLeft, 2);
                                if (WORD_AT(bottomRight, 2) != WORD_AT(bottomLeft, 2)) {
                                    bottomY2 = WORD_AT(bottomLeft, 2) + (short)((((int)SHORT_AT(bottomRight, 2) - (int)SHORT_AT(bottomLeft, 2)) * u2) / width16);
                                }
                                bottomPt2 = CONCAT22(bottomY2,(short)bottomPt2);
                                bottom2 = bottomPt2;
                            }
                        }
                        if (partX2 == 0) {
                            point2 = topLeft;
                        }
                        else {
                            u2top = (int)partX2;
                            if (width16 == u2top) {
                                point2 = topRight;
                            }
                            else {
                                WORD_AT(topPt2, 0) = (short)topLeft;
                                if ((short)topRight != (short)topLeft) {
                                    WORD_AT(topPt2, 0) = (short)topLeft + (short)((((int)(short)topRight - (int)(short)topLeft) * u2top) / width16);
                                }
                                topY2 = WORD_AT(topLeft, 2);
                                if (WORD_AT(topRight, 2) != WORD_AT(topLeft, 2)) {
                                    topY2 = WORD_AT(topLeft, 2) + (short)((((int)SHORT_AT(topRight, 2) - (int)SHORT_AT(topLeft, 2)) * u2top) / width16);
                                }
                                topPt2 = CONCAT22(topY2,(short)topPt2);
                                point2 = topPt2;
                            }
                        }
                        v2 = (uint)part->cdp_height + (int)part->cdp_y;
                        if (v2 == 0) {
                        }
                        else if (height16 == v2) {
                            point2 = bottom2;
                        }
                        else {
                            WORD_AT(from2, 0) = (short)bottom2;
                            x2 = (short)point2;
                            WORD_AT(lerp2, 0) = x2;
                            if (x2 != (short)from2) {
                                WORD_AT(lerp2, 0) = x2 + (short)((((int)(short)from2 - (int)x2) * v2) / height16);
                            }
                            WORD_AT(from2, 2) = (short)(bottom2 >> 0x10);
                            y2 = (short)(point2 >> 0x10);
                            if (y2 != WORD_AT(from2, 2)) {
                                y2 += (short)((((int)SHORT_AT(from2, 2) - (int)y2) * v2) / height16);
                            }
                            lerp2 = CONCAT22(y2,(short)lerp2);
                            point2 = lerp2;
                        }
                        poly->x2 = (short)point2;
                        poly->y2 = (short)(point2 >> 0x10);
                        /* Lower right corner */
                        u3 = (uint)part->cdp_width + (int)part->cdp_x;
                        if (u3 == 0) {
                            bottom3 = bottomLeft;
                        }
                        else if (width16 == u3) {
                            bottom3 = bottomRight;
                        }
                        else {
                            WORD_AT(bottomPt3, 0) = (short)bottomLeft;
                            if ((short)bottomRight != (short)bottomLeft) {
                                WORD_AT(bottomPt3, 0) = (short)bottomLeft + (short)((((int)(short)bottomRight - (int)(short)bottomLeft) * u3) / width16);
                            }
                            bottomY3 = WORD_AT(bottomLeft, 2);
                            if (WORD_AT(bottomRight, 2) != WORD_AT(bottomLeft, 2)) {
                                bottomY3 = WORD_AT(bottomLeft, 2) + (short)((((int)SHORT_AT(bottomRight, 2) - (int)SHORT_AT(bottomLeft, 2)) * u3) / width16 );
                            }
                            bottomPt3 = CONCAT22(bottomY3,(short)bottomPt3);
                            bottom3 = bottomPt3;
                        }
                        if (u3 == 0) {
                            point3 = topLeft;
                        }
                        else if (width16 == u3) {
                            point3 = topRight;
                        }
                        else {
                            WORD_AT(topPt3, 0) = (short)topLeft;
                            if ((short)topRight != (short)topLeft) {
                                WORD_AT(topPt3, 0) = (short)topLeft + (short)((((int)(short)topRight - (int)(short)topLeft) * u3) / width16 );
                            }
                            topY3 = WORD_AT(topLeft, 2);
                            if (WORD_AT(topRight, 2) != WORD_AT(topLeft, 2)) {
                                topY3 = WORD_AT(topLeft, 2) + (short)((((int)SHORT_AT(topRight, 2) - (int)SHORT_AT(topLeft, 2)) * u3) / width16);
                            }
                            topPt3 = CONCAT22(topY3,(short)topPt3);
                            point3 = topPt3;
                        }
                        v3 = (uint)part->cdp_height + (int)part->cdp_y;
                        if (v3 == 0) {
                        }
                        else if (height16 == v3) {
                            point3 = bottom3;
                        }
                        else {
                            WORD_AT(from3, 0) = (short)bottom3;
                            x3 = (short)point3;
                            WORD_AT(lerp3, 0) = x3;
                            if (x3 != (short)from3) {
                                WORD_AT(lerp3, 0) = x3 + (short)((((int)(short)from3 - (int)x3) * v3) / height16);
                            }
                            WORD_AT(from3, 2) = (short)(bottom3 >> 0x10);
                            y3 = (short)(point3 >> 0x10);
                            if (y3 != WORD_AT(from3, 2)) {
                                y3 += (short)((((int)SHORT_AT(from3, 2) - (int)y3) * v3) / height16);
                            }
                            lerp3 = CONCAT22(y3,(short)lerp3);
                            point3 = lerp3;
                        }
                        poly->x3 = (short)point3;
                        poly->y3 = (short)(point3 >> 0x10);
                        if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                            tpage = slot->dcs_tpage;
                            if ((pixc & 1) == 0) {
                                tpage |= 0x20;
                            }
                            poly->tpage = tpage;
                            u16LastTPage = poly->tpage;
                            poly->u0 = slot->dcs_u;
                            poly->v0 = slot->dcs_v;
                            poly->u1 = part->cdp_width + slot->dcs_u + 0xff;
                            poly->v1 = slot->dcs_v;
                            poly->u2 = slot->dcs_u;
                            poly->v2 = slot->dcs_v + part->cdp_height + 0xff;
                            poly->u3 = part->cdp_width + slot->dcs_u + 0xff;
                            poly->v3 = slot->dcs_v + part->cdp_height + 0xff;
                            slot = slot->dcs_prev;
                        }
                        else {
                            tpage2 = tex->dti_tpage;
                            if ((pixc & 1) == 0) {
                                tpage2 |= 0x20;
                            }
                            poly->tpage = tpage2;
                            u16LastTPage = poly->tpage;
                            poly->u0 = tex->dti_u;
                            poly->v0 = tex->dti_v;
                            poly->u1 = tex->dti_u + part->cdp_width + 0xff;
                            poly->v1 = tex->dti_v;
                            poly->u2 = tex->dti_u;
                            poly->v2 = part->cdp_height + tex->dti_v + 0xff;
                            poly->u3 = tex->dti_u + part->cdp_width + 0xff;
                            poly->v3 = part->cdp_height + tex->dti_v + 0xff;
                            tex++;
                        }
                        *pCelListTailA = (uint)poly;
                        /* Second copy for the interpolated half frame */
                        polyB = poly + 1;
                        n = 10;
                        src = &poly->tag;
                        dst = &polyB->tag;
                        pCelListTailA = &poly->tag;
                        for (; n != 0; n--) {
                            *dst = *src;
                            src++;
                            dst++;
                        }
                        if (interpDx != 0) {
                            poly[1].x0 = poly[1].x0 - interpDx;
                            poly[1].x1 = poly[1].x1 - interpDx;
                            poly[1].x2 = poly[1].x2 - interpDx;
                            poly[1].x3 = poly[1].x3 - interpDx;
                        }
                        if (interpDy != 0) {
                            poly[1].y0 = poly[1].y0 - interpDy;
                            poly[1].y1 = poly[1].y1 - interpDy;
                            poly[1].y2 = poly[1].y2 - interpDy;
                            poly[1].y3 = poly[1].y3 - interpDy;
                        }
                        part++;
                        *pCelListTailB = (uint)polyB;
                        dataOffset = part->cdp_dataOffset;
                        poly = (POLY_FT4 *)pPrimBufCursor;
                        pCelListTailB = &polyB->tag;
                        from0 = bottom0;
                        from1 = bottom1;
                        from2 = bottom2;
                        from3 = bottom3;
                    }
                }
            }
            img = *ppImage;
        }
    }
}

/* 0x442DE0
   16.16 fixed-point multiply */
int UTL_FixedMul(int a, int b)
{
    uint absA;
    uint absB;
    int r;
    uint aLo;

    absA = (a ^ a >> 0x1f) - (a >> 0x1f);
    absB = (b ^ b >> 0x1f) - (b >> 0x1f);
    aLo = absA & 0xffff;
    r = ((absB & 0xffff0000) + (absB & 0xffff)) * ((int)absA >> 0x10) + ((int)absB >> 0x10) * aLo + ((int)((absB & 0xffff) * aLo) >> 0x10);
    if (0 < b != 0 < a) {
        r = -r;
    }
    return r;
}

/* 0x442E50
   Rotates (*x, *y) by angle (0x1000000 = 360 deg) with the sine tables */
void UTL_RotatePoint(int *x, int *y, int angle)
{
    uint angleHi;
    int sinIdx2;
    int *sinTab;
    int sinIdx1;
    int cosIdx2;
    int cosIdx1;
    uint absX;
    uint absCos;
    uint absY;
    uint absSin;
    uint sinSign2;
    uint sinSign1;
    uint cosSign2;
    uint *pCos;
    int *cosTab;
    uint cosSign1;
    uint cosLo;
    int absCosB;
    int xHi;
    int absSinB;
    int yHi;
    int ySin;
    int yCos;
    int negCos;
    uint sinLo;
    uint angle8;
    uint xLo;
    uint yLo;
    uint cos;
    uint cosAngle;
    uint oldX;
    int xSin;
    uint oldY;
    uint sin;
    uint negSin;
    int xCos;

    /* Inline sin(angle) */
    angleHi = angle & 0xffff0000;
    angle8 = angle >> 0x10;
    if ((int)angleHi < 0) {
        if ((int)angleHi < -0x1000000) {
            sinSign1 = (int)-angle8 >> 0x1f;
            sinIdx1 = ((-angle8 ^ sinSign1) - sinSign1 & 0xff ^ sinSign1) - sinSign1;
            if (sinIdx1 < 0x81) {
                if (sinIdx1 < 0x41) {
                    negSin = aiSinQuarter[sinIdx1];
                }
                else {
                    negSin = aiSinQuarter[128 - sinIdx1];
                }
            }
            else if (sinIdx1 + -0x80 < 0x41) {
                negSin = -aiSinQuarter[sinIdx1 - 128];
            }
            else {
                negSin = -aiSinQuarter[256 - sinIdx1];
            }
        }
        else if ((int)angleHi < -0x800000) {
            if ((int)(-0x80 - angle8) < 0x41) {
                negSin = -aiSinQuarter[-128 - angle8];
            }
            else {
                negSin = -aiSinQuarter[angle8 + 256];
            }
        }
        else {
            if (-0x400001 < (int)angleHi) {
                sinTab = aiSinQuarter;
                goto LAB_00442fdb;
            }
            negSin = aiSinQuarter[angle8 + 128];
        }
LAB_00442fe6:
        sin = -negSin;
    }
    else if ((int)angleHi < 0x1000001) {
        if (0x800000 < (int)angleHi) {
            if ((int)(angle8 - 0x80) < 0x41) {
                negSin = aiSinQuarter[angle8 - 128];
            }
            else {
                sinTab = (aiSinQuarter + 256);
LAB_00442fdb:
                negSin = sinTab[-angle8];
            }
            goto LAB_00442fe6;
        }
        if ((int)angleHi < 0x400001) {
            sin = aiSinQuarter[angle8];
        }
        else {
            sin = aiSinQuarter[128 - angle8];
        }
    }
    else {
        sinSign2 = angle >> 0x1f;
        sinIdx2 = ((angle8 ^ sinSign2) - sinSign2 & 0xff ^ sinSign2) - sinSign2;
        if (0x80 < sinIdx2) {
            if (sinIdx2 + -0x80 < 0x41) {
                negSin = aiSinQuarter[sinIdx2 - 128];
            }
            else {
                negSin = aiSinQuarter[256 - sinIdx2];
            }
            goto LAB_00442fe6;
        }
        if (sinIdx2 < 0x41) {
            sin = aiSinQuarter[sinIdx2];
        }
        else {
            sin = aiSinQuarter[128 - sinIdx2];
        }
    }
    /* Inline cos(angle) */
    cosAngle = angle8 + 0x40;
    if ((int)cosAngle < 0) {
        if ((int)cosAngle < -0x100) {
            cosSign1 = (int)(-angle8 - 0x40) >> 0x1f;
            cosIdx1 = ((-angle8 - 0x40 ^ cosSign1) - cosSign1 & 0xff ^ cosSign1) - cosSign1;
            if (cosIdx1 < 0x81) {
                if (0x40 < cosIdx1) {
                    pCos = (aiSinQuarter + 128) + -cosIdx1;
                    goto LAB_0044313f;
                }
                negCos = aiSinQuarter[cosIdx1];
            }
            else if (cosIdx1 + -0x80 < 0x41) {
                negCos = -aiSinQuarter[cosIdx1 - 128];
            }
            else {
                negCos = -aiSinQuarter[256 - cosIdx1];
            }
        }
        else if ((int)cosAngle < -0x80) {
            if ((int)(-0xc0 - angle8) < 0x41) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCos = -aiSinQuarter[-192 - angle8];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCos = -aiSinQuarter[angle8 + 320];
            }
        }
        else {
            if (-0x41 < (int)cosAngle) {
                cosTab = (int *)(aiSinQuarter - 64);
                goto LAB_0044313a;
            }
            negCos = aiSinQuarter[angle8 + 192];
        }
    }
    else if ((int)cosAngle < 0x101) {
        if ((int)cosAngle < 0x81) {
            if ((int)cosAngle < 0x41) {
                cos = aiSinQuarter[angle8 + 0x40];
            }
            else {
                cos = aiSinQuarter[0x40 - angle8];
            }
            goto LAB_00443143;
        }
        if (0x40 < (int)(angle8 - 0x40)) {
            cosTab = (aiSinQuarter + 192);
LAB_0044313a:
            pCos = (uint *)((int)cosTab + angle8 * -4);
            goto LAB_0044313f;
        }
        negCos = (int)aiSinQuarter[angle8 - 64];
    }
    else {
        cosSign2 = (int)cosAngle >> 0x1f;
        cosIdx2 = ((cosAngle ^ cosSign2) - cosSign2 & 0xff ^ cosSign2) - cosSign2;
        if (cosIdx2 < 0x81) {
            if (cosIdx2 < 0x41) {
                cos = aiSinQuarter[cosIdx2];
            }
            else {
                cos = aiSinQuarter[128 - cosIdx2];
            }
            goto LAB_00443143;
        }
        if (cosIdx2 + -0x80 < 0x41) {
            negCos = aiSinQuarter[cosIdx2 - 128];
        }
        else {
            pCos = (uint *)((aiSinQuarter + 256) + -cosIdx2);
LAB_0044313f:
            negCos = *pCos;
        }
    }
    cos = -negCos;
LAB_00443143:
    /* x = x cos + y -sin, y = y cos + x sin, 16.16 multiplications written out */
    oldX = *x;
    absX = (oldX ^ (int)oldX >> 0x1f) - ((int)oldX >> 0x1f);
    absCos = (cos ^ (int)cos >> 0x1f) - ((int)cos >> 0x1f);
    cosLo = absCos & 0xffff;
    absCosB = cosLo + (absCos & 0xffff0000);
    xHi = (int)absX >> 0x10;
    xLo = absX & 0xffff;
    xCos = ((int)(cosLo * xLo) >> 0x10) + absCosB * xHi + ((int)absCos >> 0x10) * xLo;
    if (0 < (int)oldX != 0 < (int)cos) {
        xCos = -xCos;
    }
    oldY = *y;
    absY = (oldY ^ (int)oldY >> 0x1f) - ((int)oldY >> 0x1f);
    absSin = (sin ^ (int)sin >> 0x1f) - ((int)sin >> 0x1f);
    sinLo = absSin & 0xffff;
    absSinB = (absSin & 0xffff0000) + sinLo;
    yLo = absY & 0xffff;
    yHi = (int)absY >> 0x10;
    ySin = ((int)absSin >> 0x10) * yLo + ((int)(sinLo * yLo) >> 0x10) + absSinB * yHi;
    if (0 < (int)sin == 0 < (int)oldY) {
        ySin = -ySin;
    }
    yCos = ((int)(cosLo * yLo) >> 0x10) + absCosB * yHi + ((int)absCos >> 0x10) * yLo;
    if (0 < (int)oldY != 0 < (int)cos) {
        yCos = -yCos;
    }
    xSin = ((int)(sinLo * xLo) >> 0x10) + absSinB * xHi + ((int)absSin >> 0x10) * xLo;
    if (0 < (int)sin != 0 < (int)oldX) {
        xSin = -xSin;
    }
    *x = xCos + ySin;
    *y = yCos + xSin;
}

/* 0x4432C0
   Draws an object scaled (gob_xScale/gob_yScale) as POLY_FT4 quads; scale 1.0 falls back to GOB_DisplayObject */
void GOB_DisplayObjectScaled(GXObject *obj)
{
    CD_UIMAGE *image;
    short x1;
    short y0;
    short y2;
    ushort tpage2;
    GXObFrame *frame;
    int objX;
    int objY;
    uint flipX;
    uint absLeft;
    uint absXScale;
    uint absRight;
    uint topRel;
    uint absTop;
    uint absYScale;
    uint absBottom;
    int width16;
    uint rgb;
    ushort *plut;
    uint xScaleLo;
    int rightScaled;
    uint bottomRel;
    uint rgbCode;
    int n;
    int moveX;
    uint signY;
    uint signX;
    int absXScaleB;
    uint leftLo;
    uint rightLo;
    uint topLo;
    CD_IMAGEPART *part;
    POLY_FT4 *poly;
    POLY_FT4 *polyB;
    int moveY;
    uint flags;
    uint flip;
    uint flipY;
    uint *src;
    uint leftRel;
    uint rightRel;
    uint yScaleLo;
    uint *dst;
    ushort clut;
    short interpDx;
    short interpDy;
    int left;
    int top;
    DrawCacheSlot *slot;
    int right16;
    int bottom16;
    DrawTexInfo *tex;
    int *pHeight;
    GXObImage **ppImage;
    uint pixc;
    uint imgFlags;
    uint offset;
    int topScaled;
    int bottomScaled;
    int oldTop;
    byte dataFlags;
    uint xScale;
    uint yScale;
    int offX;
    int offY;
    int right;
    int bottom;
    short x0;
    ushort tpage;
    ushort *objPlut;
    GXObImage *img;
    int height;
    int leftScaled;
    int oldRight;

    xScale = obj->gob_xScale;
    yScale = obj->gob_yScale;
    if ((xScale == 0x10000) && (yScale == 0x10000)) {
        GOB_DisplayObject(obj);
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    /* Interpolation: half the way since the last frame, only below 100 px */
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    objPlut = obj->gob_plut;
    if (((obj->gob_flags2 & OB2_NO_INTERPOLATION) == 0) && (obj->gob_lastShown - uTimer == -1)) {
        moveX = obj->gob_xpos - obj->gob_last_x;
        if (moveX < 0) {
            moveX += 0x10000;
        }
        interpDx = (short)(moveX >> 0x11) - i16CamHalfDX;
        moveY = obj->gob_ypos - obj->gob_last_y;
        if (moveY < 0) {
            moveY += 0x10000;
        }
        interpDy = (short)(moveY >> 0x11) - i16CamHalfDY;
        signY = (int)interpDy >> 0x1f;
        signX = (int)interpDx >> 0x1f;
        if ((int)(((((int)interpDy ^ signY) - signY) - signX) + ((int)interpDx ^ signX)) < 0x65)
        goto LAB_004433dc;
    }
    interpDx = 0;
    interpDy = 0;
LAB_004433dc:
    ppImage = frame->gxfrm_images;
    if (ppImage != NULL) {
        img = *ppImage;
        while (img != NULL) {
            ppImage++;
            image = img->gximg_image;
            part = image->cdu_parts;
            if (part->cdp_dataOffset != 0) {
                imgFlags = img->gximg_flags;
                offset = img->gximg_offset;
                flags = obj->gob_flags >> 2 | imgFlags;
                if ((imgFlags & 0x80000000) == 0) {
                    offX = (image->cdu_image).cdi_xOffset;
                }
                else {
                    offX = (image->cdu_image).cdi_width - (image->cdu_image).cdi_xOffset;
                }
                if ((imgFlags & 0x40000000) == 0) {
                    offY = (image->cdu_image).cdi_yOffset;
                }
                else {
                    offY = (image->cdu_image).cdi_height - (image->cdu_image).cdi_yOffset;
                }
                if ((flags & 0x20000000) == 0) {
                    left = offX + (offset & 0xffff0000) + objX;
                }
                else {
                    left = (objX - offX) - (offset & 0xffff0000);
                }
                if ((flags & 0x10000000) == 0) {
                    top = offY + offset * 0x10000 + objY;
                }
                else {
                    top = (objY - offY) + offset * -0x10000;
                }
                flip = flags ^ flags * 4;
                flipX = flip & 0x80000000;
                if (flipX == 0) {
                    right = left + (image->cdu_image).cdi_width;
                }
                else {
                    right = left;
                    left -= (image->cdu_image).cdi_width;
                }
                flipY = flip & 0x40000000;
                if (flipY == 0) {
                    bottom = top + (image->cdu_image).cdi_height;
                }
                else {
                    bottom = top;
                    top -= (image->cdu_image).cdi_height;
                }
                pHeight = &(image->cdu_image).cdi_height;
                if (xScale == 0x10000) {
                    left = left >> 0x10;
                }
                else {
                    /* Scale around the object position */
                    leftRel = left - objX;
                    absLeft = (leftRel ^ (int)leftRel >> 0x1f) - ((int)leftRel >> 0x1f);
                    absXScale = (xScale ^ (int)xScale >> 0x1f) - ((int)xScale >> 0x1f);
                    xScaleLo = absXScale & 0xffff;
                    absXScaleB = (absXScale & 0xffff0000) + xScaleLo;
                    leftLo = absLeft & 0xffff;
                    leftScaled = ((int)absLeft >> 0x10) * absXScaleB + ((int)(xScaleLo * leftLo) >> 0x10) + ((int)absXScale >> 0x10) * leftLo;
                    if (0 < (int)leftRel != 0 < (int)xScale) {
                        leftScaled = -leftScaled;
                    }
                    left = objX + leftScaled >> 0x10;
                    rightRel = right - objX;
                    absRight = (rightRel ^ (int)rightRel >> 0x1f) - ((int)rightRel >> 0x1f);
                    rightLo = absRight & 0xffff;
                    rightScaled = ((int)(xScaleLo * rightLo) >> 0x10) + ((int)absRight >> 0x10) * absXScaleB + ((int)absXScale >> 0x10) * rightLo;
                    if (0 < (int)rightRel == 0 < (int)xScale) {
                        right = rightScaled + objX;
                    }
                    else {
                        right = objX - rightScaled;
                    }
                }
                right16 = right >> 0x10;
                oldRight = right16;
                if (yScale == 0x10000) {
                    top = top >> 0x10;
                    bottom16 = bottom >> 0x10;
                }
                else {
                    topRel = top - objY;
                    absTop = (topRel ^ (int)topRel >> 0x1f) - ((int)topRel >> 0x1f);
                    absYScale = (yScale ^ (int)yScale >> 0x1f) - ((int)yScale >> 0x1f);
                    topLo = absTop & 0xffff;
                    yScaleLo = absYScale & 0xffff;
                    topScaled = ((int)absYScale >> 0x10) * topLo + ((absYScale & 0xffff0000) + yScaleLo) * ((int)absTop >> 0x10) + ((int)(yScaleLo * topLo) >> 0x10);
                    if (0 < (int)topRel != 0 < (int)yScale) {
                        topScaled = -topScaled;
                    }
                    top = objY + topScaled >> 0x10;
                    bottomRel = bottom - objY;
                    absBottom = (bottomRel ^ (int)bottomRel >> 0x1f) - ((int)bottomRel >> 0x1f);
                    bottomScaled = ((absBottom & 0xffff0000) + (absBottom & 0xffff)) * ((int)absYScale >> 0x10) + ((int)absBottom >> 0x10) * yScaleLo + ((int)(yScaleLo * (absBottom & 0xffff)) >> 0x10);
                    if (0 < (int)bottomRel == 0 < (int)yScale) {
                        bottom16 = bottomScaled + objY >> 0x10;
                    }
                    else {
                        bottom16 = objY - bottomScaled >> 0x10;
                    }
                }
                oldTop = top;
                /* 320 x 240 screen, fixed */
                if ((((left < 0x140) && (-1 < right16)) && (top < 0xf0)) && (-1 < bottom16)) {
                    dataFlags = (image->cdu_image).cdi_flags;
                    width16 = (image->cdu_image).cdi_width >> 0x10;
                    height = *pHeight;
                    pixc = obj->gob_pixc;
                    if (pixc == 0) {
                        pixc = img->gximg_pixc;
                    }
                    rgb = DRAW_PixcToRGB(pixc);
                    if (flipX == 0) {
                        if (flipY != 0) {
                            top = bottom16;
                            bottom16 = oldTop;
                        }
                    }
                    else {
                        right16 = left;
                        left = oldRight;
                        if (flipY != 0) {
                            top = bottom16;
                            bottom16 = oldTop;
                        }
                    }
                    if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                        if ((short)image[1].cdu_image.cdi_width == 0) {
                            slot = DRAW_CacheImage(image);
                        }
                        else {
                            slot = DRAW_CacheImageMulti(image);
                        }
                    }
                    else {
                        tex = pObjTexInfo + (image->cdu_image).cdi_cacheSlot;
                    }
                    if ((dataFlags & 3) != 2) {
                        plut = objPlut;
                        if (objPlut == NULL) {
                            plut = img->gximg_plut;
                        }
                        clut = DRAW_CacheClut(plut);
                    }
                    rgbCode = rgb | (-(uint)((pixc & 0x8080) == 0) & 0xfe000000) + 0x2e000000;
                    if (part->cdp_dataOffset != 0) {
                        /* Large pictures have several parts */
                        do {
                            if (pPrimBufEnd < pPrimBufCursor + 0x14) {
                                poly = (POLY_FT4 *)pPrimBufStart;
                                pPrimBufCursor = pPrimBufStart + 0x14;
                            }
                            else {
                                poly = (POLY_FT4 *)pPrimBufCursor;
                                pPrimBufCursor += 0x14;
                            }
                            poly->r0 = (char)rgbCode;
                            poly->g0 = (char)(rgbCode >> 8);
                            poly->b0 = (char)(rgbCode >> 0x10);
                            poly->code = (char)(rgbCode >> 0x18);
                            poly->clut = clut;
                            x0 = (short)(((int)part->cdp_x * (right16 - left)) / width16) + (short)left;
                            poly->x2 = x0;
                            poly->x0 = x0;
                            x1 = (short)((int)(((uint)part->cdp_width + (int)part->cdp_x) * (right16 - left)) / width16);
                            x1 += (short)left;
                            poly->x3 = x1;
                            poly->x1 = x1;
                            y0 = (short)(((int)part->cdp_y * (bottom16 - top)) / (height >> 0x10));
                            y0 += (short)top;
                            poly->y1 = y0;
                            poly->y0 = y0;
                            y2 = (short)((int)(((uint)part->cdp_height + (int)part->cdp_y) * (bottom16 - top)) / (height >> 0x10));
                            y2 += (short)top;
                            poly->y3 = y2;
                            poly->y2 = y2;
                            if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                                tpage = slot->dcs_tpage;
                                if ((pixc & 1) == 0) {
                                    tpage |= 0x20;
                                }
                                poly->tpage = tpage;
                                u16LastTPage = poly->tpage;
                                poly->u0 = slot->dcs_u;
                                poly->v0 = slot->dcs_v;
                                poly->u1 = part->cdp_width + slot->dcs_u + 0xff;
                                poly->v1 = slot->dcs_v;
                                poly->u2 = slot->dcs_u;
                                poly->v2 = part->cdp_height + slot->dcs_v + 0xff;
                                poly->u3 = part->cdp_width + slot->dcs_u + 0xff;
                                poly->v3 = part->cdp_height + slot->dcs_v + 0xff;
                                slot = slot->dcs_prev;
                            }
                            else {
                                tpage2 = tex->dti_tpage;
                                if ((pixc & 1) == 0) {
                                    tpage2 |= 0x20;
                                }
                                poly->tpage = tpage2;
                                u16LastTPage = poly->tpage;
                                poly->u0 = tex->dti_u;
                                poly->v0 = tex->dti_v;
                                poly->u1 = tex->dti_u + part->cdp_width + 0xff;
                                poly->v1 = tex->dti_v;
                                poly->u2 = tex->dti_u;
                                poly->v2 = tex->dti_v + part->cdp_height + 0xff;
                                poly->u3 = tex->dti_u + part->cdp_width + 0xff;
                                poly->v3 = tex->dti_v + part->cdp_height + 0xff;
                                tex++;
                            }
                            *pCelListTailA = (uint)poly;
                            /* Second copy for the interpolated half frame */
                            polyB = poly + 1;
                            n = 10;
                            src = &poly->tag;
                            dst = &polyB->tag;
                            pCelListTailA = &poly->tag;
                            for (; n != 0; n--) {
                                *dst = *src;
                                src++;
                                dst++;
                            }
                            if (interpDx != 0) {
                                poly[1].x0 = poly[1].x0 - interpDx;
                                poly[1].x1 = poly[1].x1 - interpDx;
                                poly[1].x2 = poly[1].x2 - interpDx;
                                poly[1].x3 = poly[1].x3 - interpDx;
                            }
                            if (interpDy != 0) {
                                poly[1].y0 = poly[1].y0 - interpDy;
                                poly[1].y1 = poly[1].y1 - interpDy;
                                poly[1].y2 = poly[1].y2 - interpDy;
                                poly[1].y3 = poly[1].y3 - interpDy;
                            }
                            part++;
                            *pCelListTailB = (uint)polyB;
                            pCelListTailB = &polyB->tag;
                        } while (part->cdp_dataOffset != 0);
                    }
                }
            }
            img = *ppImage;
        }
    }
}

/* 0x443AE0
   Draws image imageIndex of the object current frame stretched over a quad (screen 16.16 corners: top-left,
   top-right, bottom-right, bottom-left); each image part gets its own POLY_FT4 with interpolated corners
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1DE4C */
void GOB_DisplayCelToQuad(GXObject *obj, int imageIndex, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3)
{
    CD_UIMAGE *image;
    short tlX;
    short tlY;
    short trX;
    short trY;
    short blX;
    short blY;
    short brX;
    short brY;
    ushort tpage2;
    GXObFrame *frame;
    int height16;
    uint pixc;
    uint rgb;
    uint rgbCode;
    int u0top;
    int v0;
    int u1;
    int v1;
    int u2;
    int u2top;
    int v2;
    int u3;
    int v3;
    int n;
    CD_IMAGEPART *part;
    int width16;
    ushort *plut;
    POLY_FT4 *poly;
    int u0;
    uint *dst;
    ushort clut;
    uint bottomLeft;
    uint topLeft;
    uint bottomRight;
    uint topRight;
    DrawCacheSlot *slot;
    DrawTexInfo *tex;
    short px0;
    short py0;
    short px1;
    short py1;
    short px2;
    short py2;
    short px3;
    short py3;
    short bottomX0;
    short bottomY0;
    short bottomX1;
    short bottomY1;
    short bottomX2;
    short bottomY2;
    short bottomX3;
    short bottomY3;
    uint bottom0;
    uint top0;
    uint point0;
    uint bottom1;
    uint top1;
    uint point1;
    uint bottom2;
    uint top2;
    uint point2;
    uint bottom3;
    uint top3;
    uint point3;
    GXObImage *img;
    short bX0;
    short tY0;
    short bY1;
    short tY1;
    short bX2;
    short tY2;
    short bY3;
    short tY3;
    ushort dataOffset;
    ushort tpage;
    short bY0;
    short bY2;
    short partX0;
    short tX0;
    short bX1;
    short tX1;
    short partX2;
    short tX2;
    short bX3;
    short tX3;
    POLY_FT4 *polyB;
    byte dataFlags;

    if (-1 < obj->gob_currentFrameIndex) {
        frame = GOB_GetCurrentFrame(obj);
        if (frame != NULL) {
            plut = obj->gob_plut;
            if (frame->gxfrm_images != NULL) {
                img = frame->gxfrm_images[imageIndex];
                image = img->gximg_image;
                part = image->cdu_parts;
                if (part->cdp_dataOffset != 0) {
                    width16 = (image->cdu_image).cdi_width >> 0x10;
                    height16 = (image->cdu_image).cdi_height >> 0x10;
                    dataFlags = (image->cdu_image).cdi_flags;
                    /* The object's blend setting wins over the image's */
                    pixc = obj->gob_pixc;
                    if (pixc == 0) {
                        pixc = img->gximg_pixc;
                    }
                    rgb = DRAW_PixcToRGB(pixc);
                    /* 0x40: already in VRAM, otherwise load it into the cache */
                    if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                        if ((short)image[1].cdu_image.cdi_width == 0) {
                            slot = DRAW_CacheImage(image);
                        }
                        else {
                            slot = DRAW_CacheImageMulti(image);
                        }
                    }
                    else {
                        tex = pObjTexInfo + (image->cdu_image).cdi_cacheSlot;
                    }
                    if ((dataFlags & 3) != 2) {
                        if (plut == NULL) {
                            plut = img->gximg_plut;
                        }
                        /* Everything but 16-bit needs a palette */
                        clut = DRAW_CacheClut(plut);
                    }
                    tlX = (short)((uint)x0 >> 0x10);
                    /* Corners in whole pixels, y in the upper half */
                    tlY = (short)((uint)y0 >> 0x10);
                    topLeft = CONCAT22(tlY,tlX);
                    trX = (short)((uint)x1 >> 0x10);
                    trY = (short)((uint)y1 >> 0x10);
                    topRight = CONCAT22(trY,trX);
                    blX = (short)((uint)x3 >> 0x10);
                    blY = (short)((uint)y3 >> 0x10);
                    bottomLeft = CONCAT22(blY,blX);
                    brX = (short)((uint)x2 >> 0x10);
                    brY = (short)((uint)y2 >> 0x10);
                    bottomRight = CONCAT22(brY,brX);
                    rgbCode = rgb | (-(uint)((pixc & 0x8080) == 0) & 0xfe000000) + 0x2e000000;
                    /* One textured quad per image part */
                    dataOffset = part->cdp_dataOffset;
                    poly = (POLY_FT4 *)pPrimBufCursor;
                    while (pPrimBufCursor = &poly->tag, dataOffset != 0) {
                        pPrimBufCursor = &poly[2].tag;
                        /* Buffer full: start again at the beginning */
                        if (pPrimBufEnd < pPrimBufCursor) {
                            pPrimBufCursor = (uint *)((int)pPrimBufStart + 0x50);
                            poly = (POLY_FT4 *)pPrimBufStart;
                        }
                        poly->r0 = (char)rgbCode;
                        poly->g0 = (char)(rgbCode >> 8);
                        poly->b0 = (char)(rgbCode >> 0x10);
                        poly->code = (char)(rgbCode >> 0x18);
                        poly->clut = clut;
                        /* Corner 0: point on the bottom edge, point on the top edge, then between the two */
                        partX0 = part->cdp_x;
                        if (partX0 == 0) {
                            bottom0 = bottomLeft;
                        }
                        else {
                            u0 = (int)partX0;
                            if (width16 == u0) {
                                bottom0 = bottomRight;
                            }
                            else {
                                bX0 = blX;
                                if (brX != blX) {
                                    bX0 = (short)((((int)brX - (int)blX) * u0) / width16) + blX;
                                }
                                bY0 = blY;
                                if (brY != blY) {
                                    bY0 = (short)((((int)brY - (int)blY) * u0) / width16) + blY;
                                }
                                bottom0 = CONCAT22(bY0,bX0);
                            }
                        }
                        if (partX0 == 0) {
                            top0 = topLeft;
                        }
                        else {
                            u0top = (int)partX0;
                            if (width16 == u0top) {
                                top0 = topRight;
                            }
                            else {
                                tX0 = tlX;
                                if (trX != tlX) {
                                    tX0 = (short)((((int)trX - (int)tlX) * u0top) / width16) + tlX;
                                }
                                tY0 = tlY;
                                if (trY != tlY) {
                                    tY0 = (short)((((int)trY - (int)tlY) * u0top) / width16) + tlY;
                                }
                                top0 = CONCAT22(tY0,tX0);
                            }
                        }
                        if (part->cdp_y == 0) {
                            point0 = top0;
                        }
                        else {
                            v0 = (int)part->cdp_y;
                            if (height16 == v0) {
                                point0 = bottom0;
                            }
                            else {
                                bottomX0 = (short)bottom0;
                                px0 = (short)top0;
                                WORD_AT(point0, 0) = px0;
                                if (px0 != bottomX0) {
                                    WORD_AT(point0, 0) = px0 + (short)((((int)bottomX0 - (int)px0) * v0) / height16);
                                }
                                bottomY0 = (short)(bottom0 >> 0x10);
                                py0 = (short)(top0 >> 0x10);
                                if (py0 != bottomY0) {
                                    py0 += (short)((((int)bottomY0 - (int)py0) * v0) / height16);
                                }
                                point0 = CONCAT22(py0,(short)point0);
                            }
                        }
                        poly->x0 = (short)point0;
                        poly->y0 = (short)(point0 >> 0x10);
                        /* Corner 1, top right */
                        u1 = (uint)part->cdp_width + (int)part->cdp_x;
                        if (u1 == 0) {
                            bottom1 = bottomLeft;
                        }
                        else if (width16 == u1) {
                            bottom1 = bottomRight;
                        }
                        else {
                            bX1 = blX;
                            if (brX != blX) {
                                bX1 = (short)((((int)brX - (int)blX) * u1) / width16) + blX;
                            }
                            bY1 = blY;
                            if (brY != blY) {
                                bY1 = (short)((((int)brY - (int)blY) * u1) / width16) + blY;
                            }
                            bottom1 = CONCAT22(bY1,bX1);
                        }
                        if (u1 == 0) {
                            top1 = topLeft;
                        }
                        else if (width16 == u1) {
                            top1 = topRight;
                        }
                        else {
                            tX1 = tlX;
                            if (trX != tlX) {
                                tX1 = (short)((((int)trX - (int)tlX) * u1) / width16) + tlX;
                            }
                            tY1 = tlY;
                            if (trY != tlY) {
                                tY1 = (short)((((int)trY - (int)tlY) * u1) / width16) + tlY;
                            }
                            top1 = CONCAT22(tY1,tX1);
                        }
                        if (part->cdp_y == 0) {
                            point1 = top1;
                        }
                        else {
                            v1 = (int)part->cdp_y;
                            if (height16 == v1) {
                                point1 = bottom1;
                            }
                            else {
                                bottomX1 = (short)bottom1;
                                px1 = (short)top1;
                                WORD_AT(point1, 0) = px1;
                                if (px1 != bottomX1) {
                                    WORD_AT(point1, 0) = px1 + (short)((((int)bottomX1 - (int)px1) * v1) / height16);
                                }
                                bottomY1 = (short)(bottom1 >> 0x10);
                                py1 = (short)(top1 >> 0x10);
                                if (py1 != bottomY1) {
                                    py1 += (short)((((int)bottomY1 - (int)py1) * v1) / height16);
                                }
                                point1 = CONCAT22(py1,(short)point1);
                            }
                        }
                        poly->x1 = (short)point1;
                        poly->y1 = (short)(point1 >> 0x10);
                        /* Corner 2, bottom left */
                        partX2 = part->cdp_x;
                        if (partX2 == 0) {
                            bottom2 = bottomLeft;
                        }
                        else {
                            u2 = (int)partX2;
                            if (width16 == u2) {
                                bottom2 = bottomRight;
                            }
                            else {
                                bX2 = blX;
                                if (brX != blX) {
                                    bX2 = (short)((((int)brX - (int)blX) * u2) / width16) + blX;
                                }
                                bY2 = blY;
                                if (brY != blY) {
                                    bY2 = (short)((((int)brY - (int)blY) * u2) / width16) + blY;
                                }
                                bottom2 = CONCAT22(bY2,bX2);
                            }
                        }
                        if (partX2 == 0) {
                            top2 = topLeft;
                        }
                        else {
                            u2top = (int)partX2;
                            if (width16 == u2top) {
                                top2 = topRight;
                            }
                            else {
                                tX2 = tlX;
                                if (trX != tlX) {
                                    tX2 = (short)((((int)trX - (int)tlX) * u2top) / width16) + tlX;
                                }
                                tY2 = tlY;
                                if (trY != tlY) {
                                    tY2 = (short)((((int)trY - (int)tlY) * u2top) / width16) + tlY;
                                }
                                top2 = CONCAT22(tY2,tX2);
                            }
                        }
                        v2 = (uint)part->cdp_height + (int)part->cdp_y;
                        if (v2 == 0) {
                            point2 = top2;
                        }
                        else if (height16 == v2) {
                            point2 = bottom2;
                        }
                        else {
                            bottomX2 = (short)bottom2;
                            px2 = (short)top2;
                            WORD_AT(point2, 0) = px2;
                            if (px2 != bottomX2) {
                                WORD_AT(point2, 0) = px2 + (short)((((int)bottomX2 - (int)px2) * v2) / height16);
                            }
                            bottomY2 = (short)(bottom2 >> 0x10);
                            py2 = (short)(top2 >> 0x10);
                            if (py2 != bottomY2) {
                                py2 += (short)((((int)bottomY2 - (int)py2) * v2) / height16);
                            }
                            point2 = CONCAT22(py2,(short)point2);
                        }
                        poly->x2 = (short)point2;
                        poly->y2 = (short)(point2 >> 0x10);
                        /* Corner 3, bottom right */
                        u3 = (uint)part->cdp_width + (int)part->cdp_x;
                        if (u3 == 0) {
                            bottom3 = bottomLeft;
                        }
                        else if (width16 == u3) {
                            bottom3 = bottomRight;
                        }
                        else {
                            bX3 = blX;
                            if (brX != blX) {
                                bX3 = (short)((((int)brX - (int)blX) * u3) / width16) + blX;
                            }
                            bY3 = blY;
                            if (brY != blY) {
                                bY3 = (short)((((int)brY - (int)blY) * u3) / width16) + blY;
                            }
                            bottom3 = CONCAT22(bY3,bX3);
                        }
                        if (u3 == 0) {
                            top3 = topLeft;
                        }
                        else if (width16 == u3) {
                            top3 = topRight;
                        }
                        else {
                            tX3 = tlX;
                            if (trX != tlX) {
                                tX3 = (short)((((int)trX - (int)tlX) * u3) / width16) + tlX;
                            }
                            tY3 = tlY;
                            if (trY != tlY) {
                                tY3 = (short)((((int)trY - (int)tlY) * u3) / width16) + tlY;
                            }
                            top3 = CONCAT22(tY3,tX3);
                        }
                        v3 = (uint)part->cdp_height + (int)part->cdp_y;
                        if (v3 == 0) {
                            point3 = top3;
                        }
                        else if (height16 == v3) {
                            point3 = bottom3;
                        }
                        else {
                            px3 = (short)top3;
                            bottomX3 = (short)bottom3;
                            WORD_AT(point3, 0) = px3;
                            if (bottomX3 != px3) {
                                WORD_AT(point3, 0) = px3 + (short)((((int)bottomX3 - (int)px3) * v3) / height16);
                            }
                            py3 = (short)(top3 >> 0x10);
                            bottomY3 = (short)(bottom3 >> 0x10);
                            if (bottomY3 != py3) {
                                py3 += (short)((((int)bottomY3 - (int)py3) * v3) / height16);
                            }
                            point3 = CONCAT22(py3,(short)point3);
                        }
                        poly->x3 = (short)point3;
                        poly->y3 = (short)(point3 >> 0x10);
                        if (((image->cdu_image).cdi_flags & 0x40) == 0) {
                            tpage = slot->dcs_tpage;
                            if ((pixc & 1) == 0) {
                                /* 0x20 = half transparent */
                                tpage |= 0x20;
                            }
                            poly->tpage = tpage;
                            u16LastTPage = poly->tpage;
                            poly->u0 = slot->dcs_u;
                            poly->v0 = slot->dcs_v;
                            poly->u1 = part->cdp_width + slot->dcs_u + 0xff;
                            poly->v1 = slot->dcs_v;
                            poly->u2 = slot->dcs_u;
                            poly->v2 = part->cdp_height + slot->dcs_v + 0xff;
                            poly->u3 = part->cdp_width + slot->dcs_u + 0xff;
                            poly->v3 = part->cdp_height + slot->dcs_v + 0xff;
                            slot = slot->dcs_prev;
                        }
                        else {
                            tpage2 = tex->dti_tpage;
                            if ((pixc & 1) == 0) {
                                tpage2 |= 0x20;
                            }
                            poly->tpage = tpage2;
                            u16LastTPage = poly->tpage;
                            poly->u0 = tex->dti_u;
                            poly->v0 = tex->dti_v;
                            poly->u1 = part->cdp_width + tex->dti_u + 0xff;
                            poly->v1 = tex->dti_v;
                            poly->u2 = tex->dti_u;
                            poly->v2 = part->cdp_height + tex->dti_v + 0xff;
                            poly->u3 = part->cdp_width + tex->dti_u + 0xff;
                            poly->v3 = part->cdp_height + tex->dti_v + 0xff;
                            tex++;
                        }
                        polyB = poly + 1;
                        part++;
                        *pCelListTailA = (uint)poly;
                        /* Second copy for draw list B */
                        n = 10;
                        dst = &polyB->tag;
                        pCelListTailA = &poly->tag;
                        for (; n != 0; n--) {
                            *dst = poly->tag;
                            poly = (POLY_FT4 *)&poly->r0;
                            dst++;
                        }
                        *pCelListTailB = (uint)polyB;
                        dataOffset = part->cdp_dataOffset;
                        poly = (POLY_FT4 *)pPrimBufCursor;
                        pCelListTailB = &polyB->tag;
                    }
                }
            }
        }
    }
}

/* 0x444410
   TV static for a palette: fills it with the static palette, which moves on one step per tick (4 groups of 4
   colours)
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E088 */
void RezzifyPLUT(ushort *plut)
{
    int n;
    ushort *src;
    ushort *dst;
    ushort first0;
    ushort first1;
    ushort first2;
    ushort first3;

    first3 = auStaticPlut[0xc];
    first2 = auStaticPlut[8];
    first1 = auStaticPlut[4];
    first0 = auStaticPlut[0];
    if (uTimer != uStaticPlutTime) {
        uStaticPlutTime = uTimer;
        auStaticPlut[0] = auStaticPlut[1];
        auStaticPlut[1] = auStaticPlut[2];
        auStaticPlut[2] = auStaticPlut[3];
        auStaticPlut[3] = first0;
        auStaticPlut[4] = auStaticPlut[5];
        auStaticPlut[5] = auStaticPlut[6];
        auStaticPlut[6] = auStaticPlut[7];
        auStaticPlut[7] = first1;
        auStaticPlut[8] = auStaticPlut[9];
        auStaticPlut[9] = auStaticPlut[10];
        auStaticPlut[10] = auStaticPlut[0xb];
        auStaticPlut[0xb] = first2;
        auStaticPlut[0xc] = auStaticPlut[0xd];
        auStaticPlut[0xd] = auStaticPlut[0xe];
        auStaticPlut[0xe] = auStaticPlut[0xf];
        auStaticPlut[0xf] = first3;
    }
    src = auStaticPlut;
    dst = plut + 1;
    for (n = 7; n != 0; n--) {
        *(uint *)dst = *(uint *)src;
        src += 2;
        dst += 2;
    }
    plut[-1] = 0xffff;
}

/* 0x444530
   TV static for the palettes of the current frame of an object
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E280 */
void GOB_RezzifyObject(GXObject *obj)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;

    if ((-1 < obj->gob_currentFrameIndex) && (frame = GOB_GetCurrentFrame(obj), frame != NULL)) {
        /* One palette for the whole object */
        if (obj->gob_plut != NULL) {
            RezzifyPLUT(obj->gob_plut);
            return;
        }
        ppImage = frame->gxfrm_images;
        if (ppImage != NULL) {
            img = *ppImage;
            while (img != NULL) {
                img = *ppImage;
                ppImage++;
                if (0 < (img->gximg_image->cdu_image).cdi_width) {
                    /* Else the palette of each part */
                    RezzifyPLUT(img->gximg_plut);
                }
                img = *ppImage;
            }
        }
    }
}

/* 0x444590
   Normal draw function: draws the current frame at the position of the object, no scale, no rotation
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E32C */
void GOB_DisplayObject(GXObject *obj)
{
    CD_UIMAGE *image;
    GXObFrame *frame;
    int objX;
    int objY;
    int y;
    E_OB flipFlags;
    int moveY;
    uint signY;
    uint signX;
    ushort *plut;
    int x;
    int moveX;
    short interpDy;
    short interpDx;
    GXObImage **ppImage;
    int edgeX;
    uint offset;
    int edgeY;
    uint pixc;
    E_OB imgFlags;
    E_OB gobFlags;
    int height;
    int width;
    int offY;
    GXObImage *img;
    uint objPixc;
    ushort *objPlut;

    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objPixc = obj->gob_pixc;
    objPlut = obj->gob_plut;
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    /* Interpolation delta: half the movement since last frame (only if moved < 100 px) */
    if (((obj->gob_flags2 & OB2_NO_INTERPOLATION) == 0) && (obj->gob_lastShown - uTimer == -1)) {
        moveX = obj->gob_xpos - obj->gob_last_x;
        if (moveX < 0) {
            moveX += 0x10000;
        }
        interpDx = (short)(moveX >> 0x11) - i16CamHalfDX;
        moveY = obj->gob_ypos - obj->gob_last_y;
        if (moveY < 0) {
            moveY += 0x10000;
        }
        interpDy = (short)(moveY >> 0x11) - i16CamHalfDY;
        signY = (int)interpDy >> 0x1f;
        signX = (int)interpDx >> 0x1f;
        if ((int)(((((int)interpDy ^ signY) - signY) - signX) + ((int)interpDx ^ signX)) < 0x65)
        goto LAB_0044467c;
    }
    interpDx = 0;
    interpDy = 0;
LAB_0044467c:
    ppImage = frame->gxfrm_images;
    img = *ppImage;
    do {
        if (img == NULL) {
            return;
        }
        ppImage++;
        image = img->gximg_image;
        imgFlags = img->gximg_flags;
        width = (image->cdu_image).cdi_width;
        gobFlags = obj->gob_flags;
        height = (image->cdu_image).cdi_height;
        if (image->cdu_parts[0].cdp_dataOffset != 0) {
            offset = img->gximg_offset;
            if ((imgFlags & OB_FLIPX) == 0) {
                x = (image->cdu_image).cdi_xOffset;
            }
            else {
                x = width - (image->cdu_image).cdi_xOffset;
            }
            if ((gobFlags & OB_FLIPX) == 0) {
                x = x + (offset & 0xffff0000) + objX;
            }
            else {
                x = (objX - x) - (offset & 0xffff0000);
            }
            flipFlags = gobFlags ^ imgFlags;
            if ((flipFlags & OB_FLIPX) == 0) {
                edgeX = x;
                if (-1 < width + x) goto joined_r0x0044473b;
            }
            else if (-1 < x) {
                edgeX = x - width;
joined_r0x0044473b:
                /* Cull against the 320x240 screen (hard-coded 0x1400000 / 0xf00000) */
                if (edgeX < 0x1400000) {
                    if ((imgFlags & OB_FLIPY) == 0) {
                        offY = (image->cdu_image).cdi_yOffset;
                    }
                    else {
                        offY = height - (image->cdu_image).cdi_yOffset;
                    }
                    if ((gobFlags & OB_FLIPY) == 0) {
                        y = offY + offset * 0x10000 + objY;
                    }
                    else {
                        y = (objY - offY) + offset * -0x10000;
                    }
                    if ((flipFlags & OB_FLIPY) == 0) {
                        edgeY = y;
                        if (-1 < height + y) goto joined_r0x0044479d;
                    }
                    else if (-1 < y) {
                        edgeY = y - height;
joined_r0x0044479d:
                        if (edgeY < 0xf00000) {
                            pixc = objPixc;
                            if (objPixc == 0) {
                                pixc = img->gximg_pixc;
                            }
                            if (objPlut == NULL) {
                                plut = img->gximg_plut;
                            }
                            else {
                                plut = objPlut;
                            }
                            DRAW_AddImageCels(image,(short)((uint)x >> 0x10),(short)((uint)y >> 0x10),plut,pixc, flipFlags,interpDx,interpDy);
                        }
                    }
                }
            }
        }
        img = *ppImage;
    } while (true);
}

/* 0x444800
   Filled rectangle (16.16 pixels); colour RGB555 with red on top, pixc & 0x8080 = half transparent. cel is not
   used on PC
   [OFFICIAL_ALPHA] name verified against alpha 0x5954 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x05954
   3DO retail (LaunchMe) address: 0x06C58 */
void DrawARect(void *cel, int x, int y, int w, int h, uint rgb555, uint pixc)
{
    TILE *tile;
    DR_MODE *mode;
    uint size;
    TILE *tileB;
    uchar copyB;
    uchar copyCode;
    uchar copyG;
    short copyXy;
    DR_MODE *modeB;

    if (pPrimBufEnd < pPrimBufCursor + 8) {
        tile = (TILE *)pPrimBufStart;
        pPrimBufCursor = pPrimBufStart + 8;
    }
    else {
        tile = (TILE *)pPrimBufCursor;
        pPrimBufCursor += 8;
    }
    if (pPrimBufEnd < pPrimBufCursor + 6) {
        mode = (DR_MODE *)pPrimBufStart;
        pPrimBufCursor = pPrimBufStart + 6;
    }
    else {
        mode = (DR_MODE *)pPrimBufCursor;
        pPrimBufCursor += 6;
    }
    /* TILE primitive with its own drawing mode, both lists */
    SetDrawMode(mode,1,1,0);
    u16LastTPage = 0;
    tile->code = '`';
    tile->x0 = (short)((uint)x >> 0x10);
    tile->y0 = (short)((uint)y >> 0x10);
    tile->w = (short)((uint)w >> 0x10);
    tile->h = (short)((uint)h >> 0x10);
    tile->r0 = (byte)(rgb555 >> 7) & 0xf8;
    tile->g0 = (byte)(rgb555 >> 2) & 0xf8;
    tile->b0 = (char)rgb555 << 3;
    if ((pixc & 0x8080) != 0) {
        /* Half transparent */
        tile->code |= 2;
    }
    /* Copy for the second list */
    modeB = mode + 1;
    mode->tag = (uint)tile;
    *pCelListTailA = (uint)mode;
    pCelListTailA = &tile->tag;
    modeB->tag = mode->tag;
    mode[1].code[0] = mode->code[0];
    tileB = tile + 1;
    mode[1].code[1] = mode->code[1];
    tileB->tag = tile->tag;
    copyG = tile->g0;
    copyB = tile->b0;
    copyCode = tile->code;
    tile[1].r0 = tile->r0;
    tile[1].g0 = copyG;
    tile[1].b0 = copyB;
    tile[1].code = copyCode;
    copyXy = tile->y0;
    tile[1].x0 = tile->x0;
    tile[1].y0 = copyXy;
    copyXy = tile->h;
    tile[1].w = tile->w;
    tile[1].h = copyXy;
    modeB->tag = (uint)tileB;
    *pCelListTailB = (uint)modeB;
    pCelListTailB = &tileB->tag;
}
