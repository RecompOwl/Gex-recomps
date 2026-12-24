#include "gex.h"

/* A random speed of up to 3 pixels per tick to one of the two sides */
static int GOB_RandomSparkVel(void)
{
    int sign;

    sign = UTL_ReallyRandom(2) == 0 ? -1 : 1;
    return sign * UTL_ReallyRandom(GEX_POS(3));
}

/* 0x42F5F0
   Sparkle at the object; flies in a random direction unless bStill */
void GOB_AddSpark(GXObject *obj, int bStill)
{
    Particle *spark;

    spark = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
    if (spark == NULL) {
        return;
    }
    if (bStill == 0) {
        spark->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
        spark->gob_maxxVel = SPEED_NO_LIMIT;
        spark->gob_xVel = GOB_RandomSparkVel();
        spark->gob_maxyVel = SPEED_NO_LIMIT;
        spark->gob_yVel = GOB_RandomSparkVel();
        spark->prt_ticksPerFrame = 3;
    }
    else {
        spark->prt_ticksPerFrame = 8;
    }
    spark->gob_currentFrameGroup = GXA_ICE_SPARKLE;
    spark->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
        spark->gob_flags2 |= OB2_SCALED_DRAW;
    }
    GOB_PutObjectInfrontOfObject((GXObject *)spark, obj);
}

/* 0x42F6E0
   Thrown remote: spins and leaves sparks */
void RezThrownRemoteDoit(GXObject *obj)
{
    obj->gob_angle = GEX_ANGLE_WRAP(obj->gob_angle + FIXED(30));
    GOB_AddSpark(obj, 0);
    ScriptObjDoit(obj);
}

/* 0x42F720
   Rez throws his remote; it comes back like a boomerang */
void RezBossThrowRemote(RezBoss *rez)
{
    GXObject *remote;
    int y;
    int x;

    if (GOB_GetHotSpot((GXObject *)rez, HS_ATTACK, 0, &x, &y) == 0) {
        return;
    }
    x += rez->gob_xpos;
    y += rez->gob_ypos;
    remote = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
    if (remote != NULL) {
        pRezThrownRemote = remote;
        remote->gob_currentFrameGroup = RZA_REMOTE;
        remote->gob_currentFrameIndex = 0;
        remote->gob_doitFunc = RezThrownRemoteDoit;
        /* pRezSequence is already one step further */
        remote->gob_scripts[0] = aBossScripts[*pRezSequence == BST_THROW_OTHER_WAY ? BST_REMOTE_OTHER_WAY : BST_REMOTE];
        remote->gob_flags = rez->gob_flags;
        remote->gob_removeDist = REMOVE_DIST_NEVER;
        remote->gob_flags2 |= OB2_SCALED_DRAW;
    }
}

/* 0x42F7E0
   The ball; its burst is drawn without interpolation */
void RezBombDoit(GXObject *obj)
{
    if (obj->gob_currentFrameGroup == RZA_BOMB_BURST) {
        obj->gob_lastShown = 0;
    }
    ScriptObjDoit(obj);
}

/* 0x42F800
   Ball that falls and bursts into a column */
void RezBossDropBomb(RezBoss *rez, int x, int y)
{
    GXObject *bomb;

    bomb = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
    if (bomb != NULL) {
        bomb->gob_currentFrameGroup = RZA_BOMB;
        bomb->gob_currentFrameIndex = 0;
        bomb->gob_doitFunc = RezBombDoit;
        bomb->gob_scripts[0] = aBossScripts[BST_BOMB];
        bomb->gob_removeDist = REMOVE_DIST_NEVER;
    }
}

/* 0x42F860
   Bolt from the hand; rez_orderValue of Rez picks the direction */
void RezBossShoot(RezBoss *rez)
{
    GXObject *bolt;
    int state;
    int y;
    int x;

    if (GOB_GetHotSpot((GXObject *)rez, HS_ATTACK, 0, &x, &y) == 0) {
        return;
    }
    x += rez->gob_xpos;
    y += rez->gob_ypos;
    bolt = GOB_AddObject(OBT_REZ_BOSS, x, y, rez->gob_objectLoadData);
    if (bolt != NULL) {
        bolt->gob_currentFrameGroup = RZA_BOLT;
        bolt->gob_currentFrameIndex = 0;
        bolt->gob_doitFunc = ScriptObjDoit;
        switch (rez->rez_orderValue) {
        case 1:
            state = BST_BOLT_1;
            break;
        case 2:
            state = BST_BOLT_2;
            break;
        default:
            state = BST_BOLT_3;
        }
        bolt->gob_scripts[0] = aBossScripts[state];
        bolt->gob_removeDist = REMOVE_DIST_NEVER;
    }
}

