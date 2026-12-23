#include "gex.h"

/* 0x4356E0
   Power-up collision: touched without the tongue it pops and gives one health point */
void PowerUpClid(PowerUp *obj, CollideInfo *pClid)
{
    E_OBJTYPE savedType;
    int value;

    if (pClid->cld_small != 0) {
        if (obj->gob_state == 0 && HIT_AREA_TYPE(obj->gob_phaClidWith) == HA_ATTACK) {
            obj->gob_state = 1;
            value = aiPowerUpColour[obj->pup_kind];
            obj->gob_currentFrameIndex = 0;
            obj->gob_currentFrameGroup = value + 11;
            obj->pup_frameClock = 0;
            GOB_MakeSoundDefault((GXObject *)obj, SFX_POWER_UP_POPS);
            savedType = obj->gob_type;
            obj->gob_type = OBT_PU_HEALTH;
            /* Touched, not eaten: counts as type 304 (one health point) */
            PlayerEatObject((GXObject *)obj);
            obj->gob_type = savedType;
        }
    }
}

/* 0x435760
   Power-up doit */
void PowerUpDoit(PowerUp *obj)
{
    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        GOB_ResetPlatformHit((GXObject *)obj);
        return;
    }
    if (obj->gob_state == 0) {
        /* Unused switch: every power-up pops at once */
        if (bPopAllPowerUps != 0) {
            obj->gob_state = 1;
            obj->gob_currentFrameGroup = aiPowerUpColour[obj->pup_kind] + 11;
            obj->gob_currentFrameIndex = 0;
            obj->pup_frameClock = 0;
            return;
        }
        /* Unused switch: power-ups stay fixed on the screen */
        if (bPowerUpsFollowCamera != 0) {
            obj->gob_xpos = obj->pup_screenX + iCameraX;
            obj->gob_ypos = obj->pup_screenY + iCameraY;
        }
        GOB_PlayVoiceIfGexSeesMe((GXObject *)obj, 69);
        obj->gob_objectLoadData = pPlayerObjectLoadData;
        obj->pup_frameClock += iPowerUpShellSpeed;
        if (obj->pup_frameClock > FIXED(1)) {
            obj->pup_frameClock -= FIXED(1);
            obj->pup_shellStep++;
        }
        if ((obj->pup_moveFlags & 2) != 0) {
            /* Falls and bounces */
            GOB_MoveX((GXObject *)obj);
            GOB_MoveY((GXObject *)obj);
            if (GOB_CheckLanding((GXObject *)obj, iPowerUpFeetOffset) != 0) {
                obj->gob_yVel = min(iPowerUpBounce - obj->gob_yVel, iPowerUpMinBounce);
                GOB_GlueToContour(pLevData, (GXObject *)obj);
                obj->gob_ypos -= iPowerUpFeetOffset;
            }
        }
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = obj->pup_kind;
    }
    else if (obj->gob_state == 1) {
        /* Pops: 5 frames */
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

/* 0x435980
   Power-up draw */
void PowerUpDraw(PowerUp *obj)
{
    uint angle;

    if (obj->gob_state == 0) {
        PowerUpDrawShell(obj);
        obj->gob_currentFrameIndex = obj->pup_kind;
        obj->gob_currentFrameGroup = 0;
        if ((obj->pup_moveFlags & 1) == 0) {
            GOB_DisplayObject((GXObject *)obj);
            return;
        }
        angle = obj->pup_spinAngle + iPowerUpSpin;
        obj->pup_spinAngle = angle;
        angle &= 0xff0000;
        obj->pup_spinAngle = angle;
        obj->gob_angle = angle;
        GOB_DisplayObjectScaleAndRotate((GXObject *)obj);
        obj->gob_angle = 0;
        return;
    }
    if (obj->gob_state == 1) {
        GOB_DisplayObject((GXObject *)obj);
    }
}

/* 0x435A10
   Draws the coloured part around a power-up icon */
void PowerUpDrawShell(PowerUp *obj)
{
    uint phase;
    int colour;
    uint pixcA;
    uint pixcB;
    uint savedPixc;

    savedPixc = obj->gob_pixc;
    obj->gob_pixc = uPowerUpShellPixc;
    colour = aiPowerUpColour[obj->pup_kind];
    obj->gob_currentFrameIndex = 2;
    obj->gob_currentFrameGroup = colour + 1;
    GOB_DisplayObject((GXObject *)obj);
    pixcB = uPowerUpGlowPixcB;
    pixcA = uPowerUpGlowPixcA;
    phase = obj->pup_shellStep & 3;
    if (phase == 1) {
        obj->gob_currentFrameIndex = 0;
        obj->gob_pixc = pixcA;
        GOB_DisplayObject((GXObject *)obj);
        obj->gob_pixc = savedPixc;
        return;
    }
    if (phase == 2) {
        obj->gob_currentFrameIndex = 1;
        obj->gob_pixc = pixcB;
        GOB_DisplayObject((GXObject *)obj);
    }
    else if (phase == 3) {
        obj->gob_currentFrameIndex = 0;
        obj->gob_pixc = pixcA;
        GOB_DisplayObject((GXObject *)obj);
        obj->gob_pixc = savedPixc;
        return;
    }
    obj->gob_pixc = savedPixc;
}

/* 0x435AB0
   Object types 57-66 and 304 init: power-ups, pup_kind = kind. Kind 3 (type 60) is in no level and does
   nothing when eaten */
void PowerUpInit(PowerUp *obj)
{
    uint r;
    int vsit;

    /* This one falls */
    if ((obj->pup_moveFlags & 3) != 0) {
        obj->gob_yAccl = iPowerUpGravity;
        obj->gob_maxyVel = iPowerUpMaxFall;
    }
    obj->gob_objectLoadData = pPlayerObjectLoadData;
    if (bPowerUpsFollowCamera != 0) {
        /* Stays at the same place of the screen */
        obj->pup_screenX = obj->gob_xpos - iCameraX;
        obj->pup_screenY = obj->gob_ypos - iCameraY;
    }
    switch (obj->pup_kind) {
    case PU_INVINCIBILITY:
        r = UTL_ReallyRandom32();
        if ((r & 1) == 0) {
            vsit = VS_INVINCIBILITY_ANIM_OVER;
        }
        else {
            vsit = VS_INVINCIBILITY;
        }
        break;
    case PU_SPEED:
        r = UTL_ReallyRandom32();
        if ((r & 1) == 0) {
            vsit = VS_SPEED;
        }
        else {
            vsit = VS_SPEED_ANIM;
        }
        break;
    default:
        if (iHealthPoints < nPawContainers) {
            /* Another line when he is hurt */
            SND_VoiceAddSituation(VS_POWER_UP_WHEN_HURT);
        }
        return;
    case PU_ICE_BREATH:
        vsit = VS_ICE_BREATH;
        break;
    case PU_ELECTRIC_BREATH:
        vsit = VS_ELECTRIC_BREATH;
    }
    /* Gex can say something about it */
    SND_VoiceAddSituation(vsit);
    if (iHealthPoints < nPawContainers) {
        /* Another line when he is hurt */
        SND_VoiceAddSituation(VS_POWER_UP_WHEN_HURT);
    }
}

/* 0x435B90
   Golden fly (type 311) */
void GoldenFlyInit(GoldenFly *obj, int bRemoved)
{
    obj->gob_currentFrameGroup = 1;
}

/* 0x435BA0
   Golden fly: animation, and the time limit for flies in a row */
void GoldenFlyDoit(GoldenFly *obj)
{
    int value;

    GOB_SaveOldState((GXObject *)obj);
    if (OBI_CheckRemoveObject((GXObject *)obj) == 0) {
        if (uFlyComboTick != uTimer) {
            /* Only once per tick, not once per fly */
            uFlyComboTick = uTimer;
            if (iFlyComboTimer > 0 && (iFlyComboTimer--, iFlyComboTimer == 0)) {
                /* Too slow: the row of flies starts again */
                nFliesInARow = 0;
            }
        }
        if (obj->gfl_bEaten == 0) {
            obj->gfl_frameTicks--;
            if (obj->gfl_frameTicks >= 0) {
                GOB_ResetPlatformHit((GXObject *)obj);
                return;
            }
            obj->gfl_frameTicks = 2;
            value = obj->gob_currentFrameIndex;
        }
        else {
            value = obj->gob_currentFrameIndex;
            /* End of the picture row for eaten flies */
            if (value == 11) {
                GOB_RemoveAnyObject((GXObject *)obj);
                GOB_ResetPlatformHit((GXObject *)obj);
                return;
            }
        }
        obj->gob_currentFrameIndex = value + 1;
    }
    GOB_ResetPlatformHit((GXObject *)obj);
}

/* 0x435CB0
   Normal draw */
void GoldenFlyDraw(GoldenFly *obj)
{
    GOB_DisplayObject((GXObject *)obj);
}

/* 0x435CC0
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
        if (nFliesInARow > 19) {
            SND_VoicePlay(VS_20_FLIES);
        }
        if (nFliesInARow > 9) {
            SND_VoicePlay(VS_10_FLIES);
            return;
        }
        SND_VoicePlay(VS_FLY);
        SND_VoicePlay(VS_FLY_2);
    }
}
