#include "gex.h"

/* 0x4373C0
   Bend of the neck at a distance from the body, one formula for each path */
int TurtleGetNeckCurve(int along)
{
    if (iTurtlePath == 1) {
        return (200 - along) * along * 4 / 1000;
    }
    if (iTurtlePath == 3) {
        return (180 - along) * along / 45 + (along - 150) * along * 4 / 270;
    }
    if (iTurtlePath == 2) {
        return (along - 180) * along / 70 + (140 - along) * along / 120;
    }
    if (iTurtlePath == 4) {
        return (100 - along) * along * 6 / 250 + (50 - along) * along * 2 / 500;
    }
    return 0;
}

/* 0x4374A0
   Scales a vector so that it fits UTL_TableAngle (-8 to 8) */
void TurtleScaleForAngleTable(int *dx, int *dy)
{
    int larger;
    int nShift;
    byte shift;
    uint sign;
    int limit;
    uint x;

    limit = 0x10000;
    sign = *dy >> 31;
    x = *dx;
    larger = (*dy ^ sign) - sign;
    nShift = (x ^ ((int)x >> 31)) - ((int)x >> 31);
    if (larger <= nShift) {
        larger = nShift;
    }
    for (nShift = 0; nShift < 8; nShift++) {
        if (larger < limit) {
            break;
        }
        limit *= 2;
    }
    nShift = 3 - nShift;
    shift = (byte)nShift;
    if (nShift > 0) {
        *dx = x << (shift & 0x1f);
        *dy <<= shift & 0x1f;
        return;
    }
    if (nShift < 0) {
        *dx = (int)x >> (-shift & 0x1f);
        *dy >>= -shift & 0x1f;
    }
}

/* 0x437500
   Moves the head along the path of the neck and turns it */
void TurtleHeadUpdate(GXObject *headObj)
{
    E_OB2 flags2;
    int temp;
    int alongX;
    int alongY;
    int mouthX;
    int mouthY;
    int baseX;
    int dy;
    int dx;

    headObj->gob_xold = headObj->gob_xpos;
    headObj->gob_yold = headObj->gob_ypos;
    headObj->gob_oldFlags = headObj->gob_flags;
    headObj->gob_oldGroup = headObj->gob_currentFrameGroup;
    headObj->gob_oldIndex = headObj->gob_currentFrameIndex;
    headObj->gob_leftEdge = 0;
    flags2 = headObj->gob_flags2;
    headObj->gob_rightEdge = 0;
    headObj->gob_topEdge = 0;
    headObj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    headObj->gob_flags2 = flags2;
    headObj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject(headObj) != 0) {
        return;
    }
    headObj->gob_flags2 = pTurtle->gob_flags2;
    /* The turtle was hit: back into the shell */
    if (iScriptVar1 != 0) {
        eKFBossState = KFBossState_RetractNeck;
        iScriptVar1 = 0;
    }
    if (GOB_GetHotSpot(pTurtle, 0, 0, &baseX, &mouthY) == 0) {
        /* nothing */
    }
    else {
        temp = iTurtleReachX * iTurtleHeadAttackTimer + (((iTurtleReachX * iTurtleHeadAttackTimer) >> 31) & 7U);
        alongX = temp >> 3;
        alongY = iTurtleReachY * iTurtleHeadAttackTimer + (((iTurtleReachY * iTurtleHeadAttackTimer) >> 31) & 7U);
        mouthX = baseX + pTurtle->gob_xpos;
        mouthY += pTurtle->gob_ypos;
        /* Path 4 goes down, so y counts; the others go sideways */
        baseX = mouthX;
        if (iTurtleReachY == 0x640000) {
            headObj->gob_ypos = mouthY + (alongY >> 3);
            alongY >>= 19;
            if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
                headObj->gob_xpos = TurtleGetNeckCurve(alongY) * 0x10000 + baseX;
            }
            else {
                headObj->gob_xpos = mouthX + TurtleGetNeckCurve(alongY) * -0x10000;
            }
        }
        else {
            headObj->gob_xpos = alongX + mouthX;
            if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
                headObj->gob_ypos = TurtleGetNeckCurve(temp >> 19) * 0x10000 + mouthY;
            }
            else {
                headObj->gob_ypos = TurtleGetNeckCurve(-alongX >> 16) * 0x10000 + mouthY;
            }
        }
        if (headObj->gob_xold == headObj->gob_xpos) {
            if (headObj->gob_platHitType == -1) {
                headObj->gob_platform = NULL;
            }
            headObj->gob_platHitType = -1;
            return;
        }
        dx = headObj->gob_xpos - headObj->gob_xold;
        /* Turn in the direction of the movement, but look forward on the way back */
        dy = headObj->gob_ypos - headObj->gob_yold;
        TurtleScaleForAngleTable(&dx, &dy);
        if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
            if (eKFBossState != KFBossState_ExtendNeck) {
                goto LAB_0043774b;
            }
            temp = UTL_TableAngle(dx, dy);
        }
        else if (eKFBossState == KFBossState_ExtendNeck) {
        LAB_0043774b:
            temp = UTL_TableAngle(dx, dy);
            temp = UTL_AngleMinus128(temp);
        }
        else {
            temp = UTL_TableAngle(dx, dy);
        }
        headObj->gob_angle = temp;
    }
    if (headObj->gob_platHitType == -1) {
        headObj->gob_platform = NULL;
    }
    headObj->gob_platHitType = -1;
}