/* 0x42F910
   Beam from the hand of Rez (hot spot 0) down to the floor, with a spark where it lands. angle: 0-255.
   The line is kept for RezBossBeamHitsGex */
void RezBossDrawBeam(RezBoss *rez, int angle)
{
    Particle *spark;
    E_OB flipX;
    int spotX;
    int spotY;
    int handX;
    int handY;
    int handX2;
    int handY2;
    int floorX;
    int floorX2;
    int cosine;
    int tangent;
    int reach;
    int invZoom;
    int screenX;
    int screenY;
    int floorY;
    int savedGroup;
    int savedIndex;
    int savedX;
    int savedY;

    if (GOB_GetHotSpot((GXObject *)rez, HS_ATTACK, 0, &spotX, &spotY) == 0) {
        return;
    }
    handX = rez->gob_xpos + spotX;
    handY = rez->gob_ypos + spotY;
    flipX = rez->gob_flags & OB_FLIPX;
    /* One pixel wide at the hand */
    handX2 = flipX == 0 ? handX + GEX_POS(1) : handX - GEX_POS(1);
    handY2 = handY + GEX_POS(1);
    iRezBeamY0 = handY;
    cosine = FIXED8(UTL_Cos(angle));
    if (cosine == 0) {
        cosine = 1;
    }
    tangent = (UTL_Sin(angle) << 8) / cosine;
    reach = FIXED_MUL(tangent, GEX_POS(REZ_ARENA_FLOOR) - handY);
    floorX = flipX == 0 ? handX - reach : handX + reach;
    /* Six pixels wide on the floor, the line for the collision is in the middle */
    floorX2 = floorX - GEX_POS(6);
    iRezBeamX0 = handX;
    iRezBeamX1 = floorX - GEX_POS(3);
    iRezBeamY1 = GEX_POS(REZ_ARENA_FLOOR);
    /* Spark where the beam meets the floor */
    spark =
        (Particle *)GOB_AddObject(OBT_PARTICLE, floorX - GEX_POS(3), GEX_POS(REZ_ARENA_FLOOR), pPlayerObjectLoadData);
    if (spark != NULL) {
        spark->gob_flags |= OB_ALLOWYCHANGE;
        spark->gob_maxyVel = SPEED_NO_LIMIT;
        spark->gob_yVel = -UTL_ReallyRandom(GEX_POS(4));
        spark->gob_yAccl = GEX_POS(0.25);
        spark->gob_currentFrameGroup = GXA_BURN_PUFF;
        spark->prt_ticksPerFrame = 6;
        spark->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
        spark->gob_flags2 |= OB2_SCALED_DRAW;
        GOB_PutObjectInfrontOfObject((GXObject *)spark, (GXObject *)rez);
    }
    /* Level position -> screen position with the zoom */
    invZoom = ZOOM_GetInverse();
    screenX = iZoomCentreX + iZoomShiftX - iCameraX;
    screenY = iZoomCentreY + iZoomShiftY - iCameraY;
    floorY = FIXED_MUL(GEX_POS(REZ_ARENA_FLOOR) - iZoomCentreY, invZoom) + screenY;
    savedIndex = rez->gob_currentFrameIndex;
    savedGroup = rez->gob_currentFrameGroup;
    savedY = rez->gob_ypos;
    savedX = rez->gob_xpos;
    /* A small picture, stretched to 4 corners */
    rez->gob_currentFrameGroup = RZA_BEAM;
    rez->gob_currentFrameIndex = 0;
    GOB_DisplayCelToQuad(
        (GXObject *)rez, 0, FIXED_MUL(handX - iZoomCentreX, invZoom) + screenX,
        FIXED_MUL(handY - iZoomCentreY, invZoom) + screenY, FIXED_MUL(handX2 - iZoomCentreX, invZoom) + screenX,
        FIXED_MUL(handY2 - iZoomCentreY, invZoom) + screenY, FIXED_MUL(floorX - iZoomCentreX, invZoom) + screenX,
        floorY, FIXED_MUL(floorX2 - iZoomCentreX, invZoom) + screenX, floorY);
    rez->gob_currentFrameGroup = savedGroup;
    rez->gob_currentFrameIndex = savedIndex;
    rez->gob_xpos = savedX;
    rez->gob_ypos = savedY;
}

