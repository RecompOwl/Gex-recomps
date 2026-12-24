#ifndef GEX_FUNCTIONS_H
#define GEX_FUNCTIONS_H

#include "gex_types.h"

/* gfx_ddraw.c */
E_ColorMode GFX_DetectColorMode(void);
int GFX_MakeDirectDrawInterface(void);
int GFX_FreeDirectDrawIfNull(void);
int GFX_SetDisplayMode(int modeCode, int want16bit);
int GFX_EnterFullscreen(int modeCode, int hideMenu, int want16bit);
void GFX_GetOutputRect(RECT *rect);
void GFX_SetScreenMode(uint mode);

/* sound.c */
int SND_CreateBuffer(IDirectSound *ds, IDirectSoundBuffer **ppBuffer, uint nBytes, uint sampleRate);
int SND_WriteBuffer(IDirectSoundBuffer *buffer, uint offset, byte *data, uint nBytes);
int SND_ReadFileToBuffer(IDirectSoundBuffer *buffer, void *hFile, uint nBytes);
int SND_LoadVoice(CDIO_Directory *dir, int fileNo, int buffer);
int SND_VoiceLoaded(void);
void SND_StartVoice(void);
void SND_PlayVoiceBuffer(int buffer);
int SND_VoiceFinished(void);
void SND_UnloadLevelSounds(void);
void SND_PlaySound(int snd, int pan, int unused3, int volume, int unused5, int unused6);
void SND_PlayTestSound(int snd, int dsVolume);
void SND_FinishLoadSounds(void *PTR32 *blockList);
void SND_SetSfxVolume(int percent, int bPlayTest);
void SND_SetVoiceVolume(int percent, int bPlayTest);
void SND_SetMusicVolume(int percent, int bPlayTest);
void SND_LoadSfxFile(void);
void SND_FreeSfxFile(void);
void SND_Init(void);
void SND_Shutdown(void);
void SND_SetAppActive(int bActive);

/* gpu_clut.c */
ushort *GPU_GetShadedClut(uchar r, uchar g, uchar b, int clut, int count);

/* music.c */
void SND_FillMusicHalf(int half);
void SND_UpdateMusicBuffer(void);
void SND_ReadMusicAhead(void);
void SND_SilenceMusicBuffer(uint offset, uint nBytes);
int SND_CreateMusicBuffer(void);
void SND_StartMusicStream(void);
uint __stdcall SND_StreamThreadProc(LPVOID lpThreadParameter);
void SND_PauseStreamThread(void);
void SND_ResumeStreamThread(void);
int SND_SetMusicTrack(int track);
int SND_MusicFinished(void);
int SND_MusicReady(void);
void SND_PlayMusicTrack(int bLoop);
void SND_ResumeMusic(void);
void SND_StartLevelMusic(void);
void SND_StopMusic(void);
void SND_MusicStarted(void);

/* win_main.c */
uint WIN_GetVblankCount(void);
int WIN_OpenReadme(void);
int WIN_OpenGexWebPage(int bOnlyCheck);
int WIN_HandleMenuBarItems(HWND hWnd, int msg, E_Menu commandId);
INT_PTR __stdcall WIN_AboutDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR __stdcall WIN_CreditsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WIN_MainWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall DEBUG_VramWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
void WIN_PostPlayAvi(char *file, int *pDone);
void WIN_PostStopAvi(void);
void WIN_TickAviTimeout(void);
void WIN_PlayAvi(char *file, int *pDone);
void WIN_ShowAviError(MCIERROR err);
void WIN_StopAvi(void);
void WIN_PauseAvi(void);
void WIN_ResumeAvi(void);
void WIN_PlaceAviWindow(void);
void WIN_RealizeAviPalette(void);
void __stdcall WIN_VblankTimerProc(UINT uTimerID, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2);
int WIN_PollKeyboardAndJoystick(int nPad);
char *WIN_GetResourceString(uint uID);
void WIN_LoadGameStrings(void);
void WIN_RequestClose(void);
void WIN_KillGameThreads(void);
uint __stdcall WIN_GameThreadProc(LPVOID lpThreadParameter);
BOOL WIN_FrameLimiter(void);
void WIN_RepaintIfNeeded(void);
void WIN_PauseGame(void);
void WIN_ResumeGame(void);
int WIN_ExitGameConfirm(void);
int WIN_NewGameConfirm(void);
void DEBUG_PrintToDebugger(LPCSTR format, ...);
void DEBUG_Printf(char *format, ...);
void GFX_DrawPauseOverlay(void);
void GFX_DrawBanner(void);
void GFX_ChangeResolution(int width, int height);
HPALETTE WIN_CreateDibPalette(BITMAPINFOHEADER *header, int *pnColors);
HBITMAP WIN_LoadBitmapResource(HMODULE hModule, char *lpName, HPALETTE *pPalette);
int DEBUG_CreateVRAMWindow(void);
int DEBUG_DestroyVRAMWindow(void);
LRESULT __stdcall WIN_AboutLogoWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, char *lpCmdLine, int nShowCmd);
void ERR_SpawnErrorBox(int code, char *format, ...);
void GAME_Exit(void);
void GFX_CreateDisplayBuffers(void);
void GFX_ClearFrameBuffer(void);
void GFX_BlitToWindow(void);
int UTL_LowestBit(uint bits);

/* win_settings.c */
int WIN_ShowSettingsDialog(uint startPage);
INT_PTR __stdcall WIN_DisplaySettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR __stdcall WIN_SoundSettingsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WIN_KeyEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR __stdcall WIN_KeyboardSettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WIN_JoyEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR __stdcall WIN_ControllerSettingsDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT __stdcall WIN_VolumeWedgeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
int WIN_LoadSettingsFromRegistry(void);
void WIN_SaveSettingsToRegistry(void);

/* cdio.c */
HANDLE CDIO_Open(CHAR *lpFileName);
void CDIO_FileClose(HANDLE hFile);
void CDIO_Read(HANDLE hFile, void *lpBuffer, uint nNumberOfBytesToRead);
uint CDIO_GetFileSize(HANDLE hFile);
void CDIO_Seek(HANDLE hFile, LONG lDistanceToMove, uint dwMoveMethod);
int CDIO_CloseDirectory(CDIO_Directory *dir);
int CDIO_OpenDirectory(CDIO_Directory *rootDir, CDIO_Directory *dir, int fileNo);
int CDIO_ReadDirectoryTable(CDIO_Directory *dir);
int CDIO_LevFileOpen(CDIO_Directory *dir, CDIO_File *file, int fileNo);
void CDIO_LevFileClose(CDIO_File *file);
int CDIO_ReadFileToMem(CDIO_File *file, void *fileData, uint size);
int CDIO_LoadIdleFile(void);
void CDIO_CloseFileSystem(void);
void *CDIO_LoadLevToMem(CDIO_Directory *dir, int fileNo);
int CDIO_AsyncRead(CDIO_File *file, AsyncRequest *request, void *fileData, uint size, void *doneFunc);

/* memory.c */
void *RIMP_Malloc(SIZE_T dwBytes);
void RIMP_Free(void *hMem);
void RIMP_Init(void);
void RIMP_FreeAll(void);

/* cheats.c */
void M1_CheatKeyTyped(char key);

/* gxdata.c */
void GOB_LoadGXData(void);
int GOB_ResolveLoadObject(void);
void GOB_FreeGXData(void);

/* level.c */
void M1_DrawBackground(void);
void M1_StopLevelMusic(int bForce);
void OBI_SetIntroDistance(int distance);
void M1_ResetCameraAndPlayerState(M1Level *lev);
void M1_HandleCheatCodes(void);
void GFX_ClearFrame(void);
BOOL M1_PlayLevel(M1Level *levDataPtr);
void M1_ExitLevel(M1Level *lev);
void M1_OpenLevelDirectories(void);
void M1_CloseLevelDirectories(void);
void M1_BeginLoadingLevel(void);
void M1_FinishLoadingLevel(void);
void M1_EndOfLevel(void);
void M1_RunLevel(void);
void GAME_ModePlayLevel(void);
void GAME_ModeLoadScene(void);
void M1_PlayLevelSequence(void);

/* game.c */
void GAME_RunLevelLoop(void);
void GAME_Run(void);
int GAME_Main(int bSkipIntro);
void GAME_WaitWhilePaused(void);
int GAME_RequestPause(void);
void GAME_ClearPause(void);

/* bloc.c */
void *BLOC_ResolvePtr(void *PTR32 *blockList, uint blockPtr);
void BLOC_Loaded(uint (*ioReq)[7]);
int BLOC_BlockLoader(void);
void **BLOC_AddBlocks(void **list, void *mem, int nBlocks);
void BLOC_OpenBlockSupport(void);
void BLOC_CloseBlockSupport(void);
void BLOC_FreeBlocks(void *PTR32 *blockList);
int BLOC_LoadBlocks(CDIO_Directory *dir, int fileNo, void *PTR32 **pBlockList, void **pData);
void BLOC_WaitForBlocksToLoad(void);

