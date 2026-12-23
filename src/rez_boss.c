#include "gex.h"

/* 0x42F5F0
   Particle of animation 0x20 at the object; flies in a random direction unless bStill */
void GOB_AddSpark(GXObject *obj, int bStill)
{
    Particle *spark;
    int vel;

    spark = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
    if (spark != NULL) {
        if (bStill == 0) {
            spark->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            spark->gob_maxxVel = 0x7fff0000;
            if (UTL_ReallyRandom(2) == 0) {
                vel = UTL_ReallyRandom(0x30000);
                vel = -vel;
            }
            else {
                vel = UTL_ReallyRandom(0x30000);
            }
            spark->gob_xVel = vel;
            spark->gob_maxyVel = 0x7fff0000;
            if (UTL_ReallyRandom(2) == 0) {
                vel = UTL_ReallyRandom(0x30000);
                vel = -vel;
            }
            else {
                vel = UTL_ReallyRandom(0x30000);
            }
            spark->gob_yVel = vel;
            spark->prt_ticksPerFrame = 3;
        }
        else {
            spark->prt_ticksPerFrame = 8;
        }
        spark->gob_currentFrameGroup = 32;
        spark->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
            spark->gob_flags2 |= OB2_SCALED_DRAW;
        }
        GOB_PutObjectInfrontOfObject((GXObject *)spark, obj);
    }
}

/* 0x42F6E0
   Thrown remote: spins and leaves sparks */
void RezThrownRemoteDoit(GXObject *obj)
{
    obj->gob_angle = (obj->gob_angle + 0x1e0000U) & 0xff0000;
    GOB_AddSpark(obj, 0);
    ScriptObjDoit(obj);
}

/* 0x42F720
   Rez throws his remote; it comes back like a boomerang (states 9 and 10) */
void RezBossThrowRemote(RezBoss *rez)
{
    GXObject *remote;
    GXAniScript *src;
    int y;
    int x;

    if (GOB_GetHotSpot((GXObject *)rez, 0, 0, &x, &y) != 0) {
        x += rez->gob_xpos;
        y += rez->gob_ypos;
        remote = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
        if (remote != NULL) {
            pRezThrownRemote = remote;
            remote->gob_currentFrameGroup = 14;
            remote->gob_currentFrameIndex = 0;
            remote->gob_doitFunc = RezThrownRemoteDoit;
            /* The plan is already one step further: 6 = the remote takes the other way */
            if (*pRezSequence == 6) {
                src = aBossScripts + 9;
            }
            else {
                src = aBossScripts + 10;
            }
            remote->gob_scripts[0] = *src;
            remote->gob_flags = rez->gob_flags;
            remote->gob_removeDist = 0x30000000;
            remote->gob_flags2 |= OB2_SCALED_DRAW;
        }
    }
}

/* 0x42F7E0
   The ball; its burst (animation 12) is drawn without interpolation */
void RezBombDoit(GXObject *obj)
{
    if (obj->gob_currentFrameGroup == 12) {
        obj->gob_lastShown = 0;
    }
    ScriptObjDoit(obj);
}

/* 0x42F800
   Ball that falls and bursts into a column (state 32) */
void RezBossDropBomb(RezBoss *rez, int x, int y)
{
    GXObject *bomb;

    bomb = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
    if (bomb != NULL) {
        bomb->gob_currentFrameGroup = 13;
        bomb->gob_currentFrameIndex = 0;
        bomb->gob_doitFunc = RezBombDoit;
        bomb->gob_scripts[0] = aBossScripts[32];
        bomb->gob_removeDist = 0x30000000;
    }
}

/* 0x42F860
   Bolt from the hand; rez_orderValue of Rez picks the direction (states 26-28) */
void RezBossShoot(RezBoss *rez)
{
    GXObject *bolt;
    GXAniScript *src;
    int y;
    int x;

    if (GOB_GetHotSpot((GXObject *)rez, 0, 0, &x, &y) != 0) {
        x += rez->gob_xpos;
        y += rez->gob_ypos;
        bolt = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
        if (bolt != NULL) {
            bolt->gob_currentFrameGroup = 17;
            bolt->gob_currentFrameIndex = 0;
            bolt->gob_doitFunc = ScriptObjDoit;
            if (rez->rez_orderValue == 1) {
                src = aBossScripts + 26;
            }
            else if (rez->rez_orderValue == 2) {
                src = aBossScripts + 27;
            }
            else {
                src = aBossScripts + 28;
            }
            bolt->gob_scripts[0] = *src;
            bolt->gob_removeDist = 0x30000000;
        }
    }
}

/* 0x42F910
   Beam from the hand of Rez (hot spot 0) down to the floor at y = 576, with a spark where it lands. angle:
   0-255.
   The line is kept for RezBossBeamHitsGex. The long blocks are the sine function, inlined twice (tangent = sin
   / cos) */
