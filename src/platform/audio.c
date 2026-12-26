/* Mixer: plays samples from memory, at most one sound on each channel. The original uses the audio folio of the 3DO */
#include "gex.h"

#include <SDL.h>

#define OUTPUT_RATE 44100
#define OUTPUT_FRAMES 1024 /* per call of the mixer, 23 ms */
/* A loop on a channel for sound effects ends after half a second when nobody asks for it again */
#define LOOP_FRAMES (OUTPUT_RATE / 2)

typedef struct Channel {
    SoundData chn_sound; /* without samples = silent */
    SoundData chn_next;  /* follows without a gap */
    uint chn_pos;
    uint chn_fraction; /* between two samples, 0-65535 */
    uint chn_step; /* samples of the source for one of the output, 16.16 */
    int chn_left;
    int chn_right;
    int chn_loopFrames; /* until the loop ends, -1 = never */
} Channel;

static SDL_AudioDeviceID uDevice;
/* Used by the audio thread: only between SDL_LockAudioDevice and SDL_UnlockAudioDevice */
static Channel aChannels[NUM_CHANNELS];
static bool bAudioPaused;

static bool AUD_HasSamples(const SoundData *sound)
{
    return sound->snd_samples != NULL || sound->snd_wideSamples != NULL;
}

/* A sample with 16 bits */
static int AUD_GetSample(const SoundData *sound, uint pos)
{
    return sound->snd_wideSamples != NULL ? sound->snd_wideSamples[pos] : sound->snd_samples[pos] * 256;
}

static void AUD_RemoveSamples(SoundData *sound)
{
    sound->snd_samples = NULL;
    sound->snd_wideSamples = NULL;
}

static void AUD_StartSound(Channel *channel, const SoundData *sound)
{
    channel->chn_sound = *sound;
    if (sound->snd_loopStart < 0 || sound->snd_loopStart >= sound->snd_loopEnd ||
        sound->snd_loopEnd > (int)sound->snd_nSamples) {
        channel->chn_sound.snd_loopStart = -1;
    }
    channel->chn_pos = 0;
    channel->chn_step = (uint)(((uint64_t)sound->snd_rate << 16) / OUTPUT_RATE);
}

/* The sample behind chn_pos, for the line between the two */
static int AUD_GetNextSample(const Channel *channel)
{
    const SoundData *sound;
    uint pos;

    sound = &channel->chn_sound;
    pos = channel->chn_pos + 1;
    if (sound->snd_loopStart >= 0 && pos >= (uint)sound->snd_loopEnd) {
        pos = sound->snd_loopStart;
    }
    return pos < sound->snd_nSamples ? AUD_GetSample(sound, pos) : 0;
}

/* Goes on by one sample of the output. false = the sound is over */
static bool AUD_Advance(Channel *channel)
{
    SoundData *sound;

    sound = &channel->chn_sound;
    if (channel->chn_loopFrames > 0) {
        channel->chn_loopFrames--;
        if (channel->chn_loopFrames == 0) {
            /* The rest of the sound behind the loop still plays */
            sound->snd_loopStart = -1;
        }
    }
    channel->chn_fraction += channel->chn_step;
    channel->chn_pos += channel->chn_fraction >> 16;
    channel->chn_fraction &= 0xffff;
    if (sound->snd_loopStart >= 0 && channel->chn_pos >= (uint)sound->snd_loopEnd) {
        channel->chn_pos -= sound->snd_loopEnd - sound->snd_loopStart;
    }
    if (channel->chn_pos < sound->snd_nSamples) {
        return true;
    }
    if (AUD_HasSamples(&channel->chn_next)) {
        AUD_StartSound(channel, &channel->chn_next);
        AUD_RemoveSamples(&channel->chn_next);
        return true;
    }
    AUD_RemoveSamples(sound);
    return false;
}

static void AUD_MixChannel(Channel *channel, int *mix, int nFrames)
{
    int sample;
    int next;
    int i;

    for (i = 0; i < nFrames; i++) {
        /* On the line between two samples */
        sample = AUD_GetSample(&channel->chn_sound, channel->chn_pos);
        next = AUD_GetNextSample(channel);
        sample += (next - sample) / 256 * (int)(channel->chn_fraction >> 8);
        mix[i * 2] += (int)((int64_t)sample * channel->chn_left / VOLUME_FULL);
        mix[i * 2 + 1] += (int)((int64_t)sample * channel->chn_right / VOLUME_FULL);
        if (!AUD_Advance(channel)) {
            return;
        }
    }
}

