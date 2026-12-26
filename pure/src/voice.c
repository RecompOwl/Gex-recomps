#include "gex.h"

/* 0x41F840
   Forgets all candidates and both loaded clips */
void SND_VoiceClearPool(void)
{
    nVoiceCandidates = 0;
    nVoiceCooldown = 0;
    aiVoiceBufferSituation[1] = 0;
    aiVoiceBufferSituation[0] = 0;
    iVoiceBuffer = 0;
}

/* 0x41F860
   Ring of the newest clips that may be loaded next, each with its situation */
void SND_VoiceAddCandidate(int fileNo, int vsit)
{
    aiVoiceCandidateFile[iVoiceCandidateHead] = fileNo;
    aiVoiceCandidateSituation[iVoiceCandidateHead] = vsit;
    iVoiceCandidateHead++;
    if (iVoiceCandidateHead >= (int)_countof(aiVoiceCandidateFile)) {
        iVoiceCandidateHead = 0;
    }
    if (nVoiceCandidates < (int)_countof(aiVoiceCandidateFile)) {
        nVoiceCandidates++;
    }
}

/* 0x41F8B0
   Empty; called after a clip starts */
void SND_VoiceOnPlay(void)
{
}

/* 0x41F8C0
   Makes all clips of a voice situation candidates */
void SND_VoiceAddSituation(int vsit)
{
    ushort *clips;
    int situation;
    int i;

    /* Only the forced situation, if there is a new one */
    if (bVoiceSituationChanged != 0 && vsit != iVoiceSituation) {
        return;
    }
    situation = iVoiceSituationOverride != 0 ? iVoiceSituationOverride : vsit;
    if (situation <= 0 || situation >= (int)_countof(apVoiceSituationClips)) {
        DEBUG_PrintToDebugger("ERROR: vsit #%ld out of range!!!\n", situation);
        return;
    }
    clips = apVoiceSituationClips[situation];
    if (clips == NULL) {
        return;
    }
    for (i = 0; clips[i] != 0; i++) {
        if (clips[i] < FIRST_VOICE_CLIP || clips[i] > LAST_VOICE_CLIP) {
            DEBUG_PrintToDebugger("ERROR: voicefx #%ld out of range!!!\n", clips[i]);
        }
        else {
            SND_VoiceAddCandidate(clips[i], vsit);
        }
    }
}

/* 0x41F950
   Chooses one of the candidates and loads it */
void SND_VoicePreloadRandom(void)
{
    int slot;
    int triesLeft;
    int fileNo;

    if (nVoiceCandidates == 0 || bWorldDirOpen == 0) {
        return;
    }
    triesLeft = 32;
    do {
        /* One of the newest entries, but not a clip from the last two loads */
        slot = iVoiceCandidateHead - UTL_ReallyRandom(nVoiceCandidates) - 1;
        if (slot < 0) {
            slot += _countof(aiVoiceCandidateFile);
        }
        fileNo = aiVoiceCandidateFile[slot];
        iVoiceLoadingSituation = aiVoiceCandidateSituation[slot];
        triesLeft--;
    } while ((aiVoiceBufferFile[0] == fileNo || aiVoiceBufferFile[1] == fileNo) && triesLeft != 0);
    if (fileNo == 0) {
        DEBUG_PrintToDebugger("ERROR: Bad Voice Index!!!\n");
        return;
    }
    SND_LoadVoice(pWorldDirectory, fileNo, iVoiceBuffer);
    bVoiceLoading = 1;
    aiVoiceBufferSituation[iVoiceBuffer] = 0;
    aiVoiceBufferFile[iVoiceBuffer] = fileNo;
}

/* 0x41FA10
   Marks a loaded clip as ready; 1 when nothing is loading */
int SND_VoicePollLoad(void)
{
    if (bVoiceLoading != 0) {
        if (SND_VoiceLoaded() == 0) {
            return 0;
        }
        bVoiceLoading = 0;
        aiVoiceBufferSituation[iVoiceBuffer] = iVoiceLoadingSituation;
        iVoiceBuffer ^= 1;
        nVoiceCooldown = nVoiceCooldownReset;
        if (bVoiceSituationChanged != 0 && SND_VoiceSituationReady() != 0) {
            bVoiceSituationChanged = 0;
        }
    }
    return 1;
}

/* 0x41FA80
   Plays the loaded clip if it belongs to situation vsit and Gex is not talking; 1 = started */
int SND_VoicePlay(int vsit)
{
    int buffer;

    /* Only a clip that is already loaded for this situation can play */
    if (SND_VoiceIsIdle() == 0 || (aiVoiceBufferSituation[0] != vsit && aiVoiceBufferSituation[1] != vsit)) {
        return 0;
    }
    buffer = aiVoiceBufferSituation[1] == vsit ? 1 : 0;
    SND_PlayVoiceBuffer(buffer);
    aiVoiceBufferSituation[buffer] = 0;
    nVoiceCooldown = 0;
    bVoicePlaying = 90; /* only tested for 0 */
    iVoiceBuffer = buffer;
    SND_VoiceOnPlay();
    return 1;
}

/* 0x41FAF0
   Every frame: loads the next clip when Gex is not talking */
void SND_VoiceUpdate(void)
{
    SND_VoicePollLoad();
    SND_VoiceIsIdle();
    if (bVoiceLoading == 0 && bVoicePlaying == 0) {
        if (bVoiceSituationChanged != 0) {
            SND_VoiceClearPool();
            SND_VoiceAddSituation(iVoiceSituation);
            SND_VoicePreloadRandom();
            return;
        }
        if (nVoiceCooldown <= 0) {
            SND_VoicePreloadRandom();
            return;
        }
        if (iVoiceSituation == 0) {
            nVoiceCooldown--;
        }
    }
}

/* 0x41FB50
   1 when no clip is playing */
BOOL SND_VoiceIsIdle(void)
{
    if (bVoicePlaying != 0) {
        bVoicePlaying = SND_VoiceFinished() == 0;
    }
    return bVoicePlaying == 0;
}

/* 0x41FB80
   Forces a situation: only its clips are loaded until SND_VoiceClearSituation */
void SND_VoiceSetSituation(int vsit)
{
    iVoiceSituation = vsit;
    if (aiVoiceBufferSituation[0] != vsit) {
        bVoiceSituationChanged = 1;
    }
}

/* 0x41FBA0
   1 when a clip of the forced situation is loaded */
BOOL SND_VoiceSituationReady(void)
{
    return aiVoiceBufferSituation[0] == iVoiceSituation;
}

/* 0x41FBC0
   Ends the forced situation */
void SND_VoiceClearSituation(void)
{
    iVoiceSituation = 0;
    bVoiceSituationChanged = 0;
}

/* 0x41FBD0
   Type 370 init: tells the voice system what to do: add a situation, force one, clear the pool or end the
   forced one */
void VoiceControlInit(VoiceControl *obj)
{
    if (obj->vct_addSituation != 0) {
        SND_VoiceAddSituation(obj->vct_addSituation);
    }
    if (obj->vct_forceSituation != 0) {
        SND_VoiceSetSituation(obj->vct_forceSituation);
    }
    if (obj->vct_bClearPool != 0) {
        SND_VoiceClearPool();
    }
    if (obj->vct_bEndForced != 0) {
        SND_VoiceClearSituation();
    }
}
