#include "gex.h"

/* 0x3BDCC
   Lookup: holds the look-up pose while up is held; tail TailSlash, jump StandJumpStart, tongue TongueUp */
void PlayerLookup(GXPlayer *player)
{
    /* Pad read once a frame (PlayerDoit2 may run twice) */
    if (bLookupInputDone == 0) {
        bLookupInputDone = 1;
        if (abPadHeld.up == 0) {
            InitPlayerStand(player);
            return;
        }
        if (abPadPressed.tail != 0) {
            InitPlayerTailSlash(player);
            return;
        }
        if (abPadPressed.jump != 0) {
            InitPlayerStandJumpStart(player);
            return;
        }
        if (abPadPressed.tongue != 0) {
            InitPlayerTongueUp(player);
            return;
        }
        if (PlayerFollowGround(pLevData, player) == 0) {
            InitPlayerFall(player);
            return;
        }
    }
    /* Hold the last frame after 3 ticks */
    if (player->gob_work0 == 3) {
        player->gob_currentFrameIndex = 1;
    }
    else {
        player->gob_work0++;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
}

/* 0x3BEF0
   Begin of Lookup: look-up animation, x motion stopped */
void InitPlayerLookup(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_Lookup;
    player->gob_currentFrameGroup = GXA_LOOK_UP;
    player->gob_xAccl = 0;
    PlayerLookup(player);
}

/* 0x3BF4C
   TongueUp: upward tongue: stops early when the tip hits a solid ceiling; 10 frames then Lookup or
   Swallow */
void PlayerTongueUp(GXPlayer *player)
{
    FrameInfo fi;
    bool bStop;

    if ((abPadPressed.jump != 0 || abPadPressed.tail != 0) && abPadPressed.tongue == 0) {
        PlayerClearMouthFull();
        if (pEatenObject != NULL) {
            InitPlayerSwallow(player);
        }
        else if (abPadPressed.jump == 0) {
            InitPlayerTailSlash(player);
        }
        else {
            InitPlayerStandJumpStart(player);
        }
        return;
    }
    /* Tongue tip inside a solid tile: stop */
    bStop = CLD_ComputeAngleEdges((GXObject *)player, &fi) != 0 &&
            (M1_IsInsideSolidAt(player->gob_xpos - GEX_POS(12), fi.fi_top) != 0 ||
             M1_IsInsideSolidAt(player->gob_xpos + GEX_POS(12), fi.fi_top) != 0);
    if (!bStop) {
        player->gob_work0++;
        if (player->gob_work0 > 0) {
            player->gob_work0 = 0;
            player->gob_currentFrameIndex++;
            if (player->gob_currentFrameIndex > 10) {
                bStop = true;
            }
            else {
                PlayerBreatheOrSpit(player);
            }
        }
    }
    if (bStop) {
        PlayerClearMouthFull();
        if (pEatenObject == NULL) {
            InitPlayerLookup(player);
        }
        else {
            InitPlayerSwallow(player);
        }
        return;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
    PlayerHoldEatenObject(player);
    if (PlayerFollowGround(pLevData, player) == 0) {
        PlayerClearMouthFull();
        if (pEatenObject != NULL) {
            InitPlayerSwallow(player);
        }
        InitPlayerFall(player);
    }
}

/* 0x3C12C
   Begin of TongueUp: tongue straight up */
void InitPlayerTongueUp(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_TongueUp;
    player->gob_currentFrameGroup = GXA_LOOK_UP;
    player->gob_currentFrameIndex = 2;
    player->gob_work0 = 0;
    if (abPadPressed.tongue == 0 && pMouthObject == NULL) {
        /* work1 is not read in this state */
        player->gob_work1 = 0;
    }
    else {
        player->gob_work1 = 1;
    }
    player->gob_work2 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    PlayerTongueUp(player);
}

/* 0x3C1C0
   DuckTongueLash: crouched tongue: breath or spit on the way, eaten object -> DuckSwallow; tail
   DuckSpin, jump with room above */
void PlayerDuckTongueLash(GXPlayer *player)
{
    int value;

    value = PlayerHasLowCeiling(player);
    /* Ground is gone: swallow or fall */
    if (PlayerFollowGround(pLevData, player) == 0) {
        PlayerClearMouthFull();
        if (pEatenObject == NULL) {
            InitPlayerFall(player);
            return;
        }
        InitPlayerDuckSwallow(player);
        return;
    }
    /* Jump (not under a low ceiling) or tail stops it early */
    if (((value == 0 && abPadPressed.jump != 0) || abPadPressed.tail != 0) && abPadPressed.tongue == 0) {
        PlayerClearMouthFull();
        if (pEatenObject != NULL) {
            InitPlayerDuckSwallow(player);
            return;
        }
        if (abPadPressed.jump == 0) {
            InitPlayerDuckSpin(player);
            return;
        }
        InitPlayerStandJumpStart(player);
        return;
    }
    player->gob_work0++;
    if (player->gob_work0 > 0) {
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        /* Tongue is back: swallow what is on it */
        if (player->gob_currentFrameIndex > 7) {
            PlayerClearMouthFull();
            if (pEatenObject == NULL) {
                InitPlayerDuck(player);
                return;
            }
            InitPlayerDuckSwallow(player);
            return;
        }
        /* The breath comes at one of these frames */
        PlayerBreatheOrSpit(player);
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
    PlayerHoldEatenObject(player);
}

/* 0x3C35C
   Begin of DuckTongueLash: crouched tongue attack */
void InitPlayerDuckTongueLash(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_DuckTongueLash;
    player->gob_currentFrameGroup = GXA_DUCK_TONGUE;
    PlayerDuckTongueLash(player);
}

/* 0x3C3C0
   DuckSwallow: crouched swallow, 4 frames; then starts a pending power-up animation and returns to Duck */
void PlayerDuckSwallow(GXPlayer *player)
{
    int value;

    value = PlayerHasLowCeiling(player);
    if (PlayerFollowGround(pLevData, player) == 0) {
        PlayerStartPowerUpAnim();
        InitPlayerFall(player);
        return;
    }
    if (((value == 0 && abPadPressed.jump != 0) || abPadPressed.tail != 0) && abPadPressed.tongue == 0) {
        PlayerStartPowerUpAnim();
        if (abPadPressed.jump == 0) {
            InitPlayerDuckSpin(player);
            return;
        }
        InitPlayerStandJumpStart(player);
        return;
    }
    player->gob_work0++;
    if (player->gob_work0 > 2) {
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex > 3) {
            PlayerStartPowerUpAnim();
            InitPlayerDuck(player);
            return;
        }
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
}

/* 0x3C4F8
   Begin of DuckSwallow: crouched swallow: PlayerSwallowEatenObject */
void InitPlayerDuckSwallow(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_DuckSwallow;
    player->gob_currentFrameGroup = GXA_DUCK_SWALLOW;
    player->gob_xAccl = 0;
    PlayerSwallowEatenObject();
    PlayerDuckSwallow(player);
}

/* 0x3C55C
   DuckSpin: spin wind-up (half-speed frames), tail hitboxes on, breaks tiles; then DuckSpinAround */
void PlayerDuckSpin(GXPlayer *player)
{
    int value;

    value = PlayerHasLowCeiling(player);
    if (PlayerFollowGround(pLevData, player) == 0) {
        InitPlayerFall(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerDuckTongueLash(player);
        return;
    }
    if (value == 0 && abPadPressed.jump != 0 && abPadPressed.tail == 0) {
        InitPlayerStandJumpStart(player);
        return;
    }
    bAltHitboxActive = 1;
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex > 1) {
            InitPlayerDuckSpinAround(player);
            return;
        }
        PlayerBreakTilesAtHotspots(player);
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
}

/* 0x3C69C
   Begin of DuckSpin: crouched tail spin wind-up */
void InitPlayerDuckSpin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_work0 = 0;
    player->gob_work1 = 0;
    /* work3 = tail pressed again */
    player->gob_work3 = 0;
    player->gob_currentFrameIndex = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_DuckSpin;
    player->gob_currentFrameGroup = GXA_DUCK_SPIN;
    player->gob_xAccl = 0;
    PlayerDuckSpin(player);
}

/* 0x3C708
   DuckSpinAround: crouched spin: loops frames 3-8 while tail is held again, breaking tiles; then
   DuckUnspin */
void PlayerDuckSpinAround(GXPlayer *player)
{
    int value;

    value = PlayerHasLowCeiling(player);
    if (PlayerFollowGround(pLevData, player) == 0) {
        InitPlayerFall(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        player->gob_angle = 0;
        InitPlayerDuckTongueLash(player);
        return;
    }
    if (value == 0 && abPadPressed.jump != 0 && abPadPressed.tail == 0) {
        player->gob_angle = 0;
        InitPlayerStandJumpStart(player);
        return;
    }
    bAltHitboxActive = 1;
    /* Tail released once: a new press keeps spinning */
    if (abPadHeld.tail == 0) {
        player->gob_work3 = 1;
    }
    player->gob_work0 += FIXED(1);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex < 9) {
            PlayerBreakTilesAtHotspots(player);
        }
        else {
            if (abPadHeld.tail == 0 || player->gob_work3 == 0) {
                player->gob_angle = 0;
                InitPlayerDuckUnspin(player);
                return;
            }
            player->gob_currentFrameIndex = 3;
            player->gob_work3 = 0;
            iPlayerSoundRequest = SFX_TAIL_SPIN;
        }
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
}

/* 0x3C8B0
   Begin of DuckSpinAround: crouched spin, sprite turned 90 degrees, SFX_TAIL_SPIN */
void InitPlayerDuckSpinAround(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_DuckSpinAround;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = GXA_SIDE_SPIN;
    player->gob_currentFrameIndex = 3;
    player->gob_angle = (player->gob_flags & OB_FLIPX) == 0 ? GEX_ANGLE(270) : GEX_ANGLE(90);
    iPlayerSoundRequest = SFX_TAIL_SPIN;
    PlayerDuckSpinAround(player);
}

/* 0x3C924
   DuckUnspin: spin wind-down to frame 5, then Duck */
void PlayerDuckUnspin(GXPlayer *player)
{
    int value;

    value = PlayerHasLowCeiling(player);
    if (PlayerFollowGround(pLevData, player) == 0) {
        InitPlayerFall(player);
        return;
    }
    if (abPadPressed.tongue != 0 && abPadPressed.tail == 0) {
        InitPlayerDuckTongueLash(player);
        return;
    }
    if (value == 0 && abPadPressed.jump != 0 && abPadPressed.tail == 0) {
        InitPlayerStandJumpStart(player);
        return;
    }
    bAltHitboxActive = 1;
    PlayerBreakTilesAtHotspots(player);
    player->gob_work0 += FIXED(0.5);
    if (player->gob_work0 >= FIXED(1)) {
        player->gob_work0 -= FIXED(1);
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex > 5) {
            InitPlayerDuck(player);
            return;
        }
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData, player);
}

/* 0x3CA5C
   Begin of DuckUnspin: end of the crouched spin */
void InitPlayerDuckUnspin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_DuckUnspin;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = GXA_DUCK_SPIN;
    player->gob_currentFrameIndex = 2;
    PlayerDuckUnspin(player);
}

