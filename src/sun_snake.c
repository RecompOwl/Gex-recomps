#include "gex.h"

/* 0x4391D0
   Half a sine wave: 0 at from and to, 1.0 in the middle. Height of the snake above the wall */
int SunSnakeGetArc(int from, int to, int pos)
{
    uint angle;
    int value;
    uint sign;

    value = to - from;
    /* Half a sine wave between from and to. The rest is the inlined sine */
    angle = (pos - from) * 128 / value;
    if ((int)angle < 0) {
        if ((int)angle > -257) {
            if ((int)angle > -129) {
                if ((int)angle < -64) {
                    return -aiSinQuarter[angle + 0x80];
                }
                return -aiSinQuarter[(from - pos) * 128 / value];
            }
            value = (from - pos) * 128 / value;
            if (value - 128 <= 0x40) {
                return aiSinQuarter[value - 128];
            }
            return aiSinQuarter[angle + 0x100];
        }
        angle = (from - pos) * 128 / value;
        sign = (int)angle >> 31;
        value = ((((angle ^ sign) - sign) & 0xff) ^ sign) - sign;
        if (value <= 128) {
            if (value <= 64) {
                return -aiSinQuarter[value];
            }
            return -aiSinQuarter[128 - value];
        }
        if (value - 128 <= 0x40) {
            return aiSinQuarter[value - 128];
        }
        return aiSinQuarter[0x100 - value];
    }
    if ((int)angle <= 0x100) {
        if ((int)angle <= 0x80) {
            if ((int)angle <= 64) {
                return aiSinQuarter[angle];
            }
            return aiSinQuarter[(from - pos) * 128 / value + 0x80];
        }
        if ((int)(angle - 0x80) <= 0x40) {
            return -aiSinQuarter[angle - 0x80];
        }
        return -aiSinQuarter[(from - pos) * 128 / value + 0x100];
    }
    sign = (int)angle >> 31;
    value = ((((angle ^ sign) - sign) & 0xff) ^ sign) - sign;
    if (value <= 128) {
        if (value <= 64) {
            return aiSinQuarter[value];
        }
        return aiSinQuarter[128 - value];
    }
    if (value - 128 <= 0x40) {
        return -aiSinQuarter[value - 128];
    }
    return -aiSinQuarter[0x100 - value];
}

/* 0x439390
   Two different random holes that are on the screen; -1 when fewer than two are visible */
void SunSnakeChooseHoles(int *fromX, int *fromY, int *toX, int *toY)
{
    int *pHoleY;
    int value;
    int *pVisible;
    int *pNext;
    int first;
    int nVisible;

    first = iCameraY >> 21;
    nVisible = 0;
    /* Holes are sorted by y; at most 3 on the screen are used */
    pVisible = aSunSnakeVisibleHoles;
    for (pHoleY = aSunSnakeHoles + 1; pHoleY < &aSunSnakeHoles[201]; pHoleY += 2) {
        value = *pHoleY;
        if (first + 7 < value) {
            break;
        }
        pNext = pVisible;
        if (first - 1 <= value && pVisible < aSunSnakeVisibleHoles + 6) {
            pNext = pVisible + 2;
            nVisible++;
            *pVisible = pHoleY[-1];
            pVisible[1] = value;
        }
        pVisible = pNext;
    }
    if (nVisible < 2) {
        *fromX = -1;
        *fromY = -1;
        *toX = -1;
        *toY = -1;
        return;
    }
    first = rand();
    first %= nVisible;
    do {
        value = rand();
        value %= nVisible;
    } while (value == first);
    *fromX = aSunSnakeVisibleHoles[first * 2];
    *fromY = aSunSnakeVisibleHoles[first * 2 + 1];
    *toX = aSunSnakeVisibleHoles[value * 2];
    *toY = aSunSnakeVisibleHoles[value * 2 + 1];
}

/* 0x439460
   Flies and animates, gone after 5 frames */
void SunSnakeDebrisDoit(GXObject *debris)
{
    if (nSunSnakeTicks % 2 == 0) {
        debris->gob_currentFrameIndex++;
    }
    if (debris->gob_currentFrameIndex == 5) {
        GOB_RemoveMapObject(debris);
    }
    debris->gob_xpos += debris->gob_xVel;
    debris->gob_ypos += debris->gob_yVel;
}

