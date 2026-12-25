#include "gex.h"

/* 0x43DC70
   Adds one image as primitives to both cel lists: one SPRT per part (POLY_FT4 when flipped), texture from the
   cache or the static table; list B copy is offset by (interpDx, interpDy); DR_MODE emitted when the tpage
   changes */
void DRAW_AddImageCels(CD_UIMAGE *image, short x, short y, ushort *plut, uint pixc, uint flipFlags, short interpDx,
                       short interpDy)
{
    CD_IMAGEPART *part;
    PartTextures textures;
    DrawTexInfo tex;
    SPRT *sprt;
    DR_MODE *mode;
    POLY_FT4 *poly;
    uint rgb;
    ushort clut;
    ushort tpage;
    short left;
    short right;
    short top;
    short bottom;
    byte depth;
    byte transparent;
    byte u;
    byte v;
    byte w;
    byte h;

    depth = image->cdu_image.cdi_flags & IMG_DEPTH_MASK;
    textures = DRAW_FindTextures(image);
    /* 16-bit pictures have no palette */
    clut = depth != TEX_16BIT ? DRAW_CacheClut(plut) : 0;
    rgb = DRAW_PixcToRGB(pixc);
    transparent = (pixc & PIXC_TRANSPARENT) != 0 ? PRIM_TRANSPARENT : 0;
    for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
        tex = DRAW_NextTexture(&textures, pixc);
        tpage = tex.dti_tpage;
        u = tex.dti_u;
        v = tex.dti_v;
        w = part->cdp_width;
        h = part->cdp_height;
        if ((flipFlags & (OB_FLIPX | OB_FLIPY)) == 0) {
            /* SPRT; the copy for list B is moved by the interpolation delta */
            sprt = DRAW_AllocPrim(2 * sizeof(SPRT));
            sprt->tag.r0 = RGB24_R(rgb);
            sprt->tag.g0 = RGB24_G(rgb);
            sprt->tag.b0 = RGB24_B(rgb);
            sprt->tag.code = PRIM_SPRT | transparent;
            sprt->clut = clut;
            sprt->x0 = part->cdp_x + x;
            sprt->y0 = part->cdp_y + y;
            sprt->w = w;
            sprt->h = h;
            sprt->u0 = u;
            sprt->v0 = v;
            sprt[1] = sprt[0];
            sprt[1].x0 -= interpDx;
            sprt[1].y0 -= interpDy;
            if (tpage != u16LastTPage) {
                /* Other texture page: a DR_MODE comes first */
                u16LastTPage = tpage;
                mode = DRAW_AllocPrim(2 * sizeof(DR_MODE));
                SetDrawMode(mode, 0, 1, tpage);
                mode[1] = mode[0];
                DRAW_LinkPrims(&mode[0].tag, &mode[1].tag);
            }
            DRAW_LinkPrims(&sprt[0].tag, &sprt[1].tag);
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
            if (v + h == TPAGE_HEIGHT) {
                h--;
            }
        }
        if ((flipFlags & OB_FLIPX) != 0) {
            left = x - part->cdp_x;
            right = left - w;
            if (u != 0) {
                u--;
            }
            else if (depth == TEX_8BIT) {
                /* Last column of the texture page before this one */
                tpage--;
                u = TPAGE_STEP * 2 - 1;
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
        poly = DRAW_AllocPrim(2 * sizeof(POLY_FT4));
        poly->tag.r0 = RGB24_R(rgb);
        poly->tag.g0 = RGB24_G(rgb);
        poly->tag.b0 = RGB24_B(rgb);
        poly->tag.code = PRIM_POLY_FT4 | transparent;
        poly->clut = clut;
        poly->tpage = tpage;
        DRAW_SetPolyRect(poly, left, top, right, bottom);
        DRAW_SetPolyTexture(poly, u, v, u + w, v + h);
        DRAW_CopyPoly(poly, -interpDx, -interpDy);
        DRAW_LinkPrims(&poly[0].tag, &poly[1].tag);
        u16LastTPage = tpage;
    }
}

/* 0x43E2C0
   Primitive colour (0xBBGGRR) for a pixc: its brightness times the fade colour, or the fade colour alone */
uint DRAW_PixcToRGB(uint pixc)
{
    uint grey;
    int brightness;

    if ((pixc & PIXC_FADE) == 0) {
        grey = aPixcBrightness[PIXC_BRIGHTNESS(pixc)];
        if (uFadeRgb == RGB24_NORMAL) {
            return grey;
        }
        brightness = RGB24_R(grey);
        return MAKE_RGB24((uchar)(u8FadeR * brightness / PRIM_COLOUR_NORMAL),
                          (uchar)(u8FadeG * brightness / PRIM_COLOUR_NORMAL),
                          (uchar)(u8FadeB * brightness / PRIM_COLOUR_NORMAL));
    }
    if ((pixc & PIXC_FADE_FULL) == PIXC_FADE_FULL) {
        return uFadeRgb;
    }
    /* Half of each part */
    return (uFadeRgb & 0xfefefe) >> 1;
}

/* Places of the palette slots: columns x0 to x1, one pixel row for each palette */
static void DRAW_InitClutSlots(DrawCacheSlot *slot, int x0, int x1, int nColours)
{
    int x;
    int y;

    for (x = x0; x < x1; x += nColours) {
        for (y = CLUT_CACHE_Y; y < VRAM_HEIGHT; y++) {
            slot->dcs_x = x;
            slot->dcs_y = y;
            slot->dcs_owner = NULL;
            slot->dcs_tpage = CLUT_ID(x, y);
            slot++;
        }
    }
}

/* 0x43E350
   Sets up the VRAM slots of the texture and palette caches
   [OFFICIAL_STRING] function prints its own name in the PC build */
void DRAW_CacheInit(void)
{
    DrawCacheSlot *slot;
    int x;
    int y;

    DEBUG_Printf("DRAW_CacheInit()\n");
    slot = aImageCacheSlots;
    for (x = TEXTURE_CACHE_X; x < VRAM_WIDTH; x += TEXTURE_SLOT_WIDTH) {
        for (y = 0; y < CLUT_CACHE_Y; y += TEXTURE_SLOT_HEIGHT) {
            slot->dcs_x = x;
            slot->dcs_y = y;
            slot->dcs_owner = NULL;
            slot->dcs_v = (uchar)y;
            slot->dcs_prev = slot;
            slot++;
        }
    }
    DRAW_InitClutSlots(aClut16Slots, CLUT_16_X, CLUT_256_X, 16);
    DRAW_InitClutSlots(aClut256Slots, CLUT_256_X, VRAM_WIDTH, 256);
    DRAW_CacheClear(1);
}

/* Puts all slots into the list, in their order, and forgets their palettes */
static void DRAW_ClearClutSlots(DrawCacheSlot *list, DrawCacheSlot *slots, int nSlots)
{
    int i;

    for (i = 0; i < nSlots; i++) {
        slots[i].dcs_next = &slots[i + 1];
        slots[i].dcs_prev = &slots[i - 1];
        if (slots[i].dcs_owner != NULL) {
            *slots[i].dcs_owner = NOT_CACHED;
            slots[i].dcs_owner = NULL;
        }
    }
    slots[0].dcs_prev = list;
    slots[nSlots - 1].dcs_next = list;
    list->dcs_next = &slots[0];
    list->dcs_prev = &slots[nSlots - 1];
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
    for (i = 0; i < NUM_TEXTURE_SLOTS; i++) {
        slot = &aImageCacheSlots[i];
        /* dcs_prev 0: taken by the font, never returned. dcs_next 0: taken by a level texture */
        if (slot->dcs_prev != NULL && (bResetAll != 0 || slot->dcs_next != NULL)) {
            lstDrawCacheSlots.dcs_prev->dcs_next = slot;
            slot->dcs_prev = lstDrawCacheSlots.dcs_prev;
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = NOT_CACHED;
                slot->dcs_owner = NULL;
            }
            lstDrawCacheSlots.dcs_prev = slot;
        }
    }
    lstDrawCacheSlots.dcs_prev->dcs_next = &lstDrawCacheSlots;
    DRAW_ClearClutSlots(&lstClut16Slots, aClut16Slots, NUM_CLUT_16_SLOTS);
    DRAW_ClearClutSlots(&lstClut256Slots, aClut256Slots, NUM_CLUT_256_SLOTS);
    /* Level textures start again on the left */
    u16StaticVramX = TEXTURE_CACHE_X;
    u16StaticVramY = 0;
    /* Both drawing lists are empty */
    bCelListBuffer = 0;
    GFX_StartCelLists();
    u16LastTPage = 0;
}

