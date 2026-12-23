#include "gex.h"

/* 0x43A840
   Flatulator (type 387): in animation 13 the drawing is not interpolated */
void FlatulatorDraw(GXObject *obj)
{
    if (obj->gob_currentFrameGroup == 0xd) {
        obj->gob_last_x = obj->gob_xpos;
        obj->gob_last_y = obj->gob_ypos;
    }
    ScriptObjDraw(obj);
}

/* 0x43A870
   Object type 371 init: fake 3D block; adds a back face (priority 2) and a front face (priority 6) */
void PerspBlockInit(PerspBlock *obj)
{
    GXObject *back;
    GXObject *front;

    back = GOB_AddObject(OBT_SCENERY,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
    if (back != NULL) {
        obj->pbk_back = back;
        back->gob_currentFrameIndex = 1;
        back->gob_doitFunc = NULL;
        back->gob_drawFunc = GOB_DisplayObject;
        GOB_SetObjectDisplayPriority(back,2);
    }
    front = GOB_AddObject(OBT_SCENERY,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
    if (front != NULL) {
        obj->pbk_front = front;
        front->gob_currentFrameIndex = 2;
        front->gob_doitFunc = NULL;
        front->gob_drawFunc = GOB_DisplayObject;
        GOB_SetObjectDisplayPriority(front,6);
    }
    GOB_SetObjectDisplayPriority((GXObject *)obj,3);
    obj->pbk_platFlags = 0x10080;
}

/* 0x43A910
   Object type 371 doit: places the back and front faces offset from the block by its distance from the screen
   centre (160, 120): back by -d/2, front by +d (perspective). Widescreen: hard-coded 320x240 screen. */
void PerspBlockDoit(PerspBlock *obj)
{
    int dy;
    E_OB2 flags2;
    int dx;
    GXObject *back;
    GXObject *front;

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
    back = obj->pbk_back;
    front = obj->pbk_front;
    flags2 = (flags2 * 2 ^ flags2) & OB2_WAS_IN_WATER ^ flags2;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    dy = OBI_CheckRemoveObject((GXObject *)obj);
    if (dy == 0) {
        /* Back edge: half as far from the middle of the screen */
        dx = (obj->gob_xpos - iCameraX) + -0xa00000;
        dy = (obj->gob_ypos - iCameraY) + -0x780000;
        if (back != NULL) {
            back->gob_xpos = obj->gob_xpos - (dx >> 1);
            back->gob_ypos = obj->gob_ypos - (dy >> 1);
        }
        if (front != NULL) {
            /* Front edge: twice as far */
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
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x43AA40
   Object type 371 draw: side faces as quads (GOB_DisplayCelToQuad) on the side facing the screen centre (160,
   120). Widescreen: hard-coded 320x240 screen. */
void PerspBlockDraw(PerspBlock *obj)
{
    int relX;
    int angleB;
    int relY;
    FrameInfo *p;
    FrameInfo edgesB;
    FrameInfo edgesA;
    GXObject *front;

    relX = obj->gob_xpos - iCameraX;
    relY = obj->gob_ypos - iCameraY;
                                        /* Left of the middle you see the right side, else the left side */
    /* Above the middle of the screen you see the bottom, below it the top */
    front = obj->pbk_front;
    if (obj->pbk_back == NULL) {
        p = &edgesA;
        for (angleB = 10; angleB != 0; angleB--) {
            p->fi_frame = NULL;
            p = (FrameInfo *)&p->fi_angle;
        }
    }
    else {
        CLD_ComputeAngleEdges(obj->pbk_back,&edgesA);
    }
    if (front == NULL) {
        p = &edgesB;
        for (angleB = 10; angleB != 0; angleB--) {
            p->fi_frame = NULL;
            p = (FrameInfo *)&p->fi_angle;
        }
    }
    else {
        CLD_ComputeAngleEdges(front,&edgesB);
    }
    if (relY + -0x780000 < 1) {
        angleB = edgesB.fi_bottom - iCameraY;
        relY = edgesA.fi_bottom;
    }
    else {
        angleB = edgesB.fi_top - iCameraY;
        relY = edgesA.fi_top;
    }
    GOB_DisplayCelToQuad ((GXObject *)obj,0,edgesA.fi_left - iCameraX,relY - iCameraY,edgesA.fi_right - iCameraX, relY - iCameraY,edgesB.fi_right - iCameraX,angleB,edgesB.fi_left - iCameraX,angleB);
    if (relX + -0xa00000 < 1) {
        GOB_DisplayCelToQuad ((GXObject *)obj,1,edgesA.fi_right - iCameraX,edgesA.fi_top - iCameraY, edgesB.fi_right - iCameraX,edgesB.fi_top - iCameraY,edgesB.fi_right - iCameraX, edgesB.fi_bottom - iCameraY,edgesA.fi_right - iCameraX,edgesA.fi_bottom - iCameraY);
        return;
    }
    GOB_DisplayCelToQuad ((GXObject *)obj,1,edgesA.fi_left - iCameraX,edgesA.fi_top - iCameraY, edgesB.fi_left - iCameraX,edgesB.fi_top - iCameraY,edgesB.fi_left - iCameraX, edgesB.fi_bottom - iCameraY,edgesA.fi_left - iCameraX,edgesA.fi_bottom - iCameraY);
}

/* 0x43ABC0
   Object type 371 collision (platform) */
void PerspBlockClid(PerspBlock *obj, CollideInfo *clid)
{
    PlatformClid((Platform *)obj,clid);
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
        obj->bcl_ticks = 0x1e;
        obj->gob_removeDist = 0x30000000;
        return;
    }
    iBonusCountdownClock = 0;
    nBonusScore = 0;
    iBonusState = 0;
    nBonusGoal = 0;
}

/* 0x43AC60
   Bonus stage clock: counts seconds in state 2; at 0 state 3 = lost */
void BonusClockDoit(BonusClock *obj)
{
    int ticksLeft;

    if (iBonusState == 2) {
        ticksLeft = obj->bcl_ticks + -1;
        obj->bcl_ticks = ticksLeft;
        if (ticksLeft == 0) {
            iBonusCountdownClock--;
            if (iBonusCountdownClock == 0) {
                iBonusState = 3;
            }
            obj->bcl_ticks = 0x1e;
        }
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
    nLightningTicks = 0;
    iLightningNext = 0;
    anThunderTime[0] = 0;
    anThunderTime[1] = 0;
    anThunderTime[2] = 0;
    anThunderTime[3] = 0;
}

/* 0x43AD00
   Lightning (type 305): lgt_chance of 900 chance per tick of a white flash; the thunder follows 30 ticks later */
void LightningDoit(Lightning *obj)
{
    int value;

    nLightningTicks++;
    if ((((anThunderTime[0] == nLightningTicks) || (anThunderTime[1] == nLightningTicks)) || (anThunderTime[2] == nLightningTicks)) || (anThunderTime[3] == nLightningTicks)) {
        SND_PlaySound2D(0xb5,0xff);
    }
    if (bFading == 0) {
        value = rand();
        if (obj->lgt_chance < value % 900) {
            if (bLightningWhite == 0) {
                return;
            }
        }
        else if (bLightningWhite == 0) {
            SND_PlaySound2D(0xb4,0xff);
            value = iLightningNext + 1;
            iLightningNext = value;
            anThunderTime[value - 1] = nLightningTicks + 0x1e;
            if (3 < value) {
                iLightningNext = 0;
            }
            PAL_StartFade(1,0xff,0,0xff,0,0xff,0);
            bLightningWhite = 1;
            return;
        }
        PAL_StartFade(4,0,0xff,0,0xff,0,0xff);
        bLightningWhite = 0;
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
            obj->gob_removeDist = 0x30000000;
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
            obj->gob_removeDist = 0x30000000;
            pRedPulseController = (GXObject *)obj;
        }
        obj->rpl_bOnScreen = 0;
        return;
    }
    if (pRedPulseController == (GXObject *)obj) {
        pRedPulseController = NULL;
        nRedPulsesOnScreen = 0;
        PAL_StartFade(0,0,0xff,0,0xff,0,0xff);
    }
}

/* 0x43AF00
   Object type 307 doit: counts instances on screen; the controller pulses the screen red (PAL_StartFade),
   stronger with more instances visible. Widescreen: hard-coded 320x240 screen. */
void RedPulseDoit(RedPulse *obj)
{
    int level;

    if (obj->rpl_bOnScreen != 0) {
        if ((((obj->gob_xpos < iCameraX) || (iCameraX + 0x1400000 < obj->gob_xpos)) || (obj->gob_ypos < iCameraY)) || (iCameraY + 0xf00000 < obj->gob_ypos)) {
            nRedPulsesOnScreen--;
            goto LAB_0043af82;
        }
        if (obj->rpl_bOnScreen != 0) goto LAB_0043af82;
    }
    if (((iCameraX <= obj->gob_xpos) && (obj->gob_xpos <= iCameraX + 0x1400000)) && ((iCameraY <= obj->gob_ypos && (obj->gob_ypos <= iCameraY + 0xf00000)))) {
        nRedPulsesOnScreen++;
    }
LAB_0043af82:
    if (((pRedPulseController == (GXObject *)obj) && (bFading == 0)) && (bPortalEffect == 0)) {
        level = nRedPulsesOnScreen << 7;
        if (level < 1) {
            level = 0;
        }
        level = 0xff - level;
        if (level < 1) {
            level = 0;
        }
        if (bRedPulseUp == 0) {
            PAL_StartFade(0x12,0xff - level,0xff,0,0xff,0,0xff);
            bRedPulseUp = 1;
        }
        else {
            PAL_StartFade(0x12,0,0xff,0,0xff,0,0xff);
            bRedPulseUp = 0;
        }
    }
    if ((((obj->gob_xpos < iCameraX) || (iCameraX + 0x1400000 < obj->gob_xpos)) || (obj->gob_ypos < iCameraY)) || (iCameraY + 0xf00000 < obj->gob_ypos)) {
        obj->rpl_bOnScreen = 0;
        return;
    }
    obj->rpl_bOnScreen = 1;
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
    int i;
    int *pActive;

    pActive = abRainDropActive;
    for (i = 0x40; i != 0; i--) {
        *pActive = 0;
        pActive++;
    }
    obj->gob_currentFrameGroup = 2;
    obj->gob_currentFrameIndex = 0;
    iRainDensity = obj->rai_density;
}

/* 0x43B0C0
   Type 287 doit: up to 64 drops. New ones start along the top and right screen edges (rand % 560 = 320 + 240)
   and move down-left; they end outside the screen. Widescreen: hard-coded 320x240 screen */
void RainDoit(void)
{
    int nSpawn;
    int speed;
    uint r;
    int x;
    int camX;
    int edgePos;
    uint sign;
    int camY;
    int off;

    nSpawn = rand();
    if (nSpawn % 100 - iRainDensity < 1) {
        nSpawn = (iRainDensity - nSpawn % 100 >> 3) + 1;
    }
    else {
        nSpawn = 0;
    }
    /* off = drop number * 4, byte offset into the aiRainDrop arrays */
    off = 0;
    camX = iCameraX;
    camY = iCameraY;
    do {
        if (*(int *)((int)abRainDropActive + off) == 0) {
            if (nSpawn != 0) {
                nSpawn--;
                r = rand();
                sign = (int)r >> 0x1f;
                speed = ((r ^ sign) - sign & 0x7ffff ^ sign) - sign;
                edgePos = rand();
                camX = iCameraX;
                camY = iCameraY;
                edgePos = edgePos % 0x230;
                *(uint *)((int)abRainDropActive + off) = 1;
                if (edgePos < 0x140) {
                    x = edgePos * 0x10000 + camX;
                }
                else {
                    x = camX + 0x1400000;
                }
                *(int *)((int)aiRainDropX + off) = x;
                if (edgePos < 0x140) {
                    *(int *)((int)aiRainDropY + off) = camY;
                }
                else {
                    *(int *)((int)aiRainDropY + off) = (edgePos + -0x140) * 0x10000 + camY;
                }
                *(int *)((int)aiRainDropVelY + off) = speed + 0x100000;
                *(int *)((int)aiRainDropVelX + off) = -0x100000 - speed;
                *(int *)((int)aiRainDropFrame + off) = speed >> 0x11;
            }
        }
        else {
            speed = *(int *)((int)aiRainDropVelX + off) + *(int *)((int)aiRainDropX + off);
            *(int *)((int)aiRainDropX + off) = speed;
            edgePos = *(int *)((int)aiRainDropVelY + off) + *(int *)((int)aiRainDropY + off);
            *(int *)((int)aiRainDropY + off) = edgePos;
            if ((speed < camX + -0xa0000) || (camY + 0xfa0000 < edgePos)) {
                *(uint *)((int)abRainDropActive + off) = 0;
            }
        }
        off += 4;
    } while (off < 0x100);
}

/* 0x43B210
   Object type 287 draw: draws each drop with this object */
void RainDraw(Rain *obj)
{
    int off;
    int next;
    int x;
    int y;

    /* off = drop number * 4, byte offset into the aiRainDrop arrays */
    off = 0;
    do {
        x = *(int *)((int)aiRainDropX + off);
        next = off + 4;
        obj->gob_xpos = x;
        y = *(int *)((int)aiRainDropY + off);
        obj->gob_ypos = y;
        obj->gob_last_x = x - *(int *)((int)aiRainDropVelX + off);
        x = *(int *)((int)aiRainDropVelY + off);
        obj->gob_currentFrameGroup = 0;
        obj->gob_last_y = y - x;
        obj->gob_currentFrameIndex = *(int *)((int)aiRainDropFrame + off);
        GOB_DisplayObject((GXObject *)obj);
        off = next;
    } while (next < 0x100);
    obj->gob_currentFrameGroup = 2;
    obj->gob_currentFrameIndex = 0;
}

/* 0x43B280
   Suction tube (type 271) */
void SuctionTubeInit(SuctionTube *obj, int bRemoved)
{
    uint bPush;

    bPush = obj->stu_flags & 1;
    obj->gob_currentFrameGroup = (uint)(bPush == 0);
    obj->gob_angle = aiSuctionTubeAngles[(bPush == 0) - 1 & 4 | obj->stu_direction];
    SND_VoiceAddSituation(0x49);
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
        bSuctionPull = ~obj->stu_flags & 1;
        if ((obj->gob_phaClid->gxha_left & 0xffffU) == 8) {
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
   Air stream: the direction of the animation shows push (1) or pull; flag 2 = not drawn */
void SuctionTubeDraw(SuctionTube *obj)
{
    int frame;

    if ((obj->stu_flags & 2U) == 0) {
        if ((obj->stu_flags & 1U) == 0) {
            frame = obj->gob_currentFrameIndex - nTubeFrameStepB;
            obj->gob_currentFrameIndex = frame;
            if (frame < 0) {
                obj->gob_currentFrameIndex = frame + 0x1d;
            }
        }
        else {
            frame = obj->gob_currentFrameIndex + nTubeFrameStepA;
            obj->gob_currentFrameIndex = frame;
            if (0x1c < frame) {
                obj->gob_currentFrameIndex = frame + -0x1d;
                GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
                return;
            }
        }
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
}
