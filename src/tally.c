#include "gex.h"

/* Menu texts of the tally screen that show a number */
#define TALLY_TEXT_HEALTH 1
#define TALLY_TEXT_POWERUPS 2
#define TALLY_TEXT_LIVES 3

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
    obj->tal_step = TLS_HEALTH;
    obj->tal_count = iHealthPoints;
    obj->gob_ypos = iTallyTopOffset + iCameraY + GEX_POS(32);
    obj->gob_xpos = iCameraX + GEX_POS(198);
    obj->tal_unused6 = GEX_POS(100);
    obj->gob_currentFrameIndex = -1;
    obj->tal_remoteFrame = 0;
    GOB_SetObjectDisplayPriority((GXObject *)obj, LAYER_PLAYER);
    iTallyUnusedXVel = 0;
    iTallyUnusedAnim = 37;
    iTallyUnused9 = 9;
    obj->tal_unused4 = 0;
    iTallyStepSpeed = FIXED(0.1);
    GOB_AddObject(OBT_PLAYER, GEX_POS(100), iTallyGexY, pPlayerObjectLoadData);
    pPlayer->gob_flags |= OB_FLIPX;
}

/* 0x40D050
   Type 256 doit: the tally after a level, one step every 12 ticks */
void TallyDoit(Tally *obj)
{
    bool bBoss;
    bool bHasBonus;
    int line;

    bBoss = (aLevelInfo[iPrevLevel].flags & LVF_BOSS) != 0;
    if (FIXED_INT(obj->tal_delay) == 0) {
        obj->tal_delay += iTallyStepSpeed;
        return;
    }
    switch (obj->tal_step) {
    case TLS_HEALTH:
        if (obj->tal_count == 0) {
            obj->tal_step = TLS_POWERUPS;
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
        TallyPrintNumber(TALLY_TEXT_HEALTH, obj->tal_points);
        if (bBoss) {
            obj->tal_step = TLS_POWERUPS;
            obj->tal_points = 0;
            obj->tal_count = 0;
        }
        else {
            iHealthPoints--;
            obj->tal_count--;
        }
        break;
    case TLS_POWERUPS:
        if (bBoss) {
            /* Boss level: one life for each health point left */
            if (obj->tal_count == iHealthPoints) {
                obj->tal_step = TLS_GEX_REACTS;
                break;
            }
            nLives++;
            obj->tal_count++;
            SND_PlaySound2D(SFX_TALLY_COUNT, SFX_2D_FULL_VOLUME);
            TallyPrintNumber(TALLY_TEXT_LIVES, obj->tal_count);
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
            obj->tal_step = TLS_GEX_REACTS;
            obj->gob_xpos = GEX_POS(100);
            obj->gob_ypos = iTallyGexY;
            iTallyUnusedAnim = 38;
            obj->tal_unused4 = 0;
            iTallyUnused9 = 9;
            iTallyUnusedXVel = GEX_POS(4);
            break;
        }
        /* 2000, doubled up to 8000, which then goes to the text below */
        line = TALLY_TEXT_LIVES;
        if (obj->tal_points < 8000) {
            line = TALLY_TEXT_POWERUPS;
            obj->tal_points = obj->tal_points == 0 ? 2000 : obj->tal_points * 2;
        }
        GOB_AddScorePopup((GXObject *)obj, obj->tal_points, obj->gob_xpos, obj->gob_ypos);
        SND_PlaySound2D(SFX_TALLY_COUNT, SFX_2D_FULL_VOLUME);
        TallyPrintNumber(line, obj->tal_points);
        obj->gob_xpos -= GEX_POS(14);
        break;
    case TLS_GEX_REACTS:
        pPlayer->gob_newState = PS_OldMan;
        obj->tal_step = TLS_WAIT_FOR_GEX;
        break;
    case TLS_WAIT_FOR_GEX:
        if (pPlayer->gob_state != PS_OldMan) {
            obj->tal_step = TLS_GEX_LEAVES;
            InitPlayerRun(pPlayer);
        }
        break;
    case TLS_GEX_LEAVES:
        if ((iMusicPlaying == 0 || SND_MusicFinished() != 0) && pPlayer->gob_xpos >= GEX_POS(SCREEN_WIDTH + 20)) {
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
    /* Animation of the remote per world and colour */
    static const byte abRemoteAnim[7][3] = {{0, 0, 0},   {2, 8, 14}, {1, 7, 13}, {4, 10, 16},
                                            {5, 11, 17}, {3, 9, 15}, {0, 6, 12}};
    uint remote;
    int savedX;
    int savedY;
    int anim;
    int slot;

    obj->gob_flags2 |= OB2_NO_INTERPOLATION;
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    obj->gob_xpos = iTallyRemoteX;
    obj->gob_ypos = iTallyRemoteY;
    for (slot = 0; slot < MAX_HELD_REMOTES; slot++) {
        remote = auHeldRemotes[slot];
        if (remote != RK_NONE && remote != RK_VIDEO_TAPE) {
            anim = abRemoteAnim[LEVEL_WORLD(REMOTE_LEVEL(remote))][REMOTE_COLOUR(remote)];
            /* Every remote is one frame ahead of the last */
            obj->gob_currentFrameIndex = anim * REMOTE_TURN_FRAMES + (obj->tal_remoteFrame + slot) % REMOTE_TURN_FRAMES;
            GOB_DisplayObject((GXObject *)obj);
            obj->gob_xpos += iTallyRemoteStep;
        }
    }
    obj->gob_currentFrameIndex = -1;
    obj->tal_remoteFrame++;
    if (obj->tal_remoteFrame >= REMOTE_TURN_FRAMES) {
        obj->tal_remoteFrame = 0;
    }
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
}
