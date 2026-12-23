#include "gex.h"

/* 0x41B750
   Type 214: remembers the object as pHudObject and puts it in front */
void GOB_InitHud(GXObject *obj)
{
    GOB_SetObjectDisplayPriority(obj, 9);
    pHudObject = obj;
}

/* 0x41B770
   Object type 214 draw: score, flies, lives, health paws, stored power-ups, current breath, clock and points
   of a bonus level. Nothing at debug level 1 and higher */
void GOB_DrawHud(GXObject *obj)
{
    int camX1;
    int camX2;
    int camX3;
    E_POWERUP *pStored;
    int camX4;
    int camX5;
    int scoreX;
    int spacing;
    int bonusX;
    int offset;
    int flyX;
    int lifeX;
    int paw;
    int clockX;
    char Buffer[20];
    int digit;
    int digit2;
    int digit3;
    int digit4;
    int digit5;
    GXLoadObject *hudLoadData;
    int kind;

    if (iDebugLevel == 0) {
        obj->gob_flags2 |= OB2_NO_INTERPOLATION;
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + 0x200000;
        if (iScore >= 10000000) {
            iScore = 0x98967f;
        }
        sprintf(Buffer, "%07ld", iScore);
        digit = 0;
        for (scoreX = 0; scoreX < 0x3f0000; scoreX += 0x90000) {
            camX1 = iCameraX + scoreX;
            obj->gob_xpos = camX1 + 0x1c0000;
            obj->gob_currentFrameIndex = Buffer[digit] - 48;
            GOB_DisplayObject(obj);
            digit++;
        }
        if ((uTimer & 1) != 0) {
            /* Fly picture, x 176 */
            iHudFlyFrame++;
        }
        obj->gob_currentFrameGroup = 4;
        obj->gob_currentFrameIndex = iHudFlyFrame;
        obj->gob_xpos = iCameraX + 0xb00000;
        obj->gob_ypos = iCameraY + 0x1f0000;
        obj->gob_xScale = 0xa000;
        obj->gob_yScale = 0xa000;
        obj->gob_angle = 0;
        GOB_DisplayObjectScaleAndRotate(obj);
        iHudFlyFrame = obj->gob_currentFrameIndex;
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + 0x200000;
        /* 100 flies = one life */
        if (iFlies >= 100) {
            iFlies = 0;
            SND_PlaySound2D(123, 0x100);
            nLives++;
        }
        sprintf(Buffer, "%02ld", iFlies);
        digit2 = 0;
        for (flyX = 0; flyX < 0x120000; flyX += 0x90000) {
            camX2 = iCameraX + flyX;
            obj->gob_xpos = camX2 + 0xbe0000;
            obj->gob_currentFrameIndex = Buffer[digit2] - 48;
            GOB_DisplayObject(obj);
            digit2++;
        }
        obj->gob_currentFrameGroup = 1;
        obj->gob_currentFrameIndex = 0;
        obj->gob_xpos = iCameraX + 0x900000;
        obj->gob_ypos = iCameraY + 0x1e0000;
        GOB_DisplayObject(obj);
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + 0x200000;
        if (nLives >= 100) {
            nLives = 99;
        }
        sprintf(Buffer, "%02ld", nLives);
        digit3 = 0;
        for (lifeX = 0x900000; lifeX < 0xa20000; lifeX += 0x90000) {
            camX3 = iCameraX + lifeX;
            obj->gob_xpos = camX3;
            obj->gob_currentFrameIndex = Buffer[digit3] - 48;
            GOB_DisplayObject(obj);
            digit3++;
        }
        /* Paws from x 296 to the left, closer when there are more */
        spacing = nPawContainers * -0x20000 + 0x110000;
        for (pStored = aiStoredPowerUp + 2; pStored >= aiStoredPowerUp; pStored--) {
            if (*pStored >= 0) {
                /* Meant to be 2 pixels, but the unit is 1/65536 pixel: no effect */
                spacing -= 2;
            }
        }
        obj->gob_currentFrameGroup = 2;
        obj->gob_currentFrameIndex = 1;
        obj->gob_ypos = iCameraY + 0x200000;
        obj->gob_xpos = iCameraX + 0x1280000;
        if (nPawContainers > 8) {
            nPawContainers = 8;
        }
        if (iHealthPoints > 8) {
            iHealthPoints = 8;
        }
        paw = 1;
        if (nPawContainers > 0) {
            do {
                if (iHealthPoints < paw) {
                    obj->gob_currentFrameIndex = 0;
                }
                paw++;
                GOB_DisplayObject(obj);
                obj->gob_xpos -= spacing;
            } while (paw <= nPawContainers);
        }
        /* Stored power-ups, each one turning */
        hudLoadData = obj->gob_objectLoadData;
        obj->gob_objectLoadData = pPlayerObjectLoadData;
        obj->gob_currentFrameGroup = 0;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        for (offset = 2; offset >= 0; offset--) {
            kind = aiStoredPowerUp[offset];
            if (kind >= 0) {
                aiStoredIconAngle[offset] += 0x80000;
                obj->gob_currentFrameIndex = kind;
                obj->gob_angle = aiStoredIconAngle[offset] & 0xff0000;
                GOB_DisplayObjectScaleAndRotate(obj);
                obj->gob_xpos -= spacing;
            }
        }
        /* Current breath, blinking. The fourth one shows icon 11 at half size */
        if (iBreathPowerUp > PU_NONE) {
            if (auBreathIconPixc[iBreathIconPixc] == 0) {
                iBreathIconPixc = 0;
            }
            iBreathIconAngle += 0x80000;
            if (iBreathPowerUp == 177) {
                obj->gob_currentFrameIndex = 11;
                obj->gob_xScale = 0x8000;
                obj->gob_yScale = 0x8000;
            }
            else {
                obj->gob_currentFrameIndex = iBreathPowerUp;
                obj->gob_xScale = 0x10000;
                obj->gob_yScale = 0x10000;
            }
            obj->gob_angle = iBreathIconAngle & 0xff0000;
            obj->gob_pixc = auBreathIconPixc[iBreathIconPixc];
            iBreathIconPixc++;
            GOB_DisplayObjectScaleAndRotate(obj);
            obj->gob_pixc = 0;
        }
        obj->gob_objectLoadData = hudLoadData;
        /* Bonus level: clock x 280, points x 30, y 210 */
        if (iBonusState != 0) {
            obj->gob_currentFrameGroup = 3;
            obj->gob_ypos = iCameraY + 0xd20000;
            if (iBonusCountdownClock < 0) {
                iBonusCountdownClock = 0;
            }
            else if (iBonusCountdownClock >= 100) {
                iBonusCountdownClock = 99;
            }
            sprintf(Buffer, "%02ld", iBonusCountdownClock);
            digit4 = 0;
            for (clockX = 0; clockX < 0x120000; clockX += 0x90000) {
                camX4 = iCameraX + clockX;
                obj->gob_xpos = camX4 + 0x1180000;
                obj->gob_currentFrameIndex = Buffer[digit4] - 48;
                GOB_DisplayObject(obj);
                digit4++;
            }
            obj->gob_currentFrameGroup = 1;
            obj->gob_currentFrameIndex = 0;
            obj->gob_xpos = iCameraX + 0x140000;
            obj->gob_ypos = iCameraY + 0xd20000;
            GOB_DisplayObject(obj);
            obj->gob_currentFrameGroup = 3;
            obj->gob_ypos = iCameraY + 0xd20000;
            if (nBonusScore < 0) {
                nBonusScore = 0;
            }
            else if (nBonusScore >= 1000) {
                nBonusScore = 999;
            }
            sprintf(Buffer, "%03ld", nBonusScore);
            digit5 = 0;
            for (bonusX = 0; bonusX < 0x1b0000; bonusX += 0x90000) {
                camX5 = iCameraX + bonusX;
                obj->gob_xpos = camX5 + 0x1e0000;
                obj->gob_currentFrameIndex = Buffer[digit5] - 48;
                GOB_DisplayObject(obj);
                digit5++;
            }
        }
    }
}