/* menu.c */
void MNU_SaveAndResetPadMap(void);
void MNU_RestorePadMap(void);
void MnuZoomTransitionInit(MnuZoom *obj);
void MnuZoomTransitionDoit(MnuZoom *obj);
void MnuZoomTransitionDraw(MnuZoom *obj);
void SaveScreenItemInit(void);
void SaveScreenItemDoit(void);
void SaveScreenItemDraw(void);
void MNU_AdvanceTextColor(int amount);
void TXT_DrawObjectFontString(int x, int y, int fontId, int itemId, E_OBJTYPE type, int wavePhase, char *text, MenuItem *obj);
GXObject *GOB_FindByTypeAndId(E_OBJTYPE type, int id);
void SaveScreenPanelInit(void);
void SaveScreenPanelDoit(void);
void SaveScreenPanelDraw(void);
int MNU_TextCommand(int id, uint uCommands);
void MenuItemInit(MenuItem *item);
void MenuItemInitButton(MenuItem *item);
void MenuItemDoit(void);
void MNU_DrawTextObject(MenuItem *obj);

/* options.c */
void OptionsScreenInit(OptionsScreen *obj);
void OptionsScreenDoit(OptionsScreen *obj);
void OptionsApplyButtonMap(void);
void OptionsSelectItem(OptionsScreen *obj, int id);
void OptionsAssignButton(int id, char *glyph);
void OptionsPickGexAnim(OptionsScreen *obj);
void OptionsScreenDraw(OptionsScreen *obj);

/* tally.c */
void TallyInit(Tally *obj);
void TallyDoit(Tally *obj);
void TallyPrintNumber(int id, int value);
void TallyDraw(Tally *obj);

/* msgbox.c */
void Obj329Init(GXObject *obj, int bRemoved);
void Obj329Doit(GXObject *obj);
void Obj329Draw(GXObject *obj);
void MNU_InGameDialogBox(int x, int y, char *text, int iPicture);
void MsgBoxInit(MsgBox *obj);
void MsgBoxOpen(MsgBox *obj);
char *MsgBoxSplitLine(char *text, uint *pFlags);
void MsgBoxDoit(MsgBox *obj);
void MsgBoxClid(MsgBox *obj, CollideInfo *clid);
void MsgBoxDraw(MsgBox *obj);

/* title.c */
void MNU_PrintMainMenu(TitleScreen *obj, int bRemoved);
void MNU_UnimpMenu(void);
void MNU_PrintPassScreen(TitleScreen *obj);
void MNU_TitleDrawGex(TitleScreen *obj);
void MNU_TitleDrawLogo(TitleScreen *obj);
void MNU_StirRandom(void);
void StaticPanelInit(StaticPanel *obj, int bRemoved);
void StaticPanelDoit(StaticPanel *obj);
void StaticPanelDraw(StaticPanel *obj);
void MNU_DrawPasswordEntry(MenuItem *item);
void MNU_DrawPasswordHelp(MenuItem *obj);

/* gob_data.c */
GXLoadObject *GOB_ResolveObjectData(void *PTR32 *blockList, uint objectPtr);
void GOB_UncacheObjectData(GXLoadObject *data);
void GOB_DoitObjectList(GXObject *obj);
void GOB_DrawObjectList(GXObject *obj);

/* contour.c */
int M1_GetContourDistAt(M1Level *lev, int x, int y);
int M1_GetContourHeight(M1Level *lev, uint contourID, int x);
int M1_GetAttributeAt(M1Level *lev, int x, int y);
int GOB_GetNearestContourDist(M1Level *lev, GXObject *obj);

/* gob_move.c */
void GOB_MoveX(GXObject *obj);
void GOB_MoveY(GXObject *obj);
void GOB_ExecInitFunc(GXObject *obj, int isRemoving);

/* controller.c */
void InitControllers(int count, Controller *controllers);
uint ReadBitsFromDigital(int nPad);
uint ReadBitsFromAnalog(void);
uint ReadBitsFromMouse(void);
uint ReadBitsFromKeyboard(void);
uint ReadBitsFromUnknown(void);
uint ReadBitsFromAI(int nPad);
uint ReadControllerNoPlayback(int nPad);
void CheckIdle(int bPressed);
uint ReadController(int nPad);
uint GetRecordedBits(InputRecording *rec);
void PlayRecording(InputRecording *rec);
uint FilterInputForJustOn(int nPad, uint bits);
int ReadAxisFromDigital(int nPad, int axis);
int ReadAxisFromAnalog(void);
int ReadAxisFromMouse(void);
int ReadAxisFromKeyboard(void);
int ReadAxisFromUnknown(void);
int ReadAxisFromAI(int nPad, int axis);
void RemapInputBits(uint bits, byte *map, byte *out);
void StartInputPlayback(int nPad, byte *data, void **opcodeFuncs);
void FinishInputPlayback(int nPad);
int GXINP_GetControlPad(int nPad, int bWait, uint *pBits);

/* object_intro.c */
void OBI_IntroduceAllImmediate(ObjectIntroTracker *objIntroTracker);
void OBI_IntroduceObjects(ObjectIntroTracker *oit, int camX, int camY, int isRefreshed);
int OBI_CheckRemoveObject(GXObject *obj);
void OBI_InitializeObjectIntroTracker(ObjectIntroTracker *obj, void *pAddFunc, int cxScreen, int cyScreen, int dxWrap, int dyWrap, int dpixIntro, int dpixRemove);
ObjectIntroTracker *OBI_NewObjectIntroTracker(ObjectIntro *firstObjIntro, int nObjIntros, void *pAddFunc, int cxScreen, int cyScreen, int dxWrap, int dyWrap, int dpixIntro, int dpixRemove);

/* camera.c */
void CamStopInit(CamStop *obj);
void CAM_ApplyStop(CamStop *obj, int unused, int snap);
void CamStopDoit(GXObject *obj);
void AutoscrollTriggerDoit(AutoscrollTrigger *obj);
int CAM_ApplyBufferedPosition(void);
void CAM_FollowPlayer(void);
void CAM_Clamp(void);
void CAM_SetSideCrawlWindow(uint flags);
void CAM_SetupForPlayerState(GXPlayer *player);

/* player_climb.c */
void InitPlayerSideCrawl(GXPlayer *player);
int PlayerGetClimbObjectTop(GXObject *unused, FrameInfo *fi, int *yLeft, int *yRight);
void PlayerSnapToPlatformCorner(GXPlayer *player, uint corner);
void PlayerPlatSideCrawl(GXPlayer *player);
void InitPlayerPlatSideCrawl(GXPlayer *player);
void PlayerSideInside45Trans(GXPlayer *player);
void InitPlayerSideInside45Trans(GXPlayer *player);
void PlayerSideInside45TransBackward(GXPlayer *player);
void InitPlayerSideInside45TransBackward(GXPlayer *player);
void PlayerSideOutside45Trans(GXPlayer *player);
void InitPlayerSideOutside45Trans(GXPlayer *player);
void PlayerSideOutside45TransBackward(GXPlayer *player);
void InitPlayerSideOutside45TransBackward(GXPlayer *player);
void PlayerSideInside90Trans(GXPlayer *player);
void InitPlayerSideInside90Trans(GXPlayer *player);
void StartPlayerSideInside90Trans(GXPlayer *player, int snapX, int snapY);
void StartPlayerSideInside90TransFromFloor(GXPlayer *player);
void StartPlayerSideInside90TransOnObject(GXPlayer *player, int alongX, int alongY);
void PlayerSideInside90TransBackward(GXPlayer *player);
void InitPlayerSideInside90TransBackward(GXPlayer *player);
void PlayerSideOutside90Trans(GXPlayer *player);
void InitPlayerSideOutside90Trans(GXPlayer *player);
void PlayerSideOutside90TransBackward(GXPlayer *player);
void InitPlayerSideOutside90TransBackward(GXPlayer *player);
void PlayerSideGetup(GXPlayer *player);
void InitPlayerSideGetup(GXPlayer *player);
void PlayerSideUTurn(GXPlayer *player);
void InitPlayerSideUTurn(GXPlayer *player);
void PlayerPlatSideGetup(GXPlayer *player);
void InitPlayerPlatSideGetup(GXPlayer *player);
void PlayerPlatSideOutside90Trans(GXPlayer *player);
void InitPlayerPlatSideOutside90Trans(GXPlayer *player);
void PlayerPlatSideOutside90TransBackward(GXPlayer *player);
void InitPlayerPlatSideOutside90TransBackward(GXPlayer *player);
void PlayerSideTongueLash(GXPlayer *player);
void InitPlayerSideTongueLash(GXPlayer *player);
int PlayerFaceInputAngle(GXPlayer *player);
void PlayerFaceSpin(GXPlayer *player);
void InitPlayerFaceSpin(GXPlayer *player);
void PlayerFaceWiggle(GXPlayer *player);
void InitPlayerFaceWiggle(GXPlayer *player);
void PlayerFaceSpinAround(GXPlayer *player);
void InitPlayerFaceSpinAround(GXPlayer *player);
void PlayerFaceUnspin(GXPlayer *player);
void InitPlayerFaceUnspin(GXPlayer *player);
void PlayerSideTongueLash90(GXPlayer *player);
void InitPlayerSideTongueLash90(GXPlayer *player);
void PlayerSideSpin(GXPlayer *player);
void InitPlayerSideSpin(GXPlayer *player);
void PlayerSideSpinAround(GXPlayer *player);
void InitPlayerSideSpinAround(GXPlayer *player);
void PlayerSideUnspin(GXPlayer *player);
void InitPlayerSideUnspin(GXPlayer *player);
void PlayerSideSlap(GXPlayer *player);
void InitPlayerSideSlap(GXPlayer *player);
void PlayerSideTailWhap(GXPlayer *player);
void InitPlayerSideTailWhap(GXPlayer *player);
void PlayerSideJump(GXPlayer *player);
void InitPlayerSideJump(GXPlayer *player);
void PlayerFaceTongueLash(GXPlayer *player);
void InitPlayerFaceTongueLash(GXPlayer *player);
void PlayerTailBounce(GXPlayer *player);
void InitPlayerTailBounce(GXPlayer *player);
void PlayerBounceFall(GXPlayer *player);
void InitPlayerBounceFall(GXPlayer *player);
void PlayerBounceUnFall(GXPlayer *player);
void InitPlayerBounceUnFall(GXPlayer *player);
void PlayerBounceRise(GXPlayer *player);
void InitPlayerBounceRise(GXPlayer *player);
void PlayerAirToSideCrawl(GXPlayer *player);
void InitPlayerAirToSideCrawl(GXPlayer *player);
void PlayerPlatAirToSideCrawl(GXPlayer *player);
void InitPlayerPlatAirToSideCrawl(GXPlayer *player);
void PlayerAirToFaceCrawl(GXPlayer *player);
void InitPlayerAirToFaceCrawl(GXPlayer *player);
void PlayerFaceCrawlToAir(GXPlayer *player);
void InitPlayerFaceCrawlToAir(GXPlayer *player);

