#include "gex.h"

/* The bar with the remotes at the top of the screen: gob_ypos when it is hidden and open, width of a remote */
#define BAR_HIDDEN_Y GEX_POS(-64)
#define BAR_OPEN_Y GEX_POS(24)
#define BAR_SLOT_WIDTH GEX_POS(40)
/* A new remote flies into the bar in this time */
#define BAR_FLY_TICKS 20
/* Frames of the remote symbol that blinks over the picture on a TV */
#define TVF_SYMBOL_BIG 165
#define TVF_SYMBOL_SMALL 151

/* 0x429A00
   Level TV on the map (type 220) for level mtv_level. With MTV_ONLY_WHEN_OPEN only when the level is open */
void MapTvInit(MapTv *obj, int bRemoved)
{
    int level;

    level = obj->mtv_level;
    if (level == LV_NONE) {
        obj->gob_currentFrameIndex = -1;
    }
    else {
        obj->gob_currentFrameIndex = 0;
        if ((obj->mtv_flags & MTV_NO_PICTURE) != 0) {
            obj->gob_currentFrameIndex = -1;
        }
        if ((obj->mtv_flags & (MTV_NO_PICTURE | MTV_ONLY_WHEN_OPEN)) != 0) {
            if ((abLevelProgress[level] & LVP_OPEN) != 0) {
                obj->mtv_flags &= ~MTV_HIDDEN;
            }
            else {
                obj->gob_currentFrameIndex = -1;
                obj->mtv_flags |= MTV_HIDDEN;
            }
        }
    }
    if ((obj->mtv_flags & MTV_REZ_DOME) != 0) {
        iRezDomeState = (abLevelProgress[level] & LVP_OPEN) != 0 ? 0 : -1;
    }
}

/* 0x429AC0
   Level TV: appears when its level opens */
void MapTvDoit(MapTv *obj)
{
    E_MAPTV tvFlags;

    tvFlags = obj->mtv_flags;
    if ((tvFlags & MTV_ONLY_WHEN_OPEN) != 0 && (tvFlags & MTV_HIDDEN) != 0 &&
        (abLevelProgress[obj->mtv_level] & LVP_OPEN) != 0) {
        if ((tvFlags & MTV_NO_PICTURE) == 0) {
            SND_PlaySound2D(SFX_MAP_TV_APPEARS, SFX_2D_FULL_VOLUME);
            obj->gob_currentFrameIndex = 0;
            RezInObject((GXObject *)obj);
        }
        else if ((tvFlags & MTV_REZ_DOME) != 0) {
            iRezDomeState = 1;
        }
        obj->mtv_flags &= ~MTV_HIDDEN;
    }
}

/* 0x429B30
   Normal draw */
void MapTvDraw(MapTv *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* TV with an id. The map can have a wrong id: then it is a TV to the main map, the original crashes */
static MapTv *M1_GetTv(int tvId)
{
    static MapTv oMissingTv;
    MapTv *tv;

    tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, tvId);
    if (tv == NULL) {
        DEBUG_Printf("ERROR: no TV with the id %d\n", tvId);
        memset(&oMissingTv, 0, sizeof(oMissingTv));
        oMissingTv.mtv_level = LV_MAP_DOME;
        tv = &oMissingTv;
    }
    return tv;
}

/* 0x429B40
   Map TV that leads to this level */
MapTv *M1_FindTvForLevel(int level)
{
    MapTv *obj;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (MapTv *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL;
             obj = (MapTv *)obj->gob_node.nd_next) {
            if (obj->gob_type == OBT_MAP_TV && obj->mtv_level == level) {
                return obj;
            }
        }
    }
    return NULL;
}

/* 0x429B80
   Map TV that leads to another world */
MapTv *M1_FindOtherWorldTv(void)
{
    MapTv *obj;
    E_LEVEL level;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (MapTv *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL;
             obj = (MapTv *)obj->gob_node.nd_next) {
            if (obj->gob_type == OBT_MAP_TV) {
                level = obj->mtv_level;
                if (iCurrentLevel != level && level > LV_SECRET7 && level < LV_MAP_DOME) {
                    return obj;
                }
            }
        }
    }
    return NULL;
}

/* 0x429BD0
   Map TV with the flag MTV_MARKED */
MapTv *M1_FindMarkedTv(void)
{
    MapTv *obj;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (MapTv *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL;
             obj = (MapTv *)obj->gob_node.nd_next) {
            if (obj->gob_type == OBT_MAP_TV && (obj->mtv_flags & MTV_MARKED) != 0) {
                return obj;
            }
        }
    }
    return NULL;
}

/* 0x429C10
   Picture (type 270) of the map TV that leads to this level, NULL if there is none */
MapTvPicture *M1_FindTvPictureForLevel(int level)
{
    MapTvPicture *picture;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        picture = (MapTvPicture *)alstActiveObjs[i].lst_head;
        while (picture->gob_node.nd_next != NULL) {
            if (picture->gob_type == OBT_MAP_TV_PICTURE && picture->mtp_level == level) {
                return picture;
            }
            picture = (MapTvPicture *)picture->gob_node.nd_next;
        }
    }
    return NULL;
}

/* 0x429C60
   First active object of this type */
GXObject *M1_FindObjectByType(E_OBJTYPE type)
{
    GXObject *obj;
    int i;

    for (i = 0; i < NUM_LAYERS; i++) {
        for (obj = (GXObject *)alstActiveObjs[i].lst_head; obj->gob_node.nd_next != NULL;
             obj = (GXObject *)obj->gob_node.nd_next) {
            if (obj->gob_type == type) {
                return obj;
            }
        }
    }
    return NULL;
}

/* 0x429C90
   Number of remotes in the bar */
int M1_CountBarRemotes(void)
{
    int count;
    int level;

    count = 0;
    for (level = 0; level < NUM_LEVELS; level++) {
        if (abBarRemote[level] != 0) {
            count++;
        }
    }
    return count;
}

/* 0x429CB0
   Level of the n-th remote after this level in the bar, goes round at the end. Hangs if the bar is empty */
int M1_NthBarRemoteLevel(int level, int n)
{
    while (n != 0) {
        level++;
        if (level >= NUM_LEVELS) {
            level = 0;
        }
        if (abBarRemote[level] != 0) {
            n--;
        }
    }
    return level;
}

/* Animation frames of the picture */
static void MapTvPictureSetFrames(MapTvPicture *obj, int first, int nFrames)
{
    obj->mtp_firstFrame = first;
    obj->mtp_lastFrame = first + nFrames - 1;
}

/* Time until the next burst of static, in frames */
static void MapTvPictureChooseBurst(MapTvPicture *obj)
{
    obj->mtp_burstTime = FIXED(UTL_ReallyRandom32() & 95);
}

/* State 0: the bar is closed */
static void RemoteBarIdle(RemoteBar *bar)
{
    GXObject *player;
    MapTv *tv;
    uint remote;

    remote = PlayerTakeHeldRemote();
    if (remote == RK_NONE) {
        /* No new remote: wait for tail-whip/Tab to open the bar */
        if (abPadPressed.tail != 0 || iLastKey == KEY_TAB) {
            bRemoteBarBusy = 1;
            bar->rba_targetY = BAR_OPEN_Y;
            bar->gob_state = RB_OPENS;
            SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
            return;
        }
        RemoteBarSlide(bar);
        bRemoteBarBusy = 0;
        if (bar->rba_nRemotes != 0 && bar->rba_y == BAR_HIDDEN_Y && bGuideTurnOnTvShown == 0 && bShowGuideBoxes != 0) {
            bGuideTurnOnTvShown = 1;
            MNU_InGameDialogBox(GEX_POS(160), GEX_POS(110), pszGuideTurnOnTV, 1);
        }
        if (iCurrentLevel == LV_MAP_DOME && M1_GetLevelRemoteState(LV_REZ1) != 0) {
            abLevelProgress[LV_MAP_REZ] |= LVP_OPEN;
        }
    }
    else if (remote == RK_VIDEO_TAPE) {
        /* Shows the password, then it flies to the marked TV */
        if (bProgressCheatUsed != 0) {
            return;
        }
        bar->rba_targetY = BAR_HIDDEN_Y;
        bar->gob_state = RB_PASSWORD;
        SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        tv = M1_FindMarkedTv();
        if (tv == NULL) {
            bar->rba_pieceXStep = 0;
            bar->rba_pieceYStep = GEX_POS(2);
        }
        else {
            bar->rba_pieceXStep = GEX_POS_STEP(GEX_POS(160), tv->gob_xpos, BAR_FLY_TICKS);
            bar->rba_pieceYStep = GEX_POS_STEP(GEX_POS(80), tv->gob_ypos, BAR_FLY_TICKS);
        }
        bar->rba_pieceX = GEX_POS(160);
        bar->rba_pieceY = GEX_POS(80);
        bar->rba_pieceScale = FIXED(1);
        bar->rba_pieceTicks = BAR_FLY_TICKS + 30;
    }
    else {
        /* Remote of a level: mark it in the bar, then fly it from Gex into its slot */
        player = M1_FindObjectByType(OBT_MAP_PLAYER);
        if (player == NULL) {
            DEBUG_Printf("ERROR: Couldn't find GX on map\n");
        }
        bar->rba_flyLevel = REMOTE_LEVEL(remote);
        abBarRemote[bar->rba_flyLevel] = REMOTE_COLOUR(remote) + 1;
        abLevelProgress[bar->rba_flyLevel] |= abRemoteKindProgressBit[REMOTE_KIND(remote)];
        bar->rba_targetY = BAR_OPEN_Y;
        bar->rba_nRemotes = M1_CountBarRemotes();
        bRemoteBarBusy = 1;
        bar->gob_state = RB_OPENS_FOR_NEW;
        if (bar->rba_y != bar->rba_targetY) {
            SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        }
        bar->rba_selected = RemoteBarSlotOf(bar, bar->rba_flyLevel);
        bar->rba_flyX = player != NULL ? player->gob_xpos : GEX_POS(160);
        bar->rba_flyY = player != NULL ? player->gob_ypos : GEX_POS(80);
        bar->rba_slotX = RemoteBarSlotX(bar, bar->rba_flyLevel);
        bar->rba_flyScale = FIXED(0.25);
        bar->rba_flyTicks = BAR_FLY_TICKS;
        bar->rba_flyXStep = GEX_POS_STEP(bar->rba_flyX, bar->rba_slotX, BAR_FLY_TICKS);
        bar->rba_flyYStep = GEX_POS_STEP(bar->rba_flyY, BAR_OPEN_Y + GEX_POS(30), BAR_FLY_TICKS);
    }
}