/* Bytes of w x h pixels. depth 0 = 4 bits, 1 = 8 bits, 2 = 16 bits per pixel */
static int DRAW_PixelBytes(int w, int h, int depth)
{
    if (depth == TEX_8BIT) {
        return w * h;
    }
    if (depth == TEX_16BIT) {
        return w * h * 2;
    }
    return w * h / 2;
}

/* Rows of a picture are stored in multiples of 8 pixels */
static int DRAW_StoredWidth(CD_IMAGEPART *part)
{
    return ROUND_UP(part->cdp_width, 8);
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

/* Parts of an image with the same pixels count once */
static uint DRAW_ImageBytes(CD_UIMAGE *image, int depth)
{
    CD_IMAGEPART *part;
    uint size;
    int maxOffset;

    size = 0;
    maxOffset = -1;
    for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
        if (part->cdp_offset > maxOffset) {
            size += DRAW_PixelBytes(DRAW_StoredWidth(part), part->cdp_height, depth);
            maxOffset = part->cdp_offset;
        }
    }
    return size;
}

/* Pixels of an image, unpacked into the primitive buffer if necessary */
static const byte *DRAW_GetPixels(CD_UIMAGE *image, uint *pSize)
{
    byte *pixels;
    uint size;

    if ((image->cdu_image.cdi_flags & IMG_PACKED) == 0) {
        *pSize = image->cdu_size;
        return image->cdu_pixels;
    }
    size = DRAW_ImageBytes(image, image->cdu_image.cdi_flags & IMG_DEPTH_MASK);
    pixels = DRAW_AllocPrim(size);
    DRAW_UnpackImage(pixels, size, image->cdu_pixels, image->cdu_size);
    *pSize = size;
    return pixels;
}

