#include "gex.h"

/* 0x4356E0
   Power-up collision: touched without the tongue it pops and gives one health point */
void PowerUpClid(PowerUp *obj, CollideInfo *pClid)
{
    E_OBJTYPE savedType;
    int value;

    if (pClid->cld_small != 0) {
        if (obj->gob_state == 0 && (obj->gob_phaClidWith->gxha_left & 0xffff) == 1) {
            obj->gob_state = 1;
            value = aiPowerUpColour[obj->pup_kind];
            obj->gob_currentFrameIndex = 0;
            obj->gob_currentFrameGroup = value + 11;
            obj->pup_frameClock = 0;
            GOB_MakeSoundDefault((GXObject *)obj, 144);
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
    E_OB2 flags2;
    int value;
    E_POWERUP EVar1;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
    if (OBI_CheckRemoveObject((GXObject *)obj) != 0) {
        /* nothing */
    }
    else {
        if (obj->gob_state == 0) {
            /* Unused switch: every power-up pops at once */
            if (bPopAllPowerUps != 0) {
                obj->gob_state = 1;
                value = aiPowerUpColour[obj->pup_kind];
                obj->gob_currentFrameIndex = 0;
                obj->pup_frameClock = 0;
                obj->gob_currentFrameGroup = value + 11;
                return;
            }
            /* Unused switch: power-ups stay fixed on the screen */
            if (bPowerUpsFollowCamera != 0) {
                obj->gob_xpos = obj->pup_screenX + iCameraX;
                obj->gob_ypos = obj->pup_screenY + iCameraY;
            }
            GOB_PlayVoiceIfGexSeesMe((GXObject *)obj, 69);
            obj->gob_objectLoadData = pPlayerObjectLoadData;
            value = obj->pup_frameClock + iPowerUpShellSpeed;
            obj->pup_frameClock = value;
            if (value > 0x10000) {
                obj->pup_frameClock = value - 0x10000;
                obj->pup_shellStep++;
            }
            if ((obj->pup_moveFlags & 2) != 0) {
                GOB_MoveX((GXObject *)obj);
                GOB_MoveY((GXObject *)obj);
                if (GOB_CheckLanding((GXObject *)obj, iPowerUpFeetOffset) != 0) {
                    value = iPowerUpBounce - obj->gob_yVel;
                    if (iPowerUpMinBounce <= value) {
                        value = iPowerUpMinBounce;
                    }
                    obj->gob_yVel = value;
                    GOB_GlueToContour(pLevData, (GXObject *)obj);
                    obj->gob_ypos -= iPowerUpFeetOffset;
                }
            }
            obj->gob_currentFrameGroup = 0;
            EVar1 = obj->pup_kind;
        }
        else {
            if (obj->gob_state != 1) {
                if (obj->gob_platHitType == -1) {
                    obj->gob_platform = NULL;
                }
                obj->gob_platHitType = -1;
                return;
            }
            value = obj->pup_frameClock + iPowerUpPopSpeed;
            obj->pup_frameClock = value;
            if (value <= 0x10000) {
                if (obj->gob_platHitType == -1) {
                    obj->gob_platform = NULL;
                }
                obj->gob_platHitType = -1;
                return;
            }
            obj->pup_frameClock = value - 0x10000;
            if (obj->gob_currentFrameIndex == 4) {
                GOB_RemoveAnyObject((GXObject *)obj);
                if (obj->gob_platHitType == -1) {
                    obj->gob_platform = NULL;
                }
                obj->gob_platHitType = -1;
                return;
            }
            EVar1 = obj->gob_currentFrameIndex + PU_INVINCIBILITY;
        }
        obj->gob_currentFrameIndex = EVar1;
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
            vsit = 92;
        }
        else {
            vsit = 75;
        }
        break;
    case PU_SPEED:
        r = UTL_ReallyRandom32();
        if ((r & 1) == 0) {
            vsit = 76;
        }
        else {
            vsit = 93;
        }
        break;
    default:
        if (iHealthPoints < nPawContainers) {
            /* Another line when he is hurt */
            SND_VoiceAddSituation(69);
        }
        return;
    case PU_ICE_BREATH:
        vsit = 78;
        break;
    case PU_ELECTRIC_BREATH:
        vsit = 82;
    }
    /* Gex can say something about it */
    SND_VoiceAddSituation(vsit);
    if (iHealthPoints < nPawContainers) {
        /* Another line when he is hurt */
        SND_VoiceAddSituation(69);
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
    E_OB2 flags2;
    int value;

    obj->gob_xold = obj->gob_xpos;
    obj->gob_yold = obj->gob_ypos;
    obj->gob_oldFlags = obj->gob_flags;
    obj->gob_oldGroup = obj->gob_currentFrameGroup;
    obj->gob_oldIndex = obj->gob_currentFrameIndex;
    obj->gob_leftEdge = 0;
    flags2 = obj->gob_flags2;
    obj->gob_rightEdge = 0;
    obj->gob_topEdge = 0;
    obj->gob_bottomEdge = 0;
    flags2 ^= ((flags2 * 2) ^ flags2) & OB2_WAS_IN_WATER;
    obj->gob_flags2 = flags2;
    obj->gob_flags2 = flags2 & ~OB2_IN_WATER;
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
                if (obj->gob_platHitType == -1) {
                    obj->gob_platform = NULL;
                }
                obj->gob_platHitType = -1;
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
                if (obj->gob_platHitType == -1) {
                    obj->gob_platform = NULL;
                }
                obj->gob_platHitType = -1;
                return;
            }
        }
        obj->gob_currentFrameIndex = value + 1;
    }
    if (obj->gob_platHitType == -1) {
        obj->gob_platform = NULL;
    }
    obj->gob_platHitType = -1;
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
        GOB_MakeSoundDefault((GXObject *)obj, 227);
        nBonusScore++;
        iFlies++;
        nFliesInARow++;
        iFlyComboTimer = 20;
        obj->gfl_bEaten = 1;
        obj->gob_currentFrameGroup = 0;
        obj->gob_currentFrameIndex = 0;
        obj->gob_flags |= OB_NO_RESPAWN;
        if (nFliesInARow > 19) {
            SND_VoicePlay(84);
        }
        if (nFliesInARow > 9) {
            SND_VoicePlay(65);
            return;
        }
        SND_VoicePlay(80);
        SND_VoicePlay(18);
    }
}
