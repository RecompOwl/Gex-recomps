#include "gex.h"

/* 0x415BB0
   Leaves the level: to the map of its world, from a bonus level back to the level before */
void M1_ReturnToMap(void)
{
    E_LEVEL mapLevel;

    if (bInBonusLev == 0) {
        /* Map level of this world: 0x30 + world number */
        mapLevel = (aLevelInfo[iCurrentLevel].flags & 0xf) + LV_SECRET7;
        if (((uint)mapLevel < 0x31) || (0x36 < (uint)mapLevel)) {
            DEBUG_PrintToDebugger("ERROR: Bad map level #%ld\n",mapLevel);
        }
        iCurrentLevel = mapLevel;
    }
    else {
        eExitTransition = ET_FADE;
        /* From a bonus level: back to the level it was entered from */
        iCurrentLevel = iBonusFallbackLev;
    }
    iGameMode = GM_PLAY_LEVEL;
}

/* 0x415C10
   Player state machine: clears per-frame guards, starts level exits (iScriptExit*), tube suction, then
   begin[gob_newState] or doit[gob_state]; autoscroll kills, water voice, puffs, map bounds
   [OFFICIAL_ALPHA] name verified against alpha 0x304f8 (also a retail tracer name)
   3DO alpha (gex_alpha) address: 0x304F8
   3DO retail (LaunchMe) address: 0x3DD30 */
void PlayerDoit2(GXPlayer *player)
{
    int value;

    value = iScriptExitType;
    bDrawFaceShadow = 0;
    bStandInputDone = 0;
    bWalkGroundChecked = 0;
    bLookupInputDone = 0;
    bPushInputDone = 0;
    /* Not exiting yet: take a scripted exit */
    if ((iDoorIdx < 1) && (iExitDestLevel < LV_GRAVE1)) {
        if (0 < iScriptExitDoor) {
            iDoorIdx = iScriptExitDoor;
            iExitDestLevel = iCurrentLevel;
        }
        if (LV_NONE < iScriptExitLevel) {
            iExitDestLevel = iScriptExitLevel;
        }
        iScriptExitType = -1;
        iExitRequest = value;
    }
    /* Exit: rez out through the portal (or back to the map) */
    if (-1 < iExitRequest) {
        switch(iExitRequest) {
        case 0:
        case 2:
        case 3:
            player->gob_newState = PS_RezPortal;
            break;
        case 1:
            M1_ReturnToMap();
            break;
        case 4:
            iExitDestLevel = (aLevelInfo[iCurrentLevel].flags & 0xf) + LV_SECRET7;
            player->gob_newState = PS_RezPortal;
        }
        iExitType = iExitRequest;
        iExitRequest = -1;
    }
    /* Sucked into a tube */
    if (((bSuctionNear != 0) && (bSuctionPull != 0)) && ((auPlayerStateFlags[player->gob_state] & PSF_NO_SUCTION) == 0)) {
        player->gob_newState = PS_ShrinkToTube;
    }
    /* Run the state: begin handler on a state change, else its doit */
    if (player->gob_newState < PS_Stand) {
        (*apfnPlayerStateDoit[player->gob_state])(player);
    }
    else {
        player->gob_objectLoadData = pPlayerObjectLoadData;
        (*apfnPlayerStateBegin[player->gob_newState])(player);
        player->gob_newState = PS_None;
    }
    TILES_CheckHorizForcedScroll((GXObject *)player,NULL);
    TILES_CheckVertForcedScroll((GXObject *)player,NULL);
    /* Autoscroll: off screen kills */
    if ((iAutoscrollSpeedX != 0) && ((value = player->gob_xpos - iCameraX, value < -0x140000 || (0x1540000 < value)))) {
        PlayerKill();
    }
    if ((iAutoscrollSpeedY != 0) && ((value = player->gob_ypos - iCameraY, value < -0x140000 || (0x1040000 < value)))) {
        PlayerKill();
    }
    if (((player->gob_flags2 & OB2_IN_WATER) != 0) && ((uTimer & 0x7f) == 0)) {
        SND_VoiceAddSituation(0x51);
        SND_VoicePlay(0x51);
    }
    if (nPlayerPuffs != 0) {
        if (iPlayerPuffTimer == 0) {
            iPlayerPuffTimer = 3;
            nPlayerPuffs--;
            EFECT_AddPuff(player->gob_xpos,player->gob_ypos,player->gob_flags & OB_FLIPX,player->gob_angle ,player->gob_flags & OB_LAYER_MASK);
        }
        iPlayerPuffTimer--;
    }
    if ((player->gob_xpos < 0) || (pLevData->lvl_map->rmp_width <= player->gob_xpos)) {
        player->gob_xpos = pLevData->lvl_map->rmp_width + -1;
    }
    value = pLevData->lvl_map->rmp_height;
    if (value <= player->gob_ypos) {
        player->gob_ypos = value + -1;
    }
}

/* 0x415E80
   Once a tick: activates a waiting power-up, runs the state functions (PlayerDoit2, twice with the speed
   power-up), then puts the attack hitboxes on the hot spots of the current picture */