/* Fires the chosen remote at the TV of its level (or at the TV of another world), then the bar closes. 0 = no TV for it
   here */
static int RemoteBarFire(RemoteBar *bar)
{
    E_LEVEL level;
    MapTv *tv;

    level = M1_NthBarRemoteLevel(0, bar->rba_firstSlot + bar->rba_selected);
    if (iCurrentLevel == level) {
        return 0;
    }
    /* With run and right shift held the level starts at its beginning */
    if (abPadHeld.run != 0 && abPadHeld.rightShift != 0) {
        abReachedCheckpoints[level] = 0;
    }
    tv = M1_FindTvForLevel(level);
    if (tv == NULL && iCurrentLevel != LV_MAP_DOME && level >= LV_MAP_GRAVE && level <= LV_MAP_KUNGFU) {
        tv = M1_FindOtherWorldTv();
    }
    if (tv == NULL) {
        DEBUG_Printf("ERROR: Remote is not for TV in this level!!!\n");
        return 0;
    }
    SND_PlaySound2D(SFX_REMOTE_ACCEPTED, SFX_2D_FULL_VOLUME);
    bar->rba_firedLevel = level;
    bar->rba_targetY = BAR_HIDDEN_Y;
    bar->rba_targetTv = tv;
    bar->gob_state = RB_CLOSES_TO_FIRE;
    SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
    return 1;
}

/* Choose a remote with left/right; JUMP/Enter fires it, tail-whip/Tab/Esc closes the bar */
static void RemoteBarChoose(RemoteBar *bar)
{
    MapTv *tv;
    GXObject *obj;

    if (abPadPressed.tail != 0 || iLastKey == KEY_TAB || iLastKey == KEY_ESCAPE) {
        bar->rba_targetY = BAR_HIDDEN_Y;
        SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        bar->gob_state = RB_CLOSES;
    }
    else if (abPadPressed.left != 0) {
        bar->rba_selected = max(bar->rba_selected - 1, 0);
    }
    else if (abPadPressed.right != 0) {
        bar->rba_selected = min(bar->rba_selected + 1, bar->rba_nRemotes);
    }
    else if (abPadPressed.jump != 0 || iLastKey == KEY_ENTER) {
        /* The first place is the help */
        if (bar->rba_selected == 0) {
            MNU_InGameDialogBox(GEX_POS(160), GEX_POS(110), pszGuideControls, 2);
        }
        else if (bar->rba_nRemotes != 0 && RemoteBarFire(bar) == 0) {
            return;
        }
    }
    if (u8CheatToActivate == CHEAT_OPEN_TVS) {
        u8CheatToActivate = CHEAT_NONE;
        /* Each TV found gets another type for the moment, so the search goes on to the next one */
        while ((tv = (MapTv *)M1_FindObjectByType(OBT_MAP_TV)) != NULL) {
            if (tv->mtv_level >= 0) {
                abLevelProgress[tv->mtv_level] |= LVP_OPEN;
            }
            tv->gob_type = OBT_MAP_TV_FOUND;
        }
        while ((obj = M1_FindObjectByType(OBT_MAP_TV_FOUND)) != NULL) {
            obj->gob_type = OBT_MAP_TV;
        }
        bar->rba_targetY = BAR_HIDDEN_Y;
        bar->gob_state = RB_CLOSES;
        SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        bProgressCheatUsed = 1;
    }
    else if (u8CheatToActivate == CHEAT_LEVEL_SELECT) {
        eExitTransition = ET_FADE;
        bProgressCheatUsed = 1;
        u8CheatToActivate = CHEAT_NONE;
        iGameMode = GM_LEVEL_SELECT;
    }
}

/* The TV is on: the level is open and its remote leaves the bar. The TV of another world gets the new level */
static void RemoteBarOpenLevel(RemoteBar *bar)
{
    MapTvPicture *picture;
    int level;
    int world;

    level = bar->rba_firedLevel;
    abLevelProgress[level] |= LVP_OPEN;
    if (level < LV_MAP_GRAVE || level > LV_MAP_KUNGFU) {
        abBarRemote[level] = 0;
    }
    else {
        picture = M1_FindTvPictureForLevel(bar->rba_targetTv->mtv_level);
        /* The map levels have the numbers 0x31 to 0x36: the lower digit is the world */
        world = LOW_NIBBLE(level);
        if (picture != NULL) {
            picture->mtp_level = level;
            picture->mtp_world = world;
            MapTvPictureSetFrames(picture, aiTvPicFirstFrame[world], anTvPicFrames[world]);
            picture->gob_currentFrameIndex = aiTvPicFirstFrame[world];
            picture->mtp_frameClock = FIXED(picture->gob_currentFrameIndex);
        }
        bar->rba_targetTv->mtv_level = level;
    }
    bar->rba_targetTv = NULL;
    bar->rba_nRemotes = M1_CountBarRemotes();
    bar->rba_selected = 0;
    bar->gob_state = RB_CLOSED;
    bRemoteBarBusy = 0;
}

/* 0x429CE0
   Remote bar of the maps: new remotes fly in; opens to choose a remote, shoot at its TV and open the level */
void RemoteBarDoit(RemoteBar *bar)
{
    switch (bar->gob_state) {
    case RB_CLOSED:
        RemoteBarIdle(bar);
        break;
    case RB_OPENS:
        /* The bar slides in; show the controls hint once */
        if (RemoteBarSlide(bar) != 0) {
            if (bar->rba_nRemotes != 0 && bGuideControlsShown == 0 && bShowGuideBoxes != 0) {
                bGuideControlsShown = 1;
                MNU_InGameDialogBox(GEX_POS(160), GEX_POS(110), pszGuideControls, 2);
            }
            bar->gob_state = RB_CHOOSE;
        }
        break;
    case RB_CHOOSE:
        RemoteBarChoose(bar);
        break;
    case RB_CLOSES:
        if (RemoteBarSlide(bar) != 0) {
            bar->gob_state = RB_CLOSED;
            bRemoteBarBusy = 0;
        }
        break;
    case RB_CLOSES_TO_FIRE:
        /* Once the bar is hidden: laser (RemoteBarDraw counts the ticks) */
        if (RemoteBarSlide(bar) != 0) {
            SND_PlaySound2D(SFX_REMOTE_LASER, SFX_2D_FULL_VOLUME);
            bar->rba_laserTicks = 30;
            bar->gob_state = RB_LASER;
        }
        break;
    case RB_LASER:
        if (bar->rba_laserTicks == 0) {
            RemoteBarOpenLevel(bar);
        }
        break;
    case RB_PASSWORD:
        RemoteBarSlide(bar);
        if (bar->rba_pieceTicks == 0) {
            bar->gob_state = RB_CLOSED;
            break;
        }
        if (bar->rba_pieceTicks == BAR_FLY_TICKS + 5) {
            /* The game waits here until a key is pressed */
            MNU_InGameDialogBox(bar->gob_xpos, bar->gob_ypos - GEX_POS(24), pszPressAnyKey, 0);
        }
        bar->rba_pieceTicks--;
        if (bar->rba_pieceTicks <= BAR_FLY_TICKS) {
            bar->rba_pieceX += bar->rba_pieceXStep;
            bar->rba_pieceY += bar->rba_pieceYStep;
            bar->rba_pieceScale -= GEX_POS_STEP(FIXED(0.125), FIXED(1), BAR_FLY_TICKS);
        }
        break;
    case RB_OPENS_FOR_NEW:
        if (RemoteBarSlide(bar) != 0) {
            bar->gob_state = RB_NEW_REMOTE;
            SND_PlaySound2D(SFX_REMOTE_LASER, SFX_2D_FULL_VOLUME);
        }
        break;
    case RB_NEW_REMOTE:
        /* The remote flies into its slot, then the bar hides */
        if (bar->rba_flyTicks != 0) {
            bar->rba_flyTicks--;
            bar->rba_flyX += bar->rba_flyXStep;
            bar->rba_flyY += bar->rba_flyYStep;
            bar->rba_flyScale += GEX_POS_STEP(FIXED(0.25), FIXED(1), BAR_FLY_TICKS);
        }
        else {
            bar->rba_targetY = BAR_HIDDEN_Y;
            bar->rba_flyLevel = LV_NONE;
            bar->gob_state = RB_CLOSED;
        }
    }
}