/* player_moves.c */
void PlayerLookup(GXPlayer *player);
void InitPlayerLookup(GXPlayer *player);
void PlayerTongueUp(GXPlayer *player);
void InitPlayerTongueUp(GXPlayer *player);
void PlayerDuckTongueLash(GXPlayer *player);
void InitPlayerDuckTongueLash(GXPlayer *player);
void PlayerDuckSwallow(GXPlayer *player);
void InitPlayerDuckSwallow(GXPlayer *player);
void PlayerDuckSpin(GXPlayer *player);
void InitPlayerDuckSpin(GXPlayer *player);
void PlayerDuckSpinAround(GXPlayer *player);
void InitPlayerDuckSpinAround(GXPlayer *player);
void PlayerDuckUnspin(GXPlayer *player);
void InitPlayerDuckUnspin(GXPlayer *player);
void PlayerFaceSwallow(GXPlayer *player);
void InitPlayerFaceSwallow(GXPlayer *player);
void PlayerSideSwallow(GXPlayer *player);
void InitPlayerSideSwallow(GXPlayer *player);
void PlayerRezPortal(GXPlayer *player);
void InitPlayerRezPortal(GXPlayer *player);
void PlayerRezInFromPortal(GXPlayer *player);
void InitPlayerRezInFromPortal(GXPlayer *player);
void PlayerStartFromCamera(GXPlayer *player);
void InitPlayerStartFromCamera(GXPlayer *player);
void PlayerLaunch(GXPlayer *player);
void InitPlayerLaunch(GXPlayer *player);
void PlayerLaunchTailBounce(GXPlayer *player);
void InitPlayerLaunchTailBounce(GXPlayer *player);
void PlayerShrinkToTube(GXPlayer *player);
void InitPlayerShrinkToTube(GXPlayer *player);
void PlayerGoThruTube(GXPlayer *player);
void InitPlayerGoThruTube(GXPlayer *player);
void PlayerComeOutTube(GXPlayer *player);
void InitPlayerComeOutTube(GXPlayer *player);

/* player.c */
void M1_ReturnToMap(void);
void PlayerDoit2(GXPlayer *player);
void PlayerDoit(GXObject *obj);
void PlayerDisplay(GXObject *playerObj);
void PlayerDraw(GXObject *obj);
void PlayerInit(GXObject *obj);
void HitboxClid(GXObject *hitbox, CollideInfo *clid);
void AltHitboxClid(GXObject *obj, CollideInfo *clid);
void PlayerClid(GXPlayer *player, CollideInfo *clid);
void PlayerTakeHit(void);
void PlayerKill(void);
void M1_CheckPauseAndDrawPlayer(void);
void PlayerResetHealth(void);
void PlayerInitData(void);

/* script_funcs.c */
int SCRIPT_ReadInt32(byte **ppScript);
int SCRIPT_ReadUInt16(byte **ppScript);
byte *SCRIPT_CheckTileAtPos(byte *script, GXObject *obj);
byte *SCRIPT_MoveToHotSpot(byte *script, GXObject *obj);
byte *SCRIPT_SetLoadObject(byte *script, GXObject *obj);
byte *SCRIPT_GetFieldFromParent(byte *script, GXObject *obj);
byte *SCRIPT_LookupObjectData(byte *script, GXObject *obj);
byte *SCRIPT_InitObject(byte *script, GXObject *obj);
byte *SCRIPT_RemoveObject(byte *script, GXObject *obj);
byte *SCRIPT_MoveToParentHotSpot(byte *script, GXObject *obj);
byte *SCRIPT_TrackGXPositionX(byte *script, GXObject *obj);
byte *SCRIPT_Random(byte *script, GXObject *obj);
byte *SCRIPT_TrackGXPositionY(byte *script, GXObject *obj);
byte *SCRIPT_CopyFieldToChildren(byte *script, GXObject *obj);
byte *SCRIPT_LinkObject(byte *script, GXObject *obj);
byte *SCRIPT_CopyFieldToRoot(byte *script, GXObject *obj);
byte *SCRIPT_CopyFieldToParent(byte *script, GXObject *obj);
byte *SCRIPT_UnlinkObject(byte *script, GXObject *obj);
byte *SCRIPT_RezOut(byte *script, GXObject *obj);
byte *SCRIPT_SetDoitRoutine(byte *script, GXObject *obj);
byte *SCRIPT_SetClidRoutine(byte *script, GXObject *obj);
byte *SCRIPT_SetDrawRoutine(byte *script, GXObject *obj);
byte *SCRIPT_SwitchBlocks(byte *script, GXObject *obj);
byte *SCRIPT_TrackGXDiag(byte *script, GXObject *obj);
byte *SCRIPT_SetDisplayPriority(byte *script, GXObject *obj);
byte *SCRIPT_SetCollisionType(byte *script, GXObject *obj);
byte *SCRIPT_GetXDir(byte *script, GXObject *obj);
byte *SCRIPT_GetCLIDObjType(byte *script, GXObject *obj);
byte *SCRIPT_GetCLIDObjField(byte *script, GXObject *obj);
byte *SCRIPT_DisplayBehindParent(byte *script, GXObject *obj);
byte *SCRIPT_PrintWorkRegister(byte *script, GXObject *obj);
byte *SCRIPT_AddVisualScore(byte *script, GXObject *obj);
byte *SCRIPT_AddScoreFromTable(byte *script, GXObject *obj);
byte *SCRIPT_InitPath(byte *script, GXObject *obj);
byte *SCRIPT_RezIn(byte *script, GXObject *obj);
byte *SCRIPT_SetCLIDCheckRoutine(byte *script, GXObject *obj);
byte *SCRIPT_SnapToContour(byte *script, GXObject *obj);
byte *SCRIPT_SubFields(byte *script, GXObject *obj);
byte *SCRIPT_TurtleHeadAttack(byte *script, GXObject *obj);
byte *SCRIPT_BreakTiles(byte *script, GXObject *obj);
byte *SCRIPT_AdjustPlut(byte *script, GXObject *obj);
byte *SCRIPT_ShiftRight(byte *script, GXObject *obj);
byte *SCRIPT_GetTileAttribute(byte *script, GXObject *obj);
byte *SCRIPT_GetLevelStatus(byte *script, GXObject *obj);
byte *SCRIPT_MakeSplash(byte *script, GXObject *obj);
byte *SCRIPT_PlaySound(byte *script, GXObject *obj);
byte *SCRIPT_PlaySoundWithVolume(byte *script, GXObject *obj);
byte *SCRIPT_PlaySoundNoPosition(byte *script, GXObject *obj);
byte *SCRIPT_LinkObject2(byte *script, GXObject *obj);
byte *SCRIPT_DrawObject(byte *script, GXObject *obj);
byte *SCRIPT_WhackWhack(byte *script, GXObject *obj);
byte *SCRIPT_ModWorkField(byte *script, GXObject *obj);
byte *SCRIPT_AddWorkField(byte *script, GXObject *obj);
byte *SCRIPT_SubWorkField(byte *script, GXObject *obj);
byte *SCRIPT_GetObjectLoadData(byte *script, GXObject *obj);
byte *SCRIPT_notImplemented(byte *script, GXObject *obj);
byte *SCRIPT_AddVoiceEntries(byte *script, GXObject *obj);
byte *SCRIPT_PlayVoice(byte *script, GXObject *obj);
byte *SCRIPT_ForceVoiceSituation(byte *script, GXObject *obj);
byte *SCRIPT_ForcedVoiceSituationReady(byte *script, GXObject *obj);
byte *SCRIPT_VoiceFinished(byte *script, GXObject *obj);
byte *SCRIPT_PlayVoiceIfGexSeesMe(byte *script, GXObject *obj);
byte *SCRIPT_ClearMidPoint(byte *script, GXObject *obj);
byte *SCRIPT_UnforceVoiceSituation(byte *script, GXObject *obj);
byte *SCRIPT_AdjustScreenPalette(byte *script, GXObject *obj);
byte *SCRIPT_GetGlobalArrayValue(byte *script, GXObject *obj);
byte *SCRIPT_SetFrameGroup(byte *script, GXObject *obj);
byte *SCRIPT_SetFrameIndex(byte *script, GXObject *obj);
byte *SCRIPT_SetLinkField(byte *script, GXObject *obj);
byte *SCRIPT_GetLinkField(byte *script, GXObject *obj);
byte *SCRIPT_PutLinkField(byte *script, GXObject *obj);
byte *SCRIPT_PrintWithFont(byte *script, GXObject *obj);
byte *SCRIPT_KillPlayer(byte *script, GXObject *obj);
byte *SCRIPT_CollectAnItem(byte *script, GXObject *obj);
byte *SCRIPT_ClearController(byte *script, GXObject *obj);
byte *SCRIPT_PrintNumWithFont(byte *script, GXObject *obj);
byte *SCRIPT_GetRemoteStatus(byte *script, GXObject *obj);
byte *SCRIPT_CelToQuad(byte *script, GXObject *obj);
byte *SCRIPT_GetParentGroup(byte *script, GXObject *obj);
byte *SCRIPT_GetParentIndex(byte *script, GXObject *obj);
byte *SCRIPT_CheckContour(byte *script, GXObject *obj);

