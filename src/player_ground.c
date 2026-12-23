#include "gex.h"

/* 0x423CB0
   OldMan (0x0B): runs the idle animation script until it ends, then back to Stand; falls if the ground goes */
void PlayerOldMan(GXPlayer *player)
{
    int onGround;

    if (iCurrentLevel != LV_TALLY) {
        onGround = PlayerFollowGround(pLevData,player);
        if (onGround == 0) {
            SND_VoiceClearSituation();
            InitPlayerFall(player);
            return;
        }
    }
    SCRIPT_RunObjectScripts((GXObject *)player);
    /* Script finished: restore Gex's own load data */
    if (player->gob_scripts[0].gas_scriptPtr == NULL) {
        player->gob_objectLoadData = pPlayerObjectLoadData;
        if (bIdleAfterRezIn != 0) {
            bIdleAfterRezIn = 0;
            SND_VoiceClearSituation();
        }
        InitPlayerStand(player);
    }
}

/* 0x423D20
   Begin of OldMan (0x0B): plays an idle animation: runs script 0 of pIdleAnims ('ERROR: Idle object has no
   script') */
void InitPlayerOldMan(GXPlayer *player)
{
    GXLoadObject *idleAnims;
    GXLoadObject *loadData;
    byte **script;
    byte *scriptPtr;

    player->gob_state = PS_OldMan;
    idleAnims = pIdleAnims;
    loadData = player->gob_objectLoadData;
    player->gob_scripts[0].gas_scriptPtr = NULL;
    player->gob_objectLoadData = idleAnims;
    if (((pIdleAnims->gxlob_scripts != NULL) && (script = *pIdleAnims->gxlob_scripts, script != NULL)) && (scriptPtr = *script, scriptPtr != NULL)) {
        player->gob_scripts[0].gas_scriptPtr = scriptPtr;
    }
    if (player->gob_scripts[0].gas_scriptPtr == NULL) {
        DEBUG_PrintToDebugger("ERROR: Idle object has no script\n");
    }
    player->gob_objectLoadData = loadData;
    PlayerOldMan(player);
}

/* 0x423D80
   GOB_GetNearestContourDist as if Gex stood at (x,y) */
int PlayerContourDistAt(M1Level *lev, GXPlayer *player, int x, int y)
{
    int dist;
    int x0;
    int y0;

    x0 = player->gob_xpos;
    y0 = player->gob_ypos;
    player->gob_xpos = x;
    player->gob_ypos = y;
    dist = GOB_GetNearestContourDist(lev,(GXObject *)player);
    player->gob_xpos = x0;
    player->gob_ypos = y0;
    return dist;
}

/* 0x423DC0
   Stand (0x00): reads the pad once a frame (down Ducking, left/right Walk, tail TailSlash, jump
   StandJumpStart, tongue TongueLash, up Lookup), slides on slopes, falls off edges, balances on ledges and
   starts idle animations */