/* 0x4394B0
   A splinter (animation 3) at a random place near obj */
void SunSnakeAddDebris(SunSnake *obj)
{
    int value;
    int dx;
    GXObject *debris;

    if (UTL_ReallyRandom(2) == 0) {
        value = UTL_ReallyRandom(8);
        value *= -0x10000;
    }
    else {
        value = UTL_ReallyRandom(8);
        value <<= 16;
    }
    if (UTL_ReallyRandom(2) == 0) {
        dx = UTL_ReallyRandom(8);
        dx *= -0x10000;
    }
    else {
        dx = UTL_ReallyRandom(8);
        dx <<= 16;
    }
    /* Up to 7 px away in both directions */
    debris = GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos + dx, obj->gob_ypos + value, obj->gob_objectLoadData);
    if (debris != NULL) {
        debris->gob_doitFunc = SunSnakeDebrisDoit;
        if (UTL_ReallyRandom(2) == 0) {
            value = UTL_ReallyRandom(0x50000);
            value = -value;
        }
        else {
            value = UTL_ReallyRandom(0x50000);
        }
        /* Flies off with up to 5 px per tick */
        debris->gob_xVel = value;
        if (UTL_ReallyRandom(2) == 0) {
            value = UTL_ReallyRandom(0x50000);
            value = -value;
        }
        else {
            value = UTL_ReallyRandom(0x50000);
        }
        debris->gob_yVel = value;
        debris->gob_currentFrameGroup = 3;
        GOB_PutObjectInfrontOfObject(debris, (GXObject *)obj);
    }
}

/* 0x4395B0
   All 8 parts of the snake to one point, clears their history */
void SunSnakeResetParts(int x, int y)
{
    int *pStage;
    SunSnake **ppPart;
    int offset;
    SunSnake *part;
    SunSnake *samePart;

    ppPart = apSunSnakeParts;
    offset = 0;
    for (pStage = aaSunSnakeStages; pStage < aaSunSnakeStages + 24; pStage += 3) {
        part = *ppPart;
        *pStage = 0;
        pStage[1] = 0;
        pStage[2] = 0;
        part->snk_stage = 0;
        (*ppPart)->gob_currentFrameIndex = 0;
        samePart = *ppPart;
        /* offset = part number * 16: one entry of aSunSnakeTrail and 4 heights */
        aSunSnakeTrail[offset].sst_x2 = x;
        aSunSnakeHeights[offset * 4] = 0;
        aSunSnakeTrail[offset].sst_y2 = y;
        aSunSnakeHeights[offset * 4 + 1] = 0;
        aSunSnakeTrail[offset].sst_x1 = x;
        aSunSnakeHeights[offset * 4 + 2] = 0;
        aSunSnakeTrail[offset].sst_y1 = y;
        samePart->gob_xold = x;
        (*ppPart)->gob_yold = y;
        (*ppPart)->gob_xpos = x;
        (*ppPart)->gob_ypos = y;
        ppPart++;
        offset++;
    }
}

/* 0x439640
   History of one part. The head flies; each other part does what the part before it did 2 ticks earlier */
