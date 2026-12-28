/* What the two hidden games have in common, see gex_hidden.h. Portals in "The Project" (LV_SCIFI_SL68) lead to them.

   The original has no way back to Gex: after each round they start again. Here "New game" (F2) leads to the title */
#include "gex_hidden.h"

/* The levels of the two games start their programs. false = it is a level of Gex */
bool GAME_ChooseHiddenGame(E_LEVEL level)
{
    switch (level) {
    case LV_SECRET6:
        iAppState = APP_BREAKOUT;
        return true;
    case LV_BONUS_6:
        iAppState = APP_SHOOTER;
        return true;
    default:
        return false;
    }
}

/* 0x0657C in gxextra, 0x033B0 in gxsupprt
   false = it is not on this disc */
static bool GAME_LoadHiddenLevel(E_LEVEL level)
{
    iCurrentLevel = level;
    M1_BeginLoadingLevel();
    bLevelLoaded = 1;
    if (iCurrentLevel != level || pLevelBuffer->lvl_part == NULL) {
        M1_EndOfLevel();
        return false;
    }
    M1_RelocateLevel(pLevelBuffer);
    iPlayingLevel = iCurrentLevel;
    return true;
}

/* 0x0639C in gxextra, 0x030B4 in gxsupprt */
static void GAME_EndHiddenRound(void)
{
    SND_StopMusic();
    iMusicPlaying = 0;
    if (bQuitGame == 0) {
        GFX_FadeToBlack(15);
    }
    PAL_StartFade(0, FADE_TO_BLACK);
    GFX_DrawBackground(1);
}

/* 0x067A4 in gxextra, 0x03528 in gxsupprt
   One round after the other, until the player wants a new game of Gex. pfnPlayTick: false = the round is over */
void GAME_RunHiddenGame(E_LEVEL level, void (*pfnStartRound)(void), bool (*pfnPlayTick)(void))
{
    int savedVolume;

    savedVolume = iMusicVolume;
    GFX_OpenGraphics();
    pPlayer = NULL;
    /* The original gets its random numbers from the hardware */
    UTL_SeedAllRandom(SYS_GetMicroseconds());
    TRACE_StartLevel();
    while (bQuitGame == 0 && !bNewGameRequested && GAME_LoadHiddenLevel(level)) {
        pfnStartRound();
        while (pfnPlayTick()) {
        }
        GAME_EndHiddenRound();
        M1_EndOfLevel();
    }
    iMusicVolume = savedVolume;
    /* The level select or a bonus level can lead here */
    bLevelSelectMode = 0;
    bInBonusLev = 0;
    iScore = 0;
    iAppState = APP_GAME;
}

/* The same file once, then again and again. Louder than in Gex */
void GAME_StartHiddenMusic(int track)
{
    iMusicPlaying = track;
    iLevelRespawnMusic = track;
    iMusicVolume = MUSIC_FULL_VOLUME;
    SND_SetMusicTrack(track);
    SND_SetMusicTrack(track);
    SND_ResumeMusic();
}

/* A frame of the only animation of the graphics; behind the last one it is the first one. NULL = there is none */
GXObFrame *GAME_GetHiddenFrame(GXLoadObject *graphics, int index)
{
    GXObFrame *frame;

    frame = GOB_GetAnimFrame(graphics, 0, index);
    return frame != NULL ? frame : GOB_GetAnimFrame(graphics, 0, 0);
}