void PlayerDoit(GXObject *obj)
{
    E_OB2 flags2;
    int random;
    GXObFrame *frame;
    int ok;
    int ok2;
    int ok3;
    int ok4;
    int spotX;
    int spotY;
    E_OB2 oldFlags2;
    E_POWERUP lastStored;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    /* Remember if he was in water */
    oldFlags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 = (oldFlags2 * 2 ^ oldFlags2) & OB2_WAS_IN_WATER ^ oldFlags2;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    lastStored = aiStoredPowerUp[2];
    bAltHitboxActive = 0;
    bPlayerLanded = 0;
    /* Frozen: only hitboxes and camera */
    if ((iFreezeTime != 0) || (nHurtFreezeTimer != 0)) goto LAB_004160bd;
    if (((iCurrentLevel == LV_TALLY) || (0 < iHealthPoints)) && (bThrowOutBonusLev == 0)) {
        if (bRestoreStoredPowerUp == 0) {
            if (iPowerUp != PU_NONE) {
                iActivatingPowerUp = iPowerUp;
                iBreathPowerUp = PU_NONE;
                iPowerUp = PU_NONE;
                goto LAB_00415fbb;
            }
        }
        else {
            /* After a hit: the last stored breath comes back */
            bRestoreStoredPowerUp = 0;
            if (PU_NONE < aiStoredPowerUp[0]) {
                iActivatingPowerUp = aiStoredPowerUp[0];
                aiStoredPowerUp[0] = aiStoredPowerUp[1];
                aiStoredPowerUp[2] = PU_NONE;
                aiStoredPowerUp[1] = lastStored;
LAB_00415fbb:
                bPowerUpAnimPending = 1;
                PlayerStartPowerUpAnim();
            }
        }
        if (((bLaunchRequest != 0) && (bLaunched == 0)) && (-1 < obj->gob_yVel)) {
            /* Launched by a spring or cannon: new state 0x53 or 0x54 */
            bLaunched = 1;
            if ((obj->gob_state < 3) || (5 < obj->gob_state)) {
                obj->gob_newState = 0x53;
            }
            else {
                obj->gob_newState = 0x54;
            }
        }
        if (nRandomVoiceTimer < 0) {
            /* Every 100 ticks a chance for a random remark */
            nRandomVoiceTimer = 100;
            random = UTL_ReallyRandom(7);
            SND_VoiceAddSituation(aiRandomVoiceSituation[random]);
        }
        else {
            nRandomVoiceTimer--;
        }
        /* Speed power-up: the state function runs a second time, without new button presses */
        PlayerDoit2((GXPlayer *)obj);
        if ((bSpeedPowerUp != 0) && ((auPlayerStateFlags[obj->gob_state] & PSF_SPEED_TWICE) != 0)) {
            frame = GOB_GetFrameNoFallback(obj);
            if (frame == NULL) {
                obj->gob_currentFrameIndex = 0;
            }
            abPadPressed.left = '\0';
            abPadPressed.right = '\0';
            abPadPressed.up = '\0';
            abPadPressed.down = '\0';
            abPadPressed.jump = '\0';
            abPadPressed.tail = '\0';
            abPadPressed.tongue = '\0';
            abPadPressed.run = '\0';
            PlayerDoit2((GXPlayer *)obj);
        }
        bLaunchRequest = 0;
    }
    else {
        /* No health left, or thrown out of a bonus level */
        M1_ReturnToMap();
    }
    iLastPlayerState = obj->gob_state;
LAB_004160bd:
    /* Contacts of this tick are used up */
    pSolidContact0 = NULL;
    pSolidContact1 = NULL;
    pTouchedSolid = NULL;
    bSuction = 0;
    bSuctionNear = 0;
    iBounceRequest = 0;
    bPlayerOnFaceWall = (int)((auPlayerStateFlags[obj->gob_state] & 0xf0000000) == PSF_CAM_FACE);
    if (bAltHitboxActive == 0) {
        if (pAltHitbox0->gob_pclo != NULL) {
            CLD_SetObjectCollisionType(pAltHitbox0,0);
            if (pAltHitbox1->gob_pclo != NULL) {
                CLD_SetObjectCollisionType(pAltHitbox1,0);
            }
        }
    }
    else {
        /* Hitboxes on the hot spots 0 and 1 of the picture */
        ok = GOB_GetHotSpot(obj,0,0,&spotX,&spotY);
        if (ok != 0) {
            if (pAltHitbox0->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAltHitbox0,2);
            }
            pAltHitbox0->gob_xpos = obj->gob_xpos + spotX;
            pAltHitbox0->gob_ypos = obj->gob_ypos + spotY;
        }
        ok2 = GOB_GetHotSpot(obj,0,1,&spotX,&spotY);
        if (ok2 != 0) {
            if (pAltHitbox1->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAltHitbox1,2);
            }
            pAltHitbox1->gob_xpos = obj->gob_xpos + spotX;
            pAltHitbox1->gob_ypos = obj->gob_ypos + spotY;
        }
    }
    if ((auPlayerStateFlags[obj->gob_state] & PSF_ATTACK_BOXES) == 0) {
        if (pAttackHitbox0->gob_pclo != NULL) {
            CLD_SetObjectCollisionType(pAttackHitbox0,0);
            if (pAttackHitbox1->gob_pclo != NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox1,0);
            }
        }
    }
    else {
        /* States that hit (flag 0x80): same for the attack hitboxes */
        ok3 = GOB_GetHotSpot(obj,0,0,&spotX,&spotY);
        if (ok3 != 0) {
            if (pAttackHitbox0->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox0,2);
            }
            pAttackHitbox0->gob_xpos = obj->gob_xpos + spotX;
            pAttackHitbox0->gob_ypos = obj->gob_ypos + spotY;
        }
        ok4 = GOB_GetHotSpot(obj,0,1,&spotX,&spotY);
        if (ok4 != 0) {
            if (pAttackHitbox1->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox1,2);
            }
            pAttackHitbox1->gob_xpos = obj->gob_xpos + spotX;
            pAttackHitbox1->gob_ypos = obj->gob_ypos + spotY;
        }
    }
    CAM_SetupForPlayerState((GXPlayer *)obj);
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x416320
   Draws Gex with everything around him. Order: activation sphere (back half), invincibility swirl (behind),
   Gex in breath colours, jump sparkles, ghosts of the speed power-up, Gex, invincibility swirl (front),
   activation sphere (front half).
   Also switches the eaten power-up on and counts the time of speed and invincibility down, so both stand still
   while Gex is not drawn
   [OFFICIAL_RETAIL] retail tracer name; called by PlayerDraw in both builds. IDA had PlayerUpdate_CN
   3DO retail (LaunchMe) address: 0x3EA74 */
