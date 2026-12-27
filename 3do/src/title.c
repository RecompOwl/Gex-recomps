#include "gex.h"

/* The way of Gex over the title screen: he flies from left to right in a wave */
#define FLIGHT_END_X GEX_POS(265)
#define FLIGHT_SPEED GEX_POS(3)
#define FLIGHT_WAVE_START GEX_POS(-10)
/* The places of the logo and Gex when the menu is shown */
#define LOGO_X GEX_POS(125)
#define LOGO_Y GEX_POS(160)
#define LOGO_MENU_Y GEX_POS(85)
/* The next demo starts after 40 seconds without input */
#define DEMO_TICKS (40 * TICKS_PER_SECOND)

/* Codes for the title menu */
static const char *const apszTitleCodes[] = {
    "LCDBADURLDBRARD", /* finishes Planet X and shows the gallery */
    "LCDABCABCABCCBA", /* level select with the levels of Planet X */
    NULL,
};
static InputCodes oTitleCodes = {.icd_codes = apszTitleCodes}; /* 0x7C3F8 */

/* The letters of the logo light up one after the other: brighter first, then the light fades. 0 = the last one stays */
static const uint auLogoPixc[] = {
    0x9f009f00, 0x00800080, 0x04800480, 0x08800880, 0x10801080, 0x18801880, 0x13801380,
    0x17801780, 0x1b801b80, 0x1f801f80, 0x9bc09bc0, 0x97c097c0,
}; /* 0x7C2B4 */
static const uint auLogoGlowPixc[] = {
    0x9f009f00, 0x00800080, 0x04800480, 0x08800880, 0x10801080, 0x18801880, 0x13801380, 0x17801780, 0x1b801b80, 0x1f801f80,
    0x9bc09bc0, 0x97c097c0, 0x93c093c0, 0x98c098c0, 0x90c090c0, 0x88c088c0, 0x84c084c0, 0x80c080c0, 0x1f001f00,
}; /* 0x7C264 */

/* 0x55234
   Title screen, init function of object type 91 */
void MNU_PrintMainMenu(TitleScreen *obj, int bRemoved)
{
    eExitTransition = ET_FADE;
    nTitleIdleTicks = 0;
    PlayerInitData();
    obj->gob_xpos = GEX_POS(-10);
    obj->gob_ypos = GEX_POS(480);
    obj->gob_currentFrameIndex = TITLE_FRAME_FLYING_GEX;
    iTitleBlink = FIXED(10);
    iPassTitleShift = 0;
    obj->tit_selectedId = 0;
    SND_VoiceAddSituation(VS_TITLE);
    MNU_SaveAndResetPadMap();
}

/* 0x552B8
   Unimplemented menu: empty */
void MNU_UnimpMenu(GXObject *obj)
{
}

/* The parts of the logo that Gex has passed, the newest one with the first colour */
static void MNU_TitleDrawLogoParts(TitleScreen *obj, int nShown, int firstImage, const uint *auPixc, int nPixcs)
{
    int step;
    int i;

    step = 0;
    if (nShown >= NUM_LOGO_PARTS) {
        step = nShown - (NUM_LOGO_PARTS - 1);
        nShown = NUM_LOGO_PARTS - 1;
    }
    for (i = nShown; i >= 0; i--) {
        GOB_AddImageCel((GXObject *)obj, 0, TITLE_FRAME_LOGO, firstImage + i, LOGO_X, LOGO_Y,
                        auPixc[min(step, nPixcs - 1)]);
        step++;
    }
}

/* One step of the flight, with the letters of the logo behind Gex */
static void MNU_TitleFly(TitleScreen *obj)
{
    int savedX;
    int angle;
    int nShown;
    int spotX;
    int spotY;

    SND_PlaySound2D(SFX_TITLE_FLIGHT, 63);
    obj->gob_xpos += FLIGHT_SPEED;
    if (obj->gob_xpos < 0) {
        return;
    }
    nShown = GEX_POS_PIXEL(obj->gob_xpos - FLIGHT_WAVE_START) / 8;
    MNU_TitleDrawLogoParts(obj, nShown, 0, auLogoPixc, COUNT_OF(auLogoPixc));
    MNU_TitleDrawLogoParts(obj, nShown, NUM_LOGO_PARTS, auLogoGlowPixc, COUNT_OF(auLogoGlowPixc));
    /* Two waves added, and higher with every tick */
    savedX = obj->gob_xpos;
    angle = GEX_POS_PIXEL(savedX);
    obj->gob_ypos = GEX_POS(300) + ((UTL_Sin(angle * 2) + UTL_Sin(angle * 7)) >> 1) * 65 - iPassTitleShift;
    iPassTitleShift += GEX_POS(0.125);
    obj->gob_xpos -= ((UTL_Sin(angle * 9) + UTL_Sin(angle * 2)) >> 1) * 35;
    if (obj->gob_xpos >= 0) {
        GOB_DisplayObject((GXObject *)obj);
        if (obj->gob_xpos >= GEX_POS(80) && GOB_GetHotSpot((GXObject *)obj, 0, 0, &spotX, &spotY) != 0) {
            GOB_DisplayObjectAtPos((GXObject *)obj, 0, TITLE_FRAME_WINGS, obj->gob_xpos + spotX, obj->gob_ypos + spotY);
        }
    }
    obj->gob_xpos = savedX;
}

