#include "gex.h"

/* Two empty lists: only their heads */
void GFX_StartCelLists(void)
{
    pCelListTailA = &aCelListA[bCelListBuffer];
    pCelListTailA->next = NULL;
    pCelListTailB = &aCelListB[bCelListBuffer];
    pCelListTailB->next = NULL;
}

/* 0x43DAF0
   Empties both primitive lists and the VRAM upload queue, then DRAW_CacheInit */
void GFX_InitCelLists(void)
{
    bCelListBuffer = 0;
    GFX_StartCelLists();
    u16LastTPage = 0;
    pVramUploadQueue = NULL;
    pVramUploadTail = &pVramUploadQueue;
    DRAW_CacheInit();
}

/* 0x43DB50
   Ends both cel lists after the background, so that only the background gets drawn */
void GFX_CloseBackgroundCelList(void)
{
    pBgCelTailA->next = NULL;
    pBgCelTailB->next = NULL;
}

/* 0x43DB70
   Uploads the waiting textures, closes the cel lists of this frame, draws cel list A of it and starts the next frame.
   The original draws list B and never list A: there everything is half a step behind its real place, so Gex seems to
   react later */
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
    pCelListTailA->next = NULL;
    pCelListTailB->next = NULL;
    /* Only after GFX_PresentFrame: draw cel list A, swap buffers */
    if (bFramePresented != 0) {
        pDrawnCelList = &aCelListA[bCelListBuffer];
        if (bDraw != 0) {
            GFX_DrawCelList(pDrawnCelList);
        }
        bCelListBuffer ^= 1;
    }
    bFramePresented = 0;
    GFX_StartCelLists();
    u16LastTPage = 0;
}
