#include "gex.h"

/* Sizes of the structures in the file */
#define FILE_HIT_AREA_SIZE 16
#define FILE_IMAGE_HEADER_SIZE 20
#define FILE_IMAGE_PART_SIZE 8

/* Hit areas of a frame: a list that ends with HIT_AREA_END */
static GXHitArea *GOB_ConvertHitAreas(LevelPart *part, uint pos)
{
    GXHitArea *areas;
    int n;
    int i;

    if (pos == 0) {
        return NULL;
    }
    areas = PART_Find(part, PS_HIT_AREAS, pos);
    if (areas != NULL) {
        return areas;
    }
    for (n = 0; (int)PART_GetU32(part, pos + n * FILE_HIT_AREA_SIZE) != HIT_AREA_END; n++) {
    }
    areas = PART_AllocShared(part, PS_HIT_AREAS, pos, (n + 1) * sizeof(GXHitArea));
    for (i = 0; i < n; i++) {
        areas[i].gxha_left = PART_GetU32(part, pos + i * FILE_HIT_AREA_SIZE);
        areas[i].gxha_top = PART_GetU32(part, pos + i * FILE_HIT_AREA_SIZE + 4);
        areas[i].gxha_right = PART_GetU32(part, pos + i * FILE_HIT_AREA_SIZE + 8);
        areas[i].gxha_bottom = PART_GetU32(part, pos + i * FILE_HIT_AREA_SIZE + 12);
    }
    areas[n].gxha_left = HIT_AREA_END;
    return areas;
}

/* Tables of points, each with its number of points and then x and y of them */
static GXHotTable *GOB_ConvertHotspots(LevelPart *part, uint pos)
{
    GXHotTable *hotspots;
    uint tablesPos;
    uint tablePos;
    int nTables;
    int nPoints;
    int i;
    int k;

    if (pos == 0) {
        return NULL;
    }
    hotspots = PART_Find(part, PS_HOTSPOTS, pos);
    if (hotspots != NULL) {
        return hotspots;
    }
    hotspots = PART_AllocShared(part, PS_HOTSPOTS, pos, sizeof(*hotspots));
    tablesPos = PART_Follow(part, pos + 4);
    /* The number in the file is the last index */
    nTables = tablesPos != 0 ? PART_GetU32(part, pos) + 1 : 0;
    hotspots->gxhtb_numTables = nTables;
    hotspots->gxhtb_tables = PART_Alloc(part, nTables * sizeof(int *));
    for (i = 0; i < nTables; i++) {
        tablePos = PART_Follow(part, tablesPos + i * 4);
        if (tablePos == 0) {
            continue;
        }
        nPoints = PART_GetU32(part, tablePos);
        PART_GetBytes(part, tablePos, 4 + nPoints * 8);
        hotspots->gxhtb_tables[i] = PART_Alloc(part, (1 + nPoints * 2) * sizeof(int));
        for (k = 0; k < 1 + nPoints * 2; k++) {
            hotspots->gxhtb_tables[i][k] = PART_GetU32(part, tablePos + k * 4);
        }
    }
    return hotspots;
}

/* Heights of the surface of a frame */
static GXContour *GOB_ConvertContour(LevelPart *part, uint pos)
{
    GXContour *contour;

    if (pos == 0) {
        return NULL;
    }
    contour = PART_Find(part, PS_FRAME_CONTOUR, pos);
    if (contour == NULL) {
        contour = PART_AllocShared(part, PS_FRAME_CONTOUR, pos, sizeof(*contour));
        contour->gxcon_xoffset = PART_GetU32(part, pos);
        contour->gxcon_yoffset = PART_GetU32(part, pos + 4);
        contour->gxcon_width = PART_GetU32(part, pos + 8);
        /* The collisions also read the column behind the last one */
        contour->gxcon_data = PART_GetBytes(part, pos + 12, contour->gxcon_width + 1);
    }
    return contour;
}