static void MNU_TitleStartDemo(void)
{
    iDemoIndex++;
    if (iDemoIndex >= NUM_DEMOS) {
        iDemoIndex = 0;
    }
    iCurrentLevel = aiDemoLevel[iDemoIndex];
    bStartDemo = 1;
    /* Gex says nothing in the demos */
    bSavedVoiceEnabled = bVoiceEnabled;
    bVoiceEnabled = 0;
    eExitTransition = ET_FADE;
    MNU_RestorePadMap();
}

/* A button on a line of the menu */
static void MNU_TitleChoose(int id)
{
    switch (id) {
    case TITLE_START:
        iCurrentLevel = LV_SAVE_SCREEN;
        SND_VoicePlay(VS_TITLE);
        break;
    case TITLE_OPTIONS:
        iCurrentLevel = LV_OPTIONS_SCREEN;
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
        break;
    case TITLE_PREVIEWS:
        /* A video about other games */
        iGameMode = GM_END;
        iAppState = APP_PREVIEW_VIDEO;
        SND_PlaySound2D(SFX_MENU_LEAVE, SFX_2D_FULL_VOLUME);
    }
    eExitTransition = ET_FADE;
    MNU_RestorePadMap();
}

static void MNU_TitleCheckCodes(void)
{
    switch (CheckInputCodes(uPadState, &oTitleCodes)) {
    case 1:
        abLevelProgress[LV_SCIFI1] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI2] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI3] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI4] |= LVP_FINISHED;
        abLevelProgress[LV_BONUS_7] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL67] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL68] |= LVP_FINISHED;
        abLevelProgress[LV_SCIFI_SL69] |= LVP_FINISHED;
        iGameMode = GM_SEQUENCE;
        break;
    case 2:
        iCurrentLevel = LV_GRAVE1;
        bLevelSelectMode = 1;
        iLevelSelectMenu = 1;
        iGameMode = GM_CHANGE_LEVEL;
    }
}

/* 0x552C8
   Title screen, draw function of object type 91: Gex flies over the screen, then logo and menu; codes, demos */
void MNU_PrintPassScreen(TitleScreen *obj)
{
    int neighbour;

    MNU_StirRandom(obj);
    if (obj->gob_state == TTS_GEX_FLIES) {
        if (obj->gob_xpos < FLIGHT_END_X) {
            MNU_TitleFly(obj);
        }
        else {
            obj->tit_logoY = LOGO_Y;
            obj->tit_gexY = GEX_POS(238);
            obj->tit_gexX = GEX_POS(254);
            obj->tit_gexSlide = GEX_POS(201);
            obj->gob_yAccl = 0;
            obj->gob_xVel = GEX_POS(1);
            obj->gob_state = TTS_MENU;
            MNU_StirRandom(obj);
        }
    }
    if (obj->gob_state == TTS_MENU) {
        MNU_TitleDrawLogo(obj);
        MNU_TitleDrawGex(obj);
    }
    if (bLevelSelectMode != 0 && abPadPressed.stop != 0) {
        iGameMode = GM_LEVEL_SELECT;
    }
    if (abPadHeld.rightShift != 0) {
        MNU_TitleCheckCodes();
    }
    else {
        neighbour = 0;
        if (abPadPressed.up != 0) {
            neighbour = MTC_GET_ABOVE;
        }
        else if (abPadPressed.down != 0) {
            neighbour = MTC_GET_BELOW;
        }
        if (obj->tit_selectedId != 0 && neighbour != 0) {
            obj->tit_selectedId = MNU_TextCommand(obj->tit_selectedId, MTC_DESELECT | neighbour);
            MNU_TextCommand(obj->tit_selectedId, MTC_SELECT | MTC_RESET_COLOURS);
            SND_PlaySound2D(SFX_MENU_MOVE, SFX_2D_FULL_VOLUME);
        }
        if (abPadPressed.tongue != 0 || abPadPressed.tail != 0 || abPadPressed.jump != 0) {
            MNU_TitleChoose(obj->tit_selectedId);
            return;
        }
    }
    if (iPadDirection != 0) {
        nTitleIdleTicks = 0;
        return;
    }
    nTitleIdleTicks++;
    if (nTitleIdleTicks > DEMO_TICKS) {
        MNU_TitleStartDemo();
    }
}

/* 0x54FA8
   Title: Gex slides in from the right, then winks once */
