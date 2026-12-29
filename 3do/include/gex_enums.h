#ifndef GEX_ENUMS_H
#define GEX_ENUMS_H

typedef enum E_APPSTATE {
    APP_LOGO_VIDEO = 0,
    APP_INTRO_VIDEO = 1,
    APP_GAME = 2,
    APP_PREVIEW_VIDEO = 3,
    APP_QUIT = 4,
    APP_END_VIDEO = 5,
    APP_END_SEQUENCE = 6,
    APP_SHOOTER = 7, /* Hidden game, the program gxsupprt: shooter.c */
    APP_BREAKOUT = 8 /* Hidden game, the program gxextra: breakout.c */
} E_APPSTATE;

typedef enum E_CAMMODE {
    CAM_GROUND = 0,
    CAM_DUCK = 1,
    CAM_SIDE_CRAWL = 2,
    CAM_FACE_CRAWL = 3,
    CAM_AIR = 4,
    CAM_TUBE = 5
} E_CAMMODE;

typedef enum E_ColorMode { ColorMode_Palette8 = 8, ColorMode_RGB555 = 1365, ColorMode_RGB565 = 1381 } E_ColorMode;

/* eExitTransition */
typedef enum E_EXITTRANS { ET_TV_STATIC = 0, ET_FADE = 1, ET_NONE = 3 } E_EXITTRANS;

/* iGameMode */
typedef enum E_GAMEMODE {
    GM_END = -1,
    GM_LEVEL_SELECT = 0,
    GM_PLAY_LEVEL = 1,
    GM_LOAD_SCENE = 2,
    GM_CHANGE_LEVEL = 3,
    GM_SEQUENCE = 4,
    GM_TALLY = 5
} E_GAMEMODE;

typedef enum E_KFBossState {
    KFBossState_Init = 0,
    KFBossState_ExtendNeck = 1,
    KFBossState_RetractNeck = 2,
    KFBossState_Wait = 3,
    KFBossState_Cleanup = 4
} E_KFBossState;

typedef enum E_LEVEL {
    LV_NONE = -1,
    LV_GRAVE1 = 0,
    LV_GRAVE2 = 1,
    LV_GRAVE3 = 2,
    LV_GRAVE4 = 3,
    LV_GRAVE5 = 4,
    LV_GRAVE6 = 5,
    LV_GRAVE7_BOSS = 6,
    LV_CARTOON1 = 7,
    LV_CARTOON2 = 8,
    LV_CARTOON3 = 9,
    LV_CARTOON4 = 10,
    LV_CARTOON5 = 11,
    LV_CARTOON6 = 12,
    LV_CARTOON7_BOSS = 13,
    LV_JUNGLE1 = 14,
    LV_JUNGLE2 = 15,
    LV_JUNGLE3 = 16,
    LV_JUNGLE4 = 17,
    LV_JUNGLE5 = 18,
    LV_JUNGLE6 = 19,
    LV_JUNGLE7_BOSS = 20,
    LV_REZ1 = 21,
    LV_REZ2 = 22,
    LV_REZ3 = 23,
    LV_REZ4 = 24,
    LV_REZ5 = 25,
    LV_REZ6 = 26,
    LV_REZ7_BOSS = 27,
    LV_SCIFI1 = 28,
    LV_SCIFI2 = 29,
    LV_SCIFI3 = 30,
    LV_SCIFI4 = 31,
    LV_SCIFI5 = 32,
    LV_SCIFI6 = 33,
    LV_SCIFI7 = 34,
    LV_KUNGFU1 = 35,
    LV_KUNGFU2 = 36,
    LV_KUNGFU3 = 37,
    LV_KUNGFU4 = 38,
    LV_KUNGFU5 = 39,
    LV_KUNGFU6 = 40,
    LV_KUNGFU7_BOSS = 41,
    LV_SECRET1 = 42,
    LV_SECRET2 = 43,
    LV_SECRET3 = 44,
    LV_SECRET4 = 45,
    LV_SECRET5 = 46,
    LV_SECRET6 = 47, /* The hidden Breakout game, see breakout.c */
    LV_SECRET7 = 48,
    LV_MAP_GRAVE = 49,
    LV_MAP_CARTOON = 50,
    LV_MAP_JUNGLE = 51,
    LV_MAP_REZ = 52,
    LV_MAP_SCIFI = 53,
    LV_MAP_KUNGFU = 54,
    LV_MAP_DOME = 55,
    LV_BONUS_JUNGLE = 56,
    LV_BONUS_GRAVE = 57,
    LV_BONUS_REZ = 58,
    LV_BONUS_KUNGFU = 59,
    LV_BONUS_CARTOON = 60,
    LV_BONUS_6 = 61, /* The hidden space shooter, see shooter.c */
    LV_BONUS_7 = 62,
    LV_TITLE = 63,
    LV_WIN_SCREEN = 64,
    LV_OPTIONS_SCREEN = 65,
    LV_GAME_OVER = 66,
    LV_SAVE_SCREEN = 67,
    LV_TALLY = 68,
    LV_CREDITS = 69,
    LV_SCREEN_70 = 70,
    LV_SCREEN_71 = 71,
    LV_SCREEN_72 = 72,
    LV_SCREEN_73 = 73,
    LV_SCREEN_74 = 74,
    LV_SCREEN_75 = 75,
    LV_SCREEN_76 = 76,
    LV_SCREEN_77 = 77,
    LV_SCREEN_78 = 78,
    LV_SCREEN_79 = 79,
    LV_SCREEN_80 = 80,
    LV_SCREEN_81 = 81,
    LV_SCREEN_82 = 82,
    LV_SCREEN_83 = 83,
    LV_SCREEN_84 = 84,
    LV_SCREEN_85 = 85,
    LV_SCREEN_86 = 86,
    LV_SCREEN_87 = 87,
    LV_SCREEN_88 = 88,
    LV_SCREEN_89 = 89,
    LV_SCREEN_90 = 90,
    LV_SCREEN_91 = 91,
    LV_SCREEN_92 = 92,
    LV_SCREEN_93 = 93,
    LV_SCREEN_94 = 94,
    LV_SCREEN_95 = 95,
    LV_SCREEN_96 = 96,
    LV_SCREEN_97 = 97,
    LV_SCREEN_98 = 98,
    LV_SCREEN_99 = 99,
    LV_SCREEN_100 = 100,
    LV_SCREEN_101 = 101,
    LV_SCREEN_102 = 102,
    LV_SCREEN_103 = 103,
    LV_SCREEN_104 = 104,
    LV_SCREEN_105 = 105,
    LV_SCREEN_106 = 106,
    LV_SCREEN_107 = 107,
    LV_SCREEN_108 = 108,
    LV_SCREEN_109 = 109,
    LV_SCREEN_110 = 110,
    LV_SCREEN_111 = 111,
    LV_SCREEN_112 = 112,
    LV_SCREEN_113 = 113,
    LV_SCREEN_114 = 114,
    LV_SCREEN_115 = 115,
    LV_SCREEN_116 = 116,
    LV_SCREEN_117 = 117,
    LV_SCREEN_118 = 118,
    LV_SCREEN_119 = 119,
    LV_SCREEN_120 = 120,
    LV_SCREEN_121 = 121,
    LV_SCREEN_122 = 122,
    LV_SCREEN_123 = 123,
    LV_SCREEN_124 = 124,
    LV_SCREEN_125 = 125,
    LV_SCREEN_126 = 126,
    LV_SCREEN_127 = 127,
    LV_SCREEN_128 = 128,
    LV_SCREEN_129 = 129,
    LV_SCREEN_130 = 130,
    LV_SCREEN_131 = 131,
    LV_SCREEN_132 = 132,
    LV_SCREEN_133 = 133,
    LV_SCREEN_134 = 134,
    LV_SCREEN_135 = 135,
    LV_SCIFI_SL67 = 136,
    LV_SCIFI_SL68 = 137,
    LV_SCIFI_SL69 = 138,
    LV_SCREEN_139 = 139,
    LV_SCIFI_SL71 = 140, /* Unfinished boss with a shrink ray */
    LV_SCREEN_141 = 141,
    LV_SCREEN_142 = 142,
    LV_SCREEN_143 = 143,
    LV_SCREEN_144 = 144,
    /* iCurrentLevel: load the level again although it is the same */
    LV_FORCE_RELOAD = 1000
} E_LEVEL;
#define NUM_LEVELS 144

/* aLevelInfo[level].flags & LVF_WORLD_MASK */
typedef enum E_WORLD {
    WORLD_NONE = 0,
    WORLD_GRAVE = 1,
    WORLD_CARTOON = 2,
    WORLD_JUNGLE = 3,
    WORLD_REZ = 4,
    WORLD_SCIFI = 5,
    WORLD_KUNGFU = 6,
    WORLD_DOME = 7
} E_WORLD;
#define LEVEL_WORLD(level) (aLevelInfo[level].flags & LVF_WORLD_MASK)
#define LVF_WORLD(world) ((int)(world))
/* The map level of a world */
#define WORLD_MAP(world) ((world) - WORLD_GRAVE + LV_MAP_GRAVE)

/* How Gex leaves the level: iExitRequest, iExitType, iScriptExitType. 2 and 3 do the same as 0 */
typedef enum E_EXIT {
    EXIT_NONE = -1,
    EXIT_PORTAL = 0,
    EXIT_TO_MAP_AT_ONCE = 1,
    EXIT_PORTAL_2 = 2,
    EXIT_PORTAL_3 = 3,
    /* Portal to the map, first the tally screen */
    EXIT_LEVEL_FINISHED = 4
} E_EXIT;

enum E_MAPTV_values {
    /* Lowest byte: jump = warp to the TV mtv_door of the same map */
    MTV_WARP = 1,
    MTV_WARP_MASK = 0xff,
    MTV_CORNER = 0x100,
    MTV_ONLY_WHEN_OPEN = 0x200,
    MTV_HIDDEN = 0x400,
    MTV_SLOW_JUMP = 0x10000000,
    MTV_REZ_DOME = 0x20000000,
    MTV_NO_PICTURE = 0x40000000,
};
typedef unsigned int E_MAPTV; /* flags use bit 31: must be unsigned */
/* The highest bit does not fit into an enum of C */
#define MTV_MARKED 0x80000000u