void PlayerDisplay(GXObject *playerObj)
{
    GXObFrame *backFrame;
    int hasBounds;
    int bShake;
    GXObFrame *frame;
    int nMix;
    int n4;
    int n8;
    int wait;
    uint random;
    Particle *sparkle;
    int randomX;
    int randomY;
    int hasBoundsFront;
    ushort sparkColour;
    GXObFrame *frontFrame;
    int nCopyBack;
    int nCopyBehind;
    int bRecolour;
    uint colour;
    int nSparks;
    int nCopyFront;
    int nCopySphere;
    ushort *mixDst;
    ushort *plutDst;
    uint fitBehind;
    int i;
    uint fitFront;
    int ghost;
    GXObject *srcFront;
    int startSound;
    uint *ghostPixc;
    GXObject *dstFront;
    FrameInfo bounds;
    GXObject effect;
    int sparkleY;
    int newGhost;
    bool bAtOnce;
    int savedAngle;
    GXObject *dstBack;
    GXObject *dstBehind;
    GXObject *dstSphere;
    GXObject *srcBack;
    GXObject *srcBehind;
    GXObject *srcSphere;
    int healthSound;
    int twoCols8;
    int twoCols4;
    int hurtSavedIndex;
    int savedYScale;
    uint pixc;
    ushort *plutSrc;
    ushort *sparkDst;
    uint *mixSrc;
    int shiftY;
    int hurtSavedGroup;
    int shadowSavedY;
    int savedY;
    int hurtSavedAngle;
    int shadowSavedX;
    int breathSavedX;
    bool bDrawPlain;
    GXLoadObject *playerLoadData;
    E_OB savedFlags;
    int savedGroup;
    int savedIndex;
    GXLoadObject *savedLoadData;
    int savedXScale;
    uint twoColours;

    bDrawPlain = true;
    bAtOnce = false;
    savedLoadData = playerObj->gob_objectLoadData;
    if (iFreezeTime == 0) goto switchD_004166d3_caseD_b1;
    if (bPowerUpAnimRunning == 0) {
        if (nHurtFreezeTimer != 0) {
            if ((nHurtFreezeTimer < 10) && (playerObj->gob_flashTime != 0)) {
                /* Last 9 ticks of the stop after a hit: draw the hurt pose instead of the current one */
                hurtSavedAngle = playerObj->gob_angle;
                hurtSavedGroup = playerObj->gob_currentFrameGroup;
                hurtSavedIndex = playerObj->gob_currentFrameIndex;
                if ((auPlayerStateFlags[playerObj->gob_state] & 0xf0000000) == PSF_CAM_DUCK) {
                    playerObj->gob_angle = 0;
                }
                playerObj->gob_currentFrameGroup = aiPlayerStateHurtGroup[playerObj->gob_state];
                playerObj->gob_currentFrameIndex = 0;
                playerObj->gob_objectLoadData = pPlayerObjectLoadData;
                GOB_DisplayObjectScaleAndRotate(playerObj);
                playerObj->gob_objectLoadData = savedLoadData;
                playerObj->gob_angle = hurtSavedAngle;
                playerObj->gob_currentFrameGroup = hurtSavedGroup;
                playerObj->gob_currentFrameIndex = hurtSavedIndex;
            }
            goto switchD_004166d3_caseD_b1;
        }
        goto LAB_004167b8;
    }
    /* Power-up just eaten: sounds, and the kinds that work at once (extra life, health) */
    startSound = 0;
    switch(iActivatingPowerUp) {
    case PU_EXTRA_LIFE:
        if (nLives < 99) {
            /* 0: extra life */
            nLives++;
        }
        bAtOnce = true;
        GOB_MakeSoundDefault(playerObj,0x7b);
        break;
    case PU_INVINCIBILITY:
        SND_VoicePlay(0x4b);
    case PU_ICE_BREATH:
    case PU_FIRE_BREATH:
    case PU_ELECTRIC_BREATH:
    case PU_SUPER_JUMP:
    case 0xb1:
switchD_00416375_caseD_4:
        startSound = 0x73;
        break;
    case PU_SPEED:
        SND_VoicePlay(0x5d);
        goto switchD_00416375_caseD_4;
    case PU_DRAGONFLY:
        break;
    case PU_EXTRA_PAW:
        if (nPawContainers < 6) {
            /* 7: one more health container and full health. It also turns on bBouncePowerUp, but only when the
               animation runs, and this kind skips it */
            nPawContainers++;
            iHealthPoints = nPawContainers;
        }
        healthSound = 0x91;
        goto LAB_00416421;
    case PU_FULL_HEALTH:
        /* 9: full health */
        iHealthPoints = nPawContainers;
        healthSound = 0x93;
LAB_00416421:
        bAtOnce = true;
        GOB_MakeSound(playerObj,healthSound,0x80,0x60);
        break;
    default:
        GOB_MakeSound(playerObj,0x91,0x80,0x60);
        if (iHealthPoints < nPawContainers) {
            iHealthPoints++;
        }
        bAtOnce = true;
    }
    if ((startSound != 0) && (iPowerUpAnimStep == 0)) {
        GOB_MakeSound(playerObj,startSound,0x80,0x60);
    }
    if ((aPowerUpAnim[iPowerUpAnimStep].pas_frame < 0) || (bAtOnce)) {
        /* Animation over: the game goes on */
        iFreezeTime -= nPowerUpAnimFreeze;
        nPowerUpAnimFreeze = 0;
        bPowerUpAnimRunning = 0;
        switch(iActivatingPowerUp) {
        case PU_INVINCIBILITY:
            SND_VoicePlay(0x5c);
            break;
        case PU_ICE_BREATH:
            SND_VoicePlay(0x4e);
            SND_VoiceAddSituation(0x4f);
            break;
        case PU_ELECTRIC_BREATH:
            SND_VoicePlay(0x52);
            break;
        case PU_SUPER_JUMP:
            GOB_MakeSoundDefault(playerObj,0x75);
        }
        goto switchD_004166d3_caseD_b1;
    }
    if ((aPowerUpAnim[iPowerUpAnimStep].pas_scale & 1U) == 0) goto switchD_0041649a_caseD_b0;
    /* Middle of the animation (largest sphere): switch the power-up on. The dragonfly (kind 3) has no case
       here: cut, only its picture is left. In the alpha Gex could fly with it (wiki) */
    switch(iActivatingPowerUp) {
    case PU_INVINCIBILITY:
        bInvincibilityPowerUp = 1;
        nInvincibilityTicks = 8;
        iInvincibilityPhase = 0;
        break;
    case PU_SPEED:
        bSpeedPowerUp = 1;
        nGhosts = 0;
        /* 20 seconds */
        nSpeedPowerUpTicks = 600;
        break;
    case PU_ICE_BREATH:
        /* A new breath: the old one goes on the stack */
        PlayerStorePowerUp();
        iBreathPowerUp = PU_ICE_BREATH;
        iBreathElement = 2;
        goto LAB_004165a8;
    case PU_FIRE_BREATH:
        PlayerStorePowerUp();
        iBreathPowerUp = PU_FIRE_BREATH;
        iBreathElement = 0;
        goto LAB_004165a8;
    case PU_ELECTRIC_BREATH:
        PlayerStorePowerUp();
        iBreathPowerUp = PU_ELECTRIC_BREATH;
        iBreathElement = 1;
        goto LAB_004165a8;
    case PU_EXTRA_PAW:
        bBouncePowerUp = 1;
        break;
    case PU_SUPER_JUMP:
        bJumpPowerUp = 1;
        nJumpSparkleTimer = 0;
        break;
    case 0xb1:
        PlayerStorePowerUp();
        iBreathPowerUp = 0xb1;
        iBreathElement = 3;
LAB_004165a8:
        bBreathReady = 1;
        iBreathColour = 0;
        iBreathSparkPos = 0;
    }
switchD_0041649a_caseD_b0:
    srcBack = playerObj;
    dstBack = &effect;
    /* Activation sphere, back half: a copy of Gex with animation 21, 24 pixels higher in most states */
    for (nCopyBack = 0x81; nCopyBack != 0; nCopyBack--) {
        (dstBack->gob_node).nd_next = (srcBack->gob_node).nd_next;
        srcBack = (GXObject *)&(srcBack->gob_node).nd_prev;
        dstBack = (GXObject *)&(dstBack->gob_node).nd_prev;
    }
    effect.gob_objectLoadData = pPlayerObjectLoadData;
    effect.gob_currentFrameGroup = 0x15;
    effect.gob_currentFrameIndex = aPowerUpAnim[iPowerUpAnimStep].pas_frame;
    effect.gob_xScale = aPowerUpAnim[iPowerUpAnimStep].pas_scale;
    effect.gob_plut = auSphereBackPlut;
    effect.gob_pixc = uSphereBackPixc;
    effect.gob_ypos -= (-(uint)(aiPlayerStateYOffset[playerObj->gob_state] == 0) & 0x180000);
    effect.gob_yScale = effect.gob_xScale;
    backFrame = GOB_GetFrameNoFallback(&effect);
    if ((backFrame != NULL) && (backFrame->gxfrm_images != NULL)) {
        UTL_AdjustPLUT((*backFrame->gxfrm_images)->gximg_plut,auSphereBackPlut, aPowerUpSphereColour[iActivatingPowerUp].hsv_hue, aPowerUpSphereColour[iActivatingPowerUp].hsv_saturation, aPowerUpSphereColour[iActivatingPowerUp].hsv_value);
    }
    GOB_DisplayObjectScaleAndRotate(&effect);
switchD_004166d3_caseD_b1:
    if ((nHurtFreezeTimer != 0) && (bPowerUpAnimRunning == 0)) goto LAB_004170fb;
LAB_004167b8:
    if ((iFreezeTime == 0) && (playerObj->gob_flashTime != 0)) {
        playerObj->gob_flashTime = playerObj->gob_flashTime + -1;
    }
    /* Blinking after a hit */
    pixc = auFlashPixc[playerObj->gob_flashTime & 3];
    playerObj->gob_pixc = pixc;
    if (bDrawFaceShadow != 0) {
        /* Dark copy 4 pixels lower = shadow on the background wall */
        shadowSavedX = playerObj->gob_xpos;
        shadowSavedY = playerObj->gob_ypos;
        playerObj->gob_ypos = shadowSavedY + 0x40000;
        playerObj->gob_pixc = 0x810081;
        GOB_DisplayObjectScaleAndRotate(playerObj);
        playerObj->gob_xpos = shadowSavedX;
        playerObj->gob_ypos = shadowSavedY;
        playerObj->gob_pixc = pixc;
    }
    if ((bInvincibilityPowerUp != 0) && (bPowerUpAnimPending == 0)) {
        /* Invincibility swirl, the half behind Gex (animation 36) */
        iSwirlFrame++;
        fitBehind = auPlayerStateFlags[playerObj->gob_state] >> 0x1c;
        if (2 < iSwirlFrame) {
            iSwirlFrame = 0;
        }
        srcBehind = playerObj;
        dstBehind = &effect;
        for (nCopyBehind = 0x81; nCopyBehind != 0; nCopyBehind--) {
            (dstBehind->gob_node).nd_next = (srcBehind->gob_node).nd_next;
            srcBehind = (GXObject *)&(srcBehind->gob_node).nd_prev;
            dstBehind = (GXObject *)&(dstBehind->gob_node).nd_prev;
        }
        effect.gob_objectLoadData = pPlayerObjectLoadData;
        effect.gob_currentFrameGroup = 0x24;
        effect.gob_currentFrameIndex = iSwirlFrame;
        effect.gob_pixc = auInvincibilityPixc[iInvincibilityPhase];
        effect.gob_plut = NULL;
        hasBounds = CLD_ComputeAngleEdges(playerObj,&bounds);
        if (hasBounds == 0) {
            effect.gob_xpos -= aSwirlFit[fitBehind].swf_xOffset;
            effect.gob_ypos -= aSwirlFit[fitBehind].swf_yOffset;
        }
        else {
            effect.gob_xpos = bounds.fi_right + bounds.fi_left >> 1;
            effect.gob_ypos = bounds.fi_bottom + bounds.fi_top >> 1;
        }
        effect.gob_xScale = (aSwirlFit[fitBehind].swf_xScale >> 8) * (effect.gob_xScale >> 8);
        effect.gob_yScale = (aSwirlFit[fitBehind].swf_yScale >> 8) * (effect.gob_yScale >> 8);
        if (fitBehind == 1) {
            effect.gob_angle = 0;
        }
        GOB_DisplayObjectScaleAndRotate(&effect);
    }
    playerObj->gob_plut = NULL;
    if ((bInBonusLev == 0) && (bBreathReady != 0)) {
        /* From here the compiler keeps saved values of Gex in the unused memory of effect and bounds */
        breathSavedX = playerObj->gob_xpos;
        effect.gob_node.nd_next = (NodeType *)playerObj->gob_ypos;
        bDrawPlain = false;
        bounds.fi_frame = (GXObFrame *)playerObj->gob_pixc;
        switch(iBreathElement) {
        case 0:
            bShake = 0;
            bRecolour = 1;
            break;
        case 1:
            bShake = 0;
            bRecolour = 1;
            break;
        case 2:
            bShake = 0;
            bRecolour = 1;
            break;
        case 3:
            bShake = 0;
            bRecolour = 1;
            break;
        default:
            bShake = (int)effect.gob_node.nd_next;
            bRecolour = (int)effect.gob_node.nd_next;
        }
        if ((NodeType *)bShake != NULL) {
            /* Shaking effect, off for all four breaths */
            if (aiCircleOffsets[iBreathSparkPos] == -0x80000000) {
                iBreathSparkPos = 0;
            }
            playerObj->gob_xpos += aiCircleOffsets[iBreathSparkPos];
            iBreathSparkPos++;
            playerObj->gob_ypos += aiCircleOffsets[iBreathSparkPos];
            iBreathSparkPos++;
        }
        if ((NodeType *)bRecolour == NULL) {
            playerObj->gob_plut = apBreathColours[iBreathElement] + 2;
        }
        else {
            frame = GOB_GetFrame(playerObj);
            if (frame != NULL) {
                switch(iBreathElement) {
                case 0:
                case 2:
                case 3:
                    /* Fire, ice, fourth breath: mix every colour half and half with the current one */
                    colour = (uint)apBreathColours[iBreathElement][iBreathColour + 2];
                    if (colour == 0xffff) {
                        iBreathColour = 0;
LAB_00416a9e:
                        colour = (uint)apBreathColours[iBreathElement][3];
                    }
                    else if (colour == 0) goto LAB_00416a9e;
                    mixSrc = (uint *)(*frame->gxfrm_images)->gximg_plut;
                    uBreathPlutHeader = mixSrc[-1] | 0xffffff00;
                    nMix = 0x80;
                    mixDst = auBreathPlut;
                    do {
                        twoColours = *mixSrc;
                        mixSrc++;
                        nMix--;
                        *(uint *)mixDst = ((twoColours & 0x7bde7bde) >> 1) + ((colour | colour << 0x10) >> 1 & 0x3def3def | 0x80008000);
                        mixDst += 2;
                    } while (nMix != 0);
                    auBreathPlut[0] = 0;
                    break;
                case 1:
                    if (-1 < playerObj->gob_currentFrameIndex) {
                        /* Electric breath: 15 neighbouring palette entries get the bright colour and run
                           through the palette */
                        sparkColour = apBreathColours[iBreathElement][iBreathColour + 2];
                        if (sparkColour == 0xffff) {
                            iBreathColour = 0;
LAB_00416b3b:
                            sparkColour = apBreathColours[iBreathElement][3];
                        }
                        else if (sparkColour == 0) goto LAB_00416b3b;
                        plutDst = auBreathPlut;
                        plutSrc = (*frame->gxfrm_images)->gximg_plut;
                        uBreathPlutHeader = *(uint *)(plutSrc + -2) | 0xffffff00;
                        if ((char)*(uint *)(plutSrc + -2) == '\0') {
                            n4 = 0x10;
                            do {
                                twoCols4 = *(int *)plutSrc;
                                plutSrc += 2;
                                *(int *)plutDst = twoCols4;
                                plutDst += 2;
                                n4--;
                            } while (n4 != 0);
                        }
                        else {
                            n8 = 0x80;
                            do {
                                twoCols8 = *(int *)plutSrc;
                                plutSrc += 2;
                                *(int *)plutDst = twoCols8;
                                plutDst += 2;
                                n8--;
                            } while (n8 != 0);
                            sparkDst = auBreathPlut + iBreathSparkPos * 4 + 1;
                            for (nSparks = 7; nSparks != 0; nSparks--) {
                                *(uint *)sparkDst = CONCAT22(sparkColour,sparkColour);
                                sparkDst += 2;
                            }
                            *sparkDst = sparkColour;
                            iBreathSparkPos = iBreathSparkPos + 1U & 0x1f;
                        }
                    }
                }
                playerObj->gob_plut = auBreathPlut;
            }
            iBreathColour++;
        }
        GOB_DisplayObjectScaleAndRotate(playerObj);
        playerObj->gob_xpos = breathSavedX;
        playerObj->gob_ypos = (int)effect.gob_node.nd_next;
        playerObj->gob_plut = NULL;
        playerObj->gob_pixc = (uint)bounds.fi_frame;
    }
    if (bJumpPowerUp != 0) {
        /* Jump power-up: a sparkle every 2-3 ticks */
        nJumpSparkleTimer--;
        if (nJumpSparkleTimer < 1) {
            wait = UTL_ReallyRandom(2);
            nJumpSparkleTimer = wait + 2;
            sparkleY = playerObj->gob_ypos;
            playerLoadData = pPlayerObjectLoadData;
            random = UTL_ReallyRandom32();
            sparkle = (Particle *) GOB_AddObject(OBT_PARTICLE, ((-(uint)((random & 1) == 0) & 0x80000) - 0x40000) + playerObj->gob_xpos,sparkleY,playerLoadData);
            if (sparkle != NULL) {
                sparkle->gob_flags |= (OB_ALLOWYCHANGE|OB_ALLOWXCHANGE);
                sparkle->gob_maxxVel = 0x7fff0000;
                randomX = UTL_ReallyRandom(6);
                sparkle->gob_xVel = (3 - randomX) * 0x10000 >> 1;
                sparkle->gob_maxyVel = 0x7fff0000;
                randomY = UTL_ReallyRandom(0x20000);
                sparkle->gob_yVel = -randomY;
                sparkle->gob_yAccl = 0x1000;
                sparkle->gob_currentFrameGroup = 0x22;
                sparkle->prt_ticksPerFrame = 6;
                sparkle->prt_effects = PTF_REMOVE_AT_END|PTF_ANIMATED;
                GOB_PutObjectBehindObject((GXObject *)sparkle,playerObj);
            }
        }
        bDrawPlain = true;
    }
    if (bSpeedPowerUp != 0) {
        if ((uTimer & 7) == 0) {
            GOB_MakeSoundDefault(playerObj,0x74);
        }
        /* Speed power-up: draw the last 8 positions, oldest first */
        ghost = iNextGhost - nGhosts;
        if (ghost < 0) {
            ghost += 8;
        }
        bounds.fi_frame = (GXObFrame *)playerObj->gob_xpos;
        effect.gob_node.nd_next = (NodeType *)playerObj->gob_pixc;
        savedY = playerObj->gob_ypos;
        savedFlags = playerObj->gob_flags;
        savedYScale = playerObj->gob_yScale;
        savedAngle = playerObj->gob_angle;
        savedXScale = playerObj->gob_xScale;
        savedIndex = playerObj->gob_currentFrameIndex;
        savedGroup = playerObj->gob_currentFrameGroup;
        i = 0;
        SND_VoicePlay(0x4c);
        if (0 < nGhosts) {
            ghostPixc = auGhostPixc;
            do {
                playerObj->gob_xpos = aiGhostX[ghost];
                playerObj->gob_ypos = aiGhostY[ghost];
                playerObj->gob_pixc = *ghostPixc;
                playerObj->gob_angle = aiGhostAngle[ghost];
                playerObj->gob_objectLoadData = apGhostLoadData[ghost];
                if (bGhostsKeepPose != 0) {
                    playerObj->gob_flags = aeGhostFlags[ghost];
                    playerObj->gob_currentFrameIndex = aiGhostFrameIndex[ghost];
                    playerObj->gob_currentFrameGroup = aiGhostFrameGroup[ghost];
                }
                ghost++;
                if (ghost == 8) {
                    ghost = 0;
                }
                ghostPixc++;
                i++;
                GOB_DisplayObjectScaleAndRotate(playerObj);
            } while (i < nGhosts);
        }
        playerObj->gob_xpos = (int)bounds.fi_frame;
        playerObj->gob_ypos = savedY;
        playerObj->gob_flags = savedFlags;
        playerObj->gob_pixc = (uint)effect.gob_node.nd_next;
        playerObj->gob_angle = savedAngle;
        playerObj->gob_xScale = savedXScale;
        playerObj->gob_yScale = savedYScale;
        playerObj->gob_currentFrameIndex = savedIndex;
        playerObj->gob_currentFrameGroup = savedGroup;
        playerObj->gob_objectLoadData = savedLoadData;
        newGhost = iNextGhost;
        /* Save the current position for the ghosts, moved one pixel in a circle */
        nGhostTimer--;
        if (nGhostTimer < 1) {
            nGhostTimer = nGhostInterval;
            shiftY = aiCircleOffsets[(uTimer & 0xe) + 1];
            aiGhostX[iNextGhost] = (int)&(bounds.fi_frame)->gxfrm_left + aiCircleOffsets[uTimer & 0xe];
            aiGhostY[newGhost] = shiftY + savedY;
            aeGhostFlags[newGhost] = savedFlags;
            aiGhostFrameIndex[newGhost] = savedIndex;
            aiGhostFrameGroup[newGhost] = savedGroup;
            iNextGhost++;
            aiGhostAngle[newGhost] = savedAngle;
            aiGhostXScale[newGhost] = savedXScale;
            aiGhostYScale[newGhost] = savedYScale;
            apGhostLoadData[newGhost] = savedLoadData;
            if (iNextGhost == 8) {
                iNextGhost = 0;
            }
            if (nGhosts < 8) {
                nGhosts++;
            }
        }
        /* Time left. In the last 3 seconds one ghost disappears every 10 ticks. Runs on while the game is
           frozen */
        nSpeedPowerUpTicks--;
        if (nSpeedPowerUpTicks < 0) {
            bSpeedPowerUp = 0;
        }
        else if ((nSpeedPowerUpTicks < 0x5a) && (nGhosts = nSpeedPowerUpTicks / 10, 7 < nGhosts)) {
            nGhosts = 8;
        }
    }
    if (bDrawPlain) {
        GOB_DisplayObjectScaleAndRotate(playerObj);
    }
    if ((bInvincibilityPowerUp != 0) && (bPowerUpAnimPending == 0)) {
        if ((uTimer & 3) == 0) {
            GOB_MakeSoundDefault(playerObj,0x7a);
        }
        /* Invincibility swirl, the half in front (animation 35) */
        fitFront = auPlayerStateFlags[playerObj->gob_state] >> 0x1c;
        srcFront = playerObj;
        dstFront = &effect;
        for (nCopyFront = 0x81; nCopyFront != 0; nCopyFront--) {
            (dstFront->gob_node).nd_next = (srcFront->gob_node).nd_next;
            srcFront = (GXObject *)&(srcFront->gob_node).nd_prev;
            dstFront = (GXObject *)&(dstFront->gob_node).nd_prev;
        }
        effect.gob_objectLoadData = pPlayerObjectLoadData;
        effect.gob_currentFrameGroup = 0x23;
        effect.gob_currentFrameIndex = iSwirlFrame;
        effect.gob_pixc = auInvincibilityPixc[iInvincibilityPhase];
        effect.gob_plut = NULL;
        hasBoundsFront = CLD_ComputeAngleEdges(playerObj,&bounds);
        if (hasBoundsFront == 0) {
            effect.gob_xpos -= aSwirlFit[fitFront].swf_xOffset;
            effect.gob_ypos -= aSwirlFit[fitFront].swf_yOffset;
        }
        else {
            effect.gob_xpos = bounds.fi_right + bounds.fi_left >> 1;
            effect.gob_ypos = bounds.fi_bottom + bounds.fi_top >> 1;
        }
        effect.gob_xScale = (aSwirlFit[fitFront].swf_xScale >> 8) * (effect.gob_xScale >> 8);
        effect.gob_yScale = (aSwirlFit[fitFront].swf_yScale >> 8) * (effect.gob_yScale >> 8);
        if (fitFront == 1) {
            effect.gob_angle = 0;
        }
        GOB_DisplayObjectScaleAndRotate(&effect);
        if (iFreezeTime == 0) {
            /* 66 steps of 8 ticks = 17.6 seconds. Stands still while the game is frozen */
            nInvincibilityTicks--;
        }
        if (nInvincibilityTicks == 0) {
            nInvincibilityTicks = 8;
            iInvincibilityPhase++;
            if (auInvincibilityPixc[iInvincibilityPhase] == 0) {
                bInvincibilityPowerUp = 0;
            }
        }
    }
LAB_004170fb:
    if (iFreezeTime != 0) {
        if (bPowerUpAnimRunning == 0) {
            if ((playerObj->gob_flashTime != 0) && (9 < nHurtFreezeTimer)) {
                GOB_DisplayObjectScaleAndRotate(playerObj);
            }
        }
        else {
            srcSphere = playerObj;
            dstSphere = &effect;
            /* Activation sphere, front half (animation 22) */
            for (nCopySphere = 0x81; nCopySphere != 0; nCopySphere--) {
                (dstSphere->gob_node).nd_next = (srcSphere->gob_node).nd_next;
                srcSphere = (GXObject *)&(srcSphere->gob_node).nd_prev;
                dstSphere = (GXObject *)&(dstSphere->gob_node).nd_prev;
            }
            effect.gob_objectLoadData = pPlayerObjectLoadData;
            effect.gob_currentFrameGroup = 0x16;
            effect.gob_currentFrameIndex = aPowerUpAnim[iPowerUpAnimStep].pas_frame;
            effect.gob_xScale = aPowerUpAnim[iPowerUpAnimStep].pas_scale;
            effect.gob_plut = auSphereFrontPlut;
            effect.gob_pixc = uSphereFrontPixc;
            effect.gob_ypos -= (-(uint)(aiPlayerStateYOffset[playerObj->gob_state] == 0) & 0x180000);
            effect.gob_yScale = effect.gob_xScale;
            frontFrame = GOB_GetFrameNoFallback(&effect);
            if ((frontFrame != NULL) && (frontFrame->gxfrm_images != NULL)) {
                UTL_AdjustPLUT((*frontFrame->gxfrm_images)->gximg_plut,auSphereFrontPlut, aPowerUpSphereColour[iActivatingPowerUp].hsv_hue, aPowerUpSphereColour[iActivatingPowerUp].hsv_saturation, aPowerUpSphereColour[iActivatingPowerUp].hsv_value);
            }
            GOB_DisplayObjectScaleAndRotate(&effect);
            /* Next step of the animation */
            nPowerUpAnimTimer--;
            if (nPowerUpAnimTimer < 1) {
                nPowerUpAnimTimer = nPowerUpAnimStepTicks;
                iPowerUpAnimStep++;
                return;
            }
        }
    }
}