void RezBossDrawBeam(RezBoss *rez, int angle)
{
    int foldedB;
    int foldedA;
    int foldedD;
    int foldedC;
    Particle *spark;
    int invZoom;
    int handX;
    E_OB flipX;
    int x0;
    int x1;
    uint sign;
    uint *entry2;
    int *entry;
    int x3;
    int negCos;
    int cosine;
    int y0;
    int reach;
    int floorX;
    int x2;
    int spotX;
    int spotY;
    int floorX2;
    int handX2;
    int savedX;
    int savedY;
    int y1;
    int dx;
    int origGroup;
    uint sine;

    if (GOB_GetHotSpot((GXObject *)rez, 0, 0, &spotX, &spotY) == 0) {
        return;
    }
    handX = spotX + rez->gob_xpos;
    iRezBeamY0 = spotY + rez->gob_ypos;
    flipX = rez->gob_flags & OB_FLIPX;
    /* savedX, savedY and handX2 first hold y0, y1 and x1 of the beam; at the end they save the position and
   frame of Rez */
    savedY = iRezBeamY0 + 0x10000;
    handX2 = (flipX == 0 ? 0x10000 : -0x10000) + handX;
    /* Cosine of the angle */
    sine = angle + 64;
    if ((int)sine < 0) {
        if ((int)sine < -256) {
            sine = (int)(-angle - 64U) >> 31;
            foldedA = (((((-angle - 0x40U) ^ sine) - sine) & 0xff) ^ sine) - sine;
            if (foldedA <= 128) {
                if (foldedA <= 64) {
                    negCos = aiSinQuarter[foldedA];
                }
                else {
                    negCos = aiSinQuarter[128 - foldedA];
                }
            }
            else if (foldedA - 128 <= 0x40) {
                negCos = -aiSinQuarter[foldedA - 128];
            }
            else {
                negCos = -aiSinQuarter[0x100 - foldedA];
            }
        }
        else if ((int)sine < -128) {
            if (-0xc0 - angle <= 0x40) {
                /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                negCos = -aiSinQuarter[-0xc0 - angle];
            }
            else {
                /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                negCos = -aiSinQuarter[angle + 320];
            }
        }
        else if ((int)sine < -64) {
            negCos = aiSinQuarter[angle + 0xc0];
        }
        else {
            negCos = (aiSinQuarter - 64)[-angle];
        }
    LAB_0042fb00:
        sine = -negCos;
    }
    else if ((int)sine <= 256) {
        if ((int)sine > 128) {
            if (angle - 64 <= 0x40) {
                negCos = aiSinQuarter[angle - 64];
            }
            else {
                negCos = aiSinQuarter[0xc0 - angle];
            }
            goto LAB_0042fb00;
        }
        if ((int)sine <= 64) {
            sine = aiSinQuarter[angle + 64];
        }
        else {
            sine = aiSinQuarter[64 - angle];
        }
    }
    else {
        sign = (int)sine >> 31;
        foldedB = ((((sine ^ sign) - sign) & 0xff) ^ sign) - sign;
        if (foldedB > 128) {
            if (foldedB - 128 <= 0x40) {
                negCos = aiSinQuarter[foldedB - 128];
            }
            else {
                negCos = aiSinQuarter[0x100 - foldedB];
            }
            goto LAB_0042fb00;
        }
        if (foldedB <= 64) {
            sine = aiSinQuarter[foldedB];
        }
        else {
            sine = aiSinQuarter[128 - foldedB];
        }
    }
    /* Sine of the angle, with the sign turned round */
    cosine = (int)sine >> 8;
    if (cosine == 0) {
        cosine = 1;
    }
    if (angle < 0) {
        if (angle < -0x100) {
            foldedC = -angle % 0x100;
            if (foldedC <= 128) {
                if (foldedC > 64) {
                    entry2 = aiSinQuarter + 128 - foldedC;
                    goto LAB_0042fc64;
                }
                sine = aiSinQuarter[foldedC];
            }
            else if (foldedC - 128 <= 0x40) {
                sine = -aiSinQuarter[foldedC - 128];
            }
            else {
                sine = -aiSinQuarter[0x100 - foldedC];
            }
        }
        else if (angle < -0x80) {
            if (-0x80 - angle <= 0x40) {
                sine = -aiSinQuarter[-0x80 - angle];
            }
            else {
                sine = -aiSinQuarter[angle + 0x100];
            }
        }
        else {
            if (angle > -65) {
                entry = aiSinQuarter;
                entry2 = (uint *)(entry - angle);
                goto LAB_0042fc64;
            }
            sine = aiSinQuarter[angle + 0x80];
        }
    }
    else if (angle <= 0x100) {
        if (angle <= 0x80) {
            if (angle <= 64) {
                sine = aiSinQuarter[angle];
            }
            else {
                sine = aiSinQuarter[0x80 - angle];
            }
            goto LAB_0042fc68;
        }
        if (angle - 0x80 > 0x40) {
            entry2 = (uint *)(aiSinQuarter + 0x100 - angle);
            goto LAB_0042fc64;
        }
        sine = aiSinQuarter[angle - 0x80];
    }
    else {
        foldedD = angle % 0x100;
        if (foldedD <= 128) {
            if (foldedD <= 64) {
                sine = aiSinQuarter[foldedD];
            }
            else {
                sine = aiSinQuarter[128 - foldedD];
            }
            goto LAB_0042fc68;
        }
        if (foldedD - 128 <= 0x40) {
            sine = aiSinQuarter[foldedD - 128];
        }
        else {
            entry2 = (uint *)(aiSinQuarter + 0x100 - foldedD);
        LAB_0042fc64:
            sine = *entry2;
        }
    }
    sine = -sine;
LAB_0042fc68:
    reach = (((int)(sine << 8) / cosine) >> 8) * ((0x2400000 - iRezBeamY0) >> 8);
    dx = -reach;
    if (flipX != 0) {
        dx = reach;
    }
    floorX = dx + handX;
    floorX2 = floorX - 0x60000;
    iRezBeamX1 = floorX - 0x30000;
    /* Spark where the beam meets the floor */
    iRezBeamY1 = 0x2400000;
    iRezBeamX0 = handX;
    spotX = handX;
    spotY = iRezBeamY0;
    savedX = iRezBeamY0;
    spark = (Particle *)GOB_AddObject(OBT_PARTICLE, floorX - 0x30000, 0x2400000, pPlayerObjectLoadData);
    if (spark != NULL) {
        spark->gob_flags |= OB_ALLOWYCHANGE;
        spark->gob_maxyVel = 0x7fff0000;
        spark->gob_yVel = -UTL_ReallyRandom(0x40000);
        spark->gob_yAccl = 0x4000;
        spark->gob_currentFrameGroup = 27;
        spark->prt_ticksPerFrame = 6;
        spark->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
        spark->gob_flags2 |= OB2_SCALED_DRAW;
        GOB_PutObjectInfrontOfObject((GXObject *)spark, (GXObject *)rez);
    }
    if (iZoom <= 16) {
        invZoom = 0x10000000;
    }
    else {
        invZoom = (int)(0x10000000 / (__int64)(iZoom >> 4));
    }
    invZoom >>= 8;
    x0 = ((handX - iZoomCentreX) >> 8) * invZoom - iCameraX + iZoomCentreX + iZoomShiftX;
    x2 = ((floorX - iZoomCentreX) >> 8) * invZoom - iCameraX + iZoomCentreX + iZoomShiftX;
    x1 = ((handX2 - iZoomCentreX) >> 8) * invZoom - iCameraX + iZoomCentreX + iZoomShiftX;
    x3 = ((floorX2 - iZoomCentreX) >> 8) * invZoom - iCameraX + iZoomCentreX + iZoomShiftX;
    y0 = ((savedX - iZoomCentreY) >> 8) * invZoom - iCameraY + iZoomShiftY + iZoomCentreY;
    y1 = ((savedY - iZoomCentreY) >> 8) * invZoom - iCameraY + iZoomShiftY + iZoomCentreY;
    floorX2 = ((0x2400000 - iZoomCentreY) >> 8) * invZoom - iCameraY + iZoomShiftY + iZoomCentreY;
    handX2 = rez->gob_currentFrameIndex;
    origGroup = rez->gob_currentFrameGroup;
    savedY = rez->gob_ypos;
    savedX = rez->gob_xpos;
    rez->gob_currentFrameGroup = 18;
    rez->gob_currentFrameIndex = 0;
    /* The beam is frame 0 of animation 0x12, stretched to 4 corners */
    GOB_DisplayCelToQuad((GXObject *)rez, 0, x0, y0, x1, y1, x2, floorX2, x3, floorX2);
    rez->gob_currentFrameGroup = origGroup;
    rez->gob_currentFrameIndex = handX2;
    rez->gob_xpos = savedX;
    rez->gob_ypos = savedY;
}