typedef enum E_MBF { MBF_READY = 1, MBF_WAIT_FOR_KEY = 2, MBF_FREEZE_SCENE = 4, MBF_REMOVE_WHEN_CLOSED = 8 } E_MBF;

typedef enum E_MIF {
    MIF_HIDDEN = 0x1,
    MIF_FADE_IN = 0x2,
    MIF_COLOUR_SPEED2 = 0x4,
    MIF_COLOUR_SPEED3 = 0x8,
    MIF_SCALE_MASK = 0xff00,
    MIF_FADE_STEP_MASK = 0xf00000,
    MIF_NOT_AFTER_BOSS = 0x40000000
} E_MIF;
/* The highest bit does not fit into an enum of C */
#define MIF_ONLY_AFTER_BOSS 0x80000000u

typedef enum E_MIKIND {
    MIK_TEXT = 0,
    MIK_ON_OFF = 1,
    MIK_MUSIC_TEST = 2,
    MIK_BUTTON = 3,
    MIK_PICTURE = 4,
    MIK_FIND_BUTTON = 5, /* goes to the action that has the pressed button */
    MIK_LARGE_TEXT = 6
} E_MIKIND;

enum E_OB_values {
    OB_LAYER_MASK = 0xf,
    OB_CLDPRIO_MASK = 0xf0,
    OB_CLD_PLAYER = 0x200,
    OB_CLD_PLATFORM = 0x300,
    OB_CLD_HAZARD = 0x400,
    OB_CLD_BREATH = 0x500,
    OB_CLD_TOUCH6 = 0x600,
    OB_CLD_PICKUP = 0x800,
    OB_CLD_TOUCH9 = 0x900,
    OB_CLD_OBJECT = 0xa00,
    OB_CLD_OBJECT_PLAT = 0xb00,
    OB_CLDTYPE_MASK = 0xf00,
    OB_IS_MAPOBJECT = 0x2000,
    OB_ALLOWXCHANGE = 0x4000,
    OB_ALLOWYCHANGE = 0x8000,
    OB_TILECLD_X = 0x10000,
    OB_TILECLD_Y = 0x20000,
    OB_NO_RESPAWN = 0x80000,
    OB_REMOVED = 0x100000,
    OB_EDIBLE = 0x200000,
    OB_BREATH_KILLS = 0x400000,
    OB_INIT_ON_REMOVE = 0x800000,
    OB_EVENT_HITLEFT = 0x1000000,
    OB_EVENT_HITRIGHT = 0x2000000,
    OB_EVENT_TOPWALL = 0x3000000,
    OB_EVENT_HITGROUND = 0x4000000,
    OB_EVENT_LEDGELEFT = 0x5000000,
    OB_EVENT_LEDGERIGHT = 0x6000000,
    OB_EVENT_HIT45DOWN = 0x9000000,
    OB_EVENT_HIT45UP = 0xa000000,
    OB_EVENT_45LEFT = 0xd000000,
    OB_EVENT_45RIGHT = 0xe000000,
    OB_EVENT_HITCEILING = 0x1f000000,
    OB_EVENTMASK = 0x1f000000,
    OB_EVENT_PCALL = 0x20000000,
    OB_FLIPY = 0x40000000,
};
typedef unsigned int E_OB; /* flags use bit 31: must be unsigned */
/* The highest bit does not fit into an enum of C */
#define OB_FLIPX 0x80000000u

/* Collision type as a number, as the CLD functions want it: CLD_TYPE(OB_CLD_PLAYER) = 2 */
#define CLD_TYPE(flags) (((flags) & OB_CLDTYPE_MASK) >> 8)
/* And back: number to flags */
#define OB_CLDTYPE(type) ((type) << 8)
#define CLD_TYPE_OFF 0
#define NUM_CLD_TYPES 12
#define MAX_COLLIDE_OBJECTS 100 /* for a whole level */
/* Collision priority as a number */
#define CLD_PRIORITY(flags) (((flags) & OB_CLDPRIO_MASK) >> 4)
#define OB_CLDPRIO(priority) ((priority) << 4)
/* Layer: 0 = at the back */
#define OB_LAYER(layer) (layer)

typedef enum E_OB2 {
    OB2_HARMLESS = 0x4,
    OB2_EVENT_SPIT = 0x8,
    OB2_REZ_KEEP = 0x10,
    OB2_EVENT_ENDPATH = 0x20,
    OB2_SCALED_DRAW = 0x40,
    OB2_FOOT_HOTSPOT = 0x80,
    OB2_IN_WATER = 0x100,
    OB2_WAS_IN_WATER = 0x200,
    OB2_NO_GROUND_TEST = 0x400,
    OB2_EVENT_HITCONTOUR = 0x800,
    OB2_EVENT_CONTOURGONE = 0x1000,
    OB2_NO_SNAP = 0x2000,
    OB2_CONVEYOR = 0x4000,
    OB2_EVENT_FLAMED = 0x8000,
    OB2_NOT_BURNED = 0x10000,
    OB2_KEEP_BURNED = 0x20000,
    OB2_REZZIFY = 0x40000,
    OB2_NO_DRAW = 0x80000,
    OB2_SCRIPT_IN_DRAW = 0x100000,
    OB2_PULSE_RED = 0x200000,
    OB2_SCALED_PROBES = 0x400000,
    OB2_EVENT_WALLBREAK = 0x800000
} E_OB2;

