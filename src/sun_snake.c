#include "gex.h"

/* 0x49C6C
   Half a sine wave: 0 at from and to, 1.0 in the middle. Height of the snake above the wall.
   BUG: more than 256 pixels after from the product does not fit into 32 bits and the arc goes the wrong way */
int SunSnakeGetArc(int from, int to, int pos)
{
    return UTL_Sin(WRAP_MUL(pos - from, DEGREES(180)) / (to - from));
}

/* 0x4A1E8
   Two different random holes that are on the screen; -1 when fewer than two are visible */
void SunSnakeChooseHoles(int *fromX, int *fromY, int *toX, int *toY)
{
    int screenY;
    int nVisible;
    int from;
    int to;
    int i;

    screenY = GEX_POS_TILE(iCameraY);
    nVisible = 0;
    /* The holes are sorted by y; 8 rows of tiles are on the screen */
    for (i = 0; i < NUM_SNAKE_HOLES && aSunSnakeHoles[i].y < screenY + 8; i++) {
        if (aSunSnakeHoles[i].y >= screenY - 1 && nVisible < MAX_VISIBLE_HOLES) {
            aSunSnakeVisibleHoles[nVisible] = aSunSnakeHoles[i];
            nVisible++;
        }
    }
    if (nVisible < 2) {
        *fromX = -1;
        *fromY = -1;
        *toX = -1;
        *toY = -1;
        return;
    }
    from = UTL_Rand() % nVisible;
    do {
        to = UTL_Rand() % nVisible;
    } while (to == from);
    *fromX = aSunSnakeVisibleHoles[from].x;
    *fromY = aSunSnakeVisibleHoles[from].y;
    *toX = aSunSnakeVisibleHoles[to].x;
    *toY = aSunSnakeVisibleHoles[to].y;
}

/* 0x4A36C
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

/* A random number from -(n - 1) to n - 1 */
static int SunSnakeRandomOffset(int n)
{
    int sign;

    sign = UTL_ReallyRandom(2) == 0 ? -1 : 1;
    return sign * UTL_ReallyRandom(n);
}

/* 0x4A3F0
   A splinter at a random place near obj */
void SunSnakeAddDebris(SunSnake *obj)
{
    GXObject *debris;
    int x;
    int y;

    /* Up to 7 px away in both directions */
    y = obj->gob_ypos + GEX_POS(SunSnakeRandomOffset(8));
    x = obj->gob_xpos + GEX_POS(SunSnakeRandomOffset(8));
    debris = GOB_AddObject(OBT_SUN_SNAKE, x, y, obj->gob_objectLoadData);
    if (debris != NULL) {
        debris->gob_doitFunc = SunSnakeDebrisDoit;
        debris->gob_xVel = SunSnakeRandomOffset(GEX_POS(5));
        debris->gob_yVel = SunSnakeRandomOffset(GEX_POS(5));
        debris->gob_currentFrameGroup = SNA_DEBRIS;
        GOB_PutObjectInfrontOfObject(debris, (GXObject *)obj);
    }
}

/* 0x4A514
   All parts of the snake to one point, clears their history */
void SunSnakeResetParts(int x, int y)
{
    int i;

    for (i = 0; i < NUM_SNAKE_PARTS; i++) {
        aaSunSnakeStages[i][0] = SNS_IN_HOLE;
        aaSunSnakeStages[i][1] = SNS_IN_HOLE;
        aaSunSnakeStages[i][2] = SNS_IN_HOLE;
        aSunSnakeTrail[i].sst_x1 = x;
        aSunSnakeTrail[i].sst_y1 = y;
        aSunSnakeTrail[i].sst_x2 = x;
        aSunSnakeTrail[i].sst_y2 = y;
        aaSunSnakeHeights[i][0] = 0;
        aaSunSnakeHeights[i][1] = 0;
        aaSunSnakeHeights[i][2] = 0;
        apSunSnakeParts[i]->snk_stage = SNS_IN_HOLE;
        apSunSnakeParts[i]->gob_currentFrameIndex = 0;
        apSunSnakeParts[i]->gob_xold = x;
        apSunSnakeParts[i]->gob_yold = y;
        apSunSnakeParts[i]->gob_xpos = x;
        apSunSnakeParts[i]->gob_ypos = y;
    }
}