static void DRAW_CheckCacheSlot(CD_UIMAGE *image)
{
    if (image->cdu_nParts == 0) {
        ERR_Fatal("Empty image");
    }
    if (image->cdu_image.cdi_cacheSlot < NOT_CACHED || image->cdu_image.cdi_cacheSlot >= NUM_TEXTURE_SLOTS) {
        ERR_Fatal("Invalid cache slot number %d", image->cdu_image.cdi_cacheSlot);
    }
}

/* 0x43E580
   Puts a one-slot image into the texture cache (LRU): reuses its slot or evicts the oldest, unpacks RLE data
   into the prim buffer and queues the VRAM upload; returns its slot */
DrawCacheSlot *DRAW_CacheImage(CD_UIMAGE *image)
{
    DrawCacheSlot *slot;
    const byte *pixels;
    uint size;

    DRAW_CheckCacheSlot(image);
    if (image->cdu_image.cdi_cacheSlot >= 0) {
        slot = &aImageCacheSlots[image->cdu_image.cdi_cacheSlot];
        DRAW_UnlinkSlot(slot);
    }
    else {
        pixels = DRAW_GetPixels(image, &size);
        /* Take the least recently used slot from its old image */
        slot = lstDrawCacheSlots.dcs_prev;
        if (slot->dcs_owner != NULL) {
            *slot->dcs_owner = NOT_CACHED;
        }
        DRAW_UnlinkSlot(slot);
        slot->dcs_owner = &image->cdu_image.cdi_cacheSlot;
        image->cdu_image.cdi_cacheSlot = (short)(slot - aImageCacheSlots);
        DRAW_QueueSlotUpload(slot, image->cdu_parts, pixels, size,
                             image->cdu_image.cdi_flags & IMG_DEPTH_MASK);
    }
    DRAW_LinkSlotFirst(&lstDrawCacheSlots, slot);
    return slot;
}

/* 0x43E730
   RLE unpack in dwords: control byte bit 7 = repeat the next dword, else copy; count = low 7 bits (0 = 128).
   First comes the place of the data, then the control bytes, then the data */
