#include "gex.h"

/* 0x40EB70
   Turns the block pointers of one object graphic into addresses: scripts, animations, frames, images. A block
   pointer has bit 0 set; what is already an address stays */
GXLoadObject *GOB_ResolveObjectData(void **blockList, uint objectPtr)
{
    GXLoadObject *data;
    GXObFrame **frames;
    GXObFrame *frame;
    GXHotTable *hotspots;
    GXObImage **images;
    GXObImage *image;
    byte **labels;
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
    for (i = 0; ((uint)data->gxlob_scripts[i] & 1) != 0; i++) {
        labels = BLOC_ResolvePtr(blockList, (uint)data->gxlob_scripts[i]);
        data->gxlob_scripts[i] = labels;
        DEBUG_Printf("scripts[%d] = %x\n", i, labels);
        /* Each script starts with label offsets (below 0x10000); make them addresses. 16 unused levels have bit 0 set
           in these offsets (9 instead of 8), so their scripts start one byte late. Clearing the bit here makes their
           enemies work (tested in levels 4, 5, 14, 39) */
        for (n = 0; labels[n] != NULL && (uint)labels[n] < 0x10000; n++) {
            labels[n] = (byte *)labels + (uint)labels[n];
        }
    }
    for (i = 0; ((uint)data->gxlob_anims[i] & 1) != 0; i++) {
        /* Frames of this animation */
        frames = BLOC_ResolvePtr(blockList, (uint)data->gxlob_anims[i]);
        data->gxlob_anims[i] = frames;
        DEBUG_Printf("gxlob_anims[%d] = %x\n", i, frames);
        for (n = 0; ((uint)frames[n] & 1) != 0; n++) {
            frame = BLOC_ResolvePtr(blockList, (uint)frames[n]);
            frames[n] = frame;
            /* Low bits of gxfrm_left are flags: 1 = has a path, 2 = has a contour */
            if ((frame->gxfrm_left & FRM_HAS_PATH) != 0 && ((uint)frame->gxfrm_path & 1) != 0) {
                frame->gxfrm_path = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_path);
            }
            if ((frame->gxfrm_left & FRM_HAS_CONTOUR) != 0 && ((uint)frame->gxfrm_contour & 1) != 0) {
                frame->gxfrm_contour = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_contour);
            }
            hotspots = NULL;
            if (((uint)frame->gxfrm_hotspots & 1) != 0) {
                hotspots = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_hotspots);
                frame->gxfrm_hotspots = hotspots;
            }
            if (((uint)frame->gxfrm_hitAreas & 1) != 0) {
                frame->gxfrm_hitAreas = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_hitAreas);
            }
            images = NULL;
            if (((uint)frame->gxfrm_images & 1) != 0) {
                images = BLOC_ResolvePtr(blockList, (uint)frame->gxfrm_images);
                frame->gxfrm_images = images;
            }
            /* Hot spot tables; the number stored in the file is the last index */
            if (hotspots != NULL && ((uint)hotspots->gxhtb_tables & 1) != 0) {
                hotspots->gxhtb_tables = BLOC_ResolvePtr(blockList, (uint)hotspots->gxhtb_tables);
                for (k = 0; k <= hotspots->gxhtb_numTables; k++) {
                    if (((uint)hotspots->gxhtb_tables[k] & 1) != 0) {
                        hotspots->gxhtb_tables[k] = BLOC_ResolvePtr(blockList, (uint)hotspots->gxhtb_tables[k]);
                    }
                }
            }
            /* Images, palettes (4-byte header skipped) and their VRAM places */
            for (k = 0; ((uint)images[k] & 1) != 0; k++) {
                image = BLOC_ResolvePtr(blockList, (uint)images[k]);
                images[k] = image;
                if (((uint)image->gximg_image & 1) != 0) {
                    image->gximg_image = BLOC_ResolvePtr(blockList, (uint)image->gximg_image);
                    if (((uint)image->gximg_plut & 1) != 0) {
                        image->gximg_plut = (ushort *)BLOC_ResolvePtr(blockList, (uint)image->gximg_plut) + 2;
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

/* 0x40EF40
   Runs the doit function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DoitObjectList(GXObject *obj)
{
    GXObject *nextObj;
    NodeType *ndNext;

    for (ndNext = obj->gob_node.nd_next; ndNext != NULL; ndNext = nextObj->gob_node.nd_next) {
        if ((obj->gob_flags & OB_REMOVED) == 0) {
            if (obj->gob_doitFunc != NULL) {
                obj->gob_doitFunc(obj);
            }
            nextObj = (GXObject *)obj->gob_node.nd_next;
        }
        else {
            nextObj = (GXObject *)obj->gob_node.nd_next;
            LST_DetachNode(&obj->gob_node);
            LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
            nActiveObjects--;
        }
        obj = nextObj;
    }
}

/* 0x40EFA0
   Runs the draw function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DrawObjectList(GXObject *obj)
{
    GXObject *nextObj;
    NodeType *ndNext;

    for (ndNext = obj->gob_node.nd_next; ndNext != NULL; ndNext = nextObj->gob_node.nd_next) {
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
            LST_DetachNode(&obj->gob_node);
            LST_AddNode(&lstVacantGXObjects, &obj->gob_node);
            nActiveObjects--;
        }
        obj = nextObj;
    }
}
