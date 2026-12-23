#ifndef GEX_GLOBALS_H
#define GEX_GLOBALS_H

#include "gex_types.h"
#include "gex_functions.h"

extern ClipRect clipRect; /* 0x450008: Drawing area in VRAM: x from/to, y from/to, width, height */
extern IDirectDraw *pDirectDraw; /* 0x451030 */
extern int iDisplayModeCode; /* 0x451038 */
extern int iScreenMode; /* 0x45103C */
extern int bChangingScreenMode; /* 0x451040 */
extern int anSfxSize[281]; /* 0x451048 */
extern int nSoundE7Skipped; /* 0x4514AC */
extern int nSound7ASkipped; /* 0x4514B0 */
extern int bInSetAppActive; /* 0x4514B4 */
extern char szSoundErrorTitle[4]; /* 0x45152C */
extern MusicTrack aMusicTracks[39]; /* 0x451530 */
extern char szPercentOne[4]; /* 0x451760 */
extern char szEmpty[4]; /* 0x451778 */
extern char szHtmExtension[8]; /* 0x45177C */
extern HWND hAviWindow; /* 0x451794 */
extern int bAviPlaying; /* 0x451798 */
extern int nFpsTicks; /* 0x4517E0 */
extern uint uVblankCount; /* 0x4517E4 */
extern uint uNextFrameTime; /* 0x4517E8 */
extern ushort aPausedImage[3726]; /* 0x4517F0 */
extern ushort aBannerImage[3360]; /* 0x453510 */
extern char szFormatFps[4]; /* 0x454F50 */
extern char szFpsText[12]; /* 0x454FA8 */
extern int nFpsTextLen; /* 0x454FB4 */
extern int bVramWndFrozen; /* 0x454FB8 */
extern int bAppActive; /* 0x454FBC */
extern int bInputActive; /* 0x454FC0 */
extern int bJoystickPresent; /* 0x454FC4 */
extern E_ColorMode iVideoMode; /* 0x454FC8 */
extern char szLauncherCmdlineArg[24]; /* 0x454FD0 */
extern int bSavedScreenSaverOn; /* 0x454FE8 */
extern char szSavedLowPowerActive[4]; /* 0x454FEC */
extern char szSavedPowerOffActive[4]; /* 0x454FF0 */
extern uint nPowerSettingSize; /* 0x454FFC */
extern int bOptionSfx; /* 0x455000 */
extern int bOptionVoice; /* 0x455004 */
extern int bOptionMusic; /* 0x455008 */
extern int nOptionSfxVolume; /* 0x45500C */
extern int nOptionVoiceVolume; /* 0x455010 */
extern int nOptionMusicVolume; /* 0x455014 */
extern int iJoystickId; /* 0x455018 */
extern int bStartFullScreen; /* 0x45501C */
extern LOGPALETTE256 logicalPalette; /* 0x455070 */
extern HPALETTE hPalette; /* 0x455474 */
extern HPALETTE hOldPalette; /* 0x455478 */
extern HANDLE hDisplayMemoryMapping; /* 0x45547C */
extern KeyBinding aKeyBindings[8]; /* 0x455480 */
extern KeyBinding aJoyBindings[4]; /* 0x455660 */
extern uint auBindableKeys[76]; /* 0x455750 */
extern CDIO_Directory *pRootDirectory; /* 0x455998 */
extern char szErrCDIOOutOfFHandles[26]; /* 0x45599C */
extern char szErrUnkFileHandle[44]; /* 0x4559B8 */
extern char szIdleFilePath[15]; /* 0x4559F4 */
extern char szErrAllocsOutOfBounds[31]; /* 0x455A34 */
extern char szErrMemFree[40]; /* 0x455A54 */
extern E_CHEAT u8CheatToActivate; /* 0x455B38 */
extern char *apszCheatWords[11]; /* 0x455B40 */
extern int iObiIntroDistance; /* 0x455B70 */
extern int iObiRemoveDistance; /* 0x455B74 */
extern CDIO_Directory *pWorldDirectory; /* 0x455B78 */
extern CDIO_Directory *pLevelDirectory; /* 0x455B7C */
extern M1Level *pLevelBuffer; /* 0x455B80 */
extern M1Level *pLevel; /* 0x455B84 */
extern int bUnusedBossState4; /* 0x455B88: Set when a boss runs state 4, never read */
extern int iAutoscrollSpeedX; /* 0x455B8C: Moves the camera sideways by itself; 0 = off, 0x7fffffff = camera stands still in x */
extern int iAutoscrollSpeedY; /* 0x455B90: Moves the camera up or down by itself; 0 = off, 0x7fffffff = camera stands still in y */
extern int iCamMaxXSpeed; /* 0x455B94 */
extern int iCamMaxYSpeed; /* 0x455B98 */
extern int aCamWindowXLeftDefault[2]; /* 0x455B9C */
extern int aCamWindowXRightDefault[2]; /* 0x455BA4 */
extern int aCamWindowYDefault[2]; /* 0x455BAC */
extern int aCamWindowX[2]; /* 0x455BB4 */
extern int aCamWindowY[2]; /* 0x455BBC */
extern int aCamWindowXMovingLeft[2]; /* 0x455BC4 */
extern int aCamWindowXMovingRight[2]; /* 0x455BCC */
extern int aCamWindowYMovingUp[2]; /* 0x455BD4 */
extern int aCamWindowYMovingDown[2]; /* 0x455BDC */
extern int bPortalEffect; /* 0x455BE4 */
extern int iPortalXScale; /* 0x455BE8 */
extern int iPortalYScale; /* 0x455BEC */
extern int iPortalUnused; /* 0x455BF0 */
extern int iPortalScreenX; /* 0x455BF4 */
extern int iPortalScreenY; /* 0x455BF8 */
extern int iPortalOffsetX; /* 0x455BFC */
extern int iPortalOffsetY; /* 0x455C00 */
extern int iMsgBoxStyle; /* 0x455C04 */
extern int bSfxEnabled; /* 0x455C08 */
extern int bVoiceEnabled; /* 0x455C0C */
extern int bMusicEnabled; /* 0x455C10 */
extern int bLevelSelectMode; /* 0x455C1C */
extern int nFixedLivesCnt; /* 0x455C24 */
extern int bInvincibilityCheatEnabled; /* 0x455C28 */
extern int iDemoIndex; /* 0x455C34 */
extern int iUnusedMusicVolume; /* 0x455C38: 160, passed to the empty SND_MusicStarted. Meaning guessed */
extern E_GAMEMODE iGameMode; /* 0x455C3C */
extern E_LEVEL iLoadedLevel; /* 0x455C40 */
extern int bLoadScenesEnabled; /* 0x455C44 */
extern int bPauseAllowed; /* 0x455C48 */
extern int iFreezeTime; /* 0x455C4C */
extern int iDebugLevel; /* 0x455C54 */
extern int nMaxCels; /* 0x455C58 */
extern int nMaxCelsLimit; /* 0x455C5C */
extern byte abLevelSequence[71]; /* 0x455C68 */
extern int nBlockMemSize; /* 0x455EF0 */
extern int nBlockMemSizeA; /* 0x455EF4 */
extern int bPlayerAutoWalk; /* 0x456018 */
extern int iQueuedMusicTrack; /* 0x45601C */
extern int bMusicTestPlaying; /* 0x456020 */
extern uint uMenuTextColorPhase; /* 0x456034 */
extern MusicTestEntry aMusicTest[20]; /* 0x456038 */
extern char *apszOffOn[2]; /* 0x4560E0 */
extern OptionsButton aOptionsButtons[8]; /* 0x4560F0 */
extern OptionsGexAnim aOptionsGexAnims[6]; /* 0x456160 */
extern byte abSavedPadMap[8]; /* 0x4561C0 */
extern uint auTextFlashPixc[11]; /* 0x4561C8: Fading in of menu text, one step every 4 frames */
extern int iTallyStepSpeed; /* 0x4561F4: 0x1999 = one step every 10 ticks */
extern int iTallyTopOffset; /* 0x4561F8 */
extern int iTallyRemoteX; /* 0x4561FC: Remotes on the tally screen */
extern int iTallyRemoteY; /* 0x456200 */
extern int iTallyRemoteStep; /* 0x456204 */
extern int iTallyGexY; /* 0x456208 */
extern uint uMsgBoxRgb555; /* 0x456220: Colour of message boxes (was named ColorMode) */
extern uint uMsgBoxPixc; /* 0x456224: Blend setting of message boxes, bit 0x80 = half transparent */
extern int nMsgBoxGrowTicks; /* 0x456228 */
extern char szPadL2[3]; /* 0x45622C */
extern char szPadR2[3]; /* 0x456230 */
extern char szPadSquare[2]; /* 0x456234 */
extern char szPadL1[3]; /* 0x456238 */
extern char szPadR1[3]; /* 0x45623C */
extern char szPadCross[2]; /* 0x456240 */
extern char szPadCircle[2]; /* 0x456244 */
extern char szPadTriangle[2]; /* 0x456248 */
extern char szFormatInt[3]; /* 0x4562A8 */
extern byte bTitleMenuShown; /* 0x456334 */
extern char bWrongPassword; /* 0x456338 */
extern char bPassScreenDrawn; /* 0x45633C */
extern int aiDemoLevel[3]; /* 0x456340 */
extern uint auInvincibilityPixc[68]; /* 0x456888: Transparency of the invincibility swirl, 8 ticks per entry, 0 = end: 66 x 8 ticks = 17.6 seconds */
extern uint auGhostPixc[8]; /* 0x456998: Transparency of the ghosts of the speed power-up, last one = newest */
extern ushort apBreathColours_0[34]; /* 0x4569B8 */
extern ushort apBreathColours_1[56]; /* 0x456A00 */
extern ushort apBreathColours_2[34]; /* 0x456A70 */
extern ushort apBreathColours_3[7]; /* 0x456AB8 */
extern ushort *apBreathColours[4]; /* 0x456AC8: Colours of Gex while a breath is ready, by iBreathElement: 0 fire, 1 electric, 2 ice, 3 fourth breath (type 177). First 2 values = palette header, then one 15-bit colour per tick, 0xffff = start again */
extern E_LEVEL iExitDestLevel; /* 0x456AD8 */
extern int iDoorIdx; /* 0x456ADC */
extern int iStartDoorType; /* 0x456AE0 */
extern int iExitRequest; /* 0x456AE4 */
extern int iExitType; /* 0x456AE8 */
extern int iArrivalDoor; /* 0x456AEC */
extern E_LEVEL iScriptExitLevel; /* 0x456AF0 */
extern int iScriptExitDoor; /* 0x456AF4 */
extern int iScriptExitType; /* 0x456AF8 */
extern int nPawContainers; /* 0x456AFC */
extern int nLives; /* 0x456B00 */
extern int bResetPlayerScale; /* 0x456B04 */
extern int aiPlayerStateCamXSpeed[90]; /* 0x456B08 */
extern int aiPlayerStateCamYSpeed[90]; /* 0x456C70 */
extern int aiPlayerStateCamXOffset[90]; /* 0x456DD8 */
extern int aiPlayerStateYOffset[90]; /* 0x456F40 */
extern int aiPlayerStateHurtGroup[90]; /* 0x4570A8: Animation drawn for each player state in the last 9 ticks of the short stop after a hit (60 standing, 61 running or in the air, 63 ducking, 70 background wall, 84 side wall) */
extern E_PSF auPlayerStateFlags[90]; /* 0x457210 */
extern PlayerFunc *apfnPlayerStateBegin[90]; /* 0x457378 */
extern PlayerFunc *apfnPlayerStateDoit[90]; /* 0x4574E0 */
extern char *apszPlayerState[90]; /* 0x457648 */
extern LevelInfo aLevelInfo[144]; /* 0x4577B0 */
extern byte abPadDirection[16]; /* 0x457C38 */
extern ReadBitsFunc *apfnReadBits[6]; /* 0x457C48: By controller type */
extern int aiDigitalAxis[3]; /* 0x457C60: -127, 0, 127; read from the middle */
extern ReadAxisFunc *apfnReadAxis[6]; /* 0x457C70: By controller type */
extern uint auPadBits[16]; /* 0x457C88: Bit of each button in the order of abPadMap, -1 = end */
extern int iCamYState; /* 0x457E80 */
extern int iCamXSpeedIndex; /* 0x457E84 */
extern int iCamPlayerDyIndex; /* 0x457E88 */
extern int iCamPlayerDxIndex; /* 0x457E8C */
extern uint auCamSideWindowFlags[16]; /* 0x457E98 */
extern int bCamResetMovingWindows; /* 0x457ED8 */
extern int nGhostInterval; /* 0x457EE0 */
extern int aSidePlatCornerIn[16]; /* 0x457EE8 */
extern int aSidePlatCornerOut[16]; /* 0x457F28 */
extern XYPair aSideSnapIn[16]; /* 0x457F68 */
extern XYPair aSideSnapOut[16]; /* 0x457FE8 */
extern int aSideUTurnOrient[16]; /* 0x458068 */
extern int aSideIn45Steps[8][5]; /* 0x4580A8 */
extern XYPair aSideIn45Rows[16]; /* 0x458148 */
extern int aSideIn45Orient[16]; /* 0x4581C8 */
extern int aSideOut45Steps[8][5]; /* 0x458208 */
extern XYPair aSideOut45Rows[16]; /* 0x4582A8 */
extern int aSideOut45Orient[16]; /* 0x458328 */
extern XYPair aSideIn90Snap[16]; /* 0x458368 */
extern int aSideIn90Steps[8][5]; /* 0x4583E8 */
extern XYPair aSideIn90Rows[16]; /* 0x458488 */
extern int aSideIn90Orient[16]; /* 0x458508 */
extern int aSideOut90Steps[8][5]; /* 0x458548 */
extern XYPair aSideOut90Rows[16]; /* 0x4585E8 */
extern int aSideOut90Orient[16]; /* 0x458668 */
extern int aSideGetupX[6]; /* 0x4586A8 */
extern int aSideGetupY[6]; /* 0x4586C0 */
extern XYPair aSideStepDir[16]; /* 0x4586D8 */
extern int aSideWallDir[16]; /* 0x458758 */
extern FaceNudge aFaceSpinNudge[4]; /* 0x458798 */
extern SideJumpDef aSideJump[16]; /* 0x4587D8 */
extern int aRezPortalScale[14]; /* 0x458898 */
extern byte abRemoteBit[8]; /* 0x4588D0 */
extern int aRezInPortalScale[13]; /* 0x4588D8 */
extern TubeMove aTubeMove[4]; /* 0x458910 */
extern int aiRandomVoiceSituation[7]; /* 0x458960 */
extern SwirlFit aSwirlFit[5]; /* 0x458980: Size and place of the invincibility swirl for each group of player states (auPlayerStateFlags >> 28) */
extern PowerUpAnimStep aPowerUpAnim[18]; /* 0x4589D0: Activation sphere, one entry per tick: frame and size (16.16). Bit 0 of the size (entry 8, largest) = switch the power-up on. Frame -1 = end */
extern HsvShift aPowerUpSphereColour[10]; /* 0x458A60: Colour change of the activation sphere for power-ups 0-9 */
extern int aiCircleOffsets[33]; /* 0x458AD8: 16 x,y pairs, one pixel round a circle; 0x80000000 = end */
extern uint uSphereBackPixc; /* 0x458B5C */
extern uint auFlashPixc[4]; /* 0x458B60: Blink after a hit: normal for 2 ticks, changed for 2 ticks */
extern int bGhostsKeepPose; /* 0x458B70: 1 = the ghosts of the speed power-up show the old animation frames, 0 = the current one */
extern uint uSphereFrontPixc; /* 0x458B74 */
extern int nBubbleSpeedMin; /* 0x458B78 */
extern int nBubbleSpeedRange; /* 0x458B7C */
extern int nBubbleSpeedMinFast; /* 0x458B80 */
extern int nBubbleSpeedRangeFast; /* 0x458B84 */
extern int iBubbleFrame; /* 0x458B88 */
extern uint uBubblePixc; /* 0x458B8C */
extern int bScriptNoCrawl; /* 0x458C78 */
extern int iScriptVar1; /* 0x458C7C: Free variable for scripts, 0 at the level start. Script global 31. 1 = a remote was taken (RemoteClid); also used by the zoom boss, the turtle and the Flatulator (16 = turn the slime) */
extern int iScriptVar2; /* 0x458C80: Free variable for scripts, 0 at the level start. Script global 35. The loading screens and bosses use it as a phase */
extern int iScriptVar3; /* 0x458C84: Free variable for scripts, 0 at the level start. Script global 36. Flatulator: 1 = cut the anvil rope */
extern int iScriptVar4; /* 0x458C88: Free variable for scripts, 0 at the level start. Script global 58. 1 = Gex swallowed something that is no power-up (PlayerSwallowEatenObject); phase of the drinking Flatulator */
extern uint uRemotePieces; /* 0x458C8C: Bonus stages won, one bit per world (1, 2, 4, 8, 16); saved in the password. All 5 = Planet X remote (MapPlayerInit). Script global 84, GLBL_REMOTEBITS in the script messages */
extern ObjectFunc *apfnScriptDoits[4]; /* 0x458C90: Choices of the script function SetDoitRoutine */
extern ObjectClidFunc *apfnScriptClids[4]; /* 0x458CA0: Choices of SetClidRoutine: 0 script object, 1 power-up, 2 platform, 3 platform with script events */
extern ObjectFunc *apfnScriptDraws[4]; /* 0x458CB0: Choices of SetDrawRoutine: 0 script object, 1 with parent offset, 2 burning */
extern ObjectFunc *apfnScriptClidChecks[4]; /* 0x458CC0: Choices of SetCLIDCheckRoutine: 0 normal, 1 angle, 2 funky angle */
extern ScriptFunc *apfnScriptFuncs[86]; /* 0x458CD0: Script functions, called by the command SOP_FUNC <16-bit number>. Numbers: enum E_SFUNC. Each gets the script position after the number, reads its arguments and returns the new position. */
extern ObjectListFunc *pfnObjectUpdate; /* 0x458ED4 */
extern ObjectListFunc *pfnObjectDraw; /* 0x458ED8 */
extern int iMinLandingDist; /* 0x458EDC */
extern int nRemoteFrameTicks; /* 0x459048 */
extern int nVideoTapeFrameTicks; /* 0x45904C */
extern int nRemoteSparkTicks; /* 0x459050 */
extern int nRemoteSparkSpread; /* 0x459054 */
extern int iRemoteSparkXVel; /* 0x459058 */
extern int iRemoteSparkYVel; /* 0x45905C */
extern int aiCameraFlashScales[7]; /* 0x459060 */
extern int nCameraDoorFrameTicks; /* 0x45907C */
extern byte abRemoteKindBit[3]; /* 0x459080 */
extern IntPoint aBreakCornerOffset[12]; /* 0x459118 */
extern int aiBreakPieceXVel[9]; /* 0x459178 */
extern int aiBreakPieceYVel[9]; /* 0x4591A0 */
extern int iBreakPieceYAccl; /* 0x4591C4 */
extern int iBreakPieceWork0; /* 0x4591C8 */
extern int nBumperFlashFrames; /* 0x4592B0 */
extern IntPoint aBumperTileOffset[16]; /* 0x4592B8 */
extern int aiBumperSwapCount[24]; /* 0x459338 */
extern IntPoint aBumperOtherHalf[3]; /* 0x459398 */
extern GXObject *pHudObject; /* 0x4593B8: Old name: pPauseTrailObject */
extern int iBonusCountdownClock; /* 0x4593BC */
extern int nBonusScore; /* 0x4593C0: Bonus stage: things collected or hit so far. Script global 66 */
extern int iBonusState; /* 0x4593C4: Bonus stage: 0 none, 1 intro, 2 running, 3 time up, 4 won/over. Script global 67 */
extern int nBonusGoal; /* 0x4593C8: Bonus stage: number needed. Script global 68 */
extern uint auBreathIconPixc[17]; /* 0x4593D0: Blinking of the breath icon in the HUD, 0 = start again */
extern GXObject *pGobToDrawPrint; /* 0x459414 */
extern uint auScorePopupPixc[23]; /* 0x459418: Fading of the score popup, one step every 2 ticks, 0 = end */
extern char szFormatNumber[4]; /* 0x45948C */
extern E_POWERUP iPowerUp; /* 0x459498 */
extern E_POWERUP aiStoredPowerUp[3]; /* 0x4594A0: Old name: aiStoredBreath */
extern int iPawTrailStep; /* 0x4594AC: Old name: iPauseTrailStep */
extern int iPawTrailSideOffset; /* 0x4594B0: Old name: iPauseTrailSideOffset */
extern int iPawTrailScale; /* 0x4594B4: Old name: iPauseTrailScale */
extern int nPawTrailStepFrames; /* 0x4594B8: Old name: nPauseTrailStepFrames */
extern uint auPawTrailPixc[9]; /* 0x4594C0: Old name: auPauseTrailPixc */
extern int bPauseScreenFirstFrame; /* 0x4594E4 */
extern int bPauseScreenExit; /* 0x4594E8 */
extern uint aCldClassMask[12]; /* 0x4594F8 */
extern char szErrOutOfCollisionObjects[26]; /* 0x4595E8 */
extern AsyncLoad *pDemoLoadCtx; /* 0x459640 */
extern int aiTallyMusicByWorld[10]; /* 0x459648 */
extern int aiGameOverMusicByWorld[10]; /* 0x459670 */
extern int aiDemoFile[4]; /* 0x459698 */
extern int aiBossTallyVoice[4]; /* 0x4596A8 */
extern int aiTallyVoiceByWorld[10]; /* 0x4596B8 */
extern int aiBossTallyIdleAnims[4]; /* 0x4596E0 */
extern int aiTallyIdleAnimsByWorld[9]; /* 0x4596F0 */
extern char szFmtLoadStatus[4]; /* 0x459824 */
extern int nVoiceCooldownReset; /* 0x4598B0 */
extern ushort apVoiceSituationClips_0[5]; /* 0x4598B8 */
extern ushort apVoiceSituationClips_1[5]; /* 0x4598C8 */
extern ushort apVoiceSituationClips_2[3]; /* 0x4598D8 */
extern ushort apVoiceSituationClips_3[5]; /* 0x4598E0 */
extern ushort apVoiceSituationClips_4[5]; /* 0x4598F0 */
extern ushort apVoiceSituationClips_5[5]; /* 0x459900 */
extern ushort apVoiceSituationClips_6[8]; /* 0x459910 */
extern ushort apVoiceSituationClips_7[3]; /* 0x459920 */
extern ushort apVoiceSituationClips_8[9]; /* 0x459928 */
extern ushort apVoiceSituationClips_9[8]; /* 0x459940 */
extern ushort apVoiceSituationClips_10[7]; /* 0x459950 */
extern ushort apVoiceSituationClips_11[6]; /* 0x459960 */
extern ushort apVoiceSituationClips_12[9]; /* 0x459970 */
extern ushort apVoiceSituationClips_13[1]; /* 0x459984 */
extern ushort apVoiceSituationClips_14[6]; /* 0x459988 */
extern ushort apVoiceSituationClips_15[8]; /* 0x459998 */
extern ushort apVoiceSituationClips_16[4]; /* 0x4599A8 */
extern ushort apVoiceSituationClips_17[1]; /* 0x4599B0 */
extern ushort apVoiceSituationClips_18[6]; /* 0x4599B8 */
extern ushort apVoiceSituationClips_19[10]; /* 0x4599C8 */
extern ushort apVoiceSituationClips_20[6]; /* 0x4599E0 */
extern ushort apVoiceSituationClips_21[9]; /* 0x4599F0 */
extern ushort apVoiceSituationClips_22[7]; /* 0x459A08 */
extern ushort apVoiceSituationClips_23[8]; /* 0x459A18 */
extern ushort apVoiceSituationClips_24[5]; /* 0x459A28 */
extern ushort apVoiceSituationClips_25[7]; /* 0x459A38 */
extern ushort apVoiceSituationClips_26[8]; /* 0x459A48 */
extern ushort apVoiceSituationClips_27[5]; /* 0x459A58 */
extern ushort apVoiceSituationClips_28[5]; /* 0x459A68 */
extern ushort apVoiceSituationClips_29[7]; /* 0x459A78 */
extern ushort apVoiceSituationClips_30[6]; /* 0x459A88 */
extern ushort apVoiceSituationClips_31[7]; /* 0x459A98 */
extern ushort apVoiceSituationClips_32[10]; /* 0x459AA8 */
extern ushort apVoiceSituationClips_33[8]; /* 0x459AC0 */
extern ushort apVoiceSituationClips_34[5]; /* 0x459AD0 */
extern ushort apVoiceSituationClips_35[9]; /* 0x459AE0 */
extern ushort apVoiceSituationClips_36[6]; /* 0x459AF8 */
extern ushort apVoiceSituationClips_37[3]; /* 0x459B08 */
extern ushort apVoiceSituationClips_84[4]; /* 0x459B10 */
extern ushort apVoiceSituationClips_38[8]; /* 0x459B18 */
extern ushort apVoiceSituationClips_39[9]; /* 0x459B28 */
extern ushort apVoiceSituationClips_40[7]; /* 0x459B40 */
extern ushort apVoiceSituationClips_41[6]; /* 0x459B50 */
extern ushort apVoiceSituationClips_42[6]; /* 0x459B60 */
extern ushort apVoiceSituationClips_43[7]; /* 0x459B70 */
extern ushort apVoiceSituationClips_44[4]; /* 0x459B80 */
extern ushort apVoiceSituationClips_85[3]; /* 0x459B88 */
extern ushort apVoiceSituationClips_45[5]; /* 0x459B90 */
extern ushort apVoiceSituationClips_46[6]; /* 0x459BA0 */
extern ushort apVoiceSituationClips_47[4]; /* 0x459BB0 */
extern ushort apVoiceSituationClips_48[7]; /* 0x459BB8 */
extern ushort apVoiceSituationClips_49[6]; /* 0x459BC8 */
extern ushort apVoiceSituationClips_50[7]; /* 0x459BD8 */
extern ushort apVoiceSituationClips_51[7]; /* 0x459BE8 */
extern ushort apVoiceSituationClips_52[7]; /* 0x459BF8 */
extern ushort apVoiceSituationClips_86[3]; /* 0x459C08 */
extern ushort apVoiceSituationClips_53[5]; /* 0x459C10 */
extern ushort apVoiceSituationClips_54[7]; /* 0x459C20 */
extern ushort apVoiceSituationClips_55[4]; /* 0x459C30 */
extern ushort apVoiceSituationClips_87[4]; /* 0x459C38 */
extern ushort apVoiceSituationClips_56[10]; /* 0x459C40 */
extern ushort apVoiceSituationClips_57[10]; /* 0x459C58 */
extern ushort apVoiceSituationClips_58[6]; /* 0x459C70 */
extern ushort apVoiceSituationClips_59[6]; /* 0x459C80 */
extern ushort apVoiceSituationClips_60[1]; /* 0x459C8C */
extern ushort apVoiceSituationClips_61[8]; /* 0x459C90 */
extern ushort apVoiceSituationClips_62[7]; /* 0x459CA0 */
extern ushort apVoiceSituationClips_63[5]; /* 0x459CB0 */
extern ushort apVoiceSituationClips_64[10]; /* 0x459CC0 */
extern ushort apVoiceSituationClips_65[9]; /* 0x459CD8 */
extern ushort apVoiceSituationClips_66[9]; /* 0x459CF0 */
extern ushort apVoiceSituationClips_88[3]; /* 0x459D08 */
extern ushort apVoiceSituationClips_89[2]; /* 0x459D10 */
extern ushort apVoiceSituationClips_67[8]; /* 0x459D18 */
extern ushort apVoiceSituationClips_68[6]; /* 0x459D28 */
extern ushort apVoiceSituationClips_69[8]; /* 0x459D38 */
extern ushort apVoiceSituationClips_70[5]; /* 0x459D48 */
extern ushort apVoiceSituationClips_71[5]; /* 0x459D58 */
extern ushort apVoiceSituationClips_72[6]; /* 0x459D68 */
extern ushort apVoiceSituationClips_73[7]; /* 0x459D78 */
extern ushort apVoiceSituationClips_90[5]; /* 0x459D88 */
extern ushort apVoiceSituationClips_74[9]; /* 0x459D98 */
extern ushort apVoiceSituationClips_91[7]; /* 0x459DB0 */
extern ushort apVoiceSituationClips_75[6]; /* 0x459DC0 */
extern ushort apVoiceSituationClips_76[6]; /* 0x459DD0 */
extern ushort apVoiceSituationClips_77[6]; /* 0x459DE0 */
extern ushort apVoiceSituationClips_78[7]; /* 0x459DF0 */
extern ushort apVoiceSituationClips_79[8]; /* 0x459E00 */
extern ushort apVoiceSituationClips_80[7]; /* 0x459E10 */
extern ushort apVoiceSituationClips_81[9]; /* 0x459E20 */
extern ushort apVoiceSituationClips_82[7]; /* 0x459E38 */
extern ushort apVoiceSituationClips_83[9]; /* 0x459E48 */
extern ushort apVoiceSituationClips_92[6]; /* 0x459E60 */
extern ushort apVoiceSituationClips_93[4]; /* 0x459E70 */
extern ushort apVoiceSituationClips_94[3]; /* 0x459E78 */
extern ushort apVoiceSituationClips_95[2]; /* 0x459E80 */
extern ushort apVoiceSituationClips_96[3]; /* 0x459E88 */
extern ushort apVoiceSituationClips_97[3]; /* 0x459E90 */
extern ushort apVoiceSituationClips_98[3]; /* 0x459E98 */
extern ushort apVoiceSituationClips_99[5]; /* 0x459EA0 */
extern ushort apVoiceSituationClips_100[3]; /* 0x459EB0 */
extern ushort apVoiceSituationClips_101[3]; /* 0x459EB8 */
extern ushort apVoiceSituationClips_102[3]; /* 0x459EC0 */
extern ushort apVoiceSituationClips_103[3]; /* 0x459EC8 */
extern ushort apVoiceSituationClips_104[6]; /* 0x459ED0 */
extern ushort apVoiceSituationClips_105[2]; /* 0x459EDC */
extern ushort apVoiceSituationClips_106[2]; /* 0x459EE0 */
extern ushort apVoiceSituationClips_107[2]; /* 0x459EE4 */
extern ushort apVoiceSituationClips_108[2]; /* 0x459EE8 */
extern ushort apVoiceSituationClips_114[2]; /* 0x459EEC */
extern ushort apVoiceSituationClips_115[2]; /* 0x459EF0 */
extern ushort apVoiceSituationClips_116[2]; /* 0x459EF4 */
extern ushort apVoiceSituationClips_109[5]; /* 0x459EF8 */
extern ushort apVoiceSituationClips_110[3]; /* 0x459F08 */
extern ushort apVoiceSituationClips_111[4]; /* 0x459F10 */
extern ushort apVoiceSituationClips_112[4]; /* 0x459F18 */
extern ushort apVoiceSituationClips_113[5]; /* 0x459F20 */
extern ushort *apVoiceSituationClips[119]; /* 0x459F30 */
extern byte abPadMap[15]; /* 0x45A178 */
extern LevelSelectEntry aLevelSelectPlanetX[10]; /* 0x45A408 */
extern LevelSelectEntry aLevelSelectMain[14]; /* 0x45A458: 36 entries: number 14 and up carry the label aiSinQuarter_m64 */
extern int anLevelSelectRows[2]; /* 0x45A578 */
extern LevelSelectEntry *apLevelSelectLists[2]; /* 0x45A580 */
extern int aiSinQuarter[65]; /* 0x45A5C8 */
extern int iAirMaxXVel; /* 0x45A6D0 */
extern int iRunAirMaxXVel; /* 0x45A6D4 */
extern int bBouncePowerUp; /* 0x45A6D8 */
extern int nPowerUpAnimStepTicks; /* 0x45A6DC */
extern E_POWERUP iBreathPowerUp; /* 0x45A6E0 */
extern int aiSurfaceDirections[4]; /* 0x45A6E8 */
extern int iBubbleYAccl; /* 0x45A6F8 */
extern int iBubbleRiseSpeed; /* 0x45A6FC */
extern int iBubbleXFriction; /* 0x45A700 */
extern int iBubbleDriftSpeed; /* 0x45A704 */
extern int nBubbleDriftRange; /* 0x45A708 */
extern int nBubbleDriftMin; /* 0x45A70C */
extern IntPoint aFacingTileOffset[16]; /* 0x45A710 */
extern uint auCrushSides[14]; /* 0x45A790: 16 entries: the last two carry the label aiSinQuarter_p128 */
extern CrawlProbe aCrawlProbes[16]; /* 0x45A7D0 */
extern ProjectileAim aSideTongueAim[16]; /* 0x45A890: 16 entries: direction of a shot from a side wall, by orientation */
extern ProjectileAim aSideTongue90Aim[16]; /* 0x45A950: 16 entries: same with the tongue pointing away from the wall */
extern XYPair aFaceTongueAim[4]; /* 0x45AA10: Direction of a shot from the background wall, by angle */
extern int aBreathSpeed[4]; /* 0x45AA30 */
extern int aBreathObjectType[4]; /* 0x45AA40 */
extern int aBreathSound[4]; /* 0x45AA50 */
extern int aBreathSpread[3]; /* 0x45AA60 */
extern byte aIdleAnimParts[16]; /* 0x45AA70 */
extern int aTurnFrames[7]; /* 0x45AA80 */
extern int aiCoarseAngles[16]; /* 0x45AB68: Angles for UTL_CoarseAngle, 256 = full turn, 16.16. Index: bit 0 right, 1 down, 2 more sideways than up/down, 3 almost straight */
extern byte abPasswordKey[4]; /* 0x45ABA8 */
extern byte abPasswordMapLevels[7]; /* 0x45ABAC */
extern byte abPasswordLevels[19]; /* 0x45ABB8 */
extern byte abPasswordBossLevels[4]; /* 0x45ABCC */
extern byte abPasswordPlanetX[8]; /* 0x45ABD0 */
extern char acPasswordLetters[16]; /* 0x45ABD8: The 16 letters of a password, no end character. Letter = 4 bits */
extern int iRezDomeState; /* 0x45ACC0: The Rez dome of the map: -1 closed (Rezopolis not open yet), 1 opens now (it explodes), 0 open. Script global 57 */
extern int bProgressCheatUsed; /* 0x45ACC4 */
extern uint auTvBlinkPixc[2]; /* 0x45ACC8 */
extern int aiTvPicFirstFrame[12]; /* 0x45ACD0 */
extern int anTvPicFrames[12]; /* 0x45AD00 */
extern int aiTvBurstFirstFrameBig[10]; /* 0x45AD30 */
extern int aiTvBurstFirstFrameSmall[10]; /* 0x45AD58 */
extern int anTvBurstFramesBig[10]; /* 0x45AD80 */
extern int anTvBurstFramesSmall[10]; /* 0x45ADA8 */
extern int aiTvSounds[9]; /* 0x45ADD0 */
extern int iMapJumpYVel; /* 0x45ADF4 */
extern byte abRemoteKindProgressBit[3]; /* 0x45ADF8 */
extern byte abRemoteBarGroup[24]; /* 0x45AE00 */
extern IntPoint aLaserHalfWidth[8]; /* 0x45AE18 */
extern uint auLaserPixc[8]; /* 0x45AE58 */
extern int nMapWarpTicks; /* 0x45AE78 */
extern int iMapJumpY; /* 0x45AECC */
extern int iMapWarpScale; /* 0x45AED0 */
extern M1Block blkOffMapLeft; /* 0x45AFC8 */
extern M1Block blkOffMapRight; /* 0x45AFD8 */
extern M1Block blkOffMapAbove; /* 0x45AFE8 */
extern M1Block blkOffMapBelow; /* 0x45AFF8 */
extern BumperBounce aBumperVertBounce[4]; /* 0x45B008 */
extern BumperBounce aBumperWallBounce[4]; /* 0x45B038 */
extern int iWhackStarScaleStep; /* 0x45B08C */
extern int nWhackStarTicks; /* 0x45B090 */
extern int iBossLastState; /* 0x45B098 */
extern GXObject *pRezArenaPart; /* 0x45B09C */
extern byte bRezTurretRightAsked; /* 0x45B0A0 */
extern byte bRezTurretLeftAsked; /* 0x45B0A4 */
extern byte bRezTurretLeftNext; /* 0x45B0A8 */
extern byte bRezTurretRightNext; /* 0x45B0AC */
extern int aiHoverOffsetY[10]; /* 0x45B0B0: height steps of floating things in the Rez arena, one every 3 ticks */
extern int iZoom; /* 0x45B100 */
extern int iZoomCentreX; /* 0x45B104 */
extern int iZoomCentreY; /* 0x45B108 */
extern int iZoomShiftX; /* 0x45B10C */
extern int iZoomShiftY; /* 0x45B110 */
extern E_REZCMD iZoomCamMode; /* 0x45B114 */
extern int iZoomMin; /* 0x45B118 */
extern int iZoomMax; /* 0x45B11C */
extern int bScriptVar1Counts; /* 0x45B120 */
extern int bScriptVar2Counts; /* 0x45B124 */
extern int bRezBeamOn; /* 0x45B128 */
extern int bRezPadLocked; /* 0x45B12C */
extern int bRezTurretHit; /* 0x45B130 */
extern int nRezWaitTicks; /* 0x45B134 */
extern int nRezTicks; /* 0x45B138 */
extern int nRezPartTicks; /* 0x45B13C */
extern int iBreathLookBack; /* 0x45B150 */
extern ushort auBurnPalette[91]; /* 0x45B158 */
extern ushort *apBurnPalettes[2]; /* 0x45B210 */
extern ushort auShockPlutWhite[16]; /* 0x45B21C */
extern ushort auShockPlutBlack[16]; /* 0x45B244 */
extern IntPoint aIceShardVel[15]; /* 0x45B268 */
extern ushort auFrozenPlut[32]; /* 0x45B2E4 */
extern IcePiece aIcePieces[8]; /* 0x45B328 */
extern CollideInfo *pScriptClidArg; /* 0x45B570 */
extern char *apszScriptEventNames[27]; /* 0x45B57C */
extern int nPulseTicks; /* 0x45B5E8 */
extern int iPulseStep; /* 0x45B5EC */
extern PlatFunc *apfnPlatformStateInit[3]; /* 0x45B608 */
extern PlatFunc *apfnPlatformState[3]; /* 0x45B618 */
extern int aiPlatformSide[32]; /* 0x45B628 */
extern int iPowerUpFeetOffset; /* 0x45B798 */
extern int iPowerUpBounce; /* 0x45B7A0: new speed after landing = this - fall speed */
extern int iPowerUpMinBounce; /* 0x45B7A4 */
extern int iPowerUpGravity; /* 0x45B7A8 */
extern int iPowerUpMaxFall; /* 0x45B7AC */
extern int iPowerUpShellSpeed; /* 0x45B7B0 */
extern int iPowerUpSpin; /* 0x45B7B4 */
extern int iPowerUpPopSpeed; /* 0x45B7B8 */
extern uint uPowerUpShellPixc; /* 0x45B7C0 */
extern uint uPowerUpGlowPixcA; /* 0x45B7C4 */
extern uint uPowerUpGlowPixcB; /* 0x45B7C8 */
extern int bPopAllPowerUps; /* 0x45B7CC */
extern int bPowerUpsFollowCamera; /* 0x45B7D0 */
extern int aiPowerUpColour[10]; /* 0x45B7D8 */
extern int *apScriptGlobals[89]; /* 0x45B808: Game variables that scripts can read and write (commands LD_GLOBAL and ST_GLOBAL, function GetGlobalArrayValue). The 3DO messages call them GLBL_... */
extern TileData aTileAttributes[126]; /* 0x45B9A0 */
extern uint auRezFade[11]; /* 0x45C960: darkening for each step of rezzing in and out; read forwards and backwards */
extern E_KFBossState eKFBossState; /* 0x45C990 */
extern int iTurtleHeadAttackTimer; /* 0x45C994 */
extern int iTurtlePath; /* 0x45C998 */
extern int iTurtleReachX; /* 0x45C99C */
extern int iTurtleReachY; /* 0x45C9A0 */
extern int aiTurtleReachX[5]; /* 0x45C9A8 */
extern int aiTurtleReachY[5]; /* 0x45C9C0 */
extern int iTurtleNextPath; /* 0x45C9D4 */
extern int nTurtleAttacks; /* 0x45C9D8 */
extern GXObjectData aObjectTypeTable[401]; /* 0x45CA38 */
extern char szErrLoadTooBig[58]; /* 0x45EFD0 */
extern ScriptEventTest *apfnScriptEvents[27]; /* 0x45F00C: Tests of the script events 1-26 (E_SEVENT), called once a tick by SCRIPT_RunObjectScripts. The tests of 1, 13, 16, 18, 19 (collisions) and 26 are always 0: ScriptObjClid and ScriptObjInit run those. */
extern int aiTableAngles[289]; /* 0x45F200 */
extern int aiTableDistances[289]; /* 0x45F688 */
extern int aSunSnakeHoles[200]; /* 0x45FB10: x, y of the holes in the wall, in tiles, sorted by y */
extern int aiSnakeHeadFrames[10]; /* 0x45FF10 */
extern int aiSnakeBodyFrames[10]; /* 0x45FF38 */
extern int aiSnakeTailFrames[10]; /* 0x45FF60 */
extern int aiSnakeWingFrames[10]; /* 0x45FF88 */
extern int nSunSnakeCameraTicks; /* 0x45FFB0 */
extern int nSunSnakeWaitTicks; /* 0x45FFB4 */
extern int bLightningWhite; /* 0x45FFD4 */
extern int bRedPulseUp; /* 0x45FFD8 */
extern int iRainDensity; /* 0x45FFDC */
extern int nTubeFrameStepA; /* 0x45FFE0 */
extern int nTubeFrameStepB; /* 0x45FFE4 */
extern int aiSuctionTubeAngles[8]; /* 0x45FFE8 */
extern IntPoint aTubeSuctionOffset[4]; /* 0x460008 */
extern int iSkullRadius; /* 0x460028 */
extern int bSkullTiltGrows; /* 0x46002C */
extern int iSkullTilt; /* 0x460030 */
extern int nWheelFrameTicks; /* 0x460034 */
extern P_TAG *pDrawnCelList; /* 0x460038 */
extern char bFrameBuilt; /* 0x46003C */
extern short u16StaticVramX; /* 0x460040 */
extern short u16StaticVramY; /* 0x460042 */
extern uint aPixcBrightness[32]; /* 0x460048 */
extern short u16StaticVramColW; /* 0x4600C8 */
extern CD_UIMAGE uiStaticNoise; /* 0x460258: TV static, 64 x 32, 4 bits per pixel; its pixels follow at once */
extern ushort auStaticNoisePixels[512]; /* 0x460274 */
extern char bStaticNoise; /* 0x460674 */
extern uint uBackgroundRgb; /* 0x460678 */
extern char bFramePresented; /* 0x46067C */
extern ushort apStaticPalettes_0[19]; /* 0x460688 */
extern ushort apStaticPalettes_1[19]; /* 0x4606B0 */
extern ushort apStaticPalettes_2[19]; /* 0x4606D8 */
extern ushort *apStaticPalettes[3]; /* 0x460700 */
extern uint uStaticNoiseSeed; /* 0x46070C */
extern DrawTexInfo *pTileTexInfo; /* 0x460E08 */
extern char szFmtResolvedTo[5]; /* 0x460EA0 */
extern int uWipeColour; /* 0x460F48 */
extern int iWipeEase; /* 0x460F4C */
extern int uShrinkColour; /* 0x460F50 */
extern int iShrinkEase; /* 0x460F54 */
extern int iGexSpinSpeed; /* 0x460F58 */
extern int iGexZoomEnd; /* 0x460F5C */
extern int iGexZoomStart; /* 0x460F60 */
extern int iGexZoomScale; /* 0x460F64 */
extern int iGexZoomStep; /* 0x460F68 */
extern DrawTexInfo *pObjTexInfo; /* 0x460F6C */
extern ushort auStaticPlut[16]; /* 0x4610A0: moving greys of the static effect (OB2_REZZIFY) */
extern char szZero[2]; /* 0x4610C4 */
extern int aiRowCarry[2]; /* 0x4610C8: Extra bytes for the next texture row: [0] 0x800 when the fraction of v overflowed, [1] 0 when not */
extern int aiRowCarry4bpp[2]; /* 0x4610D0: Like aiRowCarry, in half bytes: [0] when the fraction of v overflowed, [1] when not */
extern SprtFunc *apfnDrawSprt[4]; /* 0x4610D8 */
extern SprtFunc *apfnDrawSprtSemi[4]; /* 0x4610E8 */
extern int iMusicTrack; /* 0x4626A0 */
extern int *pAviDone; /* 0x4626A4 */
extern MCIDEVICEID uAviDeviceId; /* 0x4626A8 */
extern int bAviPaused; /* 0x4626AC */
extern int nAviTimeLeftMs; /* 0x4626B0 */
extern int nJoyPollTicks; /* 0x4626B4 */
extern HKEY hDesktopKey; /* 0x4626B8 */
extern uint idVblankTimer; /* 0x4626BC */
extern int bPowerSettingsChanged; /* 0x4626C0 */
extern WNDPROC pfnOldEditProc; /* 0x4626C8 */
extern WNDPROC pfnOldVolumeWedgeProc; /* 0x4626D0 */
extern HWND hSettingsPage; /* 0x4626D8 */
extern int nDirLastPart; /* 0x4626E4 */
extern uint uFrameVblankCount; /* 0x4626EC */
extern int iLevelStartGameMode; /* 0x4626F0 */
extern int bSceneUninitialized; /* 0x4626F4 */
extern void *pGXDataFile; /* 0x4626F8 */
extern int nObjIntroListsCnt; /* 0x4626FC */
extern int bGXDataLoading; /* 0x462700 */
extern void **ppGXDataBlocks; /* 0x462704 */
extern void *pBlockMemA; /* 0x462708 */
extern void *pBlockMemB; /* 0x46270C */
extern int iFreeBlockHead; /* 0x462710 */
extern int nBlockLoads; /* 0x462714 */
extern int bBlockSupportOpened; /* 0x462718 */
extern void **apFreeBlocks; /* 0x46271C */
extern int nBlockReads; /* 0x462720 */
extern int iBlockLoadClose; /* 0x462724 */
extern int iBlockLoadTail; /* 0x462728 */
extern int iBlockReadHead; /* 0x46272C */
extern int iBlockLoadCur; /* 0x462730 */
extern int iFreeBlockTail; /* 0x462734 */
extern int iBlockReadTail; /* 0x462738 */
extern BlockRead aBlockReads[9]; /* 0x462740 */
extern BlockLoad aBlockLoads[10]; /* 0x462A58 */
extern int iTallyUnusedAnim; /* 0x462C60: Written, never read */
extern int iTallyUnusedXVel; /* 0x462C64: Written, never read */
extern int nOptionsVoiceTimer; /* 0x462C68 */
extern int iOptionsLastVoice; /* 0x462C6C */
extern char bMusicTestUsed; /* 0x462C70 */
extern int iTallyUnused9; /* 0x462C74: Written, never read */
extern int iTitleBlink; /* 0x462C78 */
extern int iPasswordCursor; /* 0x462C7C */
extern uint uWrongPasswordUntil; /* 0x462C80 */
extern int nTitleIdleTicks; /* 0x462C84 */
extern int bIdle; /* 0x462C88: Never set from outside, so the idle check never starts in the PC version */
extern int bIdleCallbackOnce; /* 0x462C8C */
extern VoidFunc *pfnOnIdle; /* 0x462C90: Never set: 3DO leftover */
extern uint nIdleLimit; /* 0x462C94 */
extern uint uLastInputTime; /* 0x462C98 */
extern AiInputFunc *pfnAiInput; /* 0x462C9C: Never set: input from a computer player, 3DO leftover */
extern VoidFunc *pfnOnIdleEnd; /* 0x462CA0: Never set: 3DO leftover */
extern int aCamXSpeedHistory[32]; /* 0x462CB0 */
extern E_CAMMODE iCamMode; /* 0x462D30 */
extern PlayerState iCamPlayerState; /* 0x462D34 */
extern int iCamXSpeedSum; /* 0x462D38 */
extern int iCamPlayerDySum; /* 0x462D3C */
extern int iCamYSpeedSum; /* 0x462D40 */
extern int iCamTargetX; /* 0x462D44 */
extern int iCamPlayerDxSum; /* 0x462D48 */
extern int iCamTargetY; /* 0x462D4C */
extern int aCamPlayerDxHistory[8]; /* 0x462D50 */
extern int aCamPlayerDyHistory[2]; /* 0x462D70 */
extern int iCamSideOrient; /* 0x462D78 */
extern int iCamYSpeedIndex; /* 0x462D80 */
extern int iCamSideOrientDelay; /* 0x462D84 */
extern int aCamYSpeedHistory[32]; /* 0x462D88 */
extern GXObject *pCamPlayerPlatform; /* 0x462E08 */
extern int iNextGhost; /* 0x462E10 */
extern GXLoadObject *apGhostLoadData[8]; /* 0x462E18 */
extern int bThrowOutBonusLev; /* 0x462E38 */
extern int iPlayerPuffTimer; /* 0x462E3C */
extern int iBubbleFrameGroup; /* 0x462E40 */
extern int nGhostTimer; /* 0x462E44 */
extern int nSpeedPowerUpTicks; /* 0x462E48: Ticks left of the speed power-up, starts at 600 (20 seconds) */
extern int nGhosts; /* 0x462E4C */
extern int bBouncedOffObject; /* 0x462E50 */
extern int nInvincibilityTicks; /* 0x462E54 */
extern int aiGhostFrameIndex[8]; /* 0x462E58 */
extern int nRandomVoiceTimer; /* 0x462E78 */
extern int iInvincibilityPhase; /* 0x462E7C: Index in auInvincibilityPixc; the power-up ends at the 0 entry */
extern int iFaceSpinAngle; /* 0x462E80 */
extern GXObject *pAttackHitbox0; /* 0x462E84 */
extern GXObject *pAttackHitbox1; /* 0x462E88 */
extern int iSwirlFrame; /* 0x462E8C */
extern uint uBreathPlutHeader; /* 0x462E90 */
extern ushort auBreathPlut[256]; /* 0x462E94: Copy of the palette of Gex, changed every tick while a breath is ready */
extern int aiGhostYScale[8]; /* 0x463098 */
extern int aiGhostXScale[8]; /* 0x4630B8 */
extern GXObject *pAltHitbox0; /* 0x4630D8 */
extern GXObject *pAltHitbox1; /* 0x4630DC */
extern ushort auSphereFrontPlut[256]; /* 0x4630E4 */
extern int nPlayerPuffs; /* 0x4632E4 */
extern ushort auSphereBackPlut[256]; /* 0x4632EC */
extern int aiGhostAngle[8]; /* 0x4634F0 */
extern int aiGhostFrameGroup[8]; /* 0x463510 */
extern int aiGhostY[8]; /* 0x463530 */
extern int aiGhostX[8]; /* 0x463550 */
extern E_OB aeGhostFlags[8]; /* 0x463570 */
extern int iBubbleFrameIndex; /* 0x463590 */
extern int bCameraFlash; /* 0x46359C */
extern int bBumperFlashFinishing; /* 0x4635A0 */
extern int aiStoredIconAngle[3]; /* 0x4635A8 */
extern int iBreathIconAngle; /* 0x4635B4 */
extern int iBreathIconPixc; /* 0x4635B8 */
extern int iHudFlyFrame; /* 0x4635BC */
extern int iPawTrailHead; /* 0x4635C0: Old name: iPauseTrailHead */
extern int bPawTrailSide; /* 0x4635C4: Old name: bPauseTrailSide */
extern int aiPawTrailY[9]; /* 0x4635C8: Old name: aiPauseTrailY */
extern int aiPawTrailX[9]; /* 0x4635F0: Old name: aiPauseTrailX */
extern int aiPawTrailAngle[9]; /* 0x463618: Old name: aiPauseTrailAngle */
extern int iPawTrailX; /* 0x46363C: Old name: iPauseTrailX */
extern int iPawTrailY; /* 0x463640: Old name: iPauseTrailY */
extern uint auPawTrailFlags[9]; /* 0x463648: Old name: auPauseTrailFlags */
extern int nPawTrailTimer; /* 0x46366C: Old name: nPauseTrailTimer */
extern int nPawTrailLen; /* 0x463670: Old name: nPauseTrailLen */
extern int iPawTrailDrawX; /* 0x463674: Old name: iPauseTrailDrawX */
extern int iPawTrailDrawY; /* 0x463678: Old name: iPauseTrailDrawY */
extern int iPawTrailAngle; /* 0x46367C: Old name: iPauseTrailAngle */
extern ListType lstPendingClo; /* 0x463680 */
extern int nCldBoxOverlaps; /* 0x46368C */
extern int nCldAngleChecks; /* 0x463690 */
extern ListType alstCloByClass[12]; /* 0x463698 */
extern ListType lstInactiveCollisionObjs; /* 0x463728 */
extern int nCldNormalChecks; /* 0x463734 */
extern int nCldFunkyAngleChecks; /* 0x463738 */
extern M1TileAnim *apTileAnims[64]; /* 0x463740 */
extern int bLoadFilePending; /* 0x463840 */
extern int iLevelLoadStep; /* 0x463844 */
extern AsyncLoad demoLoad; /* 0x463848 */
extern E_LEVEL iLoadingLevel; /* 0x4638A4 */
extern void **ppLoadFileBlocks; /* 0x4638A8 */
extern void *pLoadFileData; /* 0x4638AC */
extern int iVoiceLoadingSituation; /* 0x4638B0 */
extern int nVoiceCandidates; /* 0x4638B4 */
extern int iVoiceBuffer; /* 0x4638B8 */
extern int nVoiceCooldown; /* 0x4638BC */
extern int bVoiceLoading; /* 0x4638C0 */
extern int bVoiceSituationChanged; /* 0x4638C4 */
extern int aiVoiceBufferFile[2]; /* 0x4638C8 */
extern int iVoiceCandidateHead; /* 0x4638D0 */
extern int aiVoiceCandidateFile[32]; /* 0x4638D8 */
extern int aiVoiceCandidateSituation[32]; /* 0x463958 */
extern int bVoicePlaying; /* 0x4639D8 */
extern int iVoiceSituation; /* 0x4639DC */
extern Controller aControllers[2]; /* 0x4639E0 */
extern Controller *pControllersUnused; /* 0x463A28: Written, never read */
extern int bIdleAnimsLoading; /* 0x463A2C */
extern void *pIdleAnimsFile; /* 0x463A30 */
extern int iIdleAnimsPart; /* 0x463A34 */
extern void **ppIdleAnimsBlocks; /* 0x463A38 */
extern ParallaxSlot aParallaxSlots[8]; /* 0x463A40 */
extern int iLevelSelectRow; /* 0x463AA0 */
extern int iBreathSpread; /* 0x463AA4 */
extern int iFaceTurnTarget; /* 0x463AA8 */
extern int iFaceTurnStart; /* 0x463AAC */
extern uint uConveyorTimer; /* 0x463AB0 */
extern uint uInWaterTimer; /* 0x463AB4 */
extern int iWallHitXVel; /* 0x463AB8 */
extern int bWallAhead; /* 0x463ABC */
extern GXPlayer *pWaterCheckPlayer; /* 0x463AC0: PlayerInWater: Gex as he was at the last check; with uInWaterTimer, so that the check runs once per tick */
extern GXPlayer *pConveyorPlayer; /* 0x463AC4: PlayerApplyConveyors: same as pWaterCheckPlayer, with uConveyorTimer */
extern uint uClimbObjectTick; /* 0x463AC8: uTimer when Gex was last moved with pClimbObject: only once per tick, also with the speed power-up */
extern int bLandedOnTile; /* 0x463ACC */
extern int bTurnErrorContinue; /* 0x463AD0 */
extern int bOnConveyor; /* 0x463AD4 */
extern uint uFacePlatformTimer; /* 0x463AD8 */
extern byte cUnusedCel; /* 0x463AE0 */
extern uint uRandomSeed; /* 0x463AEC */
extern uint uRandomSeed32; /* 0x463AF0 */
extern byte abPasswordBits[10]; /* 0x463AF8 */
extern int bGuideTurnOnTvShown; /* 0x463B08 */
extern IntPoint aMapTrail[4]; /* 0x463B10 */
extern int iMapWarpState; /* 0x463B30 */
extern int iMapWarpTv; /* 0x463B34 */
extern int bMapJumpingIn; /* 0x463B38 */
extern int nMapJumpTicks; /* 0x463B3C */
extern int bGuideControlsShown; /* 0x463B40 */
extern int nMapWarpTimer; /* 0x463B44 */
extern int iBarScrollFrame; /* 0x463B48 */
extern int iMapJumpScaleStep; /* 0x463B4C */
extern int iMapPathStartX; /* 0x463B50 */
extern int iMapPathStartY; /* 0x463B54 */
extern int bGuideEnterLevelShown; /* 0x463B58 */
extern int nMapPathPointsPerTick; /* 0x463B5C */
extern int bMapPlayerPlaced; /* 0x463B60 */
extern int iLaserPixcIndex; /* 0x463B64 */
extern int bRemoteBarBusy; /* 0x463B68 */
extern Platform oMapPath; /* 0x463B70 */
extern int nMapTrailFilled; /* 0x463D74 */
extern byte *pRezOnHit; /* 0x463D78 */
extern GXObject *pRezThrownRemote; /* 0x463D7C */
extern GXObject *pRezBoss; /* 0x463D80 */
extern int aiOldZoomXHistory[8]; /* 0x463D88 */
extern int aiOldZoomYHistory[8]; /* 0x463DC8 */
extern int iRezOldDepth; /* 0x463E08 */
extern int iZoomViewBottom; /* 0x463E0C */
extern byte *pRezNextPhase; /* 0x463E10 */
extern int aiZoomCentreYHistory[16]; /* 0x463E18 */
extern int aiZoomCentreXHistory[16]; /* 0x463E58 */
extern GXAniScript oRezEventContext; /* 0x463E98 */
extern int iRezUnused; /* 0x463EB8 */
extern int iRezBeamX1; /* 0x463F00 */
extern int iRezBeamX0; /* 0x463F04 */
extern int iRezBeamY1; /* 0x463F08 */
extern int iRezBeamY0; /* 0x463F0C */
extern int iZoomViewLeft; /* 0x463F10 */
extern int iZoomViewTop; /* 0x463F14 */
extern int iZoomViewRight; /* 0x463F98 */
extern int aZoomHistory[16]; /* 0x463FA0 */
extern int bBreathHitWall; /* 0x463FE0 */
extern uint uBurnPlutHeader; /* 0x463FE8 */
extern ushort auBurnPlut[256]; /* 0x463FEC */
extern GXAniScript RemovedScriptCtx; /* 0x4641F0: Shared context of the event 26 REMOVED (ScriptObjInit) */
extern int iPulsePlutHeader; /* 0x464210 */
extern ushort auPulsePlut[32]; /* 0x464214 */
extern GXAniScript EventScriptCtx; /* 0x464258: Shared context of the event scripts run by SCRIPT_RunObjectScripts. It is never reset: an event script that waits would delay the next event of any object. */
extern int bScriptTraceEnabled; /* 0x464278 */
extern GXAniScript ClidScriptCtx; /* 0x464280: Shared context of the collision events (ScriptObjClid) */
extern E_OBJTYPE iScriptTraceType; /* 0x4642A0 */
extern int iPlatformSpinAngle; /* 0x4642A4 */
extern uint uFlyComboTick; /* 0x4642A8 */
extern int iFlyComboTimer; /* 0x4642AC */
extern int nFliesInARow; /* 0x4642B0 */
extern byte bScriptCarry; /* 0x4642B4: Script machine: C flag */
extern byte bScriptOverflow; /* 0x4642B8: Script machine: V flag */
extern int iScriptAcc; /* 0x4642BC: Script machine: accumulator (work register). The registers are shared by all objects and never reset, so a script starts with the values the last one left. */
extern byte bScriptZero; /* 0x4642C0: Script machine: Z flag */
extern byte bScriptNegative; /* 0x4642C4: Script machine: N flag */
extern int iScriptTemp; /* 0x4642C8: Script machine: second register, only used by SWAP and CMP_TEMP */
extern int nRezOutsInARow; /* 0x4642D0 */
extern uint uLastRezOutTime; /* 0x4642D4 */
extern uint uRezStaticTime; /* 0x4642D8 */
extern uint uRezPlutHeader; /* 0x4642E0: Header of auRezPlut: low byte 1 = 256 colours, upper half = palette slot, -1 = not cached */
extern ushort auRezPlut[256]; /* 0x4642E4: palette of random black and white, new every tick */
extern GXObject *apTurtleNeck[10]; /* 0x4644E8 */
extern GXObject *pTurtle; /* 0x464510 */
extern GXObject *pTurtleHead; /* 0x464518 */
extern int nSunSnakeTicks; /* 0x464520 */
extern int iSunSnakeDistance; /* 0x464524: way from hole to hole, 16.16 px */
extern SunSnakeTrail aSunSnakeTrail[8]; /* 0x464528 */
extern int iSunSnakeAngle; /* 0x4645A8 */
extern int nSunSnakeEndTicks; /* 0x4645AC */
extern int aaSunSnakeStages[24]; /* 0x4645B0 */
extern SunSnake *apSunSnakeParts[8]; /* 0x464610 */
extern int aSunSnakeVisibleHoles[6]; /* 0x464630 */
extern int iSunSnakeSpeed; /* 0x464658 */
extern int iSunSnakeAccl; /* 0x46465C */
extern int aSunSnakeHeights[32]; /* 0x464660 */
extern int iSunSnakeState; /* 0x4646F0: 0 choose holes, 1 dive, 2 wait, 3 first dive, 4-7 end of the fight */
extern int iSunSnakeStartX; /* 0x4646F4 */
extern int iSunSnakeTravelled; /* 0x4646F8 */
extern int iSunSnakeStartY; /* 0x4646FC */
extern int bSunSnakeHit; /* 0x464700 */
extern SunSnake *pSunSnakeHead; /* 0x464704 */
extern int nRedPulsesOnScreen; /* 0x464788 */
extern int nFlamesOnScreen; /* 0x46478C */
extern int iLightningNext; /* 0x464790 */
extern GXObject *pRedPulseController; /* 0x464794 */
extern int nLightningTicks; /* 0x464798 */
extern int anThunderTime[4]; /* 0x4647A0: tick at which each thunder is heard, 1 second after its flash */
extern GXObject *pFirstFlame; /* 0x4647B0 */
extern int aiRainDropFrame[64]; /* 0x4647B8 */
extern int aiRainDropVelY[64]; /* 0x4648B8 */
extern int aiRainDropX[64]; /* 0x4649B8 */
extern int aiRainDropVelX[64]; /* 0x464AB8 */
extern int aiRainDropY[64]; /* 0x464BB8 */
extern int abRainDropActive[64]; /* 0x464CB8 */
extern int nMorphinaEndTicks; /* 0x464DB8 */
extern int iSkullRadiusVel; /* 0x464DBC */
extern int bSkullsRise; /* 0x464DC0 */
extern int iSkullRadiusAccl; /* 0x464DC4 */
extern int bSkullsShoot; /* 0x464DC8 */
extern int bSkullsOrbit; /* 0x464DCC */
extern int iWheelSpinAccl; /* 0x464DD0 */
extern int iSkullFallVel; /* 0x464DD4 */
extern int iSkullFallAccl; /* 0x464DD8 */
extern int bSkullsFall; /* 0x464DDC */
extern int bWheelStopping; /* 0x464DE0 */
extern CyanSkull *apCyanSkulls[6]; /* 0x464DE8 */
extern int iWheelSpinMax; /* 0x464E00 */
extern int bSkullsTilt; /* 0x464E04 */
extern GXObject *pSkullWheel; /* 0x464E08 */
extern int iWheelSpin; /* 0x464E0C */
extern GXObject *pMorphinaRemote; /* 0x464E10 */
extern Morphina *pMorphina; /* 0x464E14 */
extern int bWheelSpins; /* 0x464E18 */
extern int iSkullOffsetY; /* 0x464E1C */
extern int bSkullsWaitForAim; /* 0x464E20 */
extern int iMorphinaUnused; /* 0x464E24 */
extern DrawCacheSlot lstClut16Slots; /* 0x464E28 */
extern char bUnusedFrameBuilt; /* 0x464E3C */
extern uint *pUnusedCelListA; /* 0x464E40 */
extern VramUpload *pVramUploadQueue; /* 0x464E48 */
extern DrawCacheSlot aClut256Slots[64]; /* 0x464E58 */
extern DrawCacheSlot lstDrawCacheSlots; /* 0x465358 */
extern DrawCacheSlot aClut16Slots[384]; /* 0x465370 */
extern uchar bCelListBuffer; /* 0x467170 */
extern uint aCelListA[2]; /* 0x467178 */
extern uint aCelListB[2]; /* 0x467180 */
extern DrawCacheSlot aImageCacheSlots[660]; /* 0x467188 */
extern DrawCacheSlot lstClut256Slots; /* 0x46A518 */
extern char bNoBackground; /* 0x46A530 */
extern void *pStaticNoisePlut; /* 0x46A534 */
extern DISPENV aDispEnv[2]; /* 0x46A560 */
extern DRAWENV aDrawEnv[2]; /* 0x46A588 */
extern int iFadeB; /* 0x46A640 */
extern int iFadeG; /* 0x46A644 */
extern int iFadeR; /* 0x46A648 */
extern int iFadeStepB; /* 0x46A64C */
extern int iFadeStepR; /* 0x46A650 */
extern int iFadeStepG; /* 0x46A654 */
extern int iFadeTargetB; /* 0x46A658 */
extern int iFadeTargetG; /* 0x46A65C */
extern int iFadeTargetR; /* 0x46A660 */
extern uchar u8FontU; /* 0x46A664 */
extern uchar u8FontV; /* 0x46A668 */
extern ushort u16FontTPage; /* 0x46A66C */
extern DrawTexInfo aTileTexInfo[700]; /* 0x46A678 */
extern uint u32TileHiListA; /* 0x46BC58 */
extern uint u32TileHiListB; /* 0x46BC5C */
extern uint u32TileLoListB; /* 0x46BC60 */
extern uint u32TileLoListA; /* 0x46BC64 */
extern uint *pTileHiTailB; /* 0x46BC68 */
extern uint *pTileHiTailA; /* 0x46BC6C */
extern uint *pTileLoTailB; /* 0x46BC70 */
extern uint *pTileLoTailA; /* 0x46BC74 */
extern int nTileTexInfo; /* 0x46BC78 */
extern uint cShrinkCel0[3]; /* 0x46BC80 */
extern uint cShrinkCel1[3]; /* 0x46BC8C */
extern uint cShrinkCel2[3]; /* 0x46BC98 */
extern uint cShrinkCel3[3]; /* 0x46BCA4 */
extern uint cShrinkCel4[3]; /* 0x46BCB0 */
extern uint cShrinkCel5[3]; /* 0x46BCBC */
extern uint cWipeCel0[3]; /* 0x46BCC8 */
extern uint cWipeCel1[3]; /* 0x46BCD4 */
extern uint cWipeCel2[3]; /* 0x46BCE0 */
extern uint cWipeCel3[3]; /* 0x46BCEC */
extern int nObjTexInfo; /* 0x46BCF8 */
extern DrawTexInfo aObjTexInfo[1000]; /* 0x46BD00 */
extern uint aPrimBuffer[17500]; /* 0x46DC40 */
extern uint uStaticPlutTime; /* 0x47EDB0 */
extern int iSprtTintR; /* 0x47EDB4 */
extern int bSprtTint; /* 0x47EDB8 */
extern int iSprtTintG; /* 0x47EDBC */
extern int iSprtTintB; /* 0x47EDC0 */
extern char acCheatKeys[64]; /* 0x47EF30 */
extern int nRIMPAllocCnt; /* 0x47EF70 */
extern void *apRimpAllocs[32]; /* 0x47EF80 */
extern HGLOBAL pIdleFileData; /* 0x47F000 */
extern uint nFileHandles; /* 0x47F004 */
extern HANDLE apFileHandles[8]; /* 0x47F010 */
extern CDIO_Directory rootDirectory; /* 0x47F030 */
extern int iDlgOldDisplayMode; /* 0x47F03C */
extern int bDlgSfx; /* 0x47F040 */
extern int nDlgVoiceVolume; /* 0x47F044 */
extern int bDlgMusic; /* 0x47F048 */
extern int nDlgMusicVolume; /* 0x47F04C */
extern int iDlgJoystickId; /* 0x47F050 */
extern STARTUPINFOA oJoyCplStartup; /* 0x47F060 */
extern int bDlgVoice; /* 0x47F0A4 */
extern int bDlgWindowSizeShown; /* 0x47F0A8 */
extern int nDlgSfxVolume; /* 0x47F0AC */
extern PROCESS_INFORMATION oJoyCplProcess; /* 0x47F0B0 */
extern int iDlgDisplayMode; /* 0x47F0C0 */
extern HBITMAP hDispBitmap8bit; /* 0x47F0C4 */
extern HDC hMemoryDC; /* 0x47F0C8 */
extern byte aRgb15To8Lut[32768]; /* 0x47F0D0: BGR555 colour -> entry of hPalette, for 256 colour mode */
extern HGDIOBJ hSelectedDispBitmap; /* 0x4870D0 */
extern HBITMAP hDispBitmap16bit555; /* 0x4870D4 */
extern BITMAPINFO256 bitmapInfo; /* 0x4870E0 */
extern HBITMAP hDispBitmap16bit565; /* 0x487508 */
extern HWND hVramWnd; /* 0x48750C */
extern HDC hVramWndDC; /* 0x487510 */
extern char szReadmeError[128]; /* 0x487520: Loaded in WinMain */
extern HWND hMainWindow; /* 0x4875A0 */
extern uint uLaunchTime; /* 0x4875A4 */
extern char szSoundPageTitle[32]; /* 0x4875B0 */
extern char szDisplayPageTitle[32]; /* 0x4875D0 */
extern char szKeyboardPageTitle[32]; /* 0x4875F0 */
extern char szControllerPageTitle[32]; /* 0x487610 */
extern char szSoundDeviceInUse[256]; /* 0x487630 */
extern char szOptionsTitle[32]; /* 0x487730 */
extern char szProductID[24]; /* 0x487750 */
extern int nWindowFrameWidth; /* 0x487768 */
extern uint uGameThreadId; /* 0x48776C */
extern char szErrorText[256]; /* 0x487770 */
extern char szErrNoBrowser[128]; /* 0x487970 */
extern uint uSoundThreadId; /* 0x4879F0 */
extern int bDebuggerEnabled; /* 0x4879F4 */
extern double dVersion; /* 0x4879F8 */
extern HANDLE hGameThread; /* 0x487A00 */
extern int iWindowClientW; /* 0x487A04 */
extern int iWindowClientH; /* 0x487A08 */
extern CHAR szErrGexCouldNotOpenFile[128]; /* 0x487A10 */
extern int nFramesPresented; /* 0x487A90 */
extern HGDIOBJ hOldFont; /* 0x487A94 */
extern int iShowFunctions; /* 0x487A98 */
extern RTL_CRITICAL_SECTION csUnused; /* 0x487AA0: Created and deleted, never entered */
extern HFONT hGraphicInitFont; /* 0x487AB8 */
extern char szUnusedString12[128]; /* 0x487AC0: Loaded in WinMain, never read */
extern CHAR sz60HzTimerErr[128]; /* 0x487B40 */
extern int bIsVramWndOpen; /* 0x487BC0 */
extern uint nJoyCenterX; /* 0x487BC4 */
extern uint nJoyCenterY; /* 0x487BC8 */
extern CHAR szDirectDrawRequired[128]; /* 0x487BD0 */
extern int bIsWinNT; /* 0x487C50: Written, never read */
extern uint nJoyDeadZoneY; /* 0x487C54 */
extern uint nJoyDeadZoneX; /* 0x487C58 */
extern char szWindowTitle[128]; /* 0x487C60 */
extern char szWindowClass[128]; /* 0x487CE0 */
extern CHAR szErrMsgBuffer[126]; /* 0x487D60 */
extern char szHelpFilePath[260]; /* 0x487DE0 */
extern int bShowFps; /* 0x487EE4 */
extern CHAR szRunLOADERErr[128]; /* 0x487EF0 */
extern ushort *pDibBits; /* 0x487F70 */
extern int bShowingErrorBox; /* 0x487F74: While set: no fullscreen and no pause */
extern HMENU hMainMenu; /* 0x487F78 */
extern HDC hMainWindowDC; /* 0x487F7C */
extern int iWindowLeft; /* 0x487F80 */
extern int iWindowTop; /* 0x487F84 */
extern int bGameActive; /* 0x487F88 */
extern HANDLE hSoundThread; /* 0x487F8C */
extern HINSTANCE hAppInstance; /* 0x487F90 */
extern char szButtonNameFormat[32]; /* 0x487FA0 */
extern int bJoystickRequested; /* 0x487FC0 */
extern HBITMAP hDlgLogoBitmap; /* 0x487FC4 */
extern WNDPROC pfnOldDlgLogoProc; /* 0x487FC8 */
extern HPALETTE hDlgLogoPalette; /* 0x487FCC */
extern char *pszPassword; /* 0x487FD0 */
extern char cLastKey; /* 0x487FD4 */
extern char *pResStringCursor; /* 0x487FD8 */
extern int nResStringSpace; /* 0x487FDC */
extern char *pszStart; /* 0x487FE0 */
extern char *pszWRONG; /* 0x487FE4 */
extern LPCSTR pszRestartConfirmation; /* 0x487FE8 */
extern char *pszExit; /* 0x487FEC */
extern char *pszUpDown; /* 0x487FF0 */
extern char *pszGuideTurnOnTV; /* 0x487FF4 */
extern int bTypingPassword; /* 0x487FF8 */
extern char *pszCancel; /* 0x487FFC */
extern char *pszEnterPassword; /* 0x488000 */
extern HWND hJoyPollWindow; /* 0x488004 */
extern char *pszDemo; /* 0x488008 */
extern char cQueuedKey; /* 0x48800C */
extern char acResStrings[8192]; /* 0x488010 */
extern char *pszEnter; /* 0x48A010 */
extern LPCSTR pszExitConfirmation; /* 0x48A014 */
extern char *pszUsePassword; /* 0x48A018 */
extern char *pszEsc; /* 0x48A01C */
extern char *pszGuideControls; /* 0x48A020 */
extern char *pszPressAnyKey; /* 0x48A024 */
extern char *pszGuideEnterLevel; /* 0x48A028 */
extern char *pszPressJump; /* 0x48A02C */
extern int iMusicVolume; /* 0x48A030 */
extern int iStreamMusicRequest; /* 0x48A034 */
extern int iMusicHalfToFill; /* 0x48A038 */
extern int bStreamPauseRequest; /* 0x48A03C */
extern IDirectSoundBuffer *pMusicBuffer; /* 0x48A040 */
extern int iMusicVolumeSet; /* 0x48A044 */
extern int bStreamThreadQuit; /* 0x48A048 */
extern HANDLE hMusicFile; /* 0x48A04C */
extern byte abMusicRing[65536]; /* 0x48A050 */
extern int iMusicLoopOffset; /* 0x49A050 */
extern int iStreamVoiceRequest; /* 0x49A054 */
extern uint nMusicRingWrite; /* 0x49A058 */
extern uint nMusicRingBytes; /* 0x49A05C */
extern uint nMusicRingRead; /* 0x49A060 */
extern int bStreamThreadActive; /* 0x49A064 */
extern IDirectSoundBuffer *pVoiceBuffer; /* 0x49A068 */
extern int iTestSound; /* 0x49A06C */
extern IDirectSound *pDirectSound; /* 0x49A070 */
extern int aiStreamVoiceFile[2]; /* 0x49A078 */
extern byte abMusicResumeData[22050]; /* 0x49A080 */
extern byte *apSfxData[281]; /* 0x49F6B0 */
extern uint nMusicResumePos; /* 0x49FB14 */
extern int iNextSfxBuffer; /* 0x49FB18 */
extern int bSoundWasOn; /* 0x49FB1C */
extern int iSfxVolume; /* 0x49FB20 */
extern int bMusicWasOn; /* 0x49FB24 */
extern IDirectSoundBuffer *pTestSoundBuffer; /* 0x49FB28 */
extern IDirectSoundBuffer *apSfxBuffers[8]; /* 0x49FB30 */
extern int iVoiceVolume; /* 0x49FB50 */
extern byte *pSfxFile; /* 0x49FB54 */
extern WINDOWPLACEMENT wndplBeforeFullscreen; /* 0x49FB60 */
extern E_ColorMode eDesktopColorMode; /* 0x49FB8C */
extern int iScriptFuncValue; /* 0x49FB90: In: accumulator when a script function is called. Out: its result, copied back into iScriptAcc */
extern GXObject *pScriptCreator; /* 0x49FB94: Object that ran the last CREATE command. The commands after it work on the new object until CREATE_DONE */
extern byte *pRezSequence; /* 0x49FB98 */
extern GXAniScript aBossScripts[46]; /* 0x49FBA0 */
extern int iWallHitPoints; /* 0x4A01E0 */
extern int bTileHitInFront; /* 0x4A01E4 */
extern int iWallHitY; /* 0x4A01E8 */
extern int iWallProbePoints; /* 0x4A01EC */
extern int bWallFirstProbeMissed; /* 0x4A01F0 */
extern char szPasswordEntry[12]; /* 0x4A0200 */
extern int bShowGuideBoxes; /* 0x4A0210 */
extern int bJumpPowerUp; /* 0x4A0214 */
extern int iPlayerSoundRequest; /* 0x4A0218 */
extern int bWalkGroundChecked; /* 0x4A021C */
extern int bLookupInputDone; /* 0x4A0220 */
extern E_POWERUP iActivatingPowerUp; /* 0x4A0224 */
extern int nJumpSparkleTimer; /* 0x4A0228 */
extern int bDrawFaceShadow; /* 0x4A022C */
extern int bPushInputDone; /* 0x4A0230 */
extern int iBreathElement; /* 0x4A0234 */
extern int bPowerUpAnimRunning; /* 0x4A0238 */
extern int bInvincibilityPowerUp; /* 0x4A023C */
extern int bStandInputDone; /* 0x4A0240 */
extern int bNoFaceGrab; /* 0x4A0244 */
extern int bBreathReady; /* 0x4A0248 */
extern int nPowerUpAnimTimer; /* 0x4A024C */
extern int iBreathSparkPos; /* 0x4A0250: Electric breath: place in the palette where the bright colours run (0-31). Also the step in aiCircleOffsets of a shaking effect that no breath uses */
extern int bPowerUpAnimPending; /* 0x4A0254 */
extern int iPowerUpAnimStep; /* 0x4A0258 */
extern int iPlayerFeetOffset; /* 0x4A025C */
extern int bIdleAfterRezIn; /* 0x4A0260 */
extern int bSpeedPowerUp; /* 0x4A0264 */
extern int iBreathColour; /* 0x4A0268 */
extern int iLevelSelectMenu; /* 0x4A026C */
extern short i16ParInterpDx; /* 0x4A0270 */
extern short i16ParInterpDy; /* 0x4A0272 */
extern PadButtons abPadHeld; /* 0x4A0280 */
extern PadButtons abPadPressed; /* 0x4A028F */
extern int iPadDirection; /* 0x4A02A0 */
extern int bSpinPlatforms; /* 0x4A02A8 */
extern uint uPadState; /* 0x4A02C8: All pad bits of this tick (before remapping): 1 left?, see RemapInputBits. Script global 11 */
extern uint uJumpHeld; /* 0x4A02CC: Jump button held. Script global 56: the springs use it for the higher jump */
extern int aiVoiceBufferSituation[2]; /* 0x4A02D0 */
extern char *pszLoadStatus; /* 0x4A02D8 */
extern int iBossTallyVariant; /* 0x4A02DC */
extern int iLevelVoiceSituation; /* 0x4A02E0 */
extern M1Tile aLevelTiles[700]; /* 0x4A02F0 */
extern int nCollideObjs; /* 0x4A23C0 */
extern int iScore; /* 0x4A23C4 */
extern int iBumperChain; /* 0x4A23C8 */
extern BumperFlash *apBumperFlash[4]; /* 0x4A23D0 */
extern GXLoadObject *apBreakableLoadData[4]; /* 0x4A23E0 */
extern GXLoadObject *pSandLoadData; /* 0x4A23F0 */
extern GXLoadObject *apMsgBoxLoadData[3]; /* 0x4A2400 */
extern GXLoadObject *pSplashLoadData; /* 0x4A2410 */
extern byte abLevelRemotes[144]; /* 0x4A2420 */
extern byte abBarRemoteFrame[144]; /* 0x4A24B0 */
extern E_LVPROGRESS abLevelProgress[144]; /* 0x4A2540 */
extern byte abBarRemote[144]; /* 0x4A25D0 */
extern uint auHeldRemotes[6]; /* 0x4A2660 */
extern byte abBarRemoteFrameDelay[144]; /* 0x4A2680 */
extern char abReachedCheckpoints[144]; /* 0x4A2710 */
extern GXObject *paGXObjects; /* 0x4A27A0 */
extern int nActiveObjects; /* 0x4A27A4 */
extern ListType lstVacantGXObjects; /* 0x4A27B0 */
extern int bBlockSwitch1; /* 0x4A27BC */
extern int nBlockSwitch1Flips; /* 0x4A27C0 */
extern int nBlockSwitch2Flips; /* 0x4A27C4 */
extern int bBlockSwitch3; /* 0x4A27C8 */
extern int bBlockSwitch2; /* 0x4A27CC */
extern int nBlockSwitch3Flips; /* 0x4A27D0 */
extern int bIntroduceAllImmediate; /* 0x4A27D4 */
extern uint uPadBitsSeen; /* 0x4A27D8 */
extern Controller *pControllers; /* 0x4A27DC */
extern uint uPadBits; /* 0x4A27E0 */
extern int iScriptGlobal87; /* 0x4A27E4: script global 87; no code reads it */
extern int bPausePressed; /* 0x4A27E8 */
extern int nPowerUpAnimFreeze; /* 0x4A27EC */
extern GXObject *pTouchedSolid; /* 0x4A27F0 */
extern int bGodMode; /* 0x4A27F4 */
extern int bPlayerLanded; /* 0x4A27F8 */
extern GXPlayer *pPlayer; /* 0x4A27FC */
extern int iLaunchYVel; /* 0x4A2800 */
extern int iLastPlayerState; /* 0x4A2804 */
extern int iFlies; /* 0x4A2808 */
extern int iStartDoorX; /* 0x4A280C */
extern int iStartDoorY; /* 0x4A2810 */
extern GXObject *pSolidContact1; /* 0x4A2814 */
extern int bMouthFull; /* 0x4A2818 */
extern int iHealthPoints; /* 0x4A281C: Old name: iHitPoints */
extern byte abFaceBottom[4]; /* 0x4A2820 */
extern int bSuction; /* 0x4A2824 */
extern int bLaunched; /* 0x4A2828 */
extern int iDoorPosX; /* 0x4A282C */
extern int iDoorPosY; /* 0x4A2830 */
extern int iSuctionY; /* 0x4A2834 */
extern GXObject *pMouthObject; /* 0x4A2838 */
extern int iTubeEntryDir; /* 0x4A283C */
extern int bHurtFreeze; /* 0x4A2840 */
extern int iSuctionX; /* 0x4A2844 */
extern byte abFaceLeft[4]; /* 0x4A2848 */
extern int bAltHitboxActive; /* 0x4A284C */
extern int bRestoreStoredPowerUp; /* 0x4A2850: Old name: bRestoreStoredBreath */
extern int nPlayerBubbles; /* 0x4A2854 */
extern int bPlayerOnFaceWall; /* 0x4A2858 */
extern int bSuctionPull; /* 0x4A285C */
extern int iTouchedSolidSide; /* 0x4A2860 */
extern GXObject *pClimbObject; /* 0x4A2864 */
extern byte abFaceRight[4]; /* 0x4A2868 */
extern byte abFaceTop[4]; /* 0x4A286C */
extern int bLaunchRequest; /* 0x4A2870 */
extern GXObject *pSolidContact0; /* 0x4A2874 */
extern int nHurtFreezeTimer; /* 0x4A2878 */
extern int iLaunchHoldFrames; /* 0x4A287C */
extern int bSuctionNear; /* 0x4A2880 */
extern int iLaunchXVel; /* 0x4A2884 */
extern GXObject *pEatenObject; /* 0x4A2888 */
extern int bGameDrawingDisabled; /* 0x4A288C */
extern int iBounceRequest; /* 0x4A2890 */
extern ListType alstActiveObjs[10]; /* 0x4A28A0 */
extern int bSavedVoiceEnabled; /* 0x4A2918 */
extern int bSavedSfxEnabled; /* 0x4A291C */
extern int bSavedMusicEnabled; /* 0x4A2920 */
extern int nFreeBlocks; /* 0x4A2924 */
extern int iPreservedPlayerY; /* 0x4A2928 */
extern int iPreservedPlayerX; /* 0x4A292C */
extern int iCamWindowYUnused; /* 0x4A2930: Written, never read */
extern GXObjecTableEntry *paObjectLoadDataTable; /* 0x4A2934 */
extern int iCamPlayerYOffset; /* 0x4A2938 */
extern int iParallaxX; /* 0x4A293C */
extern int iCameraShakeY; /* 0x4A2940 */
extern E_LEVEL iBonusFallbackLev; /* 0x4A2944 */
extern int bSkipLevelFadeIn; /* 0x4A2948 */
extern int iPaused; /* 0x4A294C */
extern uint uBackgroundColor; /* 0x4A2950 */
extern int bLevelLoaded; /* 0x4A2954 */
extern int bPlayingLoadScene; /* 0x4A2958 */
extern int bBannerShown; /* 0x4A295C */
extern int bWorldMapMode; /* 0x4A2960 */
extern E_LEVEL iCurrentLevel; /* 0x4A2964 */
extern void *pDemoPlaybackBuffer; /* 0x4A2968 */
extern int bLoadMapOnly; /* 0x4A296C */
extern E_APPSTATE iAppState; /* 0x4A2970 */
extern int iCameraXFloored; /* 0x4A2974 */
extern int iParallaxY; /* 0x4A2978 */
extern int iPrevCameraY; /* 0x4A297C */
extern int iIdleAnimsOverride; /* 0x4A2980 */
extern int iCamPlayerXOffset; /* 0x4A2984 */
extern int iCameraYFloored; /* 0x4A2988 */
extern int bWorldDirOpen; /* 0x4A298C */
extern M1Level *pLevData; /* 0x4A2990 */
extern int bBackgroundStatic; /* 0x4A2994 */
extern int abBonusEntered[7]; /* 0x4A29A0 */
extern M1Level mainLevel; /* 0x4A29C0: The level being played; pLevelBuffer points here */
extern CDIO_Directory worldDirectory; /* 0x4A29F0 */
extern int iPrevCameraX; /* 0x4A29FC */
extern int iUnusedMusicHandle; /* 0x4A2A00: Never written; passed to SND_StopMusic, which ignores it */
extern int bCameraFollowEnabled; /* 0x4A2A04 */
extern int iMusicPlaying; /* 0x4A2A08 */
extern int bPlayingDemo; /* 0x4A2A0C */
extern GXLoadObject *pIdleAnims; /* 0x4A2A10 */
extern int iLevelMusic; /* 0x4A2A14 */
extern int iBonusFallbackDoor; /* 0x4A2A18 */
extern int iCameraY; /* 0x4A2A1C */
extern int bTileDrawingDisabled; /* 0x4A2A20 */
extern int bObjDrawingEnabled; /* 0x4A2A24 */
extern int bLevelDirOpen; /* 0x4A2A28 */
extern int iBufferedCameraY; /* 0x4A2A2C */
extern int iCameraDeltaX; /* 0x4A2A30 */
extern int iCameraDeltaY; /* 0x4A2A34 */
extern int iCameraX; /* 0x4A2A38 */
extern int bInLevelSequence; /* 0x4A2A3C */
extern int bIntroducingObjectsLock; /* 0x4A2A40 */
extern M1Level loadSceneLevel; /* 0x4A2A50: Map part 5, shown while the real level loads; pLevel points here */
extern E_LEVEL iPrevLevel; /* 0x4A2A74 */
extern ObjectIntroTracker **apObjIntroLists; /* 0x4A2A78 */
extern E_EXITTRANS eExitTransition; /* 0x4A2A7C */
extern int bQuitGame; /* 0x4A2A80 */
extern int bGameThreadRunning; /* 0x4A2A84 */
extern int iLevelRespawnMusic; /* 0x4A2A88 */
extern byte bNewGameRequested; /* 0x4A2A8C */
extern int iCameraShakeX; /* 0x4A2A90 */
extern short i16CamHalfDY; /* 0x4A2A94 */
extern short i16CamHalfDX; /* 0x4A2A96 */
extern E_LEVEL iPlayingLevel; /* 0x4A2A98 */
extern int iBufferedCameraX; /* 0x4A2A9C */
extern int iBonusReturnDoor; /* 0x4A2AA0 */
extern CDIO_Directory levelDirectory; /* 0x4A2AB0 */
extern int bParallaxFollowsCamera; /* 0x4A2ABC */
extern int bInBonusLev; /* 0x4A2AC0 */
extern int bStartDemo; /* 0x4A2AC4 */
extern uint uTimer; /* 0x4A2AC8 */
extern int bParallaxEnabled; /* 0x4A2ACC */
extern int bIntroducingObjectsDisabled; /* 0x4A2AD0 */
extern GXLoadObject *pPlayerObjectLoadData; /* 0x4A2AD4 */
extern int iVoiceSituationOverride; /* 0x4A2AD8 */
extern uint *pPrimBufEnd; /* 0x4A2ADC */
extern uint *pPrimBufStart; /* 0x4A2AE0 */
extern uint *pPrimBufCursor; /* 0x4A2AE4 */
extern void **pDrawBlockList; /* 0x4A2AE8 */
extern int iTxtDrawY; /* 0x4A2AEC */
extern int iTxtDrawX; /* 0x4A2AF0 */
extern FONTType *pLoadedFontType; /* 0x4A2AF4 */
extern uchar u8FadeB; /* 0x4A2AF8 */
extern uchar u8FadeG; /* 0x4A2AF9 */
extern uchar u8FadeR; /* 0x4A2AFA */
extern uint uFadeRgb; /* 0x4A2AFC */
extern int bFading; /* 0x4A2B00 */
extern int iStaticPalette; /* 0x4A2B04: palette of the TV static background: 0, 1 or 2 (script global 62) */
extern int iDisplayBuffer; /* 0x4A2B08 */
extern uint *pBgCelTailA; /* 0x4A2B0C */
extern uint *pBgCelTailB; /* 0x4A2B10 */
extern uint *pCelListTailB; /* 0x4A2B14 */
extern uint *pCelListTailA; /* 0x4A2B18 */
extern VramUpload **pVramUploadTail; /* 0x4A2B1C */
extern ushort u16LastTPage; /* 0x4A2B20 */
extern int iDrawDstSkip; /* 0x4A2B24: Bytes from the end of a row to the next row */
extern int iTexUStep; /* 0x4A2B28: Texels per pixel, whole part */
extern uint uTexUStepFrac; /* 0x4A2B2C */
extern int iDrawSrcSkip; /* 0x4A2B30 */
extern int iTexVStep; /* 0x4A2B34: Bytes per row */
extern uint uTexVStepFrac; /* 0x4A2B38 */
extern byte *pTexRow; /* 0x4A2B3C */
extern uint uTexUStartFrac; /* 0x4A2B40 */
extern uchar aColorModTable[1024]; /* 0x4A2B50 */
extern int bGfxOpen; /* 0x4A2F50 */
extern ushort *pDrawDst; /* 0x4A2F54: Where the next pixel goes */
extern int iDrawU; /* 0x4A2F58 */
extern int iDrawV; /* 0x4A2F5C */
extern int iDrawX; /* 0x4A2F60 */
extern int iDrawY; /* 0x4A2F64 */
extern int iDrawXStep; /* 0x4A2F68: 2 or -2 bytes (mirrored) */
extern ushort *pDrawClut; /* 0x4A2F6C */
extern int iShadedClutId; /* 0x4A2F70 */
extern int iShadedClutB; /* 0x4A2F74 */
extern ushort *pTexPage; /* 0x4A2F78 */
extern int iShadedClutG; /* 0x4A2F7C */
extern int iShadedClutR; /* 0x4A2F80 */
extern uint uUnusedGpuValue; /* 0x4A2F84: Only ever set to 0 */
extern int nDrawH; /* 0x4A2F88 */
extern int nDrawW; /* 0x4A2F8C */
extern uchar iTexDepth; /* 0x4A2F90 */
extern ushort aShadedClut[512]; /* 0x4A2FA0 */
extern uint uUnusedBlendMode; /* 0x4A33A0: Set from DR_MODE, never read */
extern uint uTexUFrac; /* 0x4A33A4 */
extern uint uTexVFrac; /* 0x4A33A8 */
extern ushort *pVram; /* 0x4A33AC */


#endif