void SunSnakeUpdatePart(SunSnake *part)
{
    uint arc;
    int height;
    int x1;
    SunSnake *samePart;
    int i;

    i = part->snk_part;
    samePart = apSunSnakeParts[i];
    aaSunSnakeStages[i * 3 + 2] = aaSunSnakeStages[i * 3 + 1];
    aaSunSnakeStages[i * 3 + 1] = aaSunSnakeStages[i * 3];
    x1 = aSunSnakeTrail[i].sst_x1;
    aaSunSnakeStages[i * 3] = samePart->snk_stage;
    aSunSnakeTrail[i].sst_x2 = x1;
    aSunSnakeTrail[i].sst_y2 = aSunSnakeTrail[i].sst_y1;
    aSunSnakeTrail[i].sst_x1 = part->gob_xold;
    aSunSnakeTrail[i].sst_y1 = part->gob_yold;
    part->gob_xold = part->gob_xpos;
    part->gob_yold = part->gob_ypos;
    aSunSnakeHeights[i * 4 + 3] = aSunSnakeHeights[i * 4 + 2];
    aSunSnakeHeights[i * 4 + 2] = aSunSnakeHeights[i * 4 + 1];
    aSunSnakeHeights[i * 4 + 1] = aSunSnakeHeights[i * 4];
    /* Head: height is an arc over the jump; in the last fall it rises to 96 pixels */
    if (i <= 0) {
        if (iSunSnakeState != 5) {
            arc = SunSnakeGetArc(0, iSunSnakeDistance, iSunSnakeTravelled);
            aSunSnakeHeights[i * 4] = (arc & 0xffffff00) * 96;
            goto LAB_00439741;
        }
        height = iSunSnakeTravelled;
        if (iSunSnakeTravelled > 0x600000) {
            height = 0x600000;
        }
    }
    else {
        /* = aSunSnakeHeights of the part before, 3 ticks ago */
        height = aSunSnakeHeights[i * 4 - 1];
    }
    aSunSnakeHeights[i * 4] = height;
LAB_00439741:
    if (i > 0) {
        if (iSunSnakeState != 5) {
            /* = x2, y2 and stage 2 of the part before */
            apSunSnakeParts[i]->gob_xpos = aSunSnakeTrail[i - 1].sst_x2;
            apSunSnakeParts[i]->gob_ypos = aSunSnakeTrail[i - 1].sst_y2;
            part->snk_stage = aaSunSnakeStages[i * 3 - 1];
            return;
        }
        if (i > 0) {
            /* Last fall: closer together, = x1, y1 of the part before */
            apSunSnakeParts[i]->gob_xpos = aSunSnakeTrail[i - 1].sst_x1;
            apSunSnakeParts[i]->gob_ypos = aSunSnakeTrail[i - 1].sst_y1;
            part->snk_stage = aaSunSnakeStages[i * 3 - 1];
        }
    }
}

/* 0x4397C0
   Starts a dive */
void SunSnakeStartDive(void)
{
    pSunSnakeHead->gob_angle = iSunSnakeAngle << 16;
    iSunSnakeSpeed = 0;
    iSunSnakeTravelled = 0;
    iSunSnakeAccl = 0x8000;
}

/* 0x4397F0
   One tick of a jump from hole to hole, or of the last fall. 1 = the tail has arrived */