/* 0x417500
   Draw function of Gex: plays the waiting sound, draws him (with zoom if needed), counts the hurt freeze and
   draws the breath sparkles
   [OFFICIAL_ALPHA] object-type table: PC 0x45ca50[2] == alpha 0x590e4[2]
   3DO alpha (gex_alpha) address: 0x30BDC
   3DO retail (LaunchMe) address: 0x40190 */
void PlayerDraw(GXObject *obj)
{
    uint random;
    int spotFound;
    Particle *bubble;
    int speed;
    int bubbleXVel;
    int iSpot;
    int spotY;
    int spotX;
    int savedY;
    int speedMin;
    int savedXScale;
    int speedRange;
    int savedX;
    int bEndHurtFreeze;
    E_PSF stateFlags;

    if (-1 < iPlayerSoundRequest) {
        GOB_MakeSound(obj,iPlayerSoundRequest,0x80,0x60);
        iPlayerSoundRequest = -1;
    }
    if ((auPlayerStateFlags[obj->gob_state] & PSF_NOT_DRAWN_HERE) != 0) {
        return;
    }
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
        PlayerDisplay(obj);
    }
    else {
        savedX = obj->gob_xpos;
        savedY = obj->gob_ypos;
        savedXScale = obj->gob_xScale;
        spotY = obj->gob_yScale;
        ZOOM_ApplyToObjectShifted(obj);
        PlayerDisplay(obj);
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = spotY;
    }
    bEndHurtFreeze = bHurtFreeze;
    if (iFreezeTime == 1) {
        if (nHurtFreezeTimer != 0) {
            /* Short stop of the game after a hit */
            nHurtFreezeTimer--;
            if (nHurtFreezeTimer == 0) {
                bHurtFreeze = 0;
                iFreezeTime = 1 - bEndHurtFreeze;
            }
            goto LAB_004175d4;
        }
    }
    else {
LAB_004175d4:
        if (nHurtFreezeTimer == 0) goto LAB_004175f7;
        if (bPowerUpAnimRunning == 0) {
            return;
        }
    }
    if (nHurtFreezeTimer != 0) {
        return;
    }
