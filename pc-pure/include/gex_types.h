#ifndef GEX_TYPES_H
#define GEX_TYPES_H

#include "gex_base.h"
#include "gex_enums.h"

enum E_CHEAT_values {
    CHEAT_OPEN_TVS = 0,
    CHEAT_LEVEL_SELECT = 1,
    CHEAT_99_LIVES = 2,
    CHEAT_FIRE_BREATH = 3,
    CHEAT_ICE_BREATH = 4,
    CHEAT_ELECTRIC_BREATH = 5,
    CHEAT_SPEED = 6,
    CHEAT_SUPER_JUMP = 7,
    CHEAT_INVINCIBILITY = 8,
    CHEAT_FINISH_PLANET_X = 9,
    CHEAT_PLANET_X_SELECT = 10,
    CHEAT_NONE = 11
};
typedef byte E_CHEAT;

enum E_LVF_values {
    LVF_WORLD_MASK = 0xf,
    LVF_NEEDS_GX = 0x10,
    LVF_SCREEN = 0x20,
    LVF_LOAD_SCENE = 0x40,
    LVF_BONUS = 0x80,
    LVF_KEEP_MUSIC = 0x100,
    LVF_BOSS = 0x200
};
typedef ushort E_LVF;

enum E_LVPROGRESS_values {
    LVP_OPEN = 1,
    LVP_FINISHED = 2
};
typedef byte E_LVPROGRESS;

enum E_Menu_values {
    IDM_EXIT = 0x9c41,
    IDM_SHOW_VRAM = 0x9c43,
    IDM_SHOW_DEBUG_INFO = 0x9c45,
    IDM_NEW_GAME = 0x9c46,
    IDM_SHOW_FRAMERATE = 0x9c47,
    IDM_SHOW_FUNCTIONS = 0x9c4b,
    IDM_DISPLAY_SETTINGS = 0x9c4c,
    IDM_HELP_CONTENTS = 0x9c4d,
    IDM_HELP_SEARCH = 0x9c4e,
    IDM_HELP_ON_HELP = 0x9c4f,
    IDM_SOUND_SETTINGS = 0x9c50,
    IDM_CONTROLLER_SETTINGS = 0x9c51,
    IDM_KEYBOARD_SETTINGS = 0x9c52,
    IDM_PAUSE = 0x9c53,
    IDM_GEX_ON_WEB = 0x9c54,
    IDM_README = 0x9c55,
    IDM_ABOUT = 0x9c59
};
typedef ushort E_Menu;

typedef struct IntPoint IntPoint;
typedef struct AnglePoints AnglePoints;
typedef union AsyncOwner AsyncOwner;
typedef struct AsyncRequest AsyncRequest;
typedef struct CDIO_File CDIO_File;
typedef struct AsyncLoad AsyncLoad;
typedef struct NodeType NodeType;
typedef struct GXAniScript GXAniScript;
typedef struct GXObjectEvent GXObjectEvent;
typedef struct AutoscrollTrigger AutoscrollTrigger;
typedef struct BITMAPINFO256 BITMAPINFO256;
typedef struct BlockLoad BlockLoad;
typedef struct BlockRead BlockRead;
typedef struct BonusClock BonusClock;
typedef struct Breath Breath;
typedef struct Bubble Bubble;
typedef struct BumperBounce BumperBounce;
typedef struct BumperFlash BumperFlash;
typedef struct BurningObj BurningObj;
typedef struct CDIO_DirEntry CDIO_DirEntry;
typedef struct CDIO_Directory CDIO_Directory;
typedef struct CD_IMAGE CD_IMAGE;
typedef struct CD_IMAGEPART CD_IMAGEPART;
typedef struct CD_UIMAGE CD_UIMAGE;
typedef struct CamStop CamStop;
typedef struct CameraDoor CameraDoor;
typedef struct CameraFlash CameraFlash;
typedef struct ClipRect ClipRect;
typedef struct FrameInfo FrameInfo;
typedef struct CollideInfo CollideInfo;
typedef struct CollideObject CollideObject;
typedef struct InputRecording InputRecording;
typedef struct Controller Controller;
typedef struct CrawlProbe CrawlProbe;
typedef struct CyanSkull CyanSkull;
typedef struct RectT RectT;
typedef struct DISPENV DISPENV;
typedef struct DRAWENV DRAWENV;
typedef struct DR_MODE DR_MODE;
typedef struct DrawCacheSlot DrawCacheSlot;
typedef struct DrawTexInfo DrawTexInfo;
typedef struct FONTType FONTType;
typedef struct FaceNudge FaceNudge;
typedef struct PLUT16 PLUT16;
typedef struct FontGlyph FontGlyph;
typedef struct FontData FontData;
typedef struct FrozenObj FrozenObj;
typedef struct GXContour GXContour;
typedef struct GXHitArea GXHitArea;
typedef struct GXHotTable GXHotTable;
typedef struct GXLoadObject GXLoadObject;
typedef struct GXObFrame GXObFrame;
typedef struct GXObImage GXObImage;
typedef struct GXObjecTableEntry GXObjecTableEntry;
typedef struct GXObject GXObject;
typedef struct GXObjectData GXObjectData;
typedef struct GXObjectInitData GXObjectInitData;
typedef struct GXPath GXPath;
typedef struct GXPlayer GXPlayer;
typedef struct GoldenFly GoldenFly;
typedef struct HsvShift HsvShift;
typedef struct IceBlock IceBlock;
typedef struct IcePiece IcePiece;
typedef struct IntroDistance IntroDistance;
typedef struct KeyBinding KeyBinding;
typedef struct LOGPALETTE256 LOGPALETTE256;
typedef struct LevelInfo LevelInfo;
typedef struct LevelSelectEntry LevelSelectEntry;
typedef struct Lightning Lightning;
typedef struct ListType ListType;
typedef struct M1Block M1Block;
typedef struct M1BlockAnim M1BlockAnim;
typedef struct M1Level M1Level;
typedef struct M1Tile M1Tile;
typedef struct M1TileAnim M1TileAnim;
typedef struct MapNode MapNode;
typedef struct MapPlayer MapPlayer;
typedef struct MapScenery MapScenery;
typedef struct MapTv MapTv;
typedef struct MapTvPicture MapTvPicture;
typedef struct MenuItem MenuItem;
typedef struct MnuZoom MnuZoom;
typedef struct Morphina Morphina;
typedef struct MsgBox MsgBox;
typedef struct MusicTestEntry MusicTestEntry;
typedef struct MusicTrack MusicTrack;
typedef struct PathPoint PathPoint;
typedef struct ObjPath ObjPath;
typedef struct ObjectIntro ObjectIntro;
typedef struct ObjectIntroTracker ObjectIntroTracker;
typedef struct ObjectIntro_Wired ObjectIntro_Wired;
typedef struct OptionsButton OptionsButton;
typedef struct OptionsGexAnim OptionsGexAnim;
typedef struct OptionsScreen OptionsScreen;
typedef struct POLY_FT4 POLY_FT4;
typedef struct P_TAG P_TAG;
typedef struct PadButtons PadButtons;
typedef struct ParaObject ParaObject;
typedef struct ParaStrip ParaStrip;
typedef struct Parallax Parallax;
typedef struct ParallaxObject ParallaxObject;
typedef struct ParallaxSlot ParallaxSlot;
typedef struct Particle Particle;
typedef struct PerspBlock PerspBlock;
typedef struct Platform Platform;
typedef struct PortalDoor PortalDoor;
typedef struct PowerUp PowerUp;
typedef struct PowerUpAnimStep PowerUpAnimStep;
typedef struct ProjectileAim ProjectileAim;
typedef struct QuadVertex QuadVertex;
typedef struct RM_Map RM_Map;
typedef struct RM_SRow RM_SRow;
typedef struct RM_Screen RM_Screen;
typedef struct Rain Rain;
typedef struct RedPulse RedPulse;
typedef struct Remote Remote;
typedef struct RemoteBar RemoteBar;
typedef struct RezBoss RezBoss;
typedef struct RezMonitor RezMonitor;
typedef struct RezTurret RezTurret;
typedef struct RezTv RezTv;
typedef struct SPRT SPRT;
typedef struct SandGrain SandGrain;
typedef struct Scenery Scenery;
typedef struct ScorePopup ScorePopup;
typedef struct SharedDataObj SharedDataObj;
typedef struct ShockedObj ShockedObj;
typedef struct SideJumpDef SideJumpDef;
typedef struct SineMover SineMover;
typedef struct SkullWheel SkullWheel;
typedef struct StaticPanel StaticPanel;
typedef struct SuctionTube SuctionTube;
typedef struct SunSnake SunSnake;
typedef struct SunSnakeTrail SunSnakeTrail;
typedef struct SwirlFit SwirlFit;
typedef struct TILE TILE;
typedef struct Tally Tally;
typedef struct TexCell TexCell;
typedef struct TileData TileData;
typedef struct TitleScreen TitleScreen;
typedef struct TubeMove TubeMove;
typedef struct TurtleNeck TurtleNeck;
typedef struct VideoTape VideoTape;
typedef struct VoiceControl VoiceControl;
typedef struct VramUpload VramUpload;
typedef struct XYPair XYPair;

