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
    desc.dwSize = 20;
    desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_CTRLFREQUENCY | DSBCAPS_LOCSOFTWARE;
    result = pDirectSound->lpVtbl->CreateSoundBuffer(pDirectSound, &desc, ppBuffer, NULL);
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
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;

    result = buffer->lpVtbl->Lock(buffer, offset, nBytes, &part1, &nPart1, &part2, &nPart2, 0);
    if (result == DSERR_BUFFERLOST) {
        buffer->lpVtbl->Restore(buffer);
        result = buffer->lpVtbl->Lock(buffer, offset, nBytes, &part1, &nPart1, &part2, &nPart2, 0);
    }
    if (result != DS_OK) {
        return 0;
    }
    memcpy(part1, data, nPart1);
    if (part2 != NULL) {
        memcpy(part2, data + nPart1, nPart2);
    }
    return buffer->lpVtbl->Unlock(buffer, part1, nPart1, part2, nPart2) == DS_OK;
}

/* 0x4018B0
   Reads a whole file into a sound buffer */
int SND_ReadFileToBuffer(IDirectSoundBuffer *buffer, void *hFile, uint nBytes)
{
    HRESULT result;
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;
    DWORD nRead;

    result = buffer->lpVtbl->Lock(buffer, 0, nBytes, &part1, &nPart1, &part2, &nPart2, 0);
    if (result == DSERR_BUFFERLOST) {
        buffer->lpVtbl->Restore(buffer);
        result = buffer->lpVtbl->Lock(buffer, 0, nBytes, &part1, &nPart1, &part2, &nPart2, 0);
    }
    if (result != DS_OK) {
        return 0;
    }
    if (ReadFile(hFile, part1, nPart1, &nRead, NULL) == 0) {
        return 0;
    }
    if (part2 != NULL && nPart2 != 0 && ReadFile(hFile, part2, nPart2, &nRead, NULL) == 0) {
        return 0;
    }
    return buffer->lpVtbl->Unlock(buffer, part1, nPart1, part2, nPart2) == DS_OK;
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
    char szPath[256];
    HANDLE hFile;
    DWORD nBytes;

    SND_ReleaseBuffer(&pVoiceBuffer);
    /* The whole file is read here, on the stream thread */
    wsprintfA(szPath, "VFX\\GEX%.3d.VFX", iStreamVoiceRequest);
    hFile = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return;
    }
    nBytes = GetFileSize(hFile, NULL);
    if (SND_CreateBuffer(pDirectSound, &pVoiceBuffer, nBytes, STREAM_RATE) == 0) {
        pVoiceBuffer = NULL;
        CloseHandle(hFile);
        return;
    }
    if (SND_ReadFileToBuffer(pVoiceBuffer, hFile, nBytes) == 0) {
        pVoiceBuffer->lpVtbl->Release(pVoiceBuffer);
        pVoiceBuffer = NULL;
        CloseHandle(hFile);
        return;
    }
    CloseHandle(hFile);
    pVoiceBuffer->lpVtbl->SetVolume(pVoiceBuffer, iVoiceVolume);
    pVoiceBuffer->lpVtbl->Play(pVoiceBuffer, 0, 0, 0);
}

/* 0x401AD0
   Asks the sound thread for the clip of this buffer; ignored while an earlier request waits, in demos and with
   speech off */
void SND_PlayVoiceBuffer(int buffer)
{
    if (bVoiceEnabled != 0 && bPlayingDemo == 0 && iStreamVoiceRequest == 0) {
        iStreamVoiceRequest = aiStreamVoiceFile[buffer];
    }
}

/* 0x401B00
   1 when no clip is playing or speech is off */
int SND_VoiceFinished(void)
{
    return bVoiceEnabled == 0 || bPlayingDemo != 0 || bStreamThreadQuit != 0 ||
           (pVoiceBuffer == NULL && iStreamVoiceRequest == 0);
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
    IDirectSoundBuffer *buffer;
    int dsVolume;
    uint sndNo;

    /* Sound 0xE7: only every 5th one plays */
    if (snd == 0xe7) {
        nSoundE7Skipped++;
        if (nSoundE7Skipped != 5) {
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
            nSound7ASkipped++;
            if (nSound7ASkipped != 3) {
                return;
            }
            nSound7ASkipped = 0;
        }
    }
    sndNo = snd - 0x40;
    DEBUG_PrintToDebugger("Snd %d\n", sndNo);
    if (bSfxEnabled == 0 || pDirectSound == NULL || sndNo >= 281) {
        return;
    }
    /* Volume 128 = as set in the options, 0 = 20 dB quieter; below -50 dB nothing plays */
    dsVolume = iSfxVolume + (((volume - 128) * 2000) >> 7);
    if (dsVolume <= -5000) {
        return;
    }
    /* 8 sounds at a time: a new one cuts off the oldest */
    SND_ReleaseBuffer(&apSfxBuffers[iNextSfxBuffer]);
    if (SND_CreateBuffer(pDirectSound, &buffer, anSfxSize[sndNo], SFX_RATE) != 0) {
        if (SND_WriteBuffer(buffer, 0, apSfxData[sndNo], anSfxSize[sndNo]) != 0) {
            /* Pan 128 = 20 dB, positive = right */
            buffer->lpVtbl->SetVolume(buffer, dsVolume);
            buffer->lpVtbl->SetPan(buffer, (pan * 2000) >> 7);
            buffer->lpVtbl->Play(buffer, 0, 0, 0);
        }
        apSfxBuffers[iNextSfxBuffer] = buffer;
        iNextSfxBuffer++;
        if (iNextSfxBuffer == 8) {
            iNextSfxBuffer = 0;
        }
    }
}

