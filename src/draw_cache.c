#include "gex.h"

/* 0x43DC70
   Adds one image as primitives to both cel lists: one SPRT per part (POLY_FT4 when flipped), texture from the
   cache or the static table; list B copy is offset by (interpDx, interpDy); DR_MODE emitted when the tpage
   changes */
void DRAW_AddImageCels(CD_UIMAGE *image, short x, short y, ushort *plut, uint pixc, uint flipFlags, short interpDx,
                       short interpDy)
{
    CD_IMAGEPART *part;
    DrawCacheSlot *slot;
    DrawTexInfo *texInfo;
    SPRT *sprt;
    SPRT *sprtB;
    DR_MODE *mode;
    DR_MODE *modeB;
    POLY_FT4 *poly;
    POLY_FT4 *polyB;
    uint rgb;
    ushort clut;
    ushort tpage;
    short left;
    short right;
    short top;
    short bottom;
    byte depth;
    byte isStatic;
    byte u;
    byte v;
    byte w;
    byte h;

    isStatic = image->cdu_image.cdi_flags & 0x40;
    depth = image->cdu_image.cdi_flags & 3;
    if (isStatic) {
        texInfo = pObjTexInfo + image->cdu_image.cdi_cacheSlot;
    }
    else if (image->cdu_parts[1].cdp_dataOffset == 0) {
        slot = DRAW_CacheImage(image);
    }
    else {
        slot = DRAW_CacheImageMulti(image);
    }
    if (depth != 2) {
        clut = DRAW_CacheClut(plut);
    }
    rgb = DRAW_PixcToRGB(pixc);
    for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
        /* Place of the part in VRAM */
        if (isStatic) {
            tpage = texInfo->dti_tpage;
            u = texInfo->dti_u;
            v = texInfo->dti_v;
            texInfo++;
        }
        else {
            tpage = slot->dcs_tpage;
            u = slot->dcs_u;
            v = slot->dcs_v;
            slot = slot->dcs_prev;
        }
        if ((pixc & 1) == 0) {
            tpage |= 0x20;
        }
        w = part->cdp_width;
        h = part->cdp_height;
        if ((flipFlags & (OB_FLIPX | OB_FLIPY)) == 0) {
            /* SPRT; the copy for list B is moved by the interpolation delta */
            sprt = DRAW_AllocPrim(10);
            sprtB = sprt + 1;
            sprt->r0 = (uchar)rgb;
            sprt->g0 = (uchar)(rgb >> 8);
            sprt->b0 = (uchar)(rgb >> 16);
            sprt->code = (pixc & 0x8080) == 0 ? 0x64 : 0x66;
            sprt->clut = clut;
            sprt->x0 = part->cdp_x + x;
            sprt->y0 = part->cdp_y + y;
            sprt->w = w;
            sprt->h = h;
            sprt->u0 = u;
            sprt->v0 = v;
            *sprtB = *sprt;
            sprtB->x0 -= interpDx;
            sprtB->y0 -= interpDy;
            if (tpage != u16LastTPage) {
                /* Other texture page: a DR_MODE comes first */
                u16LastTPage = tpage;
                mode = DRAW_AllocPrim(6);
                modeB = mode + 1;
                SetDrawMode(mode, 0, 1, tpage);
                *modeB = *mode;
                DRAW_LinkPrims(&mode->tag, &modeB->tag);
            }
            DRAW_LinkPrims(&sprt->tag, &sprtB->tag);
            continue;
        }
        /* Flipped: POLY_FT4 with mirrored corners. The texture starts one texel earlier on a mirrored side; if that is
           not possible, the picture is one texel smaller */
        if ((flipFlags & OB_FLIPY) != 0) {
            top = y - part->cdp_y;
            bottom = top - h;
            if (v == 0) {
                h--;
            }
            else {
                v--;
            }
        }
        else {
            top = y + part->cdp_y;
            bottom = top + h;
            if (v + h == 256) {
                h--;
            }
        }
        if ((flipFlags & OB_FLIPX) != 0) {
            left = x - part->cdp_x;
            right = left - w;
            if (u != 0) {
                u--;
            }
            else if (depth == 1) {
                /* 8 bit: last column of the texture page before this one */
                tpage--;
                u = 127;
            }
            else {
                w--;
            }
        }
        else {
            left = x + part->cdp_x;
            right = left + w;
            if (u + w == 256) {
                w--;
            }
        }
        poly = DRAW_AllocPrim(20);
        polyB = poly + 1;
        poly->r0 = (uchar)rgb;
        poly->g0 = (uchar)(rgb >> 8);
        poly->b0 = (uchar)(rgb >> 16);
        poly->code = (pixc & 0x8080) == 0 ? 0x2c : 0x2e;
        poly->clut = clut;
        poly->tpage = tpage;
        poly->x0 = left;
        poly->y0 = top;
        poly->u0 = u;
        poly->v0 = v;
        poly->x1 = right;
        poly->y1 = top;
        poly->u1 = u + w;
        poly->v1 = v;
        poly->x2 = left;
        poly->y2 = bottom;
        poly->u2 = u;
        poly->v2 = v + h;
        poly->x3 = right;
        poly->y3 = bottom;
        poly->u3 = u + w;
        poly->v3 = v + h;
        *polyB = *poly;
        polyB->x0 -= interpDx;
        polyB->x1 -= interpDx;
        polyB->x2 -= interpDx;
        polyB->x3 -= interpDx;
        polyB->y0 -= interpDy;
        polyB->y1 -= interpDy;
        polyB->y2 -= interpDy;
        polyB->y3 -= interpDy;
        DRAW_LinkPrims(&poly->tag, &polyB->tag);
        u16LastTPage = tpage;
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
        rgb = aPixcBrightness[(pixc & 0x1f00) >> 8];
        if (uFadeRgb != 0x808080) {
            rgb &= 0xff;
            rgb = (((u8FadeG * rgb) & 0x7f80) >> 7) * 256 + (((u8FadeB * rgb) & 0x7f80) >> 7) * 0x10000 +
                  (((u8FadeR * rgb) & 0x7f80) >> 7);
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
    int x;
    DrawCacheSlot *slot;
    int y;
    DrawCacheSlot *clutSlot;

    DEBUG_Printf("DRAW_CacheInit()\n");
    slot = aImageCacheSlots;
    /* Texture cache: x 320..1023 (16-word columns), y 0..479 (32 rows) */
    for (x = 320; x < 1024; x += 16) {
        for (y = 0; y < 480; y += 32) {
            slot->dcs_x = (short)x;
            slot->dcs_y = (short)y;
            slot->dcs_owner = NULL;
            slot->dcs_v = (uchar)y;
            slot->dcs_prev = slot;
            slot++;
        }
    }
    slot = aClut16Slots;
    /* 16-colour CLUT slots: x 320..511, rows 480..511 */
    for (x = 320; x < 512; x += 16) {
        clutSlot = slot;
        for (y = 480; y < 512; y++) {
            clutSlot->dcs_x = (short)x;
            clutSlot->dcs_y = (short)y;
            clutSlot->dcs_owner = NULL;
            slot = clutSlot + 1;
            clutSlot->dcs_tpage = GetClut(x, y);
            clutSlot = slot;
        }
    }
    slot = aClut256Slots;
    /* 256-colour CLUT slots: x 512, 768, rows 480..511 */
    for (x = 0x200; x < 1024; x += 0x100) {
        clutSlot = slot;
        for (y = 480; y < 512; y++) {
            clutSlot->dcs_x = (short)x;
            clutSlot->dcs_y = (short)y;
            clutSlot->dcs_owner = NULL;
            slot = clutSlot + 1;
            clutSlot->dcs_tpage = GetClut(x, y);
            clutSlot = slot;
        }
    }
    DRAW_CacheClear(1);
}

/* 0x43E430
   Empties the caches. bResetAll also returns the slots taken by level textures
   [OFFICIAL_STRING] function prints its own name in the PC build */
void DRAW_CacheClear(int bResetAll)
{
    DrawCacheSlot *slot;
    int i;

    DEBUG_Printf("DRAW_CacheClear()\n");
    lstDrawCacheSlots.dcs_prev = &lstDrawCacheSlots;
    for (i = 0; i < 660; i++) {
        /* dcs_prev 0: taken by the font, never returned. dcs_next 0: taken by a level texture */
        if (aImageCacheSlots[i].dcs_prev != NULL && (bResetAll != 0 || aImageCacheSlots[i].dcs_next != NULL)) {
            lstDrawCacheSlots.dcs_prev->dcs_next = &aImageCacheSlots[i];
            aImageCacheSlots[i].dcs_prev = lstDrawCacheSlots.dcs_prev;
            if (aImageCacheSlots[i].dcs_owner != NULL) {
                *aImageCacheSlots[i].dcs_owner = -1;
                aImageCacheSlots[i].dcs_owner = NULL;
            }
            lstDrawCacheSlots.dcs_prev = &aImageCacheSlots[i];
        }
    }
    /* All 16-colour, then all 256-colour palette slots */
    lstDrawCacheSlots.dcs_prev->dcs_next = &lstDrawCacheSlots;
    slot = aClut16Slots;
    do {
        lstClut16Slots.dcs_prev = slot;
        slot = lstClut16Slots.dcs_prev + 1;
        lstClut16Slots.dcs_prev->dcs_next = slot;
        lstClut16Slots.dcs_prev->dcs_prev = lstClut16Slots.dcs_prev - 1;
        if (lstClut16Slots.dcs_prev->dcs_owner != NULL) {
            *lstClut16Slots.dcs_prev->dcs_owner = -1;
            lstClut16Slots.dcs_prev->dcs_owner = NULL;
        }
    } while (slot < aClut16Slots + 0x180);
    lstClut16Slots.dcs_prev->dcs_next = &lstClut16Slots;
    aClut16Slots[0].dcs_prev = &lstClut16Slots;
    lstClut16Slots.dcs_next = aClut16Slots;
    slot = aClut256Slots;
    do {
        lstClut256Slots.dcs_prev = slot;
        slot = lstClut256Slots.dcs_prev + 1;
        lstClut256Slots.dcs_prev->dcs_next = slot;
        lstClut256Slots.dcs_prev->dcs_prev = lstClut256Slots.dcs_prev - 1;
        if (lstClut256Slots.dcs_prev->dcs_owner != NULL) {
            *lstClut256Slots.dcs_prev->dcs_owner = -1;
            lstClut256Slots.dcs_prev->dcs_owner = NULL;
        }
    } while (slot < aClut256Slots + 0x40);
    lstClut256Slots.dcs_prev->dcs_next = &lstClut256Slots;
    aClut256Slots[0].dcs_prev = &lstClut256Slots;
    lstClut256Slots.dcs_next = aClut256Slots;
    pCelListTailA = aCelListA;
    /* Level textures start again at x 320 */
    u16StaticVramX = 320;
    u16StaticVramY = 0;
    bCelListBuffer = 0;
    aCelListA[0] &= 0xffffff;
    pCelListTailB = aCelListB;
    aCelListB[0] &= 0xffffff;
    u16LastTPage = 0;
}

/* Bytes of w x h pixels. depth 0 = 4 bits, 1 = 8 bits, 2 = 16 bits per pixel */
static int DRAW_PixelBytes(int w, int h, int depth)
{
    if (depth == 1) {
        return w * h;
    }
    if (depth == 2) {
        return w * h * 2;
    }
    return w * h / 2;
}

/* Takes a slot out of its LRU list */
static void DRAW_UnlinkSlot(DrawCacheSlot *slot)
{
    slot->dcs_prev->dcs_next = slot->dcs_next;
    slot->dcs_next->dcs_prev = slot->dcs_prev;
}

/* Puts a slot at the front of an LRU list: most recently used */
static void DRAW_LinkSlotFirst(DrawCacheSlot *list, DrawCacheSlot *slot)
{
    slot->dcs_next = list->dcs_next;
    slot->dcs_prev = list;
    slot->dcs_next->dcs_prev = slot;
    list->dcs_next = slot;
}

/* 0x43E580
   Puts a one-slot image into the texture cache (LRU): reuses its slot or evicts the oldest, unpacks RLE data
   into the prim buffer and queues the VRAM upload; returns its slot */
DrawCacheSlot *DRAW_CacheImage(CD_UIMAGE *image)
{
    DrawCacheSlot *slot;
    byte *base;
    void *pixels;
    int size;
    int slotNo;
    int depth;

    if (image->cdu_parts[0].cdp_dataOffset == 0) {
        DEBUG_PrintToDebugger("ERROR: empty image %x\n", image);
        /* Stops in the debugger, else the program ends */
        __debugbreak();
        return NULL;
    }
    /* 660 slots; -1 = not in the cache */
    slotNo = image->cdu_image.cdi_cacheSlot;
    if (slotNo < -1 || slotNo >= 660) {
        DEBUG_PrintToDebugger("ERROR: invalid cache slot number %d\n", slotNo);
        __debugbreak();
        return NULL;
    }
    if (slotNo >= 0) {
        slot = &aImageCacheSlots[slotNo];
        DRAW_UnlinkSlot(slot);
    }
    else {
        depth = image->cdu_image.cdi_flags & 3;
        base = (byte *)image;
        if ((image->cdu_image.cdi_flags & 4) != 0) {
            /* Packed: unpack into the primitive buffer. The pixels start behind the 0 entry of the part list, and
               cdp_dataOffset counts from the start of the image */
            size = DRAW_PixelBytes((image->cdu_parts[0].cdp_width + 7) & 0xf8, image->cdu_parts[0].cdp_height, depth);
            pixels = DRAW_AllocPrim(size / 4);
            DRAW_UnpackImage(pixels, (int *)&image->cdu_parts[2], size);
            base = (byte *)pixels - ((byte *)&image->cdu_parts[2] - (byte *)image);
        }
        /* Take the least recently used slot from its old image */
        slot = lstDrawCacheSlots.dcs_prev;
        if (slot->dcs_owner != NULL) {
            *slot->dcs_owner = -1;
        }
        DRAW_UnlinkSlot(slot);
        slot->dcs_owner = &image->cdu_image.cdi_cacheSlot;
        image->cdu_image.cdi_cacheSlot = (short)(slot - aImageCacheSlots);
        DRAW_QueueSlotUpload(slot, image->cdu_parts, base, depth);
    }
    DRAW_LinkSlotFirst(&lstDrawCacheSlots, slot);
    return slot;
}

/* 0x43E730
   RLE unpack in dwords: control byte bit 7 = repeat the next dword, else copy; count = low 7 bits (0 = 128);
   control bytes after the size word, data at src + *src */
void DRAW_UnpackImage(uint *dst, int *src, int size)
{
    uint count;
    uint *data;
    byte *ctl;
    byte ctrl;
    uint *end;
    uint value;

    data = (uint *)(*src + (int)src);
    end = (uint *)(size + (int)dst);
    DEBUG_Printf("Unpacking %d bytes, control at %x, data at %x\n", size, src + 1, data);
    ctl = (byte *)(src + 1);
    while (dst < end) {
        ctrl = *ctl;
        ctl++;
        if ((ctrl & 0x80) == 0) {
            count = ctrl & 0x7f;
            if ((ctrl & 0x7f) == 0) {
                count = 128;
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
                count = 128;
            }
            for (; count != 0; count--) {
                *dst = *data;
                dst++;
            }
            data++;
        }
    }
    if (dst != end) {
        DEBUG_PrintToDebugger("ERROR: Unpacked from %x, data actual end %x, wanted end %x\n", src, dst, end);
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
        return;
    }
    if ((byte *)(*src + (int)src) < ctl - 1) {
        DEBUG_PrintToDebugger("ERROR: Unpacked from %x, control actual end %x, wanted end %x\n", src, ctl,
                              (byte *)(*src + (int)src));
        /* Breakpoint (int 3): stops in the debugger, else the program ends */
        __debugbreak();
    }
}

/* 0x43E800
   Queues a VramUpload of one image part into a cache slot and sets the slot tpage/u/v for the depth */
void DRAW_QueueSlotUpload(DrawCacheSlot *slot, CD_IMAGEPART *part, byte *data, int depth)
{
    VramUpload *upload;
    RectT *rect;
    int width;

    upload = DRAW_AllocPrim(4);
    *pVramUploadTail = upload;
    pVramUploadTail = &upload->vu_next;
    upload->vu_src = data + (short)part->cdp_dataOffset;
    rect = &upload->vu_rect;
    rect->x = slot->dcs_x;
    rect->y = slot->dcs_y;
    /* Smaller than the slot: leave one free row, below also a free column */
    rect->height = part->cdp_height;
    if (part->cdp_height < 32) {
        rect->y++;
    }
    slot->dcs_v = (uchar)rect->y;
    /* The width counts in 16 bit pixels */
    width = (part->cdp_width + 7) & 0xf8;
    if (depth == 1) {
        rect->width = width / 2;
        if (width < 32) {
            rect->x++;
        }
        slot->dcs_u = (rect->x & 0x3f) * 2;
    }
    else if (depth == 2) {
        rect->width = width;
        if (width < 14) {
            rect->x += 2;
        }
        slot->dcs_u = rect->x & 0x3f;
    }
    else {
        rect->width = width / 4;
        if (width < 64) {
            rect->x++;
        }
        slot->dcs_u = (uchar)(rect->x * 4);
    }
    /* Texture page: x / 64, y / 256, colour depth */
    slot->dcs_tpage = ((slot->dcs_x >> 6) & 0xf) | ((slot->dcs_y >> 4) & 0x10) | (depth << 7);
}

/* 0x43E920
   DRAW_CacheImage for images of several parts: one slot per part, chained through dcs_prev; returns the first
   slot */
DrawCacheSlot *DRAW_CacheImageMulti(CD_UIMAGE *image)
{
    CD_IMAGEPART *part;
    DrawCacheSlot *firstSlot;
    DrawCacheSlot *slot;
    byte *base;
    void *pixels;
    int maxOffset;
    int size;
    int slotNo;
    int depth;

    if (image->cdu_parts[0].cdp_dataOffset == 0) {
        DEBUG_PrintToDebugger("ERROR: empty image %x\n", image);
        /* Stops in the debugger, else the program ends */
        __debugbreak();
        return NULL;
    }
    slotNo = image->cdu_image.cdi_cacheSlot;
    if (slotNo < -1 || slotNo >= 660) {
        DEBUG_PrintToDebugger("ERROR: invalid cache slot number %d\n", slotNo);
        __debugbreak();
        return NULL;
    }
    if (slotNo < 0) {
        depth = image->cdu_image.cdi_flags & 3;
        base = (byte *)image;
        if ((image->cdu_image.cdi_flags & 4) != 0) {
            /* Unpacked size: parts with the same offset count once */
            size = 0;
            maxOffset = 0;
            for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
                if ((short)part->cdp_dataOffset > maxOffset) {
                    size += DRAW_PixelBytes((part->cdp_width + 7) & ~7, part->cdp_height, depth);
                    maxOffset = (short)part->cdp_dataOffset;
                }
            }
            /* Behind the 0 entry of the part list: the packed pixels */
            part++;
            pixels = DRAW_AllocPrim(size / 4);
            DRAW_UnpackImage(pixels, (int *)part, size);
            base = (byte *)pixels - ((byte *)part - (byte *)image);
        }
        /* Take the least recently used slots from their old images, one for each part */
        firstSlot = lstDrawCacheSlots.dcs_prev;
        slot = &lstDrawCacheSlots;
        for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
            slot = slot->dcs_prev;
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = -1;
                slot->dcs_owner = NULL;
            }
            DRAW_QueueSlotUpload(slot, part, base, depth);
        }
        firstSlot->dcs_owner = &image->cdu_image.cdi_cacheSlot;
        image->cdu_image.cdi_cacheSlot = (short)(firstSlot - aImageCacheSlots);
    }
    else {
        firstSlot = &aImageCacheSlots[slotNo];
        slot = firstSlot->dcs_next;
        for (part = image->cdu_parts; part->cdp_dataOffset != 0; part++) {
            slot = slot->dcs_prev;
        }
    }
    /* Move the whole chain, slot (last part) to firstSlot, to the front: most recently used */
    slot->dcs_prev->dcs_next = firstSlot->dcs_next;
    firstSlot->dcs_next->dcs_prev = slot->dcs_prev;
    firstSlot->dcs_next = lstDrawCacheSlots.dcs_next;
    lstDrawCacheSlots.dcs_next->dcs_prev = firstSlot;
    lstDrawCacheSlots.dcs_next = slot;
    slot->dcs_prev = &lstDrawCacheSlots;
    return firstSlot;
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
            if ((int)slot->dcs_y < (int)height + (int)y && (int)y < slot->dcs_y + 32 &&
                (int)slot->dcs_x < (int)width + (int)x && (int)x < slot->dcs_x + 16) {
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
                DEBUG_Printf("Reserving slot %d,%d\n", (int)next->dcs_x, (int)next->dcs_y);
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
    if (u16StaticVramY <= 256 && (int)rect->height + (int)u16StaticVramY > 256) {
        u16StaticVramY = 0x100;
    }
    /* Column full: next column */
    if ((int)rect->height + (int)u16StaticVramY > 480) {
        u16StaticVramX += u16StaticVramColW;
        u16StaticVramY = 0;
        u16StaticVramColW = 0;
    }
    if ((int)u16StaticVramX < (int)(((int)rect->width + (int)u16StaticVramX - 1U) & 0xffffffc0)) {
        u16StaticVramX = (u16StaticVramX + rect->width - 1) & 0xffc0;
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
    DRAW_ClearOverlappingSlots(rect, 0);
}

/* 0x43ECF0
   Puts a PLUT into the CLUT cache (16-colour slots x 320-511 or 256-colour x 512-1023, rows 480-511); the slot
   number is stored at plut[-1]; returns the CLUT id */
ushort DRAW_CacheClut(ushort *plut)
{
    DrawCacheSlot *list;
    DrawCacheSlot *slots;
    DrawCacheSlot *slot;
    VramUpload *upload;
    char *msg;
    short *pSlotNo;
    int nSlots;
    bool b16Colours;

    /* In front of the colours: number of colours (0 = 16), number of the slot (-1 = not in the cache) */
    b16Colours = (plut[-2] & 0xff) == 0;
    pSlotNo = (short *)&plut[-1];
    if (b16Colours) {
        list = &lstClut16Slots;
        slots = aClut16Slots;
        nSlots = 384;
        msg = "ERROR: invalid clut cache slot number %d\n";
    }
    else {
        list = &lstClut256Slots;
        slots = aClut256Slots;
        nSlots = 64;
        msg = "ERROR: invalid 8bpp clut cache slot number %d\n";
    }
    if (*pSlotNo < -1 || *pSlotNo >= nSlots) {
        DEBUG_PrintToDebugger(msg, *pSlotNo);
        /* Stops in the debugger, else the program ends */
        __debugbreak();
        return 0;
    }
    if (*pSlotNo >= 0) {
        slot = &slots[*pSlotNo];
        DRAW_UnlinkSlot(slot);
    }
    else {
        /* Take the least recently used slot from its old palette */
        slot = list->dcs_prev;
        DRAW_UnlinkSlot(slot);
        if (slot->dcs_owner != NULL) {
            *slot->dcs_owner = -1;
        }
        slot->dcs_owner = pSlotNo;
        *pSlotNo = (short)(slot - slots);
        upload = DRAW_AllocPrim(4);
        *pVramUploadTail = upload;
        pVramUploadTail = &upload->vu_next;
        upload->vu_rect.x = slot->dcs_x;
        upload->vu_rect.y = slot->dcs_y;
        upload->vu_rect.width = b16Colours ? 16 : 256;
        upload->vu_rect.height = 1;
        upload->vu_src = plut;
    }
    DRAW_LinkSlotFirst(list, slot);
    return slot->dcs_tpage;
}

/* 0x43EE60
   Drops a PLUT from the CLUT cache */
void DRAW_UncacheClut(ushort *plut)
{
    DrawCacheSlot *slots;

    if ((short)plut[-1] >= 0) {
        if ((char)plut[-2] == 0) {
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

    slotNo = image->cdu_image.cdi_cacheSlot;
    if (slotNo >= 0) {
        aImageCacheSlots[slotNo].dcs_owner = NULL;
        image->cdu_image.cdi_cacheSlot = -1;
    }
}
