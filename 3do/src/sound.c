/* Sound effects and voice: samples with 8 bits, signed. The effects belong to the level. src/platform/audio.c mixes
   them */
#include "gex.h"

/* The game has numbers for sounds from 0 on, but the first 64 are in no file */
#define MAX_LEVEL_SOUNDS 300
/* The rates in the files are parts of the output rate of the 3DO: 0x8000 = 44100 Hz */
#define SFX_RATE_TO_HZ(rate) ((int)((int64_t)(rate) * 44100 / 0x8000))
/* Loudest sound of a channel: half of the output, as on the 3DO */
#define SFX_FULL_SIDE 256
/* Header of a sound: rate (negative), size, start and end of the loop (-1 = none), then the samples */
#define SND_HEADER_SIZE 16
#define VOICE_PRIORITY 127
#define NO_LOOP_ID (-1)

typedef struct SfxVoice {
    const signed char *sfv_samples;
    int sfv_priority;
    int sfv_loopId;
} SfxVoice;

static SoundData aLevelSounds[MAX_LEVEL_SOUNDS]; /* 0x85238 */
static int nLevelSounds;
static SfxVoice aSfxVoices[NUM_SFX_CHANNELS]; /* 0x844D4 */
/* The voice clip that is loaded */
static byte *pVoiceData;
static SoundData oVoiceSound; /* 0x7CEE4 */
static int iVoiceChannel;

static void SND_ReadHeader(SoundData *sound, const byte *header)
{
    sound->snd_rate = SFX_RATE_TO_HZ(-(int)UTL_ReadU32(header));
    sound->snd_nSamples = UTL_ReadU32(header + 4);
    sound->snd_loopStart = (int)UTL_ReadU32(header + 8);
    sound->snd_loopEnd = (int)UTL_ReadU32(header + 12);
    sound->snd_samples = (const signed char *)header + SND_HEADER_SIZE;
}

/* Which channel plays a new sound: a free one, or one with a less important sound. -1 = none */
static int SND_FindChannel(int priority)
{
    int i;

    for (i = 0; i < NUM_SFX_CHANNELS; i++) {
        if (!AUD_IsPlaying(CHN_SFX + i)) {
            return i;
        }
    }
    for (i = 0; i < NUM_SFX_CHANNELS; i++) {
        if (aSfxVoices[i].sfv_priority < priority) {
            return i;
        }
    }
    return -1;
}

/* left and right: 0 to VOLUME_FULL. Returns the channel, -1 = everything else is more important */
static int SND_StartSound(const SoundData *sound, int left, int right, int priority, int loopId)
{
    int channel;

    channel = SND_FindChannel(priority);
    if (channel >= 0) {
        aSfxVoices[channel].sfv_samples = sound->snd_samples;
        aSfxVoices[channel].sfv_priority = priority;
        aSfxVoices[channel].sfv_loopId = loopId;
        AUD_Play(CHN_SFX + channel, sound, left, right);
    }
    return channel;
}

/* 0x679C8
   Loads a voice clip. The original loads it in the background */
void SND_LoadVoice(CDIO_Directory *dir, int fileNo)
{
    uint size;

    if (bVoiceEnabled == 0 || bPlayingDemo != 0 || bTrace != 0 || bLookingAhead) {
        return;
    }
    SND_FreeVoice();
    pVoiceData = CDIO_LoadPart(dir, fileNo, &size);
    if (pVoiceData == NULL || size < SND_HEADER_SIZE) {
        SND_FreeVoice();
        return;
    }
    SND_ReadHeader(&oVoiceSound, pVoiceData);
    oVoiceSound.snd_nSamples = min(oVoiceSound.snd_nSamples, size - SND_HEADER_SIZE);
}

void SND_FreeVoice(void)
{
    if (bLookingAhead) {
        return;
    }
    if (SND_VoiceFinished() == 0) {
        AUD_Stop(CHN_SFX + iVoiceChannel);
    }
    RIMP_Free(pVoiceData);
    pVoiceData = NULL;
    iVoiceChannel = -1;
}

/* 0x67AD0
   Plays the loaded clip. Not in demos and with speech off */
void SND_StartVoice(void)
{
    int volume;

    if (pVoiceData != NULL && bVoiceEnabled != 0 && bPlayingDemo == 0 && !bLookingAhead) {
        volume = VOLUME_FULL / 2 * oSettings.set_nVoiceVolume / 100;
        iVoiceChannel = SND_StartSound(&oVoiceSound, volume, volume, VOICE_PRIORITY, NO_LOOP_ID);
    }
}

/* 0x67CCC
   1 when no clip is playing or speech is off */
int SND_VoiceFinished(void)
{
    if (pVoiceData == NULL || iVoiceChannel < 0 || bVoiceEnabled == 0 || bPlayingDemo != 0) {
        return 1;
    }
    return aSfxVoices[iVoiceChannel].sfv_samples != oVoiceSound.snd_samples || !AUD_IsPlaying(CHN_SFX + iVoiceChannel);
}

