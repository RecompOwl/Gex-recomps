#include "gex.h"

/* 0x40EB70
   Turns the block pointers of one object graphic into addresses: scripts, animations, frames, images */
GXLoadObject *GOB_ResolveObjectData(void **blockList, uint objectPtr)
{
    GXLoadObject *data;
    GXObFrame ***anims;
    byte ***scripts;
    int *numFrames;
    void *ptr;
    GXObFrame *frame;
    GXPath *path;
    GXContour *contour;
    GXHitArea *hitAreas;
    int **tables;
    GXObImage *image;
    CD_UIMAGE *pixels;
    int labelOffset;
    int scriptOffset;
    GXHotTable *hotspots;
    uint *pPtr;
    uint value;
    int iScript;
    GXObImage **ppImage;
    GXObFrame **ppFrame;
    int animOffset;
    int tableOffset;
    int iTable;
    int iAnim;
    GXObImage **pNext;
    int script;

    data = BLOC_ResolvePtr(blockList,objectPtr);
    DEBUG_Printf("Glob = %x\n",data);
    anims = BLOC_ResolvePtr(blockList,(uint)data->gxlob_anims);
    data->gxlob_anims = anims;
    scripts = BLOC_ResolvePtr(blockList,(uint)data->gxlob_scripts);
    data->gxlob_scripts = scripts;
    DEBUG_Printf("anims & scripts = %x, %x\n",data->gxlob_anims,scripts);
    /* Frame counts only if the version is not 0 */
    if (data->gxlob_version != 0) {
        numFrames = BLOC_ResolvePtr(blockList,(uint)data->gxlob_numFrames);
        data->gxlob_numFrames = numFrames;
        DEBUG_Printf("numFrames = %x\n",numFrames);
    }
    iScript = 0;
    if (((uint)*data->gxlob_scripts & 1) != 0) {
        /* The offsets count in bytes: index * 4 */
        scriptOffset = 0;
        do {
            pPtr = (uint *)((int)data->gxlob_scripts + scriptOffset);
            ptr = BLOC_ResolvePtr(blockList,*pPtr);
            *pPtr = (uint)ptr;
            DEBUG_Printf("scripts[%d] = %x\n",iScript, *(uint *)((int)data->gxlob_scripts + scriptOffset));
            /* Each script starts with label offsets (below 0x10000); make them addresses */
            value = **(uint **)((int)data->gxlob_scripts + scriptOffset);
            if (value != 0) {
                labelOffset = 0;
                do {
                    if ((value & 0xffff0000) != 0) break;
                    /* 16 unused levels have bit 0 set in these offsets (9 instead of 8), so their scripts start
                       one byte late. Clearing the bit here makes their enemies work (tested in levels 4, 5, 14,
                       39) */
                    script = *(int *)((int)data->gxlob_scripts + scriptOffset);
                    *(uint *)(labelOffset + script) = value + script;
                    value = *(uint *)(*(int *)((int)data->gxlob_scripts + scriptOffset) + labelOffset + 4);
                    labelOffset += 4;
                } while (value != 0);
            }
            scriptOffset += 4;
            iScript++;
        } while ((*(uint *)((int)data->gxlob_scripts + scriptOffset) & 1) != 0);
    }
    iAnim = 0;
    if (((uint)*data->gxlob_anims & 1) != 0) {
        animOffset = 0;
        do {
            pPtr = (uint *)((int)data->gxlob_anims + animOffset);
            ptr = BLOC_ResolvePtr(blockList,*pPtr);
            *pPtr = (uint)ptr;
            /* Frames of this animation */
            ppFrame = *(GXObFrame ***)((int)data->gxlob_anims + animOffset);
            DEBUG_Printf("gxlob_anims[%d] = %x\n",iAnim,ppFrame);
            if (((uint)*ppFrame & 1) != 0) {
                do {
                    hotspots = NULL;
                    ppImage = NULL;
                    frame = BLOC_ResolvePtr(blockList,(uint)*ppFrame);
                    *ppFrame = frame;
                    /* Low bits of gxfrm_left are flags: 1 = has a path */
                    if (((frame->gxfrm_left & 1U) != 0) && (((uint)frame->gxfrm_path & 1) != 0)) {
                        path = BLOC_ResolvePtr(blockList,(uint)frame->gxfrm_path);
                        frame->gxfrm_path = path;
                    }
                    /* 2 = has a contour */
                    if (((frame->gxfrm_left & 2U) != 0) && (((uint)frame->gxfrm_contour & 1) != 0)) {
                        contour = BLOC_ResolvePtr(blockList,(uint)frame->gxfrm_contour);
                        frame->gxfrm_contour = contour;
                    }
                    if (((uint)frame->gxfrm_hotspots & 1) != 0) {
                        hotspots = BLOC_ResolvePtr(blockList,(uint)frame->gxfrm_hotspots);
                        frame->gxfrm_hotspots = hotspots;
                    }
                    if (((uint)frame->gxfrm_hitAreas & 1) != 0) {
                        hitAreas = BLOC_ResolvePtr(blockList,(uint)frame->gxfrm_hitAreas);
                        frame->gxfrm_hitAreas = hitAreas;
                    }
                    if (((uint)frame->gxfrm_images & 1) != 0) {
                        ppImage = BLOC_ResolvePtr(blockList,(uint)frame->gxfrm_images);
                        frame->gxfrm_images = ppImage;
                    }
                    /* Hot spot tables; the number stored in the file is the last index */
                    if ((hotspots != NULL) && (((uint)hotspots->gxhtb_tables & 1) != 0)) {
                        tables = BLOC_ResolvePtr(blockList,(uint)hotspots->gxhtb_tables);
                        iTable = 0;
                        hotspots->gxhtb_tables = tables;
                        if (-1 < hotspots->gxhtb_numTables) {
                            tableOffset = 0;
                            do {
                                pPtr = (uint *)((int)hotspots->gxhtb_tables + tableOffset);
                                value = *pPtr;
                                if ((value & 1) != 0) {
                                    ptr = BLOC_ResolvePtr(blockList,value);
                                    *pPtr = (uint)ptr;
                                }
                                tableOffset += 4;
                                iTable++;
                            } while (iTable <= hotspots->gxhtb_numTables);
                        }
                    }
                    /* Images, palettes (4-byte header skipped) and their VRAM places */
                    image = *ppImage;
                    while (((uint)image & 1) != 0) {
                        image = BLOC_ResolvePtr(blockList,(uint)*ppImage);
                        *ppImage = image;
                        if (((uint)image->gximg_image & 1) != 0) {
                            pixels = BLOC_ResolvePtr(blockList,(uint)image->gximg_image);
                            image->gximg_image = pixels;
                            if (((uint)image->gximg_plut & 1) != 0) {
                                ptr = BLOC_ResolvePtr(blockList,(uint)image->gximg_plut);
                                image->gximg_plut = (ushort *)((int)ptr + 4);
                            }
                            GOB_ExtraResolve(image->gximg_image);
                        }
                        pNext = ppImage + 1;
                        ppImage++;
                        image = *pNext;
                    }
                    ppFrame++;
                } while (((uint)*ppFrame & 1) != 0);
            }
            animOffset += 4;
            iAnim++;
        } while ((*(uint *)((int)data->gxlob_anims + animOffset) & 1) != 0);
    }
    return data;
}

