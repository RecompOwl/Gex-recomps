#include "gex.h"

/* 0x41A590
   0 = not taken, 1 = taken, 2 = carried by Gex */
int M1_GetLevelRemoteState(int level)
{
    int state;
    uint kind;
    uint *pSlot;

    if ((abBarRemote[level] != 0) || (state = 0, (abLevelProgress[level] & LVP_OPEN) != 0)) {
        state = 1;
    }
    if (state == 0) {
        pSlot = auHeldRemotes;
        while (true) {
            kind = *pSlot & 0xff;
            if ((((kind == 0) || (kind == 1)) || (kind == 2)) && ((*pSlot & 0xffff00) >> 8 == level))
            break;
            /* Until the end of the 6 slots (4 bytes each) */
            pSlot++;
            if ((uint *)((int)auHeldRemotes + 0x17) < pSlot) {
                return 0;
            }
        }
        state = 2;
    }
    return state;
}

/* 0x41A600
   AbReachedCheckpoints[iPlayingLevel] = 0 (SCRIPT_ClearMidPoint) */
void M1_ClearPlayingLevelCheckpoint(void)
{
    abReachedCheckpoints[iPlayingLevel] = '\0';
}

/* 0x41A610
   Forgets the checkpoints of all 144 levels */
void M1_ClearReachedCheckpoints(void)
{
    int nLeft;
    char *pClear;

    pClear = abReachedCheckpoints;
    for (nLeft = 0x24; nLeft != 0; nLeft--) {
        pClear[0] = '\0';
        pClear[1] = '\0';
        pClear[2] = '\0';
        pClear[3] = '\0';
        pClear += 4;
    }
}

/* 0x41A630
   Puts a remote into the first of the 6 free slots (4 = free) */
void PlayerAddHeldRemote(uint remote)
{
    uint *pSlot;
    int slot;

    slot = 0;
    pSlot = auHeldRemotes;
    do {
        if (*pSlot == 4) {
            auHeldRemotes[slot] = remote;
            return;
        }
        pSlot++;
        slot++;
    } while (pSlot < &auHeldRemotes[6]);
}

/* 0x41A660
   Empties the 6 remote slots (4 = free) */
void PlayerClearHeldRemotes(void)
{
    int n;
    uint *pSlot;

    pSlot = auHeldRemotes;
    for (n = 6; n != 0; n--) {
        *pSlot = 4;
        pSlot++;
    }
}

/* 0x41A680
   Removes one remote from auHeldRemotes and returns it, so RemoteBarDoit can bank it into the map bar.
   Level remotes (kind 0-2) come first, then the special item (kind 3); returns 4 when no slot holds either.
   Remote layout: bits 24-27 style, bits 8-23 level, bits 0-7 kind. */
uint PlayerTakeHeldRemote(void)
{
    uint kind;
    int slot;
    uint *pSlot;
    uint remote;

    slot = 0;
    pSlot = auHeldRemotes;
    while (true) {
        /* Pass 1: first slot with a level remote (not empty, not special) */
        remote = *pSlot;
        kind = remote & 0xff;
        if ((kind != 4) && (kind != 3)) break;
        pSlot++;
        slot++;
        if ((uint *)((int)auHeldRemotes + 0x17) < pSlot) {
            /* Pass 2: no level remote, look for the special item */
            slot = 0;
            pSlot = auHeldRemotes;
            do {
                remote = *pSlot;
                if ((char)remote == 3) {
                    /* Empty the slot and return the special item */
                    auHeldRemotes[slot] = 4;
                    return remote;
                }
                pSlot++;
                slot++;
            } while (pSlot < &auHeldRemotes[6]);
            /* Nothing to bank */
            return 4;
        }
    }
    /* Empty the slot and return the level remote */
    auHeldRemotes[slot] = 4;
    return remote;
}

/* 0x41A6F0
   Object init of a camera checkpoint: when the level is set up, the one matching iDoorIdx becomes the start
   (iStartDoorType 1); later it shows whether it was reached */
