/* The functions of the developers. They are still in the game: a code on the pause screen switches them on, most of
   them are on the second pad. Two more, a longer delay per tick and a cursor, need arguments that only the developers
   could give:

     pad 1  X + direction      Gex flies, pad 2 left and right change his speed
            X + P              Gex dies
            right shift        saves the picture in a file (another code)
     pad 2  jump               next power-up
            run                holds the camera; with a direction Gex grows and shrinks
            tail               with a direction the whole picture grows and shrinks, with jump it turns
            tongue             the platforms spin (works without the code)
            right shift        next debug level: more and more information on the screen */
#include "gex.h"

#define FLY_SPEED_STEP GEX_POS(1)
#define MAX_FLY_SPEED GEX_POS(256)
#define HIGHEST_FLY_Y GEX_POS(-1024)
#define CAMERA_FLY_SPEED GEX_POS(16)
#define GEX_SCALE_STEP (FIXED(1) / 64)
#define PICTURE_SCALE_STEP (FIXED(1) / 256)
#define PICTURE_ANGLE_STEP 1
#define PICTURE_ANGLE_FAST_STEP 8

/* iDebugLevel */
#define DEBUG_LEVEL_TIME 1
#define DEBUG_LEVEL_NUMBERS 2
#define DEBUG_LEVEL_CONTOURS 4
#define DEBUG_LEVEL_ATTRIBUTES 5
#define NUM_DEBUG_LEVELS 6

#define DEBUG_COLUMN_1 GEX_POS(32)
#define DEBUG_COLUMN_2 GEX_POS(192)

#define COLOUR_CONTOUR 0x03e0 /* RGB555: green */
#define COLOUR_THICK_CONTOUR 0x01e0
#define COLOUR_SOLID_TILE 0x01e0
#define COLOUR_CORNER_TOP_LEFT 0x7c00
#define COLOUR_CORNER_TOP_RIGHT 0x1c00
#define COLOUR_CORNER_BOTTOM_RIGHT 0x0c00
#define COLOUR_CORNER_BOTTOM_LEFT 0x0c63

/* What DEBUG_DrawContours draws, the run button of pad 2 changes it */
enum {
    CONTOURS_THIN,
    CONTOURS_THICK,
    CONTOURS_AND_SOLID_TILES,
    NUM_CONTOUR_MODES
};

/* 0x792BC */
static const char *const apszPlayerStateNames[] = {
    "Stand", "RezInFromPortal", "RezPortal", "TailBounce", "BounceFall", "BounceRise", "Lookup", "RunTurn", "RunTurnStop",
    "Slide45", "Push", "OldMan", "StandJump", "Fall", "RunJump", "RunFall", "Falling", "JumpTailWhack", "JumpTongueLash",
    "JumpSwallow", "JumpTongueLashUp", "Walk", "Run", "Skid", "RunSkid", "RunSkidding", "RunSkidStop", "Turn", "TailSlash",
    "Ducking", "Duck", "DuckTongueLash", "DuckSwallow", "DuckSpin", "DuckSpinAround", "DuckUnspin", "UnDucking",
    "TongueLash", "Swallow", "TongueUp", "Slide45Jump", "StandJumpStart", "StopFall", "RunJumpStart", "RunStopFall",
    "StopFalling", "FaceStick", "FaceTongueLash", "FaceSwallow", "FaceSkew", "FaceTurn", "FaceSpin", "FaceSpinAround",
    "FaceUnspin", "FaceWiggle", "AirToSideCrawl", "AirToFaceCrawl", "FaceCrawlToAir", "SideTongueLash",
    "SideTongueLash90", "SideSwallow", "SideCrawl", "SideInside45Trans", "SideInside45TransBackward",
    "SideOutside45Trans", "SideOutside45TransBackward", "SideInside90Trans", "SideInside90TransBackward",
    "SideOutside90Trans", "SideOutside90TransBackward", "SideGetup", "SideUTurn", "SideSpin", "SideSpinAround",
    "SideUnspin", "SideSlap", "SideTailWhap", "SideJump", "PlatAirToSideCrawl", "PlatSideGetup", "PlatSideCrawl",
    "PlatSideOutside90Trans", "PlatSideOutside90TransBackward", "Launch", "LaunchTailBounce", "StartFromCamera",
    "ShrinkToTube", "GoThruTube", "ComeOutTube", "BounceUnFall"};