/* 0x3CAA8
   FaceSwallow: face-wall swallow, 4 frames, then FaceStick; tail goes to DuckSpin (not FaceSpin) */
void PlayerFaceSwallow(GXPlayer *player)
{
    if ((abPadPressed.tail != 0 || abPadPressed.jump != 0) && abPadPressed.tongue == 0) {
        PlayerStartPowerUpAnim();
        if (abPadPressed.jump == 0) {
            InitPlayerDuckSpin(player);
            return;
        }
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    PlayerFollowFacePlatform(player);
    player->gob_work0++;
    if (player->gob_work0 > 2) {
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex > 3) {
            PlayerStartPowerUpAnim();
            InitPlayerFaceStick(player);
        }
    }
}

/* 0x3CB8C
   Begin of FaceSwallow: swallow on a face wall: PlayerSwallowEatenObject */
void InitPlayerFaceSwallow(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_FaceSwallow;
    player->gob_currentFrameGroup = GXA_FACE_SWALLOW;
    PlayerSwallowEatenObject();
    PlayerFaceSwallow(player);
}

/* 0x3CBE0
   SideSwallow: wall swallow, 4 frames, then the pending power-up animation and SideCrawl */
void PlayerSideSwallow(GXPlayer *player)
{
    if ((abPadPressed.tail != 0 || abPadPressed.jump != 0) && abPadPressed.tongue == 0) {
        PlayerStartPowerUpAnim();
        if (abPadPressed.jump == 0) {
            InitPlayerSideSpin(player);
            return;
        }
        InitPlayerSideJump(player);
        return;
    }
    PlayerRecordCrushSide(player);
    PlayerFollowClimbObject(player);
    player->gob_work0++;
    if (player->gob_work0 > 2) {
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
        if (player->gob_currentFrameIndex > 3) {
            PlayerStartPowerUpAnim();
            InitPlayerSideCrawl(player);
        }
    }
}

