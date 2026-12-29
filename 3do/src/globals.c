/* All variables of the game with their start values. The number behind each is its address in the 3DO program
   (LaunchMe); for those without a number no counterpart was found there */
#include "gex.h"

int bInputActive = 1;
InputRecording oInputRecording;
uint auLastPadBits[NUM_PADS];
GXLoadObject *apGraphicsNumbers[MAX_GRAPHICS_NUMBERS];
int nGraphicsNumbers;
ushort aauLetterPluts[NUM_LETTER_PLUTS][NUM_PLUT_COLOURS];
int iNextLetterPlut;
bool bPadMapSaved;
uint auRandomRing[RANDOM_RING];
int iRandomOld;
int iRandomNew;
ushort aauScreens[2][SCREEN_HEIGHT * SCREEN_WIDTH];
uint aauScreenColours[2][NUM_PAL_ENTRIES];
uint auBackgroundPage[VRAM_PAGE_WORDS];
int iObiIntroDistance = GEX_POS(160); /* 0x728F8 */
int iObiRemoveDistance = GEX_POS(192); /* 0x728FC */
CDIO_Directory *pWorldDirectory = &worldDirectory; /* 0x72900 */
CDIO_Directory *pLevelDirectory = &levelDirectory; /* 0x72904 */
M1Level *pLevelBuffer = &mainLevel; /* 0x7292C */
M1Level *pLevel = &loadSceneLevel; /* 0x72954 */
int iAutoscrollSpeedX; /* 0x72978 */
int iAutoscrollSpeedY; /* 0x7297C */
int iCamMaxXSpeed = GEX_POS(16); /* 0x72980 */
int iCamMaxYSpeed = GEX_POS(16); /* 0x72984 */
int aCamWindowXLeftDefault[2] = {GEX_POS(184), GEX_POS(232)}; /* 0x729D0 */
int aCamWindowXRightDefault[2] = {GEX_POS(88), GEX_POS(136)}; /* 0x729D8 */
int aCamWindowYDefault[2] = {GEX_POS(100), GEX_POS(180)}; /* 0x729E0 */
int aCamWindowX[2] = {GEX_POS(136), GEX_POS(184)}; /* 0x729E8 */
int aCamWindowY[2] = {GEX_POS(100), GEX_POS(180)}; /* 0x729F0 */
int aCamWindowXMovingLeft[2] = {GEX_POS(184), GEX_POS(232)}; /* 0x729FC */
int aCamWindowXMovingRight[2] = {GEX_POS(88), GEX_POS(136)}; /* 0x72A04 */
int aCamWindowYMovingUp[2] = {GEX_POS(100), GEX_POS(180)}; /* 0x72A0C */
int aCamWindowYMovingDown[2] = {GEX_POS(100), GEX_POS(180)}; /* 0x72A14 */
int bPortalEffect; /* 0x72A1C */
int iPortalXScale = FIXED(1); /* 0x72A20 */
int iPortalYScale = FIXED(1); /* 0x72A24 */
int iPortalOffsetY; /* 0x72A38 */
int iMsgBoxStyle;
int bSfxEnabled = 1; /* 0x72A50 */
int bVoiceEnabled = 1; /* 0x72A54 */
int bMusicEnabled = 1; /* 0x72A58 */
int bLevelSelectMode; /* 0x72A84 */
int nFixedLivesCnt; /* 0x72A8C */
int bInvincibilityCheatEnabled; /* 0x72A90 */
int iDemoIndex = 3; /* 0x72AA4 */
E_GAMEMODE iGameMode = GM_LEVEL_SELECT; /* 0x72B10 */
E_LEVEL iLoadedLevel = LV_NONE; /* 0x72B14 */
int bLoadScenesEnabled = 1; /* 0x72B1C */
int bPauseAllowed = 1; /* 0x72B2C */
int iFreezeTime; /* 0x72B34 */
int iDebugLevel; /* 0x72B68 */
byte abLevelSequence[] = {
    LV_SCREEN_139, LV_SCREEN_127, LV_SCREEN_98, LV_SCREEN_99, LV_SCREEN_100, LV_SCREEN_101, LV_SCREEN_102,
    LV_SCREEN_126, LV_SCREEN_95, LV_SCREEN_96, LV_SCREEN_97, LV_SCREEN_128, LV_SCREEN_103, LV_SCREEN_104,
    LV_SCREEN_105, LV_SCREEN_106, LV_SCREEN_129, LV_SCREEN_118, LV_SCREEN_119, LV_SCREEN_120, LV_SCREEN_121,
    LV_SCREEN_122, LV_SCREEN_123, LV_SCREEN_124, LV_SCREEN_125, LV_SCREEN_130, LV_SCREEN_107, LV_SCREEN_108,
    LV_SCREEN_131, LV_SCREEN_109, LV_SCREEN_110, LV_SCREEN_111, LV_SCREEN_112, LV_SCREEN_113, LV_SCREEN_114,
    LV_SCREEN_115, LV_SCREEN_116, LV_SCREEN_132, LV_SCREEN_70, LV_SCREEN_71, LV_SCREEN_72, LV_SCREEN_73,
    LV_SCREEN_74, LV_SCREEN_75, LV_SCREEN_76, LV_SCREEN_77, LV_SCREEN_78, LV_SCREEN_79, LV_SCREEN_80, LV_SCREEN_81,
    LV_SCREEN_82, LV_SCREEN_83, LV_SCREEN_84, LV_SCREEN_85, LV_SCREEN_86, LV_SCREEN_133, LV_SCREEN_87, LV_SCREEN_88,
    LV_SCREEN_89, LV_SCREEN_90, LV_SCREEN_91, LV_SCREEN_92, LV_SCREEN_93, LV_SCREEN_94, LV_SCREEN_117,
    LV_SCREEN_135, LV_SCREEN_134, 0
}; /* 0x72BC8 */
int bPlayerAutoWalk; /* 0x7C41C */
int iQueuedMusicTrack; /* 0x7C4C4 */
int bMusicTestPlaying = 1; /* 0x7C4C8 */
uint uMenuTextColorPhase = NO_COLOUR_CYCLE; /* 0x7C4F0 */
MusicTestEntry aMusicTest[20] = {
    {"Title", LV_TITLE},
    {"Grave", LV_GRAVE1},
    {"Cartoon", LV_CARTOON1},
    {"Jungle", LV_JUNGLE1},
    {"KungFu", LV_KUNGFU1},
    {"Rez", LV_REZ1},
    {"Dome", LV_MAP_DOME},
    {"GravMap", LV_MAP_GRAVE},
    {"CartMap", LV_MAP_CARTOON},
    {"JungMap", LV_MAP_JUNGLE},
    {"KungMap", LV_MAP_KUNGFU},
    {"RezMap", LV_MAP_REZ},
    {"GravBoss", LV_GRAVE7_BOSS},
    {"CartBoss", LV_CARTOON7_BOSS},
    {"JungBoss", LV_JUNGLE7_BOSS},
    {"KungBoss", LV_KUNGFU7_BOSS},
    {"RezBoss", LV_REZ7_BOSS},
    {"Credits", LV_CREDITS},
    {"SciFi", LV_SCIFI1},
    {"SFMap", LV_MAP_SCIFI}
};
char *apszOffOn[2] = {"Off", "On"};
OptionsGexAnim aOptionsGexAnims[6] = {
    {GXA_TAIL_BOUNCE, 9, 0, FIXED(0.375)},
    {GXA_JUMP, 6, 0, FIXED(0.25)},
    {GXA_TAIL_SLASH, 10, 0, FIXED(0.5)},
    {GXA_TONGUE_LASH, 14, 0, FIXED(0.5)},
    {GXA_TONGUE_LASH, 14, 0, FIXED(0.5)},
    {GXA_RUN, 9, 0, FIXED(0.5)}
}; /* 0x7C600 */
byte abSavedPadMap[5]; /* 0x7C660 */
uint auTextFlashPixc[11] = {
    0x1f801f81, 0x9bc09bc1, 0x97c097c1, 0x93c093c1, 0x98c098c1, 0x90c090c1, 0x88c088c1, 0x84c084c1, 0x80c080c1,
    0x1f001f00, 0x00000000
};
int iTallyStepSpeed = FIXED(0.1); /* 0x7C69C */
int iTallyTopOffset = GEX_POS(12);
int iTallyRemoteX = GEX_POS(220);
int iTallyRemoteY = GEX_POS(132);
int iTallyRemoteStep = GEX_POS(20);
int iTallyGexY = GEX_POS(200); /* 0x7C6BC */
uint uMsgBoxRgb555 = 2;
uint uMsgBoxPixc = 0x1f81;
int nMsgBoxGrowTicks = 6;
char szFormatInt[3] = "%d";
int aiDemoLevel[3] = {LV_GRAVE1, LV_CARTOON3, LV_KUNGFU2}; /* 0x7C410 */
uint auInvincibilityPixc[68] = {
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80, 0x1c801c80,
    0x1c801c80, 0x18801880, 0x18801880, 0x10801080, 0x10801080, 0x08800880, 0x08800880, 0x04800480, 0x04800480,
    0x04800480, 0x04800480, 0x04800480, 0, 0x08800880
}; /* 0x78548 */
uint auGhostPixc[8] = {
    0x08800880, 0x10801080, 0x18801880, 0x1c801c80, 0x13801380, 0x17801780, 0x1b801b80, 0x1f801f80
};
static ushort apBreathColours_0[] = {
    0x7c00, 0x7400, 0x6c00, 0x6400, 0x5c00, 0x5400, 0x4c00, 0x4400, 0x3c00, 0x3400, 0x2c00, 0x2400, 0x1c00, 0x1400,
    0x0c00, 0x0001, 0x0c00, 0x1400, 0x1c00, 0x2400, 0x2c00, 0x3400, 0x3c00, 0x4400, 0x4c00, 0x5400, 0x5c00, 0x6400,
    0x6c00, 0x7400, 0xffff
}; /* 0x78674 */
static ushort apBreathColours_1[] = {
    0x3de0, 0x7fe0, 0x6720, 0x5280, 0x3de0, 0x2940, 0x14a0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x3de0, 0x7fe0, 0x6720, 0x5280, 0x3de0, 0x2940, 0x14a0, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x3de0, 0x7fe0, 0x6720, 0x5280, 0x3de0, 0x2940, 0x14a0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xffff
}; /* 0x786B4 */
static ushort apBreathColours_2[] = {
    0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f,
    0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f,
    0x001f, 0x001f, 0x001f, 0x001f, 0xffff
}; /* 0x78720 */
static ushort apBreathColours_3[] = {0x7fe0, 0x7c00, 0x001f, 0xffff}; /* 0x78764 */
ushort *apBreathColours[4] = {
    apBreathColours_0,
    apBreathColours_1,
    apBreathColours_2,
    apBreathColours_3
}; /* 0x7876C */
E_LEVEL iExitDestLevel = LV_NONE; /* 0x782CC */
int iDoorIdx; /* 0x782D0 */
int iStartDoorType = -1; /* 0x782D4 */
int iExitRequest = -1; /* 0x782D8 */
int iExitType = -1; /* 0x782DC */
int iArrivalDoor = -1; /* 0x782E0 */
E_LEVEL iScriptExitLevel = LV_NONE; /* 0x782F8 */
int iScriptExitDoor; /* 0x782FC */
int iScriptExitType = -1;
int nPawContainers = 3; /* 0x78308 */
int nLives = 3; /* 0x7830C */
int bResetPlayerScale = 1; /* 0x7831C */
int aiPlayerStateCamXSpeed[90] = {
    GEX_POS(4), GEX_POS(5), GEX_POS(5), GEX_POS(16), GEX_POS(16), GEX_POS(16), GEX_POS(4), GEX_POS(8), GEX_POS(8),
    GEX_POS(16), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(8), GEX_POS(16), GEX_POS(16), GEX_POS(16), GEX_POS(16), GEX_POS(16),
    GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(16), GEX_POS(4), GEX_POS(16), GEX_POS(16), GEX_POS(16),
    GEX_POS(16), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), 0, 0, 0, 0, GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(16),
    GEX_POS(16), GEX_POS(16), GEX_POS(16), GEX_POS(36), GEX_POS(16), GEX_POS(16)
}; /* 0x7877C */
int aiPlayerStateCamYSpeed[90] = {
    GEX_POS(4), GEX_POS(5), GEX_POS(5), GEX_POS(16), 0, 0, GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(4), 0, 0, 0, 0, 0, 0, 0, 0, 0, GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4), 0, GEX_POS(4), GEX_POS(4), GEX_POS(4), GEX_POS(4),
    GEX_POS(4), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), 0, 0, 0, 0, GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6),
    GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(6), GEX_POS(4),
    GEX_POS(4), GEX_POS(16), GEX_POS(16), GEX_POS(36), GEX_POS(16)
}; /* 0x788E4 */
int aiPlayerStateCamXOffset[90]; /* 0x78A4C */
int aiPlayerStateYOffset[90] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32),
    GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32),
    GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32),
    GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32),
    GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32), GEX_POS(32)
}; /* 0x78BB4 */
int aiPlayerStateHurtGroup[90] = {
    GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING,
    GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING,
    GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_HURT_DUCKING, GXA_HURT_DUCKING, GXA_HURT_DUCKING, GXA_HURT_DUCKING, GXA_HURT_DUCKING,
    GXA_HURT_DUCKING, GXA_HURT_DUCKING, GXA_HURT_DUCKING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_FACE_HURT, GXA_FACE_HURT, GXA_FACE_HURT, GXA_FACE_HURT, GXA_FACE_HURT, GXA_FACE_HURT,
    GXA_FACE_HURT, GXA_FACE_HURT, GXA_FACE_HURT, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_HURT_MOVING, GXA_SIDE_HURT,
    GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT,
    GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT,
    GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT,
    GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_SIDE_HURT, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING,
    GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_STANDING, GXA_HURT_MOVING
}; /* 0x78D1C */
E_PSF auPlayerStateFlags[90] = {
    PSF_BUBBLES_RARE | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_DRAW_ON_TOP | PSF_NOT_DRAWN_HERE,
    PSF_DRAW_ON_TOP | PSF_NOT_DRAWN_HERE,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK,
    PSF_BUBBLES_RARE | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_CAM_AIR | PSF_BUBBLES_FAST | PSF_PUSH_BY_SPEED,
    PSF_CAM_AIR | PSF_BUBBLES_FAST | PSF_ATTACK_BOXES | PSF_PUSH_BY_SPEED,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED,
    PSF_CAM_AIR | PSF_BUBBLES_UP | PSF_BUBBLES_FAST | PSF_ATTACK_BOXES | PSF_PUSH_BY_SPEED,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_BUBBLES_FAST | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_CAM_DUCK | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK | PSF_BUBBLES_RARE | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK | PSF_BUBBLES_FAST | PSF_ATTACK_BOXES | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_CAM_DUCK | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_CAM_DUCK | PSF_BUBBLES_FAST | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK | PSF_BUBBLES_FAST | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_DUCK | PSF_FRICTION | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_BUBBLES_FAST | PSF_ATTACK_BOXES | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_BUBBLES_UP | PSF_BUBBLES_FAST | PSF_ATTACK_BOXES | PSF_FRICTION | PSF_PUSH_BY_SPEED,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_ATTACK_BOXES | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_CAM_DUCK | PSF_FRICTION,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_ATTACK_BOXES | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_ATTACK_BOXES | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_FRICTION,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_CAN_GRAB_CLIMB | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_CAM_SIDE | PSF_FRICTION | PSF_SPEED_TWICE,
    PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB,
    PSF_NOT_DRAWN_HERE,
    PSF_NO_SUCTION,
    PSF_CAM_AIR | PSF_CAM_DUCK | PSF_NO_SUCTION,
    PSF_NO_SUCTION,
    PSF_CAM_AIR | PSF_PUSH_BY_SPEED | PSF_CAN_GRAB_CLIMB
}; /* 0x78E84 */
PlayerFunc *apfnPlayerStateBegin[90] = {
    InitPlayerStand,
    InitPlayerRezInFromPortal,
    InitPlayerRezPortal,
    InitPlayerTailBounce,
    InitPlayerBounceFall,
    InitPlayerBounceRise,
    InitPlayerLookup,
    InitPlayerRunTurn,
    InitPlayerRunTurnStop,
    InitPlayerSlide45,
    InitPlayerPush,
    InitPlayerOldMan,
    InitPlayerStandJump,
    InitPlayerFall,
    InitPlayerRunJump,
    InitPlayerRunFall,
    InitPlayerFalling,
    InitPlayerJumpTailWhack,
    InitPlayerJumpTongueLash,
    InitPlayerJumpSwallow,
    InitPlayerJumpTongueLashUp,
    InitPlayerWalk,
    InitPlayerRun,
    InitPlayerSkid,
    InitPlayerRunSkid,
    InitPlayerRunSkidding,
    InitPlayerRunSkidStop,
    InitPlayerTurn,
    InitPlayerTailSlash,
    InitPlayerDucking,
    InitPlayerDuck,
    InitPlayerDuckTongueLash,
    InitPlayerDuckSwallow,
    InitPlayerDuckSpin,
    InitPlayerDuckSpinAround,
    InitPlayerDuckUnspin,
    InitPlayerUnDucking,
    InitPlayerTongueLash,
    InitPlayerSwallow,
    InitPlayerTongueUp,
    InitPlayerSlide45Jump,
    InitPlayerStandJumpStart,
    InitPlayerStopFall,
    InitPlayerRunJumpStart,
    InitPlayerRunStopFall,
    InitPlayerStopFalling,
    InitPlayerFaceStick,
    InitPlayerFaceTongueLash,
    InitPlayerFaceSwallow,
    InitPlayerFaceSkew,
    InitPlayerFaceTurn,
    InitPlayerFaceSpin,
    InitPlayerFaceSpinAround,
    InitPlayerFaceUnspin,
    InitPlayerFaceWiggle,
    InitPlayerAirToSideCrawl,
    InitPlayerAirToFaceCrawl,
    InitPlayerFaceCrawlToAir,
    InitPlayerSideTongueLash,
    InitPlayerSideTongueLash90,
    InitPlayerSideSwallow,
    InitPlayerSideCrawl,
    InitPlayerSideInside45Trans,
    InitPlayerSideInside45TransBackward,
    InitPlayerSideOutside45Trans,
    InitPlayerSideOutside45TransBackward,
    InitPlayerSideInside90Trans,
    InitPlayerSideInside90TransBackward,
    InitPlayerSideOutside90Trans,
    InitPlayerSideOutside90TransBackward,
    InitPlayerSideGetup,
    InitPlayerSideUTurn,
    InitPlayerSideSpin,
    InitPlayerSideSpinAround,
    InitPlayerSideUnspin,
    InitPlayerSideSlap,
    InitPlayerSideTailWhap,
    InitPlayerSideJump,
    InitPlayerPlatAirToSideCrawl,
    InitPlayerPlatSideGetup,
    InitPlayerPlatSideCrawl,
    InitPlayerPlatSideOutside90Trans,
    InitPlayerPlatSideOutside90TransBackward,
    InitPlayerLaunch,
    InitPlayerLaunchTailBounce,
    InitPlayerStartFromCamera,
    InitPlayerShrinkToTube,
    InitPlayerGoThruTube,
    InitPlayerComeOutTube,
    InitPlayerBounceUnFall
}; /* 0x78FEC */
PlayerFunc *apfnPlayerStateDoit[90] = {
    PlayerStand,
    PlayerRezInFromPortal,
    PlayerRezPortal,
    PlayerTailBounce,
    PlayerBounceFall,
    PlayerBounceRise,
    PlayerLookup,
    PlayerRunTurn,
    PlayerRunTurnStop,
    PlayerSlide45,
    PlayerPush,
    PlayerOldMan,
    PlayerStandJump,
    PlayerFall,
    PlayerRunJump,
    PlayerRunFall,
    PlayerFalling,
    PlayerJumpTailWhack,
    PlayerJumpTongueLash,
    PlayerJumpSwallow,
    PlayerJumpTongueLashUp,
    PlayerWalk,
    PlayerRun,
    PlayerSkid,
    PlayerRunSkid,
    PlayerRunSkidding,
    PlayerRunSkidStop,
    PlayerTurn,
    PlayerTailSlash,
    PlayerDucking,
    PlayerDuck,
    PlayerDuckTongueLash,
    PlayerDuckSwallow,
    PlayerDuckSpin,
    PlayerDuckSpinAround,
    PlayerDuckUnspin,
    PlayerUnDucking,
    PlayerTongueLash,
    PlayerSwallow,
    PlayerTongueUp,
    PlayerSlide45Jump,
    PlayerStandJumpStart,
    PlayerStopFall,
    PlayerRunJumpStart,
    PlayerRunStopFall,
    PlayerStopFalling,
    PlayerFaceStick,
    PlayerFaceTongueLash,
    PlayerFaceSwallow,
    PlayerFaceSkew,
    PlayerFaceTurn,
    PlayerFaceSpin,
    PlayerFaceSpinAround,
    PlayerFaceUnspin,
    PlayerFaceWiggle,
    PlayerAirToSideCrawl,
    PlayerAirToFaceCrawl,
    PlayerFaceCrawlToAir,
    PlayerSideTongueLash,
    PlayerSideTongueLash90,
    PlayerSideSwallow,
    PlayerSideCrawl,
    PlayerSideInside45Trans,
    PlayerSideInside45TransBackward,
    PlayerSideOutside45Trans,
    PlayerSideOutside45TransBackward,
    PlayerSideInside90Trans,
    PlayerSideInside90TransBackward,
    PlayerSideOutside90Trans,
    PlayerSideOutside90TransBackward,
    PlayerSideGetup,
    PlayerSideUTurn,
    PlayerSideSpin,
    PlayerSideSpinAround,
    PlayerSideUnspin,
    PlayerSideSlap,
    PlayerSideTailWhap,
    PlayerSideJump,
    PlayerPlatAirToSideCrawl,
    PlayerPlatSideGetup,
    PlayerPlatSideCrawl,
    PlayerPlatSideOutside90Trans,
    PlayerPlatSideOutside90TransBackward,
    PlayerLaunch,
    PlayerLaunchTailBounce,
    PlayerStartFromCamera,
    PlayerShrinkToTube,
    PlayerGoThruTube,
    PlayerComeOutTube,
    PlayerBounceUnFall
}; /* 0x79154 */
char *apszPlayerState[90] = {
    "Stand",
    "RezInFromPortal",
    "RezPortal",
    "TailBounce",
    "BounceFall",
    "BounceRise",
    "Lookup",
    "RunTurn",
    "RunTurnStop",
    "Slide45",
    "Push",
    "OldMan",
    "StandJump",
    "Fall",
    "RunJump",
    "RunFall",
    "Falling",
    "JumpTailWhack",
    "JumpTongueLash",
    "JumpSwallow",
    "JumpTongueLashUp",
    "Walk",
    "Run",
    "Skid",
    "RunSkid",
    "RunSkidding",
    "RunSkidStop",
    "Turn",
    "TailSlash",
    "Ducking",
    "Duck",
    "DuckTongueLash",
    "DuckSwallow",
    "DuckSpin",
    "DuckSpinAround",
    "DuckUnspin",
    "UnDucking",
    "TongueLash",
    "Swallow",
    "TongueUp",
    "Slide45Jump",
    "StandJumpStart",
    "StopFall",
    "RunJumpStart",
    "RunStopFall",
    "StopFalling",
    "FaceStick",
    "FaceTongueLash",
    "FaceSwallow",
    "FaceSkew",
    "FaceTurn",
    "FaceSpin",
    "FaceSpinAround",
    "FaceUnspin",
    "FaceWiggle",
    "AirToSideCrawl",
    "AirToFaceCrawl",
    "FaceCrawlToAir",
    "SideTongueLash",
    "SideTongueLash90",
    "SideSwallow",
    "SideCrawl",
    "SideInside45Trans",
    "SideInside45TransBackward",
    "SideOutside45Trans",
    "SideOutside45TransBackward",
    "SideInside90Trans",
    "SideInside90TransBackward",
    "SideOutside90Trans",
    "SideOutside90TransBackward",
    "SideGetup",
    "SideUTurn",
    "SideSpin",
    "SideSpinAround",
    "SideUnspin",
    "SideSlap",
    "SideTailWhap",
    "SideJump",
    "PlatAirToSideCrawl",
    "PlatSideGetup",
    "PlatSideCrawl",
    "PlatSideOutside90Trans",
    "PlatSideOutside90TransBackward",
    "Launch",
    "LaunchTailBounce",
    "StartFromCamera",
    "ShrinkToTube",
    "GoThruTube",
    "ComeOutTube",
    "BounceUnFall"
}; /* 0x792BC */
LevelInfo aLevelInfo[144] = {
    /* LV_GRAVE1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 8, 13, 11, 12, 9, 25},
    /* LV_GRAVE2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 9, 13, 11, 12, 9, 25},
    /* LV_GRAVE3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 10, 13, 11, 12, 22, 26},
    /* LV_GRAVE4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 16, 13, 11, 12, 9, 25},
    /* BUG: the original has LVF_LOAD_SCENE here too, but the file of the level has no load scene: it hangs */
    /* LV_GRAVE5 */ {LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 17, 13, 11, 12, 9, 25},
    /* LV_GRAVE6 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 18, 13, 11, 12, 9, 25},
    /* LV_GRAVE7_BOSS */ {LVF_BOSS | LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 19, 13, 14, 15, 27, 25},
    /* LV_CARTOON1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 20, 25, 23, 24, 87, 30},
    /* LV_CARTOON2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 21, 25, 23, 24, 87, 30},
    /* LV_CARTOON3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 22, 25, 23, 24, 87, 30},
    /* LV_CARTOON4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 28, 25, 23, 24, 87, 30},
    /* LV_CARTOON5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 29, 25, 23, 24, 87, 30},
    /* LV_CARTOON6 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 30, 25, 23, 24, 87, 30},
    /* LV_CARTOON7_BOSS */ {LVF_BOSS | LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 31, 25, 26, 27, 56, 30},
    /* LV_JUNGLE1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 32, 37, 35, 36, 31, 28},
    /* LV_JUNGLE2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 33, 37, 35, 36, 31, 28},
    /* LV_JUNGLE3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 34, 37, 35, 36, 31, 28},
    /* LV_JUNGLE4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 40, 37, 35, 36, 31, 28},
    /* LV_JUNGLE5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 41, 37, 35, 36, 31, 28},
    /* No load scene, see LV_GRAVE5 */
    /* LV_JUNGLE6 */ {LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 42, 37, 35, 36, 31, 28},
    /* LV_JUNGLE7_BOSS */ {LVF_BOSS | LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 43, 37, 38, 39, 37, 28},
    /* LV_REZ1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 44, 49, 47, 48, 89, 31},
    /* LV_REZ2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 45, 49, 47, 48, 89, 31},
    /* LV_REZ3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 46, 49, 47, 48, 89, 31},
    /* LV_REZ4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 51, 49, 47, 48, 89, 31},
    /* LV_REZ5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 52, 49, 47, 48, 89, 31},
    /* No load scene, see LV_GRAVE5 */
    /* LV_REZ6 */ {LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 53, 49, 47, 48, 89, 31},
    /* LV_REZ7_BOSS */ {LVF_BOSS | LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 54, 49, 50, 50, 90, 31},
    /* LV_SCIFI1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 136, 139, 141, 141},
    /* LV_SCIFI2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 140, 139, 137, 137},
    /* LV_SCIFI3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 143, 139, 141, 141},
    /* LV_SCIFI4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 146, 139, 141, 141},
    /* LV_SCIFI5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 149, 139, 150, 151},
    /* LV_SCIFI6 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 152, 139, 153, 154},
    /* LV_SCIFI7 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 155, 139, 156, 157},
    /* LV_KUNGFU1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 55, 60, 58, 59, 86, 29},
    /* LV_KUNGFU2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 56, 60, 58, 59, 86, 29},
    /* LV_KUNGFU3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 57, 60, 58, 59, 86, 29},
    /* LV_KUNGFU4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 62, 60, 58, 59, 86, 29},
    /* LV_KUNGFU5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 63, 60, 58, 59, 86, 29},
    /* No load scene, see LV_GRAVE5 */
    /* LV_KUNGFU6 */ {LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 64, 60, 58, 59, 86, 29},
    /* LV_KUNGFU7_BOSS */ {LVF_BOSS | LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 65, 60, 61, 61, 45, 29},
    /* LV_SECRET1 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 66, 69},
    /* LV_SECRET2 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 67, 69},
    /* LV_SECRET3 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 68, 69},
    /* LV_SECRET4 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 70, 69},
    /* LV_SECRET5 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 71, 69},
    /* LV_SECRET6 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 72, 69},
    /* LV_SECRET7 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 73, 69},
    /* LV_MAP_GRAVE */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_GRAVE), 74, 77, 75, 76, 8},
    /* LV_MAP_CARTOON */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_CARTOON), 80, 77, 79, 78, 46},
    /* LV_MAP_JUNGLE */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_JUNGLE), 81, 84, 82, 83, 30},
    /* LV_MAP_REZ */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_REZ), 87, 84, 86, 85},
    /* LV_MAP_SCIFI */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 88, 91, 89, 89},
    /* LV_MAP_KUNGFU */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_KUNGFU), 94, 91, 93, 92, 39},
    /* LV_MAP_DOME */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_DOME), 96, 99, 97, 98, 57},
    /* LV_BONUS_JUNGLE */ {LVF_BONUS | LVF_LOAD_SCENE | LVF_SCREEN | LVF_NEEDS_GX, 101, 99, 100},
    /* LV_BONUS_GRAVE */ {LVF_BONUS | LVF_LOAD_SCENE | LVF_SCREEN | LVF_NEEDS_GX, 102, 99, 100},
    /* LV_BONUS_REZ */ {LVF_BONUS | LVF_LOAD_SCENE | LVF_SCREEN | LVF_NEEDS_GX, 103, 99, 100},
    /* LV_BONUS_KUNGFU */ {LVF_BONUS | LVF_LOAD_SCENE | LVF_SCREEN | LVF_NEEDS_GX, 104, 99, 100},
    /* LV_BONUS_CARTOON */ {LVF_BONUS | LVF_LOAD_SCENE | LVF_SCREEN | LVF_NEEDS_GX, 105, 99, 100},
    /* LV_BONUS_6 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX, 106, 99, 100},
    /* LV_BONUS_7 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 107, 139, 141, 141},
    /* LV_TITLE */ {LVF_KEEP_MUSIC | LVF_SCREEN, 108, 111, 109, 110, 1},
    /* LV_WIN_SCREEN */ {LVF_SCREEN | LVF_NEEDS_GX, 114, 111},
    /* LV_OPTIONS_SCREEN */ {LVF_KEEP_MUSIC | LVF_SCREEN | LVF_NEEDS_GX, 115, 111, 109, 110},
    /* LV_GAME_OVER */ {LVF_SCREEN | LVF_NEEDS_GX, 116, 123},
    /* LV_SAVE_SCREEN */ {LVF_KEEP_MUSIC | LVF_SCREEN, 124, 111, 109, 110},
    /* LV_TALLY */ {LVF_SCREEN | LVF_NEEDS_GX, 125, 111},
    /* LV_CREDITS */ {LVF_SCREEN | LVF_NEEDS_GX, 135, 132, 133, 134},
    /* LV_SCREEN_70 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 170, 0, 202, 202},
    /* LV_SCREEN_71 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 171, 0, 202, 202},
    /* LV_SCREEN_72 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 172, 0, 202, 202},
    /* LV_SCREEN_73 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 173, 0, 202, 202},
    /* LV_SCREEN_74 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 174, 0, 202, 202},
    /* LV_SCREEN_75 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 175, 0, 202, 202},
    /* LV_SCREEN_76 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 176, 0, 202, 202},
    /* LV_SCREEN_77 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 177, 0, 202, 202},
    /* LV_SCREEN_78 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 178, 0, 202, 202},
    /* LV_SCREEN_79 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 179, 0, 202, 202},
    /* LV_SCREEN_80 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 180, 0, 202, 202},
    /* LV_SCREEN_81 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 181, 0, 202, 202},
    /* LV_SCREEN_82 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 182, 0, 202, 202},
    /* LV_SCREEN_83 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 183, 0, 202, 202},
    /* LV_SCREEN_84 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 184, 0, 202, 202},
    /* LV_SCREEN_85 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 185, 0, 202, 202},
    /* LV_SCREEN_86 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 186, 0, 202, 202},
    /* LV_SCREEN_87 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 187, 0, 202, 202},
    /* LV_SCREEN_88 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 188, 0, 202, 202},
    /* LV_SCREEN_89 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 189, 0, 202, 202},
    /* LV_SCREEN_90 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 190, 0, 202, 202},
    /* LV_SCREEN_91 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 191, 0, 202, 202},
    /* LV_SCREEN_92 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 192, 0, 202, 202},
    /* LV_SCREEN_93 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 193, 0, 202, 202},
    /* LV_SCREEN_94 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 194, 0, 202, 202},
    /* LV_SCREEN_95 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 195, 0, 202, 202},
    /* LV_SCREEN_96 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 196, 0, 202, 202},
    /* LV_SCREEN_97 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 197, 0, 202, 202},
    /* LV_SCREEN_98 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 198, 0, 202, 202},
    /* LV_SCREEN_99 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 199, 0, 202, 202},
    /* LV_SCREEN_100 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 200, 0, 202, 202},
    /* LV_SCREEN_101 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 201, 0, 202, 202},
    /* LV_SCREEN_102 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 204, 0, 202, 202},
    /* LV_SCREEN_103 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 205, 0, 202, 202},
    /* LV_SCREEN_104 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 206, 0, 202, 202},
    /* LV_SCREEN_105 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 207, 0, 202, 202},
    /* LV_SCREEN_106 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 208, 0, 202, 202},
    /* LV_SCREEN_107 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 209, 0, 202, 202},
    /* LV_SCREEN_108 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 210, 0, 202, 202},
    /* LV_SCREEN_109 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 211, 0, 202, 202},
    /* LV_SCREEN_110 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 212, 0, 202, 202},
    /* LV_SCREEN_111 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 213, 0, 202, 202},
    /* LV_SCREEN_112 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 214, 0, 202, 202},
    /* LV_SCREEN_113 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 215, 0, 202, 202},
    /* LV_SCREEN_114 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 216, 0, 202, 202},
    /* LV_SCREEN_115 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 217, 0, 202, 202},
    /* LV_SCREEN_116 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 218, 0, 202, 202},
    /* LV_SCREEN_117 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 219, 0, 202, 202},
    /* LV_SCREEN_118 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 220, 0, 202, 202},
    /* LV_SCREEN_119 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 221, 0, 202, 202},
    /* LV_SCREEN_120 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 222, 0, 202, 202},
    /* LV_SCREEN_121 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 223, 0, 202, 202},
    /* LV_SCREEN_122 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 224, 0, 202, 202},
    /* LV_SCREEN_123 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 225, 0, 202, 202},
    /* LV_SCREEN_124 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 226, 0, 202, 202},
    /* LV_SCREEN_125 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 227, 0, 202, 202},
    /* LV_SCREEN_126 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 228, 0, 202, 202},
    /* LV_SCREEN_127 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 229, 0, 202, 202},
    /* LV_SCREEN_128 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 230, 0, 202, 202},
    /* LV_SCREEN_129 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 231, 0, 202, 202},
    /* LV_SCREEN_130 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 232, 0, 202, 202},
    /* LV_SCREEN_131 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 233, 0, 202, 202},
    /* LV_SCREEN_132 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 234, 0, 202, 202},
    /* LV_SCREEN_133 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 235, 0, 202, 202},
    /* LV_SCREEN_134 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 236, 0, 237, 237},
    /* LV_SCREEN_135 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE, 238, 0, 237, 237},
    /* LV_SCIFI_SL67 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 158, 139, 141, 141},
    /* LV_SCIFI_SL68 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 161, 139, 137, 137},
    /* LV_SCIFI_SL69 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 164, 139, 141, 141},
    /* LV_SCREEN_139 */ {LVF_KEEP_MUSIC | LVF_LOAD_SCENE | LVF_WORLD(WORLD_SCIFI), 165, 139, 202, 202},
    /* LV_SCIFI_SL71 */ {LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 166, 139, 202, 202},
    /* LV_SCREEN_141 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 167, 139, 202, 202},
    /* LV_SCREEN_142 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 168, 139, 202, 202},
    /* LV_SCREEN_143 */ {LVF_LOAD_SCENE | LVF_NEEDS_GX | LVF_WORLD(WORLD_SCIFI), 169, 139, 202, 202}
}; /* 0x745E0 */
byte abPadDirection[16] = {
    DIR_NONE, DIR_LEFT, DIR_RIGHT, DIR_NONE, DIR_UP, DIR_UP_LEFT, DIR_UP_RIGHT, DIR_UP, DIR_DOWN, DIR_DOWN_LEFT,
    DIR_DOWN_RIGHT, DIR_DOWN, DIR_NONE, DIR_NONE, DIR_NONE, DIR_NONE
}; /* 0x72ED8 */
int iCamYState; /* 0x77E90 */
int iCamXSpeedIndex; /* 0x77F20 */
int iCamPlayerDyIndex; /* 0x77F44 */
int iCamPlayerDxIndex; /* 0x77F6C */
uint auCamSideWindowFlags[16] = {
    CSW_Y_LOW | CSW_X_LEFT, CSW_Y_LOW | CSW_X_LEFT, CSW_X_LEFT, CSW_Y_MIDDLE | CSW_X_LEFT,
    CSW_Y_MIDDLE | CSW_X_RIGHT, CSW_Y_MIDDLE | CSW_X_RIGHT, 0, CSW_Y_LOW | CSW_X_RIGHT, CSW_Y_LOW | CSW_X_RIGHT,
    CSW_Y_LOW | CSW_X_RIGHT, 0, CSW_Y_MIDDLE | CSW_X_LEFT, CSW_Y_MIDDLE | CSW_X_LEFT, CSW_Y_MIDDLE | CSW_X_RIGHT,
    CSW_X_RIGHT, CSW_Y_LOW | CSW_X_RIGHT
}; /* 0x77F84 */
int bCamResetMovingWindows = 1;
int nGhostInterval = 1;
int aSidePlatCornerIn[16] = {
    CORNER_RIGHT, CORNER_NONE, CORNER_RIGHT | CORNER_BOTTOM, CORNER_NONE, CORNER_BOTTOM, CORNER_NONE, CORNER_NONE,
    CORNER_NONE, 0, CORNER_NONE, CORNER_NONE, CORNER_NONE, CORNER_RIGHT | CORNER_BOTTOM, CORNER_NONE, CORNER_BOTTOM,
    CORNER_NONE
}; /* 0x79804 */
int aSidePlatCornerOut[16] = {
    CORNER_RIGHT | CORNER_BOTTOM, CORNER_NONE, CORNER_BOTTOM, CORNER_NONE, 0, CORNER_NONE, CORNER_NONE, CORNER_NONE,
    CORNER_BOTTOM, CORNER_NONE, CORNER_NONE, CORNER_NONE, CORNER_RIGHT, CORNER_NONE, CORNER_RIGHT | CORNER_BOTTOM,
    CORNER_NONE
}; /* 0x79844 */
XYPair aSideSnapIn[16] = {
    {GEX_POS(31), GEX_POS(23)},
    {GEX_POS(8), GEX_POS(23)},
    {GEX_POS(8), GEX_POS(31)},
    {GEX_POS(8), GEX_POS(8)},
    {0, GEX_POS(8)},
    {GEX_POS(23), GEX_POS(8)},
    {GEX_POS(23)},
    {GEX_POS(23), GEX_POS(23)},
    {0, GEX_POS(23)},
    {GEX_POS(8), GEX_POS(23)},
    {GEX_POS(8)},
    {GEX_POS(8), GEX_POS(8)},
    {GEX_POS(31), GEX_POS(8)},
    {GEX_POS(23), GEX_POS(8)},
    {GEX_POS(23), GEX_POS(31)},
    {GEX_POS(23), GEX_POS(23)}
}; /* 0x79884 */
XYPair aSideSnapOut[16] = {
    {GEX_POS(31), GEX_POS(7)},
    {GEX_POS(24), GEX_POS(7)},
    {GEX_POS(24), GEX_POS(31)},
    {GEX_POS(24), GEX_POS(24)},
    {0, GEX_POS(24)},
    {GEX_POS(7), GEX_POS(24)},
    {GEX_POS(7)},
    {GEX_POS(7), GEX_POS(7)},
    {0, GEX_POS(7)},
    {GEX_POS(24), GEX_POS(7)},
    {GEX_POS(24)},
    {GEX_POS(24), GEX_POS(24)},
    {GEX_POS(31), GEX_POS(24)},
    {GEX_POS(7), GEX_POS(24)},
    {GEX_POS(7), GEX_POS(31)},
    {GEX_POS(7), GEX_POS(7)}
}; /* 0x79904 */
int aSideUTurnOrient[16] = {12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3}; /* 0x79984 */
int aSideIn45Steps[8][5] = {
    {0, 0, GEX_POS(8), GEX_POS(7), GEX_POS(10)},
    {0, 0, GEX_POS(-8), GEX_POS(-7), GEX_POS(-10)},
    {GEX_POS(4), GEX_POS(16), GEX_POS(16), GEX_POS(7), GEX_POS(5)},
    {GEX_POS(-4), GEX_POS(-16), GEX_POS(-16), GEX_POS(-7), GEX_POS(-5)},
    {GEX_POS(4), GEX_POS(16), GEX_POS(6), 0, GEX_POS(2)},
    {GEX_POS(-4), GEX_POS(-16), GEX_POS(-6), 0, GEX_POS(-2)},
    {GEX_POS(4), GEX_POS(16), GEX_POS(18), GEX_POS(12), GEX_POS(2)},
    {GEX_POS(-4), GEX_POS(-16), GEX_POS(-18), GEX_POS(-12), GEX_POS(-2)}
}; /* 0x799C4 */
XYPair aSideIn45Rows[16] = {
    {0, 3},
    {6, 5},
    {2},
    {4, 6},
    {1, 2},
    {7, 4},
    {3, 1},
    {5, 7},
    {1, 3},
    {4, 7},
    {2, 1},
    {6, 4},
    {0, 2},
    {5, 6},
    {3},
    {7, 5}
}; /* 0x79A64 */
int aSideIn45Orient[16] = {
    ORIENT(45), ORIENT(90), ORIENT(135), ORIENT(180), ORIENT(225), ORIENT(270), ORIENT(315), ORIENT(0),
    ORIENT_FLIPPED | ORIENT(315), ORIENT_FLIPPED | ORIENT(0), ORIENT_FLIPPED | ORIENT(45),
    ORIENT_FLIPPED | ORIENT(90), ORIENT_FLIPPED | ORIENT(135), ORIENT_FLIPPED | ORIENT(180),
    ORIENT_FLIPPED | ORIENT(225), ORIENT_FLIPPED | ORIENT(270)
}; /* 0x79AE4 */
int aSideOut45Steps[8][5] = {
    {0, GEX_POS(2), 0, GEX_POS(12), GEX_POS(8)},
    {0, GEX_POS(-2), 0, GEX_POS(-12), GEX_POS(-8)},
    {GEX_POS(8), GEX_POS(16), GEX_POS(4), GEX_POS(8), GEX_POS(12)},
    {GEX_POS(-8), GEX_POS(-16), GEX_POS(-4), GEX_POS(-8), GEX_POS(-12)},
    {GEX_POS(11), GEX_POS(8), GEX_POS(4), GEX_POS(-2), GEX_POS(2)},
    {GEX_POS(-11), GEX_POS(-8), GEX_POS(-4), GEX_POS(2), GEX_POS(-2)},
    {GEX_POS(11), GEX_POS(8), GEX_POS(4), GEX_POS(14), GEX_POS(11)},
    {GEX_POS(-11), GEX_POS(-8), GEX_POS(-4), GEX_POS(-14), GEX_POS(-11)}
}; /* 0x79B24 */
XYPair aSideOut45Rows[16] = {
    {1, 3},
    {4, 7},
    {2, 1},
    {6, 4},
    {0, 2},
    {5, 6},
    {3},
    {7, 5},
    {0, 3},
    {6, 5},
    {2},
    {4, 6},
    {1, 2},
    {7, 4},
    {3, 1},
    {5, 7}
}; /* 0x79BC4 */
int aSideOut45Orient[16] = {7, 0, 1, 2, 3, 4, 5, 6, 9, 10, 11, 12, 13, 14, 15, 8}; /* 0x79C44 */
XYPair aSideIn90Snap[16] = {
    {GEX_POS(31), GEX_POS(24)},
    {GEX_POS(7), GEX_POS(24)},
    {GEX_POS(7), GEX_POS(31)},
    {GEX_POS(7), GEX_POS(7)},
    {0, GEX_POS(7)},
    {GEX_POS(24), GEX_POS(7)},
    {GEX_POS(24)},
    {GEX_POS(24), GEX_POS(24)},
    {0, GEX_POS(24)},
    {GEX_POS(7), GEX_POS(24)},
    {GEX_POS(7)},
    {GEX_POS(7), GEX_POS(7)},
    {GEX_POS(31), GEX_POS(7)},
    {GEX_POS(24), GEX_POS(7)},
    {GEX_POS(24), GEX_POS(31)},
    {GEX_POS(24), GEX_POS(24)}
}; /* 0x79C84 */
int aSideIn90Steps[8][5] = {
    {0, 0, 0, GEX_POS(6), GEX_POS(39)},
    {0, 0, 0, GEX_POS(-6), GEX_POS(-39)},
    {GEX_POS(4), GEX_POS(4), GEX_POS(7), GEX_POS(8), GEX_POS(1)},
    {GEX_POS(-4), GEX_POS(-4), GEX_POS(-7), GEX_POS(-8), GEX_POS(-1)},
    {0},
    {0},
    {0, GEX_POS(12), GEX_POS(12), GEX_POS(12), 0},
    {0, GEX_POS(-12), GEX_POS(-12), GEX_POS(-12), 0}
}; /* 0x79D04 */
XYPair aSideIn90Rows[16] = {
    {0, 3},
    {4, 7},
    {2},
    {6, 4},
    {1, 2},
    {5, 6},
    {3, 1},
    {7, 5},
    {1, 3},
    {6, 5},
    {2, 1},
    {6, 4},
    {0, 2},
    {7, 4},
    {3},
    {5, 7}
}; /* 0x79DA4 */
int aSideIn90Orient[16] = {2, 3, 4, 5, 6, 7, 0, 1, 14, 15, 8, 9, 10, 11, 12, 13}; /* 0x79E24 */
int aSideOut90Steps[8][5] = {
    {GEX_POS(8), GEX_POS(14), GEX_POS(1), 0, 0},
    {GEX_POS(-8), GEX_POS(-14), GEX_POS(-1), 0, 0},
    {0, 0, GEX_POS(2), GEX_POS(13), GEX_POS(3)},
    {0, 0, GEX_POS(-2), GEX_POS(-13), GEX_POS(-3)},
    {0},
    {0},
    {0, GEX_POS(12), GEX_POS(12), GEX_POS(12), 0},
    {0, GEX_POS(-12), GEX_POS(-12), GEX_POS(-12), 0}
}; /* 0x79E64 */
XYPair aSideOut90Rows[16] = {
    {3, 1},
    {4, 7},
    {0, 3},
    {6, 4},
    {2},
    {5, 6},
    {1, 2},
    {7, 5},
    {2, 1},
    {6, 5},
    {0, 2},
    {6, 4},
    {3},
    {7, 4},
    {1, 3},
    {5, 7}
}; /* 0x79F04 */
int aSideOut90Orient[16] = {6, 7, 0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 8, 9}; /* 0x79F84 */
int aSideGetupX[6] = {0, 0, 0, 0, GEX_POS(16), GEX_POS(-11)}; /* 0x79FC4 */
int aSideGetupY[6] = {GEX_POS(-11), GEX_POS(-11), GEX_POS(-3), 0, 0, 0};
XYPair aSideStepDir[16] = {
    {0, -1},
    {0},
    {1},
    {0},
    {0, 1},
    {0},
    {-1},
    {0},
    {0, -1},
    {0},
    {1},
    {0},
    {0, 1},
    {0},
    {-1}
}; /* 0x79FEC */
int aSideWallDir[16] = {
    DIR_LEFT, DIR_UP_LEFT, DIR_UP, DIR_UP_RIGHT, DIR_RIGHT, DIR_DOWN_RIGHT, DIR_DOWN, DIR_DOWN_LEFT, DIR_RIGHT,
    DIR_DOWN_RIGHT, DIR_DOWN, DIR_DOWN_LEFT, DIR_LEFT, DIR_UP_LEFT, DIR_UP, DIR_UP_RIGHT
}; /* 0x7A06C */
FaceNudge aFaceSpinNudge[4] = {
    {0, -TILE_SIZE, 0, GEX_POS(4)},
    {TILE_SIZE, 0, GEX_POS(-4)},
    {0, TILE_SIZE, 0, GEX_POS(-4)},
    {-TILE_SIZE, 0, GEX_POS(4)}
}; /* 0x7A0B0 */
SideJumpDef aSideJump[16] = {
    {LEAP_UP | SIDE_RIGHT},
    {SIDE_RIGHT | SIDE_BOTTOM, DEGREES(-45)},
    {SIDE_BOTTOM, DEGREES(-90), 1},
    {SIDE_LEFT | SIDE_BOTTOM, DEGREES(225)},
    {LEAP_UP | SIDE_LEFT, DEGREES(-180)},
    {LEAP_UP | SIDE_LEFT | SIDE_TOP, DEGREES(135)},
    {LEAP_UP | SIDE_TOP, DEGREES(90), 1},
    {LEAP_UP | SIDE_RIGHT | SIDE_TOP, DEGREES(45)},
    {LEAP_UP | SIDE_LEFT},
    {LEAP_UP | SIDE_LEFT | SIDE_TOP, DEGREES(-45)},
    {LEAP_UP | SIDE_TOP, DEGREES(-90), 1},
    {LEAP_UP | SIDE_RIGHT | SIDE_TOP, DEGREES(-135)},
    {LEAP_UP | SIDE_RIGHT, DEGREES(180)},
    {SIDE_RIGHT | SIDE_BOTTOM, DEGREES(-225)},
    {SIDE_BOTTOM, DEGREES(90), 1},
    {SIDE_LEFT | SIDE_BOTTOM, DEGREES(45)}
}; /* 0x7A0F0 */
int aRezPortalScale[14] = {
    FIXED(1), FIXED(1 + 1 / 256.0), FIXED(1 + 1 / 128.0), FIXED(1 + 1 / 64.0), FIXED(1 + 1 / 32.0), FIXED(1.0625), FIXED(1.125), FIXED(1.25), FIXED(1.5), FIXED(2),
    FIXED(4), FIXED(8), FIXED(16), 0
}; /* 0x7A1B0 */
byte abRemoteBit[8] = {16, 32, 64, 0, 0, 0, 0, 0}; /* 0x7A1E8 */
int aRezInPortalScale[13] = {
    FIXED(1), FIXED(1 + 1 / 256.0), FIXED(1 + 1 / 128.0), FIXED(1 + 1 / 64.0), FIXED(1 + 1 / 32.0), FIXED(1.0625), FIXED(1.125), FIXED(1.25), FIXED(1.5), FIXED(2),
    FIXED(4), FIXED(8), FIXED(16)
};
TubeMove aTubeMove[4] = {
    {GEX_POS(-16), 0, FIXED(0.5), FIXED(0.5), GEX_ANGLE(90)},
    {GEX_POS(16), 0, FIXED(0.5), FIXED(0.5), GEX_ANGLE(270)},
    {0, GEX_POS(-16), FIXED(0.5), FIXED(0.5), GEX_ANGLE(180)},
    {0, GEX_POS(16), FIXED(0.5), FIXED(0.5)}
}; /* 0x7A220 */
int aiRandomVoiceSituation[7] = {85, 71, 24, 20, 12, 80, 18}; /* 0x7A274 */
SwirlFit aSwirlFit[5] = {
    {FIXED(0.75), FIXED(0.75), 0, GEX_POS(28)},
    {FIXED(0.75), FIXED(0.375), 0, GEX_POS(24)},
    {FIXED(0.4375), FIXED(0.75)},
    {FIXED(0.75), FIXED(0.75)},
    {FIXED(0.75), FIXED(0.75), 0, GEX_POS(40)}
}; /* 0x7A290 */
PowerUpAnimStep aPowerUpAnim[18] = {
    {0, FIXED(0.125)},
    {1, FIXED(0.25)},
    {2, FIXED(0.375)},
    {3, FIXED(0.5)},
    {4, FIXED(1)},
    {3, FIXED(1.125)},
    {2, FIXED(1.25)},
    {1, FIXED(1.375)},
    {0, FIXED(1.5) | PAS_SWITCH_ON},
    {1, FIXED(1.375)},
    {2, FIXED(1.25)},
    {3, FIXED(1.125)},
    {4, FIXED(1)},
    {3, FIXED(0.5)},
    {2, FIXED(0.375)},
    {1, FIXED(0.25)},
    {0, FIXED(0.125)},
    {-1}
}; /* 0x7A2E0 */
HsvShift aPowerUpSphereColour[10] = {
    {10},
    {-20, -65},
    {80},
    {-10},
    {110},
    {-20},
    {-81, -10},
    {170},
    {-145, -10},
    {150}
}; /* 0x7A370 */
int aiCircleOffsets[33] = {
    GEX_POS(1), GEX_POS(1), GEX_POS(1), GEX_POS(1), 0, GEX_POS(1), 0, GEX_POS(1), GEX_POS(-1), GEX_POS(1),
    GEX_POS(-1), GEX_POS(1), GEX_POS(-1), 0, GEX_POS(-1), 0, GEX_POS(-1), GEX_POS(-1), GEX_POS(-1), GEX_POS(-1), 0,
    GEX_POS(-1), 0, GEX_POS(-1), GEX_POS(1), GEX_POS(-1), GEX_POS(1), GEX_POS(-1), GEX_POS(1), 0, GEX_POS(1), 0,
    INT_MIN
}; /* 0x7A3E8 */
uint uSphereBackPixc = PIXC_GLOW_HALF;
uint auFlashPixc[4] = {0x00000000, 0x00000000, 0x1e811e00, 0x1e811e00}; /* 0x7A4B0 */
int bGhostsKeepPose = 1;
uint uSphereFrontPixc = PIXC_GLOW_HALF;
int nBubbleSpeedMin = 2; /* 0x7A554 */
int nBubbleSpeedRange = 1;
int nBubbleSpeedMinFast = 2; /* 0x7A560 */
int nBubbleSpeedRangeFast = 4; /* 0x7A55C */
int iBubbleFrame = 3; /* 0x7A564 */
uint uBubblePixc = 0xf800c80; /* 0x7A568 */
int bScriptNoCrawl; /* 0x7302C */
int iScriptVar1; /* 0x73030 */
int iScriptVar2; /* 0x73034 */
int iScriptVar3; /* 0x73038 */
int iScriptVar4; /* 0x7303C */
uint uRemotePieces; /* 0x73040 */
ObjectFunc *apfnScriptDoits[4] = {
    ScriptObjDoit,
    PowerUpDoit,
    PlatformDoit,
    ScriptPathObjDoit
}; /* 0x73044 */
ObjectClidFunc *apfnScriptClids[4] = {
    ScriptObjClid,
    PowerUpClid,
    PlatformClid,
    ScriptPlatformClid
}; /* 0x73054 */
ObjectFunc *apfnScriptDraws[4] = {
    ScriptObjDraw,
    GOB_DrawWithParentOffset,
    BurningObjDraw,
    NULL
}; /* 0x73064 */
ObjectPairFunc *apfnScriptClidChecks[4] = {
    CLD_CheckCollisionNormal,
    CLD_CheckCollisionAngle,
    CLD_CheckCollisionFunkyAngle,
    NULL
}; /* 0x73088 */
ScriptFunc *apfnScriptFuncs[86] = {
    SCRIPT_CheckTileAtPos,
    SCRIPT_MoveToHotSpot,
    SCRIPT_SetLoadObject,
    SCRIPT_GetFieldFromParent,
    SCRIPT_LookupObjectData,
    SCRIPT_InitObject,
    SCRIPT_RemoveObject,
    SCRIPT_MoveToParentHotSpot,
    SCRIPT_TrackGXPositionX,
    SCRIPT_Random,
    SCRIPT_TrackGXPositionY,
    SCRIPT_CopyFieldToChildren,
    SCRIPT_LinkObject,
    SCRIPT_CopyFieldToRoot,
    SCRIPT_CopyFieldToParent,
    SCRIPT_UnlinkObject,
    SCRIPT_RezOut,
    SCRIPT_SetDoitRoutine,
    SCRIPT_SetClidRoutine,
    SCRIPT_SwitchBlocks,
    SCRIPT_TrackGXDiag,
    SCRIPT_SetDisplayPriority,
    SCRIPT_SetDrawRoutine,
    SCRIPT_SetCollisionType,
    SCRIPT_GetXDir,
    SCRIPT_GetCLIDObjType,
    SCRIPT_GetCLIDObjField,
    SCRIPT_DisplayBehindParent,
    SCRIPT_PrintWorkRegister,
    SCRIPT_AddVisualScore,
    SCRIPT_InitPath,
    SCRIPT_RezIn,
    SCRIPT_SetCLIDCheckRoutine,
    SCRIPT_SnapToContour,
    SCRIPT_SubFields,
    SCRIPT_TurtleHeadAttack,
    SCRIPT_BreakTiles,
    SCRIPT_AdjustPlut,
    SCRIPT_ShiftRight,
    SCRIPT_GetTileAttribute,
    SCRIPT_GetLevelStatus,
    SCRIPT_MakeSplash,
    SCRIPT_PlaySound,
    SCRIPT_PlaySoundWithVolume,
    SCRIPT_PlaySoundNoPosition,
    SCRIPT_AddScoreFromTable,
    SCRIPT_LinkObject2,
    SCRIPT_DrawObject,
    SCRIPT_WhackWhack,
    SCRIPT_ModWorkField,
    SCRIPT_AddWorkField,
    SCRIPT_SubWorkField,
    SCRIPT_GetObjectLoadData,
    SCRIPT_AddVoiceEntries,
    SCRIPT_PlayVoice,
    SCRIPT_ForceVoiceSituation,
    SCRIPT_ForcedVoiceSituationReady,
    SCRIPT_VoiceFinished,
    SCRIPT_PlayVoiceIfGexSeesMe,
    SCRIPT_ClearMidPoint,
    SCRIPT_UnforceVoiceSituation,
    SCRIPT_AdjustScreenPalette,
    SCRIPT_GetGlobalArrayValue,
    SCRIPT_SetFrameGroup,
    SCRIPT_SetFrameIndex,
    SCRIPT_SetLinkField,
    SCRIPT_GetLinkField,
    SCRIPT_PutLinkField,
    SCRIPT_PrintWithFont,
    SCRIPT_KillPlayer,
    SCRIPT_CollectAnItem,
    SCRIPT_ClearController,
    SCRIPT_PrintNumWithFont,
    SCRIPT_GetRemoteStatus,
    SCRIPT_CelToQuad,
    SCRIPT_GetParentGroup,
    SCRIPT_GetParentIndex,
    SCRIPT_CheckContour,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented,
    SCRIPT_notImplemented
}; /* 0x73094 */
int iMinLandingDist = GEX_POS(-16); /* 0x74B40 */
int nRemoteFrameTicks = 2; /* 0x7AB2C */
int nVideoTapeFrameTicks = 3; /* 0x7AB30 */
int nRemoteSparkTicks = 3;
int nRemoteSparkSpread = 6; /* 0x7AB38 */
int iRemoteSparkXVel = GEX_POS(3);
int iRemoteSparkYVel = GEX_POS(3);
int aiCameraFlashScales[7] = {FIXED(1), FIXED(2), FIXED(8), FIXED(32), CFS_TO_WHITE, CFS_FROM_WHITE, CFS_END}; /* 0x7AB60 */
int nCameraDoorFrameTicks = 3; /* 0x7AB7C */
byte abRemoteKindBit[3] = {1, 2, 4}; /* 0x7AB80 */
IntPoint aBreakCornerOffset[12] = {
    {0},
    {-TILE_SIZE},
    {-2 * TILE_SIZE},
    {0, -TILE_SIZE},
    {-2 * TILE_SIZE, -TILE_SIZE},
    {0, -2 * TILE_SIZE},
    {-TILE_SIZE, -2 * TILE_SIZE},
    {-2 * TILE_SIZE, -2 * TILE_SIZE},
    {-TILE_SIZE, -TILE_SIZE},
    {-TILE_SIZE, -TILE_SIZE},
    {-TILE_SIZE, -TILE_SIZE},
    {-TILE_SIZE, -TILE_SIZE}
}; /* 0x7CA88 */
int aiBreakPieceXVel[9] = {
    GEX_POS(-4), 0, GEX_POS(4), GEX_POS(-6), GEX_POS(2), GEX_POS(5), GEX_POS(-8), GEX_POS(-1), GEX_POS(7)
}; /* 0x7CAE8 */
int aiBreakPieceYVel[9] = {
    GEX_POS(-8), GEX_POS(-9), GEX_POS(-7), GEX_POS(-5), GEX_POS(-6), GEX_POS(-5), GEX_POS(-2), GEX_POS(-3),
    GEX_POS(-4)
}; /* 0x7CB0C */
int iBreakPieceYAccl = GEX_POS(1); /* 0x7CB30 */
int iBreakPieceWork0 = 3; /* 0x7CB34 */
int nBumperFlashFrames = 3; /* 0x7C058 */
IntPoint aBumperTileOffset[16] = {
    {0},
    {0, TILE_SIZE},
    {0, 2 * TILE_SIZE},
    {0, -TILE_SIZE},
    {0},
    {0, TILE_SIZE},
    {0, 2 * TILE_SIZE},
    {0, -TILE_SIZE},
    {0},
    {TILE_SIZE},
    {2 * TILE_SIZE},
    {-TILE_SIZE},
    {0},
    {TILE_SIZE},
    {2 * TILE_SIZE},
    {-TILE_SIZE}
}; /* 0x7C05C */
int aiBumperSwapCount[24] = {4, 4, 2, 2, 4, 4, 4, 4, 1, 1, 3, 3, 3, 3, 1, 1, 4, 4, 4, 4, 2, 2, 4, 4}; /* 0x7C0DC */
IntPoint aBumperOtherHalf[3] = {
    {TILE_SIZE},
    {-TILE_SIZE},
    {0, TILE_SIZE}
}; /* 0x7C13C */
GXObject *pHudObject; /* 0x7ABFC */
int iBonusCountdownClock; /* 0x7AC04 */
int nBonusScore; /* 0x7AC08 */
int iBonusState; /* 0x7AC0C */
int nBonusGoal; /* 0x7AC10 */
uint auBreathIconPixc[17] = {
    0x1f801c80, 0x9bc09ac1, 0x97c096c1, 0x93c092c1, 0x8fc08ec1, 0x8bc08ac1, 0x87c086c1, 0x83c082c1, 0x1f001c00,
    0x83c082c1, 0x87c086c1, 0x8bc08ac1, 0x8fc08ec1, 0x93c092c1, 0x97c096c1, 0x9bc09ac1
}; /* 0x7AC28 */
uint auScorePopupPixc[23] = {
    0x1f001f00, 0x1f001f00, 0x1f001f00, 0x1f001f00, 0x80c080c0, 0x84c084c0, 0x88c088c0, 0x90c090c0, 0x98c098c0,
    0x93c093c0, 0x97c097c0, 0x9bc09bc0, 0x1f801f80, 0x1b801b80, 0x17801780, 0x13801380, 0x18801880, 0x10801080,
    0x08800880, 0x04800480, 0x00800080, 0x9f009f00
}; /* 0x7AC70 */
char szFormatNumber[4] = "%ld";
E_POWERUP iPowerUp = PU_ICE_BREATH; /* 0x7A688 */
E_POWERUP aiStoredPowerUp[3] = {
    PU_ELECTRIC_BREATH,
    PU_DRAGONFLY,
    PU_FIRE_BREATH
}; /* 0x7A68C */
int iPawTrailStep = GEX_POS(12);
int iPawTrailSideOffset = GEX_POS(8);
int iPawTrailScale = FIXED(1);
int nPawTrailStepFrames; /* 0x7A6E8 */
uint auPawTrailPixc[9] = {
    0x1f811f81, 0x1b811b81, 0x17811781, 0x13811b81, 0x0f810f81, 0x0b810b81, 0x07810781, 0x03810381, 0x00810081
}; /* 0x7A784 */
int bPauseScreenFirstFrame = 1; /* 0x7A7A8 */
int bPauseScreenExit; /* 0x7A7AC */
/* Which types a type of object is tested with: bit = type */
#define CLD_BIT(cldType) (1 << CLD_TYPE(cldType))
uint aCldClassMask[12] = {
    /* off */ 0,
    /* type 1 */ CLD_BIT(OB_CLDTYPE(1)) | CLD_BIT(OB_CLD_PLAYER) | CLD_BIT(OB_CLD_BREATH),
    /* OB_CLD_PLAYER */ CLD_BIT(OB_CLDTYPE(1)) | CLD_BIT(OB_CLD_PLATFORM) | CLD_BIT(OB_CLD_HAZARD) | CLD_BIT(OB_CLD_TOUCH6) | CLD_BIT(OB_CLD_PICKUP) | CLD_BIT(OB_CLD_TOUCH9) | CLD_BIT(OB_CLD_OBJECT),
    /* OB_CLD_PLATFORM */ CLD_BIT(OB_CLD_PLAYER) | CLD_BIT(OB_CLD_OBJECT_PLAT),
    /* OB_CLD_HAZARD */ CLD_BIT(OB_CLD_PLAYER),
    /* OB_CLD_BREATH */ CLD_BIT(OB_CLDTYPE(1)) | CLD_BIT(OB_CLD_OBJECT) | CLD_BIT(OB_CLD_OBJECT_PLAT),
    /* OB_CLD_TOUCH6 */ CLD_BIT(OB_CLD_PLAYER),
    /* type 7 */ 0,
    /* OB_CLD_PICKUP */ CLD_BIT(OB_CLDTYPE(1)) | CLD_BIT(OB_CLD_PLAYER) | CLD_BIT(OB_CLD_OBJECT),
    /* OB_CLD_TOUCH9 */ CLD_BIT(OB_CLD_PLAYER),
    /* OB_CLD_OBJECT */ CLD_BIT(OB_CLD_PLAYER) | CLD_BIT(OB_CLD_BREATH),
    /* OB_CLD_OBJECT_PLAT */ CLD_BIT(OB_CLD_PLAYER) | CLD_BIT(OB_CLD_PLATFORM) | CLD_BIT(OB_CLD_BREATH)
}; /* 0x771C8 */
char szErrOutOfCollisionObjects[26] = "Out of Collision Objects\n";
int aiTallyMusicByWorld[10] = {0, 126, 127, 128, 129, 131, 130, 0, 0, 0}; /* 0x72F78 */
int aiGameOverMusicByWorld[10] = {0, 117, 118, 119, 120, 122, 121, 0, 0, 0};
int aiDemoFile[4] = {4, 5, 6, 116}; /* 0x72FC0 */
int aiBossTallyVoice[4] = {116, 117, 118, 0};
int aiTallyVoiceByWorld[10] = {0, 111, 115, 114, 112, 112, 113, 0, 0, 0};
int aiBossTallyIdleAnims[4] = {22, 23, 24, 0};
int aiTallyIdleAnimsByWorld[9] = {0, 20, 34, 33, 35, 35, 21, 0, 0}; /* 0x73008 */
char szFmtLoadStatus[4] = "%s\n";
int nVoiceCooldownReset = 150; /* 0x773EC */
ushort apVoiceSituationClips_0[5] = {49, 50, 51, 52, 0}; /* 0x7740C */
ushort apVoiceSituationClips_1[5] = {53, 55, 56, 57, 0}; /* 0x77418 */
ushort apVoiceSituationClips_2[3] = {59, 62, 0}; /* 0x77424 */
ushort apVoiceSituationClips_3[5] = {70, 71, 73, 76, 0}; /* 0x7742C */
ushort apVoiceSituationClips_4[5] = {77, 81, 83, 85, 0}; /* 0x77438 */
ushort apVoiceSituationClips_5[5] = {93, 94, 95, 96, 0}; /* 0x77444 */
ushort apVoiceSituationClips_6[8] = {100, 101, 102, 103, 104, 105, 106, 0}; /* 0x77450 */
ushort apVoiceSituationClips_7[3] = {109, 110, 0}; /* 0x77460 */
ushort apVoiceSituationClips_8[9] = {115, 116, 117, 118, 119, 120, 122, 123, 0}; /* 0x77468 */
ushort apVoiceSituationClips_9[8] = {124, 125, 126, 128, 129, 130, 131, 0}; /* 0x7747C */
ushort apVoiceSituationClips_10[7] = {133, 133, 133, 133, 133, 133, 0}; /* 0x7748C */
ushort apVoiceSituationClips_11[6] = {134, 134, 134, 134, 134, 0}; /* 0x7749C */
ushort apVoiceSituationClips_12[9] = {135, 135, 135, 135, 135, 135, 135, 135, 0}; /* 0x774A8 */
ushort apVoiceSituationClips_13[1]; /* 0x774BC */
ushort apVoiceSituationClips_14[6] = {139, 140, 141, 142, 143, 0}; /* 0x774C0 */
ushort apVoiceSituationClips_15[8] = {144, 145, 147, 148, 149, 150, 151, 0}; /* 0x774CC */
ushort apVoiceSituationClips_16[4] = {152, 154, 155, 0}; /* 0x774DC */
ushort apVoiceSituationClips_17[1]; /* 0x774E4 */
ushort apVoiceSituationClips_18[6] = {158, 158, 158, 160, 160, 0}; /* 0x774E8 */
ushort apVoiceSituationClips_19[10] = {161, 162, 163, 161, 162, 163, 161, 162, 163, 0}; /* 0x774F4 */
ushort apVoiceSituationClips_20[6] = {164, 165, 166, 167, 168, 0}; /* 0x77508 */
ushort apVoiceSituationClips_21[9] = {169, 170, 171, 172, 173, 174, 175, 176, 0}; /* 0x77514 */
ushort apVoiceSituationClips_22[7] = {178, 179, 178, 179, 178, 179, 0}; /* 0x77528 */
ushort apVoiceSituationClips_23[8] = {180, 180, 180, 180, 180, 180, 180, 0}; /* 0x77538 */
ushort apVoiceSituationClips_24[5] = {181, 183, 184, 185, 0}; /* 0x77548 */
ushort apVoiceSituationClips_25[7] = {187, 188, 189, 190, 191, 192, 0}; /* 0x77554 */
ushort apVoiceSituationClips_26[8] = {193, 194, 195, 196, 197, 198, 199, 0}; /* 0x77564 */
ushort apVoiceSituationClips_27[5] = {200, 201, 202, 203, 0}; /* 0x77574 */
ushort apVoiceSituationClips_28[5] = {204, 205, 206, 208, 0}; /* 0x77580 */
ushort apVoiceSituationClips_29[7] = {209, 210, 211, 213, 214, 216, 0}; /* 0x7758C */
ushort apVoiceSituationClips_30[6] = {218, 219, 220, 221, 222, 0}; /* 0x7759C */
ushort apVoiceSituationClips_31[7] = {223, 224, 226, 227, 228, 229, 0}; /* 0x775A8 */
ushort apVoiceSituationClips_32[10] = {230, 231, 232, 230, 231, 232, 230, 231, 232, 0}; /* 0x775B8 */
ushort apVoiceSituationClips_33[8] = {233, 234, 235, 236, 237, 239, 241, 0}; /* 0x775CC */
ushort apVoiceSituationClips_34[5] = {242, 243, 245, 247, 0}; /* 0x775DC */
ushort apVoiceSituationClips_35[9] = {248, 249, 250, 251, 252, 253, 254, 256, 0}; /* 0x775E8 */
ushort apVoiceSituationClips_36[6] = {257, 258, 261, 262, 263, 0}; /* 0x775FC */
ushort apVoiceSituationClips_37[3] = {267, 273, 0}; /* 0x77608 */
ushort apVoiceSituationClips_84[4] = {266, 268, 274, 0}; /* 0x77610 */
ushort apVoiceSituationClips_38[8] = {275, 276, 277, 278, 279, 280, 281, 0}; /* 0x77618 */
ushort apVoiceSituationClips_39[9] = {282, 283, 284, 285, 286, 287, 288, 289, 0}; /* 0x77628 */
ushort apVoiceSituationClips_40[7] = {290, 291, 292, 290, 291, 292, 0}; /* 0x7763C */
ushort apVoiceSituationClips_41[6] = {294, 296, 297, 298, 299, 0}; /* 0x7764C */
ushort apVoiceSituationClips_42[6] = {300, 301, 302, 303, 304, 0}; /* 0x77658 */
ushort apVoiceSituationClips_43[7] = {305, 306, 307, 308, 309, 264, 0}; /* 0x77664 */
ushort apVoiceSituationClips_44[4] = {311, 312, 314, 0}; /* 0x77674 */
ushort apVoiceSituationClips_85[3] = {315, 316, 0}; /* 0x7767C */
ushort apVoiceSituationClips_45[5] = {318, 319, 320, 322, 0}; /* 0x77684 */
ushort apVoiceSituationClips_46[6] = {323, 324, 325, 326, 327, 0}; /* 0x77690 */
ushort apVoiceSituationClips_47[4] = {328, 329, 330, 0}; /* 0x7769C */
ushort apVoiceSituationClips_48[7] = {331, 331, 331, 331, 331, 331, 0}; /* 0x776A4 */
ushort apVoiceSituationClips_49[6] = {332, 332, 332, 332, 332, 0}; /* 0x776B4 */
ushort apVoiceSituationClips_50[7] = {333, 335, 333, 335, 333, 335, 0}; /* 0x776C0 */
ushort apVoiceSituationClips_51[7] = {334, 334, 334, 334, 334, 334, 0}; /* 0x776D0 */
ushort apVoiceSituationClips_52[7] = {337, 338, 340, 337, 338, 340, 0}; /* 0x776E0 */
ushort apVoiceSituationClips_86[3] = {336, 339, 0}; /* 0x776F0 */
ushort apVoiceSituationClips_53[5] = {342, 343, 344, 345, 0}; /* 0x776F8 */
ushort apVoiceSituationClips_54[7] = {348, 349, 351, 352, 353, 354, 0}; /* 0x77704 */
ushort apVoiceSituationClips_55[4] = {355, 359, 360, 0}; /* 0x77714 */
ushort apVoiceSituationClips_87[4] = {356, 357, 358, 0}; /* 0x7771C */
ushort apVoiceSituationClips_56[10] = {361, 363, 365, 361, 363, 365, 361, 363, 365, 0}; /* 0x77724 */
ushort apVoiceSituationClips_57[10] = {362, 364, 366, 362, 364, 366, 362, 364, 366, 0}; /* 0x77738 */
ushort apVoiceSituationClips_58[6] = {367, 368, 369, 370, 371, 0}; /* 0x7774C */
ushort apVoiceSituationClips_59[6] = {372, 373, 374, 375, 376, 0}; /* 0x77758 */
ushort apVoiceSituationClips_60[1]; /* 0x77764 */
ushort apVoiceSituationClips_61[8] = {378, 378, 378, 378, 378, 378, 378, 0}; /* 0x77768 */
ushort apVoiceSituationClips_62[7] = {379, 380, 381, 379, 380, 381, 0}; /* 0x77778 */
ushort apVoiceSituationClips_63[5] = {383, 384, 386, 387, 0}; /* 0x77788 */
ushort apVoiceSituationClips_64[10] = {388, 389, 390, 388, 389, 390, 388, 389, 390, 0}; /* 0x77794 */
ushort apVoiceSituationClips_65[9] = {391, 392, 391, 392, 391, 392, 391, 392, 0}; /* 0x777A8 */
ushort apVoiceSituationClips_66[9] = {393, 394, 395, 397, 398, 400, 401, 403, 0}; /* 0x777BC */
ushort apVoiceSituationClips_88[3] = {396, 402, 0}; /* 0x777D0 */
ushort apVoiceSituationClips_89[2] = {399, 0}; /* 0x777D8 */
ushort apVoiceSituationClips_67[8] = {404, 405, 406, 407, 408, 409, 410, 0}; /* 0x777DC */
ushort apVoiceSituationClips_68[6] = {411, 412, 413, 414, 415, 0}; /* 0x777EC */
ushort apVoiceSituationClips_69[8] = {416, 417, 418, 419, 421, 422, 423, 0}; /* 0x777F8 */
ushort apVoiceSituationClips_70[5] = {424, 425, 426, 427, 0}; /* 0x77808 */
ushort apVoiceSituationClips_71[5] = {428, 431, 432, 433, 0}; /* 0x77814 */
ushort apVoiceSituationClips_72[6] = {434, 435, 436, 437, 438, 0}; /* 0x77820 */
ushort apVoiceSituationClips_73[7] = {439, 440, 439, 440, 439, 440, 0}; /* 0x7782C */
ushort apVoiceSituationClips_90[5] = {441, 442, 443, 444, 0}; /* 0x7783C */
ushort apVoiceSituationClips_74[9] = {445, 447, 445, 447, 450, 451, 450, 451, 0}; /* 0x77848 */
ushort apVoiceSituationClips_91[7] = {446, 446, 446, 446, 446, 446, 0}; /* 0x7785C */
ushort apVoiceSituationClips_75[6] = {453, 454, 455, 456, 457, 0}; /* 0x7786C */
ushort apVoiceSituationClips_76[6] = {458, 459, 460, 462, 463, 0}; /* 0x77878 */
ushort apVoiceSituationClips_77[6] = {464, 465, 466, 467, 469, 0}; /* 0x77884 */
ushort apVoiceSituationClips_78[7] = {470, 471, 472, 473, 474, 476, 0}; /* 0x77890 */
ushort apVoiceSituationClips_79[8] = {477, 478, 479, 480, 481, 482, 483, 0}; /* 0x778A0 */
ushort apVoiceSituationClips_80[7] = {484, 485, 486, 484, 485, 486, 0}; /* 0x778B0 */
ushort apVoiceSituationClips_81[9] = {488, 489, 490, 491, 488, 489, 490, 491, 0}; /* 0x778C0 */
ushort apVoiceSituationClips_82[7] = {492, 493, 494, 495, 496, 497, 0}; /* 0x778D4 */
ushort apVoiceSituationClips_83[9] = {498, 499, 500, 501, 502, 503, 504, 505, 0}; /* 0x778E4 */
ushort apVoiceSituationClips_92[6] = {506, 507, 508, 509, 510, 0}; /* 0x778F8 */
ushort apVoiceSituationClips_93[4] = {72, 67, 65, 0}; /* 0x77904 */
ushort apVoiceSituationClips_94[3] = {267, 268, 0}; /* 0x7790C */
ushort apVoiceSituationClips_95[2] = {114, 0}; /* 0x77914 */
ushort apVoiceSituationClips_96[3] = {90, 357, 0}; /* 0x77918 */
ushort apVoiceSituationClips_97[3] = {359, 72, 0}; /* 0x77920 */
ushort apVoiceSituationClips_98[3] = {400, 358, 0}; /* 0x77928 */
ushort apVoiceSituationClips_99[5] = {254, 511, 107, 172, 0}; /* 0x77930 */
ushort apVoiceSituationClips_100[3] = {61, 98, 0}; /* 0x7793C */
ushort apVoiceSituationClips_101[3] = {74, 162, 0}; /* 0x77944 */
ushort apVoiceSituationClips_102[3] = {89, 88, 0}; /* 0x7794C */
ushort apVoiceSituationClips_103[3] = {54, 92, 0}; /* 0x77954 */
ushort apVoiceSituationClips_104[6] = {157, 245, 234, 63, 243, 0}; /* 0x7795C */
ushort apVoiceSituationClips_105[2] = {512, 0}; /* 0x77968 */
ushort apVoiceSituationClips_106[2] = {78, 0}; /* 0x7796C */
ushort apVoiceSituationClips_107[2] = {91, 0}; /* 0x77970 */
ushort apVoiceSituationClips_108[2] = {84, 0}; /* 0x77974 */
ushort apVoiceSituationClips_114[2] = {513, 0}; /* 0x77978 */
ushort apVoiceSituationClips_115[2] = {514, 0}; /* 0x7797C */
ushort apVoiceSituationClips_116[2] = {515, 0}; /* 0x77980 */
ushort apVoiceSituationClips_109[5] = {114, 403, 371, 174, 0}; /* 0x77984 */
ushort apVoiceSituationClips_110[3] = {162, 341, 0}; /* 0x77990 */
ushort apVoiceSituationClips_111[4] = {396, 371, 162, 0}; /* 0x77998 */
ushort apVoiceSituationClips_112[4] = {400, 160, 109, 0}; /* 0x779A0 */
ushort apVoiceSituationClips_113[5] = {260, 338, 341, 174, 0}; /* 0x779A8 */
ushort *apVoiceSituationClips[119] = {
    NULL,
    apVoiceSituationClips_0,
    apVoiceSituationClips_1,
    apVoiceSituationClips_2,
    apVoiceSituationClips_3,
    apVoiceSituationClips_4,
    apVoiceSituationClips_5,
    apVoiceSituationClips_6,
    apVoiceSituationClips_7,
    apVoiceSituationClips_8,
    apVoiceSituationClips_9,
    apVoiceSituationClips_10,
    apVoiceSituationClips_11,
    apVoiceSituationClips_12,
    NULL,
    apVoiceSituationClips_13,
    apVoiceSituationClips_14,
    apVoiceSituationClips_15,
    apVoiceSituationClips_16,
    apVoiceSituationClips_17,
    apVoiceSituationClips_18,
    apVoiceSituationClips_19,
    apVoiceSituationClips_20,
    apVoiceSituationClips_21,
    apVoiceSituationClips_22,
    apVoiceSituationClips_23,
    apVoiceSituationClips_24,
    apVoiceSituationClips_25,
    apVoiceSituationClips_26,
    apVoiceSituationClips_27,
    apVoiceSituationClips_28,
    apVoiceSituationClips_29,
    apVoiceSituationClips_30,
    apVoiceSituationClips_31,
    apVoiceSituationClips_32,
    apVoiceSituationClips_33,
    apVoiceSituationClips_34,
    apVoiceSituationClips_35,
    apVoiceSituationClips_36,
    apVoiceSituationClips_37,
    apVoiceSituationClips_38,
    apVoiceSituationClips_39,
    apVoiceSituationClips_40,
    apVoiceSituationClips_41,
    apVoiceSituationClips_42,
    apVoiceSituationClips_43,
    apVoiceSituationClips_44,
    apVoiceSituationClips_45,
    apVoiceSituationClips_46,
    apVoiceSituationClips_47,
    apVoiceSituationClips_48,
    apVoiceSituationClips_49,
    apVoiceSituationClips_50,
    apVoiceSituationClips_51,
    apVoiceSituationClips_52,
    apVoiceSituationClips_53,
    apVoiceSituationClips_54,
    apVoiceSituationClips_55,
    apVoiceSituationClips_56,
    apVoiceSituationClips_57,
    apVoiceSituationClips_58,
    apVoiceSituationClips_59,
    apVoiceSituationClips_60,
    apVoiceSituationClips_61,
    apVoiceSituationClips_62,
    apVoiceSituationClips_63,
    apVoiceSituationClips_64,
    apVoiceSituationClips_65,
    apVoiceSituationClips_66,
    apVoiceSituationClips_67,
    apVoiceSituationClips_68,
    apVoiceSituationClips_69,
    apVoiceSituationClips_70,
    apVoiceSituationClips_71,
    apVoiceSituationClips_72,
    apVoiceSituationClips_73,
    apVoiceSituationClips_74,
    apVoiceSituationClips_75,
    apVoiceSituationClips_76,
    apVoiceSituationClips_77,
    apVoiceSituationClips_78,
    apVoiceSituationClips_79,
    apVoiceSituationClips_80,
    apVoiceSituationClips_81,
    apVoiceSituationClips_82,
    apVoiceSituationClips_83,
    apVoiceSituationClips_84,
    apVoiceSituationClips_85,
    apVoiceSituationClips_86,
    apVoiceSituationClips_87,
    apVoiceSituationClips_88,
    apVoiceSituationClips_89,
    apVoiceSituationClips_90,
    apVoiceSituationClips_91,
    apVoiceSituationClips_92,
    apVoiceSituationClips_93,
    apVoiceSituationClips_94,
    apVoiceSituationClips_95,
    apVoiceSituationClips_96,
    apVoiceSituationClips_97,
    apVoiceSituationClips_98,
    apVoiceSituationClips_99,
    apVoiceSituationClips_100,
    apVoiceSituationClips_101,
    apVoiceSituationClips_102,
    apVoiceSituationClips_103,
    apVoiceSituationClips_104,
    apVoiceSituationClips_105,
    apVoiceSituationClips_106,
    apVoiceSituationClips_107,
    apVoiceSituationClips_108,
    apVoiceSituationClips_109,
    apVoiceSituationClips_110,
    apVoiceSituationClips_111,
    apVoiceSituationClips_112,
    apVoiceSituationClips_113,
    apVoiceSituationClips_114,
    apVoiceSituationClips_115,
    apVoiceSituationClips_116
}; /* 0x779B4 */
byte abPadMap[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}; /* 0x72EA4 */
LevelSelectEntry aLevelSelectPlanetX[11] = {
    {"scifi1", 29},
    {"scifi2", 30},
    {"scifi3", 31},
    {"scifi4", 32},
    {"bonus7", 63},
    {"mainmap5 (scifi)", 54},
    {"sl67", 137},
    {"sl68", 138},
    {"sl69", 139},
    {"sl71", 141}
}; /* 0x73320 */
/* In the original the levels of the Planet X, bonus6 and bonus7 all lead to grave4 */
LevelSelectEntry aLevelSelectMain[71] = {
    {"grave1", 1},
    {"grave2", 2},
    {"grave3", 3},
    {"grave4", 4},
    {"grave5", 5},
    {"grave6", 6},
    {"grave7 (boss)", 7},
    {"cartoon1", 8},
    {"cartoon2", 9},
    {"cartoon3", 10},
    {"cartoon4", 11},
    {"cartoon5", 12},
    {"cartoon6", 13},
    {"cartoon7 (boss)", 14},
    {"jungle1", 15},
    {"jungle2", 16},
    {"jungle3", 17},
    {"jungle4", 18},
    {"jungle5", 19},
    {"jungle6", 20},
    {"jungle7 (boss)", 21},
    {"rez1", 22},
    {"rez2", 23},
    {"rez3", 24},
    {"rez4", 25},
    {"rez5", 26},
    {"rez6", 27},
    {"rez7 (boss)", 28},
    {"scifi1", 29},
    {"scifi2", 30},
    {"scifi3", 31},
    {"scifi4", 32},
    {"scifi5", 33},
    {"scifi6", 34},
    {"scifi7 (boss)", 35},
    {"kungfu1", 36},
    {"kungfu2", 37},
    {"kungfu3", 38},
    {"kungfu4", 39},
    {"kungfu5", 40},
    {"kungfu6", 41},
    {"kungfu7 (boss)", 42},
    {"secret1", 43},
    {"secret2", 44},
    {"secret3", 45},
    {"secret4", 46},
    {"secret5", 47},
    {"secret6", 48},
    {"secret7", 49},
    {"mainmap1 (grave)", 50},
    {"mainmap2 (cartoon)", 51},
    {"mainmap3 (jungle)", 52},
    {"mainmap4 (rez)", 53},
    {"mainmap5 (scifi)", 54},
    {"mainmap6 (kungfu)", 55},
    {"mainmap7 (main dome)", 56},
    {"bonus1 (jungle)", 57},
    {"bonus2 (grave)", 58},
    {"bonus3 (rez)", 59},
    {"bonus4 (kungfu)", 60},
    {"bonus5 (cartoon)", 61},
    {"bonus6", 62},
    {"bonus7", 63},
    {"glue1 (Title)", 64},
    {"glue2 (Win)", 65},
    {"glue3 (Options)", 66},
    {"glue4 (Game Over)", 67},
    {"glue5 (Start Game)", 68},
    {"glue6 (reward)", 69},
    {"glue7 (credits)", 70}
}; /* 0x73378 */
LevelSelectEntry *apLevelSelectLists[2] = {
    aLevelSelectMain,
    aLevelSelectPlanetX
}; /* 0x735B8 */
int aiSinQuarter[65] = {
    0, 1608, 3215, 4821, 6423, 8022, 9616, 11204, 12785, 14359, 15923, 17479, 19024, 20557, 22078, 23586, 25079,
    26557, 28020, 29465, 30893, 32302, 33692, 35061, 36409, 37736, 39039, 40319, 41575, 42806, 44011, 45189, 46340,
    47464, 48558, 49624, 50660, 51665, 52639, 53581, 54491, 55368, 56212, 57022, 57797, 58538, 59243, 59913, 60547,
    61144, 61705, 62228, 62714, 63162, 63571, 63943, 64276, 64571, 64826, 65043, 65220, 65358, 65457, 65516, 65536
}; /* 0x7720C */
int iAirMaxXVel = GEX_POS(5); /* 0x78070 */
int iRunAirMaxXVel = GEX_POS(8); /* 0x78074 */
int bBouncePowerUp = 1; /* 0x7837C */
int nPowerUpAnimStepTicks = 1;
E_POWERUP iBreathPowerUp = PU_NONE; /* 0x78398 */
int aiSurfaceDirections[4] = {ORIENT_FLIPPED | ORIENT(0), LOOKS_LEFT, LOOKS_RIGHT, ORIENT_FLIPPED | ORIENT(270)}; /* 0x79424 */
int iBubbleYAccl = GEX_POS(0.0625);
int iBubbleRiseSpeed = GEX_POS(-2); /* 0x79440 */
int iBubbleXFriction = GEX_POS(0.125);
int iBubbleDriftSpeed = GEX_POS(2);
int nBubbleDriftRange = 8;
int nBubbleDriftMin = 4;
IntPoint aFacingTileOffset[16] = {
    {GEX_POS(4)},
    {0},
    {0, GEX_POS(4)},
    {0},
    {GEX_POS(-4)},
    {0},
    {0},
    {0},
    {GEX_POS(-4)},
    {0},
    {0},
    {0},
    {GEX_POS(4)},
    {0},
    {0, GEX_POS(4)}
}; /* 0x79464 */
uint auCrushSides[16] = {
    SIDE_RIGHT, SIDE_RIGHT | SIDE_BOTTOM, SIDE_BOTTOM, SIDE_LEFT | SIDE_BOTTOM, SIDE_LEFT, SIDE_LEFT | SIDE_TOP,
    SIDE_TOP, SIDE_RIGHT | SIDE_TOP, SIDE_LEFT, SIDE_LEFT | SIDE_TOP, SIDE_TOP, SIDE_RIGHT | SIDE_TOP, SIDE_RIGHT,
    SIDE_RIGHT | SIDE_BOTTOM, SIDE_BOTTOM, SIDE_LEFT | SIDE_BOTTOM
}; /* 0x794E8 */
/* The 8 directions, clockwise from up. Index: angle in steps of 45 degrees */
const Direction aDirections[8] = {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
CrawlProbe aCrawlProbes[16] = {
    {0, GEX_POS(-24), TIL_WALL},
    {GEX_POS(24), GEX_POS(-24), TIL_WALL | TIL_CEIL_SOLID_TL},
    {GEX_POS(24), 0, TIL_WALL},
    {GEX_POS(24), GEX_POS(24), TIL_WALL | TIL_CEIL_SOLID_TR},
    {0, GEX_POS(24), TIL_WALL},
    {GEX_POS(-24), GEX_POS(24), TIL_WALL | TIL_SLOPE_UP_R},
    {GEX_POS(-24), 0, TIL_WALL},
    {GEX_POS(-24), GEX_POS(-24), TIL_WALL | TIL_SLOPE_UP_L},
    {0, GEX_POS(-24), TIL_WALL},
    {GEX_POS(24), GEX_POS(-24), TIL_WALL | TIL_SLOPE_UP_R},
    {GEX_POS(24), 0, TIL_WALL},
    {GEX_POS(24), GEX_POS(24), TIL_WALL | TIL_SLOPE_UP_L},
    {0, GEX_POS(24), TIL_WALL},
    {GEX_POS(-24), GEX_POS(24), TIL_WALL | TIL_CEIL_SOLID_TL},
    {GEX_POS(-24), 0, TIL_WALL},
    {GEX_POS(-24), GEX_POS(-24), TIL_WALL | TIL_CEIL_SOLID_TR}
}; /* 0x79528 */
ProjectileAim aSideTongueAim[16] = {
    {0, FIXED(-1), GEX_ANGLE(90)},
    {FIXED(1), FIXED(-1), GEX_ANGLE(135)},
    {FIXED(1), 0, GEX_ANGLE(180)},
    {FIXED(1), FIXED(1), GEX_ANGLE(225)},
    {0, FIXED(1), GEX_ANGLE(270)},
    {FIXED(-1), FIXED(1), GEX_ANGLE(315)},
    {FIXED(-1)},
    {FIXED(-1), FIXED(-1), GEX_ANGLE(45)},
    {0, FIXED(-1), GEX_ANGLE(90)},
    {FIXED(1), FIXED(-1), GEX_ANGLE(135)},
    {FIXED(1), 0, GEX_ANGLE(180)},
    {FIXED(1), FIXED(1), GEX_ANGLE(225)},
    {0, FIXED(1), GEX_ANGLE(270)},
    {FIXED(-1), FIXED(1), GEX_ANGLE(315)},
    {FIXED(-1)},
    {FIXED(-1), FIXED(-1), GEX_ANGLE(45)}
}; /* 0x795E8 */
ProjectileAim aSideTongue90Aim[16] = {
    {FIXED(1), 0, GEX_ANGLE(180)},
    {FIXED(1), FIXED(1), GEX_ANGLE(225)},
    {0, FIXED(1), GEX_ANGLE(270)},
    {FIXED(-1), FIXED(1), GEX_ANGLE(315)},
    {FIXED(-1), 0, GEX_ANGLE(360)},
    {FIXED(-1), FIXED(-1), GEX_ANGLE(405)},
    {0, FIXED(-1), GEX_ANGLE(90)},
    {FIXED(1), FIXED(-1), GEX_ANGLE(135)},
    {FIXED(-1)},
    {FIXED(-1), FIXED(-1), GEX_ANGLE(45)},
    {0, FIXED(-1), GEX_ANGLE(90)},
    {FIXED(1), FIXED(-1), GEX_ANGLE(135)},
    {FIXED(1), 0, GEX_ANGLE(180)},
    {FIXED(1), FIXED(1), GEX_ANGLE(225)},
    {0, FIXED(1), GEX_ANGLE(-90)},
    {FIXED(-1), FIXED(1), GEX_ANGLE(-45)}
}; /* 0x796A8 */
XYPair aFaceTongueAim[4] = {
    {0, FIXED(-1)},
    {FIXED(1)},
    {0, FIXED(1)},
    {FIXED(-1)}
}; /* 0x79768 */
int aBreathSpeed[4] = {FIXED8(FIXED(10)), FIXED8(FIXED(12)), FIXED8(FIXED(8)), FIXED8(FIXED(11))}; /* 0x79788 */
int aBreathObjectType[4] = {OBT_FIRE_BREATH, OBT_ELECTRIC_BREATH, OBT_ICE_BREATH, OBT_BREATH_4}; /* 0x79798 */
int aBreathSound[4] = {111, 113, 112, 338}; /* 0x797A8 */
int aBreathSpread[3] = {0, GEX_ANGLE(22.5), GEX_ANGLE(337.5)}; /* 0x797B8 */
byte aIdleAnimParts[16] = {1, 2, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 16, 18, 19, 0}; /* 0x797CC */
int aTurnFrames[7] = {0, 0, 1, 2, 2, 1, 0}; /* 0x797E4 */
int aiCoarseAngles[16] = {
    GEX_ANGLE(315), GEX_ANGLE(45), GEX_ANGLE(225), GEX_ANGLE(135), GEX_ANGLE(315), GEX_ANGLE(45), GEX_ANGLE(225),
    GEX_ANGLE(135), 0, 0, GEX_ANGLE(180), GEX_ANGLE(180), GEX_ANGLE(270), GEX_ANGLE(270), GEX_ANGLE(90),
    GEX_ANGLE(90)
}; /* 0x72DA8 */
int iRezDomeState = -1; /* 0x7C714 */
uint auTvBlinkPixc[2] = {0x13801080, 0x1f801c80};
int aiTvPicFirstFrame[11] = {103, 52, 58, 71, 82, 82, 90, 104, 0, 5, 45}; /* 0x7C744 */
int anTvPicFrames[12] = {1, 6, 13, 11, 8, 8, 13, 14, 5, 40, 7, 0}; /* 0x7C770 */
int aiTvBurstFirstFrameBig[10] = {51, 135, 147, 123, 141, 141, 129, 159, 118, 0};
int aiTvBurstFirstFrameSmall[10] = {51, 131, 139, 123, 135, 135, 127, 147, 118, 0};
int anTvBurstFramesBig[10] = {1, 6, 6, 6, 6, 6, 6, 6, 5, 0};
int anTvBurstFramesSmall[10] = {1, 4, 4, 4, 4, 4, 4, 4, 5, 0};
int aiTvSounds[9] = {SFX_TV_LOCKED, 158, 159, 163, 162, 162, 161, 162, SFX_LEVEL_FINISHED}; /* 0x7C830 */
int iMapJumpYVel = GEX_POS(-0.5); /* 0x7C858 */
byte abRemoteKindProgressBit[3] = {4, 8, 16}; /* 0x7C89C */
byte abRemoteBarGroup[24] = {0, 0, 0, 6, 7, 8, 3, 4, 5, 12, 13, 14, 9, 10, 11, 15, 16, 17, 0, 1, 2, 0, 0, 0}; /* 0x7C96C */
IntPoint aLaserHalfWidth[8] = {
    {GEX_POS(-3)},
    {GEX_POS(-2), GEX_POS(-2)},
    {0, GEX_POS(-3)},
    {GEX_POS(2), GEX_POS(-2)},
    {GEX_POS(3)},
    {GEX_POS(2), GEX_POS(2)},
    {0, GEX_POS(3)},
    {GEX_POS(-2), GEX_POS(2)}
}; /* 0x7C984 */
uint auLaserPixc[8] = {0x1f80, 0x1380, 0x1b80, 0x1f80, 0x9bc0, 0x98c0, 0x97c0, 0x0000}; /* 0x7C9C4 */
int nMapWarpTicks = 20;
int iMapJumpY; /* 0x7CA58 */
int iMapWarpScale = FIXED(0.25);
M1Block blkOffMapLeft = {0, 0, 0, TA_SOLID}; /* 0x74A7C */
M1Block blkOffMapRight = {0, 0, 0, TA_SOLID}; /* 0x74A8C */
M1Block blkOffMapAbove; /* 0x74A9C */
M1Block blkOffMapBelow = {0, 0, 0, TA_DEADLY}; /* 0x74AAC */
BumperBounce aBumperVertBounce[4] = {
    {0, GEX_POS(11), 5},
    {0, GEX_POS(12), 7},
    {0, GEX_POS(13), 9},
    {0, GEX_POS(15), 11}
}; /* 0x74ABC */
BumperBounce aBumperWallBounce[4] = {
    {GEX_POS(4), GEX_POS(-4), 2},
    {GEX_POS(7), GEX_POS(-6), 4},
    {GEX_POS(10), GEX_POS(-8), 6},
    {GEX_POS(13), GEX_POS(-10), 8}
}; /* 0x74AEC */
int iWhackStarScaleStep = FIXED(-0.0625); /* 0x773A0 */
int nWhackStarTicks = 10; /* 0x773A4 */
int iBossLastState = -1; /* 0x7BF50 */
GXObject *pRezArenaPart; /* 0x7BC98 */
byte bRezTurretRightAsked; /* 0x7BC9C */
byte bRezTurretLeftAsked; /* 0x7BCA0 */
byte bRezTurretLeftNext;
byte bRezTurretRightNext;
int aiHoverOffsetY[10] = {1, 2, 3, 2, 1, -1, -2, -3, -2, -1}; /* 0x7BCA4 */
int iZoom; /* 0x7BCFC */
int iZoomCentreX = GEX_POS(816); /* 0x7BD00 */
int iZoomCentreY = GEX_POS(544); /* 0x7BD04 */
int iZoomShiftX; /* 0x7BD08 */
int iZoomShiftY; /* 0x7BD0C */
E_REZCMD iZoomCamMode = RC_NONE; /* 0x7BF20 */
int iZoomMin = FIXED(1); /* 0x7BF24 */
int iZoomMax = FIXED(2); /* 0x7BF28 */
int bScriptVar1Counts; /* 0x7BF2C */
int bScriptVar2Counts; /* 0x7BF30 */
int bRezBeamOn; /* 0x7BF34 */
int bRezPadLocked; /* 0x7BF48 */
int bRezTurretHit; /* 0x7BF4C */
int nRezWaitTicks; /* 0x7BF78 */
int nRezTicks; /* 0x7BF7C */
int nRezPartTicks; /* 0x7BF80 */
int iBreathLookBack = 2;
static ushort auBurnPalette[] = {
    0x77bd, 0x77bb, 0x77b9, 0x77b7, 0x7bb5, 0x7bb3, 0x7bd1, 0x7bcf, 0x7bcc, 0x7bca, 0x7bc8, 0x7fc6, 0x7fc4, 0x7fc1,
    0x7fc0, 0x7f80, 0x7f40, 0x7f20, 0x7ee0, 0x7ea0, 0x7e60, 0x7e20, 0x7de0, 0x7dc0, 0x7d80, 0x7d40, 0x7d00, 0x7cc0,
    0x7ca0, 0x7c60, 0x7c20, 0x7c00, 0x7400, 0x7000, 0x6800, 0x6400, 0x5c00, 0x5000, 0x4c00, 0x4400, 0x3800, 0x2c00,
    0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0xffff
}; /* 0x77C10 */
ushort *apBurnPalettes[2] = {auBurnPalette, NULL}; /* 0x77CC4 */
ushort auShockPlutWhite[NUM_PLUT_COLOURS] = {
    0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8,
    0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8,
    0x7ff8, 0x7ff8, 0x7ff8, 0x7ff8
};
ushort auShockPlutBlack[NUM_PLUT_COLOURS] = {
    0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400,
    0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400, 0x0400,
    0x0400, 0x0400, 0x0400, 0x0400
};
IntPoint aIceShardVel[15] = {
    {GEX_POS(-4), GEX_POS(-3)},
    {GEX_POS(-0.5), GEX_POS(-4)},
    {GEX_POS(4), GEX_POS(-3.5)},
    {GEX_POS(-4.5), GEX_POS(-2.5)},
    {GEX_POS(-2), GEX_POS(-3)},
    {GEX_POS(1.5), GEX_POS(-3.5)},
    {GEX_POS(4.5), GEX_POS(-3)},
    {GEX_POS(-5), GEX_POS(-2)},
    {GEX_POS(-3.5), GEX_POS(-3)},
    {GEX_POS(2), GEX_POS(-4)},
    {GEX_POS(5), GEX_POS(-2.5)},
    {GEX_POS(-5.5), GEX_POS(-1)},
    {GEX_POS(-1.5), GEX_POS(-0.5)},
    {GEX_POS(2.5), GEX_POS(-1)},
    {GEX_POS(6), GEX_POS(-1.5)}
}; /* 0x77D48 */
ushort auFrozenPlut[NUM_PLUT_COLOURS] = {
    0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f,
    0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f,
    0x001f, 0x001f, 0x001f, 0x001f
};
IcePiece aIcePieces[8] = {
    {GEX_POS(-46), GEX_POS(-40), GEX_POS(-1), GEX_POS(-2)},
    {GEX_POS(-46), GEX_POS(-15), GEX_POS(-1), GEX_POS(-1)},
    {GEX_POS(-46), GEX_POS(15), GEX_POS(-2)},
    {GEX_POS(-46), GEX_POS(40), GEX_POS(-2), GEX_POS(1)},
    {GEX_POS(46), GEX_POS(-35), GEX_POS(1), GEX_POS(-2)},
    {GEX_POS(46), GEX_POS(-10), GEX_POS(1), GEX_POS(-1)},
    {GEX_POS(46), GEX_POS(20), GEX_POS(2)},
    {GEX_POS(46), GEX_POS(45), GEX_POS(2), GEX_POS(1)}
}; /* 0x77E04 */
CollideInfo *pScriptClidArg; /* 0x7ACCC */
char *apszScriptEventNames[27] = {
    "SCRIPT 1",
    "EVENT_GXHIT",
    "EVENT_HITRIGHT",
    "EVENT_HITLEFT",
    "EVENT_HITGROUND",
    "EVENT_HIT45UP",
    "EVENT_HIT45DOWN",
    "EVENT_LEDGERIGHT",
    "EVENT_LEDGELEFT",
    "EVENT_45RIGHT",
    "EVENT_45LEFT",
    "EVENT_PCALL",
    "EVENT_HITCEILING",
    "EVENT_HITGX",
    "EVENT_TOPWALL",
    "EVENT_GOTSPIT",
    "EVENT_HITPLAT",
    "EVENT_ENDPATH",
    "EVENT_WHACKED",
    "EVENT_HITMONSTER",
    "EVENT_HITCONTOUR",
    "EVENT_CONTOURGONE",
    "EVENT_FLAMED",
    "EVENT_BUTTONPRESSED",
    "EVENT_VOICEFINISHED",
    "EVENT_WALLBREAK",
    "EVENT_REMOVED"
}; /* 0x7ACDC */
int nPulseTicks = 3; /* 0x7ADA8 */
int iPulseStep; /* 0x7ADAC */
PlatFunc *apfnPlatformStateInit[3] = {
    PlatformInitPathState,
    PlatformInitFallState,
    PlatformInitStopState
}; /* 0x7A578 */
PlatFunc *apfnPlatformState[3] = {
    PlatformPathMove,
    PlatformFallState,
    PlatformStopState
}; /* 0x7A584 */
int aiPlatformSide[32] = {
    -1, PLS_LEFT, PLS_RIGHT, -1, PLS_TOP, PLS_LEFT, PLS_RIGHT, -1, PLS_BOTTOM, PLS_LEFT, PLS_RIGHT, -1, -1, -1, -1,
    -1, -1, PLS_LEFT, PLS_RIGHT, -1, PLS_TOP, PLS_TOP, PLS_TOP, -1, PLS_BOTTOM, PLS_BOTTOM, PLS_BOTTOM, -1, -1, -1,
    -1, -1
}; /* 0x7A594 */
int iPowerUpFeetOffset = GEX_POS(8); /* 0x7A614 */
int iPowerUpBounce = GEX_POS(1); /* 0x7A61C */
int iPowerUpMinBounce = GEX_POS(-8); /* 0x7A620 */
int iPowerUpGravity = GEX_POS(1); /* 0x7A624 */
int iPowerUpMaxFall = GEX_POS(14); /* 0x7A628 */
int iPowerUpShellSpeed = GEX_POS(0.5); /* 0x7A62C */
int iPowerUpSpin = GEX_ANGLE(11.25); /* 0x7A630 */
int iPowerUpPopSpeed = GEX_POS(0.5); /* 0x7A634 */
uint uPowerUpShellPixc = PIXC_NORMAL;
uint uPowerUpGlowPixcA = 0x17801f80;
uint uPowerUpGlowPixcB = 0x18801880;
int bPopAllPowerUps; /* 0x7A644 */
int bPowerUpsFollowCamera; /* 0x7A648 */
int aiPowerUpColour[12] = {3, 2, 1, 4, 9, 7, 5, 6, 8, 0, 0, 0}; /* 0x7A64C */
int *apScriptGlobals[89] = {
    (void *)&uTimer,
    (void *)&iScriptExitLevel,
    &iScriptExitDoor,
    &iScriptExitType,
    (void *)&iCurrentLevel,
    (void *)&iGameMode,
    &bBackgroundStatic,
    &iCameraX,
    &iCameraY,
    &bSkipLevelFadeIn,
    (void *)&eExitTransition,
    (void *)&uPadState,
    &iLastPlayerState,
    &bAltHitboxActive,
    &bLaunchRequest,
    &iLaunchYVel,
    &iLaunchHoldFrames,
    &bBlockSwitch1,
    &bBlockSwitch2,
    &bBlockSwitch3,
    &nBlockSwitch1Flips,
    &nBlockSwitch2Flips,
    &nBlockSwitch3Flips,
    &iScore,
    &iHealthPoints,
    &nPawContainers,
    &nLives,
    &iLaunchXVel,
    &iCameraShakeX,
    &iCameraShakeY,
    &bScriptNoCrawl,
    &iScriptVar1,
    &bPlayerLanded,
    &iDoorPosX,
    &iDoorPosY,
    &iScriptVar2,
    &iScriptVar3,
    aCamWindowXLeftDefault,
    aCamWindowXLeftDefault + 1,
    aCamWindowXRightDefault,
    aCamWindowXRightDefault + 1,
    aCamWindowYDefault,
    aCamWindowYDefault + 1,
    aCamWindowX,
    aCamWindowX + 1,
    aCamWindowY,
    aCamWindowY + 1,
    aCamWindowXMovingLeft,
    aCamWindowXMovingLeft + 1,
    aCamWindowXMovingRight,
    aCamWindowXMovingRight + 1,
    aCamWindowYMovingUp,
    aCamWindowYMovingUp + 1,
    aCamWindowYMovingDown,
    aCamWindowYMovingDown + 1,
    &iFlies,
    (void *)&uJumpHeld,
    &iRezDomeState,
    &iScriptVar4,
    &bParallaxEnabled,
    &bTileDrawingDisabled,
    (void *)&uBackgroundColor,
    &iStaticPalette,
    &bObjDrawingEnabled,
    &bPauseAllowed,
    &iBonusCountdownClock,
    &nBonusScore,
    &iBonusState,
    &nBonusGoal,
    &iAutoscrollSpeedX,
    &iAutoscrollSpeedY,
    NULL, /* pPlayerObjectLoadData, see SCRIPT_GetGlobal */
    NULL, /* pIdleAnims */
    &bCameraFollowEnabled,
    abBonusEntered,
    &bInBonusLev,
    &iBonusReturnDoor,
    NULL, /* pPlayer */
    &iAirMaxXVel,
    &iRunAirMaxXVel,
    &bInvincibilityPowerUp,
    &bParallaxFollowsCamera,
    &iParallaxX,
    &iParallaxY,
    (void *)&uRemotePieces,
    &iFreezeTime,
    (void *)&iAppState,
    &iScriptGlobal87,
    &bResetPlayerScale
};
TileData aTileAttributes[126] = {
    /* TA_EMPTY */ {0},
    /* TA_SOLID */ {TIL_SOLID | TIL_OBJ_SOLID, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 2 */ {TIL_FACE},
    /* 3 */ {0, 0, TILE_HurtGround, TILE_HurtLeft, TILE_HurtRight, TILE_HurtUp, TILE_HurtDown, TILE_HurtGround},
    /* TA_DEADLY */ {0, 0, TILE_DeadlyGround, TILE_DeadlyLeft, TILE_DeadlyRight, TILE_DeadlyUp, TILE_DeadlyDown, TILE_DeadlyGround},
    /* 5 */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 6 */ {TIL_WALL | TIL_SLOPE_UP_R | TIL_OBJ_SOLID, 1, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, NULL, NULL, TILE_SlopeGround},
    /* 7 */ {TIL_WALL | TIL_SLOPE_UP_L | TIL_OBJ_SOLID, 2, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, NULL, NULL, TILE_SlopeGround},
    /* 8 */ {TIL_WALL | TIL_CEIL_SOLID_TL | TIL_OBJ_SOLID, 3, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 9 */ {TIL_WALL | TIL_CEIL_SOLID_TR | TIL_OBJ_SOLID, 4, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 10 */ {TIL_SWITCH_1},
    /* 11 */ {TIL_SWITCH_1 | TIL_FACE},
    /* 12 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_1, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 13 */ {TIL_SWITCH_2},
    /* 14 */ {TIL_SWITCH_2 | TIL_FACE},
    /* 15 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_2, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 16 */ {0, 0, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt},
    /* 17 */ {TIL_SOLID | TIL_SLOPE_UP_R | TIL_OBJ_SOLID, 0, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, NULL, NULL, TILE_SlopeGround},
    /* 18 */ {TIL_SOLID | TIL_SLOPE_UP_L | TIL_OBJ_SOLID, 0, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, NULL, NULL, TILE_SlopeGround},
    /* 19 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_FACE, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 20 */ {TIL_NO_CORNER},
    /* TA_INSIDE_CORNER */ {TIL_WALL | TIL_OBJ_SOLID | TIL_INSIDE_CORNER, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 22 */ {TIL_WALL | TIL_CEIL_SOLID_TR | TIL_OBJ_SOLID, 5, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, TILE_SlopeCeiling, NULL, TILE_SlopeGround},
    /* 23 */ {TIL_WALL | TIL_CEIL_SOLID_TL | TIL_OBJ_SOLID, 6, TILE_SlopeGround, TILE_SlopeLeft, TILE_SlopeRight, TILE_SlopeCeiling, NULL, TILE_SlopeGround},
    /* 24 */ {TIL_WALL | TIL_SLOPE_UP_L | TIL_OBJ_SOLID, 7, TILE_SolidGround, NULL, NULL, NULL, NULL, TILE_SolidGround},
    /* 25 */ {TIL_WALL | TIL_SLOPE_UP_R | TIL_OBJ_SOLID, 8, TILE_SolidGround, NULL, NULL, NULL, NULL, TILE_SolidGround},
    /* 26 */ {TIL_SOLID | TIL_OBJ_SOLID | TIL_SWITCH_1, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 27 */ {TIL_SWITCH_1, 0, TILE_DeadlyGround, TILE_DeadlyLeft, TILE_DeadlyRight, TILE_DeadlyUp, TILE_DeadlyDown, TILE_DeadlyGround},
    /* 28 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_1 | TIL_INSIDE_CORNER, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 29 */ {TIL_SOLID | TIL_OBJ_SOLID | TIL_SWITCH_2, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 30 */ {TIL_SWITCH_2, 0, TILE_DeadlyGround, TILE_DeadlyLeft, TILE_DeadlyRight, TILE_DeadlyUp, TILE_DeadlyDown, TILE_DeadlyGround},
    /* 31 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_2 | TIL_INSIDE_CORNER, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 32 */ {0, 0, TILE_Deadly, TILE_Deadly, TILE_Deadly, TILE_Deadly, TILE_Deadly, TILE_Deadly},
    /* 33 */ {TIL_SOLID | TIL_SLOPE_UP_R | TIL_OBJ_SOLID, 0, TILE_SolidGround, TILE_PushRight, NULL, TILE_PushDown, NULL, TILE_SolidGround},
    /* 34 */ {TIL_SOLID | TIL_SLOPE_UP_L | TIL_OBJ_SOLID, 0, TILE_SolidGround, NULL, TILE_PushLeft, TILE_PushDown, NULL, TILE_SolidGround},
    /* 35 */ {TIL_FACE_TL | TIL_FACE_BL},
    /* 36 */ {TIL_FACE_TR | TIL_FACE_BR},
    /* 37 */ {TIL_FACE_BR},
    /* 38 */ {TIL_FACE_BL},
    /* 39 */ {TIL_FACE_TL | TIL_FACE_TR | TIL_FACE_BL},
    /* 40 */ {TIL_FACE_TL | TIL_FACE_TR | TIL_FACE_BR},
    /* 41 */ {TIL_FACE_TR | TIL_FACE_BL},
    /* 42 */ {TIL_SWITCH_3},
    /* 43 */ {TIL_SWITCH_3 | TIL_FACE},
    /* 44 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_3, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_CONVEYOR_LEFT */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_CONVEYOR_RIGHT */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 47 */ {TIL_NO_CORNER | TIL_SWITCH_1},
    /* 48 */ {0},
    /* 49 */ {TIL_SLOPE_UP_R},
    /* 50 */ {TIL_SLOPE_UP_L},
    /* 51 */ {TIL_FACE_BL | TIL_FACE_BR},
    /* 52 */ {TIL_FACE_TL | TIL_FACE_TR},
    /* 53 */ {TIL_FACE_TR},
    /* 54 */ {TIL_FACE_TL},
    /* 55 */ {TIL_FACE_TL | TIL_FACE_BL | TIL_FACE_BR},
    /* 56 */ {TIL_FACE_TR | TIL_FACE_BL | TIL_FACE_BR},
    /* 57 */ {TIL_FACE_TL | TIL_FACE_BR},
    /* 58 */ {TIL_SOLID | TIL_OBJ_SOLID | TIL_SWITCH_3, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 59 */ {TIL_SWITCH_3, 0, TILE_DeadlyGround, TILE_DeadlyLeft, TILE_DeadlyRight, TILE_DeadlyUp, TILE_DeadlyDown, TILE_DeadlyGround},
    /* 60 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SWITCH_3 | TIL_INSIDE_CORNER, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround},
    /* 61 */ {TIL_NO_CORNER | TIL_SWITCH_2},
    /* 62 */ {TIL_NO_CORNER | TIL_SWITCH_3},
    /* 63 */ {0, 0, TILE_ReportRemove, TILE_ReportRemove, TILE_ReportRemove, TILE_ReportRemove, TILE_ReportRemove, TILE_ReportRemove},
    /* TA_BREAKABLE */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 65 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 66 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 67 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 68 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 69 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 70 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 71 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_BREAKABLE_CENTRE */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 73 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 74 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 75 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 76 */ {0},
    /* 77 */ {0},
    /* TA_CONVEYOR_UP */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_CONVEYOR_DOWN */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_WATER */ {TIL_WATER},
    /* TA_WATER_SWITCH */ {TIL_SWITCH_1 | TIL_WATER},
    /* TA_WATER_SLOW */ {0},
    /* TA_WATER_HURTS */ {TIL_WATER, 0, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt, TILE_Hurt},
    /* TA_SAND_LEFT */ {0},
    /* TA_SAND_RIGHT */ {0},
    /* 86 */ {TIL_FACE},
    /* TA_TIGHT */ {0},
    /* TA_TUBE_LEFT */ {0},
    /* TA_TUBE_RIGHT */ {0},
    /* TA_TUBE_UP */ {0},
    /* TA_TUBE_DOWN */ {0},
    /* TA_TUBE_JUNCTION_LEFT */ {0},
    /* TA_TUBE_JUNCTION_RIGHT */ {0},
    /* TA_TUBE_JUNCTION_UP */ {0},
    /* TA_TUBE_JUNCTION_DOWN */ {0},
    /* TA_TUBE_PLAIN */ {0},
    /* 97 */ {TIL_SOLID | TIL_OBJ_SOLID, 0, NULL, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_BounceUp},
    /* 98 */ {TIL_SOLID | TIL_OBJ_SOLID, 1, NULL, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_BounceUp},
    /* 99 */ {TIL_SOLID | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 100 */ {0, 0, NULL, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_BounceDown, TILE_PushPlayerUp},
    /* 101 */ {0, 1, NULL, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_BounceDown, TILE_PushPlayerUp},
    /* 102 */ {0},
    /* 103 */ {0},
    /* 104 */ {0},
    /* 105 */ {TIL_SOLID | TIL_OBJ_SOLID, 0, TILE_PushPlayerUp, TILE_PushPlayerRight, TILE_BounceLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PushPlayerUp},
    /* 106 */ {TIL_SOLID | TIL_OBJ_SOLID, 0, NULL, TILE_BounceRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp},
    /* 107 */ {0},
    /* 108 */ {0},
    /* 109 */ {TIL_SOLID | TIL_OBJ_SOLID, 1, NULL, TILE_PushPlayerRight, TILE_BounceLeft, TILE_PushPlayerDown, TILE_PushPlayerUp},
    /* 110 */ {TIL_SOLID | TIL_OBJ_SOLID, 1, NULL, TILE_BounceRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp},
    /* 111 */ {0},
    /* 112 */ {0},
    /* 113 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SLIDE_UP_R},
    /* 114 */ {TIL_WALL | TIL_OBJ_SOLID | TIL_SLIDE_UP_L},
    /* 115 */ {0, 0, TILE_DeadlyLowerHalf, TILE_DeadlyLowerHalf, TILE_DeadlyLowerHalf, TILE_DeadlyLowerHalf, TILE_DeadlyLowerHalf, TILE_DeadlyLowerHalf},
    /* TA_TUBE_WALL_LEFT */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_TUBE_WALL_RIGHT */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_TUBE_WALL_UP */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_TUBE_WALL_DOWN */ {TIL_WALL | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* TA_BREAKABLE_LOW */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 121 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 122 */ {TIL_WALL | TIL_BREAKABLE | TIL_OBJ_SOLID, 0, TILE_PlayerSolidGround, TILE_PushPlayerRight, TILE_PushPlayerLeft, TILE_PushPlayerDown, TILE_PushPlayerUp, TILE_PlayerSolidGround},
    /* 123 */ {TIL_OBJ_SOLID},
    /* 124 */ {0, 0, TILE_SolidGround, TILE_PushRight, TILE_PushLeft, TILE_PushDown, TILE_PushUp, TILE_SolidGround}
}; /* 0x73620 */
uint auRezFade[12] = {
    0x04800480, 0x08800880, 0x0c800c80, 0x10801080, 0x14801480, 0x18801880, 0x1c801c80, 0x13801380, 0x17801780,
    0x1b801b80, 0x1f801f80, 0x00000000
}; /* 0x77354 */
E_KFBossState eKFBossState = KFBossState_Init; /* 0x7BF90 */
int iTurtleHeadAttackTimer; /* 0x7BF94 */
int iTurtlePath; /* 0x7BF98 */
int iTurtleReachX; /* 0x7BF9C */
int iTurtleReachY; /* 0x7BFA0 */
int aiTurtleReachX[5] = {0, 200, 180, 180, -20}; /* 0x7BFCC */
int aiTurtleReachY[5] = {0, 0, -70, 70, 100}; /* 0x7BFE0 */
int iTurtleNextPath = 1; /* 0x7BFF4 */
int nTurtleAttacks; /* 0x7BFF8 */
GXObjectData aObjectTypeTable[401] = {
    /* OBT_SCENERY */ {SceneryInit, SceneryDoit, SceneryDraw, SceneryClid, 250},
    /* OBT_PLAYER */ {PlayerInit, PlayerDoit, PlayerDraw, PlayerClid, 250, OB_CLD_PLAYER | OB_CLDPRIO(7) | OB_LAYER(4)},
    /* OBT_POWERUP */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_CLD_PICKUP | OB_CLDPRIO(3)},
    /* OBT_PLATFORM */ {PlatformInit, PlatformDoit, PlatformDraw, PlatformClid, 250, OB_CLD_PLATFORM | OB_CLDPRIO(1)},
    /* OBT_PARALLAX */ {PAR_InitObject, NULL, PAR_DrawObject, NULL, 250, OB_INIT_ON_REMOVE},
    /* OBT_PARALLAX_2 */ {PAR_InitNothing, NULL, PAR_DrawObject, NULL, 250, OB_INIT_ON_REMOVE},
    /* OBT_FREDDY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_FRANKIE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_KILLER_TOMATO */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BREAKOUT_TEXT */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BREAKOUT_SHOTS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BREAKOUT_SCORE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BEN_TORCHED */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 13 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 14 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 15 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BALL_TURRET */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BUBBLEBRAIN */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 18 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_ALIEN_ARMY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 20 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BLOWGUN_NATIVE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 22 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_HEAD_HUNTER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_INDIANA_GECKO */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 25 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 26 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_WIDOWMAKER */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_COCO_KONG */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOCOZUNA */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_RAY_DAN */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 31 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_NINJA */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SAMURAI_GECKO */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_ELECTRIC_EEL */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_ONE_EYE_WILLIE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT_PLAT},
    /* OBT_BIG_EYE_GUY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LEAST_FAVORITE_MARTIAN */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_FRUM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_FRUM_ROLL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_CHIPPY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SUPER_GECKO */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_REZ_BLOB */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BLOB_CRAWLER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_REZ_KNIGHT */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 45 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BLOWFISH_BLOB */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_REZ_BUBBLE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 48 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_HELICOPTER_ORB */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 50 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_TREAD_TV */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SPRING_TV */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_HELITELLY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_ROCKET_TV */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SHOOT_TV */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 56 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_PU_EXTRA_LIFE */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_INVINCIBILITY */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_SPEED */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_DRAGONFLY */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_ICE_BREATH */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_FIRE_BREATH */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_ELECTRIC_BREATH */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_EXTRA_PAW */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_SUPER_JUMP */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PU_FULL_HEALTH */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* 67 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 68 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 69 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 70 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 71 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 72 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 73 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 74 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 75 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 76 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 77 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 78 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 79 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 80 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_TV_BOMB */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 82 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 83 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 84 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 85 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 86 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 87 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 88 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_PLATFORM_SCRIPTED */ {PlatformScriptedInit, PlatformScriptedDoit, PlatformScriptedDraw, PlatformScriptedClid, 250, OB_CLD_PLATFORM},
    /* OBT_HAZARD_SCRIPTED */ {HazardScriptedInit, HazardScriptedDoit, HazardScriptedDraw, HazardScriptedClid, 250, OB_CLD_HAZARD},
    /* OBT_TITLE_LOGO */ {MNU_PrintMainMenu, MNU_UnimpMenu, MNU_PrintPassScreen, NULL, 250},
    /* OBT_PARTICLE */ {NULL, NULL, ParticleDraw, NULL, 250},
    /* OBT_FIRE_BREATH */ {FireBreathInit, FireBreathDoit, FireBreathDraw, FireBreathClid, 250, OB_CLD_BREATH},
    /* OBT_ELECTRIC_BREATH */ {ElectricBreathInit, ElectricBreathDoit, ElectricBreathDraw, ElectricBreathClid, 250, OB_CLD_BREATH},
    /* OBT_ICE_BREATH */ {IceBreathInit, IceBreathDoit, IceBreathDraw, IceBreathClid, 250, OB_CLD_BREATH},
    /* OBT_PINE_TREE */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_FIREWORKS_CRATE */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_DRAGON_FIRE_TRAP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 99 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_FLYING_SWORD */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_FIRECRACKERS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 102 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 103 */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_HAZARD},
    /* 104 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 105 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 106 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 107 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_DAGGER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MENU_TV_ROOM */ {MnuZoomTransitionInit, MnuZoomTransitionDoit, MnuZoomTransitionDraw, NULL, 250},
    /* OBT_SAVE_SCREEN_ITEM */ {SaveScreenItemInit, SaveScreenItemDoit, SaveScreenItemDraw, NULL, 250},
    /* 111 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_TOUCH9},
    /* OBT_EXIT_TV */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_TOUCH6},
    /* 113 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_REMOTE */ {RemoteInit, RemoteDoit, RemoteDraw, RemoteClid, 250, OB_CLD_TOUCH6},
    /* OBT_PORTAL_DOOR */ {PortalDoorInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_TOUCH6},
    /* OBT_CAMERA_SWITCH */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_VIDEO_TAPE */ {VideoTapeInit, VideoTapeDoit, VideoTapeDraw, HeldRemoteClid, 250, OB_CLD_TOUCH6},
    /* 118 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_BASKET */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_PLATFORM_PATH */ {PlatformPathInit, PlatformPathDoit, PlatformPathDraw, PlatformPathClid, 250, OB_CLD_PLATFORM},
    /* OBT_HAZARD_PATH */ {HazardPathInit, HazardPathDoit, HazardPathDraw, HazardPathClid, 250, OB_CLD_HAZARD},
    /* OBT_SAVE_SCREEN_PANEL */ {SaveScreenPanelInit, SaveScreenPanelDoit, SaveScreenPanelDraw, NULL, 250},
    /* OBT_MENU_FONT */ {MenuItemInit, MenuItemDoit, MNU_DrawTextObject, NULL, 250},
    /* OBT_FALLING_ANVIL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 125 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 126 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_CRUMBLING_LEDGE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_CRUMBLING_CARROT */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_CARTOON_DOOR */ {PortalDoorInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 130 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 131 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 132 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_BOXING_GLOVE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 134 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_PIANO */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 136 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 137 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_COMIC_WORDS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_RIDABLE_ROCKET */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SAFE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 141 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 142 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_HANGING_STAR */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 144 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_WRECKING_BALL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_DYNAMITE_PLATFORM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 147 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SPRINGY_COFFIN */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 149 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 150 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_GUILLOTINE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_SPINNING_SKULL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 153 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_DARK_SKULL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SKULL_STUMP */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_OBJECT},
    /* 156 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SPRINGY_DRUM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 158 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_BIG_BOULDER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 160 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 161 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 162 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 163 */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_HAZARD},
    /* OBT_SMALL_BOULDER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_CRUMBLING_GOLD */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SPIKE_WALL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SPIKED_BALL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SPINDLE_LOG */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_SKULL_DART_TRAP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* 170 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 171 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 172 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 173 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 174 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 175 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 176 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 177 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 178 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 179 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 180 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 181 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_HELICOPTER_CUP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT_PLAT},
    /* 183 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 184 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 185 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 186 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 187 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 188 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 189 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_BARRELS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 191 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_BARREL_GENERATOR */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 193 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 194 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_CAPSULE */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* 196 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_PLASMA_BALL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_LIGHT_BAR */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 199 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 200 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_METAL_BEAM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_CONVEYOR_PANEL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 203 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SATELLITE_DISH */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 205 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_CAMERA_STOP */ {CamStopInit, CamStopDoit, NULL, NULL, 250},
    /* 207 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SKULL_LOG */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_LOG */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 210 */ {PortalDoorInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_OBJECT},
    /* OBT_FART_CLOUD */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_OPTIONS_SCREEN */ {OptionsScreenInit, OptionsScreenDoit, OptionsScreenDraw, NULL, 250},
    /* 213 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_HUD */ {GOB_InitHud, NULL, GOB_DrawHud, NULL, 250},
    /* OBT_SCORE_POPUP */ {ScorePopupInit, NULL, ScorePopupDraw, NULL, 250},
    /* 216 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 217 */ {NULL, NULL, NULL, NULL, 250, OB_CLD_OBJECT},
    /* OBT_PLATFORM_SINE */ {SineMoveInit, SineMoveDoit, PlatformPathDraw, PlatformPathClid, 250, OB_CLD_PLATFORM},
    /* OBT_HAZARD_SINE */ {SineMoveInit, SineMoveDoit, HazardPathDraw, HazardPathClid, 250, OB_CLD_HAZARD},
    /* OBT_MAP_TV */ {MapTvInit, MapTvDoit, MapTvDraw, NULL, 250},
    /* OBT_MAP_NODE */ {NULL, NULL, NULL, NULL, 250},
    /* OBT_MUSIC_NOTE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_MAP_PLAYER */ {MapPlayerInit, MapPlayerDoit, MapPlayerDraw, MapPlayerClid, 250, OB_CLD_PLAYER},
    /* OBT_MAP_CROW */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 225 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_ZOMBIE_HAND */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 227 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_TOXIC_TURTLE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_REZ_BOSS */ {RezBossInit, RezBossDoit, RezBossDraw, RezBossClid, 250, OB_INIT_ON_REMOVE | OB_CLD_OBJECT | OB_LAYER(5)},
    /* OBT_REZ_ARENA_PART */ {NULL, NULL, RezArenaPartDraw, NULL, 250},
    /* OBT_REZ_ARENA_MONITOR */ {RezArenaMonitorInit, RezArenaMonitorDoit, RezArenaMonitorDraw, NULL, 250},
    /* OBT_REZ_ARENA_TV */ {ScriptObjInit, RezArenaTvDoit, RezArenaTvDraw, PlatformClid, 250, OB_CLD_PLATFORM},
    /* OBT_ZOOM_CAMERA */ {ZoomCamInit, ZoomCamDoit, NULL, NULL, 250},
    /* OBT_REZ_ARENA_TURRET */ {RezArenaTurretInit, RezArenaTurretDoit, RezArenaPartDraw, RezArenaTurretClid, 250, OB_CLD_OBJECT},
    /* OBT_STONE_BUTTON */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_CLD_PLATFORM},
    /* 236 */ {ScriptObjInit, ScriptObjDoit, NULL, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_WATER_SPLASH */ {SharedLoadDataInit, NULL, NULL, ScriptPlatformClid, 250},
    /* OBT_LITTLE_GULP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_AUTOSCROLL_TRIGGER */ {NULL, NULL, AutoscrollTriggerDoit, NULL, 250},
    /* 240 */ {Obj240Init, Obj240Doit, Obj240Draw, NULL, 250},
    /* OBT_MAP_PARROT */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_CLOUD_1 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_CLOUD_2 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_TREETOP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_STONE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_GATE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_CLOUD_3 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_FISH */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_POW */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_ROCKET */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_MOON */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_STARS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 253 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_BOUNCY_SOFA */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_MOON_PLATFORM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_TALLY_REMOTE */ {TallyInit, TallyDoit, TallyDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_CHECKPOINT_CAMERA */ {CameraDoorInit, CameraDoorDoit, CameraDoorDraw, CameraDoorClid, 250, OB_CLD_TOUCH9},
    /* OBT_MORPHINA */ {MorphinaInit, MorphinaDoit, MorphinaDraw, MorphinaClid, 250, OB_INIT_ON_REMOVE | OB_CLD_OBJECT},
    /* OBT_SKULL_WHEEL */ {SkullWheelInit, SkullWheelDoit, SkullWheelDraw, NULL, 250, OB_INIT_ON_REMOVE},
    /* 260 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_CYAN_SKULL */ {CyanSkullInit, CyanSkullDoit, CyanSkullDraw, CyanSkullClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_SCENERY */ {MapSceneryInit, MapSceneryDoit, MapSceneryDraw, NULL, 250},
    /* OBT_MAP_SPARK */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_SCREENS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_LIGHT_BEAM */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_REZ_DOORS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 267 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_RADAR_HORN */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_CONVEYOR */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_MAP_TV_PICTURE */ {MapTvPictureInit, MapTvPictureDoit, MapTvPictureDraw, NULL, 250},
    /* OBT_SUCTION_TUBE */ {SuctionTubeInit, SuctionTubeDoit, SuctionTubeDraw, SuctionTubeClid, 250, OB_CLD_TOUCH6},
    /* OBT_LEAVES */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, NULL, 250},
    /* OBT_MAP_CITY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_DIGITIZED_MAN */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 275 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 276 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BRICK_WALL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_STATIC_PANEL */ {StaticPanelInit, StaticPanelDoit, StaticPanelDraw, NULL, 250},
    /* OBT_MAP_DECO_279 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_MAP_RADAR */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_MAP_BACKGROUND */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 282 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_HOT_GARG_OIL */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BUMPER_FLASH */ {BumperFlashInit, BumperFlashDoit, NULL, NULL, 250},
    /* 285 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_ONE_EYE_WILLIE_PATH */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT_PLAT},
    /* OBT_RAIN */ {RainInit, RainDoit, RainDraw, NULL, 250},
    /* 288 */ {Obj288Init, Obj288Doit, Obj288Draw, NULL, 250},
    /* 289 */ {Obj289Init, Obj289Doit, Obj289Draw, NULL, 250},
    /* 290 */ {Obj290Init, Obj290Doit, Obj290Draw, NULL, 250},
    /* 291 */ {Obj291Init, Obj291Doit, Obj291Draw, NULL, 250},
    /* OBT_SCRIPT_ONLY */ {ScriptObjInit, ScriptObjDoit, NULL, NULL, 250},
    /* OBT_WASTEWATER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_REZ_WALL_PANEL */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BARRED_WINDOW */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* OBT_PORCUFISH */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_OCTOPUS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SHIP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 299 */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_PLATFORM},
    /* OBT_LOG_BRIDGE */ {ScriptPathObjInit, ScriptPathObjDoit, ScriptObjDraw, ScriptPlatformClid, 250, OB_BREATH_KILLS | OB_CLD_PLATFORM},
    /* 301 */ {NULL, NULL, NULL, NULL, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_PLAYER_ATTACK_BOX */ {NULL, NULL, NULL, HitboxClid, 250, OB_CLD_PLAYER},
    /* OBT_PLAYER_ALT_BOX */ {NULL, NULL, NULL, AltHitboxClid, 250, OB_CLD_PLAYER},
    /* OBT_PU_HEALTH */ {PowerUpInit, PowerUpDoit, PowerUpDraw, PowerUpClid, 250, OB_EDIBLE | OB_CLD_PICKUP},
    /* OBT_LIGHTNING */ {LightningInit, LightningDoit, LightningDraw, NULL, 250},
    /* OBT_FLAME */ {FlameInit, FlameDoit, FlameDraw, NULL, 250, OB_INIT_ON_REMOVE},
    /* OBT_RED_PULSE */ {RedPulseInit, RedPulseDoit, RedPulseDraw, NULL, 250, OB_INIT_ON_REMOVE},
    /* 308 */ {Obj308Init, Obj308Doit, Obj308Draw, NULL, 250},
    /* OBT_STATIC_CRACK */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, NULL, 250},
    /* 310 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GOLDEN_FLY */ {GoldenFlyInit, GoldenFlyDoit, GoldenFlyDraw, CollectFlyClid, 250, OB_CLD_TOUCH9},
    /* OBT_REZ_DOME */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_REZ_DOME_EXPLODING */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_GLASS_PANEL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_SUN_SNAKE */ {SunSnakeInit, SunSnakeDoit, SunSnakeDraw, SunSnakeClid, 250, OB_CLD_OBJECT},
    /* OBT_COCO_KONG_BOSS */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_BOSS_BOULDER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT_PLAT},
    /* 318 */ {NULL, NULL, NULL, NULL, 250},
    /* OBT_WASTEWATER_TAP */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250},
    /* OBT_WASTEWATER_POURING */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250},
    /* OBT_BONUS_CLOCK */ {BonusClockInit, BonusClockDoit, BonusClockDraw, BonusClockClid, 250, OB_INIT_ON_REMOVE},
    /* OBT_BONUS_CONTROLLER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250},
    /* OBT_YELLOW_BARREL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* OBT_SILVER_FLY */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PICKUP},
    /* 325 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 326 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250},
    /* OBT_ELECTRIC_BARRIER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* OBT_LOADING_L020 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 329 */ {Obj329Init, Obj329Doit, Obj329Draw, NULL, 250},
    /* 330 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L008 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L009 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L010_L017 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L032 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L033 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L034 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L056 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L055 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L057 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L028 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L021 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L022 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L044 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L045 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L016 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L074 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L019 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 348 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 349 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 350 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 351 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_HINT_BOX */ {MsgBoxInit, MsgBoxDoit, MsgBoxDraw, MsgBoxClid, 250, OB_CLD_TOUCH9},
    /* OBT_LOADING_L101 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 354 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 355 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 356 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 357 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_1 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_2 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_3 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_4 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_5 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_6 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_GREEN_MARK_7 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SOUND_CARTOON */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SOUND_REZ */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_SOUND_JUNGLE */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 368 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_BREATH_4 */ {Breath369Init, Breath369Doit, Breath369Draw, Breath369Clid, 250, OB_CLD_BREATH},
    /* OBT_VOICE_CONTROL */ {VoiceControlInit, NULL, NULL, NULL, 250},
    /* OBT_PERSP_BLOCK */ {PerspBlockInit, PerspBlockDoit, PerspBlockDraw, PerspBlockClid, 250, OB_CLD_PLATFORM},
    /* OBT_INTRO_DISTANCE */ {IntroDistanceInit, NULL, NULL, NULL, 250},
    /* OBT_CREDITS_FONT */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, NULL, 250},
    /* OBT_CREDITS_CONTROLLER */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 375 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* OBT_PLACEHOLDER_376 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 377 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 378 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 379 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 380 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 381 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 382 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 383 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 384 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* 385 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS},
    /* OBT_PLACEHOLDER_386 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_FLATULATOR */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT_PLAT},
    /* OBT_ROPE_ANVIL */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_PLATFORM},
    /* OBT_PORTAL_DOOR_2 */ {PortalDoorInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_TOUCH6},
    /* OBT_LOADING_L136 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L140 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L143 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L146 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L158 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L161 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L164 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* OBT_LOADING_L107 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_BREATH_KILLS | OB_CLD_OBJECT},
    /* 398 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_PLATFORM},
    /* 399 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT},
    /* 400 */ {ScriptObjInit, ScriptObjDoit, ScriptObjDraw, ScriptObjClid, 250, OB_CLD_OBJECT}
}; /* 0x74B5C */
ScriptEventTest *apfnScriptEvents[27] = {
    NULL,
    SCRIPT_EventGxHit,
    SCRIPT_EventHitRight,
    SCRIPT_EventHitLeft,
    SCRIPT_EventHitGround,
    SCRIPT_EventHit45Up,
    SCRIPT_EventHit45Down,
    SCRIPT_EventLedgeRight,
    SCRIPT_EventLedgeLeft,
    SCRIPT_Event45Right,
    SCRIPT_Event45Left,
    SCRIPT_EventPCall,
    SCRIPT_EventHitCeiling,
    SCRIPT_EventHitGx,
    SCRIPT_EventTopWall,
    SCRIPT_EventGotSpit,
    SCRIPT_EventHitPlat,
    SCRIPT_EventEndPath,
    SCRIPT_EventWhacked,
    SCRIPT_EventHitMonster,
    SCRIPT_EventHitContour,
    SCRIPT_EventContourGone,
    SCRIPT_EventFlamed,
    SCRIPT_EventButtonPressed,
    SCRIPT_EventVoiceFinished,
    SCRIPT_EventWallBreak,
    SCRIPT_EventRemoved
}; /* 0x770F4 */
int aiTableAngles[289] = {
    96, 99, 102, 105, 109, 113, 118, 123, 128, 133, 138, 143, 147, 151, 154, 157, 160, 93, 96, 99, 103, 107,
    112, 117, 122, 128, 134, 139, 144, 149, 153, 157, 160, 163, 90, 93, 96, 100, 104, 109, 115, 121, 128,
    135, 141, 147, 152, 156, 160, 163, 166, 87, 89, 92, 96, 101, 106, 112, 120, 128, 136, 144, 150, 155, 160,
    164, 167, 169, 83, 85, 88, 91, 96, 102, 109, 118, 128, 138, 147, 154, 160, 165, 168, 171, 173, 79, 80,
    83, 86, 90, 96, 104, 115, 128, 141, 152, 160, 166, 170, 173, 176, 177, 74, 75, 77, 80, 83, 88, 96, 109,
    128, 147, 160, 168, 173, 176, 179, 181, 182, 69, 70, 71, 72, 74, 77, 83, 96, 128, 160, 173, 179, 182,
    184, 185, 186, 187, 64, 64, 64, 64, 64, 64, 64, 64, 0, 192, 192, 192, 192, 192, 192, 192, 192, 59, 58,
    57, 56, 54, 51, 45, 32, 0, 224, 211, 205, 202, 200, 199, 198, 197, 54, 53, 51, 48, 45, 40, 32, 19, 0,
    237, 224, 216, 211, 208, 205, 203, 202, 49, 48, 45, 42, 38, 32, 24, 13, 0, 243, 232, 224, 218, 214, 211,
    208, 207, 45, 43, 40, 37, 32, 26, 19, 10, 0, 246, 237, 230, 224, 219, 216, 213, 211, 41, 39, 36, 32, 27,
    22, 16, 8, 0, 248, 240, 234, 229, 224, 220, 217, 215, 38, 35, 32, 28, 24, 19, 13, 7, 0, 249, 243, 237,
    232, 228, 224, 221, 218, 35, 32, 29, 25, 21, 16, 11, 6, 0, 250, 245, 240, 235, 231, 227, 224, 221, 32,
    29, 26, 23, 19, 15, 10, 5, 0, 251, 246, 241, 237, 233, 230, 227, 224
}; /* 0x7ADF0 */
int aiTableDistances[289] = {
    362, 340, 320, 302, 286, 273, 264, 258, 256, 258, 264, 273, 286, 302, 320, 340, 362, 340, 317, 295, 275,
    258, 244, 233, 226, 224, 226, 233, 244, 258, 275, 295, 317, 340, 320, 295, 272, 250, 231, 215, 202, 195,
    192, 195, 202, 215, 231, 250, 272, 295, 320, 302, 275, 250, 226, 205, 187, 172, 163, 160, 163, 172, 187,
    205, 226, 250, 275, 302, 286, 258, 231, 205, 181, 160, 143, 132, 128, 132, 143, 160, 181, 205, 231, 258,
    286, 273, 244, 215, 187, 160, 136, 115, 101, 96, 101, 115, 136, 160, 187, 215, 244, 273, 264, 233, 202,
    172, 143, 115, 91, 72, 64, 72, 91, 115, 143, 172, 202, 233, 264, 258, 226, 195, 163, 132, 101, 72, 45,
    32, 45, 72, 101, 132, 163, 195, 226, 258, 256, 224, 192, 160, 128, 96, 64, 32, 0, 32, 64, 96, 128, 160,
    192, 224, 256, 258, 226, 195, 163, 132, 101, 72, 45, 32, 45, 72, 101, 132, 163, 195, 226, 258, 264, 233,
    202, 172, 143, 115, 91, 72, 64, 72, 91, 115, 143, 172, 202, 233, 264, 273, 244, 215, 187, 160, 136, 115,
    101, 96, 101, 115, 136, 160, 187, 215, 244, 273, 286, 258, 231, 205, 181, 160, 143, 132, 128, 132, 143,
    160, 181, 205, 231, 258, 286, 302, 275, 250, 226, 205, 187, 172, 163, 160, 163, 172, 187, 205, 226, 250,
    275, 302, 320, 295, 272, 250, 231, 215, 202, 195, 192, 195, 202, 215, 231, 250, 272, 295, 320, 340, 317,
    295, 275, 258, 244, 233, 226, 224, 226, 233, 244, 258, 275, 295, 317, 340, 362, 340, 320, 302, 286, 273,
    264, 258, 256, 258, 264, 273, 286, 302, 320, 340, 362
}; /* 0x7B274 */
IntPoint aSunSnakeHoles[100] = {
    {4, 203}, {8, 206}, {1, 207}, {4, 210}, {8, 213}, {1, 214}, {3, 218}, {8, 220},
    {5, 224}, {2, 228}, {7, 230}, {2, 236}, {7, 237}, {4, 242}, {1, 246}, {7, 248},
    {5, 251}, {3, 254}, {6, 258}, {2, 263}, {8, 267}, {2, 270}, {6, 273}, {0, 278},
    {6, 278}, {5, 285}, {1, 286}, {8, 289}, {3, 292}, {6, 296}, {2, 299}, {7, 302},
    {4, 306}, {8, 309}, {1, 310}, {5, 312}
}; /* 0x7B6F8 */
int aiSnakeHeadFrames[10] = {0, 1, 4, 5, 6, 7, 8, 9, 10, 11}; /* 0x7BAF8 */
int aiSnakeBodyFrames[10] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 2}; /* 0x7BB20 */
int aiSnakeTailFrames[10] = {0, 0, 1, 2, 3, 4, 5, 6, 7, 8}; /* 0x7BB48 */
int aiSnakeWingFrames[10] = {0, 0, 1, 2, 2, 3, 13, 13, 14, 15}; /* 0x7BB70 */
int nSunSnakeCameraTicks; /* 0x7BC7C */
int nSunSnakeWaitTicks = 30; /* 0x7BC84 */
int bLightningWhite; /* 0x773D0 */
int bRedPulseUp; /* 0x773D8 */
int iRainDensity; /* 0x773DC */
int nTubeFrameStepA = 3; /* 0x7BFFC */
int nTubeFrameStepB = 3; /* 0x7C000 */
int aiSuctionTubeAngles[8] = {
    GEX_ANGLE(90), GEX_ANGLE(270), GEX_ANGLE(180), 0, GEX_ANGLE(270), GEX_ANGLE(90), 0, GEX_ANGLE(180)
}; /* 0x7C004 */
IntPoint aTubeSuctionOffset[4] = {
    {GEX_POS(20)},
    {GEX_POS(-20)},
    {0, GEX_POS(20)},
    {0, GEX_POS(-20)}
}; /* 0x7C024 */
int iSkullRadius = GEX_POS(24); /* 0x7C190 */
int bSkullTiltGrows; /* 0x7C194 */
int iSkullTilt; /* 0x7C198 */
int nWheelFrameTicks; /* 0x7C1D4 */
uint uStaticNoiseSeed = 100001; /* 0x7325C */
int uWipeColour = 1024; /* 0x732A8 */
int iWipeEase = 4;
int uShrinkColour = 1024; /* 0x732F8 */
int iShrinkEase = 4;
int iGexSpinSpeed = FIXED(1);
int iGexZoomEnd = 1;
int iGexZoomStart = FIXED(4) + 1;
int iGexZoomScale = FIXED(5) * 4096;
int iGexZoomStep = FIXED(0.0625);
ushort auStaticPlut[16] = {
    0x0421, 0x1084, 0x2108, 0x39ce, 0x18c6, 0x2529, 0x35ad, 0x5294, 0x2108, 0x39ce, 0x5ad6, 0x77bd, 0x4631, 0x5ad6,
    0x6318, 0x7fff
}; /* 0x77170 */
int iLevelStartGameMode; /* 0x72B88 */
int bSceneUninitialized; /* 0x72B80 */
int nObjIntroListsCnt; /* 0x72B84 */
int bGXDataLoading; /* 0x72B7C */
LevelPart *pGXDataPart; /* 0x72B74 */
int nOptionsVoiceTimer; /* 0x7C4E0 */
int iOptionsLastVoice; /* 0x7C698 */
int iTitleBlink; /* 0x7C260 */
int nTitleIdleTicks;
int aCamXSpeedHistory[32]; /* 0x829B4 */
E_CAMMODE iCamMode = CAM_GROUND; /* 0x77E84 */
PlayerState iCamPlayerState = PS_Stand; /* 0x77E88 */
int iCamXSpeedSum; /* 0x77F28 */
int iCamPlayerDySum; /* 0x77F40 */
int iCamYSpeedSum; /* 0x77F2C */
int iCamTargetX; /* 0x77F30 */
int iCamPlayerDxSum; /* 0x77F68 */
int iCamTargetY; /* 0x77F34 */
int aCamPlayerDxHistory[8]; /* 0x77F48 */
int aCamPlayerDyHistory[2]; /* 0x77F38 */
int iCamSideOrient; /* 0x77F80 */
int iCamYSpeedIndex; /* 0x77F24 */
int iCamSideOrientDelay; /* 0x77F7C */
int aCamYSpeedHistory[32]; /* 0x82A34 */
GXObject *pCamPlayerPlatform; /* 0x77E8C */
int iNextGhost; /* 0x783B0 */
GXLoadObject *apGhostLoadData[8]; /* 0x784B4 */
int bThrowOutBonusLev; /* 0x78500 */
int iPlayerPuffTimer; /* 0x784F0 */
int iBubbleFrameGroup; /* 0x7A550 */
int nGhostTimer; /* 0x783A0 */
int nSpeedPowerUpTicks; /* 0x783A8 */
int nGhosts; /* 0x783AC */
int bBouncedOffObject; /* 0x784FC */
int nInvincibilityTicks; /* 0x784E0 */
int aiGhostFrameIndex[8]; /* 0x78414 */
int nRandomVoiceTimer; /* 0x78364 */
int iInvincibilityPhase; /* 0x784E4 */
int iFaceSpinAngle; /* 0x7A0AC */
GXObject *pAttackHitbox0; /* 0x78298 */
GXObject *pAttackHitbox1; /* 0x7829C */
int iSwirlFrame; /* 0x784E8 */
ushort auBreathPlut[NUM_PLUT_COLOURS]; /* 0x7A4C4 */
GXObject *pAltHitbox0; /* 0x782A0 */
GXObject *pAltHitbox1; /* 0x782A4 */
ushort auSphereFrontPlut[NUM_PLUT_COLOURS]; /* 0x7A508 */
int nPlayerPuffs; /* 0x784EC */
ushort auSphereBackPlut[NUM_PLUT_COLOURS]; /* 0x7A46C */
int aiGhostAngle[8]; /* 0x78454 */
int aiGhostFrameGroup[8]; /* 0x78434 */
int aiGhostY[8]; /* 0x783D4 */
int aiGhostX[8]; /* 0x783B4 */
E_OB aeGhostFlags[8]; /* 0x783F4 */
int iBubbleFrameIndex; /* 0x7A54C */
int bCameraFlash; /* 0x7AB5C */
int bBumperFlashFinishing; /* 0x7C15C */
int aiStoredIconAngle[3]; /* 0x7AC18 */
int iBreathIconAngle; /* 0x7AC24 */
int iBreathIconPixc; /* 0x7AC6C */
int iHudFlyFrame; /* 0x7AC14 */
int iPawTrailHead; /* 0x7A780 */
int bPawTrailSide; /* 0x7A6DC */
int aiPawTrailY[9]; /* 0x7A710 */
int aiPawTrailX[9]; /* 0x7A6EC */
int aiPawTrailAngle[9]; /* 0x7A734 */
int iPawTrailX; /* 0x7A6C0 */
int iPawTrailY; /* 0x7A6C4 */
uint auPawTrailFlags[9]; /* 0x7A758 */
int nPawTrailTimer; /* 0x7A6E4 */
int nPawTrailLen; /* 0x7A77C */
int iPawTrailDrawX; /* 0x7A6C8 */
int iPawTrailDrawY; /* 0x7A6CC */
int iPawTrailAngle; /* 0x7A6D0 */
ListType lstPendingClo; /* 0x771AC */
ListType alstCloByClass[12];
ListType lstInactiveCollisionObjs; /* 0x771A0 */
M1TileAnims aTileAnims[64]; /* 0x82124 */
int iLevelLoadStep; /* 0x72F68 */
E_LEVEL iLoadingLevel = LV_GRAVE1; /* 0x72F6C */
int iVoiceLoadingSituation; /* 0x773F4 */
int nVoiceCandidates; /* 0x773E4 */
int nVoiceCooldown; /* 0x773E8 */
int bVoiceLoading; /* 0x773F0 */
int bVoiceSituationChanged; /* 0x77404 */
int iVoiceCandidateHead; /* 0x773E0 */
int aiVoiceCandidateFile[32]; /* 0x828B4 */
int aiVoiceCandidateSituation[32]; /* 0x82934 */
int bVoicePlaying; /* 0x77400 */
int iVoiceSituation; /* 0x77408 */
int bIdleAnimsLoading; /* 0x77168 */
int iIdleAnimsPart; /* 0x7716C */
LevelPart *pIdleAnimsPart; /* 0x77160 */
ParallaxSlot aParallaxSlots[8]; /* 0x735C0 */
int iLevelSelectRow; /* 0x7331C */
int iBreathSpread; /* 0x797C4 */
int iFaceTurnTarget; /* 0x797DC */
uint uConveyorTimer; /* 0x79454 */
uint uInWaterTimer; /* 0x79434 */
int iWallHitXVel; /* 0x784F8 */
int bWallAhead; /* 0x784F4 */
GXPlayer *pWaterCheckPlayer; /* 0x79438 */
GXPlayer *pConveyorPlayer; /* 0x79458 */
uint uClimbObjectTick; /* 0x794E4 */
int bLandedOnTile; /* 0x78508 */
int bTurnErrorContinue; /* 0x79800 */
int bOnConveyor; /* 0x7945C */
uint uFacePlatformTimer; /* 0x797C8 */
uint uRandomSeed; /* 0x72D98 */
uint uRandomSeed32; /* 0x72D94 */
int bGuideTurnOnTvShown; /* 0x7C8A0 */
IntPoint aMapTrail[4]; /* 0x7C6F4 */
int iMapWarpState; /* 0x7C9EC */
int iMapWarpTv; /* 0x7C9F0 */
int bMapJumpingIn; /* 0x7CA54 */
int nMapJumpTicks; /* 0x7CA04 */
int bGuideControlsShown; /* 0x7C8A4 */
int nMapWarpTimer; /* 0x7C9F4 */
int iBarScrollFrame; /* 0x7C85C */
int iMapJumpScaleStep; /* 0x7CA00 */
int iMapPathStartX; /* 0x7C728 */
int iMapPathStartY; /* 0x7C72C */
int bGuideEnterLevelShown; /* 0x7C9FC */
int nMapPathPointsPerTick; /* 0x7C724 */
int bMapPlayerPlaced; /* 0x7C9E8 */
int iLaserPixcIndex; /* 0x7C9E4 */
int bRemoteBarBusy; /* 0x7C720 */
Platform oMapPath; /* 0x83C98 */
int nMapTrailFilled; /* 0x7C6F0 */
byte *pRezOnHit; /* 0x7BCF8 */
GXObject *pRezThrownRemote; /* 0x7BC90 */
GXObject *pRezBoss; /* 0x7BC8C */
int aiOldZoomXHistory[8]; /* 0x7BD20 */
int aiOldZoomYHistory[8]; /* 0x7BD60 */
int iRezOldDepth; /* 0x7BF74 */
int iZoomViewBottom; /* 0x7BD1C */
byte *pRezNextPhase; /* 0x7BCF4 */
int aiZoomCentreYHistory[16]; /* 0x7BDE0 */
int aiZoomCentreXHistory[16]; /* 0x7BDA0 */
GXAniScript oRezEventContext; /* 0x7BF54 */
int iRezBeamX1; /* 0x7BF40 */
int iRezBeamX0; /* 0x7BF38 */
int iRezBeamY1; /* 0x7BF44 */
int iRezBeamY0; /* 0x7BF3C */
int iZoomViewLeft; /* 0x7BD10 */
int iZoomViewTop; /* 0x7BD18 */
int iZoomViewRight; /* 0x7BD14 */
int aZoomHistory[16]; /* 0x7BEE0 */
int bBreathHitWall; /* 0x77C08 */
ushort auPulsePlut[NUM_PLUT_COLOURS]; /* 0x7ADB0 */
GXAniScript RemovedScriptCtx;
GXAniScript EventScriptCtx; /* 0x7AD88 */
int bScriptTraceEnabled; /* 0x7ACD0 */
GXAniScript ClidScriptCtx; /* 0x7AD68 */
E_OBJTYPE iScriptTraceType = OBT_SCENERY; /* 0x7ACD4 */
int iPlatformSpinAngle; /* 0x7A590 */
uint uFlyComboTick; /* 0x7A680 */
int iFlyComboTimer; /* 0x7A67C */
int nFliesInARow;
byte bScriptCarry;
byte bScriptOverflow;
int iScriptAcc;
byte bScriptZero;
byte bScriptNegative;
int iScriptTemp;
int nRezOutsInARow; /* 0x77388 */
uint uLastRezOutTime; /* 0x77384 */
uint uRezStaticTime; /* 0x77310 */
ushort auRezPlut[NUM_PLUT_COLOURS]; /* 0x77314 */
GXObject *apTurtleNeck[NUM_NECK_PARTS]; /* 0x7BFA4 */
GXObject *pTurtle; /* 0x7BF8C */
GXObject *pTurtleHead; /* 0x7BF88 */
int nSunSnakeTicks; /* 0x7BBC0 */
int iSunSnakeDistance;
SunSnakeTrail aSunSnakeTrail[8]; /* 0x82E8C */
int iSunSnakeAngle;
int nSunSnakeEndTicks; /* 0x7BC80 */
int aaSunSnakeStages[8][3]; /* 0x7BBE8 */
SunSnake *apSunSnakeParts[8]; /* 0x7BBC4 */
IntPoint aSunSnakeVisibleHoles[5]; /* 0x7BB98 */
int iSunSnakeSpeed;
int iSunSnakeAccl;
int aaSunSnakeHeights[8][4]; /* 0x82F0C */
int iSunSnakeState; /* 0x7BBE4 */
int iSunSnakeStartX; /* 0x7BC70 */
int iSunSnakeTravelled;
int iSunSnakeStartY; /* 0x7BC74 */
int bSunSnakeHit; /* 0x7BC78 */
SunSnake *pSunSnakeHead;
int nRedPulsesOnScreen; /* 0x773B4 */
int iLightningNext; /* 0x773CC */
GXObject *pRedPulseController; /* 0x773A8 */
int nLightningTicks; /* 0x773C8 */
int anThunderTime[4]; /* 0x773B8 */
GXObject *pFirstFlame; /* 0x773AC */
int aiRainDropFrame[64]; /* 0x823B4 */
int aiRainDropVelY[64]; /* 0x827B4 */
int aiRainDropX[64]; /* 0x824B4 */
int aiRainDropVelX[64]; /* 0x826B4 */
int aiRainDropY[64]; /* 0x825B4 */
int abRainDropActive[64]; /* 0x822B4 */
int nMorphinaEndTicks; /* 0x7C1AC */
int iSkullRadiusVel; /* 0x7C188 */
int bSkullsRise; /* 0x7C160 */
int iSkullRadiusAccl; /* 0x7C18C */
int bSkullsShoot; /* 0x7C174 */
int bSkullsOrbit; /* 0x7C168 */
int iWheelSpinAccl; /* 0x7C1D8 */
int iSkullFallVel; /* 0x7C180 */
int iSkullFallAccl; /* 0x7C184 */
int bSkullsFall; /* 0x7C170 */
int bWheelStopping; /* 0x7C1A8 */
CyanSkull *apCyanSkulls[6]; /* 0x7C1B8 */
int iWheelSpinMax; /* 0x7C1A0 */
int bSkullsTilt; /* 0x7C164 */
GXObject *pSkullWheel; /* 0x7C1B4 */
int iWheelSpin; /* 0x7C19C */
GXObject *pMorphinaRemote; /* 0x7C1D0 */
Morphina *pMorphina; /* 0x7C1B0 */
int bWheelSpins; /* 0x7C1A4 */
int iSkullOffsetY; /* 0x7C17C */
int bSkullsWaitForAim; /* 0x7C178 */
uint uStaticPlutTime; /* 0x77190 */
char *pszGuideTurnOnTV;
char *pszGuideControls;
char *pszGuideEnterLevel;
int iMusicVolume = 160; /* 0x72AB8: 0-256 */
int iScriptFuncValue;
GXObject *pScriptCreator;
byte *pRezSequence; /* 0x7BC88 */
GXAniScript aBossScripts[46]; /* 0x82F8C */
int iWallHitPoints; /* 0x74A6C */
int bTileHitInFront; /* 0x74A78 */
int iWallHitY; /* 0x74A74 */
int iWallProbePoints; /* 0x74A68 */
int bJumpPowerUp; /* 0x784D4 */
int iPlayerSoundRequest; /* 0x7835C */
int bWalkGroundChecked; /* 0x78510 */
int bLookupInputDone; /* 0x78514 */
E_POWERUP iActivatingPowerUp = PU_EXTRA_LIFE; /* 0x78384 */
int nJumpSparkleTimer; /* 0x784D8 */
int bDrawFaceShadow; /* 0x78360 */
int bPushInputDone; /* 0x78518 */
int iBreathElement; /* 0x7836C */
int bPowerUpAnimRunning; /* 0x78388 */
int bInvincibilityPowerUp; /* 0x784DC */
int bStandInputDone; /* 0x7850C */
int bNoFaceGrab; /* 0x78378 */
int bBreathReady; /* 0x78368 */
int nPowerUpAnimTimer; /* 0x78390 */
int iBreathSparkPos; /* 0x78374 */
int bPowerUpAnimPending; /* 0x78380 */
int iPowerUpAnimStep; /* 0x7838C */
int iPlayerFeetOffset; /* 0x79460 */
int bIdleAfterRezIn; /* 0x78504 */
int bSpeedPowerUp; /* 0x7839C */
int iBreathColour; /* 0x78370 */
int iLevelSelectMenu;
PadButtons abPadHeld; /* 0x72E64 */
PadButtons abPadPressed; /* 0x72E70 */
PadButtons abPad2Held; /* second pad, for the functions of the developers */
PadButtons abPad2Pressed;
int iPadDirection; /* 0x72E7C */
uint uPadState; /* 0x72E9C */
uint uJumpHeld; /* 0x72EA0 */
int iVoiceBufferSituation; /* 0x773F8 */
int iBossTallyVariant; /* 0x72F64 */
int iLevelVoiceSituation; /* 0x72F60 */
M1Tile aLevelTiles[NUM_LEVEL_TILES]; /* 0x7FF54 */
int iScore; /* 0x7AC00 */
int iBumperChain; /* 0x7C054 */
BumperFlash *apBumperFlash[4]; /* 0x7C044 */
GXLoadObject *apBreakableLoadData[4]; /* 0x7CA60 */
GXLoadObject *pSandLoadData; /* 0x7CA74 */
GXLoadObject *apMsgBoxLoadData[4]; /* 0x7CA78 */
GXLoadObject *pSplashLoadData; /* 0x7CA70 */
byte abLevelRemotes[144]; /* 0x82DFC */
byte abBarRemoteFrame[144]; /* 0x82CDC */
E_LVPROGRESS abLevelProgress[144]; /* 0x82B2C */
byte abBarRemote[144]; /* 0x82BBC */
uint auHeldRemotes[6]; /* 0x7AB44 */
byte abBarRemoteFrameDelay[144]; /* 0x82D6C */
char abReachedCheckpoints[144]; /* 0x82C4C */
GXObject *paGXObjects; /* 0x74B1C */
int nActiveObjects; /* 0x74B24 */
ListType lstVacantGXObjects; /* 0x74B28 */
ListType lstReservedGXObjects;
int bBlockSwitch1; /* 0x73070 */
int nBlockSwitch1Flips; /* 0x7307C */
int nBlockSwitch2Flips; /* 0x73080 */
int bBlockSwitch3; /* 0x73078 */
int bBlockSwitch2; /* 0x73074 */
int nBlockSwitch3Flips; /* 0x73084 */
int bIntroduceAllImmediate; /* 0x770F4 */
int iScriptGlobal87;
int nPowerUpAnimFreeze; /* 0x78358 */
GXObject *pTouchedSolid; /* 0x782AC */
int bGodMode; /* 0x78310 */
int bPlayerLanded; /* 0x78334 */
GXPlayer *pPlayer; /* 0x782BC */
int iLaunchYVel; /* 0x78340 */
int iLastPlayerState; /* 0x78320 */
int iFlies; /* 0x78314 */
int iStartDoorX; /* 0x782EC */
int iStartDoorY; /* 0x782F0 */
GXObject *pSolidContact1; /* 0x782B8 */
int bMouthFull; /* 0x782C8 */
int iHealthPoints; /* 0x78304 */
byte abFaceBottom[4]; /* 0x7853C */
int bSuction; /* 0x7851C */
int bLaunched; /* 0x78348 */
int iDoorPosX; /* 0x782E4 */
int iDoorPosY; /* 0x782E8 */
int iSuctionY; /* 0x78528 */
GXObject *pMouthObject; /* 0x782C4 */
int iTubeEntryDir; /* 0x7852C */
int bHurtFreeze; /* 0x78354 */
int iSuctionX; /* 0x78524 */
byte abFaceLeft[4]; /* 0x78540 */
int bAltHitboxActive; /* 0x78330 */
int bRestoreStoredPowerUp; /* 0x7832C */
int nPlayerBubbles; /* 0x782F4 */
int bPlayerOnFaceWall; /* 0x78338 */
int bSuctionPull; /* 0x78530 */
int iTouchedSolidSide; /* 0x782B0 */
GXObject *pClimbObject; /* 0x782A8 */
byte abFaceRight[4]; /* 0x78544 */
byte abFaceTop[4]; /* 0x78538 */
int bLaunchRequest; /* 0x7833C */
GXObject *pSolidContact0; /* 0x782B4 */
int nHurtFreezeTimer; /* 0x78350 */
int iLaunchHoldFrames; /* 0x78344 */
int bSuctionNear; /* 0x78520 */
int iLaunchXVel; /* 0x7834C */
GXObject *pEatenObject; /* 0x782C0 */
int bGameDrawingDisabled; /* 0x78324 */
int iBounceRequest; /* 0x78534 */
ListType alstActiveObjs[10];
int bSavedVoiceEnabled; /* 0x72AA8 */
int iPreservedPlayerY; /* 0x72994 */
int iPreservedPlayerX; /* 0x72990 */
RM_Map *pObjectMap;
int iCamPlayerYOffset; /* 0x729C4 */
int iParallaxX; /* 0x72988 */
int iCameraShakeY; /* 0x729CC */
E_LEVEL iBonusFallbackLev = LV_GRAVE1; /* 0x72AE4 */
int bSkipLevelFadeIn; /* 0x72B48 */
int iPaused;
uint uBackgroundColor; /* 0x72B40 */
int bLevelLoaded; /* 0x72B18 */
int bPlayingLoadScene; /* 0x72AF0 */
int bWorldMapMode; /* 0x72AFC */
E_LEVEL iCurrentLevel = LV_GRAVE1; /* 0x72B04 */
void *pDemoPlaybackBuffer; /* 0x7CEDC */
int bLoadMapOnly; /* 0x72AF4 */
E_APPSTATE iAppState = APP_LOGO_VIDEO; /* 0x72AF8 */
int iCameraXFloored; /* 0x729A0 */
int iParallaxY; /* 0x7298C */
int iPrevCameraY; /* 0x729BC */
int iIdleAnimsOverride; /* 0x72B54 */
int iCamPlayerXOffset; /* 0x729C0 */
int iCameraYFloored; /* 0x729A4 */
int bWorldDirOpen; /* 0x72AEC */
M1Level *pLevData; /* 0x72958 */
int bBackgroundStatic; /* 0x72B44 */
int abBonusEntered[7]; /* 0x72AC0 */
M1Level mainLevel;
CDIO_Directory worldDirectory;
int iPrevCameraX; /* 0x729B8 */
int bCameraFollowEnabled; /* 0x72970 */
int iMusicPlaying; /* 0x72968 */
int bPlayingDemo; /* 0x72A9C */
GXLoadObject *pIdleAnims; /* 0x728E8 */
int iLevelMusic; /* 0x72964 */
int iBonusFallbackDoor; /* 0x72AE0 */
int iCameraY; /* 0x7299C */
int bTileDrawingDisabled; /* 0x72B20 */
int bObjDrawingEnabled; /* 0x72B28 */
int bLevelDirOpen; /* 0x72AE8 */
int iBufferedCameraY; /* 0x729B4 */
int iCameraDeltaX; /* 0x729A8 */
int iCameraDeltaY; /* 0x729AC */
int iCameraX; /* 0x72998 */
int bInLevelSequence; /* 0x72B30 */
int bIntroducingObjectsLock; /* 0x72B3C */
M1Level loadSceneLevel;
E_LEVEL iPrevLevel = LV_GRAVE1; /* 0x72B0C */
ObjectIntroTracker **apObjIntroLists; /* 0x7295C */
E_EXITTRANS eExitTransition = ET_TV_STATIC; /* 0x72B4C */
int bQuitGame;
/* "New game" of the menu bar: stays set until the title is there */
bool bNewGameRequested;
int iLevelRespawnMusic; /* 0x72960 */
int iCameraShakeX; /* 0x729C8 */
E_LEVEL iPlayingLevel = LV_GRAVE1; /* 0x72B08 */
int iBufferedCameraX; /* 0x729B0 */
int iBonusReturnDoor; /* 0x72ABC */
CDIO_Directory levelDirectory;
int bParallaxFollowsCamera; /* 0x72974 */
int bInBonusLev; /* 0x72ADC */
int bStartDemo; /* 0x72AA0 */
uint uTimer; /* 0x72B00 */
int bParallaxEnabled; /* 0x72B24 */
int bIntroducingObjectsDisabled; /* 0x72B60 */
GXLoadObject *pPlayerObjectLoadData; /* 0x728E4 */
int iVoiceSituationOverride; /* 0x72B50 */
int iTxtDrawY; /* 0x7D248 */
int iTxtDrawX; /* 0x7D244 */
FONTType *pLoadedFontType; /* 0x7D240 */
int bFading; /* 0x7CB3C */
int iStaticPalette; /* 0x731EC */

