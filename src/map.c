#include "gex.h"

/* 0x429A00
   Level TV on the map (type 220) for level mtv_level. mtv_flags 0x200 = only when the level is open */
void MapTvInit(MapTv *obj, int bRemoved)
{
    int level;
    E_MAPTV tvFlags;

    level = obj->mtv_level;
    if (level == -1) {
        obj->gob_currentFrameIndex = -1;
    }
    else {
        tvFlags = obj->mtv_flags;
        if ((tvFlags & MTV_NO_PICTURE) == 0) {
            if ((tvFlags & MTV_ONLY_WHEN_OPEN) == 0) {
                obj->gob_currentFrameIndex = 0;
            }
            else if ((abLevelProgress[level] & LVP_OPEN) == 0) {
                obj->gob_currentFrameIndex = -1;
                obj->mtv_flags = tvFlags | MTV_HIDDEN;
            }
            else {
                obj->gob_currentFrameIndex = 0;
                obj->mtv_flags = tvFlags & ~MTV_HIDDEN;
            }
        }
        else {
            obj->gob_currentFrameIndex = -1;
            if ((abLevelProgress[level] & LVP_OPEN) == 0) {
                obj->mtv_flags = tvFlags | MTV_HIDDEN;
            }
            else {
                obj->mtv_flags = tvFlags & ~MTV_HIDDEN;
            }
        }
    }
    if ((obj->mtv_flags & MTV_REZ_DOME) != 0) {
        if ((abLevelProgress[level] & LVP_OPEN) != 0) {
            iRezDomeState = 0;
            return;
        }
        iRezDomeState = -1;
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

/* 0x429B40
   Map TV that leads to this level */
MapTv *M1_FindTvForLevel(int level)
{
    MapTv *obj;
    int i;

    for (i = 0; i < 10; i++) {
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
   Map TV that leads to another world (levels 0x31-0x36) */
MapTv *M1_FindOtherWorldTv(void)
{
    MapTv *obj;
    E_LEVEL level;
    int i;

    for (i = 0; i < 10; i++) {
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
   Map TV with flag 0x80000000 */
MapTv *M1_FindMarkedTv(void)
{
    MapTv *obj;
    int i;

    for (i = 0; i < 10; i++) {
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

    for (i = 0; i < 10; i++) {
        picture = (MapTvPicture *)alstActiveObjs[i].lst_head;
        while (picture->gob_node.nd_next != NULL) {
            if (picture->gob_type == OBT_MAP_TV_PICTURE && (uint)picture->mtp_tvAndLevel >> 16 == level) {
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

    for (i = 0; i < 10; i++) {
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

/* Low byte of mtp_state: 0x10 = hidden, 0x20 = first tick, 0x40 = no picture, bits 0-3 = 1 off, 2 turns on, 3 on,
   4 changes to "finished", 5 finished, 6 burst of static */
static void MapTvPictureSetState(MapTvPicture *obj, uint state)
{
    obj->mtp_state = (obj->mtp_state & 0xffffff00) | state;
}

/* mtp_frameRange: first frame in the lower, last frame in the upper half */
static void MapTvPictureSetFrames(MapTvPicture *obj, int first, int nFrames)
{
    obj->mtp_frameRange = ((first + nFrames - 1) << 16) | FIXED_FRACTION(first);
}

/* Time until the next burst of static */
static void MapTvPictureChooseBurst(MapTvPicture *obj)
{
    obj->mtp_burstTime = FIXED(UTL_ReallyRandom32() & 0x5f);
}

/* State 0: the bar is closed */
static void RemoteBarIdle(RemoteBar *bar)
{
    GXObject *player;
    MapTv *tv;
    uint remote;

    remote = PlayerTakeHeldRemote();
    if (remote == 4) {
        /* No new remote: wait for tail-whip/Tab to open the bar */
        if (abPadPressed.tail != 0 || cLastKey == VK_TAB) {
            bRemoteBarBusy = 1;
            bar->rba_targetY = GEX_POS(24);
            bar->gob_state = 1;
            SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
            return;
        }
        RemoteBarSlide(bar);
        bRemoteBarBusy = 0;
        if (bar->rba_nRemotes != 0 && bar->rba_y == GEX_POS(-64) && bGuideTurnOnTvShown == 0 && bShowGuideBoxes != 0) {
            bGuideTurnOnTvShown = 1;
            MNU_InGameDialogBox(GEX_POS(160), GEX_POS(110), pszGuideTurnOnTV, 1);
        }
        if (iCurrentLevel == LV_MAP_DOME && M1_GetLevelRemoteState(21) != 0) {
            abLevelProgress[LV_MAP_REZ] |= LVP_OPEN;
        }
    }
    else if (remote == 3) {
        /* Kind 3 special item: fly it toward the marked TV with "Press any key" (state 6) */
        if (bProgressCheatUsed != 0) {
            return;
        }
        bar->rba_targetY = GEX_POS(-64);
        bar->gob_state = 6;
        SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        tv = M1_FindMarkedTv();
        if (tv == NULL) {
            bar->rba_pieceXStep = 0;
            bar->rba_pieceYStep = GEX_POS(2);
        }
        else {
            bar->rba_pieceXStep = (tv->gob_xpos - 0x9fffed) / 20;
            bar->rba_pieceYStep = (tv->gob_ypos - 0x4fffed) / 20;
        }
        bar->rba_pieceX = GEX_POS(160);
        bar->rba_pieceY = GEX_POS(80);
        bar->rba_pieceScale = FIXED(1);
        bar->rba_pieceTicks = 50;
    }
    else {
        /* Level remote: mark it in the bar, then fly it from Gex into its slot (states 7, 8). Bits 0-7 = kind,
           8-23 = level, 24-27 = colour */
        player = M1_FindObjectByType(OBT_MAP_PLAYER);
        if (player == NULL) {
            DEBUG_PrintToDebugger("ERROR: Couldn't find GX on map\n");
        }
        bar->rba_flyLevel = (remote >> 8) & 0xffff;
        abBarRemote[bar->rba_flyLevel] = ((remote >> 24) & 0xf) + 1;
        abLevelProgress[bar->rba_flyLevel] |= abRemoteKindProgressBit[remote & 0xff];
        bar->rba_targetY = GEX_POS(24);
        bar->rba_nRemotes = M1_CountBarRemotes();
        bRemoteBarBusy = 1;
        bar->gob_state = 7;
        if (bar->rba_y != bar->rba_targetY) {
            SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        }
        bar->rba_selected = RemoteBarSlotOf(bar, bar->rba_flyLevel);
        bar->rba_flyX = player->gob_xpos;
        bar->rba_flyY = player->gob_ypos;
        bar->rba_slotX = RemoteBarSlotX(bar, bar->rba_flyLevel);
        bar->rba_flyScale = FIXED(0.25);
        bar->rba_flyTicks = 20;
        bar->rba_flyXStep = (bar->rba_slotX - bar->rba_flyX + 19) / 20;
        bar->rba_flyYStep = (0x360013 - bar->rba_flyY) / 20;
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
        DEBUG_PrintToDebugger("ERROR: Remote is not for TV in this level!!!\n");
        return 0;
    }
    SND_PlaySound2D(SFX_REMOTE_ACCEPTED, SFX_2D_FULL_VOLUME);
    bar->rba_firedLevel = level;
    bar->rba_targetY = GEX_POS(-64);
    bar->rba_targetTv = tv;
    bar->gob_state = 4;
    SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
    return 1;
}

/* State 2: choose a remote with left/right; JUMP/Enter fires it, tail-whip/Tab/Esc closes the bar */
static void RemoteBarChoose(RemoteBar *bar)
{
    MapTv *tv;
    GXObject *obj;

    if (abPadPressed.tail != 0 || cLastKey == VK_TAB || cLastKey == VK_ESCAPE) {
        bar->rba_targetY = GEX_POS(-64);
        SND_PlaySound2D(SFX_REMOTE_BAR, SFX_2D_FULL_VOLUME);
        bar->gob_state = 3;
    }
    else if (abPadPressed.left != 0) {
        bar->rba_selected = max(bar->rba_selected - 1, 0);
    }
    else if (abPadPressed.right != 0) {
        bar->rba_selected = min(bar->rba_selected + 1, bar->rba_nRemotes);
    }
    else if (abPadPressed.jump != 0 || cLastKey == VK_RETURN) {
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
            tv->gob_type = ~OBT_SCENERY;
        }
        while ((obj = M1_FindObjectByType(~OBT_SCENERY)) != NULL) {
            obj->gob_type = OBT_MAP_TV;
        }
        bar->rba_targetY = GEX_POS(-64);
        bar->gob_state = 3;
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
        world = level & 0xf;
        picture->mtp_tvAndLevel = (level << 16) | (picture->mtp_tvAndLevel & 0xffff);
        picture->mtp_kind = (picture->mtp_kind & 0xffff0000) | world;
        MapTvPictureSetFrames(picture, aiTvPicFirstFrame[world], anTvPicFrames[world]);
        picture->gob_currentFrameIndex = aiTvPicFirstFrame[world];
        picture->mtp_frameClock = FIXED(picture->gob_currentFrameIndex);
        bar->rba_targetTv->mtv_level = level;
    }
    bar->rba_targetTv = NULL;
    bar->rba_nRemotes = M1_CountBarRemotes();
    bar->rba_selected = 0;
    bar->gob_state = 0;
    bRemoteBarBusy = 0;
}

/* 0x429CE0
   Remote bar of the maps. States: 0 closed, new remotes fly in; 1 opens; then choose a remote, shoot at its TV
   and open the level */
void RemoteBarDoit(RemoteBar *bar)
{
    switch (bar->gob_state) {
    case 0:
        RemoteBarIdle(bar);
        break;
    case 1:
        /* The bar slides in; show the controls hint once */
        if (RemoteBarSlide(bar) != 0) {
            if (bar->rba_nRemotes != 0 && bGuideControlsShown == 0 && bShowGuideBoxes != 0) {
                bGuideControlsShown = 1;
                MNU_InGameDialogBox(GEX_POS(160), GEX_POS(110), pszGuideControls, 2);
            }
            bar->gob_state = 2;
        }
        break;
    case 2:
        RemoteBarChoose(bar);
        break;
    case 3:
        /* The bar slides out, back to idle */
        if (RemoteBarSlide(bar) != 0) {
            bar->gob_state = 0;
            bRemoteBarBusy = 0;
        }
        break;
    case 4:
        /* Once the bar is hidden: laser for 30 ticks (RemoteBarDraw counts them) */
        if (RemoteBarSlide(bar) != 0) {
            SND_PlaySound2D(SFX_REMOTE_LASER, SFX_2D_FULL_VOLUME);
            bar->rba_laserTicks = 30;
            bar->gob_state = 5;
        }
        break;
    case 5:
        if (bar->rba_laserTicks == 0) {
            RemoteBarOpenLevel(bar);
        }
        break;
    case 6:
        /* Special item: 50 ticks, it flies in the last 20 */
        RemoteBarSlide(bar);
        if (bar->rba_pieceTicks == 0) {
            bar->gob_state = 0;
            break;
        }
        if (bar->rba_pieceTicks == 25) {
            MNU_InGameDialogBox(bar->gob_xpos, bar->gob_ypos - GEX_POS(24), pszPressAnyKey, 0);
        }
        bar->rba_pieceTicks--;
        if (bar->rba_pieceTicks <= 20) {
            bar->rba_pieceX += bar->rba_pieceXStep;
            bar->rba_pieceY += bar->rba_pieceYStep;
            bar->rba_pieceScale -= 2868;
        }
        break;
    case 7:
        /* The bar slides in for the new remote */
        if (RemoteBarSlide(bar) != 0) {
            bar->gob_state = 8;
            SND_PlaySound2D(SFX_REMOTE_LASER, SFX_2D_FULL_VOLUME);
        }
        break;
    case 8:
        /* The remote flies into its slot in 20 ticks, then the bar hides */
        if (bar->rba_flyTicks != 0) {
            bar->rba_flyTicks--;
            bar->rba_flyX += bar->rba_flyXStep;
            bar->rba_flyY += bar->rba_flyYStep;
            bar->rba_flyScale += 2458;
        }
        else {
            bar->rba_targetY = GEX_POS(-64);
            bar->rba_flyLevel = -1;
            bar->gob_state = 0;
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
            return (4 - bar->rba_selected + i) * 0x280000;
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
    int target;
    int y;

    target = bar->rba_targetY;
    y = bar->rba_y;
    if (y < target) {
        bar->rba_y = y + GEX_POS(4);
        if (target <= y + GEX_POS(4)) {
            bar->rba_y = target;
            return 1;
        }
    }
    else {
        if (y <= target) {
            return 1;
        }
        bar->rba_y = y - GEX_POS(4);
        if (y - GEX_POS(4) <= target) {
            bar->rba_y = target;
            return 1;
        }
    }
    return 0;
}

/* 0x42A690
   Draws the bar, its remotes and the laser from the remote to the TV */
void RemoteBarDraw(RemoteBar *bar)
{
    char text[16];
    int angle;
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
    bar->gob_currentFrameGroup = 18;
    bar->gob_flags2 |= OB2_NO_INTERPOLATION;
    bar->gob_currentFrameIndex = 0;
    bar->gob_xpos = 0;
    bar->gob_pixc = 0x1281;
    GOB_DisplayObject((GXObject *)bar);
    bar->gob_pixc = 0;
    /* Laser: while the state-5 timer runs, stretch cel 31 from the remote slot to the TV (colour cycles), spark cel 30
       on the TV */
    if (bar->rba_laserTicks != 0) {
        bar->rba_laserTicks--;
        x = RemoteBarSlotX(bar, bar->rba_firedLevel);
        if (x != 0) {
            tvX = bar->rba_targetTv->gob_xpos;
            tvY = bar->rba_targetTv->gob_ypos;
            angle = UTL_CoarseAngle(x, GEX_POS(54), tvX, tvY);
            bar->gob_pixc = auLaserPixc[iLaserPixcIndex];
            iLaserPixcIndex++;
            if (auLaserPixc[iLaserPixcIndex] == 0) {
                iLaserPixcIndex = 0;
            }
            bar->gob_currentFrameGroup = 31;
            bar->gob_currentFrameIndex = 0;
            halfW = aLaserHalfWidth[angle >> 21].x;
            halfH = aLaserHalfWidth[angle >> 21].y;
            GOB_DisplayCelToQuad((GXObject *)bar, 0, x + halfW, GEX_POS(54) + halfH, x - halfW, GEX_POS(54) - halfH,
                                 tvX - halfW, tvY - halfH, tvX + halfW, tvY + halfH);
            bar->gob_xpos = tvX;
            bar->gob_ypos = tvY;
            bar->gob_currentFrameGroup = 30;
            bar->gob_currentFrameIndex = 0;
            bar->gob_angle = FIXED(UTL_ReallyRandom32() & 0xff);
            GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
            bar->gob_angle = 0;
            bar->gob_pixc = 0;
        }
    }
    /* Left end of the bar, or an arrow if there are more remotes on this side */
    x = (4 - bar->rba_selected) * 0x280000;
    if (bar->rba_y > GEX_POS(-64)) {
        bar->gob_ypos = bar->rba_y + GEX_POS(40);
        if (x <= GEX_POS(40)) {
            bar->gob_currentFrameGroup = 21;
            bar->gob_currentFrameIndex = 0;
            bar->gob_xpos = GEX_POS(40);
            GOB_DisplayObject((GXObject *)bar);
        }
        else {
            bar->gob_currentFrameGroup = 20;
            bar->gob_currentFrameIndex = iBarScrollFrame;
            bar->gob_xpos = x;
            GOB_DisplayObject((GXObject *)bar);
            iBarScrollFrame = bar->gob_currentFrameIndex + 1;
        }
    }
    if (bar->rba_nRemotes != 0) {
        /* The remotes, 40 pixels each */
        level = M1_NthBarRemoteLevel(0, bar->rba_firstSlot + 1);
        for (i = 0; i < bar->rba_nRemotes; i++) {
            x += GEX_POS(40);
            if (bar->rba_flyLevel != level) {
                if (bar->rba_y > GEX_POS(-64) && x >= GEX_POS(280)) {
                    /* No more room: right end of the bar */
                    xScale = bar->gob_xScale;
                    bar->gob_xScale = -xScale;
                    bar->gob_currentFrameGroup = 21;
                    bar->gob_currentFrameIndex = 0;
                    bar->gob_xpos = GEX_POS(280);
                    bar->gob_ypos = bar->rba_y + GEX_POS(40);
                    GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
                    bar->gob_xScale = xScale;
                    break;
                }
                abBarRemoteFrameDelay[level]--;
                if (abBarRemoteFrameDelay[level] > 64) {
                    abBarRemoteFrameDelay[level] = 2;
                    abBarRemoteFrame[level]++;
                }
                bar->gob_currentFrameGroup =
                    abRemoteBarGroup[abBarRemote[level] + (aLevelInfo[level].flags & 0xf) * 3 - 1];
                bar->gob_currentFrameIndex = abBarRemoteFrame[level];
                bar->gob_xpos = x;
                if (bar->rba_targetTv != NULL && bar->rba_firedLevel == level) {
                    bar->gob_ypos = GEX_POS(54);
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
        bar->gob_currentFrameGroup = abRemoteBarGroup[abBarRemote[level] + (aLevelInfo[level].flags & 0xf) * 3 - 1];
        bar->gob_currentFrameIndex = 0;
        bar->gob_xpos = bar->rba_flyX;
        bar->gob_ypos = bar->rba_flyY;
        bar->gob_xScale = bar->rba_flyScale;
        bar->gob_yScale = bar->rba_flyScale;
        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
        bar->gob_xScale = FIXED(1);
        bar->gob_yScale = FIXED(1);
    }
    else if (bar->rba_nRemotes != 0 || bar->rba_y > GEX_POS(-64)) {
        /* Frame around the selected remote */
        bar->gob_currentFrameGroup = 19;
        bar->gob_currentFrameIndex = 0;
        bar->gob_xpos = GEX_POS(160);
        if (bar->rba_nRemotes != 0 && bar->rba_targetTv != NULL) {
            bar->gob_ypos = GEX_POS(64);
        }
        else {
            bar->gob_ypos = bar->rba_y + GEX_POS(40);
        }
        GOB_DisplayObject((GXObject *)bar);
    }
    if (bar->gob_state == 6) {
        /* A piece of the map, then the password */
        bar->gob_xScale = bar->rba_pieceScale;
        bar->gob_yScale = bar->rba_pieceScale;
        bar->gob_xpos = bar->rba_pieceX;
        bar->gob_ypos = bar->rba_pieceY;
        bar->gob_currentFrameGroup = 29;
        bar->gob_currentFrameIndex = 0;
        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
        if (bar->rba_pieceScale == FIXED(1)) {
            M1_MakePassword(text);
            width = TXT_PixelLength(text);
            DrawARect(NULL, bar->gob_xpos + (GEX_POS(-8) - width) / 2 + GEX_POS(6), bar->gob_ypos - GEX_POS(9),
                      width + GEX_POS(8), GEX_POS(13), 0, 0x1f81);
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
    obj->msc_state |= 2;
}

/* 0x42ABA0
   Map scenery: appears when the level of its TV opens */
void MapSceneryDoit(MapScenery *obj)
{
    MapTv *tv;
    int level;
    bool bShown;

    /* msc_state: 2 = first tick, 1 = waits until the level of its TV opens */
    if ((obj->msc_state & 2) == 0) {
        level = (uint)obj->msc_tvAndLevel >> 16;
        if ((obj->msc_state & 1) != 0 && (abLevelProgress[level] & LVP_OPEN) != 0) {
            /* Option 2: it disappears now, else it appears (option 1: without the effect) */
            if ((obj->msc_options & 2) != 0) {
                obj->gob_currentFrameIndex = -1;
            }
            else {
                obj->gob_currentFrameIndex = 0;
                if ((obj->msc_options & 1) == 0) {
                    RezInObject((GXObject *)obj);
                }
            }
            obj->msc_state &= ~1;
        }
        return;
    }
    tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->msc_tvAndLevel & 0xffff);
    level = tv->mtv_level;
    if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (tv->mtv_flags & MTV_HIDDEN) != 0 &&
        (abLevelProgress[level] & (LVP_FINISHED | LVP_OPEN)) != (LVP_FINISHED | LVP_OPEN)) {
        obj->msc_state |= 1;
        bShown = (obj->msc_options & 2) != 0;
        obj->gob_currentFrameIndex = bShown ? 0 : -1;
    }
    else if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (tv->mtv_flags & MTV_HIDDEN) == 0 &&
             (obj->msc_options & 2) != 0) {
        obj->gob_currentFrameIndex = -1;
    }
    obj->msc_tvAndLevel = (obj->msc_tvAndLevel & 0xffff) | (level << 16);
    obj->msc_state &= ~2;
}

/* 0x42ACB0
   Normal draw, then the next animation frame */
void MapSceneryDraw(MapScenery *obj)
{
    int step;

    GOB_DisplayObject((GXObject *)obj);
    if (obj->gob_currentFrameIndex != -1) {
        obj->msc_frameClock += obj->msc_frameSpeed;
        step = obj->msc_frameClock >> 16;
        obj->gob_currentFrameIndex += step;
        if (step > 1) {
            obj->msc_frameClock = 0;
        }
    }
}

/* 0x42AD00
   Picture on a level TV (type 270). mtp_bBig = 1 big, else small; mtp_tvAndLevel = TV id | level << 16;
   mtp_frameRange = first | last frame << 16
   mtp_frameClock = frame (16.16); mtp_frameSpeed = frames per tick; mtp_state & 0xf = state: 1 off, 2 turns
   on, 3 on, 4 level just done, 5 done, 6 static burst
   mtp_state flags: 0x10 hidden until open, 0x20 not set up yet, 0x40 no picture, bits 8-11 = state after the
   burst; mtp_kind = kind of level; mtp_burstTime = time to the next burst */
void MapTvPictureInit(MapTvPicture *obj, int bRemoved)
{
    obj->gob_currentFrameIndex = -1;
    obj->gob_currentFrameGroup = 1;
    if (obj->mtp_bBig != 1) {
        obj->gob_currentFrameGroup = 0;
    }
    obj->mtp_state = (obj->mtp_state & 0xffffff20U) | 0x20;
}

/* First tick: the TVs exist only now */
static void MapTvPictureSetup(MapTvPicture *obj)
{
    MapTv *tv;
    uint progress;
    uint noPicture;
    int level;
    int kind;

    tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mtp_tvAndLevel & 0xffff);
    level = tv->mtv_level;
    kind = aLevelInfo[level].flags & 0xf;
    progress = abLevelProgress[level] & (LVP_FINISHED | LVP_OPEN);
    noPicture = (tv->mtv_flags & MTV_NO_PICTURE) != 0 ? 0x40 : 0;
    if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (tv->mtv_flags & MTV_HIDDEN) != 0 &&
        progress != (LVP_FINISHED | LVP_OPEN)) {
        /* Nothing to see until the level opens */
        MapTvPictureSetState(obj, 0x11 | noPicture);
        obj->gob_currentFrameIndex = -1;
    }
    else {
        if ((progress & LVP_FINISHED) != 0) {
            MapTvPictureSetState(obj, 5 | noPicture);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[8];
            if (noPicture == 0) {
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[8], anTvPicFrames[8]);
            }
        }
        else if ((progress & LVP_OPEN) != 0) {
            MapTvPictureSetState(obj, 3 | noPicture);
            obj->mtp_kind &= 0xffff;
            if (noPicture == 0) {
                /* Not all TVs start with the same frame */
                obj->gob_currentFrameIndex = aiTvPicFirstFrame[kind] + tv->mtv_id % anTvPicFrames[kind];
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[kind], anTvPicFrames[kind]);
                MapTvPictureChooseBurst(obj);
            }
        }
        else {
            /* Off */
            MapTvPictureSetState(obj, 1 | noPicture);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[0];
            if (noPicture == 0) {
                MapTvPictureSetFrames(obj, aiTvPicFirstFrame[0], anTvPicFrames[0]);
                MapTvPictureChooseBurst(obj);
            }
        }
        if (noPicture != 0) {
            obj->gob_currentFrameIndex = -1;
        }
        else {
            obj->mtp_frameSpeed = (obj->mtp_frameSpeed & 0xffff0000) | 0x4000;
        }
    }
    obj->mtp_tvAndLevel = (obj->mtp_tvAndLevel & 0xffff) | (level << 16);
    obj->mtp_kind = (obj->mtp_kind & 0xffff0000) | kind;
    obj->mtp_frameClock = FIXED(obj->gob_currentFrameIndex);
}

/* 0x42AD40
   Sets up the picture and changes its state when the level opens or is done */
void MapTvPictureDoit(MapTvPicture *obj)
{
    uint state;
    uint progress;

    state = obj->mtp_state;
    if ((state & 0x20) != 0) {
        MapTvPictureSetup(obj);
        return;
    }
    progress = abLevelProgress[(uint)obj->mtp_tvAndLevel >> 16];
    if ((state & 0xf) == 1 && (progress & LVP_OPEN) != 0) {
        /* The level has been opened */
        if ((state & 0x40) != 0) {
            obj->gob_currentFrameIndex = -1;
            MapTvPictureSetState(obj, 3);
        }
        else {
            SND_PlaySound2D(SFX_LEVEL_OPENS, SFX_2D_FULL_VOLUME);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[9];
            if ((obj->mtp_state & 0x10) != 0) {
                RezInObject((GXObject *)obj);
            }
            MapTvPictureSetState(obj, 2);
            MapTvPictureSetFrames(obj, obj->gob_currentFrameIndex, anTvPicFrames[9]);
            obj->mtp_frameClock = FIXED(obj->gob_currentFrameIndex);
            obj->mtp_frameSpeed = (obj->mtp_frameSpeed & 0xffff0000) | 0x8000;
        }
        obj->mtp_kind &= 0xffff;
    }
    else if ((state & 0xf) == 3 && (progress & LVP_FINISHED) != 0) {
        /* The level has been finished */
        if ((state & 0x40) != 0) {
            obj->gob_currentFrameIndex = -1;
            MapTvPictureSetState(obj, 3);
        }
        else {
            SND_PlaySound2D(SFX_LEVEL_FINISHED, SFX_2D_FULL_VOLUME);
            MapTvPictureSetState(obj, 4);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[10];
            MapTvPictureSetFrames(obj, aiTvPicFirstFrame[10], anTvPicFrames[10]);
            obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[10]);
            obj->mtp_burstTime = 0;
            obj->mtp_frameSpeed = (obj->mtp_frameSpeed & 0xffff0000) | 0x4000;
        }
    }
}

/* End of the animation: next state, or the same frames again */
static void MapTvPictureAnimEnd(MapTvPicture *obj)
{
    int kind;

    switch (obj->mtp_state & 0xf) {
    case 2:
        SND_PlaySound2D(aiTvSounds[obj->mtp_kind & 0xf], SFX_2D_FULL_VOLUME);
        MapTvPictureSetState(obj, 3);
        kind = obj->mtp_kind & 0xf;
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[kind], anTvPicFrames[kind]);
        obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[kind]);
        MapTvPictureChooseBurst(obj);
        break;
    case 4:
        MapTvPictureSetState(obj, 5);
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[8], anTvPicFrames[8]);
        obj->mtp_frameClock = FIXED(aiTvPicFirstFrame[8]);
        break;
    case 6:
        /* End of the static: back to the state before it (bits 8-11), at the same frame */
        if (((obj->mtp_state >> 8) & 0xf) == 3) {
            MapTvPictureSetState(obj, 3);
            kind = obj->mtp_kind & 0xf;
        }
        else {
            MapTvPictureSetState(obj, 1);
            kind = 0;
        }
        MapTvPictureSetFrames(obj, aiTvPicFirstFrame[kind], anTvPicFrames[kind]);
        obj->mtp_frameClock = obj->mtp_burstTime;
        MapTvPictureChooseBurst(obj);
        break;
    default:
        obj->mtp_frameClock = FIXED(obj->mtp_frameRange);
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
    int speed;
    int kind;

    state = obj->mtp_state & 0xf;
    if (state == 2 && (obj->mtp_frameClock & 0xffff) == 0 &&
        ((obj->gob_currentFrameIndex - aiTvPicFirstFrame[9]) & 7) == 0) {
        /* A sound every 8 frames while it turns on */
        SND_PlaySound2D(SFX_TV_TURNS_ON, SFX_2D_FULL_VOLUME);
    }
    GOB_DisplayObject((GXObject *)obj);
    state = obj->mtp_state & 0xf;
    if (state == 3 || (state == 6 && ((obj->mtp_state >> 8) & 0xf) == 3)) {
        /* The remote symbol blinks over the picture of an open level. Upper byte of mtp_kind = step */
        savedPixc = obj->gob_pixc;
        savedIndex = obj->gob_currentFrameIndex;
        obj->gob_pixc = auTvBlinkPixc[obj->mtp_kind >> 24];
        obj->gob_currentFrameIndex = obj->mtp_bBig == 1 ? 165 : 151;
        GOB_DisplayObject((GXObject *)obj);
        obj->gob_currentFrameIndex = savedIndex;
        obj->gob_pixc = savedPixc;
        obj->mtp_kind += 0x1000000;
        if ((obj->mtp_kind >> 24) >= 2) {
            obj->mtp_kind &= 0xffff;
        }
    }
    speed = obj->mtp_frameSpeed & 0xffff;
    if (speed == 0) {
        return;
    }
    obj->mtp_frameClock += speed;
    if ((obj->mtp_frameClock >> 16) > (obj->mtp_frameRange >> 16)) {
        MapTvPictureAnimEnd(obj);
    }
    if ((obj->mtp_state & 0xf) == 3) {
        obj->mtp_burstTime -= speed;
        if (obj->mtp_burstTime < speed) {
            /* Time for a burst of static. It is only heard when Gex stands at this TV */
            player = (MapPlayer *)M1_FindObjectByType(OBT_MAP_PLAYER);
            if ((player->mpl_tvAndNextPath & 0xffff) == (obj->mtp_tvAndLevel & 0xffff)) {
                SND_PlaySound2D(SFX_TV_STATIC, SFX_2D_FULL_VOLUME);
            }
            /* Remember the frame and the state for the end of it */
            obj->mtp_burstTime = obj->mtp_frameClock;
            obj->mtp_state = (obj->mtp_state & ~0xf00) | ((obj->mtp_state & 0xf) << 8);
            MapTvPictureSetState(obj, 6);
            kind = obj->mtp_kind & 0xf;
            if (obj->mtp_bBig == 1) {
                MapTvPictureSetFrames(obj, aiTvBurstFirstFrameBig[kind], anTvBurstFramesBig[kind]);
                obj->mtp_frameClock = FIXED(aiTvBurstFirstFrameBig[kind]);
            }
            else {
                MapTvPictureSetFrames(obj, aiTvBurstFirstFrameSmall[kind], anTvBurstFramesSmall[kind]);
                obj->mtp_frameClock = FIXED(aiTvBurstFirstFrameSmall[kind]);
            }
        }
    }
    obj->gob_currentFrameIndex = obj->mtp_frameClock >> 16;
}

/* What Gex says on the map depends on the world (mpl_packed & 0xf); nothing on map 5, Planet X */
static void MapPlayerSpeak(MapPlayer *player)
{
    int voice;

    switch (player->mpl_packed & 0xf) {
    case 1:
        voice = 8;
        break;
    case 2:
        voice = 46;
        break;
    case 3:
        voice = 30;
        break;
    case 4:
    case 7:
        voice = 57;
        break;
    case 6:
        voice = 39;
        break;
    default:
        return;
    }
    SND_VoiceAddSituation(voice);
    SND_VoicePlay(voice);
}

/* 0x42B530
   Gex on the world map (type 223). mpl_steps = steps since the start of the path, mpl_tvAndNextPath = TV id |
   next path << 16,
   mpl_nFrames = number of frames, mpl_move = 0 stands, 1 walks, -1 arrives, below -2 jumps, mpl_frameClock =
   frame (16.16),
   mpl_dir / mpl_wantedDir = direction now / wanted (0 = up, clockwise to 7), mpl_packed = world | idle ticks
   << 4 | turn step << 24 */
void MapPlayerInit(MapPlayer *player)
{
    RemoteBar *bar;
    int i;

    nMapPathPointsPerTick = 4;
    iMapWarpState = 0;
    bMapPlayerPlaced = 0;
    player->mpl_steps = 0;
    player->mpl_dir = 4;
    player->mpl_wantedDir = 4;
    player->mpl_packed &= 0xffffff;
    player->gob_currentFrameGroup = 25;
    player->mpl_nFrames = 8;
    GOB_SetObjectDisplayPriority((GXObject *)player, 4);
    pPlayer = (GXPlayer *)player;
    bWorldMapMode = 1;
    bCameraFollowEnabled = 0;
    /* The bar with the remotes at the top is a scenery object with its own functions */
    bar = (RemoteBar *)GOB_AddObject(OBT_SCENERY, 0, 0, player->gob_objectLoadData);
    if (bar == NULL) {
        DEBUG_PrintToDebugger("ERROR:Couldn't create bar object\n");
    }
    bar->gob_initFunc = NULL;
    bar->gob_doitFunc = (ObjectFunc *)RemoteBarDoit;
    bar->gob_drawFunc = (ObjectFunc *)RemoteBarDraw;
    GOB_SetObjectDisplayPriority((GXObject *)bar, 9);
    bar->rba_y = GEX_POS(-64);
    bar->rba_targetY = GEX_POS(-64);
    bar->rba_nRemotes = M1_CountBarRemotes();
    bar->rba_flyLevel = -1;
    for (i = 0; i < 144; i++) {
        /* Start every remote in the bar with another frame */
        abBarRemoteFrame[i] = UTL_ReallyRandom32() & 0x1f;
    }
    /* All 5 pieces found: gives the remote for level 0x35 (Planet X) */
    if (uRemotePieces == 0x1f && M1_GetLevelRemoteState(0x35) == 0) {
        PlayerAddHeldRemote(0x1003500);
    }
    /* World 0x32 open but 0x31 not: gives the remote for 0x31 */
    if (M1_GetLevelRemoteState(0x32) != 0 && M1_GetLevelRemoteState(0x31) == 0) {
        PlayerAddHeldRemote(0x1003100);
    }
    iBarScrollFrame = 0;
    player->mpl_packed &= 0xffff000f;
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

    spark.gob_xpos = x;
    spark.gob_ypos = y;
    spark.gob_currentFrameIndex = 0;
    spark.gob_objectLoadData = pPlayerObjectLoadData;
    spark.gob_flags = 0;
    spark.gob_xScale = iMapWarpScale;
    spark.gob_yScale = iMapWarpScale;
    spark.gob_currentFrameGroup = GXA_ELECTRIC_SPARK;
    spark.gob_pixc = 0;
    spark.gob_plut = NULL;
    spark.gob_angle = (nMapWarpTimer * 0x570000) & 0xff0000;
    GOB_DisplayObjectScaleAndRotate(&spark);
}

/* Start of the walk to the next TV: copies the whole node object to oMapPath */
static void MapPlayerStartPath(MapPlayer *obj, MapNode *node)
{
    memcpy(&oMapPath, node, sizeof(oMapPath));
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
    obj->mpl_move = 1;
}

/* Jump button: into the TV he stands at */
static void MapPlayerEnterTv(MapPlayer *obj)
{
    MapTv *tv;
    E_LEVEL level;

    tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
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
        /* A TV with this same level and flag 1: warps to the TV mtv_door of it (Planet X) */
        if ((tv->mtv_flags & 0xff) == 1) {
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
        obj->mpl_move = -6;
        iMapJumpYVel = GEX_POS(-2);
    }
    else {
        obj->mpl_move = -25;
        iMapJumpYVel = GEX_POS(-0.5);
    }
    nMapJumpTicks = 2 - obj->mpl_move;
    iMapJumpScaleStep = 0x10000 / nMapJumpTicks;
    obj->gob_currentFrameGroup = 24;
    obj->mpl_nFrames = 8;
    obj->mpl_dir = obj->mpl_wantedDir;
    obj->mpl_wantedDir = 0;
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
        obj->mpl_tvAndNextPath = (obj->mpl_tvAndNextPath & 0xffff0000) | MapPlayerPlaceAtTv(obj, 0);
        SND_PlaySound2D(SFX_MAP_FALL_OUT, SFX_2D_FULL_VOLUME);
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
        bMapJumpingIn = 1;
        if ((tv->mtv_flags & MTV_SLOW_JUMP) == 0) {
            obj->mpl_move = -16;
            iMapJumpYVel = GEX_POS(2);
        }
        else {
            obj->mpl_move = -35;
            iMapJumpYVel = GEX_POS(0.5);
        }
        nMapJumpTicks = 2 - obj->mpl_move;
        iMapJumpScaleStep = 0x10000 / nMapJumpTicks;
        obj->gob_xScale = 0;
        obj->gob_yScale = 0;
        iMapJumpY = obj->gob_ypos - nMapJumpTicks * iMapJumpYVel;
    }
    /* He has landed */
    if (bMapJumpingIn != 0 && obj->mpl_move == -2) {
        bMapJumpingIn = 0;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
        obj->mpl_move = 0;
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
    if (obj->mpl_move < -2) {
        return;
    }
    /* mpl_packed: bits 0-3 = situation, bits 4-15 = ticks. After 400 ticks without a new one Gex says something */
    if ((obj->mpl_packed & 0xfff0) < 0x1900) {
        obj->mpl_packed = (obj->mpl_packed & 0xffff000f) | ((obj->mpl_packed + 0x10) & 0xfff0);
    }
    else {
        MapPlayerSpeak(obj);
        obj->mpl_packed &= 0xffff000f;
    }
    /* The jump into the TV is over: load the level */
    if (obj->mpl_move == -2) {
        SND_PlaySound2D(SFX_MAP_JUMP_IN, SFX_2D_FULL_VOLUME);
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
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
        if (abPadPressed.pause == 0 && (abPadPressed.jump != 0 || cLastKey == VK_RETURN)) {
            MapPlayerEnterTv(obj);
            return;
        }
        if (abPadPressed.left == 0 && abPadPressed.right == 0 && abPadPressed.up == 0 && abPadPressed.down == 0) {
            return;
        }
        /* The path to the neighbour on this side */
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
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
            DEBUG_Printf("TV %ld's path %ld does not exist\n", obj->mpl_tvAndNextPath & 0xffff, nodeId);
            return;
        }
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, node->mnd_destTv);
        if (tv == NULL) {
            DEBUG_Printf("Path %ld's destination TV %ld does not exist\n", nodeId, node->mnd_destTv);
            return;
        }
        if ((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0 && (abLevelProgress[tv->mtv_level] & LVP_OPEN) == 0) {
            return;
        }
        if ((tv->mtv_flags & MTV_CORNER) != 0) {
            /* Only a corner, go on without stopping */
            MapPlayerFindNextPath(obj, tv, obj->mpl_tvAndNextPath & 0xffff);
        }
        MapPlayerStartPath(obj, node);
        obj->mpl_steps = 1;
        obj->mpl_tvAndNextPath = (obj->mpl_tvAndNextPath & 0xffff0000) | node->mnd_destTv;
        /* He is drawn 4 ticks behind the path, so the trail starts empty */
        nMapTrailFilled = 0;
    }
    if (obj->mpl_move >= 0) {
        oldNewState = oMapPath.gob_newState;
        GOB_SaveOldState((GXObject *)&oMapPath);
        PlatformPathSkip(&oMapPath, nMapPathPointsPerTick);
        if (oMapPath.gob_newState != oldNewState) {
            /* End of the path: arrive, or go on with the next one */
            if ((obj->mpl_tvAndNextPath & 0xffff0000) == 0) {
                obj->mpl_move = -1;
            }
            else {
                node = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE, (uint)obj->mpl_tvAndNextPath >> 16);
                MapPlayerStartPath(obj, node);
                obj->mpl_tvAndNextPath = node->mnd_destTv & 0xffff;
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
        DEBUG_PrintToDebugger("ERROR: Couldn't find TV for level #%ld\n", iPrevLevel);
        tv = M1_FindMarkedTv();
        if (tv == NULL) {
            tv = (MapTv *)M1_FindObjectByType(OBT_MAP_TV);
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
    uint curTvId;
    MapNode *found;
    MapTv *destTv;
    int dir;
    int onlyPath;
    int pathId;

    curTvId = player->mpl_tvAndNextPath & 0xffff;
    onlyPath = 0;
    if (tv->mtv_id == curTvId) {
        player->mpl_tvAndNextPath = curTvId;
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
            if (fromTvId != found->mnd_destTv) {
                destTv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, found->mnd_destTv);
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
    player->mpl_tvAndNextPath = (player->mpl_tvAndNextPath & 0xffffU) | (onlyPath << 16);
}

/* 0x42C1A0
   Sets the turn step to the shorter way round */
void MapPlayerChooseTurn(MapPlayer *player)
{
    int absDiff;
    int turn;
    int diff;

    if (player->mpl_dir == player->mpl_wantedDir) {
        player->mpl_packed &= 0xffffff;
        return;
    }
    diff = player->mpl_wantedDir - player->mpl_dir;
    absDiff = diff;
    if (diff < 0) {
        absDiff = -diff;
    }
    /* More than half a turn: go the other way */
    turn = diff;
    if (absDiff > 4) {
        turn = 4 - ((int)absDiff % 4);
        if (diff > 0) {
            turn = -turn;
        }
    }
    if (turn < 0) {
        player->mpl_packed |= 0xff000000;
        return;
    }
    player->mpl_packed = (player->mpl_packed & 0xffffffU) | 0x1000000;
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
            obj->mpl_tvAndNextPath = (obj->mpl_tvAndNextPath & 0xffff0000) | iMapWarpTv;
            GOB_FindByTypeAndId(OBT_MAP_TV, iMapWarpTv);
            iMapWarpState = 2;
            nMapWarpTimer = 0;
        }
        else {
            iMapWarpState = 0;
        }
        return;
    }
    if (bMapJumpingIn != 0 && obj->mpl_move == -2) {
        /* He is out of the TV */
        bMapJumpingIn = 0;
        obj->mpl_move = 0;
        obj->gob_xScale = FIXED(1);
        obj->gob_yScale = FIXED(1);
    }
    bInJump = obj->mpl_move <= -2;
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
    else if (obj->mpl_move == 1 && obj->mpl_steps > 5) {
        /* Trail is full: draw him at its oldest position */
        obj->mpl_dir = obj->mpl_wantedDir;
        MapPlayerFaceDirection(obj, oMapPath.gob_xpos - aMapTrail[3].x, oMapPath.gob_ypos - aMapTrail[3].y);
        MapPlayerChooseTurn(obj);
        MapPlayerTurnStep(obj);
        obj->gob_xpos = aMapTrail[3].x;
        obj->gob_ypos = aMapTrail[3].y;
        MapTrailPush(3);
    }
    else if (obj->mpl_move != -1) {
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
            tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
            level = tv->mtv_level;
            if (level >= LV_GRAVE1 && (abLevelProgress[level] & LVP_FINISHED) != 0) {
                SND_PlaySound2D(SFX_LEVEL_FINISHED, SFX_2D_FULL_VOLUME);
            }
            else if (level >= LV_GRAVE1 && (abLevelProgress[level] & LVP_OPEN) != 0) {
                kind = aLevelInfo[level].flags & 0xf;
                SND_PlaySound2D(aiTvSounds[kind], SFX_2D_FULL_VOLUME);
                if (kind == 4) {
                    SND_VoicePlay(VS_MAP_REZ_WORLD);
                }
            }
            else {
                SND_PlaySound2D(SFX_TV_LOCKED, SFX_2D_FULL_VOLUME);
            }
            obj->mpl_steps = nMapTrailFilled - 1;
            obj->mpl_dir = obj->mpl_wantedDir;
            if (obj->mpl_wantedDir != 4) {
                obj->gob_currentFrameGroup = 25;
                obj->mpl_nFrames = 8;
            }
            obj->mpl_wantedDir = 4;
            obj->gob_xScale = oMapPath.gob_xScale;
            MapPlayerChooseTurn(obj);
        }
        MapPlayerTurnStep(obj);
        /* Uses up the rest of the trail */
        step = obj->mpl_steps;
        if (aMapTrail[step].x != 0) {
            obj->gob_xpos = aMapTrail[step].x;
            obj->gob_ypos = aMapTrail[step].y;
        }
        obj->mpl_steps--;
        if (obj->mpl_steps < 0) {
            tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV, obj->mpl_tvAndNextPath & 0xffff);
            /* A map TV can be without a level (-1). The original reads aLevelInfo[-1] then: no sound either */
            if (tv->mtv_level >= 0 && (aLevelInfo[tv->mtv_level].flags & 0xf) == 2 &&
                (abLevelProgress[tv->mtv_level] & LVP_OPEN) != 0) {
                SND_PlaySound2D(SFX_TV_LEAVE_CARTOON, SFX_2D_FULL_VOLUME);
            }
            obj->mpl_steps = 0;
            obj->mpl_move = 0;
            obj->gob_currentFrameGroup = 25;
            obj->mpl_nFrames = 8;
            obj->mpl_wantedDir = 4;
            obj->gob_currentFrameIndex %= 8;
        }
    }
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    /* Animation: half a frame per tick */
    frame = obj->mpl_frameClock >> 16;
    obj->gob_currentFrameIndex = frame;
    obj->mpl_frameClock += 0x8000;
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

/* 0x42C860
   Picks the animation and the wanted direction from the movement */
void MapPlayerFaceDirection(MapPlayer *player, int dx, int dy)
{
    int absX;
    int absY;
    int longer;

    absX = dx;
    if (dx < 0) {
        absX = -dx;
    }
    absY = dy;
    if (dy < 0) {
        absY = -dy;
    }
    longer = absY;
    if (absY <= absX) {
        longer = absX;
    }
    /* Mostly left or right; the right side is the mirrored picture */
    if (absX < longer >> 1) {
        if (dy <= 0) {
            player->gob_currentFrameGroup = 26;
            player->mpl_nFrames = 10;
            absX = oMapPath.gob_xScale;
            player->mpl_wantedDir = 0;
            player->gob_xScale = absX;
        }
        else {
            player->gob_currentFrameGroup = 27;
            player->mpl_nFrames = 10;
            absX = oMapPath.gob_xScale;
            player->mpl_wantedDir = 4;
            player->gob_xScale = absX;
        }
        nMapPathPointsPerTick = 4;
        return;
    }
    if (absY < longer >> 1) {
        player->gob_currentFrameGroup = 28;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        if (dx <= 0) {
            player->mpl_wantedDir = 6;
            player->gob_xScale = absX;
        }
        else {
            absX = -oMapPath.gob_xScale;
            player->mpl_wantedDir = 2;
            player->gob_xScale = absX;
        }
        nMapPathPointsPerTick = 4;
        return;
    }
    if (dx > 0 && dy < 0) {
        player->gob_currentFrameGroup = 23;
        player->mpl_nFrames = 10;
        player->gob_xScale = -oMapPath.gob_xScale;
        player->mpl_wantedDir = 1;
        /* Diagonals are walked at half the points per tick */
        nMapPathPointsPerTick = 2;
        return;
    }
    if (dx < 0 && dy > 0) {
        player->gob_currentFrameGroup = 22;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        player->mpl_wantedDir = 5;
        player->gob_xScale = absX;
        nMapPathPointsPerTick = 2;
        return;
    }
    if (dx <= 0 || dy <= 0) {
        player->gob_currentFrameGroup = 23;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        player->mpl_wantedDir = 7;
        player->gob_xScale = absX;
        nMapPathPointsPerTick = 2;
        return;
    }
    player->gob_currentFrameGroup = 22;
    player->mpl_nFrames = 10;
    player->gob_xScale = -oMapPath.gob_xScale;
    player->mpl_wantedDir = 3;
    nMapPathPointsPerTick = 2;
}

/* 0x42CA40
   One step from the current to the wanted direction */
void MapPlayerTurnStep(MapPlayer *player)
{
    int dir;

    if (player->mpl_wantedDir != player->mpl_dir) {
        dir = player->mpl_dir + (player->mpl_packed >> 24);
        player->mpl_dir = dir;
        /* Off by one (7 would be right): direction 8 has no picture, so the old one stays for a tick */
        if (dir > 8) {
            player->mpl_dir = dir - 8;
        }
        switch (player->mpl_dir) {
        case 0:
            player->gob_currentFrameGroup = 26;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 1:
            player->gob_currentFrameGroup = 23;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 2:
            player->gob_currentFrameGroup = 28;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 3:
            player->gob_currentFrameGroup = 22;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 4:
            player->gob_currentFrameGroup = 27;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 5:
            player->gob_currentFrameGroup = 22;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 6:
            player->gob_currentFrameGroup = 28;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 7:
            player->gob_currentFrameGroup = 23;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
        }
    }
}

/* 0x42CBA0
   Gex on the world map: empty */
void MapPlayerClid(void)
{
}