void PlayerStand(GXPlayer *player)
{
    int value;
    GXObject *platform;
    int distBehind;
    uint idlePart;

    /* Tally screen, second run this frame (speed power-up) or auto-walk: animate only */
    if (((iCurrentLevel == LV_TALLY) || (bStandInputDone != 0)) || (bPlayerAutoWalk != 0))
    goto LAB_00423fd8;
    bStandInputDone = 1;
    if (abPadHeld.down != '\0') {
        InitPlayerDucking(player);
        return;
    }
    /* Idle animation queued after rezzing in */
    if ((bIdleAfterRezIn != 0) && (pIdleAnims != NULL)) {
        /* No return: the checks below still run in this tick */
        InitPlayerOldMan(player);
    }
    if ((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) {
        InitPlayerWalk(player);
        return;
    }
    if (abPadPressed.tail != '\0') {
        InitPlayerTailSlash(player);
        return;
    }
    if (abPadPressed.jump != '\0') {
        InitPlayerStandJumpStart(player);
        return;
    }
    if (abPadPressed.tongue != '\0') {
        InitPlayerTongueLash(player);
        return;
    }
    /* Ground gone: fall */
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        InitPlayerFall(player);
        return;
    }
    /* Slope tile (flags 0xc000006) or sloped platform (gob_work7 0x600): slide */
    platform = player->gob_platform;
    if (platform == NULL) {
        value = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
        if ((aTileAttributes[value].til_flags & (TIL_SLOPE_UP_L|TIL_SLOPE_UP_R|TIL_SLIDE_UP_R|TIL_SLIDE_UP_L)) != 0) goto LAB_00423ee9;
        platform = player->gob_platform;
        if (platform != NULL) goto LAB_00423ede;
    }
    else {
LAB_00423ede:
        if ((platform->gob_work7 & 0x600U) != 0) {
LAB_00423ee9:
            InitPlayerSlide45(player);
            return;
        }
    }
    if (abPadHeld.up != '\0') {
        InitPlayerLookup(player);
        return;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    /* Ground 6 px ahead missing: teeter on the ledge (group 0x41) and say so */
    value = PlayerContourDistAt(pLevData,player,player->gob_xpos + 0x60000,player->gob_ypos);
    distBehind = PlayerContourDistAt(pLevData,player,player->gob_xpos + -0x60000,player->gob_ypos);
    if ((player->gob_platform == NULL) && ((((0x110000 < value || (value < -0x27100000)) && ((player->gob_flags & OB_FLIPX) != 0)) || (((0x110000 < distBehind || (distBehind < -0x27100000)) && ((player->gob_flags & OB_FLIPX) == 0)))))) {
        SND_VoicePlay(0x18);
        player->gob_currentFrameGroup = 0x41;
        if (0x1d < player->gob_currentFrameIndex) {
            player->gob_currentFrameIndex = 0;
        }
    }
LAB_00423fd8:
    /* Advance the animation every 3 frames (2 while teetering) */
    if (player->gob_work0 != 0) {
        player->gob_work0 = player->gob_work0 + -1;
        return;
    }
    player->gob_work0 = (-(uint)(player->gob_currentFrameGroup == 0x41) & 0xfffffffe) + 3;
    if (((player->gob_currentFrameGroup == 0x29) && (player->gob_platform == NULL)) && (iCurrentLevel != LV_TALLY)) {
        /* After 160 idle ticks load a random idle set; once loaded play it (OldMan) */
        value = player->gob_work4 + 1;
        player->gob_work4 = value;
        if (value == 0xa0) {
            idlePart = iIdleAnimsOverride;
            if (iIdleAnimsOverride == 0) {
                value = UTL_ReallyRandom(0xf);
                idlePart = (uint)aIdleAnimParts[value];
            }
            GOB_LoadIdleAnims(idlePart);
        }
        else if ((((0xa0 < value) && (value = GOB_PollIdleAnimsLoad(), value != 0)) && (iCurrentLevel != LV_REZ7_BOSS)) && (bSpeedPowerUp == 0)) {
            InitPlayerOldMan(player);
            return;
        }
    }
    player->gob_currentFrameIndex++;
}

/* 0x424090
   Begin of Stand (0x00): stand animation (group 0x29), all motion stopped; idle counter gob_work4 starts at
   100 after an idle animation or with iIdleAnimsOverride */
void InitPlayerStand(GXPlayer *player)
{
    PlayerBeginState(player);
    if ((player->gob_state == PS_OldMan) || (iIdleAnimsOverride != 0)) {
        player->gob_work4 = 100;
    }
    else {
        /* work4 = frames without input, for the idle animations */
        player->gob_work4 = 0;
    }
    player->gob_currentFrameGroup = 0x29;
    player->gob_state = PS_Stand;
    player->gob_currentFrameIndex = 0;
    player->gob_xVel = 0;
    player->gob_yVel = 0;
    player->gob_xAccl = 0;
    /* work0 = frames until the next animation frame */
    player->gob_work0 = 3;
    player->gob_yAccl = 0;
    PlayerResetAngleAndScale(player);
    PlayerStand(player);
}

/* 0x424110
   Slide45 (0x09): slides down 45-degree slopes (tile flag 0x4000004 left, 0x8000002 right; platform gob_work7
   0x400/0x200); run+direction runs off, jump Slide45Jump */
void PlayerSlide45(GXPlayer *player)
{
    E_TILE slope;
    int value;
    E_TILE platSlope;

    if (abPadPressed.jump != '\0') {
        InitPlayerSlide45Jump(player);
        return;
    }
    if (((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) && (abPadHeld.run != '\0')) {
        InitPlayerRun(player);
        return;
    }
    if (abPadPressed.tail != '\0') {
        InitPlayerTailSlash(player);
        return;
    }
    if (abPadPressed.tongue == '\0') {
        if (player->gob_work1 != 0) {
            player->gob_work1 = player->gob_work1 + -1;
        }
        if (player->gob_platform == NULL) {
            value = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
            slope = aTileAttributes[value].til_flags;
        }
        else {
            platSlope = player->gob_platform->gob_work7;
            slope = platSlope & 0x600;
            if (slope != 0) {
                if ((platSlope & 0x400) == 0) {
                    if ((platSlope & 0x200) != 0) {
                        slope = TIL_SLOPE_UP_R;
                    }
                }
                else {
                    slope = TIL_SLOPE_UP_L;
                }
            }
        }
        /* Off the slope: skid to a stop */
        if ((slope & (TIL_SLOPE_UP_L|TIL_SLOPE_UP_R|TIL_SLIDE_UP_R|TIL_SLIDE_UP_L)) == 0) {
            InitPlayerRunSkid(player);
            return;
        }
        if ((slope & (TIL_SLOPE_UP_R|TIL_SLIDE_UP_R)) == 0) {
            if (((slope & (TIL_SLOPE_UP_L|TIL_SLIDE_UP_L)) != 0) && (player->gob_flags = player->gob_flags | OB_FLIPX, player->gob_work1 == 0)) {
                player->gob_xAccl = 0x10000;
            }
        }
        else {
            player->gob_flags &= ~OB_FLIPX;
            if (player->gob_work1 == 0) {
                player->gob_xAccl = -0x10000;
            }
        }
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (value == 2) {
            player->gob_work0 = 0;
            player->gob_currentFrameIndex++;
        }
        PlayerMoveX(player);
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            InitPlayerFall(player);
            return;
        }
    }
    else {
        InitPlayerTongueLash(player);
    }
}

/* 0x424290
   Begin of Slide45 (0x09): slope slide (group 0x31), max 8 px */
void InitPlayerSlide45(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_Slide45;
    player->gob_currentFrameGroup = 0x31;
    player->gob_maxxVel = 0x80000;
    /* work1 = frames until the slope speeds Gex up */
    player->gob_work1 = 2;
    PlayerSlide45(player);
}

/* 0x4242E0
   Slide45Jump (0x28): two take-off frames, then StandJump */
void PlayerSlide45Jump(GXPlayer *player)
{
    int frame;

    if (player->gob_work0 != 0) {
        player->gob_work0 = player->gob_work0 + -1;
        return;
    }
    player->gob_work0 = 0;
    frame = player->gob_currentFrameIndex + 1;
    player->gob_currentFrameIndex = frame;
    if (frame == 2) {
        InitPlayerStandJump(player);
    }
}

/* 0x424320
   Begin of Slide45Jump (0x28): jump take-off from a slope (group 0x40) */
void InitPlayerSlide45Jump(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_Slide45Jump;
    player->gob_currentFrameIndex = 0;
    player->gob_currentFrameGroup = 0x40;
    player->gob_maxxVel = iAirMaxXVel;
    player->gob_work0 = 0;
    PlayerSlide45Jump(player);
}

/* 0x424360
   Push (0x0A): pushes while the direction into the wall is held; walks on when the wall goes */
void PlayerPush(GXPlayer *player)
{
    char pushHeld;
    int value;

    if (bPushInputDone == 0) {
        bPushInputDone = 1;
        if (abPadPressed.tail != '\0') {
            InitPlayerTailSlash(player);
            return;
        }
        if (abPadPressed.jump != '\0') {
            InitPlayerStandJumpStart(player);
            return;
        }
        if (abPadPressed.tongue != '\0') {
            InitPlayerTongueLash(player);
            return;
        }
        if ((player->gob_flags & OB_FLIPX) == 0) {
            pushHeld = abPadHeld.left;
        }
        else {
            pushHeld = abPadHeld.right;
        }
        if (pushHeld == '\0') {
            InitPlayerStand(player);
            return;
        }
        /* Probe 2 px into the wall: still there? */
        player->gob_xpos = player->gob_xpos + (-(uint)(abPadHeld.right == '\0') & 0xfffc0000) + 0x20000;
        bWallAhead = 0;
        TILES_CheckOneXPoint(pLevData,(GXObject *)player,(TileHitFunc *)PlayerFlagWallAhead,-0x180000);
        if (bWallAhead == 0) {
            InitPlayerWalk(player);
            return;
        }
    }
    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (3 < value) {
        player->gob_work0 = 0;
        player->gob_currentFrameIndex++;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    if ((bPushInputDone < 2) && (value = PlayerFollowGround(pLevData,player), value == 0)) {
        InitPlayerFall(player);
    }
}

/* 0x4244A0
   Begin of Push (0x0A): push animation (group 0x38) against a wall */
void InitPlayerPush(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_Push;
    player->gob_currentFrameGroup = 0x38;
    player->gob_xAccl = 0;
    PlayerPush(player);
}

/* 0x4244E0
   Left/right in the air: xAccl = +-accel and facing; releasing both applies 0x4000 drag */
void PlayerAirSteer(GXPlayer *player, int accel)
{
    int xVel;

    if (abPadHeld.left != '\0') {
        if ((player->gob_xVel < 1) || (iBumperChain != 0)) {
            player->gob_xAccl = -accel;
            player->gob_flags &= ~OB_FLIPX;
            return;
        }
        /* Pressing the other way first stops him, then turns him. While he bounces between bumpers this is off */
        player->gob_xVel = 0;
        player->gob_xAccl = 0;
        return;
    }
    xVel = player->gob_xVel;
    if (abPadHeld.right != '\0') {
        if ((xVel < 0) && (iBumperChain == 0)) {
            player->gob_xVel = 0;
            player->gob_xAccl = 0;
            return;
        }
        player->gob_xAccl = accel;
        player->gob_flags |= OB_FLIPX;
        return;
    }
    if (0x10000 < xVel) {
        player->gob_xAccl = -0x4000;
        return;
    }
    if (xVel < -0x10000) {
        player->gob_xAccl = 0x4000;
        return;
    }
    player->gob_xAccl = 0;
}

/* 0x4245B0
   Shared Walk/Run doit: stop, switch walk<->run (run button), turn, move, fall off edges, Push on a wall
   ahead; 1 = keep going */
int PlayerWalkOrRun(GXPlayer *player, int accel)
{
    int onGround;
    E_OB flags;
    PlayerState state;

    if (((abPadHeld.right == '\0') && (abPadHeld.left == '\0')) && (bPlayerAutoWalk == 0)) {
        if (player->gob_state == PS_Run) {
            /* No direction held: stop */
            InitPlayerRunSkid(player);
            return 0;
        }
        InitPlayerSkid(player);
        return 0;
    }
    state = player->gob_state;
    if (((state == PS_Run) && (abPadHeld.run == '\0')) && (bPlayerAutoWalk == 0)) {
        /* Run button let go / pressed */
        InitPlayerWalk(player);
        return 0;
    }
    if ((state == PS_Walk) && (abPadHeld.run != '\0')) {
        InitPlayerRun(player);
        return 0;
    }
    if ((abPadHeld.right == '\0') && (bPlayerAutoWalk == 0)) {
        if (abPadHeld.left != '\0') {
            if (0 < player->gob_xAccl) {
                if (state == PS_Run) {
                    InitPlayerRunSkid(player);
                    return 0;
                }
                InitPlayerTurn(player);
                return 0;
            }
            player->gob_flags &= ~OB_FLIPX;
            player->gob_xAccl = -accel;
            goto LAB_0042470a;
        }
        player->gob_work0 = player->gob_work0 + -1;
        flags = player->gob_flags;
        if (player->gob_work2 == 0) {
            player->gob_flags = flags & ~OB_FLIPX;
            player->gob_xAccl = -accel;
            goto LAB_0042470a;
        }
    }
    else {
        if (player->gob_xAccl < 0) {
            if (state == PS_Run) {
                InitPlayerRunSkid(player);
                return 0;
            }
            InitPlayerTurn(player);
            return 0;
        }
        flags = player->gob_flags;
    }
    player->gob_flags = flags | OB_FLIPX;
    player->gob_xAccl = accel;
LAB_0042470a:
    /* Move, then walls, ground and a wall 24 pixels ahead (Push) */
    PlayerMoveX(player);
    if (bPlayerAutoWalk != 0) {
        return 1;
    }
    PlayerCheckWalls(pLevData,player);
    if (bWalkGroundChecked == 0) {
        onGround = PlayerFollowGround(pLevData,player);
        if (onGround == 0) {
            bWalkGroundChecked = 1;
            InitPlayerFall(player);
            return 0;
        }
    }
    bWalkGroundChecked = 1;
    bWallAhead = 0;
    TILES_CheckOneXPoint(pLevData,(GXObject *)player,(TileHitFunc *)PlayerFlagWallAhead,-0x180000);
    if (bWallAhead == 0) {
        return 1;
    }
    InitPlayerPush(player);
    return 0;
}

/* 0x4247B0
   Walk (0x15): walk (accel 0x3000, max 6 px): slopes slide, pressing the other way turns, tail/jump/tongue;
   animation advances every 9 px */
void PlayerWalk(GXPlayer *player)
{
    int value;
    uint slope;
    E_TILE slopeFlags;

    value = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
    /* Once a frame: slope, turn and action checks */
    if ((bWalkGroundChecked == 0) && (bPlayerAutoWalk == 0)) {
        if (player->gob_platform == NULL) {
            slopeFlags = aTileAttributes[value].til_flags & (TIL_SLOPE_UP_L|TIL_SLOPE_UP_R);
        }
        else {
            slopeFlags = player->gob_platform->gob_work7 & 0x600;
        }
        if (slopeFlags != 0) {
            InitPlayerSlide45(player);
            return;
        }
        if ((abPadHeld.left != '\0') && ((player->gob_flags & OB_FLIPX) != 0)) {
            InitPlayerTurn(player);
            return;
        }
        if ((abPadHeld.right != '\0') && ((player->gob_flags & OB_FLIPX) == 0)) {
            InitPlayerTurn(player);
            return;
        }
        if (abPadPressed.tail != '\0') {
            InitPlayerTailSlash(player);
            return;
        }
        if (abPadPressed.jump != '\0') {
            InitPlayerStandJumpStart(player);
            return;
        }
        if (abPadPressed.tongue != '\0') {
            InitPlayerTongueLash(player);
            return;
        }
    }
    /* Next walk frame every 9 px travelled (gob_work1 counts down by |xVel|) */
    slope = player->gob_xVel >> 0x1f;
    value = player->gob_work1 - ((player->gob_xVel ^ slope) - slope);
    player->gob_work1 = value;
    if (value < 0) {
        player->gob_currentFrameIndex++;
        player->gob_work1 = value + 0x90000;
        if (value + 0x90000 < 0) {
            player->gob_work1 = 0;
        }
    }
    PlayerWalkOrRun(player,0x3000);
}

/* 0x4248E0
   Enters Walk (max speed 6 px) */
void StartPlayerWalk(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_Walk;
    player->gob_currentFrameIndex = 0;
    /* work1 = distance to the next animation frame */
    player->gob_work1 = 0;
    player->gob_currentFrameGroup = 0x25;
    player->gob_maxxVel = 0x60000;
    player->gob_work0 = 2;
    /* work2 = direction right was held at the start */
    player->gob_work2 = (uint)(byte)abPadHeld.right;
    PlayerWalk(player);
}

/* 0x424940
   Begin of Walk (0x15): starts walking with xVel +-3 px towards the held direction */
void InitPlayerWalk(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_xVel = (-(uint)(abPadHeld.left == '\0') & 0x60000) - 0x30000;
    StartPlayerWalk(player);
}

/* 0x424980
   Tail -> TailSlash, jump -> StandJumpStart, tongue -> TongueLash; 1 = state changed */
int PlayerCheckGroundActions(GXPlayer *player)
{
    if (abPadPressed.tail != '\0') {
        InitPlayerTailSlash(player);
        return 1;
    }
    if (abPadPressed.jump != '\0') {
        InitPlayerStandJumpStart(player);
        return 1;
    }
    if (abPadPressed.tongue == '\0') {
        return 0;
    }
    InitPlayerTongueLash(player);
    return 1;
}

/* 0x4249E0
   Run (0x16): run (accel 0x8000): jump RunJumpStart, tongue TongueLash, tail TailSlash; animation advances
   every 11 px */
void PlayerRun(GXPlayer *player)
{
    uint sign;
    int dist;

    if ((bWalkGroundChecked == 0) && (bPlayerAutoWalk == 0)) {
        if (abPadPressed.jump != '\0') {
            InitPlayerRunJumpStart(player);
            return;
        }
        if (abPadPressed.tongue != '\0') {
            InitPlayerTongueLash(player);
            return;
        }
        if (abPadPressed.tail != '\0') {
            InitPlayerTailSlash(player);
            return;
        }
    }
    /* Next run frame every 11 px travelled */
    sign = player->gob_xVel >> 0x1f;
    dist = player->gob_work1 - ((player->gob_xVel ^ sign) - sign);
    player->gob_work1 = dist;
    if (dist < 0) {
        player->gob_currentFrameIndex++;
        player->gob_work1 = dist + 0xb0000;
        if (dist + 0xb0000 < 0) {
            player->gob_work1 = 0;
        }
    }
    player->gob_work0 = 0;
    PlayerWalkOrRun(player,0x8000);
}

/* 0x424AA0
   Begin of Run (0x16): run animation (group 0x26), max speed 9 px */
void InitPlayerRun(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_Run;
    player->gob_currentFrameGroup = 0x26;
    player->gob_maxxVel = 0x90000;
    PlayerRun(player);
}

/* 0x424AE0
   StandJumpStart (0x29): 2 crouch frames barely moving, then StandJump */
void PlayerStandJumpStart(GXPlayer *player)
{
    int value;

    if (player->gob_work0 == 0) {
        player->gob_work0 = 0;
        value = player->gob_currentFrameIndex + 1;
        player->gob_currentFrameIndex = value;
        if (value == 2) {
            InitPlayerStandJump(player);
            return;
        }
    }
    else {
        player->gob_work0 = player->gob_work0 + -1;
    }
    /* Move only one unit while crouching */
    value = player->gob_xVel;
    player->gob_xVel = (uint)(0 < value) - (uint)(value < 0);
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    player->gob_xVel = value;
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        InitPlayerStandJump(player);
    }
}

/* 0x424B80
   Begin of StandJumpStart (0x29): jump crouch (group 0x27 frame 0), air speed limit iAirMaxXVel */
void InitPlayerStandJumpStart(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_StandJumpStart;
    player->gob_currentFrameIndex = 0;
    player->gob_currentFrameGroup = 0x27;
    player->gob_maxxVel = iAirMaxXVel;
    player->gob_work0 = 0;
    player->gob_yVel = -1;
    PlayerStandJumpStart(player);
}

/* 0x424BD0
   StandJump (0x0C): rising: holding jump keeps yVel at gob_work1 for gob_work0 frames; air tail/tongue, bounce
   dive, water re-jump; falls (Fall) once yVel passes -4 px (-2 in water); wall grab, tile breaking, landing */
void PlayerStandJump(GXPlayer *player)
{
    int value;
    uint broke;
    bool noDive;

    PlayerEaseUpright(player);
    /* Jump held (or forced by gob_work2): keep the rise speed */
    if ((abPadHeld.jump == '\0') && (player->gob_work2 == 0)) {
        player->gob_work0 = 0;
    }
    else {
        if (player->gob_work0 == 0) {
            if (player->gob_work2 == 0) goto LAB_00424c28;
        }
        else {
            player->gob_work0 = player->gob_work0 + -1;
        }
        player->gob_yVel = player->gob_work1;
    }
LAB_00424c28:
    if (player->gob_work2 != 0) {
        player->gob_work2 = player->gob_work2 + -1;
    }
    value = PlayerCheckAirActions(player);
    if (value == 0) {
        if (player->gob_work3 == 0) {
            player->gob_work3 = -1;
            noDive = true;
        }
        else {
            value = PlayerCheckBounceDive(player);
            noDive = value == 0;
        }
        if (noDive) {
            value = PlayerInWater(player);
            if ((value != 0) && (abPadPressed.jump != '\0')) {
                InitPlayerStandJump(player);
                return;
            }
            value = PlayerInWater(player);
            /* Top of the jump: fall */
            if ((int)((-(uint)(value == 0) & 0x20000) - 0x40000) < player->gob_yVel) {
                InitPlayerFall(player);
                return;
            }
            PlayerAirSteer(player,0x10000);
            PlayerMoveX(player);
            iWallHitPoints = 0;
            PlayerCheckWalls(pLevData,player);
            value = PlayerTryGrabWall(player);
            if (value == 0) {
                PlayerMoveY(player);
                /* Head hit a breakable tile */
                broke = PlayerBreakTilesAtHotspots(player);
                if (broke != 0) {
                    PlayerHitFloorOrCeiling(player);
                    StartPlayerFall(player);
                    return;
                }
                TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
                PlayerCheckSplash(player);
                value = PlayerCheckBounceRequest(player);
                if ((value == 0) && (value = PlayerCheckLanding(player), value != 0)) {
                    InitPlayerStopFall(player);
                }
            }
        }
    }
}

/* 0x424D80
   Enters StandJump: yVel -0xC3333 (-0xE0000 with bJumpPowerUp), takes the platform speed */
void StartPlayerStandJump(GXPlayer *player)
{
    int jumpVel;
    bool bNormal;
    int platOldX;
    int platX;
    GXObject *platform;

    PlayerBeginState(player);
    player->gob_state = PS_StandJump;
    player->gob_currentFrameGroup = 0x27;
    player->gob_currentFrameIndex = 2;
    player->gob_maxxVel = iAirMaxXVel;
    /* work0 = frames the speed in work1 is held while jump is held; work3 is never counted down */
    player->gob_work0 = (-(uint)(bJumpPowerUp == 0) & 0xfffffffd) + 8;
    bNormal = bJumpPowerUp == 0;
    player->gob_work3 = 2;
    player->gob_work2 = 0;
    /* 12.2 pixels per tick up, 14 with the jump power-up */
    platform = player->gob_platform;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    jumpVel = (-(uint)bNormal & 0x1cccd) - 0xe0000;
    player->gob_yVel = jumpVel;
    if (platform != NULL) {
        /* Takes the speed of the platform along */
        platX = platform->gob_xpos;
        platOldX = platform->gob_xold;
        player->gob_platform = NULL;
        player->gob_xVel += (platX - platOldX);
    }
    player->gob_work1 = jumpVel;
    abPadPressed.jump = '\0';
}

/* 0x424E50
   Begin of StandJump (0x0C): standing jump: StartPlayerStandJump */
void InitPlayerStandJump(GXPlayer *player)
{
    PlayerBeginState(player);
    StartPlayerStandJump(player);
    PlayerStandJump(player);
}

/* 0x424E80
   Fall (0x0D): falling: air steering, air actions, bounce dive, wall grab; gob_work1 counts down to the
   falling frame; lands in StopFall */
void PlayerFall(GXPlayer *player)
{
    int value;
    uint broke;
    bool noDive;

    noDive = true;
    value = PlayerInWater(player);
    if (((value != 0) && (value = PlayerCheckBounceDive(player), value == 0)) && (abPadPressed.jump != '\0')) {
        InitPlayerStandJumpStart(player);
        return;
    }
    PlayerEaseUpright(player);
    value = PlayerCheckAirActions(player);
    if (value != 0) {
        return;
    }
    if ((player->gob_work1 != 0) && (value = player->gob_work1 + -1, player->gob_work1 = value, value == 0)) {
        player->gob_currentFrameGroup = 0x27;
        player->gob_currentFrameIndex = 3;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (player->gob_work0 != 0) {
        /* Still going up (gob_work0): switch to the falling frame once yVel > 2 px */
        if (0x20000 < player->gob_yVel) {
            player->gob_work0 = 0;
            player->gob_work1 = 0;
            player->gob_currentFrameGroup = 0x27;
            player->gob_currentFrameIndex = 4;
            GOB_KeepOutOfTiles((GXObject *)player);
        }
        if (player->gob_work0 != 0) goto LAB_00424f5a;
    }
    value = PlayerCheckBounceDive(player);
    noDive = value == 0;
LAB_00424f5a:
    if (noDive) {
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        value = PlayerTryGrabWall(player);
        if (value == 0) {
            PlayerMoveY(player);
            if ((player->gob_yVel < 0) && (broke = PlayerBreakTilesAtHotspots(player), broke != 0)) {
                player->gob_yVel = 0;
            }
            bLandedOnTile = 0;
            TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
            PlayerNudgeOffLedge(player);
            PlayerCheckSplash(player);
            value = PlayerCheckBounceRequest(player);
            if ((value == 0) && (value = PlayerCheckLanding(player), value != 0)) {
                InitPlayerStopFall(player);
            }
        }
    }
}

/* 0x425030
   Enters Fall (gravity 0x14000, max fall 0xE0000) */
void StartPlayerFall(GXPlayer *player)
{
    int maxXVel;

    PlayerBeginState(player);
    player->gob_state = PS_Fall;
    /* work1 = frames until the falling picture; work0 = 1: first frame */
    player->gob_work1 = 2;
    maxXVel = iAirMaxXVel;
    player->gob_yAccl = 0x14000;
    player->gob_maxxVel = maxXVel;
    player->gob_work0 = 1;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    GOB_KeepOutOfTiles((GXObject *)player);
    abPadPressed.jump = '\0';
    if (bPlayingDemo != 0) {
        PlayerFall(player);
    }
}

/* 0x4250B0
   Begin of Fall (0x0D): short fall (group 0x27 frame 4): StartPlayerFall */
void InitPlayerFall(GXPlayer *player)
{
    player->gob_currentFrameGroup = 0x27;
    player->gob_currentFrameIndex = 4;
    StartPlayerFall(player);
}

/* 0x4250D0
   Falling (0x10): long fall with the falling animation; gob_work1 counts down to the scream (voice 0xd); a
   hard landing (gob_work1 < 0) is StopFalling */
void PlayerFalling(GXPlayer *player)
{
    int value;
    int frameTime;
    uint broke;

    value = PlayerInWater(player);
    if ((value != 0) && (abPadPressed.jump != '\0')) {
        InitPlayerStandJumpStart(player);
        return;
    }
    value = player->gob_work1 + -1;
    player->gob_work1 = value;
    if (value == 0) {
        SND_VoicePlay(0xd);
    }
    PlayerEaseUpright(player);
    value = PlayerCheckAirActions(player);
    if (value == 0) {
        value = PlayerCheckBounceDive(player);
        if (value == 0) {
            value = player->gob_work0;
            frameTime = value + 0x5556;
            player->gob_work0 = frameTime;
            if (0xffff < frameTime) {
                player->gob_work0 = value + -0xaaaa;
                player->gob_currentFrameIndex++;
            }
            PlayerAirSteer(player,0x10000);
            PlayerMoveX(player);
            iWallHitPoints = 0;
            PlayerCheckWalls(pLevData,player);
            value = PlayerTryGrabWall(player);
            if (value == 0) {
                PlayerMoveY(player);
                if (player->gob_yVel < 0) {
                    broke = PlayerBreakTilesAtHotspots(player);
                    if (broke != 0) {
                        player->gob_yVel = 0;
                    }
                }
                bLandedOnTile = 0;
                TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
                PlayerNudgeOffLedge(player);
                PlayerCheckSplash(player);
                value = PlayerCheckBounceRequest(player);
                if (value == 0) {
                    value = PlayerCheckLanding(player);
                    if (value != 0) {
                        /* Landed before the scream: soft landing */
                        if (-1 < player->gob_work1) {
                            InitPlayerStopFall(player);
                            return;
                        }
                        InitPlayerStopFalling(player);
                    }
                }
            }
        }
    }
}

/* 0x425250
   Enters Falling (long fall, gravity 0x14000) */
void StartPlayerFalling(GXPlayer *player)
{
    int maxXVel;

    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_Falling;
    player->gob_currentFrameGroup = 0x30;
    /* work1 = frames until the scream; below 0 = hard landing */
    player->gob_work1 = 0x14;
    maxXVel = iAirMaxXVel;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    player->gob_maxxVel = maxXVel;
    GOB_KeepOutOfTiles((GXObject *)player);
}

/* 0x4252B0
   Begin of Falling (0x10): long fall: StartPlayerFalling */
void InitPlayerFalling(GXPlayer *player)
{
    PlayerBeginState(player);
    StartPlayerFalling(player);
    PlayerFalling(player);
}

/* 0x4252E0
   JumpSwallow (0x13): air swallow; starts the pending power-up animation when it ends, lands or bounces */
void PlayerJumpSwallow(GXPlayer *player)
{
    int value;

    if (((abPadPressed.tail != '\0') || ((abPadPressed.jump != '\0' && (value = PlayerInWater(player), value != 0)))) && (abPadPressed.tongue == '\0')) {
        PlayerStartPowerUpAnim();
        if (abPadPressed.jump == '\0') {
            /* Tail or a jump in water ends it, the power-up starts at once */
            InitPlayerJumpTailWhack(player);
            return;
        }
        InitPlayerFall(player);
        return;
    }
    PlayerEaseUpright(player);
    value = PlayerTryGrabFaceWall(player);
    if (((value == 0) && (value = PlayerCheckAirTail(player), value == 0)) && (value = PlayerCheckBounceDive(player), value == 0)) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        /* Next frame every 4 ticks */
        if (3 < value) {
            player->gob_work0 = 0;
            if (player->gob_currentFrameIndex == 0) {
                PlayerStartPowerUpAnim();
                InitPlayerFall(player);
                return;
            }
            player->gob_currentFrameIndex++;
            GOB_KeepOutOfTiles((GXObject *)player);
        }
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        value = PlayerCheckBounceRequest(player);
        if (value != 0) {
            PlayerStartPowerUpAnim();
            return;
        }
        value = PlayerCheckLanding(player);
        if (value != 0) {
            PlayerStartPowerUpAnim();
            InitPlayerStopFall(player);
        }
    }
}

/* 0x425460
   Begin of JumpSwallow (0x13): air swallow (group 0x3a): PlayerSwallowEatenObject */
void InitPlayerJumpSwallow(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_JumpSwallow;
    player->gob_currentFrameGroup = 0x3a;
    PlayerSwallowEatenObject();
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerJumpSwallow(player);
}

/* 0x4254B0
   JumpTongueLash (0x12): air tongue: breath or spit, holds an eaten object; 5 frames then JumpSwallow or Fall;
   landing or bouncing swallows at once */
void PlayerJumpTongueLash(GXPlayer *player)
{
    int value;

    if (((abPadPressed.tail != '\0') || ((abPadPressed.jump != '\0' && (value = PlayerInWater(player), value != 0)))) && (abPadPressed.tongue == '\0')) {
        PlayerClearMouthFull();
        if (pEatenObject != NULL) {
            InitPlayerJumpSwallow(player);
            return;
        }
        if (abPadPressed.jump != '\0') {
            /* BUG: no return here, so the tail whack below starts as well */
            InitPlayerFall(player);
        }
        InitPlayerJumpTailWhack(player);
        return;
    }
    PlayerEaseUpright(player);
    value = PlayerTryGrabFaceWall(player);
    if (((value == 0) && (value = PlayerCheckAirTail(player), value == 0)) && (value = PlayerCheckBounceDive(player), value == 0)) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (1 < value) {
            player->gob_work0 = 0;
            if (player->gob_currentFrameIndex == 4) {
                PlayerClearMouthFull();
                if (pEatenObject == NULL) {
                    InitPlayerFall(player);
                    return;
                }
                InitPlayerJumpSwallow(player);
                return;
            }
            player->gob_currentFrameIndex++;
            GOB_KeepOutOfTiles((GXObject *)player);
            PlayerBreatheOrSpit(player);
        }
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        value = PlayerCheckBounceRequest(player);
        if (value == 0) {
            value = PlayerCheckLanding(player);
            if (value != 0) {
                if (pEatenObject != NULL) {
                    PlayerSwallowEatenObject();
                    PlayerStartPowerUpAnim();
                }
                InitPlayerStopFall(player);
            }
        }
        else if (pEatenObject != NULL) {
            PlayerSwallowEatenObject();
            PlayerStartPowerUpAnim();
            PlayerHoldEatenObject(player);
            return;
        }
    }
    PlayerHoldEatenObject(player);
}