/* Audio thread: fills the next piece of the output */
static void SDLCALL AUD_Mix(void *unused, Uint8 *stream, int nBytes)
{
    int mix[OUTPUT_FRAMES * 2];
    Sint16 *out;
    int nFrames;
    int nFramesLeft;
    int i;

    (void)unused;
    out = (Sint16 *)(void *)stream;
    for (nFramesLeft = nBytes / (int)(2 * sizeof(Sint16)); nFramesLeft > 0; nFramesLeft -= nFrames) {
        nFrames = min(nFramesLeft, OUTPUT_FRAMES);
        memset(mix, 0, sizeof(mix));
        for (i = 0; i < NUM_CHANNELS; i++) {
            /* In the pause the sound effects end, the music waits */
            if (AUD_HasSamples(&aChannels[i].chn_sound) && (!bAudioPaused || i >= CHN_SFX)) {
                AUD_MixChannel(&aChannels[i], mix, nFrames);
            }
        }
        for (i = 0; i < nFrames * 2; i++) {
            *out = (Sint16)min(max(mix[i], -32768), 32767);
            out++;
        }
    }
}

void AUD_Open(void)
{
    SDL_AudioSpec wanted;

    memset(&wanted, 0, sizeof(wanted));
    wanted.freq = OUTPUT_RATE;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = 2;
    wanted.samples = OUTPUT_FRAMES;
    wanted.callback = AUD_Mix;
    uDevice = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
    if (uDevice == 0) {
        /* The game runs without sound */
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
        return;
    }
    SDL_PauseAudioDevice(uDevice, 0);
}

void AUD_Close(void)
{
    if (uDevice != 0) {
        SDL_CloseAudioDevice(uDevice);
        uDevice = 0;
    }
    memset(aChannels, 0, sizeof(aChannels));
}

/* Starts a sound; the one that this channel plays ends. The samples must stay in memory until AUD_Stop or the next sound of
   the channel. false = no sound device */
bool AUD_Play(int channel, const SoundData *sound, int left, int right)
{
    Channel *chn;

    if (uDevice == 0) {
        return false;
    }
    chn = &aChannels[channel];
    SDL_LockAudioDevice(uDevice);
    memset(chn, 0, sizeof(*chn));
    if (sound->snd_nSamples != 0) {
        AUD_StartSound(chn, sound);
        chn->chn_left = left;
        chn->chn_right = right;
        chn->chn_loopFrames = channel >= CHN_SFX ? LOOP_FRAMES : -1;
    }
    SDL_UnlockAudioDevice(uDevice);
    return true;
}

/* The sound that comes after the one that plays now */
void AUD_SetNext(int channel, const SoundData *sound)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        aChannels[channel].chn_next = *sound;
        if (sound->snd_nSamples == 0) {
            AUD_RemoveSamples(&aChannels[channel].chn_next);
        }
        SDL_UnlockAudioDevice(uDevice);
    }
}

/* left, right: 0 to VOLUME_FULL */
void AUD_SetVolume(int channel, int left, int right)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        aChannels[channel].chn_left = left;
        aChannels[channel].chn_right = right;
        SDL_UnlockAudioDevice(uDevice);
    }
}

/* A loop of a sound effect goes on for another half second */
void AUD_KeepLoop(int channel)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        if (aChannels[channel].chn_loopFrames > 0) {
            aChannels[channel].chn_loopFrames = LOOP_FRAMES;
        }
        SDL_UnlockAudioDevice(uDevice);
    }
}

void AUD_Stop(int channel)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        memset(&aChannels[channel], 0, sizeof(aChannels[channel]));
        SDL_UnlockAudioDevice(uDevice);
    }
}

bool AUD_IsPlaying(int channel)
{
    bool bPlaying;

    if (uDevice == 0) {
        return false;
    }
    SDL_LockAudioDevice(uDevice);
    bPlaying = AUD_HasSamples(&aChannels[channel].chn_sound);
    SDL_UnlockAudioDevice(uDevice);
    return bPlaying;
}

/* Music and voice wait until AUD_Pause(false) */
void AUD_Pause(bool bPause)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        bAudioPaused = bPause;
        SDL_UnlockAudioDevice(uDevice);
    }
}
