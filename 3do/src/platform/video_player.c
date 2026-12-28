/* The videos. The original has a program of its own for them, gxduckPlay, and four files per video in GXdata/duckart:
   .HDR size and differences, .TBL table of the patterns, .FRM where the frames begin, .DUK the frames.

   The pictures are packed with Duck TrueMotion, the sound with IMA ADPCM. Each frame has its sound and a whole
   picture */
#include "gex.h"

#define VIDEO_RATE 22050 /* samples per second, two channels */
#define NUM_SIDES 2
#define VIDEO_VOLUME (VOLUME_FULL / 2) /* like music and speech */
/* The video ends so many frames before the end of its file, the original only reads the rest in advance */
#define NUM_FRAMES_NOT_SHOWN 48
#define ALL_BUTTONS (~0u)
#define MAX_FRAMES 10000 /* the longest video has 917 */

/* .HDR */
#define HDR_BLOCKS_ACROSS 12
#define HDR_BLOCKS_DOWN 14
#define HDR_LIGHT_STEPS 16
#define HDR_COLOUR_STEPS 32
#define HDR_SIZE 48
#define NUM_STEPS 8

/* .TBL: 256 patterns, each a number of steps and the steps */
#define NUM_PATTERNS 256
#define PATTERN_SIZE 16
#define MAX_PAIRS ((PATTERN_SIZE - 1) / 2)

/* Frame: size of the sound, size of the picture, sound, picture */
#define FRAME_HEADER_SIZE 8
#define SOUND_INDEX_LEFT 6
#define SOUND_INDEX_RIGHT 8
#define SOUND_HEADER_SIZE 10
#define PICTURE_HEADER_SIZE 16
#define PICTURE_SMALL_BLOCKS 0x300 /* first word: a block has 4 x 2 pixels, otherwise 4 x 4 */

#define VIDEO_BLOCK_SIZE 4
#define GREY(level) ((uint)(level) * 0x0421u) /* the same step for red, green and blue: RGB555 */

/* 0x2468 of gxduckPlay How bright the 32 levels of a colour are. Four of them are 1 below a multiple of 8 */
static const uint aLevels[] = {0x00, 0x08, 0x10, 0x17, 0x1F, 0x28, 0x30, 0x38, 0x40, 0x48, 0x50,
                               0x57, 0x60, 0x68, 0x70, 0x77, 0x80, 0x88, 0x90, 0x98, 0xA0, 0xA8,
                               0xB0, 0xB8, 0xC0, 0xC8, 0xD0, 0xD8, 0xE0, 0xE8, 0xF0, 0xF8};
#define LEVEL_REDUCTION 4

/* Two pixels, one above the other: the upper one in the high half */
typedef uint PixelPair;
#define PIXEL_PAIR(upper, lower) (((uint)(upper) << 16) + (uint)(lower))

/* What a pattern adds to its pixels. A step in the pattern is either a colour or a brightness, that depends on its
   place */
typedef struct Pattern {
    int ptn_nPairs;
    PixelPair ptn_light[MAX_PAIRS];
    PixelPair ptn_colour[MAX_PAIRS];
} Pattern;

typedef struct Video {
    byte *vid_header;
    byte *vid_table;
    byte *vid_frameList;
    byte *vid_data;
    uint vid_dataSize;
    uint vid_nFrames; /* in the file */
    int vid_width;
    int vid_height;
    uint vid_nFrameSamples; /* per frame and side */
    short *vid_samples[NUM_SIDES];
    Pattern vid_patterns[NUM_PATTERNS];
    /* Place in the picture data */
    const byte *vid_next;
    const byte *vid_end;
    const Pattern *vid_pattern;
    int vid_iPair;
} Video;

static byte *VID_LoadFile(const char *videoName, const char *extension, uint minSize, uint *pSize)
{
    char name[64];
    byte *data;

    snprintf(name, sizeof(name), "GXdata/duckart/%s.%s", videoName, extension);
    data = SYS_LoadFile(name, pSize);
    if (data != NULL && *pSize < minSize) {
        free(data);
        data = NULL;
    }
    return data;
}