void CameraDoorInit(CameraDoor *obj)
{
    uint dist;

    if (bIntroduceAllImmediate != 0) {
        bCameraFlash = 0;
        if (obj->cdr_doorId == iDoorIdx) {
            iStartDoorX = obj->gob_xpos;
            iStartDoorY = obj->gob_ypos;
            iDoorPosX = obj->gob_xpos;
            obj->gob_ypos += 0x200000;
            iDoorPosY = obj->gob_ypos;
            iStartDoorType = 1;
            dist = GOB_GetNearestContourDist(pLevData,(GXObject *)obj);
            if ((int)((dist ^ (int)dist >> 0x1f) - ((int)dist >> 0x1f)) < 0x5a0000) {
                iDoorPosY += dist;
            }
        }
        GOB_RemoveMapObject((GXObject *)obj);
        return;
    }
    if ((uint)(byte)abReachedCheckpoints[iPlayingLevel] != obj->cdr_doorId) {
        SND_VoiceAddSituation(0x4a);
        return;
    }
    if (((iDoorPosX < 0) || (iStartDoorType != 1)) || (bIntroducingObjectsLock == 0)) {
        obj->cdr_state = 3;
        obj->gob_currentFrameIndex = 0;
        obj->gob_currentFrameGroup = 2;
        return;
    }
    obj->cdr_ticks = 0;
    obj->cdr_unused2 = 0;
    obj->gob_currentFrameIndex = 0;
    obj->gob_currentFrameGroup = 0;
    obj->cdr_state = 1;
}

/* 0x41A810
   Flash of the camera (checkpoint): grows for 4 ticks, then fades the screen to white and back */
void CameraFlashDraw(CameraFlash *flash)
{
    int value;

    value = aiCameraFlashScales[flash->cfl_step];
    /* Values above 20 are sizes */
    if (0x14 < value) {
        flash->gob_xScale = value;
        flash->gob_yScale = value;
        flash->cfl_step++;
        GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        return;
    }
    if (value == 0) {
        /* 0: fade to white */
        PAL_StartFade(2,0xff,0xff,0xff,0xff,0xff,0xff);
        flash->cfl_ticks = 5;
        flash->cfl_step++;
        GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        return;
    }
    if (value == 1) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)flash);
        value = flash->cfl_ticks + -1;
        flash->cfl_ticks = value;
        if (value == 0) {
            /* 1: 5 ticks later, fade back */
            PAL_StartFade(0xf,0,0xff,0,0xff,0,0xff);
            flash->cfl_ticks = 0x11;
            flash->cfl_step++;
            return;
        }
    }
    else {
        if (value != 2) {
            return;
        }
        value = flash->cfl_ticks + -1;
        flash->cfl_ticks = value;
        if (value == 0) {
            /* 2: end, the camera may close */
            bCameraFlash = 0;
            GOB_RemoveObject((GXObject *)flash);
        }
    }
}

/* 0x41A920
   Object type 257 doit: camera checkpoint animation */
