#include "gex.h"

/* 0x41A590
   LRS_*: whether the remote for a level is taken or carried by Gex */
int M1_GetLevelRemoteState(int level)
{
    int slot;

    if (abBarRemote[level] != 0 || (abLevelProgress[level] & LVP_OPEN) != 0) {
        return LRS_TAKEN;
    }
    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        if (REMOTE_KIND(auHeldRemotes[slot]) <= RK_LAST && REMOTE_LEVEL(auHeldRemotes[slot]) == level) {
            return LRS_CARRIED;
        }
    }
    return LRS_NOT_TAKEN;
}

/* 0x41A600
   AbReachedCheckpoints[iPlayingLevel] = 0 (SCRIPT_ClearMidPoint) */
void M1_ClearPlayingLevelCheckpoint(void)
{
    abReachedCheckpoints[iPlayingLevel] = 0;
}

/* 0x41A610
   Forgets the checkpoints of all levels */
void M1_ClearReachedCheckpoints(void)
{
    memset(abReachedCheckpoints, 0, sizeof(abReachedCheckpoints));
}

/* 0x41A630
   Puts a remote into the first free slot */
void PlayerAddHeldRemote(uint remote)
{
    int slot;

    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        if (auHeldRemotes[slot] == RK_NONE) {
            auHeldRemotes[slot] = remote;
            return;
        }
    }
}

/* 0x41A660
   Empties the remote slots */
void PlayerClearHeldRemotes(void)
{
    int slot;

    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        auHeldRemotes[slot] = RK_NONE;
    }
}

/* 0x41A680
   Removes one remote from auHeldRemotes and returns it, so RemoteBarDoit can bank it into the map bar. Level remotes come
   first, then the video tape; returns RK_NONE when no slot holds either */
uint PlayerTakeHeldRemote(void)
{
    uint remote;
    int slot;

    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        remote = auHeldRemotes[slot];
        if (REMOTE_KIND(remote) != RK_NONE && REMOTE_KIND(remote) != RK_VIDEO_TAPE) {
            auHeldRemotes[slot] = RK_NONE;
            return remote;
        }
    }
    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        remote = auHeldRemotes[slot];
        if (REMOTE_KIND(remote) == RK_VIDEO_TAPE) {
            auHeldRemotes[slot] = RK_NONE;
            return remote;
        }
    }
    return RK_NONE;
}

static void CameraDoorSetState(CameraDoor *obj, E_CAMDOORSTATE state, E_CAMDOORANIM anim)
{
    obj->cdr_state = state;
    obj->gob_currentFrameGroup = anim;
    obj->gob_currentFrameIndex = 0;
}

/* 0x41A6F0
   Object init of a camera checkpoint: when the level is set up, the one matching iDoorIdx becomes the start
   (iStartDoorType DOOR_CAMERA); later it shows whether it was reached */
void CameraDoorInit(CameraDoor *obj)
{
    int dist;

    if (bIntroduceAllImmediate != 0) {
        bCameraFlash = 0;
        if (obj->cdr_doorId == iDoorIdx) {
            iStartDoorX = obj->gob_xpos;
            iStartDoorY = obj->gob_ypos;
            iDoorPosX = obj->gob_xpos;
            obj->gob_ypos += GEX_POS(32);
            iDoorPosY = obj->gob_ypos;
            iStartDoorType = DOOR_CAMERA;
            dist = GOB_GetNearestContourDist(pLevData, (GXObject *)obj);
            if (abs(dist) < GEX_POS(90)) {
                iDoorPosY += dist;
            }
        }
        GOB_RemoveMapObject((GXObject *)obj);
        return;
    }
    if ((byte)abReachedCheckpoints[iPlayingLevel] != obj->cdr_doorId) {
        SND_VoiceAddSituation(VS_CHECKPOINT);
        return;
    }
    if (iDoorPosX < 0 || iStartDoorType != DOOR_CAMERA || bIntroducingObjectsLock == 0) {
        CameraDoorSetState(obj, CDS_REACHED, CDA_REACHED);
        return;
    }
    /* The level starts here */
    obj->cdr_ticks = 0;
    obj->cdr_unused2 = 0;
    CameraDoorSetState(obj, CDS_OPENS, CDA_OPENS);
}

