/* Windows: keeps the clock of the game in step with the screen. Without it the pictures can come just when the screen
   takes the next one. Then some are shown for three refreshes and some for one, which looks like stuttering */
#include "gex.h"

#include <SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <dwmapi.h>

/* Call it right after a picture was shown. It should come in the middle between two refreshes of the screen */
void VID_FollowScreen(void)
{
    DWM_TIMING_INFO info;
    Sint64 now;
    Sint64 period;
    Sint64 phase;
    Sint64 tick;
    Sint64 rest;

    now = (Sint64)SDL_GetPerformanceCounter();
    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (bTrace != 0 || FAILED(DwmGetCompositionTimingInfo(NULL, &info)) || info.qpcRefreshPeriod == 0) {
        return;
    }
    period = (Sint64)info.qpcRefreshPeriod;
    /* Only if a tick takes a whole number of refreshes: 60 or 120 Hz, also 59.94, but not 75 or 144 */
    tick = (Sint64)SDL_GetPerformanceFrequency() / TICKS_PER_SECOND;
    rest = (tick + period / 2) % period - period / 2;
    if (rest < -tick / 100 || rest > tick / 100) {
        return;
    }
    phase = (now - (Sint64)info.qpcVBlank) % period;
    if (phase < 0) {
        phase += period;
    }
    if (phase < period / 4 || phase > period * 3 / 4) {
        SYS_ShiftClock((int)(period / 2 - phase));
    }
}
#else
void VID_FollowScreen(void)
{
}
#endif
