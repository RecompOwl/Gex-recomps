/* Music: files with 22050 samples per second, 8 bits, one channel. Two can wait: the first one plays once, the
   second one again and again. The original reads the files piece by piece in a thread of its own; here a file is
   loaded as a whole */
#include "gex.h"

#define MUSIC_RATE 22050
#define NUM_MUSIC_FILES 2

static byte *apMusicFiles[NUM_MUSIC_FILES];
static SoundData aMusicSounds[NUM_MUSIC_FILES];
static int nMusicFiles;

void SND_FreeMusic(void)
{
    int i;

    AUD_Stop(CHN_MUSIC);
    for (i = 0; i < NUM_MUSIC_FILES; i++) {
        RIMP_Free(apMusicFiles[i]);
        apMusicFiles[i] = NULL;
    }
    nMusicFiles = 0;
}

/* 0x676C4
   Puts a file behind the one that plays or waits */
void SND_SetMusicTrack(int track)
{
    SoundData *sound;
    uint size;

    if (bMusicEnabled == 0 || bTrace != 0 || bLookingAhead || nMusicFiles == NUM_MUSIC_FILES) {
        return;
    }
    apMusicFiles[nMusicFiles] = CDIO_LoadPart(pRootDirectory, track, &size);
    if (apMusicFiles[nMusicFiles] != NULL) {
        sound = &aMusicSounds[nMusicFiles];
        sound->snd_samples = (const signed char *)apMusicFiles[nMusicFiles];
        sound->snd_nSamples = size;
        sound->snd_rate = MUSIC_RATE;
        sound->snd_loopStart = -1;
        sound->snd_loopEnd = -1;
        nMusicFiles++;
    }
}

/* 0x66FC8
   1 when a file that plays once is over */
int SND_MusicFinished(void)
{
    return !AUD_IsPlaying(CHN_MUSIC);
}

/* 0x67700
   1 when the file of SND_SetMusicTrack is loaded: here always */
int SND_IsMusicQueued(void)
{
    return 1;
}

/* 0x67900
   volume: 0 to MUSIC_FULL_VOLUME */
void SND_SetMusicVolume(int volume)
{
    if (bLookingAhead) {
        return;
    }
    volume = volume * oSettings.set_nMusicVolume / 100 * (VOLUME_FULL / 2 / MUSIC_FULL_VOLUME);
    AUD_SetVolume(CHN_MUSIC, volume, volume);
}

static void SND_PlayMusic(bool bLoopLast)
{
    if (bMusicEnabled == 0 || nMusicFiles == 0 || bLookingAhead) {
        return;
    }
    if (bLoopLast) {
        aMusicSounds[nMusicFiles - 1].snd_loopStart = 0;
        aMusicSounds[nMusicFiles - 1].snd_loopEnd = (int)aMusicSounds[nMusicFiles - 1].snd_nSamples;
    }
    AUD_Play(CHN_MUSIC, &aMusicSounds[0], 0, 0);
    if (nMusicFiles == NUM_MUSIC_FILES) {
        AUD_SetNext(CHN_MUSIC, &aMusicSounds[1]);
    }
    SND_SetMusicVolume(iMusicVolume);
}

/* 0x67820
   Starts the first file, once. The second one follows without a gap and does not end */
void SND_ResumeMusic(void)
{
    SND_PlayMusic(nMusicFiles == NUM_MUSIC_FILES);
}

/* 0x67748
   Plays the waiting files once */
void SND_StartLevelMusic(void)
{
    SND_PlayMusic(false);
}

/* 0x6788C
   Stops the music, no file waits any more */
void SND_StopMusic(void)
{
    if (bMusicEnabled != 0 && !bLookingAhead) {
        SND_FreeMusic();
    }
}
