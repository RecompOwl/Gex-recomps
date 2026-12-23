#include "gex.h"

/* Point on the screen in pixels */
typedef struct CelPoint {
    short x;
    short y;
} CelPoint;

/* Inlined in the original: half of the way since the last frame in pixels, for the second draw list. 0 if the object was
   not shown in the last frame or moved more than 100 pixels */
static __inline void GOB_GetHalfStep(GXObject *obj, short *dx, short *dy)
{
    if ((obj->gob_flags2 & OB2_NO_INTERPOLATION) == 0 && obj->gob_lastShown - uTimer == -1) {
        *dx = ((obj->gob_xpos - obj->gob_last_x) >> 16) / 2 - i16CamHalfDX;
        *dy = ((obj->gob_ypos - obj->gob_last_y) >> 16) / 2 - i16CamHalfDY;
        if (abs(*dx) + abs(*dy) <= 100) {
            return;
        }
    }
    *dx = 0;
    *dy = 0;
}

/* Inlined in the original: the point pos/size of the way from a to b */
static __inline CelPoint GOB_PointBetween(CelPoint a, CelPoint b, int pos, int size)
{
    if (pos == 0) {
        return a;
    }
    if (pos == size) {
        return b;
    }
    if (b.x != a.x) {
        a.x += (b.x - a.x) * pos / size;
    }
    if (b.y != a.y) {
        a.y += (b.y - a.y) * pos / size;
    }
    return a;
}

/* Inlined in the original: where pixel (x, y) of a width x height image lies when the image is stretched over a quad
   (top left, top right, bottom left, bottom right) */