/* A frame, NULL when it is not all there */
static const byte *VID_GetFrame(const Video *video, uint frame, uint *pSoundSize, uint *pPictureSize)
{
    const byte *data;
    uint pos;
    uint left;

    pos = UTL_ReadU32(video->vid_frameList + frame * 4);
    if (pos > video->vid_dataSize || video->vid_dataSize - pos < FRAME_HEADER_SIZE) {
        return NULL;
    }
    data = video->vid_data + pos;
    left = video->vid_dataSize - pos - FRAME_HEADER_SIZE;
    *pSoundSize = UTL_ReadU32(data);
    *pPictureSize = UTL_ReadU32(data + 4);
    if (*pSoundSize < SOUND_HEADER_SIZE || *pSoundSize > left || *pPictureSize > left - *pSoundSize) {
        return NULL;
    }
    return data + FRAME_HEADER_SIZE;
}

/* Builds the patterns: each step is a number of an entry in one of the two lists of the header */
static void VID_MakePatterns(Video *video)
{
    const byte *steps;
    Pattern *pattern;
    int light[NUM_STEPS];
    int colour[NUM_STEPS];
    int upper;
    int lower;
    int i;
    int k;

    for (i = 0; i < NUM_STEPS; i++) {
        light[i] = (short)UTL_ReadU16(video->vid_header + HDR_LIGHT_STEPS + i * 2) / 2;
        colour[i] = (short)UTL_ReadU16(video->vid_header + HDR_COLOUR_STEPS + i * 2);
    }
    for (i = 0; i < NUM_PATTERNS; i++) {
        pattern = &video->vid_patterns[i];
        steps = video->vid_table + i * PATTERN_SIZE;
        /* At least one, or the picture would never go on */
        pattern->ptn_nPairs = min(max(steps[0] / 2, 1), MAX_PAIRS);
        for (k = 0; k < pattern->ptn_nPairs; k++) {
            upper = steps[1 + k * 2] % NUM_STEPS;
            lower = steps[2 + k * 2] % NUM_STEPS;
            pattern->ptn_light[k] = PIXEL_PAIR(GREY(light[upper]), GREY(light[lower]));
            /* The first step is for red, the second one for blue; both pixels get the same colour */
            pattern->ptn_colour[k] = PIXEL_PAIR(1, 1) * (((uint)colour[upper] << 10) + (uint)colour[lower]);
        }
    }
}

static void VID_NextPattern(Video *video)
{
    /* Damaged data: the rest of the picture is made of pattern 0 */
    video->vid_pattern = &video->vid_patterns[video->vid_next < video->vid_end ? *video->vid_next++ : 0];
    video->vid_iPair = 0;
}

static void VID_NextPair(Video *video)
{
    video->vid_iPair++;
    if (video->vid_iPair >= video->vid_pattern->ptn_nPairs) {
        VID_NextPattern(video);
    }
}

static PixelPair VID_ReadLight(Video *video)
{
    PixelPair light;

    light = video->vid_pattern->ptn_light[video->vid_iPair];
    VID_NextPair(video);
    return light;
}

static PixelPair VID_ReadColour(Video *video)
{
    PixelPair colour;

    colour = video->vid_pattern->ptn_colour[video->vid_iPair];
    VID_NextPair(video);
    return colour;
}

/* 0x0F50 of gxduckPlay The videos are a bit darker than the pictures of the game: black stays black */
static uint VID_GetLevel(uint level)
{
    return level == 0 ? 0 : aLevels[level] - LEVEL_REDUCTION;
}

/* Writes a line of pairs into the picture of the screen */
static void VID_ShowPairs(const PixelPair *pairs, int nPairs, uint *upperLine)
{
    uint pixel;
    int i;
    int k;

    for (i = 0; i < nPairs; i++) {
        for (k = 0; k < 2; k++) {
            pixel = k == 0 ? pairs[i] >> 16 : pairs[i] & 0xffff;
            upperLine[k * SCREEN_WIDTH + i] = VID_GetLevel(RGB555_RED(pixel)) << 16 |
                                              VID_GetLevel(RGB555_GREEN(pixel)) << 8 | VID_GetLevel(RGB555_BLUE(pixel));
        }
    }
}

/* 0x466C of gxduckPlay Unpacks a frame into the middle of the picture. Two lines at a time: each pair of pixels is
   the pair above it plus the sum of all steps since the left side */