void CameraDoorDoit(CameraDoor *obj)
{
    int value;
    CameraFlash *flash;

    value = OBI_CheckRemoveObject((GXObject *)obj);
    if (value == 0) {
        switch(obj->cdr_state) {
        case 1:
            /* State 1: just reached, play the animation */
            value = obj->cdr_ticks + 1;
            obj->cdr_ticks = value;
            if (nCameraDoorFrameTicks < value) {
                obj->cdr_ticks = 0;
                value = obj->gob_currentFrameIndex + 1;
                obj->gob_currentFrameIndex = value;
                if (7 < value) {
                    obj->cdr_state = 10;
                    obj->gob_currentFrameGroup = 1;
                    obj->gob_currentFrameIndex = 0;
                    return;
                }
            }
            break;
        case 2:
            /* State 2: wait for the flash, then close */
            if (bCameraFlash == 0) {
                if (obj->cdr_bCloseSound == 0) {
                    obj->cdr_bCloseSound = 1;
                    GOB_MakeSoundDefault((GXObject *)obj,0xc4);
                }
                value = obj->cdr_ticks + 1;
                obj->cdr_ticks = value;
                if (nCameraDoorFrameTicks < value) {
                    obj->cdr_ticks = 0;
                    value = obj->gob_currentFrameIndex + 1;
                    obj->gob_currentFrameIndex = value;
                    if (8 < value) {
                        obj->cdr_state = 3;
                        obj->gob_currentFrameIndex = 0;
                        obj->gob_currentFrameGroup = 2;
                        return;
                    }
                }
            }
            break;
        case 3:
            /* State 3: active; back to idle when another camera is reached */
            if ((uint)(byte)abReachedCheckpoints[iPlayingLevel] != obj->cdr_doorId) {
                obj->cdr_state = 0;
                obj->gob_currentFrameIndex = 0;
                obj->gob_currentFrameGroup = 0;
                return;
            }
            break;
        case 10:
            /* State 10: add the full-screen flash */
            value = obj->cdr_ticks + 1;
            obj->cdr_ticks = value;
            if (nCameraDoorFrameTicks < value) {
                obj->cdr_ticks = 0;
                value = obj->gob_currentFrameIndex + 1;
                obj->gob_currentFrameIndex = value;
                if (value == 2) {
                    obj->cdr_state = 2;
                    flash = (CameraFlash *) GOB_AddObject(OBT_PARTICLE,obj->gob_xpos,obj->gob_ypos,obj->gob_objectLoadData);
                    if (flash != NULL) {
                        flash->gob_drawFunc = (ObjectFunc *)CameraFlashDraw;
                        flash->gob_currentFrameGroup = 3;
                        GOB_SetObjectDisplayPriority((GXObject *)flash,9);
                        bCameraFlash = 1;
                        obj->cdr_state = 2;
                        GOB_MakeSoundDefault((GXObject *)obj,0xc3);
                    }
                }
            }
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
    uint doorId;

    if (clid->cld_small != 0) {
        /* Touched by Gex's body */
        if (((obj->gob_phaClidWith->gxha_left & 0xffffU) == 1) && ((obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) == OB_CLD_PLAYER)) {
            doorId = obj->cdr_doorId;
            if ((int)doorId < 1) {
                DEBUG_PrintToDebugger ("ERROR: Camera at (%ld, %ld) has no id!!!\n",obj->gob_xpos >> 0x10, obj->gob_ypos >> 0x10);
                return;
            }
            /* Remember this camera as the restart point of the level */
            if ((byte)abReachedCheckpoints[iPlayingLevel] != doorId) {
                abReachedCheckpoints[iPlayingLevel] = (byte)doorId;
                obj->cdr_ticks = 0;
                obj->cdr_unused2 = 0;
                obj->gob_currentFrameIndex = 0;
                obj->cdr_state = 1;
                obj->gob_currentFrameGroup = 0;
                SND_VoicePlay(0x4a);
            }
        }
    }
}

/* 0x41ABB0
   Object type 114 init: TV remote; removed if already taken */
void RemoteInit(Remote *obj)
{
    int value;

    if (obj->rem_level < 0) {
        DEBUG_PrintToDebugger ("ERROR:Remote at %ld, %ld has bad level id #%ld\n",obj->gob_xpos >> 0x10, obj->gob_ypos >> 0x10,obj->rem_level);
        return;
    }
    value = obj->rem_kind;
    if ((value < 0) || (2 < value)) {
        DEBUG_PrintToDebugger ("ERROR:Remote at %ld, %ld has bad remote id #%ld\n",obj->gob_xpos >> 0x10, obj->gob_ypos >> 0x10,value);
    }
    else {
        /* Low nibble: remotes that exist in the level, high nibble: remotes already taken */
        abLevelRemotes[iCurrentLevel] |= abRemoteKindBit[value];
        value = M1_GetLevelRemoteState(obj->rem_level);
        /* Already taken or carried: do not show it again */
        if (value != 0) {
            GOB_RemoveObject((GXObject *)obj);
            if (value != 2) {
                abLevelRemotes[iCurrentLevel] = abLevelRemotes[iCurrentLevel] | abRemoteKindBit[obj->rem_kind] << 4;
                return;
            }
        }
    }
}

/* 0x41AC70
   Object type 114 doit: TV remote; the boss remote ends the level */
void RemoteDoit(Remote *obj)
{
    E_OB2 flags2;
    int value;
    int *pAnimTimer;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    flags2 = obj->gob_flags2;
    obj->gob_leftEdge = 0;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 = (flags2 * 2 ^ flags2) & OB2_WAS_IN_WATER ^ flags2;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    value = OBI_CheckRemoveObject((GXObject *)obj);
    if (value == 0) {
        value = obj->rem_dropState;
        /* Drop: fall and land */
        if (value == 1) {
            obj->gob_yVel = -0x30000;
            obj->gob_yAccl = 0xa000;
            obj->gob_xScale = 0xa000;
            obj->gob_yScale = 0xa000;
            obj->rem_dropState = 2;
        }
        else if (value == 2) {
            value = obj->gob_yVel + obj->gob_yAccl;
            obj->gob_yVel = value;
            if (0xf0000 < value) {
                obj->gob_yVel = 0xf0000;
            }
            obj->gob_ypos += obj->gob_yVel;
            value = 0x30000 - obj->gob_yVel >> 4;
            obj->gob_xScale = value;
            if (value < 0) {
                obj->gob_xScale = 0;
            }
            value = 0x10000 - obj->gob_xScale;
            obj->gob_xScale = value;
            obj->gob_yScale = value;
            value = GOB_CheckLanding((GXObject *)obj,0xc0000);
            if (value != 0) {
                obj->gob_yVel = 0;
                obj->gob_yAccl = 0;
                obj->rem_dropState = 0xff;
            }
        }
        else if (value == 3) {
            obj->rem_dropState = 4;
            RezInObject((GXObject *)obj);
        }
        if ((obj->rem_dropState != 0) && (value = obj->rem_takenTimer + -1, obj->rem_takenTimer = value, value == 0)) {
            /* Boss remote taken: level done, tally screen, then the level in rem_nextLevel */
            iGameMode = GM_TALLY;
            abLevelProgress[iCurrentLevel] |= LVP_FINISHED;
            iCurrentLevel = obj->rem_nextLevel;
            eExitTransition = ET_FADE;
            /* Flag 0x200 on the tally level: boss version */
            BYTE_AT(aLevelInfo[0x44].flags, 1) = BYTE_AT(aLevelInfo[0x44].flags, 1) | LVF_BOSS >> 8;
            M1_ClearPlayingLevelCheckpoint();
            GOB_RemoveAnyObject((GXObject *)obj);
        }
        pAnimTimer = &obj->rem_animTimer;
        *pAnimTimer = *pAnimTimer + -1;
        if ((*pAnimTimer < 0) && ((obj->rem_dropState == 0 || (obj->rem_takenTimer < 0)))) {
            obj->rem_animTimer = nRemoteFrameTicks;
            obj->gob_currentFrameIndex++;
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x41AEA0
   Object type 114 collision: Gex takes the remote */
void RemoteClid(Remote *obj, CollideInfo *clid)
{
    int value;
    int rnd;
    Particle *spark;
    int nSparks;
    GXLoadObject *objLoadData;

    /* Remote = level << 8 | kind */
    PlayerAddHeldRemote((obj->rem_style << 0x10 | obj->rem_level) << 8 | obj->rem_kind);
    nSparks = 0x14;
    iScriptVar1 = 1;
    GOB_MakeSoundDefault((GXObject *)obj,0xac);
    do {
        objLoadData = pPlayerObjectLoadData;
        /* 20 sparks around it */
        value = UTL_ReallyRandom(nRemoteSparkSpread);
        value = (value + -0x10) * 0x10000 + obj->gob_ypos;
        rnd = UTL_ReallyRandom(nRemoteSparkSpread);
        spark = (Particle *)GOB_AddObject(OBT_PARTICLE,rnd * 0x10000 + obj->gob_xpos,value,objLoadData);
        if (spark != NULL) {
            spark->gob_flags |= (OB_ALLOWYCHANGE|OB_ALLOWXCHANGE);
            spark->gob_maxxVel = 0x7fff0000;
            value = UTL_ReallyRandom(iRemoteSparkXVel);
            value = iRemoteSparkXVel + value;
            rnd = UTL_ReallyRandom(2);
            spark->gob_xVel = value * ((-(uint)(rnd == 0) & 2) - 1);
            spark->gob_maxyVel = 0x7fff0000;
            value = UTL_ReallyRandom(2);
            rnd = UTL_ReallyRandom(iRemoteSparkYVel);
            spark->gob_yVel = ((-(uint)(value == 0) & 2) - 1) * (iRemoteSparkYVel + rnd);
            spark->gob_currentFrameGroup = 0x20;
            spark->prt_ticksPerFrame = nRemoteSparkTicks;
            spark->prt_effects = PTF_REMOVE_AT_END|PTF_ANIMATED;
            GOB_PutObjectInfrontOfObject((GXObject *)spark,(GXObject *)obj);
        }
        nSparks--;
    } while (nSparks != 0);
    if (obj->rem_dropState == 0) {
        GOB_RemoveAnyObject((GXObject *)obj);
        return;
    }
    obj->rem_takenTimer = 0x28;
    obj->gob_clidFunc = NULL;
}

/* 0x41B010
   Object type 114 draw */
void RemoteDraw(Remote *obj)
{
    if (obj->rem_dropState == 0) {
        GOB_DisplayObject((GXObject *)obj);
        return;
    }
    if (obj->rem_takenTimer < 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
}

/* 0x41B040
   Video tape (type 117): removed when Gex already carries it */
void VideoTapeInit(VideoTape *obj, int bRemoved)
{
    uint *pRemote;

    pRemote = auHeldRemotes;
    do {
        if (*pRemote == 3) {
            GOB_RemoveObject((GXObject *)obj);
            return;
        }
        pRemote++;
    } while (pRemote < &auHeldRemotes[6]);
}

/* 0x41B070
   Video tape: animation */
void VideoTapeDoit(VideoTape *obj)
{
    int ticksLeft;

    ticksLeft = obj->vtp_ticksLeft + -1;
    obj->vtp_ticksLeft = ticksLeft;
    if (ticksLeft < 0) {
        obj->vtp_ticksLeft = nVideoTapeFrameTicks;
        obj->gob_currentFrameIndex++;
    }
}

/* 0x41B0A0
   Object type 117: gives Gex held remote 3 */
void HeldRemoteClid(GXObject *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0) {
        PlayerAddHeldRemote(3);
        GOB_RemoveObject(obj);
    }
}

/* 0x41B0D0
   Normal draw */
void VideoTapeDraw(VideoTape *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}
