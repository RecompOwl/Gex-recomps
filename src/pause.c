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
    int cosPart1;
    int sinPart1;
    int cosPart2;
    int sinPart2;
    uint quarter5;
    int cosPart3;
    int sinPart3;
    int cosPart4;
    int sinPart4;
    E_OB flags;
    int textWidth;
    int n;
    uint angle8;
    uint sideAngle;
    uint side8;
    int nRestore;
    uint sign2;
    uint sign1;
    uint sign4;
    int *sinTable2;
    uint sign3;
    uint *pPixc;
    uint *pSrc;
    int iPaw;
    uint *pSaved;
    uint *pDst;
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
    pSrc = (uint *)player;
    pDst = (uint *)&savedPlayer;
    for (n = 0x81; n != 0; n--) {
        *pDst = *pSrc;
        pSrc++;
        pDst++;
    }
    /* first paused frame: stop music; 3DO-style paw trail starts after 0x1518 frames (~3 min) */
    if (bPauseScreenFirstFrame != 0) {
        bPauseScreenFirstFrame = 0;
        SND_StopMusic();
        M1_PawTrailRespawn();
        iPawTrailHead = 0;
        nPawTrailLen = 0;
        nPawTrailTimer = 5400;
    }
    if ((bPauseScreenFirstFrame == 0) && (abPadPressed.pause != '\0')) {
        abPadPressed.pause = '\0';
        bPauseScreenExit = 1;
    }
    /* unpause: unfreeze the scene and resume music */
    if (bPauseScreenExit != 0) {
        bPauseScreenExit = 0;
        bGameDrawingDisabled = 0;
        bPauseScreenFirstFrame = 1;
        iFreezeTime--;
        SND_ResumeMusic();
        goto sw_default;
    }
    /* trail head left the 320x240 screen: respawn at an edge */
    if ((((iPawTrailX < 0) || (0x13fffff < iPawTrailX)) || (iPawTrailY < 0)) || (0xefffff < iPawTrailY)) {
        M1_PawTrailRespawn();
    }
    /* step the trail: move forward along the heading (inlined sin/cos lookups) */
    if (nPawTrailTimer < 1) {
        angleHi = iPawTrailAngle & 0xffff0000;
        angle8 = iPawTrailAngle >> 0x10;
        if ((int)angleHi < 0) {
            if ((int)angleHi < -0x1000000) {
                sign1 = (int)-angle8 >> 0x1f;
                quarter1 = ((-angle8 ^ sign1) - sign1 & 0xff ^ sign1) - sign1;
                if (quarter1 < 0x81) {
                    if (quarter1 < 0x41) {
                        negSin = aiSinQuarter[quarter1];
                    }
                    else {
                        negSin = aiSinQuarter[128 - quarter1];
                    }
                }
                else if (quarter1 + -0x80 < 0x41) {
                    negSin = -aiSinQuarter[quarter1 - 128];
                }
                else {
                    negSin = -aiSinQuarter[256 - quarter1];
                }
            }
            else if ((int)angleHi < -0x800000) {
                if ((int)(-0x80 - angle8) < 0x41) {
                    negSin = -aiSinQuarter[-128 - angle8];
                }
                else {
                    negSin = -aiSinQuarter[angle8 + 256];
                }
            }
            else {
                if (-0x400001 < (int)angleHi) {
                    sinTable = aiSinQuarter;
                    goto LAB_0041c243;
                }
                negSin = aiSinQuarter[angle8 + 128];
            }
LAB_0041c24e:
            sin = -negSin;
        }
        else if ((int)angleHi < 0x1000001) {
            if (0x800000 < (int)angleHi) {
                if ((int)(angle8 - 0x80) < 0x41) {
                    negSin = aiSinQuarter[angle8 - 128];
                }
                else {
                    sinTable = (aiSinQuarter + 256);
LAB_0041c243:
                    negSin = sinTable[-angle8];
                }
                goto LAB_0041c24e;
            }
            if ((int)angleHi < 0x400001) {
                sin = aiSinQuarter[angle8];
            }
            else {
                sin = aiSinQuarter[128 - angle8];
            }
        }
        else {
            sign2 = iPawTrailAngle >> 0x1f;
            quarter2 = ((angle8 ^ sign2) - sign2 & 0xff ^ sign2) - sign2;
            if (0x80 < quarter2) {
                if (quarter2 + -0x80 < 0x41) {
                    negSin = aiSinQuarter[quarter2 - 128];
                }
                else {
                    negSin = aiSinQuarter[256 - quarter2];
                }
                goto LAB_0041c24e;
            }
            if (quarter2 < 0x41) {
                sin = aiSinQuarter[quarter2];
            }
            else {
                sin = aiSinQuarter[128 - quarter2];
            }
        }
        angle90 = angle8 + 0x40;
        if ((int)angle90 < 0) {
            if ((int)angle90 < -0x100) {
                sign3 = (int)(-angle8 - 0x40) >> 0x1f;
                quarter3 = ((-angle8 - 0x40 ^ sign3) - sign3 & 0xff ^ sign3) - sign3;
                if (quarter3 < 0x81) {
                    if (quarter3 < 0x41) {
                        negCos = aiSinQuarter[quarter3];
                    }
                    else {
                        negCos = aiSinQuarter[128 - quarter3];
                    }
                }
                else if (quarter3 + -0x80 < 0x41) {
                    negCos = -aiSinQuarter[quarter3 - 128];
                }
                else {
                    negCos = -aiSinQuarter[256 - quarter3];
                }
            }
            else if ((int)angle90 < -0x80) {
                if ((int)(-0xc0 - angle8) < 0x41) {
                    /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                    negCos = -aiSinQuarter[-192 - angle8];
                }
                else {
                    /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                    negCos = -*(int *)("GOB_KeepOutOfTiles: ERROR : Your inside too many things!!!\n" + angle8 * 4 + 0x2c );
                }
            }
            else {
                if (-0x41 < (int)angle90) {
                    sinTable2 = (aiSinQuarter - 64);
                    goto LAB_0041c3a6;
                }
                negCos = aiSinQuarter[angle8 + 192];
            }
LAB_0041c3ad:
            cos = -(int)negCos;
        }
        else if ((int)angle90 < 0x101) {
            if (0x80 < (int)angle90) {
                if ((int)(angle8 - 0x40) < 0x41) {
                    negCos = aiSinQuarter[angle8 - 64];
                }
                else {
                    sinTable2 = (int *)(aiSinQuarter + 192);
LAB_0041c3a6:
                    negCos = *(int *)((int)sinTable2 + angle8 * -4);
                }
                goto LAB_0041c3ad;
            }
            if ((int)angle90 < 0x41) {
                cos = aiSinQuarter[angle8 + 0x40];
            }
            else {
                cos = aiSinQuarter[0x40 - angle8];
            }
        }
        else {
            sign4 = (int)angle90 >> 0x1f;
            quarter4 = ((angle90 ^ sign4) - sign4 & 0xff ^ sign4) - sign4;
            if (0x80 < quarter4) {
                if (quarter4 + -0x80 < 0x41) {
                    negCos = aiSinQuarter[quarter4 - 128];
                }
                else {
                    negCos = aiSinQuarter[256 - quarter4];
                }
                goto LAB_0041c3ad;
            }
            if (quarter4 < 0x41) {
                cos = aiSinQuarter[quarter4];
            }
            else {
                cos = aiSinQuarter[128 - quarter4];
            }
        }
        cosPart1 = UTL_FixMul(cos,0);
        sinPart1 = UTL_FixMul(sin,-iPawTrailStep);
        iPawTrailX += (cosPart1 - sinPart1);
        cosPart2 = UTL_FixMul(cos,-iPawTrailStep);
        sinPart2 = UTL_FixMul(sin,0);
        iPawTrailY += (cosPart2 - sinPart2);
        sideAngle = (-(uint)(bPawTrailSide == 0) & 0x800000) + 0x400000 + iPawTrailAngle & 0xff0000;
        side8 = (int)sideAngle >> 0x10;
        if (sideAngle < 0x1000001) {
            if (0x800000 < sideAngle) {
                if ((int)(side8 - 0x80) < 0x41) {
                    negSinSide = aiSinQuarter[side8 - 128];
                }
                else {
                    negSinSide = aiSinQuarter[256 - side8];
                }
                goto LAB_0041c5b1;
            }
            if (sideAngle < 0x400001) {
                sinSide = aiSinQuarter[side8];
            }
            else {
                sinSide = aiSinQuarter[128 - side8];
            }
        }
        else if (side8 < 0x81) {
            if (side8 < 0x41) {
                sinSide = aiSinQuarter[side8];
            }
            else {
                sinSide = aiSinQuarter[128 - side8];
            }
        }
        else {
            if ((int)(side8 - 0x80) < 0x41) {
                negSinSide = aiSinQuarter[side8 - 128];
            }
            else {
                negSinSide = aiSinQuarter[256 - side8];
            }
LAB_0041c5b1:
            sinSide = -negSinSide;
        }
        side90 = side8 + 0x40;
        if (side90 < 0x101) {
            if (0x80 < side90) {
                if ((int)(side8 - 0x40) < 0x41) {
                    negCosSide = aiSinQuarter[side8 - 64];
                }
                else {
                    negCosSide = aiSinQuarter[192 - side8];
                }
                goto LAB_0041c710;
            }
            if (side90 < 0x41) {
                cosSide = aiSinQuarter[side8 + 0x40];
            }
            else {
                cosSide = aiSinQuarter[0x40 - side8];
            }
        }
        else {
            quarter5 = side90 & 0xff;
            if (quarter5 < 0x81) {
                if (quarter5 < 0x41) {
                    cosSide = aiSinQuarter[quarter5];
                }
                else {
                    cosSide = aiSinQuarter[128 - quarter5];
                }
            }
            else {
                if ((int)(quarter5 - 0x80) < 0x41) {
                    negCosSide = aiSinQuarter[quarter5 - 128];
                }
                else {
                    negCosSide = aiSinQuarter[256 - quarter5];
                }
LAB_0041c710:
                cosSide = -(int)negCosSide;
            }
        }
        cosPart3 = UTL_FixMul(cosSide,0);
        sinPart3 = UTL_FixMul(sinSide,-iPawTrailSideOffset);
        iPawTrailDrawX = (cosPart3 - sinPart3) + iPawTrailX;
        cosPart4 = UTL_FixMul(cosSide,-iPawTrailSideOffset);
        sinPart4 = UTL_FixMul(sinSide,0);
        trailAngle = iPawTrailAngle;
        head = iPawTrailHead;
        drawY = (cosPart4 - sinPart4) + iPawTrailY;
        newSide = (uint)(bPawTrailSide == 0);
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
            if (0 < nPawTrailLen) {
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
    TXT_DrawPrintFP(0xa00000 - textWidth / 2,y,szPaused);
    switch(u8CheatToActivate) {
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
sw_default:
    /* restore the player (rep movsd: player is the copy destination) */
    pSaved = (uint *)&savedPlayer;
    for (nRestore = 0x81; nRestore != 0; nRestore--) {
        (player->gob_node).nd_next = (NodeType *)*pSaved;
        pSaved++;
        player = (GXObject *)&(player->gob_node).nd_prev;
    }
}