/* 0x42FF10
   Rez (type 229). Only the placed object (rez_part = 0x40) starts the fight; his remote, bolts and balls have
   the same type */
void RezBossInit(RezBoss *obj, int bRemove)
{
    int offset;
    GXLoadObject *load;
    byte *script;
    byte ***scripts;

    if (obj->rez_part == RZP_BOSS) {
        if (bRemove != 0) {
            pRezThrownRemote = NULL;
            return;
        }
        load = obj->gob_objectLoadData;
        scripts = load->gxlob_scripts;
        if (scripts != NULL && *scripts != NULL) {
            /* Labels 0-39 of his script are the states 6-45 */
            for (offset = 0; offset < 40; offset++) {
                script = (*load->gxlob_scripts)[offset];
                if (script != NULL) {
                    aBossScripts[offset + 6].gas_scriptPtr = script;
                }
            }
        }
        pPlayer->gob_flags2 |= OB2_SCALED_DRAW;
        obj->gob_flags2 |= OB2_SCALED_DRAW;
        bCameraFollowEnabled = 0;
        obj->gob_scripts[0] = aBossScripts[0];
        obj->gob_flags |= OB_FLIPX;
        pRezBoss = (GXObject *)obj;
        bScriptVar2Counts = 0;
        bScriptVar1Counts = 0;
        iScriptVar3 = 0;
        iScriptVar2 = 0;
        iScriptVar1 = 0;
        pRezNextPhase = NULL;
        pRezOnHit = NULL;
        pRezThrownRemote = NULL;
        bRezTurretRightAsked = 1;
        bRezTurretRightNext = 1;
        bRezTurretLeftAsked = 0;
        bRezTurretLeftNext = 0;
        bRezPadLocked = 0;
        iZoomCamMode = RC_NONE;
        iBossLastState = -1;
        pRezArenaPart = NULL;
        bSkipLevelFadeIn = 1;
        iZoomMin = 0x10000;
        iZoomMax = 0x20000;
        iRezUnused = 6;
        if (bFading == 0) {
            PAL_StartFade(1, 0, 0, 0, 0, 0, 0);
        }
    }
}

/* 0x430060
   Next signed 16-bit number of the fight plan */
int BOSS_ReadWord(byte **seq)
{
    short value;

    value = *(short *)*seq;
    *seq += 2;
    return (int)value;
}

/* 0x430090
   Rez: follows the fight plan pRezSequence. After each hit the plan goes on with the next phase; the 5th hit
   ends the game.
   rez_order = order from the script (1 throw, 2 ball, 3 bolt, 4 remote is back, 5 / 6 count iScriptVar1 / 2, 7
   camera, 8 / 9 zoom range, 10 / 11 beam on / off),
   rez_depth = distance to the background (0 = level with Gex), rez_orderValue = value for the order */
