#include "gex.h"

#define MAX_SCORE 9999999
#define DIGIT_WIDTH GEX_POS(9)
#define MAX_HUD_PAWS 8
#define HUD_Y GEX_POS(32)
#define HUD_BONUS_Y GEX_POS(210)

/* 0x48168
   Type 214: remembers the object as pHudObject and puts it in front */
void GOB_InitHud(GXObject *obj, int bRemoved)
{
    GOB_SetObjectDisplayPriority(obj, LAYER_FRONT);
    pHudObject = obj;
}

/* x, y: position on the screen */
static void HudDrawPicture(GXObject *obj, int group, int index, int x, int y)
{
    obj->gob_currentFrameGroup = group;
    obj->gob_currentFrameIndex = index;
    obj->gob_xpos = iCameraX + x;
    obj->gob_ypos = iCameraY + y;
    GOB_DisplayObject(obj);
}

/* A number with zeros in front */
static void HudDrawNumber(GXObject *obj, int number, int nDigits, int x, int y)
{
    char digits[20];
    int i;

    sprintf(digits, "%0*d", nDigits, number);
    for (i = 0; i < nDigits; i++) {
        HudDrawPicture(obj, HUDA_DIGITS, digits[i] - '0', x + i * DIGIT_WIDTH, y);
    }
}

/* A fly and how many he has. 100 flies = one life */
static void HudDrawFlies(GXObject *obj)
{
    if (uTimer % 2 != 0) {
        iHudFlyFrame++;
    }
    obj->gob_currentFrameGroup = HUDA_FLY;
    obj->gob_currentFrameIndex = iHudFlyFrame;
    obj->gob_xpos = iCameraX + GEX_POS(176);
    obj->gob_ypos = iCameraY + GEX_POS(31);
    obj->gob_xScale = FIXED(0.625);
    obj->gob_yScale = FIXED(0.625);
    obj->gob_angle = 0;
    GOB_DisplayObjectScaleAndRotate(obj);
    /* After the last picture GOB_DisplayObjectScaleAndRotate goes back to the first one */
    iHudFlyFrame = obj->gob_currentFrameIndex;
    if (iFlies >= 100) {
        iFlies = 0;
        SND_PlaySound2D(SFX_EXTRA_LIFE, 256);
        nLives++;
    }
    HudDrawNumber(obj, iFlies, 2, GEX_POS(190), HUD_Y);
}

/* One paw for each health container, from the right to the left. Then obj is at the place for the next picture */
static void HudDrawPaws(GXObject *obj, int spacing)
{
    int i;

    nPawContainers = min(nPawContainers, MAX_HUD_PAWS);
    iHealthPoints = min(iHealthPoints, MAX_HUD_PAWS);
    obj->gob_currentFrameGroup = HUDA_PAWS;
    obj->gob_currentFrameIndex = PAW_FULL;
    obj->gob_xpos = iCameraX + GEX_POS(296);
    obj->gob_ypos = iCameraY + HUD_Y;
    for (i = 1; i <= nPawContainers; i++) {
        if (i > iHealthPoints) {
            obj->gob_currentFrameIndex = PAW_EMPTY;
        }
        GOB_DisplayObject(obj);
        obj->gob_xpos -= spacing;
    }
}

/* Stored power-ups to the left of the paws, each one turning */
static void HudDrawStoredPowerUps(GXObject *obj, int spacing)
{
    int i;

    obj->gob_xScale = FIXED(1);
    obj->gob_yScale = FIXED(1);
    for (i = COUNT_OF(aiStoredPowerUp) - 1; i >= 0; i--) {
        if (aiStoredPowerUp[i] >= 0) {
            aiStoredIconAngle[i] += FIXED(8);
            obj->gob_currentFrameIndex = aiStoredPowerUp[i];
            obj->gob_angle = GEX_ANGLE_WRAP(aiStoredIconAngle[i]);
            GOB_DisplayObjectScaleAndRotate(obj);
            obj->gob_xpos -= spacing;
        }
    }
}

