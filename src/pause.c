#include "gex.h"

/* Codes for the pause screen, in the order of E_PAUSECODE */
static const char *const apszPauseCodes[] = {
    "LCDDRACULA",  "LCDRRDBALLD", "LCDBLURBALLD", "LCDRRL",     "LCDRUUURR", "LCDRUBBRR",
    "LCDUUCLRAR", "LCDLRADRL",   "LCDCDDCALR",   "LCDDUAP",    NULL,
};
static InputCodes oPauseCodes = {.icd_codes = apszPauseCodes}; /* 0x7AB14 */

typedef enum E_PAUSECODE {
    PCO_99_LIVES = 1,
    PCO_FIRE_BREATH,
    PCO_ICE_BREATH,
    PCO_ELECTRIC_BREATH,
    PCO_SPEED,
    PCO_SUPER_JUMP,
    PCO_INVINCIBILITY,
    PCO_DEVELOPER,
    PCO_KEEP_SCALE,
    PCO_SCREENSHOTS
} E_PAUSECODE;

/* Moves a point; angle 0 is up */
static void M1_PawTrailMove(int *x, int *y, int angle, int distance)
{
    *x -= UTL_FixMul(UTL_Sin(GEX_ANGLE_STEP(angle)), -distance);
    *y += UTL_FixMul(UTL_Cos(GEX_ANGLE_STEP(angle)), -distance);
}

/* The next paw print of the trail, and draws all of them. Uses the player object for that */
static void M1_PawTrailStep(GXObject *player)
{
    int slot;
    int i;

    M1_PawTrailMove(&iPawTrailX, &iPawTrailY, iPawTrailAngle, iPawTrailStep);
    /* Left and right paw in turn, beside the way */
    iPawTrailDrawX = iPawTrailX;
    iPawTrailDrawY = iPawTrailY;
    M1_PawTrailMove(&iPawTrailDrawX, &iPawTrailDrawY,
                    iPawTrailAngle + (bPawTrailSide == 0 ? GEX_ANGLE(270) : GEX_ANGLE(90)), iPawTrailSideOffset);
    bPawTrailSide = bPawTrailSide == 0;
    if (pHudObject == NULL) {
        return;
    }
    aiPawTrailX[iPawTrailHead] = iCameraX + iPawTrailDrawX;
    aiPawTrailY[iPawTrailHead] = iCameraY + iPawTrailDrawY;
    aiPawTrailAngle[iPawTrailHead] = iPawTrailAngle;
    auPawTrailFlags[iPawTrailHead] = bPawTrailSide == 0 ? player->gob_flags & ~OB_FLIPX : player->gob_flags | OB_FLIPX;
    iPawTrailHead++;
    if (iPawTrailHead == PAW_TRAIL_LENGTH) {
        iPawTrailHead = 0;
    }
    if (nPawTrailLen < PAW_TRAIL_LENGTH) {
        nPawTrailLen++;
    }
    /* From the newest print to the oldest one */
    slot = iPawTrailHead;
    for (i = 0; i < nPawTrailLen; i++) {
        slot--;
        if (slot < 0) {
            slot = PAW_TRAIL_LENGTH - 1;
        }
        player->gob_objectLoadData = pHudObject->gob_objectLoadData;
        player->gob_currentFrameGroup = HUDA_PAWS;
        player->gob_currentFrameIndex = PAW_FULL;
        player->gob_xpos = aiPawTrailX[slot];
        player->gob_ypos = aiPawTrailY[slot];
        player->gob_angle = aiPawTrailAngle[slot];
        player->gob_xScale = iPawTrailScale;
        player->gob_yScale = iPawTrailScale;
        player->gob_flags = auPawTrailFlags[slot];
        player->gob_pixc = auPawTrailPixc[i];
        GOB_DisplayObjectScaleAndRotate(player);
    }
}

/* The codes of the pause screen; the game goes on after them */
static void M1_RunPauseCode(void)
{
    switch (CheckInputCodes(uPadState, &oPauseCodes)) {
    case PCO_99_LIVES:
        nLives = MAX_LIVES;
        nFixedLivesCnt = 1;
        break;
    case PCO_FIRE_BREATH:
        iPowerUp = PU_FIRE_BREATH;
        break;
    case PCO_ICE_BREATH:
        iPowerUp = PU_ICE_BREATH;
        break;
    case PCO_ELECTRIC_BREATH:
        iPowerUp = PU_ELECTRIC_BREATH;
        break;
    case PCO_SPEED:
        iPowerUp = PU_SPEED;
        break;
    case PCO_SUPER_JUMP:
        iPowerUp = PU_SUPER_JUMP;
        break;
    case PCO_INVINCIBILITY:
        bInvincibilityCheatEnabled = 1;
        break;
    case PCO_DEVELOPER:
        /* The functions of the developers, most of them on a second pad */
        bDebugMessages = 1;
        bPad2Rotates = 1;
        bPad2ScalesGex = 1;
        bSkewWithStart = 1;
        bExitWithStartStop = 1;
        bPad2GivesPowerUps = 1;
        bPad2FreezesScroll = 1;
        break;
    case PCO_KEEP_SCALE:
        /* Gex keeps his size in the next level */
        bResetPlayerScale = 0;
        break;
    case PCO_SCREENSHOTS:
        bScreenshotsEnabled = 1;
        break;
    default:
        return;
    }
    bPauseScreenExit = 1;
}

/* 0x41BFC0
   The pause screen, one frame: paw prints, text and cheat codes until the game goes on */
void M1_PauseScreen(GXObject *player)
{
    GXObject savedPlayer;

    /* The player object is used to draw the paw prints */
    savedPlayer = *player;
    if (bPauseScreenFirstFrame != 0) {
        bPauseScreenFirstFrame = 0;
        SND_SetMusicVolume(iMusicVolume / 2);
        M1_PawTrailRespawn();
        iPawTrailHead = 0;
        nPawTrailLen = 0;
        /* The paw prints start after three minutes */
        nPawTrailTimer = 3 * 60 * TICKS_PER_SECOND;
    }
    if (bPauseScreenFirstFrame == 0 && abPadPressed.pause != 0 && abPadHeld.rightShift == 0) {
        abPadPressed.pause = 0;
        bPauseScreenExit = 1;
    }
    if (bPauseScreenExit != 0) {
        /* Go on: unfreeze the scene and play the music again */
        bPauseScreenExit = 0;
        bGameDrawingDisabled = 0;
        bPauseScreenFirstFrame = 1;
        iFreezeTime--;
        SND_SetMusicVolume(iMusicVolume);
        *player = savedPlayer;
        return;
    }
    /* The trail has left the screen: a new one starts at an edge */
    if (iPawTrailX < 0 || iPawTrailX >= GEX_POS(SCREEN_WIDTH) || iPawTrailY < 0 ||
        iPawTrailY >= GEX_POS(SCREEN_HEIGHT)) {
        M1_PawTrailRespawn();
    }
    if (nPawTrailTimer > 0) {
        nPawTrailTimer--;
    }
    else {
        nPawTrailTimer = nPawTrailStepFrames;
        M1_PawTrailStep(player);
    }
    if (nPawTrailLen < PAW_TRAIL_LENGTH) {
        TXT_DrawPrintFP(GEX_POS(133), GEX_POS(110), "P A U S E");
    }
    M1_RunPauseCode();
    *player = savedPlayer;
}