static int bDebugMessages;       /* 0x72A64 */
static int bSkewWithStart;       /* 0x72A60: X and a direction: Gex flies */
static int bPad2Rotates;         /* 0x72A68 */
static int bPad2ScalesGex;       /* 0x72A70 */
static int bPad2FreezesScroll;   /* 0x72A74 */
static int bPad2GivesPowerUps;   /* 0x72A78 */
static int bExitWithStartStop;   /* 0x72A7C */
static int bScreenshotsEnabled;  /* 0x7A684 */
static int iSkewStep = GEX_POS(8);     /* 0x7A270 */
static int iPad2PowerUp;               /* 0x7A4C0: E_POWERUP, the last one */
static int iPad2ScaleX = FIXED(1);     /* 0x72BB4 */
static int iPad2ScaleY = FIXED(1);     /* 0x72BB8 */
static int iPad2Angle;                 /* 256 = 360 degrees */
static int iContourDrawPhase;          /* 0x7D254: CONTOURS_... */
static uint uLogicTime;                /* microseconds of this tick for the game and for drawing the cels */
static uint uCelTime;
static uint uTickStart;
static uint uCelStart;
static uint uFrameStartVbl;

void DEV_Enable(void)
{
    bDebugMessages = 1;
    bPad2Rotates = 1;
    bPad2ScalesGex = 1;
    bSkewWithStart = 1;
    bExitWithStartStop = 1;
    bPad2GivesPowerUps = 1;
    bPad2FreezesScroll = 1;
}

bool DEV_IsEnabled(void)
{
    return bDebugMessages != 0;
}

void DEV_EnableScreenshots(void)
{
    bScreenshotsEnabled = 1;
}

/* X without the tongue button: Gex flies through everything. true = the rest of his tick is left out */
bool DEV_FlyPlayer(GXPlayer *player)
{
    if (bSkewWithStart == 0 || abPadHeld.stop == 0 || abPadHeld.tongue != 0) {
        return false;
    }
    player->gob_xVel = 0;
    if (abPad2Held.left != 0) {
        iSkewStep -= FLY_SPEED_STEP;
    }
    if (abPad2Held.right != 0) {
        iSkewStep += FLY_SPEED_STEP;
    }
    iSkewStep = min(max(iSkewStep, -MAX_FLY_SPEED), MAX_FLY_SPEED);
    iCamMaxXSpeed = iSkewStep;
    iCamMaxYSpeed = iSkewStep;
    if (abPadHeld.left != 0) {
        player->gob_xpos -= iSkewStep;
    }
    if (abPadHeld.right != 0) {
        player->gob_xpos += iSkewStep;
    }
    if (abPadHeld.up != 0) {
        player->gob_ypos -= iSkewStep;
    }
    if (abPadHeld.down != 0) {
        player->gob_ypos += iSkewStep;
    }
    /* The other limits of the map are checked after this. The original has no upper one: the position overflows */
    player->gob_ypos = max(player->gob_ypos, HIGHEST_FLY_Y);
    TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(100), "adder = %08x", (uint)iSkewStep);
    return true;
}

/* Before the state of Gex runs */
void DEV_UpdatePlayer(GXPlayer *player)
{
    if (bExitWithStartStop != 0 && abPadHeld.stop != 0 && abPadHeld.pause != 0) {
        PlayerKill();
    }
    if (bPad2ScalesGex != 0 && abPad2Held.run != 0 && (bSkewWithStart == 0 || abPadHeld.stop == 0)) {
        if (abPad2Held.left != 0) {
            player->gob_xScale -= GEX_SCALE_STEP;
        }
        if (abPad2Held.right != 0) {
            player->gob_xScale += GEX_SCALE_STEP;
        }
        if (abPad2Held.up != 0) {
            player->gob_yScale -= GEX_SCALE_STEP;
        }
        if (abPad2Held.down != 0) {
            player->gob_yScale += GEX_SCALE_STEP;
        }
    }
}