/* The breath that Gex has now, blinking and turning. The fourth one has another icon at half size */
static void HudDrawBreath(GXObject *obj)
{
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

/* Bonus level: clock and points */
static void HudDrawBonus(GXObject *obj)
{
    iBonusCountdownClock = UTL_Clamp(iBonusCountdownClock, 0, 99);
    HudDrawNumber(obj, iBonusCountdownClock, 2, GEX_POS(280), HUD_BONUS_Y);
    HudDrawPicture(obj, HUDA_GEX, 0, GEX_POS(20), HUD_BONUS_Y);
    nBonusScore = UTL_Clamp(nBonusScore, 0, 999);
    HudDrawNumber(obj, nBonusScore, 3, GEX_POS(30), HUD_BONUS_Y);
}

/* 0x4819C
   Object type 214 draw: score, flies, lives, health paws, stored power-ups, current breath, clock and points
   of a bonus level. Nothing at debug level 1 and higher */
void GOB_DrawHud(GXObject *obj)
{
    GXLoadObject *hudLoadData;
    int spacing;
    int i;

    if (iDebugLevel != 0) {
        return;
    }
    iScore = min(iScore, MAX_SCORE);
    HudDrawNumber(obj, iScore, 7, GEX_POS(28), HUD_Y);
    HudDrawFlies(obj);
    HudDrawPicture(obj, HUDA_GEX, 0, GEX_POS(144), GEX_POS(30));
    nLives = min(nLives, MAX_LIVES);
    HudDrawNumber(obj, nLives, 2, GEX_POS(144), HUD_Y);
    /* More pictures are closer to each other */
    spacing = GEX_POS(17) - nPawContainers * GEX_POS(2);
    for (i = 0; i < COUNT_OF(aiStoredPowerUp); i++) {
        if (aiStoredPowerUp[i] >= 0) {
            /* BUG: meant to be 2 pixels, but the unit is 1/65536 pixel: no effect */
            spacing -= 2;
        }
    }
    HudDrawPaws(obj, spacing);
    /* The icons of the power-ups are in the file of Gex */
    hudLoadData = obj->gob_objectLoadData;
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    obj->gob_currentFrameGroup = 0;
    HudDrawStoredPowerUps(obj, spacing);
    if (iBreathPowerUp > PU_NONE) {
        HudDrawBreath(obj);
    }
    obj->gob_objectLoadData = hudLoadData;
    if (iBonusState != 0) {
        HudDrawBonus(obj);
    }
}

/* 0x489B8
   Object type 215 init: empty */
void ScorePopupInit(GXObject *obj, int bRemoved)
{
}

/* 0x489C8
   Object type 215 draw: floating score ("250") or lives ("1UP") */
void ScorePopupDraw(ScorePopup *obj)
{
    XYPair shift;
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
        format = "%dUP";
    }
    else {
        format = szFormatNumber;
    }
    sprintf(text, format, number);
    if (obj->spo_halfWidth == 0) {
        obj->spo_halfWidth = TXT_PixelLength(text) >> 2;
    }
    GOB_MoveY((GXObject *)obj);
    shift = LOOK_GetTextShift((GXObject *)obj);
    TXT_DrawPrintP(obj->gob_xpos - obj->spo_halfWidth - iCameraX + shift.xy_x, obj->gob_ypos - iCameraY + shift.xy_y,
                   text, 0);
    obj->spo_ticks--;
    if (obj->spo_ticks <= 0) {
        obj->spo_ticks = 2;
        obj->spo_colourStep++;
    }
}

/* 0x48ADC
   Adds score (or -score lives) and shows it floating at the object */
void GOB_AddScorePopup(GXObject *obj, int score, int dx, int dy)
{
    ScorePopup *popup;

    popup = (ScorePopup *)GOB_AddObject(OBT_SCORE_POPUP, obj->gob_xpos + dx, obj->gob_ypos + dy, pPlayerObjectLoadData);
    if (popup != NULL) {
        popup->gob_flags |= OB_ALLOWYCHANGE;
        popup->gob_maxyVel = SPEED_NO_LIMIT;
        popup->gob_yVel = GEX_POS(-2);
        popup->gob_yAccl = GEX_POS(1.0 / 64);
        popup->spo_score = score;
        GOB_PutObjectInfrontOfObject((GXObject *)popup, obj);
        if (score >= 0) {
            iScore += score;
            return;
        }
        /* A negative value means extra lives */
        if (nLives < MAX_LIVES) {
            nLives -= score;
        }
    }
    if (score < 0) {
        return;
    }
    iScore += score;
}

/* 0x48BB8
   Adds the object type's own points (gdat_points) */
void GOB_AddObjectScore(GXObject *obj, int dx, int dy)
{
    GOB_AddScorePopup(obj, aObjectTypeTable[obj->gob_type].gdat_points, dx, dy);
}

/* 0x441B4
   Pause screen: the paw trail starts again at a random edge, walking into the screen */
void M1_PawTrailRespawn(void)
{
    /* Any direction within 135 degrees around the one straight into the screen */
    switch (UTL_ReallyRandom32() & 3) {
    case 0:
        /* Left edge */
        iPawTrailX = 0;
        iPawTrailY = GEX_POS(UTL_ReallyRandom(SCREEN_HEIGHT));
        iPawTrailAngle = FIXED(UTL_ReallyRandom(DEGREES(135)) + DEGREES(22.5));
        break;
    case 1:
        /* Right edge */
        iPawTrailX = GEX_POS(SCREEN_WIDTH - 1);
        iPawTrailY = GEX_POS(UTL_ReallyRandom(SCREEN_HEIGHT));
        iPawTrailAngle = FIXED(UTL_ReallyRandom(DEGREES(135)) + DEGREES(202.5));
        break;
    case 2:
        /* Upper edge */
        iPawTrailX = GEX_POS(UTL_ReallyRandom(SCREEN_WIDTH));
        iPawTrailY = 0;
        iPawTrailAngle = FIXED(UTL_ReallyRandom(DEGREES(135)) - DEGREES(67.5));
        break;
    case 3:
        /* Lower edge */
        iPawTrailX = GEX_POS(UTL_ReallyRandom(SCREEN_WIDTH));
        iPawTrailY = GEX_POS(SCREEN_HEIGHT - 1);
        iPawTrailAngle = FIXED(UTL_ReallyRandom(DEGREES(135)) + DEGREES(112.5));
        break;
    }
    nPawTrailTimer = 0;
    iPawTrailAngle = GEX_ANGLE_WRAP(iPawTrailAngle);
}
