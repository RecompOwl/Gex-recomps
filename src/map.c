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
    if ((((tvFlags & MTV_ONLY_WHEN_OPEN) != 0) && ((tvFlags & MTV_HIDDEN) != 0)) && ((abLevelProgress[obj->mtv_level] & LVP_OPEN) != 0)) {
        if ((tvFlags & MTV_NO_PICTURE) == 0) {
            SND_PlaySound2D(0x65,0xff);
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
    ListType *list;
    MapTv *obj;
    NodeType *next;

    list = alstActiveObjs;
    do {
        obj = (MapTv *)list->lst_head;
        next = (obj->gob_node).nd_next;
        while (next != NULL) {
            if ((obj->gob_type == OBT_MAP_TV) && (obj->mtv_level == level)) {
                return obj;
            }
            obj = (MapTv *)(obj->gob_node).nd_next;
            next = (obj->gob_node).nd_next;
        }
        list++;
        if (alstActiveObjs + 10 <= list) {
            return NULL;
        }
    } while (true);
}

/* 0x429B80
   Map TV that leads to another world (levels 0x31-0x36) */
MapTv *M1_FindOtherWorldTv(void)
{
    ListType *list;
    MapTv *obj;
    E_LEVEL level;
    NodeType *next;

    list = alstActiveObjs;
    do {
        obj = (MapTv *)list->lst_head;
        next = (obj->gob_node).nd_next;
        while (next != NULL) {
            if ((((obj->gob_type == OBT_MAP_TV) && (level = obj->mtv_level, iCurrentLevel != level)) && (LV_SECRET7 < level)) && (level < LV_MAP_DOME)) {
                return obj;
            }
            obj = (MapTv *)(obj->gob_node).nd_next;
            next = (obj->gob_node).nd_next;
        }
        list++;
        if (alstActiveObjs + 10 <= list) {
            return NULL;
        }
    } while (true);
}

/* 0x429BD0
   Map TV with flag 0x80000000 */
MapTv *M1_FindMarkedTv(void)
{
    ListType *list;
    MapTv *obj;
    NodeType *next;

    list = alstActiveObjs;
    do {
        obj = (MapTv *)list->lst_head;
        next = (obj->gob_node).nd_next;
        while (next != NULL) {
            if ((obj->gob_type == OBT_MAP_TV) && ((obj->mtv_flags & MTV_MARKED) != 0)) {
                return obj;
            }
            obj = (MapTv *)(obj->gob_node).nd_next;
            next = (obj->gob_node).nd_next;
        }
        list++;
        if (alstActiveObjs + 10 <= list) {
            return NULL;
        }
    } while (true);
}

/* 0x429C10
   Picture (type 270) of the map TV that leads to this level, NULL if there is none */
MapTvPicture *M1_FindTvPictureForLevel(int level)
{
    ListType *list;
    MapTvPicture *picture;
    NodeType *next;

    list = alstActiveObjs;
    do {
        picture = (MapTvPicture *)list->lst_head;
        next = (picture->gob_node).nd_next;
        while (next != NULL) {
            if ((picture->gob_type == OBT_MAP_TV_PICTURE) && ((uint)picture->mtp_tvAndLevel >> 0x10 == level)) {
                return picture;
            }
            picture = (MapTvPicture *)(picture->gob_node).nd_next;
            next = (picture->gob_node).nd_next;
        }
        list++;
        if (alstActiveObjs + 10 <= list) {
            return NULL;
        }
    } while (true);
}

/* 0x429C60
   First active object of this type */
GXObject *M1_FindObjectByType(E_OBJTYPE type)
{
    ListType *list;
    NodeType *next;
    GXObject *obj;

    list = alstActiveObjs;
    do {
        obj = (GXObject *)list->lst_head;
        next = (obj->gob_node).nd_next;
        while (next != NULL) {
            if (obj->gob_type == type) {
                return obj;
            }
            obj = (GXObject *)(obj->gob_node).nd_next;
            next = (obj->gob_node).nd_next;
        }
        list++;
    } while (list < alstActiveObjs + 10);
    return NULL;
}

/* 0x429C90
   Number of remotes in the bar */
int M1_CountBarRemotes(void)
{
    int count;
    int level;

    count = 0;
    level = 0;
    do {
        if (abBarRemote[level] != 0) {
            count++;
        }
        level++;
    } while (level < 0x90);
    return count;
}

/* 0x429CB0
   Level of the n-th remote after this level in the bar, goes round at the end. Hangs if the bar is empty */
int M1_NthBarRemoteLevel(int level, int n)
{
    do {
        level++;
        if (0x8f < level) {
            level = 0;
        }
        if (abBarRemote[level] != 0) {
            n--;
        }
    } while (n != 0);
    return level;
}

/* 0x429CE0
   Remote bar of the maps. States: 0 closed, new remotes fly in; 1 opens; then choose a remote, shoot at its TV
   and open the level */
void RemoteBarDoit(RemoteBar *bar)
{
    E_LEVEL chosenLevel;
    MapTv *pMVar1;
    MapTv *pTarget;
    GXObject *pGVar2;
    MapTvPicture *pPicture;
    int value;
    uint level;
    uint remote;

    switch(bar->gob_state) {
    case 0:
        /* State 0 idle: bank one newly collected remote, else wait for tail-whip/Tab to open the bar */
        remote = PlayerTakeHeldRemote();
        if (remote == 4) {
            if ((abPadPressed.tail != '\0') || (cLastKey == '\t')) {
                bRemoteBarBusy = 1;
                bar->rba_targetY = 0x180000;
                bar->gob_state = 1;
                SND_PlaySound2D(0x48,0xff);
                return;
            }
            RemoteBarSlide(bar);
            bRemoteBarBusy = 0;
            if ((((bar->rba_nRemotes != 0) && (bar->rba_y == -0x400000)) && (bGuideTurnOnTvShown == 0)) && (bShowGuideBoxes != 0)) {
                bGuideTurnOnTvShown = 1;
                MNU_InGameDialogBox(0xa00000,0x6e0000,pszGuideTurnOnTV,1);
            }
            if ((iCurrentLevel == LV_MAP_DOME) && (value = M1_GetLevelRemoteState(0x15), value != 0)) {
                abLevelProgress[0x34] |= LVP_OPEN;
                return;
            }
        }
        else {
            if (remote != 3) {
                /* Level remote: mark it in the bar, then fly it from Gex into its slot (states 7, 8) */
                pGVar2 = M1_FindObjectByType(OBT_MAP_PLAYER);
                if (pGVar2 == NULL) {
                    DEBUG_PrintToDebugger("ERROR: Couldn't find GX on map\n");
                }
                level = (remote & 0xffff00) >> 8;
                bar->rba_flyLevel = level;
                abBarRemote[level] = ((byte)(remote >> 0x18) & 0xf) + 1;
                abLevelProgress[bar->rba_flyLevel] = abLevelProgress[bar->rba_flyLevel] | abRemoteKindProgressBit[remote & 0xff];
                bar->rba_targetY = 0x180000;
                value = M1_CountBarRemotes();
                bar->rba_nRemotes = value;
                bRemoteBarBusy = 1;
                bar->gob_state = 7;
                if (bar->rba_y != bar->rba_targetY) {
                    SND_PlaySound2D(0x48,0xff);
                }
                value = RemoteBarSlotOf(bar,bar->rba_flyLevel);
                bar->rba_selected = value;
                bar->rba_flyX = pGVar2->gob_xpos;
                bar->rba_flyY = pGVar2->gob_ypos;
                value = RemoteBarSlotX(bar,bar->rba_flyLevel);
                bar->rba_slotX = value;
                bar->rba_flyScale = 0x4000;
                bar->rba_flyTicks = 0x14;
                bar->rba_flyXStep = ((value - bar->rba_flyX) + 0x13) / 0x14;
                bar->rba_flyYStep = (0x360013 - bar->rba_flyY) / 0x14;
                return;
            }
            /* Kind 3 special item: fly it toward the marked TV with "Press any key" (state 6) */
            if (bProgressCheatUsed == 0) {
                bar->rba_targetY = -0x400000;
                bar->gob_state = 6;
                SND_PlaySound2D(0x48,0xff);
                pMVar1 = M1_FindMarkedTv();
                if (pMVar1 == NULL) {
                    bar->rba_pieceXStep = 0;
                    bar->rba_pieceYStep = 0x20000;
                }
                else {
                    bar->rba_pieceXStep = (pMVar1->gob_xpos + -0x9fffed) / 0x14;
                    bar->rba_pieceYStep = (pMVar1->gob_ypos + -0x4fffed) / 0x14;
                }
                bar->rba_pieceX = 0xa00000;
                bar->rba_pieceY = 0x500000;
                bar->rba_pieceScale = 0x10000;
                bar->rba_pieceTicks = 0x32;
                return;
            }
        }
        break;
    case 1:
        /* State 1: bar slides in; show the controls hint once */
        value = RemoteBarSlide(bar);
        if (value != 0) {
            if (((bar->rba_nRemotes != 0) && (bGuideControlsShown == 0)) && (bShowGuideBoxes != 0)) {
                bGuideControlsShown = 1;
                MNU_InGameDialogBox(0xa00000,0x6e0000,pszGuideControls,2);
            }
            bar->gob_state = 2;
            return;
        }
        break;
    case 2:
        /* State 2: choose a remote with left/right; JUMP/Enter fires it, tail-whip/Tab/Esc closes */
        if (((abPadPressed.tail == '\0') && (cLastKey != '\t')) && (cLastKey != '\x1b')) {
            if (abPadPressed.left == '\0') {
                if (abPadPressed.right == '\0') {
                    if (((abPadPressed.jump == '\0') && (cLastKey != '\r')) || (bar->rba_selected != 0)) {
                        if (((abPadPressed.jump != '\0') || (cLastKey == '\r')) && (bar->rba_nRemotes != 0)) {
                            /* Fire: find the level's TV (or a world portal TV), play the laser sound 99, hide
                               the bar */
                            chosenLevel = M1_NthBarRemoteLevel(0,bar->rba_firstSlot + bar->rba_selected);
                            if (iCurrentLevel == chosenLevel) {
                                return;
                            }
                            if ((abPadHeld.run != '\0') && (abPadHeld.rightShift != '\0')) {
                                abReachedCheckpoints[chosenLevel] = '\0';
                            }
                            pMVar1 = M1_FindTvForLevel(chosenLevel);
                            if (pMVar1 == NULL) {
                                if (((iCurrentLevel == LV_MAP_DOME) || (chosenLevel < LV_MAP_GRAVE)) || (LV_MAP_KUNGFU < chosenLevel)) {
                                    DEBUG_PrintToDebugger("ERROR: Remote is not for TV in this level!!!\n");
                                    return;
                                }
                                pMVar1 = M1_FindOtherWorldTv();
                                if (pMVar1 == NULL) {
                                    DEBUG_PrintToDebugger("ERROR: Remote is not for TV in this level!!!\n");
                                    return;
                                }
                            }
                            SND_PlaySound2D(99,0xff);
                            bar->rba_firedLevel = chosenLevel;
                            bar->rba_targetY = -0x400000;
                            bar->rba_targetTv = pMVar1;
                            bar->gob_state = 4;
                            SND_PlaySound2D(0x48,0xff);
                        }
                    }
                    else {
                        MNU_InGameDialogBox(0xa00000,0x6e0000,pszGuideControls,2);
                    }
                }
                else {
                    value = bar->rba_selected + 1;
                    bar->rba_selected = value;
                    if (bar->rba_nRemotes < value) {
                        bar->rba_selected = bar->rba_nRemotes;
                    }
                }
            }
            else {
                value = bar->rba_selected + -1;
                bar->rba_selected = value;
                if (value < 0) {
                    bar->rba_selected = 0;
                }
            }
        }
        else {
            bar->rba_targetY = -0x400000;
            SND_PlaySound2D(0x48,0xff);
            bar->gob_state = 3;
        }
        /* Cheats: 0 turns on every TV, 1 exits to level select */
        if (u8CheatToActivate == CHEAT_OPEN_TVS) {
            u8CheatToActivate = CHEAT_NONE;
            while (pTarget = (MapTv *)M1_FindObjectByType(OBT_MAP_TV), pTarget != NULL) {
                if (-1 < pTarget->mtv_level) {
                    abLevelProgress[pTarget->mtv_level] = abLevelProgress[pTarget->mtv_level] | LVP_OPEN;
                }
                pTarget->gob_type = ~OBT_SCENERY;
            }
            while (pGVar2 = M1_FindObjectByType(~OBT_SCENERY), pGVar2 != NULL) {
                pGVar2->gob_type = OBT_MAP_TV;
            }
            bar->rba_targetY = -0x400000;
            bar->gob_state = 3;
            SND_PlaySound2D(0x48,0xff);
            bProgressCheatUsed = 1;
            return;
        }
        if (u8CheatToActivate == CHEAT_LEVEL_SELECT) {
            eExitTransition = ET_FADE;
            bProgressCheatUsed = 1;
            u8CheatToActivate = CHEAT_NONE;
            iGameMode = GM_LEVEL_SELECT;
            return;
        }
        return;
    case 3:
        /* State 3: bar slides out, back to idle */
        value = RemoteBarSlide(bar);
        if (value != 0) {
            bar->gob_state = 0;
            bRemoteBarBusy = 0;
            return;
        }
        break;
    case 4:
        /* State 4: once the bar is hidden, play sound 100 and wait 30 frames */
        value = RemoteBarSlide(bar);
        if (value != 0) {
            SND_PlaySound2D(100,0xff);
            bar->rba_laserTicks = 0x1e;
            bar->gob_state = 5;
            return;
        }
        break;
    case 5:
        /* State 5: timer done, TV turns on; the remote leaves the bar (portal TVs get the new level) */
        if (bar->rba_laserTicks == 0) {
            abLevelProgress[bar->rba_firedLevel] = abLevelProgress[bar->rba_firedLevel] | LVP_OPEN;
            value = bar->rba_firedLevel;
            if ((value < 0x31) || (0x36 < value)) {
                abBarRemote[value] = 0;
            }
            else {
                pPicture = M1_FindTvPictureForLevel(bar->rba_targetTv->mtv_level);
                bar->rba_targetTv->mtv_level = bar->rba_firedLevel;
                pPicture->mtp_tvAndLevel = bar->rba_firedLevel << 0x10 | pPicture->mtp_tvAndLevel & 0xffffU;
                remote = bar->rba_firedLevel & 0xf;
                pPicture->mtp_kind = remote | pPicture->mtp_kind & 0xffff0000U;
                pPicture->mtp_frameRange = (anTvPicFrames[remote] + aiTvPicFirstFrame[remote] + -1) * 0x10000 | aiTvPicFirstFrame[remote] & 0xffffU;
                value = aiTvPicFirstFrame[pPicture->mtp_kind & 0xf];
                pPicture->gob_currentFrameIndex = value;
                pPicture->mtp_frameClock = value << 0x10;
                bar->rba_targetTv->mtv_level = bar->rba_firedLevel;
            }
            bar->rba_targetTv = NULL;
            value = M1_CountBarRemotes();
            bar->rba_nRemotes = value;
            bar->rba_selected = 0;
            bar->gob_state = 0;
            bRemoteBarBusy = 0;
            return;
        }
        break;
    case 6:
        /* State 6: special item flight, 50 frames */
        RemoteBarSlide(bar);
        if (bar->rba_pieceTicks == 0) {
            bar->gob_state = 0;
            return;
        }
        if (bar->rba_pieceTicks == 0x19) {
            MNU_InGameDialogBox(bar->gob_xpos,bar->gob_ypos + -0x180000,pszPressAnyKey,0);
        }
        value = bar->rba_pieceTicks + -1;
        bar->rba_pieceTicks = value;
        if (value < 0x15) {
            bar->rba_pieceX += bar->rba_pieceXStep;
            bar->rba_pieceY += bar->rba_pieceYStep;
            bar->rba_pieceScale = bar->rba_pieceScale + -0xb34;
            return;
        }
        break;
    case 7:
        /* State 7: bar slides in for the new remote */
        value = RemoteBarSlide(bar);
        if (value != 0) {
            bar->gob_state = 8;
            SND_PlaySound2D(100,0xff);
            return;
        }
        break;
    case 8:
        /* State 8: remote flies into its slot and shrinks over 20 frames, then the bar hides */
        if (bar->rba_flyTicks != 0) {
            bar->rba_flyTicks = bar->rba_flyTicks + -1;
            bar->rba_flyX += bar->rba_flyXStep;
            bar->rba_flyScale += 0x99a;
            bar->rba_flyY += bar->rba_flyYStep;
            return;
        }
        bar->rba_targetY = -0x400000;
        bar->rba_flyLevel = -1;
        bar->gob_state = 0;
    }
}

/* 0x42A560
   Screen x of the remote for this level in the bar, 0 = not in the bar */
int RemoteBarSlotX(RemoteBar *bar, int level)
{
    int slotLevel;
    int x;
    int i;

    i = 0;
    x = (4 - bar->rba_selected) * 0x280000;
    slotLevel = M1_NthBarRemoteLevel(0,bar->rba_firstSlot + 1);
    if (0 < bar->rba_nRemotes) {
        do {
            x += 0x280000;
            if (slotLevel == level) {
                return x;
            }
            i++;
            slotLevel = M1_NthBarRemoteLevel(slotLevel,1);
        } while (i < bar->rba_nRemotes);
    }
    return 0;
}

/* 0x42A5D0
   Place of the remote for this level in the bar from 1 on, 0 = not in the bar */
int RemoteBarSlotOf(RemoteBar *bar, int level)
{
    int slotLevel;
    int slot;
    int i;

    slot = 0;
    i = 0;
    slotLevel = M1_NthBarRemoteLevel(0,bar->rba_firstSlot + 1);
    if (0 < bar->rba_nRemotes) {
        do {
            slot++;
            if (slotLevel == level) {
                return slot;
            }
            i++;
            slotLevel = M1_NthBarRemoteLevel(slotLevel,1);
        } while (i < bar->rba_nRemotes);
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
        bar->rba_y = y + 0x40000;
        if (target <= y + 0x40000) {
            bar->rba_y = target;
            return 1;
        }
    }
    else {
        if (y <= target) {
            return 1;
        }
        bar->rba_y = y + -0x40000;
        if (y + -0x40000 <= target) {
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
    int x;
    int angle;
    uint rnd;
    int tvX;
    int tvY;
    char text [16];
    byte delay;
    int halfW;

    bar->gob_ypos = bar->rba_y;
    bar->gob_currentFrameGroup = 0x12;
    bar->gob_flags2 |= OB2_NO_INTERPOLATION;
    bar->gob_currentFrameIndex = 0;
    bar->gob_xpos = 0;
    bar->gob_pixc = 0x1281;
    /* Laser: while the state-5 timer runs, stretch cel 0x1f from the remote slot to the TV (colour cycles),
       spark cel 0x1e on the TV */
    GOB_DisplayObject((GXObject *)bar);
    bar->gob_pixc = 0;
    if (bar->rba_laserTicks != 0) {
        bar->rba_laserTicks = bar->rba_laserTicks + -1;
        x = RemoteBarSlotX(bar,bar->rba_firedLevel);
        if (x != 0) {
            tvX = bar->rba_targetTv->gob_xpos;
            tvY = bar->rba_targetTv->gob_ypos;
            angle = UTL_CoarseAngle(x,0x360000,tvX,tvY);
            bar->gob_pixc = auLaserPixc[iLaserPixcIndex];
            iLaserPixcIndex++;
            if (auLaserPixc[iLaserPixcIndex] == 0) {
                iLaserPixcIndex = 0;
            }
            bar->gob_currentFrameGroup = 0x1f;
            bar->gob_currentFrameIndex = 0;
            halfW = aLaserHalfWidth[angle >> 0x15].x;
            angle = aLaserHalfWidth[angle >> 0x15].y;
            GOB_DisplayCelToQuad ((GXObject *)bar,0,x + halfW,angle + 0x360000,x - halfW,0x360000 - angle,tvX - halfW ,tvY - angle,tvX + halfW,tvY + angle);
            bar->gob_xpos = tvX;
            bar->gob_currentFrameGroup = 0x1e;
            bar->gob_currentFrameIndex = 0;
            bar->gob_ypos = tvY;
            rnd = UTL_ReallyRandom32();
            bar->gob_angle = (rnd & 0xff) << 0x10;
            GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
            bar->gob_angle = 0;
            bar->gob_pixc = 0;
        }
    }
    x = bar->rba_y;
    tvX = (4 - bar->rba_selected) * 0x280000;
    if (-0x400000 < x) {
        if (tvX < 0x280001) {
            bar->gob_currentFrameGroup = 0x15;
            bar->gob_currentFrameIndex = 0;
            bar->gob_xpos = 0x280000;
            bar->gob_ypos = x + 0x280000;
            GOB_DisplayObject((GXObject *)bar);
        }
        else {
            bar->gob_currentFrameGroup = 0x14;
            bar->gob_currentFrameIndex = iBarScrollFrame;
            bar->gob_ypos = x + 0x280000;
            bar->gob_xpos = tvX;
            GOB_DisplayObject((GXObject *)bar);
            iBarScrollFrame = bar->gob_currentFrameIndex + 1;
        }
    }
    if (bar->rba_nRemotes == 0) {
        x = bar->rba_y;
        if (x < -0x3fffff) goto LAB_0042aa93;
        bar->gob_currentFrameGroup = 0x13;
        bar->gob_currentFrameIndex = 0;
LAB_0042aa7b:
        bar->gob_ypos = x + 0x280000;
    }
    else {
        tvY = 0;
        x = M1_NthBarRemoteLevel(0,bar->rba_firstSlot + 1);
        if (0 < bar->rba_nRemotes) {
            do {
                tvX += 0x280000;
                if (bar->rba_flyLevel != x) {
                    if ((-0x400000 < bar->rba_y) && (0x117ffff < tvX)) {
                        x = bar->gob_xScale;
                        bar->gob_ypos = bar->rba_y + 0x280000;
                        bar->gob_xScale = -x;
                        bar->gob_currentFrameGroup = 0x15;
                        bar->gob_currentFrameIndex = 0;
                        bar->gob_xpos = 0x1180000;
                        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
                        bar->gob_xScale = x;
                        break;
                    }
                    delay = abBarRemoteFrameDelay[x];
                    abBarRemoteFrameDelay[x] = delay - 1;
                    if (0x40 < (byte)(delay - 1)) {
                        abBarRemoteFrameDelay[x] = 2;
                        abBarRemoteFrame[x] += 1;
                    }
                    bar->gob_currentFrameGroup = (uint)abRemoteBarGroup[(uint)abBarRemote[x] + (aLevelInfo[x].flags & 0xf) * 3 - 1];
                    bar->gob_currentFrameIndex = (uint)abBarRemoteFrame[x];
                    bar->gob_xpos = tvX;
                    if ((bar->rba_targetTv == NULL) || (bar->rba_firedLevel != x)) {
                        bar->gob_ypos = bar->rba_y + 0x1e0000;
                    }
                    else {
                        bar->gob_ypos = 0x360000;
                    }
                    GOB_DisplayObject((GXObject *)bar);
                    abBarRemoteFrame[x] = (byte)bar->gob_currentFrameIndex;
                }
                tvY++;
                x = M1_NthBarRemoteLevel(x,1);
            } while (tvY < bar->rba_nRemotes);
        }
        x = bar->rba_flyLevel;
        if (-1 < x) {
            bar->gob_currentFrameGroup = (uint)abRemoteBarGroup[(uint)abBarRemote[x] + (aLevelInfo[x].flags & 0xf) * 3 - 1];
            bar->gob_xpos = bar->rba_flyX;
            bar->gob_ypos = bar->rba_flyY;
            bar->gob_xScale = bar->rba_flyScale;
            bar->gob_currentFrameIndex = 0;
            bar->gob_yScale = bar->rba_flyScale;
            GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
            bar->gob_xScale = 0x10000;
            bar->gob_yScale = 0x10000;
            goto LAB_0042aa93;
        }
        bar->gob_currentFrameGroup = 0x13;
        bar->gob_currentFrameIndex = 0;
        if (bar->rba_targetTv == NULL) {
            x = bar->rba_y;
            goto LAB_0042aa7b;
        }
        bar->gob_ypos = 0x400000;
    }
    bar->gob_xpos = 0xa00000;
    GOB_DisplayObject((GXObject *)bar);
LAB_0042aa93:
    if (bar->gob_state == 6) {
        bar->gob_xScale = bar->rba_pieceScale;
        bar->gob_yScale = bar->rba_pieceScale;
        bar->gob_xpos = bar->rba_pieceX;
        bar->gob_ypos = bar->rba_pieceY;
        bar->gob_currentFrameGroup = 0x1d;
        bar->gob_currentFrameIndex = 0;
        GOB_DisplayObjectScaleAndRotate((GXObject *)bar);
        if (bar->rba_pieceScale == 0x10000) {
            M1_MakePassword(text);
            x = TXT_PixelLength(text);
            DrawARect(NULL,bar->gob_xpos + (-0x80000 - x) / 2 + 0x60000,bar->gob_ypos + -0x90000, x + 0x80000,0xd0000,0,0x1f81);
            TXT_DrawPrintFP((bar->gob_xpos - x / 2) + 0x60000,bar->gob_ypos + -0x60000,text);
        }
        bar->gob_xScale = 0x10000;
        bar->gob_yScale = 0x10000;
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
    E_MAPTV tvFlags;

    if ((obj->msc_state & 2U) == 0) {
        if (((obj->msc_state & 1U) != 0) && ((abLevelProgress[(uint)obj->msc_tvAndLevel >> 0x10] & LVP_OPEN) != 0)) {
            if ((obj->msc_options & 2U) == 0) {
                obj->gob_currentFrameIndex = 0;
                if ((obj->msc_options & 1U) == 0) {
                    RezInObject((GXObject *)obj);
                }
            }
            else {
                obj->gob_currentFrameIndex = -1;
            }
            obj->msc_state &= 0xfffffffe;
        }
        return;
    }
    tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->msc_tvAndLevel & 0xffff);
    level = tv->mtv_level;
    tvFlags = tv->mtv_flags;
    if ((((tvFlags & MTV_ONLY_WHEN_OPEN) == 0) || ((tvFlags & MTV_HIDDEN) == 0)) || ((abLevelProgress[level] & (LVP_FINISHED|LVP_OPEN)) == (LVP_FINISHED|LVP_OPEN))) {
        if ((((tvFlags & MTV_ONLY_WHEN_OPEN) == 0) || ((tvFlags & MTV_HIDDEN) != 0)) || ((obj->msc_options & 2U) == 0)) goto LAB_0042ac32;
    }
    else {
        obj->msc_state |= 1;
        if ((obj->msc_options & 2U) != 0) {
            obj->gob_currentFrameIndex = 0;
            goto LAB_0042ac32;
        }
    }
    obj->gob_currentFrameIndex = -1;
LAB_0042ac32:
    obj->msc_tvAndLevel = obj->msc_tvAndLevel & 0xffffU | level << 0x10;
    obj->msc_state &= 0xfffffffd;
}

/* 0x42ACB0
   Normal draw, then the next animation frame */
void MapSceneryDraw(MapScenery *obj)
{
    uint phase;

    GOB_DisplayObject((GXObject *)obj);
    if (obj->gob_currentFrameIndex != -1) {
        phase = obj->msc_frameSpeed + obj->msc_frameClock;
        obj->msc_frameClock = phase;
        obj->gob_currentFrameIndex = ((int)phase >> 0x10) + obj->gob_currentFrameIndex;
        if (0x10000 < (int)(phase & 0xffff0000)) {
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
    obj->mtp_state = obj->mtp_state & 0xffffff20U | 0x20;
}

/* 0x42AD40
   Sets up the picture and changes its state when the level opens or is done */
void MapTvPictureDoit(MapTvPicture *obj)
{
    MapTv *tv;
    uint state;
    uint kind;
    int first;
    int level;
    int *pFrame;

    kind = obj->mtp_state;
    /* First tick: the TVs exist only now */
    if ((kind & 0x20) != 0) {
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mtp_tvAndLevel & 0xffff);
        level = tv->mtv_level;
        kind = aLevelInfo[level].flags & 0xf;
        if ((((tv->mtv_flags & MTV_ONLY_WHEN_OPEN) == 0) || ((tv->mtv_flags & MTV_HIDDEN) == 0)) || ((abLevelProgress[level] & (LVP_FINISHED|LVP_OPEN)) == (LVP_FINISHED|LVP_OPEN))) {
            if ((abLevelProgress[level] & LVP_FINISHED) == 0) {
                if ((abLevelProgress[level] & LVP_OPEN) == 0) {
                    state = obj->mtp_state & 0xffffff01;
                    obj->mtp_state = state | 1;
                    first = aiTvPicFirstFrame[0];
                    if ((tv->mtv_flags & MTV_NO_PICTURE) == 0) {
                        obj->gob_currentFrameIndex = aiTvPicFirstFrame[0];
                        obj->mtp_frameRange = (anTvPicFrames[0] + first + -1) * 0x10000 | first & 0xffffU;
                        obj->mtp_frameSpeed = obj->mtp_frameSpeed & 0xffff4000U | 0x4000;
                        state = UTL_ReallyRandom32();
                        obj->mtp_burstTime = (state & 0x5f) << 0x10;
                    }
                    else {
                        obj->gob_currentFrameIndex = -1;
                        obj->mtp_state = state | 0x41;
                    }
                }
                else {
                    state = obj->mtp_state & 0xffffff03;
                    pFrame = &obj->gob_currentFrameIndex;
                    obj->mtp_state = state | 3;
                    if ((tv->mtv_flags & MTV_NO_PICTURE) == 0) {
                        state = aiTvPicFirstFrame[kind];
                        *pFrame = state;
                        obj->mtp_frameRange = (anTvPicFrames[kind] + state + -1) * 0x10000 | state & 0xffff;
                        obj->mtp_frameSpeed = obj->mtp_frameSpeed & 0xffff4000U | 0x4000;
                        *pFrame = state + tv->mtv_id % anTvPicFrames[kind];
                        state = UTL_ReallyRandom32();
                        obj->mtp_burstTime = (state & 0x5f) << 0x10;
                    }
                    else {
                        *pFrame = -1;
                        obj->mtp_state = state | 0x43;
                    }
                    obj->mtp_kind &= 0xffff;
                }
            }
            else {
                state = obj->mtp_state & 0xffffff05;
                obj->mtp_state = state | 5;
                first = aiTvPicFirstFrame[8];
                if ((tv->mtv_flags & MTV_NO_PICTURE) == 0) {
                    obj->gob_currentFrameIndex = aiTvPicFirstFrame[8];
                    obj->mtp_frameRange = (anTvPicFrames[8] + first + -1) * 0x10000 | first & 0xffffU;
                    obj->mtp_frameSpeed = obj->mtp_frameSpeed & 0xffff4000U | 0x4000;
                }
                else {
                    obj->gob_currentFrameIndex = -1;
                    obj->mtp_state = state | 0x45;
                }
            }
        }
        else {
            state = obj->mtp_state & 0xffffff11;
            obj->gob_currentFrameIndex = -1;
            obj->mtp_state = state | 0x11;
            if ((tv->mtv_flags & MTV_NO_PICTURE) != 0) {
                obj->mtp_state = state | 0x51;
            }
        }
        obj->mtp_tvAndLevel = obj->mtp_tvAndLevel & 0xffffU | level << 0x10;
        obj->mtp_kind = obj->mtp_kind & 0xffff0000U | kind;
        obj->mtp_frameClock = obj->gob_currentFrameIndex << 0x10;
        return;
    }
    /* On, and the level has been finished */
    if (((kind & 0xf) == 1) && ((abLevelProgress[(uint)obj->mtp_tvAndLevel >> 0x10] & LVP_OPEN) != 0))
    {
        if ((kind & 0x40) == 0) {
            SND_PlaySound2D(0x9b,0xff);
            obj->gob_currentFrameIndex = aiTvPicFirstFrame[9];
            if ((obj->mtp_state & 0x10U) != 0) {
                RezInObject((GXObject *)obj);
            }
            kind = obj->gob_currentFrameIndex;
            obj->mtp_state = obj->mtp_state & 0xffffff02U | 2;
            obj->mtp_frameRange = (anTvPicFrames[9] + kind + -1) * 0x10000 | kind & 0xffff;
            obj->mtp_frameClock = kind << 0x10;
            obj->mtp_frameSpeed = obj->mtp_frameSpeed & 0xffff8000U | 0x8000;
        }
        else {
            obj->gob_currentFrameIndex = -1;
            obj->mtp_state = kind & 0xffffff03 | 3;
        }
        obj->mtp_kind &= 0xffff;
        return;
    }
    if (((kind & 0xf) == 3) && ((abLevelProgress[(uint)obj->mtp_tvAndLevel >> 0x10] & LVP_FINISHED) != 0)) {
        if ((kind & 0x40) != 0) {
            obj->gob_currentFrameIndex = -1;
            obj->mtp_state = kind & 0xffffff03 | 3;
            return;
        }
        SND_PlaySound2D(0x97,0xff);
        obj->mtp_state = obj->mtp_state & 0xffffff04U | 4;
        level = aiTvPicFirstFrame[10];
        obj->gob_currentFrameIndex = aiTvPicFirstFrame[10];
        obj->mtp_frameRange = (anTvPicFrames[10] + level + -1) * 0x10000 | level & 0xffffU;
        obj->mtp_frameClock = level << 0x10;
        obj->mtp_burstTime = 0;
        obj->mtp_frameSpeed = obj->mtp_frameSpeed & 0xffff4000U | 0x4000;
    }
}

/* 0x42B180
   Draws and animates the picture, with a burst of static now and then */
void MapTvPictureDraw(MapTvPicture *obj)
{
    uint value;
    uint kind;
    int nFrames;
    MapPlayer *player;
    int end;

    if (((((byte)obj->mtp_state & 0xf) == 2) && ((obj->mtp_frameClock & 0xffffU) == 0)) && ((obj->gob_currentFrameIndex - aiTvPicFirstFrame[9] & 7U) == 0)) {
        /* A sound every 8 frames while it turns on */
        SND_PlaySound2D(0x98,0xff);
    }
    GOB_DisplayObject((GXObject *)obj);
    value = obj->mtp_state & 0xf;
    if ((value == 3) || ((value == 6 && (((byte)((uint)obj->mtp_state >> 8) & 0xf) == 3)))) {
        value = obj->gob_pixc;
        /* The remote symbol blinks over the picture of an open level */
        nFrames = obj->gob_currentFrameIndex;
        kind = *(uint *)((int)auTvBlinkPixc + ((int)(obj->mtp_kind & 0xff3fffffU) >> 0x16));
        obj->gob_currentFrameIndex = 0xa5;
        obj->gob_pixc = kind;
        if (obj->mtp_bBig != 1) {
            obj->gob_currentFrameIndex = 0x97;
        }
        GOB_DisplayObject((GXObject *)obj);
        kind = obj->mtp_kind + 0x1000000;
        obj->gob_currentFrameIndex = nFrames;
        obj->gob_pixc = value;
        obj->mtp_kind = kind;
        if (0x1ffffff < (int)(kind & 0xff000000)) {
            obj->mtp_kind = kind & 0xffff;
        }
    }
    value = obj->mtp_frameSpeed & 0xffff;
    if (value != 0) {
        value += obj->mtp_frameClock;
        obj->mtp_frameClock = value;
        if ((int)(obj->mtp_frameRange & 0xffff0000U) < (int)(value & 0xffff0000)) {
            value = obj->mtp_state;
            kind = value & 0xf;
            /* End of the animation: next state */
            if (kind == 2) {
                SND_PlaySound2D(aiTvSounds[obj->mtp_kind & 0xf],0xff);
                obj->mtp_state = obj->mtp_state & 0xffffff03U | 3;
                kind = obj->mtp_kind & 0xf;
                value = aiTvPicFirstFrame[kind];
                obj->mtp_frameClock = value;
                nFrames = anTvPicFrames[kind];
                obj->mtp_frameClock = value << 0x10;
                obj->mtp_frameRange = (nFrames + value + -1) * 0x10000 | value & 0xffff;
                value = UTL_ReallyRandom32();
                obj->mtp_burstTime = (value & 0x5f) << 0x10;
            }
            else if (kind == 4) {
                obj->mtp_state = value & 0xffffff05 | 5;
                nFrames = aiTvPicFirstFrame[8];
                obj->mtp_frameClock = aiTvPicFirstFrame[8];
                end = anTvPicFrames[8] + nFrames;
                obj->mtp_frameClock = nFrames << 0x10;
                obj->mtp_frameRange = (end + -1) * 0x10000 | nFrames & 0xffffU;
            }
            else if (kind == 6) {
                if (((byte)(value >> 8) & 0xf) == 3) {
                    kind = obj->mtp_kind & 0xf;
                    obj->mtp_state = value & 0xffffff03 | 3;
                    nFrames = anTvPicFrames[kind] + aiTvPicFirstFrame[kind];
                    value = aiTvPicFirstFrame[kind];
                }
                else {
                    obj->mtp_state = value & 0xffffff01 | 1;
                    nFrames = anTvPicFrames[0] + aiTvPicFirstFrame[0];
                    value = aiTvPicFirstFrame[0];
                }
                obj->mtp_frameRange = (nFrames + -1) * 0x10000 | value & 0xffff;
                obj->mtp_frameClock = obj->mtp_burstTime;
                value = UTL_ReallyRandom32();
                obj->mtp_burstTime = (value & 0x5f) << 0x10;
            }
            else {
                obj->mtp_frameClock = obj->mtp_frameRange << 0x10;
            }
        }
        if (((obj->mtp_state & 0xfU) == 3) && (value = obj->mtp_frameSpeed & 0xffff, nFrames = obj->mtp_burstTime - value, obj->mtp_burstTime = nFrames, nFrames < (int)value)) {
            /* Time for a burst of static. It is only heard when Gex stands at this TV */
            player = (MapPlayer *)M1_FindObjectByType(OBT_MAP_PLAYER);
            if (((player->mpl_tvAndNextPath ^ obj->mtp_tvAndLevel) & 0xffffU) == 0) {
                SND_PlaySound2D(0x9c,0xff);
            }
            kind = obj->mtp_kind & 0xf;
            value = obj->mtp_state;
            obj->mtp_burstTime = obj->mtp_frameClock;
            value = (value << 8 ^ value) & 0xf00 ^ value;
            obj->mtp_state = value;
            obj->mtp_state = value & 0xffffff06 | 6;
            if (obj->mtp_bBig == 1) {
                value = aiTvBurstFirstFrameBig[kind];
                obj->mtp_frameClock = value;
                nFrames = anTvBurstFramesBig[kind];
            }
            else {
                value = aiTvBurstFirstFrameSmall[kind];
                obj->mtp_frameClock = value;
                nFrames = anTvBurstFramesSmall[kind];
            }
            obj->mtp_frameRange = (nFrames + value + -1) * 0x10000 | value & 0xffff;
            obj->mtp_frameClock = obj->mtp_frameClock << 0x10;
        }
        obj->gob_currentFrameIndex = obj->mtp_frameClock >> 0x10;
    }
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
    int value;
    int rnd;
    int next;

    nMapPathPointsPerTick = 4;
    iMapWarpState = 0;
    bMapPlayerPlaced = 0;
    player->mpl_steps = 0;
    player->mpl_dir = 4;
    player->mpl_wantedDir = 4;
    player->mpl_packed &= 0xffffff;
    player->gob_currentFrameGroup = 0x19;
    player->mpl_nFrames = 8;
    GOB_SetObjectDisplayPriority((GXObject *)player,4);
    pPlayer = (GXPlayer *)player;
    bWorldMapMode = 1;
    bCameraFollowEnabled = 0;
    /* The bar with the remotes at the top is a scenery object with its own functions */
    bar = (RemoteBar *)GOB_AddObject(OBT_SCENERY,0,0,player->gob_objectLoadData);
    if (bar == NULL) {
        DEBUG_PrintToDebugger("ERROR:Couldn't create bar object\n");
    }
    bar->gob_initFunc = NULL;
    bar->gob_doitFunc = (ObjectFunc *)RemoteBarDoit;
    bar->gob_drawFunc = (ObjectFunc *)RemoteBarDraw;
    GOB_SetObjectDisplayPriority((GXObject *)bar,9);
    bar->rba_y = -0x400000;
    bar->rba_targetY = -0x400000;
    value = M1_CountBarRemotes();
    bar->rba_nRemotes = value;
    bar->rba_flyLevel = -1;
    value = 0;
    do {
        next = value + 1;
        /* Start every remote in the bar with another frame */
        rnd = UTL_ReallyRandom32();
        abBarRemoteFrame[value] = (byte)rnd & 0x1f;
        value = next;
    } while (next < 0x90);
    /* All 5 pieces found: gives the remote for level 0x35 (Planet X) */
    if ((uRemotePieces == 0x1f) && (value = M1_GetLevelRemoteState(0x35), value == 0)) {
        PlayerAddHeldRemote(0x1003500);
    }
    /* World 0x32 open but 0x31 not: gives the remote for 0x31 */
    value = M1_GetLevelRemoteState(0x32);
    if ((value != 0) && (value = M1_GetLevelRemoteState(0x31), value == 0)) {
        PlayerAddHeldRemote(0x1003100);
    }
    iBarScrollFrame = 0;
    player->mpl_packed &= 0xffff000f;
    SND_VoiceAddSituation(7);
    /* What Gex says depends on the world (mpl_packed & 0xf); none on map 5, Planet X */
    switch(player->mpl_packed & 0xf) {
    case 1:
        SND_VoiceAddSituation(8);
        value = 8;
        break;
    case 2:
        SND_VoiceAddSituation(0x2e);
        value = 0x2e;
        break;
    case 3:
        SND_VoiceAddSituation(0x1e);
        value = 0x1e;
        break;
    case 4:
    case 7:
        SND_VoiceAddSituation(0x39);
        value = 0x39;
        break;
    default:
        goto sw_caseD_5;
    case 6:
        SND_VoiceAddSituation(0x27);
        value = 0x27;
    }
    SND_VoicePlay(value);
sw_caseD_5:
    /* First map of a new game: explains how to enter a level */
    if (((iCurrentLevel == LV_MAP_DOME) && (bGuideEnterLevelShown == 0)) && (bShowGuideBoxes != 0)) {
        bGuideEnterLevelShown = 1;
        MNU_InGameDialogBox(0xa00000,0x640000,pszGuideEnterLevel,3);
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
    spark.gob_currentFrameGroup = 0x1e;
    spark.gob_pixc = 0;
    spark.gob_plut = NULL;
    spark.gob_angle = nMapWarpTimer * 0x570000 & 0xff0000;
    GOB_DisplayObjectScaleAndRotate(&spark);
}

/* 0x42B7F0
   Walks from TV to TV on the map and enters levels */
void MapPlayerDoit(MapPlayer *obj)
{
    uint packed;
    MapTv *found;
    int move;
    MapTv *enteredTv;
    MapTv *tv;
    MapTv *tvL;
    MapTv *tvR;
    MapTv *tvU;
    MapTv *tvD;
    MapNode *node;
    MapTv *destTv;
    MapNode *nextNode;
    int n;
    int n2;
    uint *src;
    uint *src2;
    uint *dst;
    uint *dst2;
    int oldNewState;
    int vsit;
    int oldDir;
    int nodeId;
    E_LEVEL level;

    /* Warping: MapPlayerDraw does it all */
    if (iMapWarpState != 0) {
        return;
    }
    /* First tick: he falls out of the TV of the last level */
    if (bMapPlayerPlaced == 0) {
        bMapPlayerPlaced = 1;
        packed = MapPlayerPlaceAtTv(obj,0);
        obj->mpl_tvAndNextPath = obj->mpl_tvAndNextPath & 0xffff0000U | packed;
        SND_PlaySound2D(0x9a,0xff);
        found = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
        bMapJumpingIn = 1;
        obj->mpl_move = -6;
        if ((found->mtv_flags & MTV_SLOW_JUMP) == 0) {
            iMapJumpYVel = 0x20000;
        }
        else {
            obj->mpl_move = -0x19;
            iMapJumpYVel = 0x8000;
        }
        move = obj->mpl_move + -10;
        nMapJumpTicks = 2 - move;
        obj->mpl_move = move;
        iMapJumpScaleStep = (int)(0x10000 / (__int64)nMapJumpTicks);
        obj->gob_xScale = 0;
        obj->gob_yScale = 0;
        iMapJumpY = obj->gob_ypos - nMapJumpTicks * iMapJumpYVel;
    }
    /* He has landed */
    if ((bMapJumpingIn != 0) && (obj->mpl_move == -2)) {
        bMapJumpingIn = 0;
        obj->gob_xScale = 0x10000;
        obj->gob_yScale = 0x10000;
        obj->mpl_move = 0;
        return;
    }
    /* Level select mode: STOP goes back to the level list */
    if ((abPadPressed.stop != '\0') && (bLevelSelectMode != 0)) {
        iGameMode = GM_LEVEL_SELECT;
        eExitTransition = ET_FADE;
        MNU_RestorePadMap();
        return;
    }
    /* Still in the jump */
    if (obj->mpl_move < -2) {
        return;
    }
    packed = obj->mpl_packed;
    /* 400 ticks without a new situation: Gex says something */
    if ((packed & 0xfff0) < 0x1900) {
        packed = (packed + 0x10 ^ packed) & 0xfff0 ^ packed;
        goto LAB_0042ba09;
    }
    switch(packed & 0xf) {
    case 1:
        SND_VoiceAddSituation(8);
        vsit = 8;
        break;
    case 2:
        SND_VoiceAddSituation(0x2e);
        vsit = 0x2e;
        break;
    case 3:
        SND_VoiceAddSituation(0x1e);
        vsit = 0x1e;
        break;
    case 4:
    case 7:
        SND_VoiceAddSituation(0x39);
        vsit = 0x39;
        break;
    default:
        goto sw_caseD_5;
    case 6:
        SND_VoiceAddSituation(0x27);
        vsit = 0x27;
    }
    SND_VoicePlay(vsit);
sw_caseD_5:
    packed = obj->mpl_packed & 0xffff000f;
LAB_0042ba09:
    obj->mpl_packed = packed;
    /* The jump into the TV is over: load the level */
    if (obj->mpl_move == -2) {
        SND_PlaySound2D(0x99,0xff);
        enteredTv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
        iExitDestLevel = enteredTv->mtv_level;
        iDoorIdx = enteredTv->mtv_door;
        iCurrentLevel = enteredTv->mtv_level;
        iGameMode = GM_LOAD_SCENE;
        eExitTransition = ET_FADE;
        MNU_RestorePadMap();
        return;
    }
    if (obj->mpl_steps == 0) {
        if (abPadPressed.pause == '\0') {
            if (bRemoteBarBusy != 0) {
                return;
            }
            if ((abPadPressed.jump != '\0') || (cLastKey == '\r')) {
                tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
                if (tv == NULL) {
                    return;
                }
                level = tv->mtv_level;
                if (level < LV_GRAVE1) {
                    return;
                }
                if (((aLevelInfo[level].flags & LVF_BOSS) != 0) && ((abLevelProgress[level] & LVP_FINISHED) != 0)) {
                    return;
                }
                /* A TV with another level: jump in. Flag 0x10000000 = slow jump */
                if (iCurrentLevel != level) {
                    if ((abLevelProgress[level] & LVP_OPEN) == 0) {
                        return;
                    }
                    obj->mpl_move = -6;
                    if ((tv->mtv_flags & MTV_SLOW_JUMP) == 0) {
                        iMapJumpYVel = -0x20000;
                    }
                    else {
                        obj->mpl_move = -0x19;
                        iMapJumpYVel = -0x8000;
                    }
                    nMapJumpTicks = 2 - obj->mpl_move;
                    iMapJumpScaleStep = (int)(0x10000 / (__int64)nMapJumpTicks);
                    obj->gob_currentFrameGroup = 0x18;
                    obj->mpl_nFrames = 8;
                    oldDir = obj->mpl_wantedDir;
                    obj->mpl_wantedDir = 0;
                    obj->mpl_dir = oldDir;
                    MapPlayerChooseTurn(obj);
                    return;
                }
                /* A TV with this same level and flag 1: warps to the TV mtv_door of it (Planet X) */
                if ((char)tv->mtv_flags == 1) {
                    iMapWarpTv = tv->mtv_door;
                    iMapWarpState = 1;
                    nMapWarpTimer = 0;
                    return;
                }
                return;
            }
        }
        if (bRemoteBarBusy != 0) {
            return;
        }
        if (abPadPressed.left == '\0') {
            if (abPadPressed.right == '\0') {
                if (abPadPressed.up == '\0') {
                    if (abPadPressed.down == '\0') {
                        return;
                    }
                    tvD = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
                    nodeId = tvD->mtv_pathDown;
                }
                else {
                    tvU = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
                    nodeId = tvU->mtv_pathUp;
                }
            }
            else {
                tvR = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
                nodeId = tvR->mtv_pathRight;
            }
        }
        else {
            tvL = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
            nodeId = tvL->mtv_pathLeft;
        }
        /* mtv_pathLeft/Right/Up/Down of the TV = the paths to its neighbours */
        if (nodeId < 1) {
            return;
        }
        node = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE,nodeId);
        if (node == NULL) {
            DEBUG_Printf("TV %ld's path %ld does not exist\n",obj->mpl_tvAndNextPath & 0xffff, nodeId);
            return;
        }
        destTv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,node->mnd_destTv);
        if (destTv == NULL) {
            DEBUG_Printf("Path %ld's destination TV %ld does not exist\n",nodeId,node->mnd_destTv);
            return;
        }
        /* Flag 0x100: only a corner, go on without stopping */
        if (((destTv->mtv_flags & MTV_ONLY_WHEN_OPEN) != 0) && ((abLevelProgress[destTv->mtv_level] & LVP_OPEN) == 0)) {
            return;
        }
        if ((destTv->mtv_flags & MTV_CORNER) != 0) {
            MapPlayerFindNextPath(obj,destTv,obj->mpl_tvAndNextPath & 0xffff);
        }
        src = (uint *)node;
        dst = (uint *)&oMapPath;
        /* Copies the whole node object to oMapPath */
        for (n = 0x81; n != 0; n--) {
            *dst = *src;
            src++;
            dst++;
        }
        GOB_InitPath(&oMapPath);
        oMapPath.gob_yVel = 0;
        oMapPath.plt_frameSpeed = 0;
        oMapPath.plt_accl = 0;
        oMapPath.plt_path = node->plt_path;
        oMapPath.plt_fraction = 0;
        oMapPath.plt_speed = 0x18000;
        oMapPath.plt_maxSpeed = 0;
        oMapPath.plt_flags = node->plt_flags;
        iMapPathStartX = node->gob_xpos;
        iMapPathStartY = node->gob_ypos;
        oMapPath.gob_xpos = iMapPathStartX;
        oMapPath.gob_ypos = iMapPathStartY;
        obj->mpl_steps = 1;
        packed = node->mnd_destTv;
        obj->gob_currentFrameIndex = 0;
        obj->mpl_frameClock = 0;
        obj->mpl_move = 1;
        obj->mpl_tvAndNextPath = obj->mpl_tvAndNextPath & 0xffff0000U | packed;
        /* He is drawn 4 ticks behind the path, so the trail starts empty */
        nMapTrailFilled = 0;
    }
    oldNewState = oMapPath.gob_newState;
    /* Same bookkeeping that every object gets in its doit: last position, flags and frame */
    if (-1 < obj->mpl_move) {
        oMapPath.gob_xold = oMapPath.gob_xpos;
        oMapPath.gob_yold = oMapPath.gob_ypos;
        oMapPath.gob_oldFlags = oMapPath.gob_flags;
        oMapPath.gob_oldGroup = oMapPath.gob_currentFrameGroup;
        oMapPath.gob_oldIndex = oMapPath.gob_currentFrameIndex;
        oMapPath.gob_leftEdge = 0;
        oMapPath.gob_rightEdge = 0;
        oMapPath.gob_topEdge = 0;
        oMapPath.gob_bottomEdge = 0;
        oMapPath.gob_flags2 = (oMapPath.gob_flags2 ^ (oMapPath.gob_flags2 * 2 ^ oMapPath.gob_flags2) & OB2_WAS_IN_WATER) & ~OB2_IN_WATER;
        PlatformPathSkip(&oMapPath,nMapPathPointsPerTick);
        /* End of the path: arrive, or go on with the next one */
        if (oldNewState != oMapPath.gob_newState) {
            if ((obj->mpl_tvAndNextPath & 0xffff0000U) == 0) {
                obj->mpl_move = -1;
            }
            else {
                nextNode = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE,(uint)obj->mpl_tvAndNextPath >> 0x10) ;
                src2 = (uint *)nextNode;
                dst2 = (uint *)&oMapPath;
                /* Copies the next node to oMapPath */
                for (n2 = 0x81; n2 != 0; n2--) {
                    *dst2 = *src2;
                    src2++;
                    dst2++;
                }
                GOB_InitPath(&oMapPath);
                oMapPath.gob_yVel = 0;
                oMapPath.plt_frameSpeed = 0;
                oMapPath.plt_accl = 0;
                oMapPath.plt_path = nextNode->plt_path;
                oMapPath.plt_fraction = 0;
                oMapPath.plt_speed = 0x18000;
                oMapPath.plt_maxSpeed = 0;
                oMapPath.plt_flags = nextNode->plt_flags;
                iMapPathStartX = nextNode->gob_xpos;
                iMapPathStartY = nextNode->gob_ypos;
                packed = nextNode->mnd_destTv;
                oMapPath.gob_xpos = iMapPathStartX;
                oMapPath.gob_ypos = iMapPathStartY;
                obj->gob_currentFrameIndex = 0;
                obj->mpl_frameClock = 0;
                obj->mpl_move = 1;
                obj->mpl_tvAndNextPath = packed | obj->mpl_tvAndNextPath & 0xffff0000U;
                obj->mpl_tvAndNextPath = packed & 0xffff;
            }
        }
        if (oMapPath.gob_platHitType == -1) {
            oMapPath.gob_platform = NULL;
        }
        oMapPath.gob_platHitType = -1;
    }
}

/* 0x42BFE0
   Puts Gex at a TV; tvId 0 = the TV of the level he comes from. Returns the TV id */
int MapPlayerPlaceAtTv(MapPlayer *player, int tvId)
{
    MapTv *tv;
    GXObject *node;
    int nodeId;
    MapTv *gexTv;

    if (tvId == 0) {
        gexTv = M1_FindTvForLevel(iPrevLevel);
        if (gexTv != NULL) goto LAB_0042c04a;
        /* Unknown level: the TV to the main map */
        tv = M1_FindTvForLevel(0x37);
    }
    else {
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,tvId);
    }
    gexTv = tv;
    if (tv == NULL) {
        DEBUG_PrintToDebugger("ERROR: Couldn't find TV for level #%ld\n",iPrevLevel);
        gexTv = M1_FindMarkedTv();
        if (gexTv == NULL) {
            gexTv = (MapTv *)M1_FindObjectByType(OBT_MAP_TV);
        }
    }
LAB_0042c04a:
    node = NULL;
    /* The place of the first path, so he stands beside the TV */
    nodeId = gexTv->mtv_pathDown;
    if (((0 < nodeId) || (nodeId = gexTv->mtv_pathLeft, 0 < nodeId)) || (nodeId = gexTv->mtv_pathRight, 0 < nodeId)) {
        node = GOB_FindByTypeAndId(OBT_MAP_NODE,nodeId);
    }
    if (node == NULL) {
        node = (GXObject *)gexTv;
    }
    player->gob_xpos = node->gob_xpos;
    player->gob_ypos = node->gob_ypos;
    return gexTv->mtv_id;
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
    dir = 0;
    do {
        switch(dir) {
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
        if (0 < pathId) {
            found = (MapNode *)GOB_FindByTypeAndId(OBT_MAP_NODE,pathId);
            if ((fromTvId != found->mnd_destTv) && ((destTv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,found->mnd_destTv), (destTv->mtv_flags & MTV_ONLY_WHEN_OPEN) == 0 || ((abLevelProgress[destTv->mtv_level] & LVP_OPEN) != 0)))) {
                /* A second way: he has to stop */
                if (0 < onlyPath) {
                    onlyPath = 0;
                    break;
                }
                onlyPath = pathId;
            }
        }
        dir++;
    } while (dir < 4);
    player->mpl_tvAndNextPath = player->mpl_tvAndNextPath & 0xffffU | onlyPath << 0x10;
}

/* 0x42C1A0
   Sets the turn step to the shorter way round */
void MapPlayerChooseTurn(MapPlayer *player)
{
    uint absDiff;
    uint turn;
    uint diff;

    if (player->mpl_dir == player->mpl_wantedDir) {
        player->mpl_packed &= 0xffffff;
        return;
    }
    diff = player->mpl_wantedDir - player->mpl_dir;
    absDiff = diff;
    if ((int)diff < 0) {
        absDiff = -diff;
    }
    /* More than half a turn: go the other way */
    turn = diff;
    if (4 < (int)absDiff) {
        turn = (int)absDiff >> 0x1f;
        turn = 4 - (((absDiff ^ turn) - turn & 3 ^ turn) - turn);
        if (0 < (int)diff) {
            turn = -turn;
        }
    }
    if ((int)turn < 0) {
        player->mpl_packed |= 0xff000000;
        return;
    }
    player->mpl_packed = player->mpl_packed & 0xffffffU | 0x1000000;
}

/* 0x42C230
   Draws Gex on the map and moves him: jump in and out of a TV, warp, walk */
void MapPlayerDraw(MapPlayer *obj)
{
    int nTrailLeft;
    MapTv *tv;
    MapTv *arrivedTv;
    int frame;
    uint uval;
    bool bJumpEnds;
    int savedY;
    int savedXScale;
    int savedYScale;
    uint savedPixc;
    int move;
    E_LEVEL level;
    int sound;
    int step;
    int jumpTick;
    bool bInJump;
    int scale;

    if (iMapWarpState != 0) {
        /* Warp: 1 = spark at the old TV, 2 = spark at the new one */
        if (iMapWarpState == 1) {
            nMapWarpTimer++;
            if (nMapWarpTicks < nMapWarpTimer) {
                MapPlayerPlaceAtTv(obj,iMapWarpTv);
                obj->mpl_tvAndNextPath = obj->mpl_tvAndNextPath & 0xffff0000U | iMapWarpTv;
                GOB_FindByTypeAndId(OBT_MAP_TV,iMapWarpTv);
                iMapWarpState = 2;
                nMapWarpTimer = 0;
                return;
            }
            MapPlayerDrawWarp(obj->gob_xpos,obj->gob_ypos);
            return;
        }
        if (iMapWarpState != 2) {
            return;
        }
        nMapWarpTimer++;
        if (nMapWarpTicks < nMapWarpTimer) {
            iMapWarpState = 0;
            return;
        }
        MapPlayerDrawWarp(obj->gob_xpos,obj->gob_ypos);
        return;
    }
    bInJump = false;
    if (bMapJumpingIn == 0) {
LAB_0042c292:
        move = obj->mpl_move;
        bJumpEnds = move == -2;
    }
    else {
        move = obj->mpl_move;
        bJumpEnds = false;
        if (move == -2) {
            bMapJumpingIn = 0;
            obj->mpl_move = 0;
            obj->gob_xScale = 0x10000;
            obj->gob_yScale = 0x10000;
            goto LAB_0042c292;
        }
    }
    if (bJumpEnds || move < -2) {
        MapPlayerTurnStep(obj);
        obj->mpl_move++;
        if (bMapJumpingIn == 0) {
            /* Out: he moves up and shrinks */
            savedY = obj->gob_ypos + iMapJumpYVel;
            obj->gob_ypos = savedY;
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
        bInJump = true;
        jumpTick = obj->mpl_move + 2 + nMapJumpTicks;
        if (savedXScale != savedYScale) {
            if (savedXScale == 0) {
                obj->gob_xScale = savedYScale;
            }
            else if (savedYScale == 0) {
                obj->gob_yScale = savedXScale;
            }
        }
        scale = obj->gob_xScale;
        if (scale < 1) {
            obj->gob_xScale = jumpTick * iMapJumpScaleStep + scale;
        }
        else {
            obj->gob_xScale = scale - jumpTick * iMapJumpScaleStep;
        }
        scale = obj->gob_yScale;
        if (scale < 1) {
            obj->gob_yScale = jumpTick * iMapJumpScaleStep + scale;
        }
        else {
            obj->gob_yScale = scale - jumpTick * iMapJumpScaleStep;
        }
        obj->gob_lastShown = 0;
        goto LAB_0042c70f;
    }
    /* Trail is full: draw him at its oldest position */
    if ((move == 1) && (5 < obj->mpl_steps)) {
        obj->mpl_dir = obj->mpl_wantedDir;
        MapPlayerFaceDirection (obj,oMapPath.gob_xpos - aMapTrail[3].x,oMapPath.gob_ypos - aMapTrail[3].y);
        MapPlayerChooseTurn(obj);
        MapPlayerTurnStep(obj);
        obj->gob_xpos = aMapTrail[3].x;
        obj->gob_ypos = aMapTrail[3].y;
        aMapTrail[3].x = aMapTrail[2].x;
        aMapTrail[3].y = aMapTrail[2].y;
        aMapTrail[2].x = aMapTrail[1].x;
        aMapTrail[2].y = aMapTrail[1].y;
        aMapTrail[1].x = aMapTrail[0].x;
        aMapTrail[1].y = aMapTrail[0].y;
        aMapTrail[0].x = oMapPath.gob_xpos;
        aMapTrail[0].y = oMapPath.gob_ypos;
        goto LAB_0042c70f;
    }
    if (move != -1) {
        /* The first 5 ticks of a path fill the trail */
        if (obj->mpl_steps != 0) {
            if (obj->mpl_steps == 1) {
                obj->mpl_dir = obj->mpl_wantedDir;
                MapPlayerFaceDirection (obj,oMapPath.gob_xpos - iMapPathStartX,oMapPath.gob_ypos - iMapPathStartY);
                MapPlayerChooseTurn(obj);
            }
            MapPlayerTurnStep(obj);
            if (3 < obj->mpl_steps) {
                aMapTrail[3].x = aMapTrail[2].x;
                aMapTrail[3].y = aMapTrail[2].y;
            }
            if (2 < obj->mpl_steps) {
                aMapTrail[2].x = aMapTrail[1].x;
                aMapTrail[2].y = aMapTrail[1].y;
            }
            if (1 < obj->mpl_steps) {
                aMapTrail[1].x = aMapTrail[0].x;
                aMapTrail[1].y = aMapTrail[0].y;
            }
            aMapTrail[0].x = oMapPath.gob_xpos;
            aMapTrail[0].y = oMapPath.gob_ypos;
            obj->mpl_steps++;
            if (nMapTrailFilled < 4) {
                nMapTrailFilled++;
            }
        }
        goto LAB_0042c70f;
    }
    if (nMapTrailFilled < 4) {
        nTrailLeft = nMapTrailFilled + -1;
    }
    else {
        nTrailLeft = 4;
    }
    /* Arrived: the TV makes its sound */
    nTrailLeft -= obj->mpl_steps;
    if (nTrailLeft == -2) {
        tv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
        level = tv->mtv_level;
        if (level < LV_GRAVE1) {
LAB_0042c503:
            sound = 0x9d;
LAB_0042c50d:
            SND_PlaySound2D(sound,0xff);
        }
        else {
            if ((abLevelProgress[level] & LVP_FINISHED) != 0) {
                sound = 0x97;
                goto LAB_0042c50d;
            }
            if ((abLevelProgress[level] & LVP_OPEN) == 0) goto LAB_0042c503;
            uval = aLevelInfo[level].flags & 0xf;
            SND_PlaySound2D(aiTvSounds[uval],0xff);
            if (uval == 4) {
                SND_VoicePlay(7);
            }
        }
        obj->mpl_steps = nMapTrailFilled + -1;
        obj->mpl_dir = obj->mpl_wantedDir;
        if (obj->mpl_wantedDir != 4) {
            obj->gob_currentFrameGroup = 0x19;
            obj->mpl_nFrames = 8;
        }
        obj->mpl_wantedDir = 4;
        obj->gob_xScale = oMapPath.gob_xScale;
        MapPlayerChooseTurn(obj);
    }
    MapPlayerTurnStep(obj);
    step = obj->mpl_steps;
    if (aMapTrail[step].x != 0) {
        obj->gob_xpos = aMapTrail[step].x;
        obj->gob_ypos = aMapTrail[step].y;
    }
    /* Uses up the rest of the trail */
    obj->mpl_steps = step + -1;
    if (step + -1 < 0) {
        arrivedTv = (MapTv *)GOB_FindByTypeAndId(OBT_MAP_TV,obj->mpl_tvAndNextPath & 0xffff);
        if ((((byte)aLevelInfo[arrivedTv->mtv_level].flags & 0xf) == 2) && ((abLevelProgress[arrivedTv->mtv_level] & LVP_OPEN) != 0)) {
            SND_PlaySound2D(0xa0,0xff);
        }
        obj->mpl_steps = 0;
        obj->mpl_move = 0;
        obj->gob_currentFrameGroup = 0x19;
        obj->mpl_nFrames = 8;
        obj->mpl_wantedDir = 4;
        uval = obj->gob_currentFrameIndex >> 0x1f;
        obj->gob_currentFrameIndex = ((obj->gob_currentFrameIndex ^ uval) - uval & 7 ^ uval) - uval;
    }
LAB_0042c70f:
    GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
    /* Animation: half a frame per tick */
    frame = obj->mpl_frameClock >> 0x10;
    obj->gob_currentFrameIndex = frame;
    obj->mpl_frameClock += 0x8000;
    if (obj->mpl_nFrames <= frame) {
        obj->mpl_frameClock = 0;
        obj->gob_currentFrameIndex = 0;
    }
    /* Undo the changes for the picture */
    if (bInJump) {
        obj->gob_xScale = savedXScale;
        obj->gob_yScale = savedYScale;
        obj->gob_pixc = savedPixc;
        obj->gob_ypos = savedY;
        return;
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
        if (dy < 1) {
            player->gob_currentFrameGroup = 0x1a;
            player->mpl_nFrames = 10;
            absX = oMapPath.gob_xScale;
            player->mpl_wantedDir = 0;
            player->gob_xScale = absX;
        }
        else {
            player->gob_currentFrameGroup = 0x1b;
            player->mpl_nFrames = 10;
            absX = oMapPath.gob_xScale;
            player->mpl_wantedDir = 4;
            player->gob_xScale = absX;
        }
        nMapPathPointsPerTick = 4;
        return;
    }
    if (absY < longer >> 1) {
        player->gob_currentFrameGroup = 0x1c;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        if (dx < 1) {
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
    if ((0 < dx) && (dy < 0)) {
        player->gob_currentFrameGroup = 0x17;
        player->mpl_nFrames = 10;
        player->gob_xScale = -oMapPath.gob_xScale;
        player->mpl_wantedDir = 1;
        /* Diagonals are walked at half the points per tick */
        nMapPathPointsPerTick = 2;
        return;
    }
    if ((dx < 0) && (0 < dy)) {
        player->gob_currentFrameGroup = 0x16;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        player->mpl_wantedDir = 5;
        player->gob_xScale = absX;
        nMapPathPointsPerTick = 2;
        return;
    }
    if ((dx < 1) || (dy < 1)) {
        player->gob_currentFrameGroup = 0x17;
        player->mpl_nFrames = 10;
        absX = oMapPath.gob_xScale;
        player->mpl_wantedDir = 7;
        player->gob_xScale = absX;
        nMapPathPointsPerTick = 2;
        return;
    }
    player->gob_currentFrameGroup = 0x16;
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
        dir = player->mpl_dir + (player->mpl_packed >> 0x18);
        player->mpl_dir = dir;
        /* Off by one (7 would be right): direction 8 has no picture, so the old one stays for a tick */
        if (8 < dir) {
            player->mpl_dir = dir + -8;
        }
        switch(player->mpl_dir) {
        case 0:
            player->gob_currentFrameGroup = 0x1a;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 1:
            player->gob_currentFrameGroup = 0x17;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 2:
            player->gob_currentFrameGroup = 0x1c;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 3:
            player->gob_currentFrameGroup = 0x16;
            player->mpl_nFrames = 10;
            player->gob_xScale = -oMapPath.gob_xScale;
            return;
        case 4:
            player->gob_currentFrameGroup = 0x1b;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 5:
            player->gob_currentFrameGroup = 0x16;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 6:
            player->gob_currentFrameGroup = 0x1c;
            player->mpl_nFrames = 10;
            player->gob_xScale = oMapPath.gob_xScale;
            return;
        case 7:
            player->gob_currentFrameGroup = 0x17;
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