typedef enum E_OBJTYPE {
    OBT_SCENERY = 0,
    OBT_PLAYER = 1,
    OBT_POWERUP = 2,
    OBT_PLATFORM = 3,
    OBT_PARALLAX = 4,
    OBT_PARALLAX_2 = 5,
    OBT_FREDDY = 6,
    OBT_FRANKIE = 7,
    OBT_KILLER_TOMATO = 8,
    /* 9 to 11 belong to the hidden Breakout game of the 3DO version */
    OBT_BREAKOUT_TEXT = 9,
    OBT_BREAKOUT_SHOTS = 10,
    OBT_BREAKOUT_SCORE = 11,
    OBT_BEN_TORCHED = 12,
    OBT_BALL_TURRET = 16,
    OBT_BUBBLEBRAIN = 17,
    OBT_ALIEN_ARMY = 19,
    OBT_BLOWGUN_NATIVE = 21,
    OBT_HEAD_HUNTER = 23,
    OBT_INDIANA_GECKO = 24,
    OBT_WIDOWMAKER = 27,
    OBT_COCO_KONG = 28,
    OBT_LOCOZUNA = 29,
    OBT_RAY_DAN = 30,
    OBT_NINJA = 32,
    OBT_SAMURAI_GECKO = 33,
    OBT_ELECTRIC_EEL = 34,
    OBT_ONE_EYE_WILLIE = 35,
    OBT_BIG_EYE_GUY = 36,
    OBT_LEAST_FAVORITE_MARTIAN = 37,
    OBT_FRUM = 38,
    OBT_FRUM_ROLL = 39,
    OBT_CHIPPY = 40,
    OBT_SUPER_GECKO = 41,
    OBT_REZ_BLOB = 42,
    OBT_BLOB_CRAWLER = 43,
    OBT_REZ_KNIGHT = 44,
    OBT_BLOWFISH_BLOB = 46,
    OBT_REZ_BUBBLE = 47,
    OBT_HELICOPTER_ORB = 49,
    OBT_TREAD_TV = 51,
    OBT_SPRING_TV = 52,
    OBT_HELITELLY = 53,
    OBT_ROCKET_TV = 54,
    OBT_SHOOT_TV = 55,
    OBT_PU_EXTRA_LIFE = 57,
    OBT_PU_INVINCIBILITY = 58,
    OBT_PU_SPEED = 59,
    OBT_PU_DRAGONFLY = 60,
    OBT_PU_ICE_BREATH = 61,
    OBT_PU_FIRE_BREATH = 62,
    OBT_PU_ELECTRIC_BREATH = 63,
    OBT_PU_EXTRA_PAW = 64,
    OBT_PU_SUPER_JUMP = 65,
    OBT_PU_FULL_HEALTH = 66,
    OBT_TV_BOMB = 81,
    OBT_PLATFORM_SCRIPTED = 89,
    OBT_HAZARD_SCRIPTED = 90,
    OBT_TITLE_LOGO = 91,
    OBT_PARTICLE = 92,
    OBT_FIRE_BREATH = 93,
    OBT_ELECTRIC_BREATH = 94,
    OBT_ICE_BREATH = 95,
    OBT_PINE_TREE = 96,
    OBT_FIREWORKS_CRATE = 97,
    OBT_DRAGON_FIRE_TRAP = 98,
    OBT_FLYING_SWORD = 100,
    OBT_FIRECRACKERS = 101,
    OBT_DAGGER = 108,
    OBT_MENU_TV_ROOM = 109,
    OBT_SAVE_SCREEN_ITEM = 110,
    OBT_EXIT_TV = 112,
    OBT_REMOTE = 114,
    OBT_PORTAL_DOOR = 115,
    OBT_CAMERA_SWITCH = 116,
    OBT_VIDEO_TAPE = 117,
    OBT_BASKET = 119,
    OBT_PLATFORM_PATH = 120,
    OBT_HAZARD_PATH = 121,
    OBT_SAVE_SCREEN_PANEL = 122,
    OBT_MENU_FONT = 123,
    OBT_FALLING_ANVIL = 124,
    OBT_CRUMBLING_LEDGE = 127,
    OBT_CRUMBLING_CARROT = 128,
    OBT_CARTOON_DOOR = 129,
    OBT_BOXING_GLOVE = 133,
    OBT_PIANO = 135,
    OBT_COMIC_WORDS = 138,
    OBT_RIDABLE_ROCKET = 139,
    OBT_SAFE = 140,
    OBT_HANGING_STAR = 143,
    OBT_WRECKING_BALL = 145,
    OBT_DYNAMITE_PLATFORM = 146,
    OBT_SPRINGY_COFFIN = 148,
    OBT_GUILLOTINE = 151,
    OBT_SPINNING_SKULL = 152,
    OBT_DARK_SKULL = 154,
    OBT_SKULL_STUMP = 155,
    OBT_SPRINGY_DRUM = 157,
    OBT_BIG_BOULDER = 159,
    OBT_SMALL_BOULDER = 164,
    OBT_CRUMBLING_GOLD = 165,
    OBT_SPIKE_WALL = 166,
    OBT_SPIKED_BALL = 167,
    OBT_SPINDLE_LOG = 168,
    OBT_SKULL_DART_TRAP = 169,
    OBT_HELICOPTER_CUP = 182,
    OBT_BARRELS = 190,
    OBT_BARREL_GENERATOR = 192,
    OBT_CAPSULE = 195,
    OBT_PLASMA_BALL = 197,
    OBT_LIGHT_BAR = 198,
    OBT_METAL_BEAM = 201,
    OBT_CONVEYOR_PANEL = 202,
    OBT_SATELLITE_DISH = 204,
    OBT_CAMERA_STOP = 206,
    OBT_SKULL_LOG = 208,
    OBT_LOG = 209,
    OBT_FART_CLOUD = 211,
    OBT_OPTIONS_SCREEN = 212,
    OBT_HUD = 214,
    OBT_SCORE_POPUP = 215,
    OBT_PLATFORM_SINE = 218,
    OBT_HAZARD_SINE = 219,
    OBT_MAP_TV = 220,
    OBT_MAP_NODE = 221,
    OBT_MUSIC_NOTE = 222,
    OBT_MAP_PLAYER = 223,
    OBT_MAP_CROW = 224,
    OBT_MAP_ZOMBIE_HAND = 226,
    OBT_TOXIC_TURTLE = 228,
    OBT_REZ_BOSS = 229,
    OBT_REZ_ARENA_PART = 230,
    OBT_REZ_ARENA_MONITOR = 231,
    OBT_REZ_ARENA_TV = 232,
    OBT_ZOOM_CAMERA = 233,
    OBT_REZ_ARENA_TURRET = 234,
    OBT_STONE_BUTTON = 235,
    OBT_WATER_SPLASH = 237,
    OBT_LITTLE_GULP = 238,
    OBT_AUTOSCROLL_TRIGGER = 239,
    OBT_MAP_PARROT = 241,
    OBT_MAP_CLOUD_1 = 242,
    OBT_MAP_CLOUD_2 = 243,
    OBT_MAP_TREETOP = 244,
    OBT_MAP_STONE = 245,
    OBT_MAP_GATE = 246,
    OBT_MAP_CLOUD_3 = 247,
    OBT_MAP_FISH = 248,
    OBT_MAP_POW = 249,
    OBT_MAP_ROCKET = 250,
    OBT_MAP_MOON = 251,
    OBT_MAP_STARS = 252,
    OBT_BOUNCY_SOFA = 254,
    OBT_MOON_PLATFORM = 255,
    OBT_TALLY_REMOTE = 256,
    OBT_CHECKPOINT_CAMERA = 257,
    OBT_MORPHINA = 258,
    OBT_SKULL_WHEEL = 259,
    OBT_CYAN_SKULL = 261,
    OBT_MAP_SCENERY = 262,
    OBT_MAP_SPARK = 263,
    OBT_MAP_SCREENS = 264,
    OBT_MAP_LIGHT_BEAM = 265,
    OBT_MAP_REZ_DOORS = 266,
    OBT_MAP_RADAR_HORN = 268,
    OBT_MAP_CONVEYOR = 269,
    OBT_MAP_TV_PICTURE = 270,
    OBT_SUCTION_TUBE = 271,
    OBT_LEAVES = 272,
    OBT_MAP_CITY = 273,
    OBT_DIGITIZED_MAN = 274,
    OBT_BRICK_WALL = 277,
    OBT_STATIC_PANEL = 278,
    OBT_MAP_DECO_279 = 279,
    OBT_MAP_RADAR = 280,
    OBT_MAP_BACKGROUND = 281,
    OBT_HOT_GARG_OIL = 283,
    OBT_BUMPER_FLASH = 284,
    OBT_ONE_EYE_WILLIE_PATH = 286,
    OBT_RAIN = 287,
    OBT_SCRIPT_ONLY = 292,
    OBT_WASTEWATER = 293,
    OBT_REZ_WALL_PANEL = 294,
    OBT_BARRED_WINDOW = 295,
    OBT_PORCUFISH = 296,
    OBT_OCTOPUS = 297,
    OBT_SHIP = 298,
    OBT_LOG_BRIDGE = 300,
    OBT_PLAYER_ATTACK_BOX = 302,
    OBT_PLAYER_ALT_BOX = 303,
    OBT_PU_HEALTH = 304,
    OBT_LIGHTNING = 305,
    OBT_FLAME = 306,
    OBT_RED_PULSE = 307,
    OBT_STATIC_CRACK = 309,
    OBT_GOLDEN_FLY = 311,
    OBT_REZ_DOME = 312,
    OBT_REZ_DOME_EXPLODING = 313,
    OBT_GLASS_PANEL = 314,
    OBT_SUN_SNAKE = 315,
    OBT_COCO_KONG_BOSS = 316,
    OBT_BOSS_BOULDER = 317,
    OBT_WASTEWATER_TAP = 319,
    OBT_WASTEWATER_POURING = 320,
    OBT_BONUS_CLOCK = 321,
    OBT_BONUS_CONTROLLER = 322,
    OBT_YELLOW_BARREL = 323,
    OBT_SILVER_FLY = 324,
    OBT_ELECTRIC_BARRIER = 327,
    OBT_LOADING_L020 = 328,
    OBT_LOADING_L008 = 331,
    OBT_LOADING_L009 = 332,
    OBT_LOADING_L010_L017 = 333,
    OBT_LOADING_L032 = 334,
    OBT_LOADING_L033 = 335,
    OBT_LOADING_L034 = 336,
    OBT_LOADING_L056 = 337,
    OBT_LOADING_L055 = 338,
    OBT_LOADING_L057 = 339,
    OBT_LOADING_L028 = 340,
    OBT_LOADING_L021 = 341,
    OBT_LOADING_L022 = 342,
    OBT_LOADING_L044 = 343,
    OBT_LOADING_L045 = 344,
    OBT_LOADING_L016 = 345,
    OBT_LOADING_L074 = 346,
    OBT_LOADING_L019 = 347,
    OBT_HINT_BOX = 352,
    OBT_LOADING_L101 = 353,
    OBT_GREEN_MARK_1 = 358,
    OBT_GREEN_MARK_2 = 359,
    OBT_GREEN_MARK_3 = 360,
    OBT_GREEN_MARK_4 = 361,
    OBT_GREEN_MARK_5 = 362,
    OBT_GREEN_MARK_6 = 363,
    OBT_GREEN_MARK_7 = 364,
    OBT_SOUND_CARTOON = 365,
    OBT_SOUND_REZ = 366,
    OBT_SOUND_JUNGLE = 367,
    OBT_BREATH_4 = 369,
    OBT_VOICE_CONTROL = 370,
    OBT_PERSP_BLOCK = 371,
    OBT_INTRO_DISTANCE = 372,
    OBT_CREDITS_FONT = 373,
    OBT_CREDITS_CONTROLLER = 374,
    OBT_PLACEHOLDER_376 = 376,
    OBT_PLACEHOLDER_386 = 386,
    OBT_FLATULATOR = 387,
    OBT_ROPE_ANVIL = 388,
    OBT_PORTAL_DOOR_2 = 389,
    OBT_LOADING_L136 = 390,
    OBT_LOADING_L140 = 391,
    OBT_LOADING_L143 = 392,
    OBT_LOADING_L146 = 393,
    OBT_LOADING_L158 = 394,
    OBT_LOADING_L161 = 395,
    OBT_LOADING_L164 = 396,
    OBT_LOADING_L107 = 397
} E_OBJTYPE;

typedef enum E_PARTICLE {
    PTF_SPIN = 0x1,
    PTF_XSCALE = 0x2,
    PTF_YSCALE = 0x4,
    PTF_ANIMATED = 0x10,
    PTF_REMOVE_AT_END = 0x20,
    PTF_40 = 0x40
} E_PARTICLE;

enum E_PLAT_values {
    PLAT_STOP_AT_END = 0x1,
    PLAT_FALL_AT_END = 0x2,
    PLAT_SWING = 0x4,
    PLAT_BACKWARDS = 0x8,
    PLAT_MOVE_WHEN_RIDDEN = 0x10,
    PLAT_SOLID = 0x80,
    PLAT_FACE = 0x100,
    PLAT_SLOPE_UP_R = 0x200,
    PLAT_SLOPE_UP_L = 0x400,
    PLAT_SLOPE_MASK = 0x600,
    PLAT_KEEP_MOVING = 0x800,
    PLAT_CLIMB = 0x1000,
    PLAT_SOLID_IF_WALKING = 0x2000,
    PLAT_PINGPONG = 0x4000,
    PLAT_SOLID_ON_FACE = 0x8000,
    PLAT_PUSH_ASIDE = 0x10000,
};
typedef unsigned int E_PLAT; /* flags use bit 31: must be unsigned */
/* The highest bit does not fit into an enum of C */
#define PLAT_STARTED 0x80000000u

typedef enum E_POWERUP {
    PU_NONE = -1,
    PU_EXTRA_LIFE = 0,
    PU_INVINCIBILITY = 1,
    PU_SPEED = 2,
    PU_DRAGONFLY = 3,
    PU_ICE_BREATH = 4,
    PU_FIRE_BREATH = 5,
    PU_ELECTRIC_BREATH = 6,
    PU_EXTRA_PAW = 7,
    PU_SUPER_JUMP = 8,
    PU_FULL_HEALTH = 9,
    /* Cut: a fourth breath, only its code is left */
    PU_FOURTH_BREATH = 0xb1
} E_POWERUP;