/* 0x401D00
   Sound settings dialog: plays a sample at the new volume */
void SND_PlayTestSound(int snd, int dsVolume)
{
    DWORD status;
    int sndNo;

    sndNo = snd - 0x40;
    if (pDirectSound == NULL) {
        return;
    }
    if (pTestSoundBuffer != NULL && sndNo == iTestSound) {
        /* Still playing: only change its volume */
        pTestSoundBuffer->lpVtbl->GetStatus(pTestSoundBuffer, &status);
        if ((status & DSBSTATUS_PLAYING) != 0) {
            pTestSoundBuffer->lpVtbl->SetVolume(pTestSoundBuffer, dsVolume);
            return;
        }
    }
    SND_ReleaseBuffer(&pTestSoundBuffer);
    iTestSound = sndNo;
    if (SND_CreateBuffer(pDirectSound, &pTestSoundBuffer, anSfxSize[sndNo], SFX_RATE) != 0 &&
        SND_WriteBuffer(pTestSoundBuffer, 0, apSfxData[sndNo], anSfxSize[sndNo]) != 0) {
        pTestSoundBuffer->lpVtbl->SetVolume(pTestSoundBuffer, dsVolume);
        pTestSoundBuffer->lpVtbl->Play(pTestSoundBuffer, 0, 0, 0);
    }
}

/* 0x401DF0
   Frees part 1 of the level file unused: PlayStation ADPCM sounds; the PC plays SFX\GEX.SFX */
void SND_FinishLoadSounds(void **blockList)
{
    BLOC_FreeBlocks(blockList);
    DEBUG_Printf("After SND_LoadSounds, freeblocks = %ld\n", nFreeBlocks);
}

/* 0x401E20
   Percent 100 = 0 dB, each percent less = 0.25 dB quieter, 0 = off */
void SND_SetSfxVolume(int percent, int bPlayTest)
{
    int dsVolume;

    if (percent == 0) {
        iSfxVolume = DSBVOLUME_MIN;
        return;
    }
    dsVolume = (percent - 100) * 25;
    if (dsVolume != iSfxVolume) {
        iSfxVolume = dsVolume;
        if (bPlayTest != 0) {
            SND_PlayTestSound(0xe3, dsVolume);
        }
    }
}

/* 0x401E70
   Like SND_SetSfxVolume */
void SND_SetVoiceVolume(int percent, int bPlayTest)
{
    int dsVolume;

    /* 0 also switches speech off */
    if (percent == 0) {
        iVoiceVolume = DSBVOLUME_MIN;
        bVoiceEnabled = 0;
        return;
    }
    bVoiceEnabled = 1;
    dsVolume = (percent - 100) * 25;
    if (dsVolume != iVoiceVolume) {
        iVoiceVolume = dsVolume;
        if (bPlayTest != 0) {
            SND_PlayTestSound(0x76, dsVolume);
        }
    }
}

/* 0x401ED0
   Like SND_SetSfxVolume; the stream thread applies it */
void SND_SetMusicVolume(int percent, int bPlayTest)
{
    int dsVolume;

    if (percent == 0) {
        iMusicVolume = DSBVOLUME_MIN;
        return;
    }
    dsVolume = (percent - 100) * 25;
    if (dsVolume != iMusicVolume) {
        iMusicVolume = dsVolume;
        if (bPlayTest != 0) {
            SND_PlayTestSound(0x158, dsVolume);
        }
    }
}

/* 0x401F20
   Loads all 281 sound effects (SFX\GEX.SFX, 8-bit mono, 11025 Hz) into memory; the sizes are in the program
   (anSfxSize) */
