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
    angle = ((pos - from) * 0x80) / value;
    if ((int)angle < 0) {
        if (-0x101 < (int)angle) {
            if (-0x81 < (int)angle) {
                if ((int)angle < -0x40) {
                    return -aiSinQuarter[angle + 128];
                }
                return -aiSinQuarter[((from - pos) * 0x80) / value];
            }
            value = ((from - pos) * 0x80) / value;
            if (value + -0x80 < 0x41) {
                return aiSinQuarter[value - 128];
            }
            return aiSinQuarter[angle + 256];
        }
        angle = ((from - pos) * 0x80) / value;
        sign = (int)angle >> 0x1f;
        value = ((angle ^ sign) - sign & 0xff ^ sign) - sign;
        if (value < 0x81) {
            if (value < 0x41) {
                return -aiSinQuarter[value];
            }
            return -aiSinQuarter[128 - value];
        }
        if (value + -0x80 < 0x41) {
            return aiSinQuarter[value - 128];
        }
        return aiSinQuarter[256 - value];
    }
    if ((int)angle < 0x101) {
        if ((int)angle < 0x81) {
            if ((int)angle < 0x41) {
                return aiSinQuarter[angle];
            }
            return aiSinQuarter[((from - pos) * 0x80) / value + 128];
        }
        if ((int)(angle - 0x80) < 0x41) {
            return -aiSinQuarter[angle - 128];
        }
        return -aiSinQuarter[((from - pos) * 0x80) / value + 256];
    }
    sign = (int)angle >> 0x1f;
    value = ((angle ^ sign) - sign & 0xff ^ sign) - sign;
    if (value < 0x81) {
        if (value < 0x41) {
            return aiSinQuarter[value];
        }
        return aiSinQuarter[128 - value];
    }
    if (value + -0x80 < 0x41) {
        return -aiSinQuarter[value - 128];
    }
    return -aiSinQuarter[256 - value];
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

    first = iCameraY >> 0x15;
    nVisible = 0;
    /* Holes are sorted by y; at most 3 on the screen are used */
    pHoleY = aSunSnakeHoles + 1;
    pVisible = aSunSnakeVisibleHoles;
    do {
        value = *pHoleY;
        if (first + 7 < value) break;
        pNext = pVisible;
        if ((first + -1 <= value) && (pVisible < aSunSnakeVisibleHoles + 6)) {
            pNext = pVisible + 2;
            nVisible++;
            *pVisible = pHoleY[-1];
            pVisible[1] = value;
        }
        pHoleY += 2;
        pVisible = pNext;
    } while (pHoleY < &aSunSnakeHoles[201]);
    if (nVisible < 2) {
        *fromX = -1;
        *fromY = -1;
        *toX = -1;
        *toY = -1;
        return;
    }
    first = rand();
    first = first % nVisible;
    do {
        value = rand();
        value = value % nVisible;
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
    uint sign;

    sign = nSunSnakeTicks >> 0x1f;
    if (((nSunSnakeTicks ^ sign) - sign & 1 ^ sign) == sign) {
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

    value = UTL_ReallyRandom(2);
    if (value == 0) {
        value = UTL_ReallyRandom(8);
        value = value * -0x10000;
    }
    else {
        value = UTL_ReallyRandom(8);
        value = value << 0x10;
    }
    dx = UTL_ReallyRandom(2);
    if (dx == 0) {
        dx = UTL_ReallyRandom(8);
        dx = dx * -0x10000;
    }
    else {
        dx = UTL_ReallyRandom(8);
        dx = dx << 0x10;
    }
    /* Up to 7 px away in both directions */
    debris = GOB_AddObject(OBT_SUN_SNAKE,obj->gob_xpos + dx,obj->gob_ypos + value, obj->gob_objectLoadData);
    if (debris != NULL) {
        debris->gob_doitFunc = SunSnakeDebrisDoit;
        value = UTL_ReallyRandom(2);
        if (value == 0) {
            value = UTL_ReallyRandom(0x50000);
            value = -value;
        }
        else {
            value = UTL_ReallyRandom(0x50000);
        }
        /* Flies off with up to 5 px per tick */
        debris->gob_xVel = value;
        value = UTL_ReallyRandom(2);
        if (value == 0) {
            value = UTL_ReallyRandom(0x50000);
            value = -value;
        }
        else {
            value = UTL_ReallyRandom(0x50000);
        }
        debris->gob_yVel = value;
        debris->gob_currentFrameGroup = 3;
        GOB_PutObjectInfrontOfObject(debris,(GXObject *)obj);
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

    pStage = aaSunSnakeStages;
    ppPart = apSunSnakeParts;
    offset = 0;
    do {
        part = *ppPart;
        *pStage = 0;
        pStage[1] = 0;
        pStage[2] = 0;
        pStage += 3;
        part->snk_stage = 0;
        (*ppPart)->gob_currentFrameIndex = 0;
        samePart = *ppPart;
        /* offset = part number * 16: one entry of aSunSnakeTrail and 4 heights */
        *(int *)((int)&aSunSnakeTrail[0].sst_x2 + offset) = x;
        *(uint *)((int)aSunSnakeHeights + offset) = 0;
        *(int *)((int)&aSunSnakeTrail[0].sst_y2 + offset) = y;
        *(uint *)((int)aSunSnakeHeights + offset + 4) = 0;
        *(int *)((int)&aSunSnakeTrail[0].sst_x1 + offset) = x;
        *(uint *)((int)aSunSnakeHeights + offset + 8) = 0;
        *(int *)((int)&aSunSnakeTrail[0].sst_y1 + offset) = y;
        samePart->gob_xold = x;
        (*ppPart)->gob_yold = y;
        (*ppPart)->gob_xpos = x;
        (*ppPart)->gob_ypos = y;
        ppPart++;
        offset += 0x10;
    } while (pStage < aaSunSnakeStages + 24);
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
    if (i < 1) {
        if (iSunSnakeState != 5) {
            arc = SunSnakeGetArc(0,iSunSnakeDistance,iSunSnakeTravelled);
            aSunSnakeHeights[i * 4] = (arc & 0xffffff00) * 0x60;
            goto LAB_00439741;
        }
        height = iSunSnakeTravelled;
        if (0x600000 < iSunSnakeTravelled) {
            height = 0x600000;
        }
    }
    else {
        /* = aSunSnakeHeights of the part before, 3 ticks ago */
        height = aSunSnakeHeights[i * 4 - 1];
    }
    aSunSnakeHeights[i * 4] = height;
LAB_00439741:
    if (0 < i) {
        if (iSunSnakeState != 5) {
            /* = x2, y2 and stage 2 of the part before */
            apSunSnakeParts[i]->gob_xpos = aSunSnakeTrail[i - 1].sst_x2;
            apSunSnakeParts[i]->gob_ypos = aSunSnakeTrail[i - 1].sst_y2;
            part->snk_stage = aaSunSnakeStages[i * 3 - 1];
            return;
        }
        if (0 < i) {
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
    pSunSnakeHead->gob_angle = iSunSnakeAngle << 0x10;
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
    SunSnake **ppPart;
    SunSnake *part;
    bool bBefore;

    SunSnakeUpdatePart(pSunSnakeHead);
    temp = pSunSnakeHead->snk_stage;
    /* Comes out of the hole: one frame every 5 ticks */
    if (temp < 2) {
        if ((temp == 1) && (nSunSnakeTicks % 5 == 0)) {
            pSunSnakeHead->gob_currentFrameIndex++;
            if (3 < pSunSnakeHead->gob_currentFrameIndex) {
                pSunSnakeHead->gob_currentFrameIndex = 4;
                pSunSnakeHead->snk_stage = 2;
                GOB_PutObjectInfrontOfObject((GXObject *)pSunSnakeHead,(GXObject *)apSunSnakeParts[1]);
            }
            return 0;
        }
        if (temp == 0) {
            GOB_PutObjectBehindObject((GXObject *)pSunSnakeHead,(GXObject *)pPlayer);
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
            iCameraY = pSunSnakeHead->gob_ypos + -0xa00000;
            if (0x26d00000 < iCameraY) {
                iCameraY = 0x26d00000;
            }
            if (0xf0000 < iSunSnakeSpeed) {
                iSunSnakeSpeed = 0xf0000;
            }
        }
        temp = iSunSnakeSpeed + iSunSnakeTravelled;
        bBefore = iSunSnakeTravelled < iSunSnakeDistance + -0x20000;
        iSunSnakeTravelled = temp;
        if ((bBefore) && (iSunSnakeDistance + -0x20000 <= temp)) {
            /* Lands in the other hole */
            GOB_MakeSoundDefault((GXObject *)pSunSnakeHead,0x13e);
        }
        if (iSunSnakeTravelled < iSunSnakeDistance + -0x20000) {
            /* Stage (work2) 2-9 along the way chooses the frame */
            if (iSunSnakeTravelled < 0xf0000) {
                GOB_MakeSoundDefault((GXObject *)pSunSnakeHead,0x13f);
                pSunSnakeHead->snk_stage = 2;
            }
            else if (iSunSnakeTravelled < 0x1e0000) {
                pSunSnakeHead->snk_stage = 3;
            }
            else if (iSunSnakeTravelled < 0x2d0000) {
                pSunSnakeHead->snk_stage = 4;
            }
            else if (iSunSnakeDistance + -0xf0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 8;
            }
            else if (iSunSnakeDistance + -0x1e0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 7;
            }
            else if (iSunSnakeDistance + -0x2d0000 < iSunSnakeTravelled) {
                pSunSnakeHead->snk_stage = 6;
            }
            else {
                pSunSnakeHead->snk_stage = 5;
            }
        }
        else {
            pSunSnakeHead->snk_stage = 9;
        }
        if ((iSunSnakeDistance >> 1 < iSunSnakeTravelled) && (iSunSnakeState != 5)) {
            iSunSnakeAccl = -0x6000;
        }
        pSunSnakeHead->gob_currentFrameIndex = aiSnakeHeadFrames[pSunSnakeHead->snk_stage];
    }
    /* Inlined sine and cosine of the angle */
    if (iSunSnakeAngle < 0) {
        if (iSunSnakeAngle < -0x100) {
            sine = -iSunSnakeAngle >> 0x1f;
            temp = ((-iSunSnakeAngle ^ sine) - sine & 0xff ^ sine) - sine;
            if (temp < 0x81) {
                if (temp < 0x41) {
                    sine = aiSinQuarter[temp];
                }
                else {
                    sine = aiSinQuarter[128 - temp];
                }
            }
            else if (temp + -0x80 < 0x41) {
                sine = -aiSinQuarter[temp - 128];
            }
            else {
                sine = -aiSinQuarter[256 - temp];
            }
        }
        else if (iSunSnakeAngle < -0x80) {
            if (-0x80 - iSunSnakeAngle < 0x41) {
                sine = -aiSinQuarter[-128 - iSunSnakeAngle];
            }
            else {
                sine = -aiSinQuarter[iSunSnakeAngle + 256];
            }
        }
        else {
            if (-0x41 < iSunSnakeAngle) {
                table = aiSinQuarter;
                goto LAB_00439c30;
            }
            sine = aiSinQuarter[iSunSnakeAngle + 128];
        }
LAB_00439c3d:
        sine = -sine;
    }
    else if (iSunSnakeAngle < 0x101) {
        if (0x80 < iSunSnakeAngle) {
            if (iSunSnakeAngle + -0x80 < 0x41) {
                sine = aiSinQuarter[iSunSnakeAngle - 128];
            }
            else {
                table = (aiSinQuarter + 256);
LAB_00439c30:
                sine = table[-iSunSnakeAngle];
            }
            goto LAB_00439c3d;
        }
        if (iSunSnakeAngle < 0x41) {
            sine = aiSinQuarter[iSunSnakeAngle];
        }
        else {
            sine = aiSinQuarter[128 - iSunSnakeAngle];
        }
    }
    else {
        sine = iSunSnakeAngle >> 0x1f;
        temp = ((iSunSnakeAngle ^ sine) - sine & 0xff ^ sine) - sine;
        if (0x80 < temp) {
            if (temp + -0x80 < 0x41) {
                sine = aiSinQuarter[temp - 128];
            }
            else {
                sine = aiSinQuarter[256 - temp];
            }
            goto LAB_00439c3d;
        }
        if (temp < 0x41) {
            sine = aiSinQuarter[temp];
        }
        else {
            sine = aiSinQuarter[128 - temp];
        }
    }
    cosine = iSunSnakeAngle + 0x40;
    if ((int)cosine < 0) {
        if ((int)cosine < -0x100) {
            cosine = (int)(-iSunSnakeAngle - 0x40U) >> 0x1f;
            temp = ((-iSunSnakeAngle - 0x40U ^ cosine) - cosine & 0xff ^ cosine) - cosine;
            if (temp < 0x81) {
                if (temp < 0x41) {
                    negCosine = aiSinQuarter[temp];
                }
                else {
                    negCosine = aiSinQuarter[128 - temp];
                }
            }
            else if (temp + -0x80 < 0x41) {
                negCosine = -aiSinQuarter[temp - 128];
            }
            else {
                negCosine = -aiSinQuarter[256 - temp];
            }
        }
        else if ((int)cosine < -0x80) {
            if (-0xc0 - iSunSnakeAngle < 0x41) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCosine = -aiSinQuarter[-192 - iSunSnakeAngle];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCosine = -aiSinQuarter[iSunSnakeAngle + 320];
            }
        }
        else {
            if (-0x41 < (int)cosine) {
                table = (int *)(aiSinQuarter - 64);
                goto LAB_00439dc7;
            }
            negCosine = aiSinQuarter[iSunSnakeAngle + 192];
        }
LAB_00439dd4:
        cosine = -negCosine;
    }
    else if ((int)cosine < 0x101) {
        if (0x80 < (int)cosine) {
            if (iSunSnakeAngle + -0x40 < 0x41) {
                negCosine = (int)aiSinQuarter[iSunSnakeAngle - 64];
            }
            else {
                table = (aiSinQuarter + 192);
LAB_00439dc7:
                negCosine = *(int *)((int)table + iSunSnakeAngle * -4);
            }
            goto LAB_00439dd4;
        }
        if ((int)cosine < 0x41) {
            cosine = aiSinQuarter[iSunSnakeAngle + 0x40];
        }
        else {
            cosine = aiSinQuarter[0x40 - iSunSnakeAngle];
        }
    }
    else {
        sign = (int)cosine >> 0x1f;
        temp = ((cosine ^ sign) - sign & 0xff ^ sign) - sign;
        if (0x80 < temp) {
            if (temp + -0x80 < 0x41) {
                negCosine = aiSinQuarter[temp - 128];
            }
            else {
                negCosine = aiSinQuarter[256 - temp];
            }
            goto LAB_00439dd4;
        }
        if (temp < 0x41) {
            cosine = aiSinQuarter[temp];
        }
        else {
            cosine = aiSinQuarter[128 - temp];
        }
    }
    temp = iSunSnakeTravelled >> 0x10;
    /* Head = start + direction * way */
    pSunSnakeHead->gob_xpos = iSunSnakeStartX - sine * temp;
    pSunSnakeHead->gob_ypos = iSunSnakeStartY + cosine * temp;
    if (iSunSnakeState != 5) goto LAB_00439fab;
    sign = pSunSnakeHead->gob_ypos - iSunSnakeStartY;
    sine = sign & 0xff0000;
    cosine = (int)sine >> 0x10;
    if (sine < 0x1000001) {
        if (0x800000 < sine) {
            if (0x40 < (int)(cosine - 0x80)) goto LAB_00439f86;
            temp = aiSinQuarter[cosine - 128];
            goto LAB_00439f8d;
        }
        if (sine < 0x400001) {
            sine = aiSinQuarter[cosine];
        }
        else {
            sine = aiSinQuarter[128 - cosine];
        }
    }
    else if (cosine < 0x81) {
        if (cosine < 0x41) {
            sine = aiSinQuarter[cosine];
        }
        else {
            sine = aiSinQuarter[128 - cosine];
        }
    }
    else {
        if ((int)(cosine - 0x80) < 0x41) {
            temp = aiSinQuarter[cosine - 128];
        }
        else {
LAB_00439f86:
            temp = aiSinQuarter[256 - cosine];
        }
LAB_00439f8d:
        sine = -temp;
    }
    pSunSnakeHead->gob_xpos = (0xf - ((int)sign >> 0x18)) * sine + iSunSnakeStartX;
LAB_00439fab:
    table = &pSunSnakeHead->gob_angle;
    temp = *table;
    value = UTL_TableAngle(pSunSnakeHead->gob_xpos - pSunSnakeHead->gob_xold, pSunSnakeHead->gob_ypos - pSunSnakeHead->gob_yold);
    value = UTL_AngleMinus64(value);
    *table = value;
    /* No sudden turns of more than 10 of 256 */
    sine = pSunSnakeHead->gob_angle - temp;
    cosine = (int)sine >> 0x1f;
    if (0xa0000 < (int)((sine ^ cosine) - cosine)) {
        pSunSnakeHead->gob_angle = temp;
    }
    ppPart = apSunSnakeParts + 1;
    do {
        part = *ppPart;
        SunSnakeUpdatePart(part);
        if ((iSunSnakeState == 5) && (0xc0000 < iSunSnakeSpeed)) {
            part->gob_ypos = ppPart[-1]->gob_ypos + -0x180000;
        }
        /* Part 2 has wings that flap */
        if (ppPart == apSunSnakeParts + 2) {
            value = part->snk_stage;
            if ((value < 3) || (7 < value)) {
                part->gob_currentFrameIndex = aiSnakeWingFrames[value];
            }
            else {
                value = part->gob_currentFrameIndex + 1;
                part->gob_currentFrameIndex = value;
                if (0xb < value) {
                    GOB_MakeSoundDefault((GXObject *)pSunSnakeHead,0x140);
                    part->gob_currentFrameIndex = 3;
                }
            }
        }
        else {
            /* Tail: splinters fly while it is out of the wall */
            if (ppPart == apSunSnakeParts + 7) {
                part->gob_currentFrameIndex = aiSnakeTailFrames[part->snk_stage];
                value = part->snk_stage;
                if ((1 < value) && (value < 9)) {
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
            value = UTL_TableAngle(part->gob_xpos - part->gob_xold,part->gob_ypos - part->gob_yold);
            value = UTL_AngleMinus64(value);
            part->gob_angle = value;
            sine = value - temp >> 0x1f;
            if (0xa0000 < (int)((value - temp ^ sine) - sine)) {
                part->gob_angle = temp;
            }
        }
        ppPart++;
    } while (ppPart < apSunSnakeParts + 8);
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

    pHeight = aSunSnakeHeights;
    ppPart = apSunSnakeParts;
    do {
        height = *pHeight;
        pHeight += 4;
        /* Larger with more height */
        offset = (height >> 8) * 0xa0;
        obj->gob_xScale = ((int)(height / 0x60 & 0xffffff01U) >> 1) + 0x10000;
        obj->gob_xpos = (*ppPart)->gob_xpos + offset;
        obj->gob_ypos = (*ppPart)->gob_ypos + offset;
        obj->gob_angle = (*ppPart)->gob_angle;
        obj->gob_currentFrameGroup = (*ppPart)->gob_currentFrameGroup;
        obj->gob_currentFrameIndex = (*ppPart)->gob_currentFrameIndex;
        GOB_DisplayObjectScaleAndRotate(obj);
        ppPart++;
    } while (pHeight < &aSunSnakeHeights[32]);
}

/* 0x43A1F0
   Fixes the camera x to 32 and lets Gex talk now and then */
void SunSnakeCameraDoit(GXObject *obj)
{
    nSunSnakeCameraTicks++;
    if (nSunSnakeCameraTicks % 0x3c == 0) {
        SND_VoiceAddSituation(0x25);
    }
    if (nSunSnakeCameraTicks % 0xf0 == 0) {
        SND_VoicePlay(0x25);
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
        ppPart = apSunSnakeParts;
        nSunSnakeTicks = 0;
        obj->gob_drawFunc = NULL;
        obj->gob_clidFunc = NULL;
        obj->gob_removeDist = 0x30000000;
        do {
            part = (SunSnake *) GOB_AddObject(OBT_SUN_SNAKE,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
            if (part != NULL) {
                *ppPart = part;
                part->snk_part = i;
                switch(i) {
                case 0:
                    pSunSnakeHead = part;
                    GOB_PutObjectInfrontOfObject((GXObject *)part,(GXObject *)pPlayer);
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
                if (apSunSnakeParts < ppPart) {
                    GOB_PutObjectBehindObject((GXObject *)part,(GXObject *)ppPart[-1]);
                }
            }
            ppPart++;
            i++;
        } while (ppPart < apSunSnakeParts + 8);
        SunSnakeResetParts(obj->gob_xpos,obj->gob_ypos);
        iSunSnakeState = 3;
        newObj = GOB_AddObject(OBT_SUN_SNAKE,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
        if (newObj != NULL) {
            GOB_PutObjectBehindObject(newObj,(GXObject *)pPlayer);
            newObj->gob_removeDist = 0x30000000;
            newObj->gob_doitFunc = NULL;
            newObj->gob_clidFunc = NULL;
            /* The shadow */
            newObj->gob_drawFunc = SunSnakeShadowDraw;
            newObj->gob_pixc = 0x82000081;
            newObj->gob_flags2 |= OB2_NO_INTERPOLATION;
        }
        newObj = GOB_AddObject(OBT_SUN_SNAKE,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
        if (newObj != NULL) {
            GOB_SetObjectDisplayPriority(newObj,9);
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
        if (iScriptVar2 == 0xe) {
            iSunSnakeState = 4;
        }
    }
    nSunSnakeTicks++;
    switch(iSunSnakeState) {
    case 0:
        if (1 < iDebugLevel) {
            printf("HUNT\n");
        }
        SunSnakeChooseHoles(&fromX,&fromY,&toX,&toY);
        if (fromX != -1) {
            iSunSnakeDistance = UTL_TableDistance(fromX - toX,fromY - toY);
            value = UTL_TableAngle((fromX - toX) * 0x10000,(fromY - toY) * 0x10000);
            value = UTL_AnglePlus64(value);
            iSunSnakeAngle = value >> 0x10;
            iSunSnakeStartX = fromX * 0x200000 + 0x340000;
            iSunSnakeStartY = (fromY + 1) * 0x200000;
            SunSnakeResetParts(iSunSnakeStartX,iSunSnakeStartY);
            SunSnakeStartDive();
            iSunSnakeState = 1;
            return;
        }
        break;
    case 1:
        if (1 < iDebugLevel) {
            printf("DIVE\n");
        }
        value = SunSnakeUpdate();
        if (value != 0) {
            iSunSnakeState = 2;
            return;
        }
        break;
    case 2:
        nSunSnakeWaitTicks--;
        if (nSunSnakeWaitTicks < 0) {
            if (1 < iDebugLevel) {
                printf("END WAIT\n");
            }
            nSunSnakeWaitTicks = 0x1e;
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
        fromY = 0x138;
        toX = 8;
        toY = 0x135;
        iSunSnakeDistance = UTL_TableDistance(-3,3);
        value = UTL_TableAngle((fromX - toX) * 0x10000,(fromY - toY) * 0x10000);
        value = UTL_AnglePlus64(value);
        iSunSnakeAngle = value >> 0x10;
        iSunSnakeStartX = fromX * 0x200000 + 0x340000;
        iSunSnakeStartY = (fromY + 1) * 0x200000;
        SunSnakeResetParts(iSunSnakeStartX,iSunSnakeStartY);
        SunSnakeStartDive();
        iSunSnakeState = 1;
        return;
    case 4:
        /* Falls through the whole level, the camera follows */
        fromY = 0xcb;
        toY = 0xcc;
        iSunSnakeDistance = 0xea00000;
        fromX = 4;
        toX = 4;
        iSunSnakeAngle = 0;
        iSunSnakeStartX = 0xb40000;
        iSunSnakeStartY = 0x19800000;
        SunSnakeResetParts(0xb40000,0x19800000);
        SunSnakeStartDive();
        iSunSnakeAccl = 0xa200;
        iSunSnakeState = 5;
        return;
    case 5:
        value = SunSnakeUpdate();
        if (value != 0) {
            nSunSnakeEndTicks = 0xb4;
            iSunSnakeState = 6;
            SND_PlaySound2D(0x144,0xff);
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
            BYTE_AT(aLevelInfo[0x44].flags, 1) = BYTE_AT(aLevelInfo[0x44].flags, 1) | LVF_BOSS >> 8;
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
    if ((((iPart == 1) || (iPart == 3)) || (iPart == 4)) || ((iPart == 5 || (iPart == 6)))) {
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
        if (((((byte)(obj->gob_pgobClidWith->gob_flags >> 8) & 0xf) == 2) && (bInvincibilityPowerUp == 0)) && ((ownArea == otherArea || (ownArea == 1)))) {
            if (1 < iDebugLevel) {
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
