#include "gex.h"

/* Point on the screen in pixels */
typedef struct CelPoint {
    short x;
    short y;
} CelPoint;

/* What the polygons of an image have in common */
typedef struct CelStyle {
    PartTextures textures;
    uint pixc;
    uint rgb;
    ushort clut;
} CelStyle;

/* A longer half way in one frame is a jump and not a movement */
#define MAX_HALF_STEP 100
/* RezzifyPLUT: colours that change, all but the first and the last of 16 */
#define NUM_STATIC_COLOURS 14

/* Inlined in the original: half of the way since the last frame in pixels, for the second draw list. 0 if the object was
   not shown in the last frame or jumped */
static inline void GOB_GetHalfStep(GXObject *obj, short *dx, short *dy)
{
    if ((obj->gob_flags2 & OB2_NO_INTERPOLATION) == 0 && (uint)obj->gob_lastShown == uTimer - 1) {
        *dx = GEX_POS_PIXEL(obj->gob_xpos - obj->gob_last_x) / 2 - i16CamHalfDX;
        *dy = GEX_POS_PIXEL(obj->gob_ypos - obj->gob_last_y) / 2 - i16CamHalfDY;
        if (abs(*dx) + abs(*dy) <= MAX_HALF_STEP) {
            return;
        }
    }
    *dx = 0;
    *dy = 0;
}

/* Inlined in the original: the point pos/size of the way from a to b */
static inline CelPoint GOB_PointBetween(CelPoint a, CelPoint b, int pos, int size)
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
static inline CelPoint GOB_PointInQuad(const CelPoint *quad, int x, int y, int width, int height)
{
    CelPoint topPoint;
    CelPoint bottomPoint;

    topPoint = GOB_PointBetween(quad[0], quad[1], x, width);
    bottomPoint = GOB_PointBetween(quad[2], quad[3], x, width);
    return GOB_PointBetween(topPoint, bottomPoint, y, height);
}

/* Inlined in the original: colour, texture and palette of an image. The settings of the object win over those of the
   image */
static inline CelStyle GOB_GetCelStyle(GXObject *obj, GXObImage *img)
{
    CelStyle style;

    style.pixc = obj->gob_pixc != 0 ? (uint)obj->gob_pixc : img->gximg_pixc;
    style.rgb = DRAW_PixcToRGB(style.pixc);
    style.textures = DRAW_FindTextures(img->gximg_image);
    style.clut = 0;
    if ((img->gximg_image->cdu_image.cdi_flags & IMG_DEPTH_MASK) != TEX_16BIT) {
        style.clut = DRAW_CacheClut(obj->gob_plut != NULL ? obj->gob_plut : img->gximg_plut);
    }
    return style;
}

/* Inlined in the original: polygon for the next part of an image, still without its place on the screen */
static inline POLY_FT4 *GOB_NewPartPoly(CelStyle *style, CD_IMAGEPART *part)
{
    POLY_FT4 *poly;
    DrawTexInfo tex;

    poly = DRAW_AllocPrim(2 * sizeof(POLY_FT4));
    poly->tag.r0 = RGB24_R(style->rgb);
    poly->tag.g0 = RGB24_G(style->rgb);
    poly->tag.b0 = RGB24_B(style->rgb);
    poly->tag.code = (style->pixc & PIXC_TRANSPARENT) != 0 ? PRIM_POLY_FT4 | PRIM_TRANSPARENT : PRIM_POLY_FT4;
    poly->clut = style->clut;
    tex = DRAW_NextTexture(&style->textures, style->pixc);
    poly->tpage = tex.dti_tpage;
    u16LastTPage = tex.dti_tpage;
    DRAW_SetPolyTexture(poly, tex.dti_u, tex.dti_v, tex.dti_u + part->cdp_width - 1, tex.dti_v + part->cdp_height - 1);
    return poly;
}