/* 0x41BCE0
   Object type 215 init: empty */
void ScorePopupInit(void)
{
}

/* 0x41BCF0
   Object type 215 draw: floating score ("250") or lives ("1UP") */
void ScorePopupDraw(ScorePopup *obj)
{
    int number;
    char text[12];
    char *format;

    if (auScorePopupPixc[obj->spo_colourStep] == 0) {
        GOB_RemoveAnyObject((GXObject *)obj);
        return;
    }
    number = obj->spo_score;
    if (number < 0) {
        number = -number;
        format = "%ldUP";
    }
    else {
        format = szFormatNumber;
    }
    sprintf(text, format, number);
    if (obj->spo_halfWidth == 0) {
        obj->spo_halfWidth = TXT_PixelLength(text) >> 2;
    }
    GOB_MoveY((GXObject *)obj);
    pGobToDrawPrint = (GXObject *)obj;
    TXT_DrawPrintP(obj->gob_xpos - obj->spo_halfWidth - iCameraX, obj->gob_ypos - iCameraY, text);
    pGobToDrawPrint = NULL;
    obj->spo_ticks--;
    if (obj->spo_ticks <= 0) {
        obj->spo_ticks = 2;
        obj->spo_colourStep++;
    }
}

/* 0x41BDE0
   Adds score (or -score lives) and shows it floating at the object */