/* 0x41A810
   Flash of the camera (checkpoint): grows for 4 ticks, then fades the screen to white and back */
void CameraFlashDraw(CameraFlash *flash)
{
    int value;

    value = aiCameraFlashScales[flash->cfl_step];
    switch (value) {
    case CFS_TO_WHITE:
        PAL_StartFade(2, 255, 255, 255, 255, 255, 255);
        flash->cfl_ticks = 5;
        flash->cfl_step++;
        GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        break;
    case CFS_FROM_WHITE:
        GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        flash->cfl_ticks--;
        if (flash->cfl_ticks == 0) {
            PAL_StartFade(15, 0, 255, 0, 255, 0, 255);
            flash->cfl_ticks = 17;
            flash->cfl_step++;
        }
        break;
    case CFS_END:
        flash->cfl_ticks--;
        if (flash->cfl_ticks == 0) {
            /* The camera may close */
            bCameraFlash = 0;
            GOB_RemoveObject((GXObject *)flash);
        }
        break;
    default:
        /* Everything else is a size */
        if (value > 20) {
            flash->gob_xScale = value;
            flash->gob_yScale = value;
            flash->cfl_step++;
            GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        }
    }
}

/* Next picture every nCameraDoorFrameTicks; 1 = there is a new one */
static int CameraDoorNextFrame(CameraDoor *obj)
{
    obj->cdr_ticks++;
    if (obj->cdr_ticks <= nCameraDoorFrameTicks) {
        return 0;
    }
    obj->cdr_ticks = 0;
    obj->gob_currentFrameIndex++;
    return 1;
}

/* 0x41A920
   Object type 257 doit: camera checkpoint animation */
void CameraDoorDoit(CameraDoor *obj)
{
    CameraFlash *flash;

    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        return;
    }
    switch (obj->cdr_state) {
    case CDS_OPENS:
        if (CameraDoorNextFrame(obj) != 0 && obj->gob_currentFrameIndex > 7) {
            CameraDoorSetState(obj, CDS_SHOOTS, CDA_SHOOTS);
        }
        break;
    case CDS_SHOOTS:
        /* Takes the picture: full-screen flash */
        if (CameraDoorNextFrame(obj) != 0 && obj->gob_currentFrameIndex == 2) {
            obj->cdr_state = CDS_CLOSES;
            flash = (CameraFlash *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            if (flash != NULL) {
                flash->gob_drawFunc = (ObjectFunc *)CameraFlashDraw;
                flash->gob_currentFrameGroup = CDA_FLASH;
                GOB_SetObjectDisplayPriority((GXObject *)flash, LAYER_FRONT);
                bCameraFlash = 1;
                GOB_MakeSoundDefault((GXObject *)obj, SFX_CAMERA_FLASH);
            }
        }
        break;
    case CDS_CLOSES:
        /* Not before the end of the flash. The rest of CDA_SHOOTS */
        if (bCameraFlash != 0) {
            break;
        }
        if (obj->cdr_bCloseSound == 0) {
            obj->cdr_bCloseSound = 1;
            GOB_MakeSoundDefault((GXObject *)obj, SFX_CAMERA_CLOSES);
        }
        if (CameraDoorNextFrame(obj) != 0 && obj->gob_currentFrameIndex > 8) {
            CameraDoorSetState(obj, CDS_REACHED, CDA_REACHED);
        }
        break;
    case CDS_REACHED:
        /* Back to idle when another camera is reached */
        if ((byte)abReachedCheckpoints[iPlayingLevel] != obj->cdr_doorId) {
            CameraDoorSetState(obj, CDS_IDLE, CDA_OPENS);
        }
    }
}

/* 0x41AB00
   Object type 257 draw */
