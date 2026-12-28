/* Music: MUS\GEX%03d.MUS, 8-bit mono, 22050 Hz. The original reads the files piece by piece in a thread of its own; here a
   track is loaded as a whole */
#include "gex.h"

/* The track that plays or was played last */
static byte *pMusicData;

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
    return bMusicEnabled == 0 || !AUD_IsPlaying(CHN_MUSIC);
}

/* 0x402EB0
   Always 1 */
int SND_MusicReady(void)
{
    return 1;
}

void SND_FreeMusic(void)
{
    AUD_Stop(CHN_MUSIC);
    free(pMusicData);
    pMusicData = NULL;
}

/* 0x402EC0
   Starts track iMusicTrack from the beginning; bLoop: go on at its loop point */
void SND_PlayMusicTrack(int bLoop)
{
    char szPath[32];
    uint size;
    size_t i;

    if (bTrace != 0 || bLookingAhead) {
        return;
    }
    for (i = 0; i < COUNT_OF(aMusicTracks); i++) {
        if (aMusicTracks[i].track == iMusicTrack) {
            break;
        }
    }
    SND_FreeMusic();
    if (i == COUNT_OF(aMusicTracks)) {
        /* The original ends the program here */
        DEBUG_Printf("Unknown Sound Num Used %d\n", iMusicTrack);
        return;
    }
    snprintf(szPath, sizeof(szPath), "MUS/GEX%.3d.MUS", iMusicTrack);
    pMusicData = SYS_LoadFile(szPath, &size);
    if (pMusicData != NULL) {
        AUD_Play(CHN_MUSIC, pMusicData, size, STREAM_RATE, bLoop != 0 ? aMusicTracks[i].loopOffset : MUSIC_NO_LOOP,
                 iMusicVolume, 0);
    }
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
   Stops the music */
void SND_StopMusic(void)
{
    if (bMusicEnabled != 0 && !bLookingAhead) {
        AUD_Stop(CHN_MUSIC);
    }
}
