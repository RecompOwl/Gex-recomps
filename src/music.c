#include "gex.h"

/* 0x4025B0
   Copies the next half second from abMusicRing into one half of the music buffer */
void SND_FillMusicHalf(int half)
{
    HRESULT result;
    uint n;
    uint nChunk;
    byte *dst;
    byte *p;
    byte *q;
    byte *part1;
    uint nPart2;
    void *part2;
    uint nPart1;
    uint nLeft;

    if (half == 0) {
        nLeft = 0;
    }
    else {
        nLeft = MUSIC_HALF;
    }
    result = (*pMusicBuffer->lpVtbl->Lock) (pMusicBuffer,nLeft,MUSIC_HALF,&part1,&nPart1,&part2,&nPart2,0);
    if (result != DS_OK) {
        OutputDebugStringA("DS lock failed\n");
        return;
    }
    nLeft = MUSIC_HALF;
    dst = part1;
    do {
        n = nMusicRingRead;
        /* Nothing left to play: silence */
        nChunk = nLeft;
        if (nMusicRingBytes == 0) {
            p = dst;
            for (n = nLeft >> 2; n != 0; n--) {
                p[0] = 0x80;
                p[1] = 0x80;
                p[2] = 0x80;
                p[3] = 0x80;
                p += 4;
            }
            for (n = nLeft & 3; n != 0; n--) {
                *p = 0x80;
                p++;
            }
        }
        else {
            p = abMusicRing + nMusicRingRead;
            if (nMusicRingBytes < nLeft) {
                nChunk = nMusicRingBytes;
            }
            nMusicRingRead += nChunk;
            if (MUSIC_RING_SIZE - 1 < nMusicRingRead) {
                nMusicRingRead = 0;
                nChunk = MUSIC_RING_SIZE - n;
            }
            nMusicRingBytes -= nChunk;
            q = dst;
            for (n = nChunk >> 2; n != 0; n--) {
                *(uint *)q = *(uint *)p;
                p += 4;
                q += 4;
            }
            for (n = nChunk & 3; n != 0; n--) {
                *q = *p;
                p++;
                q++;
            }
        }
        dst += nChunk;
        nLeft -= nChunk;
    } while (nLeft != 0);
    (*pMusicBuffer->lpVtbl->Unlock)(pMusicBuffer,part1,nPart1,part2,nPart2);
}

/* 0x4026D0
   Every 100 ms: refills the music buffer, frees it when the music is over */
void SND_UpdateMusicBuffer(void)
{
    HRESULT result;
    uint playPos;
    uint writePos;
    bool bRefill;

    if (pMusicBuffer == NULL) {
        return;
    }
    result = (*pMusicBuffer->lpVtbl->GetCurrentPosition)(pMusicBuffer,&playPos,&writePos);
    if (result != DS_OK) {
        OutputDebugStringA("DS GetCurrentPosition failed\n");
        return;
    }
    bRefill = false;
    /* Refill a half only while the other one plays */
    if (iMusicHalfToFill == 0) {
        if (playPos < MUSIC_HALF) goto LAB_00402723;
    }
    else if (MUSIC_HALF - 1 < playPos) goto LAB_00402723;
    bRefill = true;
LAB_00402723:
    if (!bRefill) {
        return;
    }
    /* File ended and everything played: the music is over */
    if ((nMusicRingBytes == 0) && (hMusicFile == NULL)) {
        (*pMusicBuffer->lpVtbl->Release)(pMusicBuffer);
        pMusicBuffer = NULL;
        return;
    }
    SND_FillMusicHalf(iMusicHalfToFill);
    iMusicHalfToFill ^= 1;
}

/* 0x402790
   Keeps about 56 KB of the music file in abMusicRing, 8 KB per call */