/* gob.c */
void GOB_InitObjects(void);
void GOB_RemoveObject(GXObject *obj);
GXObject *GOB_AddObject(E_OBJTYPE type, int x, int y, GXLoadObject *objLoadData);
GXObject *GOB_AddObjectByIndex(E_OBJTYPE type, int x, int y, ushort id);
void GOB_RemoveMapObject(GXObject *obj);
void GOB_AddMapObject(ObjectIntro *intro, ObjectIntroTracker *tracker);
void GOB_RemoveAnyObject(GXObject *obj);
void GOB_RemoveAllObjects(void);
void GOB_FreeAllRemovedObjects(void);
void GOB_SetObjectDisplayPriority(GXObject *node, int layerOff);
void GOB_PutObjectBehindObject(GXObject *obj, GXObject *other);
void GOB_PutObjectInfrontOfObject(GXObject *obj, GXObject *other);
int GOB_GetHotSpot(GXObject *obj, int table, int index, int *outX, int *outY);
M1Block *M1_GetBlockAt(M1Level *lev, int x, int y);
void GOB_DisplayFrameAt(GXObject *obj, int group, int index, int x, int y);
int GOB_CheckLandingHere(GXObject *obj);
int GOB_CheckLanding(GXObject *obj, int yOffset);
int GOB_GlueToContour(M1Level *lev, GXObject *obj);
void GOB_MakeSound(GXObject *obj, int snd, int volume, int unused4);
void GOB_MakeSoundHalfVolume(GXObject *obj, int snd, int volume);
void GOB_MakeSoundDefault(GXObject *obj, int snd);
void SND_PlaySound2D(int snd, int volume);
GXObFrame *GOB_GetFrame(GXObject *obj);
GXObFrame *GOB_GetOldFrame(GXObject *obj);
GXObFrame *GOB_GetFrameNoFallback(GXObject *obj);
GXObFrame *GOB_GetCurrentFrame(GXObject *obj);

/* remote.c */
int M1_GetLevelRemoteState(int level);
void M1_ClearPlayingLevelCheckpoint(void);
void M1_ClearReachedCheckpoints(void);
void PlayerAddHeldRemote(uint remote);
void PlayerClearHeldRemotes(void);
uint PlayerTakeHeldRemote(void);
void CameraDoorInit(CameraDoor *obj);
void CameraFlashDraw(CameraFlash *flash);
void CameraDoorDoit(CameraDoor *obj);
void CameraDoorDraw(CameraDoor *obj);
void CameraDoorClid(CameraDoor *obj, CollideInfo *clid);
void RemoteInit(Remote *obj);
void RemoteDoit(Remote *obj);
void RemoteClid(Remote *obj, CollideInfo *clid);
void RemoteDraw(Remote *obj);
void VideoTapeInit(VideoTape *obj, int bRemoved);
void VideoTapeDoit(VideoTape *obj);
void HeldRemoteClid(GXObject *obj, CollideInfo *clid);
void VideoTapeDraw(VideoTape *obj);

/* blocks.c */
void M1_SwapToAlternateBlock(int x, int y);
int M1_BreakTilesAt(int x, int y);
void GOB_ClearSharedLoadData(void);
void SharedLoadDataInit(SharedDataObj *obj);
void BumperFlashInit(BumperFlash *obj, int bRemove);
void BumperFlashDoit(BumperFlash *obj);
void BumperFlashSwapBlocks(int x, int y, int side, int bBig, int step);
void BumperSwapBlockTimes(int x, int y, int n);
void BumperFlashFinish(BumperFlash *flash);

/* hud.c */
void GOB_InitHud(GXObject *obj);
void GOB_DrawHud(GXObject *obj);
void ScorePopupInit(void);
void ScorePopupDraw(ScorePopup *obj);
void GOB_AddScorePopup(GXObject *obj, int score, int dx, int dy);
void GOB_AddObjectScore(GXObject *obj, int dx, int dy);
void M1_PawTrailRespawn(void);

/* pause.c */
void M1_PauseScreen(GXObject *player);

/* collision.c */
void CLD_InitCollides(void);
int CLD_ComputeAngleEdgesWithFrame(FrameInfo *fi);
int CLD_ComputeAngleEdges(GXObject *obj, FrameInfo *fi);
void CLD_ApplyAngleToPoints(AnglePoints *pts, int xpos, int ypos, int xRotated, int yRotated, int angle, int xScale, int yScale);
void CLD_ComputeAnglePointsWithHitArea(GXObject *obj, GXHitArea *area, int xRotated, int yRotated, int angle, AnglePoints *pts);
int CLD_ComputeAnglePointsWithFrame(GXObject *obj, int xRotated, int yRotated, int angle, AnglePoints *pts);
int CLD_CheckRotatedRects(AnglePoints *a, AnglePoints *b);
int CLD_CheckCollisionFunkyAngle(GXObject *obj, GXObject *other);
int CLD_CheckCollisionAngle(GXObject *obj, GXObject *other);
int CLD_CheckCollisionNormal(GXObject *obj, GXObject *other);
void CLD_ProcessCollisions(void);
void CLD_ResetCollides(void);
void CLD_CallAllCollisions(void);
void CLD_CollideWithRest(int cldType, CollideObject *clo);
void CLD_RemoveObjectCollision(GXObject *obj);
void CLD_AddObjectCollision(GXObject *obj, int cldPrio, int cldType, checkClidFunc *checkClidFunc);
void CLD_SetObjectCollisionType(GXObject *obj, int cldType);
void CLD_FreeAllRemovedCldObjectsFromList(ListType *list, int cldType);
void CLD_FreeAllRemovedCollisionObjects(void);
void CLD_RemoveAllCollisionObjects(void);
void CLD_RemoveAllCldObjsFromList(ListType *list);
int CLD_CheckAboveContour(GXObject *obj, CollideInfo *clid);

/* level_load.c */
void M1_LoadLevel(CDIO_Directory *dir, M1Level *lev, int mapFileNo);
int M1_LoadLevelFileIfPresent(CDIO_Directory *dir, int fileNo, void *PTR32 **pBlockList, void **pData);
int M1_LevelLoadStep(M1Level *lev);
void M1_RelocateLevel(M1Level *lev);
void M1_UnloadLevel(M1Level *lev);
void M1_ProcessBlockAnims(M1Level *lev);
void M1_ProcessTileAnims(M1Level *lev);

/* voice.c */
void SND_VoiceClearPool(void);
void SND_VoiceAddCandidate(int fileNo, int vsit);
void SND_VoiceOnPlay(void);
void SND_VoiceAddSituation(int vsit);
void SND_VoicePreloadRandom(void);
int SND_VoicePollLoad(void);
int SND_VoicePlay(int vsit);
void SND_VoiceUpdate(void);
BOOL SND_VoiceIsIdle(void);
void SND_VoiceSetSituation(int vsit);
BOOL SND_VoiceSituationReady(void);
void SND_VoiceClearSituation(void);
void VoiceControlInit(VoiceControl *obj);

/* pad.c */
void GXINP_InitPads(void);
void GXINP_ReadPads(void);
void GOB_StartLoadIdleAnims(int part);
int GOB_PollIdleAnimsLoad(void);
void GOB_FreeIdleAnims(void);
void GOB_LoadIdleAnims(int part);

