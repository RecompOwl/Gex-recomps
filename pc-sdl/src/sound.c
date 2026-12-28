/* Sound effects and voice. The files have samples with 8 bits; src/platform/audio.c mixes them */
#include "gex.h"

/* The voice clip that plays or was played last */
static byte *pVoiceData;

/* 0x4019A0
   Only remembers the file number, SND_PlayVoiceBuffer reads the file later */
int SND_LoadVoice(CDIO_Directory *dir, int fileNo, int buffer)
{
    aiStreamVoiceFile[buffer] = fileNo;
    return 1;
}

/* 0x4019C0
   Always 1 */
int SND_VoiceLoaded(void)
{
    return 1;
}

/* 0x4019D0
   Plays VFX\GEX%03d.VFX (8-bit mono, 22050 Hz) */
static void SND_StartVoice(int fileNo)
{
    char szPath[32];
    uint size;

    AUD_Stop(CHN_VOICE);
    free(pVoiceData);
    snprintf(szPath, sizeof(szPath), "VFX/GEX%.3d.VFX", fileNo);
    pVoiceData = SYS_LoadFile(szPath, &size);
    if (pVoiceData != NULL) {
        AUD_Play(CHN_VOICE, pVoiceData, size, STREAM_RATE, MUSIC_NO_LOOP, iVoiceVolume, 0);
    }
}

/* 0x401AD0
   Plays the clip of this buffer. Not in demos and with speech off */
void SND_PlayVoiceBuffer(int buffer)
{
    if (bVoiceEnabled != 0 && bPlayingDemo == 0 && bTrace == 0 && !bLookingAhead && aiStreamVoiceFile[buffer] != 0) {
        SND_StartVoice(aiStreamVoiceFile[buffer]);
    }
}

/* 0x401B00
   1 when no clip is playing or speech is off */
int SND_VoiceFinished(void)
{
    return bVoiceEnabled == 0 || bPlayingDemo != 0 || !AUD_IsPlaying(CHN_VOICE);
}

/* 0x401B50
   Plays a sound effect. unused3, unused5 and unused6 are never read */
void SND_PlaySound(int snd, int pan, int unused3, int volume, int unused5, int unused6)
{
    int dbVolume;
    uint sndNo;

    if (bLookingAhead) {
        return;
    }
    TRACE_Sound(snd, pan, volume);

    /* This one is asked for all the time: only every 5th one plays */
    if (snd == SFX_231) {
        nSoundE7Skipped++;
        if (nSoundE7Skipped != 5) {
            return;
        }
        nSoundE7Skipped = 0;
    }
    if (iPlayingLevel == LV_SCIFI_SL69) {
        /* Too many of them in this level */
        if (snd == SFX_70) {
            return;
        }
        if (snd == SFX_INVINCIBILITY) {
            nSound7ASkipped++;
            if (nSound7ASkipped != 3) {
                return;
            }
            nSound7ASkipped = 0;
        }
    }
    sndNo = snd - FIRST_SFX;
    if (bSfxEnabled == 0 || sndNo >= COUNT_OF(apSfxData) || apSfxData[sndNo] == NULL) {
        return;
    }
    /* In 1/100 dB: SFX_FULL_VOLUME = as set in the options, 0 = 20 dB quieter; below -50 dB nothing plays */
    dbVolume = iSfxVolume + (volume - SFX_FULL_VOLUME) * 2000 / 128;
    if (dbVolume <= -5000) {
        return;
    }
    /* 8 sounds at a time: a new one cuts off the oldest.
       pan -128 to 128: left to right, the other side is up to 20 dB quieter */
    AUD_Play(CHN_SFX + iNextSfxBuffer, apSfxData[sndNo], anSfxSize[sndNo], SFX_RATE, MUSIC_NO_LOOP, dbVolume,
             pan * 2000 / 128);
    iNextSfxBuffer = (iNextSfxBuffer + 1) % NUM_SFX_CHANNELS;
}