static __inline CelPoint GOB_PointInQuad(const CelPoint *quad, int x, int y, int width, int height)
{
    CelPoint topPoint;
    CelPoint bottomPoint;

    topPoint = GOB_PointBetween(quad[0], quad[1], x, width);
    bottomPoint = GOB_PointBetween(quad[2], quad[3], x, width);
    return GOB_PointBetween(topPoint, bottomPoint, y, height);
}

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
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    DrawCacheSlot *slot;
    DrawTexInfo *tex;
    POLY_FT4 *poly;
    ushort *objPlut;
    IntPoint corners[4];
    CelPoint quad[4];
    CelPoint point;
    int angle;
    int xScale;
    int yScale;
    int objX;
    int objY;
    int offX;
    int offY;
    int left;
    int right;
    int top;
    int bottom;
    int width;
    int height;
    int partRight;
    int partBottom;
    int swap;
    int i;
    uint flags;
    uint flip;
    uint pixc;
    uint rgbCode;
    short minX;
    short maxX;
    short minY;
    short maxY;
    short interpDx;
    short interpDy;
    ushort tpage;
    ushort clut;
    byte depth;
    uchar u;
    uchar v;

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
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    /* Pre-cull: 256 px around the 320x240 screen */
    if (objX < -0xffffff || objX >= 0x2400000 || objY < -0xffffff || objY >= 0x1f00000) {
        return;
    }
    objPlut = obj->gob_plut;
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    if (frame->gxfrm_images == NULL) {
        return;
    }
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        image = img->gximg_image;
        if (image->cdu_parts[0].cdp_dataOffset == 0) {
            continue;
        }
        /* Rectangle of the image on the screen; 0x80000000/0x40000000 = image mirrored, 0x20000000/0x10000000 = object
           mirrored */
        width = image->cdu_image.cdi_width;
        height = image->cdu_image.cdi_height;
        flags = (obj->gob_flags >> 2) | img->gximg_flags;
        offX = (flags & 0x80000000) == 0 ? image->cdu_image.cdi_xOffset : width - image->cdu_image.cdi_xOffset;
        offY = (flags & 0x40000000) == 0 ? image->cdu_image.cdi_yOffset : height - image->cdu_image.cdi_yOffset;
        offX += img->gximg_offset & 0xffff0000;
        offY += img->gximg_offset << 16;
        left = (flags & 0x20000000) == 0 ? objX + offX : objX - offX;
        top = (flags & 0x10000000) == 0 ? objY + offY : objY - offY;
        flip = flags ^ (flags << 2);
        if ((flip & 0x80000000) != 0) {
            left -= width;
        }
        if ((flip & 0x40000000) != 0) {
            top -= height;
        }
        right = left + width;
        bottom = top + height;
        /* Corners relative to the position of the object: top left, top right, bottom left, bottom right */
        corners[0].x = left - objX;
        corners[0].y = top - objY;
        corners[1].x = right - objX;
        corners[1].y = top - objY;
        corners[2].x = left - objX;
        corners[2].y = bottom - objY;
        corners[3].x = right - objX;
        corners[3].y = bottom - objY;
        /* Mirrored images: exchange left and right (1), top and bottom (2) */
        swap = ((flip & 0x80000000) != 0 ? 1 : 0) | ((flip & 0x40000000) != 0 ? 2 : 0);
        for (i = 0; i < 4; i++) {
            UTL_RotatePoint(&corners[i].x, &corners[i].y, angle);
            /* Scale after turning */
            if (xScale != 0x10000) {
                corners[i].x = UTL_FixedMul(corners[i].x, xScale);
            }
            if (yScale != 0x10000) {
                corners[i].y = UTL_FixedMul(corners[i].y, yScale);
            }
            quad[i ^ swap].x = (short)((corners[i].x + objX) >> 16);
            quad[i ^ swap].y = (short)((corners[i].y + objY) >> 16);
        }
        /* Bounding box of the quad against the 320x240 screen */
        minX = maxX = quad[0].x;
        minY = maxY = quad[0].y;
        for (i = 1; i < 4; i++) {
            if (quad[i].x < minX) {
                minX = quad[i].x;
            }
            if (quad[i].x > maxX) {
                maxX = quad[i].x;
            }
            if (quad[i].y < minY) {
                minY = quad[i].y;
            }
            if (quad[i].y > maxY) {
                maxY = quad[i].y;
            }
        }
        if (minX >= 320 || maxX < 0 || minY >= 240 || maxY < 0) {
            continue;
        }
        /* On the screen: load texture and palette */
        depth = image->cdu_image.cdi_flags & 3;
        width = image->cdu_image.cdi_width >> 16;
        height = image->cdu_image.cdi_height >> 16;
        pixc = obj->gob_pixc != 0 ? obj->gob_pixc : img->gximg_pixc;
        rgbCode = DRAW_PixcToRGB(pixc);
        if ((image->cdu_image.cdi_flags & 0x40) != 0) {
            tex = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
        }
        else if (image->cdu_parts[1].cdp_dataOffset == 0) {
            slot = DRAW_CacheImage(image);
        }
        else {
            slot = DRAW_CacheImageMulti(image);
        }
        if (depth != 2) {
            clut = DRAW_CacheClut(objPlut != NULL ? objPlut : img->gximg_plut);
        }
        rgbCode |= (pixc & 0x8080) == 0 ? 0x2c000000 : 0x2e000000;
        /* Large images have several parts: each gets its share of the quad */
        for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
            poly = (POLY_FT4 *)pPrimBufCursor;
            pPrimBufCursor += 20;
            if (pPrimBufEnd < pPrimBufCursor) {
                poly = (POLY_FT4 *)pPrimBufStart;
                pPrimBufCursor = pPrimBufStart + 20;
            }
            poly->r0 = (uchar)rgbCode;
            poly->g0 = (uchar)(rgbCode >> 8);
            poly->b0 = (uchar)(rgbCode >> 16);
            poly->code = (uchar)(rgbCode >> 24);
            poly->clut = clut;
            partRight = part->cdp_x + part->cdp_width;
            partBottom = part->cdp_y + part->cdp_height;
            point = GOB_PointInQuad(quad, part->cdp_x, part->cdp_y, width, height);
            poly->x0 = point.x;
            poly->y0 = point.y;
            point = GOB_PointInQuad(quad, partRight, part->cdp_y, width, height);
            poly->x1 = point.x;
            poly->y1 = point.y;
            point = GOB_PointInQuad(quad, part->cdp_x, partBottom, width, height);
            poly->x2 = point.x;
            poly->y2 = point.y;
            point = GOB_PointInQuad(quad, partRight, partBottom, width, height);
            poly->x3 = point.x;
            poly->y3 = point.y;
            if ((image->cdu_image.cdi_flags & 0x40) == 0) {
                tpage = slot->dcs_tpage;
                u = slot->dcs_u;
                v = slot->dcs_v;
                slot = slot->dcs_prev;
            }
            else {
                tpage = tex->dti_tpage;
                u = tex->dti_u;
                v = tex->dti_v;
                tex++;
            }
            if ((pixc & 1) == 0) {
                tpage |= 0x20;
            }
            poly->tpage = tpage;
            u16LastTPage = tpage;
            poly->u0 = u;
            poly->v0 = v;
            poly->u1 = u + part->cdp_width - 1;
            poly->v1 = v;
            poly->u2 = u;
            poly->v2 = v + part->cdp_height - 1;
            poly->u3 = u + part->cdp_width - 1;
            poly->v3 = v + part->cdp_height - 1;
            *pCelListTailA = (uint)poly;
            pCelListTailA = &poly->tag;
            /* Second copy for the interpolated half frame */
            poly[1] = poly[0];
            poly[1].x0 -= interpDx;
            poly[1].x1 -= interpDx;
            poly[1].x2 -= interpDx;
            poly[1].x3 -= interpDx;
            poly[1].y0 -= interpDy;
            poly[1].y1 -= interpDy;
            poly[1].y2 -= interpDy;
            poly[1].y3 -= interpDy;
            *pCelListTailB = (uint)&poly[1];
            pCelListTailB = &poly[1].tag;
        }
    }
}