/* 0x3CCD4
   Begin of SideSwallow: swallow on a wall */
void InitPlayerSideSwallow(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_SideSwallow;
    player->gob_currentFrameGroup = GXA_SIDE_SWALLOW;
    if (pEatenObject != NULL) {
        PlayerSwallowEatenObject();
    }
    PlayerSideSwallow(player);
}

/* 0x3CD38
   RezPortal: the whole picture grows around the portal (aRezPortalScale); then the bonus exit records the remotes,
   others set the game mode and iCurrentLevel and end the level */
void PlayerRezPortal(GXPlayer *player)
{
    int scale;
    int i;

    player->gob_work2 += FIXED_THIRD;
    /* Next frame every 3 ticks */
    if (player->gob_work2 >= FIXED(1)) {
        player->gob_work2 -= FIXED(1);
        player->gob_currentFrameIndex++;
    }
    scale = aRezPortalScale[player->gob_work0];
    if (scale != 0) {
        player->gob_work0++;
        iPortalXScale = scale;
        iPortalYScale = scale;
        iPortalOffsetX += player->gob_work4;
        iPortalOffsetY += player->gob_work5;
        return;
    }
    if (iExitType == EXIT_LEVEL_FINISHED) {
        /* The held remotes now count */
        iGameMode = GM_TALLY;
        for (i = 0; i < MAX_HELD_REMOTES; i++) {
            if (REMOTE_KIND(auHeldRemotes[i]) <= RK_LAST) {
                abLevelRemotes[iCurrentLevel] |= abRemoteBit[REMOTE_KIND(auHeldRemotes[i])];
            }
        }
        /* All remotes of this level taken */
        if (LEVEL_REMOTES_TAKEN(abLevelRemotes[iCurrentLevel]) == LEVEL_REMOTES_EXIST(abLevelRemotes[iCurrentLevel])) {
            abLevelProgress[iCurrentLevel] |= LVP_FINISHED;
        }
    }
    else if ((aLevelInfo[iExitDestLevel].flags & LVF_BONUS) == 0) {
        if (iExitDestLevel == LV_SECRET6) {
            /* The hidden Breakout game */
            iGameMode = GM_END;
            iAppState = APP_BREAKOUT;
        }
        else {
            if (iExitDestLevel == LV_BONUS_6) {
                /* The original sets iAppState to APP_SHOOTER here, and its main loop starts another program. That game
                   is not in this port, so he stays in the level */
                iExitDestLevel = iCurrentLevel;
            }
            iGameMode = GM_CHANGE_LEVEL;
        }
    }
    else {
        iGameMode = GM_LOAD_SCENE;
    }
    iCurrentLevel = iExitDestLevel;
    eExitTransition = ET_NONE;
}

