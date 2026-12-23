#include "gex.h"

/* 0x41BFC0
   The pause screen: own loop with paw prints, menu, cheat codes and hints until the game goes on */
void M1_PauseScreen(GXObject *player)
{
    uint angleHi;
    int quarter2;
    int *sinTable;
    int quarter1;
    int quarter4;
    int quarter3;
    uint quarter5;
    int cosPart3;
    int cosPart4;
    int sinPart4;
    E_OB flags;
    int textWidth;
    uint angle8;
    uint sideAngle;
    uint side8;
    uint sign2;
    uint sign1;
    uint sign4;
    int *sinTable2;
    uint sign3;
    uint *pPixc;
    int iPaw;
    int drawY;
    int y;
    GXObject savedPlayer;
    uint sin;
    uint negSin;
    uint sinSide;
    uint newSide;
    uint angle90;
    uint side90;
    int slot;
    uint cos;
    uint cosSide;
    int trailAngle;
    int negSinSide;
    int head;
    int negCos;
    int negCosSide;
    char *szPaused;
    GXLoadObject *pTrailGfx;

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
    /* unpause: unfreeze the scene and resume music */
    if (bPauseScreenExit != 0) {
        bPauseScreenExit = 0;
        bGameDrawingDisabled = 0;
        bPauseScreenFirstFrame = 1;
        iFreezeTime--;
        SND_ResumeMusic();
    }
    else {
        /* trail head left the 320x240 screen: respawn at an edge */
        if (iPawTrailX < 0 || iPawTrailX >= 0x1400000 || iPawTrailY < 0 || iPawTrailY >= 0xf00000) {
            M1_PawTrailRespawn();
        }
        /* step the trail: move forward along the heading (inlined sin/cos lookups) */
        if (nPawTrailTimer <= 0) {
            angleHi = iPawTrailAngle & 0xffff0000;
            angle8 = iPawTrailAngle >> 16;
            if ((int)angleHi < 0) {
                if ((int)angleHi < -0x1000000) {
                    sign1 = (int)-angle8 >> 31;
                    quarter1 = ((((-angle8 ^ sign1) - sign1) & 0xff) ^ sign1) - sign1;
                    if (quarter1 <= 128) {
                        if (quarter1 <= 64) {
                            negSin = aiSinQuarter[quarter1];
                        }
                        else {
                            negSin = aiSinQuarter[128 - quarter1];
                        }
                    }
                    else if (quarter1 - 128 <= 0x40) {
                        negSin = -aiSinQuarter[quarter1 - 128];
                    }
                    else {
                        negSin = -aiSinQuarter[0x100 - quarter1];
                    }
                }
                else if ((int)angleHi < -0x800000) {
                    if ((int)(-0x80 - angle8) <= 0x40) {
                        negSin = -aiSinQuarter[-0x80 - angle8];
                    }
                    else {
                        negSin = -aiSinQuarter[angle8 + 0x100];
                    }
                }
                else {
                    if ((int)angleHi > -0x400001) {
                        sinTable = aiSinQuarter;
                        goto LAB_0041c243;
                    }
                    negSin = aiSinQuarter[angle8 + 0x80];
                }
            LAB_0041c24e:
                sin = -negSin;
            }
            else if ((int)angleHi <= 0x1000000) {
                if ((int)angleHi > 0x800000) {
                    if ((int)(angle8 - 0x80) <= 0x40) {
                        negSin = aiSinQuarter[angle8 - 0x80];
                    }
                    else {
                        sinTable = aiSinQuarter + 0x100;
                    LAB_0041c243:
                        negSin = sinTable[-angle8];
                    }
                    goto LAB_0041c24e;
                }
                if ((int)angleHi <= 0x400000) {
                    sin = aiSinQuarter[angle8];
                }
                else {
                    sin = aiSinQuarter[0x80 - angle8];
                }
            }
            else {
                sign2 = iPawTrailAngle >> 31;
                quarter2 = ((((angle8 ^ sign2) - sign2) & 0xff) ^ sign2) - sign2;
                if (quarter2 > 128) {
                    if (quarter2 - 128 <= 0x40) {
                        negSin = aiSinQuarter[quarter2 - 128];
                    }
                    else {
                        negSin = aiSinQuarter[0x100 - quarter2];
                    }
                    goto LAB_0041c24e;
                }
                if (quarter2 <= 64) {
                    sin = aiSinQuarter[quarter2];
                }
                else {
                    sin = aiSinQuarter[128 - quarter2];
                }
            }
            angle90 = angle8 + 0x40;
            if ((int)angle90 < 0) {
                if ((int)angle90 < -0x100) {
                    sign3 = (int)(-angle8 - 64) >> 31;
                    quarter3 = (((((-angle8 - 0x40) ^ sign3) - sign3) & 0xff) ^ sign3) - sign3;
                    if (quarter3 <= 128) {
                        if (quarter3 <= 64) {
                            negCos = aiSinQuarter[quarter3];
                        }
                        else {
                            negCos = aiSinQuarter[128 - quarter3];
                        }
                    }
                    else if (quarter3 - 128 <= 0x40) {
                        negCos = -aiSinQuarter[quarter3 - 128];
                    }
                    else {
                        negCos = -aiSinQuarter[0x100 - quarter3];
                    }
                }
                else if ((int)angle90 < -0x80) {
                    if ((int)(-0xc0 - angle8) <= 0x40) {
                        /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                        negCos = -aiSinQuarter[-0xc0 - angle8];
                    }
                    else {
                        /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                        negCos = -aiSinQuarter[angle8 + 0x140];
                    }
                }
                else {
                    if ((int)angle90 > -65) {
                        sinTable2 = aiSinQuarter - 64;
                        goto LAB_0041c3a6;
                    }
                    negCos = aiSinQuarter[angle8 + 0xc0];
                }
            LAB_0041c3ad:
                cos = -negCos;
            }
            else if ((int)angle90 <= 0x100) {
                if ((int)angle90 > 0x80) {
                    if ((int)(angle8 - 0x40) <= 0x40) {
                        negCos = aiSinQuarter[angle8 - 0x40];
                    }
                    else {
                        sinTable2 = aiSinQuarter + 192;
                    LAB_0041c3a6:
                        negCos = sinTable2[-angle8];
                    }
                    goto LAB_0041c3ad;
                }
                if ((int)angle90 <= 64) {
                    cos = aiSinQuarter[angle8 + 0x40];
                }
                else {
                    cos = aiSinQuarter[0x40 - angle8];
                }
            }
            else {
                sign4 = (int)angle90 >> 31;
                quarter4 = ((((angle90 ^ sign4) - sign4) & 0xff) ^ sign4) - sign4;
                if (quarter4 > 128) {
                    if (quarter4 - 128 <= 0x40) {
                        negCos = aiSinQuarter[quarter4 - 128];
                    }
                    else {
                        negCos = aiSinQuarter[0x100 - quarter4];
                    }
                    goto LAB_0041c3ad;
                }
                if (quarter4 <= 64) {
                    cos = aiSinQuarter[quarter4];
                }
                else {
                    cos = aiSinQuarter[128 - quarter4];
                }
            }
            iPawTrailX += UTL_FixMul(cos, 0) - UTL_FixMul(sin, -iPawTrailStep);
            iPawTrailY += UTL_FixMul(cos, -iPawTrailStep) - UTL_FixMul(sin, 0);
            sideAngle = ((bPawTrailSide == 0 ? 0xc00000 : 0x400000) + iPawTrailAngle) & 0xff0000;
            side8 = (int)sideAngle >> 16;
            if (sideAngle <= 0x1000000) {
                if (sideAngle > 0x800000) {
                    if ((int)(side8 - 128) <= 0x40) {
                        negSinSide = aiSinQuarter[side8 - 128];
                    }
                    else {
                        negSinSide = aiSinQuarter[0x100 - side8];
                    }
                    goto LAB_0041c5b1;
                }
                if (sideAngle <= 0x400000) {
                    sinSide = aiSinQuarter[side8];
                }
                else {
                    sinSide = aiSinQuarter[128 - side8];
                }
            }
            else if (side8 <= 128) {
                if (side8 <= 64) {
                    sinSide = aiSinQuarter[side8];
                }
                else {
                    sinSide = aiSinQuarter[128 - side8];
                }
            }
            else {
                if ((int)(side8 - 128) <= 0x40) {
                    negSinSide = aiSinQuarter[side8 - 128];
                }
                else {
                    negSinSide = aiSinQuarter[0x100 - side8];
                }
            LAB_0041c5b1:
                sinSide = -negSinSide;
            }
            side90 = side8 + 64;
            if (side90 <= 0x100) {
                if (side90 > 0x80) {
                    if ((int)(side8 - 64) <= 0x40) {
                        negCosSide = aiSinQuarter[side8 - 64];
                    }
                    else {
                        negCosSide = aiSinQuarter[192 - side8];
                    }
                    goto LAB_0041c710;
                }
                if (side90 <= 0x40) {
                    cosSide = aiSinQuarter[side8 + 64];
                }
                else {
                    cosSide = aiSinQuarter[64 - side8];
                }
            }
            else {
                quarter5 = side90 & 0xff;
                if (quarter5 <= 128) {
                    if (quarter5 <= 64) {
                        cosSide = aiSinQuarter[quarter5];
                    }
                    else {
                        cosSide = aiSinQuarter[128 - quarter5];
                    }
                }
                else {
                    if ((int)(quarter5 - 128) <= 0x40) {
                        negCosSide = aiSinQuarter[quarter5 - 128];
                    }
                    else {
                        negCosSide = aiSinQuarter[0x100 - quarter5];
                    }
                LAB_0041c710:
                    cosSide = -negCosSide;
                }
            }
            cosPart3 = UTL_FixMul(cosSide, 0);
            iPawTrailDrawX = cosPart3 - UTL_FixMul(sinSide, -iPawTrailSideOffset) + iPawTrailX;
            cosPart4 = UTL_FixMul(cosSide, -iPawTrailSideOffset);
            sinPart4 = UTL_FixMul(sinSide, 0);
            trailAngle = iPawTrailAngle;
            head = iPawTrailHead;
            drawY = cosPart4 - sinPart4 + iPawTrailY;
            newSide = bPawTrailSide == 0;
            nPawTrailTimer = nPawTrailStepFrames;
            bPawTrailSide = newSide;
            iPawTrailDrawY = drawY;
            if (pHudObject != NULL) {
                aiPawTrailX[iPawTrailHead] = iCameraX + iPawTrailDrawX;
                aiPawTrailAngle[head] = trailAngle;
                aiPawTrailY[head] = iCameraY + drawY;
                if (newSide == 0) {
                    flags = player->gob_flags & ~OB_FLIPX;
                }
                else {
                    flags = player->gob_flags | OB_FLIPX;
                }
                auPawTrailFlags[head] = flags;
                iPawTrailHead++;
                if (iPawTrailHead == 9) {
                    iPawTrailHead = 0;
                }
                if (nPawTrailLen < 9) {
                    nPawTrailLen++;
                }
                /* draw paw prints newest to oldest: the player object is reused with the HUD's paw sprite */
                iPaw = 0;
                if (nPawTrailLen > 0) {
                    pPixc = auPawTrailPixc;
                    slot = iPawTrailHead;
                    do {
                        slot--;
                        if (slot < 0) {
                            slot = 8;
                        }
                        iPaw++;
                        pTrailGfx = pHudObject->gob_objectLoadData;
                        player->gob_currentFrameGroup = 2;
                        player->gob_currentFrameIndex = 1;
                        player->gob_objectLoadData = pTrailGfx;
                        player->gob_xpos = aiPawTrailX[slot];
                        player->gob_ypos = aiPawTrailY[slot];
                        player->gob_angle = aiPawTrailAngle[slot];
                        player->gob_xScale = iPawTrailScale;
                        player->gob_yScale = iPawTrailScale;
                        player->gob_flags = auPawTrailFlags[slot];
                        player->gob_pixc = *pPixc;
                        GOB_DisplayObjectScaleAndRotate(player);
                        pPixc++;
                    } while (iPaw < nPawTrailLen);
                }
            }
        }
        else {
            nPawTrailTimer--;
        }
        /* "P A U S E D" text, then pause-screen cheats */
        szPaused = "P A U S E D";
        y = 0x6e0000;
        textWidth = TXT_PixelLength("P A U S E D");
        TXT_DrawPrintFP(0xa00000 - textWidth / 2, y, szPaused);
        switch (u8CheatToActivate) {
        case CHEAT_99_LIVES:
            nLives = 99;
            nFixedLivesCnt = 1;
            goto LAB_0041c9ca;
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
            bInvincibilityCheatEnabled = 1;
        LAB_0041c9ca:
            u8CheatToActivate = CHEAT_NONE;
            bPauseScreenExit = 1;
        }
    }
    /* restore the player (rep movsd: player is the copy destination) */
    *player = savedPlayer;
}
