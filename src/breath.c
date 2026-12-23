#include "gex.h"

/* 0x431820
   Tile callback of BreathCheckWallAt */
int BreathWallHit(GXObject *obj, M1Block *block)
{
    bBreathHitWall = 1;
    return 0;
}

/* 0x431830
   Sets bBreathHitWall if the breath would be in a wall at (x,y) */
void BreathCheckWallAt(Breath *obj, int x, int y)
{
    int x0;
    int xOld0;
    int y0;
    int yOld0;

    bBreathHitWall = 0;
    /* Only solid tiles stop the breath */
    if ((aTileAttributes[M1_GetAttributeAt(pLevData, x, y)].til_flags & TIL_SOLID) != 0) {
        x0 = obj->gob_xpos;
        y0 = obj->gob_ypos;
        xOld0 = obj->gob_xold;
        yOld0 = obj->gob_yold;
        /* Move it there, test one point, move it back */
        obj->gob_xpos = x;
        obj->gob_ypos = y;
        /* BUG (tested): writes gob_xold again instead of gob_yold. Changes the result at about 1 of 100 places
   near walls */
        obj->gob_xold = x - obj->gob_xVel;
        obj->gob_xold = y - obj->gob_yVel;
        bBreathHitWall = 0;
        TILES_CheckOneXPoint(pLevData, (GXObject *)obj, BreathWallHit, 0);
        obj->gob_xpos = x0;
        obj->gob_ypos = y0;
        obj->gob_xold = xOld0;
        obj->gob_yold = yOld0;
    }
}

/* 0x431900
   1 = the breath hit the ground or a wall; the first frames also test points behind it */
int BreathCheckWalls(Breath *obj)
{
    if (GOB_CheckLandingHere((GXObject *)obj) != 0) {
        return 1;
    }
    /* Young breath: also a point behind it, so it cannot start inside a wall */
    if (obj->brt_nLookBack > 0) {
        obj->brt_nLookBack--;
        BreathCheckWallAt(obj, obj->gob_xpos - obj->gob_xVel * iBreathLookBack,
                          obj->gob_ypos - obj->gob_yVel * iBreathLookBack);
        if (bBreathHitWall != 0) {
            return 1;
        }
    }
    BreathCheckWallAt(obj, obj->gob_xpos, obj->gob_ypos);
    return (uint)(bBreathHitWall != 0);
}

/* 0x431990
   6 small puffs when the breath hits something */
void BreathSpawnPuffs(Breath *obj, int bIce)
{
    Particle *puff;
    uint dir;
    int speed;
    uint dirCos;
    uint signY;
    uint signX;
    int *entry;
    int n;
    int value;
    uint angle;
    E_OB flags;
    int sineValue;
    uint xVel;
    uint yVel;

    angle = obj->gob_angle;
    flags = obj->gob_flags;
    yVel = obj->gob_yVel;
    signY = (int)yVel >> 31;
    xVel = obj->gob_xVel;
    signX = (int)xVel >> 31;
    for (n = 0; n < 6; n++) {
        puff = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
        if (puff != NULL) {
            /* Random direction within an eighth of a turn to both sides */
            dir = UTL_ReallyRandom32();
            dir = ((dir & 0x3f) +
                   (((((flags & OB_FLIPX) >> 29) + 2) * 0x20 + ((int)(angle & 0xffe0ffff) >> 16)) & 0xe0) - 0x20) &
                  0xff;
            /* Speed of the breath + up to 3 px */
            speed = UTL_ReallyRandom(4);
            speed = ((speed << 16) >> 8) + ((int)((yVel ^ signY) - signY - signX + (xVel ^ signX)) >> 8);
            puff->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            puff->gob_maxxVel = 0x7fff0000;
            if (dir <= 0x100) {
                if (dir > 0x80) {
                    if ((int)(dir - 0x80) <= 0x40) {
                        sineValue = aiSinQuarter[dir - 0x80];
                    }
                    else {
                        sineValue = aiSinQuarter[0x100 - dir];
                    }
                    goto LAB_00431bb6;
                }
                if (dir <= 0x40) {
                    dirCos = aiSinQuarter[dir];
                }
                else {
                    dirCos = aiSinQuarter[0x80 - dir];
                }
            }
            else if (dir <= 0x80) {
                if (dir <= 0x40) {
                    dirCos = aiSinQuarter[dir];
                }
                else {
                    dirCos = aiSinQuarter[0x80 - dir];
                }
            }
            else {
                if ((int)(dir - 0x80) <= 0x40) {
                    sineValue = aiSinQuarter[dir - 0x80];
                }
                else {
                    sineValue = aiSinQuarter[0x100 - dir];
                }
            LAB_00431bb6:
                dirCos = -sineValue;
            }
            puff->gob_xVel = (((int)dirCos >> 8) * speed) >> 2;
            dirCos = dir + 0x40;
            puff->gob_maxyVel = 0x7fff0000;
            if (dirCos <= 0x100) {
                if (dirCos > 0x80) {
                    if ((int)(dir - 0x40) > 0x40) {
                        value = (aiSinQuarter + 192)[-dir];
                        goto LAB_00431d2a;
                    }
                    value = aiSinQuarter[dir - 0x40];
                    goto LAB_00431d2a;
                }
                if (dirCos <= 0x40) {
                    dir = aiSinQuarter[dir + 0x40];
                }
                else {
                    dir = aiSinQuarter[0x40 - dir];
                }
            }
            else {
                dirCos &= 0xff;
                if (dirCos <= 0x80) {
                    if (dirCos <= 0x40) {
                        dir = aiSinQuarter[dirCos];
                    }
                    else {
                        dir = aiSinQuarter[0x80 - dirCos];
                    }
                }
                else {
                    if ((int)(dirCos - 0x80) <= 0x40) {
                        value = aiSinQuarter[dirCos - 0x80];
                    }
                    else {
                        entry = aiSinQuarter + 0x100 - dirCos;
                        value = *entry;
                    }
                LAB_00431d2a:
                    dir = -value;
                }
            }
            puff->gob_yVel = -(((int)dir >> 8) * speed) >> 2;
            puff->gob_yAccl = 0x4000;
            puff->gob_currentFrameGroup = bIce == 0 ? 27 : 32;
            puff->prt_ticksPerFrame = 6;
            puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED | PTF_YSCALE | PTF_XSCALE;
            /* Starts at double size and shrinks */
            puff->gob_xScale = 0x20000;
            puff->prt_xScaleVel = -0x4000;
            puff->gob_yScale = 0x20000;
            puff->prt_yScaleVel = -0x4000;
            GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
        }
    }
}