/* Drawing */
GexCel aCels[MAX_CELS]; /* 0x86E08 */
GexCel *pNextCel = aCels; /* 0x7D150 */
GexCel *pCelsForPause; /* 0x728F0 */
int iBackScreen; /* 0x7D1DC */
int iFrontScreen; /* 0x7D1E0 */
uint uLastClearColour = NO_CLEAR_COLOUR; /* 0x7D1D0 */
static uint auStaticNoiseWhite[8] = {
    0x00000000, 0x00007fff, 0x7fff0000, 0x7fff7fff, 0x00003def, 0x3def0000, 0x3def3def, 0x3def7fff
}; /* 0x731F0 */
static uint auStaticNoiseDark[8] = {
    0x00000000, 0x00001ce7, 0x1ce70000, 0x1ce71ce7, 0x00000c63, 0x0c630000, 0x0c630c63, 0x0c631ce7
}; /* 0x73210 */
static uint auStaticNoiseRed[8] = {
    0x220c3735, 0x37357fff, 0x7fff220c, 0x7fff7fff, 0x220c4210, 0x42103735, 0x42104210, 0x42107fff
}; /* 0x73230 */
uint *apStaticNoiseColours[3] = {auStaticNoiseWhite, auStaticNoiseDark, auStaticNoiseRed}; /* 0x73250 */
PalEntry aPalCurrent[NUM_PAL_ENTRIES]; /* 0x83E88 */
PalEntry aPalTarget[NUM_PAL_ENTRIES]; /* 0x84008 */
PalEntry aPalStep[NUM_PAL_ENTRIES]; /* 0x84188 */
int bPalFadeInWait; /* 0x7CB38 */

