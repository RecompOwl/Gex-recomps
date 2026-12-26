#include "gex.h"

/* Slopes 24 pixels in front of a Gex who crawls straight: the wall bends towards him (inside) or away from him (outside) */
typedef struct CrawlCorner {
    E_TILE ccn_inside45;
    E_TILE ccn_outside45;
} CrawlCorner;

static const CrawlCorner aCrawlCorners[16] = {
    [ORIENT(0)] = {TIL_WALL | TIL_CEIL_SOLID_TL, TIL_WALL | TIL_SLOPE_UP_L},
    [ORIENT(90)] = {TIL_WALL | TIL_CEIL_SOLID_TR, TIL_WALL | TIL_CEIL_SOLID_TL},
    [ORIENT(180)] = {TIL_WALL | TIL_SLOPE_UP_R, TIL_WALL | TIL_CEIL_SOLID_TR},
    [ORIENT_FLIPPED | ORIENT(0)] = {TIL_WALL | TIL_CEIL_SOLID_TR, TIL_WALL | TIL_SLOPE_UP_R},
    [ORIENT_FLIPPED | ORIENT(180)] = {TIL_WALL | TIL_SLOPE_UP_L, TIL_WALL | TIL_CEIL_SOLID_TL},
    [ORIENT_FLIPPED | ORIENT(270)] = {TIL_WALL | TIL_CEIL_SOLID_TL, TIL_WALL | TIL_CEIL_SOLID_TR}};

/* Another object is in the way: Gex climbs onto it */
static bool PlayerCrawlOntoObject(GXPlayer *player, const Direction *head)
{
    E_PLATSIDE side;

    if (head->y > 0) {
        return false;
    }
    if (head->y < 0) {
        side = PLS_BOTTOM;
    }
    else {
        side = head->x > 0 ? PLS_LEFT : PLS_RIGHT;
    }
    if (pTouchedSolid == NULL || iTouchedSolidSide != side) {
        return false;
    }
    pClimbObject = pTouchedSolid;
    StartPlayerSideInside90TransOnObject(player, head->x != 0, head->y != 0);
    return true;
}

/* On a slope of 45 degrees. ahead: the tile 24 pixels in front of Gex. True = he can go on */
static bool PlayerCrawlOnSlope(GXPlayer *player, E_TILE ahead, E_TILE slope)
{
    if (ahead == TIL_WALL) {
        InitPlayerSideInside45Trans(player);
        return false;
    }
    if (ahead == 0) {
        InitPlayerSideOutside45Trans(player);
        return false;
    }
    return ahead == slope;
}

/* Up a wall or along a ceiling. beside: the tile next to the one ahead, on the side of Gex. True = he can go on */
static bool PlayerCrawlUp(GXPlayer *player, E_TILE ahead, E_TILE beside, bool bCeiling)
{
    if (beside == TIL_WALL) {
        StartPlayerSideInside90Trans(player, SNAP_TO_TILE, SNAP_TO_TILE);
        return false;
    }
    if (ahead == 0) {
        /* The wall ends: onto its top, or round the corner of the ceiling */
        if (bCeiling) {
            InitPlayerSideOutside90Trans(player);
        }
        else {
            InitPlayerSideGetup(player);
        }
        return false;
    }
    return true;
}

/* Down a wall. xAway: 1 pixel away from it. True = he can go on */
static bool PlayerCrawlDown(GXPlayer *player, E_TILE ahead, int xAway, int newY)
{
    E_TILE beside;
    int probeY;
    int height;
    int dist;

    probeY = newY + GEX_POS(24);
    if (ahead == 0) {
        /* The wall ends: round the corner, unless a floor is there */
        beside = M1_GetSolidFlagsAt(pLevData, xAway, probeY);
        if (beside != TIL_WALL && beside != TIL_SOLID &&
            GOB_GetBlockAddress(pLevData, player->gob_xpos, probeY)->blk_contourID == 0) {
            InitPlayerSideOutside90Trans(player);
        }
        return false;
    }
    /* A floor below: 24 pixels ahead, or closer */
    height = PlayerFloorHeightAt(xAway, probeY);
    if (height != 0 && height - GEX_POS(1) <= GEX_POS_WHOLE_IN_TILE(probeY)) {
        StartPlayerSideInside90TransFromFloor(player);
        return false;
    }
    height = PlayerFloorHeightAt(xAway, newY - GEX_POS(8));
    if (height != 0) {
        dist = newY - GEX_POS_TILE_START(newY - GEX_POS(8)) - height + GEX_POS(25);
        if (dist > 0 && dist < GEX_POS(16)) {
            StartPlayerSideInside90TransFromFloor(player);
            return false;
        }
    }
    return true;
}

