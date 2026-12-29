#ifndef GEX_GLOBALS_H
#define GEX_GLOBALS_H

#include "gex_types.h"
#include "gex_functions.h"

extern int bInputActive;
extern InputRecording oInputRecording;
extern uint auLastPadBits[NUM_PADS]; /* the buttons that were down in the last tick */
extern GXLoadObject *apGraphicsNumbers[MAX_GRAPHICS_NUMBERS]; /* that scripts have in the accumulator or in a field */
extern int nGraphicsNumbers;
extern ushort aauLetterPluts[NUM_LETTER_PLUTS][NUM_PLUT_COLOURS]; /* TXT_MakeLetterPlut */
extern int iNextLetterPlut;
extern bool bPadMapSaved; /* the button assignment of the player is in abSavedPadMap, the menu has its own */
extern uint auRandomRing[RANDOM_RING]; /* UTL_Rand */
extern int iRandomOld;
extern int iRandomNew;
extern ushort aauScreens[2][SCREEN_HEIGHT * SCREEN_WIDTH];
extern uint aauScreenColours[2][NUM_PAL_ENTRIES]; /* each screen has its own table for the 32 levels of red, green and blue on the
   way to the TV: 0xRRGGBB, a fade changes it */
extern uint auBackgroundPage[VRAM_PAGE_WORDS]; /* one page of the video memory: the background that GFX_DrawBackground copies all over
   the screen */
