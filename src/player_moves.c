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
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = value - 0x8000;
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
    value = player->gob_work0;
    player->gob_work0 = value + 0x10000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = value;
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
    value = player->gob_work0;
    player->gob_work0 = value + 0x8000;
    if (player->gob_work0 >= 0x10000) {
        player->gob_work0 = value - 0x8000;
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

    scale = player->gob_work2;
    player->gob_work2 = scale + 0x5556;
    /* Next frame every 3 ticks */
    if (player->gob_work2 >= 0x10000) {
        player->gob_work2 = scale - 0xaaaa;
        player->gob_currentFrameIndex++;
    }
    scale = aRezPortalScale[player->gob_work0];
    if (scale != 0) {
        player->gob_xScale -= 0x400;
        player->gob_yScale -= 0x400;
        player->gob_work0++;
        /* The portal follows the size table, Gex gets a little smaller */
        iPortalXScale = scale;
        iPortalYScale = scale;
        iPortalOffsetX += player->gob_work4;
        iPortalOffsetY += player->gob_work5;
        return;
    }
    if (iExitType == 4) {
        /* Level finished: the held remotes now count */
        iGameMode = GM_TALLY;
        for (i = 0; i < 6; i++) {
            if ((auHeldRemotes[i] & 0xff) < 3) {
                abLevelRemotes[iCurrentLevel] |= abRemoteBit[auHeldRemotes[i] & 0xff];
            }
        }
        /* All remotes of this level taken */
        if (abLevelRemotes[iCurrentLevel] >> 4 == (abLevelRemotes[iCurrentLevel] & 0xf)) {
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
   Begin of RezPortal (0x02): level exit: rez out through the portal (group 0x30, sound 0x8a, fade; white-blue
   for the bonus exit) */
void InitPlayerRezPortal(GXPlayer *player)
{
    int b0;
    int b1;
    int g0;
    int g1;
    int r0;
    int r1;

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
    if ((aLevelInfo[iExitDestLevel].flags & LVF_BONUS) == 0) {
        if (iExitType == 4) {
            b1 = 0;
            b0 = 0;
            g1 = 0;
            g0 = 0;
            r1 = 0;
            r0 = 0;
        }
        else {
            b1 = 255;
            b0 = 255;
            g1 = 123;
            g0 = 123;
            r1 = 127;
            r0 = 127;
        }
    }
    else {
        b1 = 0;
        b0 = 0;
        g1 = 0;
        g0 = 0;
        r1 = 0;
        r0 = 0;
    }
    PAL_StartFade(10, r0, r1, g0, g1, b0, b1);
    GOB_MakeSound((GXObject *)player, SFX_REZ_OUT, 128, 96);
    PlayerRezPortal(player);
}

/* 0x4153E0
   RezInFromPortal (0x01): portal shrinks (every other entry of aRezInPortalScale, 7 frames), then Falling */
void PlayerRezInFromPortal(GXPlayer *player)
{
    int left;
    int value;

    value = player->gob_work0;
    left = value - 1;
    player->gob_work0 = left;
    if (left < 0) {
        bPortalEffect = 0;
        InitPlayerFalling(player);
        return;
    }
    iPortalXScale = aRezInPortalScale[left];
    player->gob_work0 = value - 2;
    iPortalOffsetX += player->gob_work4;
    iPortalOffsetY += player->gob_work5;
    value = player->gob_work1;
    left = value + 0x5556;
    iPortalYScale = iPortalXScale;
    player->gob_work1 = left;
    if (left >= 0x10000) {
        player->gob_work1 = value - 0xaaaa;
        player->gob_currentFrameIndex++;
    }
}

/* 0x415480
   Begin of RezInFromPortal (0x01): level start: rez in through a portal (group 0x30, sound 0x89, white
   fade-in), or StartFromCamera at a camera checkpoint ('Bad Start Door Type') */
void InitPlayerRezInFromPortal(GXPlayer *player)
{
    PlayerBeginState(player);
    if (iStartDoorType == 0) {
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
        GOB_MakeSound((GXObject *)player, SFX_REZ_IN, 128, 96);
        PlayerRezInFromPortal(player);
        PAL_StartFade(7, 0, 255, 0, 255, 0, 255);
    }
    else if (iStartDoorType == 1) {
        bIdleAfterRezIn = 0;
        InitPlayerStartFromCamera(player);
    }
    else {
        DEBUG_Printf("Bad Start Door Type %ld\n", iStartDoorType);
    }
    iStartDoorType = -1;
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
    GOB_MakeSound((GXObject *)player, SFX_TUBE_IN, 128, 96);
    PlayerShrinkToTube(player);
}

/* 0x415820
   GoThruTube (0x57): follows tube tiles (attributes 0x58-0x5b direction, 0x5c-0x5f junction chosen with the
   pad, 0x60 straight, 0x74-0x77 direction); leaving the tube -> Falling with sound 0xed; camera kept centred */
void PlayerGoThruTube(GXPlayer *player)
{
    int dir;
    int value;
    uint xInCell;
    uint yInCell;
    bool leaving;

    /* Camera window shrunk to the screen centre */
    aCamWindowX[0] = GEX_POS(159);
    leaving = false;
    aCamWindowX[1] = GEX_POS(161);
    aCamWindowXMovingRight[0] = GEX_POS(159);
    aCamWindowXMovingRight[1] = GEX_POS(161);
    aCamWindowXMovingLeft[0] = GEX_POS(159);
    aCamWindowXMovingLeft[1] = GEX_POS(161);
    aCamWindowY[0] = GEX_POS(119);
    aCamWindowY[1] = GEX_POS(121);
    SND_VoicePlay(VS_SUCTION_TUBE);
    if (player->gob_work0 == 0) {
        player->gob_work0 = 1;
        dir = player->gob_work1;
    }
    else {
        dir = M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos);
        switch (dir) {
        case TA_TUBE_LEFT:
        case TA_TUBE_RIGHT:
        case TA_TUBE_UP:
        case TA_TUBE_DOWN:
            dir -= 88;
            break;
        case TA_TUBE_JUNCTION_LEFT:
        case TA_TUBE_JUNCTION_RIGHT:
        case TA_TUBE_JUNCTION_UP:
        case TA_TUBE_JUNCTION_DOWN:
            dir -= 92;
            if (abPadHeld.left == 0 || player->gob_work1 == 1) {
                if (abPadHeld.right == 0 || player->gob_work1 == 0) {
                    if (abPadHeld.up == 0 || player->gob_work1 == 3) {
                        if (abPadHeld.down != 0 && player->gob_work1 != 2 &&
                            M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos + GEX_POS(32)) ==
                                TA_TUBE_DOWN) {
                            dir = 3;
                        }
                    }
                    else if (M1_GetAttributeAt(pLevData, player->gob_xpos, player->gob_ypos - GEX_POS(32)) ==
                             TA_TUBE_UP) {
                        dir = 2;
                    }
                }
                else if (M1_GetAttributeAt(pLevData, player->gob_xpos + GEX_POS(32), player->gob_ypos) ==
                         TA_TUBE_RIGHT) {
                    dir = 1;
                }
            }
            else if (M1_GetAttributeAt(pLevData, player->gob_xpos - GEX_POS(32), player->gob_ypos) == TA_TUBE_LEFT) {
                dir = 0;
            }
            break;
        case TA_TUBE_PLAIN:
            dir = player->gob_work1;
            break;
        default:
            GOB_MakeSound((GXObject *)player, SFX_TUBE_TURN, 128, 96);
            dir = player->gob_work1;
            leaving = true;
            player->gob_xVel = aTubeMove[dir].xVel;
            value = aTubeMove[dir].yVel;
            player->gob_xAccl = 0;
            player->gob_newState = PS_Falling;
            player->gob_yVel = value;
            break;
        case TA_TUBE_WALL_LEFT:
        case TA_TUBE_WALL_RIGHT:
        case TA_TUBE_WALL_UP:
        case TA_TUBE_WALL_DOWN:
            dir -= 116;
        }
    }
    if ((uTimer & 7) == 0) {
        GOB_MakeSoundDefault((GXObject *)player, SFX_TUBE_OUT);
    }
    value = player->gob_work1;
    if (value != dir) {
        xInCell = GEX_POS_WHOLE_IN_TILE(player->gob_xpos);
        yInCell = GEX_POS_WHOLE_IN_TILE(player->gob_ypos);
        if (xInCell < GEX_POS(12) || xInCell > GEX_POS(20) || yInCell < GEX_POS(12) || yInCell > GEX_POS(20)) {
            dir = value;
        }
    }
    player->gob_xpos += aTubeMove[dir].xVel;
    player->gob_ypos += aTubeMove[dir].yVel;
    player->gob_xScale = aTubeMove[dir].xScale;
    player->gob_yScale = aTubeMove[dir].yScale;
    player->gob_angle = aTubeMove[dir].angle;
    if (value == dir) {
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
    /* work1 = direction: 0 left, 1 right, 2 up, 3 down */
    player->gob_work1 = iTubeEntryDir;
    player->gob_xpos = (player->gob_xpos & 0xfff00000U) | 0x100000;
    player->gob_ypos = (player->gob_ypos & 0xfff00000U) | 0x100000;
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