/* 0x437790
   Puts one of the 10 neck parts between body and head (tnk_index = 0-9) */
void TurtleNeckSegmentUpdate(TurtleNeck *obj)
{
    int mouthY;
    int alongX;
    int alongY;
    E_OB2 flags2;
    int mouthX;
    int headY;
    int spotX;
    int dx;
    int spotY;

    headY = pTurtleHead->gob_ypos;
    alongX = pTurtleHead->gob_xpos;
    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        obj->gob_flags2 = pTurtle->gob_flags2;
        if (GOB_GetHotSpot(pTurtle, 0, 0, &spotX, &spotY) == 0) {
            mouthY = spotX;
            mouthX = spotX;
        }
        else {
            mouthY = pTurtle->gob_ypos + spotY;
            mouthX = pTurtle->gob_xpos + spotX;
        }
        /* Segment n is n/10 of the way from the body to the head */
        alongX = (alongX - mouthX) * obj->tnk_index / 10;
        alongY = (headY - mouthY) * obj->tnk_index / 10;
        if (iTurtleReachY == 0x640000) {
            obj->gob_ypos = mouthY + alongY;
            alongY >>= 16;
            if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
                obj->gob_xpos = TurtleGetNeckCurve(alongY) * 0x10000 + mouthX;
            }
            else {
                obj->gob_xpos = mouthX + TurtleGetNeckCurve(alongY) * -0x10000;
            }
        }
        else {
            obj->gob_xpos = mouthX + alongX;
            if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
                obj->gob_ypos = TurtleGetNeckCurve(alongX >> 16) * 0x10000 + mouthY;
            }
            else {
                obj->gob_ypos = TurtleGetNeckCurve(-alongX >> 16) * 0x10000 + mouthY;
            }
        }
        /* Turn the picture to the direction it moved in */
        if (obj->gob_xold != obj->gob_xpos) {
            dx = obj->gob_xpos - obj->gob_xold;
            headY = obj->gob_ypos - obj->gob_yold;
            TurtleScaleForAngleTable(&dx, &headY);
            if (eKFBossState == KFBossState_RetractNeck) {
                alongX = UTL_TableAngle(dx, headY);
            }
            else {
                alongX = UTL_TableAngle(dx, headY);
                alongX = UTL_AngleMinus128(alongX);
            }
            obj->gob_angle = alongX;
        }
        if (obj->gob_platHitType == -1) {
            obj->gob_platform = NULL;
        }
        obj->gob_platHitType = -1;
    }
}