void RezBossDoit(RezBoss *rez)
{
    E_SEVENT event;
    E_OB2 flags2;
    int value;
    byte *script;
    int dy;
    E_REZCMD state;
    byte cmd;

    nRezTicks++;
    /* Rez talks: a chance every 8 seconds */
    if (nRezTicks % 60 == 0) {
        SND_VoiceAddSituation(68);
    }
    if (nRezTicks % 240 == 0) {
        SND_VoicePlay(68);
    }
    /* Command 162: the whole boss waits */
    if (nRezWaitTicks > 0) {
        nRezWaitTicks--;
        return;
    }
    rez->gob_xold = rez->gob_xpos;
    rez->gob_yold = rez->gob_ypos;
    rez->gob_oldFlags = rez->gob_flags;
    rez->gob_oldGroup = rez->gob_currentFrameGroup;
    rez->gob_oldIndex = rez->gob_currentFrameIndex;
    rez->gob_leftEdge = 0;
    flags2 = rez->gob_flags2;
    rez->gob_rightEdge = 0;
    rez->gob_topEdge = 0;
    rez->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    rez->gob_flags2 = flags2;
    rez->gob_flags2 = flags2 & ~OB2_IN_WATER;
    /* Intro: all buttons are ignored */
    if (bRezPadLocked != 0) {
        abPadHeld.left = 0;
        abPadHeld.right = 0;
        abPadHeld.up = 0;
        abPadHeld.down = 0;
        abPadHeld.tongue = 0;
        abPadHeld.jump = 0;
        abPadHeld.tail = 0;
        abPadHeld.stop = 0;
        abPadHeld.run = 0;
        abPadHeld.rightShift = 0;
        abPadHeld.pause = 0;
        abPadHeld.stop2 = 0;
        abPadPressed.left = 0;
        abPadPressed.right = 0;
        abPadPressed.up = 0;
        abPadPressed.down = 0;
        abPadPressed.tongue = 0;
        abPadPressed.jump = 0;
        abPadPressed.tail = 0;
        abPadPressed.stop = 0;
        abPadPressed.run = 0;
        abPadPressed.rightShift = 0;
        abPadPressed.pause = 0;
        abPadPressed.stop2 = 0;
        uPadState = 0;
    }
    /* Commands (100 and above) run at once, then one state script per tick */
    cmd = *pRezSequence;
    state = (E_REZCMD)cmd;
    pRezSequence++;
    iRezOldDepth = rez->rez_depth;
    rez->gob_flags &= ~OB_EVENTMASK;
    ScriptObjMoveX((GXObject *)rez);
    ScriptObjMoveY((GXObject *)rez);
    if (cmd > 100) {
        do {
            switch (state) {
            case RC_CAM_GEX:
                /* Camera: Gex, Rez, arena part, all; 0x69 / 0x6a = zoomed out at the left / right edge */
                iZoomMin = 0x10000;
                iZoomMax = 0x10000;
                iZoomCamMode = RC_CAM_GEX;
                break;
            case RC_CAM_REZ:
                iZoomMin = 0x10000;
                iZoomMax = 0x10000;
                iZoomCamMode = RC_CAM_REZ;
                break;
            case RC_CAM_ARENA_PART:
                iZoomMin = 0x10000;
                iZoomMax = 0x10000;
                iZoomCamMode = RC_CAM_ARENA_PART;
                break;
            case RC_CAM_ALL:
                iZoomMin = 0x10000;
                iZoomMax = 0x20000;
                iZoomCamMode = RC_CAM_ALL;
                break;
            case RC_CAM_LEFT_END:
                iZoomMin = 0x20000;
                iZoomMax = 0x20000;
                iZoomCamMode = RC_CAM_LEFT_END;
                break;
            case RC_CAM_RIGHT_END:
                iZoomMin = 0x20000;
                iZoomMax = 0x20000;
                iZoomCamMode = RC_CAM_RIGHT_END;
                break;
            case RC_FADE_IN:
                /* Fade in / fade to white */
                if (bFading == 0) {
                    PAL_StartFade(1, 0, 0, 0, 0, 0, 0);
                }
                break;
            case RC_FADE_TO_WHITE:
                if (bFading == 0) {
                    PAL_StartFade(60, 0, 255, 0, 255, 0, 255);
                }
                break;
            case RC_LAST_VOICE:
                /* Last voice line; iScriptVar3 = 1 */
                SND_VoiceSetSituation(90);
                iScriptVar3 = 1;
                break;
            case RC_TURRET_RIGHT:
                /* Right turret */
                bRezTurretRightAsked = 1;
                break;
            case RC_GOTO:
                /* Goto */
                value = BOSS_ReadWord(&pRezSequence);
                pRezSequence = pRezSequence + value - 2;
                break;
            case RC_GAME_WON:
                /* The game is won */
                iGameMode = GM_END;
                iAppState = APP_END_VIDEO;
                eExitTransition = ET_FADE;
                break;
            case RC_PAD_OFF:
                /* Pad off / on */
                bRezPadLocked = 1;
                break;
            case RC_PAD_ON:
                SND_VoicePlay(90);
                SND_VoiceClearSituation();
                bRezPadLocked = 0;
                break;
            case RC_MOVE_GEX:
                /* Move Gex by dx, dy pixels */
                value = BOSS_ReadWord(&pRezSequence);
                dy = BOSS_ReadWord(&pRezSequence);
                pPlayer->gob_xpos += value * 0x10000;
                pPlayer->gob_ypos += dy * 0x10000;
                break;
            case RC_TURRET_LEFT:
                /* Left turret */
                bRezTurretLeftAsked = 1;
                break;
            case RC_GEX_REZ_OUT:
                RezOutObject((GXObject *)pPlayer);
                break;
            case RC_WAIT:
                nRezWaitTicks = (int)*pRezSequence;
                pRezSequence++;
                if (rez->gob_platHitType == -1) {
                    rez->gob_platform = NULL;
                }
                rez->gob_platHitType = -1;
                return;
            case RC_INVULNERABLE:
                /* Nothing can hurt him (class 5 checks flashTime) */
                rez->gob_flashTime = 100000;
                break;
            case RC_GOTO_IF_GEX_LOW:
                /* Jump unless Gex is high up on the right half */
                value = BOSS_ReadWord(&pRezSequence);
                if ((pPlayer->gob_ypos > 0x1a00000 || pPlayer->gob_xpos < 0x1600000) && pPlayer->gob_xpos < 0x3840000) {
                    pRezSequence = pRezSequence + value - 2;
                }
                break;
            case RC_GOTO_IF_GEX_RIGHT:
                /* Jump if Gex is right of x = 1200 */
                value = BOSS_ReadWord(&pRezSequence);
                if (pPlayer->gob_xpos > 0x4b00000) {
                    pRezSequence = pRezSequence + value - 2;
                }
                break;
            case RC_SET_NEXT_PHASE:
                /* Where the fight goes on after a hit = the next phase */
                pRezNextPhase = pRezSequence;
                value = BOSS_ReadWord(&pRezSequence);
                pRezNextPhase += value;
                break;
            case RC_SET_ON_HIT:
                /* What happens when he is hit */
                pRezOnHit = pRezSequence;
                value = BOSS_ReadWord(&pRezSequence);
                pRezOnHit += value;
                break;
            case RC_NEXT_PHASE:
                /* End of the hit reaction: next phase */
                rez->gob_flashTime = 0;
                pRezSequence = pRezNextPhase;
            }
            cmd = *pRezSequence;
            state = (E_REZCMD)cmd;
            pRezSequence++;
        } while (state != 100 && cmd >= 100);
    }
    /* Still running: stay at this step of the plan */
    if (BOSS_RunStateScript((GXObject *)rez, state) == 0) {
        pRezSequence--;
    }
    script = rez->gob_scripts[1].gas_scriptPtr;
    if (script != NULL) {
        rez->gob_scripts[1].gas_scriptPtr = SCRIPT_RunForObject((GXObject *)rez, rez->gob_scripts + 1, script, -1);
    }
    if (bScriptVar1Counts == 0) {
        if (bScriptVar2Counts != 0 && (iScriptVar2++, iScriptVar2 > 500)) {
            iScriptVar2 = 0;
            bScriptVar2Counts = 0;
        }
    }
    else {
        iScriptVar1++;
        if (iScriptVar1 > 500) {
            iScriptVar1 = 0;
            bScriptVar1Counts = 0;
        }
    }
    /* Order from the script */
    switch (rez->rez_order) {
    case 1:
        RezBossThrowRemote(rez);
        break;
    case 2:
        RezBossDropBomb(rez, rez->rez_orderValue, 0xc80000);
        break;
    case 3:
        RezBossShoot(rez);
        break;
    case 4:
        pRezThrownRemote = NULL;
        break;
    case 5:
        iScriptVar1 = 0;
        bScriptVar1Counts = 1;
        break;
    case 6:
        iScriptVar2 = 0;
        bScriptVar2Counts = 1;
        break;
    case 7:
        iZoomCamMode = rez->rez_orderValue;
        break;
    case 8:
        iZoomMin = rez->rez_orderValue;
        break;
    case 9:
        iZoomMax = rez->rez_orderValue;
        break;
    case 10:
        bRezBeamOn = 1;
        break;
    case 0xb:
        bRezBeamOn = 0;
    }
    if (rez->rez_order != 0) {
        rez->rez_order = 0;
    }
    /* Same event test as SCRIPT_RunObjectScripts, with its own context */
    for (value = 0; value < 12; value++) {
        event = rez->gob_events[value].goe_eventType;
        if (event != SEV_NONE && (dy = (*apfnScriptEvents[event])((GXObject *)rez)) != 0) {
            SCRIPT_RunForObject((GXObject *)rez, &oRezEventContext, rez->gob_events[value].goe_eventScript, event);
        }
    }
    if ((iRezOldDepth <= 0x8000 && rez->rez_depth > 0x8000) || (iRezOldDepth > 0x10000 && rez->rez_depth <= 0x10000)) {
        value = 2;
    }
    else {
        if (iRezOldDepth <= 0 || rez->rez_depth != 0) {
            if (rez->gob_platHitType == -1) {
                rez->gob_platform = NULL;
            }
            rez->gob_platHitType = -1;
            return;
        }
        value = 3;
    }
    /* He passes the depth of the monitors: draw him behind or in front of them */
    GOB_SetObjectDisplayPriority((GXObject *)rez, value);
    if (rez->gob_platHitType == -1) {
        rez->gob_platform = NULL;
    }
    rez->gob_platHitType = -1;
}