/* parallax.c */
void PAR_InitObject(ParallaxObject *obj, int phase);
void PAR_InitNothing(void);
void PAR_DrawObject(ParallaxObject *obj);
void PAR_DrawParallax(Parallax *par, int camX, int camY);
Parallax *PAR_ResolveParallax(void *PTR32 *blockList, uint parallaxPtr);
Parallax *PTR32 *PAR_LoadParallaxs(int fileNo, void *PTR32 **pBlockList);
void PAR_FreeParallaxs(void *PTR32 *blockList);
void PAR_ClearParallaxs(void);

/* level_select.c */
void GAME_ModeLevelSelect(void);

/* voice_play.c */
int SND_VoicePlayIfEnabled(int situation);

/* player_util.c */
uint CAM_GetPlayerDirection(void);
void GOB_PlayVoiceIfGexSeesMe(GXObject *obj, int vsit);
int M1_IsSolidAt(int x, int y);
int M1_IsInsideSolidAt(int x, int y);
void GOB_PushOutRight(GXObject *obj, FrameInfo *fi);
void GOB_PushOutLeft(GXObject *obj, FrameInfo *fi);
void GOB_PushOutDown(GXObject *obj, FrameInfo *fi);
void GOB_PushOutUp(GXObject *obj, FrameInfo *fi);
void GOB_KeepOutOfTiles(GXObject *obj);
void PlayerBeginState(GXPlayer *player);
E_TILE M1_GetAttributeFlagsAt(int x, int y);
E_TILE M1_GetSolidFlagsAt(M1Level *lev, int x, int y);
int PlayerInWater(GXPlayer *player);
int PlayerGetWaterSlowdown(GXPlayer *player);
void PlayerBubbleInit(GXObject *bubble, int bRemoved);
void BubbleDraw(Bubble *obj);
void SandDraw(SandGrain *obj);
void PlayerSpawnSand(GXPlayer *player);
int PlayerApplyConveyors(GXPlayer *player);
void PlayerApplySuctionX(GXPlayer *player);
void PlayerApplySuctionY(GXPlayer *player);
int PlayerCheckBounceRequest(GXPlayer *player);
int PlayerHitWallLeft(GXPlayer *player);
int PlayerHitWallRight(GXPlayer *player);
void PlayerCheckWalls(M1Level *lev, GXPlayer *player);
void PlayerMoveX(GXPlayer *player);
void PlayerMoveY(GXPlayer *player);
int PlayerFollowGround(M1Level *lev, GXPlayer *player);
int PlayerCheckLanding(GXPlayer *player);
void GOB_MakeSplash(GXObject *obj);
void PlayerCheckSplash(GXPlayer *player);
void PlayerNudgeOffLedge(GXPlayer *player);
int PlayerHasLowCeiling(GXPlayer *player);
int PlayerAtNoLeapTile(GXPlayer *player);
uint PlayerBreakTilesAtHotspots(GXPlayer *player);
int PlayerHitFloorOrCeiling(GXPlayer *player);
int PlayerTryGrabWall(GXPlayer *player);
int PlayerFlagWallAhead(void);
void PlayerFollowClimbObject(GXPlayer *player);
void PlayerGrabClimbObject(GXObject *plat, CollideInfo *clid, int side);
void PlayerTouchSolidTop(void);
int PlayerRecordCrushSide(GXPlayer *player);
int PlayerCheckStillOnWall(GXPlayer *player);
void PlayerStartPowerUpAnim(void);
void PlayerClearActivePowerUps(GXPlayer *player);
void PlayerStorePowerUp(void);
void PlayerSwallowEatenObject(void);
void PlayerEatObject(GXObject *obj);
void PlayerScaleProjectileSpeed(GXObject *proj);
void PlayerAimProjectile(GXPlayer *player, GXObject *proj);
void PlayerBreatheOrSpit(GXPlayer *player);
void PlayerClearMouthFull(void);
void PlayerHoldEatenObject(GXPlayer *player);
int PlayerCheckAirTail(GXPlayer *player);
int PlayerCheckAirTongue(GXPlayer *player);
void PlayerScanFaceObject(GXPlayer *player, GXObject *obj);
void PlayerScanFaceTiles(GXPlayer *player);
void PlayerClearFaceScan(void);
void PlayerScanFaceWall(GXPlayer *player);
int PlayerCountFaceScan(void);
void PlayerFollowFacePlatform(GXPlayer *player);
int PlayerFaceLeftCovered(GXPlayer *player);
int PlayerFaceRightCovered(GXPlayer *player);
int PlayerFaceTopCovered(GXPlayer *player);
int PlayerFaceBottomCovered(GXPlayer *player);
int PlayerOnFaceWall(GXPlayer *player);
int PlayerCanGrabFaceWall(GXPlayer *player);
int PlayerTryGrabFaceWall(GXPlayer *player);
int PlayerCheckAirActions(GXPlayer *player);
int PlayerCheckBounceDive(GXPlayer *player);
void PlayerEaseUpright(GXPlayer *player);
void PlayerResetAngleAndScale(GXPlayer *player);

/* player_ground.c */
void PlayerOldMan(GXPlayer *player);
void InitPlayerOldMan(GXPlayer *player);
int PlayerContourDistAt(M1Level *lev, GXPlayer *player, int x, int y);
void PlayerStand(GXPlayer *player);
void InitPlayerStand(GXPlayer *player);
void PlayerSlide45(GXPlayer *player);
void InitPlayerSlide45(GXPlayer *player);
void PlayerSlide45Jump(GXPlayer *player);
void InitPlayerSlide45Jump(GXPlayer *player);
void PlayerPush(GXPlayer *player);
void InitPlayerPush(GXPlayer *player);
void PlayerAirSteer(GXPlayer *player, int accel);
int PlayerWalkOrRun(GXPlayer *player, int accel);
void PlayerWalk(GXPlayer *player);
void StartPlayerWalk(GXPlayer *player);
void InitPlayerWalk(GXPlayer *player);
int PlayerCheckGroundActions(GXPlayer *player);
void PlayerRun(GXPlayer *player);
void InitPlayerRun(GXPlayer *player);
void PlayerStandJumpStart(GXPlayer *player);
void InitPlayerStandJumpStart(GXPlayer *player);
void PlayerStandJump(GXPlayer *player);
void StartPlayerStandJump(GXPlayer *player);
void InitPlayerStandJump(GXPlayer *player);
void PlayerFall(GXPlayer *player);
void StartPlayerFall(GXPlayer *player);
void InitPlayerFall(GXPlayer *player);
void PlayerFalling(GXPlayer *player);
void StartPlayerFalling(GXPlayer *player);
void InitPlayerFalling(GXPlayer *player);
void PlayerJumpSwallow(GXPlayer *player);
void InitPlayerJumpSwallow(GXPlayer *player);
void PlayerJumpTongueLash(GXPlayer *player);
void InitPlayerJumpTongueLash(GXPlayer *player);
void PlayerJumpTongueLashUp(GXPlayer *player);
void InitPlayerJumpTongueLashUp(GXPlayer *player);
void PlayerJumpTailWhack(GXPlayer *player);
void InitPlayerJumpTailWhack(GXPlayer *player);
void PlayerStopFall(GXPlayer *player);
void InitPlayerStopFall(GXPlayer *player);
void PlayerStopFalling(GXPlayer *player);
void InitPlayerStopFalling(GXPlayer *player);
void PlayerRunJumpStart(GXPlayer *player);
void InitPlayerRunJumpStart(GXPlayer *player);
void PlayerRunJump(GXPlayer *player);
void InitPlayerRunJump(GXPlayer *player);
void PlayerRunFall(GXPlayer *player);
void InitPlayerRunFall(GXPlayer *player);
void PlayerRunStopFall(GXPlayer *player);
void InitPlayerRunStopFall(GXPlayer *player);
void PlayerFaceSkew(GXPlayer *player);
void InitPlayerFaceSkew(GXPlayer *player);
void PlayerFaceTurn(GXPlayer *player);
void InitPlayerFaceTurn(GXPlayer *player);
void PlayerFaceStick(GXPlayer *player);
void InitPlayerFaceStick(GXPlayer *player);
void PlayerSkid(GXPlayer *player);
void InitPlayerSkid(GXPlayer *player);
void PlayerRunSkidStop(GXPlayer *player);
void InitPlayerRunSkidStop(GXPlayer *player);
void PlayerRunSkidding(GXPlayer *player);
void InitPlayerRunSkidding(GXPlayer *player);
void PlayerRunSkid(GXPlayer *player);
void InitPlayerRunSkid(GXPlayer *player);
void PlayerRunTurnStop(GXPlayer *player);
void InitPlayerRunTurnStop(GXPlayer *player);
void PlayerRunTurn(GXPlayer *player);
void InitPlayerRunTurn(GXPlayer *player);
void PlayerTurn(GXPlayer *player);
void InitPlayerTurn(GXPlayer *player);
void PlayerTailSlashSteer(GXPlayer *player, int accel);
void PlayerTailSlash(GXPlayer *player);
void StartPlayerTailSlash(GXPlayer *player);
void InitPlayerTailSlash(GXPlayer *player);
void PlayerDuck(GXPlayer *player);
void InitPlayerDuck(GXPlayer *player);
void PlayerUnDucking(GXPlayer *player);
void InitPlayerUnDucking(GXPlayer *player);
void PlayerDucking(GXPlayer *player);
void InitPlayerDucking(GXPlayer *player);
void PlayerTongueLash(GXPlayer *player);
void InitPlayerTongueLash(GXPlayer *player);
void PlayerSwallow(GXPlayer *player);
void InitPlayerSwallow(GXPlayer *player);