enum E_PSF_values {
    PSF_SPEED_TWICE = 0x1,
    PSF_CAN_GRAB_CLIMB = 0x2,
    PSF_NOT_DRAWN_HERE = 0x4,
    PSF_DRAW_ON_TOP = 0x8,
    PSF_NO_SUCTION = 0x10,
    PSF_PUSH_BY_SPEED = 0x20,
    PSF_FRICTION = 0x40,
    PSF_ATTACK_BOXES = 0x80,
    PSF_BUBBLES_FAST = 0x100,
    PSF_BUBBLES_RARE = 0x200,
    PSF_BUBBLES_UP = 0x400,
    PSF_CAM_DUCK = 0x10000000,
    PSF_CAM_SIDE = 0x20000000,
    PSF_CAM_FACE = 0x30000000,
    PSF_CAM_AIR = 0x40000000,
    PSF_CAM_TUBE = 0x50000000,
};
typedef unsigned int E_PSF; /* must be unsigned for PSF_CAM_MODE */
#define PSF_CAM_MODE(flags) ((flags) >> 28)
#define PSF_CAM_MASK 0xf0000000u

typedef enum E_REZCMD {
    RC_NONE = 0,
    RC_CAM_GEX = 101,
    RC_CAM_REZ = 102,
    RC_CAM_ARENA_PART = 103,
    RC_CAM_ALL = 104,
    RC_CAM_LEFT_END = 105,
    RC_CAM_RIGHT_END = 106,
    RC_BLACK = 151,
    RC_FADE_IN = 152,
    RC_LAST_VOICE = 153,
    RC_TURRET_RIGHT = 154,
    RC_GOTO = 155,
    RC_GAME_WON = 156,
    RC_PAD_OFF = 157,
    RC_PAD_ON = 158,
    RC_MOVE_GEX = 159,
    RC_TURRET_LEFT = 160,
    RC_GEX_REZ_OUT = 161,
    RC_WAIT = 162,
    RC_INVULNERABLE = 163,
    RC_GOTO_IF_GEX_LOW = 201,
    RC_GOTO_IF_GEX_RIGHT = 202,
    RC_SET_NEXT_PHASE = 203,
    RC_SET_ON_HIT = 204,
    RC_NEXT_PHASE = 255
} E_REZCMD;

typedef enum E_REZPART { RZP_BOSS = 0x40, RZP_TURRET = 0x80, RZP_TV_PIECE = 0x200, RZP_ENERGY = 0x400 } E_REZPART;

/* Events of the object scripts (goe_eventType). Names from apszScriptEventNames */
typedef enum E_SEVENT {
    SEV_NONE = 0,
    SEV_GXHIT = 1,
    SEV_HITRIGHT = 2,
    SEV_HITLEFT = 3,
    SEV_HITGROUND = 4,
    SEV_HIT45UP = 5,
    SEV_HIT45DOWN = 6,
    SEV_LEDGERIGHT = 7,
    SEV_LEDGELEFT = 8,
    SEV_45RIGHT = 9,
    SEV_45LEFT = 10,
    SEV_PCALL = 11,
    SEV_HITCEILING = 12,
    SEV_HITGX = 13,
    SEV_TOPWALL = 14,
    SEV_GOTSPIT = 15,
    SEV_HITPLAT = 16,
    SEV_ENDPATH = 17,
    SEV_WHACKED = 18,
    SEV_HITMONSTER = 19,
    SEV_HITCONTOUR = 20,
    SEV_CONTOURGONE = 21,
    SEV_FLAMED = 22,
    SEV_BUTTONPRESSED = 23,
    SEV_VOICEFINISHED = 24,
    SEV_WALLBREAK = 25,
    SEV_REMOVED = 26
} E_SEVENT;

/* Field numbers of the scripts and of the start values, see GOB_GetField. In the original field n is the dword at
   +0x68 + n*4 of the GXObject */
typedef enum E_SFIELD {
    SFD_points = 0,
    SFD_flags = 1,
    SFD_state = 2,
    SFD_newState = 3,
    SFD_xpos = 4,
    SFD_ypos = 5,
    SFD_xVel = 6,
    SFD_maxxVel = 7,
    SFD_xAccl = 8,
    SFD_yVel = 9,
    SFD_maxyVel = 10,
    SFD_yAccl = 11,
    SFD_work0 = 12,
    SFD_work1 = 13,
    SFD_work2 = 14,
    SFD_work3 = 15,
    SFD_work4 = 16,
    SFD_work5 = 17,
    SFD_work6 = 18,
    SFD_work7 = 19,
    SFD_flashTime = 20,
    SFD_pixc = 21,
    SFD_plut = 22,
    SFD_angle = 23,
    SFD_xScale = 24,
    SFD_yScale = 25,
    SFD_removeDist = 26,
    SFD_xold = 27,
    SFD_yold = 28,
    SFD_oldContourDist = 29,
    SFD_flags2 = 30,
    SFD_leftEdge = 31,
    SFD_rightEdge = 32,
    SFD_topEdge = 33,
    SFD_bottomEdge = 34,
    SFD_oldGroup = 35,
    SFD_oldIndex = 36,
    SFD_oldFlags = 37,
    SFD_sWork0 = 38,
    SFD_sWork1 = 39,
    SFD_sWork2 = 40,
    SFD_sWork3 = 41,
    SFD_platform = 42,
    SFD_platHitType = 43,
    SFD_dummy_for_pluts = 44,
    SFD_parent = 61,
    SFD_child = 62,
    SFD_sibling = 63,
    SFD_ClidPriority = 64,
    SFD_pCheckClidFunc = 65,
    SFD_phaClid = 66,
    SFD_phaClidWith = 67,
    SFD_pgobClidWith = 68,
    SFD_ClidWithPri = 69,
    SFD_pclo = 70,
    SFD_checkXpos = 71,
    SFD_checkYpos = 72,
    SFD_poin = 73,
    SFD_poit = 74,
    SFD_lastShown = 99,
    SFD_last_x = 100,
    SFD_last_y = 101,
    SFD_gap = 102
} E_SFIELD;

/* Numbers of apScriptGlobals that are no int: objects, graphics and an array */
typedef enum E_SGLOBAL {
    SGL_pPlayerObjectLoadData = 71,
    SGL_pIdleAnims = 72,
    SGL_abBonusEntered = 74,
    SGL_pPlayer = 77
} E_SGLOBAL;

/* Commands of the object scripts (byte & 0x7F; bytes below 0x80 are a move). SCRIPT_Interpret */
typedef enum E_SOP {
    SOP_END = 1,
    SOP_WAIT = 2,
    SOP_FRAME = 3,
    SOP_FRAME_NOWAIT = 4,
    SOP_GOTO = 5,
    SOP_CALL = 10,
    SOP_RETURN = 11,
    SOP_POP = 12,
    SOP_FUNC = 13,
    SOP_SPAWN = 14,
    SOP_SETPOS = 15,
    SOP_SETPOS_B = 16,
    SOP_CREATE = 17,
    SOP_SKIP16 = 19,
    SOP_LD_GLOBAL = 20,
    SOP_LD_VAR = 21,
    SOP_ST_VAR = 22,
    SOP_LD_FIELD = 23,
    SOP_LD_IMM = 24,
    SOP_AND = 25,
    SOP_OR = 26,
    SOP_ADD = 27,
    SOP_SUB = 28,
    SOP_MUL = 29,
    SOP_CMP = 30,
    SOP_BEQ = 31,
    SOP_BNE = 32,
    SOP_BPL = 33,
    SOP_BMI = 34,
    SOP_BCS = 35,
    SOP_BCC = 36,
    SOP_TEST_FLAGS = 37,
    SOP_ST_GLOBAL = 38,
    SOP_ST_FIELD = 39,
    SOP_RSUB = 40,
    SOP_NEXTFRAME = 41,
    SOP_NEXTFRAME_NOWAIT = 42,
    SOP_START_SCRIPT = 43,
    SOP_SWAP = 44,
    SOP_CMP_TEMP = 45,
    SOP_BGT = 49,
    SOP_BGE = 50,
    SOP_BLT = 51,
    SOP_BLE = 52,
    SOP_BHI = 53,
    SOP_BLS = 54,
    SOP_XOR = 55,
    SOP_MESSAGE = 56,
    SOP_CLEAR_EVENTS = 57,
    SOP_ON_EVENT = 58,
    SOP_OFF_EVENT = 59,
    SOP_CREATE_DONE = 61
} E_SOP;

/* Numbers of the script functions (command SOP_FUNC, 16-bit number, then the arguments) */
typedef enum E_SFUNC {
    SF_CheckTileAtPos = 0,
    SF_MoveToHotSpot = 1,
    SF_SetLoadObject = 2,
    SF_GetFieldFromParent = 3,
    SF_LookupObjectData = 4,
    SF_InitObject = 5,
    SF_RemoveObject = 6,
    SF_MoveToParentHotSpot = 7,
    SF_TrackGXPositionX = 8,
    SF_Random = 9,
    SF_TrackGXPositionY = 10,
    SF_CopyFieldToChildren = 11,
    SF_LinkObject = 12,
    SF_CopyFieldToRoot = 13,
    SF_CopyFieldToParent = 14,
    SF_UnlinkObject = 15,
    SF_RezOut = 16,
    SF_SetDoitRoutine = 17,
    SF_SetClidRoutine = 18,
    SF_SwitchBlocks = 19,
    SF_TrackGXDiag = 20,
    SF_SetDisplayPriority = 21,
    SF_SetDrawRoutine = 22,
    SF_SetCollisionType = 23,
    SF_GetXDir = 24,
    SF_GetCLIDObjType = 25,
    SF_GetCLIDObjField = 26,
    SF_DisplayBehindParent = 27,
    SF_PrintWorkRegister = 28,
    SF_AddVisualScore = 29,
    SF_InitPath = 30,
    SF_RezIn = 31,
    SF_SetCLIDCheckRoutine = 32,
    SF_SnapToContour = 33,
    SF_SubFields = 34,
    SF_TurtleHeadAttack = 35,
    SF_BreakTiles = 36,
    SF_AdjustPlut = 37,
    SF_ShiftRight = 38,
    SF_GetTileAttribute = 39,
    SF_GetLevelStatus = 40,
    SF_MakeSplash = 41,
    SF_PlaySound = 42,
    SF_PlaySoundWithVolume = 43,
    SF_PlaySoundNoPosition = 44,
    SF_AddScoreFromTable = 45,
    SF_LinkObject2 = 46,
    SF_DrawObject = 47,
    SF_WhackWhack = 48,
    SF_ModWorkField = 49,
    SF_AddWorkField = 50,
    SF_SubWorkField = 51,
    SF_GetObjectLoadData = 52,
    SF_AddVoiceEntries = 53,
    SF_PlayVoice = 54,
    SF_ForceVoiceSituation = 55,
    SF_ForcedVoiceSituationReady = 56,
    SF_VoiceFinished = 57,
    SF_PlayVoiceIfGexSeesMe = 58,
    SF_ClearMidPoint = 59,
    SF_UnforceVoiceSituation = 60,
    SF_AdjustScreenPalette = 61,
    SF_GetGlobalArrayValue = 62,
    SF_SetFrameGroup = 63,
    SF_SetFrameIndex = 64,
    SF_SetLinkField = 65,
    SF_GetLinkField = 66,
    SF_PutLinkField = 67,
    SF_PrintWithFont = 68,
    SF_KillPlayer = 69,
    SF_CollectAnItem = 70,
    SF_ClearController = 71,
    SF_PrintNumWithFont = 72,
    SF_GetRemoteStatus = 73,
    SF_CelToQuad = 74,
    SF_GetParentGroup = 75,
    SF_GetParentIndex = 76,
    SF_CheckContour = 77
} E_SFUNC;

