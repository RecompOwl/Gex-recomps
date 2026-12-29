#include "gex.h"

/* Burning objects: that many colours of the palette (or of each row of it) get the colours of fire */
#define MAX_BURNED_COLOURS 32
/* Block of ice: shakes in its last ticks, then breaks */
#define ICE_BLOCK_SHAKE_TICKS 20
#define NUM_ICE_SHARDS 15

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
    int forward;
    int breathSpeed;
    int speed;
    int dir;
    int n;

    /* Angle 0 = to the right, flipped to the left. Rounded down to 45 degrees */
    forward = GEX_ANGLE_FLOOR_45(GEX_ANGLE_STEP(obj->gob_angle));
    forward += (obj->gob_flags & OB_FLIPX) == 0 ? DEGREES(90) : DEGREES(270);
    breathSpeed = abs(obj->gob_xVel) + abs(obj->gob_yVel);
    for (n = 0; n < 6; n++) {
        puff = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
        if (puff != NULL) {
            /* Flies on in the direction of the breath, up to 45 degrees to both sides */
            dir = forward - DEGREES(45) + (UTL_ReallyRandom32() & (DEGREES(90) - 1));
            /* Speed of the breath + up to 3 px */
            speed = FIXED8(GEX_POS(UTL_ReallyRandom(4))) + FIXED8(breathSpeed);
            puff->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            puff->gob_maxxVel = SPEED_NO_LIMIT;
            puff->gob_xVel = (FIXED8(UTL_Sin(dir)) * speed) >> 2;
            puff->gob_maxyVel = SPEED_NO_LIMIT;
            puff->gob_yVel = -(FIXED8(UTL_Cos(dir)) * speed) >> 2;
            puff->gob_yAccl = GEX_POS(0.25);
            puff->gob_currentFrameGroup = bIce == 0 ? GXA_BURN_PUFF : GXA_ICE_SPARKLE;
            puff->prt_ticksPerFrame = 6;
            puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED | PTF_YSCALE | PTF_XSCALE;
            /* Starts at double size and shrinks */
            puff->gob_xScale = FIXED(2);
            puff->prt_xScaleVel = FIXED(-0.25);
            puff->gob_yScale = FIXED(2);
            puff->prt_yScaleVel = FIXED(-0.25);
            GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
        }
    }
}

/* 0x431DC0
   Fire breath (type 93): frame group, random timers */
void FireBreathInit(Breath *obj, int bRemoved)
{
    int random;

    obj->gob_currentFrameGroup = GXA_FIRE_BREATH;
    random = UTL_ReallyRandom(5);
    obj->brt_nLookBack = 2;
    obj->gob_removeDist = GEX_POS(32);
    obj->gob_oldContourDist = GEX_POS(-10);
    obj->brt_puffTimer = random + 1;
}

/* 0x431E00
   Fire breath: flies on, disappears at a wall or on the ground */
