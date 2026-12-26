/* Numbers of sounds, voice lines, animations and tile kinds. The game only knows the numbers: the names were given
   after the places where the code uses them */
#ifndef GEX_IDS_H
#define GEX_IDS_H

/* Sound effects: SND_PlaySound2D, GOB_MakeSound, iPlayerSoundRequest */
typedef enum E_SFX {
    SFX_TITLE_FLIGHT = 65,
    SFX_MENU_SELECT = 66,
    SFX_MENU_LEAVE = 68,
    SFX_MENU_MOVE = 69,
    SFX_70 = 70,
    SFX_REMOTE_BAR = 72,
    SFX_REMOTE_ACCEPTED = 99,
    SFX_REMOTE_LASER = 100,
    SFX_MAP_TV_APPEARS = 101,
    SFX_TAIL_WHIP = 102,
    SFX_TAIL_SPIN = 103,
    SFX_TAIL_BOUNCE = 105,
    SFX_FACE_SPIN = 106,
    SFX_CRAWL_STEP = 107,
    SFX_SPIT = 108,
    SFX_SWALLOW = 109,
    SFX_BREATH = 110,
    SFX_TALLY_COUNT = 114,
    SFX_POWER_UP_ANIM = 115,
    SFX_SPEED = 116,
    SFX_SUPER_JUMP = 117,
    SFX_HURT = 118,
    SFX_INVINCIBILITY = 122,
    SFX_EXTRA_LIFE = 123,
    SFX_FREEZE = 124,
    SFX_ICE_BREAKS = 125,
    SFX_ICE_BOUNCES = 126,
    SFX_BURN = 127,
    SFX_ELECTRIC_HIT = 128,
    SFX_HARD_LANDING = 129,
    SFX_BLOCK_BREAKS = 131,
    SFX_REZ_IN = 137,
    SFX_REZ_OUT = 138,
    SFX_PAUSE = 139,
    SFX_POWER_UP_POPS = 144,
    SFX_EAT = 145,
    SFX_FULL_HEALTH = 147,
    SFX_LEVEL_FINISHED = 151,
    SFX_TV_TURNS_ON = 152,
    SFX_MAP_JUMP_IN = 153,
    SFX_MAP_FALL_OUT = 154,
    SFX_LEVEL_OPENS = 155,
    SFX_TV_STATIC = 156,
    SFX_TV_LOCKED = 157,
    SFX_TV_LEAVE_CARTOON = 160,
    SFX_REMOTE_TAKEN = 172,
    SFX_LIGHTNING_1 = 180,
    SFX_LIGHTNING_2 = 181,
    SFX_CAMERA_FLASH = 195,
    SFX_CAMERA_CLOSES = 196,
    SFX_BUBBLE = 220,
    SFX_FLY = 227,
    SFX_231 = 231,
    SFX_TUBE_IN = 236,
    SFX_TUBE_TURN = 237,
    SFX_TUBE_OUT = 238,
    SFX_SPLASH = 254,
    SFX_SKULLS_RISE = 274,
    SFX_SKULLS_CIRCLE = 275,
    SFX_SKULL_BREAKS = 277,
    SFX_SNAKE_LANDS = 318,
    SFX_SNAKE_JUMPS = 319,
    SFX_SNAKE_WINGS = 320,
    SFX_SNAKE_DIES = 324,
    SFX_MUSIC_TEST = 344
} E_SFX;
#define FIRST_SFX 64

/* Volumes: as loud as set in the options. SND_PlaySound2D halves its number first */
#define SFX_FULL_VOLUME 128
#define SOUND_SIDE_FULL 256 /* one side of SND_PlaySound */
/* Clips of Gex speaking: files of the world directory */
#define FIRST_VOICE_CLIP 48
#define LAST_VOICE_CLIP 515
#define SFX_2D_FULL_VOLUME 255

/* Animations of the maps (GEX074.LEV): Gex as seen from above and the bar with the remotes. 0-17 = the remotes */
typedef enum E_MAPANIM {
    GMA_BAR = 18,
    GMA_BAR_PAW = 19,
    GMA_BAR_HELP = 20,
    GMA_BAR_ARROW = 21,
    GMA_WALK_DOWN_LEFT = 22,
    GMA_WALK_UP_LEFT = 23,
    GMA_JUMP = 24,
    GMA_STAND = 25,
    GMA_WALK_UP = 26,
    GMA_WALK_DOWN = 27,
    GMA_WALK_LEFT = 28,
    GMA_VIDEO_TAPE = 29,
    GMA_LASER_SPARK = 30,
    GMA_LASER = 31
} E_MAPANIM;

