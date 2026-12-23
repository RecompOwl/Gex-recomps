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
    obj->gob_ypos = iTallyTopOffset + iCameraY + GEX_POS(32);
    obj->gob_xpos = iCameraX + GEX_POS(198);
    obj->tal_unused6 = 0x640000;
    obj->gob_currentFrameIndex = -1;
    obj->tal_remoteFrame = 0;
    GOB_SetObjectDisplayPriority((GXObject *)obj, 4);
    iTallyUnusedXVel = 0;
    iTallyUnusedAnim = 37;
    iTallyUnused9 = 9;
    obj->tal_unused4 = 0;
    iTallyStepSpeed = 0x1999;
    GOB_AddObject(OBT_PLAYER, GEX_POS(100), iTallyGexY, pPlayerObjectLoadData);
    pPlayer->gob_flags |= OB_FLIPX;
}

/* 0x40D050
   Type 256 doit: the tally after a level. tal_step 1 health, 2 power-ups, 4-5 Gex reacts, 7 Gex runs off */
void TallyDoit(Tally *obj)
{
    bool bBoss;
    bool bHasBonus;
    int line;

    bBoss = (aLevelInfo[iPrevLevel].flags & LVF_BOSS) != 0;
    if ((obj->tal_delay & 0xffff0000) == 0) {
        obj->tal_delay += iTallyStepSpeed;
        return;
    }
    switch (obj->tal_step) {
    case 1:
        if (obj->tal_count == 0) {
            obj->tal_step = 2;
            obj->tal_points = 0;
            obj->tal_count = 2;
            break;
        }
        if (bBoss) {
            /* Boss level: 25000 once */
            obj->tal_points = 25000;
        }
        else {
            /* Health points: 250, then doubled for each one left */
            obj->tal_points = obj->tal_points == 0 ? 250 : obj->tal_points * 2;
        }
        GOB_AddScorePopup((GXObject *)obj, obj->tal_points, obj->gob_xpos, obj->gob_ypos);
        SND_PlaySound2D(SFX_TALLY_COUNT, SFX_2D_FULL_VOLUME);
        obj->gob_xpos += GEX_POS(14);
        TallyPrintNumber(obj->tal_step, obj->tal_points);
        if (bBoss) {
            obj->tal_step = 2;
            obj->tal_points = 0;
            obj->tal_count = 0;
        }
        else {
            iHealthPoints--;
            obj->tal_count--;
        }
        break;
    case 2:
        if (bBoss) {
            /* Boss level: one life for each health point left */
            if (obj->tal_count == iHealthPoints) {
                obj->tal_step = 4;
                break;
            }
            nLives++;
            obj->tal_count++;
            SND_PlaySound2D(SFX_TALLY_COUNT, SFX_2D_FULL_VOLUME);
            TallyPrintNumber(3, obj->tal_count);
            break;
        }
        /* Stored power-ups (all together, only once), then the extra paws one by one */
        bHasBonus = false;
        for (; obj->tal_count >= 0; obj->tal_count--) {
            if (aiStoredPowerUp[obj->tal_count] > PU_NONE) {
                bHasBonus = true;
            }
        }
        if (!bHasBonus && nPawContainers > 3) {
            nPawContainers--;
            bHasBonus = true;
        }
        if (!bHasBonus) {
            obj->tal_step = 4;
            obj->gob_xpos = GEX_POS(100);
            obj->gob_ypos = iTallyGexY;
            iTallyUnusedAnim = 38;
            obj->tal_unused4 = 0;
            iTallyUnused9 = 9;
            iTallyUnusedXVel = 0x40000;
            break;
        }
        /* 2000, doubled up to 8000 */
        line = 3;
        if (obj->tal_points < 8000) {
            line = 2;
            obj->tal_points = obj->tal_points == 0 ? 2000 : obj->tal_points * 2;
        }
        GOB_AddScorePopup((GXObject *)obj, obj->tal_points, obj->gob_xpos, obj->gob_ypos);
        SND_PlaySound2D(SFX_TALLY_COUNT, SFX_2D_FULL_VOLUME);
        TallyPrintNumber(line, obj->tal_points);
        obj->gob_xpos -= GEX_POS(14);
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
        if ((iMusicPlaying == 0 || SND_MusicFinished() != 0) && pPlayer->gob_xpos >= GEX_POS(340)) {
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
    char *text;
    char digits[8];
    int nDigits;
    int i;

    text = ((MenuItem *)GOB_FindByTypeAndId(OBT_MENU_FONT, id))->mi_text;
    sprintf(digits, szFormatInt, value);
    nDigits = strlen(digits);
    for (i = strlen(text) - 1; i >= 0; i--) {
        if (nDigits == 0) {
            text[i] = '0';
        }
        else {
            nDigits--;
            text[i] = digits[nDigits];
        }
    }
}

/* 0x40D470
   Object type 256 draw: the remotes won in the level */
void TallyDraw(Tally *obj)
{
    /* Animation of the remote per kind of level and colour */
    static const byte abRemoteAnim[7][3] = {{0, 0, 0},   {2, 8, 14}, {1, 7, 13}, {4, 10, 16},
                                            {5, 11, 17}, {3, 9, 15}, {0, 6, 12}};
    uint remote;
    int savedX;
    int savedY;
    int kind;
    int colour;
    int i;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    obj->gob_xpos = iTallyRemoteX;
    obj->gob_ypos = iTallyRemoteY;
    for (i = 0; i < 6; i++) {
        remote = auHeldRemotes[i];
        /* 3 and 4 = empty place */
        if (remote != 4 && remote != 3) {
            kind = aLevelInfo[(remote >> 8) & 0xffff].flags & 0xf;
            colour = (remote >> 24) & 0xf;
            /* 38 frames = one turn; every remote is one frame ahead of the last */
            obj->gob_currentFrameIndex = abRemoteAnim[kind][colour] * 38 + (obj->tal_remoteFrame + i) % 38;
            GOB_DisplayObject((GXObject *)obj);
            obj->gob_xpos += iTallyRemoteStep;
        }
    }
    obj->gob_currentFrameIndex = -1;
    obj->tal_remoteFrame++;
    if (obj->tal_remoteFrame >= 38) {
        obj->tal_remoteFrame = 0;
    }
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
}