static void VID_DecodePicture(Video *video, uint frame, uint *picture)
{
    PixelPair pairs[VIDEO_BLOCK_SIZE / 2][SCREEN_WIDTH];
    PixelPair sums[VIDEO_BLOCK_SIZE / 2];
    const PixelPair *above;
    const byte *data;
    uint *line;
    uint soundSize;
    uint pictureSize;
    int nPairLines; /* of a block */
    int x;
    int y;
    int i;
    int k;

    data = VID_GetFrame(video, frame, &soundSize, &pictureSize);
    if (data == NULL || pictureSize < PICTURE_HEADER_SIZE) {
        return;
    }
    data += soundSize;
    nPairLines = UTL_ReadU16(data) == PICTURE_SMALL_BLOCKS ? 1 : 2;
    video->vid_next = data + PICTURE_HEADER_SIZE;
    video->vid_end = data + pictureSize;
    VID_NextPattern(video);
    memset(pairs, 0, sizeof(pairs));
    line = picture + (SCREEN_HEIGHT - video->vid_height) / 2 * SCREEN_WIDTH + (SCREEN_WIDTH - video->vid_width) / 2;
    for (y = 0; y < video->vid_height; y += nPairLines * 2) {
        memset(sums, 0, sizeof(sums));
        for (x = 0; x < video->vid_width; x += VIDEO_BLOCK_SIZE) {
            sums[0] += VID_ReadColour(video);
            for (k = 0; k < nPairLines; k++) {
                /* The first line of a block stands under the last one of the block above it */
                above = pairs[k == 0 ? nPairLines - 1 : k - 1];
                for (i = 0; i < VIDEO_BLOCK_SIZE; i++) {
                    sums[k] += VID_ReadLight(video);
                    pairs[k][x + i] = above[x + i] + sums[k];
                }
            }
        }
        for (k = 0; k < nPairLines; k++) {
            VID_ShowPairs(pairs[k], video->vid_width, line);
            line += 2 * SCREEN_WIDTH;
        }
    }
}