/* 0x3CFA8
   Begin of RezPortal: level exit: rez out through the portal (sound SFX_REZ_OUT, fade) */
void InitPlayerRezPortal(GXPlayer *player)
{
    PlayerBeginState(player);
    /* work1 = state before; work0 = step in aRezPortalScale, work2 = its clock; work4/5 = movement of the
       portal */
    player->gob_work1 = player->gob_state;
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_work2 = 0;
    player->gob_work4 = 0;
    player->gob_state = PS_RezPortal;
    player->gob_currentFrameGroup = GXA_LONG_FALL;
    player->gob_work5 = 0;
    bBackgroundStatic = 1;
    bPortalEffect = 1;
    /* The portal stays where it is on the screen */
    iPortalScreenX = iDoorPosX - iCameraX;
    iPortalScreenY = iDoorPosY - iCameraY;
    iPortalOffsetX = 0;
    iPortalOffsetY = 0;
    iPortalAngle = 0;
    /* To black, or to light blue when he only goes to another level of this world */
    if ((aLevelInfo[iExitDestLevel].flags & LVF_BONUS) != 0 || iExitType == EXIT_LEVEL_FINISHED) {
        PAL_StartFade(10, FADE_TO_BLACK);
    }
    else {
        PAL_StartFade(10, 127, 127, 123, 123, 255, 255);
    }
    GOB_MakeSound((GXObject *)player, SFX_REZ_OUT, SFX_FULL_VOLUME, 96);
    PlayerRezPortal(player);
}