/* 0x4379D0
   Path of the neck: 1 straight, 2 up, 3 down and forward, 4 down. Aims at Gex, but every 4th attack takes the
   paths in turn */
void TurtleChooseAttackDirection(GXObject *obj)
{
    int dy;
    int dx;
    int mouthX;
    int mouthY;
    bool bFarInFront;

    dx = pPlayer->gob_xpos - obj->gob_xpos;
    dy = pPlayer->gob_ypos - obj->gob_ypos;
    nTurtleAttacks++;
    if (nTurtleAttacks % 4 == 0) {
        /* Every 4th attack: next path */
        iTurtleNextPath++;
        if (iTurtleNextPath > 4) {
            iTurtleNextPath = 1;
        }
        iTurtlePath = iTurtleNextPath;
    }
    else {
        if (GOB_GetHotSpot(obj, 0, 0, &mouthX, &mouthY) != 0) {
            dx -= mouthX;
            dy -= mouthY;
        }
        if (dy < -0x1fffff || dy >= 0x200000) {
            if (dy < -0x200000) {
                /* Gex is more than 32 pixels higher */
                iTurtlePath = 2;
            }
            else {
                if (dy > 0x200000) {
                    if ((obj->gob_flags & OB_FLIPX) == 0) {
                        bFarInFront = dx > 0x400000;
                    }
                    else {
                        bFarInFront = dx < -0x400000;
                    }
                    if (bFarInFront) {
                        iTurtlePath = 3;
                        if ((obj->gob_flags & OB_FLIPX) == 0) {
                            iTurtleReachX = aiTurtleReachX[iTurtlePath] << 16;
                        }
                        else {
                            iTurtleReachX = aiTurtleReachX[iTurtlePath] * -0x10000;
                        }
                        iTurtleReachY = aiTurtleReachY[iTurtlePath] << 16;
                        return;
                    }
                }
                iTurtlePath = 4;
            }
        }
        else {
            iTurtlePath = 1;
        }
    }
    if ((obj->gob_flags & OB_FLIPX) == 0) {
        iTurtleReachX = aiTurtleReachX[iTurtlePath] << 16;
    }
    else {
        iTurtleReachX = aiTurtleReachX[iTurtlePath] * -0x10000;
    }
    iTurtleReachY = aiTurtleReachY[iTurtlePath] << 16;
}

/* 0x437B20
   Head and neck hurt Gex */
void TurtleHeadClid(GXObject *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0 && ((byte)(obj->gob_pgobClidWith->gob_flags >> 8) & 0xf) == 2) {
        if (iDebugLevel > 1) {
            DEBUG_Printf("Damage To GEX\n");
        }
        PlayerTakeHit();
    }
}

/* 0x437B70
   CUT ATTACK of Toxic Turtle: the head shoots out on a long neck and comes back. Call it every tick; returns 1
   at the end.
   No level script calls it, but it works (tested) when the body shows animation 9. Animations 12 = head, 13 =
   neck part.
   Without a hot spot for the neck in the current frame no head is made and the next tick crashes */