/* gxha_left of the entry that ends a list of hit areas */
#define HIT_AREA_END ((int)0x80000000)

enum E_TILE_values {
    TIL_WATER = 0x1,
    TIL_SLIDE_UP_L = 0x2,
    TIL_SLIDE_UP_R = 0x4,
    TIL_INSIDE_CORNER = 0x8000,
    TIL_FACE_BR = 0x10000,
    TIL_FACE_BL = 0x20000,
    TIL_FACE_TR = 0x40000,
    TIL_FACE_TL = 0x80000,
    TIL_FACE = 0xf0000, /* all four quarters */
    TIL_SWITCH_1 = 0x100000,
    TIL_SWITCH_2 = 0x200000,
    TIL_SWITCH_3 = 0x300000,
    TIL_SWITCH_MASK = 0x300000,
    TIL_OBJ_SOLID = 0x800000,
    TIL_CEIL_SOLID_TR = 0x1000000,
    TIL_CEIL_SOLID_TL = 0x2000000,
    TIL_SLOPE_UP_R = 0x4000000,
    TIL_SLOPE_UP_L = 0x8000000,
    TIL_BREAKABLE = 0x10000000,
    TIL_NO_CORNER = 0x20000000,
    TIL_CLIMB = 0x40000000,
};
typedef unsigned int E_TILE; /* flags use bit 31: must be unsigned */
/* The highest bit does not fit into an enum of C */
#define TIL_SOLID 0x80000000u
/* Number of the block switch (1-3) that changes this tile */
#define TIL_SWITCH(flags) (((flags) & TIL_SWITCH_MASK) >> 20)
/* gob_oldContourDist: the object was not near a surface */
#define SURFACE_FAR 0x7fffffff
/* Result of M1_GetContourDistAt when the block has no contour */
#define NO_CONTOUR (-0x7f000000)
/* A wall or ceiling Gex can crawl on */
#define TIL_WALL 0xc0000000u

#define TIL_SLOPE_BITS (TIL_SLOPE_UP_L | TIL_SLOPE_UP_R | TIL_CEIL_SOLID_TL | TIL_CEIL_SOLID_TR)

typedef enum PlayerState {
    PS_None = -1,
    PS_Stand = 0,
    PS_RezInFromPortal = 1,
    PS_RezPortal = 2,
    PS_TailBounce = 3,
    PS_BounceFall = 4,
    PS_BounceRise = 5,
    PS_Lookup = 6,
    PS_RunTurn = 7,
    PS_RunTurnStop = 8,
    PS_Slide45 = 9,
    PS_Push = 10,
    PS_OldMan = 11,
    PS_StandJump = 12,
    PS_Fall = 13,
    PS_RunJump = 14,
    PS_RunFall = 15,
    PS_Falling = 16,
    PS_JumpTailWhack = 17,
    PS_JumpTongueLash = 18,
    PS_JumpSwallow = 19,
    PS_JumpTongueLashUp = 20,
    PS_Walk = 21,
    PS_Run = 22,
    PS_Skid = 23,
    PS_RunSkid = 24,
    PS_RunSkidding = 25,
    PS_RunSkidStop = 26,
    PS_Turn = 27,
    PS_TailSlash = 28,
    PS_Ducking = 29,
    PS_Duck = 30,
    PS_DuckTongueLash = 31,
    PS_DuckSwallow = 32,
    PS_DuckSpin = 33,
    PS_DuckSpinAround = 34,
    PS_DuckUnspin = 35,
    PS_UnDucking = 36,
    PS_TongueLash = 37,
    PS_Swallow = 38,
    PS_TongueUp = 39,
    PS_Slide45Jump = 40,
    PS_StandJumpStart = 41,
    PS_StopFall = 42,
    PS_RunJumpStart = 43,
    PS_RunStopFall = 44,
    PS_StopFalling = 45,
    PS_FaceStick = 46,
    PS_FaceTongueLash = 47,
    PS_FaceSwallow = 48,
    PS_FaceSkew = 49,
    PS_FaceTurn = 50,
    PS_FaceSpin = 51,
    PS_FaceSpinAround = 52,
    PS_FaceUnspin = 53,
    PS_FaceWiggle = 54,
    PS_AirToSideCrawl = 55,
    PS_AirToFaceCrawl = 56,
    PS_FaceCrawlToAir = 57,
    PS_SideTongueLash = 58,
    PS_SideTongueLash90 = 59,
    PS_SideSwallow = 60,
    PS_SideCrawl = 61,
    PS_SideInside45Trans = 62,
    PS_SideInside45TransBackward = 63,
    PS_SideOutside45Trans = 64,
    PS_SideOutside45TransBackward = 65,
    PS_SideInside90Trans = 66,
    PS_SideInside90TransBackward = 67,
    PS_SideOutside90Trans = 68,
    PS_SideOutside90TransBackward = 69,
    PS_SideGetup = 70,
    PS_SideUTurn = 71,
    PS_SideSpin = 72,
    PS_SideSpinAround = 73,
    PS_SideUnspin = 74,
    PS_SideSlap = 75,
    PS_SideTailWhap = 76,
    PS_SideJump = 77,
    PS_PlatAirToSideCrawl = 78,
    PS_PlatSideGetup = 79,
    PS_PlatSideCrawl = 80,
    PS_PlatSideOutside90Trans = 81,
    PS_PlatSideOutside90TransBackward = 82,
    PS_Launch = 83,
    PS_LaunchTailBounce = 84,
    PS_StartFromCamera = 85,
    PS_ShrinkToTube = 86,
    PS_GoThruTube = 87,
    PS_ComeOutTube = 88,
    PS_BounceUnFall = 89
} PlayerState;

/* PlayerGetOrientation: direction of Gex on a wall, steps of 45 degrees + 8 when he is flipped */
#define ORIENT(degrees) ((degrees) / 45)
#define ORIENT_FLIPPED 8
/* CAM_GetPlayerDirection uses the same numbers */
#define LOOKS_LEFT ORIENT(270)
#define LOOKS_RIGHT (ORIENT_FLIPPED | ORIENT(90))

/* Without the flip: index in aDirections */
#define ORIENT_EIGHTH(orient) ((orient) & 7)
#define ORIENT_ANGLE(orient) (ORIENT_EIGHTH(orient) * GEX_ANGLE(45))

/* Sides in auCrushSides (where the wall is when Gex climbs) and aSideJump (which way he leaps) */
#define SIDE_LEFT 0x1000
#define SIDE_RIGHT 0x100
#define SIDE_TOP 0x10
#define SIDE_BOTTOM 1
/* aSideJump: also upwards, higher with up held */
#define LEAP_UP 0x10000

/* aSidePlatCornerIn, aSidePlatCornerOut: corner of a climb object */
#define CORNER_NONE 0xffffffffu
#define CORNER_RIGHT 1
#define CORNER_BOTTOM 0x10

/* gob_work1 in PS_SideUTurn: orientation, and this bit: 5 px back in every frame */
#define UTURN_NUDGE 0x10
#define ORIENT_MASK 0xf

/* StartPlayerSideInside90Trans: what x and y of Gex are set to at the end of the corner */
#define SNAP_NOT 0
#define SNAP_TO_TILE 1
#define SNAP_TO_OBJECT 2 /* edge of the climb object */

/* iPadDirection, aSideWallDir: directions clockwise */
typedef enum E_DIR {
    DIR_NONE = 0,
    DIR_UP = 1,
    DIR_UP_RIGHT = 2,
    DIR_RIGHT = 3,
    DIR_DOWN_RIGHT = 4,
    DIR_DOWN = 5,
    DIR_DOWN_LEFT = 6,
    DIR_LEFT = 7,
    DIR_UP_LEFT = 8
} E_DIR;
/* Turned clockwise by a number of steps of 45 degrees */
#define DIR_TURN(dir, steps) ((((dir) - DIR_UP + (steps)) & 7) + DIR_UP)

/* Hot spots of the pictures of Gex: number of the table */
typedef enum E_HOTSPOT {
    /* Point of the attack. Other objects have only this table */
    HS_ATTACK = 0,
    /* Tip of the tongue */
    HS_TONGUE = 1,
    /* Bubbles and sparks appear here */
    HS_BUBBLES = 2,
    /* 0 = where breath and spat objects start, 1 = a second point that breaks tiles */
    HS_MOUTH = 3
} E_HOTSPOT;

/* The ten power-up objects follow each other in the order of E_POWERUP */
#define IS_POWERUP(type) ((type) >= OBT_PU_EXTRA_LIFE && (type) < OBT_PU_EXTRA_LIFE + 10)
#define NUM_TILE_ATTRIBUTES 126