/* 0x42FF10
   Rez (type 229). Only the placed object (RZP_BOSS) starts the fight; his remote, bolts and balls have the same
   type */
void RezBossInit(RezBoss *obj, int bRemove)
{
    byte **labels;
    int i;

    if (obj->rez_part != RZP_BOSS) {
        return;
    }
    if (bRemove != 0) {
        pRezThrownRemote = NULL;
        return;
    }
    if (obj->gob_objectLoadData->gxlob_scripts != NULL && obj->gob_objectLoadData->gxlob_scripts[0] != NULL) {
        labels = obj->gob_objectLoadData->gxlob_scripts[0];
        for (i = 0; i < NUM_REZ_STATES; i++) {
            if (labels[i] != NULL) {
                aBossScripts[NUM_ENERGY_STATES + i].gas_scriptPtr = labels[i];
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
    iZoomMin = FIXED(1);
    iZoomMax = FIXED(2);
    iRezUnused = 6;
    if (bFading == 0) {
        PAL_StartFade(1, 0, 0, 0, 0, 0, 0);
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

static void PadClear(PadButtons *pad)
{
    pad->left = 0;
    pad->right = 0;
    pad->up = 0;
    pad->down = 0;
    pad->tongue = 0;
    pad->jump = 0;
    pad->tail = 0;
    pad->stop = 0;
    pad->run = 0;
    pad->rightShift = 0;
    pad->pause = 0;
    pad->stop2 = 0;
}

/* Reads the target of a jump in the fight plan: it is relative to the place of the number itself */
static byte *RezReadTarget(void)
{
    byte *start;

    start = pRezSequence;
    return start + BOSS_ReadWord(&pRezSequence);
}

static void RezSetCamera(E_REZCMD mode, int zoomMin, int zoomMax)
{
    iZoomMin = zoomMin;
    iZoomMax = zoomMax;
    iZoomCamMode = mode;
}

/* One command of the fight plan. 1 = Rez waits */
static int RezRunCommand(RezBoss *rez, E_REZCMD cmd)
{
    byte *target;

    switch (cmd) {
    case RC_CAM_GEX:
    case RC_CAM_REZ:
    case RC_CAM_ARENA_PART:
        RezSetCamera(cmd, FIXED(1), FIXED(1));
        break;
    case RC_CAM_ALL:
        RezSetCamera(cmd, FIXED(1), FIXED(2));
        break;
    case RC_CAM_LEFT_END:
    case RC_CAM_RIGHT_END:
        RezSetCamera(cmd, FIXED(2), FIXED(2));
        break;
    case RC_FADE_IN:
        if (bFading == 0) {
            PAL_StartFade(1, 0, 0, 0, 0, 0, 0);
        }
        break;
    case RC_FADE_TO_WHITE:
        if (bFading == 0) {
            PAL_StartFade(2 * TICKS_PER_SECOND, 0, 255, 0, 255, 0, 255);
        }
        break;
    case RC_LAST_VOICE:
        SND_VoiceSetSituation(VS_REZ_BEATEN);
        iScriptVar3 = 1;
        break;
    case RC_TURRET_RIGHT:
        bRezTurretRightAsked = 1;
        break;
    case RC_TURRET_LEFT:
        bRezTurretLeftAsked = 1;
        break;
    case RC_GAME_WON:
        iGameMode = GM_END;
        iAppState = APP_END_VIDEO;
        eExitTransition = ET_FADE;
        break;
    case RC_PAD_OFF:
        bRezPadLocked = 1;
        break;
    case RC_PAD_ON:
        SND_VoicePlay(VS_REZ_BEATEN);
        SND_VoiceClearSituation();
        bRezPadLocked = 0;
        break;
    case RC_MOVE_GEX:
        /* Followed by dx and dy in pixels */
        pPlayer->gob_xpos += GEX_POS(BOSS_ReadWord(&pRezSequence));
        pPlayer->gob_ypos += GEX_POS(BOSS_ReadWord(&pRezSequence));
        break;
    case RC_GEX_REZ_OUT:
        RezOutObject((GXObject *)pPlayer);
        break;
    case RC_WAIT:
        nRezWaitTicks = *pRezSequence++;
        return 1;
    case RC_INVULNERABLE:
        /* RezBossClid checks the flash time */
        rez->gob_flashTime = 100000;
        break;
    case RC_GOTO:
        pRezSequence = RezReadTarget();
        break;
    case RC_GOTO_IF_GEX_LOW:
        /* Unless Gex is high up on the right half */
        target = RezReadTarget();
        if ((pPlayer->gob_ypos > GEX_POS(416) || pPlayer->gob_xpos < GEX_POS(352)) &&
            pPlayer->gob_xpos < GEX_POS(900)) {
            pRezSequence = target;
        }
        break;
    case RC_GOTO_IF_GEX_RIGHT:
        target = RezReadTarget();
        if (pPlayer->gob_xpos > GEX_POS(1200)) {
            pRezSequence = target;
        }
        break;
    case RC_SET_NEXT_PHASE:
        /* Where the fight goes on after a hit */
        pRezNextPhase = RezReadTarget();
        break;
    case RC_SET_ON_HIT:
        pRezOnHit = RezReadTarget();
        break;
    case RC_NEXT_PHASE:
        /* End of the hit reaction */
        rez->gob_flashTime = 0;
        pRezSequence = pRezNextPhase;
    }
    return 0;
}

/* Order from the script of Rez */
static void RezRunOrder(RezBoss *rez)
{
    switch (rez->rez_order) {
    case RZO_THROW_REMOTE:
        RezBossThrowRemote(rez);
        break;
    case RZO_DROP_BOMB:
        RezBossDropBomb(rez, rez->rez_orderValue, GEX_POS(200));
        break;
    case RZO_SHOOT:
        RezBossShoot(rez);
        break;
    case RZO_REMOTE_IS_BACK:
        pRezThrownRemote = NULL;
        break;
    case RZO_COUNT_VAR_1:
        iScriptVar1 = 0;
        bScriptVar1Counts = 1;
        break;
    case RZO_COUNT_VAR_2:
        iScriptVar2 = 0;
        bScriptVar2Counts = 1;
        break;
    case RZO_CAMERA:
        iZoomCamMode = rez->rez_orderValue;
        break;
    case RZO_ZOOM_MIN:
        iZoomMin = rez->rez_orderValue;
        break;
    case RZO_ZOOM_MAX:
        iZoomMax = rez->rez_orderValue;
        break;
    case RZO_BEAM_ON:
        bRezBeamOn = 1;
        break;
    case RZO_BEAM_OFF:
        bRezBeamOn = 0;
    }
    rez->rez_order = 0;
}

/* 0x430090
   Rez: follows the fight plan pRezSequence. After each hit the plan goes on with the next phase; the 5th hit
   ends the game.
   rez_order = order from the script (E_REZORDER), rez_orderValue = its value,
   rez_depth = distance to the background (0 = level with Gex) */
void RezBossDoit(RezBoss *rez)
{
    E_SEVENT event;
    byte *script;
    E_REZCMD cmd;
    int i;

    nRezTicks++;
    if (nRezTicks % (2 * TICKS_PER_SECOND) == 0) {
        SND_VoiceAddSituation(VS_REZ_FIGHT);
    }
    if (nRezTicks % (8 * TICKS_PER_SECOND) == 0) {
        SND_VoicePlay(VS_REZ_FIGHT);
    }
    /* RC_WAIT: the whole boss waits */
    if (nRezWaitTicks > 0) {
        nRezWaitTicks--;
        return;
    }
    GOB_SaveOldState((GXObject *)rez);
    /* Intro: all buttons are ignored */
    if (bRezPadLocked != 0) {
        PadClear(&abPadHeld);
        PadClear(&abPadPressed);
        uPadState = 0;
    }
    cmd = *pRezSequence++;
    iRezOldDepth = rez->rez_depth;
    rez->gob_flags &= ~OB_EVENTMASK;
    ScriptObjMoveX((GXObject *)rez);
    ScriptObjMoveY((GXObject *)rez);
    /* All commands up to the next state run at once, then the script of the state runs for one tick */
    while (RC_IS_COMMAND(cmd)) {
        if (RezRunCommand(rez, cmd) != 0) {
            GOB_ResetPlatformHit((GXObject *)rez);
            return;
        }
        cmd = *pRezSequence++;
    }
    /* Still running: stay at this step of the plan */
    if (BOSS_RunStateScript((GXObject *)rez, cmd) == 0) {
        pRezSequence--;
    }
    script = rez->gob_scripts[1].gas_scriptPtr;
    if (script != NULL) {
        rez->gob_scripts[1].gas_scriptPtr = SCRIPT_RunForObject((GXObject *)rez, &rez->gob_scripts[1], script, -1);
    }
    /* Clocks of the scripts */
    if (bScriptVar1Counts != 0) {
        iScriptVar1++;
        if (iScriptVar1 > 500) {
            iScriptVar1 = 0;
            bScriptVar1Counts = 0;
        }
    }
    else if (bScriptVar2Counts != 0) {
        iScriptVar2++;
        if (iScriptVar2 > 500) {
            iScriptVar2 = 0;
            bScriptVar2Counts = 0;
        }
    }
    RezRunOrder(rez);
    /* Same event test as SCRIPT_RunObjectScripts, with its own context */
    for (i = 0; i < _countof(rez->gob_events); i++) {
        event = rez->gob_events[i].goe_eventType;
        if (event != SEV_NONE && apfnScriptEvents[event]((GXObject *)rez) != 0) {
            SCRIPT_RunForObject((GXObject *)rez, &oRezEventContext, rez->gob_events[i].goe_eventScript, event);
        }
    }
    /* He passes the depth of the monitors: draw him behind or in front of them */
    if ((iRezOldDepth <= FIXED(0.5) && rez->rez_depth > FIXED(0.5)) ||
        (iRezOldDepth > FIXED(1) && rez->rez_depth <= FIXED(1))) {
        GOB_SetObjectDisplayPriority((GXObject *)rez, 2);
    }
    else if (iRezOldDepth > 0 && rez->rez_depth == 0) {
        GOB_SetObjectDisplayPriority((GXObject *)rez, 3);
    }
    GOB_ResetPlatformHit((GXObject *)rez);
}

/* 0x4308D0
   Rez (type 229): draw with zoom, flashes when hit */
void RezBossDraw(RezBoss *obj)
{
    int savedX;
    int savedY;
    int savedXScale;
    int savedYScale;
    int savedPixc;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedXScale = obj->gob_xScale;
    savedYScale = obj->gob_yScale;
    ZOOM_ApplyToObjectShifted((GXObject *)obj);
    obj->gob_flashTime--;
    if (obj->gob_flashTime > 0 && obj->gob_flashTime % 2 == 0) {
        savedPixc = obj->gob_pixc;
        obj->gob_pixc = PIXC_DOUBLE_BRIGHT;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_pixc = savedPixc;
    }
    else {
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    }
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_xScale = savedXScale;
    obj->gob_yScale = savedYScale;
    if (bRezBeamOn != 0) {
        RezBossDrawBeam(obj, obj->rez_orderValue);
    }
}

/* 0x430990
   1 = the line (x0,y0)-(x1,y1) crosses the box of obj
   Box = top, bottom, left, right relative to the position of obj */
int GOB_LineHitsBox(GXObject *obj, int top, int bottom, int left, int right, int x0, int y0, int x1, int y1)
{
    int dx;
    int dy;
    int xAtTop;
    int xAtBottom;
    int yAtLeft;
    int yAtRight;

    dx = x1 - x0;
    dy = y1 - y0;
    top += obj->gob_ypos;
    bottom += obj->gob_ypos;
    left += obj->gob_xpos;
    right += obj->gob_xpos;
    /* Completely on one side of the box */
    if ((x0 < left && x1 < left) || (x0 > right && x1 > right) || (y0 < top && y1 < top) ||
        (y0 > bottom && y1 > bottom)) {
        return 0;
    }
    /* Where the line crosses the four sides */
    xAtTop = FIXED_MUL(top - y0, dx);
    xAtBottom = FIXED_MUL(bottom - y0, dx);
    if (GEX_POS_PIXEL(dy) != 0) {
        xAtTop /= GEX_POS_PIXEL(dy);
        xAtBottom /= GEX_POS_PIXEL(dy);
    }
    yAtLeft = FIXED_MUL(left - x0, dy);
    yAtRight = FIXED_MUL(right - x0, dy);
    if (GEX_POS_PIXEL(dx) != 0) {
        yAtLeft /= GEX_POS_PIXEL(dx);
        yAtRight /= GEX_POS_PIXEL(dx);
    }
    xAtTop += x0;
    xAtBottom += x0;
    yAtLeft += y0;
    yAtRight += y0;
    return (xAtTop >= left && xAtTop < right) || (xAtBottom >= left && xAtBottom < right) ||
           (yAtLeft >= top && yAtLeft < bottom) || (yAtRight >= top && yAtRight < bottom);
}

/* 0x430B40
   1 = the beam crosses a hit area of Gex */
int RezBossBeamHitsGex(void)
{
    GXObFrame *frame;
    GXHitArea *area;
    bool bFlipX;
    bool bFlipY;

    frame = GOB_GetFrame((GXObject *)pPlayer);
    bFlipX = (pPlayer->gob_flags & OB_FLIPX) != 0;
    bFlipY = (pPlayer->gob_flags & OB_FLIPY) != 0;
    /* First the box round the whole picture (only mirrored in x), then every hit area */
    if (GOB_LineHitsBox((GXObject *)pPlayer, frame->gxfrm_top, frame->gxfrm_bottom,
                        bFlipX ? -frame->gxfrm_right : frame->gxfrm_left,
                        bFlipX ? -frame->gxfrm_left : frame->gxfrm_right, iRezBeamX0, iRezBeamY0, iRezBeamX1,
                        iRezBeamY1) == 0) {
        return 0;
    }
    for (area = frame->gxfrm_hitAreas; area->gxha_left != HIT_AREA_END; area++) {
        if (GOB_LineHitsBox((GXObject *)pPlayer, bFlipY ? -area->gxha_bottom : area->gxha_top,
                            bFlipY ? -area->gxha_top : area->gxha_bottom, bFlipX ? -area->gxha_right : area->gxha_left,
                            bFlipX ? -area->gxha_left : area->gxha_right, iRezBeamX0, iRezBeamY0, iRezBeamX1,
                            iRezBeamY1) != 0) {
            return 1;
        }
    }
    return 0;
}

/* 0x430C50
   Rez: hurts Gex; something that Gex spat hurts him */
void RezBossClid(RezBoss *obj, CollideInfo *clid)
{
    uint otherType;
    uint ownArea;

    /* Only when he is level with Gex */
    if (clid->cld_small == 0 || obj->rez_depth != 0) {
        return;
    }
    if (obj->rez_part != RZP_BOSS) {
        /* His remote, bolts and balls */
        if (CLD_TYPE(obj->gob_flags) == CLD_TYPE(OB_CLD_HAZARD) && obj->gob_pgobClidWith == (GXObject *)pPlayer) {
            PlayerTakeHit();
        }
        return;
    }
    ownArea = HIT_AREA_TYPE(obj->gob_phaClid);
    otherType = CLD_TYPE(obj->gob_pgobClidWith->gob_flags);
    if (ownArea == HA_IGNORED) {
        /* The beam: exact test of the line */
        if (RezBossBeamHitsGex() != 0) {
            PlayerTakeHit();
        }
        iRezBeamY1 = 0;
        iRezBeamX1 = 0;
        iRezBeamY0 = 0;
        iRezBeamX0 = 0;
    }
    else if (otherType == CLD_TYPE(OB_CLD_PLAYER) && bInvincibilityPowerUp == 0 &&
             (HIT_AREA_TYPE(obj->gob_phaClidWith) == ownArea || ownArea == HA_ATTACK)) {
        if (iDebugLevel > 1) {
            DEBUG_Printf("Damage To GEX\n");
        }
        PlayerTakeHit();
    }
    else if (otherType == CLD_TYPE(OB_CLD_BREATH) && obj->gob_flashTime <= 0) {
        pRezSequence = pRezOnHit;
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

/* Next step of a hovering thing in the arena */
static void RezHover(int *yPos, int *hoverTicks, int *hoverStep)
{
    (*hoverTicks)--;
    if (*hoverTicks <= 0) {
        *hoverTicks = HOVER_TICKS;
        (*hoverStep)++;
        if (*hoverStep == NUM_HOVER_STEPS) {
            *hoverStep = 0;
        }
        *yPos += GEX_POS(aiHoverOffsetY[*hoverStep]);
    }
}

/* 0x430DE0
   Monitor of the Rez arena: hovers, starts at a random height */
void RezArenaMonitorInit(RezMonitor *obj, int bRemoved)
{
    int r;

    obj->gob_flags2 |= OB2_SCALED_DRAW;
    r = rand();
    obj->rmo_hoverTicks = HOVER_TICKS;
    obj->rmo_hoverStep = r % NUM_HOVER_STEPS;
}

/* 0x430E20
   Monitor: animation (unless rmo_bStill) and hovering */
void RezArenaMonitorDoit(RezMonitor *obj)
{
    if (obj->rmo_bStill == 1) {
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = 0;
    }
    else {
        obj->gob_currentFrameIndex++;
        if (obj->gob_currentFrameIndex >= 3) {
            obj->gob_currentFrameIndex = 0;
        }
    }
    RezHover(&obj->gob_ypos, &obj->rmo_hoverTicks, &obj->rmo_hoverStep);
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

/* A piece of a TV: spins, falls, smokes */
static void RezTvPieceDoit(RezTv *piece)
{
    Particle *smoke;
    int spot;
    int x;
    int y;

    spot = rand() % 4;
    piece->gob_xVel += piece->gob_xAccl;
    piece->gob_yVel += piece->gob_yAccl;
    piece->gob_xpos += piece->gob_xVel;
    piece->gob_ypos += piece->gob_yVel;
    piece->gob_angle = GEX_ANGLE_WRAP(piece->gob_angle + piece->rtv_spin);
    if (GOB_GetHotSpot((GXObject *)piece, HS_ATTACK, spot, &x, &y) != 0) {
        x += piece->gob_xpos;
        y += piece->gob_ypos;
        smoke = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
        if (smoke != NULL) {
            smoke->gob_flags |= OB_ALLOWYCHANGE;
            smoke->gob_maxyVel = SPEED_NO_LIMIT;
            smoke->gob_yVel = 0;
            smoke->gob_yAccl = GEX_POS(0.625);
            smoke->gob_currentFrameGroup = GXA_BURN_PUFF;
            smoke->prt_ticksPerFrame = 3;
            smoke->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
            smoke->gob_flags2 |= OB2_SCALED_DRAW;
            GOB_PutObjectInfrontOfObject((GXObject *)smoke, (GXObject *)piece);
        }
    }
    if (piece->gob_ypos > GEX_POS(672) || piece->gob_xpos > GEX_POS(1408) || piece->gob_xpos < GEX_POS(224)) {
        GOB_RemoveMapObject((GXObject *)piece);
    }
}

/* One burning piece from each hot spot */
static void RezTvExplode(RezTv *obj)
{
    RezTv *piece;
    int spot;
    int rnd;
    int x;
    int y;

    for (spot = 0; spot < NUM_TV_PIECES; spot++) {
        if (GOB_GetHotSpot((GXObject *)obj, HS_ATTACK, spot, &x, &y) == 0) {
            continue;
        }
        x += obj->gob_xpos;
        y += obj->gob_ypos;
        piece = (RezTv *)GOB_AddObject(OBT_REZ_ARENA_TV, x, y, obj->gob_objectLoadData);
        if (piece == NULL) {
            continue;
        }
        rnd = rand();
        piece->gob_currentFrameGroup = 3;
        piece->gob_currentFrameIndex = spot + 1;
        piece->rtv_part = RZP_TV_PIECE;
        piece->rtv_spin = rnd % 2 == 0 ? FIXED(8 - rnd % 16) : FIXED(8 + rnd % 16);
        piece->gob_yAccl = GEX_POS(1);
        /* The farther from the middle, the faster */
        y = GEX_POS_PIXEL(y - obj->gob_ypos + GEX_POS(20)) >> 1;
        piece->gob_yVel = GEX_POS(rnd % y + y);
        piece->gob_xAccl = 0;
        x = GEX_POS_PIXEL(x - obj->gob_xpos) >> 2;
        piece->gob_xVel = GEX_POS(rnd % x + x);
        piece->gob_drawFunc = (ObjectFunc *)BurningObjDraw;
        piece->gob_flags2 |= OB2_SCALED_DRAW;
        GOB_PutObjectInfrontOfObject((GXObject *)piece, (GXObject *)obj);
    }
}

/* 0x430F20
   TV of the Rez arena (type 232): breaks into burning pieces when its script sets rtv_bExplode */
void RezArenaTvDoit(RezTv *obj)
{
    obj->gob_flags2 |= OB2_SCALED_DRAW;
    if (obj->rtv_part == RZP_TV_PIECE) {
        RezTvPieceDoit(obj);
        return;
    }
    ScriptObjDoit((GXObject *)obj);
    if (obj->rtv_bExplode != 0) {
        obj->rtv_bExplode = 0;
        RezTvExplode(obj);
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
   values, and not the old centres that ZOOM_FrameTargets uses */
void ZoomCamInit(void)
{
    int cameraX;
    int cameraY;
    int i;

    iZoomCentreX = GEX_POS(816);
    iZoomCentreY = GEX_POS(400);
    cameraX = iZoomCentreX + FIXED_MUL(iCameraX - iZoomCentreX, FIXED(1));
    cameraY = iZoomCentreY + FIXED_MUL(iCameraY - iZoomCentreY, FIXED(1));
    for (i = 0; i < 8; i++) {
        aZoomHistory[i] = FIXED(1);
        aiOldZoomXHistory[i] = cameraX;
        aiOldZoomYHistory[i] = cameraY;
    }
    iZoom = FIXED(1);
}

/* 0x431300
   Object type 233 doit: frames the player, the boss and its helper by iZoomCamMode (ZOOM_FrameTargets) */
void ZoomCamDoit(void)
{
    switch (iZoomCamMode) {
    case RC_CAM_GEX:
    case RC_CAM_LEFT_END:
    case RC_CAM_RIGHT_END:
        ZOOM_FrameTargets((GXObject *)pPlayer, NULL, NULL);
        break;
    case RC_CAM_REZ:
        ZOOM_FrameTargets(pRezBoss, NULL, NULL);
        break;
    case RC_CAM_ARENA_PART:
        if (pRezArenaPart != NULL) {
            ZOOM_FrameTargets(pRezArenaPart, NULL, NULL);
        }
        break;
    default:
        /* RC_CAM_ALL */
        ZOOM_FrameTargets((GXObject *)pPlayer, pRezBoss, pRezThrownRemote);
    }
}

/* 0x4313D0
   Rez arena (type 234), kind in rtu_part. RZP_ENERGY: energy ball that carries the fight plan and the scripts
   of its own states; RZP_TURRET: turret with something to eat */
void RezArenaTurretInit(RezTurret *obj, int bRemoved)
{
    byte **labels;
    int i;

    if (obj->rtu_part == RZP_TURRET) {
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = TURRET_FRAME_CLOSED;
        obj->gob_flags2 |= OB2_REZ_KEEP;
    }
    else if (obj->rtu_part == RZP_ENERGY) {
        ScriptObjInit((GXObject *)obj, 0);
        if (obj->gob_objectLoadData->gxlob_scripts != NULL && obj->gob_objectLoadData->gxlob_scripts[0] != NULL) {
            /* Label 1 = fight plan, then the states */
            labels = obj->gob_objectLoadData->gxlob_scripts[0];
            pRezSequence = labels[1];
            for (i = 0; i < NUM_ENERGY_STATES; i++) {
                if (labels[2 + i] != NULL) {
                    aBossScripts[i].gas_scriptPtr = labels[2 + i];
                }
            }
        }
        pRezArenaPart = (GXObject *)obj;
        obj->gob_flags2 |= OB2_SCALED_DRAW;
        bRezTurretHit = 0;
    }
}

/* Puts something to eat behind the cover of a turret */
static void RezTurretLoad(RezTurret *obj)
{
    GXObject *food;

    food = GOB_AddObject(OBT_REZ_ARENA_TURRET, obj->gob_xpos, obj->gob_ypos, obj->gob_objectLoadData);
    if (food != NULL) {
        food->gob_currentFrameGroup = 2;
        food->gob_currentFrameIndex = 0;
        food->gob_flags = obj->gob_flags;
        food->gob_flags |= OB_EDIBLE;
        GOB_PutObjectInfrontOfObject(food, (GXObject *)obj);
    }
    obj->gob_currentFrameIndex = TURRET_FRAME_LOADED;
    RezInObject((GXObject *)obj);
}

/* 0x431470
   Turret: when the plan asks for it, shows an edible object. The turrets take turns */
void RezArenaTurretDoit(RezTurret *obj)
{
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
            obj->gob_currentFrameIndex = TURRET_FRAME_CLOSED;
        }
        RezHover(&obj->gob_ypos, &obj->rtu_hoverTicks, &obj->rtu_hoverStep);
        if ((bRezTurretRightAsked != 0 && obj->rtu_side == TURRET_RIGHT && bRezTurretRightNext != 0) ||
            (bRezTurretLeftAsked != 0 && obj->rtu_side == TURRET_LEFT && bRezTurretLeftNext != 0)) {
            RezTurretLoad(obj);
            /* The other turret is next */
            bRezTurretLeftNext = bRezTurretLeftAsked == 0;
            bRezTurretRightNext = bRezTurretLeftNext == 0;
            bRezTurretLeftAsked = 0;
            bRezTurretRightAsked = 0;
        }
    }
    else {
        /* The object inside: shows itself when the turret was hit */
        RezArenaMonitorDoit((RezMonitor *)obj);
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
    int i;

    if (clid->cld_small != 0 && obj->rtu_part == RZP_TURRET &&
        CLD_TYPE(obj->gob_pgobClidWith->gob_flags) == CLD_TYPE(OB_CLD_PLAYER) &&
        HIT_AREA_TYPE(obj->gob_phaClidWith) == HA_ATTACK && obj->rtu_coverTicks < 0) {
        bRezTurretHit = 1;
        for (i = 0; i < 20; i++) {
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
