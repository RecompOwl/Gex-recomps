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

typedef struct IntPoint IntPoint;
typedef struct AnglePoints AnglePoints;
typedef struct NodeType NodeType;
typedef struct GXAniScript GXAniScript;
typedef struct GXObjectEvent GXObjectEvent;
typedef struct BumperBounce BumperBounce;
typedef struct CDIO_Directory CDIO_Directory;
typedef struct CD_IMAGE CD_IMAGE;
typedef struct CD_IMAGEPART CD_IMAGEPART;
typedef struct CD_UIMAGE CD_UIMAGE;
typedef struct ClipRect ClipRect;
typedef struct FrameInfo FrameInfo;
typedef struct CollideInfo CollideInfo;
typedef struct CollideObject CollideObject;
typedef struct InputRecording InputRecording;
typedef struct Controller Controller;
typedef struct CrawlProbe CrawlProbe;
typedef struct RectT RectT;
typedef struct DISPENV DISPENV;
typedef struct DRAWENV DRAWENV;
typedef struct DR_MODE DR_MODE;
typedef struct DrawCacheSlot DrawCacheSlot;
typedef struct DrawTexInfo DrawTexInfo;
typedef struct FONTType FONTType;
typedef struct FaceNudge FaceNudge;
typedef struct FontGlyph FontGlyph;
typedef struct GXContour GXContour;
typedef struct GXHitArea GXHitArea;
typedef struct GXHotTable GXHotTable;
typedef struct GXLoadObject GXLoadObject;
typedef struct GXObFrame GXObFrame;
typedef struct GXObImage GXObImage;
typedef struct StartValue StartValue;
typedef struct LevelPart LevelPart;
typedef struct ObjectIntroList ObjectIntroList;
typedef struct GXObjecTableEntry GXObjecTableEntry;
typedef struct GXObject GXObject;
typedef struct GXObjectData GXObjectData;
typedef struct HsvShift HsvShift;
typedef struct IcePiece IcePiece;
typedef struct LevelInfo LevelInfo;
typedef struct LevelSelectEntry LevelSelectEntry;
typedef struct ListType ListType;
typedef struct M1Block M1Block;
typedef struct M1BlockAnim M1BlockAnim;
typedef struct M1Level M1Level;
typedef struct M1Tile M1Tile;
typedef struct M1TileAnim M1TileAnim;
typedef struct M1TileAnims M1TileAnims;
typedef struct GXAnim GXAnim;
typedef struct PartMemory PartMemory;
typedef struct PartEntry PartEntry;
typedef struct TileCelList TileCelList;
typedef struct MusicTestEntry MusicTestEntry;
typedef struct MusicTrack MusicTrack;
typedef struct PathPoint PathPoint;
typedef struct ObjPath ObjPath;
typedef struct ObjectIntro ObjectIntro;
typedef struct ObjectIntroTracker ObjectIntroTracker;
typedef struct OptionsButton OptionsButton;
typedef struct OptionsGexAnim OptionsGexAnim;
typedef struct POLY_FT4 POLY_FT4;
typedef struct P_TAG P_TAG;
typedef struct PadButtons PadButtons;
typedef struct ParaObject ParaObject;
typedef struct ParaStrip ParaStrip;
typedef struct Parallax Parallax;
typedef struct ParallaxSlot ParallaxSlot;
typedef struct PowerUpAnimStep PowerUpAnimStep;
typedef struct ProjectileAim ProjectileAim;
typedef struct QuadVertex QuadVertex;
typedef struct RM_Map RM_Map;
typedef struct RM_SRow RM_SRow;
typedef struct RM_Screen RM_Screen;
typedef struct SPRT SPRT;
typedef struct SideJumpDef SideJumpDef;
typedef struct SunSnakeTrail SunSnakeTrail;
typedef struct SwirlFit SwirlFit;
typedef struct TILE TILE;
typedef struct TileData TileData;
typedef struct TubeMove TubeMove;
typedef struct VramUpload VramUpload;
typedef struct XYPair XYPair;

