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
   Ring of the 32 newest clips that may be loaded next, each with its situation */
void SND_VoiceAddCandidate(int fileNo, int vsit)
{
    int next;
    int slot;

    slot = iVoiceCandidateHead;
    next = iVoiceCandidateHead + 1;
    iVoiceCandidateHead = next;
    aiVoiceCandidateFile[next - 1] = fileNo;
    /* Situation: second half of the same array */
    aiVoiceCandidateSituation[slot] = vsit;
    if (0x1f < next) {
        iVoiceCandidateHead = 0;
    }
    if (nVoiceCandidates < 0x20) {
        nVoiceCandidates++;
    }
}

/* 0x41F8B0
   Empty; called after a clip starts */
void SND_VoiceOnPlay(void)
{
}

/* 0x41F8C0
   Makes all clips of a voice situation (0..0x76) candidates */
void SND_VoiceAddSituation(int vsit)
{
    int situation;
    ushort *pClip;
    ushort fileNo;

    if ((bVoiceSituationChanged == 0) || (vsit == iVoiceSituation)) {
        situation = iVoiceSituationOverride;
        if (iVoiceSituationOverride == 0) {
            situation = vsit;
        }
        if ((iVoiceSituationOverride == 0 && vsit == 0 || situation < 0) || (0x76 < situation)) {
            DEBUG_PrintToDebugger("ERROR: vsit #%ld out of range!!!\n",situation);
        }
        else {
            pClip = apVoiceSituationClips[situation];
            if ((pClip != NULL) && (*pClip != 0)) {
                do {
                    fileNo = *pClip;
                    if ((fileNo < 0x30) || (0x203 < fileNo)) {
                        DEBUG_PrintToDebugger("ERROR: voicefx #%ld out of range!!!\n",(uint)fileNo);
                    }
                    else {
                        SND_VoiceAddCandidate((uint)fileNo,vsit);
                    }
                    pClip++;
                } while (*pClip != 0);
                return;
            }
        }
    }
}

/* 0x41F950
   Chooses one of the candidates and loads it */
void SND_VoicePreloadRandom(void)
{
    int pick;
    int slot;
    int triesLeft;
    int fileNo;

    if ((nVoiceCandidates != 0) && (bWorldDirOpen != 0)) {
        triesLeft = 0x20;
        do {
            fileNo = iVoiceCandidateHead;
            /* One of the newest entries, but not a clip from the last two loads */
            pick = UTL_ReallyRandom(nVoiceCandidates);
            slot = (fileNo - pick) + -1;
            if (slot < 0) {
                slot = (fileNo - pick) + 0x1f;
            }
            fileNo = aiVoiceCandidateFile[slot];
            iVoiceLoadingSituation = aiVoiceCandidateSituation[slot];
            triesLeft--;
        } while (((aiVoiceBufferFile[0] == fileNo) || (aiVoiceBufferFile[1] == fileNo)) && (triesLeft != 0));
        if (fileNo == 0) {
            DEBUG_PrintToDebugger("ERROR: Bad Voice Index!!!\n");
            return;
        }
        SND_LoadVoice(pWorldDirectory,fileNo,iVoiceBuffer);
        triesLeft = iVoiceBuffer;
        bVoiceLoading = 1;
        aiVoiceBufferSituation[iVoiceBuffer] = 0;
        aiVoiceBufferFile[triesLeft] = fileNo;
    }
}

/* 0x41FA10
   Marks a loaded clip as ready; 1 when nothing is loading */
int SND_VoicePollLoad(void)
{
    int bLoaded;
    BOOL bReady;
    int cooldown;

    if (bVoiceLoading != 0) {
        bLoaded = SND_VoiceLoaded();
        cooldown = nVoiceCooldownReset;
        if (bLoaded == 0) {
            return 0;
        }
        bVoiceLoading = 0;
        aiVoiceBufferSituation[iVoiceBuffer] = iVoiceLoadingSituation;
        iVoiceBuffer ^= 1;
        nVoiceCooldown = cooldown;
        if (bVoiceSituationChanged != 0) {
            bReady = SND_VoiceSituationReady();
            if (bReady != 0) {
                bVoiceSituationChanged = 0;
            }
        }
    }
    return 1;
}

/* 0x41FA80
   Plays the loaded clip if it belongs to situation vsit and Gex is not talking; 1 = started */
int SND_VoicePlay(int vsit)
{
    BOOL bIdle;
    uint buffer;

    bIdle = SND_VoiceIsIdle();
    /* Only a clip that is already loaded for this situation can play */
    if ((bIdle == 0) || ((aiVoiceBufferSituation[0] != vsit && (aiVoiceBufferSituation[1] != vsit))))
    {
        return 0;
    }
    buffer = (uint)(aiVoiceBufferSituation[1] == vsit);
    SND_PlayVoiceBuffer(buffer);
    aiVoiceBufferSituation[buffer] = 0;
    nVoiceCooldown = 0;
    bVoicePlaying = 0x5a;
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
    if ((bVoiceLoading == 0) && (bVoicePlaying == 0)) {
        if (bVoiceSituationChanged != 0) {
            SND_VoiceClearPool();
            SND_VoiceAddSituation(iVoiceSituation);
            SND_VoicePreloadRandom();
            return;
        }
        if (nVoiceCooldown < 1) {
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
    int bFinished;
    uint bPlaying;

    bPlaying = 0;
    if (bVoicePlaying != 0) {
        bFinished = SND_VoiceFinished();
        bPlaying = (uint)(bFinished == 0);
    }
    bVoicePlaying = bPlaying;
    return (uint)(bPlaying == 0);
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
    return (uint)(iVoiceSituation == aiVoiceBufferSituation[0]);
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