/* The next kind with each press */
void DEV_GivePowerUp(void)
{
    if (bPad2GivesPowerUps == 0 || abPad2Pressed.jump == 0 || abPad2Held.tail != 0) {
        return;
    }
    iPad2PowerUp++;
    if (iPad2PowerUp == PU_FULL_HEALTH) {
        iPad2PowerUp = PU_EXTRA_LIFE;
    }
    bPowerUpAnimPending = 1;
    iActivatingPowerUp = iPad2PowerUp;
    PlayerStartPowerUpAnim();
}

/* After the camera got its speed for the state of Gex */
void DEV_SetCameraSpeed(void)
{
    if (bPad2FreezesScroll != 0 && abPad2Held.run != 0) {
        iCamMaxXSpeed = 0;
        iCamMaxYSpeed = 0;
    }
    if (bSkewWithStart != 0 && abPadHeld.stop != 0) {
        iCamMaxXSpeed = CAMERA_FLY_SPEED;
        iCamMaxYSpeed = CAMERA_FLY_SPEED;
    }
}

/* Turns and scales all cels of this tick around the middle of the screen while the tail button of pad 2 is held */
void DEV_RotatePicture(void)
{
    if (bPad2Rotates == 0 || abPad2Held.tail == 0) {
        return;
    }
    if (abPad2Held.jump == 0) {
        if (abPad2Held.up != 0) {
            iPad2ScaleY -= PICTURE_SCALE_STEP;
        }
        if (abPad2Held.down != 0) {
            iPad2ScaleY += PICTURE_SCALE_STEP;
        }
        if (abPad2Held.left != 0) {
            iPad2ScaleX -= PICTURE_SCALE_STEP;
        }
        if (abPad2Held.right != 0) {
            iPad2ScaleX += PICTURE_SCALE_STEP;
        }
    }
    else {
        if (abPad2Held.left != 0) {
            iPad2Angle -= PICTURE_ANGLE_STEP;
        }
        if (abPad2Held.right != 0) {
            iPad2Angle += PICTURE_ANGLE_STEP;
        }
        if (abPad2Held.up != 0) {
            iPad2Angle -= PICTURE_ANGLE_FAST_STEP;
        }
        if (abPad2Held.down != 0) {
            iPad2Angle += PICTURE_ANGLE_FAST_STEP;
        }
        iPad2Angle &= 255;
    }
    M1_RotateAndScalePicture(SCREEN_MIDDLE_X, SCREEN_MIDDLE_Y, iPad2Angle, iPad2ScaleX, iPad2ScaleY);
}

void DEV_StartTick(void)
{
    uTickStart = SYS_GetMicroseconds();
}

void DEV_StartCels(void)
{
    uCelStart = SYS_GetMicroseconds();
}

void DEV_EndCels(void)
{
    uCelTime = SYS_GetMicroseconds() - uCelStart;
}

/* The next debug level with each press. After the last one: switches parallax and tiles off and on, one after the
   other */
static void DEV_ChangeDebugLevel(void)
{
    if (bDebugMessages == 0 || abPad2Pressed.rightShift == 0) {
        return;
    }
    iDebugLevel++;
    if (iDebugLevel < NUM_DEBUG_LEVELS) {
        return;
    }
    iDebugLevel = 0;
    if (bParallaxEnabled != 0 && bTileDrawingDisabled == 0) {
        bParallaxEnabled = 0;
    }
    else {
        if (bParallaxEnabled == 0 && bTileDrawingDisabled != 0) {
            bParallaxEnabled = 1;
        }
        bTileDrawingDisabled = bTileDrawingDisabled == 0;
    }
}

/* 0x40EF4
   State and position of Gex and the tile where he is */
