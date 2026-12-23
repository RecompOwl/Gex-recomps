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
    int limit;
    int nShift;

    larger = abs(*dy);
    if (larger <= abs(*dx)) {
        larger = abs(*dx);
    }
    limit = 0x10000;
    for (nShift = 0; nShift < 8 && larger >= limit; nShift++) {
        limit *= 2;
    }
    nShift = 3 - nShift;
    if (nShift > 0) {
        *dx <<= nShift;
        *dy <<= nShift;
    }
    else if (nShift < 0) {
        *dx >>= -nShift;
        *dy >>= -nShift;
    }
}

/* 0x437500
   Moves the head along the path of the neck and turns it */
void TurtleHeadUpdate(GXObject *headObj)
{
    int baseX;
    int baseY;
    int alongX;
    int alongY;
    int dx;
    int dy;
    int angle;
    bool bFlipped;

    GOB_SaveOldState(headObj);
    if (OBI_CheckRemoveObject(headObj) != 0) {
        return;
    }
    headObj->gob_flags2 = pTurtle->gob_flags2;
    /* The turtle was hit: back into the shell */
    if (iScriptVar1 != 0) {
        eKFBossState = KFBossState_RetractNeck;
        iScriptVar1 = 0;
    }
    if (GOB_GetHotSpot(pTurtle, HS_ATTACK, 0, &baseX, &baseY) != 0) {
        baseX += pTurtle->gob_xpos;
        baseY += pTurtle->gob_ypos;
        alongX = iTurtleReachX * iTurtleHeadAttackTimer / 8;
        alongY = iTurtleReachY * iTurtleHeadAttackTimer / 8;
        bFlipped = (pTurtle->gob_flags & OB_FLIPX) != 0;
        if (iTurtleReachY == 0x640000) {
            /* Path 4 goes down, so y counts */
            headObj->gob_ypos = baseY + alongY;
            headObj->gob_xpos = baseX + TurtleGetNeckCurve(GEX_POS_PIXEL(alongY)) * (bFlipped ? -0x10000 : 0x10000);
        }
        else {
            /* The others go sideways */
            headObj->gob_xpos = baseX + alongX;
            headObj->gob_ypos = baseY + GEX_POS(TurtleGetNeckCurve(GEX_POS_PIXEL(bFlipped ? -alongX : alongX)));
        }
        if (headObj->gob_xpos != headObj->gob_xold) {
            /* Turn in the direction of the movement, but look forward on the way back */
            dx = headObj->gob_xpos - headObj->gob_xold;
            dy = headObj->gob_ypos - headObj->gob_yold;
            TurtleScaleForAngleTable(&dx, &dy);
            angle = UTL_TableAngle(dx, dy);
            if (bFlipped == (eKFBossState == KFBossState_ExtendNeck)) {
                angle = UTL_AngleMinus128(angle);
            }
            headObj->gob_angle = angle;
        }
    }
    GOB_ResetPlatformHit(headObj);
}

/* 0x437790
   Puts one of the 10 neck parts between body and head (tnk_index = 0-9) */
void TurtleNeckSegmentUpdate(TurtleNeck *obj)
{
    int mouthY;
    int alongX;
    int alongY;
    int mouthX;
    int headY;
    int spotX;
    int dx;
    int spotY;

    headY = pTurtleHead->gob_ypos;
    alongX = pTurtleHead->gob_xpos;
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        obj->gob_flags2 = pTurtle->gob_flags2;
        if (GOB_GetHotSpot(pTurtle, HS_ATTACK, 0, &spotX, &spotY) == 0) {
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
                obj->gob_xpos = GEX_POS(TurtleGetNeckCurve(alongY)) + mouthX;
            }
            else {
                obj->gob_xpos = mouthX + TurtleGetNeckCurve(alongY) * -0x10000;
            }
        }
        else {
            obj->gob_xpos = mouthX + alongX;
            if ((pTurtle->gob_flags & OB_FLIPX) == 0) {
                obj->gob_ypos = GEX_POS(TurtleGetNeckCurve(alongX >> 16)) + mouthY;
            }
            else {
                obj->gob_ypos = GEX_POS(TurtleGetNeckCurve(-alongX >> 16)) + mouthY;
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
        GOB_ResetPlatformHit((GXObject *)obj);
    }
}

/* 0x4379D0
   Path of the neck: 1 straight, 2 up, 3 down and forward, 4 down. Aims at Gex, but every 4th attack takes the
   paths in turn */
