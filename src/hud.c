#include "gex.h"

/* 0x41B750
   Type 214: remembers the object as pHudObject and puts it in front */
void GOB_InitHud(GXObject *obj)
{
    GOB_SetObjectDisplayPriority(obj, 9);
    pHudObject = obj;
}

/* Digits of a number from x on, 9 pixels each */
static void HudDrawDigits(GXObject *obj, char *digits, int nDigits, int x)
{
    int i;

    for (i = 0; i < nDigits; i++) {
        obj->gob_xpos = iCameraX + x + i * 0x90000;
        obj->gob_currentFrameIndex = digits[i] - '0';
        GOB_DisplayObject(obj);
    }
}

/* 0x41B770
   Object type 214 draw: score, flies, lives, health paws, stored power-ups, current breath, clock and points
   of a bonus level. Nothing at debug level 1 and higher */
void GOB_DrawHud(GXObject *obj)
{
    char text[20];
    GXLoadObject *hudLoadData;
    int spacing;
    int i;

    if (iDebugLevel != 0) {
        return;
    }
    /* Score */
    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    obj->gob_currentFrameGroup = 3;
    obj->gob_ypos = iCameraY + GEX_POS(32);
    if (iScore > 9999999) {
        iScore = 9999999;
    }
    sprintf(text, "%07ld", iScore);
    HudDrawDigits(obj, text, 7, GEX_POS(28));
    /* Fly picture and number of flies, 100 flies = one life */
    if ((uTimer & 1) != 0) {
        iHudFlyFrame++;
    }
    obj->gob_currentFrameGroup = 4;
    obj->gob_currentFrameIndex = iHudFlyFrame;
    obj->gob_xpos = iCameraX + GEX_POS(176);
    obj->gob_ypos = iCameraY + GEX_POS(31);
    obj->gob_xScale = FIXED(0.625);
    obj->gob_yScale = FIXED(0.625);
    obj->gob_angle = 0;
    GOB_DisplayObjectScaleAndRotate(obj);
    iHudFlyFrame = obj->gob_currentFrameIndex;
    obj->gob_currentFrameGroup = 3;
    obj->gob_ypos = iCameraY + GEX_POS(32);
    if (iFlies >= 100) {
        iFlies = 0;
        SND_PlaySound2D(SFX_EXTRA_LIFE, 256);
        nLives++;
    }
    sprintf(text, "%02ld", iFlies);
    HudDrawDigits(obj, text, 2, GEX_POS(190));
    /* Picture of Gex and lives */
    obj->gob_currentFrameGroup = 1;
    obj->gob_currentFrameIndex = 0;
    obj->gob_xpos = iCameraX + GEX_POS(144);
    obj->gob_ypos = iCameraY + GEX_POS(30);
    GOB_DisplayObject(obj);
    obj->gob_currentFrameGroup = 3;
    obj->gob_ypos = iCameraY + GEX_POS(32);
    if (nLives > 99) {
        nLives = 99;
    }
    sprintf(text, "%02ld", nLives);
    HudDrawDigits(obj, text, 2, GEX_POS(144));
    /* Paws from x 296 to the left, closer when there are more */
    spacing = 0x110000 - nPawContainers * 0x20000;
    for (i = 0; i < 3; i++) {
        if (aiStoredPowerUp[i] >= 0) {
            /* Meant to be 2 pixels, but the unit is 1/65536 pixel: no effect */
            spacing -= 2;
        }
    }
    obj->gob_currentFrameGroup = 2;
    obj->gob_currentFrameIndex = 1;
    obj->gob_ypos = iCameraY + GEX_POS(32);
    obj->gob_xpos = iCameraX + GEX_POS(296);
    if (nPawContainers > 8) {
        nPawContainers = 8;
    }
    if (iHealthPoints > 8) {
        iHealthPoints = 8;
    }
    for (i = 1; i <= nPawContainers; i++) {
        if (i > iHealthPoints) {
            /* Empty paw */
            obj->gob_currentFrameIndex = 0;
        }
        GOB_DisplayObject(obj);
        obj->gob_xpos -= spacing;
    }
    /* Stored power-ups, each one turning */
    hudLoadData = obj->gob_objectLoadData;
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    obj->gob_currentFrameGroup = 0;
    obj->gob_xScale = FIXED(1);
    obj->gob_yScale = FIXED(1);
    for (i = 2; i >= 0; i--) {
        if (aiStoredPowerUp[i] >= 0) {
            aiStoredIconAngle[i] += FIXED(8);
            obj->gob_currentFrameIndex = aiStoredPowerUp[i];
            obj->gob_angle = GEX_ANGLE_WRAP(aiStoredIconAngle[i]);
            GOB_DisplayObjectScaleAndRotate(obj);
            obj->gob_xpos -= spacing;
        }
    }
    /* Current breath, blinking. The fourth one (0xb1) shows icon 11 at half size */
    if (iBreathPowerUp > PU_NONE) {
        if (auBreathIconPixc[iBreathIconPixc] == 0) {
            iBreathIconPixc = 0;
        }
        iBreathIconAngle += FIXED(8);
        if (iBreathPowerUp == PU_FOURTH_BREATH) {
            obj->gob_currentFrameIndex = 11;
            obj->gob_xScale = FIXED(0.5);
            obj->gob_yScale = FIXED(0.5);
        }
        else {
            obj->gob_currentFrameIndex = iBreathPowerUp;
            obj->gob_xScale = FIXED(1);
            obj->gob_yScale = FIXED(1);
        }
        obj->gob_angle = GEX_ANGLE_WRAP(iBreathIconAngle);
        obj->gob_pixc = auBreathIconPixc[iBreathIconPixc];
        iBreathIconPixc++;
        GOB_DisplayObjectScaleAndRotate(obj);
        obj->gob_pixc = 0;
    }
    obj->gob_objectLoadData = hudLoadData;
    /* Bonus level: clock x 280, points x 30, y 210 */
    if (iBonusState != 0) {
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + GEX_POS(210);
        if (iBonusCountdownClock < 0) {
            iBonusCountdownClock = 0;
        }
        else if (iBonusCountdownClock > 99) {
            iBonusCountdownClock = 99;
        }
        sprintf(text, "%02ld", iBonusCountdownClock);
        HudDrawDigits(obj, text, 2, GEX_POS(280));
        obj->gob_currentFrameGroup = 1;
        obj->gob_currentFrameIndex = 0;
        obj->gob_xpos = iCameraX + GEX_POS(20);
        obj->gob_ypos = iCameraY + GEX_POS(210);
        GOB_DisplayObject(obj);
        obj->gob_currentFrameGroup = 3;
        obj->gob_ypos = iCameraY + GEX_POS(210);
        if (nBonusScore < 0) {
            nBonusScore = 0;
        }
        else if (nBonusScore > 999) {
            nBonusScore = 999;
        }
        sprintf(text, "%03ld", nBonusScore);
        HudDrawDigits(obj, text, 3, GEX_POS(30));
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
        popup->gob_maxyVel = SPEED_NO_LIMIT;
        popup->gob_yVel = GEX_POS(-2);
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
        iPawTrailY = GEX_POS(UTL_ReallyRandom(240));
        iPawTrailAngle = FIXED(UTL_ReallyRandom(96) + 0x10);
        break;
    case 1:
        iPawTrailX = GEX_POS(319);
        iPawTrailY = GEX_POS(UTL_ReallyRandom(240));
        iPawTrailAngle = FIXED(UTL_ReallyRandom(96) + 0x90);
        break;
    case 2:
        iPawTrailX = GEX_POS(UTL_ReallyRandom(320));
        iPawTrailY = 0;
        iPawTrailAngle = FIXED(UTL_ReallyRandom(96) - 0x30);
        break;
    case 3:
        iPawTrailX = GEX_POS(UTL_ReallyRandom(320));
        iPawTrailY = GEX_POS(239);
        iPawTrailAngle = FIXED(UTL_ReallyRandom(96) + 0x50);
        break;
    default:;
    }
    nPawTrailTimer = 0;
    iPawTrailAngle &= 0xff0000;
}