void CameraDoorDraw(CameraDoor *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x41AB10
   Object type 257 collision: Gex reaches the checkpoint */
void CameraDoorClid(CameraDoor *obj, CollideInfo *clid)
{
    int doorId;

    /* Touched by Gex's body? */
    if (clid->cld_small == 0 || HIT_AREA_TYPE(obj->gob_phaClidWith) != HA_ATTACK ||
        (obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) != OB_CLD_PLAYER) {
        return;
    }
    doorId = obj->cdr_doorId;
    if (doorId <= 0) {
        DEBUG_PrintToDebugger("ERROR: Camera at (%ld, %ld) has no id!!!\n", GEX_POS_PIXEL(obj->gob_xpos),
                              GEX_POS_PIXEL(obj->gob_ypos));
        return;
    }
    /* Remember this camera as the restart point of the level */
    if ((byte)abReachedCheckpoints[iPlayingLevel] != doorId) {
        abReachedCheckpoints[iPlayingLevel] = (byte)doorId;
        obj->cdr_ticks = 0;
        obj->cdr_unused2 = 0;
        CameraDoorSetState(obj, CDS_OPENS, CDA_OPENS);
        SND_VoicePlay(VS_CHECKPOINT);
    }
}

/* 0x41ABB0
   Object type 114 init: TV remote; removed if already taken */
void RemoteInit(Remote *obj)
{
    int state;

    if (obj->rem_level < 0) {
        DEBUG_PrintToDebugger("ERROR:Remote at %ld, %ld has bad level id #%ld\n", GEX_POS_PIXEL(obj->gob_xpos),
                              GEX_POS_PIXEL(obj->gob_ypos), obj->rem_level);
        return;
    }
    if (obj->rem_kind < 0 || obj->rem_kind > RK_LAST) {
        DEBUG_PrintToDebugger("ERROR:Remote at %ld, %ld has bad remote id #%ld\n", GEX_POS_PIXEL(obj->gob_xpos),
                              GEX_POS_PIXEL(obj->gob_ypos), obj->rem_kind);
        return;
    }
    abLevelRemotes[iCurrentLevel] |= abRemoteKindBit[obj->rem_kind];
    /* Already taken or carried: do not show it again */
    state = M1_GetLevelRemoteState(obj->rem_level);
    if (state != LRS_NOT_TAKEN) {
        GOB_RemoveObject((GXObject *)obj);
        if (state != LRS_CARRIED) {
            abLevelRemotes[iCurrentLevel] |= LEVEL_REMOTE_TAKEN(abRemoteKindBit[obj->rem_kind]);
        }
    }
}

/* 0x41AC70
   Object type 114 doit: TV remote; the boss remote ends the level */
void RemoteDoit(Remote *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        switch (obj->rem_dropState) {
        case RDS_DROP:
            obj->gob_yVel = GEX_POS(-3);
            obj->gob_yAccl = GEX_POS(0.625);
            obj->gob_xScale = FIXED(0.625);
            obj->gob_yScale = FIXED(0.625);
            obj->rem_dropState = RDS_FALLS;
            break;
        case RDS_FALLS:
            obj->gob_yVel = min(obj->gob_yVel + obj->gob_yAccl, GEX_POS(15));
            obj->gob_ypos += obj->gob_yVel;
            /* Full size from 3 pixels per tick on */
            obj->gob_xScale = FIXED(1) - max((GEX_POS(3) - obj->gob_yVel) >> 4, 0);
            obj->gob_yScale = obj->gob_xScale;
            if (GOB_CheckLanding((GXObject *)obj, GEX_POS(12)) != 0) {
                obj->gob_yVel = 0;
                obj->gob_yAccl = 0;
                obj->rem_dropState = RDS_LANDED;
            }
            break;
        case RDS_REZZES_IN:
            obj->rem_dropState = RDS_REZZED_IN;
            RezInObject((GXObject *)obj);
        }
        if (obj->rem_dropState != RDS_NONE) {
            obj->rem_takenTimer--;
            if (obj->rem_takenTimer == 0) {
                /* Boss remote taken: level done, tally screen (boss version), then the level in rem_nextLevel */
                iGameMode = GM_TALLY;
                abLevelProgress[iCurrentLevel] |= LVP_FINISHED;
                iCurrentLevel = obj->rem_nextLevel;
                eExitTransition = ET_FADE;
                aLevelInfo[LV_TALLY].flags |= LVF_BOSS;
                M1_ClearPlayingLevelCheckpoint();
                GOB_RemoveAnyObject((GXObject *)obj);
            }
        }
        obj->rem_animTimer--;
        if (obj->rem_animTimer < 0 && (obj->rem_dropState == RDS_NONE || obj->rem_takenTimer < 0)) {
            obj->rem_animTimer = nRemoteFrameTicks;
            obj->gob_currentFrameIndex++;
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x41AEA0
   Object type 114 collision: Gex takes the remote */
void RemoteClid(Remote *obj, CollideInfo *clid)
{
    Particle *spark;
    int speed;
    int up;
    int x;
    int y;
    int i;

    PlayerAddHeldRemote(MAKE_REMOTE(obj->rem_style, obj->rem_level, obj->rem_kind));
    iScriptVar1 = 1;
    GOB_MakeSoundDefault((GXObject *)obj, SFX_REMOTE_TAKEN);
    /* Sparks fly away around it */
    for (i = 0; i < 20; i++) {
        y = obj->gob_ypos + GEX_POS(UTL_ReallyRandom(nRemoteSparkSpread) - 16);
        x = obj->gob_xpos + GEX_POS(UTL_ReallyRandom(nRemoteSparkSpread));
        spark = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
        if (spark != NULL) {
            spark->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            spark->gob_maxxVel = SPEED_NO_LIMIT;
            speed = iRemoteSparkXVel + UTL_ReallyRandom(iRemoteSparkXVel);
            spark->gob_xVel = UTL_ReallyRandom(2) == 0 ? speed : -speed;
            spark->gob_maxyVel = SPEED_NO_LIMIT;
            up = UTL_ReallyRandom(2);
            speed = iRemoteSparkYVel + UTL_ReallyRandom(iRemoteSparkYVel);
            spark->gob_yVel = up == 0 ? speed : -speed;
            spark->gob_currentFrameGroup = GXA_ICE_SPARKLE;
            spark->prt_ticksPerFrame = nRemoteSparkTicks;
            spark->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
            GOB_PutObjectInfrontOfObject((GXObject *)spark, (GXObject *)obj);
        }
    }
    if (obj->rem_dropState == RDS_NONE) {
        GOB_RemoveAnyObject((GXObject *)obj);
        return;
    }
    /* Remote of a boss: the level ends soon */
    obj->rem_takenTimer = 40;
    obj->gob_clidFunc = NULL;
}

/* 0x41B010
   Object type 114 draw */
void RemoteDraw(Remote *obj)
{
    if (obj->rem_dropState == RDS_NONE) {
        GOB_DisplayObject((GXObject *)obj);
    }
    else if (obj->rem_takenTimer < 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
}

/* 0x41B040
   Video tape (type 117): removed when Gex already carries it */
void VideoTapeInit(VideoTape *obj, int bRemoved)
{
    int slot;

    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        if (auHeldRemotes[slot] == RK_VIDEO_TAPE) {
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
    }
}

/* 0x41B070
   Video tape: animation */
void VideoTapeDoit(VideoTape *obj)
{
    obj->vtp_ticksLeft--;
    if (obj->vtp_ticksLeft < 0) {
        obj->vtp_ticksLeft = nVideoTapeFrameTicks;
        obj->gob_currentFrameIndex++;
    }
}

/* 0x41B0A0
   Object type 117: Gex takes the video tape */
void HeldRemoteClid(GXObject *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0) {
        PlayerAddHeldRemote(RK_VIDEO_TAPE);
        GOB_RemoveObject(obj);
    }
}

/* 0x41B0D0
   Normal draw */
void VideoTapeDraw(VideoTape *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}