/* 0x425690
   Begin of JumpTongueLash (0x12): air tongue (group 0x39) */
void InitPlayerJumpTongueLash(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    player->gob_state = PS_JumpTongueLash;
    player->gob_currentFrameGroup = 0x39;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerJumpTongueLash(player);
}

/* 0x4256E0
   JumpTongueLashUp (0x14): upward air tongue: stops when the tip hits a solid ceiling; frames 2-10, then
   JumpSwallow or Fall */
void PlayerJumpTongueLashUp(GXPlayer *player)
{
    int value;
    FrameInfo fi;

    if (((abPadPressed.jump != '\0') && (value = PlayerInWater(player), value != 0)) || ((abPadPressed.tail != '\0' && (abPadPressed.tongue == '\0')))) {
        PlayerClearMouthFull();
        if (pEatenObject != NULL) {
            InitPlayerJumpSwallow(player);
            return;
        }
        if (abPadPressed.jump == '\0') {
            InitPlayerJumpTailWhack(player);
            return;
        }
        InitPlayerFall(player);
        return;
    }
    PlayerEaseUpright(player);
    value = CLD_ComputeAngleEdges((GXObject *)player,&fi);
    /* Tongue tip inside a solid tile: stop */
    if (value != 0) {
        M1_GetAttributeFlagsAt(player->gob_xpos + -0xc0000,fi.fi_top);
        value = M1_IsInsideSolidAt(player->gob_xpos + -0xc0000,fi.fi_top);
        if ((value != 0) || (value = M1_IsInsideSolidAt(player->gob_xpos + 0xc0000,fi.fi_top), value != 0))
        goto LAB_004258b6;
    }
    value = PlayerTryGrabFaceWall(player);
    if ((value == 0) && ((value = PlayerCheckAirTail(player), value == 0 && (value = PlayerCheckBounceDive(player), value == 0)))) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (1 < value) {
            player->gob_work0 = 0;
            if (player->gob_currentFrameIndex == 10) {
LAB_004258b6:
                PlayerClearMouthFull();
                if (pEatenObject == NULL) {
                    InitPlayerFall(player);
                    return;
                }
                InitPlayerJumpSwallow(player);
                return;
            }
            player->gob_currentFrameIndex++;
            GOB_KeepOutOfTiles((GXObject *)player);
            PlayerBreatheOrSpit(player);
        }
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        value = PlayerCheckBounceRequest(player);
        if (value == 0) {
            value = PlayerCheckLanding(player);
            if (value != 0) {
                if (pEatenObject != NULL) {
                    PlayerSwallowEatenObject();
                    PlayerStartPowerUpAnim();
                }
                InitPlayerStopFall(player);
            }
        }
        else if (pEatenObject != NULL) {
            PlayerSwallowEatenObject();
            PlayerStartPowerUpAnim();
        }
    }
    PlayerHoldEatenObject(player);
}