/* The picture turns and shrinks into a TV */
int bPortalEffect; /* 0x72A1C */
int iPortalXScale; /* 0x72A20 */
int iPortalYScale; /* 0x72A24 */
int iPortalAngle; /* 0x72A28 */
int iPortalScreenX; /* 0x72A2C */
int iPortalScreenY; /* 0x72A30 */
int iPortalOffsetX; /* 0x72A34 */
int iPortalOffsetY; /* 0x72A38 */

/* The bigfile */
static CDIO_Directory rootDirectory;
CDIO_Directory *pRootDirectory = &rootDirectory;
int iSaveSlot = -1; /* 0x7C6E0: slot of the running game, -1 = none */
int bSavingDisabled; /* 0x7C6E4 */
int anSaveSlotRemotes[3]; /* 0x7C4E4: remotes on each tape */
int aiSplashFiles[2] = {241, -1}; /* 0x72C14: pictures at the start */
int iPassTitleShift; /* 0x7C23C: Gex flies higher and higher over the title */
int anLevelSelectRows[2] = {COUNT_OF(aLevelSelectMain), COUNT_OF(aLevelSelectPlanetX)}; /* 0x735B0 */
int bPausePressed; /* 0x78328 */
int iPlayerDrawXOffset; /* 0x781E0 */
