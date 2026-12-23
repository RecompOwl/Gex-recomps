#include "gex.h"

/* 0x4206D0
   Direction Gex looks at: 6 left, 10 right; other values on walls and ceilings */
uint CAM_GetPlayerDirection(void)
{
    uint dir;

    dir = 6;
    if (pPlayer != NULL) {
        switch(auPlayerStateFlags[pPlayer->gob_state] >> 0x1c) {
        case 0:
        case PSF_SPEED_TWICE:
        case PSF_NOT_DRAWN_HERE:
            return (-(uint)((pPlayer->gob_flags & OB_FLIPX) == 0) & 0xfffffffc) + 10;
        case PSF_CAN_GRAB_CLIMB:
            return (pPlayer->gob_flags & OB_FLIPX) >> 0x1c | pPlayer->gob_angle >> 0x15;
        case PSF_CAN_GRAB_CLIMB|PSF_SPEED_TWICE:
        case PSF_NOT_DRAWN_HERE|PSF_SPEED_TWICE:
            dir = *(uint *)((int)aiSurfaceDirections + ((int)(pPlayer->gob_angle & 0xffcfffffU) >> 0x14));
        }
    }
    return dir;
}

/* 0x420770
   SND_VoicePlay(vsit) when the object is within 60x40 px of Gex and faces away from him
   (SCRIPT_PlayVoiceIfGexSeesMe) */
void GOB_PlayVoiceIfGexSeesMe(GXObject *obj, int vsit)
{
    int dy;
    uint dx;

    if ((((pPlayer != NULL) && (dx = obj->gob_xpos - pPlayer->gob_xpos, (int)((dx ^ (int)dx >> 0x1f) - ((int)dx >> 0x1f)) < 0x3c0000)) && (dy = obj->gob_ypos - pPlayer->gob_ypos, -0x280000 < dy)) && ((dy < 0x280000 && (((0 < (int)dx && ((obj->gob_flags & OB_FLIPX) == 0)) || (((int)dx < 0 && ((obj->gob_flags & OB_FLIPX) != 0)))))))) {
        SND_VoicePlay(vsit);
    }
}

/* 0x4207E0
   Tile at (x,y) has TIL_SOLID */
int M1_IsSolidAt(int x, int y)
{
    M1Block *block;

    block = M1_GetBlockAt(pLevData,x,y);
    return aTileAttributes[block->blk_attributeID].til_flags >> 0x1f;
}

/* 0x420820
   (x,y) is inside a solid tile: below its contour surface, or the tile has no contour */
int M1_IsInsideSolidAt(int x, int y)
{
    M1Block *block;
    int surface;

    block = M1_GetBlockAt(pLevData,x,y);
    if ((aTileAttributes[block->blk_attributeID].til_flags & TIL_SOLID) != 0) {
        if (block->blk_contourID == 0) {
            return 1;
        }
        surface = M1_GetContourHeight(pLevData,(uint)block->blk_contourID,x);
        if ((surface != 0) && (((y & 0xffe00000U) + surface) - 0x10000 <= (uint)y)) {
            return 1;
        }
    }
    return 0;
}

/* 0x4208A0
   GOB_KeepOutOfTiles: moves the object right, out of the tile under its left edge */
void GOB_PushOutRight(GXObject *obj, FrameInfo *fi)
{
    obj->gob_xpos += (0x200000 - (fi->fi_left & 0x1fffffU));
}

/* 0x4208D0
   GOB_KeepOutOfTiles: moves the object left, out of the tile under its right edge */
void GOB_PushOutLeft(GXObject *obj, FrameInfo *fi)
{
    obj->gob_xpos -= ((fi->fi_right & 0x1fffffU) + 0x10000);
}

/* 0x4208F0
   GOB_KeepOutOfTiles: moves the object down, out of the tile at its top edge */
void GOB_PushOutDown(GXObject *obj, FrameInfo *fi)
{
    obj->gob_ypos += (0x200000 - (fi->fi_top & 0x1fffffU));
}

/* 0x420920
   GOB_KeepOutOfTiles: lifts the object out of the tile at its bottom edge unless it can stand on the ground */
void GOB_PushOutUp(GXObject *obj, FrameInfo *fi)
{
    int onGround;

    onGround = PlayerFollowGround(pLevData,(GXPlayer *)obj);
    if (onGround == 0) {
        /* BUG (tested): should subtract, this pushes the object further down */
        obj->gob_ypos = obj->gob_ypos + (fi->fi_bottom & 0x1fffffU) + 0x10000;
    }
}

/* 0x420960
   Pushes the object out of solid tiles by testing its four box corners (official name from its
   'GOB_KeepOutOfTiles: ERROR' string) */
void GOB_KeepOutOfTiles(GXObject *obj)
{
    int topLeft;
    int topRight;
    int bottomLeft;
    int bottomRight;
    uint corners;
    FrameInfo fi;

    topLeft = CLD_ComputeAngleEdges(obj,&fi);
    if (topLeft == 0) {
        return;
    }
    /* Which corners are in solid tiles? */
    topLeft = M1_IsSolidAt(fi.fi_left,fi.fi_top);
    topRight = M1_IsSolidAt(fi.fi_right,fi.fi_top);
    bottomLeft = M1_IsSolidAt(fi.fi_left,fi.fi_bottom);
    bottomRight = M1_IsSolidAt(fi.fi_right,fi.fi_bottom);
    corners = (uint)(topLeft != 0) | (topRight == 0) - 1 & 0x10 | (bottomLeft == 0) - 1 & 0x100 | (bottomRight == 0) - 1 & 0x1000;
    /* 0x1 top left, 0x10 top right, 0x100 bottom left, 0x1000 bottom right */
    if (corners < 0x11) {
        if (corners == 0x10) goto LAB_00420ae4;
        if (corners != 1) {
            return;
        }
    }
    else {
        if (0x101 < corners) {
            if (corners < 0x1001) {
                if (corners != 0x1000) {
                    if (corners < 0x110) {
                        return;
                    }
                    if (corners < 0x112) {
                        GOB_PushOutRight(obj,&fi);
                        GOB_PushOutDown(obj,&fi);
                        return;
                    }
                    return;
                }
LAB_00420ae4:
                GOB_PushOutLeft(obj,&fi);
                return;
            }
            if (corners < 0x1011) {
                if (corners == 0x1010) goto LAB_00420ae4;
                if (corners != 0x1001) {
                    return;
                }
            }
            else {
                if (0x1100 < corners) {
                    if (corners == 0x1101) {
                        GOB_PushOutRight(obj,&fi);
                        GOB_PushOutUp(obj,&fi);
                        return;
                    }
                    if (corners == 0x1110) {
                        GOB_PushOutLeft(obj,&fi);
                        GOB_PushOutUp(obj,&fi);
                        return;
                    }
                    if (corners == 0x1111) {
                        DEBUG_PrintToDebugger("GOB_KeepOutOfTiles: ERROR : Your inside too many things!!!\n");
                        return;
                    }
                    return;
                }
                if (corners == 0x1100) {
                    GOB_PushOutUp(obj,&fi);
                    return;
                }
                if (corners != 0x1011) {
                    return;
                }
            }
            GOB_PushOutLeft(obj,&fi);
            GOB_PushOutDown(obj,&fi);
            return;
        }
        if (corners < 0x100) {
            if (corners == 0x11) {
                GOB_PushOutDown(obj,&fi);
                return;
            }
            return;
        }
    }
    GOB_PushOutRight(obj,&fi);
}

/* 0x420BC0
   First call of every Start.../Init... of a player state: Gex graphics back to the normal set, edges cleared;
   prints the old state at debug level 3 */
void PlayerBeginState(GXPlayer *player)
{
    player->gob_objectLoadData = pPlayerObjectLoadData;
    player->gob_leftEdge = 0;
    player->gob_rightEdge = 0;
    player->gob_topEdge = 0;
    player->gob_bottomEdge = 0;
    if (2 < iDebugLevel) {
        DEBUG_Printf("pstate was = %s\n",apszPlayerState[player->gob_state]);
    }
}

/* 0x420C10
   ATileAttributes[attribute at (x,y)].til_flags */
E_TILE M1_GetAttributeFlagsAt(int x, int y)
{
    int attr;

    attr = M1_GetAttributeAt(pLevData,x,y);
    return aTileAttributes[attr].til_flags;
}

/* 0x420C40
   Attribute flags of the tile at (x,y), only the solid and climbing bits (0xef008000)
   0xc0000000 = plain climbable wall, 0 = free */
E_TILE M1_GetSolidFlagsAt(M1Level *lev, int x, int y)
{
    int attr;

    attr = M1_GetAttributeAt(lev,x,y);
    return aTileAttributes[attr].til_flags & (TIL_SOLID|TIL_CLIMB|TIL_NO_CORNER|TIL_SLOPE_UP_L|TIL_SLOPE_UP_R|TIL_CEIL_SOLID_TL| TIL_CEIL_SOLID_TR|TIL_INSIDE_CORNER);
}

/* 0x420C70
   Sets gob_flags2 0x100 when the tile 8 px above the feet is water (attributes 0x50-0x53); returns gob_flags2
   bit 0x200 (in water last frame) */
int PlayerInWater(GXPlayer *player)
{
    int attr;

    if ((uTimer != uInWaterTimer) || (pWaterCheckPlayer != player)) {
        pWaterCheckPlayer = player;
        uInWaterTimer = uTimer;
        attr = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos + -0x80000);
        if ((0x4f < attr) && (attr < 0x54)) {
            player->gob_flags2 |= OB2_IN_WATER;
        }
    }
    return (player->gob_flags2 & OB2_WAS_IN_WATER) >> 9;
}

/* 0x420CE0
   Speed divisor in water: 2, or 8 in attribute 0x52; 0 out of water */
int PlayerGetWaterSlowdown(GXPlayer *player)
{
    int attr;
    int divisor;

    attr = PlayerInWater(player);
    if (attr == 0) {
        return 0;
    }
    divisor = 2;
    attr = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
    if (attr == 0x52) {
        divisor = 8;
    }
    return divisor;
}

/* 0x420D30
   Called when an air bubble of Gex is removed: at most 10 at a time */
void PlayerBubbleInit(GXObject *bubble, int bRemoved)
{
    nPlayerBubbles--;
}

/* 0x420D40
   Draw func of an air bubble: rises with a wobble, removed when it leaves water (attribute flag 1) */