/* 0x4308D0
   Rez (type 229): draw with zoom, flashes when hit */
void RezBossDraw(RezBoss *obj)
{
    uint value;
    uint sign;
    int origX;
    int origXScale;
    int origY;
    int origYScale;

    origY = obj->gob_ypos;
    origX = obj->gob_xpos;
    origXScale = obj->gob_xScale;
    origYScale = obj->gob_yScale;
    ZOOM_ApplyToObjectShifted((GXObject *)obj);
    value = obj->gob_flashTime - 1;
    obj->gob_flashTime = value;
    if ((int)value <= 0) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
    else {
        sign = (int)value >> 31;
        if (((((value ^ sign) - sign) & 1) ^ sign) == sign) {
            value = obj->gob_pixc;
            obj->gob_pixc = 0x1d001d00;
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_pixc = value;
        }
        else {
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        }
    }
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_xScale = origXScale;
    obj->gob_yScale = origYScale;
    if (bRezBeamOn != 0) {
        RezBossDrawBeam(obj, obj->rez_orderValue);
    }
}

/* 0x430990
   1 = the line (x0,y0)-(x1,y1) crosses the box of obj
   Box = top, bottom, left, right relative to the position of obj */
int GOB_LineHitsBox(GXObject *obj, int top, int bottom, int left, int right, int x0, int y0, int x1, int y1)
{
    int xAtTop;
    int xAtBottom;
    int yAtLeft;
    int yAtRight;
    uint dx;
    int boxLeft;
    int boxTop;
    int boxBottom;
    int boxRight;
    uint dy;

    dx = x1 - x0;
    dy = y1 - y0;
    boxTop = top + obj->gob_ypos;
    boxBottom = bottom + obj->gob_ypos;
    boxLeft = left + obj->gob_xpos;
    boxRight = right + obj->gob_xpos;
    if ((x0 < boxLeft && x1 < boxLeft) || (boxRight < x0 && boxRight < x1) || (y0 < boxTop && y1 < boxTop) ||
        (boxBottom < y0 && boxBottom < y1)) {
        return 0;
    }
    xAtBottom = (int)dx >> 8;
    if ((dy & 0xffff0000) == 0) {
        xAtTop = ((boxTop - y0) >> 8) * xAtBottom;
        xAtBottom *= (boxBottom - y0) >> 8;
    }
    else {
        xAtTop = ((boxTop - y0) >> 8) * xAtBottom / ((int)dy >> 16);
        xAtBottom = ((boxBottom - y0) >> 8) * xAtBottom / ((int)dy >> 16);
    }
    yAtRight = (int)dy >> 8;
    if ((dx & 0xffff0000) == 0) {
        yAtLeft = ((boxLeft - x0) >> 8) * yAtRight;
        yAtRight *= (boxRight - x0) >> 8;
    }
    else {
        yAtLeft = ((boxLeft - x0) >> 8) * yAtRight / ((int)dx >> 16);
        yAtRight = ((boxRight - x0) >> 8) * yAtRight / ((int)dx >> 16);
    }
    if ((xAtTop + x0 < boxLeft || boxRight <= xAtTop + x0) &&
        (xAtBottom + x0 < boxLeft || boxRight <= xAtBottom + x0) &&
        (yAtLeft + y0 < boxTop || boxBottom <= yAtLeft + y0) &&
        (yAtRight + y0 < boxTop || boxBottom <= yAtRight + y0)) {
        return 0;
    }
    return 1;
}

/* 0x430B40
   1 = the beam crosses a hit area of Gex */
