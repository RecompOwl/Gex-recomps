#include "gex.h"

/* 0x414600
   Lookup (0x06): holds the look-up pose while up is held; tail TailSlash, jump StandJumpStart, tongue TongueUp */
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

/* 0x4146D0
   Begin of Lookup (0x06): look-up animation (group 0x37), x motion stopped */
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

/* 0x414710
   TongueUp (0x27): upward tongue: stops early when the tip hits a solid ceiling; 10 frames then Lookup or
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

/* 0x414890
   Begin of TongueUp (0x27): tongue straight up (group 0x37 frame 2) */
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

/* 0x414900
   DuckTongueLash (0x1F): crouched tongue: breath or spit on the way, eaten object -> DuckSwallow; tail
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

/* 0x414A30
   Begin of DuckTongueLash (0x1F): crouched tongue attack (group 0x36) */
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

/* 0x414A80
   DuckSwallow (0x20): crouched swallow, 4 frames; then starts a pending power-up animation and returns to Duck */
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

/* 0x414B60
   Begin of DuckSwallow (0x20): crouched swallow (group 0x34): PlayerSwallowEatenObject */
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

/* 0x414BB0
   DuckSpin (0x21): spin wind-up (half-speed frames), tail hitboxes on, breaks tiles; then DuckSpinAround */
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

/* 0x414C90
   Begin of DuckSpin (0x21): crouched tail spin wind-up (group 0x33) */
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

/* 0x414CE0
   DuckSpinAround (0x22): crouched spin: loops frames 3-8 while tail is held again, breaking tiles; then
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

/* 0x414E20
   Begin of DuckSpinAround (0x22): crouched spin (group 0x55 frame 3), sprite turned 90 degrees, spin sound
   0x67 */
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

/* 0x414E80
   DuckUnspin (0x23): spin wind-down to frame 5, then Duck */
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

/* 0x414F60
   Begin of DuckUnspin (0x23): end of the crouched spin (group 0x33 frame 2) */
void InitPlayerDuckUnspin(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_DuckUnspin;
    player->gob_work0 = 0;
    player->gob_currentFrameGroup = GXA_DUCK_SPIN;
    player->gob_currentFrameIndex = 2;
    PlayerDuckUnspin(player);
}

/* 0x414FA0
   FaceSwallow (0x30): face-wall swallow, 4 frames, then FaceStick; tail goes to DuckSpin (not FaceSpin) */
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

/* 0x415040
   Begin of FaceSwallow (0x30): swallow on a face wall (group 0x47): PlayerSwallowEatenObject */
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

/* 0x415080
   SideSwallow (0x3C): wall swallow, 4 frames, then the pending power-up animation and SideCrawl */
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
    if (PlayerRecordCrushSide(player) != 0) {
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
}

/* 0x415120
   Begin of SideSwallow (0x3C): swallow on a wall (group 0x57) */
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

/* 0x415170
   RezPortal (0x02): shrinks Gex with the portal (aRezPortalScale); then the bonus exit records the remotes,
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
        player->gob_xScale -= FIXED(1.0 / 64);
        player->gob_yScale -= FIXED(1.0 / 64);
        player->gob_work0++;
        /* The portal follows the size table, Gex gets a little smaller */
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
        if (iExitDestLevel == LV_SECRET6 || iExitDestLevel == LV_BONUS_6) {
            iExitDestLevel = iCurrentLevel;
        }
        iGameMode = GM_CHANGE_LEVEL;
    }
    else {
        iGameMode = GM_LOAD_SCENE;
    }
    if (iCurrentLevel == iExitDestLevel) {
        eExitTransition = ET_NONE;
        return;
    }
    iCurrentLevel = iExitDestLevel;
    eExitTransition = ET_FADE;
}

