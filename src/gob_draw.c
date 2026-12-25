#include "gex.h"

/* RezzifyPLUT: colours that change */
#define NUM_STATIC_COLOURS 16

/* Next free cel of the list: not flipped, normal size, not mixed with the background */
GexCel *CEL_Add(int x, int y)
{
    GexCel *cel;

    if (pNextCel >= aCels + COUNT_OF(aCels)) {
        /* The original writes behind the list and ends the game later. The last cel is lost here */
        DEBUG_Printf("ERROR:Too many Cels, Table overflow!!!\n");
        pNextCel--;
    }
    cel = pNextCel;
    pNextCel++;
    memset(cel, 0, sizeof(*cel));
    cel->x = x;
    cel->y = y;
    cel->hdx = CEL_ONE;
    cel->vdy = FIXED(1);
    cel->pixc = PIXC_NORMAL;
    return cel;
}

/* One picture of an object. plut and pixc: 0 = those of the picture */
static GexCel *GOB_AddImage(GXObImage *img, int x, int y, ushort *plut, uint pixc)
{
    GexCel *cel;

    cel = CEL_Add(x, y);
    cel->source = &img->gximg_image->cdu_source;
    cel->plut = plut != NULL ? plut : img->gximg_plut;
    cel->pixc = pixc != 0 ? pixc : img->gximg_pixc;
    return cel;
}

/* The pictures of a frame that can be seen, at a place on the screen */
static void GOB_AddFrameCels(GXObFrame *frame, E_OB flags, int xpos, int ypos, ushort *plut, uint pixc)
{
    GXObImage **ppImage;
    GXObImage *img;
    CD_IMAGE *info;
    GexCel *cel;
    E_OB flip;
    int x;
    int y;
    int left;
    int top;

    if (frame->gxfrm_images == NULL) {
        return;
    }
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        info = &img->gximg_image->cdu_image;
        if (info->cdi_width <= 0) {
            continue;
        }
        flip = GOB_GetImagePos(flags, img, xpos, ypos, &x, &y);
        left = (flip & OB_FLIPX) == 0 ? x : x - info->cdi_width;
        top = (flip & OB_FLIPY) == 0 ? y : y - info->cdi_height;
        if (left + info->cdi_width <= 0 || left >= GEX_POS(SCREEN_WIDTH) || top + info->cdi_height <= 0 ||
            top >= GEX_POS(SCREEN_HEIGHT)) {
            continue;
        }
        cel = GOB_AddImage(img, x, y, plut, pixc);
        if ((flip & OB_FLIPX) != 0) {
            cel->hdx = -cel->hdx;
        }
        if ((flip & OB_FLIPY) != 0) {
            cel->vdy = -cel->vdy;
        }
    }
}

/* 0x1E4E0
   Adds the current frame of an object to the cel list, no scale, no rotation */
void GOB_AddObjectCels(GXObject *obj)
{
    GXObFrame *frame;

    frame = GOB_GetCurrentFrame(obj);
    if (frame != NULL) {
        GOB_AddFrameCels(frame, obj->gob_flags, obj->gob_xpos - iCameraXFloored, obj->gob_ypos - iCameraYFloored,
                         obj->gob_plut, obj->gob_pixc);
    }
}

/* 0x1E32C
   Normal draw function
   [OFFICIAL_RETAIL] retail tracer name */
void GOB_DisplayObject(GXObject *obj)
{
    GOB_AddObjectCels(obj);
}

/* 0x1D1B0
   Draws the current frame with the scale and the angle of the object
   [OFFICIAL_RETAIL] retail tracer name */
