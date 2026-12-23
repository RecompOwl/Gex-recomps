#include "gex.h"

/* 0x43DAF0
   Empties both primitive lists and the VRAM upload queue, then DRAW_CacheInit */
void GFX_InitCelLists(void)
{
    pCelListTailA = aCelListA;
    bCelListBuffer = '\0';
    aCelListA[0] &= 0xffffff;
    pCelListTailB = aCelListB;
    aCelListB[0] &= 0xffffff;
    u16LastTPage = 0;
    pVramUploadQueue = NULL;
    pVramUploadTail = &pVramUploadQueue;
    DRAW_CacheInit();
}

/* 0x43DB50
   Ends both cel lists after the background, so that only the background gets drawn */
void GFX_CloseBackgroundCelList(void)
{
    *pBgCelTailA = *pBgCelTailA | 0xffffff;
    *pBgCelTailB = *pBgCelTailB | 0xffffff;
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
        GFX_CopyBlockToVram(&upload->vu_rect,upload->vu_src);
    }
    pVramUploadQueue = NULL;
    pVramUploadTail = &pVramUploadQueue;
    *pCelListTailA = *pCelListTailA | 0xffffff;
    *pCelListTailB = *pCelListTailB | 0xffffff;
    /* Only after GFX_PresentFrame: draw cel list B, swap buffers */
    if (bFramePresented != '\0') {
        pDrawnCelList = (P_TAG *)(aCelListB + (char)bCelListBuffer);
        if (bDraw != 0) {
            GFX_DrawCelList(pDrawnCelList);
        }
        bUnusedFrameBuilt = bFrameBuilt;
        pUnusedCelListA = aCelListA + (char)bCelListBuffer;
        bCelListBuffer ^= 1;
    }
    bFrameBuilt = '\x01';
    bFramePresented = '\0';
    pCelListTailA = aCelListA + (char)bCelListBuffer;
    *pCelListTailA = *pCelListTailA & 0xffffff;
    pCelListTailB = aCelListB + (char)bCelListBuffer;
    *pCelListTailB = *pCelListTailB & 0xffffff;
    u16LastTPage = 0;
}
