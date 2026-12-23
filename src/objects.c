#include "gex.h"

/* Frames of PerspBlock */
#define PBF_BACK 1
#define PBF_FRONT 2
#define MAX_RAIN_DROPS _countof(abRainDropActive)
#define NUM_THUNDERS 4
#define NUM_TUBE_FRAMES 29

/* 0x43A840
   Flatulator (type 387): in animation 13 the drawing is not interpolated */
void FlatulatorDraw(GXObject *obj)
{
    if (obj->gob_currentFrameGroup == 13) {
        obj->gob_last_x = obj->gob_xpos;
        obj->gob_last_y = obj->gob_ypos;
    }
    ScriptObjDraw(obj);
}

/* Adds one of the two faces. No free object: the pointer stays as it is */
static GXObject *PerspBlockAddFace(PerspBlock *obj, GXObject *old, int frameNo, int layer)
{
    GXObject *face;

    face = GOB_AddObject(OBT_SCENERY, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
    if (face == NULL) {
        return old;
    }
    face->gob_currentFrameIndex = frameNo;
    face->gob_doitFunc = NULL;
    face->gob_drawFunc = GOB_DisplayObject;
    GOB_SetObjectDisplayPriority(face, layer);
    return face;
}

/* 0x43A870
   Object type 371 init: fake 3D block; adds a back face and a front face */
void PerspBlockInit(PerspBlock *obj)
{
    obj->pbk_back = PerspBlockAddFace(obj, obj->pbk_back, PBF_BACK, LAYER_PLAYER - 2);
    obj->pbk_front = PerspBlockAddFace(obj, obj->pbk_front, PBF_FRONT, LAYER_PLAYER + 2);
    GOB_SetObjectDisplayPriority((GXObject *)obj, LAYER_PLAYER - 1);
    obj->pbk_platFlags = 0x10080;
}

/* 0x43A910
   Object type 371 doit: places the back and front faces offset from the block by its distance from the screen
   centre: back by -d/2, front by +d (perspective) */
void PerspBlockDoit(PerspBlock *obj)
{
    GXObject *back;
    GXObject *front;
    int dx;
    int dy;

    back = obj->pbk_back;
    front = obj->pbk_front;
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        dx = obj->gob_xpos - iCameraX - GEX_POS(SCREEN_WIDTH / 2);
        dy = obj->gob_ypos - iCameraY - GEX_POS(SCREEN_HEIGHT / 2);
        if (back != NULL) {
            /* Half as far from the middle of the screen */
            back->gob_xpos = obj->gob_xpos - (dx >> 1);
            back->gob_ypos = obj->gob_ypos - (dy >> 1);
        }
        if (front != NULL) {
            /* Twice as far */
            front->gob_xpos = obj->gob_xpos + dx;
            front->gob_ypos = obj->gob_ypos + dy;
        }
    }
    else {
        if (front != NULL) {
            GOB_RemoveObject(front);
        }
        if (back != NULL) {
            GOB_RemoveObject(back);
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* Place of a face on the screen, 0 if there is none */
static void PerspBlockGetFace(GXObject *face, FrameInfo *fi)
{
    if (face == NULL) {
        memset(fi, 0, sizeof(*fi));
    }
    else {
        CLD_ComputeAngleEdges(face, fi);
    }
}

/* 0x43AA40
   Object type 371 draw: side faces as quads (GOB_DisplayCelToQuad) on the side facing the screen centre */
void PerspBlockDraw(PerspBlock *obj)
{
    FrameInfo back;
    FrameInfo front;
    int backX;
    int backY;
    int frontX;
    int frontY;

    PerspBlockGetFace(obj->pbk_back, &back);
    PerspBlockGetFace(obj->pbk_front, &front);
    /* Above the middle of the screen you see the bottom, below it the top */
    if (obj->gob_ypos - iCameraY <= GEX_POS(SCREEN_HEIGHT / 2)) {
        backY = back.fi_bottom - iCameraY;
        frontY = front.fi_bottom - iCameraY;
    }
    else {
        backY = back.fi_top - iCameraY;
        frontY = front.fi_top - iCameraY;
    }
    GOB_DisplayCelToQuad((GXObject *)obj, 0, back.fi_left - iCameraX, backY, back.fi_right - iCameraX, backY,
                         front.fi_right - iCameraX, frontY, front.fi_left - iCameraX, frontY);
    /* Left of the middle you see the right side, else the left side */
    if (obj->gob_xpos - iCameraX <= GEX_POS(SCREEN_WIDTH / 2)) {
        backX = back.fi_right - iCameraX;
        frontX = front.fi_right - iCameraX;
    }
    else {
        backX = back.fi_left - iCameraX;
        frontX = front.fi_left - iCameraX;
    }
    GOB_DisplayCelToQuad((GXObject *)obj, 1, backX, back.fi_top - iCameraY, frontX, front.fi_top - iCameraY, frontX,
                         front.fi_bottom - iCameraY, backX, back.fi_bottom - iCameraY);
}

/* 0x43ABC0
   Object type 371 collision (platform) */
void PerspBlockClid(PerspBlock *obj, CollideInfo *clid)
{
    PlatformClid((Platform *)obj, clid);
}

/* 0x43ABE0
   Type 372: sets the distance from the screen at which objects of this level are created */
void IntroDistanceInit(IntroDistance *obj, int bRemoved)
{
    iObiIntroDistance = obj->ind_distance;
    OBI_SetIntroDistance(obj->ind_distance);
    GOB_RemoveMapObject((GXObject *)obj);
}

/* 0x43AC10
   Bonus stage clock (type 321): starts with bcl_seconds */
void BonusClockInit(BonusClock *obj, int bRemoved)
{
    if (bRemoved == 0) {
        iBonusCountdownClock = obj->bcl_seconds;
        obj->bcl_ticks = TICKS_PER_SECOND;
        obj->gob_removeDist = REMOVE_DIST_NEVER;
        return;
    }
    iBonusCountdownClock = 0;
    nBonusScore = 0;
    iBonusState = BNS_NONE;
    nBonusGoal = 0;
}

/* 0x43AC60
   Bonus stage clock: counts the seconds down */
void BonusClockDoit(BonusClock *obj)
{
    if (iBonusState != BNS_RUNNING) {
        return;
    }
    obj->bcl_ticks--;
    if (obj->bcl_ticks == 0) {
        iBonusCountdownClock--;
        if (iBonusCountdownClock == 0) {
            iBonusState = BNS_TIME_UP;
        }
        obj->bcl_ticks = TICKS_PER_SECOND;
    }
}

/* 0x43ACB0
   Empty: the HUD draws the clock */
void BonusClockDraw(GXObject *obj)
{
}

/* 0x43ACC0
   Object type 321: empty */
void BonusClockClid(GXObject *obj, CollideInfo *clid)
{
}

/* 0x43ACD0
   Resets the lightning and thunder times */
void LightningInit(GXObject *obj, int bRemoved)
{
    int i;

    nLightningTicks = 0;
    iLightningNext = 0;
    for (i = 0; i < NUM_THUNDERS; i++) {
        anThunderTime[i] = 0;
    }
}

/* 0x43AD00
   Lightning (type 305): lgt_chance of 900 chance per tick of a white flash; the thunder follows a second later */
void LightningDoit(Lightning *obj)
{
    bool bStrikes;

    nLightningTicks++;
    if (anThunderTime[0] == nLightningTicks || anThunderTime[1] == nLightningTicks ||
        anThunderTime[2] == nLightningTicks || anThunderTime[3] == nLightningTicks) {
        SND_PlaySound2D(SFX_LIGHTNING_2, SFX_2D_FULL_VOLUME);
    }
    if (bFading != 0) {
        return;
    }
    bStrikes = rand() % 900 <= obj->lgt_chance;
    if (bLightningWhite != 0) {
        /* Slowly back to normal */
        PAL_StartFade(4, 0, 255, 0, 255, 0, 255);
        bLightningWhite = 0;
    }
    else if (bStrikes) {
        SND_PlaySound2D(SFX_LIGHTNING_1, SFX_2D_FULL_VOLUME);
        anThunderTime[iLightningNext] = nLightningTicks + TICKS_PER_SECOND;
        iLightningNext++;
        if (iLightningNext > NUM_THUNDERS - 1) {
            iLightningNext = 0;
        }
        PAL_StartFade(1, 255, 0, 255, 0, 255, 0);
        bLightningWhite = 1;
    }
}

/* 0x43AE10
   Empty: the doit function changes the background */
void LightningDraw(GXObject *obj)
{
}

/* 0x43AE20
   Flame (type 306): the first one stays loaded. Doit and draw are empty, so flames are not visible (checked in
   the game) */
void FlameInit(GXObject *obj, int bRemoved)
{
    if (bRemoved == 0) {
        if (pFirstFlame == NULL) {
            obj->gob_removeDist = REMOVE_DIST_NEVER;
            pFirstFlame = obj;
        }
        obj->gob_work1 = 0;
        return;
    }
    if (pFirstFlame == obj) {
        pFirstFlame = NULL;
        nFlamesOnScreen = 0;
    }
}

/* 0x43AE70
   Empty */
void FlameDoit(GXObject *obj)
{
}

/* 0x43AE80
   Empty */
void FlameDraw(GXObject *obj)
{
}

/* 0x43AE90
   Object type 307 init: first instance becomes the controller; on removal resets the screen colour */
void RedPulseInit(RedPulse *obj, int bRemove)
{
    if (bRemove == 0) {
        if (pRedPulseController == NULL) {
            obj->gob_removeDist = REMOVE_DIST_NEVER;
            pRedPulseController = (GXObject *)obj;
        }
        obj->rpl_bOnScreen = 0;
        return;
    }
    if (pRedPulseController == (GXObject *)obj) {
        pRedPulseController = NULL;
        nRedPulsesOnScreen = 0;
        PAL_StartFade(0, 0, 255, 0, 255, 0, 255);
    }
}

static bool RedPulseIsOnScreen(RedPulse *obj)
{
    return obj->gob_xpos >= iCameraX && obj->gob_xpos <= iCameraX + GEX_POS(SCREEN_WIDTH) &&
           obj->gob_ypos >= iCameraY && obj->gob_ypos <= iCameraY + GEX_POS(SCREEN_HEIGHT);
}

/* 0x43AF00
   Object type 307 doit: counts instances on screen; the controller pulses the screen red (PAL_StartFade),
   stronger with more instances visible */
void RedPulseDoit(RedPulse *obj)
{
    int strength;

    if (obj->rpl_bOnScreen != 0 && !RedPulseIsOnScreen(obj)) {
        nRedPulsesOnScreen--;
    }
    else if (obj->rpl_bOnScreen == 0 && RedPulseIsOnScreen(obj)) {
        nRedPulsesOnScreen++;
    }
    if (pRedPulseController == (GXObject *)obj && bFading == 0 && bPortalEffect == 0) {
        strength = max(min(nRedPulsesOnScreen * 128, 255), 0);
        if (bRedPulseUp == 0) {
            PAL_StartFade(18, strength, 255, 0, 255, 0, 255);
            bRedPulseUp = 1;
        }
        else {
            PAL_StartFade(18, 0, 255, 0, 255, 0, 255);
            bRedPulseUp = 0;
        }
    }
    obj->rpl_bOnScreen = RedPulseIsOnScreen(obj);
}

/* 0x43B050
   Empty: the doit function changes the palette */
void RedPulseDraw(RedPulse *obj)
{
}

/* 0x43B060
   Type 308: all functions are empty */
void Obj308Init(GXObject *obj, int bRemoved)
{
}

/* 0x43B070
   Type 308: empty */
void Obj308Doit(GXObject *obj)
{
}

/* 0x43B080
   Type 308: empty */
void Obj308Draw(GXObject *obj)
{
}

/* 0x43B090
   Type 287 init: no drops yet, sets the density */
void RainInit(Rain *obj)
{
    memset(abRainDropActive, 0, sizeof(abRainDropActive));
    obj->gob_currentFrameGroup = 2;
    obj->gob_currentFrameIndex = 0;
    iRainDensity = obj->rai_density;
}

/* 0x43B0C0
   Type 287 doit: up to MAX_RAIN_DROPS drops. New ones start along the top and right screen edges and move down-left;
   they end outside the screen */
void RainDoit(void)
{
    int nSpawn;
    int edgePos;
    int speed;
    int r;
    int i;

    nSpawn = 0;
    r = rand() % 100;
    if (r <= iRainDensity) {
        nSpawn = (iRainDensity - r) / 8 + 1;
    }
    for (i = 0; i < MAX_RAIN_DROPS; i++) {
        if (abRainDropActive[i] != 0) {
            aiRainDropX[i] += aiRainDropVelX[i];
            aiRainDropY[i] += aiRainDropVelY[i];
            if (aiRainDropX[i] < iCameraX - GEX_POS(10) || aiRainDropY[i] > iCameraY + GEX_POS(SCREEN_HEIGHT + 10)) {
                abRainDropActive[i] = 0;
            }
        }
        else if (nSpawn != 0) {
            nSpawn--;
            speed = rand() % GEX_POS(8);
            edgePos = rand() % (SCREEN_WIDTH + SCREEN_HEIGHT);
            abRainDropActive[i] = 1;
            if (edgePos < SCREEN_WIDTH) {
                /* Top edge */
                aiRainDropX[i] = iCameraX + GEX_POS(edgePos);
                aiRainDropY[i] = iCameraY;
            }
            else {
                /* Right edge */
                aiRainDropX[i] = iCameraX + GEX_POS(SCREEN_WIDTH);
                aiRainDropY[i] = iCameraY + GEX_POS(edgePos - SCREEN_WIDTH);
            }
            aiRainDropVelX[i] = GEX_POS(-16) - speed;
            aiRainDropVelY[i] = GEX_POS(16) + speed;
            /* One of 4 pictures, by the speed */
            aiRainDropFrame[i] = speed / GEX_POS(2);
        }
    }
}

/* 0x43B210
   Object type 287 draw: draws each drop with this object */
void RainDraw(Rain *obj)
{
    int i;

    for (i = 0; i < MAX_RAIN_DROPS; i++) {
        obj->gob_xpos = aiRainDropX[i];
        obj->gob_ypos = aiRainDropY[i];
        obj->gob_last_x = aiRainDropX[i] - aiRainDropVelX[i];
        obj->gob_last_y = aiRainDropY[i] - aiRainDropVelY[i];
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = aiRainDropFrame[i];
        GOB_DisplayObject((GXObject *)obj);
    }
    obj->gob_currentFrameGroup = 2;
    obj->gob_currentFrameIndex = 0;
}

/* 0x43B280
   Suction tube (type 271) */
void SuctionTubeInit(SuctionTube *obj, int bRemoved)
{
    bool bPush;

    bPush = (obj->stu_flags & STF_PUSH) != 0;
    obj->gob_currentFrameGroup = bPush ? 0 : 1;
    obj->gob_angle = aiSuctionTubeAngles[(bPush ? NUM_TUBE_DIRS : 0) + obj->stu_direction];
    SND_VoiceAddSituation(VS_SUCTION_TUBE);
}

/* 0x43B2D0
   Only removed when far outside the screen */
void SuctionTubeDoit(SuctionTube *obj)
{
    OBI_CheckRemoveObject((GXObject *)obj);
}

/* 0x43B2E0
   Suction tube (type 271): pulls Gex in */
void SuctionTubeClid(SuctionTube *obj, CollideInfo *clid)
{
    int frameIndex;

    if (clid->cld_small != 0) {
        bSuction = 1;
        bSuctionPull = (obj->stu_flags & STF_PUSH) == 0;
        if (HIT_AREA_TYPE(obj->gob_phaClid) == HA_BODY_NO_BOUNCE) {
            bSuctionNear = 1;
            iTubeEntryDir = obj->stu_direction;
        }
        frameIndex = obj->gob_currentFrameIndex;
        obj->gob_currentFrameIndex = 0;
        iSuctionX = aTubeSuctionOffset[obj->stu_direction].x + obj->gob_xpos;
        iSuctionY = aTubeSuctionOffset[obj->stu_direction].y + obj->gob_ypos;
        obj->gob_currentFrameIndex = frameIndex;
    }
}

/* 0x43B370
   Air stream: the direction of the animation shows push or pull */
void SuctionTubeDraw(SuctionTube *obj)
{
    if ((obj->stu_flags & STF_INVISIBLE) != 0) {
        return;
    }
    if ((obj->stu_flags & STF_PUSH) == 0) {
        obj->gob_currentFrameIndex -= nTubeFrameStepB;
        if (obj->gob_currentFrameIndex < 0) {
            obj->gob_currentFrameIndex += NUM_TUBE_FRAMES;
        }
    }
    else {
        obj->gob_currentFrameIndex += nTubeFrameStepA;
        if (obj->gob_currentFrameIndex >= NUM_TUBE_FRAMES) {
            obj->gob_currentFrameIndex -= NUM_TUBE_FRAMES;
        }
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}