static void DEBUG_DrawPlayerInfo(void)
{
    const M1Block *block;
    const ushort *cell;
    int x;
    int y;
    int height;

    x = pPlayer->gob_xpos;
    y = pPlayer->gob_ypos;
    TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(43), "pst = %s", apszPlayerStateNames[pPlayer->gob_state]);
    /* Tile and pixels in the tile */
    TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(51), "pos = %04x.%02x,%04x.%02x", (uint)GEX_POS_TILE(x),
                    (uint)GEX_POS_PIXEL(GEX_POS_IN_TILE(x)), (uint)GEX_POS_TILE(y), (uint)GEX_POS_PIXEL(GEX_POS_IN_TILE(y)));
    cell = NULL;
    if (x >= 0 && x < pLevData->lvl_map->rmp_width && y >= 0 && y < pLevData->lvl_map->rmp_height) {
        cell = RM_GetCellAt(pLevData->lvl_map, (uint)x, (uint)y);
    }
    height = GEX_POS(-1);
    if (cell != NULL) {
        block = GOB_GetBlockAddress(pLevData, x, y);
        if (HAS_SURFACE(block->blk_contourID)) {
            height = M1_GetContourHeight(pLevData, block->blk_contourID, x);
        }
    }
    TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(59), "attr = $%02x ($%04x) C=%d P=$%04x",
                    (uint)M1_GetAttributeAt(pLevData, x, y), cell != NULL ? *cell : 0u, GEX_POS_PIXEL(height),
                    cell != NULL ? *cell : 0xffffffffu);
}

/* The texts of this tick, before its cels are drawn */
void DEV_DrawTexts(void)
{
    int logicPercent; /* of a picture of the TV */
    int celPercent;

    uLogicTime = SYS_GetMicroseconds() - uTickStart;
    logicPercent = (int)((uint64_t)uLogicTime * 100 * VBLANKS_PER_SECOND / 1000000);
    celPercent = (int)((uint64_t)uCelTime * 100 * VBLANKS_PER_SECOND / 1000000);
    if (iDebugLevel >= DEBUG_LEVEL_NUMBERS) {
        /* Above this stood the number of free blocks of the memory manager, which is not here any more */
        TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(29), "Obs = %d", nActiveObjects);
        TXT_DrawPrintFP(DEBUG_COLUMN_1, GEX_POS(36), "ftime  = %u", WIN_GetVblanks() - uFrameStartVbl);
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(22), "sx = %d, sy = %d", GEX_POS_PIXEL(iCameraXFloored),
                        GEX_POS_PIXEL(iCameraYFloored));
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(29), "  delay   = %d", VBLANKS_PER_TICK);
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(36), " codetime = %d", logicPercent);
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(43), "  celtime = %d", celPercent);
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(64), "     vsit = %d", iVoiceBufferSituation);
        if (pPlayer != NULL) {
            DEBUG_DrawPlayerInfo();
        }
    }
    if (iDebugLevel >= DEBUG_LEVEL_TIME) {
        TXT_DrawPrintFP(DEBUG_COLUMN_2, GEX_POS(50), "time left = %d", 100 * VBLANKS_PER_TICK - (logicPercent + celPercent));
    }
    uFrameStartVbl = WIN_GetVblanks();
    DEV_ChangeDebugLevel();
}

/* A corner of a tile: the pixel and its neighbours towards the inside */
static void DEBUG_DrawCorner(int x, int y, int dx, int dy, ushort colour)
{
    GFX_PutPixel(x, y, colour);
    GFX_PutPixel(x + dx, y, colour);
    GFX_PutPixel(x, y + dy, colour);
}

/* 0x6F530
   The number of the attribute in each tile that has one */