LAB_004175f7:
    if ((((pSandLoadData != NULL) && ((obj->gob_flags2 & OB2_IN_WATER) != 0)) && ((stateFlags = auPlayerStateFlags[obj->gob_state], obj->gob_currentFrameIndex != iBubbleFrameIndex || (obj->gob_currentFrameGroup != iBubbleFrameGroup)))) && (((stateFlags & PSF_BUBBLES_RARE) == 0 || (random = UTL_ReallyRandom32(), (random & 3) == 0))))
    {
        iBubbleFrameIndex = obj->gob_currentFrameIndex;
        iSpot = 0;
        iBubbleFrameGroup = obj->gob_currentFrameGroup;
        do {
            /* In water: up to 2 bubbles at the hot spots of kind 2 when the frame changes */
            spotFound = GOB_GetHotSpot(obj,2,iSpot,&spotX,&spotY);
            if (spotFound == 0) {
                return;
            }
            if ((nPlayerBubbles < 10) && (bubble = (Particle *) GOB_AddObject(OBT_PARTICLE,obj->gob_xpos + spotX,obj->gob_ypos + spotY, pSandLoadData), bubble != NULL)) {
                bubble->gob_initFunc = PlayerBubbleInit;
                bubble->gob_drawFunc = (ObjectFunc *)BubbleDraw;
                bubble->gob_currentFrameIndex = iBubbleFrame;
                bubble->gob_pixc = uBubblePixc;
                bubble->gob_flags |= OB_INIT_ON_REMOVE;
                if ((stateFlags & PSF_BUBBLES_FAST) == 0) {
                    speedRange = nBubbleSpeedRange;
                    speedMin = nBubbleSpeedMin;
                }
                else {
                    speedRange = nBubbleSpeedRangeFast;
                    speedMin = nBubbleSpeedMinFast;
                }
                speed = UTL_ReallyRandom(speedRange + speedMin);
                bubbleXVel = speed * 0x10000;
                if ((stateFlags & PSF_BUBBLES_UP) == 0) {
                    if (bubble->gob_xpos <= obj->gob_xpos) {
                        bubbleXVel = speed * -0x10000;
                    }
                    bubble->gob_xVel = bubbleXVel;
                }
                else {
                    bubble->gob_yVel = speed * -0x10000;
                }
                GOB_MakeSoundDefault(obj,0xdc);
                GOB_PutObjectInfrontOfObject((GXObject *)bubble,obj);
                nPlayerBubbles++;
            }
            iSpot++;
        } while (iSpot < 2);
    }
}