int SunSnakeUpdate(void)
{
    int *table;
    uint cosine;
    int value;
    int temp;
    uint sine;
    uint sign;
    int negCosine;
    SunSnake *part;
    bool bBefore;
    int i;

    SunSnakeUpdatePart(pSunSnakeHead);
    temp = pSunSnakeHead->snk_stage;
    /* Comes out of the hole: one frame every 5 ticks */
    if (temp < 2) {
        if (temp == 1 && nSunSnakeTicks % 5 == 0) {
            pSunSnakeHead->gob_currentFrameIndex++;
            if (pSunSnakeHead->gob_currentFrameIndex > 3) {
                pSunSnakeHead->gob_currentFrameIndex = 4;
                pSunSnakeHead->snk_stage = 2;
                GOB_PutObjectInfrontOfObject((GXObject *)pSunSnakeHead, (GXObject *)apSunSnakeParts[1]);
            }
            return 0;
        }
        if (temp == 0) {
            GOB_PutObjectBehindObject((GXObject *)pSunSnakeHead, (GXObject *)pPlayer);
            pSunSnakeHead->gob_currentFrameIndex = 1;
            pSunSnakeHead->snk_stage = 1;
            return 0;
        }
    }
    else {
        /* Faster in the first half, slower in the second */
        iSunSnakeSpeed += iSunSnakeAccl;
        if (iSunSnakeSpeed < 0x8000) {
            iSunSnakeSpeed = 0x8000;
        }
        if (iSunSnakeState == 5) {
            /* Last fall: the camera follows, at most 15 pixels per tick */
            iCameraY = pSunSnakeHead->gob_ypos - 0xa00000;
            if (iCameraY > 0x26d00000) {
                iCameraY = 0x26d00000;
            }
            if (iSunSnakeSpeed > 0xf0000) {
                iSunSnakeSpeed = 0xf0000;
            }
        }
        temp = iSunSnakeSpeed + iSunSnakeTravelled;
        bBefore = iSunSnakeTravelled < iSunSnakeDistance - 0x20000;
        iSunSnakeTravelled = temp;
        if (bBefore && iSunSnakeDistance - 0x20000 <= temp) {
            /* Lands in the other hole */
            GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, 318);
        }
        if (iSunSnakeTravelled < iSunSnakeDistance - 0x20000) {
            /* Stage (work2) 2-9 along the way chooses the frame */
            if (iSunSnakeTravelled < 0xf0000) {
                GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, 319);
                pSunSnakeHead->snk_stage = 2;
            }
            else if (iSunSnakeTravelled < 0x1e0000) {
                pSunSnakeHead->snk_stage = 3;
            }
            else if (iSunSnakeTravelled < 0x2d0000) {
                pSunSnakeHead->snk_stage = 4;
            }
            else if (iSunSnakeDistance - 0xf0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 8;
            }
            else if (iSunSnakeDistance - 0x1e0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 7;
            }
            else if (iSunSnakeDistance - 0x2d0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 6;
            }
            else {
                pSunSnakeHead->snk_stage = 5;
            }
        }
        else {
            pSunSnakeHead->snk_stage = 9;
        }
        if (iSunSnakeDistance >> 1 < iSunSnakeTravelled && iSunSnakeState != 5) {
            iSunSnakeAccl = -0x6000;
        }
        pSunSnakeHead->gob_currentFrameIndex = aiSnakeHeadFrames[pSunSnakeHead->snk_stage];
    }
    /* Inlined sine and cosine of the angle */
    if (iSunSnakeAngle < 0) {
        if (iSunSnakeAngle < -0x100) {
            temp = -iSunSnakeAngle % 0x100;
            if (temp <= 128) {
                if (temp <= 64) {
                    sine = aiSinQuarter[temp];
                }
                else {
                    sine = aiSinQuarter[128 - temp];
                }
            }
            else if (temp - 128 <= 0x40) {
                sine = -aiSinQuarter[temp - 128];
            }
            else {
                sine = -aiSinQuarter[0x100 - temp];
            }
        }
        else if (iSunSnakeAngle < -0x80) {
            if (-0x80 - iSunSnakeAngle <= 0x40) {
                sine = -aiSinQuarter[-0x80 - iSunSnakeAngle];
            }
            else {
                sine = -aiSinQuarter[iSunSnakeAngle + 0x100];
            }
        }
        else {
            if (iSunSnakeAngle > -65) {
                table = aiSinQuarter;
                goto LAB_00439c30;
            }
            sine = aiSinQuarter[iSunSnakeAngle + 0x80];
        }
    LAB_00439c3d:
        sine = -sine;
    }
    else if (iSunSnakeAngle <= 0x100) {
        if (iSunSnakeAngle > 0x80) {
            if (iSunSnakeAngle - 0x80 <= 0x40) {
                sine = aiSinQuarter[iSunSnakeAngle - 0x80];
            }
            else {
                table = aiSinQuarter + 0x100;
            LAB_00439c30:
                sine = table[-iSunSnakeAngle];
            }
            goto LAB_00439c3d;
        }
        if (iSunSnakeAngle <= 64) {
            sine = aiSinQuarter[iSunSnakeAngle];
        }
        else {
            sine = aiSinQuarter[0x80 - iSunSnakeAngle];
        }
    }
    else {
        temp = iSunSnakeAngle % 0x100;
        if (temp > 128) {
            if (temp - 128 <= 0x40) {
                sine = aiSinQuarter[temp - 128];
            }
            else {
                sine = aiSinQuarter[0x100 - temp];
            }
            goto LAB_00439c3d;
        }
        if (temp <= 64) {
            sine = aiSinQuarter[temp];
        }
        else {
            sine = aiSinQuarter[128 - temp];
        }
    }
    cosine = iSunSnakeAngle + 64;
    if ((int)cosine < 0) {
        if ((int)cosine < -256) {
            cosine = (int)(-iSunSnakeAngle - 64U) >> 31;
            temp = (((((-iSunSnakeAngle - 0x40U) ^ cosine) - cosine) & 0xff) ^ cosine) - cosine;
            if (temp <= 128) {
                if (temp <= 64) {
                    negCosine = aiSinQuarter[temp];
                }
                else {
                    negCosine = aiSinQuarter[128 - temp];
                }
            }
            else if (temp - 128 <= 0x40) {
                negCosine = -aiSinQuarter[temp - 128];
            }
            else {
                negCosine = -aiSinQuarter[0x100 - temp];
            }
        }
        else if ((int)cosine < -128) {
            if (-0xc0 - iSunSnakeAngle <= 0x40) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCosine = -aiSinQuarter[-0xc0 - iSunSnakeAngle];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCosine = -aiSinQuarter[iSunSnakeAngle + 320];
            }
        }
        else {
            if ((int)cosine > -65) {
                table = aiSinQuarter - 64;
                goto LAB_00439dc7;
            }
            negCosine = aiSinQuarter[iSunSnakeAngle + 0xc0];
        }
    LAB_00439dd4:
        cosine = -negCosine;
    }
    else if ((int)cosine <= 256) {
        if ((int)cosine > 128) {
            if (iSunSnakeAngle - 64 <= 0x40) {
                negCosine = aiSinQuarter[iSunSnakeAngle - 64];
            }
            else {
                table = aiSinQuarter + 192;
            LAB_00439dc7:
                negCosine = table[-iSunSnakeAngle];
            }
            goto LAB_00439dd4;
        }
        if ((int)cosine <= 64) {
            cosine = aiSinQuarter[iSunSnakeAngle + 64];
        }
        else {
            cosine = aiSinQuarter[64 - iSunSnakeAngle];
        }
    }
    else {
        sign = (int)cosine >> 31;
        temp = ((((cosine ^ sign) - sign) & 0xff) ^ sign) - sign;
        if (temp > 128) {
            if (temp - 128 <= 0x40) {
                negCosine = aiSinQuarter[temp - 128];
            }
            else {
                negCosine = aiSinQuarter[0x100 - temp];
            }
            goto LAB_00439dd4;
        }
        if (temp <= 64) {
            cosine = aiSinQuarter[temp];
        }
        else {
            cosine = aiSinQuarter[128 - temp];
        }
    }
    temp = iSunSnakeTravelled >> 16;
    /* Head = start + direction * way */
    pSunSnakeHead->gob_xpos = iSunSnakeStartX - sine * temp;
    pSunSnakeHead->gob_ypos = iSunSnakeStartY + cosine * temp;
    if (iSunSnakeState == 5) {
        sign = pSunSnakeHead->gob_ypos - iSunSnakeStartY;
        sine = sign & 0xff0000;
        cosine = (int)sine >> 16;
        if (sine <= 0x1000000) {
            if (sine > 0x800000) {
                if ((int)(cosine - 0x80) > 0x40) {
                    temp = aiSinQuarter[0x100 - cosine];
                    goto LAB_00439f8d;
                }
                temp = aiSinQuarter[cosine - 0x80];
                goto LAB_00439f8d;
            }
            if (sine <= 0x400000) {
                sine = aiSinQuarter[cosine];
            }
            else {
                sine = aiSinQuarter[0x80 - cosine];
            }
        }
        else if (cosine <= 0x80) {
            if (cosine <= 0x40) {
                sine = aiSinQuarter[cosine];
            }
            else {
                sine = aiSinQuarter[0x80 - cosine];
            }
        }
        else {
            if ((int)(cosine - 0x80) <= 0x40) {
                temp = aiSinQuarter[cosine - 0x80];
            }
            else {
                temp = aiSinQuarter[0x100 - cosine];
            }
        LAB_00439f8d:
            sine = -temp;
        }
        pSunSnakeHead->gob_xpos = (0xf - ((int)sign >> 24)) * sine + iSunSnakeStartX;
    }
    table = &pSunSnakeHead->gob_angle;
    temp = *table;
    value = UTL_TableAngle(pSunSnakeHead->gob_xpos - pSunSnakeHead->gob_xold,
                           pSunSnakeHead->gob_ypos - pSunSnakeHead->gob_yold);
    *table = UTL_AngleMinus64(value);
    /* No sudden turns of more than 10 of 256 */
    sine = pSunSnakeHead->gob_angle - temp;
    cosine = (int)sine >> 31;
    if ((int)((sine ^ cosine) - cosine) > 0xa0000) {
        pSunSnakeHead->gob_angle = temp;
    }
    for (i = 1; i < 8; i++) {
        part = apSunSnakeParts[i];
        SunSnakeUpdatePart(part);
        if (iSunSnakeState == 5 && iSunSnakeSpeed > 0xc0000) {
            part->gob_ypos = apSunSnakeParts[i - 1]->gob_ypos - 0x180000;
        }
        /* Part 2 has wings that flap */
        if (&apSunSnakeParts[i] == apSunSnakeParts + 2) {
            value = part->snk_stage;
            if (value < 3 || value > 7) {
                part->gob_currentFrameIndex = aiSnakeWingFrames[value];
            }
            else {
                part->gob_currentFrameIndex++;
                if (part->gob_currentFrameIndex > 11) {
                    GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, 320);
                    part->gob_currentFrameIndex = 3;
                }
            }
        }
        else {
            /* Tail: splinters fly while it is out of the wall */
            if (&apSunSnakeParts[i] == apSunSnakeParts + 7) {
                part->gob_currentFrameIndex = aiSnakeTailFrames[part->snk_stage];
                value = part->snk_stage;
                if (value > 1 && value < 9) {
                    SunSnakeAddDebris(part);
                }
                if (part->snk_stage == 9) {
                    return 1;
                }
            }
            else {
                part->gob_currentFrameIndex = aiSnakeBodyFrames[part->snk_stage];
            }
        }
        if (part->snk_stage < 2) {
            part->gob_angle = pSunSnakeHead->gob_angle;
        }
        else {
            value = UTL_TableAngle(part->gob_xpos - part->gob_xold, part->gob_ypos - part->gob_yold);
            value = UTL_AngleMinus64(value);
            part->gob_angle = value;
            if (abs(value - temp) > 0xa0000) {
                part->gob_angle = temp;
            }
        }
    }
    return 0;
}