static void DEBUG_DrawAttributes(M1Level *lev, int x, int y)
{
    const M1Block *block;
    int tileX;
    int tileY;
    int left;
    int top;
    int right;
    int bottom;
    int i;
    int j;

    for (i = 0; i < GEX_POS(SCREEN_HEIGHT + TILE_PIXELS); i += TILE_SIZE) {
        for (j = 0; j < GEX_POS(SCREEN_WIDTH + TILE_PIXELS); j += TILE_SIZE) {
            block = GOB_GetBlockAddress(lev, x + j, y + i);
            if (block->blk_attributeID == 0) {
                continue;
            }
            tileX = j - GEX_POS_WHOLE_IN_TILE(x);
            tileY = i - GEX_POS_WHOLE_IN_TILE(y);
            TXT_DrawPrintFP(tileX + GEX_POS(10), tileY + GEX_POS(12), "%02x", (uint)block->blk_attributeID);
            left = GEX_POS_PIXEL(tileX);
            top = GEX_POS_PIXEL(tileY);
            right = left + TILE_PIXELS - 1;
            bottom = top + TILE_PIXELS - 1;
            DEBUG_DrawCorner(left, top, 1, 1, COLOUR_CORNER_TOP_LEFT);
            DEBUG_DrawCorner(right, top, -1, 1, COLOUR_CORNER_TOP_RIGHT);
            DEBUG_DrawCorner(right, bottom, -1, -1, COLOUR_CORNER_BOTTOM_RIGHT);
            DEBUG_DrawCorner(left, bottom, 1, -1, COLOUR_CORNER_BOTTOM_LEFT);
        }
    }
}

static void DEBUG_DrawColumn(int x, int y, int height, ushort colour)
{
    int i;

    for (i = 0; i < height; i++) {
        GFX_PutPixel(x, y + i, colour);
    }
}

/* 0x6F200
   The surface of the ground */
static void DEBUG_DrawContours(M1Level *lev, int x, int y)
{
    const M1Block *block;
    ushort colour;
    bool bSolid;
    int tileTop;
    int height;
    int column;
    int i;

    if (abPad2Pressed.run != 0) {
        iContourDrawPhase = (iContourDrawPhase + 1) % NUM_CONTOUR_MODES;
    }
    colour = iContourDrawPhase == CONTOURS_THICK ? COLOUR_THICK_CONTOUR : COLOUR_CONTOUR;
    for (i = 0; i < GEX_POS(SCREEN_HEIGHT + TILE_PIXELS); i += TILE_SIZE) {
        tileTop = GEX_POS_PIXEL((int)GEX_POS_TILE_START(y + i) - iCameraYFloored);
        for (column = 0; column < SCREEN_WIDTH; column++) {
            block = GOB_GetBlockAddress(lev, x + GEX_POS(column), y + i);
            bSolid = iContourDrawPhase == CONTOURS_AND_SOLID_TILES &&
                     (aTileAttributes[block->blk_attributeID].til_flags & TIL_SOLID) != 0;
            if (!HAS_SURFACE(block->blk_contourID)) {
                if (bSolid) {
                    DEBUG_DrawColumn(column, tileTop, TILE_PIXELS, COLOUR_SOLID_TILE);
                }
                continue;
            }
            /* 1 = the upper line of the tile, 0 = no ground in this column */
            height = GEX_POS_PIXEL(M1_GetContourHeight(lev, block->blk_contourID, x + GEX_POS(column)));
            if (height == 0) {
                continue;
            }
            height--;
            DEBUG_DrawColumn(column, tileTop + height, iContourDrawPhase == CONTOURS_THICK ? 7 : 1, colour);
            if (bSolid) {
                DEBUG_DrawColumn(column, tileTop + height + 1, TILE_PIXELS - 1 - height, COLOUR_SOLID_TILE);
            }
        }
    }
}

/* Draws over the finished picture */
void DEV_DrawOverlays(void)
{
    if (iDebugLevel >= DEBUG_LEVEL_ATTRIBUTES) {
        DEBUG_DrawAttributes(pLevData, iCameraX, iCameraY);
        CEL_DrawCels();
    }
    if (iDebugLevel >= DEBUG_LEVEL_CONTOURS) {
        DEBUG_DrawContours(pLevData, iCameraX, iCameraY);
    }
}

/* 0x440E8
   Saves the picture that is on the screen. The original writes it into screenNN.img on the computer of the
   developers */
void DEBUG_SaveScreenshot(void)
{
    if (bScreenshotsEnabled != 0 && abPadPressed.rightShift != 0 && abPadPressed.run == 0) {
        VID_SavePicture(GFX_GetPicture(), SCREEN_WIDTH, SCREEN_HEIGHT);
    }
}