/* 0x417780
   Init function of the player object (object type 1), run when Gex is placed in a level.
   Clears the per-life player state, then adopts obj as pPlayer and creates its four hitbox helper objects.
   A second Gex in the same level is reported and removed. */
void PlayerInit(GXObject *obj)
{
    /* Forget objects Gex was eating, holding, climbing or touching */
    pEatenObject = NULL;
    pMouthObject = NULL;
    pClimbObject = NULL;
    pSolidContact0 = NULL;
    pSolidContact1 = NULL;
    bMouthFull = 0;
    bLaunched = 0;
    bLaunchRequest = 0;
    bBouncedOffObject = 0;
    bScriptNoCrawl = 0;
    /* Reset pause, hurt, power-up and voice state */
    bGameDrawingDisabled = 0;
    bPausePressed = 0;
    bRestoreStoredPowerUp = 0;
    bPlayerOnFaceWall = 0;
    nHurtFreezeTimer = 0;
    bHurtFreeze = 0;
    nPowerUpAnimFreeze = 0;
    nRandomVoiceTimer = 0;
    bThrowOutBonusLev = 0;
    nPlayerBubbles = 0;
    bSuctionPull = 0;
    iPlayerSoundRequest = -1;
    /* Default movement values (5 and 8 px, 16.16 fixed point) read by the movement states */
    iAirMaxXVel = 0x50000;
    iRunAirMaxXVel = 0x80000;
    /* Normal level with idle anims loaded: flag cleared (with the voice situation) when Gex first lands */
    if (((bInBonusLev == 0) && (bPlayingDemo == 0)) && (pIdleAnims != NULL)) {
        bIdleAfterRezIn = 1;
    }
    if (pPlayer == NULL) {
        /* First Gex: becomes pPlayer and gets two hitbox pairs, placed on his hotspots each frame by PlayerDoit */
        pPlayer = (GXPlayer *)obj;
        GOB_SetObjectDisplayPriority(obj,4);
        pAttackHitbox0 = GOB_AddObject(OBT_PLAYER_ATTACK_BOX,0,0,pPlayerObjectLoadData);
        pAttackHitbox1 = GOB_AddObject(OBT_PLAYER_ATTACK_BOX,0,0,pPlayerObjectLoadData);
        pAltHitbox0 = GOB_AddObject(OBT_PLAYER_ALT_BOX,0,0,pPlayerObjectLoadData);
        pAltHitbox1 = GOB_AddObject(OBT_PLAYER_ALT_BOX,0,0,pPlayerObjectLoadData);
        pAttackHitbox0->gob_currentFrameGroup = 0x5c;
        pAttackHitbox1->gob_currentFrameGroup = 0x5c;
        pAltHitbox0->gob_currentFrameGroup = 0x5d;
        pAltHitbox1->gob_currentFrameGroup = 0x5d;
        return;
    }
    /* Duplicate Gex in the map: report and remove it */
    DEBUG_PrintToDebugger("ERROR: player already introed!\n");
    DEBUG_PrintToDebugger("duplicate GX at (%ld, %ld)\n",obj->gob_xpos,obj->gob_ypos);
    GOB_RemoveMapObject(obj);
}