/* Lowest bits of gxfrm_left: what the picture has besides images and hit areas */
#define FRM_HAS_PATH 1
#define FRM_HAS_CONTOUR 2

/* A remote that Gex carries (auHeldRemotes): bits 0-7 kind, 8-23 level that it opens, 24-27 colour */
typedef enum E_REMOTEKIND {
    /* 0, 1, 2: the three remotes of a level */
    RK_LAST = 2,
    RK_VIDEO_TAPE = 3,
    /* Free slot */
    RK_NONE = 4
} E_REMOTEKIND;
#define MAKE_REMOTE(colour, level, kind) ((((colour) << 16 | (level)) << 8) | (kind))
#define REMOTE_KIND(remote) ((remote) & 0xff)
#define REMOTE_LEVEL(remote) (((remote) & 0xffff00) >> 8)
#define REMOTE_COLOUR(remote) (((remote) >> 24) & 0xf)
/* abLevelRemotes: bits 0-3 = remotes that exist in the level, bits 4-7 = remotes already taken */
#define LEVEL_REMOTES_EXIST(remotes) ((remotes) & 0xf)
#define LEVEL_REMOTES_TAKEN(remotes) ((remotes) >> 4)
#define LEVEL_REMOTE_TAKEN(bit) ((bit) << 4)
#define REMOTE_TURN_FRAMES 38 /* frames of the animation of a remote: one turn */

/* M1_GetLevelRemoteState */
typedef enum E_REMOTESTATE { LRS_NOT_TAKEN = 0, LRS_TAKEN = 1, LRS_CARRIED = 2 } E_REMOTESTATE;

/* rem_dropState: how the remote of a boss appears. All others have 0 */
typedef enum E_REMOTEDROP {
    RDS_NONE = 0,
    RDS_DROP = 1,
    RDS_FALLS = 2,
    RDS_REZZES_IN = 3,
    RDS_REZZED_IN = 4,
    RDS_LANDED = 255
} E_REMOTEDROP;

/* cdr_state: camera (checkpoint) */
typedef enum E_CAMDOORSTATE {
    CDS_IDLE = 0,
    CDS_OPENS = 1,
    CDS_CLOSES = 2,
    CDS_REACHED = 3,
    CDS_SHOOTS = 10
} E_CAMDOORSTATE;

/* Animations of the camera (checkpoint) */
typedef enum E_CAMDOORANIM { CDA_OPENS = 0, CDA_SHOOTS = 1, CDA_REACHED = 2, CDA_FLASH = 3 } E_CAMDOORANIM;

/* Commands in aiCameraFlashScales. All other values are sizes */
#define CFS_TO_WHITE 0
#define CFS_FROM_WHITE 1
#define CFS_END 2

/* tal_step: steps of the tally screen */
typedef enum E_TALLYSTEP {
    TLS_HEALTH = 1, /* points for health points */
    TLS_POWERUPS = 2, /* for stored power-ups and paws, after a boss lives */
    TLS_GEX_REACTS = 4,
    TLS_WAIT_FOR_GEX = 5,
    TLS_GEX_LEAVES = 7
} E_TALLYSTEP;

/* cst_side: screen edge at which a CamStop holds the camera */
typedef enum E_CAMSTOPSIDE { CSS_LEFT = 0, CSS_RIGHT = 1, CSS_TOP = 2, CSS_BOTTOM = 3 } E_CAMSTOPSIDE;

/* Where Gex may be on the screen while he crawls on walls (auCamSideWindowFlags) */
typedef enum E_CAMSIDEWINDOW {
    CSW_X_LEFT = 0x1,
    CSW_X_RIGHT = 0x10,
    CSW_Y_MIDDLE = 0x100,
    CSW_Y_LOW = 0x1000
} E_CAMSIDEWINDOW;

#define AUTOSCROLL_STOPPED 0x7fffffff /* iAutoscrollSpeedX/Y: the camera stands still. 0 = it follows Gex */

/* gob_state of a platform */
typedef enum E_PLATSTATE { PST_ON_PATH = 0, PST_FALLS = 1, PST_STOPPED = 2 } E_PLATSTATE;

/* gob_platHitType: how an object touches gob_platform */
typedef enum E_PLATHIT { PHT_NONE = -1, PHT_ON_TOP = 0, PHT_END_OF_CONTOUR = 4 } E_PLATHIT;

/* Points of a platform path (ObjPath) */
#define PATH_END (-127)
/* Step in 16.16. Only 7 bits with sign count: -64 to 63 pixels */
#define PATH_STEP(d) (((((d) & 0x7f) ^ 0x40) - 0x40) * 65536)

/* iStartDoorType */
typedef enum E_DOORTYPE { DOOR_NONE = -1, DOOR_PORTAL = 0, DOOR_CAMERA = 1 } E_DOORTYPE;
#define DOOR_ARRIVED (-2) /* iArrivalDoor: the door knows that Gex has arrived */
#define PORTAL_SPINS ((int)0x80000000) /* pdo_spinFlag */

/* iTouchedSolidSide and the solid platforms: side of the platform that was hit */
typedef enum E_PLATSIDE { PLS_TOP = 0, PLS_LEFT = 1, PLS_RIGHT = 2, PLS_BOTTOM = 3 } E_PLATSIDE;

/* Direction in a suction tube. The tile attributes of tubes have the same order */
typedef enum E_TUBEDIR { TUBE_LEFT = 0, TUBE_RIGHT = 1, TUBE_UP = 2, TUBE_DOWN = 3, NUM_TUBE_DIRS = 4 } E_TUBEDIR;

/* iBreathElement: index of the breath tables */
typedef enum E_BREATH { BE_FIRE = 0, BE_ELECTRIC = 1, BE_ICE = 2, BE_FOURTH = 3 } E_BREATH;

/* Objects are drawn in ten layers (alstActiveObjs, OB_LAYER_MASK), the last one is in front of all others */
#define NUM_LAYERS 10
#define LAYER_PLAYER 4
#define LAYER_FRONT 9

/* RemoteBar gob_state: the bar with the remotes at the top of the maps */
typedef enum E_REMOTEBAR {
    RB_CLOSED = 0,
    RB_OPENS = 1,
    RB_CHOOSE = 2,
    RB_CLOSES = 3,
    /* A remote was chosen: the bar closes, then the laser shoots at the TV */
    RB_CLOSES_TO_FIRE = 4,
    RB_LASER = 5,
    /* Video tape: flies to a TV, then the game is saved */
    RB_SAVES = 6,
    /* The bar opens and the new remote flies into it */
    RB_OPENS_FOR_NEW = 7,
    RB_NEW_REMOTE = 8
} E_REMOTEBAR;

/* mtp_state: picture on a map TV */
typedef enum E_TVPICTURE {
    TVP_OFF = 1,
    TVP_TURNS_ON = 2,
    TVP_ON = 3,
    /* The level has just been finished */
    TVP_CHANGES = 4,
    TVP_FINISHED = 5,
    /* Short burst of static, then the state before */
    TVP_STATIC = 6,
    TVP_STATE_MASK = 0xf,
    /* Hidden until the level is open */
    TVP_HIDDEN = 0x10,
    /* First tick: not set up yet */
    TVP_NEW = 0x20,
    TVP_NO_PICTURE = 0x40
} E_TVPICTURE;

/* aiTvPicFirstFrame, anTvPicFrames: 0 = off, 1-7 = E_WORLD, then these */
#define TVF_OFF 0
#define TVF_FINISHED 8
#define TVF_TURNS_ON 9
#define TVF_CHANGES 10

/* msc_state and msc_options: scenery that belongs to a map TV */
#define MSC_WAITS 1
#define MSC_NEW 2
#define MSO_NO_EFFECT 1
#define MSO_DISAPPEARS 2

/* iMapWarpState: Gex jumps from one TV of the map to another one */
enum E_MAPWARP { MWS_NONE = 0, MWS_LEAVES = 1, MWS_ARRIVES = 2 };

/* mpl_move: what Gex does on the map. Below MM_JUMP_END = ticks left of the jump into or out of a TV */
typedef enum E_MAPMOVE { MM_JUMP_END = -2, MM_ARRIVES = -1, MM_STANDS = 0, MM_WALKS = 1 } E_MAPMOVE;

/* mpl_dir: directions on the map, clockwise */
typedef enum E_MAPDIR {
    MD_UP = 0,
    MD_UP_RIGHT = 1,
    MD_RIGHT = 2,
    MD_DOWN_RIGHT = 3,
    MD_DOWN = 4,
    MD_DOWN_LEFT = 5,
    MD_LEFT = 6,
    MD_UP_LEFT = 7,
    NUM_MAP_DIRS = 8
} E_MAPDIR;

/* Marks the map TVs that were already visited in a search: type of no object */
#define OBT_MAP_TV_FOUND (~OBT_SCENERY)
/* uRemotePieces: one bit for each of the 5 pieces */
#define ALL_REMOTE_PIECES 0x1f

/* Buttons of a tick: the pad of the 3DO, with the directions moved to the lowest bits. The demo files have them in
   this order. The last three are not from the 3DO */
typedef enum E_PADBIT {
    PADBIT_LEFT = 0x1,
    PADBIT_RIGHT = 0x2,
    PADBIT_UP = 0x4,
    PADBIT_DOWN = 0x8,
    PADBIT_DIRECTIONS = 0xf,
    PADBIT_A = 0x8000000,     /* tongue */
    PADBIT_B = 0x4000000,     /* tail */
    PADBIT_C = 0x2000000,     /* jump */
    PADBIT_START = 0x1000000, /* pause */
    PADBIT_X = 0x800000,      /* stop */
    PADBIT_RIGHT_SHIFT = 0x400000,
    PADBIT_LEFT_SHIFT = 0x200000 /* run */
} E_PADBIT;

/* Kinds of SharedDataObj */
typedef enum E_SHAREDDATA { SDK_BREAKABLE = 1, SDK_SPLASH = 2, SDK_SAND = 3, SDK_MESSAGE_BOX = 4 } E_SHAREDDATA;