/* 0x3D158
   RezInFromPortal: the picture shrinks to normal (every other entry of aRezInPortalScale, 7 frames), then Falling */
void PlayerRezInFromPortal(GXPlayer *player)
{
    player->gob_work0--;
    if (player->gob_work0 < 0) {
        bPortalEffect = 0;
        InitPlayerFalling(player);
        return;
    }
    iPortalXScale = aRezInPortalScale[player->gob_work0];
    iPortalYScale = iPortalXScale;
    player->gob_work0--;
    iPortalOffsetX += player->gob_work4;
    iPortalOffsetY += player->gob_work5;
    /* Next frame every 3 ticks */
    player->gob_work1 += FIXED_THIRD;
    if (player->gob_work1 >= FIXED(1)) {
        player->gob_work1 -= FIXED(1);
        player->gob_currentFrameIndex++;
    }
}

/* 0x3D238
   Begin of RezInFromPortal: level start: rez in through a portal (sound SFX_REZ_IN, fade-in), or StartFromCamera at
   a camera checkpoint ('Bad Start Door Type') */
void InitPlayerRezInFromPortal(GXPlayer *player)
{
    PlayerBeginState(player);
    if (iStartDoorType == DOOR_PORTAL) {
        bIdleAfterRezIn = 0;
        player->gob_state = PS_RezInFromPortal;
        player->gob_currentFrameIndex = 0;
        player->gob_work1 = 0;
        player->gob_currentFrameGroup = GXA_LONG_FALL;
        /* work0 = position in aRezInPortalScale, goes down by 2 a frame (7 frames); work1 = animation clock,
           work4/5 = movement of the portal */
        player->gob_work0 = 13;
        player->gob_work4 = 0;
        player->gob_work5 = 0;
        bPortalEffect = 1;
        iPortalScreenX = iStartDoorX - iCameraX;
        iPortalScreenY = iStartDoorY - iCameraY;
        iPortalOffsetX = 0;
        iPortalOffsetY = 0;
        iPortalAngle = 0;
        bSkipLevelFadeIn = 1;
        GOB_MakeSound((GXObject *)player, SFX_REZ_IN, SFX_FULL_VOLUME, 96);
        PlayerRezInFromPortal(player);
        PAL_StartFade(7, FADE_TO_NORMAL);
    }
    else if (iStartDoorType == DOOR_CAMERA) {
        bIdleAfterRezIn = 0;
        InitPlayerStartFromCamera(player);
    }
    else {
        DEBUG_Printf("Bad Start Door Type %d\n", iStartDoorType);
    }
    iStartDoorType = DOOR_NONE;
}

/* 0x3D418
   StartFromCamera: stands 43 frames, then Stand */
void PlayerStartFromCamera(GXPlayer *player)
{
    player->gob_work0++;
    if (player->gob_work0 > 42) {
        InitPlayerStand(player);
    }
}

/* 0x3D45C
   Begin of StartFromCamera: level start at a camera checkpoint: standing, facing left */
void InitPlayerStartFromCamera(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_StartFromCamera;
    player->gob_currentFrameGroup = GXA_STAND;
    player->gob_work0 = 0;
    player->gob_flags |= OB_FLIPX;
    PlayerStartFromCamera(player);
}

/* 0x3D4AC
   Launch: waits on the launcher while bLaunchRequest; then flies as StandJump */
void PlayerLaunch(GXPlayer *player)
{
    if (bLaunchRequest == 0 || PlayerFollowGround(pLevData, player) == 0) {
        bLaunched = 0;
        player->gob_state = PS_StandJump;
        player->gob_currentFrameIndex = 2;
        PlayerStandJump(player);
    }
}

/* 0x3D518
   Begin of Launch: thrown up by a launcher: iLaunchYVel held 5 frames (8 with bJumpPowerUp),
   iLaunchXVel */