void DRAW_UnpackImage(byte *dst, uint size, const byte *src, uint srcSize)
{
    uint control;
    uint data;
    uint dataStart;
    uint pos;
    uint count;
    uint i;

    dataStart = srcSize >= 4 ? UTL_ReadU32(src) : 0;
    data = dataStart;
    control = 4;
    pos = 0;
    DEBUG_Printf("Unpacking %d bytes\n", size);
    while (pos < size) {
        if (control >= srcSize) {
            ERR_Fatal("Packed image: no end");
        }
        count = src[control] & 0x7f;
        if (count == 0) {
            count = 128;
        }
        if (count * 4 > size - pos || data > srcSize || ((src[control] & 0x80) == 0 ? count * 4 : 4) > srcSize - data) {
            ERR_Fatal("Packed image: %d dwords at %d of %d", count, pos, size);
        }
        if ((src[control] & 0x80) == 0) {
            memcpy(dst + pos, src + data, count * 4);
            data += count * 4;
        }
        else {
            for (i = 0; i < count; i++) {
                memcpy(dst + pos + i * 4, src + data, 4);
            }
            data += 4;
        }
        pos += count * 4;
        control++;
    }
    if (control - 1 > dataStart) {
        ERR_Fatal("Packed image: control bytes end at %d instead of %d", control, dataStart);
    }
}

/* New entry at the end of the upload queue */
static VramUpload *DRAW_QueueUpload(void)
{
    VramUpload *upload;

    upload = DRAW_AllocPrim(sizeof(VramUpload));
    *pVramUploadTail = upload;
    pVramUploadTail = &upload->vu_next;
    return upload;
}

/* 0x43E800
   Queues a VramUpload of one image part into a cache slot and sets the slot tpage/u/v for the depth. pixels: size
   bytes */
void DRAW_QueueSlotUpload(DrawCacheSlot *slot, CD_IMAGEPART *part, const byte *pixels, uint size, int depth)
{
    VramUpload *upload;
    RectT *rect;
    int width;

    upload = DRAW_QueueUpload();
    upload->vu_src = pixels + part->cdp_offset;
    rect = &upload->vu_rect;
    rect->x = slot->dcs_x;
    rect->y = slot->dcs_y;
    /* Smaller than the slot: leave one free row, below also a free column */
    rect->height = part->cdp_height;
    if (part->cdp_height < TEXTURE_SLOT_HEIGHT) {
        rect->y++;
    }
    slot->dcs_v = (uchar)rect->y;
    /* The width in VRAM counts in 16 bit pixels */
    width = DRAW_StoredWidth(part);
    if (depth == TEX_8BIT) {
        rect->width = width / 2;
        if (width < TEXTURE_SLOT_WIDTH * 2) {
            rect->x++;
        }
    }
    else if (depth == TEX_16BIT) {
        rect->width = width;
        if (width < TEXTURE_SLOT_WIDTH - 2) {
            rect->x += 2;
        }
    }
    else {
        rect->width = width / 4;
        if (width < TEXTURE_SLOT_WIDTH * 4) {
            rect->x++;
        }
    }
    if (part->cdp_offset + rect->width * rect->height * sizeof(ushort) > size) {
        ERR_Fatal("Pixels of an image are missing");
    }
    slot->dcs_u = DRAW_TexelColumn(rect->x, depth);
    slot->dcs_tpage = TPAGE(slot->dcs_x, slot->dcs_y, depth);
}

/* 0x43E920
   DRAW_CacheImage for images of several parts: one slot per part, chained through dcs_prev; returns the first
   slot */