/* 0x42A560
   Screen x of the remote for this level in the bar, 0 = not in the bar */
int RemoteBarSlotX(RemoteBar *bar, int level)
{
    int slotLevel;
    int i;

    slotLevel = M1_NthBarRemoteLevel(0, bar->rba_firstSlot + 1);
    for (i = 1; i <= bar->rba_nRemotes; i++) {
        if (slotLevel == level) {
            /* The selected one is always in the middle of the screen */
            return (4 - bar->rba_selected + i) * BAR_SLOT_WIDTH;
        }
        slotLevel = M1_NthBarRemoteLevel(slotLevel, 1);
    }
    return 0;
}

/* 0x42A5D0
   Place of the remote for this level in the bar from 1 on, 0 = not in the bar */
int RemoteBarSlotOf(RemoteBar *bar, int level)
{
    int slotLevel;
    int i;

    slotLevel = M1_NthBarRemoteLevel(0, bar->rba_firstSlot + 1);
    for (i = 1; i <= bar->rba_nRemotes; i++) {
        if (slotLevel == level) {
            return i;
        }
        slotLevel = M1_NthBarRemoteLevel(slotLevel, 1);
    }
    return 0;
}

/* 0x42A630
   Moves the bar 4 pixels towards its target height; 1 = there */
int RemoteBarSlide(RemoteBar *bar)
{
    if (bar->rba_y < bar->rba_targetY) {
        bar->rba_y = min(bar->rba_y + GEX_POS(4), bar->rba_targetY);
    }
    else if (bar->rba_y > bar->rba_targetY) {
        bar->rba_y = max(bar->rba_y - GEX_POS(4), bar->rba_targetY);
    }
    return bar->rba_y == bar->rba_targetY;
}

/* 0x42A690
   Draws the bar, its remotes and the laser from the remote to the TV */
void RemoteBarDraw(RemoteBar *bar)
{
    char text[16];
    int y;
    int eighth;
    int halfW;
    int halfH;
    int tvX;
    int tvY;
    int x;
    int level;
    int xScale;
    int width;
    int i;

    bar->gob_ypos = bar->rba_y;
    bar->gob_currentFrameGroup = GMA_BAR;
    bar->gob_flags2 |= OB2_NO_INTERPOLATION;
    bar->gob_currentFrameIndex = 0;
    bar->gob_xpos = 0;
    bar->gob_pixc = PIXC_MIX(18);
    GOB_DisplayObject((GXObject *)bar);
    bar->gob_pixc = 0;
    /* Laser from the remote to the TV: a picture stretched to this length in changing colours, and a spark on the TV */
    if (bar->rba_laserTicks != 0) {
        bar->rba_laserTicks--;
        x = RemoteBarSlotX(bar, bar->rba_firedLevel);
        if (x != 0) {
            tvX = bar->rba_targetTv->gob_xpos;
            tvY = bar->rba_targetTv->gob_ypos;
            y = BAR_OPEN_Y + GEX_POS(30);
            eighth = GEX_ANGLE_EIGHTH(UTL_CoarseAngle(x, y, tvX, tvY));
            bar->gob_pixc = auLaserPixc[iLaserPixcIndex];
            iLaserPixcIndex++;
            if (auLaserPixc[iLaserPixcIndex] == 0) {
                iLaserPixcIndex = 0;
            }
            bar->gob_currentFrameGroup = GMA_LASER;
            bar->gob_currentFrameIndex = 0;
            halfW = aLaserHalfWidth[eighth].x;
            halfH = aLaserHalfWidth[eighth].y;
            GOB_DisplayCelToQuad((GXObject *)bar, 0, x + halfW, y + halfH, x - halfW, y - halfH, tvX - halfW,
                                 tvY - halfH, tvX + halfW, tvY + halfH);
            bar->gob_xpos = tvX;
            bar->gob_ypos = tvY;
            bar->gob_currentFrameGroup = GMA_LASER_SPARK;
            bar->gob_currentFrameIndex = 0;
            bar->gob_angle = FIXED(UTL_ReallyRandom32() & 255);
            GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
            bar->gob_angle = 0;
            bar->gob_pixc = 0;
        }
    }
    /* The help is in the first place. An arrow when it is out of the screen */
    x = (4 - bar->rba_selected) * BAR_SLOT_WIDTH;
    if (bar->rba_y > BAR_HIDDEN_Y) {
        bar->gob_ypos = bar->rba_y + GEX_POS(40);
        if (x <= BAR_SLOT_WIDTH) {
            bar->gob_currentFrameGroup = GMA_BAR_ARROW;
            bar->gob_currentFrameIndex = 0;
            bar->gob_xpos = BAR_SLOT_WIDTH;
            GOB_DisplayObject((GXObject *)bar);
        }
        else {
            bar->gob_currentFrameGroup = GMA_BAR_HELP;
            bar->gob_currentFrameIndex = iBarScrollFrame;
            bar->gob_xpos = x;
            GOB_DisplayObject((GXObject *)bar);
            iBarScrollFrame = bar->gob_currentFrameIndex + 1;
        }
    }
    if (bar->rba_nRemotes != 0) {
        level = M1_NthBarRemoteLevel(0, bar->rba_firstSlot + 1);
        for (i = 0; i < bar->rba_nRemotes; i++) {
            x += BAR_SLOT_WIDTH;
            if (bar->rba_flyLevel != level) {
                if (bar->rba_y > BAR_HIDDEN_Y && x >= GEX_POS(SCREEN_WIDTH) - BAR_SLOT_WIDTH) {
                    /* No more room: arrow to the right */
                    xScale = bar->gob_xScale;
                    bar->gob_xScale = -xScale;
                    bar->gob_currentFrameGroup = GMA_BAR_ARROW;
                    bar->gob_currentFrameIndex = 0;
                    bar->gob_xpos = GEX_POS(SCREEN_WIDTH) - BAR_SLOT_WIDTH;
                    bar->gob_ypos = bar->rba_y + GEX_POS(40);
                    GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
                    bar->gob_xScale = xScale;
                    break;
                }
                /* Next frame every 3 ticks. The counter is a byte: after 0 comes 255 */
                abBarRemoteFrameDelay[level]--;
                if (abBarRemoteFrameDelay[level] > 64) {
                    abBarRemoteFrameDelay[level] = 2;
                    abBarRemoteFrame[level]++;
                }
                /* 3 colours for each world; abBarRemote = colour + 1 */
                bar->gob_currentFrameGroup = abRemoteBarGroup[LEVEL_WORLD(level) * 3 + abBarRemote[level] - 1];
                bar->gob_currentFrameIndex = abBarRemoteFrame[level];
                bar->gob_xpos = x;
                /* The one that shoots stays when the bar closes */
                if (bar->rba_targetTv != NULL && bar->rba_firedLevel == level) {
                    bar->gob_ypos = BAR_OPEN_Y + GEX_POS(30);
                }
                else {
                    bar->gob_ypos = bar->rba_y + GEX_POS(30);
                }
                GOB_DisplayObject((GXObject *)bar);
                abBarRemoteFrame[level] = (byte)bar->gob_currentFrameIndex;
            }
            level = M1_NthBarRemoteLevel(level, 1);
        }
    }
    if (bar->rba_nRemotes != 0 && bar->rba_flyLevel >= 0) {
        /* A new remote on its way into the bar */
        level = bar->rba_flyLevel;
        bar->gob_currentFrameGroup = abRemoteBarGroup[LEVEL_WORLD(level) * 3 + abBarRemote[level] - 1];
        bar->gob_currentFrameIndex = 0;
        bar->gob_xpos = bar->rba_flyX;
        bar->gob_ypos = bar->rba_flyY;
        bar->gob_xScale = bar->rba_flyScale;
        bar->gob_yScale = bar->rba_flyScale;
        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
        bar->gob_xScale = FIXED(1);
        bar->gob_yScale = FIXED(1);
    }
    else if (bar->rba_nRemotes != 0 || bar->rba_y > BAR_HIDDEN_Y) {
        /* A paw marks the selected remote */
        bar->gob_currentFrameGroup = GMA_BAR_PAW;
        bar->gob_currentFrameIndex = 0;
        bar->gob_xpos = GEX_POS(SCREEN_WIDTH / 2);
        if (bar->rba_nRemotes != 0 && bar->rba_targetTv != NULL) {
            bar->gob_ypos = BAR_OPEN_Y + GEX_POS(40);
        }
        else {
            bar->gob_ypos = bar->rba_y + GEX_POS(40);
        }
        GOB_DisplayObject((GXObject *)bar);
    }
    if (bar->gob_state == RB_PASSWORD) {
        bar->gob_xScale = bar->rba_pieceScale;
        bar->gob_yScale = bar->rba_pieceScale;
        bar->gob_xpos = bar->rba_pieceX;
        bar->gob_ypos = bar->rba_pieceY;
        bar->gob_currentFrameGroup = GMA_PASSWORD;
        bar->gob_currentFrameIndex = 0;
        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
        if (bar->rba_pieceScale == FIXED(1)) {
            M1_MakePassword(text);
            width = TXT_PixelLength(text);
            DrawARect(NULL, bar->gob_xpos + (GEX_POS(-8) - width) / 2 + GEX_POS(6), bar->gob_ypos - GEX_POS(9),
                      width + GEX_POS(8), GEX_POS(13), 0, PIXC_MIX(31));
            TXT_DrawPrintFP(bar->gob_xpos - width / 2 + GEX_POS(6), bar->gob_ypos - GEX_POS(6), text);
        }
        bar->gob_xScale = FIXED(1);
        bar->gob_yScale = FIXED(1);
    }
}