/* 0x43A160
   Shadow of the snake: every part again, moved to the lower right and larger with the height above the wall */
void SunSnakeShadowDraw(GXObject *obj)
{
    int offset;
    SunSnake **ppPart;
    int *pHeight;
    int height;

    ppPart = apSunSnakeParts;
    for (pHeight = aSunSnakeHeights; pHeight < &aSunSnakeHeights[32]; pHeight += 4) {
        height = *pHeight;
        /* Larger with more height */
        offset = (height >> 8) * 160;
        obj->gob_xScale = ((int)((height / 0x60) & 0xffffff01U) >> 1) + 0x10000;
        obj->gob_xpos = (*ppPart)->gob_xpos + offset;
        obj->gob_ypos = (*ppPart)->gob_ypos + offset;
        obj->gob_angle = (*ppPart)->gob_angle;
        obj->gob_currentFrameGroup = (*ppPart)->gob_currentFrameGroup;
        obj->gob_currentFrameIndex = (*ppPart)->gob_currentFrameIndex;
        GOB_DisplayObjectScaleAndRotate(obj);
        ppPart++;
    }
}

/* 0x43A1F0
   Fixes the camera x to 32 and lets Gex talk now and then */
void SunSnakeCameraDoit(GXObject *obj)
{
    nSunSnakeCameraTicks++;
    if (nSunSnakeCameraTicks % 60 == 0) {
        SND_VoiceAddSituation(37);
    }
    if (nSunSnakeCameraTicks % 240 == 0) {
        SND_VoicePlay(37);
    }
    iCameraX = 0x200000;
    iCameraXFloored = 0x200000;
}

