#include "gex.h"

/* 0x43DAF0
   Empties both primitive lists and the VRAM upload queue, then DRAW_CacheInit */
void GFX_InitCelLists(void)
{
    pCelListTailA = aCelListA;
    bCelListBuffer = 0;
    aCelListA[0] &= PRIM_ADDRESS_MASK;
    pCelListTailB = aCelListB;
    aCelListB[0] &= PRIM_ADDRESS_MASK;
    u16LastTPage = 0;
    pVramUploadQueue = NULL;
    pVramUploadTail = &pVramUploadQueue;
    DRAW_CacheInit();
}

/* 0x43DB50
   Ends both cel lists after the background, so that only the background gets drawn */
void GFX_CloseBackgroundCelList(void)
{
    *pBgCelTailA |= PRIM_LIST_END;
    *pBgCelTailB |= PRIM_LIST_END;
}

/* 0x43DB70
   Uploads the waiting textures, closes the cel lists of this frame, draws cel list B of it (moved half a step;
   list A is built but never drawn) and starts the next frame */
void GFX_RenderFrame(int bDraw)
{
    VramUpload *upload;

    /* Upload queued textures before drawing */
    *pVramUploadTail = NULL;
    for (upload = pVramUploadQueue; upload != NULL; upload = upload->vu_next) {
        GFX_CopyBlockToVram(&upload->vu_rect, upload->vu_src);
    }
    pVramUploadQueue = NULL;
    pVramUploadTail = &pVramUploadQueue;
    *pCelListTailA |= PRIM_LIST_END;
    *pCelListTailB |= PRIM_LIST_END;
    /* Only after GFX_PresentFrame: draw cel list B, swap buffers */
    if (bFramePresented != 0) {
        pDrawnCelList = (P_TAG *)(aCelListB + (char)bCelListBuffer);
        if (bDraw != 0) {
            GFX_DrawCelList(pDrawnCelList);
        }
        bUnusedFrameBuilt = bFrameBuilt;
        pUnusedCelListA = aCelListA + (char)bCelListBuffer;
        bCelListBuffer ^= 1;
    }
    bFrameBuilt = 1;
    bFramePresented = 0;
    pCelListTailA = aCelListA + (char)bCelListBuffer;
    *pCelListTailA &= PRIM_ADDRESS_MASK;
    pCelListTailB = aCelListB + (char)bCelListBuffer;
    *pCelListTailB &= PRIM_ADDRESS_MASK;
    u16LastTPage = 0;
}