/* 0x425930
   Begin of JumpTongueLashUp (0x14): air tongue straight up (group 0x37 frame 2) */
void InitPlayerJumpTongueLashUp(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_work0 = 0;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    player->gob_state = PS_JumpTongueLashUp;
    player->gob_currentFrameGroup = 0x37;
    player->gob_currentFrameIndex = 2;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerJumpTongueLashUp(player);
}

/* 0x425980
   JumpTailWhack (0x11): air tail whip: tail hitboxes on, breaks tiles, face-wall grab, air tongue, bounce
   dive; 5 frames then Fall; landing goes on as TailSlash */
void PlayerJumpTailWhack(GXPlayer *player)
{
    int value;

    if ((abPadPressed.tongue != '\0') && (abPadPressed.tail == '\0')) {
        InitPlayerJumpTongueLash(player);
        return;
    }
    if (((abPadPressed.jump != '\0') && (abPadPressed.tail == '\0')) && (value = PlayerInWater(player), value != 0)) {
        InitPlayerFall(player);
        return;
    }
    bAltHitboxActive = 1;
    PlayerEaseUpright(player);
    value = PlayerTryGrabFaceWall(player);
    if (((value == 0) && (value = PlayerCheckAirTongue(player), value == 0)) && (value = PlayerCheckBounceDive(player), value == 0)) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (1 < value) {
            player->gob_work0 = 0;
            if (player->gob_currentFrameIndex == 4) {
                InitPlayerFall(player);
                return;
            }
            player->gob_currentFrameIndex++;
            GOB_KeepOutOfTiles((GXObject *)player);
            PlayerBreakTilesAtHotspots(player);
        }
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        PlayerMoveY(player);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
        PlayerCheckSplash(player);
        value = PlayerCheckBounceRequest(player);
        if ((value == 0) && (value = PlayerCheckLanding(player), value != 0)) {
            StartPlayerTailSlash(player);
        }
    }
}

/* 0x425AF0
   Begin of JumpTailWhack (0x11): air tail whip (group 0x3b): voice 0x47 or whip sound 0x66 */
void InitPlayerJumpTailWhack(GXPlayer *player)
{
    int voiced;

    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_JumpTailWhack;
    player->gob_currentFrameGroup = 0x3b;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    voiced = SND_VoicePlayIfEnabled(0x47);
    if (voiced == 0) {
        iPlayerSoundRequest = 0x66;
    }
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerJumpTailWhack(player);
}

/* 0x425B60
   StopFall (0x2A): landing frames; any input walks on (InitPlayerWalk sorts it out), else Stand */