/* 0x43A240
   Sun Snake (type 315). The placed object with snk_role = 3 only controls; it adds the 8 parts, the shadow and
   the camera object */
void SunSnakeInit(SunSnake *obj, int bRemoved)
{
    SunSnake *part;
    GXObject *newObj;
    int i;
    SunSnake **ppPart;

    /* The controller makes the parts, the shadow and the camera object */
    if (obj->snk_role == 3) {
        i = 0;
        nSunSnakeTicks = 0;
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        obj->gob_removeDist = 0x30000000;
        for (ppPart = apSunSnakeParts; ppPart < apSunSnakeParts + 8; ppPart++) {
            part = (SunSnake *)GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            if (part != NULL) {
                *ppPart = part;
                part->snk_part = i;
                switch (i) {
                case 0:
                    pSunSnakeHead = part;
                    GOB_PutObjectInfrontOfObject((GXObject *)part, (GXObject *)pPlayer);
                    part->gob_currentFrameGroup = 4;
                    break;
                case 1:
                    part->gob_currentFrameGroup = 2;
                    break;
                case 2:
                    part->gob_currentFrameGroup = 6;
                    break;
                case 3:
                case 4:
                    part->gob_currentFrameGroup = 1;
                    break;
                case 5:
                case 6:
                    part->gob_currentFrameGroup = 0;
                    break;
                case 7:
                    part->gob_currentFrameGroup = 5;
                }
                part->gob_currentFrameIndex = 0;
                part->gob_doitFunc = NULL;
                if (ppPart > apSunSnakeParts) {
                    GOB_PutObjectBehindObject((GXObject *)part, (GXObject *)ppPart[-1]);
                }
            }
            i++;
        }
        SunSnakeResetParts(obj->gob_xpos, obj->gob_ypos);
        iSunSnakeState = 3;
        newObj = GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
        if (newObj != NULL) {
            GOB_PutObjectBehindObject(newObj, (GXObject *)pPlayer);
            newObj->gob_removeDist = 0x30000000;
            newObj->gob_doitFunc = NULL;
            newObj->gob_clidFunc = NULL;
            /* The shadow */
            newObj->gob_drawFunc = SunSnakeShadowDraw;
            newObj->gob_pixc = 0x82000081;
            newObj->gob_flags2 |= OB2_NO_INTERPOLATION;
        }
        newObj = GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
        if (newObj != NULL) {
            GOB_SetObjectDisplayPriority(newObj, 9);
            newObj->gob_removeDist = 0x30000000;
            /* Invisible object that moves the camera */
            newObj->gob_doitFunc = SunSnakeCameraDoit;
            newObj->gob_clidFunc = NULL;
            newObj->gob_drawFunc = NULL;
        }
    }
}