/* 0x4152F0
   Begin of RezPortal (0x02): level exit: rez out through the portal (group 0x30, sound SFX_REZ_OUT, fade) */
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
    iPortalScreenX = iDoorPosX - iCameraX;
    iPortalOffsetX = 0;
    iPortalScreenY = iDoorPosY - iCameraY;
    iPortalOffsetY = 0;
    iPortalUnused = 0;
    bPortalEffect = 1;
    /* To black, or to light blue when he only goes to another level of this world */
    if ((aLevelInfo[iExitDestLevel].flags & LVF_BONUS) != 0 || iExitType == EXIT_LEVEL_FINISHED) {
        PAL_StartFade(10, 0, 0, 0, 0, 0, 0);
    }
    else {
        PAL_StartFade(10, 127, 127, 123, 123, 255, 255);
    }
    GOB_MakeSound((GXObject *)player, SFX_REZ_OUT, SFX_FULL_VOLUME, 96);
    PlayerRezPortal(player);
}

/* 0x4153E0
   RezInFromPortal (0x01): portal shrinks (every other entry of aRezInPortalScale, 7 frames), then Falling */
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

/* 0x415480
   Begin of RezInFromPortal (0x01): level start: rez in through a portal (group 0x30, sound SFX_REZ_IN, fade-in), or StartFromCamera at a camera checkpoint ('Bad Start Door Type') */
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
        iPortalOffsetX = 0;
        iPortalOffsetY = 0;
        player->gob_work4 = 0;
        player->gob_work5 = iPortalOffsetY / -13;
        iPortalScreenX = iStartDoorX - iCameraX;
        bPortalEffect = 1;
        iPortalScreenY = iStartDoorY - iCameraY;
        iPortalUnused = 0;
        bSkipLevelFadeIn = 1;
        GOB_MakeSound((GXObject *)player, SFX_REZ_IN, SFX_FULL_VOLUME, 96);
        PlayerRezInFromPortal(player);
        PAL_StartFade(7, 0, 255, 0, 255, 0, 255);
    }
    else if (iStartDoorType == DOOR_CAMERA) {
        bIdleAfterRezIn = 0;
        InitPlayerStartFromCamera(player);
    }
    else {
        DEBUG_Printf("Bad Start Door Type %ld\n", iStartDoorType);
    }
    iStartDoorType = DOOR_NONE;
}

/* 0x4155A0
   StartFromCamera (0x55): stands 43 frames, then Stand */
void PlayerStartFromCamera(GXPlayer *player)
{
    player->gob_work0++;
    if (player->gob_work0 > 42) {
        InitPlayerStand(player);
    }
}

/* 0x4155C0
   Begin of StartFromCamera (0x55): level start at a camera checkpoint: standing, facing left */
void InitPlayerStartFromCamera(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_StartFromCamera;
    player->gob_currentFrameGroup = GXA_STAND;
    player->gob_work0 = 0;
    player->gob_flags |= OB_FLIPX;
    PlayerStartFromCamera(player);
}

/* 0x415600
   Launch (0x53): waits on the launcher while bLaunchRequest; then flies as StandJump */
void PlayerLaunch(GXPlayer *player)
{
    if (bLaunchRequest == 0 || PlayerFollowGround(pLevData, player) == 0) {
        bLaunched = 0;
        player->gob_state = PS_StandJump;
        player->gob_currentFrameIndex = 2;
        PlayerStandJump(player);
    }
}

/* 0x415650
   Begin of Launch (0x53): thrown up by a launcher: iLaunchYVel held 5 frames (8 with bJumpPowerUp),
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

/* 0x4156E0
   LaunchTailBounce (0x54): waits while bLaunchRequest; then rises as BounceRise */
void PlayerLaunchTailBounce(GXPlayer *player)
{
    if (bLaunchRequest == 0 || PlayerFollowGround(pLevData, player) == 0) {
        bLaunched = 0;
        player->gob_state = PS_LaunchTailBounce;
        PlayerBounceRise(player);
    }
}

/* 0x415720
   Begin of LaunchTailBounce (0x54): launcher hit during a tail bounce (group 0x2e frame 8) */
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

/* 0x415790
   ShrinkToTube (0x56): jumps to the tube mouth (iSuctionX/Y) at 3/4 size, then GoThruTube */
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

/* 0x4157E0
   Begin of ShrinkToTube (0x56): sucked into a tube: sound 0xec */
