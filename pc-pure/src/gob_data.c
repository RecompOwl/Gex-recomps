#include "gex.h"

/* Address of a pointer in the data; what is already an address stays */
static void *GOB_ResolvePtr(void *PTR32 *blockList, void *pointer)
{
    return IS_BLOCK_PTR(pointer) ? BLOC_ResolvePtr(blockList, PtrToUint(pointer)) : pointer;
}

/* 0x40EB70
   Turns the block pointers of one object graphic into addresses: scripts, animations, frames, images */
GXLoadObject *GOB_ResolveObjectData(void *PTR32 *blockList, uint objectPtr)
{
    GXLoadObject *data;
    GXObFrame *PTR32 *frames;
    GXObFrame *frame;
    GXHotTable *hotspots;
    GXObImage *PTR32 *images;
    GXObImage *image;
    byte *PTR32 *labels;
    int i;
    int n;
    int k;

    data = BLOC_ResolvePtr(blockList, objectPtr);
    DEBUG_Printf("Glob = %x\n", data);
    data->gxlob_anims = BLOC_ResolvePtr(blockList, (uint)data->gxlob_anims);
    data->gxlob_scripts = BLOC_ResolvePtr(blockList, (uint)data->gxlob_scripts);
    DEBUG_Printf("anims & scripts = %x, %x\n", data->gxlob_anims, data->gxlob_scripts);
    /* Frame counts only if the version is not 0 */
    if (data->gxlob_version != 0) {
        data->gxlob_numFrames = BLOC_ResolvePtr(blockList, (uint)data->gxlob_numFrames);
        DEBUG_Printf("numFrames = %x\n", data->gxlob_numFrames);
    }
    for (i = 0; IS_BLOCK_PTR(data->gxlob_scripts[i]); i++) {
        labels = BLOC_ResolvePtr(blockList, (uint)data->gxlob_scripts[i]);
        data->gxlob_scripts[i] = labels;
        DEBUG_Printf("scripts[%d] = %x\n", i, labels);
        /* Each script starts with label offsets; make them addresses. 16 unused levels have bit 0 set in these
           offsets (9 instead of 8), so their scripts start one byte late. Clearing the bit here makes their
           enemies work (tested in levels 4, 5, 14, 39) */
        for (n = 0; labels[n] != NULL && (uint)labels[n] <= LAST_LABEL_OFFSET; n++) {
            labels[n] = (byte *)labels + (uint)labels[n];
        }
    }
    for (i = 0; IS_BLOCK_PTR(data->gxlob_anims[i]); i++) {
        /* Frames of this animation */
        frames = BLOC_ResolvePtr(blockList, (uint)data->gxlob_anims[i]);
        data->gxlob_anims[i] = frames;
        DEBUG_Printf("gxlob_anims[%d] = %x\n", i, frames);
        for (n = 0; IS_BLOCK_PTR(frames[n]); n++) {
            frame = BLOC_ResolvePtr(blockList, (uint)frames[n]);
            frames[n] = frame;
            if ((frame->gxfrm_left & FRM_HAS_PATH) != 0) {
                frame->gxfrm_path = GOB_ResolvePtr(blockList, frame->gxfrm_path);
            }
            if ((frame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
                frame->gxfrm_contour = GOB_ResolvePtr(blockList, frame->gxfrm_contour);
            }
            hotspots = NULL;
            if (IS_BLOCK_PTR(frame->gxfrm_hotspots)) {
                hotspots = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_hotspots);
                frame->gxfrm_hotspots = hotspots;
            }
            frame->gxfrm_hitAreas = GOB_ResolvePtr(blockList, frame->gxfrm_hitAreas);
            images = NULL;
            if (IS_BLOCK_PTR(frame->gxfrm_images)) {
                images = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_images);
                frame->gxfrm_images = images;
            }
            /* Hot spot tables; the number stored in the file is the last index */
            if (hotspots != NULL && IS_BLOCK_PTR(hotspots->gxhtb_tables)) {
                hotspots->gxhtb_tables = BLOC_ResolvePtr(blockList, (uint)hotspots->gxhtb_tables);
                for (k = 0; k <= hotspots->gxhtb_numTables; k++) {
                    hotspots->gxhtb_tables[k] = GOB_ResolvePtr(blockList, hotspots->gxhtb_tables[k]);
                }
            }
            /* Images, their palettes and their places in the VRAM */
            for (k = 0; IS_BLOCK_PTR(images[k]); k++) {
                image = BLOC_ResolvePtr(blockList, (uint)images[k]);
                images[k] = image;
                if (IS_BLOCK_PTR(image->gximg_image)) {
                    image->gximg_image = BLOC_ResolvePtr(blockList, (uint)image->gximg_image);
                    if (IS_BLOCK_PTR(image->gximg_plut)) {
                        image->gximg_plut = (ushort *)BLOC_ResolvePtr(blockList, (uint)image->gximg_plut) + PLUT_HEADER;
                    }
                    GOB_ExtraResolve(image->gximg_image);
                }
            }
        }
    }
    return data;
}

/* 0x40EEA0
   Drops all images and palettes of an object graphic from the VRAM caches before its blocks are freed */
void GOB_UncacheObjectData(GXLoadObject *data)
{
    GXObFrame *frame;
    GXObImage *image;
    int i;
    int n;
    int k;

    for (i = 0; data->gxlob_anims[i] != NULL; i++) {
        for (n = 0; data->gxlob_anims[i][n] != NULL; n++) {
            frame = data->gxlob_anims[i][n];
            for (k = 0; frame->gxfrm_images[k] != NULL; k++) {
                image = frame->gxfrm_images[k];
                if (image->gximg_image != NULL) {
                    DRAW_UncacheImage(image->gximg_image);
                }
                if (image->gximg_plut != NULL) {
                    DRAW_UncacheClut(image->gximg_plut);
                }
            }
        }
    }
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