/* What Gex talks about: SND_VoicePlay, SND_VoiceAddSituation. Each situation has several clips */
typedef enum E_VOICE {
    VS_TITLE = 1,
    VS_OPTIONS_JUMP = 2,
    VS_OPTIONS_TAIL = 3,
    VS_OPTIONS_TONGUE = 4,
    VS_OPTIONS_TONGUE_2 = 5,
    VS_OPTIONS_RUN = 6,
    VS_MAP_REZ_WORLD = 7,
    VS_MAP_GRAVE = 8,
    VS_SIDE_JUMP = 12,
    VS_LONG_FALL = 13,
    VS_HARD_LANDING = 15,
    VS_FLY_2 = 18,
    VS_TAIL_BOUNCE = 20,
    VS_THREE_REZZED_OUT = 21,
    VS_WAITING = 24,
    VS_SAND = 25,
    VS_MAP_JUNGLE = 30,
    VS_SUN_SNAKE = 37,
    VS_MAP_KUNGFU = 39,
    VS_MAP_CARTOON = 46,
    VS_MAP_REZ = 57,
    VS_CONVEYOR = 61,
    VS_10_FLIES = 65,
    VS_REZ_FIGHT = 68,
    VS_POWER_UP_WHEN_HURT = 69,
    VS_TAIL_ATTACK = 71,
    VS_SUCTION_TUBE = 73,
    VS_CHECKPOINT = 74,
    VS_INVINCIBILITY = 75,
    VS_SPEED = 76,
    VS_ICE_BREATH = 78,
    VS_FROZE_SOMEBODY = 79,
    VS_FLY = 80,
    VS_WATER = 81,
    VS_ELECTRIC_BREATH = 82,
    VS_20_FLIES = 84,
    VS_HURT = 85,
    VS_REZ_BEATEN = 90,
    VS_INVINCIBILITY_ANIM_OVER = 92,
    VS_SPEED_ANIM = 93
} E_VOICE;

/* gob_currentFrameGroup of the objects drawn with pPlayerObjectLoadData: power-ups, effects and Gex himself */
typedef enum E_GEXANIM {
    GXA_ICONS = 0,
    /* + aiPowerUpColour[kind] */
    GXA_SHELL = 1,
    GXA_SHELL_POPS = 11,
    GXA_SPHERE_BACK = 21,
    GXA_SPHERE_FRONT = 22,
    GXA_FLIES_AT_SCREEN = 23,
    GXA_PUFF = 24,
    GXA_HIT_STAR = 25,
    GXA_FIRE_BREATH = 26,
    GXA_BURN_PUFF = 27,
    GXA_FLAMES = 28,
    GXA_ELECTRIC_BREATH = 29,
    GXA_ELECTRIC_SPARK = 30,
    GXA_ICE_BREATH = 31,
    GXA_ICE_SPARKLE = 32,
    GXA_ICE_BLOCK = 33,
    GXA_JUMP_SPARKLE = 34,
    GXA_SWIRL_FRONT = 35,
    GXA_SWIRL_BACK = 36,
    GXA_WALK = 37,
    GXA_RUN = 38,
    GXA_JUMP = 39,
    GXA_RUN_JUMP = 40,
    GXA_STAND = 41,
    GXA_TURN = 42,
    GXA_TAIL_SLASH = 43,
    GXA_DUCK = 44,
    GXA_TONGUE_LASH = 45,
    GXA_TAIL_BOUNCE = 46,
    GXA_HARD_LANDING = 47,
    GXA_LONG_FALL = 48,
    GXA_SLIDE_45 = 49,
    GXA_SKID = 50,
    GXA_DUCK_SPIN = 51,
    GXA_DUCK_SWALLOW = 52,
    GXA_SWALLOW = 53,
    GXA_DUCK_TONGUE = 54,
    GXA_LOOK_UP = 55,
    GXA_PUSH = 56,
    GXA_JUMP_TONGUE = 57,
    GXA_JUMP_SWALLOW = 58,
    GXA_JUMP_TAIL_WHACK = 59,
    GXA_HURT_STANDING = 60,
    GXA_HURT_MOVING = 61,
    GXA_RUN_TURN = 62,
    GXA_HURT_DUCKING = 63,
    GXA_SLIDE_45_JUMP = 64,
    GXA_BALANCE = 65,
    GXA_66 = 66,
    GXA_FACE_CRAWL = 67,
    GXA_FACE_TONGUE = 68,
    GXA_FACE_SPIN = 69,
    GXA_FACE_HURT = 70,
    GXA_FACE_SWALLOW = 71,
    GXA_FACE_WIGGLE = 72,
    GXA_SIDE_CRAWL = 73,
    GXA_SIDE_TONGUE = 74,
    GXA_SIDE_SLAP = 75,
    GXA_SIDE_TAIL_WHAP = 76,
    GXA_SIDE_GET_UP = 77,
    GXA_SIDE_U_TURN = 78,
    GXA_SIDE_INSIDE_45 = 79,
    GXA_SIDE_OUTSIDE_45 = 80,
    GXA_SIDE_INSIDE_90 = 81,
    GXA_SIDE_OUTSIDE_90 = 82,
    GXA_SIDE_TONGUE_90 = 83,
    GXA_SIDE_HURT = 84,
    GXA_SIDE_SPIN = 85,
    GXA_SIDE_JUMP = 86,
    GXA_SIDE_SWALLOW = 87,
    GXA_SIDE_WAIT = 88,
    GXA_AIR_TO_SIDE = 89,
    GXA_FACE_TO_AIR = 90,
    GXA_AIR_TO_FACE = 91,
    GXA_ATTACK_BOX = 92,
    GXA_ALT_BOX = 93
} E_GEXANIM;