/* Inlined in the original: the corners of one part of a width x height image that is stretched over a quad */
static inline void GOB_SetPartCorners(POLY_FT4 *poly, const CelPoint *quad, CD_IMAGEPART *part, int width, int height)
{
    CelPoint point;
    int left;
    int right;
    int top;
    int bottom;

    left = part->cdp_x;
    right = left + part->cdp_width;
    top = part->cdp_y;
    bottom = top + part->cdp_height;
    point = GOB_PointInQuad(quad, left, top, width, height);
    poly->x0 = point.x;
    poly->y0 = point.y;
    point = GOB_PointInQuad(quad, right, top, width, height);
    poly->x1 = point.x;
    poly->y1 = point.y;
    point = GOB_PointInQuad(quad, left, bottom, width, height);
    poly->x2 = point.x;
    poly->y2 = point.y;
    point = GOB_PointInQuad(quad, right, bottom, width, height);
    poly->x3 = point.x;
    poly->y3 = point.y;
}

/* 0x441130
   Memory for the primitives (ring: allocation wraps to the start) */
void DRAW_InitPrimBuffer(void)
{
    if (pPrimBufStart == NULL) {
        pPrimBufStart = calloc(1, PRIM_BUFFER_SIZE);
        if (pPrimBufStart == NULL) {
            ERR_Fatal("Out of memory");
        }
        pPrimBufEnd = pPrimBufStart + PRIM_BUFFER_SIZE;
    }
    pPrimBufCursor = pPrimBufStart;
}

/* Draws the current frame of an object at a place, without scale and angle */
static void GOB_DrawPlain(GXObject *obj, const ObjectPlace *place)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_IMAGE *info;
    ushort *objPlut;
    uint objPixc;
    int objX;
    int objY;
    int x;
    int y;
    int left;
    int top;
    E_OB flip;
    short interpDx;
    short interpDy;

    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objPixc = obj->gob_pixc;
    objPlut = obj->gob_plut;
    objX = place->opl_pos.xy_x;
    objY = place->opl_pos.xy_y;
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        if (img->gximg_image->cdu_nParts == 0) {
            continue;
        }
        info = &img->gximg_image->cdu_image;
        flip = GOB_GetImagePos(obj->gob_flags, img, objX, objY, &x, &y);
        left = (flip & OB_FLIPX) == 0 ? x : x - info->cdi_width;
        top = (flip & OB_FLIPY) == 0 ? y : y - info->cdi_height;
        /* Only what is on the screen */
        if (left + info->cdi_width < 0 || left >= GEX_POS(SCREEN_WIDTH) || top + info->cdi_height < 0 ||
            top >= GEX_POS(SCREEN_HEIGHT)) {
            continue;
        }
        DRAW_AddImageCels(img->gximg_image, (short)GEX_POS_PIXEL(x), (short)GEX_POS_PIXEL(y),
                          objPlut != NULL ? objPlut : img->gximg_plut, objPixc != 0 ? (uint)objPixc : img->gximg_pixc,
                          flip, interpDx, interpDy);
    }
}