/* 0x42AB90
   Map scenery (type 262) that belongs to a level TV */
void MapSceneryInit(MapScenery *obj, int bRemoved)
{
    obj->msc_state |= MSC_NEW;
}

/* 0x42ABA0
   Map scenery: appears (or disappears) when the level of its TV opens */
void MapSceneryDoit(MapScenery *obj)
{
    MapTv *tv;

    if ((obj->msc_state & MSC_NEW) == 0) {
        if ((obj->msc_state & MSC_WAITS) != 0 && (abLevelProgress[obj->msc_level] & LVP_OPEN) != 0) {
            if ((obj->msc_options & MSO_DISAPPEARS) != 0) {
                obj->gob_currentFrameIndex = -1;
            }
            else {
                obj->gob_currentFrameIndex = 0;
                if ((obj->msc_options & MSO_NO_EFFECT) == 0) {
                    RezInObject((GXObject *)obj);
                }
            }
            obj->msc_state &= ~MSC_WAITS;
        }
        return;
    }
    /* First tick: the TVs exist only now */
    tv = M1_GetTv(obj->msc_tvId);
    if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0) {
        if ((tv->mtv_flags & MTV_HIDDEN) == 0) {
            if ((obj->msc_options & MSO_DISAPPEARS) != 0) {
                obj->gob_currentFrameIndex = -1;
            }
        }
        else if ((abLevelProgress[tv->mtv_level] & (LVP_FINISHED | LVP_OPEN)) != (LVP_FINISHED | LVP_OPEN)) {
            obj->msc_state |= MSC_WAITS;
            obj->gob_currentFrameIndex = (obj->msc_options & MSO_DISAPPEARS) != 0 ? 0 : -1;
        }
    }
    obj->msc_level = tv->mtv_level;
    obj->msc_state &= ~MSC_NEW;
}

/* 0x42ACB0
   Normal draw, then the next animation frame */
void MapSceneryDraw(MapScenery *obj)
{
    int step;

    GOB_DisplayObject((GXObject *)obj);
    if (obj->gob_currentFrameIndex != -1) {
        obj->msc_frameClock += obj->msc_frameSpeed;
        step = FIXED_INT(obj->msc_frameClock);
        obj->gob_currentFrameIndex += step;
        if (step > 1) {
            obj->msc_frameClock = 0;
        }
    }
}

/* 0x42AD00
   Picture on a level TV (type 270). mtp_bBig = 1 big, else small; mtp_frameClock = frame (16.16), mtp_frameSpeed =
   frames per tick; mtp_burstTime = time to the next burst of static */
void MapTvPictureInit(MapTvPicture *obj, int bRemoved)
{
    obj->gob_currentFrameIndex = -1;
    obj->gob_currentFrameGroup = obj->mtp_bBig == 1 ? 1 : 0;
    obj->mtp_state = TVP_NEW;
}

/* First tick: the TVs exist only now */
static void MapTvPictureSetup(MapTvPicture *obj)
{
    MapTv *tv;
    uint progress;
    uint noPicture;
    int level;
    int world;

    tv = M1_GetTv(obj->mtp_tvId);
    level = tv->mtv_level;
    world = LEVEL_WORLD(level);
    progress = abLevelProgress[level] & (LVP_FINISHED | LVP_OPEN);
    noPicture = (tv->mtv_flags & MTV_NO_PICTURE) != 0 ? TVP_NO_PICTURE : 0;
    if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (tv->mtv_flags & MTV_HIDDEN) != 0 &&
        progress != (LVP_FINISHED | LVP_OPEN)) {
        obj->mtp_state = TVP_OFF | TVP_HIDDEN | noPicture;
        obj->gob_currentFrameIndex = -1;
    }
    else {
        if ((progress & LVP_FINISHED) != 0) {
            obj->mtp_state = TVP_FINISHED | noPicture;
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[TVF_FINISHED];
            if (noPicture == 0) {
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[TVF_FINISHED], anTvPicFrames[TVF_FINISHED]);
            }
        }
        else if ((progress & LVP_OPEN) != 0) {
            obj->mtp_state = TVP_ON | noPicture;
            obj->mtp_blinkStep = 0;
            if (noPicture == 0) {
                /* Not all TVs start with the same frame */
                obj->gob_currentFrameIndex = aiTvPicFirstFrame[world] + tv->mtv_id % anTvPicFrames[world];
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[world], anTvPicFrames[world]);
                MapTvPictureChooseBurst(obj);
            }
        }
        else {
            obj->mtp_state = TVP_OFF | noPicture;
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[TVF_OFF];
            if (noPicture == 0) {
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[TVF_OFF], anTvPicFrames[TVF_OFF]);
                MapTvPictureChooseBurst(obj);
            }
        }
        if (noPicture != 0) {
            obj->gob_currentFrameIndex = -1;
        }
        else {
            obj->mtp_frameSpeed = FIXED(0.25);
        }
    }
    obj->mtp_level = level;
    obj->mtp_world = world;
    obj->mtp_frameClock = FIXED(obj->gob_currentFrameIndex);
}

/* 0x42AD40
   Sets up the picture and changes its state when the level opens or is done */
void MapTvPictureDoit(MapTvPicture *obj)
{
    uint state;
    uint progress;

    if ((obj->mtp_state & TVP_NEW) != 0) {
        MapTvPictureSetup(obj);
        return;
    }
    state = obj->mtp_state & TVP_STATE_MASK;
    progress = abLevelProgress[obj->mtp_level];
    if (state == TVP_OFF && (progress & LVP_OPEN) != 0) {
        /* The level has been opened */
        if ((obj->mtp_state & TVP_NO_PICTURE) != 0) {
            obj->gob_currentFrameIndex = -1;
            obj->mtp_state = TVP_ON;
        }
        else {
            SND_PlaySound2D(SFX_LEVEL_OPENS, SFX_2D_FULL_VOLUME);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[TVF_TURNS_ON];
            if ((obj->mtp_state & TVP_HIDDEN) != 0) {
                RezInObject((GXObject *)obj);
            }
            obj->mtp_state = TVP_TURNS_ON;
            MapTvPictureSetFrames(obj, obj->gob_currentFrameIndex, anTvPicFrames[TVF_TURNS_ON]);
            obj->mtp_frameClock = FIXED(obj->gob_currentFrameIndex);
            obj->mtp_frameSpeed = FIXED(0.5);
        }
        obj->mtp_blinkStep = 0;
    }
    else if (state == TVP_ON && (progress & LVP_FINISHED) != 0) {
        /* The level has been finished */
        if ((obj->mtp_state & TVP_NO_PICTURE) != 0) {
            obj->gob_currentFrameIndex = -1;
            obj->mtp_state = TVP_ON;
        }
        else {
            SND_PlaySound2D(SFX_LEVEL_FINISHED, SFX_2D_FULL_VOLUME);
            obj->mtp_state = TVP_CHANGES;
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[TVF_CHANGES];
            MapTvPictureSetFrames(obj, aiTvPicFirstFrame[TVF_CHANGES], anTvPicFrames[TVF_CHANGES]);
            obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[TVF_CHANGES]);
            obj->mtp_burstTime = 0;
            obj->mtp_frameSpeed = FIXED(0.25);
        }
    }
}