/* One sample of IMA ADPCM from 4 bits */
static int VID_DecodeSample(int code, int sample, int *pIndex)
{
    static const int aiIndexSteps[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    static const short aiStepSizes[89] = {
        7,    8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
        31,   34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
        130,  143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
        544,  598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
        2272, 2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
        9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
    };
    int stepSize;
    int difference;

    stepSize = aiStepSizes[*pIndex];
    difference = stepSize >> 3;
    if ((code & 1) != 0) {
        difference += stepSize >> 2;
    }
    if ((code & 2) != 0) {
        difference += stepSize >> 1;
    }
    if ((code & 4) != 0) {
        difference += stepSize;
    }
    *pIndex = min(max(*pIndex + aiIndexSteps[code & 7], 0), COUNT_OF(aiStepSizes) - 1);
    return min(max(sample + ((code & 8) != 0 ? -difference : difference), -32768), 32767);
}

/* Unpacks the sound of all frames: in each byte is a sample of the left side and one of the right side */
static bool VID_DecodeSound(Video *video)
{
    const byte *data;
    uint soundSize;
    uint pictureSize;
    uint frame;
    uint pos;
    uint i;
    int left;
    int right;
    int iLeft;
    int iRight;

    if (VID_GetFrame(video, 0, &soundSize, &pictureSize) == NULL) {
        return false;
    }
    video->vid_nFrameSamples = soundSize - SOUND_HEADER_SIZE;
    if (video->vid_nFrameSamples == 0 || video->vid_nFrameSamples > VIDEO_RATE || video->vid_nFrames > MAX_FRAMES) {
        return false;
    }
    for (i = 0; i < NUM_SIDES; i++) {
        video->vid_samples[i] = calloc((size_t)video->vid_nFrames * video->vid_nFrameSamples, sizeof(short));
        if (video->vid_samples[i] == NULL) {
            return false;
        }
    }
    left = 0;
    right = 0;
    for (frame = 0; frame < video->vid_nFrames; frame++) {
        data = VID_GetFrame(video, frame, &soundSize, &pictureSize);
        if (data == NULL) {
            continue;
        }
        iLeft = min(UTL_ReadU16(data + SOUND_INDEX_LEFT), 88);
        iRight = min(UTL_ReadU16(data + SOUND_INDEX_RIGHT), 88);
        pos = frame * video->vid_nFrameSamples;
        for (i = 0; i < min(soundSize - SOUND_HEADER_SIZE, video->vid_nFrameSamples); i++) {
            left = VID_DecodeSample(data[SOUND_HEADER_SIZE + i] >> 4, left, &iLeft);
            right = VID_DecodeSample(data[SOUND_HEADER_SIZE + i] & 15, right, &iRight);
            video->vid_samples[0][pos + i] = (short)left;
            video->vid_samples[1][pos + i] = (short)right;
        }
    }
    return true;
}

static bool VID_OpenVideo(Video *video, const char *name)
{
    uint size;

    memset(video, 0, sizeof(*video));
    video->vid_header = VID_LoadFile(name, "HDR", HDR_SIZE, &size);
    video->vid_table = VID_LoadFile(name, "TBL", NUM_PATTERNS * PATTERN_SIZE, &size);
    video->vid_frameList = VID_LoadFile(name, "FRM", (NUM_FRAMES_NOT_SHOWN + 1) * 4, &size);
    video->vid_nFrames = size / 4;
    video->vid_data = VID_LoadFile(name, "DUK", FRAME_HEADER_SIZE, &video->vid_dataSize);
    if (video->vid_header == NULL || video->vid_table == NULL || video->vid_frameList == NULL ||
        video->vid_data == NULL) {
        return false;
    }
    video->vid_width = UTL_ReadU16(video->vid_header + HDR_BLOCKS_ACROSS) * VIDEO_BLOCK_SIZE;
    video->vid_height = UTL_ReadU16(video->vid_header + HDR_BLOCKS_DOWN) * VIDEO_BLOCK_SIZE;
    if (video->vid_width > SCREEN_WIDTH || video->vid_height > SCREEN_HEIGHT) {
        return false;
    }
    VID_MakePatterns(video);
    return VID_DecodeSound(video);
}

static void VID_CloseVideo(Video *video)
{
    free(video->vid_header);
    free(video->vid_table);
    free(video->vid_frameList);
    free(video->vid_data);
    free(video->vid_samples[0]);
    free(video->vid_samples[1]);
}

static void VID_StartSound(const Video *video, uint nSamples)
{
    SoundData sound;
    int side;

    memset(&sound, 0, sizeof(sound));
    sound.snd_nSamples = nSamples;
    sound.snd_rate = VIDEO_RATE;
    sound.snd_loopStart = -1;
    for (side = 0; side < NUM_SIDES; side++) {
        sound.snd_wideSamples = video->vid_samples[side];
        AUD_Play(CHN_VIDEO_LEFT + side, &sound, side == 0 ? VIDEO_VOLUME : 0, side == 0 ? 0 : VIDEO_VOLUME);
    }
}

/* 0x0B78 of gxduckPlay Any button that goes down ends the video. One that is already held when it starts does not */
static bool VID_IsSkipped(uint *pHeldBits)
{
    uint bits;
    uint pressedBits;

    SYS_PumpEvents();
    bits = WIN_PollKeyboardAndJoystick();
    pressedBits = bits & ~*pHeldBits;
    *pHeldBits = bits;
    return bQuitGame != 0 || bNewGameRequested || pressedBits != 0;
}

static void VID_RunVideo(Video *video)
{
    static uint auPicture[SCREEN_WIDTH * SCREEN_HEIGHT];
    uint nFramesToShow;
    uint startTime;
    uint pauseTime;
    uint frame;
    uint shownFrame;
    uint heldBits;

    memset(auPicture, 0, sizeof(auPicture));
    nFramesToShow = video->vid_nFrames - NUM_FRAMES_NOT_SHOWN;
    shownFrame = nFramesToShow;
    heldBits = ALL_BUTTONS; /* the first look counts none */
    VID_StartSound(video, nFramesToShow * video->vid_nFrameSamples);
    startTime = WIN_GetVblanks();
    while (!VID_IsSkipped(&heldBits)) {
        if (iPaused != 0) {
            pauseTime = WIN_GetVblanks();
            GAME_WaitWhilePaused();
            startTime += WIN_GetVblanks() - pauseTime;
        }
        /* The picture that belongs to the sound now */
        frame = (WIN_GetVblanks() - startTime) * VIDEO_RATE / VBLANKS_PER_SECOND / video->vid_nFrameSamples;
        if (frame >= nFramesToShow) {
            break;
        }
        if (frame != shownFrame) {
            shownFrame = frame;
            VID_DecodePicture(video, frame, auPicture);
            VID_ShowTrueColour(auPicture, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
        SYS_Wait();
    }
    AUD_Stop(CHN_VIDEO_LEFT);
    AUD_Stop(CHN_VIDEO_RIGHT);
}

/* Returns when the video is over. Without its files the game goes on */
void VID_PlayVideo(const char *name)
{
    Video *video;

    if (bTrace != 0 || oSettings.set_bVideos == 0 || bQuitGame != 0) {
        return;
    }
    video = malloc(sizeof(*video));
    if (video == NULL) {
        return;
    }
    if (VID_OpenVideo(video, name)) {
        VID_RunVideo(video);
    }
    else {
        DEBUG_Printf("Video %s cannot be played\n", name);
    }
    VID_CloseVideo(video);
    free(video);
}
