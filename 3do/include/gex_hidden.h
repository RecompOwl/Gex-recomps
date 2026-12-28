/* The two hidden games, Breakout and a space shooter. On the 3DO disc each of them is a program of its own, with an older
   version of the engine of Gex. Their levels are in the bigfile of Gex */
#ifndef GEX_HIDDEN_H
#define GEX_HIDDEN_H

#include "gex.h"

/* hidden_games.c */
bool GAME_ChooseHiddenGame(E_LEVEL level);
void GAME_RunHiddenGame(E_LEVEL level, void (*pfnStartRound)(void), bool (*pfnPlayTick)(void));
void GAME_StartHiddenMusic(int track);
GXObFrame *GAME_GetHiddenFrame(GXLoadObject *graphics, int index);

/* breakout.c, shooter.c */
void GAME_RunBreakout(void);
void GAME_RunShooter(void);

#endif