/* 0x4A630
   History of one part. The head flies; each other part does what the part before it did 2 ticks earlier */
void SunSnakeUpdatePart(SunSnake *part)
{
    SunSnakeTrail *trail;
    SunSnakeTrail *trailBefore;
    int i;

    i = part->snk_part;
    trail = &aSunSnakeTrail[i];
    /* Keep the last ticks */
    aaSunSnakeStages[i][2] = aaSunSnakeStages[i][1];
    aaSunSnakeStages[i][1] = aaSunSnakeStages[i][0];
    aaSunSnakeStages[i][0] = apSunSnakeParts[i]->snk_stage;
    trail->sst_x2 = trail->sst_x1;
    trail->sst_y2 = trail->sst_y1;
    trail->sst_x1 = part->gob_xold;
    trail->sst_y1 = part->gob_yold;
    part->gob_xold = part->gob_xpos;
    part->gob_yold = part->gob_ypos;
    aaSunSnakeHeights[i][3] = aaSunSnakeHeights[i][2];
    aaSunSnakeHeights[i][2] = aaSunSnakeHeights[i][1];
    aaSunSnakeHeights[i][1] = aaSunSnakeHeights[i][0];
    if (i > SNP_HEAD) {
        trailBefore = &aSunSnakeTrail[i - 1];
        aaSunSnakeHeights[i][0] = aaSunSnakeHeights[i - 1][3];
        if (iSunSnakeState != SSS_FALL) {
            apSunSnakeParts[i]->gob_xpos = trailBefore->sst_x2;
            apSunSnakeParts[i]->gob_ypos = trailBefore->sst_y2;
        }
        else {
            /* Closer together */
            apSunSnakeParts[i]->gob_xpos = trailBefore->sst_x1;
            apSunSnakeParts[i]->gob_ypos = trailBefore->sst_y1;
        }
        part->snk_stage = aaSunSnakeStages[i - 1][2];
    }
    else if (iSunSnakeState != SSS_FALL) {
        /* An arc over the jump */
        aaSunSnakeHeights[i][0] = (SunSnakeGetArc(0, iSunSnakeDistance, iSunSnakeTravelled) & ~0xff) * SNAKE_MAX_HEIGHT;
    }
    else {
        aaSunSnakeHeights[i][0] = min(iSunSnakeTravelled, GEX_POS(SNAKE_MAX_HEIGHT));
    }
}

/* 0x4A87C
   Starts a dive */
void SunSnakeStartDive(void)
{
    pSunSnakeHead->gob_angle = FIXED(iSunSnakeAngle);
    iSunSnakeSpeed = 0;
    iSunSnakeTravelled = 0;
    iSunSnakeAccl = GEX_POS(0.5);
}

/* The place on the way decides the stage: 15 pixels for each of the first and last stages */
static int SunSnakeGetFlightStage(void)
{
    int left;

    left = iSunSnakeDistance - iSunSnakeTravelled;
    if (left <= GEX_POS(2)) {
        return SNS_LANDED;
    }
    if (iSunSnakeTravelled < GEX_POS(15)) {
        return SNS_FLIES;
    }
    if (iSunSnakeTravelled < GEX_POS(30)) {
        return SNS_FLIES + 1;
    }
    if (iSunSnakeTravelled < GEX_POS(45)) {
        return SNS_FLIES + 2;
    }
    if (left < GEX_POS(15)) {
        return SNS_FLIES + 6;
    }
    if (left < GEX_POS(30)) {
        return SNS_FLIES + 5;
    }
    if (left < GEX_POS(45)) {
        return SNS_FLIES + 4;
    }
    return SNS_FLIES + 3;
}