void GOB_DisplayObjectScaleAndRotate(GXObject *obj)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    GexCel *cel;
    E_OB flip;
    int xpos;
    int ypos;
    int sin;
    int cos;
    int offX;
    int offY;
    int x;
    int y;

    if (obj->gob_currentFrameIndex < 0 || (frame = GOB_GetCurrentFrame(obj)) == NULL || frame->gxfrm_images == NULL) {
        return;
    }
    xpos = obj->gob_xpos - iCameraXFloored;
    ypos = obj->gob_ypos - iCameraYFloored;
    /* More than 256 pixels outside the screen */
    if ((xpos <= GEX_POS(-256) || xpos >= GEX_POS(SCREEN_WIDTH + 256) || ypos <= GEX_POS(-256) ||
         ypos >= GEX_POS(SCREEN_HEIGHT + 256)) &&
        (obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
        return;
    }
    sin = UTL_Sin(GEX_ANGLE_STEP(obj->gob_angle));
    cos = UTL_Cos(GEX_ANGLE_STEP(obj->gob_angle));
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        if (img->gximg_image->cdu_image.cdi_width <= 0) {
            continue;
        }
        /* The corner of the picture, seen from the object: scaled, then turned. A turned object is scaled along the
           axes of the picture, but each axis of the screen has its own scale */
        flip = GOB_GetImagePos(obj->gob_flags, img, 0, 0, &offX, &offY);
        x = UTL_FixMul(UTL_FixMul(offX, obj->gob_xScale), cos) - UTL_FixMul(UTL_FixMul(offY, obj->gob_xScale), sin);
        y = UTL_FixMul(UTL_FixMul(offY, obj->gob_yScale), cos) + UTL_FixMul(UTL_FixMul(offX, obj->gob_yScale), sin);
        cel = GOB_AddImage(img, xpos + x, ypos + y, obj->gob_plut, obj->gob_pixc);
        cel->hdx = CEL_H_FROM_FIXED(UTL_FixMul(cos, obj->gob_xScale));
        cel->hdy = CEL_H_FROM_FIXED(UTL_FixMul(sin, obj->gob_yScale));
        cel->vdx = UTL_FixMul(-sin, obj->gob_xScale);
        cel->vdy = UTL_FixMul(cos, obj->gob_yScale);
        if ((flip & OB_FLIPX) != 0) {
            cel->hdx = -cel->hdx;
            cel->hdy = -cel->hdy;
        }
        if ((flip & OB_FLIPY) != 0) {
            cel->vdx = -cel->vdx;
            cel->vdy = -cel->vdy;
        }
    }
}

/* 0x1DE4C
   Draws image imageIndex of the current frame stretched over four corners on the screen (16.16): top left, top right,
   bottom right, bottom left
   [OFFICIAL_RETAIL] retail tracer name */
void GOB_DisplayCelToQuad(GXObject *obj, int imageIndex, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3)
{
    GXObFrame *frame;
    GXObImage *img;
    GexCel *cel;
    int width;
    int height;

    if (obj->gob_currentFrameIndex < 0 || (frame = GOB_GetCurrentFrame(obj)) == NULL || frame->gxfrm_images == NULL) {
        return;
    }
    img = frame->gxfrm_images[imageIndex];
    if (img == NULL) {
        return;
    }
    width = GEX_POS_PIXEL(img->gximg_image->cdu_image.cdi_width);
    height = GEX_POS_PIXEL(img->gximg_image->cdu_image.cdi_height);
    if (width <= 0 || height <= 0) {
        return;
    }
    cel = GOB_AddImage(img, x0, y0, obj->gob_plut, obj->gob_pixc);
    cel->hdx = CEL_H_FROM_FIXED(x1 - x0) / width;
    cel->hdy = CEL_H_FROM_FIXED(y1 - y0) / width;
    cel->vdx = (x3 - x0) / height;
    cel->vdy = (y3 - y0) / height;
    cel->hddx = CEL_H_FROM_FIXED((x2 - x3) - (x1 - x0)) / (height * width);
    cel->hddy = CEL_H_FROM_FIXED((y2 - y3) - (y1 - y0)) / (height * width);
}

/* 0x54E50
   Adds one image of any frame of the graphics of an object, at a place on the screen */
void GOB_AddImageCel(GXObject *obj, int group, int index, int image, int x, int y, uint pixc)
{
    GXObFrame *frame;
    GXObImage *img;

    frame = GOB_GetAnimFrame(obj->gob_objectLoadData, group, index);
    if (frame == NULL || frame->gxfrm_images == NULL || (img = frame->gxfrm_images[image]) == NULL) {
        return;
    }
    GOB_AddImage(img, x + GEX_POS(img->gximg_xOffset) + img->gximg_image->cdu_image.cdi_xOffset,
                 y + GEX_POS(img->gximg_yOffset) + img->gximg_image->cdu_image.cdi_yOffset, obj->gob_plut, pixc);
}

/* 0x156B4
   Draws the current frame of one parallax object at (x, y) (screen 16.16) if it is on the screen */