void GOB_AddScorePopup(GXObject *obj, int score, int dx, int dy)
{
    ScorePopup *popup;

    popup = (ScorePopup *)GOB_AddObject(OBT_SCORE_POPUP, obj->gob_xpos + dx, obj->gob_ypos + dy, pPlayerObjectLoadData);
    if (popup != NULL) {
        popup->gob_flags |= OB_ALLOWYCHANGE;
        popup->gob_maxyVel = 0x7fff0000;
        popup->gob_yVel = -0x20000;
        popup->gob_yAccl = 0x400;
        popup->spo_score = score;
        GOB_PutObjectInfrontOfObject((GXObject *)popup, obj);
        if (score >= 0) {
            iScore += score;
            return;
        }
        /* A negative value means extra lives */
        if (nLives < 99) {
            nLives -= score;
        }
    }
    if (score < 0) {
        return;
    }
    iScore += score;
}

/* 0x41BE80
   Adds the object type's own points (gdat_points) */
void GOB_AddObjectScore(GXObject *obj, int dx, int dy)
{
    GOB_AddScorePopup(obj, aObjectTypeTable[obj->gob_type].gdat_points, dx, dy);
}

/* 0x41BEB0
   Pause screen: the paw trail starts again at a random edge, walking into the screen */
void M1_PawTrailRespawn(void)
{
    uint edge;

    /* Starts at a random edge, walking into the screen */
    edge = UTL_ReallyRandom32();
    switch (edge & 3) {
    case 0:
        iPawTrailX = 0;
        iPawTrailY = UTL_ReallyRandom(240) << 16;
        iPawTrailAngle = (UTL_ReallyRandom(96) + 0x10) * 0x10000;
        break;
    case 1:
        iPawTrailX = 0x13f0000;
        iPawTrailY = UTL_ReallyRandom(240) << 16;
        iPawTrailAngle = (UTL_ReallyRandom(96) + 0x90) * 0x10000;
        break;
    case 2:
        iPawTrailX = UTL_ReallyRandom(320) << 16;
        iPawTrailY = 0;
        iPawTrailAngle = (UTL_ReallyRandom(96) - 0x30) * 0x10000;
        break;
    case 3:
        iPawTrailX = UTL_ReallyRandom(320) << 16;
        iPawTrailY = 0xef0000;
        iPawTrailAngle = (UTL_ReallyRandom(96) + 0x50) * 0x10000;
        break;
    default:;
    }
    nPawTrailTimer = 0;
    iPawTrailAngle &= 0xff0000;
}