void PlayerStopFall(GXPlayer *player)
{
    if ((((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) || (abPadPressed.jump != '\0')) || ((abPadPressed.tail != '\0' || (abPadPressed.tongue != '\0')))) {
        InitPlayerWalk(player);
        return;
    }
    if (player->gob_work0 == 0) {
        player->gob_work0 = 0;
        if (player->gob_currentFrameIndex == 6) {
            InitPlayerStand(player);
            return;
        }
        player->gob_currentFrameIndex++;
    }
    else {
        player->gob_work0 = player->gob_work0 + -1;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    PlayerFollowGround(pLevData,player);
}

/* 0x425C10
   Begin of StopFall (0x2A): landing (group 0x27 frame 6): stops, upright, dust puffs after a jump,
   bPlayerLanded */
void InitPlayerStopFall(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_yVel = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_StopFall;
    player->gob_maxxVel = 0x90000;
    player->gob_work0 = 0;
    PlayerResetAngleAndScale(player);
    bPlayerLanded = 1;
    if (player->gob_currentFrameGroup == 0x27) {
        EFECT_AddPuff(player->gob_xpos + 0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
        EFECT_AddPuff(player->gob_xpos + -0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
    }
    player->gob_currentFrameGroup = 0x27;
    player->gob_currentFrameIndex = 6;
    PlayerFollowGround(pLevData,player);
    PlayerStopFall(player);
}

/* 0x425CF0
   StopFalling (0x2D): hard landing, 4 half-speed frames; any input walks on, else Stand */
void PlayerStopFalling(GXPlayer *player)
{
    int frameTime;
    int value;

    if ((((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) || (abPadPressed.jump != '\0')) || ((abPadPressed.tail != '\0' || (abPadPressed.tongue != '\0')))) {
        InitPlayerWalk(player);
        return;
    }
    value = player->gob_work0;
    frameTime = value + 0x8000;
    player->gob_work0 = frameTime;
    if (0xffff < frameTime) {
        player->gob_work0 = value + -0x8000;
        if (player->gob_currentFrameIndex == 3) {
            InitPlayerStand(player);
            return;
        }
        player->gob_currentFrameIndex++;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    PlayerFollowGround(pLevData,player);
}

/* 0x425DA0
   Begin of StopFalling (0x2D): hard landing after a long fall (group 0x2f): stops, dust puffs, voice 0xf,
   bPlayerLanded */
void InitPlayerStopFalling(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_yVel = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_StopFalling;
    player->gob_currentFrameGroup = 0x2f;
    player->gob_maxxVel = 0x90000;
    PlayerResetAngleAndScale(player);
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    bPlayerLanded = 1;
    PlayerFollowGround(pLevData,player);
    EFECT_AddPuff(player->gob_xpos + 0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
    EFECT_AddPuff(player->gob_xpos + -0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
    SND_VoicePlay(0xf);
    PlayerStopFalling(player);
}

/* 0x425E80
   RunJumpStart (0x2B): 2 crouch frames at running speed, then RunJump */
void PlayerRunJumpStart(GXPlayer *player)
{
    int value;

    if (player->gob_work0 == 0) {
        player->gob_work0 = 0;
        value = player->gob_currentFrameIndex + 1;
        player->gob_currentFrameIndex = value;
        if (value == 2) {
            InitPlayerRunJump(player);
            return;
        }
    }
    else {
        player->gob_work0 = player->gob_work0 + -1;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        InitPlayerRunJump(player);
    }
}

/* 0x425EF0
   Begin of RunJumpStart (0x2B): running jump crouch (group 0x28 frame 0), max xVel 9 px */
void InitPlayerRunJumpStart(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_RunJumpStart;
    player->gob_currentFrameGroup = 0x28;
    player->gob_currentFrameIndex = 0;
    player->gob_maxxVel = 0x90000;
    player->gob_work0 = 2;
    player->gob_yVel = -1;
    PlayerRunJumpStart(player);
}

/* 0x425F40
   RunJump (0x0E): running-jump rise; as PlayerStandJump but falls into RunFall and lands in RunStopFall */
void PlayerRunJump(GXPlayer *player)
{
    int value;
    uint broke;
    bool noDive;

    PlayerEaseUpright(player);
    if (abPadHeld.jump == '\0') {
        player->gob_work0 = 0;
    }
    else {
        /* Holding jump keeps the start speed for work0 ticks */
        if (player->gob_work0 != 0) {
            player->gob_work0 = player->gob_work0 + -1;
            player->gob_yVel = player->gob_work1;
        }
    }
    value = PlayerCheckAirActions(player);
    if (value == 0) {
        /* No dive in the first tick */
        if (player->gob_work3 == 0) {
            player->gob_work3 = -1;
            noDive = true;
        }
        else {
            value = PlayerCheckBounceDive(player);
            noDive = value == 0;
        }
        if (noDive) {
            value = PlayerInWater(player);
            if ((int)((-(uint)(value == 0) & 0x20000) - 0x40000) < player->gob_yVel) {
                /* Slower than 2 px per tick (4 in water): start to fall */
                InitPlayerRunFall(player);
                return;
            }
            value = PlayerInWater(player);
            if ((value != 0) && (abPadPressed.jump != '\0')) {
                /* In water he can jump again and again */
                InitPlayerRunJump(player);
                return;
            }
            PlayerAirSteer(player,0x10000);
            PlayerMoveX(player);
            iWallHitPoints = 0;
            PlayerCheckWalls(pLevData,player);
            value = PlayerTryGrabWall(player);
            if (value == 0) {
                PlayerMoveY(player);
                broke = PlayerBreakTilesAtHotspots(player);
                if (broke != 0) {
                    PlayerHitFloorOrCeiling(player);
                    InitPlayerRunFall(player);
                    return;
                }
                TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
                PlayerCheckSplash(player);
                value = PlayerCheckBounceRequest(player);
                if (value == 0) {
                    value = PlayerCheckLanding(player);
                    if (value != 0) {
                        InitPlayerRunStopFall(player);
                    }
                }
            }
        }
    }
}

/* 0x4260C0
   Begin of RunJump (0x0E): running jump: yVel -14 px (-15.5 with bJumpPowerUp), held for 7 frames (10 with the
   power-up); adds the speed of the platform left behind */
void InitPlayerRunJump(GXPlayer *player)
{
    int value;
    int platXOld;
    GXObject *platform;

    PlayerBeginState(player);
    player->gob_state = PS_RunJump;
    player->gob_currentFrameGroup = 0x28;
    player->gob_currentFrameIndex = 2;
    player->gob_maxxVel = iRunAirMaxXVel;
    /* work0 = frames the speed in work1 is held while jump is held; work3 is never counted down */
    player->gob_work0 = (-(uint)(bJumpPowerUp == 0) & 0xfffffffd) + 10;
    value = bJumpPowerUp;
    player->gob_yAccl = 0x14000;
    player->gob_work3 = 2;
    player->gob_maxyVel = 0xe0000;
    value = (-(uint)(value == 0) & 0x18000) - 0xe0000;
    player->gob_yVel = value;
    player->gob_work1 = value;
    platform = player->gob_platform;
    if (platform != NULL) {
        value = platform->gob_xpos;
        platXOld = platform->gob_xold;
        player->gob_platform = NULL;
        player->gob_xVel += (value - platXOld);
    }
    /* Eat the jump press so the water re-jump does not fire at once */
    abPadPressed.jump = '\0';
    PlayerRunJump(player);
}

/* 0x426180
   RunFall (0x0F): running-jump fall; lands in RunStopFall */
void PlayerRunFall(GXPlayer *player)
{
    int value;
    bool noDive;

    noDive = true;
    PlayerEaseUpright(player);
    value = PlayerInWater(player);
    if ((value != 0) && (abPadPressed.jump != '\0')) {
        InitPlayerRunJumpStart(player);
        return;
    }
    value = PlayerCheckAirActions(player);
    if (value != 0) {
        return;
    }
    if (player->gob_work0 != 0) {
        /* work0 = still in the slow part at the top. No dive there */
        if (0x20000 < player->gob_yVel) {
            player->gob_work0 = 0;
            player->gob_currentFrameIndex = 4;
            GOB_KeepOutOfTiles((GXObject *)player);
        }
        if (player->gob_work0 != 0) goto LAB_00426212;
    }
    value = PlayerCheckBounceDive(player);
    noDive = value == 0;
LAB_00426212:
    if (noDive) {
        PlayerAirSteer(player,0x10000);
        PlayerMoveX(player);
        iWallHitPoints = 0;
        PlayerCheckWalls(pLevData,player);
        value = PlayerTryGrabWall(player);
        if (value == 0) {
            PlayerMoveY(player);
            bLandedOnTile = 0;
            TILES_CheckYTileClid(pLevData,(GXObject *)player,(TileHitFunc *)PlayerHitFloorOrCeiling);
            PlayerNudgeOffLedge(player);
            PlayerCheckSplash(player);
            value = PlayerCheckBounceRequest(player);
            if ((value == 0) && (value = PlayerCheckLanding(player), value != 0)) {
                InitPlayerRunStopFall(player);
            }
        }
    }
}

/* 0x4262C0
   Begin of RunFall (0x0F): fall after a running jump (group 0x28 frame 3), keeps iRunAirMaxXVel */
void InitPlayerRunFall(GXPlayer *player)
{
    int maxXVel;

    PlayerBeginState(player);
    player->gob_state = PS_RunFall;
    player->gob_currentFrameGroup = 0x28;
    player->gob_currentFrameIndex = 3;
    maxXVel = iRunAirMaxXVel;
    player->gob_yAccl = 0x14000;
    player->gob_maxxVel = maxXVel;
    player->gob_work0 = 1;
    player->gob_yAccl = 0x14000;
    player->gob_maxyVel = 0xe0000;
    GOB_KeepOutOfTiles((GXObject *)player);
    PlayerRunFall(player);
}

/* 0x426330
   RunStopFall (0x2C): running landing frames 5-7; any input runs on, else Stand */
void PlayerRunStopFall(GXPlayer *player)
{
    int frame;

    if ((((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) || (abPadPressed.jump != '\0')) || ((abPadPressed.tail != '\0' || (abPadPressed.tongue != '\0')))) {
        InitPlayerRun(player);
        return;
    }
    if (player->gob_work0 == 0) {
        player->gob_work0 = 3;
        frame = player->gob_currentFrameIndex + 1;
        player->gob_currentFrameIndex = frame;
        if (frame == 8) {
            InitPlayerStand(player);
            return;
        }
    }
    else {
        player->gob_work0 = player->gob_work0 + -1;
    }
    PlayerFollowGround(pLevData,player);
}

/* 0x4263B0
   Begin of RunStopFall (0x2C): running landing (group 0x28 frame 5): keeps speed while a direction is held,
   dust puffs, bPlayerLanded */
void InitPlayerRunStopFall(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_RunStopFall;
    player->gob_currentFrameGroup = 0x28;
    player->gob_yVel = 0;
    player->gob_currentFrameIndex = 5;
    player->gob_maxxVel = 0x90000;
    player->gob_work0 = 3;
    PlayerResetAngleAndScale(player);
    if ((abPadHeld.left == '\0') && (abPadHeld.right == '\0')) {
        player->gob_xVel = 0;
        player->gob_xAccl = 0;
    }
    bPlayerLanded = 1;
    PlayerFollowGround(pLevData,player);
    EFECT_AddPuff(player->gob_xpos + 0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
    EFECT_AddPuff(player->gob_xpos + -0xa0000,player->gob_ypos,player->gob_flags & OB_FLIPX, player->gob_angle,player->gob_flags & OB_LAYER_MASK);
    PlayerRunStopFall(player);
}

/* 0x4264A0
   FaceSkew (0x31): unused (empty) */
void PlayerFaceSkew(GXPlayer *player)
{
}

/* 0x4264B0
   Begin of FaceSkew (0x31): unused (empty) */
void InitPlayerFaceSkew(GXPlayer *player)
{
}

/* 0x4264C0
   FaceTurn (0x32): rotates towards the held direction by up to 0x100000 a frame, keeping on the wall; done ->
   FaceStick */
void PlayerFaceTurn(GXPlayer *player)
{
    int step;
    int value;
    uint diff;

    PlayerFollowFacePlatform(player);
    if (player->gob_work0 == 0) {
        if (abPadHeld.right == '\0') {
            if (abPadHeld.left == '\0') {
                if (abPadHeld.down == '\0') {
                    if (abPadHeld.up != '\0') {
                        iFaceTurnTarget = 0;
                    }
                }
                else {
                    iFaceTurnTarget = 0x800000;
                }
            }
            else {
                iFaceTurnTarget = 0xc00000;
            }
        }
        else {
            iFaceTurnTarget = 0x400000;
        }
    }
    value = player->gob_angle;
    /* Turn the short way, at most 0x10 of 0x100 per tick */
    diff = iFaceTurnTarget - value;
    step = (diff ^ (int)diff >> 0x1f) - ((int)diff >> 0x1f);
    if (0x800000 < step) {
        diff = -diff;
    }
    if (0xfffff < step) {
        step = 0x100000;
    }
    if ((int)diff < 1) {
        player->gob_angle = value - step;
    }
    else {
        player->gob_angle = step + value;
    }
    player->gob_angle &= 0xff0000;
    /* A side hangs over the edge of the wall: move 4 px back */
    value = PlayerFaceLeftCovered(player);
    if (value == 0) {
        player->gob_xpos += 0x40000;
    }
    value = PlayerFaceRightCovered(player);
    if (value == 0) {
        player->gob_xpos = player->gob_xpos + -0x40000;
    }
    value = PlayerFaceTopCovered(player);
    if (value == 0) {
        player->gob_ypos += 0x40000;
    }
    value = PlayerFaceBottomCovered(player);
    if (value == 0) {
        player->gob_ypos = player->gob_ypos + -0x40000;
    }
    /* At every quarter turn: is he still on the wall? */
    if ((player->gob_angle & 0x3f0000U) == 0) {
        value = PlayerOnFaceWall(player);
        if (value == 0) {
            InitPlayerFaceCrawlToAir(player);
        }
    }
    if (player->gob_angle == iFaceTurnTarget) {
        InitPlayerFaceStick(player);
    }
    bDrawFaceShadow = 1;
}

/* 0x426620
   Begin of FaceTurn (0x32): turn on a face wall; without a direction held turns 45 degrees */
void InitPlayerFaceTurn(GXPlayer *player)
{
    PlayerBeginState(player);
    iFaceTurnStart = player->gob_angle;
    player->gob_state = PS_FaceTurn;
    player->gob_work0 = 0;
    if ((((abPadHeld.left == '\0') && (abPadHeld.right == '\0')) && (abPadHeld.up == '\0')) && (abPadHeld.down == '\0')) {
        iFaceTurnTarget = player->gob_angle + 0x200000U & 0xff0000;
    }
    PlayerFaceTurn(player);
}

/* 0x426690
   FaceStick (0x2E): face-wall crawl: the facing angle decides which direction is forward (diagonals at 2/3
   speed); crawl 5 px, 7 px with run; other directions turn (FaceTurn); jump leaves, tongue FaceTongueLash,
   tail FaceSpin; idle animation 0x48 */
void PlayerFaceStick(GXPlayer *player)
{
    int bOnWall;
    int speed;
    int newIdleTime;
    int bCoveredX;
    int bCoveredY;
    int newFrameTime;
    int newFrame;
    int frameRate;
    int dy;
    int dx;
    int frameTime;
    int frameStep;
    int angle;
    int idleTime;
    int xOld;
    int yOld;
    bool moving;

    PlayerFollowFacePlatform(player);
    bOnWall = PlayerOnFaceWall(player);
    if (bOnWall == 0) {
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if ((abPadPressed.jump != '\0') && (abPadHeld.up == '\0')) {
        InitPlayerFaceCrawlToAir(player);
        return;
    }
    if (abPadPressed.tongue != '\0') {
        InitPlayerFaceTongueLash(player);
        return;
    }
    if (abPadPressed.tail != '\0') {
        InitPlayerFaceSpin(player);
        return;
    }
    /* Forward = facing; up/down at angle 0x400000 etc. turn instead */
    moving = false;
    dx = 0;
    dy = 0;
    frameStep = 0;
    frameTime = 0;
    speed = (-(uint)(abPadHeld.run == '\0') & 0xfffe0000) + 0x70000;
    angle = player->gob_angle;
    frameRate = (-(uint)(abPadHeld.run == '\0') & 0xffffe000) + 0xd000;
    if (angle < 0x400001) {
        if (angle == 0x400000) {
            if (abPadHeld.right == '\0') {
                if ((abPadHeld.up != '\0') || (abPadHeld.down != '\0')) goto LAB_00426b38;
                moving = true;
                if (abPadHeld.left != '\0') {
                    frameStep = -1;
                    dx = -speed;
                    frameTime = frameRate;
                }
            }
            else {
                moving = true;
                frameStep = 1;
                if (abPadHeld.up == '\0') {
                    if (abPadHeld.down == '\0') {
                        dx = speed;
                        frameTime = frameRate;
                    }
                    else {
                        dy = (speed * 2) / 3;
                        dx = dy;
                        frameTime = frameRate;
                    }
                }
                else {
                    dx = (speed * 2) / 3;
                    dy = (speed * 2) / -3;
                    frameTime = frameRate;
                }
            }
        }
        else if (angle == 0) {
            if (abPadHeld.up == '\0') {
                if ((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) goto LAB_00426b38;
                moving = true;
                if (abPadHeld.down != '\0') {
                    frameStep = -1;
                    dy = speed;
                    frameTime = frameRate;
                }
            }
            else {
                moving = true;
                frameStep = 1;
                if (abPadHeld.left == '\0') {
                    if (abPadHeld.right == '\0') {
                        dy = -speed;
                        frameTime = frameRate;
                    }
                    else {
                        dx = (speed * 2) / 3;
                        dy = (speed * 2) / -3;
                        frameTime = frameRate;
                    }
                }
                else {
                    dy = (speed * 2) / -3;
                    dx = dy;
                    frameTime = frameRate;
                }
            }
        }
        else {
LAB_00426b38:
            InitPlayerFaceTurn(player);
        }
    }
    else if (angle == 0x800000) {
        if (abPadHeld.down == '\0') {
            if ((abPadHeld.left != '\0') || (abPadHeld.right != '\0')) goto LAB_00426b38;
            moving = true;
            if (abPadHeld.up != '\0') {
                frameStep = -1;
                dy = -speed;
                frameTime = frameRate;
            }
        }
        else {
            moving = true;
            frameStep = 1;
            if (abPadHeld.left == '\0') {
                if (abPadHeld.right == '\0') {
                    dy = speed;
                    frameTime = frameRate;
                }
                else {
                    dy = (speed * 2) / 3;
                    dx = dy;
                    frameTime = frameRate;
                }
            }
            else {
                dx = (speed * 2) / -3;
                dy = (speed * 2) / 3;
                frameTime = frameRate;
            }
        }
    }
    else {
        if (angle != 0xc00000) goto LAB_00426b38;
        if (abPadHeld.left == '\0') {
            if ((abPadHeld.up != '\0') || (abPadHeld.down != '\0')) goto LAB_00426b38;
            moving = true;
            if (abPadHeld.right != '\0') {
                frameStep = -1;
                dx = speed;
                frameTime = frameRate;
            }
        }
        else {
            moving = true;
            frameStep = 1;
            if (abPadHeld.up == '\0') {
                if (abPadHeld.down == '\0') {
                    dx = -speed;
                    frameTime = frameRate;
                }
                else {
                    dx = (speed * 2) / -3;
                    dy = (speed * 2) / 3;
                    frameTime = frameRate;
                }
            }
            else {
                dy = (speed * 2) / -3;
                dx = dy;
                frameTime = frameRate;
            }
        }
    }
    if (!moving) {
        return;
    }
    /* Not moving: idle animation (group 0x48) */
    if ((dx == 0) && (dy == 0)) {
        if (player->gob_currentFrameGroup != 0x48) {
            player->gob_currentFrameGroup = 0x48;
            player->gob_currentFrameIndex = 0;
            player->gob_work0 = 0;
        }
        idleTime = player->gob_work0;
        newIdleTime = idleTime + 0x4000;
        player->gob_work0 = newIdleTime;
        if (newIdleTime < 0x10001) {
            bDrawFaceShadow = 1;
            return;
        }
        player->gob_work0 = idleTime + -0xc000;
        player->gob_currentFrameIndex++;
        bDrawFaceShadow = 1;
        return;
    }
    xOld = player->gob_xpos;
    yOld = player->gob_ypos;
    if (player->gob_currentFrameGroup != 0x43) {
        player->gob_currentFrameGroup = 0x43;
        player->gob_currentFrameIndex = 0;
        player->gob_work0 = 0;
    }
    /* Move, but undo each axis that would leave the wall */
    if (dx < 1) {
        if (dx < 0) {
            player->gob_xpos = dx + xOld;
            bCoveredX = PlayerFaceLeftCovered(player);
            goto joined_r0x00426bf8;
        }
    }
    else {
        player->gob_xpos = dx + xOld;
        bCoveredX = PlayerFaceRightCovered(player);
joined_r0x00426bf8:
        if (bCoveredX == 0) {
            player->gob_xpos = xOld;
        }
    }
    if (dy < 1) {
        if (-1 < dy) goto LAB_00426c36;
        player->gob_ypos += dy;
        bCoveredY = PlayerFaceTopCovered(player);
    }
    else {
        player->gob_ypos += dy;
        bCoveredY = PlayerFaceBottomCovered(player);
    }
    if (bCoveredY == 0) {
        player->gob_ypos = yOld;
    }
LAB_00426c36:
    if ((player->gob_xpos != xOld) || (player->gob_ypos != yOld)) {
        newFrameTime = frameTime + player->gob_work0;
        player->gob_work0 = newFrameTime;
        if (0x10000 < newFrameTime) {
            player->gob_work0 = newFrameTime + -0x10000;
            newFrame = frameStep + player->gob_currentFrameIndex;
            player->gob_currentFrameIndex = newFrame;
            if (newFrame < 0) {
                player->gob_currentFrameIndex = 7;
            }
        }
    }
    bDrawFaceShadow = 1;
}

/* 0x426CA0
   Begin of FaceStick (0x2E): on a face wall (group 0x43 frame 6), motion stopped; bumper chain reset */
void InitPlayerFaceStick(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_yVel = 0;
    player->gob_xVel = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_FaceStick;
    player->gob_currentFrameGroup = 0x43;
    player->gob_currentFrameIndex = 6;
    iBumperChain = 0;
    PlayerFaceStick(player);
}

/* 0x426CF0
   Skid (0x17): unused skid state: InitPlayerStand */
void PlayerSkid(GXPlayer *player)
{
    InitPlayerStand(player);
}

/* 0x426D00
   Begin of Skid (0x17): skid: goes straight to Stand in this build */
void InitPlayerSkid(GXPlayer *player)
{
    PlayerBeginState(player);
    PlayerSkid(player);
}

/* 0x426D20
   RunSkidStop (0x1A): skid recovery frames 3-5, then Stand */
void PlayerRunSkidStop(GXPlayer *player)
{
    int value;

    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (1 < value) {
        player->gob_work0 = 0;
        if (player->gob_currentFrameIndex == 5) {
            InitPlayerStand(player);
            return;
        }
        player->gob_currentFrameIndex++;
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    value = PlayerCheckGroundActions(player);
    if (value == 0) {
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            InitPlayerFall(player);
        }
    }
}

/* 0x426DA0
   Begin of RunSkidStop (0x1A): skid recovery (group 0x32 frame 3), motion stopped */
void InitPlayerRunSkidStop(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_RunSkidStop;
    player->gob_currentFrameGroup = 0x32;
    player->gob_currentFrameIndex = 3;
    PlayerRunSkidStop(player);
}

/* 0x426DF0
   RunSkidding (0x19): skids with dust puffs until slow (RunSkidStop); pressing the other way turns (RunTurn) */
void PlayerRunSkidding(GXPlayer *player)
{
    E_OB facing;
    int value;
    uint xVel;

    if ((abPadHeld.left == '\0') && (abPadHeld.right == '\0')) {
        facing = player->gob_flags & OB_FLIPX;
        if (((facing != 0) && (player->gob_xVel < 0)) || ((facing == 0 && (0 < player->gob_xVel)))) {
            InitPlayerRunSkidStop(player);
            return;
        }
        value = PlayerCheckGroundActions(player);
        if (value == 0) {
            PlayerMoveX(player);
            PlayerCheckWalls(pLevData,player);
            value = PlayerFollowGround(pLevData,player);
            if (value == 0) {
                InitPlayerFalling(player);
                return;
            }
            bWallAhead = 0;
            TILES_CheckOneXPoint(pLevData,(GXObject *)player,(TileHitFunc *)PlayerFlagWallAhead,-0x180000);
            if (bWallAhead != 0) {
                InitPlayerStand(player);
                return;
            }
            EFECT_AddPuff(player->gob_xpos,player->gob_ypos,player->gob_flags & OB_FLIPX,player->gob_angle ,player->gob_flags & OB_LAYER_MASK);
            xVel = player->gob_xVel;
            if (((int)((xVel ^ (int)xVel >> 0x1f) - ((int)xVel >> 0x1f)) < 0x10000) || ((uint)(0 < (int)xVel) - (uint)((int)xVel < 0) != player->gob_work1)) {
                InitPlayerRunSkidStop(player);
                return;
            }
        }
    }
    else {
        facing = player->gob_flags & OB_FLIPX;
        if (((facing != 0) && (abPadHeld.right != '\0')) || ((facing == 0 && (abPadHeld.left != '\0'))))
        {
            InitPlayerRun(player);
            return;
        }
        InitPlayerRunTurn(player);
    }
}

/* 0x426F60
   Begin of RunSkidding (0x19): skidding (group 0x32 frame 2), braking xAccl +-0x30000 */
void InitPlayerRunSkidding(GXPlayer *player)
{
    int brake;

    PlayerBeginState(player);
    player->gob_state = PS_RunSkidding;
    player->gob_currentFrameGroup = 0x32;
    player->gob_currentFrameIndex = 2;
    player->gob_work0 = 0;
    brake = -0x30000;
    if (player->gob_xVel < 0) {
        brake = 0x30000;
    }
    player->gob_xAccl = brake;
    PlayerRunSkidding(player);
}

/* 0x426FC0
   RunSkid (0x18): releasing the run: two skid frames, then RunSkidding; holding the direction resumes the run */
void PlayerRunSkid(GXPlayer *player)
{
    E_OB facing;
    int value;

    facing = player->gob_flags & OB_FLIPX;
    if (((facing != 0) && (abPadHeld.right != '\0')) || ((facing == 0 && (abPadHeld.left != '\0')))) {
        InitPlayerRun(player);
        return;
    }
    value = PlayerCheckGroundActions(player);
    if (value == 0) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (1 < value) {
            player->gob_work0 = 0;
            value = player->gob_currentFrameIndex + 1;
            player->gob_currentFrameIndex = value;
            if (value == 2) {
                InitPlayerRunSkidding(player);
                return;
            }
        }
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            InitPlayerFalling(player);
            return;
        }
        bWallAhead = 0;
        TILES_CheckOneXPoint(pLevData,(GXObject *)player,(TileHitFunc *)PlayerFlagWallAhead,-0x180000);
        if (bWallAhead != 0) {
            InitPlayerStand(player);
        }
    }
}

/* 0x4270B0
   Begin of RunSkid (0x18): start of a run skid (group 0x32); gob_work1 = direction of travel */
void InitPlayerRunSkid(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_RunSkid;
    player->gob_currentFrameGroup = 0x32;
    /* work1 = direction of travel (1 right, -1 left), also used by RunSkidding and RunTurn */
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xAccl = 0;
    player->gob_work1 = (uint)(0 < player->gob_xVel) - (uint)(player->gob_xVel < 0);
    PlayerRunSkid(player);
}

/* 0x427110
   RunTurnStop (0x08): finishes the running turn and runs off the other way */
void PlayerRunTurnStop(GXPlayer *player)
{
    int value;

    value = PlayerCheckGroundActions(player);
    if (value == 0) {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (1 < value) {
            player->gob_work0 = 0;
            if (player->gob_currentFrameIndex == 2) {
                player->gob_flags ^= OB_FLIPX;
                InitPlayerRun(player);
                return;
            }
            player->gob_currentFrameIndex++;
        }
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            InitPlayerFall(player);
        }
    }
}

/* 0x4271A0
   Begin of RunTurnStop (0x08): end of the running turn (group 0x3e frame 1) */
void InitPlayerRunTurnStop(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_RunTurnStop;
    player->gob_currentFrameGroup = 0x3e;
    player->gob_currentFrameIndex = 1;
    PlayerRunTurnStop(player);
}

/* 0x4271F0
   RunTurn (0x07): running turn: dust puffs while braking; stops (RunTurnStop) when slow, reversed or at a wall */
void PlayerRunTurn(GXPlayer *player)
{
    E_OB facing;
    int value;
    uint xVel;

    facing = player->gob_flags & OB_FLIPX;
    if ((facing == 0) && (abPadHeld.left != '\0')) {
LAB_00427217:
        /* Turned round again: skid */
        InitPlayerRunSkidding(player);
        return;
    }
    if (facing == 0) {
LAB_00427230:
        if (facing != 0) goto LAB_00427249;
    }
    else {
        if (abPadHeld.right != '\0') goto LAB_00427217;
        if (facing != 0) {
            if (player->gob_xVel < 0) goto LAB_0042723e;
            goto LAB_00427230;
        }
    }
    if (0 < player->gob_xVel) {
LAB_0042723e:
        InitPlayerRunSkidStop(player);
        return;
    }
LAB_00427249:
    value = PlayerCheckGroundActions(player);
    if (value == 0) {
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            player->gob_flags ^= OB_FLIPX;
            InitPlayerFalling(player);
            return;
        }
        /* Wall 24 px behind: stop */
        bWallAhead = 0;
        TILES_CheckOneXPoint(pLevData,(GXObject *)player,(TileHitFunc *)PlayerFlagWallAhead,-0x180000);
        if (bWallAhead != 0) {
            InitPlayerRunTurnStop(player);
            return;
        }
        EFECT_AddPuff(player->gob_xpos,player->gob_ypos,player->gob_flags & OB_FLIPX,player->gob_angle, player->gob_flags & OB_LAYER_MASK);
        xVel = player->gob_xVel;
        /* Slower than 1 px per tick, or already moving the new way: finished */
        if (((int)((xVel ^ (int)xVel >> 0x1f) - ((int)xVel >> 0x1f)) < 0x10000) || ((uint)(0 < (int)xVel) - (uint)((int)xVel < 0) != player->gob_work1)) {
            InitPlayerRunTurnStop(player);
        }
    }
}

/* 0x427340
   Begin of RunTurn (0x07): turning while running (group 0x3e): brakes with xAccl +-0x28000 against the facing */
void InitPlayerRunTurn(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_state = PS_RunTurn;
    player->gob_currentFrameGroup = 0x3e;
    player->gob_xAccl = (-(uint)((player->gob_flags & OB_FLIPX) == 0) & 0x50000) - 0x28000;
    PlayerRunTurn(player);
}

/* 0x427390
   Turn (0x1B): standing turn; the facing flips at frame 3. Jump, down, tail and tongue cancel it with the
   right facing. A bad gob_work1 hangs with 'Error: PlayerTurn()...'
   [OFFICIAL_STRING] */
void PlayerTurn(GXPlayer *player)
{
    int value;
    int frame;

    if (abPadPressed.jump != '\0') {
        if (2 < player->gob_work1) {
            player->gob_flags ^= OB_FLIPX;
        }
        InitPlayerStandJumpStart(player);
        return;
    }
    if (abPadHeld.down != '\0') {
        if (2 < player->gob_work1) {
            player->gob_flags ^= OB_FLIPX;
        }
        InitPlayerDucking(player);
        return;
    }
    if (abPadPressed.tail != '\0') {
        if (2 < player->gob_work1) {
            player->gob_flags ^= OB_FLIPX;
        }
        InitPlayerTailSlash(player);
        return;
    }
    if (abPadPressed.tongue == '\0') {
        /* One turn frame every 0x10000 of gob_work0 (one tick) */
        frame = player->gob_work0;
        value = frame + 0x10000;
        player->gob_work0 = value;
        if (0x10000 < value) {
            player->gob_work0 = frame;
            frame = player->gob_work1 + -1;
            player->gob_work1 = frame;
            if (frame == 0) {
                InitPlayerStand(player);
                return;
            }
            /* Halfway through: face the other way */
            if (frame == 3) {
                player->gob_flags ^= OB_FLIPX;
            }
            if ((frame < 0) || (6 < frame)) {
                while (bTurnErrorContinue == 0) {
                    DEBUG_PrintToDebugger("Error: PlayerTurn()...gob->gob_work1 = %ld\n",player->gob_work1);
                }
            }
            else {
                player->gob_currentFrameIndex = aTurnFrames[frame];
            }
        }
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        value = PlayerFollowGround(pLevData,player);
        frame = player->gob_work1;
        if (value == 0) {
            if (3 < frame) {
                player->gob_flags ^= OB_FLIPX;
            }
            InitPlayerFall(player);
            return;
        }
        if ((frame < 5) && ((abPadHeld.left != '\0' || (abPadHeld.right != '\0')))) {
            if (3 < frame) {
                player->gob_flags ^= OB_FLIPX;
            }
            InitPlayerStand(player);
            return;
        }
    }
    else {
        if (2 < player->gob_work1) {
            player->gob_flags ^= OB_FLIPX;
        }
        InitPlayerTongueLash(player);
    }
}

/* 0x427550
   Begin of Turn (0x1B): standing turn (group 0x2a): 6 frames counted down in gob_work1 */
void InitPlayerTurn(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_Turn;
    player->gob_currentFrameGroup = 0x2a;
    /* work1 = frames left of the turn */
    player->gob_work1 = 6;
    PlayerTurn(player);
}

/* 0x4275A0
   TailSlash: xAccl = +-accel from left/right */
void PlayerTailSlashSteer(GXPlayer *player, int accel)
{
    if (abPadHeld.right != '\0') {
        player->gob_xAccl = accel;
        return;
    }
    if (abPadHeld.left != '\0') {
        player->gob_xAccl = -accel;
    }
}

/* 0x4275E0
   TailSlash (0x1C): tail whip: tail hitboxes on, breaks tiles, steerable (0x8000); 10 frames then Stand (or
   Run); walking off the edge early -> JumpTailWhack */
void PlayerTailSlash(GXPlayer *player)
{
    int value;

    if ((abPadPressed.jump != '\0') && (abPadPressed.tail == '\0')) {
        InitPlayerStandJumpStart(player);
        return;
    }
    if ((abPadPressed.tongue != '\0') && (abPadPressed.tail == '\0')) {
        InitPlayerTongueLash(player);
        return;
    }
    bAltHitboxActive = 1;
    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (0 < value) {
        player->gob_work0 = 0;
        value = player->gob_currentFrameIndex + 1;
        player->gob_currentFrameIndex = value;
        if (10 < value) {
            if (player->gob_work3 == 0) {
                InitPlayerStand(player);
                return;
            }
            InitPlayerRun(player);
            return;
        }
        PlayerBreakTilesAtHotspots(player);
    }
    PlayerTailSlashSteer(player,0x8000);
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        if (2 < player->gob_currentFrameIndex) {
            InitPlayerFall(player);
            return;
        }
        InitPlayerJumpTailWhack(player);
    }
}

/* 0x4276E0
   Enters TailSlash: voice 0x47 (or sound 0x66 when speech is off); gob_work3 = 1 when it started from a run
   (it ends in Run) */
void StartPlayerTailSlash(GXPlayer *player)
{
    int voice;

    PlayerBeginState(player);
    if (10 < player->gob_currentFrameIndex) {
        player->gob_currentFrameIndex = 9;
    }
    if ((player->gob_state == PS_Run) || (player->gob_state == PS_RunSkid)) {
        /* work3 = 1: started from a run, goes on running */
        player->gob_work3 = 1;
    }
    else {
        player->gob_work3 = 0;
    }
    player->gob_work0 = 0;
    player->gob_xAccl = 0;
    player->gob_state = PS_TailSlash;
    player->gob_currentFrameGroup = 0x2b;
    voice = SND_VoicePlayIfEnabled(0x47);
    if (voice == 0) {
        iPlayerSoundRequest = 0x66;
    }
    PlayerTailSlash(player);
}

/* 0x427760
   Begin of TailSlash (0x1C): tail whip on the ground: StartPlayerTailSlash from frame 0 */
void InitPlayerTailSlash(GXPlayer *player)
{
    player->gob_currentFrameIndex = 0;
    StartPlayerTailSlash(player);
}

/* 0x427780
   Duck (0x1E): crouched: left/right only turn; tail DuckSpin, tongue DuckTongueLash, jump unless the ceiling
   is low; up again UnDucking */
void PlayerDuck(GXPlayer *player)
{
    int lowCeiling;
    int onGround;

    lowCeiling = PlayerHasLowCeiling(player);
    if ((lowCeiling == 0) && (abPadPressed.jump != '\0')) {
        InitPlayerStandJumpStart(player);
        return;
    }
    if (abPadPressed.tail != '\0') {
        InitPlayerDuckSpin(player);
        return;
    }
    if (abPadPressed.tongue != '\0') {
        InitPlayerDuckTongueLash(player);
        return;
    }
    onGround = PlayerFollowGround(pLevData,player);
    if (onGround == 0) {
        InitPlayerFall(player);
        return;
    }
    if (abPadHeld.left != '\0') {
        player->gob_flags &= ~OB_FLIPX;
    }
    if (abPadHeld.right != '\0') {
        player->gob_flags |= OB_FLIPX;
    }
    /* Stand up only with room above */
    if ((abPadHeld.down == '\0') && (lowCeiling == 0)) {
        InitPlayerUnDucking(player);
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
}

/* 0x427850
   Begin of Duck (0x1E): crouched (group 0x2c frame 1), angle 0 */
void InitPlayerDuck(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_xVel = 0;
    player->gob_xAccl = 0;
    player->gob_angle = 0;
    player->gob_state = PS_Duck;
    player->gob_currentFrameGroup = 0x2c;
    player->gob_currentFrameIndex = 1;
    PlayerDuck(player);
}

/* 0x4278A0
   UnDucking (0x24): 3 frames of standing up, then Stand; down alone ducks again */
void PlayerUnDucking(GXPlayer *player)
{
    int value;

    if (abPadPressed.jump != '\0') {
        InitPlayerStandJumpStart(player);
        return;
    }
    if (((abPadHeld.down != '\0') && (abPadHeld.left == '\0')) && (abPadHeld.right == '\0')) {
        InitPlayerDuck(player);
        return;
    }
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        InitPlayerFall(player);
        return;
    }
    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (value < 4) {
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        return;
    }
    InitPlayerStand(player);
}

/* 0x427940
   Begin of UnDucking (0x24): standing up (group 0x2c frame 2) */
void InitPlayerUnDucking(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_state = PS_UnDucking;
    player->gob_currentFrameGroup = 0x2c;
    player->gob_currentFrameIndex = 2;
    player->gob_work0 = 0;
    PlayerUnDucking(player);
}

/* 0x427980
   Ducking (0x1D): 3 frames of crouching, then Duck; jump StandJumpStart, releasing down Stand */
void PlayerDucking(GXPlayer *player)
{
    int value;

    if (abPadPressed.jump != '\0') {
        InitPlayerStandJumpStart(player);
        return;
    }
    if (abPadHeld.down == '\0') {
        InitPlayerStand(player);
        return;
    }
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        InitPlayerFall(player);
        return;
    }
    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (value < 4) {
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        return;
    }
    InitPlayerDuck(player);
}

/* 0x427A10
   Begin of Ducking (0x1D): crouching down (group 0x2c frame 0), motion stopped */
void InitPlayerDucking(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_Ducking;
    player->gob_currentFrameGroup = 0x2c;
    player->gob_xAccl = 0;
    PlayerDucking(player);
}

/* 0x427A50
   TongueLash (0x25): tongue: breath or spit, holds an eaten object on the tip; 14 frames then Swallow (with an
   object), Stand or Run; tail/jump cancel */
void PlayerTongueLash(GXPlayer *player)
{
    int value;

    /* Tail or jump (without tongue) cancels the tongue */
    if (((abPadPressed.tail == '\0') && (abPadPressed.jump == '\0')) || (abPadPressed.tongue != '\0'))
    {
        value = player->gob_work0 + 1;
        player->gob_work0 = value;
        if (0 < value) {
            player->gob_work0 = 0;
            value = player->gob_currentFrameIndex + 1;
            player->gob_currentFrameIndex = value;
            if (0xe < value) {
                PlayerClearMouthFull();
                if (pEatenObject != NULL) {
                    InitPlayerSwallow(player);
                    return;
                }
                if (player->gob_work3 == 0) {
                    InitPlayerStand(player);
                    return;
                }
                InitPlayerRun(player);
                return;
            }
            PlayerBreatheOrSpit(player);
        }
        PlayerMoveX(player);
        PlayerCheckWalls(pLevData,player);
        value = PlayerFollowGround(pLevData,player);
        if (value == 0) {
            if (pEatenObject != NULL) {
                InitPlayerSwallow(player);
                PlayerHoldEatenObject(player);
                return;
            }
            InitPlayerFall(player);
        }
        PlayerHoldEatenObject(player);
        return;
    }
    PlayerClearMouthFull();
    if (pEatenObject != NULL) {
        InitPlayerSwallow(player);
        return;
    }
    if (abPadPressed.jump == '\0') {
        InitPlayerTailSlash(player);
        return;
    }
    InitPlayerStandJumpStart(player);
}

/* 0x427B80
   Begin of TongueLash (0x25): tongue attack (group 0x2d); with up held TongueUp; gob_work3 = 1 from a run */
void InitPlayerTongueLash(GXPlayer *player)
{
    PlayerBeginState(player);
    if (abPadHeld.up != '\0') {
        InitPlayerTongueUp(player);
        return;
    }
    if ((player->gob_state == PS_Run) || (player->gob_state == PS_RunSkid)) {
        /* work3 = 1: started from a run, goes on running */
        player->gob_work3 = 1;
    }
    else {
        player->gob_work3 = 0;
    }
    player->gob_state = PS_TongueLash;
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    /* work2 = shots fired in this state */
    player->gob_work2 = 0;
    player->gob_xAccl = 0;
    player->gob_currentFrameGroup = 0x2d;
    PlayerTongueLash(player);
}

/* 0x427C00
   Swallow (0x26): swallow, 4 frames; then starts a pending power-up animation and returns to Stand or Run */
void PlayerSwallow(GXPlayer *player)
{
    int value;

    if (((abPadPressed.tail != '\0') || (abPadPressed.jump != '\0')) && (abPadPressed.tongue == '\0'))
    {
        PlayerStartPowerUpAnim();
        if (abPadPressed.jump == '\0') {
            InitPlayerTailSlash(player);
            return;
        }
        InitPlayerStandJumpStart(player);
        return;
    }
    value = player->gob_work0 + 1;
    player->gob_work0 = value;
    if (2 < value) {
        player->gob_work0 = 0;
        value = player->gob_currentFrameIndex + 1;
        player->gob_currentFrameIndex = value;
        if (3 < value) {
            PlayerStartPowerUpAnim();
            if (player->gob_work3 == 0) {
                InitPlayerStand(player);
                return;
            }
            InitPlayerRun(player);
            return;
        }
    }
    PlayerMoveX(player);
    PlayerCheckWalls(pLevData,player);
    value = PlayerFollowGround(pLevData,player);
    if (value == 0) {
        PlayerStartPowerUpAnim();
        InitPlayerFall(player);
    }
}

/* 0x427CE0
   Begin of Swallow (0x26): swallow animation (group 0x35): PlayerSwallowEatenObject */
void InitPlayerSwallow(GXPlayer *player)
{
    PlayerBeginState(player);
    player->gob_currentFrameIndex = 0;
    player->gob_work0 = 0;
    player->gob_xVel = 0;
    player->gob_state = PS_Swallow;
    player->gob_currentFrameGroup = 0x35;
    player->gob_xAccl = 0;
    PlayerSwallowEatenObject();
    PlayerSwallow(player);
}
