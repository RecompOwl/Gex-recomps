#include "gex.h"

/* 0x43DC70
   Adds one image as primitives to both cel lists: one SPRT per part (POLY_FT4 when flipped), texture from the
   cache or the static table; list B copy is offset by (interpDx, interpDy); DR_MODE emitted when the tpage
   changes */
void DRAW_AddImageCels(CD_UIMAGE *image, short x, short y, ushort *plut, uint pixc, uint flipFlags, short interpDx, short interpDy)
{
    ushort tpage;
    uint value;
    uint local_EAX_329;
    byte isStatic;
    int n;
    byte depth;
    CD_IMAGEPART *part;
    SPRT *sprt;
    SPRT *srcWord;
    DR_MODE *mode;
    POLY_FT4 *poly;
    POLY_FT4 *src;
    SPRT *dstWord;
    POLY_FT4 *dst;
    byte w;
    byte h;
    byte v;
    ushort clut;
    byte u;
    DrawCacheSlot *slot;
    DrawTexInfo *texInfo;
    uint rgbCode;
    SPRT *sprtB;
    POLY_FT4 *polyB;
    DR_MODE *modeB;
    uchar texV;

    isStatic = (image->cdu_image).cdi_flags;
    part = image->cdu_parts;
    depth = isStatic & 3;
    isStatic &= 0x40;
    if (isStatic == 0) {
        if ((short)image[1].cdu_image.cdi_width == 0) {
            slot = DRAW_CacheImage(image);
        }
        else {
            slot = DRAW_CacheImageMulti(image);
        }
    }
    else {
        texInfo = pObjTexInfo + (image->cdu_image).cdi_cacheSlot;
    }
    if (depth != 2) {
        clut = DRAW_CacheClut(plut);
    }
    value = DRAW_PixcToRGB(pixc);
    if ((flipFlags & 0xc0000000) == 0) {
        if (part->cdp_dataOffset != 0) {
            do {
                /* SPRT per part; second copy (list B) offset by the interpolation delta */
                if (pPrimBufEnd < pPrimBufCursor + 10) {
                    sprt = (SPRT *)pPrimBufStart;
                    pPrimBufCursor = pPrimBufStart + 10;
                }
                else {
                    sprt = (SPRT *)pPrimBufCursor;
                    pPrimBufCursor += 10;
                }
                sprtB = sprt + 1;
                BYTE_AT(rgbCode, 0) = (byte)value;
                BYTE_AT(rgbCode, 1) = (byte)(value >> 8);
                BYTE_AT(rgbCode, 2) = (byte)(value >> 0x10);
                sprt->r0 = (byte)rgbCode;
                sprt->g0 = BYTE_AT(rgbCode, 1);
                sprt->b0 = BYTE_AT(rgbCode, 2);
                sprt->code = (-((pixc & 0x8080) == 0) & 0xfeU) + 0x66;
                sprt->clut = clut;
                sprt->x0 = part->cdp_x + x;
                sprt->y0 = part->cdp_y + y;
                sprt->w = (ushort)part->cdp_width;
                sprt->h = (ushort)part->cdp_height;
                if (isStatic == 0) {
                    texV = slot->dcs_v;
                    sprt->u0 = slot->dcs_u;
                    sprt->v0 = texV;
                    if ((pixc & 1) == 0) {
                        local_EAX_329 = slot->dcs_tpage | 0x20;
                    }
                    else {
                        local_EAX_329 = (uint)slot->dcs_tpage;
                    }
                    slot = slot->dcs_prev;
                }
                else {
                    texV = texInfo->dti_v;
                    sprt->u0 = texInfo->dti_u;
                    sprt->v0 = texV;
                    local_EAX_329 = (uint)texInfo->dti_tpage;
                    if ((pixc & 1) == 0) {
                        local_EAX_329 = texInfo->dti_tpage | 0x20;
                    }
                    texInfo++;
                }
                srcWord = sprt;
                dstWord = sprtB;
                for (n = 5; n != 0; n--) {
                    dstWord->tag = srcWord->tag;
                    srcWord = (SPRT *)&srcWord->r0;
                    dstWord = (SPRT *)&dstWord->r0;
                }
                sprt[1].x0 = sprt[1].x0 - interpDx;
                sprt[1].y0 = sprt[1].y0 - interpDy;
                if ((ushort)local_EAX_329 == u16LastTPage) {
                    *pCelListTailA = (uint)sprt;
                    pCelListTailA = &sprt->tag;
                    *pCelListTailB = (uint)sprtB;
                }
                else {
                    if (pPrimBufEnd < pPrimBufCursor + 6) {
                        mode = (DR_MODE *)pPrimBufStart;
                        pPrimBufCursor = pPrimBufStart + 6;
                    }
                    else {
                        mode = (DR_MODE *)pPrimBufCursor;
                        pPrimBufCursor += 6;
                    }
                    u16LastTPage = (ushort)local_EAX_329;
                    SetDrawMode(mode,0,1,local_EAX_329);
                    mode->tag = (uint)sprt;
                    *pCelListTailA = (uint)mode;
                    modeB = mode + 1;
                    pCelListTailA = &sprt->tag;
                    modeB->tag = mode->tag;
                    mode[1].code[0] = mode->code[0];
                    mode[1].code[1] = mode->code[1];
                    modeB->tag = (uint)sprtB;
                    *pCelListTailB = (uint)modeB;
                }
                part++;
                pCelListTailB = &sprtB->tag;
            } while (part->cdp_dataOffset != 0);
            return;
        }
    }
    else {
        /* Flipped: POLY_FT4 per part with mirrored corners */
        if (part->cdp_dataOffset != 0) {
            do {
                if (pPrimBufEnd < pPrimBufCursor + 0x14) {
                    poly = (POLY_FT4 *)pPrimBufStart;
                    pPrimBufCursor = pPrimBufStart + 0x14;
                }
                else {
                    poly = (POLY_FT4 *)pPrimBufCursor;
                    pPrimBufCursor += 0x14;
                }
                w = part->cdp_width;
                h = part->cdp_height;
                BYTE_AT(rgbCode, 0) = (byte)value;
                BYTE_AT(rgbCode, 1) = (byte)(value >> 8);
                BYTE_AT(rgbCode, 2) = (byte)(value >> 0x10);
                poly->r0 = (byte)rgbCode;
                poly->g0 = BYTE_AT(rgbCode, 1);
                poly->b0 = BYTE_AT(rgbCode, 2);
                poly->code = (-((pixc & 0x8080) == 0) & 0xfeU) + 0x2e;
                poly->clut = clut;
                if (isStatic == 0) {
                    if ((pixc & 1) == 0) {
                        poly->tpage = slot->dcs_tpage | 0x20;
                    }
                    else {
                        poly->tpage = slot->dcs_tpage;
                    }
                    u = slot->dcs_u;
                    v = slot->dcs_v;
                    slot = slot->dcs_prev;
                }
                else {
                    if ((pixc & 1) == 0) {
                        tpage = texInfo->dti_tpage | 0x20;
                    }
                    else {
                        tpage = texInfo->dti_tpage;
                    }
                    poly->tpage = tpage;
                    v = texInfo->dti_v;
                    u = texInfo->dti_u;
                    texInfo++;
                }
                if ((flipFlags & 0x80000000) == 0) {
                    poly->x0 = part->cdp_x + x;
                    poly->y0 = y - part->cdp_y;
                    poly->x1 = part->cdp_x + (ushort)w + x;
                    poly->y1 = y - part->cdp_y;
                    poly->x2 = part->cdp_x + x;
                    poly->y2 = (y - part->cdp_y) - (ushort)h;
                    poly->x3 = part->cdp_x + (ushort)w + x;
                    poly->y3 = (y - part->cdp_y) - (ushort)h;
                    if (v == 0) {
                        h--;
                    }
                    else {
                        v--;
                    }
                    if ((uint)u + (uint)w == 0x100) {
LAB_0043e207:
                        w--;
                    }
                }
                else {
                    if ((flipFlags & 0x40000000) == 0) {
                        poly->x0 = x - part->cdp_x;
                        poly->y0 = part->cdp_y + y;
                        poly->x1 = (x - part->cdp_x) - (ushort)w;
                        poly->y1 = part->cdp_y + y;
                        poly->x2 = x - part->cdp_x;
                        poly->y2 = part->cdp_y + (ushort)h + y;
                        poly->x3 = (x - part->cdp_x) - (ushort)w;
                        poly->y3 = part->cdp_y + (ushort)h + y;
                        if ((uint)v + (uint)h == 0x100) goto LAB_0043e123;
                    }
                    else {
                        poly->x0 = x - part->cdp_x;
                        poly->y0 = y - part->cdp_y;
                        poly->x1 = (x - part->cdp_x) - (ushort)w;
                        poly->y1 = y - part->cdp_y;
                        poly->x2 = x - part->cdp_x;
                        poly->y2 = (y - part->cdp_y) - (ushort)h;
                        poly->x3 = (x - part->cdp_x) - (ushort)w;
                        poly->y3 = (y - part->cdp_y) - (ushort)h;
                        if (v == 0) {
LAB_0043e123:
                            h--;
                        }
                        else {
                            v--;
                        }
                    }
                    if (u == 0) {
                        if (depth != 1) goto LAB_0043e207;
                        poly->tpage--;
                        u = 0x7f;
                    }
                    else {
                        u--;
                    }
                }
                poly->u0 = u;
                poly->v0 = v;
                poly->u1 = w + u;
                poly->v1 = v;
                poly->u2 = u;
                polyB = poly + 1;
                poly->v2 = h + v;
                poly->u3 = w + u;
                poly->v3 = h + v;
                *pCelListTailA = (uint)poly;
                n = 10;
                src = poly;
                dst = polyB;
                pCelListTailA = &poly->tag;
                for (; n != 0; n--) {
                    dst->tag = src->tag;
                    src = (POLY_FT4 *)&src->r0;
                    dst = (POLY_FT4 *)&dst->r0;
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
                u16LastTPage = poly[1].tpage;
                pCelListTailB = &polyB->tag;
            } while (part->cdp_dataOffset != 0);
        }
    }
}

/* 0x43E2C0
   Primitive colour (0xBBGGRR) for a pixc: brightness from aPixcBrightness[(pixc >> 8) & 0x1f] times the fade
   colour; pixc & 0x8000 = translucent (full or half fade colour) */
uint DRAW_PixcToRGB(uint pixc)
{
    uint rgb;

    if ((pixc & 0x8000) == 0) {
        /* = aPixcBrightness[(pixc >> 8) & 0x1f] */
        rgb = *(uint *)((int)aPixcBrightness + ((pixc & 0x1f00) >> 6));
        if (uFadeRgb != 0x808080) {
            rgb &= 0xff;
            rgb = ((u8FadeG * rgb & 0x7f80) >> 7) * 0x100 + ((u8FadeB * rgb & 0x7f80) >> 7) * 0x10000 + ((u8FadeR * rgb & 0x7f80) >> 7);
        }
        return rgb;
    }
    if (((byte)pixc & 0xc0) == 0xc0) {
        return uFadeRgb;
    }
    return (uFadeRgb & 0xfefefe) >> 1;
}

/* 0x43E350
   Sets up the VRAM slots of the texture and palette caches
   [OFFICIAL_STRING] function prints its own name in the PC build */
void DRAW_CacheInit(void)
{
    ushort clut;
    int x;
    DrawCacheSlot *slot;
    int y;
    DrawCacheSlot *clutSlot;
    int nextY;

    DEBUG_Printf("DRAW_CacheInit()\n");
    slot = aImageCacheSlots;
    /* Texture cache: x 320..1023 (16-word columns), y 0..479 (32 rows) */
    x = 0x140;
    do {
        y = 0;
        do {
            slot->dcs_x = (short)x;
            slot->dcs_y = (short)y;
            slot->dcs_owner = NULL;
            slot->dcs_v = (uchar)y;
            y += 0x20;
            slot->dcs_prev = slot;
            slot++;
        } while (y < 0x1e0);
        x += 0x10;
    } while (x < 0x400);
    slot = aClut16Slots;
    /* 16-colour CLUT slots: x 320..511, rows 480..511 */
    x = 0x140;
    do {
        clutSlot = slot;
        y = 0x1e0;
        do {
            clutSlot->dcs_x = (short)x;
            clutSlot->dcs_y = (short)y;
            clutSlot->dcs_owner = NULL;
            nextY = y + 1;
            slot = clutSlot + 1;
            clut = GetClut(x,y);
            clutSlot->dcs_tpage = clut;
            clutSlot = slot;
            y = nextY;
        } while (nextY < 0x200);
        x += 0x10;
    } while (x < 0x200);
    slot = aClut256Slots;
    /* 256-colour CLUT slots: x 512, 768, rows 480..511 */
    x = 0x200;
    do {
        clutSlot = slot;
        y = 0x1e0;
        do {
            clutSlot->dcs_x = (short)x;
            clutSlot->dcs_y = (short)y;
            clutSlot->dcs_owner = NULL;
            nextY = y + 1;
            slot = clutSlot + 1;
            clut = GetClut(x,y);
            clutSlot->dcs_tpage = clut;
            clutSlot = slot;
            y = nextY;
        } while (nextY < 0x200);
        x += 0x100;
    } while (x < 0x400);
    DRAW_CacheClear(1);
}

/* 0x43E430
   Empties the caches. bResetAll also returns the slots taken by level textures
   [OFFICIAL_STRING] function prints its own name in the PC build */
void DRAW_CacheClear(int bResetAll)
{
    DrawCacheSlot *slot;

    DEBUG_Printf("DRAW_CacheClear()\n");
    lstDrawCacheSlots.dcs_prev = &lstDrawCacheSlots;
    slot = aImageCacheSlots;
    do {
        /* dcs_prev 0: taken by the font, never returned. dcs_next 0: taken by a level texture */
        if ((slot->dcs_prev != NULL) && ((bResetAll != 0 || (slot->dcs_next != NULL)))) {
            (lstDrawCacheSlots.dcs_prev)->dcs_next = slot;
            slot->dcs_prev = lstDrawCacheSlots.dcs_prev;
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = -1;
                slot->dcs_owner = NULL;
            }
            lstDrawCacheSlots.dcs_prev = slot;
        }
        slot++;
    } while (slot < aImageCacheSlots + 660);
    /* All 16-colour, then all 256-colour palette slots */
    (lstDrawCacheSlots.dcs_prev)->dcs_next = &lstDrawCacheSlots;
    slot = aClut16Slots;
    do {
        lstClut16Slots.dcs_prev = slot;
        slot = lstClut16Slots.dcs_prev + 1;
        (lstClut16Slots.dcs_prev)->dcs_next = slot;
        (lstClut16Slots.dcs_prev)->dcs_prev = lstClut16Slots.dcs_prev + -1;
        if ((lstClut16Slots.dcs_prev)->dcs_owner != NULL) {
            *(lstClut16Slots.dcs_prev)->dcs_owner = -1;
            (lstClut16Slots.dcs_prev)->dcs_owner = NULL;
        }
    } while (slot < aClut16Slots + 384);
    (lstClut16Slots.dcs_prev)->dcs_next = &lstClut16Slots;
    aClut16Slots[0].dcs_prev = &lstClut16Slots;
    lstClut16Slots.dcs_next = aClut16Slots;
    slot = aClut256Slots;
    do {
        lstClut256Slots.dcs_prev = slot;
        slot = lstClut256Slots.dcs_prev + 1;
        (lstClut256Slots.dcs_prev)->dcs_next = slot;
        (lstClut256Slots.dcs_prev)->dcs_prev = lstClut256Slots.dcs_prev + -1;
        if ((lstClut256Slots.dcs_prev)->dcs_owner != NULL) {
            *(lstClut256Slots.dcs_prev)->dcs_owner = -1;
            (lstClut256Slots.dcs_prev)->dcs_owner = NULL;
        }
    } while (slot < aClut256Slots + 64);
    (lstClut256Slots.dcs_prev)->dcs_next = &lstClut256Slots;
    aClut256Slots[0].dcs_prev = &lstClut256Slots;
    lstClut256Slots.dcs_next = aClut256Slots;
    pCelListTailA = aCelListA;
    /* Level textures start again at x 320 */
    u16StaticVramX = 0x140;
    u16StaticVramY = 0;
    bCelListBuffer = '\0';
    aCelListA[0] &= 0xffffff;
    pCelListTailB = aCelListB;
    aCelListB[0] &= 0xffffff;
    u16LastTPage = 0;
}

