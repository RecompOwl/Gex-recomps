#include "gex.h"

/* 0x401720
   8-bit mono PCM buffer in software; 0 if it fails */
int SND_CreateBuffer(IDirectSound *ds, IDirectSoundBuffer **ppBuffer, uint nBytes, uint sampleRate)
{
    HRESULT result;
    PCMWAVEFORMAT format;
    DSBUFFERDESC desc;

    format.wf.nSamplesPerSec = sampleRate;
    format.wf.nAvgBytesPerSec = sampleRate;
    format.wf.wFormatTag = 1;
    format.wf.nChannels = 1;
    format.wf.nBlockAlign = 1;
    format.wBitsPerSample = 8;
    desc.lpwfxFormat = (LPWAVEFORMATEX)&format;
    desc.dwReserved = 0;
    desc.dwBufferBytes = nBytes;
    desc.dwSize = 0x14;
    desc.dwFlags = DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|DSBCAPS_CTRLFREQUENCY|DSBCAPS_LOCSOFTWARE;
    result = (*pDirectSound->lpVtbl->CreateSoundBuffer)(pDirectSound,&desc,ppBuffer,NULL);
    if (result == DS_OK) {
        return 1;
    }
    *ppBuffer = NULL;
    return 0;
}

/* 0x4017D0
   Copies data into a sound buffer, also after a lost buffer */
int SND_WriteBuffer(IDirectSoundBuffer *buffer, uint offset, byte *data, uint nBytes)
{
    HRESULT result;
    uint n;
    byte *src;
    byte *dst;
    byte *part2;
    uint nPart1;
    uint nPart2;
    byte *part1;

    result = (*buffer->lpVtbl->Lock)(buffer,offset,nBytes,&part1,&nPart1,&part2,&nPart2,0);
    if (result == DSERR_BUFFERLOST) {
        (*buffer->lpVtbl->Restore)(buffer);
        result = (*buffer->lpVtbl->Lock)(buffer,offset,nBytes,&part1,&nPart1,&part2,&nPart2,0);
    }
    if (result == DS_OK) {
        src = data;
        dst = part1;
        for (n = nPart1 >> 2; n != 0; n--) {
            *(uint *)dst = *(uint *)src;
            src += 4;
            dst += 4;
        }
        for (n = nPart1 & 3; n != 0; n--) {
            *dst = *src;
            src++;
            dst++;
        }
        if (part2 != NULL) {
            src = data + nPart1;
            dst = part2;
            for (n = nPart2 >> 2; n != 0; n--) {
                *(uint *)dst = *(uint *)src;
                src += 4;
                dst += 4;
            }
            for (n = nPart2 & 3; n != 0; n--) {
                *dst = *src;
                src++;
                dst++;
            }
        }
        result = (*buffer->lpVtbl->Unlock)(buffer,part1,nPart1,part2,nPart2);
        if (result == DS_OK) {
            return 1;
        }
    }
    return 0;
}

/* 0x4018B0
   Reads a whole file into a sound buffer */
