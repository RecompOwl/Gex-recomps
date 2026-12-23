#include "gex.h"

/* 0x41BFC0
   The pause screen: own loop with paw prints, menu, cheat codes and hints until the game goes on */
void M1_PauseScreen(GXObject *player)
{
    GXObject savedPlayer;
    int sine;
    int cosine;
    int side;
    int slot;
    int i;

    /* back up the player object; it is used as scratch to draw the trail */
    savedPlayer = *player;
    /* first paused frame: stop music; 3DO-style paw trail starts after 0x1518 frames (~3 min) */
    if (bPauseScreenFirstFrame != 0) {
        bPauseScreenFirstFrame = 0;
        SND_StopMusic();
        M1_PawTrailRespawn();
        iPawTrailHead = 0;
        nPawTrailLen = 0;
        nPawTrailTimer = 5400;
    }
    if (bPauseScreenFirstFrame == 0 && abPadPressed.pause != 0) {
        abPadPressed.pause = 0;
        bPauseScreenExit = 1;
    }
    if (bPauseScreenExit != 0) {
        /* unpause: unfreeze the scene and resume music */
        bPauseScreenExit = 0;
        bGameDrawingDisabled = 0;
        bPauseScreenFirstFrame = 1;
        iFreezeTime--;
        SND_ResumeMusic();
        *player = savedPlayer;
        return;
    }
    /* trail head left the 320x240 screen: respawn at an edge */
    if (iPawTrailX < 0 || iPawTrailX >= GEX_POS(SCREEN_WIDTH) || iPawTrailY < 0 ||
        iPawTrailY >= GEX_POS(SCREEN_HEIGHT)) {
        M1_PawTrailRespawn();
    }
    if (nPawTrailTimer > 0) {
        nPawTrailTimer--;
    }
    else {
        nPawTrailTimer = nPawTrailStepFrames;
        /* step the trail: move forward along the heading */
        sine = UTL_Sin(GEX_ANGLE_STEP(iPawTrailAngle));
        cosine = UTL_Cos(GEX_ANGLE_STEP(iPawTrailAngle));
        iPawTrailX += UTL_FixMul(cosine, 0) - UTL_FixMul(sine, -iPawTrailStep);
        iPawTrailY += UTL_FixMul(cosine, -iPawTrailStep) - UTL_FixMul(sine, 0);
        /* left and right paw in turn, a quarter turn to the side of the heading */
        side = GEX_ANGLE_STEP((bPawTrailSide == 0 ? GEX_ANGLE(270) : GEX_ANGLE(90)) + iPawTrailAngle);
        sine = UTL_Sin(side);
        cosine = UTL_Cos(side);
        iPawTrailDrawX = iPawTrailX + UTL_FixMul(cosine, 0) - UTL_FixMul(sine, -iPawTrailSideOffset);
        iPawTrailDrawY = iPawTrailY + UTL_FixMul(cosine, -iPawTrailSideOffset) - UTL_FixMul(sine, 0);
        bPawTrailSide = bPawTrailSide == 0;
        if (pHudObject != NULL) {
            aiPawTrailX[iPawTrailHead] = iCameraX + iPawTrailDrawX;
            aiPawTrailY[iPawTrailHead] = iCameraY + iPawTrailDrawY;
            aiPawTrailAngle[iPawTrailHead] = iPawTrailAngle;
            auPawTrailFlags[iPawTrailHead] =
                bPawTrailSide == 0 ? player->gob_flags & ~OB_FLIPX : player->gob_flags | OB_FLIPX;
            iPawTrailHead++;
            if (iPawTrailHead == 9) {
                iPawTrailHead = 0;
            }
            if (nPawTrailLen < 9) {
                nPawTrailLen++;
            }
            /* draw paw prints newest to oldest: the player object is reused with the HUD's paw sprite */
            slot = iPawTrailHead;
            for (i = 0; i < nPawTrailLen; i++) {
                slot--;
                if (slot < 0) {
                    slot = 8;
                }
                player->gob_objectLoadData = pHudObject->gob_objectLoadData;
                player->gob_currentFrameGroup = 2;
                player->gob_currentFrameIndex = 1;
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
    }
    /* "P A U S E D" text, then pause-screen cheats */
    TXT_DrawPrintFP(0xa00000 - TXT_PixelLength("P A U S E D") / 2, 0x6e0000, "P A U S E D");
    switch (u8CheatToActivate) {
    case CHEAT_99_LIVES:
        u8CheatToActivate = CHEAT_NONE;
        nLives = 99;
        nFixedLivesCnt = 1;
        bPauseScreenExit = 1;
        break;
    case CHEAT_FIRE_BREATH:
        u8CheatToActivate = CHEAT_NONE;
        iPowerUp = PU_FIRE_BREATH;
        bPauseScreenExit = 1;
        break;
    case CHEAT_ICE_BREATH:
        u8CheatToActivate = CHEAT_NONE;
        iPowerUp = PU_ICE_BREATH;
        bPauseScreenExit = 1;
        break;
    case CHEAT_ELECTRIC_BREATH:
        u8CheatToActivate = CHEAT_NONE;
        iPowerUp = PU_ELECTRIC_BREATH;
        bPauseScreenExit = 1;
        break;
    case CHEAT_SPEED:
        u8CheatToActivate = CHEAT_NONE;
        iPowerUp = PU_SPEED;
        bPauseScreenExit = 1;
        break;
    case CHEAT_SUPER_JUMP:
        u8CheatToActivate = CHEAT_NONE;
        iPowerUp = PU_SUPER_JUMP;
        bPauseScreenExit = 1;
        break;
    case CHEAT_INVINCIBILITY:
        u8CheatToActivate = CHEAT_NONE;
        bInvincibilityCheatEnabled = 1;
        bPauseScreenExit = 1;
        break;
    }
    *player = savedPlayer;
}