/* 0x43E580
   Puts a one-slot image into the texture cache (LRU): reuses its slot or evicts the oldest, unpacks RLE data
   into the prim buffer and queues the VRAM upload; returns its slot */
DrawCacheSlot *DRAW_CacheImage(CD_UIMAGE *image)
{
    DrawCacheSlot *slot;
    uint *dst;
    int size;
    byte flagsOrWidth;
    uint depth;
    CD_UIMAGE *pixelBase;
    short **pOwner;
    DrawCacheSlot **pPrev;
    short slotNo;

    if (image->cdu_parts[0].cdp_dataOffset == 0) {
        DEBUG_PrintToDebugger("ERROR: empty image %x\n",image);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    slotNo = (image->cdu_image).cdi_cacheSlot;
    /* 660 slots; -1 = not in the cache */
    if ((slotNo < -1) || (0x293 < slotNo)) {
        DEBUG_PrintToDebugger("ERROR: invalid cache slot number %d\n",(int)slotNo);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    slotNo = (image->cdu_image).cdi_cacheSlot;
    if (slotNo < 0) {
        flagsOrWidth = (image->cdu_image).cdi_flags;
        depth = flagsOrWidth & 3;
        if ((flagsOrWidth & 4) == 0) {
            /* Not packed: use the pixels as they are */
            pixelBase = image;
        }
        else {
            flagsOrWidth = image->cdu_parts[0].cdp_width + 7 & 0xf8;
            if (depth == 1) {
                size = (uint)image->cdu_parts[0].cdp_height * (uint)flagsOrWidth;
            }
            else if (depth == 2) {
                size = (uint)image->cdu_parts[0].cdp_height * (uint)flagsOrWidth * 2;
            }
            else {
                size = (int)((uint)image->cdu_parts[0].cdp_height * (uint)flagsOrWidth) >> 1;
            }
            pPrimBufCursor = (uint *)((int)pPrimBufCursor + size);
            if (pPrimBufEnd < pPrimBufCursor) {
                pPrimBufCursor = (uint *)((int)pPrimBufStart + size);
                dst = pPrimBufStart;
            }
            else {
                dst = (uint *)((int)pPrimBufCursor - size);
            }
            /* Packed: unpack into the primitive buffer */
            DRAW_UnpackImage(dst,&image[1].cdu_image.cdi_xOffset,size);
            pixelBase = (CD_UIMAGE *)(dst + -9);
        }
        /* Take the least recently used slot from its old image */
        slot = lstDrawCacheSlots.dcs_prev;
        pOwner = &(lstDrawCacheSlots.dcs_prev)->dcs_owner;
        if ((lstDrawCacheSlots.dcs_prev)->dcs_owner != NULL) {
            *(lstDrawCacheSlots.dcs_prev)->dcs_owner = -1;
        }
        pPrev = &(lstDrawCacheSlots.dcs_prev)->dcs_prev;
        lstDrawCacheSlots.dcs_prev = (lstDrawCacheSlots.dcs_prev)->dcs_prev;
        (*pPrev)->dcs_next = &lstDrawCacheSlots;
        *pOwner = &(image->cdu_image).cdi_cacheSlot;
        (image->cdu_image).cdi_cacheSlot = (short)(slot - aImageCacheSlots);
        DRAW_QueueSlotUpload(slot,image->cdu_parts,(int)pixelBase,depth);
    }
    else {
        slot = aImageCacheSlots + slotNo;
        (aImageCacheSlots[slotNo].dcs_prev)->dcs_next = aImageCacheSlots[slotNo].dcs_next;
        slot->dcs_next->dcs_prev = aImageCacheSlots[slotNo].dcs_prev;
    }
    /* Move to the front: most recently used */
    slot->dcs_next = lstDrawCacheSlots.dcs_next;
    slot->dcs_prev = &lstDrawCacheSlots;
    slot->dcs_next->dcs_prev = slot;
    lstDrawCacheSlots.dcs_next = slot;
    return slot;
}

/* 0x43E730
   RLE unpack in dwords: control byte bit 7 = repeat the next dword, else copy; count = low 7 bits (0 = 128);
   control bytes after the size word, data at src + *src */
void DRAW_UnpackImage(uint *dst, int *src, int size)
{
    uint count;
    byte *nextCtl;
    uint *data;
    byte *ctl;
    byte ctrl;
    uint *end;
    uint value;

    data = (uint *)(*src + (int)src);
    end = (uint *)(size + (int)dst);
    DEBUG_Printf("Unpacking %d bytes, control at %x, data at %x\n",size,src + 1,data);
    ctl = (byte *)(src + 1);
    while (dst < end) {
        nextCtl = ctl + 1;
        ctrl = *ctl;
        ctl = nextCtl;
        if ((ctrl & 0x80) == 0) {
            count = ctrl & 0x7f;
            if ((ctrl & 0x7f) == 0) {
                count = 0x80;
            }
            for (; count != 0; count--) {
                value = *data;
                data++;
                *dst = value;
                dst++;
            }
        }
        else {
            count = ctrl & 0x7f;
            if ((ctrl & 0x7f) == 0) {
                count = 0x80;
            }
            for (; count != 0; count--) {
                *dst = *data;
                dst++;
            }
            data++;
        }
    }
    if (dst != end) {
        DEBUG_PrintToDebugger("ERROR: Unpacked from %x, data actual end %x, wanted end %x\n",src,dst,end);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return;
    }
    if ((byte *)(*src + (int)src) < ctl + -1) {
        DEBUG_PrintToDebugger ("ERROR: Unpacked from %x, control actual end %x, wanted end %x\n",src,ctl,(byte *)(*src + (int)src));
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return;
    }
}

/* 0x43E800
   Queues a VramUpload of one image part into a cache slot and sets the slot tpage/u/v for the depth */
void DRAW_QueueSlotUpload(DrawCacheSlot *slot, CD_IMAGEPART *part, int data, int depth)
{
    VramUpload *upload;
    byte width;
    short *pY;
    RectT *rect;
    byte value;
    uint xy;
    short y;

    /* Buffer full: start again at the beginning */
    if (pPrimBufEnd < pPrimBufCursor + 4) {
        upload = (VramUpload *)pPrimBufStart;
        pPrimBufCursor = pPrimBufStart + 4;
    }
    else {
        upload = (VramUpload *)pPrimBufCursor;
        pPrimBufCursor += 4;
    }
    *pVramUploadTail = upload;
    upload = *pVramUploadTail;
    rect = &upload->vu_rect;
    width = part->cdp_width + 7 & 0xf8;
    y = slot->dcs_y;
    pVramUploadTail = &upload->vu_next;
    rect->x = slot->dcs_x;
    rect->y = y;
    value = part->cdp_height;
    /* Smaller than the slot: leave one free row, below also a free column */
    (upload->vu_rect).height = (ushort)value;
    if (value < 0x20) {
        pY = &(upload->vu_rect).y;
        *pY = *pY + 1;
    }
    slot->dcs_v = (uchar)(upload->vu_rect).y;
    if (depth == 1) {
        (upload->vu_rect).width = (ushort)(width >> 1);
        if (width < 0x20) {
            rect->x++;
        }
        value = ((byte)rect->x & 0x3f) * '\x02';
    }
    else if (depth == 2) {
        (upload->vu_rect).width = (ushort)width;
        if (width < 0xe) {
            rect->x += 2;
        }
        value = (byte)rect->x & 0x3f;
    }
    else {
        (upload->vu_rect).width = (ushort)(width >> 2);
        if (width < 0x40) {
            rect->x++;
        }
        value = (char)rect->x << 2;
    }
    slot->dcs_u = value;
    WORD_AT(xy, 0) = slot->dcs_x;
    WORD_AT(xy, 2) = slot->dcs_y;
    /* Texture page: x / 64, y / 256, colour depth */
    slot->dcs_tpage = (ushort)WORD_AT(xy, 2) >> 4 & 0x10 | (ushort)(xy >> 6) & 0xf | (short)depth << 7;
    upload->vu_src = (void *)((short)part->cdp_dataOffset + data);
}

/* 0x43E920
   DRAW_CacheImage for images of several parts: one slot per part, chained through dcs_prev; returns the first
   slot */
DrawCacheSlot *DRAW_CacheImageMulti(CD_UIMAGE *image)
{
    CD_IMAGEPART *part;
    uint depth;
    DrawCacheSlot *slot;
    short *pSlotNo;
    CD_IMAGEPART *p;
    int size;
    ushort maxOffset;
    uint width;
    uint *dst;
    DrawCacheSlot *result;
    ushort dataOffset;
    DrawCacheSlot *firstSlot;
    short slotNo;

    part = image->cdu_parts;
    depth = (image->cdu_image).cdi_flags & 3;
    if (part->cdp_dataOffset == 0) {
        DEBUG_PrintToDebugger("ERROR: empty image %x\n",image);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    pSlotNo = &(image->cdu_image).cdi_cacheSlot;
    slotNo = *pSlotNo;
    if ((slotNo < -1) || (0x293 < slotNo)) {
        DEBUG_PrintToDebugger("ERROR: invalid cache slot number %d\n",(int)slotNo);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    slotNo = *pSlotNo;
    if (slotNo < 0) {
        if (((image->cdu_image).cdi_flags & 4) != 0) {
            size = 0;
            /* Unpacked size: parts with the same offset count once */
            maxOffset = 0;
            dataOffset = part->cdp_dataOffset;
            p = part;
            while (dataOffset != 0) {
                if ((short)maxOffset < (short)p->cdp_dataOffset) {
                    width = p->cdp_width + 7 & 0xfffffff8;
                    if (depth == 1) {
                        size += p->cdp_height * width;
                    }
                    else if (depth == 2) {
                        size += p->cdp_height * width * 2;
                    }
                    else {
                        size += ((int)(p->cdp_height * width) >> 1);
                    }
                    maxOffset = p->cdp_dataOffset;
                }
                p++;
                dataOffset = p->cdp_dataOffset;
            }
            pPrimBufCursor = (uint *)((int)pPrimBufCursor + size);
            if (pPrimBufEnd < pPrimBufCursor) {
                pPrimBufCursor = (uint *)((int)pPrimBufStart + size);
                dst = pPrimBufStart;
            }
            else {
                dst = (uint *)((int)pPrimBufCursor - size);
            }
            DRAW_UnpackImage(dst,(int *)(p + 1),size);
            image = (CD_UIMAGE *)(((int)dst - (int)(p + 1)) + (int)image);
        }
        firstSlot = lstDrawCacheSlots.dcs_prev;
        slot = &lstDrawCacheSlots;
        dataOffset = part->cdp_dataOffset;
        result = lstDrawCacheSlots.dcs_prev;
        while (dataOffset != 0) {
            slot = slot->dcs_prev;
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = -1;
                slot->dcs_owner = NULL;
            }
            DRAW_QueueSlotUpload(slot,part,(int)image,depth);
            dataOffset = part[1].cdp_dataOffset;
            part++;
        }
        firstSlot->dcs_owner = pSlotNo;
        *pSlotNo = (short)(firstSlot - aImageCacheSlots);
        lstDrawCacheSlots.dcs_prev = slot->dcs_prev;
        slot->dcs_prev->dcs_next = &lstDrawCacheSlots;
    }
    else {
        result = aImageCacheSlots + slotNo;
        dataOffset = part->cdp_dataOffset;
        slot = aImageCacheSlots[slotNo].dcs_next;
        while (dataOffset != 0) {
            slot = slot->dcs_prev;
            part++;
            dataOffset = part->cdp_dataOffset;
        }
        slot->dcs_prev->dcs_next = aImageCacheSlots[slotNo].dcs_next;
        result->dcs_next->dcs_prev = slot->dcs_prev;
    }
    result->dcs_next = lstDrawCacheSlots.dcs_next;
    (lstDrawCacheSlots.dcs_next)->dcs_prev = result;
    lstDrawCacheSlots.dcs_next = slot;
    slot->dcs_prev = &lstDrawCacheSlots;
    return result;
}

/* 0x43EB50
   Drops all cache slots that overlap a VRAM rectangle. bForever = the slots are never used again (font) */
void DRAW_ClearOverlappingSlots(RectT *rect, int bForever)
{
    DrawCacheSlot *slot;
    DrawCacheSlot *next;
    short height;
    short width;
    short x;
    short y;

    x = rect->x;
    y = rect->y;
    width = rect->width;
    height = rect->height;
    slot = lstDrawCacheSlots.dcs_next;
    if (lstDrawCacheSlots.dcs_next != &lstDrawCacheSlots) {
        do {
            if (((((int)slot->dcs_y < (int)height + (int)y) && ((int)y < slot->dcs_y + 0x20)) && ((int)slot->dcs_x < (int)width + (int)x)) && ((int)x < slot->dcs_x + 0x10)) {
                /* Taken out of the list, so the cache does not use it again until it is cleared */
                slot->dcs_prev->dcs_next = slot->dcs_next;
                next = slot->dcs_prev->dcs_next;
                slot->dcs_next->dcs_prev = slot->dcs_prev;
                if (bForever != 0) {
                    /* For ever: with dcs_prev = NULL, DRAW_CacheClear does not bring it back */
                    slot->dcs_prev = NULL;
                }
                if (slot->dcs_owner != NULL) {
                    *slot->dcs_owner = -1;
                    slot->dcs_owner = NULL;
                }
                slot->dcs_next = NULL;
                DEBUG_Printf("Reserving slot %d,%d\n",(int)next->dcs_x,(int)next->dcs_y);
            }
            else {
                next = slot->dcs_next;
            }
            slot = next;
        } while (next != &lstDrawCacheSlots);
    }
}

/* 0x43EC20
   Allocates a static VRAM rectangle for level textures (columns from x 320 down to y 480) and reserves the
   cache slots it covers */
void DRAW_AllocStaticVram(RectT *rect)
{
    short height;
    short y;

    /* A texture must not cross y 256 (texture page) */
    if ((u16StaticVramY < 0x101) && (0x100 < (int)rect->height + (int)u16StaticVramY)) {
        u16StaticVramY = 0x100;
    }
    /* Column full: next column */
    if (0x1e0 < (int)rect->height + (int)u16StaticVramY) {
        u16StaticVramX += u16StaticVramColW;
        u16StaticVramY = 0;
        u16StaticVramColW = 0;
    }
    if ((int)u16StaticVramX < (int)(((int)rect->width + (int)u16StaticVramX) - 1U & 0xffffffc0)) {
        u16StaticVramX = (u16StaticVramX + rect->width) - 1 & 0xffc0;
        u16StaticVramY = 0;
        u16StaticVramColW = 0;
    }
    if (u16StaticVramColW < rect->width) {
        u16StaticVramColW = rect->width;
    }
    height = rect->height;
    y = u16StaticVramY;
    rect->x = u16StaticVramX;
    rect->y = y;
    u16StaticVramY += height;
    DRAW_ClearOverlappingSlots(rect,0);
}

/* 0x43ECF0
   Puts a PLUT into the CLUT cache (16-colour slots x 320-511 or 256-colour x 512-1023, rows 480-511); the slot
   number is stored at plut[-1]; returns the CLUT id */
ushort DRAW_CacheClut(ushort *plut)
{
    VramUpload *upload;
    DrawCacheSlot *slot;
    DrawCacheSlot *slots;
    ushort *pSlotNo;
    DrawCacheSlot *lru;
    char *msg;
    short slotNo;
    ushort value;

    if ((char)plut[-2] == '\0') {
        lru = &lstClut16Slots;
        slots = aClut16Slots;
        value = plut[-1];
        if ((-2 < (short)value) && ((short)value < 0x180)) goto LAB_0043ed6f;
        msg = "ERROR: invalid clut cache slot number %d\n";
    }
    else {
        lru = &lstClut256Slots;
        slots = aClut256Slots;
        value = plut[-1];
        if ((-2 < (short)value) && ((short)value < 0x40)) {
LAB_0043ed6f:
            pSlotNo = plut + -1;
            if ((short)*pSlotNo < 0) {
                slot = lru->dcs_prev;
                lru->dcs_prev = slot->dcs_prev;
                slot->dcs_prev->dcs_next = lru;
                if (slot->dcs_owner != NULL) {
                    *slot->dcs_owner = -1;
                }
                slot->dcs_owner = (short *)pSlotNo;
                *pSlotNo = (ushort)(((int)slot - (int)slots) / 0x14);
                if (pPrimBufEnd < pPrimBufCursor + 4) {
                    upload = (VramUpload *)pPrimBufStart;
                    pPrimBufCursor = pPrimBufStart + 4;
                }
                else {
                    upload = (VramUpload *)pPrimBufCursor;
                    pPrimBufCursor += 4;
                }
                *pVramUploadTail = upload;
                upload = *pVramUploadTail;
                slotNo = slot->dcs_y;
                pVramUploadTail = &upload->vu_next;
                (upload->vu_rect).x = slot->dcs_x;
                (upload->vu_rect).y = slotNo;
                (upload->vu_rect).width = (-(ushort)((char)plut[-2] == '\0') & 0xff10) + 0x100;
                (upload->vu_rect).height = 1;
                upload->vu_src = plut;
            }
            else {
                slot = slots + (short)*pSlotNo;
                slot->dcs_prev->dcs_next = slot->dcs_next;
                slot->dcs_next->dcs_prev = slot->dcs_prev;
            }
            slot->dcs_next = lru->dcs_next;
            slot->dcs_prev = lru;
            slot->dcs_next->dcs_prev = slot;
            lru->dcs_next = slot;
            return slot->dcs_tpage;
        }
        msg = "ERROR: invalid 8bpp clut cache slot number %d\n";
    }
    DEBUG_PrintToDebugger(msg,(int)(short)value);
    /* Breakpoint (int 3): stops in the debugger, else the program ends */
    __debugbreak();
    return 0;
}

/* 0x43EE60
   Drops a PLUT from the CLUT cache */
void DRAW_UncacheClut(ushort *plut)
{
    DrawCacheSlot *slots;

    if (-1 < (short)plut[-1]) {
        if ((char)plut[-2] == '\0') {
            slots = aClut16Slots;
        }
        else {
            slots = aClut256Slots;
        }
        slots[(short)plut[-1]].dcs_owner = NULL;
        plut[-1] = 0xffff;
    }
}

/* 0x43EEA0
   Drops an image from the texture cache */
void DRAW_UncacheImage(CD_UIMAGE *image)
{
    short slotNo;

    slotNo = (image->cdu_image).cdi_cacheSlot;
    if (-1 < slotNo) {
        aImageCacheSlots[slotNo].dcs_owner = NULL;
        (image->cdu_image).cdi_cacheSlot = -1;
    }
}