/* 0x417920
   Unused collision handler for the hitbox helpers: their target becomes pEatenObject when edible */
void HitboxClid(GXObject *hitbox, CollideInfo *clid)
{
    if (((clid->cld_small != 0) && (pEatenObject == NULL)) && ((hitbox->gob_pgobClidWith->gob_flags & OB_EDIBLE) != 0)) {
        pEatenObject = hitbox->gob_pgobClidWith;
        PlayerHoldEatenObject(pPlayer);
    }
}

/* 0x417960
   Object type 303: empty */
void AltHitboxClid(GXObject *obj, CollideInfo *clid)
{
}

/* 0x417970
   Player collision handler (object type 1): the mouth hitbox (type 3) catches edible objects (OB_EDIBLE); in
   BounceFall the body landing on top of a solid object bounces off it (TailBounce) */
void PlayerClid(GXPlayer *player, CollideInfo *clid)
{
    GXObject *obj;
    uint value;
    GXObFrame *frame;
    GXObFrame *oldFrame;
    int top;
    int oldTop;
    E_OB objFlags;

    /* cld_small = 0: only the frame boxes overlap, no hit areas touch */
    if (clid->cld_small != 0) {
                                        /* Which of Gex's hit areas was touched: type in the low word (3 =
                                           mouth, 1 = body) */
        /* obj = the object Gex collided with */
        obj = player->gob_pgobClidWith;
        value = player->gob_phaClid->gxha_left & 0xffff;
        if (value == 3) {
            /* Mouth: catch the object if the mouth is empty and Gex can eat it (OB_EDIBLE) */
            if ((pEatenObject == NULL) && ((obj->gob_flags & OB_EDIBLE) != 0)) {
                pEatenObject = obj;
                GOB_PutObjectInfrontOfObject(obj,(GXObject *)player);
                /* Hold it at the tongue tip */
                PlayerHoldEatenObject(player);
                return;
            }
        }
        else {
            /* Body: only matters in BounceFall; object hit types 6, 7 and 8 never bounce */
            if ((((value == 1) && (value = obj->gob_phaClid->gxha_left & 0xffff, value != 6)) && (value != 7)) && ((value != 8 && (player->gob_state == PS_BounceFall)))) {
                /* Collision class of the object (gob_flags bits 8-11) */
                objFlags = obj->gob_flags;
                frame = GOB_GetFrame(obj);
                value = (objFlags & OB_CLDTYPE_MASK) >> 8;
                oldFrame = GOB_GetOldFrame(obj);
                if ((oldFrame != NULL) && (frame != NULL)) {
                    if (((value == 3) || (value == 0xb)) || (value == 10)) {
                        /* Classes 3, 10, 11: no bounce if frame flag 2 is set */
                        if ((frame->gxfrm_left & 2U) == 0) {
                            if (value == 3) {
                                /* Class 3: bounce only if the object came down through Gex's top edge this
                                   frame */
                                top = (clid->cld_g).fi_top;
                                if (oldFrame == NULL) {
                                    /* Never reached: oldFrame was checked above */
                                    oldTop = top + -0x100000;
                                }
                                else {
                                    oldTop = top;
                                    if ((oldFrame->gxfrm_left & 2U) != 0) {
                                        return;
                                    }
                                }
                                if ((top <= obj->gob_ypos) && (obj->gob_yold < oldTop)) {
                                    bBouncedOffObject = 1;
                                    player->gob_newState = PS_TailBounce;
                                    EFECT_AddWhackBetween((GXObject *)player,clid);
                                    /* Rest the object on Gex's top edge */
                                    obj->gob_platHitType = 0;
                                    obj->gob_topEdge = top;
                                    obj->gob_ypos = top;
                                    return;
                                }
                            }
                            else {
                                /* Classes 10, 11: always bounce */
                                EFECT_AddWhackBetween((GXObject *)player,clid);
                                bBouncedOffObject = 1;
                                player->gob_newState = PS_TailBounce;
                            }
                        }
                    }
                    else {
                        /* Other classes: top edge of the object, now and last frame (flipped: -bottom) */
                        objFlags = obj->gob_flags & OB_FLIPY;
                        if (objFlags == 0) {
                            top = frame->gxfrm_top;
                        }
                        else {
                            top = -frame->gxfrm_bottom;
                        }
                        if (objFlags == 0) {
                            oldTop = oldFrame->gxfrm_top;
                        }
                        else {
                            oldTop = -oldFrame->gxfrm_bottom;
                        }
                        /* Bounce only if Gex came down through that top edge this frame */
                        if ((obj->gob_ypos + (top >> 0x10) * obj->gob_yScale <= player->gob_ypos) && (player->gob_yold < obj->gob_yold + (oldTop >> 0x10) * obj->gob_yScale)) {
                            bBouncedOffObject = 1;
                            player->gob_newState = PS_TailBounce;
                            EFECT_AddWhackBetween((GXObject *)player,clid);
                            return;
                        }
                    }
                }
            }
        }
    }
}