/* With scale */
static void GOB_DrawScaled(GXObject *obj, const ObjectPlace *place)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    CelStyle style;
    POLY_FT4 *poly;
    int objX;
    int objY;
    int left;
    int right;
    int top;
    int bottom;
    int width;
    int height;
    int old;
    E_OB flip;
    short interpDx;
    short interpDy;

    if (place->opl_xScale == FIXED(1) && place->opl_yScale == FIXED(1)) {
        GOB_DrawPlain(obj, place);
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objX = place->opl_pos.xy_x;
    objY = place->opl_pos.xy_y;
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    if (frame->gxfrm_images == NULL) {
        return;
    }
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        image = img->gximg_image;
        if (image->cdu_nParts == 0) {
            continue;
        }
        /* Rectangle of the image on the screen */
        flip = GOB_GetImagePos(obj->gob_flags, img, objX, objY, &left, &top);
        if ((flip & OB_FLIPX) != 0) {
            left -= image->cdu_image.cdi_width;
        }
        if ((flip & OB_FLIPY) != 0) {
            top -= image->cdu_image.cdi_height;
        }
        right = left + image->cdu_image.cdi_width;
        bottom = top + image->cdu_image.cdi_height;
        /* Scale around the position of the object */
        if (place->opl_xScale != FIXED(1)) {
            left = objX + UTL_FixedMul(left - objX, place->opl_xScale);
            right = objX + UTL_FixedMul(right - objX, place->opl_xScale);
        }
        if (place->opl_yScale != FIXED(1)) {
            top = objY + UTL_FixedMul(top - objY, place->opl_yScale);
            bottom = objY + UTL_FixedMul(bottom - objY, place->opl_yScale);
        }
        left = GEX_POS_PIXEL(left);
        right = GEX_POS_PIXEL(right);
        top = GEX_POS_PIXEL(top);
        bottom = GEX_POS_PIXEL(bottom);
        if (left >= SCREEN_WIDTH || right < 0 || top >= SCREEN_HEIGHT || bottom < 0) {
            continue;
        }
        style = GOB_GetCelStyle(obj, img);
        if ((flip & OB_FLIPX) != 0) {
            old = left;
            left = right;
            right = old;
        }
        if ((flip & OB_FLIPY) != 0) {
            old = top;
            top = bottom;
            bottom = old;
        }
        /* Large images have several parts */
        width = GEX_POS_PIXEL(image->cdu_image.cdi_width);
        height = GEX_POS_PIXEL(image->cdu_image.cdi_height);
        for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
            poly = GOB_NewPartPoly(&style, part);
            DRAW_SetPolyRect(poly, left + part->cdp_x * (right - left) / width,
                             top + part->cdp_y * (bottom - top) / height,
                             left + (part->cdp_x + part->cdp_width) * (right - left) / width,
                             top + (part->cdp_y + part->cdp_height) * (bottom - top) / height);
            DRAW_CopyPoly(poly, -interpDx, -interpDy);
            DRAW_LinkPrims(&poly[0].tag, &poly[1].tag);
        }
    }
}

/* With scale and angle */
static void GOB_DrawTurned(GXObject *obj, const ObjectPlace *place)
{
    GXObFrame *frame;
    GXObImage **ppImage;
    GXObImage *img;
    CD_UIMAGE *image;
    CD_IMAGEPART *part;
    CelStyle style;
    POLY_FT4 *poly;
    CelPoint quad[4];
    int cornerX;
    int cornerY;
    int objX;
    int objY;
    int left;
    int top;
    int width;
    int height;
    int corner;
    int i;
    E_OB flip;
    short minX;
    short maxX;
    short minY;
    short maxY;
    short interpDx;
    short interpDy;

    if (place->opl_angle == 0) {
        GOB_DrawScaled(obj, place);
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
        return;
    }
    objX = place->opl_pos.xy_x;
    objY = place->opl_pos.xy_y;
    /* More than 256 pixels outside the screen */
    if (objX <= GEX_POS(-256) || objX >= GEX_POS(SCREEN_WIDTH + 256) || objY <= GEX_POS(-256) ||
        objY >= GEX_POS(SCREEN_HEIGHT + 256)) {
        return;
    }
    GOB_GetHalfStep(obj, &interpDx, &interpDy);
    if (frame->gxfrm_images == NULL) {
        return;
    }
    for (ppImage = frame->gxfrm_images; (img = *ppImage) != NULL; ppImage++) {
        image = img->gximg_image;
        if (image->cdu_nParts == 0) {
            continue;
        }
        /* Rectangle of the image, relative to the position of the object */
        width = image->cdu_image.cdi_width;
        height = image->cdu_image.cdi_height;
        flip = GOB_GetImagePos(obj->gob_flags, img, 0, 0, &left, &top);
        if ((flip & OB_FLIPX) != 0) {
            left -= width;
        }
        if ((flip & OB_FLIPY) != 0) {
            top -= height;
        }
        /* Corners of the rectangle: top left, top right, bottom left, bottom right */
        for (i = 0; i < 4; i++) {
            cornerX = (i & 1) == 0 ? left : left + width;
            cornerY = (i & 2) == 0 ? top : top + height;
            UTL_RotatePoint(&cornerX, &cornerY, place->opl_angle);
            /* Scale after turning */
            if (place->opl_xScale != FIXED(1)) {
                cornerX = UTL_FixedMul(cornerX, place->opl_xScale);
            }
            if (place->opl_yScale != FIXED(1)) {
                cornerY = UTL_FixedMul(cornerY, place->opl_yScale);
            }
            /* Corners of the picture: left and right, top and bottom are exchanged when it is mirrored */
            corner = i;
            if ((flip & OB_FLIPX) != 0) {
                corner ^= 1;
            }
            if ((flip & OB_FLIPY) != 0) {
                corner ^= 2;
            }
            quad[corner].x = (short)GEX_POS_PIXEL(cornerX + objX);
            quad[corner].y = (short)GEX_POS_PIXEL(cornerY + objY);
        }
        /* Is it on the screen? */
        minX = maxX = quad[0].x;
        minY = maxY = quad[0].y;
        for (i = 1; i < 4; i++) {
            minX = min(minX, quad[i].x);
            maxX = max(maxX, quad[i].x);
            minY = min(minY, quad[i].y);
            maxY = max(maxY, quad[i].y);
        }
        if (minX >= SCREEN_WIDTH || maxX < 0 || minY >= SCREEN_HEIGHT || maxY < 0) {
            continue;
        }
        /* Large images have several parts: each gets its share of the quad */
        style = GOB_GetCelStyle(obj, img);
        for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
            poly = GOB_NewPartPoly(&style, part);
            GOB_SetPartCorners(poly, quad, part, GEX_POS_PIXEL(width), GEX_POS_PIXEL(height));
            DRAW_CopyPoly(poly, -interpDx, -interpDy);
            DRAW_LinkPrims(&poly[0].tag, &poly[1].tag);
        }
    }
}