void InitPlayerLaunch(GXPlayer *player)
{
    int xVel;

    PlayerBeginState(player);
    player->gob_state = PS_Launch;
    player->gob_currentFrameGroup = GXA_JUMP;
    player->gob_currentFrameIndex = 1;
    player->gob_yVel = iLaunchYVel;
    /* work0 = frames the speed in work1 is held */
    player->gob_work0 = bJumpPowerUp == 0 ? 5 : 8;
    player->gob_work1 = iLaunchYVel;
    /* work2 = the same without the jump button */
    player->gob_work2 = iLaunchHoldFrames;
    xVel = iLaunchXVel;
    player->gob_yAccl = GEX_POS(1.25);
    player->gob_maxyVel = GEX_POS(14);
    player->gob_xVel = xVel;
    player->gob_maxxVel = iAirMaxXVel;
    PlayerLaunch(player);
}

/* 0x3D5D4
   LaunchTailBounce: waits while bLaunchRequest; then rises as BounceRise */
void PlayerLaunchTailBounce(GXPlayer *player)
{
    if (bLaunchRequest == 0 || PlayerFollowGround(pLevData, player) == 0) {
        bLaunched = 0;
        player->gob_state = PS_LaunchTailBounce;
        PlayerBounceRise(player);
    }
}

/* 0x3D634
   Begin of LaunchTailBounce: launcher hit during a tail bounce */
void InitPlayerLaunchTailBounce(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_LaunchTailBounce;
    player->gob_currentFrameGroup = GXA_TAIL_BOUNCE;
    player->gob_currentFrameIndex = 8;
    /* work0 = frames the speed in work1 is held */
    player->gob_work0 = iLaunchHoldFrames;
    player->gob_work1 = iLaunchYVel;
    player->gob_yVel = iLaunchYVel;
    player->gob_yAccl = GEX_POS(1.25);
    player->gob_maxyVel = GEX_POS(14);
    player->gob_maxxVel = iAirMaxXVel;
    PlayerLaunchTailBounce(player);
}

/* 0x3D6C0
   ShrinkToTube: jumps to the tube mouth (iSuctionX/Y) at 3/4 size, then GoThruTube */
void PlayerShrinkToTube(GXPlayer *player)
{
    if (player->gob_work0 == 0) {
        player->gob_xpos = iSuctionX;
        player->gob_ypos = iSuctionY;
        player->gob_xScale = FIXED(0.75);
        player->gob_yScale = FIXED(0.75);
        player->gob_work0 = 1;
        return;
    }
    if (player->gob_work0 == 1) {
        InitPlayerGoThruTube(player);
    }
}

/* 0x3D738
   Begin of ShrinkToTube: sucked into a tube: sound SFX_TUBE_IN */
void InitPlayerShrinkToTube(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_ShrinkToTube;
    /* work0: 0 = start, 1 = on the way */
    player->gob_work0 = 0;
    GOB_MakeSound((GXObject *)player, SFX_TUBE_IN, SFX_FULL_VOLUME, 96);
    PlayerShrinkToTube(player);
}

/* Does a tube lead away from here in this direction? */
static bool PlayerTubeGoesOn(GXPlayer *player, int dir)
{
    int x;
    int y;

    x = player->gob_xpos;
    y = player->gob_ypos;
    switch (dir) {
    case TUBE_LEFT:
        x -= TILE_SIZE;
        break;
    case TUBE_RIGHT:
        x += TILE_SIZE;
        break;
    case TUBE_UP:
        y -= TILE_SIZE;
        break;
    default:
        y += TILE_SIZE;
        break;
    }
    return M1_GetAttributeAt(pLevData, x, y) == TA_TUBE_LEFT + dir;
}

/* At a junction the pad decides, but not back to where he came from. junctionDir: without a tube on that side */
static int PlayerChooseTube(GXPlayer *player, int oldDir, int junctionDir)
{
    int wanted;

    if (abPadHeld.left != 0 && oldDir != TUBE_RIGHT) {
        wanted = TUBE_LEFT;
    }
    else if (abPadHeld.right != 0 && oldDir != TUBE_LEFT) {
        wanted = TUBE_RIGHT;
    }
    else if (abPadHeld.up != 0 && oldDir != TUBE_DOWN) {
        wanted = TUBE_UP;
    }
    else if (abPadHeld.down != 0 && oldDir != TUBE_UP) {
        wanted = TUBE_DOWN;
    }
    else {
        return junctionDir;
    }
    return PlayerTubeGoesOn(player, wanted) ? wanted : junctionDir;
}

/* 0x3D788
   GoThruTube: follows tube tiles (TA_TUBE_LEFT... direction, TA_TUBE_JUNCTION_LEFT... junction chosen with the
   pad, TA_TUBE_PLAIN straight on, TA_TUBE_WALL_LEFT... direction); leaving the tube -> Falling; camera kept centred */