/* End of the animation: next state, or the same frames again */
static void MapTvPictureAnimEnd(MapTvPicture *obj)
{
    int pic;

    switch (obj->mtp_state & TVP_STATE_MASK) {
    case TVP_TURNS_ON:
        SND_PlaySound2D(aiTvSounds[obj->mtp_world], SFX_2D_FULL_VOLUME);
        obj->mtp_state = TVP_ON;
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[obj->mtp_world], anTvPicFrames[obj->mtp_world]);
        obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[obj->mtp_world]);
        MapTvPictureChooseBurst(obj);
        break;
    case TVP_CHANGES:
        obj->mtp_state = TVP_FINISHED;
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[TVF_FINISHED], anTvPicFrames[TVF_FINISHED]);
        obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[TVF_FINISHED]);
        break;
    case TVP_STATIC:
        /* End of the static: back to the state before it, at the same frame */
        if (obj->mtp_nextState == TVP_ON) {
            obj->mtp_state = TVP_ON;
            pic = obj->mtp_world;
        }
        else {
            obj->mtp_state = TVP_OFF;
            pic = TVF_OFF;
        }
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[pic], anTvPicFrames[pic]);
        obj->mtp_frameClock = obj->mtp_burstTime;
        MapTvPictureChooseBurst(obj);
        break;
    default:
        obj->mtp_frameClock = FIXED(obj->mtp_firstFrame);
    }
}

/* 0x42B180
   Draws and animates the picture, with a burst of static now and then */
void MapTvPictureDraw(MapTvPicture *obj)
{
    MapPlayer *player;
    uint state;
    uint savedPixc;
    int savedIndex;
    int world;

    state = obj->mtp_state & TVP_STATE_MASK;
    if (state == TVP_TURNS_ON && FIXED_FRACTION(obj->mtp_frameClock) == 0 &&
        (obj->gob_currentFrameIndex - aiTvPicFirstFrame[TVF_TURNS_ON]) % 8 == 0) {
        /* A sound every 8 frames while it turns on */
        SND_PlaySound2D(SFX_TV_TURNS_ON, SFX_2D_FULL_VOLUME);
    }
    GOB_DisplayObject((GXObject *)obj);
    state = obj->mtp_state & TVP_STATE_MASK;
    if (state == TVP_ON || (state == TVP_STATIC && obj->mtp_nextState == TVP_ON)) {
        /* The remote symbol blinks over the picture of an open level */
        savedPixc = obj->gob_pixc;
        savedIndex = obj->gob_currentFrameIndex;
        obj->gob_pixc = auTvBlinkPixc[obj->mtp_blinkStep];
        obj->gob_currentFrameIndex = obj->mtp_bBig == 1 ? TVF_SYMBOL_BIG : TVF_SYMBOL_SMALL;
        GOB_DisplayObject((GXObject *)obj);
        obj->gob_currentFrameIndex = savedIndex;
        obj->gob_pixc = savedPixc;
        obj->mtp_blinkStep++;
        if (obj->mtp_blinkStep >= 2) {
            obj->mtp_blinkStep = 0;
        }
    }
    if (obj->mtp_frameSpeed == 0) {
        return;
    }
    obj->mtp_frameClock += obj->mtp_frameSpeed;
    if (FIXED_INT(obj->mtp_frameClock) > obj->mtp_lastFrame) {
        MapTvPictureAnimEnd(obj);
    }
    if ((obj->mtp_state & TVP_STATE_MASK) == TVP_ON) {
        obj->mtp_burstTime -= obj->mtp_frameSpeed;
        if (obj->mtp_burstTime < obj->mtp_frameSpeed) {
            /* Time for a burst of static. It is only heard when Gex stands at this TV */
            player = (MapPlayer *)M1_FindObjectByType(OBT_MAP_PLAYER);
            if (player != NULL && player->mpl_tvId == obj->mtp_tvId) {
                SND_PlaySound2D(SFX_TV_STATIC, SFX_2D_FULL_VOLUME);
            }
            /* Remember the frame and the state for the end of it */
            obj->mtp_burstTime = obj->mtp_frameClock;
            obj->mtp_nextState = obj->mtp_state & TVP_STATE_MASK;
            obj->mtp_state = TVP_STATIC;
            world = obj->mtp_world;
            if (obj->mtp_bBig == 1) {
                MapTvPictureSetFrames(obj, aiTvBurstFirstFrameBig[world], anTvBurstFramesBig[world]);
                obj->mtp_frameClock = FIXED(aiTvBurstFirstFrameBig[world]);
            }
            else {
                MapTvPictureSetFrames(obj, aiTvBurstFirstFrameSmall[world], anTvBurstFramesSmall[world]);
                obj->mtp_frameClock = FIXED(aiTvBurstFirstFrameSmall[world]);
            }
        }
    }
    obj->gob_currentFrameIndex = FIXED_INT(obj->mtp_frameClock);
}

/* What Gex says on the map depends on the world; nothing on the map of Planet X */
static void MapPlayerSpeak(MapPlayer *player)
{
    int voice;

    switch (player->mpl_world) {
    case WORLD_GRAVE:
        voice = VS_MAP_GRAVE;
        break;
    case WORLD_CARTOON:
        voice = VS_MAP_CARTOON;
        break;
    case WORLD_JUNGLE:
        voice = VS_MAP_JUNGLE;
        break;
    case WORLD_REZ:
    case WORLD_DOME:
        voice = VS_MAP_REZ;
        break;
    case WORLD_KUNGFU:
        voice = VS_MAP_KUNGFU;
        break;
    default:
        return;
    }
    SND_VoiceAddSituation(voice);
    SND_VoicePlay(voice);
}

/* 0x42B530
   Gex on the world map (type 223). mpl_steps = steps since the start of the path, mpl_tvId = the TV where he
   stands or goes to, mpl_nextPath = path that he takes after it without a stop, mpl_nFrames = number of
   frames, mpl_move = E_MAPMOVE, mpl_frameClock = frame (16.16), mpl_dir / mpl_wantedDir = direction now /
   wanted (E_MAPDIR) */
void MapPlayerInit(MapPlayer *player, int bRemoved)
{
    RemoteBar *bar;
    int i;

    nMapPathPointsPerTick = 4;
    iMapWarpState = 0;
    bMapPlayerPlaced = 0;
    player->mpl_steps = 0;
    player->mpl_dir = MD_DOWN;
    player->mpl_wantedDir = MD_DOWN;
    player->mpl_turnStep = 0;
    player->gob_currentFrameGroup = GMA_STAND;
    player->mpl_nFrames = 8;
    GOB_SetObjectDisplayPriority((GXObject *)player, LAYER_PLAYER);
    pPlayer = (GXPlayer *)player;
    bWorldMapMode = 1;
    bCameraFollowEnabled = 0;
    /* The bar with the remotes at the top is a scenery object with its own functions */
    bar = (RemoteBar *)GOB_AddObject(OBT_SCENERY, 0, 0, player->gob_objectLoadData);
    if (bar == NULL) {
        DEBUG_Printf("ERROR:Couldn't create bar object\n");
    }
    else {
        bar->gob_initFunc = NULL;
        bar->gob_doitFunc = (ObjectFunc *)RemoteBarDoit;
        bar->gob_drawFunc = (ObjectFunc *)RemoteBarDraw;
        GOB_SetObjectDisplayPriority((GXObject *)bar, LAYER_FRONT);
        bar->rba_y = BAR_HIDDEN_Y;
        bar->rba_targetY = BAR_HIDDEN_Y;
        bar->rba_nRemotes = M1_CountBarRemotes();
        bar->rba_flyLevel = LV_NONE;
    }
    for (i = 0; i < NUM_LEVELS; i++) {
        /* Start every remote in the bar with another frame */
        abBarRemoteFrame[i] = UTL_ReallyRandom32() & 31;
    }
    /* All pieces found: gives the remote for Planet X */
    if (uRemotePieces == ALL_REMOTE_PIECES && M1_GetLevelRemoteState(LV_MAP_SCIFI) == 0) {
        PlayerAddHeldRemote(MAKE_REMOTE(1, LV_MAP_SCIFI, 0));
    }
    /* The cartoon world is open but the graveyard not: gives the remote for it */
    if (M1_GetLevelRemoteState(LV_MAP_CARTOON) != 0 && M1_GetLevelRemoteState(LV_MAP_GRAVE) == 0) {
        PlayerAddHeldRemote(MAKE_REMOTE(1, LV_MAP_GRAVE, 0));
    }
    iBarScrollFrame = 0;
    player->mpl_idleTicks = 0;
    SND_VoiceAddSituation(VS_MAP_REZ_WORLD);
    MapPlayerSpeak(player);
    /* First map of a new game: explains how to enter a level */
    if (iCurrentLevel == LV_MAP_DOME && bGuideEnterLevelShown == 0 && bShowGuideBoxes != 0) {
        bGuideEnterLevelShown = 1;
        MNU_InGameDialogBox(GEX_POS(160), GEX_POS(100), pszGuideEnterLevel, 3);
    }
    MNU_SaveAndResetPadMap();
}