/* player_crawl.c */
void PlayerSideCrawl(GXPlayer *player);

/* util.c */
int UTL_ReallyRandom32(void);
int UTL_ReallyRandom(int range);
void DrawRect(int x, int y, int w, int h, uint rgb555, uint pixc);
void PAL_RgbToHsv(int *color);
void PAL_HsvToRgb(int *color);
void UTL_AdjustPLUT(ushort *src, ushort *dst, int hue, int saturation, int value);
int UTL_CoarseAngle(int x1, int y1, int x2, int y2);

/* password.c */
void M1_MakePassword(char *password);
int M1_ApplyPassword(char *password);
int PASS_Check(char *password);
void PASS_SetChecksum(char *password);
void PASS_PutBits(byte *pBits, int value, int bitPos, int nBits);
int PASS_GetBits(byte *pBits, int bitPos, int nBits);
void PASS_Encode(char *text, byte *pBits, int nBits);
int PASS_Decode(byte *pBits, char *text);
void M1_StartFromPassword(void);

/* map.c */
void MapTvInit(MapTv *obj, int bRemoved);
void MapTvDoit(MapTv *obj);
void MapTvDraw(MapTv *obj);
MapTv *M1_FindTvForLevel(int level);
MapTv *M1_FindOtherWorldTv(void);
MapTv *M1_FindMarkedTv(void);
MapTvPicture *M1_FindTvPictureForLevel(int level);
GXObject *M1_FindObjectByType(E_OBJTYPE type);
int M1_CountBarRemotes(void);
int M1_NthBarRemoteLevel(int level, int n);
void RemoteBarDoit(RemoteBar *bar);
int RemoteBarSlotX(RemoteBar *bar, int level);
int RemoteBarSlotOf(RemoteBar *bar, int level);
int RemoteBarSlide(RemoteBar *bar);
void RemoteBarDraw(RemoteBar *bar);
void MapSceneryInit(MapScenery *obj, int bRemoved);
void MapSceneryDoit(MapScenery *obj);
void MapSceneryDraw(MapScenery *obj);
void MapTvPictureInit(MapTvPicture *obj, int bRemoved);
void MapTvPictureDoit(MapTvPicture *obj);
void MapTvPictureDraw(MapTvPicture *obj);
void MapPlayerInit(MapPlayer *player);
void MapPlayerDrawWarp(int x, int y);
void MapPlayerDoit(MapPlayer *obj);
int MapPlayerPlaceAtTv(MapPlayer *player, int tvId);
void MapPlayerFindNextPath(MapPlayer *player, MapTv *tv, int fromTvId);
void MapPlayerChooseTurn(MapPlayer *player);
void MapPlayerDraw(MapPlayer *obj);
void MapPlayerFaceDirection(MapPlayer *player, int dx, int dy);
void MapPlayerTurnStep(MapPlayer *player);
void MapPlayerClid(void);

/* list.c */
void LST_InsertNodeBefore(NodeType *node, NodeType *objToPut);
void LST_InsertNodeAfter(NodeType *currentNode, NodeType *nodeToInsert);
void LST_DetachNode(NodeType *node);
void LST_AddNode(ListType *list, NodeType *obj);
NodeType *LST_PopNode(ListType *list);
void LST_Init(ListType *list);

/* tiles.c */
void TILE_KillPlayer(int unused, GXObject *obj);
int TILES_CheckHorizForcedScroll(GXObject *obj, TileHitFunc *pfnHit);
int TILES_CheckVertForcedScroll(GXObject *obj, TileHitFunc *pfnHit);
M1Block *TILES_GetBlockAddress(RM_Map *map, M1Block *PTR32 *blocks, int x, int y);
int TILES_CheckOneXPoint(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit, int yOffset);
int TILES_CheckXTileClid(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit);
int TILES_CheckYTileClid(M1Level *lev, GXObject *obj, TileHitFunc *pfnHit);
int TILE_PushRight(GXObject *obj, M1Block *block);
int TILE_PushLeft(GXObject *obj, M1Block *block);
int TILE_PushDown(GXObject *obj, M1Block *block);
int TILE_PushUp(GXObject *obj, M1Block *block);
int TILE_SolidGround(GXObject *obj, M1Block *block);
int TILE_PushPlayerRight(GXObject *obj, M1Block *block);
int TILE_PushPlayerLeft(GXObject *obj, M1Block *block);
int TILE_PushPlayerDown(GXObject *obj, M1Block *block);
int TILE_PushPlayerUp(GXObject *obj, M1Block *block);
int TILE_PlayerSolidGround(GXObject *obj, M1Block *block);
int TILE_SlopeLeft(GXObject *obj, M1Block *block);
int TILE_SlopeRight(GXObject *obj, M1Block *block);
int TILE_SlopeCeiling(GXObject *obj, M1Block *block);
int TILE_SlopeGround(GXObject *obj, M1Block *block);
int TILE_Deadly(GXObject *obj, M1Block *block);
int TILE_DeadlyLeft(GXObject *obj, M1Block *block);
int TILE_DeadlyRight(GXObject *obj, M1Block *block);
int TILE_DeadlyUp(GXObject *obj, M1Block *block);
int TILE_DeadlyDown(GXObject *obj, M1Block *block);
int TILE_DeadlyGround(GXObject *obj, M1Block *block);
int TILE_DeadlyLowerHalf(GXObject *obj, M1Block *block);
int TILE_Hurt(GXObject *obj, M1Block *block);
int TILE_HurtLeft(GXObject *obj, M1Block *block);
int TILE_HurtRight(GXObject *obj, M1Block *block);
int TILE_HurtUp(GXObject *obj, M1Block *block);
int TILE_HurtDown(GXObject *obj, M1Block *block);
int TILE_HurtGround(GXObject *obj, M1Block *block);
int TILE_ReportRemove(GXObject *obj, M1Block *block);
int TILE_BounceUp(GXObject *obj, M1Block *block);
int TILE_BounceDown(GXObject *obj, M1Block *block);
int TILE_BounceRight(GXObject *obj, M1Block *block);
int TILE_BounceLeft(GXObject *obj, M1Block *block);

/* effects.c */
void ParticleDraw(Particle *obj);
void EFECT_AddPuff(int x, int y, int direction, int angle, int priority);
void Obj288Init(GXObject *obj, int bRemoved);
void Obj288Doit(GXObject *obj);
void Obj288Draw(GXObject *obj);
void Obj289Init(GXObject *obj, int bRemoved);
void Obj289Doit(GXObject *obj);
void Obj289Draw(GXObject *obj);
void Obj290Init(GXObject *obj, int bRemoved);
void Obj290Doit(GXObject *obj);
void Obj290Draw(GXObject *obj);
void EFECT_AddWhackStar(GXObject *obj, int x, int y);
void EFECT_AddWhackBetween(GXObject *obj, CollideInfo *clid);

/* zoom.c */
int ZOOM_UnscaleX(int x, int invZoom);
int ZOOM_UnscaleY(int y, int invZoom);
void ZOOM_ApplyToObject(GXObject *obj);
void ZOOM_ApplyToObjectShifted(GXObject *obj);
int BOSS_RunStateScript(GXObject *boss, int state);
void ZOOM_CentreCameraX(int a, int b, int c, int order);
void ZOOM_CentreCameraY(int a, int b, int c, int order);
void ZOOM_FrameTargets(GXObject *a, GXObject *b, GXObject *c);

/* rez_boss.c */
void GOB_AddSpark(GXObject *obj, int bStill);
void RezThrownRemoteDoit(GXObject *obj);
void RezBossThrowRemote(RezBoss *rez);
void RezBombDoit(GXObject *obj);
void RezBossDropBomb(RezBoss *rez, int x, int y);
void RezBossShoot(RezBoss *rez);
void RezBossDrawBeam(RezBoss *rez, int angle);
void RezBossInit(RezBoss *obj, int bRemove);
int BOSS_ReadWord(byte **seq);
void RezBossDoit(RezBoss *rez);
void RezBossDraw(RezBoss *obj);
int GOB_LineHitsBox(GXObject *obj, int top, int bottom, int left, int right, int x0, int y0, int x1, int y1);
int RezBossBeamHitsGex(void);
void RezBossClid(RezBoss *obj, CollideInfo *clid);
void RezArenaPartDraw(GXObject *obj);
void RezArenaMonitorInit(RezMonitor *obj, int bRemoved);
void RezArenaMonitorDoit(RezMonitor *obj);
void RezArenaMonitorDraw(RezMonitor *obj);
void RezArenaTvDoit(RezTv *obj);
void RezArenaTvDraw(RezTv *obj);
void ZoomCamInit(void);
void ZoomCamDoit(void);
void RezArenaTurretInit(RezTurret *obj, int bRemoved);
void RezArenaTurretDoit(RezTurret *obj);
void RezArenaTurretClid(RezTurret *obj, CollideInfo *clid);
void Obj240Init(GXObject *obj, int bRemoved);
void Obj240Doit(GXObject *obj);
void Obj240Draw(GXObject *obj);
void Obj291Init(GXObject *obj, int bRemoved);
void Obj291Doit(GXObject *obj);
void Obj291Draw(GXObject *obj);