/* 0x441150
   Draws an object scaled (gob_xScale/yScale) and rotated (gob_angle) as POLY_FT4 quads; angle 0 falls back to
   GOB_DisplayObjectScaled.
   [OFFICIAL_ALPHA] PlatformDraw calls it where alpha PlatformDraw calls GOB_DisplayObjectScaleAndRotate; big
   renderer, 35 callers (alpha 30)
   3DO alpha (gex_alpha) address: 0x17B94
   3DO retail (LaunchMe) address: 0x1D1B0 */
void GOB_DisplayObjectScaleAndRotate(GXObject *obj)
{
    ObjectPlace place;

    place = LOOK_GetObjectPlace(obj, obj->gob_xScale, obj->gob_yScale, obj->gob_angle);
    GOB_DrawTurned(obj, &place);
}

/* 0x442DE0
   16.16 fixed-point multiply */
int UTL_FixedMul(int a, int b)
{
    int absA;
    int absB;
    int product;

    absA = abs(a);
    absB = abs(b);
    product = absB * FIXED_INT(absA) + FIXED_INT(absB) * FIXED_FRACTION(absA) +
              FIXED_INT((int)((uint)FIXED_FRACTION(absB) * FIXED_FRACTION(absA)));
    return (b > 0) != (a > 0) ? -product : product;
}

/* 0x442E50
   Rotates (*x, *y) by angle with the sine tables */
void UTL_RotatePoint(int *x, int *y, int angle)
{
    int sin;
    int cos;
    int oldX;
    int oldY;

    sin = UTL_Sin(GEX_ANGLE_STEP(angle));
    cos = UTL_Cos(GEX_ANGLE_STEP(angle));
    oldX = *x;
    oldY = *y;
    *x = UTL_FixedMul(oldX, cos) - UTL_FixedMul(oldY, sin);
    *y = UTL_FixedMul(oldY, cos) + UTL_FixedMul(oldX, sin);
}

/* 0x4432C0
   Draws an object scaled (gob_xScale/gob_yScale) as POLY_FT4 quads; scale 1.0 falls back to GOB_DisplayObject */