/* Kinds of hit areas: lower half of gxha_left. The game compares the kinds of the two areas that touch */
#define HIT_AREA_TYPE(area) ((area)->gxha_left & 0xffff)

typedef enum E_HITAREA {
    HA_BODY = 0,
    /* Hurts the other one: Gex's tail while he attacks, dangerous parts of an enemy */
    HA_ATTACK = 1,
    /* Is hurt by every touch */
    HA_VULNERABLE = 2,
    /* Tip of Gex's tongue */
    HA_MOUTH = 3,
    HA_IGNORED = 5,
    /* The same three, but Gex's tail does not bounce off */
    HA_VULNERABLE_NO_BOUNCE = 6,
    HA_ATTACK_NO_BOUNCE = 7,
    HA_BODY_NO_BOUNCE = 8
} E_HITAREA;

/* Tile kinds: blk_attributeID, index into aTileAttributes. The code checks only these by number */
typedef enum E_TILEATTR {
    TA_EMPTY = 0,
    TA_SOLID = 1,
    TA_DEADLY = 4,
    TA_INSIDE_CORNER = 0x15,
    TA_CONVEYOR_LEFT = 0x2d,
    TA_CONVEYOR_RIGHT = 0x2e,
    /* Centres of the four kinds of breakable blocks (3 x 3 tiles) */
    TA_BREAKABLE = 0x40, /* the 8 tiles around the centre, up to 0x47 */
    TA_BREAKABLE_CENTRE = 0x48, /* 4 kinds, up to 0x4b */
    TA_CONVEYOR_UP = 0x4e,
    TA_CONVEYOR_DOWN = 0x4f,
    TA_WATER = 0x50,
    TA_WATER_SWITCH = 0x51,
    TA_WATER_SLOW = 0x52,
    TA_WATER_HURTS = 0x53,
    TA_SAND_LEFT = 0x54,
    TA_SAND_RIGHT = 0x55,
    /* Tight space: Gex cannot leap off the wall and his attacks are short */
    TA_TIGHT = 0x57,
    TA_TUBE_LEFT = 0x58,
    TA_TUBE_RIGHT = 0x59,
    TA_TUBE_UP = 0x5a,
    TA_TUBE_DOWN = 0x5b,
    /* Junctions: the direction Gex takes unless another one is held */
    TA_TUBE_JUNCTION_LEFT = 0x5c,
    TA_TUBE_JUNCTION_RIGHT = 0x5d,
    TA_TUBE_JUNCTION_UP = 0x5e,
    TA_TUBE_JUNCTION_DOWN = 0x5f,
    TA_TUBE_PLAIN = 0x60,
    /* Climbable walls of tubes */
    TA_TUBE_WALL_LEFT = 0x74,
    TA_TUBE_WALL_RIGHT = 0x75,
    TA_TUBE_WALL_UP = 0x76,
    TA_TUBE_WALL_DOWN = 0x77,
    TA_BREAKABLE_LOW = 0x78 /* like the first 3 of TA_BREAKABLE, but only the lower half can be hit */
} E_TILEATTR;

/* Animations of the status display. Digits: one frame for each */
enum { HUDA_GEX = 1, HUDA_PAWS = 2, HUDA_DIGITS = 3, HUDA_FLY = 4 };

/* Frames of HUDA_PAWS */
#define PAW_EMPTY 0
#define PAW_FULL 1

#endif
