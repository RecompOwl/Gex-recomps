#include "gex.h"

/* 0x41B750
   Type 214: remembers the object as pHudObject and puts it in front */
void GOB_InitHud(GXObject *obj)
{
    GOB_SetObjectDisplayPriority(obj,9);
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
    char Buffer [20];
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
        if (9999999 < iScore) {
            iScore = 9999999;
        }
        scoreX = 0;
        sprintf(Buffer,"%07ld",iScore);
        digit = 0;
        do {
            camX1 = iCameraX + scoreX;
            scoreX += 0x90000;
            obj->gob_xpos = camX1 + 0x1c0000;
            obj->gob_currentFrameIndex = Buffer[digit] + -0x30;
            GOB_DisplayObject(obj);
            digit++;
        } while (scoreX < 0x3f0000);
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
        if (99 < iFlies) {
            iFlies = 0;
            SND_PlaySound2D(0x7b,0x100);
            nLives++;
        }
        flyX = 0;
        sprintf(Buffer,"%02ld",iFlies);
        digit2 = 0;
        do {
            camX2 = iCameraX + flyX;
            flyX += 0x90000;
            obj->gob_xpos = camX2 + 0xbe0000;
            obj->gob_currentFrameIndex = Buffer[digit2] + -0x30;
            GOB_DisplayObject(obj);
            digit2++;
        } while (flyX < 0x120000);
        obj->gob_currentFrameGroup = 1;
        obj->gob_currentFrameIndex = 0;
        obj->gob_xpos = iCameraX + 0x900000;
        obj->gob_ypos = iCameraY + 0x1e0000;
        GOB_DisplayObject(obj);
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + 0x200000;
        if (99 < nLives) {
            nLives = 99;
        }
        lifeX = 0x900000;
        sprintf(Buffer,"%02ld",nLives);
        digit3 = 0;
        do {
            camX3 = iCameraX + lifeX;
            lifeX += 0x90000;
            obj->gob_xpos = camX3;
            obj->gob_currentFrameIndex = Buffer[digit3] + -0x30;
            GOB_DisplayObject(obj);
            digit3++;
        } while (lifeX < 0xa20000);
        /* Paws from x 296 to the left, closer when there are more */
        spacing = nPawContainers * -0x20000 + 0x110000;
        pStored = aiStoredPowerUp + 2;
        do {
            if (-1 < *pStored) {
                /* Meant to be 2 pixels, but the unit is 1/65536 pixel: no effect */
                spacing = spacing + -2;
            }
            pStored--;
        } while (aiStoredPowerUp <= pStored);
        obj->gob_currentFrameGroup = 2;
        obj->gob_currentFrameIndex = 1;
        obj->gob_ypos = iCameraY + 0x200000;
        obj->gob_xpos = iCameraX + 0x1280000;
        if (8 < nPawContainers) {
            nPawContainers = 8;
        }
        if (8 < iHealthPoints) {
            iHealthPoints = 8;
        }
        paw = 1;
        if (0 < nPawContainers) {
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
        offset = 8;
        obj->gob_objectLoadData = pPlayerObjectLoadData;
        obj->gob_currentFrameGroup = 0;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        do {
            kind = *(int *)((int)aiStoredPowerUp + offset);
            if (-1 < kind) {
                *(int *)((int)aiStoredIconAngle + offset) = *(int *)((int)aiStoredIconAngle + offset) + 0x80000;
                obj->gob_currentFrameIndex = kind;
                obj->gob_angle = *(uint *)((int)aiStoredIconAngle + offset) & 0xff0000;
                GOB_DisplayObjectScaleAndRotate(obj);
                obj->gob_xpos -= spacing;
            }
            offset = offset + -4;
        } while (-1 < offset);
        /* Current breath, blinking. The fourth one shows icon 11 at half size */
        if (PU_NONE < iBreathPowerUp) {
            if (auBreathIconPixc[iBreathIconPixc] == 0) {
                iBreathIconPixc = 0;
            }
            iBreathIconAngle += 0x80000;
            if (iBreathPowerUp == 0xb1) {
                obj->gob_currentFrameIndex = 0xb;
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
            else if (99 < iBonusCountdownClock) {
                iBonusCountdownClock = 99;
            }
            clockX = 0;
            sprintf(Buffer,"%02ld",iBonusCountdownClock);
            digit4 = 0;
            do {
                camX4 = iCameraX + clockX;
                clockX += 0x90000;
                obj->gob_xpos = camX4 + 0x1180000;
                obj->gob_currentFrameIndex = Buffer[digit4] + -0x30;
                GOB_DisplayObject(obj);
                digit4++;
            } while (clockX < 0x120000);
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
            else if (999 < nBonusScore) {
                nBonusScore = 999;
            }
            bonusX = 0;
            sprintf(Buffer,"%03ld",nBonusScore);
            digit5 = 0;
            do {
                camX5 = iCameraX + bonusX;
                bonusX += 0x90000;
                obj->gob_xpos = camX5 + 0x1e0000;
                obj->gob_currentFrameIndex = Buffer[digit5] + -0x30;
                GOB_DisplayObject(obj);
                digit5++;
            } while (bonusX < 0x1b0000);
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
    int length;
    int ticks;
    char text [12];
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
    sprintf(text,format,number);
    if (obj->spo_halfWidth == 0) {
        length = TXT_PixelLength(text);
        obj->spo_halfWidth = length >> 2;
    }
    GOB_MoveY((GXObject *)obj);
    pGobToDrawPrint = (GXObject *)obj;
    TXT_DrawPrintP((obj->gob_xpos - obj->spo_halfWidth) - iCameraX,obj->gob_ypos - iCameraY,text);
    pGobToDrawPrint = NULL;
    ticks = obj->spo_ticks + -1;
    obj->spo_ticks = ticks;
    if (ticks < 1) {
        obj->spo_ticks = 2;
        obj->spo_colourStep++;
    }
}

/* 0x41BDE0
   Adds score (or -score lives) and shows it floating at the object */
void GOB_AddScorePopup(GXObject *obj, int score, int dx, int dy)
{
    ScorePopup *popup;

    popup = (ScorePopup *) GOB_AddObject(OBT_SCORE_POPUP,obj->gob_xpos + dx,obj->gob_ypos + dy,pPlayerObjectLoadData) ;
    if (popup != NULL) {
        popup->gob_flags |= OB_ALLOWYCHANGE;
        popup->gob_maxyVel = 0x7fff0000;
        popup->gob_yVel = -0x20000;
        popup->gob_yAccl = 0x400;
        popup->spo_score = score;
        GOB_PutObjectInfrontOfObject((GXObject *)popup,obj);
        if (-1 < score) goto LAB_0041be6e;
        /* A negative value means extra lives */
        if (nLives < 99) {
            nLives -= score;
        }
    }
    if (score < 0) {
        return;
    }
LAB_0041be6e:
    iScore += score;
}

/* 0x41BE80
   Adds the object type's own points (gdat_points) */
void GOB_AddObjectScore(GXObject *obj, int dx, int dy)
{
    GOB_AddScorePopup(obj,aObjectTypeTable[obj->gob_type].gdat_points,dx,dy);
}

/* 0x41BEB0
   Pause screen: the paw trail starts again at a random edge, walking into the screen */
void M1_PawTrailRespawn(void)
{
    uint edge;
    int leftY;
    int leftAngle;
    int rightY;
    int rightAngle;
    int topX;
    int topAngle;
    int bottomX;
    int bottomAngle;

    /* Starts at a random edge, walking into the screen */
    edge = UTL_ReallyRandom32();
    switch(edge & 3) {
    case 0:
        iPawTrailX = 0;
        leftY = UTL_ReallyRandom(0xf0);
        iPawTrailY = leftY << 0x10;
        leftAngle = UTL_ReallyRandom(0x60);
        iPawTrailAngle = (leftAngle + 0x10) * 0x10000;
        break;
    case 1:
        iPawTrailX = 0x13f0000;
        rightY = UTL_ReallyRandom(0xf0);
        iPawTrailY = rightY << 0x10;
        rightAngle = UTL_ReallyRandom(0x60);
        iPawTrailAngle = (rightAngle + 0x90) * 0x10000;
        break;
    case 2:
        topX = UTL_ReallyRandom(0x140);
        iPawTrailX = topX << 0x10;
        iPawTrailY = 0;
        topAngle = UTL_ReallyRandom(0x60);
        iPawTrailAngle = (topAngle + -0x30) * 0x10000;
        break;
    case 3:
        bottomX = UTL_ReallyRandom(0x140);
        iPawTrailX = bottomX << 0x10;
        iPawTrailY = 0xef0000;
        bottomAngle = UTL_ReallyRandom(0x60);
        iPawTrailAngle = (bottomAngle + 0x50) * 0x10000;
        break;
    default:;
    }
    nPawTrailTimer = 0;
    iPawTrailAngle &= 0xff0000;
}