int RezBossBeamHitsGex(void)
{
    GXObFrame *frame;
    int bHit;
    int bAreaHit;
    int top;
    int left;
    int bottom;
    GXHitArea *next;
    int right;
    int areaRight;
    int areaLeft;

    frame = GOB_GetFrame((GXObject *)pPlayer);
    /* First the box round the whole picture */
    if ((pPlayer->gob_flags & OB_FLIPX) == 0) {
        right = frame->gxfrm_right;
        left = frame->gxfrm_left;
    }
    else {
        right = -frame->gxfrm_left;
        left = -frame->gxfrm_right;
    }
    bHit = GOB_LineHitsBox((GXObject *)pPlayer, frame->gxfrm_top, frame->gxfrm_bottom, left, right, iRezBeamX0,
                           iRezBeamY0, iRezBeamX1, iRezBeamY1);
    if (bHit != 0) {
        /* Then every hit area (0x80000000 = end of the list) */
        for (next = frame->gxfrm_hitAreas; next->gxha_left != -0x80000000; next++) {
            if ((((GXObject *)pPlayer)->gob_flags & OB_FLIPX) == 0) {
                areaLeft = next->gxha_left;
                areaRight = next->gxha_right;
            }
            else {
                areaLeft = -next->gxha_right;
                areaRight = -next->gxha_left;
            }
            if ((((GXObject *)pPlayer)->gob_flags & OB_FLIPY) == 0) {
                top = next->gxha_top;
                bottom = next->gxha_bottom;
            }
            else {
                top = -next->gxha_bottom;
                bottom = -next->gxha_top;
            }
            bAreaHit = GOB_LineHitsBox((GXObject *)pPlayer, top, bottom, areaLeft, areaRight, iRezBeamX0, iRezBeamY0,
                                       iRezBeamX1, iRezBeamY1);
            if (bAreaHit != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* 0x430C50
   Rez: hurts Gex; something that Gex spat (class 5) hurts him */
void RezBossClid(RezBoss *obj, CollideInfo *clid)
{
    uint otherClass;
    uint ownArea;

    if (clid->cld_small == 0 || obj->rez_depth != 0 || obj->rez_part != RZP_BOSS) {
        if (clid->cld_small != 0 && obj->rez_depth == 0 && ((byte)(obj->gob_flags >> 8) & 0xf) == 4 &&
            obj->gob_pgobClidWith == (GXObject *)pPlayer) {
            /* His remote, bolts and balls: only level with Gex and with collision class 4 */
            PlayerTakeHit();
        }
    }
    else {
        ownArea = obj->gob_phaClid->gxha_left & 0xffff;
        otherClass = (obj->gob_pgobClidWith->gob_flags & OB_CLDTYPE_MASK) >> 8;
        /* The beam: exact test of the line */
        if (ownArea == 5) {
            if (RezBossBeamHitsGex() != 0) {
                PlayerTakeHit();
            }
            iRezBeamY1 = 0;
            iRezBeamX1 = 0;
            iRezBeamY0 = 0;
            iRezBeamX0 = 0;
            return;
        }
        if (otherClass == 2 && bInvincibilityPowerUp == 0 &&
            ((obj->gob_phaClidWith->gxha_left & 0xffff) == ownArea || ownArea == 1)) {
            if (iDebugLevel > 1) {
                DEBUG_Printf("Damage To GEX\n");
            }
            PlayerTakeHit();
            return;
        }
        if (otherClass == 5 && obj->gob_flashTime <= 0) {
            /* Hit: the plan jumps to the hit reaction */
            pRezSequence = pRezOnHit;
        }
    }
}

/* 0x430D70
   Draws the energy ball with the zoom of the fight */
void RezArenaPartDraw(GXObject *obj)
{
    int origX;
    int origXScale;
    int origY;
    int origYScale;

    origY = obj->gob_ypos;
    origX = obj->gob_xpos;
    origXScale = obj->gob_xScale;
    origYScale = obj->gob_yScale;
    obj->gob_flags2 |= OB2_SCALED_DRAW;
    ZOOM_ApplyToObjectShifted(obj);
    GOB_DisplayObjectScaleAndRotate(obj);
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_xScale = origXScale;
    obj->gob_yScale = origYScale;
}

/* 0x430DE0
   Monitor of the Rez arena: hovers, starts at a random height */
void RezArenaMonitorInit(RezMonitor *obj, int bRemoved)
{
    int r;

    obj->gob_flags2 |= OB2_SCALED_DRAW;
    r = rand();
    obj->rmo_hoverTicks = 3;
    obj->rmo_hoverStep = r % 10;
}

/* 0x430E20
   Monitor: animation (unless rmo_bStill) and hovering, one of 10 steps every 3 ticks */
void RezArenaMonitorDoit(RezMonitor *obj)
{
    if (obj->rmo_bStill == 1) {
        obj->gob_currentFrameGroup = 0;
    }
    else {
        obj->gob_currentFrameIndex++;
        if (obj->gob_currentFrameIndex < 3) {
            goto LAB_00430e4b;
        }
    }
    obj->gob_currentFrameIndex = 0;
LAB_00430e4b:
    obj->rmo_hoverTicks--;
    if (obj->rmo_hoverTicks <= 0) {
        obj->rmo_hoverTicks = 3;
        obj->rmo_hoverStep++;
        if (obj->rmo_hoverStep == 10) {
            obj->rmo_hoverStep = 0;
        }
        obj->gob_ypos += aiHoverOffsetY[obj->rmo_hoverStep] * 0x10000;
    }
}

/* 0x430EA0
   Draws the monitor with the zoom of the fight, if it is in the view */
void RezArenaMonitorDraw(RezMonitor *obj)
{
    int origX;
    int origXScale;
    int origY;
    int origYScale;

    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    origXScale = obj->gob_xScale;
    origYScale = obj->gob_yScale;
    ZOOM_ApplyToObjectShifted((GXObject *)obj);
    if (iZoomViewLeft <= obj->gob_xpos && obj->gob_xpos < iZoomViewRight && iZoomViewTop <= obj->gob_ypos &&
        obj->gob_ypos < iZoomViewBottom) {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_xScale = origXScale;
    obj->gob_yScale = origYScale;
}

/* 0x430F20
   TV of the Rez arena (type 232): breaks into 6 burning pieces when its script sets rtv_bExplode */
void RezArenaTvDoit(RezTv *obj)
{
    uint rnd;
    Particle *piece;
    RezTv *tvPiece;
    int spot;
    uint sign;
    int value;
    int y;
    int x;
    uint rndPiece;

    /* Flying piece: spins, falls, smokes */
    if (obj->rtv_part == RZP_TV_PIECE) {
        rnd = rand();
        sign = (int)rnd >> 31;
        obj->gob_flags2 |= OB2_SCALED_DRAW;
        value = obj->gob_xAccl + obj->gob_xVel;
        spot = obj->gob_yAccl + obj->gob_yVel;
        obj->gob_xVel = value;
        obj->gob_yVel = spot;
        obj->gob_xpos += value;
        obj->gob_ypos += spot;
        obj->gob_angle = (obj->rtv_spin + obj->gob_angle) & 0xff0000;
        if (GOB_GetHotSpot((GXObject *)obj, 0, ((((rnd ^ sign) - sign) & 3) ^ sign) - sign, &x, &y) != 0) {
            x += obj->gob_xpos;
            y += obj->gob_ypos;
            piece = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
            if (piece != NULL) {
                piece->gob_flags |= OB_ALLOWYCHANGE;
                piece->gob_maxyVel = 0x7fff0000;
                piece->gob_yVel = 0;
                piece->gob_yAccl = 0xa000;
                piece->gob_currentFrameGroup = 27;
                piece->prt_ticksPerFrame = 3;
                piece->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                piece->gob_flags2 |= OB2_SCALED_DRAW;
                GOB_PutObjectInfrontOfObject((GXObject *)piece, (GXObject *)obj);
            }
        }
        if (obj->gob_ypos > 0x2a00000 || obj->gob_xpos > 0x5800000 || obj->gob_xpos < 0xe00000) {
            GOB_RemoveMapObject((GXObject *)obj);
        }
    }
    else {
        obj->gob_flags2 |= OB2_SCALED_DRAW;
        /* Whole TV: runs its script */
        ScriptObjDoit((GXObject *)obj);
        if (obj->rtv_bExplode != 0) {
            /* The script wants it to explode: 6 pieces, one from each hot spot */
            obj->rtv_bExplode = 0;
            for (spot = 0; spot < 6; spot++) {
                if (GOB_GetHotSpot((GXObject *)obj, 0, spot, &x, &y) != 0) {
                    x += obj->gob_xpos;
                    y += obj->gob_ypos;
                    tvPiece = (RezTv *)GOB_AddObject(OBT_REZ_ARENA_TV, x, y, obj->gob_objectLoadData);
                    if (tvPiece != NULL) {
                        rndPiece = rand();
                        rnd = (int)rndPiece >> 31;
                        tvPiece->gob_currentFrameGroup = 3;
                        tvPiece->gob_currentFrameIndex = spot + 1;
                        tvPiece->rtv_part = RZP_TV_PIECE;
                        if (((((rndPiece ^ rnd) - rnd) & 1) ^ rnd) == rnd) {
                            tvPiece->rtv_spin = (8 - (((((rndPiece ^ rnd) - rnd) & 0xf) ^ rnd) - rnd)) * 0x10000;
                        }
                        else {
                            tvPiece->rtv_spin = (((((rndPiece ^ rnd) - rnd) & 0xf) ^ rnd) - rnd + 8) * 0x10000;
                        }
                        tvPiece->gob_yAccl = 0x10000;
                        rnd = y - obj->gob_ypos + 0x140000;
                        tvPiece->gob_yVel = (int)rndPiece % ((int)rnd >> 17) * 0x10000 + ((int)(rnd & 0xfffe0001) >> 1);
                        tvPiece->gob_xAccl = 0;
                        rnd = x - obj->gob_xpos;
                        tvPiece->gob_xVel = (int)rndPiece % ((int)rnd >> 18) * 0x10000 + ((int)(rnd & 0xfffc0003) >> 2);
                        tvPiece->gob_drawFunc = (ObjectFunc *)BurningObjDraw;
                        tvPiece->gob_flags2 |= OB2_SCALED_DRAW;
                        GOB_PutObjectInfrontOfObject((GXObject *)tvPiece, (GXObject *)obj);
                    }
                }
            }
        }
    }
}

/* 0x431220
   Draws the TV with the zoom of the fight */
void RezArenaTvDraw(RezTv *obj)
{
    int origX;
    int origXScale;
    int origY;
    int origYScale;

    origX = obj->gob_xpos;
    origY = obj->gob_ypos;
    origXScale = obj->gob_xScale;
    origYScale = obj->gob_yScale;
    ZOOM_ApplyToObjectShifted((GXObject *)obj);
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    obj->gob_xpos = origX;
    obj->gob_ypos = origY;
    obj->gob_xScale = origXScale;
    obj->gob_yScale = origYScale;
}

/* 0x431280
   Camera of the Rez fight (type 233): starts at (816, 400), zoom 1.0. It resets only 8 of the 16 old zoom
   values,
   And not the old centres that ZOOM_FrameTargets uses */
void ZoomCamInit(void)
{
    int n;
    uint dy;
    uint dx;

    iZoomCentreX = 0x3300000;
    dx = iCameraX - 0x3300000;
    dy = iCameraY - 0x1900000;
    iZoomCentreY = 0x1900000;
    for (n = 0; n < 8; n++) {
        aZoomHistory[n] = 0x10000;
    }
    for (n = 0; n < 8; n++) {
        aiOldZoomYHistory[n] = (dy & 0xffffff00) + 0x1900000;
    }
    for (n = 0; n < 8; n++) {
        aiOldZoomXHistory[n] = (dx & 0xffffff00) + 0x3300000;
    }
    iZoom = 0x10000;
}

/* 0x431300
   Object type 233 doit: frames the player, the boss and its helper by iZoomCamMode (ZOOM_FrameTargets) */
void ZoomCamDoit(void)
{
    switch (iZoomCamMode) {
    case RC_CAM_GEX:
        ZOOM_FrameTargets((GXObject *)pPlayer, NULL, NULL);
        return;
    case RC_CAM_REZ:
        ZOOM_FrameTargets(pRezBoss, NULL, NULL);
        return;
    case RC_CAM_ARENA_PART:
        if (pRezArenaPart != NULL) {
            ZOOM_FrameTargets(pRezArenaPart, NULL, NULL);
            return;
        }
        break;
    case RC_CAM_ALL:
        ZOOM_FrameTargets((GXObject *)pPlayer, pRezBoss, pRezThrownRemote);
        return;
    case RC_CAM_LEFT_END:
        ZOOM_FrameTargets((GXObject *)pPlayer, NULL, NULL);
        return;
    case RC_CAM_RIGHT_END:
        ZOOM_FrameTargets((GXObject *)pPlayer, NULL, NULL);
        break;
    default:
        ZOOM_FrameTargets((GXObject *)pPlayer, pRezBoss, pRezThrownRemote);
    }
}

/* 0x4313D0
   Rez arena (type 234), kind in rtu_part. RZP_ENERGY: energy ball that carries the fight plan and the scripts
   of states 0-5; RZP_TURRET: turret with something to eat (side 2 = left) */
void RezArenaTurretInit(RezTurret *obj, int bRemoved)
{
    int offset;
    byte **labels;
    GXLoadObject *load;
    byte *script;
    byte ***scripts;

    if (obj->rtu_part != RZP_ENERGY) {
        if (obj->rtu_part == RZP_TURRET) {
            obj->gob_currentFrameGroup = 0;
            obj->gob_currentFrameIndex = 1;
            obj->gob_flags2 |= OB2_REZ_KEEP;
        }
        return;
    }
    ScriptObjInit((GXObject *)obj, 0);
    load = obj->gob_objectLoadData;
    scripts = load->gxlob_scripts;
    if (scripts != NULL && (labels = *scripts) != NULL) {
        /* Label 1 = fight plan, labels 2-7 = states 0-5 */
        pRezSequence = labels[1];
        /* offset = label * 4 (labels 2-7) */
        for (offset = 2; offset < 8; offset++) {
            script = (*load->gxlob_scripts)[offset];
            if (script != NULL) {
                aBossScripts[offset - 2].gas_scriptPtr = script;
            }
        }
    }
    pRezArenaPart = (GXObject *)obj;
    obj->gob_flags2 |= OB2_SCALED_DRAW;
    bRezTurretHit = 0;
}

/* 0x431470
   Turret: when the plan asks for it, shows an edible object. The turrets take turns */
void RezArenaTurretDoit(RezTurret *obj)
{
    GXObject *spitball;

    /* Energy ball: script and a spark every 8 ticks */
    if (obj->rtu_part == RZP_ENERGY) {
        nRezPartTicks++;
        ScriptObjDoit((GXObject *)obj);
        if (obj->rtu_side == 1) {
            pRezArenaPart = NULL;
        }
        if (nRezPartTicks % 8 == 0) {
            GOB_AddSpark((GXObject *)obj, 1);
        }
    }
    else if (obj->rtu_part == RZP_TURRET) {
        obj->rtu_coverTicks--;
        if (obj->rtu_coverTicks == 0) {
            obj->gob_currentFrameIndex = 1;
        }
        obj->rtu_hoverTicks--;
        if (obj->rtu_hoverTicks <= 0) {
            obj->rtu_hoverTicks = 3;
            obj->rtu_hoverStep++;
            if (obj->rtu_hoverStep == 10) {
                obj->rtu_hoverStep = 0;
            }
            obj->gob_ypos += aiHoverOffsetY[obj->rtu_hoverStep] * 0x10000;
        }
        if ((bRezTurretRightAsked != 0 && obj->rtu_side == 0 && bRezTurretRightNext != 0) ||
            (bRezTurretLeftAsked != 0 && obj->rtu_side == 2 && bRezTurretLeftNext != 0)) {
            /* Something to eat behind the cover */
            spitball = GOB_AddObject(OBT_REZ_ARENA_TURRET, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
            if (spitball != NULL) {
                spitball->gob_currentFrameGroup = 2;
                spitball->gob_currentFrameIndex = 0;
                spitball->gob_flags = obj->gob_flags;
                spitball->gob_flags |= OB_EDIBLE;
                GOB_PutObjectInfrontOfObject(spitball, (GXObject *)obj);
            }
            obj->gob_currentFrameIndex = 0;
            RezInObject((GXObject *)obj);
            /* The other turret is next */
            bRezTurretLeftNext = bRezTurretLeftAsked == 0;
            bRezTurretRightNext = !(bool)bRezTurretLeftNext;
            bRezTurretLeftAsked = 0;
            bRezTurretRightAsked = 0;
        }
    }
    else {
        RezArenaMonitorDoit((RezMonitor *)obj);
        /* The turret was hit: the object inside shows itself */
        if (bRezTurretHit != 0) {
            bRezTurretHit = 0;
            obj->gob_currentFrameGroup = 1;
            obj->gob_currentFrameIndex = 0;
        }
    }
}

/* 0x431640
   Tail hit on a turret: sparks, the cover dissolves, the object inside can be eaten */
void RezArenaTurretClid(RezTurret *obj, CollideInfo *clid)
{
    int n;

    if (clid->cld_small != 0 && obj->rtu_part == RZP_TURRET &&
        ((byte)(obj->gob_pgobClidWith->gob_flags >> 8) & 0xf) == 2 && (obj->gob_phaClidWith->gxha_left & 0xffff) == 1 &&
        obj->rtu_coverTicks < 0) {
        /* Read by the object inside */
        bRezTurretHit = 1;
        for (n = 0; n < 20; n++) {
            GOB_AddSpark((GXObject *)obj, 0);
        }
        RezOutObject((GXObject *)obj);
        obj->rtu_coverTicks = 20;
    }
}

/* 0x4316D0
   Type 240: all functions are empty */
void Obj240Init(GXObject *obj, int bRemoved)
{
}

/* 0x4316E0
   Type 240: empty */
void Obj240Doit(GXObject *obj)
{
}

/* 0x4316F0
   Type 240: empty */
void Obj240Draw(GXObject *obj)
{
}

/* 0x431700
   Type 291: all functions are empty */
void Obj291Init(GXObject *obj, int bRemoved)
{
}

/* 0x431710
   Type 291: empty */
void Obj291Doit(GXObject *obj)
{
}

/* 0x431720
   Type 291: empty */
void Obj291Draw(GXObject *obj)
{
}