extern int iObiIntroDistance; /* 0x728F8 */
extern int iObiRemoveDistance; /* 0x728FC */
extern CDIO_Directory *pWorldDirectory; /* 0x72900 */
extern CDIO_Directory *pLevelDirectory; /* 0x72904 */
extern M1Level *pLevelBuffer; /* 0x7292C */
extern M1Level *pLevel; /* 0x72954 */
extern int iAutoscrollSpeedX; /* 0x72978: Moves the camera sideways by itself; 0 = off, 0x7fffffff = camera stands still in x */
extern int iAutoscrollSpeedY; /* 0x7297C: Moves the camera up or down by itself; 0 = off, 0x7fffffff = camera stands still in y */
extern int iCamMaxXSpeed; /* 0x72980 */
extern int iCamMaxYSpeed; /* 0x72984 */
extern int aCamWindowXLeftDefault[2]; /* 0x729D0 */
extern int aCamWindowXRightDefault[2]; /* 0x729D8 */
extern int aCamWindowYDefault[2]; /* 0x729E0 */
extern int aCamWindowX[2]; /* 0x729E8 */
extern int aCamWindowY[2]; /* 0x729F0 */
extern int aCamWindowXMovingLeft[2]; /* 0x729FC */
extern int aCamWindowXMovingRight[2]; /* 0x72A04 */
extern int aCamWindowYMovingUp[2]; /* 0x72A0C */
extern int aCamWindowYMovingDown[2]; /* 0x72A14 */
extern int bPortalEffect; /* 0x72A1C */
extern int iPortalXScale; /* 0x72A20 */
extern int iPortalYScale; /* 0x72A24 */
extern int iPortalOffsetY; /* 0x72A38 */
extern int iMsgBoxStyle;
extern int bSfxEnabled; /* 0x72A50 */
extern int bVoiceEnabled; /* 0x72A54 */
extern int bMusicEnabled; /* 0x72A58 */
extern int bLevelSelectMode; /* 0x72A84 */
extern int nFixedLivesCnt; /* 0x72A8C */
extern int bInvincibilityCheatEnabled; /* 0x72A90 */
extern int iDemoIndex; /* 0x72AA4 */
extern E_GAMEMODE iGameMode; /* 0x72B10 */
extern E_LEVEL iLoadedLevel; /* 0x72B14 */
extern int bLoadScenesEnabled; /* 0x72B1C */
extern int bPauseAllowed; /* 0x72B2C */
extern int iFreezeTime; /* 0x72B34 */
extern int iDebugLevel; /* 0x72B68 */
extern byte abLevelSequence[68]; /* 0x72BC8 */
extern int bPlayerAutoWalk; /* 0x7C41C */
extern int iQueuedMusicTrack; /* 0x7C4C4 */
extern int bMusicTestPlaying; /* 0x7C4C8 */
extern uint uMenuTextColorPhase; /* 0x7C4F0 */
extern MusicTestEntry aMusicTest[20];
extern char *apszOffOn[2];
extern OptionsGexAnim aOptionsGexAnims[6]; /* 0x7C600 */
extern byte abSavedPadMap[5]; /* 0x7C660 */
extern uint auTextFlashPixc[11]; /* Fading in of menu text, one step every 4 frames */
extern int iTallyStepSpeed; /* 0x7C69C: 0x1999 = one step every 10 ticks */
extern int iTallyTopOffset;
extern int iTallyRemoteX; /* Remotes on the tally screen */
extern int iTallyRemoteY;
extern int iTallyRemoteStep;
extern int iTallyGexY; /* 0x7C6BC */
extern uint uMsgBoxRgb555; /* Colour of message boxes (was named ColorMode) */
extern uint uMsgBoxPixc; /* Blend setting of message boxes, bit 0x80 = half transparent */
extern int nMsgBoxGrowTicks;
extern char szFormatInt[3];
extern int aiDemoLevel[3]; /* 0x7C410 */
extern uint auInvincibilityPixc[68]; /* 0x78548: Transparency of the invincibility swirl, 8 ticks per entry, 0 = end: 66 x 8 ticks = 17.6 seconds */
extern uint auGhostPixc[8]; /* Transparency of the ghosts of the speed power-up, last one = newest */
extern ushort *apBreathColours[4]; /* 0x7876C: Colours of Gex while a breath is ready, by iBreathElement: 0 fire, 1 electric, 2 ice, 3 fourth breath (type 177). First 2 values = palette header, then one 15-bit colour per tick, 0xffff = start again */
extern E_LEVEL iExitDestLevel; /* 0x782CC */
extern int iDoorIdx; /* 0x782D0 */
extern int iStartDoorType; /* 0x782D4 */
extern int iExitRequest; /* 0x782D8 */
extern int iExitType; /* 0x782DC */
extern int iArrivalDoor; /* 0x782E0 */
extern E_LEVEL iScriptExitLevel; /* 0x782F8 */
extern int iScriptExitDoor; /* 0x782FC */
extern int iScriptExitType;
extern int nPawContainers; /* 0x78308 */
extern int nLives; /* 0x7830C */
extern int bResetPlayerScale; /* 0x7831C: 0 = Gex keeps his size, for the shrink ray in LV_SCIFI_SL71 */
extern int aiPlayerStateCamXSpeed[90]; /* 0x7877C */
extern int aiPlayerStateCamYSpeed[90]; /* 0x788E4 */
extern int aiPlayerStateCamXOffset[90]; /* 0x78A4C */
extern int aiPlayerStateYOffset[90]; /* 0x78BB4 */
extern int aiPlayerStateHurtGroup[90]; /* 0x78D1C: Animation drawn for each player state in the last 9 ticks of the short stop after a hit (60 standing, 61 running or in the air, 63 ducking, 70 background wall, 84 side wall) */
extern E_PSF auPlayerStateFlags[90]; /* 0x78E84 */
extern PlayerFunc *apfnPlayerStateBegin[90]; /* 0x78FEC */
extern PlayerFunc *apfnPlayerStateDoit[90]; /* 0x79154 */
extern char *apszPlayerState[90]; /* 0x792BC */
extern LevelInfo aLevelInfo[144]; /* 0x745E0 */
extern byte abPadDirection[16]; /* 0x72ED8 */
extern int iCamYState; /* 0x77E90 */
extern int iCamXSpeedIndex; /* 0x77F20 */
extern int iCamPlayerDyIndex; /* 0x77F44 */
extern int iCamPlayerDxIndex; /* 0x77F6C */
extern uint auCamSideWindowFlags[16]; /* 0x77F84 */
extern int bCamResetMovingWindows;
extern int nGhostInterval;
extern int aSidePlatCornerIn[16]; /* 0x79804 */
extern int aSidePlatCornerOut[16]; /* 0x79844 */
extern XYPair aSideSnapIn[16]; /* 0x79884 */
extern XYPair aSideSnapOut[16]; /* 0x79904 */
extern int aSideUTurnOrient[16]; /* 0x79984 */
extern int aSideIn45Steps[8][5]; /* 0x799C4 */
extern XYPair aSideIn45Rows[16]; /* 0x79A64 */
extern int aSideIn45Orient[16]; /* 0x79AE4 */
extern int aSideOut45Steps[8][5]; /* 0x79B24 */
extern XYPair aSideOut45Rows[16]; /* 0x79BC4 */
extern int aSideOut45Orient[16]; /* 0x79C44 */
extern XYPair aSideIn90Snap[16]; /* 0x79C84 */
extern int aSideIn90Steps[8][5]; /* 0x79D04 */
extern XYPair aSideIn90Rows[16]; /* 0x79DA4 */
extern int aSideIn90Orient[16]; /* 0x79E24 */
extern int aSideOut90Steps[8][5]; /* 0x79E64 */
extern XYPair aSideOut90Rows[16]; /* 0x79F04 */
extern int aSideOut90Orient[16]; /* 0x79F84 */
extern int aSideGetupX[6]; /* 0x79FC4 */
extern int aSideGetupY[6];
extern XYPair aSideStepDir[16]; /* 0x79FEC */
extern int aSideWallDir[16]; /* 0x7A06C */
extern FaceNudge aFaceSpinNudge[4]; /* 0x7A0B0 */
extern SideJumpDef aSideJump[16]; /* 0x7A0F0 */
extern int aRezPortalScale[14]; /* 0x7A1B0 */
extern byte abRemoteBit[8]; /* 0x7A1E8 */
extern int aRezInPortalScale[13];
extern TubeMove aTubeMove[4]; /* 0x7A220 */
extern int aiRandomVoiceSituation[7]; /* 0x7A274 */
extern SwirlFit aSwirlFit[5]; /* 0x7A290: Size and place of the invincibility swirl for each group of player states (auPlayerStateFlags >> 28) */
extern PowerUpAnimStep aPowerUpAnim[18]; /* 0x7A2E0: Activation sphere, one entry per tick: frame and size (16.16). Bit 0 of the size (entry 8, largest) = switch the power-up on. Frame -1 = end */
extern HsvShift aPowerUpSphereColour[10]; /* 0x7A370: Colour change of the activation sphere for power-ups 0-9 */
extern int aiCircleOffsets[33]; /* 0x7A3E8: 16 x,y pairs, one pixel round a circle; 0x80000000 = end */
extern uint uSphereBackPixc;
extern uint auFlashPixc[4]; /* 0x7A4B0: Blink after a hit: normal for 2 ticks, changed for 2 ticks */
extern int bGhostsKeepPose; /* 1 = the ghosts of the speed power-up show the old animation frames, 0 = the current one */
extern uint uSphereFrontPixc;
extern int nBubbleSpeedMin; /* 0x7A554 */
extern int nBubbleSpeedRange;
extern int nBubbleSpeedMinFast; /* 0x7A560 */
extern int nBubbleSpeedRangeFast; /* 0x7A55C */
extern int iBubbleFrame; /* 0x7A564 */
extern uint uBubblePixc; /* 0x7A568 */
extern int bScriptNoCrawl; /* 0x7302C */
extern int iScriptVar1; /* 0x73030: Free variable for scripts, 0 at the level start. Script global 31. 1 = a remote was taken (RemoteClid); also used by the zoom boss, the turtle and the Flatulator (16 = turn the slime) */
extern int iScriptVar2; /* 0x73034: Free variable for scripts, 0 at the level start. Script global 35. The loading screens and bosses use it as a phase */
extern int iScriptVar3; /* 0x73038: Free variable for scripts, 0 at the level start. Script global 36. Flatulator: 1 = cut the anvil rope */
extern int iScriptVar4; /* 0x7303C: Free variable for scripts, 0 at the level start. Script global 58. 1 = Gex swallowed something that is no power-up (PlayerSwallowEatenObject); phase of the drinking Flatulator */
extern uint uRemotePieces; /* 0x73040: Bonus stages won, one bit per world (1, 2, 4, 8, 16); saved in the password. All 5 = Planet X remote (MapPlayerInit). Script global 84, GLBL_REMOTEBITS in the script messages */
extern ObjectFunc *apfnScriptDoits[4]; /* 0x73044: Choices of the script function SetDoitRoutine */
extern ObjectClidFunc *apfnScriptClids[4]; /* 0x73054: Choices of SetClidRoutine: 0 script object, 1 power-up, 2 platform, 3 platform with script events */
extern ObjectFunc *apfnScriptDraws[4]; /* 0x73064: Choices of SetDrawRoutine: 0 script object, 1 with parent offset, 2 burning */
extern ObjectPairFunc *apfnScriptClidChecks[4]; /* 0x73088: Choices of SetCLIDCheckRoutine: 0 normal, 1 angle, 2 funky angle */
extern ScriptFunc *apfnScriptFuncs[86]; /* 0x73094: Script functions, called by the command SOP_FUNC <16-bit number>. Numbers: enum E_SFUNC. Each gets the script position after the number, reads its arguments and returns the new position. */
extern int iMinLandingDist; /* 0x74B40 */
extern int nRemoteFrameTicks; /* 0x7AB2C */
extern int nVideoTapeFrameTicks; /* 0x7AB30 */
extern int nRemoteSparkTicks;
extern int nRemoteSparkSpread; /* 0x7AB38 */
extern int iRemoteSparkXVel;
extern int iRemoteSparkYVel;
extern int aiCameraFlashScales[7]; /* 0x7AB60 */
extern int nCameraDoorFrameTicks; /* 0x7AB7C */
extern byte abRemoteKindBit[3]; /* 0x7AB80 */
extern IntPoint aBreakCornerOffset[12]; /* 0x7CA88 */
extern int aiBreakPieceXVel[9]; /* 0x7CAE8 */
extern int aiBreakPieceYVel[9]; /* 0x7CB0C */
extern int iBreakPieceYAccl; /* 0x7CB30 */
extern int iBreakPieceWork0; /* 0x7CB34 */
extern int nBumperFlashFrames; /* 0x7C058 */
extern IntPoint aBumperTileOffset[16]; /* 0x7C05C */
extern int aiBumperSwapCount[24]; /* 0x7C0DC */
extern IntPoint aBumperOtherHalf[3]; /* 0x7C13C */
extern GXObject *pHudObject; /* 0x7ABFC: Old name: pPauseTrailObject */
extern int iBonusCountdownClock; /* 0x7AC04 */
extern int nBonusScore; /* 0x7AC08: Bonus stage: things collected or hit so far. Script global 66 */
extern int iBonusState; /* 0x7AC0C: Bonus stage: 0 none, 1 intro, 2 running, 3 time up, 4 won/over. Script global 67 */
extern int nBonusGoal; /* 0x7AC10: Bonus stage: number needed. Script global 68 */
extern uint auBreathIconPixc[17]; /* 0x7AC28: Blinking of the breath icon in the HUD, 0 = start again */
extern uint auScorePopupPixc[23]; /* 0x7AC70: Fading of the score popup, one step every 2 ticks, 0 = end */
extern char szFormatNumber[4];
extern E_POWERUP iPowerUp; /* 0x7A688 */
extern E_POWERUP aiStoredPowerUp[3]; /* 0x7A68C: Old name: aiStoredBreath */
extern int iPawTrailStep; /* Old name: iPauseTrailStep */
extern int iPawTrailSideOffset; /* Old name: iPauseTrailSideOffset */
extern int iPawTrailScale; /* Old name: iPauseTrailScale */
extern int nPawTrailStepFrames; /* 0x7A6E8: Old name: nPauseTrailStepFrames */
extern uint auPawTrailPixc[9]; /* 0x7A784: Old name: auPauseTrailPixc */
extern int bPauseScreenFirstFrame; /* 0x7A7A8 */
extern int bPauseScreenExit; /* 0x7A7AC */
extern uint aCldClassMask[12]; /* 0x771C8 */
extern char szErrOutOfCollisionObjects[26];
extern int aiTallyMusicByWorld[10]; /* 0x72F78 */
extern int aiGameOverMusicByWorld[10];
extern int aiDemoFile[4]; /* 0x72FC0 */
extern int aiBossTallyVoice[4];
extern int aiTallyVoiceByWorld[10];
extern int aiBossTallyIdleAnims[4];
extern int aiTallyIdleAnimsByWorld[9]; /* 0x73008 */
extern char szFmtLoadStatus[4];
extern int nVoiceCooldownReset; /* 0x773EC */
extern ushort apVoiceSituationClips_0[5]; /* 0x7740C */
extern ushort apVoiceSituationClips_1[5]; /* 0x77418 */
extern ushort apVoiceSituationClips_2[3]; /* 0x77424 */
extern ushort apVoiceSituationClips_3[5]; /* 0x7742C */
extern ushort apVoiceSituationClips_4[5]; /* 0x77438 */
extern ushort apVoiceSituationClips_5[5]; /* 0x77444 */
extern ushort apVoiceSituationClips_6[8]; /* 0x77450 */
extern ushort apVoiceSituationClips_7[3]; /* 0x77460 */
extern ushort apVoiceSituationClips_8[9]; /* 0x77468 */
extern ushort apVoiceSituationClips_9[8]; /* 0x7747C */
extern ushort apVoiceSituationClips_10[7]; /* 0x7748C */
extern ushort apVoiceSituationClips_11[6]; /* 0x7749C */
extern ushort apVoiceSituationClips_12[9]; /* 0x774A8 */
extern ushort apVoiceSituationClips_13[1]; /* 0x774BC */
extern ushort apVoiceSituationClips_14[6]; /* 0x774C0 */
extern ushort apVoiceSituationClips_15[8]; /* 0x774CC */
extern ushort apVoiceSituationClips_16[4]; /* 0x774DC */
extern ushort apVoiceSituationClips_17[1]; /* 0x774E4 */
extern ushort apVoiceSituationClips_18[6]; /* 0x774E8 */
extern ushort apVoiceSituationClips_19[10]; /* 0x774F4 */
extern ushort apVoiceSituationClips_20[6]; /* 0x77508 */
extern ushort apVoiceSituationClips_21[9]; /* 0x77514 */
extern ushort apVoiceSituationClips_22[7]; /* 0x77528 */
extern ushort apVoiceSituationClips_23[8]; /* 0x77538 */
extern ushort apVoiceSituationClips_24[5]; /* 0x77548 */
extern ushort apVoiceSituationClips_25[7]; /* 0x77554 */
extern ushort apVoiceSituationClips_26[8]; /* 0x77564 */
extern ushort apVoiceSituationClips_27[5]; /* 0x77574 */
extern ushort apVoiceSituationClips_28[5]; /* 0x77580 */
extern ushort apVoiceSituationClips_29[7]; /* 0x7758C */
extern ushort apVoiceSituationClips_30[6]; /* 0x7759C */
extern ushort apVoiceSituationClips_31[7]; /* 0x775A8 */
extern ushort apVoiceSituationClips_32[10]; /* 0x775B8 */
extern ushort apVoiceSituationClips_33[8]; /* 0x775CC */
extern ushort apVoiceSituationClips_34[5]; /* 0x775DC */
extern ushort apVoiceSituationClips_35[9]; /* 0x775E8 */
extern ushort apVoiceSituationClips_36[6]; /* 0x775FC */
extern ushort apVoiceSituationClips_37[3]; /* 0x77608 */
extern ushort apVoiceSituationClips_84[4]; /* 0x77610 */
extern ushort apVoiceSituationClips_38[8]; /* 0x77618 */
extern ushort apVoiceSituationClips_39[9]; /* 0x77628 */
extern ushort apVoiceSituationClips_40[7]; /* 0x7763C */
extern ushort apVoiceSituationClips_41[6]; /* 0x7764C */
extern ushort apVoiceSituationClips_42[6]; /* 0x77658 */
extern ushort apVoiceSituationClips_43[7]; /* 0x77664 */
extern ushort apVoiceSituationClips_44[4]; /* 0x77674 */
extern ushort apVoiceSituationClips_85[3]; /* 0x7767C */
extern ushort apVoiceSituationClips_45[5]; /* 0x77684 */
extern ushort apVoiceSituationClips_46[6]; /* 0x77690 */
extern ushort apVoiceSituationClips_47[4]; /* 0x7769C */
extern ushort apVoiceSituationClips_48[7]; /* 0x776A4 */
extern ushort apVoiceSituationClips_49[6]; /* 0x776B4 */
extern ushort apVoiceSituationClips_50[7]; /* 0x776C0 */
extern ushort apVoiceSituationClips_51[7]; /* 0x776D0 */
extern ushort apVoiceSituationClips_52[7]; /* 0x776E0 */
extern ushort apVoiceSituationClips_86[3]; /* 0x776F0 */
extern ushort apVoiceSituationClips_53[5]; /* 0x776F8 */
extern ushort apVoiceSituationClips_54[7]; /* 0x77704 */
extern ushort apVoiceSituationClips_55[4]; /* 0x77714 */
extern ushort apVoiceSituationClips_87[4]; /* 0x7771C */
extern ushort apVoiceSituationClips_56[10]; /* 0x77724 */
extern ushort apVoiceSituationClips_57[10]; /* 0x77738 */
extern ushort apVoiceSituationClips_58[6]; /* 0x7774C */
extern ushort apVoiceSituationClips_59[6]; /* 0x77758 */
extern ushort apVoiceSituationClips_60[1]; /* 0x77764 */
extern ushort apVoiceSituationClips_61[8]; /* 0x77768 */
extern ushort apVoiceSituationClips_62[7]; /* 0x77778 */
extern ushort apVoiceSituationClips_63[5]; /* 0x77788 */
extern ushort apVoiceSituationClips_64[10]; /* 0x77794 */
extern ushort apVoiceSituationClips_65[9]; /* 0x777A8 */
extern ushort apVoiceSituationClips_66[9]; /* 0x777BC */
extern ushort apVoiceSituationClips_88[3]; /* 0x777D0 */
extern ushort apVoiceSituationClips_89[2]; /* 0x777D8 */
extern ushort apVoiceSituationClips_67[8]; /* 0x777DC */
extern ushort apVoiceSituationClips_68[6]; /* 0x777EC */
extern ushort apVoiceSituationClips_69[8]; /* 0x777F8 */
extern ushort apVoiceSituationClips_70[5]; /* 0x77808 */
extern ushort apVoiceSituationClips_71[5]; /* 0x77814 */
extern ushort apVoiceSituationClips_72[6]; /* 0x77820 */
extern ushort apVoiceSituationClips_73[7]; /* 0x7782C */
extern ushort apVoiceSituationClips_90[5]; /* 0x7783C */
extern ushort apVoiceSituationClips_74[9]; /* 0x77848 */
extern ushort apVoiceSituationClips_91[7]; /* 0x7785C */
extern ushort apVoiceSituationClips_75[6]; /* 0x7786C */
extern ushort apVoiceSituationClips_76[6]; /* 0x77878 */
extern ushort apVoiceSituationClips_77[6]; /* 0x77884 */
extern ushort apVoiceSituationClips_78[7]; /* 0x77890 */
extern ushort apVoiceSituationClips_79[8]; /* 0x778A0 */
extern ushort apVoiceSituationClips_80[7]; /* 0x778B0 */
extern ushort apVoiceSituationClips_81[9]; /* 0x778C0 */
extern ushort apVoiceSituationClips_82[7]; /* 0x778D4 */
extern ushort apVoiceSituationClips_83[9]; /* 0x778E4 */
extern ushort apVoiceSituationClips_92[6]; /* 0x778F8 */
extern ushort apVoiceSituationClips_93[4]; /* 0x77904 */
extern ushort apVoiceSituationClips_94[3]; /* 0x7790C */
extern ushort apVoiceSituationClips_95[2]; /* 0x77914 */
extern ushort apVoiceSituationClips_96[3]; /* 0x77918 */
extern ushort apVoiceSituationClips_97[3]; /* 0x77920 */
extern ushort apVoiceSituationClips_98[3]; /* 0x77928 */
extern ushort apVoiceSituationClips_99[5]; /* 0x77930 */
extern ushort apVoiceSituationClips_100[3]; /* 0x7793C */
extern ushort apVoiceSituationClips_101[3]; /* 0x77944 */
extern ushort apVoiceSituationClips_102[3]; /* 0x7794C */
extern ushort apVoiceSituationClips_103[3]; /* 0x77954 */
extern ushort apVoiceSituationClips_104[6]; /* 0x7795C */
extern ushort apVoiceSituationClips_105[2]; /* 0x77968 */
extern ushort apVoiceSituationClips_106[2]; /* 0x7796C */
extern ushort apVoiceSituationClips_107[2]; /* 0x77970 */
extern ushort apVoiceSituationClips_108[2]; /* 0x77974 */
extern ushort apVoiceSituationClips_114[2]; /* 0x77978 */
extern ushort apVoiceSituationClips_115[2]; /* 0x7797C */
extern ushort apVoiceSituationClips_116[2]; /* 0x77980 */
extern ushort apVoiceSituationClips_109[5]; /* 0x77984 */
extern ushort apVoiceSituationClips_110[3]; /* 0x77990 */
extern ushort apVoiceSituationClips_111[4]; /* 0x77998 */
extern ushort apVoiceSituationClips_112[4]; /* 0x779A0 */
extern ushort apVoiceSituationClips_113[5]; /* 0x779A8 */
extern ushort *apVoiceSituationClips[119]; /* 0x779B4 */
extern byte abPadMap[12]; /* 0x72EA4 */
extern LevelSelectEntry aLevelSelectPlanetX[11];
extern LevelSelectEntry aLevelSelectMain[71]; /* ends with a NULL name */
extern int anLevelSelectRows[2]; /* 0x735B0 */
extern LevelSelectEntry *apLevelSelectLists[2]; /* 0x735B8 */
extern int aiSinQuarter[65]; /* 0x7720C */
extern int iAirMaxXVel; /* 0x78070 */
extern int iRunAirMaxXVel; /* 0x78074 */
extern int bBouncePowerUp; /* 0x7837C */
extern int nPowerUpAnimStepTicks;
extern E_POWERUP iBreathPowerUp; /* 0x78398 */
extern int aiSurfaceDirections[4]; /* 0x79424 */
extern int iBubbleYAccl;
extern int iBubbleRiseSpeed; /* 0x79440 */
extern int iBubbleXFriction;
extern int iBubbleDriftSpeed;
extern int nBubbleDriftRange;
extern int nBubbleDriftMin;
extern IntPoint aFacingTileOffset[16]; /* 0x79464 */
extern uint auCrushSides[16]; /* 0x794E8: [mirrored * 8 + angle / 0x20] */
extern const Direction aDirections[8]; /* clockwise from up, index: angle in steps of 45 degrees */
extern CrawlProbe aCrawlProbes[16]; /* 0x79528 */
extern ProjectileAim aSideTongueAim[16]; /* 0x795E8: 16 entries: direction of a shot from a side wall, by orientation */
extern ProjectileAim aSideTongue90Aim[16]; /* 0x796A8: 16 entries: same with the tongue pointing away from the wall */
extern XYPair aFaceTongueAim[4]; /* 0x79768: Direction of a shot from the background wall, by angle */
extern int aBreathSpeed[4]; /* 0x79788 */
extern int aBreathObjectType[4]; /* 0x79798 */
extern int aBreathSound[4]; /* 0x797A8 */
extern int aBreathSpread[3]; /* 0x797B8 */
extern byte aIdleAnimParts[16]; /* 0x797CC */
extern int aTurnFrames[7]; /* 0x797E4 */
extern int aiCoarseAngles[16]; /* 0x72DA8: Angles for UTL_CoarseAngle, 256 = full turn, 16.16. Index: bit 0 right, 1 down, 2 more sideways than up/down, 3 almost straight */
extern int iRezDomeState; /* 0x7C714: The Rez dome of the map: -1 closed (Rezopolis not open yet), 1 opens now (it explodes), 0 open. Script global 57 */
extern uint auTvBlinkPixc[2];
extern int aiTvPicFirstFrame[11]; /* 0x7C744 */
extern int anTvPicFrames[12]; /* 0x7C770 */
extern int aiTvBurstFirstFrameBig[10];
extern int aiTvBurstFirstFrameSmall[10];
extern int anTvBurstFramesBig[10];
extern int anTvBurstFramesSmall[10];
extern int aiTvSounds[9]; /* 0x7C830 */
extern int iMapJumpYVel; /* 0x7C858 */
extern byte abRemoteKindProgressBit[3]; /* 0x7C89C */
extern byte abRemoteBarGroup[24]; /* 0x7C96C */
extern IntPoint aLaserHalfWidth[8]; /* 0x7C984 */
extern uint auLaserPixc[8]; /* 0x7C9C4 */
extern int nMapWarpTicks;
extern int iMapJumpY; /* 0x7CA58 */
extern int iMapWarpScale;
extern M1Block blkOffMapLeft; /* 0x74A7C */
extern M1Block blkOffMapRight; /* 0x74A8C */
extern M1Block blkOffMapAbove; /* 0x74A9C */
extern M1Block blkOffMapBelow; /* 0x74AAC */
extern BumperBounce aBumperVertBounce[4]; /* 0x74ABC */
extern BumperBounce aBumperWallBounce[4]; /* 0x74AEC */
extern int iWhackStarScaleStep; /* 0x773A0 */
extern int nWhackStarTicks; /* 0x773A4 */
extern int iBossLastState; /* 0x7BF50 */
extern GXObject *pRezArenaPart; /* 0x7BC98 */
extern byte bRezTurretRightAsked; /* 0x7BC9C */
extern byte bRezTurretLeftAsked; /* 0x7BCA0 */
extern byte bRezTurretLeftNext;
extern byte bRezTurretRightNext;
extern int aiHoverOffsetY[10]; /* 0x7BCA4: height steps of floating things in the Rez arena, one every 3 ticks */
extern int iZoom; /* 0x7BCFC */
extern int iZoomCentreX; /* 0x7BD00 */
extern int iZoomCentreY; /* 0x7BD04 */
extern int iZoomShiftX; /* 0x7BD08 */
extern int iZoomShiftY; /* 0x7BD0C */
extern E_REZCMD iZoomCamMode; /* 0x7BF20 */
extern int iZoomMin; /* 0x7BF24 */
extern int iZoomMax; /* 0x7BF28 */
extern int bScriptVar1Counts; /* 0x7BF2C */
extern int bScriptVar2Counts; /* 0x7BF30 */
extern int bRezBeamOn; /* 0x7BF34 */
extern int bRezPadLocked; /* 0x7BF48 */
extern int bRezTurretHit; /* 0x7BF4C */
extern int nRezWaitTicks; /* 0x7BF78 */
extern int nRezTicks; /* 0x7BF7C */
extern int nRezPartTicks; /* 0x7BF80 */
extern int iBreathLookBack;
extern ushort *apBurnPalettes[2]; /* 0x77CC4 */
extern ushort auShockPlutWhite[NUM_PLUT_COLOURS];
extern ushort auShockPlutBlack[NUM_PLUT_COLOURS];
extern IntPoint aIceShardVel[15]; /* 0x77D48 */
extern ushort auFrozenPlut[NUM_PLUT_COLOURS];
extern IcePiece aIcePieces[8]; /* 0x77E04 */
extern CollideInfo *pScriptClidArg; /* 0x7ACCC */
extern char *apszScriptEventNames[27]; /* 0x7ACDC */
extern int nPulseTicks; /* 0x7ADA8 */
extern int iPulseStep; /* 0x7ADAC */
extern PlatFunc *apfnPlatformStateInit[3]; /* 0x7A578 */
extern PlatFunc *apfnPlatformState[3]; /* 0x7A584 */
extern int aiPlatformSide[32]; /* 0x7A594 */
extern int iPowerUpFeetOffset; /* 0x7A614 */
extern int iPowerUpBounce; /* 0x7A61C: new speed after landing = this - fall speed */
extern int iPowerUpMinBounce; /* 0x7A620 */
extern int iPowerUpGravity; /* 0x7A624 */
extern int iPowerUpMaxFall; /* 0x7A628 */
extern int iPowerUpShellSpeed; /* 0x7A62C */
extern int iPowerUpSpin; /* 0x7A630 */
extern int iPowerUpPopSpeed; /* 0x7A634 */
extern uint uPowerUpShellPixc;
extern uint uPowerUpGlowPixcA;
extern uint uPowerUpGlowPixcB;
extern int bPopAllPowerUps; /* 0x7A644 */
extern int bPowerUpsFollowCamera; /* 0x7A648 */
extern int aiPowerUpColour[12]; /* 0x7A64C */
extern int *apScriptGlobals[89]; /* Game variables that scripts can read and write (commands LD_GLOBAL and ST_GLOBAL, function GetGlobalArrayValue). The 3DO messages call them GLBL_... */
extern TileData aTileAttributes[126]; /* 0x73620 */
extern uint auRezFade[12]; /* 0x77354: darkening for each step of rezzing in and out; read forwards and backwards */
extern E_KFBossState eKFBossState; /* 0x7BF90 */
extern int iTurtleHeadAttackTimer; /* 0x7BF94 */
extern int iTurtlePath; /* 0x7BF98 */
extern int iTurtleReachX; /* 0x7BF9C */
extern int iTurtleReachY; /* 0x7BFA0 */
extern int aiTurtleReachX[5]; /* 0x7BFCC */
extern int aiTurtleReachY[5]; /* 0x7BFE0 */
extern int iTurtleNextPath; /* 0x7BFF4 */
extern int nTurtleAttacks; /* 0x7BFF8 */
extern GXObjectData aObjectTypeTable[401]; /* 0x74B5C */
extern ScriptEventTest *apfnScriptEvents[27]; /* 0x770F4: Tests of the script events 1-26 (E_SEVENT), called once a tick by SCRIPT_RunObjectScripts. The tests of 1, 13, 16, 18, 19 (collisions) and 26 are always 0: ScriptObjClid and ScriptObjInit run those. */
extern int aiTableAngles[289]; /* 0x7ADF0 */
extern int aiTableDistances[289]; /* 0x7B274 */
extern IntPoint aSunSnakeHoles[100]; /* 0x7B6F8: x, y of the holes in the wall, in tiles, sorted by y */
extern int aiSnakeHeadFrames[10]; /* 0x7BAF8 */
extern int aiSnakeBodyFrames[10]; /* 0x7BB20 */
extern int aiSnakeTailFrames[10]; /* 0x7BB48 */
extern int aiSnakeWingFrames[10]; /* 0x7BB70 */
extern int nSunSnakeCameraTicks; /* 0x7BC7C */
extern int nSunSnakeWaitTicks; /* 0x7BC84 */
extern int bLightningWhite; /* 0x773D0 */
extern int bRedPulseUp; /* 0x773D8 */
extern int iRainDensity; /* 0x773DC */
extern int nTubeFrameStepA; /* 0x7BFFC */
extern int nTubeFrameStepB; /* 0x7C000 */
extern int aiSuctionTubeAngles[8]; /* 0x7C004 */
extern IntPoint aTubeSuctionOffset[4]; /* 0x7C024 */
extern int iSkullRadius; /* 0x7C190 */
extern int bSkullTiltGrows; /* 0x7C194 */
extern int iSkullTilt; /* 0x7C198 */
extern int nWheelFrameTicks; /* 0x7C1D4 */
extern uint uStaticNoiseSeed; /* 0x7325C */
extern int uWipeColour; /* 0x732A8 */
extern int iWipeEase;
extern int uShrinkColour; /* 0x732F8 */
extern int iShrinkEase;
extern int iGexSpinSpeed;
extern int iGexZoomEnd;
extern int iGexZoomStart;
extern int iGexZoomScale;
extern int iGexZoomStep;
extern ushort auStaticPlut[16]; /* 0x77170: moving greys of the static effect (OB2_REZZIFY) */
extern int iLevelStartGameMode; /* 0x72B88 */
extern int bSceneUninitialized; /* 0x72B80 */
extern int nObjIntroListsCnt; /* 0x72B84 */
extern int bGXDataLoading; /* 0x72B7C */
extern LevelPart *pGXDataPart; /* 0x72B74 */
extern int nOptionsVoiceTimer; /* 0x7C4E0 */
extern int iOptionsLastVoice; /* 0x7C698 */
extern int iTitleBlink; /* 0x7C260 */
extern int nTitleIdleTicks;
extern int aCamXSpeedHistory[32]; /* 0x829B4 */
extern E_CAMMODE iCamMode; /* 0x77E84 */
extern PlayerState iCamPlayerState; /* 0x77E88 */
extern int iCamXSpeedSum; /* 0x77F28 */
extern int iCamPlayerDySum; /* 0x77F40 */
extern int iCamYSpeedSum; /* 0x77F2C */
extern int iCamTargetX; /* 0x77F30 */
extern int iCamPlayerDxSum; /* 0x77F68 */
extern int iCamTargetY; /* 0x77F34 */
extern int aCamPlayerDxHistory[8]; /* 0x77F48 */
extern int aCamPlayerDyHistory[2]; /* 0x77F38 */
extern int iCamSideOrient; /* 0x77F80 */
extern int iCamYSpeedIndex; /* 0x77F24 */
extern int iCamSideOrientDelay; /* 0x77F7C */
extern int aCamYSpeedHistory[32]; /* 0x82A34 */
extern GXObject *pCamPlayerPlatform; /* 0x77E8C */
extern int iNextGhost; /* 0x783B0 */
extern GXLoadObject *apGhostLoadData[8]; /* 0x784B4 */
extern int bThrowOutBonusLev; /* 0x78500 */
extern int iPlayerPuffTimer; /* 0x784F0 */
extern int iBubbleFrameGroup; /* 0x7A550 */
extern int nGhostTimer; /* 0x783A0 */
extern int nSpeedPowerUpTicks; /* 0x783A8: Ticks left of the speed power-up, starts at 600 (20 seconds) */
extern int nGhosts; /* 0x783AC */
extern int bBouncedOffObject; /* 0x784FC */
extern int nInvincibilityTicks; /* 0x784E0 */
extern int aiGhostFrameIndex[8]; /* 0x78414 */
extern int nRandomVoiceTimer; /* 0x78364 */
extern int iInvincibilityPhase; /* 0x784E4: Index in auInvincibilityPixc; the power-up ends at the 0 entry */
extern int iFaceSpinAngle; /* 0x7A0AC */
extern GXObject *pAttackHitbox0; /* 0x78298 */
extern GXObject *pAttackHitbox1; /* 0x7829C */
extern int iSwirlFrame; /* 0x784E8 */
extern ushort auBreathPlut[NUM_PLUT_COLOURS]; /* 0x7A4C4: Copy of the palette of Gex, changed every tick while a breath is ready */
extern GXObject *pAltHitbox0; /* 0x782A0 */
extern GXObject *pAltHitbox1; /* 0x782A4 */
extern ushort auSphereFrontPlut[NUM_PLUT_COLOURS]; /* 0x7A508 */
extern int nPlayerPuffs; /* 0x784EC */
extern ushort auSphereBackPlut[NUM_PLUT_COLOURS]; /* 0x7A46C */
extern int aiGhostAngle[8]; /* 0x78454 */
extern int aiGhostFrameGroup[8]; /* 0x78434 */
extern int aiGhostY[8]; /* 0x783D4 */
extern int aiGhostX[8]; /* 0x783B4 */
extern E_OB aeGhostFlags[8]; /* 0x783F4 */
extern int iBubbleFrameIndex; /* 0x7A54C */
extern int bCameraFlash; /* 0x7AB5C */
extern int bBumperFlashFinishing; /* 0x7C15C */
extern int aiStoredIconAngle[3]; /* 0x7AC18 */
extern int iBreathIconAngle; /* 0x7AC24 */
extern int iBreathIconPixc; /* 0x7AC6C */
extern int iHudFlyFrame; /* 0x7AC14 */
extern int iPawTrailHead; /* 0x7A780: Old name: iPauseTrailHead */
extern int bPawTrailSide; /* 0x7A6DC: Old name: bPauseTrailSide */
extern int aiPawTrailY[9]; /* 0x7A710: Old name: aiPauseTrailY */
extern int aiPawTrailX[9]; /* 0x7A6EC: Old name: aiPauseTrailX */
extern int aiPawTrailAngle[9]; /* 0x7A734: Old name: aiPauseTrailAngle */
extern int iPawTrailX; /* 0x7A6C0: Old name: iPauseTrailX */
extern int iPawTrailY; /* 0x7A6C4: Old name: iPauseTrailY */
extern uint auPawTrailFlags[9]; /* 0x7A758: Old name: auPauseTrailFlags */
extern int nPawTrailTimer; /* 0x7A6E4: Old name: nPauseTrailTimer */
extern int nPawTrailLen; /* 0x7A77C: Old name: nPauseTrailLen */
extern int iPawTrailDrawX; /* 0x7A6C8: Old name: iPauseTrailDrawX */
extern int iPawTrailDrawY; /* 0x7A6CC: Old name: iPauseTrailDrawY */
extern int iPawTrailAngle; /* 0x7A6D0: Old name: iPauseTrailAngle */
extern ListType lstPendingClo; /* 0x771AC */
extern ListType alstCloByClass[12];
extern ListType lstInactiveCollisionObjs; /* 0x771A0 */
extern M1TileAnims aTileAnims[64]; /* 0x82124 */
extern int iLevelLoadStep; /* 0x72F68 */
extern E_LEVEL iLoadingLevel; /* 0x72F6C */
extern int iVoiceLoadingSituation; /* 0x773F4 */
extern int nVoiceCandidates; /* 0x773E4 */
extern int nVoiceCooldown; /* 0x773E8 */
extern int bVoiceLoading; /* 0x773F0 */
extern int bVoiceSituationChanged; /* 0x77404 */
extern int iVoiceCandidateHead; /* 0x773E0 */
extern int aiVoiceCandidateFile[32]; /* 0x828B4 */
extern int aiVoiceCandidateSituation[32]; /* 0x82934 */
extern int bVoicePlaying; /* 0x77400 */
extern int iVoiceSituation; /* 0x77408 */
extern int bIdleAnimsLoading; /* 0x77168 */
extern int iIdleAnimsPart; /* 0x7716C */
extern LevelPart *pIdleAnimsPart; /* 0x77160 */
extern ParallaxSlot aParallaxSlots[8]; /* 0x735C0 */
extern int iLevelSelectRow; /* 0x7331C */
extern int iBreathSpread; /* 0x797C4 */
extern int iFaceTurnTarget; /* 0x797DC */
extern uint uConveyorTimer; /* 0x79454 */
extern uint uInWaterTimer; /* 0x79434 */
extern int iWallHitXVel; /* 0x784F8 */
extern int bWallAhead; /* 0x784F4 */
extern GXPlayer *pWaterCheckPlayer; /* 0x79438: PlayerInWater: Gex as he was at the last check; with uInWaterTimer, so that the check runs once per tick */
extern GXPlayer *pConveyorPlayer; /* 0x79458: PlayerApplyConveyors: same as pWaterCheckPlayer, with uConveyorTimer */
extern uint uClimbObjectTick; /* 0x794E4: uTimer when Gex was last moved with pClimbObject: only once per tick, also with the speed power-up */
extern int bLandedOnTile; /* 0x78508 */
extern int bTurnErrorContinue; /* 0x79800 */
extern int bOnConveyor; /* 0x7945C */
extern uint uFacePlatformTimer; /* 0x797C8 */
extern uint uRandomSeed; /* 0x72D98 */
extern uint uRandomSeed32; /* 0x72D94 */
extern int bGuideTurnOnTvShown; /* 0x7C8A0 */
extern IntPoint aMapTrail[4]; /* 0x7C6F4 */
extern int iMapWarpState; /* 0x7C9EC */
extern int iMapWarpTv; /* 0x7C9F0 */
extern int bMapJumpingIn; /* 0x7CA54 */
extern int nMapJumpTicks; /* 0x7CA04 */
extern int bGuideControlsShown; /* 0x7C8A4 */
extern int nMapWarpTimer; /* 0x7C9F4 */
extern int iBarScrollFrame; /* 0x7C85C */
extern int iMapJumpScaleStep; /* 0x7CA00 */
extern int iMapPathStartX; /* 0x7C728 */
extern int iMapPathStartY; /* 0x7C72C */
extern int bGuideEnterLevelShown; /* 0x7C9FC */
extern int nMapPathPointsPerTick; /* 0x7C724 */
extern int bMapPlayerPlaced; /* 0x7C9E8 */
extern int iLaserPixcIndex; /* 0x7C9E4 */
extern int bRemoteBarBusy; /* 0x7C720 */
extern Platform oMapPath; /* 0x83C98 */
extern int nMapTrailFilled; /* 0x7C6F0 */
extern byte *pRezOnHit; /* 0x7BCF8 */
extern GXObject *pRezThrownRemote; /* 0x7BC90 */
extern GXObject *pRezBoss; /* 0x7BC8C */
extern int aiOldZoomXHistory[8]; /* 0x7BD20 */
extern int aiOldZoomYHistory[8]; /* 0x7BD60 */
extern int iRezOldDepth; /* 0x7BF74 */
extern int iZoomViewBottom; /* 0x7BD1C */
extern byte *pRezNextPhase; /* 0x7BCF4 */
extern int aiZoomCentreYHistory[16]; /* 0x7BDE0 */
extern int aiZoomCentreXHistory[16]; /* 0x7BDA0 */
extern GXAniScript oRezEventContext; /* 0x7BF54 */
extern int iRezBeamX1; /* 0x7BF40 */
extern int iRezBeamX0; /* 0x7BF38 */
extern int iRezBeamY1; /* 0x7BF44 */
extern int iRezBeamY0; /* 0x7BF3C */
extern int iZoomViewLeft; /* 0x7BD10 */
extern int iZoomViewTop; /* 0x7BD18 */
extern int iZoomViewRight; /* 0x7BD14 */
extern int aZoomHistory[16]; /* 0x7BEE0 */
extern int bBreathHitWall; /* 0x77C08 */
extern ushort auPulsePlut[NUM_PLUT_COLOURS]; /* 0x7ADB0 */
extern GXAniScript RemovedScriptCtx; /* Shared context of the event 26 REMOVED (ScriptObjInit) */
extern GXAniScript EventScriptCtx; /* 0x7AD88: Shared context of the event scripts run by SCRIPT_RunObjectScripts. It is never reset: an event script that waits would delay the next event of any object. */
extern int bScriptTraceEnabled; /* 0x7ACD0 */
extern GXAniScript ClidScriptCtx; /* 0x7AD68: Shared context of the collision events (ScriptObjClid) */
extern E_OBJTYPE iScriptTraceType; /* 0x7ACD4 */
extern int iPlatformSpinAngle; /* 0x7A590 */
extern uint uFlyComboTick; /* 0x7A680 */
extern int iFlyComboTimer; /* 0x7A67C */
extern int nFliesInARow;
extern byte bScriptCarry; /* Script machine: C flag */
extern byte bScriptOverflow; /* Script machine: V flag */
extern int iScriptAcc; /* Script machine: accumulator (work register). The registers are shared by all objects and never reset, so a script starts with the values the last one left. */
extern byte bScriptZero; /* Script machine: Z flag */
extern byte bScriptNegative; /* Script machine: N flag */
extern int iScriptTemp; /* Script machine: second register, only used by SWAP and CMP_TEMP */
extern int nRezOutsInARow; /* 0x77388 */
extern uint uLastRezOutTime; /* 0x77384 */
extern uint uRezStaticTime; /* 0x77310 */
extern ushort auRezPlut[NUM_PLUT_COLOURS]; /* 0x77314: palette of random black and white, new every tick */
extern GXObject *apTurtleNeck[NUM_NECK_PARTS]; /* 0x7BFA4 */
extern GXObject *pTurtle; /* 0x7BF8C */
extern GXObject *pTurtleHead; /* 0x7BF88 */
extern int nSunSnakeTicks; /* 0x7BBC0 */
extern int iSunSnakeDistance; /* way from hole to hole, 16.16 px */
extern SunSnakeTrail aSunSnakeTrail[8]; /* 0x82E8C */
extern int iSunSnakeAngle;
extern int nSunSnakeEndTicks; /* 0x7BC80 */
extern int aaSunSnakeStages[8][3]; /* 0x7BBE8 */
extern SunSnake *apSunSnakeParts[8]; /* 0x7BBC4 */
extern IntPoint aSunSnakeVisibleHoles[5]; /* 0x7BB98 */
extern int iSunSnakeSpeed;
extern int iSunSnakeAccl;
extern int aaSunSnakeHeights[8][4]; /* 0x82F0C */
extern int iSunSnakeState; /* 0x7BBE4: E_SNAKESTATE */
extern int iSunSnakeStartX; /* 0x7BC70 */
extern int iSunSnakeTravelled;
extern int iSunSnakeStartY; /* 0x7BC74 */
extern int bSunSnakeHit; /* 0x7BC78 */
extern SunSnake *pSunSnakeHead;
extern int nRedPulsesOnScreen; /* 0x773B4 */
extern int iLightningNext; /* 0x773CC */
extern GXObject *pRedPulseController; /* 0x773A8 */
extern int nLightningTicks; /* 0x773C8 */
extern int anThunderTime[4]; /* 0x773B8: tick at which each thunder is heard, 1 second after its flash */
extern GXObject *pFirstFlame; /* 0x773AC */
extern int aiRainDropFrame[64]; /* 0x823B4 */
extern int aiRainDropVelY[64]; /* 0x827B4 */
extern int aiRainDropX[64]; /* 0x824B4 */
extern int aiRainDropVelX[64]; /* 0x826B4 */
extern int aiRainDropY[64]; /* 0x825B4 */
extern int abRainDropActive[64]; /* 0x822B4 */
extern int nMorphinaEndTicks; /* 0x7C1AC */
extern int iSkullRadiusVel; /* 0x7C188 */
extern int bSkullsRise; /* 0x7C160 */
extern int iSkullRadiusAccl; /* 0x7C18C */
extern int bSkullsShoot; /* 0x7C174 */
extern int bSkullsOrbit; /* 0x7C168 */
extern int iWheelSpinAccl; /* 0x7C1D8 */
extern int iSkullFallVel; /* 0x7C180 */
extern int iSkullFallAccl; /* 0x7C184 */
extern int bSkullsFall; /* 0x7C170 */
extern int bWheelStopping; /* 0x7C1A8 */
extern CyanSkull *apCyanSkulls[6]; /* 0x7C1B8 */
extern int iWheelSpinMax; /* 0x7C1A0 */
extern int bSkullsTilt; /* 0x7C164 */
extern GXObject *pSkullWheel; /* 0x7C1B4 */
extern int iWheelSpin; /* 0x7C19C */
extern GXObject *pMorphinaRemote; /* 0x7C1D0 */
extern Morphina *pMorphina; /* 0x7C1B0 */
extern int bWheelSpins; /* 0x7C1A4 */
extern int iSkullOffsetY; /* 0x7C17C */
extern int bSkullsWaitForAim; /* 0x7C178 */
extern uint uStaticPlutTime; /* 0x77190 */
extern char *pszGuideTurnOnTV;
extern char *pszGuideControls;
extern char *pszGuideEnterLevel;
extern int iMusicVolume; /* 0x72AB8: 0-256 */
extern int iScriptFuncValue; /* In: accumulator when a script function is called. Out: its result, copied back into iScriptAcc */
extern GXObject *pScriptCreator; /* Object that ran the last CREATE command. The commands after it work on the new object until CREATE_DONE */
extern byte *pRezSequence; /* 0x7BC88 */
extern GXAniScript aBossScripts[46]; /* 0x82F8C */
extern int iWallHitPoints; /* 0x74A6C */
extern int bTileHitInFront; /* 0x74A78 */
extern int iWallHitY; /* 0x74A74 */
extern int iWallProbePoints; /* 0x74A68 */
extern int bJumpPowerUp; /* 0x784D4 */
extern int iPlayerSoundRequest; /* 0x7835C */
extern int bWalkGroundChecked; /* 0x78510 */
extern int bLookupInputDone; /* 0x78514 */
extern E_POWERUP iActivatingPowerUp; /* 0x78384 */
extern int nJumpSparkleTimer; /* 0x784D8 */
extern int bDrawFaceShadow; /* 0x78360 */
extern int bPushInputDone; /* 0x78518 */
extern int iBreathElement; /* 0x7836C */
extern int bPowerUpAnimRunning; /* 0x78388 */
extern int bInvincibilityPowerUp; /* 0x784DC */
extern int bStandInputDone; /* 0x7850C */
extern int bNoFaceGrab; /* 0x78378 */
extern int bBreathReady; /* 0x78368 */
extern int nPowerUpAnimTimer; /* 0x78390 */
extern int iBreathSparkPos; /* 0x78374: Electric breath: place in the palette where the bright colours run (0-31). Also the step in aiCircleOffsets of a shaking effect that no breath uses */
extern int bPowerUpAnimPending; /* 0x78380 */
extern int iPowerUpAnimStep; /* 0x7838C */
extern int iPlayerFeetOffset; /* 0x79460 */
extern int bIdleAfterRezIn; /* 0x78504 */
extern int bSpeedPowerUp; /* 0x7839C */
extern int iBreathColour; /* 0x78370 */
extern int iLevelSelectMenu;
extern PadButtons abPadHeld; /* 0x72E64 */
extern PadButtons abPadPressed; /* 0x72E70 */
extern PadButtons abPad2Held; /* second pad, for the functions of the developers */
extern PadButtons abPad2Pressed;
extern int iPadDirection; /* 0x72E7C */
extern uint uPadState; /* 0x72E9C: All pad bits of this tick (before remapping): 1 left?, see RemapInputBits. Script global 11 */
extern uint uJumpHeld; /* 0x72EA0: Jump button held. Script global 56: the springs use it for the higher jump */
extern int iVoiceBufferSituation; /* 0x773F8 */
extern int iBossTallyVariant; /* 0x72F64 */
extern int iLevelVoiceSituation; /* 0x72F60 */
extern M1Tile aLevelTiles[NUM_LEVEL_TILES]; /* 0x7FF54 */
extern int iScore; /* 0x7AC00 */
extern int iBumperChain; /* 0x7C054 */
extern BumperFlash *apBumperFlash[4]; /* 0x7C044 */
extern GXLoadObject *apBreakableLoadData[4]; /* 0x7CA60 */
extern GXLoadObject *pSandLoadData; /* 0x7CA74 */
extern GXLoadObject *apMsgBoxLoadData[4]; /* 0x7CA78 */
extern GXLoadObject *pSplashLoadData; /* 0x7CA70 */
extern byte abLevelRemotes[144]; /* 0x82DFC */
extern byte abBarRemoteFrame[144]; /* 0x82CDC */
extern E_LVPROGRESS abLevelProgress[144]; /* 0x82B2C */
extern byte abBarRemote[144]; /* 0x82BBC */
extern uint auHeldRemotes[6]; /* 0x7AB44 */
extern byte abBarRemoteFrameDelay[144]; /* 0x82D6C */
extern char abReachedCheckpoints[144]; /* 0x82C4C */
extern GXObject *paGXObjects; /* 0x74B1C */
extern int nActiveObjects; /* 0x74B24 */
extern ListType lstVacantGXObjects; /* 0x74B28 */
extern ListType lstReservedGXObjects; /* NUM_RESERVED_OBJECTS more. Not in the original */
extern int bBlockSwitch1; /* 0x73070 */
extern int nBlockSwitch1Flips; /* 0x7307C */
extern int nBlockSwitch2Flips; /* 0x73080 */
extern int bBlockSwitch3; /* 0x73078 */
extern int bBlockSwitch2; /* 0x73074 */
extern int nBlockSwitch3Flips; /* 0x73084 */
extern int bIntroduceAllImmediate; /* 0x770F4 */
extern int iScriptGlobal87; /* script global 87; no code reads it */
extern int nPowerUpAnimFreeze; /* 0x78358 */
extern GXObject *pTouchedSolid; /* 0x782AC */
extern int bGodMode; /* 0x78310 */
extern int bPlayerLanded; /* 0x78334 */
extern GXPlayer *pPlayer; /* 0x782BC */
extern int iLaunchYVel; /* 0x78340 */
extern int iLastPlayerState; /* 0x78320 */
extern int iFlies; /* 0x78314 */
extern int iStartDoorX; /* 0x782EC */
extern int iStartDoorY; /* 0x782F0 */
extern GXObject *pSolidContact1; /* 0x782B8 */
extern int bMouthFull; /* 0x782C8 */
extern int iHealthPoints; /* 0x78304: Old name: iHitPoints */
extern byte abFaceBottom[4]; /* 0x7853C */
extern int bSuction; /* 0x7851C */
extern int bLaunched; /* 0x78348 */
extern int iDoorPosX; /* 0x782E4 */
extern int iDoorPosY; /* 0x782E8 */
extern int iSuctionY; /* 0x78528 */
extern GXObject *pMouthObject; /* 0x782C4 */
extern int iTubeEntryDir; /* 0x7852C */
extern int bHurtFreeze; /* 0x78354 */
extern int iSuctionX; /* 0x78524 */
extern byte abFaceLeft[4]; /* 0x78540 */
extern int bAltHitboxActive; /* 0x78330 */
extern int bRestoreStoredPowerUp; /* 0x7832C: Old name: bRestoreStoredBreath */
extern int nPlayerBubbles; /* 0x782F4 */
extern int bPlayerOnFaceWall; /* 0x78338 */
extern int bSuctionPull; /* 0x78530 */
extern int iTouchedSolidSide; /* 0x782B0 */
extern GXObject *pClimbObject; /* 0x782A8 */
extern byte abFaceRight[4]; /* 0x78544 */
extern byte abFaceTop[4]; /* 0x78538 */
extern int bLaunchRequest; /* 0x7833C */
extern GXObject *pSolidContact0; /* 0x782B4 */
extern int nHurtFreezeTimer; /* 0x78350 */
extern int iLaunchHoldFrames; /* 0x78344 */
extern int bSuctionNear; /* 0x78520 */
extern int iLaunchXVel; /* 0x7834C */
extern GXObject *pEatenObject; /* 0x782C0 */
extern int bGameDrawingDisabled; /* 0x78324 */
extern int iBounceRequest; /* 0x78534 */
extern ListType alstActiveObjs[10];
extern int bSavedVoiceEnabled; /* 0x72AA8 */
extern int iPreservedPlayerY; /* 0x72994 */
extern int iPreservedPlayerX; /* 0x72990 */
extern RM_Map *pObjectMap;
extern int iCamPlayerYOffset; /* 0x729C4 */
extern int iParallaxX; /* 0x72988 */
extern int iCameraShakeY; /* 0x729CC */
extern E_LEVEL iBonusFallbackLev; /* 0x72AE4 */
extern int bSkipLevelFadeIn; /* 0x72B48 */
extern int iPaused;
extern uint uBackgroundColor; /* 0x72B40 */
extern int bLevelLoaded; /* 0x72B18 */
extern int bPlayingLoadScene; /* 0x72AF0 */
extern int bWorldMapMode; /* 0x72AFC */
extern E_LEVEL iCurrentLevel; /* 0x72B04 */
extern void *pDemoPlaybackBuffer; /* 0x7CEDC */
extern int bLoadMapOnly; /* 0x72AF4 */
extern E_APPSTATE iAppState; /* 0x72AF8 */
extern int iCameraXFloored; /* 0x729A0 */
extern int iParallaxY; /* 0x7298C */
extern int iPrevCameraY; /* 0x729BC */
extern int iIdleAnimsOverride; /* 0x72B54 */
extern int iCamPlayerXOffset; /* 0x729C0 */
extern int iCameraYFloored; /* 0x729A4 */
extern int bWorldDirOpen; /* 0x72AEC */
extern M1Level *pLevData; /* 0x72958 */
extern int bBackgroundStatic; /* 0x72B44 */
extern int abBonusEntered[7]; /* 0x72AC0: bonus level LV_BONUS_JUNGLE + i has been played, its portal stays closed */
extern M1Level mainLevel; /* The level being played; pLevelBuffer points here */
extern CDIO_Directory worldDirectory;
extern int iPrevCameraX; /* 0x729B8 */
extern int bCameraFollowEnabled; /* 0x72970 */
extern int iMusicPlaying; /* 0x72968 */
extern int bPlayingDemo; /* 0x72A9C */
extern GXLoadObject *pIdleAnims; /* 0x728E8 */
extern int iLevelMusic; /* 0x72964 */
extern int iBonusFallbackDoor; /* 0x72AE0 */
extern int iCameraY; /* 0x7299C */
extern int bTileDrawingDisabled; /* 0x72B20 */
extern int bObjDrawingEnabled; /* 0x72B28 */
extern int bLevelDirOpen; /* 0x72AE8 */
extern int iBufferedCameraY; /* 0x729B4 */
extern int iCameraDeltaX; /* 0x729A8 */
extern int iCameraDeltaY; /* 0x729AC */
extern int iCameraX; /* 0x72998 */
extern int bInLevelSequence; /* 0x72B30 */
extern int bIntroducingObjectsLock; /* 0x72B3C */
extern M1Level loadSceneLevel; /* Map part 5, shown while the real level loads; pLevel points here */
extern E_LEVEL iPrevLevel; /* 0x72B0C */
extern ObjectIntroTracker **apObjIntroLists; /* 0x7295C */
extern E_EXITTRANS eExitTransition; /* 0x72B4C */
extern int bQuitGame;
extern bool bNewGameRequested;
extern int iLevelRespawnMusic; /* 0x72960 */
extern int iCameraShakeX; /* 0x729C8 */
extern E_LEVEL iPlayingLevel; /* 0x72B08 */
extern int iBufferedCameraX; /* 0x729B0 */
extern int iBonusReturnDoor; /* 0x72ABC */
extern CDIO_Directory levelDirectory;
extern int bParallaxFollowsCamera; /* 0x72974 */
extern int bInBonusLev; /* 0x72ADC */
extern int bStartDemo; /* 0x72AA0 */
extern uint uTimer; /* 0x72B00 */
extern int bParallaxEnabled; /* 0x72B24 */
extern int bIntroducingObjectsDisabled; /* 0x72B60 */
extern GXLoadObject *pPlayerObjectLoadData; /* 0x728E4 */
extern int iVoiceSituationOverride; /* 0x72B50 */
extern int iTxtDrawY; /* 0x7D248 */
extern int iTxtDrawX; /* 0x7D244 */
extern FONTType *pLoadedFontType; /* 0x7D240 */
extern int bFading; /* 0x7CB3C */
extern int iStaticPalette; /* 0x731EC: palette of the TV static background: 0, 1 or 2 (script global 62) */