int SND_ReadFileToBuffer(IDirectSoundBuffer *buffer, void *hFile, uint nBytes)
{
    HRESULT result;
    BOOL bRead;
    int bRead2;
    DWORD nPart2;
    LPVOID part2;
    DWORD nPart1;
    LPVOID part1;
    DWORD nRead;

    result = (*buffer->lpVtbl->Lock)(buffer,0,nBytes,&part1,&nPart1,&part2,&nPart2,0);
    if (result == DSERR_BUFFERLOST) {
        (*buffer->lpVtbl->Restore)(buffer);
        result = (*buffer->lpVtbl->Lock)(buffer,0,nBytes,&part1,&nPart1,&part2,&nPart2,0);
    }
    if (result == DS_OK) {
        bRead = ReadFile(hFile,part1,nPart1,&nRead,NULL);
        if (bRead != 0) {
            if ((part2 == NULL) || (nPart2 == 0)) {
                bRead2 = 1;
            }
            else {
                bRead2 = ReadFile(hFile,part2,nPart2,&nRead,NULL);
            }
            if (bRead2 != 0) {
                result = (*buffer->lpVtbl->Unlock)(buffer,part1,nPart1,part2,nPart2);
                if (result == DS_OK) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* 0x4019A0
   PC: only remembers the file number, SND_StartVoice reads the file later */
int SND_LoadVoice(CDIO_Directory *dir, int fileNo, int buffer)
{
    aiStreamVoiceFile[buffer] = fileNo;
    return 1;
}

/* 0x4019C0
   PC: always 1 */
int SND_VoiceLoaded(void)
{
    return 1;
}

/* 0x4019D0
   Stream thread: plays VFX\GEX%03d.VFX (8-bit mono, 22050 Hz), file iStreamVoiceRequest */
void SND_StartVoice(void)
{
    HANDLE hFile;
    DWORD nBytes;
    int bOk;
    CHAR szPath [256];

    if (pVoiceBuffer != NULL) {
        (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
        pVoiceBuffer = NULL;
    }
    /* The whole file is read here, on the stream thread */
    wsprintfA(szPath,"VFX\\GEX%.3d.VFX",iStreamVoiceRequest);
    hFile = CreateFileA(szPath,0x80000000,1,NULL,3,0x8000000,NULL);
    if (hFile != (HANDLE)0xffffffff) {
        nBytes = GetFileSize(hFile,NULL);
        bOk = SND_CreateBuffer(pDirectSound,&pVoiceBuffer,nBytes,STREAM_RATE);
        if (bOk != 0) {
            bOk = SND_ReadFileToBuffer(pVoiceBuffer,hFile,nBytes);
            if (bOk != 0) {
                CloseHandle(hFile);
                (*pVoiceBuffer->lpVtbl->SetVolume)(pVoiceBuffer,iVoiceVolume);
                (*pVoiceBuffer->lpVtbl->Play)(pVoiceBuffer,0,0,0);
                return;
            }
            (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
        }
        pVoiceBuffer = NULL;
        CloseHandle(hFile);
    }
}

/* 0x401AD0
   Asks the sound thread for the clip of this buffer; ignored while an earlier request waits, in demos and with
   speech off */
void SND_PlayVoiceBuffer(int buffer)
{
    if (((bVoiceEnabled != 0) && (bPlayingDemo == 0)) && (iStreamVoiceRequest == 0)) {
        iStreamVoiceRequest = aiStreamVoiceFile[buffer];
    }
}

/* 0x401B00
   1 when no clip is playing or speech is off */
int SND_VoiceFinished(void)
{
    if ((((bVoiceEnabled == 0) || (bPlayingDemo != 0)) || (bStreamThreadQuit != 0)) || ((pVoiceBuffer == NULL && (iStreamVoiceRequest == 0)))) {
        return 1;
    }
    return 0;
}

/* 0x401B40
   Empty function
   Empty on PC, called when a level ends; the name is a guess */
void SND_UnloadLevelSounds(void)
{
}

/* 0x401B50
   Plays sound effect snd (0x40..0x158). unused3, unused5 and unused6 are never read */
void SND_PlaySound(int snd, int pan, int unused3, int volume, int unused5, int unused6)
{
    int bOk;
    int dsVolume;
    uint sndNo;
    bool bWrap;
    IDirectSoundBuffer *buffer;
    IDirectSoundBuffer *oldBuffer;

    /* Sound 0xE7: only every 5th one plays */
    if (snd == 0xe7) {
        if (nSoundE7Skipped + 1 != 5) {
            nSoundE7Skipped++;
            return;
        }
        nSoundE7Skipped = 0;
    }
    /* Level 0x8A: no sound 0x46, only every 3rd 0x7A */
    if (iPlayingLevel == LV_SCIFI_SL69) {
        if (snd == 0x46) {
            return;
        }
        if (snd == 0x7a) {
            if (nSound7ASkipped + 1 != 3) {
                nSound7ASkipped++;
                return;
            }
            nSound7ASkipped = 0;
        }
    }
    sndNo = snd - 0x40;
    DEBUG_PrintToDebugger("Snd %d\n",sndNo);
    /* Volume 128 = as set in the options, 0 = 20 dB quieter; below -50 dB nothing plays */
    if ((((bSfxEnabled != 0) && (pDirectSound != NULL)) && (sndNo < 0x119)) && (dsVolume = iSfxVolume + ((volume * 5 + -0x280) * 400 >> 7), -5000 < dsVolume)) {
        /* 8 sounds at a time: a new one cuts off the oldest */
        oldBuffer = apSfxBuffers[iNextSfxBuffer];
        if (oldBuffer != NULL) {
            (*oldBuffer->lpVtbl->Release)(oldBuffer);
            apSfxBuffers[iNextSfxBuffer] = NULL;
        }
        bOk = SND_CreateBuffer(pDirectSound,&buffer,anSfxSize[sndNo],SFX_RATE);
        if (bOk != 0) {
            bOk = SND_WriteBuffer(buffer,0,apSfxData[sndNo],anSfxSize[sndNo]);
            if (bOk != 0) {
                /* Pan 128 = 20 dB, positive = right */
                (*buffer->lpVtbl->SetVolume)(buffer,dsVolume);
                (*buffer->lpVtbl->SetPan)(buffer,pan * 2000 >> 7);
                (*buffer->lpVtbl->Play)(buffer,0,0,0);
            }
            iNextSfxBuffer++;
            bWrap = iNextSfxBuffer == 8;
            apSfxBuffers[iNextSfxBuffer - 1] = buffer;
            if (bWrap) {
                iNextSfxBuffer = 0;
            }
        }
    }
}

/* 0x401D00
   Sound settings dialog: plays a sample at the new volume */
void SND_PlayTestSound(int snd, int dsVolume)
{
    int bOk;
    int sndNo;
    uint status;

    sndNo = snd + -0x40;
    if (pDirectSound != NULL) {
        if (pTestSoundBuffer != NULL) {
            if (sndNo == iTestSound) {
                /* Still playing: only change its volume */
                (*pTestSoundBuffer->lpVtbl->GetStatus)(pTestSoundBuffer,&status);
                if ((status & 1) != 0) {
                    (*pTestSoundBuffer->lpVtbl->SetVolume)(pTestSoundBuffer,dsVolume);
                    return;
                }
            }
            (*pTestSoundBuffer->lpVtbl->Release)(pTestSoundBuffer);
            pTestSoundBuffer = NULL;
        }
        iTestSound = sndNo;
        bOk = SND_CreateBuffer(pDirectSound,&pTestSoundBuffer,anSfxSize[sndNo],SFX_RATE);
        if (bOk != 0) {
            sndNo = SND_WriteBuffer(pTestSoundBuffer,0,apSfxData[sndNo],anSfxSize[sndNo]);
            if (sndNo != 0) {
                (*pTestSoundBuffer->lpVtbl->SetVolume)(pTestSoundBuffer,dsVolume);
                (*pTestSoundBuffer->lpVtbl->Play)(pTestSoundBuffer,0,0,0);
            }
        }
    }
}

/* 0x401DF0
   Frees part 1 of the level file unused: PlayStation ADPCM sounds; the PC plays SFX\GEX.SFX */
void SND_FinishLoadSounds(void **blockList)
{
    BLOC_FreeBlocks(blockList);
    DEBUG_Printf("After SND_LoadSounds, freeblocks = %ld\n",nFreeBlocks);
}

/* 0x401E20
   Percent 100 = 0 dB, each percent less = 0.25 dB quieter, 0 = off */
void SND_SetSfxVolume(int percent, int bPlayTest)
{
    int dsVolume;

    if (percent == 0) {
        iSfxVolume = -10000;
    }
    else {
        dsVolume = (percent * 5 + -500) * 5;
        if ((dsVolume != iSfxVolume) && (iSfxVolume = dsVolume, bPlayTest != 0)) {
            SND_PlayTestSound(0xe3,dsVolume);
            return;
        }
    }
}

/* 0x401E70
   Like SND_SetSfxVolume */
void SND_SetVoiceVolume(int percent, int bPlayTest)
{
    int dsVolume;

    if (percent == 0) {
        iVoiceVolume = -10000;
        bVoiceEnabled = 0;
    }
    else {
        /* 0 also switches speech off */
        bVoiceEnabled = 1;
        dsVolume = (percent * 5 + -500) * 5;
        if ((iVoiceVolume != dsVolume) && (iVoiceVolume = dsVolume, bPlayTest != 0)) {
            SND_PlayTestSound(0x76,dsVolume);
            return;
        }
    }
}

/* 0x401ED0
   Like SND_SetSfxVolume; the stream thread applies it */
void SND_SetMusicVolume(int percent, int bPlayTest)
{
    int dsVolume;

    if (percent == 0) {
        iMusicVolume = -10000;
    }
    else {
        dsVolume = (percent * 5 + -500) * 5;
        if ((dsVolume != iMusicVolume) && (iMusicVolume = dsVolume, bPlayTest != 0)) {
            SND_PlayTestSound(0x158,dsVolume);
            return;
        }
    }
}

/* 0x401F20
   Loads all 281 sound effects (SFX\GEX.SFX, 8-bit mono, 11025 Hz) into memory; the sizes are in the program
   (anSfxSize) */
void SND_LoadSfxFile(void)
{
    HANDLE hFile;
    uint nFileSize;
    byte **ppData;
    int *pSize;
    byte *data;
    int size;

    hFile = CDIO_Open("SFX\\GEX.SFX");
    nFileSize = CDIO_GetFileSize(hFile);
    pSfxFile = GlobalAlloc(0,nFileSize);
    CDIO_Read(hFile,pSfxFile,nFileSize);
    CDIO_FileClose(hFile);
    pSize = anSfxSize;
    ppData = apSfxData;
    data = pSfxFile;
    do {
        size = *pSize;
        *ppData = data;
        data += size;
        pSize++;
        ppData++;
    } while (ppData < apSfxData + 281);
}

/* 0x401F90
   Frees the sound effects */
void SND_FreeSfxFile(void)
{
    if (pSfxFile != NULL) {
        GlobalFree(pSfxFile);
        pSfxFile = NULL;
    }
}

/* 0x401FB0
   Applies the volume settings and opens the sound device */
void SND_Init(void)
{
    int n;
    IDirectSoundBuffer **ppBuffer;

    pDirectSound = NULL;
    iNextSfxBuffer = 0;
    ppBuffer = apSfxBuffers;
    for (n = 8; n != 0; n--) {
        *ppBuffer = NULL;
        ppBuffer++;
    }
    if (bOptionSfx == 0) {
        n = 0;
    }
    else {
        n = nOptionSfxVolume;
    }
    SND_SetSfxVolume(n,0);
    if (bOptionVoice == 0) {
        n = 0;
    }
    else {
        n = nOptionVoiceVolume;
    }
    SND_SetVoiceVolume(n,0);
    if (bOptionMusic == 0) {
        n = 0;
    }
    else {
        n = nOptionMusicVolume;
    }
    SND_SetMusicVolume(n,0);
    sndPlaySoundA(NULL,0);
    Sleep(500);
    n = DirectSoundCreate(NULL,&pDirectSound,NULL);
    if (n == 0) {
        (*pDirectSound->lpVtbl->SetCooperativeLevel)(pDirectSound,hMainWindow,DSSCL_NORMAL);
        return;
    }
    pDirectSound = NULL;
    OutputDebugStringA("Could not create Direct Sound Object\n");
}

/* 0x402080
   Frees all buffers and the sound device */
void SND_Shutdown(void)
{
    IDirectSoundBuffer **ppBuffer;
    IDirectSoundBuffer *buffer;

    if (pDirectSound != NULL) {
        ppBuffer = apSfxBuffers;
        SND_PauseStreamThread();
        do {
            buffer = *ppBuffer;
            if (buffer != NULL) {
                (*buffer->lpVtbl->Release)(buffer);
                *ppBuffer = NULL;
            }
            ppBuffer++;
        } while (ppBuffer < apSfxBuffers + 8);
        if (pVoiceBuffer != NULL) {
            (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
            pVoiceBuffer = NULL;
        }
        if (pMusicBuffer != NULL) {
            (*pMusicBuffer->lpVtbl->Release)(pMusicBuffer);
            pMusicBuffer = NULL;
        }
        if (hMusicFile != NULL) {
            CloseHandle(hMusicFile);
            hMusicFile = NULL;
        }
        if (pTestSoundBuffer != NULL) {
            (*pTestSoundBuffer->lpVtbl->Release)(pTestSoundBuffer);
            pTestSoundBuffer = NULL;
        }
        (*pDirectSound->lpVtbl->Release)(pDirectSound);
        pDirectSound = NULL;
        SND_ResumeStreamThread();
    }
}

/* 0x402140
   WM_ACTIVATEAPP: frees the sound device when another program is active and opens it again afterwards */
void SND_SetAppActive(int bActive)
{
    int n;
    HRESULT result;
    uint *src;
    uint *dst;
    uint i;
    uint *part1;
    PCMWAVEFORMAT format;
    uint nPart2;
    void *part2;
    DSBUFFERDESC desc;
    uint writePos;
    IDirectSoundBuffer *buffer;

    if (bInSetAppActive == 0) {
        bInSetAppActive = 1;
        if (bActive == 0) {
            /* Another program is active now: give the sound device back */
            bSoundWasOn = 0;
            bMusicWasOn = 0;
            if (pDirectSound != NULL) {
                bSoundWasOn = 1;
                if (pMusicBuffer != NULL) {
                    bMusicWasOn = 1;
                    (*pMusicBuffer->lpVtbl->GetCurrentPosition)(pMusicBuffer,&nMusicResumePos,&writePos);
                }
                i = 0;
                do {
                    buffer = apSfxBuffers[i];
                    if (buffer != NULL) {
                        (*buffer->lpVtbl->Release)(buffer);
                        apSfxBuffers[i] = NULL;
                    }
                    i++;
                } while (i < 8);
                if (pVoiceBuffer != NULL) {
                    (*pVoiceBuffer->lpVtbl->Release)(pVoiceBuffer);
                    pVoiceBuffer = NULL;
                }
                if (pMusicBuffer != NULL) {
                    (*pMusicBuffer->lpVtbl->Release)(pMusicBuffer);
                    pMusicBuffer = NULL;
                }
                if (pTestSoundBuffer != NULL) {
                    (*pTestSoundBuffer->lpVtbl->Release)(pTestSoundBuffer);
                    pTestSoundBuffer = NULL;
                }
                (*pDirectSound->lpVtbl->Release)(pDirectSound);
                pDirectSound = NULL;
            }
        }
        else if (bSoundWasOn != 0) {
            do {
                sndPlaySoundA(NULL,0);
                Sleep(500);
                n = DirectSoundCreate(NULL,&pDirectSound,NULL);
                if (n == 0) break;
                if (pDirectSound != NULL) {
                    (*pDirectSound->lpVtbl->Release)(pDirectSound);
                    pDirectSound = NULL;
                }
                /* Retry or Cancel; after Cancel the game stays silent */
                n = MessageBoxA(NULL,szSoundDeviceInUse,szSoundErrorTitle,0x2035);
            } while (n != 2);
            if ((pDirectSound != NULL) && ((*pDirectSound->lpVtbl->SetCooperativeLevel)(pDirectSound,hMainWindow,DSSCL_NORMAL), bMusicWasOn != 0)) {
                format.wf.nSamplesPerSec = STREAM_RATE;
                format.wf.wFormatTag = 1;
                format.wf.nChannels = 1;
                format.wf.nAvgBytesPerSec = STREAM_RATE;
                format.wf.nBlockAlign = 1;
                format.wBitsPerSample = 8;
                desc.lpwfxFormat = (LPWAVEFORMATEX)&format;
                desc.dwReserved = 0;
                desc.dwBufferBytes = STREAM_RATE;
                desc.dwSize = 0x14;
                desc.dwFlags = DSBCAPS_CTRLVOLUME|DSBCAPS_CTRLPAN|DSBCAPS_CTRLFREQUENCY|DSBCAPS_LOCSOFTWARE;
                result = (*pDirectSound->lpVtbl->CreateSoundBuffer) (pDirectSound,&desc,&pMusicBuffer,NULL);
                if ((result == DS_OK) && (result = (*pMusicBuffer->lpVtbl->Lock) (pMusicBuffer,0,STREAM_RATE,&part1,&i,&part2,&nPart2,0), result == DS_OK)) {
                    /* All zeros: nothing ever fills this copy */
                    src = (uint *)abMusicResumeData;
                    dst = part1;
                    for (n = 0x1588; n != 0; n--) {
                        *dst = *src;
                        src++;
                        dst++;
                    }
                    *(short *)dst = (short)*src;
                    (*pMusicBuffer->lpVtbl->Unlock)(pMusicBuffer,part1,i,part2,nPart2);
                    (*pMusicBuffer->lpVtbl->SetCurrentPosition)(pMusicBuffer,nMusicResumePos);
                    (*pMusicBuffer->lpVtbl->SetVolume)(pMusicBuffer,iMusicVolumeSet);
                }
            }
        }
        bInSetAppActive = 0;
    }
}