/* The path of a platform */
ObjPath *PART_ConvertPath(LevelPart *part, uint pos)
{
    ObjPath *path;
    PathPoint *points;
    byte *data;
    int nPoints;
    int lastPoint;
    int i;

    if (pos == 0) {
        return NULL;
    }
    path = PART_Find(part, PS_PATH, pos);
    if (path != NULL) {
        return path;
    }
    path = PART_AllocShared(part, PS_PATH, pos, sizeof(*path));
    /* First the place of the last point, from the start of the path. Then PATH_END, the points and PATH_END again. In
       more than half of the paths the place is one point too low: there a platform that goes backwards leaves the last
       point out */
    lastPoint = PART_GetU16(part, pos) / 2 - 2;
    for (nPoints = 0; (signed char)*PART_GetBytes(part, pos + 4 + nPoints * 2, 1) != PATH_END; nPoints++) {
    }
    if (nPoints == 0) {
        /* A path without points (level 25): one step to nowhere, the platform stays in its place. The original walks out of
           the path */
        points = PART_Alloc(part, 3 * sizeof(PathPoint));
        points[0].pp_dx = PATH_END;
        points[2].pp_dx = PATH_END;
        path->pth_points = &points[1];
        path->pth_lastPoint = path->pth_points;
        return path;
    }
    points = PART_Alloc(part, (nPoints + 2) * sizeof(PathPoint));
    data = PART_GetBytes(part, pos + 2, (nPoints + 2) * 2);
    for (i = 0; i < nPoints + 2; i++) {
        points[i].pp_dx = (signed char)data[i * 2];
        points[i].pp_dy = (signed char)data[i * 2 + 1];
    }
    if (points[0].pp_dx != PATH_END || lastPoint < 0 || lastPoint >= nPoints) {
        ERR_Fatal("Part %d of a level file has a damaged path (position %x)", part->lpt_number, pos);
    }
    path->pth_points = &points[1];
    path->pth_lastPoint = &path->pth_points[lastPoint];
    return path;
}

/* A palette. Its place in the cache is noted in front of the colours, so all users must have the same one */
ushort *PART_ConvertPalette(LevelPart *part, uint pos)
{
    ushort *palette;
    int nWords;
    int i;

    if (pos == 0) {
        return NULL;
    }
    palette = PART_Find(part, PS_PALETTE, pos);
    if (palette == NULL) {
        nWords = PLUT_HEADER + ((byte)PART_GetU16(part, pos) == PLUT_IS_16 ? 16 : 256);
        palette = PART_AllocShared(part, PS_PALETTE, pos, nWords * sizeof(ushort));
        for (i = 0; i < nWords; i++) {
            palette[i] = PART_GetU16(part, pos + i * 2);
        }
    }
    return palette + PLUT_HEADER;
}

/* A picture. The pixels stay in the part */
CD_UIMAGE *PART_ConvertImage(LevelPart *part, uint pos)
{
    CD_UIMAGE *image;
    CD_IMAGEPART *imagePart;
    byte *data;
    uint partPos;
    uint pixelPos;
    int nParts;
    int i;

    if (pos == 0) {
        return NULL;
    }
    image = PART_Find(part, PS_IMAGE, pos);
    if (image != NULL) {
        return image;
    }
    image = PART_AllocShared(part, PS_IMAGE, pos, sizeof(*image));
    data = PART_GetBytes(part, pos, FILE_IMAGE_HEADER_SIZE);
    image->cdu_image.cdi_width = UTL_ReadU32(data);
    image->cdu_image.cdi_height = UTL_ReadU32(data + 4);
    image->cdu_image.cdi_xOffset = UTL_ReadU32(data + 8);
    image->cdu_image.cdi_yOffset = UTL_ReadU32(data + 12);
    image->cdu_image.cdi_flags = data[16];
    image->cdu_image.cdi_cacheSlot = (short)UTL_ReadU16(data + 18);
    /* The list ends with a part without pixels */
    partPos = pos + FILE_IMAGE_HEADER_SIZE;
    for (nParts = 0; PART_GetU16(part, partPos + nParts * FILE_IMAGE_PART_SIZE) != 0; nParts++) {
    }
    image->cdu_nParts = nParts;
    image->cdu_parts = PART_Alloc(part, nParts * sizeof(CD_IMAGEPART));
    pixelPos = partPos + (nParts + 1) * FILE_IMAGE_PART_SIZE;
    image->cdu_size = part->lpt_size - pixelPos;
    image->cdu_pixels = PART_GetBytes(part, pixelPos, 0);
    for (i = 0; i < nParts; i++) {
        data = PART_GetBytes(part, partPos + i * FILE_IMAGE_PART_SIZE, FILE_IMAGE_PART_SIZE);
        imagePart = &image->cdu_parts[i];
        /* In the file it counts from the start of the image */
        imagePart->cdp_offset = (int)(pos + UTL_ReadU16(data) - pixelPos);
        if (imagePart->cdp_offset < 0) {
            ERR_Fatal("Part %d of a level file has a damaged image (position %x)", part->lpt_number, pos);
        }
        imagePart->cdp_width = data[2];
        imagePart->cdp_height = data[3];
        imagePart->cdp_x = (short)UTL_ReadU16(data + 4);
        imagePart->cdp_y = (short)UTL_ReadU16(data + 6);
    }
    return image;
}