void SND_ReadMusicAhead(void)
{
    BOOL bRead;
    DWORD nChunk;
    DWORD nLeft;
    DWORD nRead;

    if ((hMusicFile != NULL) && (nMusicRingBytes < 0xe000)) {
        nLeft = 0x2000;
        while (true) {
            nChunk = nLeft;
            if (MUSIC_RING_SIZE - 1 < nLeft + nMusicRingWrite) {
                nChunk = MUSIC_RING_SIZE - nMusicRingWrite;
            }
            bRead = ReadFile(hMusicFile,abMusicRing + nMusicRingWrite,nChunk,&nRead,NULL);
            /* End of file: stop reading, or go on at the loop point */
            if (bRead == 0) break;
            if (nRead != nChunk) {
                if (iMusicLoopOffset == -1) {
                    CloseHandle(hMusicFile);
                    hMusicFile = NULL;
                    nLeft = nRead;
                }
                else {
                    SetFilePointer(hMusicFile,iMusicLoopOffset,(PLONG)0x0,0);
                }
            }
            nLeft -= nRead;
            nMusicRingWrite += nRead;
            nMusicRingBytes += nRead;
            if (nMusicRingWrite == MUSIC_RING_SIZE) {
                nMusicRingWrite = 0;
            }
            if (nLeft == 0) {
                return;
            }
        }
        OutputDebugStringA("DS ReadFile failed\n");
        CloseHandle(hMusicFile);
        hMusicFile = NULL;
    }
}

/* 0x4028B0
   Fills part of the music buffer with silence (0x80) */
void SND_SilenceMusicBuffer(uint offset, uint nBytes)
{
    HRESULT result;
    uint n;
    uint *dst;
    uint *part1;
    uint nPart2;
    void *part2;
    uint nPart1;

    result = (*pMusicBuffer->lpVtbl->Lock)(pMusicBuffer,offset,nBytes,&part1,&nPart1,&part2,&nPart2,0) ;
    if (result != DS_OK) {
        OutputDebugStringA("DS Lock 2 failed\n");
        return;
    }
    dst = part1;
    for (n = nBytes >> 2; n != 0; n--) {
        *dst = 0x80808080;
        dst++;
    }
    for (n = nBytes & 3; n != 0; n--) {
        *(byte *)dst = 0x80;
        dst = (uint *)((int)dst + 1);
    }
    (*pMusicBuffer->lpVtbl->Unlock)(pMusicBuffer,part1,nPart1,part2,nPart2);
}

/* 0x402940
   Music buffer of 1 second, refilled in two halves */
int SND_CreateMusicBuffer(void)
{
    HRESULT result;
    PCMWAVEFORMAT format;
    DSBUFFERDESC desc;

    desc.lpwfxFormat = (LPWAVEFORMATEX)&format;
    format.wf.nSamplesPerSec = STREAM_RATE;
    format.wf.nAvgBytesPerSec = STREAM_RATE;
    format.wf.wFormatTag = 1;
    format.wf.nChannels = 1;
    format.wf.nBlockAlign = 1;
    format.wBitsPerSample = 8;
    desc.dwReserved = 0;
    desc.dwSize = 0x14;
    desc.dwFlags = DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|DSBCAPS_CTRLFREQUENCY|DSBCAPS_LOCSOFTWARE;
    desc.dwBufferBytes = STREAM_RATE;
    result = (*pDirectSound->lpVtbl->CreateSoundBuffer)(pDirectSound,&desc,&pMusicBuffer,NULL);
    if (result == DS_OK) {
        SND_SilenceMusicBuffer(0,STREAM_RATE);
        return 1;
    }
    pMusicBuffer = NULL;
    return 0;
}

/* 0x402A00
   Opens MUS\GEX%03d.MUS (8-bit mono, 22050 Hz), track iStreamMusicRequest, and starts it */