/* 0x442DE0
   16.16 fixed-point multiply */
int UTL_FixedMul(int a, int b)
{
    int absA;
    int absB;
    int r;

    absA = abs(a);
    absB = abs(b);
    r = absB * (absA >> 16) + (absB >> 16) * (absA & 0xffff) + ((int)((absB & 0xffffU) * (absA & 0xffffU)) >> 16);
    if ((b > 0) != (a > 0)) {
        r = -r;
    }
    return r;
}

/* 0x442E50
   Rotates (*x, *y) by angle (0x1000000 = 360 deg) with the sine tables */
void UTL_RotatePoint(int *x, int *y, int angle)
{
    int sin;
    int cos;
    int oldX;
    int oldY;

    sin = UTL_Sin(angle >> 16);
    cos = UTL_Cos(angle >> 16);
    oldX = *x;
    oldY = *y;
    *x = UTL_FixedMul(oldX, cos) - UTL_FixedMul(oldY, sin);
    *y = UTL_FixedMul(oldY, cos) + UTL_FixedMul(oldX, sin);
}

/* 0x4432C0
   Draws an object scaled (gob_xScale/gob_yScale) as POLY_FT4 quads; scale 1.0 falls back to GOB_DisplayObject */
void GOB_DisplayObjectScaled(GXObject *obj)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    DrawCacheSlot *slot;
    DrawTexInfo *tex;
    POLY_FT4 *poly;
    ushort *objPlut;
    int xScale;
    int yScale;
    int objX;
    int objY;
    int offX;
    int offY;
    int left;
    int right;
    int top;
    int bottom;
    int width;
    int height;
    int old;
    uint flags;
    uint flip;
    uint pixc;
    uint rgbCode;
    short interpDx;
    short interpDy;
    ushort tpage;
    ushort clut;
    byte depth;
    uchar u;
    uchar v;

    xScale = obj->gob_xScale;
    yScale = obj->gob_yScale;
    if (xScale == 0x10000 && yScale == 0x10000) {
        GOB_DisplayObject(obj);
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    objPlut = obj->gob_plut;
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    if (frame->gxfrm_images == NULL) {
        return;
    }
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        image = img->gximg_image;
        if (image->cdu_parts[0].cdp_dataOffset == 0) {
            continue;
        }
        /* Rectangle of the image on the screen; 0x80000000/0x40000000 = image mirrored, 0x20000000/0x10000000 = object
           mirrored */
        width = image->cdu_image.cdi_width;
        height = image->cdu_image.cdi_height;
        flags = (obj->gob_flags >> 2) | img->gximg_flags;
        offX = (flags & 0x80000000) == 0 ? image->cdu_image.cdi_xOffset : width - image->cdu_image.cdi_xOffset;
        offY = (flags & 0x40000000) == 0 ? image->cdu_image.cdi_yOffset : height - image->cdu_image.cdi_yOffset;
        offX += img->gximg_offset & 0xffff0000;
        offY += img->gximg_offset << 16;
        left = (flags & 0x20000000) == 0 ? objX + offX : objX - offX;
        top = (flags & 0x10000000) == 0 ? objY + offY : objY - offY;
        flip = flags ^ (flags << 2);
        if ((flip & 0x80000000) != 0) {
            left -= width;
        }
        if ((flip & 0x40000000) != 0) {
            top -= height;
        }
        right = left + width;
        bottom = top + height;
        /* Scale around the position of the object */
        if (xScale != 0x10000) {
            left = objX + UTL_FixedMul(left - objX, xScale);
            right = objX + UTL_FixedMul(right - objX, xScale);
        }
        if (yScale != 0x10000) {
            top = objY + UTL_FixedMul(top - objY, yScale);
            bottom = objY + UTL_FixedMul(bottom - objY, yScale);
        }
        left >>= 16;
        right >>= 16;
        top >>= 16;
        bottom >>= 16;
        /* 320 x 240 screen, fixed */
        if (left >= 320 || right < 0 || top >= 240 || bottom < 0) {
            continue;
        }
        /* On the screen: load texture and palette */
        depth = image->cdu_image.cdi_flags & 3;
        width = image->cdu_image.cdi_width >> 16;
        height = image->cdu_image.cdi_height >> 16;
        pixc = obj->gob_pixc != 0 ? obj->gob_pixc : img->gximg_pixc;
        rgbCode = DRAW_PixcToRGB(pixc);
        if ((flip & 0x80000000) != 0) {
            old = left;
            left = right;
            right = old;
        }
        if ((flip & 0x40000000) != 0) {
            old = top;
            top = bottom;
            bottom = old;
        }
        if ((image->cdu_image.cdi_flags & 0x40) != 0) {
            tex = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
        }
        else if (image->cdu_parts[1].cdp_dataOffset == 0) {
            slot = DRAW_CacheImage(image);
        }
        else {
            slot = DRAW_CacheImageMulti(image);
        }
        if (depth != 2) {
            clut = DRAW_CacheClut(objPlut != NULL ? objPlut : img->gximg_plut);
        }
        rgbCode |= (pixc & 0x8080) == 0 ? 0x2c000000 : 0x2e000000;
        /* Large images have several parts */
        for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
            poly = (POLY_FT4 *)pPrimBufCursor;
            pPrimBufCursor += 20;
            if (pPrimBufEnd < pPrimBufCursor) {
                poly = (POLY_FT4 *)pPrimBufStart;
                pPrimBufCursor = pPrimBufStart + 20;
            }
            poly->r0 = (uchar)rgbCode;
            poly->g0 = (uchar)(rgbCode >> 8);
            poly->b0 = (uchar)(rgbCode >> 16);
            poly->code = (uchar)(rgbCode >> 24);
            poly->clut = clut;
            poly->x0 = poly->x2 = left + part->cdp_x * (right - left) / width;
            poly->x1 = poly->x3 = left + (part->cdp_x + part->cdp_width) * (right - left) / width;
            poly->y0 = poly->y1 = top + part->cdp_y * (bottom - top) / height;
            poly->y2 = poly->y3 = top + (part->cdp_y + part->cdp_height) * (bottom - top) / height;
            if ((image->cdu_image.cdi_flags & 0x40) == 0) {
                tpage = slot->dcs_tpage;
                u = slot->dcs_u;
                v = slot->dcs_v;
                slot = slot->dcs_prev;
            }
            else {
                tpage = tex->dti_tpage;
                u = tex->dti_u;
                v = tex->dti_v;
                tex++;
            }
            if ((pixc & 1) == 0) {
                tpage |= 0x20;
            }
            poly->tpage = tpage;
            u16LastTPage = tpage;
            poly->u0 = u;
            poly->v0 = v;
            poly->u1 = u + part->cdp_width - 1;
            poly->v1 = v;
            poly->u2 = u;
            poly->v2 = v + part->cdp_height - 1;
            poly->u3 = u + part->cdp_width - 1;
            poly->v3 = v + part->cdp_height - 1;
            *pCelListTailA = (uint)poly;
            pCelListTailA = &poly->tag;
            /* Second copy for the interpolated half frame */
            poly[1] = poly[0];
            poly[1].x0 -= interpDx;
            poly[1].x1 -= interpDx;
            poly[1].x2 -= interpDx;
            poly[1].x3 -= interpDx;
            poly[1].y0 -= interpDy;
            poly[1].y1 -= interpDy;
            poly[1].y2 -= interpDy;
            poly[1].y3 -= interpDy;
            *pCelListTailB = (uint)&poly[1];
            pCelListTailB = &poly[1].tag;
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
    GXObFrame *frame;
    GXObImage *img;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    DrawCacheSlot *slot;
    DrawTexInfo *tex;
    POLY_FT4 *poly;
    ushort *plut;
    CelPoint quad[4];
    CelPoint point;
    int width;
    int height;
    int partRight;
    int partBottom;
    uint pixc;
    uint rgbCode;
    ushort tpage;
    ushort clut;
    byte depth;
    uchar u;
    uchar v;

    if (obj->gob_currentFrameIndex < 0) {
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    plut = obj->gob_plut;
    if (frame->gxfrm_images == NULL) {
        return;
    }
    img = frame->gxfrm_images[imageIndex];
    image = img->gximg_image;
    if (image->cdu_parts[0].cdp_dataOffset == 0) {
        return;
    }
    width = image->cdu_image.cdi_width >> 16;
    height = image->cdu_image.cdi_height >> 16;
    depth = image->cdu_image.cdi_flags & 3;
    /* The object's blend setting wins over the image's */
    pixc = obj->gob_pixc != 0 ? obj->gob_pixc : img->gximg_pixc;
    rgbCode = DRAW_PixcToRGB(pixc);
    /* 0x40: already in VRAM, otherwise load it into the cache */
    if ((image->cdu_image.cdi_flags & 0x40) != 0) {
        tex = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
    }
    else if (image->cdu_parts[1].cdp_dataOffset == 0) {
        slot = DRAW_CacheImage(image);
    }
    else {
        slot = DRAW_CacheImageMulti(image);
    }
    /* Everything but 16-bit needs a palette */
    if (depth != 2) {
        clut = DRAW_CacheClut(plut != NULL ? plut : img->gximg_plut);
    }
    /* Corners in whole pixels: top left, top right, bottom left, bottom right */
    quad[0].x = (short)(x0 >> 16);
    quad[0].y = (short)(y0 >> 16);
    quad[1].x = (short)(x1 >> 16);
    quad[1].y = (short)(y1 >> 16);
    quad[2].x = (short)(x3 >> 16);
    quad[2].y = (short)(y3 >> 16);
    quad[3].x = (short)(x2 >> 16);
    quad[3].y = (short)(y2 >> 16);
    rgbCode |= (pixc & 0x8080) == 0 ? 0x2c000000 : 0x2e000000;
    /* One textured quad per image part */
    for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
        poly = (POLY_FT4 *)pPrimBufCursor;
        pPrimBufCursor += 20;
        /* Buffer full: start again at the beginning */
        if (pPrimBufEnd < pPrimBufCursor) {
            poly = (POLY_FT4 *)pPrimBufStart;
            pPrimBufCursor = pPrimBufStart + 20;
        }
        poly->r0 = (uchar)rgbCode;
        poly->g0 = (uchar)(rgbCode >> 8);
        poly->b0 = (uchar)(rgbCode >> 16);
        poly->code = (uchar)(rgbCode >> 24);
        poly->clut = clut;
        partRight = part->cdp_x + part->cdp_width;
        partBottom = part->cdp_y + part->cdp_height;
        point = GOB_PointInQuad(quad, part->cdp_x, part->cdp_y, width, height);
        poly->x0 = point.x;
        poly->y0 = point.y;
        point = GOB_PointInQuad(quad, partRight, part->cdp_y, width, height);
        poly->x1 = point.x;
        poly->y1 = point.y;
        point = GOB_PointInQuad(quad, part->cdp_x, partBottom, width, height);
        poly->x2 = point.x;
        poly->y2 = point.y;
        point = GOB_PointInQuad(quad, partRight, partBottom, width, height);
        poly->x3 = point.x;
        poly->y3 = point.y;
        if ((image->cdu_image.cdi_flags & 0x40) == 0) {
            tpage = slot->dcs_tpage;
            u = slot->dcs_u;
            v = slot->dcs_v;
            slot = slot->dcs_prev;
        }
        else {
            tpage = tex->dti_tpage;
            u = tex->dti_u;
            v = tex->dti_v;
            tex++;
        }
        if ((pixc & 1) == 0) {
            /* 0x20 = half transparent */
            tpage |= 0x20;
        }
        poly->tpage = tpage;
        u16LastTPage = tpage;
        poly->u0 = u;
        poly->v0 = v;
        poly->u1 = u + part->cdp_width - 1;
        poly->v1 = v;
        poly->u2 = u;
        poly->v2 = v + part->cdp_height - 1;
        poly->u3 = u + part->cdp_width - 1;
        poly->v3 = v + part->cdp_height - 1;
        *pCelListTailA = (uint)poly;
        pCelListTailA = &poly->tag;
        /* Second copy for draw list B */
        poly[1] = poly[0];
        *pCelListTailB = (uint)&poly[1];
        pCelListTailB = &poly[1].tag;
    }
}