void TurtleChooseAttackDirection(GXObject *obj)
{
    int dx;
    int dy;
    int mouthX;
    int mouthY;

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
        if (GOB_GetHotSpot(obj, HS_ATTACK, 0, &mouthX, &mouthY) != 0) {
            dx -= mouthX;
            dy -= mouthY;
        }
        if (dy > GEX_POS(-32) && dy < GEX_POS(32)) {
            iTurtlePath = 1;
        }
        else if (dy < GEX_POS(-32)) {
            /* Gex is more than 32 pixels higher */
            iTurtlePath = 2;
        }
        else if (dy > GEX_POS(32) && ((obj->gob_flags & OB_FLIPX) == 0 ? dx > GEX_POS(64) : dx < GEX_POS(-64))) {
            /* Lower and more than 64 pixels in front */
            iTurtlePath = 3;
        }
        else {
            iTurtlePath = 4;
        }
    }
    iTurtleReachX = aiTurtleReachX[iTurtlePath] * ((obj->gob_flags & OB_FLIPX) == 0 ? 0x10000 : -0x10000);
    iTurtleReachY = FIXED(aiTurtleReachY[iTurtlePath]);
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

/* Head or neck part at the neck of the body; NULL if there is no room for another object */
static GXObject *TurtleAddNeckObject(GXObject *turtle, int group, int xOffset, int yOffset)
{
    GXObject *obj;

    obj = GOB_AddObject(OBT_TOXIC_TURTLE, xOffset, yOffset, turtle->gob_objectLoadData);
    if (obj != NULL) {
        obj->gob_currentFrameGroup = group;
        obj->gob_currentFrameIndex = 0;
        obj->gob_flags = turtle->gob_flags;
        obj->gob_xpos = turtle->gob_xpos + xOffset;
        obj->gob_ypos = turtle->gob_ypos + yOffset;
        obj->gob_doitFunc = NULL;
        obj->gob_clidFunc = TurtleHeadClid;
        obj->gob_drawFunc = GOB_DrawWithParentOffset;
        obj->gob_xScale = turtle->gob_xScale;
        obj->gob_yScale = turtle->gob_yScale;
        GOB_PutObjectInfrontOfObject(obj, pTurtle);
    }
    return obj;
}

/* 0x437B70
   CUT ATTACK of Toxic Turtle: the head shoots out on a long neck and comes back. Call it every tick; returns 1
   at the end.
   No level script calls it, but it works (tested) when the body shows animation 9. Animations 12 = head, 13 =
   neck part.
   Without a hot spot for the neck in the current frame no head is made and the next tick crashes */
int TurtleHeadAttack(GXObject *turtle)
{
    GXObject *obj;
    int xOffset;
    int yOffset;
    int i;

    pTurtle = turtle;
    switch (eKFBossState) {
    case KFBossState_Init:
        /* Create head and 10 neck parts at the hot spot of the body */
        TurtleChooseAttackDirection(turtle);
        if (GOB_GetHotSpot(turtle, HS_ATTACK, 0, &xOffset, &yOffset) != 0) {
            obj = TurtleAddNeckObject(turtle, 12, xOffset, yOffset);
            if (obj != NULL) {
                pTurtleHead = obj;
            }
            for (i = 0; i < 10; i++) {
                obj = TurtleAddNeckObject(turtle, 13, xOffset, yOffset);
                if (obj != NULL) {
                    ((TurtleNeck *)obj)->tnk_index = i;
                    apTurtleNeck[i] = obj;
                }
            }
        }
        eKFBossState = KFBossState_ExtendNeck;
        return 0;
    case KFBossState_ExtendNeck:
        /* 7 ticks out, or until the edge of the arena */
        if (iTurtleHeadAttackTimer >= 7 || pTurtleHead->gob_xpos > GEX_POS(406) ||
            pTurtleHead->gob_ypos > GEX_POS(218) || pTurtleHead->gob_xpos < GEX_POS(32)) {
            eKFBossState = KFBossState_RetractNeck;
            return 0;
        }
        iTurtleHeadAttackTimer++;
        TurtleHeadUpdate(pTurtleHead);
        for (i = 0; i < 10; i++) {
            TurtleNeckSegmentUpdate((TurtleNeck *)apTurtleNeck[i]);
        }
        return 0;
    case KFBossState_RetractNeck:
        /* Same way back */
        iTurtleHeadAttackTimer--;
        TurtleHeadUpdate(pTurtleHead);
        for (i = 0; i < 10; i++) {
            TurtleNeckSegmentUpdate((TurtleNeck *)apTurtleNeck[i]);
        }
        if (iTurtleHeadAttackTimer <= 0) {
            eKFBossState = KFBossState_Wait;
        }
        /* The caller only looks for 1. So one tick before the end it already believes that the attack is over */
        return iTurtleHeadAttackTimer;
    case KFBossState_Wait:
        eKFBossState = KFBossState_Cleanup;
        return KFBossState_Wait;
    case KFBossState_Cleanup:
        /* Remove everything, ready for the next attack */
        GOB_RemoveMapObject(pTurtleHead);
        pTurtleHead = NULL;
        for (i = 0; i < 10; i++) {
            GOB_RemoveMapObject(apTurtleNeck[i]);
            apTurtleNeck[i] = NULL;
        }
        eKFBossState = KFBossState_Init;
        return 1;
    default:
        printf("This sucks.  The KFBossState is BAD!  It equals: %d which is obviously an unlucky number!\n",
               eKFBossState);
        return 0;
    }
}