/* 0x417B70
   Gex is hit: loses the power-up, else one health point, at the last one PlayerKill. Nothing while he flashes
   or is invincible. In a bonus level: thrown out */
void PlayerTakeHit(void)
{
    int bVoicePlayed;
    PlayerState state;

    if (bInBonusLev != 0) {
        bThrowOutBonusLev = 1;
        return;
    }
    /* Unused god mode flag: hits are ignored */
    if ((((((pPlayer != NULL) && (iHealthPoints != 0)) && (bGodMode == 0)) && ((bInvincibilityCheatEnabled == 0 && (state = pPlayer->gob_state, (auPlayerStateFlags[state] & 0xf0000000) != PSF_CAM_TUBE)))) && ((bInvincibilityPowerUp == 0 && ((pPlayer->gob_flashTime == 0 && (state != PS_RezPortal)))))) && (state != PS_RezInFromPortal)) {
        if (iBreathPowerUp < PU_EXTRA_LIFE) {
            if (iHealthPoints == 1) {
                PlayerKill();
                return;
            }
            iHealthPoints--;
        }
        else {
            iBreathPowerUp = PU_NONE;
        }
        bHurtFreeze++;
        iFreezeTime++;
        nHurtFreezeTimer = 0x14;
        bRestoreStoredPowerUp = 1;
        pPlayer->gob_flashTime = 0x5a;
        bVoicePlayed = SND_VoicePlayIfEnabled(0x55);
        if (bVoicePlayed == 0) {
            iPlayerSoundRequest = 0x76;
        }
        PlayerClearActivePowerUps(pPlayer);
    }
}

/* 0x417CA0
   Gex dies: freeze, voice, loses power-ups and the remotes he carries, then the death state */
void PlayerKill(void)
{
    int bVoicePlayed;

    if ((pPlayer != NULL) && (iHealthPoints != 0)) {
        /* freeze the scene for 20 frames (PlayerDraw counts down) and flash Gex */
        nHurtFreezeTimer = 0x14;
        if (bHurtFreeze == 0) {
            iFreezeTime++;
            bHurtFreeze = 1;
        }
        pPlayer->gob_flashTime = 0x5a;
        /* a death doesn't bring back a stored power-up (PlayerTakeHit sets this to 1) */
        bRestoreStoredPowerUp = 0;
        if (iAutoscrollSpeedX != 0) {
            abPadHeld.right = 0;
            abPadHeld.left = 0;
        }
        if (bInBonusLev == 0) {
            /* hurt voice line; grunt sound 0x76 when speech is off or busy */
            bVoicePlayed = SND_VoicePlayIfEnabled(0x55);
            if (bVoicePlayed == 0) {
                iPlayerSoundRequest = 0x76;
            }
            /* lose all power-ups and the remotes not yet banked at a level exit */
            iHealthPoints = 0;
            PlayerClearActivePowerUps(pPlayer);
            aiStoredPowerUp[0] = PU_NONE;
            aiStoredPowerUp[1] = PU_NONE;
            aiStoredPowerUp[2] = PU_NONE;
            iBreathPowerUp = PU_NONE;
            iPowerUp = PU_NONE;
            PlayerClearHeldRemotes();
            /* no life lost in level-select mode or with fixed lives */
            if ((bLevelSelectMode == 0) && (nFixedLivesCnt == 0)) {
                nLives--;
                return;
            }
        }
        else {
            /* bonus level: no death, just thrown out */
            bThrowOutBonusLev = 1;
        }
    }
}

/* 0x417D90
   Checks the pause button; also draws Gex last for states with flag 8 (in front of everything) */
void M1_CheckPauseAndDrawPlayer(void)
{
    if ((((bGameDrawingDisabled == 0) && (iCurrentLevel != LV_TALLY)) && (bInBonusLev == 0)) && (((abPadPressed.pause != '\0' && (abPadHeld.stop == '\0')) && (((auPlayerStateFlags[pPlayer->gob_state] & (PSF_DRAW_ON_TOP|PSF_NOT_DRAWN_HERE)) == 0 && (bPauseAllowed != 0)))))) {
        /* Pause: freeze the scene; M1_PauseScreen takes over in the level loop */
        bPausePressed = 1;
        abPadPressed.pause = '\0';
        bGameDrawingDisabled = 2 - (uint)(aiPlayerStateYOffset[pPlayer->gob_state] == 0);
        iFreezeTime++;
        abPadHeld.pause = '\0';
        GOB_MakeSound((GXObject *)pPlayer,0x8b,0x80,0x60);
        iPowerUp = iBreathPowerUp;
    }
    if ((auPlayerStateFlags[pPlayer->gob_state] & PSF_DRAW_ON_TOP) != 0) {
        PlayerDisplay((GXObject *)pPlayer);
    }
}

/* 0x417E70
   Fresh-life reset (PlayerInitData, M1_ResetCameraAndPlayerState): 3 health points in 3 paw containers,
   Clears script array 74, held remotes, stored and active power-ups. */
void PlayerResetHealth(void)
{
    iHealthPoints = 3;
    nPawContainers = 3;
    /* Script global array 74 (apScriptGlobals), meaning unknown */
    abBonusEntered[0] = 0;
    abBonusEntered[1] = 0;
    abBonusEntered[2] = 0;
    abBonusEntered[3] = 0;
    abBonusEntered[4] = 0;
    abBonusEntered[5] = 0;
    abBonusEntered[6] = 0;
    PlayerClearHeldRemotes();
    /* No power-ups: none stored, none active */
    aiStoredPowerUp[0] = PU_NONE;
    aiStoredPowerUp[1] = PU_NONE;
    aiStoredPowerUp[2] = PU_NONE;
    iPowerUp = PU_NONE;
    iBreathPowerUp = PU_NONE;
    PlayerClearActivePowerUps(NULL);
}

/* 0x417EE0
   New game: 3 lives, no flies, no score, no checkpoints, full health */
void PlayerInitData(void)
{
    nLives = 3;
    iFlies = 0;
    iScore = 0;
    M1_ClearReachedCheckpoints();
    PlayerResetHealth();
}