/* 0x43A410
   Sun snake (type 315), a boss run by code. End of the fight: Gex touches the remote (iScriptVar1 = 1), the
   gorilla dances and hits the ground (script of G043_21, iScriptVar1 = 2), one boulder falls every 3 ticks
   (iScriptVar2), and at 14 the snake falls */
void SunSnakeDoit(SunSnake *obj)
{
    int value;
    int fromX;
    int fromY;
    int toX;
    int toY;
    E_LEVEL level;

    level = iCurrentLevel;
    /* The gorilla has hit the ground: count the falling boulders */
    if (iScriptVar1 == 2) {
        if (nSunSnakeTicks % 3 == 0) {
            iScriptVar2++;
        }
        if (iScriptVar2 == 14) {
            iSunSnakeState = 4;
        }
    }
    nSunSnakeTicks++;
    switch (iSunSnakeState) {
    case 0:
        if (iDebugLevel > 1) {
            printf("HUNT\n");
        }
        SunSnakeChooseHoles(&fromX, &fromY, &toX, &toY);
        if (fromX != -1) {
            iSunSnakeDistance = UTL_TableDistance(fromX - toX, fromY - toY);
            value = UTL_TableAngle((fromX - toX) * 0x10000, (fromY - toY) * 0x10000);
            iSunSnakeAngle = UTL_AnglePlus64(value) >> 16;
            iSunSnakeStartX = fromX * 0x200000 + 0x340000;
            iSunSnakeStartY = (fromY + 1) * 0x200000;
            SunSnakeResetParts(iSunSnakeStartX, iSunSnakeStartY);
            SunSnakeStartDive();
            iSunSnakeState = 1;
            return;
        }
        break;
    case 1:
        if (iDebugLevel > 1) {
            printf("DIVE\n");
        }
        if (SunSnakeUpdate() != 0) {
            iSunSnakeState = 2;
            return;
        }
        break;
    case 2:
        nSunSnakeWaitTicks--;
        if (nSunSnakeWaitTicks < 0) {
            if (iDebugLevel > 1) {
                printf("END WAIT\n");
            }
            nSunSnakeWaitTicks = 30;
            if (bSunSnakeHit == 0) {
                iSunSnakeState = 0;
                return;
            }
            iSunSnakeState = 2;
            bSunSnakeHit = 0;
            return;
        }
        break;
    case 3:
        fromX = 5;
        fromY = 312;
        toX = 8;
        toY = 309;
        iSunSnakeDistance = UTL_TableDistance(-3, 3);
        value = UTL_TableAngle((fromX - toX) * 0x10000, (fromY - toY) * 0x10000);
        iSunSnakeAngle = UTL_AnglePlus64(value) >> 16;
        iSunSnakeStartX = fromX * 0x200000 + 0x340000;
        iSunSnakeStartY = (fromY + 1) * 0x200000;
        SunSnakeResetParts(iSunSnakeStartX, iSunSnakeStartY);
        SunSnakeStartDive();
        iSunSnakeState = 1;
        return;
    case 4:
        /* Falls through the whole level, the camera follows */
        fromY = 203;
        toY = 204;
        iSunSnakeDistance = 0xea00000;
        fromX = 4;
        toX = 4;
        iSunSnakeAngle = 0;
        iSunSnakeStartX = 0xb40000;
        iSunSnakeStartY = 0x19800000;
        SunSnakeResetParts(0xb40000, 0x19800000);
        SunSnakeStartDive();
        iSunSnakeAccl = 0xa200;
        iSunSnakeState = 5;
        return;
    case 5:
        if (SunSnakeUpdate() != 0) {
            nSunSnakeEndTicks = 180;
            iSunSnakeState = 6;
            SND_PlaySound2D(324, 255);
            return;
        }
        break;
    case 6:
        /* 6 seconds later: tally screen */
        iCameraY = 0x26d00000;
        nSunSnakeEndTicks--;
        if (nSunSnakeEndTicks < 0) {
            iSunSnakeState = 7;
            iGameMode = GM_TALLY;
            eExitTransition = ET_NONE;
            /* Byte access: the tally (level 0x44) gets LVF_BOSS */
            BYTE_AT(aLevelInfo[68].flags, 1) = BYTE_AT(aLevelInfo[68].flags, 1) | (LVF_BOSS >> 8);
            iCurrentLevel = LV_MAP_JUNGLE;
            abLevelProgress[level] |= LVP_FINISHED;
        }
    }
}

/* 0x43A780
   Object type 315 draw */
void SunSnakeDraw(SunSnake *obj)
{
    int iPart;

    iPart = obj->snk_part;
    if (iPart == 1 || iPart == 3 || iPart == 4 || iPart == 5 || iPart == 6) {
        obj->gob_angle = 0;
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x43A7C0
   Object type 315 collision */
void SunSnakeClid(SunSnake *obj, CollideInfo *clid)
{
    uint otherArea;
    uint ownArea;

    if (clid->cld_small != 0) {
        ownArea = obj->gob_phaClid->gxha_left & 0xffff;
        otherArea = obj->gob_phaClidWith->gxha_left & 0xffff;
        if (((byte)(obj->gob_pgobClidWith->gob_flags >> 8) & 0xf) == 2 && bInvincibilityPowerUp == 0 &&
            (ownArea == otherArea || ownArea == 1)) {
            if (iDebugLevel > 1) {
                printf("Damage To GEX\n");
            }
            PlayerTakeHit();
            return;
        }
        if (otherArea == 1) {
            bSunSnakeHit = 1;
        }
    }
}
