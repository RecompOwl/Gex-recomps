#include "gex.h"

/* 0x40CF60
   Object type 256 init: tally screen after a level (level 0x44) */
void TallyInit(Tally *obj)
{
    bPlayerAutoWalk = 1;
    eExitTransition = ET_FADE;
    bBackgroundStatic = 0;
    bCameraFollowEnabled = 0;
    obj->tal_points = 0;
    obj->tal_delay = 0;
    obj->tal_step = 1;
    obj->tal_count = iHealthPoints;
    obj->gob_ypos = iTallyTopOffset + iCameraY + 0x200000;
    obj->gob_xpos = iCameraX + 0xc60000;
    obj->tal_unused6 = 0x640000;
    obj->gob_currentFrameIndex = -1;
    obj->tal_remoteFrame = 0;
    GOB_SetObjectDisplayPriority((GXObject *)obj,4);
    iTallyUnusedXVel = 0;
    iTallyUnusedAnim = 0x25;
    iTallyUnused9 = 9;
    obj->tal_unused4 = 0;
    iTallyStepSpeed = 0x1999;
    GOB_AddObject(OBT_PLAYER,0x640000,iTallyGexY,pPlayerObjectLoadData);
    pPlayer->gob_flags |= OB_FLIPX;
}

/* 0x40D050
   Type 256 doit: the tally after a level. tal_step 1 health, 2 power-ups, 4-5 Gex reacts, 7 Gex runs off */
void TallyDoit(Tally *obj)
{
    int points;
    E_POWERUP *pPoints;
    bool hasBonus;
    int itemId;
    E_LVF levelFlags;
    int *pSlot;

    levelFlags = aLevelInfo[iPrevLevel].flags;
    if ((obj->tal_delay & 0xffff0000U) == 0) {
        obj->tal_delay = iTallyStepSpeed + obj->tal_delay;
        return;
    }
    switch(obj->tal_step) {
    case 1:
        if (obj->tal_count == 0) {
            obj->tal_step = 2;
            obj->tal_points = 0;
            obj->tal_count = 2;
        }
        else {
            pSlot = &obj->tal_points;
            if ((levelFlags & LVF_BOSS) == 0) {
                if (*pSlot == 0) {
                    /* Health points: 250, then doubled for each one left */
                    *pSlot = 0xfa;
                }
                else {
                    *pSlot = *pSlot * 2;
                }
            }
            else {
                /* Boss level: 25000 once */
                *pSlot = 25000;
            }
            GOB_AddScorePopup((GXObject *)obj,*pSlot,obj->gob_xpos,obj->gob_ypos);
            SND_PlaySound2D(0x72,0xff);
            obj->gob_xpos += 0xe0000;
            TallyPrintNumber(obj->tal_step,*pSlot);
            if ((levelFlags & LVF_BOSS) == 0) {
                iHealthPoints--;
                obj->tal_count = obj->tal_count + -1;
            }
            else {
                obj->tal_count = 0;
                obj->tal_step = 2;
                *pSlot = 0;
            }
        }
        break;
    case 2:
        hasBonus = false;
        if ((levelFlags & LVF_BOSS) == 0) {
            if (-1 < obj->tal_count) {
                pPoints = aiStoredPowerUp + obj->tal_count;
                do {
                    if (PU_NONE < *pPoints) {
                        hasBonus = true;
                    }
                    pPoints--;
                    pSlot = &obj->tal_count;
                    *pSlot = *pSlot + -1;
                } while (-1 < *pSlot);
            }
            if (!hasBonus) {
                if (nPawContainers < 4) {
                    obj->tal_step = 4;
                    obj->gob_xpos = 0x640000;
                    obj->gob_ypos = iTallyGexY;
                    iTallyUnusedAnim = 0x26;
                    obj->tal_unused4 = 0;
                    iTallyUnused9 = 9;
                    iTallyUnusedXVel = 0x40000;
                }
                else {
                    hasBonus = true;
                    nPawContainers--;
                }
                if (!hasBonus) {
                    obj->tal_step = 4;
                    obj->gob_xpos = 0x640000;
                    obj->gob_ypos = iTallyGexY;
                    iTallyUnusedAnim = 0x26;
                    obj->tal_unused4 = 0;
                    iTallyUnused9 = 9;
                    iTallyUnusedXVel = 0x40000;
                    break;
                }
            }
            points = obj->tal_points;
            if (points < 8000) {
                if (points == 0) {
                    /* Stored power-ups and extra paws: 2000, doubled up to 8000 */
                    obj->tal_points = 2000;
                }
                else {
                    obj->tal_points = points * 2;
                }
                GOB_AddScorePopup((GXObject *)obj,obj->tal_points,obj->gob_xpos,obj->gob_ypos);
                SND_PlaySound2D(0x72,0xff);
                points = obj->tal_points;
                itemId = 2;
            }
            else {
                GOB_AddScorePopup((GXObject *)obj,points,obj->gob_xpos,obj->gob_ypos);
                SND_PlaySound2D(0x72,0xff);
                points = obj->tal_points;
                itemId = 3;
            }
            TallyPrintNumber(itemId,points);
            obj->gob_xpos = obj->gob_xpos + -0xe0000;
        }
        else if (obj->tal_count == iHealthPoints) {
            obj->tal_step = 4;
        }
        else {
            /* Boss level: one life for each health point left */
            nLives++;
            obj->tal_count++;
            SND_PlaySound2D(0x72,0xff);
            TallyPrintNumber(3,obj->tal_count);
        }
        break;
    case 4:
        pPlayer->gob_newState = PS_OldMan;
        obj->tal_step = 5;
        break;
    case 5:
        if (pPlayer->gob_state != PS_OldMan) {
            obj->tal_step = 7;
            InitPlayerRun(pPlayer);
        }
        break;
    case 7:
        if (((iMusicPlaying == 0) || (points = SND_MusicFinished(), points != 0)) && (0x153ffff < pPlayer->gob_xpos)) {
            bPlayerAutoWalk = 0;
            iGameMode = GM_PLAY_LEVEL;
            eExitTransition = ET_FADE;
        }
    }
    obj->tal_delay = 0;
}