#pragma pack(push, 1)

typedef void AiInputFunc(int nPad, int bAxis, int axis, uint *pBits, int *pValue, int unused6, int unused7);

struct IntPoint {
    int x;
    int y;
};

struct AnglePoints {
    GXObFrame *ap_frame;
    IntPoint ap_rect[4];  /* corners (TL, TR, BR, BL), not rotated and not scaled, at the object position */
    IntPoint ap_rotated[4];  /* the same corners scaled and rotated, as the other object sees them */
};

union AsyncOwner {
    AsyncLoad *load;
    BlockRead *read;
};

/* Read request. On PC every read finishes before CDIO_AsyncRead returns */
struct AsyncRequest {
    uint arq_unk00[2];
    uint arq_ioReq[7];  /* left over from the 3DO IOReq; its address is passed to the done function */
    int arq_error;  /* set to 0 */
    uint arq_unk28[7];
    AsyncOwner arq_owner;  /* the load or read this request belongs to */
};

struct CDIO_File {
    uint size;
    CDIO_Directory *dir;
    HANDLE hFile;
    uint pos;
};

/* Load of one part to a given address (ASYNC_LoadFileToMem) */
struct AsyncLoad {
    AsyncRequest asl_request;
    CDIO_File asl_file;
    int asl_state;  /* 0 loading, 1 read, 2 file closed */
};

struct NodeType {
    NodeType *nd_next;
    NodeType *nd_prev;
};

struct GXAniScript {
    byte *gas_scriptPtr;  /* next command, 0 = stopped */
    uint gas_waitCount;  /* ticks to skip before the next command */
    int gas_stackDepth;  /* 0 = empty; grows by 1 before each push */
    byte *gas_stack[5];  /* return addresses; [0] is never used, so 4 nested calls fit. No overflow check */
};

typedef void ObjectInitFunc(GXObject *obj, int bRemoved);

typedef void ObjectFunc(GXObject *obj);

typedef void ObjectClidFunc(GXObject *obj, CollideInfo *clid);

typedef int ObjectPairFunc(GXObject *, GXObject *);