/* Direction into which a bumper throws Gex */
typedef enum E_BUMPSIDE { BUMP_RIGHT = 0, BUMP_LEFT = 1, BUMP_DOWN = 2, BUMP_UP = 3 } E_BUMPSIDE;

/* Steps of the light of a bumper */
typedef enum E_BUMPSTEP { BFS_FIRST = 0, BFS_BLINK = 1, BFS_LAST = 2 } E_BUMPSTEP;

/* iBonusState */
typedef enum E_BONUSSTATE { BNS_NONE = 0, BNS_INTRO = 1, BNS_RUNNING = 2, BNS_TIME_UP = 3, BNS_WON = 4 } E_BONUSSTATE;

/* Flags of a suction tube */
#define STF_PUSH 1 /* blows Gex away instead of pulling him in */
#define STF_INVISIBLE 2

/* Packed fields of ObjectIntro (entries of the object map). oin_InitPos: x (high half) and y in pixels */
#define OIN_X(initPos) ((int)GEX_POS_WHOLE(initPos))
#define OIN_Y(initPos) ((int)GEX_POS(initPos))
/* oin_IndexByYNType: object type, flags and the entry that comes at this place in the order by y */
#define OIN_TYPE(indexNType) ((indexNType) & 0x3fff)
#define OIN_AT_START 0x4000 /* must exist from the start of the level (Gex, start doors) */
#define OIN_SPAWNED 0x8000 /* exists now */
#define OIN_INDEX_BY_Y(indexNType) ((indexNType) >> 16)
/* oin_FlagsNLoadID: number of the graphics (from 1, 0 = none), layer (from 0), OB_FLIPX and OB_FLIPY */
#define OIN_LOAD_ID(flags) ((flags) & 0xffff)
#define OIN_LAYER(flags) (((flags) >> 24) & 0xf)

/* type of ObjectIntro_Wired: a field of the object that gets data as start value, or an object to create */
#define GOB_FIELD_NUMBER(type) ((type) & 0xffff) /* index in gob_field */
#define WIRED_CREATE_OBJECT 0x10000000
/* data with WIRED_CREATE_OBJECT: entry in one of the object maps */
#define WIRED_LIST(data) ((uint)(data) >> 16)
#define WIRED_ENTRY(data) ((data) & 0xffff)

/* Index of a button in abPadMap, auPadBits and PadButtons */
typedef enum E_PADINDEX {
    PADI_LEFT,
    PADI_RIGHT,
    PADI_UP,
    PADI_DOWN,
    PADI_TONGUE,
    PADI_TAIL,
    PADI_JUMP,
    PADI_STOP,
    PADI_RUN,
    PADI_RIGHT_SHIFT,
    PADI_PAUSE,
    PADI_STOP_2,
    NUM_PAD_BUTTONS
} E_PADINDEX;
/* The second one is only for the functions of the developers */
#define NUM_PADS 2

/* Texts of a menu: gob_currentFrameIndex tells whether the colours of the text change */
#define MENU_SELECTED 0
#define MENU_NORMAL (-1)
#define NO_COLOUR_CYCLE 0xffffffffu /* uMenuTextColorPhase */
/* TXT_DrawObjectFontString */
#define FONT_LARGE 90
#define FONT_SMALL 91
#define LETTER_DISTANCE GEX_POS(2)
/* mi_flags: scale in tenths; step of the fade in, the bits below it count 4 ticks for every step */
#define MIF_SCALE10(flags) (((flags) & MIF_SCALE_MASK) >> 8)
#define MIF_FADE_STEP(flags) (((flags) & MIF_FADE_STEP_MASK) >> 20)
#define MIF_FADE_TICK 0x40000
#define NUM_FADE_STEPS 10
/* MnuZoom.mz_mode: at the end of the zoom the game starts */
#define ZOOM_ENDS_MENU 3

/* MNU_TextCommand */
typedef enum E_MENUCOMMAND {
    MTC_SHOW = 1,
    MTC_SELECT = 2,
    MTC_DESELECT = 4,
    MTC_RESET_COLOURS = 8,
    MTC_GET_ABOVE = 0x10, /* returns the id of the text above */
    MTC_GET_BELOW = 0x20 /* returns the id of the text below */
} E_MENUCOMMAND;

/* Texts of the title menu */
typedef enum E_TITLEITEM { TITLE_START = 1, TITLE_OPTIONS = 2, TITLE_PREVIEWS = 3 } E_TITLEITEM;

/* gob_state of the title screen */
typedef enum E_TITLESTATE { TTS_GEX_FLIES, TTS_MENU } E_TITLESTATE;

/* Pictures of the title screen object. The logo has its letters twice: as they are and larger, for the glow */
#define TITLE_FRAME_BACKGROUND 0
#define TITLE_FRAME_WINGS 1
#define TITLE_FRAME_FLYING_GEX 2
#define NUM_LOGO_PARTS 27
#define TITLE_FRAME_GEX 3
#define TITLE_FRAME_LOGO 4
#define TITLE_FRAME_CLOSED_EYE 6

/* Texts of the options screen */
typedef enum E_OPTIONSITEM {
    OPTI_SFX = 2,
    OPTI_MUSIC = 4,
    OPTI_VOICE = 6,
    OPTI_MUSIC_TEST = 8,
    OPTI_TONGUE = 12,
    OPTI_TAIL = 14,
    OPTI_JUMP = 16,
    OPTI_RUN = 18,
    OPTI_EXIT = 21,
    OPTI_CURSOR = 22,
    OPTI_TONGUE_LINE_2 = 25,
    OPTI_HURL = 112
} E_OPTIONSITEM;

/* aOptionsGexAnims: what Gex shows in the options screen */
typedef enum E_OPTIONSANIM {
    OGA_STAND,
    OGA_JUMP,
    OGA_TAIL,
    OGA_TONGUE,
    OGA_HURL,
    OGA_RUN,
    NUM_OPTIONS_ANIMS
} E_OPTIONSANIM;

#define NUM_DEMOS 3
#define NUM_ASSIGNABLE_BUTTONS 5
#define NUM_MUSIC_TESTS 20
/* Gex talks again when nothing was pressed for so long */
#define OPTIONS_VOICE_TICKS (7 * TICKS_PER_SECOND)

/* Objects of the save screen (gob_work0 of type 110): three video recorders with the buttons play, erase and copy,
   the text for each button and the number of remotes on each tape */
typedef enum E_SAVEITEM {
    SVI_PLAY = 1,       /* + slot */
    SVI_ERASE = 4,      /* + slot */
    SVI_COPY = 7,       /* + slot, the source */
    SVI_EXIT = 10,
    SVI_RECORDER = 11,  /* + slot. The target of a copy */
    SVI_COUNT = 110     /* + 2 * slot: tens, units */
} E_SAVEITEM;

/* svp_kind of the selected item */
typedef enum E_SAVEITEMKIND { SVK_PLAY = 1, SVK_ERASE, SVK_COPY, SVK_EXIT, SVK_COPY_TO } E_SAVEITEMKIND;

/* Direction of the cursor in the save screen */
typedef enum E_SAVEMOVE { SVM_SIDEWAYS, SVM_UP, SVM_DOWN } E_SAVEMOVE;

/* svp_question */
#define SVQ_NONE (-1)
#define SVQ_ASKS 0

#define NUM_SAVE_SLOTS 3

/* Lowest bits of mb_state of a message box. The upper half is the height of a line of text */
typedef enum E_MSGBOXSTATE { MBS_CLOSED, MBS_NEW, MBS_GROWS, MBS_OPEN, MBS_SHRINKS, MBS_JUST_CLOSED } E_MSGBOXSTATE;
#define MBS_MASK 0xfU
#define MBS_TOUCHED 0x10U
#define MBS_UNUSED_BITS 0xf0000000u

/* MsgBoxSplitLine */
typedef enum E_MSGBOXLINE { MBL_LAST = 1, MBL_NORMAL = 2, MBL_CENTRED = 4 } E_MSGBOXLINE;

#define MSGBOX_STYLE_PICTURE 4
/* Letters in a message box */
#define MSGBOX_LETTER_HEIGHT 7

/* Sun snake: its parts. All others are parts of the body */
typedef enum E_SNAKEPART { SNP_HEAD = 0, SNP_WINGS = 2, SNP_TAIL = 7, NUM_SNAKE_PARTS } E_SNAKEPART;
#define SNAKE_CONTROLLER 3 /* snk_role */
#define SNA_DEBRIS 3 /* animation of the splinters */
#define NUM_SNAKE_HOLES 100
#define MAX_VISIBLE_HOLES 5
#define SNAKE_MAX_HEIGHT 96 /* pixels above the wall, for the shadow */
#define SNAKE_FALL_CAMERA_Y 9936

/* snk_stage: where a part is on the way from hole to hole */
typedef enum E_SNAKESTAGE {
    SNS_IN_HOLE = 0,
    SNS_COMES_OUT = 1,
    SNS_FLIES = 2, /* 2 to 8 */
    SNS_LANDED = 9
} E_SNAKESTAGE;

/* iSunSnakeState */
typedef enum E_SNAKESTATE {
    SSS_HUNT, /* chooses two holes */
    SSS_JUMP,
    SSS_WAIT,
    SSS_FIRST_JUMP,
    SSS_START_FALL, /* end of the fight */
    SSS_FALL,
    SSS_DEAD,
    SSS_END
} E_SNAKESTATE;

/* Rez: animations of the things that belong to him */
typedef enum E_REZANIM { RZA_BOMB_BURST = 12, RZA_BOMB = 13, RZA_REMOTE = 14, RZA_BOLT = 17, RZA_BEAM = 18 } E_REZANIM;

/* rez_order: orders of his script to the code */
typedef enum E_REZORDER {
    RZO_THROW_REMOTE = 1,
    RZO_DROP_BOMB = 2, /* rez_orderValue = x */
    RZO_SHOOT = 3, /* direction 1 to 3 */
    RZO_REMOTE_IS_BACK = 4,
    RZO_COUNT_VAR_1 = 5, /* iScriptVar1 counts the ticks from now on */
    RZO_COUNT_VAR_2 = 6,
    RZO_CAMERA = 7, /* E_REZCMD */
    RZO_ZOOM_MIN = 8,
    RZO_ZOOM_MAX = 9,
    RZO_BEAM_ON = 10,
    RZO_BEAM_OFF = 11
} E_REZORDER;