/* Straight up, down or along a ceiling. True = Gex can go on */
static bool PlayerCrawlStraight(GXPlayer *player, uint orient, int newX, int newY)
{
    const Direction *head;
    const CrawlCorner *corner;
    E_TILE ahead;
    E_TILE beside;
    int probeX;
    int probeY;
    int xAway;

    head = &aDirections[ORIENT_EIGHTH(orient)];
    if (PlayerCrawlOntoObject(player, head)) {
        return false;
    }
    probeX = newX + head->x * GEX_POS(24);
    probeY = newY + head->y * GEX_POS(24);
    ahead = M1_GetSolidFlagsAt(pLevData, probeX, probeY);
    corner = &aCrawlCorners[orient];
    if (ahead == (TIL_WALL | TIL_INSIDE_CORNER)) {
        StartPlayerSideInside90Trans(player, SNAP_TO_TILE, SNAP_TO_TILE);
        return false;
    }
    if (ahead == corner->ccn_inside45) {
        InitPlayerSideInside45Trans(player);
        return false;
    }
    if (ahead == corner->ccn_outside45) {
        InitPlayerSideOutside45Trans(player);
        return false;
    }
    /* Nothing fits a TIL_NO_CORNER tile: Gex stops */
    if (ahead != TIL_WALL && ahead != 0) {
        return false;
    }
    if (head->x != 0) {
        beside = M1_GetSolidFlagsAt(pLevData, probeX, player->gob_ypos + GEX_POS(1));
        return PlayerCrawlUp(player, ahead, beside, true);
    }
    /* 1 pixel away from the wall */
    xAway = player->gob_xpos;
    xAway += orient == ORIENT(0) || orient == (ORIENT_FLIPPED | ORIENT(180)) ? GEX_POS(1) : GEX_POS(-1);
    if (head->y > 0) {
        return PlayerCrawlDown(player, ahead, xAway, newY);
    }
    beside = M1_GetSolidFlagsAt(pLevData, xAway, probeY);
    return PlayerCrawlUp(player, ahead, beside, false);
}

/* 0x36168
   SideCrawl: Gex crawls in the direction of his head, 5 pixels a tick, 7 with run. The tile 24 pixels ahead decides: go
   on, or start a corner transition. The other direction turns him round. Upright he stands up */
void PlayerSideCrawl(GXPlayer *player)
{
    const Direction *head;
    E_TILE ahead;
    uint orient;
    int speed;
    int newX;
    int newY;
    bool bGoesOn;

    PlayerRecordCrushSide(player);
    orient = PlayerGetOrientation(player);
    /* Jump, script, or off the wall: leap off */
    if (abPadPressed.jump != 0 || bScriptNoCrawl != 0 ||
        (orient != LOOKS_LEFT && orient != LOOKS_RIGHT && PlayerCheckStillOnWall(player) == 0)) {
        InitPlayerSideJump(player);
        return;
    }
    if (abPadPressed.tongue != 0) {
        InitPlayerSideTongueLash(player);
        return;
    }
    if (abPadPressed.tail != 0) {
        InitPlayerSideSpin(player);
        return;
    }
    /* Upright on a floor */
    if (orient == LOOKS_LEFT) {
        InitPlayerStand(player);
        return;
    }
    if (orient == LOOKS_RIGHT) {
        InitPlayerDuck(player);
        return;
    }
    head = &aDirections[ORIENT_EIGHTH(orient)];
    if (!PAD_IsHeldTowards(head->x, head->y)) {
        if (PAD_IsHeldTowards(-head->x, -head->y)) {
            InitPlayerSideUTurn(player);
        }
        else {
            PlayerAnimateSideWait(player);
        }
        return;
    }
    speed = abPadHeld.run == 0 ? GEX_POS(5) : GEX_POS(7);
    newX = player->gob_xpos + head->x * speed;
    newY = player->gob_ypos + head->y * speed;
    if (head->x != 0 && head->y != 0) {
        ahead = M1_GetSolidFlagsAt(pLevData, newX + head->x * GEX_POS(24), newY + head->y * GEX_POS(24));
        bGoesOn = PlayerCrawlOnSlope(player, ahead, aCrawlProbes[orient].flags);
    }
    else {
        bGoesOn = PlayerCrawlStraight(player, orient, newX, newY);
    }
    if (bGoesOn) {
        player->gob_xpos = newX;
        player->gob_ypos = newY;
        PlayerAnimateSideCrawl(player);
    }
}