void PlayerGoThruTube(GXPlayer *player)
{
    int oldDir;
    int dir;
    int attr;
    uint xInTile;
    uint yInTile;
    bool bLeaves;

    /* Gex stays in the middle of the screen */
    aCamWindowX[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowX[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowXMovingRight[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowXMovingRight[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowXMovingLeft[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowXMovingLeft[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowY[0] = GEX_POS(SCREEN_HEIGHT / 2 - 1);
    aCamWindowY[1] = GEX_POS(SCREEN_HEIGHT / 2 + 1);
    SND_VoicePlay(VS_SUCTION_TUBE);
    bLeaves = false;
    oldDir = player->gob_work1;
    dir = oldDir;
    if (player->gob_work0 == 0) {
        /* First tick: still at the entrance */
        player->gob_work0 = 1;
    }
    else {
        attr = M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos);
        switch (attr) {
        case TA_TUBE_LEFT:
        case TA_TUBE_RIGHT:
        case TA_TUBE_UP:
        case TA_TUBE_DOWN:
            dir = attr - TA_TUBE_LEFT;
            break;
        case TA_TUBE_JUNCTION_LEFT:
        case TA_TUBE_JUNCTION_RIGHT:
        case TA_TUBE_JUNCTION_UP:
        case TA_TUBE_JUNCTION_DOWN:
            dir = PlayerChooseTube(player, oldDir, attr - TA_TUBE_JUNCTION_LEFT);
            break;
        case TA_TUBE_WALL_LEFT:
        case TA_TUBE_WALL_RIGHT:
        case TA_TUBE_WALL_UP:
        case TA_TUBE_WALL_DOWN:
            dir = attr - TA_TUBE_WALL_LEFT;
            break;
        case TA_TUBE_PLAIN:
            break;
        default:
            GOB_MakeSound((GXObject *)player, SFX_TUBE_TURN, SFX_FULL_VOLUME, 96);
            bLeaves = true;
            player->gob_xVel = aTubeMove[dir].xVel;
            player->gob_yVel = aTubeMove[dir].yVel;
            player->gob_xAccl = 0;
            player->gob_newState = PS_Falling;
            break;
        }
    }
    if (uTimer % 8 == 0) {
        GOB_MakeSoundDefault((GXObject *)player, SFX_TUBE_OUT);
    }
    /* Turns only near the middle of the tile */
    if (dir != oldDir) {
        xInTile = GEX_POS_WHOLE_IN_TILE(player->gob_xpos);
        yInTile = GEX_POS_WHOLE_IN_TILE(player->gob_ypos);
        if (xInTile < GEX_POS(12) || xInTile > GEX_POS(20) || yInTile < GEX_POS(12) || yInTile > GEX_POS(20)) {
            dir = oldDir;
        }
    }
    player->gob_xpos += aTubeMove[dir].xVel;
    player->gob_ypos += aTubeMove[dir].yVel;
    player->gob_xScale = aTubeMove[dir].xScale;
    player->gob_yScale = aTubeMove[dir].yScale;
    player->gob_angle = bLeaves ? 0 : aTubeMove[dir].angle;
    if (dir == oldDir) {
        player->gob_currentFrameIndex++;
    }
    else {
        player->gob_currentFrameIndex = -1;
    }
    player->gob_work1 = dir;
}

/* 0x3DB74
   Begin of GoThruTube: travelling in a tube, centred on the tube cell, direction
   iTubeEntryDir */
void InitPlayerGoThruTube(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_GoThruTube;
    player->gob_currentFrameGroup = GXA_LONG_FALL;
    /* work1 = direction (E_TUBEDIR) */
    player->gob_work1 = iTubeEntryDir;
    player->gob_xpos = GEX_POS_TILE_MIDDLE(player->gob_xpos);
    player->gob_ypos = GEX_POS_TILE_MIDDLE(player->gob_ypos);
    PlayerGoThruTube(player);
}

/* 0x3DBF4
   ComeOutTube: unused (empty) */
void PlayerComeOutTube(GXPlayer *player)
{
}

/* 0x3DC04
   Begin of ComeOutTube: unused: only sets the state */
void InitPlayerComeOutTube(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_ComeOutTube;
    PlayerComeOutTube(player);
}