/* gob_pos.c */
void GOB_MakePosAbsolute(GXObject *obj);
void GOB_MakePosRelative(GXObject *obj);
void GOB_MakeTreePosRelative(GXObject *obj);

/* breath.c */
int BreathWallHit(GXObject *obj, M1Block *block);
void BreathCheckWallAt(Breath *obj, int x, int y);
int BreathCheckWalls(Breath *obj);
void BreathSpawnPuffs(Breath *obj, int bIce);
void FireBreathInit(Breath *obj);
void FireBreathDoit(Breath *obj);
void FireBreathDraw(Breath *obj);
int BurningObjUpdate(BurningObj *obj, int paletteSet);
void BurningObjDraw(BurningObj *obj);
void BurnObjectTree(BurningObj *obj, int direction);
void FireBreathClid(Breath *obj, CollideInfo *clid);
void ElectricBreathInit(Breath *obj);
void ElectricBreathDoit(Breath *obj);
void ElectricBreathDraw(Breath *obj);
void ShockedObjDraw(ShockedObj *obj);
void ShockObjectTree(ShockedObj *obj);
void ElectricBreathClid(Breath *obj, CollideInfo *clid);
void IceBreathInit(Breath *obj);
void IceBreathDoit(Breath *obj);
void IceBreathDraw(Breath *obj);
void UnfreezeObjectTree(FrozenObj *obj);
void UnfreezeWholeObject(GXObject *obj);
void IceBlockDoit(IceBlock *obj);
void IceBlockSpawnShards(IceBlock *obj);
void IceBlockDraw(IceBlock *obj);
void IceBlockBreak(IceBlock *obj);
void IceBlockClid(IceBlock *obj, CollideInfo *clid);
void FrozenObjDraw(FrozenObj *obj);
void FreezeObjectTree(FrozenObj *obj);
void FreezeWholeObject(GXObject *obj);
void IceBreathClid(IceBlock *obj, CollideInfo *clid);
void Breath369OnHit(void);
void Breath369Init(Breath *obj);
void Breath369Doit(Breath *obj);
void Breath369Draw(Breath *obj);
void Breath369Clid(Breath *obj, CollideInfo *clid);

/* script_obj.c */
byte *SCRIPT_RunForObject(GXObject *obj, GXAniScript *ctx, byte *script, int event);
void ScriptObjInit(GXObject *obj, int bRemoved);
void ScriptPathObjInit(GXObject *obj, int bRemoved);
void ScriptObjClid(GXObject *obj, CollideInfo *clid);
void ScriptPlatformClid(GXObject *obj, CollideInfo *clid);
void SCRIPT_RunObjectScripts(GXObject *obj);
void ScriptObjDoit(GXObject *obj);
void ScriptPathObjDoit(GXObject *obj);
void ScriptObjDraw(GXObject *obj);

/* portal.c */
void PortalDraw(PortalDoor *obj);
void DrawPulsingRed(GXObject *obj);

/* platform.c */
void GOB_DrawWithParentOffset(GXObject *obj);
void PlatformPathSkip(Platform *plat, int nPoints);
void PlatformPathMove(Platform *plat);
void PlatformInitPathState(void);
void PlatformFallState(Platform *plat);
void PlatformInitFallState(Platform *plat);
void PlatformStopState(void);
void PlatformInitStopState(Platform *plat);
void PlatformDoit(Platform *plat);
void PlatformDraw(Platform *obj);
void GOB_InitPath(Platform *obj);
void PlatformInit(Platform *plat);
void PlatformPushAside(Platform *plat, GXObject *obj);
void PlatformCrushPlayer(Platform *plat, GXObject *player);
void PlatformCollide(Platform *plat, CollideInfo *clid);
void PlatformClid(Platform *plat, CollideInfo *clid);

/* powerup.c */
void PowerUpClid(PowerUp *obj, CollideInfo *pClid);
void PowerUpDoit(PowerUp *obj);
void PowerUpDraw(PowerUp *obj);
void PowerUpDrawShell(PowerUp *obj);
void PowerUpInit(PowerUp *obj);
void GoldenFlyInit(GoldenFly *obj, int bRemoved);
void GoldenFlyDoit(GoldenFly *obj);
void GoldenFlyDraw(GoldenFly *obj);
void CollectFlyClid(GoldenFly *obj, CollideInfo *clid);

/* script.c */
byte *SCRIPT_Interpret(GXObject *obj, GXAniScript *ctx, byte *script);
void SCRIPT_Error(char *message);

/* rez_effect.c */
void GOB_DisplayObjectAutoScaled(GXObject *obj);
void RezInit(GXObject *obj);
void RezInDraw2(GXObject *obj);
void RezInDraw(GXObject *obj);
void RezOutDraw2(GXObject *obj);
void RezOutDraw(GXObject *obj);
void RezInObject(GXObject *obj);
void RezOutObject(GXObject *obj);
void RezOutAll(GXObject *rezObj);

/* turtle.c */
int TurtleGetNeckCurve(int along);
void TurtleScaleForAngleTable(int *dx, int *dy);
void TurtleHeadUpdate(GXObject *headObj);
void TurtleNeckSegmentUpdate(TurtleNeck *obj);
void TurtleChooseAttackDirection(GXObject *obj);
void TurtleHeadClid(GXObject *obj, CollideInfo *clid);
int TurtleHeadAttack(GXObject *turtle);

/* async.c */
int UTL_FixMul(int a, int b);
void ASYNC_LoadFileToMem(CDIO_Directory *dir, int fileNo, AsyncLoad *load, void *dest, int destSize);
void ASYNC_MarkDone(uint (*ioReq)[7]);
int ASYNC_DoneLoading(AsyncLoad *load);

/* script_events.c */
void ScriptObjStepX(GXObject *obj, int dx);
void ScriptObjStepY(GXObject *obj, int dy);
int SCRIPT_EventGxHit(void);
int SCRIPT_EventHitGx(void);
int SCRIPT_EventHitPlat(void);
int SCRIPT_EventHitRight(GXObject *obj);
int SCRIPT_EventHitLeft(GXObject *obj);
int SCRIPT_EventHitGround(GXObject *obj);
int SCRIPT_EventHit45Up(GXObject *obj);
int SCRIPT_EventHit45Down(GXObject *obj);
int SCRIPT_EventLedgeRight(GXObject *obj);
int SCRIPT_EventLedgeLeft(GXObject *obj);
int SCRIPT_Event45Right(GXObject *obj);
int SCRIPT_Event45Left(GXObject *obj);
int SCRIPT_EventPCall(GXObject *obj);
int SCRIPT_EventHitCeiling(GXObject *obj);
int SCRIPT_EventTopWall(GXObject *obj);
int SCRIPT_EventGotSpit(GXObject *obj);
int SCRIPT_EventEndPath(GXObject *obj);
int SCRIPT_EventWhacked(void);
int SCRIPT_EventHitMonster(void);
int SCRIPT_EventHitContour(GXObject *obj);
int SCRIPT_EventContourGone(GXObject *obj);
int SCRIPT_EventFlamed(GXObject *obj);
int SCRIPT_EventButtonPressed(GXObject *obj);
int SCRIPT_EventVoiceFinished(GXObject *obj);
int SCRIPT_EventWallBreak(GXObject *obj);
int SCRIPT_EventRemoved(void);
void ScriptObjMoveX(GXObject *obj);
void ScriptObjMoveY(GXObject *obj);

/* util_angle.c */
int UTL_TableDistance(int dx, int dy);
int UTL_TableAngle(int dx, int dy);
int UTL_AngleMinus64(int angle);
int UTL_AngleMinus128(int angle);
int UTL_AnglePlus64(int angle);

/* sun_snake.c */
int SunSnakeGetArc(int from, int to, int pos);
void SunSnakeChooseHoles(int *fromX, int *fromY, int *toX, int *toY);
void SunSnakeDebrisDoit(GXObject *debris);
void SunSnakeAddDebris(SunSnake *obj);
void SunSnakeResetParts(int x, int y);
void SunSnakeUpdatePart(SunSnake *part);
void SunSnakeStartDive(void);
int SunSnakeUpdate(void);
void SunSnakeShadowDraw(GXObject *obj);
void SunSnakeCameraDoit(GXObject *obj);
void SunSnakeInit(SunSnake *obj, int bRemoved);
void SunSnakeDoit(SunSnake *obj);
void SunSnakeDraw(SunSnake *obj);
void SunSnakeClid(SunSnake *obj, CollideInfo *clid);