/* 0x42B760
   Spinning spark while Gex warps */
void MapPlayerDrawWarp(int x, int y)
{
    GXObject spark;

    /* The original leaves the other members as they are */
    memset(&spark, 0, sizeof(spark));
    spark.gob_xpos = x;
    spark.gob_ypos = y;
    spark.gob_currentFrameIndex = 0;
    spark.gob_objectLoadData = pPlayerObjectLoadData;
    spark.gob_flags = 0;
    spark.gob_xScale = iMapWarpScale;
    spark.gob_yScale = iMapWarpScale;
    spark.gob_currentFrameGroup = GXA_ELECTRIC_SPARK;
    spark.gob_pixc = 0;
    /* The palette of the spark has only 3 colours, but its outline uses more: those are other data of the file */
    spark.gob_plut = NULL;
    spark.gob_angle = GEX_ANGLE_WRAP(nMapWarpTimer * FIXED(87));
    GOB_DisplayObjectScaleAndRotate(&spark);
}

/* Start of the walk to the next TV: copies the whole node object to oMapPath */
static void MapPlayerStartPath(MapPlayer *obj, MapNode *node)
{
    oMapPath = *node;
    GOB_InitPath(&oMapPath);
    oMapPath.gob_yVel = 0;
    oMapPath.plt_frameSpeed = 0;
    oMapPath.plt_accl = 0;
    oMapPath.plt_path = node->plt_path;
    oMapPath.plt_fraction = 0;
    oMapPath.plt_speed = GEX_POS(1.5);
    oMapPath.plt_maxSpeed = 0;
    oMapPath.plt_flags = node->plt_flags;
    iMapPathStartX = node->gob_xpos;
    iMapPathStartY = node->gob_ypos;
    oMapPath.gob_xpos = iMapPathStartX;
    oMapPath.gob_ypos = iMapPathStartY;
    obj->gob_currentFrameIndex = 0;
    obj->mpl_frameClock = 0;
    obj->mpl_move = MM_WALKS;
}

/* Jump button: into the TV he stands at */
static void MapPlayerEnterTv(MapPlayer *obj)
{
    MapTv *tv;
    E_LEVEL level;

    tv = M1_GetTv(obj->mpl_tvId);
    if (tv == NULL) {
        return;
    }
    level = tv->mtv_level;
    if (level < LV_GRAVE1) {
        return;
    }
    if ((aLevelInfo[level].flags & LVF_BOSS) != 0 && (abLevelProgress[level] & LVP_FINISHED) != 0) {
        return;
    }
    if (level == iCurrentLevel) {
        /* A TV of this same map: warps to another TV (Planet X) */
        if ((tv->mtv_flags & MTV_WARP_MASK) == MTV_WARP) {
            iMapWarpTv = tv->mtv_door;
            iMapWarpState = 1;
            nMapWarpTimer = 0;
        }
        return;
    }
    if ((abLevelProgress[level] & LVP_OPEN) == 0) {
        return;
    }
    /* A TV with another level: jump in */
    if ((tv->mtv_flags & MTV_SLOW_JUMP) == 0) {
        obj->mpl_move = MM_JUMP_END - 4;
        iMapJumpYVel = GEX_POS(-2);
    }
    else {
        obj->mpl_move = MM_JUMP_END - 23;
        iMapJumpYVel = GEX_POS(-0.5);
    }
    nMapJumpTicks = 2 - obj->mpl_move;
    iMapJumpScaleStep = FIXED(1) / nMapJumpTicks;
    obj->gob_currentFrameGroup = GMA_JUMP;
    obj->mpl_nFrames = 8;
    obj->mpl_dir = obj->mpl_wantedDir;
    obj->mpl_wantedDir = MD_UP;
    MapPlayerChooseTurn(obj);
}

/* 0x42B7F0
   Walks from TV to TV on the map and enters levels */
void MapPlayerDoit(MapPlayer *obj)
{
    MapTv *tv;
    MapNode *node;
    int nodeId;
    int oldNewState;

    /* Warping: MapPlayerDraw does it all */
    if (iMapWarpState != 0) {
        return;
    }
    /* First tick: he falls out of the TV of the last level */
    if (bMapPlayerPlaced == 0) {
        bMapPlayerPlaced = 1;
        obj->mpl_tvId = MapPlayerPlaceAtTv(obj, 0);
        SND_PlaySound2D(SFX_MAP_FALL_OUT, SFX_2D_FULL_VOLUME);
        tv = M1_GetTv(obj->mpl_tvId);
        bMapJumpingIn = 1;
        if ((tv->mtv_flags & MTV_SLOW_JUMP) == 0) {
            obj->mpl_move = MM_JUMP_END - 14;
            iMapJumpYVel = GEX_POS(2);
        }
        else {
            obj->mpl_move = MM_JUMP_END - 33;
            iMapJumpYVel = GEX_POS(0.5);
        }
        nMapJumpTicks = 2 - obj->mpl_move;
        iMapJumpScaleStep = FIXED(1) / nMapJumpTicks;
        obj->gob_xScale = 0;
        obj->gob_yScale = 0;
        iMapJumpY = obj->gob_ypos - nMapJumpTicks * iMapJumpYVel;
    }
    /* He has landed */
    if (bMapJumpingIn != 0 && obj->mpl_move == MM_JUMP_END) {
        bMapJumpingIn = 0;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
        obj->mpl_move = MM_STANDS;
        return;
    }
    /* Level select mode: STOP goes back to the level list */
    if (abPadPressed.stop != 0 && bLevelSelectMode != 0) {
        iGameMode = GM_LEVEL_SELECT;
        eExitTransition = ET_FADE;
        MNU_RestorePadMap();
        return;
    }
    /* Still in the jump */
    if (obj->mpl_move < MM_JUMP_END) {
        return;
    }
    /* Now and then he says something */
    if (obj->mpl_idleTicks < 400) {
        obj->mpl_idleTicks++;
    }
    else {
        MapPlayerSpeak(obj);
        obj->mpl_idleTicks = 0;
    }
    /* The jump into the TV is over: load the level */
    if (obj->mpl_move == MM_JUMP_END) {
        SND_PlaySound2D(SFX_MAP_JUMP_IN, SFX_2D_FULL_VOLUME);
        tv = M1_GetTv(obj->mpl_tvId);
        iExitDestLevel = tv->mtv_level;
        iDoorIdx = tv->mtv_door;
        iCurrentLevel = tv->mtv_level;
        iGameMode = GM_LOAD_SCENE;
        eExitTransition = ET_FADE;
        MNU_RestorePadMap();
        return;
    }
    if (obj->mpl_steps == 0) {
        /* He stands at a TV */
        if (bRemoteBarBusy != 0) {
            return;
        }
        if (abPadPressed.pause == 0 && (abPadPressed.jump != 0 || iLastKey == KEY_ENTER)) {
            MapPlayerEnterTv(obj);
            return;
        }
        if (abPadPressed.left == 0 && abPadPressed.right == 0 && abPadPressed.up == 0 && abPadPressed.down == 0) {
            return;
        }
        /* The path to the neighbour on this side */
        tv = M1_GetTv(obj->mpl_tvId);
        if (abPadPressed.left != 0) {
            nodeId = tv->mtv_pathLeft;
        }
        else if (abPadPressed.right != 0) {
            nodeId = tv->mtv_pathRight;
        }
        else if (abPadPressed.up != 0) {
            nodeId = tv->mtv_pathUp;
        }
        else {
            nodeId = tv->mtv_pathDown;
        }
        if (nodeId <= 0) {
            return;
        }
        node = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE, nodeId);
        if (node == NULL) {
            DEBUG_Printf("TV %d's path %d does not exist\n", obj->mpl_tvId, nodeId);
            return;
        }
        tv = M1_GetTv(node->mnd_destTv);
        if (tv == NULL) {
            DEBUG_Printf("Path %d's destination TV %d does not exist\n", nodeId, node->mnd_destTv);
            return;
        }
        if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (abLevelProgress[tv->mtv_level] & LVP_OPEN) == 0) {
            return;
        }
        if ((tv->mtv_flags & MTV_CORNER) != 0) {
            /* Only a corner, go on without stopping */
            MapPlayerFindNextPath(obj, tv, obj->mpl_tvId);
        }
        MapPlayerStartPath(obj, node);
        obj->mpl_steps = 1;
        obj->mpl_tvId = node->mnd_destTv;
        /* He is drawn 4 ticks behind the path, so the trail starts empty */
        nMapTrailFilled = 0;
    }
    if (obj->mpl_move >= MM_STANDS) {
        oldNewState = oMapPath.gob_newState;
        GOB_SaveOldState((GXObject *)&oMapPath);
        PlatformPathSkip(&oMapPath, nMapPathPointsPerTick);
        if (oMapPath.gob_newState != oldNewState) {
            /* End of the path: arrive, or go on with the next one */
            node = obj->mpl_nextPath == 0 ? NULL : (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE, obj->mpl_nextPath);
            if (node == NULL) {
                obj->mpl_move = MM_ARRIVES;
            }
            else {
                MapPlayerStartPath(obj, node);
                obj->mpl_tvId = node->mnd_destTv;
                obj->mpl_nextPath = 0;
            }
        }
        GOB_ResetPlatformHit((GXObject *)&oMapPath);
    }
}