void InitPlayerShrinkToTube(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_ShrinkToTube;
    /* work0: 0 = start, 1 = on the way */
    player->gob_work0 = 0;
    GOB_MakeSound((GXObject *)player, SFX_TUBE_IN, SFX_FULL_VOLUME, 96);
    PlayerShrinkToTube(player);
}

/* 0x415820
   GoThruTube (0x57): follows tube tiles (TA_TUBE_LEFT... direction, TA_TUBE_JUNCTION_LEFT... junction chosen with the
   pad, TA_TUBE_PLAIN straight on, TA_TUBE_WALL_LEFT... direction); leaving the tube -> Falling; camera kept centred */
void PlayerGoThruTube(GXPlayer *player)
{
    int oldDir;
    int dir;
    int attr;
    uint xInTile;
    uint yInTile;
    bool leaving;

    /* Camera window shrunk to the screen centre */
    aCamWindowX[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowX[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowXMovingRight[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowXMovingRight[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowXMovingLeft[0] = GEX_POS(SCREEN_WIDTH / 2 - 1);
    aCamWindowXMovingLeft[1] = GEX_POS(SCREEN_WIDTH / 2 + 1);
    aCamWindowY[0] = GEX_POS(SCREEN_HEIGHT / 2 - 1);
    aCamWindowY[1] = GEX_POS(SCREEN_HEIGHT / 2 + 1);
    SND_VoicePlay(VS_SUCTION_TUBE);
    leaving = false;
    oldDir = player->gob_work1;
    dir = oldDir;
    if (player->gob_work0 == 0) {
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
            /* The held direction, when a tube goes on there and it is not where he came from */
            dir = attr - TA_TUBE_JUNCTION_LEFT;
            if (abPadHeld.left != 0 && oldDir != TUBE_RIGHT) {
                if (M1_GetAttributeAt(pLevData, player->gob_xpos - TILE_SIZE, player->gob_ypos) == TA_TUBE_LEFT) {
                    dir = TUBE_LEFT;
                }
            }
            else if (abPadHeld.right != 0 && oldDir != TUBE_LEFT) {
                if (M1_GetAttributeAt(pLevData, player->gob_xpos + TILE_SIZE, player->gob_ypos) == TA_TUBE_RIGHT) {
                    dir = TUBE_RIGHT;
                }
            }
            else if (abPadHeld.up != 0 && oldDir != TUBE_DOWN) {
                if (M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos - TILE_SIZE) == TA_TUBE_UP) {
                    dir = TUBE_UP;
                }
            }
            else if (abPadHeld.down != 0 && oldDir != TUBE_UP) {
                if (M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos + TILE_SIZE) == TA_TUBE_DOWN) {
                    dir = TUBE_DOWN;
                }
            }
            break;
        case TA_TUBE_PLAIN:
            break;
        default:
            GOB_MakeSound((GXObject *)player, SFX_TUBE_TURN, SFX_FULL_VOLUME, 96);
            leaving = true;
            player->gob_xVel = aTubeMove[dir].xVel;
            player->gob_yVel = aTubeMove[dir].yVel;
            player->gob_xAccl = 0;
            player->gob_newState = PS_Falling;
            break;
        case TA_TUBE_WALL_LEFT:
        case TA_TUBE_WALL_RIGHT:
        case TA_TUBE_WALL_UP:
        case TA_TUBE_WALL_DOWN:
            dir = attr - TA_TUBE_WALL_LEFT;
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
    player->gob_angle = aTubeMove[dir].angle;
    if (dir == oldDir) {
        player->gob_currentFrameIndex++;
    }
    else {
        player->gob_currentFrameIndex = -1;
    }
    player->gob_work1 = dir;
    if (leaving) {
        player->gob_angle = 0;
    }
}

/* 0x415B20
   Begin of GoThruTube (0x57): travelling in a tube (group 0x30), centred on the tube cell, direction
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

/* 0x415B80
   ComeOutTube (0x58): unused (empty) */
void PlayerComeOutTube(GXPlayer *player)
{
}

/* 0x415B90
   Begin of ComeOutTube (0x58): unused: only sets the state */
void InitPlayerComeOutTube(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_ComeOutTube;
    PlayerComeOutTube(player);
}