/* 0x40EEA0
   Drops all images and palettes of an object graphic from the VRAM caches before its blocks are freed */
void GOB_UncacheObjectData(GXLoadObject *data)
{
    CD_UIMAGE *image;
    ushort *plut;
    int imageOffset;
    int animOffset;
    int frameOffset;
    GXObFrame *frame;

    if (*data->gxlob_anims != NULL) {
        /* For every animation, frame and image */
        animOffset = 0;
        do {
            if (**(int **)((int)data->gxlob_anims + animOffset) != 0) {
                frameOffset = 0;
                do {
                    frame = *(GXObFrame **)(*(int *)((int)data->gxlob_anims + animOffset) + frameOffset);
                    if (*frame->gxfrm_images != NULL) {
                        imageOffset = 0;
                        do {
                            /* +8 = gximg_image, +0xc = gximg_plut */
                            image = *(CD_UIMAGE **)(*(int *)((int)frame->gxfrm_images + imageOffset) + 8);
                            if (image != NULL) {
                                DRAW_UncacheImage(image);
                            }
                            plut = *(ushort **)(*(int *)((int)frame->gxfrm_images + imageOffset) + 0xc);
                            if (plut != NULL) {
                                DRAW_UncacheClut(plut);
                            }
                            imageOffset += 4;
                        } while (*(int *)((int)frame->gxfrm_images + imageOffset) != 0);
                    }
                    frameOffset += 4;
                } while (*(int *)(*(int *)((int)data->gxlob_anims + animOffset) + frameOffset) != 0);
            }
            animOffset += 4;
        } while (*(int *)((int)data->gxlob_anims + animOffset) != 0);
    }
}

/* 0x40EF40
   Runs the doit function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DoitObjectList(GXObject *obj)
{
    GXObject *nextObj;
    NodeType *ndNext;

    ndNext = (obj->gob_node).nd_next;
    while (ndNext != NULL) {
        if ((obj->gob_flags & OB_REMOVED) == 0) {
            if (obj->gob_doitFunc != NULL) {
                (*obj->gob_doitFunc)(obj);
            }
            nextObj = (GXObject *)(obj->gob_node).nd_next;
        }
        else {
            nextObj = (GXObject *)(obj->gob_node).nd_next;
            LST_DetachNode(&obj->gob_node);
            LST_AddNode(&lstVacantGXObjects,&obj->gob_node);
            nActiveObjects--;
        }
        obj = nextObj;
        ndNext = (nextObj->gob_node).nd_next;
    }
}

/* 0x40EFA0
   Runs the draw function of every object of one layer; objects marked OB_REMOVED go back to the free list */
void GOB_DrawObjectList(GXObject *obj)
{
    GXObject *nextObj;
    NodeType *ndNext;

    ndNext = (obj->gob_node).nd_next;
    while (ndNext != NULL) {
        if ((obj->gob_flags & OB_REMOVED) == 0) {
            if (obj->gob_drawFunc != NULL) {
                (*obj->gob_drawFunc)(obj);
            }
            if ((obj->gob_flags2 & OB2_LAST_POS_SET) == 0) {
                obj->gob_last_x = obj->gob_xpos;
                obj->gob_last_y = obj->gob_ypos;
            }
            obj->gob_lastShown = uTimer;
            nextObj = (GXObject *)(obj->gob_node).nd_next;
        }
        else {
            nextObj = (GXObject *)(obj->gob_node).nd_next;
            LST_DetachNode(&obj->gob_node);
            LST_AddNode(&lstVacantGXObjects,&obj->gob_node);
            nActiveObjects--;
        }
        obj = nextObj;
        ndNext = (nextObj->gob_node).nd_next;
    }
}
