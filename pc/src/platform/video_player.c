/* Plays the three videos: AVI files with Indeo 3 or Cinepak pictures and samples with 8 bits */
#include "gex.h"

#include <SDL.h>

#define CHUNK_HEADER_SIZE 8
#define FOURCC(a, b, c, d) ((uint)(a) | (uint)(b) << 8 | (uint)(c) << 16 | (uint)(d) << 24)
#define MAX_FRAMES 4096
#define MAX_VIDEO_SIZE 4096

typedef struct VideoFrame {
    const byte *vfr_data;
    uint vfr_size;
} VideoFrame;

typedef struct Video {
    byte *vid_file;
    VideoFrame *vid_frames;
    uint vid_nFrames;
    int vid_width;
    int vid_height;
    uint vid_codec;
    /* A picture takes scale / rate seconds */
    uint vid_scale;
    uint vid_rate;
    /* Sound, one row of samples for each side */
    byte *vid_samples[2];
    uint vid_nSamples;
    uint vid_nSamplesUsed;
    int vid_nSides;
    int vid_sampleRate;
    Indeo3 *vid_indeo;
    Cinepak *vid_cinepak;
    uint *vid_picture;
} Video;

/* What the next format chunk is for */
typedef enum StreamKind { STREAM_OTHER, STREAM_VIDEO, STREAM_SOUND } StreamKind;

static void AVI_Close(Video *video)
{
    IV3_Close(video->vid_indeo);
    CVID_Close(video->vid_cinepak);
    free(video->vid_picture);
    free(video->vid_samples[0]);
    free(video->vid_samples[1]);
    free(video->vid_frames);
    free(video->vid_file);
    memset(video, 0, sizeof(*video));
}

/* The samples of both sides take turns in the file */
static void AVI_AddSamples(Video *video, const byte *data, uint size)
{
    uint n;
    uint i;
    int side;

    if (video->vid_nSides == 0) {
        return;
    }
    n = min(size / video->vid_nSides, video->vid_nSamples - video->vid_nSamplesUsed);
    for (i = 0; i < n; i++) {
        for (side = 0; side < video->vid_nSides; side++) {
            video->vid_samples[side][video->vid_nSamplesUsed + i] = data[i * video->vid_nSides + side];
        }
    }
    video->vid_nSamplesUsed += n;
}

static void AVI_ReadFormat(Video *video, StreamKind kind, const byte *data, uint size)
{
    if (kind == STREAM_VIDEO && size >= 40) {
        video->vid_width = (int)UTL_ReadU32(data + 4);
        video->vid_height = (int)UTL_ReadU32(data + 8);
        video->vid_codec = UTL_ReadU32(data + 16);
    }
    else if (kind == STREAM_SOUND && size >= 16) {
        /* Only samples with 8 bits */
        if (UTL_ReadU16(data) == 1 && UTL_ReadU16(data + 14) == 8) {
            video->vid_nSides = min(UTL_ReadU16(data + 2), 2);
            video->vid_sampleRate = (int)UTL_ReadU32(data + 4);
        }
    }
}

/* Goes through the chunks of the file. Lists contain chunks again: as if they were one after the other. fileSize samples are
   always enough */
static bool AVI_ReadChunks(Video *video, uint fileSize)
{
    const byte *data;
    StreamKind kind;
    uint pos;
    uint id;
    uint size;

    kind = STREAM_OTHER;
    for (pos = 0; fileSize - pos >= CHUNK_HEADER_SIZE + 4;) {
        id = UTL_ReadU32(video->vid_file + pos);
        size = UTL_ReadU32(video->vid_file + pos + 4);
        pos += CHUNK_HEADER_SIZE;
        if (id == FOURCC('R', 'I', 'F', 'F') || id == FOURCC('L', 'I', 'S', 'T')) {
            /* Behind the name of the list comes its first chunk */
            pos += 4;
            continue;
        }
        size = min(size, fileSize - pos);
        data = video->vid_file + pos;
        if (id == FOURCC('s', 't', 'r', 'h') && size >= 32) {
            kind = STREAM_OTHER;
            if (UTL_ReadU32(data) == FOURCC('v', 'i', 'd', 's')) {
                kind = STREAM_VIDEO;
                video->vid_scale = UTL_ReadU32(data + 20);
                video->vid_rate = UTL_ReadU32(data + 24);
            }
            else if (UTL_ReadU32(data) == FOURCC('a', 'u', 'd', 's')) {
                kind = STREAM_SOUND;
            }
        }
        else if (id == FOURCC('s', 't', 'r', 'f')) {
            AVI_ReadFormat(video, kind, data, size);
        }
        else if ((id >> 16 == FOURCC('d', 'c', 0, 0) || id >> 16 == FOURCC('d', 'b', 0, 0)) &&
                 video->vid_nFrames < MAX_FRAMES) {
            video->vid_frames[video->vid_nFrames].vfr_data = data;
            video->vid_frames[video->vid_nFrames].vfr_size = size;
            video->vid_nFrames++;
        }
        else if (id >> 16 == FOURCC('w', 'b', 0, 0)) {
            AVI_AddSamples(video, data, size);
        }
        /* Chunks start at even places */
        pos += min(size + (size & 1), fileSize - pos);
    }
    return video->vid_nFrames != 0 && video->vid_scale != 0 && video->vid_rate != 0 && video->vid_width > 0 &&
           video->vid_width <= MAX_VIDEO_SIZE && video->vid_height > 0 && video->vid_height <= MAX_VIDEO_SIZE;
}