/* Volume in 1/100 dB for a percentage: 100 percent = 0 dB, each percent less = 0.25 dB quieter */
static int SND_PercentToVolume(int percent)
{
    return percent == 0 ? VOLUME_SILENT : (percent - 100) * 25;
}

/* 0x401F20
   Loads all sound effects (SFX\GEX.SFX, 8-bit mono, 11025 Hz) into memory; the sizes are in the program
   (anSfxSize) */
void SND_LoadSfxFile(void)
{
    uint size;
    uint pos;
    size_t i;

    pSfxFile = SYS_LoadFile("SFX/GEX.SFX", &size);
    if (pSfxFile == NULL) {
        return;
    }
    pos = 0;
    for (i = 0; i < COUNT_OF(apSfxData); i++) {
        apSfxData[i] = pos + anSfxSize[i] <= size ? pSfxFile + pos : NULL;
        pos += anSfxSize[i];
    }
}

/* 0x401F90
   Frees the sound effects */
void SND_FreeSfxFile(void)
{
    free(pSfxFile);
    pSfxFile = NULL;
    memset(apSfxData, 0, sizeof(apSfxData));
}

/* What is off is silent, as with the options of the original. The title screen plays its music with the setting off */
static void SND_SetVolumes(void)
{
    iSfxVolume = SND_PercentToVolume(oSettings.set_bSfx != 0 ? oSettings.set_nSfxVolume : 0);
    iVoiceVolume = SND_PercentToVolume(oSettings.set_bVoice != 0 ? oSettings.set_nVoiceVolume : 0);
    iMusicVolume = SND_PercentToVolume(oSettings.set_bMusic != 0 ? oSettings.set_nMusicVolume : 0);
    AUD_SetVolume(CHN_VOICE, iVoiceVolume);
    AUD_SetVolume(CHN_MUSIC, iMusicVolume);
}

/* 0x401FB0
   Applies the volume settings */
void SND_Init(void)
{
    if (bTrace != 0) {
        return;
    }
    SND_SetVolumes();
    bSfxEnabled = oSettings.set_bSfx;
    bVoiceEnabled = oSettings.set_bVoice;
    bMusicEnabled = oSettings.set_bMusic;
}

/* Music on or off in the middle of a level */
static void SND_SwitchMusic(bool bOn)
{
    if (!bOn) {
        SND_StopMusic();
        bMusicEnabled = 0;
        return;
    }
    bMusicEnabled = 1;
    if (iMusicPlaying != 0) {
        SND_SetMusicTrack(iLevelRespawnMusic != 0 ? iLevelRespawnMusic : iMusicPlaying);
        SND_ResumeMusic();
    }
}

/* The options window changed the settings */
void SND_ApplySettings(void)
{
    SND_SetVolumes();
    bSavedSfxEnabled = oSettings.set_bSfx;
    bSavedVoiceEnabled = oSettings.set_bVoice;
    bSavedMusicEnabled = oSettings.set_bMusic;
    if (iPlayingLevel == LV_OPTIONS_SCREEN) {
        /* The options screen of the game shows them too */
        MNU_FindItem(OPTI_SFX)->mi_value = bSavedSfxEnabled;
        MNU_FindItem(OPTI_VOICE)->mi_value = bSavedVoiceEnabled;
        MNU_FindItem(OPTI_MUSIC)->mi_value = bSavedMusicEnabled;
        return;
    }
    if (iPlayingLevel == LV_TITLE) {
        /* Everything is on there until the game starts */
        return;
    }
    bSfxEnabled = oSettings.set_bSfx;
    bVoiceEnabled = oSettings.set_bVoice;
    if (oSettings.set_bMusic != bMusicEnabled) {
        SND_SwitchMusic(oSettings.set_bMusic != 0);
    }
}

/* So that the volume of the effects can be heard */
void SND_PlayTestSound(void)
{
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
}

/* 0x402080
   Stops all sounds and closes the sound device */
void SND_Shutdown(void)
{
    AUD_Close();
    free(pVoiceData);
    pVoiceData = NULL;
    SND_FreeMusic();
}
