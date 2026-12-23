#include "gex.h"

/* 0x4025B0
   Copies the next half second from abMusicRing into one half of the music buffer */
void SND_FillMusicHalf(int half)
{
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;
    byte *dst;
    uint nLeft;
    uint nChunk;

    if (pMusicBuffer->lpVtbl->Lock(pMusicBuffer, half == 0 ? 0 : MUSIC_HALF, MUSIC_HALF, &part1, &nPart1, &part2,
                                   &nPart2, 0) != DS_OK) {
        OutputDebugStringA("DS lock failed\n");
        return;
    }
    dst = part1;
    nLeft = MUSIC_HALF;
    while (nLeft != 0) {
        if (nMusicRingBytes == 0) {
            /* Nothing left to play: silence */
            memset(dst, 0x80, nLeft);
            break;
        }
        /* At the end of the ring go on at its start */
        nChunk = min(min(nLeft, nMusicRingBytes), MUSIC_RING_SIZE - nMusicRingRead);
        memcpy(dst, abMusicRing + nMusicRingRead, nChunk);
        nMusicRingRead += nChunk;
        if (nMusicRingRead == MUSIC_RING_SIZE) {
            nMusicRingRead = 0;
        }
        nMusicRingBytes -= nChunk;
        dst += nChunk;
        nLeft -= nChunk;
    }
    pMusicBuffer->lpVtbl->Unlock(pMusicBuffer, part1, nPart1, part2, nPart2);
}

/* 0x4026D0
   Every 100 ms: refills the music buffer, frees it when the music is over */
void SND_UpdateMusicBuffer(void)
{
    DWORD playPos;
    DWORD writePos;

    if (pMusicBuffer == NULL) {
        return;
    }
    if (pMusicBuffer->lpVtbl->GetCurrentPosition(pMusicBuffer, &playPos, &writePos) != DS_OK) {
        OutputDebugStringA("DS GetCurrentPosition failed\n");
        return;
    }
    /* Refill a half only while the other one plays */
    if (iMusicHalfToFill == 0 ? playPos < MUSIC_HALF : playPos >= MUSIC_HALF) {
        return;
    }
    if (nMusicRingBytes == 0 && hMusicFile == NULL) {
        /* File ended and everything played: the music is over */
        SND_ReleaseBuffer(&pMusicBuffer);
        return;
    }
    SND_FillMusicHalf(iMusicHalfToFill);
    iMusicHalfToFill ^= 1;
}

/* 0x402790
   Keeps about 56 KB of the music file in abMusicRing, 8 KB per call */
void SND_ReadMusicAhead(void)
{
    DWORD nChunk;
    DWORD nLeft;
    DWORD nRead;

    if (hMusicFile == NULL || nMusicRingBytes >= 0xe000) {
        return;
    }
    nLeft = 0x2000;
    while (nLeft != 0) {
        nChunk = min(nLeft, MUSIC_RING_SIZE - nMusicRingWrite);
        if (ReadFile(hMusicFile, abMusicRing + nMusicRingWrite, nChunk, &nRead, NULL) == 0) {
            OutputDebugStringA("DS ReadFile failed\n");
            CloseHandle(hMusicFile);
            hMusicFile = NULL;
            return;
        }
        if (nRead != nChunk) {
            /* End of file: stop reading, or go on at the loop point */
            if (iMusicLoopOffset == -1) {
                CloseHandle(hMusicFile);
                hMusicFile = NULL;
                nLeft = nRead;
            }
            else {
                SetFilePointer(hMusicFile, iMusicLoopOffset, NULL, FILE_BEGIN);
            }
        }
        nLeft -= nRead;
        nMusicRingWrite += nRead;
        nMusicRingBytes += nRead;
        if (nMusicRingWrite == MUSIC_RING_SIZE) {
            nMusicRingWrite = 0;
        }
    }
}

/* 0x4028B0
   Fills part of the music buffer with silence (0x80) */
void SND_SilenceMusicBuffer(uint offset, uint nBytes)
{
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;

    if (pMusicBuffer->lpVtbl->Lock(pMusicBuffer, offset, nBytes, &part1, &nPart1, &part2, &nPart2, 0) != DS_OK) {
        OutputDebugStringA("DS Lock 2 failed\n");
        return;
    }
    memset(part1, 0x80, nBytes);
    pMusicBuffer->lpVtbl->Unlock(pMusicBuffer, part1, nPart1, part2, nPart2);
}

/* 0x402940
   Music buffer of 1 second, refilled in two halves */
int SND_CreateMusicBuffer(void)
{
    if (SND_CreateBuffer(pDirectSound, &pMusicBuffer, STREAM_RATE, STREAM_RATE) == 0) {
        return 0;
    }
    SND_SilenceMusicBuffer(0, STREAM_RATE);
    return 1;
}

/* 0x402A00
   Opens MUS\GEX%03d.MUS (8-bit mono, 22050 Hz), track iStreamMusicRequest, and starts it */