/* The head moves on along its way */
static void SunSnakeFly(void)
{
    int oldTravelled;

    /* Faster in the first half, slower in the second */
    iSunSnakeSpeed = max(iSunSnakeSpeed + iSunSnakeAccl, GEX_POS(0.5));
    if (iSunSnakeState == SSS_FALL) {
        /* The camera follows */
        iCameraY = min(pSunSnakeHead->gob_ypos - GEX_POS(160), GEX_POS(SNAKE_FALL_CAMERA_Y));
        iSunSnakeSpeed = min(iSunSnakeSpeed, GEX_POS(15));
    }
    oldTravelled = iSunSnakeTravelled;
    iSunSnakeTravelled += iSunSnakeSpeed;
    if (oldTravelled < iSunSnakeDistance - GEX_POS(2) && iSunSnakeTravelled >= iSunSnakeDistance - GEX_POS(2)) {
        GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, SFX_SNAKE_LANDS);
    }
    pSunSnakeHead->snk_stage = SunSnakeGetFlightStage();
    if (pSunSnakeHead->snk_stage == SNS_FLIES) {
        GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, SFX_SNAKE_JUMPS);
    }
    if (iSunSnakeTravelled > iSunSnakeDistance >> 1 && iSunSnakeState != SSS_FALL) {
        iSunSnakeAccl = GEX_POS(-0.375);
    }
    pSunSnakeHead->gob_currentFrameIndex = aiSnakeHeadFrames[pSunSnakeHead->snk_stage];
}

/* Head = start + direction * way */
static void SunSnakePlaceHead(void)
{
    SunSnake *head;
    int fallen;

    head = pSunSnakeHead;
    head->gob_xpos = iSunSnakeStartX - UTL_Sin(iSunSnakeAngle) * GEX_POS_PIXEL(iSunSnakeTravelled);
    head->gob_ypos = iSunSnakeStartY + UTL_Cos(iSunSnakeAngle) * GEX_POS_PIXEL(iSunSnakeTravelled);
    if (iSunSnakeState == SSS_FALL) {
        /* Swings from side to side, one wave in 256 pixels, a little less each time */
        fallen = head->gob_ypos - iSunSnakeStartY;
        head->gob_xpos = iSunSnakeStartX + (15 - GEX_POS_SCREEN_INDEX(fallen)) * UTL_Sin(GEX_POS_PIXEL(fallen));
    }
}

/* Turns a part in the direction of its last step, but not suddenly */
static void SunSnakeTurnPart(SunSnake *part, int oldAngle)
{
    int angle;

    angle = UTL_TableAngle(part->gob_xpos - part->gob_xold, part->gob_ypos - part->gob_yold);
    part->gob_angle = UTL_AngleMinus64(angle);
    if (abs(part->gob_angle - oldAngle) > FIXED(10)) {
        part->gob_angle = oldAngle;
    }
}

/* The wings flap while the snake flies */
static void SunSnakeFlapWings(SunSnake *wings)
{
    if (wings->snk_stage <= SNS_FLIES || wings->snk_stage >= SNS_FLIES + 6) {
        wings->gob_currentFrameIndex = aiSnakeWingFrames[wings->snk_stage];
        return;
    }
    wings->gob_currentFrameIndex++;
    if (wings->gob_currentFrameIndex > 11) {
        GOB_MakeSoundDefault((GXObject *)pSunSnakeHead, SFX_SNAKE_WINGS);
        wings->gob_currentFrameIndex = 3;
    }
}

/* 0x4A8C8
   One tick of a jump from hole to hole, or of the last fall. 1 = the tail has arrived */