/* A picture as part of a frame, with its palette */
static GXObImage *GOB_ConvertFrameImage(LevelPart *part, uint pos)
{
    GXObImage *image;

    image = PART_Find(part, PS_FRAME_IMAGE, pos);
    if (image != NULL) {
        return image;
    }
    image = PART_AllocShared(part, PS_FRAME_IMAGE, pos, sizeof(*image));
    image->gximg_yOffset = (short)PART_GetU16(part, pos);
    image->gximg_xOffset = (short)PART_GetU16(part, pos + 2);
    image->gximg_flags = PART_GetU32(part, pos + 4);
    image->gximg_image = PART_ConvertImage(part, PART_Follow(part, pos + 8));
    image->gximg_pixc = PART_GetU32(part, pos + 16);
    if (image->gximg_image != NULL) {
        image->gximg_plut = PART_ConvertPalette(part, PART_Follow(part, pos + 12));
    }
    return image;
}

static GXObFrame *GOB_ConvertFrame(LevelPart *part, uint pos)
{
    GXObFrame *frame;
    GXObImage *image;
    uint imagesPos;
    int nImages;
    int i;
    int n;

    frame = PART_Find(part, PS_FRAME, pos);
    if (frame != NULL) {
        return frame;
    }
    frame = PART_AllocShared(part, PS_FRAME, pos, sizeof(*frame));
    frame->gxfrm_left = PART_GetU32(part, pos);
    frame->gxfrm_top = PART_GetU32(part, pos + 4);
    frame->gxfrm_right = PART_GetU32(part, pos + 8);
    frame->gxfrm_bottom = PART_GetU32(part, pos + 12);
    frame->gxfrm_hitAreas = GOB_ConvertHitAreas(part, PART_Follow(part, pos + 16));
    frame->gxfrm_hotspots = GOB_ConvertHotspots(part, PART_Follow(part, pos + 20));
    /* These two are only there with their flag */
    if ((frame->gxfrm_left & FRM_HAS_PATH) != 0) {
        frame->gxfrm_path = PART_ConvertPath(part, PART_Follow(part, pos + 28));
    }
    if ((frame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
        frame->gxfrm_contour = GOB_ConvertContour(part, PART_Follow(part, pos + 32));
    }
    imagesPos = PART_Follow(part, pos + 24);
    nImages = PART_CountPointers(part, imagesPos);
    frame->gxfrm_images = PART_Alloc(part, (nImages + 1) * sizeof(GXObImage *));
    n = 0;
    for (i = 0; i < nImages; i++) {
        image = GOB_ConvertFrameImage(part, PART_Follow(part, imagesPos + i * 4));
        if (image->gximg_image != NULL && GOB_ExtraResolve(image->gximg_image)) {
            frame->gxfrm_images[n] = image;
            n++;
        }
    }
    return frame;
}

/* The scripts of the graphics. The file has a list of such lists, but only the first one is used */
static void GOB_ConvertScripts(LevelPart *part, GXLoadObject *data, uint pos)
{
    uint offset;
    uint nTooLate;
    int nScripts;
    int i;

    if (pos == 0) {
        return;
    }
    nTooLate = 1;
    for (nScripts = 0;; nScripts++) {
        offset = PART_GetU32(part, pos + nScripts * 4);
        if (offset == 0 || offset > LAST_LABEL_OFFSET) {
            break;
        }
        nTooLate &= offset;
    }
    /* 16 unused levels (4, 5, 12, 14, 17 to 19, 23 to 26, 38 to 40, 42, 45) have an older format: all offsets are 1 too high,
       and the first script would not start directly behind the list. The original does not know that. There these scripts do
       nonsense and write outside of the object */
    if (nScripts == 0 || PART_GetU32(part, pos) != (nScripts + 1) * 4 + 1u) {
        nTooLate = 0;
    }
    data->gxlob_nScripts = nScripts;
    data->gxlob_scripts = PART_Alloc(part, nScripts * sizeof(byte *));
    for (i = 0; i < nScripts; i++) {
        data->gxlob_scripts[i] = PART_GetBytes(part, pos + PART_GetU32(part, pos + i * 4) - nTooLate, 1);
    }
}

/* 0x40EB70
   Makes the structures of one object graphic from a part: scripts, animations, frames, images */
GXLoadObject *GOB_ResolveObjectData(LevelPart *part, uint pos)
{
    GXLoadObject *data;
    GXAnim *anim;
    uint listPos;
    uint framesPos;
    int i;
    int n;

    if (pos == 0) {
        return NULL;
    }
    data = PART_Find(part, PS_OBJECT_GRAPHICS, pos);
    if (data != NULL) {
        return data;
    }
    data = PART_AllocShared(part, PS_OBJECT_GRAPHICS, pos, sizeof(*data));
    data->gxlob_version = PART_GetU32(part, pos + 8);
    /* Frame counts only if the version is not 0 */
    if (data->gxlob_version != 0) {
        data->gxlob_numAnims = PART_GetU32(part, pos + 12);
        listPos = PART_Follow(part, pos + 16);
        PART_GetBytes(part, listPos, data->gxlob_numAnims * 4);
        data->gxlob_numFrames = PART_Alloc(part, data->gxlob_numAnims * sizeof(int));
        for (i = 0; i < data->gxlob_numAnims; i++) {
            data->gxlob_numFrames[i] = PART_GetU32(part, listPos + i * 4);
        }
    }
    listPos = PART_Follow(part, pos + 4);
    if (listPos != 0) {
        GOB_ConvertScripts(part, data, PART_Follow(part, listPos));
    }
    listPos = PART_Follow(part, pos);
    data->gxlob_nAnims = PART_CountPointers(part, listPos);
    data->gxlob_anims = PART_Alloc(part, data->gxlob_nAnims * sizeof(GXAnim));
    for (i = 0; i < data->gxlob_nAnims; i++) {
        /* Frames of this animation */
        anim = &data->gxlob_anims[i];
        framesPos = PART_Follow(part, listPos + i * 4);
        anim->gan_nFrames = PART_CountPointers(part, framesPos);
        anim->gan_frames = PART_Alloc(part, anim->gan_nFrames * sizeof(GXObFrame *));
        for (n = 0; n < anim->gan_nFrames; n++) {
            anim->gan_frames[n] = GOB_ConvertFrame(part, PART_Follow(part, framesPos + n * 4));
        }
    }
    return data;
}

/* Puts a removed object back into the list of the free ones */
static void GOB_FreeObject(GXObject *obj)
{
    LST_DetachNode(&obj->gob_node);
    LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
    nActiveObjects--;
}

/* 0x40EF40
   Runs the doit function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DoitObjectList(GXObject *obj)
{
    GXObject *nextObj;

    for (; obj->gob_node.nd_next != NULL; obj = nextObj) {
        if ((obj->gob_flags & OB_REMOVED) == 0) {
            if (obj->gob_doitFunc != NULL) {
                obj->gob_doitFunc(obj);
            }
            /* Only now: the function may have changed the list */
            nextObj = (GXObject *)obj->gob_node.nd_next;
        }
        else {
            nextObj = (GXObject *)obj->gob_node.nd_next;
            GOB_FreeObject(obj);
        }
    }
}

/* 0x40EFA0
   Runs the draw function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DrawObjectList(GXObject *obj)
{
    GXObject *nextObj;

    for (; obj->gob_node.nd_next != NULL; obj = nextObj) {
        if ((obj->gob_flags & OB_REMOVED) == 0) {
            if (obj->gob_drawFunc != NULL) {
                obj->gob_drawFunc(obj);
            }
            if ((obj->gob_flags2 & OB2_LAST_POS_SET) == 0) {
                obj->gob_last_x = obj->gob_xpos;
                obj->gob_last_y = obj->gob_ypos;
            }
            obj->gob_lastShown = uTimer;
            nextObj = (GXObject *)obj->gob_node.nd_next;
        }
        else {
            nextObj = (GXObject *)obj->gob_node.nd_next;
            GOB_FreeObject(obj);
        }
    }
}