DrawCacheSlot *DRAW_CacheImageMulti(CD_UIMAGE *image)
{
    CD_IMAGEPART *part;
    DrawCacheSlot *firstSlot;
    DrawCacheSlot *slot;
    const byte *pixels;
    uint size;

    DRAW_CheckCacheSlot(image);
    if (image->cdu_image.cdi_cacheSlot < 0) {
        pixels = DRAW_GetPixels(image, &size);
        /* Take the least recently used slots from their old images, one for each part */
        firstSlot = lstDrawCacheSlots.dcs_prev;
        slot = &lstDrawCacheSlots;
        for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
            slot = slot->dcs_prev;
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = NOT_CACHED;
                slot->dcs_owner = NULL;
            }
            DRAW_QueueSlotUpload(slot, part, pixels, size, image->cdu_image.cdi_flags & IMG_DEPTH_MASK);
        }
        firstSlot->dcs_owner = &image->cdu_image.cdi_cacheSlot;
        image->cdu_image.cdi_cacheSlot = (short)(firstSlot - aImageCacheSlots);
    }
    else {
        firstSlot = &aImageCacheSlots[image->cdu_image.cdi_cacheSlot];
        slot = firstSlot->dcs_next;
        for (part = image->cdu_parts; part < image->cdu_parts + image->cdu_nParts; part++) {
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

    for (slot = lstDrawCacheSlots.dcs_next; slot != &lstDrawCacheSlots; slot = next) {
        next = slot->dcs_next;
        if (slot->dcs_y < rect->y + rect->height && rect->y < slot->dcs_y + TEXTURE_SLOT_HEIGHT &&
            slot->dcs_x < rect->x + rect->width && rect->x < slot->dcs_x + TEXTURE_SLOT_WIDTH) {
            /* Taken out of the list, so the cache does not use it again until it is cleared */
            DRAW_UnlinkSlot(slot);
            if (bForever != 0) {
                /* For ever: with dcs_prev = NULL, DRAW_CacheClear does not bring it back */
                slot->dcs_prev = NULL;
            }
            if (slot->dcs_owner != NULL) {
                *slot->dcs_owner = NOT_CACHED;
                slot->dcs_owner = NULL;
            }
            slot->dcs_next = NULL;
            DEBUG_Printf("Reserving slot %d,%d\n", next->dcs_x, next->dcs_y);
        }
    }
}

/* 0x43EC20
   Allocates a static VRAM rectangle for level textures, column by column, and reserves the cache slots it
   covers */
void DRAW_AllocStaticVram(RectT *rect)
{
    int alignedX;

    /* A texture must not cross the lower edge of a texture page */
    if (u16StaticVramY <= TPAGE_HEIGHT && u16StaticVramY + rect->height > TPAGE_HEIGHT) {
        u16StaticVramY = TPAGE_HEIGHT;
    }
    /* Column full: next column */
    if (u16StaticVramY + rect->height > CLUT_CACHE_Y) {
        u16StaticVramX += u16StaticVramColW;
        u16StaticVramY = 0;
        u16StaticVramColW = 0;
    }
    /* It must not cross the start of a texture page sideways either */
    alignedX = (u16StaticVramX + rect->width - 1) & ~(TPAGE_STEP - 1);
    if (u16StaticVramX < alignedX) {
        u16StaticVramX = alignedX;
        u16StaticVramY = 0;
        u16StaticVramColW = 0;
    }
    u16StaticVramColW = max(u16StaticVramColW, rect->width);
    rect->x = u16StaticVramX;
    rect->y = u16StaticVramY;
    u16StaticVramY += rect->height;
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
    short *pSlotNo;
    int nSlots;
    bool b16Colours;

    /* In front of the colours: number of colours, number of the slot */
    b16Colours = (byte)plut[-2] == PLUT_IS_16;
    pSlotNo = (short *)&plut[-1];
    if (b16Colours) {
        list = &lstClut16Slots;
        slots = aClut16Slots;
        nSlots = NUM_CLUT_16_SLOTS;
    }
    else {
        list = &lstClut256Slots;
        slots = aClut256Slots;
        nSlots = NUM_CLUT_256_SLOTS;
    }
    if (*pSlotNo < NOT_CACHED || *pSlotNo >= nSlots) {
        ERR_Fatal("Invalid palette cache slot number %d", *pSlotNo);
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
            *slot->dcs_owner = NOT_CACHED;
        }
        slot->dcs_owner = pSlotNo;
        *pSlotNo = (short)(slot - slots);
        upload = DRAW_QueueUpload();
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
    short *pSlotNo;

    pSlotNo = (short *)&plut[-1];
    if (*pSlotNo >= 0) {
        slots = (byte)plut[-2] == PLUT_IS_16 ? aClut16Slots : aClut256Slots;
        slots[*pSlotNo].dcs_owner = NULL;
        *pSlotNo = NOT_CACHED;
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
        image->cdu_image.cdi_cacheSlot = NOT_CACHED;
    }
}

static void DRAW_ForgetOwnersIn(DrawCacheSlot *slots, int nSlots, const void *mem, size_t size)
{
    int i;

    for (i = 0; i < nSlots; i++) {
        if ((uintptr_t)slots[i].dcs_owner - (uintptr_t)mem < size) {
            slots[i].dcs_owner = NULL;
        }
    }
}

/* Before memory with pictures or palettes is freed: the caches must not write into it any more */
void DRAW_ForgetOwners(const void *mem, size_t size)
{
    DRAW_ForgetOwnersIn(aImageCacheSlots, NUM_TEXTURE_SLOTS, mem, size);
    DRAW_ForgetOwnersIn(aClut16Slots, NUM_CLUT_16_SLOTS, mem, size);
    DRAW_ForgetOwnersIn(aClut256Slots, NUM_CLUT_256_SLOTS, mem, size);
}