void SND_StartMusicStream(void)
{
    char szPath[256];
    void *part1;
    void *part2;
    DWORD nPart1;
    DWORD nPart2;
    DWORD nRead;

    if (pMusicBuffer == NULL && SND_CreateMusicBuffer() == 0) {
        return;
    }
    if (hMusicFile != NULL) {
        CloseHandle(hMusicFile);
        hMusicFile = NULL;
    }
    pMusicBuffer->lpVtbl->Stop(pMusicBuffer);
    pMusicBuffer->lpVtbl->SetCurrentPosition(pMusicBuffer, 0);
    /* Also gets here with -1 when music is stopped twice: no such file, no harm */
    wsprintfA(szPath, "MUS\\GEX%.3d.MUS", iStreamMusicRequest);
    hMusicFile =
        CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (hMusicFile == INVALID_HANDLE_VALUE) {
        wsprintfA(szPath, "DS FileOpen failed %d\n", iStreamMusicRequest);
        OutputDebugStringA(szPath);
        hMusicFile = NULL;
        return;
    }
    if (ReadFile(hMusicFile, abMusicRing, 0xe000, &nRead, NULL) == 0) {
        OutputDebugStringA("DS Read 2 failed\n");
        CloseHandle(hMusicFile);
        hMusicFile = NULL;
        return;
    }
    if (pMusicBuffer->lpVtbl->Lock(pMusicBuffer, 0, MUSIC_HALF, &part1, &nPart1, &part2, &nPart2, 0) != DS_OK) {
        OutputDebugStringA("DS Lock 3 failed\n");
        CloseHandle(hMusicFile);
        hMusicFile = NULL;
        return;
    }
    memcpy(part1, abMusicRing, MUSIC_HALF);
    pMusicBuffer->lpVtbl->Unlock(pMusicBuffer, part1, nPart1, part2, nPart2);
    /* 56 KB are read, the first half second is in the buffer */
    nMusicRingWrite = 0xe000;
    nMusicRingRead = MUSIC_HALF;
    iMusicHalfToFill = 1;
    nMusicRingBytes = 0xe000 - MUSIC_HALF;
    pMusicBuffer->lpVtbl->SetVolume(pMusicBuffer, iMusicVolumeSet);
    pMusicBuffer->lpVtbl->Play(pMusicBuffer, 0, 0, DSBPLAY_LOOPING);
}

/* 0x402C00
   Sound thread: music and voice. Other threads only set iStreamMusicRequest, iStreamVoiceRequest and
   iMusicVolume */
uint __stdcall SND_StreamThreadProc(LPVOID lpThreadParameter)
{
    uint status;
    int tStart;
    int tWait;

    /* Wait until the game runs */
    bStreamThreadActive = 1;
    while (bGameActive == 0 && bStreamThreadQuit == 0) {
        Sleep(0);
    }
    while (bStreamThreadQuit == 0) {
        tStart = GetTickCount();
        if (pDirectSound == NULL) {
            iStreamMusicRequest = 0;
            iStreamVoiceRequest = 0;
        }
        else {
            if (iStreamMusicRequest == -1 && pMusicBuffer != NULL) {
                /* Stop the music */
                pMusicBuffer->lpVtbl->Release(pMusicBuffer);
                pMusicBuffer = NULL;
                iStreamMusicRequest = 0;
            }
            else if (iStreamMusicRequest != 0) {
                /* New track */
                SND_StartMusicStream();
                iStreamMusicRequest = 0;
            }
            else if (iStreamVoiceRequest != 0) {
                /* New voice clip */
                SND_UpdateMusicBuffer();
                SND_StartVoice();
                iStreamVoiceRequest = 0;
            }
            else {
                /* Free the voice buffer once the clip is over */
                if (pVoiceBuffer != NULL && (pVoiceBuffer->lpVtbl->GetStatus(pVoiceBuffer, &status) != DS_OK ||
                                             (status & DSBSTATUS_PLAYING) == 0)) {
                    pVoiceBuffer->lpVtbl->Release(pVoiceBuffer);
                    pVoiceBuffer = NULL;
                }
                SND_UpdateMusicBuffer();
                SND_ReadMusicAhead();
            }
            if (iMusicVolumeSet != iMusicVolume) {
                iMusicVolumeSet = iMusicVolume;
                if (pMusicBuffer != NULL) {
                    pMusicBuffer->lpVtbl->SetVolume(pMusicBuffer, iMusicVolume);
                }
            }
        }
        if (bStreamPauseRequest == 0) {
            /* One round every 100 ms */
            tWait = tStart + 100 - GetTickCount();
            if (tWait > 0) {
                Sleep(tWait);
            }
        }
        else {
            /* Pause: stop both, wait, then play on */
            if (pMusicBuffer != NULL) {
                pMusicBuffer->lpVtbl->Stop(pMusicBuffer);
            }
            if (pVoiceBuffer != NULL) {
                pVoiceBuffer->lpVtbl->Stop(pVoiceBuffer);
            }
            bStreamThreadActive = 0;
            while (bStreamPauseRequest != 0 && bStreamThreadQuit == 0) {
                Sleep(0);
            }
            bStreamThreadActive = 1;
            if (bStreamThreadQuit != 0) {
                break;
            }
            if (pMusicBuffer != NULL && iStreamMusicRequest == 0) {
                pMusicBuffer->lpVtbl->Play(pMusicBuffer, 0, 0, DSBPLAY_LOOPING);
            }
            if (pVoiceBuffer != NULL) {
                pVoiceBuffer->lpVtbl->Play(pVoiceBuffer, 0, 0, 0);
            }
        }
    }
    if (pMusicBuffer != NULL) {
        pMusicBuffer->lpVtbl->Release(pMusicBuffer);
        pMusicBuffer = NULL;
    }
    if (pVoiceBuffer != NULL) {
        pVoiceBuffer->lpVtbl->Release(pVoiceBuffer);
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
    if (bMusicEnabled == 0 || pMusicBuffer == NULL) {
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
        if (entry->track == 0) {
            break;
        }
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
