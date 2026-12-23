#include "gex.h"

/* 0x4206B0
   SND_VoicePlay, but 0 with speech off */
int SND_VoicePlayIfEnabled(int situation)
{
    if (bVoiceEnabled == 0) {
        return 0;
    }
    return SND_VoicePlay(situation);
}