int SunSnakeUpdate(void)
{
    SunSnake *part;
    int oldAngle;
    int i;

    SunSnakeUpdatePart(pSunSnakeHead);
    /* Comes out of the hole: one frame every 5 ticks */
    if (pSunSnakeHead->snk_stage == SNS_COMES_OUT && nSunSnakeTicks % 5 == 0) {
        pSunSnakeHead->gob_currentFrameIndex++;
        if (pSunSnakeHead->gob_currentFrameIndex > 3) {
            pSunSnakeHead->gob_currentFrameIndex = 4;
            pSunSnakeHead->snk_stage = SNS_FLIES;
            GOB_PutObjectInfrontOfObject((GXObject *)pSunSnakeHead, (GXObject *)apSunSnakeParts[1]);
        }
        return 0;
    }
    if (pSunSnakeHead->snk_stage == SNS_IN_HOLE) {
        GOB_PutObjectBehindObject((GXObject *)pSunSnakeHead, (GXObject *)pPlayer);
        pSunSnakeHead->gob_currentFrameIndex = 1;
        pSunSnakeHead->snk_stage = SNS_COMES_OUT;
        return 0;
    }
    if (pSunSnakeHead->snk_stage >= SNS_FLIES) {
        SunSnakeFly();
    }
    SunSnakePlaceHead();
    oldAngle = pSunSnakeHead->gob_angle;
    SunSnakeTurnPart(pSunSnakeHead, oldAngle);
    for (i = 1; i < NUM_SNAKE_PARTS; i++) {
        part = apSunSnakeParts[i];
        SunSnakeUpdatePart(part);
        if (iSunSnakeState == SSS_FALL && iSunSnakeSpeed > GEX_POS(12)) {
            part->gob_ypos = apSunSnakeParts[i - 1]->gob_ypos - GEX_POS(24);
        }
        if (i == SNP_WINGS) {
            SunSnakeFlapWings(part);
        }
        else if (i == SNP_TAIL) {
            part->gob_currentFrameIndex = aiSnakeTailFrames[part->snk_stage];
            if (part->snk_stage >= SNS_FLIES && part->snk_stage < SNS_LANDED) {
                SunSnakeAddDebris(part);
            }
            if (part->snk_stage == SNS_LANDED) {
                return 1;
            }
        }
        else {
            part->gob_currentFrameIndex = aiSnakeBodyFrames[part->snk_stage];
        }
        if (part->snk_stage < SNS_FLIES) {
            part->gob_angle = pSunSnakeHead->gob_angle;
        }
        else {
            SunSnakeTurnPart(part, oldAngle);
        }
    }
    return 0;
}

/* 0x4BFE0
   Shadow of the snake: every part again, moved to the lower right and larger with the height above the wall */
void SunSnakeShadowDraw(GXObject *obj)
{
    SunSnake *part;
    int offset;
    int height;
    int i;

    for (i = 0; i < NUM_SNAKE_PARTS; i++) {
        part = apSunSnakeParts[i];
        height = aaSunSnakeHeights[i][0];
        offset = FIXED_MUL(height, FIXED(0.625));
        /* Half as large again at the highest point */
        obj->gob_xScale = FIXED(1) + ((height / SNAKE_MAX_HEIGHT & ~0xff) >> 1);
        obj->gob_xpos = part->gob_xpos + offset;
        obj->gob_ypos = part->gob_ypos + offset;
        obj->gob_angle = part->gob_angle;
        obj->gob_currentFrameGroup = part->gob_currentFrameGroup;
        obj->gob_currentFrameIndex = part->gob_currentFrameIndex;
        GOB_DisplayObjectScaleAndRotate(obj);
    }
}

/* 0x4C0B0
   Holds the camera at the wall and lets Gex talk now and then */
void SunSnakeCameraDoit(GXObject *obj)
{
    nSunSnakeCameraTicks++;
    if (nSunSnakeCameraTicks % (2 * TICKS_PER_SECOND) == 0) {
        SND_VoiceAddSituation(VS_SUN_SNAKE);
    }
    if (nSunSnakeCameraTicks % (8 * TICKS_PER_SECOND) == 0) {
        SND_VoicePlay(VS_SUN_SNAKE);
    }
    iCameraX = GEX_POS(32);
    iCameraXFloored = GEX_POS(32);
}

