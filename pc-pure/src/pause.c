#include "gex.h"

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

/* The cheats of the pause screen; the game goes on after them */
static void M1_RunPauseCheat(void)
{
    switch (u8CheatToActivate) {
    case CHEAT_99_LIVES:
        nLives = MAX_LIVES;
        nFixedLivesCnt = 1;
        break;
    case CHEAT_FIRE_BREATH:
        iPowerUp = PU_FIRE_BREATH;
        break;
    case CHEAT_ICE_BREATH:
        iPowerUp = PU_ICE_BREATH;
        break;
    case CHEAT_ELECTRIC_BREATH:
        iPowerUp = PU_ELECTRIC_BREATH;
        break;
    case CHEAT_SPEED:
        iPowerUp = PU_SPEED;
        break;
    case CHEAT_SUPER_JUMP:
        iPowerUp = PU_SUPER_JUMP;
        break;
    case CHEAT_INVINCIBILITY:
        bInvincibilityCheatEnabled = 1;
        break;
    default:
        return;
    }
    u8CheatToActivate = CHEAT_NONE;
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
        SND_StopMusic();
        M1_PawTrailRespawn();
        iPawTrailHead = 0;
        nPawTrailLen = 0;
        /* The paw prints of the 3DO version start after three minutes */
        nPawTrailTimer = 3 * 60 * TICKS_PER_SECOND;
    }
    if (bPauseScreenFirstFrame == 0 && abPadPressed.pause != 0) {
        abPadPressed.pause = 0;
        bPauseScreenExit = 1;
    }
    if (bPauseScreenExit != 0) {
        /* Go on: unfreeze the scene and play the music again */
        bPauseScreenExit = 0;
        bGameDrawingDisabled = 0;
        bPauseScreenFirstFrame = 1;
        iFreezeTime--;
        SND_ResumeMusic();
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
    TXT_DrawPrintFP(SCREEN_MIDDLE_X - TXT_PixelLength("P A U S E D") / 2, GEX_POS(110), "P A U S E D");
    M1_RunPauseCheat();
    *player = savedPlayer;
}