/* Drawing */
extern GexCel aCels[MAX_CELS]; /* 0x86E08: the picture of this tick */
extern GexCel *pNextCel; /* 0x7D150: end of this list */
extern GexCel *pCelsForPause; /* 0x728F0: end of the list in the last tick, for a new picture of the same cels */
extern int iBackScreen; /* 0x7D1DC: number of the screen that the next picture is drawn into: 0 or 1 */
extern int iFrontScreen; /* 0x7D1E0: number of the screen that is shown */
extern uint uLastClearColour; /* 0x7D1D0: colour of the background, NO_CLEAR_COLOUR = TV static */
extern uint *apStaticNoiseColours[3]; /* 0x73250: colours of the TV static, 2 pixels in each number */
extern PalEntry aPalCurrent[NUM_PAL_ENTRIES]; /* 0x83E88: brightness of the 32 levels of each colour */
extern PalEntry aPalTarget[NUM_PAL_ENTRIES]; /* 0x84008: at the end of the fade */
extern PalEntry aPalStep[NUM_PAL_ENTRIES]; /* 0x84188 */
extern int bPalFadeInWait; /* 0x7CB38: a fade runs while the game waits for it: change both screens */

/* The picture turns and shrinks into a TV */
extern int bPortalEffect; /* 0x72A1C */
extern int iPortalXScale; /* 0x72A20 */
extern int iPortalYScale; /* 0x72A24 */
extern int iPortalAngle; /* 0x72A28 */
extern int iPortalScreenX; /* 0x72A2C: this point of the screen stays where it is */
extern int iPortalScreenY; /* 0x72A30 */
extern int iPortalOffsetX; /* 0x72A34 */
extern int iPortalOffsetY; /* 0x72A38 */

/* The bigfile */
extern CDIO_Directory *pRootDirectory;
extern int iSaveSlot; /* 0x7C6E0: slot of the running game, -1 = none */
extern int bSavingDisabled; /* 0x7C6E4 */
extern int anSaveSlotRemotes[3]; /* 0x7C4E4: remotes on each tape */
extern int bPausePressed; /* 0x78328 */
extern int iPlayerDrawXOffset; /* 0x781E0 */
extern int aiSplashFiles[2]; /* 0x72C14: pictures at the start */
extern int iPassTitleShift; /* 0x7C23C: Gex flies higher and higher over the title */

#endif