void PAR_DrawParaObject(ParaObject *obj, int x, int y)
{
    GXObFrame *frame;

    if (obj->gdo_currentFrameNdx < 0 || obj->gdo_currentFrameGroup < 0) {
        return;
    }
    frame = GOB_GetAnimFrame(obj->gdo_objectLoadData, obj->gdo_currentFrameGroup, obj->gdo_currentFrameNdx);
    if (frame == NULL) {
        obj->gdo_currentFrameNdx = 0;
        frame = GOB_GetAnimFrame(obj->gdo_objectLoadData, obj->gdo_currentFrameGroup, 0);
    }
    if (frame != NULL) {
        GOB_AddFrameCels(frame, obj->gdo_flags, GEX_POS_WHOLE(x), GEX_POS_WHOLE(y), NULL, 0);
    }
}

/* 0x1E088
   TV static for a palette: fills it with the static palette, which moves on one step per tick (4 groups of 4
   colours)
   [OFFICIAL_RETAIL] retail tracer name */
void RezzifyPLUT(ushort *plut)
{
    ushort *group;
    ushort first;

    if (uTimer != uStaticPlutTime) {
        uStaticPlutTime = uTimer;
        for (group = auStaticPlut; group < auStaticPlut + COUNT_OF(auStaticPlut); group += 4) {
            first = group[0];
            group[0] = group[1];
            group[1] = group[2];
            group[2] = group[3];
            group[3] = first;
        }
    }
    memcpy(plut + 1, auStaticPlut, NUM_STATIC_COLOURS * sizeof(ushort));
}

/* 0x1E280
   TV static for the palettes of the current frame of an object
   [OFFICIAL_RETAIL] retail tracer name */
void GOB_RezzifyObject(GXObject *obj)
{
    GXObFrame *frame;
    GXObImage **ppImage;

    if (obj->gob_currentFrameIndex < 0 || (frame = GOB_GetCurrentFrame(obj)) == NULL) {
        return;
    }
    if (obj->gob_plut != NULL) {
        /* One palette for the whole object */
        RezzifyPLUT(obj->gob_plut);
        return;
    }
    if (frame->gxfrm_images == NULL) {
        return;
    }
    /* Else the palette of each image */
    for (ppImage = frame->gxfrm_images; *ppImage != NULL; ppImage++) {
        if ((*ppImage)->gximg_image->cdu_image.cdi_width > 0 && (*ppImage)->gximg_plut != NULL) {
            RezzifyPLUT((*ppImage)->gximg_plut);
        }
    }
}

/* 0x6C58
   Filled rectangle: a cel with one pixel, made as large as needed
   [OFFICIAL_ALPHA] name verified against alpha 0x5954 (also a retail tracer name) */
void DrawARect(int x, int y, int w, int h, uint rgb555, uint pixc)
{
    GexCel *cel;

    cel = CEL_Add(x, y);
    cel->colour = (ushort)rgb555;
    cel->hdx = CEL_H_FROM_FIXED(w);
    cel->vdy = h;
    cel->pixc = pixc;
}

/* 0x8CC4
   Turns and scales all cels of the list around a point */
void UTL_RotateCelList(int cx, int cy, int xFromX, int xFromY, int yFromY, int yFromX)
{
    GexCel *cel;
    int x;
    int y;

    for (cel = aCels; cel < pNextCel; cel++) {
        x = cel->x - cx;
        y = cel->y - cy;
        cel->x = UTL_FixMul(x, xFromX) + UTL_FixMul(y, xFromY) + cx;
        cel->y = UTL_FixMul(x, yFromX) + UTL_FixMul(y, yFromY) + cy;
        x = cel->hdx;
        y = cel->hdy;
        cel->hdx = UTL_FixMul(x, xFromX) + UTL_FixMul(y, xFromY);
        cel->hdy = UTL_FixMul(x, yFromX) + UTL_FixMul(y, yFromY);
        x = cel->vdx;
        y = cel->vdy;
        cel->vdx = UTL_FixMul(x, xFromX) + UTL_FixMul(y, xFromY);
        cel->vdy = UTL_FixMul(x, yFromX) + UTL_FixMul(y, yFromY);
    }
}

/* 0x79D8
   Moves all cels of the list
   [OFFICIAL_RETAIL] retail tracer name */
void UTL_MoveCelList(int dx, int dy)
{
    GexCel *cel;

    for (cel = aCels; cel < pNextCel; cel++) {
        cel->x += dx;
        cel->y += dy;
    }
}