void GOB_DisplayObjectScaled(GXObject *obj)
{
    ObjectPlace place;

    place = LOOK_GetObjectPlace(obj, obj->gob_xScale, obj->gob_yScale, 0);
    GOB_DrawScaled(obj, &place);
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
    CelStyle style;
    POLY_FT4 *poly;
    CelPoint quad[4];
    XYPair corners[4];
    int i;

    if (obj->gob_currentFrameIndex < 0) {
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL || frame->gxfrm_images == NULL) {
        return;
    }
    img = frame->gxfrm_images[imageIndex];
    if (img == NULL) {
        return;
    }
    image = img->gximg_image;
    if (image->cdu_nParts == 0) {
        return;
    }
    style = GOB_GetCelStyle(obj, img);
    /* Top left, top right, bottom left, bottom right */
    corners[0].xy_x = x0;
    corners[0].xy_y = y0;
    corners[1].xy_x = x1;
    corners[1].xy_y = y1;
    corners[2].xy_x = x3;
    corners[2].xy_y = y3;
    corners[3].xy_x = x2;
    corners[3].xy_y = y2;
    LOOK_PlaceQuad(obj, corners);
    for (i = 0; i < 4; i++) {
        quad[i].x = (short)GEX_POS_PIXEL(corners[i].xy_x);
        quad[i].y = (short)GEX_POS_PIXEL(corners[i].xy_y);
    }
    /* One textured quad per image part */
    for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
        poly = GOB_NewPartPoly(&style, part);
        GOB_SetPartCorners(poly, quad, part, GEX_POS_PIXEL(image->cdu_image.cdi_width),
                           GEX_POS_PIXEL(image->cdu_image.cdi_height));
        /* The picture in between is the same */
        poly[1] = poly[0];
        DRAW_LinkPrims(&poly[0].tag, &poly[1].tag);
    }
}

/* 0x444410
   TV static for a palette: fills it with the static palette, which moves on one step per tick (4 groups of 4
   colours)
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E088 */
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
    plut[-1] = (ushort)NOT_CACHED;
}

/* 0x444530
   TV static for the palettes of the current frame of an object
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E280 */
void GOB_RezzifyObject(GXObject *obj)
{
    GXObFrame *frame;
    GXObImage **ppImage;

    if (obj->gob_currentFrameIndex < 0) {
        return;
    }
    frame = GOB_GetCurrentFrame(obj);
    if (frame == NULL) {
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
        if ((*ppImage)->gximg_image->cdu_image.cdi_width > 0) {
            RezzifyPLUT((*ppImage)->gximg_plut);
        }
    }
}

/* 0x444590
   Normal draw function: draws the current frame at the position of the object, no scale, no rotation
   [OFFICIAL_RETAIL] retail tracer name; call context matches the PC function
   3DO retail (LaunchMe) address: 0x1E32C */
void GOB_DisplayObject(GXObject *obj)
{
    ObjectPlace place;

    place = LOOK_GetObjectPlace(obj, FIXED(1), FIXED(1), 0);
    GOB_DrawPlain(obj, &place);
}

/* 0x444800
   Filled rectangle (16.16 pixels); colour RGB555 with red on top, pixc & PIXC_TRANSPARENT = half transparent. cel is not
   used on PC
   [OFFICIAL_ALPHA] name verified against alpha 0x5954 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x05954
   3DO retail (LaunchMe) address: 0x06C58 */
void DrawARect(void *cel, int x, int y, int w, int h, uint rgb555, uint pixc)
{
    TILE *tile;
    DR_MODE *mode;

    /* TILE primitive with its own drawing mode, both lists */
    tile = DRAW_AllocPrim(2 * sizeof(TILE));
    mode = DRAW_AllocPrim(2 * sizeof(DR_MODE));
    SetDrawMode(mode, 1, 1, 0);
    u16LastTPage = 0;
    tile->tag.code = PRIM_TILE;
    tile->x0 = (short)GEX_POS_PIXEL(x);
    tile->y0 = (short)GEX_POS_PIXEL(y);
    tile->w = (short)GEX_POS_PIXEL(w);
    tile->h = (short)GEX_POS_PIXEL(h);
    tile->tag.r0 = RECT_COLOUR_R(rgb555);
    tile->tag.g0 = RECT_COLOUR_G(rgb555);
    tile->tag.b0 = RECT_COLOUR_B(rgb555);
    if ((pixc & PIXC_TRANSPARENT) != 0) {
        tile->tag.code |= PRIM_TRANSPARENT;
    }
    mode[1] = mode[0];
    tile[1] = tile[0];
    DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
    DRAW_LinkPrims(&tile[0].tag, &tile[1].tag);
}