struct GXObjectEvent {
    E_SEVENT goe_eventType;  /* 0 = free */
    byte *PTR32 goe_eventScript;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct AutoscrollTrigger {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int asc_speedX;
    int asc_speedY;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct BITMAPINFO256 {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[256];
};

/* Queued load of one part into blocks (BLOC_LoadBlocks) */
struct BlockLoad {
    void *PTR32 **bld_pBlockList;  /* receives the block list (start of the first block) */
    void **bld_pData;  /* receives the address behind the block list; 0 while loading */
    int bld_nToRead;  /* blocks not requested yet */
    int bld_nLoaded;
    int bld_nBlocks;
    CDIO_File bld_file;
    CDIO_Directory *bld_dir;
    int bld_fileNo;
    int bld_bOpened;
    int bld_unused;
};

/* Read of one block */
struct BlockRead {
    BlockLoad *brd_load;
    void *brd_block;
    int brd_index;  /* block number inside the part */
    AsyncRequest brd_request;
    int brd_bBusy;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct BonusClock {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int bcl_seconds;
    int bcl_ticks;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Breath {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int brt_frameTicks;
    int brt_puffTimer;
    int brt_nLookBack;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Bubble {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int bub_bSlowedDown;
    int bub_driftTicks;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct BumperBounce {
    int bb_xVel;
    int bb_yVel;
    int bb_request;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct BumperFlash {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int bfl_ticks;
    int bfl_step;
    int bfl_bBig;
    int bfl_side;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct BurningObj {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int brn_direction;
    int brn_step;
    int brn_nColours;
    int gob_work3;
    int brn_centreX;
    int brn_centreY;
    int brn_halfWidth;
    int brn_halfHeight;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* One part of a LEV or IDL file */
struct CDIO_DirEntry {
    uint cde_id;  /* not read by the PC game */
    uint cde_size;  /* bytes */
    uint cde_offset;  /* from the start of the file */
    uint cde_unused;
};

/* Opened container file. Directory at the start of the file: dword cdd_lastPart, then the entries */
struct CDIO_Directory {
    int cdd_lastPart;  /* number of the last part; the table has one entry more (part 0 is empty) */
    CDIO_DirEntry *cdd_entries;
    HANDLE cdd_hFile;  /* 1 = root: loose files LEV/GEXnnn.LEV; 2 = idle animation file in memory; else open LEV file */
};

struct CD_IMAGE {
    int cdi_width;
    int cdi_height;
    int cdi_xOffset;
    int cdi_yOffset;
    uchar cdi_flags;
    uchar cdi_pad;
    short cdi_cacheSlot;
};

/* PC image part: one sprite primitive each; dataOffset = pixel data offset (0 ends the list), width/height in pixels, x/y offset in the image */
struct CD_IMAGEPART {
    ushort cdp_dataOffset;
    uchar cdp_width;
    uchar cdp_height;
    short cdp_x;
    short cdp_y;
};

/* PC image: header, then a 0-terminated part list, then pixel data (RLE-packed when cdi_flags & 4) */
struct CD_UIMAGE {
    CD_IMAGE cdu_image;
    CD_IMAGEPART cdu_parts[1];
};

/* The TV static: cdp_dataOffset of the picture leads to the pixels */
typedef struct StaticNoiseImage {
    CD_UIMAGE image;
    ushort pixels[512];
} StaticNoiseImage;

/* Object struct GXObject with names for the fields this object uses its own way */
struct CamStop {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int cst_side;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int cst_screenX;
    int cst_screenY;
    int cst_cameraX;
    int cst_cameraY;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct CameraDoor {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int cdr_state;
    int cdr_ticks;
    int cdr_unused2;
    int cdr_bCloseSound;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int cdr_doorId;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct CameraFlash {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int cfl_step;
    int cfl_ticks;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct ClipRect {
    int cr_x0;
    int cr_x1;
    int cr_y0;
    int cr_y1;
    int cr_w;
    int cr_h;
};

struct FrameInfo {
    GXObFrame *fi_frame;
    int fi_angle;
    int fi_xpos;
    int fi_ypos;
    int fi_xflip;
    int fi_yflip;
    int fi_left;
    int fi_right;
    int fi_top;
    int fi_bottom;
};

struct CollideInfo {
    int cld_small; /* 1 = hit areas touch, 0 = only the frame boxes touch */
    int cld_type; /* 1 = odd angle or scaled: cld_g and cld_o are not filled */
    FrameInfo cld_g; /* the object whose collision function is called */
    FrameInfo cld_o; /* the other object */
};

struct CollideObject {
    NodeType clo_node;
    GXObject *clo_pgobThis;
};

struct InputRecording {
    int ir_active;
    void **ir_opcodeFuncs;
    byte *ir_pos;
    int ir_ticks;
    uint ir_bits;
    uint ir_axis;
};

struct Controller {
    int ctl_type;
    uint ctl_bits;
    uint ctl_lastBits;
    InputRecording ctl_recording;
};

struct CrawlProbe {
    int x;
    int y;
    E_TILE flags;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct CyanSkull {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int skl_index;
    int skl_angle;
    int skl_oldAngle;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct RectT {
    short x;
    short y;
    short width;
    short height;
};

/* PSY-Q DISPENV (20 bytes): display area in VRAM. PC: PutDispEnv presents it */
struct DISPENV {
    RectT disp;
    RectT screen;
    uchar isinter;
    uchar isrgb24;
    uchar pad0;
    uchar pad1;
};

/* PSY-Q DRAWENV (0x5c bytes). PC: PutDrawEnv is a stub; clipping uses the globals at 0x450008 */
struct DRAWENV {
    RectT clip;
    short ofs[2];
    RectT tw;
    ushort tpage;
    uchar dtd;
    uchar dfe;
    uchar isbg;  /* clear on PutDrawEnv (not done on PC) */
    uchar r0;  /* background colour from GFX_DrawBackground */
    uchar g0;
    uchar b0;
    uint dr_env[16];
};

/* PSY-Q DR_MODE (code 0xe1 word in code[0]): sets the texture page for following primitives */
struct DR_MODE {
    uint tag;
    uint code[2];
};

/* texture cache slot (20 bytes): LRU list links, owner = &image->cdi_cacheSlot (reset to -1 on eviction), VRAM x/y, tpage (or CLUT id for CLUT slots), u, v */
struct DrawCacheSlot {
    DrawCacheSlot *dcs_next;
    DrawCacheSlot *dcs_prev;
    short *dcs_owner;
    short dcs_x;
    short dcs_y;
    ushort dcs_tpage;
    uchar dcs_u;
    uchar dcs_v;
};

/* Palettes as DRAW_CacheClut needs them, the colours directly behind the header. Low byte of the header: 0 = 16 colours,
   else 256; upper half: number of the slot in the palette cache, -1 = not cached. Pointers to a palette point to colours */
typedef struct Plut16 {
    uint header;
    ushort colours[16];
} Plut16;

typedef struct Plut32 {
    uint header;
    ushort colours[32];
} Plut32;

typedef struct Plut256 {
    uint header;
    ushort colours[256];
} Plut256;

/* static VRAM texture (level tiles at 0x460e08, objects at 0x460f6c, indexed by cdi_cacheSlot): tpage, u, v, VRAM x/y */
struct DrawTexInfo {
    ushort dti_tpage;
    uchar dti_u;
    uchar dti_v;
    short dti_x;
    short dti_y;
};

struct FONTType {
    ushort *plut;  /* data->fnt_plut.plt_colors */
    FontData *data;  /* the loaded font file */
    byte firstChar;
    byte lastChar;
    uchar pad0;
    uchar pad1;
    int charHeight;
    int charXAdjust;
};

struct FaceNudge {
    int dx;
    int dy;
    int stepX;
    int stepY;
};

struct PLUT16 {
    uchar plt_type;
    uchar plt_pad;
    short plt_cacheSlot;
    ushort plt_colors[16];
};

/* one character: rectangle in the font image, in pixels */
struct FontGlyph {
    short fgl_u;
    short fgl_v;
    short fgl_width;
    short fgl_height;
};

/* font file LEV/GEX001.LEV, loaded by TXT_LoadFont */
struct FontData {
    PLUT16 fnt_plut;
    FontGlyph fnt_glyphs[96];  /* characters 0x20..0x7f; TXT_DrawPrint maps a-z to A-Z */
    short fnt_width;  /* image width in pixels (4bpp, so width / 4 VRAM words) */
    short fnt_height;  /* image height in pixels */
    ushort fnt_pixels[2];  /* variable length: width / 4 * height words, 4bpp. Uploaded to VRAM (0x3f0, 0x180) */
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct FrozenObj {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    ObjectFunc *PTR32 frz_doitFunc;
    ObjectFunc *PTR32 frz_drawFunc;
    ObjectClidFunc *PTR32 frz_clidFunc;
    E_OB frz_flags;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct GXContour {
    int gxcon_xoffset;
    int gxcon_yoffset;
    uint gxcon_width;
    uchar gxcon_data[4];
};

struct GXHitArea {
    int gxha_left;
    int gxha_top;
    int gxha_right;
    int gxha_bottom;
};

struct GXHotTable {
    int gxhtb_numTables;
    int *PTR32 *PTR32 gxhtb_tables;
};

struct GXLoadObject {
    GXObFrame *PTR32 *PTR32 *PTR32 gxlob_anims;  /* frames of every animation, 0 = end */
    byte *PTR32 *PTR32 *PTR32 gxlob_scripts;
    uint gxlob_version;
    int gxlob_numAnims;
    int *PTR32 gxlob_numFrames;
};

struct GXObFrame {
    int gxfrm_left;
    int gxfrm_top;
    int gxfrm_right;
    int gxfrm_bottom;
    GXHitArea *PTR32 gxfrm_hitAreas;
    GXHotTable *PTR32 gxfrm_hotspots;
    GXObImage *PTR32 *PTR32 gxfrm_images;
    GXPath *PTR32 gxfrm_path;
    GXContour *PTR32 gxfrm_contour;
};

struct GXObImage {
    short gximg_yOffset;
    short gximg_xOffset;
    E_OB gximg_flags; /* OB_FLIPX, OB_FLIPY */
    CD_UIMAGE *PTR32 gximg_image;
    ushort *PTR32 gximg_plut;
    int gximg_pixc;
};

struct GXObjecTableEntry {
    GXLoadObject *PTR32 gte_loadData;
    GXObjectInitData *PTR32 gte_initData;
};

struct GXObject {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0 = points. Script field n (E_SFIELD) is the dword at +0x68 + n*4, so gob_field[n] reaches the members below */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct GXObjectData {
    ObjectInitFunc *gdat_initFunc;
    ObjectFunc *gdat_doitFunc;
    ObjectFunc *gdat_drawFunc;
    ObjectClidFunc *gdat_clidFunc;
    uint gdat_points;
    E_OB gdat_flags;
};

struct GXObjectInitData {
    uint goid_gobPropertyOffset;
    uint goid_gobPropertyValue;
};

struct GXPath {
    ushort gxpath_length;
    uchar gxpath_startmark[2];
    uchar gxpath_data[4];
};

struct GXPlayer {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    uint gob_points;
    E_OB gob_flags;
    PlayerState gob_state;  /* current PlayerState; apfnPlayerStateDoit[gob_state] runs each frame */
    PlayerState gob_newState;  /* PlayerState to enter next frame (-1 none); PlayerDoit2 calls its begin handler */
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;  /* State dependent. Nearly always the frame clock of the state (16.16 or whole frames); jumps: frames the start speed is still held */
    int gob_work1;  /* State dependent. Jumps: y speed that is held; walk/run: distance to the next frame; falling: frames until the scream; skid: direction of travel; tube: direction; wall turn: new orientation */
    int gob_work2;  /* State dependent. Tongue states: number of breath shots or spits fired in this state; jumps: frames the start speed is held without the button */
    int gob_work3;  /* State dependent. Spins: tail pressed again; tongue, swallow, tail: 1 = started from a run; wall jump: y is moved first */
    int gob_work4;  /* State dependent. Saved x position or x speed; standing: frames until an idle animation */
    int gob_work5;  /* State dependent. Saved y position or y speed */
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct GoldenFly {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gfl_frameTicks;
    int gfl_bEaten;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct HsvShift {
    int hsv_hue;
    int hsv_saturation;
    int hsv_value;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct IceBlock {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int ibl_ticksLeft;
    int ibl_bCrackSound;
    GXObject *PTR32 ibl_pFrozen;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct IcePiece {
    int x;
    int y;
    int xVel;
    int yVel;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct IntroDistance {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int ind_distance;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* one line of the Keyboard or Controller page */
struct KeyBinding {
    char kb_szOldName[16];  /* name before the dialog was opened, for Cancel */
    char kb_szName[16];  /* text in the dialog */
    uint kb_uOldKey;  /* key before the dialog was opened */
    uint kb_uKey;  /* keyboard: virtual key, scan code in the upper half; controller: button bit */
    int kb_dlgItem;  /* edit control */
    char kb_szRegName[16];  /* name of the registry value */
};

struct LOGPALETTE256 {
    ushort palVersion;
    ushort palNumEntries;
    PALETTEENTRY palPalEntry[256];
};

struct LevelInfo {
    E_LVF flags;
    uchar levelDir;
    uchar worldDir;
    uchar music;  /* PC: only plays (once) if respawnMusic is 0, otherwise just compared */
    uchar respawnMusic;  /* PC: the track that plays, looped */
    uchar voiceSituation;
    uchar idleAnims;
};

struct LevelSelectEntry {
    char *lse_name;
    int lse_levelPlus1;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Lightning {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int lgt_chance;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct ListType {
    NodeType *lst_head;
    NodeType *lst_tail;
    NodeType *lst_tailPred;
};

struct M1Block {
    ushort blk_tileID;
    ushort blk_contourID;
    ushort blk_contour2ID;
    ushort blk_attributeID;
    ushort blk_tile2ID;
    ushort blk_alternateID;
    ushort blk_junk0;
    ushort blk_junk1;
};

struct M1BlockAnim {
    M1Block *PTR32 ban_blocks;
    int ban_blockID;
    int ban_index;
    int ban_timer;
    int ban_speed;
};

typedef uchar M1Contour[32];

struct M1Level {
    CDIO_Directory *lvl_dir;
    RM_Map *lvl_map;
    void *PTR32 *lvl_mapBlk;
    M1Contour *PTR32 *lvl_contours;
    void *PTR32 *lvl_contoursBlk;
    M1Block *PTR32 *lvl_blocks;
    void *PTR32 *lvl_blocksBlk;
    M1BlockAnim *lvl_blockAnims;
    M1Tile *lvl_tiles;
};

struct M1Tile {
    CD_UIMAGE *PTR32 mt_image;
    ushort *PTR32 mt_plut;
    uint mt_pixc;
};

struct M1TileAnim {
    M1Tile *PTR32 tan_tiles;
    int tan_tileID;
    int tan_index;
    int tan_timer;
    int tan_speed;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MapNode {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int mnd_destTv;
    int gob_work2;
    ObjPath *PTR32 plt_path;
    PathPoint *PTR32 plt_pos;
    int gob_work5;
    int gob_work6;
    E_PLAT plt_flags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MapPlayer {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mpl_steps;
    ushort mpl_tvId;
    ushort mpl_nextPath;
    int mpl_nFrames;
    int mpl_move;
    int mpl_frameClock;
    int mpl_dir;
    int mpl_wantedDir;
    ushort mpl_world : 4;
    ushort mpl_idleTicks : 12;
    byte mpl_unused;
    char mpl_turnStep;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MapScenery {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    ushort msc_tvId;
    ushort msc_level;
    int msc_state;
    int msc_options;
    int msc_frameSpeed;
    int msc_frameClock;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MapTv {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mtv_id;
    int mtv_level;
    int mtv_door;
    E_MAPTV mtv_flags;
    int mtv_pathLeft;
    int mtv_pathRight;
    int mtv_pathUp;
    int mtv_pathDown;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MapTvPicture {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mtp_bBig;
    ushort mtp_tvId;
    ushort mtp_level;
    /* The animation of this state */
    ushort mtp_firstFrame;
    short mtp_lastFrame;
    int mtp_frameClock;
    ushort mtp_frameSpeed;
    ushort mtp_unused1;
    /* E_TVPICTURE and flags */
    byte mtp_state;
    /* E_TVPICTURE after the burst of static */
    byte mtp_nextState : 4;
    byte mtp_unused2 : 4;
    ushort mtp_unused3;
    ushort mtp_world;
    byte mtp_unused4;
    char mtp_blinkStep;
    int mtp_burstTime;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MenuItem {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mi_id;
    char *PTR32 mi_text;
    int mi_idAbove;
    int mi_idBelow;
    int mi_linkedId;
    E_MIKIND mi_kind;
    int mi_value;
    E_MIF mi_flags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MnuZoom {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mz_mode;
    int mz_width;
    int mz_height;
    int mz_frame;
    int mz_bLastPart;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Morphina {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int mor_part;
    int mor_order;
    int mor_orderArg;
    int mor_answer;
    int gob_work4;
    int mor_screenX;
    int mor_smokeTicks;
    int mor_remoteKind;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct MsgBox {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    E_MBF mb_flags;
    GXLoadObject *PTR32 mb_picture;
    int gob_xAccl;
    int mb_animSpeed;
    int mb_closeDelay;
    int mb_animPhase;
    char *PTR32 mb_text;
    uint mb_margins;
    uint mb_state;
    int mb_width;
    int mb_height;
    int mb_growW;
    int mb_growH;
    uint mb_fullSize;
    GXLoadObject *PTR32 mb_font;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct MusicTestEntry {
    char *name;  /* shown on the options screen */
    int level;  /* its aLevelInfo music is played */
};

struct MusicTrack {
    int track;  /* MUS\GEX%03d.MUS */
    int loopOffset;  /* byte (= sample) to continue from at the end */
};

struct PathPoint {
    char pp_dx;
    char pp_dy;
};

struct ObjPath {
    ushort pth_lastPointOffset;
    ushort pth_unused2;
    PathPoint pth_points[1];
};

/* An object of the map. For the packed fields see OIN_* */
struct ObjectIntro {
    uint oin_InitPos;
    uint oin_IndexByYNType;
    uint oin_FlagsNLoadID;
    ObjectIntro_Wired *PTR32 oin_pWired;
};

typedef void ObjectIntroFunc(ObjectIntro *, ObjectIntroTracker *);

struct ObjectIntroTracker {
    ObjectIntro *oit_rgOinFirst;
    ObjectIntroFunc *oit_pAddFunc;
    int oit_cntOin;
    int oit_dxWrap;
    int oit_dyWrap;
    int oit_iXL;
    int oit_iXR;
    int oit_iYT;
    int oit_iYB;
    int oit_dxScreen;
    int oit_dyScreen;
    int oit_cxScreen;
    int oit_cyScreen;
    int oit_dpixIntro;
    int oit_dpixRemove;
};

struct ObjectIntro_Wired {
    uint type;
    uint data;
};

typedef void ObjectListFunc(GXObject *obj);

struct OptionsButton {
    char glyph[4];  /* $ % ^ # are the PlayStation button shapes */
    int itemId;  /* menu item (gob_work0) using this button, -1 = none */
    byte padIndex;  /* index into abPadMap */
    byte pad[3];
};

struct OptionsGexAnim {
    int group;  /* frame group of the Gex graphics */
    int lastFrame;
    int frame;  /* 16.16 */
    int speed;  /* 16.16 frames per game frame */
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct OptionsScreen {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    char *PTR32 opt_title;
    int opt_idAbove;
    int opt_idBelow;
    int opt_selectedId;
    E_MIKIND opt_selectedKind;
    int opt_gexAnim;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* PSY-Q POLY_FT4, code 0x2c (|2 semi): textured quad, 10 words; used for flipped, scaled and rotated images */
struct POLY_FT4 {
    uint tag;
    uchar r0;
    uchar g0;
    uchar b0;
    uchar code;
    short x0;
    short y0;
    uchar u0;
    uchar v0;
    ushort clut;
    short x1;
    short y1;
    uchar u1;
    uchar v1;
    ushort tpage;
    short x2;
    short y2;
    uchar u2;
    uchar v2;
    ushort pad1;
    short x3;
    short y3;
    uchar u3;
    uchar v3;
    ushort pad2;
};

/* PSY-Q primitive header: tag = next pointer (low 24 bits, 0xffffff ends) | word count << 24; code selects the primitive */
struct P_TAG {
    uint tag;
    uchar r0;
    uchar g0;
    uchar b0;
    uchar code;
};

struct PadButtons {
    char left;
    char right;
    char up;
    char down;
    char tongue;
    char jump;
    char tail;
    char stop;
    char run;
    char rightShift;
    char pause;
    char stop2;
    char extra12;
    char extra13;
    char extra14;
};

struct ParaObject {
    uint gdo_flags;
    GXLoadObject *PTR32 gdo_objectLoadData;
    int gdo_currentFrameGroup;
    int gdo_currentFrameNdx;
    int gdo_xoffset;
    int gdo_yoffset;
    int gdo_dist;  /* width: next object starts this far to the right, 16.16 */
    int gdo_animSpeed;
    int gdo_animTimer;
};

struct ParaStrip {
    uint prs_flags;
    int prs_xOffset;  /* x scroll inside the current object, 16.16 */
    int prs_yPos;  /* strip top y, 16.16 (wrapped by par_height) */
    int prs_yPos2;
    int prs_xSpeed;
    int prs_ySpeed;
    int prs_xVel;
    int prs_yVel;
    int prs_xold;
    int prs_yold;
    int prs_firstImageNdx;  /* index of the object at the left edge (changes as the strip scrolls) */
    int prs_lastImageNdx;
    ParaObject *PTR32 prs_objects[1];  /* inline list of objects (prs_firstImageNdx..prs_lastImageNdx), drawn left to right */
};

struct Parallax {
    uint par_flags;
    int par_height;
    int par_oldXPos;
    int par_oldYPos;
    uint par_yPos;
    int par_ySpeed;
    ParaStrip *PTR32 par_strips[1];  /* inline NULL-terminated list of strips */
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct ParallaxObject {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int pob_part;
    int pob_layer;
    Parallax *PTR32 *PTR32 pob_list;
    void *PTR32 *PTR32 pob_blocks;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Loaded parallax part, shared by the objects that use it */
struct ParallaxSlot {
    void *PTR32 *pls_blocks;  /* 0 = free */
    Parallax *PTR32 *pls_list;  /* null-terminated */
    int pls_part;  /* part of the level file */
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Particle {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    E_PARTICLE prt_effects;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int prt_ticksPerFrame;
    int prt_frameTicks;
    int prt_spin;
    int prt_spinAccl;
    int prt_xScaleVel;
    int prt_xScaleAccl;
    int prt_yScaleVel;
    int prt_yScaleAccl;
    int prt_ticksLeft;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct PerspBlock {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    GXObject *PTR32 pbk_back;
    GXObject *PTR32 pbk_front;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int pbk_platFlags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef void PlatFunc(GXObject *plat);

/* Object struct GXObject with names for the fields this object uses its own way */
struct Platform {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int plt_frameSpeed;
    int plt_speed;
    int plt_accl;
    ObjPath *PTR32 plt_path;
    PathPoint *PTR32 plt_pos;
    int plt_fraction;
    int plt_maxSpeed;
    E_PLAT plt_flags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef void PlayerFunc(GXPlayer *player);

/* Object struct GXObject with names for the fields this object uses its own way */
struct PortalDoor {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int pdo_spinFlag;
    int gob_work2;
    int gob_work3;
    int pdo_bArrived;
    int gob_work5;
    int gob_work6;
    int pdo_doorId;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct PowerUp {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    E_POWERUP pup_kind;
    int pup_frameClock;
    int pup_shellStep;
    int gob_work3;
    int pup_spinAngle;
    int pup_screenX;
    int pup_screenY;
    int pup_moveFlags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct PowerUpAnimStep {
    int pas_frame;
    int pas_scale;
};

struct ProjectileAim {
    int pra_xVel;
    int pra_yVel;
    int pra_angle;
};

struct QuadVertex {
    int qv_x;
    int qv_y;
    int qv_u;
    int qv_v;
};

struct RM_Map {
    void *PTR32 *PTR32 rmp_sounds;
    int rmp_width;
    int rmp_height;
    int rmp_screensAcross;
    int rmp_screensDown;
    int rmp_flags;
    void *PTR32 rmp_blockTable;
    void *PTR32 rmp_contours;
    void *PTR32 *PTR32 rmp_objectGroups;
    void *PTR32 *PTR32 rmp_objIntroLists;
    void *PTR32 *PTR32 rmp_tilesetList;
    RM_Screen *PTR32 rmp_screens[1];
};

struct RM_SRow {
    ushort rmr_plots[8];
};

struct RM_Screen {
    uint rms_flags;
    void *PTR32 rms_InitList;
    RM_SRow rms_Rows[8];
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Rain {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int rai_density;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef int ReadAxisFunc(int nPad, int axis);

typedef uint ReadBitsFunc(int nPad);

/* Object struct GXObject with names for the fields this object uses its own way */
struct RedPulse {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int rpl_bOnScreen;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Remote {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int rem_level;
    int rem_kind;
    int rem_style;
    int rem_nextLevel;
    int rem_animTimer;
    int rem_dropState;
    int rem_takenTimer;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct RemoteBar {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int rba_flyX;
    int gob_xpos;
    int gob_ypos;
    int rba_pieceXStep;
    int rba_pieceTicks;
    int rba_pieceX;
    int rba_pieceYStep;
    int rba_pieceScale;
    int rba_pieceY;
    int rba_y;
    int rba_firstSlot;
    int rba_selected;
    int rba_targetY;
    int rba_firedLevel;
    MapTv *PTR32 rba_targetTv;
    int rba_laserTicks;
    int rba_nRemotes;
    int rba_flyLevel;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int rba_flyY;
    E_OB2 gob_flags2;
    int rba_flyTicks;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int rba_slotX;
    int rba_flyScale;
    int rba_flyXStep;
    int rba_flyYStep;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct RezBoss {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    E_REZPART rez_part;
    int rez_order;
    int rez_depth;
    int gob_work3;
    int rez_orderValue;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct RezMonitor {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int rmo_bStill;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int rmo_hoverStep;
    int rmo_hoverTicks;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct RezTurret {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    E_REZPART rtu_part;
    int rtu_side;
    int rtu_coverTicks;
    int gob_work3;
    int gob_work4;
    int rtu_hoverStep;
    int rtu_hoverTicks;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct RezTv {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    E_REZPART rtv_part;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int rtv_bExplode;
    int rtv_spin;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* PSY-Q SPRT, code 0x64 (|2 semi-transparent): textured rectangle, 5 words */
struct SPRT {
    uint tag;
    uchar r0;
    uchar g0;
    uchar b0;
    uchar code;
    short x0;
    short y0;
    uchar u0;
    uchar v0;
    ushort clut;
    short w;
    short h;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct SandGrain {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int sgr_frameTicks;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Scenery {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int scn_frameSpeed;
    int scn_frameClock;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct ScorePopup {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int spo_score;
    int spo_halfWidth;
    int spo_colourStep;
    int spo_ticks;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef int ScriptEventTest(GXObject *obj);

typedef byte *ScriptFunc(byte *script, GXObject *obj);

/* Object struct GXObject with names for the fields this object uses its own way */
struct SharedDataObj {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int sdo_kind;
    int sdo_index;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct ShockedObj {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int shk_bInvert;
    int shk_blinkTicks;
    int shk_ticksLeft;
    int gob_work3;
    int shk_sparkX;
    int shk_sparkY;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct SideJumpDef {
    uint dirFlags;
    int turn;
    int bYFirst;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct SineMover {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int smv_frameSpeed;
    int gob_maxxVel;
    int gob_xAccl;
    int smv_frameClock;
    int gob_maxyVel;
    int gob_yAccl;
    int smv_phases;
    int smv_centreY;
    int smv_centreX;
    int smv_speedY;
    int smv_speedX;
    int smv_rangeY;
    int smv_rangeX;
    int smv_sineFlags;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct SkullWheel {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int whl_role;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef void SprtFunc(SPRT *prim);

/* Object struct GXObject with names for the fields this object uses its own way */
struct StaticPanel {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int sp_bFirstDraw;
    int sp_scroll;
    int gob_work2;
    int sp_moveY;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct SuctionTube {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int stu_flags;
    int stu_direction;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct SunSnake {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int snk_part;
    int snk_stage;
    int gob_work3;
    int gob_work4;
    int snk_role;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* last places of a part of the Sun Snake; the next part follows with a delay */
struct SunSnakeTrail {
    int sst_x1;  /* place 1 tick ago */
    int sst_y1;
    int sst_x2;  /* place 2 ticks ago */
    int sst_y2;
};

struct SwirlFit {
    int swf_xScale;
    int swf_yScale;
    int swf_xOffset;
    int swf_yOffset;
};

/* PSY-Q TILE, code 0x60 (|2 semi): flat rectangle; 0x68/0x70/0x78 are TILE_1/8/16 */
struct TILE {
    uint tag;
    uchar r0;
    uchar g0;
    uchar b0;
    uchar code;
    short x0;
    short y0;
    short w;
    short h;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct Tally {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int tal_step;
    int tal_points;
    int tal_delay;
    int tal_count;
    int tal_unused4;
    int tal_remoteFrame;
    int tal_unused6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Texture stored in level parts 2 and 3 */
struct TexCell {
    short txc_width;  /* in VRAM words; 0 = empty cell */
    short txc_height;
    ushort txc_pixels[1];
};

typedef int TileHitFunc(GXObject *obj, M1Block *block);

struct TileData {
    E_TILE til_flags;  /* E_TILE */
    int til_data;  /* bumper size / slope number */
    TileHitFunc *til_ptr;  /* never called on PC */
    TileHitFunc *til_leftFunc;  /* left edge of the object is in the tile */
    TileHitFunc *til_rightFunc;  /* right edge */
    TileHitFunc *til_upFunc;  /* top edge */
    TileHitFunc *til_downFunc;  /* bottom edge */
    TileHitFunc *til_groundFunc;  /* never called on PC */
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct TitleScreen {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int tit_gexSlide;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int tit_logoY;
    int tit_gexY;
    int gob_work3;
    int tit_gexX;
    int gob_work5;
    int tit_selectedId;
    int tit_startTime;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

struct TubeMove {
    int xVel;
    int yVel;
    int xScale;
    int yScale;
    int angle;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct TurtleNeck {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int gob_work0;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int tnk_index;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct VideoTape {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int vtp_ticksLeft;
    int gob_work1;
    int gob_work2;
    int gob_work3;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

/* Object struct GXObject with names for the fields this object uses its own way */
struct VoiceControl {
    NodeType gob_node;
    E_OBJTYPE gob_type;
    GXLoadObject *gob_objectLoadData;
    GXAniScript gob_scripts[2];
    int gob_currentFrameGroup;
    int gob_currentFrameIndex;
    ObjectInitFunc *gob_initFunc;
    ObjectFunc *gob_doitFunc;
    ObjectFunc *gob_drawFunc;
    ObjectClidFunc *gob_clidFunc;
    int gob_field[1];  /* Script field 0, see GXObject */
    E_OB gob_flags;
    int gob_state;
    int gob_newState;
    int gob_xpos;
    int gob_ypos;
    int gob_xVel;
    int gob_maxxVel;
    int gob_xAccl;
    int gob_yVel;
    int gob_maxyVel;
    int gob_yAccl;
    int vct_addSituation;
    int vct_forceSituation;
    int vct_bClearPool;
    int vct_bEndForced;
    int gob_work4;
    int gob_work5;
    int gob_work6;
    int gob_work7;
    int gob_flashTime;
    uint gob_pixc;
    void *PTR32 gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    int gob_oldContourDist;
    E_OB2 gob_flags2;
    int gob_leftEdge;
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    int gob_sWork0;
    int gob_sWork1;
    int gob_sWork2;
    int gob_sWork3;
    GXObject *PTR32 gob_platform;
    int gob_platHitType;
    int gob_dummy_for_pluts;
    ushort gob_workPLUT[32];
    GXObject *PTR32 gob_parent;
    GXObject *PTR32 gob_child;
    GXObject *PTR32 gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *PTR32 gob_pCheckClidFunc;
    GXHitArea *PTR32 gob_phaClid;
    GXHitArea *PTR32 gob_phaClidWith;
    GXObject *PTR32 gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *PTR32 gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *PTR32 gob_poin;
    ObjectIntroTracker *PTR32 gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    int gap;
};

typedef void VoidFunc(void);

/* queued LoadImage: copied into VRAM by GFX_RenderFrame before drawing */
struct VramUpload {
    VramUpload *vu_next;
    RectT vu_rect;
    void *vu_src;
};

struct XYPair {
    int xy_x;
    int xy_y;
};

typedef int checkClidFunc(GXObject *, GXObject *);

#pragma pack(pop)

/* Sizes in the original game. These have the same layout in the 64-bit program (level files) */
C_ASSERT(sizeof(IntPoint) == 0x8);
C_ASSERT(sizeof(GXObjectEvent) == 0x8);
C_ASSERT(sizeof(BITMAPINFO256) == 0x428);
C_ASSERT(sizeof(BumperBounce) == 0xc);
C_ASSERT(sizeof(CDIO_DirEntry) == 0x10);
C_ASSERT(sizeof(CD_IMAGE) == 0x14);
C_ASSERT(sizeof(CD_IMAGEPART) == 0x8);
C_ASSERT(sizeof(CD_UIMAGE) == 0x1c);
C_ASSERT(sizeof(ClipRect) == 0x18);
C_ASSERT(sizeof(CrawlProbe) == 0xc);
C_ASSERT(sizeof(RectT) == 0x8);
C_ASSERT(sizeof(DISPENV) == 0x14);
C_ASSERT(sizeof(DRAWENV) == 0x5c);
C_ASSERT(sizeof(DR_MODE) == 0xc);
C_ASSERT(sizeof(DrawTexInfo) == 0x8);
C_ASSERT(sizeof(FaceNudge) == 0x10);
C_ASSERT(sizeof(PLUT16) == 0x24);
C_ASSERT(sizeof(FontGlyph) == 0x8);
C_ASSERT(sizeof(FontData) == 0x32c);
C_ASSERT(sizeof(GXContour) == 0x10);
C_ASSERT(sizeof(GXHitArea) == 0x10);
C_ASSERT(sizeof(GXHotTable) == 0x8);
C_ASSERT(sizeof(GXLoadObject) == 0x14);
C_ASSERT(sizeof(GXObFrame) == 0x24);
C_ASSERT(sizeof(GXObImage) == 0x14);
C_ASSERT(sizeof(GXObjecTableEntry) == 0x8);
C_ASSERT(sizeof(GXObjectInitData) == 0x8);
C_ASSERT(sizeof(GXPath) == 0x8);
C_ASSERT(sizeof(HsvShift) == 0xc);
C_ASSERT(sizeof(IcePiece) == 0x10);
C_ASSERT(sizeof(KeyBinding) == 0x3c);
C_ASSERT(sizeof(LOGPALETTE256) == 0x404);
C_ASSERT(sizeof(LevelInfo) == 0x8);
C_ASSERT(sizeof(M1Block) == 0x10);
C_ASSERT(sizeof(M1BlockAnim) == 0x14);
C_ASSERT(sizeof(M1Tile) == 0xc);
C_ASSERT(sizeof(M1TileAnim) == 0x14);
C_ASSERT(sizeof(MusicTrack) == 0x8);
C_ASSERT(sizeof(PathPoint) == 0x2);
C_ASSERT(sizeof(ObjPath) == 0x6);
C_ASSERT(sizeof(ObjectIntro) == 0x10);
C_ASSERT(sizeof(ObjectIntro_Wired) == 0x8);
C_ASSERT(sizeof(OptionsButton) == 0xc);
C_ASSERT(sizeof(OptionsGexAnim) == 0x10);
C_ASSERT(sizeof(POLY_FT4) == 0x28);
C_ASSERT(sizeof(P_TAG) == 0x8);
C_ASSERT(sizeof(PadButtons) == 0xf);
C_ASSERT(sizeof(ParaObject) == 0x24);
C_ASSERT(sizeof(ParaStrip) == 0x34);
C_ASSERT(sizeof(Parallax) == 0x1c);
C_ASSERT(sizeof(PowerUpAnimStep) == 0x8);
C_ASSERT(sizeof(ProjectileAim) == 0xc);
C_ASSERT(sizeof(QuadVertex) == 0x10);
C_ASSERT(sizeof(RM_Map) == 0x30);
C_ASSERT(sizeof(RM_SRow) == 0x10);
C_ASSERT(sizeof(RM_Screen) == 0x88);
C_ASSERT(sizeof(SPRT) == 0x14);
C_ASSERT(sizeof(SideJumpDef) == 0xc);
C_ASSERT(sizeof(SunSnakeTrail) == 0x10);
C_ASSERT(sizeof(SwirlFit) == 0x10);
C_ASSERT(sizeof(TILE) == 0x10);
C_ASSERT(sizeof(TexCell) == 0x6);
C_ASSERT(sizeof(TubeMove) == 0x14);
C_ASSERT(sizeof(XYPair) == 0x8);

/* Objects: from gob_field on they have the original layout, because the scripts reach the members by number. All kinds
   of objects have the same size */
#define GOB_SCRIPT_PART_SIZE(type) (sizeof(type) - offsetof(type, gob_field))
#define C_ASSERT_OBJECT(type)                                                                                          \
    C_ASSERT(sizeof(type) == sizeof(GXObject) && offsetof(type, gob_field) == offsetof(GXObject, gob_field))
C_ASSERT(GOB_SCRIPT_PART_SIZE(GXObject) == 0x19c);
C_ASSERT_OBJECT(AutoscrollTrigger);
C_ASSERT_OBJECT(BonusClock);
C_ASSERT_OBJECT(Breath);
C_ASSERT_OBJECT(Bubble);
C_ASSERT_OBJECT(BumperFlash);
C_ASSERT_OBJECT(BurningObj);
C_ASSERT_OBJECT(CamStop);
C_ASSERT_OBJECT(CameraDoor);
C_ASSERT_OBJECT(CameraFlash);
C_ASSERT_OBJECT(CyanSkull);
C_ASSERT_OBJECT(FrozenObj);
C_ASSERT(sizeof(GXPlayer) == sizeof(GXObject) && offsetof(GXPlayer, gob_points) == offsetof(GXObject, gob_field));
C_ASSERT_OBJECT(GoldenFly);
C_ASSERT_OBJECT(IceBlock);
C_ASSERT_OBJECT(IntroDistance);
C_ASSERT_OBJECT(Lightning);
C_ASSERT_OBJECT(MapNode);
C_ASSERT_OBJECT(MapPlayer);
C_ASSERT_OBJECT(MapScenery);
C_ASSERT_OBJECT(MapTv);
C_ASSERT_OBJECT(MapTvPicture);
C_ASSERT_OBJECT(MenuItem);
C_ASSERT_OBJECT(MnuZoom);
C_ASSERT_OBJECT(Morphina);
C_ASSERT_OBJECT(MsgBox);
C_ASSERT_OBJECT(OptionsScreen);
C_ASSERT_OBJECT(ParallaxObject);
C_ASSERT_OBJECT(Particle);
C_ASSERT_OBJECT(PerspBlock);
C_ASSERT_OBJECT(Platform);
C_ASSERT_OBJECT(PortalDoor);
C_ASSERT_OBJECT(PowerUp);
C_ASSERT_OBJECT(Rain);
C_ASSERT_OBJECT(RedPulse);
C_ASSERT_OBJECT(Remote);
C_ASSERT_OBJECT(RemoteBar);
C_ASSERT_OBJECT(RezBoss);
C_ASSERT_OBJECT(RezMonitor);
C_ASSERT_OBJECT(RezTurret);
C_ASSERT_OBJECT(RezTv);
C_ASSERT_OBJECT(SandGrain);
C_ASSERT_OBJECT(Scenery);
C_ASSERT_OBJECT(ScorePopup);
C_ASSERT_OBJECT(SharedDataObj);
C_ASSERT_OBJECT(ShockedObj);
C_ASSERT_OBJECT(SineMover);
C_ASSERT_OBJECT(SkullWheel);
C_ASSERT_OBJECT(StaticPanel);
C_ASSERT_OBJECT(SuctionTube);
C_ASSERT_OBJECT(SunSnake);
C_ASSERT_OBJECT(Tally);
C_ASSERT_OBJECT(TitleScreen);
C_ASSERT_OBJECT(TurtleNeck);
C_ASSERT_OBJECT(VideoTape);
C_ASSERT_OBJECT(VoiceControl);

/* With normal pointers or handles: larger in the 64-bit program */
#ifndef _WIN64
C_ASSERT(sizeof(GXObject) == 0x204);
C_ASSERT(sizeof(AnglePoints) == 0x44);
C_ASSERT(sizeof(AsyncOwner) == 0x4);
C_ASSERT(sizeof(AsyncRequest) == 0x48);
C_ASSERT(sizeof(CDIO_File) == 0x10);
C_ASSERT(sizeof(AsyncLoad) == 0x5c);
C_ASSERT(sizeof(NodeType) == 0x8);
C_ASSERT(sizeof(GXAniScript) == 0x20);
C_ASSERT(sizeof(BlockLoad) == 0x34);
C_ASSERT(sizeof(BlockRead) == 0x58);
C_ASSERT(sizeof(CDIO_Directory) == 0xc);
C_ASSERT(sizeof(FrameInfo) == 0x28);
C_ASSERT(sizeof(CollideInfo) == 0x58);
C_ASSERT(sizeof(CollideObject) == 0xc);
C_ASSERT(sizeof(InputRecording) == 0x18);
C_ASSERT(sizeof(Controller) == 0x24);
C_ASSERT(sizeof(DrawCacheSlot) == 0x14);
C_ASSERT(sizeof(FONTType) == 0x14);
C_ASSERT(sizeof(GXObjectData) == 0x18);
C_ASSERT(sizeof(LevelSelectEntry) == 0x8);
C_ASSERT(sizeof(ListType) == 0xc);
C_ASSERT(sizeof(M1Level) == 0x24);
C_ASSERT(sizeof(MusicTestEntry) == 0x8);
C_ASSERT(sizeof(ObjectIntroTracker) == 0x3c);
C_ASSERT(sizeof(ParallaxSlot) == 0xc);
C_ASSERT(sizeof(TileData) == 0x20);
C_ASSERT(sizeof(VramUpload) == 0x10);
#endif

#endif