static bool AVI_Open(Video *video, const char *fileName)
{
    uint fileSize;

    memset(video, 0, sizeof(*video));
    video->vid_file = SYS_LoadFile(fileName, &fileSize);
    if (video->vid_file == NULL) {
        return false;
    }
    video->vid_frames = calloc(MAX_FRAMES, sizeof(*video->vid_frames));
    video->vid_nSamples = fileSize;
    video->vid_samples[0] = malloc((size_t)fileSize + 1);
    video->vid_samples[1] = malloc((size_t)fileSize + 1);
    if (video->vid_frames == NULL || video->vid_samples[0] == NULL || video->vid_samples[1] == NULL ||
        !AVI_ReadChunks(video, fileSize)) {
        return false;
    }
    video->vid_picture = calloc((size_t)video->vid_width * video->vid_height, sizeof(*video->vid_picture));
    if (video->vid_codec == FOURCC('I', 'V', '3', '2')) {
        video->vid_indeo = IV3_Open(video->vid_width, video->vid_height);
    }
    else if (video->vid_codec == FOURCC('c', 'v', 'i', 'd')) {
        video->vid_cinepak = CVID_Open(video->vid_width, video->vid_height);
    }
    return video->vid_picture != NULL && (video->vid_indeo != NULL || video->vid_cinepak != NULL);
}

/* After a damaged picture the previous one stays */
static void AVI_DecodeFrame(Video *video, uint n)
{
    VideoFrame *frame;

    frame = &video->vid_frames[n];
    if (video->vid_indeo != NULL) {
        IV3_Decode(video->vid_indeo, frame->vfr_data, frame->vfr_size, video->vid_picture);
    }
    else {
        CVID_Decode(video->vid_cinepak, frame->vfr_data, frame->vfr_size, video->vid_picture);
    }
}

static void AVI_StartSound(Video *video)
{
    if (video->vid_nSides == 1) {
        AUD_Play(CHN_VIDEO_LEFT, video->vid_samples[0], video->vid_nSamplesUsed, video->vid_sampleRate, MUSIC_NO_LOOP,
                 0, 0);
    }
    else if (video->vid_nSides == 2) {
        AUD_PlayStereo(CHN_VIDEO_LEFT, video->vid_samples[0], video->vid_samples[1], video->vid_nSamplesUsed,
                       video->vid_sampleRate);
    }
}

/* Any button ends the video, but not one that was already held when it started */
static bool AVI_IsSkipped(bool *pbReleased)
{
    bool bButton;

    bButton = WIN_PollKeyboardAndJoystick() != 0 || iLastKey == KEY_ENTER || iLastKey == KEY_ESCAPE;
    if (!bButton) {
        *pbReleased = true;
    }
    return bButton && *pbReleased && bGameActive != 0;
}

static void AVI_Play(Video *video)
{
    Uint32 lastTime;
    Uint32 now;
    uint64_t position; /* milliseconds, without the pauses */
    uint64_t dueFrame;
    uint nDecoded;
    bool bReleased;

    AVI_StartSound(video);
    position = 0;
    nDecoded = 0;
    bReleased = false;
    lastTime = SDL_GetTicks();
    for (;;) {
        if (AVI_IsSkipped(&bReleased) || bQuitGame != 0 || bNewGameRequested != 0) {
            break;
        }
        now = SDL_GetTicks();
        if (bGameActive != 0) {
            position += now - lastTime;
        }
        lastTime = now;
        dueFrame = position * video->vid_rate / ((uint64_t)video->vid_scale * 1000);
        if (dueFrame >= video->vid_nFrames) {
            break;
        }
        if (dueFrame < nDecoded) {
            SDL_Delay(1);
            continue;
        }
        /* When it is late it leaves out pictures, but each one changes the previous one */
        while (nDecoded <= dueFrame) {
            AVI_DecodeFrame(video, nDecoded);
            nDecoded++;
        }
        VID_ShowTrueColour(video->vid_picture, video->vid_width, video->vid_height);
    }
    AUD_Stop(CHN_VIDEO_LEFT);
    AUD_Stop(CHN_VIDEO_RIGHT);
}

/* Returns when the video is over. Without its file the game goes on */
void VID_PlayVideo(const char *fileName)
{
    Video video;

    if (bTrace != 0) {
        return;
    }
    if (AVI_Open(&video, fileName)) {
        bVideoPlaying = 1;
        AVI_Play(&video);
        bVideoPlaying = 0;
    }
    else {
        DEBUG_Printf("Video %s cannot be played\n", fileName);
    }
    AVI_Close(&video);
}