void SND_LoadSfxFile(void)
{
    HANDLE hFile;
    byte *data;
    uint size;
    int i;

    hFile = CDIO_Open("SFX\\GEX.SFX");
    size = CDIO_GetFileSize(hFile);
    pSfxFile = GlobalAlloc(GMEM_FIXED, size);
    CDIO_Read(hFile, pSfxFile, size);
    CDIO_FileClose(hFile);
    data = pSfxFile;
    for (i = 0; i < 281; i++) {
        apSfxData[i] = data;
        data += anSfxSize[i];
    }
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
    pDirectSound = NULL;
    iNextSfxBuffer = 0;
    memset(apSfxBuffers, 0, sizeof(apSfxBuffers));
    SND_SetSfxVolume(bOptionSfx != 0 ? nOptionSfxVolume : 0, 0);
    SND_SetVoiceVolume(bOptionVoice != 0 ? nOptionVoiceVolume : 0, 0);
    SND_SetMusicVolume(bOptionMusic != 0 ? nOptionMusicVolume : 0, 0);
    sndPlaySoundA(NULL, 0);
    Sleep(500);
    if (DirectSoundCreate(NULL, &pDirectSound, NULL) != DS_OK) {
        pDirectSound = NULL;
        OutputDebugStringA("Could not create Direct Sound Object\n");
        return;
    }
    pDirectSound->lpVtbl->SetCooperativeLevel(pDirectSound, hMainWindow, DSSCL_NORMAL);
}

/* 0x402080
   Frees all buffers and the sound device */
void SND_Shutdown(void)
{
    int i;

    if (pDirectSound == NULL) {
        return;
    }
    SND_PauseStreamThread();
    for (i = 0; i < 8; i++) {
        SND_ReleaseBuffer(&apSfxBuffers[i]);
    }
    SND_ReleaseBuffer(&pVoiceBuffer);
    SND_ReleaseBuffer(&pMusicBuffer);
    if (hMusicFile != NULL) {
        CloseHandle(hMusicFile);
        hMusicFile = NULL;
    }
    SND_ReleaseBuffer(&pTestSoundBuffer);
    pDirectSound->lpVtbl->Release(pDirectSound);
    pDirectSound = NULL;
    SND_ResumeStreamThread();
}

/* Another program is active now: give the sound device back */
static void SND_ReleaseDevice(void)
{
    DWORD writePos;
    int i;

    bSoundWasOn = 0;
    bMusicWasOn = 0;
    if (pDirectSound == NULL) {
        return;
    }
    bSoundWasOn = 1;
    if (pMusicBuffer != NULL) {
        bMusicWasOn = 1;
        pMusicBuffer->lpVtbl->GetCurrentPosition(pMusicBuffer, (DWORD *)&nMusicResumePos, &writePos);
    }
    for (i = 0; i < 8; i++) {
        SND_ReleaseBuffer(&apSfxBuffers[i]);
    }
    SND_ReleaseBuffer(&pVoiceBuffer);
    SND_ReleaseBuffer(&pMusicBuffer);
    SND_ReleaseBuffer(&pTestSoundBuffer);
    pDirectSound->lpVtbl->Release(pDirectSound);
    pDirectSound = NULL;
}

/* Opens the sound device again */
static void SND_ReopenDevice(void)
{
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;

    while (true) {
        sndPlaySoundA(NULL, 0);
        Sleep(500);
        if (DirectSoundCreate(NULL, &pDirectSound, NULL) == DS_OK) {
            break;
        }
        if (pDirectSound != NULL) {
            pDirectSound->lpVtbl->Release(pDirectSound);
            pDirectSound = NULL;
        }
        /* Retry or Cancel; after Cancel the game stays silent */
        if (MessageBoxA(NULL, szSoundDeviceInUse, szSoundErrorTitle,
                        MB_TASKMODAL | MB_ICONEXCLAMATION | MB_RETRYCANCEL) == IDCANCEL) {
            break;
        }
    }
    if (pDirectSound == NULL) {
        return;
    }
    pDirectSound->lpVtbl->SetCooperativeLevel(pDirectSound, hMainWindow, DSSCL_NORMAL);
    if (bMusicWasOn == 0) {
        return;
    }
    if (SND_CreateBuffer(pDirectSound, &pMusicBuffer, STREAM_RATE, STREAM_RATE) == 0) {
        return;
    }
    if (pMusicBuffer->lpVtbl->Lock(pMusicBuffer, 0, STREAM_RATE, &part1, &nPart1, &part2, &nPart2, 0) == DS_OK) {
        /* All zeros: nothing ever fills this copy */
        memcpy(part1, abMusicResumeData, STREAM_RATE);
        pMusicBuffer->lpVtbl->Unlock(pMusicBuffer, part1, nPart1, part2, nPart2);
        pMusicBuffer->lpVtbl->SetCurrentPosition(pMusicBuffer, nMusicResumePos);
        pMusicBuffer->lpVtbl->SetVolume(pMusicBuffer, iMusicVolumeSet);
    }
}

/* 0x402140
   WM_ACTIVATEAPP: frees the sound device when another program is active and opens it again afterwards */
void SND_SetAppActive(int bActive)
{
    if (bInSetAppActive != 0) {
        return;
    }
    bInSetAppActive = 1;
    if (bActive == 0) {
        SND_ReleaseDevice();
    }
    else if (bSoundWasOn != 0) {
        SND_ReopenDevice();
    }
    bInSetAppActive = 0;
}