/* aBossScripts: one script for each state. The first ones are in the graphics file of the energy ball, the others in
   the one of Rez */
#define NUM_ENERGY_STATES 6
#define NUM_REZ_STATES 40
typedef enum E_BOSSSTATE {
    BST_THROW_OTHER_WAY = 6,
    BST_REMOTE_OTHER_WAY = 9,
    BST_REMOTE = 10,
    BST_BOLT_1 = 26,
    BST_BOLT_2 = 27,
    BST_BOLT_3 = 28,
    BST_BOMB = 32
} E_BOSSSTATE;

/* In the fight plan numbers above 100 are commands (E_REZCMD), the others states */
#define RC_IS_COMMAND(cmd) ((cmd) > 100)

/* Things that hover in the arena of Rez: a new step of aiHoverOffsetY every 3 ticks */
#define NUM_HOVER_STEPS 10
#define HOVER_TICKS 3
#define NUM_TV_PIECES 6
/* rtu_side */
#define TURRET_RIGHT 0
#define TURRET_LEFT 2
/* Pictures of a turret */
#define TURRET_FRAME_LOADED 0
#define TURRET_FRAME_CLOSED 1

/* Arena of Rez in pixels. The objects are zoomed, the tiles are not: they show the arena at zoom 2 */
#define REZ_ARENA_LEFT 352
#define REZ_ARENA_RIGHT 1280
#define REZ_ARENA_TOP 160
#define REZ_ARENA_FLOOR 576
#define REZ_TILES_LEFT 352
#define REZ_TILES_RIGHT 800
#define REZ_TILES_TOP 256
#define REZ_TILES_FLOOR 576
/* Place of an object at the zoom: its distance to the centre times 1 / zoom */
#define ZOOM_SCALE(pos, centre, invZoom) (FIXED_MUL((pos) - (centre), invZoom) + (centre))
/* The zoom keeps the outer objects that far away from the edges of the screen */
#define ZOOM_MARGIN 64
#define NUM_ZOOM_HISTORY 16

/* Order of the three objects a, b, c on one axis, the smallest position first */
typedef enum E_ZOOMORDER { ZO_ABC = 1, ZO_ACB, ZO_BAC, ZO_BCA, ZO_CAB, ZO_CBA } E_ZOOMORDER;

/* The axis that needs the larger zoom */
typedef enum E_ZOOMAXIS {
    ZOOM_AXIS_NONE, /* everything fits without zoom */
    ZOOM_AXIS_X,
    ZOOM_AXIS_Y
} E_ZOOMAXIS;

/* The placed objects of Morphina, her skulls and the wheel are invisible and control the others: mor_part, skl_index
   and whl_role */
#define MORPHINA_CONTROLLER 0x40
#define SKULL_CONTROLLER 0x80
#define WHEEL_CONTROLLER 0x100

/* mor_order: orders of her script to the code */
typedef enum E_MORORDER {
    MOO_START_WHEEL = 1,
    MOO_RAISE_SKULLS = 2,
    MOO_DROP_SKULLS = 3,
    MOO_DEFEATED = 4,
    MOO_WHEEL_SPEED = 5 /* mor_orderArg = highest speed */
} E_MORORDER;

/* mor_answer: tells the script how far the code is */
typedef enum E_MORANSWER { MOA_SKULLS_FLY = 200, MOA_DONE = 201 } E_MORANSWER;

#define NUM_SKULLS 6
#define SKULL_ANGLE_STEP (DEGREES(360) / NUM_SKULLS + 1)
#define SKULL_IS_IN_FRONT(angle) ((angle) > 16 && (angle) < 112)
#define SKULL_FRAME_EMPTY 0
#define SKULL_FRAME_WHOLE 1
#define SKULL_START_RADIUS GEX_POS(24)
#define SKULL_MAX_TILT 52 /* angle 0-255 */
#define SKULLS_BELOW_SCREEN GEX_POS(220) /* iSkullOffsetY */
#define NUM_WHEEL_FRAMES 10
/* Speed of a standing wheel. Not 0: then the camera would follow Gex (iAutoscrollSpeedX) */
#define WHEEL_STANDS 1

/* iTurtlePath: paths of the neck of Toxic Turtle (index of aiTurtleReachX/Y) */
typedef enum E_TURTLEPATH { TNP_STRAIGHT = 1, TNP_UP = 2, TNP_DOWN_FORWARD = 3, TNP_DOWN = 4 } E_TURTLEPATH;
#define NUM_NECK_PARTS 10
/* Animations */
#define TTA_HEAD 12
#define TTA_NECK 13

/* gob_state and pup_moveFlags of a power-up */
#define PUS_WHOLE 0
#define PUS_POPS 1
#define PMF_SPINS 1
#define PMF_BOUNCES 2 /* falls down and bounces on the ground */

/* smv_sineFlags: x or y move in a sine wave, not in a straight line */
#define SMF_SINE_X 1
#define SMF_SINE_Y 2

/* Scenery and platforms without a speed in the map: 4 ticks for a picture */
#define DEFAULT_FRAME_SPEED FIXED(0.25)
/* auRezFade has this and one more step (0 = end) */
#define LAST_REZ_STEP 10

/* Files in the directory of a level */
typedef enum E_LEVELFILE {
    LVFILE_MAP = 1,
    LVFILE_LOAD_SCENE = 2
} E_LEVELFILE;

/* iLevelLoadStep: M1_LevelLoadStep waits for this, then it starts to load the next one */
typedef enum E_LOADSTEP {
    LLS_MAP,
    LLS_MUSIC,
    LLS_SPEECH,
    LLS_GEX,
    LLS_IDLE_ANIMS,
    LLS_FINISHED
} E_LOADSTEP;

#define NUM_LEVEL_TILES 1024 /* The original has 700. LV_SCIFI6 needs more and does not start there */
#define SECTOR_SIZE 2048
#define BLOCK_ANIM_END 0xffff /* blk_tileID at the end of a list of blocks */
#define VALUE_IS_POINTER 0x80000000u /* flag in the type of the start values of an object */
/* Objects are created and removed that far outside of the screen */
#define OBJECT_INTRO_DISTANCE GEX_POS(160)
#define OBJECT_REMOVE_DISTANCE GEX_POS(192)
#define DEMO_FILE_SIZE 0x3800
/* abLevelSequence: the first screen of the gallery and of the credits */
#define SEQUENCE_GALLERY 0
#define SEQUENCE_CREDITS 68

/* Colour of PAL_RgbToHsv and PAL_HsvToRgb */
enum E_COLOURPART { COL_R = 0, COL_G = 1, COL_B = 2, COL_HUE = 3, COL_SATURATION = 4, COL_VALUE = 5 };

/* Index of aiCoarseAngles */
#define COA_RIGHT 1
#define COA_DOWN 2
#define COA_SIDEWAYS 4 /* more sideways than up or down */
#define COA_STRAIGHT 8 /* one direction is more than twice as long as the other */
/* aiTableDistances and aiTableAngles have 17 x 17 entries: vectors from -8 to 8 */
#define VECTOR_TABLE_INDEX(dx, dy) (((dy) + 8) * 17 + (dx) + 8)

/* All level data lies in blocks. A pointer in it: bit 31, number of the block in bits 20-30, place in the block in bits
   0-19 */
#define BLOCK_SIZE 0x2000
#define IS_BLOCK_PTR(pointer) (((pointer) & 0x80000000u) != 0)
#define BLOCK_PTR_NUMBER(pointer) (((pointer) >> 20) & 0x7ff)
#define BLOCK_PTR_OFFSET(pointer) ((pointer) & 0xfffff)
/* Entry in the list of scripts: place, counted from the start of the list, and bit 31. The list ends without it */
#define SCRIPT_PLACE_VALID 0x80000000u
/* Result of the program when the data of a level is too big */
#define EXIT_LOAD_ERROR 10

/* Files at the top of the bigfile that do not belong to a level or a world */
enum E_GEXFILE {
    GFILE_FONT = 1,
    GFILE_GEX = 2, /* graphics of Gex */
    GFILE_LEVEL_SELECT = 3
};

/* Bit 7 of the first byte of a script command: set = E_SOP, clear = move by two 7-bit numbers of pixels */
#define SOP_COMMAND 0x80
/* Bit 7 of the second byte of a move: the script goes on in the same tick */
#define SOP_MOVE_GOES_ON 0x80
#define SOP_MOVE_DISTANCE(byte) GEX_POS((int)((uint)(byte) << 25) >> 25)

/* Limits */
#define MAX_OBJECTS 100
#define MAX_GRAPHICS_NUMBERS 256
#define RANDOM_RING 54 /* UTL_Rand */
#define NUM_RESERVED_OBJECTS 50 /* only for GOB_AddObject. Not in the original */
#define REMOVE_DIST_NEVER GEX_POS(12288) /* gob_removeDist: so far away that the object stays */
#define NUM_BREAKABLE_KINDS 4
#define MAX_LIVES 99
#define MAX_PAW_CONTAINERS 6
#define PAW_TRAIL_LENGTH 9 /* paw prints on the pause screen */
/* PS_Stand: Gex starts an idle animation after this many steps of the standing animation */
#define IDLE_ANIM_STEPS 160
/* The game stops when Gex is hit */
#define HURT_FREEZE_TICKS 20
#define HURT_POSE_TICKS 10 /* the end of it, with the hurt pose */
/* auInvincibilityPixc: ticks with the same transparency */
#define INVINCIBILITY_PHASE_TICKS 8
/* aPowerUpAnim: bit 0 of the size = this step switches the power-up on */
#define PAS_SWITCH_ON 1
/* Copies of Gex behind him with the speed power-up */
#define MAX_GHOSTS 8
/* auHeldRemotes: remotes that Gex carries */
#define MAX_HELD_REMOTES 6

#endif