/* 0x40D3F0
   Writes value right-aligned with leading zeros into the text of menu item id */
void TallyPrintNumber(int id, int value)
{
    MenuItem *item;
    uint count;
    int nText;
    int nDigits;
    char *pOut;
    char *pDigit;
    char digits [8];
    char c;
    int digitPos;

    item = (MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT,id);
    pOut = item->mi_text;
    sprintf(digits,szFormatInt,value);
    count = 0xffffffff;
    pDigit = digits;
    do {
        if (count == 0) break;
        count--;
        c = *pDigit;
        pDigit++;
    } while (c != '\0');
    nDigits = ~count - 1;
    count = 0xffffffff;
    pDigit = pOut;
    do {
        if (count == 0) break;
        count--;
        c = *pDigit;
        pDigit++;
    } while (c != '\0');
    nText = ~count - 1;
    pOut += (~count - 2);
    if (0 < nText) {
        do {
            if (nDigits == 0) {
                *pOut = '0';
            }
            else {
                digitPos = nDigits + -1;
                nDigits--;
                *pOut = digits[digitPos];
            }
            nText--;
            pOut--;
        } while (nText != 0);
    }
}

/* 0x40D470
   Object type 256 draw: the remotes won in the level */
void TallyDraw(Tally *obj)
{
    int i;
    uint *pRemote;
    byte abRemoteAnim [24];
    int savedX;
    int savedY;
    uint remote;

    i = 0;
    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    abRemoteAnim[0] = 0;
    abRemoteAnim[1] = 0;
    abRemoteAnim[3] = 2;
    abRemoteAnim[4] = 8;
    abRemoteAnim[5] = 0xe;
    abRemoteAnim[6] = 1;
    abRemoteAnim[7] = 7;
    abRemoteAnim[8] = 0xd;
    abRemoteAnim[9] = 4;
    abRemoteAnim[10] = 10;
    abRemoteAnim[0xb] = 0x10;
    abRemoteAnim[0xc] = 5;
    abRemoteAnim[0xd] = 0xb;
    abRemoteAnim[0xe] = 0x11;
    abRemoteAnim[2] = 0;
    abRemoteAnim[0x12] = 0;
    abRemoteAnim[0xf] = 3;
    abRemoteAnim[0x10] = 9;
    abRemoteAnim[0x11] = 0xf;
    pRemote = auHeldRemotes;
    abRemoteAnim[0x13] = 6;
    abRemoteAnim[0x14] = 0xc;
    obj->gob_xpos = iTallyRemoteX;
    obj->gob_ypos = iTallyRemoteY;
    do {
        remote = *pRemote;
        /* 3 and 4 = empty place */
        if ((remote != 4) && (remote != 3)) {
            /* 38 frames = one turn; every remote is one frame ahead of the last */
            obj->gob_currentFrameIndex = (obj->tal_remoteFrame + i) % 0x26 + (uint)abRemoteAnim [(aLevelInfo[(remote & 0xffff00) >> 8].flags & 0xf) * 3 + ((remote & 0xf000000) >> 0x18)] * 0x26;
            GOB_DisplayObject((GXObject *)obj);
            obj->gob_xpos += iTallyRemoteStep;
        }
        pRemote++;
        i++;
    } while (pRemote < &auHeldRemotes[6]);
    obj->gob_currentFrameIndex = -1;
    i = obj->tal_remoteFrame + 1;
    obj->tal_remoteFrame = i;
    if (0x25 < i) {
        obj->tal_remoteFrame = 0;
    }
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
}