void SND_StartMusicStream(void)
{
    int n;
    BOOL bRead;
    HRESULT result;
    byte *src;
    byte *dst;
    byte *part1;
    uint nPart2;
    void *part2;
    uint nPart1;
    DWORD nRead;
    CHAR szPath [256];

    if ((pMusicBuffer != NULL) || (n = SND_CreateMusicBuffer(), n != 0)) {
        if (hMusicFile != NULL) {
            CloseHandle(hMusicFile);
            hMusicFile = NULL;
        }
        (*pMusicBuffer->lpVtbl->Stop)(pMusicBuffer);
        (*pMusicBuffer->lpVtbl->SetCurrentPosition)(pMusicBuffer,0);
        /* Also gets here with -1 when music is stopped twice: no such file, no harm */
        wsprintfA(szPath,"MUS\\GEX%.3d.MUS",iStreamMusicRequest);
        hMusicFile = CreateFileA(szPath,0x80000000,1,NULL,3,0x8000000,NULL) ;
        if (hMusicFile == (HANDLE)0xffffffff) {
            wsprintfA(szPath,"DS FileOpen failed %d\n",iStreamMusicRequest);
            OutputDebugStringA(szPath);
            hMusicFile = NULL;
            return;
        }
        bRead = ReadFile(hMusicFile,abMusicRing,0xe000,&nRead,NULL);
        if (bRead == 0) {
            OutputDebugStringA("DS Read 2 failed\n");
            CloseHandle(hMusicFile);
            hMusicFile = NULL;
            return;
        }
        result = (*pMusicBuffer->lpVtbl->Lock) (pMusicBuffer,0,MUSIC_HALF,&part1,&nPart1,&part2,&nPart2,0);
        if (result != DS_OK) {
            OutputDebugStringA("DS Lock 3 failed\n");
            CloseHandle(hMusicFile);
            hMusicFile = NULL;
            return;
        }
        src = abMusicRing;
        dst = part1;
        for (n = 0xac4; n != 0; n--) {
            *(uint *)dst = *(uint *)src;
            src += 4;
            dst += 4;
        }
        *dst = *src;
        (*pMusicBuffer->lpVtbl->Unlock)(pMusicBuffer,part1,nPart1,part2,nPart2);
        /* 56 KB are read, the first half second is in the buffer */
        nMusicRingWrite = 0xe000;
        nMusicRingRead = MUSIC_HALF;
        iMusicHalfToFill = 1;
        nMusicRingBytes = 0xb4ef;
        (*pMusicBuffer->lpVtbl->SetVolume)(pMusicBuffer,iMusicVolumeSet);
        (*pMusicBuffer->lpVtbl->Play)(pMusicBuffer,0,0,DSBPLAY_LOOPING);
    }
}

/* 0x402C00
   Sound thread: music and voice. Other threads only set iStreamMusicRequest, iStreamVoiceRequest and
   iMusicVolume */