/* 0x4C140
   Sun Snake (type 315). The placed object with snk_role = SNAKE_CONTROLLER only controls; it adds the parts, the
   shadow and the camera object */
void SunSnakeInit(SunSnake *obj, int bRemoved)
{
    /* Animation of each part: head, neck, wings, body, tail */
    static const int aPartAnims[NUM_SNAKE_PARTS] = {4, 2, 6, 1, 1, 0, 0, 5};
    SunSnake *part;
    GXObject *newObj;
    int i;

    if (obj->snk_role != SNAKE_CONTROLLER) {
        return;
    }
    nSunSnakeTicks = 0;
    obj->gob_drawFunc = NULL;
    obj->gob_clidFunc = NULL;
    obj->gob_removeDist = REMOVE_DIST_NEVER;
    for (i = 0; i < NUM_SNAKE_PARTS; i++) {
        part = (SunSnake *)GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
        if (part == NULL) {
            continue;
        }
        apSunSnakeParts[i] = part;
        part->snk_part = i;
        if (i == SNP_HEAD) {
            pSunSnakeHead = part;
            GOB_PutObjectInfrontOfObject((GXObject *)part, (GXObject *)pPlayer);
        }
        part->gob_currentFrameGroup = aPartAnims[i];
        part->gob_currentFrameIndex = 0;
        part->gob_doitFunc = NULL;
        if (i > SNP_HEAD) {
            GOB_PutObjectBehindObject((GXObject *)part, (GXObject *)apSunSnakeParts[i - 1]);
        }
    }
    SunSnakeResetParts(obj->gob_xpos, obj->gob_ypos);
    iSunSnakeState = SSS_FIRST_JUMP;
    /* The shadow */
    newObj = GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
    if (newObj != NULL) {
        GOB_PutObjectBehindObject(newObj, (GXObject *)pPlayer);
        newObj->gob_removeDist = REMOVE_DIST_NEVER;
        newObj->gob_doitFunc = NULL;
        newObj->gob_clidFunc = NULL;
        newObj->gob_drawFunc = SunSnakeShadowDraw;
        newObj->gob_pixc = PIXC_SNAKE_SHADOW;
    }
    /* Invisible object that moves the camera */
    newObj = GOB_AddObject(OBT_SUN_SNAKE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
    if (newObj != NULL) {
        GOB_SetObjectDisplayPriority(newObj, LAYER_FRONT);
        newObj->gob_removeDist = REMOVE_DIST_NEVER;
        newObj->gob_doitFunc = SunSnakeCameraDoit;
        newObj->gob_clidFunc = NULL;
        newObj->gob_drawFunc = NULL;
    }
}

/* Starts a jump between two holes (in tiles) */
static void SunSnakeStartJump(int fromX, int fromY, int toX, int toY)
{
    int angle;

    iSunSnakeDistance = UTL_TableDistance(fromX - toX, fromY - toY);
    angle = UTL_TableAngle(GEX_POS(fromX - toX), GEX_POS(fromY - toY));
    iSunSnakeAngle = FIXED_INT(UTL_AnglePlus64(angle));
    iSunSnakeStartX = fromX * TILE_SIZE + GEX_POS(52);
    iSunSnakeStartY = (fromY + 1) * TILE_SIZE;
    SunSnakeResetParts(iSunSnakeStartX, iSunSnakeStartY);
    SunSnakeStartDive();
    iSunSnakeState = SSS_JUMP;
}

/* 0x4C364
   Sun snake (type 315), a boss run by code. End of the fight: Gex touches the remote (iScriptVar1 = 1), the
   gorilla dances and hits the ground (script of G043_21, iScriptVar1 = 2), one boulder falls every 3 ticks
   (iScriptVar2), and at 14 the snake falls */
void SunSnakeDoit(SunSnake *obj)
{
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
            iSunSnakeState = SSS_START_FALL;
        }
    }
    nSunSnakeTicks++;
    switch (iSunSnakeState) {
    case SSS_HUNT:
        if (iDebugLevel > 1) {
            printf("HUNT\n");
        }
        SunSnakeChooseHoles(&fromX, &fromY, &toX, &toY);
        if (fromX != -1) {
            SunSnakeStartJump(fromX, fromY, toX, toY);
        }
        break;
    case SSS_JUMP:
        if (iDebugLevel > 1) {
            printf("DIVE\n");
        }
        if (SunSnakeUpdate() != 0) {
            iSunSnakeState = SSS_WAIT;
        }
        break;
    case SSS_WAIT:
        nSunSnakeWaitTicks--;
        if (nSunSnakeWaitTicks < 0) {
            if (iDebugLevel > 1) {
                printf("END WAIT\n");
            }
            nSunSnakeWaitTicks = TICKS_PER_SECOND;
            /* A second more after a hit */
            if (bSunSnakeHit == 0) {
                iSunSnakeState = SSS_HUNT;
            }
            bSunSnakeHit = 0;
        }
        break;
    case SSS_FIRST_JUMP:
        SunSnakeStartJump(5, 312, 8, 309);
        break;
    case SSS_START_FALL:
        /* Falls through the whole level, the camera follows */
        iSunSnakeDistance = GEX_POS(3744);
        iSunSnakeAngle = 0;
        iSunSnakeStartX = GEX_POS(180);
        iSunSnakeStartY = GEX_POS(6528);
        SunSnakeResetParts(GEX_POS(180), GEX_POS(6528));
        SunSnakeStartDive();
        iSunSnakeAccl = GEX_POS(0.6328125);
        iSunSnakeState = SSS_FALL;
        break;
    case SSS_FALL:
        if (SunSnakeUpdate() != 0) {
            nSunSnakeEndTicks = 6 * TICKS_PER_SECOND;
            iSunSnakeState = SSS_DEAD;
            SND_PlaySound2D(SFX_SNAKE_DIES, SFX_2D_FULL_VOLUME);
        }
        break;
    case SSS_DEAD:
        iCameraY = GEX_POS(SNAKE_FALL_CAMERA_Y);
        nSunSnakeEndTicks--;
        if (nSunSnakeEndTicks < 0) {
            iSunSnakeState = SSS_END;
            iGameMode = GM_TALLY;
            eExitTransition = ET_NONE;
            /* The tally shows that a boss was beaten */
            aLevelInfo[LV_TALLY].flags |= LVF_BOSS;
            iCurrentLevel = LV_MAP_JUNGLE;
            abLevelProgress[level] |= LVP_FINISHED;
        }
    }
}

/* 0x4C8AC
   Object type 315 draw. Only head, wings and tail turn */
void SunSnakeDraw(SunSnake *obj)
{
    if (obj->snk_part == 1 || (obj->snk_part > SNP_WINGS && obj->snk_part < SNP_TAIL)) {
        obj->gob_angle = 0;
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x4C904
   Object type 315 collision */
void SunSnakeClid(SunSnake *obj, CollideInfo *clid)
{
    uint otherArea;
    uint ownArea;

    if (clid->cld_small == 0) {
        return;
    }
    ownArea = HIT_AREA_TYPE(obj->gob_phaClid);
    otherArea = HIT_AREA_TYPE(obj->gob_phaClidWith);
    if (CLD_TYPE(obj->gob_pgobClidWith->gob_flags) == CLD_TYPE(OB_CLD_PLAYER) && bInvincibilityPowerUp == 0 &&
        (ownArea == otherArea || ownArea == HA_ATTACK)) {
        if (iDebugLevel > 1) {
            printf("Damage To GEX\n");
        }
        PlayerTakeHit();
    }
    else if (otherArea == HA_ATTACK) {
        bSunSnakeHit = 1;
    }
}
