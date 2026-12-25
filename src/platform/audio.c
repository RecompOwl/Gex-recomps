/* Mixer: plays samples with 8 bits (128 = silence) from memory, at most one on each channel. The original uses DirectSound */
#include "gex.h"

#include <SDL.h>
#include <math.h>

#define OUTPUT_RATE 44100
#define OUTPUT_FRAMES 1024 /* per call of the mixer, 23 ms */
#define GAIN_BITS 12

typedef struct Channel {
    const byte *chn_samples; /* NULL = silent */
    uint chn_nSamples;
    int chn_loopOffset; /* MUSIC_NO_LOOP = ends */
    uint chn_pos;
    uint chn_fraction; /* between two samples, 0-65535 */
    uint chn_step; /* samples of the source for one of the output, 16.16 */
    int chn_volume;
    int chn_pan;
    int chn_gainLeft;
    int chn_gainRight;
} Channel;

static SDL_AudioDeviceID uDevice;
/* Used by the audio thread: only between SDL_LockAudioDevice and SDL_UnlockAudioDevice */
static Channel aChannels[NUM_CHANNELS];
static bool bAudioPaused;

/* Linear factor of a volume in 1/100 dB */
static int AUD_GetGain(int volume)
{
    if (volume <= VOLUME_SILENT) {
        return 0;
    }
    return (int)(pow(10.0, min(volume, 0) / 2000.0) * (1 << GAIN_BITS));
}

/* pan > 0: more to the right, the left side is so much quieter */
static void AUD_SetGains(Channel *channel)
{
    channel->chn_gainLeft = AUD_GetGain(channel->chn_volume - max(channel->chn_pan, 0));
    channel->chn_gainRight = AUD_GetGain(channel->chn_volume + min(channel->chn_pan, 0));
}

static int AUD_GetSample(const Channel *channel, uint pos)
{
    if (pos >= channel->chn_nSamples) {
        if (channel->chn_loopOffset < 0) {
            return 0;
        }
        pos = channel->chn_loopOffset;
    }
    return channel->chn_samples[pos] - PCM8_SILENCE;
}

static void AUD_MixChannel(Channel *channel, int *mix, int nFrames)
{
    int sample;
    int next;
    int i;

    for (i = 0; i < nFrames; i++) {
        if (channel->chn_pos >= channel->chn_nSamples) {
            if (channel->chn_loopOffset < 0) {
                channel->chn_samples = NULL;
                return;
            }
            channel->chn_pos = channel->chn_loopOffset;
        }
        /* On the line between two samples; with 8 more bits */
        sample = AUD_GetSample(channel, channel->chn_pos);
        next = AUD_GetSample(channel, channel->chn_pos + 1);
        sample = sample * 256 + (next - sample) * (int)(channel->chn_fraction >> 8);
        mix[i * 2] += sample * channel->chn_gainLeft / (1 << GAIN_BITS);
        mix[i * 2 + 1] += sample * channel->chn_gainRight / (1 << GAIN_BITS);
        channel->chn_fraction += channel->chn_step;
        channel->chn_pos += channel->chn_fraction >> 16;
        channel->chn_fraction &= 0xffff;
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
            /* In the pause the sound effects end, music and voice wait */
            if (aChannels[i].chn_samples != NULL && (!bAudioPaused || i >= CHN_SFX)) {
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
bool AUD_Play(int channel, const byte *samples, uint nSamples, int rate, int loopOffset, int volume, int pan)
{
    Channel *chn;

    if (uDevice == 0) {
        return false;
    }
    chn = &aChannels[channel];
    SDL_LockAudioDevice(uDevice);
    memset(chn, 0, sizeof(*chn));
    if (nSamples != 0) {
        chn->chn_samples = samples;
        chn->chn_nSamples = nSamples;
        chn->chn_loopOffset = loopOffset >= 0 && (uint)loopOffset < nSamples ? loopOffset : MUSIC_NO_LOOP;
        chn->chn_step = (uint)(((uint64_t)rate << 16) / OUTPUT_RATE);
        chn->chn_volume = volume;
        chn->chn_pan = pan;
        AUD_SetGains(chn);
    }
    SDL_UnlockAudioDevice(uDevice);
    return true;
}

/* Two rows of samples that start at the same moment, on this channel and the next one */
void AUD_PlayStereo(int channel, const byte *left, const byte *right, uint nSamples, int rate)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        AUD_Play(channel, left, nSamples, rate, MUSIC_NO_LOOP, 0, VOLUME_SILENT);
        AUD_Play(channel + 1, right, nSamples, rate, MUSIC_NO_LOOP, 0, -VOLUME_SILENT);
        SDL_UnlockAudioDevice(uDevice);
    }
}

void AUD_Stop(int channel)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        aChannels[channel].chn_samples = NULL;
        SDL_UnlockAudioDevice(uDevice);
    }
}

void AUD_SetVolume(int channel, int volume)
{
    if (uDevice != 0) {
        SDL_LockAudioDevice(uDevice);
        aChannels[channel].chn_volume = volume;
        AUD_SetGains(&aChannels[channel]);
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
    bPlaying = aChannels[channel].chn_samples != NULL;
    SDL_UnlockAudioDevice(uDevice);
    return bPlaying;
}

/* Number of the sample that is played now */
uint AUD_GetPosition(int channel)
{
    uint pos;

    if (uDevice == 0) {
        return 0;
    }
    SDL_LockAudioDevice(uDevice);
    pos = aChannels[channel].chn_pos;
    SDL_UnlockAudioDevice(uDevice);
    return pos;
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