/* 0x42BFE0
   Puts Gex at a TV; tvId 0 = the TV of the level he comes from. Returns the TV id */
int MapPlayerPlaceAtTv(MapPlayer *player, int tvId)
{
    MapTv *tv;
    GXObject *node;
    int nodeId;

    if (tvId == 0) {
        tv = M1_FindTvForLevel(iPrevLevel);
        if (tv == NULL) {
            /* Unknown level: the TV to the main map */
            tv = M1_FindTvForLevel(LV_MAP_DOME);
        }
    }
    else {
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, tvId);
    }
    if (tv == NULL) {
        DEBUG_Printf("ERROR: Couldn't find TV for level #%d\n", iPrevLevel);
        tv = M1_FindMarkedTv();
        if (tv == NULL) {
            tv = (MapTv *)M1_FindObjectByType(OBT_MAP_TV);
        }
        if (tv == NULL) {
            tv = M1_GetTv(tvId);
        }
    }
    /* The place of the first path, so he stands beside the TV */
    nodeId = tv->mtv_pathDown;
    if (nodeId <= 0) {
        nodeId = tv->mtv_pathLeft;
    }
    if (nodeId <= 0) {
        nodeId = tv->mtv_pathRight;
    }
    node = NULL;
    if (nodeId > 0) {
        node = GOB_FindByTypeAndId(OBT_MAP_NODE, nodeId);
    }
    if (node == NULL) {
        node = (GXObject *)tv;
    }
    player->gob_xpos = node->gob_xpos;
    player->gob_ypos = node->gob_ypos;
    return tv->mtv_id;
}

/* 0x42C0A0
   Corner without a stop: if only one other way leads on, Gex takes it by himself */
void MapPlayerFindNextPath(MapPlayer *player, MapTv *tv, int fromTvId)
{
    MapNode *found;
    MapTv *destTv;
    int dir;
    int onlyPath;
    int pathId;

    onlyPath = 0;
    if (tv->mtv_id == player->mpl_tvId) {
        player->mpl_nextPath = 0;
        return;
    }
    for (dir = 0; dir < 4; dir++) {
        switch (dir) {
        case 0:
            pathId = tv->mtv_pathLeft;
            break;
        case 1:
            pathId = tv->mtv_pathRight;
            break;
        case 2:
            pathId = tv->mtv_pathUp;
            break;
        case 3:
            pathId = tv->mtv_pathDown;
        }
        if (pathId > 0) {
            found = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE, pathId);
            if (found != NULL && fromTvId != found->mnd_destTv) {
                destTv = M1_GetTv(found->mnd_destTv);
                if ((destTv->mtv_flags & MTV_ONLY_WHEN_OPEN) == 0 ||
                    (abLevelProgress[destTv->mtv_level] & LVP_OPEN) != 0) {
                    /* A second way: he has to stop */
                    if (onlyPath > 0) {
                        onlyPath = 0;
                        break;
                    }
                    onlyPath = pathId;
                }
            }
        }
    }
    player->mpl_nextPath = onlyPath;
}

/* 0x42C1A0
   Sets the turn step to the shorter way round */
void MapPlayerChooseTurn(MapPlayer *player)
{
    int turn;
    int diff;

    diff = player->mpl_wantedDir - player->mpl_dir;
    if (diff == 0) {
        player->mpl_turnStep = 0;
        return;
    }
    /* More than half a turn: go the other way */
    turn = diff;
    if (abs(diff) > 4) {
        turn = 4 - abs(diff) % 4;
        if (diff > 0) {
            turn = -turn;
        }
    }
    player->mpl_turnStep = turn < 0 ? -1 : 1;
}

/* Puts the position of the path at the start of the trail; the first nOld entries move up by one */
static void MapTrailPush(int nOld)
{
    int i;

    for (i = nOld; i > 0; i--) {
        aMapTrail[i] = aMapTrail[i - 1];
    }
    aMapTrail[0].x = oMapPath.gob_xpos;
    aMapTrail[0].y = oMapPath.gob_ypos;
}

/* 0x42C230
   Draws Gex on the map and moves him: jump in and out of a TV, warp, walk */