uint __stdcall SND_StreamThreadProc(LPVOID lpThreadParameter)
{
    DWORD tStart;
    HRESULT result;
    DWORD tNow;
    uint status;

    /* Wait until the game runs */
    bStreamThreadActive = 1;
    while (bGameActive == 0) {
        if (bStreamThreadQuit != 0) goto LAB_00402ddf;
        Sleep(0);
    }
    while (bStreamThreadQuit == 0) {
        tStart = GetTickCount();
        if (pDirectSound == NULL) {
            iStreamMusicRequest = 0;
            iStreamVoiceRequest = 0;
        }
        else {
            if (iStreamMusicRequest == 0) {
                if (iStreamVoiceRequest == 0) {
                    /* Free the voice buffer once the clip is over */
                    if ((pVoiceBuffer != NULL) && ((result = (*pVoiceBuffer->lpVtbl->GetStatus)(pVoiceBuffer,&status), result != DS_OK || ((status & 1) == 0)))) {
                        (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
                        pVoiceBuffer = NULL;
                    }
                    SND_UpdateMusicBuffer();
                    SND_ReadMusicAhead();
                }
                else {
                    SND_UpdateMusicBuffer();
                    /* New voice clip */
                    SND_StartVoice();
                    iStreamVoiceRequest = 0;
                }
            }
            else if ((iStreamMusicRequest == -1) && (pMusicBuffer != NULL)) {
                (*pMusicBuffer->lpVtbl->Release)(pMusicBuffer);
                pMusicBuffer = NULL;
                iStreamMusicRequest = 0;
            }
            else {
                /* New track */
                SND_StartMusicStream();
                iStreamMusicRequest = 0;
            }
            if ((iMusicVolumeSet != iMusicVolume) && (iMusicVolumeSet = iMusicVolume, pMusicBuffer != NULL)) {
                (*pMusicBuffer->lpVtbl->SetVolume)(pMusicBuffer,iMusicVolume);
            }
        }
        /* One round every 100 ms */
        if (bStreamPauseRequest == 0) {
            tNow = GetTickCount();
            tStart = (tStart - tNow) + 100;
            if (0 < (int)tStart) {
                Sleep(tStart);
            }
        }
        else {
            if (pMusicBuffer != NULL) {
                /* Pause: stop both, wait, then play on */
                (*pMusicBuffer->lpVtbl->Stop)(pMusicBuffer);
            }
            if (pVoiceBuffer != NULL) {
                (*pVoiceBuffer->lpVtbl->Stop)(pVoiceBuffer);
            }
            bStreamThreadActive = 0;
            while ((bStreamPauseRequest != 0 && (bStreamThreadQuit == 0))) {
                Sleep(0);
            }
            bStreamThreadActive = 1;
            if (bStreamThreadQuit != 0) break;
            if ((pMusicBuffer != NULL) && (iStreamMusicRequest == 0)) {
                (*pMusicBuffer->lpVtbl->Play)(pMusicBuffer,0,0,DSBPLAY_LOOPING);
            }
            if (pVoiceBuffer != NULL) {
                (*pVoiceBuffer->lpVtbl->Play)(pVoiceBuffer,0,0,0);
            }
        }
    }
LAB_00402ddf:
    if (pMusicBuffer != NULL) {
        (*pMusicBuffer->lpVtbl->Release)(pMusicBuffer);
        pMusicBuffer = NULL;
    }
    if (pVoiceBuffer != NULL) {
        (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
        pVoiceBuffer = NULL;
    }
    iStreamMusicRequest = 0;
    iStreamVoiceRequest = 0;
    bStreamThreadActive = 0;
    return 0;
}

/* 0x402E30
   Stops music and voice, returns when the thread has stopped */
void SND_PauseStreamThread(void)
{
    bStreamPauseRequest = 1;
    while (bStreamThreadActive != 0) {
        Sleep(0);
    }
}

/* 0x402E60
   Lets music and voice play on */
void SND_ResumeStreamThread(void)
{
    bStreamPauseRequest = 0;
}

/* 0x402E70
   Chooses the track for SND_PlayMusicTrack; does nothing with music off */
int SND_SetMusicTrack(int track)
{
    if (bMusicEnabled != 0) {
        iMusicTrack = track;
    }
    return 1;
}

/* 0x402E90
   1 when a track that plays once is over or music is off */
int SND_MusicFinished(void)
{
    if ((bMusicEnabled == 0) || (pMusicBuffer == NULL)) {
        return 1;
    }
    return 0;
}

/* 0x402EB0
   PC: always 1 */
int SND_MusicReady(void)
{
    return 1;
}

/* 0x402EC0
   Starts track iMusicTrack from the beginning; bLoop: go on at its loop point */
void SND_PlayMusicTrack(int bLoop)
{
    MusicTrack *entry;
    int i;

    entry = aMusicTracks;
    /* A track that is not in aMusicTracks ends the program */
    i = 0;
    while (true) {
        if (iMusicTrack == entry->track) {
            iMusicLoopOffset = aMusicTracks[i].loopOffset;
            if (bLoop == 0) {
                /* Play once */
                iMusicLoopOffset = -1;
            }
            iStreamMusicRequest = iMusicTrack;
            return;
        }
        if (entry->track == 0) break;
        entry++;
        i++;
    }
    OutputDebugStringA("Unknown Sound Num Used %d");
    /* WARNING: Subroutine does not return */
    exit(0);
}

/* 0x402F30
   After the pause screen: starts the track again from the beginning, looped */
void SND_ResumeMusic(void)
{
    if (bMusicEnabled != 0) {
        SND_PlayMusicTrack(1);
    }
}

/* 0x402F50
   Starts the current level track if music is on */
void SND_StartLevelMusic(void)
{
    if (bMusicEnabled != 0) {
        SND_PlayMusicTrack(0);
    }
}

/* 0x402F70
   Asks the sound thread to stop the music */
void SND_StopMusic(void)
{
    if (bMusicEnabled != 0) {
        iStreamMusicRequest = -1;
    }
}

/* 0x402F90
   Empty function
   Empty on PC, called after the level music starts; the name is a guess */
void SND_MusicStarted(void)
{
}
