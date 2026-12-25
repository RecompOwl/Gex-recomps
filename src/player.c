#include "gex.h"

/* 0x415BB0
   Leaves the level: to the map of its world, from a bonus level back to the level before */
void M1_ReturnToMap(void)
{
    E_LEVEL mapLevel;

    if (bInBonusLev == 0) {
        mapLevel = WORLD_MAP(LEVEL_WORLD(iCurrentLevel));
        if (mapLevel < LV_MAP_GRAVE || mapLevel > LV_MAP_KUNGFU) {
            DEBUG_Printf("ERROR: Bad map level #%d\n", mapLevel);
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
    int scriptExitType;
    int onScreen;
    int mapHeight;

    scriptExitType = iScriptExitType;
    bDrawFaceShadow = 0;
    bStandInputDone = 0;
    bWalkGroundChecked = 0;
    bLookupInputDone = 0;
    bPushInputDone = 0;
    /* Not exiting yet: take a scripted exit */
    if (iDoorIdx <= 0 && iExitDestLevel < LV_GRAVE1) {
        if (iScriptExitDoor > 0) {
            iDoorIdx = iScriptExitDoor;
            iExitDestLevel = iCurrentLevel;
        }
        if (iScriptExitLevel > LV_NONE) {
            iExitDestLevel = iScriptExitLevel;
        }
        iScriptExitType = EXIT_NONE;
        iExitRequest = scriptExitType;
    }
    /* Exit: rez out through the portal (or back to the map) */
    if (iExitRequest > EXIT_NONE) {
        switch (iExitRequest) {
        case EXIT_PORTAL:
        case EXIT_PORTAL_2:
        case EXIT_PORTAL_3:
            player->gob_newState = PS_RezPortal;
            break;
        case EXIT_TO_MAP_AT_ONCE:
            M1_ReturnToMap();
            break;
        case EXIT_LEVEL_FINISHED:
            iExitDestLevel = WORLD_MAP(LEVEL_WORLD(iCurrentLevel));
            player->gob_newState = PS_RezPortal;
        }
        iExitType = iExitRequest;
        iExitRequest = EXIT_NONE;
    }
    /* Sucked into a tube */
    if (bSuctionNear != 0 && bSuctionPull != 0 && (auPlayerStateFlags[player->gob_state] & PSF_NO_SUCTION) == 0) {
        player->gob_newState = PS_ShrinkToTube;
    }
    /* Run the state: begin handler on a state change, else its doit */
    if (player->gob_newState < PS_Stand) {
        apfnPlayerStateDoit[player->gob_state](player);
    }
    else {
        player->gob_objectLoadData = pPlayerObjectLoadData;
        apfnPlayerStateBegin[player->gob_newState](player);
        player->gob_newState = PS_None;
    }
    TILES_CheckHorizForcedScroll((GXObject *)player, NULL);
    TILES_CheckVertForcedScroll((GXObject *)player, NULL);
    /* Autoscroll: 20 px off the screen kills */
    if (iAutoscrollSpeedX != 0) {
        onScreen = player->gob_xpos - iCameraX;
        if (onScreen < GEX_POS(-20) || onScreen > GEX_POS(SCREEN_WIDTH + 20)) {
            PlayerKill();
        }
    }
    if (iAutoscrollSpeedY != 0) {
        onScreen = player->gob_ypos - iCameraY;
        if (onScreen < GEX_POS(-20) || onScreen > GEX_POS(SCREEN_HEIGHT + 20)) {
            PlayerKill();
        }
    }
    if ((player->gob_flags2 & OB2_IN_WATER) != 0 && uTimer % 128 == 0) {
        SND_VoiceAddSituation(VS_WATER);
        SND_VoicePlay(VS_WATER);
    }
    if (nPlayerPuffs != 0) {
        if (iPlayerPuffTimer == 0) {
            iPlayerPuffTimer = 3;
            nPlayerPuffs--;
            EFECT_AddPuff(player->gob_xpos, player->gob_ypos, player->gob_flags & OB_FLIPX, player->gob_angle,
                          player->gob_flags & OB_LAYER_MASK);
        }
        iPlayerPuffTimer--;
    }
    if (player->gob_xpos < 0 || pLevData->lvl_map->rmp_width <= player->gob_xpos) {
        player->gob_xpos = pLevData->lvl_map->rmp_width - 1;
    }
    mapHeight = pLevData->lvl_map->rmp_height;
    if (mapHeight <= player->gob_ypos) {
        player->gob_ypos = mapHeight - 1;
    }
}

/* 0x415E80
   Once a tick: activates a waiting power-up, runs the state functions (PlayerDoit2, twice with the speed
   power-up), then puts the attack hitboxes on the hot spots of the current picture */
void PlayerDoit(GXObject *obj)
{
    int random;
    int spotX;
    int spotY;
    E_POWERUP lastStored;

    GOB_SaveOldState(obj);
    lastStored = aiStoredPowerUp[2];
    bAltHitboxActive = 0;
    bPlayerLanded = 0;
    /* Frozen: only hitboxes and camera */
    if (iFreezeTime == 0 && nHurtFreezeTimer == 0) {
        if ((iCurrentLevel == LV_TALLY || iHealthPoints > 0) && bThrowOutBonusLev == 0) {
            if (bRestoreStoredPowerUp == 0) {
                if (iPowerUp != PU_NONE) {
                    iActivatingPowerUp = iPowerUp;
                    iBreathPowerUp = PU_NONE;
                    iPowerUp = PU_NONE;
                    bPowerUpAnimPending = 1;
                    PlayerStartPowerUpAnim();
                }
            }
            else {
                /* After a hit: the last stored breath comes back */
                bRestoreStoredPowerUp = 0;
                if (aiStoredPowerUp[0] > PU_NONE) {
                    iActivatingPowerUp = aiStoredPowerUp[0];
                    aiStoredPowerUp[0] = aiStoredPowerUp[1];
                    aiStoredPowerUp[2] = PU_NONE;
                    aiStoredPowerUp[1] = lastStored;
                    bPowerUpAnimPending = 1;
                    PlayerStartPowerUpAnim();
                }
            }
            if (bLaunchRequest != 0 && bLaunched == 0 && obj->gob_yVel >= 0) {
                /* Launched by a spring or cannon */
                bLaunched = 1;
                if (obj->gob_state < PS_TailBounce || obj->gob_state > PS_BounceRise) {
                    obj->gob_newState = PS_Launch;
                }
                else {
                    obj->gob_newState = PS_LaunchTailBounce;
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
            if (bSpeedPowerUp != 0 && (auPlayerStateFlags[obj->gob_state] & PSF_SPEED_TWICE) != 0) {
                if (GOB_GetFrameNoFallback(obj) == NULL) {
                    obj->gob_currentFrameIndex = 0;
                }
                abPadPressed.left = 0;
                abPadPressed.right = 0;
                abPadPressed.up = 0;
                abPadPressed.down = 0;
                abPadPressed.jump = 0;
                abPadPressed.tail = 0;
                abPadPressed.tongue = 0;
                abPadPressed.run = 0;
                PlayerDoit2((GXPlayer *)obj);
            }
            bLaunchRequest = 0;
        }
        else {
            /* No health left, or thrown out of a bonus level */
            M1_ReturnToMap();
        }
        iLastPlayerState = obj->gob_state;
    }
    /* Contacts of this tick are used up */
    pSolidContact0 = NULL;
    pSolidContact1 = NULL;
    pTouchedSolid = NULL;
    bSuction = 0;
    bSuctionNear = 0;
    iBounceRequest = 0;
    bPlayerOnFaceWall = (auPlayerStateFlags[obj->gob_state] & PSF_CAM_MASK) == PSF_CAM_FACE;
    if (bAltHitboxActive == 0) {
        if (pAltHitbox0->gob_pclo != NULL) {
            CLD_SetObjectCollisionType(pAltHitbox0, CLD_TYPE_OFF);
            if (pAltHitbox1->gob_pclo != NULL) {
                CLD_SetObjectCollisionType(pAltHitbox1, CLD_TYPE_OFF);
            }
        }
    }
    else {
        /* Hitboxes on the hot spots 0 and 1 of the picture */
        if (GOB_GetHotSpot(obj, HS_ATTACK, 0, &spotX, &spotY) != 0) {
            if (pAltHitbox0->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAltHitbox0, CLD_TYPE(OB_CLD_PLAYER));
            }
            pAltHitbox0->gob_xpos = obj->gob_xpos + spotX;
            pAltHitbox0->gob_ypos = obj->gob_ypos + spotY;
        }
        if (GOB_GetHotSpot(obj, HS_ATTACK, 1, &spotX, &spotY) != 0) {
            if (pAltHitbox1->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAltHitbox1, CLD_TYPE(OB_CLD_PLAYER));
            }
            pAltHitbox1->gob_xpos = obj->gob_xpos + spotX;
            pAltHitbox1->gob_ypos = obj->gob_ypos + spotY;
        }
    }
    if ((auPlayerStateFlags[obj->gob_state] & PSF_ATTACK_BOXES) == 0) {
        if (pAttackHitbox0->gob_pclo != NULL) {
            CLD_SetObjectCollisionType(pAttackHitbox0, CLD_TYPE_OFF);
            if (pAttackHitbox1->gob_pclo != NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox1, CLD_TYPE_OFF);
            }
        }
    }
    else {
        /* States that hit (PSF_ATTACK_BOXES): same for the attack hitboxes */
        if (GOB_GetHotSpot(obj, HS_ATTACK, 0, &spotX, &spotY) != 0) {
            if (pAttackHitbox0->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox0, CLD_TYPE(OB_CLD_PLAYER));
            }
            pAttackHitbox0->gob_xpos = obj->gob_xpos + spotX;
            pAttackHitbox0->gob_ypos = obj->gob_ypos + spotY;
        }
        if (GOB_GetHotSpot(obj, HS_ATTACK, 1, &spotX, &spotY) != 0) {
            if (pAttackHitbox1->gob_pclo == NULL) {
                CLD_SetObjectCollisionType(pAttackHitbox1, CLD_TYPE(OB_CLD_PLAYER));
            }
            pAttackHitbox1->gob_xpos = obj->gob_xpos + spotX;
            pAttackHitbox1->gob_ypos = obj->gob_ypos + spotY;
        }
    }
    CAM_SetupForPlayerState((GXPlayer *)obj);
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* Makes the swallowed power-up one of the 4 breaths; an old one goes on the stack */
static void PlayerStartBreath(int powerUp, int element)
{
    PlayerStorePowerUp();
    iBreathPowerUp = powerUp;
    iBreathElement = element;
    bBreathReady = 1;
    iBreathColour = 0;
    iBreathSparkPos = 0;
}

/* Activation sphere: a copy of Gex with another animation (GXA_SPHERE_BACK or GXA_SPHERE_FRONT), 24 pixels higher in
   most states */
static void PlayerDrawPowerUpSphere(GXObject *playerObj, int group, ushort *plut, uint pixc)
{
    GXObject effect;
    GXObFrame *frame;

    effect = *playerObj;
    effect.gob_objectLoadData = pPlayerObjectLoadData;
    effect.gob_currentFrameGroup = group;
    effect.gob_currentFrameIndex = aPowerUpAnim[iPowerUpAnimStep].pas_frame;
    effect.gob_xScale = aPowerUpAnim[iPowerUpAnimStep].pas_scale;
    effect.gob_yScale = effect.gob_xScale;
    effect.gob_plut = plut;
    effect.gob_pixc = pixc;
    if (aiPlayerStateYOffset[playerObj->gob_state] == 0) {
        effect.gob_ypos -= GEX_POS(24);
    }
    frame = GOB_GetFrameNoFallback(&effect);
    if (frame != NULL && frame->gxfrm_images != NULL) {
        UTL_AdjustPLUT(frame->gxfrm_images[0]->gximg_plut, plut, aPowerUpSphereColour[iActivatingPowerUp].hsv_hue,
                       aPowerUpSphereColour[iActivatingPowerUp].hsv_saturation,
                       aPowerUpSphereColour[iActivatingPowerUp].hsv_value);
    }
    GOB_DisplayObjectScaleAndRotate(&effect);
}

/* Invincibility swirl: GXA_SWIRL_BACK = half behind Gex, GXA_SWIRL_FRONT = half in front of him */
static void PlayerDrawSwirl(GXObject *playerObj, int group)
{
    GXObject effect;
    FrameInfo bounds;
    uint fit;

    /* One size for each camera mode */
    fit = (auPlayerStateFlags[playerObj->gob_state] & PSF_CAM_MASK) / PSF_CAM_DUCK;
    effect = *playerObj;
    effect.gob_objectLoadData = pPlayerObjectLoadData;
    effect.gob_currentFrameGroup = group;
    effect.gob_currentFrameIndex = iSwirlFrame;
    effect.gob_pixc = auInvincibilityPixc[iInvincibilityPhase];
    effect.gob_plut = NULL;
    if (CLD_ComputeAngleEdges(playerObj, &bounds) == 0) {
        effect.gob_xpos -= aSwirlFit[fit].swf_xOffset;
        effect.gob_ypos -= aSwirlFit[fit].swf_yOffset;
    }
    else {
        effect.gob_xpos = (bounds.fi_right + bounds.fi_left) >> 1;
        effect.gob_ypos = (bounds.fi_bottom + bounds.fi_top) >> 1;
    }
    effect.gob_xScale = FIXED_MUL(aSwirlFit[fit].swf_xScale, effect.gob_xScale);
    effect.gob_yScale = FIXED_MUL(aSwirlFit[fit].swf_yScale, effect.gob_yScale);
    if (fit == CAM_DUCK) {
        effect.gob_angle = 0;
    }
    GOB_DisplayObjectScaleAndRotate(&effect);
}

/* 0x416320
   Draws Gex with everything around him. Order: activation sphere (back half), invincibility swirl (behind),
   Gex in breath colours, jump sparkles, ghosts of the speed power-up, Gex, invincibility swirl (front),
   activation sphere (front half).
   Also switches the eaten power-up on and counts the time of speed and invincibility down, so both stand still
   while Gex is not drawn
   [OFFICIAL_RETAIL] retail tracer name; called by PlayerDraw in both builds
   3DO retail (LaunchMe) address: 0x3EA74 */
void PlayerDisplay(GXObject *playerObj)
{
    GXObFrame *frame;
    Particle *sparkle;
    GXLoadObject *origLoadData;
    ushort *plut;
    ushort *breathPlut;
    int nColours;
    ushort colour;
    uint origPixc;
    uint random;
    E_OB origFlags;
    int origX;
    int origY;
    int origAngle;
    int origXScale;
    int origYScale;
    int origGroup;
    int origIndex;
    int startSound;
    int ghost;
    int bShake;
    int bRecolour;
    int i;
    bool bDrawPlain;
    bool bAtOnce;

    bDrawPlain = true;
    bAtOnce = false;
    origLoadData = playerObj->gob_objectLoadData;
    if (iFreezeTime != 0 && bPowerUpAnimRunning != 0) {
        /* Power-up just eaten: sounds, and the kinds that work at once (extra life, health) */
        startSound = 0;
        switch (iActivatingPowerUp) {
        case PU_EXTRA_LIFE:
            if (nLives < MAX_LIVES) {
                nLives++;
            }
            bAtOnce = true;
            GOB_MakeSoundDefault(playerObj, SFX_EXTRA_LIFE);
            break;
        case PU_INVINCIBILITY:
            SND_VoicePlay(VS_INVINCIBILITY);
            startSound = SFX_POWER_UP_ANIM;
            break;
        case PU_SPEED:
            SND_VoicePlay(VS_SPEED_ANIM);
            startSound = SFX_POWER_UP_ANIM;
            break;
        case PU_ICE_BREATH:
        case PU_FIRE_BREATH:
        case PU_ELECTRIC_BREATH:
        case PU_SUPER_JUMP:
        case PU_FOURTH_BREATH:
            startSound = SFX_POWER_UP_ANIM;
            break;
        case PU_DRAGONFLY:
            break;
        case PU_EXTRA_PAW:
            /* One more health container and full health. It also turns on bBouncePowerUp, but only when the animation
               runs, and this kind skips it */
            if (nPawContainers < MAX_PAW_CONTAINERS) {
                nPawContainers++;
                iHealthPoints = nPawContainers;
            }
            bAtOnce = true;
            GOB_MakeSound(playerObj, SFX_EAT, SFX_FULL_VOLUME, 96);
            break;
        case PU_FULL_HEALTH:
            iHealthPoints = nPawContainers;
            bAtOnce = true;
            GOB_MakeSound(playerObj, SFX_FULL_HEALTH, SFX_FULL_VOLUME, 96);
            break;
        default:
            GOB_MakeSound(playerObj, SFX_EAT, SFX_FULL_VOLUME, 96);
            if (iHealthPoints < nPawContainers) {
                iHealthPoints++;
            }
            bAtOnce = true;
        }
        if (startSound != 0 && iPowerUpAnimStep == 0) {
            GOB_MakeSound(playerObj, startSound, SFX_FULL_VOLUME, 96);
        }
        if (aPowerUpAnim[iPowerUpAnimStep].pas_frame < 0 || bAtOnce) {
            /* Animation over: the game goes on */
            iFreezeTime -= nPowerUpAnimFreeze;
            nPowerUpAnimFreeze = 0;
            bPowerUpAnimRunning = 0;
            switch (iActivatingPowerUp) {
            case PU_INVINCIBILITY:
                SND_VoicePlay(VS_INVINCIBILITY_ANIM_OVER);
                break;
            case PU_ICE_BREATH:
                SND_VoicePlay(VS_ICE_BREATH);
                SND_VoiceAddSituation(VS_FROZE_SOMEBODY);
                break;
            case PU_ELECTRIC_BREATH:
                SND_VoicePlay(VS_ELECTRIC_BREATH);
                break;
            case PU_SUPER_JUMP:
                GOB_MakeSoundDefault(playerObj, SFX_SUPER_JUMP);
                break;
            default:
                break;
            }
        }
        else {
            if ((aPowerUpAnim[iPowerUpAnimStep].pas_scale & 1) != 0) {
                /* Middle of the animation (largest sphere): switch the power-up on. The dragonfly (kind 3) has no case
                   here: cut, only its picture is left. In the alpha Gex could fly with it (wiki) */
                switch (iActivatingPowerUp) {
                case PU_INVINCIBILITY:
                    bInvincibilityPowerUp = 1;
                    nInvincibilityTicks = 8;
                    iInvincibilityPhase = 0;
                    break;
                case PU_SPEED:
                    bSpeedPowerUp = 1;
                    nGhosts = 0;
                    nSpeedPowerUpTicks = 20 * TICKS_PER_SECOND;
                    break;
                case PU_ICE_BREATH:
                    PlayerStartBreath(PU_ICE_BREATH, BE_ICE);
                    break;
                case PU_FIRE_BREATH:
                    PlayerStartBreath(PU_FIRE_BREATH, BE_FIRE);
                    break;
                case PU_ELECTRIC_BREATH:
                    PlayerStartBreath(PU_ELECTRIC_BREATH, BE_ELECTRIC);
                    break;
                case PU_EXTRA_PAW:
                    bBouncePowerUp = 1;
                    break;
                case PU_SUPER_JUMP:
                    bJumpPowerUp = 1;
                    nJumpSparkleTimer = 0;
                    break;
                case PU_FOURTH_BREATH:
                    PlayerStartBreath(PU_FOURTH_BREATH, BE_FOURTH);
                    break;
                default:
                    break;
                }
            }
            PlayerDrawPowerUpSphere(playerObj, GXA_SPHERE_BACK, &auSphereBackPlut[PLUT_HEADER], uSphereBackPixc);
        }
    }
    else if (iFreezeTime != 0 && nHurtFreezeTimer != 0 && nHurtFreezeTimer < 10 && playerObj->gob_flashTime != 0) {
        /* Last 9 ticks of the stop after a hit: draw the hurt pose instead of the current one */
        origAngle = playerObj->gob_angle;
        origGroup = playerObj->gob_currentFrameGroup;
        origIndex = playerObj->gob_currentFrameIndex;
        if ((auPlayerStateFlags[playerObj->gob_state] & PSF_CAM_MASK) == PSF_CAM_DUCK) {
            playerObj->gob_angle = 0;
        }
        playerObj->gob_currentFrameGroup = aiPlayerStateHurtGroup[playerObj->gob_state];
        playerObj->gob_currentFrameIndex = 0;
        playerObj->gob_objectLoadData = pPlayerObjectLoadData;
        GOB_DisplayObjectScaleAndRotate(playerObj);
        playerObj->gob_objectLoadData = origLoadData;
        playerObj->gob_angle = origAngle;
        playerObj->gob_currentFrameGroup = origGroup;
        playerObj->gob_currentFrameIndex = origIndex;
    }
    if (nHurtFreezeTimer == 0 || bPowerUpAnimRunning != 0) {
        if (iFreezeTime == 0 && playerObj->gob_flashTime != 0) {
            playerObj->gob_flashTime--;
        }
        /* Blinking after a hit */
        playerObj->gob_pixc = auFlashPixc[playerObj->gob_flashTime & 3];
        if (bDrawFaceShadow != 0) {
            /* Dark copy 4 pixels lower = shadow on the background wall */
            origX = playerObj->gob_xpos;
            origY = playerObj->gob_ypos;
            origPixc = playerObj->gob_pixc;
            playerObj->gob_ypos += GEX_POS(4);
            playerObj->gob_pixc = PIXC_SHADOW;
            GOB_DisplayObjectScaleAndRotate(playerObj);
            playerObj->gob_xpos = origX;
            playerObj->gob_ypos = origY;
            playerObj->gob_pixc = origPixc;
        }
        if (bInvincibilityPowerUp != 0 && bPowerUpAnimPending == 0) {
            iSwirlFrame++;
            if (iSwirlFrame > 2) {
                iSwirlFrame = 0;
            }
            PlayerDrawSwirl(playerObj, GXA_SWIRL_BACK);
        }
        playerObj->gob_plut = NULL;
        if (bInBonusLev == 0 && bBreathReady != 0) {
            bDrawPlain = false;
            origX = playerObj->gob_xpos;
            origY = playerObj->gob_ypos;
            origPixc = playerObj->gob_pixc;
            /* The same for all four breaths: no shaking, changed palette */
            bShake = 0;
            bRecolour = 1;
            if (bShake != 0) {
                /* Shaking effect, never used */
                if (aiCircleOffsets[iBreathSparkPos] == INT_MIN) {
                    iBreathSparkPos = 0;
                }
                playerObj->gob_xpos += aiCircleOffsets[iBreathSparkPos];
                iBreathSparkPos++;
                playerObj->gob_ypos += aiCircleOffsets[iBreathSparkPos];
                iBreathSparkPos++;
            }
            if (bRecolour == 0) {
                playerObj->gob_plut = apBreathColours[iBreathElement] + PLUT_HEADER;
            }
            else {
                breathPlut = &auBreathPlut[PLUT_HEADER];
                frame = GOB_GetFrame(playerObj);
                if (frame != NULL) {
                    if (iBreathElement != BE_ELECTRIC || playerObj->gob_currentFrameIndex >= 0) {
                        /* Colour of this tick. At the end of the list it starts again */
                        colour = apBreathColours[iBreathElement][PLUT_HEADER + iBreathColour];
                        if (colour == COLOUR_LIST_END) {
                            iBreathColour = 0;
                            colour = apBreathColours[iBreathElement][PLUT_HEADER + 1];
                        }
                        else if (colour == 0) {
                            colour = apBreathColours[iBreathElement][PLUT_HEADER + 1];
                        }
                        plut = frame->gxfrm_images[0]->gximg_plut;
                        PLUT_MarkAsNew(breathPlut, PLUT_KIND(plut));
                        nColours = PLUT_KIND(plut) == PLUT_IS_16 ? 16 : 256;
                        if (iBreathElement != BE_ELECTRIC) {
                            /* Fire, ice, fourth breath: mix every colour half and half with the current one */
                            for (i = 0; i < nColours; i++) {
                                breathPlut[i] =
                                    RGB555_HALF(plut[i]) + (RGB555_HALF(colour) | RGB555_TRANSPARENT);
                            }
                            breathPlut[0] = 0;
                        }
                        else if (nColours == 16) {
                            for (i = 0; i < 16; i++) {
                                breathPlut[i] = plut[i];
                            }
                        }
                        else {
                            /* Electric breath: 15 neighbouring palette entries get the bright colour and run through
                               the palette */
                            for (i = 0; i < 256; i++) {
                                breathPlut[i] = plut[i];
                            }
                            for (i = 1; i < 16; i++) {
                                breathPlut[iBreathSparkPos * 4 + i] = colour;
                            }
                            iBreathSparkPos = (iBreathSparkPos + 1) % 32;
                        }
                    }
                    playerObj->gob_plut = breathPlut;
                }
                iBreathColour++;
            }
            GOB_DisplayObjectScaleAndRotate(playerObj);
            playerObj->gob_xpos = origX;
            playerObj->gob_ypos = origY;
            playerObj->gob_plut = NULL;
            playerObj->gob_pixc = origPixc;
        }
        if (bJumpPowerUp != 0) {
            /* Jump power-up: a sparkle every 2-3 ticks */
            nJumpSparkleTimer--;
            if (nJumpSparkleTimer <= 0) {
                nJumpSparkleTimer = UTL_ReallyRandom(2) + 2;
                random = UTL_ReallyRandom32();
                sparkle = (Particle *)GOB_AddObject(
                    OBT_PARTICLE, playerObj->gob_xpos + ((random & 1) == 0 ? GEX_POS(4) : GEX_POS(-4)),
                    playerObj->gob_ypos, pPlayerObjectLoadData);
                if (sparkle != NULL) {
                    sparkle->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                    sparkle->gob_maxxVel = SPEED_NO_LIMIT;
                    sparkle->gob_xVel = GEX_POS(3 - UTL_ReallyRandom(6)) >> 1;
                    sparkle->gob_maxyVel = SPEED_NO_LIMIT;
                    sparkle->gob_yVel = -UTL_ReallyRandom(GEX_POS(2));
                    sparkle->gob_yAccl = GEX_POS(0.0625);
                    sparkle->gob_currentFrameGroup = GXA_JUMP_SPARKLE;
                    sparkle->prt_ticksPerFrame = 6;
                    sparkle->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                    GOB_PutObjectBehindObject((GXObject *)sparkle, playerObj);
                }
            }
            bDrawPlain = true;
        }
        if (bSpeedPowerUp != 0) {
            if (uTimer % 8 == 0) {
                GOB_MakeSoundDefault(playerObj, SFX_SPEED);
            }
            origX = playerObj->gob_xpos;
            origY = playerObj->gob_ypos;
            origFlags = playerObj->gob_flags;
            origPixc = playerObj->gob_pixc;
            origAngle = playerObj->gob_angle;
            origXScale = playerObj->gob_xScale;
            origYScale = playerObj->gob_yScale;
            origGroup = playerObj->gob_currentFrameGroup;
            origIndex = playerObj->gob_currentFrameIndex;
            SND_VoicePlay(VS_SPEED);
            /* Speed power-up: draw the last positions, oldest first */
            ghost = iNextGhost - nGhosts;
            if (ghost < 0) {
                ghost += MAX_GHOSTS;
            }
            for (i = 0; i < nGhosts; i++) {
                playerObj->gob_xpos = aiGhostX[ghost];
                playerObj->gob_ypos = aiGhostY[ghost];
                playerObj->gob_pixc = auGhostPixc[i];
                playerObj->gob_angle = aiGhostAngle[ghost];
                playerObj->gob_objectLoadData = apGhostLoadData[ghost];
                if (bGhostsKeepPose != 0) {
                    playerObj->gob_flags = aeGhostFlags[ghost];
                    playerObj->gob_currentFrameIndex = aiGhostFrameIndex[ghost];
                    playerObj->gob_currentFrameGroup = aiGhostFrameGroup[ghost];
                }
                ghost++;
                if (ghost == MAX_GHOSTS) {
                    ghost = 0;
                }
                GOB_DisplayObjectScaleAndRotate(playerObj);
            }
            playerObj->gob_xpos = origX;
            playerObj->gob_ypos = origY;
            playerObj->gob_flags = origFlags;
            playerObj->gob_pixc = origPixc;
            playerObj->gob_angle = origAngle;
            playerObj->gob_xScale = origXScale;
            playerObj->gob_yScale = origYScale;
            playerObj->gob_currentFrameGroup = origGroup;
            playerObj->gob_currentFrameIndex = origIndex;
            playerObj->gob_objectLoadData = origLoadData;
            nGhostTimer--;
            if (nGhostTimer <= 0) {
                /* Save the current position for the ghosts, moved one pixel in a circle */
                nGhostTimer = nGhostInterval;
                aiGhostX[iNextGhost] = origX + aiCircleOffsets[uTimer & 0xe];
                aiGhostY[iNextGhost] = origY + aiCircleOffsets[(uTimer & 0xe) + 1];
                aeGhostFlags[iNextGhost] = origFlags;
                aiGhostFrameIndex[iNextGhost] = origIndex;
                aiGhostFrameGroup[iNextGhost] = origGroup;
                aiGhostAngle[iNextGhost] = origAngle;
                aiGhostXScale[iNextGhost] = origXScale;
                aiGhostYScale[iNextGhost] = origYScale;
                apGhostLoadData[iNextGhost] = origLoadData;
                iNextGhost++;
                if (iNextGhost == MAX_GHOSTS) {
                    iNextGhost = 0;
                }
                if (nGhosts < MAX_GHOSTS) {
                    nGhosts++;
                }
            }
            /* Time left. In the last 3 seconds one ghost disappears every 10 ticks. Runs on while the game is frozen */
            nSpeedPowerUpTicks--;
            if (nSpeedPowerUpTicks < 0) {
                bSpeedPowerUp = 0;
            }
            else if (nSpeedPowerUpTicks < 3 * TICKS_PER_SECOND) {
                nGhosts = min(nSpeedPowerUpTicks / 10, MAX_GHOSTS);
            }
        }
        if (bDrawPlain) {
            GOB_DisplayObjectScaleAndRotate(playerObj);
        }
        if (bInvincibilityPowerUp != 0 && bPowerUpAnimPending == 0) {
            if (uTimer % 4 == 0) {
                GOB_MakeSoundDefault(playerObj, SFX_INVINCIBILITY);
            }
            PlayerDrawSwirl(playerObj, GXA_SWIRL_FRONT);
            /* 66 steps of 8 ticks = 17.6 seconds. Stands still while the game is frozen */
            if (iFreezeTime == 0) {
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
    }
    if (iFreezeTime != 0) {
        if (bPowerUpAnimRunning != 0) {
            PlayerDrawPowerUpSphere(playerObj, GXA_SPHERE_FRONT, &auSphereFrontPlut[PLUT_HEADER], uSphereFrontPixc);
            /* Next step of the animation */
            nPowerUpAnimTimer--;
            if (nPowerUpAnimTimer <= 0) {
                nPowerUpAnimTimer = nPowerUpAnimStepTicks;
                iPowerUpAnimStep++;
            }
        }
        else if (playerObj->gob_flashTime != 0 && nHurtFreezeTimer > 9) {
            GOB_DisplayObjectScaleAndRotate(playerObj);
        }
    }
}

/* In water: up to 2 bubbles at the hot spots of kind 2 when the frame changes */
static void PlayerAddBubbles(GXObject *obj)
{
    Particle *bubble;
    E_PSF stateFlags;
    int spotX;
    int spotY;
    int speed;
    int i;

    stateFlags = auPlayerStateFlags[obj->gob_state];
    if (obj->gob_currentFrameIndex == iBubbleFrameIndex && obj->gob_currentFrameGroup == iBubbleFrameGroup) {
        return;
    }
    if ((stateFlags & PSF_BUBBLES_RARE) != 0 && (UTL_ReallyRandom32() & 3) != 0) {
        return;
    }
    iBubbleFrameIndex = obj->gob_currentFrameIndex;
    iBubbleFrameGroup = obj->gob_currentFrameGroup;
    for (i = 0; i < 2; i++) {
        if (GOB_GetHotSpot(obj, HS_BUBBLES, i, &spotX, &spotY) == 0) {
            return;
        }
        if (nPlayerBubbles >= 10) {
            continue;
        }
        bubble = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos + spotX, obj->gob_ypos + spotY, pSandLoadData);
        if (bubble == NULL) {
            continue;
        }
        bubble->gob_initFunc = PlayerBubbleInit;
        bubble->gob_drawFunc = (ObjectFunc *)BubbleDraw;
        bubble->gob_currentFrameIndex = iBubbleFrame;
        bubble->gob_pixc = uBubblePixc;
        bubble->gob_flags |= OB_INIT_ON_REMOVE;
        if ((stateFlags & PSF_BUBBLES_FAST) == 0) {
            speed = GEX_POS(UTL_ReallyRandom(nBubbleSpeedRange + nBubbleSpeedMin));
        }
        else {
            speed = GEX_POS(UTL_ReallyRandom(nBubbleSpeedRangeFast + nBubbleSpeedMinFast));
        }
        if ((stateFlags & PSF_BUBBLES_UP) != 0) {
            bubble->gob_yVel = -speed;
        }
        else {
            /* Away from him */
            bubble->gob_xVel = bubble->gob_xpos > obj->gob_xpos ? speed : -speed;
        }
        GOB_MakeSoundDefault(obj, SFX_BUBBLE);
        GOB_PutObjectInfrontOfObject((GXObject *)bubble, obj);
        nPlayerBubbles++;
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
    int savedX;
    int savedY;
    int savedXScale;
    int savedYScale;

    if (iPlayerSoundRequest >= 0) {
        GOB_MakeSound(obj, iPlayerSoundRequest, SFX_FULL_VOLUME, 96);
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
        savedYScale = obj->gob_yScale;
        ZOOM_ApplyToObjectShifted(obj);
        PlayerDisplay(obj);
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = savedYScale;
    }
    if (iFreezeTime == 1 && nHurtFreezeTimer != 0) {
        /* Short stop of the game after a hit */
        nHurtFreezeTimer--;
        if (nHurtFreezeTimer == 0) {
            iFreezeTime -= bHurtFreeze;
            bHurtFreeze = 0;
        }
    }
    if (nHurtFreezeTimer == 0 && pSandLoadData != NULL && (obj->gob_flags2 & OB2_IN_WATER) != 0) {
        PlayerAddBubbles(obj);
    }
}

/* 0x417780
   Init function of the player object (object type 1), run when Gex is placed in a level.
   Clears the per-life player state, then adopts obj as pPlayer and creates its four hitbox helper objects.
   A second Gex in the same level is reported and removed. */
void PlayerInit(GXObject *obj, int bRemoved)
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
    iAirMaxXVel = GEX_POS(5);
    iRunAirMaxXVel = GEX_POS(8);
    /* Normal level with idle anims loaded: flag cleared (with the voice situation) when Gex first lands */
    if (bInBonusLev == 0 && bPlayingDemo == 0 && pIdleAnims != NULL) {
        bIdleAfterRezIn = 1;
    }
    if (pPlayer == NULL) {
        /* First Gex: becomes pPlayer and gets two hitbox pairs, placed on his hotspots each frame by PlayerDoit */
        pPlayer = (GXPlayer *)obj;
        GOB_SetObjectDisplayPriority(obj, 4);
        pAttackHitbox0 = GOB_AddObject(OBT_PLAYER_ATTACK_BOX, 0, 0, pPlayerObjectLoadData);
        pAttackHitbox1 = GOB_AddObject(OBT_PLAYER_ATTACK_BOX, 0, 0, pPlayerObjectLoadData);
        pAltHitbox0 = GOB_AddObject(OBT_PLAYER_ALT_BOX, 0, 0, pPlayerObjectLoadData);
        pAltHitbox1 = GOB_AddObject(OBT_PLAYER_ALT_BOX, 0, 0, pPlayerObjectLoadData);
        pAttackHitbox0->gob_currentFrameGroup = GXA_ATTACK_BOX;
        pAttackHitbox1->gob_currentFrameGroup = GXA_ATTACK_BOX;
        pAltHitbox0->gob_currentFrameGroup = GXA_ALT_BOX;
        pAltHitbox1->gob_currentFrameGroup = GXA_ALT_BOX;
        return;
    }
    /* Duplicate Gex in the map: report and remove it */
    DEBUG_Printf("ERROR: player already introed!\n");
    DEBUG_Printf("duplicate GX at (%d, %d)\n", obj->gob_xpos, obj->gob_ypos);
    GOB_RemoveMapObject(obj);
}

/* 0x417920
   Unused collision handler for the hitbox helpers: their target becomes pEatenObject when edible */
void HitboxClid(GXObject *hitbox, CollideInfo *clid)
{
    if (clid->cld_small != 0 && pEatenObject == NULL && (hitbox->gob_pgobClidWith->gob_flags & OB_EDIBLE) != 0) {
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
    uint ownArea;
    uint otherArea;
    E_OB type;
    GXObFrame *frame;
    GXObFrame *oldFrame;
    int top;
    int oldTop;

    /* cld_small = 0: only the frame boxes overlap, no hit areas touch */
    if (clid->cld_small != 0) {
        /* obj = the object Gex collided with. Which of Gex's hit areas was touched? */
        obj = player->gob_pgobClidWith;
        ownArea = HIT_AREA_TYPE(player->gob_phaClid);
        if (ownArea == HA_MOUTH) {
            /* Mouth: catch the object if the mouth is empty and Gex can eat it (OB_EDIBLE) */
            if (pEatenObject == NULL && (obj->gob_flags & OB_EDIBLE) != 0) {
                pEatenObject = obj;
                GOB_PutObjectInfrontOfObject(obj, (GXObject *)player);
                /* Hold it at the tongue tip */
                PlayerHoldEatenObject(player);
            }
        }
        else if (ownArea == HA_ATTACK && player->gob_state == PS_BounceFall) {
            /* The tail: only matters in BounceFall */
            otherArea = HIT_AREA_TYPE(obj->gob_phaClid);
            if (otherArea != HA_VULNERABLE_NO_BOUNCE && otherArea != HA_ATTACK_NO_BOUNCE &&
                otherArea != HA_BODY_NO_BOUNCE) {
                type = obj->gob_flags & OB_CLDTYPE_MASK;
                frame = GOB_GetFrame(obj);
                oldFrame = GOB_GetOldFrame(obj);
                if (oldFrame != NULL && frame != NULL) {
                    if (type == OB_CLD_PLATFORM || type == OB_CLD_OBJECT_PLAT || type == OB_CLD_OBJECT) {
                        if ((frame->gxfrm_left & FRM_HAS_CONTOUR) == 0) {
                            if (type == OB_CLD_PLATFORM) {
                                /* Platform: bounce only if the object came down through Gex's top edge this
                                   frame */
                                top = clid->cld_g.fi_top;
                                if (oldFrame == NULL) {
                                    /* Never reached: oldFrame was checked above */
                                    oldTop = top - GEX_POS(16);
                                }
                                else {
                                    oldTop = top;
                                    if ((oldFrame->gxfrm_left & FRM_HAS_CONTOUR) != 0) {
                                        return;
                                    }
                                }
                                if (top <= obj->gob_ypos && obj->gob_yold < oldTop) {
                                    bBouncedOffObject = 1;
                                    player->gob_newState = PS_TailBounce;
                                    EFECT_AddWhackBetween((GXObject *)player, clid);
                                    /* Rest the object on Gex's top edge */
                                    obj->gob_platHitType = PHT_ON_TOP;
                                    obj->gob_topEdge = top;
                                    obj->gob_ypos = top;
                                }
                            }
                            else {
                                /* Script objects: always bounce */
                                EFECT_AddWhackBetween((GXObject *)player, clid);
                                bBouncedOffObject = 1;
                                player->gob_newState = PS_TailBounce;
                            }
                        }
                    }
                    else {
                        /* Others: top edge of the object, now and last frame (flipped: -bottom) */
                        if ((obj->gob_flags & OB_FLIPY) == 0) {
                            top = frame->gxfrm_top;
                            oldTop = oldFrame->gxfrm_top;
                        }
                        else {
                            top = -frame->gxfrm_bottom;
                            oldTop = -oldFrame->gxfrm_bottom;
                        }
                        /* Bounce only if Gex came down through that top edge this frame */
                        if (obj->gob_ypos + GEX_POS_PIXEL(top) * obj->gob_yScale <= player->gob_ypos &&
                            player->gob_yold < obj->gob_yold + GEX_POS_PIXEL(oldTop) * obj->gob_yScale) {
                            bBouncedOffObject = 1;
                            player->gob_newState = PS_TailBounce;
                            EFECT_AddWhackBetween((GXObject *)player, clid);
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
    PlayerState state;

    if (bInBonusLev != 0) {
        bThrowOutBonusLev = 1;
        return;
    }
    /* Unused god mode flag: hits are ignored */
    if (pPlayer != NULL && iHealthPoints != 0 && bGodMode == 0 && bInvincibilityCheatEnabled == 0) {
        state = pPlayer->gob_state;
        if ((auPlayerStateFlags[state] & PSF_CAM_MASK) != PSF_CAM_TUBE && bInvincibilityPowerUp == 0 &&
            pPlayer->gob_flashTime == 0 && state != PS_RezPortal && state != PS_RezInFromPortal) {
            if (iBreathPowerUp <= PU_NONE) {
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
            nHurtFreezeTimer = HURT_FREEZE_TICKS;
            bRestoreStoredPowerUp = 1;
            pPlayer->gob_flashTime = 3 * TICKS_PER_SECOND;
            if (SND_VoicePlayIfEnabled(VS_HURT) == 0) {
                iPlayerSoundRequest = SFX_HURT;
            }
            PlayerClearActivePowerUps(pPlayer);
        }
    }
}

/* 0x417CA0
   Gex dies: freeze, voice, loses power-ups and the remotes he carries, then the death state */
void PlayerKill(void)
{
    if (pPlayer != NULL && iHealthPoints != 0) {
        /* freeze the scene (PlayerDraw counts down) and flash Gex */
        nHurtFreezeTimer = HURT_FREEZE_TICKS;
        if (bHurtFreeze == 0) {
            iFreezeTime++;
            bHurtFreeze = 1;
        }
        pPlayer->gob_flashTime = 3 * TICKS_PER_SECOND;
        /* a death doesn't bring back a stored power-up (PlayerTakeHit sets this to 1) */
        bRestoreStoredPowerUp = 0;
        if (iAutoscrollSpeedX != 0) {
            abPadHeld.right = 0;
            abPadHeld.left = 0;
        }
        if (bInBonusLev == 0) {
            /* hurt voice line; grunt when speech is off or busy */
            if (SND_VoicePlayIfEnabled(VS_HURT) == 0) {
                iPlayerSoundRequest = SFX_HURT;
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
            if (bLevelSelectMode == 0 && nFixedLivesCnt == 0) {
                nLives--;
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
    if (bGameDrawingDisabled == 0 && iCurrentLevel != LV_TALLY && bInBonusLev == 0 && abPadPressed.pause != 0 &&
        abPadHeld.stop == 0 && (auPlayerStateFlags[pPlayer->gob_state] & (PSF_DRAW_ON_TOP | PSF_NOT_DRAWN_HERE)) == 0 &&
        bPauseAllowed != 0) {
        /* Pause: freeze the scene; M1_PauseScreen takes over in the level loop */
        bPausePressed = 1;
        abPadPressed.pause = 0;
        bGameDrawingDisabled = 2 - (uint)(aiPlayerStateYOffset[pPlayer->gob_state] == 0);
        iFreezeTime++;
        abPadHeld.pause = 0;
        GOB_MakeSound((GXObject *)pPlayer, SFX_PAUSE, SFX_FULL_VOLUME, 96);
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