/* 0x431DC0
   Fire breath (type 93): frame group, random timers */
void FireBreathInit(Breath *obj)
{
    int random;

    obj->gob_currentFrameGroup = 26;
    random = UTL_ReallyRandom(5);
    obj->brt_nLookBack = 2;
    obj->gob_removeDist = 0x200000;
    obj->gob_oldContourDist = -0xa0000;
    obj->brt_puffTimer = random + 1;
}

/* 0x431E00
   Fire breath: flies on, disappears at a wall or on the ground */
void FireBreathDoit(Breath *obj)
{
    E_OB2 flags2;
    Particle *puff;
    int *puffTimer;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        GOB_MoveX((GXObject *)obj);
        GOB_MoveY((GXObject *)obj);
        /* Hit a wall: puffs, and it is gone */
        if (BreathCheckWalls(obj) != 0) {
            BreathSpawnPuffs(obj, 0);
            GOB_RemoveObject((GXObject *)obj);
        }
        obj->brt_frameTicks++;
        if (obj->brt_frameTicks > 1) {
            obj->brt_frameTicks = 0;
            obj->gob_currentFrameIndex++;
        }
        puffTimer = &obj->brt_puffTimer;
        /* Leaves a puff behind every few ticks */
        (*puffTimer)--;
        if (*puffTimer == 0) {
            obj->brt_puffTimer = UTL_ReallyRandom(5) + 1;
            puff = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
            if (puff != NULL) {
                puff->gob_flags |= OB_ALLOWYCHANGE;
                puff->gob_maxyVel = 0x7fff0000;
                /* The puff rises and slows down */
                puff->gob_yVel = -UTL_ReallyRandom(0x40000);
                puff->gob_yAccl = 0x4000;
                puff->gob_currentFrameGroup = 27;
                puff->prt_ticksPerFrame = 6;
                puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
            }
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x431F90
   Draws the fire breath */
void FireBreathDraw(Breath *obj)
{
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x431FA0
   Burning object: shrinks, throws embers and replaces its palette from a colour table until it is gone */
int BurningObjUpdate(BurningObj *obj, int paletteSet)
{
    GXObFrame *frame;
    uint random;
    Particle *ember;
    int nRampRow;
    int nCopy256;
    int nCopy16;
    int nRamp;
    int iRow;
    ushort *src;
    ushort *origPlut;
    int yEmber;
    ushort *dst;
    ushort *dst16;
    int iColour;
    int centreY;
    int centreX;
    int nBurned;
    int origX;
    int origXScale;
    ushort *ramp;
    int iFirst;
    int origY;
    ushort color;
    GXObImage *image;
    GXLoadObject *loadData;
    int yScale;

    frame = GOB_GetFrame((GXObject *)obj);
    if (frame != NULL) {
        obj->gob_plut = obj->gob_workPLUT;
        obj->gob_yScale -= 0x100;
        if (obj->brn_nColours != 0x20) {
            obj->brn_nColours++;
        }
        if (paletteSet == 0) {
            random = UTL_ReallyRandom32();
            if ((random & 7) == 0) {
                centreY = obj->brn_centreY;
                loadData = pPlayerObjectLoadData;
                random = UTL_ReallyRandom32();
                yEmber = centreY + (random & 0xf) * -0x10000 + obj->gob_ypos + 0x70000;
                centreX = obj->brn_centreX;
                random = UTL_ReallyRandom32();
                ember = (Particle *)GOB_AddObject(
                    OBT_PARTICLE, centreX + (random & 0xf) * -0x10000 + obj->gob_xpos + 0x70000, yEmber, loadData);
                if (ember != NULL) {
                    ember->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                    ember->gob_maxxVel = 0x7fff0000;
                    random = UTL_ReallyRandom32();
                    ember->gob_xVel = (random & 0xf) * 0x8000 - 0x38000;
                    ember->gob_maxyVel = 0x7fff0000;
                    ember->gob_yVel = -UTL_ReallyRandom(0x40000);
                    ember->gob_yAccl = 0x4000;
                    ember->gob_currentFrameGroup = 27;
                    ember->prt_ticksPerFrame = 6;
                    ember->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                    if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
                        ember->gob_flags2 |= OB2_SCALED_DRAW;
                    }
                    GOB_PutObjectInfrontOfObject((GXObject *)ember, (GXObject *)obj);
                }
            }
        }
        if (frame->gxfrm_images != NULL && (image = *frame->gxfrm_images) != NULL) {
            nBurned = obj->brn_nColours;
            ramp = apBurnPalettes[paletteSet] + obj->brn_step + 2;
            /* The ramp is used up: the object is gone */
            if (ramp[nBurned] == 0xffff) {
                if ((obj->gob_flags2 & OB2_KEEP_BURNED) == 0) {
                    GOB_RemoveAnyObject((GXObject *)obj);
                }
                return 1;
            }
            /* Low byte of the 4-byte header before the palette: 0 = 16 colours, 1 = 256 colours */
            if ((char)image->gximg_plut[-2] == 0) {
                dst16 = obj->gob_workPLUT + 1;
                obj->gob_dummy_for_pluts = -0x100;
                obj->gob_workPLUT[0] = 0;
                iFirst = 1;
                if (nBurned > 1) {
                    for (nRamp = nBurned - 1; nRamp != 0; nRamp--) {
                        color = *ramp;
                        ramp++;
                        *dst16 = color;
                        dst16++;
                        iFirst = nBurned;
                    }
                }
                origPlut = image->gximg_plut + iFirst;
                if (iFirst < 16) {
                    for (nCopy16 = 16 - iFirst; nCopy16 != 0; nCopy16--) {
                        color = *origPlut;
                        origPlut++;
                        *dst16 = color;
                        dst16++;
                    }
                }
            }
            else {
                /* 256 colours: 8 rows of 32, the first colours of each row burn */
                dst = auBurnPlut;
                obj->gob_plut = auBurnPlut;
                uBurnPlutHeader = 0xffffff01;
                for (iRow = 0; iRow < 256; iRow += 32) {
                    iColour = 0;
                    if (nBurned > 0) {
                        src = ramp;
                        for (nRampRow = 0; nRampRow < nBurned; nRampRow++) {
                            color = *src;
                            src++;
                            *dst = color;
                            dst++;
                            iColour = nBurned;
                        }
                    }
                    src = image->gximg_plut + iColour + iRow;
                    if (iColour < 0x20) {
                        for (nCopy256 = 0x20 - iColour; nCopy256 != 0; nCopy256--) {
                            color = *src;
                            src++;
                            *dst = color;
                            dst++;
                        }
                    }
                }
                *(ushort *)obj->gob_plut = 0;
            }
            if ((obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
                GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            }
            else {
                origX = obj->gob_xpos;
                origY = obj->gob_ypos;
                origXScale = obj->gob_xScale;
                yScale = obj->gob_yScale;
                ZOOM_ApplyToObjectShifted((GXObject *)obj);
                GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
                obj->gob_xpos = origX;
                obj->gob_ypos = origY;
                obj->gob_xScale = origXScale;
                obj->gob_yScale = yScale;
            }
        }
        obj->brn_step++;
    }
    return 0;
}

/* 0x4322A0
   Draws a burning object */
void BurningObjDraw(BurningObj *obj)
{
    BurningObjUpdate(obj, 0);
}

/* 0x4322B0
   Burning: the object, its children and siblings lose collision and logic and only draw flames */
void BurnObjectTree(BurningObj *obj, int direction)
{
    GXObFrame *frame;
    int left;
    int right;
    int top;
    int bottom;

    /* Parts first, every part burns on its own */
    if ((BurningObj *)obj->gob_sibling != NULL) {
        BurnObjectTree((BurningObj *)obj->gob_sibling, direction);
    }
    if ((BurningObj *)obj->gob_child != NULL) {
        BurnObjectTree((BurningObj *)obj->gob_child, direction);
    }
    GOB_MakePosAbsolute((GXObject *)obj);
    obj->gob_doitFunc = NULL;
    obj->gob_clidFunc = NULL;
    obj->brn_direction = direction;
    obj->brn_step = 0;
    obj->gob_drawFunc = (ObjectFunc *)BurningObjDraw;
    obj->brn_nColours = 0;
    frame = GOB_GetFrame((GXObject *)obj);
    if ((obj->gob_flags & OB_FLIPX) == 0) {
        left = frame->gxfrm_left;
        right = frame->gxfrm_right;
    }
    else {
        left = -frame->gxfrm_right;
        right = -frame->gxfrm_left;
    }
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        top = frame->gxfrm_top;
        bottom = frame->gxfrm_bottom;
    }
    else {
        top = -frame->gxfrm_bottom;
        bottom = -frame->gxfrm_top;
    }
    /* Middle and half size of the picture, for the flames */
    right = (right - left + 1) >> 1;
    bottom = (bottom - top + 1) >> 1;
    obj->brn_centreX = left + right;
    obj->brn_centreY = top + bottom;
    obj->brn_halfWidth = right;
    obj->brn_halfHeight = bottom;
    /* It cannot hurt any more */
    CLD_RemoveObjectCollision((GXObject *)obj);
}

/* 0x432390
   Fire breath hits something: burns it if it has OB_BREATH_KILLS */
void FireBreathClid(Breath *obj, CollideInfo *clid)
{
    int left;
    uint areaType;
    GXObFrame *frame;
    int top;
    int xRandom;
    Particle *flame;
    GXHitArea *area;
    int height;
    int y;
    int width;
    int nFlames;
    E_OB flags;
    GXLoadObject *loadData;
    E_OB2 oldFlags2;
    BurningObj *victim;

    /* Must touch a hit area and be below the contour */
    if (clid->cld_small != 0 && (left = CLD_CheckAboveContour((GXObject *)obj, clid)) == 0) {
        areaType = obj->gob_phaClidWith->gxha_left & 0xffff;
        /* Only hit areas 0 and 2 can be burned */
        if (areaType == 2 || areaType == 0) {
            flags = obj->gob_flags;
            areaType = obj->gob_angle;
            victim = (BurningObj *)obj->gob_pgobClidWith;
            oldFlags2 = victim->gob_flags2;
            victim->gob_flags2 = oldFlags2 | OB2_EVENT_FLAMED;
            if ((victim->gob_flags & OB_BREATH_KILLS) != 0) {
                if ((oldFlags2 & OB2_NOT_BURNED) == 0) {
                    GOB_MakeSoundDefault((GXObject *)obj, 127);
                    GOB_AddObjectScore((GXObject *)victim, 0, 0);
                    BurnObjectTree(victim,
                                   ((((flags & OB_FLIPX) >> 29) + 2) * 0x20 + ((int)(areaType & 0xffe0ffff) >> 16)) &
                                       0xe0);
                }
                if ((victim->gob_flags & OB_BREATH_KILLS) != 0 && (victim->gob_flags2 & OB2_NOT_BURNED) == 0 &&
                    (frame = GOB_GetFrame((GXObject *)victim)) != NULL) {
                    flags = victim->gob_flags;
                    /* Flames from every hit area */
                    for (area = frame->gxfrm_hitAreas; area != NULL && (left = area->gxha_left, left != -0x80000000);
                         area++) {
                        if ((flags & OB_FLIPX) == 0) {
                            y = area->gxha_right;
                        }
                        else {
                            y = -left;
                            left = -area->gxha_right;
                        }
                        if ((flags & OB_FLIPY) == 0) {
                            top = area->gxha_top;
                            height = area->gxha_bottom;
                        }
                        else {
                            top = -area->gxha_bottom;
                            height = -area->gxha_top;
                        }
                        width = (y - left + 1) >> 16;
                        height = (height - top + 1) >> 16;
                        nFlames = (height + 8) * (width + 8) / 64;
                        if (nFlames > 2) {
                            nFlames = 3;
                        }
                        for (; nFlames > 0; nFlames--) {
                            loadData = pPlayerObjectLoadData;
                            y = UTL_ReallyRandom(height);
                            y = (y + 5) * 0x10000 + victim->gob_ypos + top;
                            xRandom = UTL_ReallyRandom(width);
                            flame = (Particle *)GOB_AddObject(OBT_PARTICLE, xRandom * 0x10000 + victim->gob_xpos + left,
                                                              y, loadData);
                            if (flame != NULL) {
                                flame->gob_flags |= OB_ALLOWYCHANGE;
                                flame->gob_maxxVel = victim->gob_maxxVel;
                                flame->gob_maxyVel = 0x7fffffff;
                                flame->gob_yVel = -0x3000;
                                flame->gob_currentFrameGroup = 28;
                                areaType = UTL_ReallyRandom32();
                                flame->gob_currentFrameIndex = areaType & 7;
                                flame->prt_ticksPerFrame = 3;
                                flame->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                                GOB_PutObjectInfrontOfObject((GXObject *)flame, (GXObject *)victim);
                            }
                        }
                    }
                }
            }
        }
        BreathSpawnPuffs(obj, 0);
        GOB_RemoveObject((GXObject *)obj);
    }
}

/* 0x432650
   Electric breath (type 94): frame group, random timers */
void ElectricBreathInit(Breath *obj)
{
    obj->gob_currentFrameGroup = 29;
    obj->gob_removeDist = 0x200000;
    obj->gob_oldContourDist = -0xa0000;
    obj->brt_nLookBack = 2;
}

/* 0x432680
   Electric breath: flies on, disappears at a wall or on the ground */
void ElectricBreathDoit(Breath *obj)
{
    E_OB2 flags2;
    Particle *spark;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        GOB_MoveX((GXObject *)obj);
        GOB_MoveY((GXObject *)obj);
        /* Hit a wall: one spinning spark, and it is gone */
        if (BreathCheckWalls(obj) != 0) {
            spark = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
            if (spark != NULL) {
                spark->gob_currentFrameGroup = 30;
                spark->prt_ticksLeft = 6;
                spark->prt_spin = 0x320000;
                spark->prt_effects = PTF_40 | PTF_SPIN;
                spark->gob_xScale = 0x8000;
                spark->gob_yScale = 0x8000;
                spark->gob_angle = 0x10000;
                spark->gob_pixc = 0x1f801f00;
                GOB_PutObjectInfrontOfObject((GXObject *)spark, (GXObject *)obj);
            }
            GOB_RemoveObject((GXObject *)obj);
        }
        obj->brt_frameTicks++;
        if (obj->brt_frameTicks > 1) {
            obj->brt_frameTicks = 0;
            obj->gob_currentFrameIndex++;
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x4327E0
   Draws the electric breath */
void ElectricBreathDraw(Breath *obj)
{
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x4327F0
   Draws an object with a flickering palette and a spark; after 30 frames it is destroyed */
void ShockedObjDraw(ShockedObj *obj)
{
    GXObject spark;

    if (obj->shk_blinkTicks < 0) {
        obj->shk_blinkTicks = UTL_ReallyRandom(4);
        /* Changes between black and white at random */
        obj->shk_bInvert = obj->shk_bInvert == 0;
    }
    else {
        obj->shk_blinkTicks--;
    }
    spark.gob_xpos = obj->shk_sparkX + obj->gob_xpos;
    spark.gob_currentFrameIndex = 0;
    spark.gob_currentFrameGroup = 30;
    spark.gob_ypos = obj->gob_ypos + obj->shk_sparkY;
    spark.gob_flags = 0;
    spark.gob_angle = 0;
    spark.gob_objectLoadData = pPlayerObjectLoadData;
    spark.gob_pixc = 0x1f801f00;
    spark.gob_plut = auShockPlutWhite;
    spark.gob_xScale = 0x10000;
    spark.gob_yScale = 0x10000;
    if (obj->shk_bInvert == 0) {
        spark.gob_plut = auShockPlutBlack;
    }
    /* A spark in the opposite colour */
    GOB_DisplayObject(&spark);
    /* Every 4th tick in its own colours */
    if ((obj->shk_ticksLeft & 3) == 0) {
        obj->gob_plut = NULL;
    }
    else {
        obj->gob_plut = auShockPlutBlack;
        if (obj->shk_bInvert == 0) {
            obj->gob_plut = auShockPlutWhite;
        }
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    obj->shk_ticksLeft--;
    if (obj->shk_ticksLeft <= 0) {
        GOB_MakeTreePosRelative((GXObject *)obj);
        /* Time is over: dissolve */
        RezOutAll((GXObject *)obj);
    }
}

/* 0x432930
   Electric shock for 30 frames, then the object is destroyed */
void ShockObjectTree(ShockedObj *obj)
{
    GXObFrame *frame;
    int bottom;
    int top;

    if (obj->gob_sibling != NULL) {
        ShockObjectTree((ShockedObj *)obj->gob_sibling);
    }
    if (obj->gob_child != NULL) {
        ShockObjectTree((ShockedObj *)obj->gob_child);
    }
    GOB_MakePosAbsolute((GXObject *)obj);
    obj->gob_doitFunc = NULL;
    obj->gob_clidFunc = NULL;
    obj->gob_flags &= ~OB_BREATH_KILLS;
    obj->shk_bInvert = 0;
    obj->gob_drawFunc = (ObjectFunc *)ShockedObjDraw;
    obj->shk_ticksLeft = 30;
    obj->shk_blinkTicks = 0;
    CLD_RemoveObjectCollision((GXObject *)obj);
    frame = GOB_GetFrame((GXObject *)obj);
    if ((obj->gob_flags & OB_FLIPY) == 0) {
        top = frame->gxfrm_top;
        bottom = frame->gxfrm_bottom;
    }
    else {
        top = -frame->gxfrm_bottom;
        bottom = -frame->gxfrm_top;
    }
    obj->shk_sparkX = 0;
    obj->shk_sparkY = ((bottom - top + 1) >> 1) + top;
}

/* 0x4329F0
   Electric breath hits something: shocks it if it has OB_BREATH_KILLS */
void ElectricBreathClid(Breath *obj, CollideInfo *clid)
{
    uint areaType;
    GXObject *target;

    if (clid->cld_small != 0) {
        if (CLD_CheckAboveContour((GXObject *)obj, clid) == 0) {
            areaType = obj->gob_phaClidWith->gxha_left & 0xffff;
            if (areaType == 2 || areaType == 0) {
                target = obj->gob_pgobClidWith;
                if ((target->gob_flags & OB_BREATH_KILLS) != 0) {
                    GOB_MakeSoundDefault(target, 128);
                    GOB_AddObjectScore(target, 0, 0);
                    ShockObjectTree((ShockedObj *)target);
                }
            }
            GOB_RemoveObject((GXObject *)obj);
        }
    }
}

/* 0x432A70
   Ice breath (type 95): frame group, random timers */
void IceBreathInit(Breath *obj)
{
    int random;

    obj->gob_currentFrameGroup = 31;
    random = UTL_ReallyRandom(4);
    obj->gob_removeDist = 0x200000;
    obj->gob_oldContourDist = -0xa0000;
    obj->brt_nLookBack = 2;
    obj->brt_puffTimer = random + 2;
}

/* 0x432AB0
   Ice breath: flies on, disappears at a wall or on the ground */
void IceBreathDoit(Breath *obj)
{
    E_OB2 flags2;
    int value;
    int xRandom;
    Particle *puff;
    GXLoadObject *loadData;
    int *puffTimer;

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
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        GOB_MoveX((GXObject *)obj);
        GOB_MoveY((GXObject *)obj);
        /* Hit a wall: puffs, and it is gone */
        if (BreathCheckWalls(obj) != 0) {
            BreathSpawnPuffs(obj, 1);
            GOB_RemoveObject((GXObject *)obj);
        }
        obj->brt_frameTicks++;
        if (obj->brt_frameTicks > 1) {
            obj->brt_frameTicks = 0;
            obj->gob_currentFrameIndex++;
        }
        puffTimer = &obj->brt_puffTimer;
        /* Leaves a puff behind every few ticks */
        (*puffTimer)--;
        if (*puffTimer == 0) {
            obj->brt_puffTimer = UTL_ReallyRandom(4) + 2;
            loadData = pPlayerObjectLoadData;
            value = UTL_ReallyRandom(7);
            value = obj->gob_ypos + ((value - 3) * 0x8000 - obj->gob_yVel) * 2;
            xRandom = UTL_ReallyRandom(7);
            puff = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos + ((xRandom - 3) * 0x8000 - obj->gob_xVel) * 2,
                                             value, loadData);
            if (puff != NULL) {
                puff->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                puff->gob_maxxVel = 0x7fff0000;
                /* The puff drifts on with 1/8 of the speed */
                puff->gob_xVel = obj->gob_xVel >> 3;
                puff->gob_maxyVel = 0x7fff0000;
                puff->gob_yVel = obj->gob_yVel >> 3;
                puff->gob_currentFrameGroup = 32;
                puff->prt_ticksPerFrame = 3;
                puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
            }
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x432C80
   Draws the ice breath */
void IceBreathDraw(Breath *obj)
{
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
}

/* 0x432C90
   Undoes FreezeObjectTree */
void UnfreezeObjectTree(FrozenObj *obj)
{
    if ((FrozenObj *)obj->gob_sibling != NULL) {
        UnfreezeObjectTree((FrozenObj *)obj->gob_sibling);
    }
    if ((FrozenObj *)obj->gob_child != NULL) {
        UnfreezeObjectTree((FrozenObj *)obj->gob_child);
    }
    GOB_MakePosRelative((GXObject *)obj);
    obj->gob_doitFunc = obj->frz_doitFunc;
    obj->gob_drawFunc = obj->frz_drawFunc;
    obj->gob_clidFunc = obj->frz_clidFunc;
    obj->gob_flags = obj->frz_flags;
    CLD_AddObjectCollision((GXObject *)obj, obj->gob_ClidPriority, (obj->frz_flags & OB_CLDTYPE_MASK) >> 8,
                           (checkClidFunc *)obj->gob_pCheckClidFunc);
}

/* 0x432D10
   Undoes FreezeWholeObject */
void UnfreezeWholeObject(GXObject *obj)
{
    FrozenObj *next;
    FrozenObj *parent;

    for (next = (FrozenObj *)obj->gob_parent; (parent = next) != NULL; next = (FrozenObj *)parent->gob_parent) {
        obj = (GXObject *)parent;
    }
    UnfreezeObjectTree((FrozenObj *)obj);
}

/* 0x432D40
   Ice block: thaws after 120 frames, shakes for the last 20 */
void IceBlockDoit(IceBlock *obj)
{
    E_OB2 flags2;
    uint framesLeft;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (obj->ibl_ticksLeft == 0) {
        GOB_MakeSoundDefault((GXObject *)obj, 125);
        IceBlockSpawnShards(obj);
        UnfreezeWholeObject(obj->ibl_pFrozen);
        GOB_RemoveObject((GXObject *)obj);
    }
    else {
        framesLeft = obj->ibl_ticksLeft - 1;
        obj->ibl_ticksLeft = framesLeft;
        if ((int)framesLeft < 20) {
            obj->ibl_pFrozen->gob_xpos += (framesLeft & 1) == 0 ? -0x10000 : 0x10000;
            if (obj->ibl_bCrackSound != 0) {
                obj->ibl_bCrackSound = 0;
                GOB_MakeSoundDefault((GXObject *)obj, 126);
            }
        }
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x432E60
   Shards of the ice block */
void IceBlockSpawnShards(IceBlock *obj)
{
    Particle *shard;
    int time;
    int n;

    /* The loop ends at the end of aIceShardVel */
    time = 25;
    for (n = 0; n < 15; n++) {
        obj->ibl_bCrackSound = UTL_ReallyRandom(4) + 2;
        shard = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
        if (shard != NULL) {
            shard->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            shard->gob_maxxVel = 0x7fff0000;
            shard->gob_xVel = aIceShardVel[n].x;
            shard->gob_maxyVel = 0x7fff0000;
            shard->gob_yVel = aIceShardVel[n].y;
            shard->gob_yAccl = 0x6000;
            shard->gob_currentFrameGroup = 33;
            shard->gob_currentFrameIndex = n + 1;
            shard->gob_pixc = obj->gob_pixc;
            shard->prt_ticksLeft = time;
            /* No effect: ParticleDraw does not look at this flag */
            shard->prt_effects = PTF_40;
            GOB_PutObjectInfrontOfObject((GXObject *)shard, (GXObject *)obj);
        }
        time -= 2;
    }
}

/* 0x432F30
   Draws the ice block */
void IceBlockDraw(IceBlock *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x432F40
   Breaks the ice block and destroys the frozen object */
void IceBlockBreak(IceBlock *obj)
{
    GXObject *target;

    if ((obj->gob_flags & OB_REMOVED) == 0) {
        target = obj->ibl_pFrozen;
        GOB_MakeSoundDefault((GXObject *)obj, 125);
        IceBlockSpawnShards(obj);
        GOB_AddObjectScore(target, 0, 0);
        GOB_MakeTreePosRelative(target);
        RezOutAll(target);
        GOB_RemoveObject((GXObject *)obj);
    }
}

/* 0x432FA0
   Ice block: a tail whip (hit area 1) or Gex under a ceiling breaks it, otherwise it is a platform */
void IceBlockClid(IceBlock *obj, CollideInfo *clid)
{
    FrameInfo fi;

    if (clid->cld_small != 0) {
        if ((obj->gob_phaClidWith->gxha_left & 0xffff) == 1) {
            IceBlockBreak(obj);
            return;
        }
        if ((GXObject *)pPlayer == obj->gob_pgobClidWith) {
            if (CLD_ComputeAngleEdges(obj->gob_pgobClidWith, &fi) != 0) {
                /* Gex would be squeezed against the ceiling: break */
                if ((M1_GetAttributeFlagsAt(fi.fi_left, fi.fi_top) & TIL_SOLID) != 0) {
                    IceBlockBreak(obj);
                    return;
                }
                if ((M1_GetAttributeFlagsAt(fi.fi_right, fi.fi_top) & TIL_SOLID) != 0) {
                    IceBlockBreak(obj);
                    return;
                }
                if ((M1_GetAttributeFlagsAt(((fi.fi_right - fi.fi_left) >> 1) + fi.fi_left, fi.fi_top) & TIL_SOLID) !=
                    0) {
                    IceBlockBreak(obj);
                    return;
                }
            }
        }
        PlatformClid((Platform *)obj, clid);
    }
}

/* 0x433070
   Draws a frozen object: normal, then again with a second palette */
void FrozenObjDraw(FrozenObj *obj)
{
    uint pixc;
    void *plut;

    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    pixc = obj->gob_pixc;
    obj->gob_pixc = 0x1f801f80;
    plut = obj->gob_plut;
    obj->gob_plut = auFrozenPlut;
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    obj->gob_pixc = pixc;
    obj->gob_plut = plut;
}

/* 0x4330C0
   Saves doit, draw, collision and flags in gob_sWork0-3 and switches the object off */
void FreezeObjectTree(FrozenObj *obj)
{
    if ((FrozenObj *)obj->gob_sibling != NULL) {
        FreezeObjectTree((FrozenObj *)obj->gob_sibling);
    }
    if ((FrozenObj *)obj->gob_child != NULL) {
        FreezeObjectTree((FrozenObj *)obj->gob_child);
    }
    GOB_MakePosAbsolute((GXObject *)obj);
    obj->frz_doitFunc = obj->gob_doitFunc;
    obj->frz_drawFunc = obj->gob_drawFunc;
    obj->frz_clidFunc = obj->gob_clidFunc;
    obj->frz_flags = obj->gob_flags;
    obj->gob_doitFunc = NULL;
    obj->gob_drawFunc = (ObjectFunc *)FrozenObjDraw;
    obj->gob_clidFunc = NULL;
    CLD_RemoveObjectCollision((GXObject *)obj);
}

/* 0x433140
   Freezes the object with its parents, children and siblings */
void FreezeWholeObject(GXObject *obj)
{
    FrozenObj *next;
    FrozenObj *parent;

    for (next = (FrozenObj *)obj->gob_parent; (parent = next) != NULL; next = (FrozenObj *)parent->gob_parent) {
        obj = (GXObject *)parent;
    }
    FreezeObjectTree((FrozenObj *)obj);
}

/* 0x433170
   Ice breath hits something: with OB_BREATH_KILLS the target freezes and the breath object becomes the ice
   block */
void IceBreathClid(IceBlock *obj, CollideInfo *clid)
{
    uint areaType;
    Particle *splinter;
    GXObject *victim;
    int *piece;
    FrameInfo fi;
    GXObject *child;
    bool frozen;

    if (clid->cld_small != 0 && CLD_CheckAboveContour((GXObject *)obj, clid) == 0) {
        frozen = false;
        areaType = obj->gob_phaClidWith->gxha_left & 0xffff;
        if (areaType == 2 || areaType == 0) {
            victim = obj->gob_pgobClidWith;
            if ((victim->gob_flags & OB_BREATH_KILLS) != 0) {
                SND_VoicePlay(79);
                GOB_MakeSoundDefault(victim, 124);
                FreezeWholeObject(victim);
                obj->gob_xpos = victim->gob_xpos;
                obj->gob_ypos = victim->gob_ypos - 0x2d0000;
                if (CLD_ComputeAngleEdges(victim, &fi) != 0) {
                    obj->gob_xpos = fi.fi_left + (fi.fi_right - fi.fi_left + 1) / 2;
                    obj->gob_ypos = fi.fi_top + (fi.fi_bottom - fi.fi_top + 1) / 2;
                }
                obj->gob_doitFunc = (ObjectFunc *)IceBlockDoit;
                obj->gob_currentFrameIndex = 0;
                obj->gob_xScale = 0x10000;
                obj->gob_yScale = 0x10000;
                obj->gob_angle = 0;
                obj->gob_drawFunc = (ObjectFunc *)IceBlockDraw;
                obj->gob_clidFunc = (ObjectClidFunc *)IceBlockClid;
                frozen = true;
                obj->gob_plut = NULL;
                obj->ibl_bCrackSound = 1;
                obj->ibl_pFrozen = victim;
                obj->gob_currentFrameGroup = 33;
                obj->gob_pixc = 0x90c090c1;
                obj->ibl_ticksLeft = 120;
                child = victim->gob_child;
                /* Draw the block in front of the target and its children */
                if (victim->gob_type != OBT_LEAST_FAVORITE_MARTIAN) {
                    for (; child != NULL; child = child->gob_child) {
                        victim = child;
                    }
                }
                GOB_PutObjectInfrontOfObject((GXObject *)obj, victim);
                /* From now on Gex can stand on it */
                CLD_SetObjectCollisionType((GXObject *)obj, 3);
            }
        }
        /* Splinters fly away: 8 entries of aIcePieces (the loop runs over their y fields) */
        piece = &aIcePieces[0].y;
        do {
            splinter =
                (Particle *)GOB_AddObject(OBT_PARTICLE, CONTAINER_OF(piece, IcePiece, y)->x + obj->gob_xpos,
                                          CONTAINER_OF(piece, IcePiece, y)->y + obj->gob_ypos, pPlayerObjectLoadData);
            if (splinter != NULL) {
                splinter->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                splinter->gob_maxxVel = 0x7fff0000;
                splinter->gob_xVel = CONTAINER_OF(piece, IcePiece, y)->xVel;
                splinter->gob_maxyVel = 0x7fff0000;
                splinter->gob_yVel = CONTAINER_OF(piece, IcePiece, y)->yVel;
                splinter->gob_currentFrameGroup = 32;
                splinter->prt_ticksPerFrame = 3;
                splinter->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_PutObjectInfrontOfObject((GXObject *)splinter, (GXObject *)obj);
            }
            piece += 4;
        } while (piece < &aIcePieces[8].y);
        if (!frozen) {
            GOB_RemoveObject((GXObject *)obj);
        }
    }
}

/* 0x433370
   Empty on PC; called when breath type 369 hits something */
void Breath369OnHit(void)
{
}

/* 0x433380
   Breath type 369: frame group, random timers */
void Breath369Init(Breath *obj)
{
    int random;

    obj->gob_currentFrameGroup = 26;
    random = UTL_ReallyRandom(5);
    obj->brt_nLookBack = 2;
    obj->gob_removeDist = 0x30000000;
    obj->brt_puffTimer = random + 1;
}

/* 0x4333C0
   Breath type 369: flies on, disappears at a wall or on the ground */
void Breath369Doit(Breath *obj)
{
    E_OB2 flags2;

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
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        GOB_MoveX((GXObject *)obj);
        GOB_MoveY((GXObject *)obj);
        if (BreathCheckWalls(obj) != 0) {
            Breath369OnHit();
            GOB_RemoveObject((GXObject *)obj);
        }
        obj->brt_frameTicks++;
        if (obj->brt_frameTicks > 1) {
            obj->brt_frameTicks = 0;
            obj->gob_currentFrameIndex++;
        }
        obj->brt_puffTimer--;
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
}

/* 0x4334C0
   Draws the breath type 369 */
void Breath369Draw(Breath *obj)
{
    int x;
    int xScale;
    int y;
    int yScale;

    y = obj->gob_ypos;
    x = obj->gob_xpos;
    xScale = obj->gob_xScale;
    yScale = obj->gob_yScale;
    GOB_RezzifyObject((GXObject *)obj);
    ZOOM_ApplyToObjectShifted((GXObject *)obj);
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    obj->gob_xpos = x;
    obj->gob_ypos = y;
    obj->gob_xScale = xScale;
    obj->gob_yScale = yScale;
}

/* 0x433520
   Breath type 369: sends the flamed event, does no damage itself */
void Breath369Clid(Breath *obj, CollideInfo *clid)
{
    int above;
    uint areaType;

    if (clid->cld_small != 0) {
        above = CLD_CheckAboveContour((GXObject *)obj, clid);
        if (above == 0 && (areaType = obj->gob_phaClidWith->gxha_left & 0xffff) != 5) {
            if (areaType == 2 || areaType == 0) {
                obj->gob_pgobClidWith->gob_flags2 |= OB2_EVENT_FLAMED;
                Breath369OnHit();
            }
            GOB_RemoveObject((GXObject *)obj);
        }
    }
}