void FireBreathDoit(Breath *obj)
{
    Particle *puff;

    GOB_SaveOldState((GXObject *)obj);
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
        /* Leaves a puff behind every few ticks */
        obj->brt_puffTimer--;
        if (obj->brt_puffTimer == 0) {
            obj->brt_puffTimer = UTL_ReallyRandom(5) + 1;
            puff = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
            if (puff != NULL) {
                puff->gob_flags |= OB_ALLOWYCHANGE;
                puff->gob_maxyVel = SPEED_NO_LIMIT;
                /* The puff rises and slows down */
                puff->gob_yVel = -UTL_ReallyRandom(GEX_POS(4));
                puff->gob_yAccl = GEX_POS(0.25);
                puff->gob_currentFrameGroup = GXA_BURN_PUFF;
                puff->prt_ticksPerFrame = 6;
                puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
            }
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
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
    GXObImage *image;
    Particle *ember;
    ushort *plut;
    ushort *ramp;
    int nBurned;
    int x;
    int y;
    int row;
    int savedX;
    int savedY;
    int savedXScale;
    int savedYScale;
    int i;

    frame = GOB_GetFrame((GXObject *)obj);
    if (frame == NULL) {
        return 0;
    }
    plut = GOB_StartWorkPlut(obj);
    obj->gob_plut = plut;
    obj->gob_yScale -= FIXED(1) / 256;
    if (obj->brn_nColours != MAX_BURNED_COLOURS) {
        obj->brn_nColours++;
    }
    if (paletteSet == 0 && (UTL_ReallyRandom32() & 7) == 0) {
        y = obj->gob_ypos + obj->brn_centreY + GEX_POS(7) - GEX_POS(UTL_ReallyRandom32() & 15);
        x = obj->gob_xpos + obj->brn_centreX + GEX_POS(7) - GEX_POS(UTL_ReallyRandom32() & 15);
        ember = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
        if (ember != NULL) {
            ember->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            ember->gob_maxxVel = SPEED_NO_LIMIT;
            ember->gob_xVel = (UTL_ReallyRandom32() & 15) * GEX_POS(0.5) - GEX_POS(3.5);
            ember->gob_maxyVel = SPEED_NO_LIMIT;
            ember->gob_yVel = -UTL_ReallyRandom(GEX_POS(4));
            ember->gob_yAccl = GEX_POS(0.25);
            ember->gob_currentFrameGroup = GXA_BURN_PUFF;
            ember->prt_ticksPerFrame = 6;
            ember->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
            if ((obj->gob_flags2 & OB2_SCALED_DRAW) != 0) {
                ember->gob_flags2 |= OB2_SCALED_DRAW;
            }
            GOB_PutObjectInfrontOfObject((GXObject *)ember, (GXObject *)obj);
        }
    }
    if (frame->gxfrm_images != NULL && frame->gxfrm_images[0] != NULL) {
        image = frame->gxfrm_images[0];
        nBurned = obj->brn_nColours;
        ramp = apBurnPalettes[paletteSet] + obj->brn_step + PLUT_HEADER;
        if (ramp[nBurned] == COLOUR_LIST_END) {
            /* The ramp is used up: the object is gone */
            if ((obj->gob_flags2 & OB2_KEEP_BURNED) == 0) {
                GOB_RemoveAnyObject((GXObject *)obj);
            }
            return 1;
        }
        if (PLUT_KIND(image->gximg_plut) == PLUT_IS_16) {
            plut[0] = 0;
            for (i = 1; i < max(nBurned, 16); i++) {
                plut[i] = i < nBurned ? ramp[i - 1] : image->gximg_plut[i];
            }
        }
        else {
            /* 256 colours: 8 rows of 32, the first colours of each row burn */
            plut = &auBurnPlut[PLUT_HEADER];
            PLUT_MarkAsNew(plut, PLUT_IS_256);
            obj->gob_plut = plut;
            for (row = 0; row < 256; row += MAX_BURNED_COLOURS) {
                for (i = 0; i < MAX_BURNED_COLOURS; i++) {
                    plut[row + i] = i < nBurned ? ramp[i] : image->gximg_plut[row + i];
                }
            }
            plut[0] = 0;
        }
        if ((obj->gob_flags2 & OB2_SCALED_DRAW) == 0) {
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        }
        else {
            savedX = obj->gob_xpos;
            savedY = obj->gob_ypos;
            savedXScale = obj->gob_xScale;
            savedYScale = obj->gob_yScale;
            ZOOM_ApplyToObjectShifted((GXObject *)obj);
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_xpos = savedX;
            obj->gob_ypos = savedY;
            obj->gob_xScale = savedXScale;
            obj->gob_yScale = savedYScale;
        }
    }
    obj->brn_step++;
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

/* Up to 3 flames in one hit area */
static void FireBreathAddFlames(BurningObj *victim, GXHitArea *area)
{
    Particle *flame;
    int left;
    int right;
    int top;
    int bottom;
    int width;
    int height;
    int nFlames;
    int x;
    int y;

    left = area->gxha_left;
    right = area->gxha_right;
    if ((victim->gob_flags & OB_FLIPX) != 0) {
        left = -area->gxha_right;
        right = -area->gxha_left;
    }
    top = area->gxha_top;
    bottom = area->gxha_bottom;
    if ((victim->gob_flags & OB_FLIPY) != 0) {
        top = -area->gxha_bottom;
        bottom = -area->gxha_top;
    }
    width = GEX_POS_PIXEL(right - left + 1);
    height = GEX_POS_PIXEL(bottom - top + 1);
    nFlames = min((height + 8) * (width + 8) / 64, 3);
    for (; nFlames > 0; nFlames--) {
        y = victim->gob_ypos + top + GEX_POS(UTL_ReallyRandom(height) + 5);
        x = victim->gob_xpos + left + GEX_POS(UTL_ReallyRandom(width));
        flame = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
        if (flame != NULL) {
            flame->gob_flags |= OB_ALLOWYCHANGE;
            flame->gob_maxxVel = victim->gob_maxxVel;
            flame->gob_maxyVel = INT_MAX;
            flame->gob_yVel = GEX_POS(-0.1875);
            flame->gob_currentFrameGroup = GXA_FLAMES;
            flame->gob_currentFrameIndex = UTL_ReallyRandom32() & 7;
            flame->prt_ticksPerFrame = 3;
            flame->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
            GOB_PutObjectInfrontOfObject((GXObject *)flame, (GXObject *)victim);
        }
    }
}

/* 0x432390
   Fire breath hits something: burns it if it has OB_BREATH_KILLS */
void FireBreathClid(Breath *obj, CollideInfo *clid)
{
    BurningObj *victim;
    GXObFrame *frame;
    GXHitArea *area;
    int areaType;
    int angle;

    /* Must touch a hit area and be below the contour */
    if (clid->cld_small == 0 || CLD_CheckAboveContour((GXObject *)obj, clid) != 0) {
        return;
    }
    areaType = HIT_AREA_TYPE(obj->gob_phaClidWith);
    if (areaType == HA_BODY || areaType == HA_VULNERABLE) {
        /* Only hit areas 0 and 2 can be burned */
        victim = (BurningObj *)obj->gob_pgobClidWith;
        victim->gob_flags2 |= OB2_EVENT_FLAMED;
        if ((victim->gob_flags & OB_BREATH_KILLS) != 0 && (victim->gob_flags2 & OB2_NOT_BURNED) == 0) {
            /* Direction of the flight, in steps of 1/8 turn */
            angle = GEX_ANGLE_STEP(obj->gob_angle) + ((obj->gob_flags & OB_FLIPX) != 0 ? DEGREES(270) : DEGREES(90));
            angle = GEX_ANGLE_FLOOR_45(angle);
            GOB_MakeSoundDefault((GXObject *)obj, SFX_BURN);
            GOB_AddObjectScore((GXObject *)victim, 0, 0);
            BurnObjectTree(victim, angle);
        }
        /* Flames from every hit area, unless it does not burn after all */
        if ((victim->gob_flags & OB_BREATH_KILLS) != 0 && (victim->gob_flags2 & OB2_NOT_BURNED) == 0) {
            frame = GOB_GetFrame((GXObject *)victim);
            if (frame != NULL && frame->gxfrm_hitAreas != NULL) {
                for (area = frame->gxfrm_hitAreas; area->gxha_left != HIT_AREA_END; area++) {
                    FireBreathAddFlames(victim, area);
                }
            }
        }
    }
    BreathSpawnPuffs(obj, 0);
    GOB_RemoveObject((GXObject *)obj);
}

/* 0x432650
   Electric breath (type 94): frame group, random timers */
void ElectricBreathInit(Breath *obj, int bRemoved)
{
    obj->gob_currentFrameGroup = GXA_ELECTRIC_BREATH;
    obj->gob_removeDist = GEX_POS(32);
    obj->gob_oldContourDist = GEX_POS(-10);
    obj->brt_nLookBack = 2;
}

/* 0x432680
   Electric breath: flies on, disappears at a wall or on the ground */
void ElectricBreathDoit(Breath *obj)
{
    Particle *spark;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        GOB_MoveX((GXObject *)obj);
        GOB_MoveY((GXObject *)obj);
        /* Hit a wall: one spinning spark, and it is gone */
        if (BreathCheckWalls(obj) != 0) {
            spark = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
            if (spark != NULL) {
                spark->gob_currentFrameGroup = GXA_ELECTRIC_SPARK;
                spark->prt_ticksLeft = 6;
                spark->prt_spin = FIXED(50);
                spark->prt_effects = PTF_40 | PTF_SPIN;
                spark->gob_xScale = FIXED(0.5);
                spark->gob_yScale = FIXED(0.5);
                spark->gob_angle = FIXED(1);
                spark->gob_pixc = PIXC_SPARK;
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
    GOB_ResetPlatformHit((GXObject *)obj);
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
    memset(&spark, 0, sizeof(spark));
    spark.gob_xpos = obj->shk_sparkX + obj->gob_xpos;
    spark.gob_currentFrameIndex = 0;
    spark.gob_currentFrameGroup = GXA_ELECTRIC_SPARK;
    spark.gob_ypos = obj->gob_ypos + obj->shk_sparkY;
    spark.gob_flags = 0;
    spark.gob_angle = 0;
    spark.gob_objectLoadData = pPlayerObjectLoadData;
    spark.gob_pixc = PIXC_SPARK;
    spark.gob_plut = &auShockPlutWhite[PLUT_HEADER];
    spark.gob_xScale = FIXED(1);
    spark.gob_yScale = FIXED(1);
    if (obj->shk_bInvert == 0) {
        spark.gob_plut = &auShockPlutBlack[PLUT_HEADER];
    }
    /* A spark in the opposite colour */
    GOB_DisplayObject(&spark);
    /* Every 4th tick in its own colours */
    if ((obj->shk_ticksLeft & 3) == 0) {
        obj->gob_plut = NULL;
    }
    else {
        obj->gob_plut = &auShockPlutBlack[PLUT_HEADER];
        if (obj->shk_bInvert == 0) {
            obj->gob_plut = &auShockPlutWhite[PLUT_HEADER];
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
            areaType = HIT_AREA_TYPE(obj->gob_phaClidWith);
            if (areaType == HA_VULNERABLE || areaType == HA_BODY) {
                target = obj->gob_pgobClidWith;
                if ((target->gob_flags & OB_BREATH_KILLS) != 0) {
                    GOB_MakeSoundDefault(target, SFX_ELECTRIC_HIT);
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
void IceBreathInit(Breath *obj, int bRemoved)
{
    int random;

    obj->gob_currentFrameGroup = GXA_ICE_BREATH;
    random = UTL_ReallyRandom(4);
    obj->gob_removeDist = GEX_POS(32);
    obj->gob_oldContourDist = GEX_POS(-10);
    obj->brt_nLookBack = 2;
    obj->brt_puffTimer = random + 2;
}

/* 0x432AB0
   Ice breath: flies on, disappears at a wall or on the ground */
void IceBreathDoit(Breath *obj)
{
    Particle *puff;
    int x;
    int y;

    GOB_SaveOldState((GXObject *)obj);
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
        /* Leaves a puff behind every few ticks */
        obj->brt_puffTimer--;
        if (obj->brt_puffTimer == 0) {
            obj->brt_puffTimer = UTL_ReallyRandom(4) + 2;
            y = obj->gob_ypos - obj->gob_yVel * 2 + GEX_POS(UTL_ReallyRandom(7) - 3);
            x = obj->gob_xpos - obj->gob_xVel * 2 + GEX_POS(UTL_ReallyRandom(7) - 3);
            puff = (Particle *)GOB_AddObject(OBT_PARTICLE, x, y, pPlayerObjectLoadData);
            if (puff != NULL) {
                /* The puff drifts on with 1/8 of the speed */
                puff->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
                puff->gob_maxxVel = SPEED_NO_LIMIT;
                puff->gob_xVel = obj->gob_xVel >> 3;
                puff->gob_maxyVel = SPEED_NO_LIMIT;
                puff->gob_yVel = obj->gob_yVel >> 3;
                puff->gob_currentFrameGroup = GXA_ICE_SPARKLE;
                puff->prt_ticksPerFrame = 3;
                puff->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
                GOB_PutObjectInfrontOfObject((GXObject *)puff, (GXObject *)obj);
            }
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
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
    CLD_AddObjectCollision((GXObject *)obj, obj->gob_ClidPriority, CLD_TYPE(obj->frz_flags), obj->gob_pCheckClidFunc);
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
    int framesLeft;

    GOB_SaveOldState((GXObject *)obj);
    if (obj->ibl_ticksLeft == 0) {
        GOB_MakeSoundDefault((GXObject *)obj, SFX_ICE_BREAKS);
        IceBlockSpawnShards(obj);
        UnfreezeWholeObject(obj->ibl_pFrozen);
        GOB_RemoveObject((GXObject *)obj);
    }
    else {
        framesLeft = obj->ibl_ticksLeft - 1;
        obj->ibl_ticksLeft = framesLeft;
        if (framesLeft < ICE_BLOCK_SHAKE_TICKS) {
            obj->ibl_pFrozen->gob_xpos += (framesLeft & 1) == 0 ? GEX_POS(-1) : GEX_POS(1);
            if (obj->ibl_bCrackSound != 0) {
                obj->ibl_bCrackSound = 0;
                GOB_MakeSoundDefault((GXObject *)obj, SFX_ICE_BOUNCES);
            }
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x432E60
   Shards of the ice block */
void IceBlockSpawnShards(IceBlock *obj)
{
    Particle *shard;
    int time;
    int n;

    /* Every shard disappears 2 ticks before the last one */
    time = 25;
    for (n = 0; n < NUM_ICE_SHARDS; n++) {
        obj->ibl_bCrackSound = UTL_ReallyRandom(4) + 2;
        shard = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos, obj->gob_ypos, pPlayerObjectLoadData);
        if (shard != NULL) {
            shard->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            shard->gob_maxxVel = SPEED_NO_LIMIT;
            shard->gob_xVel = aIceShardVel[n].x;
            shard->gob_maxyVel = SPEED_NO_LIMIT;
            shard->gob_yVel = aIceShardVel[n].y;
            shard->gob_yAccl = GEX_POS(0.375);
            shard->gob_currentFrameGroup = GXA_ICE_BLOCK;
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
        GOB_MakeSoundDefault((GXObject *)obj, SFX_ICE_BREAKS);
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
    int middle;

    if (clid->cld_small != 0) {
        if (HIT_AREA_TYPE(obj->gob_phaClidWith) == HA_ATTACK) {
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
                middle = fi.fi_left + ((fi.fi_right - fi.fi_left) >> 1);
                if ((M1_GetAttributeFlagsAt(middle, fi.fi_top) & TIL_SOLID) != 0) {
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
    obj->gob_pixc = PIXC_GLOW;
    plut = obj->gob_plut;
    obj->gob_plut = &auFrozenPlut[PLUT_HEADER];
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
    Particle *splinter;
    GXObject *victim;
    FrameInfo fi;
    int areaType;
    bool bFrozen;
    int i;

    if (clid->cld_small == 0 || CLD_CheckAboveContour((GXObject *)obj, clid) != 0) {
        return;
    }
    bFrozen = false;
    areaType = HIT_AREA_TYPE(obj->gob_phaClidWith);
    victim = obj->gob_pgobClidWith;
    if ((areaType == HA_BODY || areaType == HA_VULNERABLE) && (victim->gob_flags & OB_BREATH_KILLS) != 0) {
        bFrozen = true;
        SND_VoicePlay(VS_FROZE_SOMEBODY);
        GOB_MakeSoundDefault(victim, SFX_FREEZE);
        FreezeWholeObject(victim);
        /* The breath object becomes the ice block, in the middle of the target */
        obj->gob_xpos = victim->gob_xpos;
        obj->gob_ypos = victim->gob_ypos - GEX_POS(45);
        if (CLD_ComputeAngleEdges(victim, &fi) != 0) {
            obj->gob_xpos = fi.fi_left + (fi.fi_right - fi.fi_left + 1) / 2;
            obj->gob_ypos = fi.fi_top + (fi.fi_bottom - fi.fi_top + 1) / 2;
        }
        obj->gob_doitFunc = (ObjectFunc *)IceBlockDoit;
        obj->gob_drawFunc = (ObjectFunc *)IceBlockDraw;
        obj->gob_clidFunc = (ObjectClidFunc *)IceBlockClid;
        obj->gob_currentFrameGroup = GXA_ICE_BLOCK;
        obj->gob_currentFrameIndex = 0;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
        obj->gob_angle = 0;
        obj->gob_plut = NULL;
        obj->gob_pixc = PIXC_ICE;
        obj->ibl_bCrackSound = 1;
        obj->ibl_pFrozen = victim;
        obj->ibl_ticksLeft = 4 * TICKS_PER_SECOND;
        /* Draw the block in front of the target and its children */
        if (victim->gob_type != OBT_LEAST_FAVORITE_MARTIAN) {
            while (victim->gob_child != NULL) {
                victim = victim->gob_child;
            }
        }
        GOB_PutObjectInfrontOfObject((GXObject *)obj, victim);
        /* From now on Gex can stand on it */
        CLD_SetObjectCollisionType((GXObject *)obj, CLD_TYPE(OB_CLD_PLATFORM));
    }
    /* Splinters fly away */
    for (i = 0; i < 8; i++) {
        splinter = (Particle *)GOB_AddObject(OBT_PARTICLE, obj->gob_xpos + aIcePieces[i].x,
                                             obj->gob_ypos + aIcePieces[i].y, pPlayerObjectLoadData);
        if (splinter != NULL) {
            splinter->gob_flags |= OB_ALLOWYCHANGE | OB_ALLOWXCHANGE;
            splinter->gob_maxxVel = SPEED_NO_LIMIT;
            splinter->gob_xVel = aIcePieces[i].xVel;
            splinter->gob_maxyVel = SPEED_NO_LIMIT;
            splinter->gob_yVel = aIcePieces[i].yVel;
            splinter->gob_currentFrameGroup = GXA_ICE_SPARKLE;
            splinter->prt_ticksPerFrame = 3;
            splinter->prt_effects = PTF_REMOVE_AT_END | PTF_ANIMATED;
            GOB_PutObjectInfrontOfObject((GXObject *)splinter, (GXObject *)obj);
        }
    }
    if (!bFrozen) {
        GOB_RemoveObject((GXObject *)obj);
    }
}

/* 0x433370
   Empty on PC; called when breath type 369 hits something */
void Breath369OnHit(void)
{
}

/* 0x433380
   Breath type 369: frame group, random timers */
void Breath369Init(Breath *obj, int bRemoved)
{
    int random;

    obj->gob_currentFrameGroup = GXA_FIRE_BREATH;
    random = UTL_ReallyRandom(5);
    obj->brt_nLookBack = 2;
    obj->gob_removeDist = REMOVE_DIST_NEVER;
    obj->brt_puffTimer = random + 1;
}

/* 0x4333C0
   Breath type 369: flies on, disappears at a wall or on the ground */
void Breath369Doit(Breath *obj)
{
    GOB_SaveOldState((GXObject *)obj);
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
    GOB_ResetPlatformHit((GXObject *)obj);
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
        areaType = above == 0 ? HIT_AREA_TYPE(obj->gob_phaClidWith) : HA_IGNORED;
        if (areaType != HA_IGNORED) {
            if (areaType == HA_VULNERABLE || areaType == HA_BODY) {
                obj->gob_pgobClidWith->gob_flags2 |= OB2_EVENT_FLAMED;
                Breath369OnHit();
            }
            GOB_RemoveObject((GXObject *)obj);
        }
    }
}