/* objects.c */
void FlatulatorDraw(GXObject *obj);
void PerspBlockInit(PerspBlock *obj);
void PerspBlockDoit(PerspBlock *obj);
void PerspBlockDraw(PerspBlock *obj);
void PerspBlockClid(PerspBlock *obj, CollideInfo *clid);
void IntroDistanceInit(IntroDistance *obj, int bRemoved);
void BonusClockInit(BonusClock *obj, int bRemoved);
void BonusClockDoit(BonusClock *obj);
void BonusClockDraw(GXObject *obj);
void BonusClockClid(GXObject *obj, CollideInfo *clid);
void LightningInit(GXObject *obj, int bRemoved);
void LightningDoit(Lightning *obj);
void LightningDraw(GXObject *obj);
void FlameInit(GXObject *obj, int bRemoved);
void FlameDoit(GXObject *obj);
void FlameDraw(GXObject *obj);
void RedPulseInit(RedPulse *obj, int bRemove);
void RedPulseDoit(RedPulse *obj);
void RedPulseDraw(RedPulse *obj);
void Obj308Init(GXObject *obj, int bRemoved);
void Obj308Doit(GXObject *obj);
void Obj308Draw(GXObject *obj);
void RainInit(Rain *obj);
void RainDoit(void);
void RainDraw(Rain *obj);
void SuctionTubeInit(SuctionTube *obj, int bRemoved);
void SuctionTubeDoit(SuctionTube *obj);
void SuctionTubeClid(SuctionTube *obj, CollideInfo *clid);
void SuctionTubeDraw(SuctionTube *obj);

/* morphina.c */
void MorphinaInit(Morphina *obj, int bRemoved);
void MorphinaSmokeDoit(Morphina *smoke);
void MorphinaBurnDraw(Morphina *obj);
void MorphinaDefeated(Morphina *obj);
void MorphinaDoit(Morphina *obj);
void MorphinaDraw(Morphina *obj);
void MorphinaClid(Morphina *obj, CollideInfo *clid);

/* skulls.c */
void SkullWheelInit(SkullWheel *obj, int bRemoved);
void SkullWheelDoit(SkullWheel *obj);
void SkullWheelDraw(SkullWheel *obj);
void CyanSkullInit(CyanSkull *obj, int bRemoved);
void CyanSkullDoit(CyanSkull *obj);
void CyanSkullDraw(CyanSkull *obj);
void CyanSkullClid(CyanSkull *obj, CollideInfo *clid);

/* scripted_objects.c */
void SceneryInit(Scenery *obj, int bRemoved);
void SceneryDoit(Scenery *obj);
void SceneryDraw(Scenery *obj);
void SceneryClid(Scenery *obj, CollideInfo *clid);
void PlatformScriptedInit(Platform *obj, int bRemoved);
void PlatformScriptedDoit(Platform *obj);
void PlatformScriptedDraw(Platform *obj);
void PlatformScriptedClid(Platform *obj, CollideInfo *clid);
void HazardScriptedInit(Platform *obj, int bRemoved);
void HazardScriptedDoit(Platform *obj);
void HazardScriptedDraw(Platform *obj);
void HazardScriptedClid(Platform *obj, CollideInfo *clid);
void PlatformPathInit(Platform *obj, int bRemoved);
void PlatformPathDoit(Platform *obj);
void PlatformPathDraw(Platform *obj);
void PlatformPathClid(Platform *obj, CollideInfo *clid);
void HazardPathInit(Platform *obj, int bRemoved);
void HazardPathDoit(Platform *obj);
void HazardPathDraw(Platform *obj);
void HazardPathClid(Platform *obj, CollideInfo *clid);
void PortalDoorInit(PortalDoor *obj);
void SineMoveDoit(SineMover *obj);
void SineMoveInit(SineMover *obj, int bRemoved);

/* gfx.c */
void GFX_InitCelLists(void);
void GFX_CloseBackgroundCelList(void);
void GFX_RenderFrame(int bDraw);

/* draw_cache.c */
void DRAW_AddImageCels(CD_UIMAGE *image, short x, short y, ushort *plut, uint pixc, uint flipFlags, short interpDx, short interpDy);
uint DRAW_PixcToRGB(uint pixc);
void DRAW_CacheInit(void);
void DRAW_CacheClear(int bResetAll);
DrawCacheSlot *DRAW_CacheImage(CD_UIMAGE *image);
void DRAW_UnpackImage(uint *dst, int *src, int size);
void DRAW_QueueSlotUpload(DrawCacheSlot *slot, CD_IMAGEPART *part, byte *data, int depth);
DrawCacheSlot *DRAW_CacheImageMulti(CD_UIMAGE *image);
void DRAW_ClearOverlappingSlots(RectT *rect, int bForever);
void DRAW_AllocStaticVram(RectT *rect);
ushort DRAW_CacheClut(ushort *plut);
void DRAW_UncacheClut(ushort *plut);
void DRAW_UncacheImage(CD_UIMAGE *image);

/* gfx_frame.c */
void GFX_InitStaticNoise(void);
void GFX_Init(void);
void GFX_OpenGraphics(void);
void GFX_CloseGraphics(void);
void GFX_SetNoBackground(void);
void GFX_DrawBackground(uint rgb555);
void GFX_FlipBuffers(void);
void GFX_PresentFrame(int bFlip);
void GFX_ShowBannerOnce(void);

/* fade.c */
void PAL_StepFade(void);
void PAL_ResetFade(void);
int PAL_StartFade(int fadeInTime, int minR, int maxR, int minG, int maxG, int minB, int maxB);
void PAL_WaitForFade(void);

/* text.c */
void TXT_LoadFont(FONTType *font, CDIO_Directory *dir, int fileNo);
void TXT_UnloadFont(FONTType *font);
void TXT_DrawPrint(char *str);
void TXT_DrawPrintP(int x, int y, char *txt);
void TXT_DrawPrintFP(int x, int y, char *txt, ...);
int TXT_PixelLength(char *text);

/* tilemap.c */
void RM_DrawTiles(RM_Map *map, M1Tile *tiles, int camX, int camY);
void RM_DrawScreen(RM_Screen *screen, M1Tile *tiles, int x, int y);
M1Block *RM_GetBlockAt(RM_Map *map, M1Block *PTR32 *blocks, int x, int y);
ushort *RM_GetCellAt(RM_Map *map, uint x, uint y);
void RM_LinkLoPriCels(void);
void RM_LinkHiPriCels(void);
void RM_LoadTextures(void *PTR32 *blockList, uint rootPtr);
void RM_ExtraResolve(CD_UIMAGE *image);
void RM_ClearTexInfoTable(void);

/* transition.c */
void M1_LevelTransition(void);
void M1_TransitionWipe(void);
void M1_TransitionGexAnim(void);

/* gob_textures.c */
void PAR_DrawParaObject(ParaObject *obj, int x, int y);
void GOB_LoadTextures(void *PTR32 *blockList, uint rootPtr);
void GOB_ExtraResolve(CD_UIMAGE *image);
void GOB_ClearTexInfoTable(void);

/* gob_draw.c */
void DRAW_InitPrimBuffer(void);
void GOB_DisplayObjectScaleAndRotate(GXObject *obj);
int UTL_FixedMul(int a, int b);
void UTL_RotatePoint(int *x, int *y, int angle);
void GOB_DisplayObjectScaled(GXObject *obj);
void GOB_DisplayCelToQuad(GXObject *obj, int imageIndex, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
void RezzifyPLUT(ushort *plut);
void GOB_RezzifyObject(GXObject *obj);
void GOB_DisplayObject(GXObject *obj);
void DrawARect(void *cel, int x, int y, int w, int h, uint rgb555, uint pixc);

/* text_format.c */
char *TXT_FormatString(char *dest, char *src, va_list args);
char *TXT_NumberToString(uint value, char *buffer, uint base);

/* gpu.c */
int ResetGraph(void);
int ClearImage(RectT *rect, uchar r, uchar g, uchar b);
void DrawPrim(P_TAG *prim);
void GFX_DrawCelList(P_TAG *list);
int DrawSync(int mode);
ushort GetClut(int x, int y);
ushort GetTPage(int tp, int abr, int x, int y);
void GFX_CopyBlockToVram(RectT *rect, ushort *srcPixels);
DISPENV *PutDispEnv(DISPENV *env);
DRAWENV *PutDrawEnv(DRAWENV *env);
void SetDefDispEnv(DISPENV *env, short x, short y, short w, short h);
DRAWENV *SetDefDrawEnv(DRAWENV *env, short x, short y, short w, short h);
void GFX_SetGfxOpen(bool open);
void SetDrawMode(DR_MODE *p, int dfe, int dtd, int tpage);
int SetGraphDebug(void);
void GPU_DrawSprt_4bpp(SPRT *prim);
void GPU_DrawSprt_8bpp(SPRT *prim);
void GPU_DrawSprt_16bpp(SPRT *prim);
void GPU_DrawSprtSemi_4bpp(SPRT *prim);
void GPU_DrawSprtSemi_8bpp(SPRT *prim);
void GPU_DrawSprtSemi_16bpp(SPRT *prim);
void GPU_DrawTile(int x, int y, int w, int h, ushort colour, int bSemi);

/* gpu_poly.c */
void GPU_DrawPolyFT4_8bpp(POLY_FT4 *prim, int bSemi);
void GPU_DrawTexSpan_8bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi);
void GPU_DrawPolyFT4_16bpp(POLY_FT4 *prim, int bSemi);
void GPU_DrawTexSpan_16bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi);
void GPU_DrawPolyFT4_4bpp(POLY_FT4 *prim, int bSemi);
void GPU_DrawTexSpan_4bpp(int xFrom, int xTo, int u, int v, int uTo, int vTo, int y, int bSemi);

#endif