int TurtleHeadAttack(GXObject *turtle)
{
    E_KFBossState state;
    GXObject *head;
    TurtleNeck *neckPart;
    int result;
    int segIdx;
    int spawnOffsetX;
    int spawnOffsetY;
    GXObject *neckOut;
    GXObject *neckBack;
    int i;
    int j;
    int k;

    state = eKFBossState;
    pTurtle = turtle;
    switch (eKFBossState) {
    case KFBossState_Init:
        /* Create head and 10 neck parts at the hot spot of the body */
        TurtleChooseAttackDirection(turtle);
        segIdx = GOB_GetHotSpot(turtle, 0, 0, &spawnOffsetX, &spawnOffsetY);
        result = 0;
        if (segIdx != 0) {
            head = GOB_AddObject(OBT_TOXIC_TURTLE, spawnOffsetX, spawnOffsetY, turtle->gob_objectLoadData);
            if (head != NULL) {
                pTurtleHead = head;
                head->gob_currentFrameGroup = 12;
                head->gob_currentFrameIndex = 0;
                head->gob_flags = turtle->gob_flags;
                head->gob_xpos = turtle->gob_xpos + spawnOffsetX;
                head->gob_ypos = turtle->gob_ypos + spawnOffsetY;
                head->gob_doitFunc = NULL;
                head->gob_clidFunc = TurtleHeadClid;
                head->gob_drawFunc = GOB_DrawWithParentOffset;
                head->gob_xScale = turtle->gob_xScale;
                head->gob_yScale = turtle->gob_yScale;
                GOB_PutObjectInfrontOfObject(head, pTurtle);
            }
            for (segIdx = 0; segIdx < 10; segIdx++) {
                neckPart = (TurtleNeck *)GOB_AddObject(OBT_TOXIC_TURTLE, spawnOffsetX, spawnOffsetY,
                                                       turtle->gob_objectLoadData);
                result = 0;
                if (neckPart != NULL) {
                    neckPart->gob_currentFrameGroup = 13;
                    neckPart->gob_currentFrameIndex = 0;
                    neckPart->gob_flags = turtle->gob_flags;
                    neckPart->gob_xpos = turtle->gob_xpos + spawnOffsetX;
                    neckPart->gob_ypos = turtle->gob_ypos + spawnOffsetY;
                    neckPart->gob_doitFunc = NULL;
                    neckPart->gob_clidFunc = TurtleHeadClid;
                    neckPart->gob_drawFunc = GOB_DrawWithParentOffset;
                    neckPart->tnk_index = segIdx;
                    apTurtleNeck[segIdx] = (GXObject *)neckPart;
                    neckPart->gob_xScale = turtle->gob_xScale;
                    neckPart->gob_yScale = turtle->gob_yScale;
                    GOB_PutObjectInfrontOfObject((GXObject *)neckPart, pTurtle);
                    /* Returns junk here (last value in EAX); only 1 has a meaning for the caller */
                    result = 0;
                }
            }
        }
        eKFBossState = KFBossState_ExtendNeck;
        return result;
    case KFBossState_ExtendNeck:
        /* 7 ticks out, or until the edge of the arena */
        if (iTurtleHeadAttackTimer + 1 > 7 || pTurtleHead->gob_xpos > 0x1960000 || pTurtleHead->gob_ypos > 0xda0000 ||
            pTurtleHead->gob_xpos < 0x200000) {
            eKFBossState = KFBossState_RetractNeck;
            return 0;
        }
        iTurtleHeadAttackTimer++;
        TurtleHeadUpdate(pTurtleHead);
        for (i = 0; i < 10; i++) {
            neckOut = apTurtleNeck[i];
            TurtleNeckSegmentUpdate((TurtleNeck *)neckOut);
        }
        return 0;
    case KFBossState_RetractNeck:
        /* Same way back */
        iTurtleHeadAttackTimer--;
        TurtleHeadUpdate(pTurtleHead);
        for (j = 0; j < 10; j++) {
            neckBack = apTurtleNeck[j];
            TurtleNeckSegmentUpdate((TurtleNeck *)neckBack);
        }
        result = iTurtleHeadAttackTimer;
        if (iTurtleHeadAttackTimer <= 0) {
            eKFBossState = KFBossState_Wait;
            return iTurtleHeadAttackTimer;
        }
        break;
    case KFBossState_Wait:
        eKFBossState = KFBossState_Cleanup;
        return state;
    case KFBossState_Cleanup:
        /* Remove everything, ready for the next attack */
        GOB_RemoveMapObject(pTurtleHead);
        pTurtleHead = NULL;
        for (k = 0; k < 10; k++) {
            GOB_RemoveMapObject(apTurtleNeck[k]);
            apTurtleNeck[k] = NULL;
        }
        eKFBossState = KFBossState_Init;
        result = 1;
        break;
    default:
        printf("This sucks.  The KFBossState is BAD!  It equals: %d which is obviously an unlucky number!\n",
               eKFBossState);
        return 0;
    }
    return result;
}