/* 0x67D44
   Reads the list of the sounds of a level. They stay where they are in the part */
void SND_ConnectSfx(LevelPart *part, uint listPos)
{
    const byte *header;
    uint pos;
    uint size;
    int i;

    nLevelSounds = PART_CountPointers(part, listPos);
    if (nLevelSounds > MAX_LEVEL_SOUNDS) {
        ERR_Fatal("Too many sound effects!");
    }
    for (i = 0; i < nLevelSounds; i++) {
        pos = PART_Follow(part, listPos + i * 4);
        header = PART_GetBytes(part, pos, SND_HEADER_SIZE);
        memset(&aLevelSounds[i], 0, sizeof(aLevelSounds[i]));
        if ((int)UTL_ReadU32(header) >= 0) {
            /* This level does not have it */
            continue;
        }
        size = UTL_ReadU32(header + 4);
        PART_GetBytes(part, pos + SND_HEADER_SIZE, size);
        SND_ReadHeader(&aLevelSounds[i], header);
    }
}

/* 0x67F40
   Forgets the sounds of the level, before it is freed */
void SND_FreeSfx(void)
{
    int i;

    for (i = 0; i < NUM_SFX_CHANNELS; i++) {
        if (i != iVoiceChannel || SND_VoiceFinished() != 0) {
            AUD_Stop(CHN_SFX + i);
        }
    }
    nLevelSounds = 0;
}

/* 0x68014
   Plays a sound effect. left, right: 0-256. volume: 0-128. A sound with a loop goes on for half a second; to go on
   longer it has to be started again and again with the same loopId */
void SND_PlaySound(int snd, int left, int right, int volume, int priority, int loopId)
{
    const SoundData *sound;
    int i;

    if (bLookingAhead) {
        return;
    }
    TRACE_Sound(snd, left - right, volume);
    if (bSfxEnabled == 0) {
        return;
    }
    if (snd < FIRST_SFX || snd >= FIRST_SFX + nLevelSounds) {
        DEBUG_Printf("Error: Sound effect out of range #%d\n", snd);
        return;
    }
    sound = &aLevelSounds[snd - FIRST_SFX];
    if (sound->snd_samples == NULL) {
        DEBUG_Printf("ERROR: Sound #%d is not loaded!\n", snd);
        return;
    }
    volume = volume * oSettings.set_nSfxVolume / 100;
    left = left * volume * (VOLUME_FULL / 2 / SFX_FULL_SIDE / SFX_FULL_VOLUME);
    right = right * volume * (VOLUME_FULL / 2 / SFX_FULL_SIDE / SFX_FULL_VOLUME);
    if (sound->snd_loopStart < 0) {
        SND_StartSound(sound, left, right, priority, NO_LOOP_ID);
        return;
    }
    for (i = 0; i < NUM_SFX_CHANNELS; i++) {
        if (aSfxVoices[i].sfv_loopId == loopId && AUD_IsPlaying(CHN_SFX + i)) {
            AUD_KeepLoop(CHN_SFX + i);
            AUD_SetVolume(CHN_SFX + i, left, right);
            return;
        }
    }
    SND_StartSound(sound, left, right, priority, loopId);
}

/* 0x6757C
   Applies the settings */
void SND_Init(void)
{
    if (bTrace != 0) {
        return;
    }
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
    if (iMusicPlaying == 0) {
        return;
    }
    SND_SetMusicTrack(iMusicPlaying);
    if (iLevelRespawnMusic != 0) {
        SND_SetMusicTrack(iLevelRespawnMusic);
        SND_ResumeMusic();
    }
    else {
        SND_StartLevelMusic();
    }
}

/* The options window changed the settings */
void SND_ApplySettings(void)
{
    bSfxEnabled = oSettings.set_bSfx;
    /* A demo has no speech; this value comes back after it */
    bSavedVoiceEnabled = oSettings.set_bVoice;
    if (bPlayingDemo == 0) {
        bVoiceEnabled = oSettings.set_bVoice;
    }
    if (oSettings.set_bMusic != bMusicEnabled) {
        SND_SwitchMusic(oSettings.set_bMusic != 0);
    }
    SND_SetMusicVolume(iMusicVolume);
    if (iPlayingLevel == LV_OPTIONS_SCREEN) {
        /* The options screen of the game shows them too */
        MNU_FindItem(OPTI_SFX)->mi_value = bSfxEnabled;
        MNU_FindItem(OPTI_VOICE)->mi_value = bVoiceEnabled;
        MNU_FindItem(OPTI_MUSIC)->mi_value = bMusicEnabled;
    }
}

/* So that the volume of the effects can be heard */
void SND_PlayTestSound(void)
{
    SND_PlaySound2D(SFX_MENU_SELECT, SFX_2D_FULL_VOLUME);
}

/* 0x675C0
   Stops all sounds and closes the sound device */
void SND_Shutdown(void)
{
    AUD_Close();
    SND_FreeVoice();
    SND_FreeMusic();
}