void MNU_TitleDrawGex(TitleScreen *obj)
{
    int savedX;
    int savedY;
    int savedFrame;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_currentFrameIndex = TITLE_FRAME_GEX;
    obj->gob_xpos = obj->tit_gexX + obj->tit_gexSlide;
    obj->gob_ypos = obj->tit_gexY;
    GOB_DisplayObject((GXObject *)obj);
    if (obj->tit_gexSlide > 0) {
        obj->tit_gexSlide >>= 2;
        obj->gob_xpos = savedX;
        obj->gob_ypos = savedY;
        obj->gob_currentFrameIndex = savedFrame;
    }
    else if (iTitleBlink != 0) {
        /* Half a step per tick; the eye is closed in the last 2 steps */
        if (iTitleBlink <= FIXED(2)) {
            obj->gob_xpos = obj->tit_gexX - GEX_POS(12);
            obj->gob_ypos = obj->tit_gexY - GEX_POS(148);
            obj->gob_currentFrameIndex = TITLE_FRAME_CLOSED_EYE;
            GOB_DisplayObject((GXObject *)obj);
        }
        iTitleBlink -= FIXED(1) / 2;
    }
}

/* 0x550A0
   Title: the logo rises; when it is up, the texts of the menu appear */
void MNU_TitleDrawLogo(TitleScreen *obj)
{
    MenuItem *itemStart;
    int savedX;
    int savedY;
    int savedFrame;

    if (obj->tit_logoY > LOGO_MENU_Y) {
        obj->tit_logoY -= GEX_POS(8);
    }
    else {
        itemStart = MNU_FindItem(TITLE_START);
        if ((itemStart->mi_flags & MIF_HIDDEN) != 0) {
            MNU_TextCommand(TITLE_START, MTC_SHOW | MTC_SELECT | MTC_RESET_COLOURS);
            MNU_TextCommand(TITLE_OPTIONS, MTC_SHOW | MTC_DESELECT);
            MNU_TextCommand(TITLE_PREVIEWS, MTC_SHOW | MTC_DESELECT);
            obj->tit_selectedId = TITLE_START;
        }
    }
    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_xpos = LOGO_X;
    obj->gob_ypos = obj->tit_logoY;
    obj->gob_currentFrameIndex = TITLE_FRAME_LOGO;
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_currentFrameIndex = savedFrame;
}

/* 0x551B8
   Draws the dark picture behind the title and moves both random generators on, so that the game starts differently each
   time */
void MNU_StirRandom(TitleScreen *obj)
{
    uint savedPixc;
    int savedX;
    int savedY;
    int savedFrame;

    savedX = obj->gob_xpos;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    savedPixc = obj->gob_pixc;
    obj->gob_xpos = GEX_POS(153);
    obj->gob_ypos = GEX_POS(128);
    obj->gob_currentFrameIndex = TITLE_FRAME_BACKGROUND;
    obj->gob_pixc = PIXC_DARK_BACKGROUND;
    GOB_DisplayObject((GXObject *)obj);
    UTL_ReallyRandom32();
    UTL_ReallyRandom(100);
    obj->gob_xpos = savedX;
    obj->gob_ypos = savedY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_pixc = savedPixc;
}

/* 0x576F4
   Start values of a static panel */
void StaticPanelInit(StaticPanel *obj, int bRemoved)
{
    obj->sp_bFirstDraw = 1;
    obj->sp_scroll = 0;
}

/* 0x57714
   Empty: the panel only gets drawn */
void StaticPanelDoit(StaticPanel *obj)
{
}

/* Moves a ring of n colours on by one place */
static void StaticPanelRotateColours(ushort *ring, int n)
{
    ushort last;
    int i;

    last = ring[n - 1];
    for (i = n - 1; i > 0; i--) {
        ring[i] = ring[i - 1];
    }
    ring[0] = last;
}

/* 0x57724
   Static panel (type 278): scrolls and rotates its palette */
void StaticPanelDraw(StaticPanel *obj)
{
    int savedY;
    int savedFrame;
    void *savedPlut;
    ushort *src;
    ushort *plut;
    int i;

    src = GOB_GetAnimFrame(obj->gob_objectLoadData, obj->gob_currentFrameGroup, 0)->gxfrm_images[0]->gximg_plut;
    plut = obj->gob_workPLUT;
    if (obj->sp_bFirstDraw != 0) {
        /* Start with the palette of the picture */
        obj->sp_bFirstDraw = 0;
        for (i = 0; i < NUM_PLUT_COLOURS; i++) {
            plut[i] = src[i];
        }
    }
    else {
        /* Colour 0 stays, then 7 rings of 4 colours and one of 3.
           The original writes the last ring behind the object and takes one colour from there */
        for (i = 1; i + 4 <= NUM_PLUT_COLOURS; i += 4) {
            StaticPanelRotateColours(&plut[i], 4);
        }
        StaticPanelRotateColours(&plut[i], NUM_PLUT_COLOURS - i);
    }
    savedPlut = obj->gob_plut;
    savedY = obj->gob_ypos;
    savedFrame = obj->gob_currentFrameIndex;
    obj->gob_plut = plut;
    obj->gob_ypos = savedY - obj->sp_scroll;
    obj->gob_currentFrameIndex = 0;
    GOB_DisplayObject((GXObject *)obj);
    obj->gob_ypos = savedY + obj->sp_moveY;
    obj->gob_currentFrameIndex = savedFrame;
    obj->gob_plut = savedPlut;
    /* 7 px per tick, repeats after 64 px */
    obj->sp_scroll = (obj->sp_scroll + GEX_POS(7)) & GEX_POS(63);
}
