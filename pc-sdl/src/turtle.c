#include "gex.h"

/* 0x4373C0
   Bend of the neck at a distance from the body, one formula for each path */
int TurtleGetNeckCurve(int along)
{
    switch (iTurtlePath) {
    case TNP_STRAIGHT:
        return (200 - along) * along * 4 / 1000;
    case TNP_UP:
        return (along - 180) * along / 70 + (140 - along) * along / 120;
    case TNP_DOWN_FORWARD:
        return (180 - along) * along / 45 + (along - 150) * along * 4 / 270;
    case TNP_DOWN:
        return (100 - along) * along * 6 / 250 + (50 - along) * along * 2 / 500;
    default:
        return 0;
    }
}

/* 0x4374A0
   Scales a vector so that the larger side is from 4 to 8 pixels long, the range of UTL_TableAngle */
void TurtleScaleForAngleTable(int *dx, int *dy)
{
    int larger;
    int limit;
    int nShift;

    larger = max(abs(*dx), abs(*dy));
    limit = GEX_POS(1);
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

/* Puts a part of the neck at a place on its path. x, y: start of the neck; alongX, alongY: way of the part */
static void TurtlePlaceOnPath(GXObject *obj, int x, int y, int alongX, int alongY)
{
    bool bFlipped;
    int bend;

    bFlipped = (pTurtle->gob_flags & OB_FLIPX) != 0;
    if (iTurtleReachY == GEX_POS(100)) {
        /* TNP_DOWN: the way is vertical and bends to the side */
        bend = GEX_POS(TurtleGetNeckCurve(GEX_POS_PIXEL(alongY)));
        obj->gob_xpos = bFlipped ? x - bend : x + bend;
        obj->gob_ypos = y + alongY;
    }
    else {
        obj->gob_xpos = x + alongX;
        obj->gob_ypos = y + GEX_POS(TurtleGetNeckCurve(GEX_POS_PIXEL(bFlipped ? -alongX : alongX)));
    }
}

/* Turns the picture in the direction it moved in, or in the opposite one */
static void TurtleTurnPart(GXObject *obj, bool bOpposite)
{
    int dx;
    int dy;
    int angle;

    if (obj->gob_xpos != obj->gob_xold) {
        dx = obj->gob_xpos - obj->gob_xold;
        dy = obj->gob_ypos - obj->gob_yold;
        TurtleScaleForAngleTable(&dx, &dy);
        angle = UTL_TableAngle(dx, dy);
        if (bOpposite) {
            angle = UTL_AngleMinus128(angle);
        }
        obj->gob_angle = angle;
    }
}

/* 0x437500
   Moves the head along the path of the neck and turns it */
void TurtleHeadUpdate(GXObject *headObj)
{
    int x;
    int y;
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
    if (GOB_GetHotSpot(pTurtle, HS_ATTACK, 0, &x, &y) != 0) {
        TurtlePlaceOnPath(headObj, pTurtle->gob_xpos + x, pTurtle->gob_ypos + y,
                          iTurtleReachX * iTurtleHeadAttackTimer / 8, iTurtleReachY * iTurtleHeadAttackTimer / 8);
        /* Look forward on the way back, too */
        bFlipped = (pTurtle->gob_flags & OB_FLIPX) != 0;
        TurtleTurnPart(headObj, bFlipped == (eKFBossState == KFBossState_ExtendNeck));
    }
    GOB_ResetPlatformHit(headObj);
}

/* 0x437790
   Puts one of the neck parts between body and head: part n is n/10 of the way */
void TurtleNeckSegmentUpdate(TurtleNeck *obj)
{
    int headX;
    int headY;
    int x;
    int y;
    int spotX;
    int spotY;

    headX = pTurtleHead->gob_xpos;
    headY = pTurtleHead->gob_ypos;
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        return;
    }
    obj->gob_flags2 = pTurtle->gob_flags2;
    if (GOB_GetHotSpot(pTurtle, HS_ATTACK, 0, &spotX, &spotY) != 0) {
        x = pTurtle->gob_xpos + spotX;
        y = pTurtle->gob_ypos + spotY;
    }
    else {
        /* The original takes two values that were never set */
        x = pTurtle->gob_xpos;
        y = pTurtle->gob_ypos;
    }
    TurtlePlaceOnPath((GXObject *)obj, x, y, (headX - x) * obj->tnk_index / NUM_NECK_PARTS,
                      (headY - y) * obj->tnk_index / NUM_NECK_PARTS);
    TurtleTurnPart((GXObject *)obj, eKFBossState != KFBossState_RetractNeck);
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x4379D0
   Chooses the path of the neck: aims at Gex, but every 4th attack takes the paths in turn */
void TurtleChooseAttackDirection(GXObject *obj)
{
    int dx;
    int dy;
    int spotX;
    int spotY;

    dx = pPlayer->gob_xpos - obj->gob_xpos;
    dy = pPlayer->gob_ypos - obj->gob_ypos;
    nTurtleAttacks++;
    if (nTurtleAttacks % 4 == 0) {
        iTurtleNextPath++;
        if (iTurtleNextPath > TNP_DOWN) {
            iTurtleNextPath = TNP_STRAIGHT;
        }
        iTurtlePath = iTurtleNextPath;
    }
    else {
        if (GOB_GetHotSpot(obj, HS_ATTACK, 0, &spotX, &spotY) != 0) {
            dx -= spotX;
            dy -= spotY;
        }
        if (dy > GEX_POS(-32) && dy < GEX_POS(32)) {
            iTurtlePath = TNP_STRAIGHT;
        }
        else if (dy < GEX_POS(-32)) {
            iTurtlePath = TNP_UP;
        }
        else if (dy > GEX_POS(32) && ((obj->gob_flags & OB_FLIPX) == 0 ? dx > GEX_POS(64) : dx < GEX_POS(-64))) {
            /* Lower and more than 64 pixels in front */
            iTurtlePath = TNP_DOWN_FORWARD;
        }
        else {
            iTurtlePath = TNP_DOWN;
        }
    }
    iTurtleReachX = GEX_POS(aiTurtleReachX[iTurtlePath]);
    iTurtleReachY = GEX_POS(aiTurtleReachY[iTurtlePath]);
    if ((obj->gob_flags & OB_FLIPX) != 0) {
        iTurtleReachX = -iTurtleReachX;
    }
}

/* 0x437B20
   Head and neck hurt Gex */
void TurtleHeadClid(GXObject *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0 && CLD_TYPE(obj->gob_pgobClidWith->gob_flags) == CLD_TYPE(OB_CLD_PLAYER)) {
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

static void TurtleUpdateHeadAndNeck(void)
{
    int i;

    TurtleHeadUpdate(pTurtleHead);
    for (i = 0; i < NUM_NECK_PARTS; i++) {
        TurtleNeckSegmentUpdate((TurtleNeck *)apTurtleNeck[i]);
    }
}

static void TurtleRemoveHeadAndNeck(void)
{
    int i;

    if (pTurtleHead != NULL) {
        GOB_RemoveMapObject(pTurtleHead);
        pTurtleHead = NULL;
    }
    for (i = 0; i < NUM_NECK_PARTS; i++) {
        if (apTurtleNeck[i] != NULL) {
            GOB_RemoveMapObject(apTurtleNeck[i]);
            apTurtleNeck[i] = NULL;
        }
    }
}

/* 0x437B70
   CUT ATTACK of Toxic Turtle: the head shoots out on a long neck and comes back. Call it every tick; returns 1
   at the end.
   No level script calls it, but it works (tested) when the body shows animation 9.
   Without a hot spot for the neck in the current frame, or without room for the objects, the attack is over at once. The
   original crashes then */
int TurtleHeadAttack(GXObject *turtle)
{
    int xOffset;
    int yOffset;
    int i;
    bool bComplete;

    pTurtle = turtle;
    switch (eKFBossState) {
    case KFBossState_Init:
        /* Create head and neck at the hot spot of the body */
        TurtleChooseAttackDirection(turtle);
        if (GOB_GetHotSpot(turtle, HS_ATTACK, 0, &xOffset, &yOffset) == 0) {
            return 1;
        }
        pTurtleHead = TurtleAddNeckObject(turtle, TTA_HEAD, xOffset, yOffset);
        bComplete = pTurtleHead != NULL;
        for (i = 0; i < NUM_NECK_PARTS; i++) {
            apTurtleNeck[i] = TurtleAddNeckObject(turtle, TTA_NECK, xOffset, yOffset);
            if (apTurtleNeck[i] != NULL) {
                ((TurtleNeck *)apTurtleNeck[i])->tnk_index = i;
            }
            else {
                bComplete = false;
            }
        }
        if (!bComplete) {
            TurtleRemoveHeadAndNeck();
            return 1;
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
        TurtleUpdateHeadAndNeck();
        return 0;
    case KFBossState_RetractNeck:
        /* Same way back */
        iTurtleHeadAttackTimer--;
        TurtleUpdateHeadAndNeck();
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
        TurtleRemoveHeadAndNeck();
        eKFBossState = KFBossState_Init;
        return 1;
    default:
        printf("This sucks.  The KFBossState is BAD!  It equals: %d which is obviously an unlucky number!\n",
               eKFBossState);
        return 0;
    }
}