void MapPlayerDraw(MapPlayer *obj)
{
    MapTv *tv;
    E_LEVEL level;
    uint kind;
    uint savedPixc;
    int savedY;
    int savedXScale;
    int savedYScale;
    int jumpTick;
    int nTrailLeft;
    int step;
    int frame;
    bool bInJump;

    if (iMapWarpState != 0) {
        /* Warp: 1 = spark at the old TV, 2 = spark at the new one */
        if (iMapWarpState != 1 && iMapWarpState != 2) {
            return;
        }
        nMapWarpTimer++;
        if (nMapWarpTimer <= nMapWarpTicks) {
            MapPlayerDrawWarp(obj->gob_xpos, obj->gob_ypos);
        }
        else if (iMapWarpState == 1) {
            MapPlayerPlaceAtTv(obj, iMapWarpTv);
            obj->mpl_tvId = iMapWarpTv;
            GOB_FindByTypeAndId(OBT_MAP_TV, iMapWarpTv);
            iMapWarpState = 2;
            nMapWarpTimer = 0;
        }
        else {
            iMapWarpState = 0;
        }
        return;
    }
    if (bMapJumpingIn != 0 && obj->mpl_move == MM_JUMP_END) {
        /* He is out of the TV */
        bMapJumpingIn = 0;
        obj->mpl_move = MM_STANDS;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
    }
    bInJump = obj->mpl_move <= MM_JUMP_END;
    if (bInJump) {
        MapPlayerTurnStep(obj);
        obj->mpl_move++;
        if (bMapJumpingIn == 0) {
            /* Out: he moves up and shrinks */
            obj->gob_ypos += iMapJumpYVel;
            savedY = obj->gob_ypos;
        }
        else {
            /* In: he comes from above and grows. Only the picture moves, the position stays */
            iMapJumpY += iMapJumpYVel;
            savedY = obj->gob_ypos;
            obj->gob_ypos = iMapJumpY;
        }
        savedXScale = obj->gob_xScale;
        savedYScale = obj->gob_yScale;
        savedPixc = obj->gob_pixc;
        if (obj->gob_xScale == 0) {
            obj->gob_xScale = obj->gob_yScale;
        }
        else if (obj->gob_yScale == 0) {
            obj->gob_yScale = obj->gob_xScale;
        }
        jumpTick = obj->mpl_move + 2 + nMapJumpTicks;
        if (obj->gob_xScale <= 0) {
            obj->gob_xScale += jumpTick * iMapJumpScaleStep;
        }
        else {
            obj->gob_xScale -= jumpTick * iMapJumpScaleStep;
        }
        if (obj->gob_yScale <= 0) {
            obj->gob_yScale += jumpTick * iMapJumpScaleStep;
        }
        else {
            obj->gob_yScale -= jumpTick * iMapJumpScaleStep;
        }
        obj->gob_lastShown = 0;
    }
    else if (obj->mpl_move == MM_WALKS && obj->mpl_steps > 5) {
        /* Trail is full: draw him at its oldest position */
        obj->mpl_dir = obj->mpl_wantedDir;
        MapPlayerFaceDirection(obj, oMapPath.gob_xpos - aMapTrail[3].x, oMapPath.gob_ypos - aMapTrail[3].y);
        MapPlayerChooseTurn(obj);
        MapPlayerTurnStep(obj);
        obj->gob_xpos = aMapTrail[3].x;
        obj->gob_ypos = aMapTrail[3].y;
        MapTrailPush(3);
    }
    else if (obj->mpl_move != MM_ARRIVES) {
        /* The first 5 ticks of a path fill the trail */
        if (obj->mpl_steps != 0) {
            if (obj->mpl_steps == 1) {
                obj->mpl_dir = obj->mpl_wantedDir;
                MapPlayerFaceDirection(obj, oMapPath.gob_xpos - iMapPathStartX, oMapPath.gob_ypos - iMapPathStartY);
                MapPlayerChooseTurn(obj);
            }
            MapPlayerTurnStep(obj);
            MapTrailPush(min(obj->mpl_steps - 1, 3));
            obj->mpl_steps++;
            if (nMapTrailFilled < 4) {
                nMapTrailFilled++;
            }
        }
    }
    else {
        nTrailLeft = (nMapTrailFilled < 4 ? nMapTrailFilled - 1 : 4) - obj->mpl_steps;
        if (nTrailLeft == -2) {
            /* Arrived: the TV makes its sound */
            tv = M1_GetTv(obj->mpl_tvId);
            level = tv->mtv_level;
            if (level >= LV_GRAVE1 && (abLevelProgress[level] & LVP_FINISHED) != 0) {
                SND_PlaySound2D(SFX_LEVEL_FINISHED, SFX_2D_FULL_VOLUME);
            }
            else if (level >= LV_GRAVE1 && (abLevelProgress[level] & LVP_OPEN) != 0) {
                kind = LEVEL_WORLD(level);
                SND_PlaySound2D(aiTvSounds[kind], SFX_2D_FULL_VOLUME);
                if (kind == WORLD_REZ) {
                    SND_VoicePlay(VS_MAP_REZ_WORLD);
                }
            }
            else {
                SND_PlaySound2D(SFX_TV_LOCKED, SFX_2D_FULL_VOLUME);
            }
            obj->mpl_steps = nMapTrailFilled - 1;
            obj->mpl_dir = obj->mpl_wantedDir;
            if (obj->mpl_wantedDir != MD_DOWN) {
                obj->gob_currentFrameGroup = GMA_STAND;
                obj->mpl_nFrames = 8;
            }
            obj->mpl_wantedDir = MD_DOWN;
            obj->gob_xScale = oMapPath.gob_xScale;
            MapPlayerChooseTurn(obj);
        }
        MapPlayerTurnStep(obj);
        /* Uses up the rest of the trail. The original also reads aMapTrail[4] and [-1]: other variables, usually 0 */
        step = obj->mpl_steps;
        if (step >= 0 && step < COUNT_OF(aMapTrail) && aMapTrail[step].x != 0) {
            obj->gob_xpos = aMapTrail[step].x;
            obj->gob_ypos = aMapTrail[step].y;
        }
        obj->mpl_steps--;
        if (obj->mpl_steps < 0) {
            tv = M1_GetTv(obj->mpl_tvId);
            /* A map TV can be without a level (-1). The original reads aLevelInfo[-1] then: no sound either */
            if (tv->mtv_level >= 0 && LEVEL_WORLD(tv->mtv_level) == WORLD_CARTOON &&
                (abLevelProgress[tv->mtv_level] & LVP_OPEN) != 0) {
                SND_PlaySound2D(SFX_TV_LEAVE_CARTOON, SFX_2D_FULL_VOLUME);
            }
            obj->mpl_steps = 0;
            obj->mpl_move = MM_STANDS;
            obj->gob_currentFrameGroup = GMA_STAND;
            obj->mpl_nFrames = 8;
            obj->mpl_wantedDir = MD_DOWN;
            obj->gob_currentFrameIndex %= 8;
        }
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    /* Animation: half a frame per tick */
    frame = FIXED_INT(obj->mpl_frameClock);
    obj->gob_currentFrameIndex = frame;
    obj->mpl_frameClock += FIXED(0.5);
    if (frame >= obj->mpl_nFrames) {
        obj->mpl_frameClock = 0;
        obj->gob_currentFrameIndex = 0;
    }
    /* Undo the changes for the picture */
    if (bInJump) {
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = savedYScale;
        obj->gob_pixc = savedPixc;
        obj->gob_ypos = savedY;
    }
}

/* Walking animation. The pictures show Gex on his way to the left, for the right side they are mirrored */
static void MapPlayerSetWalk(MapPlayer *player, E_MAPANIM anim, bool bMirrored)
{
    player->gob_currentFrameGroup = anim;
    player->mpl_nFrames = 10;
    player->gob_xScale = bMirrored ? -oMapPath.gob_xScale : oMapPath.gob_xScale;
}

/* 0x42C860
   Picks the animation and the wanted direction from the movement */
void MapPlayerFaceDirection(MapPlayer *player, int dx, int dy)
{
    int absX;
    int absY;
    int longer;

    absX = abs(dx);
    absY = abs(dy);
    longer = max(absX, absY);
    if (absX < longer >> 1) {
        /* Mostly up or down */
        if (dy <= 0) {
            MapPlayerSetWalk(player, GMA_WALK_UP, false);
            player->mpl_wantedDir = MD_UP;
        }
        else {
            MapPlayerSetWalk(player, GMA_WALK_DOWN, false);
            player->mpl_wantedDir = MD_DOWN;
        }
        nMapPathPointsPerTick = 4;
        return;
    }
    if (absY < longer >> 1) {
        /* Mostly left or right */
        MapPlayerSetWalk(player, GMA_WALK_LEFT, dx > 0);
        player->mpl_wantedDir = dx > 0 ? MD_RIGHT : MD_LEFT;
        nMapPathPointsPerTick = 4;
        return;
    }
    /* Diagonals are walked at half the points per tick */
    nMapPathPointsPerTick = 2;
    if (dx > 0 && dy < 0) {
        MapPlayerSetWalk(player, GMA_WALK_UP_LEFT, true);
        player->mpl_wantedDir = MD_UP_RIGHT;
    }
    else if (dx < 0 && dy > 0) {
        MapPlayerSetWalk(player, GMA_WALK_DOWN_LEFT, false);
        player->mpl_wantedDir = MD_DOWN_LEFT;
    }
    else if (dx > 0 && dy > 0) {
        MapPlayerSetWalk(player, GMA_WALK_DOWN_LEFT, true);
        player->mpl_wantedDir = MD_DOWN_RIGHT;
    }
    else {
        MapPlayerSetWalk(player, GMA_WALK_UP_LEFT, false);
        player->mpl_wantedDir = MD_UP_LEFT;
    }
}

/* 0x42CA40
   One step from the current to the wanted direction */
void MapPlayerTurnStep(MapPlayer *player)
{
    if (player->mpl_dir == player->mpl_wantedDir) {
        return;
    }
    player->mpl_dir += player->mpl_turnStep;
    /* Off by one: direction 8 has no picture, so the old one stays for a tick */
    if (player->mpl_dir > NUM_MAP_DIRS) {
        player->mpl_dir -= NUM_MAP_DIRS;
    }
    switch (player->mpl_dir) {
    case MD_UP:
        MapPlayerSetWalk(player, GMA_WALK_UP, false);
        break;
    case MD_UP_RIGHT:
        MapPlayerSetWalk(player, GMA_WALK_UP_LEFT, true);
        break;
    case MD_RIGHT:
        MapPlayerSetWalk(player, GMA_WALK_LEFT, true);
        break;
    case MD_DOWN_RIGHT:
        MapPlayerSetWalk(player, GMA_WALK_DOWN_LEFT, true);
        break;
    case MD_DOWN:
        MapPlayerSetWalk(player, GMA_WALK_DOWN, false);
        break;
    case MD_DOWN_LEFT:
        MapPlayerSetWalk(player, GMA_WALK_DOWN_LEFT, false);
        break;
    case MD_LEFT:
        MapPlayerSetWalk(player, GMA_WALK_LEFT, false);
        break;
    case MD_UP_LEFT:
        MapPlayerSetWalk(player, GMA_WALK_UP_LEFT, false);
        break;
    }
}

/* 0x42CBA0
   Gex on the world map: empty */
void MapPlayerClid(GXObject *obj, CollideInfo *info)
{
}