typedef void AiInputFunc(int nPad, int bAxis, int axis, uint *pBits, int *pValue, int unused6, int unused7);

/* Start of every primitive, a primitive is one thing to draw. They are linked in a list, code tells what it is (E_PRIM) */
struct P_TAG {
    P_TAG *next;
    uchar r0; /* brightness, or colour of a TILE */
    uchar g0;
    uchar b0;
    uchar code;
};

struct IntPoint {
    int x;
    int y;
};

struct AnglePoints {
    GXObFrame *ap_frame;
    IntPoint ap_rect[4];  /* corners (TL, TR, BR, BL), not rotated and not scaled, at the object position */
    IntPoint ap_rotated[4];  /* the same corners scaled and rotated, as the other object sees them */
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

typedef int ObjectPairFunc(GXObject *obj, GXObject *other);

struct GXObjectEvent {
    E_SEVENT goe_eventType;  /* 0 = free */
    byte *goe_eventScript;
};

struct BumperBounce {
    int bb_xVel;
    int bb_yVel;
    int bb_request;
};

/* Opened LEV or IDL file, all of it in memory. It starts with the number of the last part and a table with 4 dwords for each
   part: number, size, position, 0. Part 0 is empty */
struct CDIO_Directory {
    byte *cdd_data; /* NULL = not open */
    uint cdd_size;
    int cdd_lastPart;
};

/* A part of a level file and the structures made from it (level_part.c) */
struct LevelPart {
    int lpt_number;
    uint lpt_size;
    byte *lpt_data; /* as in the file */
    uint lpt_root; /* place of the structure that leads to all others */
    PartMemory *lpt_memory;
    PartEntry *lpt_entries;
    uint lpt_nEntries;
    uint lpt_nMaxEntries;
};

/* Kinds of structures that others can share */
typedef enum E_PARTSTRUCT {
    PS_HIT_AREAS,
    PS_HOTSPOTS,
    PS_FRAME_CONTOUR,
    PS_PATH,
    PS_PALETTE,
    PS_IMAGE,
    PS_FRAME_IMAGE,
    PS_FRAME,
    PS_OBJECT_GRAPHICS,
    PS_START_VALUES,
    PS_SCREEN,
    PS_BLOCKS,
    PS_PARALLAX_OBJECT
} E_PARTSTRUCT;

struct CD_IMAGE {
    int cdi_width;
    int cdi_height;
    int cdi_xOffset;
    int cdi_yOffset;
    uchar cdi_flags;
    uchar cdi_pad;
    short cdi_cacheSlot;
};

/* A picture is made of parts, each is one primitive. Place in the picture and size in pixels */
struct CD_IMAGEPART {
    int cdp_offset; /* of its pixels in cdu_pixels (packed images: when unpacked) */
    uchar cdp_width;
    uchar cdp_height;
    short cdp_x;
    short cdp_y;
};

struct CD_UIMAGE {
    CD_IMAGE cdu_image;
    int cdu_nParts;
    CD_IMAGEPART *cdu_parts;
    const byte *cdu_pixels; /* packed with IMG_PACKED */
    uint cdu_size; /* bytes that can be read there: up to the end of the file */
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

/* Own command of a recording; returns the position after its data */
typedef byte *PlaybackFunc(byte *data);

struct InputRecording {
    int ir_active;
    PlaybackFunc **ir_opcodeFuncs;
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

/* Texture page for the following primitives */
struct DR_MODE {
    P_TAG tag;
    uint mode;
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

/* static VRAM texture (level tiles at 0x460e08, objects at 0x460f6c, indexed by cdi_cacheSlot): tpage, u, v, VRAM x/y */
struct DrawTexInfo {
    ushort dti_tpage;
    uchar dti_u;
    uchar dti_v;
    short dti_x;
    short dti_y;
};

/* one character: rectangle in the font image, in pixels */
struct FontGlyph {
    short fgl_u;
    short fgl_v;
    short fgl_width;
    short fgl_height;
};

/* The font, from the file LEV/GEX001.LEV. Its picture is in the VRAM */
struct FONTType {
    ushort colours[PLUT_HEADER + 16];
    ushort *plut; /* the first colour of colours */
    FontGlyph glyphs[NUM_FONT_GLYPHS]; /* characters 0x20..0x7f; TXT_DrawPrint maps a-z to A-Z */
    byte firstChar;
    byte lastChar;
    int charHeight;
    int charXAdjust;
};

struct FaceNudge {
    int dx;
    int dy;
    int stepX;
    int stepY;
};

struct GXContour {
    int gxcon_xoffset;
    int gxcon_yoffset;
    uint gxcon_width;
    byte *gxcon_data; /* height for each column */
};

struct GXHitArea {
    int gxha_left;
    int gxha_top;
    int gxha_right;
    int gxha_bottom;
};

struct GXHotTable {
    int gxhtb_numTables;
    int **gxhtb_tables;
};

/* The frames of an animation. The number of the frame that comes after the last one is possible too: it means the end */
struct GXAnim {
    int gan_nFrames;
    GXObFrame **gan_frames;
};

/* Graphics and scripts of a kind of object */
struct GXLoadObject {
    GXAnim *gxlob_anims;
    int gxlob_nAnims;
    byte **gxlob_scripts;
    int gxlob_nScripts;
    uint gxlob_version; /* 0 = gxlob_numAnims and gxlob_numFrames are missing */
    int gxlob_numAnims; /* as it is in the file, only for the error messages */
    int *gxlob_numFrames;
};

struct GXObFrame {
    int gxfrm_left;
    int gxfrm_top;
    int gxfrm_right;
    int gxfrm_bottom;
    GXHitArea *gxfrm_hitAreas;
    GXHotTable *gxfrm_hotspots;
    GXObImage **gxfrm_images;
    ObjPath *gxfrm_path;
    GXContour *gxfrm_contour;
};

struct GXObImage {
    short gximg_yOffset;
    short gximg_xOffset;
    E_OB gximg_flags; /* OB_FLIPX, OB_FLIPY */
    CD_UIMAGE *gximg_image;
    ushort *gximg_plut;
    uint gximg_pixc;
};

/* Start value of an object, from the level file. A list ends with svl_type = 0 */
struct StartValue {
    uint svl_type; /* number of the member (GOB_FIELD_NUMBER) and VALUE_IS_POINTER or WIRED_CREATE_OBJECT */
    uint svl_value;
    ObjPath *svl_path; /* with VALUE_IS_POINTER: a path or a text */
    char *svl_text;
};
struct GXObjecTableEntry {
    GXLoadObject *gte_loadData; /* NULL = end of the list */
    StartValue *gte_initData;
};

/* An object of the game: Gex, enemies, platforms, texts ... All kinds have the same structure. The meaning of gob_work0-7
   depends on the kind: each has its own names for them in the union. The scripts reach the members from gob_points to
   gob_platHitType by their number (E_SFIELD), see GOB_GetField and GOB_SetField */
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
    int gob_points; /* field 0 */
    E_OB gob_flags;
    union {
        int gob_state;
        E_PARTICLE prt_effects; /* Particle */
    };
    union {
        int gob_newState;
        int rba_flyX; /* RemoteBar */
    };
    int gob_xpos;
    int gob_ypos;
    union {
        int gob_xVel;
        E_MBF mb_flags; /* MsgBox */
        int rba_pieceXStep; /* RemoteBar */
        int smv_frameSpeed; /* SineMover */
    };
    union {
        int gob_maxxVel;
        int rba_pieceTicks; /* RemoteBar */
    };
    union {
        int gob_xAccl;
        int rba_pieceX; /* RemoteBar */
    };
    union {
        int gob_yVel;
        int mb_animSpeed; /* MsgBox */
        int rba_pieceYStep; /* RemoteBar */
        int smv_frameClock; /* SineMover */
        int tit_gexSlide; /* TitleScreen */
    };
    union {
        int gob_maxyVel;
        int mb_closeDelay; /* MsgBox */
        int rba_pieceScale; /* RemoteBar */
    };
    union {
        int gob_yAccl;
        int mb_animPhase; /* MsgBox */
        int rba_pieceY; /* RemoteBar */
    };
    union {
        struct {
            int gob_work0;
            int gob_work1;
            int gob_work2;
            int gob_work3;
            int gob_work4;
            int gob_work5;
            int gob_work6;
            int gob_work7;
        };
        struct { /* AutoscrollTrigger */
            int asc_speedX;
            int asc_speedY;
        };
        struct { /* BonusClock */
            int bcl_seconds;
            int bcl_ticks;
        };
        struct { /* Breath */
            int brt_frameTicks;
            int brt_puffTimer;
            int brt_nLookBack;
        };
        struct { /* Bubble */
            int bub_bSlowedDown;
            int bub_driftTicks;
        };
        struct { /* BumperFlash */
            int bfl_ticks;
            int bfl_step;
            int bfl_bBig;
            int bfl_side;
        };
        struct { /* BurningObj */
            int brn_direction;
            int brn_step;
            int brn_nColours;
            int : 32;
            int brn_centreX;
            int brn_centreY;
            int brn_halfWidth;
            int brn_halfHeight;
        };
        struct { /* CamStop */
            int cst_side;
            int : 32;
            int : 32;
            int : 32;
            int cst_screenX;
            int cst_screenY;
            int cst_cameraX;
            int cst_cameraY;
        };
        struct { /* CameraDoor */
            int cdr_state;
            int cdr_ticks;
            int cdr_unused2;
            int cdr_bCloseSound;
            int : 32;
            int : 32;
            int : 32;
            int cdr_doorId;
        };
        struct { /* CameraFlash */
            int cfl_step;
            int cfl_ticks;
        };
        struct { /* CyanSkull */
            int skl_index;
            int skl_angle;
            int skl_oldAngle;
        };
        struct { /* GoldenFly */
            int gfl_frameTicks;
            int gfl_bEaten;
        };
        struct { /* IceBlock */
            int ibl_ticksLeft;
            int ibl_bCrackSound;
        };
        struct { /* IntroDistance */
            int ind_distance;
        };
        struct { /* Lightning */
            int lgt_chance;
        };
        struct { /* MapNode: also a Platform, with plt_flags */
            int : 32;
            int mnd_destTv;
        };
        struct { /* MapPlayer */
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
            signed char mpl_turnStep;
        };
        struct { /* MapScenery */
            ushort msc_tvId;
            ushort msc_level;
            int msc_state;
            int msc_options;
            int msc_frameSpeed;
            int msc_frameClock;
        };
        struct { /* MapTv */
            int mtv_id;
            int mtv_level;
            int mtv_door;
            E_MAPTV mtv_flags;
            int mtv_pathLeft;
            int mtv_pathRight;
            int mtv_pathUp;
            int mtv_pathDown;
        };
        struct { /* MapTvPicture */
            int mtp_bBig;
            ushort mtp_tvId;
            ushort mtp_level;
            ushort mtp_firstFrame;
            short mtp_lastFrame;
            int mtp_frameClock;
            ushort mtp_frameSpeed;
            ushort mtp_unused1;
            byte mtp_state;
            byte mtp_nextState : 4;
            byte mtp_unused2 : 4;
            ushort mtp_unused3;
            ushort mtp_world;
            byte mtp_unused4;
            signed char mtp_blinkStep;
            int mtp_burstTime;
        };
        struct { /* MenuItem */
            int mi_id;
            int : 32;
            int mi_idAbove;
            int mi_idBelow;
            int mi_linkedId;
            E_MIKIND mi_kind;
            int mi_value;
            E_MIF mi_flags;
        };
        struct { /* MnuZoom */
            int mz_mode;
            int mz_width;
            int mz_height;
            int mz_frame;
            int mz_bLastPart;
        };
        struct { /* Morphina */
            int mor_part;
            int mor_order;
            int mor_orderArg;
            int mor_answer;
            int : 32;
            int mor_screenX;
            int mor_smokeTicks;
            int mor_remoteKind;
        };
        struct { /* MsgBox */
            int : 32;
            uint mb_margins;
            uint mb_state;
            int mb_width;
            int mb_height;
            int mb_growW;
            int mb_growH;
            uint mb_fullSize;
        };
        struct { /* OptionsScreen */
            int : 32;
            int : 32;
            int opt_idAbove;
            int opt_idBelow;
            int opt_selectedId;
            E_MIKIND opt_selectedKind;
            int opt_gexAnim;
        };
        struct { /* ParallaxObject */
            int pob_part;
            int pob_layer;
        };
        struct { /* Particle */
            int prt_ticksPerFrame;
            int prt_frameTicks;
            int prt_spin;
            int prt_spinAccl;
            int prt_xScaleVel;
            int prt_xScaleAccl;
            int prt_yScaleVel;
            int prt_yScaleAccl;
        };
        struct { /* PerspBlock */
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int pbk_platFlags;
        };
        struct { /* Platform */
            int plt_frameSpeed;
            int plt_speed;
            int plt_accl;
            int : 32;
            int : 32;
            int plt_fraction;
            int plt_maxSpeed;
            E_PLAT plt_flags;
        };
        struct { /* PortalDoor */
            int : 32;
            int pdo_spinFlag;
            int : 32;
            int : 32;
            int pdo_bArrived;
            int : 32;
            int : 32;
            int pdo_doorId;
        };
        struct { /* PowerUp */
            E_POWERUP pup_kind;
            int pup_frameClock;
            int pup_shellStep;
            int : 32;
            int pup_spinAngle;
            int pup_screenX;
            int pup_screenY;
            int pup_moveFlags;
        };
        struct { /* Rain */
            int rai_density;
        };
        struct { /* RedPulse */
            int : 32;
            int rpl_bOnScreen;
        };
        struct { /* Remote */
            int rem_level;
            int rem_kind;
            int rem_style;
            int rem_nextLevel;
            int rem_animTimer;
            int rem_dropState;
            int rem_takenTimer;
        };
        struct { /* RemoteBar */
            int rba_y;
            int rba_firstSlot;
            int rba_selected;
            int rba_targetY;
            int rba_firedLevel;
            int : 32;
            int rba_laserTicks;
            int rba_nRemotes;
        };
        struct { /* RezBoss */
            E_REZPART rez_part;
            int rez_order;
            int rez_depth;
            int : 32;
            int rez_orderValue;
        };
        struct { /* RezMonitor */
            int rmo_bStill;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int rmo_hoverStep;
            int rmo_hoverTicks;
        };
        struct { /* RezTurret */
            E_REZPART rtu_part;
            int rtu_side;
            int rtu_coverTicks;
            int : 32;
            int : 32;
            int rtu_hoverStep;
            int rtu_hoverTicks;
        };
        struct { /* RezTv */
            E_REZPART rtv_part;
            int : 32;
            int : 32;
            int : 32;
            int rtv_bExplode;
            int rtv_spin;
        };
        struct { /* SandGrain */
            int : 32;
            int sgr_frameTicks;
        };
        struct { /* Scenery */
            int scn_frameSpeed;
            int scn_frameClock;
        };
        struct { /* ScorePopup */
            int spo_score;
            int spo_halfWidth;
            int spo_colourStep;
            int spo_ticks;
        };
        struct { /* SharedDataObj */
            int sdo_kind;
            int sdo_index;
        };
        struct { /* ShockedObj */
            int shk_bInvert;
            int shk_blinkTicks;
            int shk_ticksLeft;
            int : 32;
            int shk_sparkX;
            int shk_sparkY;
        };
        struct { /* SineMover */
            int smv_phases;
            int smv_centreY;
            int smv_centreX;
            int smv_speedY;
            int smv_speedX;
            int smv_rangeY;
            int smv_rangeX;
            int smv_sineFlags;
        };
        struct { /* SkullWheel */
            int whl_role;
        };
        struct { /* StaticPanel */
            int sp_bFirstDraw;
            int sp_scroll;
            int : 32;
            int sp_moveY;
        };
        struct { /* SuctionTube */
            int : 32;
            int stu_flags;
            int stu_direction;
        };
        struct { /* SunSnake */
            int : 32;
            int snk_part;
            int snk_stage;
            int : 32;
            int : 32;
            int snk_role;
        };
        struct { /* Tally */
            int tal_step;
            int tal_points;
            int tal_delay;
            int tal_count;
            int tal_unused4;
            int tal_remoteFrame;
            int tal_unused6;
        };
        struct { /* TitleScreen */
            int : 32;
            int tit_logoY;
            int tit_gexY;
            int : 32;
            int tit_gexX;
            int : 32;
            int tit_selectedId;
            int tit_startTime;
        };
        struct { /* TurtleNeck */
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int : 32;
            int tnk_index;
        };
        struct { /* VideoTape */
            int vtp_ticksLeft;
        };
        struct { /* VoiceControl */
            int vct_addSituation;
            int vct_forceSituation;
            int vct_bClearPool;
            int vct_bEndForced;
        };
    };
    union {
        int gob_flashTime;
        uint mb_fontNumber; /* MsgBox */
        int prt_ticksLeft; /* Particle */
        int rba_flyLevel; /* RemoteBar */
    };
    uint gob_pixc;
    void *gob_plut;
    int gob_angle;
    int gob_xScale;
    int gob_yScale;
    int gob_removeDist;
    int gob_xold;
    int gob_yold;
    union {
        int gob_oldContourDist;
        int rba_flyY; /* RemoteBar */
    };
    E_OB2 gob_flags2;
    union {
        int gob_leftEdge;
        int rba_flyTicks; /* RemoteBar */
    };
    int gob_rightEdge;
    int gob_topEdge;
    int gob_bottomEdge;
    int gob_oldGroup;
    int gob_oldIndex;
    E_OB gob_oldFlags;
    union {
        int gob_sWork0;
        int rba_slotX; /* RemoteBar */
    };
    union {
        int gob_sWork1;
        int rba_flyScale; /* RemoteBar */
    };
    union {
        int gob_sWork2;
        int rba_flyXStep; /* RemoteBar */
    };
    union {
        int gob_sWork3;
        E_OB frz_flags; /* FrozenObj */
        int rba_flyYStep; /* RemoteBar */
    };
    GXObject *gob_platform;
    int gob_platHitType;
    ushort gob_workPLUT[PLUT_HEADER + 32]; /* recoloured palette, see GOB_StartWorkPlut */
    GXObject *gob_parent;
    GXObject *gob_child;
    GXObject *gob_sibling;
    uint gob_ClidPriority;
    ObjectPairFunc *gob_pCheckClidFunc;
    GXHitArea *gob_phaClid;
    GXHitArea *gob_phaClidWith;
    GXObject *gob_pgobClidWith;
    uint gob_ClidWithPri;
    CollideObject *gob_pclo;
    int gob_checkXpos;
    int gob_checkYpos;
    ObjectIntro *gob_poin;
    ObjectIntroTracker *gob_poit;
    GXObjectEvent gob_events[12];
    int gob_lastShown;
    int gob_last_x;
    int gob_last_y;
    /* Addresses that only some kinds of objects have */
    union {
        char *mb_text; /* text of the box (start value 12) */
        char *mi_text; /* text of the menu item (start value 13) */
        char *opt_title; /* start value 13 */
    };
    ObjPath *plt_path; /* steps of the path (start value 15) */
    PathPoint *plt_pos; /* next step */
    GXLoadObject *mb_picture;
    GXObject *pbk_back;
    GXObject *pbk_front;
    GXObject *ibl_pFrozen;
    Parallax **pob_list;
    GXObject *rba_targetTv;
    ObjectFunc *frz_doitFunc; /* functions of the object before it was frozen or taken into the mouth */
    ObjectFunc *frz_drawFunc;
    ObjectClidFunc *frz_clidFunc;
};

/* Kinds of objects. They only tell which names of the union are meant */
typedef GXObject AutoscrollTrigger;
typedef GXObject BonusClock;
typedef GXObject Breath;
typedef GXObject Bubble;
typedef GXObject BumperFlash;
typedef GXObject BurningObj;
typedef GXObject CamStop;
typedef GXObject CameraDoor;
typedef GXObject CameraFlash;
typedef GXObject CyanSkull;
typedef GXObject FrozenObj;
/* Gex. gob_state and gob_newState are a PlayerState: apfnPlayerStateDoit[gob_state] runs each tick, PlayerDoit2 calls the
   begin function of gob_newState (-1 = no change). The meaning of the work fields depends on the state:
   gob_work0  nearly always the frame clock of the state (16.16 or whole frames); jumps: ticks the start speed is still held
   gob_work1  jumps: y speed that is held; walk, run: distance to the next frame; falling: ticks until the scream; skid: direction
   gob_work2  tongue states: number of breath shots or spits fired; jumps: ticks the start speed is held without the button
   gob_work3  spins: tail pressed again; tongue, swallow, tail: 1 = started from a run; wall jump: y is moved first
   gob_work4  saved x position or x speed; standing: ticks until an idle animation
   gob_work5  saved y position or y speed */
typedef GXObject GXPlayer;
typedef GXObject GoldenFly;
typedef GXObject IceBlock;
typedef GXObject IntroDistance;
typedef GXObject Lightning;
typedef GXObject MapNode;
typedef GXObject MapPlayer;
typedef GXObject MapScenery;
typedef GXObject MapTv;
typedef GXObject MapTvPicture;
typedef GXObject MenuItem;
typedef GXObject MnuZoom;
typedef GXObject Morphina;
typedef GXObject MsgBox;
typedef GXObject OptionsScreen;
typedef GXObject ParallaxObject;
typedef GXObject Particle;
typedef GXObject PerspBlock;
typedef GXObject Platform;
typedef GXObject PortalDoor;
typedef GXObject PowerUp;
typedef GXObject Rain;
typedef GXObject RedPulse;
typedef GXObject Remote;
typedef GXObject RemoteBar;
typedef GXObject RezBoss;
typedef GXObject RezMonitor;
typedef GXObject RezTurret;
typedef GXObject RezTv;
typedef GXObject SandGrain;
typedef GXObject Scenery;
typedef GXObject ScorePopup;
typedef GXObject SharedDataObj;
typedef GXObject ShockedObj;
typedef GXObject SineMover;
typedef GXObject SkullWheel;
typedef GXObject StaticPanel;
typedef GXObject SuctionTube;
typedef GXObject SunSnake;
typedef GXObject Tally;
typedef GXObject TitleScreen;
typedef GXObject TurtleNeck;
typedef GXObject VideoTape;
typedef GXObject VoiceControl;

struct GXObjectData {
    ObjectInitFunc *gdat_initFunc;
    ObjectFunc *gdat_doitFunc;
    ObjectFunc *gdat_drawFunc;
    ObjectClidFunc *gdat_clidFunc;
    uint gdat_points;
    E_OB gdat_flags;
};

struct HsvShift {
    int hsv_hue;
    int hsv_saturation;
    int hsv_value;
};

struct IcePiece {
    int x;
    int y;
    int xVel;
    int yVel;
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

/* Animated block: its blocks take turns */
struct M1BlockAnim {
    M1Block *ban_blocks;
    int ban_nBlocks;
    int ban_blockID;
    int ban_index;
    int ban_timer;
    int ban_speed;
};

typedef uchar M1Contour[TILE_PIXELS];

struct M1Level {
    CDIO_Directory *lvl_dir;
    LevelPart *lvl_part;
    RM_Map *lvl_map;
    M1Contour **lvl_contours; /* from 1 */
    int lvl_nContours;
    M1Block **lvl_blocks; /* groups of 32 */
    int lvl_nBlockGroups;
    M1BlockAnim *lvl_blockAnims;
    int lvl_nBlockAnims;
    M1Tile *lvl_tiles;
};

struct M1Tile {
    CD_UIMAGE *mt_image;
    ushort *mt_plut;
    uint mt_pixc;
};

struct M1TileAnim {
    M1Tile *tan_tiles;
    int tan_nTiles;
    int tan_tileID;
    int tan_index;
    int tan_timer;
    int tan_speed;
};

/* The animated tiles of a tileset */
struct M1TileAnims {
    int tas_nAnims;
    M1TileAnim *tas_anims;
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
    signed char pp_dx;
    signed char pp_dy;
};

/* Path of a platform: small steps, with PATH_END in front of the first and behind the last one */
struct ObjPath {
    PathPoint *pth_points; /* the first step */
    PathPoint *pth_lastPoint;
};

/* An object of the map. For the packed fields see OIN_* */
struct ObjectIntro {
    uint oin_InitPos;
    uint oin_IndexByYNType;
    uint oin_FlagsNLoadID;
    StartValue *oin_pWired;
};
/* All objects of a map or of one part of it, in x order */
struct ObjectIntroList {
    int oil_nIntros;
    ObjectIntro *oil_intros;
};

typedef void ObjectIntroFunc(ObjectIntro *intro, ObjectIntroTracker *oit);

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

/* PSY-Q POLY_FT4, code 0x2c (|2 semi): textured quad, 10 words; used for flipped, scaled and rotated images */
struct POLY_FT4 {
    P_TAG tag;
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

/* Drawing lists for the tiles, behind and in front of the objects. They are put into the lists of the frame when their turn
   comes. A and B as in DRAW_LinkPrims */
struct TileCelList {
    P_TAG tcl_headA; /* only its link is used */
    P_TAG *tcl_tailA;
    P_TAG tcl_headB;
    P_TAG *tcl_tailB;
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
    GXLoadObject *gdo_objectLoadData;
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
    ParaObject **prs_objects;  /* list of objects (prs_firstImageNdx..prs_lastImageNdx), drawn left to right */
};

struct Parallax {
    uint par_flags;
    int par_height;
    int par_oldXPos;
    int par_oldYPos;
    uint par_yPos;
    int par_ySpeed;
    ParaStrip **par_strips;  /* NULL-terminated list of strips */
};

/* Loaded parallax part, shared by the objects that use it */
struct ParallaxSlot {
    LevelPart *pls_levelPart; /* NULL = free */
    Parallax **pls_list; /* NULL = end of the list */
    int pls_part; /* part of the level file */
};

typedef void PlatFunc(GXObject *plat);

typedef void PlayerFunc(GXPlayer *player);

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
    int rmp_width;
    int rmp_height;
    int rmp_screensAcross;
    int rmp_screensDown;
    int rmp_flags;
    GXObjecTableEntry *rmp_objects; /* graphics and start values, the number of an object counts from 1 */
    int rmp_nObjects;
    ObjectIntroList *rmp_introLists;
    int rmp_nIntroLists;
    RM_Screen **rmp_screens;
};

struct RM_SRow {
    ushort rmr_plots[8];
};

/* 8 x 8 tiles of the map: numbers of the blocks */
struct RM_Screen {
    RM_SRow rms_Rows[SCREEN_TILES];
};

typedef int ReadAxisFunc(int nPad, int axis);

typedef uint ReadBitsFunc(int nPad);

/* PSY-Q SPRT, code 0x64 (|2 semi-transparent): textured rectangle, 5 words */
struct SPRT {
    P_TAG tag;
    short x0;
    short y0;
    uchar u0;
    uchar v0;
    ushort clut;
    short w;
    short h;
};

typedef int ScriptEventTest(GXObject *obj);

typedef byte *ScriptFunc(byte *script, GXObject *obj);

struct SideJumpDef {
    uint dirFlags;
    int turn;
    int bYFirst;
};

typedef void SprtFunc(SPRT *prim);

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
    P_TAG tag;
    short x0;
    short y0;
    short w;
    short h;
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

struct TubeMove {
    int xVel;
    int yVel;
    int xScale;
    int yScale;
    int angle;
};

typedef void VoidFunc(void);

/* queued LoadImage: copied into VRAM by GFX_RenderFrame before drawing */
struct VramUpload {
    VramUpload *vu_next;
    RectT vu_rect;
    const void *vu_src;
};

struct XYPair {
    int xy_x;
    int xy_y;
};


#endif