void BubbleDraw(Bubble *obj)
{
    int removed;
    int randomTicks;
    int randomX;
    int newXVel;
    int newY;
    E_TILE attrFlags;
    int newX;
    int yAccl;
    int yVel;
    int xVel;

    removed = OBI_CheckRemoveObject((GXObject *)obj);
    if (removed != 0) {
        return;
    }
    /* Rise speed goes to iBubbleRiseSpeed */
    yVel = obj->gob_yVel;
    if (yVel < iBubbleRiseSpeed) {
        yAccl = iBubbleYAccl;
LAB_00420d78:
        obj->gob_yVel = yVel + yAccl;
    }
    else if (iBubbleRiseSpeed < yVel) {
        yAccl = -iBubbleYAccl;
        goto LAB_00420d78;
    }
    if (obj->bub_bSlowedDown == 0) {
        /* First slow down sideways */
        xVel = obj->gob_xVel;
        if (-1 < xVel) {
            if (iBubbleDriftSpeed < xVel) {
                obj->gob_xVel = xVel - iBubbleXFriction;
            }
            else {
                obj->bub_bSlowedDown = 1;
            }
            goto LAB_00420e18;
        }
        if (-xVel == iBubbleDriftSpeed || -iBubbleDriftSpeed < xVel) {
            obj->bub_bSlowedDown = 1;
            goto LAB_00420e18;
        }
        newXVel = iBubbleXFriction + xVel;
    }
    else {
        if (0 < obj->bub_driftTicks) {
            obj->bub_driftTicks = obj->bub_driftTicks + -1;
            goto LAB_00420e18;
        }
        /* Then a new random drift every few ticks */
        randomTicks = UTL_ReallyRandom(nBubbleDriftRange);
        obj->bub_driftTicks = nBubbleDriftMin + randomTicks;
        randomX = UTL_ReallyRandom(9);
        newXVel = (randomX + -4) * 0x10000 >> 2;
    }
    obj->gob_xVel = newXVel;
LAB_00420e18:
    newX = obj->gob_xVel + obj->gob_xpos;
    obj->gob_xpos = newX;
    newY = obj->gob_yVel + obj->gob_ypos;
    obj->gob_ypos = newY;
    /* Left the water: gone */
    attrFlags = M1_GetAttributeFlagsAt(newX,newY);
    if ((attrFlags & TIL_WATER) == 0) {
        GOB_RemoveObject((GXObject *)obj);
        return;
    }
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x420E60
   Draw func of a conveyor sand grain: animates, rides conveyor tiles 0x54/0x55, removed when it leaves them */
void SandDraw(SandGrain *obj)
{
    int ticks;
    GXObFrame *frame;
    int attribute;
    int newX;
    int onGround;
    bool bRemove;
    int savedY;

    bRemove = false;
    /* Next picture every 5 ticks */
    ticks = obj->sgr_frameTicks + 1;
    obj->sgr_frameTicks = ticks;
    if (4 < ticks) {
        obj->sgr_frameTicks = 0;
        obj->gob_currentFrameIndex++;
        frame = GOB_GetFrameNoFallback((GXObject *)obj);
        if (frame == NULL) {
            bRemove = true;
        }
    }
    /* Conveyor tiles 0x54 / 0x55 carry it 2 pixels left / right */
    attribute = M1_GetAttributeAt(pLevData,obj->gob_xpos,obj->gob_ypos);
    if (attribute == 0x54) {
        newX = obj->gob_xpos + -0x20000;
    }
    else {
        if (attribute != 0x55) {
            bRemove = true;
            goto LAB_00420ed6;
        }
        newX = obj->gob_xpos + 0x20000;
    }
    obj->gob_xpos = newX;
LAB_00420ed6:
    if (!bRemove) {
        onGround = GOB_GlueToContour(pLevData,(GXObject *)obj);
        if (onGround != 0) {
            /* Drawn 8 pixels higher, 1 more in every second 4 ticks */
            savedY = obj->gob_ypos;
            obj->gob_ypos = ((int)(uTimer << 0x1d) >> 0x1f & 0xffff0000U) + savedY + -0x80000;
            GOB_DisplayObject((GXObject *)obj);
            obj->gob_ypos = savedY;
            return;
        }
    }
    GOB_RemoveObject((GXObject *)obj);
}

/* 0x420F30
   1 in 4: adds a sand grain (type 0x5c, pSandLoadData) drawn by SandDraw */
void PlayerSpawnSand(GXPlayer *player)
{
    uint random;
    Particle *obj;

    if (pSandLoadData != NULL) {
        random = UTL_ReallyRandom32();
        if ((random & 3) == 0) {
            obj = (Particle *) GOB_AddObject(OBT_PARTICLE,player->gob_xpos,player->gob_ypos + 0x40000,pSandLoadData);
            if (obj != NULL) {
                obj->gob_drawFunc = (ObjectFunc *)SandDraw;
                if ((uTimer & 0xf) == 0) {
                    SND_VoicePlay(0x19);
                }
                GOB_PutObjectInfrontOfObject((GXObject *)obj,(GXObject *)player);
            }
        }
    }
}

/* 0x420FA0
   Conveyor tiles under Gex: 0x2d/0x2e move him 3 px left/right, 0x54/0x55 move 1 px and throw sand; once per
   frame */
int PlayerApplyConveyors(GXPlayer *player)
{
    int attr;

    if ((uTimer != uConveyorTimer) || (pConveyorPlayer != player)) {
        pConveyorPlayer = player;
        uConveyorTimer = uTimer;
        attr = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
        switch(attr) {
        case 0x2d:
            if ((uTimer & 0x3f) == 0) {
                SND_VoiceAddSituation(0x3d);
            }
            SND_VoicePlay(0x3d);
            player->gob_xpos = player->gob_xpos + -0x30000;
            bOnConveyor = 1;
            return 1;
        case 0x2e:
            if ((uTimer & 0x3f) == 0) {
                SND_VoiceAddSituation(0x3d);
            }
            SND_VoicePlay(0x3d);
            player->gob_xpos += 0x30000;
            bOnConveyor = 1;
            return 1;
        default:
            bOnConveyor = 0;
            return 0;
        case 0x54:
            SND_VoicePlay(0x19);
            player->gob_xpos = player->gob_xpos + -0x10000;
            PlayerSpawnSand(player);
            bOnConveyor = 1;
            return 1;
        case 0x55:
            SND_VoicePlay(0x19);
            PlayerSpawnSand(player);
            player->gob_xpos += 0x10000;
            bOnConveyor = 1;
        }
    }
    return bOnConveyor;
}

/* 0x421120
   Tube suction: pulls Gex towards (iSuctionX) while bSuctionPull, pushes away otherwise */
void PlayerApplySuctionX(GXPlayer *player)
{
    int distance;
    int dist;
    int x;

    if (bSuction != 0) {
        x = player->gob_xpos;
        distance = iSuctionX - x;
        /* Within 48 pixels */
        dist = distance;
        if (0x2fffff < distance) {
            dist = 0x300000;
        }
        if (dist < -0x2fffff) {
            dist = -0x300000;
        }
        dist = dist >> 0x10;
        if (dist != 0) {
            if (bSuctionPull != 0) {
                if ((auPlayerStateFlags[player->gob_state] & PSF_PUSH_BY_SPEED) == 0) {
                    /* Pull: 5 / distance pixels per tick, in the air as speed */
                    player->gob_xpos = (int)(0x50000 / (__int64)dist) + x;
                    return;
                }
                player->gob_xVel += (int)(0x50000 / (__int64)dist);
                return;
            }
            if ((auPlayerStateFlags[player->gob_state] & PSF_PUSH_BY_SPEED) != 0) {
                player->gob_xVel += (int)(-0x20000 / (__int64)dist);
                return;
            }
            /* Push away */
            player->gob_xpos = (int)(-0x50000 / (__int64)dist) + x;
        }
    }
}

/* 0x4211D0
   Tube suction on y towards iSuctionY */
void PlayerApplySuctionY(GXPlayer *player)
{
    uint xDiff;
    int xDistance;
    int yDiff;
    int dist;
    int divisor;
    uint sign;
    int damping;
    uint yVel;
    int y;

    if (bSuction != 0) {
        xDiff = iSuctionX - player->gob_xpos;
        sign = (int)xDiff >> 0x1f;
        /* More than 10 pixels beside the tube: weaker */
        xDistance = ((xDiff ^ sign) - sign) + -0xa0000;
        if (xDistance < 1) {
            xDistance = 0;
        }
        y = player->gob_ypos;
        yDiff = iSuctionY - y;
        if (yDiff < 0) {
            dist = yDiff - xDistance;
            if (-2 < dist) {
                dist = -1;
            }
        }
        else {
            dist = yDiff + xDistance;
            if (dist < 2) {
                dist = 1;
            }
        }
        if (0x2fffff < dist) {
            dist = 0x300000;
        }
        if (dist < -0x2fffff) {
            dist = -0x300000;
        }
        dist = dist >> 0x10;
        divisor = dist;
        if (dist == 0) {
            divisor = 1;
        }
        yVel = player->gob_yVel;
        /* Fast vertical speed is changed by 1/16 as well */
        if ((0x3ffff < (int)yVel) || (damping = 0, (int)yVel < 1)) {
            damping = (int)(yVel & 0xffffff0f) >> 4;
        }
        if (bSuctionPull != 0) {
            if ((auPlayerStateFlags[player->gob_state] & PSF_PUSH_BY_SPEED) == 0) {
                player->gob_ypos = (int)(0x280000 / (__int64)divisor) + y;
                return;
            }
            player->gob_yVel = (int)(0x280000 / (__int64)divisor) + damping + yVel;
            return;
        }
        if ((auPlayerStateFlags[player->gob_state] & PSF_PUSH_BY_SPEED) != 0) {
            player->gob_yVel = ((int)(-0x280000 / (__int64)divisor) - damping) + yVel;
            return;
        }
        player->gob_ypos = (int)(-0x280000 / (__int64)divisor) + y;
    }
}

/* 0x4212D0
   iBounceRequest > 0: jumps, the start speed is held for that many frames without the jump button; < 0:
   Falling; 1 = state changed */
int PlayerCheckBounceRequest(GXPlayer *player)
{
    int holdFrames;
    int savedYVel;

    holdFrames = iBounceRequest;
    if (iBounceRequest < 0) {
        iBounceRequest = 0;
        StartPlayerFalling(player);
        return 1;
    }
    if (iBounceRequest < 1) {
        return 0;
    }
    savedYVel = player->gob_yVel;
    iBounceRequest = 0;
    StartPlayerStandJump(player);
    player->gob_yVel = savedYVel;
    player->gob_work2 = holdFrames;
    return 1;
}

/* 0x421340
   X tile callback moving left: on a wall hit stores xVel in iWallHitXVel and stops */
int PlayerHitWallLeft(GXPlayer *player)
{
    if (iBounceRequest == 0) {
        if ((player->gob_xVel < 0) && (bTileHitInFront != 0)) {
            iWallHitXVel = player->gob_xVel;
            player->gob_xVel = 0;
        }
    }
    return 1;
}

/* 0x421380
   X tile callback moving right: on a wall hit stores xVel in iWallHitXVel and stops */
int PlayerHitWallRight(GXPlayer *player)
{
    if (iBounceRequest == 0) {
        if ((0 < player->gob_xVel) && (bTileHitInFront != 0)) {
            iWallHitXVel = player->gob_xVel;
            player->gob_xVel = 0;
        }
    }
    return 1;
}

/* 0x4213C0
   TILES_CheckXTileClid with PlayerHitWallLeft/Right for the direction of xVel */
void PlayerCheckWalls(M1Level *lev, GXPlayer *player)
{
    TileHitFunc *pfnHit;

    pfnHit = (TileHitFunc *)PlayerHitWallRight;
    if (player->gob_xVel < 0) {
        pfnHit = (TileHitFunc *)PlayerHitWallLeft;
    }
    TILES_CheckXTileClid(lev,(GXObject *)player,pfnHit);
}

/* 0x4213F0
   XVel += xAccl (with 0x2000 friction in states with flag 0x40), clamp to maxxVel, conveyors, tube pull, then
   xpos += xVel (slowed in water) */
void PlayerMoveX(GXPlayer *player)
{
    int limit;
    int slowdown;
    int newVel;
    int accl;

    accl = player->gob_xAccl;
    newVel = player->gob_xVel + accl;
    player->gob_xVel = newVel;
    if (newVel < 0) {
        /* No pad input: friction 1/8 pixel per tick */
        if (((accl == 0) && ((auPlayerStateFlags[player->gob_state] & PSF_FRICTION) != 0)) && (player->gob_xVel = newVel + 0x2000, 0 < newVel + 0x2000)) {
            player->gob_xVel = 0;
        }
        limit = -player->gob_maxxVel;
        if (limit <= player->gob_xVel) goto LAB_00421491;
    }
    else {
        if (newVel < 1) goto LAB_00421491;
        if (((accl == 0) && ((auPlayerStateFlags[player->gob_state] & PSF_FRICTION) != 0)) && (player->gob_xVel = newVel + -0x2000, newVel + -0x2000 < 0)) {
            player->gob_xVel = 0;
        }
        limit = player->gob_maxxVel;
        if (player->gob_xVel <= limit) goto LAB_00421491;
    }
    player->gob_xVel = limit;
LAB_00421491:
    PlayerApplyConveyors(player);
    PlayerApplySuctionX(player);
    /* Slower in water */
    slowdown = PlayerGetWaterSlowdown(player);
    if (slowdown == 0) {
        player->gob_xpos += player->gob_xVel;
        return;
    }
    player->gob_xpos += player->gob_xVel / slowdown;
}

/* 0x4214D0
   YVel += yAccl clamped to maxyVel, tube pull, then ypos += yVel (slowed in water) */
void PlayerMoveY(GXPlayer *player)
{
    int limit;
    int slowdown;
    int newVel;
    int maxVel;
    int yVel;

    /* Gravity, limited to gob_maxyVel */
    newVel = player->gob_yAccl + player->gob_yVel;
    maxVel = player->gob_maxyVel;
    player->gob_yVel = newVel;
    if (newVel < 0) {
        limit = -maxVel;
        if (-newVel == maxVel || limit < newVel) goto LAB_00421504;
    }
    else {
        limit = maxVel;
        if (newVel <= maxVel) goto LAB_00421504;
    }
    player->gob_yVel = limit;
LAB_00421504:
    PlayerApplySuctionY(player);
    slowdown = PlayerGetWaterSlowdown(player);
    if (slowdown == 0) {
        player->gob_ypos += player->gob_yVel;
        return;
    }
    yVel = player->gob_yVel;
    /* In water: up at 1.5 / slowdown, down at 1 / slowdown */
    if (yVel < 1) {
        player->gob_ypos += ((int)(0x18000 / (__int64)slowdown) >> 8) * (yVel >> 8);
        return;
    }
    player->gob_ypos += yVel / slowdown;
}

/* 0x421560
   Steps ypos from yold to ypos in 8 px steps, gluing to the contour; 1 = on ground (0 makes the caller fall) */
int PlayerFollowGround(M1Level *lev, GXPlayer *player)
{
    int onGround;
    int step;
    int y;
    bool last;
    int yEnd;

    last = false;
    step = 0x80000;
    yEnd = player->gob_ypos;
    y = player->gob_yold;
    if (yEnd <= y) {
        step = -0x80000;
    }
    do {
        y += step;
        if (step < 0) {
            if (y < yEnd) {
LAB_0042159d:
                last = true;
                y = yEnd;
            }
        }
        else if (yEnd < y) goto LAB_0042159d;
        player->gob_ypos = y;
        onGround = GOB_GlueToContour(lev,(GXObject *)player);
        if ((onGround != 0) || (last)) {
            return onGround;
        }
    } while (true);
}

/* 0x4215D0
   Airborne landing test from the box bottom: steps 6 px towards the ground with GOB_CheckLanding; on landing
   requests the land sound (0x81) */
int PlayerCheckLanding(GXPlayer *player)
{
    int step;
    int landed;
    int offset;
    int feetOffset;
    FrameInfo fi;

    feetOffset = 0;
    offset = player->gob_angle;
    /* Lowest point of the upright picture */
    player->gob_angle = 0;
    step = CLD_ComputeAngleEdges((GXObject *)player,&fi);
    if (step != 0) {
        feetOffset = fi.fi_bottom - player->gob_ypos;
    }
    /* Go from the feet of the last tick to the feet now in steps of 6 px, so that he cannot fall through thin
       floors */
    player->gob_angle = offset;
    step = -0x60000;
    offset = (player->gob_yold - player->gob_ypos) + iPlayerFeetOffset;
    iPlayerFeetOffset = feetOffset;
    if (offset < feetOffset) {
        step = 0x60000;
    }
    do {
        offset += step;
        if (step < 1) {
            if (offset < feetOffset) goto LAB_00421641;
        }
        else if (feetOffset < offset) {
LAB_00421641:
            offset = feetOffset;
        }
        landed = GOB_CheckLanding((GXObject *)player,offset);
        if (landed != 0) {
            /* Falling: put him exactly on the ground */
            player->gob_ypos += offset;
            if (-1 < player->gob_yVel) {
                PlayerFollowGround(pLevData,player);
            }
            goto LAB_0042167c;
        }
        if (offset == feetOffset) {
LAB_0042167c:
            if (landed != 0) {
                iPlayerSoundRequest = 0x81;
                iBumperChain = 0;
            }
            return landed;
        }
    } while (true);
}

/* 0x4216B0
   Adds a splash (type 0x5c, pSplashLoadData) at the water surface above the object (SCRIPT_MakeSplash) */
void GOB_MakeSplash(GXObject *obj)
{
    E_TILE attrFlags;
    Particle *splash;
    int nTiles;
    uint y;

    if (pSplashLoadData != NULL) {
        nTiles = 0;
        y = obj->gob_ypos & 0xffe00000;
        do {
            /* Search the surface up to 3 tiles higher */
            attrFlags = M1_GetAttributeFlagsAt(obj->gob_xpos,y);
            if ((attrFlags & TIL_WATER) == 0) break;
            y -= 0x200000;
            nTiles++;
        } while (nTiles < 3);
        if (nTiles < 3) {
            splash = (Particle *)GOB_AddObject(OBT_PARTICLE,obj->gob_xpos,y + 0x240000,pSplashLoadData);
            if (splash != NULL) {
                splash->prt_ticksPerFrame = 3;
                splash->prt_effects = PTF_REMOVE_AT_END|PTF_ANIMATED;
                GOB_MakeSoundDefault((GXObject *)splash,0xfe);
                GOB_PutObjectInfrontOfObject((GXObject *)splash,obj);
            }
        }
    }
}

/* 0x421740
   Makes a splash when Gex enters or leaves water (gob_flags2 0x100 differs from 0x200) */
void PlayerCheckSplash(GXPlayer *player)
{
    E_OB2 inWater;

    inWater = player->gob_flags2 & OB2_IN_WATER;
    if ((player->gob_flags2 & OB2_WAS_IN_WATER) >> 9 != (uint)(inWater != 0)) {
        if (inWater != 0) {
            GOB_MakeSplash((GXObject *)player);
            return;
        }
        GOB_MakeSplash((GXObject *)player);
    }
}

/* 0x421780
   After landing still, nudges xVel 2 px towards ground found 12 px to either side */
void PlayerNudgeOffLedge(GXPlayer *player)
{
    int distLeft;
    int distRight;

    if (((bLandedOnTile != 0) && (player->gob_xVel == 0)) && (player->gob_xAccl == 0)) {
        distLeft = M1_GetContourDistAt(pLevData,player->gob_xpos + -0xc0000,player->gob_ypos);
        distRight = M1_GetContourDistAt(pLevData,player->gob_xpos + 0xc0000,player->gob_ypos);
        if ((distLeft < 0x100000) && (-0x100000 < distLeft)) {
            player->gob_xVel = -0x20000;
            return;
        }
        if ((distRight < 0x100000) && (-0x100000 < distRight)) {
            player->gob_xVel = 0x20000;
        }
    }
}

/* 0x421820
   Solid tile 48 px above the feet (left, right or centre): Gex cannot stand up from a duck */
int PlayerHasLowCeiling(GXPlayer *player)
{
    int ok;
    E_TILE leftFlags;
    E_TILE rightFlags;
    E_TILE middleFlags;
    int y;
    FrameInfo box;

    ok = CLD_ComputeAngleEdges((GXObject *)player,&box);
    if (ok != 0) {
        y = player->gob_ypos + -0x300000;
        leftFlags = M1_GetAttributeFlagsAt(box.fi_left + 0x100000,y);
        if ((leftFlags & TIL_SOLID) == 0) {
            rightFlags = M1_GetAttributeFlagsAt(box.fi_right + -0x100000,y);
            if ((rightFlags & TIL_SOLID) == 0) {
                middleFlags = M1_GetAttributeFlagsAt(player->gob_xpos,y);
                if ((middleFlags & TIL_SOLID) == 0) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

/* 0x4218A0
   1 = Gex clings to a wall in a tile with attribute 0x57 (tight spaces): he cannot leap off,
   And his tongue and tail attacks are short */
int PlayerAtNoLeapTile(GXPlayer *player)
{
    int attr;
    uint orient;

    orient = (player->gob_flags & OB_FLIPX) >> 0x1c | player->gob_angle >> 0x15;
    attr = M1_GetAttributeAt(pLevData,aFacingTileOffset[orient].x + player->gob_xpos, aFacingTileOffset[orient].y + player->gob_ypos);
    return (uint)(attr == 0x57);
}

/* 0x421900
   Breaks breakable tiles at hotspot 0 and both hotspot-3 points (tail and tongue tips) */
uint PlayerBreakTilesAtHotspots(GXPlayer *player)
{
    int ok;
    int ok2;
    uint broken2;
    int ok3;
    uint broken3;
    uint broken;
    int spotY;
    int spotX;

    broken = 0;
    ok = GOB_GetHotSpot((GXObject *)player,0,0,&spotX,&spotY);
    if (ok != 0) {
        broken = M1_BreakTilesAt(player->gob_xpos + spotX,player->gob_ypos + spotY);
    }
    ok2 = GOB_GetHotSpot((GXObject *)player,3,0,&spotX,&spotY);
    if (ok2 != 0) {
        broken2 = M1_BreakTilesAt(player->gob_xpos + spotX,player->gob_ypos + spotY);
        broken |= broken2;
    }
    ok3 = GOB_GetHotSpot((GXObject *)player,3,1,&spotX,&spotY);
    if (ok3 != 0) {
        broken3 = M1_BreakTilesAt(player->gob_xpos + spotX,player->gob_ypos + spotY);
        broken |= broken3;
    }
    return broken;
}

/* 0x4219C0
   Y tile callback: a hit while falling sets bLandedOnTile; yVel = 0 unless a bounce is pending */
int PlayerHitFloorOrCeiling(GXPlayer *player)
{
    if (0 < player->gob_yVel) {
        bLandedOnTile = 1;
    }
    if (iBounceRequest == 0) {
        player->gob_yVel = 0;
    }
    return 1;
}

/* 0x421A00
   From a jump or fall: grabs a climbable wall Gex pushes into, or a climbable ceiling with up held ->
   AirToSideCrawl; 1 = grabbed */
int PlayerTryGrabWall(GXPlayer *player)
{
    int edgeX;
    E_TILE tileFlags;
    E_TILE EVar1;
    int dist;
    E_TILE tileFlagsRight;
    FrameInfo fi;

    /* Every probe point hit the wall and he presses towards it */
    if ((iWallHitPoints == iWallProbePoints) && (iBounceRequest == 0)) {
        if ((((0 < iWallHitXVel) && (abPadHeld.right != '\0')) || ((iWallHitXVel < 0 && (abPadHeld.left != '\0')))) && (edgeX = CLD_ComputeAngleEdges((GXObject *)player,&fi), edgeX != 0)) {
            if (iWallHitXVel < 0) {
                edgeX = fi.fi_left;
            }
            else {
                edgeX = fi.fi_right;
            }
            /* The wall must be climbable 56 px and 8 px above the feet */
            tileFlags = M1_GetSolidFlagsAt(pLevData,edgeX,player->gob_ypos + -0x380000);
            if ((tileFlags == (TIL_SOLID|TIL_CLIMB)) && (EVar1 = M1_GetSolidFlagsAt(pLevData,edgeX,player->gob_ypos + -0x80000), EVar1 == (TIL_SOLID|TIL_CLIMB))) {
                dist = -0x20000;
                if (iWallHitXVel < 0) {
                    dist = 0x20000;
                }
                dist = PlayerContourDistAt(pLevData,player,dist + edgeX,player->gob_ypos + -0x80000);
                if (((-0x12c0000 < dist) && (dist < 1)) && (-0x300001 < dist)) {
                    return 0;
                }
                dist = -0x20000;
                if (iWallHitXVel < 0) {
                    dist = 0x20000;
                }
                dist = PlayerContourDistAt(pLevData,player,dist + edgeX,player->gob_ypos + -0x380000);
                if (((dist < -0x12bffff) || (dist < 0)) || (0x300000 < dist)) {
                    player->gob_xpos = edgeX;
                    player->gob_checkXpos = edgeX;
                    InitPlayerAirToSideCrawl(player);
                    return 1;
                }
                return 0;
            }
        }
        return 0;
    }
    if (abPadHeld.up == '\0') {
        return 0;
    }
    if (0 < player->gob_yVel) {
        return 0;
    }
    edgeX = CLD_ComputeAngleEdges((GXObject *)player,&fi);
    if (edgeX == 0) {
        return 0;
    }
    /* Up held while rising: try to grab the ceiling */
    fi.fi_top = fi.fi_top + player->gob_yVel + -0x40000;
    EVar1 = M1_GetSolidFlagsAt(pLevData,player->gob_xpos,fi.fi_top);
    if (EVar1 != (TIL_SOLID|TIL_CLIMB)) {
        return 0;
    }
    player->gob_angle = (-(uint)((player->gob_flags & OB_FLIPX) == 0) & 0xff800000) + 0xc00000;
    /* Only one side can be climbed: move him away from the end */
    player->gob_checkYpos = fi.fi_top;
    EVar1 = M1_GetSolidFlagsAt(pLevData,player->gob_xpos + -0x180000,fi.fi_top);
    tileFlagsRight = M1_GetSolidFlagsAt(pLevData,player->gob_xpos + 0x180000,fi.fi_top);
    if (EVar1 == (TIL_SOLID|TIL_CLIMB)) {
        if (tileFlagsRight == (TIL_SOLID|TIL_CLIMB)) goto LAB_00421c98;
        edgeX = (player->gob_xpos - (player->gob_xpos - 0x80000U & 0x1f0000)) + -0x10000;
    }
    else {
        if (tileFlagsRight != (TIL_SOLID|TIL_CLIMB)) goto LAB_00421c98;
        edgeX = (player->gob_xpos - (player->gob_xpos + 0x80000U & 0x1f0000)) + 0x210000;
    }
    player->gob_xpos = edgeX;
LAB_00421c98:
    InitPlayerAirToSideCrawl(player);
    return 1;
}

/* 0x421CC0
   FLIRT false positive unknown_libname_1 inside game code
   TILES_CheckOneXPoint callback: sets bWallAhead
   [AUTO] */
int PlayerFlagWallAhead(void)
{
    bWallAhead = 1;
    return 0;
}

/* 0x421CD0
   Once a frame: moves Gex with pClimbObject (tile collision checked) */
void PlayerFollowClimbObject(GXPlayer *player)
{
    int objY;
    int objOldY;

    if ((pClimbObject != NULL) && (uTimer != uClimbObjectTick)) {
        uClimbObjectTick = uTimer;
        objOldY = pClimbObject->gob_yold;
        objY = pClimbObject->gob_ypos;
        player->gob_xpos += (pClimbObject->gob_xpos - pClimbObject->gob_xold);
        TILES_CheckXTileClid(pLevData,(GXObject *)player,NULL);
        player->gob_ypos += (objY - objOldY);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,NULL);
    }
}

/* 0x421D50
   Climbable object collision (side 0 left, 1 right, 2 bottom): with the matching direction held Gex sticks to
   it -> PlatAirToSideCrawl */
void PlayerGrabClimbObject(GXObject *plat, CollideInfo *clid, int side)
{
    int tooFarLeft;
    int x;
    int tooFarRight;
    char held;

    if (((auPlayerStateFlags[pPlayer->gob_state] & PSF_CAN_GRAB_CLIMB) == 0) || (bScriptNoCrawl != 0))
    {
sw_caseD_3d:
        return;
    }
    /* BUG: means the state of Gex, not of the platform (that has only states 0-2), so it never matches. Matters
       only for Gex state 0x50, the others may not grab anyway */
    switch(plat->gob_state) {
    case 0x3d:
    case 0x44:
    case 0x45:
    case 0x50:
    case 0x51:
    case 0x52:
        goto sw_caseD_3d;
    }
    if (side != 2) {
        held = abPadHeld.left;
        if (side == 1) {
            held = abPadHeld.right;
        }
        if (held == '\0') {
            return;
        }
        pClimbObject = plat;
        PlayerFollowClimbObject(pPlayer);
        if (side != 1) {
            pPlayer->gob_flags &= ~OB_FLIPX;
            x = (clid->cld_g).fi_right;
        }
        else {
            pPlayer->gob_flags |= OB_FLIPX;
            x = (clid->cld_g).fi_left;
        }
        pPlayer->gob_xpos = x;
        InitPlayerPlatAirToSideCrawl(pPlayer);
        return;
    }
    if (abPadHeld.up == '\0') {
        return;
    }
    pClimbObject = plat;
    PlayerFollowClimbObject(pPlayer);
    pPlayer->gob_angle = (-(uint)((pPlayer->gob_flags & OB_FLIPX) == 0) & 0xff800000) + 0xc00000;
    pPlayer->gob_ypos = (clid->cld_g).fi_bottom;
    x = pPlayer->gob_xpos;
    tooFarLeft = ((clid->cld_g).fi_left - x) + 0x180000;
    tooFarRight = (x - (clid->cld_g).fi_right) + 0x180000;
    if (0 < tooFarLeft) {
        if (0 < tooFarRight) goto LAB_00421e45;
        if (0 < tooFarLeft) {
            pPlayer->gob_xpos = tooFarLeft + x + 0x10000;
            goto LAB_00421e45;
        }
    }
    if (0 < tooFarRight) {
        pPlayer->gob_xpos = (x - tooFarRight) + -0x10000;
    }
LAB_00421e45:
    InitPlayerPlatAirToSideCrawl(pPlayer);
}

/* 0x421F10
   Empty; called when Gex touches a solid object above its top edge */
void PlayerTouchSolidTop(void)
{
}

/* 0x421F20
   Tile callback while crawling: records the blocked side in gob_leftEdge, gob_rightEdge, gob_topEdge or
   gob_bottomEdge for the crush test */
int PlayerRecordCrushSide(GXPlayer *player)
{
    uint sides;

    sides = *(uint *)((int)auCrushSides + (((player->gob_flags & OB_FLIPX) >> 0x1c) << 2 | (int)(player->gob_angle & 0xffe7ffffU) >> 0x13));
    if ((sides & 0x1000) != 0) {
        player->gob_leftEdge = player->gob_xpos;
    }
    if ((sides & 0x100) != 0) {
        player->gob_rightEdge = player->gob_xpos;
    }
    if ((sides & 0x10) != 0) {
        player->gob_topEdge = player->gob_ypos;
    }
    if ((sides & 1) != 0) {
        player->gob_bottomEdge = player->gob_ypos;
    }
    return 1;
}

/* 0x421F90
   While side-crawling: still on pClimbObject or the climbable tiles (3 probes); rides conveyors and suction; 0
   = fell off */
int PlayerCheckStillOnWall(GXPlayer *player)
{
    int topLeft;
    E_TILE tileFlags;
    E_TILE EVar1;
    int angle;
    int topEnd;
    int topRight;
    uint orient;
    FrameInfo fi;
    GXContour *contour;
    E_OB flags;

    /* On an object: 24 px of its side must be free above and below Gex */
    flags = player->gob_flags;
    if (pClimbObject != NULL) {
        angle = player->gob_angle;
        PlayerFollowClimbObject(player);
        topLeft = CLD_ComputeAngleEdges(pClimbObject,&fi);
        if (topLeft != 0) {
            topRight = 0;
            topLeft = 0;
            if (((fi.fi_frame)->gxfrm_left & 2U) != 0) {
                contour = (fi.fi_frame)->gxfrm_contour;
                topLeft = (contour->gxcon_data[0] - 1) * 0x10000 + contour->gxcon_yoffset;
                topEnd = (contour->gxcon_data[contour->gxcon_width] - 1) * 0x10000 + contour->gxcon_yoffset;
                topRight = topEnd;
                if (fi.fi_xflip != 0) {
                    topRight = topLeft;
                    topLeft = topEnd;
                }
            }
            switch((flags & OB_FLIPX) >> 0x1c | angle >> 0x15) {
            case 0:
            case 0xc:
                if (((fi.fi_top + topRight <= player->gob_ypos + -0x180000) && (player->gob_ypos + 0x180000 <= fi.fi_bottom)) && ((player->gob_xpos + -0x10000 <= fi.fi_right && (fi.fi_right <= player->gob_xpos + 0x10000)))) {
                    return 1;
                }
                break;
            case 2:
            case 0xe:
                if (((fi.fi_left <= player->gob_xpos + -0x180000) && (player->gob_xpos + 0x180000 <= fi.fi_right)) && ((player->gob_ypos + -0x10000 <= fi.fi_bottom && (fi.fi_bottom <= player->gob_ypos + 0x10000)))) {
                    return 1;
                }
                break;
            case 4:
            case 8:
                if ((((fi.fi_top + topLeft <= player->gob_ypos + -0x180000) && (player->gob_ypos + 0x180000 <= fi.fi_bottom)) && (player->gob_xpos + -0x10000 <= fi.fi_left)) && (fi.fi_left <= player->gob_xpos + 0x10000)) {
                    return 1;
                }
            }
        }
        return 0;
    }
    /* On tiles: at Gex and 24 px to both sides */
    orient = (flags & OB_FLIPX) >> 0x1c | player->gob_angle >> 0x15;
    tileFlags = M1_GetSolidFlagsAt(pLevData,player->gob_xpos,player->gob_ypos);
    if (aCrawlProbes[orient].flags != tileFlags) {
        return 0;
    }
    EVar1 = M1_GetSolidFlagsAt(pLevData,aCrawlProbes[orient].x + player->gob_xpos, aCrawlProbes[orient].y + player->gob_ypos);
    if (aCrawlProbes[orient].flags != EVar1) {
        return 0;
    }
    EVar1 = M1_GetSolidFlagsAt(pLevData,player->gob_xpos - aCrawlProbes[orient].x, player->gob_ypos - aCrawlProbes[orient].y);
    if (aCrawlProbes[orient].flags != EVar1) {
        return 0;
    }
    angle = M1_GetAttributeAt(pLevData,player->gob_xpos,player->gob_ypos);
    switch(angle) {
    case 0x2d:
        /* Crawling on a conveyor: 3 px per frame */
        player->gob_xpos = player->gob_xpos + -0x30000;
        TILES_CheckXTileClid(pLevData,(GXObject *)player,NULL);
        break;
    case 0x2e:
        player->gob_xpos += 0x30000;
        TILES_CheckXTileClid(pLevData,(GXObject *)player,NULL);
        break;
    case 0x4e:
        angle = player->gob_ypos + -0x30000;
        goto LAB_00422260;
    case 0x4f:
        angle = player->gob_ypos + 0x30000;
LAB_00422260:
        player->gob_ypos = angle;
        TILES_CheckYTileClid(pLevData,(GXObject *)player,NULL);
    }
    switch(orient) {
    case 0:
    case 4:
    case 8:
    case 0xc:
        PlayerApplySuctionY(player);
        TILES_CheckYTileClid(pLevData,(GXObject *)player,NULL);
        break;
    case 2:
    case 0xe:
        PlayerApplySuctionX(player);
        TILES_CheckXTileClid(pLevData,(GXObject *)player,NULL);
    }
    return 1;
}

/* 0x422360
   Starts the activation effect of an eaten power-up and freezes the game for it */
void PlayerStartPowerUpAnim(void)
{
    if (bPowerUpAnimPending != 0) {
        iFreezeTime++;
        nPowerUpAnimFreeze++;
        iPowerUpAnimStep = 0;
        bPowerUpAnimPending = 0;
        bPowerUpAnimRunning = 1;
    }
}

/* 0x422390
   Switches off every active power-up: speed, breath, super jump and invincibility.
   Called by PlayerTakeHit, PlayerKill and PlayerResetHealth. The breath type (iBreathPowerUp) and the
   Stored stack are kept, so a hit can restore a stored power-up afterwards. */
void PlayerClearActivePowerUps(GXPlayer *player)
{
    bSpeedPowerUp = 0;
    bBreathReady = 0;
    bNoFaceGrab = 0;
    bJumpPowerUp = 0;
    bInvincibilityPowerUp = 0;
    /* Snap Gex back to normal size */
    if ((player != NULL) && (bResetPlayerScale != 0)) {
        player->gob_xScale = 0x10000;
        player->gob_yScale = 0x10000;
    }
}

/* 0x4223D0
   Called by PlayerDisplay just before a new breath power-up (type 4, 5 or 6) replaces the current one.
   Pushes the current breath onto the 3-deep aiStoredPowerUp stack; the oldest entry ([2]) is lost.
   When Gex is hit, PlayerDoit pops aiStoredPowerUp[0] back into activation (bRestoreStoredPowerUp). */
void PlayerStorePowerUp(void)
{
    E_POWERUP current;

    current = iBreathPowerUp;
    /* Nothing to store without a breath power-up (-1) */
    if (PU_NONE < iBreathPowerUp) {
        /* Shift the stack down and put the current breath on top */
        aiStoredPowerUp[2] = aiStoredPowerUp[1];
        aiStoredPowerUp[1] = aiStoredPowerUp[0];
        iBreathPowerUp = PU_NONE;
        aiStoredPowerUp[0] = current;
    }
}

/* 0x422410
   Swallows pEatenObject: power-up objects (types 0x39-0x42, 0xea, 0x130) start the power-up animation with
   iActivatingPowerUp = type - 0x39 */
void PlayerSwallowEatenObject(void)
{
    E_OBJTYPE type;

    if (pEatenObject != NULL) {
        iPlayerSoundRequest = 0x6d;
        type = pEatenObject->gob_type;
        if (((((int)type < 0x39) || (0x42 < (int)type)) && (type != OBT_PU_HEALTH)) && (type != OBT_REZ_ARENA_TURRET)) {
            iScriptVar4 = 1;
            return;
        }
        bPowerUpAnimPending = 1;
        iActivatingPowerUp = pEatenObject->gob_type - OBT_PU_EXTRA_LIFE;
        GOB_RemoveAnyObject(pEatenObject);
    }
}

/* 0x422470
   Swallowed object: a power-up (types 57-66) starts its effect, type 304 gives a health point */
void PlayerEatObject(GXObject *obj)
{
    E_OBJTYPE type;

    if (pEatenObject != NULL) {
        DEBUG_PrintToDebugger("Error: Can't eat two objects at once\n");
        return;
    }
    type = obj->gob_type;
    if ((0x38 < (int)type) && ((int)type < 0x43)) {
        /* Types 57-66: power-up 0-9 */
        bPowerUpAnimPending = 1;
        iActivatingPowerUp = obj->gob_type - OBT_PU_EXTRA_LIFE;
        PlayerStartPowerUpAnim();
        pEatenObject = obj;
        return;
    }
    if (type == OBT_PU_HEALTH) {
        /* Type 304: one health point */
        GOB_MakeSound(obj,0x91,0x80,0x60);
        if (iHealthPoints < nPawContainers) {
            iHealthPoints++;
        }
        pEatenObject = obj;
    }
}

/* 0x422500
   Breath shot: velocity * aBreathSpeed[iBreathElement]/256; spat object: velocity * 8 */
void PlayerScaleProjectileSpeed(GXObject *proj)
{
    if (pMouthObject == NULL) {
        proj->gob_xVel = aBreathSpeed[iBreathElement] * (proj->gob_xVel >> 8);
        proj->gob_yVel = aBreathSpeed[iBreathElement] * (proj->gob_yVel >> 8);
        return;
    }
    proj->gob_xVel = (proj->gob_xVel & 0xffffff00U) << 3;
    proj->gob_yVel = (proj->gob_yVel & 0xffffff00U) << 3;
}

/* 0x422580
   Sets the velocity and angle of a breath shot or spat object for the current state (up, face wall angle, side
   crawl tables) */
void PlayerAimProjectile(GXPlayer *player, GXObject *proj)
{
    int direction;
    uint orient;
    uint orient90;
    int row90;
    int row;
    E_OB flags;

    GOB_SetObjectDisplayPriority(proj,player->gob_flags & OB_LAYER_MASK);
    GOB_PutObjectBehindObject(proj,(GXObject *)player);
    proj->gob_maxxVel = 0x7fffffff;
    proj->gob_maxyVel = 0x7fffffff;
    switch(player->gob_state) {
    case PS_JumpTongueLashUp:
    case PS_TongueUp:
        proj->gob_angle = 0x400000;
        proj->gob_xVel = 0;
        proj->gob_yVel = -0x10000;
        PlayerScaleProjectileSpeed(proj);
        return;
    default:
        proj->gob_angle = (player->gob_flags & OB_FLIPX) >> 8;
        flags = player->gob_flags;
        proj->gob_yVel = 0;
        proj->gob_xVel = (-(uint)((flags & OB_FLIPX) == 0) & 0xfffe0000) + 0x10000;
        PlayerScaleProjectileSpeed(proj);
        proj->gob_xVel += player->gob_xVel;
        if (proj == pMouthObject) {
            /* A spat object falls, a breath flies straight */
            proj->gob_yAccl = 0x14000;
            return;
        }
        break;
    case PS_FaceTongueLash:
        /* direction = (angle >> 22) * 8, byte offset of one of the entries of aFaceTongueAim */
        direction = (int)(player->gob_angle & 0xffc7ffffU) >> 0x13;
        proj->gob_angle = player->gob_angle + 0x400000U & 0xff0000;
        proj->gob_xVel = *(int *)((int)&aFaceTongueAim[0].xy_x + direction);
        proj->gob_yVel = *(int *)((int)&aFaceTongueAim[0].xy_y + direction);
        PlayerScaleProjectileSpeed(proj);
        return;
    case PS_SideTongueLash:
        orient = (player->gob_flags & OB_FLIPX) >> 0x1c | player->gob_angle >> 0x15;
        proj->gob_xVel = aSideTongueAim[orient].pra_xVel;
        proj->gob_yVel = aSideTongueAim[orient].pra_yVel;
        proj->gob_angle = aSideTongueAim[orient].pra_angle;
        PlayerScaleProjectileSpeed(proj);
        return;
    case PS_SideTongueLash90:
        orient90 = (player->gob_flags & OB_FLIPX) >> 0x1c | player->gob_angle >> 0x15;
        proj->gob_xVel = aSideTongue90Aim[orient90].pra_xVel;
        proj->gob_yVel = aSideTongue90Aim[orient90].pra_yVel;
        proj->gob_angle = aSideTongue90Aim[orient90].pra_angle;
        PlayerScaleProjectileSpeed(proj);
    }
}

/* 0x422790
   Breath button: fires the current breath (3 shots for element 1; element 3 is single use) or spits
   pMouthObject; once per state (gob_work2) */
void PlayerBreatheOrSpit(GXPlayer *player)
{
    int okSpit;
    int ok;
    GXObject *proj;
    uint angleHi;
    int quarter2;
    int *sinTable;
    int quarter1;
    int quarter4;
    int quarter3;
    uint quarter5;
    int yPart;
    int xPart;
    int newXVel;
    int ok2;
    uint sign2;
    uint sign1;
    uint sign4;
    uint *sinEntry;
    int *sinTable2;
    uint sign3;
    int sinAddr;
    uint oldAngle;
    int negCosOld;
    uint newAngle;
    uint newAngle8;
    int newYVel;
    int spotY;
    int spotX;
    int nShots;
    int negSinNew;
    uint angle;
    uint sinOld;
    uint negSinOld;
    uint oldAngle90;
    uint newAngle90;
    uint cosNew;
    uint cosOld;
    uint sinNew;
    int negCosNew;

    if (bMouthFull == 0) {
        if (((bInBonusLev == 0) && (bBreathReady != 0)) && (ok = GOB_GetHotSpot((GXObject *)player,3,0,&spotX,&spotY), ok != 0)) {
            if (player->gob_work2 == 0) {
                /* Electric breath: 3 shots */
                for (nShots = (-(uint)(iBreathElement == 1) & 2) + 1; nShots != 0; nShots--) {
                    proj = GOB_AddObject(aBreathObjectType[iBreathElement],player->gob_xpos + spotX, player->gob_ypos + spotY,pPlayerObjectLoadData);
                    if (proj != NULL) {
                        GOB_MakeSound((GXObject *)player,aBreathSound[iBreathElement],0x80,0x60);
                        PlayerAimProjectile(player,proj);
                        if (iBreathElement == 1) {
                            /* Each of them in another direction */
                            iBreathSpread++;
                            if (2 < iBreathSpread) {
                                iBreathSpread = 0;
                            }
                            angle = proj->gob_angle;
                            newAngle = angle - aBreathSpread[iBreathSpread] & 0xff0000;
                            angleHi = angle & 0xffff0000;
                            proj->gob_angle = newAngle;
                            oldAngle = (int)angle >> 0x10;
                            if ((int)angleHi < 0) {
                                if ((int)angleHi < -0x1000000) {
                                    sign1 = (int)-oldAngle >> 0x1f;
                                    quarter1 = ((-oldAngle ^ sign1) - sign1 & 0xff ^ sign1) - sign1;
                                    if (quarter1 < 0x81) {
                                        if (quarter1 < 0x41) {
                                            negSinOld = aiSinQuarter[quarter1];
                                        }
                                        else {
                                            negSinOld = aiSinQuarter[128 - quarter1];
                                        }
                                    }
                                    else if (quarter1 + -0x80 < 0x41) {
                                        negSinOld = -aiSinQuarter[quarter1 - 128];
                                    }
                                    else {
                                        negSinOld = -aiSinQuarter[256 - quarter1];
                                    }
                                }
                                else if ((int)angleHi < -0x800000) {
                                    if ((int)(-0x80 - oldAngle) < 0x41) {
                                        negSinOld = -aiSinQuarter[-128 - oldAngle];
                                    }
                                    else {
                                        negSinOld = -aiSinQuarter[oldAngle + 256];
                                    }
                                }
                                else {
                                    if (-0x400001 < (int)angleHi) {
                                        sinTable = aiSinQuarter;
                                        goto LAB_00422b55;
                                    }
                                    negSinOld = aiSinQuarter[oldAngle + 128];
                                }
LAB_00422b60:
                                /* From here: turn the speed by the change of angle, with inline sine and cosine
                                   tables */
                                sinOld = -negSinOld;
                            }
                            else if ((int)angleHi < 0x1000001) {
                                if (0x800000 < (int)angleHi) {
                                    if ((int)(oldAngle - 0x80) < 0x41) {
                                        negSinOld = aiSinQuarter[oldAngle - 128];
                                    }
                                    else {
                                        sinTable = (aiSinQuarter + 256);
LAB_00422b55:
                                        negSinOld = sinTable[-oldAngle];
                                    }
                                    goto LAB_00422b60;
                                }
                                if ((int)angleHi < 0x400001) {
                                    sinOld = aiSinQuarter[oldAngle];
                                }
                                else {
                                    sinOld = aiSinQuarter[128 - oldAngle];
                                }
                            }
                            else {
                                sign2 = (int)angle >> 0x1f;
                                quarter2 = ((oldAngle ^ sign2) - sign2 & 0xff ^ sign2) - sign2;
                                if (0x80 < quarter2) {
                                    if (quarter2 + -0x80 < 0x41) {
                                        negSinOld = aiSinQuarter[quarter2 - 128];
                                    }
                                    else {
                                        negSinOld = aiSinQuarter[256 - quarter2];
                                    }
                                    goto LAB_00422b60;
                                }
                                if (quarter2 < 0x41) {
                                    sinOld = aiSinQuarter[quarter2];
                                }
                                else {
                                    sinOld = aiSinQuarter[128 - quarter2];
                                }
                            }
                            newAngle8 = (int)newAngle >> 0x10;
                            if (newAngle < 0x1000001) {
                                if (0x800000 < newAngle) {
                                    if ((int)(newAngle8 - 0x80) < 0x41) {
                                        negSinNew = aiSinQuarter[newAngle8 - 128];
                                    }
                                    else {
                                        negSinNew = aiSinQuarter[256 - newAngle8];
                                    }
                                    goto LAB_00422ced;
                                }
                                if (newAngle < 0x400001) {
                                    sinNew = aiSinQuarter[newAngle8];
                                }
                                else {
                                    sinNew = aiSinQuarter[128 - newAngle8];
                                }
                            }
                            else if (newAngle8 < 0x81) {
                                if (newAngle8 < 0x41) {
                                    sinNew = aiSinQuarter[newAngle8];
                                }
                                else {
                                    sinNew = aiSinQuarter[128 - newAngle8];
                                }
                            }
                            else {
                                if ((int)(newAngle8 - 0x80) < 0x41) {
                                    negSinNew = aiSinQuarter[newAngle8 - 128];
                                }
                                else {
                                    negSinNew = aiSinQuarter[256 - newAngle8];
                                }
LAB_00422ced:
                                sinNew = -negSinNew;
                            }
                            oldAngle90 = oldAngle + 0x40;
                            if ((int)oldAngle90 < 0) {
                                if ((int)oldAngle90 < -0x100) {
                                    sign3 = (int)(-oldAngle - 0x40) >> 0x1f;
                                    quarter3 = ((-oldAngle - 0x40 ^ sign3) - sign3 & 0xff ^ sign3) - sign3;
                                    if (quarter3 < 0x81) {
                                        if (0x40 < quarter3) {
                                            sinEntry = (aiSinQuarter + 128) + -quarter3;
                                            goto LAB_00422e46;
                                        }
                                        negCosOld = aiSinQuarter[quarter3];
                                    }
                                    else if (quarter3 + -0x80 < 0x41) {
                                        negCosOld = -aiSinQuarter[quarter3 - 128];
                                    }
                                    else {
                                        negCosOld = -aiSinQuarter[256 - quarter3];
                                    }
                                }
                                else if ((int)oldAngle90 < -0x80) {
                                    if ((int)(-0xc0 - oldAngle) < 0x41) {
                                        /* Not text: 0x45a2c8 = aiSinQuarter - 192 entries */
                                        negCosOld = -aiSinQuarter[-192 - oldAngle];
                                    }
                                    else {
                                        /* Not text: 0x45aac8 = aiSinQuarter + 320 entries */
                                        negCosOld = -aiSinQuarter[oldAngle + 320];
                                    }
                                }
                                else {
                                    if (-0x41 < (int)oldAngle90) {
                                        sinTable2 = (aiSinQuarter - 64);
                                        goto LAB_00422e41;
                                    }
                                    negCosOld = aiSinQuarter[oldAngle + 192];
                                }
LAB_00422e48:
                                cosOld = -(int)negCosOld;
                            }
                            else if ((int)oldAngle90 < 0x101) {
                                if (0x80 < (int)oldAngle90) {
                                    if (0x40 < (int)(oldAngle - 0x40)) {
                                        sinTable2 = (int *)(aiSinQuarter + 192);
LAB_00422e41:
                                        sinEntry = (uint *)((int)sinTable2 + oldAngle * -4);
                                        goto LAB_00422e46;
                                    }
                                    negCosOld = aiSinQuarter[oldAngle - 64];
                                    goto LAB_00422e48;
                                }
                                if ((int)oldAngle90 < 0x41) {
                                    cosOld = aiSinQuarter[oldAngle + 0x40];
                                }
                                else {
                                    cosOld = aiSinQuarter[0x40 - oldAngle];
                                }
                            }
                            else {
                                sign4 = (int)oldAngle90 >> 0x1f;
                                quarter4 = ((oldAngle90 ^ sign4) - sign4 & 0xff ^ sign4) - sign4;
                                if (0x80 < quarter4) {
                                    if (quarter4 + -0x80 < 0x41) {
                                        negCosOld = aiSinQuarter[quarter4 - 128];
                                    }
                                    else {
                                        sinEntry = (uint *)((aiSinQuarter + 256) + -quarter4);
LAB_00422e46:
                                        negCosOld = *sinEntry;
                                    }
                                    goto LAB_00422e48;
                                }
                                if (quarter4 < 0x41) {
                                    cosOld = aiSinQuarter[quarter4];
                                }
                                else {
                                    cosOld = aiSinQuarter[128 - quarter4];
                                }
                            }
                            newAngle90 = newAngle8 + 0x40;
                            if (newAngle90 < 0x101) {
                                if (0x80 < newAngle90) {
                                    if (0x40 < (int)(newAngle8 - 0x40)) {
                                        sinAddr = (int)((aiSinQuarter + 192) + -newAngle8);
                                        goto LAB_00422fa1;
                                    }
                                    negCosNew = aiSinQuarter[newAngle8 - 64];
                                    goto LAB_00422fa3;
                                }
                                if (newAngle90 < 0x41) {
                                    cosNew = aiSinQuarter[newAngle8 + 0x40];
                                }
                                else {
                                    cosNew = aiSinQuarter[0x40 - newAngle8];
                                }
                            }
                            else {
                                quarter5 = newAngle90 & 0xff;
                                if (quarter5 < 0x81) {
                                    if (quarter5 < 0x41) {
                                        cosNew = aiSinQuarter[quarter5];
                                    }
                                    else {
                                        cosNew = aiSinQuarter[128 - quarter5];
                                    }
                                }
                                else {
                                    if ((int)(quarter5 - 0x80) < 0x41) {
                                        negCosNew = aiSinQuarter[quarter5 - 128];
                                    }
                                    else {
                                        sinAddr = (int)((aiSinQuarter + 256) + -quarter5);
LAB_00422fa1:
                                        negCosNew = *(int *)sinAddr;
                                    }
LAB_00422fa3:
                                    cosNew = -(int)negCosNew;
                                }
                            }
                            if (sinOld == 0) {
                                newYVel = UTL_FixMul(sinNew,proj->gob_xVel);
                            }
                            else if (sinOld == 0x10000) {
                                newYVel = UTL_FixMul(sinNew,proj->gob_yVel);
                            }
                            else {
                                /* yVel * sin(new) / sin(old) */
                                if (sinOld == 0xffff0000) {
                                    newYVel = UTL_FixMul(sinNew,-proj->gob_yVel);
                                }
                                else {
                                    yPart = UTL_FixMul(sinNew,proj->gob_yVel);
                                    newYVel = (yPart << 8) / ((int)sinOld >> 8);
                                }
                            }
                            if (cosOld == 0) {
                                newXVel = UTL_FixMul(cosNew,proj->gob_yVel);
                            }
                            else if (cosOld == 0x10000) {
                                newXVel = UTL_FixMul(cosNew,proj->gob_xVel);
                            }
                            else {
                                /* xVel * cos(new) / cos(old) */
                                if (cosOld == 0xffff0000) {
                                    newXVel = UTL_FixMul(cosNew,-proj->gob_xVel);
                                }
                                else {
                                    xPart = UTL_FixMul(cosNew,proj->gob_xVel);
                                    newXVel = (xPart << 8) / ((int)cosOld >> 8);
                                }
                            }
                            if (sinOld == 0xffff0000) {
                                newXVel = -newXVel;
                            }
                            if (cosOld == 0xffff0000) {
                                newYVel = -newYVel;
                            }
                            proj->gob_xVel = newXVel;
                            proj->gob_yVel = newYVel;
                        }
                        if (iBreathElement == 3) {
                            /* The fourth breath works only once */
                            bBreathReady = 0;
                            iBreathPowerUp = PU_NONE;
                        }
                    }
                }
            }
            player->gob_work2++;
        }
    }
    else {
        /* Mouth full: spit the object, give it its functions back */
        if ((pMouthObject != NULL) && (okSpit = GOB_GetHotSpot((GXObject *)player,3,0,&spotX,&spotY), okSpit != 0)) {
            pMouthObject->gob_xpos = player->gob_xpos + spotX;
            pMouthObject->gob_ypos = player->gob_ypos + spotY;
            PlayerAimProjectile(player,pMouthObject);
            pMouthObject->gob_doitFunc = (ObjectFunc *)pMouthObject->gob_sWork0;
            pMouthObject->gob_drawFunc = (ObjectFunc *)pMouthObject->gob_sWork1;
            pMouthObject->gob_clidFunc = (ObjectClidFunc *)pMouthObject->gob_sWork2;
            pMouthObject->gob_flags = pMouthObject->gob_sWork3;
            CLD_AddObjectCollision (pMouthObject,pMouthObject->gob_ClidPriority, (pMouthObject->gob_flags & OB_CLDTYPE_MASK) >> 8, (checkClidFunc *)pMouthObject->gob_pCheckClidFunc);
            pMouthObject->gob_flags2 |= OB2_EVENT_SPIT;
            pMouthObject = NULL;
            GOB_MakeSound((GXObject *)player,0x6e,0x80,0x60);
        }
    }
    ok2 = GOB_GetHotSpot((GXObject *)player,3,0,&spotX,&spotY);
    if ((ok2 != 0) && (player->gob_work2 == 0)) {
        /* Nothing to breathe: only the sound of the tongue */
        iPlayerSoundRequest = 0x6c;
        player->gob_work2++;
    }
}

/* 0x423120
   bMouthFull = 0 */
void PlayerClearMouthFull(void)
{
    bMouthFull = 0;
}

/* 0x423130
   Keeps pEatenObject on hotspot 1 (tongue tip) */
void PlayerHoldEatenObject(GXPlayer *player)
{
    int ok;
    int spotX;
    int spotY;

    if (pEatenObject != NULL) {
        ok = GOB_GetHotSpot((GXObject *)player,1,0,&spotX,&spotY);
        if (ok != 0) {
            pEatenObject->gob_xpos = player->gob_xpos + spotX;
            pEatenObject->gob_ypos = player->gob_ypos + spotY;
        }
    }
}

/* 0x423190
   Tail pressed (not tongue) -> JumpTailWhack */
int PlayerCheckAirTail(GXPlayer *player)
{
    if ((abPadPressed.tail == '\0') || (abPadPressed.tongue != '\0')) {
        return 0;
    }
    InitPlayerJumpTailWhack(player);
    return 1;
}

/* 0x4231C0
   Tongue pressed (not tail) -> JumpTongueLashUp with up held, else JumpTongueLash */
int PlayerCheckAirTongue(GXPlayer *player)
{
    if ((abPadPressed.tongue == '\0') || (abPadPressed.tail != '\0')) {
        return 0;
    }
    if (abPadHeld.up == '\0') {
        InitPlayerJumpTongueLash(player);
        return 1;
    }
    InitPlayerJumpTongueLashUp(player);
    return 1;
}

/* 0x423200
   Like PlayerScanFaceTiles for a solid object Gex touches */
void PlayerScanFaceObject(GXPlayer *player, GXObject *obj)
{
    int ok;
    int left;
    int right;
    int x;
    int row;
    int column;
    int y;
    int bottomOffset;
    FrameInfo box;
    int bottom;
    int topOffset;
    int playerX;

    ok = CLD_ComputeAngleEdges(obj,&box);
    if (ok != 0) {
        playerX = player->gob_xpos;
        if ((player->gob_angle + 0x200000U & 0x400000) == 0) {
            left = playerX + -0x100000;
            right = playerX + 0x100000;
            /* Upright: 32 x 48 pixels, sideways: 48 x 32 */
            topOffset = player->gob_ypos + -0x180000;
            bottomOffset = player->gob_ypos + 0x180000;
        }
        else {
            left = playerX + -0x180000;
            right = playerX + 0x180000;
            topOffset = player->gob_ypos + -0x100000;
            bottomOffset = player->gob_ypos + 0x100000;
        }
        /* Top and bottom edge, a sample every 16 pixels */
        column = 0;
        y = aiPlayerStateYOffset[player->gob_state] + -0x200000 + topOffset;
        bottom = aiPlayerStateYOffset[player->gob_state] + -0x200000 + bottomOffset;
        x = left;
        while (true) {
            if ((box.fi_left <= x) && (x <= box.fi_right)) {
                if ((box.fi_top <= y) && (y <= box.fi_bottom)) {
                    abFaceTop[column] = 1;
                }
                if ((box.fi_top <= bottom) && (bottom <= box.fi_bottom)) {
                    abFaceBottom[column] = 1;
                }
            }
            if (x == right) break;
            column++;
            x += 0x100000;
            if (right < x) {
                x = right;
            }
        }
        /* Left and right edge */
        row = 0;
        while (true) {
            if ((box.fi_top <= y) && (y <= box.fi_bottom)) {
                if ((box.fi_left <= left) && (left <= box.fi_right)) {
                    abFaceLeft[row] = 1;
                }
                if ((box.fi_left <= right) && (right <= box.fi_right)) {
                    abFaceRight[row] = 1;
                }
            }
            if (y == bottom) break;
            row++;
            y += 0x100000;
            if (bottom < y) {
                y = bottom;
            }
        }
    }
}

/* 0x423350
   Samples the face-climbable bits (attribute flags 16-19, one per 16 px quarter) along the four edges of Gex */
void PlayerScanFaceTiles(GXPlayer *player)
{
    int bottomOffset;
    M1Block *topBlock;
    int topHeight;
    M1Block *bottomBlock;
    int bottomHeight;
    M1Block *leftBlock;
    int leftHeight;
    M1Block *rightBlock;
    int rightHeight;
    int row;
    uint yTop;
    uint x;
    uint leftBits;
    uint rightBits;
    uint topBits;
    uint bottomBits;
    uint right;
    uint left;
    int column;
    int playerX;
    int topOffset;
    RM_Map *map2;
    RM_Map *map;
    uint bottom;

    playerX = player->gob_xpos;
    if ((player->gob_angle + 0x200000U & 0x400000) == 0) {
        left = playerX - 0x100000;
        right = playerX + 0x100000;
        /* Upright: 32 x 48 pixels, sideways: 48 x 32 */
        topOffset = player->gob_ypos + -0x180000;
        bottomOffset = player->gob_ypos + 0x180000;
    }
    else {
        left = playerX - 0x180000;
        right = playerX + 0x180000;
        topOffset = player->gob_ypos + -0x100000;
        bottomOffset = player->gob_ypos + 0x100000;
    }
    /* Top and bottom edge, a sample every 16 pixels */
    column = 0;
    yTop = aiPlayerStateYOffset[player->gob_state] + -0x200000 + topOffset;
    bottom = aiPlayerStateYOffset[player->gob_state] + -0x200000 + bottomOffset;
    x = left;
    while (true) {
        if ((-1 < (int)x) && (map = pLevData->lvl_map, (int)x < map->rmp_width)) {
            if ((-1 < (int)yTop) && ((int)yTop < map->rmp_height)) {
                topBlock = RM_GetBlockAt(map,pLevData->lvl_blocks,x,yTop);
                if ((topBlock != NULL) && (topBlock->blk_attributeID < 0x7e)) {
                    topBits = (aTileAttributes[topBlock->blk_attributeID].til_flags & (TIL_FACE_TL|TIL_FACE_TR|TIL_FACE_BL|TIL_FACE_BR)) >> 0x10;
                    if (topBlock->blk_contourID != 0) {
                        topHeight = M1_GetContourHeight(pLevData,(uint)topBlock->blk_contourID,x);
                        if ((topHeight != 0) && (topHeight + -0x10000 <= (int)(yTop & 0x1f0000))) {
                            /* The solid part of the tile does not count */
                            topBits = 0;
                        }
                    }
                    if ((topBits & 1 << ((x & 0x100000) == 0 | -((yTop & 0x100000) == 0) & 2U)) != 0) {
                        abFaceTop[column] = 1;
                    }
                }
            }
            if (-1 < (int)bottom) {
                if ((int)bottom < pLevData->lvl_map->rmp_height) {
                    bottomBlock = RM_GetBlockAt(pLevData->lvl_map,pLevData->lvl_blocks,x,bottom);
                    if ((bottomBlock != NULL) && (bottomBlock->blk_attributeID < 0x7e)) {
                        bottomBits = (aTileAttributes[bottomBlock->blk_attributeID].til_flags & (TIL_FACE_TL|TIL_FACE_TR|TIL_FACE_BL|TIL_FACE_BR)) >> 0x10;
                        if (bottomBlock->blk_contourID != 0) {
                            bottomHeight = M1_GetContourHeight(pLevData,(uint)bottomBlock->blk_contourID,x);
                            if ((bottomHeight != 0) && (bottomHeight + -0x10000 <= (int)(bottom & 0x1f0000))) {
                                bottomBits = 0;
                            }
                        }
                        if ((bottomBits & 1 << ((x & 0x100000) == 0 | -((bottom & 0x100000) == 0) & 2U)) != 0) {
                            abFaceBottom[column] = 1;
                        }
                    }
                }
            }
        }
        if (x == right) break;
        x += 0x100000;
        column++;
        if ((int)right < (int)x) {
            x = right;
        }
    }
    /* Left and right edge */
    row = 0;
    while (true) {
        if ((-1 < (int)yTop) && (map2 = pLevData->lvl_map, (int)yTop < map2->rmp_height)) {
            if ((-1 < (int)left) && ((int)left < map2->rmp_width)) {
                leftBlock = RM_GetBlockAt(map2,pLevData->lvl_blocks,left,yTop);
                if ((leftBlock != NULL) && (leftBlock->blk_attributeID < 0x7e)) {
                    leftBits = (aTileAttributes[leftBlock->blk_attributeID].til_flags & (TIL_FACE_TL|TIL_FACE_TR|TIL_FACE_BL|TIL_FACE_BR)) >> 0x10;
                    if (leftBlock->blk_contourID != 0) {
                        leftHeight = M1_GetContourHeight(pLevData,(uint)leftBlock->blk_contourID,left);
                        if ((leftHeight != 0) && (leftHeight + -0x10000 <= (int)(yTop & 0x1f0000))) {
                            leftBits = 0;
                        }
                    }
                    if ((leftBits & 1 << ((left & 0x100000) == 0 | -((yTop & 0x100000) == 0) & 2U)) != 0) {
                        abFaceLeft[row] = 1;
                    }
                }
            }
            if (-1 < (int)right) {
                if ((int)right < pLevData->lvl_map->rmp_width) {
                    rightBlock = RM_GetBlockAt(pLevData->lvl_map,pLevData->lvl_blocks,right,yTop);
                    if ((rightBlock != NULL) && (rightBlock->blk_attributeID < 0x7e)) {
                        rightBits = (aTileAttributes[rightBlock->blk_attributeID].til_flags & (TIL_FACE_TL|TIL_FACE_TR|TIL_FACE_BL|TIL_FACE_BR)) >> 0x10;
                        if (rightBlock->blk_contourID != 0) {
                            rightHeight = M1_GetContourHeight(pLevData,(uint)rightBlock->blk_contourID,right);
                            if ((rightHeight != 0) && (rightHeight + -0x10000 <= (int)(yTop & 0x1f0000))) {
                                rightBits = 0;
                            }
                        }
                        if ((1 << (-((yTop & 0x100000) == 0) & 2U | (right & 0x100000) == 0) & rightBits) != 0)
                        {
                            abFaceRight[row] = 1;
                        }
                    }
                }
            }
        }
        if (yTop == bottom) break;
        row++;
        yTop += 0x100000;
        if ((int)bottom < (int)yTop) {
            yTop = bottom;
        }
    }
}

/* 0x423760
   Clears abFaceTop/Bottom/Left/Right */
void PlayerClearFaceScan(void)
{
    abFaceRight[0] = 0;
    abFaceRight[1] = 0;
    abFaceRight[2] = 0;
    abFaceRight[3] = 0;
    abFaceLeft[0] = 0;
    abFaceLeft[1] = 0;
    abFaceLeft[2] = 0;
    abFaceLeft[3] = 0;
    abFaceBottom[0] = 0;
    abFaceBottom[1] = 0;
    abFaceBottom[2] = 0;
    abFaceBottom[3] = 0;
    abFaceTop[0] = 0;
    abFaceTop[1] = 0;
    abFaceTop[2] = 0;
    abFaceTop[3] = 0;
}

/* 0x423780
   Fresh face scan of tiles and both solid contacts */
void PlayerScanFaceWall(GXPlayer *player)
{
    PlayerClearFaceScan();
    PlayerScanFaceTiles(player);
    if (pSolidContact0 != NULL) {
        PlayerScanFaceObject(player,pSolidContact0);
    }
    if (pSolidContact1 != NULL) {
        PlayerScanFaceObject(player,pSolidContact1);
    }
}

/* 0x4237C0
   Number of face-climbable samples found */
int PlayerCountFaceScan(void)
{
    int count;
    int i;
    int next;

    count = 0;
    i = 0;
    do {
        next = i + 1;
        count = count + (uint)abFaceRight[i] + (uint)abFaceBottom[i] + (uint)abFaceLeft[i] + (uint)abFaceTop[i];
        i = next;
    } while (next < 4);
    return count;
}

/* 0x423800
   Once a frame: on a face wall that is a moving solid object (more coverage than tiles), moves Gex with it */
void PlayerFollowFacePlatform(GXPlayer *player)
{
    int nTiles;
    GXObject *plat;
    int nContact0;
    int nContact1;
    int platY;
    int platOldY;
    GXObject *contact0;
    GXObject *contact1;

    contact0 = pSolidContact0;
    contact1 = pSolidContact1;
    nContact0 = 0;
    nContact1 = 0;
    /* Once per tick */
    if (((pSolidContact0 != NULL) || (pSolidContact1 != NULL)) && (uTimer != uFacePlatformTimer)) {
        uFacePlatformTimer = uTimer;
        if (pSolidContact0 != NULL) {
            PlayerClearFaceScan();
            PlayerScanFaceObject(player,contact0);
            /* How much of him is on each object and on the tiles */
            nContact0 = PlayerCountFaceScan();
        }
        if (contact1 != NULL) {
            PlayerClearFaceScan();
            PlayerScanFaceObject(player,contact1);
            nContact1 = PlayerCountFaceScan();
        }
        PlayerClearFaceScan();
        PlayerScanFaceTiles(player);
        nTiles = PlayerCountFaceScan();
        plat = contact0;
        if (((contact0 != NULL) && (contact1 != NULL)) && (plat = contact1, nContact1 < nContact0)) {
            plat = contact0;
        }
        /* BUG (tested): compares the tiles with the first object only, also when the second one was chosen */
        if (nContact0 < nTiles) {
            plat = NULL;
        }
        if (plat != NULL) {
            platY = plat->gob_ypos;
            platOldY = plat->gob_yold;
            /* Move with the object he is on most */
            player->gob_xpos += (plat->gob_xpos - plat->gob_xold);
            TILES_CheckXTileClid(pLevData,(GXObject *)player,NULL);
            player->gob_ypos += (platY - platOldY);
            TILES_CheckYTileClid(pLevData,(GXObject *)player,NULL);
        }
    }
}

/* 0x423910
   Scan, then all left-edge samples are climbable */
int PlayerFaceLeftCovered(GXPlayer *player)
{
    int i;
    uint extra;

    PlayerScanFaceWall(player);
    extra = (uint)((player->gob_angle + 0x200000U & 0x400000) == 0);
    i = 0;
    if (extra != 0xfffffffd) {
        do {
            if (abFaceLeft[i] == 0) {
                return 0;
            }
            i++;
        } while (i < (int)(extra + 3));
    }
    return 1;
}

/* 0x423960
   Scan, then all right-edge samples are climbable */
int PlayerFaceRightCovered(GXPlayer *player)
{
    int i;
    uint extra;

    PlayerScanFaceWall(player);
    extra = (uint)((player->gob_angle + 0x200000U & 0x400000) == 0);
    i = 0;
    if (extra != 0xfffffffd) {
        do {
            if (abFaceRight[i] == 0) {
                return 0;
            }
            i++;
        } while (i < (int)(extra + 3));
    }
    return 1;
}

/* 0x4239B0
   Scan, then all top-edge samples are climbable */
int PlayerFaceTopCovered(GXPlayer *player)
{
    int nSamples;
    int i;

    PlayerScanFaceWall(player);
    i = 0;
    nSamples = 4 - (uint)((player->gob_angle + 0x200000U & 0x400000) == 0);
    if (0 < nSamples) {
        do {
            if (abFaceTop[i] == 0) {
                return 0;
            }
            i++;
        } while (i < nSamples);
    }
    return 1;
}

/* 0x423A00
   Scan, then all bottom-edge samples are climbable */
int PlayerFaceBottomCovered(GXPlayer *player)
{
    int nSamples;
    int i;

    PlayerScanFaceWall(player);
    i = 0;
    nSamples = 4 - (uint)((player->gob_angle + 0x200000U & 0x400000) == 0);
    if (0 < nSamples) {
        do {
            if (abFaceBottom[i] == 0) {
                return 0;
            }
            i++;
        } while (i < nSamples);
    }
    return 1;
}

/* 0x423A50
   All four edges of Gex are on face-climbable surface */
int PlayerOnFaceWall(GXPlayer *player)
{
    int left;
    int right;
    int top;
    int bottom;

    left = PlayerFaceLeftCovered(player);
    if (left != 0) {
        right = PlayerFaceRightCovered(player);
        if (right != 0) {
            top = PlayerFaceTopCovered(player);
            if (top != 0) {
                bottom = PlayerFaceBottomCovered(player);
                if (bottom != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* 0x423AA0
   PlayerOnFaceWall */
int PlayerCanGrabFaceWall(GXPlayer *player)
{
    int ok;

    ok = PlayerOnFaceWall(player);
    return ok;
}

/* 0x423AB0
   Up held without jump over a face wall -> AirToFaceCrawl; 1 = grabbed */
int PlayerTryGrabFaceWall(GXPlayer *player)
{
    int ok;

    player->gob_checkXpos = player->gob_xpos;
    player->gob_checkYpos = player->gob_ypos;
    if ((abPadHeld.up != '\0') && (abPadHeld.jump == '\0')) {
        ok = PlayerCanGrabFaceWall(player);
        if (ok != 0) {
            InitPlayerAirToFaceCrawl(player);
            return 1;
        }
    }
    return 0;
}

/* 0x423B00
   In the air: grab a face wall (unless bNoFaceGrab), tail whack or tongue; 1 = state changed
   bNoFaceGrab = 1 works (tested), but no code sets it */
int PlayerCheckAirActions(GXPlayer *player)
{
    int grabbed;
    int tail;
    int tongue;

    if ((bNoFaceGrab == 0) && (grabbed = PlayerTryGrabFaceWall(player), grabbed != 0)) {
        return 1;
    }
    tail = PlayerCheckAirTail(player);
    if ((tail == 0) && (tongue = PlayerCheckAirTongue(player), tongue == 0)) {
        return 0;
    }
    return 1;
}

/* 0x423B40
   With bBouncePowerUp (power-up 7): down in the air -> BounceFall */
int PlayerCheckBounceDive(GXPlayer *player)
{
    if ((((bBouncePowerUp == 0) || (abPadHeld.down == '\0')) || (abPadPressed.tongue != '\0')) || (abPadPressed.tail != '\0')) {
        return 0;
    }
    InitPlayerBounceFall(player);
    return 1;
}

/* 0x423B80
   Turns gob_angle back to 0 by up to 0x200000 a frame (GOB_KeepOutOfTiles) and eases the scale to 1.0 while
   bResetPlayerScale */
void PlayerEaseUpright(GXPlayer *player)
{
    int step;
    int newX;
    int newYUp;
    int newYDown;
    uint turn;
    int yScale;
    uint angle;
    int xScale;

    angle = player->gob_angle;
    if (angle != 0) {
        /* Shorter way round, up to 32 of 256 steps per tick */
        turn = -angle;
        step = (turn ^ (int)turn >> 0x1f) - ((int)turn >> 0x1f);
        if (0x800000 < step) {
            turn = angle;
        }
        if (0x1fffff < step) {
            step = 0x200000;
        }
        if ((int)turn < 1) {
            player->gob_angle = angle - step;
        }
        else {
            player->gob_angle = step + angle;
        }
        player->gob_angle &= 0xff0000;
        GOB_KeepOutOfTiles((GXObject *)player);
    }
    if (bResetPlayerScale == 0) {
        return;
    }
    /* Back to normal size, 1/8 per tick */
    xScale = player->gob_xScale;
    if (xScale < 0x10000) {
        newX = xScale + 0x2000;
        player->gob_xScale = newX;
        if (0xffff < newX) {
LAB_00423c22:
            newX = 0x10000;
        }
    }
    else {
        if (xScale < 0x10001) goto LAB_00423c2d;
        newX = xScale + -0x2000;
        player->gob_xScale = newX;
        if (newX < 0x10001) goto LAB_00423c22;
    }
    player->gob_xScale = newX;
LAB_00423c2d:
    yScale = player->gob_yScale;
    if (yScale < 0x10000) {
        newYUp = yScale + 0x2000;
        player->gob_yScale = newYUp;
        if (newYUp < 0x10001) {
            newYUp = 0x10000;
        }
        /* BUG (tested): the test is the wrong way round, a small y scale jumps to 1.0 in one tick (x grows by
           1/8) */
        player->gob_yScale = newYUp;
        return;
    }
    if (0x10000 < yScale) {
        newYDown = yScale + -0x2000;
        player->gob_yScale = newYDown;
        if (newYDown < 0x10001) {
            newYDown = 0x10000;
        }
        player->gob_yScale = newYDown;
    }
}

/* 0x423C80
   Gob_angle = 0; scale 1.0 while bResetPlayerScale */
void PlayerResetAngleAndScale(GXPlayer *player)
{
    player->gob_angle = 0;
    if (bResetPlayerScale != 0) {
        player->gob_xScale = 0x10000;
        player->gob_yScale = 0x10000;
    }
}
