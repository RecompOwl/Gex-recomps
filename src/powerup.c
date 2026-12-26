#include "gex.h"

/* The shell bursts */
static void PowerUpPop(PowerUp *obj)
{
    obj->gob_state = PUS_POPS;
    obj->gob_currentFrameGroup = GXA_SHELL_POPS + aiPowerUpColour[obj->pup_kind];
    obj->gob_currentFrameIndex = 0;
    obj->pup_frameClock = 0;
}

/* 0x437C8
   Power-up collision: touched without the tongue it pops and gives one health point */
void PowerUpClid(PowerUp *obj, CollideInfo *pClid)
{
    E_OBJTYPE savedType;

    if (pClid->cld_small != 0 && obj->gob_state == PUS_WHOLE && HIT_AREA_TYPE(obj->gob_phaClidWith) == HA_ATTACK) {
        PowerUpPop(obj);
        GOB_MakeSoundDefault((GXObject *)obj, SFX_POWER_UP_POPS);
        /* Touched, not eaten: counts as one health point */
        savedType = obj->gob_type;
        obj->gob_type = OBT_PU_HEALTH;
        PlayerEatObject((GXObject *)obj);
        obj->gob_type = savedType;
    }
}

/* 0x4395C
   Power-up doit */
void PowerUpDoit(PowerUp *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        GOB_ResetPlatformHit((GXObject *)obj);
        return;
    }
    if (obj->gob_state == PUS_WHOLE) {
        /* Unused switch: every power-up pops at once */
        if (bPopAllPowerUps != 0) {
            PowerUpPop(obj);
            return;
        }
        /* Unused switch: power-ups stay fixed on the screen */
        if (bPowerUpsFollowCamera != 0) {
            obj->gob_xpos = obj->pup_screenX + iCameraX;
            obj->gob_ypos = obj->pup_screenY + iCameraY;
        }
        GOB_PlayVoiceIfGexSeesMe((GXObject *)obj, VS_POWER_UP_WHEN_HURT);
        obj->gob_objectLoadData = pPlayerObjectLoadData;
        obj->pup_frameClock += iPowerUpShellSpeed;
        if (obj->pup_frameClock > FIXED(1)) {
            obj->pup_frameClock -= FIXED(1);
            obj->pup_shellStep++;
        }
        if ((obj->pup_moveFlags & PMF_BOUNCES) != 0) {
            GOB_MoveX((GXObject *)obj);
            GOB_MoveY((GXObject *)obj);
            if (GOB_LandedOnContoursWithOffset((GXObject *)obj, iPowerUpFeetOffset) != 0) {
                obj->gob_yVel = min(iPowerUpBounce - obj->gob_yVel, iPowerUpMinBounce);
                GOB_GlueToContour(pLevData, (GXObject *)obj);
                obj->gob_ypos -= iPowerUpFeetOffset;
            }
        }
        obj->gob_currentFrameGroup = GXA_ICONS;
        obj->gob_currentFrameIndex = obj->pup_kind;
    }
    else if (obj->gob_state == PUS_POPS) {
        obj->pup_frameClock += iPowerUpPopSpeed;
        if (obj->pup_frameClock > FIXED(1)) {
            obj->pup_frameClock -= FIXED(1);
            if (obj->gob_currentFrameIndex == 4) {
                GOB_RemoveAnyObject((GXObject *)obj);
            }
            else {
                obj->gob_currentFrameIndex++;
            }
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43C08
   Power-up draw */
void PowerUpDraw(PowerUp *obj)
{
    if (obj->gob_state == PUS_WHOLE) {
        PowerUpDrawShell(obj);
        obj->gob_currentFrameIndex = obj->pup_kind;
        obj->gob_currentFrameGroup = GXA_ICONS;
        if ((obj->pup_moveFlags & PMF_SPINS) != 0) {
            obj->pup_spinAngle = GEX_ANGLE_WRAP(obj->pup_spinAngle + iPowerUpSpin);
            obj->gob_angle = obj->pup_spinAngle;
            GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
            obj->gob_angle = 0;
        }
        else {
            GOB_DisplayObject((GXObject *)obj);
        }
    }
    else if (obj->gob_state == PUS_POPS) {
        GOB_DisplayObject((GXObject *)obj);
    }
}

/* 0x43898
   Draws the coloured part around a power-up icon: the shell, and in 3 of 4 steps a gleam on it */
void PowerUpDrawShell(PowerUp *obj)
{
    uint savedPixc;

    savedPixc = obj->gob_pixc;
    obj->gob_pixc = uPowerUpShellPixc;
    obj->gob_currentFrameGroup = GXA_SHELL + aiPowerUpColour[obj->pup_kind];
    obj->gob_currentFrameIndex = 2;
    GOB_DisplayObject((GXObject *)obj);
    switch (obj->pup_shellStep & 3) {
    case 1:
    case 3:
        obj->gob_currentFrameIndex = 0;
        obj->gob_pixc = uPowerUpGlowPixcA;
        GOB_DisplayObject((GXObject *)obj);
        break;
    case 2:
        obj->gob_currentFrameIndex = 1;
        obj->gob_pixc = uPowerUpGlowPixcB;
        GOB_DisplayObject((GXObject *)obj);
    }
    obj->gob_pixc = savedPixc;
}

/* 0x43CC0
   Object types 57-66 and 304 init: power-ups. Kind 3 (type 60) is in no level and does nothing when eaten */
void PowerUpInit(PowerUp *obj, int bRemoved)
{
    if ((obj->pup_moveFlags & (PMF_SPINS | PMF_BOUNCES)) != 0) {
        obj->gob_yAccl = iPowerUpGravity;
        obj->gob_maxyVel = iPowerUpMaxFall;
    }
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    if (bPowerUpsFollowCamera != 0) {
        /* Stays at the same place of the screen */
        obj->pup_screenX = obj->gob_xpos - iCameraX;
        obj->pup_screenY = obj->gob_ypos - iCameraY;
    }
    /* Gex can say something about it */
    switch (obj->pup_kind) {
    case PU_INVINCIBILITY:
        SND_VoiceAddSituation(UTL_ReallyRandom32() % 2 == 0 ? VS_INVINCIBILITY_ANIM_OVER : VS_INVINCIBILITY);
        break;
    case PU_SPEED:
        SND_VoiceAddSituation(UTL_ReallyRandom32() % 2 == 0 ? VS_SPEED : VS_SPEED_ANIM);
        break;
    case PU_ICE_BREATH:
        SND_VoiceAddSituation(VS_ICE_BREATH);
        break;
    case PU_ELECTRIC_BREATH:
        SND_VoiceAddSituation(VS_ELECTRIC_BREATH);
        break;
    default:
        break;
    }
    if (iHealthPoints < nPawContainers) {
        SND_VoiceAddSituation(VS_POWER_UP_WHEN_HURT);
    }
}

/* 0x43E30
   Golden fly (type 311) */
void GoldenFlyInit(GoldenFly *obj, int bRemoved)
{
    obj->gob_currentFrameGroup = 1;
}

/* 0x43E48
   Golden fly: animation, and the time limit for flies in a row */
void GoldenFlyDoit(GoldenFly *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (uFlyComboTick != uTimer) {
            /* Only once per tick, not once per fly */
            uFlyComboTick = uTimer;
            if (iFlyComboTimer > 0) {
                iFlyComboTimer--;
                if (iFlyComboTimer == 0) {
                    /* Too slow: the row of flies starts again */
                    nFliesInARow = 0;
                }
            }
        }
        if (obj->gfl_bEaten != 0) {
            if (obj->gob_currentFrameIndex == 11) {
                GOB_RemoveAnyObject((GXObject *)obj);
            }
            else {
                obj->gob_currentFrameIndex++;
            }
        }
        else {
            obj->gfl_frameTicks--;
            if (obj->gfl_frameTicks < 0) {
                obj->gfl_frameTicks = 2;
                obj->gob_currentFrameIndex++;
            }
        }
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x43FC8
   Normal draw */
void GoldenFlyDraw(GoldenFly *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x43FEC
   Collectable fly (type 311): counts it; voice lines for 10 and 20 in a row */
void CollectFlyClid(GoldenFly *obj, CollideInfo *clid)
{
    if (clid->cld_small != 0 && obj->gfl_bEaten == 0) {
        GOB_MakeSoundDefault((GXObject *)obj, SFX_FLY);
        nBonusScore++;
        iFlies++;
        nFliesInARow++;
        iFlyComboTimer = 20;
        obj->gfl_bEaten = 1;
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = 0;
        obj->gob_flags |= OB_NO_RESPAWN;
        if (nFliesInARow >= 20) {
            SND_VoicePlay(VS_20_FLIES);
        }
        if (nFliesInARow >= 10) {
            SND_VoicePlay(VS_10_FLIES);
            return;
        }
        SND_VoicePlay(VS_FLY);
        SND_VoicePlay(VS_FLY_2);
    }
}