/* 0x444410
   TV static for a palette: fills it with the static palette, which moves on one step per tick (4 groups of 4
   colours)
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E088 */
void RezzifyPLUT(ushort *plut)
{
    ushort first0;
    ushort first1;
    ushort first2;
    ushort first3;

    first3 = auStaticPlut[12];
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
        auStaticPlut[10] = auStaticPlut[11];
        auStaticPlut[11] = first2;
        auStaticPlut[12] = auStaticPlut[13];
        auStaticPlut[13] = auStaticPlut[14];
        auStaticPlut[14] = auStaticPlut[15];
        auStaticPlut[15] = first3;
    }
    memcpy(plut + 1, auStaticPlut, 14 * sizeof(ushort));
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

    if (obj->gob_currentFrameIndex >= 0 && (frame = GOB_GetCurrentFrame(obj)) != NULL) {
        /* One palette for the whole object */
        if (obj->gob_plut != NULL) {
            RezzifyPLUT(obj->gob_plut);
            return;
        }
        ppImage = frame->gxfrm_images;
        if (ppImage != NULL) {
            while (*ppImage != NULL) {
                img = *ppImage;
                ppImage++;
                if (img->gximg_image->cdu_image.cdi_width > 0) {
                    /* Else the palette of each part */
                    RezzifyPLUT(img->gximg_plut);
                }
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
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_UIMAGE *image;
    ushort *objPlut;
    uint objPixc;
    int objX;
    int objY;
    int x;
    int y;
    int left;
    int top;
    int width;
    int height;
    E_OB imgFlags;
    E_OB gobFlags;
    E_OB flipFlags;
    short interpDx;
    short interpDy;

    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objPixc = obj->gob_pixc;
    objPlut = obj->gob_plut;
    objX = obj->gob_xpos - iCameraXFloored;
    objY = obj->gob_ypos - iCameraYFloored;
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        image = img->gximg_image;
        if (image->cdu_parts[0].cdp_dataOffset == 0) {
            continue;
        }
        width = image->cdu_image.cdi_width;
        height = image->cdu_image.cdi_height;
        gobFlags = obj->gob_flags;
        imgFlags = img->gximg_flags;
        flipFlags = gobFlags ^ imgFlags;
        x = (imgFlags & OB_FLIPX) == 0 ? image->cdu_image.cdi_xOffset : width - image->cdu_image.cdi_xOffset;
        x += img->gximg_offset & 0xffff0000;
        x = (gobFlags & OB_FLIPX) == 0 ? objX + x : objX - x;
        y = (imgFlags & OB_FLIPY) == 0 ? image->cdu_image.cdi_yOffset : height - image->cdu_image.cdi_yOffset;
        y += img->gximg_offset << 16;
        y = (gobFlags & OB_FLIPY) == 0 ? objY + y : objY - y;
        left = (flipFlags & OB_FLIPX) == 0 ? x : x - width;
        top = (flipFlags & OB_FLIPY) == 0 ? y : y - height;
        /* Cull against the 320x240 screen (hard-coded 0x1400000 / 0xf00000) */
        if (left + width < 0 || left >= 0x1400000 || top + height < 0 || top >= 0xf00000) {
            continue;
        }
        DRAW_AddImageCels(image, (short)(x >> 16), (short)(y >> 16), objPlut != NULL ? objPlut : img->gximg_plut,
                          objPixc != 0 ? objPixc : img->gximg_pixc, flipFlags, interpDx, interpDy);
    }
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
    SetDrawMode(mode, 1, 1, 0);
    u16LastTPage = 0;
    tile->code = 0x60;
    tile->x0 = (short)((uint)x >> 16);
    tile->y0 = (short)((uint)y >> 16);
    tile->w = (short)((uint)w >> 16);
    tile->h = (short)((uint)h >> 16);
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
